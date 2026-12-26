# Roadmap - General Node Infrastructure

Status: active roadmap.
Scope: cross-roadmap sequencing and shared node infrastructure.
Purpose: keep Node glue thin while module-owned state stays visible in the
5-node test flow.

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
Node wires modules.
Modules own logic.
Registries later collect module-owned exposure.
Profiles and programs choose compatible module behavior.
Installation config stores chosen values later.
```

Landed items from this area now live in `docs/roadmaps/roadmap archive/roadmap-changelog.md`.

## Current code state

```text
As of 2026-12-26 (more in implementation-status.md):
[LANDED] Node split (NODE-004): parts that own their state (NodeCounters, NodeBaseline, NetGateway, NodeSelfTest,
          NodeSignalComposer, NodeParams) and one command table; a CommandRouter that serial, NET and VEKTOR feed is
          NODE-005.
[LANDED] OTA firmware: OTA url= token= by USB or radio, rollback to the old image until the new one confirms.
[LANDED] ParamRegistry (lib/ParamRegistry/) with PARAM LIST / GET / SET / DUMP and SAVE / LOAD / RESET to NVS.
[LANDED] NET <target|*> <command> over ESP-NOW (src/net/), and the gateway board that relays it.
[LANDED] Host test envs and replay harness (platformio.ini; NODE-006's open part is below).
[LANDED] CI: every env, the host suites, the Null-vs-diag replay diff, include direction, clang-format, roadmap IDs.
[TODO] ConfigStore is not landed.
[TODO] CommandRouter is not landed.
[TODO] BehaviorHost is not landed.
[TODO] OutputProfile is not landed (OUT-004).
[TODO] ResonantProgram bundle is not landed.
[TODO] VEKTOR exposure is not landed.
```

## Implementation order

### NODE-005 - later infrastructure

Status: DEFERRED
Research: docs/research/node-structure.md (proposed Node classes and files; its A7 cut became step 11i, done 2026-10-29; the later seams are still proposals).

```text
PARAM SAVE / LOAD / verify (LIST / GET / SET landed, see roadmap-param-config.md).
CommandRouter.
BehaviorInput.
OutputStatus.
BehaviorProgram / OutputProfile.
ResonantProgram bundle.
VEKTOR exposure.
```

### NODE-006 - host test env and replay harness

Status: PARTIAL (landed 2026-10-16: env `native-replay` + `native-test`, `src/host/Replay.*`, `test/test_replay_corpus`,
`test/native_shim/Arduino.h`, host clock in `TimeBase.h`). Feeds PCM captures through the real chain, not
packets; host amp feature equals the board's to 1 Strength16 on the 2026-10-16 corpus. Open from the list
below: `test_analyzer_pass_rules` is still on-device only; `AudioSource::readBlock()` pure-virtual / Node
reading through `_audioSource` not done. Needs a host g++ (WinLibs via winget on the Windows machine).

```text
Add a PlatformIO native env ([env:native], platform = native) and move
test_analyzer_pass_rules (or a copy) onto it.
Blockers to remove first, all small:
- <Arduino.h> included but unused in Occurrence.h, FieldState.h,
  FeatureStream.h, MagnitudeWindow.h, ResonantBehavior.h.
- ResonantBehavior calls Arduino random(); inject a random source.
- micros() profiling in ScalarTransientDetector.cpp and FreqBandStream.cpp;
  inject a clock or compile it out for native.
Replay harness: feed recorded AudioSamplePacket /
FrequencyBandMeasurementPacket sequences into the real DetectionRuntime and
assert on OccurrenceVerdict output. No mock of DetectionRuntime needed; its
inputs are already plain data.
Related HAL fix: make AudioSource::readBlock() pure virtual and have Node
read through _audioSource instead of _i2sSource, so a replay AudioSource is
a drop-in rather than silently returning no audio.
```

### NODE-012 - acoustic test suite: spaces x speaker types x distance

Status: TODO (noted 2026-10-09, owner request); no step in this phase. The tryout room
was measured in its place (docs/lab/2026-12-21-tryout.md); the planned cells still open are a dry room and a height
offset, each with RAW captures into the corpus.

```text
Research: docs/research/acoustic-test-suite.md (test design, matrix).
Observations: docs/lab/experiments/E001_spatialdistance.md (phase 3).
This entry only holds the when.
Why: every bench number so far comes from one desk and one speaker;
installation spacing, suppression windows and the tone level depend on
the room and the speaker.
Tooling first: session.json fields `space`, `speaker`, `tone_level` and
the matching seqrun.py flags.
Relation to the steps: NODE-010 (step 3) is the first cell (desk, stock
speaker); the NODE-008 room is another. The rest waits until it shortens
the path to the trial or the trial is done.
```

### NODE-019 - sample-clock backsteps: tick-quantized polling against the 8 ms DMA period

Status: DEFERRED, known issue (found 2026-10-17 after the TX-buffer fix 0ede378; code review of
`AudioSourceI2S::stampBlock`, the Node loop and the consumers, nothing changed). Harmless while
`i2s.dropped_dma_buffers` stays 0; watched through `RB STATUS`.
2026-10-30 (deep review D-M1): backsteps are larger than first assumed: up to 9,999 us on the Nodes in the
2026-10-29 soak (`backstep_us=` in RB STATUS). The detector's elapsed times were unsigned differences and a backstep
right after an onset dropped the whole train; fixed with a clamped elapsed time (step 14.2). The clock itself is
unchanged; resetStats() re-anchoring it may explain some of the steps (review L, output).

```text
Symptom: RB STATUS i2s.backsteps rises by ~10 per 30 s in a busy session
(log=full, STATUS polling), 0-1 per 120 s in a quiet one, in bursts of
~10 that come with one 0.6-0.8 ms clock excursion (max_backstep_us ~700,
max_clock_correction_us ~1.6 % larger: the same event, the rate term in
stampBlock). Two boards booted together get the burst in the same 30 s.
bench:sessions/2026-10-17-pair-after-txfix (136 in 540 s), -pairmatrix
(E2-E4 37 in 120 s, E3-E4 1), -rest-rule-E1E4 (0); before the fix
-slot1-e3-listener/pair_idle_status (21 in 240 s, max 3 us). The
per-session spread is larger than the before/after difference, so the
TX fix is the occasion, not the cause.

Mechanism (code reading, not yet measured on the bench): every 500 ms
stampBlock takes the window's minimum read latency as the clock error
and moves the anchor by it, no deadband, both directions. loop() sleeps
delay(1), so the Node polls i2s_read at FreeRTOS tick boundaries only;
8 ms is a multiple of the 1 ms tick, so all 62 reads of a window share
one phase against the tick and the latency floor is not constant but a
slow sawtooth of the I2S-vs-CPU drift: 0-2 us per window, about half of
them negative (a backstep each), and a ~1 ms drop when the phase wraps
(the 0.7 ms excursion, then the loop rings for ~10 windows). The sample
clock's absolute offset wanders 0-1 ms with that sawtooth; a min-latency
clock cannot see a constant floor, and here the floor moves.

What downstream sees: a backstep below one sample period (62.5 us) only
shortens one block-to-block gap, no sample time goes backwards. Only the
~0.7 ms excursions put ~11 samples behind the previous block end. Then:
MsFromUs64 and the signed timing:: comparisons are fine; FeatureHistory
counts an out-of-order record and opens a second bin for the same ms,
which getWindow double counts (Analyzer: 2 out-of-order per 20
backsteps); ScalarTransientDetector.cpp:243 (release debounce) and :385
(onset cooldown) subtract unsigned on the sample clock, so a release
candidate that starts inside the 0.7 ms before an excursion closes the
occurrence at once instead of after the 10 ms debounce
(updateCandidateFacts already guards this case, these two do not); the
same pattern in FrequencyMatchDetector.cpp:506/512 (elapsedSince, 32-bit
ms), Analyzer profiles only.

Options, none urgent:
  a) the two guards in ScalarTransientDetector (treat now < start as 0
     elapsed), two lines each;
  b) limit the anchor step in stampBlock to one sample period per window
     except the first anchor and the window after dropped buffers; the
     wrap then unwinds over ~16 windows and sample order stays monotonic;
  c) the root: read with a blocking i2s_read (one tick timeout) instead
     of delay(1), so the loop wakes on DMA completion and the floor is
     the ISR latency; a loop-timing change, its own pass with a bench
     gate (dropped buffers, backsteps, RB latency);
  d) diagnostics first: a signed "largest correction" and the window min
     latency in RB STATUS, or one serial line per |correction| > 100 us,
     to confirm the sawtooth before b) or c).
Source: review 2026-10-17 (Claude session, remote); docs/lab/2026-10-17-slot1.md afternoon.
```

### NODE-020 - one floor for all nodes: observe the boot floors, then a rebase for the whole field

Status: TODO (noted 2026-11-17, owner request after the lab note "Different floors": no quiet room at boot).

```text
Question: the baseline is a snapshot (audio.baseline in RB STATUS), taken at each node's own quiet hold after its
own boot (NodeBaseline: quiet under 400 for 1 s, 20 s timeout, then the old floor). Boards in one room, or one
board at different moments, can hold different floors; the detection's absolute levels then act at a different
effective SNR per node.
Known: the room's quiet level moved 40-100 (morning) to 150-260 (afternoon) on the desk 2026-11-01
(src/audio/RoomLevel.h); D-AMP floor ~230-250; the floor is ~4x higher with the DC blocker and one board failed
the 400 gate with the radio on (docs/lab/notes_lab.md).
Not the same as a hard power-on of all nodes: each boot runs its own warmup and gate, power-on is the noisiest
moment (the 20 s timeout exists for it, chosen 2026-10-29) and a node that times out keeps a boot floor
silently.
1) Observation first (owner 2026-11-17): audio.baseline and the baseline state of every node (NET * RB STATUS)
   at several moments of one day and after a boot; boards or moments? Nothing is retuned for it.
2) For the installation: NET * RB rebase force, in a room known to be quiet, so every node takes its floor in
   the same second; NET * RB rebase when the gate should decide. The replies show a node that failed.
   To confirm in code first: that a NET-delivered "RB rebase force" takes the same path as serial.
3) Only if the spread is the boards: the supply and DC-blocker question in notes_lab.md, then a tracking floor
   like RoomLevel for the Node as its own item.
Gate: the spread of audio.baseline over the nodes, measured and dated; the rebase procedure in notes_manual.md
(bench workflow) with its result; no threshold changed (CLAUDE.md, "Tuning").
```

### NODE-021 - the clock's last checks: the 49.7-day wrap

Status: DEFERRED (found 2026-11-20 in a review of the time code, PR #101; checked again 2026-12-26)

What is left: a run across the 49.7-day wrap of the milliseconds (`-D TIMEBASE_OFFSET_US=4294787296000ULL` puts it 3 min
after boot), `test_timebase` on a board, and a look for waits longer than 24.8 days, where the wrap-safe compares stop
holding. Why: matters only for a field that runs for weeks without a restart. Trigger: such an installation.
Settled from the same review: the Node past 72 min of uptime (9.6 h on 2026-10-23, longer since); times from different
nodes are not compared in the firmware (a radio frame carries none, `src/net/NetFrame.h`); `FirmwareOta.cpp` reads the
raw uptime on purpose, so a wrap test does not move the update's deadlines.

### NODE-022 - the calibration per node as one tool

Status: TODO (owner 2026-12-24: a stopgap, needed for the next setup)

What: one command measures who hears whom per pitch, writes the onset table of every node, stores it and reads it back,
from a layout file. Why and what it may not become: decisions/2026-12-24-calibration-per-node-is-a-stopgap.md. How the
tryout's tables were made: docs/lab/2026-12-21-tryout.md, "Calibration per node".

### NODE-023 - the setup kit: a runbook for an unknown room

Status: TODO (owner 2026-12-24)

What: one guide from packing to takedown, and the scripts it needs in tools/bench/ without one room's port and layout
in them (drift review B3, B6, B7). It carries NODE-020's rebase in a quiet room.

### NODE-024 - one board shell for the modes

Status: DEFERRED (2026-12-26; not before the April setup)

What: the radio, the OTA update, the serial lines and the command hand-off as one shell that a mode plugs into, with a
hook to release its audio and buffers before an update and take them back when it fails. Why: each mode wires these up
itself, so a fix in one can miss the others, and a new mode (Jingle, if it comes to main) copies them again.
Trigger: the next new mode, or the platform change, which touches every copy.

### NODE-025 - `src/app` split into the platform and the app

Status: DEFERRED (2026-12-26; not before the April setup)

What: the basic parts everything uses (time, ring queue, serial output, runtime defaults) apart from the startup code
that includes every mode, with `include_direction.py` checking that the lower half includes nothing above it. Why:
detection includes `src/app` while `src/app` includes the modes, so the direction cannot be checked today.
Research: docs/research/architecture-and-code-review-2026-11-05.md, Part 3 item 4. Trigger: with NODE-024, or the
platform change.

### NODE-026 - the bench tools sorted

Status: DEFERRED (2026-12-26; not scheduled)

What: `tools/bench/` in folders for setup, analysis and old one-off scripts. About 70 files lie flat there, and nine
scripts are named in no current doc or other script (counted 2026-12-26). The guide, the tests and CI name paths, so
those move in the same commit. Trigger: NODE-023, which moves scripts there from the bench branch anyway.

## Current focus

```text
Order: roadmap-0-steps.md.
Now (2026-12-26): NODE-022 and NODE-023, for the setup in April; NODE-020 rides in the runbook.
NODE-005, NODE-006's open part and NODE-019, NODE-021 and NODE-024 to NODE-026 wait: roadmap-0-steps.md
"After the April setup". NODE-012 has no step.
```

## Spec candidates

```text
Node wires modules; modules own logic.
Node may report module-owned state but should not become the owner of
subsystem meaning.
Hardcoded test defaults are acceptable only when stored with the correct
subsystem/profile owner.
```

## Non-goals now

```text
CommandRouter.
BehaviorHost.
OutputProfile.
ResonantProgram.
VEKTOR.
Large Node rewrite.
New framework.
```
