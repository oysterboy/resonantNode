# 2026-12-08 hearing map, seven nodes: node x node x emit pitch x listening window (trill-taper-rise)

Same seven nodes, layout and image as ../2026-12-08-hearing-seven (4adbcf13; R1 at the top, R2/R3, R4/R5, R6/R7, 1.5 m
or less between neighbours). Fan off. Owner 2026-12-08: the matrix with the emit pitch and the listening window as axes.

`python tools/bench/hearingtest.py --gateway E0=COM12 --nodes R1,R2,R3,R4,R5,R6,R7 --calls trill-taper-rise --window
2500-3500 --listen band --pitches --listen-windows 2500-3250,2750-3500,2500-3500 --block 40 --rounds 1 --out
bench/sessions/2026-12-08-hearing-seven-map` (hearingtest at d85230bc: --listen-windows added for this run). The player
keeps 2500-3500 as its band and is pinned to a start pitch (2500 or 2750 Hz: the two bases a 4-step rise has in
2500-3500); the six listeners listen on the listening window. 42 blocks, 12:52-13:58. Rows: `2500-3500@<pitch>~L<window>`.

Heard over all 42 pairs per condition (the two listening windows are the two bases a node sits on by default,
band_per_node 1 on 2500-3500; the whole window is the reference):

| emit start | listen 2500-3250 | listen 2750-3500 | listen 2500-3500 |
|---|---|---|---|
| 2500 Hz | **85 %** (22 pairs >= 90, 3 < 50) | 58 % (21 / 17) | 75 % (29 / 11) |
| 2750 Hz | 71 % (27 / 12) | **83 %** (33 / 6) | 83 % (33 / 7) |

- Matched (the player's train inside the listener's window): 83-85 %. A listener one base off: 58 and 71 %, 14-27
  points lost. With band_per_node 1 the bases wander between the two positions, so the field runs a mix of both.
- The upper start (2750) holds better across windows than the lower (2500).
- Per node, heard by the others / hears the others, in the six conditions (order: 2500/L2500-3250, 2500/L2500-3500,
  2500/L2750-3500, 2750/L2500-3250, 2750/L2500-3500, 2750/L2750-3500):
  R1 83/67 66/65 82/33 79/48 82/66 81/62; R2 79/84 79/83 33/61 60/64 85/69 83/78; R3 85/88 82/72 81/36 74/83 82/84
  90/79; R4 94/85 87/66 87/80 99/78 100/84 98/86; R5 79/90 41/83 43/81 50/100 82/100 83/100; R6 68/85 73/56 50/60
  50/58 52/97 49/93; R7 100/95 100/100 31/52 90/70 100/83 98/82.
  R6 is heard least (about 50 %) in five of six; R5 as a player drops to 41-50 % off its matched cases; R4 and R7 are
  heard best.
- Each condition ran at another time (one hour in all), so part of the spread between conditions is the room and the
  boards over time, not the axis alone.
