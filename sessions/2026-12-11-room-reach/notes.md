# Room reach, self-test and who hears whom, 2026-12-11 (tryout room)

Image `2612_tryout-rc2` (`058de11a`, `esp32dev-lr2`) on R1 to R12, preset `tryout_chirp_rc1` stored. Everything ran by
radio through the gateway E0 on COM14 (CH340). Layout and distances: `layout.txt` (neighbours 1.3-1.9 m; distances here corrected
2026-12-25, rows are 0.95 m apart, not 1.645 m).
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
| up to 1.9 m | 54 | 320/540 = 59 % | 14 |
| 2-3.5 m | 32 | 62/320 = 19 % | 23 |
| 3.5-5.5 m | 32 | 12/320 = 4 % | 29 |
| > 5.5 m | 14 | 0/140 = 0 % | 14 |

Of the first row, the 36 neighbour pairs (one step): 228/360 = 63 %, 9 with 0.

Read: reach is about one step (neighbours, sometimes the node two rows along the same column); past ~2.8 m almost
nothing. The row pairs hear one way only (R1->R2 10, R2->R1 0; R3->R4 10, R4->R3 0; R7->R6 10, R6->R7 0), the good
direction differs per row. R1-R5 weak both ways (2 and 3/10). Strong callers: R4 (7 nodes at 10/10, to 2.7 m), R7
(links the front and back half, to 3 m). R12 reaches R9 10, R10 3, R11 1.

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

## Test OTA 2026-12-12 (same code, build c2c2685d from main)

- `NET * OTA` to all at once over the router (RUT955, channel 6; the first network is not in the room): R3 updated, the
  other 11 `OTA wifi not_joined` on both networks, `result=wifi_timeout`, old image kept (`ota_2612.log`).
- One node at a time (`scripts/otaeach.py`): R2 alone, then R1, R4..R12, each about 38 s from command to the new
  build, every one fetched the image (`ota_each.log`, `ota_each_R2.log`). Cause: twelve joins at the same moment on
  the router, not range or channel.
- After: all 12 on `c2c2685d`, unmuted, past the 60 s rollback deadline, and every node matches all 85 params of
  `tryout_chirp_rc2` (`preset_diff_after_ota*.log`). For the room: OTA one node at a time.

## Hearing test at 2500 Hz, 2026-12-12

All nodes pinned to 2500 Hz (mid of 1850-3150), live, PARAM LOAD after. `run_2500.out`, `grid_by_distance_2500.txt`.
Neighbours 84 % (3000 Hz: 63 %), 2-3.5 m 54 % (19 %), 3.5-5.5 m 8 % (4 %), beyond 0 % (0 %): 2500 Hz carries about
two steps. R9 heard by R10-R12 9-10/10 (nobody at 3000). One-way still: R5->R2, R4->R5, R12->R9 0/10. Some cells above
10/10 (a listener counted more trains than calls). The first try passed `R1..R12` as one name and left all muted.

## Hearing test at 2000 Hz, 2026-12-12 12:02-12:25: not usable

Counts far above the 10 calls (39-74 during R3's turn, 29-54 during R5's), far nodes hearing while neighbours did not:
another sound near 2000 Hz in the room (voices, music, work), not the caller. Neighbour pairs at 0 here were 0 at
2500 Hz too (R1<->R2). `run_2000.out`, `grid_by_distance_2000.txt`. A rerun wants a muted quiet minute first.

## Hearing test with trill-taper-rise at 3000 Hz, 2026-12-12

`nodepreset.py trill-taper-rise --only call` by radio, live. The first try pinned the range 3000-3000: one bin, so
the 4-bin rise was cut (owner heard no rise), stopped (`run_rise3000_pinned_aborted.out`). The rise needs the range
3000-3750 (bins = steps, so 3000 is the only base); R4's emit line 7 x 3000 then 3250, 3500, 3750
(`rise_shape_R4.log`). Result (`grid_by_distance_rise3000.txt`), grain15 at 3000 Hz in brackets: neighbours 81 % (63),
2-3.5 m 55 % (19), 3.5-5.5 m 20 % (4), beyond 0 % (0). No count above 10. PARAM LOAD after, all back on 0.

## D: the echo image on R4, 2026-12-12

`esp32dev-lr2-echo` (build 96c5783a) by `otaeach.py` to R4 alone, 38 s (`ota_echo_R4.log`). R4 reports
`role=echo`, 24 kHz, radio up; in its first 19 s 2 claps and 1 replay from the room. Echo params at the defaults
(gain 128, start chance 50 %, wait 350 ms, chain 4, rest 4 s, light hue 35). `echo_R4_status.log`. The other 11 still
run the Node image; the Node's stored params are untouched (the echo mode keeps its own).

## D on all twelve, 2026-12-12 afternoon

R4 tuned by ear (`echo_R4_set.log`, captures `echo_R4_claps*.log`): start chance 100, attack 30 ms, chain 20, rest
1500 ms, own tail 400 ms, pre 80 ms; stored as preset `tryout-d-rc1` (main). Hard claps were accepted but fell into
rests, partly from the node hearing its own loud replay. Firmware e96da1a7: the echo light flashes with each replay.
All 12 updated one at a time (38 s each; 20 s of it is the absent first network's timeout), preset D sent, check
`echo_all_check.log`: role=echo, build e96da1a7, chain 20, pre 80 on R1-R12. The Node's stored params stay in NVS.

PARAM SAVE on R1-R12 in echo mode (2026-12-12): written=10 on each, the ten values tryout-d-rc2 changes from the echo defaults; stored under the echo mode ids, the Node's 0 untouched (`save_echo_d.log`).

## Back to the Node, preset B, 2026-12-12 ~14:00

All 12 to the Node image 38b6853f (tag 2612_tryout-rc3) one at a time, 35-40 s each (R8 63 s), then `tryout-b-rc1` live
(not saved): 3000-3000 Hz, chain 150 on all twelve; R5 missed one reply (light.enabled), resent, 1. `preset_b_check.log`.

Preset A (`tryout-a-rc1`) live on all twelve 2026-12-12 14:05 (over B): range 1850-3150, widen 3, reach 125, blocked 30000, chain 100, unmuted; R1 missed one reply (min_duration 70), read back 70. `preset_a_check.log`.

A tuned live in the room (idle 15 then 20 s, quiet 20 s, chain 150 then 250; `a_denser.log`), kept as preset tryout-a-rc2 (main). Then preset B live on all twelve 2026-12-12 ~14:20 (`preset_b2_check.log`): 3000 Hz, chain 150, widen 1; answer_reach_hz stays 125 from A (B does not set it). Four lost replies resent and read back.

Preset C (`tryout-c-rc1`) live on all twelve 2026-12-12 ~15:50 (over B rc2): rise sound (4 steps, 7 pulses, no grain, shape 3), 1850-3150, widen 3, reach 125, chain 100, start chance 85. Three lost replies resent and read back. `preset_c_check.log`.

Preset B rc2 live on all twelve 2026-12-12 ~15:55 (over C): grain15, 3000 Hz, widen 1, chain 30, start 25, plateau 15, spread 500. R5 two lost replies resent. `preset_b3_check.log`.

Preset A rc2 live on all twelve 2026-12-12 ~16:28 (over B rc2): 1850-3150, widen 3, reach 125, idle 20 s, quiet 20 s, chain 250, start 85. R4 had kept chain 30 (lost SET), resent; R10 one lost reply resent. `preset_a2_check.log`.

D again 2026-12-12 ~16:28-16:42: echo image from the rc3 release folder (otaserve --dir) to all twelve by otaeach.py, 30-39 s each; R5 fetched nothing in 200 s (no reply, likely the command lost), retried alone, 35 s. All twelve role=echo e96da1a7, the saved D values (chain 20, pre 120, damping 20, wait 700) loaded at boot. `ota_echo_d2*.log`, `echo_d2_check.log`.

## D tuned during the show, not saved (2026-12-12)

Set live on all twelve (each SET confirmed): `echo.gain` 96 (128 clipped the clap peak; 48 and 64 tried), `echo.damping_pct` 15, `echo.chain_length` 50 (the cap; 60 refused), `echo.wait_after_heard_ms` 1200 (900 before), `echo.answer_spread_ms` 500. Log: `echo_d_tune2.log`.
The save afterwards got no reply from any node, not even `NET * NET PING` (`echo_d_save.log`): the nodes were off. They boot with tryout-d-rc2. The values are preset `tryout-d-rc3` on main (ad855d44); open: apply and `PARAM SAVE` when the nodes are on.

## D rc3 stored (2026-12-14)

All twelve up on the echo image (e96da1a7). `tryout-d-rc3` sent to all (`echo_d_rc3_apply.log`; R2 lost one reply, light.hue, the same value as stored), then `PARAM SAVE` on each: written=5 unchanged=22 failed=0, and gain 96, damping 15, chain 50, wait 1200, spread 500 read back on every node (`echo_d_rc3_save.log`).

## Back to the Node image, F live (2026-12-14)

OTA one at a time to `2612_tryout-rc3` (38b6853f) from the release folder: 11 of 12 in 35-72 s each, R8 not in 200 s and then in 44 s alone (`ota_node_f.log`; the token masked). Image server stopped after. Then `tryout-f-rc1` to all twelve (`preset_f_apply.log`): R5 and R6 each lost one reply, both values read back right; range 2500-2750, step 250, reach 125 read back on every node (`preset_f_check.log`). Live only: a reboot brings back the stored 0.

F tuned live (2026-12-14): range to 2500-3000 (three pitches), light floor 25 top 35, hue 0-180, sat 100 on all twelve, each read back (`f_tune.log`); written as tryout-f-rc2. Live only.

G live (2026-12-14): band_range_high_hz 3000 -> 2750 on all twelve, read back (`g_apply.log`); the nodes now run tryout-g-rc1. Live only.

B rc3 live (2026-12-14): tryout-b-rc3 to all twelve (`preset_b3_apply.log`); lost replies on R1, R4, R7, R12 checked: only R1 chain_length had not arrived (250 from G), set to 30; range 3000-3000, chain 30, floor 25 read back on every node (`preset_b3_check.log`). Live only.

Camera (2026-12-14): output.silent 1 on all twelve for filming, then 0 again. Then tryout-g-rc1 sent whole (`preset_g_apply.log`): R1 lost one reply (base_scatter_bins, arrived); range 2500-2750, chain 250, hue 0-180, silent 0 read back on every node (`preset_g_check.log`). Live only.

Reseed (2026-12-14, G): output.hop_rotation set live to a random 6/6 split, red 2500 R2 R3 R7 R10 R11 R12, cyan 2750 R1 R4 R5 R6 R8 R9 (values in `reseed_g.log`). A minute later R2 read base_bin=1 (cyan) with base_glides=10, base_wanders=6 since boot: the nodes move between the two pitches on their own, so the seed only sets the start.

G tuned (2026-12-14): chain_length 250 -> 50 on all twelve, read back (`g_tune.log`), for quicker pitch changes: the rest at the top of the level scatters the base to a random pitch (scatter_bins 0). Live only.

F rc3 live (2026-12-14): from G rc2 only band_range_high_hz 2750 -> 3000 differs; set on all twelve and read back (`f3_apply.log`). Live only.

Mute and unmute again for filming, then tryout-b-rc3 sent whole (`preset_b3_apply2.log`): R5 light.sat_pct had not arrived (100 from F), set to 80; range 3000-3000, chain 30 read back on every node (`preset_b3_check2.log`). Live only.
Muted, then tryout-a-rc3 sent whole (`preset_a3_apply.log`): three lost replies, all three values had arrived; range 1850-3150, chain 250, sat 100 read back on every node, still silent (`preset_a3_check.log`). Live only.

Owner on B rc3 (2026-12-14): the light colour is "not as before". The colour settings equal Saturday's B (one pitch, so hue_low 20 at sat 80); only the idle floor / top went 15 / 25 -> 25 / 35. Likely the LED's orange shifting toward yellow when brighter. Open: lower B's hue (e.g. 10) or its floor if it should look as on Saturday.

A rc3 light by eye (2026-12-14): muted, light.floor_pct 25 -> 30 and idle_top_pct 35 -> 33 on all twelve (`a_light.log`), the owner: floor up, top a bit lower. Live only.

F rc4 live (2026-12-14): sent whole after A rc4 (`preset_f4_apply.log`); four lost replies, all four values had arrived; range 2500-3000, step 250, chain 50, hue 0-180, floor 30 read back on every node (`preset_f4_check.log`). Live only.

G rc3 live (2026-12-14): from F rc4 only band_range_high_hz 3000 -> 2750; set on all twelve and read back (`g3_apply.log`). Live only.

H live (2026-12-14): muted, tryout-h-rc1 to all, tryout-h-r12-rc1 to R12 (`preset_h_apply.log`). R2 band_range_high_hz had not arrived (2750 from G), set to 3000; range 3000-3000, chain 30, call_enabled 0 on R1-R11 and 1 on R12 (idle 20000 +- 2000, quiet 20000), silent 1 read back (`preset_h_check.log`). Live only.

H, "nobody hears R12" (2026-12-14): R12 called (output.started +3 in 45 s), R6 and R9 answered once each, R9 recognised 3 trains, R11 2, R1 none (`h_nobody_hears.log`). call_enabled 0 blocks only the idle call (canIdle), not answers. Likely cause: B's start chance 25 % with only R12 starting and few nodes in its reach, so the first answer often does not come. Suggested start chance 75 % for H; not tried, the owner switched to A.
A rc4 by difference (2026-12-14): only the 11 lines that differ from H sent to all, R12's three idle lines to R12, all ok in under a minute (`preset_h_to_a.log`); R1's and R12's full PARAM DUMP match tryout-a-rc4. Live only.

B rc4 by difference (2026-12-14): the 10 lines A rc4 -> B rc4 to all, all ok (`preset_a_to_b.log`); R1 and R12 match tryout-b-rc4 in full. Live only.

Remote-controlled calls (2026-12-14, B rc4, the others muted): `RB CALL` by radio plays a node's call now. The played nodes made passive first: call_enabled 0, chain_length 0 (no level, no rest), detection.scalar_onset_threshold 200000 / release 150000 (deaf, so no answers of their own); B's values (1, 30, 2000, 1500) set back after, every value read back (`remote_r9r10.log`, `remote_r3r6r8.log`).
- `remote_duet.py`: R9 calls, R10 answers 1 s later, 8 s pause, every third round R10 first; 31 rounds (`remote_duet_r9r10.log`).
- `remote_trio.py <cycle_s> <answerers>`: R3 leads every round (a second call one round in four), the answerers in random order (each 85 %), the tempo swinging slow -> fast -> slow over the cycle: answers 2.0 -> 0.45 s after, pauses 10 -> 2 s. Run with R6, R8, then R6, R8, R4 (`remote_trio_r3.log`). Stopped with all four muted. The owner's focus: R3.

## 2026-12-15: jingle mode, first board run (R12, branch claude/vigilant-thompson-er71qo a7a18e54)

- E0: WiFi OTA of the gateway failed (`OTA result=wifi_timeout`, no reboot); flashed by USB on COM14 with the
  owner's go. E0 now `role=gateway build=a7a18e54`: the older gateway refuses to relay JINGLE.
- R12: OTA to esp32dev-lr2-jingle by radio in 40 s (`r12_jingle_ota.log`); boots `role=jingle`, `notes=0 saved=0`.
- By radio (`r12_jingle_1.log`, `r12_jingle_2.log`): TONE 440 ok; LOAD 0 `e5 e5 e5:8` -> notes=3 crc=B428; SAVE ->
  saved=1; `NET * JINGLE GO in=500 bpm=120` -> R12 `go length_ms=2000`, the eleven Node-image boards answer
  `NET ERR not_allowed` (harmless).
- After a power cycle (`r12_jingle_3.log`): `state=loaded notes=3 crc=B428 saved=1`, same build (no rollback);
  GO replays without LOAD. The NVS save holds.
- Not judged here: sound and light by ear and eye (owner), sync between two nodes.
- 2026-12-15 13:20: R1-R10 to the jingle image by radio, 35-40 s each (`all_jingle_ota.log`); R11 never fetched the
  image (200 s timeout), stays on the Node image 38b6853f. Owner's note: "R11 is perp" (unclear).
- `jingle.py play jingle --nodes R1..R10,R12 --bpm 120` (`jingle_play_120.log`): every voice loaded and crc-checked,
  saved, GO in=3000 answered by all eleven (length 32 s). R12 got voice 11 (sleigh bells); voice 12 dropped.
- Jingle Bells on all twelve at 120 bpm (`jingle_play_120_all12.log`; R12 needed one resend).
- Star Wars from the owner's MIDI file (orchestral, 3:40, 13 tracks): the first 20 bars at 104 bpm (46 s) as 12 lanes:
  top strings, second strings, a keyboard line, harp, the trumpet melody, second trumpet, two horns, two trombones,
  two low string lines (woodwinds, timpani, percussion dropped). First play R1..R12 (`starwars_play.log`).
- Regrouped by layout.txt, high at the front, bass at the back: R2 R1 R5 strings and keys; R3 harp, R8 melody,
  R4 second trumpet; R7 R6 R11 horns and a trombone; R9 R10 R12 trombone and low strings. `play` gave up on R12 three
  times (a part lost each time at the 0.25 s pace); loaded by hand 0.8-1.5 s apart, all twelve saved and started
  (`starwars_play_layout.log`, `starwars_layout_go.log`).
- Star Wars b: timpani in place of the second trombone, the drum track as a tick line in place of the keyboard line
  (`swlanes.py`, lanes 8.0 8.1 6.0 4.1 4.0 3.0 3.1 5.0 9.0 9.1 11.0 D.0). Ticks on R12, timpani on R10, low strings R9
  R11, the rest as before. Loaded 0.9 s apart: all 29 parts first time, R12 too. Saved and started on all twelve
  (`starwars_b_go.log`).
- Low-tone test on R12 (jingle image with JINGLE TONE down to 30 Hz, built from c864b32f plus that change, OTA 35 s):
  120, 100, 90, 80, 70, 60, 50, 40, 30 Hz 2 s each: owner "nada". Then 140, 160, 200, 250, 300 Hz: owner "faint",
  "there", "good" while they played (`r12_lowtone_run1.log`, `r12_lowtone_run2.log`). The speaker's floor is about
  140-160 Hz, above the score's 104 Hz.
- Low-tone test on R12 again, one tone at a time, 3 s (`r12_lowtone_run3.log`): 120 super faint, 130 a bit there,
  140 there, 160 there but still faint, 180 acceptable, 200 a big jump.
- Jingle v2 (instruments, drum hits, the jingle mode's own synth, light by register, JINGLE LIGHT; branch
  claude/vigilant-thompson-er71qo 0dcab55f): all twelve by OTA, 30-54 s each (`jingle_v2_ota.log`), server stopped.
  Every node booted with its stored Star Wars voice from the old image, crc unchanged, `inst=sine`
  (`jingle_v2_status.log`): the stored format is compatible. Nothing played (owner: nothing plays until they say).
- Played on jingle v2 (2026-12-15 evening; scripts here, `*_room.py`, each prints the LOAD lines): Star Wars and Jingle
  Bells again; Ives, The Unanswered Question (owner's MIDI); Glass, Opening (owner's MIDI, the running line dealt
  note by note round nine nodes, `glass_room.py`); Daft Punk, Around the World (owner's MIDI, lines doubled, a house
  beat added, kick on six nodes, `dp_room.py`); original sketches: drum and bass 174 bpm (`dnb_room.py`), hip-hop
  104 bpm with an 8-bar drum solo on all twelve (`boom_room.py`), drill'n'bass on a 32nd grid at bpm=300
  (`drill_room.py`), polymetric percussion and blips, also in double time (`ae_room.py`); Tien Quan Ca, the melody
  read from the CC BY-SA voice-and-piano score on cantorion.org, harmony by hand (`anthem_room.py`).
- Jingle 859a3a06 on all twelve by OTA, 30-54 s each (`jingle_drumlight_ota.log`): each drum its own light colour,
  JINGLE VOL. Volumes saved: drums and bass 100, melody nodes 70.
- Power: the main supply is 12 V, 6 A. R8 stopped answering after the hip-hop solo (every node hitting together,
  the crash a long full-white flash) and R7, R8, R9 still reported playing past the piece's end; the owner rebooted
  all, R8 came back after its own reboot (`alive_check.log`, `alive_r8.log`). Estimated peak with every node's
  light and amp together: 7-8 A, over the supply. Since then the arrangements stagger unison hits (crash on two
  nodes only) and the melody nodes run at JINGLE VOL 70. Open: a cap on the flash brightness while playing.
- Loads by radio lose parts while nodes are busy; the room loads at 1.0-1.5 s per part and checks every node's
  STATUS (ticks, saved) before GO.
- 2026-12-15 17:00-18:40, the night test prepared, then held (owner): 10 of 12 went to the Node image rc3 (38b6853f)
  and were muted live (`node_rc3_back_ota.log`, `mute_after_ota.log`); R7 never took it (WiFi rssi -77, downloads
  fail "Verify Bin Header Failed", or no join), R1 downloads, reboots and comes back on jingle every time. Night driver
  `scripts/nightreach.py` (pitch per matrix, 11 pitches 500-6000 Hz, counters per node read until the reply is done:
  a broadcast RB STATUS brought no complete reply from any of twelve), two dry runs at 3000 Hz
  (`night_dryrun*/`): about 25 s per caller at 2 calls; front and back halves hear among themselves, few links across
  the middle. Then the owner held the test: all twelve back to jingle 859a3a06 (`jingle_back_ota.log`, R12 on the
  third try). R1 had lost its saves after the hip-hop (voice and volume): reloaded (`r1_reload.log`).

## Night listening test 2026-12-15/16: who hears whom per pitch

Node image rc3 (38b6853f) on R2-R12, R1 left on jingle (three radio OTAs rolled back even after a fresh power-up;
suspect R1's power). `scripts/nightreach.py`: all nodes on one pitch (range pinned), one caller at a time, 8 x RB CALL,
the others muted, `heard.valid` per listener; 11 pitches 500-6000 Hz, passes in rising, falling and shuffled order.
Folders: `night_2026-12-15/` (stopped by the owner), `night_2026-12-15b/` (main run), `night_2026-12-16-grainreasons/`
(3000/3500 Hz with the refuse reasons of listeners within two steps), `night_2026-12-16-rise/` (the rise call
`pretryout_trill-taper-rise`, range pitch..pitch+750, reasons on). Radio dropouts 19:42-21:30 and 23:58 (no node
rebooted; outside traffic suspected). Self-test of all eleven at 23:20: `selftest_night_2026-12-15.log`.
Owner: speaker and mic both face up (ceiling) on every node, the mic the highest point. Target (owner): reliable at
one step (1.3-1.9 m), clearly 0 beyond one or two steps.

Interim results (before the reasons runs; the morning report follows), share of the 8 calls detected:

| Pitch | 1 step | 2 steps | 3+ steps |
|---|---|---|---|
| 750 Hz | 90 % | 74 % | 69 % |
| 2500 Hz | 64 % | 40 % | 24 % |
| 3000 Hz | 66 % | 20 % | 6 % |
| 3500 Hz | 74 % | 52 % | 36 % |
| 4000 Hz | 68 % | 56 % | 25 % |

- 3000 Hz has the right falloff. Grain round with reasons (front callers R2-R6): one step 81 of 82 calls (interim count, front callers only; the whole round: 65 % at 3000 Hz, `night_report_2026-12-16.txt`); two steps
  refused almost only on `failed=amp`. Tone level per pair steady within ±2 %: one step about 1600-2150, two steps
  about 1450 (the limit `detection.amp_medium` is 1500); R3->R7 (two steps, same column) about 2330.
- One-way pairs: a per-node lean (heard more than it hears, per pitch) predicts their direction in 72-100 % per pitch.
  The lean changes with pitch: unit speaker / mic / case resonances. Directions flip between sessions (2026-12-11 vs
  tonight) when a node's output changes.
- R7: self-test tone 836184 on 2026-12-11 (the loudest) and 331385 tonight, -8 dB; weakest caller at almost every pitch.
  R5 -2.6 dB. The others within ±2 dB.

### Morning report (2026-12-16, whole night)

Steps = hops between neighbours in layout.txt (R2-R3, same column, 1.9 m, is two steps). Detected calls capped at the
calls played: at 500-1500 Hz listeners counted more detections than calls (room noise), so those pitches say little.
Full tables: `night_report_2026-12-16.txt` (`scripts/nightreport.py`), level fit `peakfit_2026-12-16.txt`
(`scripts/peakfit.py`).

| Call, pitch | 1 step | 2 steps | 3+ steps |
|---|---|---|---|
| grain 2500 Hz | 64 % | 41 % | 22 % |
| grain 3000 Hz | 62 % | 11 % | 6 % |
| grain 3500 Hz | 74 % | 45 % | 34 % |
| grain 4000 Hz | 68 % | 43 % | 26 % |
| grain 6000 Hz | 64 % | 55 % | 44 % |
| rise 2500 Hz | 71 % | 65 % | 31 % |
| rise 3000 Hz | 72 % | 53 % | 27 % |
| rise 3500 Hz | 69 % | 60 % | 49 % |

- Stable over the night: the one-step rate per pass moved by at most 7 points at 2500-6000 Hz.
- Grain 3000 Hz is the only setting near the target shape (two steps 11 %, three 6 %), but one step is only 62 %:
  8 of 32 one-step directions never heard (R3>R8, R7>R8, R7>R6, R7>R11, R6>R11, R11>R10, R10>R12, R12>R10).
- The rise call hears about 10 points more at one step and reaches much farther (two steps 53-65 %): wrong for the
  target. 2026-12-12's "rise better" holds for neighbours only.
- Why calls are refused, per pitch and step: at one step mostly fragments (`duration_too_short`, pieces of 3-9 ms when
  the level only touches the onset 2000), then `failed=amp` on whole calls; at two steps the same plus
  `strength_too_low`. Carrier amp at 3000 Hz: one step median 1844 (6 of 25 pairs below the limit 1500), two steps 1459.
- Per-node level fit from the loudest level each listener logged while a caller played (silent pairs included):
  **R7's speaker is 4-7 dB below the others at every pitch**, grain and rise; every other speaker and mic within
  about ±3 dB (R2's mic hears 2-3 dB more). After the node terms only 1.0-1.4 dB per pair is left: no position in the
  room is shadowed.
- Level falls only about 2.6 dB from one step to two (3000 Hz: 4340 vs 3240, peak level): the room is reverberant,
  distance alone separates neighbours from the next ring by little. With the amp limit in the middle of that narrow
  band, a node difference of 2 dB turns a pair into 100 % one way and 0 % the other: that is the odd asymmetry.

- Ceiling (owner): about 3 m over R1, R2, R5, R3, R4, about 2 m over the rest. A dominant ceiling bounce would make
  the low-ceiling back louder and flatter; it is the opposite: neighbours at the back hear 1-3 dB less than at the
  front at every pitch, and level falls little with distance in both parts (front 2-step data only R2-R3). So no
  single bounce: the whole room's echo. No detection value separates one from two steps at every pitch (strength,
  amp, length, contrast checked 2000-6000 Hz); only length at 3500 Hz (min 300 ms keeps all one-step calls, 23 % of
  two-step ones). The max length 450 ms refuses echo-stretched neighbour calls at every pitch.

- Gap fill as a distance sign (checked 2026-12-16 on call-sized refused occurrences): the echo fills the grain
  call's 15 ms gaps already at one step (above release 78 % of the call at 3500 Hz, longest unbroken stretch 78 ms
  against 25 ms pulses); at two steps less, not more (73 %, 44 ms), because the level is lower. The echo dominates
  from one step on: a check on the call's start would have only the first ~5 ms of each pulse (the ceiling path's
  delay) and about 3 dB more separation than level. Not pursued.

What follows for tomorrow:

- R7 first (speaker, wire, supply): it alone kills three of the eight dead one-step directions at 3000 Hz.
- Moving nodes is a weak lever: no shadowed spots, and doubling the distance costs only about 3 dB. Spacing the rows
  wider would add little; levelling volumes (item 5) and the detection pass (item 7) act on the real cause.
- The detection pass has the numbers it needs: one-step calls arrive at amp 1600-2150 and level about 4300, two-step
  calls at amp about 1450 and level about 3200. A limit between those works only once the node spread is levelled.

### For the next day (filtered 2026-12-16 with the owner)

Still a good idea:

1. Check R7's speaker (-8 dB since 2026-12-11): by ear next to another node, the speaker wire and cable, the voltage
   at the node. The likeliest single hardware fault.
2. R1's power: another supply or cable, or flash by USB. Until then it stays on jingle and is missing from the tests.
3. R5's speaker (-2.6 dB), with R7.
4. A short self-test of all nodes at the start of each session (about 2 min), so a drifting speaker shows first.
5. Level each node's volume from its self-test value: pairs get symmetric without moving anything. A settings
   decision.
6. The pitch for the one-step target: 3000 Hz has the right falloff; decide after the morning report (back nodes,
   rise call, reasons). A settings decision.
7. Detection as its own tuning pass: the tone-level limit (`detection.amp_medium` 1500) sits at the one-/two-step
   line; tonight's reasons are the basis. Not as a side change.
8. The OTA speed-up on main (approved): last network that worked first, overlapped updates, retry on the node.
9. Another radio channel for the nodes if the evening dropouts come back (on main).

Dropped or changed:

- Turning nodes (R7, R12, R5) or "speakers beam one way": wrong, all face the ceiling. Instead hardware (1, 3) and
  levelling (5).
- Moving nodes because of one-way pairs: these come almost entirely from the node's own loudness and hearing at
  that pitch, not from its position.
- The dead pairs R4-R12, R5-R12: no fault, 4.8 and 5.7 m apart; right for the target.

Open:

- 1500-2000 Hz: neighbours worse than farther nodes. Does not matter for the target; in the report only.
- Moving or raising nodes: only if one step is still not reliable at the chosen pitch after 1 and 5.

## Day runs 2026-12-16: max length 500, grain vs no grain, same-day control

`scripts/nightreach.py` as in the night, R2-R12 (R1 on jingle), reasons at every pitch, one pass per round. Max length
`detection.scalar_max_duration_ms` 500 instead of 450 (every call refused as too long in the night was 451-471 ms;
RB plan_check prints "fail" at 500, needing 620 ms of history against 576, but that sum is the conservative one: the
start-anchored contrast and amp windows need 520). No grain: `output.broadband_level 0`. Folders
`day_2026-12-16-*`, tables `day_report_2026-12-16.txt`. Heard, 1 / 2 / 3+ steps:

| Pitch | control: grain, 450 | grain, 500 (09:08) | grain, 500 (10:39) | no grain, 500 (09:5x) | no grain, 500 (11:3x) |
|---|---|---|---|---|---|
| 2000 Hz | - | - | 79 / 78 / 74 % | - | 73 / 62 / 60 % |
| 2500 Hz | 70 / 48 / 32 % | 65 / 54 / 34 % | 75 / 49 / 25 % | 82 / 66 / 36 % | 85 / 76 / 44 % |
| 3000 Hz | 71 / 28 / 10 % | 72 / 28 / 9 % | 68 / 16 / 10 % | 75 / 35 / 11 % | partial (8 of 32) |
| 3500 Hz | 82 / 53 / 40 % | 93 / 66 / 39 % | 89 / 66 / 32 % | 93 / 62 / 49 % | 92 / 67 / 58 % |
| 4000 Hz | partial (18 of 32) | 88 / 55 / 33 % | 79 / 54 / 35 % | 85 / 64 / 42 % | partial (18 of 32) |

- Max 500 removes the too-long refusals (control at 3500 / 4000 Hz: 23 / 37 at one step; at 500: 0-3, 24 once).
  At 3500 Hz it lifts one step from 82 % to 89-93 %, and two steps from 53 % to 66 % with it. At 3000 Hz no call
  was too long: no effect, as expected.
- Day vs night: two steps at 3000 Hz is 16-28 % in the day (control included) against 11 % in the night: the
  daytime room, not the setting.
- No grain: neighbours a little better at 2500 Hz, the reach beyond one step larger at 3500 / 4000 Hz (3+ steps
  49-58 % against 32-39 %). The grain helps the one-step target.
- Radio worse in the day: R12 missed its caller turn four times, some nodes stayed unmuted for one matrix (calls
  off, they may have answered). The restore after the control left R2, R5, R6, R7 unconfirmed; a second restore
  muted all (13:19).

### Neighbours first (owner, 2026-12-16 afternoon): amp, then the thresholds

Intermediate goal (owner): near 100 % of neighbours at any pitch; farther nodes heard too is acceptable. R7 left out
(`--skip R7`, new in nightreach.py). Comparison `day_compare_2026-12-16.txt` (`scripts/cmpruns.py`, R7 out).

| Pitch | 550 ms + amp 1200 | + onset 1600 | + release 1000 | + both |
|---|---|---|---|---|
| 2000 Hz | 100 / 97 / 75 % | 98 / 97 / 73 % | 88 / 90 / 73 % | 65 / 62 / 70 % |
| 2500 Hz | 100 / 88 / 41 % | 100 / 93 / 39 % | 89 / 81 / 39 % | 84 / 69 / 27 % |
| 3000 Hz | 88 / 41 / 9 % | 84 / 44 / 11 % | 78 / 39 / 11 % | 85 / 44 / 12 % |
| 3500 Hz | 95 / 98 / 56 % | 95 / 95 / 57 % | 84 / 91 / 61 % | 80 / 89 / 56 % |

- Max 550 + amp_medium 1200 is the best setting: neighbours 88-100 %, no added noise detections at 3000-3500 Hz.
- Onset 1600: no gain, more scraps. Release 1000: fewer scraps, but the calls take in the echo tail (valid length
  median 375 -> 460 ms) and come out too long or fail amp. Both: worse. The thresholds stay at 2000 / 1500.
- Left at 3000 Hz: R6>R11, R8>R6, R11>R10, R10>R12 at 0/8, level 2800-4000 but the call arrives in scraps
  (`duration_too_short`, `longest_island_too_short`, `strength_too_low`).
- Radio: every run degraded towards its end (3500 / 4000 Hz, played last): a listener whose log-off failed kept
  mirroring by radio, and the traffic took the next commands down. nightreach.py now sets node.radio_log 0 on all
  before each matrix and retries the log-off.
- Max length 550 checked in the data: calls of 501-550 ms come out valid like the shorter ones (max550 run: 69
  valid, release1000 run: 350 valid of 356). Bin track for the shape: 120 + 550 + 20 + 1 = 691 of 1024 ms.
- Review of the earlier sessions (2026-12-16 evening): the amp 1200 and threshold runs ran 16:34-19:41, one pass
  each, so the settings are confounded with the evening hours; "the daytime room" (above) is not shown either: day
  runs had nodes left unmuted, and no day noise floor was measured. amp 1200 and max 550 were never run in loud
  noise (false alarms: 2026-10-15-ampthr1500-noise found music let through when the amp limit went down, older
  detector).


## 2026-12-16 evening: stitching (debounce 30 + max gap 30, max 545, amp 1200, grain), R7 out

Max gap alone cannot exceed the release debounce (an occurrence closes after debounce ms below release), so the
run raised both to 30 ms; max length 545 keeps 545 + 30 within the 576 ms history.

| Pitch | base 550+amp1200 (day) 1 / 2 / 3+ steps | stitch 30 (night) |
|---|---|---|
| 2000 | 100 / 97 / 75 % | 97 / 85 / 72 % (extra 577) |
| 2500 | 100 / 88 / 41 % | 97 / 74 / 47 % |
| 3000 | 88 / 41 / 9 % | 86 / 42 / 6 % |
| 3500 | 95 / 98 / 56 % | 100 / 91 / 76 % (17 directions) |
| 4000 | 89 / 72 / 61 % (9 dirs); redo 98 / 81 / 62 % (22 dirs) | radio failures, 5 directions only |

At 3000 Hz "duration_too_short" fell from 492 to 106 lines: stitching joins the scraps, but the joined calls then
fail strength or amp; the four weak pairs stay weak (R6>R11 0/8, R11>R10 0/8; R8>R6 now 8/8, R10>R12 5/8).
No gain overall: keep debounce 20 / gap 20. Radio: 20 command failures, all at the run's end (4000 Hz) despite
radio_log 0 first.

## Night 2026-12-16 22:01-00:25: redo of the runs with gaps (redo_compare_2026-12-16.txt)

Most redos have all 26 one-step directions now; still short: max500-b 3000 Hz (5), nograin-max500-b 4000 Hz (8),
onset1600-release1000 3500 Hz (0, radio). The redos ran by night, the originals by day.
- Values from few directions were flattering: release1000 at 4000 Hz 100 % on 6 directions -> 88 % on 17.
- With full data B (550 + amp 1200) stays best at 3000 Hz (88 % against 68-80 % for the max-500 variants) and level
  with onset 1600 at 4000 Hz (98 %; B reaches farther, 81 / 62 % at 2 / 3+ steps against 74 / 46 %).
- 450 control at 4000 Hz: 72 % one step (26 directions).
- Listen-only mode tested 00:26 (15 s at 3000 Hz, all muted): 0 detections on every node.

## Room conditions (owner, 2026-12-17)

No heater in the room, and it does not warm up during the day: temperature and heater are not variables here. The
known day-night difference is traffic noise coming in through the transom window (Oberlicht). Today's quiet and noise
counts (from 08:00) measure that day floor; the A-B-A-B rounds show whether it costs detections. The transom
stays as it is through the whole morning run.

## Day 2026-12-17 08:00-11:25: quiet, A-B-A-B, noise (A = stored 450 / amp 1500, B = 550 / amp 1200), R7 out

- Quiet (08:00-08:29, rush hour, transom as always): 0 detections on every node at 2000-3500 Hz, A and B.
- A-B-A-B (day_abab_2026-12-17.txt), 1 / 2 / 3+ steps: B 94-97 / 96 / 67-69 % at 2000, 100 / 78-81 / 42-45 % at
  2500, 81-83 / 32-35 / 10-11 % at 3000, 100 / 99-100 / 59-64 % at 3500; A 41-84 % at one step. Both rounds of
  each agree. B by day is close to B on 2026-12-16 (3000: 81-83 against 88 %; 3500: 100 against 95 %): the day
  traffic costs no visible detections.
- "Noise" round (10:52-11:24): bench_audio.wav played on the lab PC, but no speaker is in the tryout room (owner,
  2026-12-17): it was a second quiet round. A 0 detections; B 1-3 per node in 150 s at 2000 Hz (seven nodes), 0-2
  at 2500, from the room itself (the 08:18 quiet B round had 0). B at 3000 / 3500 has no data: the nodes stopped
  answering by radio. Pings at 11:25: all twelve answer, uptime ~40 h, so no reboots, not power: radio. False
  alarms under music or speech remain untested for B.
- Radio dropouts grew through the morning (R12 from 08:56, R11 from 09:58, five nodes by 11:12).

## Radio dropouts, first look (2026-12-17 11:30)

- Quiet radio: 12 x 15 single pings from the gateway, 180/180 answered, 0.09 s each. Links are fine, R10-R12 too.
- Node counters after ~40 h (radio_counters_2026-12-17.txt): queue_full 0, outbox_full 0, tx_failed 4-39 on
  28-58 k frames; log frames are about half of every node's sends (12-39 k). R11 / R12 receive ~10 % fewer frames
  than R3 / R9.
- Replay of one caller round (R8, 8 calls) with five listeners mirroring full logs (radio_log 10): 103/105 pings
  between the calls, every log-off at the first try. The load of one round alone does not break it.
- Failures cluster after the reasons pitch (A rounds at 3000 Hz, where A rejects more and the listeners log more)
  and grow through a run; restore always gets through (PARAM LOAD turns every radio_log off).
- gwsend.py opened the port with DTR and reset the gateway each time (fixed); nightreach.py never did.
- nightreach.py now logs per matrix the gateway's counters (rx, queue_full, ...) and every node that mirrored log
  lines unasked ("RADIO ... stray_log"): the next run shows which of the two it is.

## Radio diagnosis run 2026-12-17 15:45-16:19 (setting A, reasons at 3000 Hz, day_2026-12-17-radiodiag-A)

- Gateway: queue_full 0, tx_failed 0, outbox_full 0 all run. Not the bottleneck.
- Unasked log lines during the run: few (R8 = 29 the most, between 3000 and 3500). Not the flood.
- Nodes: no reboot, queue_full 0, tx_failed +0 everywhere (radio_counters_2026-12-17-b.txt against -a).
- Pattern: R12 stopped answering right after R11 had called (15:53), R11 right after R10 (16:00); both came back by
  themselves by 16:10 and called at 3500 Hz without a failure. While "absent" they kept receiving frames (rx rose
  like everyone's) but ran fewer commands (R11 / R12 +100 against 134-168): the gateway's command broadcasts (three
  repeats a few ms apart, no MAC retry) did not reach them, the unicast replies with retries did.
- 3000 Hz (listeners log reasons by radio) had the most failures again (8 of the run's 11).
- Unexplained: R8 sent ~15 k log frames between 11:35 and 15:45 while the room was idle (gateway rx 15 k);
  radio_log was 0 when asked at 16:25.

## Gateway moved from R1 to R8 (owner, 2026-12-17 ~16:20)

At R1 the gateway was ~5-7 m from R10-R12, the nodes that dropped first. Near R8 every node is within ~4 m.
- Quiet pings: 177/180.
- Same run as the diagnosis up to 3000 Hz (setting A, 2000 then 3000 Hz with reasons, day_2026-12-17-radiodiag-gwR8):
  0 failures, every caller 8/8 queued, no node absent; at R1 the same stretch had R12 gone after 2000 Hz and 8
  failures at 3000 Hz. One run only; the next long runs confirm it. Gateway stays near R8.

## Evening 2026-12-17: new image, room capture, 3000 Hz matrix

- Image 7fb8bb77 (rc3 + RB TRACE / RB CLIP) on R2-R11 by OTA, 35-63 s each; R12 got the command but never fetched,
  was unreachable ~6 min (uptime unbroken, so no reboot), came back on rc3. R1 stays on jingle.
- Matrix 3000 Hz on the new image (setting A, reasons at 3000): one step 68 / 24 / 7 %, the same as the gateway-at-R8
  run on rc3 (68 / 18 / 5 %): normal operation unchanged. No radio failure.
- Room capture (room_2026-12-17, roomcap.py, R1 / R7 / R12 out), 2000 and 3000 Hz, two calls per caller, clips of
  every caller's own first call and of it at R8 (34 WAV, R6's own 2000 Hz clip half lost by radio). The trace hold
  came late: the call had begun before the first window, so the call starts are cut (fixed: hold 0.9 s after the
  reply, 2.6 s held). What the traces show anyway (room_report_2026-12-17.txt, medians):
  - level at the pitch over the floor: own 72-84 dB, 1 step 52-58, 2 steps 53-57, 3+ steps 48-54: from one step to
    three or more only ~4 dB at 3000 Hz, ~4.5 dB at 2000 Hz.
  - the call stays within 10 dB of its peak 368 ms on its own mic, 440-576 ms at the listeners: the room stretches it
    by 100-200 ms.
  - the tail falls ~9 dB per 100 ms at the listeners at 3000 Hz (RT60 ~0.65 s), 9-15 dB at 2000 Hz.

## Room capture rerun, night 2026-12-17/18 (room_2026-12-17c)

The capture again with the corrected timing (wait 0.9 s, hold 2.6 s), at 2000, 3000 and 3500 Hz. Callers R2-R6 and R8-R11;
left out: R1 (jingle), R7, and R12 (still rc3). Clips of every caller's first call at the caller and at R3, R8 and R11.
Gateway E0 moved by the owner to the room centre (R6/R7/R8) at ~23:25. 486 traces, 99 clips, 0 failures, 23:29-00:20.
The report is in room_2026-12-17c/room_report.txt.

- The level at the pitch over the floor at listeners: 1 step 65 / 65 / 67.5 dB (2000 / 3000 / 3500 Hz), 3+ steps
  61.5 / 59 / 62.5 dB: 4-6 dB from one step to three and more. The ranges overlap: the weakest 1-step pair
  (57 dB at 2000 Hz) is below the median 3+ pair, the loudest 3+ pair (68 dB) above the 1-step median. Level alone
  does not separate one step from far in this room (the reach goal of 2026-12-16).
- Own mic: 84-90 dB over the floor; R5 at 2000 Hz only 76 (the others 83-90), at 3000/3500 Hz normal.
- Time within 10 dB of the peak: 368 ms at the own mic, 430-500 ms at listeners at every distance. Tail to floor+6 dB
  420-530 ms, falling ~10 dB per 100 ms (RT60 ~0.6 s; own mic 0.47 s). No pitch is drier than another.
- 3500 Hz arrives 2-4 dB louder than 2000/3000 Hz at every distance.
- room_2026-12-17b: the first try of the same run, stopped at 23:22. From ~23:12 R11, then nearly every node, stopped
  answering. A reboot of R11 and moving the gateway did not help; resetting the gateway (RTS on COM14) brought all 12
  back. R11 had rebooted unmuted and called on its own, so that data is not used.

### What separates neighbours from far nodes (scripts/roomsep.py, 2026-12-18)

Question (owner): how do neighbours get heard 100 %, and nodes further away excluded? Tested on room_2026-12-17c,
listener traces only, "keep every 1-step pair" as the bar:

| feature | lets through at 2 steps / 3+ steps (2000, 3000, 3500 Hz) |
|---|---|
| level, one threshold for all nodes | 100/97 %, 100/76 %, 81/49 % |
| level, one threshold per listener | 53/38 %, 50/19 %, 50/6 % (peak level) |
| level minus the caller's own-mic level | 94/85 %, 94/43 %, 75/40 % |
| onset steepness, first 80 ms vs peak, front vs late | 85-100 % everywhere: no use |

- A pair's level repeats: two calls of the same pair differ by a median 0.5-1 dB at 3000/3500 Hz (2 dB at 2000).
  Pairs differ from each other by sd 3-4 dB, A->B vs B->A by 2-3.5 dB. The overlap is fixed per pair, not noise.
- The biggest single cause is the listener: with a threshold per listener, 3+ steps drop to 6-19 % at 3000/3500 Hz.
  That threshold was fitted on these same 2-4 neighbours per listener, so the real figure is worse; it needs a
  second run to check.
- The room smears the onset: 8 ms windows show no sharper start at 1 step than at 4.
- Duration above a fixed level grows as the caller comes closer: above floor+50 dB at 3000 Hz, 508 / 496 / 464 ms
  (1 / 2 / 3+ steps), over 550 ms for 23 / 9 / 0 %. A max-duration gate therefore rejects neighbours first and far
  nodes never. That fits the day result that B (max 550) beats A (450) at one step.

### Gateway hang 2026-12-17 23:12-23:27: code read (2026-12-18)

No bug in our net code fits. rx is counted when poll() takes a frame from the 32-slot queue and the only drop there is
queue_full (0, and current, since rx rose by 3), so the frames never reached the gateway's receive callback.
SeqFilter (commands only, one commander per node), the reply joiner, counters, peer tables and the serial gate are all ruled out.
Best fit: the gateway's radio state itself (channel or WiFi driver) degraded, the weakest link (R11) first, then most nodes. A
reset fixed it at once; moving the gateway and rebooting R11 did not. The afternoon "far nodes lose broadcasts" may be
an early stage of the same thing. Proposed: live channel and heap in NET STATUS; WiFi.persistent(false),
setAutoReconnect(false) and power save off in NodeNet::begin(); a radio restart command, triggered automatically
when named commands get no replies; until then roomcap.py pulses RTS after 3 failed asks in a row.

## Max duration 550 vs 660 on the 784 ms history, 2026-12-18 11:20-12:30 (maxdur_2026-12-18-*)

Image 5ec485b4 (feature history 784 ms) on R2-R12 by one otaeach round (R2-R11 in 4.5 min, R12 at the first try this
time). Chain scripts/maxdur_2026-12-18.sh: quiet listen with C, then B-C-B-C at 3000/3500 Hz, amp 1200 in both, R7
and R12 left out. The plan check allows 664 ms with the presets' 20 ms debounce, so C = 660. 0 radio failures (gateway reset before).

| heard 1 / 2 / 3+ steps | B1 (550) | C1 (660) | B2 (550) | C2 (660) |
|---|---|---|---|---|
| 3000 Hz | 91/43/10 | 91/34/12 | 95/38/13 | 91/41/12 |
| 3500 Hz | 100/94/60 | 100/94/60 | 98/92/66 | 100/94/64 |

- No difference between 550 and 660. At 3500 Hz no listener refused a call as too long (reasons: 149-180
  duration_too_short, i.e. trill fragments, 3-6 strength_too_low). The room-trace estimate (calls longer than 550 ms
  above a fixed level) does not carry over to the detector: its onset/release thresholds and the trill dips cut the
  call into shorter pieces. The max-duration explanation of B beating A is not confirmed; B also lowers amp (1200 vs 1500).
- Quiet listen with 660: 0 detections on every node at both pitches.
- At 3500 Hz the neighbours are already at ~100 %; the problem is the far side: 60-66 % at 3+ steps. At 3000 Hz
  91-95 % / 10-13 %. Excluding the far nodes, not reaching the neighbours, is the open part, and the max duration is not
  the knob for it. Next candidate: a threshold per listener (room capture: 3+ at 6-19 %).

## Per-listener onset threshold at 3500 Hz, 2026-12-18 12:45-14:15 (cal_/thr_/thr2_2026-12-18-*)

Owner ok 2026-12-18 ("ja" to the per-node threshold). Calibration: B at 3500 Hz, 2 passes, every listener logging
`RB level peak=` (--reasons-m 20). scripts/calthr.py takes per pair the loudest 16 seconds (one per call) and sets each
listener's onset midway between its quietest neighbour (p10) and its loudest 3+ call (p90), at most 0.9 x the
quietest neighbour (cal_thr.json; 2520-5644, shared 2000). 7 of 9 listeners separate cleanly; R2 (only neighbour R5
measured, R1 is on jingle) and R10 overlap.

| heard 1 / 2 / 3+ steps, 3500 Hz | B | per-listener |
|---|---|---|
| first try, release raised at the same ratio (thr_) | 99/92/67, 100/94/65 | 22/13/6, 23/12/6 |
| onset only, release stays 1500 (thr2_) | 100/94/69, 100/94/68 | **100/50/12, 100/50/12** |

- Raising release too cut every call at the trill dips into 4-15 ms pieces (531 duration_too_short): keep release shared.
- Onset only: neighbours 100 % in both rounds, 2 steps 50 %, 3+ steps 12 %, identical pairs in both rounds, 0 extra
  detections (B: 8-13). Of the 3+ hearings, 3 of 4 pairs are listener R2 (R6, R8, R11 -> R2: its onset is low because
  R5 is its only measured neighbour) and one is R11 -> R4. Without R2 as listener, 3+ steps are about 3 %.
- The thresholds were set only during the runs (PARAM LOAD after each matrix); nothing is stored on the nodes.

### R1 back to the Node image failed; second calibration with R12 (2026-12-18 14:15-14:50)

- R1 (jingle 859a3a06) fetched the Node image whole twice (5ec485b4, then 3cbcfe83) and was back on jingle each time,
  rebooted ~25 s after the start: the new image crashed at boot and the bootloader rolled back. Not the 784 ms
  history (3cbcfe83 does the same); R2-R12 came back from jingle the same way on 2026-12-15/16. Needs USB (COM3) to read the crash.
- cal2_2026-12-18-B (R7 left out, R12 in): thresholds within 5 % of the first calibration on R3-R11 (cal2_thr.json).
  R2 rose from 2520 to 5581: in the first run R5 -> R2 had weak calls (p10 2800), now 6202. R12: 4059.

### Before storing: the 3500 Hz thresholds at 3000 Hz and on A (2026-12-18 16:55-17:53, thr3_2026-12-18-*)

Owner ok 2026-12-18 ("Yes" to testing before storing). cal2_thr_onset.json (onset only, release 1500), R7 left out.

| heard 1 / 2 / 3+ steps, per-listener onset | round 1 | round 2 |
|---|---|---|
| B at 3000 Hz | 39/6/0 | 38/6/0 |
| A at 3000 Hz | 38/6/0 | 39/6/0 |
| A at 3500 Hz | 100/50/2, extra 8 | 100/55/2, extra 12 |
| B at 3500 Hz (thr2_, R12 left out) | 100/50/12 | 100/50/12 |

- Thresholds calibrated at 3500 Hz are far too strict at 3000: a listener's level depends on the pitch, so one onset per
  node holds for one pitch, not for the stored range (1850-3150). Not stored.
- At 3500 A beats B on the far side (2 % vs 12 % at 3+), with 8-12 extra detections (B with thresholds: 0).
- Next: calibration at 3000 Hz (cal3_2026-12-18-B3000), then A and B with it (thr4_).

### Calibration at 3000 Hz and the test with it (2026-12-18 17:55-18:33, cal3_/thr4_2026-12-18-*)

cal3_thr.json (B, 2 passes, R7 left out). Onset per listener at 3000 vs 3500 Hz: R2 4389/5581, R3 4165/4553, R4
3478/4532, R5 3498/5635, R6 3184/4739, R8 2981/4837, R9 2091/5431, R10 3187/4700, R11 3950/4084, R12 2787/4059.
The ratio runs from 0.39 (R9) to 0.97 (R11): each listener's level changes with the pitch in its own way, so a shared
factor per pitch does not carry one calibration to another pitch. R9 (60 % of 3+ calls over it) and R12 (17 %) overlap.

| heard 1 / 2 / 3+ steps at 3000 Hz | |
|---|---|
| B shared onset (the calibration run, 2 passes) | 88/35/9, extra 3 |
| B + per-listener onset (3000 calibration) | 85/26/2, extra 0 |
| A + per-listener onset (3000 calibration) | 75/25/3, extra 0 |

- At 3000 the per-listener onset takes the far side from 9 % to 2 % for 3 points of neighbours; A loses 10 more.
- Best measured so far: 3500 Hz with per-listener onset (A 100/50-55/2, B 100/50/12). The stored range (1850-3150)
  would need a calibration per pitch. Nothing stored; waiting for the owner.

## Research: a threshold without the layout (2026-12-18, scripts/ranktest.py, scripts/rankfit.py)

Question (owner): the calibration needs a central PC that knows the positions; could a node find its own threshold
alone? Tested on the calibration runs already made (pcal_ at 2000-3500, cal2_, cal3_), in-sample, no sound.

- **rank-k** (a node knows only how many neighbours it has, k): threshold between its k-th and (k+1)-th loudest
  caller. Neighbours among the k loudest: 58 % at 2000, 69 % at 2500, 77-85 % at 3000, 73-77 % at 3500. Heard
  1 / 2 / 3+ steps: 81-90 / 39-57 / 2-22 % (layout rule on the same calls: 100 / 50-61 / 6-42 %). It separates the
  far side as well as the layout rule, from 3000 up better, and loses 10-20 % of neighbours.
- **gap** (knows nothing; the widest level step among its 5 loudest callers): no clear step exists (largest
  gaps 1-5 dB, picked k anywhere from 1 to 5): neighbours 62-81 %. Not usable.
- **caller-corrected rank** (take each caller's average loudness out first, from the levels all nodes heard; no
  layout needed): 0-4 more right of 26, little gain. Caller loudness spreads only +-2 dB with R7 out.
- Who breaks the ranking, again and again: R5 (the middle of the front diamond) ranks below 2-step callers at R2,
  R3 and R4; R9 below others at R10 and R12; R11 above neighbours at R3 and R4 (3 steps); R6 at R10 and R12. Not
  the caller's loudness (corrected above): the path, i.e. position, reflections, or "steps" not matching metres in the
  diamond rows.
- Conclusion: the layout-free version is possible at 3000-3500 Hz if a node is told its neighbour count, at about
  90 % of neighbours instead of 100 %. Below 3000 the room's ranking is too mixed. Fully autonomous (not even k)
  does not work here.

## Onset per pitch: calibration at four pitches, test between them (2026-12-18 20:07-22:10, pcal_/ptest_2026-12-18-*)

Firmware 14a4c3d4 (detection.scalar_onset_2000..3500, decisions/2026-12-18-onset-per-pitch.md) on R2-R12 by OTA.
Calibration B, 2 passes per pitch, R7 left out (pitchcal_thr.json):

| onset | 2000 | 2500 | 3000 | 3500 |
|---|---|---|---|---|
| R2 | 5502 | 5562 | 4668 | 5836 |
| R3 | 6686 | 5004 | 3969 | 5150 |
| R4 | 5284 | 3889 | 3511 | 4278 |
| R5 | 6169 | 5306 | 3634 | 5258 |
| R6 | 6131 | 4351 | 3087 | 5047 |
| R8 | 3272 | 3429 | 2896 | 4809 |
| R9 | 4184 | 4715 | 3244 | 5306 |
| R10 | 3312 | 3392 | 3191 | 4563 |
| R11 | 3659 | 3868 | 3793 | 3870 |
| R12 | 3317 | 3411 | 2700 | 4055 |

| heard 1 / 2 / 3+ steps | shared onset (calibration run) | table, A | table, B |
|---|---|---|---|
| 2000 | 98/94/74, extra 1940 | | |
| 2250 (between points) | | 88/56/24, extra 8 | 90/61/21, extra 12 |
| 2500 | 100/79/41, extra 51 | | |
| 2750 (between points) | | 83/44/5, extra 0 | 85/55/7, extra 8 |
| 3000 | 84/38/10, extra 15 | | |
| 3500 | 100/94/53, extra 40 | | |

- Between the points the line does not hold for every pair. Neighbours lost (under 6 of 8): 2750 R2->R5, R5->R3,
  R9->R11, R11->R10 (R5->R4 in A); 2250 R4->R3, R9->R11, R10->R12 (A), R5->R2 (B). R9->R11 at both midpoints in
  both presets. Each of these passed at the calibration pitches (threshold at most 0.9 x the quietest neighbour
  there), so its level dips between two points below the line: a resonance of speaker, mic or room.
- The far side drops a lot (2750: 5-7 % at 3+, the shared onset would be ~25 % between 2500 and 3000), neighbours
  83-90 %.
- 2000 Hz with the shared onset: 1940 extra detections, every listener; at 2000 the nodes hear something besides the
  calls (not checked yet).
- B slightly ahead of A in both midpoints (2-5 points of neighbours).
- Next candidate: a point per listener bin (every 250 Hz, the bank's spacing) so no listener bin is interpolated.

Radio fix 6f4775c7 (channel / heap in NET STATUS, radio state from code, gateway self-restart on a stall): gateway E0
by its own OTA at 22:12 (confirmed, channel 1, heap 201980, reset=sw), R2-R12 by otaeach 22:14-22:19 (ota_6f4775c7.log,
all muted, channel 1, heap_min ~96 KB). R7 rebooted once more about a minute after its update (uptime 54 s at 22:21),
on the new build.

### Does a calibration repeat? (2026-12-18 23:50, no sound: existing runs compared, scripts/calrepeat.py)

Owner 2026-12-18: repeat the measurements, to see whether the calibration is real or an artefact of time or noise
(passing cars). Three pairs of runs at the same pitch already existed, hours apart:

- Per pair, the median call level: 3000 Hz 18:00 vs 21:00, 91 % of 90 pairs within 1 dB, 99 % within 2 dB; 3500 Hz
  13:30 vs 16:30, 100 % within 1 dB; 3500 Hz 16:30 vs 21:20, 80 % within 1 dB, 94 % within 2 dB (largest +3.2 dB,
  R3 -> R12, not a neighbour pair). Neighbour pairs: 92-100 % within 1 dB, all within 2 dB. The levels repeat.
- The thresholds jumped twice (R9 at 3000 Hz 2091 vs 3244, R2 at 3500 Hz 2520 vs 5581): both times one pair had a
  few weak calls in one run (cal3: R12 -> R9 only 15 calls, three at 2951 / 2324 / 501 among 5100s). calthr.py takes
  the 2nd quietest call of the quietest neighbour pair (p10 of 16), so one disturbed call sets the threshold. Calls of
  one pair are otherwise within about 1 % of each other.
- With the pair median instead of p10 (same rule otherwise) the thresholds of the five runs agree within -7..+13 %
  (R3 at 3500 Hz the widest), R9 3312 / 3256, R2 5748 / 5733 / 5933.
- Next: calthr with the median and a flag for a pair with under 16 calls or a spread over 2 dB; the three new points
  (2250 / 2750 / 3250) measured a second time after the seven-point test.

### Seven points, a calibration per 250 Hz bin (2026-12-18 23:36 - 2026-12-19 01:09, pcal_/ptest7_*)

Firmware 8cba7e7a on R2-R12 (onset per pitch at 2000, 2250 ... 3500). 2250 / 2750 / 3250 calibrated (B, 2 passes,
calthr with the pair median); with the evening's four points (redone with the median) into pitchcal7_thr.json.
calthr flagged R8 -> R4 at one pitch (9 calls, one at 799). Tests, B, one pass, heard at 1 / 2 / 3+ steps:

| pitch | four points (ptest_) | seven points (ptest7_) |
|---|---|---|
| 2250 | 90 / 61 / 21 | 90 / 56 / 11 |
| 2750 | 85 / 55 / 7 | 88 / 33 / 9 |
| 2625 (between bins) | - | 96 / 53 / 6 |

- Far hearings fall (2250: 21 -> 11 %), neighbours barely rise: the lost neighbours are mostly not a threshold
  between points. R9 -> R11 is lost at calibrated pitches and was never detected in the calibration either (shared
  onset 2000): at R11 the call stays over release for 65 ms of ~375 (duration_too_short).
- Most other lost neighbours pass onset (level / onset 1.12-1.16: R8 -> R6, R11 -> R10, R9 -> R10) and are rejected
  as too short (36-66 ms) or coverage too low: the stored call swells, the onset sits at 0.9 of the pair's peak, so it
  is crossed only near the call's end. A swelling call and a threshold near its peak cut each other; the short-call
  check's S4flat (no swell) bears on it.
- Short-call part 1 runs with pitchcal7_thr.json (short_thr.txt).

### Repeat of the three new points (2026-12-19 01:09-02:13, pcalR_2026-12-19-*)

Same as pcal_ (B, 2 passes), about an hour later. Per pair median level, first run against the repeat (calrepeat.py):
2250 and 2750 Hz 100 % of 90 pairs within 1 dB, 3250 Hz 96 % within 1 dB, all within 2 dB; neighbour pairs all within
1 dB. Thresholds (calthr, median) per node within -5..+8 % (R6 at 3250 +8 %, R3 at 2750 +6 %); no pair flagged. The
calibration repeats: the levels are the room and the nodes, not noise or the hour.

## R7 against R6 by ear (2026-12-19, evening)

Owner in the room, R6 and R7 alternating by radio (each unmuted only for its call): the stored short call every 2 s,
then the long call (hop_trill_pulses 10, swell 3) on one pitch, 2750 Hz, every 1.5 s. Owner: "No real difference."
R7's speaker, noted as weak earlier, sounds like R6's now. R7 stayed on 161f15e7 after the OTA with no restart since (the uptimes rose by the same 509 s on every node between
two pings; an earlier reading of a power cycle was wrong). Restored with PARAM LOAD and mute.

## R1 and R7 calibrated as listeners (2026-12-19 17:39-19:00)

`scripts/r1r7cal_2026-12-19.sh`, log `r1r7cal_2026-12-19.log`: all twelve calling, 4 calls per caller, one pass per
pitch, the long call, the stored detection (B, minimums 30/30, the onset table) underneath. 11 min per pitch (the
radio reads, not the calls, set the time). R1 and R7 tables: `r1r7cal_thr.json`; every listener recalculated from
the same run: `r17cal_all_thr.json` (not stored, for comparison).

- R1: 3647 / 5211 / 4024 / 4426 / 2597 / 4652 / 5229 (2000..3500 by 250); R7: 3815 / 5079 / 4365 / 5052 / 3032 /
  2942 / 3369. Same range as the others.
- Far calls over threshold: at several pitches a node 3+ steps away is as loud at R1 or R7 as its quietest
  neighbour, so the rule's threshold (0.9 of that neighbour) lets them through: R1 47 % at 2000, 30 % at 2500, 19 %
  at 3000; R7 61 % at 2000, 38 % at 3250, 44 % at 3500. R1 and R8 hear each other at every pitch (3 steps).
- The others' saved table against this run's recalculation: median -2 %, 52 of 70 values within 10 %; outliers R8
  2750 +47 %, R3 2000 -29 %, R8 2000 +22 % (4 calls per pair, so noisier than the saved 8-16).
- Neighbours hearing R1 and R7 with their saved thresholds: R7 heard by every neighbour at every pitch, by no node
  3+ away. R1: R2 misses it at 2750 and 3500 (0/4); R8 hears it at every pitch, R6 and R12 at 2000.
