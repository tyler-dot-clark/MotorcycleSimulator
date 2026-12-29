"""Offline local utility atlas from the approved Living County coverage and Power.txt."""
import argparse
from collections import defaultdict, deque
import json
import math
from pathlib import Path
import zlib


def read_network(network, living):
    header, _, payload = (network/'Power.txt').read_bytes().partition(b'\n')
    version, county, crc, n, m = header.split()
    if (version != b'POWER01' or zlib.crc32((living/'County.txt').read_bytes()) != int(county)
            or zlib.crc32(payload) != int(crc)):
        raise ValueError('Mismatched Living County power bake')
    rows = payload.decode('ascii').splitlines()
    if len(rows) != int(n)+int(m):
        raise ValueError('Truncated network')
    nodes = {}
    for row in rows[:int(n)]:
        uid, kind, _, x, y, *_ = row.split()
        nodes[uid] = [round(float(x), 3), round(float(y), 3), int(kind)]
    if len(nodes) != int(n):
        raise ValueError('Duplicate pole or mast')
    links = []
    primary = defaultdict(list)
    for row in rows[int(n):]:
        a, b, kind, sag = row.split()
        if a not in nodes or b not in nodes:
            raise ValueError(f'Missing span endpoint {a}–{b}')
        links.append([a, b, int(kind)])
        if kind == '0':
            primary[a].append(b)
            primary[b].append(a)

    # Reconstruct reachability from the delivered file. A house must never
    # provide a backfeed from one otherwise separate line to another.
    parents = {k: None for k, v in nodes.items() if v[2] == 2}
    queue = deque(parents)
    while queue:
        a = queue.popleft()
        for b in primary[a]:
            if b not in parents:
                parents[b] = a
                queue.append(b)
    for a, b, kind in links:
        if kind and a in parents and nodes[a][2] in (1, 5) and nodes[b][2] in (3, 4):
            parents[b] = a
    return nodes, links, parents, [a for a, ns in primary.items() if len(ns) > 2]


def along(axis, distance):
    """Only approximate the road station when no site was supplied."""
    distance = max(0, distance)
    for a, b in zip(axis, axis[1:]):
        span = math.dist(a, b)
        if span > 0 and distance <= span:
            return [round(x+(y-x)*distance/span, 2) for x, y in zip(a, b)]
        distance -= span
    return axis[-1]


def atlas(living, network, yard=None):
    nodes, links, parents, branches = read_network(network, living)
    coverage = json.loads((living/'Coverage.json').read_text(encoding='utf-8-sig'))
    data = json.loads((network/'Audit.json').read_text(encoding='utf-8-sig'))
    if yard is None:
        yard = living.parents[1]/'ArcRoads'/living.name/'Yard'
    names = {}
    if (yard/'Roads.txt').exists():
        for line in (yard/'Roads.txt').read_text().splitlines():
            road, *_, name = line.split(maxsplit=7)
            names[road] = name
    roads = {k: [names.get(k, f'FC-{int(k):04}'), v['axis']] for k, v in coverage['roads'].items()}
    homes = {h['id']: h for h in coverage['homes']}
    sites = []
    for uid, s in data['sites'].items():
        mast = str(s['mast']) if s.get('mast') is not None else None
        road, station = str(s.get('road') or ''), s.get('station')
        home = homes.get(uid, {})
        point = (nodes.get(mast) or home.get('home') or s.get('tap') or s.get('anchor') or [])[:2]
        approximate = not point and road in roads and station is not None
        if approximate:
            point = along(roads[road][1], station)
        status = ('new' if nodes[mast][2] == 4 else 'existing') if mast in parents else 'gap' if mast else 'omitted'
        sites.append(dict(id=uid, road=road, station=station, mast=mast, point=point,
                          status=status, approximate=approximate, reason=s.get('reason') or ''))
    sites.sort(key=lambda s: (roads.get(s['road'], [''])[0], s['station'] or 0, s['id']))
    drives = [[[round(x, 2), round(y, 2)] for x, y, *_ in h['path'][::3]]
              for h in homes.values() if h.get('path')]
    distance = sum(math.dist(nodes[a][:2], nodes[b][:2]) for a, b, kind in links if not kind)
    return dict(nodes=nodes, links=links, parents=parents, branches=branches, roads=roads,
                sites=sites, drives=drives, km=round(distance/1000, 2))


def render(data):
    embedded = json.dumps(data, ensure_ascii=True, allow_nan=False, separators=(',', ':')).replace('<', r'\u003c')
    return HTML.replace('__DATA__', embedded)


HTML = r'''<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Flint County · Power lines</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#f8f7ef;color:#19372f;font:15px/1.45 system-ui,sans-serif}
header,nav,.key,.row{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
header{padding:16px 22px;background:#143d38;color:#fff8de;justify-content:space-between}
h1{font:600 26px/1.2 Georgia,serif;margin:0}small{font-size:11px;letter-spacing:.12em;font-weight:700}
header small{color:#f7c787}#stats{font-variant-numeric:tabular-nums;font-size:14px}
main{display:grid;grid-template-columns:minmax(0,1fr) 322px}
#chart{position:relative;height:calc(100dvh - 88px);min-height:440px;overflow:hidden;background:#e6e8d8}
canvas{width:100%;height:100%;touch-action:none;cursor:grab;display:block}
canvas:active{cursor:grabbing}
aside{padding:19px;background:#fffdf6;max-height:calc(100dvh - 88px);display:flex;gap:12px;flex-direction:column}
button,input,select{font:inherit;border:1px solid #bac6b7;background:#fffdf6;color:#19372f;padding:7px 10px;border-radius:5px}
button{cursor:pointer}button:hover,button[aria-current=true]{background:#d9eae1;border-color:#406558}
nav,.key,#tip{position:absolute;padding:7px;box-shadow:0 2px 10px #2e3a301e;background:#fffdf6f5;border-radius:6px;gap:6px}
nav{left:13px;top:13px}.key{left:13px;bottom:12px;font-size:12px;gap:10px;margin-right:12px}
.key i{font-style:normal;font-weight:800;margin-right:4px;font-size:16px}
#tip{display:none;pointer-events:none;font:12px system-ui;max-width:240px;overflow-wrap:anywhere}
#detail{padding:11px;background:#eff2e8;border-left:3px solid #146861;font-size:13px;overflow-wrap:anywhere}
#detail b{font-size:15px}#detail div{margin:4px 0}
#list{overflow:auto;min-height:100px;display:grid;align-content:start;gap:5px}
#list button{text-align:left;border:1px solid #d1d8cc;font-size:13px;overflow-wrap:anywhere}
#list span{display:block;font-size:12px;color:#52635a}
#list .gap,#list .omitted{border-left:3px solid #b84632}
#list .new{border-left:3px solid #037774}
input,select{width:100%}.row{gap:6px;font-size:13px}
#focus{background:#164f45;color:white}#focus:disabled{opacity:.45;cursor:default}
@media(max-width:800px){main{grid-template-columns:1fr}#chart{height:56dvh;min-height:360px}
aside{max-height:none}#list{max-height:340px}header{gap:6px;padding:12px}#stats{font-size:12px}.key{gap:6px}}
</style>
<header><div><small>FLINT COUNTY · LIVING COUNTY 01.2</small><h1>Overhead power lines</h1></div><div id="stats"></div></header>
<main><div id="chart"><canvas id="view" aria-label="Power network on the playable roads"></canvas>
<nav><button id="out" aria-label="Zoom out">−</button><button id="zoom" aria-label="Zoom in">+</button>
<button id="reset">County</button><button id="trace">Full trace</button></nav>
<div class="key"><span><i style="color:#85897f">━</i>Road</span><span><i style="color:#07675e">━</i>Primary</span>
<span><i style="color:#a25b05">━</i>Drop</span><span><i style="color:#173a38">◆</i>Feed</span>
<span><i style="color:#356ba0">●</i>Branch</span><span><i style="color:#be4938">×</i>Exception</span>
<span><i style="color:#d24e23">━</i>Trace</span></div><div id="tip"></div></div>
<aside><small>FOLLOW A SERVICE</small>
<div id="detail" aria-live="polite"></div>
<div class="row"><button id="focus">At the property</button><button id="clear">Clear selection</button></div>
<input id="query" type="search" placeholder="Find a road or site ID" aria-label="Find a road or site ID">
<select id="filter" aria-label="Filter by status"></select>
<div id="list"></div>
</aside></main>
<script>
'use strict';
const {nodes,links,parents,branches,roads,sites,drives,km}=__DATA__;
const $=id=>document.getElementById(id), canvas=$('view'), ctx=canvas.getContext('2d');
const pairs=Object.entries(nodes), feeds=pairs.filter(([,p])=>p[2]===2), roadData=Object.values(roads);
const all=roadData.flatMap(r=>r[1]).concat(Object.values(nodes));
const colors=['#07675e','#a25b05'], labels={existing:'Existing service',new:'Added service',gap:'Disconnected',omitted:'Omitted'};
let width,height,cx,cy,scale,minimum,selected=null,path=[],drag=null;
const screen=p=>[(p[0]-cx)*scale+width/2,(p[1]-cy)*scale+height/2];
const centre=p=>{cx=p[0];cy=p[1]};
function fit(points){
  const xs=points.map(p=>p[0]),ys=points.map(p=>p[1]);
  const left=Math.min(...xs),right=Math.max(...xs),top=Math.min(...ys),bottom=Math.max(...ys);
  centre([(left+right)/2,(top+bottom)/2]);
  scale=Math.min((width-78)/Math.max(right-left,100),(height-145)/Math.max(bottom-top,100));
}
function zoom(by,x=width/2,y=height/2){
  let next=Math.min(10,Math.max(minimum,scale*by));
  cx+=(x-width/2)*(1/scale-1/next);cy+=(y-height/2)*(1/scale-1/next);
  scale=next;draw();
}
function stroke(points,color,line){
  if(!points.length)return;
  ctx.strokeStyle=color;ctx.lineWidth=line;ctx.beginPath();
  for(const p of points)ctx.lineTo(...screen(p));
  ctx.stroke();
}
function symbol(p,color,size,kind='dot'){
  let [x,y]=screen(p);
  ctx.beginPath();ctx.fillStyle=color;ctx.lineWidth=1;ctx.strokeStyle='#fffdf6';
  if(kind==='omit'){
    ctx.strokeStyle=color;ctx.lineWidth=2;ctx.moveTo(x-size,y-size);ctx.lineTo(x+size,y+size);
    ctx.moveTo(x+size,y-size);ctx.lineTo(x-size,y+size);
  }else{
    if(kind==='feed'){ctx.moveTo(x,y-size);ctx.lineTo(x+size,y);ctx.lineTo(x,y+size);ctx.lineTo(x-size,y);ctx.closePath()}
    else ctx.arc(x,y,size,0,Math.PI*2);
    ctx.fill();
  }
  ctx.stroke();
}
function label(text,x,y){
  ctx.textAlign='center';ctx.font='600 12px system-ui';ctx.strokeStyle='#f8f8eee8';ctx.lineWidth=4;
  ctx.strokeText(text,x,y);ctx.fillStyle='#3b5549';ctx.fillText(text,x,y);
}
function draw(){
  ctx.clearRect(0,0,width,height);ctx.lineCap='round';ctx.lineJoin='round';
  if(scale>.45)for(const p of drives)stroke(p,'#bdbfae',Math.max(1,scale*3));
  for(const [name,axis] of roadData)stroke(axis,'#919889',Math.max(3,scale*6));
  for(const [a,b,k] of links)stroke([nodes[a],nodes[b]],colors[k],k?2:1.8);
  const route=path.map(id=>nodes[id]);
  stroke(route,'#fffbe5',6);stroke(route,'#d24e23',3.4);
  if(scale>.55)for(const [,p] of pairs){
    if(p[2]===0)symbol(p,'#356c58',2.3);
    if(p[2]===1||p[2]===5)symbol(p,'#a25b05',3.5);
  }
  for(const id of branches)symbol(nodes[id],'#356ba0',4);
  for(const [,p] of feeds)symbol(p,'#173a38',8,'feed');
  for(const s of sites)if(s.point.length){
    if(!s.mast || s.status==='gap')symbol(s.point,'#be4938',4,'omit');
    else symbol(s.point,'#a25b05',s.status==='new'?5:3.5);
  }
  if(selected?.point.length)symbol(selected.point,'#d24e23',7);
  const used=[],seen=new Set();
  for(const [name,axis] of [...roadData].sort((a,b)=>b[1].length-a[1].length)){
    if(seen.has(name))continue;
    let [x,y]=screen(axis[Math.floor(axis.length/2)]);y-=17;
    if(x<60||y<72||x>width-60||y>height-65||used.some(([a,b])=>Math.abs(x-a)<115&&Math.abs(y-b)<25))continue;
    label(name,x,y);used.push([x,y]);seen.add(name);
  }
  label('↑ N',width-30,26);
  const step=[1,2,5,10,20,50,100,200,500,1000,2000,5000,10000].filter(s=>s*scale<100).pop()||1;
  ctx.fillStyle='#173a38';ctx.fillRect(width-18-step*scale,55,step*scale,3);
  label(step>=1000?step/1000+' km':step+' m',width-18-step*scale/2,48);
}
function locationText(s){
  return [roads[s.road]?.[0],s.road?'FC-'+s.road.padStart(4,'0'):'',s.station!=null?Math.round(s.station)+' m':''].filter(Boolean).join(' · ');
}
function renderList(){
  const term=$('query').value.toLowerCase().trim(),filter=$('filter').value;
  $('list').replaceChildren();
  for(const s of sites){
    const place=locationText(s);
    if(filter!=='all'&&s.status!==filter||!(s.id+' '+place).toLowerCase().includes(term))continue;
    let row=document.createElement('button'),line=document.createElement('span');
    row.className=s.status;row.textContent=place||s.id;
    line.textContent=labels[s.status]+(place?' · '+s.id:'');
    row.append(line);row.onclick=()=>choose(s);row.setAttribute('aria-current',s===selected);
    $('list').append(row);
  }
  if(!$('list').children.length)$('list').textContent='No matching sites.';
}
function choose(s){
  selected=s;path=[];
  for(let id=s?.mast;id!=null && nodes[id] && !path.includes(id);id=parents[id])path.push(id);
  const detail=$('detail');detail.replaceChildren();
  const put=(text,tag='div')=>{let el=document.createElement(tag);el.textContent=text;detail.append(el)};
  if(!s)put('Choose a site or click a marker to trace its line. Drag to pan and scroll to zoom. Poles appear as you zoom in.');
  else{
    put(locationText(s)||s.id,'b');put(s.id+' · '+labels[s.status]);
    if(s.mast in parents){
      put('Feed '+path[path.length-1]+' · '+(path.length-1)+' spans');
      const junction=path.findIndex(id=>branches.includes(id));
      if(junction>0){
        let metres=0;
        for(let i=2;i<=junction;i++){
          const a=nodes[path[i-1]],b=nodes[path[i]];
          metres+=Math.hypot(a[0]-b[0],a[1]-b[1]);
        }
        put('First branch '+path[junction]+' · '+(junction===1?'at the transformer':Math.round(metres)+' m along the line from the transformer'));
      }
    }
    if(s.reason)put(s.reason);
    if(!s.point.length)put('No site position recorded.');
    if(s.approximate)put('Approximate road station only.');
  }
  $('trace').disabled=path.length<2;$('focus').disabled=!s?.point.length;
  renderList();if(path.length>1)fit(path.map(id=>nodes[id]));else if(s?.point.length){centre(s.point);scale=1.2}else fit(all);
  draw();
}
function nearest(x,y,items){
  let hit=null,d=13;
  for(const [item,p] of items){
    const [a,b]=screen(p),r=Math.hypot(x-a,y-b);
    if(r<d){hit=item;d=r}
  }
  return hit;
}
const marks=sites.filter(s=>s.point.length).map(s=>[s,s.point]);
canvas.onwheel=e=>{e.preventDefault();zoom(Math.exp(-e.deltaY*.0015),e.offsetX,e.offsetY)};
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);drag=[e.offsetX,e.offsetY,cx,cy];$('tip').style.display='none'};
canvas.onpointermove=e=>{
  const x=e.offsetX,y=e.offsetY;
  if(drag){cx=drag[2]-(x-drag[0])/scale;cy=drag[3]-(y-drag[1])/scale;draw();return}
  const s=nearest(x,y,marks),id=nearest(x,y,pairs),tip=$('tip');
  tip.textContent=s?s.id+' · '+labels[s.status]:id?['Pole','Transformer','Feed','Mast','Added mast','Added transformer'][nodes[id][2]]+' '+id:'';
  tip.style.display=tip.textContent?'block':'none';tip.style.left=Math.min(width-244,x+12)+'px';tip.style.top=Math.max(0,y-44)+'px';
};
canvas.onpointerup=e=>{
  if(drag && Math.hypot(e.offsetX-drag[0],e.offsetY-drag[1])<4){
    let s=nearest(e.offsetX,e.offsetY,marks);if(s)choose(s);
  }
  drag=null;
};
canvas.onpointercancel=()=>drag=null;canvas.onpointerleave=()=>$('tip').style.display='none';
$('zoom').onclick=()=>zoom(1.8);$('out').onclick=()=>zoom(1/1.8);
$('reset').onclick=()=>{fit(all);draw()};$('clear').onclick=()=>choose(null);
$('trace').onclick=()=>{fit(path.map(id=>nodes[id]));draw()};
$('focus').onclick=()=>{centre(selected.point);scale=Math.max(1.4,Math.min(width,height)/190);draw()};
$('query').oninput=renderList;$('filter').onchange=renderList;
for(const [k,v] of Object.entries({all:'All sites',...labels})){
  const count=sites.filter(s=>k==='all'||s.status===k).length;
  if(count)$('filter').add(new Option(v+' ('+count+')',k));
}
$('stats').textContent=km+' km of primary runs  ·  '+pairs.filter(([,p])=>p[2]!==3&&p[2]!==4).length+' poles  ·  '+sites.filter(s=>s.mast in parents).length+' connected sites';
function resize(){
  width=canvas.clientWidth;height=canvas.clientHeight;const ratio=window.devicePixelRatio||1;
  canvas.width=width*ratio;canvas.height=height*ratio;ctx.setTransform(ratio,0,0,ratio,0,0);
  fit(all);minimum=scale*.8;draw();
}
resize();window.onresize=resize;choose(null);
</script></html>'''


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('living', type=Path)
    ap.add_argument('network', type=Path)
    ap.add_argument('--yard', type=Path)
    args = ap.parse_args()
    data = atlas(**vars(args))
    out = args.network/'Map.html'
    out.write_text(render(data), encoding='utf-8')
    print(out, len(data['sites']), 'sites,', len(data['branches']), 'branches,', data['km'], 'km')
