"""Read the serialized graph independently and test the exact renderer chords."""
import argparse
import json
from collections import defaultdict
from pathlib import Path
import zlib
import numpy as np
import shapely as sh
from scipy.spatial import cKDTree
from living_power import World, crc, lc

def require(test,why):
    if not test:
        raise ValueError(why)

def decode(raw,county):
    header,data=raw.split(b'\n',1)
    mark,bake,signature,n,m=header.split()
    require(mark==b'POWER01' and int(bake)==county,'wrong county')
    require(zlib.crc32(data)==int(signature),'invalid payload')
    rows=[r.split() for r in data.decode('ascii').splitlines()]
    require(len(rows)==int(n)+int(m),'record count')
    nodes={v[0]:np.array(v[1:],float) for v in rows[:int(n)]}
    require(len(nodes)==int(n),'duplicate id')
    return nodes,[(a,b,int(t),float(s)) for a,b,t,s in rows[int(n):]]

def trace(nodes,edges,expected):
    links=defaultdict(set)
    served=set()
    for a,b,t,s in edges:
        require(a in nodes and b in nodes and a!=b,'missing anchor')
        require(b not in links[a],'duplicate span')
        require(t in (0,1) and s>0 and nodes[a][0] not in [3,4] and
                (nodes[b][0] in [3,4])==bool(t),'bad endpoints')
        if t:
            require(b not in served and a=='T'+b[1:],'wrong service')
            served.add(b)
        links[a].add(b)
        links[b].add(a)
    feed=[k for k,v in nodes.items() if v[0]==2]
    require(len(feed)==1,'feed count')
    seen=set(feed)
    for u in feed:
        for v in sorted(links[u]-seen):
            feed.append(v)
            seen.add(v)
    require(seen==set(nodes),'disconnected')
    require(len(edges)==len(nodes)-1,'loop')
    require(served==set(expected),'missing service')
    for key,(pole,mast,h,old) in expected.items():
        for label,p,kind in [('T'+key[1:],pole,1 if old else 5),(key,mast,3 if old else 4)]:
            n=nodes[label]
            require(n[0]==kind and n[1]==(int(key[1:]) if old else 0) and
                    np.linalg.norm(n[2:4]-p)<.001,'displaced '+label)
        require(abs(nodes[key][5]-h)<.001,'wrong attachment')

def curves(nodes,edges):
    for a,b,t,sag in edges:
        start,end=nodes[a],nodes[b]
        pair=1 if start[6:]@end[6:]>=0 else -1
        for arm in ([0] if t else [-.46,.46]):
            p=start[2:5]+np.r_[arm*start[6:],8.30 if t else start[5]]
            q=end[2:5]+np.r_[pair*arm*end[6:],end[5]]
            steps=8 if t else 12
            u=np.linspace(0,1,steps+1)
            path=np.linspace(p,q,steps+1)
            path[:,2]-=4*sag*u*(1-u)
            yield (a,b,t),path

def inspect(world,nodes,edges):
    poles={k:v[2:4] for k,v in nodes.items() if v[0] not in [3,4]}
    centers=np.array(list(poles.values()))
    support=[key for key,ok in zip(poles,world.clear(centers)) if not ok]
    print('support',support,flush=True)
    require(cKDTree(centers).query(centers,2)[0][:,1].min()>5,'adjacent poles')
    require(max(abs(world.height([v[2:4] for v in nodes.values()])-[v[4] for v in nodes.values()]))<.01,'pole ground')
    # Map C region.corridor tags the full unsealed earth blend APRON.
    # Test named travel roles and check for a trough across the support.
    surface=defaultdict(list)
    for k,(x,y) in poles.items():
        f,t=world.near((x-.16,y-.16,x+.16,y+.16))
        hits=sh.dwithin(sh.polygons(world.v[f,:2]),sh.Point(x,y),.16)
        for r in np.unique(t[hits,3]):surface[int(r)].append(k)
    require(not any(surface[r] for r in (lc.r.LANE,lc.r.SHOULDER,lc.r.BANK,lc.r.PATCH,lc.r.YARD)),'road contact')
    # A drain bottom lies below both sides. Probe along the road normal.
    normals=centers-world.roadpts[world.roadtree.query(centers)[1]]
    normals/=np.linalg.norm(normals,axis=1)[:,None]
    offsets=np.array([-1.5,-1.,-.5,0.,.5,1.,1.5])
    level=world.height(centers[:,None,:]+normals[:,None,:]*offsets[None,:,None]).reshape(-1,len(offsets))
    depth=np.minimum(level[:,:3].max(axis=1),level[:,4:].max(axis=1))-level[:,3]
    print('troughs',depth.max(),[(k,round(float(z),2)) for k,z in zip(poles,depth) if z>.1][:10],flush=True)
    require(depth.max()<.05,'drain bottom')
    tags,paths=zip(*curves(nodes,edges))
    lines=[sh.LineString(p[:,:2]) for p in paths]
    over=[]
    cross=[]
    def at(i,pt):
        z=paths[i][:,2]
        return np.interp(lines[i].project(pt,normalized=True),np.linspace(0,1,len(z)),z)
    for i,j in zip(*sh.STRtree(lines).query(lines,predicate='intersects')):
        if i>=j or set(tags[i][:2])&set(tags[j][:2]):continue
        hit=lines[i].intersection(lines[j]).centroid
        if abs(at(i,hit)-at(j,hit))<1.:cross.append((tags[i],tags[j]))
    for tag,line in zip(tags,lines):
        if tag[2]:line=line.difference(sh.Point(line.coords[-1]).buffer(1.))
        if world.houses.query(line,predicate='dwithin',distance=.35).size:over.append(tag)
    print('crossings',len(cross),cross[:5],'roofs',over[:6],flush=True)
    # At most half a metre between probes, retaining every ring vertex.
    samples=[]
    for p in paths:
        m=int(np.ceil(np.max(np.linalg.norm(np.diff(p,axis=0),axis=1))*2))
        samples.append(np.vstack([np.linspace(p[:-1],p[1:],m,endpoint=False,axis=1).reshape(-1,3),p[-1]]))
    xyz=np.vstack(samples)
    ix=np.repeat(np.arange(len(tags)),list(map(len,samples)))
    xy=xyz[:,:2]
    gap=xyz[:,2]-world.height(xy)
    road=np.zeros(len(xy),bool)
    for index in world.surface,world.traffic:
        road[index.query(sh.points(xy),predicate='intersects')[0]]=True
    drop=np.array([bool(t) for a,b,t in tags])[ix]
    low=[tags[i] for i in np.unique(ix[gap<np.where(road|~drop,5.5,4.2)])]
    print('height',gap.min(),gap[road].min(),gap[~drop].min(),'low',low[:8],flush=True)
    # Evaluate every tree whose full envelope could overlap a span.
    # Match RoadsideTrees::ClearRadius, including its lower-bound sag and
    # both crossarm offsets. Tree bases use terrain at their own position.
    centers=np.array([(nodes[a][2:4]+nodes[b][2:4])*.5 for a,b,t,s in edges])
    lengths=np.array([np.linalg.norm(nodes[a][2:4]-nodes[b][2:4]) for a,b,t,s in edges])
    candidates=world.trees.query_ball_point(centers,lengths*.5+world.canopy[:,3].max()+1.)
    ids=np.concatenate(candidates).astype(int)
    span=np.repeat(np.arange(len(edges)),list(map(len,candidates)))
    a,b,t,sag=zip(*edges)
    start=np.array([nodes[k] for k in a])
    end=np.array([nodes[k] for k in b])
    vector=end[:,2:4]-start[:,2:4]
    to_tree=world.canopy[ids,:2]-start[span,2:4]
    f=np.clip((vector[span]*to_tree).sum(1)/lengths[span]**2,0,1)
    separation=np.linalg.norm(to_tree-vector[span]*f[:,None],axis=1)
    room=separation-np.where(t,.3,.76)[span]
    near=room<world.canopy[ids,3]
    require(max(world.canopy[ids[near],3],default=0.)<15,'crown outside runtime index')
    trees,lookup=np.unique(ids[near],return_inverse=True)
    peaks=world.height(world.canopy[trees,:2])+world.canopy[trees,2]+.5
    low_bound=np.minimum(start[:,4]+np.where(t,8.3,start[:,5]),end[:,4]+end[:,5])-sag
    overlap=peaks[lookup]>=low_bound[span[near]]
    hit=span[near][overlap]
    crown=[edges[i][:2] for i in np.unique(hit)]
    trunk=[edges[i][:2] for i in np.unique(hit[room[near][overlap]<.80])]
    print('crown before clearance',len(crown),'trees',len(np.unique(ids[near][overlap])),'residual',trunk[:8],flush=True)
    return dict(support=support,cross=cross,roof=over,low=low,crown=crown,trunk=trunk,
                points=len(gap),min_traffic=gap[road].min(),min_drop=gap[drop].min(),min_primary=gap[~drop].min(),
                primary_m=sum(np.linalg.norm(nodes[a][2:4]-nodes[b][2:4]) for a,b,t,s in edges if not t),
                service_m=sum(np.linalg.norm(nodes[a][2:4]-nodes[b][2:4]) for a,b,t,s in edges if t))
def reject(reason,fn,*args):
    try:fn(*args)
    except ValueError as exc:
        if str(exc)==reason:return
        raise
    raise AssertionError('accepted '+reason)

def main(profile,county,out):
    world=World(profile,county)
    world.drops()
    raw=(out/'Power.txt').read_bytes()
    code=crc(county/'County.txt')
    nodes,edges=decode(raw,code)
    expected={'M%d'%lc.key(k):v for k,v in world.equipment.items()}
    trace(nodes,edges,expected)
    reject('wrong county',decode,raw,code^1)
    reject('invalid payload',decode,raw+b' ',code)
    reject('disconnected',trace,nodes,edges[1:],expected)
    reject('duplicate span',trace,nodes,edges+edges[:1],expected)
    reject('missing anchor',trace,nodes,edges+[('missing',edges[0][1],0,1.)],expected)
    stats=inspect(world,nodes,edges)
    (out/'Checks.json').write_text(json.dumps(stats,indent=1))
    require(not any(stats[k] for k in ['low','roof','cross','support','trunk']),'inspect checks')
    print('PASS',len(world.old),'original',len(expected),'total')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ['profile','county','out']:parser.add_argument(key,type=Path)
    main(**vars(parser.parse_args()))
