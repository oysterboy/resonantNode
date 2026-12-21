# 04_tryout-0-rc6

tryout-0-rc6 (2026-12-19, owner, in the room): the fine pitch shift. The nodes' saved state (tryout-0-rc1 with 2026-12-19's stored values: B 550 / 1200, minimums 30 / 30) - range 1850-3150 Hz on a 50 Hz grid, answers any pitch and glides toward it (answer_reach_hz 0), listen width 1, idle call blocked 1 s after hearing, light 20 -> 200 across the range - with tryout-g-rc6's call and timing: the long call, wait 150, spread 1200, chain 15, plateau 15, start 100, rest 25 s, idle call after 8 s. No switch rule (defaults 100 / 0 / 0): the pitch moves by the glide. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-0-rc6.preset`; set up with `roomsetup.py shift`
- Setup 2026-12-21 05:20:13, recording 2026-12-21 05:23:52 to 2026-12-21 06:03:53 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
13914 events, 5775 calls (1868 idle, 3907 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 24; calls per chain median 168 max 1307; nodes per chain median 12 max 12; length median 56.6 s max 542.7 s
answers within 2 s of a call: mean 3.25; share of calls with 0 / 1 / 2+ answers: 5 / 12 / 81 %
R1: idle 168, answers 314, heard 489 (c314 f47 r116 w12), rests 29, moves g65 s30 w36
R10: idle 137, answers 334, heard 562 (c334 f21 r184 w23), rests 28, moves g95 s28 w32
R11: idle 126, answers 371, heard 589 (c371 f7 r189 w22), rests 33, moves g99 s33 w26
R12: idle 154, answers 314, heard 467 (c314 f3 r116 w34), rests 24, moves g88 s21 w57
R2: idle 168, answers 308, heard 400 (c308 r85 w7), rests 20, moves g75 s20 w66
R3: idle 161, answers 331, heard 458 (c331 r116 w11), rests 25, moves g74 s23 w48
R4: idle 161, answers 330, heard 480 (c330 f2 r132 w16), rests 24, moves g93 s25 w42
R5: idle 159, answers 294, heard 455 (c293 f34 r113 w15), rests 23, moves g80 s22 w46
R6: idle 177, answers 309, heard 404 (c309 f2 r78 w15), rests 16, moves g88 s17 w62
R7: idle 159, answers 322, heard 525 (c322 f41 r149 w13), rests 30, moves g73 s30 w38
R8: idle 130, answers 382, heard 730 (c383 f4 r309 w34), rests 41, moves g104 s40 w26
R9: idle 168, answers 298, heard 412 (c298 f11 r94 w9), rests 18, moves g73 s19 w63

```
