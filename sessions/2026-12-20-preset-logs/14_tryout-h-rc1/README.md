# 14_tryout-h-rc1

tryout-h-rc1 (2026-12-14, owner): H, tryout-b-rc4 (all on 3000 Hz, chain 30) with no idle call (behavior.call_enabled 0): the nodes only answer. Send it to all, then tryout-h-r12-rc1 to R12 alone, the one node that starts the chains (as E does for A).

- Preset: `tools/bench/presets/tryout-h-rc1.preset`; set up with `roomsetup.py shift --preset tryout-h-rc1 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 08:55:36, recording 2026-12-20 08:59:38 to 2026-12-20 09:39:38 (40 min), nodes R1-R12; not confirmed (left muted): -;; tryout-h-r12-rc1 on R12: ok
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
8990 events, 3461 calls (87 idle, 3374 answers) over 39.5 min, 12 nodes
chains (calls < 3.0 s apart): 87; calls per chain median 1 max 1042; nodes per chain median 1 max 12; length median 0.0 s max 199.1 s
answers within 2 s of a call: mean 8.55; share of calls with 0 / 1 / 2+ answers: 2 / 0 / 96 %
R1: idle 0, answers 261, heard 401 (c261 d48 f12 r74 w6), rests 16, moves 0
R10: idle 0, answers 262, heard 450 (c262 d69 f1 r116 w2), rests 16, moves 0
R11: idle 0, answers 303, heard 503 (c303 d60 f4 r136), rests 19, moves 0
R12: idle 87, answers 297, heard 463 (c297 d47 f6 r111 w2), rests 19, moves 0
R2: idle 0, answers 259, heard 378 (c260 d51 r65 w1 y1), rests 13, moves 0
R3: idle 0, answers 270, heard 395 (c270 d51 f2 r71 w1), rests 15, moves 0
R4: idle 0, answers 275, heard 406 (c275 d44 f2 r85), rests 15, moves 0
R5: idle 0, answers 267, heard 386 (c268 d46 r71 y1), rests 15, moves 0
R6: idle 0, answers 293, heard 473 (c293 d54 f4 r121 w1), rests 17, moves 0
R7: idle 0, answers 285, heard 466 (c285 d59 f1 r121), rests 17, moves 0
R8: idle 0, answers 295, heard 481 (c295 d51 f6 r125 w4), rests 19, moves 0
R9: idle 0, answers 307, heard 528 (c307 d102 f2 r116 w1), rests 18, moves 0

```
