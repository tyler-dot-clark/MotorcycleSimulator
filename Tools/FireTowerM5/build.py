"""Offline M5 construction. Work in mesh metres (east, south, up).
Read M4 exactly as reviewed. Emit a fresh M3-compatible
survey and four versioned cells, plus WO-01, planting mask and evidence.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'Tools'/'FireTowerM4'))
from parent import ORIGIN, AXES, _records
from inputs import require, digest

PIN = '932ed001ca68b083b1a5cd98bb3fa7a1bbcbba344a6a6b0b144c634e974c79c6'
CELLS = ('NW', 'NE', 'SW', 'SE')
FRAME = np.dtype([('face','<u8'), ('vectors','<f8',(3,3))])
LAYOUT = [('<f8',3),('<u4',4),('<f8',1),('<f8',2),('<u4',1),('<u4',1),(FRAME,1)]
BASE = 400000


def read(path):
    return json.loads(path.read_bytes())


def check(args):
    root, master = args.study, args.master
    manifest = read(root/'manifest.json')
    proof = read(args.audit)
    orig = proof['before']
    require(digest(root/'manifest.json') == PIN and proof['passed'] and orig == proof['after']
            and proof['identical_files'] == 9, 'Wrong M4 study or missing acceptance evidence')
    files = dict(geometry=args.data/'Gravel.gpkg', terrain_header=args.data/'Terrain.json',
                 terrain=args.data/'Terrain.f32', preset=args.preset, parent=master/'manifest.json')
    current = {k:digest(v) for k,v in files.items()}
    # A source checkout may have converted the tracked preset to CRLF.
    if current['preset'] != manifest['inputs']['preset']:
        current['preset'] = hashlib.sha256(args.preset.read_bytes().replace(b'\r\n',b'\n')).hexdigest()
    require(current == manifest['inputs'], 'M4 source changed')
    require(digest(args.data/'Elevation.tif') == orig['original'], 'Original elevation changed')
    for k,p in [('line','geometry'),('terrain','terrain_header'),('raw','terrain'),('preset','preset')]:
        require(orig[k]==manifest['inputs'][p], 'Audit refers to other inputs')
    for folder, hashes in [(master,orig['master']), (root,manifest['files'])]:
        for name, expected in hashes.items():
            require(digest(folder/name) == expected, 'Changed data in ' + name)
    qm = read(master/'manifest.json')
    for cell, recipe in qm['cells'].items():
        require(orig['master'][cell+'.cell']==recipe['sha256'], 'Unverified parent cell')
    require(orig['master']['QT.route']==qm['route']['sha256'], 'Unverified QT.route')
    return read(root/'report.json'), qm


def write(path, magic, *arrays):
    with path.open('xb') as f:
        f.write(magic)
        for a in arrays:
            f.write(struct.pack('<I',len(a)))
            f.write(a.tobytes())


def unit(v):
    return v/np.linalg.norm(v,axis=-1,keepdims=True)


def frames(xyz):
    ab = xyz[:,1,:3]-xyz[:,0,:3]
    ac = xyz[:,2,:3]-xyz[:,0,:3]
    return np.stack([xyz[:,0,:3],unit(np.cross(ab,ac)),unit(ab)],axis=1)


def cross(a,b):
    return a[...,0]*b[...,1]-a[...,1]*b[...,0]


def area(t):
    return cross(t[:,1]-t[:,0], t[:,2]-t[:,0])*.5


def boundary(t):
    edges = np.concatenate([t[:,[i,(i+1)%3]] for i in range(3)])
    keys,counts = np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    return keys[counts==1]


def branch(root, r):
    """Read M4's grouped OBJ and reattach the section addresses.
    Every radial section has 16 vertices including centre. The shared
    spine is reused in reversed order after the semicircular tip.
    """
    center = np.array(read(root/'centerline.geojson')['features'][0]['geometry']['coordinates'])
    center = (center-ORIGIN)*AXES
    n = len(center)
    tangent = unit(np.diff(center[:,:2],axis=0))
    t = np.vstack([tangent[0], unit(tangent[1:]+tangent[:-1]),tangent[-1]])
    s = np.r_[0.,np.linalg.norm(np.diff(center[:,:2],axis=0),axis=1).cumsum()]
    route = np.column_stack([s,center,t])
    verts,faces = [],[]
    groups = {'lane':1,'shoulder':2,'tie_in':3,'turnaround':4,'ditch':5,'transition':6}
    with (root/'surface.obj').open(encoding='utf-8') as f:
        for row in f:
            if row.startswith('v '): verts.append(row.split()[1:])
            if row.startswith('g '): role = groups[row.split()[1][len(r['road_id'])+1:]]
            if row.startswith('f '): faces.append([*row.split()[1:],role])
    v = (np.array(verts,float)-ORIGIN)*AXES
    f = np.array(faces,int)
    # Reverse winding for the county-north to scene-south reflection.
    ids = f[:,[0,2,1]]-1
    require(np.max(abs(v[:16*n:16]-center))<1e-8 and r['mesh']['vertices']==len(v),
            'Unexpected M4 section layout')
    cap = len(v)-n*31
    require(cap>0 and cap%15==0, 'Invalid end cap')
    row = np.r_[np.arange(n).repeat(16), np.full(cap,n-1), np.arange(n)[::-1].repeat(15)]
    d = v[:,:2]-center[row,:2]
    offset = cross(t[row],d)
    # Normal offsets from the section geometry (exclude cap spokes).
    offset[:16*n] = -np.linalg.norm(d[:16*n],axis=1)
    offset[-15*n:] = np.linalg.norm(d[-15*n:],axis=1)
    points = np.column_stack([v,s[row],offset])
    tri = points[ids]
    role = f[:,3]
    surf = read(root/'surfaces.geojson')['features']
    metadata = {x['properties']['role']:x['properties'] for x in surf}
    require(metadata['lane']['material']=='gravel' and metadata['lane']['recovery'] is True
            and not any(a['recovery'] for k,a in metadata.items() if k!='lane'), 'M4 roles changed')
    p = r['preset_values']
    half = p['lane_width_m']/2
    apron_width = half+p['shoulder_width_m']
    # A gravel throat flares toward the through lane. Keep only soil on
    # the outer portions of the M4 apron, beyond its running surface.
    lateral = abs(tri[:,:,4].mean(axis=1))
    s_mid = tri[:,:,3].mean(axis=1)
    throat = (role==3) & (lateral <= apron_width + np.maximum(0,p['apron_m']-s_mid)*.65)
    kind = np.where((role==1)|(role==2)|(role==4)|throat,2,0)
    # No recovery in the final turning circle, including its rectangular half.
    role = np.where((role==1)&(s_mid>s[-1]-p['turn_radius_m']),4,role)
    tags = np.column_stack([kind,BASE+np.arange(len(f)),np.zeros(len(f),int),
                            np.full(len(f),2),role,role==1])
    ring = sh.polygonize(sh.linestrings(v[boundary(ids),:2]))
    require(len(ring.geoms)==1 and ring.geoms[0].is_valid, 'Invalid WO footprint')
    require(abs(s[-1]-r['length_m'])<1e-7 and area(tri).min()>0, 'Invalid route length or winding')
    return route,tri,tags,ring.geoms[0]


def piece(path):
    v,f,s,deck,parents,bands,basis = _records(path.read_bytes(),b'QTCELL02',LAYOUT)
    tri = np.column_stack([v,s,deck[:,1]])[f[:,:3]]
    k = f[:,3]
    tags = np.column_stack([k,parents,bands,(k==1)|(k==2),np.where(k<=2,k,0),k==1])
    return tri,tags,basis


def on_plane(q,xy):
    """Interpolate Z, station and offset in each original triangle."""
    a = q[:,0,None]
    b,c = q[:,1,None]-a,q[:,2,None]-a
    r = xy-a[:,:,:2]
    det = cross(b,c)
    result = a+(cross(r,c)/det)[...,None]*b+(cross(b,r)/det)[...,None]*c
    result[:,:,:2] = xy
    return result


def crop(tri,shape,mask):
    """Subtract a footprint, retaining each face's plane and material."""
    x0,y0,x1,y1 = shape.bounds
    low,high = tri[:,:,:2].min(axis=1),tri[:,:,:2].max(axis=1)
    pre = np.flatnonzero(mask & (high[:,0]>=x0)&(low[:,0]<=x1)&(high[:,1]>=y0)&(low[:,1]<=y1))
    polygons = sh.polygons(tri[pre,:,:2])
    sh.prepare(shape)
    hits = sh.intersects(shape,polygons)
    inside = sh.covers(shape,polygons)
    cut = pre[hits & ~inside]
    rest = sh.difference(polygons[hits & ~inside],shape)
    fragments,src = sh.get_parts(sh.constrained_delaunay_triangles(rest),return_index=True)
    ids = cut[src]
    xy = sh.get_coordinates(fragments).reshape(-1,4,2)[:,:3]
    flip = area(xy)<0
    xy[flip] = xy[flip,::-1]
    keep = area(xy)>1e-12
    ids = ids[keep]
    added = on_plane(tri[ids],xy[keep])
    old = np.ones(len(tri),bool)
    old[pre[hits]]=False
    return old,added,ids


def subdivide(tri, candidates, points):
    """Insert all opposite-side nodes along shared edges, maintaining triples."""
    edge = tri[candidates,:,:2]
    lines = sh.linestrings(np.stack([edge,np.roll(edge,-1,axis=1)],axis=2).reshape(-1,2,2))
    i,j = sh.STRtree(lines).query(sh.points(points),predicate='dwithin',distance=1e-8)
    insert = {}
    for k,m in zip(i,j):
        it,side=divmod(int(m),3)
        a,b=edge[it,side],edge[it,(side+1)%3]
        p = points[k]
        if min(np.linalg.norm(p-a),np.linalg.norm(p-b))<1e-8: continue
        insert.setdefault(int(candidates[it]),{}).setdefault(side,[]).append((float(np.linalg.norm(p-a)),p))
    old = np.ones(len(tri),bool)
    polys,ids = [],[]
    for idx,sides in insert.items():
        q = tri[idx,:,:2]
        old[idx] = False
        ring = []
        for side in range(3):
            ring.append(q[side])
            for _,p in sorted(sides.get(side,[]),key=lambda item:item[0]):
                if np.linalg.norm(p-ring[-1])>1e-8: ring.append(p)
        for j,p in enumerate(ring):
            polys.append([q.mean(axis=0),p,ring[(j+1)%len(ring)]])
            ids.append(idx)
    idx = np.asarray(ids,int)
    return old,on_plane(tri[idx],np.asarray(polys).reshape(-1,3,2)),idx

def replace(cell,old,extra,ids):
    tri,tags,basis = cell
    ids = np.asarray(ids,int)
    # Remap M2 split indices. Newly cut geometry inherits its source
    # plane for the renderer, including tiny fragments near cell edges.
    remap = np.cumsum(old)-1
    use = old[basis['face']]
    orig = basis[use].copy()
    orig['face'] = remap[orig['face']]
    new = np.empty(len(extra),FRAME)
    new['face'] = old.sum()+np.arange(len(ids))
    new['vectors'] = frames(tri[ids])
    # First-face precedence on a shared pavement diagonal is observable in
    # the sampled normal. Retain M3 order when refining any existing face.
    order = np.argsort(np.r_[np.flatnonzero(old),ids],kind='stable')
    merged = np.r_[orig,new]
    merged['face'] = np.argsort(order)[merged['face']]
    return (np.vstack([tri[old],extra])[order],np.vstack([tags[old],tags[ids]])[order],
            merged[np.argsort(merged['face'])])


def close(v,shape):
    return sh.dwithin(shape.boundary,sh.points(v[:,:2]),1e-8)


def stitch(cells,wt,wa,foot,mask,stats):
    # No eastern cell intersects this approved experiment. Leave those
    # cells unchanged except for explicit per-face ownership records.
    key = 'SW'
    qt,a,_ = cells[key]
    tar = np.flatnonzero(a[:,0]==1)
    asphalt = sh.polygons(qt[tar,:,:2])
    sh.prepare(foot)
    nearby = tar[sh.intersects(foot,asphalt)]
    locked = sh.coverage_union_all(sh.polygons(qt[nearby,:,:2]))
    require(locked.is_valid,'Invalid QT asphalt strip')
    plants = []
    for label in ('NW','SW'):
        qt,a,frame = cells[label]
        old,extra,ids = crop(qt,foot,a[:,0]!=1)
        idx = np.flatnonzero(~old)
        plantsHere = qt[idx,:,:3].copy()
        plantsHere[:,:,2] = 0
        g = (a[idx,0]==0)|(a[idx,0]==3)
        plantsHere[g,:,2] = mask[a[idx[g],1],None]
        plants.append(plantsHere)
        cells[label] = replace(cells[label],old,extra,ids)
        stats[label+'_trimmed_count'] = len(idx)

    old,extra,ids = crop(wt,locked,np.ones(len(wt),bool))
    t = np.vstack([wt[old],extra])
    a = np.vstack([wa[old],wa[ids]])
    # Split the locked QT edge in-plane where WO intersects it.
    qt,qa,qb = cells[key]
    tar = np.flatnonzero(qa[:,0]==1)
    candidates = tar[sh.intersects(foot,sh.polygons(qt[tar,:,:2]))]
    points = extra.reshape(-1,5)
    old,added,ids = subdivide(qt,candidates,points[close(points,locked),:2])
    cells[key] = replace(cells[key],old,added,ids)
    # Conversely split WO's toe to include every crossed face of terrain.
    seam = []
    for label in ('SW','NW'):
        qt,qa,qb = cells[label]
        vertices = qt[qb['face']].reshape(-1,5)
        use = close(vertices,foot)|close(vertices,locked)
        seam.append(vertices[use,:3])
        if label=='SW':
            vertices = qt[qa[:,0]==1].reshape(-1,5)
            use = sh.intersects(foot,sh.points(vertices[:,:2])) & close(vertices,locked)
            seam.append(vertices[use,:3])
    xyz = np.vstack(seam)
    xyz = xyz[np.unique(xyz[:,:2].round(8),axis=0,return_index=True)[1]]
    candidates = np.flatnonzero(sh.intersects(foot.boundary,sh.polygons(t[:,:,:2])))
    old,added,ids = subdivide(t,candidates,xyz[:,:2])
    t = np.vstack([t[old],added])
    a = np.vstack([a[old],a[ids]])
    # Matching old XYZ wins. Preserve completely independent road addresses.
    distance,idx = cKDTree(xyz[:,:2]).query(t[:,:,:2])
    meet = distance<1e-8
    stats['toe_nodes'] = len(xyz)
    stats['max_join_adjustment_m'] = float(np.max(abs(t[:,:,2][meet]-xyz[idx[meet],2])))
    t[meet,:3] = xyz[idx[meet]]
    return t,a,np.vstack(plants)


def clip_north(t,a,y,north):
    # Interpolate in deterministic endpoint order regardless of polygon winding.
    inside = t[:,:,1]<=y if north else t[:,:,1]>=y
    complete = inside.all(axis=1)
    mixed = np.flatnonzero(inside.any(axis=1)&~complete)
    ids,frags = [],[]
    for k in mixed:
        ring=[]
        for j in range(3):
            u,v = t[k,j-1], t[k,j]
            if inside[k,j-1]!=inside[k,j] and u[1]!=y and v[1]!=y:
                if u[1]>v[1]: u,v=v,u
                q = u+(v-u)*((y-u[1])/(v[1]-u[1]))
                q[1]=y
                ring.append(q)
            if inside[k,j]: ring.append(t[k,j])
        for j in range(2,len(ring)):
            ids.append(k)
            frags.append([ring[0],ring[j-1],ring[j]])
    ids = np.asarray(ids,int)
    parts=np.asarray(frags).reshape(-1,3,5)
    use=area(parts)>1e-12
    ids,parts = ids[use],parts[use]
    first = np.flatnonzero(complete)
    result = np.vstack([t[first],parts])
    src = np.r_[first,ids]
    # Keep the exact joined frame across both pieces of split faces.
    small = np.flatnonzero((area(result)<.0001)|(np.arange(len(result))>=len(first)))
    frames_out=np.empty(len(small),FRAME)
    frames_out['face']=small
    frames_out['vectors']=frames(t[src[small]])
    return result,a[src],frames_out


def save(path,cell):
    tri,tags,basis = cell
    require(area(tri).min()>1e-12, f'Nonpositive area {path} {area(tri).min()}')
    points=tri.reshape(-1,5)
    _,idx,inv=np.unique(points.round(9),axis=0,return_index=True,return_inverse=True)
    v = points[idx]
    f = np.column_stack([inv.reshape(-1,3),tags[:,0]]).astype('<u4')
    deck = np.column_stack([np.zeros(len(v)),v[:,4]]).astype('<f8')
    meta = np.column_stack([tags[:,3:],np.zeros(len(tags))]).astype('u1')
    require(area(v[f[:,:3]]).min()>0,'Bad triangle after welding')
    write(path,b'QTCELL05',v[:,:3],f,v[:,3],deck,tags[:,1].astype('<u4'),tags[:,2].astype('<u4'),basis,meta)
    return dict(faces=len(f),vertices=len(v),min_area_m2=float(area(tri).min()),split_frames=len(basis))


def run(args, out):
    r,q = check(args)
    stats = dict(study=PIN, schema=5)
    route,wt,wa,foot = branch(args.study,r)
    x,y = q['cut_xy']
    require(foot.bounds[2]<x and foot.bounds[1]<y<foot.bounds[3], 'Expected approved western crossing')
    data=(args.master/'QT.route').read_bytes()
    *_,mask=_records(data,b'QTROUT02',[('<f8',w) for w in (1,6,3,1,1,1)])
    (out/'QT.route').write_bytes(data)
    p = r['preset_values']
    header = struct.pack('<8s5d',b'WOROUT05',r['parent_s_m'],p['apron_m'],p['turn_radius_m'],
                         p['lane_width_m'],p['envelope_radius_m'])
    write(out/'WO.route',header,route)
    cells = {name:piece(args.master/(name+'.cell')) for name in CELLS}
    original_area=sum(area(t[0]).sum() for t in cells.values())
    t,a,plants = stitch(cells,wt,wa,foot,mask,stats)
    write(out/'plant.bin',b'',plants)
    print('Joined',len(t),'WO triangles',stats,flush=True)
    for name in ('SW','NW'):
        old,tag,basis = cells[name]
        extra,meta,frame = clip_north(t,a,y,name=='NW')
        frame['face']+=len(old)
        cells[name] = np.vstack([old,extra]),np.vstack([tag,meta]),np.r_[basis,frame]
    stats['area_error_m2']=float(sum(area(t[0]).sum() for t in cells.values())-original_area)
    require(abs(stats['area_error_m2'])<1e-6, 'Joined footprint area mismatch')
    for name,cell in cells.items():
        stats[name]=save(out/(name+'.cell'),cell)
        print(name,stats[name],flush=True)
    stats['sha1']={f.name:hashlib.sha1(f.read_bytes()).hexdigest() for f in sorted(out.iterdir())}
    print(stats['sha1'],flush=True)
    (out/'manifest.json').write_text(json.dumps(stats,sort_keys=True,indent=2)+'\n',encoding='utf8')


def main():
    m4=ROOT/'Saved'/'FireTowerM4'
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output',type=Path,required=True)
    ap.add_argument('--study',type=Path,default=m4/'build-20261222-001516-075-844')
    ap.add_argument('--data',type=Path,default=m4/'Input-20261221-235254'/'Fire-Tower-M4'/'Data')
    ap.add_argument('--master',type=Path,default=ROOT/'Saved'/'FireTowerM2'/'20261221-210533-16680'/'A')
    ap.add_argument('--audit',type=Path,default=m4/'verify-20261222-001719-158-24560'/'audit.json')
    ap.add_argument('--preset',type=Path,default=ROOT/'Tools'/'FireTowerM4'/'gravel_local.json')
    args=ap.parse_args()
    dest=args.output.resolve()
    require(not dest.exists() and dest.is_relative_to((ROOT/'Saved'/'FireTowerM5').resolve()),
            'Choose a fresh local path under Saved/FireTowerM5')
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent,prefix='.m5-') as tmp:
        out=Path(tmp)/'runtime'
        out.mkdir()
        run(args,out)
        out.rename(dest)
    print('M5 candidate',dest)


if __name__=='__main__':
    main()
