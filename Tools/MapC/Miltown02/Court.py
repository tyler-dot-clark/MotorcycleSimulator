from plan import *
from scipy.interpolate import RegularGridInterpolator
# Crown reference passes F at N166. A low continuous apron carries cars across the footway.
def refine(xy,z,faces,patch):
 m=(xy[:,0]>-6272.)&(xy[:,0]<-6229.)&(xy[:,1]>-204.)&(xy[:,1]<-130.)
 x,n=(xy[m,0],-xy[m,1])
 gx=[-6272,-6264,-6260.6,-6258,-6256,-6254,-6252,-6250,-6248,-6245,-6240,-6236,-6233,-6229]
 gn=[130,140,149,156,161,166,170,176,182,186,190,195,200,204]
 gz=np.array([
 [94,94,94,85,75,68,58,52,46,40,32,26,20,18],
 [94,94,94,86,76,66,57,51,46,40,32,26,20,18],
 [94,94,94,86,76,65,57,51,46,40,32,26,20,18],
 [94,94,93,84,75,66,58,52,46,40,31,24,20,18],
 [92,85,82,77,71,65,61,54,48,41,31,25,21,18],
 [91,78,76,72,69,65,63,58,52,44,34,27,22,18],
 [94,86,90,90,90,77,64,62,55,47,35,26,19,16],
 [96,90,90,90,90,79,70,66,61,52,38,25,15,12],
 [98,90,90,90,90,80,71,66,65,57,41,25,11,8],
 [103,95,91,87,82,76,71,66,65,60,46,26,9,6],
 [106,98,92,86,80,75,70,66,65,64,49,29,9,2],
 [113,100,93,86,80,75,70,66,64,64,51,30,8,1],
 [117,100,93,86,80,75,70,66,64,64,51,30,8,1],
 [117,100,93,86,80,75,70,66,64,64,51,30,8,1]])
 h=RegularGridInterpolator((gn,gx),206.+gz*.01)((n,x))
 j,s,d,u,hi=proj(xy[m])
 h=mix(h,hi,(1.-ramp(d/1.7))*(j==104))
 fade=ramp((x+6272)/7.)*ramp((-6229-x)/5.)*ramp((204.-n)/13.)*ramp((n-130.)/9.)
 znew=mix(z[m],h,fade)
 for item in json.load(open('Parcel.geojson'))['features']:
  prop=item['properties']
  if prop['uid']not in {'pad-M02','porch-M02','place-D'}:continue
  dist=sh.distance(sh.geometry.shape(item['geometry']),sh.points(x,n))
  znew=mix(prop['z'],znew,ramp(dist/1.8))
 z[m]=znew
