# 02_tryout-g-rc6

tryout-g-rc6 (2026-12-19, owner, in the room): tryout-g-rc5 with the switch rule: after a chain a node changes pitch with chance 20 %, held for its next idle call and only after 30 s without hearing a call (behavior.switch_*); rest 25 s, idle call 8 s after silence and 8 s after hearing, random rest scatter (base_scatter_bins 0). Red 2500 / blue 2750, long call. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-g-rc6.preset`; set up with `roomsetup.py two`
- Setup 2026-12-20 20:30:56, recording 2026-12-20 20:35:19 to 2026-12-20 21:15:21 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
17530 events, 3903 calls (451 idle, 3452 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 140; calls per chain median 23 max 130; nodes per chain median 6 max 12; length median 10.1 s max 62.2 s
answers within 2 s of a call: mean 4.03; share of calls with 0 / 1 / 2+ answers: 5 / 11 / 82 %
R1: idle 44, answers 261, heard 1059 (c262 f4 o276 r496 w21), rests 43, moves g1
R10: idle 36, answers 350, heard 1227 (c350 f6 o119 r678 w74), rests 54, moves g1
R11: idle 18, answers 389, heard 1195 (c390 f6 o92 r664 w43), rests 54, moves 0
R12: idle 41, answers 333, heard 1002 (c333 f3 o141 r475 w50), rests 49, moves g1
R2: idle 57, answers 363, heard 767 (c363 f1 o82 r308 w13), rests 38, moves 0
R3: idle 31, answers 405, heard 1095 (c405 o60 r605 w25), rests 50, moves 0
R4: idle 24, answers 87, heard 1215 (c88 f5 o629 r487 w6), rests 38, moves 0
R5: idle 64, answers 83, heard 929 (c83 f3 o556 r284 w3), rests 28, moves 0
R6: idle 51, answers 365, heard 990 (c365 f1 o95 r495 w34), rests 47, moves g2
R7: idle 21, answers 352, heard 1107 (c352 f5 o157 r570 w23), rests 50, moves g1
R8: idle 11, answers 79, heard 1609 (c81 f3 o684 r823 w18), rests 48, moves 0
R9: idle 53, answers 385, heard 881 (c385 f4 o56 r416 w20), rests 46, moves 0

```
