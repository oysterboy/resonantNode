#!/usr/bin/env python3
"""Play a piece on the jingle nodes: load one voice per node by radio, check them, start them all on one beat.

The bench's radio gateway (esp32dev-gateway, on USB) sends the commands; the nodes run esp32dev-jingle
(src/modes/jingle/README.md). Nothing here touches a board unless you give --port.

  python tools/jingle/jingle.py list
  python tools/jingle/jingle.py show jingle                       # the voices as the nodes will get them
  python tools/jingle/jingle.py play jingle --nodes R1,R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12 --dry-run
  python tools/jingle/jingle.py play jingle --nodes ... --port COM8 [--bpm 130] [--in-ms 3000] [--repeat 2] [--no-save]
  python tools/jingle/jingle.py play --midi theme.mid --nodes ... --port COM8
  python tools/jingle/jingle.py stop --port COM8
  python tools/jingle/jingle.py go --port COM8 [--bpm 130] [--in-ms 3000]   # replay what the nodes kept
  python tools/jingle/jingle.py status --nodes ... --port COM8

Voice i goes to node i of --nodes. With fewer nodes than voices the last voices are dropped (the songs put the
tune first and the sleigh bells last); with more, the extra nodes stay silent.
"""
import argparse
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import score  # noqa: E402
import songs  # noqa: E402

PACE_S = 0.25          # between commands: the gateway's outbox holds 48 frames, a command costs it three
REPLY_WAIT_S = 4.0
REPLY = re.compile(r"NET reply from=(\S+) seq=\d+ part=\d+ (.*)")


def voices_of(args):
    if args.midi:
        import midi
        seqs, bpm = midi.read(args.midi)
        voices = [("midi voice %d" % (i + 1), s) for i, s in enumerate(seqs)]
        title = os.path.basename(args.midi)
    else:
        title, make = songs.SONGS[args.song]
        voices, bpm = make()
    texts = [(role, score.render(seq)) for role, seq in voices]
    if args.repeat > 1:
        texts = [(role, " ".join([text] * args.repeat)) for role, text in texts]
    return title, texts, args.bpm or bpm


def check(texts):
    totals = {score.total_ticks(t) for _, t in texts}
    if len(totals) != 1:
        sys.exit("the voices differ in length (ticks: %s): the nodes would not end together" % sorted(totals))
    for role, text in texts:
        n = len(score.parse(text))
        if n > score.MAX_NOTES:
            sys.exit("voice '%s' has %d notes, a node holds %d (use a shorter piece or --repeat 1)"
                     % (role, n, score.MAX_NOTES))
    return totals.pop()


def commands_for(node, text):
    return ["NET %s JINGLE LOAD %d %s" % (node, i, part) for i, part in enumerate(score.parts(text))]


class Gateway:
    def __init__(self, port):
        import serial
        self.s = serial.Serial()
        self.s.port, self.s.baudrate, self.s.timeout = port, 115200, 0.05
        self.s.dtr = False
        self.s.rts = False
        self.s.open()

    def send(self, line):
        self.s.write((line + "\n").encode())
        self.s.flush()

    def drain(self, seconds):
        end, lines, buf = time.time() + seconds, [], ""
        while time.time() < end:
            data = self.s.read(4096)
            if data:
                buf += data.decode(errors="replace")
                while "\n" in buf:
                    line, buf = buf.split("\n", 1)
                    lines.append(line.strip())
        return lines


def status(gw, nodes):
    """{node: {key: value}} from `JINGLE STATUS` replies."""
    gw.drain(0.2)
    for node in nodes:
        gw.send("NET %s JINGLE STATUS" % node)
        time.sleep(PACE_S)
    found = {}
    for line in gw.drain(REPLY_WAIT_S):
        m = REPLY.match(line)
        if m and m.group(2).startswith("JINGLE node="):
            found[m.group(1)] = dict(kv.split("=", 1) for kv in m.group(2).split()[1:] if "=" in kv)
    return found


def cmd_play(args):
    title, texts, bpm = voices_of(args)
    ticks = check(texts)
    nodes = [n for n in args.nodes.split(",") if n]
    pairs = list(zip(nodes, texts))
    if len(texts) > len(nodes):
        print("note: %d voices, %d nodes: dropping '%s' and the voices after it"
              % (len(texts), len(nodes), texts[len(nodes)][0]))
    length_s = ticks * 15.0 / bpm
    print("%s: %d voices on %d nodes, %d bpm, %.0f s" % (title, len(texts), len(pairs), bpm, length_s))
    lines = []
    for node, (role, text) in pairs:
        print("  %-4s %-34s %3d notes %5d chars" % (node, role, len(score.parse(text)), len(text)))
        lines += commands_for(node, text)
    go = "NET * JINGLE GO in=%d bpm=%d" % (args.in_ms, bpm)
    if args.dry_run or not args.port:
        for line in lines + (["NET * JINGLE SAVE"] if args.save else []) + [go]:
            print(line)
        if not args.dry_run:
            print("(no --port: nothing sent)")
        return 0
    gw = Gateway(args.port)
    todo = dict(pairs)
    for attempt in range(1, 4):
        for node, (_, text) in todo.items():
            for line in commands_for(node, text):
                gw.send(line)
                time.sleep(PACE_S)
        have = status(gw, list(todo))
        todo = {node: v for node, v in todo.items()
                if node not in have or have[node].get("crc") is None
                or int(have[node]["crc"], 16) != score.checksum(v[1]) or int(have[node]["notes"]) != len(score.parse(v[1]))}
        if not todo:
            break
        print("attempt %d: not right on %s, sending those again" % (attempt, ",".join(todo)))
    if todo:
        print("giving up: %s did not take their voice; nothing started" % ",".join(todo))
        return 1
    print("every voice checked (crc); starting in %.1f s" % (args.in_ms / 1000.0))
    if args.save:
        gw.send("NET * JINGLE SAVE")
        time.sleep(PACE_S)
        gw.drain(1.0)
        after = status(gw, [n for n, _ in pairs])
        unsaved = [n for n, _ in pairs if after.get(n, {}).get("saved") != "1"]
        if unsaved:
            print("warning: %s did not keep the voice in NVS (saved=0); it plays now, gone at reboot" % ",".join(unsaved))
        else:
            print("every voice saved on its node (survives a reboot; JINGLE GO alone replays it)")
    gw.send(go)
    time.sleep(0.1)
    for line in gw.drain(1.0):
        if line:
            print(line)
    return 0


def cmd_show(args):
    title, texts, bpm = voices_of(args)
    ticks = check(texts)
    print("%s: %d voices, %d ticks, %d bpm = %.0f s" % (title, len(texts), ticks, bpm, ticks * 15.0 / bpm))
    for i, (role, text) in enumerate(texts):
        print("\n[%d] %s (%d notes)\n%s" % (i + 1, role, len(score.parse(text)), text))
    return 0


def cmd_list(_args):
    for key, (title, _) in songs.SONGS.items():
        print("%-10s %s" % (key, title))
    return 0


def cmd_stop(args):
    gw = Gateway(args.port)
    gw.send("NET * JINGLE STOP")
    for line in gw.drain(1.0):
        if line:
            print(line)
    return 0


def cmd_go(args):
    gw = Gateway(args.port)
    gw.send("NET * JINGLE GO in=%d bpm=%d" % (args.in_ms, args.bpm))
    for line in gw.drain(1.0):
        if line:
            print(line)
    return 0


def cmd_status(args):
    gw = Gateway(args.port)
    nodes = [n for n in args.nodes.split(",") if n]
    found = status(gw, nodes)
    for node in nodes:
        print(node, found.get(node, "no answer"))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list").set_defaults(fn=cmd_list)
    for name, fn in (("show", cmd_show), ("play", cmd_play)):
        p = sub.add_parser(name)
        p.add_argument("song", nargs="?", default="jingle", choices=sorted(songs.SONGS))
        p.add_argument("--midi", help="a .mid file instead of a built-in piece")
        p.add_argument("--bpm", type=int, help="quarter notes per minute (default: the piece's)")
        p.add_argument("--repeat", type=int, default=1, help="play the piece this many times in a row")
        if name == "play":
            p.add_argument("--nodes", required=True, help="node names, voice 1 first: R1,R2,...")
            p.add_argument("--port", help="the gateway's serial port; without it nothing is sent")
            p.add_argument("--in-ms", type=int, default=3000, help="start this long after the command (default 3000)")
            p.add_argument("--dry-run", action="store_true", help="print the gateway lines, send nothing")
            p.add_argument("--no-save", dest="save", action="store_false",
                           help="do not keep the voices in the nodes' NVS (the default keeps them over a reboot)")
        p.set_defaults(fn=fn)
    p = sub.add_parser("stop")
    p.add_argument("--port", required=True)
    p.set_defaults(fn=cmd_stop)
    p = sub.add_parser("go")
    p.add_argument("--port", required=True)
    p.add_argument("--bpm", type=int, required=True, help="the tempo of the stored piece (jingle 130, startrek 76)")
    p.add_argument("--in-ms", type=int, default=3000)
    p.set_defaults(fn=cmd_go)
    p = sub.add_parser("status")
    p.add_argument("--port", required=True)
    p.add_argument("--nodes", required=True)
    p.set_defaults(fn=cmd_status)
    args = ap.parse_args()
    sys.exit(args.fn(args))


if __name__ == "__main__":
    main()
