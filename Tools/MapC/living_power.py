"""Generate a local POWER01 sidecar from an approved Roads / Living County pair.
QGIS Python. Coordinates are east, south and up in metres, including file I/O.
"""
from pathlib import Path
import argparse
from collections import Counter, defaultdict
import json
import zlib
import numpy as np
from scipy.spatial import cKDTree
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import dijkstra
import shapely as sh

import living_county as lc
from living_county import drives, check_region
from region import check
import power_sites

def crc(p):
    return zlib.crc32(p.read_bytes())

def unit(d):
    return d / np.maximum(np.linalg.norm(d,axis=-1,keepdims=True),1.e-9)

def left(d):
    return np.stack([-d[...,1],d[...,0]],axis=-1)

def position(axis,s):
    return sh.get_coordinates(sh.line_interpolate_point(axis,np.clip(s,0,axis.length)))

def inventory(yard,county):
    lines=(county/'County.txt').read_text().splitlines()
    check([x.split()[0] for x in lines]==['Surface.bin','Parish.txt','Roads01.txt','Parts.bin','Drive.bin','Rows.bin','Cover.bin'],'county manifest')
    for i,row in enumerate(lines):
        name,value=row.split()
        check(crc((yard if i<3 else county)/name)==int(value),'stale '+name)
    data=json.loads((county/'Coverage.json').read_text())
    parts=np.fromfile(county/'Parts.bin','<f4').reshape(-1,8).astype(float)
    sites={}
    for a in data['homes']:
        reason='deliberate omission' if lc.key(a['id'])%5==2 else 'no safe tap'
        sites[a['id']]=dict(road=a.get('road',0),station=a.get('station',0),mast=None,
                            reason=reason if a['status']=='open' else a['status'])
    for a in power_sites.destinations(yard):
        sites[a['id']]=dict(road=a['road'],station=a['station'],mast=None,reason=a['reason'],anchor=a['anchor'].tolist())
    for i in (1,2):
        sites.setdefault('historic-'+str(i),dict(road=202,station=0,mast=None,reason='historic'))
    names={lc.key(k):k for k in sites}
    old={}
    for _,seed,x,y,dx,dy,width,_ in parts[parts[:,0]==10]:
        uid=names[int(seed)]
        check(uid not in old,'duplicate transformer')
        old[uid]=(np.array([x,y]),np.array([x+dx*width,y+dy*width]))
    return data,parts,sites,old

def block(center,d,w,depth):
    return sh.Polygon([center+d*x*depth*.5+left(d)*y*w*.5 for x,y in [(-1,-1),(-1,1),(1,1),(1,-1)]])

class World:
    def __init__(self,profile,county):
        y=self.y=profile/'Yard'
        self.county=county
        a,p,self.sites,self.old=inventory(y,county)
        self.roads,self.v,self.near=drives.terrain(y)
        self.width=drives.turnout_profile(y)
        self.parts=p
        self.parents=json.loads((y/'ExpansionMapping.json').read_text())['roads']
        self.by_slot={r['slot']:r for r in self.parents.values()}
        self.ends={int(k):set(map(int,[i,j])) for k,i,j,*_ in drives.old.rows(y,'Ends')}
        self.roadpts=np.concatenate([position(axis,np.arange(0,axis.length,.75)) for axis in self.roads.values()])
        self.roadtree=cKDTree(self.roadpts)
        self.surface=sh.STRtree([axis.buffer(self.width[k]+1.8) for k,axis in self.roads.items()])
        self.obstacles=drives.restrictions(y)
        self.paths=[]
        for site in a['homes']+a['fields']:
            if site['status']=='open':
                self.paths.append(sh.LineString(np.array(site['path'])[:,:2]).buffer(site['width']*.5+1.25))
        self.roofs=[block(v[2:4],v[4:6],v[6],v[7]) for v in p if v[0] in (0,1,2)]
        self.roofs.extend(power_sites.roofs(y))
        self.extra=power_sites.exclusions(y)
        self.houses=sh.STRtree(self.roofs)
        self.traffic=sh.STRtree(self.paths)
        self.paths.extend(sh.Point(*v[2:4]).buffer(2.5) for v in p if v[0] in (3,4,5,6,9))
        self.obstacles.extend(self.paths+self.extra+[g.buffer(2) for g in self.roofs])
        for k,s,end in self.bridges():
            self.obstacles.append(sh.LineString(position(self.roads[k],np.linspace(s-5,end+5,15))).buffer(18))
        self.protected=sh.STRtree(self.obstacles)
        woods=np.fromfile(y/'Woods.bin',lc.r.woods.ROW,offset=12)
        t=woods[woods['height']>=3.5]
        belt=p[p[:,0]==11]
        self.canopy=np.vstack([np.column_stack([t['x'],t['y'],t['height'],t['radius']]),
                               np.column_stack([belt[:,2:4],belt[:,7],belt[:,7]*(.26+.012*(belt[:,1]%9))])])
        self.trees=cKDTree(self.canopy[:,:2])
        # Bound the route penalty from distant oversized proxy trees.
        # Final validation always includes full windbreak and forest extents.
        self.tree_radius=np.minimum(self.canopy[:,3],5.)
        self.fixed=cKDTree(np.array([v[0] for v in self.old.values()]))
        self.feed=next(k for k in self.roads if self.by_slot[k]['parent']=='FC-0004')
        print('inventory',len(self.roads),len(self.old),len(self.canopy),len(belt),'crown radii',np.percentile(self.tree_radius,[10,50,90]),flush=True)

    def bridges(self):
        for line in (self.y/'Bridges.txt').read_text().splitlines():
            if line.startswith('W'):
                yield tuple(map(float,line.split()[1:4]))

    def height(self,xy):
        # Batch queries by tile, preserving exact road/ground triangles.
        xy=np.array(xy).reshape(-1,2)
        out=np.empty(len(xy))
        bins=defaultdict(list)
        for i,q in enumerate(np.floor(xy/96).astype(int)):
            bins[tuple(q)].append(i)
        for ids in bins.values():
            p=xy[ids]
            f,_=self.near((*p.min(axis=0)-.02,*p.max(axis=0)+.02))
            out[ids]=check_region.sample(self.v,f,p)
        return out

    def clear(self,xy):
        q=sh.points(xy)
        take=self.trees.query(xy)[0]>2.6
        for index in self.surface,self.protected:
            take[index.query(q,predicate='intersects')[0]]=False
        return take

    def growth(self,xy):
        d,i=self.trees.query(xy,k=3)
        return np.min(d-self.tree_radius[i],axis=-1)

    def choices(self, corridor=None):
        # Open roads are not permission to run a new feeder over the pass.
        # Keep the authorized service corridor in stored parent metres.
        prior=None
        if corridor:
            prior={v['key']:v for v in json.loads((corridor/'Yard/ExpansionMapping.json').read_text())['roads'].values()}
            check(set(prior)<=set(v['key'] for v in self.by_slot.values()),'Missing legacy power corridor')
        positions=[]; labels=[]; road=[]; station=[]; side=[]; cost=[]
        for k,axis in self.roads.items():
            if self.by_slot[k]['parent']=='FC-0171': continue
            parent=self.by_slot[k]
            if prior is not None and parent['key'] not in prior: continue
            selected=prior[parent['key']] if prior is not None else parent
            lo=selected['parent_begin_m']-parent['parent_begin_m']
            hi=selected['parent_end_m']-parent['parent_begin_m']
            check(selected['parent']==parent['parent'] and lo>=-.001 and
                  selected['parent_end_m']<=parent['parent_end_m']+.001,'Detached corridor')
            s=np.arange(8.+lo,min(hi,axis.length)-4.,9.)
            q=position(axis,s)
            n=left(unit(position(axis,s+1)-position(axis,s-1)))
            for sign in [1,-1]:
                for offset in [3.,5.6,9.]:
                    xy=q+n*(self.width[k]+offset)*sign
                    ok=self.clear(xy)&(self.fixed.query(xy)[0]>6.)
                    for j in np.flatnonzero(ok):
                        station.append(s[j]); road.append(k); side.append(sign)
                        labels.append('P%s_%d_%d_%d'%(parent['parent'],round((s[j]+parent['parent_begin_m'])*100),sign,offset*10))
                        cost.append(abs(offset-4.)*.95)
                        positions.append(xy[j])
        self.xy=np.array(positions)
        self.labels=labels
        self.road=np.array(road)
        self.station=np.array(station)
        self.side=np.array(side)
        self.cost=np.array(cost)
        print('candidates',len(self.xy),flush=True)

    def drops(self):
        taps=[]
        self.equipment={}
        for name,(xy,mast) in sorted(self.old.items()):
            self.equipment[name]=(xy,mast,4.85,True)
            taps.append(sh.LineString([xy,mast]))
            self.sites[name]['reason']='original transformer'
        extra={a['id']:a for a in power_sites.destinations(self.y)}
        for name,record in self.sites.items():
            if name in self.old or record['reason']=='deliberate omission':continue
            k=record['road']
            if k not in self.roads:continue
            axis=self.roads[k]
            s=record['station']
            if name in extra:
                a=extra[name]
                if a['tap'] is None: continue
                options=[(np.array(a['tap']),a['height'])]
            elif record['reason']=='no safe tap':
                home,=self.parts[(self.parts[:,0]==0)&(self.parts[:,1]==lc.key(name))]
                _,_,x,y,dx,dy,w,d=home
                options=[(home[2:4]+home[4:6]*(d*.46+.35)+sign*left(home[4:6])*(w*.45),4.85) for sign in [1,-1]]
            else:continue
            best=None
            for tap,h in options:
                s=axis.project(sh.Point(tap))
                spots=np.arange(max(1,s-44),min(axis.length-1,s+45),2.)
                c=position(axis,spots)
                normal=left(unit(position(axis,spots+1)-position(axis,spots-1)))
                sign=np.sign(((tap-c)*normal).sum(1))
                xy=np.vstack([c+normal*sign[:,None]*(self.width[k]+offset) for offset in [4,6,9,12,15]])
                if name in extra:
                    front=np.asarray(extra[name]['front'])
                    xy=np.vstack([xy,*[tap+front*length+left(front)*along for length in [15,21,27,33,40] for along in range(-21,22,3)]])
                ok=self.clear(xy)
                for idx in np.flatnonzero(ok):
                    q=xy[idx]
                    span=np.linalg.norm(q-tap)
                    if not 11.<span<53.:continue
                    wire=sh.LineString([q,tap])
                    if any(l.distance(wire)<4.5 for l in taps):continue
                    if name in extra and (q-tap)@front<4.:continue
                    if self.houses.query(wire.difference(sh.Point(tap).buffer(1.)).buffer(.35),predicate='intersects').size:continue
                    p=np.linspace(q,tap,24)
                    if self.roadtree.query(p)[0].min()<5.5:continue
                    gap=self.growth(p).min()
                    if gap<-.3:continue
                    cost=abs(span-26)*.23+abs(np.linalg.norm(position(axis,axis.project(sh.Point(q)))[0]-q)-self.width[k]-4.)+5*max(1.-gap,0.)
                    if best is None or cost<best[0]:best=(cost,q,tap,h,wire)
            if best:
                _,q,tap,h,wire=best
                self.equipment[name]=(q,tap,h,False)
                taps.append(wire)
                record['reason']='added connection'
            elif name in extra:record['reason']='no clear roadside tap'
        for name,(q,tap,h,old) in self.equipment.items():
            # Longer riser on a driveway-side eave. Keep the original tap XY.
            approach=sh.LineString([q*.65+tap*.35,tap])
            if any(index.query(approach,predicate='intersects').size for index in (self.traffic,self.surface)):
                self.equipment[name]=(q,tap,max(5.95,h),old)
            rec=self.sites[name]
            rec['mast']='M%d'%lc.key(name)
            if name.startswith('historic'):rec['station']=round(self.roads[rec['road']].project(sh.Point(q)),2)
        print('drops',len(self.equipment),'new',sorted(set(self.equipment)-set(self.old)),flush=True)

    def network(self):
        self.drops()
        # Prefer a consistent offset, with a second choice in constrained woods.
        poles=np.array([a[0] for a in self.equipment.values()])
        # A set-back transformer may need an intermediate along the property's
        # lateral service route rather than a single oversized roadside span.
        for name,(q,*_) in self.equipment.items():
            k=self.sites[name]['road']
            road=self.roads[k]
            foot=position(road,road.project(sh.Point(q)))[0]
            if np.linalg.norm(foot-q)<60:continue
            for m in range(1,round(np.linalg.norm(foot-q)/40)):
                w=q+unit(foot-q)*40*m
                if not self.clear(w[None,:])[0]:continue
                self.xy=np.vstack([self.xy,w])
                self.labels.append('Spur%d_%d'%(lc.key(name),m))
                self.cost=np.r_[self.cost,0.]
                self.road=np.r_[self.road,k]
                self.station=np.r_[self.station,road.project(sh.Point(w))]
                self.side=np.r_[self.side,0]
        closest=cKDTree(poles).query(self.xy)[0]
        rank=self.cost+np.maximum(1.-self.growth(self.xy),0.)*12.
        chosen={}
        for i in np.argsort(rank,kind='stable'):
            if closest[i]>7:chosen.setdefault((self.road[i],self.station[i],self.side[i]),i)
        ids=sorted(chosen.values())
        xy=np.vstack([self.xy[ids],poles])
        self.labels=[self.labels[i] for i in ids]+['T%d'%lc.key(k) for k in self.equipment]
        self.cost=np.r_[self.cost[ids],np.zeros(len(poles))]
        roads=list(self.road[ids]); st=list(self.station[ids]); side=list(self.side[ids])
        for name,q in zip(self.equipment,poles):
            k=self.sites[name]['road']
            axis=self.roads[k]
            s=axis.project(sh.Point(q))
            tangent=position(axis,s+1)[0]-position(axis,s-1)[0]
            roads.append(k);st.append(s);side.append(np.sign(left(tangent)@(q-position(axis,s)[0])))
        self.xy=xy; self.road=np.array(roads);self.station=np.array(st);self.side=np.array(side)
        tree=cKDTree(xy)
        i,j=tree.query_pairs(75.,output_type='ndarray').T
        dist=np.linalg.norm(xy[i]-xy[j],axis=1)
        same=self.road[i]==self.road[j]
        cross=np.array([bool(self.ends[a]&self.ends[b]) for a,b in zip(self.road[i],self.road[j])])
        ok=(dist>10.) & cross & (~same | (abs(self.station[i]-self.station[j])<83.))
        i,j,dist,same=i[ok],j[ok],dist[ok],same[ok]
        x=xy[i];y=xy[j]
        flip=(self.side[i]!=self.side[j])&same
        pts=x[:,None]+(y-x)[:,None]*np.linspace(0,1,24)[None,:,None]
        # Discourage crown envelopes and reject spans through a building.
        # Count only trees tall enough to reach the wire under a typical span.
        d,ti=self.trees.query(pts,k=4)
        gaps=np.where(self.canopy[ti,2]>7.5,d-self.tree_radius[ti],20.).min(axis=2)
        gap=gaps.min(axis=1)
        w=dist+12.+.055*(dist-38.)**2+flip*240.+np.maximum(0.,-gap+1.1)**2*44.+np.maximum(.6-gaps,0.).sum(axis=1)*8.+self.cost[i]+self.cost[j]
        # Preserve lateral space for branches even where a road is heavily wooded.
        close=np.where(self.canopy[ti,2]>6.,d,100.).min(axis=(1,2))
        w[close<2.25]+=2.e4
        bad=self.houses.query(sh.linestrings(np.stack([x,y],axis=1)),predicate='dwithin',distance=1.5)[0]
        w[bad]+=1.e4
        # One-sided line into the district from the active highway closure.
        start=np.where(self.road==self.feed)[0]
        root=min(start,key=lambda i:self.station[i]+rank[ids[i]])
        self.root=root
        edges=np.vstack([i,j])
        graph=csr_matrix((w,edges),shape=(len(xy),len(xy)))
        candidates=sh.STRtree(sh.linestrings(np.stack([x,y],axis=1)))
        # Prevent laterals from cutting across an already committed branch.
        # Reuse a single trunk. Attach each required terminal to the current
        # tree with the cheapest remaining run rather than parallel circuits.
        terminals=list(range(len(ids),len(xy)))
        exit_arm=next(k for k in self.roads if self.by_slot[k]['parent']=='FC-0006')
        terminals.insert(0,max(np.where(self.road==exit_arm)[0],key=lambda a:self.station[a]))
        net={root}; links=[]
        while terminals:
            d,prev,_=dijkstra(graph,directed=False,indices=sorted(net),min_only=True,return_predecessors=True)
            end=terminals[0] if not links else min(terminals,key=lambda a:d[a])
            if not np.isfinite(d[end]):
                raise ValueError('isolated '+str([(self.labels[m],self.road[m],int(self.station[m])) for m in terminals if not np.isfinite(d[m])]))
            path=[]
            while end not in net:
                parent=int(prev[end])
                path.append((parent,end)); end=parent
            for a,b in reversed(path):
                links.append((a,b));net.add(b)
            if path:
                cuts=candidates.query(sh.linestrings(xy[np.asarray(path)]),predicate="crosses")[1]
                w[cuts]=np.inf
                graph=csr_matrix((w,edges),shape=(len(xy),len(xy)))
            terminals=[m for m in terminals if m not in net]
        self.links=links
        used=sorted(net)
        print(len(used),'poles',Counter(int(self.road[i]) for i in used),'min distance',cKDTree(xy[used]).query(xy[used],2)[0][:,1].min(),flush=True)
        self.build(used,links)

    def build(self,used,links):
        xy=self.xy
        # Preserve the selected route but step out of the actual drainage
        # trough on the field side. Never move an existing transformer.
        support=[i for i in used if self.labels[i].startswith('P')]
        origin=xy[support]
        across=unit(origin-self.roadpts[self.roadtree.query(origin)[1]])
        def depth(centers):
            z=self.height(centers[:,None,:]+across[:,None,:]*np.linspace(-1.5,1.5,7)[None,:,None]).reshape(-1,7)
            return np.minimum(z[:,:3].max(axis=1),z[:,4:].max(axis=1))-z[:,3]
        adjacent=defaultdict(list)
        for a,b in links:
            adjacent[a].append(b)
            adjacent[b].append(a)
        floor=depth(origin)
        for delta in [1.6,1.1,-1.,2.6]:
            if floor.max()<=.045:break
            proposed=origin+across*delta
            viable=(floor>.045)&self.clear(proposed)&(depth(proposed)<.035)
            for index in np.flatnonzero(viable):
                i=support[index]
                if min(np.linalg.norm(xy[j]-proposed[index]) for j in adjacent[i])<7.:continue
                run=np.linspace(proposed[index],xy[adjacent[i]],100)
                gap,n=self.trees.query(run,k=3)
                if ((gap<1.75)&(self.canopy[n,2]>6.)).any():continue
                xy[i]=proposed[index]
                floor[index]=0.
        print('drainage',np.round(floor.max(),3),flush=True)
        axis=self.roads[self.feed]
        root_s=self.station[self.root]
        start=max(0.,root_s-8.) if 78 in self.roads else 0.
        outward=unit(position(axis,start)[0]-position(axis,start+20.)[0])
        heading=defaultdict(list)
        self.nodes={}
        self.edges=[]
        self.meta={}
        def add(a,b,drop=0):
            length=np.linalg.norm(self.nodes[a][2:4]-self.nodes[b][2:4])
            self.edges.append((a,b,drop,round(length*(.01725 if drop else .020),6)))
        for a,b in links:
            direction=unit(xy[b]-xy[a])
            heading[a].append(direction)
            heading[b].append(direction)
        taps=list(self.equipment.values())
        ordered=np.vstack([xy[used],[t[1] for t in taps]])
        heights=self.height(ordered)
        for i,z in zip(used,heights):
            dirs=np.asarray(heading[i])
            # Principal through direction keeps a branch from turning the arm.
            line=np.linalg.eigh(dirs.T@dirs)[1][:,1]
            name=self.labels[i]
            self.nodes[name]=np.array([0,0,*xy[i],z,10.7,*left(line)])
            self.meta[name]=[int(self.road[i]),round(self.station[i],2)]
        for a,b in links:add(self.labels[a],self.labels[b])
        prior=self.labels[self.root]
        for i in range(1,4):
            q=xy[self.root]+outward*44*i
            if 78 in self.roads:
                # Former off-district supports now run beside a full highway.
                # Fit each support to the moving verge and avoid its trough.
                s=root_s-44*i
                check(s>1.,'Feed extends beyond opened highway')
                along=unit(position(axis,s+1.)[0]-position(axis,s-1.)[0])
                outward=-along
                normal=left(along)*self.side[self.root]
                options=position(axis,s)+normal*(self.width[self.feed]+np.array([3.,4.6,5.6,7.,9.]))[:,None]
                pts=options[:,None,:]+normal*np.linspace(-1.5,1.5,7)[None,:,None]
                levels=self.height(pts).reshape(-1,7)
                trough=np.minimum(levels[:,:3].max(1),levels[:,4:].max(1))-levels[:,3]
                fit=np.flatnonzero(self.clear(options)&(trough<.045))
                check(len(fit)>0,'No safe feeder support')
                q=options[fit[0]]
            uid='FEED%d'%i
            z=self.height([q])[0]
            self.nodes[uid]=np.array([2 if i==3 else 0,0,*q,z,10.7,*left(outward)])
            add(uid,prior)
            prior=uid
        for (name,(q,tap,h,old)),z in zip(self.equipment.items(),heights[len(used):]):
            seed=lc.key(name)
            pole='T%d'%seed
            m='M%d'%seed
            self.nodes[pole][:2]=[1 if old else 5,seed if old else 0]
            self.nodes[pole][5]=9.19
            self.nodes[m]=np.array([3 if old else 4,seed if old else 0,*tap,z,h,0.,0.])
            add(pole,m,1)

    def write(self,out):
        payload=[]
        for name,n in self.nodes.items():
            payload.append('%s %d %d '%(name,n[0],n[1])+' '.join('%.8f'%f for f in n[2:]))
        payload.extend('%s %s %d %.6f'%row for row in self.edges)
        raw=('\n'.join(payload)+'\n').encode('ascii')
        header='POWER01 %d %d %d %d\n'%(crc(self.county/'County.txt'),zlib.crc32(raw),len(self.nodes),len(self.edges))
        out.mkdir(parents=True,exist_ok=True)
        (out/'Power.txt').write_bytes(header.encode('ascii')+raw)
        census=Counter(v[0] for v in self.meta.values())
        report=dict(sites=self.sites,poles=self.meta,roads={k:census[k] for k in self.roads})
        (out/'Audit.json').write_text(json.dumps(report,indent=1,sort_keys=True))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ['profile','county','out']:parser.add_argument(key,type=Path)
    parser.add_argument('--corridor',type=Path,help='Prior approved road profile limiting power coverage')
    args=parser.parse_args()
    world=World(args.profile,args.county)
    world.choices(args.corridor)
    world.network()
    world.write(args.out)
