"""Living Landscape regression. Pass the R2 package, Groundwork, Edges and B.
--regenerate additionally rebakes three times with a disposable vector edit.
"""
import argparse
import struct
from pathlib import Path
import tempfile
from unittest.mock import patch

import numpy as np
import shapely as sh

import hymnal
import test_ride_quality as ride
from living_landscape import roots
from region import check, woods
from test_hymnal import read, cell
from test_hymnal_places import screen


def plants(folder):
    return np.fromfile(folder/'Woods.bin', woods.ROW, offset=12)


def paint(folder):
    data = (folder/'Living.bin').read_bytes()
    magic, count, trees = struct.unpack_from('<8sII',data)
    check(magic==b'LLCOVER2' and len(data)==16+4*count+8*trees,'bad cover payload')
    return np.frombuffer(data,'u1',count=4*count,offset=16).reshape(-1,4)


def hashes(folder):
    return {f.name:hymnal.digest(f) for f in folder.iterdir() if f.is_file()}


def audit_openings(a, block):
    # Independent of the generator's mask. Use the actual coordinates on disk
    # and include retained trees. Radius is a horizontal planning envelope.
    q = roots(block)
    p = sh.points(q)
    r = block['radius']
    checks = []
    for layer, width in [('drives',1.75), ('tracks',2.25)]:
        for item in a[layer]:
            checks.append((item['row'].get('id') or item['row']['link_id'],
                           sh.LineString(item['xy']), width))
    for gate in a['gates']:
        checks.append((gate['row']['gate_id'], sh.Point(gate['xy']), gate['row']['width_m']/2))
    for layer in ('turning','yards','barns','fields'):
        for poly in hymnal.polygons(a, layer):
            checks.append((layer,poly,0.))
    for key, feature, radius in checks:
        gap = float((sh.distance(p,feature)-r-radius).min())
        check(gap > 0., 'Blocked '+key+' '+str(gap))
    print('Clear envelope checks',len(checks))


def verify(package, control, candidate):
    a = hymnal.plan(package/'Hymnal', False)
    check(all(hymnal.access(a,True).values()),'unresolved access')
    check(hymnal.digest(control/'Surface.bin')=='6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132',
          'expected Edges')
    old, new = hashes(control), hashes(candidate)
    check(set(new)-set(old)=={'Living.bin','Living.sha256'},'unexpected additions')
    check({k for k in old if new[k]!=old[k]}=={'Woods.bin','Surface.json'},'frozen data changed')
    check((candidate/'Living.sha256').read_text().splitlines()==
          [f'{new[k]}  {k}' for k in sorted(new) if k!='Living.sha256'],'manifest')
    _,xyz,faces,_ = read(control)
    colors = paint(candidate)
    check(len(colors)==len(xyz),'attribute count')
    changed = colors[:,3]>0
    affected = faces[changed[faces].any(axis=1)]
    check(set(cell(xyz[affected,:2].mean(axis=1)))=={2309},'floor escaped study')
    before, after = plants(control), plants(candidate)
    delta = np.setxor1d(before,after)
    check(set(cell(roots(delta)*[1,-1]))=={2309},'plant escaped study')
    floor = after[after['stand']==64]
    low = sh.points(roots(floor[(floor['height']<=.74)&(floor['code']==38)]))
    for home in hymnal.polygons(a,'houses'):
        check(sh.distance(low,home).min()<3.4,'missing foundation pocket')
    stems = np.fromfile(candidate/'Living.bin','<f4',offset=16+4*len(colors)).reshape(-1,2)
    check(len(stems)==len(a['tree_cues']),'authored trees missing')
    for cue in a['tree_cues']:
        def tree(block):
            ix, = np.flatnonzero(np.linalg.norm(roots(block)-cue['xy'],axis=1)<.002)
            return block[ix]
        check(tree(before)==tree(after), 'authored override drift')
        check((stems==np.array(cue['xy'])*[1,-1]).all(axis=1).sum()==1,'open crown missing')
        if cue['row']['crown_m']>=5:
            local = floor[np.linalg.norm(roots(floor)-cue['xy'],axis=1)<5.]
            check({53,54} <= set(local['code']),'missing duff or roots')
    print('Frozen files',len(old)-2,'painted vertices',changed.sum(),'changed plants',len(delta))
    print(screen(a,candidate))
    audit_openings(a,after)
    blocked = after.copy()
    blocked[0]['x'],blocked[0]['y'] = np.array(a['drives'][0]['xy'][1])*[1,-1]
    try:
        audit_openings(a,blocked)
    except ValueError as e:
        check(str(e).startswith('Blocked HY1-1 '),str(e))
        print('Negative clearance fixture rejected',e)
    else:
        raise AssertionError('Blocked entrance passed')
    audit_openings(a,after)
    # The original H5 gate intentionally freezes Woods.bin as well. Run its
    # geometry tests here with the stricter byte identity checks above.
    mesh = ride.Surface(candidate)
    ride.geometry(mesh,ride.Surface(control))
    ride.ends(mesh)
    errors = []
    ride.approaches(mesh,errors)
    ride.material(mesh,errors)
    ride.interior(mesh, errors, ride.CrownTest(24,527,.016,4,
                  (0,-.15,.15,-.30,.30,-.60,.60,-.78,.78,-1.25,1.25,-1.75,1.75,-2.1,2.1,-2.5,2.5)))
    check(not errors,', '.join(errors))


def regeneration(package, world, candidate):
    plan = hymnal.plan
    def edited(src, shuffle):
        # Only move a mowing limit. The owner's survey and signed sources stay intact.
        a = plan(src,shuffle)
        lawn = next(f for f in a['lawns'] if f['row']['id']=='HY2-1')
        lawn['xy'] = [np.array(sh.Polygon(lawn['xy'][0]).buffer(-5.,join_style='mitre').exterior.coords).tolist()]
        return a

    with tempfile.TemporaryDirectory(dir=candidate.parent) as tmp:
        for variant in ('clean','edit','restored'):
            folder = Path(tmp)/variant
            with patch.object(hymnal,'plan',edited if variant=='edit' else plan):
                hymnal.build(package,world,folder,shuffle=variant=='restored',
                             crown=True,protect=True,edges=True,living=True)
            if variant!='edit':
                check(hashes(folder)==hashes(candidate),'nonrepeatable '+variant)
                print(variant,'identical including manifest')
                continue
            check(hymnal.digest(folder/'Surface.bin')==hymnal.digest(candidate/'Surface.bin'),'edit changed road')
            yard = next(f for f in plan(package/'Hymnal',False)['lawns'] if f['row']['id']=='HY2-1')
            poly = sh.Polygon(yard['xy'][0])
            delta = np.setxor1d(plants(folder),plants(candidate))
            xyz = read(folder)[1]
            mask = (paint(folder)!=paint(candidate)).any(axis=1)
            for label, xy in [('plants',roots(delta)), ('floor',xyz[mask,:2]*[1,-1])]:
                check(len(xy)>0 and sh.distance(poly,sh.points(xy)).max()<12.,label+' edit leaked or ineffective')
                print('HY2-1 local edit',label,len(xy))


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package','world','control','candidate'):
        parser.add_argument(name,type=Path)
    parser.add_argument('--regenerate',action='store_true')
    args=parser.parse_args()
    verify(args.package,args.control,args.candidate)
    if args.regenerate:
        regeneration(args.package,args.world,args.candidate)
