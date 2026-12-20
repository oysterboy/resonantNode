# 11_tryout-f-rc4

tryout-f-rc4 (2026-12-14, owner, in the room): tryout-f-rc3 with the idle light set by eye: floor 30, top 33 (25 / 35): brighter at rest, breathing less.

- Preset: `tools/bench/presets/tryout-f-rc4.preset`; set up with `roomsetup.py shift --preset tryout-f-rc4 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 06:43:15, recording 2026-12-20 06:47:21 to 2026-12-20 07:27:21 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
10532 events, 2661 calls (353 idle, 2308 answers) over 39.9 min, 12 nodes
chains (calls < 3.0 s apart): 94; calls per chain median 18 max 145; nodes per chain median 7 max 12; length median 8.5 s max 47.2 s
answers within 2 s of a call: mean 3.41; share of calls with 0 / 1 / 2+ answers: 5 / 12 / 81 %
R1: idle 30, answers 207, heard 745 (c212 d20 f2 o425 r40 w41 y5), rests 5, moves s2 w2
R10: idle 26, answers 168, heard 614 (c168 d21 o403 r15 w6 y1), rests 3, moves s2
R11: idle 30, answers 197, heard 661 (c198 d15 f2 o422 r14 w9 y1), rests 3, moves s3 w3
R12: idle 30, answers 73, heard 630 (c73 d8 o530 r15 w4), rests 2, moves g1 s1 w1
R2: idle 47, answers 178, heard 514 (c178 d16 o303 r8 w9), rests 3, moves s2 w8
R3: idle 13, answers 254, heard 744 (c254 d13 f3 o439 r31 w4), rests 6, moves s5 w1
R4: idle 26, answers 160, heard 670 (c160 d11 f1 o483 r10 w5), rests 2, moves g1 s1 w2
R5: idle 31, answers 236, heard 595 (c236 d25 o323 r5 w6), rests 4, moves s3 w2
R6: idle 36, answers 254, heard 608 (c255 d27 f2 o288 r28 w7 y1), rests 5, moves s1 w1
R7: idle 17, answers 324, heard 656 (c324 d25 f1 o282 r9 w15), rests 5, moves s2
R8: idle 23, answers 121, heard 843 (c121 d18 o667 r35 w2), rests 7, moves s4 w1
R9: idle 44, answers 136, heard 490 (c137 d15 o331 r1 w5 y1), rests 1, moves w6

```
