"""Plant the working yard from R2 geometry. Same Map C rows, no new models.

Use stable per-role candidates. Reject a conflict in place instead of retrying
until a quota is met. An edit then affects only the intersecting candidates.
"""
import numpy as np
import shapely as sh

import landscape as land


def details(left, g, gravel, walks):
    inside = sh.Polygon(g['SITE057'].exterior)
    access = sh.union_all([gravel, walks])
    roads = sh.union_all([g[k] for k in ('FC-0022','FC-0063','FC-0064')])
    structures = sh.union_all([g[k] for k in ('REF0066','PORCH','BAY1','BAY2','GARAGE')])
    view = sh.union_all([g['VIEWIN'], g['VIEWBACK'], g['FORK'].buffer(2)])
    # Keep the reveal between the lip of the drive and the porch open.
    reveal = sh.union_all([g['ACCESS'],g['ROOF'],g['ICE']]).convex_hull
    reserve = sh.union_all([g[k] for k in ('PAD','SWEEP','SIGN','R1','R2')])
    tall = left[left['height']>5.]
    old = sh.STRtree(sh.points(tall['x'],tall['y']))
    rows, stems = [], []

    def add(point, height, radius, code, rng):
        tree = code < land.UNDER
        if (not inside.contains(point) or view.distance(point)<radius+1.15 or
            reserve.distance(point)<radius+1.3 or roads.distance(point)<radius+4. or
            structures.distance(point)<radius+(.8 if tree else .42) or
            access.distance(point)<(.55*radius+.9 if tree else radius+.42)):
            return
        if tree:
            if (reveal.distance(point)<2.5 or len(old.query(point,'dwithin',distance=5.8)) or
                    any(p.distance(point)<8.3 for p in stems)):
                return
            stems.append(point)
        distance = min(roads.distance(point),access.distance(point)+3.)
        patch = int((point.x%1000)//125 + 8*((point.y%1000)//125))
        rows.append((point.x,point.y,height,radius,rng.uniform(0,360),distance,
                     code,65,rng.integers(256),patch))

    # A few spreading trees along the carry walk, taller windbreak behind
    # the building. The hardstand and trailer bed remain free of stems.
    for key,seed,reach,count in [('WALK',211,8,52),('REF0066',557,16,58),('GARAGE',71,12,24)]:
        path = g[key] if key=='WALK' else g[key].exterior
        for i in range(count):
            rng = np.random.default_rng([seed,i])
            ref = path.interpolate(rng.uniform(0,path.length))
            p = sh.Point(np.array(ref.coords[0])+rng.uniform(-reach,reach,2))
            add(p,rng.uniform(14.,21.),rng.uniform(4.6,6.8),rng.choice([1,3,5,11]),rng)

    # Low sweeps on the unmanaged shoulder of each work area. Leave the
    # front walk, delivery apron, staff clearances and view of the door bare.
    for key,seed in [('WALK',72),('GARAGE',73),('REF0066',74),('BAY1',75),('BAY2',76)]:
        path = g[key] if key=='WALK' else g[key].exterior
        for i in range(int(path.length*.48)):
            rng = np.random.default_rng([seed,i])
            ref = np.array(path.interpolate(rng.uniform(0,path.length)).coords[0])
            center = ref + rng.uniform(-5,5,2)
            for j in range(6):
                p = sh.Point(center+rng.normal(size=2)*.92)
                if j<2:
                    add(p,rng.uniform(.51,1.25),rng.uniform(.52,.94),land.UNDER+rng.choice([5,6,26]),rng)
                else:
                    add(p,rng.uniform(.17,.42),rng.uniform(.25,.5),land.UNDER+18,rng)
    print('Private shade trees',len(stems),'ground layer',len(rows)-len(stems))
    return np.concatenate((left,np.array(rows,dtype=land.ROW)))
