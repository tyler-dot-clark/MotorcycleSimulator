"""Generate independent saved copies for the two M6 edits. Never update a user file."""
import math
from pathlib import Path
import shutil
import sys

import numpy as np
from osgeo import ogr, gdal

from engineer import ORIGINAL, ROOT, inspect, require


def generate(dest, shift):
    gdal.UseExceptions()
    ogr.UseExceptions()
    require(not dest.exists(), f'Preserving {dest}')
    dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(ORIGINAL,dest)
    if shift:
        dataset=ogr.Open(str(dest),1)
        layer=dataset.GetLayerByName('spur')
        feature=layer.GetNextFeature()
        geom=feature.GetGeometryRef()
        v=np.array(geom.GetPoints())
        require(v.shape==(196,2),'Expected original sketch')
        if shift=='third':
            stations=np.r_[0.,np.hypot(*np.diff(v,axis=0).T).cumsum()]
            for j,s in enumerate(stations):
                if 100.<s<220.:
                    v[j,1]+=6.*math.cos(math.pi*(s-160.)/120.)**2
        elif shift==.2:
            v[161,0]-=.2
        else:
            stations=np.r_[0.,np.hypot(*np.diff(v,axis=0).T).cumsum()]
            i,=np.flatnonzero((v[:-1,1]<0)&(v[1:,1]>=0))
            c=stations[i]-v[i,1]*(stations[i+1]-stations[i])/(v[i+1,1]-v[i,1])
            for j,s in enumerate(stations):
                u=(s-c)/60.
                if abs(u)<1.:
                    v[j,0]-=shift*math.cos(math.pi*u/2.)**2
        for j,(x,y) in enumerate(v):
            geom.SetPoint_2D(j,x,y)
        layer.SetFeature(feature)
        dataset.ExecuteSQL('RECOMPUTE EXTENT ON spur')
        feature=geom=layer=dataset=None
    result=inspect(dest)
    expected={'third':(626.32855,519.62174,3206.57591),0:(619.93589,513.22908,3206.57591),.2:(619.92929,513.23731,3206.40472),8:(612.92363,508.79382,3198.59274)}
    if shift in expected:
        require(np.allclose([result[k] for k in ('length_m','crossing_m','east_m')],expected[shift],rtol=0,atol=.00001),'Fixture landmark error')
    require(result['changed_points']==(0 if not shift else 1 if shift==.2 else 39 if shift=='third' else 41),'Unexpected edit count')
    print(dest.name,result)


if __name__=='__main__':
    directory=ROOT/'Saved/FireTowerM6/Fixtures'
    if len(sys.argv)>1:
        shift=int(sys.argv[1])
        require(shift in (4,6),'Fallback test expects 4 or 6 m')
        generate(directory/f'bend{shift}.gpkg',shift)
    else:
        for name,shift in [('original',0.),('single',.2),('bend',8.)]:
            generate(directory/(name+'.gpkg'),shift)
