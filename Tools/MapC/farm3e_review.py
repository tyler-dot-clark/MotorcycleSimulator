"""Assemble only local, full-resolution evidence. No copy of the private profile."""
import csv
import json
import os
import re
from pathlib import Path
import sys

import numpy as np
from PIL import Image
from farm3e_verify import mesh, run, evidence, ROOT, OUT, RUNS

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'SaddleGap'))
from farm3e_pacing import coverage, crops, EXPECTED_CROPS

# Labels are views, never a list of spawn points.
PLACES = [
    "Boathouse Lane / turning onto gravel", "Farm Lane / returning to asphalt",
    "West driveway / outbound", "Pasture edge / homeward",
    "The hay barn / outbound","Working entrance / homeward",
    "Public turn / facing the gates","Hay fields / homeward",
    "Workshop Drive / leaving Motor Works","Landing Road / westbound",
    "Canoe Approach / outbound","Canoe Approach / return",
    "Canoe Yard / into the yard","Workshop Drive / riding home"
]
BRANCHES = ["Landing east / westbound","Landing east / eastbound",
            "Summer Row / out","Summer Row / back",
            "Old Landing Road / out","Old Landing Road / back",
            "Boathouse west / northbound","Boathouse west / southbound",
            "Boathouse link / eastbound","Canoe Approach / outbound",
            "Canoe Approach / return","Landing link / westbound",
            "Landing link / eastbound","Canoe Yard / return"]
DETAIL=[f"Gate {g} / {side}" for g in range(1,7) for side in ("looking in","looking out")]+[
    "Hay barn / sliding leaves","Porch / front drive"]
NODES=["Workshop Drive / Landing east", "Old Landing Road / crossing",
       "Canoe Approach / west junction", "Summer Row / junction", "Canoe Yard / entrance",
       "Farm Lane / gravel end","Motor Works / building","Canoe Landing / shop",
       "Canoe Yard / turnaround","West drive / private entrance","East drive / private entrance",
       "Barn / turnout","Crops / track","Public turn / gates"]
SCENES = [
    ("Ride","Noon",PLACES), ("Evening","Golden hour",PLACES),
    ("Dawn","Sunrise",PLACES), ("Low","Night · low",PLACES),
    ("High","Night · high",PLACES), ("Branches","Other roads · noon",BRANCHES),
    ("Detail","Farm details · golden hour",DETAIL), ("Nodes","Junctions",NODES),
    ("Shop","Paddles & Bait",["Arrival / looking west","Store reveal / west","Approach / southwest",
        "Entrance / south","Visitor turn / southeast","Gravel court / southeast","Porch / south",
        "Frontage / south","Rentals / south","Service yard / southwest","Boat shelter / west",
        "Leaving / east","Next entrance / southwest","Visitor turn / high beam"]),
    ("Bank","Waterfront",["Carry / west","Bridge approach / west","River edge / southwest",
        "Carry / east","Deck / glance toward creek","River edge / northwest","Landing / east",
        "Creek / north","Creek / south","Deck / northwest","Water level / east",
        "Landing / west","Above the riverbank","Return to Canoe Approach"]),
    ("Air","Above the county",NODES), ("Barn","Barn · noon",["Barn / angle "+str(i+1) for i in range(14)])
]
ROAD_VIEWS={19:(0,8),20:(0,9),21:(5,6),22:(5,9),61:(5,11),62:(5,8),
            63:(0,10),64:(0,12),18:(5,0),65:(5,2),68:(5,4),201:(0,0),202:(0,4)}
DRIVEN={19:"3/4/5",20:"3/5",21:"3/5",22:"3",61:"3/5",62:"3/5",63:"3",201:"3/4",202:"4/5"}
ROAD_STYLES={19:(32,0),20:(0,46),21:(-31,-3),22:(0,-25),61:(-5,45),
             62:(0,-38),63:(0,-29),64:(0,44),18:(4,-28),65:(-32,-6),68:(-40,3),
             201:(38,0),202:(42,0)}


def local(path):
    assert path.is_file(),path
    return Path(os.path.relpath(path,OUT)).as_posix()


def stills():
    sets=[]
    sig=None
    for tag,name,names in SCENES:
        pictures=[]
        cameras=[]
        for v in 'AB':
            log=evidence(tag+v)
            lines=log.splitlines()
            ledger=coverage(lines,v=='B')
            if ledger:
                sig=sig or ledger
                assert sig==ledger
            assert crops(lines,True)==EXPECTED_CROPS
            views=re.findall(r'Living view (Saddle_C1_\d+_FC\d+) .*?eye=(\S+) aim=(\S+) hour=(\S+)',log)
            if tag in ("Shop","Bank"):
                views=[(k,"fixed site inspection",k,"12") for k in re.findall(r"SaddleView (Saddle_C1_\d+_FC\d+)",log)]
            assert len(views)==14,(tag,len(views))
            if tag in ('High','Low'):
                assert log.count('Crop inspection=0 high='+str(int(tag=='High')))==14
            cameras.append(views)
            photos=[]
            for key,*_ in views:
                file,=(run(tag+v)/'Saved/Screenshots').rglob(key+'.png')
                with Image.open(file) as im:
                    assert im.size==(1920,1080)
                    im.verify()
                photos.append(local(file))
            pictures.append(photos)
        assert cameras[0]==cameras[1],tag+' poses differ'
        sets.append(dict(name=name,hour=cameras[0][0][-1],names=names,pairs=list(zip(*pictures))))
    return sets


def motion():
    data=[]
    for v in 'AB':
        tag='Motion'+v
        log=evidence(tag)
        rows=re.findall(r'Living motion (Living_\d_\d+) t=(\S+) station=(\S+) dir=(\S+) speed=(\S+)',log)
        shots={f.stem:local(f) for f in run(tag).rglob('Living_*.jpg')}
        assert rows and len(rows)==len(shots)
        data.append((rows,shots))
    assert data[0][0]==data[1][0]
    return [[[data[v][1][k] for v in range(2)] for k,*_ in data[0][0] if k.startswith(f'Living_{clip}_')] for clip in range(3)]


def survey():
    axis,xyz,faces,tags=mesh()
    log=evidence('RideB')
    roads=[r.split(maxsplit=7) for r in (ROOT/'Roads.txt').read_text().splitlines()]
    sites=np.loadtxt(ROOT/'FarmSites.txt')
    access=json.loads((ROOT/'Access.json').read_text())
    counts={int(i):int(n) for i,n in re.findall(r'Farm3E road=(\d+) .*?laneFaces=(\d+)',log)}
    grass={int(i):int(n) for i,n in re.findall(r'Farm3E verge road=(\d+) .*?tufts=(\d+)',log)}
    fittings=re.findall(r'Farm3E site=(\d+) type=(\d+) parts=(\d+) role=(\S+)',log)
    assert len(roads)==len(counts)==len(grass)==13 and len(fittings)==len(sites)==21
    rows=[]
    lines=[]
    markers=[]
    junctions=[]
    for road,first,count,_,_,length,_,name in roads:
        i=int(road)
        p=axis[int(first):int(first)+int(count),1:3]
        n=int(np.sum((tags[:,0]==i)&(tags[:,3]==1)))
        loose=i==202
        assert n==counts[i] and grass[i]>0 and abs(np.linalg.norm(np.diff(p,axis=0),axis=1).sum()-float(length))<.3
        note="Retain surveyed terminal and markings" if i==63 else "Retain specialist concrete" if i==64 else ""
        status="Powered route "+DRIVEN[i] if i in DRIVEN else "Parked helmet and mesh only"
        rows.append(["road",road,name,"gravel tracks" if loose else "seal and edge",length,length,"axis m",n,"lane faces",grass[i],status,note])
        sample=np.unique(np.r_[0:len(p):4,len(p)-1])
        lines.append(dict(id=i,name=name,shape=p[sample].round(2).tolist(),offset=ROAD_STYLES[i],
                          length=round(float(length),1),status=status,n=n,tufts=grass[i],view=ROAD_VIEWS[i]))
    for j in sorted(set(tags[:,1])-{0}):
        f=(tags[:,1]==j)&(tags[:,3]==5)
        q=xyz[faces[f,:3].flatten(),:2].mean(axis=0)
        junctions.append(q.tolist())
        rows.append(['node',j,'intersection','surface class',sum(f),sum(f),'faces',sum(f),'source faces','','shared render path and mesh','Preserve junction ownership'])
    assert sum(r[4] for r in rows if r[0]=='node')==1211
    for site,(idx,kind,parts,role) in zip(sites,fittings):
        assert int(kind)==site[0]
        eligible=int(int(kind)<10)
        assert eligible==int(int(parts)>0)
        view={1:(6,13),2:(0,3),3:(6,12),4:(0,0),5:(0,6),6:(0,2),7:(0,3)}.get(int(idx))
        if kind in ('8','9'):
            view=(6,2*((int(idx)-8)//2)+1)
        markers.append(dict(id=idx,xy=site[1:3].tolist(),role=role,view=view))
        rows.append(['site',idx,role,kind,eligible,eligible,'records',parts,'finish parts','',
                     'runtime inventory and posed view' if eligible else 'carry survey',
                     '' if eligible else 'Timber bearing retained for deck alignment'])
    for k,item in access['profiles'].items():
        # Survey lengths do not imply continuous visual eligibility in concrete and overlapping aprons.
        rows.append(['access',k,item['privilege'],item['surface'],'','','profile m',item['length_m'],'authored length','',
                     'data only','Measured within shared surface batches, no individual runtime counter'])
    for k,n,why in [('concrete',int(sum(tags[:,2]==5)),'Retain slab and parking'),('carry',2,'Timber bearing and deck'),
                    ('terminal',9522,'Retain survey skin cuts'),('parking',488,'Retain marked parking finish')]:
        rows.append(['retained',k,k,'preserve',0,0,'replacements',n,'source or split faces','','source or logs',why])
    with (OUT/'Coverage.csv').open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.writer(f)
        writer.writerow('type id owner role eligible applied units count counter verge_tufts verification exclusions'.split())
        writer.writerows(rows)
    water=np.loadtxt(ROOT/'Water.txt')
    streams=[]
    for k in [1,11]:
        reach=water[water[:,0]==k]
        streams.append(reach[::4,2:4].round(2).tolist())
    # Actual loose court boundaries and private branches. No fabricated connections.
    edges=set()
    for f in faces[(tags[:,2]==2)&(tags[:,0]==0)&(tags[:,1]==0),:3]:
        for a,b in zip(f,(f[1],f[2],f[0])):
            key=tuple(sorted((int(a),int(b))))
            if key in edges: edges.remove(key)
            else: edges.add(key)
    return dict(roads=lines,sites=markers,nodes=junctions,streams=streams,
                loose=xyz[np.array(sorted(edges)),:2].round(2).tolist())


def render(data, name="Review.html"):
    template=Path(__file__).with_suffix('.html').read_text(encoding='utf-8')
    body=template.replace('__FARM_DATA__',json.dumps(data,separators=(',',':'),ensure_ascii=False))
    (OUT/name).write_text(body,encoding='utf-8')


if __name__=='__main__':
    def read(name):
        return json.loads((OUT/name).read_text(encoding='utf-8'))
    rejected,=RUNS.glob('*-FC3RideB/Saved/Screenshots/*/Saddle_C1_06_*.png')
    report=dict(scenes=stills(),map=survey(),clips=motion(),rejected=local(rejected),edge=read("Contact.json")['edge'],
                pace=read('Reference.json')+read('FinalPace.json'))
    print(len(report['scenes'])*14,'matched views and',list(map(len,report['clips'])),'paired frames')
    render(report)
    for ref in re.findall('href="([^"#]+)"',(OUT/'Review.html').read_text(encoding='utf-8')):
        if ref.startswith('https://'):
            continue
        assert (OUT/ref).is_file(),ref
