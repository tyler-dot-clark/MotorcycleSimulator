"""Engineering acceptance gates against actual serialized files."""
from turns import *
from Check import m, rank_query
from Footprint import load_groups,reg,contains
from Conform import key
from collections import Counter
def cut_geometry():
 # Reconstruct from actual Surface.bin using the signed patch inventory; retains
 # every master triangle rather than relying on a remembered staging copy.
 stamp=json.load(open('Mesh.json'))
 ids=np.r_[np.load('Cut.npz')['idx'],np.arange(stamp['first_appended_face'],stamp['last_mill_face']-636+1)]
 cells=tri[ids,:3]
 assert len(cells)==stamp['faces']-len(f)-636-stamp['culvert_faces']+len(np.load('Cut.npz')['idx'])
 return cells,t1[ids,2],ids
def boundaries(verts,cells,material):
 # Directed pairs must cancel at each interior edge. Positive area plus
 # a single exterior ring proves the connected patch is a single cover.
 q=verts[cells,:2];area=.5*outer(q[:,1]-q[:,0],q[:,2]-q[:,0])
 assert area.min()>1.e-9 and abs(area.sum()-reg.area)<.001
 h=cells.ravel();t=np.roll(cells,-1,axis=1).ravel()
 codes=key(h,t)
 idx=np.argsort(codes)
 sorted_key=codes[idx]
 a=sorted_key[:-1]==sorted_key[1:]
 assert not np.any(a[:-1]&a[1:])
 ui=idx[np.where(a)[0]];vi=idx[np.where(a)[0]+1]
 assert np.all(h[ui]==t[vi])and np.all(h[vi]==t[ui])
 lone=idx[~(np.r_[a,False]|np.r_[False,a])]
 # Portal lips intentionally use distinct vertex ids and elevations at the
 # opening. Pair those boundary vertices in plan, never in 3D.
 outline=verts[np.c_[h[lone],t[lone]],:2]
 rmask=sh.distance(reg.boundary,sh.points(outline.mean(1)))<.00001
 inner=outline[~rmask]
 if len(inner):
  a0=Counter(tuple(p[0])+tuple(p[1])for p in inner);a1=Counter(tuple(p[1])+tuple(p[0])for p in inner)
  assert a0==a1
 assert abs(length(outline[rmask,0]-outline[rmask,1]).sum()-reg.length)<.001
 diff=material[ui//3]!=material[vi//3]
 ui=ui[diff];vi=vi[diff]
 return verts[np.c_[h[ui],t[ui]],:2],material[ui//3],material[vi//3],dict(area_m2=area.sum(),area_difference_m2=abs(area.sum()-reg.area),min_triangle_m2=area.min(),shared_edges=int(sum(a)),interior_invert_lips=len(inner)//2,material_edges=len(ui))
def segments(g):
 q,r=sh.get_coordinates(sh.get_parts(g),return_index=True)
 i=np.where(np.diff(r)==0)[0]
 return np.stack([q[i],q[i+1]],axis=1)
def desired(k):
 group=sh.union_all([sh.set_precision(g,.005)for name,id,g in load_groups()if (1 if name=='curb' else id)==k])
 return segments(group.boundary)
def edge_test():
 cells,mats,ids=cut_geometry()
 lines,a,b,stats=boundaries(x,cells,mats)
 report=[]
 groups=load_groups()
 for k0 in range(1,6):
  wanted=sh.set_precision(sh.union_all([sh.set_precision(g,.005)for name,mid,g in groups if (1 if name=='curb'else mid)==k0]),0).intersection(reg)
  built=sh.coverage_union_all(sh.polygons(x[cells[mats==k0],:2]))
  assert built.is_valid
  # Test the entire classified surface. Comparing nearest like-named lines
  # alone fails when two edges merge into one inside the 5 mm snap tolerance.
  for key0,parts in [('missing',wanted.difference(built)),('extra',built.difference(wanted))]:
   vv=sh.get_parts(parts)
   # For any region that can contain a 7.5 mm disk, area >= pi*radius^2.
   bad=vv[sh.area(vv)>=np.pi*.0075**2]
   residual=bad[~sh.is_empty(sh.buffer(bad,-.0075,quad_segs=8))]
   row=dict(material=k0,mode=key0,plan_m2=wanted.area,installed_m2=built.area,raw_delta_m2=parts.area,minimum_conflict_diameter_mm=15,conflicts=len(residual),actual_seams=np.count_nonzero((a==k0)|(b==k0)))
   report.append(row)
   if len(residual):print('Disagreement',row,sh.bounds(residual[:5]))
 save('Edges.csv',report)
 print('edges',stats,flush=True)
 (R/'Topology.json').write_text(json.dumps(stats,indent=1))
 assert sum(r['conflicts']for r in report)==0
 return report
if __name__=='__main__':edge_test()
