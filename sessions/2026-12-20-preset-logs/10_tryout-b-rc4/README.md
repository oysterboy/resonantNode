# 10_tryout-b-rc4

tryout-b-rc4 (2026-12-14, owner, in the room): tryout-b-rc3 with the idle light set by eye: floor 30, top 33 (25 / 35): brighter at rest, breathing less.

- Preset: `tools/bench/presets/tryout-b-rc4.preset`; set up with `roomsetup.py shift --preset tryout-b-rc4 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 05:59:19, recording 2026-12-20 06:03:08 to 2026-12-20 06:43:09 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
24415 events, 9587 calls (83 idle, 9504 answers) over 39.8 min, 12 nodes
chains (calls < 3.0 s apart): 38; calls per chain median 187 max 991; nodes per chain median 12 max 12; length median 33.4 s max 187.8 s
answers within 2 s of a call: mean 8.89; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 7, answers 768, heard 1227 (c770 d116 f27 r285 w27 y2), rests 46, moves 0
R10: idle 7, answers 749, heard 1121 (c750 d107 f5 r254 w4 y1), rests 42, moves 0
R11: idle 9, answers 816, heard 1252 (c816 d110 f8 r316 w2), rests 48, moves 0
R12: idle 11, answers 787, heard 1210 (c787 d124 f7 r285 w7), rests 46, moves 0
R2: idle 5, answers 758, heard 1064 (c760 d100 f2 r197 w3 y2), rests 41, moves 0
R3: idle 7, answers 767, heard 1142 (c767 d136 f6 r228 w5), rests 43, moves 0
R4: idle 11, answers 794, heard 1211 (c795 d114 f5 r293 w3 y1), rests 46, moves 0
R5: idle 7, answers 799, heard 1140 (c799 d95 f3 r240 w3), rests 45, moves 0
R6: idle 3, answers 804, heard 1214 (c805 d118 f10 r274 w6 y1), rests 47, moves 0
R7: idle 7, answers 819, heard 1212 (c820 d124 f5 r261 w1 y1), rests 51, moves 0
R8: idle 3, answers 846, heard 1300 (c846 d127 f17 r307 w3), rests 53, moves 0
R9: idle 6, answers 797, heard 1181 (c797 d117 f2 r261 w4), rests 46, moves 0

```
