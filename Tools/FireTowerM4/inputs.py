"""County ENH in metres. Never open a designer file for writing."""
import hashlib
import json
import re
import sqlite3
import struct
import numpy as np
import shapely as sh
import shapely.ops


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read_line(path):
    require(path.is_file(), 'Missing saved GeoPackage. Save the layer and check --line.')
    with sqlite3.connect(path.resolve().as_uri()+'?mode=ro',uri=True) as db:
        db.row_factory = sqlite3.Row
        db.execute('PRAGMA query_only=1')
        db.execute('BEGIN')
        def rows(layer, kind='LINESTRING', z=False):
            meta = db.execute('SELECT * FROM gpkg_geometry_columns WHERE table_name=?',(layer,)).fetchone()
            require(meta and meta['column_name']=='geom' and meta['geometry_type_name']==kind
                    and meta['z']==int(z) and meta['m']==0 and meta['srs_id']==100000,
                    f'Expected {layer} {kind} in local metre grid 100000. Export the original layer schema.')
            for row in db.execute(f'SELECT * FROM "{layer}" ORDER BY fid'):
                b = row['geom']
                require(b and b[:3]==b'GP\x00' and (b[3] & 0xf0)==0 and
                        struct.unpack_from('<i' if b[3]&1 else '>i', b,4)[0]==100000,
                        f'Invalid geometry header in {layer}. Save a nonempty local geometry.')
                index = (b[3] >> 1) & 7
                require(index<=4, 'Unsupported GeoPackage envelope. Re-export standard geometry.')
                g = sh.from_wkb(b[8+(0,32,48,48,64)[index]:])
                require(g.geom_type.upper()==kind and not g.is_empty and g.has_z==z and
                        not getattr(g,'has_m',False) and np.isfinite(np.asarray(g.coords)).all(),
                        f'Unsupported {layer} geometry. Save a finite single-part {kind}.')
                yield g, dict(row)
        spurs, parents = list(rows('spur')), list(rows('locked_qt',z=True))
        require(len(spurs)==len(parents)==1, 'Save exactly one editable spur and one locked parent.')
        line, attrs = spurs[0]
        qt, ref = parents[0]
        keys = ('road_id','parent_id','junction_id','preset')
        require(all(re.fullmatch(r'[\w.-]{1,64}',attrs[k] or '') for k in keys)
                and attrs['parent_id']==ref['road_id'] and attrs['road_id']!=attrs['parent_id'],
                'Check road, parent, junction and class IDs against the locked road.')
        water = [g for g,_ in rows('stream')]
        return line, qt, {k:attrs[k] for k in keys}|{'name':attrs['name'] or attrs['road_id']}, water


class Ground:
    def __init__(self,path):
        d = json.loads(path.read_text(encoding='utf-8-sig'))
        require(d['storage']=='little endian float32, row-major, one band, no header' and
                d['coordinates']=='Flint County local grid. East, north, elevation in metres.',
                'Unsupported terrain. Export local centre samples as little endian float32.')
        self.origin = np.array([d['first_sample_east_m'],d['first_sample_north_m']],float)
        self.step = np.array([d['east_step_m'],d['north_step_m']],float)
        require(self.step[0]>0>self.step[1] and np.isfinite([self.step,self.origin]).all(),
                'Use an east-positive, north-up raster.')
        self.path = path.with_name(d['file'])
        self.data = np.fromfile(self.path,dtype='<f4').reshape(d['rows'],d['columns'])
        self.data[self.data==d['no_data']] = np.nan

    def __call__(self,xy):
        xy = np.asarray(xy)
        uv = (xy-self.origin)/self.step
        limit = np.array(self.data.shape[::-1])-1
        mask = np.all((uv>=0)&(uv<=limit),axis=-1)
        i = np.clip(np.floor(uv).astype(int),0,limit-1)
        x,y = i[...,0],i[...,1]
        a,b = (uv-i)[...,0],(uv-i)[...,1]
        h = (1-b)*((1-a)*self.data[y,x]+a*self.data[y,x+1])+b*((1-a)*self.data[y+1,x]+a*self.data[y+1,x+1])
        bad = ~(mask & np.isfinite(h))
        if np.any(bad):
            e,n = xy.reshape(-1,2)[np.argmax(bad)]
            raise ValueError(f'Missing terrain elevation or coverage at E {e:.2f} N {n:.2f} m. Restore the DEM including shoulders and blend.')
        return h


def unit(v):
    return v / np.linalg.norm(v,axis=-1,keepdims=True)


def survey(line,qt,p):
    v = np.asarray(line.coords)
    lengths = np.linalg.norm(np.diff(v,axis=0),axis=1)
    stations = np.r_[0., lengths.cumsum()]
    require(np.min(lengths)>.01, 'Coincident vertices. Remove the duplicate near station %.2f m.' % stations[lengths.argmin()])
    require(3*p['turn_radius_m']+p['apron_m']+20 < line.length <= p['max_length_m'],
            'Length outside preset. Check local metre units and allow room for a turnaround.')
    require(line.is_simple, f'Self-intersection in E/N bounds {line.bounds}. Remove the crossing.')
    start = sh.Point(v[0])
    require(start.distance(qt)<.001, f'Attachment at station 0 m misses parent by {start.distance(qt):.3f} m. Snap the first vertex to QT or reverse the line.')
    require(sh.ops.substring(line,.1,line.length).distance(qt)>.02, 'Another QT crossing. Keep one attachment and clear the parent.')
    t = unit(np.diff(v,axis=0))
    turn = np.arctan2(t[:-1,0]*t[1:,1]-t[:-1,1]*t[1:,0],(t[1:]*t[:-1]).sum(axis=1))
    radius = (lengths[:-1]+lengths[1:])/(4*np.maximum(np.abs(np.sin(turn*.5)),1.e-12))
    require(len(radius)>0 or len(v)==2, 'Invalid centerline. Draw at least one segment.')
    bend = None
    if len(radius):
        j = int(radius.argmin())
        if abs(turn[j])>1.e-9:
            bend = dict(radius_m=float(radius[j]),station_m=float(stations[j+1]))
            require(radius[j]>=p['min_radius_m'],f'Bend at station {stations[j+1]:.2f} m has radius {radius[j]:.2f} m. Open the bend to at least {p["min_radius_m"]} m.')
        require(np.max(abs(turn))<np.radians(30),f'Abrupt bend at station {stations[np.argmax(abs(turn))+1]:.2f} m. Resample the curve more densely.')
    ss = np.linspace(0,line.length,int(np.ceil(line.length/p['section_spacing_m']))+1)
    def centers(s):
        return np.column_stack([np.interp(s,stations,c) for c in v.T])
    normals = np.column_stack((-t[:,1],t[:,0]))
    # Bisect the tangent at each saved knot. Interpolate directions, never XY.
    left = np.vstack([normals[0],unit(normals[:-1]+normals[1:]),normals[-1]])
    def axis(s):
        return unit(np.column_stack([np.interp(s,stations,c) for c in left.T]))
    cuts = []
    for i,(a,b) in enumerate(zip(v[:-1],v[1:])):
        if (a[1]<0) != (b[1]<0):
            cuts.append(float(stations[i]+lengths[i]*a[1]/(a[1]-b[1])))
    return ss,stations,centers,axis,cuts,bend
