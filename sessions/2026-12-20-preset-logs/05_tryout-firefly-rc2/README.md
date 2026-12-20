# 05_tryout-firefly-rc2

tryout-firefly-rc2 (2026-12-19, owner, in the room): firefly with the join wake, coupling 30 %, awake 3 periods (owner: "3 beats better" than 2), dark 15 s, period 2 s +-2 %, on 2750 Hz with the short call S4flat. At coupling 15 (rc1's) the room synced in 8 s, drifted apart after ~35 s and resynced only slowly, never falling silent; 30 pulls drifting clocks back. Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-rc2.preset`; set up with `roomsetup.py firefly`
- Setup 2026-12-20 02:20:15, recording 2026-12-20 02:23:57 to 2026-12-20 03:03:57 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
24207 events, 9769 calls (1 idle, 9768 answers) over 39.8 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 9769 max 9769; nodes per chain median 12 max 12; length median 2388.1 s max 2388.1 s
answers within 2 s of a call: mean 7.58; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 1, answers 455, heard 963 (f115 j93 p28 u87 x640), rests 0, moves 0
R10: idle 0, answers 655, heard 1194 (f415 j207 p84 u57 x431), rests 0, moves 0
R11: idle 0, answers 808, heard 1320 (f633 j271 p114 u35 x267), rests 0, moves 0
R12: idle 0, answers 945, heard 1179 (f739 j117 p63 u28 x232), rests 0, moves 0
R2: idle 0, answers 664, heard 919 (f339 j53 o1 p27 u65 x434), rests 0, moves 0
R3: idle 0, answers 1113, heard 1359 (f1046 j212 p86 u2 x13), rests 0, moves 0
R4: idle 0, answers 1075, heard 1425 (f974 j247 p133 u8 x63), rests 0, moves 0
R5: idle 0, answers 1022, heard 1324 (f915 j223 p94 u12 x80), rests 0, moves 0
R6: idle 0, answers 499, heard 1044 (f185 j109 p48 u83 x619), rests 0, moves 0
R7: idle 0, answers 839, heard 1108 (f560 j164 p64 u38 x282), rests 0, moves 0
R8: idle 0, answers 1060, heard 1511 (f1009 j268 p160 u8 x66), rests 0, moves 0
R9: idle 0, answers 633, heard 1092 (f361 j128 p42 u63 x498), rests 0, moves 0

```
