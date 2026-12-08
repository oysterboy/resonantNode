# The idle call is announced by a light dip, not a sound

Status: decided (owner, 2026-12-08), the shipped default. Amends
2026-10-17-idle-call-wakes-the-network.md (the announcement and its gap) and
2026-11-15-node-light-one-colour-and-floor.md (the row "the idle call's announcement and gap: held").
Date: 2026-12-08.

## Decision

The idle call plays the node's call alone, the same train an answer plays: no lead-in sound and no gap
(`output.idle_announce_enabled` 0). Before it, the light fades from the idle top down to 10 % over 500 ms, below the
floor, holds there 500 ms, and jumps to full with the call as every emission does (`light.idle_dip_ms` 500,
`light.idle_dip_pct` 10, `light.idle_dip_hold_ms` 500). The idle call still wakes the network: the call is unchanged.

## Why

The owner, 2026-11-20: "remove the idle announce. instead fade led to quite low. then usual call light". Built and seen
in the room on 2026-12-08, R2 alone calling every 6 s, the fade first 1500 ms, then "dip down quicker", "at valley
longer", "dip fade 500 ms"; then "idle dip instead of sound is the new default". The 10 % level and the 500 ms hold are
first guesses, set by eye.

## Rules out

- A sound before the idle call by default (the falling sweep of 2026-12-08-idle-lead-in-falling-sweep.md stays
  available with `output.idle_announce_enabled 1`).

## Revisit when

The dip reads badly with all seven nodes running, or the light floor changes.

## Source

Owner in the session of 2026-12-08, watching R2.
