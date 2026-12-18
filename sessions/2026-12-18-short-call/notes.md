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
