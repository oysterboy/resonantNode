# 06_tryout-firefly-r-rc1

tryout-firefly-r-rc1 (2026-12-19, owner, in the room): tryout-firefly-rc2 with the random wake (behavior.firefly_wake 1): a sleeping node that hears a call starts its clock at a random phase instead of on the heard beat, for the fuller arc (scattered, converging, unison, fade); the desk model ran its chains longer. Coupling 30, awake 3, dark 15 s, 2750 Hz, short call. Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-r-rc1.preset`; set up with `roomsetup.py firefly-r`
- Setup 2026-12-21 06:03:56, recording 2026-12-21 06:07:44 to 2026-12-21 06:47:46 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
27066 events, 10134 calls (0 idle, 10134 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 10134 max 10134; nodes per chain median 12 max 12; length median 2406.6 s max 2406.6 s
answers within 2 s of a call: mean 7.74; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 0, answers 592, heard 1046 (f173 j176 p99 u71 x527), rests 0, moves 0
R10: idle 0, answers 796, heard 1431 (f510 j339 p191 u39 x352), rests 0, moves 0
R11: idle 0, answers 895, heard 1628 (f703 j398 p244 u25 x258), rests 0, moves 0
R12: idle 0, answers 871, heard 1256 (f556 j278 p129 u33 x260), rests 0, moves 0
R2: idle 0, answers 624, heard 898 (f228 j128 p55 u68 x419), rests 0, moves 0
R3: idle 0, answers 991, heard 1676 (f958 j451 o1 p192 u8 x66), rests 0, moves 0
R4: idle 0, answers 1017, heard 1620 (f843 j488 p242 u5 x42), rests 0, moves 0
R5: idle 0, answers 991, heard 1591 (f858 j454 p206 u8 x65), rests 0, moves 0
R6: idle 0, answers 708, heard 1315 (f358 j316 p161 u49 x431), rests 0, moves 0
R7: idle 0, answers 854, heard 1301 (f530 j305 p156 u33 x277), rests 0, moves 0
R8: idle 0, answers 1017, heard 1872 (f977 j580 p307 u2 x6), rests 0, moves 0
R9: idle 0, answers 778, heard 1298 (f473 j322 p136 u40 x327), rests 0, moves 0

```
