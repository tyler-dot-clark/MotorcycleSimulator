"""Compare generated Boathouse B and corrected MapC02 contact, in metres."""
import argparse
from pathlib import Path

import numpy as np

import places
from pilot import check, r
from test_pilot import read, manifest


def profile(folder):
    east = -6976.5 + np.arange(-300, 301)*.05
    probes = np.vstack([np.column_stack([east, np.full_like(east, y)])
                        for y in (-7423.15, -7425., -7426.85)])
    z = places._sample(folder/'Surface.bin', probes).reshape(3,-1)
    grade = abs(np.diff(z)/.05)
    print(folder, 'north / center / south, peak grade %', grade.max(1)*100,
          'range', z.min(1), z.max(1))
    return east, z, grade


def verify(before, after, csv=None):
    old, v, f, t = read(before)
    new, w, g, u = read(after)
    check(old.keys()==new.keys() and all(np.array_equal(old[k],new[k]) for k in old),
          'Route or axis changed')
    check(np.array_equal(f,g[:-2]) and np.array_equal(t,u[:-2]) and
          np.all(u[-2:]==[0,0,6,r.APRON]), 'Expected just two private timber faces')
    check(np.array_equal(v[:,:2],w[:-4,:2]), 'Terrain moved in plan')
    changed = w[:-4,2]!=v[:,2]
    check((abs(v[changed,0]+6976.5)<13.5).all() and (abs(v[changed,1]-7425)<7.).all()
          and not t[changed[f].any(1),:3].any(), 'Edit outside channel or on existing access')
    a,b = manifest(before),manifest(after)
    check(a.keys()==b.keys() and {k for k in a if a[k]!=b[k]} <= {
        'Surface.bin','FaceInfo.bin','Address.bin','Cover.bin','FarmSites.txt',
        'Living.bin','Surface.json','RiverAudit.json'}, 'Landscape or access drift')
    for key in ('Address.bin','Cover.bin','FaceInfo.bin'):
        check((after/key).read_bytes().startswith((before/key).read_bytes()),key)
    prior, current = [(p/'Living.bin').read_bytes() for p in (before,after)]
    end = 16+4*len(v)
    check(prior[12:]==current[12:end]+current[end+16:], 'Living cover drift')
    sites, corrected = [np.loadtxt(p/'FarmSites.txt') for p in (before,after)]
    sites[-2:,3] = 194.1571
    check(np.array_equal(sites,corrected),'Scenery moved or incorrect bearing')
    print('Local terrain vertices', changed.sum())
    for role in (r.LANE, r.YARD, r.APRON):
        tri = v[f[(t[:,0]==63)&(t[:,3]==role)]]
        n = np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
        slope = (np.linalg.norm(n[:,:2],axis=1)/n[:,2]).max()
        print('FC-0063 role',role,'faces',len(tri),'max combined slope %',100*slope)
        check(slope<{r.LANE:.065,r.YARD:.04,r.APRON:.185}[role], 'FC-0063 slope')
    _, baseline, old_grade = profile(before)
    x,z,grade = profile(after)
    check(old_grade.max(1).min()>.60 and np.allclose(baseline[:,300],191.9151),
          'Missing original defect in control')
    check(grade.max()<.04 and abs(np.diff(z,2)/.05).max()<.02, 'Bank lip or grade break')
    check(abs(z[:,190:411]-194.1571).max()<1e-6, 'Deck not flush at both edges')
    # All four stringers and both seats, plus the full width at 5 cm intervals.
    probes = np.mgrid[-110:111,-37:38].reshape(2,-1).T*.05+[-6976.5,-7425.]
    surface = after/'Surface.bin'
    top = places._sample(surface, probes)
    bed = places._sample(surface, probes, terrain=True)
    gap = top-bed
    check(abs(top-194.1571).max()<1e-6 and gap.min()>-1e-6, 'Incomplete deck or daylight through top')
    check(gap[abs(probes[:,0]+6976.5)<=4.5].min()>.62, 'Soil intersects stringers')
    outside = np.vstack([np.column_stack([x, np.full_like(x,y)]) for y in (-7423.14,-7426.86)])
    check(np.array_equal(places._sample(surface, outside),
                         places._sample(surface, outside, terrain=True)), 'Support outside railing')
    seats = (abs(probes[:,0]+6976.5)>=4.1) & (abs(probes[:,0]+6976.5)<=4.5)
    check(gap[seats].max()<.97, 'Floating bearing')
    check(abs(bed[len(bed)//2]-191.9151)<1e-5, 'Bed filled in')
    print('Center clearance below beam', gap[len(gap)//2]-.53, 'm')
    if csv:
        np.savetxt(csv,np.column_stack([x,baseline.T,z.T]),fmt='%.6f',delimiter=',',
                   header='east,before_n,before_c,before_s,after_n,after_c,after_s',comments='')
    print('PASS drainage 11, both approaches, surrounding route and scenery identity')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before',type=Path)
    parser.add_argument('after',type=Path)
    parser.add_argument('--csv',type=Path)
    verify(**vars(parser.parse_args()))
