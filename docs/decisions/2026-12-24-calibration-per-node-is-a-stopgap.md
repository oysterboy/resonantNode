# The calibration per node and room is a stopgap, strict, and nothing may depend on it

```text
Status       decided
Date         2026-12-24
```

## Decision

The next setup calibrates every node's onset per pitch in its room, by a central PC (NODE-022). It is built only as far
as that setup needs, in the tools and the stored params; no behavior may assume that a table is there. The rule leans
strict: few far nodes heard, some neighbours missed.

## Why

It is not autonomous: a central setup tells each node whom it hears, which is conceptually a bit unclean. But without
it the next setup cannot show behavior that depends on near neighbours: in the tryout room, level alone did not
separate neighbours from far nodes (docs/lab/2026-12-21-tryout.md, "Calibration per node"). The tables belong to the
room and the spot, so the tryout's are not carried over.

## Rules out

Loading the tryout's tables in another room; a calibration step inside the firmware's behavior.

## Revisit when

A node can find its own threshold well enough, judged against a calibrated field.

## Source

The owner in the session of 2026-12-24. The strict rule from the owner's "leaning yes" to that question. The mechanism:
decisions/2026-12-18-onset-per-pitch.md.
