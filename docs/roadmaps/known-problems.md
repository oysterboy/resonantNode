# Known problems

Purpose: every fault and oddity of the nodes, the radio, the updates and the tools, in one list. What is open comes
first, what is fixed after it, so a symptom seen again can be looked up.
Last updated: 2026-12-26, from the tryout (2026-12-07 .. 12-21) and the code review of 2026-12-25.

How it is kept: one line per problem, here; the full story stays in the note it points at. A new problem is added when
it is seen, even without a cause. A fixed one moves to "Fixed" with its fix and date. The work itself is a step in
`roadmap-0-steps.md` or a roadmap item. Letters: W wireless (R is a node), U update, P params, N node hardware, D detection and
behavior, L light and power, T tools and lab PC. A number is never used again.

Sources, short: **radio note** = docs/lab/2026-12-21-radio-firmware-power.md, **tryout note** =
docs/lab/2026-12-21-tryout.md, **drift review** = docs/research/drift-review-2026-12-20.md.

## Open: seen on the boards

| No. | Problem | Seen | Cause | Until it is fixed | Where to |
|---|---|---|---|---|---|
| W1 | Far nodes miss commands sent to all (`NET *`) | 2026-12-17, R12, R11, then five nodes | broadcasts carry no radio retry; three repeats a few ms apart are lost together | gateway in the middle of the room; send to one node and read back. With an image from 2026-12-26 on: the repeats are 40 ms apart, and the gateway names who did not answer (`NET all ... missing=`), send again to those | whether fewer are missed: a room; the desk check first (step 33.2) |
| W2 | Radio dropouts, no node rebooted | 2026-12-15 19:42-21:30, 23:58 | unknown; outside traffic suspected | none | no step yet |
| W3 | The gateway's radio hung, nearly every node silent | 2026-12-17 23:12-23:27 | suspected: the radio's state | since 2026-12-18 it restarts itself; a restart at about 22:46 on 12-19 may have been that | watch; its serial log of that evening |
| W4 | R8 sent about 15,000 log frames while idle | 2026-12-17 11:35-15:45 | unknown; `node.radio_log` read 0 | none | watch |
| P1 | R2 loses values when many are set quickly by radio | 2026-12-19 21:41, three times | unknown | one value per second, read back | step 33 |
| U1 | A single node does not fetch an update | R5, R8 12-12; R11 12-15; R12 12-17; the gateway 12-15 | unknown, no pattern | try that node again alone; the gateway by USB | watch |
| U2 | R1 fell back to its old image, five times | 2026-12-15, 12-18 | probably its flash chip (P2); the crash was never read | the Node image is DIO now (P2) | read the crash by USB if it returns; since 2026-12-25 an image says `OTA confirm_failed` when its confirm did not reach the flash |
| U3 | R7 rebooted once more a minute after an update | 2026-12-18 | unknown | none | watch |
| P2 | R1's flash drops the firmware's writes in the normal (QIO) build; saves still say `ok` | 2026-12-15, 12-19 | not proven, below | the Node image is DIO for every node since 2026-12-24, not yet tried on the others; no QIO image of another mode on R1 | step 33, the desk check |
| N9 | The nodes' ESP32 boards carry different flash chips | 2026-12-19: R1 Puya (0x85 / 0x2016), R7 another maker (0x68 / 0x4016); the other ten never read | the twelve boards have five different address prefixes (`src/app/NodeRoster.h`), so probably came from several batches; R1 is the only one with its prefix, below | none | read the chip of every node, and of each new board before it is built in (step 39) |
| N1 | R3 hears a high noise floor (about 22,000, others 2,000-4,500) | 2026-12-07 | room noise suspected; mic or wiring not ruled out | none | a quiet retest on the desk |
| N2 | Cables come loose, mostly at the mic | 2026-12-10 | the plugs | check the mic cable first | step 39, the new boards |
| N3 | A mic can pass the check with half its data missing (R12, wrong slot) | 2026-12-10 | the check looks at PASS only | read `nonzero_pct` (100) and `bit8_pct` (about 50) as well | no step yet |
| D1 | R1, R4, R9 hear their own call, within 300 ms after it | 2026-12-19 | room echo suspected, at the lower thresholds | none | its own tuning pass. Matters for `behavior.call_again`: an own echo counts as the call passed on, so no repeat comes |
| L1 | R8 stopped answering, R7-R9 hung in the jingle's drum solo | 2026-12-15 | suspected: all lights and amps at once, 7-8 A estimated on a 6 A supply | stagger the hits, `JINGLE VOL 70` | measure the strand's current |
| T1 | The lab PC's remote session dropped | during the tryout; the day is not recorded | unknown | none | note the day, the time and what was running if it returns |
| T2 | The gateway's USB dropped, a log run ended after 20 min | 2026-12-19 | unknown | none | watch; the same evening as W3's restart |

**P2, what is known (2026-12-24).** Known: in QIO nothing the firmware wrote reached the chip, while esptool's writes did;
in DIO the same firmware saves. QIO uses four data lines and needs a switch set in the chip; esptool read that status as
0x0000, so off. Read in ESP-IDF 4.4.7: it has no driver for Puya and uses the generic one, and writes are not read back.
So probably the firmware used a mode the chip had not taken. Not tested. That the failed updates (U2) have the same
cause is likely, not shown.

QIO was chosen on 2026-10-09 because the Analyzer of that day lost audio in DIO
(docs/decisions/2026-10-09-flash-qio80-and-i2s-sample-clock.md). The Node took about 14 of 62.5 us per sample on
2026-12-11 (bench/sessions/2026-12-11-room-reach), so the Node is one DIO build for every node now. The desk check
before a round: docs/decisions/2026-12-24-one-dio-build-for-every-node.md.

**N9, the batches by address prefix** (`src/app/NodeRoster.h`): `24:dc:c3` R7, R8, R9, R10, R12; `b8:d6:1a` R3, R4, R6;
`20:50:0d` R2, R11; `10:52:1c` R5; `c8:2e:18` R1. A prefix is given to the ESP32's maker, so it hints at the batch and
does not prove the flash chip. All but R1 kept their saved params in QIO.

## Open: found by reading the code

| No. | Problem | Effect | Where to |
|---|---|---|---|
| T8 | A film run can leave nodes sounding or deaf: `filmdemo.py` prints CUT without checking that the mute was confirmed; the bench's `remoteplay.py` and `remotesounds.py` (sessions/2026-12-20-film) skip their clean-up on Ctrl+C | nodes left unmuted, or with onsets that hear nothing, until `PARAM LOAD` | until then: after a stopped run, `PARAM LOAD` and mute each node by hand |
| T9 | The bench's `nightrun.py` writes a fixed firmware line ("f62a763b on all (R1 DIO)") into every run's README | a run on a newer image would be filed under the old one | before its next use: read the build from `NET PING` |
| D4 | A call's planned length leaves out the trill's end length and jitter (`trainMs()` in `src/output/SoundOutput.cpp`, `hopTrainMs()` in `src/detection/HopGapContract.h`) | the long call counts as 425 ms and plays 375, the short one 185 and 165: the rest, the firefly refractory and the hop-gap check are off by that | no step yet |
| D5 | Two answers about 100 ms apart are heard as one, and mostly count as one. The check on boards (2026-11-05, two nodes with the 75 ms glide): the pair reads 186-187 ms, the unit is 125 ms (train plus 50 ms margin), two need 188; counted as 2 in 4 of 12 pairs. A single glide reads 81-82 ms, so the margin is too big for it | the level rises slower than the field answers; the tryout's calls were not measured this way | no step yet; a change of the unit is a tuning pass (bench/sessions/2026-11-05-step23-boards) |

The tools' smaller faults (dead syntax, fixed ports, labels) stay in the drift review, Part 3.

## Fixed

| No. | Problem | Seen | Fix |
|---|---|---|---|
| P4 | Params missing: the registry was full | 2026-12-07 | limit raised to 96, then 112 |
| U4 | `NET * OTA` reached 1 of 12 nodes | 2026-12-12 | twelve WiFi joins at once: `otaeach.py`, one node at a time |
| U5 | R7 failed most update rounds | 2026-12-15, 12-19 | weak WiFi at its spot; better since it was put back differently |
| U6 | Nodes refused updates (`no_credentials`) | 2026-12-07 | built without `wifi_secrets.h`; flashed again |
| U7 | The image no longer fitted in the static memory | 2026-12-19 | profile values moved to the heap |
| N4 | Dead mic on R4, perhaps a second one on R5 | 2026-12-07 | swapped |
| N5 | R11: noise, then a garbled tone | 2026-12-10 | faulty amp, replaced |
| N6 | R8: 3V3 shorted to ground. R12: a bad joint, mic in the wrong slot | 2026-12-10 | gone over |
| N7 | R9's mic silent, with two different mics | 2026-12-10 | gone over; which joint was not recorded |
| N8 | R7's speaker 4-8 dB quieter | 2026-12-15 | placement, not a part (owner 2026-12-20) |
| L3 | R6 stalled on USB power, an endless tone; the amp check failed on R7 and R8 | 2026-12-08, 12-10 | 12 V on for every check; a watchdog restarts a stuck node after 15 s |
| W5 | Long replies garbled when more than five nodes answer a `NET *`; a frame that arrived twice counted as lost and spliced into the line | 2026-12-19, the lag run's raw.log (seq 56324, 56755) | 2026-12-25, host-tested, not yet on a board: 20 nodes' replies apart on the gateway, repeats dropped, both ends of a cut line marked |
| D2 | A held pitch switch and a wander on the same idle call: two moves, the switch's pitch lost; g-rc6 and f-rc6 ran with it | drift review X2 | 2026-12-26, host-tested, not yet on a board: the held switch is the only move on that call |
| D3 | A held pitch switch survived a reset and `switch_on_idle` 0 | drift review X3 | 2026-12-26, host-tested, not yet on a board: dropped by both |
| L2 | The light stayed dipped under firefly | drift review X1 | 2026-12-26, host-tested, not yet on a board: no idle call is announced while the clock is awake or dark |
| P3 | One param slot left (111 of 112); a full registry only said so at boot | drift review A1 | 2026-12-26, host-tested, not yet on a board: 128, the table on the heap; `PARAM` replies repeat `PARAM ERR refused_add` |
| T3 | Firefly beats logged as answers: the timeline read one endless chain | drift review O1 | 2026-12-26, host-tested, not yet on a board: kinds `B` (a beat) and `C` (an operator's call); the tools read old logs too |
| T4 | `otaserve.py --dir` served any image and printed a `NET *` line | drift review B2 | 2026-12-26: it reads the board in every image, refuses another board's, and offers `otaeach.py` instead. The firmware itself still does not check the board |
| T7 | `otaserve.py` counted a missing file (404) as a finished download, so two nodes could join the WiFi at once | 2026-12-25, in the code | 2026-12-26: only a file sent whole counts |
| T5 | After a node's reboot the field timeline put its events too early, by the time it had been up | 2026-12-25, in the code | `fieldtimeline.py` starts a new offset and counts the reboots |
| T6 | The room baseline's `wide` levels read about 25 dB too high | 2026-12-25, in the tables | floor from the same trace before the call; the three `table.md` written again |

`quiet_boot` FAIL on 9 of 12 (2026-12-19) is no fault: the check reports the last boot, an update with the room playing.
A dead buck converter was replaced on batch 1 (R2-R7) on 2026-12-07 (issue #102); which board is not recorded.
