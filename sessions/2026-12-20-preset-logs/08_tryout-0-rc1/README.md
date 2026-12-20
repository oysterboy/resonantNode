# 08_tryout-0-rc1

tryout-0-rc1 (renamed 2026-12-12 from tryout_chirp_rc2, owner): the base of the tryout-<letter> presets, the state stored on R1 to R12; a, b, c, ... derive from it. Since 2026-12-19 it is the base of the stored state only: the short call, minimums 30/30, B (550 / 1200) and each node's onset table are stored on top (notes_manual.md, "Where a value comes from").

- Preset: `tools/bench/presets/tryout-0-rc1.preset`; set up with `roomsetup.py shift --preset tryout-0-rc1 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 04:31:48, recording 2026-12-20 04:35:13 to 2026-12-20 05:15:14 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
12596 events, 5860 calls (226 idle, 5634 answers) over 39.9 min, 12 nodes
chains (calls < 3.0 s apart): 65; calls per chain median 43 max 440; nodes per chain median 12 max 12; length median 15.1 s max 136.4 s
answers within 2 s of a call: mean 5.58; share of calls with 0 / 1 / 2+ answers: 1 / 1 / 96 %
R1: idle 14, answers 557, heard 665 (c558 d51 f27 r20 w8 y1), rests 5, moves g18 s4 w3
R10: idle 25, answers 450, heard 517 (c450 d47 f1 r3 w15 y1), rests 4, moves g12 s4 w5
R11: idle 16, answers 488, heard 564 (c490 d47 f4 r8 w13 y2), rests 4, moves g16 s4 w2
R12: idle 17, answers 491, heard 554 (c491 d43 f5 r4 w11), rests 4, moves g11 s4 w4
R2: idle 14, answers 500, heard 558 (c501 d53 r2 w1 y1), rests 3, moves g8 s3
R3: idle 24, answers 405, heard 460 (c407 d38 r6 w7 y2), rests 1, moves g9 s1 w4
R4: idle 12, answers 457, heard 540 (c458 d66 f2 r1 w12 y1), rests 3, moves g17 s3
R5: idle 13, answers 490, heard 553 (c491 d54 f1 r2 w4 y1), rests 3, moves g14 s3 w2
R6: idle 24, answers 333, heard 380 (c334 d40 w5 y1), rests 0, moves g2 w6
R7: idle 31, answers 457, heard 528 (c460 d46 f3 r7 w9 y3), rests 4, moves g19 s3 w9
R8: idle 21, answers 530, heard 611 (c531 d54 f1 r8 w16 y1), rests 5, moves g21 s4 w2
R9: idle 15, answers 476, heard 537 (c477 d45 f3 r4 w7 y1), rests 3, moves g9 s3 w1

```
