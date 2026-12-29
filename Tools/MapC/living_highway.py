"""Living County 01.1. Apply the approved Highway 155 cross-section to a
verified GIS-derived Expansion 02 bake. ENU metres until region.export.
Run with QGIS Python. No edits to private surveys or reference bakes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import zlib
import numpy as np
from scipy.spatial import cKDTree

import expansion_boundary as old
import expansion02 as district
import expansion_pages as pages
import region as r
import roads01_lot
import living_returns
from region import check

LANE = 3.55
PAVED = 1.55
CROWN = .016
BRIDGE_CROWN = .0055


def fade(x):
    t = np.clip(x, 0., 1.)
    return t*t*(3.-2.*t)


class Section:
    """Map one surveyed strip in its local normal frame. The lane lip moves
    out, the margin keeps its width and the earthwork fades into the DEM."""
    def __init__(self, axis, half, add, throat=False):
        self.joins = []
        self.axis = axis.copy()
        self.axis[:,0] -= self.axis[0,0]
        self.tree = cKDTree(axis[:,1:3])
        self.half, self.add, self.throat = half, add, throat

    def apply(self, pts):
        x = self.axis
        dist, near = self.tree.query(pts[:,:2],distance_upper_bound=32.)
        ids = np.flatnonzero(np.isfinite(dist))
        if not len(ids):
            return ids, np.empty(0), np.empty(0)
        q = pts[ids,:2]
        s = x[near[ids],0]
        # Interpolate the station normal, including through split corridor joins.
        for _ in range(4):
            j = np.searchsorted(x[:,0],s).clip(1,len(x)-1)
            t = ((s-x[j-1,0])/(x[j,0]-x[j-1,0])).clip(0.,1.)
            row = x[j-1]+(x[j]-x[j-1])*t[:,None]
            along = row[:,4:6]
            along /= np.linalg.norm(along,axis=1)[:,None]
            rel = q-row[:,1:3]
            s = row[:,0]+(rel*along).sum(1)
        right = along[:,::-1]*[1.,-1.]
        off = (rel*right).sum(1)
        width = np.abs(off)
        if self.throat:
            weight = fade((s-2.6)/3.)*fade((34.-s)/24.)
        else:
            weight = fade((np.minimum(s,x[-1,0]-s)+22.)/20.)
        shift = self.add*weight*np.clip(off/self.half,-1.,1.)*fade((29.-width)/21.)
        pts[ids,:2] += right*shift[:,None]
        # A skew side road must gain length along its own tangent. Share
        # this shear across the mouth and fade to the unchanged through axis.
        for center,direction in self.joins:
            at = q-center
            side = at@direction
            parallel = (at*along).sum(1)
            cross = right@direction
            use = (side>0.) & (abs(parallel)<25.) & (abs(cross)>.45) & (off*cross>0.)
            shear = np.zeros(len(ids))
            shear[use] = shift[use]*(along[use]@direction)/cross[use]
            shear *= fade((25.-np.abs(parallel))/16.)*fade((width-1.)/4.)
            pts[ids,:2] += along*shear[:,None]
        return ids, off, shift


def area(v, f):
    a,b,c = v[f.T,:2]
    d,e = b-a,c-a
    return d[:,0]*e[:,1]-d[:,1]*e[:,0]


# Ordered GIS parents. A parent can span several bake slots. Extend this
# list deliberately when the approved corridor grows past a closure.
HIGHWAY_PARENTS = ('FC-0004', 'FC-0005', 'FC-0006', 'FC-0164')


def highway_slots(mapping, roads):
    rows = [r for r in mapping['roads'].values() if r['parent'] in HIGHWAY_PARENTS]
    check({r['parent'] for r in rows} == set(HIGHWAY_PARENTS), 'Missing highway parent')
    rows.sort(key=lambda r: (HIGHWAY_PARENTS.index(r['parent']), r['parent_begin_m']))
    ids = [r['slot'] for r in rows]
    named = {k for k, road in roads.items() if ' '.join(road[7:]) == 'Highway 155'}
    check(len(ids) == len(named) and set(ids) == named, 'Review new highway connections')
    return ids


def adjust(axis, v, f, tags, a, roads, ids, spans):
    # Follow the entire parent chain without introducing changes at joins.
    pieces = []
    for key in ids:
        row = roads[key]
        start,n = map(int,row[1:3])
        part = axis[start:start+n].copy()
        check(abs(float(row[6])-LANE)<1.e-6,'Expected two-lane source')
        row[6] = str(2*LANE)
        if pieces:
            prev = pieces[-1][-1]
            check(np.linalg.norm(prev[1:4]-part[0,1:4])<.001, 'Gap in highway parents')
            prev[4:] = (prev[4:]+part[0,4:])*.5
            part[:,0] += prev[0]-part[0,0]
            part = part[1:]
        pieces.append(part)
    highway = Section(np.vstack(pieces), LANE, LANE)
    for k,row in roads.items():
        if k in ids:
            continue
        i,n=map(int,row[1:3])
        for j,sign in [(i,1),(i+n-1,-1)]:
            if highway.tree.query(axis[j,1:3])[0]<.01:
                highway.joins.append((axis[j,1:3],axis[j,4:]*sign))
    drive = roads[19]
    i,n = map(int,drive[1:3])
    check(' '.join(drive[7:])=='Workshop Drive' and float(drive[6])==2.,'Review drive')
    throat = Section(axis[i:i+n],2.,1.1,True)
    original = v.copy()
    for section, keys in [(highway,ids),(throat,[19])]:
        idx, off, shift = section.apply(v)
        own = np.isin(tags[:,0],keys) & (tags[:,1]==0) & np.isin(tags[:,3],[1,2,3])
        verts = np.unique(f[own])
        a[verts,1] += shift[np.searchsorted(idx,verts)]
        if section is highway:
            # Preserve axial profile and shoulder crossfall. Fade the added
            # crown to the original junction plane over the last 24 m.
            for k in keys:
                row = roads[k]
                pick = verts[(a[verts,0]>=float(row[3])-.001)&(a[verts,0]<=float(row[4])+.001)]
                approach = np.minimum(a[pick,0]-float(row[3]),float(row[4])-a[pick,0])
                rate = CROWN
                if k in spans:
                    lo, hi = spans[k]
                    st = a[pick,0]-float(row[3])
                    rate = BRIDGE_CROWN+(CROWN-BRIDGE_CROWN)*fade((np.maximum(lo-st,st-hi)-3.)/38.)
                fall = np.minimum(np.abs(a[pick,1]),2*LANE)*rate*fade((approach-16.)/24.)
                v[pick,2] -= fall*fade((12.-np.abs(a[pick,1]))/3.)
    changed = np.any(original!=v,axis=1)
    local = f[np.any(changed[f],axis=1)]
    before = area(original,local)
    after = area(v,local)
    bad = (before*after<=0)&(abs(before)>1.e-10)
    print('changed',changed.sum(),'inversions',bad.sum(), v[local[bad][:3]],flush=True)
    check(not bad.any(),'Folded terrain')
    return highway,throat


def bridge(src,out,section,keys):
    lines = (src/'Bridges.txt').read_text().splitlines(True)
    p=0
    while p<len(lines):
        code,k,begin,end,*counts = lines[p].split()
        p+=1
        for index,n in enumerate(map(int,counts)):
            if int(k) in keys:
                # Keep the water registered with the channel bed.
                xyz=np.loadtxt(lines[p:p+n]).reshape(-1,3)*[1,-1,1]
                section.apply(xyz)
                if index!=1:
                    xyz[:,2]-=BRIDGE_CROWN*2*LANE
                if index==0:
                    width=np.linalg.norm(xyz[::2,:2]-xyz[1::2,:2],axis=1)
                    print(code, 'deck width',width.min(),width.max())
                    check(np.max(abs(width-18.16))<.01,'Bridge width')
                lines[p:p+n]=[' '.join('%.9f'%z for z in row)+'\n' for row in (xyz*[1,-1,1]).reshape(n,-1)]
            p+=n
    (out/'Bridges.txt').write_text(''.join(lines),encoding='ascii',newline='\n')


def relocate(src,out,sections,report):
    def shift(block):
        xy = np.column_stack([block['x'], -block['y']]).astype(float)
        for section in sections:
            section.apply(xy)
        block['x'],block['y']=xy[:,0],-xy[:,1]
    trees = np.fromfile(src/'Woods.bin',r.woods.ROW,offset=12)
    shift(trees)
    with (out/'Woods.bin').open('wb') as fp:
        fp.write((src/'Woods.bin').read_bytes()[:12])
        trees.tofile(fp)
    (out/'District').mkdir()
    for info in report['woods_cells'].values():
        name=str(info['page'])
        path=src/'District'/(name+'.bin')
        check(old.sha(path)==info['sha256'],'Planting page mismatch')
        block=np.fromfile(path,r.woods.ROW)
        shift(block)
        data=block.tobytes()
        info['sha256']=hashlib.sha256(data).hexdigest()
        (out/'District'/(name+'.bin')).write_bytes(data)
        (out/'District'/(name+'.crc')).write_text(str(zlib.crc32(data)),encoding='ascii')


def build(control,dest):
    src=control/'Yard'
    out=dest/'Yard'
    check(not dest.exists() and dest.resolve().is_relative_to(Path('Saved/LivingCounty011').resolve()),'Fresh private output required')
    report=json.loads((src/'Surface.json').read_text())
    for name,digest in report['sha256'].items():
        check((src/name).resolve().is_relative_to(src.resolve()) and old.sha(src/name)==digest,'Changed source '+name)
    check(old.sha(control/'Landing.bin')==report['skin_sha256'],'Changed skin')
    mapping=pages.identities(src,pages.NETWORK)
    roads={int(row[0]):row for row in old.rows(src,'Roads')}
    ids=highway_slots(mapping,roads)
    axis,v,f,t,a=old.load(src)
    spans={int(z[1]):(float(z[2]),float(z[3])) for z in old.rows(src,'Bridges') if z[0].startswith('W')}
    sections=adjust(axis,v,f,t,a,roads,ids,spans)
    closures=old.rows(src,'Closures')
    for row in closures:
        if float(row[-1])==10.2 and sections[0].tree.query([float(row[0]),-float(row[1])])[0]<.1:
            row[-1]='17.3'
    check(sum(row[-1]=='17.3' for row in closures)==2,'Review end barriers')
    before=len(f)
    v,f,t,a=roads01_lot.refine_edges(v,f,t,a,report)
    report["highway155"]=ids
    v,f,t,a=living_returns.refine(src,v,f,t,a,report)
    check((area(v,f[before:])>0.).all(),"Return or apron inverted")
    out.mkdir(parents=True)
    for name in report['sha256']:
        if name not in ('Surface.bin','Woods.bin','Cover.bin','Living.bin','FaceInfo.bin','Address.bin'):
            (out/name).parent.mkdir(exist_ok=True)
            shutil.copyfile(src/name,out/name)
    bridge(src,out,sections[0],ids)
    # W15's contact reader requires its complete bed as the final block.
    # Insert the extra church splits before it, retaining prior face IDs
    # elsewhere (including the Landing skin).
    path=out/'Culverts.txt'
    rows=path.read_text().splitlines()
    header=rows[0].split()
    first,count=map(int,header[-2:])
    check(header[0]=='W15' and first+count==before and np.all(t[first:before,3]==0),'W15 tail')
    order=np.r_[:first,before:len(t),first:before]
    f,t=f[order],t[order]
    header[-2]=str(len(t)-count)
    rows[0]=' '.join(header)
    path.write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')
    r.export(out,dict(Roads=list(roads.values()),Closures=closures),axis,v,f,t,a)
    old.materials(src,out,np.arange(len(v)),np.zeros(before,bool))
    relocate(src,out,sections,report)
    report.update(highway155=ids,vertices=len(v),triangles=len(f),by_role=np.bincount(t[:,3]).tolist(),
                  by_material=np.bincount(t[:,2]).tolist(),skin_sha256=old.sha(dest/'Landing.bin'),
                  sha256={name:old.sha(out/name) for name in report['sha256']})
    for name in report['crc32']:
        p=dest/name if name=='Landing.bin' else out/name
        report['crc32'][name]='%08x'%zlib.crc32(p.read_bytes())
    district.verify(out,report)
    (out/'Surface.json').write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
    pages.export(out,out,None,pages.NETWORK)
    for record in mapping['roads'].values():
        if record['slot'] in ids:
            record.update(lanes=4,width_m=4*LANE)
    (out/'ExpansionMapping.json').write_text(json.dumps(mapping,indent=2,sort_keys=True)+'\n')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('control',type=Path)
    parser.add_argument('destination',type=Path)
    args=parser.parse_args()
    build(args.control,args.destination)
