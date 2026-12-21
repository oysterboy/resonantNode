# 01_tryout-b-rc5

tryout-b-rc5 (2026-12-19, owner, in the room): one pitch on the new detection: tryout-b-rc4's behavior on 3000 Hz with the long grain15 call, answers slower at first and quicker as the chain builds (wait 150, spread 1200 shrinking), chain 15 and rest 16 s so the field falls quiet; B (max 550, amp_medium 1200) and minimums 30/30. Captured on the stored base, so the idle light is the stored floor 15, top 25, not b-rc4's 30 / 33. Each node's onset table is not in it (stored per node). bench/sessions/2026-12-19-cr-new-detection

- Preset: `tools/bench/presets/tryout-b-rc5.preset`; set up with `roomsetup.py one`
- Setup 2026-12-20 19:47:01, recording 2026-12-20 19:50:53 to 2026-12-20 20:30:54 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
15089 events, 5151 calls (185 idle, 4966 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 73; calls per chain median 76 max 84; nodes per chain median 12 max 12; length median 16.0 s max 23.6 s
answers within 2 s of a call: mean 8.30; share of calls with 0 / 1 / 2+ answers: 1 / 2 / 95 %
R1: idle 16, answers 387, heard 952 (c394 d81 f36 r348 w88 y5), rests 63, moves 0
R10: idle 15, answers 401, heard 699 (c403 d75 f21 r155 w44 y1), rests 47, moves 0
R11: idle 19, answers 421, heard 746 (c422 d84 f13 r187 w39 y1), rests 55, moves 0
R12: idle 21, answers 399, heard 887 (c405 d86 f22 r299 w72 y3), rests 63, moves 0
R2: idle 15, answers 371, heard 574 (c372 d98 f1 r79 w23 y1), rests 33, moves 0
R3: idle 15, answers 426, heard 695 (c431 d70 f7 r164 w18 y5), rests 45, moves 0
R4: idle 12, answers 431, heard 726 (c437 d79 f5 r171 w29 y5), rests 52, moves 0
R5: idle 14, answers 444, heard 767 (c446 d82 f2 r199 w35 y3), rests 62, moves 0
R6: idle 8, answers 416, heard 779 (c422 d88 f3 r209 w53 y4), rests 51, moves 0
R7: idle 21, answers 425, heard 832 (c428 d90 f11 r253 w47 y3), rests 62, moves 0
R8: idle 16, answers 422, heard 865 (c426 d87 f12 r284 w52 y4), rests 61, moves 0
R9: idle 13, answers 423, heard 763 (c429 d75 f16 r199 w38 y6), rests 59, moves 0

```
