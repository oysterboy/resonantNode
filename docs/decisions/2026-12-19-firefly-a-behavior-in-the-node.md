# Firefly sync is a Behavior rule set in the Node, chosen by a param, not a firmware mode

```text
Status       decided; built 2026-12-19 (BEH-013), run in the room the same evening (bench sessions/2026-12-19-cr-new-detection)
Date         2026-12-19
```

## Decision

The firefly clock (docs/research/firefly-sync.md: a free-running clock per node, advanced by heard trains, running
only while excited, then dark) is built as its own class in `src/behavior/` (`FireflyClock`), beside the answer
automaton. `ResonantBehavior` owns one of each and a `behavior.firefly` param picks which one drives the emission
requests. The Node's seam to Behavior stays as it is. Not a mode under `src/modes/`, not its own image.

## Why

- **Same device, different decision.** Firefly uses the same detector, the same onset table (one peak table serves
  the long and the short call, bench/sessions/2026-12-18-short-call/notes.md, "Calibrated on the held level"), the
  same SoundOutput and the same radio. Only the reaction changes, and reaction timing is Behavior's
  (myspec.md 6.1). The modes under `src/modes/` each change what the device is (Analyzer, Emitter, Echo, Gateway).
- **Switching by radio.** A mode is a separate image; in the room an OTA goes one node at a time
  (`NET *` OTA failed on 11 of 12 nodes there, 2026-12-14), about an hour for the room. A param switches every
  node in seconds (`NET * PARAM SET behavior.firefly 1`) and allows call and response, then firefly, in one session.
- **Its own class, not a branch inside the answer automaton.** The research note's option (a), a mode inside
  `ResonantBehavior`, mixes two rule sets in a class of about 1300 lines. Option (b), a whole class beside it with the
  Node's interface, needs the Node's ~50 calls on `_behavior` behind an interface, which is BEH-003 / BEH-004's
  seam work. The middle: the clock's rules in `FireflyClock` (pure, host-tested like the level automaton), and
  `ResonantBehavior` asks it when to call instead of drawing an answer. The refractory, the own-call deafness, the
  pitch, the base bin, outputs on or off and the status stay where they are.
- **The verdict already carries what the clock needs:** the heard train's start, `primaryStartMs`, on the same clock
  as Behavior's `now` (research note, "Checked in the code"). Nothing new crosses from Detection.

## Rules out

- A firefly firmware mode or env (`esp32dev-lr2-firefly`).
- Firefly tuning detection: the onset table, the minimums and the max duration are set by params as for any call;
  the short call is `output.*` params only.

## Costs

The param registry holds 96 entries and the Node registers about 94; the clock's params need the limit raised
(`lib/ParamRegistry/src/ParamRegistry.h`). New ids go at the end of `ParamIds.h`, so stored values keep theirs.

## Revisit when

Firefly needs a different detector or input, or never shares a session with call and response; or BEH-003 / BEH-004
bring a Behavior interface at the Node's seam, which would let `FireflyClock` become a whole Behavior.

## Source

Owner 2026-12-19: "Separate mode, or would you choose?", then yes to a Behavior rule set chosen by a param.
docs/research/firefly-sync.md, "Where it would live"; bench/sessions/2026-12-18-short-call/notes.md.
