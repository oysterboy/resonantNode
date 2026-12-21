# 03_tryout-f-rc6

tryout-f-rc6 (2026-12-19, owner, in the room): tryout-g-rc6 on three pitches, 2500 / 2750 / 3000 Hz (band_range_high_hz 3000), light red / magenta / blue (hue 0 -> 240; red-green-blue needs a firmware change, the hue blends the short way round). Long call, switch rule, rest 25 s, idle calls 8 s. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-f-rc6.preset`; set up with `roomsetup.py three`
- Setup 2026-12-20 21:15:29, recording 2026-12-20 21:19:56 to 2026-12-20 21:59:57 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
14218 events, 3153 calls (614 idle, 2539 answers) over 40.0 min, 12 nodes
chains (calls < 3.0 s apart): 192; calls per chain median 7 max 64; nodes per chain median 4 max 12; length median 4.5 s max 26.8 s
answers within 2 s of a call: mean 3.49; share of calls with 0 / 1 / 2+ answers: 11 / 13 / 74 %
R1: idle 48, answers 44, heard 962 (c44 f7 o659 r250 w2), rests 26, moves 0
R10: idle 74, answers 343, heard 744 (c343 f7 o62 r297 w35), rests 38, moves 0
R11: idle 22, answers 25, heard 1212 (c25 o759 r427 w1), rests 38, moves 0
R12: idle 65, answers 352, heard 736 (c352 f4 o80 r276 w24), rests 39, moves w1
R2: idle 72, answers 328, heard 618 (c328 o124 r155 w11), rests 22, moves 0
R3: idle 51, answers 329, heard 837 (c329 f1 o146 r338 w23), rests 37, moves g2
R4: idle 32, answers 38, heard 1017 (c38 f1 o703 r272 w3), rests 29, moves g1
R5: idle 59, answers 77, heard 809 (c76 f2 o579 r151 w1), rests 20, moves g2 s1
R6: idle 51, answers 361, heard 757 (c361 f4 o92 r273 w27), rests 38, moves 0
R7: idle 63, answers 215, heard 865 (c215 f2 o337 r295 w16), rests 36, moves g1 w1
R8: idle 13, answers 192, heard 1280 (c192 f8 o452 r597 w31), rests 49, moves g1
R9: idle 64, answers 235, heard 810 (c235 f2 o295 r256 w22), rests 35, moves g1

```
