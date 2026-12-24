# After the tryout: the plan for the next phase

Status: taken by the owner on 2026-12-24.
Became: docs/roadmaps/roadmap-0-steps.md, steps 32-39, which holds the current text; the plan below is as it was taken.
Purpose: what the tryout showed, turned into proposed steps, and what to do with the old open ones.
Sources: docs/lab/2026-12-21-tryout.md, docs/lab/2026-12-21-radio-firmware-power.md,
docs/research/drift-review-2026-12-20.md (its labels O1, B2, X2, ... are used below), issue #104.

## Proposed goal

**The field can be set up in an unknown room in a day, and sounds as intended there.** The tryout proved the field in
one room, after nine days of measuring in it. The next room will not give nine days.

What should be observed there (owner 2026-12-24): a call that travels from neighbour to neighbour. The visitors'
reactions ask for the same: "a clearer pattern should be observable".

Three things stand between here and there:

1. **The calibration per node.** It is what made neighbours stand out from the rest of the room, and it belongs to the
   room: new room, new tables. Today it is a set of scripts with this room's layout built in, about 80 min for twelve
   nodes, and leaves the quietest neighbour about 1 dB of margin.
2. **The setup lives in heads and session folders.** Stored state, tools and lessons are spread over the bench branch.
3. **Groups do not live side by side.** The busy one sends the others to rest.

## The next setup: April 2027 (owner 2026-12-24, an aim)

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
radio commands 8-11.5 m from the gateway; in the corridor the ends are 20 m from the middle.

```text
January     32 and 33; the probe in both rooms; the room chosen; the batch of four decided, parts ordered
February    34, the calibration tool; 36 in the simulation, 37 as an option there; power and radio for the
            chosen room (39)
March       the four boards built and checked; 35, the guide, tried in a dry run
April       the setup: baseline, calibration, then the behavior
```

## Proposed steps, in order

Numbers are proposals; an item gets its roadmap ID when the owner takes the step.

### 32. Close the tryout (PC, docs)

- The old steps closed or moved as in the table below; statuses brought up to date (A1-A7, O4).
- One place that names the current presets and the stored state (P2, P3).
- The final state tagged (issue #104): node firmware, bench data, Jingle.
- A lighter rule for bench sessions (O3): notes with a firmware line, one topic per session, no backfill.
- Gate: no step in the steps file has a date in the past; the lab notes accepted by the owner.

### 33. Firmware fixes from the tryout (PC, then one update round)

- X2, the double pitch move (owner 2026-12-20: a bug). X1, the light that can stay dipped under firefly.
- O1: firefly beats logged as their own kind, so the timeline reads them right.
- A1: three param slots left, and a full registry must be loud.
- B2: `otaserve.py` must not offer an unchecked image to every board.
- Gate: host tests for each; one update round on the desk boards; the field unchanged with the stored state.

### 34. Calibration per node, as a tool (PC, then the desk, then a room)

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
  first.
- What replaces it, as research beside this step: a node that finds its own threshold. Tried on the tryout's data, a
  node told only its neighbour count heard 81-90 % of its neighbours (2-22 % of the far nodes). An untried idea: the
  node moves its threshold slowly until it hears calls about as often as it wants to, with no PC, layout or caller
  names. The calibrated field is then the reference to judge it against.
- Gate: a fresh table for all nodes in under 30 min for a one-pitch preset, stored and read back; repeated an hour
  later within 2 dB; a moved node found by the re-check.

### 35. The setup kit: a runbook for the next room (PC, then a dry run)

- One guide, in order: before leaving (spares, images, credentials), placing the nodes and the gateway, power, radio
  check, updates one node at a time, room baseline, calibration (34), preset, listening, fallback, takedown.
- With the lessons in it: 12 V on for every check; gateway in the middle; R1 only with DIO images; never all nodes at
  once by OTA; calibrate after the last node has its place; measure the current at full white.
- The scripts it needs move from the bench branch to `tools/bench/` without this room's port and layout: as-left check,
  room baseline, night runner, restoring the tables (B3, B6, B7).
- Gate: somebody sets up four nodes on another desk or in another room from the guide alone, and the gaps are fixed.

### 36. A call that travels (PC, then the desk, then the basement)

- The tryout's field does the opposite: in b-rc5 a call gets about 8 answers within 2 s, nearly 80 % of the calls
  overlap another node's, and a typical chain holds all twelve nodes.
- Wanted: one node calls, its neighbours pass it on once, and it does not come back at once. A node that answers once
  and then rests longer than the call needs to pass does that. The params exist (`behavior.chain_length`,
  `behavior.rest_ms`, `behavior.hold_off_pct`); whether they are enough is untried.
- It rests on the calibration (34): one far node that hears the call lets it jump ahead.
- First in the field simulation, on a line of 16 with the hearing measured in the probe.
- Gate: in most chains started at one end the call reaches the other end in order, with one or two nodes sounding at a
  time, and a person who does not know the piece can point to where it is going.

### 37. Groups side by side (PC, then a room or the desk)

- Owner 2026-12-24: explore it as an option. Off by default: the level counts only calls on the node's own pitch; the
  idle call waits only after its own pitch. Both together, since either alone leaves the other brake on.
- The switch rule needs a quiet it can reach: 30 s never comes when idle calls run every 8 s.
- First in the field simulation, with the tryout's three runs per preset as the baseline.
- Gate: in g-rc6's setup the quieter group makes at least half as many calls per node as the busier one (it was a
  fifth to a third), and every chain still ends. A decision on the defaults of BEH-009 to BEH-012.

### 38. Firefly: in and out of sync (PC, then the nodes)

- Owner 2026-12-24: it should drift in and out of sync, not end. `tryout-firefly-rc3` comes closest: together in 53 to
  59 % of the beats, longest stretches 66-126 s. What it lacks is a shape: the drift is chance.
- Try: the coupling or the clock spread changing slowly by itself, so sync builds, holds and dissolves.
- Gate: a listener hears both states and the change between them within a few minutes.

### 39. Hardware for travel (owner's bench)

- Current and voltage at the far end of the strand at full white, never measured in the room; then a cap for flashes.
- Does any other board carry R1's flash type? A check in the self-test or the roster.
- Spares: at least one complete checked node, a mic, an amp, a buck converter.
- Gate: numbers in a lab note, the spare in the roster.

The order follows the April plan above. If time runs short, 38 is dropped first, then 37; 34, 35 and 36 stay.

## The old open steps

| Step | Proposal | Why |
|---|---|---|
| 13 Margin on the desk | close; 13.1 (speaker or mic) to 39 | the room replaced the desk as the reference |
| 15 Understand the room | close | who hears whom, reach, floor and echo measured in the room; 10-30 cm and a breadboard node were not |
| 18 The field with all nodes | close after the owner's word on the defaults | bands per node ran in the room; the open defaults go to 37 |
| 20, 26, 27 Echo, Whispernet, whisper corpus | keep deferred; the echo part partly done | the echo room ran in public as preset D ("very funny"), but is not the owner's focus (2026-12-24) |
| 21 Build the nodes | close | twelve boards on 12 V in cases, more than the ten planned |
| 23 Review fixes | keep the board parts, into 33's update round | a failed OTA during a replay is still untested |
| 24 Sound layer | close; what is left to OUT-006 | the trill ran as the tryout's call |
| 25 The tryout | close | public on 12-12 and 12-13 |
| 28 The light | close after the owner's word | ran on all twelve; the 5 V rail at its cap goes to 39 |
| 29 The floors | shrink to one line in 35 (rebase once the room is quiet) | the nodes' floors lay within a few dB of each other, and detection has no adaptive floor |
| 30 The tryout's minimum | close, with the tag from issue #104 | done, except the `fallback-tryout` tag |

Closed on 2026-12-24 with the gates' open parts named: `docs/roadmaps/roadmap archive/roadmap-0-steps-2.md`.

## Not proposed now

Off Arduino, VEKTOR, the second mic, tonality and polyphony stay where they are in the steps file, "After the
performance". The tryout gave no new reason to pull one forward. The Jingle mode works but lives on
`claude/vigilant-thompson-er71qo` and stays a side project there (owner 2026-12-24).

## For the owner to decide

1. Hall or corridor, after the probe. When is the basement free for it, and is there power in both rooms?
2. Four more boards: yes or no, by the end of January.
3. Does the draft become the phase? Then the steps go into the steps file and the choices below get their decision
   files.

Answered by the owner on 2026-12-24: observe a travelling call; lean toward a strict calibration (few far nodes, some
neighbours missed); groups that ignore each other as an option to explore; firefly in and out of sync; calibration a
stopgap; Jingle a side project; the echo room not the focus.
