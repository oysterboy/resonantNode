# The short call in the tryout room (prepared 2026-12-18, not run)

Plan: docs/research/firefly-sync.md on main, "Bench check plan: the short call in the tryout room". Part 1 (reach) is
`scripts/shortreach.sh`: nightreach.py from the room-reach session, three calls (L stored ~375 ms, S4 ~165 ms,
S4flat ~165 ms without the swell) at 2750 and 3000 Hz, onset per listener from `../2026-12-11-room-reach/
pitchcal_thr.json`, preset B's two values, R1 and R7 skipped. Live params only; each run ends with PARAM LOAD and mute.

Part 2 (onset lag) needs the image with `start_ms=` / `heard_ms=` on the RB verdict line (main, branch
claude/festive-knuth-9iswiv) by OTA, and a script not written yet.
