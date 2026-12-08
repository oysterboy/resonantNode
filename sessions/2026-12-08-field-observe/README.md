# 2026-12-08 field observation: bin grid against 50 Hz positions (BEH-010)

Seven RC2 nodes R1-R7 (`esp32dev-lr2`) in the room, gateway E0 on COM12, no listener, no noise. The call in all
three runs was trill-taper-glide-grain15, sent live, with `light.hue_high 200`. `observe.py` asked every node
`RB STATUS` by radio every 120 s; `summarize.py <csv>` prints the table of listening-window bottoms and the counter
deltas. A node's own note = the window bottom + 250 Hz in the 50 Hz run (`listen_widen_bins 1`), = the window bottom
in the bin-grid runs.

| file | time | firmware | positions |
|---|---|---|---|
| observe-1600.csv | 16:00-17:00 | before BEH-010 | 5 positions 250 Hz apart, 1-bin windows |
| observe-1700.csv | 17:01-17:11 | same, reseeded at 17:00 | same |
| observe-fine.csv | 17:19-18:19 | f83cbc49 | `base_step_hz 50`, `drift_step_hz 50`, `listen_widen_bins 1`, random `output.hop_rotation` 0-20 |

## Results

Bin grid, one hour: two groups that swung around 2750 and 3250 Hz, at times close to one note. 510-820 calls per
node per hour. No glides at all: a 1-bin window hears only its own note, so a node moved only by wander (3-29 per
node) and 1-3 rests with a scatter each.

Bin grid after the reseed: within 4 min R1, R2, R4, R7 on 3000 (~10 calls/min each), R3, R5, R6 near 2500 (~5/min).
Group size sets the call rate. Still no glides.

50 Hz positions: random starts 2800-3250 Hz. Within 6 min all seven drifted into one cluster 3150-3300 Hz
(R2, R4, R6 3150; R1 3200; R3 3250; R5, R7 3300), close enough that everyone hears everyone. Glides 5-12 per node,
wanders 0-5, rests/scatters 2 in the hour. From 17:27 it stood almost still for 40 min (R5 at 17:37 and R2 at 18:07
moved 150 Hz up into the cluster's top); at 18:15 R3 and R7 rested and scattered, R7 far down and back. 430-550
calls per node per hour (~8-9/min); every node heard more calls than it made.

Reading: the drift toward heard works as built and pulls the field into one chord within minutes, which then settles.
The bin grid stays split into two groups and moves by its random wanders. Next, one knob at a time: `listen_widen_bins
0` (not everyone hears everyone), or more rests to break the cluster up.

## Stored afterwards

At 18:25 the owner had every node `PARAM SAVE` the live state (14 written, 0 failed, R6 on the second try): grain15,
hue_high 200, the three BEH-010 params and each node's seed. trill-taper-rise is no longer what a reboot brings
back. To restore it: `PARAM RESET`, `nodepreset.py trill-taper-rise`, `PARAM SAVE`.

## Reseed rounds, 18:39-20:11 (stored state, chain length 200)

`rounds.py <csv> <log> [rounds]`: every node a new random `output.hop_rotation` (0-20, never its last one), then
`RB STATUS` every 60 s until all seven notes stand still for 4 polls (or 20 min), then the next round. `rounds.log` has
one line per round; a group = notes no more than 250 Hz from a neighbour. Round 10 was stopped at 20:11.

| round | settled after | final notes (Hz) |
|---|---|---|
| 1 | 4 min | 3150-3300, all 7 |
| 2 | 8 min | 2700-2850, all 7 |
| 3 | 3 min | 3100-3250, all 7 |
| 4 | 1 min | 2950-3100, all 7 |
| 5 | 13 min | 2650-2750 (5) and 3250-3300 (R2, R3) |
| 6 | 14 min | 2650-2800, all 7 |
| 7 | 4 min | 2700-2850, all 7 |
| 8 | 10 min | 2700-2850, all 7 |
| 9 | 3 min | 2650-2800, all 7 |

The shape repeats (one cluster no wider than 150 Hz, once two groups), the place does not: three rounds high
(2950-3300), six low (2650-2850), none between. A group whose members all hear each other counts the same calls toward
the rest, so it should rest and scatter together; not yet checked against the node log.

At 20:12 `behavior.chain_length 50` live on all seven, the room's state captured from R1 as the preset
`tryout_chirp_rc1` (tools/bench/presets/), and the rounds started again with it (rounds50.*, next).
