"""Regression witnesses for the local Flint River and timber crossing bake."""
import argparse
import json
from pathlib import Path
import shutil

import numpy as np
from osgeo import ogr
from scipy.spatial import cKDTree
import shapely as sh

import places
import waterfront as w
from region import check, bake
from test_pilot import manifest


def reject(check_fn, *args):
    try:
        check_fn(*args)
    except ValueError:
        return
    raise AssertionError(f'Accepted bad {check_fn.__name__}')


def survey(a, terrain, fixed_span=True):
    """Recreate the rendered margins, including the 3 m tangent filter and section joins."""
    s,xy = a[:,1],a[:,2:4]
    check(np.all(np.isfinite(a)) and np.all(a[:,5:]>0), 'Dimensions')
    check(np.all(np.diff(s)>0) and np.all(np.diff(a[:,4])<=0), 'Upstream rise')
    check(np.max(np.diff(s))<2.0001 and
          np.allclose(np.linalg.norm(np.diff(xy,axis=0),axis=1),np.diff(s),atol=5e-7),
          'Gap or station discontinuity')
    t = np.column_stack([np.interp(s+3.,s,v)-np.interp(s-3.,s,v) for v in xy.T])
    if not fixed_span:
        t = np.gradient(xy,axis=0)
    t /= np.linalg.norm(t,axis=1)[:,None]
    half = a[:,5]/2.
    extent = half+(.9 if half[0]<4. else 2.)
    right = t[:,[1,0]]*[-1.,1.]
    banks = [xy+right*(extent[:,None]*sign) for sign in (-1,1)]
    forward = min((np.diff(edge,axis=0)*v).sum(1).min() for edge in banks for v in (t[1:],t[:-1]))
    check(forward>0.,'Water folds back at a knot')
    shape = sh.Polygon(np.vstack([banks[0],banks[1][::-1]]))
    check(shape.is_valid, 'Overlapping channel')
    # Wet core and buried sides. Never treat the bridge as the bed.
    offsets = np.column_stack([-extent,-.75*half,np.zeros(len(s)),.75*half,extent])
    stations = np.dstack([xy[:,None,:]+right[:,None,:]*offsets[:,:,None],np.tile(a[:,4,None],(1,5))])
    q = np.vstack([stations[:-1]+f*(stations[1:]-stations[:-1]) for f in np.arange(5)/5.]+[stations[-1:]])
    z = q[:,:,2]-terrain.bed(q[:,:,:2].reshape(-1,2)).reshape(-1,5)
    check(z[:,1:4].min()>.025 and z[:,[0,4]].max()<-.01,'Dry center or exposed edge')
    check(z[:,2].min()>.8*a[:,6].min() and z[:,2].max()<1.1*a[:,6].max(),'Implausible bed')
    print('Reach',int(a[0,0]),'length',round(np.ptp(s),2),'samples',len(q),
          'depth range',z[:,2].min(),z[:,2].max(),'edge burial min',-z[:,[0,4]].max(),
          'min forward edge',forward)
    return shape


def profile(base, current):
    # Contact at both deck edges and along the center. The legacy steep cut
    # fails these checks even if someone leaves an unused timber tag behind.
    x = np.linspace(-6991.5,-6961.5,601)
    en = np.array([(e,y) for y in (-7423.15,-7425.,-7426.85) for e in x])
    old, new = [places._sample(p/'Surface.bin',en).reshape(3,-1) for p in (base,current)]
    check(np.array_equal(old,new) and np.abs(np.diff(new)/.05).max()<.04, 'Carry profile changed')
    check(abs(new[:,190:411]-194.1571).max()<1e-6, 'Raised span missing')
    across = np.mgrid[-110:111,-37:38].reshape(2,-1).T*.05+w.CENTER
    bed = [places._sample(p/'Surface.bin',across*[1,-1],terrain=True) for p in (base,current)]
    check(np.array_equal(*bed) and abs(bed[1][len(across)//2]-191.9151)<1e-5,'Bed changed')
    print('Matched deck points',new.size,'below',len(across),'central soffit clearance',194.1571-.53-bed[1][len(across)//2])


def slope(points):
    grade = np.diff(points,axis=1)/.1
    check(grade.min()>-.16 and grade.max()<.003 and abs(np.diff(grade)).max()<.05,
          'Steep drop or lip on launch')
    return -grade.min(),abs(np.diff(grade)).max()


def launch(control, current, river):
    x = np.linspace(-6992.,-7025.,331)
    es = np.array([(e,y) for y in (7423.,7425.,7427.) for e in x])
    old,new = [t.bed(es).reshape(3,-1) for t in (control,current)]
    reject(slope, old)
    fall = old[1,-121]-old[1,-1]
    check(abs(fall-3.95855)<.001, 'Unexpected control')
    margin = w.coordinates(river,es)[1][:,4].reshape(3,-1)
    check(np.all(new[:,:-10]>margin[:,:-10]) and np.max(abs(new[:,-1]-margin[:,-1]))<.005,
          'Ramp did not meet the river')
    peak,step = slope(new)
    print('Original final 12 m fall',fall,'peak grade',-np.diff(old[1,-121:]).min()/.1,
          'new peak',peak,'max grade change',step,'waterline delta',np.max(abs(new[:,-1]-margin[:,-1])))


def preserve(old, new, water):
    n,m = len(old.faces),len(old.xyz)
    check(np.array_equal(old.axis,new.axis) and np.array_equal(old.xyz[:,:2],new.xyz[:m,:2]),
          'Road or original vertex moved')
    private_or_public = old.tags[:,:3].any(1)
    fixed = old.faces[private_or_public,:3]
    check(np.array_equal(old.tags[private_or_public],new.tags[:n][private_or_public])
          and np.array_equal(old.faces[private_or_public],new.faces[:n][private_or_public])
          and np.array_equal(old.xyz[fixed],new.xyz[fixed])
          and np.count_nonzero(private_or_public)==np.count_nonzero(new.tags[:,:3].any(1))
          and np.isin(new.tags[~new.tags[:,:3].any(1),3],[0,4]).all(),
          'Access changed')
    changed = np.flatnonzero((old.faces!=new.faces[:n]).any(1))
    site = np.vstack([water[:,2:4],np.array([[-6992.,7425.]])])
    mask = old.xyz[:,2]!=new.xyz[:m,2]
    check(cKDTree(site).query(old.xyz[mask,:2])[0].max()<24. and
          cKDTree(site).query(old.xyz[old.faces[changed,:3],:2].mean(1))[0].max()<80.,
          'Unrelated terrain changed')
    edges = [set(map(tuple,bake.open_edges(t.faces[~t.deck,:3]))) for t in (old,new)]
    check(edges[0]==edges[1], 'Hole or unmatched bank edge')
    print('Matched access faces',len(fixed),'changed original terrain heights',mask.sum(),
          'refined face slots',len(changed),'new vertices',len(new.xyz)-m)


def verify(world,base,current,source=None):
    old,new = [w.Terrain(p/'Surface.bin') for p in (base,current)]
    prior,after = map(manifest,(base,current))
    allowed = {'FaceInfo.bin','Cover.bin','Address.bin','Surface.bin','Surface.json','Living.bin',
               'Woods.bin','Woodland.bin'} # separate riparian pass checks plants
    check(all(k in allowed or after.get(k)==v for k,v in prior.items()), 'Unrelated layer drift')
    check(json.loads((current/'Surface.json').read_text())['sha256']==
          {k:v for k,v in after.items() if k!='Surface.json'}, 'Manifest mismatch')
    channels = w.channels(source or world/'World/water.gpkg', w.reaches(base))
    water = np.loadtxt(current/'Water.txt')
    check(np.allclose(water,np.vstack(list(channels.values())),atol=1.e-6,rtol=0.),'Profile drift')
    first,second = [water[water[:,0]==k] for k in (1,11)]
    shapes = [survey(a,new) for a in (first,second)]
    check(shapes[0].distance(shapes[1])>30., 'False confluence')
    road = new.xyz[new.faces[(new.tags[:,:3].any(1))&~new.deck,:3],:2]
    for shape in shapes:
        sh.prepare(shape)
        check(not sh.intersects(shape,sh.polygons(road)).any(), 'Water on access')
    position = w.coordinates(second,w.CENTER[None,:])[1][0]
    check(abs(position[4]-192.1843)<.0001,'Profile at timber')
    print('Crossing head',position[4],'bed',new.bed(w.CENTER[None,:])[0],'channel separation',shapes[0].distance(shapes[1]))
    launch(old,new,first)
    profile(base,current)
    preserve(old,new,water)
    bad = second.copy()
    bad[len(bad)//2,4] += .5
    reject(survey,bad,new)
    reject(survey,np.delete(first,[5,6,7],axis=0),new)
    reject(survey,first,new,False)
    reject(survey,second,old)
    original = base.parent.parent/'Land08'/'Review'
    if (original/'Surface.bin').exists():
        reject(profile,base,original)
    else:
        print('Optional original steep timber fixture unavailable')
    print('PASS channel continuity, access, launch, raised support and negative controls')


def edit(path):
    """Change a short length of the source profile while retaining a downstream gradient."""
    db = ogr.Open(str(path),1)
    layer = db.GetLayerByName('channels')
    feature = next(f for f in layer if f['water_id']==11)
    line = feature.geometry()
    q = np.array(line.GetPoints())
    i = np.argmin(np.linalg.norm(q[:,:2]-[-6890.,-7600.],axis=1))
    for j in range(i-10,i+11):
        x,y,z = q[j]
        line.SetPoint(j,x,y,z+.7*(q[j-1,2]-z))
    check(layer.SetFeature(feature)==0, 'Scratch edit failed')


def replay(world,base,current,scratch):
    scratch.mkdir(parents=True,exist_ok=False)
    original = world/'World/water.gpkg'
    source = scratch/'water.gpkg'
    shutil.copyfile(original,source)
    edit(source)
    changed = scratch/'Changed'
    w.build(world,base,changed,source)
    verify(world,base,changed,source)
    a,b = map(manifest,(current,changed))
    check({k for k in a if b.get(k)!=a[k]}=={'Water.txt','Surface.bin','Surface.json'},'Edit escaped')
    before,after = [np.loadtxt(p/'Water.txt') for p in (current,changed)]
    edited = before[before[:,4]!=after[:,4]]
    check(len(edited)>=21 and np.all(edited[:,0]==11) and np.ptp(edited[:,1])<50.,
          'Unrelated channel changed')
    p,q = [w.Terrain(folder/'Surface.bin').xyz for folder in (current,changed)]
    diff = p[:,2]!=q[:,2]
    check(diff.any() and np.array_equal(p[:,:2],q[:,:2]),'Unexpected bed response')
    distance = cKDTree(edited[:,2:4]).query(p[diff,:2])[0]
    check(distance.max()<6.,'Remote terrain edit')
    np.savetxt(scratch/'LocalEdit.csv', np.c_[p[diff],q[diff,2],distance], delimiter=',',
               header='east,south,before,after,distance',fmt='%.7f')
    shutil.copyfile(original,source)
    restored = scratch/'Restored'
    w.build(world,base,restored,source)
    check(a==manifest(restored),'Replay drift')
    print('PASS restored',len(a),'files, edited rows',len(edited),'affected posts',diff.sum(),
          'max distance',distance.max(),'max delta',abs(q[diff,2]-p[diff,2]).max())


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('world','base','current'):
        parser.add_argument(name,type=Path)
    parser.add_argument('--scratch',type=Path,help='Fresh directory for GIS edit + restore against undressed Base')
    args = parser.parse_args()
    verify(args.world,args.base,args.current)
    if args.scratch:
        replay(args.world,args.base,args.current,args.scratch)
