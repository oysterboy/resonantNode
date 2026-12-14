"""Checks for the jingle host tools: python tools/jingle/test_jingle.py (stdlib unittest, no board)."""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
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


def _smf(events, ppq=480, tempo=500000):
    """events: [(abs tick, 'on'|'off', key)] on channel 0 of one track, after a tempo meta."""
    body = b"\x00\xFF\x51\x03" + tempo.to_bytes(3, "big")
    at = 0
    for tick, kind, key in sorted(events, key=lambda e: (e[0], e[1] == "on")):
        body += _vlq(tick - at) + bytes([0x90 if kind == "on" else 0x80, key, 90 if kind == "on" else 0])
        at = tick
    body += b"\x00\xFF\x2F\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, ppq) + b"MTrk" + struct.pack(">I", len(body)) + body


class ScoreText(unittest.TestCase):
    def test_roundtrip_and_ticks_carry(self):
        text = score.render([(60, 4), (62, 4), (64, 8), (0, 4), (0, 4), (67, 4)])
        self.assertEqual(text, "c4 d4 e4:8 r g4:4")
        self.assertEqual(score.total_ticks(text), 28)
        self.assertEqual([m for m, _ in score.parse(text)], [60, 62, 64, 0, 67])

    def test_bad_tokens_are_refused_like_the_node_does(self):
        for bad in ("c2", "c8", "x4", "c4:0", "c4:", "c4:1000", "c"):
            with self.assertRaises(ValueError, msg=bad):
                score.parse(bad)

    def test_parts_cut_on_token_boundaries(self):
        text = " ".join(["c4:4"] * 100)
        parts = score.parts(text, 50)
        self.assertTrue(all(len(p) <= 50 for p in parts))
        self.assertEqual(" ".join(parts), text)

    def test_checksum_sees_pitch(self):
        self.assertNotEqual(score.checksum("c4 d4"), score.checksum("c4 e4"))


class Songs(unittest.TestCase):
    def test_every_song_has_equal_voices_that_fit_a_node(self):
        for key, (_, make) in songs.SONGS.items():
            voices, bpm = make()
            self.assertEqual(len(voices), 12, key)
            self.assertTrue(30 <= bpm <= 300)
            totals = {sum(t for _, t in seq) for _, seq in voices}
            self.assertEqual(len(totals), 1, key)
            for role, seq in voices:
                text = score.render(seq)
                self.assertLessEqual(len(score.parse(text)), score.MAX_NOTES, "%s / %s" % (key, role))
                for m, _ in seq:
                    self.assertTrue(m == 0 or score.MIN_MIDI <= m <= score.MAX_MIDI)

    def test_jingle_bells_can_be_played_twice_in_a_row(self):
        voices, _ = songs.jingle_bells()
        longest = max(len(score.parse(score.render(seq))) for _, seq in voices)
        self.assertLessEqual(longest * 2, score.MAX_NOTES)  # jingle.py play --repeat 2


class Midi(unittest.TestCase):
    def read(self, events, **kw):
        with tempfile.NamedTemporaryFile(suffix=".mid", delete=False) as f:
            f.write(_smf(events, **kw))
        try:
            return midi.read(f.name)
        finally:
            os.unlink(f.name)

    def test_a_melody_becomes_one_voice_with_rests(self):
        # quarter notes at 480 ppq: c4 d4, a quarter rest, e4
        voices, bpm = self.read([(0, "on", 60), (480, "off", 60), (480, "on", 62), (960, "off", 62),
                                 (1440, "on", 64), (1920, "off", 64)])
        self.assertEqual(bpm, 120)
        self.assertEqual(len(voices), 1)
        self.assertEqual(score.render(voices[0]), "c4 d4 r e4")

    def test_a_chord_is_dealt_to_several_voices_highest_first(self):
        voices, _ = self.read([(0, "on", 60), (0, "on", 64), (0, "on", 67), (480, "off", 60),
                               (480, "off", 64), (480, "off", 67)])
        self.assertEqual(len(voices), 3)
        self.assertEqual([score.render(v) for v in voices], ["g4", "e4", "c4"])

    def test_notes_outside_the_speaker_fold_into_range(self):
        voices, _ = self.read([(0, "on", 24), (480, "off", 24)])  # c1: far below 104 Hz
        self.assertGreaterEqual(voices[0][0][0], score.MIN_MIDI)

    def test_tempo_comes_from_the_file(self):
        _, bpm = self.read([(0, "on", 60), (480, "off", 60)], tempo=400000)
        self.assertEqual(bpm, 150)


if __name__ == "__main__":
    unittest.main()
