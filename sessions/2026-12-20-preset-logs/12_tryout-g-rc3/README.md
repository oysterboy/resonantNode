# 12_tryout-g-rc3

tryout-g-rc3 (2026-12-14, owner, in the room): tryout-g-rc2 with the idle light set by eye: floor 30, top 33 (25 / 35): brighter at rest, breathing less.

- Preset: `tools/bench/presets/tryout-g-rc3.preset`; set up with `roomsetup.py shift --preset tryout-g-rc3 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 07:27:26, recording 2026-12-20 07:31:31 to 2026-12-20 08:11:32 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
15095 events, 4455 calls (260 idle, 4195 answers) over 39.9 min, 12 nodes
chains (calls < 3.0 s apart): 63; calls per chain median 50 max 271; nodes per chain median 9 max 12; length median 17.2 s max 89.1 s
answers within 2 s of a call: mean 5.35; share of calls with 0 / 1 / 2+ answers: 1 / 4 / 93 %
R1: idle 18, answers 376, heard 878 (c378 d47 f2 o383 r50 w16 y2), rests 11, moves s6
R10: idle 19, answers 410, heard 993 (c415 d32 f3 o442 r71 w25 y5), rests 16, moves s8
R11: idle 22, answers 443, heard 916 (c445 d28 f1 o356 r66 w18 y2), rests 15, moves g1 s9
R12: idle 28, answers 342, heard 860 (c342 d30 f2 o439 r43 w4), rests 12, moves s8
R2: idle 30, answers 266, heard 703 (c267 d23 o391 r17 w4 y1), rests 5, moves s3 w3
R3: idle 18, answers 320, heard 880 (c320 d26 f2 o476 r47 w9), rests 11, moves s6 w1
R4: idle 19, answers 397, heard 892 (c399 d33 f1 o379 r65 w13 y2), rests 12, moves g1 s5 w1
R5: idle 30, answers 318, heard 783 (c318 d23 f4 o378 r47 w12 y1), rests 9, moves s2 w1
R6: idle 21, answers 273, heard 864 (c275 d26 f3 o505 r49 w4 y2), rests 9, moves s5
R7: idle 18, answers 313, heard 862 (c316 d25 f1 o469 r40 w8 y3), rests 10, moves s3
R8: idle 19, answers 388, heard 935 (c390 d42 f2 o415 r59 w25 y2), rests 14, moves g1 s7
R9: idle 18, answers 349, heard 865 (c350 d31 f3 o416 r57 w7 y1), rests 11, moves g1 s2

```
