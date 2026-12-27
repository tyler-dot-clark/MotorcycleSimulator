"""Offline Farm3E auditor fixtures. Only synthetic data in a temporary directory."""
import json
from pathlib import Path
import tempfile
import unittest

from farm3e_pacing import HEADER, ORDER, compare
from test_artlab_pacing import fixture as legacy_fixture


def fixture(root, label, index):
    log = legacy_fixture(root, label, index)
    folder = log.parent
    seed = root / 'Saved/ArtLab01/Seed'
    for key in ('County', 'EngineAudio'):
        (seed / key).mkdir(parents=True, exist_ok=True)
    (seed / 'EngineAudio/AudioV2Session.txt').write_text('909')
    for p in (seed.with_suffix('.sha256'), folder / 'Seed.sha256'):
        p.write_text('sample')
    (folder / 'DLL.sha256').write_text('A' * 64)
    for p in (seed / 'County/Graphics.json', folder / 'Saved/Automation/CountyGraphics.json'):
        p.write_text(json.dumps(dict(light=0, cycle=0)))
    legacy = log.read_text()
    args = (f'-WheelRide -BalanceRide -County -CountyShowcase -noraytracing -nosplash -game -NoLiveCoding '
            f'-SkipTitle -CountyTest -unattended -MT07AudioV2 -ImpactAudition -MT07Session=909 '
            f'-UserDir="{folder}" -abslog="{log}" -SaddleSeconds=18 -MapCLand -MapCRegion '
            '-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,'
            'r.Lumen.DiffuseIndirect.Allow 0" -BoathouseCropTrial')
    trial = label[-3] == 'B'
    text = legacy.replace(' -BoathouseCropTrial', '').replace('-ManualRide',
        '-ManualRide ' + args + (' -FlintCountyFarm3E' if trial else ''))
    crops = ('BoathouseCrop BEND active=1 segments=132 plants=2376 digest=9d046a39\n'
             'BoathouseCrop POINT active=1 segments=131 plants=2050 digest=0575e422\n')
    activity = ('Farm3E active=1 roads=13 sites=21 stage=3 seams=11 junctionFaces=25 privateFaces=31 groundFaces=9\n'
                'Farm3E craft ready=1 materials=6 mesh=1\n'
                'FarmOak active=1 shade=7 stand=469 pages=5 digest=100c3dbe lods=5\n'
                'Farm3E planting templates=23 prepared=119333 rejected=11 signature=ab372a14\n'
                'Farm3E sites=21 applied=19 parts=19 retained=2\n'
                'Farm3E cover green=8 dry=6 fence=1 hay=4 pages=1 farCandidates=7 digest=abc12345\n')
    activity += ''.join(f'Farm3E site={i} type={kind} parts={int(i<=19)} role=fixture\n'
                        for i, kind in enumerate([1, 2, 3, 4, 5, 6, 7]+[9, 8]*6+[10, 11], 1))
    for r in (18, 19, 20, 21, 22, 61, 62, 63, 64, 65, 68, 201, 202):
        activity += (f'Farm3E verge road={r} owner=segment:{r} tufts=1\n'
                     f'Farm3E road={r} owner=segment:{r} laneFaces=13 metres=100\n')
    text = text[:text.index('Boathouse sites=')] + crops + (activity if trial else '') + (
        'GPU: NVIDIA GeForce RTX 3070\nBoathouse sites=21 cropVertices=9538\n') + legacy[legacy.index('MapCLap start'):]
    for i, start in enumerate((0, 330, 930, 1525, 2080, 2680), 1):
        text = text.replace(f'MapCLap leg={i} ', f'MapCLap leg={i} progress={start} ')
    # Synthetic one-metre samples, with consistent clock residue and frame ledger.
    path, = (folder / 'Saved').glob('MapCLap_*.csv')
    with path.open('w') as f:
        print(HEADER, file=f)
        for i in range(3006):
            offset = min(i, 3005-i)
            road = 19 if offset < 330 else 201 if offset < 930 else 202
            station = 323.54 if road == 19 else offset - 930 if road == 202 else 900-offset
            print(f'{i+1},{(i+1)/100},{i},{road},{station},2,10,4,6,6,0,123', file=f)
    log.write_text(text.replace('frames=6 ', 'frames=3006 ').replace('frames=7 ', 'frames=3007 ')
                   .replace('=.07 ', '=30.07 ').replace('requested=8 executed=8', 'requested=3608 executed=3608')
                   .replace('completed=.066667', 'completed=30.066667'))
    return log


class Farm3ETests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def test_full_matrix(self):
        labels = ['FC3_Noon' + s for s in ORDER]
        for i, label in enumerate(labels):
            fixture(self.root, label, i)
        rows = compare(self.root, labels)
        self.assertFalse([r['issues'] for r in rows if r['issues']])
        self.assertEqual(sum(r['warmup'] for r in rows), 2)
        self.assertEqual(rows[3]['gpu_delta_ms'], 0)
        self.assertEqual(rows[4]['crops'], rows[5]['crops'])
        self.assertEqual(rows[1]['device_mib'], 4100)
        self.assertEqual(rows[1]['intervals'], 3006)
        self.assertEqual(rows[1]['above_33_33'], 0)
        self.assertEqual(rows[1]['executed'], 3608)
        self.assertEqual(rows[1]['sections']['return_home']['intervals'], 1481)
        self.assertTrue(compare(self.root, labels[1::-1])[1]['issues'])

    def test_reject_ineligible_logs(self):
        log = fixture(self.root, 'FC3B01', 1)
        original = log.read_text()
        for key, bad in [
            (' -BoathouseCropTrial', ''), ('9d046a39', 'deadbeef'), ('2050', '2051'),
            (' -FlintCountyFarm3E', ''), ('Farm3E active=1', 'Farm3E active=0'),
            ('FarmOak active=1', 'FarmOak active=0'), ('templates=23', 'templates=20'),
            ('lods=5', 'lods=1'), ('materials=6', 'materials=4'),
            ('roads=13', 'roads=12'), ('sites=21', 'sites=20'), ('Farm3E active=1 roads=13 sites=21', ''),
            ('site=5 ', 'site=4 '), ('verge road=202', 'verge road=201'), ('hay=4', 'hay=0'),
            ('laneFaces=13', 'laneFaces=0'), ('stage=3', 'stage=2'), ('seams=11', 'seams=1'),
            ('Yard07', 'Yard05'), ('Landing.bin', 'Other.bin'), ('MT07Session=909', 'MT07Session=918'),
            ('signedRoad=-202', 'signedRoad=202'), ('pad=1', 'pad=0'), ('3005.43', '3000.43'),
            ('-MapCReal', '-MapCReal -MapCShots'), (' -dx12', ' -dx12 -trace=cpu'), ('captures=0', 'captures=1'),
            ('Pacing ledger', 'Missing'), ('p95=10', 'p95=9'), ('cycle=0', 'cycle=1'),
            ('shadows=2', 'shadows=0'), ('recording=1', 'recording=0'), ('PASSED', 'FAILED'),
        ]:
            with self.subTest(key=key):
                self.assertIn(key, original)
                log.write_text(original.replace(key, bad))
                self.assertTrue(compare(self.root, ['FC3B01'])[0]['issues'])
        log.write_text(original)
        path, = (log.parent / 'Saved').glob('MapCLap_*.csv')
        path.write_text(path.read_text().replace(',202,', ',201,'))
        self.assertTrue(compare(self.root, ['FC3B01'])[0]['issues'])

    def test_control_and_profile(self):
        a = fixture(self.root, 'FC3A01', 1)
        b = fixture(self.root, 'FC3B01', 2)
        (b.parent / 'DLL.sha256').write_text('B' * 64)
        labels = ['FC3A01', 'FC3B01']
        self.assertTrue(compare(self.root, labels)[1]['issues'])
        a.write_text(a.read_text() + 'Farm3E active=1 roads=13 sites=21\n')
        self.assertTrue(compare(self.root, labels[:1])[0]['issues'])
        (b.parent / 'Seed.sha256').write_text('changed')
        self.assertTrue(compare(self.root, labels[1:])[0]['issues'])
        (b.parent / 'Seed.sha256').write_text('sample')
        (b.parent / 'Saved/Automation/CountyGraphics.json').write_text('{"light":1}')
        self.assertTrue(compare(self.root, labels[1:])[0]['issues'])

    def test_failures_remain_visible(self):
        log = fixture(self.root, 'FC3B00', 1)
        log.write_text(log.read_text() + 'Page Pool overflow\nLogStreaming: Warning: over budget\n')
        (log.parent / 'device.csv').unlink()
        result, missing = compare(self.root, ['FC3B00', 'FC3A01'])
        self.assertIsNone(result['device_mib'])
        self.assertIn('streaming_warnings', result['issues'])
        self.assertIn('shadow_warnings', result['issues'])
        self.assertTrue(missing['issues'])

    def test_old_reference_must_be_explicit_and_separate(self):
        log = fixture(self.root, 'FC3A01', 1)
        (log.parent / 'Seed.sha256').unlink()
        (log.parent / 'DLL.sha256').unlink()
        self.assertTrue(compare(self.root, ['FC3A01'])[0]['issues'])
        row, = compare(self.root, ['FC3A01'], baseline=True)
        self.assertFalse(row['issues'])
        self.assertIsNone(row['module'])
        with self.assertRaises(ValueError):
            compare(self.root, ['FC3A01', 'FC3B01'], baseline=True)


if __name__ == '__main__':
    unittest.main()
