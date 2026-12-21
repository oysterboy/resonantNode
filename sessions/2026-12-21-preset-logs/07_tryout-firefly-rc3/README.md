# 07_tryout-firefly-rc3

tryout-firefly-rc3 (2026-12-19, owner, in the room): tryout-firefly-rc2 (join wake, awake 3, dark 15 s, 2750 Hz, short call) tuned for quicker, more frequent unison: clock spread +-1 % (was 2, slower drift out of unison) and coupling 40 % (was 30, harder pull back). Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-rc3.preset`; set up with `roomsetup.py firefly --preset tryout-firefly-rc3`
- Setup 2026-12-20 23:27:35, recording 2026-12-20 23:31:23 to 2026-12-21 00:11:24 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
23249 events, 10022 calls (0 idle, 10022 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 10022 max 10022; nodes per chain median 12 max 12; length median 2406.0 s max 2406.0 s
answers within 2 s of a call: mean 7.70; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 0, answers 414, heard 889 (f87 j17 p4 u97 x684), rests 0, moves 0
R10: idle 0, answers 734, heard 1192 (f594 j123 p11 u50 x414), rests 0, moves 0
R11: idle 0, answers 880, heard 1117 (f711 j100 o1 p21 u36 x248), rests 0, moves 0
R12: idle 0, answers 928, heard 1084 (f741 j36 p20 u35 x252), rests 0, moves 0
R2: idle 0, answers 565, heard 920 (f249 j22 o1 p9 u79 x560), rests 0, moves 0
R3: idle 0, answers 1126, heard 1257 (f1072 j122 p22 u5 x36), rests 0, moves 0
R4: idle 0, answers 1067, heard 1226 (f981 j110 p25 u13 x97), rests 0, moves 0
R5: idle 0, answers 1099, heard 1208 (f997 j142 p18 u6 x45), rests 0, moves 0
R6: idle 0, answers 562, heard 975 (f267 j59 o1 p9 u78 x561), rests 0, moves 0
R7: idle 0, answers 944, heard 1067 (f744 j76 p19 u29 x199), rests 0, moves 0
R8: idle 0, answers 1115, heard 1319 (f1092 j185 p27 u3 x12), rests 0, moves 0
R9: idle 0, answers 588, heard 973 (f302 j39 p4 u75 x553), rests 0, moves 0

```
