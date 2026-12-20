# 04_tryout-0-rc6

tryout-0-rc6 (2026-12-19, owner, in the room): the fine pitch shift. The nodes' saved state (tryout-0-rc1 with 2026-12-19's stored values: B 550 / 1200, minimums 30 / 30) - range 1850-3150 Hz on a 50 Hz grid, answers any pitch and glides toward it (answer_reach_hz 0), listen width 1, idle call blocked 1 s after hearing, light 20 -> 200 across the range - with tryout-g-rc6's call and timing: the long call, wait 150, spread 1200, chain 15, plateau 15, start 100, rest 25 s, idle call after 8 s. No switch rule (defaults 100 / 0 / 0): the pitch moves by the glide. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-0-rc6.preset`; set up with `roomsetup.py shift`
- Setup 2026-12-20 01:36:37, recording 2026-12-20 01:40:08 to 2026-12-20 02:20:09 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
13471 events, 5655 calls (1905 idle, 3750 answers) over 40.0 min, 12 nodes
chains (calls < 3.0 s apart): 28; calls per chain median 167 max 638; nodes per chain median 12 max 12; length median 69.6 s max 270.1 s
answers within 2 s of a call: mean 3.24; share of calls with 0 / 1 / 2+ answers: 6 / 13 / 79 %
R1: idle 145, answers 328, heard 511 (c330 f29 r136 w16), rests 37, moves g67 s34 w31
R10: idle 165, answers 318, heard 470 (c319 f3 r119 w29), rests 27, moves g94 s26 w58
R11: idle 151, answers 327, heard 515 (c327 f8 r158 w22), rests 29, moves g90 s27 w46
R12: idle 180, answers 268, heard 346 (c268 f1 r61 w16), rests 18, moves g71 s17 w79
R2: idle 169, answers 292, heard 415 (c292 f15 r95 w13), rests 22, moves g65 s22 w69
R3: idle 156, answers 337, heard 472 (c337 f3 r125 w7), rests 22, moves g91 s22 w50
R4: idle 168, answers 304, heard 440 (c304 f26 r96 w14), rests 25, moves g86 s24 w51
R5: idle 144, answers 338, heard 457 (c337 f11 r101 w8), rests 28, moves g83 s27 w44
R6: idle 164, answers 262, heard 329 (c262 f2 r57 w8), rests 14, moves g81 s12 w68
R7: idle 153, answers 331, heard 474 (c331 f3 r125 w15), rests 25, moves g105 s24 w44
R8: idle 130, answers 356, heard 765 (c356 f29 r345 w35), rests 40, moves g86 s38 w29
R9: idle 180, answers 289, heard 398 (c289 f13 r77 w19), rests 17, moves g74 s15 w70

```
