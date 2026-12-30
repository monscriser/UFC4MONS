"""The bounds check asked of the Ally's driver keeps vector loads whole (BB_CHIP_BOUNDS).

Runs where RADV and glslang are installed (Linux / WSL); no GPU is needed. Skipped elsewhere.
"""
import os
import pathlib
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
ICD = '/usr/share/vulkan/icd.d/radeon_icd.json'
VS = '#version 460\nvoid main(){gl_Position=vec4(gl_VertexIndex);}'
FS = '''#version 460
layout(std430,set=0,binding=0) readonly buffer B{uint d[];} b;
layout(location=0) out vec4 o;
void main(){uint i=uint(gl_FragCoord.x)*uint(gl_FragCoord.y);
o=uintBitsToFloat(uvec4(b.d[i],b.d[i+1],b.d[i+2],b.d[i+3]));}'''


@unittest.skipUnless(shutil.which('gcc') and shutil.which('glslang') and os.path.exists(ICD), 'needs RADV')
class ChipBounds(unittest.TestCase):
    def test_vector_load_stays_whole(self):
        with tempfile.TemporaryDirectory() as d:
            exe = d + '/aco_stats'
            subprocess.run(['gcc', '-O1', '-o', exe, str(ROOT / 'tools/aco/aco_stats.c'), '-lvulkan'], check=True)
            for ext, text in (('vert', VS), ('frag', FS)):
                pathlib.Path(f'{d}/s.{ext}').write_text(text)
                subprocess.run(['glslang', '-V', '--target-env', 'vulkan1.3', '-o', f'{d}/{ext}.spv', f'{d}/s.{ext}'],
                               check=True, stdout=subprocess.DEVNULL)
            env = dict(os.environ, RADV_FORCE_FAMILY='phoenix', VK_ICD_FILENAMES=ICD)

            def loads(*options):
                out = subprocess.run([exe, *options, f'{d}/vert.spv', f'{d}/frag.spv'], env=env, check=True,
                                     capture_output=True, text=True).stdout
                return int(re.search(r'^fragment.*\|VMEM=(\d+)', out, re.M)[1])
            self.assertEqual(loads(), 4)
            self.assertEqual(loads('robust1'), 1)


if __name__ == '__main__':
    unittest.main()
