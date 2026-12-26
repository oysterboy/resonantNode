# Drift review, 2026-12-20

```text
Status:  exploring (2026-12-20). Done the same day (PR #105 and after): P1, P5, B2's guide half; step 31
         closed on the room runs (O4). 2026-12-26: A1's counts, A2-A7, P2, P3, P6, O3's rule, O4. Owner answers 2026-12-20 under B2, O4 and X2. The tryout's wrap-up
         (issue #104) runs first and is not touched by anything here
Lab:     four read-only reviews at main 267c1d9 and bench 5850a36, one area each (architecture: spec, decisions,
         roadmaps and status vs src/; bench scripts: tools/ and the session scripts on the bench branch vs the guide
         and the firmware; presets: tools/bench/presets vs the param registry, the docs and what the boards store;
         observation and bench data: the parsers vs the firmware's lines, the sessions vs
         decisions/2026-10-08-bench-data-in-repo.md). The main findings re-read in the cited code before being written
         down. CI helpers run: include_direction --strict 0/0, roadmap_ids ok, test_lists ok; readability.py did not
         run (lizard missing in the container). No build, no host suite, no board
```

A drift review, not a code review: it asks where the layers stopped agreeing (spec and code, guide and tools, presets
and registry, docs and bench data) since the 2026-11-05 review
(`architecture-and-code-review-2026-11-05.md`, its Part 2 the model). Correctness bugs met on the way are listed
apart (Part 5). Line numbers are as of 267c1d9 and will drift.

Short version: the architecture holds. Firefly sits in Behavior as decided
(decisions/2026-12-19-firefly-a-behavior-in-the-node.md), Behavior reads only verdicts and FieldState, the light's
cap is in src/hal, the onset table is in detection, no boundary is crossed. The drift is in the status docs, the
operator guide's tryout sections, the preset bookkeeping, the bench data's own rules, and tools that live only on the
bench branch. Most of it is the tryout moving faster than the docs, which is what the wrap-up is for.

## Timing: what goes when

```text
Before Mon 2026-12-21 08:30 (feeds #104 B, docs only)   P1, P2, O5's source map
After the takedown, docs                                 A1-A7, P3-P6, O2-O4, B5, B8
After the takedown, tools (no board needed)              B1-B4, B6, B7, B9-B12, O6
After the takedown, firmware (a step of its own)         O1, A8-A11, Part 5
```

Nothing here goes onto a board during #104: the room runs f62a763b and stays on it until the takedown.

## Part 1. Presets

- P1 (high) The guide says the boards store what they no longer store. `notes_manual.md:572-578` (layer 3 holds
  grain15, 14 values, "the whole stored state is the preset tryout-0-rc1"), "The tryout setup" (`:702-722`, the
  check `stored=` 14) and `:757` (a rebooted node "comes back on trill-taper-rise") describe 2026-12-08..12-11. Since
  2026-12-19 every board holds 33 values (R1 32): tryout-0-rc1, the short call (`output.hop_trill_pulses 4`,
  `trill_swell_pulses 0`), minimums 30 / 30, B's 550 / 1200, the node's onset table, its hop rotation
  (bench `sessions/2026-12-18-short-call/storeall_2026-12-19.log`, `2026-12-19-as-left/asleft.md`). Step 31.1 has it
  right. `tryout-0-rc1.preset:1,5` still calls itself the stored state. Fix the docs; the lab note will quote them.
- P2 (high) No preset captures the stored state, and no one place names the current presets. The guide's "In play"
  line (`notes_manual.md:655-688`, and the cheatsheet built from it) stops at g-rc2 (2026-12-14); `roomsetup.py:47-54`
  `SETUPS` is the de facto list, with firefly on rc2 while rc3 and fast-rc1 are reachable only by `--preset`. Fix: a
  preset (or a documented recipe: tryout-0-rc1 + storeall's values + `onset-tables-2026-12-19.json`) for the stored
  base, a `tools/bench/presets/README` with one current list pointing at `SETUPS`.
- P3 (medium) `pretryout_glide` is no longer the complete reference the guide (`:651-652`) says it must be: no
  `behavior.firefly*`, no `behavior.switch_*`, no `light.*`. Applied alone it leaves a live firefly run or switch rule
  in place. Add them at their defaults.
- P4 (medium) The 12-12 / 12-14 presets (0-rc1, a-*, b-rc1..4, c, e, f-rc1..4, f3, g-rc1..3, h) and g-rc5 rely on the
  newer params being at default. Safe through roomsetup (PARAM LOAD first, stored firefly 0); not through a bare
  `nodepreset.py` after a firefly or g-rc6 run. `nightrun.py:21-24` hardcodes the defaults for this reason and will
  drift with the next param (B7). Fix: a "missing params at shipped defaults" fill generated from the firmware, or
  the defaults added to each preset.
- P5 (low) Stale headers: b-rc5 (silently reverts b-rc4's idle light), b-rc1 ("as rc2" means tryout-0-rc1), glide
  (a doubled line; "light.* is not in any preset" false since 12-10), d-rc1 (`light.release_ms` is registered
  unconditionally, `src/modes/echo/EchoLight.h:88`). Two header styles; the README should fix one.
- P6 (low) Pruning: 75 files, 39 `pretryout_*`. Keep as history, but mark superseded in the README rather than delete.
- Checked and fine: every path in all 74 presets is registered, every value in range; every stated delta (firefly-rc3
  = rc2 with spread 1 %, coupling 40; fast-rc1, r-rc1, rc2, f-rc6, g-rc6) matches its diff; no capture contains an
  onset table (5d95421 holds); the fallback presets of decisions/2026-12-08-grain15-stored-rise-fallback.md exist.

## Part 2. Observation and bench data

- O1 (high) The field timeline counts firefly beats as answers. `ResonantNodeApp.cpp:915-919` logs every non-idle
  call as kind `A` with `_eventHeardHz`, set only when a heard pattern is consumed (`:1051`); clock calls, SelfTest
  and `RB CALL` land there with a stale heard pitch. `fieldtimeline.py:155-162, 209-214` then reads a firefly run as
  one endless chain (bench `2026-12-19-cr-new-detection/firefly_join/events.csv`: 1200 `A`, 1 `I`). Step 31.2 names
  this tool as the gate's instrument. Fix in firmware (a kind of its own, or the source in the event) plus the parser;
  after the takedown.
- O2 (high) The firefly sync figures (12 nodes within 256 ms after 8 s, unison to ~35 s, longest silence 2.0 s;
  `cr-new-detection/notes.md`) come from no kept script. Write the beat-spread / unison / silence analysis as a tool
  and re-derive them from the events files before they go into a lab note as results.
- O3 (high) The bench data decision lags practice. No `session.json` since 2026-10-29 (113 sessions), so `index.csv`
  stops there; `baselines.csv` stops 2026-10-22 (no lr2, new-detection or room baseline); firmware hashes are in prose
  where they exist (none in `2026-12-08-noise-widen`, the `pitchmap-*` sessions, the nine `2026-12-08-timeline-*`);
  `fieldtimeline record` writes no build hash. Its "revisit at ~50 MB" is long passed (680 MB tracked, 110 MiB
  packed); `2026-12-11-room-reach` is 385 files, 69 MB, nine days of mixed work. Proposed: a new decision for room and
  field sessions (minimum: notes with a firmware line, one topic per session), no backfill; the build hash into
  `record.txt`.
- O4 (medium) `firefly-sync.md` still says "nothing measured", "code as it stands is 6f4775c", the bench plan "not
  run". The room contradicts its model (join wake, K 3, dark 15 s ends every chain; the room's `firefly_join` never
  fell silent) and confirms the coupling threshold (±2 % needs ~30 %). Neither is in the note. Step 31: still "the host
  build", 31.2 without a progress line, its onset lags (64 / 172 ms) the before-figures (after the R12 click fix 54 /
  158 ms, `short-call/notes.md:222-229`), and its gate "every chain ends" against the note's own "Targets" (a chorus
  that never ends is a finding). Step 30 [NEXT] with grain15 stored, 18 and 25 TODO with past dates, 28 "by 11-30",
  the status log's last entry 2026-12-07. The wrap-up's to close; the gate of 31 needs the owner's word.
  Owner 2026-12-20: close step 31 on the 2026-12-19 room runs; what follows is a new step after the takedown (done
  2026-12-20, issue #103).
- O5 (medium, for #104 B) Material that is only in session notes and commits, with its sources:
  R1's Puya flash drops NVS writes in QIO, DIO images only (`cr-new-detection/notes.md`, "R1 fixed by USB"; not in
  decisions/2026-10-09-flash-qio80-and-i2s-sample-clock.md); the as-left SELFTEST (quiet_boot after OTA boots,
  own_chirp_suppressed on R1 R4 R9; `2026-12-19-as-left/asleft.md`); a busy pitch group silences the others (the
  8 s block; `cr-new-detection` "Two groups"); radio and power (R7 at the WiFi edge, R2 dropping PARAM SET bursts, the
  gateway hang 2026-12-17 23:12-23:27, 12 V / 6 A, R8 after the solo; `room-reach/notes.md` ~250, ~488-590); room
  conditions (traffic noise, R7's speaker 4-7 dB low, R9 weak at R10; ~297-352, ~467); the public days on echo D,
  tuned live and not saved (`room-reach/notes.md:90-200`); the calibration lineage to the onset tables (~591-800); the
  firefly verdicts (bench a97f8cb, 29978ed, 87b9c01, 67bf786); the preset headers and main 2b1982d..267c1d9.
- O6 (medium) `logcomplete.py:43` matches `NET node=(E\d)` and cannot see R1-R12; its `--gateway E3` and chainlog's
  `--quiet E3` example are pre-room (the gateway is E0).
- O7 (medium) The room ran firmware not on main: the jingle image 859a3a06 (gateway a7a18e54), 2026-12-15, from
  `claude/vigilant-thompson-er71qo` (`room-reach/notes.md:204`). Neither hash resolves here. Either merge or tag that
  branch so the lab note's hash can be checked out, or say in the note that it is a side branch.
- Fine: every `sessions/...` path cited in docs/, src/ and the presets resolves; chainlog, boardview and hearmatrix
  pass `clock_*` / `source=firefly` through (they ignore `clock=` / `phase=`; boardview shows no `firefly.*`). The
  rest-switch logs as `M s`, the same as a scatter (low).

## Part 3. Bench tools

- B1 (high) The LOG-001 workflow (`tools/logging/`, the one CLAUDE.md "Tuning" and `notes_manual.md:139` point at)
  sends `PARAM STATUS` and `PARAM key=value` (`run_log001_campaign.ps1:230-237, 431, 654`;
  `create_log001_batch_scaffold.ps1:110, 158`); `ParamCommands.cpp:68-140` answers both with a usage line, which the
  scripts record as the applied tune. Also: output under `tools/logs/` is not git-ignored, file names start with
  `+ ` / `++ `, the README names no env (an lr2 board needs `esp32dev-lr2-analyzer`). Rewrite on seqrun + netparams,
  or retire and point CLAUDE.md elsewhere. `gate5b.sh:15`, `bandcheck.sh:14-16` use the same dead syntax: retire.
- B2 (high, board safety) otaserve's lr2 guard checks only `--env` (`otaserve.py:57-62`); with `--dir` any `node.bin`
  is served, and `:93` prints `NET * OTA ... node.bin` there and under `--allow-any-board`, against its own help.
  `notes_manual.md:752` (30.4's way back) prescribes `--dir` plus `NET * OTA`, against the guide's one-node-at-a-time
  lesson (`:315`, 11 of 12 failed with `NET *`). Print the otaeach line instead, warn in `--dir` mode, rewrite the
  fallback lines with otaeach.
  Owner 2026-12-20: the guide now (done 2026-12-20: the fallback goes through otaeach.py), otaserve.py after the
  takedown.
- B3 (medium) `asleft.py:61` (bench branch) asks `NET Rn NET STATUS`; `RemoteCommandPolicy.h:28-35` allows only
  `NET PING` by radio, so no reply (`asleft.log:62`) and the table's radio column was not filled by the script.
  `NET PING` returns the counters. Fix before promoting.
- B4 (medium) `nodepreset.py:179-205` parses PARAM DUMP itself and keeps `gap=1` lines (`NetGateway.cpp:159`): a cut
  value can enter a captured preset. Use `netparams.dump()`.
- B5 (medium) The guide's standing check after a change is `nodecheck.py` (`notes_manual.md:953`): three Nodes and
  an Emitter on USB, the D-AMP desk. The room's check is asleft. Mark nodecheck desk-only; asleft the room check.
- B6 (medium) Promote from the bench branch, on netparams and inside CI: asleft (B3), roomcap + baseline + analyse
  (the guide already points into `room-reach/scripts/roomcap.py`, `:403`), nightrun as a generic preset-night runner
  (no hardcoded runs, gh path, firmware SHA or auto-push), storeall's onset-table restore (the JSON's `_about` points
  at it; tools/ has no way back).
- B7 (medium) See P4: nightrun's hardcoded defaults.
- B8 (low-medium) CI runs `test_shapesurvey.py`, `test_netparams.py`, `test_roomsetup.py` (`build.yml:102-106`);
  neither test/README nor CLAUDE.md "Before you commit" lists them.
- B9 (low) Hardcoded paths and ports: `maxdurnoise.py:22`, `soakcycle.py:57` (a user's Downloads folder),
  `qualify.py:19`, five `.sh` files (`Scripts/python.exe`), `nightrun.py:20`, `roomsetup.py:126` (`COM14`).
- B10 (low) D-AMP leftovers: `benchlib.py:27`, `cellrun.py:31` stamp "stock D-AMP 3 W / 8 ohm" into session.json;
  `qualify.py:1` "one D-AMP board" (it flashes lr2); `whisperband.py:13` names `esp32dev-whisper`.
- B11 (low) `roomsetup.py:115-120` without `--log` writes into the newest bench session folder; `hearmatrix.py:78`
  an invalid escape; `tools/sim/firefly.py:577` `--max-occ-ms` 450 against the presets' 550.
- B12 (low) Duplication and dead tools: three `read_token` copies (otaserve, otaeach, otafail); room-reach's
  `setparams` / `setnode` / `restore` / `muteall` set without read-back (what netparams replaced); `nodegroup_interim`
  could be `nodegroup.py --report`. Retire candidates (no reference outside archived docs or October sessions):
  gate5b, bandcheck, hopcand, hopday2, sweepcheck, serialwatch, import_session, nodecount, pairmatrix, netcheck,
  keycensus, basechains, chordcheck, chordmix; archive with their sessions otafail, radioload, whisperband,
  lightmatrix, maxdurnoise, soakcycle. Keep fixture2header (test_shipped_profile uses it).
- Fine: every param path in tools and session scripts is registered; no real secret in any script or bench file
  (every `token=` a placeholder); all scripts parse; test_netparams and test_roomsetup pass.

## Part 4. Architecture, spec, roadmaps

- A1 (medium) Three param slots left: the Node registers 19 + 35 detection / behavior plus the rest, 109 of
  `kMaxParams` 112 (`test/test_param_commands/test_main.cpp:79`); `implementation-status.md:27` and
  `lib/ParamRegistry/src/ParamRegistry.h:104` say 106, the test's comment (`:80`) "behavior 25". The cap has refused
  params silently once (the light dip until 2026-12-19). Fix the counts; raise or make the overflow loud before the
  next params.
- A2 (medium) OUT-007 (the light) and OUT-008 (the dip) read TODO (`roadmap-output.md:89, 137`); both are built,
  the dip the shipped default (decisions/2026-12-08-idle-call-announced-by-light.md). OUT-008 to the archive; OUT-007
  PARTIAL (no `LightOutput` as its text has it); a light row in the status table.
- A3 (medium) `implementation-status.md`'s hardware rows: "D-AMP (default build)" (the default is esp32dev-lr2),
  lr1 "not yet on a board", lr2 absent, "five boards (E1-E5)". `roadmap-hardware.md:35, 60, 85`: HW-001, HW-004 TODO,
  the roster "lists E1-E5" (it lists R1-R12 and E0).
- A4 (medium) BEH-013 "not yet in the room" (`implementation-status.md:25`, `roadmap-behavior.md:260`, step 31's
  header); the room ran it 2026-12-19 (see O4).
- A5 (medium) `docs/decisions/README.md` misses 2026-11-13 light colour model, 2026-11-13 light cap in HAL,
  2026-11-15 node light one colour, 2026-12-18 onset per pitch; its 2026-10-13 row says "not yet implemented"
  (the cap is in `src/hal/PixelStrip`).
- A6 (low) The pitch-switch rule (f62a763, `behavior.switch_*`) has no roadmap ID and no decision. Defaults keep the
  old behavior; a line under BEH-009 / BEH-010, a decision if the room keeps it.
- A7 (low) `myspec.md` §7 has no word on the light (an actuator beside SoundOutput, composed by the Node from
  Behavior's state, the cap in hal); §7.3 stands before §7.2; the header's date context is stale.
  `roadmap-behavior.md` "Current focus" (2026-10-29) and `roadmap-output.md:190` (2026-11-11) stale.
- A8 (low) Step numbers in src comments (CLAUDE.md): `src/output/BroadbandBurst.h:7`, `ToneOutput.h:53, 61`,
  `TrillShape.h:7` (point at OUT-006). readability.py's line H: 3 / 12 by its own regexes (0 / 0 on 2026-11-06);
  "as before" in `BehaviorProfile.h:70, 73` and the newer param comments; `BoardConfig.h` "14 pixels since
  2026-11-18 (owner; ...)".
- A9 (low) `src/app/NodeRoster.h:8-18`: the header describes five boards and rotation 0..3; the table has 17 entries
  and `output.hop_rotation` runs 0-1023.
- A10 (low) `RB EVENTS` is registered (`ResonantNodeCommands.cpp:35`) and in the guide, not in the `RB CMD:` help
  (`:89-99`).
- A11 (low) `a.out` (an x86-64 ELF) is tracked at the root since 784f8de (2026-11-04). Remove.
- A12 (low) `tools/ci/readability.py` exits 1 when lizard is missing; CLAUDE.md says it never fails. Either make the
  lizard half optional or name the dependency (`lizard==1.24.3`) next to clang-format in CLAUDE.md.
- Checked and consistent: the firefly decision (no mode, no env, a pure class, ids appended, spec §6.1); the onset
  per pitch decision (`ScalarTransientConfig.h:36-83`, `ScalarTransientDetector.cpp:362`); the retired params gone from
  src, guide and presets; every registered path in the guide and every guide path in src; owns / does-not blocks on
  the new classes; LoopWatchdog Node-only, fed in the OTA waits.

## Part 5. Possible bugs (code read only, not on a board)

- X1 The light can stay dipped under firefly. `ResonantNodeApp.cpp:832` sets `idleCallCanCome` without the clock;
  `ResonantBehavior.cpp:453-454` holds the idle call while the clock is awake or dark, but the light schedules its dip
  from `idleNextAtMs`. If the idle time passes in that window the light sits at `idle_dip_pct` until the clock sleeps.
  Unlikely at 30 s idle against 15 s dark. Fix: and the clock asleep.
- X2 A held switch and a wander in one idle call. `ResonantBehavior.cpp:458-462`: with `switch_on_idle` and
  `band_per_node`, `scatterBase()` is followed at once by `wanderBase()`, which redraws the bin if no train was heard
  since the last idle call; two moves counted, the switch's pitch lost.
  Owner 2026-12-20: a bug; the held switch is the only move on that call. Fix after the takedown, as a firmware step
  of its own.
- X3 `switchPending` survives `resetState()` and turning `switch_on_idle` back to 0; harmless while the idle call is
  off.
