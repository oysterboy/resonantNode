# Room reach, self-test and who hears whom, 2026-12-11 (tryout room)

Image `2612_tryout-rc2` (`058de11a`, `esp32dev-lr2`) on R1 to R12, preset `tryout_chirp_rc1` stored. Everything ran by
radio through the gateway E0 on COM14 (CH340). Layout and distances: `layout.txt` (neighbours about 1.9 m).
Nothing was saved on the boards: every change below is live and a reboot restores the stored params.

## Radio

`ping.log`: `NET <n> NET PING` to each node: all 12 answered at the first try, same build, no tx_failed or outbox_full.
No radio reply line was lost all session, from either end of the room.

## Self-test by radio, one node at a time, the others muted

| Node | Result | nonzero_pct | bit8_pct | Amp SNR dB |
|---|---|---|---|---|
| R1 | PASS 5/0/1 | 100.0 | 49.7 | 41.3 |
| R2 | PASS 5/0/1 | 100.0 | 49.9 | 43.3 |
| R3 | PASS 5/0/1 | 100.0 | 50.4 | 44.0 |
| R4 | PASS 5/0/1 | 100.0 | 49.2 | 40.9 |
| R5 | PASS 5/0/1 | 100.0 | 48.8 | 40.4 |
| R6 | PASS 5/0/1 | 100.0 | 49.7 | 49.2 |
| R7 | PASS 5/0/1 | 100.0 | 49.7 | 49.1 |
| R8 | PASS 5/0/1 | 100.0 | 50.1 | 47.7 |
| R9 | PASS 5/0/1 | 100.0 | 50.0 | 51.9 |
| R10 | PASS 5/0/1 | 100.0 | 49.9 | 48.2 |
| R11 | PASS 5/0/1 | 100.0 | 50.4 | 49.7 |
| R12 | PASS 5/0/1 | 100.0 | 50.6 | 49.5 |

Logs `selftest_R1.log` .. `selftest_R5.log`, `selftest_R6-R12.log`. `selftest.out` / `selftest_radio.log` are a first
run over all twelve, stopped by the owner during R1 (no result). R10 passed in the room (open item in
`docs/lab/2026-12-10-second-batch-r8-r12.md`); whether it was in its case is not recorded.

## Who hears whom

`tools/bench/reach.py COM14 --boards R1..R12 --n 10 --gap 3.5`: one node calls 10 x (RB CALL), the others muted,
each listener's `heard.valid` counter before and after.

- With the stored range (a pitch per node, 2500-3500 Hz, 50 Hz positions): stopped after three callers
  (`run_spread_partial.out`). R1 and R3 heard by nobody, R2 by R6 9, R11 5, R5 3: pitch, not distance, decides.
- All nodes on one pitch: `behavior.band_range_low_hz` and `band_range_high_hz` both 3000 on every node (one
  position), live. Full run: `run_3000.out`, `reach_3000.txt`; sorted by distance in `grid_by_distance_3000.txt`.

| Distance | Pairs | Heard | Pairs with 0 |
|---|---|---|---|
| about 1.9 m (neighbours) | 36 | 228/360 = 63 % | 9 |
| 2-3.5 m | 18 | 92/180 = 51 % | 5 |
| 3.5-5.5 m | 32 | 62/320 = 19 % | 23 |
| > 5.5 m | 46 | 12/460 = 3 % | 43 |

Read: reach is about one step (neighbours, sometimes the node two rows along the same column); past ~4 m almost
nothing. The row pairs hear one way only (R1->R2 10, R2->R1 0; R3->R4 10, R4->R3 0; R7->R6 10, R6->R7 0), the good
direction differs per row. R1-R5 weak both ways (2 and 3/10). Strong callers: R4 (7 nodes at 10/10, to 3.8 m), R7
(links the front and back half, to 5 m). R12 reaches R9 10, R10 3, R11 1.

R9 as a caller: heard by nobody in the run. Rechecked (`r9_recheck.log`, `r9_ear.log`, `scripts/callcheck.py`): the
unmute read back 0, every RB CALL `queued`, and the owner standing next to it: "sounds fine". Still R10 0/5 then 3/5,
R11 0/5, R12 1/5. R9's 92 params equal R10's except `output.hop_rotation` (1 vs 5).
`r9_why.log` (R9 and R10 on `RB log full`, `node.radio_log 20`, 3 calls): R9 plays 11 pulses at 3000 Hz, the right
pitch. R10 hears each call in pieces just under the limits: coverage 56 ms of 60, a 143 ms pulse with amp 1363 of 1500
(failed=amp), fragments of 5-57 ms (too short); strength 2400-3900 against 4000-7000 for calls heard elsewhere. R9's
sound arrives at about half the strength and broken up: its placement or facing, not its settings. Next: turn R9 toward
R10 / R11 and repeat the 3-call check. Detection limits not touched (tuning is its own pass).

## State at the end

`NET <n> PARAM LOAD` on each node (`param_load.log`): all 12 back on the stored preset, read back: range 2500-3500,
unmuted, idle calls on, chain length 100. R9 and R10 back on `RB log minimal`, `node.radio_log 0`.

`scripts/`: the helper scripts of this session (ping, self-test by radio, set range, call check, grid by distance).

Preset check (`preset_diff.log`, `scripts/presetdiff.py`): `PARAM DUMP` by radio on each node against
`tools/bench/presets/tryout_chirp_rc1.preset`: all 12 match all 68 params. Not in the preset: `light.hue_high` 200 on
all, `output.hop_rotation` R1 13, R2 12, R3 11, R4 10, R5 6, R6 6, R7 17, R8 8, R9 1, R10 5, R11 2, R12 9 (R5 and R6
share 6).

## Pitch sweep by ear and the new range

All 12 muted; R4 alone played two calls per step with its range pinned to the step (`pitch_steps.log`,
`scripts/pitchstep.py`): 3000 to 3500 Hz, then 2000 down to 1550 Hz, every step played as set (R4's emit line).
The owner chose the range 1850-3150 Hz. `save_range.log`: set on all 12, unmuted, `PARAM SAVE` per node
(`written=2`, the two range ends, nothing else), read back 1850-3150, silent 0. Preset `tryout_chirp_rc2` on main
(a8bbdba1).

## Idle light

Shown on R4 first (live), then on all 12 (`save_light.log`): `light.idle_dip_pct` 5, `floor_pct` 15, `idle_top_pct`
25 (were 10, 35, 40), `PARAM SAVE` per node (`written=3`), read back, all unmuted. Added to `tryout_chirp_rc2` with the
whole light block from R1 (main d65e1d2a).
