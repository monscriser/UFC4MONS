import csv
from pathlib import Path
import tempfile
import unittest
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from qa_ufc4_metrics import metrics, analyze

class Metrics(unittest.TestCase):
    def setUp(self):
        self.rows = [dict(t_s=(i+1)/100,frame_ms=10,compiles=0,stage_a_cpu_ms=0,
                      tick_wait_ms=0,present_wait_ms=0,draws=2,submissions=1) for i in range(1000)]
    def test_stutter(self):
        self.rows[-1].update(frame_ms=100,compiles=3)
        result=metrics(self.rows)
        self.assertEqual(result['over50_with_compile'],1)
        self.assertEqual(result['p99_ms'],10)
        self.assertEqual(result['low01'],10)
        self.assertEqual(result['low1'],52.632)
    def test_no_samples(self):
        with self.assertRaises(ValueError):
            metrics([])
    def test_window(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'test.csv'
            with path.open('w',newline='') as f:
                writer=csv.DictWriter(f,fieldnames=self.rows[0])
                writer.writeheader()
                writer.writerows(self.rows)
            self.assertEqual(analyze(path,0,10)['flips_per_second'],100)
            with self.assertRaises(ValueError):
                analyze(path,0,11)
    def test_clock_regression(self):
        self.rows[3]['t_s']=0
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'test.csv'
            with path.open('w',newline='') as f:
                writer=csv.DictWriter(f,fieldnames=self.rows[0])
                writer.writeheader()
                writer.writerows(self.rows)
            with self.assertRaisesRegex(ValueError, 'Clock regression'):
                analyze(path,0,10)

    def test_hud_control(self):
        import qa_ufc4_review as checker
        from unittest.mock import patch
        first=(4000,3000,bytes([1]*500+[0]*4000))
        last=(4000,3000,bytes([0]*4000+[1]*500))
        blocked=(0,0,bytes(4500))
        with patch.object(checker,'hud',side_effect=[first,first,first,blocked,first,last]):
            with self.assertRaisesRegex(ValueError,'unchanged'):
                checker.verify('a','b')
            with self.assertRaisesRegex(ValueError,'No combat'):
                checker.verify('a','b')
            self.assertEqual(len(checker.verify('a','b')),2)

    def test_reject_duplicate_runs(self):
        from qa_ufc4_series import series
        with self.assertRaisesRegex(ValueError,'distinct'):
            series([Path('same')]*3)
    def test_series_mismatch_and_median(self):
        import qa_ufc4_series as batch
        from unittest.mock import patch
        dirs=[Path(s) for s in ['r1','r2','r3']]
        results=[dict(runtime='a',profile='p',p99_ms=t) for t in [20,19,30]]
        with patch.object(batch,'sample',side_effect=results):
            self.assertEqual(batch.series(dirs)['summary']['p99_ms']['median'],20)
        results[0]['profile']='changed'
        with patch.object(batch,'sample',side_effect=results):
            with self.assertRaisesRegex(ValueError,'Different'):
                batch.series(dirs)

if __name__=='__main__':
    unittest.main()
