# The Node on the stripboards is one build, in DIO flash mode

```text
Status       decided; prepared, not yet run on a board other than R1
Date         2026-12-24
```

## Decision

`esp32dev-lr2`, the Node's image for every node, runs its flash at 80 MHz DIO. The separate `esp32dev-lr2-dio` for R1 is
gone. The other envs stay on 80 MHz QIO: the D-AMP boards, and on the stripboards the Analyzer, the emitter, the echo
room and Whispernet.

No round over all nodes before the desk check below has passed.

## Why

R1's flash drops the firmware's writes in QIO (docs/roadmaps/known-problems.md, P2), and the nodes' ESP32s come from
several batches, so another may do the same. A second image for one node has to be kept apart in every update round.

QIO was needed for the Analyzer of 2026-10-09 (2026-10-09-flash-qio80-and-i2s-sample-clock.md): 51-54 us per sample in
QIO, 58 in DIO, of 62.5. The Node took about 14 us in QIO on 2026-12-11 (bench/sessions/2026-12-11-room-reach).

## The desk check

1. One normal node (not R1) moved to this image by radio: a radio update keeps the QIO bootloader, a mix not tried yet.
   It boots, confirms, and takes a second update.
2. `PARAM SAVE` a value, reboot: `PARAM load stored=` counts it and the value reads back.
3. `RB STATUS` after ten minutes with the field playing: `audio.us_per_sample` well under 62.5, and
   `i2s.dropped_dma_buffers` no longer rising after the start.
4. The same on R1, and on one node flashed by USB, which also brings the DIO bootloader.

If it fails: `board_build.flash_mode = qio` back in `esp32dev-lr2`, and R1's env back from git.

## Rules out

Any other mode's stripboard image on R1 while that image is QIO: its saves would be lost.

## Revisit when

The desk check fails, or the Node's time per sample comes near the budget.

## Source

The owner in the session of 2026-12-24: "yes, prepare the single DIO build on the branch".
