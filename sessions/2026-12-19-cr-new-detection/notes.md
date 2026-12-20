# Call and response on the new detection, toward tryout-b-rc5 (2026-12-19 evening)

Owner in the room. All twelve on 161f15e7 (R1 ffea9baa, same code), stored: tryout-0-rc1 + the short call S4flat,
minimums 30/30, B (550 / 1200), each node's onset table (R1 and R7 from 2026-12-19, room-reach notes), firefly off.
Setups by `scripts/crsetup.py` (stored params, then the setup's behavior values, live); logs by
`tools/bench/fieldtimeline.py record` per round.

The preset being worked toward: tryout-b-rc5 (one pitch, B's lineage). Running list of changes against the stored
state, all live:

1. One pitch: tryout-b-rc4's behavior values (3000 Hz, chain 30, spread 500, start 25, plateau 15, reach 125,
   blocked after heard 20 s, hold-off 0). Log `one_short/` (a few minutes, the short call).
2. The long call for call and response (owner: "why not the longer call?"): output.hop_trill_pulses 10,
   output.trill_swell_pulses 3. Log `one_long/`.
3. Answers later (owner: "reaction a bit too quick for call & response"): behavior.wait_after_heard_ms 0 -> 500.
   Log `one_long_wait500/`.
4. Slower at first, quicker as the chain builds (owner: "we don't have a setting for quicker responses during the
   chain?"): the delay moved into the part that shrinks with the level: behavior.wait_after_heard_ms 500 -> 150,
   behavior.answer_spread_ms 500 -> 1200 (spread_shrinks 1 on every node). Log `one_long_w150_s1200/`.
5. The field never fell quiet (owner: "chain length too long and wait after chain too short, they don't go quiet at
   all"): behavior.chain_length 30 -> 15, behavior.rest_ms 8000 -> 16000. Log `one_long_c15_r16/`.

**tryout-b-rc5 captured 2026-12-19 19:32 from R6** (`tools/bench/presets/tryout-b-rc5.preset`, 94 params, without
rotation, silent, the onset table, max_ma): items 1-5 above on the stored base. Read back from all twelve, 17 key
values each (call, minimums, B, wait, spread, shrink, chain, rest, range, start, plateau, firefly): all equal to the
preset except R1.

**R1's settings store does not keep new values.** R1 held min 70 / coverage 60 / max 450 / amp_medium 1500: the
values saved over USB in the afternoon (SAVE written=5, status=ok) were not there. Saving them again by radio
(written=6, status=ok) took its stored count from 21 to 15 and they still did not load; its onset table (saved
written=7 at 19:05) read 0 afterwards. Suspect: R1's NVS, full or damaged; the jingle image stored its piece there
on 2026-12-15 (not checked). R1 runs rc5 and its onset table live tonight; a reboot puts it back on whatever the
store still holds. Fix by USB: PARAM RESET, then the base and the table again; if that fails too, erase the NVS
partition.

**R1 fixed by USB (2026-12-19 ~20:00): its flash drops writes in QIO mode.** PARAM RESET did not help (saved 32,
loaded 0). esptool `erase_region 0x9000 0x5000` cleared the NVS, but a save still left the whole NVS partition at 0xFF
(read back with `read_flash`): the firmware's writes never reached the chip, while esptool's did. Flash: Puya
(manufacturer 0x85, device 0x2016, 4 MB), status register 0x0000 (no write protection). The same firmware built with
`board_build.flash_mode = dio` (one-off env `r1dio` extending esp32dev-lr2, config kept with the image in
`resonantNode-releases/ffea9baa-r1-dio/`, outside git: the image holds the WiFi password) saves and keeps its values
across a reset. Then PARAM RESET, tryout-0-rc1, the new detection values, the short call, firefly 0, R1's onset table
(r1r7cal_thr.json), saved: 32 stored, all loaded after a reset. R1 is on rc5 live, muted until the gateway is back.

Consequence: R1 must only get DIO images (a QIO image by OTA brings the dropped writes back, and probably explains its
OTA rollbacks since 2026-12-15). The other boards stay on QIO 80 (decisions/2026-10-09-flash-qio80-and-i2s-sample-clock.md)
unless they show the same.

## Two groups (2026-12-19 evening)

tryout-g-rc3's pitch values (2500 / 2750 Hz, base step 250, widen 3, idle after 20 s +- 5) on rc5's timing (long
call, wait 150, spread 1200, chain 15, rest 16 s, plateau 15); G's chain 50 not taken. Then start_chance_pct 25 ->
100 (owner). All twelve set and unmuted one by one. Log `two_s100/`. Then G's light (owner: "blue and red look better"; crsetup sends no light.*): hue_low 20 -> 0, hue_high 200 -> 180, sat_pct 80 -> 100, floor_pct 15 -> 30, idle_top_pct 25 -> 33. Log `two_s100_light/`.

**tryout-g-rc5 captured 2026-12-19 from R6** (owner: "name it g rc5"; there is no g-rc4), read back from all twelve,
19 key values each: 228 checked, 0 mismatches (R1 included, on its DIO image).

Then, toward a switch that reads as "exhausted, now I switch" (owner's observation: the pitch changes land "in the
middle of mayhem"). In this setup a node keeps its pitch through a chain (reach 125: it answers only its own pitch, so
the glide toward the heard base never moves it); the only change is the jump at its rest, which starts at its own
chain's peak while the others are still going, and with base_scatter_bins 0 lands on the same pitch half the time.
Live on all twelve: behavior.base_scatter_bins 0 -> 1 (with two pitches the jump folds at the edge, so it always lands
on the other pitch; ResonantBehavior::enterRest), behavior.rest_ms 16000 -> 25000 (back on the new pitch once the
field has calmed). Log `two_switch/`.
After a rest the switch was heard only when the node answered its new group or made its next idle call (20 s +- 5 of
silence, none within 20 s of any train heard): up to ~50 s after the burst in a calm field. Live on all twelve:
behavior.call_after_silence_ms 20000 -> 8000, behavior.call_blocked_after_heard_ms 20000 -> 8000 (spread stays 5000).
Log `two_switch_idle8/`.
Reseed and muted start (owner): all muted, band_range_high_hz 3000 then 2750 on each node (the base count changes, so
the Node re-seeds each node's base from its rotation: the starting split by roster again), 8 s, then unmuted one per
second. Log `two_switch_idle8_b/`.
Owner: "switch only after a long silence; after a chain, switch with low probability and only on the next idle call": needs firmware (switch_chance_pct, switch_on_idle, switch_after_quiet_ms, being built). Meanwhile behavior.base_scatter_bins 1 -> 0 (the coin toss at the rest). Log `two_cointoss/`.

**The switch rule built (main f62a763b) and live (2026-12-19 ~21:00).** behavior.switch_chance_pct,
behavior.switch_on_idle, behavior.switch_after_quiet_ms. OTA to R2-R12 (`ota_f62a763b.log`): R2-R6, R8-R12 updated;
R7 not (two retries: "OTA wifi not_joined"), stays on 161f15e7. R1 not sent (owner: "skip dio"; a QIO image would
break its saving), stays on its DIO ffea9baa. Then all twelve: G's pitches, rc5's timing, start 100, G's light, the
coin toss, rest 25 s, idle 8 s / 8 s, and switch_chance_pct 20, switch_on_idle 1, switch_after_quiet_ms 30000 (R1
and R7 refuse the three, unknown on their firmware, and keep the old switching). Log `two_switch_rule/`.
Retry (owner): R1 by radio with its own DIO image of f62a763b (`resonantNode-releases/f62a763b-switch/r1.bin`):
updated 2b1982d7 -> f62a763b in 40 s, so R1 takes OTA again on DIO. R7 failed a third time (no WiFi join): by USB
later. Both back on the setup and unmuted; R1 now takes the switch rule, R7 still refuses it.
R7 by USB (COM3, MAC 24:dc:c3:4b:7d:74, flash 0x68/0x4016, so not R1): normal lr2 image of f62a763b written at
0x10000, hash verified; boots with its 33 stored params and knows `behavior.switch_chance_pct`. R7's WiFi at the
room spot: rssi -76 today, -77 on 2026-12-15, the edge for a download.
WiFi probe (`rssi_probe.log`, an OTA command to a port with no server): R6 rssi -64, R7 -76 on the network the PC
is on (network 2, 192.168.1.x). Network 1 is not in range for either, so its `not_joined` is normal; R7's failed
updates are its 12 dB weaker link on network 2. Both kept their firmware and kept playing.
R7 back on the two-group switch-rule setup live after its USB flash; log restarted as `two_switch_rule_c`
(`two_switch_rule_b` ran 20 min until the gateway's USB dropped).
R7 probed again at 21:35 (after the owner's change at its spot): rssi -65, as good as R6's -64. Log restarted as
`two_switch_rule_d` (`_c` ran about 10 min).
Two groups from mute, all 12 (21:41-21:47, `setup_two_2026-12-19-2140.log`): crsetup reported R2 failed in both
passes and again alone. R2 lost some of the burst of PARAM SETs over the radio; sent one per second it took each
value. It played its stored state (short call, 1850-3150) for about 10 min after the unmute, until the pitch range,
the long call and the idle scatter were set by hand; then all 27 setup values read back right. Log of the clean
run: `two_switch_rule_e` (from about 21:58).
Neighbours not hearing each other (owner, 22:05): the split was 8 on 2500 against 3-4 on 2750 (R7, R9, R10, R12,
the back half). The 2750 nodes heard the busy 2500 group, so the 8 s block after hearing kept them from calling
(6-20 calls in 6 min against ~70); same-pitch neighbours heard each other 75-80 % as all evening, the stranded ones
5-57 %. Mixed 6/6 split set live by output.hop_rotation (`mixed_split_2026-12-19.log`, 22:10): 2500 R1 R2 R3 R6 R9
R11, 2750 R4 R5 R7 R8 R10 R12, every node with a same-pitch neighbour. Logs `two_mixed`, `two_mixed_b`. Captured
from R6 as preset tryout-g-rc6 (main).
Three groups from tryout-g-rc6 (owner, 22:14, `three_split_2026-12-19.log`): band_range_high_hz 3000, split 4/4/4 by
output.hop_rotation (2500 R2 R3 R6 R10, 2750 R5 R8 R9 R12, 3000 R1 R4 R7 R11). Red-green-blue is not possible live:
the hue blends the short way round, so 0 -> 240 passes magenta. Owner looked at b (240 -> 120) and c (0 -> 120) and
chose a, red / magenta / blue. Captured from R6 as tryout-f-rc6 (main). Logs `three_mixed`, `three_mixed_b`.
Onset tables read back live from all 12 (22:25, `onset_readback_2026-12-19.log`): every value matches pitchcal7_thr.json
(R2-R12) and r1r7cal_thr.json (R1, R7). One file with all twelve on main: tools/bench/presets/onset-tables-2026-12-19.json.
Log restarted as `three_mixed_c`.
Three groups, wrap-up (22:14-22:33; logs `three_mixed` _b _c, short because of pauses for capture and read-back):
the 3000 group (R1 R4 R7 R11) hardly called (8-9 calls against 172 on 2500 in `_c`), and at the end of `_c` 7 of the
11 calling nodes were on 2500. Same pattern as the lopsided two groups: an idle call is blocked 8 s after hearing a
call of any pitch (call_blocked_after_heard_ms), so a busy group keeps the others quiet; same-pitch neighbours heard
each other 83 % in `_c` where both called. In the mixed two-group run (`two_mixed_b`) the split held 6/6 but 2500 made
87 calls against 47. Open question for tuning: block the idle call only after hearing the node's own pitch.
Fine shift (owner, 22:24): PARAM LOAD, the 24 values tonight's setups moved reset to the saved base (tryout-0-rc1 plus
today's stored values), carried from g-rc6: long call, wait 150, spread 1200, chain 15, plateau 15, start 100, rest 25 s,
idle call after 8 s; left out: switch rule, 8 s block after hearing (saved 1 s). Rotation back to the roster.
`shift_setup_2026-12-19.log`, log `shift`.
Fine shift saved as preset tryout-0-rc6 (owner: "fine, save that"; main 4ec53910), captured from R6 at 22:3x. Start
chance stays 100 with plateau 15: every node answers every call it hears until the top of its chain (15), and each
answer glides it toward the pitch heard. Log `shift` (22:27-22:3x), then `shift_b`.
Tonight's presets, all on firmware f62a763b, each node's onset table stored on the node (and in
tools/bench/presets/onset-tables-2026-12-19.json): one pitch tryout-b-rc5 (now with the switch rule's defaults),
two groups tryout-g-rc6 (split R1 R2 R3 R6 R9 R11 / R4 R5 R7 R8 R10 R12 by output.hop_rotation 0 / 1), three groups
tryout-f-rc6 (split R2 R3 R6 R10 / R5 R8 R9 R12 / R1 R4 R7 R11, rotation 0 / 1 / 2), fine shift tryout-0-rc6 (roster
rotation), firefly tryout-firefly-rc1 (prepared, not run). PARAM LOAD brings back only stored values: a live value
from the setup before stays unless the next preset sets it, so every preset is a full capture.
Firefly, first room run (22:34, `firefly_join`, `firefly_setup_2026-12-19.log`): tryout-firefly-rc1 on 2750 Hz, clock
at the firmware defaults (period 2 s +-2 %, coupling 15 %, awake 3 periods, dark 15 s, join wake), short call.
Owner: "goes to sync really fast, then loses sync and drifts. Doesn't go back to sync. Also doesn't stop." The log:
12 nodes within 256 ms 8 s after the first call, unison held to about 35 s (spread 75-320 ms), then the beats
scattered (spread 2-17 s) and the field never fell silent (longest silence 2.0 s in 3.4 min); a looser partial
resync at 170-200 s (5-9 nodes, 260-420 ms). Reading: the drift (+-2 %) parts the unison, and once apart the nodes
hear each other again, which keeps every clock awake, but 15 % coupling does not pull them back (the desk model's
threshold: +-2 % needs about 30 %). Owner's wish: build to sync, then stop, or drift and resync.
Owner 22:38: "coming back to sync now" (same run, nothing changed): the drift-and-resync cycle happens on its own
at 15 % coupling, slowly.
Firefly tweaks (owner, live): coupling 15 -> 30 % (22:39, log `firefly_join_c30`), awake 3 -> 2 periods (22:43,
`firefly_c30_a2`), owner: "3 beats better", back to 3 (log `firefly_c30_a3`); coupling stays 30.
Saved as preset tryout-firefly-rc2 (join wake, coupling 30, awake 3; owner: one of several firefly presets). Then the
random wake on all (22:48, firefly_wake 1), log `firefly_random_c30`.
Owner on the random wake (firefly-r-rc1): "syncs slower, no full unison, no ends. Still not bad." As the desk model
said for the wake: slower convergence; the ending is still missing with both wakes.
Firefly, one pitch again (22:58, owner: one more try for quicker / more frequent unison): firefly-rc2 with clock spread
1 % (log `firefly_join_s1`), then coupling 40 (23:01, `firefly_join_s1_c40`). Saved as tryout-firefly-rc3. Before that, two
pitches with the random wake (22:54, `firefly_two_random`, split as g-rc6, red / blue), no owner comment recorded.
Firefly fast clock (owner, for fun): period 800 ms (23:05, `firefly_fast800`), then 600 (23:06, `firefly_fast600`), saved as
tryout-firefly-fast-rc1.
Firefly figures from a kept script (2026-12-20, main `tools/bench/fireflysync.py`, output `fireflysync.txt` here;
the hand-read figures above stand as first reads). Unison = every awake node in one beat within 256 ms (a node beats
3 periods past the last train and goes dark, so the awake set moves); order r = 1 all at one instant. Clock alignment
of the timeline is a few tens of ms.

| Run | Setting | Min | Unison longest / total s | Unison beats % | Longest silence s |
|---|---|---|---|---|---|
| firefly_join | coupling 15 | 4.6 | 13.9 / 37.7 | 10 | 2.0 |
| firefly_join_c30 | coupling 30 | 3.4 | 17.9 / 55.5 | 25 | 2.0 |
| firefly_c30_a2 | awake 2 | 2.8 | 43.6 / 103.1 | 60 | 1.9 |
| firefly_c30_a3 | awake 3 | - | (events.csv empty) | - | - |
| firefly_random_c30 (+ _b) | random wake | 0.8 + 3.1 | 7.9 / 11.9; 7.9 / 41.7 | 18; 17 | 2.0; 1.9 |
| firefly_join_s1 | spread 1 % | 2.9 | 99.5 / 159.2 | 91 | 2.0 |
| firefly_join_s1_c40 (+ _b) | + coupling 40 | 1.4 + 1.7 | 55.7 / 75.6; 85.6 / 95.6 | 84; 92 | 1.9 |
| firefly_fast800 | period 800 | 1.1 | 19.9 / 30.3 | 70 | 26.0 |
| firefly_fast600 (+ _b) | period 600 | 0.8 + 0.5 | 16.7 / 16.7; 15.7 / 28.3 | 68; 84 | 21.2; 0.6 |
| firefly_two_random | two pitches, random | 1.4 | 2.0 / 4.0 (only the 2500 group called, 7 nodes) | 4 | 2.0 |

Readings (Claude's): coupling 15: r 0.96-0.98 to 30 s, 0.3 from 50 to 170 s, back to 0.9-0.97 at 190-250 s: the
owner's "coming back to sync" is in the data. The clock spread is the lever: 1 % holds unison in 84-92 % of beats
against 10-25 % at 2 %. Random wake stays near 17 %. Only the fast clocks fell silent (21-26 s): at 600-800 ms,
3 awake periods are short against the 15 s dark, so the chorus can run out; at 2 s it relays and never does.
