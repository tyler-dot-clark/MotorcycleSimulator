"""Make a private, offline Graphics 01 review without copying capture media.

python -B Tools/MapC/graphics01_review.py INPUT.json [Review.html]

Paths are relative to INPUT.json. Only views, title and images are required.
Example (measurements are illustrative):
{"views":[{"title":"Canoe Approach","group":"Shadows","light":"Golden hour",
           "images":{"Baseline":"a.png","Ultra":"b.png","Cinematic":"c.png"},
           "a":"Baseline","b":"Ultra","crop":[0.43,0.38],"note":"Inspect the canopy."}],
 "presets":{"Ultra":"Brief configuration details"},
 "columns":["Baseline","Ultra","Cinematic"],
 "metrics":[["Average FPS",80,78,55],["P99 frame time (ms)",16,16,22]],
 "performance_note":"Matched, uncapped runs.",
 "summary":[["Heading","Review note."]],"report":"Report.md"}

Each image label selects a configuration. a and b select the initial labels.
Crop is a normalized detail center. Use arrays of matching frame paths and
fps for synchronized motion. Equal-duration constant-rate MP4/WebM clips
with fps are also supported. Check camera, lighting, timing and revision
matches upstream. The metrics describe independent runs, never playback.
"""
import argparse
import json
import os
from pathlib import Path
from urllib.parse import quote


STILLS = {".png", ".jpg", ".jpeg", ".webp", ".bmp"}
MOVIES = {".mp4", ".webm"}
PRESETS = ["Baseline", "Performance", "Balanced", "Ultra", "Cinematic"]


def render(data, source, output):
    """Validate local references and return a complete HTML document."""
    source, output = Path(source), Path(output)

    def link(name, extensions):
        path = Path(name)
        if path.anchor or ":" in name or path.suffix.lower() not in extensions:
            raise ValueError(f"Expected a relative local path, got {name!r}")
        path = source.parent / path
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty file: {path}")
        if path.resolve() == output.resolve():
            raise ValueError(f"Output would replace a reference: {path}")
        return quote(Path(os.path.relpath(path, output.parent)).as_posix())

    views = []
    for v in data["views"]:
        title = v["title"]
        images = v["images"]
        labels = list(images)
        if not title or len(labels) < 2 or not all(labels):
            raise ValueError(f"Check view title and configurations at view {len(views) + 1}")
        a = v.get("a", labels[0])
        preferred = "Ultra" if "Ultra" in labels and a != "Ultra" else next(label for label in labels if label != a)
        b = v.get("b", preferred)
        if a == b or a not in labels or b not in labels:
            raise ValueError(f"Invalid initial pair for {title}")
        x, y = v.get("crop", [0.5, 0.5])
        if not (0 <= x <= 1 and 0 <= y <= 1):
            raise ValueError(f"Invalid detail center for {title}")
        media = {}
        for key, item in images.items():
            names = item if isinstance(item, list) else [item]
            media[key] = [link(name, STILLS | MOVIES) for name in names]
        size = len(media[a])
        types = {Path(url).suffix.lower() in MOVIES for seq in media.values() for url in seq}
        movie = True in types
        if (not size or any(len(seq) != size for seq in media.values()) or
                len(types) != 1 or (movie and size > 1)):
            raise ValueError(f"Match media types and frame counts for {title}")
        fps = v.get("fps", 0)
        if (movie or size > 1) and not 0 < fps <= 240:
            raise ValueError(f"Supply source fps for {title}")
        views.append(dict(title=title, labels=labels, images=media, a=a, b=b,
                          movie=movie, fps=fps, crop=[x, y],
                          **{k: v.get(k, "") for k in ("group", "light", "note")}))

    if not views:
        raise ValueError("Expected at least one comparison")
    columns = data.get("columns", PRESETS)
    if not isinstance(columns, list) or not columns or len(set(columns)) != len(columns):
        raise ValueError("Use distinct performance column labels")
    payload = dict(views=views, presets=data.get("presets", {}), columns=columns,
                   performance_note=data.get("performance_note", ""))
    for key, count in (("metrics", len(columns) + 1), ("summary", 2)):
        rows = data.get(key, [])
        if any(not isinstance(row, list) or len(row) != count for row in rows):
            raise ValueError(f"Expected {count} columns in {key}")
        payload[key] = rows
    if data.get("report"):
        payload["report"] = link(data["report"], {".md", ".html", ".txt", ".pdf"})
    # Literal local URLs make the media discoverable by RecordingLifecycle.verify_viewers.
    encoded = json.dumps(payload, allow_nan=False, ensure_ascii=False).replace("<", r"\u003c")
    return PAGE.replace("__DATA__", encoded)


PAGE = r"""<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Flint County · Graphics 01</title>
<style>
:root{color-scheme:dark;--ink:#f7f3e9;--quiet:#abc0bc;--a:#ffca81;--b:#65ecd0;--line:#304447;--bed:#142529}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;background:#0b1619;color:var(--ink);font:15px/1.45 "Segoe UI",system-ui,sans-serif}
main{--rail:clamp(218px,17vw,280px);width:min(96vw,max(1060px,calc(177.77vh - 520px + var(--rail))),2220px);margin:auto;padding-bottom:48px}
h1,h2,h3,p,figure{margin:0}
h1{font-size:22px;letter-spacing:-.04em}
h2{font-size:24px;letter-spacing:-.04em;line-height:1.18}
h3{font-size:16px}
header,.row,.bar,nav,.controls{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
header,.bar{justify-content:space-between}
header{border-bottom:1px solid var(--line);padding:14px 0;margin-bottom:16px}
small,.tag,#counter{font-size:11px;letter-spacing:.13em;font-weight:700;text-transform:uppercase;color:var(--b)}
small{display:block}
nav{gap:20px}
a{text-decoration:none;color:var(--b);font-weight:600;font-size:14px}
a:hover{text-decoration:underline}
button,select{background:var(--bed);font:inherit;font-size:14px;font-weight:600;color:inherit;padding:6px 10px;cursor:pointer;border:1px solid var(--line);border-radius:6px}
button:hover,select:hover{border-color:var(--b)}
button:disabled{opacity:.48;cursor:default}
button[aria-pressed=true]{background:var(--b);color:#092f2a;border-color:var(--b)}
button:focus-visible,a:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--a);outline-offset:2px}
#layout{display:grid;grid-template-columns:var(--rail) minmax(0,1fr);gap:22px}
aside{display:flex;flex-direction:column;gap:10px}
#stations{height:0;flex:1;overflow:auto;position:relative;scrollbar-width:thin}
#stations button{display:flex;gap:10px;width:100%;background:none;text-align:left;border:0;border-left:3px solid transparent;border-radius:0;padding:10px;align-items:baseline}
#stations button:hover{background:#182a2c}
#stations [aria-current=true]{background:#173b38;border-left-color:var(--b)}
#stations span{display:block;font-size:12px;font-weight:400;color:var(--quiet);font-variant-numeric:tabular-nums}
#stations strong{font-weight:600}
#stations [aria-current=true] span{color:var(--b)}
#picker{display:none}
.controls{gap:6px}
#config{margin:11px 0 8px}
#config select{max-width:min(20vw,240px)}
#config label{display:flex;align-items:center;gap:7px}
#left,label[for=first] .tag,#originalA,.sideA{color:var(--a)}
#right,#originalB,.sideB{color:var(--b)}
figure{position:relative;overflow:hidden;aspect-ratio:16/9;isolation:isolate;touch-action:none;user-select:none;background:#050c0e;cursor:ew-resize;border-radius:6px}
figure img,figure canvas,figure>div{position:absolute;pointer-events:none}
figure>div{inset:0;overflow:hidden}
#rightPane{clip-path:inset(0 0 0 var(--split))}
#divider{left:var(--split);width:2px;background:white;transform:translateX(-50%);box-shadow:0 0 5px #000a}
#divider:before{content:"‹  ›";position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);color:#0a1918;background:#fff;width:34px;height:34px;font:bold 22px/32px system-ui;text-align:center;border-radius:50%;box-shadow:0 2px 10px #0008;white-space:pre}
#divider{overflow:visible}
figure strong{position:absolute;top:13px;background:#081618ed;padding:5px 11px;border-radius:4px;white-space:nowrap;max-width:45%;text-overflow:ellipsis;overflow:hidden;font-size:13px}
#left{left:13px}
#right{right:13px}
#status{display:grid;place-items:center;text-align:center;background:#0a1417fa;color:var(--quiet);padding:18px}
input{accent-color:var(--b);margin:0;cursor:pointer}
#slider{width:100%;display:block;height:20px}
#motion{background:var(--bed);padding:8px;border-radius:6px;margin:4px 0 10px}
#motion button{min-width:62px}
#timeline{flex:1;min-width:110px}
#progress{font-variant-numeric:tabular-nums}
.hint,#progress{color:var(--quiet);font-size:13px}
.hint a{font-size:13px}
#note{margin-top:10px}
#settings{display:grid;grid-template-columns:1fr 1fr;gap:18px;margin-top:10px}
#settings p{color:var(--quiet);font-size:13px}
#settings h3{font-size:14px;margin-bottom:2px}
article{margin-top:24px;padding-top:16px;border-top:1px solid var(--line)}
article h2{margin-bottom:10px}
article p{color:var(--quiet)}
#numbers{margin-top:14px;overflow:auto}
table{white-space:nowrap;width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}
th,td{text-align:right;font-size:14px;padding:7px 10px;border-bottom:1px solid var(--line)}
th:first-child{text-align:left;position:sticky;left:0;background:#0b1619}
tbody th{font-weight:400}
table .sideA{background:#392e22}
table .sideB{background:#143635}
#summary{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,310px),1fr));gap:18px 25px}
#summary h3{margin-bottom:3px}
@media(max-width:1000px){
  main{width:95vw}
  #layout{display:block}
  aside{display:grid;grid-template-columns:1fr 2fr;gap:6px;margin-bottom:14px}
  #stations,aside .bar{display:none}
  #picker{display:block}
  aside select{min-width:0}
  #config select{max-width:30vw}
  nav{gap:10px}
  .hint{gap:5px}
  #settings{grid-template-columns:1fr;gap:6px}
  figure strong{top:5px;padding:3px 5px}
  #left{left:5px}
  #right{right:5px}
}
</style>
<main>
<header>
  <div class="row">
    <svg width="61" height="45" viewBox="0 0 61 45" aria-hidden="true">
      <circle cx="43" cy="14" r="10" fill="#ffca81"/>
      <path d="M1 27L19 9L34 22L45 16L60 27V39H1Z" fill="#29796b"/>
      <path d="M1 21L16 28L31 24L42 28L60 22V39H1Z" fill="#65ecd0"/>
      <path d="M19 40Q49 32 28 29T32 24Q22 27 32 28T37 40Z" fill="#0b1619"/>
    </svg>
    <div><small>Flint County</small><h1>Graphics 01</h1></div>
  </div>
  <nav><a id="perfLink" href="#performance">Performance ↓</a><a id="notesLink" href="#notes">Findings ↓</a>
    <a hidden id="report" target="_blank" rel="noopener">Engineering report ↗</a>
  </nav>
</header>
<div id="layout">
  <aside>
    <div class="bar"><small>Comparisons</small><span id="count" class="hint"></span></div>
    <select id="group" aria-label="Filter comparisons"><option value="">All comparisons</option></select>
    <select id="picker" aria-label="Select a view"></select>
    <div id="stations"></div>
  </aside>
  <section>
    <div class="bar">
      <div><div id="counter"></div><h2 id="place"></h2></div>
      <div class="controls"><button id="prev" aria-label="Previous view">←</button><button id="next" aria-label="Next view">→</button></div>
    </div>
    <div id="config" class="bar">
      <div class="controls">
        <label for="first"><span class="tag">A</span><select id="first" aria-label="Left configuration"></select></label>
        <button id="swap" aria-label="Swap sides" title="Swap sides">⇄</button>
        <label for="second"><span class="tag">B</span><select id="second" aria-label="Right configuration"></select></label>
      </div>
      <div class="controls">
        <button data-split="100">A</button><button data-split="50">Split</button><button data-split="0">B</button>
        <button data-zoom="0">Fit</button><button data-zoom="1">1:1</button><button data-zoom="2">2×</button>
      </div>
    </div>
    <figure id="stage" aria-label="Drag to reveal either configuration">
      <div id="leftPane"></div><div id="rightPane"></div><div id="divider"></div>
      <strong id="left"></strong><strong id="right"></strong>
      <div id="status" role="status">Loading…</div>
    </figure>
    <input type="range" id="slider" aria-label="Left image percentage" min="0" max="100" step="0.1" value="50">
    <div hidden id="motion" class="row">
      <button id="play">Play</button>
      <button id="back" aria-label="Previous frame">−1</button>
      <button id="forward" aria-label="Next frame">+1</button>
      <input type="range" id="timeline" min="0" value="0" aria-label="Frame">
      <span id="progress"></span>
    </div>
    <div class="bar hint">
      <span class="row"><a id="originalA" target="_blank" rel="noopener">Original A ↗</a>
        <span id="resolution"></span><a id="originalB" target="_blank" rel="noopener">Original B ↗</a></span>
      <span>Drag to compare · Double-click to inspect · A / S / B · ← →</span>
    </div>
    <p id="note"></p>
    <div id="settings"></div>
  </section>
</div>
<article id="performance">
  <div class="bar"><div><small>Separate test runs</small><h2>Performance</h2></div><a href="#layout">Back to images ↑</a></div>
  <p id="context"></p>
  <div id="numbers"><table><thead><tr id="head"></tr></thead><tbody id="metrics"></tbody></table></div>
</article>
<article id="notes">
  <div class="bar"><h2>Findings</h2><a href="#layout">Back to images ↑</a></div>
  <div id="summary"></div>
</article>
</main>
<script>
"use strict";
const data = __DATA__;
const el = id => document.getElementById(id);
const text = (id, content) => el(id).textContent = content;
const pad = n => String(n).padStart(2,'0');
const clamp = (n, lo, hi) => Math.max(lo, Math.min(n, hi));
const stage = el('stage'), slider = el('slider'), timeline = el('timeline');
const first = el('first'), second = el('second'), group = el('group'), list = el('stations');
const splits = document.querySelectorAll('[data-split]'), zooms = document.querySelectorAll('[data-zoom]');
let views, index, view, center, pair, clips, drag, width, height, frame, count, selected;
let epoch = 0, timer, playing = false, zoom = 0;
function append(parent, tag, content) {
  const node = document.createElement(tag);
  node.textContent = content ?? '—';
  parent.append(node);
  return node;
}
function split(value) {
  slider.value = value;
  const n = Number(slider.value);
  stage.style.setProperty('--split', n + '%');
  el('divider').hidden = n === 0 || n === 100;
  el('left').hidden = n < 28;
  el('right').hidden = n > 72;
  splits.forEach(b => b.setAttribute('aria-pressed', b.dataset.split == 50 ? n > 0 && n < 100 : b.dataset.split == n));
}
slider.oninput = () => split(slider.value);
splits.forEach(b => b.onclick = () => split(b.dataset.split));
function layout() {
  if (!pair) return;
  const w = stage.clientWidth, h = stage.clientHeight;
  const dw = zoom ? width * zoom / devicePixelRatio : w;
  const dh = zoom ? height * zoom / devicePixelRatio : h;
  const offset = (size, image, focus) => image <= size ? (size - image)/2 :
    clamp(size/2 - image * focus, size - image, 0);
  for (const node of pair) {
    node.style.width = dw + 'px';
    node.style.height = dh + 'px';
    node.style.left = offset(w,dw,center[0]) + 'px';
    node.style.top = offset(h,dh,center[1]) + 'px';
    node.style.imageRendering = zoom === 2 ? 'pixelated' : 'auto';
  }
  stage.style.cursor = zoom ? 'grab' : 'ew-resize';
  text('resolution', width + ' × ' + height + (zoom ? ' · Pan away from divider' : ''));
}
new ResizeObserver(layout).observe(stage);
function magnify(value) {
  zoom = Number(value);
  zooms.forEach(b => b.setAttribute('aria-pressed', b.dataset.zoom == zoom));
  layout();
}
zooms.forEach(b => b.onclick = () => { if (!zoom) center = view.crop; magnify(b.dataset.zoom); });
stage.ondblclick = e => {
  if (!pair) return;
  const r = pair[0].getBoundingClientRect();
  center = [(e.clientX - r.left)/r.width, (e.clientY-r.top)/r.height];
  magnify((zoom + 1) % 3);
};
stage.onpointerdown = e => {
  if (!pair || !e.isPrimary || e.button) return;
  const r = stage.getBoundingClientRect(), image = pair[0].getBoundingClientRect();
  stage.setPointerCapture(e.pointerId);
  const pan = zoom && Math.abs(e.clientX - r.left - r.width * slider.value/100) > 24;
  drag = {r, image, pan, x:e.clientX, y:e.clientY};
  stage.onpointermove(e);
};
stage.onpointermove = e => {
  if (!drag || !e.isPrimary) return;
  const {r, image, x, y, pan} = drag;
  if (!pan) return split(100 * (e.clientX - r.left)/r.width);
  center = [(r.left + r.width/2 - image.left + x - e.clientX)/image.width,
            (r.top + r.height/2 - image.top + y - e.clientY)/image.height];
  layout();
};
stage.onlostpointercapture = () => drag = null;

// Load only the active pair. Commit both layers together and invalidate stale
// decodes when switching scenes, changing presets or scrubbing the timeline.
async function still(url) {
  const image = new Image();
  image.alt = '';
  image.src = url;
  await image.decode();
  return image;
}
function waitFor(video, event) {
  return new Promise((resolve, reject) => {
    const done = () => {
      video.removeEventListener(event, done);
      video.removeEventListener('error', done);
      video.error ? reject(Error('Cannot decode clip')) : resolve();
    };
    video.addEventListener(event, done);
    video.addEventListener('error', done);
  });
}
async function clip(url) {
  const video = document.createElement('video');
  video.muted = true;
  video.preload = 'auto';
  const ready = waitFor(video, 'loadeddata');
  video.src = url;
  await ready;
  return video;
}
async function sample(video, t) {
  if (video.seeking || Math.abs(video.currentTime - t) > 0.0001) {
    const ready = waitFor(video,'seeked');
    video.currentTime = t;
    await ready;
  }
  const canvas = document.createElement('canvas');
  canvas.width = video.videoWidth;
  canvas.height = video.videoHeight;
  canvas.getContext('2d').drawImage(video,0,0);
  return canvas;
}
function play(active) {
  clearTimeout(timer);
  playing = active;
  text('play', active ? 'Pause' : 'Play');
}
function failure(stamp, error) {
  if (epoch !== stamp) return;
  play(false);
  pair = null;
  for (const id of ['originalA','originalB']) el(id).removeAttribute('href');
  el('motion').hidden = true;
  el('status').hidden = false;
  text('status','Could not compare this pair. ' + error.message);
}
async function showFrame(n) {
  const stamp = ++epoch, start = performance.now();
  try {
    const urls = [first.value,second.value].map(label => view.images[label][clips ? 0 : n]);
    const images = await Promise.all(clips ? clips.map(v => sample(v,(n + 0.5)/view.fps)) : urls.map(still));
    if (stamp !== epoch) return;
    const [a,b] = images;
    width = a.naturalWidth || a.width;
    height = a.naturalHeight || a.height;
    if (width !== (b.naturalWidth || b.width) || height !== (b.naturalHeight || b.height))
      throw Error('The image dimensions differ.');
    frame = n;
    pair = images;
    stage.style.aspectRatio = width + '/' + height;
    el('leftPane').replaceChildren(a);
    el('rightPane').replaceChildren(b);
    el('originalA').href = urls[0];
    el('originalB').href = urls[1];
    layout();
    el('status').hidden = true;
    el('motion').hidden = count < 2;
    timeline.max = count - 1;
    timeline.value = n;
    text('progress', (n + 1) + ' / ' + count + ' · ' + view.fps + ' fps source');
    if (playing) timer = setTimeout(() => showFrame((n+1)%count),
      Math.max(0, 1000 / view.fps - (performance.now() - start)));
  } catch (error) { failure(stamp,error); }
}
function seek(n) { play(false); showFrame((n + count)%count); }
el('back').onclick = () => seek(frame-1);
el('forward').onclick = () => seek(frame+1);
timeline.oninput = () => seek(+timeline.value);
el('play').onclick = () => { play(!playing); if (playing) showFrame((frame+1)%count); else ++epoch; };

function compareMetrics() {
  el('settings').replaceChildren();
  const keys = [first.value,second.value];
  keys.forEach((name,i) => {
    const box = append(el('settings'),'div','');
    append(box,'h3',name).className = i ? 'sideB' : 'sideA';
    if (Object.hasOwn(data.presets,name)) append(box,'p',data.presets[name]);
    const column = data.columns.indexOf(name) + 1;
    if (column && data.metrics.length) {
      const values = data.metrics.slice(0,2).map(row => row[0] + ' ' + (row[column] ?? '—'));
      append(box,'p','Test runs · ' + values.join(' · '));
    }
  });
  for (const row of document.querySelectorAll('#numbers tr')) {
    data.columns.forEach((key,i) => row.cells[i+1].className =
      key === first.value ? 'sideA' : key === second.value ? 'sideB' : '');
  }
}
async function compare() {
  const stamp = ++epoch;
  play(false);
  clips = pair = null;
  el('status').hidden = false;
  text('status','Loading pair…');
  el('motion').hidden = true;
  text('resolution','');
  for (const id of ['originalA','originalB']) el(id).removeAttribute('href');
  text('left',first.value);
  text('right',second.value);
  compareMetrics();
  try {
    count = view.images[first.value].length;
    if (view.movie) {
      const videos = await Promise.all([first.value,second.value].map(k => clip(view.images[k][0])));
      if (stamp !== epoch) return;
      const frames = videos.map(v => Math.round(v.duration * view.fps));
      if (!frames[0] || frames[0] !== frames[1]) throw Error('The clip lengths differ.');
      count = frames[0];
      clips = videos;
    }
    showFrame(Math.min(frame,count-1));
  } catch (error) { failure(stamp,error); }
}
function setPair(a,b) {
  selected = [a,b];
  first.value = a;
  second.value = b;
  compare();
}
first.onchange = () => setPair(first.value, first.value === second.value ? selected[0] : second.value);
second.onchange = () => setPair(second.value === first.value ? selected[1] : first.value, second.value);
el('swap').onclick = () => setPair(second.value,first.value);
function select(n) {
  index = (n+views.length)%views.length;
  view = views[index];
  const button = list.children[index];
  for (const row of list.children) row.setAttribute('aria-current', row === button);
  if (button.offsetTop < list.scrollTop) list.scrollTop = button.offsetTop;
  else if (button.offsetTop + button.offsetHeight > list.scrollTop + list.clientHeight)
    list.scrollTop = button.offsetTop + button.offsetHeight - list.clientHeight;
  el('picker').selectedIndex = index;
  text('counter',[pad(index+1)+' / '+pad(views.length),view.group,view.light].filter(Boolean).join(' · '));
  text('place',view.title);
  text('note',view.note);
  center = view.crop;
  frame = 0;
  for (const input of [first,second]) {
    input.replaceChildren();
    for (const label of view.labels) input.add(new Option(label,label));
  }
  setPair(view.a,view.b);
}
function filter() {
  views = data.views.filter(v => !group.value || v.group === group.value);
  list.replaceChildren();
  el('picker').replaceChildren();
  text('count',views.length + (views.length === 1 ? ' view' : ' views'));
  views.forEach((v,i) => {
    const info = [v.group,v.light,v.movie || v.images[v.a].length > 1 ? '▶ Motion' : ''].filter(Boolean).join(' · ');
    el('picker').add(new Option([pad(i+1),v.title,info].filter(Boolean).join(' · '),i));
    const row = append(list,'button','');
    append(row,'span',pad(i+1));
    append(append(row,'strong',v.title),'span',info);
    row.onclick = () => select(i);
  });
  select(0);
}
for (const key of new Set(data.views.map(v => v.group).filter(Boolean))) group.add(new Option(key,key));
group.onchange = filter;
el('picker').onchange = () => select(el('picker').selectedIndex);
el('prev').onclick = () => select(index-1);
el('next').onclick = () => select(index+1);
document.onkeydown = e => {
  if (e.altKey || e.ctrlKey || e.metaKey || e.target.tagName === 'SELECT') return;
  if (e.target.tagName === 'INPUT' && e.key.startsWith('Arrow')) return;
  const action = {a:()=>split(100),s:()=>split(50),b:()=>split(0),d:()=>magnify((zoom+1)%3),
    arrowleft:()=>select(index-1),arrowright:()=>select(index+1)}[e.key.toLowerCase()];
  if (action) { e.preventDefault(); action(); }
};
for (const label of ['Metric',...data.columns]) append(el('head'),'th',label);
for (const [label,...values] of data.metrics) {
  const row = append(el('metrics'),'tr','');
  append(row,'th',label).scope = 'row';
  for (const value of values) append(row,'td',value);
}
for (const [heading,body] of data.summary) {
  const block = append(el('summary'),'div','');
  append(block,'h3',heading);
  append(block,'p',body);
}
text('context',data.performance_note);
el('performance').hidden = el('perfLink').hidden = !data.metrics.length;
el('notes').hidden = el('notesLink').hidden = !data.summary.length;
if (data.report) {
  el('report').hidden = false;
  el('report').href = data.report;
}
split(50);
magnify(0);
filter();
</script></html>
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path)
    parser.add_argument("output", nargs="?", type=Path)
    args = parser.parse_args()
    output = args.output or args.source.with_name("Review.html")
    if output.suffix.lower() not in {".html", ".htm"} or output.resolve() == args.source.resolve():
        parser.error("Choose a separate HTML output file")
    data = json.loads(args.source.read_text(encoding="utf-8-sig"))
    page = render(data, args.source, output)
    output.write_text(page, encoding="utf-8")
    print(f"{len(data['views'])} comparisons in {output.resolve()}")


if __name__ == "__main__":
    main()
