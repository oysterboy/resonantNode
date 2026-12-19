# The short call in the tryout room (prepared 2026-12-18, not run)

Plan: docs/research/firefly-sync.md on main, "Bench check plan: the short call in the tryout room". Part 1 (reach) is
`scripts/shortreach.sh`: nightreach.py from the room-reach session, three calls (L stored ~375 ms, S4 ~165 ms,
S4flat ~165 ms without the swell) at 2750 and 3000 Hz, onset per listener from `../2026-12-11-room-reach/
pitchcal_thr.json`, preset B's two values, R1 and R7 skipped. Live params only; each run ends with PARAM LOAD and mute.

Part 2 (onset lag) is `scripts/onsetlag.py` (written 2026-12-18, not run; the report half tested on made-up data).
It needs the image with `start_ms=` / `heard_ms=` on the RB verdict line (branch claude/festive-knuth-9iswiv,
270dfdc or later) on R2-R12 by OTA. Per variant and caller: RB CALL, one broadcast `RB TRACE hold` (each node answers
with its millis t=), every node's tone trace, and the listeners' RB verdict lines by radio log (`RB log full`,
`node.radio_log 10`). Out: the onset after the sound's arrival at the same node (no radio in it, 8 ms resolution) and
the onset after the caller's call (through the hold times). `python scripts/onsetlag.py COM14 --out lag_<date>`
(about 11 callers x 3 variants x 6 calls; each call ~10 s with the trace reads: about an hour), then
`python scripts/onsetlag.py --report lag_<date>`. Ends with RB TRACE off, RB log minimal, PARAM LOAD and mute.
Risk: a radio log line is cut at 233 characters; an invalid verdict's line with reject= and failed= runs near that,
so a few could lose heard_ms (start_ms comes first).

## Replay estimate, no boards (2026-12-18, scripts/shortreplay.py, shortreplay.txt)

The 2026-12-17/18 room capture's clips (../2026-12-11-room-reach/room_2026-12-17c/clips: every caller's stored call
at 2000 / 3000 / 3500 Hz, recorded at R3, R8 and R11) through the host replay, as recorded (L) and cut to a 4-pulse
call (S4: the first four trill pulses, then the step and the room's tail), S4flat approximated by scaling the first
three pulse windows back up (x2, x1.5, x1.2: the swell's 0.5 / 0.67 / 0.83). Detection as the room runs it: the
stored preset's detection values, preset B's max duration 550 and amp medium 1200, each listener's onset per pitch
(pitchcal_thr.json), the listening window pitch +- 250 Hz. Margin: dB the clip can be turned down and still give a
valid verdict (near 0 by design: the onsets sit at 0.9 x the quietest neighbour).

Replay built with g++ in a cloud container (the PlatformIO registry was not reachable there), from main at 270dfdc:
`g++ -std=gnu++17 -O2 -I test/native_shim -I include -I src -I lib/ParamRegistry/src -D BUILD_VERSION=\"0.4.0\"
-D CHIRP_FREQUENCY_HZ=3200 -D HOST_REPLAY=1 src/host/*.cpp $(find src/audio src/detection -name '*.cpp' -not -path
'src/detection/analyzer/*') lib/ParamRegistry/src/*.cpp -o replay` (the native-replay env's sources and flags).

| Pitch | Steps | Pairs | Valid L / S4 / S4flat |
|---|---|---|---|
| 2000 | 1 | 9 | 9 / 8 / 9 |
| 2000 | 2 | 4 | 2 / 1 / 2 |
| 2000 | 3+ | 9 | 5 / 3 / 5 |
| 3000 | 1 | 9 | 8 / 4 / 7 |
| 3000 | 2 | 5 | 0 / 0 / 1 |
| 3000 | 3+ | 10 | 0 / 0 / 2 |
| 3500 | 1 | 9 | 9 / 5 / 7 |
| 3500 | 2 | 5 | 3 / 1 / 3 |
| 3500 | 3+ | 10 | 1 / 0 / 3 |

- L agrees with the room: 8 / 9 neighbours and nothing beyond at 3000 Hz (the boards tonight: 85 / 26 / 2 % with the
  onset per listener, thr4_2026-12-18-B3000).
- S4 as the composer would play it (swell 3 of 4 pulses) loses about half the neighbours at 3000 and 3500 Hz: three
  of its four pulses are below full level, so the occurrence above the onset is short (87-200 ms) or never opens.
- S4flat keeps the neighbours about as L does (9 / 7 / 7 of 9) and gains some far pairs (3000 Hz 3+: 2 of 10, 3500 Hz:
  3 of 10, against 0 and 1). The gain may be the approximation (the scaled windows carry the room noise and the
  previous pulse's echo, x2 on the first): the room run measures the real S4flat.
- What it does not say: room reach on another night, the composer's own S4 pulse lengths (25, 22, 18, 15 ms against
  the cut's 25, 24, 23, 22), the chord.

## Room results (2026-12-19 night)

Boards: R2-R12, R1 (jingle) and R7 (weak speaker) left out. Onset per listener from the seven-point calibration
(../2026-12-11-room-reach/pitchcal7_thr.json, calthr with the pair median), preset B. Nothing stored.

### Part 1, reach (02:13-03:13, firmware 8cba7e7a, short_2026-12-19-*)

| call | 2750 Hz, heard 1 / 2 / 3+ steps | 3000 Hz |
|---|---|---|
| L (stored, ~375 ms) | 96 / 44 / 9 % | 81 / 22 / 2 % |
| S4 (4 pulses, ~165 ms) | 15 / 0 / 0 % | 25 / 0 / 0 % |
| S4flat (S4 without the swell) | 73 / 22 / 7 % | 68 / 12 / 4 % |

- S4 is lost almost everywhere (replay estimate: about half). S4flat keeps about three quarters of the neighbours
  (estimate: as L) and reaches no farther than L.
- S4flat's lost neighbours are mostly duration_too_short at ~40 ms (48 of 81 rejects at 2750 Hz): over the onset
  for too short a time. The onsets were calibrated on L at 0.9 of a neighbour's median peak; a short flat call has
  little time above that. The same mechanism loses L's few neighbours (room-reach notes, "Seven points").
- The run took 60 min, not 25-30.

### Part 2, onset lag (03:16-03:47, firmware cea7dd63 = 8cba7e7a + start_ms / heard_ms, lag_2026-12-19)

L and S4flat only (S4 is hardly heard), 2750 Hz, 6 calls per caller, 117 of 120 calls with every hold and trace.

| call, steps | valid verdicts | onset after arrival, median (p10-p90) ms | onset after call |
|---|---|---|---|
| L 1 | 153 | 172 (88-1076) | 196 (98-1201) |
| L 2 | 50 | 212 (176-953) | 220 (188-1032) |
| L 3+ | 33 | 196 (103-925) | 220 (111-1286) |
| S4flat 1 | 106 | 64 (10-1154) | 70 (11-1216) |
| S4flat 2 | 18 | 50 (7-54) | 61 (53-1258) |
| S4flat 3+ | 12 | 82 (71-752) | 95 (80-810) |

- The detector's onset sits ~170-210 ms into L (the swell: the onset is crossed late) and ~50-80 ms into S4flat.
- R12 as listener has a median of 1135 ms (29 verdicts), against 124-183 ms for every other listener; without R12,
  L 1-step is 162 (86-590). The long tails (p90 up to ~1.2 s, both variants) are not explained yet: either the
  arrival window (first 10 dB rise in the trace) or a verdict matched to the wrong call. Look before reading the
  spread as the detector's.
- Desk model on the measured reach (tools/sim/firefly.py from claude/festive-knuth-9iswiv, defaults: period 2000 ms,
  eps 0.15, lag comp 1.0, seed 1, one seed only):
  - S4flat 2750 (--train-ms 165): order parameter r 0.59, rounds with every node within 450 ms 27 %, locked from 16 s.
  - L 2750 (--train-ms 375): r 0.88, every node within 450 ms 25 %, round spread median 515 ms, locked from 206 s.
  - S4flat chorus (--excited 3 --rest-ms 15000 --lock-ms 400): 20 chains, median 14.1 s and 10 nodes, unison reached
    in 10 %, 17 of 20 ended within 30 s.
  The model's lag compensation is not yet set from the measured onset (L ~170, S4flat ~60 ms).

### S4flat with shorter duration minimums (2026-12-19 08:58-09:19, shortdur_2026-12-19-*)

Owner ok 2026-12-19. Same as short_ S4flat-2750 (seven-point onsets, B, 2750 Hz, one pass), one knob per round:

| round | heard 1 / 2 / 3+ steps | extra |
|---|---|---|
| S4flat, minimums 70 / 60 ms (short_, 02:13) | 73 / 22 / 7 % | 0 |
| min duration 30 (d30) | 67 / 19 / 6 % | 0 |
| + min release coverage 30 (d30c30) | 83 / 25 / 9 % | 16 |
| L, for reference (short_) | 96 / 44 / 9 % | 2 |

- Min duration alone moves the rejects from duration_too_short to coverage_too_low (60 of 68): no gain.
- With coverage too: neighbours 83 %, far 9 % (as L), but 16 detections above the calls played (room noise or doubled
  detections), from 0. Still lost: R3 -> R4, R5 -> R2, R11 -> R10 (0/8), R5 -> R3 / R4 and R8 -> R6 half.
- The time checks bring back about a third of the lost neighbours; the rest is the onset's headroom under a short
  call's level (a calibration on the held level, measured with the short call).

### The held level, from the onset-lag traces (2026-12-19, no sound: lag_2026-12-19/calls.jsonl)

RB TRACE is the raw mic at the call's pitch, 8 ms windows, 0.5 dB steps (audio/RoomCapture.h), not the detector's
scalar. Per listener and call (R12 left out, see above):
- The scales line up: the verdict's strength against the trace's peak, 345 verdicts, 0.80 dB per dB, residual 0.8 dB.
- Peak minus the level the call stays over for T ms (windows above, counted, not necessarily joined), median (p90):

| call | T = 40 ms | 100 ms | 160 ms |
|---|---|---|---|
| L | 2.5 (4.0) | 4.5 (6.5) | 6.8 (8.5) |
| S4flat | 3.0 (5.0) | 6.5 (8.0) | 9.5 (12.0) |

  The same at 1, 2 and 3+ steps (within 1 dB): a call has the same shape near and far.
- The onset at 0.9 of the peak is 0.9 dB under it; the time checks want ~60 ms over it, which a call holds about
  3.5-6 dB under its peak. Hence the late crossings and the too-short rejects.
- Near and far calls lose the same dB from peak to held level, so a threshold between the neighbours' held level and
  the far nodes' held level keeps today's 4-6 dB separation, and a far call that pokes over it at its peak is too
  short over it: the time checks then reject it.

Plan (for the owner):
1. Firmware, diagnostic only: `RB level` also prints `held=`, the level the detector's own scalar stayed over for
   scalar_min_release_coverage_ms in that second. The calibration runs log it as they log peak= now; no RB TRACE run
   per pitch (31 min per pitch and call).
2. calthr: the same rule on held= instead of peak=.
3. Calibration with S4flat (firefly's call, minimums 30 / 30) and with L (tryout minimums), 2500 / 2750 / 3000 Hz
   first, one pass per call and pitch: about 1 h 15 min with sound.
4. Test each call with its own table, as short_ (2750 / 3000): ~40 min. Both tables within ~10 % of each other: one
   set serves both calls.

## Calibrated on the held level (2026-12-19, 10:17-12:00)

Firmware 01d3e3f0 (R2-R12 except R7, which stayed on cea7dd63 and is skipped). Run:
`../2026-12-11-room-reach/scripts/heldcal_2026-12-19.sh`, log `heldcal_2026-12-19.log` there. One pass per pitch
(8 calls per pair), `calthr.py --held --one-pass`, tables `heldcal_S4flat_thr.json` and `heldcal_L_thr.json` (in
`2026-12-11-room-reach/`). S4flat ran with minimums 30/30, L with the tryout minimums. Nothing stored.

**Two tables or one?** Per node and pitch S4flat/L: median ratio 1.00, 21 of 30 within 10 %, the rest within
-16..+19 % with no sign either way (one pass of 8 calls; the repeat spread is about that size). One table serves both
calls; the difference is the duration, not the level.

Heard at 1 / 2 / 3+ steps (each call with its own table, against the peak tables):

| Call, pitch | Peak table | Held table |
|---|---|---|
| S4flat 2750 (30/30) | 83 / 25 / 9 | 92 / 65 / 24 |
| L 2750 | 96 / 44 / 9 | 96 / 88 / 22 |
| S4flat 3000 | 68 / 12 / 4 | 74 / 36 / 6 |
| L 3000 | 81 / 22 / 2 | 81 / 28 / 10 |

- At 2750 the held table fixes the near neighbours (S4flat lost only R11->R10 and partly R9->R11), but 3+ steps rise
  to 22-24 %: against the reach goal (clearly 0 beyond 1-2 steps) the thresholds are now too low. The held level sits
  4.5-6.5 dB under the peak, and taking 0.9 of it moves every threshold down by that much for far pairs too.
- At 3000 the same neighbours stay lost with either table: R3->R8, R8->R6, R10->R12, R11->R10, R12->R10. Their
  listeners already sit at the onset floor 2000; the call arrives in pieces (islands 4-9 ms, gaps up to 20 ms,
  rejects duration_too_short / coverage_too_low / longest_island_too_short). Not a threshold problem: room nulls at
  3000 for those pairs.

Next, for the owner: either keep the held measure but set the threshold nearer the held level (1.0 instead of 0.9,
or the midpoint to the 3+ p90 always), or stay with the peak tables and the 30/30 minimums for S4flat. 3000 Hz loses
five neighbour pairs to the room whatever the table.

**Held level ruled out, peak tables kept (2026-12-19).** The full held level as the threshold (margin 1.0 instead of
0.9) moves only R3, R8, R10 and R11, by 11 % at most, and leaves the 3+ step share over threshold at 20-25 % (R11
47 %). At those four listeners the loudest 3+ step call holds as high as the quietest neighbour (R3 2872/2872, R8
2560/2560, R10 2417 vs 2872, R11 2282 vs 2872), so no held-level threshold separates them; the 2750 test was not run.
The peak table at 0.9 sits above the held level, so a far call crosses it only briefly and the duration checks reject
it: the old calibration also filters far calls by how long they stay loud.

Owner's choice, 2026-12-19: one table for both calls, the peak table `2026-12-11-room-reach/pitchcal7_thr.json`
(median rule); S4flat keeps the 30/30 ms minimums (83 / 25 / 9 at 2750). The neighbour pairs still lost (R3->R4,
R5->R2, R11->R10 at 2750, and R3->R8, R8->R6, R10->R12, R11->R10, R12->R10 at 3000) are room placement, not
thresholds. Nothing stored on the nodes.

**What gets stored (owner 2026-12-19: "wait for firefly then store all", firefly off, preset B included).** On
R2-R12 by radio after the firefly image: each node's onset table (`pitchcal7_thr.json`, seven points), the short call
(`output.hop_trill_pulses 4`, `output.trill_swell_pulses 0`), its minimums (`detection.scalar_min_duration_ms 30`,
`detection.scalar_min_release_coverage_ms 30`), preset B's two values (`detection.scalar_max_duration_ms 550`,
`detection.amp_medium 1200`), `behavior.firefly 0`. Script: `scripts/storeall.py`.

Why B goes with it: every calibration and test since 2026-12-16 ran with B on top of the stored tryout values (A:
max 450, amp_medium 1500); the table and the short call's 83 / 25 / 9 % were measured under B and are only known to
hold there. B was chosen on its own evidence: A-B-A-B by day 2026-12-17 (room-reach notes), one step 81-100 % with B
against 41-84 % with A; a call heard from one step stays loud longer (above floor+50 dB at 3000 Hz 508 ms at 1 step),
so a 450 ms max rejects neighbours first and far nodes never.

What B costs: the 450 ms max came from chords of answers (decisions/2026-10-29-max-duration-450-for-chords.md), and
its false-alarm check with music and speech playback (bench_audio.wav) ran at 450, not 550. Room quiet counts with B
(2026-12-17 08:00-08:29, rush hour): 0 detections on every node; music at 550 is untested.

The alternative: keep A's 450 / 1500 stored and calibrate the table again under A (one pass per pitch, about 70
minutes for seven pitches, then a test at 2750 and 3000), accepting fewer neighbours heard by A's day result. Or
store B now and run the music playback check at 550 on the desk before the next public run.

## R12's 1.1 s onset lag was the measurement (2026-12-19, evening)

Owner checked R12: it looks like the others (a step in the ceiling height, nothing that explains a second). The
traces show why: at R12 the mic level jumps for two 8 ms windows (16 ms, about 10 dB) about 1.2 s before the call,
then falls back; the call itself rises some 150 windows later. `onsetlag.py` took the first rise held for two windows
as the call's arrival, so it caught that click. The same click explains most of the long tails at other listeners.
What makes the click is not known (the radio command reaching the caller, or the caller's amplifier waking, are the
suspects; R12 hears it loudest).

Fixed: the rise must hold for four windows (32 ms); six windows give the same numbers. `lag_2026-12-19/report.txt`
recomputed from the same calls, no boards:

| Call, steps | Onset after arrival, median (p10-p90) ms | Before |
|---|---|---|
| L, 1 | 158 (83-211) | 172 (88-1076) |
| L, 2 | 201 (167-278) | 212 (176-953) |
| S4flat, 1 | 54 (8-115) | 64 (10-1154) |
| S4flat, 2 | 49 (7-53) | 50 (7-54) |

R12 as listener: 131 ms, like the others (69-183 ms). For firefly the spread is what counts: with the short call one
step's onsets fall within about 110 ms (p10-p90), not over a second; the onset jitter for the desk model is that.
