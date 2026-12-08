# 2026-12-08 night: loud noise, listening window widened (BEH-010 gate), nobody calling

`noiserun.sh`: tools/bench/falsealarm.py, seven RC2 nodes R1-R7 muted (they still detect), idle calls off,
Downloads/bench_audio.wav looped through the studio speaker at its usual volume, range 2500-3500 with a band per node,
20 min per block. Positions as the nodes stood (50 Hz grid, random seeds).

1. 20:54-21:14 `tryout_chirp_rc1` (grain15, `listen_widen_bins 1`: three 250 Hz slots around the own note).
2. 21:15-21:35 `trill-taper-glide-grain15` with `listen_widen_bins 0` (the own slot only), the BEH-010 params
   otherwise as in block 1.

| node | widen 1: false calls / invalid / rejects / s over onset | widen 0: false calls / invalid / rejects / s over onset |
|---|---|---|
| R1 | 0 / 1 / 14 / 14 | 0 / 0 / 11 / 11 |
| R2 | 0 / 2 / 25 / 25 | 0 / 0 / 6 / 6 |
| R3 | 0 / 2 / 44 / 40 | 0 / 0 / 29 / 27 |
| R4 | 0 / 3 / 91 / 82 | 0 / 0 / 60 / 53 |
| R5 | 0 / 2 / 27 / 25 | 0 / 0 / 20 / 17 |
| R6 | 0 / 1 / 11 / 11 | 0 / 0 / 6 / 3 |
| R7 | 0 / 1 / 34 / 27 | 0 / 0 / 8 / 8 |

No false call in either block: nothing a node would have answered. The wider window lets in more noise (1.3-4 times
the rejects, more seconds over the onset, 12 invalid verdicts against none, all failing the contrast check), and the
checks still hold. The noise reached the onset threshold for 3-82 s of each 20 min block, as on the 2026-11-22 loud
runs with the same file and speaker (2026-11-22-line-falsealarm-loud), so this is the bench's usual loud test, not a
worst case. R4 hears the most (closest to the speaker, or its mic).

When block 1 was applied, R4 did not confirm `detection.scalar_require_min_strength 1` (the shipped value; it had it
already from the preset before). The BEH-010 noise part of the gate is met for widen 1 with grain15; the hearing run
is still open.
