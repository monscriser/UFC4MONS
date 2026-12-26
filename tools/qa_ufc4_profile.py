"""Join Windows PID counters to a verified uncapped combat interval."""
import csv
import json
import sys
import re
from datetime import datetime
from pathlib import Path
from statistics import mean, median

def stamp(row):
    return datetime.fromisoformat(row['stamp']).timestamp()

def engine_busy(a, b):
    dt, busy = b[0]-a[0], b[1]-a[1]
    if dt <= 0 or not 0 <= busy <= dt*1.01:
        raise ValueError('GPU counter discontinuity')
    return 100*busy/dt

def summarize(rows, pid):
    if len(rows)<19 or any(r['pid']!=pid or 'error' in r for r in rows):
        raise ValueError('Invalid or incomplete process telemetry')
    a,b=rows[0],rows[-1]
    seconds=stamp(b)-stamp(a)
    if seconds<100 or any(not 0<stamp(y)-stamp(x)<8 for x,y in zip(rows,rows[1:])):
        raise ValueError('Invalid sample span')
    tids=set.intersection(*(set(r['threads']) for r in rows))
    cores={k:(b['threads'][k]-a['threads'][k])/(1000*seconds) for k in tids}
    hot=sorted(cores,key=cores.get,reverse=True)
    if not hot or min(cores.values())<0:
        raise ValueError('Thread counter discontinuity')
    engines=set.intersection(*(set(r['engines']) for r in rows))
    if any(not k.startswith(f'pid_{pid}_') for k in engines):
        raise ValueError('GPU PID mismatch')
    usage={k:engine_busy(a['engines'][k],b['engines'][k]) for k in engines}
    three=[k for k in usage if k.endswith('_3D')]
    if not three:
        raise ValueError('3D telemetry unavailable')
    main=max(three,key=usage.get)
    out=dict(samples=len(rows),span_s=seconds,cpu_cores=(b['cpu']-a['cpu'])/(seconds*1000),
             hot_tid=hot[0],hot_pct=100*cores[hot[0]],threads_80=sum(v>=.8 for v in cores.values()),
             stable_threads=len(tids),gpu_3d_pct=usage[main],
             gpu_copy_pct=max((v for k,v in usage.items() if k.endswith('_Copy')),default=None),
             sample_cost_ms=median(r['sample_ms'] for r in rows))
    for key in ['ws','private_bytes','dedicated','shared','committed']:
        values=[r[key]/2**20 for r in rows]
        out[key+'_mean_MiB']=mean(values)
        out[key+'_peak_MiB']=max(values)
        out[key+'_delta_MiB']=values[-1]-values[0]
    return out,cores,usage

def runtime_windows(log):
    """Keep complete five-second summaries inside the sampled interval."""
    pattern=r'^\[(\d+):([\d.]+)\] (.*)$'
    entries=[(int(m)*60+float(s),line) for m,s,line in re.findall(pattern,log,re.M)]
    shot=next(t for t,line in entries if line.startswith('Dump: frame'))
    windows=[]
    previous=None
    for t,line in entries:
        if not line.startswith('Frame stats:'):
            continue
        if previous is not None and previous>=shot+3 and t<=shot+123:
            fields=re.search(r'(\d+) write faults/s, \d+ hot pages; GPU thread ([\d.]+) us/draw, \d+ draws/frame, idle ([\d.]+)%; blocked: recorder ([\d.]+)%, host copies ([\d.]+)%.*GPU ticks ([\d.]+)%',line)
            if fields:
                windows.append(list(map(float,fields.groups())))
        previous=t
    if len(windows)<20:
        raise ValueError('Incomplete runtime windows')
    names=['faults_s','gpu_thread_us_draw','idle_pct','recorder_pct','host_copy_pct','tick_pct']
    return dict(stats_windows=len(windows),**{name:median(values) for name,values in zip(names,zip(*windows))})

def report(path,combat):
    events=(path/'events.txt').read_text().splitlines()
    pid=int(events[0].split()[2])
    origin=datetime.strptime(path.name,'min-%Y%m%d-%H%M%S').timestamp()
    shot=float(next(s.split()[0] for s in events if 'capture requested' in s))
    raw=[json.loads(s) for s in (path/'profile.jsonl').read_text().splitlines()]
    rows=[r for r in raw if 5<stamp(r)-origin-shot<121]
    out,cores,usage=summarize(rows,pid)
    out.update(runtime_windows((path/'runtime.log').read_text(encoding='utf8')))
    with (path/'frames.csv').open() as stream:
        frames=[r for r in csv.DictReader(stream) if combat['start']<=float(r['t_s'])-float(r['frame_ms'])/1000 and float(r['t_s'])<=combat['end']]
    if len(frames)!=combat['n']:
        raise ValueError('Wrong frame range')
    slow=[r for r in frames if float(r['frame_ms'])>1000/60]
    out.update(id=path.name,slow=len(slow),slow_pct=100*len(slow)/len(frames))
    for k in ('flips_per_second','low1','low01','worst_ms','p50_ms','p95_ms','p99_ms','compiles','n','gpu_pct_mean','temp_C_mean','power_W_mean','clock_mhz_mean'):
        out[k]=combat[k]
    for label,group in [('normal',[r for r in frames if float(r['frame_ms'])<=1000/60]),('slow',slow)]:
        for k in ('tick_wait_ms','write_fault_ms','protect_ms','draws','submissions','image_mb','buffer_mb','guest_copy_mb','read_faults'):
            out[label+'_'+k]=median(float(r[k]) for r in group) if group else None
    return dict(summary={k:round(v,4) if type(v)==float else v for k,v in out.items()},
                thread_cores=cores,engine_pct=usage)

if __name__=='__main__':
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from qa_ufc4_series import series
    paths=[Path(x) for x in sys.argv[2:]]
    data=series(paths)
    results=[report(p,r) for p,r in zip(paths,data['runs'])]
    data['profiles']=results
    with Path(sys.argv[1]).open('x') as f:
        json.dump(data,f,indent=2)
    for r in results:
        print(r['summary']['id'],r['summary']['gpu_3d_pct'])
