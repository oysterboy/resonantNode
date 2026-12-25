# Operator Guide

Status: current operator guide, rewritten 2026-10-25 (replaces the 2026-09 Setup Notes, whose
2026-10-10 drift banner listed names that no longer existed).
Scope: how to run, read and change the firmware that exists today, in all three build modes.
Purpose: answer "how does what we built work" and "where do I change this knob". For "where does
this concept belong" read `docs/specs/myspec.md`; for "what next" read `docs/roadmaps/`.

This file points, it does not copy. A value quoted here is the value on the date given; the
source of truth for a number is `PARAM DUMP` on the board or the config header named next to it.
When you find a stale name here, fix the pointer, do not add another table of values.

---

## Builds and boards

```text
platformio run -e esp32dev-lr2        Node on the stripboard RC2 pinout: every node's image since 2026-12-07 (default env)
platformio run -e esp32dev            Node (RB, the field firmware)
platformio run -e esp32dev-analyzer   Analyzer
platformio run -e esp32dev-emitter    Emitter (signal source only)
platformio run -e esp32dev-echo       the echo room at 24 kHz since 2026-11-05 (48 kHz before; D-AMP only; ECHO-003, ECHO-004)
platformio run -e esp32dev-whisper    the same shell as Whispernet at 24 kHz (D-AMP only; ECHO-002, 2026-11-01)
```

For the tryout every node runs `esp32dev-lr2`: the RC2 stripboards and the breadboard nodes rewired to the RC2
pinout alike (owner 2026-12-07, issue #102). `otaserve.py` serves only lr2 and gateway images unless
`--allow-any-board`, `qualify.py` flashes `esp32dev-lr2` unless `--env`. The image runs its flash in DIO mode since 2026-12-24, because R1's flash
keeps no write in QIO mode (saved params read back empty; an OTA of a QIO image rolled R1 back on 2026-12-15 and 12-18).
**Not yet for a round over all nodes:** the desk check in decisions/2026-12-24-one-dio-build-for-every-node.md comes first.
The other modes' lr2 images (Analyzer, emitter, echo, whisper) are still QIO: keep them off R1. An explicit `pio run -e esp32dev -t upload`
and the firmware itself (no board check at boot or before an OTA) do not stop a D-AMP image.

The envs without `lr` build the D-AMP breadboard board (MAX98357A amp and I2S mic on one full-duplex port), the node
hardware from 2026-10-09 until the rewiring. The discontinued piezo boards build as `esp32dev-piezo`, `esp32dev-piezo-analyzer`,
`esp32dev-piezo-emitter` (`-D BOARD_PIEZO`). Pins and I2S slots per board: `src/app/BoardConfig.h`.
Never flash a piezo build onto a D-AMP board or the reverse: the pinouts collide on GPIO 25/26.

The stripboard nodes (HW-001, 2026-11-11) build the same modes on their own pins: `esp32dev-lr1` (Node),
`esp32dev-lr1-analyzer`, `esp32dev-lr1-emitter`, `esp32dev-lr1-echo`, `esp32dev-lr1-whisper` (`-D BOARD_LOCHRASTER_V1`,
`BOARD_NAME` `lochraster_v1` in the boot banner). Never flash a plain D-AMP image onto a stripboard: it drives GPIO 32,
which carries the mic's GND on v1 and the mic's data output on v2 (driven against it). The v2 stripboard (RC2 batch 1, 2026-11-13: the mic header in ribbon order, mic SD
on GPIO 32 instead of 35) builds as `esp32dev-lr2`, `-lr2-analyzer`, `-lr2-emitter`, `-lr2-echo`, `-lr2-whisper`
(`-D BOARD_LOCHRASTER_V2`, `lochraster_v2` in the banner); an lr1 image on it reads 35 and an lr2 image on a v1 board
reads 32 (the mic's GND): the mic is silent either way, nothing worse. The reverse leaves the mic silent and Serial2 on other pins, nothing worse. Their
Serial2 to an Emitter is on the UART2 header (TX 23 / RX 22, the breadboard nodes 17 / 16; the cable crosses TX and RX,
GND along). Every board's pins pass a compile-time check (`src/app/BoardPinCheck.h`): a pin used twice, a flash or USB
serial pin, an output on 34-39, or a pin the board lists as forbidden or as a supply stops the build with the signal's
name.

What each image is built from (2026-11-01): the Node, Analyzer and Emitter builds leave out the echo shell
(`src/modes/echo/`) and the echo modes' inspection modules (`src/detection/inspection/EchoInspection.cpp`, built
only with `ECHO_INSPECTION`); the echo and whisper builds leave out the Node's mode, the band bank
(`FreqBandStream.cpp`) and `DetectionRuntime.cpp`. The filters and flags are the envs in `platformio.ini`.

Build-time knobs (not params, they need a rebuild): `platformio.ini` build flags
(`CHIRP_FREQUENCY_HZ`, `BUILD_VERSION`), tone level `I2S_TONE_AMPLITUDE` and the other defaults in
`src/app/RuntimeDefaults.h`, the node roster (name and the hop train's base bin per board MAC; 0..3 on the 8-bin band since 2026-10-30) in
`src/app/NodeRoster.h`.

Host-side builds and tests (no board): `test/README`.

## The three modes

- **Node / RB** (`src/modes/resonant/`): listens, detects, and answers through `ResonantBehavior`.
  Use it for live behavior checks and for the field.
- **Analyzer** (`src/modes/analyzer/`): runs SEQ / OBS trials against a known signal and prints
  per-trial reports. No reactive output. Use it for detection validation and tuning.
- **Emitter** (`src/modes/emitter/`): plays chirps, pulse trains and sweeps on command or on a
  timer. Use it as the signal source for Analyzer runs.

Node and Analyzer share the detection profiles and `DetectionRuntime`; they differ in what happens
after the verdict (behavior and output on the Node, reporting on the Analyzer).

Serial lines, every mode and every port (USB console, the Analyzer <-> Emitter
link): one reader (`src/app/SerialLine.h`). A line ends at `\n`; CR and
non-printable bytes are dropped. A line longer than the buffer (255 characters
on the Node's and the Analyzer's USB console, 95 on both Emitter ports, USB and the
link from the Analyzer; 2026-10-26) is refused whole with
`ERR line_too_long max=N` (`RB ERR ...` on the Node), never run cut. A number
in a command that is not a plain decimal is refused with `... bad value
token=<token>`; nothing is read as 0 (since 2026-10-26;
decisions/2026-10-25-analyzer-params-on-registry-and-line-policy.md).

## Node (RB)

`RB help` prints the command surface. As of 2026-10-26:

```text
RB STATUS                       state, profile, output.* status, silent=
RB PROFILE [name=...]           show or switch the detection profile (TonalPulseScalar | AmpExperimental)
RB CALL                         play the node's network signal now (a kick for multi-node runs)
RB log off|minimal|full         serial log level
RB TRACE on hz=N|hold|get|off   level per 8 ms of the raw mic, broadband and at N Hz (room capture, below)
RB CLIP arm ms=N|status|get|free  the next N ms of the raw mic as mu-law, read back as base64 (room capture)
RB summary | RB stop | RB rebase [force]
PARAM LIST|GET|SET|DUMP         every registered knob (see below)
PARAM SAVE|LOAD|RESET           persistence to NVS
NET <target|*> <command>        any Node command by radio (PARAM, RB, SELFTEST to one named node), NET PING
NET STATUS                      the gateway's own radio counters
SELFTEST [external wait_ms=N | chirp n=N gap_ms=MS dur_ms=MS | help]
```

A line the Node does not know gets `RB ERR unknown_command` (since 2026-10-28; before, no reply).

`RB PARAM` and `RB BEHAV` are gone since 2026-10-22. Old session headers map through
`docs/decisions/2026-10-22-live-params-profile-reset-no-rb-behav.md`.

### Params

Every tunable knob on the Node is a registered param in `lib/ParamRegistry/` (an in-repo library
that includes nothing from `src/`). `PARAM LIST` prints the paths with their ranges, `PARAM DUMP`
the current values. Each config describes its own params (`param::describeParams`, next to the struct; the
list of sites is in `src/app/ParamBindings.h`); `NodeParams::describe()` in
`src/modes/resonant/ResonantNodeParams.cpp` registers them in the PARAM LIST order. The groups:

```text
detection.scalar_*        ScalarTransientDetector thresholds and timing (13 params)
detection.band_low_hz / band_high_hz / amp_medium / contrast_medium
detection.shape_*         the shape inspector (DET-015): look-back, tail, run and step limits (8 params;
                          its level is detection.scalar_release_threshold)
behavior.*                wait, refractory, self-suppression, idle call, rest, the level automaton, the firefly clock
                          (chain_length, level_fall_ms, answer_spread_ms, start_chance_pct since 2026-11-05, plateau_pct and spread_shrinks
                          since 2026-11-06; the Behavior paths were renamed on
                          2026-11-06, the old-to-new table is in decisions/2026-11-06-param-review-owner-answers.md)
output.*                  hop train, idle announce, silent (8 params)
node.radio_enabled        ESP-NOW on or off
node.radio_log            console lines per second mirrored to the radio (0 off; 2026-11-05)
```

Edge values (review 12.0, 2026-10-29): `detection.scalar_max_duration_ms 0` is no limit (the detector and RB
hop_check). `output.idle_announce_hz` 1..99 plays at 100 Hz, the lowest tone the output plays (0 is no
announcement). A band wider than the bank (8 bins) is clamped at its high edge, and `RB plan_check` prints
`shape_level_out_of_domain` (status=warn) when the shape rule's level, the release threshold, is not a
FrequencyTarget score (another stream, or above 32767).

Where the defaults live: `detection.*` in `src/detection/DetectionProfile.h` (the profile
structs), `behavior.*` in `src/behavior/BehaviorProfile.h` (`BehaviorGateConfig`), `output.*` in
`src/app/RuntimeDefaults.h` and the roster. The Node's shipped `behavior.*` values are `shippedNodeBehavior()` in
`BehaviorProfile.h` (the 2026-11-05 overnight field, confirmed as the defaults on 2026-11-09); the struct's own
defaults stay for the host tests, the field simulation and the echo modes. Retuning a default is its own pass, logged
through `tools/logging/`; do not change these headers as a side effect of other work.

### Param reference (Node)

What each param does, its unit and when it acts. Values are not copied here: `PARAM DUMP` on the board shows them,
the sites are listed above, and `tools/bench/presets/pretryout_glide.preset` writes out every shipped `detection.*`,
`behavior.*` and `output.*` value (the cheatsheet's Defaults tab, "Where a value comes from" below, joins it with this
table). Paths renamed on 2026-11-06 are mapped in `docs/decisions/2026-11-06-param-review-owner-answers.md`; a
`PARAM SET` with an old path answers `unknown_param`.

**cond.** means the param acts only in the setting named.

`behavior.*`: how the node answers and calls.

| path | what it does | unit | acts |
|---|---|---|---|
| `wait_after_heard_ms` | fixed wait before an answer | ms | yes |
| `answer_spread_ms` | a random 0..x added to that wait, shrinking with the level (`spread_shrinks`) | ms | cond.: `chain_length` > 0 |
| `spread_shrinks` | the spread shrinks as the level rises; 0 keeps the full window | bool | cond.: `chain_length` > 0 |
| `after_own_deaf_ms` | detection deaf while the own sound plays, plus this | ms | yes |
| `after_own_tail_ms` | detection deaf for the room's tail after the own sound | ms | yes |
| `after_own_no_answer_ms` | after the own sound, heard trains count but are not answered | ms | yes |
| `call_enabled` | the node calls on its own after a silence | bool | yes |
| `call_after_silence_ms` | the silence before the own call | ms | yes |
| `call_after_silence_spread_ms` | plus or minus a random amount on that, drawn anew for every silence (at boot, after each own call and each scheduled answer) and by each node itself, so the nodes do not call in step | ms | yes |
| `call_blocked_after_heard_ms` | no own call this soon after hearing a train | ms | yes |
| `call_blocked_after_own_ms` | no own call this soon after the own sound | ms | yes |
| `chain_length` | events (heard trains plus own sounds) until the rest; 0 switches the level automaton off | count | yes |
| `level_fall_ms` | the level drops by 1 per this much silence | ms | cond.: `chain_length` > 0 |
| `start_chance_pct` | chance of answering the first train in a quiet field; it rises evenly to 100 % | % | yes (0 = 1 in `chain_length`) |
| `plateau_pct` | the chance reaches 100 % after this share of the ramp, certain beyond | % | cond.: `start_chance_pct` > 0 |
| `rest_ms` | the pause at the top of the level | ms | cond.: `chain_length` > 0 |
| `band_per_node` | each node its own window on the range, so the windows differ per node | bool | yes |
| `band_range_low_hz`, `band_range_high_hz` | the range the windows sit on | Hz | cond.: `band_per_node` 1 |
| `base_scatter_bins` | how far the base moves at a rest (0 = anywhere) | bins | cond.: `band_per_node` 1 |
| `switch_chance_pct` | the chance a rest moves the node's pitch (100 = every rest) | % | cond.: `band_per_node` 1 or base bins |
| `switch_on_idle` | the rest's pitch move is held until the node's next idle call; until then it answers on its old pitch | bool | yes |
| `switch_after_quiet_ms` | a pitch move at an idle call (the held one, or the wander of a node alone since its last call) only after this long without a heard train (0 = no wait) | ms | yes |
| `base_step_hz` | the positions' grid (BEH-010): 250 = a bin, as before; 50 = base notes 50 Hz apart, the window and the call placed on the node's own note | Hz | cond.: `band_per_node` 1 |
| `listen_widen_bins` | the window one to three bins (250 Hz each) wider on each side than the node's own call, held to what the bank's 8 bins leave (BEH-010; 0 = as before) | bins | cond.: `band_per_node` 1 |
| `drift_step_hz` | the step toward the heard call per answer (250 = a bin, as before; 50 = BEH-010's creep; 0 = none) | Hz | cond.: `band_per_node` 1 |
| `answer_reach_hz` | answer only a train that starts within this many Hz of the own note; one further out in the window still counts toward the level (BEH-011: the window counts the field, the reach decides the answer; 125 = the own 250 Hz slot only; 0 = no limit, the default). `RB STATUS` counts them as `behavior.out_of_reach` | Hz | cond.: `band_per_node` 1 |
| `hold_off_pct` | the chance a waiting answer is dropped when another train within reach is heard meanwhile: another node answered first, so this one keeps quiet (BEH-012: call and response instead of several answering at once; 0 = off, the default, only the level's yield). Works best with a wider `answer_spread_ms` (2-3 s), since a train is heard only after it ends. `RB STATUS` counts them as `behavior.held_off` | % | yes, while an answer waits (`wait_after_heard_ms` plus the spread) |
| `call_again` | how often a node calls once more when no train within reach follows its own call (BEH-014, a call that travels; decisions/2026-12-24-call-again-when-nobody-passes-it-on.md); also during its rest; 0 = off, the default. `RB STATUS` counts the repeats as `behavior.called_again`, the log shows `source=again`, `RB EVENTS` an `A` with how `a` | count | cond.: `firefly` 0 |
| `call_again_after_ms` | the wait for that, from the end of the own call; it must be longer than the next node needs to answer (`wait_after_heard_ms`, the spread, its call's length and the detection) | ms | cond.: `call_again` > 0 |
| `firefly` | the firefly rule set (BEH-013, decisions/2026-12-19-firefly-a-behavior-in-the-node.md): a clock per node calls each period and heard trains move it, instead of answers; 0 = the answer automaton (the default) | bool | yes; the clock starts asleep |
| `firefly_period_ms` | the clock's period, the room's tempo | ms | cond.: `firefly` 1 |
| `firefly_spread_pct` | each node's own period within plus or minus this share, drawn once per node; the drift that ends a unison that no longer hears itself | % | cond.: `firefly` 1 |
| `firefly_coupling_pct` | how far a heard train moves the clock (eps x 100 on the concave charge curve); outside the refractory, the own call plus `after_own_no_answer_ms` | % | cond.: `firefly` 1 |
| `firefly_awake_periods` | the clock runs this many periods past the last train heard (own calls do not extend it), then stops; 0 = never stops | periods | cond.: `firefly` 1 |
| `firefly_dark_ms` | after the clock stops, heard trains are ignored this long; then asleep, until an idle call (`call_after_silence_ms`) or a heard train starts it. Keep it clearly longer than `firefly_awake_periods` periods, or the chorus relays and never ends | ms | cond.: `firefly` 1 |
| `firefly_wake` | how a heard train wakes an asleep clock: 0 joins the heard beat (quick unison), 1 a random phase (the fuller arc, longer chains) | 0/1 | cond.: `firefly` 1 |

Firefly by radio, every node in seconds: `NET * PARAM SET behavior.firefly 1` (back: `... 0`). The short call
(~165 ms) the desk model locks with is `output.*` only: `NET * PARAM SET output.hop_trill_pulses 4` and
`NET * PARAM SET output.trill_swell_pulses 0`. With firefly on, `RB STATUS` adds `firefly.*` (mode asleep / awake /
dark, phase, own period, ms left awake and dark, calls, pulses, aligned, woken, dark, lapses, skipped), the
`RB verdict` line adds `clock=` and `phase=`, the decision on a heard train is `clock_woken`, `clock_advanced`,
`clock_aligned`, `clock_dark` or `refractory_after_emit`, and the clock's calls show as `source=firefly` (the event
log's decision letters `u`, `p`, `j`, `x`). The level automaton, its rest and the answers are off meanwhile; the
reach (`answer_reach_hz`), the own-call deafness, the base glide and the idle call stay.

`output.*` and `node.*`: the sound and the node's own switches.

| path | what it does | unit | acts |
|---|---|---|---|
| `output.hop_enabled` | the signal is the climbing train (else the plain pattern) | bool | yes |
| `output.hop_rotation` | the start position, from the roster at boot; any value 0-1023, wrapped around the positions the range has (61 on 500-3500 Hz at 50 Hz steps), so a random one lands anywhere on it | index | yes |
| `output.hop_pulse_ms` | one step's length | ms | yes |
| `output.hop_gap_ms` | silence between steps (0 = one glide) | ms | yes |
| `output.hop_steps` | steps per signal | count | yes |
| `output.hop_trill_pulses`, `output.hop_trill_gap_ms` | pulses on the base pitch before the climb (up to 12), each as long as a step and followed by the trill gap; the climb keeps `hop_gap_ms` (a cricket-like trill before the glide; 0 pulses = the plain train; shortened if a call would pass 6 s) | count, ms | yes |
| `output.broadband_level`, `output.broadband_scope`, `output.broadband_low_hz` | a click of high-passed noise at the start of the pulses so people can place the call (docs/research/broadband-localizable-call.md): level in percent of the tone's peak (0 = off, the output is then unchanged; the tone gives up 20 log10(1 + level) dB of headroom, 3.5 dB at 50), scope 0 = every pulse and 1 = the trill's only, the click above low_hz (default 6500, above the detection window; a window that reaches it needs a higher corner) | %, 0/1, Hz | yes, from the next call |
| `output.trill_fade_ms`, `output.trill_droop_hz`, `output.trill_swell_pulses`, `output.trill_shape_scope` | the trill's pulses shaped like a field cricket's (src/output/TrillShape.h; preset fieldcricket): a raised-cosine fade in and out at each end of a trill pulse (held to half the pulse), a pitch fall across each pulse centred on its bin (held to 400 Hz), the first pulses growing from half level to full; each 0 = off, all 0 = the plain trill. `output.trill_shape_scope` decides where the shape reaches: 0 the trill's pulses only (the climb plain), 1 the climb's steps too, 2 the climb's steps the pitch fall only, no fades (they stay gapless) | ms, Hz, pulses, 0-2 | yes, from the next call |
| `output.trill_pulse_end_ms`, `output.trill_pulse_jitter_ms` | the trill's pulse lengths (src/output/TrillShape.h; presets trillramp-up, trillramp-down, trillrand): the last trill pulse's length, the ones between stepping from `hop_pulse_ms` to it; each trill pulse varied at random by up to the jitter; held to 5-60 ms, each 0 = off. The call's length changes with them, so a preset keeps it inside the detector's 450 ms. The climb keeps `hop_pulse_ms` | ms, ms | yes, from the next call |
| `output.idle_announce_hz`, `output.idle_announce_ms` | the call's lead-in tone and its length (0 Hz = none) | Hz, ms | yes |
| `output.idle_announce_end_hz` | 0: the lead-in is one steady tone; else it glides from `idle_announce_hz` to this over its length (OUT-008: a falling sweep below every listening window) | Hz | yes |
| `output.fine_step_hz`, `output.fine_steps` | the call's fine pitch, sound only: `fine_steps` positions `fine_step_hz` apart, centred on the bin (50 / 3: -50, 0, +50 Hz); the base note drifts one step up or down at each idle call; the listeners keep their 250 Hz bins, so an offset is heard a little weaker (0 / 1 = off, the default; 2026-12-08) | Hz, count | yes |
| `output.idle_announce_enabled` | 0 (default since 2026-12-08): the idle call is the call alone, the same train an answer plays, announced by the light's dip (`light.idle_dip_ms`); 1: the lead-in sweep and its gap first | 0/1 | yes |
| `output.silent` | outputs off, detection keeps running | bool | yes |
| `node.radio_enabled` | the radio at boot | bool | yes, read at boot |
| `node.radio_log` | console lines per second mirrored to the radio, 0 off | lines/s | yes |

`detection.*` is tuning, a pass of its own: `scalar_onset_threshold` and `scalar_release_threshold` (a sound starts
above, ends below), `scalar_onset_2000` / `_2250` / ... / `_3500` (a node's own onset at that pitch, one per 250 Hz bin, a straight
line between the set ones, 0 = not set, the shared onset when none is; calibrated in the room,
decisions/2026-12-18-onset-per-pitch.md; `RB level` prints `hz=` and `onset_at=`, and `held=` / `held_ms=`: the level the input stayed at or above for
`scalar_min_release_coverage_ms` that second, for a calibration on what a call holds), `scalar_cooldown_ms`, `scalar_min_duration_ms` / `scalar_max_duration_ms` (allowed length, 0 =
no limit), `scalar_release_debounce_ms`, `scalar_max_gap_ms`, `scalar_min_release_coverage_ms` and
`scalar_min_longest_island_ms` (time above release, summed and longest), `scalar_min_peak_strength`, the two
switches `scalar_require_min_strength` and `scalar_require_carrier_quality` (each turns its limits on), `band_low_hz`
/ `band_high_hz` (the shared band; the window rules while `behavior.band_per_node` is 1), `amp_medium` and
`contrast_medium` (the inspectors' limits), and `shape_*` (the climb the hop train must show).

### Apply points, in boot order

- `Node::begin()`: `configureParameters()`, audio source and signal start, detection reset, then
  `applyActiveProfiles()` (detection profile and behavior gate config from the headers), then the
  roster lookup (node name, base bin of the hop train; MAC fallback), then `captureDefaults()` so the registry
  knows the firmware defaults, then `loadStoredParams()`: a valid stored value wins, `PARAM stale`
  is printed per entry saved against a default that has since changed. The radio comes up last, so
  a stored `node.radio_enabled 0` keeps it off.
- `PARAM SET <path> <value>`: writes the bound field and applies its module in place, no detector
  reset. Live only, lost on reboot.
- `PARAM SAVE`: the only flash write; stores the params whose value differs from the firmware default and drops the
  stored entry of one that is back at its default, so a later default is not hidden by a value nobody chose (PAR-018,
  `docs/decisions/2026-11-09-save-only-what-differs.md`). The line reads `written= unchanged= removed= failed=`.
  `PARAM LOAD` returns every param to its default and then applies the store (so it also undoes a live
  `PARAM SET` of a param that has no entry), `PARAM RESET` clears it and restores the firmware defaults
  (`docs/decisions/2026-10-23-param-persistence-save-only.md`). A board saved before 2026-11-09 still holds an entry
  for every param; `PARAM SAVE` once drops those that equal the default.
- `RB PROFILE name=...`: switches the profile and reapplies detection and behavior from the profile
  structs, which replaces the bound `detection.*` fields wholesale. Live `PARAM SET` overrides on
  them are gone after a switch; check `PARAM DUMP`.
- Boot prints `PARAM load stored=N applied=N stale=N invalid=N` plus one line per stored value that
  differs from its default.

### The light

Stripboard builds only (`LIGHT_PIN`, `LIGHT_PIXELS` and the build-time cap `LIGHT_MAX_MA` in
`src/app/BoardConfig.h`); a build without a strip prints `LIGHT ERR no_light`. From boot the strip follows Behavior
(`src/modes/resonant/ResonantNodeLight.h` has the state table): one colour per node, its hue from the node's own
base; never below the floor; rising toward the idle call, a lift when it hears, full on the chirp, an afterglow back
down. Why it looks the way it does: `docs/decisions/2026-11-15-node-light-one-colour-and-floor.md`,
`2026-11-13-light-colour-model-and-states.md` (HSB) and `2026-11-13-light-level-scalar-cap-in-hal.md`; the cap:
`2026-10-13-light-half-amp-on-board-5v.md`.

- `LIGHT <0..100>`, `LIGHT hsb <hue 0..359> <sat 0..100> <bright 0..100>`, `LIGHT off`, and the test frames `LIGHT alt`
  / `alt4` / `rgb r g b` / `rgbw r g b w` / `w <0..100>`: the strip holds that until `LIGHT auto`, which hands it
  back to the effects (a reboot does too). Brightness is perceived: 100 is the cap, 50 looks half as bright.
  On USB power alone a stripboard node cannot drive its light and amp (2026-12-08: R6 reset at LIGHT 100 and hung
  at LIGHT alt, R7's amp check failed unstable): light, SELFTEST and nodecheck need the 12 V on; USB alone is for
  flashing.
  A held frame is sent once: a strip plugged in after it stays dark until the command is sent again. By radio
  (`NET <name|*> LIGHT ...`) since 2026-12-08; the gateway and the node both need an image from that date.
- `light.*` params, live: `enabled`, `max_ma` (up to the build cap `LIGHT_MAX_MA`, never above; default
  `LIGHT_DEFAULT_MA`), `idle_mode` (0 rise, 1 breathe), `floor_pct`, `idle_top_pct`, `heard_lift_pct`,
  `heard_lift_ms`, `heard_top_pct`, `emit_ramp_ms`, `glow_ms` (afterglow, full to the floor), `yield_ms` (heard, no
  answer, back down), `breathe_ms`, `hue_low` / `hue_high` (degrees at the lowest / highest base), `sat_pct`,
  `idle_dip_ms` / `idle_dip_pct` / `idle_dip_hold_ms` (0 ms = none: the fade down before the idle call, its level, the
  one place below the floor, and how long it stays there before the call; on by default since 2026-12-08, OUT-008).
- The idle call is announced by the light, not a sound (default since 2026-12-08): the light fades down, waits, then
  the call jumps it to full. The sound lead-in back: `NET * PARAM SET output.idle_announce_enabled 1`; no dip:
  `NET * PARAM SET light.idle_dip_ms 0` and `light.idle_dip_hold_ms 0`.
- Echo shell (`esp32dev-lr*-echo` / `-whisper`): one colour per mode, `light.enabled`, `light.max_ma`, `light.hue`,
  `light.sat_pct`, `light.glow_pct`, `light.release_ms`: the brightness follows what the board plays, Whispernet's
  output and, since 2026-12-12, the echo room's replay (a flash per answer, back to the glow in `release_ms`). No
  `LIGHT` command there.

### Silent mode

`PARAM SET output.silent 1` keeps the node listening (verdicts counted, `decision=outputs_off` in
the log) but it never sounds: no answer, no idle call, `RB CALL` ignored. With `PARAM SAVE` it boots
silent (`RB silent=1` at boot) until `PARAM SET output.silent 0` plus SAVE, or `PARAM RESET`.
`RB STATUS` shows `silent=`. SELFTEST's amp check still plays its tones (an explicit command); the own-chirp check
goes through Behavior and is skipped on a silent node (`own_chirp_suppressed result=SKIP reason=silent`), and
`SELFTEST chirp` answers `SELFTEST_CHIRP skip reason=silent`: set `output.silent 0` first to run them.

### Firmware over WiFi (OTA)

The boards pull a new image over WiFi (decisions/2026-10-28-ota-firmware-pull-over-http.md):

1. Credentials and token: `include/wifi_secrets.h` (copy `include/wifi_secrets.example.h`; git ignores it) holds
   `WIFI_SSID`, `WIFI_PASSWORD` and `OTA_TOKEN`, the shared token every OTA command must carry (owner 2026-10-29). A
   build without the file or without `OTA_TOKEN` answers every OTA with `OTA result=no_credentials`; a command with a
   missing or wrong `token=` answers `OTA result=bad_token` and changes nothing. A url longer than 159 characters is
   refused (`bad_command`), not cut.
   More networks (a travelling router, a studio) go in the optional `WIFI_MORE_NETWORKS` (2026-12-10; syntax in the
   example file). The board tries `WIFI_SSID` first, then those in order, up to 20 s each, and moves on when the
   network is absent or the PC is not reachable over it. A board only knows the networks in the image it runs, so a
   new network reaches it by one OTA over an old one (or USB), and a kept `fallback.bin` knows only those it was
   built with. Routers: 2.4 GHz, WPA2, no client isolation; no internet needed; a fixed WiFi channel away from the
   nodes' radio (channel 1), e.g. 6 or 11.
2. Build, then serve the images from the lab PC: `python tools/bench/otaserve.py` (prints the full command lines,
   token included, and binds to the LAN address it prints). The PC's firewall must allow inbound TCP 8070 on the
   private network (rule "resonantNode OTA (8070)"). The images hold the WiFi password in plain text: stop the
   server (Ctrl+C) once the boards have updated.
3. On a USB Node: `NET * OTA url=http://<pc>:8070/node.bin token=<t>` (all other Nodes by radio), then
   `OTA url=http://<pc>:8070/node.bin token=<t>` (itself). On the Analyzer `.../analyzer.bin token=<t>`, on the
   Emitter's USB `.../emitter.bin token=<t>`. The Node closes a sounding emission first, the Emitter stops its tone.
   Over the travelling router (RUT955) update the Nodes one at a time: `NET *` makes them all join at the same moment,
   and in the tryout room 11 of 12 then failed with `OTA wifi not_joined` / `result=wifi_timeout`; one at a time all 12
   updated, about 38 s each (2026-12-12). `python tools/bench/otaeach.py <port> --nodes R1,R2,... --url
   http://<pc>:8070/node.bin` does that (token from the secrets file): since 2026-12-17 it starts the next Node as soon
   as otaserve has sent the previous one its image whole (`GET /done`), so the joins stay one at a time and the
   reboots overlap, and checks every Node's new build in `NET PING` at the end; `--no-overlap` waits for each.
4. A board tries first the network that delivered its last image (from the image after 2026-12-17; NVS `ota`/`net`),
   and a download that breaks after the server answered up to three times there (`OTA download retry=<n>`).
   Each board prints `OTA start`, `OTA wifi network=<n>/<count>`, `OTA wifi ip=`, `OTA progress pct=`,
   `OTA result=ok rebooting`, boots the new image (`OTA pending_verify confirm_after_ms=20000 reboot_deadline_ms=60000` at boot), and after 20 s of uptime,
   from its mode's loop, `OTA confirmed partition=app0|app1`. A new image that crashes, resets, or has not confirmed
   by 60 s of uptime (a hang: the deadline restarts it) falls back to its previous image (`src/app/FirmwareOta.h`).
   `OTA confirm_failed err= read_err= state= rollback=at_deadline`: the confirm did not reach the flash; the board
   restarts at 60 s and falls back.
   `OTA result=download_failed|wifi_timeout` leaves the old image running and the radio on its channel (WiFi joins
   without auto-reconnect and without storing the credentials in NVS). A board that sounds closes its emission
   first; the echo modes free their big buffers before the pull (`ECHO ota largest_block=`, 2026-11-05) and take
   them back after a failed one (`ECHO ERR ring_or_clip_alloc_failed` / `whisper_alloc_failed` if the heap refuses).
   The Analyzer refuses `OTA` during a SEQ run: `OTA result=busy reason=seq_active` (2026-11-05).

### Remote commands (radio)

Any Node on USB is the gateway: `NET <target> <command>`, target `*` (all) or a roster name
(`E1`..`E5`). Every Node command goes (PARAM, RB, SELFTEST, OTA, LIGHT since 2026-12-08) plus `NET PING`; each node answers with
what it would print on serial, shown as `NET reply from=E3 seq=N part=P <line>` and
`NET reply from=E3 seq=N done parts=K`. Since 2026-10-30 a lost frame shows: the line it cut is printed with `gap=1` (since 2026-12-25 both pieces
of it), and the done line adds `missing=M`. The bare gateway keeps up to 20 nodes' replies apart, a Node on USB 5: ask
a larger field through the gateway, or one node at a time. `NET STATUS` shows the gateway's own radio counters. The
radio is on by default; `PARAM SET node.radio_enabled 0`, `PARAM SAVE`, reboot turns it off.
The gateway prints `NET sent seq=N target=T text=<command>`, or `NET ERR outbox_full (nothing sent)` when the
radio's outbox is full; in `NET sent` and in the receiver's `NET cmd from=` an OTA `token=` value prints as
`<hidden>` (2026-10-29, review 12.0).

Operator rules (the firmware does not check these, except where noted):

- `SELFTEST` by radio: one node at a time, all others silent (`NET * PARAM SET output.silent 1`
  first). The gateway and the node refuse `NET * SELFTEST`. The test blocks its node for seconds
  and plays tones.
- `RB CALL` makes the node sound now (the start of a chain): only when you want the network to run.
- `RB PROFILE name=...` resets live detection and behavior values to the profile's (it lists them).
- `RB rebase` blocks its node for about a second (audio baseline), as at boot.
- `PARAM SAVE` costs every node it reaches about 8 audio buffers (the flash write); `NET * PARAM
  SAVE` hits all nodes at once. Save outside a session.
- Large replies are slow on purpose: a node sends one reply frame per 150 ms, so `NET * PARAM DUMP`
  takes about 2 s and `NET * RB STATUS` about 1 s; the gateway keeps its audio. Do not cut the wait
  short with another command: a new command to a node ends its reply still in progress.
- Anyone with ESP-NOW on channel 1 and the network id can send these commands: fine for the
  installation, not for a public space (`docs/decisions/2026-10-25-remote-params-espnow.md`).

The radio gateway board (2026-11-05, `esp32dev-gateway`, `docs/decisions/2026-11-05-radio-gateway-board.md`): a bare
ESP32 with no mic and no amp on a USB data port, named by the roster (E0). Its console takes `NET <name|*> <command>`
as on a Node (PARAM, RB, ECHO, WHISPER, SELFTEST, OTA, LIGHT, NET PING), `NET STATUS` and `OTA url=... token=...` for its
own update; it prints `NET reply from=...` and the boards' `NET log from=...` lines. It runs no commands of the
others and plays nothing, so every board with a mic and an amp can play in any mode. Its first flash needs the
BOOT button held (a CH340 board without auto-reset: `esptool ... --connect-attempts 80` with BOOT down); after that
the update goes over WiFi like the others'. A new board prints `GATEWAY efuse_mac=0x...` for its roster line.
Its `NET STATUS` (and a Node's) ends with `channel=` (1 unless an OTA join left it elsewhere), `heap=` / `heap_min=`
and, on the gateway, `reset=` (why it last started). When 5 commands in a row bring back no frame at all for 30 s,
the gateway prints `GATEWAY radio_stall ... restart` and restarts itself: the 2026-12-17 hang, when only a reset
brought replies back (since 2026-12-18; a run to nodes that are all off trips it too, harmlessly).

`boardview.py --boards E0=COMx --radio E1,E2,E3,E4,E5 --poll "RB STATUS"` shows every board through it.

The radio's range: `tools/bench/rangetest.py --port COMx --node R1` on a laptop with the gateway (the file and
pyserial are all it needs). At each distance the operator types the metres and a note; it pings the node, asks for
long replies and reads the node's counters, one CSV row per point. The firmware reports no signal strength: the
broadcast delivery (`bcast_pct`) is the number that falls first, before the replies do.

The log by radio (2026-11-05, `docs/decisions/2026-11-05-radio-log-mirror.md`): `node.radio_log` N (0 off, the
default; up to 20) makes a board send every console line it prints, outside a remote command's reply, as one radio
frame, at most N lines per second on average (the rest counted as dropped); in all three modes, with the same path.
Every board on USB prints the others' lines as `NET log from=E1 <line>` (lines starting `NET ` are not sent, a line
is cut at 233 characters). Lossy by design: no repeats, nothing resent. `NET STATUS` / `NET PING` add `log=`,
`log_sent=`, `log_dropped=`. For boards on a power-only charger: `NET * PARAM SET node.radio_log 5`, and the board
view with `--radio`. What reaches the log is what the board prints: `RB log full` prints each verdict.

### Room capture by radio (2026-12-17)

For a map of the room's echo with nobody at the boards: both tap the raw mic before detection, so a node's own
call is captured too, and both hold memory on the heap only while on.

- `RB TRACE on hz=3000` starts a ring of the last 2 s (`windows=` up to 375, 8 ms each): per window the level
  broadband and at the tone (a Goertzel ~125 Hz wide), as 2 x dB re one LSB of the 24-bit sample. `RB TRACE hold
  [ms=1500]` freezes the last ms: sent as `NET * RB TRACE hold`, every node freezes the same moment. `RB TRACE get`
  answers `RBT bb <first> <hex>` and `RBT tone <first> <hex>` lines (one byte per window). `RB TRACE off` frees it.
- `RB CLIP arm ms=1200` records the next 1200 ms (at most 2000) as G.711 mu-law, one byte per sample;
  `RB CLIP status` shows `len=` / `peak=` (16-bit scale, near 32767 = clipped); `RB CLIP get off=0 len=1440` answers
  `RBC <offset> <base64>` lines, about 2 s per 1440 bytes by radio; `RB CLIP free` frees it.

The bench side: `bench/sessions/2026-12-11-room-reach/scripts/roomcap.py` (calls, traces, clips into WAV files).

### Startup quiet gate

The Node waits for the room to be quiet before it arms: `NodeBaseline::Config::quietThreshold` in
`src/modes/resonant/ResonantNodeBaseline.h`, one value per board (D-AMP and piezo differ); the warmup, hold,
timeout and settle times sit beside it.

## Analyzer

`HELP` prints the top-level commands, `SEQ help` the SEQ surface. As of 2026-10-26:

```text
SEQ start [N|tries=N] [period=MS] [window=MS] [freq=HZ] [dur=MS] [delay=MS] [report_settle=MS] [test=LABEL]
                                                             tries >= 1, freq= and hop= entries 1..7900 (2026-10-29)
SEQ start ... band=LOW-HIGH|off                              score the strongest bin in the band (default off)
SEQ OBS start ...               passive observe mode for an external emitter already running
SEQ start ... pulses=N gap=MS [ramp=MS] [hop=F1,F2,...]      pulse train per trial (DET-011)
SEQ start ... pulses=N ... [level=FS] [att=DB1,DB2,...]       the train at FS (0-0.999) and each pulse
                                                             DB below it, cycled (the margin test; D-AMP only)
SEQ start ... freq=START_HZ dur=MS sweep=END_HZ              sweep inside the chirp (OUT-005)
SEQ stop | SEQ STATUS | SEQ SUMMARY | SEQ REPORT | SEQ TRIES N
SEQ REPORT                                                   the detection values the current (or last) run
                                                             started with, not a PARAM SET since (2026-10-29)
SEQ start while a run is active                              refused: ERR SEQ start refused reason=run_active
                                                             (SEQ STOP first; STOP also cancels a start queued
                                                             with it; since 11g C1, 2026-10-27)
SEQ MODE quiet|trial|inspect|source|system|detail            which report lines print
SEQ PROFILE TonalPulseScalar|AmpExperimental
SEQ DIAG on|off | SEQ WHEN off|miss|all | SEQ VERBOSE 0|1|2   (SEQ FREQBAND, a no-op, removed 2026-10-29)
PARAM LIST|GET|SET|DUMP|RESET   the detection.scalar_* knobs, same paths and grammar as the Node
PARAM SAVE|LOAD                 answered with status=no_store (no store on the Analyzer)
RAW trigger f=HZ dur=MS post=MS [pre=MS] [decim=N] mode=feat|pcm|i2s|both [pulses=N gap=MS hop=...]
RAW trigger ... [sweep=END_HZ] [band=LOW-HIGH|off]          sweep the chirp; band for this capture only
                                  pre + post: at most 6,000 rows, fewer when the largest free block is smaller
                                  (RAW_ALLOC max_rows= says how many; AnalyzerRawCapture.cpp planRawCapture, 2026-10-29)
RAW ... during a SEQ run (active or queued)                 refused: RAW_ERR busy reason=seq_active (2026-10-29)
OTA ... during a SEQ run (active or queued)                 refused: OTA result=busy reason=seq_active (2026-11-05)
EMIT CHIRP|MODE AUTO|MODE REMOTE|SWEEP|PULSES ...            the Analyzer drives its own output too
SELFTEST [external | chirp n=N gap_ms=MS dur_ms=MS | help]   external: board only, external_chirp SKIP
```

The Analyzer's `PARAM` is the Node's since 2026-10-26 (`src/app/ParamCommands`): the 13
`detection.scalar_*` knobs of the TonalPulseScalar profile are on a `ParamRegistry` through the same
description the Node uses (`param::describeParams` in `src/detection/detectors/scalar/ScalarTransientParams.h`,
gathered by `src/app/ParamBindings.h`), so `PARAM SET detection.scalar_onset_threshold 2000`
is the same line on both boards and `PARAM DUMP` shows the values. Differences from the Node: no
store (`SAVE` / `LOAD` answer `status=no_store`; `RESET` returns to the profile's values), and a value
takes effect at the next `SEQ start`, not live. The observed stream is the profile's (`SEQ PROFILE`),
not a param. The old `PARAM scalar_<key>=<value>` form and `PARAM STATUS` are gone
(`docs/decisions/2026-10-25-analyzer-params-on-registry-and-line-policy.md`).

What the report lines mean (SEQ_TRIAL, SEQ_SOURCE_CORE / SEQ_SOURCE_SPEC, SEQ_INSPECT, SEQ_EXPLAIN,
SEQ_SUMMARY, and which output is neutral tooling rather than analyzer truth): `docs/specs/myspec.md`
5.9. That section defines the line classes; the exact fields are whatever the current firmware prints.
Since 11g C3b (2026-10-27) the bare `SEQ_SOURCE` line (a subset of SEQ_SOURCE_CORE) and `SEQ_TIMING`
(SEQ DIAG on) are gone, and keys that were constant over every committed bench run and read by no tool
left the lines (the list: `docs/refactors/archive/analyzer-run-trial-split.md`, Progress, C3b).
Since 13.0 (2026-10-29) SEQ_EXPLAIN carries the inspected occurrence's shape (DET-015): `shape.applicable`,
`shape.distinct` (bins visited), `shape.up` (steps one bin up), `shape.other`, `shape.runs`, `shape.first_hz`,
`shape.last_hz`, `shape.class`; a hop train reads 5 / 4 / strong, a plain chirp 1 / 0 / none.

### Sample dump (detector-input curve tooling)

Neutral developer tooling: bounded rows of the selected detector-input stream around chosen
trials, between `SAMPLES_BEGIN` and `SAMPLES_END`, with a `SAMPLES_NOTE` line naming the input
and the budget. It is not RAW capture, not the audio envelope, not a report line.

Knobs on the `SEQ start` line:

```text
sampleFirst=N  sampleEvery=N  sampleLead=MS  sampleTail=MS  sampleStep=MS  sampleMax=N
```

`sampleMax` is the row budget over all dumped trials (5,000 on 2026-10-25). Each trial must also
fit the fixed per-trial buffer (`kMaxSampleRows`, 256 rows, `AnalyzerModeApp.h`); the defaults
(lead 50 ms, tail 800 ms, step 4 ms) give 213 rows per trial. `SEQ help` prints the current
defaults.

### RAW capture

`RAW trigger ...` records PCM or feature values around one played signal. The numeric rule for its
values: `docs/specs/myspec.md` 5.9, "RAW capture". One CSV layout per `mode=` (2026-10-26, the header
row before the data, `src/modes/analyzer/tools/AnalyzerRawCapture.cpp`):

```text
mode=feat (default)  ms,amp_strength,env_strength,freq_score,freq_fresh
mode=pcm             ms,pcm,baseline,centered
mode=i2s             ms,pcm               decim=N keeps every Nth I2S word
mode=both            ms,amp,pcm,freq,contrast,fresh
```

The header row is what `tools/bench/rawcorpus.py` reads. The `fields=` key on the `RAW_BEGIN` line
names the same columns (for `mode=pcm` since 2026-10-28; before, it said `ms,pcm,baseline`).

## Emitter

Commands over USB, as of 2026-10-29 (level= / att= on the D-AMP build only):

```text
EMIT CHIRP freq=HZ dur=MS
EMIT PULSES n pulse_ms gap_ms [freq=HZ] [ramp=MS] [hop=F1,F2,...]    up to 8 playable frequencies
EMIT PULSES ... [level=FS] [att=DB1,...]    train level and per-pulse dB (0-60), up to 8 entries
EMIT SWEEP start=HZ stop=HZ step=HZ dur=MS pause=MS
EMIT MODE AUTO interval=MS freq=HZ dur=MS | EMIT MODE REMOTE
SELFTEST
```

From the Analyzer, an `EMIT ...` whose forwarded part is longer than 95 characters (the Emitter link's line) is
refused with `ERR EMIT line_too_long max=95` (2026-10-29).

The Emitter prints `EVT emitter_ready`, `EVT emitter_cmd` and the trial markers `EMIT_START`,
`EMIT_DRIVE_ON`, `EMIT_DONE`, `EMIT_DRIVE_OFF` (each `trial=... t_ms=...`), so a log of an Emitter-driven run can be aligned with the Analyzer's trials.

## What runs: the board view (2026-11-04)

`python tools/bench/boardview.py --boards E1=COM8,... [--every 5] [--html page.html] [--log file]`: one row per board,
refreshed every few seconds in the terminal and, with --html, as a page that reloads itself in the browser: the mode
(node, echo, whisper), Behavior's state, the band (a Node's base and its train's Hz) or Whispernet's delay and room
level, the level, the last action and its age, counters. It asks RB STATUS and ECHO STATUS (a board ignores the
other's) and reads what the boards print. It holds the ports: stop it before nodegroup or an OTA script.
`--radio E1,E4,E5` (2026-11-05) adds rows for boards without USB, from the `NET log from=` lines (node.radio_log) and
NET replies the first `--boards` board prints; a Node there also sends `NET * RB STATUS` each round.

## Where a value comes from: the settings layers (2026-12-08)

Every Node value (`detection.*`, `behavior.*`, `output.*`, `light.*`, `node.*`) is set by five layers; the higher
one wins. The cheatsheet (claude.ai/artifact/Fdrih48KvvqwU23Qcdk4Ki; tabs Layers, Defaults, Presets) is built from this
section, the param reference and the preset files by `python tools/bench/cheatsheet.py <out.html>`: change it here
first, then republish the page.

| Layer | Set by | Where | Lasts |
|---|---|---|---|
| 1. Code default | the firmware | `shippedNodeBehavior()` in `BehaviorProfile.h`; `DetectionProfile.h`; `RuntimeDefaults.h`; `ResonantNodeSignalComposer.h` (calls, idle lead-in); `ResonantNodeLight.h` (light) | the image |
| 2. Per node, from the code | the roster at boot | `src/app/NodeRoster.h`: name, start position (`output.hop_rotation`) | the image |
| 3. Stored | `PARAM SAVE` | the board's flash (NVS): only values that differ from layers 1-2 | reboot and reflash, until `PARAM RESET` |
| 4. Preset | `nodepreset.py <name>` | `tools/bench/presets/<name>.preset`, a list of `PARAM SET` lines | live: until a reboot or `PARAM LOAD` |
| 5. Single value | `PARAM SET`, `NET <node> PARAM SET` | one node, one value | live |

Layers 1 and 2 are the defaults the registry captures at boot (`PARAM DUMP` shows them as live values when nothing
else is set). Layers 4 and 5 are the same thing: a preset is a batch of single values, sent in order.

What each command does to the layers:

```text
PARAM SET <path> <v>     layer 5 for this node; live only
nodepreset.py <name>     layer 4: the preset's lines as PARAM SET, on every --targets node; nothing saved
  ... --only call        layer 4: only that part of the preset ("Presets" below)
PARAM SAVE               live values -> layer 3, only those that differ from the default; one at the default is dropped
PARAM LOAD               drops layers 4-5: every value back to its default, then the stored ones on top
PARAM RESET              drops layers 3-5: clears the store, every value back to its default
reboot / OTA             drops layers 4-5; a stored value saved against a default that changed since prints PARAM stale
RB PROFILE name=...      reloads detection and behavior from layer 1's profile structs; live overrides on them are gone
```

Rules that follow:

- A preset holds `detection.*`, `behavior.*`, `output.*` and, when captured since 2026-12-10, `light.*`; never
  `output.hop_rotation`. A capture also leaves out `output.silent` (per node), which only the 2026-11-16 presets set
  (`quiet` to 1), and `light.max_ma` (the limit for the board's supply). `pretryout_glide.preset` is layer 1 written out, without
  the light: apply it to undo any other preset (keep it complete: "Presets" below); the light goes back with
  `PARAM LOAD`.
- A stored value hides a later code default: after a default changes, a board that stored the old value keeps it
  until `PARAM RESET` or a new `PARAM SAVE` at the new value. Read `PARAM load stored=` at boot.
- Per-node exceptions live in layer 3 or 5: a node's own start position, a silent board (`output.silent 1`). A
  `NET * ...` line overwrites them on every node.
- To make a preset the stored setup: `PARAM RESET`, the preset, the per-node values, `PARAM SAVE` (the lines in "The
  tryout setup"). `PARAM SAVE` without the reset also keeps whatever else was live.

On the room's nodes since 2026-12-19 (R1 to R12), layer 3 holds 33 values each (R1 32: no stored `output.hop_rotation`; bench
`sessions/2026-12-19-as-left/asleft.md`): the preset `tryout-0-rc1` (the base call, the range 1850-3150 Hz, the
idle light at floor 15, top 25, dip 5), then on top of it the short call (`output.hop_trill_pulses 4`,
`output.trill_swell_pulses 0`), its minimums (`detection.scalar_min_duration_ms 30`,
`detection.scalar_min_release_coverage_ms 30`), preset B's two values (`detection.scalar_max_duration_ms 550`,
`detection.amp_medium 1200`), the node's own onset table (seven `detection.scalar_onset_<hz>` points,
`tools/bench/presets/onset-tables-2026-12-19.json`; decisions/2026-12-18-onset-per-pitch.md) and its random
`output.hop_rotation`; `behavior.firefly` 0. Owner 2026-12-19, why B goes with the table: bench
`sessions/2026-12-18-short-call/notes.md`, "What gets stored". No preset holds this state whole: `tryout-0-rc1`
is its base, the rest is in that file and the notes. `PARAM LOAD` goes back to it; every tryout preset of 2026-12-19
(`tryout-b-rc5`, `-g-rc6`, `-f-rc6`, `-0-rc6`, `tryout-firefly-*`) is sent live on top of it and stores nothing.

Earlier stored states, for reading older sessions: grain15 with its 50 Hz positions from 2026-12-08
(decisions/2026-12-08-grain15-stored-rise-fallback.md, 14 values), chain length 100 from 2026-12-10, `tryout-0-rc1`
from 2026-12-11, the short call, minimums, B and the onset tables on top from 2026-12-19.

## The field timeline: every node's events on one clock (2026-12-08)

Each Node keeps its own event log (256 events, `src/modes/resonant/ResonantNodeEvents.h`): every call it plays
(answer or idle call, its note, and for an answer the note it answered), every valid train it hears with Behavior's
decision, every rest, every move of its note (glide, wander, scatter, seed). `RB EVENTS [from] [max]` prints them from
seq `from` (max 64): a header `RB EVENTS node= now= from= oldest= next= count=`, then `EV` lines of
`seq,ms,kind,how,hz,ref;`. `oldest` above `from` means events were overwritten before they were read.

```text
python tools/bench/fieldtimeline.py record --gateway E0=COMx --nodes <all> --minutes 30 --out bench/sessions/<dir>
python tools/bench/fieldtimeline.py report bench/sessions/<dir> [--gap 3]
```

`compare <dir> <dir> ... [--layout "R1=x,y;..."]` puts the experiments side by side: calls and chains per minute, calls
and nodes per chain, seconds to the 5th call (how fast a train builds), answers per call and overlaps (talking over),
rests and moves per node and hour, groups (notes within 250 Hz) and their changes per hour, and with a layout in metres
the mean distance between consecutive callers and how far a chain reaches from its first caller.

A firefly run's `report.txt` is not its result: the Node logs every clock beat as an answer (`A`), so the report reads
one endless chain. `python tools/bench/fireflysync.py <dir> [<dir> ...] [--period ms] [--tight 256]` reads the same
`events.csv` as beats: when all nodes first fall within `--tight` ms, the unison stretches (every awake node in one beat;
a node beats `firefly_awake_periods` times and goes dark, so the awake set changes), an order value per 10 s (1 = all at
one instant), and the silences. Spreads under ~50 ms are below the timeline's clock alignment.

Pitch groups in the same events: `python tools/bench/pitchgroups.py --rest-s <the preset's rest, s> <dir> [<dir> ...]`
prints per pitch the calls, the time at rest and how many rests followed mostly other-pitch calls. A room baseline
(`traces.jsonl` of bench `sessions/2026-12-20-room-baseline`): `python tools/bench/roomdecay.py <pass dir> [...]` gives
the reverberation time, level against distance and the change between passes; it holds that room's layout, and needs
numpy. Do not quote the decay in that session's own `table.md`: it reads far too short.

`record` asks one node at a time through the gateway (a live log stream from seven nodes lost most radio frames) and
asks again from the same seq when a reply came incomplete. It holds the gateway's port: stop it before other runs
that need it. It writes `events.csv` on the PC's clock (each node's offset from its `now=`), `report.txt` (chains:
calls closer than `--gap` s; answers per call; per node idle calls, answers, heard trains by decision, rests, moves)
and `timeline.html` (a row per node, calls as dots coloured by note).

## Presets: named setups as files (2026-11-16)

`tools/bench/presets/<name>.preset` holds a setup as Node commands, one per line (`PARAM SET <path> <value>`; `#`
lines are comments, the first is the one-line description). `python tools/bench/nodepreset.py --list` lists them;
`nodepreset.py <name> --boards R1=COM3,...` applies one by USB, `--gateway E0=COM12 --targets R1,E2,E3` by radio,
reads every value back and sends again what differs (`--rounds`, default 3), then reports per board what is still
not confirmed; `--log <file>` keeps every line sent and every reply. Bench scripts that set params by radio use the
same exchange, `tools/bench/netparams.py`: a radio reply can come late or not at all, and a check that took any ok
from a node once counted a late reply for the next value. Nothing is saved: a reboot or `PARAM LOAD` brings back the
stored setup. `nodepreset.py --capture <name> --gateway E0=COM12 --from R1 --what "..."` (or `--boards R1=COM3`)
writes every detection.*, behavior.*, output.* and light.* value a board holds, without its rotation, silent switch and
`light.max_ma` (each node's onset table is kept apart, `tools/bench/presets/onset-tables-<date>.json`), as a
new preset: capture the running setup before trying another. A preset that needs a newer image says
so in its description.

`python tools/bench/roomsetup.py <setup> --gateway COM14` puts the whole room on one setup: each node muted, `PARAM LOAD`,
the setup's preset whole (a reload brings back only stored values, so a value another setup set live stays unless
the preset sets it), each node's start pitch (`output.hop_rotation`), every value confirmed by a settings dump, then
unmuted one per second. Setups: `one` (tryout-b-rc5), `two` (tryout-g-rc6), `three` (tryout-f-rc6), `shift`
(tryout-0-rc6), `firefly` (tryout-firefly-rc2, join wake), `firefly-r` (tryout-firefly-r-rc1, random wake), `mute`.
The two- and three-group splits are in the script, mixed so every node has a same-pitch neighbour; the others start
on the roster's rotation. `--set a=b,...` adds live values, `--preset <name>` runs another preset with a setup's
start pitches, `--muted` leaves the room muted, `--first R6` starts the field from one node (idle calls off during the setup, so the room stays silent after the unmute; then that node plays one call and each node gets its preset's `behavior.call_enabled` back; a recording after it needs `fieldtimeline.py record --backlog` to hold that first chain), `--dry` prints the plan without opening the port. A node that is
not confirmed stays muted, one that does not answer at all is listed as unreachable; the log goes to the newest
bench session. The onset tables are not sent: they are stored on each node.

Save whole, apply whole or in part: `--only <segments>` (comma-separated) sends only those parts of a preset, so one
setup's sound can run with another's behavior. Tweak single values from there, then capture the result as a new whole.

| Segment | What it holds |
|---|---|
| `call` | the sound: `output.*`, and the four detection params that recognise it (release debounce, longest stretch, the shape check's medium limits). Send it to every node, or they stop hearing each other |
| `range` | which notes there are and the window on them: `band_per_node`, `band_range_low_hz`, `band_range_high_hz`, `base_step_hz`, `listen_widen_bins`. Every node too: the window decides who is heard |
| `behavior` | what a node does: the rest of `behavior.*`, with the drift, the reach and the scatter. The drift is rounded to the range's step, at least one step unless 0 |
| `light` | `light.*` |
| `detection` | the rest of `detection.*`, the same in every setup so far |

```text
python tools/bench/nodepreset.py tryout-0-rc1 --only behavior --gateway E0=COMx --targets <all>
python tools/bench/nodepreset.py tryout-0-rc1 --only call,range --gateway E0=COMx --targets <all>
```

A preset without a value in a segment asked for is refused and nothing is sent (the call presets hold only `call`, the
ones from before 2026-12-10 no `light`). Per-node values (`output.silent`) go only with a whole preset.

`pretryout_glide` is the reference: the complete setup of the shipped field (70 params, 24 of them detection, the trill and the
idle lead-in off, BEH-010 at the bin grid; brought up to the code by hand 2026-12-08), so
`nodepreset.py pretryout_glide ...` restores any board after another preset. Keep it complete: when a default changes in the
code, change `pretryout_glide.preset` in the same commit, and a preset that differs from it on a detection param says so in its
own comments.

In play: the presets that matter now, pinned at the top of the cheatsheet's Presets tab in this order (the rest follow,
last changed first). Edit this line when the room's choice changes.

- Since 2026-12-14 every preset from before the tryout presets is named `pretryout_<name>` (`glide` is
  `pretryout_glide`); older docs, decisions and bench sessions use the old names.
- Since 2026-12-14 the newest of A, B, F and G (`tryout-a-rc4`, `tryout-b-rc4`, `tryout-f-rc4`, `tryout-g-rc3`) are
  the versions before them with the idle light set by eye in the room: floor 30, top 33.
- In play: `pretryout_trill-taper-glide-grain15` (stored on the tryout nodes 2026-12-08 .. 12-11), `tryout-0-rc1` (the base of the room's stored state since 2026-12-11, "Where a value comes from"; the base of a, b, c; tryout_chirp_rc2 until 2026-12-12)
  2026-12-11: `pretryout_tryout_chirp_rc1` with the range 1850-3150 Hz and a darker idle light: floor 15, idle top 25,
  dip 5), `tryout-a-rc1` (2026-12-12, tryout-0-rc1 with the field split: listening 750 Hz each side, answers only within the
  own 250 Hz slot, the idle call only after 30 s without a heard train; `tryout-0-rc1` and `tryout-b-rc1` set
  `answer_reach_hz` 0 since 2026-12-14, so they undo it; other older presets do not: go back with `PARAM LOAD`; `tryout-a-rc2` the same tuned in the room: idle call 20 +- 5 s after 20 s of quiet,
  chain length 250; `tryout-a-rc3` (2026-12-14) with F's light: idle floor 25 top 35, saturation 100),
  `tryout-b-rc1` (2026-12-12, tryout-0-rc1 with every node on 3000 Hz and chain length 150; `tryout-b-rc2` the
  same tuned in the room: chain 30, 20 s of quiet between chains, start chance 25 % reaching 100 % after 5 trains,
  answers within 0.5 s; `tryout-b-rc3` (2026-12-14) with F's idle light, floor 25 top 35),
  `tryout-h-rc1` (2026-12-14, H: `tryout-b-rc4` with no idle call; then `tryout-h-r12-rc1` to R12 alone, the one node
  that starts the chains, 20 s after its last call once the field has been quiet 20 s),
  `tryout-c-rc1` (2026-12-12, `tryout-a-rc1` with the fallback's sound, `pretryout_trill-taper-rise`, and its detection rules),
  `tryout-e-rc1` (2026-12-12, `tryout-a-rc1` with no idle call; then `tryout-e-r12-rc1` to R12 alone: the one caller,
  8 s after its last call once the field has been quiet 8 s),
  `tryout-f-rc1` (2026-12-14, F: `tryout-a-rc2` on two pitches only, 2500 and 2750 Hz, for a clearer picture of
  the groups; `tryout-f3-rc1` the same on three, 2500-3000; `tryout-f-rc2` F3 tuned in the room: idle light floor
  25 top 35, the groups red, lime and cyan at full saturation; `tryout-f-rc3` the same with chain 50; `tryout-g-rc1` the same with two groups, 2500 and
  2750 Hz, red and cyan; `tryout-g-rc2` with chain 50, so
  nodes rest and change pitch more often),
  `tryout-d-rc3` (2026-12-12, D as tuned during the show: `tryout-d-rc2` with gain 96, filter 15, chain 50,
  answer after 1200 ms plus up to 500 ms; stored on R1-R12 since 2026-12-14),
  `tryout-d-rc2` (2026-12-12, D: the echo room tuned with all twelve on the echo image: filter 20, clip 120 ms
  before to 400 ms after the clap, end fade 10 ms, answer after 700 ms; for the echo image only, sent whole;
  `tryout-d-rc1` the same tuned on R4 alone),
  `pretryout_tryout_chirp_rc1` (grain15, 50 Hz positions, range
  2500-3500, chain length 100 since 2026-12-10, 50 before), `pretryout_trill-taper-rise` (safety fallback),
  `pretryout_trill-taper-glide-risefall` (second call to try), `pretryout_glide` (the shipped values written out)

The cheatsheet's Defaults tab orders each group by use: the key switches below first, in this order (each turns a
whole part of the behavior or the sound on or off, so it matters even when no preset changes it), then a param that
the tryout nodes store, then one that more of the In play presets change (the other presets do not count); ties
keep the param reference's order.

- Key switches: `behavior.band_per_node`, `behavior.call_enabled`, `behavior.chain_length`, `output.silent`,
  `output.hop_enabled`, `output.idle_announce_enabled`

## The tryout setup (2026-12-12 / 12-13)

Owner 2026-12-07 (issue #102): every node on the one `esp32dev-lr2` image, one call stored on every board, the
other calls tried live by radio. The stored call was `pretryout_trill-taper-glide-grain15` from 2026-12-08, with
`pretryout_trill-taper-rise` the safety fallback (decisions/2026-12-08-grain15-stored-rise-fallback.md); since
2026-12-19 the stored state is the one in "Where a value comes from" above (`tryout-0-rc1`, the short call, B, the onset table). All lines
below go through the gateway (E0) on USB; `<all>` is every node's roster name, comma-separated (named, so a node that
does not answer shows; a board not in `src/app/NodeRoster.h` has no name and is reached only by `*`).

Storing the state, once per board, outside a session (`PARAM SAVE` costs each node a few audio buffers). As it was
done 2026-12-19, on top of the stored `tryout-0-rc1`; from a reset, the same with the preset first:

```text
NET * PARAM RESET                                         only from scratch: clears every store, no stray output.silent
python tools/bench/nodepreset.py tryout-0-rc1 --gateway E0=COMx --targets <all>       the base (from scratch only)
NET <name> PARAM SET output.hop_rotation <0-1023>         per node, a random start position (from scratch only)
python bench/sessions/2026-12-18-short-call/scripts/storeall.py COMx tools/bench/presets/onset-tables-2026-12-19.json
    --nodes <all> --common output.hop_trill_pulses=4,output.trill_swell_pulses=0,detection.scalar_min_duration_ms=30,
    detection.scalar_min_release_coverage_ms=30,detection.scalar_max_duration_ms=550,detection.amp_medium=1200,
    behavior.firefly=0                                    each node's table and the common values, read back, then
                                                          PARAM SAVE per node; a node not confirmed is not saved
NET * PARAM LOAD                                          every reply PARAM load stored=N applied=N stale=0 invalid=0
```

storeall.py lives on the bench branch (one line, `--common` without the breaks); a node missing from the table is
skipped (R7 on 2026-12-19: stored in a second run with its own calibration). The check per board is the last line: `stored=` 33
on every node (32 on R1), `stale=0 invalid=0`. `NET *` replies can collide; a missing one is asked again by name. A
board that boots prints the same line. `PARAM RESET` afterwards brings back the code's defaults, not this state: store
it again.

Switching in the room (live, nothing saved; a preset sets detection params too, so every node must take it, and
nodepreset names a node whose PARAM SET did not answer ok):

```text
python tools/bench/nodepreset.py pretryout_trill-taper-rise --gateway E0=COMx --targets <all>     the safety fallback
python tools/bench/nodepreset.py pretryout_trill-taper-glide-risefall --gateway E0=COMx --targets <all>
NET * PARAM LOAD                                          back to the stored state, on every node
```

The calls to choose from at the setup. Heard = the share
of calls heard between the E nodes on the line, 15 pitches, nights 2026-11-20 .. 11-22 (bench/sessions/2026-11-2*-line-
map-trill-taper*, decisions/2026-11-23-trill-taper-rise-is-the-fallback.md); false calls = 20 min of loud noise, four
nodes. Rise calls keep the shape check (3 bins, 2 rising, 20 ms stretch); trill-only calls turn it off (12 ms stretch).

| Call | Sound | Heard 1 m | Heard 2 m | False calls | Detection | Note |
|---|---|---|---|---|---|---|
| **trill-taper-rise** | 7 tapering pulses, then a plain 4-step rise; ~345 ms | 99 / 96 % | 93 / 99 % | 0 / 0 | rise | safe fallback |
| trill-taper-glide-risefall | as above, the pulses fall 150 Hz, soft edges, swell; the rise falls too; no grain | — | — | — | rise | not run on the line; owner's ear 11-20 "very nice" |
| trill-taper-glide-riseclear | as above, the rise plain | 92 % | 83 % | 0 | rise | |
| **trill-taper-glide-grain15** (stored) | 10 tapering pulses with glide, grain 15 %, one end pulse; ~375 ms | 91 / 92 % | 81 / 84 % | not run | trill-only | owner's favourite sound; stored since 2026-12-08 |
| trill-taper-glide | as above, no grain | 94 / 97 % | 86 / 83 % | not run | trill-only | |
| trill-taper | 10 plain tapering pulses, one end pulse | 95-98 % | 90-96 % | 16 | trill-only | answers the room in noise |

Two numbers = two nights. The glide costs 10-15 points at 2 m; the rise keeps loud noise out. In the room: listen to a
call for a few minutes with the room's noise, count false calls (chains nobody started), then `NET * PARAM LOAD`.

Back to the safe fallback (new code in the room, owner 2026-12-07): the tag `fallback-tryout` marks the checked image,
its build is kept as fallback.bin on the lab PC, outside the repo (it holds the WiFi password). In one terminal
`python tools/bench/otaserve.py --dir <that folder>`; in another
`python tools/bench/otaeach.py COMx --nodes <all> --url http://<pc>:8070/fallback.bin --build <the tag's hash>`, one
node at a time (`NET * OTA` failed on 11 of 12 at the room's router, 2026-12-12; otaserve's printed `NET * OTA` line
is not the way), and `OTA ...` on the gateway's USB node if it is one; then `NET * PARAM LOAD`. With `--dir`, otaserve
serves whatever is in that folder without its lr2 check: put only the lr2 fallback image there. Stop otaserve
afterwards.

A node that reboots while a preset runs live comes back on the stored state (the short call, `PARAM LOAD`'s values),
not on the preset: its calls and the others' may no longer match; send the preset again with `--targets <that node>`,
or the setup again with `tools/bench/roomsetup.py`, which starts from `PARAM LOAD`.

## Hearing test: the Analyzer over radio (2026-11-18)

Whether one Node hears another, and why not, with the Nodes' own calls and images: no Analyzer image, no Emitter
cable. `python tools/bench/hearingtest.py --gateway E0=COM12 --nodes R1,E2 --calls glide,cricket --window 2500-3500
--block 300 --rounds 2 --out bench/sessions/<folder>` (the full usage in the script; `--window` takes several bands,
comma-separated, run one after the other). One Node plays, the other is
muted (it still detects), then the other way round; the player calls on a short silence timer (`--every`, set live),
so every call is one independent trial. Blocks interleave the calls, reversed every other round. Ends with both muted
and the silence timer back at 30000 / 10000.

Per call it writes heard / detected / invalid / dismissed / missed and the reason (calls.csv), per call and direction
the rate with its 95 % range (summary.csv). "Detected" is an inspect line whose verdict line the radio dropped: the
Node heard, the rate does not count it. `--rescore` re-scores a session's logs without touching a board. `--listen band --pitches` pins the player's pitch, one block per pitch of the
window (rows `<window>@<Hz>`); windows shifted by less than 250 Hz (`2500-3500,2550-3550,...`) step the pitches finer. The reasons come from three lines the Node prints under `RB log full`, mirrored by
the radio log (`node.radio_log`):

```text
RB verdict=<type> ... valid= strength= duration_ms= start_ms= heard_ms= profile=
                                     a verdict; start_ms / heard_ms: the onset crossing and the release, this node's
                                     millis (placed against a caller's call with RB TRACE hold's t=)
RB reject reason=<why> duration_ms= strength= matched_mean= coverage_ms= island_ms= gap_ms= new=N
                                     the detector refused a candidate (too short / long, weak, coverage, island, gap)
RB inspect id=<occ> <check>=<found>/<needed>:<value> ... rising= bins_hz=LOW-HIGH
                                     after each RB verdict: every check of its inspection (stale=1: replaced)
RB level peak=<input max> onset= release=          once a second: a call that opened no candidate, quiet or loud
```

An invalid `RB verdict` also names `reject=` and `failed=` (the first check that failed).

False alarms, what the room alone makes the Nodes detect: `python tools/bench/falsealarm.py --gateway E0=COM12
--nodes R1,E2 --presets trill,cricket --window 2500-3500 --block 1200 --noise C:/Users/admin/Downloads/bench_audio.wav
--out bench/sessions/<folder>`. Every Node muted with its idle call off; per preset a quiet block and a block with the
noise file looped from the lab PC. summary.csv: valid verdicts per 10 minutes per Node, the invalid and rejected ones
with their reasons, and the loudest input with the seconds it reached the onset (a noise block that never does tested
nothing). Same image as the hearing test.

## Echo shell (esp32dev-echo, 2026-10-30)

The shell the echo room and Whispernet will grow in (`src/modes/echo/`, roadmap-echo.md ECHO-003). It does not
detect or replay yet: it runs the per-sample path both modes need at 48 kHz (the mic block, an envelope, an int16
ring of `ECHO_RING_MS`, 500 by default) with the radio up, and counts what that costs. Rate, DMA buffers and ring
length are build flags (the env in `platformio.ini`); it has no params and leaves the Node's stored ones alone.

```text
ECHO STATUS (or STATUS)   one line: dropped_bufs since ECHO RESET, pass_us_mean / max, block_us_max,
                          samples, measured_mhz, env_peak, free_heap, largest_block, net counters
ECHO RESET                the load counters
ECHO LOG <s>              the status line every s seconds (10 at boot), 0 = on request only
ECHO GATE [onset=] [release=] [floor=] [peak=] [attack=MS] [pre=MS] [post=MS] [gain=] [on=0|1]
          [levelmax=] [start=PCT] [plateau=PCT] [decay=MS] [rest=MS] [wait=MS] [jitter=MS]   (the echo room's Behavior, 2026-11-01)
                          the echo room's values, live (Strength16 levels; the clip pre + post <= 600 ms since
                          2026-11-05, 300 ms at 48 kHz before)
REC <secs 1..600>|STOP    the mic as framed PCM over USB at 921600 baud (the board switches the baud and back);
                          tools/bench/longrec.py reads it into a WAV. Raw mic, so run with the own playback off.
                          100 % of the samples on R1, 2026-11-13 (bench/sessions/2026-11-13-r1-rec-test).
                          A session with one voice, take by take: tools/bench/whispersession.py (--list shows the takes)
TONE <hz> <ms>            a test tone through the amp, at the shell's rate
OTA url=... token=...     as on the Node; the image confirms after 20 s once its radio started
NET STATUS / NET PING     the radio's counters
```

The echo room (2026-10-31, ECHO-001): the scalar detector runs once per DMA block on the envelope; each occurrence is
inspected by the echo room's one-module plan (AttackRise: the envelope rose from `floor` to `onset` within `attack` ms,
read from a 64 ms FeatureHistory) and judged by makeVerdict; a clap goes to a ResonantBehavior
with the echo room's own values (no idle call, the first clap answered with 3 / 4, an answer 350 ms after it plus up to
300 ms, a rest after a level of 4); the answer is the clap itself, `pre` ms before its onset to `post` ms after, cut
from the ring and played at `gain`. Since 2026-11-05 (ECHO-004, `audio/ClipShape.h`) the copied clip is shaped
first: `echo.damping_pct` a low-pass (0 = as recorded; the corner from the clip's top at 0 % to 1 kHz at 100 %), which
compounds over the generations since each replay records a replay, and `echo.fade_ms` a fade over its end. Lines: `ECHO clap valid= attack_ms= strength= duration_ms= decision=`, `ECHO replay
onset_index= ms= gain=`; ECHO STATUS adds `level= occurrences= claps= slow= replays= clip_missing= behavior=`.
Since 2026-11-04 every value is a param (ECHO-003): `echo.*` in the echo build, `whisper.*` in the whisper build, with
`PARAM LIST|GET|SET|DUMP|SAVE|LOAD|RESET` as on the Node (also by radio: `NET <name> PARAM ...`). The defaults are in
`EchoApp.h` (Gate) and `Whispernet.h` (Values), the paths in `EchoApp::configureParams` and
`Whispernet::describeParams`; `PARAM DUMP` lists the running ones. Saves share the Node's NVS namespace under the
modes' own ids: a mode loads only its own, and PARAM RESET in any mode clears every mode's. ECHO GATE and WHISPER
GATE stay as shorthands for the same fields.

Whispernet's thresholds follow the room (2026-11-04, `whisper.adaptive`, on by default): the onset stands at
`whisper.room_factor` times the room's quiet level, learned while no phrase runs and the board does not play (it
falls within `whisper.room_fall_ms`, rises over `whisper.room_rise_ms`), never under `whisper.onset`; release and
floor keep their ratio to the onset. WHISPER STATUS shows `room=` and `onset_now=`.

The whisper band (2026-11-05, off by default, `audio/BandBalance.h`): `whisper.level_band 1` makes the level (onset,
release, the room's learning) follow 1.5-4.5 kHz instead of the full band; `whisper.timbre_check 1` makes the timbre
module read how many dB the 200-700 Hz band stands over the room's (learned with it) and pass a phrase whose median
is at most `whisper.low_max_db`, in place of the flatness range (`flat=` in the WHISPER phrase line then prints that
excess). From the labelled recordings, not yet heard on a board (research/whispernet.md, 2026-11-05).

Echo cancellation (2026-11-04, `whisper.aec`, off by default): the whisper build writes the speaker in lockstep with
the mic (`DuplexStream`, no writer task, TONE refused), so the speaker runs a fixed `whisper.aec_delay` samples
behind the mic (1066 on E5); `EchoCanceller` takes the board's own output out of the mic before anything else hears
it (~10-11 dB on E5). `whisper.listen_while_playing` then lets the board keep listening during its replay once the
cancellation reaches `whisper.listen_erle_db`. `WHISPER AEC CAL` plays 0.4 s of noise and prints mic and output for
`tools/bench/aeccal.py` (the delay); `WHISPER AEC NOISE <ms>` plays noise to train it; WHISPER STATUS shows
`aec_erle_db=`, `aec_peak_tap=` (32 when aligned), `aec_delay=`, `short_writes=`, `refills=`.

By radio from a USB Node: `NET <name|*> OTA ...` (the way back to the Node image), `NET <name> ECHO STATUS`,
`NET <name> NET PING`. The shell is not a gateway (no NET to other boards from it). Its boot line
`ECHO boot ... ring_bytes=... largest_block_before_ring=... net_started=1` gives the memory numbers.

Whispernet (2026-11-01, ECHO-002; `esp32dev-whisper`, the same shell at 24 kHz): a whisper heard is whispered back
after the board's own delay D (400 .. 2000 ms, from the chip id; `delay_ms=` in the boot line). The mic runs through a
2 s delay line (96 KB, `whisper_bytes=` in the boot line, `ECHO ERR whisper_alloc_failed` when the heap had no such
block) that the amp streams continuously, silent while the gate is shut. A phrase (onset to release, gaps under 300 ms
bridged) is judged while it runs, 300 ms in and every 100 ms after: its level P90 between `floor` and `loud` and its
syllable modulation at least `mod`; the first passing check asks Behavior (no idle call, no wait, no jitter; the echo
room's level and rest), and an answered phrase is passed from its start. A failing check shuts the gate, a phrase once
louder than `loud` stays shut to its end. Detection keeps running while the board plays (it hears its own replay).
The rule is `src/behavior/WhisperGate.h`, the values code defaults in `Whispernet.h` (from the synthetic set, to be
tuned on the desk); `native-whisperreplay` runs the same chain and gate on WAV files, on the whisper board's history
geometry and from the shipped `whisper.*` values (`src/detection/EchoProfiles.h`; the flags override; the synthetic set
reads ~16 dB above the desk's mic: `--level-db -16`). `native-echoreplay` is the echo room's (2026-11-05).

```text
WHISPER STATUS            delay_ms phrases whispers checks asked answered opens gated_ms replays gate_open
                          fifo_wait fifo_dropped underruns line_bytes (also after each ECHO STATUS)
WHISPER GATE [onset=] [release=] [floor=] [loud=] [mod=] [delay=MS 400..2000] [gain=] [on=0|1]
                          live values (Strength16 levels; not saved)
```

Lines: `WHISPER heard after_ms= level_p90= mod= decision=` when a phrase first passes. TONE is silent in this build
(the stream has the amp). By radio: `NET <name> WHISPER STATUS` / `WHISPER GATE ...`.

## Runtime gate chain

One occurrence becomes one `OccurrenceVerdict` (`src/detection/evaluation/OccurrenceVerdict.h`),
rendered by `makeVerdict()` at the end of inspection (`src/detection/inspection/VerdictProjection.h`):

```text
accepted          the detector emitted an accepted Occurrence
proposalMatched   the inspected occurrence met the plan's requirements
supportMatched    the support requirements passed (the shipped plan: contrast, amp, and since
                  2026-10-26 shape: >= 3 band bins with 2 steps up, so a plain chirp is rejected;
                  modules[] in makeTonalPulseScalarProfile(), src/detection/DetectionProfile.h)
valid             the verdict is a usable pattern result
behaviorEligible  ResonantBehavior lets it trigger a reaction now
```

The first four are verdict fields, decided in detection. `behaviorEligible` is decided in
`src/behavior/ResonantBehavior.*` from the verdict and the behavior timing (wait, refractory,
self-suppression, idle, rest) and, since 2026-10-30 (BEH-008), the level automaton: a level counted from the
verdicts (FieldState is no longer read); a heard train is answered with p = level / chain_length (counted first)
after the 100 ms wait plus a random window of answer_spread_ms that shrinks as the level rises (`behavior.spread_shrinks 0` keeps it full)
(`decision=declined_by_level` otherwise), a pending answer is dropped with 1 - p when another train comes
(`yielded`), at chain_length the node rests (`rest_level`). RB STATUS shows `behavior.level`, `behavior.declined`,
`behavior.yielded`. `behavior.chain_length 0` switches it off. Since 2026-10-30 (BEH-009) Behavior also owns the
hop train's base bin (0..3 on the 8-bin band): seeded from `output.hop_rotation` (the roster at boot, a stored or
set value over it), it moves one bin toward the base last heard on each answer (the verdict's heard lowest bin) and
jumps to a random base at the level's rest; RB STATUS `behavior.base_bin` / `base_heard` / `base_glides` /
`base_scatters`, the boot line `RB signal ... base=`. The glide is config (`BehaviorGateConfig::baseGlide`), not a
param. `ResonantBehavior::BehaviorDecision` lists every
reason a valid verdict is not acted on; the Node prints it as `decision=` in the event log.
Older docs name the first two `patternAccepted` and `patternMatched`; same gates.

## Where do I change this knob

```text
detector thresholds, timing       PARAM SET detection.scalar_* (live)   defaults: DetectionProfile.h
listening band                    PARAM SET detection.band_*             defaults: RuntimeDefaults.h (kDefaultNetworkBand*)
inspector medium limits           PARAM SET detection.amp_medium | contrast_medium
shape rule (hop train only)       PARAM SET detection.shape_*            defaults: DetectionProfile.h (module 2)
answer timing, idle, rest         PARAM SET behavior.*                   defaults: BehaviorProfile.h (shippedNodeBehavior)
hop train, idle announce, silent  PARAM SET output.*                     defaults: RuntimeDefaults.h, ResonantNodeSignalComposer.h,
                                                                         NodeRoster.h (rotation)
light: colours, dip, floor        PARAM SET light.*                      defaults: ResonantNodeLight.h
radio                             PARAM SET node.radio_enabled
tone level                        I2S_TONE_AMPLITUDE (build flag / RuntimeDefaults.h)
chirp frequency                   CHIRP_FREQUENCY_HZ (platformio.ini)
pins, I2S slots                   BoardConfig.h
startup quiet threshold           NodeBaseline::Config::quietThreshold (ResonantNodeBaseline.h)
Analyzer detector knobs           PARAM SET detection.scalar_* (per run, applied at SEQ start)
host replay overrides             --set detection.<path>=<value> (.pio/build/native-replay/program --help)
```

Live changes are lost on reboot unless `PARAM SAVE`d. Changing a default header is a tuning pass
with its own log entry, not a drive-by.

## Bench workflow

Run SEQ tests with `tools/bench/seqrun.py`, compare runs with `tools/bench/seqcmp.py`, build
replay corpora from RAW captures with `tools/bench/rawcorpus.py`. Hardware evidence is committed
on the `bench` branch, checked out as a worktree at `bench/` (its `README.md` has the session
layout). A gate result cites a `bench/sessions/...` path, never a run that only exists in `logs/`.

Trying the trill (a cricket-like start of the call, `output.hop_trill_*`, "Param reference (Node)"; sound-layer work
in `docs/roadmaps/roadmap-0-steps.md`, step 24): apply the `pretryout_cricket` preset (`nodepreset.py pretryout_cricket ...`, "Presets") to
every board that plays, and `pretryout_glide` to undo it (it sets the trill to 0 pulses). Nothing is saved. `pretryout_cricket` also sets
`detection.scalar_release_debounce_ms 20` so the call stays one sound across the trill gaps: that is a detection
param, kept on purpose (decisions/2026-11-17-sound-layer-may-set-detection-params.md), part of the trill and not a free choice. To read its effect on hearing, `tools/bench/callmatrix.py`
runs the field cell by cell, one call (preset) and one frequency window at a time, through the gateway and reports the
detection rate per call and window (usage in the file's header); commit the session to `bench/sessions/...` and cite
it. A trill that lowers the rate against `pretryout_glide` in the same window is a detection-side problem, not only a sound
choice. The whole call, trill included, has to fit the 6 s output span and the node's boot check.

The standing board check after a change is `tools/bench/nodecheck.py` (the Nodes, 26-27 checks on 2026-11-06) and,
for Analyzer output, `tools/bench/analyzerab.py` against the last A/B set.

One board at a time (a new or reworked board, the per-board check before a case): `tools/bench/nodecheck_one.py
--node R1=COM3 --gw E0=COM12 --source E2 --out bench/sessions/<folder>`. Only the board and a radio gateway on USB;
a Node in earshot plays the chirps for `SELFTEST external` by radio. It mutes every node that answers a ping and puts
each back, and leaves the board as found. It skips what is the same firmware on every board (the RB STATUS key set
against a reference, the answer path with an Emitter's trains): those stay in `nodecheck.py` after a firmware change.

## Source map

```text
src/detection/      profiles, detectors, features, occurrences, inspection (+ makeVerdict), field state, DetectionRuntime
src/detection/analyzer/   pure Analyzer types and rules only (no mode code)
src/behavior/       ResonantBehavior and BehaviorGateConfig
src/output/         OutputRequest.h (the request vocabulary: ChirpPattern, OutputRequest,
                    OutputLimits, OutputStatus; no device), SoundOutput, ChirpOutput, ToneOutput
src/audio/, src/hal/  signal chain and I2S input / output
src/net/            ESP-NOW frames for NET commands, NodeNet (transport), NetGateway (reply text layer)
src/modes/resonant|analyzer|emitter|echo/   per-mode command handling and wiring
src/modes/resonant/  the Node, split by role: ResonantNodeApp.cpp (boot, loop, pipeline, SELFTEST glue),
                     ResonantNodeParams (NodeParams: registry, NVS store, registration order; the Node's
                     apply per module, persistence, profile), ResonantNodeCommands.cpp
                     (serial and the command dispatch), ResonantNodeNet.cpp (radio), ResonantNodeStatus.cpp
                     (diagnostics); its parts: ResonantNodeCounters.h (RB tallies),
                     ResonantNodeBaseline (quiet-gated rebase), NetGateway (radio replies, src/net/),
                     ResonantNodeSelfTest (SELFTEST phases), ResonantNodeSignalComposer (band grid,
                     output.hop_* / idle call -> OutputRequest)
src/app/            board config, runtime defaults, roster, param ids, NVS store, serial
lib/ParamRegistry/  the param registry (no src/ includes)
test/, test/fixtures/   on-device and host suites, replay corpus
```
