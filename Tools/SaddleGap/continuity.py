"""Rank fixed-pose shadow changes and review synchronized R07 replays offline.

Run with the QGIS Python environment. Each run must contain SG_course_index_stage.png
captures. Match course, index and camera logs before interpreting a comparison.
"""
import argparse
import csv
import json
from pathlib import Path
import re

import numpy as np
from PIL import Image


def frames(folder, stage):
    found = {}
    for path in folder.rglob('SG_*.png'):
        match = re.fullmatch(r'SG_(\d+)_(\d+)_(\d+)', path.stem)
        if match and int(match[3]) == stage:
            key = int(match[1]), int(match[2])
            if key in found:
                raise SystemExit(f'Duplicate {key} in {folder}')
            found[key] = path
    if not found:
        raise SystemExit(f'No stage {stage} frames in {folder}')
    return found


def paired(a, b):
    if a.keys() != b.keys():
        raise SystemExit(f'Unpaired captures {sorted(a.keys() ^ b.keys())[:10]}')
    for key in sorted(a):
        yield key, a[key], b[key]


def tiles(path):
    with Image.open(path) as image:
        if image.width * 9 != image.height * 16:
            raise SystemExit(f'Expected a 16:9 helmet camera in {path}')
        return np.asarray(image.convert('L').resize((160, 90), Image.Resampling.BOX), dtype=np.int16)


def score(before, after):
    # Fixed helmet camera. 12 px tiles at 1080p. Trim upper canopy, mirrors and dash.
    delta = tiles(after) - tiles(before)
    roi = np.zeros_like(delta, dtype=bool)
    roi[20:29, 5:155] = roi[29:38, 54:103] = roi[38:43, 61:96] = True
    roi[29:70, 5:21] = roi[29:70, 139:155] = True
    roi[46:53, 21:42] = roi[46:53, 117:139] = True
    # Four-connected, same-sign changes. Isolated noisy leaves rank below coherent pops.
    best = (0, 0, 0, 0)
    for sign in (1, -1):
        active = set(zip(*np.where(roi & (sign * delta >= 8))))
        while active:
            region = [active.pop()]
            for y, x in region:
                for point in ((y-1, x), (y+1, x), (y, x-1), (y, x+1)):
                    if point in active:
                        active.remove(point)
                        region.append(point)
            if len(region) > best[0]:
                ys, xs = np.array(region).T
                best = (len(region), round(float(delta[ys, xs].mean()), 2),
                        round(float(xs.mean() + .5) * 12), round(float(ys.mean() + .5) * 12))
    return (*best, int(np.abs(delta[roi]).max()))


def scan(args):
    pairs = paired(frames(args.run, 0), frames(args.run, 1))
    rows = [(*key, *score(a, b)) for key, a, b in pairs]
    header = ('course', 'index', 'tiles', 'meanDelta', 'centerX1080p', 'centerY1080p', 'peakAbs')
    if args.csv:
        with args.csv.open('w', newline='') as stream:
            csv.writer(stream).writerows([header, *rows])
    print(len(rows), 'pairs')
    print(*header)
    for row in sorted(rows, key=lambda r: (r[2], abs(r[3])), reverse=True)[:args.top]:
        print(*row)


PAGE = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Saddle Gap · Shadow continuity</title>
<style>
body{margin:4vh 3vw;background:#091619;color:#e6f0eb;font:16px system-ui}
h1{font-size:clamp(23px,3vw,40px);margin:.2em 0 .7em;letter-spacing:-.035em}
small,figcaption{font-weight:650;letter-spacing:.12em;color:#61e1ce;text-transform:uppercase}
section,nav{display:flex;gap:1rem;align-items:center;flex-wrap:wrap}
figure{margin:0;flex:1;min-width:min(94vw,440px)}
img{display:block;width:100%;margin:.6rem 0 1rem;border-radius:5px;aspect-ratio:16/9}
button,select{font:inherit;background:#173439;color:inherit;border:0;padding:.6em 1em;border-radius:5px}
button{background:#61e1ce;color:#031d22;min-width:6rem;cursor:pointer}
input{flex:1;accent-color:#61e1ce}output{font-variant-numeric:tabular-nums;min-width:8rem}
p{color:#a7bfbb;font-size:.9rem}
</style>
<small>Flint County &nbsp; / &nbsp; Saddle Gap R07</small><h1>Shadow continuity</h1>
<section><figure><figcaption>Before</figcaption><img alt="Before"></figure>
<figure><figcaption>After</figcaption><img alt="After"></figure></section>
<nav><select id="course" aria-label="Course"></select><button id="toggle">Pause</button>
<input type="range" aria-label="Replay frame" min="0" value="0"><output></output></nav>
<p>Scrub to pause. Use the arrow keys on the slider to step through paired frames.
Playback targets FPS_HERE frames per second for inspection. See the original PNGs for full detail.</p>
<script>
const courses=DATA_HERE, select=document.querySelector('select'), toggle=document.querySelector('button'),
slider=document.querySelector('input'), out=document.querySelector('output'), pictures=document.querySelectorAll('img');
for(const [c,rows] of Object.entries(courses)){
  select.add(new Option('Course '+c+' · '+rows[0][1].toFixed(1)+' to '+rows.at(-1)[1].toFixed(1)+' m',c));
}
let playing=true, request=0, timer;
async function show(i){
  clearTimeout(timer);
  const ticket=++request, series=courses[select.value], [index,station]=series[i], start=performance.now();
  const pair=['a','b'].map(side=>{const img=new Image();img.src=select.value+'_'+index+side+'.jpg';return img});
  try{await Promise.all(pair.map(img=>img.decode()))}
  catch{if(ticket===request)out.textContent='Missing images';return}
  if(ticket!==request)return;
  pair.forEach((img,n)=>pictures[n].src=img.src);
  slider.max=series.length-1;slider.value=i;out.textContent=station.toFixed(2)+' m · Frame '+index;
  if(playing)timer=setTimeout(()=>show((i+1)%series.length),1000/FPS_HERE-(performance.now()-start));
}
function play(on){playing=on;toggle.textContent=on?'Pause':'Play'}
toggle.onclick=()=>{play(!playing);show(+slider.value)};
slider.oninput=()=>{play(false);show(+slider.value)};
select.onchange=()=>show(0);
show(0);
</script></html>"""


def compare(args):
    def poses(folder):
        rows = (folder / 'Saved/SGPoses.txt').read_text(encoding='utf-8-sig').splitlines()
        return [line.split() for line in rows]

    replay = poses(args.before)
    if replay != poses(args.after):
        raise SystemExit('Different replay pose logs. Check station, direction and transforms.')
    stations = {(int(row[0]), int(row[1])): float(row[2]) for row in replay if int(row[4]) >= 2}
    pre = frames(args.before, 2)
    if stations.keys() != pre.keys():
        raise SystemExit('Capture keys differ from logged motion samples.')
    pairs = paired(pre, frames(args.after, 2))
    courses = {}
    args.output.mkdir(parents=True, exist_ok=True)
    for (course, index), a, b in pairs:
        courses.setdefault(course, []).append([index, stations[course, index]])
        with Image.open(a) as first, Image.open(b) as second:
            if first.size != second.size:
                raise SystemExit(f'Resolution mismatch at {course}, {index}')
            for side, image in zip('ab', (first, second)):
                image.thumbnail((args.width, args.width), Image.Resampling.LANCZOS)
                image.convert('RGB').save(args.output / f'{course}_{index}{side}.jpg', quality=92)
    page = PAGE.replace('DATA_HERE', json.dumps(courses)).replace('FPS_HERE', str(args.fps))
    target = args.output / 'index.html'
    target.write_text(page, encoding='utf-8')
    print(target, {key: len(seq) for key, seq in courses.items()})


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(required=True)
    static = commands.add_parser('scan', help='Rank frozen-view stage 0 and 1 pairs')
    static.add_argument('run', type=Path)
    static.add_argument('--top', type=int, default=15)
    static.add_argument('--csv', type=Path)
    static.set_defaults(action=scan)
    movie = commands.add_parser('compare', help='Make a local synchronized stage 2 viewer')
    movie.add_argument('before', type=Path)
    movie.add_argument('after', type=Path)
    movie.add_argument('output', type=Path)
    movie.add_argument('--fps', type=int, default=24, choices=range(1, 121), metavar='1-120')
    movie.add_argument('--width', type=int, default=960)
    movie.set_defaults(action=compare)
    options = cli.parse_args()
    options.action(options)
