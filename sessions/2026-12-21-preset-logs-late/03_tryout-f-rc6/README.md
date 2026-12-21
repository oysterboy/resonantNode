# 03_tryout-f-rc6

tryout-f-rc6 (2026-12-19, owner, in the room): tryout-g-rc6 on three pitches, 2500 / 2750 / 3000 Hz (band_range_high_hz 3000), light red / magenta / blue (hue 0 -> 240; red-green-blue needs a firmware change, the hue blends the short way round). Long call, switch rule, rest 25 s, idle calls 8 s. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-f-rc6.preset`; set up with `roomsetup.py three`
- Setup 2026-12-21 04:35:47, recording 2026-12-21 04:40:10 to 2026-12-21 05:20:11 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
12210 events, 2780 calls (931 idle, 1849 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 199; calls per chain median 11 max 47; nodes per chain median 5 max 12; length median 5.1 s max 26.1 s
answers within 2 s of a call: mean 2.32; share of calls with 0 / 1 / 2+ answers: 17 / 22 / 60 %
R1: idle 78, answers 69, heard 834 (c69 f55 o506 r202 w2), rests 23, moves 0
R10: idle 72, answers 96, heard 746 (c96 f2 o504 r128 w16), rests 17, moves g2
R11: idle 39, answers 68, heard 949 (c68 f2 o620 r258 w1), rests 28, moves 0
R12: idle 83, answers 119, heard 719 (c119 f1 o443 r152 w4), rests 23, moves g2
R2: idle 138, answers 214, heard 448 (c214 o167 r62 w5), rests 12, moves 0
R3: idle 91, answers 105, heard 732 (c105 f1 o459 r157 w10), rests 16, moves g1
R4: idle 31, answers 243, heard 1043 (c243 f4 o345 r429 w22), rests 40, moves g4
R5: idle 69, answers 140, heard 737 (c139 f2 o437 r155 w4), rests 20, moves g1
R6: idle 80, answers 253, heard 683 (c253 f6 o210 r198 w16), rests 25, moves 0
R7: idle 86, answers 66, heard 734 (c66 f1 o549 r115 w3), rests 14, moves 0
R8: idle 23, answers 289, heard 1114 (c290 f8 o261 r517 w38), rests 48, moves g1
R9: idle 141, answers 187, heard 404 (c188 f3 o172 r32 w9), rests 8, moves g1 w1

```
