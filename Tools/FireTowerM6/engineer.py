"""WO-01 experiment. Re-solve the whole branch, invalidate just its owner cells."""
from contextlib import closing
from pathlib import Path
from types import SimpleNamespace
import json
import shutil
import sqlite3
import struct
import sys
import tempfile

import numpy as np
from osgeo import gdal, ogr

ROOT=Path(__file__).resolve().parents[2]
M4=ROOT/'Saved/FireTowerM4'
DATA=M4/'Input-20261221-235254/Fire-Tower-M4/Data'
ORIGINAL=DATA/'Gravel.gpkg'
TERRAIN=DATA/'Terrain.json'
PRESET=ROOT/'Tools/FireTowerM4/gravel_local.json'
MASTER=ROOT/'Saved/FireTowerM2/20261221-210533-16680/A'
STUDY=M4/'build-20261222-001516-075-844'
PROOF=M4/'verify-20261222-001719-158-24560/audit.json'
D=ROOT/'Saved/FireTowerM5/Data02'

# M4 and M5 each provide a script named build. Keep the M4 top-level
# import for M4 verify and resolve the M5 audit's same-name dependency once.
sys.path[:0]=[str(ROOT/'Tools/FireTowerM4'),str(ROOT/'Tools')]
import build as civil
from inputs import read_line, require, digest
from FireTowerM4 import verify
from FireTowerM5 import build as join, stage
try:
    sys.modules['build']=join
    from FireTowerM5 import audit as checks
finally:
    sys.modules['build']=civil


def inspect(gpkg):
    gpkg=Path(gpkg)
    line,qt,attrs,streams=read_line(gpkg)
    original,locked,settings,water=read_line(ORIGINAL)
    require(attrs==settings and qt.equals_exact(locked,0) and np.array_equal(qt.coords,locked.coords),
            'Preserve WO-01 identity, preset and locked QT')
    require(len(streams)==len(water) and all(np.array_equal(a.coords,b.coords) for a,b in zip(streams,water)),
            'Stream changed')
    with closing(sqlite3.connect(gpkg.resolve().as_uri()+'?mode=ro',uri=True)) as db:
        require(db.execute('PRAGMA quick_check').fetchone()==('ok',),'Broken GeoPackage')
        db.execute('ATTACH DATABASE ? AS baseline',(ORIGINAL.resolve().as_uri()+'?mode=ro',))
        for table,predicate in [('gpkg_spatial_ref_sys','srs_id=100000'),('grid','1')]:
            sql=f'SELECT * FROM {{}}.{table} WHERE {predicate} ORDER BY 1'
            require(db.execute(sql.format('main')).fetchall()==db.execute(sql.format('baseline')).fetchall(),
                    'Preserve Flint County grid 100000')
        index=db.execute('SELECT minx,miny,maxx,maxy FROM rtree_spur_geom JOIN spur ON id=fid').fetchall()
        require(len(index)==1 and np.allclose(index[0],line.bounds,atol=.001,rtol=0),'Update spur spatial index')
    xy=np.asarray(line.coords)
    old=np.asarray(original.coords)
    require(np.array_equal(xy[[0,-1]],old[[0,-1]]),'Preserve the original attachment and pad centre')
    stations=np.r_[0.,np.linalg.norm(np.diff(xy,axis=0),axis=1).cumsum()]
    cuts=np.flatnonzero((xy[:-1,1]<0)!=(xy[1:,1]<0))
    require(len(cuts)==1 and not ((xy[:-1,1]==0)&(xy[1:,1]==0)).any(),'Expected one SW to NW crossing')
    i=int(cuts[0])
    u=-xy[i,1]/(xy[i+1,1]-xy[i,1])
    return dict(length_m=float(stations[-1]), crossing_m=float(stations[i]+u*(stations[i+1]-stations[i])),
                east_m=float(xy[i,0]+u*(xy[i+1,0]-xy[i,0])),vertices=len(xy),
                changed_points=int(np.any(xy!=old,axis=1).sum()) if len(xy)==len(old) else None)


def dependencies(outline,works,cut,previous):
    """Conservative full-road invalidation. Include the graded footprint, the
    extra area of disturbed parent triangles and the distant opening at the pad.
    The latter two affect planting and roadside artefacts, not just pavement."""
    def envelope(points):
        return np.vstack((points.min(axis=0),points.max(axis=0)))

    def features(blob):
        assert blob[:8]==b'WOWORK05'
        count,=struct.unpack_from('<I',blob,8)
        at=12
        rows=[]
        for _ in range(count):
            _,_,n=struct.unpack_from('<III',blob,at)
            rows.append(np.frombuffer(blob,dtype='<f8',count=3*n,offset=at+12).reshape(n,3)[:,:2])
            at+=12+24*n
        require(at==len(blob),'Invalid working structure bounds')
        return np.vstack(rows) if rows else np.empty((0,2))

    points=[np.array(outline.bounds).reshape(2,2),features(works)]
    if previous:
        # Read prior WO triangles (includes shoulders/drains/cap/bank) in
        # addition to the new civil envelope, never use them as base terrain.
        for i,name in enumerate(join.CELLS):
            path=previous/(name+'.cell')
            if i&1:
                require(digest(path)==digest(D/path.name),'Unexpected modified eastern tile')
                continue
            tri,tags,_=checks.load(previous,i,cut)
            pts=tri[tags[:,3]==2,:,:2].reshape(-1,2)
            require(len(pts)>0,'Missing prior WO ownership in '+name)
            points.append(envelope(pts))
        points.append(features((previous/'works.bin').read_bytes()))
        blob=(previous/'plant.bin').read_bytes()
        n,=struct.unpack_from('<I',blob)
        points.append(envelope(np.frombuffer(blob,'<f8',offset=4).reshape(n*3,3)[:,:2]))
    # The farthest runtime planting rule considers 150 m around the end.
    bounds=envelope(np.vstack(points))+np.array([[-150.],[150.]])
    active=[]
    for i,name in enumerate(join.CELLS):
        x,y=(bounds[0,0]<=cut[0],bounds[0,1]<=cut[1])
        if (bounds[1,0]>=cut[0] if i&1 else x) and (bounds[1,1]>=cut[1] if i&2 else y):
            active.append(name)
    require(active==['NW','SW'],'This M6 comparison supports one western branch crossing only')
    return dict(affected=active,union_local_xy=bounds.tolist(),buffer_m=150.)


def emit(study,output,previous,cut):
    r=join.read(study/'report.json')
    route,wt,wa,foot=join.branch(study,r)
    works=stage.features(study)
    stats=dependencies(foot,works,cut,previous)
    touched=stats['affected'] if previous else list(join.CELLS)
    reused=[]
    if previous:
        for name in join.CELLS:
            if name not in touched:
                reused.append(name+'.cell')
        require(digest(previous/'QT.route')==digest(MASTER/'QT.route'),'Changed prior QT')
        reused.append('QT.route')
        for name in reused:
            shutil.copyfile(previous/name,output/name)
    else:
        shutil.copyfile(MASTER/'QT.route',output/'QT.route')
    # Re-solve the complete grade and all station-dependent ancillary layers.
    # Skipped cells never pass through piece, stitch, clip_north or save.
    mask=join._records((output/'QT.route').read_bytes(),b'QTROUT02',[('<f8',w) for w in (1,6,3,1,1,1)])[-1]
    p=r['preset_values']
    header=struct.pack('<8s5d',b'WOROUT05',r['parent_s_m'],p['apron_m'],p['turn_radius_m'],
                       p['lane_width_m'],p['envelope_radius_m'])
    join.write(output/'WO.route',header,route)
    (output/'works.bin').write_bytes(works)
    cells={name:join.piece(MASTER/(name+'.cell')) for name in touched}
    old_area=sum(float(join.area(t[0]).sum()) for t in cells.values())
    t,a,plants=join.stitch(cells,wt,wa,foot,mask,stats)
    join.write(output/'plant.bin',b'',plants)
    for name in stats['affected']:
        old,tag,basis=cells[name]
        extra,meta,frame=join.clip_north(t,a,cut[1],name=='NW')
        frame['face']+=len(old)
        cells[name]=(np.vstack([old,extra]),np.vstack([tag,meta]),np.r_[basis,frame])
    stats['area_error_m2']=sum(float(join.area(t[0]).sum()) for t in cells.values())-old_area
    require(abs(stats['area_error_m2'])<1e-6,'Joined footprint area mismatch')
    for name,cell in cells.items():
        stats[name]=join.save(output/(name+'.cell'),cell)
    stats['cells_generated']=touched
    return dict(reused=reused,built=[name for name in stage.NAMES if name not in reused],dependencies=stats)


def profile_limits(s,z,locked,vertices,preset):
    """Audit the uniform design intervals, including the first free change
    from the QT tangent. Added section knots are not solver intervals."""
    limits=preset['grade']
    ds=np.diff(s)
    require(np.all(ds>0) and np.isfinite(z).all(),'Invalid station or height')
    grade=100*np.diff(z)/ds
    change=np.diff(grade)/((ds[:-1]+ds[1:])*.5)
    free=s[1:]>locked+1.e-7
    terminal=s[1:]>s[-1]-limits['terminal_length_m']
    require(free.any() and free[1:].any() and terminal.any(),'No free approach')
    def peak(values,mask,station,limit,what):
        ids=np.flatnonzero(mask)
        i=ids[np.argmax(abs(values[ids]))]
        value=float(abs(values[i]))
        require(value<=limit+1.e-6,
                f'{what} {value:.6f} exceeds {limit} at {station[i]:.3f} m')
        return value
    out=dict(grade_pct=peak(grade,free,s[1:],limits['max_grade_pct'],'Grade %'),
             change_pct_per_m=peak(change,free[1:],s[1:-1],limits['max_change_pct_per_m'],'Grade change %/m'),
             terminal_pct=peak(grade,terminal,s[1:],limits['terminal_grade_pct'],'Terminal grade %'))
    # Evaluate saved bends before resampling. Unit direction difference gives
    # 2 sin(turn/2) without the original survey's angle calculation.
    vectors=np.diff(vertices,axis=0)
    lengths=np.linalg.norm(vectors,axis=1)
    require(np.all(lengths>.01),'Invalid horizontal spacing')
    turns=np.linalg.norm(np.diff(vectors/lengths[:,None],axis=0),axis=1)
    bends=np.flatnonzero(turns>1.e-9)
    if len(bends):
        radii=(lengths[bends]+lengths[bends+1])/(2*turns[bends])
        j=radii.argmin()
        out['radius_m']=float(radii[j])
        out['bend_m']=float(lengths.cumsum()[bends[j]])
        require(radii[j]>=preset['min_radius_m'],
                f"Radius {radii[j]:.3f} below {preset['min_radius_m']} at {out['bend_m']:.3f} m")
    return out


def edited_profile(study,source,route,data,cut,report):
    p=join.read(PRESET)
    s,e,n,z=np.loadtxt(study/'sections.csv',delimiter=',',skiprows=1,usecols=(0,1,2,4)).T
    line,locked,_,_=read_line(source)
    # Re-establish the fixed paved prefix without trusting a reported cutoff.
    parent=civil.Parent(MASTER,locked.coords)
    base,kinds=parent.sample(np.column_stack([e,n])[s<=p['apron_m']+2])
    k=int(np.flatnonzero(kinds!=1)[0])
    require(k>=2 and abs(s[k-1]-report['locked_through_m'])<1.e-7 and
            np.max(abs(base[:k]-z[:k]))<1.e-7,'Changed paved prefix')
    out=profile_limits(s,z,s[k-1],np.asarray(line.coords),p)
    error=np.max(abs(route[:,3]+join.ORIGIN[2]-np.interp(route[:,0],s,z)))
    require(error<1.e-6,'Installed WO axis disagrees with edited design')
    out['axis_error_m']=float(error)
    # Test the actual lane edges across both tiles, including moved bends.
    # Preserve the M5 upper edge check without imposing a minimum steepness.
    stations=np.arange(p['apron_m']+.1,s[-1],.1)
    probes={i:checks.Probe(*data[i][:2]) for i in ('SW','NW')}
    edges=[]
    for offset in (-p['lane_width_m']/2+.05,p['lane_width_m']/2-.05):
        xy=checks.at(route,stations,offset)
        h=np.empty_like(stations)
        for name,probe in probes.items():
            mask=(xy[:,1]>=cut[1])==(name=='SW')
            pts,tag,_=probe.sample(xy[mask])
            require(np.all((tag[:,0]==2)&(tag[:,3]==2)),'Lost WO edge support')
            h[mask]=pts[:,2]
        slopes=100*abs(np.diff(h))/np.linalg.norm(np.diff(xy,axis=0),axis=1)
        j=int(slopes.argmax())
        require(slopes[j]<12.,f'Lane edge {slopes[j]:.4f}% at {stations[j]:.2f} m')
        edges.append(dict(offset_m=offset,peak_pct=float(slopes[j]),station_m=float(stations[j])))
    out['edges']=edges
    out['bend_pct']=float(np.diff(np.interp([220.,250.],s,z))[0]/.30)
    return out


def survey_check(output,study,cut,survey,source,peak_pct):
    """Reopen payloads independently, preserve the D contact/grade/tie checks."""
    require(__debug__,'Run without -O to keep geometry assertions enabled')
    require(digest(output/'QT.route')==digest(MASTER/'QT.route'),'QT survey changed')
    data={name:checks.load(output,i,cut) for i,name in enumerate(join.CELLS)}
    report=join.read(study/'report.json')
    raw=(output/'WO.route').read_bytes()
    magic,departure,apron,pad,width,radius,n=struct.unpack_from('<8s5dI',raw)
    require(magic==b'WOROUT05' and abs(departure-1317.851)<.001 and pad==7 and radius==16
            and width==5.2 and apron==6,'WO route parameters changed')
    axis=np.frombuffer(raw,'<f8',offset=52).reshape(n,6)
    design_axis,t,a,_=join.branch(study,report)
    require(np.array_equal(axis,design_axis),'Staged route differs from proposal')
    cross=np.flatnonzero((axis[:-1,2]>=cut[1])&(axis[1:,2]<cut[1]))
    require(len(cross)==1,'Unknown number of tile crossings')
    i=int(cross[0])
    alpha=(cut[1]-axis[i,2])/(axis[i+1,2]-axis[i,2])
    station,x=axis[i,:2]+alpha*(axis[i+1,:2]-axis[i,:2])
    require(abs(station-survey['crossing_m'])<1e-6 and abs(x+join.ORIGIN[0]-survey['east_m'])<1e-6
            and abs(axis[-1,0]-survey['length_m'])<1e-6,'Loaded landmarks disagree with the sketch')
    qt=join._records((MASTER/'QT.route').read_bytes(),b'QTROUT02',[('<f8',w) for w in (1,6,3,1,1,1)])[1]
    # Gather material transitions on an identical E/W scan on both sides
    # of the cut. Each lane edge should move with the submitted alignment.
    xs=np.arange(round(survey['east_m'])-12,round(survey['east_m'])+12,.002)
    witnesses={}
    initial=inspect(ORIGINAL)['east_m']
    for name,dy in [('NW',-.01),('SW',.01)]:
        probe=checks.Probe(*data[name][:2])
        samples=np.r_[xs,survey['east_m'],initial]
        coords=np.column_stack((samples-join.ORIGIN[0], np.full(len(samples),cut[1]+dy)))
        p,tag,_=probe.sample(coords)
        def lane(t):
            return t[0]==2 and tuple(t[3:])==(2,1,1)
        require(lane(tag[-2]),'Edited centre lost its gravel lane')
        if abs(initial-survey['east_m'])>7.:
            require(not lane(tag[-1]) and tag[-1,5]==0,'Old centre still permits recovery')
        fields=tag[:-2,[0,3,4,5]]
        transitions=np.flatnonzero((np.diff(fields,axis=0)!=0).any(axis=1))+1
        witnesses[name]=dict(center_height_m=float(p[-2,2]),previous_role=int(tag[-1,4]),
            previous_permission=bool(tag[-1,5]),
            transitions=[dict(east_m=round(float(xs[j]),3),material=int(fields[j,0]),
                              role=int(fields[j,2]),permission=bool(fields[j,3])) for j in transitions])
    profile=edited_profile(study,source,axis,data,cut,report)
    return dict(profile=profile,topology=checks.topology(np.concatenate([v[0] for v in data.values()])),
                design=checks.design_report(data,t,a,study,expected_peak_pct=peak_pct),
                seam=checks.seam_report(data,cut,axis,checks.Probe(t,a),station),
                roads=checks.road_report(data['SW'],data['NW'],axis,qt,report,MASTER,expected_bend_pct=profile['bend_pct']),
                witnesses=witnesses)


def references():
    """Revalidate reviewed D sources, including all parent hashes."""
    return join.check(SimpleNamespace(study=STUDY,master=MASTER,audit=PROOF,data=DATA,preset=PRESET))


def build(gpkg,output,previous=None):
    gdal.UseExceptions()
    ogr.UseExceptions()
    gpkg,output=Path(gpkg),Path(output)
    previous=Path(previous) if previous else None
    _,master=references()
    cut=np.array(master['cut_xy'])
    output.mkdir(parents=True,exist_ok=True)
    require(not any(output.iterdir()),'Choose an empty staging directory')
    with tempfile.TemporaryDirectory(dir=output.parent,prefix='.civil-') as folder:
        temp=Path(folder)
        # A read-only snapshot keeps M4 validation and generation on one save.
        source=temp/'saved.gpkg'
        shutil.copyfile(gpkg,source)
        survey=inspect(source)
        study=temp/'study'
        study.mkdir()
        args=SimpleNamespace(line=source,terrain=TERRAIN,master=MASTER,preset=PRESET)
        civil.engineer(args,study,*read_line(source))
        reviewed=verify.check_result(study,source,TERRAIN,PRESET)
        r=join.read(study/'report.json')
        require(len(r['review'])==3,'Additional M4 design checks failed: '+' '.join(r['review'][3:]))
        result=emit(study,output,previous,cut)
        try:
            verified=survey_check(output,study,cut,survey,source,reviewed['grades_pct']['proposed']['30m'])
        except AssertionError as err:
            raise ValueError(f'M5 surface verification failed at {err.__traceback__.tb_next.tb_lineno}: {err}') from err
        if not survey['changed_points'] and survey['changed_points'] is not None:
            require(all(digest(output/name)==digest(D/name) for name in stage.NAMES),
                    'Unedited source failed D parity')
        require(digest(source)==digest(gpkg),'Source changed during generation')
        return dict(**survey,**result,audit=verified,proposal=reviewed,
                    roadside=r.get('roadside',{}),tightest=r['tightest'])
