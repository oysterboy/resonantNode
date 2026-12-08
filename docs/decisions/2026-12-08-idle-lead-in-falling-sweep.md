# The idle call's lead-in is a falling sweep, not the 300 Hz beep

Status: decided (owner, 2026-12-08). Amends 2026-10-17-idle-call-wakes-the-network.md. The same afternoon the lead-in
went off by default (2026-12-08-idle-call-announced-by-light.md): this sweep is what plays when it is switched on.
Date: 2026-12-08.

## Decision

The idle call's lead-in is a 60 ms sweep falling from 1,100 to 500 Hz (`output.idle_announce_hz` 1100,
`output.idle_announce_ms` 60, `output.idle_announce_end_hz` 500), then the fixed 200 ms gap and the call. The rest of
2026-10-17 stands: the lead-in sits outside every listening window, the call after it wakes the network.

## Why

The owner, 2026-11-20, on E2: the 500 ms tone was "way too long"; of three short sweeps they chose this one (A). Heard
again on all seven nodes in the room, 2026-12-08: "sweep is the better default (not beep)". It is the call's rise
played backwards, and at 500-1,100 Hz it lies below the lowest listening window (2,500 Hz), so no node detects it.

## Rules out

- The 300 Hz / 500 ms tone as the default (still reachable: `output.idle_announce_hz 300`, `_ms 500`, `_end_hz 0`).

## Revisit when

OUT-008's light dip (`output.idle_announce_enabled 0`, `light.idle_dip_ms`) replaces the sound lead-in after the
owner's look in the room.

## Source

Owner in the session of 2026-12-08, after hearing the sweep live on R1-R7.
