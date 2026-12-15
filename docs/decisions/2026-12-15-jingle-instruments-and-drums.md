# Jingle mode: instruments and drum hits, in its own synth

Status: decided (owner 2026-12-15, after the first room run: "Bass as possible, drum instruments, maybe other
instruments")
Date: 2026-12-15
Amends: the jingle mode's "voices stay cheap sines" (src/modes/jingle/README.md, first version)

## Decision

A jingle voice names an instrument (`@brass`, `@bass`, ...): a few overtones over the fundamental and an envelope.
Drum hits (`k s h o c t`) are short clips computed at boot. Both play through `JingleSynth`, the jingle mode's own
writer on the I2S port, beside the Node's `I2sToneOutput`, which is not changed.

## Why

- The speaker carries a sine only from about 140 Hz, clearly from 180 Hz (R12 by ear, 2026-12-15,
  bench/sessions/2026-12-11-room-reach/notes.md). Overtones let the ear hear a lower bass through them, so a bass
  voice goes down to C2 (65 Hz) instead of being folded up an octave or two.
- The MIDI files the owner brings have drum tracks and timbres; a room of plain sines dropped both.
- Its own writer keeps the Node's sound path (detection-facing, tuned) out of a side project's reach, and the branch
  merges onto main without touching shared code.
- Still cheap: up to 8 overtones from a 1024-entry sine table, envelopes per 8 ms block, about 45 kB of drum clips.

## Rules out

- Sampled instruments or a general synth engine in the jingle mode; the Node's tone writer growing waveforms for it.

## Revisit when

- The room wants a sound the overtone model cannot make, or RAM gets tight (the drum clips can shrink).

## Source

src/modes/jingle/Instruments.h, JingleSynth.h; branch claude/vigilant-thompson-er71qo, 2026-12-15.
