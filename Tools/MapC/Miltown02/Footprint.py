"""Resolve the plan once in Unreal east/south metres. Return planar unambiguous owning masks.
Use the union of the actual approach sections, then close concave returns with a tangent
disk. The size is a function of the approach widths, not the distance to a node."""
from fit import *
from shapely.geometry.polygon import orient
def planar(g):
 if g.is_empty:return sh.Polygon()
 g=sh.force_2d(g)
 if not g.is_valid:g=sh.make_valid(g)
 if g.geom_type in ('Polygon','MultiPolygon'):return g
 return sh.union_all([a for a in sh.get_parts(g) if a.geom_type in ('Polygon','MultiPolygon')])
def clean(g):return sh.set_precision(planar(g),.00001)
def merge(gg):
 return clean(sh.union_all([clean(i) for i in gg]))
def close(g,r):
 return clean(sh.buffer(sh.buffer(g,r,quad_segs=14),-r,quad_segs=14))
def trim(g):
 # Remove repetitions and very short segments from construction joins only.
 return clean(sh.simplify(g,.004))
def emit():
 arms={};pave={};shoulders={};lane={}
 for j,r in roads.items():
  st=r.axis[:,0]
  if j==75:st=st[st<=r.seam+1.1]
  def band(w):
   x=r.point(st,-w);y=r.point(st,w)
   # Leave the last addressable station entirely on the dead-end material.
   if r.b==90:
    tail=.72*r.at(r.L)[0,4:]
    x=np.r_[x,x[-1:]+tail];y=np.r_[y,y[-1:]+tail]
   return clean(sh.Polygon(np.r_[x,y[::-1]]))
  lane[j]=band(r.hw)
  shoulders[j]=band(r.hw+r.margin)
  pave[j]=shoulders[j] if r.shoulder==1 else lane[j]
  for node,sgn in [(r.a,1),(r.b,-1)]:arms.setdefault(node,[]).append(j)
 # Extend an elbow's OUTSIDE along the exposed end face. Fill only the swept sector.
 additional={}
 for node in [5,78,94]:
  js=arms[node]
  if len(js)!=2:continue
  center=nodes[node][0][:2]
  for j in js:
   r=roads[j]
   q=sh.Point(center).buffer(r.hw+(r.margin if r.shoulder==1 else 0.),quad_segs=25)
   # Clip a round cap to the backward half of its own section.
   if node==5 and j==3:
    # The wider approach needs a continuous shoulder return into the narrower leg.
    # Contract the outside through a curved flare in the junction proper.
    pass
   additional.setdefault(node,[]).append(q)
 junctions={}
 for node,js in arms.items():
  if len(js)<2:continue
  radius=min(3.65,.66*min(roads[i].hw for i in js))
  if node==5:radius=5.
  p=nodes[node][0][:2]
  clip=sh.box(*(p-19.),*(p+19.))
  original=merge([pave[j].intersection(clip)for j in js]+additional.get(node,[]))
  # Tube on a stop approach can overlap a narrower through lane. Clip to outer
  # travel by construction and retain every original approach edge outside its fillet.
  extra=close(original,radius).intersection(sh.box(*(p-13.),*(p+13.)))
  junctions[node]=merge([extra]+additional.get(node,[]))
 # The W05 crossing has separate surfaces. End planes are exact surveyed deck ends.
 r=roads[7];st=np.arange(516.,570.)
 deck=sh.Polygon(np.r_[r.point(st,-6.0),r.point(st,6.0)[::-1]])
 raw=merge([*pave.values(),*junctions.values()])
 raw=trim(raw.difference(deck))
 side=merge(shoulders.values())
 walks=[];pads=[];drives=[];paths=[]
 for p,g in zip(plans,shapes):
  if p['material']=='grass':continue
  uid=p['uid']
  if p['kind']=='walk' and p['material']=='paved':walks.append(g)
  elif p['material']=='paved':pads.append(g)
  else:drives.append(g)
 # G is private and gravel. The two M01/M03 paths stay separate from visitor asphalt.
 for lname in ['vl_lanes','visitor_ties','private_links']:
  for p,g in layer(lname):
   key=p.get('key_local')or p['uid']
   g=scale(sh.force_2d(g),1,-1,origin=(0,0))
   if key in ('Tie-M01','Tie-M03','Hay'):
    drives.append(g.buffer(.91 if key=='Tie-M03' else 1.27,quad_segs=9))
   elif key in ('Tie-M08-walk','Tie-M09-walk','Tie-M10-walk','Tie-M11-walk'):
    if key=='Tie-M11-walk':
     # Actual hinge set is 2.858 m east of the plan. Keep the same curb tie and
     # make a perpendicular entry through its final 1.5 m to the plinth.
     north=np.linspace(35.74,23.04,32)
     east=-6848.05+2.858*ramp((30.35-north)/5.7)
     g=sh.LineString(np.c_[east,-north])
     np.savetxt('M11.csv',np.c_[east,north],header='east,north',comments='',delimiter=',')
    walks.append(g.buffer(.92,cap_style='square',join_style='round'))
 # Provide uninterrupted support for the U-turn and east return lane of the forecourt.
 returnLeg=sh.LineString([(-6242.5,-149),(-6243.6,-158),(-6245.05,-162),(-6246.85,-167),(-6248,-173),(-6247,-182),(-6244,-191),(-6241.5,-198),(-6240,-202)])
 pads.append(returnLeg.buffer(2.08,quad_segs=10))
 # Load onto the gravel court without a triangular grass wedge at the end.
 drives.append(sh.LineString([(-6167,-220),(-6165,-226.5)]).buffer(2.23,quad_segs=10))
 # Union the entire market walk before inserting junctions with the four doors.
 walk=trim(close(merge(walks),.19))
 pad=trim(close(merge(pads),.42))
 gravel=trim(close(merge(drives),.36))
 # Flare gravel drives where they meet road verges. Confine each fillet to its local
 # tie to avoid dropping extra detail into crop margins or covering the drainage split.
 near=side.intersection(gravel.buffer(2.7,quad_segs=3))
 mouth=close(merge([near,gravel]),.81)
 gravel=trim(merge([gravel,mouth.difference(side)]))
 # Crosswalk paint and the travel aisle are one pavement, bordered by walk F concrete.
 walk=clean(walk.difference(sh.box(-6260.8,-203,-6244.,-135.).intersection(pad)))
 # Derive each class as the difference from higher priority uses.
 # Roads override access; the door walks take precedence over doorstep aprons.
 groups=[]
 assigned=sh.Polygon()
 def add(name,kind,g):
  nonlocal assigned
  piece=clean(g.difference(assigned))
  if not piece.is_empty:
   groups.append((name,kind,piece))
   assigned=merge([assigned,piece])
 # Preserve chip seal transitions, private gravel and county asphalt.
 # End the sealed apron beyond each gravel control, with gravel upstream.
 aprons=[]
 for key,sgn,reach in [(98,1,12.75),(102,1,10.4),(102,-1,10.4)]:
  approach=roads[key];st=np.linspace(0.,reach,36)
  if sgn<0:st=approach.L-st
  face=sh.Polygon(np.r_[approach.point(st,-3.4),approach.point(st,3.4)[::-1]])
  aprons.append(face.intersection(pave[key]))
 add('private',2,merge([pave[98],pave[102]]).difference(merge(aprons)))
 add('chip',4,merge([pave[100],pave[106]]))
 add('lane',1,raw)
 add('walk',5,walk)
 add('court',1,pad)
 add('drive',2,gravel)
 add('stone',2,merge([shoulders[i]for i,r in roads.items()if r.shoulder==2]))
 add('earth',3,merge([shoulders[i]for i,r in roads.items()if r.shoulder==3]))
 add('curb',5,merge([shoulders[i]for i,r in roads.items()if r.shoulder==5]))
 # Structural joins at W05 remain distinct even under the lower water channel.
 for name,kind,g in groups:print(name,kind,round(g.area),sh.get_num_coordinates(g),flush=True)
 np.savez('Footprint.npz',names=np.array([a for a,b,c in groups]),ids=[b for a,b,c in groups],data=np.array([sh.to_wkb(c,hex=True)for a,b,c in groups],dtype='S'))
 return groups
def load_groups():
 d=np.load('Footprint.npz')
 return [(a,int(b),sh.from_wkb(c.decode()))for a,b,c in zip(d['names'],d['ids'],d['data'])]
if __name__=='__main__':emit()
