"""Build one continuous engineering TIN around an immutable horizontal axis."""
import numpy as np
import shapely as sh
from inputs import require


def smooth(x):
    t = np.clip(x,0,1)
    return t*t*(3-2*t)


def positive_volume(area,d):
    # Exact positive portion of a linear triangular prism, including zero crossings.
    a,b,c = np.sort(d,axis=1).T
    v = np.maximum((a+b+c)/3,0)
    k = (b<=0)&(c>0)
    v[k] = c[k]**3/(3*(c[k]-a[k])*(c[k]-b[k]))
    k = (a<0)&(b>0)
    v[k] = (a[k]+b[k]+c[k]-a[k]**3/((b[k]-a[k])*(c[k]-a[k])))/3
    return area*v


def intervals(mask):
    return np.flatnonzero(np.diff(np.r_[False,mask,False])).reshape(-1,2)


def metadata(road_id,material,role):
    return dict(road_id=road_id,material=material,role=role,recovery=role=='lane')


def recoverable(properties,allowed_ids):
    return (properties.get('road_id') in allowed_ids and properties.get('role')=='lane'
            and properties.get('material') in ('gravel','asphalt') and properties.get('recovery') is True)


class Corridor:
    def __init__(self,road_id,p,s,z,knots,center,axis,cuts,terrain,parent,locked_to):
        self.p,self.id = p,road_id
        # Preserve every saved vertex and insert exact section and boundary stations.
        special = np.unique(np.r_[knots,cuts,p['apron_m']])
        j = special.searchsorted(s)
        near = np.minimum(abs(s-special[j-1]),abs(s-special[j.clip(max=len(special)-1)]))
        self.s = u = np.sort(np.r_[special,s[near>.015]])
        self.center = c = center(u)
        self.z = heights = np.interp(u,s,z)
        self.axis = a = axis(u)
        self.n = n = len(u)
        self.apron = int(np.searchsorted(u,p['apron_m']))
        # Walk the full perimeter from the left verge, around a semicircular
        # end bulb and back along the right verge. The two halves share the spine.
        m = 49
        angle = np.linspace(0,np.pi,m+2)[1:-1,None]
        tangent = a[-1,::-1]*[1,-1]
        radial = np.cos(angle)*a[-1]+np.sin(angle)*tangent
        direction = np.vstack((a,radial,-a[::-1]))
        origin = np.vstack((c,np.tile(c[-1],(m,1)),c[::-1]))
        self.row_s = d = np.r_[u,np.full(m,u[-1]),u[::-1]]
        self.ranges = dict(left=np.arange(n),right=len(d)-1-np.arange(n))
        head = np.interp(d,s,z)
        radius = p['turn_radius_m']
        end = smooth((d-u[-1]+radius*3)/ (radius*2))
        w = p['lane_width_m']/2
        half = w+(radius-w)*end
        shoulder = half+p['shoulder_width_m']
        def xy(offset):
            return origin+direction*offset[:,None]
        # Drop crown on the turnaround and match its plane to the terminal grade.
        pad = np.zeros(len(d))
        pad[n:n+m] = np.sin(angle[:,0])*(z[-1]-z[-2])/(s[-1]-s[-2])
        crown = p['crown_pct']/100*(1-end)
        # Near the tie meet the real cross slope of the parent, then roll to crown.
        development = smooth((d-locked_to)/9)
        parent_slope = parent.slope(c[0])
        grade = (1-development)*(direction@parent_slope)-development*crown+pad
        edge_z = head+half*grade
        lip = edge_z+(shoulder-half)*((1-development)*grade+development*(pad-p['shoulder_pct']/100))
        # Dimension a variable batter. Look past the immediate surface to
        # distinguish sidehill cut (ditch) from open natural drainage on fill.
        raw_lip = terrain(xy(shoulder))
        gap = raw_lip-lip
        uphill = terrain(xy(shoulder+3.))-raw_lip
        ditch = smooth((gap+uphill+.1)/.6)*development
        depth = p['ditch_depth_m']*ditch
        self.depth = depth
        span = p['blend_min_m']+(p['blend_max_m']-p['blend_min_m'])*smooth((abs(gap)+depth)/1.6)
        # Lock each outer toe to the accepted final terrain. Original terrain
        # remains the design target everywhere inland of this boundary.
        dw = p['ditch_width_m']
        self.dist = offsets = np.column_stack([np.zeros_like(d),.5*half,half,shoulder,
                                              shoulder+.5*dw,shoulder+dw,*[shoulder+dw+(span-dw)*f
                                              for f in np.linspace(.1,1,10)]])
        position = origin[:,None,:]+direction[:,None,:]*offsets[:,:,None]
        self.raw = raw = terrain(position)
        self.before = before = parent.sample(position)[0]
        foreshore = lip-.05*dw*.5-depth
        design = np.column_stack((head,head+half*.5*grade,edge_z,lip,foreshore,lip-.05*dw+.07*ditch))
        # Hermite roll-off from the shoulder/ditch to undisturbed grade.
        distance = offsets[:,5:]-shoulder[:,None]-dw
        weight = smooth(distance/(span-dw)[:,None])
        plane = design[:,5,None]+distance*(.12*ditch-.05)[:,None]
        bank = plane*(1-weight)+raw[:,5:]*weight
        bank += (before[:,-1:]-raw[:,-1:])*smooth((distance/(span-dw)[:,None]-.5)*2)
        target = np.column_stack((design[:,:5],bank))
        # Existing asphalt is authoritative throughout. Shoulder replacement
        # here is only a proposed tie. Feather back into the existing banks.
        fade = smooth((d[:,None]-locked_to)/np.linspace(.85,4.5,target.shape[1]))
        fade[:,:3] = smooth((d[:,None]-locked_to)/.85)
        design = before+(target-before)*fade
        apron = d < p['apron_m']+1
        h,k = parent.sample(position[apron])
        design[apron] = np.where(k==1,h,design[apron])
        design[:,0] = head
        design[0] = before[0]
        design[-1] = before[-1]
        self.points = np.dstack((position,design))
        # Close polygon across both half sections at the turnoff.
        self.footprint = sh.Polygon(np.vstack((position[:,-1],position[-1,-2::-1],position[0,1:])))
        require(self.footprint.is_valid, 'Overlapping terrain transitions. '+sh.is_valid_reason(self.footprint)+
                '. Widen the bend spacing or reduce blend width.')
        jj = self.apron
        self.new = sh.Polygon(np.vstack((position[jj:-jj,-1],position[-1-jj,-2::-1],position[jj,1:])))
        self.turn = sh.Point(c[-1]).buffer(radius,quad_segs=48)
        self.check_grid(terrain)
        self.triangulate()

    def check_grid(self,terrain):
        x0,y0,x1,y1 = self.footprint.bounds
        # Missing cells must fail even between the section rays.
        a,b = ((np.array([[x0,y1],[x1,y0]])-terrain.origin)/terrain.step)
        left,top = np.maximum(0,np.floor(a).astype(int))
        right,bottom = np.ceil(b).astype(int)+1
        mask = ~np.isfinite(terrain.data[top:bottom,left:right])
        iy,ix = np.where(mask)
        if len(iy):
            loc = terrain.origin+np.column_stack((ix+left,iy+top))*terrain.step
            bad = sh.contains_xy(self.footprint.buffer(np.linalg.norm(terrain.step)),*loc.T)
            if bad.any():
                e,n = loc[bad][0]
                raise ValueError(f'Missing terrain elevation at E {e} N {n} m. Restore DEM through blend.')

    def triangulate(self):
        pt = self.points
        ids = np.arange(pt.shape[0]*pt.shape[1]).reshape(pt.shape[:2])
        ids[-self.n:,0] = ids[:self.n,0][::-1]
        ids[self.n:-self.n,0] = ids[self.n-1,0]
        # One vertex at the turnaround centre. Winding in county EN is CCW.
        i,j = np.indices((len(ids)-1,ids.shape[1]-1))
        x,y = i.ravel(),j.ravel()
        a,b,c,d = ids[x,y],ids[x+1,y],ids[x+1,y+1],ids[x,y+1]
        tri = np.vstack((np.column_stack((a,b,c)),np.column_stack((a,c,d))))
        valid = tri[:,0]!=tri[:,1]
        self.row = row = np.tile(x,2)[valid]
        self.col = np.tile(y,2)[valid]
        self.tri = tri[valid]
        self.vertices = pt.reshape(-1,3)
        f = self.vertices[self.tri]
        ab,ac = f[:,1]-f[:,0],f[:,2]-f[:,0]
        normal = np.cross(ab,ac)
        area = normal[:,2]/2
        require(np.min(area)>1.e-10, f'Folded section near station {self.row_s[row[area.argmin()]]:.2f} m. Open the bend or shorten the blend.')
        require(abs(area.sum()-self.footprint.area)<1.e-4, 'Overlapping strips. Review the alignment.')
        self.slope = np.linalg.norm(normal[:,:2],axis=1)/normal[:,2]
        self.area = area
        self.station = self.row_s[self.tri//pt.shape[1]].mean(axis=1)
        self.delta = pt[:,:,2]-self.before
        dif = self.delta.ravel()[self.tri]
        self.fill = positive_volume(area,dif)
        self.cut = positive_volume(area,-dif)

    def properties(self,role):
        mat = dict(lane='gravel',shoulder='gravel',turnaround='gravel',tie_in='mixed',
                   ditch='soil',transition='ground')[role]
        return metadata(self.id,mat,role)

    def bands(self):
        n,self_end = self.n,len(self.points)-self.n
        j = self.apron
        for first,last,side in [(0,j,'left'),(j,n-1,'left'),(n-1,self_end,'cap'),
                                (self_end,len(self.points)-1-j,'right'),
                                (len(self.points)-1-j,len(self.points)-1,'right')]:
            for a,b,role in [(0,2,'lane'),(2,3,'shoulder'),(3,5,'ditch'),(5,15,'transition')]:
                if first==0 or last==len(self.points)-1:
                    role='tie_in'
                elif side=='cap' and role=='lane':
                    role='turnaround'
                verts = self.points[first:last+1]
                ring = np.vstack((verts[:,b],verts[-1,b-1:a:-1],verts[::-1,a],verts[0,a+1:b]))
                if side=='cap' and a==0:
                    ring = np.vstack((verts[:,b],verts[-1,b-1::-1],verts[0,1:b]))
                poly = sh.Polygon(ring)
                require(poly.is_valid, 'Invalid surface band. '+sh.is_valid_reason(poly))
                yield poly,self.properties(role)|dict(side=side,start_m=float(self.row_s[first]),
                                                        end_m=float(self.row_s[last]))

    def volumes(self,lo=0.,hi=np.inf):
        selected = (self.station>=lo)&(self.station<hi)
        return dict(cut_m3=float(self.cut[selected].sum()),fill_m3=float(self.fill[selected].sum()),
                    area_m2=float(self.area[selected].sum()))

    def section(self,i):
        lt,rt = i,len(self.points)-1-i
        x = np.r_[-self.dist[lt,::-1],self.dist[rt,1:]]
        return np.column_stack((x,*(np.r_[v[lt,::-1],v[rt,1:]] for v in
                                   (self.raw,self.points[:,:,2],self.before))))
