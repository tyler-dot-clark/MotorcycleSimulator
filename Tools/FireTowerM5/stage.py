"""Stage a sealed, self-contained M5 runtime folder beside the generated candidate."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import shutil
import tempfile
from osgeo import ogr
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'FireTowerM4'))
from parent import ORIGIN,AXES

ROOT=Path(__file__).resolve().parents[2]
REF='932ed001ca68b083b1a5cd98bb3fa7a1bbcbba344a6a6b0b144c634e974c79c6'
NAMES=['NW.cell','NE.cell','SW.cell','SE.cell','QT.route','WO.route','plant.bin','works.bin']


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify(folder):
    if sha(folder/'manifest.json')!=REF:
        raise ValueError('Expected the reviewed WO-01 manifest')
    manifest=json.loads((folder/'manifest.json').read_bytes())
    for name,expected in manifest['files'].items():
        if sha(folder/name)!=expected:
            raise ValueError('Changed M4 input '+name)


def features(folder):
    ogr.UseExceptions()
    dataset=ogr.Open(str(folder/'study.gpkg'),0)
    items=[]
    for f in dataset.GetLayerByName('roadside'):
        kind=f.GetField('type')
        if kind not in ('wall','rail','clearing'):
            continue
        geom=f.geometry()
        if kind=='clearing':
            geom=geom.GetGeometryRef(0)
        vertices=geom.GetPoints()
        record=struct.pack('<III',('wall','rail','clearing').index(kind),int(f.GetField('side')=='right'),len(vertices))
        for v in vertices:
            local=((v[0],v[1],v[2] if len(v)>2 else ORIGIN[2])-ORIGIN)*AXES
            record+=struct.pack('<ddd',*local)
        items.append(record)
    return b'WOWORK05'+struct.pack('<I',len(items))+b''.join(items)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('candidate',type=Path)
    ap.add_argument('output',type=Path)
    ap.add_argument('--study',type=Path,default=ROOT/'Saved/FireTowerM4/build-20261222-001516-075-844')
    args=ap.parse_args()
    verify(args.study)
    root=(ROOT/'Saved/FireTowerM5').resolve()
    dest=args.output.resolve()
    if dest.exists() or not dest.is_relative_to(root):
        raise ValueError('Choose a new runtime folder under Saved/FireTowerM5')
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as work:
        stage=Path(work)/'Data'
        stage.mkdir()
        (stage/'works.bin').write_bytes(features(args.study))
        for name in NAMES[:-1]:
            shutil.copyfile(args.candidate/name,stage/name)
        index=stage/'M5.index'
        with index.open('wb') as stream:
            for name in NAMES:
                data=(stage/name).read_bytes()
                stream.write(struct.pack('<I',len(data))+hashlib.sha1(data).digest())
                print(name,len(data),sha(stage/name))
        print('M5.index',hashlib.sha1(index.read_bytes()).hexdigest().upper())
        stage.rename(dest)


if __name__=='__main__':
    main()
