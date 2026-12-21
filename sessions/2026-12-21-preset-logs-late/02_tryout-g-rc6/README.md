# 02_tryout-g-rc6

tryout-g-rc6 (2026-12-19, owner, in the room): tryout-g-rc5 with the switch rule: after a chain a node changes pitch with chance 20 %, held for its next idle call and only after 30 s without hearing a call (behavior.switch_*); rest 25 s, idle call 8 s after silence and 8 s after hearing, random rest scatter (base_scatter_bins 0). Red 2500 / blue 2750, long call. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-g-rc6.preset`; set up with `roomsetup.py two`
- Setup 2026-12-21 03:51:23, recording 2026-12-21 03:55:44 to 2026-12-21 04:35:45 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
16475 events, 3667 calls (513 idle, 3154 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 146; calls per chain median 19 max 88; nodes per chain median 6 max 12; length median 8.5 s max 50.4 s
answers within 2 s of a call: mean 3.65; share of calls with 0 / 1 / 2+ answers: 7 / 13 / 78 %
R1: idle 35, answers 409, heard 1036 (c411 f4 o22 r543 w56), rests 56, moves 0
R10: idle 49, answers 43, heard 1152 (c43 f1 o678 r423 w7), rests 39, moves 0
R11: idle 27, answers 386, heard 1121 (c386 f12 o73 r611 w39), rests 54, moves 0
R12: idle 56, answers 36, heard 1087 (c36 o694 r356 w1), rests 36, moves 0
R2: idle 60, answers 377, heard 731 (c377 o48 r299 w7), rests 38, moves 0
R3: idle 63, answers 251, heard 867 (c251 f1 o271 r332 w12), rests 35, moves g2
R4: idle 19, answers 60, heard 1408 (c60 f2 o692 r649 w5), rests 43, moves 0
R5: idle 43, answers 310, heard 989 (c309 f3 o194 r466 w17), rests 43, moves g1
R6: idle 46, answers 387, heard 874 (c388 f7 o38 r418 w23), rests 46, moves 0
R7: idle 43, answers 376, heard 906 (c376 f23 o65 r413 w29), rests 51, moves g1
R8: idle 19, answers 127, heard 1345 (c127 f1 o563 r636 w18), rests 45, moves g4
R9: idle 53, answers 392, heard 754 (c393 f3 o38 r302 w18), rests 44, moves 0

```
