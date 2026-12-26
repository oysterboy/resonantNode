# Roadmap Steps

Status: active roadmap (opened 2026-12-24, after the tryout).
Scope: next steps across the active roadmaps, in order.
Purpose: the order of the next steps, each with its gate, plan, progress lines and gate results; what an item is
stays in its domain roadmap, why a choice was made in docs/decisions/.

The previous phases are archived: steps 1-11 in `docs/roadmaps/roadmap archive/roadmap-0-steps-1.md`, 12-31 in
`docs/roadmaps/roadmap archive/roadmap-0-steps-2.md`. Step numbers continue from 32, so `[Step N]` issue titles stay
unique. Finished steps of this phase fold to a Result line here, their full text in `roadmap-0-steps-3.md` beside those.

## Goal of the current phase

**The field can be set up in an unknown room in a day, and a call travels through it from neighbour to neighbour**
(owner 2026-12-24, decisions/2026-12-24-next-phase-any-room-travelling-call.md). The tryout proved the field in one room,
after nine days of measuring in it (docs/lab/2026-12-21-tryout.md); its visitors asked for a clearer pattern. The
reasoning behind the steps: docs/research/next-phase-2026-12-24.md.

### The next setup: April 2027 (owner 2026-12-24, an aim)

The sputnic storage basement: either a hall of about 15 x 15 m, 5 m high, or a corridor of about 40 x 3 m. Possibly one
more batch of four boards, so 16 nodes. The tryout room for comparison: twelve nodes, neighbours about 1.9 m apart.

| | Hall 15 x 15 m | Corridor 40 x 3 m |
|---|---|---|
| Spacing with 16 nodes | 4 x 4, about 4-5 m | a line, about 2.5 m |
| Neighbours per node | 2-4 | 2 (1 at the ends) |
| What it shows | groups, a field around the visitor | a call that travels, with a direction |
| Main risk | neighbours twice as far apart as anything tested | sound carried far along the walls; radio, WiFi and 12 V over 40 m |

Claude's reading: the corridor suits near-neighbour behavior better, the hall is the harder case for hearing. Neither
can be judged from the tryout's numbers, so a probe decides: four nodes and the gateway in both rooms for a few hours,
before the boards are ordered if possible. It measures the reverberation, level against distance along 2, 4, 8 and 16
m, the radio and WiFi reach, and who hears whom with the stored thresholds. In the tryout room far nodes already lost
radio commands 5-7 m from the gateway; in the corridor the ends are 20 m from the middle.

```text
January     no bench, hardware or room until 2027-02-09: 33.1 (done 2026-12-26), then 40
February    from the 9th: 33.2; the probe in both rooms; the room chosen; the batch of
            four decided, parts ordered; power and radio for the chosen room (39)
            on the PC: 34, the calibration tool; 36 in the simulation, 37 as an option there
March       the four boards built and checked; 35, the guide, tried in a dry run
April       the setup: baseline, calibration, then the behavior
```

If time runs short, 38 is dropped first, then 37; 34, 35 and 36 stay.

## Status legend

```text
[LANDED]    Verified in current code.
[PARTIAL]   Present, but not yet in the intended final shape.
[DONE]      Gate closed (date given).
[RUNNING]   Started and in progress (a bench run that holds the boards).
[NEXT]      Next implementation step.
[TODO]      Sequenced, not started.
[DEFERRED]  Intentionally later.
[REMOVED]   No longer part of the active plan.
```

## Numbering and access

Whole numbers per step in run order; dot substeps for parts and for debugging found on the way, inserted without
renumbering; the parent's gate waits for its substeps. A step added later takes the next free number and stands where it
runs (40 before 37). The bench is the owner's; steps marked "a room" or "the
basement" wait for days on site. An issue is opened when a step starts (docs/README.md).

## Order

32. [DONE 2026-12-26] Close the tryout. (issues #102, #104, closed)
   Result: statuses, presets and the stored state brought up to date; a lighter rule for room sessions; both lab notes
   accepted by the owner. Open: the three tags, not on GitHub on 2026-12-26 (commands in the full text;
   the Jingle branch stays until its tag is there).
   Full text: roadmap archive/roadmap-0-steps-3.md, step 32.

33. [NEXT] Firmware fixes from the tryout (33.1 done on the PC, 33.2 on the desk from 2027-02-09).
   All known faults, with or without a step: known-problems.md.
   Item: the drift review's list (docs/research/drift-review-2026-12-20.md), and step 23's board parts (issue #89, closed).
   - 33.1 The code, with host tests (PC). [DONE 2026-12-26]
     - Gate met: a host test for each, CI green. Nothing of it has run on a board. Each fix is a line in
       known-problems.md, "Fixed" (D2, D3, L2, T3, P3, T4, T7).
     - W1 is half done: the repeats are spread and a missed command shows. Whether far nodes miss fewer needs a room.
     - The whisper replay's synthetic set moved to the whisper corpus (step 26, deferred).
   - 33.2 The desk check, then one update round (from 2027-02-09). Not started.
     - P1, R2 loses values when many are set quickly by radio (known-problems.md): find the cause, then fix it.
     - P2, one DIO image for every node: prepared 2026-12-24; its desk check comes before any round
       (decisions/2026-12-24-one-dio-build-for-every-node.md).
     - On main since 2026-12-25, host-tested only, for the same desk check: the gateway (flashed by USB) keeps up to 20
       nodes' replies whole (W5): `NET * RB STATUS` to more than five nodes, whole lines, no `missing=`. The Node prints
       `OTA confirmed` after an update; `OTA confirm_failed` names a flash that dropped the write (U2, P2).
     - From 33.1, on the same boards: `NET * NET PING` with one node switched off names it in `NET all ... missing=`;
       a preset set by radio as fast as before, now that a command takes 80 ms; under firefly the light does not stay
       dipped and `RB EVENTS` shows `B`; `PARAM LIST` whole, no `refused_add`, free heap as before.
     - Step 23's rest on a board: the Analyzer's refused OTA mid-run. (Its two-answer check was run on 2026-11-05 and
       missed its gate: known-problems.md, D5.)
     - Gate: one update round on the desk boards; the field unchanged with the stored state; for W1 and P1, a full set of
       values sent to every node by radio reads back complete, or names what is missing.

34. [TODO] Calibration per node, as a tool (PC, then the desk, then a room).
   Item: NODE-022.
   Owner 2026-12-24: a stopgap. It is a centralized setup, not autonomous behavior, so conceptually a bit unclean; but the
   next setup needs it, to observe behavior that depends on near neighbors at all. So: build it only as far as the next
   setup needs, keep it in the tools and the stored params, and let no behavior rely on a table being there.

   - One command: measures who hears whom per pitch, writes the table, stores it, reads it back. Layout from a file.
   - Only the pitches a preset uses. b-rc5 needs one pitch (about 11 min), f-rc6 three. All seven take 80 min.
   - Faster reading: the time goes into asking each node by radio. Let a node keep its own peak per caller and send it
     once.
   - Tells what is wrong: a pair measured too few times, a neighbour with under 2 dB of margin, a node that needs a
     better spot. Today a node is only found by reading tables.
   - A short re-check (one call per node and pitch) that says which nodes moved since the calibration.
   - The rule: the owner leans toward strict (2026-12-24), which 0.9 of the quietest neighbour is. It leaves 0.9 dB; a
     lower factor hears neighbours more safely and lets more far calls in. The logged peaks allow trying this on the PC
     first. For the travelling call the simulation says the opposite (2026-12-24): every neighbour, two steps allowed,
     nothing further (docs/research/travelling-call.md). For the owner to decide, after the probe (its hearing
     numbers show what each rule would do in the room) and before the tool is built.
   - What replaces it, as research beside this step: a node that finds its own threshold. Tried on the tryout's data, a
     node told only its neighbour count heard 81-90 % of its neighbours (2-22 % of the far nodes). An untried idea: the
     node moves its threshold slowly until it hears calls about as often as it wants to, with no PC, layout or caller
     names. The calibrated field is then the reference to judge it against.
   - Gate: a fresh table for all nodes in under 30 min for a one-pitch preset, stored and read back; repeated an hour
     later within 2 dB; a moved node found by the re-check.

35. [TODO] The setup kit: a runbook for the next room (PC, then a dry run).
   Item: NODE-023, NODE-020.
   - One guide, in order: before leaving (spares, images, credentials), placing the nodes and the gateway, power, radio
     check, updates one node at a time, room baseline, calibration (34), preset, listening, fallback, takedown.
   - With the lessons in it: 12 V on for every check; gateway in the middle; R1 never with a QIO image; never all nodes at
     once by OTA; calibrate after the last node has its place; measure the current at full white.
   - The scripts it needs move from the bench branch to `tools/bench/` without this room's port and layout: as-left check,
     room baseline, night runner, restoring the tables (B3, B6, B7).
   - Gate: somebody sets up four nodes on another desk or in another room from the guide alone, and the gaps are fixed.

36. [RUNNING 2026-12-24, 36.1 in the simulation] A call that travels (PC, then the desk, then the basement).
   Item: BEH-014.
   - The tryout's field does the opposite: in b-rc5 a call gets about 8 answers within 2 s, nearly 80 % of the calls
     overlap another node's, and a typical chain holds all twelve nodes.
   - Wanted: one node calls, its neighbours pass it on once, and it does not come back at once. A node that answers once
     and then rests longer than the call needs to pass does that. The params exist (`behavior.chain_length`,
     `behavior.rest_ms`, `behavior.hold_off_pct`); whether they are enough is untried.
   - It rests on the calibration (34): one far node that hears the call lets it jump ahead.
   - First in the field simulation, on a line of 16 with the hearing measured in the probe.
   - 36.1 The simulation (PC). 2026-12-24: the params are enough. Chain length 2, start chance 100, no spread, rest 16 s:
     each node passes the call on once, in order; on a line of 16 it reaches the end in 74-84 % with every neighbour
     heard and 2 % of the calls missed, and in 15 % when one neighbour pair in ten is deaf. b-rc5's chains come out close to
     the logged ones. docs/research/travelling-call.md. Open: the probe's hearing in place of the assumed one.
     2026-12-24, later: a repeat rule tried in the simulator only (a node that hears nobody after its call calls once
     more): 45 -> 94 % reach the end at 5 % missed, no help for a deaf pair. Then into the firmware, off by default
     (`behavior.call_again`; decisions/2026-12-24-call-again-when-nobody-passes-it-on.md): host tests, no board yet.
   - 36.2 On the desk: the four params on a few nodes in a line, `behavior.call_again` 0 and 1. Not started.
   - Gate: in most chains started at one end the call reaches the other end in order, with one or two nodes sounding at a
     time, and a person who does not know the piece can point to where it is going.
   - If it does not travel in the room: the April setup needs something to show instead, chosen beforehand. Open, for the
     owner to decide after the probe: a firefly preset or a tryout preset (both ran in the tryout room), or groups (37)
     if they are ready by then.

40. [TODO] The behavior code split, nothing audible changed (PC, after 33.1, before 37 and 38).
   Item: BEH-017.
   - 37 and 38 both add rules to `ResonantBehavior`, which already holds four rule sets. After 33.1, so the pitch fix (X2)
     lands before its code moves.
   - Gate: no param, default or log line changed; the behavior suites pass with the same expectations; the field
     simulation prints the same before and after for the same seeds; CI green.

37. [TODO] Groups side by side (PC, then a room or the desk).
   Item: BEH-015, BEH-009 to BEH-012.
   - Owner 2026-12-24: explore it as an option. Off by default: the level counts only calls on the node's own pitch; the
     idle call waits only after its own pitch. Both together, since either alone leaves the other brake on.
   - The switch rule needs a quiet it can reach: 30 s never comes when idle calls run every 8 s.
   - First in the field simulation, with the tryout's three runs per preset as the baseline.
   - Gate: in g-rc6's setup the quieter group makes at least half as many calls per node as the busier one (it was a
     fifth to a third), and every chain still ends. A decision on the defaults of BEH-009 to BEH-012.

38. [TODO] Firefly: in and out of sync (PC, then the nodes).
   Item: BEH-016.
   - Owner 2026-12-24: it should drift in and out of sync, not end. `tryout-firefly-rc3` comes closest: together in 53 to
     59 % of the beats, longest stretches 66-126 s. What it lacks is a shape: the drift is chance.
   - Try: the coupling or the clock spread changing slowly by itself, so sync builds, holds and dissolves.
   - Gate: a listener hears both states and the change between them within a few minutes.

39. [TODO] Hardware for travel (owner's bench).
   Item: HW-006.
   - Current and voltage at the far end of the strand at full white, never measured in the room; then a cap for flashes.
   - Does any other board carry R1's flash type (known-problems.md, P2 and N9)? A check in the self-test or the roster.
   - Spares: at least one complete checked node, a mic, an amp, a buck converter.
   - Gate: numbers in a lab note, the spare in the roster.

Deferred, not in the plan to April:

20. [DEFERRED 2026-12-07] Echo room and Whispernet. (issue #84, closed) The echo room ran at the tryout as preset D; not the
    owner's focus (2026-12-24). Text: roadmap archive/roadmap-0-steps-2.md, step 20.
26. [DEFERRED 2026-12-07] Whisper corpus. (issue #92, closed) Text: same file, step 26. With it: the whisper replay's
   synthetic set run again on the host (from step 23; its source recording is the owner's, not in the repo).
27. [DEFERRED 2026-12-07] Whisper evaluation. (issue #93, closed) Text: same file, step 27.

## After the April setup, tentative (until 2026-12-24: "After the performance")

Carried over from the previous phase, where it stood after the performance; the tryout gave no reason to pull a block
forward. Each block becomes a step after April, in this order unless the setup shows otherwise. Step numbers up to 31
in it mean the previous phase's (the archive above). OUT-006, BEH-006 and PAR-009 (the sound layer's rest) join D2.

```text
A tuning pass                             DET-019 (the amp class sets the margin; a tuning pass after the soak),
                                          ANA-010 (SEQ settle against a 450 ms occurrence), the per-board threshold
                                          offset (read it from 15's and 18's matrix first, unproven-assumptions-
                                          audit.md).
C structure                               Review 2026-11-05 leftovers: docs/research/architecture-and-code-review-
                                          2026-11-05.md, each with its trigger (owner 2026-11-05). The spec chapter
                                          for the echo modes (D1-D5, D7, D9, D10, D12, D13), WhisperGate out of
                                          src/behavior/, D11's dead DetectorReport fields: after 20.4 (an interim
                                          line in myspec.md 7.3 until then). The lockstep and the canceller (M2, L5,
                                          L6, L7): when whisper.aec goes on by default. The structural cuts (Part 3
                                          items 1, 3, 5: the echo shell split into owners, the renderers out of
                                          I2sToneOutput, one pending-inspection helper, one own-emit suppression;
                                          Behavior's getters went to step 40): after the tryout, as their own
                                          step. M4 (AmpExperimental's contrast scale): into 20.5. L1-L4, L8-L12,
                                          L14, L16: with whichever batch touches their file.
                                          Older review leftovers: the replay binds the medium limits itself (A10);
                                          FreqBandStream and ScalarTransientDetector outside namespace detection
                                          (with step 9); the 300000 "never fires" Strong threshold (no disabled
                                          class).
                                          From the drift analysis of 2026-12-26, not scheduled (roadmap-node.md):
                                          NODE-024 one board shell for the modes, NODE-025 src/app split into platform
                                          and app, NODE-026 the bench tools sorted (may ride with 35).
D2 detection after the sound layer        DET-014 the tonality inspector (roadmap-detection.md), BEH-007
                                          (roadmap-behavior.md), min_island_count (scalar-detector-extensions.md's
                                          parked idea; with OUT-006 or a lower band), polyphony
                                          (docs/research/polyphony.md, E003 phase 1).
E small cleanup                           DET-016 (the verdict boundary rule, step 8's Part B), DET-018,
                                          DET-003..006 and ANA-001 (detection / analyzer follow-ups, or when 9
                                          touches the code), BEH-001, BEH-002, OUT-001 (small visibility items; fold
                                          into NODE-001).
F seams                                   OutputProfile / ResonantProgram: OUT-004 with PAR-008 (output params),
                                          NODE-005 (CommandRouter): the Node split (11i) left the seams.
                                          BehaviorRuntime / BehaviorHost: BEH-003 / BEH-004; BEH-008 may bring the
                                          input struct first.
G platform                                Off Arduino, onto ESP-IDF: decisions/2026-10-30-platform-off-arduino.md
                                          (owner 2026-10-30), a USB flash of every board when it comes; until then
                                          new code stays off Arduino where that costs nothing. With it: NODE-019
                                          (sample-clock backsteps; known, no effect seen), P2b, D21 (audio source
                                          stall vs overflow counters; AudioSourceI2S has no regression test),
                                          NODE-006's open part.
H VEKTOR                                  VEK-*; replaces NET (decisions/2026-10-25-vektor-replaces-net.md);
                                          docs/research/vektor-lessons-from-11a.md. After G, so the radio is not
                                          built twice.
I second mic per node                     docs/research/second-mic-diversity.md. Owner 2026-10-30: at the end
                                          (diversity against room nulls; a desk test first when it comes).

Only with a trigger:
Detector family as a build flag           step 9 (Phases 5d, 6): waits for a second detector family. Done before it
                                          (2026-11-01, owner): each mode's image built from its own sources (the
                                          echo shell and EchoInspection.cpp only in the echo builds, the band bank
                                          not in them); the family itself stays one (ScalarTransient).
Params                                    PAR-014 config separate (when config grows), PAR-017 ParamRegistry as its
                                          own repo (a second consumer).
ANA-002                                   multi-occurrence patterns (a pattern stage after BEH-007).
FreeRTOS audio task                       only if the loop budget runs out (BEH-009's bins, VEKTOR's radio);
                                          docs/research/freertos-tasks.md.
```

## Notes

```text
Each step carries its gate, plan, progress lines and gate results (dated, bench sessions cited); a pass doc only
when a step is too big for that.
What an item is belongs in its domain roadmap, why a fork was taken in docs/decisions/.
Every step points at a roadmap ID or research note; an item executed through docs/refactors/ points on to its
pass doc.
Update the order here when a step's gate closes, fold the step to its Result line with its full text in the phase
archive, and move the items it finished to the roadmap archive (README, Procedure); don't let two steps both read [NEXT] unless they are marked as
parallel.
```

## Status log

Status update 2026-12-24: phase opened by the owner on the draft of the same day; the tryout phase archived (nine steps
closed, 20, 26 and 27 deferred, 23's rest in 33). Next: 32; 36.1, the travelling call, runs in the simulation beside it.
Status update 2026-12-26: 32 done, the tags still open. Next: 33.
Status update 2026-12-26, later: 33 split into 33.1 (PC) and 33.2 (desk); 40, the behavior split, added before 37; what to
show if the call does not travel put to the owner in 36. Issues of closed and deferred steps closed; a deferred step that
starts again reopens its issue.
