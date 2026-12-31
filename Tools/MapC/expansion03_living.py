"""Build the circuit's opt-in road and property layers with QGIS Python.

Run at project root after baking Raw. The default target is a new profile.
The final launcher consumes Profile, County, Network and Ranch together.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys


STEPS = ('profile', 'roads', 'drives', 'county', 'power', 'ranch', 'verify')


def build(root, first, last, staged):
    if not root.resolve().is_relative_to(Path('Saved/Expansion03').resolve()):
        raise ValueError('Use a private Expansion03 output')
    if STEPS.index(first) > STEPS.index(last):
        raise ValueError('Invalid build range')
    raw, profile, drives, county, network, ranch = (
        root/name for name in ('Raw', 'Profile', 'Drives', 'County', 'Network', 'Ranch'))
    approved = Path('Saved/LivingCounty011')
    baseline = approved/'ArcLiving/Ridge3'
    power = network/'Power.txt'

    def run(script, *args):
        print(script, *args, flush=True)
        subprocess.run([sys.executable, '-B', '-u', Path(__file__).with_name(script+'.py'),
                        *args], check=True)

    for step in STEPS[STEPS.index(first):STEPS.index(last)+1]:
        if step == 'profile':
            run('living_highway', raw, profile, '--circuit')
        elif step == 'roads':
            if (profile/'Yard/Roads01.txt').exists():
                raise FileExistsError('Already dressed')
            import roads01
            roads01.finish(profile)
        elif step == 'drives':
            drives.mkdir()
            run('living_addresses', profile, drives, '--baseline', approved/'ArcLivingDrives')
        elif step == 'county':
            county.mkdir()
            run('living_county', profile, drives, county, '--baseline', baseline)
        elif step == 'power':
            network.mkdir()
            run('living_power', profile, county, network, '--corridor', approved/'ArcRoads/Ridge3')
        elif step == 'ranch':
            ranch.mkdir()
            intake = Path('Saved/Ranch01/approved.json')
            approved_paths = json.loads(intake.read_text(encoding='utf-8-sig'))
            if not approved_paths:
                raise ValueError('No verified intake')
            source = staged or Path(approved_paths[0]).parent
            shutil.copyfile(intake, ranch/'approved.json')
            run('ranch_fit', profile, county, power, source, ranch)
        elif step == 'verify':
            run('test_living_highway', raw, profile)
            run('test_roads01_lot', approved/'ArcRoads/Ridge3', profile, '--circuit')
            run('test_roads01_paint', profile/'Yard')
            run('test_roads01_controls', profile)
            run('test_roads01_signs', profile/'Yard')
            run('test_living_drives', profile, drives)
            run('test_living_county', profile, county, '--baseline', baseline)
            run('test_living_power', profile, county, network)
            run('test_ranch_fit', profile, county, power, ranch/'approved.json', ranch)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path('Saved/Expansion03'))
    parser.add_argument('--first', choices=STEPS, default=STEPS[0])
    parser.add_argument('--last', choices=STEPS, default=STEPS[-1])
    parser.add_argument('--staged', type=Path)
    build(**vars(parser.parse_args()))
