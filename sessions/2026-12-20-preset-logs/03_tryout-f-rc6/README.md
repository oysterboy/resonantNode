# 03_tryout-f-rc6

tryout-f-rc6 (2026-12-19, owner, in the room): tryout-g-rc6 on three pitches, 2500 / 2750 / 3000 Hz (band_range_high_hz 3000), light red / magenta / blue (hue 0 -> 240; red-green-blue needs a firmware change, the hue blends the short way round). Long call, switch rule, rest 25 s, idle calls 8 s. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-f-rc6.preset`; set up with `roomsetup.py three`
- Setup 2026-12-20 00:52:14, recording 2026-12-20 00:56:29 to 2026-12-20 01:36:30 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
13029 events, 2806 calls (806 idle, 2000 answers) over 39.9 min, 12 nodes
chains (calls < 3.0 s apart): 168; calls per chain median 11 max 65; nodes per chain median 5 max 12; length median 6.4 s max 41.4 s
answers within 2 s of a call: mean 2.09; share of calls with 0 / 1 / 2+ answers: 14 / 29 / 55 %
R1: idle 57, answers 21, heard 974 (c20 f2 o715 r237), rests 32, moves 0
R10: idle 99, answers 235, heard 675 (c235 f2 o200 r219 w19), rests 25, moves g2
R11: idle 22, answers 53, heard 1235 (c53 f1 o688 r492 w1), rests 38, moves g1
R12: idle 78, answers 147, heard 588 (c147 o334 r99 w8), rests 18, moves 0
R2: idle 76, answers 346, heard 580 (c345 f1 o65 r160 w9), rests 36, moves 0
R3: idle 98, answers 89, heard 732 (c89 f6 o491 r142 w4), rests 19, moves w1
R4: idle 49, answers 214, heard 893 (c214 f2 o351 r313 w13), rests 34, moves g2
R5: idle 56, answers 322, heard 727 (c322 f2 o135 r260 w8), rests 39, moves g2
R6: idle 92, answers 39, heard 730 (c39 o574 r117), rests 19, moves w1
R7: idle 77, answers 99, heard 754 (c99 f2 o485 r167 w1), rests 17, moves g1
R8: idle 12, answers 287, heard 1431 (c288 f12 o257 r825 w49), rests 53, moves g4
R9: idle 90, answers 148, heard 548 (c148 o331 r65 w4), rests 12, moves 0

```
