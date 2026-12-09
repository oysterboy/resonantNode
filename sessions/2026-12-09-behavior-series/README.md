# 2026-12-08/09 night: behavior series with the field timeline (trains, talking over, groups, travel)

Seven RC2 nodes R1-R7 on 0eaa8b9d (RB EVENTS, BEH-011 answer reach, BEH-012 hold-off), layout of
../2026-12-08-hearing-seven (R1 at the top, then R2/R3, R4/R5, R6/R7, 1.5 m or less apart, ~4 m end to end).
Owner's go 2026-12-08 ~21:20: "you have the room ... follow up on my four questions". No noise, no listener.

Baseline (live, not saved): preset `tryout_chirp_rc1` (grain15, 50 Hz positions, drift 50, widen 1, chain length 50,
start chance 85, answer spread 1000 ms shrinking with the level), range 2000-3000 Hz. `series.py`: per experiment
the baseline values, its own change, a fresh random `output.hop_rotation` per node (0-1023), then
`tools/bench/fieldtimeline.py record` into ../2026-12-08-timeline-<name>/ (events.csv, report.txt, timeline.html).
Every setting confirmed on every node; no event lost in any recording. `compare.txt`: `fieldtimeline.py compare`
with the layout R1=0.75,0 R2=0,1.2 R3=1.5,1.2 R4=0,2.4 R5=1.5,2.4 R6=0,3.6 R7=1.5,3.6 (m, from the sketch).

| run | change | min | calls/min | calls/chain med (p90) | nodes/chain | answers/call | calls 2+ answers | overlap | rests/node/h | groups |
|---|---|---|---|---|---|---|---|---|---|---|
| baseline | - | 30 | 52 | 13 (37) | 6 | 2.96 | 80 % | 41 % | 1.2 | 1.4 |
| start100 | start chance 100 | 20 | 74 | 15 (72) | 7 | 4.41 | 91 % | 57 % | 6.1 | 1.2 |
| chain200 | chain length 200 | 20 | 84 | 26 (104) | 7 | 4.46 | 94 % | 56 % | 1.3 | 1.1 |
| spread3000 | spread 3000 | 20 | 66 | 19 (98) | 7 | 2.97 | 81 % | 43 % | 9.9 | 1.3 |
| holdoff | spread 3000, hold-off 100 | 20 | 45 | 14 (53) | 7 | 2.08 | 65 % | 30 % | 3.5 | 1.1 |
| spread3000-flat | spread 3000, not shrinking | 20 | 58 | 12 (100) | 7 | 2.22 | 69 % | 35 % | 6.5 | 1.4 |
| holdoff-flat | the same, hold-off 100 | 20 | 40 | 13 (38) | 7 | 1.67 | 52 % | 28 % | 0.9 | 1.2 |
| countwide | widen 3, answer reach 125 | 30 | 25 | 2 (10) | 2 | 1.10 | 31 % | 18 % | 0.3 | 1.5 |
| widen0 | widen 0 | 30 | 53 | 9 (45) | 4 | 2.87 | 79 % | 41 % | 1.4 | 1.7 |

Answers per call: answers from other nodes within 2 s of a call. Overlap: calls starting < 0.4 s after another
node's. Groups: notes within 250 Hz of a neighbour, sampled every 10 s.

## The four questions

1. Trains (how fast, how full). Baseline: a chain of ~13 calls from 6 of the 7 nodes, the 5th call after ~2 s. Start
   chance 100 and chain length 200 both make it fuller and faster (5th call after 1.5 s, every node in, p90 72 / 104
   calls); chain length 200 doubles the typical chain (26 calls, 62 s at most) since rests nearly vanish. Start chance
   100 raises the level faster, so it rests five times as often (6 / node / h), which cuts chains: fuller but not
   longer.
2. Groups. Widen 1 with the drift pulls everyone into one cluster (1.1-1.4 groups); widen 0 gives smaller groups
   formed by random jumps (1.7 groups, 4 nodes per chain, no glides, 14 wanders / node / h). Count wide / answer
   narrow (BEH-011, reach 125 Hz) makes the field sparse and local: 2 calls per chain, 1.1 answers per call, nodes
   barely drift (glides need answers), and the wide count did not line up the rests: the field was too quiet for any
   level to reach 50 (0.3 rests / node / h). A reach of 250 (own slot and the neighbours) is the next step there.
3. Travel. In this layout every call reaches the whole field at once: who calls next after whom (within 1.5 s) is near
   even over all nodes (11-24 %, R7 the loudest a little ahead), the mean hop 1.9-2.2 m, a chain's reach the whole
   layout. Travel needs more space or a smaller hearing radius (a quieter call or a less sensitive detector).
4. Hold-off (BEH-012). With the spread shrinking with the level (shipped), hold-off 100 drops 253 waiting answers in
   20 min and takes answers per call from 2.97 to 2.08, overlap 43 -> 30 %. With the spread flat (`spread_shrinks 0`)
   it goes further: 2.22 -> 1.67, calls with one answer or none 48 %, chains shorter at the top (p90 38). Not yet one
   voice per call: a train is heard only after it ends (~0.4 s), so waits closer than that collide, and R1 hears
   the others poorly. Next: hold-off with a wider flat spread (4-5 s), and hold-off with countwide's reach.

Afterwards every node back on the baseline values (live); stored stays the 18:25 save.
