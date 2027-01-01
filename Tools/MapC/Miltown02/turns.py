from plan import *
from Check import tags,t1
from collections import Counter
from scipy.spatial import distance
R=Path('Return')
R.mkdir(exist_ok=True)
def qacsv(file):return list(csv.DictReader(open(GIS/'QA'/file,encoding='utf-8-sig')))
def save(fn,f):
 with open(R/fn,'w',newline='',encoding='utf8')as fp:
  w=csv.DictWriter(fp,fieldnames=list(f[0]))
  w.writeheader();w.writerows(f)
def geo(path,f):
 data=dict(type='FeatureCollection',features=f)
 (R/path).write_text(json.dumps(data,separators=(',',':'),ensure_ascii=False),encoding='utf8')
def feature(p,g):return dict(type='Feature',properties=p,geometry=sh.geometry.mapping(g))
def convert(q):return np.c_[q*[1,-1],tags(q)[0]]
def seg(leg):return int(leg[3:7]),1 if leg[7]=='F'else -1
axis,x,tri=ground.load(out)
catalog={}
for link,ends in zip((out/'Roads.txt').read_text().splitlines(),(out/'Ends.txt').read_text().splitlines()):
 j,start,count,b,e,l,hw,name=link.split(' ',7);i,u,v0,ja,jb=map(int,ends.split())
 assert i==int(j)
 catalog[i]=dict(a=u,b=v0,hw=float(hw),line=axis[int(start):int(start)+int(count)],length=float(l),begin=float(b))
def probe(leg,arriving,trim):
 j,sign=seg(leg);r=catalog[j];useend=(sign>0)==arriving
 a=r['line']
 s=a[-1 if useend else 0,0]+trim*(-1 if useend else 1)
 v=np.array([np.interp(s,a[:,0],c)for c in a.T])
 l=s-r['begin']
 off=5.325 if j in (3,75,4) else .6
 tangent=sign*v[4:]
 return v[1:3]+off*np.array([-tangent[1],tangent[0]]),tangent,a[-1 if useend else 0,1:4]
def fit(incoming,outgoing):
 a,b=seg(incoming)[0],seg(outgoing)[0]
 wide={3,4,75}
 def trim(i,j):return (10. if i==3 else 19.) if {i,j}=={3,7} else 7. if i in wide else 11. if j in wide else 8.
 p,d,center=probe(incoming,True,trim(a,b));q,v,end=probe(outgoing,False,trim(b,a))
 gap=float(length(center-end));assert gap<.1,(incoming,outgoing,gap)
 t=np.linspace(0.,1.,101)[:,None]
 u=1.-t
 if wide.intersection({a,b}):
  h=float(length(q-p))*.43
  xy=p*u**3+3*(p+d*h)*u*u*t+3*(q-v*h)*u*t*t+q*t**3
 else:
  xy=p*u**2+2*center[:2]*u*t+q*t*t
 tangent=unit(np.gradient(xy,axis=0))
 return gap,xy,tangent
def turns():
 routes=[];moves=[];guides=[]
 pathlength=0.
 steps=0
 for p in qacsv('Routes.csv'):
  legs=p['legs'].split()
  node=int(p['start'][1:]);dist=0.
  for leg in legs:
   j,s=seg(leg);g=catalog[j]
   assert j!=98 or p['access']=='work only'
   assert g['a' if s==1 else 'b']==node
   node=g['b' if s==1 else 'a']
   dist+=g['length']
  assert node==int(p['end'][1:])
  assert abs(dist-float(p['metres']))<.01
  routes.append(dict(**p,fitted_m=round(dist,6),delta_m=round(dist-float(p['metres']),6),contiguous=True))
  steps+=len(legs)-1;pathlength+=dist
 save('Routes.csv',routes)
 info={}
 for p in qacsv('Movements.csv'):
  key=(p['incoming'],p['outgoing'])
  if key not in info:
   d,xy,tang=fit(*key)
   pts=np.vstack([xy+ortho(tang)*k for k in (0.,-.48,.48)])
   heights,ix=tags(pts)
   m=t1[ix,2].reshape(-1,len(xy))
   z=heights[:len(xy)]
   grade=np.abs(np.diff(z)/length(np.diff(xy,axis=0)))
   signoff=min(float(length(xy-np.array(f['geometry']['coordinates'][:2])*[1,-1]).min()) for f in controls)
   info[key]=dict(endpoint_error_mm=round(d*1000,3),center_misses=int(np.sum(m[0]==0)),envelope_misses=int(np.sum(m==0)),steepest_pct=round(100*float(grade.max()),3),min_control_axis_m=round(signoff,3),samples=len(pts))
   guides.append(feature(dict(uid='turn-'+key[0]+'-'+key[1],node=p['node'],**info[key]),sh.LineString(np.c_[xy*[1,-1],z])))
  moves.append(dict(**p,**info[key]))
 assert len(moves)==steps==172
 geo('Turns.geojson',guides)
 save('Movements.csv',moves)
 print('routes',len(routes),len(moves),'total m',round(pathlength,3),'unique',len(info))
 print('misses',[(k,v)for k,v in info.items()if v['envelope_misses']][:4])
 print('min post',min((v['min_control_axis_m'],k)for k,v in info.items()))
def checks():
 c=[]
 for j,start,end,width in [(7,513,572,5.1),(75,1432,1455,8.65),(75,2692,2715,8.65),(75,2220,2570,0)]:
  r=roads[j]
  s=np.linspace(start,end,20*(end-start)+1)
  h=r.at(s)[:,3];w=7.1+np.zeros_like(s) if not width else np.full(len(s),width)
  for a in (0,.34,-.34,.63,-.63,.93,-.93):
   xy=r.point(s,a*w)
   z,idx=tags(xy)
   c.append(dict(uid=str(j)+'-'+str(start)+'-'+str(a),road=j,f0=start,f1=end,width_factor=a,step_m=.05,max_step_mm=round(float(abs(np.diff(z)).max())*1000,4),max_shift_m=round(float(abs(z-h).max()),4),ground_misses=int((t1[idx,2]==0).sum())))
 save('CrossingChecks.csv',c)
 print('crossing',[(k,max(p['max_step_mm']for p in c if p['f0']==k),sum(p['ground_misses']for p in c if p['f0']==k))for k in (513,1432,2692,2220)])
 for n in (7,75):
  r=roads[n];a,b=(516,569)if n==7 else(1435,1452)
  span=next(p for p,g in layer('crossings')if p['road_id']==r.p['uid'])
  s=np.linspace(a,b,200)
  z=tags(r.point(s,5.07))[0]
  print(span['uid'],'min margin',min(z)-max(span['inlet_water_z_m'],span['outlet_water_z_m'])-(1.04 if n==7 else .92))
 print('paint',len(np.load('Paint.npy')))
def walk():
 runs=[]
 for p,g in layer('paths'):
  if p['uid'] not in ['V','G','F','E','J','DE','K','L']:continue
  n=math.ceil(g.length/.25)
  pts=sh.get_coordinates(sh.line_interpolate_point(g,np.linspace(0,g.length,n+1)))*[1,-1]
  h,idx=tags(pts);m=t1[idx,2]
  s=np.abs(np.diff(h))*n/g.length
  runs.append(dict(uid=p['uid'],length_m=g.length,max_grade_pct=round(float(s.max())*100,3),center_unpaved=int((m==0).sum()),low=float(h.min()),high=float(h.max()),worst=pts[s.argmax()].tolist()))
 save('Paths.csv',runs)
 print('runs',[(p['uid'],p['max_grade_pct'],p['center_unpaved'])for p in runs])
ctrl=Path('../PM/Controls.geojson')
controls=json.loads((ctrl if ctrl.exists() else Path('Controls.geojson')).read_bytes())['features']
if __name__=='__main__':turns();checks();walk()
