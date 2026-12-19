"""Param commands to Nodes, by radio through a gateway (`NET <node> ...`) or by USB, with every reply matched to the
command it answers and every value read back.

Why: a radio reply can be lost or arrive late. A check that took any `status=ok` or any `done parts` from the node
counted a slow node's late reply to the previous value for the next one, so R2 was reported set with five values
missing (2026-12-19, bench/sessions/2026-12-19-cr-new-detection/notes.md). Here a SET counts only with a reply naming
its own path, and apply() then reads every value back with PARAM GET and sends again what differs or got no answer.
A SET the node refuses (status other than ok, e.g. an unknown path on older firmware) is not sent again.

    link = Link(serial_port, radio=True, log=open("setup.log", "a"))
    missing = link.apply("R2", {"behavior.chain_length": 15, "output.silent": 0})   # {} when all read back right
    link.load("R2"); link.save("R2")

Stdlib only: the caller opens the port (pyserial; open_port() below imports it), so the self-test runs without it
(tools/bench/test_netparams.py).
"""
import re
import time


def open_port(port, timeout=0.1):
    """A port opened without resetting the board (DTR / RTS low)."""
    import serial

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, timeout
    s.dtr = False
    s.rts = False
    s.open()
    time.sleep(0.3)
    s.reset_input_buffer()
    return s


def same(got, want):
    """A read-back value equals the value sent: numbers by value (2500 = 2500.0), anything else as text."""
    if got is None:
        return False
    try:
        return float(got) == float(want)
    except ValueError:
        return str(got) == str(want)


class Link:
    """One port to one or more Nodes. radio=True: commands go as `NET <node> <command>` through a gateway and only
    replies `from=<node>` count; radio=False: the port is the board itself and node is only a name for the log."""

    def __init__(self, ser, radio=True, log=None, timeout=3.0):
        self.ser, self.radio, self.log, self.timeout = ser, radio, log, timeout
        self._buf = b""

    def note(self, text):
        if self.log:
            self.log.write("%s %s\n" % (time.strftime("%H:%M:%S"), text))
            self.log.flush()

    def _lines(self, node, secs, want):
        """Reply lines from node until one matches want (returns its match) or secs pass (returns None)."""
        tag = "from=%s " % node
        end = time.time() + secs
        while time.time() < end:
            chunk = self.ser.read(4096)
            if not chunk:
                continue
            self._buf += chunk
            while b"\n" in self._buf:
                raw, self._buf = self._buf.split(b"\n", 1)
                line = raw.decode("ascii", errors="replace").strip()
                if self.radio and tag not in line:
                    continue
                # A line after a lost radio fragment is flushed marked gap=1 and may be cut short (value=25 of
                # value=2500, src/net/NetGateway.cpp): never taken as an answer.
                if " gap=1 " in line:
                    self.note("< (gap, ignored) " + line)
                    continue
                if line:
                    self.note("< " + line)
                m = want.search(line)
                if m:
                    return m
        return None

    def command(self, node, line, want, timeout=None):
        """Send one command and wait for a reply line matching want (a regex); the match, or None."""
        self.ser.read(65536)  # what came late for an earlier command must not answer this one
        self._buf = b""
        sent = ("NET %s %s" % (node, line)) if self.radio else line
        self.note("> " + sent)
        self.ser.write((sent + "\n").encode())
        return self._lines(node, timeout or self.timeout, re.compile(want))

    def set_status(self, node, path, value, tries=3):
        """The status node answers this path's SET with ("ok", or a refusal such as "unknown"); None without an
        answer in tries. Silence is tried again, an answer is final."""
        want = r"PARAM SET path=%s .*status=(\S+)" % re.escape(path)
        for _ in range(tries):
            m = self.command(node, "PARAM SET %s %s" % (path, value), want)
            if m:
                return m.group(1)
        return None

    def set(self, node, path, value, tries=3):
        """True when node answers this path's SET with status=ok."""
        return self.set_status(node, path, value, tries) == "ok"

    def get(self, node, path, tries=2):
        """The value node reports for path, as text; None without an answer."""
        want = r"PARAM GET path=%s .*value=(\S+)" % re.escape(path)
        for _ in range(tries):
            m = self.command(node, "PARAM GET %s" % path, want)
            if m:
                return m.group(1)
        return None

    def load(self, node, tries=3):
        """PARAM LOAD (back to the stored params); True on its `PARAM load stored=` line."""
        return any(self.command(node, "PARAM LOAD", r"PARAM load stored=", 5.0) for _ in range(tries))

    def save(self, node, tries=3):
        """PARAM SAVE; True on `PARAM SAVE written=... status=ok`."""
        return any(self.command(node, "PARAM SAVE", r"PARAM SAVE written=.*status=ok", 5.0) for _ in range(tries))

    def apply(self, node, values, rounds=3):
        """Set every path to its value, read all back, send again what differs; up to rounds times.
        Returns {path: what was read back (None: no answer; "refused <status>": the node said no, not sent again)}
        for the values still not confirmed, {} when all are."""
        todo, wrong, refused = dict(values), {}, {}
        for rnd in range(1, rounds + 1):
            for path, value in todo.items():
                status = self.set_status(node, path, value)
                if status not in (None, "ok"):
                    refused[path] = "refused " + status
            wrong = dict(refused)
            for path, value in values.items():
                if path in refused:
                    continue
                got = self.get(node, path)
                if not same(got, value):
                    wrong[path] = got
            self.note("%s round %d: %d of %d not confirmed %s" % (node, rnd, len(wrong), len(values),
                                                                  " ".join(sorted(wrong))))
            todo = {p: values[p] for p in wrong if p not in refused}
            if not todo:  # all confirmed, or only refusals left
                return wrong
        return wrong


VALUE = re.compile(r"PARAM path=(\S+) module=\S+ type=\S+ value=(\S+)")


def _dump_lines(link, node, timeout):
    """One PARAM DUMP: (values, complete). By radio complete means every part up to `done parts=N` arrived."""
    link.ser.read(65536)
    link._buf = b""
    sent = ("NET %s PARAM DUMP" % node) if link.radio else "PARAM DUMP"
    link.note("> " + sent)
    link.ser.write((sent + "\n").encode())
    tag, values, parts, total, gap = "from=%s " % node, {}, set(), None, False
    # Over at the done line (radio), or when the port stays quiet for the link's reply timeout: no answer at all
    # (a lost command) costs one timeout, not the whole dump's; by USB there is no done line, so quiet ends it.
    end, quiet_until = time.time() + timeout, time.time() + link.timeout
    buf = b""
    while time.time() < end:
        chunk = link.ser.read(4096)
        if not chunk:
            if time.time() > quiet_until:
                break
            continue
        quiet_until = time.time() + link.timeout
        buf += chunk
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            line = raw.decode("ascii", errors="replace").strip()
            if link.radio and tag not in line:
                continue
            if " gap=1 " in line:
                gap = True
                continue
            m = re.search(r" part=(\d+) ", line)
            if m:
                parts.add(int(m.group(1)))
            m = re.search(r"done parts=(\d+)", line)
            if m:
                total = int(m.group(1))
                gap = gap or " missing=" in line
            m = VALUE.search(line)
            if m:
                values[m.group(1)] = m.group(2)
        if link.radio and total is not None:
            break
    if link.radio:
        complete = total is not None and not gap and parts >= set(range(total))
    else:
        complete = bool(values)
    link.note("< dump %s: %d values, %s" % (node, len(values), "complete" if complete else "INCOMPLETE"))
    return values, complete


def dump(link, node, timeout=30.0, tries=3):
    """Every param a node reports in one PARAM DUMP, {path: value text}; None without a complete dump in tries."""
    for _ in range(tries):
        values, complete = _dump_lines(link, node, timeout)
        if complete:
            return values
        time.sleep(min(1.0, link.timeout))
    return None


def sync(link, node, values, rounds=3):
    """Like Link.apply, but reads the node whole (PARAM DUMP) and sends only what differs: a preset of ~100 values
    costs two dumps and the changed SETs instead of ~200 commands. Falls back to apply() without a complete dump.
    Returns {path: read back (None: not in the dump; "refused <status>")} for what is still not confirmed."""
    refused = {}
    for rnd in range(1, rounds + 2):
        have = dump(link, node)
        if have is None:
            link.note("%s no complete dump: value by value" % node)
            rest = {p: v for p, v in values.items() if p not in refused}
            wrong = link.apply(node, rest, rounds)
            wrong.update(refused)
            return wrong
        wrong = {p: have.get(p) for p, v in values.items() if p not in refused and not same(have.get(p), v)}
        link.note("%s dump %d: %d of %d differ %s" % (node, rnd, len(wrong), len(values), " ".join(sorted(wrong))))
        if not wrong or rnd > rounds:
            wrong.update(refused)
            return wrong
        for path in wrong:
            status = link.set_status(node, path, values[path])
            if status not in (None, "ok"):
                refused[path] = "refused " + status
    return refused


def describe(wrong, values):
    """One line for the values apply() could not confirm: path=wanted(got)."""
    return " ".join("%s=%s(%s)" % (p, values[p], "no answer" if g is None else g) for p, g in sorted(wrong.items()))
