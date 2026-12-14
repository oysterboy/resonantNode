"""A Standard MIDI File as jingle voices: the 'partitur sent to the nodes'.

Reads format 0 and 1 files (stdlib only), quantizes notes to sixteenths, and deals the notes out to voices: one voice
per track and channel as written, and a chord or an overlap goes to an extra voice, since a node plays one tone at a
time. The voices are ordered by how high they play (highest first), so a limit of N nodes keeps the melody and drops
the bass first; `bpm` comes from the file's first tempo.
"""
import struct

from score import fold


def _varlen(data, pos):
    value = 0
    while True:
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not byte & 0x80:
            return value, pos


def read(path):
    """-> (voices, bpm): voices = [[(midi, ticks), ...]] each of the same total ticks; bpm of the first tempo."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"MThd":
        raise ValueError("not a MIDI file")
    _fmt, ntracks, division = struct.unpack(">HHH", data[8:14])
    if division & 0x8000:
        raise ValueError("SMPTE time division is not supported")
    pos = 14
    events = []  # (abs tick, order, kind, channel, key) per track, then merged per (track, channel)
    tempo = None
    for track in range(ntracks):
        if data[pos:pos + 4] != b"MTrk":
            raise ValueError("bad track header")
        length = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        p, end, tick, status = pos + 8, pos + 8 + length, 0, 0
        while p < end:
            delta, p = _varlen(data, p)
            tick += delta
            byte = data[p]
            if byte == 0xFF:  # meta
                mtype = data[p + 1]
                mlen, p2 = _varlen(data, p + 2)
                if mtype == 0x51 and tempo is None and mlen == 3:
                    tempo = int.from_bytes(data[p2:p2 + 3], "big")
                p = p2 + mlen
            elif byte in (0xF0, 0xF7):
                mlen, p2 = _varlen(data, p + 1)
                p = p2 + mlen
            else:
                if byte & 0x80:
                    status = byte
                    p += 1
                kind, channel = status & 0xF0, status & 0x0F
                if kind in (0x80, 0x90):
                    key, vel = data[p], data[p + 1]
                    events.append((track, channel, tick, key, 0 if kind == 0x80 or vel == 0 else vel))
                    p += 2
                elif kind in (0xA0, 0xB0, 0xE0):
                    p += 2
                else:  # 0xC0 program, 0xD0 channel pressure
                    p += 1
        pos += 8 + length
    bpm = round(60000000 / tempo) if tempo else 120

    # Notes per (track, channel); channel 10 (index 9) is percussion and has no pitch.
    notes = {}
    open_ = {}
    for track, channel, tick, key, vel in sorted(events, key=lambda e: (e[2], e[4] != 0)):
        if channel == 9:
            continue
        k = (track, channel)
        if vel:
            open_[(k, key)] = tick
        elif (k, key) in open_:
            start = open_.pop((k, key))
            notes.setdefault(k, []).append((start, tick, key))

    def q(t):  # ticks of the file -> sixteenths
        return round(t * 4 / division)

    voices = []
    for k in sorted(notes):
        lanes = []  # each lane: list of (start16, end16, key), no overlaps
        for start, end, key in sorted(notes[k]):
            s, e = q(start), max(q(end), q(start) + 1)
            for lane in lanes:
                if lane[-1][1] <= s:
                    lane.append((s, e, key))
                    break
            else:
                lanes.append([(s, e, key)])
        voices.extend(lanes)
    if not voices:
        raise ValueError("no notes in the file")
    end_all = max(lane[-1][1] for lane in voices)
    out = []
    for lane in voices:
        seq, at = [], 0
        for s, e, key in lane:
            if s > at:
                seq.append((0, s - at))
            seq.append((fold(key), e - s))
            at = e
        if end_all > at:
            seq.append((0, end_all - at))
        mean = sum(m for m, _ in seq if m) / max(1, sum(1 for m, _ in seq if m))
        out.append((mean, seq))
    out.sort(key=lambda v: -v[0])
    return [seq for _, seq in out], bpm
