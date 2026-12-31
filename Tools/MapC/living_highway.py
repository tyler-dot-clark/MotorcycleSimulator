"""Living County 01.1. Apply the approved Highway 155 cross-section to a
verified GIS-derived Expansion 02 or 03 bake. ENU metres until region.export.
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
    # The 155 stub north of Highway 60 runs south into N007.
    parents = (('FC-0075',) if 78 in roads else ()) + HIGHWAY_PARENTS
    rows = [r for r in mapping['roads'].values() if r['parent'] in parents]
    check({r['parent'] for r in rows} == set(parents), 'Missing highway parent')
    rows.sort(key=lambda r: (parents.index(r['parent']), r['parent_begin_m']))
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
            # At N007 the old junction plane rises toward Highway 60. Its
            # vertices moved along that approach during the widening. Use
            # the surveyed grade at the new station and blend to zero on
            # the unchanged through axis. Preserve the fitted centreline.
            if 26 in roads:
                start,count=map(int,roads[26][1:3])
                approach=axis[start:start+count]
                pivot=approach[0,1:3]
                through=axis[int(roads[4][1]),4:6]
                along=approach[0,4:6]
                check(np.linalg.norm(pivot-axis[int(roads[4][1]),1:3])<.001,'N007 detached')
                local=idx[np.max(abs(original[idx,:2]-pivot),axis=1)<47.]
                def grade(xy):
                    return np.interp((xy-pivot)@along,approach[:,0]-approach[0,0],approach[:,3])
                delta=grade(v[local,:2])-grade(original[local,:2])
                offset=v[local,:2]-pivot
                main=offset@(through[::-1]*[1.,-1.])
                side=offset@(along[::-1]*[1.,-1.])
                weight=main**2/(main**2+side**2+1.e-9)*fade((17.-np.abs(side))/10.)
                v[local,2]+=delta*weight
            # Preserve axial profile and shoulder crossfall. Fade the added
            # crown to the original junction plane over the last 24 m.
            for k in keys:
                row = roads[k]
                pick = verts[(a[verts,0]>=float(row[3])-.001)&(a[verts,0]<=float(row[4])+.001)]
                approach = np.minimum(a[pick,0]-float(row[3]),float(row[4])-a[pick,0])
                rate = CROWN
                for lo,hi in spans.get(k,()):
                    st = a[pick,0]-float(row[3])
                    rate = np.minimum(rate, BRIDGE_CROWN+(CROWN-BRIDGE_CROWN)*fade((np.maximum(lo-st,st-hi)-3.)/38.))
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


def culverts(path,section,keys,t,before):
    """Keep bores as contiguous tail faces and carry surveyed bank edges.

    The W03 centreline and bed shear with Highway 155. Reconstructing its
    banks from tangent normals afterwards would detach the physical walls.
    """
    rows=path.read_text().splitlines()
    first=int(rows[0].split()[-2])
    cursor=first
    i=0
    names=[]
    while i<len(rows):
        fields=rows[i].split()
        code=fields[0]
        n=int(fields[5])
        check(len(fields)==13 and int(fields[-2])==cursor and int(fields[-1])>0,'Culvert bed address')
        names.append(code)
        fields[-2]=str(cursor+len(t)-before)
        rows[i]=' '.join(fields)
        cursor+=int(fields[-1])
        i+=1
        if int(fields[1]) in keys:
            check(code=='W03','Unreviewed highway culvert')
            esu=np.loadtxt(rows[i:i+n])
            tangent=np.gradient(esu[:,:2],axis=0)
            normal=tangent[:,::-1]*[-1.,1.]
            normal*=float(fields[6])/np.linalg.norm(normal,axis=1)[:,None]
            banks=[esu[:,:2]+sign*normal for sign in (1.,-1.)]
            for xy in [esu[:,:2],*banks]:
                xy[:,1]*=-1.
                section.apply(xy)
                xy[:,1]*=-1.
            rows[i:i+n]=[' '.join('%.9f'%v for v in q) for q in np.column_stack([esu,*banks])]
        i+=n
    expected=['W15','W20','W19','W03'] if 75 in keys else ['W15']
    check(names==expected and cursor==before and np.all(t[first:before,3]==0),'Invalid culvert tails')
    path.write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')
    return np.r_[:first,before:len(t),first:before]


def build(control,dest,*,circuit=False):
    src=control/'Yard'
    out=dest/'Yard'
    private=Path('Saved/Expansion03' if circuit else 'Saved/LivingCounty011').resolve()
    check(not dest.exists() and dest.resolve().is_relative_to(private) and
          not dest.resolve().is_relative_to(control.resolve()), 'Fresh private output required')
    report=json.loads((src/'Surface.json').read_text())
    for name,digest in report['sha256'].items():
        check((src/name).resolve().is_relative_to(src.resolve()) and old.sha(src/name)==digest,'Changed source '+name)
    check(old.sha(control/'Landing.bin')==report['skin_sha256'],'Changed skin')
    mapping=pages.identities(src,pages.NETWORK)
    roads={int(row[0]):row for row in old.rows(src,'Roads')}
    ids=highway_slots(mapping,roads)
    axis,v,f,t,a=old.load(src)
    check(circuit==(78 in roads), 'Select the matching highway profile')
    spans={}
    for name,index in [('Bridges',2),('Culverts',3)]:
        for z in old.rows(src,name):
            if z[0].startswith('W'):
                spans.setdefault(int(z[1]),[]).append(tuple(map(float,z[index:index+2])))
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
    # Preserve original face IDs through the Landing skin.
    order=culverts(out/'Culverts.txt',sections[0],ids,t,before)
    f,t=f[order],t[order]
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
    if circuit:
        # Install the approved church footprint before the single page bake.
        # This profile was created here and has no intermediate published form.
        roads01_lot.dress_new_profile(dest)
    pages.export(out,out,None,pages.NETWORK)
    for record in mapping['roads'].values():
        if record['slot'] in ids:
            record.update(lanes=4,width_m=4*LANE)
    (out/'ExpansionMapping.json').write_text(json.dumps(mapping,indent=2,sort_keys=True)+'\n')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('control',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--circuit',action='store_true',help='Dress new circuit including Mill Creek lot before paging')
    args=parser.parse_args()
    build(args.control,args.destination,circuit=args.circuit)
