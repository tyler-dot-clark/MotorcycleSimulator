"""QGIS Python. Run without arguments for unit tests or pass the candidate Yard(s)."""
from pathlib import Path
import sys
import unittest
import json
import struct
import zlib

import numpy as np
from scipy.spatial import cKDTree
import roads01_paint as p

YARDS = [Path(arg) for arg in sys.argv[1:]]


def support(yard, xyz, slots):
    """Test three interior positions independently against actual lane faces."""
    with (yard/'Surface.bin').open('rb') as f:
        _, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        axis = np.fromfile(f, '<f8', ns*6).reshape(-1, 6)
        vertices = np.fromfile(f, '<f8', nv*3).reshape(-1, 3)
        faces = np.fromfile(f, '<u4').reshape(nf, 4)
    tags = np.fromfile(yard/'FaceInfo.bin','<u4').reshape(nf,4)
    sealed = (tags[:,3]==1) & np.isin(tags[:,2],[1,4])
    triangles = vertices[faces[sealed,:3]]
    roads = tags[sealed,0]
    index = cKDTree(triangles.mean(axis=1)[:,:2])

    def cross(a,b):
        return a[...,0]*b[...,1]-a[...,1]*b[...,0]

    worst = 0.
    for weights in ([.25]*4, [.22,.21,.57,0.], [.57,0.,.22,.21]):
        points = np.einsum('ijk,j->ik', xyz, weights)
        for start in range(0,len(points),4096):
            part = points[start:start+4096]
            ids = index.query(part[:,:2], k=12)[1]
            tri = triangles[ids]
            origin = tri[:,:,0]
            a,b = tri[:,:,1]-origin,tri[:,:,2]-origin
            rel = part[:,None,:]-origin
            u,w = cross(rel,b)/cross(a,b),cross(a,rel)/cross(a,b)
            owner = roads[ids]==slots[start:start+len(part),None]
            inside = owner & (u>=-.0001) & (w>=-.0001) & (u+w<=1.0001)
            h = rel[:,:,2]-u*a[:,:,2]-w*b[:,:,2]
            worst = max(worst,np.where(inside,np.abs(h),np.inf).min(axis=1).max())
    return axis,worst,vertices,faces,tags


def divider_station(points, road, side, vertices, faces, tags, address):
    # Corner returns can shear the lane edge longitudinally. Measure dash
    # phase on the actual divider rather than the axis tangent at the crown.
    lane=(tags[:,0]==road['slot'])&(tags[:,3]==1)
    ids=np.unique(faces[lane,:3])
    ids=ids[np.argsort(address[ids,0])].reshape(-1,3)
    ids=np.take_along_axis(ids,np.argsort(address[ids,1],axis=1),axis=1)
    line=.5*(vertices[ids[:,1],:2]+vertices[ids[:,1+side],:2])
    st=address[ids[:,1],0]-road['local_begin_m']+road['parent_begin_m']
    near=cKDTree(line).query(points)[1]
    j=np.clip(near[:,None]+[-1,0],0,len(line)-2)
    delta=points[:,None,:]-line[j]
    segment=line[j+1]-line[j]
    t=np.clip((delta*segment).sum(axis=2)/(segment**2).sum(axis=2),0,1)
    dist=np.linalg.norm(delta-t[:,:,None]*segment,axis=2)
    hit=np.arange(len(points)),dist.argmin(axis=1)
    return (st[j]+t*(st[j+1]-st[j]))[hit],dist[hit]


class Paint(unittest.TestCase):
    def test_passing(self):
        st = np.arange(0., 1100., 1.)
        points = np.column_stack((st, st*0, st*0))
        blocked = np.zeros(len(st), bool)

        def both():
            return p.daylight(points, st, points+[0,-3.5,0], points+[0,3.5,0], blocked, 3.5, 50)

        forward, reverse = both()
        self.assertTrue(forward[0] and not forward[-1])
        self.assertTrue(reverse[-1] and not reverse[0])
        self.assertTrue(np.array_equal(forward, reverse[::-1]))
        blocked[550] = True
        forward, reverse = both()
        self.assertTrue(reverse[420] and not forward[420])
        self.assertTrue(forward[680] and not reverse[680])
        blocked[:] = False
        for component in (1, 2):
            points[:, component] = np.maximum(0, 7-abs(st-550)*.07)
            forward, reverse = both()
            self.assertFalse(forward[420] or reverse[680])
            points[:, component] = 0.
        self.assertFalse(p.permissions(points, st, 3.05, blocked, 50).any())
        self.assertFalse(p.permissions(points, st, 3.5, blocked, None).any())

    def test_phase_and_drape(self):
        st = np.arange(400.1, 449., 1.)
        mid = np.column_stack((st, st*0., st*.09))
        rows = np.stack([mid-[0,3,0], mid, mid+[0,3,0]], axis=1)
        def strip(a,b):
            return p.paint(st[a:b], rows[a:b], np.ones(b-a-1,bool), 0., .105/3., -.9, True)
        full = strip(0,len(st))
        self.assertTrue(np.array_equal(full,np.vstack([strip(0,15),strip(14,len(st))])))
        self.assertTrue(np.allclose(full[:,2],full[:,0]*.09))
        self.assertTrue(np.all(((full[:,0]+full[:,3])*.5)%p.PERIOD < p.DASH))
        self.assertAlmostEqual(float(np.sum(full[:,3]-full[:,0])), 4*p.DASH, places=3)

    def test_local(self):
        road = dict(kind='County road', surface='Asphalt', width_m=6.5,
                    direction='Two-way', lanes=2)
        self.assertEqual(p.guide(road),'county')
        wide=dict(road,kind='State highway',lanes=4,width_m=14.2)
        self.assertEqual(p.guide(wide),'four lane')
        for edit in (dict(width_m=7.1),dict(direction='One-way'),dict(surface='Gravel')):
            self.assertEqual(p.guide(dict(wide,**edit)),'unmarked')
        for edit in (dict(lanes=1),dict(direction='One-way'),dict(surface='Gravel'),
                     dict(kind='Local street'),dict(width_m=5.0)):
            self.assertEqual(p.guide(dict(road,**edit)), 'unmarked')

    def test_real_data(self):
        if not YARDS:
            self.skipTest('Pass candidate Yards for binary coverage verification')
        for yard in YARDS:
            report=json.loads((yard/'PaintCoverage.json').read_text())
            packet=(yard/'RoadsPaint.bin').read_bytes()
            self.assertEqual(packet[:8],b'ROADS01P')
            quads=np.frombuffer(packet,'<f4',offset=8).reshape(-1,13)
            self.assertEqual(len(quads),report['quads'])
            self.assertEqual(len(report['roads']),len((yard/'Roads.txt').read_text().splitlines()))
            self.assertEqual(len(quads),len(np.unique(quads[:,:12],axis=0)))
            xyz=quads[:,:12].reshape(-1,4,3).astype(float)
            normals=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
            self.assertGreater(np.min(normals[:,2]),0.)
            slots=np.repeat([r['slot'] for r in report['roads']],[r['quads'] for r in report['roads']])
            axis,worst,vertices,faces,tags=support(yard,xyz,slots)
            address=np.fromfile(yard/'Address.bin','<f8').reshape(-1,2)
            self.assertLess(worst,.001,'Unsupported paint, wrong road or bad drape')
            print(yard,3*len(xyz),'samples, max drape error mm',round(worst*1000,4))
            axes={}
            for line in (yard/'Roads.txt').read_text().splitlines():
                slot,start,n=map(int,line.split()[:3])
                axes[slot]=axis[start:start+n]
            if any(r['lanes']==4 for r in report['roads']):
                self.assertTrue(all(r['lanes']==4 for r in report['roads'] if r['name']=='Highway 155'))
            i=0
            for road in report['roads']:
                count=road['quads']
                if not count:
                    self.assertEqual(p.guide(road),'unmarked')
                    continue
                self.assertNotEqual(p.guide(road),'unmarked')
                self.assertEqual(road['crc32'],zlib.crc32(quads[i:i+count]))
                self.assertEqual(len(road['directions']),2)
                for direction in road['directions']:
                    for start,end in direction['passing_parent_m']:
                        self.assertGreaterEqual(end-start,p.MIN_RUN-.001)
                        self.assertGreaterEqual(start,road['parent_begin_m']-.001)
                        self.assertLessEqual(end,road['parent_end_m']+.001)
                # Where both directions pass, a single centered broken line
                # replaces the pair. Check the exported geometry itself.
                forward,reverse=[d['passing_parent_m'] for d in road['directions']]
                if road['lanes']==4:
                    self.assertFalse(forward or reverse)
                    ax=axes[road['slot']]
                    mid=xyz[i:i+count,:,:2].mean(axis=1)
                    near=ax[cKDTree(ax[:,1:3]).query(mid)[1]]
                    diff=mid-near[:,1:3]
                    across=np.sum(diff*near[:,[5,4]]*[-1,1],axis=1)
                    half=road['width_m']/2
                    tracks=np.array([.1265,half/2,half-.21])
                    delta=abs(abs(across[:,None])-tracks)
                    self.assertLess(delta.min(axis=1).max(),.01)
                    rows=delta.argmin(axis=1)
                    self.assertEqual(set((rows+1)*np.sign(across)),{-3,-2,-1,1,2,3})
                    self.assertTrue(np.array_equal(rows==0,quads[i:i+count,12]<0))
                    for side in (-1,1):
                        dividers=mid[(rows==1)&(side*across>0)]
                        at,error=divider_station(dividers,road,side,vertices,faces,tags,address)
                        self.assertLess(error.max(),.001)
                        phase=at%p.PERIOD
                        self.assertTrue(np.all(np.minimum(phase-p.DASH,p.PERIOD-phase)<.025))
                for a,b in forward:
                    for c,d in reverse:
                        lo,hi=max(a,c),min(b,d)
                        if hi-lo < 2*p.PERIOD:
                            continue
                        points=xyz[i:i+count][quads[i:i+count,12]<0].mean(axis=1)
                        near=axis[cKDTree(axis[:,1:3]).query(points[:,:2])[1]]
                        station=near[:,0]-road['local_begin_m']+road['parent_begin_m']
                        offset=np.sum((points[:,:2]-near[:,1:3])*near[:,[5,4]]*[-1,1],axis=1)
                        selected=offset[(station>lo+1)&(station<hi-1)]
                        self.assertTrue(len(selected) and np.max(abs(selected))<.01)
                i+=count
            self.assertEqual(i,len(quads))


if __name__=='__main__':
    unittest.main(argv=sys.argv[:1])
