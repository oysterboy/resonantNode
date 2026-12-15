#!/usr/bin/env python3
"""Play a piece on the jingle nodes: load one voice per node by radio, check them, start them all on one beat.

The bench's radio gateway (esp32dev-gateway, on USB) sends the commands; the nodes run esp32dev-jingle
(src/modes/jingle/README.md). Nothing here touches a board unless you give --port.

  python tools/jingle/jingle.py list
  python tools/jingle/jingle.py show jingle                       # the voices as the nodes will get them
  python tools/jingle/jingle.py play jingle --nodes R1,R2,R3,R4,R5,R6,R7,R8,R9,R10,R11,R12 --dry-run
  python tools/jingle/jingle.py play jingle --nodes ... --port COM8 [--bpm 130] [--in-ms 3000] [--repeat 2] [--no-save]
  python tools/jingle/jingle.py play --midi theme.mid --bars 0-20 --max-voices 12 --nodes ... --port COM8
  python tools/jingle/jingle.py stop --port COM8
  python tools/jingle/jingle.py go --port COM8 [--bpm 130] [--in-ms 3000]   # replay what the nodes kept
  python tools/jingle/jingle.py status --nodes ... --port COM8
  python tools/jingle/jingle.py light --port COM8 [--hold 55] [--decay 1200] [--rest 5] [--idle 10] [--save]

Voice i goes to node i of --nodes. With fewer nodes than voices the last voices are dropped (the songs put the
tune first and the drums last); with more, the extra nodes stay silent.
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
# A node that misses a part refuses the rest until part 0 comes again, so a resend at the same pace fails alike: the
# back row lost a part on every try at 0.25 s and took every line at 0.8-1.5 s
# (bench/sessions/2026-12-11-room-reach/notes.md, 2026-12-15). Each resend goes slower and to one node at a time.
RESEND_PACES_S = (0.8, 1.5, 2.5)
REPLY_WAIT_S = 4.0
REPLY = re.compile(r"NET reply from=(\S+) seq=\d+ part=\d+ (.*)")
LOAD_GAP = re.compile(r"JINGLE ERR load_gap expected=(-?\d+) got=(\d+)")
LIGHT_RANGES = (("hold", 0, 100), ("decay", 20, 5000), ("rest", 0, 100), ("idle", 0, 100))


def parse_bars(text):
    """'0-20' -> (0, 20): bars from 0, the second excluded; '8-' -> (8, None)."""
    if text is None:
        return None
    a, sep, b = text.partition("-")
    if not sep or not a.isdigit() or (b and not b.isdigit()):
        raise argparse.ArgumentTypeError("bars as FROM-TO, e.g. 0-20 (bar 0 up to bar 20, not included)")
    bars = (int(a), int(b) if b else None)
    if bars[1] is not None and bars[1] <= bars[0]:
        raise argparse.ArgumentTypeError("the bar window is empty: " + text)
    return bars


def voices_of(args):
    """-> (title, [(role, instrument, text)], bpm)."""
    if args.midi:
        import midi
        found, bpm = midi.read(args.midi, bars=args.bars, max_voices=args.max_voices)
        voices = [("midi voice %d" % (i + 1), inst, seq) for i, (inst, seq) in enumerate(found)]
        title = os.path.basename(args.midi)
        if args.bars:
            title += " bars %d-%s" % (args.bars[0], "" if args.bars[1] is None else args.bars[1])
    else:
        title, make = songs.SONGS[args.song]
        voices, bpm = make()
    texts = []
    for role, inst, seq in voices:
        # Rendered as one sequence: joined texts would let the first note of a copy inherit the ticks of the last.
        texts.append((role, inst, score.render(list(seq) * max(1, args.repeat), inst)))
    return title, texts, args.bpm or bpm


def check(texts):
    totals = {score.total_ticks(t) for _, _, t in texts}
    if len(totals) != 1:
        sys.exit("the voices differ in length (ticks: %s): the nodes would not end together" % sorted(totals))
    for role, _, text in texts:
        n = len(score.parse(text))
        if n > score.MAX_NOTES:
            sys.exit("voice '%s' has %d notes, a node holds %d (use a shorter piece or --repeat 1)"
                     % (role, n, score.MAX_NOTES))
    return totals.pop()


def commands_for(node, text):
    return ["NET %s JINGLE LOAD %d %s" % (node, i, part) for i, part in enumerate(score.parts(text))]


def is_loaded(text, st):
    """Does a node's STATUS ({key: value}, None for no answer) show this voice, crc and note count?"""
    if not st or st.get("crc") is None or st.get("notes") is None:
        return False
    try:
        return int(st["crc"], 16) == score.checksum(text) and int(st["notes"]) == len(score.parse(text))
    except ValueError:
        return False


def misses(expected, have):
    """expected {node: text}, have {node: status} -> the nodes that do not hold their voice, in order."""
    return [node for node, text in expected.items() if not is_loaded(text, have.get(node))]


def load_gaps(lines):
    """Gateway lines -> {node: (expected part, got part)} from the first `JINGLE ERR load_gap` each node replied."""
    gaps = {}
    for line in lines:
        m = REPLY.match(line)
        g = LOAD_GAP.search(m.group(2)) if m else None
        if g and m.group(1) not in gaps:
            gaps[m.group(1)] = (int(g.group(1)), int(g.group(2)))
    return gaps


def miss_note(node, st, nparts, gap=None):
    """One line on how far a node got: what is logged of a loss (part reached, or the gap it saw)."""
    if not st:
        return "%s: no STATUS answer" % node
    reached = st.get("next_part", "?")
    text = "%s: next_part=%s of %d parts, notes=%s crc=%s" % (node, reached, nparts, st.get("notes"), st.get("crc"))
    if gap:
        text += " (part %d lost: got %d)" % gap
    elif reached == "-1":
        text += " (a part was lost; refused the rest)"
    return text


def light_command(hold=None, decay=None, rest=None, idle=None, save=False):
    """The broadcast for JINGLE LIGHT; only the given settings, checked against the node's ranges."""
    words = []
    for (key, low, high), value in zip(LIGHT_RANGES, (hold, decay, rest, idle)):
        if value is None:
            continue
        if not low <= value <= high:
            raise ValueError("%s must be %d..%d, not %d" % (key, low, high, value))
        words.append("%s=%d" % (key, value))
    if save:
        words.append("save")
    return " ".join(["NET * JINGLE LIGHT"] + words)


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
    """{node: {key: value}} from `JINGLE STATUS` replies; waits until every node answered or REPLY_WAIT_S passed."""
    gw.drain(0.2)
    lines = []
    for node in nodes:
        gw.send("NET %s JINGLE STATUS" % node)
        lines += gw.drain(PACE_S)
    found = {}
    end = time.time() + REPLY_WAIT_S
    while True:
        for line in lines:
            m = REPLY.match(line)
            if m and m.group(2).startswith("JINGLE node="):
                found[m.group(1)] = dict(kv.split("=", 1) for kv in m.group(2).split()[1:] if "=" in kv)
        if all(n in found for n in nodes) or time.time() >= end:
            return found
        lines = gw.drain(0.25)


def send_voice(gw, node, text, pace):
    """Every LOAD part of one voice, `pace` s apart; -> the gateway lines that came back meanwhile."""
    lines = []
    for line in commands_for(node, text):
        gw.send(line)
        lines += gw.drain(pace)
    return lines


def load_all(gw, pairs):
    """First pass to every node at PACE_S, then the nodes that miss their voice resent one by one at each pace of
    RESEND_PACES_S, from part 0. -> the nodes still missing."""
    expected = {node: text for node, (_, _, text) in pairs}
    lines = []
    for node, text in expected.items():
        lines += send_voice(gw, node, text, PACE_S)
    have = status(gw, list(expected))
    todo = misses(expected, have)
    for pace in RESEND_PACES_S:
        if not todo:
            break
        gaps = load_gaps(lines)
        for node in todo:
            print("  missed: " + miss_note(node, have.get(node), len(score.parts(expected[node])), gaps.get(node)))
        print("resending %s alone, %.1f s between parts" % (",".join(todo), pace))
        lines = []
        for node in todo:
            lines += send_voice(gw, node, expected[node], pace)
            have.update(status(gw, [node]))
        todo = misses(expected, have)
    if todo:
        gaps = load_gaps(lines)
        for node in todo:
            print("  missed: " + miss_note(node, have.get(node), len(score.parts(expected[node])), gaps.get(node)))
    return todo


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
    for node, (role, inst, text) in pairs:
        print("  %-4s %-34s %-7s %3d notes %5d chars %2d parts"
              % (node, role, inst, len(score.parse(text)), len(text), len(score.parts(text))))
        lines += commands_for(node, text)
    go = "NET * JINGLE GO in=%d bpm=%d" % (args.in_ms, bpm)
    if args.dry_run or not args.port:
        for line in lines + (["NET * JINGLE SAVE"] if args.save else []) + [go]:
            print(line)
        if not args.dry_run:
            print("(no --port: nothing sent)")
        return 0
    gw = Gateway(args.port)
    todo = load_all(gw, pairs)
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
    for i, (role, inst, text) in enumerate(texts):
        print("\n[%d] %s, %s (%d notes)\n%s" % (i + 1, role, inst, len(score.parse(text)), text))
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
        st = found.get(node)
        if not st:
            print("%-4s no answer" % node)
            continue
        print("%-4s %s" % (node, " ".join("%s=%s" % (k, st.get(k, "?")) for k in
                                          ("state", "inst", "notes", "ticks", "crc", "saved", "next_part", "build"))))
    return 0


def cmd_light(args):
    try:
        line = light_command(args.hold, args.decay, args.rest, args.idle, args.save)
    except ValueError as e:
        sys.exit(str(e))
    if not args.port:
        print(line)
        print("(no --port: nothing sent)")
        return 0
    gw = Gateway(args.port)
    gw.drain(0.2)
    gw.send(line)
    for line in gw.drain(REPLY_WAIT_S):
        m = REPLY.match(line)
        if m and m.group(2).startswith("JINGLE"):
            print("%-4s %s" % (m.group(1), m.group(2)))
        elif line and not m:
            print(line)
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
        p.add_argument("--bars", type=parse_bars, help="with --midi: only bars FROM-TO (from 0, TO not included)")
        p.add_argument("--max-voices", type=int,
                       help="with --midi: at most this many voices (each part's top line first, drums kept)")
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
    p = sub.add_parser("light", help="the light of every node: NET * JINGLE LIGHT (no setting: print the values)")
    p.add_argument("--port", help="the gateway's serial port; without it the line is only printed")
    p.add_argument("--hold", type=int, help="%% brightness a held note settles to (0..100)")
    p.add_argument("--decay", type=int, help="ms from the flash to the hold level (20..5000)")
    p.add_argument("--rest", type=int, help="%% between notes (0..100)")
    p.add_argument("--idle", type=int, help="%% before and after the piece (0..100)")
    p.add_argument("--save", action="store_true", help="keep the settings in the nodes' NVS")
    p.set_defaults(fn=cmd_light)
    args = ap.parse_args()
    sys.exit(args.fn(args))


if __name__ == "__main__":
    main()
