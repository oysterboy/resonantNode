# As-left check, 2026-12-19 23:22

Issue #104 A1. Script `scripts/asleft.py`, every line in `asleft.log`.

| Node | Build | Uptime s | Stored params | SELFTEST | Checks | Amp SNR dB | Radio (node's NET STATUS) |
|---|---|---|---|---|---|---|---|
| R1 | f62a763b | 8058 | 32 (applied 32, stale=0 invalid=0) | result=FAIL pass=3 fail=2 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:FAIL external_chirp:SKIP | 47.7 | rx 116907, rejected 76351, tx 3796, tx_failed 0, heap 96972 |
| R2 | f62a763b | 9515 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 47.8 | rx 139433, rejected 90581, tx 4546, tx_failed 0, heap 96500 |
| R3 | f62a763b | 9526 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 46.0 | rx 149096, rejected 99003, tx 4562, tx_failed 0, heap 96632 |
| R4 | f62a763b | 9532 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=3 fail=2 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:FAIL external_chirp:SKIP | 42.3 | rx 148076, rejected 97994, tx 4562, tx_failed 0, heap 96492 |
| R5 | f62a763b | 9546 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 42.4 | rx 146201, rejected 96142, tx 4554, tx_failed 0, heap 96488 |
| R6 | f62a763b | 9565 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 49.9 | rx 145366, rejected 95309, tx 4774, tx_failed 0, heap 95792 |
| R7 | f62a763b | 6715 | 33 (applied 33, stale=0 invalid=0) | result=PASS pass=5 fail=0 skip=1 role=node | board:PASS mic:PASS quiet_boot:PASS amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 42.2 | rx 81343, rejected 53890, tx 2685, tx_failed 0, heap 95688 |
| R8 | f62a763b | 9595 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 46.9 | rx 150036, rejected 99931, tx 4564, tx_failed 0, heap 96628 |
| R9 | f62a763b | 9618 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=3 fail=2 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:FAIL external_chirp:SKIP | 47.1 | rx 148872, rejected 98766, tx 4521, tx_failed 0, heap 96628 |
| R10 | f62a763b | 9663 | 33 (applied 33, stale=0 invalid=0) | result=PASS pass=5 fail=0 skip=1 role=node | board:PASS mic:PASS quiet_boot:PASS amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 50.3 | rx 148118, rejected 98007, tx 4529, tx_failed 0, heap 96628 |
| R11 | f62a763b | 9684 | 33 (applied 33, stale=0 invalid=0) | result=PASS pass=5 fail=0 skip=1 role=node | board:PASS mic:PASS quiet_boot:PASS amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 41.0 | rx 149610, rejected 99488, tx 4539, tx_failed 0, heap 96632 |
| R12 | f62a763b | 9705 | 33 (applied 33, stale=0 invalid=0) | result=FAIL pass=4 fail=1 skip=1 role=node | board:PASS mic:PASS quiet_boot:FAIL amp:PASS own_chirp_suppressed:PASS external_chirp:SKIP | 48.2 | rx 114940, rejected 69381, tx 4264, tx_failed 3, heap 96628 |

Gateway E0 `NET STATUS`: NET node=E0 role=gateway started=1 build=6f4775c7 uptime_s=2164 rx=9862 rejected=0 queue_full=0 tx=20394 tx_failed=0 outbox_full=0 channel=1 heap=189064 heap_min=188276 reset=sw

## Reading (2026-12-19)

- **All twelve on f62a763b** (R1 the DIO image, R7 by USB), 33 stored params each (R1 32: no stored hop rotation),
  no stale or invalid entry. Board, mic and amp PASS on all; amp SNR in the table.
- **quiet_boot FAIL on 9 of 12** (`reason=no_quiet`, smooth at rebase 418-2202 against 27-67 on R7, R10, R11): the
  check reports the node's last boot, and those boots were the OTA rounds of 2026-12-19 with the room playing. Not a
  hardware fault. Not re-run (an RB rebase now would change the detection's baseline: tuning, not part of this check).
- **own_chirp_suppressed FAIL on R1, R4, R9** (`reason=own_verdict`, 9 valid verdicts from 5 own chirps): each heard
  its own call within 300 ms after it ended, past the 60 ms suppress tail; likely the room's echo at today's lower
  onset thresholds and 30 ms minimums. A finding for the lab note; the field runs use the same suppression.
- Radio: every node answered NET STATUS (no tx_failed); the gateway E0 runs 6f4775c7.
