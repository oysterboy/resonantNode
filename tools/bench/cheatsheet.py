"""The Node settings cheatsheet: one HTML page with three tabs, built from the repo, never edited by hand.

  python tools/bench/cheatsheet.py <out.html>     (from the repo root)

  Layers    docs/notes_manual.md, section "Where a value comes from: the settings layers", rendered as it stands
  Defaults  every shipped detection.* / behavior.* / output.* value from tools/bench/presets/pretryout_glide.preset, joined with
            what each does from the guide's "Param reference (Node)" tables; each group most-used first (the more
            In play presets change a param, the higher; a value the tryout nodes store first; ties keep the table's order)
  Presets   the guide's "In play" line pinned on top in its order, then every other preset, last changed first (git);
            each marked against glide; the guide's "Key switches" line pins those params on top of their group

The guide and the preset files are the source (the guide wins); rebuild and republish the page after either changes.
Published as claude.ai/artifact/Fdrih48KvvqwU23Qcdk4Ki.
"""
import html
import os
import re
import subprocess
import sys

GUIDE = "docs/notes_manual.md"
DIR = "tools/bench/presets"
LAYERS = "## Where a value comes from: the settings layers"
OUT = sys.argv[1]
e = html.escape


def inline(text):
    t = e(text)
    t = re.sub(r"`([^`]+)`", r"<code>\1</code>", t)
    return re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", t)


def section(lines, start):
    """The lines under the heading `start`, up to the next heading of the same or a higher level."""
    i = next(k for k, x in enumerate(lines) if x.startswith(start))
    start = lines[i]
    level = start.split()[0]
    out = []
    for line in lines[i + 1:]:
        m = re.match(r"(#+) ", line)
        if m and len(m.group(1)) <= len(level):
            break
        out.append(line)
    return out


def markdown(lines):
    """The subset the guide uses: paragraphs, fenced code, tables, bullets with indented continuations."""
    out, i = [], 0
    while i < len(lines):
        line = lines[i]
        if not line.strip():
            i += 1
        elif line.startswith("```"):
            j = i + 1
            while not lines[j].startswith("```"):
                j += 1
            out.append('<pre class="code">%s</pre>' % e("\n".join(lines[i + 1:j])))
            i = j + 1
        elif line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                cells = [c.strip() for c in lines[i].strip().strip("|").split("|")]
                if not all(set(c) <= set("-: ") for c in cells):
                    rows.append(cells)
                i += 1
            head = "".join("<th>%s</th>" % inline(c) for c in rows[0])
            body = "".join("<tr>%s</tr>" % "".join("<td>%s</td>" % inline(c) for c in r) for r in rows[1:])
            out.append('<div class="tw"><table><tr>%s</tr>%s</table></div>' % (head, body))
        elif line.startswith("- "):
            items = []
            while i < len(lines) and (lines[i].startswith("- ") or lines[i].startswith("  ")):
                if lines[i].startswith("- "):
                    items.append(lines[i][2:])
                else:
                    items[-1] += " " + lines[i].strip()
                i += 1
            out.append("<ul>%s</ul>" % "".join("<li>%s</li>" % inline(x) for x in items))
        else:
            para = []
            while i < len(lines) and lines[i].strip() and not lines[i].startswith(("```", "|", "- ", "#")):
                para.append(lines[i].strip())
                i += 1
            if para:
                out.append("<p>%s</p>" % inline(" ".join(para)))
            else:
                i += 1
    return "\n".join(out)


def read_preset(name):
    what, notes, sets, other = "", [], [], []
    for line in open(os.path.join(DIR, name + ".preset"), encoding="utf-8"):
        line = line.strip()
        if not line:
            continue
        if line.startswith("#"):
            t = line.lstrip("# ")
            if not what:
                what = t
            else:
                notes.append(t)
            continue
        p = line.split()
        if len(p) >= 4 and p[0] == "PARAM" and p[1] == "SET":
            sets.append((p[2], " ".join(p[3:])))
        else:
            other.append(line)
    return what, notes, sets, other


guide = open(GUIDE, encoding="utf-8").read().split("\n")

# Layers: the guide's section, its first paragraph (which points at this page) left out.
layer_lines = section(guide, LAYERS)
first_blank = next(i for i, x in enumerate(layer_lines) if x.strip())
end_first = next(i for i in range(first_blank, len(layer_lines)) if not layer_lines[i].strip())
layers_html = markdown(layer_lines[end_first:])
layers_lede = inline(" ".join(x.strip() for x in layer_lines[first_blank:end_first]).split(" The cheatsheet")[0])

# Defaults: pretryout_glide.preset's values, what each does from the param reference tables.
what = {}
prefix = ""
for line in section(guide, "### Param reference (Node)"):
    if line.startswith("`behavior.*`"):
        prefix = "behavior."
    elif line.startswith("`output.*`"):
        prefix = ""
    m = re.match(r"\| (`[^|]+`) \| ([^|]+) \| ([^|]*) \| ([^|]*) \|", line)
    if m and m.group(1) != "path":
        for path in re.findall(r"`([^`]+)`", m.group(1)):
            what[prefix + path if not path.startswith(("output.", "node.")) else path] = (
                m.group(2).strip(), m.group(3).strip(), m.group(4).strip())
glide_sets = read_preset("pretryout_glide")[2]
shipped = dict(glide_sets)
table_order = {p: i for i, p in enumerate(what)}
at = next(i for i, x in enumerate(guide) if x.startswith("- In play:"))
inplay_line = guide[at]
for x in guide[at + 1:]:
    if not x.startswith("  "):
        break
    inplay_line += " " + x.strip()
inplay = re.findall(r"`([^`]+)` \(([^)]+)\)", inplay_line)
roles = dict(inplay)
preset_files = sorted(f[:-7] for f in os.listdir(DIR) if f.endswith(".preset"))
changed_by = {}  # param -> the In play presets that set it away from the shipped value
for n, _ in inplay:
    if n != "pretryout_glide" and os.path.exists(os.path.join(DIR, n + ".preset")):
        for p, v in read_preset(n)[2]:
            if shipped.get(p, {"output.silent": "0"}.get(p)) != v:
                changed_by.setdefault(p, []).append(n)
layer_sec = section(guide, LAYERS)
start = next((i for i, x in enumerate(layer_sec) if x.startswith("On the seven tryout nodes")), len(layer_sec))
tryout_par = " ".join(next(iter([layer_sec[start:][:k] for k, x in enumerate(layer_sec[start:] + [""]) if not x.strip()])))
at = next(i for i, x in enumerate(guide) if x.startswith("- Key switches:"))
key_line = guide[at]
for x in guide[at + 1:]:
    if not x.startswith("  "):
        break
    key_line += " " + x.strip()
keys = re.findall(r"`([^`]+)`", key_line)
stored = set(re.findall(r"`((?:behavior|output|detection|light)\.[a-z_]+)[ `]", tryout_par))
per_node = {"output.hop_rotation": "per node (roster)", "output.silent": "0"}
groups = [("behavior", "How the node answers and calls"), ("output", "The call's sound"),
          ("detection", "What counts as a call (tuning, a pass of its own)")]
default_blocks = []
for mod, title in groups:
    paths = [p for p, _ in glide_sets if p.startswith(mod + ".")]
    paths += [p for p in per_node if p.startswith(mod + ".")]
    paths.sort(key=lambda p: (keys.index(p) if p in keys else len(keys),
                              -(len(changed_by.get(p, [])) + (100 if p in stored else 0)), table_order.get(p, 999)))
    rows = []
    for p in paths:
        w, unit, acts = what.get(p, ("", "", ""))
        val = shipped.get(p, per_node.get(p, ""))
        use = "; ".join(x for x in ["key switch" if p in keys else "",
                                    "stored on the tryout nodes" if p in stored else "",
                                    "in play: " + ", ".join(changed_by[p]) if changed_by.get(p) else ""] if x)
        rows.append('<tr><td class="path">%s</td><td class="val">%s</td><td class="unit">%s</td><td class="use">%s</td>'
                    '<td>%s%s</td></tr>' % (e(p.split(".", 1)[1]) + (' <span class="pin">pinned</span>' if p in keys else ""), e(val), inline(unit), e(use), inline(w),
            ' <span class="cond">%s</span>' % inline(acts) if acts and acts != "yes" else ""))
    default_blocks.append('<section class="mod"><h3><code>%s.*</code> %s</h3><div class="tw"><table class="defaults">'
                          '<tr><th>param</th><th>shipped</th><th>unit</th><th>used by</th><th>what it does</th></tr>%s</table></div>'
                          '</section>' % (mod, e(title), "".join(rows)))

# Presets: every file, marked against glide.


def last_change(n):
    out = subprocess.run(["git", "log", "-1", "--format=%cI", "--", os.path.join(DIR, n + ".preset")],
                         capture_output=True, text=True).stdout.strip()
    return out or "9999 not committed"


changed = {n: last_change(n) for n in preset_files}
pinned = [n for n, _ in inplay if n in changed]
rest = sorted((n for n in preset_files if n not in roles), key=lambda n: (changed[n], n), reverse=True)
names = pinned + rest


def card(n):
    pwhat, notes, sets, other = read_preset(n)
    full = n == "pretryout_glide"
    rows = []
    for path, value in sets:
        if full:
            mark = ""
        elif path.startswith("light."):  # glide holds no light values to compare with
            mark = ""
        elif path not in shipped:
            mark = '<span class="tag new">new param</span>'
        elif shipped[path] == value:
            mark = '<span class="tag same">as shipped</span>'
        else:
            mark = '<span class="tag diff">shipped %s</span>' % e(shipped[path])
        rows.append('<tr><td class="path">%s</td><td class="val">%s</td><td>%s</td></tr>' % (e(path), e(value), mark))
    for c in other:
        rows.append('<tr><td class="path" colspan="3">%s</td></tr>' % e(c))
    det = [(p, v) for p, v in sets if p.startswith("detection.") and shipped.get(p) != v]
    detnote = ("" if full else '<p class="det">Detection changes: %s</p>' % ", ".join(
        "<code>%s</code> %s" % (e(p.split(".", 1)[1]), e(v)) for p, v in det) if det
        else '<p class="det none">No detection changes.</p>')
    return ('<details class="preset" id="p-%s"><summary><span class="pname">%s</span>%s<span class="when">changed %s</span>'
            '<span class="pwhat">%s</span></summary><div class="pbody">%s%s<pre class="code">python tools/bench/nodepreset.py'
            ' %s --gateway E0=COMx --targets &lt;all&gt;</pre><div class="tw"><table>%s</table></div></div></details>' % (
                e(n), e(n), '<span class="chip">%s</span>' % e(roles[n]) if n in roles else "", e(changed[n][:10]),
                e(pwhat), "".join('<p class="note">%s</p>' % e(x) for x in notes), detnote, e(n), "".join(rows)))


cards = ['<h3>In play <span class="pin">pinned</span></h3>'] + [card(n) for n in pinned] + ['<h3>All others, last changed first</h3>'] + [card(n) for n in rest]

commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()

page = """<title>Node Settings Layers</title>
<meta name="claude:viewport-fit-sides" content="cover">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;500&family=IBM+Plex+Sans:wght@400;500;600&display=swap">
<style>
/* Layout: one column, three tabs (layers, shipped defaults, presets); tables scroll inside their own box. */
:root {
  --bg: #f3f5f4; --surface: #ffffff; --fg: #18201d; --muted: #5b6862; --line: #d6ddd9;
  --accent: #1f6f5c; --accent-soft: #e0efe9; --diff: #9a5a00; --diff-soft: #fbeed8; --new: #4a4f9a; --new-soft: #e8e9f7;
  --codebg: #eaefec;
  --sans: "IBM Plex Sans", system-ui, -apple-system, "Segoe UI", sans-serif;
  --mono: "IBM Plex Mono", ui-monospace, Consolas, monospace;
}
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) {
  --bg: #101513; --surface: #182019; --fg: #e4ebe7; --muted: #98a59f; --line: #2c3631;
  --accent: #6cc7ac; --accent-soft: #1d3a31; --diff: #f0b562; --diff-soft: #3a2c16; --new: #aab0f5; --new-soft: #262a4a;
  --codebg: #1f2a25; color-scheme: dark } }
:root[data-theme="dark"] {
  --bg: #101513; --surface: #182019; --fg: #e4ebe7; --muted: #98a59f; --line: #2c3631;
  --accent: #6cc7ac; --accent-soft: #1d3a31; --diff: #f0b562; --diff-soft: #3a2c16; --new: #aab0f5; --new-soft: #262a4a;
  --codebg: #1f2a25; color-scheme: dark }
body { background: var(--bg); color: var(--fg); font: 15px/1.5 var(--sans);
  padding-left: max(16px, env(safe-area-inset-left, 0px)); padding-right: max(16px, env(safe-area-inset-right, 0px));
  padding-block: 20px 40px; }
main { max-width: 860px; margin: 0 auto; display: grid; gap: 18px; }
h1 { font-size: 1.5rem; font-weight: 600; margin: 0; text-wrap: balance; }
h3 { font-size: 1rem; font-weight: 600; margin: 0 0 8px; }
p { margin: 0; max-width: 75ch; }
.sub { color: var(--muted); font-size: .9rem; }
code, pre, .path, .val { font-family: var(--mono); font-size: .84rem; }
code { background: var(--codebg); padding: 0 4px; border-radius: 4px; }
.tabs { display: flex; gap: 6px; flex-wrap: wrap; border-bottom: 1px solid var(--line); }
.tabs button { font: 500 .9rem var(--sans); background: none; border: 0; border-bottom: 2px solid transparent;
  color: var(--muted); padding: 8px 12px; cursor: pointer; }
.tabs button[aria-selected="true"] { color: var(--fg); border-bottom-color: var(--accent); }
.tabs button:focus-visible { outline: 2px solid var(--accent); outline-offset: 2px; }
.panel { display: grid; gap: 14px; min-width: 0; }
.panel ul { margin: 0; padding-left: 1.1rem; display: grid; gap: 6px; max-width: 75ch; }
.tw { overflow-x: auto; min-width: 0; }
table { border-collapse: collapse; width: 100%; background: var(--surface); border: 1px solid var(--line); font-size: .88rem; }
th { text-align: left; font-weight: 600; font-size: .75rem; text-transform: uppercase; letter-spacing: .05em; color: var(--muted); }
th, td { padding: 6px 10px; border-bottom: 1px solid var(--line); vertical-align: top; }
td.val { font-variant-numeric: tabular-nums; white-space: nowrap; font-weight: 500; }
td.path { white-space: nowrap; }
td.unit { color: var(--muted); white-space: nowrap; }
.cond { color: var(--muted); font-size: .8rem; }
pre.code { margin: 0; background: var(--surface); border: 1px solid var(--line); border-radius: 8px; padding: 10px 12px; overflow-x: auto; }
.mod { display: grid; gap: 4px; min-width: 0; }
.preset { background: var(--surface); border: 1px solid var(--line); border-radius: 10px; min-width: 0; }
.preset summary { cursor: pointer; padding: 10px 12px; display: flex; flex-wrap: wrap; gap: 4px 10px; align-items: baseline; }
.preset summary:focus-visible { outline: 2px solid var(--accent); outline-offset: 2px; }
.pname { font-family: var(--mono); font-weight: 500; }
.pwhat { flex-basis: 100%%; color: var(--muted); font-size: .85rem; }
.pbody { padding: 0 12px 12px; display: grid; gap: 8px; min-width: 0; }
.chip { font-size: .7rem; font-weight: 600; letter-spacing: .04em; text-transform: uppercase; padding: 1px 7px; border-radius: 99px; background: var(--accent-soft); color: var(--accent); }
.note { color: var(--muted); font-size: .85rem; }
.det { font-size: .85rem; padding: 6px 10px; border-left: 3px solid var(--diff); background: var(--diff-soft); }
.det.none { border-left-color: var(--line); background: transparent; color: var(--muted); }
.tag { font: 500 .75rem var(--mono); padding: 1px 6px; border-radius: 4px; white-space: nowrap; }
.tag.same { color: var(--muted); }
.tag.diff { color: var(--diff); background: var(--diff-soft); }
.tag.new { color: var(--new); background: var(--new-soft); }
.foot { font-size: .8rem; color: var(--muted); }
.when { font-size: .78rem; color: var(--muted); font-variant-numeric: tabular-nums; }
td.use { color: var(--muted); font-size: .8rem; }
.pin { font: 600 .66rem var(--sans); letter-spacing: .05em; text-transform: uppercase; padding: 1px 6px; border-radius: 99px;
  background: var(--accent); color: var(--surface); vertical-align: middle; }
#presets h3 { margin-top: 8px; }
</style>

<main>
  <header style="display:grid;gap:4px">
    <h1>Node settings layers</h1>
    <p class="sub">@@LEDE@@</p>
  </header>
  <div class="tabs" role="tablist">
    <button type="button" role="tab" id="tab-layers" aria-controls="layers">Layers</button>
    <button type="button" role="tab" id="tab-defaults" aria-controls="defaults">Defaults</button>
    <button type="button" role="tab" id="tab-presets" aria-controls="presets">Presets (@@NPRESETS@@)</button>
  </div>
  <section class="panel" id="layers" role="tabpanel" aria-labelledby="tab-layers">@@LAYERS@@</section>
  <section class="panel" id="defaults" role="tabpanel" aria-labelledby="tab-defaults" hidden>
    <p>The firmware's shipped values (layer 1), as <code>pretryout_glide.preset</code> writes them out; a board shows its live
    ones with <code>PARAM DUMP</code>. Not listed: <code>light.*</code> (ResonantNodeLight.h) and <code>node.*</code>.
    The tryout nodes store a few values over these: see Layers.</p>
    @@DEFAULTS@@
  </section>
  <section class="panel" id="presets" role="tabpanel" aria-labelledby="tab-presets" hidden>
    <p>Each preset is a batch of <code>PARAM SET</code> lines (layer 4, live only), marked against the shipped values.
    <code>python tools/bench/nodepreset.py --list</code> lists them; <code>--capture</code> writes the running setup as a new one.</p>
    @@CARDS@@
  </section>
  <p class="foot">Built by tools/bench/cheatsheet.py from docs/notes_manual.md and tools/bench/presets/ at commit @@COMMIT@@.
  The guide is the source: change it there first, then rebuild this page.</p>
</main>

<script>
var tabs = ["layers", "defaults", "presets"];
function show(name) {
  if (tabs.indexOf(name) < 0) name = "layers";
  tabs.forEach(function (t) {
    document.getElementById(t).hidden = t !== name;
    document.getElementById("tab-" + t).setAttribute("aria-selected", t === name ? "true" : "false");
  });
}
tabs.forEach(function (t) {
  document.getElementById("tab-" + t).addEventListener("click", function () { location.hash = t; show(t); });
});
window.addEventListener("hashchange", function () { show(location.hash.slice(1)); });
show(location.hash.slice(1));
</script>
""".replace("%%", "%")
page = (page.replace("@@LEDE@@", layers_lede).replace("@@LAYERS@@", layers_html)
        .replace("@@DEFAULTS@@", "\n".join(default_blocks)).replace("@@CARDS@@", "\n".join(cards))
        .replace("@@NPRESETS@@", str(len(names))).replace("@@COMMIT@@", commit))
open(OUT, "w", encoding="utf-8").write(page)
missing = [p for p, _ in glide_sets if p not in what and not p.startswith("detection.")]
print(OUT, "presets", len(names), "defaults", len(glide_sets), "without a description:", " ".join(missing) or "none")
