#!/bin/bash
# R1 and R7 calibrated as listeners at the seven onset points (owner 2026-12-19: the others keep their stored table).
# All twelve call, 4 calls each, one pass per pitch, the long call (as the stored table was calibrated);
# calthr --held off: the peak rule of pitchcal7_thr.json. Output r1r7cal_thr.json (R1, R7 only).
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
L="output.hop_trill_pulses=10,output.trill_swell_pulses=3"
echo "start $(date +%T)"
for p in 2000 2250 2500 2750 3000 3250 3500; do
  $PY -u scripts/nightreach.py COM14 --reference $p --pitches $p --reasons $p --reasons-m 20 --passes 1 --n 4 \
      --extra $L --out r17cal_2026-12-19-$p < /dev/null
  $PY scripts/calthr.py r17cal_2026-12-19-$p r17cal_thr_$p.json 0.9 --one-pass
done
$PY - <<'PYEOF'
import json
out = {}
for p in range(2000, 3501, 250):
    for n, v in json.load(open("r17cal_thr_%d.json" % p)).items():
        out.setdefault(n, {})["detection.scalar_onset_%d" % p] = v["detection.scalar_onset_threshold"]
json.dump({n: out[n] for n in ("R1", "R7") if n in out}, open("r1r7cal_thr.json", "w"), indent=1)
json.dump(out, open("r17cal_all_thr.json", "w"), indent=1)
print(json.dumps({n: out.get(n) for n in ("R1", "R7")}))
PYEOF
echo "done $(date +%T)"
