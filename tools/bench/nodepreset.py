"""Named Node setups as files (tools/bench/presets/<name>.preset), applied live to boards, or captured from one.

  python tools/bench/nodepreset.py --list
  python tools/bench/nodepreset.py <name> --boards E1=COM8,E2=COM3            # by USB
  python tools/bench/nodepreset.py <name> --gateway E0=COM12 --targets R1,E2  # by radio (NET <target> ...)
  python tools/bench/nodepreset.py <name> --only call ...                     # one part of it: see below
  python tools/bench/nodepreset.py --capture <name> --gateway E0=COM12 --from R1 --what "one line"
  python tools/bench/nodepreset.py --capture <name> --boards R1=COM3 --what "one line"

A preset file is plain text: '#' lines are comments (the first one is the preset's one-line description), every other
line is a Node command, usually `PARAM SET <path> <value>`. Applying sends them in order and checks each PARAM SET
reply and reads every value back, sending again what differs (tools/bench/netparams.py; --rounds, --log).
Nothing is saved: the boards keep the values until a reboot or PARAM LOAD, so a preset
never replaces the stored setup (send PARAM SAVE yourself if a preset should survive a reboot).

A setup is saved whole and may be applied in part: --only takes a comma-separated list of segments (SEGMENTS, segment()
below): call (the sound, with the detection params that recognise it), range (the notes there are and the window on
them), behavior (what a node does: timing, drift, reach, scatter), light, detection (the rest of detection.*). A preset
without a value in a segment asked for is refused before anything is sent. Per-node values go only with a whole preset.

A capture asks one board for PARAM DUMP and writes every detection.*, behavior.*, output.* and light.* value it holds,
except the per-node ones (output.hop_rotation, output.silent), each node's onset table (detection.scalar_onset_2000 ..
_3500) and the light's current limit (light.max_ma, which belongs to the board's supply), so the file restores the whole setup, not only a difference.

Ports open without resetting the boards (DTR / RTS low) and close again. Through a gateway, the gateway's port is the
only one opened; a Node used as the gateway runs `NET *` commands itself too.
"""
import argparse
import os
import re
import time

import netparams

HERE = os.path.dirname(os.path.abspath(__file__))
PRESET_DIR = os.path.join(HERE, "presets")
CAPTURED_MODULES = ("detection.", "behavior.", "output.", "light.")
PER_NODE = {"output.hop_rotation", "output.silent"}
# Each node's onset table (decisions/2026-12-18-onset-per-pitch.md) is calibrated per listener: a capture from one
# board must not carry its table to the others.
ONSET_TABLE = {"detection.scalar_onset_%d" % hz for hz in range(2000, 3501, 250)}
NOT_CAPTURED = PER_NODE | {"light.max_ma"} | ONSET_TABLE

SEGMENTS = ("call", "range", "behavior", "light", "detection")
# The detection params a call preset sets to match its sound: apart from the call, nodes stop hearing each other
# (docs/decisions/2026-11-17-sound-layer-may-set-detection-params.md).
CALL_DETECTION = {
    "detection.scalar_release_debounce_ms",
    "detection.scalar_min_longest_island_ms",
    "detection.shape_medium_min_bins",
    "detection.shape_medium_min_rising_steps",
}
# The fixed frame the notes sit on. What a node does on it (drift, reach, scatter) is behavior.
RANGE = {
    "behavior.band_per_node",
    "behavior.band_range_low_hz",
    "behavior.band_range_high_hz",
    "behavior.base_step_hz",
    "behavior.listen_widen_bins",
}


def segment(path):
    """The segment a param belongs to; None for a per-node one. A param in no list follows its module."""
    if path in PER_NODE:
        return None
    if path in CALL_DETECTION:
        return "call"
    if path in RANGE:
        return "range"
    return {"output": "call", "behavior": "behavior", "light": "light", "detection": "detection"}.get(path.split(".")[0])


def only(cmds, segments):
    """The PARAM SET lines of these segments; exits when the preset has none for one of them."""
    unknown = [g for g in segments if g not in SEGMENTS]
    if unknown or not segments:
        raise SystemExit("--only takes %s, not %s" % (", ".join(SEGMENTS), ", ".join(unknown) or "nothing"))
    picked = [c for c in cmds if path_of(c) and segment(path_of(c)) in segments]
    empty = [g for g in segments if not any(segment(path_of(c)) == g for c in picked)]
    if empty:
        raise SystemExit("the preset has no %s values; nothing sent" % " or ".join(empty))
    return picked


def preset_path(name):
    return os.path.join(PRESET_DIR, name + ".preset")


def read_preset(name):
    what, cmds = "", []
    for line in open(preset_path(name), encoding="utf-8"):
        line = line.strip()
        if not line:
            continue
        if line.startswith("#"):
            if not what:
                what = line.lstrip("# ")
            continue
        cmds.append(line)
    return what, cmds


def open_port(port, timeout=0.1):
    import serial  # here, not at the top: the host tests read presets without pyserial

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, timeout
    s.dtr = False
    s.rts = False
    s.open()
    s.reset_input_buffer()
    return s


def parse(spec):
    return [tuple(x.split("=")) for x in spec.split(",") if x.strip()]


def read_lines(s, secs, until=None):
    """Lines for up to secs seconds, or until until(line) is true."""
    out, buf, end = [], b"", time.time() + secs
    while time.time() < end:
        chunk = s.read(4096)
        if not chunk:
            continue
        buf += chunk
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("ascii", errors="replace").strip()
            out.append(text)
            if until and until(text):
                return out
    return out


def path_of(cmd):
    parts = cmd.split()
    return parts[2] if len(parts) >= 4 and parts[0] == "PARAM" and parts[1] == "SET" else None


def split_cmds(cmds):
    """The PARAM SET lines as {path: value} in file order, and the other commands."""
    values, other = {}, []
    for c in cmds:
        p = path_of(c)
        if p:
            values[p] = c.split(None, 3)[3]
        else:
            other.append(c)
    return values, other


def apply_link(link, name, cmds, rounds):
    """Send the preset to one board through netparams (each SET matched to its path, read back, sent again)."""
    values, other = split_cmds(cmds)
    for c in other:
        link.command(name, c, r"(?!)", 1.0)  # no reply to wait for: give it a second
    wrong = link.apply(name, values, rounds)
    print("%s: %s" % (name, "ok, %d read back" % len(values) if not wrong else "check " + netparams.describe(wrong, values)),
          flush=True)


def apply_usb(boards, cmds, rounds=3, log=None):
    for name, port in boards:
        s = open_port(port)
        apply_link(netparams.Link(s, radio=False, log=log), name, cmds, rounds)
        s.close()


def apply_radio(gateway, targets, cmds, rounds=3, log=None):
    s = open_port(gateway[1])
    link = netparams.Link(s, radio=True, log=log)
    for t in targets:
        apply_link(link, t, cmds, rounds)
    s.close()


VALUE = re.compile(r"PARAM path=(\S+) module=\S+ type=(\S+) value=(\S+)")


def capture(args):
    if args.gateway:
        gw = parse(args.gateway)[0]
        s = open_port(gw[1])
        tag = "NET reply from=%s " % args.from_
        # A radio reply comes in parts and a part can be lost: only a dump with every part counts (3 tries).
        for attempt in range(3):
            s.write(("NET %s PARAM DUMP\n" % args.from_).encode())
            lines = read_lines(s, 30, until=lambda l: l.startswith(tag) and " done " in l)
            lines = [l for l in lines if l.startswith(tag)]
            total = next((int(m.group(1)) for m in (re.search(r"done parts=(\d+)", l) for l in lines) if m), None)
            seen = {int(m.group(1)) for m in (re.search(r" part=(\d+) ", l) for l in lines) if m}
            missing = sorted(set(range(total)) - seen) if total is not None else ["the done line"]
            if not missing:
                break
            print("attempt %d: missing parts %s" % (attempt + 1, missing))
            time.sleep(1.0)
        else:
            s.close()
            raise SystemExit("no complete PARAM DUMP from %s in 3 tries" % args.from_)
        source = "%s by radio through %s" % (args.from_, gw[0])
    else:
        name, port = parse(args.boards)[0]
        s = open_port(port)
        s.write(b"PARAM DUMP\n")
        lines = read_lines(s, 8)
        source = "%s on %s" % (name, port)
    s.close()
    values = []
    for l in lines:
        m = VALUE.search(l)
        if not m:
            continue
        path, typ, value = m.groups()
        if not path.startswith(CAPTURED_MODULES) or path in NOT_CAPTURED:
            continue
        if typ == "float":
            value = ("%f" % float(value)).rstrip("0").rstrip(".")
        values.append((path, value))
    if not values:
        raise SystemExit("no PARAM lines captured (%d lines read)" % len(lines))
    os.makedirs(PRESET_DIR, exist_ok=True)
    dest = preset_path(args.capture)
    if os.path.exists(dest) and not args.force:
        raise SystemExit("%s exists; --force to overwrite" % dest)
    with open(dest, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s\n" % (args.what or args.capture))
        f.write("# captured %s from %s, %d params (detection, behavior, output, light; not rotation, silent, the onset table or max_ma)\n"
                % (time.strftime("%Y-%m-%d %H:%M"), source, len(values)))
        for path, value in values:
            f.write("PARAM SET %s %s\n" % (path, value))
    print("%s: %d params" % (dest, len(values)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("preset", nargs="?")
    ap.add_argument("--boards", default="", help="NAME=PORT,... by USB")
    ap.add_argument("--gateway", default="", help="NAME=PORT of the radio gateway")
    ap.add_argument("--targets", default="", help="Nodes to reach through the gateway, e.g. R1,E2 (named, so a silent one shows)")
    ap.add_argument("--only", help="apply only these segments, comma-separated: " + ", ".join(SEGMENTS))
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--capture", default="", help="write this preset from one board's PARAM DUMP")
    ap.add_argument("--from", dest="from_", default="", help="the board to capture from, through --gateway")
    ap.add_argument("--what", default="", help="the captured preset's one-line description")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--rounds", type=int, default=3, help="read-back rounds when applying")
    ap.add_argument("--log", default="", help="append every line sent and every reply to this file")
    a = ap.parse_args()
    if a.capture:
        capture(a)
        return
    if a.list or not a.preset:
        for f in sorted(os.listdir(PRESET_DIR)):
            if f.endswith(".preset"):
                what, cmds = read_preset(f[:-7])
                print("%-10s %3d lines  %s" % (f[:-7], len(cmds), what))
        return
    what, cmds = read_preset(a.preset)
    log = open(a.log, "a", encoding="utf-8") if a.log else None
    if a.only is not None:
        cmds = only(cmds, [g.strip() for g in a.only.split(",") if g.strip()])
        what = "only %s (%d params) of: %s" % (a.only, len(cmds), what)
    if a.gateway:
        if not a.targets:
            raise SystemExit("--targets R1,E2,... is needed with --gateway")
        apply_radio(parse(a.gateway)[0], [t for t in a.targets.split(",") if t], cmds, a.rounds, log)
    else:
        apply_usb(parse(a.boards), cmds, a.rounds, log)
    print(what)


if __name__ == "__main__":
    main()
