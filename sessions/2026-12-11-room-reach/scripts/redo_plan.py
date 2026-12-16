"""Which (run, pitch) of 2026-12-16 lost neighbour directions (radio, absent nodes): R7 left out, 26 directions
expected. Prints 'run pitches extra' for every run with a pitch under MIN directions. Usage: redo_plan.py [MIN]"""
import json, sys
sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from nightreport import POS, steps

MIN = int(sys.argv[1]) if len(sys.argv) > 1 else 24
B550 = "detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
RUNS = {
    "day_2026-12-16-grain-max450-control": "",
    "day_2026-12-16-grain-max500": "detection.scalar_max_duration_ms=500",
    "day_2026-12-16-grain-max500-b": "detection.scalar_max_duration_ms=500",
    "day_2026-12-16-nograin-max500": "detection.scalar_max_duration_ms=500,output.broadband_level=0",
    "day_2026-12-16-nograin-max500-b": "detection.scalar_max_duration_ms=500,output.broadband_level=0",
    "day_2026-12-16-grain-max550-amp1200": B550,
    "day_2026-12-16-onset1600": B550 + ",detection.scalar_onset_threshold=1600",
    "day_2026-12-16-release1000": B550 + ",detection.scalar_release_threshold=1000",
    "day_2026-12-16-onset1600-release1000": B550 + ",detection.scalar_release_threshold=1000,detection.scalar_onset_threshold=1600",
}
for d, extra in RUNS.items():
    try:
        mats = [json.loads(l) for l in open(d + "/matrices.jsonl", encoding="utf-8")]
    except OSError:
        continue
    pitches = sorted({m["pitch"] for m in mats})
    bad = []
    for p in pitches:
        n = sum(1 for m in mats if m["pitch"] == p and m["caller"] != "R7"
                for b, v in m["row"].items() if v and b in POS and b != "R7" and steps(m["caller"], b) == 1)
        if n < MIN:
            bad.append(str(p))
    if bad:
        print(d, ",".join(bad), extra or "-")
