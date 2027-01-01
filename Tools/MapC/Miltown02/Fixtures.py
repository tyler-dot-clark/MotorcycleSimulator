"""Before and after from the actual two road contact files. No rendered screenshots."""
from Survey import *
def get_sites():
 def p(j,s):return roads[j].point(s)[0]
 return [
 ('N079','Four through arms',[-7090.,62.],17.),
 ('L','Market walk crossing',[-6880.,-36.8],7.5),
 ('M11','Shop approach at the door',[-6847.,-31.],11.),
 ('N011','Skew T at Highway 60',[-6665.,90.],18.),
 ('N094','Two arm bend',[-7220.,1590.],24.),
 ('Grade','Highway grade break',p(75,2400),17.),
 ('N006','Four lane tie',[-4660.,1380.],21.),
 ('F0950','Bent gravel entrance',p(75,1835),20.),
 ('M02','Visitor court',[-6250.,-167.],27.),
 ('W05A','Bridge west joint',p(7,516),10.),
 ('W05B','Bridge east joint',p(7,569),10.),
 ('W16','Highway culvert',p(75,1444),23.),
 ('N005','Highway 60 merge',[-5010.,-160.],25.),
 ('N007','Retained junction',[-4300.,4210.],26.),
 ('N024','Older junction',catalog[19]['line'][0,1:3],22.),
 ('FC74','Unchanged control',catalog[74]['line'][300,1:3],15.)]
def paint_lines(path):
 p=np.fromfile(path/'RoadsPaint.bin',offset=8,dtype='<f4').reshape(-1,13)
 return p[:,:12].astype(float).reshape(-1,4,3),p[:,12]
def scene_data(scene,ts,paint,b,pt,size):
 ix=locations(scene,b)
 vertices=scene.v[scene.faces[ix,:3]];z=vertices[:,:,2].mean(1)
 order=z.argsort()
 p,k=paint
 take=np.all(abs(p[:,0,:2]-pt)<size+1.,axis=1)
 return dict(f=np.round(np.c_[vertices.reshape(-1,9),ts[ix,2],ix][order],4).tolist(),p=np.round(np.c_[p[take].reshape(-1,12),k[take]],4).tolist())
def run():
 olddir=D/'Miltown/Ride/Saved/Expansion03/Profile/Yard'
 old=ground.Surface(olddir)
 tbl=np.memmap(olddir/'FaceInfo.bin',dtype='<u4',mode='r').reshape(-1,4)
 groups=[(i,sh.set_precision(sh.union_all([sh.set_precision(g,.005)for name,mid,g in load_groups()if (1 if name=='curb'else mid)==i]),0))for i in range(1,6)]
 pa,pb=paint_lines(olddir),paint_lines(out)
 result=[];meta=[]
 for name,title,pt,size in get_sites():
  pt=np.array(pt);b=sh.box(*(pt-size),*(pt+size))
  edges=[];clips=[]
  for i,g in groups:
   v=g.intersection(b)
   if not v.is_empty:clips.append((i,v))
   lines=g.boundary.intersection(b)
   for line in sh.get_parts(lines):
    if line.geom_type=='LineString'and not line.is_empty:edges.append(np.round(sh.get_coordinates(line),4).tolist())
  data=[scene_data(*args,b,pt,size)for args in [(old,tbl,pa),(m,t1,pb)]]
  if name.startswith('W05'):
   s=516 if name=='W05A'else 569
   q=np.concatenate([roads[7].point(np.linspace(s-8,s+8,321),k0)for k0 in [-3.45,-1.775,0,1.775,3.45]])
   target=np.ones(len(q),dtype='u4');kind='deck contact'
  else:
   d=np.arange(-size+.037,size,.125)
   q=np.stack(np.meshgrid(d,d),axis=-1).reshape(-1,2)+pt
   if name in ['N007','N024','FC74']:
    kind='unchanged contact';target=tbl[old.query(q*[1,-1],True)[1],2]
   else:
    kind='plan classification';target=np.zeros(len(q),dtype='u4');safe=np.ones(len(q),bool)
    for i,v in clips:
     check=v.boundary.buffer(.015);sh.prepare(check);sh.prepare(v)
     safe &= ~sh.contains_xy(check,*q.T)
     target[sh.contains_xy(v,*q.T)]=i
    q=q[safe];target=target[safe]
  before=tbl[old.query(q*[1,-1],True)[1],2]
  after=t1[tags(q)[1],2]
  n0=int((before!=target).sum());n1=int((after!=target).sum())
  if n1:print(name,'differences',q[after!=target][:4],after[after!=target][:4],target[after!=target][:4],flush=True)
  row=dict(uid=name,title=title,kind=kind,E=pt[0],N=-pt[1],samples=len(q),v5_differences=n0,fitted_differences=n1)
  meta.append(row)
  result.append(dict(**row,center=pt.tolist(),size=size,edges=edges,scene=data))
  print(name,len(q),n0,n1,flush=True)
 save('Fixtures.csv',meta)
 if Path('Inspect.html').exists():
  html=Path('Inspect.html').read_text(encoding='utf8').replace('/*FIXTURES*/',json.dumps(result,separators=(',',':')))
  Path('Review.html').write_text(html,encoding='utf8')
 assert meta[0]['v5_differences']>0 and meta[1]['v5_differences']>0
 assert not sum(a['fitted_differences']for a in meta)
if __name__=='__main__':run()
