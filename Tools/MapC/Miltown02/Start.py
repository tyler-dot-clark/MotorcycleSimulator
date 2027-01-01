from turns import *
def startup():
 r=roads[7];s=r.L-32.
 a=r.at(s)[0];u=-a[4:]
 p=r.point(s,-r.hw*.30)[0]
 d=np.array([-.6875,0.,.6875]);q=p+d[:,None]*u
 z,idx=tags(q);marker=t1[idx];triangles=x[tri[idx,:3]]
 n=np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
 slope=-n[1,:2]@u/n[1,2]
 delta=z-z[1]-d*slope
 slot,ss,dist,lat,zs=proj(q)
 assert np.max(abs(delta))<.25 and np.all(slot==7)and np.all(marker[:,0]==7)and np.all(marker[:,3]==1)
 assert abs(ss[1]-s)<.5 and np.all((-r.at(ss)[:,4:]@u)>.95)
 report=dict(leg='FC-0007R',station_f_m=s,global_station=s+r.begin,offset_m=r.hw*.30,east=p[0],north=-p[1],z=z[1],yaw_ue_deg=math.degrees(math.atan2(u[1],u[0])),slope_pct=slope*100,wheels_max_vertical_error_m=max(abs(delta)),center_station_error_m=abs(ss[1]-s),role='travel',road=7,material=int(marker[1,2]),recovery=True,note='Offline installed mesh under wheelbase at spawn. Does not certify active pages or runtime.')
 print(report)
 (R/'Startup.json').write_text(json.dumps(report,indent=1))
if __name__=='__main__':startup()
