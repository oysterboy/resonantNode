# 07_tryout-firefly-rc3

tryout-firefly-rc3 (2026-12-19, owner, in the room): tryout-firefly-rc2 (join wake, awake 3, dark 15 s, 2750 Hz, short call) tuned for quicker, more frequent unison: clock spread +-1 % (was 2, slower drift out of unison) and coupling 40 % (was 30, harder pull back). Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-rc3.preset`; set up with `roomsetup.py firefly --preset tryout-firefly-rc3`
- Setup 2026-12-20 03:47:53, recording 2026-12-20 03:51:41 to 2026-12-20 04:31:42 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
22288 events, 9733 calls (2 idle, 9731 answers) over 40.0 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 9733 max 9733; nodes per chain median 12 max 12; length median 2397.2 s max 2397.2 s
answers within 2 s of a call: mean 7.51; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 0, answers 427, heard 892 (f109 j9 p1 u97 x676), rests 0, moves 0
R10: idle 0, answers 628, heard 987 (f365 j41 p7 u68 x506), rests 0, moves 0
R11: idle 0, answers 836, heard 1083 (f664 j68 p9 u41 x301), rests 0, moves 0
R12: idle 0, answers 874, heard 1054 (f686 j20 p10 u40 x298), rests 0, moves 0
R2: idle 1, answers 679, heard 948 (f416 j8 o1 p3 s1 u64 x455), rests 0, moves 0
R3: idle 1, answers 1133, heard 1174 (f1072 j47 o1 p3 u6 x45), rests 0, moves 0
R4: idle 0, answers 1140, heard 1204 (f1095 j70 p6 u4 x29), rests 0, moves 0
R5: idle 0, answers 1150, heard 1179 (f1092 j33 p8 u5 x41), rests 0, moves 0
R6: idle 0, answers 489, heard 914 (f170 j23 o1 p2 u87 x631), rests 0, moves 0
R7: idle 0, answers 700, heard 951 (f412 j25 p3 u61 x450), rests 0, moves 0
R8: idle 0, answers 1135, heard 1223 (f1108 j75 p12 u4 x24), rests 0, moves 0
R9: idle 0, answers 540, heard 946 (f256 j10 o1 p2 u81 x596), rests 0, moves 0

```
