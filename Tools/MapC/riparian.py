"""Dress an isolated waterfront bake with grounded shoreline and a carry opening.

All coordinates below are east/south metres. Use the final triangulation,
not a second DEM. Changes to art in Riparian.inl never enter these decisions.
"""
import argparse
import json
from pathlib import Path
import shutil
import struct

import numpy as np
from scipy.spatial import cKDTree

import landscape as land
from living_landscape import mosaic, phase, scatter, smooth
from places import _sample, CARRY_EAST, CARRY_WEST
from test_pilot import read

APRON, SHORE = np.array(land.CARRY.coords)*[1, -1]
LENGTH = np.linalg.norm(SHORE-APRON)
ALONG = (SHORE-APRON)/LENGTH
ACROSS = np.array([ALONG[1], -ALONG[0]])
# Stable role names and fixed sample grids independent of modeller dimensions.
# The first two go to the regular shoreline renderer, the rest to existing
# streamed vegetation families, including retained woodland silhouettes.
ROLES = dict(cobble=(.60,1), shingle=(.32,2), sedge=(.49,56),
             bank_thicket=(1.61,59), brake=(1.08,55),
             willow_scrub=(2.2,58), hardwood=(5.9,3), exposed_roots=(2.,54),
             timber=(3.7,45), twig=(1.4,46), leaf_litter=(.95,53))
STREAM = dict(wash_rock=(.285,1), creek_scrub=(1.29,59), fern_bank=(.70,55))


def carry(q):
    return (q-APRON)@ALONG, abs((q-APRON)@ACROSS)


def clearance(q):
    along, side = carry(q)
    # Reserve the handling area, cradle, bridge access and launch view.
    width = 2.25+1.53*smooth((along-(LENGTH-40.))/6.)
    workslot = np.maximum.reduce([side-width, -along, along-LENGTH-4.])
    cradle = np.maximum(abs(along-(LENGTH-33.))-1.6,abs((q-APRON)@ACROSS+3.85)-3.15)
    return np.minimum(workslot,cradle)


class Channels:
    def __init__(self, rows):
        # Form edges inside a single reach only. Find the nearer incident
        # segment at each station, preserving authored width and grade.
        groups = []
        for k in np.unique(rows[:,0]):
            a = rows[rows[:,0]==k]
            a = a[np.argsort(a[:,1])]
            if len(a)<2 or np.any(np.diff(a[:,1])<=0):
                raise ValueError('Invalid shore stations')
            groups.append(a)
        self.points = np.concatenate(groups)
        self.tree = cKDTree(self.points[:,2:4])

    def sample(self, q):
        a = self.points
        _, i = self.tree.query(q)
        choices = []
        for k in (-1, 1):
            j = np.clip(i+k, 0, len(a)-1)
            j[a[i,0]!=a[j,0]] = i[a[i,0]!=a[j,0]]
            d = a[j,2:6]-a[i,2:6]
            t = ((q-a[i,2:4])*d[:,:2]).sum(1)/np.maximum(1.e-9,(d[:,:2]**2).sum(1))
            nearest = a[i,2:6]+d*np.clip(t,0.,1.)[:,None]
            choices.append(np.c_[np.linalg.norm(q-nearest[:,:2],axis=1),nearest[:,2:]])
        l,r = choices
        dist,level,width = np.where((l[:,0]<r[:,0])[:,None],l,r).T
        return dist-width*.5, level, width


def paint(base, xyz, faces, tags, channels):
    buf = bytearray((base/'Living.bin').read_bytes())
    magic,n,_ = struct.unpack_from('<8sII',buf)
    if magic!=b'LLCOVER2' or n!=len(xyz):
        raise ValueError('Unmatched cover and terrain')
    colors = np.frombuffer(buf,'u1',4*n,offset=16).reshape(n,4)
    along,side = carry(xyz[:,:2])
    local = (along>16.) & (along<LENGTH+105.) & (side<163.)
    # Don't paint asphalt, shoulders, timber or unrelated pads.
    local[faces[tags[:,3]!=0]] = False
    ids = np.flatnonzero(local)
    q = xyz[ids,:2]
    edge, water, _ = channels.sample(q)
    z = xyz[ids,2]-water
    broad = mosaic(q,4.,2.)
    fine = mosaic(q,.95)
    amount = smooth((8.-edge)/4.)*smooth((3.4-z)/1.8)*smooth((163.-side[ids])/27.)
    # Dark washed soil at normal water, pale pockets of alluvium above it.
    clay = np.tile([.084,.053,.029,.8],(len(q),1))
    bar = smooth((z+.035)/.49)*smooth((1.9-z)/1.3)*(.23+.77*broad)
    clay += bar[:,None]*[.17,.145,.087,.12]
    clay += smooth((-z-.04)/.52)[:,None]*[.081,.087,.065,.11]
    duff = smooth((z-.52)/1.55)*(.57+.42*broad)
    clay += duff[:,None]*([.063,.069,.022,.62]-clay)
    clay[:,:3] *= (.74+.43*fine)[:,None]
    along,side = along[ids],side[ids]
    deck = (q[:,0]<CARRY_EAST) & (q[:,0]>CARRY_WEST)
    width = 1.46+.21*fine+.87*smooth((along-LENGTH+12.)/9.)
    wear = smooth((width+.7-side)/1.17)*smooth((LENGTH+1.-along)/2.)*smooth((along-17.)/6.)*~deck
    target = np.tile([.268,.196,.122,.92],(len(q),1))
    target[:,:3] *= ((.74+.24*fine+.23*broad)*(.48+.52*smooth(z/.61)))[:,None]
    blend = colors[ids]/255.
    blend += amount[:,None]*(clay-blend)
    blend += wear[:,None]*(target-blend)
    colors[ids] = np.rint(blend*255.)
    return bytes(buf)


def grow(base, channels, roads, creek=False):
    old = land.read_rows(base/'Woods.bin')
    xy = np.c_[old['x'],old['y']].astype(float)
    along,side = carry(xy)
    strip = (along>19.) & (along<LENGTH+106.) & (side<178.)
    i = np.flatnonzero(strip)
    edge,water,width = channels.sample(xy[i])
    h = _sample(base/'Surface.bin',xy[i]*[1,-1],terrain=True)-water
    skip = np.zeros(len(old),bool)
    reach = np.where(old['code'][i]<32,.65,old['radius'][i]*.76)
    # Discard only flooded roots and the working opening. Preserve existing
    # tree identity, order, plant distances and all unrelated stands.
    skip[i] = ((edge<4.) & (h<.035)) | (clearance(xy[i])<reach)
    stems = cKDTree(xy[(old['code']<32) & ~skip])
    axis = cKDTree(np.vstack(list(roads.values()))[:,1:3])
    rocks, plants, ids = [], [old[~skip]], []
    counts = dict(retained=int((~skip).sum()), flooded_or_access=int(skip.sum()))
    for role,(pitch,code) in (ROLES | (STREAM if creek else {})).items():
        coarse = role in ('hardwood','willow_scrub','bank_thicket')
        radius = 165. if coarse else 70. if role!='shingle' else 28.
        if role in STREAM:
            radius = 38. if code==1 else 81.
        # Fine scatter is restricted to the visited neighborhood. A cheap
        # distance mask precedes triangle queries and bounds the work.
        q,draw = scatter([SHORE[0]-93.,SHORE[1]-radius,SHORE[0]+95.,SHORE[1]+radius],
                         pitch,'flint/bank/'+role)
        dist = channels.tree.query(q)[0]
        fringe = role in ('sedge','brake','leaf_litter','creek_scrub')
        sel = (dist<(39. if coarse else 28. if fringe else 20.)) & (clearance(q)>.05)
        q,draw = q[sel],draw[:,sel]
        edge,level,width = channels.sample(q)
        sel = (edge<(27. if coarse else 15. if fringe else 5.)) & (edge>(-3. if code<=2 else -1.7))
        if role in STREAM:
            sel &= (width<6.) & (edge<(1.66 if role=='wash_rock' else 12.))
        q,draw,edge,level,width = q[sel],draw[:,sel],edge[sel],level[sel],width[sel]
        z,zx,zy = _sample(base/'Surface.bin',np.vstack((q,q+[.24,0],q+[0,.24]))*[1,-1],
                          terrain=True).reshape(3,-1)
        slope = np.hypot(zx-z,zy-z)/.24
        h = z-level
        near = stems.query(q)[0]
        along,side = carry(q)
        dry = smooth((h-.42)/1.6)
        young = mosaic(q,3.1,4.)
        broad = mosaic(q,12.,3.)
        patch = mosaic(q,1.2)
        u,habit,turn,tone,rng,variant = draw
        reach = smooth((radius-side)/(.27*radius))
        street = axis.query(q)[0]
        clear = clearance(q)
        free = (street>26.) & (along>24.)
        if code<=2:
            # Finer pebbles concentrate in bars. Keep the trailer-free
            # opening and creek center under the span free of protrusions.
            narrow = width<6.
            scale = .56+.91*np.where(narrow,np.sqrt(habit),habit)
            pocket = (smooth((.65-h)/.59)*smooth((h+.28)/.20)*
                      smooth((.84-slope)/.61)*reach*(.18+2.*patch)*(.18+young))
            mask = free & (clear>.36) & (u<pocket*(.66 if code==1 else 1.15)*(1.+1.45*narrow))
            if role=='wash_rock':
                # Clusters at the foot of the cut. A few crests break the
                # surface outside the unobstructed 2.2 m creek center.
                scale = .88+.60*habit
                shelf = smooth((.83-h)/.72)*smooth((h+.14)/.09)
                mask = (free & (clear>.43) & (slope<1.42) &
                        (u<shelf*reach*(.11+1.12*patch)*(.25+.94*young)))
            mask &= ~narrow | (edge+width*.5 > 1.1+np.where(code==1,.26,.073)*scale)
            for p,angle,size in zip(q[mask],turn[mask],scale[mask]):
                a,b = np.floor(p/pitch).astype(int)
                key = phase(f'flint/bank/{role}/{a}/{b}')
                rocks.append(f'{code} {key} {p[0]:.6f} {p[1]:.6f} {360*angle:.5f} {size:.6f}\n')
                ids.append(key)
            counts[role] = int(mask.sum())
            continue
        keep = free & (h>.044) & (slope<.95)
        yaw = turn*360
        if role=='hardwood':
            r = 4.1+2.8*tone
            height = 12.+10.*habit
            keep &= (near>5.) & (clear>2.9) & (slope<.53) & (h>.79)
            chance = (.21+.54*dry)*(.28+.84*broad)
            # Direct neighbor comparison, never a serial RNG or cascading
            # accept/reject chain as the source extent changes.
            ii = np.flatnonzero(keep)
            a,b = cKDTree(q[ii]).query_pairs(4.84,output_type='ndarray').T
            keep[ii[np.where(u[ii[a]]<u[ii[b]],b,a)]] = False
        elif role=='willow_scrub':
            height = .78+2.5*habit
            r = height*(.44+.24*tone)
            keep &= (near>1.4) & (clear>1.6*r)
            chance = (.14+.78*broad+.26*(near<6.))*(.12+1.25*young)
        elif role=='bank_thicket':
            height = 1.1+4.7*habit
            r = height*(.35+.26*tone)
            keep &= (near>.82) & (clear>1.33*r) & (width>6.) & (h>.28)
            # The opposite bank is roadless. Reserve a few glimpses into
            # the grove, keep high scrub away from the working launch.
            keep &= (along>LENGTH+12.) | (side>10.)
            chance = (.24+.94*young+.28*broad)*smooth((95.-side)/38.)
        elif role=='creek_scrub':
            height = .57+(1.24+3.48*smooth(edge/4.))*habit
            r = height*(.36+.22*tone)
            keep = (free & (h>.09) & (near>.73) & (slope<1.24) &
                    (clear>1.45*r) & (edge+width*.5>1.1+r))
            chance = (.18+1.14*young+.15*broad)*smooth((12.-edge)/6.)
        elif role=='fern_bank':
            height = .24+.58*habit
            r = .31+.53*tone
            keep = (free & (h>.055) & (slope<1.35) & (clear>1.45*r) &
                    (edge+width*.5>1.1+r))
            chance = (.13+1.18*patch)*(.48+young)
        elif role in ('sedge','brake'):
            height = .30+.49*habit if role=='sedge' else .22+.47*habit
            if creek and role=='sedge':
                height *= np.where(width<6.,.65+.22*patch,1.)
            r = .26+.54*tone
            keep &= (near>.45) & (clear>1.16*r)
            chance = (.25+1.2*young)*(.24+1.22*patch)*(1.-.52*dry)
            if role=='brake':
                chance *= .88*(near<7.)
        elif role=='exposed_roots':
            height = .33+.58*habit
            r = .46+.65*tone
            keep &= (near<1.12) & (clear>1.4*r)
            chance = .87
        elif role=='leaf_litter':
            height = .011+.009*habit
            r = .26+.59*tone
            keep &= (near<5.) & (clear>1.36*r)
            chance = .07+.62*young
        else:
            fallen = role=='timber'
            r = .97+1.17*habit if fallen else .29+.57*habit
            height = .15+.13*tone if fallen else .019+.038*tone
            keep &= (near>1.15*r) & (clear>1.54*r) & (slope<.58)
            chance = (.031 if fallen else .088)+(.15 if fallen else .29)*young
            yaw = np.degrees(np.arctan2(zx-z,z-zy))+turn*46.-23.
        mask = keep & (u<chance*reach)
        block = np.zeros(mask.sum(),dtype=land.ROW)
        block['x'],block['y'] = q[mask].T
        block['height'],block['radius'],block['yaw'] = height[mask],r[mask],yaw[mask]
        block['variant'] = variant[mask]*255
        block['distance'] = np.minimum(street[mask],np.hypot(side[mask],np.maximum(0.,along[mask]-LENGTH)))
        block['patch'] = block['x']%1000//125 + 8*(block['y']%1000//125)
        block['code'] = code
        block['stand'] = 64
        if role=='hardwood':
            block['code'] = np.where(rng[mask]<.62,1,3)
            stems = cKDTree(np.vstack([stems.data,q[mask]]))
        if role in ('willow_scrub','bank_thicket','creek_scrub'):
            block['code'] = 58+(rng[mask]*3).astype('u1')
            block['stand'] = 65
        if role=='sedge':
            block['code'] += (tone[mask]>.82).astype('u1')
        plants.append(block)
        counts[role] = len(block)
    if len(set(ids))!=len(ids):
        raise ValueError('Duplicate shoreline identity')
    return np.concatenate(plants),''.join(rocks).encode(),counts


def build(base, out, creek=False):
    manifest = json.loads((base/'Surface.json').read_text())
    if (base/'Shore.txt').exists() or out.exists():
        raise ValueError('Use a fresh output and an undressed waterfront bake')
    for key,digest in manifest['sha256'].items():
        if land.digest((base/key).read_bytes())!=digest:
            raise ValueError('Source drift '+key)
    channels = Channels(np.loadtxt(base/'Water.txt'))
    roads,xyz,faces,tags = read(base)
    cover = paint(base,xyz,faces,tags,channels)
    rows,rocks,report = grow(base,channels,roads,creek)
    outputs = {'Living.bin':cover, 'Shore.txt':rocks, 'Woods.bin':land.pack(rows),
               'Woodland.bin':struct.pack('<8sI',b'LLWOODS1',len(rows))}
    manifest.update(trees=int((rows['code']<32).sum()),placements=len(rows),shore=report)
    shutil.copytree(base,out)
    for key,blob in outputs.items():
        (out/key).write_bytes(blob)
        manifest['sha256'][key] = land.digest(blob)
    (out/'Surface.json').write_text(json.dumps(manifest,indent=2,sort_keys=True)+'\n',newline='\n')
    print(report)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('base',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--creek',action='store_true',help='Layer the narrow woodland channel banks')
    build(**vars(parser.parse_args()))
