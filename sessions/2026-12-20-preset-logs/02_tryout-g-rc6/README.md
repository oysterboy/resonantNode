# 02_tryout-g-rc6

tryout-g-rc6 (2026-12-19, owner, in the room): tryout-g-rc5 with the switch rule: after a chain a node changes pitch with chance 20 %, held for its next idle call and only after 30 s without hearing a call (behavior.switch_*); rest 25 s, idle call 8 s after silence and 8 s after hearing, random rest scatter (base_scatter_bins 0). Red 2500 / blue 2750, long call. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-g-rc6.preset`; set up with `roomsetup.py two`
- Setup 2026-12-20 00:07:47, recording 2026-12-20 00:12:08 to 2026-12-20 00:52:09 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
15478 events, 3473 calls (593 idle, 2880 answers) over 40.0 min, 12 nodes
chains (calls < 3.0 s apart): 170; calls per chain median 11 max 66; nodes per chain median 5 max 12; length median 6.3 s max 40.4 s
answers within 2 s of a call: mean 3.68; share of calls with 0 / 1 / 2+ answers: 9 / 13 / 77 %
R1: idle 48, answers 396, heard 783 (c396 f7 o22 r329 w29), rests 48, moves 0
R10: idle 54, answers 356, heard 869 (c356 f4 o80 r385 w44), rests 47, moves g1
R11: idle 28, answers 403, heard 1138 (c404 f5 o35 r645 w49), rests 53, moves 0
R12: idle 59, answers 2, heard 1091 (c2 o764 r325), rests 34, moves 0
R2: idle 74, answers 364, heard 641 (c365 o34 r219 w23), rests 38, moves 0
R3: idle 69, answers 237, heard 793 (c237 f3 o276 r268 w9), rests 32, moves g1
R4: idle 32, answers 210, heard 1193 (c210 f4 o371 r566 w42), rests 46, moves g1
R5: idle 63, answers 63, heard 874 (c63 f3 o590 r211 w7), rests 26, moves 0
R6: idle 62, answers 393, heard 775 (c393 f1 o18 r332 w31), rests 44, moves 0
R7: idle 24, answers 19, heard 1196 (c19 o750 r427), rests 36, moves 0
R8: idle 15, answers 53, heard 1483 (c53 f2 o718 r701 w9), rests 42, moves 0
R9: idle 65, answers 384, heard 677 (c384 f9 o17 r253 w14), rests 43, moves 0

```
