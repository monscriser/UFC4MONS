"""Aggregate per-flip counters inside the verified QA window. No time attribution across threads."""
from pathlib import Path
import csv, json, math, sys
from statistics import mean

def validate_runtime(log):
    required = ('frame limit 0 FPS', 'Swapchain: present mode Mailbox', 'internal=1920x1080, window=1920x1080, mode=windowed, fps=0,',
                'Starting offline runtime.', 'Upscaler: FSR 3.1 available (off)')
    if any(s not in log for s in required):
        raise ValueError('Unexpected runtime, frame cap, output, network mode or scaling')
    settings = json.loads(next((s.split('Effective settings: ',1)[1] for s in log.splitlines() if s.startswith('Effective settings: ')), '{}'))
    for key, target in {'fps_limit':0,'upscaler':None,'graphics_preset':3,'crowd_quality':2,'texture_quality':2,'shadow_quality':2,'motion_blur':1}.items():
        if key not in settings or settings[key]!=target:
            raise ValueError('Quality mismatch: '+key)

def profile(directory):
    info=json.loads((directory/'combat.json').read_text())
    log=(directory/'runtime.log').read_text(encoding='utf8')
    validate_runtime(log)
    lo=info['start']
    hi=info['end']
    with (directory/'frames.csv').open() as f:
        rows=[{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)
              if lo<=float(row['t_s'])-float(row['frame_ms'])/1000 and float(row['t_s'])<=hi]
    if len(rows)!=info['n'] or hi-lo<119.999:
        raise ValueError('Wrong window')
    def stats(col):
        values=sorted(r[col] for r in rows)
        if not any(values): return None
        return [round(mean(values),3),values[math.ceil(len(values)*.95)-1],max(values)]
    counters={k:stats(k) for k in ['frame_ms','present_wait_ms','tick_wait_ms','stage_a_cpu_ms','protect_ms','write_fault_ms','image_mb','buffer_mb','draws','submissions','kernel_ms','read_faults']}
    counters['slow_over_16_67']=sum(r['frame_ms']>1000/60 for r in rows)
    counters['slow_over_33_33']=sum(r['frame_ms']>1000/30 for r in rows)
    counters['slow_over_16_67_with_compilation']=sum(r['frame_ms']>1000/60 and r['compiles']>0 for r in rows)
    counters['top3']=[{k:r[k] for k in ('t_s','frame_ms','compiles','draws','write_fault_ms','present_wait_ms','tick_wait_ms')} for r in sorted(rows,key=lambda x:-x['frame_ms'])[:3]]
    return counters

if __name__=='__main__':
    for arg in sys.argv[1:]:
        folder=Path(arg)
        results=profile(folder)
        (folder/'counters.json').write_text(json.dumps(results,indent=2))
        print(folder.name,results)
