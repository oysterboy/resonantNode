# Radio, firmware updates, power and failures in the tryout room, 2026-12-07 .. 12-21

Date: 2026-12-07 .. 2026-12-21 (written 2026-12-20). Sources: `bench` sessions `2026-12-08-nodecheck-one-r2` .. `-r7`,
`2026-12-11-room-reach` (notes.md, the room's running log), `2026-12-18-short-call`, `2026-12-19-cr-new-detection`,
`2026-12-19-as-left` (bench commits up to `528d5a7`), `2026-12-20-as-left` (added 2026-12-26); on `main`: steps 30.1 and 31 in
`docs/roadmaps/roadmap archive/roadmap-0-steps-2.md`, `docs/lab/2026-12-07-rc2-batch-boards.md`,
`docs/lab/2026-12-10-second-batch-r8-r12.md`, `docs/decisions/2026-12-08-nodes-on-12-v.md`, the commits named below.
Status: accepted by the owner 2026-12-26, the points under "Open" stay open (written by Claude from the sources above; readings marked "suspected" or
"Claude's reading" are not the owner's).

What ran in the room, the presets and the field results are in the separate note `docs/lab/2026-12-21-tryout.md`. This
one is the plumbing: what broke, why, what fixed it, what stays open. The current state of each fault is kept in
docs/roadmaps/known-problems.md.

## In short

- **OTA works one node at a time, not all at once.** `NET * OTA` at the room's router updated 1 of 12; `otaeach.py`
  updates all twelve in 33-43 s each. One node, R7, failed most rounds from 2026-12-15 to 12-19: its WiFi at the
  room spot was at the edge (rssi -76/-77), and it was flashed by USB twice.
- **R1's flash (Puya) drops the firmware's writes in QIO mode.** Its saved params did not stick and its OTA updates
  rolled back for four days; a DIO image fixed saving, and R1 takes OTA again on DIO. R1 must only get DIO images.
- **The gateway's radio hung once** (2026-12-17 23:12-23:27) with sane counters; only a reset freed it. Since
  2026-12-18 (`6f4775c`) the radio state comes from code, NET STATUS shows channel and heap, and the gateway
  restarts itself on a stall.
- **Power:** the nodes run on 12 V (decision 2026-12-08); the room's supply is 12 V / 6 A. One overload is on record
  (every node's light and amp at once in the jingle drum solo, R8 stopped answering); the peak was estimated, not
  measured.
- **Parts:** one dead mic (2026-12-07), one faulty amp (R11, 2026-12-10), wiring and solder faults on R8, R9, R12. No
  source found for a dead buck converter (see Open).
- **As left 2026-12-19 23:22:** all twelve on `f62a763b`, board, mic and amp PASS on all, every node answers by radio.

## Failures

| Failure | When | Symptom | Cause (known / suspected) | Fix | Open? |
|---|---|---|---|---|---|
| USB images without OTA credentials | 2026-12-07 / 12-08 | R2 answered OTA with `no_credentials` | known: built without `include/wifi_secrets.h` | R3-R7 USB-flashed again 2026-12-08 | no |
| Param registry full | 2026-12-07 | R2 booted with `PARAM ERR refused_add ... light.sat_pct` | known: limit 80 | limit 96 (`d8a1e3e`), later 112 (step 31.1) | no |
| Brown-out stall on USB power | 2026-12-08, R6 | light stopped after LIGHT alt, idle sound stuck as an endless tone, no reset | known: light and amp on USB alone | 12 V for every check (`b756f75`); loop watchdog 15 s (`4adbcf1`) | no |
| Amp check fails on USB alone | 2026-12-08 R7, 2026-12-10 R8 | R7 `amp unstable`; R8 5.6 dB, 32.6 dB with 12 V | known: no 12 V | check with the 12 V on | no |
| Dead mic | 2026-12-07, R4 (and R5?) | mic `all_zero` | the part | mic swapped | see Open (one or two) |
| Faulty amp | 2026-12-10, R11 | noise, then a garbled tone | the part (MAX98357A) | new amp | no |
| Board faults R8-R12 | 2026-12-10 | R8 3V3 shorted to GND; R12 bad joint, mic in the wrong slot; R9 mic `all_zero` with two mics | solder and wiring | gone over by the owner | R9: which joint not recorded |
| `NET * OTA` at the room router | 2026-12-12 | 11 of 12 `OTA wifi not_joined`, `result=wifi_timeout` | known: twelve joins at once on the router | `otaeach.py`, one node at a time (`96c5783`) | no |
| Single nodes not fetching | 12-12 R5, R8; 12-15 R11; 12-17 R12 | no fetch in 200 s; R12 unreachable ~6 min | unknown (R5: command likely lost) | retried alone | no pattern found |
| R7 OTA failures | 12-15, 12-19 (01d3e3f0, f62a763b x3) | `wifi not_joined`, `Verify Bin Header Failed`, `download_failed` | known: rssi -76/-77 at its spot (12 dB below R6) | USB flash 2026-12-19; after the owner's change at its spot rssi -65 | what changed at the spot |
| R1 OTA rollbacks | 2026-12-15 (3x), 12-18 (2x) | downloads whole, reboots ~25 s in, back on jingle | suspected first power, then the Puya flash in QIO | DIO image by USB 2026-12-19 | the crash was never read |
| R1 params not kept | 2026-12-15, 12-19 | saves `status=ok` but values not loaded; stored count fell 21 -> 15 | known: Puya flash drops the firmware's writes in QIO | DIO image (`board_build.flash_mode = dio`) | decided 2026-12-24: one DIO build for every node, its desk check pending |
| Gateway OTA | 2026-12-15 | `OTA result=wifi_timeout`, no reboot | unknown | USB flash on COM14 | no (its own OTA worked 12-18) |
| Overload on the strand | 2026-12-15, jingle drum solo | R8 stopped answering; R7 R8 R9 reported playing past the end | suspected: every light and amp at once, 7-8 A estimated on a 6 A supply | reboot; unison hits staggered, melody at VOL 70 | flash cap while playing; no measurement |
| Radio dropouts, evening | 2026-12-15 19:42-21:30, 23:58 | dropouts, no node rebooted | suspected: outside traffic | none | yes |
| Far nodes lose broadcasts | 2026-12-17 08:56-16:10 | R12, R11, then five nodes stop answering, come back by themselves | broadcasts (3 repeats, no MAC retry) did not reach them; gateway at R1, 5-7 m away | gateway moved near R8, later the room centre | one confirming run only |
| Gateway radio hang | 2026-12-17 23:12-23:27 | R11, then nearly every node silent; gateway counters sane | suspected: the gateway's radio state (channel or WiFi driver) | reset (RTS); `6f4775c`: radio state from code, self-restart on a stall | has the self-restart fired? |
| Static DRAM overflow | 2026-12-19 | lr2 image overflowed dram0 by 544 B | known: firefly params, registry 112 entries | profile-switch values on the heap (`161f15e`) | no |
| R2 drops PARAM SET bursts | 2026-12-19 21:41 | setup failed twice and alone; R2 played its stored state ~10 min | unknown; one per second worked | values set by hand | yes |
| SELFTEST after the OTA boots | 2026-12-19 as-left | quiet_boot FAIL on 9 of 12 | known: the check reports the last boot, an OTA round with the room playing | none needed | no |
| Own call heard | 2026-12-19 as-left | own_chirp_suppressed FAIL on R1, R4, R9 | suspected: room echo at the lower thresholds | none | yes (tuning) |

## Firmware updates (OTA)

The rounds, all from `bench sessions/2026-12-11-room-reach/notes.md` unless named:

- 2026-12-08, seven nodes on one 12 V string in the lab layout: `NET * OTA` to `4adbcf13`, all seven confirmed (step
  30.1). The same broadcast in the room on 2026-12-12 failed on 11 of 12 at the travelling router (RUT955, channel 6;
  `ota_2612.log`); one at a time all twelve fetched, about 38 s each (`ota_each.log`). The room's reading: twelve joins
  at the same moment on the router, not range or channel. From then on every room round used `tools/bench/otaeach.py`.
- 2026-12-12 .. 12-15: echo image, rc3, jingle (three images), back to the Node, 30-72 s per node. Single misses:
  R5 (likely the command lost, 35 s alone), R8 (44 s alone), R11 never fetched the jingle image, R12 needed three tries
  back to jingle. Loads by radio lost parts while nodes were busy; the room paced them 1.0-1.5 s apart.
- 2026-12-10 `eafaf7d`: several known WiFi networks tried in order; 2026-12-17 `3cbcfe8` (owner-approved 2026-12-15):
  the last network that worked first (network 1 is not in the room and cost its 20 s timeout per board), up to three
  download retries on the node, overlapped `otaeach` rounds (the next node starts once otaserve has sent the image).
- 2026-12-17/18: `7fb8bb77` on R2-R11 (R12 never fetched, ~6 min unreachable, no reboot); `5ec485b4` R2-R11 in 4.5 min;
  `14a4c3d4`, `8cba7e7a`; `6f4775c7` on the gateway by its own OTA (22:12) and R2-R12 by otaeach (22:14-22:19,
  `ota_6f4775c7.log`). R7 rebooted once more about a minute after that update, on the new build; why is not recorded.
- 2026-12-19 (`bench sessions/2026-12-18-short-call/ota_*.log`): `cea7dd63` all eleven (R7 after 81 s); `01d3e3f0` R7
  not updated; `161f15e7` all eleven including R7 (35 s each). `f62a763b` (`bench sessions/2026-12-19-cr-new-detection/
  ota_f62a763b.log`): R7 not updated (`Verify Bin Header Failed`, `wifi not_joined`, `download_failed`), R1 skipped
  (QIO), then R1 by its own DIO image in 40 s.

**R7.** WiFi probe 2026-12-19 (`rssi_probe.log`, an OTA command to a port with no server): R6 -64, R7 -76 on network 2;
network 1 out of range for both, so its `not_joined` is normal. R7 had -77 on 2026-12-15. Its failed rounds are the
12 dB weaker link (session reading). R7 flashed by USB (COM3) the same evening, hash verified, booted with its 33
stored params. At 21:35, after the owner changed something at its spot, R7 read -65. R7's speaker, -4..-8 dB below the
others on 2026-12-15/16 and suspected of wire or supply, sounded like R6's by ear on 2026-12-19 ("No real difference");
whether the same change explains both is not recorded.

**Rollbacks.** The bootloader rollback (`src/app/FirmwareOta.h`: confirm at 20 s of uptime, reboot deadline 60 s, a
crash before the confirm rolls back) did its job every time: no node was left without a working image. Checked on
purpose on R7 2026-12-08 with the OTA_TEST_HANG image: back on the previous image 17 s into a boot (the loop
watchdog, `src/app/LoopWatchdog.h`, 15 s). The unplanned ones were all R1 (below).

**The fallback path.** The guide's way back to `fallback-tryout` used `otaserve --dir` plus `NET * OTA`: any image in
the folder, to every node at once. Fixed in the docs on 2026-12-20 (`ca0081c`: through `otaeach.py`, lr2 image only);
the tool's own guard with `--dir` is open (`docs/research/drift-review-2026-12-20.md`, B2; owner: docs now, tool later).
On 2026-12-07 otaserve also stopped serving the D-AMP `esp32dev` image by default (step 30.1).

## R1: Puya flash, QIO and DIO

Timeline (room-reach notes, then `cr-new-detection/notes.md`, "R1's settings store" and "R1 fixed by USB"):

- 2026-12-11: new power cable, passes SELFTEST by radio (40.4 dB; `2026-12-10-second-batch-r8-r12.md`).
- 2026-12-15: R1 downloads the Node image, reboots and comes back on jingle "every time"; three rollbacks "even after
  a fresh power-up"; the session suspected R1's power. The same day R1 lost its jingle saves after the drum solo.
- 2026-12-18 14:15: fetched `5ec485b4` and `3cbcfe83` whole, rolled back ~25 s after the start ("the new image crashed
  at boot"). Needs USB to read the crash; never read.
- 2026-12-19 ~17:30: R1 flashed (bench `0f91f56`, subject only: how and with which image is not in the notes) and back
  on the Node image `ffea9baa`.
- 2026-12-19 evening: values saved over USB (`written=5, status=ok`) and by radio (`written=6, status=ok`) were not
  loaded; the stored count fell 21 -> 15; its onset table read 0 after a save. PARAM RESET: saved 32, loaded 0.
  `esptool erase_region 0x9000 0x5000` cleared the NVS, but after a save the whole partition read back 0xFF: the
  firmware's writes never reached the chip, esptool's did. Flash: Puya (manufacturer 0x85, device 0x2016, 4 MB),
  status register 0x0000 (no write protection).
- Fix ~20:00: the same firmware with `board_build.flash_mode = dio` (one-off env `r1dio` extending `esp32dev-lr2`,
  kept outside git in `resonantNode-releases/ffea9baa-r1-dio/`, the image holds the WiFi password) saves and keeps its
  values across a reset: 32 stored, all loaded. R1 then took `f62a763b` by radio as a DIO image in 40 s.

Why QIO fails on this chip is not known; the observation is only that DIO works and QIO drops writes. The session
reads the rollbacks since 2026-12-15 as probably the same cause ("probably explains"); that is a guess, since the
crash was never read. The other eleven stay on QIO 80 (`docs/decisions/2026-10-09-flash-qio80-and-i2s-sample-clock.md`),
whose measurements put DIO 80 MHz at 3-4 % dropped audio in the Analyzer's per-sample path (2026-10); R1's DIO image
was not checked for dropped audio. R7's flash reads 0x68/0x4016, not Puya; the other boards' flash IDs are not recorded.

## The radio

- 2026-12-11: every node answered NET PING at the first try; no reply line lost all session.
- 2026-12-15 19:42-21:30 and 23:58: dropouts in the night test, no node rebooted; outside traffic suspected.
- 2026-12-17 morning: dropouts grew through the run (R12 from 08:56, R11 from 09:58, five nodes by 11:12), pings at
  11:25 all answered, uptime ~40 h: no reboots, not power. Quiet pings 180/180. Node counters: `queue_full` 0,
  `outbox_full` 0, `tx_failed` 4-39 on 28-58 k frames; log frames about half of every node's sends.
- 2026-12-17 afternoon diagnosis (`day_2026-12-17-radiodiag-A`): gateway counters clean; absent nodes kept receiving
  frames but ran fewer commands: the gateway's command broadcasts (three repeats a few ms apart, no MAC retry) missed
  them, the unicast replies with retries got through. Gateway moved from R1 (5-7 m to R10-R12) to beside R8: the
  same stretch with 0 failures (one run). Unexplained: R8 sent ~15 k log frames 11:35-15:45 while idle, `radio_log` 0
  when asked.
- 2026-12-17 23:12-23:27 gateway hang (`room_2026-12-17b`): R11 first, then nearly every node stopped answering;
  rebooting R11 and moving the gateway did not help, an RTS reset of the gateway brought all twelve back. Code read
  2026-12-18: rx counted when poll() takes a frame, `queue_full` 0, so the frames never reached the receive callback;
  best fit the gateway's radio state degraded. The afternoon's "far nodes lose broadcasts" may be an early stage.
- Fix `6f4775c` (2026-12-18): `WiFi.persistent(false)`, no auto-reconnect, modem sleep off (also after an OTA join),
  channel and heap in NET STATUS, the gateway restarts itself after `kStallCommands` commands with no frame heard for
  `kStallMs` (`src/modes/gateway/GatewayApp.cpp`). Deployed 22:12-22:19 that night. No hang like 12-17 is recorded
  after it; the as-left check found every node answering. (The "0 radio failures" of 2026-12-18 11:20 came before the
  fix, with a manual gateway reset first.)
- 2026-12-19: R2 lost part of a PARAM SET burst three times (`setup_two_2026-12-19-2140.log`); one per second it took
  each value. The gateway's USB dropped once (`two_switch_rule_b`, 20 min in). `roomsetup.py`'s whole-node dumps over
  the radio: 25 dumps, 1 incomplete and read again (issue #104, 2026-12-19 23:16).
- As left (`2026-12-19-as-left/asleft.md`): rx 81-150 k per node, `tx_failed` 0 on eleven, 3 on R12 (the session's
  reading says "no tx_failed": the table disagrees); heap ~96 KB on every node; gateway E0 on `6f4775c7`, channel 1,
  `queue_full` 0, `tx_failed` 0, uptime 2164 s, `reset=sw`.

Claude's reading, not in the sources: an uptime of 2164 s at 23:22 puts the gateway's last start at about 22:46 on
2026-12-19, and `reset=sw` is what the stall restart prints (`GatewayApp.cpp`, "a radio-stall restart reads sw"). The
session notes record no restart then. It may have been the self-restart's first firing in the room, or another
software restart; the gateway's serial log of that hour would tell. The check of 2026-12-20 11:58 read 47,520 s and
`reset=sw`: the same start, so the gateway ran through the night's logging without another restart (added 2026-12-26).

## Power

- The decision (`docs/decisions/2026-12-08-nodes-on-12-v.md`): 12 V into every node's MP1584 buck, not 24 V (the owner
  did not trust the buck at 24 V in). R2 on the lab supply: 68 mA dark, 156 mA LIGHT alt, 256 mA full white at 12 V
  (buck about 87 %). Twelve at full white about 3.1 A, the every-channel worst case about 4.2 A.
- 2026-12-08, seven nodes on one 12 V string, supply limit 3 A (step 30.1): no fault recorded.
- The room: main supply 12 V, 6 A (room-reach, 2026-12-15). In the jingle hip-hop solo (every node hitting at once,
  the crash a long full-white flash) R8 stopped answering and R7, R8, R9 still reported playing past the end; all
  rebooted by the owner, R8 after its own reboot (`alive_check.log`, `alive_r8.log`). Estimated peak with every light
  and amp together 7-8 A, over the supply: an estimate, the current was not measured. Since then unison hits are
  staggered and the melody nodes play at JINGLE VOL 70. R1 lost its jingle saves the same day (power or its flash;
  see above).
- The Node image's own field (light cap `light.max_ma` 550 mA per node, on the 5 V side) never showed a power fault in
  the sources; on 2026-12-17 11:25 all twelve answered with ~40 h of uptime (no reboots).
- Not measured: the strand's current in the room, the voltage at the farthest node at full white (the decision's
  "revisit when": the buck needs about 7 V in).

## Parts and board faults

- 2026-12-07, R2-R7 (`2026-12-07-rc2-batch-boards.md`): none met the SNR target (30 dB), all accepted by the owner.
  R4 read `all_zero`, passed with another mic; "the removed mic on R5 read `all_zero` too", R5 passed with another.
  Step 30.1 counts "one dead mic". R3's high floor (~22k against 2-4.5k) was put down to room noise, not ruled out
  as mic or wiring.
- 2026-12-10, R8-R12 (`2026-12-10-second-batch-r8-r12.md`, causes the owner's): one shared amp on the bench hid R11's
  faulty amp (noise, then garbled tone), replaced; R8 3V3 shorted to ground (ESP32 survived); R12 a bad joint at the
  terminal and its mic in the wrong slot (it still PASSed with `nonzero_pct` 58, `bit8_pct` 29); R9's mic `all_zero`
  with two mics, fixed when the board was gone over. Cables come loose, mostly at the mic.
- 2026-12-11 in the room: all twelve PASS 5/0/1, `nonzero_pct` 100, `bit8_pct` 48.8-50.6, SNR 40.4-51.9 dB (R10
  passed; in its case or not is not recorded).
- 2026-12-19 as left: board, mic, amp PASS on all twelve, amp SNR 41.0-50.3 dB.
- 2026-12-20 midday: the same but R3's amp, FAIL at 29.8 dB on a floor about six times the night's; its tone was
  unchanged, so the room and not the part (`2026-12-20-as-left/asleft.md`, added 2026-12-26).

## Open

1. **The dead buck** (the owner does not remember, 2026-12-20). No source in the period names one (searched the bench sessions, the lab notes and step 30).
   Which board, when, and what replaced it, for the owner to add. (R11's amp is the one dead power-side part on
   record; if that is what was meant, say so.) Added 2026-12-26: issue #102's update of 2026-12-07 evening does name
   one, "one dead mic and one dead buck replaced" on batch 1 (R2-R7) that day; which board is still not recorded.
2. **One dead mic or two** on 2026-12-07 (R4's, and R5's removed one); the owner does not know (2026-12-20).
3. **R1:** the crash behind the rollbacks was never read. Since 2026-12-24 the Node's image is DIO for every node
   (decisions/2026-12-24-one-dio-build-for-every-node.md), its desk check pending. Do the other boards carry Puya flash?
4. **R7:** answered (owner 2026-12-20): moved or turned when it went back after the USB flash; placement, not a part.
5. **The gateway's self-restart:** has it fired? (The as-left `reset=sw` at ~22:46, above.) A stall with only absent
   nodes does not trip it by design.
6. **Broadcast losses at range** (command broadcasts without MAC retry) and the R2 burst losses: not fixed in
   firmware; the tools pace and read back.
7. **Power:** no current measurement of the strand in the room; flash brightness not capped while playing.
8. **Side-branch firmware:** the jingle images (`859a3a06`, gateway `a7a18e54`) came from
   `claude/vigilant-thompson-er71qo` and do not resolve on `main` (drift review O7).
9. **otaserve `--dir`** serves any image unchecked; docs fixed, tool open.
10. own_chirp_suppressed on R1, R4, R9 and the unexplained R8 log stream (2026-12-17): for the next tuning pass.
