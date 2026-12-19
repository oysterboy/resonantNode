# Call and response on the new detection, toward tryout-b-rc5 (2026-12-19 evening)

Owner in the room. All twelve on 161f15e7 (R1 ffea9baa, same code), stored: tryout-0-rc1 + the short call S4flat,
minimums 30/30, B (550 / 1200), each node's onset table (R1 and R7 from 2026-12-19, room-reach notes), firefly off.
Setups by `scripts/crsetup.py` (stored params, then the setup's behavior values, live); logs by
`tools/bench/fieldtimeline.py record` per round.

The preset being worked toward: tryout-b-rc5 (one pitch, B's lineage). Running list of changes against the stored
state, all live:

1. One pitch: tryout-b-rc4's behavior values (3000 Hz, chain 30, spread 500, start 25, plateau 15, reach 125,
   blocked after heard 20 s, hold-off 0). Log `one_short/` (a few minutes, the short call).
2. The long call for call and response (owner: "why not the longer call?"): output.hop_trill_pulses 10,
   output.trill_swell_pulses 3. Log `one_long/`.
3. Answers later (owner: "reaction a bit too quick for call & response"): behavior.wait_after_heard_ms 0 -> 500.
   Log `one_long_wait500/`.
4. Slower at first, quicker as the chain builds (owner: "we don't have a setting for quicker responses during the
   chain?"): the delay moved into the part that shrinks with the level: behavior.wait_after_heard_ms 500 -> 150,
   behavior.answer_spread_ms 500 -> 1200 (spread_shrinks 1 on every node). Log `one_long_w150_s1200/`.
5. The field never fell quiet (owner: "chain length too long and wait after chain too short, they don't go quiet at
   all"): behavior.chain_length 30 -> 15, behavior.rest_ms 8000 -> 16000. Log `one_long_c15_r16/`.

**tryout-b-rc5 captured 2026-12-19 19:32 from R6** (`tools/bench/presets/tryout-b-rc5.preset`, 94 params, without
rotation, silent, the onset table, max_ma): items 1-5 above on the stored base. Read back from all twelve, 17 key
values each (call, minimums, B, wait, spread, shrink, chain, rest, range, start, plateau, firefly): all equal to the
preset except R1.

**R1's settings store does not keep new values.** R1 held min 70 / coverage 60 / max 450 / amp_medium 1500: the
values saved over USB in the afternoon (SAVE written=5, status=ok) were not there. Saving them again by radio
(written=6, status=ok) took its stored count from 21 to 15 and they still did not load; its onset table (saved
written=7 at 19:05) read 0 afterwards. Suspect: R1's NVS, full or damaged; the jingle image stored its piece there
on 2026-12-15 (not checked). R1 runs rc5 and its onset table live tonight; a reboot puts it back on whatever the
store still holds. Fix by USB: PARAM RESET, then the base and the table again; if that fails too, erase the NVS
partition.
