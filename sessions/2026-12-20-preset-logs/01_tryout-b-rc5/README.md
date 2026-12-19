# 01_tryout-b-rc5

tryout-b-rc5 (2026-12-19, owner, in the room): one pitch on the new detection: tryout-b-rc4's behavior on 3000 Hz with the long grain15 call, answers slower at first and quicker as the chain builds (wait 150, spread 1200 shrinking), chain 15 and rest 16 s so the field falls quiet; B (max 550, amp_medium 1200) and minimums 30/30. Each node's onset table is not in it (stored per node). bench/sessions/2026-12-19-cr-new-detection

- Preset: `tools/bench/presets/tryout-b-rc5.preset`; set up with `roomsetup.py one`
- Setup 2026-12-19 23:24:05, recording 2026-12-19 23:27:41 to 2026-12-20 00:07:42 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
14506 events, 4946 calls (195 idle, 4751 answers) over 39.9 min, 12 nodes
chains (calls < 3.0 s apart): 78; calls per chain median 74 max 82; nodes per chain median 12 max 12; length median 15.4 s max 24.5 s
answers within 2 s of a call: mean 8.28; share of calls with 0 / 1 / 2+ answers: 1 / 2 / 95 %
R1: idle 19, answers 387, heard 940 (c395 d85 f36 r354 w64 y6), rests 65, moves 0
R10: idle 18, answers 376, heard 639 (c378 d95 f15 r108 w42 y1), rests 41, moves 0
R11: idle 13, answers 390, heard 755 (c391 d93 f11 r207 w52 y1), rests 53, moves 0
R12: idle 17, answers 383, heard 750 (c387 d81 f16 r198 w65 y3), rests 51, moves 0
R2: idle 19, answers 357, heard 515 (c359 d81 f1 r51 w22 y1), rests 27, moves 0
R3: idle 17, answers 408, heard 676 (c408 d72 f13 r156 w27), rests 43, moves 0
R4: idle 13, answers 409, heard 772 (c412 d78 f6 r225 w48 y3), rests 56, moves 0
R5: idle 13, answers 434, heard 718 (c442 d74 f1 r160 w35 y6), rests 61, moves 0
R6: idle 14, answers 403, heard 780 (c407 d71 f9 r238 w52 y3), rests 53, moves 0
R7: idle 10, answers 413, heard 807 (c417 d99 f5 r239 w43 y4), rests 59, moves 0
R8: idle 23, answers 394, heard 879 (c399 d80 f21 r301 w73 y5), rests 62, moves 0
R9: idle 19, answers 397, heard 708 (c401 d84 f13 r145 w61 y4), rests 50, moves 0

```
