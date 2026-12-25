"""Validate a dressed bake. Optionally compare actual UE logs from two looks."""
import argparse
import json
from pathlib import Path
import re
import tempfile

import numpy as np

import riparian as shore
from landscape import read_rows
from places import _sample
from region import check
from test_pilot import manifest


def check_roles(data):
    check(data.ndim==2 and data.shape[1]==6 and np.isfinite(data).all(),'Invalid Shore.txt')
    role,uid,x,y,yaw,scale = data.T
    check(np.isin(role,[1,2]).all() and np.unique(role).size==2,'Missing stone group')
    check(len(set(uid))==len(data) and (uid==np.uint32(uid)).all(),'Unstable stone identity')
    check((abs(scale-1.)<=.50).all(),'Out of scale')
    reach = np.where(role==1,.27,.074)*scale
    check((shore.clearance(np.c_[x,y])>reach).all(),'Object in working opening')


def check_access(rows):
    xy = np.column_stack([rows['x'],rows['y']])
    reach = np.where(rows['code']<32,.5,rows['radius']*.76)
    margin = shore.clearance(xy)-reach
    check((margin>0).all(),'Vegetation in access envelope')
    return float(margin.min())


def compare_logs(review,standard,demo):
    role_counts = np.bincount(np.loadtxt(review/'Shore.txt')[:,0].astype(int))
    def evidence(log):
        text = log.read_text(encoding='utf8',errors='replace')
        pattern = (r'Shore role=(\d+) count=(\d+) meshes=(\d+) procedural=(\d+) '
                   r'poseCRC=(\w+) boundsErrorCm=([\d.]+)')
        rows = re.findall(pattern,text)
        check(len(rows)==2 and 'Shore rejected' not in text,'Incomplete runtime comparison')
        return {int(k):(int(n),int(mesh),int(proc),crc,float(err))
                for k,n,mesh,proc,crc,err in rows}
    a,b = evidence(standard),evidence(demo)
    check(all(a[k][0]==role_counts[k] for k in (1,2)),'Logs do not match the requested bake')
    check(a[2]==b[2],'Changed unrelated shingle placement')
    count,static,proc,key,_ = a[1]
    check(static==0 and count==proc and count>0,'Control should use procedural cobbles')
    check(b[1][:4]==(count,count,0,key) and b[1][4]<.1,'Mismatched static replacement')
    print('Procedural/static',a,b)


def verify(base, review, previous=None):
    creek = 'wash_rock' in json.loads((review/'Surface.json').read_text())['shore']
    actual = manifest(review)
    for name,digest in manifest(base).items():
        if name not in ['Surface.json','Living.bin','Woodland.bin','Woods.bin']:
            check(actual[name]==digest,'Unrelated data changed '+name)
    data = np.loadtxt(review/'Shore.txt')
    check_roles(data)
    q = data[:,2:4]
    heights = _sample(review/'Surface.bin',q*[1,-1],terrain=True)
    channels = shore.Channels(np.loadtxt(review/'Water.txt'))
    edge,level,width = channels.sample(q)
    h = heights-level
    lateral = edge+.5*width-np.where(data[:,0]==1,.26,.073)*data[:,5]
    check(lateral[width<6.].min()>1.1,'Stone inside creek center')
    for large in (True,False):
        subset = h[(width>6.)==large]
        check((subset<0.).sum()>10 and (subset>0.).sum()>10,'Missing gravel at waterline')
    old,new = (read_rows(p/'Woods.bin') for p in (base,review))
    if previous:
        prior = manifest(previous)
        check({n for n,v in actual.items() if prior[n]!=v}==
              {'Woods.bin','Woodland.bin','Surface.json','Shore.txt'},'Unrelated output changed')
        before = read_rows(previous/'Woods.bin')
        then = np.loadtxt(previous/'Shore.txt')
        n = len(then)
        check(np.array_equal(then,data[:n]) and (width[n:]<6.).all(),'Moved stones')
        check(all(np.array_equal(before[k],new[k][:len(before)]) for k in before.dtype.names
                  if k!='height'),'Relocated earlier plants')
        xy = np.c_[new['x'],new['y']].astype(float)
        changed = np.r_[before!=new[:len(before)], np.ones(len(new)-len(before),bool)]
        check((channels.sample(xy[changed])[2]<6.).all(),'Brush changed on large river')
        print('Narrow stream additions',len(data)-n,'stones,',len(new)-len(before),'plants')
    margin = check_access(new)
    xy = np.c_[new['x'],new['y']].astype(float)
    along,side = shore.carry(xy)
    patch = xy[(along>19.) & (along<shore.LENGTH+106.) & (side<178.)]
    edge,water,_ = channels.sample(patch)
    wet = edge<3.5
    ground = _sample(review/'Surface.bin',patch[wet]*[1,-1],terrain=True)
    check((ground>=water[wet]).all(),'Root in water')
    print('Minimum lateral root distance m',side[(along>=0.) & (along<shore.LENGTH)].min(),
          'across launch',side[(along>shore.LENGTH-33.) & (along<shore.LENGTH)].min())
    def distant(block):
        xy = np.c_[block['x'],block['y']].astype(float)
        along,side = shore.carry(xy)
        return block[(along<18.) | (along>shore.LENGTH+107.) | (side>179.)].tobytes()
    check(distant(old)==distant(new),'Remote woods changed')
    for bad in ('duplicate','scale','access','root'):
        trial = data.copy()
        try:
            if bad=='duplicate':
                trial[1,1] = trial[0,1]
            if bad=='scale':
                trial[0,5] = 4.
            if bad=='access':
                trial[0,2:4] = shore.SHORE
            if bad=='root':
                trees = new.copy()
                trees[0]['x'],trees[0]['y'] = shore.SHORE
                check_access(trees)
            check_roles(trial)
        except ValueError:
            continue
        raise AssertionError('Accepted '+bad)
    with tempfile.TemporaryDirectory() as scratch:
        other = Path(scratch)/'replay'
        shore.build(base,other,creek)
        check(manifest(other)==actual,'Nondeterministic shoreline')
    print('PASS',len(data),'fragments,',len(new),'plants,',len(actual),
          'files reproduced, four corruptions rejected, minimum reserve margin m',margin)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('base',type=Path)
    parser.add_argument('review',type=Path)
    parser.add_argument('--logs',nargs=2,type=Path,metavar=('PROCEDURAL','STATIC'))
    parser.add_argument('--compare',type=Path,help='Optional original shoreline to check the creek-only pass')
    args = parser.parse_args()
    verify(args.base,args.review,args.compare)
    if args.logs:
        compare_logs(args.review,*args.logs)
