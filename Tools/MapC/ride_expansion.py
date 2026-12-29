"""Check Expansion 02 virtual rider plans and optional UE logs (standard library).

python -B Tools/MapC/ride_expansion.py <First-Loop> --yard <Creek/Yard> --route 12 13 16
Append --logs <run.log> ... to require powered evidence. No files written.
"""
import argparse
import csv
from pathlib import Path
import re


def require(condition, message):
    if not condition:
        raise ValueError(message)


def plans():
    source = Path(__file__).resolve().parents[2] / 'Source/MotorcycleSimulator/ExpansionRide.inl'
    text = source.read_text(encoding='utf-8')
    routes = {}
    for index, body in re.findall(r'case (\d+):(.*?)break;', text, re.S):
        groups = re.findall(r'L\.Legs(?:=|\.Append\()\{([\d,\s-]+)\}', body)
        chunks = [list(map(int, group.split(','))) for group in groups]
        if index == '16':
            require('I<10;' in body and chunks[1] == [68, -68], 'Unexpected shuttle')
            chunks[1] *= 10
        else:
            require(len(chunks) == 1, 'Unexpected sequence in ' + index)
        routes[int(index)] = sum(chunks, [])
    require({12, 13, 14, 15, 16} <= routes.keys(), 'Missing core plans')
    require(routes[13] == [-x for x in reversed(routes[12])], 'Creek reverse')
    return routes


def original(legs):
    # In the pilot, Boathouse west and east partition the original FC-0062.
    # Require both consecutive pieces. Never credit FC-0201 for slot 201.
    result = []
    i = 0
    while i < len(legs):
        k = legs[i]
        if abs(k) in (62, 201):
            pair = legs[i:i+2]
            require(pair in ([62, 201], [-201, -62]), 'Broken Boathouse split')
            k = 62 if k > 0 else -62
            i += 1
        result.append(f'FC-{abs(k):04}{"F" if k > 0 else "R"}')
        i += 1
    return result


def audit(root, routes, yard):
    def rows(name):
        with (root / (name + '.csv')).open(encoding='utf-8-sig', newline='') as f:
            return list(csv.DictReader(f))

    directions = {r['leg']: r for r in rows('directions')}
    turns = {(r['incoming'], r['outgoing']): r for r in rows('movements')}
    rides = rows('rides')
    if yard:
        def table(name):
            lines = (yard / (name + '.txt')).read_text(encoding='utf-8-sig').splitlines()
            return {int(x[0]): x[1:] for x in map(str.split, lines)}
        endpoints, roads, keys = map(table, ('Ends', 'Roads', 'SegmentKeys'))
        patches = table('Junctions')
    for index, legs in routes.items():
        signed = original(legs)
        require(signed[0] == 'FC-0019R' and signed[-1] == 'FC-0019F', 'Home ends')
        if index in (12, 14):
            name = {12: 'Old Mill Creek', 14: 'First Saturday'}[index]
            require(signed == [r['leg'] for r in rides if r['ride'] == name], name)
        for a, b in zip(signed, signed[1:]):
            prev, nxt = directions[a], directions[b]
            node = prev['destination']
            require(node == nxt['origin'], f'Disconnected {a} {b}')
            if (a, b, node) == ('FC-0063F', 'FC-0063R', 'N068'):
                continue  # approved turnaround on the landing pad
            if index in (16, 19) and a[:7] == b[:7] == 'FC-0068':
                continue  # instrumented in-road U-turn, not a graph movement
            if index == 20 and (a, b) == ('FC-0072F', 'FC-0072R'):
                continue  # 4000 m in-road U-turn before the Saddle Gap junction
            turn = turns[a, b]
            require(node == turn['node'] and prev['to_patch'] == turn['patch'] == nxt['from_patch'],
                    f'Unexpected junction {a} {b}')
        if yard:
            last = None
            for leg in legs:
                k = abs(leg)
                identity = {62: 'boathouse.west', 201: 'boathouse.east'}.get(k, f'FC-{k:04}')
                require(keys[k][1] == 'segment:' + identity, f'Wrong slot {k}')
                a, b, ja, jb = map(int, endpoints[k])
                if leg < 0:
                    a, b, ja, jb = b, a, jb, ja
                if last:
                    require((a, ja) == last and (ja in patches or (k == 63 and a == 68)),
                            f'Runtime turn {leg} at {a}/{ja}, expected {last}')
                last = b, jb
                if k not in (62, 201):
                    length = float(directions[f'FC-{k:04}F']['length_m'])
                    require(abs(float(roads[k][4]) - length) < .05, f'Clipped or changed {leg}')
        print(f'Plan {index}: {len(legs)} signed legs, original controls passed'
              + (', generated graph passed' if yard else ''))


def powered(path, routes):
    text = path.read_text(encoding='utf-8', errors='replace')
    require('FireTowerTest PASSED' in text, f'Unsuccessful or incomplete {path}')
    seen = []
    legs = []
    current = None
    for line in text.splitlines():
        if 'MapCLap ' not in line:
            continue
        attrs = dict(re.findall(r'(\w+)=([\d.-]+)', line))
        if 'MapCLap start ' in line:
            require(current is None, 'Unfinished previous lap')
            current = int(attrs['route'])
            legs = []
            length = float(attrs['length'])
        elif 'MapCLap leg=' in line:
            require(int(attrs['leg']) == len(legs) + 1, 'Out-of-order leg')
            legs.append(int(attrs['signedRoad']))
        elif 'MapCLap complete ' in line:
            require(current == int(attrs['route']) and legs == routes[current], f'Wrong sequence {legs}')
            progress = float(attrs['progress'])
            require(0 <= length - progress < 2.1 and attrs['failures'] == '0', 'Incomplete route')
            require(attrs['dropped'] == '0', 'Lost steps')
            require(63 not in legs or attrs['pad'] == '1', 'No Canoe Landing pad')
            if current == 16:
                require(re.findall(r'Expansion powered cycle=(\d+)', text) == list(map(str, range(1, 11))),
                        'Incomplete release ledger')
            if current == 19:
                require(re.search(r'Expansion request id=2005 .*?MapCLap leg=4 signedRoad=-68 .*?Expansion cancel id=2005', text, re.S)
                        and 'Expansion active id=2005' not in text, 'Reversal did not cancel outstanding load')
            print(f'{path} route {current}: powered progress {progress:.2f} m, real-time={attrs["real"]}, legs {legs}')
            seen.append(current)
            current = None
    require(current is None and seen, f'No complete lap {path}')
    if 'Expansion repeat route=' in text:
        require(len(seen) == 2 and seen[0] == seen[1], 'Missing warm repeat')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('first_loop', type=Path)
    parser.add_argument('--yard', type=Path)
    parser.add_argument('--route', type=int, nargs='+')
    parser.add_argument('--logs', type=Path, nargs='+')
    args = parser.parse_args()
    all_routes = plans()
    selection = {i: all_routes[i] for i in args.route or all_routes}
    audit(args.first_loop, selection, args.yard)
    for log in args.logs or ():
        powered(log, selection)
