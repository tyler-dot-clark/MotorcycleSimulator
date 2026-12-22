"""Exercise the real M6 summary on new copies of an archived or completed trial."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

TOOL = Path(__file__).resolve().parents[1] / 'metrics.py'


def copy_run(src, target):
    (target/'Saved').mkdir(parents=True)
    for name in ('trial.json', 'run.log', 'hashes.txt'):
        shutil.copyfile(src/name, target/name)
    for csv in (src/'Saved').glob('Tower*.csv'):
        shutil.copyfile(csv, target/'Saved'/csv.name)


def run(source, scratch, expected):
    scratch.mkdir(parents=True)  # never reuse, write or delete original evidence

    def check(target, name, partial=False, reject=None, manifest=expected):
        cmd = [sys.executable, '-B', str(TOOL), str(target), '--expected', str(manifest)]
        if partial:
            cmd.append('--partial')
        p = subprocess.run(cmd, capture_output=True, text=True)
        if reject:
            if p.returncode == 0 or reject not in p.stderr or p.stdout:
                raise AssertionError(f'{name}: expected refusal for {reject}, received {p.stderr}')
            print(name, p.stderr.splitlines()[-1])
            return
        if p.returncode:
            raise AssertionError(p.stderr)
        result = json.loads(p.stdout)
        (scratch/(name+'.json')).write_text(p.stdout, encoding='utf8')
        print(name, result['status'], result['missing'])
        return result

    # Omit one side at a time, then restore E on the second copy.
    for label in ('DPace', 'EPace'):
        target = scratch/('without-'+label)
        target.mkdir()
        shutil.copyfile(source/'freeze.txt', target/'freeze.txt')
        for item in source.glob('*/trial.json'):
            if item.parent.name != label:
                copy_run(item.parent, target/item.parent.name)
        check(target, target.name, reject=label)
        interim = check(target, 'interim-'+label, partial=True)
        if interim['status'] != 'partial' or label not in interim['missing']:
            raise AssertionError('Partial output concealed the omission')

    target = scratch/'without-EPace'
    copy_run(source/'EPace', target/'EPace')
    result = check(target, 'restored-evidence', partial=True)
    if not {'DPace', 'EPace'} <= result.keys():
        raise AssertionError('Pace results unavailable')
    if not result['missing']:
        check(target, 'complete')

    # Even a consistently renamed group must still fail in partial mode.
    wrong = scratch/'wrong-input'
    wrong.mkdir()
    shutil.copyfile(source/'freeze.txt', wrong/'freeze.txt')
    for name in ('PrecisionEDrive', 'PrecisionECycle', 'FreshPrecisionECycle'):
        original = 'BaseEDrive' if name.endswith('Drive') else 'BaseECycle'
        copy_run(source/original, wrong/name)
    check(wrong, 'original-as-precision', partial=True, reject='expected single generation')

    wrong_original = scratch/'wrong-original'
    wrong_original.mkdir()
    shutil.copyfile(source/'freeze.txt', wrong_original/'freeze.txt')
    copy_run(source/'BaseEDrive', wrong_original/'Original')
    check(wrong_original, 'E-as-original', partial=True, reject='expected original mountain')

    # Prove the input digest comes from the pinned index, not just a label.
    fake = json.loads(expected.read_bytes())
    fake['single']['source'] = fake['original']['source']
    edited = scratch/'wrong-source.json'
    edited.write_text(json.dumps(fake), encoding='utf8')
    gen = fake['single']['generation']
    pin = Path('Selections')/'single'/'generations'/gen/'M6.index'
    (scratch/pin.parent).mkdir(parents=True)
    shutil.copyfile(expected.parent/pin, scratch/pin)
    check(wrong, 'wrong-source', partial=True, reject='wrong saved input', manifest=edited)
    print('M6 metrics checks passed')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path)
    p.add_argument('scratch', type=Path, help='Unused test output directory')
    p.add_argument('--expected', type=Path, help='Independent input manifest (default SOURCE/expected.json)')
    args = p.parse_args()
    run(args.source, args.scratch, args.expected or args.source/'expected.json')
