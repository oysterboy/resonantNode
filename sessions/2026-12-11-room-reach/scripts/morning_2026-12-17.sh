#!/bin/bash
# Day comparison 2026-12-17 from 08:00 (owner ok 2026-12-16): quiet listen, A-B-A-B matrices, noise listen.
# A = stored preset (450 ms, amp 1500), B = max 550 + amp 1200. R7 left out, R1 stays on jingle.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
P=2000,2500,3000,3500
run() { $PY -u scripts/nightreach.py COM14 --skip R7 "$@" < /dev/null; }
until [ "$(date +%H%M)" -ge 0800 ] && [ "$(date +%H%M)" -lt 1200 ]; do sleep 20; done
echo "start $(date +%T)"
run --out day_2026-12-17-quiet-A --pitches $P --reference 2000 --passes 1 --listen 150
run --out day_2026-12-17-quiet-B --pitches $P --reference 2000 --passes 1 --listen 150 --extra $B
for i in 1 2; do
  run --out day_2026-12-17-A$i --pitches $P --reference 2000 --passes 1 --reasons 3000
  run --out day_2026-12-17-B$i --pitches $P --reference 2000 --passes 1 --reasons 3000 --extra $B
done
echo "noise start $(date +%T)"
powershell.exe -NoProfile -Command "\$p = New-Object System.Media.SoundPlayer 'C:\Users\admin\Downloads\bench_audio.wav'; for (\$i = 0; \$i -lt 4; \$i++) { Write-Output ('play ' + (Get-Date -Format HH:mm:ss)); \$p.PlaySync() }" > day_2026-12-17-noise-play.log &
PLAYER=$!
run --out day_2026-12-17-noise-A --pitches $P --reference 2000 --passes 1 --listen 150
run --out day_2026-12-17-noise-B --pitches $P --reference 2000 --passes 1 --listen 150 --extra $B
wait $PLAYER
echo "morning done $(date +%T)"
