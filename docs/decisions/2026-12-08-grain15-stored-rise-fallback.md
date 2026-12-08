# The tryout's stored call is trill-taper-glide-grain15; trill-taper-rise is the safety fallback

Status: decided (owner 2026-12-08, evening: "Rise less is the new default, rise the safety fallback")
Date: 2026-12-08
Amends: decisions/2026-11-23-trill-taper-rise-is-the-fallback.md (trill-taper-rise was stored as well as the fallback)

## Decision

1. Every node stores the rise-less call `trill-taper-glide-grain15` (tools/bench/presets/), saved by `PARAM SAVE` on
   all seven RC2 nodes on 2026-12-08 at 18:25, together with `light.hue_high 200`, the 50 Hz positions of BEH-010
   (`behavior.base_step_hz 50`, `behavior.drift_step_hz 50`, `behavior.listen_widen_bins 1`) and a random
   `output.hop_rotation` per node. A reboot comes back to that.
2. `trill-taper-rise` stays the safety fallback: switched to by radio when the grain call answers the room or misses
   calls. Its preset sets every output and detection param the grain call sets, so applying it live is the whole
   switch; to make it the stored call again: `PARAM RESET`, the preset, `PARAM SAVE`.
3. The code's defaults do not change: this is the tryout's stored state, not a firmware default.

## Why

- The owner heard grain15 live on all seven in the room, 2026-12-08: "i like it & enough happens"; it was the owner's
  favourite sound since 2026-11-21.
- In the room it carries the field: two hours on 2026-12-08 with 430-820 calls per node per hour
  (bench/sessions/2026-12-08-field-observe).
- The cost is known: on the line it heard 81-84 % at 2 m against 93-99 % for trill-taper-rise, 55 % against 79 % on
  the room's pitch map (bench/sessions/2026-12-08-pitchmap-glide-grain15), and its false calls in loud noise were
  never counted. A trill-only call drops the shape check (decisions/2026-11-19-trill-only-drops-the-shape-check.md),
  and trill-taper, its plainer relative, answered the room 16 times in 20 min of noise. That is why the rise stays the
  fallback one radio line away.

## Rules out

- Going back to the fallback with `NET * PARAM LOAD`: that now loads grain15.

## Revisit when

The room's noise at the tryout makes the grain call answer itself (chains nobody started, in the radio log), or the
hearing at the room's distances falls short; then trill-taper-rise is applied live and, if it holds, stored.
