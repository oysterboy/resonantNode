#!/bin/bash
# Part 1 right after the room-reach repeat (2026-12-19 night): waits for its "done", then shortreach with the table in
# ../2026-12-11-room-reach/short_thr.txt (one file name: pitchcal_thr.json or pitchcal7_thr.json).
cd "$(dirname "$0")/.."
RR=../2026-12-11-room-reach
until grep -q "^done" $RR/pcalrepeat_2026-12-19.log 2>/dev/null; do sleep 30; done
THR=$(cat $RR/short_thr.txt 2>/dev/null || echo pitchcal_thr.json) bash scripts/shortreach.sh COM14
