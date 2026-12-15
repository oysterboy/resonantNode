# Jingle mode: the light's levels are JINGLE LIGHT settings, not registered params

Status: decided (owner 2026-12-15 asked for the light plan, including "settable by command")
Date: 2026-12-15

## Decision

The jingle light's hold level, fall time, rest and idle brightness are set with `JINGLE LIGHT hold= decay= rest=
idle= [save]` and stored in the jingle mode's own NVS namespace (`jingle`, key `light`), not registered as params.

## Why

- CLAUDE.md says every tunable knob is a registered param. The jingle mode keeps off the Node's param store on
  purpose: the echo modes' params live in the Node's `params` namespace, which `PARAM RESET` in any mode clears, and
  the jingle mode promises a board comes back from it with its Node saves untouched (src/modes/jingle/README.md).
- Four levels of a side project's light do not need the registry's machinery (DUMP, presets, the cheat sheet).

## Rules out

- `PARAM SET light.*` style paths for the jingle light; the jingle mode registering params at all.

## Revisit when

- The jingle mode becomes part of the installation's show (then it may join the params, with the Node's rules).

## Source

src/modes/jingle/JingleLight.h, JingleApp.cpp (handleLight); branch claude/vigilant-thompson-er71qo, 2026-12-15.
