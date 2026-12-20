# 13_tryout-c-rc1

tryout-c-rc1 (2026-12-12, owner): tryout-a-rc1 (the field split, idle call after 30 s of quiet) with the safety fallback's sound, pretryout_trill-taper-rise: 7 tapered pulses, then a gapless rise over 4 bins (25 ms each), no glide, no grain

- Preset: `tools/bench/presets/tryout-c-rc1.preset`; set up with `roomsetup.py shift --preset tryout-c-rc1 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 08:11:37, recording 2026-12-20 08:15:30 to 2026-12-20 08:55:30 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
5922 events, 2464 calls (247 idle, 2217 answers) over 39.6 min, 12 nodes
chains (calls < 3.0 s apart): 94; calls per chain median 18 max 177; nodes per chain median 9 max 12; length median 7.6 s max 68.5 s
answers within 2 s of a call: mean 3.87; share of calls with 0 / 1 / 2+ answers: 5 / 5 / 89 %
R1: idle 20, answers 165, heard 212 (c165 d29 o15 w3), rests 0, moves w2
R10: idle 30, answers 16, heard 316 (c16 d5 o294 w1), rests 0, moves w2
R11: idle 10, answers 266, heard 357 (c268 d61 o15 w11 y2), rests 0, moves 0
R12: idle 14, answers 275, heard 335 (c277 d39 o2 w15 y2), rests 0, moves 0
R2: idle 15, answers 212, heard 267 (c214 d37 o11 w3 y2), rests 0, moves w2
R3: idle 30, answers 140, heard 191 (c140 d29 o18 w4), rests 0, moves w5
R4: idle 17, answers 274, heard 334 (c278 d33 o8 w11 y4), rests 0, moves 0
R5: idle 34, answers 51, heard 173 (c51 d3 o118 w1), rests 0, moves w7
R6: idle 34, answers 2, heard 215 (c2 d1 o212), rests 0, moves w5
R7: idle 8, answers 298, heard 380 (c298 d52 o17 w13), rests 0, moves 0
R8: idle 13, answers 257, heard 333 (c260 d36 f2 o18 w14 y3), rests 0, moves 0
R9: idle 22, answers 261, heard 320 (c263 d43 o5 w7 y2), rests 0, moves w2

```
