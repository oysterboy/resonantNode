# Firefly sync: a Node that advances its clock when it hears a neighbour, instead of answering

```text
Status:  promoted (2026-12-20: built and run in the room)
Became:  BEH-013 (roadmap archive/roadmap-changelog.md), decisions/2026-12-19-firefly-a-behavior-in-the-node.md,
         step 31 (closed 2026-12-20)
Lab:     bench/sessions/2026-12-11-room-reach (neighbours heard 100 %, three or more steps 2-12 % with the onset
         per listener); docs/lab/experiments/E003_simultaneous_answers.md (chords); tools/sim/firefly.py (desk
         model); bench/sessions/2026-12-19-cr-new-detection (the room: firefly_* logs)
```

The room, 2026-12-19 (added 2026-12-20; the text below is the note as it stood before the build): with the firmware
defaults all twelve locked within 8 s and held unison about 35 s, then the beats scattered and the field never fell
silent (longest silence 2.0 s in 3.4 min). The coupling threshold held (+-2 % spread needs about 30 % coupling); the
excited clock (join wake, K 3, dark 15 s) did not end the chains as the desk model said it would. Owner: "goes to sync
really fast, then loses sync and drifts ... also doesn't stop"; wish: build to sync, then stop, or drift and resync.
Details and presets: the archived step 31 (roadmap archive/roadmap-0-steps-2.md).

The nights 2026-12-19/20 and 12-20/21, 40 min per run (added 2026-12-26; `tools/bench/fireflysync.py`,
docs/lab/2026-12-21-tryout.md, "Preset logs"):

- The share of beats in which every awake node falls within 256 ms follows the clock spread and the coupling:
  `tryout-firefly-rc3` (spread 1 %, coupling 40 %) 53-59 % in three runs, `-rc2` (2 %, 30 %) 22 %, `-r-rc1` (2 %, 30 %,
  random wake) 8-10 % in three runs. No run fell silent for longer than one period in 40 min.
- The model was right about the coupling threshold and about spread as what pulls unison apart; it was wrong that the
  excited clock ends every chain.
- The short call in the room (Part 1 and 2 of the plan below, run 2026-12-19; bench
  `sessions/2026-12-18-short-call/notes.md`): S4flat reaches 73 / 22 / 7 % of the nodes one, two and three or more
  steps away, 83 / 25 / 9 % with the minimums at 30 ms; with the swell 15 / 0 / 0 %. The onset falls 54 ms (median)
  after the call's arrival one step away, 158 ms for the long call.
- What follows is BEH-016: a drift in and out of sync with a shape of its own.

Research only (owner 2026-12-18, reading Strogatz's *Sync*: "given we have more discerning detection now, model a sync
behavior; use its main findings re fireflies; no code, just the applicable concept"). The code as it stands is
6f4775c. At the time of writing nothing here was a step, a roadmap item or a decision, and nothing was measured.

## What the fireflies teach (Strogatz, *Sync*, chapters 1-2)

1. **No leader.** In the mangrove swarms of Southeast Asia (Buck's observations of *Pteroptyx*), thousands of males
   flash in unison and no individual sets the beat. Each firefly is a self-sustained oscillator with a period of
   about 1 s. Seeing a neighbour flash shifts its own cycle, and unison emerges from that local rule.
2. **The phase response curve is the whole rule.** How much a flash shifts you depends on where you are in your own
   cycle. Just after you flashed, it barely moves you. Late in the cycle, it pulls you forward a lot. Species differ
   here: *P. cribellata* can only advance, so it ends up flashing a little behind its neighbours. *P. malaccae* can
   advance or delay, so it locks with about zero lag and even entrains to an artificial light that blinks at a
   slightly different rate. It does that by shifting its clock, not by reacting to each flash.
3. **Peskin, then Mirollo and Strogatz (1990).** Model each oscillator as a charge that rises towards a threshold,
   fires, and resets. When it hears a pulse, its charge jumps by a fixed amount ε. If the charge rises along a
   concave (leaky) curve, identical oscillators all coupled to each other reach unison from almost every start. Two
   things make this work:
   - **Concavity.** With a leaky curve, the same pulse advances a node that is late in its cycle more than one that
     is early. That asymmetry pulls the leaders and the laggards together. With a straight charge curve nothing
     converges.
   - **Absorption.** If one node's pulse pushes another over its threshold, they fire together, and from then on they
     stay together. The number of separate groups can only go down.
4. **Non-identical oscillators (Winfree, Kuramoto).** Real fireflies differ in natural period. Sync then becomes a
   phase transition, like freezing. Below a critical coupling the population stays incoherent. Above it, a locked
   core forms and grows, and the most deviant individuals keep drifting at its edges. Near the threshold the sync is
   partial and flickers.
5. **Local coupling makes waves.** When each individual sees only its neighbours, order spreads as patches and
   travelling waves before it becomes global unison, if it gets there at all.

From the firefly literature, not from *Sync* as far as this note knows (Copeland and Moiseff's studies, and Lynn
Faust's observations in the Great Smoky Mountains; attribution corrected 2026-12-18, to be revisited if the owner
finds it in the book): the Smoky Mountains species *Photinus carolinus* shows a second layer. It flashes in
synchronous bursts of several flashes, then the whole swarm goes dark for several seconds, and the next burst starts
together again.

## Why the detection now makes this applicable

- **Neighbour-only hearing.** With the onset per listener (decisions/2026-12-18-onset-per-pitch.md), neighbours are
  heard every time and nodes three or more steps away in 2-12 % of trains. That is a clean local graph, the regime of
  point 5. Mirollo-Strogatz needs every pulse delivered: a lost pulse acts as noise against convergence.
- **Pitch per verdict.** A node knows which pitch fired, so it can couple only within its pitch group. That gives
  several independent choruses in one room, each in sync, like two firefly species in one tree that don't entrain
  each other. Coupling in pitch as well is the Winfree-Kuramoto picture in the frequency domain, and the existing
  glide plus scatter (decisions/2026-11-05-short-glide-signal.md) already is that.
- **Train start time.** The inspected occurrence carries `startMs` and `durationMs`
  (`src/detection/inspection/InspectorTypes.h`). A listener can therefore know when the neighbour's train started,
  not only when its own verdict arrived. That makes the *malaccae* solution possible. Checked 2026-12-18: the
  verdict carries it ("Checked in the code" below).

## The concept: from answering to advancing

Today a heard train triggers an answer after a wait and a jitter, drawn with the level automaton's chance (BEH-008).
In the sync model, a heard train shifts the listener's clock.

```text
state      phase φ in [0,1) per node, own period T_i (a period T plus a small per-node spread)
free run   φ rises with time; at φ = 1 the node emits its train and φ := 0
hearing    a valid train from my pitch group: φ := φ + Δ(φ)
           Δ(φ) = 0 in the refractory part (just emitted), growing towards late phase (the concave curve)
           if φ reaches 1: don't emit now; shift the clock so that my next emission lands on the heard train's
           next beat (lag compensation from the heard train's start)
deafness   own-emit suppression is the absorption window: nodes emitting together cannot hear each other, so once
           together they stay together
```

| Value | Firefly source | Role |
|---|---|---|
| Period T (well above train + suppression tail + refractory, e.g. 2-4 s) | the intrinsic flash period | the room's tempo |
| Period spread across nodes | Winfree-Kuramoto heterogeneity | against the coupling: unison, flickering, or drifters |
| Coupling ε and the curve's concavity | Mirollo-Strogatz | how fast it converges |
| Lag compensation, 0..1 | *cribellata* against *malaccae* | 1 = unison; partial = a wave that ripples through the room |
| Burst length N, dark time | *P. carolinus* | the swell-and-rest arc |

### The latency is the crux

A firefly reacts within a few percent of its period. A Node reaches its verdict only after the inspection window is
complete, after a train of up to about 450 ms (decisions/2026-10-29-max-duration-450-for-chords.md). If it emitted
as soon as the threshold is crossed, it would land half a second behind. On a line of neighbour-only hearers that
settles as a travelling wave, not unison. Compensating from the heard train's start removes the lag, as *malaccae*
does. Compensating partly was expected to set the wave's speed; the desk model below found incoherence instead, and
only full compensation syncs today's call.

### Burst and rest

The arc maps onto what exists. A node counts its own beats, rests after N, then goes dark. Nodes that were in sync end
their bursts together and restart together. Rest jitter scatters them, and the next burst pulls them back. That gives
the owner's arc (scattered, converging, unison, dark; field-activity-response.md, "Direction") from one mechanism.

One trap: a node in unison hears nothing, because it is deaf while it emits
(decisions/2026-10-09-own-emit-suppression-whole-chirp.md). So the level automaton can't count heard trains once a
chorus is locked. Its +1 per own emission still works as a beat counter.

## What carries over and what changes

- **Keeps its meaning:** the refractory (Peskin's insensitive early phase), the own-emit suppression (the absorption
  window), the glide and the scatter (frequency sync), the pitch groups.
- **Changes meaning:** the idle call is no longer needed, because free-running oscillators always call. A lone node
  can be the "isolated firefly" that flashes at an irregular, long period until it hears someone. Chords become the
  goal, not a problem: E003's chord count turns into the sync measure.
- **Boundaries (myspec.md):** all of this is Behavior. Detection still only produces facts (the verdict, the train's
  start, its pitch). The phase oscillator would be a rule set beside the level automaton, and it tunes no detection
  (the 2026-10-22 pacing decision rules that out).

## Open questions before any code

- **Does a unison chord still read as valid?** Step 14 found one verdict per chord, for answers about 250 ms apart.
  A chord within tens of milliseconds has not been measured (polyphony.md).
- **Pulses with delay.** In the theory that followed Mirollo-Strogatz, excitatory pulses that arrive late can settle
  into anti-phase rather than unison. The lag compensation is what protects against that. A desk run in `tools/sim/`
  on the room's hearing graph should show unison against waves first.
- **Coupling against period spread** decides whether the room locks fully or flickers near the threshold. That is
  an aesthetic choice, like the random against the one-bin scatter in field-activity-response.md.

## Desk model (tools/sim/firefly.py, 2026-12-18)

The owner asked for a desk run before any firmware, and added (2026-12-18): "consider: simplify the detector and / or
parts of the previous behavior if that helps". The model is its own script, not a variant of fieldramp.py: the
answer model and the clock share little.

What it takes from the Node: a 375 ms call (the stored grain15 call); deafness for the own call plus 60 ms; heard
trains that overlap at a listener merge into one occurrence, valid only up to 450 ms
(`detection.scalar_max_duration_ms`); the verdict 20 ms after the occurrence ends, so the lag from the heard train's
start is about 400 ms. Hearing by distance in steps: 1 step 98 %, 2 steps 50 % (a guess), 3+ steps 7 %. Twelve nodes
on a 3 x 4 grid, on a line, or all hearing all. Period 2 s, eps 0.15, concavity b 3, refractory 400 ms after the
call, period spread +-2 % unless a table says otherwise. Ten minutes per run, three seeds per cell, the median per
cell. r is Kuramoto's order parameter over the second half (1 = unison; about 0.3 for twelve incoherent nodes);
round spread is how far apart one beat's calls land, printed only where r >= 0.8.

```text
python tools/sim/firefly.py --sweep lag                  # the tables below; --layout and --train-ms apply
python tools/sim/firefly.py --sweep train [--layout line]
python tools/sim/firefly.py --sweep spread
python tools/sim/firefly.py --sweep groups
python tools/sim/firefly.py --sweep burst --burst 6 [--train-ms 165] [--wake]
```

### Lag compensation: only full compensation syncs today's call

| Layout | Lag comp | r, 375 ms call | Locked (seeds), 375 ms | r, 165 ms call | Locked (seeds, median), 165 ms |
|---|---|---|---|---|---|
| all | 0 | 0.33 | 0/3 | 0.96 | 3/3, 16 s |
| all | 0.5 | 0.38 | 1/3 | 0.91 | 3/3, 5 s |
| all | 1 | 0.94 | 2/3 | 0.99 | 3/3, 5 s |
| grid | 0 | 0.21 | 0/3 | 0.53 | 1/3 |
| grid | 0.5 | 0.21 | 0/3 | 0.79 | 3/3, 10 s |
| grid | 1 | 0.40 | 2/3 | 0.98 | 3/3, 7 s |
| line | 0 | 0.29 | 0/3 | 0.45 | 0/3 |
| line | 0.5 | 0.28 | 0/3 | 0.64 | 2/3 |
| line | 1 | 0.88 | 3/3 | 0.93 | 3/3, 25 s |

- The lag is a fifth of the period with today's call, and an uncompensated pulse that late never syncs, in any
  layout: the delayed-excitation trap the note predicted. Back-dating the pulse to the heard train's start
  (*malaccae*) is required, not optional.
- No travelling wave appeared: partial compensation gives incoherence (r ~ 0.3), not a ripple; the slope on the line
  stays at 6-26 ms per step. The "wave as an aesthetic option" in the note is not supported by the model.

### The call length is the lever (the owner's "simplify the detector")

| Call | Max occurrence | r (grid) | Round spread (grid) | Locked (grid) | r (line) | Round spread (line) |
|---|---|---|---|---|---|---|
| 375 ms | 450 ms | 0.40 | - | 2/3, 212 s | 0.88 | 485 ms |
| 375 ms | no limit | 0.93 | 440 ms | 3/3, 44 s | 0.90 | 500 ms |
| 165 ms | 450 ms | 0.98 | 225 ms | 3/3, 7 s | 0.93 | 270 ms |
| 80 ms | 450 ms | 0.99 | 150 ms | 3/3, 7 s | 0.92 | 185 ms |

- **The deafness sets the floor.** Two nodes within one call plus the 60 ms tail of each other cannot hear each
  other, so nothing pulls them closer: the round spread settles at about call + 60 ms (440 for 375, 225 for 165, 150
  for 80). With today's call the room's unison is a smear of about half a second, not a flash.
- **The 450 ms limit hurts a long call.** With 375 ms calls, two neighbours more than 75 ms apart merge into an
  occurrence over 450 ms, which is rejected: the near-locked state loses its correcting pulses (202 rejected per
  minute on the grid). Lifting the limit takes the grid from 2/3 locked in 212 s to 3/3 in 44 s.
- **A short call removes both problems at once**: a 165 ms call locks the grid in about 7 s at r 0.98. That was the
  hop train's length before the trill (fieldramp.py's TRAIN_MS). So the simplification the model points to is a
  short sync call (or the detector accepting a chord), not a change to the detector's facts.

### Period spread against coupling

On the grid, with identical clocks (spread 0) and eps 0.15-0.3, the field reaches exact unison (r 1.00, spread 0 ms;
one seed of three at eps 0.3 stays at r 0.84). At +-2 % it needs eps 0.3 (r 0.76); at +-5 % and +-10 % nothing locks
(r 0.23-0.32) at any eps tried. The ESP32 clocks are near identical, so the spread would be a deliberate value: the
Winfree-Kuramoto threshold sits between 2 and 5 % for this hearing graph and call.

### Pitch groups

Two groups (node i in group i % 2), coupled only within a group, with the other group's trains still merging into
occurrences at the detector: on the grid both groups lock in every seed (r 0.79, against 0.40 with one group); all
hearing all, r falls to 0.42 (the other group's trains collide with every pulse). Halving the density helps the
grid more than the crosstalk hurts it.

### Burst and rest: not solved

Bursts of 6 beats, then 8 s dark plus a jitter, need the bursts themselves to line up, or someone is always calling
and the chain never ends (the 30 s settling mark, decisions/2026-10-31-chains-end-replaces-time-to-quiet.md):

- With today's call, the longest chain ran 513-600 s in every layout.
- With a 165 ms call and no dark jitter: all hearing all, 93 of 93 chains ended (longest 14 s); grid 78 of 79. Any
  jitter (1-3 s) or the line layout brings back chains of several minutes.
- "Wake on hearing" (a node in the dark joins a burst it hears after 4 s, *P. carolinus*) makes it worse: nodes wake
  each other in turn and the field never falls silent.

The reason: a free-running clock excites itself. The level automaton ends every chain because an answer needs a
stimulus. A sync node keeps calling with or without one. The arc needs a field-wide end, and no per-node count gives
one unless the bursts are already in step.

### What the model says, in short

1. Lag compensation from the heard train's start is required. Check first whether the verdict that reaches Behavior
   carries the occurrence's start.
2. A short sync call (about 165 ms, or shorter) is the simplification that helps most: lock in seconds, a tight
   unison, no chord rejected. Today's 375 ms call gives a half-second smear and slow, fragile locking.
3. The clocks should stay within about +-2 % of each other, coupling eps about 0.15-0.3.
4. The ending is open. The answer machinery (wait, jitter, idle call) can go, but something must still end the
   chorus for the whole field. Next idea to model: the clock runs only while it is excited (heard a train within the
   last few periods, the level automaton's decay), so a locked chorus that the burst counter stops cannot restart
   itself. -> modelled below, "The excited clock".
5. Whether a unison chord within ~200 ms reads as one valid verdict on the bench is still unmeasured (polyphony.md).

## The excited clock (desk model, 2026-12-18)

The owner asked to model the ending above with a 165 ms call. The rule (`--excited K`):

```text
asleep   the clock stands; after 15-25 s asleep (and no train heard) the node makes an idle call and its clock
         starts with that call
woken    a valid train heard while asleep starts the clock: at the heard train's beat (join) or at a random
         phase (random)
awake    the clock runs and couples as before; every heard train keeps it running K periods past that train;
         its own calls do not
falls    the clock stops K periods after the last heard train; the node is dark for D (heard trains ignored),
asleep   then asleep again
```

The ending comes from the deafness that limited the tightness above: nodes in unison cannot hear each other, so
nothing keeps them excited, and K periods after the last train each one heard, the chorus stops. Sync ends itself.

`python tools/sim/firefly.py --sweep excited --train-ms 165 --lock-ms 300 [--wake-phase random]`; twelve nodes, ten
minutes, three seeds, period 2 s +- 2 %, eps 0.15. A chain ends after a 3 s silence; "unison" is a round that holds
every node of the chain within 300 ms. Selected rows (the full sweep has K 2-4 and dark 5, 10, 15 s):

| Layout | K | Dark D | Wake | Ended within 30 s | Longest | Length median | Reach unison |
|---|---|---|---|---|---|---|---|
| all | 3 | 5 s | join | 0 of 3 | 585 s | - | - |
| all | 3 | 10 s | join | 67 of 67 | 12.0 s | 12.0 s | 100 % |
| all | 3 | 15 s | random | 45 of 50 | 50.1 s | 15.7 s | 100 % |
| grid | 2 | 15 s | join | 75 of 75 | 13.9 s | 7.7 s | 24 % |
| grid | 3 | 5 s | join | 1 of 4 | 584 s | 570 s | - |
| grid | 3 | 15 s | join | 62 of 62 | 29.6 s | 13.6 s | 89 % |
| grid | 3 | 15 s | random | 47 of 50 | 41.4 s | 18.9 s | 100 % |
| grid | 4 | 15 s | join | 20 of 23 | 551 s | 19.2 s | 100 % |
| line | 2 | 15 s | join | 68 of 68 | 29.3 s | 10.2 s | 0 % |
| line | 3 | 15 s | join | 52 of 57 | 42.8 s | 16.0 s | 18 % |
| line | 4 | 15 s | join | 21 of 31 | 294 s | 22.4 s | 71 % |

- **The dark must outlast the awake tail.** With D (5 s) shorter than K periods (6 s at K 3), the chorus relays: a
  subgroup falls asleep, rests, and is woken by nodes still running, and the chain never ends (584 s, the whole
  run). With D at 10-15 s the room and the grid end every chain, or nearly every one. The rule: D clearly longer
  than K x T. That is the level automaton's slow attack, fast release, in clock terms.
- **K trades ending against unison.** K 2 ends every chain but rarely reaches unison on the grid (24 %): the clocks
  stop before they converge. K 3 reaches unison in 89-100 % and still ends (grid, D 15 s: longest 29.6 s, at the
  edge of the 30 s mark). K 4 brings back the relay on the grid and the line.
- **The arc.** A grid chain with the random wake (seed 1), rounds as nodes / spread: 11 / 1765 ms, 6 / 255,
  12 / 95, 12 / 145, 11 / 210, then 2, 2, 2 and silence: scattered calls, convergence in two beats, three beats of
  unison, then the chorus falls apart. With the join wake the scattered start is skipped (3 / 80, 10 / 140,
  12 / 200, 12 / 260, 5, 3, 2): unison from the second beat. The unison drifts wider each beat (95 -> 145 -> 210 ms)
  because deaf nodes no longer correct their +-2 % clocks, and the drift is what ends it: nodes drop out one by one,
  a fade-out, not a cut. The owner's "conversation that leads to chorus, then scatter" (field-activity-response.md,
  "Direction") appears without a rule written for it, provided the wake is random.
- **The join wake gives the field instant unison**; the random wake gives the arc but runs longer (median 18.9
  against 13.6 s on the grid) and lets a few chains pass 30 s (47 of 50).
- **The line does not settle.** On a line of neighbour-only hearers the wake ripples from node to node; unison
  across all twelve is rare (0-18 % at K 2-3) and chains pass 30 s at K 3. If the room's hearing is closer to a line
  than to a grid, the excited clock alone is not enough there.
- **Chains per hour** came out at 100-170: that is the idle call (15-25 s after falling asleep, on every node), not
  the clock. The idle timing is its own value, as decisions/2026-10-31-chains-end-replaces-time-to-quiet.md says.

What this adds to "What the model says":

6. With a 165 ms call, the excited clock ends the chorus on the grid and the room: K 3 periods, a dark of 15 s,
   the random wake for the arc or the join wake for a quick unison. Three values replace the answer machinery and
   the level automaton's rest: K, D and the wake rule. The ending is a fade by drift, and the clock spread (+-2 %)
   is what makes it a fade.
7. Open: the line; whether the 30 s mark should hold for a sync chain (the grid's longest is at 29.6 s; answered
   2026-12-18: no, "Targets" below); the idle
   timing; and, as before, the train's start in the verdict and a unison chord on the bench.

## Checked in the code and the lab data (2026-12-18)

**The verdict carries the heard train's start.** `makeVerdict` (`src/detection/inspection/VerdictProjection.cpp`)
copies the occurrence's `startMs` into `OccurrenceVerdict::primaryStartMs`, next to `primaryHeardAtMs` (the release)
and `primaryDurationMs`, and Behavior receives the whole verdict (`ResonantBehavior::handleOccurrenceVerdict`). Today
Behavior reads the start only as a fallback. What the start is:

- the sample time of the onset crossing: the first audio packet whose level passes the listener's onset
  (`ScalarTransientDetector::updateOnsetStage`; the occurrence's start from the packet's `timeMs` in
  `ScalarTransientOccurrence.cpp`);
- on the same clock as Behavior's `now` (`src/app/TimeBase.h`: sample ms and `nowMs()` are one axis), so
  `now - primaryStartMs` is the lag the model compensates, with no conversion;
- for a chord, the first voice's onset, because overlapping trains merge into one occurrence. For sync that is the
  right beat to join.

Not known: how far the onset crossing falls behind the call's first sound. It depends on the call's rise (the
grain15 call starts from a taper) and on each listener's own onset value, so it differs per listener and per
distance. A fixed offset only shifts where the room locks. What matters is how much it varies, and nothing has
measured that yet: the gap between the sender's emit line and the listener's `onset_at=` (RB level) over many
calls would.

**A near-unison chord reads as one valid train, with a short call.** Lab E003, phase 2 (step 14, host chord mix and
one bench cell, the hop train of that time): offsets of 0-30 ms passed 228 / 240 pairs and 98 / 108 trios; every
pair with 6 dB or more between the voices passed; one occurrence per chord at every offset. With the limit at 450
ms (decisions/2026-10-29-max-duration-450-for-chords.md), two voices up to 220 ms apart read as one valid train and
from 230 ms as two. A 165 ms sync call, whose locked spread in the model is 150-225 ms, therefore falls inside what
the detector accepts as one train. Today's 375 ms call does not: two voices more than 75 ms apart make a sound
longer than 450 ms, which is dropped, as in the model. Two limits: E003 measured the rise call with the shape check,
not a trill-only call without it, and in a locked chorus the voices are deaf to each other anyway. The chord matters
for listeners outside the chorus (a node being woken, a node in another group).

Still open: the room's hearing graph (a line, a grid, or between them), which decides whether the excited clock
settles. -> modelled below, "On the room's measured hearing".

## On the room's measured hearing (desk model, 2026-12-18)

The room is neither the model's grid nor its line. `bench/sessions/2026-12-11-room-reach/layout.txt`: a strip of
eight rows front to back, two columns with a middle node between the pairs, neighbours about 1.9 m apart. The
model now reads a measured matrix (`--matrix <matrices.jsonl>`: heard counts per caller and listener, several
passes averaged, extra detections capped at heard). Two matrices from the same evening, both preset B with the
onset per listener, ten nodes (R1 was not on the Node image, R7 was left out):

- `ptest_2026-12-18-B2750` (2750 Hz, between two calibrated pitches);
- `thr4_2026-12-18-B3000` (3000 Hz, the onset calibrated at 3000).

The B2750 graph: the front (R2, R3, R4, R5, R8) and the back (R9, R10, R12) are joined only through R6, R8 and R11
(R3->R11, R8->R10, R9->R6, R11->R6 / R8 / R9), and several pairs hear one way only (R2->R5 0 / 8, R5->R2 7 / 8).
Each node hears two to five others.

`python tools/sim/firefly.py --matrix bench/sessions/2026-12-11-room-reach/<run>/matrices.jsonl ...`; the same
values as above (period 2 s +- 2 %, eps 0.15).

**Free-running sync works on the room.** With a 165 ms call: r 0.96 (B2750) and 0.90 (B3000), locked after 11 and
16 s, round spread about 300 ms. With today's 375 ms call: r 0.86 and 0.75, a loose lock. The room syncs better than
the model's line, because each node hears more than its two neighbours.

**The excited clock ends the chains; full unison is brief.** K 3, dark 15 s, 165 ms call, unison counted within
400 ms (the room's locked spread is about 300 ms, so the 300 ms window used above is too strict here):

| Matrix | Wake | Ended within 30 s | Longest | Length median | Every node within 400 ms in one round |
|---|---|---|---|---|---|
| B2750 | join | 22 of 22 | 22.8 s | 12.6 s | 45 % |
| B2750 | random | 15 of 17 | 35.0 s | 21.0 s | 53 % |
| B3000 | join | 23 of 23 | 19.9 s | 13.7 s | 13 % |
| B3000 | random | 15 of 17 | 40.1 s | 18.7 s | 24 % |

A B2750 chain with the random wake, rounds as nodes / spread: 10 / 10585 ms (scattered), 4 / 725, 7 / 595, 6 / 75,
10 / 125, 10 / 180, then 5, 1, 1. The arc is there. More often the swell peaks at eight or nine of ten (B3000 join:
3 / 685, 8 / 690, 9 / 340, 5 / 265, 9 / 85, 10 / 155, 6, 1): the wake travels along the strip, and by the time the
far end joins, the clocks at the near end run out. The full sweep (K 2-4, dark 5-15 s) repeats the earlier pattern:
a dark of 5 s relays without end at K 3-4; K 2 ends every chain but almost never reaches unison (0-7 %); K 4 reaches
unison more often (62-91 %) but lets chains run for minutes.

What follows:

8. On the room as measured, the clock with a 165 ms call syncs (free-running) and the excited clock ends every chain
   with the join wake (K 3, dark 15 s: longest 20-23 s). The whole room in unison is a moment in about half the
   chains or fewer; the usual peak is most of the room. The random wake gives the fuller arc and runs past 30 s in
   2 of 17 chains.
9. The strip's two bridges (R6 / R8 / R11) decide whether the back joins. Placement, the bridge nodes' onsets, or a
   wake that lasts until the far end has answered are the levers; none is modelled yet. Which pitch the room plays at
   changes the graph (B3000 reaches unison less often than B2750).

## Targets

Owner 2026-12-18: "No, firefly gets its own targets. Let's see what happens." The answer automaton's settling mark
("every chain ends within 30 s", decisions/2026-10-31-chains-end-replaces-time-to-quiet.md) does not apply to the
sync behavior. No target is set yet: they come from watching it run. The 30 s columns in the tables above are kept
as a reference count, not as pass or fail. A chorus that never ends (the relay with a short dark) is still a
finding, whatever the target becomes.

## Relation to the models considered before

The excited clock is new in this note, but it has two relatives in field-activity-response.md:

- **Excitability (integrate and fire)**, in "Considered and set aside" (2026-10-29): a charge raised by heard
  events, an answer when it crosses a threshold, the threshold raised by every own answer. It was discussed, not
  built (fieldramp.py has the shipped, ramp and level variants only). It is still an answer model: a heard event
  charges, the crossing answers, and nothing runs between events. The excited clock is a self-sustained oscillator
  that runs between heard trains, and hearing shifts its phase. It shares the Mirollo-Strogatz charge curve, not
  the threshold adaptation.
- **The level automaton** (BEH-008), the "excitable-medium family" in that note: excitation from what is heard,
  decay in silence, a rest after the peak. The excited clock borrows its decay (K periods without a heard train)
  and its rest (the dark D), and drops the answer probability.

## Bench check plan: the short call in the tryout room (2026-12-18; parts 1 and 2 run 2026-12-19, part 3 not)

Owner 2026-12-18: "plan the bench check for the short call; bench check in the tryout room, OTA only". The model
rests on a call of about 165 ms; two things about it are unmeasured in the room. Nothing below has run. Every step
touches the owner's bench and waits for the owner's go (CLAUDE.md, "The owner's bench").

### What it answers

1. **Reach.** Does a 165 ms call still reach the neighbours with the onset per listener? The onsets were calibrated
   on the 375 ms grain15 call. The onset is a level threshold, so it should carry over, but `strength`, coverage and
   the amp check sum over the call and may fall short on a shorter one. Bar: neighbours (one step) about as often as
   with the long call in the same session, two steps and beyond no more often.
2. **Onset lag.** How far does the listener's `primaryStartMs` fall behind the call's first sound, and how much does
   that vary per listener, per distance and from call to call? The model compensates `now - primaryStartMs`; a
   fixed offset only shifts where the room locks, the spread is what loosens it.
3. **Optional, a chord.** Two neighbours calling 0-200 ms apart: one valid verdict at a third node, as E003 found for
   the old rise call?

### The call

The stored call (`pretryout_tryout_chirp_rc1.preset`): `output.hop_trill_pulses 10`, `output.hop_pulse_ms 25`,
`output.trill_pulse_end_ms 15`, `output.hop_trill_gap_ms 15`, `output.hop_steps 1`: ten tapering pulses (25 down to
15 ms) with 15 ms gaps, then one 25 ms step, about 375 ms. Variants, all live params (nothing saved):

| Name | Change | Length |
|---|---|---|
| L (reference) | none | ~375 ms |
| S4 | `output.hop_trill_pulses 4` | ~165 ms (pulses 25, 22, 18, 15 ms, four gaps, one step) |
| S4-flat | S4 and `output.trill_swell_pulses 0` | ~165 ms, no swell: the first pulse at full level |

S4-flat tells whether the swell (the first pulses rising from half level) delays or scatters the onset crossing.
`detection.scalar_min_duration_ms` is 70, under both short variants.

### Part 1: reach, on the firmware the boards run (6f4775c7)

`nightreach.py` already does this: it mutes every node, pins the band to one pitch, lets each caller play `--n` RB
CALLs, reads every listener's heard counters by radio, writes `matrices.jsonl` and ends with `PARAM LOAD` and mute
on every node. The call variant goes in `--extra`, the onset per listener in `--extra-node pitchcal_thr.json` (as in
the ptest runs), preset B's two values in `--extra` too. One session, interleaved so the day and the room are the
same for all three:

```text
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
for p in 2750 3000; do
  nightreach.py COM14 --skip R1,R7 --reference $p --pitches $p --reasons $p --passes 1 \
      --extra-node pitchcal_thr.json --extra $B --out short_<date>-L-$p
  ... --extra $B,output.hop_trill_pulses=4 --out short_<date>-S4-$p
  ... --extra $B,output.hop_trill_pulses=4,output.trill_swell_pulses=0 --out short_<date>-S4flat-$p
done
```

2750 Hz repeats tonight's ptest_2026-12-18-B2750 (between calibrated pitches), 3000 Hz is a calibrated pitch. Six
matrices, about 10 callers x 8 calls x 3 s each, about 25-30 minutes. `--reasons` logs why near listeners refuse
(the amp or strength check falling short on a short call would show here). Each `matrices.jsonl` goes straight into
`tools/sim/firefly.py --matrix` with `--train-ms 165` (or 375 for L). Written as
`bench:sessions/2026-12-18-short-call/scripts/shortreach.sh` (2026-12-18, not run).

### Part 2: onset lag, needs one print added, by OTA

The data path exists: `RB TRACE` keeps every node's raw mic level per 8 ms (own call included), and one broadcast
`NET * RB TRACE hold` freezes every node at the same moment, printing that node's `millis()` (`t=`). `roomcap.py`
already plays each caller and collects every node's trace. What is missing is the listener's own onset time: the
`RB verdict` line prints strength and duration but not `primaryStartMs`.

- Firmware (written 2026-12-18 on claude/festive-knuth-9iswiv, not on the boards): `start_ms=` (`primaryStartMs`)
  and `heard_ms=` (`primaryHeardAtMs`) on the `RB verdict` line
  (`ResonantNodeApp.cpp`), local millis, and name the two fields in notes_manual.md's line list. No behavior or
  detection change. Built for `esp32dev-lr2` (the Node on every board), host tests and CI green first, then OTA to
  R2-R12 with `otaserve.py` and `otaeach.py`, `otaserve.py` stopped after (the image holds the WiFi password).
- Run: `bench:sessions/2026-12-18-short-call/scripts/onsetlag.py` (written 2026-12-18, not run), built on
  `roomcap.py`: per variant (L, S4, S4-flat) at 2750 Hz, with each listener's verdict lines logged by radio.
  Per call and listener: the hold's `t=` maps the listener's millis onto the caller's; the caller's own trace gives
  the call's first window (8 ms resolution); the listener's `start_ms` gives its onset crossing. Out: the onset lag
  per listener and distance, its spread over calls, for each variant.
- Bar: none yet ("firefly gets its own targets"). What goes into the model is the measured spread, as an onset
  jitter on each heard train.

### Part 3 (optional): a chord of short calls

Two neighbours of one listener (R3 and R4 for R5, say) told to call by two radio commands; the traces give the
actual offset between their first windows, the listener's verdict lines give one verdict, two or none. Needs a small
script (two `NET <node> RB CALL` in a row, then the hold); not written.

### After the check

- Restore: `nightreach.py` and `roomcap.py` end with `PARAM LOAD` and mute; check `PARAM load stored=` on a node
  before the next run (CLAUDE.md, "Stored params").
- The S4 and S4-flat matrices into the model on the room (free-running and the excited clock); the onset spread as
  jitter in the model; the results into this note and a session folder on `bench`.

### Replay estimate before the room run (2026-12-18)

`bench:sessions/2026-12-18-short-call/notes.md` ("Replay estimate", `scripts/shortreplay.py`): the room capture's
recordings of the stored call at R3, R8 and R11 (2000, 3000, 3500 Hz) through the host replay with the room's
detection values and onsets, as recorded and cut to four pulses. Not the room: one night's recordings, cut, not
played.

- The stored call in the replay agrees with the boards (3000 Hz: 8 of 9 neighbours, nothing beyond).
- **S4 with the swell loses about half the neighbours** at 3000 and 3500 Hz (4 and 5 of 9): with four pulses, three
  are in the swell (0.5, 0.67, 0.83 of full level), so little of the call stands above the listener's onset.
- **S4flat (no swell) keeps them** (9, 7 and 7 of 9 at 2000, 3000, 3500 Hz) and may reach a little farther
  (approximated by scaling the recording, so partly an artefact).

For the room run: S4flat is the short call to watch; S4 shows the swell's cost. Both are in `shortreach.sh`.

## Where it would live (decided 2026-12-19: decisions/2026-12-19-firefly-a-behavior-in-the-node.md)

Owner 2026-12-18: the choice below is made after the room run; kept here until then.

- **Detection:** unchanged. The heard train's start is already in `OccurrenceVerdict::primaryStartMs`, which
  Behavior may read (myspec.md 6.1).
- **Behavior:** everything new: the clock, the phase advance on a heard train, the back-dating, "runs only while
  excited", the dark. Timing decisions are Behavior's (myspec.md 6.1).
- **Node / SoundOutput:** nothing new. Behavior requests a call as today; the Node composes it, SoundOutput plays it
  (decisions/2026-10-23-soundoutput-executes-node-composes.md).
- **The short call:** no code, `output.*` params only (`output.hop_trill_pulses 4`, `output.trill_swell_pulses 0`).

The open choice:

- **(a) A mode inside `ResonantBehavior`**, switched by a param: fewer new parts, but a running clock and the level
  automaton's answers are different rule sets, and the class is already large.
- **(b) A class beside it** (`FireflyBehavior`, say) with the same interface to the Node, chosen by a param: cleaner,
  with work at the Node's seam. Leaning: (b). To be filed as a `docs/decisions/` file when chosen.

Params, if built: new `behavior.*` params in `src/behavior/BehaviorParams.h` (ids in `src/app/ParamIds.h`, code
defaults in `BehaviorProfile.h` with the clock off). From the model about seven: on / off (or the behavior's choice),
period, clock spread, coupling, K, dark time, wake rule. Full lag compensation and the charge curve's concavity
would stay constants (the model needs the first at 1; the second is not a musical value). Kept as they are: the
refractory (`behavior.after_own_no_answer_ms`), the own-call deafness (`behavior.after_own_deaf_ms`,
`behavior.after_own_tail_ms`), the idle call (`behavior.call_after_silence_ms`).

Presets: `tools/bench/presets/<name>.preset` as usual (layer 4, live, `nodepreset.py`): the short call's two
`output.*` values and the clock's params. Nothing of this goes into myspec.md (no defaults, no knob lists).

The `start_ms=` / `heard_ms=` print (270dfdc) is for the test, and is also what watching the sync in the room
would use later: kept unless the owner wants it out.
