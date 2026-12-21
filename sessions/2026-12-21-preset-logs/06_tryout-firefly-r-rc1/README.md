# 06_tryout-firefly-r-rc1

tryout-firefly-r-rc1 (2026-12-19, owner, in the room): tryout-firefly-rc2 with the random wake (behavior.firefly_wake 1): a sleeping node that hears a call starts its clock at a random phase instead of on the heard beat, for the fuller arc (scattered, converging, unison, fade); the desk model ran its chains longer. Coupling 30, awake 3, dark 15 s, 2750 Hz, short call. Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-r-rc1.preset`; set up with `roomsetup.py firefly-r`
- Setup 2026-12-20 22:43:40, recording 2026-12-20 22:47:31 to 2026-12-20 23:27:33 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
26854 events, 9847 calls (0 idle, 9847 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 9847 max 9847; nodes per chain median 12 max 12; length median 2406.2 s max 2406.2 s
answers within 2 s of a call: mean 7.50; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 0, answers 537, heard 944 (f133 j152 p51 u75 x533), rests 0, moves 0
R10: idle 0, answers 811, heard 1544 (f617 j419 p164 u29 x315), rests 0, moves 0
R11: idle 0, answers 876, heard 1764 (f744 j515 p253 u21 x231), rests 0, moves 0
R12: idle 0, answers 881, heard 1140 (f545 j200 p96 u34 x265), rests 0, moves 0
R2: idle 0, answers 617, heard 919 (f230 j136 o2 p51 u66 x434), rests 0, moves 0
R3: idle 0, answers 988, heard 1730 (f897 j572 p242 u3 x16), rests 0, moves 0
R4: idle 0, answers 988, heard 1573 (f812 j462 p222 u9 x68), rests 0, moves 0
R5: idle 0, answers 947, heard 1534 (f764 j477 p180 u10 x103), rests 0, moves e1 g1
R6: idle 0, answers 661, heard 1301 (f331 j319 p130 u55 x466), rests 0, moves 0
R7: idle 0, answers 855, heard 1319 (f557 j405 p142 u25 x190), rests 0, moves 0
R8: idle 0, answers 988, heard 2057 (f993 j686 p368 u2 x8), rests 0, moves 0
R9: idle 0, answers 698, heard 1180 (f328 j243 p102 u54 x453), rests 0, moves 0

```
