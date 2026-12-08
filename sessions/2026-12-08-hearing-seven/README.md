# 2026-12-08 hearing test, seven nodes in the first room layout

R1-R7 on 4adbcf13 (the loop watchdog), trill-taper-rise stored on each, one 12 V string (limit 3 A). Layout (owner),
1.5 m or less between neighbours; the string splits left and right, R1 at its end:

```
     R1
R2       R3
R4       R5
R6       R7
```

`python tools/bench/hearingtest.py --gateway E0=COM12 --nodes R1,R2,R3,R4,R5,R6,R7 --calls trill-taper-rise
--window 2500-3500 --listen own --block 45 --rounds 1 --out bench/sessions/2026-12-08-hearing-seven`: each node plays
45 s on its silence timer while the six others listen muted. `--listen own` and 2500-3500 Hz as the nodes run by
default (behavior.band_per_node 1, band_range 2500-3500; read by PARAM DUMP on R2), not the line nights' shared
window 2500-4250, so the rates are the room's, not comparable cell by cell with 2026-11-20 .. 11-22. The space
heater's fan was off (owner). Afterwards NET * PARAM LOAD: every node stored=5, unmuted.

Heard % (player row, listener column), 16-18 calls per cell:

| player \ listener | R1 | R2 | R3 | R4 | R5 | R6 | R7 |
|---|---|---|---|---|---|---|---|
| R1 | - | 94 | 100 | 78 | 61 | 50 | 100 |
| R2 | 62 | - | 88 | 88 | 100 | 100 | 100 |
| R3 | 88 | 100 | - | 100 | 100 | 59 | 94 |
| R4 | 31 | 100 | 100 | - | 100 | 94 | 62 |
| R5 | 11 | 78 | 44 | 94 | - | 83 | 56 |
| R6 | 0 | 0 | 65 | 59 | 100 | - | 100 |
| R7 | 76 | 76 | 100 | 100 | 94 | 100 | - |

42 pairs: 21 at 90 % or more, 8 at 70-89, 13 below 70. Per node, heard by the others / hears the others (mean):
R1 80 / 45, R2 90 / 75, R3 90 / 83, R4 81 / 86, R5 61 / 92, R6 54 / 81, R7 91 / 85.

- R1 hears worst (45 %): from R4, R5, R6 the detector dismisses (strength_too_low, duration_too_short). Those three
  are farther from R1 than R2 and R3 (owner): mostly distance; R7, the loudest speaker, still reaches R1 at 76 %. The
  close pair R2 -> R1 at 62 % is the open one.
- R5 and R6 are heard worst as players (61 / 54 %): their calls fail on the amp class (support_too_low/amp) and on
  the shape at distance. R5's SELFTEST tone is the lowest of R2-R7 (364 k; R2 437 k, R6 600 k, R7 800 k), R6's is
  not low, so for R6 the case's direction or place is the first suspect, not the amp.
- Even neighbours miss: R5 -> R3 44 % (support_too_low/amp x10), R6 -> R2 0 % (3 m, the same side).
- R7 -> R4 and R6 -> R7 show many stray events (17, 14): detections outside a call's window.
