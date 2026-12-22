"""Quantitative checks and explicitly provisional roadside decisions."""
import numpy as np
import shapely as sh
from shapely.ops import substring
from scipy.ndimage import gaussian_filter1d
from inputs import require
from corridor import intervals


def protection(co, parent, water, report):
    p = co.p
    tie = sh.Point(co.center[0])
    envelope = tie.buffer(p['envelope_radius_m'],quad_segs=256)
    free = co.footprint.difference(envelope)
    require(co.footprint.difference(co.new).difference(envelope).area < 1e-6,
            'Station 0 tie extends beyond junction envelope. Review the apron and verge width.')
    min_gap = free.distance(parent.line)
    gap = co.new.distance(parent.line)
    require(min_gap>5.35 and gap>5.35,
            f'QT footprint conflict ({min(min_gap,gap):.2f} m). Move the returning section or review apron angle.')
    protect = dict(qt_outside_disk_m=min_gap, qt_after_apron_m=gap, protected_qt_half_m=5.35,
                   vista_m=co.footprint.distance(parent.vista),
                   stream_m=co.footprint.distance(sh.union_all(water)) if water else None)
    require(protect['vista_m']>0 and (not water or protect['stream_m']>0),
            'Grading overlaps protected water or a view opening. Move the encroaching section.')
    for key in sorted({o['type'] for o in parent.structures}):
        dist,name = min((co.footprint.distance(o['geometry']),o['id']) for o in parent.structures if o['type']==key)
        protect[key]=dict(id=name,clear_m=dist)
        require(dist>0, f'Footprint conflicts with {name}. Shorten the transition or adjust the departure.')
    # Exclude only the local attachment, protecting all other QT bends.
    at = parent.line.project(tie)
    ix = 2*p['envelope_radius_m']
    returns = sh.union_all([substring(parent.line,0,max(0,at-ix)),
                            substring(parent.line,min(at+ix,parent.line.length),parent.line.length)])
    protect['other_qt_m'] = co.footprint.distance(returns)
    require(protect['other_qt_m']>5.35,'A nearby QT return enters the tie. Change the turnoff location.')
    require(parent.at(report['parent_s_m']).shape==(3,), 'Check parent station.')
    report['clearance']=protect
    tangent = parent.tangent[np.argmin(abs(parent.route[:,0]-report['parent_s_m']))]
    report['junction']=dict(radius_m=p['envelope_radius_m'],apron_m=p['apron_m'],
        approach_deg=float(np.degrees(np.arcsin(np.clip(abs(co.axis[0]@tangent),0,1)))))
    surfaces = sh.union_all([poly for poly,prop in co.bands() if prop['role'] in ('turnaround','lane')])
    available = sh.Point(co.center[-1]).distance(surfaces.boundary)
    report['turnaround']=dict(radius_requested_m=p['turn_radius_m'],usable_diameter_m=2*available,
                              end_to_qt_m=sh.Point(co.center[-1]).distance(parent.line),
                              clear_to_qt_m=co.turn.distance(parent.line))
    require(available>=.99*p['turn_radius_m'],f'Turnaround at {co.s[-1]:.1f} m pinched. Lengthen the straight terminal approach.')
    report['turnaround']['pad_grade_pct']=float(100*co.slope[(co.station>co.s[-1]-p['turn_radius_m'])&(co.col<2)].max())
    return envelope


def earth(co,report):
    s = co.s
    report['earthworks']=co.volumes()
    report['earthworks']['beyond_apron']=co.volumes(co.p['apron_m'])
    report['earthworks']['turnaround_zone']=co.volumes(s[-1]-co.p['turn_radius_m']*3)
    report['earthworks']['max_batter_pct']=float(100*np.max(co.slope[co.col>=5]))
    for name,sign in [('cut',-1),('fill',1)]:
        r,c = np.unravel_index(np.argmax(co.delta*sign),co.delta.shape)
        side = 'left' if r<co.n else 'right' if r>=len(co.points)-co.n else 'cap'
        report['earthworks']['max_'+name] = dict(station_m=float(co.row_s[r]),side=side,
            distance_m=float(co.dist[r,c]),en_m=co.points[r,c,:2].tolist(),
            depth_m=float(co.delta[r,c]*sign),existing_h_m=float(co.before[r,c]),
            proposed_h_m=float(co.points[r,c,2]),row=int(r))
    worst = report['grades']['raw']['30m']
    if worst:
        report['steep_zone']=co.volumes(worst['start_m'],worst['end_m'])|worst
        near = round(worst['start_m']/10)*10
        if near+30<=s[-1]:
            report['round_window']=dict(start_m=near,end_m=near+30,
                raw_pct=float(np.diff(np.interp([near,near+30],s,co.raw[:co.n,0]))[0]/.3),
                proposed_pct=float(np.diff(np.interp([near,near+30],s,co.z))[0]/.3),
                **co.volumes(near,near+30))
    edge = []
    for ix in co.ranges.values():
        d = np.diff(co.points[ix,2],axis=0)
        g = d[:,2]/np.linalg.norm(d[:,:2],axis=1)
        edge.append(float(np.max(abs(g))*100))
    report['lane_edge_peak_pct']=max(edge)


def roadside(co,report):
    p = co.p
    s = co.s
    objects = []
    def add(kind,g,**kw):
        position = kw.get('station_m',kw.get('start_m'))
        ident = f"{co.id}-{kind}-{kw['side']}-{position:.3f}"
        require(all(v['id']!=ident for _,v in objects),f'Duplicate {ident}. Check station and side.')
        objects.append((g,dict(id=ident,type=kind,**kw)))
    for side,idx in co.ranges.items():
        side_pts = co.points[idx]
        drop = side_pts[:,3,2]-co.before[idx,-1]
        cut = -np.min(co.delta[idx],axis=1)
        use = (s>=p['apron_m']) & (s<s[-1]-p['turn_radius_m']*2)
        def span(i,j,kind,reason,source='automatic'):
            col = {'wall':5,'rail':3,'drain':4}[kind]
            add(kind,sh.LineString(side_pts[i:j,col]),side=side,start_m=float(s[i]),end_m=float(s[j-1]),
                reason=reason,source=source)
        for kind,v,limit in [('wall',cut,p['wall_cut_m']),('rail',drop,p['rail_drop_m'])]:
            for i,j in intervals((v>=limit)&use):
                if j-i<2: continue
                reason = 'cut at ditch' if kind=='wall' else 'drop from shoulder to natural toe'
                span(i,j,kind,f'Peak {v[i:j].max():.2f} m {reason}, screen {limit:.2f} m')
        for i,j in intervals((co.depth[idx]>.06)&(s>=p['apron_m'])):
            if j-i<2: continue
            span(i,j,'drain','Intercept upslope runoff. Feather out on the fill side.')
            invert = side_pts[:,4,2]
            sample = np.arange(s[i],s[j-1],.5)
            if len(sample)<3: continue
            g = np.gradient(gaussian_filter1d(np.interp(sample,s,invert),2),.5)
            # A sag needs a cross-drain review. A falling invert at either
            # end needs a daylight check. Never claim an unverified outfall.
            sinks = list(sample[1:][(g[:-1]<0)&(g[1:]>=0)])
            if g[0]>0: sinks.append(s[i])
            if g[-1]<0: sinks.append(s[j-1])
            for station in sorted(sinks):
                k = np.argmin(abs(s-station))
                j2 = co.ranges['right' if side=='left' else 'left'][k]
                fall = invert[k]-co.before[j2,-1]
                run = co.dist[idx[k],4]+co.dist[j2,-1]
                low = fall/run*100 >= p['min_ditch_grade_pct']
                ends = [side_pts[k,4],co.points[j2,-1]]
                kind = 'outlet' if low else 'sump'
                if not low:
                    # Search for same-side daylight along the falling verge.
                    for delta in (0.,2.,-2.,4.,-4.,8.,-8.,12.,-12.):
                        toe = side_pts[np.argmin(abs(s-station-delta)),-1]
                        length = np.linalg.norm(toe[:2]-ends[0][:2])
                        if invert[k]-toe[2] >= length*p['min_ditch_grade_pct']/100:
                            fall,run,kind,ends = invert[k]-toe[2],length,'daylight',[ends[0],toe]
                            break
                add(kind,sh.LineString(ends),side=side,station_m=float(s[k]),
                    fall_m=float(fall),potential_pct=float(fall/run*100),
                    reason={'outlet':'Check cross-drain cover and outlet erosion',
                            'daylight':'Shape a shallow runout to this toe. Verify erosion protection.',
                            'sump':'Insufficient fall. Move the outlet.'}[kind])
    for override in p['overrides']:
        if not override['enabled']: continue
        i,j = s.searchsorted([override['start_m'],override['end_m']])
        side,kind = override['side'],override['type']
        require(side in co.ranges and kind in ('wall','rail') and i>=co.apron and
                j>i and override['end_m']<s[-1]-2*p['turn_radius_m'],
                'Invalid roadside override. Use left/right away from the apron and pad.')
        side_pts = co.points[co.ranges[side]]
        objects = [(g,x) for g,x in objects if not (x['side']==side and x['type']==kind and
                   x['start_m']<=s[j] and x['end_m']>=s[i])]
        span(i,j+1,kind,override['id'],'override')
    for plan in p['clearings']:
        if not plan['enabled']: continue
        sign = {'left':1,'right':-1}[plan['side']]
        length,reach = plan['from_end_m'],plan['reach_m']
        require(0<length<s[-1] and 0<reach<100,'Invalid clearing. Check length and reach in metres.')
        use = s>=s[-1]-length
        a,b = co.center[use],co.axis[use]*sign
        add('clearing',sh.Polygon(np.vstack([a,(a+b*reach)[::-1]])).difference(co.footprint),
            side=plan['side'],reason=plan['id'],start_m=float(s[use][0]),end_m=float(s[-1]))
    report['roadside']=[meta for geom,meta in objects]
    return objects


def interpolator(co):
    from matplotlib.tri import Triangulation,LinearTriInterpolator
    ids,tr = np.unique(co.tri,return_inverse=True)
    verts = co.vertices[ids]
    mesh = Triangulation(*verts[:,:2].T,triangles=tr.reshape(-1,3))
    return LinearTriInterpolator(mesh,verts[:,2])


def sight(co,parent,interp,report):
    # A visible point on the approach, observed from the actual return path.
    # Only terrain is known continuously. Check solid proxy intersections too.
    def visible(eyes,target):
        dx = target-eyes
        count = int(np.ceil(np.linalg.norm(dx[:,:2],axis=1).max()*2))
        t = np.linspace(0,1,max(3,count+1))
        rays = eyes[:,None,:]+dx[:,None,:]*t[None,:,None]
        xy = rays[:,:,:2]
        surface = interp(*np.moveaxis(xy,-1,0)).filled(np.nan)
        empty = np.isnan(surface)
        surface[empty] = parent.sample(xy[empty],strict=False)[0]
        clear = (rays[:,:,2]>surface).all(axis=1)
        for ob in parent.structures:
            clear &= ~sh.intersects(ob['geometry'],sh.linestrings(xy))
        return clear
    ps = report['parent_s_m']
    target = parent.at(ps)+[0,0,.15]
    start = np.arange(co.s[-1],0.,-1.)
    c = np.column_stack([np.interp(start,co.s,col) for col in (*co.center.T,co.z)])
    a = co.axis[co.s.searchsorted(start)]
    toward = target[:2]-c[:,:2]
    cone = ((a[:,0]*toward[:,1]-a[:,1]*toward[:,0])>=np.linalg.norm(toward,axis=1)*np.cos(np.pi/4))
    test = np.flatnonzero(cone)
    ok = np.zeros(len(start),bool)
    # Batch to bound memory on longer sketches. A 90 degree helmet view.
    for i in range(0,len(test),24):
        r = test[i:i+24]
        ok[r]=visible(c[r]+[0,0,1.45],target)
        if ok.any(): break
    require(ok.any(),'No visible attachment in returning helmet view. Revisit departure angle.')
    j = int(np.argmax(ok))
    views = []
    station = report['junction']['apron_m']
    stop = np.array([np.interp(station,co.s,col) for col in (*co.center.T,co.z)])+[0,0,1.45]
    look = co.p['sight_m']
    require(ps>look and ps+look<parent.route[-1,0], 'Insufficient QT approach length. Move junction away from end.')
    for sign in [-1,1]:
        vehicle = parent.at(ps+sign*look)+[0,0,1.]
        views.append(dict(qt_station_m=float(ps+sign*look),clear=bool(visible(stop[None,:],vehicle)[0])))
    report['sight'] = dict(return_start_m=float(start[j]),return_travel_m=float(co.s[-1]-start[j]),
                           eye_m=1.45,target_m=.15,step_m=1.,qt_approaches=views)
    # A rider may glimpse a different length of the climb before the junction.
    # Screen one-metre return stations against five-metre parent stations.
    candidates = np.arange(0.,parent.route[-1,0],5.)
    targets = parent.at(candidates)+[0.,0.,.15]
    for i in range(j+1):
        vec = targets[:,:2]-c[i,:2]
        length = np.linalg.norm(vec,axis=1)
        front = a[i,0]*vec[:,1]-a[i,1]*vec[:,0]
        found = np.flatnonzero((length<=400.)&(front>=length*np.cos(np.pi/4)))
        if not len(found): continue
        order = found[np.argsort(length[found])]
        for chunk in range(0,len(found),16):
            sel = order[chunk:chunk+16]
            sight = visible(np.tile(c[i]+[0,0,1.45],(len(sel),1)),targets[sel])
            if sight.any():
                win = sel[np.argmax(sight)]
                report['sight']['main_road']=dict(station_m=float(start[i]),travel_m=float(co.s[-1]-start[i]),
                    parent_s_m=float(candidates[win]),range_m=float(length[win]),target=targets[win].tolist())
                break
        if 'main_road' in report['sight']: break
    if 'main_road' not in report['sight']:
        report['sight']['main_road']=dict(station_m=float(start[j]),travel_m=float(co.s[-1]-start[j]),
            parent_s_m=ps,range_m=float(np.linalg.norm(toward[j])),target=target.tolist())
    first = report['sight']['main_road']
    return [(sh.LineString([c[j]+[0,0,1.45],target]),dict(id='junction')),
            (sh.LineString([c[round(first['travel_m'])]+[0,0,1.45],first['target']]),dict(id='first_qt'))]
