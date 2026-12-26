"""Trace source faces, grip cues and skin coverage. Run with QGIS Python."""
import argparse
import hashlib
from pathlib import Path
import struct
import zlib

import numpy as np
from PIL import Image, ImageDraw
import shapely as sh

from region import check, LANE, YARD, SHOULDER
from test_hymnal import read
import landing_skin as skin


def diagnostic(out, points, colors, wire, center, radius, title):
    """Top down, east right and south down. Gold traces the survey disk."""
    size = 1120
    scale = (size-60)/(2*radius+6)
    canvas = Image.new('RGB', (size,size), '#172d32')
    pen = ImageDraw.Draw(canvas)
    pixels = (points-center)*scale+size/2
    for poly, color in zip(pixels, colors):
        pen.polygon(list(map(tuple, poly)), fill=tuple(color), outline='#3a3327' if wire else None)
    a, b = size/2-radius*scale, size/2+radius*scale
    pen.ellipse((a,a,b,b), outline='#ffec66', width=2)
    pen.rectangle((0,0,size,27),fill='#102329')
    pen.text((10,5),title,fill='white',font_size=15)
    canvas.save(out)


def baseline(deck, report):
    """Measure the loose footprint apart from the inbound lane."""
    check(report != deck and deck.resolve() not in report.resolve().parents, 'Separate evidence folder required')
    report.mkdir(parents=True,exist_ok=True)
    _, xyz, faces, tags = read(deck)
    pads = np.loadtxt(deck/'Pads.txt',ndmin=2)
    _,x,y,_,tx,ty,r = pads[pads[:,0]==63][0]
    center = np.array([x,y])
    count = np.linalg.norm(xyz[faces,:2]-center,axis=2).min(1)
    ids = np.flatnonzero(count<r+10.)
    tag = tags[ids]
    tri = xyz[faces[ids],:2]
    polys = sh.polygons(tri)
    on = tag[:,3] == YARD
    disk = sh.Point(center).buffer(r,quad_segs=256)
    lane = sh.union_all(polys[tag[:,3]==LANE])
    shoulder = sh.union_all(polys[tag[:,3]==SHOULDER])
    loop = sh.union_all(polys[on])
    missing = disk.difference(loop.union(lane).union(shoulder))
    excess = loop.difference(disk)
    print('Disk shortfall/excess m2',missing.area,excess.area,
          'radial peak m',r-missing.distance(sh.Point(center)),np.linalg.norm(sh.get_coordinates(excess)-center,axis=1).max()-r)
    # In the pilot, road 63 is excluded from the living cover gravel override.
    # Match SaddleScene::Surface's pre-texture vertex weights.
    off = np.fromfile(deck/'Address.bin','<f8').reshape(-1,2)[faces[ids],1]
    t = np.clip((abs(off)-1.78)/.72,0.,1.)
    edge = t*t*(3.-2.*t)
    colors = np.tile([96,136,62],(len(ids),1))
    colors[tag[:,3]==LANE] = [70,73,81]
    colors[on] = [197,141,93]
    colors[tag[:,3]==SHOULDER] = [158,95,54]
    diagnostic(report/'Source.png',tri,colors,True,center,r,
               'Control    /    Asphalt (grey), shoulder (brown), gravel (tan), grass (green)    /    surveyed turning space in yellow')
    gravel = on | (tag[:,3]==SHOULDER)
    colors[gravel] = [230,201,165]-edge[gravel].mean(1,keepdims=True)*[114,134,137]
    diagnostic(report/'Weights.png',tri,colors,False,center,r,
               'Control    /    Mean clay weight per loose face    /    light = aggregate, dark = clay    /    no lighting')
    np.savetxt(report/'Source.csv',np.column_stack([ids, tag, off, edge]),fmt=['%d']*5+['%.6f']*6,delimiter=',',
               header='face,road,junction,material,role,offsetA,offsetB,offsetC,edgeA,edgeB,edgeC',comments='')
    for role in (LANE,SHOULDER,YARD):
        group = (tag[:,3]==role)&(count[ids]<r)
        print('Role',role,'count',group.sum(),'id range',ids[group][[0,-1]],
              'offset range',off[group].min(),off[group].max(),'zero offsets',np.sum(off[group]==0), 'of',off[group].size,
              'edge weight range',edge[group].min(),edge[group].max())
    print('Lane axis end, corner projection and offset in m')
    cap = (tri[tag[:,3]==LANE].reshape(-1,2)-center) @ np.array([[tx,-ty],[ty,tx]])
    tips = np.unique(cap[abs(cap[:,0])<.01],axis=0)
    print(tips)
    check(len(tips)==3 and abs(tips[:,0]).max()<.001 and abs(np.ptp(tips[:,1])-4.)<.001,
          'Recheck surveyed approach end')


def verify(kit, deck, file, report):
    def inventory():
        return {k:hashlib.sha256(k.read_bytes()).digest() for k in deck.rglob('*') if k.is_file()}
    before = inventory()
    raw = file.read_bytes()
    check(raw == skin.bake(kit,deck), 'Non-deterministic replay')
    check(before == inventory(), 'Source files changed')
    magic, deck_hash, tag_hash, count, checksum = struct.unpack_from('<8s4I',raw)
    check(magic==b'ROADCUT1' and zlib.crc32(raw[24:])==checksum and
          zlib.crc32((deck/'Surface.bin').read_bytes())==deck_hash and
          zlib.crc32((deck/'FaceInfo.bin').read_bytes())==tag_hash,'Bad skin header')
    rows = np.frombuffer(raw,[('face','<u4'),('finish','<u4'),('corners','<f4',(3,3))],offset=24)
    ids, finish = rows['face'], rows['finish']
    uv = rows['corners'][:,:,:2].astype(float)
    m, center, frame, half, radius = skin.survey(kit,deck)
    triangles = m.xyz[m.faces[ids,:3]]
    parents, starts, sizes = np.unique(ids,return_index=True,return_counts=True)
    check(len(rows)==count and (ids[1:]>=ids[:-1]).all() and
          np.array_equal(parents, np.flatnonzero(np.linalg.norm(m.xyz[m.faces[:,:3],:2]-center,axis=2).min(1)<radius+1.4)),
          'Face inventory drift')
    check(uv.min()>=0 and uv.sum(2).max()<=1.000001,'Escaped source plane')
    frac = np.linalg.det(uv[:,1:]-uv[:,:1])
    worst = abs(np.add.reduceat(frac,starts)-1.).max()
    check(frac.min()>0 and worst<2.e-5,'Incomplete or inverted cuts')
    ref = sh.Polygon([(0.,0.),(1.,0.),(0.,1.)])
    lost = max(ref.symmetric_difference(sh.union_all(sh.polygons(uv[i:i+k]))).area
               for i,k in zip(starts,sizes) if k>1)
    check(lost<1.e-5,'Gap or overlap on a source triangle')
    points = triangles[:,:1]+uv@(triangles[:,1:]-triangles[:,:1])
    n = np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
    residual = abs(np.sum((points-triangles[:,:1])*n[:,None],axis=2)/n[:,2:]).max()
    check(residual<1.e-7,'Height drift')
    print('Parents',len(parents),'worst fractional area error',worst,'max symmetric difference fraction',2.*lost,
          'max height error m',residual,'untouched files',len(before))

    # Asphalt follows the exact contact rather than extending a visual tongue
    # into the turn. Gravel/grass ambiguity is bounded to the worn rim only.
    physical = np.choose(m.tags[ids,2],[0,4,2,2])
    different = finish!=physical
    distance = np.linalg.norm(points[:,:,:2]-center,axis=2)
    err = abs(distance[different]-radius).max(initial=0.)
    check(np.array_equal(finish==4,physical==4) and err<.75, 'Grip and appearance conflict outside rim')
    areas = .5*n[:,2]*frac
    print('Visual gravel over grass m2',areas[different & (finish==2)].sum(),
          'visual worn turf over gravel m2',areas[different & (finish==0)].sum(),'maximum radial discrepancy m',err)
    # Every true rim cut should approach a common transition weight on either
    # side of the seam regardless of source role. Test all serialized corners.
    samples = rows['corners'][:,:,2]
    check(np.isfinite(samples).all() and samples.min()>=0 and samples.max()<1000 and
          samples[finish==2].max()<=1., 'Invalid shader inputs')
    rim = skin.margin(center,frame,radius)
    gap = sh.distance(sh.points(points[:,:,:2]),rim.boundary)
    cross = (gap<1.e-5) & (abs((points[:,:,:2]-center)@frame[:,1])>half+.5)
    check(cross.sum()>500 and samples[cross & (finish==2)[:,None]].max()<.06 and
          samples[cross & (finish==0)[:,None]].max()<1.e-5,'Broken worn edge')
    check(samples[(finish==4)[:,None] & (abs((points[:,:,:2]-center)@frame[:,0])<.001)].max()<.001,
          'Pavement cap missing dust')
    colors = np.zeros((len(rows),3),dtype=int)
    w = samples.mean(1,keepdims=True)
    for mat,low,high in [(4,[160,123,92],[70,73,81]),(2,[134,110,65],[230,201,165]),(0,[134,110,65],[96,136,62])]:
        use = finish==mat
        colors[use] = low+np.subtract(high,low)*np.clip(w[use],0,1)
    diagnostic(report/'Cuts.png',points[:,:,:2],colors,True,center,radius,
               'Candidate    /    Individual source-plane cuts    /    surveyed turning space in yellow')
    diagnostic(report/'Wear.png',points[:,:,:2],colors,False,center,radius,
               'Candidate    /    Mean finish weights per cut    /    no lighting')
    print('PASS',hashlib.sha256(raw).hexdigest())
    # Re-indexing in a neighbouring terrain cavity can change face *numbers*
    # even when every corner, tag and appearance value stays exactly put.
    table = np.column_stack([points.reshape(-1,9),finish,samples,m.tags[ids]])
    sort = np.lexsort(table.T[::-1])
    return table[sort],ids[sort]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('deck',type=Path)
    parser.add_argument('report',type=Path)
    parser.add_argument('--compare',type=Path,nargs=2,metavar=('KIT','FILE'))
    parser.add_argument('--trial',type=Path,nargs=2,metavar=('RELOCATION','MOVED_FILE'),
                        help='Compare a test_paddles trial and its separately regenerated sidecar')
    args = parser.parse_args()
    if args.trial and not args.compare:
        parser.error('--trial requires --compare')
    baseline(args.deck,args.report)
    if args.compare:
        kit, file = args.compare
        control, orig = verify(kit,args.deck,file,args.report)
        if args.trial:
            trial, other = args.trial
            target = args.report/'Trial'
            target.mkdir(exist_ok=True)
            result, ids = verify(trial/'MovedStudy',trial/'Moved',other,target)
            check(np.array_equal(control,result),'Geometry or finish moved with unrelated placement')
            check(file.read_bytes()==skin.bake(kit,trial/'Restored'),'Restored sidecar differs')
            print('PASS GIS movement, changed face slots on',np.sum(orig!=ids),
                  'pieces, identical sorted physical and visual rows, restored binary identical')
