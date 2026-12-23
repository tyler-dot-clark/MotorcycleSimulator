"""Verify C1 legacy suppression and deterministic shelter patches. No Unreal needed."""
import argparse
import csv
import json
import shutil
import struct
from pathlib import Path
from unittest.mock import patch

import numpy as np
import shapely as sh

import landscape as land


def require(ok, what):
    if not ok:
        raise ValueError(what)


def screen(fields, edge, history, access, orchard_rows=None):
    """Flag groups needing review. Never infer legitimacy solely from dimensions.

    Pass one shape per working unit. Explicit rows of one managed orchard
    are subfeatures, and must be contained in that holding's mapped unit.
    """
    keys = sorted(fields)
    units = [fields[k] for k in keys]
    if orchard_rows:
        for owner, rows in orchard_rows.items():
            require(history[owner] == 'orchard' and sh.covers(fields[owner], rows).all(),
                    'unverified crop-row exemption')
    corners = np.array([list(box.exterior.coords) for box in sh.oriented_envelope(units)])
    dims = np.diff(corners, axis=1)[:, :2]
    lengths = np.sort(np.linalg.norm(dims, axis=2))
    fill = sh.area(units)/np.prod(lengths, axis=1)
    angles = np.degrees(np.arctan2(dims[:,0,1], dims[:,0,0])) % 90
    centers = corners[:, :4].mean(axis=1)
    gaps = np.linalg.norm(centers[:, None, :] - centers[None, :, :], axis=2)
    flags = []
    for i, k in enumerate(keys):
        similar = np.all(np.maximum(lengths/lengths[i], lengths[i]/lengths) <= 1.35, axis=1)
        aligned = np.abs((angles-angles[i]+45)%90-45) <= 12
        group = np.flatnonzero(similar & aligned & (fill >= .78) & (gaps[i] <= 850))
        if i not in group or len(group) < 6:
            continue
        sub = gaps[np.ix_(group,group)]
        np.fill_diagonal(sub, np.inf)
        nearest = np.min(sub, axis=1)
        members = [keys[j] for j in group]
        flags.append(dict(center=k, members=members,
                          size_m=lengths[i].round(2).tolist(), angle_mod90=round(angles[i],2),
                          nearest_spacing_cv=round(float(nearest.std()/max(.01,nearest.mean())),4),
                          history=sorted({history[k] for k in members}),
                          edge=sorted({edge[k] for k in members}),
                          missing_access_review=[k for k in members if not access[k]]))
    return flags


def patterns(package, inputs):
    warnings = {}
    for jitter in (False, True):
        units = {}
        for i in range(12):
            x, y = 154*(i%4), 125*(i//4)
            u = int(jitter)*((17*i+3)%11-5)
            units[str(i)] = sh.box(x+u,y+2*u,x+135+u*1.5,y+103+u)
        flags = screen(units, dict.fromkeys(units,'hedge'), dict.fromkeys(units,'unknown'),
                       dict.fromkeys(units,True))
        require(len(flags) == 12, 'missed repeating grid despite documented exits')
        require((flags[0]['nearest_spacing_cv']>0)==jitter, 'spacing perturbation missed')
        warnings['jitter' if jitter else 'grid'] = flags
    # Managed rows are subordinate geometry. A disconnected outside row fails.
    units = {'one':sh.box(0,0,145,80), 'two':sh.box(155,0,290,99)}
    orchard = {'one':[sh.box(5,i*6+1,135,i*6+3) for i in range(12)]}
    def adjacent():
        return screen(units,dict.fromkeys(units,'open'),{'one':'orchard','two':'hay'},
                      dict.fromkeys(units,True),orchard)
    require(not adjacent(), 'false alarm on two rectangles or managed rows')
    orchard['one'].append(sh.box(5,81,135,83))
    try:
        adjacent()
    except ValueError as exc:
        require('crop-row' in str(exc), 'wrong orchard rejection')
    else:
        raise ValueError('orphan orchard row was exempt')
    with (package/'reference/Field-proximity.csv').open(encoding='utf-8-sig') as stream:
        distances = np.array([float(row['straight_m']) for row in csv.DictReader(stream)])
    proximity = [len(distances), int((distances > 500.).sum()), int((distances > 1000.).sum())]
    require(proximity == [1526,397,137], 'proximity snapshot drift')
    sample = {k:inputs[0][k] for k in ('AGP','BEND','POINT')}
    # This is deliberately below the six-unit warning floor.
    return dict(warnings=warnings, pair='clear',
                managed_rows='contained', outside_row='rejected', proximity=proximity,
                agricultural_area_ha={k:round(v.area/10000,3) for k,v in sample.items()},
                pilot=screen(sample,dict.fromkeys(sample,'open'),dict.fromkeys(sample,'farm'),
                             dict.fromkeys(sample,False)), pilot_below_minimum=True)


def baked_layers(package, folder, placed):
    """Check real terrain colors, crops and placements in an exported variant."""
    case = json.loads((folder/'Surface.json').read_text())['case']
    patches, links, nodes, sites, *_ = land.inputs(package,case)
    require((folder/'Woods.bin').read_bytes() == land.pack(placed[case]), 'stale vegetation')
    with (folder/'Surface.bin').open('rb') as f:
        magic, n, nv, _ = struct.unpack('<8sIII',f.read(20))
        require(magic == b'SADDLE01', 'unknown surface')
        f.seek(48*n,1)
        x,y,_ = np.fromfile(f,'<f8',nv*3).reshape(nv,3).T
    expected = np.zeros(nv,'u1')
    for color,key in enumerate(('H1Y H2Y','GROVE H1W','BEND','POINT','AGP','AGY'),1):
        for part in key.split():
            expected[sh.contains_xy(patches[part],x,-y)] = color
    colors = np.fromfile(folder/'Cover.bin','u1')
    carry = colors == 7
    require(carry.any() and np.array_equal(colors[~carry],expected[~carry]), 'ground residue')
    require(sh.dwithin(sh.points(x[carry],-y[carry]),land.CARRY,10.).all(), 'carry escaped corridor')
    rows = np.loadtxt(folder/'FieldRows.txt')
    require(set(rows[:,4]) == {1,2}, 'unrecognized or missing crop')
    # A low crop can approach an open gate more closely than an oak.
    # Keep working lanes, headlands and turn pads clear along every segment.
    reserve = sh.union_all([g.buffer(4.5) for g in links.values()] +
                           [nodes[k].buffer(14.) for k in ('STOP_C','STOP_D','STOP_Y','HAY_STOP')] +
                           [links['A4'].interpolate(-18.).buffer(14.)])
    for ridge in np.unique(rows[:,0]):
        group = rows[rows[:,0]==ridge]
        require(np.all(group[:,4]==group[0,4]), 'mixed crop row')
        path = sh.LineString(group[:,1:3]*[1,-1])
        patch = patches['BEND' if group[0,4]==1 else 'POINT']
        require(patch.contains(path) and reserve.disjoint(path), 'crop through access or wrong field')
    return dict(case=case, cover_by_index=np.bincount(colors).tolist(),
                ridges=len(np.unique(rows[:,0])), vertices=len(rows))


def report(package, control, output, variants):
    output.mkdir(parents=True,exist_ok=False)
    source = land.read_rows(control/'Woods.bin')
    placed = {'control':source}
    evidence = {}
    for case in ('proposal','revision'):
        root = output/case
        root.mkdir()
        shutil.copyfile(control/'Woods.bin', root/'Woods.bin')
        audit = land.apply(package,case,root)
        rows = placed[case] = land.read_rows(root/'Woods.bin')
        require(land.pack(rows) == land.pack(land.transform(package,case,source)[0]),
                'repeat bake changed vegetation')
        data = land.inputs(package,case)
        reversed_layers = tuple(dict(reversed(table.items())) for table in data)
        with patch.object(land,'inputs',return_value=reversed_layers):
            changed = land.transform(package,case,source)[0]
        require(land.pack(rows) == land.pack(changed), 'feature row order changed vegetation')
        patches, links, nodes, sites, water, _, fields, edges, gaps = data
        reserve = land.reserves(links,nodes,sites)
        xy = land.positions(rows)
        require(not sh.intersects(reserve, xy).any(), 'plant occupying a route')
        require(set(gaps) == set(edges) == {'F1085','F1097'}, 'legacy dependencies')
        for panel in ('GROVE','H1W'):
            require(np.count_nonzero(sh.intersects(patches[panel],xy) & (rows['code']<32)) >= 12,
                    'shelter patch empty')
        # Query original root locations so a changed distance field cannot disguise residue.
        roots = sh.intersects(sh.union_all(list(fields.values())),land.positions(source))
        require(roots.any(), 'inactive removal test')
        require(not set(zip(source['x'][roots],source['y'][roots])).intersection(zip(rows['x'],rows['y'])),
                'retired root left in footprint')
        require(audit['legacy']['F1079']['retired_outside_new_parcels_m2']>4900, 'lost residual footprint')
        # Inject one trunk in each reserved corridor. Detection must not rely on a field mask.
        obstacles = np.zeros(len(links)+1,dtype=land.ROW)
        for i, path in enumerate([land.CARRY,*links.values()]):
            p = path.interpolate(.5, normalized=True)
            obstacles['x'][i], obstacles['y'][i] = p.x,-p.y
        require(land.blocked(obstacles,reserve).all(), 'missed injected trunk')
        require(water['11'].crosses(land.CARRY), 'missing tributary warning')
        evidence[case] = audit
    require(evidence['proposal']['protected'] == evidence['revision']['protected'],
            'edit changed the wooded break, landing woods or workshop vicinity')
    left,right = (set(bytes(r) for r in placed[c]) for c in ('proposal','revision'))
    delta = np.frombuffer(b''.join(sorted(left ^ right)),dtype=land.ROW)
    bounds = sh.total_bounds(land.positions(delta))
    require(bounds[1] > -7040 and bounds[3] < -6590 and bounds[0] > -6250 and bounds[2] < -5940,
            f'edit escaped first approaches {bounds}')
    evidence['edit'] = dict(rows_added=len(right-left),rows_removed=len(left-right),
                            bounds_EN_m=bounds.round(2).tolist())
    evidence['patterns'] = patterns(package,data)
    evidence['bakes'] = [baked_layers(package, folder, placed) for folder in variants]
    (output/'Evidence.json').write_text(json.dumps(evidence,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    print('PASS reserve, retirement, controls, repeat, corridor obstacles, patterns', evidence['edit'])
    return placed


def overhead(package, control, output, placed):
    """North-up diagnostic, projected from approved C1 and actual Woods.bin records."""
    from PIL import Image, ImageDraw, ImageFont
    from osgeo import gdal
    from scipy.ndimage import map_coordinates

    gdal.UseExceptions()
    base = gdal.Open(str(package/'pilot/Height.tif')).ReadAsArray()
    change = gdal.Open(str(package/'pilot/Terrain-cm.tif')).ReadAsArray()
    with (control/'Surface.bin').open('rb') as stream:
        _, count, _, _ = struct.unpack('<8sIII',stream.read(20))
        axis = np.fromfile(stream,'<f8',6*count).reshape(-1,6)
    roads = []
    for row in (control/'Roads.txt').read_text(encoding='utf-8').splitlines():
        code, start, n = map(int,row.split()[:3])
        roads.append((code, sh.LineString(axis[start:start+n,1:3]*[1,-1])))
    closures = np.loadtxt(control/'Closures.txt')
    ink, paper, red, green = '#173a36','#fbf9ef','#a64120','#255e4f'
    font = Path('C:/Windows/Fonts')
    def letter(canvas,x,y,s,pixels=20,color=ink,anchor='lm',edge=0):
        family = str(font/'segoeuib.ttf') if (font/'segoeuib.ttf').exists() else 'DejaVuSans-Bold.ttf'
        ImageDraw.Draw(canvas).text((x,y),s,font=ImageFont.truetype(family,pixels),
                                    anchor=anchor,fill=color,stroke_width=edge,stroke_fill=paper)
    def panel(case, left, top, scale, h):
        width = 780
        # Same original relief in every panel. The narrow road is a diagram
        # of the centerline, not a survey of the finished engineering grade.
        north = top - np.arange(h)[:,None]/scale
        east = left + np.arange(width)[None,:]/scale
        grid = np.array(np.broadcast_arrays(-5400-north,7200+east))
        z = map_coordinates(base,grid*.1,order=1) + .01*map_coordinates(change,grid,order=1)
        dy,dx = np.gradient(z*scale)
        hill = np.clip(.5*dx+.9*dy,-.18,.14)
        color = np.asarray([227.,224.,186.])+hill[:,:,None]*124
        color += (np.cos(z[:,:,None]*np.pi/3.)**14)*-11
        canvas = Image.fromarray(color.astype('u1'))
        pen = ImageDraw.Draw(canvas)
        def xy(x,y):
            return int(round((x-left)*scale)),int(round((top-y)*scale))
        def line(geom,color,pixels):
            pen.line([xy(x,y) for x,y in geom.coords],fill=color,width=pixels,joint='curve')
        def shape(geom,c):
            pen.polygon([xy(x,y) for x,y in geom.exterior.coords],fill=c)
        def point(x,y,r,c):
            u,v = xy(x,y)
            pen.ellipse((u-r,v-r,u+r,v+r),fill=c)
        def note(x,y,text,size=18,c=ink):
            letter(canvas,*xy(x,y),text,size,c,'mm',2)
        active = case!='control'
        patches, links, nodes, sites, water, _, *_ = land.inputs(package,case if active else 'proposal')
        if active:
            for key,c in dict(H1Y='#b4c585', H2Y='#c0cf8c', AGY='#cdbd99', H1W='#82a172',
                              AGP='#aabc69', GROVE='#749565', BEND='#ca9864', POINT='#e7b855').items():
                shape(patches[key],c)
        rows = placed[case]
        crowns = rows[(rows['code']<32)&(rows['x']>left-35)&(rows['x']<left+width/scale+35)&
                      (-rows['y']<top+35)&(-rows['y']>top-h/scale-35)]
        for r in crowns:
            point(float(r['x']),-float(r['y']),max(1,int(r['radius']*scale)),
                  ('#517d50','#608356','#4c755a','#5b805b')[r['variant']%4])
        for key,g in water.items():
            line(g,'#539898',max(2,int(scale*(26 if key=='1' else 3))))
        for c in (paper, ink):
            for code,g in roads:
                line(g,c,(4 if c==paper else 0)+max(3,int(scale*(4 if code in (19,22,63) else 6))))
        for x,y,_,dx,dy,_ in closures:
            line(sh.LineString([(x-dy*10,-y-dx*10),(x+dy*10,-y+dx*10)]),'#a94321',4)
        if active:
            for c in (paper,red):
                for key,g in links.items():
                    public = key in ('A1','A2','A3','A4')
                    line(g,c if public or c==paper else '#765336',
                         (3 if c==paper else 0)+ max(3 if public else 1,int(scale*(5 if public else 3))))
            circle = links['A4'].interpolate(-18.)
            for radius,c in [(14,paper),(11,red)]:
                point(circle.x,circle.y,max(4,int(radius*scale)),c)
            for key,building in sites.items():
                u,v = xy(building.x,building.y)
                a,b = np.maximum(np.asarray(land.BUILDINGS[key])*scale/2,5)
                pen.rectangle((u-a,v-b,u+a,v+b),fill=ink,outline=paper,width=2)
            for key in ('HOME_W','HOME_E','FARM_IN','PASTURE_GATE','GATE_C','GATE_D','T'):
                point(nodes[key].x,nodes[key].y,6,red)
                point(nodes[key].x,nodes[key].y,3,paper)
            line(land.CARRY, '#865b31',2)
        if scale<1.:
            for x,y,name in [(-6870,-7425,'Canoe Landing'),(-5925,-7750,'Motor Works')]:
                point(x,y,8,paper)
                point(x,y,5,ink)
                note(x,y-43,name)
            note(-6155,-7210,'Boathouse Ln',19)
            note(-6190,-7530,'Landing Rd',17)
            note(-7000,-6680,'Flint River',17)
            if active:
                note(-6475,-6380,'BEND',22)
                note(-6127,-6179,'POINT',19)
                note(-5980,-6471,'Turn back',17,red)
                note(-5984,-6614,'Barn',17)
                note(-6201,-6635,'Hay',14)
                note(-6240,-6883,'Oaks',16)
            else:
                note(-6350,-6520,'Existing open ground',19)
                note(-6350,-6570,'No plot layer in C1',16,green)
        else:
            note(-6120,-7057,'Boathouse Lane',20)
            if active:
                note(-6162,-6928,'Older home',16)
                note(-5950,-6891,'Infill',16)
                note(nodes['T'].x-14,nodes['T'].y+16,'T',19,red)
        return canvas

    image = Image.new('RGB',(2460,1952),paper)
    letter(image,30,44,'FLINT COUNTY    /    HIDDEN BASIN      +      DESIGN STUDY',25,red)
    letter(image,30,113,'One lane, six stops and a way home',53)
    letter(image,2430,50,'PLAN VIEW     /     NORTH UP',22,green,'rm')
    letter(image,2430,107,'Source relief and planted crowns    ·    Local review',24,ink,'rm')
    for i,(case,title) in enumerate([('control','Motor Works  /  C1'),('proposal','Original tie'),
                                     ('revision','Tie moved 39.87 m west')]):
        x=30+i*810
        letter(image,x,202,f'0{i+1}    {title}',29)
        image.paste(panel(case,-7170,-5950,.5,960),(x,243))
        letter(image,x,1251,'BOATHOUSE LANE    /    APPROACH DETAIL',21,green)
        image.paste(panel(case,-6270,-6800,2.,565),(x,1290))
    for x,c,text in [(31,ink,'C1 road'),(270,red,'Shared lane'),(586,'#765336','Private access / carry'),
                     (1050,'#539898','Channels'),(1340,'#517d50','Tree crowns')]:
        ImageDraw.Draw(image).rectangle((x,1901,x+46,1910),fill=c)
        letter(image,x+64,1904,text,23)
    letter(image,2428,1905,'0 to 1,560 m across each full view    /    390 m across each detail',20,ink,'rm')
    image.save(output/'Boathouse.png')
    image.resize((1230,976),Image.Resampling.LANCZOS).save(output/'Preview.png')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package',type=Path)
    parser.add_argument('control',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--variant',type=Path,action='append',default=[])
    args = parser.parse_args()
    placed = report(args.package,args.control,args.output,args.variant)
    overhead(args.package,args.control,args.output,placed)
