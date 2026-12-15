# Jingle from a DAW: Ableton, live notes and how much of MIDI fits

```text
Status:  idea (2026-12-15)
Lab:     none yet; the radio figures below are read from the code, not measured
```

Owner question, 2026-12-15: how could the jingle mode (`src/modes/jingle/`, a voice per node, started by one
broadcast GO) be played live, from a DAW (probably Ableton Live), and how much of MIDI could it take? Research only:
nothing below is built. Claude analysis; the Ableton facts are from general knowledge and not checked against a
current Live manual.

## What the jingle mode is today

A pre-loaded score. `tools/jingle/jingle.py` sends each node its voice as text (`JINGLE LOAD`), checks every node's
`crc=`, then `NET * JINGLE GO in=<ms> bpm=<n>`. After GO each node counts its own clock (integer microseconds from
the first copy of the broadcast), so nothing time-critical crosses the radio while a piece plays: the nodes differ by
the radio's delivery jitter (a few ms) and crystal drift. Live playing gives that up: timing has to cross the radio
during the piece. That is the whole problem.

## The radio as a live link (from the code)

- A command from the gateway is broadcast `kCommandRepeats` = 3 times, `kTxSpacingMs` = 4 ms apart, through one
  outbox (`src/net/NodeNet.h`), and every command gets a unicast reply. So the room takes roughly 80 commands a
  second in total, shared by all nodes, minus the replies' airtime.
- USB serial at 115200 baud: about 3 ms for a 30-byte line.
- On the node, a change lands on `JingleSynth`'s next 8 ms block.
- One live note, one command: about 10-20 ms late, with roughly +-8 ms of jitter (block plus radio).
- **A chord, one command per note, is the trap:** six notes = 6 x 3 copies x 4 ms, the last node sounds about 70 ms
  after the first. One command per note is the wrong shape for live playing.

## Three ways to play live

### A. Live state frames

`JINGLE LIVE <s1> <s2> ... <s12>`: one broadcast carries the current note of every slot (`.` keep, `-` off); a node
reads its own slot (`JINGLE SLOT k`, or its place in `--nodes`). A chord is one frame, so the nodes change together.
No reply for LIVE frames; a lost frame is repaired by the next, because a frame states the whole state, not a
change. Still about 10-20 ms late with +-8 ms jitter.

### B. The DAW as clock only

The score is exported from the DAW and loaded with `--midi` as today; the DAW sends clock, Start and Song Position,
and the bridge sends GO on the beat. Timing as good as today; no live edits. Starting mid-song needs
`JINGLE GO from=<tick>`.

### C. Notes scheduled ahead (the proposal for a DAW)

The bridge behaves like an external instrument with a fixed latency L (start with about 150 ms) that the DAW
compensates. Each event gets the time "arrival + L" on the room's shared clock and goes out as
`JINGLE AT <t> <slot:note ...>`; events within about 10 ms share one frame. Nodes queue them and play them on time:
the radio's jitter is gone and a chord lands on the same block everywhere. A is C with L = 0.

- Clock: `JINGLE SYNC` broadcast every few seconds. Every node takes the same broadcast at about the same moment
  (the way GO works today); nodes slew to it rather than jump, which also absorbs laptop-versus-board crystal drift.
  The constant serial-plus-radio offset is part of L.
- Loss: as in A, a frame carries the state of every slot at time t, so a lost one is repaired by the next.

## Latency for a player (owner question, 2026-12-15)

L hurts only what is played by hand. A DAW can compensate a fixed latency for what it plays back (clips, sequenced
tracks: it sends them L early), but not for a key pressed now. Rough figures, general knowledge, not measured here:
players feel 10-20 ms as tight, notice 30 ms, and find 50 ms and more hard to play against. 150 ms is unplayable
for a keyboard. The room adds its own: sound takes about 3 ms a metre, so a node 10 m away is already 30 ms late
for a player beside the gateway.

How performers cope elsewhere, and what it suggests:

- **Pipe organists** in large churches play with pipes hundreds of ms away. They play ahead and listen to a local
  reference, not to the room. Here: a monitor for the player (the bridge renders the same instrument models on the
  laptop into headphones, at once), the room follows.
- **Clip launching** in Live is quantized to the next beat or bar anyway: a launch is a promise of a future time,
  so L disappears in the quantization. Whatever is triggered rather than played (clips, scenes, mutes, ramps) is
  latency-free in practice.
- **Split the paths:** played parts go A (L near 0, about 10-20 ms with +-8 ms jitter), sequenced parts go C (with
  L). The bridge tags each Live track as "played" or "sequenced".
- **L as small as the radio allows:** 150 ms is a safe guess, not a need. The real L is the worst first-copy
  delay plus margin, possibly 30-40 ms (to measure). A smaller L brings C close to playable.
- **Network-music practice** (e.g. JackTrip ensembles) treats about 25 ms as the edge of comfortable ensemble
  playing; beyond it players lead or follow deliberately. The room as a slightly behind ensemble is a musical
  choice, not only a defect.

## Ableton Live

1. **External Instrument to a virtual MIDI port** (loopMIDI on Windows) read by the bridge. Its "Hardware Latency"
   setting compensates L exactly, without a hand-set track delay. Works with any MIDI source.
2. **Ableton Link for the clock**: the bridge joins the Link session (a Python binding, e.g. `aalink`; not tried),
   so tempo and bar phase come from Live without MIDI clock. More robust than MIDI clock, and other laptops can join.
3. **A Max for Live device** per track, sending to the bridge over UDP/OSC. Through the Live API it can read a
   clip's notes before they play, so a node gets its part ahead of the downbeat: today's pre-loaded timing, with
   clips chosen and edited in Live. Knows track names, so no channel bookkeeping. Needs Live Suite or Max for Live.

Verdict for now: 1 + 2 for anything played; 3 for clip launching, where it gives the best timing.

How the room looks in Live: channels 1-12 = slots 1-12 (a 12-part multitimbral instrument, one MIDI track per
node, in the room's order); channel 16 = auto-allocate (a chord track the bridge spreads over free nodes, by place
or round-robin); channel 10 = drums (as `tools/jingle/midi.py` reads files); program change = instrument
(`midi.py`'s GM map); CCs for the light. The DAW user hears nothing in the DAW: a mic in the room, or later a
preview in the bridge that renders the same instrument models (`Instruments.h`) on the laptop.

## How much of MIDI fits

A node plays one note; the room is the polyphony.

| MIDI | In the jingle mode | Effort |
|---|---|---|
| Note on/off | as above | - |
| Velocity | level and brightness (overtone weight) | small, synth |
| Release velocity | release time | small |
| Polyphony | per node: one note with a priority rule (last, highest, lowest, as a mono synth); for the room: the bridge's allocator | bridge |
| **MPE** | **the closest fit**: one channel per note with its own bend, pressure and slide; channel = node makes the room an MPE instrument (Push 3, Live's MPE editing) | medium |
| Pitch bend | the node's frequency; range by RPN 0 | medium (radio budget) |
| Glide / legato (CC5, CC65) | a pitch slide in `JingleSynth` | medium |
| Mod wheel CC1 | vibrato depth | small |
| Aftertouch (channel, poly) | level, brightness | small |
| CC7 | the node's level: **`JINGLE VOL <0..100>` exists** (by radio to one node or `*`); the bridge maps 0..127 to 0..100, sends on change at a few Hz at most (one command each, with its 3 copies and reply), never with `save` during a set | none on the node; bridge |
| CC11 | expression: fast level changes inside a phrase, as ramps (too fast for one VOL command each) | small |
| CC10 pan | in the room, "pan" could pick which node of a row plays: a voice moving through space | bridge |
| CC64 sustain | hold | small |
| CC120 / CC123 | panic: `JINGLE STOP` | trivial |
| Program change | instrument | trivial |
| Clock, Start/Stop, Song Position | transport: GO, STOP, start at a position | small |
| SysEx, MTC, MIDI 2.0 | not needed | - |

### The limit is the radio, not the synth

About 80 frames a second for the room carries notes, not controller streams: twelve nodes bending at 100 Hz is far
over. So no streams, but **ramps**: "bend to +2 semitones over 300 ms" as one event; the bridge reduces a curve to
a few breakpoints, the node draws the line per block. With C the ramps arrive ahead like notes. One frame per
10-20 ms carries the room's state (notes, levels, ramp targets).

## A possible order

1. Notes, velocity, program change, CC7 as `JINGLE VOL`, transport, panic (the core; C with its SYNC and AT, the bridge with loopMIDI
   and Link).
2. Expression: CC11, aftertouch, mod wheel as vibrato, all as ramps.
3. MPE, pitch bend, glide.
4. The Max for Live device with clip lookahead.

## Open questions (hardware only)

- Is the 8 ms block grid audible on drums? (If so: a note's offset inside the block, sample-accurate start.)
- Do bends and glides sound smooth at the block rate?
- How do the radio's limits hold with dense MPE, and with the gateway's replies switched off for LIVE/AT frames?
- What L does the room need: the worst first-copy delay over a long run, measured, plus margin.
- Does a SYNC every few seconds keep twelve nodes within a block of each other over a whole set?
