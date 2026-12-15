"""A Standard MIDI File as jingle voices: the 'partitur sent to the nodes'.

Reads format 0 and 1 files (stdlib only), quantizes notes to sixteenths, and deals the notes out to voices: one voice
per track and channel as written, and a chord or an overlap goes to an extra lane, since a node plays one tone at a
time. Each voice gets the instrument of its channel's GM program; channel 10 becomes one drum voice.

- `bars=(from, to)` cuts a window out of a long piece (bars counted from 0 in 4/4 of the file's division, `to`
  excluded, None for the end); the cut ends on a bar line.
- `max_voices` limits the voices: every track and channel gets its top lane before any gets a second one, the
  busiest (most notes in the window) first, so a limit keeps one line of each part before doubling any. The drum
  voice counts as one and is always kept.
- Order: pitched voices highest mean pitch first, the drum voice last, so with the nodes listed front to back the
  melody is at the front and the bass and drums at the back.
`bpm` is the tempo in effect at the window's start.
"""
import struct

from score import fold

# GM key -> drum code (score.DRUMS: k 1, s 2, h 3, o 4, c 5, t 6). Ride cymbals sound like a held open hat on
# a small speaker, so they share its code. Keys not listed (claps, cowbell, latin percussion) are skipped.
GM_DRUMS = {35: 1, 36: 1, 37: 2, 38: 2, 39: 2, 40: 2, 42: 3, 44: 3, 46: 4, 49: 5, 52: 5, 55: 5, 57: 5,
            51: 4, 53: 4, 59: 4, 41: 6, 43: 6, 45: 6, 47: 6, 48: 6, 50: 6}
# A node plays one hit per sixteenth: the one that marks the beat most survives.
DRUM_PRIORITY = {5: 0, 2: 1, 1: 2, 4: 3, 3: 4, 6: 5}  # c > s > k > o > h > t


def instrument_of_program(program):
    """GM program (0..127) -> jingle instrument name."""
    if program == 46:
        return "pluck"  # harp
    if program == 47:
        return "timp"
    if 0 <= program <= 7 or 24 <= program <= 31:
        return "pluck"  # piano and guitars: a struck or plucked string
    if 8 <= program <= 15:
        return "bell"
    if 16 <= program <= 23:
        return "organ"
    if 32 <= program <= 39:
        return "bass"
    if 40 <= program <= 51:
        return "string"
    if 56 <= program <= 63:
        return "brass"
    if 73 <= program <= 79:
        return "flute"
    if 64 <= program <= 72:
        return "reed"
    return "sine"


def _varlen(data, pos):
    value = 0
    while True:
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not byte & 0x80:
            return value, pos


def _events(data):
    """-> (division, notes, programs, tempos): notes [(track, channel, tick, key, velocity)] (velocity 0 = off),
    programs [(tick, channel, program)], tempos [(tick, us per quarter)]."""
    if data[:4] != b"MThd":
        raise ValueError("not a MIDI file")
    _fmt, ntracks, division = struct.unpack(">HHH", data[8:14])
    if division & 0x8000:
        raise ValueError("SMPTE time division is not supported")
    pos = 14
    notes, programs, tempos = [], [], []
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
                if mtype == 0x51 and mlen == 3:
                    tempos.append((tick, int.from_bytes(data[p2:p2 + 3], "big")))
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
                    notes.append((track, channel, tick, key, 0 if kind == 0x80 or vel == 0 else vel))
                    p += 2
                elif kind in (0xA0, 0xB0, 0xE0):
                    p += 2
                elif kind == 0xC0:
                    programs.append((tick, channel, data[p]))
                    p += 1
                else:  # 0xD0 channel pressure
                    p += 1
        pos += 8 + length
    return division, notes, programs, tempos


def _program_at(programs, channel, tick):
    """The channel's program at `tick` (a program change is per channel, whatever track carries it); before the
    first change the first one counts, and with none GM's default 0."""
    mine = sorted((t, prog) for t, ch, prog in programs if ch == channel)
    if not mine:
        return 0
    current = mine[0][1]
    for t, prog in mine:
        if t > tick:
            break
        current = prog
    return current


def lanes_of(notes):
    """[(start, end, key)] -> lanes without overlaps, the top lane first: on a shared start the highest key is dealt
    first, so a chord's top note (usually the tune) lands in the top lane."""
    lanes = []
    for s, e, key in sorted(notes, key=lambda n: (n[0], -n[2], n[1])):
        for lane in lanes:
            if lane[-1][1] <= s:
                lane.append((s, e, key))
                break
        else:
            lanes.append([(s, e, key)])
    return lanes


def choose_lanes(groups, budget):
    """groups: {key: (note count, [lane, ...] top lane first)} -> the chosen lanes, as (key, lane index). Round r
    takes lane r of every group, busiest group first, until `budget` lanes are taken (None: all)."""
    ranked = sorted(groups, key=lambda k: (-groups[k][0], k))
    chosen, r = [], 0
    while budget is None or len(chosen) < budget:
        took = False
        for k in ranked:
            if r < len(groups[k][1]) and (budget is None or len(chosen) < budget):
                chosen.append((k, r))
                took = True
        if not took:
            break
        r += 1
    return chosen


def drum_voice(hits, end):
    """hits [(sixteenth, code)] -> one voice: per sixteenth the hit of the highest priority, each lasting until the
    next hit (the last until `end`), a rest before the first."""
    best = {}
    for s, code in hits:
        if s not in best or DRUM_PRIORITY[code] < DRUM_PRIORITY[best[s]]:
            best[s] = code
    starts = sorted(best)
    seq = []
    if starts and starts[0] > 0:
        seq.append((0, starts[0]))
    for i, s in enumerate(starts):
        nxt = starts[i + 1] if i + 1 < len(starts) else end
        seq.append((best[s], nxt - s))
    return seq


def order_voices(voices):
    """[(instrument, seq, mean pitch or None for drums)] -> the room's order: highest mean pitch first, drums last."""
    pitched = sorted((v for v in voices if v[0] != "drums"), key=lambda v: -v[2])
    return pitched + [v for v in voices if v[0] == "drums"]


def read(path, bars=None, max_voices=None):
    """-> (voices, bpm): voices = [(instrument, [(midi or drum code, ticks), ...])], every voice the same total
    ticks."""
    with open(path, "rb") as f:
        data = f.read()
    division, events, programs, tempos = _events(data)
    bar_ticks = 4 * division  # 4/4 assumed: the file's time signature is not read
    win_from = bars[0] * bar_ticks if bars else 0
    win_to = bars[1] * bar_ticks if bars and bars[1] is not None else None

    def inside(tick):
        return tick >= win_from and (win_to is None or tick < win_to)

    def q(t):  # ticks of the file -> sixteenths from the window's start
        return round((t - win_from) * 4 / division)

    tempo = None
    for t, us in sorted(tempos):
        if tempo is None or t <= win_from:
            tempo = us
    bpm = round(60000000 / tempo) if tempo else 120
    win_len = q(win_to) if win_to is not None else None

    # Pitched notes per (track, channel); channel 10 (index 9) is the drum voice. A note that starts before the
    # window is left out: its start, the part that is heard, is not in the cut.
    notes, open_, hits = {}, {}, []
    for track, channel, tick, key, vel in sorted(events, key=lambda e: (e[2], e[4] != 0)):
        if channel == 9:
            if vel and key in GM_DRUMS and inside(tick):
                s = q(tick)
                if win_len is None or s < win_len:
                    hits.append((s, GM_DRUMS[key]))
            continue
        k = (track, channel)
        if vel:
            open_[(k, key)] = tick
        elif (k, key) in open_:
            start = open_.pop((k, key))
            if inside(start):
                notes.setdefault(k, []).append((start, tick, key))

    groups = {}
    for k, found in notes.items():
        quantized = []
        for start, end, key in found:
            s = q(start)
            if win_len is not None and s >= win_len:
                continue
            e = max(q(end), s + 1)
            if win_len is not None:
                e = min(e, win_len)
            quantized.append((s, e, key))
        if quantized:
            groups[k] = (len(quantized), lanes_of(quantized))
    if not groups and not hits:
        raise ValueError("no notes in the file" + (" in bars %d-%s" % (bars[0], bars[1]) if bars else ""))
    if max_voices is not None and max_voices < 1:
        raise ValueError("max_voices must be at least 1")
    budget = None if max_voices is None else max_voices - (1 if hits else 0)
    chosen = choose_lanes(groups, budget)

    end_all = max([groups[k][1][r][-1][1] for k, r in chosen] + [s + 1 for s, _ in hits])
    if bars:  # a cut ends on a bar line, so it loops and repeats in time
        end_all = -(-end_all // 16) * 16
        if win_len is not None:
            end_all = min(end_all, win_len)

    voices = []
    for k, r in chosen:
        track, channel = k
        lane = groups[k][1][r]
        instrument = instrument_of_program(_program_at(programs, channel, win_from + lane[0][0] * division // 4))
        seq, at = [], 0
        for s, e, key in lane:
            if s > at:
                seq.append((0, s - at))
            seq.append((fold(key, instrument), e - s))
            at = e
        if end_all > at:
            seq.append((0, end_all - at))
        mean = sum(key for _, _, key in lane) / len(lane)
        voices.append((instrument, seq, mean))
    if hits:
        voices.append(("drums", drum_voice(hits, end_all), None))
    return [(inst, seq) for inst, seq, _ in order_voices(voices)], bpm
