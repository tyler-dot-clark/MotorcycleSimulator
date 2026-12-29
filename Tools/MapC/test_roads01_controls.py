"""Test the reviewed district controls against the exported road and junction faces."""
import csv
import json
from pathlib import Path
import struct
import sys

import numpy as np
import shapely as sh
from roads01_lot import check, check_region


def verify(root):
    yard = root/'Yard'
    controls = json.loads((root/'Roads01.json').read_text())['controls']
    with (root/'Coverage.csv').open(encoding='utf8') as f:
        rows = list(csv.DictReader(f))
    expected = {-19, -21, 201, -68, 69, -18, -23, -24, 73, -73, 74, -74, -165, 171}
    check({int(r['leg']) for r in rows if r['control']=='STOP'} == expected, 'Wrong STOP assignment')
    check({int(r['leg']) for r in rows if r['control']=='YIELD'} == {-64}, 'Wrong YIELD assignment')
    for r in rows:
        check(isinstance(json.loads(r['passing_parent_m']),list), 'Unreadable station range')
        if r['control']:
            check(r['sign']=='advance' and r['name']!='Highway 155', 'Priority corridor interrupted')
            check((r['surface']=='Gravel') == (r['line']=='unpainted'), 'Incorrect control paint')
    with (yard/'Surface.bin').open('rb') as f:
        _, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        f.seek(ns*48, 1)
        v = np.fromfile(f,'<f8',nv*3).reshape(-1,3)
        faces = np.fromfile(f,'<u4').reshape(nf,4)[:,:3]
    tags = np.fromfile(yard/'FaceInfo.bin','<u4').reshape(nf,4)
    sealed = np.isin(tags[:,3],[1,5]) & np.isin(tags[:,2],[1,4])
    hard = sh.STRtree(sh.polygons(v[faces[np.isin(tags[:,3],[1,2,5,6])],:2]))
    panels = {(p['control'],round(p['east'],4),round(p['south'],4)) for p in controls.values()}
    check(len(panels)==15,'Duplicate or missing controls')
    check(all(p['cross_clearance_m']>=1.68 for p in controls.values() if p['line']!='unpainted'),
          'Line lies in a crossing lane')
    check(controls['73']['line_m']<668, 'Skewed Porch Row arm needs earlier stop')
    markings = []
    for line in (yard/'RoadsControls.txt').read_text().splitlines():
        code,*values = line.split()
        if code=='P':
            markings.append(np.array(values,float).reshape(3,3))
            continue
        x,y,u,w,a,b=map(float,values)
        panels.remove((code,round(x,4),round(y,4)))
        check((x-a)*u+(y-b)*w>15 and abs((x-a)*w-(y-b)*u)<.0001, 'Wrong sign orientation')
        check(not len(hard.query(sh.Point(x,y),predicate='dwithin',distance=.9)), 'Post obstruction')
    check(not panels,'Missing support')
    t = np.array(markings)
    check(sh.is_ccw(sh.linearrings(t[:,:,:2])).all(), 'Inverted paint')
    points = np.vstack([t.mean(axis=1), t.reshape(-1,3)])
    error = np.max(np.abs(check_region.sample(v,faces[sealed],points[:,:2])-points[:,2]))
    check(error<.0001,'Control paint off pavement')
    shapes = sh.get_parts(sh.union_all(sh.polygons(t[:,:,:2]), grid_size=.0001))
    areas = sh.area(shapes)
    check(np.count_nonzero(areas>.3)==13 and np.count_nonzero((areas>.08)&(areas<.10))==5,
          'Expected 13 stop lines and five yield triangles')
    print(root.name,len(t),'paint triangles, max error m',error,'14 STOP, 1 YIELD')


if __name__=='__main__':
    for district in sys.argv[1:]:
        verify(Path(district))
