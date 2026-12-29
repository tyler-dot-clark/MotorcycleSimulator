"""QGIS Python. Dress a fresh, isolated Expansion 02 copy; never edit the control."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import zlib

import roads01_lot as lot
import roads01_controls as controls
import roads01_signs as signs
import roads01_paint as paint


def coverage(root, roads, priority):
    yard = root/'Yard'
    with (yard/'RoadsSigns.csv').open(encoding='utf8') as src:
        signs_by_leg = {}
        for item in csv.DictReader(src):
            signs_by_leg.setdefault(int(item['leg']), []).append(item)
    with (root/'Coverage.csv').open('w', newline='', encoding='utf8') as dst:
        w = csv.writer(dst)
        w.writerow('profile,key,name,leg,parent,start_m,end_m,kind,lanes,width_m,shoulder,surface,design_mph,style,road_quads,edge_m,passing_parent_m,exception,junction,sign,legend,arrow,exit,held,control,priority,control_station_m,line'.split(','))
        for r in roads:
            for direction in (1, -1):
                leg = r['slot']*direction
                side = 'forward' if direction == 1 else 'reverse'
                lines = next((d for d in r['directions'] if d['direction']==side), {})
                info = signs_by_leg.pop(leg, [])
                if not info:
                    info = [dict(status='excluded direction' if r['direction'] != 'Two-way' else 'no graph movement')]
                rule = priority.get(leg, {})
                for i in info:
                    w.writerow([root.name, r['key'], r['name'], leg, r['parent'], r['parent_begin_m'],
                                r['parent_end_m'], r['kind'], r['lanes'], r['width_m'], r['shoulder'],
                                r['surface'], r['speed_mph'], r['style'], r['quads'], lines.get('edge_m', 0),
                                json.dumps(lines.get('passing_parent_m', [])), r.get('reason', ''),
                                *(i.get(k,'') for k in ('junction','status','legend','arrow','exit','blocked')),
                                *(rule.get(k,'') for k in ('control','priority','post_m','line'))])
        if signs_by_leg:
            raise ValueError('Unknown sign approach')


def finish(root):
    yard = root/'Yard'
    plan = json.loads((root/'Lot.json').read_text())
    if not json.loads((yard/'Surface.json').read_text()).get('roads01_lot'):
        raise ValueError('Generate isolated parking footprint first')
    markings = paint.generate(yard)
    panels = signs.generate(yard)
    priority = controls.generate(yard, markings['roads'])
    coverage(root, markings['roads'], priority)
    with (yard/'ParkingProbe.txt').open('w', encoding='ascii', newline='\n') as f:
        for xy in plan['route']:
            f.write('R %.7f %.7f\n' % tuple(xy))
        for bay in plan['stalls']:
            f.write('S %.7f %.7f %.7f %.7f\n' % (*bay['center'], *bay['head']))
    files = ['RoadsPaint.bin', 'RoadsSigns.txt', 'RoadsLot.txt', 'ParkingProbe.txt', 'RoadsControls.txt']
    # Sidecars bind to this profile. Keep the contact manifest unchanged.
    with (yard/'Roads01.txt').open('w', encoding='ascii', newline='\n') as f:
        for name in ('ExpansionInputs.txt', *files):
            f.write(f'{name} {zlib.crc32((yard/name).read_bytes())}\n')
    summary = dict(profile=root.name, roads=len(markings['roads']), paint=markings['quads'],
                   stalls=len(plan['stalls']), controls=priority, **panels)
    print(summary, flush=True)
    summary['sha256'] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                         for p in [root/'Coverage.csv', yard/'Roads01.txt', yard/'RoadsSigns.csv',
                                   yard/'PaintCoverage.json', *(yard/n for n in files)]}
    (root/'Roads01.json').write_text(json.dumps(summary, sort_keys=True, indent=2)+'\n')
    return summary


def generate(control, destination):
    lot.generate(control, destination)
    return finish(destination)


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('control', type=Path)
    args.add_argument('destination', type=Path)
    opt = args.parse_args()
    generate(opt.control, opt.destination)
