"""Checks for the jingle host tools: python tools/jingle/test_jingle.py (stdlib unittest, no board)."""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import jingle  # noqa: E402
import midi  # noqa: E402
import score  # noqa: E402
import songs  # noqa: E402


def _vlq(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append((n & 0x7F) | 0x80)
        n >>= 7
    return bytes(reversed(out))


def _track(events, tempo=None):
    """events: [(abs tick, 'on'|'off'|'prog', key or program, channel)] -> one MTrk chunk."""
    body = b"" if tempo is None else b"\x00\xFF\x51\x03" + tempo.to_bytes(3, "big")
    at = 0
    order = {"prog": 0, "off": 1, "on": 2}
    for tick, kind, value, channel in sorted(events, key=lambda e: (e[0], order[e[1]])):
        body += _vlq(tick - at)
        if kind == "prog":
            body += bytes([0xC0 | channel, value])
        else:
            body += bytes([(0x90 if kind == "on" else 0x80) | channel, value, 90 if kind == "on" else 0])
        at = tick
    body += b"\x00\xFF\x2F\x00"
    return b"MTrk" + struct.pack(">I", len(body)) + body


def _smf(events, ppq=480, tempo=500000):
    """events: [(abs tick, 'on'|'off', key)] on channel 0 of one track, after a tempo meta."""
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, ppq) + _track([e + (0,) for e in events], tempo)


def _smf_tracks(tracks, ppq=480, tempo=500000):
    """tracks: [[(abs tick, kind, value, channel)]], format 1; the tempo in the first track."""
    chunks = b"".join(_track(t, tempo if i == 0 else None) for i, t in enumerate(tracks))
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), ppq) + chunks


def _notes(channel, keys_at, length=480):
    """[(tick, key)] -> on/off events of `length` file ticks on one channel."""
    out = []
    for tick, key in keys_at:
        out += [(tick, "on", key, channel), (tick + length, "off", key, channel)]
    return out


class ScoreText(unittest.TestCase):
    def test_roundtrip_and_ticks_carry(self):
        text = score.render([(60, 4), (62, 4), (64, 8), (0, 4), (0, 4), (67, 4)])
        self.assertEqual(text, "c4 d4 e4:8 r g4:4")
        self.assertEqual(score.total_ticks(text), 28)
        self.assertEqual([m for m, _ in score.parse(text)], [60, 62, 64, 0, 67])

    def test_bad_tokens_are_refused_like_the_node_does(self):
        for bad in ("b1", "c8", "x4", "c4:0", "c4:", "c4:1000", "b", "k:0", "@tuba", "@", "K"):
            with self.assertRaises(ValueError, msg=bad):
                score.parse(bad)

    def test_parts_cut_on_token_boundaries(self):
        text = " ".join(["c4:4"] * 100)
        parts = score.parts(text, 50)
        self.assertTrue(all(len(p) <= 50 for p in parts))
        self.assertEqual(" ".join(parts), text)

    def test_parts_keep_the_instrument_in_part_0(self):
        text = score.render([(60, 4)] * 100, "brass")
        parts = score.parts(text, 50)
        self.assertTrue(parts[0].startswith("@brass "))
        self.assertFalse(any("@" in p for p in parts[1:]))
        # The last instrument wins; parts moves it to the front without changing the voice.
        moved = score.parts("c4 d4 @flute e4 @reed", 200)
        self.assertEqual(moved, ["@reed c4 d4 e4"])
        self.assertEqual(score.checksum(moved[0]), score.checksum("c4 d4 @flute e4 @reed"))

    def test_checksum_sees_pitch(self):
        self.assertNotEqual(score.checksum("c4 d4"), score.checksum("c4 e4"))

    def test_a_sine_voice_keeps_its_old_crc(self):
        # The checksum as it was before instruments: no id goes in for sine.
        def old(text):
            h = 2166136261
            for midi_, ticks in score.parse(text):
                for byte in (midi_, ticks & 0xFF, ticks >> 8):
                    h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
            return ((h >> 16) ^ (h & 0xFFFF)) & 0xFFFF

        text = "e5:4 e5 e5:8 r:4 g5 c5:6 d5:2"
        self.assertEqual(score.checksum(text), old(text))
        self.assertEqual(score.checksum("@sine " + text), old(text))
        self.assertEqual(score.checksum_of(score.parse(text)), old(text))

    def test_the_instrument_changes_the_crc(self):
        text = "c4 d4 e4"
        crcs = {score.checksum("@%s %s" % (inst, text)) for inst in score.INSTRUMENTS}
        self.assertEqual(len(crcs), len(score.INSTRUMENTS))
        # The id is folded in first: h = (offset ^ id) * prime, then the notes as before.
        h = ((2166136261 ^ 4) * 16777619) & 0xFFFFFFFF
        for byte in (60, 4, 0, 62, 4, 0, 64, 4, 0):
            h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
        self.assertEqual(score.checksum("@brass " + text), ((h >> 16) ^ (h & 0xFFFF)) & 0xFFFF)

    def test_instrument_token_anywhere_last_wins_and_takes_no_time(self):
        inst, notes = score.parse_voice("@flute c4:2 @bell d4")
        self.assertEqual(inst, "bell")
        self.assertEqual(notes, [(60, 2), (62, 2)])
        self.assertEqual(score.instrument_of("c4"), "sine")

    def test_drum_codes(self):
        self.assertEqual(score.parse("k:4 h:2 h s:4 o c t:1 r"),
                         [(1, 4), (3, 2), (3, 2), (2, 4), (4, 4), (5, 4), (6, 1), (0, 1)])
        self.assertEqual(score.render([(1, 4), (3, 2), (3, 2), (0, 2)], "drums"), "@drums k h:2 h r")
        self.assertEqual(score.parse("c c4"), [(5, 4), (60, 4)])  # c alone is the crash, c4 a pitch

    def test_a_long_drum_hit_is_not_repeated(self):
        text = score.render([(1, 300)])
        self.assertEqual(text, "k:256 r:44")
        self.assertEqual(score.total_ticks(text), 300)

    def test_fold_floors_per_instrument(self):
        self.assertEqual(score.MIN_MIDI, 36)
        self.assertEqual(score.fold(40), 52)            # sine: from 49
        self.assertEqual(score.fold(40, "flute"), 52)
        self.assertEqual(score.fold(40, "bass"), 40)    # harmonics carry: from 36
        self.assertEqual(score.fold(24, "string"), 36)
        self.assertEqual(score.fold(50, "bell"), 62)    # from 60
        self.assertEqual(score.fold(110, "bell"), 98)
        self.assertEqual(score.fold(0, "bell"), 0)
        self.assertEqual(score.fold(3, "bass"), 3)      # a drum code is not a pitch


class Songs(unittest.TestCase):
    def test_every_song_has_equal_voices_that_fit_a_node(self):
        for key, (_, make) in songs.SONGS.items():
            voices, bpm = make()
            self.assertEqual(len(voices), 12, key)
            self.assertTrue(30 <= bpm <= 300)
            totals = {sum(t for _, t in seq) for _, _, seq in voices}
            self.assertEqual(len(totals), 1, key)
            for role, inst, seq in voices:
                self.assertIn(inst, score.INSTRUMENTS)
                text = score.render(seq, inst)
                self.assertLessEqual(len(score.parse(text)), score.MAX_NOTES, "%s / %s" % (key, role))
                for m, _ in seq:
                    self.assertTrue(m == 0 or score.is_drum(m) or score.MIN_MIDI <= m <= score.MAX_MIDI)

    def test_jingle_bells_can_be_played_twice_in_a_row(self):
        voices, _ = songs.jingle_bells()
        longest = max(len(score.parse(score.render(seq))) for _, _, seq in voices)
        self.assertLessEqual(longest * 2, score.MAX_NOTES)  # jingle.py play --repeat 2

    def test_jingle_bells_drums_are_last_with_a_kick_on_1_and_3(self):
        voices, _ = songs.jingle_bells()
        self.assertEqual([inst for _, inst, _ in voices[-2:]], ["drums", "drums"])
        self.assertTrue(all(inst != "drums" for _, inst, _ in voices[:-2]))
        kick_hat = voices[-2][2]
        at, kicks = 0, []
        for m, t in kick_hat:
            if m == score.DRUMS["k"]:
                kicks.append(at % 16)
            at += t
        self.assertEqual(sorted(set(kicks)), [0, 8])


class Midi(unittest.TestCase):
    def read(self, data, **kw):
        with tempfile.NamedTemporaryFile(suffix=".mid", delete=False) as f:
            f.write(data)
        try:
            return midi.read(f.name, **kw)
        finally:
            os.unlink(f.name)

    def test_a_melody_becomes_one_voice_with_rests(self):
        # quarter notes at 480 ppq: c4 d4, a quarter rest, e4
        voices, bpm = self.read(_smf([(0, "on", 60), (480, "off", 60), (480, "on", 62), (960, "off", 62),
                                      (1440, "on", 64), (1920, "off", 64)]))
        self.assertEqual(bpm, 120)
        self.assertEqual(len(voices), 1)
        self.assertEqual(voices[0][0], "pluck")  # no program change: GM's piano
        self.assertEqual(score.render(voices[0][1]), "c4 d4 r e4")

    def test_a_chord_is_dealt_to_several_voices_highest_first(self):
        voices, _ = self.read(_smf([(0, "on", 60), (0, "on", 64), (0, "on", 67), (480, "off", 60),
                                    (480, "off", 64), (480, "off", 67)]))
        self.assertEqual(len(voices), 3)
        self.assertEqual([score.render(v) for _, v in voices], ["g4", "e4", "c4"])

    def test_notes_outside_the_speaker_fold_into_range(self):
        voices, _ = self.read(_smf([(0, "on", 24), (480, "off", 24)]))  # c1
        self.assertEqual(voices[0][1][0][0], score.MIN_MIDI)

    def test_tempo_comes_from_the_file(self):
        _, bpm = self.read(_smf([(0, "on", 60), (480, "off", 60)], tempo=400000))
        self.assertEqual(bpm, 150)

    def test_programs_map_to_instruments_and_fold_with_their_floor(self):
        tracks = [
            [(0, "prog", 56, 0)] + _notes(0, [(0, 72)]),   # trumpet
            [(0, "prog", 73, 1)] + _notes(1, [(0, 84)]),   # flute
            [(0, "prog", 33, 2)] + _notes(2, [(0, 40)]),   # finger bass: stays at 40
            [(0, "prog", 14, 3)] + _notes(3, [(0, 50)]),   # tubular bells: folds up to 62
            [(0, "prog", 47, 4)] + _notes(4, [(0, 45)]),   # timpani
            [(0, "prog", 100, 5)] + _notes(5, [(0, 40)]),  # an fx program: sine, folds to 52
        ]
        voices, _ = self.read(_smf_tracks(tracks))
        got = {inst: seq[0][0] for inst, seq in voices}
        self.assertEqual(got, {"brass": 72, "flute": 84, "bass": 40, "bell": 62, "timp": 45, "sine": 52})
        for program, inst in ((0, "pluck"), (25, "pluck"), (46, "pluck"), (41, "string"), (18, "organ"),
                              (66, "reed"), (79, "flute"), (60, "brass"), (52, "sine")):
            self.assertEqual(midi.instrument_of_program(program), inst, program)

    def test_channel_10_becomes_one_drum_voice_last(self):
        q = 120  # a sixteenth at 480 ppq
        drums = _notes(9, [(0, 36), (0, 42),             # kick + hat on one sixteenth: the kick wins
                           (4 * q, 38), (4 * q, 49),     # snare + crash: the crash wins
                           (6 * q, 42), (7 * q, 51),     # hat, ride (an open hat)
                           (8 * q, 45), (8 * q, 46),     # tom + open hat: the open hat wins
                           (10 * q, 81)], length=q)      # triangle: skipped
        tune = [(0, "prog", 40, 0)] + _notes(0, [(0, 60), (8 * q, 62)], length=8 * q)
        voices, _ = self.read(_smf_tracks([tune, drums]))
        self.assertEqual([inst for inst, _ in voices], ["string", "drums"])
        self.assertEqual(voices[1][1], [(1, 4), (5, 2), (3, 1), (4, 1), (4, 8)])
        self.assertEqual(sum(t for _, t in voices[1][1]), sum(t for _, t in voices[0][1]))
        self.assertEqual(score.render(voices[1][1], "drums"), "@drums k c:2 h:1 o o:8")

    def test_drum_priority_order(self):
        self.assertEqual(midi.drum_voice([(0, c) for c in (6, 3, 4, 1, 2, 5)], 4), [(5, 4)])
        self.assertEqual(midi.drum_voice([(0, 6), (0, 3)], 4), [(3, 4)])
        self.assertEqual(midi.drum_voice([(2, 1)], 6), [(0, 2), (1, 4)])

    def test_lanes_every_track_first_busiest_first(self):
        groups = {
            "a": (10, ["a0", "a1", "a2"]),
            "b": (30, ["b0", "b1"]),
            "c": (5, ["c0"]),
        }
        pick = lambda budget: [groups[k][1][r] for k, r in midi.choose_lanes(groups, budget)]  # noqa: E731
        self.assertEqual(pick(2), ["b0", "a0"])
        self.assertEqual(pick(3), ["b0", "a0", "c0"])
        self.assertEqual(pick(5), ["b0", "a0", "c0", "b1", "a1"])
        self.assertEqual(pick(None), ["b0", "a0", "c0", "b1", "a1", "a2"])

    def test_max_voices_keeps_the_drums_and_one_lane_per_track(self):
        chord = [(0, "prog", 48, 0)] + _notes(0, [(0, 60), (0, 64), (0, 67), (480, 60), (480, 64), (480, 67)])
        bass = [(0, "prog", 32, 1)] + _notes(1, [(0, 40)])
        drums = _notes(9, [(0, 36)])
        voices, _ = self.read(_smf_tracks([chord, bass, drums]), max_voices=3)
        self.assertEqual([inst for inst, _ in voices], ["string", "bass", "drums"])
        self.assertEqual(voices[0][1][0][0], 67)  # the chord's top lane: its highest note

    def test_voices_ordered_by_mean_pitch_with_drums_last(self):
        low = _notes(0, [(0, 40), (480, 41)])
        high = _notes(1, [(0, 80)])
        drums = _notes(9, [(0, 38)])
        voices, _ = self.read(_smf_tracks([drums, low, high]))
        self.assertEqual([seq[0][0] for _, seq in voices], [80, 40, 2])
        self.assertEqual(voices[-1][0], "drums")
        order = midi.order_voices([("drums", [], None), ("bass", [], 40.0), ("flute", [], 80.0)])
        self.assertEqual([v[0] for v in order], ["flute", "bass", "drums"])

    def test_bar_window_cuts_and_ends_on_a_bar_line(self):
        bar = 4 * 480
        events = _notes(0, [(0, 60), (bar, 62), (2 * bar, 64), (3 * bar, 65)])
        voices, _ = self.read(_smf_tracks([events]), bars=(1, 3))
        self.assertEqual(len(voices), 1)
        self.assertEqual(voices[0][1], [(62, 4), (0, 12), (64, 4), (0, 12)])
        open_end, _ = self.read(_smf_tracks([events]), bars=(3, None))
        self.assertEqual(open_end[0][1], [(65, 4), (0, 12)])
        with self.assertRaises(ValueError):
            self.read(_smf_tracks([events]), bars=(10, 12))

    def test_bpm_is_the_tempo_at_the_window(self):
        bar = 4 * 480
        body = (b"\x00\xFF\x51\x03" + (500000).to_bytes(3, "big") + _vlq(bar) + b"\xFF\x51\x03"
                + (400000).to_bytes(3, "big") + b"\x00\x90\x3C\x5A" + _vlq(480) + b"\x80\x3C\x00\x00\xFF\x2F\x00")
        data = b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(body)) + body
        self.assertEqual(self.read(data)[1], 120)
        self.assertEqual(self.read(data, bars=(1, 2))[1], 150)


class Pace(unittest.TestCase):
    def test_schedule_slows_down_per_resend(self):
        self.assertEqual(jingle.PACE_S, 0.25)
        self.assertEqual(jingle.RESEND_PACES_S, (0.8, 1.5, 2.5))

    def test_misses_check_crc_and_note_count(self):
        text = "@brass c4 d4 e4"
        crc = "%X" % score.checksum(text)
        expected = {"R1": text, "R2": text, "R3": text, "R4": text}
        have = {
            "R1": {"crc": crc, "notes": "3", "next_part": "1"},
            "R2": {"crc": "%X" % score.checksum("c4 d4 e4"), "notes": "3"},  # sine: the instrument is missing
            "R3": {"crc": crc, "notes": "2"},
        }
        self.assertEqual(jingle.misses(expected, have), ["R2", "R3", "R4"])

    def test_the_lost_part_is_read_from_the_replies(self):
        lines = ["NET reply from=R12 seq=4 part=0 JINGLE load part=0 notes=40 ticks=200 crc=1A2B",
                 "NET reply from=R12 seq=6 part=0 JINGLE ERR load_gap expected=1 got=2",
                 "NET reply from=R12 seq=7 part=0 JINGLE ERR load_gap expected=-1 got=3",
                 "something else"]
        self.assertEqual(jingle.load_gaps(lines), {"R12": (1, 2)})
        note = jingle.miss_note("R12", {"next_part": "-1", "notes": "40", "crc": "1A2B"}, 5, (1, 2))
        self.assertIn("next_part=-1 of 5", note)
        self.assertIn("part 1 lost", note)
        self.assertIn("no STATUS", jingle.miss_note("R9", None, 5))

    def test_light_command(self):
        self.assertEqual(jingle.light_command(), "NET * JINGLE LIGHT")
        self.assertEqual(jingle.light_command(hold=55, decay=1200, save=True),
                         "NET * JINGLE LIGHT hold=55 decay=1200 save")
        self.assertEqual(jingle.light_command(rest=0, idle=100), "NET * JINGLE LIGHT rest=0 idle=100")
        with self.assertRaises(ValueError):
            jingle.light_command(decay=10)
        with self.assertRaises(ValueError):
            jingle.light_command(hold=101)

    def test_bars_argument(self):
        self.assertEqual(jingle.parse_bars("0-20"), (0, 20))
        self.assertEqual(jingle.parse_bars("8-"), (8, None))
        for bad in ("20", "5-5", "a-3"):
            with self.assertRaises(Exception):
                jingle.parse_bars(bad)


if __name__ == "__main__":
    unittest.main()
