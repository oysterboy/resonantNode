# Roadmap - Behavior

Status: active roadmap.
Scope: current behavior visibility and future behavior architecture.
Purpose: keep the behavior boundary clear while the current behavior stays
easy to inspect in 5-node tests.

---

## Status legend

```text
[LANDED]    Verified in current code.
[PARTIAL]   Present, but not yet in the intended final shape.
[TODO]      Next implementation step.
[DEFERRED]  Intentionally later.
[REMOVED]   No longer part of the active plan.
```

## Architecture goal

```text
Behavior consumes OccurrenceVerdict + FieldState + timers/state + params/commands
and later OutputStatus.
Behavior decides reaction.
SoundOutput / ChirpOutput performs output.
Behavior does not inspect detector internals.
```

Landed items from this area now live in `docs/roadmaps/roadmap archive/roadmap-changelog.md`.

## Current code state

As of 2026-12-26 (more in `implementation-status.md`, "Behavior / output path"):

```text
[LANDED] Behavior decides; the Node composes an OutputRequest and SoundOutput executes it.
[LANDED] behavior.* params on ParamRegistry, persistent with PARAM SAVE (PARAM DUMP lists them). Contract and
          session-header rule: decisions/2026-10-17-behavior-contract-and-reproducible-sessions.md.
[LANDED] One BehaviorStatus snapshot for the status printer. The getters it replaced are still public (BEH-017).
[LANDED] Two rule sets, picked by behavior.firefly: the answer automaton, and a clock per node (FireflyClock).
[LANDED] Call again when nobody passes the call on (BEH-014), off by default, host-tested only.
[TODO] BehaviorHost, BehaviorInput, BehaviorRuntime and BehaviorProgram are not landed (BEH-003, BEH-004).
```

## Implementation order

### BEH-001 - status and naming visibility

Status: TODO

```text
Keep current behavior logic unchanged.
Make current behavior mode, state, and decision visible in STATUS/logs.
Make hardcoded defaults visible.
Keep BehaviorGateConfig as owner of timing and gating defaults.
Keep the behavior.* params as runtime tuning only.
```

### BEH-002 - minimal test variants

Status: TODO

```text
Add only explicit simple behavior variants if immediately tested.
Keep variants profile-owned first.
```

2026-10-17: a named variant is a second `BehaviorGateConfig` value set,
selected through the `ResonantProgram` bundle (NODE-005, step 11), not a
standalone behavior-profile switch; until then the shipped struct is the
profile and a session's values are in its log header
(decisions/2026-10-17-behavior-contract-and-reproducible-sessions.md).

### BEH-003 - behavior input extraction

Status: DEFERRED
Research: docs/research/node-structure.md (proposed Node classes and files; its A7 cut became step 11i, done 2026-10-29; the later seams are still proposals).

```text
Introduce BehaviorInput / BehaviorContext.
Include OccurrenceVerdict, FieldState, nowMs, and later OutputStatus.
Preserve current behavior decisions exactly.
```

### BEH-004 - later behavior architecture

Status: DEFERRED
Research: docs/research/node-structure.md (proposed Node classes and files; its A7 cut became step 11i, done 2026-10-29; the later seams are still proposals).

```text
BehaviorDecision object.
BehaviorHost.
first explicit BehaviorProgram.
structured block reasons for DebugReporter.
behavior modulation / intended drift config.
OutputRequest / BehaviorAction.
```

### BEH-006 - signal variation over time

Status: TODO (the "behavior modulation / intended drift" line of BEH-004); sequenced 2026-11-06 with OUT-006 in the
sound layer before the performance (roadmap-0-steps.md step 24), as far as the detection layer stays unchanged.
BEH-009's glide of the base is the first variation over time.

```text
Behavior varies centre, span, shape, pulse count and the aesthetic
layer across reactions (myspec 6.2). Detection layer stays in the band.
```

### BEH-007 - respond to signal shape

Status: DEFERRED (after DET-015, done 2026-10-26); sequenced in roadmap-0-steps.md, "After the April setup", D2

```text
Behavior reads shape facts (steady / sweep / hop) from the verdict and
answers artistically: imitate, contrast, hand on.
```

### BEH-009 - the base frequency per node: a wider band and a base bin, then the range experiments

Status: PARTIAL. Parts 1-2 landed 2026-10-31: the 8-bin band, base bins, the base's glide toward the one heard and
the scatter at rest. Part 3 decided and built 2026-10-31: bands per node (decisions/2026-10-31-bands-per-node.md,
`behavior.band_per_node`, off in the shipped profile; OUT-006's low tone not now). Open: the mode's default, the
range's low edge and a wander inside a group, judged in the room (roadmap-0-steps.md, the room trial of BEH-008 and
BEH-009); close this item when that sets them.
Decision: docs/decisions/2026-10-29-wider-band-base-bin-per-node.md
Research: docs/research/field-activity-response.md, Part 2

```text
1. The network band 2950-4700 Hz (8 bins, the bank's limit); the hop train 5 consecutive rising bins
   starting on the node's base bin (0..3), random at boot, the roster's rotation as the override.
   Behavior owns the base bin, the Node composes from it (OUT-004's point), the verdict carries the
   heard train's lowest bin (DET-015's bin track promoted into OccurrenceVerdict; BEH-007's precondition).
2. Alignment: on each own answer, move the base one bin toward the base last heard (the glide, owner
   2026-10-29); at the automaton's rest, scatter. Value: the scatter range.
3. Experiments for more range, on the wider band: bands per node that wander until they hear something
   and converge (Part 2 of the note; first the frequency hearing radius on the Analyzer, then the desk
   model with a band per node); the second musical tone below 1 kHz (OUT-006). A later decision picks.
```

Gate for 1: the decision's gate (Analyzer hop10 per base bin, chirp rejected, noise 0 accepted, the Node
battery, T2h re-recorded). Gate for 2: on the bench the spread of heard base bins falls within a chain and
jumps at the rest (nodegroup.py reads the base from the emit line's frequencies).

When a node changes pitch (built 2026-12-19 for the room's group presets, commit f62a763; no decision file, the
defaults keep every rest a move): `behavior.switch_chance_pct`, `behavior.switch_on_idle` and
`behavior.switch_after_quiet_ms` hold a move back until the node's own idle call after a quiet stretch, so it reads as
"exhausted, now I switch". In the night logs it hardly ever happened: 30 s of quiet never comes while idle calls run
every 8 s (docs/lab/2026-12-21-tryout.md, "Pitch groups"), and with `band_per_node` one idle call makes two moves (a
fault, roadmap-0-steps.md, the firmware fixes). Open: a quiet it can reach, tried with BEH-015; a decision file if it stays.

### BEH-010 - positions on a 50 Hz grid, the listening window on the node's own base note

Status: PARTIAL. Planned and built 2026-12-08 as an option (the defaults are BEH-009's behavior; host tests in
test_behavior_base). Open: the bench gate below, then a decision on the defaults.

Why: with a band per node the windows sit on the 2500 + k x 250 Hz grid, so a one-pitch call (grain15) has five
positions and the nodes split into groups that never hear each other (2026-12-08, two groups at 2750 and 3500 within
16 minutes). The owner wants base notes 50 Hz apart that drift by 50 Hz. The 250 Hz is the detector's resolution
(64 samples at 16 kHz), not a grid: the Goertzel bank can start at any frequency (FreqBandStream::setBand), so a
node can listen on its own base note.

```text
1. Position: Behavior's base on a 50 Hz grid over behavior.band_range_* (21 positions for a one-pitch call on
   2500-3500, 6 for a 4-step rise); seed (roster / output.hop_rotation) and the scatter at rest pick from all.
2. Sound: the call's base note on the position, the rise in 250 Hz steps from it (the composer unchanged in kind).
3. Listening: the Node places the window at the base note itself, not at 2500 + k x 250; detection unchanged.
4. Option A, a wider window: one bin (250 Hz) more on each side, so neighbours always hear each other somewhere.
   Cost: more room noise in the window, above all with a trill-only call (shape check off): a noise check.
5. Option B, a finer drift toward heard: today each answer moves the base one bin (250 Hz) toward the heard call
   (BEH-009's glide); with B it moves one 50 Hz step toward the heard call's lowest bin as this node measured it
   (its own grid; the side is known, not the exact pitch).
```

Try it (live, every node): `behavior.base_step_hz 50`, `behavior.drift_step_hz 50`, `behavior.listen_widen_bins 1`.

Settings (Behavior owns the position, so behavior.*; none of it belongs in a call preset):
`behavior.base_step_hz` (250 = today, 50 = the fine grid), `behavior.listen_widen_bins` (0 = today, 1 = option A),
`behavior.drift_step_hz` (the step toward the heard call per answer: 250 = today's glide of one bin, 50 = option B,
0 = none). Today's other moves stay: the jump at an idle call when nothing was heard since the last (wander) and
the scatter at rest. The sound-only stopgap
`output.fine_step_hz` / `output.fine_steps` (259f87d6) goes when this lands.

Known cost: two nodes' grids differ by up to 125 Hz, where a call arrives ~4 dB weaker (the 64-sample window's loss
at half a bin). Gate: host tests (positions, window placement, drift step); on the bench a hearing run with seven
nodes against the 2026-12-08 maps, and 20 min of loud noise with option A on and grain15 (false calls). Then a
decision file (amends 2026-10-31-bands-per-node.md).

2026-12-08 evening, seven nodes, grain15, chain length 200 then 50 (bench/sessions/2026-12-08-field-observe): with
widen 1 and drift 50 the field pulls into one cluster within 150 Hz in 1-14 min, at a different place each reseed, then
stands still; with widen 0 several small groups form only where random jumps land close, no drift. Both are characters
of the field, not a right and a wrong: the widening stays an option, chosen for the room. Next: the noise gate (20 min
loud, widen 1 against widen 0, grain15; bench/sessions/2026-12-08-noise-widen), since the tryout nodes store widen 1.
Noise gate run 2026-12-08 21:00: 0 false calls on all seven in 20 min with widen 1 and in 20 min with widen 0; the
wider window lets in 1.3-4 times the noise rejects and 12 invalid verdicts (contrast), the checks hold. Open: the
hearing run, then the decision.

### BEH-011 - count the field wide, answer only near the own note

Status: PARTIAL. Planned and built 2026-12-08 as an option (owner: "do noise run, then build split"); `behavior.answer_reach_hz`, 0 = off; host tests in test_behavior_base. Open: the field simulation, the room.

Why: one window does three jobs today: every valid call in it raises the level, may be answered, and pulls the base.
A node in a group counts the same calls as its neighbours, so their levels run together and the group rests and
scatters as one (2026-12-08, the reseed rounds). Splitting the jobs lets the level count the wider field while the
answer stays local: rests line up across groups, separate groups keep separate notes.

```text
1. Count: as today, every valid train heard in the listening window raises the level (the window is
   behavior.listen_widen_bins wide around the own note; the bank holds 8 bins, so at most +-875 Hz for a
   one-pitch call).
2. Answer: only a train whose lowest bin lies within behavior.answer_reach_hz of the node's own base note;
   one further out is counted, noted as heard, and not answered (decision out_of_reach). 0 = no limit (today).
3. Drift: unchanged, it follows the answers (the glide happens on an own answer toward the base last heard).
```

Detection unchanged: the verdict already carries where the train was heard (primaryLowestBinHz); whether it counts or
is answered is Behavior's decision (myspec.md: Detection produces facts, Behavior decides). Gate: host tests (reach
in and out, level counted either way, 0 = today); the field simulation with a wide window and a narrow reach; then
the room, chain length 50, against the 2026-12-08 rounds (do rests line up across groups?).

Room 2026-12-09 00:00 (bench/sessions/2026-12-09-behavior-series, countwide: widen 3, reach 125, against the
baseline widen 1): sparse and local, 25 calls/min (52), 2 calls per chain (13), 1.1 answers per call, nodes barely
drift since glides follow answers; the rests did not line up (0.3 per node and hour): too quiet for a level to reach
50. Next: reach 250 (own slot and neighbours), and with the hold-off.

### BEH-012 - hold off when another node answers first: call and response instead of talking over

Status: PARTIAL. Built 2026-12-08 as an option, `behavior.hold_off_pct` (0 = off); host test in test_behavior_base.
Open: the room with the field timeline. (Owner 2026-12-08: "curious what happens if nodes hold off playing if they detect another matching
chirp; could be more call and response instead of ins Wort fallen".)

Why: every node that hears a call draws its own answer delay (0..behavior.answer_spread_ms, 1 s shipped) and plays
unless it yields. The yield exists (BEH-008): a train heard while an answer waits keeps the answer with the level's
chance p, so it drops it with 1 - p. With a start chance of 85-100 % p is close to 1 and almost nobody yields: several
neighbours answer one call at once. A hold-off makes the first answer win: the others hear it and drop theirs, so one
voice answers, the next answers that one, and a chain becomes a passed-on call.

```text
1. Hold-off: a node with an answer waiting that hears a matching train drops its answer with
   behavior.hold_off_pct (0 = today's yield by p only, 100 = always). Matching: within behavior.answer_reach_hz of
   its own note (BEH-011), or any train in the window with the reach 0.
2. Timing: a train is heard only when it has ended (the verdict comes when the inspection window is complete,
   a grain15 call ~375 ms plus the room tail), so an answer that starts within that time of another cannot hear
   it. The spread decides how many collide: a wider behavior.answer_spread_ms (2-3 s) gives the first answer
   room to be heard. Spread and hold-off are tried together.
3. The level still counts every train, so the rest and the chain length keep working.
```

Gate: host tests (a waiting answer dropped on a matching train, kept on one out of reach, 0 = today); the field
simulation (answers per call, chain length); in the room with the field timeline: answers per call falling toward 1,
chains passing between nodes instead of bursts.

Room 2026-12-08/09 (bench/sessions/2026-12-09-behavior-series): with the spread shrinking with the level (shipped),
hold-off 100 takes answers per call from 2.97 to 2.08 and overlapping calls 43 -> 30 %; with the spread flat
(`spread_shrinks 0`, 3000 ms) from 2.22 to 1.67, half the calls with one answer or none. Not one voice per call yet: a
train is heard only after it ends (~0.4 s), so closer waits collide. Next: a wider flat spread (4-5 s), and with
BEH-011's reach.

### BEH-014 - a call that travels from neighbour to neighbour

Status: PARTIAL (owner 2026-12-24; the simulation first). Sequenced in roadmap-0-steps.md.

What: a node passes a heard call on once and stays quiet until it has moved on, so the call runs through the field
with a direction, instead of the whole field answering at once. Why: the thing to observe at the next setup, and the
clearer pattern the tryout's visitors asked for (decisions/2026-12-24-next-phase-any-room-travelling-call.md).
Params first (the chain length, the rest, the hold-off, the spread); a new rule only where they are shown to fail. The
one so far: a node calls again when nobody passes its call on, off by default
(decisions/2026-12-24-call-again-when-nobody-passes-it-on.md).

### BEH-015 - pitch groups that live side by side

Status: TODO (owner 2026-12-24: explore it as an option, off by default)

What: the level counts, and the idle call waits for, calls near the node's own pitch only, as an option beside
BEH-011's "count wide, answer narrow". Why: a busy group sends the others to rest and holds their idle calls back
(docs/lab/2026-12-21-tryout.md, "Pitch groups").

### BEH-016 - firefly in and out of sync

Status: TODO (owner 2026-12-24)

What: the firefly field drifts in and out of sync with a shape of its own: sync builds, holds and dissolves. Today
the drift is chance and the clock spread sets how much is in unison (docs/lab/2026-12-21-tryout.md, the firefly table;
BEH-013).

### BEH-017 - split ResonantBehavior before more rules join it

Status: TODO (2026-12-26). Sequenced in roadmap-0-steps.md.

What: the pitch movement (the glide, the wander, the scatter, the held switch) and the call-again rule become parts that
own their state, as `FireflyClock` does; `ResonantBehavior` keeps the state machine and asks them. The 28 getters no
firmware code outside the class calls go; the host tests that use them read `BehaviorStatus`. Why: the class is about
1,550 lines with four rule sets in it (counted 2026-12-26), and BEH-015 and BEH-016 would each add another; the parts
can be tested alone. Not in it: a new rule, a changed default, the frameworks under "Non-goals now", BEH-003 and BEH-004.

## Current focus

```text
Order: roadmap-0-steps.md.
Now (2026-12-26): BEH-014 first, in the simulation; BEH-017 before BEH-015 and BEH-016. The defaults of BEH-009 to BEH-012 are
decided with BEH-015. BEH-003, BEH-004, BEH-006 and BEH-007 wait: roadmap-0-steps.md "After the April setup".
```

## Spec candidates

```text
Behavior owns reaction policy.
Behavior may intentionally modulate output around configured centers.
SoundOutput executes requested values; it does not decide artistic drift.
Detection tolerance must be configured separately from emitted-output variation.
Behavior should not consume detector internals.
```

## Non-goals now

```text
BehaviorRuntime.
BehaviorProgram factory.
Generic behavior graph.
OutputDispatcher.
Behavior reading FeatureHistory or Occurrences directly.
```
