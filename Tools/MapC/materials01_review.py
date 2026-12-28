"""Build a private, offline Materials 01 viewer without copying any media.

python -B Tools/MapC/materials01_review.py Saved/Materials01/review.json [output.html]

Example input, with local paths relative to the JSON file:
{"views":[{"title":"Canoe Approach","group":"Asphalt","light":"Noon",
           "a":"A/01.png","b":"B/01.png","crop":[0.5,0.65],"note":"Look at the verge."}],
 "metrics":[["Average FPS","89","88","−1"]],"performance_note":"Warmed run",
 "summary":[["Asphalt","Review the edge under tree cover."]]}

Only views, title, a and b are required. Use equal-length arrays of frame paths
and an explicit fps for motion. Crop is a normalized [x,y] center, report an
optional local document path. Check pose and lighting matches upstream.
"""
import argparse
import json
import os
from pathlib import Path
from urllib.parse import quote


def render(data, source, output):
    def link(name, extensions):
        ref = Path(name)
        if ref.anchor or ":" in name or ref.suffix.lower() not in extensions:
            raise ValueError(f"Expected a relative local path, got {name!r}")
        path = source.parent / ref
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty file: {path}")
        return quote(Path(os.path.relpath(path, output.parent)).as_posix())

    def frames(files):
        return [link(name, {".png", ".jpg", ".jpeg", ".webp", ".bmp"})
                for name in (files if isinstance(files, list) else [files])]

    views = []
    for v in data["views"]:
        a, b = frames(v["a"]), frames(v["b"])
        x, y = v.get("crop", [0.5, 0.64])
        if not v["title"] or not a or len(a) != len(b) or not (0 <= x <= 1 and 0 <= y <= 1):
            raise ValueError(f"Check view title, pair counts and crop at view {len(views) + 1}")
        if len(a) > 1 and not 0 < v.get("fps", 0) <= 240:
            raise ValueError(f"Missing or invalid fps for {v['title']}")
        views.append(dict(title=v["title"], a=a, b=b, crop=[x, y], fps=v.get("fps"),
                          **{key: v.get(key, "") for key in ("group", "light", "note")}))
    if not views:
        raise ValueError("Expected at least one paired view")
    payload = {"views": views, "performance_note": data.get("performance_note", "")}
    for key, count in (("metrics", 4), ("summary", 2)):
        rows = data.get(key, [])
        if any(not isinstance(row, list) or len(row) != count for row in rows):
            raise ValueError(f"Expected {count} columns in {key}")
        payload[key] = rows
    if data.get("report"):
        payload["report"] = link(data["report"], {".md", ".html", ".txt", ".pdf"})
    # Keep each URL literal and discoverable by RecordingLifecycle.verify_viewers.
    encoded = json.dumps(payload, allow_nan=False, ensure_ascii=False).replace("<", r"\u003c")
    return PAGE.replace("__DATA__", encoded)


PAGE = r"""<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Materials 01 · Flint County</title>
<style>
:root{color-scheme:dark;--ink:#f5f2e9;--muted:#aec0bf;--sea:#74e6ce;--sun:#ffd080;--line:#324447}
*{box-sizing:border-box}
body{margin:0;background:#0c1619;color:var(--ink);font:15px/1.5 "Segoe UI",system-ui,sans-serif}
main{--rail:clamp(205px,15vw,255px);width:min(96vw,max(940px,calc(177.77vh - 400px + var(--rail))),2200px);margin:auto;padding-bottom:42px}
h1,h2,h3,p,figure{margin:0}
h1{font-size:24px;letter-spacing:-.04em}
h2{font-size:21px;letter-spacing:-.02em}
h3{font-size:16px;color:var(--ink)}
header,nav,.row,.tools,footer{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
header,footer,.tools{justify-content:space-between;padding:12px 0}
header{margin-bottom:14px;border-bottom:1px solid var(--line)}
small,#counter{display:block;font-size:11px;letter-spacing:.14em;text-transform:uppercase;font-weight:700;color:var(--sea)}
nav,a{color:var(--sea);font-weight:600;font-size:13px}
a{text-decoration:none}
a:hover{text-decoration:underline}
button,select{font:inherit;font-size:14px;font-weight:600;background:#1b2b30;border:1px solid var(--line);color:inherit;border-radius:6px;cursor:pointer;padding:6px 11px}
button:hover,select:hover{border-color:var(--sea)}
button[aria-pressed=true]{background:var(--sea);color:#092c28;border-color:var(--sea)}
button:focus-visible,a:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--sun);outline-offset:2px}
#layout{display:grid;grid-template-columns:var(--rail) 1fr;gap:20px}
aside{display:flex;flex-direction:column;gap:12px}
#stations{height:0;flex:1;overflow:auto;scrollbar-width:thin}
#stations button{display:flex;gap:9px;align-items:baseline;width:100%;padding:10px;text-align:left;background:none;border:0;border-left:3px solid transparent;border-radius:0}
#stations button:hover{background:#16292d}
#stations [aria-current=true]{background:#193637;border-color:var(--sea)}
#stations span{display:block;font-weight:400;font-size:12px;color:var(--muted);font-variant-numeric:tabular-nums}
#stations strong{display:block;font-weight:600}
#stations [aria-current=true] span{color:var(--sea)}
#viewer{min-width:0}
.tools{padding-top:0}
.row{gap:6px}
select{display:none;max-width:65vw}
figure{position:relative;overflow:hidden;background:#061113;aspect-ratio:16/9;isolation:isolate;touch-action:none;user-select:none}
figure img,#divider,#handle,#status,figure label{position:absolute}
figure img{inset:0;pointer-events:none}
#candidate{clip-path:inset(0 0 0 var(--split));position:absolute;inset:0}
#divider{top:0;bottom:0;left:var(--split);width:2px;transform:translateX(-50%);background:#fff;box-shadow:0 0 5px #000}
#handle{top:50%;left:50%;transform:translate(-50%,-50%);background:#071717e6;color:white;text-align:center;line-height:34px;width:38px;height:38px;font-size:19px;border-radius:50%;border:2px solid white}
figure label{top:10px;padding:4px 10px;background:#071717df;border-radius:4px;font-weight:600;font-size:13px;pointer-events:none}
#left{left:10px;color:var(--sun)}
#right{right:10px;color:var(--sea)}
#status{inset:0;display:grid;place-items:center;padding:20px;background:#122326}
#slider{width:100%;height:100%;opacity:0;position:absolute;inset:0;margin:0;cursor:ew-resize}
figure:focus-within{outline:2px solid var(--sun)}
#motion{display:flex;gap:10px;align-items:center;padding:10px 0;border-bottom:1px solid var(--line)}
#timeline{flex:1;min-width:44px;accent-color:var(--sea)}
output{font-variant-numeric:tabular-nums}
#note{font-size:15px;max-width:75ch}
#toolsHint,#note:empty,footer,output{font-size:13px;color:var(--muted)}
#notes{display:grid;grid-template-columns:1fr 1fr;gap:5vw;border-top:1px solid var(--line);margin-top:16px;padding:20px 0}
#notes p{margin:4px 0 15px;color:var(--muted);max-width:68ch}
#notes h2{margin-bottom:12px}
#notes article{min-width:0;overflow:auto}
table{border-collapse:collapse;font-variant-numeric:tabular-nums;width:100%;font-size:14px}
td,th{border-bottom:1px solid var(--line);text-align:right;padding:7px 4px}
td:first-child,th:first-child{text-align:left}
th{color:var(--sea)}
#notes #context{font-size:13px;margin-top:12px}
[hidden]{display:none!important}
@media(max-width:980px){
  #layout,#notes{display:block}
  aside,#toolsHint{display:none}
  #notes article{margin-top:18px}
  select{display:block}
}
</style>
<main>
<header>
  <div class="row">
    <svg width="56" height="46" viewBox="0 0 56 46" aria-hidden="true">
      <circle cx="38" cy="13" r="9" fill="#ffd080"/>
      <path fill="#347a70" d="M0 32Q16 4 27 20T56 19V41H0Z"/>
      <path fill="#74e6ce" d="M0 42Q36 20 56 27V42Z"/>
      <path fill="#0c1619" d="M10 42Q39 35 30 30T39 23Q28 26 35 30T30 42Z"/>
    </svg>
    <div><small>Flint County</small><h1>Materials 01</h1></div>
  </div>
  <nav><a href="#performance" id="perfLink">Performance ↓</a>
    <a href="#changes" id="changesLink">Material notes ↓</a>
    <a id="report" target="_blank" rel="noopener" hidden>Engineering report ↗</a>
  </nav>
</header>
<div id="layout">
  <aside><small id="counter"></small><div id="stations" aria-label="All views"></div></aside>
  <section id="viewer">
    <div class="tools">
      <div><small id="meta"></small><h2 id="place"></h2></div>
      <div class="row">
        <button id="prev" aria-label="Previous view">←</button>
        <select id="picker" aria-label="Choose a view"></select>
        <button id="next" aria-label="Next view">→</button>
        <button data-position="100" title="Show control (A)">A</button>
        <button data-position="50" title="Reveal both (S)">Split</button>
        <button data-position="0" title="Show candidate (B)">B</button>
        <button id="detail" title="View at native resolution (D)">1:1 detail</button>
      </div>
    </div>
    <figure id="stage">
      <div id="control"></div><div id="candidate"></div>
      <div id="divider"><span id="handle">↔</span></div>
      <label id="left" for="slider">A · Performance 02.1 F</label>
      <label id="right" for="slider">B · Materials 01</label>
      <input id="slider" type="range" value="50" aria-label="Percentage of control visible on left">
      <div id="status" role="status">Loading pair…</div>
    </figure>
    <div id="motion" hidden>
      <button id="play">Play</button>
      <input id="timeline" type="range" min="0" value="0" aria-label="Frame">
      <output id="progress"></output>
    </div>
    <footer>
      <nav><a id="a" target="_blank" rel="noopener">Original A ↗</a>
        <a id="b" target="_blank" rel="noopener">Original B ↗</a></nav>
      <span id="resolution"></span>
      <span id="toolsHint">Drag to compare · A / S / B · ← → change view</span>
    </footer>
    <p id="note"></p>
  </section>
</div>
<section id="notes">
  <article id="performance">
    <small>Frame delivery</small><h2>Performance</h2>
    <table><thead><tr><th>Metric</th><th>A · F</th><th>B · 01</th><th>B − A</th></tr></thead>
      <tbody id="metrics"></tbody></table>
    <p id="context"></p>
  </article>
  <article id="changes"><small>Rider review</small><h2>Material notes</h2><div id="summary"></div></article>
</section>
</main>
<script>
"use strict";
const data = __DATA__;
const el = id => document.getElementById(id);
const text = (id, value) => el(id).textContent = value;
const {views} = data, stage = el('stage'), slider = el('slider'), timeline = el('timeline');
const buttons = document.querySelectorAll('[data-position]');
const clamp = (n, lo, hi) => Math.min(hi, Math.max(lo, n));
let index = 0, frame = 0, epoch = 0, timer, playing = false, detail = false, center, pair;
const pad = n => String(n).padStart(2,'0');
function append(parent, name, content) {
  const item = document.createElement(name);
  item.textContent = content;
  parent.append(item);
  return item;
}
function split(value) {
  slider.value = value;
  stage.style.setProperty('--split', slider.value + '%');
  el('divider').hidden = value == 0 || value == 100;
  el('left').hidden = value < 28;
  el('right').hidden = value > 76;
  buttons.forEach(button => button.setAttribute('aria-pressed',
    button.dataset.position == 50 ? value > 0 && value < 100 : button.dataset.position == value));
}
slider.oninput = () => split(slider.value);
buttons.forEach(button => button.onclick = () => split(button.dataset.position));
function layout() {
  if (!pair) return;
  const w = stage.clientWidth, h = stage.clientHeight;
  const width = detail ? pair[0].naturalWidth / devicePixelRatio : w;
  const height = detail ? pair[0].naturalHeight / devicePixelRatio : h;
  const offset = (size, image, focus) => image <= size ? (size - image) / 2 :
    clamp(size / 2 - image * focus, size - image, 0);
  for (const img of pair) {
    img.style.width = width + 'px';
    img.style.height = height + 'px';
    img.style.left = offset(w, width, center[0]) + 'px';
    img.style.top = offset(h, height, center[1]) + 'px';
  }
  text('resolution', pair[0].naturalWidth + ' × ' + pair[0].naturalHeight +
    (detail ? ' · 1:1 · Double-click to recenter' : ' · Double-click to inspect'));
}
new ResizeObserver(layout).observe(stage);
function zoom(active) {
  detail = active;
  el('detail').setAttribute('aria-pressed', detail);
  text('detail', detail ? 'Fit view' : '1:1 detail');
  layout();
}
el('detail').onclick = () => zoom(!detail);
stage.ondblclick = e => {
  if (!pair) return;
  const rect = pair[0].getBoundingClientRect();
  center = [(e.clientX - rect.left) / rect.width, (e.clientY - rect.top) / rect.height];
  zoom(true);
};
function setPlay(active) {
  clearTimeout(timer);
  playing = active;
  text('play', playing ? 'Pause' : 'Play');
}
// Decode only one pair ahead. Both layers commit in one task, never showing a
// new frame on just one side or retaining a whole uncompressed film in memory.
async function showFrame(n) {
  const stamp = ++epoch, v = views[index];
  const start = performance.now();
  try {
    const images = await Promise.all(['a','b'].map(async side => {
      const image = new Image();
      image.alt = side.toUpperCase() + ' · ' + v.title;
      image.src = v[side][n];
      await image.decode();
      return image;
    }));
    if (stamp !== epoch) return;
    const [a, b] = images;
    if (a.naturalWidth !== b.naturalWidth || a.naturalHeight !== b.naturalHeight)
      throw Error('Different dimensions');
    pair = images;
    frame = n;
    stage.style.aspectRatio = a.naturalWidth + '/' + a.naturalHeight;
    el('control').replaceChildren(a);
    el('candidate').replaceChildren(b);
    layout();
    el('a').href = v.a[n];
    el('b').href = v.b[n];
    el('play').disabled = false;
    el('status').hidden = true;
    timeline.value = n;
    text('progress', (n + 1) + ' / ' + v.a.length + ' · ' + v.fps + ' fps source');
    if (playing) timer = setTimeout(() => showFrame((n + 1) % v.a.length),
      Math.max(0, 1000 / v.fps - (performance.now() - start)));
  } catch (error) {
    if (stamp !== epoch) return;
    setPlay(false);
    for (const id of ['a','b']) el(id).removeAttribute('href');
    el('status').hidden = false;
    text('status', 'Cannot compare frame ' + (n + 1) + '. ' + error.message);
  }
}
el('play').onclick = () => {
  setPlay(!playing);
  if (playing) showFrame((frame + 1) % views[index].a.length);
  else ++epoch;
};
timeline.oninput = () => { setPlay(false); showFrame(+timeline.value); };
function select(n) {
  setPlay(false);
  index = (n + views.length) % views.length;
  const v = views[index], list = el('stations'), button = list.children[index];
  frame = 0;
  el('play').disabled = true;
  pair = null;
  center = v.crop;
  for (const row of list.children) row.setAttribute('aria-current', row === button);
  const top = button.offsetTop - list.offsetTop;
  if (top < list.scrollTop) list.scrollTop = top;
  else if (top + button.offsetHeight > list.scrollTop + list.clientHeight)
    list.scrollTop = top + button.offsetHeight - list.clientHeight;
  el('picker').selectedIndex = index;
  el('motion').hidden = v.a.length < 2;
  timeline.max = v.a.length - 1;
  el('status').hidden = false;
  text('status', 'Loading pair…');
  text('counter', 'View ' + pad(index + 1) + ' of ' + pad(views.length));
  text('place', v.title);
  text('meta', [v.group, v.light, v.a.length > 1 ? 'Motion' : ''].filter(Boolean).join(' / '));
  text('note', v.note);
  for (const id of ['a','b']) el(id).removeAttribute('href');
  showFrame(0);
}
views.forEach((v, i) => {
  const label = pad(i + 1), info = [v.light, v.group, v.a.length > 1 ? '▶ Motion' : ''].filter(Boolean).join(' · ');
  el('picker').add(new Option([label, v.title, info].filter(Boolean).join(' · '), i));
  const row = append(el('stations'), 'button', '');
  append(row, 'span', label);
  append(append(row, 'strong', v.title), 'span', info);
  row.onclick = () => select(i);
});
el('picker').onchange = () => select(el('picker').selectedIndex);
el('prev').onclick = () => select(index - 1);
el('next').onclick = () => select(index + 1);
document.onkeydown = e => {
  if (e.altKey || e.ctrlKey || e.metaKey || e.target.tagName === 'SELECT') return;
  const action = {a:()=>split(100), s:()=>split(50), b:()=>split(0), d:()=>zoom(!detail),
    arrowleft:()=>select(index-1), arrowright:()=>select(index+1)}[e.key.toLowerCase()];
  if (e.target.tagName === 'INPUT' && e.key.startsWith('Arrow')) return;
  if (action) { e.preventDefault(); action(); }
};
for (const row of data.metrics) {
  const tr = append(el('metrics'), 'tr', '');
  for (const cell of row) append(tr,'td',cell);
}
for (const [heading, body] of data.summary) {
  append(el('summary'),'h3',heading);
  append(el('summary'),'p',body);
}
text('context',data.performance_note);
el('performance').hidden = el('perfLink').hidden = !data.metrics.length;
el('changes').hidden = el('changesLink').hidden = !data.summary.length;
if (data.report) {
  el('report').hidden = false;
  el('report').href = data.report;
}
split(50);
select(0);
</script></html>
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path, nargs="?")
    args = parser.parse_args()
    output = args.output or args.source.with_name("Review.html")
    if output.suffix.lower() not in (".htm", ".html"):
        parser.error("Choose an HTML output file")
    data = json.loads(args.source.read_text(encoding="utf-8-sig"))
    page = render(data, args.source, output)
    output.write_text(page, encoding="utf-8")
    print(f"{len(data['views'])} paired views in {output.resolve()}")


if __name__ == "__main__":
    main()
