"""A local, reversible channel and pedestrian launch bake on accepted Map C data.

Run in QGIS Python. All internal and output metres are East, South, Up. GIS
input is East, North, Up. Water.txt is independent of the tire mesh.
"""
import argparse
from pathlib import Path
import hashlib
import json
import shutil
import struct

import numpy as np
from scipy.spatial import cKDTree
import shapely as sh
from osgeo import ogr

import region
from region import check
from places import CARRY_EAST, CARRY_WEST, CARRY_NORTH


CENTER = np.array([(CARRY_EAST+CARRY_WEST)/2., -CARRY_NORTH])
# Old reach of the Flint, plus a local reach of the tributary. No junction.
CREEK_REACH = 450.
RAMP_START, RAMP_END = -6992., -7025.


class Terrain:
    """Query the actual terrain beneath the carry, excluding only its two elevated faces."""

    def __init__(self, surface):
        with surface.open('rb') as src:
            magic, na, nv, nf = struct.unpack('<8sIII', src.read(20))
            check(magic == b'SADDLE01', 'Expected regional contact surface')
            self.axis = np.fromfile(src, '<f8', na*6).reshape(na,6)
            self.xyz = np.fromfile(src, '<f8', nv*3).reshape(nv,3)
            self.faces = np.fromfile(src, '<u4', nf*4).reshape(nf,4)
            check(not src.read(), 'Unexpected surface trailer')
        self.tags = np.fromfile(surface.with_name('FaceInfo.bin'), '<u4').reshape(nf,4)
        self.deck = np.all(self.tags == [0,0,6,region.APRON], axis=1)
        self.index = None

    def bed(self, es):
        if self.index is None:
            self.tri = self.xyz[self.faces[~self.deck,:3]]
            self.index = sh.STRtree(sh.polygons(self.tri[:,:,:2]))
        i, j = self.index.query(sh.points(es), predicate='intersects')
        a, b, c = self.tri[j].transpose(1,0,2)
        n = np.cross(b-a,c-a)
        z = a[:,2]-np.sum((es[i]-a[:,:2])*n[:,:2],axis=1)/n[:,2]
        result = np.full(len(es),np.nan)
        np.fmax.at(result,i,z)
        check(np.all(abs(result[i]-z)<.003), 'Conflicting terrain heights')
        return result


def reaches(control):
    """Start and end on the accepted horizon, station from the GIS source."""
    river = np.loadtxt(control/'River.txt')
    river_id = json.loads(Path(__file__).with_name('motorworks.json').read_text())['river_id']
    return {river_id: (river[0,:2], river[-1,:2]), 11: (CENTER, CREEK_REACH)}


def channels(source, selections):
    """Clip each independent 3D profile. Never join IDs or renumber at cell cuts."""
    ogr.UseExceptions()
    db = ogr.Open(str(source))
    layer = db.GetLayerByName('channels')
    rows = {}
    for feature in layer:
        key = feature['water_id']
        if key not in selections:
            continue
        check(key not in rows, 'Duplicate channel identity')
        xyz = np.asarray(feature.geometry().GetPoints())*[1,-1,1]
        ds = np.linalg.norm(np.diff(xyz[:,:2],axis=0),axis=1)
        check(len(xyz)>1 and np.isfinite(xyz).all() and np.all(ds>0) and
              np.all(np.diff(xyz[:,2])<=0), f'Bad downstream profile {key}')
        station = np.r_[0.,ds.cumsum()]
        width, depth = 2.*feature['wet_half_width_m'], feature['depth_m']
        check(width>0 and depth>0, 'Missing water dimensions')
        a,b = selections[key]
        tree = cKDTree(xyz[:,:2])
        if np.isscalar(b):
            middle = station[tree.query(a)[1]]
            first,last = np.flatnonzero(abs(station-middle)<=b)[[0,-1]]
        else:
            distance, (first,last) = tree.query([a,b])
            check(max(distance)<.001, 'Check legacy river extent')
        check(first < last, 'Invalid reach bounds')
        # Preserve every original knot, subdividing only long segments.
        at = station[first:last+1]
        while np.any(np.diff(at)>2.):
            halves = np.diff(at)>2.
            at = np.sort(np.r_[at, ((at[:-1]+at[1:])*.5)[halves]])
        z = np.column_stack([np.interp(at,station,v) for v in xyz.T])
        rows[key] = np.column_stack([np.full(len(at),key),at,z,np.full(len(at),width),np.full(len(at),depth)])
    check(rows.keys()==selections.keys(), 'Missing water ID')
    return dict(sorted(rows.items()))


def coordinates(line, xy):
    """Closest point on a densified GIS polyline and interpolated dimensions."""
    q = line[:,2:4]
    nearest = cKDTree(q).query(xy)[1]
    segment = np.clip(nearest[:,None]+[-1,0],0,len(line)-2)
    a = q[segment]
    tangent = q[segment+1]-a
    t = np.clip(((xy[:,None]-a)*tangent).sum(2)/(tangent*tangent).sum(2),0.,1.)
    lengths = np.linalg.norm(xy[:,None]-a-t[:,:,None]*tangent,axis=2)
    keep = np.arange(len(xy)), lengths.argmin(1)
    j = segment[keep]
    return lengths[keep], line[j]+t[keep][:,None]*(line[j+1]-line[j])


def grid(lines):
    """Extra DEM posts only along water, with a denser metre grid at the launch."""
    grids = [np.mgrid[-7029:-6990,7415:7436].reshape(2,-1).T]
    for line in lines.values():
        width = line[:,5].max()/2.
        spacing = 1 if width<4 else 3
        radius = width+max(3.,.5*width)
        p = line[:,2:4]
        # Generate row by row to keep memory proportional to the wet corridor.
        offset = int(np.ceil(radius/spacing))+1
        stencil = np.mgrid[-offset:offset+1,-offset:offset+1].reshape(2,-1).T
        stencil = stencil[np.linalg.norm(stencil,axis=1)<=offset]
        for batch in np.array_split(p,1+len(p)//128):
            probes = np.rint(batch/spacing).astype(int)
            xy = (probes[:,None]+stencil).reshape(-1,2)*spacing
            unique = np.unique(xy,axis=0)
            grids.append(unique[cKDTree(batch).query(unique)[0]<=radius])
    return np.unique(np.vstack(grids),axis=0)


def refine(mesh, lines, county):
    """Keep road, bridge and every unrelated face slot. Reuse local Delaunay cavities."""
    check(np.array_equal(np.flatnonzero(mesh.deck),[len(mesh.faces)-2,len(mesh.faces)-1]),
          'Expected approved timber crossing')
    prior = mesh.xyz[:-4,:2]
    posts = grid(lines)
    tree = cKDTree(prior)
    gap = tree.query(posts)[0]
    added = posts[gap>.25]
    z = region.bake.elevations(county.Ground(), added*[1,-1], region.bake.grid(county)[0])
    xy = np.vstack([prior,added])
    lo = prior.min(axis=0)
    old = mesh.faces[~mesh.deck,:3]
    new = region.local_refinement(xy-lo,prior-lo,old)
    # local_refinement emits retained items first, then the cavity. Match by
    # oriented indices, as interior diagonals can flip between old vertices.
    keys = old.view('V12').ravel()
    kept = np.isin(keys,new.astype('<u4').view('V12').ravel())
    count = kept.sum()
    check(np.array_equal(old[kept],new[:count]), 'Unexpected cavity ordering')
    changed = np.flatnonzero(~kept)
    check(not mesh.tags[changed,:3].any() and np.isin(mesh.tags[changed,3],[0,region.BANK]).all(),
          'Terrain refinement touched a protected feature')
    extra = len(new)-len(old)
    check(extra==2*len(added), 'Unexpected topology change')
    chosen = np.r_[changed,np.arange(len(mesh.faces),len(mesh.faces)+extra)]
    mesh.xyz = np.vstack([mesh.xyz,np.column_stack([added,z])])
    mesh.faces = np.pad(mesh.faces,((0,extra),(0,0)))
    mesh.tags = np.pad(mesh.tags,((0,extra),(0,0)))
    t = new[count:]
    mesh.faces[chosen,:3] = np.where(t>=len(prior),t+4,t)
    mesh.faces[chosen,3] = 0
    mesh.tags[chosen] = 0
    mesh.deck = np.pad(mesh.deck,(0,extra))
    return tree.query(added)[1],chosen


def classify(mesh, chosen):
    # Classify restored steep banks using the original regional rule.
    a,b,c = mesh.xyz[mesh.faces[chosen,:3]].transpose(1,0,2)
    normal = np.cross(b-a,c-a)
    bank = chosen[np.linalg.norm(normal[:,:2],axis=1)>.75*normal[:,2]]
    mesh.tags[bank,3] = region.BANK
    mesh.faces[bank,3] = region.BANK


def smooth(t):
    t = np.clip(t,0.,1.)
    return t*t*(3.-2.*t)


def grade(mesh, lines):
    """Meter DEM incision with a wet core and dry margins even on coarse flats."""
    x,y,z = mesh.xyz.T
    protected = np.zeros(len(x),bool)
    protected[mesh.faces[mesh.tags[:,:3].any(1),:3]] = True
    bridge = (abs(x-CENTER[0])<=13.5)&(abs(y-CENTER[1])<=5.)
    for line in lines.values():
        d = cKDTree(line[:,2:4]).query(mesh.xyz[:,:2])[0]
        ids = np.flatnonzero((d<line[:,5].max()/2.+5.)&~bridge)
        radius, local = coordinates(line,mesh.xyz[ids,:2])
        check(not protected[ids].any(), 'Channel intersects a protected feature')
        half, depth, level = local[:,5]/2., local[:,6], local[:,4]
        # Correct only where bilinear interpolation lost the bed or bank.
        core = radius < half*.95
        cap = level-depth*(1.-smooth((radius/half-.46)/.54))
        z[ids[core]] = np.minimum(z[ids[core]],cap[core])
        # Do not raise banks beyond either end. The nearest station would
        # otherwise describe a circular bank blocking the continuing stream.
        interior = (local[:,1]>line[0,1])&(local[:,1]<line[-1,1])
        bank = (radius>half*1.05)&(radius<half+4.)&interior
        minimum = level+.16*smooth((radius-half)/.75)
        z[ids[bank]] = np.maximum(z[ids[bank]],minimum[bank])

    # A short gravel fan, soft shoulders and a gentler water entry over the final metres.
    main = max(lines.values(),key=lambda q:q[0,5])
    level = coordinates(main,np.array([[RAMP_END,CENTER[1]]]))[1][0,4]
    along = RAMP_START-x
    length = RAMP_START-RAMP_END
    start = z[(x==RAMP_START)&(y==CENTER[1])].item()
    peak = (start-level-.06*6.)/(length-8.)
    # Integral of grades 0 -> peak in 4 m, peak -> .06 over 6 m, then .06.
    s = np.maximum(0.,along)
    t = np.clip(s-length+9.,0.,6.)
    descent = peak*(s-2.+np.maximum(0.,4.-s)**2/8.)+(.06-peak)*(t*t/12.+np.maximum(0.,s-length+3.))
    half = 2.+.6*smooth((s-length+13.)/9.)
    # The integrated grade already eases onto the existing surface. Use the
    # first one-metre post fully so a second fade cannot sharpen the break.
    weight = smooth((half+6.-abs(y-CENTER[1]))/6.)*smooth(s)*smooth((length+3.-s)/2.)
    select = weight>0
    check(not protected[select].any(), 'Ramp meets existing structures')
    z[select] += weight[select]*(start-descent[select]-z[select])
    return (s>0)&(s<=length+1.)&(abs(y-CENTER[1])<=half)


def build(world,control,out,source=None):
    check(not out.exists(), 'Use a fresh waterfront output folder')
    manifest = json.loads((control/'Surface.json').read_text())
    check(manifest.get('timber_carry') and 'Water.txt' not in manifest['sha256'],
          'Start from the corrected crossing before adding channels')
    for name,sha in manifest['sha256'].items():
        check(hashlib.sha256((control/name).read_bytes()).hexdigest()==sha, f'Control drift {name}')
    lines = channels(source or world/'World'/'water.gpkg',reaches(control))
    terrain = Terrain(control/'Surface.bin')
    nv = len(terrain.xyz)
    county = region.woods.load_county(world.resolve())
    parent,changed = refine(terrain, lines, county)
    fan = grade(terrain, lines)
    classify(terrain,changed)
    out.mkdir(parents=True,exist_ok=False)
    for name in manifest['sha256']:
        shutil.copyfile(control/name,out/name)
    np.savetxt(out/'Water.txt',np.vstack(list(lines.values())),fmt='%d %.7f %.7f %.7f %.7f %.6f %.6f')
    with (out/'Surface.bin').open('wb') as dest:
        dest.write(struct.pack('<8sIII',b'SADDLE01',len(terrain.axis),len(terrain.xyz),len(terrain.faces)))
        for block in (terrain.axis,terrain.xyz,terrain.faces):
            block.tofile(dest)
    terrain.tags.tofile(out/'FaceInfo.bin')
    with (out/'Address.bin').open('ab') as dest:
        dest.write(bytes(16*len(parent)))
    cover = np.fromfile(control/'Cover.bin','u1')
    cover = np.r_[cover,cover[parent]]
    cover[fan]=7
    cover.tofile(out/'Cover.bin')
    color = (control/'Living.bin').read_bytes()
    old = np.frombuffer(color,'u1',count=4*nv,offset=16).reshape(nv,4)
    more = np.vstack([old,old[parent]])
    (out/'Living.bin').write_bytes(color[:8]+struct.pack('<I',len(more))+color[12:16]+more.tobytes()+color[16+4*nv:])
    tri = terrain.xyz[terrain.faces[~terrain.deck,:3]]
    n = np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
    check(n[:,2].min()>0 and abs(n[:,2].sum()/2-manifest['area_m2'])<1e-4, 'Bad winding or area')
    manifest.update(vertices=len(terrain.xyz),triangles=len(terrain.faces),
                    by_role=np.bincount(terrain.tags[:,3]).tolist(),by_material=np.bincount(terrain.tags[:,2]).tolist(),
                    minimum_area_m2=n[:,2].min()/2,max_slope=np.max(np.linalg.norm(n[:,:2],axis=1)/n[:,2]))
    manifest['sha256'] = {f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in out.iterdir() if f.is_file()}
    (out/'Surface.json').write_text(json.dumps(manifest,sort_keys=True,indent=2),encoding='utf-8')
    print('Channel stations', {k:len(q) for k,q in lines.items()},'added posts',len(parent),'max slope',manifest['max_slope'])


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('world','control','out'):
        parser.add_argument(name,type=Path)
    build(**vars(parser.parse_args()))
