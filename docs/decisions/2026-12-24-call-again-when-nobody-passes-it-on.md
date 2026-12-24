# A node calls again when nobody passes its call on: a param in the firmware, off by default

```text
Status       decided
Date         2026-12-24
```

## Decision

BEH-014 gets one rule in Behavior beside its params. A node that hears no train within its reach within
`behavior.call_again_after_ms` after the end of its own call calls once more, up to `behavior.call_again` times. It is
off by default (0 times), and off it changes nothing.

- It holds for every own call: an answer, an idle call, `RB CALL`. Not for a self-test, and not with the firefly clock.
- A rest does not hold the repeat back: a node that has passed a call on is resting. The repeat counts toward the level
  as any own sound does.
- Only a train that began after the own call ended counts as the call passed on, and only one within `answer_reach_hz`.
- A rest's pitch move waits until the repeat is settled, so the node listens and repeats on the pitch it called on.
- Outputs off drop a waiting repeat.

## Why

A call that travels along a line breaks at the first missed call. In the simulation (docs/research/travelling-call.md,
"Call again if nobody passes it on") one repeat takes the share that reaches the end of a line of 16 from 45 to 94 % at
5 % missed. No existing param does this: a second heard train ends in the rest.

## Rules out

Reading it as a cure for neighbours that never hear each other: it is none, that stays the calibration's and the
placing's job. Turning it on in a shipped default before it was heard on real nodes.

## Revisit when

The line on the desk has run with it on and off (step 36's desk part in roadmap-0-steps.md). The delay is tuned there: a
bad one makes false repeats land on the next calls.

## Source

The owner in the session of 2026-12-24: "yes, build the repeat rule into the firmware, off by default".
