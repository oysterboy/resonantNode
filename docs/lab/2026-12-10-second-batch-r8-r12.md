# Second batch R8 to R12: faults at the setup, and what to check in the room

Date: 2026-12-10 (one addition from 2026-12-11). Image `2612_tryout-rc2` (`058de11a`, `esp32dev-lr2`). The values are
copied from the `SELFTEST` output; the runs were not saved as bench sessions. The causes are the owner's, the rest is
written by Claude.

## What came out

All twelve nodes run rc2 with the preset `tryout_chirp_rc1` and chain length 100 stored. R8 to R12 passed the mic and
amp checks; the table gives each board's last good run.

| Board | Base bin | `hop_rotation` | SNR dB (pass 30) | Where | Note |
|---|---|---|---|---|---|
| R8 | 1 | 8 | 38.0 | in the case | all checks pass |
| R9 | 2 | 1 | 31.0 | in the case | quiet start failed in a noisy room; passed on the bench |
| R10 | 3 | 5 | 38.5 | on the bench | in the case 18.7 to 22.8, in a noisy room where R1 and R4 failed too; not repeated in quiet |
| R11 | 0 | 2 | 42.2 | in the case | all checks pass, with the new amp |
| R12 | 1 | 9 | 40.0 | in the case | all checks pass |

Speaker and mic positions were not fixed, so the SNR values do not rank the boards. R7 to R12 also took the light
sequence (red, green, blue, white, full, auto) without a restart.

R1 got a new power cable on 2026-12-11 and passes by radio: SNR 40.4 dB, 5 pass / 0 fail / 1 skip.

## What went wrong, and why

- **One amp for all.** The first self-tests on the bench shared one amp. Each node got its own afterwards, and the
  faulty one, R11's, only showed then: noise from the speaker, then a garbled tone. R12's amp on R11 sounded clean;
  a new MAX98357A fixed it.
- **Solder joints on the board.** R8 had 3V3 shorted to ground; its ESP32 survived. R12 had a bad joint at the
  terminal.
- **Wires on the wrong header.** R12's mic was plugged into the wrong slot.
- **Cables come loose, mostly at the mic.** This is the one to expect again after the move.

R9's mic read `all_zero` with two different mics and worked after the board had been gone over. Which joint or wire
it was is not recorded.

## What the self-test does not tell you

- **A mic can PASS with half its data missing.** R12's did, with the mic in the wrong slot: `nonzero_pct` 58,
  `bit8_pct` 29. A healthy mic reads `nonzero_pct` 100 and `bit8_pct` about 50. Read both numbers, not only PASS.
- **A failed SNR can be the room.** Repeat it in quiet, with the other nodes muted, before opening a case.
- **The amp check needs the 12 V.** R8 read 5.6 dB before the 12 V was connected and 32.6 dB with it.
- **`quiet_boot` FAIL is not a fault.** The node found no quiet second within 20 s of its start and goes on with its
  first baseline. It plays and listens; `RB rebase` in a quiet moment repeats the measurement.

## In the room

1. After the setup, and again on Sunday morning: `SELFTEST` by radio, one node at a time, the others muted. Look at
   `nonzero_pct` and `bit8_pct`.
2. A node that fails: check the mic cable first, then the other plugs, then the amp.
3. After power-on, wait half a minute before judging a node: in a noisy room it stays silent for about 22 s.

## Open

- R10's amp check in its case, in a quiet room.
- One OTA over the travelling router with the node that stands farthest from it.
- R5 and R6 share `hop_rotation` 6.
