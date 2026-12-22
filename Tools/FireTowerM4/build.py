"""One saved QGIS alignment in, one isolated study directory out."""
import argparse
import csv
import json
from pathlib import Path
import sqlite3
import sys
import tempfile

import numpy as np
import shapely as sh
from osgeo import ogr, osr, gdal

from inputs import digest, read_line, require, survey, Ground
from parent import Parent
from corridor import Corridor, recoverable
import grade
import review


ROOT = Path(__file__).resolve().parent
WKT = 'LOCAL_CS["Flint County local grid",LOCAL_DATUM["Simulator origin",32767],UNIT["metre",1],AXIS["Easting",EAST],AXIS["Northing",NORTH]]'


def write(path,obj):
    path.write_bytes((json.dumps(obj,sort_keys=True,allow_nan=False,indent=2)+'\n').encode())


def layers(out,groups):
    # GeoJSON files are local-grid interchange. Prefer the GeoPackage in GIS
    # so software cannot infer geographic degrees from the extension.
    crs = osr.SpatialReference()
    crs.ImportFromWkt(WKT)
    gdal.SetConfigOption('OGR_CURRENT_DATE','2000-01-01T00:00:00.000Z')
    ds = ogr.GetDriverByName('GPKG').CreateDataSource(str(out/'study.gpkg'))
    for name,features in groups.items():
        if not features:
            continue
        types = {ogr.CreateGeometryFromWkb(g.wkb).GetGeometryType() for g,_ in features}
        layer = ds.CreateLayer(name,crs,next(iter(types)) if len(types)==1 else ogr.wkbUnknown,
                               options=['SPATIAL_INDEX=NO'])
        keys = sorted(set().union(*(v.keys() for g,v in features)))
        for key in keys:
            value = next(v[key] for _,v in features if key in v)
            typ = ogr.OFTInteger if isinstance(value,(bool,int)) else ogr.OFTString if isinstance(value,str) else ogr.OFTReal
            f = ogr.FieldDefn(key,typ)
            if isinstance(value,bool): f.SetSubType(ogr.OFSTBoolean)
            layer.CreateField(f)
        geo = []
        for g,v in features:
            require(g.is_valid and not g.is_empty,f'Invalid {name} output. Check section widths and placement.')
            obj = ogr.Feature(layer.GetLayerDefn())
            obj.SetGeometry(ogr.CreateGeometryFromWkb(g.wkb))
            for key,val in v.items():
                obj.SetField(key,val)
            layer.CreateFeature(obj)
            obj=None
            geo.append(dict(type='Feature',properties=v,geometry=sh.geometry.mapping(g)))
        if name in ('surfaces','centerline'):
            write(out/(name+'.geojson'),dict(type='FeatureCollection',local_grid=WKT,features=geo))
        layer=None
    ds=None


def export_mesh(out,co):
    ids,faces = np.unique(co.tri,return_inverse=True)
    faces = faces.reshape(-1,3)+1
    roles = np.select([co.station<co.p['apron_m'],(co.col<2)&(co.row>=co.n-1)&
                       (co.row<len(co.points)-co.n),co.col<2,co.col==2,co.col<5],
                      ['tie_in','turnaround','lane','shoulder','ditch'],default='transition')
    with (out/'surface.obj').open('w',encoding='utf8',newline='\n') as f:
        f.write('# County E N H metres. Study only. Tie replaces nothing in QT.\n')
        np.savetxt(f,co.vertices[ids],fmt='v %.9f %.9f %.9f')
        for name in sorted(set(roles)):
            f.write('g '+co.id+'_'+name+'\n')
            np.savetxt(f,faces[roles==name],fmt='f %d %d %d')
    return dict(vertices=len(ids),triangles=len(faces))


def raster(out,co,interp,terrain,parent):
    # Before = accepted hillside, after = proposed TIN within the grading limit.
    # Keep a separate original DEM band for comparison.
    margin = np.array([160,64])
    lo = np.maximum(np.floor(co.points[:,:,:2].min((0,1))-margin),
                    [terrain.origin[0],terrain.origin[1]+terrain.step[1]*(len(terrain.data)-1)])
    hi = np.minimum(np.ceil(co.points[:,:,:2].max((0,1))+margin),
                    [terrain.origin[0]+terrain.step[0]*(terrain.data.shape[1]-1),terrain.origin[1]])
    res = max(.5,float(np.ceil(max(hi-lo)/1400)*.5))
    x = np.arange(lo[0],hi[0]+.001,res)
    y = np.arange(hi[1],lo[1]-.001,-res)
    xx,yy = np.meshgrid(x,y)
    xy = np.dstack([xx,yy])
    raw = terrain(xy)
    old,kinds = (np.vstack(rows) for rows in zip(*(parent.sample(t,strict=False)
                 for t in np.array_split(xy,max(1,len(xy)//50)))))
    old = np.where(np.isfinite(old),old,raw)
    z = interp(xx,yy).filled(np.nan)
    new = np.where(np.isfinite(z)&(kinds!=1),z,old)
    ds = gdal.GetDriverByName('GTiff').Create(str(out/'terrain.tif'),len(x),len(y),4,
                                             gdal.GDT_Float32,options=['COMPRESS=DEFLATE'])
    ds.SetProjection(WKT)
    ds.SetGeoTransform((x[0]-res*.5,res,0,y[0]+res*.5,0,-res))
    for i,(name,band) in enumerate([('pre-road',raw),('existing',old),('proposal',new),('fill_minus_cut',new-old)],1):
        b=ds.GetRasterBand(i)
        b.SetDescription(name)
        b.WriteArray(band)
        b=None
    ds=None
    return x,y,old,new


def validate(p,attrs):
    require(p['schema']==1 and attrs['preset']==p['classification'],'Match the saved preset field to a version 1 gravel classification.')
    require(.1<=p['section_spacing_m']<=1 and 2<=p['lane_width_m']<=10
            and .3<=p['shoulder_width_m']<=3 and 0<p['ditch_width_m']<p['blend_min_m']<=p['blend_max_m']
            and 0<=p['ditch_depth_m']<p['ditch_width_m']*.4 and 0<p['crown_pct']<=8
            and p['crown_pct']<=p['shoulder_pct']<15 and p['turn_radius_m']>p['lane_width_m']/2
            and 0<p['sight_m']<=500 and 5.35<p['apron_m']<p['envelope_radius_m']
            and min(p[k] for k in ('max_batter_pct','min_radius_m','max_cut_fill_m','min_ditch_grade_pct',
                                   'wall_cut_m','rail_drop_m'))>0, 'Check gravel width, grading and drainage limits.')
    require(set(p['grade'])==set(grade.DEFAULTS),'Check grade controls against the supplied preset.')


def engineer(args,out,line,locked,attrs,water):
    p=json.loads(args.preset.read_text(encoding='utf-8-sig'))
    validate(p,attrs)
    parent = Parent(args.master,locked.coords)
    require(parent.cut[1]==0., 'Unsupported grid origin. Check the parent adapter.')
    terrain = Ground(args.terrain)
    s,knots,center,axis,cuts,bend = survey(line,parent.line,p)
    xy = center(s)
    raw = terrain(xy)
    ps = float(parent.station(xy[0]))
    tie = parent.at(ps)
    base,k = parent.sample(xy[s<=p['apron_m']+2])
    limit = np.flatnonzero(k!=1)
    require(len(limit)>0,'Departure stays on QT asphalt. Check attachment angle.')
    fixed = base[:limit[0]]
    slope = float(parent.slope(xy[0])@((xy[1]-xy[0])/s[1]))
    z = grade.solve(s,raw,tie[2],slope,p['grade'],fixed=fixed)
    co = Corridor(attrs['road_id'],p,s,z,knots,center,axis,cuts,terrain,parent,s[len(fixed)-1])
    report = dict(schema=1,**attrs,preset_values=p,coordinates='county E N H, metres from parent to endpoint',
                  length_m=line.length,source_vertices=len(knots),parent_s_m=ps,tie_enh_m=tie.tolist(),
                  departure_grade_pct=slope*100,locked_through_m=float(s[len(fixed)-1]),
                  end_en_m=xy[-1].tolist(),end_h_m=float(z[-1]),crossing_m=cuts,
                  crossings=[dict(s_m=t,east_m=float(center([t])[0,0]),remaining_m=line.length-t) for t in cuts],
                  parent=parent.checks,tightest=bend,
                  grades=dict(raw=grade.metrics(s,raw),proposed=grade.metrics(s,z)))
    envelope = review.protection(co,parent,water,report)
    review.earth(co,report)
    objects = review.roadside(co,report)
    interp = review.interpolator(co)
    rays = review.sight(co,parent,interp,report)
    limits = report['earthworks']
    issues = ['Junction apron and shoulder cutback are previews. A shared junction requires separate approval.',
              'Check culvert cover, receiving ground and vegetation in the field of view before runtime use.',
              'Confirm swept turning space and barrier ends on the connected mesh.']
    if limits['max_batter_pct']>p['max_batter_pct']:
        issues.append('Side slope exceeds target. Widen the blend or retain the bank.')
    for key in ('max_fill','max_cut'):
        if limits[key]['depth_m']>p['max_cut_fill_m']:
            issues.append(f'{key} exceeds budget at {limits[key]["station_m"]:.2f} m. Review profile or daylight width.')
    if not all(v['clear'] for v in report['sight']['qt_approaches']):
        issues.append('Approach visibility restricted. Review the tie position or cut back the bank.')
    issues.extend(f'{o["id"]} at {o["station_m"]:.2f} m needs a new outlet.' for _,o in objects if o['type']=='sump')
    report['review']=issues
    report['status']='proposal'
    with (out/'sections.csv').open('w',newline='',encoding='utf8') as f:
        w = csv.writer(f,lineterminator='\n')
        w.writerow(['s','e','n','raw','z','grade_pct','delta_raw_m'])
        w.writerows(np.column_stack((s,xy,raw,z,np.gradient(z,s)*100,z-raw)))
    bands = [(g,v|dict(id=f'{co.id}-{i:02d}')) for i,(g,v) in enumerate(co.bands())]
    markers = dict(turnoff=0.,end=line.length,**{f'boundary{i}':v for i,v in enumerate(cuts)},
                   sight=report['sight']['return_start_m'],first_qt=report['sight']['main_road']['station_m'],
                   cut=limits['max_cut']['station_m'],
                   fill=limits['max_fill']['station_m'])
    if bend: markers['bend']=bend['station_m']
    guides = []
    for name,t in markers.items():
        row = np.argmin(abs(co.s-t))
        if name in ('fill','cut'): row = limits['max_'+name]['row']
        profile = co.points[row]
        if row<co.n: profile = np.vstack((profile[::-1],co.points[-row-1,1:]))
        if row>=len(co.points)-co.n: profile = np.vstack((co.points[-row-1,::-1],profile[1:]))
        guides.append((sh.LineString(profile),dict(name=name,station_m=t)))
    layers(out,dict(centerline=[(sh.LineString(np.column_stack((co.center,co.z))),attrs)],
                    surfaces=bands,sections=guides,roadside=objects,
                    station_markers=[(sh.Point(*center([t])[0],np.interp(t,s,z)),dict(name=name,s_m=t))
                                     for name,t in markers.items()],
                    envelope=[(envelope,dict(id=attrs['junction_id']))],
                    sight=rays,
                    protected=[(v['geometry'],dict(id=v['id'],kind=v['type'])) for v in parent.structures]+
                              [(parent.vista,dict(id='openings',kind='vista'))],
                    locked_parent=[(locked,dict(road_id=attrs['parent_id']))]))
    report['mesh']=export_mesh(out,co)
    scene = raster(out,co,interp,terrain,parent)
    report['terrain_pixel_m']=float(scene[0][1]-scene[0][0])
    write(out/'report.json',report)
    import preview
    preview.render(out,co,parent,scene,objects,report)
    sources = dict(geometry=digest(args.line),terrain_header=digest(args.terrain),terrain=digest(terrain.path),
                   preset=digest(args.preset),parent=parent.checks['manifest_sha256'])
    write(out/'manifest.json',dict(schema=1,road_id=co.id,inputs=sources,
                                  files={f.name:digest(f) for f in out.iterdir() if f.is_file()}))


def main():
    gdal.UseExceptions()
    ogr.UseExceptions()
    ap=argparse.ArgumentParser(description=__doc__)
    for key in ('line','terrain','master','output'):
        ap.add_argument('--'+key,required=True,type=Path)
    ap.add_argument('--preset',default=ROOT/'gravel_local.json',type=Path)
    args=ap.parse_args()
    label=args.line.name
    try:
        out=args.output.resolve()
        require(not out.exists(),'Destination already exists. Choose a new study directory.')
        for source in [args.line.parent,args.terrain.parent,args.master,ROOT]:
            require(not out.is_relative_to(source.resolve()),'Keep output outside the master, source and inputs.')
        line,qt,attrs,water=read_line(args.line)
        label=attrs['road_id']
        out.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=out.parent,prefix='.m4-') as tmp:
            stage=Path(tmp)/'proposal'
            stage.mkdir()
            engineer(args,stage,line,qt,attrs,water)
            stage.rename(out)
        print(label,'ready for alignment review',out/'Review.html')
    except (ValueError,KeyError,TypeError,IndexError,OSError,RuntimeError,sqlite3.Error,sh.errors.GEOSException) as exc:
        sys.exit(f'{label} | {exc}')


if __name__=='__main__':
    main()
