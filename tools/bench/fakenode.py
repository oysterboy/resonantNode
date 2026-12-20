"""A fake radio gateway with one Node behind it, for the host tests of the bench's param exchange
(tools/bench/test_netparams.py, tools/bench/test_roomsetup.py). Stdlib only."""
import random


class FakeGateway:
    """A serial port with one Node behind it. drop: share of commands lost; late: share of replies held back until
    the next read after the next command (the trap: a late ok must not count for the next value)."""

    def __init__(self, node="R2", drop=0.0, late=0.0, known=None, seed=1, radio=True, part_drop=0.0, gap_get=0.0):
        self.node, self.drop, self.late, self.radio = node, drop, late, radio
        self.part_drop, self.gap_get = part_drop, gap_get  # a dump part lost; a GET answer cut short behind a gap
        self.known = known
        self.values = {}
        self.stored = {}
        self.rng = random.Random(seed)
        self.out = b""
        self.held = b""
        self.seq = 0

    def reply(self, text):
        self.seq += 1
        if not self.radio:
            return (text + "\n").encode()
        return ("NET reply from=%s seq=%d part=0 %s\nNET reply from=%s seq=%d done parts=1\n"
                % (self.node, self.seq, text, self.node, self.seq)).encode()

    def write(self, data):
        line = data.decode().strip()
        if self.radio:
            parts = line.split(" ", 2)
            assert parts[0] == "NET" and parts[1] == self.node, line
            line = parts[2]
        # a reply held back from the previous command comes now, after this command went out
        self.out += self.held
        self.held = b""
        if self.rng.random() < self.drop:
            return
        w = line.split()
        if w[:2] == ["PARAM", "SET"]:
            path, value = w[2], w[3]
            if self.known is not None and path not in self.known:
                text = "PARAM SET path=%s status=unknown" % path
            else:
                old = self.values.get(path, "0")
                self.values[path] = value
                text = "PARAM SET path=%s module=x old=%s new=%s status=ok" % (path, old, value)
        elif w[:2] == ["PARAM", "GET"]:
            value = self.values.get(w[2], "0")
            if self.rng.random() < self.gap_get and len(value) > 1:
                self.seq += 1  # the answer's tail lost: the gateway flushes the head marked gap=1
                self.out += ("NET reply from=%s seq=%d part=0 gap=1 PARAM GET path=%s module=x value=%s\n"
                             % (self.node, self.seq, w[2], value[:1])).encode()
                return
            text = "PARAM GET path=%s module=x value=%s" % (w[2], value)
        elif w[:2] == ["PARAM", "DUMP"]:
            self.seq += 1
            items = sorted(self.values.items())
            out = b""
            for i, (k, v) in enumerate(items):
                line = "PARAM path=%s module=x type=uint32 value=%s" % (k, v)
                if not self.radio:
                    out += (line + "\n").encode()
                elif self.rng.random() >= self.part_drop:
                    out += ("NET reply from=%s seq=%d part=%d %s\n" % (self.node, self.seq, i, line)).encode()
            if self.radio:
                out += ("NET reply from=%s seq=%d done parts=%d\n" % (self.node, self.seq, len(items))).encode()
            self.out += out
            return
        elif w[:2] == ["PARAM", "LOAD"]:
            self.values = dict(self.stored)
            text = "PARAM load stored=%d applied=%d" % (len(self.stored), len(self.stored))
        elif w[:2] == ["PARAM", "SAVE"]:
            self.stored = dict(self.values)
            text = "PARAM SAVE written=%d unchanged=0 removed=0 failed=0 status=ok" % len(self.stored)
        elif w[:2] == ["RB", "CALL"]:
            self.calls = getattr(self, "calls", 0) + 1
            self.call_enabled_at_call = self.values.get("behavior.call_enabled")
            text = ("RB CALL ignored silent=1" if self.values.get("output.silent") == "1"
                    else "RB CALL queued resting=0 state=listening")
        else:
            text = "unknown command"
        r = self.reply(text)
        if self.rng.random() < self.late:
            self.held = r
        else:
            self.out += r

    def read(self, n):
        chunk, self.out = self.out[:n], self.out[n:]
        return chunk


class FakeRoom:
    """Several fake Nodes behind one gateway port: `NET <node> ...` goes to that node; replies from all come back."""

    def __init__(self, nodes, stored=None, **kw):
        self.nodes = {n: FakeGateway(node=n, seed=i + 1, **kw) for i, n in enumerate(nodes)}
        for g in self.nodes.values():
            g.stored = dict(stored or {})
            g.values = dict(g.stored)
        self.log = []
        self.out = b""

    def write(self, data):
        self.log.append(data)
        node = data.decode().split()[1]
        if node in self.nodes:
            g = self.nodes[node]
            g.write(data)
            self.out += g.read(1 << 30)  # a node answers only when written to (late replies included)

    def read(self, n):
        chunk, self.out = self.out[:n], self.out[n:]
        return chunk
