"""Offline Route 4 fixtures. No game, profile or owner recordings required."""
import json
from pathlib import Path
import tempfile
import unittest

from artlab_pacing import compare, HEADER, LEGS, ORDER


def fixture(root, label, index):
    base = root / 'Saved/SaddleGap01'
    folder = base / 'Runs' / f'{index}-Check4-12-Down-{label}'
    (folder / 'Saved/Automation').mkdir(parents=True)
    (folder / 'Saved/Automation/CountyGraphics.json').write_text('{}')
    checks = base / 'Checks'
    checks.mkdir(exist_ok=True)
    log = folder / 'run.log'
    entry = dict(Run='Check4-12-Down', Log=str(log), ExitCode=0)
    (checks / f'batch-{label}.json').write_text(json.dumps(dict(Requested=1, Runs=[entry])))
    roads = [(0,19,324), (500,201,430), (950,202,20), (1525,202,561), (2310,201,220), (3005,19,322)]
    path = folder / 'Saved/MapCLap_4_example.csv'
    path.write_text(HEADER + '\n' + ''.join(
        f'{i},{i/100},{s},{road},{station},2,10,4,6,6,0,123\n'
        for i, (s, road, station) in enumerate(roads, 1)))
    (folder / 'device.csv').write_text('time, 4100, 42\ntime, 3500, 22\n')
    trial = label[-3] == 'B'
    args = ' -BoathouseCropTrial' if trial else ''
    plants = ''.join(f'BoathouseCrop {field} active=1 segments=32 plants=95 digest=1234abcd\n'
                     for field in ('BEND', 'POINT')) if trial else ''
    legs = ''.join(f'MapCLap leg={i} signedRoad={r}\n' for i, r in enumerate(LEGS, 1))
    log.write_text(f"""Log file open,
LogInit: Command Line: /Game/Maps/FlintBend -ManualRide -dx12 -fullscreen -LiveTest -CountyReloadGraphics -ResX=1920 -ResY=1080 -DisablePython -SaddleCheck -SaddleLayer=4 -SaddleHour=12 -FireTowerDown -MapCDrive -MapCRoute=4 -MapCReal -PaddlesParking -PaddlesMargins -SaddleGap={root}/Saved/Land11/Yard07 -RoadSkin={root}/Saved/Land12/Turn/Landing.bin{args}
Saddle scene ready
County display light=day AA=TAA scale=100 grass=2 trees=2 shadows=2 mirrors=30 Hz
County clock preset=0 cycle=0 hour=12.0000
mirrors=live 576x176
EngineVoice local recording=1
EngineVoice V2 recorded layer active
FlintEnvironment active=1 river=1 stereo=1
Landing margins triangles=9522
Landing rendered cuts=9522 terminal=M_LandingSeal
Paddles parking finish=M_Kickstand faces=488
Boathouse sites=21 cropVertices=9538
{plants}MapCLap start route=4 length=3007.2 real=1 captures=0 hour=12
{legs}Pacing ledger initial=3 final=3 requested=8 executed=8 lost=0 seconds=.07 startFrac=0 endFrac=.4
MapCLap pace frames=6 p50=10 p95=10 p99=10 max=10 csv={path.name}
MapCLap complete route=4 real=1 elapsed=.07 frames=7 progress=3005.43 legs=6 pad=1 shots=0 dropped=0 peakMiB=3879 failures=0
FireTowerTest PASSED checks=100 failures=0
Timing20 mode=Ride phase=init gameDeltaSec=2.025 completed=2 requested=243 executed=240 discarded=3
Timing20 mode=Ride phase=warm gameDeltaSec=.07 completed=.066667 requested=8 executed=8 discarded=0 sessionFraction=.4 resetSec=0
Log file closed,
""")
    return log


class ArtLabTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def test_complete_batch(self):
        labels = ['AL' + key for key in ORDER]
        for i, label in enumerate(labels):
            fixture(self.root, label, i)
        rows = compare(self.root, labels)
        self.assertFalse([r['issues'] for r in rows if r['issues']])
        self.assertEqual(sum(r['warmup'] for r in rows), 2)
        self.assertEqual(rows[0]['device_mib'], 4100)
        self.assertEqual(rows[1]['init_drops'], 3)
        self.assertEqual(rows[2]['executed'], 8)
        self.assertTrue(compare(self.root, list(reversed(labels)))[1]['issues'])

    def test_bad_evidence(self):
        log = fixture(self.root, 'ALB01', 1)
        original = log.read_text()
        for key, bad in [('signedRoad=-202','signedRoad=202'), ('pad=1','pad=0'), ('real=1','real=0'),
                         ('shots=0','shots=2'), ('3005.43','3000'), ('p99=10','p99=13'),
                         ('Pacing ledger','Missing'), ('initial=3','initial=2'), ('PASSED','FAILED'),
                         ('active=1 segments','active=0 segments'), ('cuts=9522','cuts=0'),
                         ('-MapCReal','-MapCReal -RiverPass'), ('-dx12','-dx12 -trace=cpu'),
                         ('cycle=0','cycle=1'), ('recording=1','recording=0')]:
            with self.subTest(key=key):
                log.write_text(original.replace(key, bad))
                self.assertTrue(compare(self.root, ['ALB01'])[0]['issues'])
        log.write_text(original)
        path = next((log.parent / 'Saved').glob('MapCLap_4_*.csv'))
        path.write_text(path.read_text().replace('1525,202,561','1525,202,101'))
        self.assertTrue(compare(self.root, ['ALB01'])[0]['issues'])

    def test_relaunch_and_warnings(self):
        fixture(self.root, 'ALB01', 1)
        log = fixture(self.root, 'ALB02', 2)
        log.write_text(log.read_text().replace('1234abcd','9898ddef') +
                       'Marking Job Queue overflow\nPage Pool overflow\nLogStreaming: Warning: pool full')
        rows = compare(self.root, ['ALB01', 'ALB02', 'ALA03'])
        self.assertEqual(rows[1]['shadow_warnings'], 2)
        self.assertEqual(rows[1]['streaming_warnings'], 1)
        self.assertIn('placement changed', rows[1]['issues'])
        self.assertTrue(rows[2]['issues'])


if __name__ == '__main__':
    unittest.main()
