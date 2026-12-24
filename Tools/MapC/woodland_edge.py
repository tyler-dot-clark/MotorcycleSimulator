"""Additive woodland succession for Living 02. East/north, metres.

A stand has a common pattern of breaks, but each height has its own root
process. Leave the Living 01 meadow, surveyed stems and floor in place.
"""
import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

from living_landscape import mosaic, roots, scatter, smooth
from region import woods


def layer(site, kind, stems):
    pitch, reach = {'overwood': (4.1, 161.), 'poles': (3.45, 142.),
                    'tangle': (2.18, 118.), 'duff': (1.7, 41.)}[kind]
    q, draws = scatter(site.lane.buffer(reach).bounds, pitch, site.key+'/wood/'+kind)
    d = site.branch.query(q)[0]
    # Keep full density through the near belts. Allow an irregular falloff
    # away from the corridor and a few shared light wells within the stand.
    ids = site.active(q) & (d > 4.) & (draws[5] < smooth((reach-d)/(.28*reach)))
    q, d = q[ids], d[ids]
    roll, size, tone, habit, angle, _ = draws[:,ids]
    broad, fine, wood, young, edge, field, path, mow, shade = site.sample(q)
    gap = smooth((mosaic(q, 12., 6.2)-.16)/.31)
    pocket = smooth((.68*mosaic(q, 4.2, 2.)+.32*fine-.27)/.36)
    old = wood & ~edge
    returning = young & ~edge
    nearest = stems.query(q)[0]
    if kind == 'overwood':
        # Existing stems have priority. Keep a loose outer rank of poles
        # before the first mature trunks. Cedar favours abandoned ground.
        density = np.where(old, .86, returning*.61*pocket)*smooth((d-10.)/11.)
        # Keep a first rank of visible old trunks and leave room below
        # their crowns for forked understory before the taller back stand.
        density *= .46+.54*smooth((d-26.)/22.)
        height = np.where(old, 10.+11.*size, 4.+7.*size)
        radius = height*np.where(old, .19+.095*habit, .155+.088*habit)
        code = np.select([returning & (tone < .84), tone < .41, tone < .75], [7, 3, 1], 4)
        density[nearest < np.maximum(2.9,radius*.76)] = 0.
    elif kind == 'poles':
        # Uneven lower crowns fill the bright band between trunks. A
        # mixture of tall open forks and low sweeping limbs keeps parallax.
        density = np.where(old, .32+.57*pocket, returning*(.11+.79*pocket))
        height = (2.55+3.75*size)*(.76+.24*smooth((d-9.)/16.))
        radius = np.maximum(1.46+1.55*habit,height*.44)
        density *= .49+.51*smooth((d-8.)/14.)
        code = np.where(tone < .58, 58, 59)
        density[nearest < .82] = 0.
    elif kind == 'tangle':
        density = np.where(old, .13+.72*pocket, returning*.83*pocket)
        height = .56+1.66*size
        radius = np.maximum(.74+1.18*habit,height*.64)
        code = np.where((tone < .57) | (d < 18.), 60, 38)
    else:
        density = old*(.16+.72*shade)*smooth((7.-nearest)/6.)
        height = .025+.042*size
        radius = .49+.63*habit
        code = np.full(len(q), 53)
    density *= (.13+.87*gap)*smooth((d-4.)/6.)
    keep = (roll < density) & (mow < .01) & (field > 0.) & (path > 2.)
    # Apply surveyed sight reservations and the true silhouette envelope
    # after sizing. A change to a lawn never propagates along a seed stream.
    if site.glimpse is not None:
        keep &= sh.distance(sh.points(q),site.glimpse) > radius+1.4
    for stem, crown in site.cues:
        keep &= np.linalg.norm(q-np.array(stem.coords)[0],axis=1) > crown+radius
    ids = np.flatnonzero(keep)
    ids = ids[site.clear(q[ids],radius[ids],height[ids])]
    if kind == 'overwood':
        i,j = ids[cKDTree(q[ids]).query_pairs(2.9,output_type='ndarray')].T
        ids = np.setdiff1d(ids, np.where(angle[i]<angle[j],i,j))
    rows = np.zeros(len(ids),dtype=woods.ROW)
    rows['x'], rows['y'] = (q[ids]*[1,-1]).T
    rows['height'], rows['radius'] = height[ids], radius[ids]
    rows['code'], rows['stand'] = code[ids], 65
    rows['yaw'], rows['variant'] = angle[ids]*360, habit[ids]*255
    rows['distance'] = site.axis.query(q[ids])[0]
    px, py = (q[ids]*[1,-1]%1000//125).astype(int).T
    rows['patch'] = py*8+px
    return rows


def enrich(site, baseline):
    stems = cKDTree(roots(baseline[baseline['code'] < woods.UNDER]))
    additions = [layer(site, kind, stems) for kind in ('overwood','poles','tangle','duff')]
    print('Woodland overwood, poles, tangle, duff', *map(len,additions))
    return np.concatenate([baseline,*additions])
