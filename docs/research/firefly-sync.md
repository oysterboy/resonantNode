# Firefly sync: a Node that advances its clock when it hears a neighbour, instead of answering

```text
Status:  idea (2026-12-18)
Lab:     bench/sessions/2026-12-11-room-reach (neighbours heard 100 %, three or more steps 2-12 % with the onset
         per listener); docs/lab/experiments/E003_simultaneous_answers.md (chords); nothing measured for this note
```

Research only (owner 2026-12-18, reading Strogatz's *Sync*: "given we have more discerning detection now, model a sync
behavior; use its main findings re fireflies; no code, just the applicable concept"). The code as it stands is
6f4775c. Nothing here is a step, a roadmap item or a decision. Nothing below has been simulated or measured.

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
   travelling waves before it becomes global unison, if it gets there at all. The Smoky Mountains species *Photinus
   carolinus* shows a second layer. It flashes in synchronous bursts of several flashes, then the whole swarm goes
   dark for several seconds, and the next burst starts together again.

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
  not only when its own verdict arrived. That makes the *malaccae* solution possible. Not checked: whether the
  verdict Behavior receives passes these fields on.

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
does. Compensating partly sets the wave's speed. Either result is usable musically, and the choice is one value.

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
