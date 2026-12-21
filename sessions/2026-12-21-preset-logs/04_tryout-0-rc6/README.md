# 04_tryout-0-rc6

tryout-0-rc6 (2026-12-19, owner, in the room): the fine pitch shift. The nodes' saved state (tryout-0-rc1 with 2026-12-19's stored values: B 550 / 1200, minimums 30 / 30) - range 1850-3150 Hz on a 50 Hz grid, answers any pitch and glides toward it (answer_reach_hz 0), listen width 1, idle call blocked 1 s after hearing, light 20 -> 200 across the range - with tryout-g-rc6's call and timing: the long call, wait 150, spread 1200, chain 15, plateau 15, start 100, rest 25 s, idle call after 8 s. No switch rule (defaults 100 / 0 / 0): the pitch moves by the glide. Needs firmware f62a763b or later.

- Preset: `tools/bench/presets/tryout-0-rc6.preset`; set up with `roomsetup.py shift`
- Setup 2026-12-20 21:59:59, recording 2026-12-20 22:03:38 to 2026-12-20 22:43:40 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
13946 events, 5820 calls (1920 idle, 3900 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 38; calls per chain median 131 max 574; nodes per chain median 12 max 12; length median 49.2 s max 236.7 s
answers within 2 s of a call: mean 3.32; share of calls with 0 / 1 / 2+ answers: 5 / 11 / 83 %
R1: idle 165, answers 320, heard 508 (c320 f27 r143 w18), rests 30, moves g81 s31 w46
R10: idle 177, answers 300, heard 441 (c300 f6 r109 w26), rests 24, moves g90 s24 w77
R11: idle 141, answers 350, heard 555 (c351 f19 r164 w21), rests 30, moves g98 s31 w33
R12: idle 150, answers 344, heard 457 (c344 f3 r100 w10), rests 25, moves g103 s24 w46
R2: idle 163, answers 321, heard 393 (c321 f1 r63 w8), rests 22, moves g85 s20 w61
R3: idle 153, answers 338, heard 500 (c338 f7 r138 w17), rests 26, moves g84 s25 w55
R4: idle 142, answers 336, heard 529 (c336 f16 r160 w17), rests 28, moves g107 s29 w46
R5: idle 177, answers 322, heard 418 (c321 f3 r86 w8), rests 19, moves g90 s19 w69
R6: idle 190, answers 284, heard 357 (c284 r64 w9), rests 17, moves g93 s17 w77
R7: idle 141, answers 335, heard 512 (c335 f40 r123 w14), rests 30, moves g85 s29 w37
R8: idle 136, answers 355, heard 679 (c355 f28 r258 w38), rests 42, moves g99 s41 w28
R9: idle 185, answers 295, heard 393 (c295 f7 r75 w16), rests 21, moves g97 s21 w72

```
