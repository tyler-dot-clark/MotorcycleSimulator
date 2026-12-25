"""Small clock and interval fixtures. Run directly with Python 3."""
import unittest
from frame_pacing import summarize, clock, verify_ledger


def lap(times, totals, final):
    rows = [dict(frame=i+1, seconds=i/100, wallMs=value, gameMs=1, renderMs=2,
                 gpuMs=3, dropped=totals[i]) for i, value in enumerate(times)]
    return summarize(rows, dict(frames=len(times)+1, dropped=final, elapsed=1))


class PacingTests(unittest.TestCase):
    def test_stall_and_tail(self):
        stats, lost, _ = lap([8, 110, 350, 9, 95], [0, 0, 5, 39, 39], 42)
        self.assertEqual(lost, [0, 0, 5, 34, 0, 3])
        self.assertEqual(stats['worst_run_ms'], 460)
        self.assertEqual(stats['worst_run_start'], 2)
        self.assertEqual(stats['above'], [3, 3, 3, 2, 1])
        self.assertEqual(stats['p_ms'][0], 95)
        self.assertEqual(stats['final_drops'], 42)

    def test_strict_thresholds_and_first_advance(self):
        stats, lost, _ = lap([16.67, 33.33, 50, 100, 250], [1]*5, 1)
        self.assertEqual(stats['above'], [4, 3, 2, 1, 0])
        self.assertEqual(lost[0], 1)
        self.assertEqual(lap([8], [0], 0)[0]['worst_run_n'], 0)

    def test_bad_input(self):
        for times, totals in [([9, 9], [2, 1]), ([float('nan')], [0]), ([0], [0])]:
            with self.assertRaises(ValueError):
                lap(times, totals, 1)

    def test_lifetime(self):
        logs = [
            'Timing20 mode=Ride phase=init gameDeltaSec=2.000000 completed=2.000000 requested=240 executed=240 discarded=0',
            'Timing20 mode=Ride phase=warm gameDeltaSec=0.105000 completed=0.066667 requested=12 executed=8 discarded=4 sessionFraction=0.48 resetSec=0.001000']
        clock(logs)
        for before, after in [('discarded=4', 'discarded=3'), ('0.105000', '0.108000'),
                              ('0.48', '1.48'), ('executed=8', 'executed=9')]:
            with self.assertRaises(ValueError):
                clock([logs[0], logs[1].replace(before, after)])

    def test_route_ledger(self):
        ledger = dict(initial=10, final=12, requested=120, executed=118, lost=2,
                      startFrac=.1, endFrac=.7, seconds=1.005)
        meta = dict(final_drops=2, game_s=1.005)
        self.assertEqual(verify_ledger(ledger, meta, 12), 118)
        for key in ("initial", "final", "requested", "executed", "lost", "seconds", "endFrac"):
            with self.assertRaises(ValueError):
                verify_ledger(dict(ledger, **{key: ledger[key]+1}), meta, 12)


if __name__ == '__main__':
    unittest.main()
