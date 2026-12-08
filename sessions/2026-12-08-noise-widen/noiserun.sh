#!/bin/bash
# Noise gate for BEH-010: tryout_chirp_rc1 (widen 1), then grain15 with widen 0; 20 min loud noise each, nobody calling.
S="C:/Users/admin/AppData/Local/Temp/claude/e4696e5477596163/1f1ce95c-9818-4a77-b2cb-9fe9848814c1/scratchpad"
PY=~/.platformio/penv/Scripts/python.exe
cd "c:/+ DATA/Nodes/resonantNode"
OUT=bench/sessions/2026-12-08-noise-widen
$PY tools/bench/falsealarm.py --gateway E0=COM12 --nodes R1,R2,R3,R4,R5,R6,R7 --presets tryout_chirp_rc1 --window 2500-3500 \
  --block 1200 --conditions noise --noise C:/Users/admin/Downloads/bench_audio.wav --out $OUT/widen1
for n in R1 R2 R3 R4 R5 R6 R7; do $PY "$S/gw.py" 2.5 "NET $n PARAM SET behavior.listen_widen_bins 0" | grep -o "reply from=$n.*status=[a-z]*"; done
$PY tools/bench/falsealarm.py --gateway E0=COM12 --nodes R1,R2,R3,R4,R5,R6,R7 --presets trill-taper-glide-grain15 --window 2500-3500 \
  --block 1200 --conditions noise --noise C:/Users/admin/Downloads/bench_audio.wav --out $OUT/widen0
echo done
