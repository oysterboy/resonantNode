import csv, sys
rows = list(csv.DictReader(open(sys.argv[1])))
nodes = ["R1","R2","R3","R4","R5","R6","R7"]
print("time   " + " ".join("%-5s" % n for n in nodes))
for i in range(0, len(rows) - 6, 7):
    g = rows[i:i+7]
    print(g[0]["t"][:5] + "  " + " ".join("%-5s" % (r["band"].split("-")[0] if r["band"] else "?") for r in g))
first = {r["node"]: r for r in rows[:7]}; last = {}
for r in rows:
    if r["band"]: last[r["node"]] = r
def num(x):
    try: return int(x)
    except: return 0
print("node calls heard rests wanders glides scatters minutes")
for n in nodes:
    a, b = first[n], last[n]
    d = lambda k: num(b[k]) - num(a[k])
    print(n, d("output.started"), d("heard.valid"), d("behavior.rests"), d("behavior.base_wanders"), d("behavior.base_glides"), d("behavior.base_scatters"), "%.0f" % (d("audio.uptime_ms") / 60000))
