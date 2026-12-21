# 01_tryout-b-rc5

tryout-b-rc5 (2026-12-19, owner, in the room): one pitch on the new detection: tryout-b-rc4's behavior on 3000 Hz with the long grain15 call, answers slower at first and quicker as the chain builds (wait 150, spread 1200 shrinking), chain 15 and rest 16 s so the field falls quiet; B (max 550, amp_medium 1200) and minimums 30/30. Captured on the stored base, so the idle light is the stored floor 15, top 25, not b-rc4's 30 / 33. Each node's onset table is not in it (stored per node). bench/sessions/2026-12-19-cr-new-detection

- Preset: `tools/bench/presets/tryout-b-rc5.preset`; set up with `roomsetup.py one`
- Setup 2026-12-21 03:07:29, recording 2026-12-21 03:11:20 to 2026-12-21 03:51:21 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
15355 events, 5142 calls (161 idle, 4981 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 70; calls per chain median 77 max 86; nodes per chain median 12 max 12; length median 16.8 s max 23.0 s
answers within 2 s of a call: mean 8.16; share of calls with 0 / 1 / 2+ answers: 1 / 3 / 95 %
R1: idle 16, answers 401, heard 952 (c404 d92 f51 r352 w51 y2), rests 66, moves 0
R10: idle 14, answers 407, heard 711 (c410 d88 f13 r160 w37 y3), rests 51, moves 0
R11: idle 14, answers 416, heard 750 (c426 d84 f6 r190 w34 y10), rests 53, moves 0
R12: idle 9, answers 396, heard 798 (c398 d89 f19 r227 w63 y2), rests 55, moves 0
R2: idle 12, answers 408, heard 628 (c411 d83 f5 r114 w13 y2), rests 38, moves 0
R3: idle 11, answers 423, heard 721 (c425 d96 f11 r165 w22 y2), rests 46, moves 0
R4: idle 12, answers 411, heard 803 (c416 d86 f7 r249 w40 y5), rests 54, moves 0
R5: idle 9, answers 452, heard 712 (c455 d62 f4 r169 w19 y3), rests 54, moves 0
R6: idle 17, answers 411, heard 813 (c415 d72 f9 r259 w57 y1), rests 55, moves 0
R7: idle 19, answers 416, heard 883 (c422 d81 f1 r318 w56 y5), rests 61, moves 0
R8: idle 15, answers 420, heard 932 (c421 d101 f17 r341 w51 y1), rests 64, moves 0
R9: idle 13, answers 420, heard 852 (c423 d102 f11 r262 w52 y2), rests 61, moves 0

```
