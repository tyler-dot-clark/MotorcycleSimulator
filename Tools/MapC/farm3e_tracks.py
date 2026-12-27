"""Sample real triangles along both tracks of every current road and spur.
Offline check. This never stages a pawn or writes to an authored file.
"""
import json
from collections import defaultdict
import numpy as np
from farm3e_verify import mesh, ROOT, OUT


def run():
    axis,points,faces,tags=mesh()
    # A uniform XY lookup for all lane, terminal and intersection triangles.
    buckets=defaultdict(list)
    tri=points[faces[:,:3]]
    lo=np.floor(tri[:,:,:2].min(axis=1)/6).astype(int)
    hi=np.floor(tri[:,:,:2].max(axis=1)/6).astype(int)
    for i in np.flatnonzero(np.isin(tags[:,3],[1,5,6])):
        for a in range(lo[i,0],hi[i,0]+1):
            for b in range(lo[i,1],hi[i,1]+1):
                buckets[a,b].append(i)
    results={}
    for row in (ROOT/'Roads.txt').read_text().splitlines():
        fields=row.split(maxsplit=7)
        rid,index,count=map(int,fields[:3])
        path=axis[index:index+count]
        missing=[]
        samples=0
        active=set()
        # Test each complete metre of alignment up to both authored nodes.
        # At an open stub the surveyed axis can extend beyond its end cap.
        top=0.
        for station in np.arange(1.,float(fields[5]),1.):
            x,y,z,tx,ty=[np.interp(station+path[0,0],path[:,0],path[:,j]) for j in range(1,6)]
            for shift in (-.65,0.,.65):
                p,q=x-ty*shift,y+tx*shift
                bucket=buckets[int(p//6),int(q//6)]
                samples+=1
                if not bucket:
                    missing.append((station,shift))
                    continue
                a,b,c=tri[bucket].transpose(1,2,0)
                u,v=b-a,c-a
                d=u[0]*v[1]-v[0]*u[1]
                r=((p-a[0])*v[1]-(q-a[1])*v[0])/d
                t=((q-a[1])*u[0]-(p-a[0])*u[1])/d
                k=np.flatnonzero((r>=-1e-6)&(t>=-1e-6)&(r+t<=1.000001))
                if not len(k):
                    missing.append((station,shift))
                    continue
                j=k[0]
                face=bucket[j]
                active.add(int(faces[face,3]))
                top=max(top,abs(z-(a[2,j]+r[j]*u[2,j]+t[j]*v[2,j])))
        results[rid]=dict(name=fields[-1],samples=samples,kinds=sorted(active),
                          max_axis_difference_m=round(float(top),4),misses=missing)
        print(rid, samples, len(missing),sorted(active),round(top,3))
    assert len(results)==13
    (OUT/'Tracks.json').write_text(json.dumps(results,indent=1),encoding='utf-8')
    assert all(not rec['misses'] for rec in results.values())


if __name__=="__main__":
    run()
