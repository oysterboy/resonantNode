# RC2 batch boards R2 to R7: first flash and audio check

Date: 2026-12-07. One board at a time on USB (COM4), image `esp32dev-lr2` from 78c50c2b plus the then uncommitted
roster entry and param limit. The values are copied from the serial output; the runs were not saved as bench sessions.
Written by Claude; the readings of the causes are preliminary.

## Question

Does each of the six new boards run the Node image, take the tryout call and pass check C (audio)? C's target:
`SELFTEST` 5 pass / 0 fail / 1 skip, bit8 about 50 %, SNR at least 30 dB, spread at most 1.30, speaker and mic at a
marked spot.

## What came out

All six boot under their roster name with `trill-taper-rise` stored (`PARAM load stored=5 applied=5 stale=0
invalid=0` after a reboot). **No board met C's target.** The owner accepted all six as they are.

| Board | MAC | SNR dB (pass 30) | Tone at the mic | Floor before the chirp | Spread | quiet_boot |
|---|---|---|---|---|---|---|
| R2 | 20:50:0d:07:89:38 | 27.5 | 162k | 6.8k | 1.02 | FAIL |
| R3 | b8:d6:1a:2b:33:f0 | 12.5, 13.5, 13.1 | 221k-230k | 47k-53k | 1.01-1.09 | FAIL |
| R4 | b8:d6:1a:14:53:14 | 26.8, 25.3 | 96k-98k | 4.4k-5.9k | 1.20 | PASS |
| R5 | 10:52:1c:9c:3d:fc | 18.0, 19.9 | 56k-69k | 7.0k-7.1k | 1.33, 1.23 | PASS, then FAIL |
| R6 | b8:d6:1a:2b:7e:d8 | 25.3 | 133k | 7.4k | 1.08 | FAIL |
| R7 | 24:dc:c3:4b:7d:74 | 16.1 | 54k | 8.7k | 1.03 | FAIL |

SNR, tone and floor are the amp check's medians. The mic check passed on all six (R4 and R5 after a mic swap), bit8
49.6 to 51.0 %. `own_chirp_suppressed` ran on none: it is skipped when the amp check fails.

- **One dead mic.** R4 read `all_zero`; with another mic it passed. The removed mic on R5 read `all_zero` too, and R5
  passed with another mic on the same wiring.
- **R3 hears a high floor** (mic `floor_mean` about 22k, the others 2.0k to 4.5k), the same in three runs. The owner
  puts it down to room noise; no run in a quiet room, and no other board tried at R3's spot, so a fault of its mic or
  wiring is not ruled out.
- **The tone levels are not comparable across boards:** speaker and mic positions were neither fixed nor recorded, and
  the amp check moves with them (docs/lab/2026-11-12-hw-001-first-board.md).
- All six had what looked like Espressif's factory AT firmware before the flash. One upload (R5) stopped with `Serial
  data stream stopped` and went through on the second try.

## Found on the way

- The param registry was full at 80: R2 booted with `PARAM ERR refused_add count=1 last=light.sat_pct`. The limit is
  96 now; boards not reflashed since keep the old one.
- The roster's base bin has no effect on these boards: the Node takes it modulo the bases of the firmware's default
  train (5 steps on 5 bins: one), so each boots `rotation=0`.

## Open

- Check D (radio): `nodecheck_one.py` with the gateway, and `NET * PARAM LOAD` with the same `stored=` on every node.
- Check E (light, power, OTA, one hour with all nodes): a separate test round (owner).
- Check F (labels, case, `SELFTEST` again). R3, R5 and R7 are the ones to retest quietly, speaker and mic fixed.
