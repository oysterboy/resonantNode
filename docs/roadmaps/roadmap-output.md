# Roadmap - Output

Status: future-supporting roadmap.
Scope: SoundOutput / ChirpOutput boundary, later OutputStatus and OutputProfile; the node's light (OUT-007).
Purpose: keep the current output path understandable while the behavior/output
split stays simple.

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
Behavior requests output.
SoundOutput / ChirpOutput executes output.
OutputStatus reports availability.
OutputProfile later defines available emitted sound shapes.
```

Landed items from this area now live in `docs/roadmaps/roadmap archive/roadmap-changelog.md`.

## Current code state

As of 2026-10-29 (step 12.3; was 2026-10-26):

```text
[LANDED] OutputRequest vocabulary (src/output/OutputRequest.h: ChirpPattern, OutputRequest,
          OutputLimits, OutputStatus), composed by the Node, executed by SoundOutput on
          ChirpOutput (OUT-003, step 10f).
[LANDED] OutputStatus in RB STATUS output.* (OUT-002, step 10f).
[LANDED] Behavior's outputBusy is read from its Chirping state, no separate mirror
          (review D2.9, step 11g batch D, done 2026-10-28; SoundOutput's phase is output.phase).
[LANDED] Hop train and in-chirp sweep (OUT-005); the Node sounds the hop train.
[TODO] OutputProfile / ChirpProfile is not landed (OUT-004, deferred).
[TODO] OutputDispatcher is not landed.
```

## Implementation order

### OUT-001 - name the current output path

Status: TODO

```text
Document the current output path as the ChirpOutput path.
Keep output generation unchanged for 5-node tests.
Expose busy / last-start / last-finished only if already cheap.
Keep behavior as the owner of the response decision.
```

### OUT-004 - OutputProfile

Status: DEFERRED
Research: docs/research/node-structure.md (proposed Node classes and files; its A7 cut became step 11i, done 2026-10-29; the later seams are still proposals).

```text
Add OutputProfile / ChirpProfile only after behavior variations prove needed.
Connect later to ResonantProgram.
```

### OUT-006 - two-layer signal: aesthetic layer + detection layer

Status: TODO; partly built as the tryout's call (the phase archive roadmap-0-steps-2.md, step 24,
2026-12-01 .. 12-06): the aesthetic layer only, detection unchanged (decisions/2026-11-06-sound-layer-before-the-
performance.md)

```text
Renderer sums two oscillators: an aesthetic layer free in frequency
(owner: interesting below 1 kHz) and a detection layer in the band.
Level budget shared under full scale; speaker resonance near 800 Hz
helps the low layer. Detection layer lasts at least the detector's
minimum duration or forms a pulse train. Bench first: leak of the low
layer into the band (Hann window in DET-013 if needed). Ultrasound as
detection layer considered and dropped 2026-10-15.
Source: docs/research/frequency-drift-detection.md (Two-layer signal).
```

### OUT-008 - the idle announcement: a light dip instead of a sound

Status: TODO. Plan changed by the owner 2026-11-20 midday: "remove the idle announce. instead fade led to quite
low. then usual call light". So:
- the idle call plays the call alone, no announcement tone and no gap;
- before it, the light fades down to a low level (near light.floor_pct), then jumps to 1.0 with the call as every
  emission does (decisions/2026-11-15-node-light-one-colour-and-floor.md, whose table row "the idle call's
  announcement and gap: held" this replaces).

Today `output.idle_announce_hz 0` does not mean that: it falls back to the old two-tone idle pattern
(decisions/2026-10-17-idle-call-wakes-the-network.md). So the change needs code:
- the call without an announcement;
- the dip as a light state with its own length.

Then a decision file amending both decisions. The sweep work below stays in the firmware unused, or is removed with
it.

Built 2026-12-08 and the default the same day (decisions/2026-12-08-idle-call-announced-by-light.md):
`output.idle_announce_enabled 0` (the call alone, the train an answer plays) and `light.idle_dip_ms` / `_pct` /
`_hold_ms` 500 / 10 / 500 (host tests in test_node_composer and test_node_light). Open: the dip's level and hold seen
on all seven in the room, then this item moves to the archive.

History, same day (owner: "change idle announce sound, use rise backwards? (should not confuse detection)";
a later change, not for the 2 m pitch map). Built 2026-11-20: `output.idle_announce_end_hz` (the sweep; 0 = the
steady tone), on every node from dd22ab0a, shipped values unchanged. Heard on E2 the same day: 500 ms "way too
long"; of three short ones the owner chose A, 60 ms falling 1,100 -> 500 Hz. Open: A as the shipped default
(replacing the 300 Hz / 500 ms of decisions/2026-10-17-idle-call-wakes-the-network.md, with a decision file); then a
substep, parked by the owner: a lower announcement level (`output.idle_announce_level_pct`, a level for the plain
tone only; written 2026-11-20 on the branch `parked/announce-level`, host tests to rerun when it is picked up).

```text
What: the idle call's lead-in (output.idle_announce_hz / _ms, today one plain tone, 300 Hz on the
2026-10-17 decision) becomes the rise played backwards: a falling sweep, the call's end signature mirrored.

Traps, from the detector as it is (no detection change in this item):
- Merging: on the call's bins and with a short gap before the call, the detector sees sweep + call as one sound,
  longer than its 450 ms limit: rejected as too long, and the call itself goes unheard.
- The trill-only presets drop the shape check (decisions/2026-11-19-trill-only-drops-the-shape-check.md), so a
  falling sweep inside the window can pass as a call there; the rise presets' rising-step rule rejects it.
Proposed: the sweep below the listening window (e.g. 1,500 -> 800 Hz) with today's gap, so it is never inside
what any node listens to. Needs a sweep in the announcement phase (SoundOutput plays one tone there now).

Gate: host test of the announcement's request (range, length inside OutputLimits); on the bench, with every node
calling, no verdict on an announcement and the call after it heard as before (a hearing-test block cited).
```

## Current focus

```text
Order: roadmap-0-steps.md. OUT-001 folds into NODE-001 (step 6);
OUT-002/003 done in step 10f (2026-10-23); OUT-004 is deferred (step 11). OUT-005 is step 5b, OUT-006 step 8a. The D-AMP output (a sine ToneOutput
over I2S) is NODE-009, step 2: hardware, not output architecture.
Now (2026-10-26): no output step is sequenced; OUT-006 waits on step 8a, OUT-004 on step 11.
Now (2026-10-29, 12.3): OUT-005 done (5b); OUT-004 and OUT-006 (8a, after step 19's decision) are in
roadmap-0-steps.md "After the performance".
Now (2026-12-24): no output step before April; OUT-006's rest is in roadmap-0-steps.md "After the April setup".
```

## Spec candidates

```text
OutputProfile defines what can be emitted.
Behavior may request concrete values or variants.
SoundOutput executes requested values and may validate limits.
SoundOutput does not decide behavior modulation.
```

## Non-goals now

```text
OutputDispatcher.
OutputProfile.
Advanced synthesizer architecture.
Multi-channel audio engine.
Generic scheduler.
Behavior-owned waveform generation.
Output refactor before the 5-node field trial (NODE-008), unless status
visibility needs it.
```
