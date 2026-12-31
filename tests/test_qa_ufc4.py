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
        results[0]['scenario']='other'
        with patch.object(batch,'sample',side_effect=results):
            with self.assertRaisesRegex(ValueError,'Different'):
                batch.series(dirs)
        results[0].pop('scenario')
        results[0]['profile']='changed'
        with patch.object(batch,'sample',side_effect=results):
            with self.assertRaisesRegex(ValueError,'Different'):
                batch.series(dirs)

    def test_gpu_delta(self):
        from qa_ufc4_profile import engine_busy
        self.assertEqual(engine_busy([10,5],[110,70]),65)
        for bad in ([10,5],[11,2],[110,115]):
            with self.assertRaises(ValueError):
                engine_busy([10,5],bad)

    def test_proc_telemetry(self):
        from qa_ufc4_profile import summarize
        from datetime import datetime, timedelta
        rows=[dict(stamp=(datetime(2026,1,1)+timedelta(seconds=5*i)).isoformat(),
                   pid=7,cpu=8000*i,threads={'12':4000*i,'13':3000*i},
                   engines={'pid_7_0_3D':[500*i,200*i]},sample_ms=45,
                   ws=2**20,private_bytes=1,dedicated=1,shared=1,committed=1)
              for i in range(22)]
        out,_,_=summarize(rows,7)
        self.assertEqual((out['hot_pct'],out['cpu_cores'],out['gpu_3d_pct'],out['ws_peak_MiB']),(80,1.6,40,1))
        for invalid in (rows[:17],rows[:5]+rows[6:]):
            with self.assertRaises(ValueError):
                summarize(invalid,7)
        with self.assertRaises(ValueError):
            summarize(rows,9)

    def test_profile_windows(self):
        from qa_ufc4_profile import runtime_windows
        log='[0:00.001] Dump: frame 0\n'
        for i in range(1,28):
            t=i*5
            log+=f'[{t//60}:{t%60}.1] Frame stats: 3500 write faults/s, 0 hot pages; GPU thread 8.49 us/draw, 808 draws/frame, idle 2.0%; blocked: recorder 5.1%, host copies 2.8%, GPU ticks 16.8%\n'
        self.assertEqual(runtime_windows(log)['stats_windows'],23)
        with self.assertRaises(ValueError):
            runtime_windows(log.replace('GPU ticks','missing'))

    def test_failed_graphics_run(self):
        from qa_ufc4_series import sample
        with tempfile.TemporaryDirectory() as work:
            folder=Path(work)
            (folder/'result.json').write_text('{"checks":{"exit_expected":false},"code":23}')
            with self.assertRaisesRegex(ValueError,'Invalid run'):
                sample(folder)

    def test_cross_three_seconds(self):
        from qa_ufc4_review import check_cross
        events=['30 capture requested','157 capture requested','24.9 uncapped-cross3: continue cross']+[f'{t} cross' for t in range(0,157,3)]
        log='pad file: buttons 0x4000\n'*53
        check_cross(events,log)
        with self.assertRaisesRegex(ValueError,'cadence'):
            check_cross(events[:22]+events[23:],log)
        with self.assertRaisesRegex(ValueError,'acknowledged'):
            check_cross(events,'')

    def test_wait_trace(self):
        from qa_ufc4_waits import callers
        syms={16:'Scheduler4Wait',32:'BufferCache10ReadMemory'}
        log='[0:00.0] Dump: frame 0\n'
        for t in range(5,131,5):
            log+=f'[0:{t}.1] GPU tick waits: 20.0%\n'
            log+=f'[0:{t}.2] 15.0% 50 waits, thread : <- ufc4-runtime.exe+0x11 <- ufc4-runtime.exe+0x21\n'
        out=callers(log,syms)
        self.assertEqual(out['windows'],23)
        self.assertAlmostEqual(out['share_pct']['BufferCache::ReadMemory'],75)
        with self.assertRaisesRegex(ValueError,'Missing'):
            callers(log.replace('50.1] GPU','50.1] omitted GPU'),syms)
        with self.assertRaisesRegex(ValueError,'Insufficient'):
            callers('',syms)

    def test_readback_trace(self):
        from qa_ufc4_readbacks import bucket
        rows=[dict(t_s=i,wait_ms=i,ticks_since_write=2,write_done=str(int(i==1)),
                   requester='render',readback_queue='1',is_write='1',downloaded_kb=0)
              for i in range(4)]
        groups=bucket(rows,1,3)
        self.assertEqual(groups['state:pending']['count'],1)
        self.assertEqual(groups['joint:pending:render:small']['ms'],2)
        self.assertEqual(groups['state:done']['pct'],33.333)
        self.assertEqual(groups['size:under1KiB']['ms'],3)
        with self.assertRaises(ValueError):
            bucket(rows,1,5)
        rows[2]['wait_ms']=-1
        with self.assertRaises(ValueError):
            bucket(rows,1,3)

    def test_readback_overlap(self):
        from qa_ufc4_readbacks import overlap_summary
        lines=[
            't_s,requester,address,window_kb,downloaded_kb,copies,is_write,wait_ms,ticks_since_write,write_done,readback_queue',
            '10.0,RenderThread,0x10019fd000,4,0,1,1,2.5,1,0,1',
            '# waited for GPU write 0x10019fd220+4 (1 ticks before), downloaded 0x10019fd220..0x10019fd224',
            '11.0,RenderThread,0x10019fd000,4,0,1,1,1.5,0,0,1',
            '# waited for GPU write 0x10019fd220+4 (0 ticks before), downloaded 0x10019fd220..0x10019fd224',
            '12.0,RenderThread,0x10019fd000,4,0,1,1,3.0,0,1,1',
        ]
        log='[2:05.0] Readback sites (write faults, this window): 100: +0x129d127 (from +0x12875c0) [other, 0 GPU B] 100 at 0x10019fd400'
        out=overlap_summary(lines,5,15,log)
        self.assertEqual(out['count'],2)
        self.assertEqual(out['write_faults'],2)
        self.assertAlmostEqual(out['ms'],4.0)
        self.assertEqual(out['top_pages'][0]['page'],'0x10019fd000')
        self.assertEqual(out['top_spans'][0]['span'],'0x10019fd220..0x10019fd224')
        self.assertFalse(out['hot_page_write_sites'][0]['overlaps_top_gpu_write'])
        self.assertEqual(out['hot_page_write_sites'][0]['min_distance_bytes'],476)

    def test_window_coverage(self):
        from qa_ufc4_review import check_visibility
        events=['87 capture requested','214 capture requested','255 window unconfirmed']
        check_visibility(events)
        with self.assertRaisesRegex(ValueError,'Minimized'):
            check_visibility(events+['100 window unconfirmed'])

    def test_uncapped_profile(self):
        from qa_ufc4_counters import validate_runtime
        log = ('Effective settings: {"fps_limit":0,"upscaler":null,"graphics_preset":3,"crowd_quality":2,"texture_quality":2,'
               '"shadow_quality":2,"motion_blur":1}\nframe limit 0 FPS\nSwapchain: present mode Mailbox\n'
               'internal=1920x1080, window=1920x1080, mode=windowed, fps=0,\n'
               'Starting offline runtime.\nUpscaler: FSR 3.1 available (off)')
        validate_runtime(log)
        for bad in [log.split('\n',1)[1], log.replace('null','1'), log.replace('limit 0','limit 30'), log.replace('(off)','(on)'),
                    log.replace('"texture_quality":2','"texture_quality":1')]:
            with self.assertRaises(ValueError):
                validate_runtime(bad)

class FighterTimes(unittest.TestCase):
    @unittest.skipUnless(sys.platform == "win32", "drives Windows")
    def test_skipped_fighter(self):
        from qa_ufc4_cutscene import fighter_times
        line='[0:{:06.3f}] UFC4MONS menu: trace-{}-{}\n'
        text=''.join(line.format(*x) for x in [(50,'queue',12),(50.5,'request',12),(51.25,'complete',12),
            (52,'queue',7),(52.1,'queue',8),(52.6,'request',8),(53,'complete',8)])
        self.assertEqual([(x['id'],round(x['wait']),round(x['load'])) for x in fighter_times(text)],[('12',1250,750),('8',900,400)])
        self.assertEqual(fighter_times(line.format(51,'complete',12)),[])

if __name__=='__main__':
    unittest.main()
