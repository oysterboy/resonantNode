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
