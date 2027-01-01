from turns import *
from Check import rank_query
def wheelrun():
 report=[]
 def sample(name,q,strict=True):
  h,v=rank_query(q)
  d=(h-v[0])*1000
  sel=(d>.25)|((v[3]==1)&strict)
  n0=d.argmax()if not sel.any()else sel.argmax()
  r=dict(uid=name,queries=len(q),max_mm=d.max(),bare=int(sum(v[3]==1)),failure_n=int(sel.sum()),e=q[n0,0],n=-q[n0,1],face=int(v[4][n0]))
  report.append(r)
  if sel.any():print('wheel finding',r,flush=True)
 for j,start,end,off,key in [(7,514,519,5.05,'W05 west'),(7,566,571,5.05,'W05 east'),(75,1434,1453,8.56,'W16'),(75,2698,2704,8.56,'F2700 tie')]:
  s=np.arange(start,end+.0001,.005)
  if j==7:s=np.r_[s,float(516 if start==514 else 569)]
  for u in [0,-1.12,1.12,-1.775,1.775,-3.45,3.45,-off,off]+([]if j==7 else[-5.325,5.325,-7.1,7.1]):
   sample(key+' '+str(u),roads[j].point(s,u))
 for p in sorted((ride/'Profile/Yard').glob('MillTrip*.txt')):
  q=np.loadtxt(p,skiprows=1)[:,:2]
  a=unit(np.gradient(q,axis=0))
  sample(p.stem,np.concatenate([q,q+.6875*a,q-.6875*a]))
 save('WheelAudit.csv',report)
 print('wheel',len(report),sum(q['queries']for q in report),max(q['max_mm']for q in report),sum(q['failure_n']for q in report))
 assert not sum(q['failure_n']for q in report)
if __name__=='__main__':wheelrun()
