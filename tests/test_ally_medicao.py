# SPDX-License-Identifier: GPL-2.0-or-later
"""The session packer: one complete .zip per session, once, with the long frame explained."""
import json
import struct
import subprocess
import sys
import tempfile
import time
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ally_medicao as m

HEAD = ("t_s,frame_ms,present_wait_ms,tick_wait_ms,stage_a_cpu_ms,images,image_mb,buffer_mb,protect_ms,resident_ms,create_ms,"
        "refresh_ms,write_fault_ms,read_faults,guest_copy_mb,draws,dispatches,submissions,compiles,preupload_mb,kernel_ms,alloc_mb,"
        "free_mb,flip_index,flip_arg,flip_eop,idle_ms,queue_ms")


def session(folder, seconds=90):
    run = folder / "20261230-010203_jogo"
    run.mkdir(parents=True)
    lines, t = [HEAD], 0.0
    while t < seconds:
        long = 50 < t < 50.05
        ms, fault = (60.0, 90.0) if long else (15.0, 1.0)
        t += ms / 1000
        lines.append(f"{t:.4f},{ms},0,0.1,5,0,0,1,1,0,0,0,{fault},3,0,800,40,20,0,0,1,0,0,0,0,1,0,0")
    (run / "frames.csv").write_text("\n".join(lines) + "\n12.5,1")  # cut short, as after a power-off
    (run / "runtime.log").write_text("Frame log: t_s 0 at monotonic 1010.0\n")
    (run / "info.txt").write_text("monotonic: 1000.0\n")
    (run / "system.csv").write_text("t_s,power_w,ram_free_mb\n" + "".join(f"{i}.2,20.5,4000\n" for i in range(100)))
    (run / "threads.csv").write_text("t_s,tid,name,user_pct,kernel_pct,core_wait_pct,sleeps_s,preempted_s\n"
                                     + "".join(f'{i}.3,7,"Sim Job",30,10,1,5,0\n' for i in range(20, 90, 2)))
    (run / "maps.txt").write_text("1000-9000 r-xp 00000000 00:01 5 /tmp/x/libbbgpu.so\n")
    # The recorder's clock is 10 s ahead of the frames'.
    (run / "samples.bin").write_bytes(b"".join(struct.pack("<fIQ", 60.02 + i / 1000, 7, 0x1234) for i in range(30)) + b"cut")
    (run / "pad.raw").write_text("not packed")
    return run


class Pack(unittest.TestCase):
    def test_pack(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            run = session(root / "measurements")
            made = m.pack(root / "measurements", root)
            self.assertEqual([p.name for p in made], ["UFC4MONS-medicao-20261230-010203.zip"])
            with zipfile.ZipFile(made[0]) as z:
                names = {n.split("/")[-1] for n in z.namelist()}
                r = json.loads(z.read(f"{run.name}/report.json"))
            self.assertLessEqual({"frames.csv", "runtime.log", "resumo.txt", "report.json", "samples.bin", "maps.txt"}, names)
            self.assertNotIn("pad.raw", names)
            self.assertAlmostEqual(r["fight"]["fps"], 66.6, delta=0.3)
            self.assertEqual(r["hitches"][0]["cause"], "proteção de memória")
            self.assertEqual(r["hitches"][0]["ran"][0][0], "libbbgpu.so+234")
            self.assertEqual(r["machine"]["power_w"]["avg"], 20.5)
            self.assertEqual(r["threads"][0], {"name": "Sim Job", "user_pct": 30.0, "kernel_pct": 10.0, "core_wait_pct": 1.0})
            self.assertEqual([p.name for p in root.iterdir()], [made[0].name])  # nothing stays but the .zip
            self.assertEqual(m.pack(root / "measurements", root), [])  # once

    def test_the_session_stays_until_its_zip_is_written(self):
        with tempfile.TemporaryDirectory() as d:
            run = session(Path(d) / "measurements", 20)
            self.assertEqual(m.pack(Path(d) / "measurements", Path(d) / "missing"), [])
            self.assertTrue((run / "frames.csv").is_file())
            self.assertEqual(len(m.pack(Path(d) / "measurements", Path(d))), 1)

    def test_short_session_is_packed_and_empty_one_is_not(self):
        with tempfile.TemporaryDirectory() as d:
            session(Path(d) / "measurements", 20)
            self.assertEqual(len(m.pack(Path(d) / "measurements", Path(d))), 1)
            run = session(Path(d) / "other", 0)
            self.assertEqual(m.pack(Path(d) / "other", Path(d)), [])
            self.assertFalse(run.exists())
            run = session(Path(d) / "other", 0)
            (run / "runtime.log").write_text("STOP: GPU library assertion failed\n")  # one that crashed is
            self.assertEqual(len(m.pack(Path(d) / "other", Path(d))), 1)

    @unittest.skipIf(m.fcntl is None, "Linux only")
    def test_packs_when_everything_is_closed_with_the_game(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            run = session(root / "measurements", 20)
            game = subprocess.Popen(["sleep", "60"])
            packer = subprocess.Popen([sys.executable, "-B", m.__file__, "wait", str(root / "measurements"), d, str(game.pid), str(run)])
            time.sleep(1)
            self.assertEqual(m.pack(root / "measurements", root), [])  # another launcher leaves a running session alone
            packer.terminate()  # as Steam does, with the game
            game.terminate()
            game.wait()
            self.assertEqual(packer.wait(30), 0)
            self.assertEqual([p.name for p in root.iterdir()], ["UFC4MONS-medicao-20261230-010203.zip"])


if __name__ == "__main__":
    unittest.main()
