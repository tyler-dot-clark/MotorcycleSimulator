"""Offline, private bill of materials for the Farm 3E B ride.

Run from the project root with a -FarmInventory B session. The shader and mesh
witnesses are maxima, not totals across views. No raw media or profiles are read.
"""
import argparse
import csv
import hashlib
import json
import math
import re
import struct
from collections import Counter, defaultdict
from functools import lru_cache
from pathlib import Path

OUT = Path('Saved/FlintCounty3E')
LAB = '/Game/ArtLab/'
SURFACES = {'01', '02', '03', '07', '08'}
MODELS = {'04', '09', '10', '41', '42'}
NOTES = {
    '01': 'Gravel fines in working tracks, margins and transition zones. Distinct from 11.',
    '02': 'Pasture, harvested fields and margins. Land use still comes from the county.',
    '03': 'Exposed soil, dirt shoulders and yard wear on existing faces.',
    '04': 'Instanced red oak on selected original county roots. Reduced LODs, alpha fades and fitted crowns. Other trees retain their species, roots and crash envelopes.',
    '05': 'Listing disallows AI use. Held outside the project.',
    '06': 'Restricted AI terms and library only. No plugin or project installation.',
    '07': 'Leaf litter on woodland ground, outside the existing wet banks.',
    '08': 'Road wear on existing sealed lanes. No extra road slab.',
    '09': 'Curbside herbs under rails, on rough margins and among regrowth. The model pool includes three additional variants D, E and F beyond the final lab scene.',
    '10': 'Existing hay rolls keep their placement and exclusion zones.',
    '11': 'Alternate road source. The approved gravel reference uses 01.',
    '12': 'Alternate asphalt. Farm 3E uses 08.',
    '13': 'The scattered stones are the lab’s flattened sphere and MI_Chip finish.',
    '14': 'Conflicting AI terms. Existing mailbox geometry remains.',
    '15': 'A whole building would change the approved barn dimensions. The existing shell carries fitted boards and trim.',
    '16': 'Timber uses the project’s Farm 3E wood finish.',
    '17': 'Roof detailing uses the lab sheet finish and site-driven geometry.',
    '18': 'Existing safety structures and crash geometry retained.',
    '19': 'Water and shoreline habitats retain the waterfront treatment.',
    '20': 'No cliff or landform replacement in this trial.',
    '21': 'No active sawmill required by the approved sites.',
    '22': 'Generated content held for suitability review. Existing Motor Works retained.',
    '23': 'Workshop interiors are outside this exterior study.',
    '24': 'Library only. Requires experimental foliage tooling. No plugin changes.',
    '40': 'Skipped during procurement. The accepted BEND cotton rows are preserved.',
    '41': 'Five green variants in unmown margins, under rails and in yard regrowth. The final ArtLab hedgerow and distance materials override both original mesh slots. M_41 and M_41_Billboard are source dependencies only.',
    '42': 'Five dry variants vary with the local light and mowing pattern. They share the same reservation and streaming rules as the green clumps.',
    '43': 'Regional fit unverified. Native understorey retained.',
    '44': 'The GIS fence and gate lengths require fitted timber. The lab modular post is excluded.',
    '45': 'No new drainage or culvert footprint authorized. Existing crossing retained.',
    '46': 'Library only. Engine compatibility unconfirmed.',
    '47': 'Caged fixture differs from the intended lighting. Existing lamps retained.',
    '53': 'No utility corridor or pole move approved. Existing site infrastructure retained.',
    '54': 'Both homes retain their current setbacks, entrances and shells.'
}
SUBS = {'13', '15', '16', '17', '44'}
HOLDS = {'05', '06', '14', '22', '24', '46'}
SPECIAL = {'SM_Oak': '04', 'M_OakLeaf': '04', 'M_Bark': '04', 'M_Bale': '10',
           'SM_Bale': '10', 'M_Weeds': '09', 'M_WeedFar': '09',
           'M_Hedgerow': '41', 'M_HedgerowFar': '41', 'SM_Pipe': '45',
           'M_Asphalt': '08', 'M_Grass': '02', 'M_Soil': '03',
           'M_Litter': '07', 'M_Gravel': '01'}
STUDIO = {
    'Rake': 'Harvested ground • the stem height now follows the local card origin.',
    'Chip': 'Loose margins • small flattened pebbles follow the sampled normal.',
    'Zinc': 'Gate finish • iron fittings and zinc tubes follow the GIS hinge.',
    'Tube': 'Gate finish • parent of the zinc instance.',
    'Oxide': 'Barn siding • the board frame follows the building.',
    'Wood': 'Woodwork and posts • grain follows the site frame.',
    'Forged': 'Brackets and metal fittings.',
    'Recess': 'Barn • sliding door recess and shadows.',
    'Metal': 'Sheet metal • roof trims and hardware.',
}


def asset_id(path):
    name = path.rsplit('/', 1)[-1]
    if name.startswith('SM_Weed'):
        return '09'
    if name.startswith('SM_Fence'):
        return '44'
    if name.startswith('SM_Pole'):
        return '53'
    match = re.match(r'(?:T|SM|M)_(\d\d)(?:_|$)', name)
    return match[1] if match else SPECIAL.get(name, 'studio')


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def read_csv(path):
    with path.open(newline='', encoding='utf-8-sig') as f:
        yield from csv.DictReader(f)


def records(log, marker):
    for row in re.finditer(re.escape(marker) + r' ([^\r\n]+)', log):
        yield dict(re.findall(r'(\w+)=(\S+)',row[1]))


def package(name):
    return name.split('.')[0].replace('<new>/', LAB+'Pasture3E/')


def signature(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def locate_roads(root):
    """Descriptive proximity only. Never use nearest roads to infer access."""
    import numpy as np
    with (root/'Surface.bin').open('rb') as f:
        _, n, _, _ = struct.unpack('<8sIII', f.read(20))
        axis = list(struct.iter_unpack('<6d',f.read(48*n)))
    points = []
    for line in (root/'Roads.txt').read_text().splitlines():
        road, first, total, *_, name = line.split(maxsplit=7)
        points.extend((x, y, road+' · '+name) for _,x,y,*_ in axis[int(first):int(first)+int(total)])

    px,py=np.array([p[:2] for p in points]).T.copy()

    @lru_cache(None)
    def nearest(i, j):
        return points[np.argmin((px-i*4)**2+(py-j*4)**2)][2]

    return lambda x,y: nearest(round(float(x)/4),round(float(y)/4))


def lab_inventory(artlab, out):
    manifest = load(out/('Extended.json' if (out/'Extended.json').exists() else 'Assets.json'))
    prepared = load(out/'Prepared.json') if (out/'Prepared.json').exists() else {}
    root = artlab/'Content/ArtLab'
    source = sorted(LAB+p.relative_to(root).with_suffix('').as_posix()
                    for p in root.rglob('*') if p.suffix in ('.uasset','.umap'))
    final = load(artlab/'Saved/Pasture3E/auditFinal.json')
    reference = Counter()
    for name,row in final['actors'].items():
        if row['visible']:
            for path in [row['mesh'],*row['materials']]:
                reference[package(path)] += final['counts'].get(name,1)
    files = {}
    for key,row in manifest.items():
        src = root/(key+'.uasset')
        dst = Path('Content/ArtLab')/(key+'.uasset')
        if signature(src)!=row['sha256']:
            raise ValueError('Changed approved source '+key)
        files[LAB+key] = dict(source=LAB+key, destination=LAB+key, id=asset_id(key),
                              source_hash=row['sha256'],local_hash=signature(dst),
                              dependencies=[LAB+k for k in row['dependencies']],
                              reference=reference[LAB+key],editor=prepared.get(key))
    return source,files,reference


def observe(log, plants):
    locate = locate_roads(Path('Saved/Land11/Yard07'))
    counts,roles,areas = Counter(),defaultdict(Counter),defaultdict(Counter)
    groups = {'Farm3EOakShade':LAB+'Batch01/Meshes/SM_Oak','Farm3EOakStand':LAB+'Batch01/Meshes/SM_Oak'}
    expected = Counter()
    submitted = {}
    mismatched = []
    for row in records(log, 'Farm3E plant'):
        key = package(row['asset'])
        groups[row['group']] = key
        expected[key] = int(row['prepared'])

    def add(key,x,y,role,n=1):
        counts[key]+=n
        roles[key][role]+=n
        areas[key][locate(x,y)]+=n

    for row in read_csv(plants):
        add(package(row['asset']),row['x_m'],row['y_m'],row['role'])
    for key,n in expected.items():
        if counts[key]!=n:
            raise ValueError('Placement CSV disagrees with template '+key)
    for marker in ['FarmOak site','FarmInventory craft']:
        seen = set()
        for row in records(log,marker):
            key=package(row['asset']) if 'asset' in row else LAB+'Batch01/Meshes/SM_Oak'
            point=(key,row['x'],row['y'],row['role'])
            if point not in seen:
                add(*point,int(row.get('count',1)))
                seen.add(point)
    for page,group,n,active in re.findall(r'Farm3E submit page=(.*?) group=(\S+) prepared=(\d+) active=(\d+)', log):
        if n!=active:
            mismatched.append([page,group,n,active])
        if group in groups:
            submitted[group,page] = int(active)
    active, pages = Counter(),Counter()
    for (group,page),n in submitted.items():
        key=groups[group]
        active[key]+=n
        pages[key]+=1
    draws = {}
    bound = defaultdict(set)
    for row in records(log, 'FarmBound'):
        bound[package(row['material'])].add(package(row['texture']))
    for row in records(log,'FarmDraw'):
        pair=package(row['mesh']),package(row['material'])
        peak=draws.setdefault(pair,dict(mesh=pair[0],material=pair[1],resident=0,recent=0))
        peak['resident']=max(peak['resident'],int(row['instances']))
        peak['recent']=max(peak['recent'],int(row['recentComponentInstances']))
    draws=list(draws.values())
    for pair in draws:
        pair['textures']=sorted(bound.get(pair['material'],[]))
    live = {}
    for key in sorted(counts):
        pairs=[p for p in draws if key in (p['mesh'],p['material'])]
        live[key]=dict(prepared=counts[key],roles=roles[key],coverage=areas[key],
                       peak=max((p['resident'] for p in pairs),default=None),
                       seen=max((p['recent'] for p in pairs),default=None),
                       submitted=active[key] if key in groups.values() else None,
                       pages=pages[key] if key in groups.values() else None)
    surface={}
    for row in records(log,'Farm3E active=1'):
        surface.update(row)
    triangles={row['lod']:int(row['triangles']) for row in records(log,'FarmOak') if 'triangles' in row}
    return live,draws,mismatched,surface,triangles


def verify_ground(plants):
    """Recompute barycentric support from raw GIS triangles, independent of UE."""
    import numpy as np
    root=Path('Saved/Land11/Yard07')
    with (root/'Surface.bin').open('rb') as stream:
        _,n,v,f=struct.unpack('<8sIII',stream.read(20))
        stream.seek(48*n,1)
        vertices=np.fromfile(stream,'<f8',v*3).reshape(v,3)
        faces=np.fromfile(stream,'<u4',f*4).reshape(f,4)
    tags=np.fromfile(root/'FaceInfo.bin','<u4').reshape(f,4)
    use=np.fromfile(root/'Cover.bin','u1')[faces[:,:3]]
    # MapCIndex decodes the source role from the surface file into support
    # classes. Role 3 includes soft, plantable cut transitions as well as the
    # timber carry. The latter is reserved by material code 6.
    protected=(tags[:,2]!=0)|(tags[:,3]==4)|np.any(np.isin(use,[3,4,7]),axis=1)
    tri=vertices[faces[:,:3]]
    lo,hi=tri[:,:,:2].min(1),tri[:,:,:2].max(1)
    ground=[]
    for p in read_csv(plants):
        name=p['asset'].split('.')[-1]
        # Convert the visible card centre or embedded root to its support point.
        shift=.0487 if name=='MI_Rake' else -.0009 if name=='MI_Chip' else -.0018 if 'Weed' in name else -.005
        ground.append((float(p['x_m']),float(p['y_m']),float(p['z_m'])-shift,
                       float(p['radius_m']),name=='MI_Rake',name=='MI_Chip'))
    samples=np.asarray(ground)
    if not len(samples) or samples[:,3].max()>.8001:
        raise ValueError('No placements or unverified footprint size')

    # Include a full footprint outside each cell. Index all triangles,
    # including long terrain triangles and cut triangles at a chunk join.
    cells=defaultdict(list)
    for i,xy in enumerate(np.floor(samples[:,:2]/8).astype(int)):
        cells[tuple(xy)].append(i)
    lower=np.floor((lo-.801)/8).astype(int)
    extent=np.floor((hi+.801)/8).astype(int)-lower+1
    counts=np.prod(extent,axis=1)
    indices=np.repeat(np.arange(f),counts)
    step=np.arange(len(indices))-np.repeat(np.cumsum(counts)-counts,counts)
    keys=(lower[indices,0]+step%extent[indices,0])*100000+lower[indices,1]+step//extent[indices,0]
    order=keys.argsort()
    keys,indices=keys[order],indices[order]
    misses=intrusions=0
    maximum=0.
    for (ix,iy),ids in cells.items():
        key=ix*100000+iy
        start,end=np.searchsorted(keys,[key,key+1])
        bucket=indices[start:end]
        if not len(bucket):
            misses+=len(ids)
            continue
        a,b,c=tri[bucket].transpose(1,2,0)
        u,v=b-a,c-a
        det=u[0]*v[1]-v[0]*u[1]
        det[np.abs(det)<1.e-10]=np.nan
        x,y,z,r,cut,grit=samples[ids].T[:,:,None]
        du=((x-a[0])*v[1]-(y-a[1])*v[0])/det
        dv=((y-a[1])*u[0]-(x-a[0])*u[1])/det
        inside=(du>=-.0006)&(dv>=-.0006)&(du+dv<=1.0006)
        # Check the same hard face classes as the runtime reservation.
        allowed=np.where(grit,np.isin(tags[bucket,2],[2,3]),
                         ~protected[bucket]&(~cut.astype(bool)|np.all(use[bucket]==5,axis=1)))
        gap=np.min(np.where(inside&allowed,abs(z-a[2]-du*u[2]-dv*v[2]),np.inf),axis=1)
        misses+=int((gap>.01).sum())
        maximum=max(maximum,float(np.max(np.where(np.isfinite(gap),gap,0.))))
        dx=np.maximum(lo[bucket,0]-x,x-hi[bucket,0])
        dy=np.maximum(lo[bucket,1]-y,y-hi[bucket,1])
        blocked=protected[bucket]&(np.maximum(dx,dy)<r-.0002)
        intrusions+=int(np.sum(np.any(blocked,axis=1)&(grit[:,0]==0)))
    return dict(samples=len(samples),unconfirmed=misses,intrusions=intrusions,
                max_confirmed_gap_mm=round(maximum*1000,3))


def build(log: str, plants: Path, artlab: Path, fab: Path):
    """Build a portable report with local project-relative dependencies only."""
    source,files,reference=lab_inventory(artlab, OUT)
    live,draws,mismatched,surface,triangles=observe(log, plants)
    items=[]
    procurement=[row for name in ('Procurement.csv','Procurement-02.csv') for row in read_csv(fab/name)]
    if len({row['ID'] for row in procurement})!=54:
        raise ValueError('Unexpected Fab register. Review before classifying new assets.')
    for row in procurement:
        idx=row['ID']
        if idx in SURFACES:
            status='Imported textures'
        elif idx in MODELS:
            status='Imported' if idx=='10' else 'Optimized'
        elif idx in HOLDS:
            status='On hold'
        elif idx in SUBS:
            status='Substitute'
        elif row['AccountStatus'] in ('wishlisted','skipped'):
            status='Unacquired'
        else:
            status='Unused'
        items.append(dict(id=idx,name=row['Title'],creator=row['Publisher'],license=row['License'],
                          account=row['AccountStatus'],availability=row['FileStatus'],url=row['ListingURL'],
                          status=status,note=NOTES.get(idx,'Outside the acquired set. No purchase or deployment.'),
                          source=[p for p in source if asset_id(p)==idx],
                          destination=[p for p in files if asset_id(p)==idx]))
    for key,info in files.items():
        info['usedBy'] = sorted(set(d['material'] for d in draws if key in d['textures']))
        info['live'] = bool(info['usedBy']) or any(key in (d['material'],d['mesh']) for d in draws)
        info['dependencyOf'] = sorted(p for p,row in files.items() if key in row['dependencies'])
        if info['id']=='studio':
            info['role']=STUDIO.get(key.rsplit('_',1)[-1],'Farm 3E finish.')
    findings=[]
    for token,label in [('FarmOak active=0','oak'), ('Farm3E plant fallback=', 'ground cover'),
                        ('Farm3E craft ready=0','construction'),('Farm3E active=0','surface')]:
        if token in log:
            findings.append('A fallback was logged for '+label+'.')
    for prefix in ('FarmOak active=1','Farm3E planting'):
        revisions={row.get('signature',row.get('digest')) for row in records(log,prefix)}
        if len(revisions)>1:
            findings.append('Inconsistent placement signatures across captures for '+prefix+'.')
    for key,stats in live.items():
        if not stats['peak']:
            findings.append('No registered witness for '+key)
        elif not stats['seen']:
            findings.append('No recent render witness for '+key)
        if stats['submitted'] is not None and stats['submitted']!=stats['prepared']:
            findings.append(f"{key} · {stats['submitted']} / {stats['prepared']} streamed across these sessions")
    for key,entry in files.items():
        if '/Textures/' in key and not entry['usedBy']:
            findings.append('No runtime binding for '+key)
        if '/Meshes/' in key and key not in live:
            findings.append('No placement for '+key)
    if mismatched:
        findings.append('Submission mismatches in '+str(len(mismatched))+' page records.')
    if not draws or not surface:
        raise ValueError('No runtime inventory. Use the B -FarmInventory view logs.')
    support=verify_ground(plants)
    if support['unconfirmed'] or support['intrusions']:
        findings.append('Investigate plant support or footprint checks.')
    # Source package names are shared between the two projects, except the two
    # material graphs engineered for local contact attributes and real slopes.
    graphs = {d['material']:d for d in draws if '/M_Farm3E' in d['material']}
    recipes = [LAB+'Pasture3E/'+p for p in ('MI_Harvest','M_Harvest','M_Hay','M_CutField')]
    recipes.append(LAB+'Farm_1226/M_FarmGround')
    data=dict(items=items,files=files,live=live,draws=draws,issues=findings,mismatched=mismatched,
              surface=surface,lods=triangles,artlab_inventory=source,lab_assignments=reference,support=support,
              recreated=dict(source=recipes,destination=sorted(graphs)))
    content=json.dumps(data,ensure_ascii=False,sort_keys=True,indent=2)
    (OUT/'Manifest.json').write_text(content,encoding='utf-8')
    template=Path(__file__).with_suffix('.html').read_text(encoding='utf-8')
    (OUT/'Manifest.html').write_text(template.replace('__EVIDENCE__',content.replace('<',r'\u003c')),encoding='utf-8')
    return data


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('plants',type=Path)
    parser.add_argument('artlab',type=Path)
    parser.add_argument('fab',type=Path)
    parser.add_argument('logs',type=Path,nargs='+')
    args=parser.parse_args()
    logs='\n'.join(f.read_text(encoding='utf-8-sig',errors='replace') for f in args.logs)
    result=build(logs,args.plants,args.artlab,args.fab)
    print(len(result['files']),'packages,',len(result['draws']),'binding pairs,',len(result['issues']),'observations')
