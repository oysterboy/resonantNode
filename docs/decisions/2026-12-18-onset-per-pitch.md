# A listener's onset per pitch

Status: decided (owner 2026-12-18: "2, build it", to a threshold per node at several pitches with a line between them)
Date: 2026-12-18

## Decision

Each Node may hold its own onset at four pitches, `detection.scalar_onset_2000`, `_2500`, `_3000` and `_3500`
(0 = not set). The detector takes the onset for the strongest band bin of its input: a straight line between the two
nearest set points, the nearest set point outside them, `detection.scalar_onset_threshold` when none is set or there
is no band bin. Release stays shared. The values come from a calibration per pitch in the room, not from the code.

## Why

- The goal is a neighbour (one step, ~1.9 m) heard every time and a node three or more steps away not at all. The
  level falls only 4-6 dB from one step to three; what differs most is each listener's microphone
  (bench/sessions/2026-12-11-room-reach/notes.md, "What separates neighbours").
- One onset per listener, calibrated at 3500 Hz: neighbours 100 %, three or more steps 2-12 % (from 65-69 % with the
  shared onset). The same values at 3000 Hz let 38 % of neighbours through: the 3000 / 3500 Hz ratio of the
  calibrated onsets ran from 0.39 to 0.97 across listeners, so no shared factor carries one pitch to another
  (same notes, "Calibration at 3000 Hz"). The stored range plays 1850-3150 Hz.
- Release per listener was tried and cut every call at the trill dips into 4-15 ms pieces: it stays shared.

## Open

- Whether the line between two points holds: speaker and microphone resonances can sit between them. Checked by a
  test at a pitch halfway between two calibrated ones.
