"""Opt-in Map C cover. Coordinates stay east/north until the forest writer.

The atlas suggests a community, never ownership or access. Sample the same
continuous maintenance field for vertex colour and rooted instances. The
clearance mask is evaluated last with each plant's full footprint in metres.
"""
import hashlib
import struct

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

from region import check, woods


def smooth(u):
    t = np.clip(u, 0., 1.)
    return t*t*(3.-2.*t)


def phase(key):
    return int.from_bytes(hashlib.sha256(key.encode()).digest()[:4], 'little')


def mosaic(q, scale, seed=0.):
    """Continuous patches across tile seams, independent of feature order."""
    x, y = q.T/scale
    return (.5 + .21*np.sin(.81*x+.47*y+seed+np.sin(.61*y)) +
            .17*np.cos(1.42*y-.57*x+seed) + .12*np.sin(2.45*x+1.9*y))


def scatter(bounds, pitch, key):
    # Fixed world grid, with independent per-cell draws. A change in the extent
    # of a query (or an earlier rejection) can't move a neighbour's samples.
    x, y, u, v = np.array(bounds)/pitch
    grid = np.mgrid[np.floor(x):np.ceil(u), np.floor(y):np.ceil(v)].reshape(2, -1).T
    i, j = grid.astype('i8').astype('u8').T
    value = (i*73856093 ^ j*19349663 ^ phase(key)) & 0xffffffff
    draws = []
    for _ in range(8):
        value = ((value ^ (value >> 16))*0x7feb352d) & 0xffffffff
        value = ((value ^ (value >> 15))*0x846ca68b) & 0xffffffff
        value ^= value >> 16
        draws.append(value/2**32)
    return (grid+np.array(draws[:2]).T)*pitch, np.array(draws[2:])


def line_set(items):
    return sh.MultiLineString([f['xy'] for f in items])


def polygon_set(items):
    return sh.union_all([sh.Polygon(f['xy'][0]) for f in items])


def roots(block):
    return np.column_stack((block['x'], -block['y'])).astype('f8')


class Landscape:
    def __init__(self, a, atlas, guide, markers):
        self.key = a['lanes'][0]['row']['id']
        self.lane = sh.LineString(a['lanes'][0]['xy'])
        self.entry = np.array(self.lane.coords[0])
        self.forward = np.array(self.lane.interpolate(10.).coords[0])-self.entry
        self.axis = cKDTree(guide)
        self.branch = cKDTree(a['lanes'][0]['xy'])
        self.host = cKDTree(guide[:-len(a['lanes'][0]['xy'])])
        self.atlas = atlas
        self.turn = polygon_set(a['turning'])
        self.fields = polygon_set(a['fields'])
        self.shed = polygon_set(a['barns']+a['yards'])
        self.tracks = line_set(a['tracks'])
        self.drives = line_set(a['drives'])
        self.cues = [(sh.Point(f['xy']), f['row']['crown_m']) for f in a['tree_cues']]
        self.homes = []
        houses = {f['row']['id']: sh.Polygon(f['xy'][0]) for f in a['houses']}
        drives = {f['row']['id']: sh.LineString(f['xy']) for f in a['drives']}
        shade = {f['row']['lot']: f['row']['crown_m'] for f in a['tree_cues']}
        self.gates = sh.union_all([sh.Point(f['xy']).buffer(f['row']['width_m']/2+1)
                                   for f in a['gates']])
        self.lawns = polygon_set(a['lawns'])
        views = []
        for f in a['lawns']:
            key = f['row']['id']
            house, drive = houses[key], drives[key]
            self.homes.append((sh.Polygon(f['xy'][0]), house, drive, shade[key], phase(key)%97))
            # Approach views to the porch from both sides of the driveway.
            s = self.lane.project(sh.Point(drive.coords[0]))
            views.append(sh.union_all([house, self.lane.interpolate(s-28),
                                       self.lane.interpolate(s+28)]).convex_hull)
        self.vistas = sh.union_all(views)
        self.houses = polygon_set(a['houses'])
        sign = sh.Point(markers[markers[:, 0] == 7][0, 1:3]*[1,-1])
        end = self.lane.project(sign)
        self.sight = sh.union_all([sign, *[self.lane.interpolate(end-k)
                                         for k in range(0, 106, 2)]]).convex_hull
        self.mouths = sh.MultiPoint([self.lane.coords[0], a['entrances'][0]['xy']])
        self.posts = sh.points(markers[:, 1:3]*[1,-1])
        self.post_tree = cKDTree(sh.get_coordinates(self.posts))
        self.bounds = self.lane.buffer(175).bounds

    def active(self, q):
        # Don't spill the circular end of the study onto the far side of the host.
        return ((self.branch.query(q)[0] < 168) & (self.host.query(q)[0] > 10.) &
                (((q-self.entry)*self.forward).sum(axis=1)>0.))

    def sample(self, q):
        """Combine mapped use with surveyed edges and each household's reach."""
        pts = sh.points(q)
        x, y = q.T
        broad = mosaic(q, 9.)
        fine = mosaic(q, 2.15)
        # Break the 5 m classification steps, then override with real vectors.
        col = np.floor((x+12000+3*(fine-.5))/5).astype(int)
        row = np.floor((12000-y+3*(mosaic(q, 3.7)-.5))/5).astype(int)
        code = self.atlas[row, col]
        wood = np.isin(code, [3,4,5,6,7,11,12,13,29])
        young = code == 2
        field = sh.distance(pts, self.fields)
        edge = (field < 6.) | (code == 15)
        path = np.minimum(sh.distance(pts, self.drives)-1.75, sh.distance(pts, self.tracks)-2.25)
        mown = np.zeros(len(x))
        for lawn, house, drive, crown, key in self.homes:
            # Earlier, well-established open lawns extend towards the lane.
            # An infill yard follows the gravel first and fans out at the house.
            ix = np.flatnonzero(sh.contains_xy(lawn.buffer(5), x, y))
            if not len(ix):
                continue
            p = pts[ix]
            noise = (mosaic(q[ix], 4., key)-.5)*6
            width = 3.3 + crown*.56
            signed = sh.distance(p, lawn.boundary)*np.where(sh.contains(lawn, p), 1., -1.)
            reach = np.maximum(width-sh.distance(p, drive),
                               10.+2.5*crown-sh.distance(p, house))
            mow = np.minimum(signed+3., reach) if crown < 4. else signed+3.
            mown[ix] = np.maximum(mown[ix], smooth((mow+noise+2.)/4.))
        shade = np.zeros(len(x))
        for stem, radius in self.cues:
            shade = np.maximum(shade, smooth((radius*1.10-sh.distance(pts, stem))/max(1., radius*.62)))
        return broad, fine, wood, young, edge, field, path, mown, shade

    def paint(self, xy, cues, out):
        # RGB is linear reflectance. Fourth byte selects dry litter vs pasture
        # on the existing ground material, zero delegates to Edges.
        active = self.active(xy)
        q = xy[active]
        broad, fine, wood, young, edge, field, path, mow, shade = self.sample(q)
        value = np.tile([.145,.177,.052,.115], (len(q),1))
        value[young] = [.166,.167,.046,.19]
        value[wood] = [.085,.076,.032,.68]
        value[edge] = [.207,.166,.053,.24]
        value[field == 0] = [.293,.233,.071,.105]

        def blend(alpha, target):
            value[:] += alpha[:,None]*(target-value)

        # Pale dry verge and narrow wheel-worn margins follow real entrances.
        dist = self.branch.query(q)[0]
        blend(smooth((5.6-dist+fine)/2.), [.147,.166,.053,.19])
        blend(mow, [.058,.139,.032,.041])
        # Slight changes in the nap of cut grass along each real drive.
        # Older shaded lawns keep a softer edge and a cooler tint.
        for lawn, house, drive, crown, key in self.homes:
            ix = np.flatnonzero(sh.contains_xy(lawn.buffer(5.),*q.T))
            start, end = np.asarray(drive.coords)[[0,-1]]
            u = end-start
            across = (q[ix]-start) @ np.array([-u[1],u[0]])/np.linalg.norm(u)
            swath = np.sin(across*(1.55+.055*(key%7))+key)
            value[ix,:3] *= 1.+(mow[ix]*(.068*swath+.042*(6.-crown)))[:,None]
        blend(shade, [.103,.073,.039,.79])
        blend(smooth((1.10-path+fine*.45)/1.5), [.236,.151,.072,.81])
        blend(sh.contains_xy(self.shed,*q.T).astype(float), [.266,.202,.116,.85])
        shade_noise = .67+.46*broad+.28*(fine-.5)
        value[:,:3] *= shade_noise[:,None]
        pixels = np.zeros((len(xy),4),'u1')
        pixels[active] = np.rint(np.clip(value,0.,1.)*255).astype('u1')
        header = struct.pack('<8sII',b'LLCOVER2',len(xy),len(cues))
        stems = np.column_stack([cues['x'],cues['y']]).astype('<f4')
        (out/'Living.bin').write_bytes(header+pixels.tobytes()+stems.tobytes())

    def clear(self, q, footprint, height):
        """Keep full discs off working ground, traffic and advance sign rays."""
        p = sh.points(q)
        r = footprint+.06
        free = (self.post_tree.query(q)[0] > r+.65)
        for shape, extra in [(self.drives,2.05), (self.tracks,2.75), (self.turn,.6),
                             (self.shed,.8), (self.gates,.3), (self.fields,.45),
                             (self.sight,1.60), (self.houses,.85)]:
            free &= sh.distance(p,shape) > r+extra
        free &= self.axis.query(q)[0] > r+3.48
        tall = height > .74
        if tall.any():
            t = p[tall]
            free[tall] &= ((sh.distance(t, self.mouths) > r[tall]+11.) &
                           (sh.distance(t, self.lawns) > r[tall]+.22) &
                           (sh.distance(t, self.vistas) > r[tall]) &
                           (sh.distance(t, self.turn) > r[tall]+2.1))
        return free

    def plants(self, kind, retained):
        # Never reseed at a road vertex. Lower vegetation occupies successively
        # narrower bands where it contributes to the view from the saddle.
        pitch, reach = {'canopy': (4.85,168.), 'brush': (2.55,67.),
                        'floor': (.86,24.)}[kind]
        extent = self.lane.buffer(reach).bounds
        if kind == 'floor':
            # The detail budget usually follows the road. Sample the same
            # grid at house fronts and drip lines even across a deep lawn.
            pockets = sh.union_all([self.houses.buffer(3.5)] +
                                   [tree.buffer(radius*1.13) for tree,radius in self.cues])
            extent = sh.union(self.lane.buffer(reach),pockets).bounds
        q, draws = scatter(extent, pitch, self.key+'/'+kind)
        axis = self.branch.query(q)[0]
        # Thin the outer edge, so the study doesn't end at a visible tree wall.
        detail = draws[5] < smooth((reach-axis)/(.24*reach))
        if kind == 'floor':
            detail |= sh.contains_xy(pockets,*q.T)
        take = (axis > 3.4) & self.active(q) & detail
        q = q[take]
        roll, size, tone, habit, angle, _ = draws[:,take]
        d = axis[take]
        broad, fine, wood, young, edge, field, path, mow, shade = self.sample(q)
        grouping = mosaic(q, 5.8, 4.)
        patch = .48*grouping+.32*fine+.20*broad
        old = wood & ~edge
        returning = young & ~edge
        if kind == 'canopy':
            # A connected upper storey, loose cohorts in returning clearings.
            # Big crowns stand back from the fringe that carries saplings.
            density = np.where(old, .45+.45*grouping,
                               np.where(returning, .64*smooth((patch-.42)/.31), 0.))
            conifer = returning & (habit < .88)
            height = np.where(old, 9.+14.*size, 2.8+7.5*size)
            radius = height*np.where(conifer,.17+.09*tone,.20+.12*tone)
            code = np.where(conifer,7,np.select([tone<.32,tone<.61,tone<.8],[1,3,4],2))
            # Retain the Groundwork stems, including their original form.
            trees = retained[retained['code'] < woods.UNDER]
            dist, ix = cKDTree(roots(trees)).query(q)
            density[dist < np.maximum(3.,(radius+trees['radius'][ix])*.65)] = 0.
        elif kind == 'brush':
            # Leave old open ground open except at irregular knots of
            # bramble along the mowing limit. No planted perimeter.
            rim = (sh.distance(sh.points(q),self.lawns)<8.) & (d>8.) & ~edge
            density = np.where(old, .04+.59*smooth((patch-.32)/.44),
                               np.where(returning,.65*smooth((patch-.34)/.35),
                                        rim*.57*smooth((patch-.5)/.24)))
            height = .52+1.95*size
            radius = .56+1.18*habit
            code = np.select([tone<.2,tone<.42],[35,51],38)
        else:
            # Low grass is continuous in patches, fading irregularly into
            # shaded duff, field stubble or the tenders' mowing patterns.
            density = np.where(old,.39, .78)*(.24+.92*smooth((patch-.21)/.45))
            density *= (1.-.94*mow)*(.62+.38*smooth((path-1.)/2.))
            litter = ((old & (tone < .48)) | (shade > .36))
            density = np.where(shade>.36,.87,density)
            ripe = ((edge | returning) & (tone > .55)) | (tone > .91)
            height = (.16+.45*size)*(.58+.79*patch)*(.38+.62*smooth((d-3.)/2.4))
            height *= (1.-.78*mow)
            radius = .36+.51*habit
            code = np.where(litter,53,np.where(ripe,57,56))
            code = np.where(old & ~litter & (tone > .76),33,code)
            mixed = ~litter & ~old & (tone < .21)
            code = np.where(mixed,np.where(tone<.06,43,50),code)
            # Low loose plantings flank foundations. Keep the door approach clear.
            beds = ((sh.distance(sh.points(q), self.houses) < 3.3) &
                    (path > 1.7) & (mow > .7) & (fine > .29) & ~litter)
            density[beds] = .62
            code[beds] = 38
            height[beds] = .51+.22*size[beds]
            radius[beds] = .48+.27*habit[beds]
            height[litter] = .028+.039*habit[litter]
        keep = (roll < density) & (field>0)
        if kind != 'floor':
            keep &= (mow<.01) & (path>2.)
            # Only additions yield to the existing field glimpse. No source
            # stems are removed to make a photograph.
            if self.glimpse is not None:
                keep &= sh.distance(sh.points(q),self.glimpse) > radius+1.4
            for stem, crown in self.cues:
                keep &= np.linalg.norm(q-np.array(stem.coords)[0],axis=1)>crown+radius*.88
        ids = np.flatnonzero(keep)
        ids = ids[self.clear(q[ids],radius[ids],height[ids])]
        if kind == 'canopy':
            # Resolve a close neighbour by stable priority, not visit order.
            pairs = cKDTree(q[ids]).query_pairs(5.5, output_type='ndarray')
            i,j = ids[pairs].T
            tight = np.linalg.norm(q[i]-q[j],axis=1) < np.maximum(2.1,.54*(radius[i]+radius[j]))
            ids = np.setdiff1d(ids,np.where(angle[i]<angle[j],i,j)[tight])
        rows = np.zeros(len(ids), dtype=woods.ROW)
        rows['x'], rows['y'] = (q[ids]*[1,-1]).T
        rows['height'], rows['radius'] = height[ids],radius[ids]
        rows['code'], rows['stand'] = code[ids],64  # no second engine fringe
        rows['yaw'], rows['variant'] = angle[ids]*360,habit[ids]*255
        rows['distance'] = self.axis.query(q[ids])[0]
        px, py = (q[ids]*[1,-1]%1000//125).astype(int).T
        rows['patch'] = py*8+px
        return rows


def generate(a, atlas, guide, xy, source, cues, out, woodland=False):
    site = Landscape(a,atlas,guide,np.loadtxt(out/'HymnalSites.txt'))
    # TR-07 authored view reservation from the accepted ride. Keep this
    # exception separate from land rules and assert that its use still exists.
    glimpse = sh.Point(-2525.,-11400.)
    check(site.fields.contains(glimpse), 'Review field glimpse')
    site.glimpse = sh.LineString([site.lane.interpolate(490.),glimpse])
    site.paint(xy,cues,out)
    q = roots(source)
    # One understory writer in the near window. Hold existing tree identities
    # unless the measured crown or base would obstruct access.
    local = site.active(q)
    ids = np.flatnonzero(local)
    keep = ~local
    keep[ids] = (((source['code'][ids] < woods.UNDER) | (site.branch.query(q[ids])[0] > 67.))
                 & site.clear(q[ids],source['radius'][ids],source['height'][ids]))
    retained = np.concatenate([source[keep],cues])
    layers = [site.plants(k,retained) for k in ('canopy','brush','floor')]
    # Place a buttress and duff at established trees only, anchored to the
    # authored stem, never to a lot's generic tree hint.
    buttress = cues[cues['radius'] >= 5.].copy()
    buttress['height'] = .41
    buttress['radius'] *= .27
    buttress['x'] += .02
    buttress['code'], buttress['stand'] = 54,64
    print('Living retained, canopy, brush, floor, roots',len(retained),*[len(s) for s in layers],len(buttress))
    baseline = np.concatenate([retained,*layers,buttress])
    if woodland:
        from woodland_edge import enrich
        return enrich(site,baseline)
    return baseline
