"""Combine only QA runs that passed automatic gates and match a reviewed scenario."""
import argparse
import csv
from datetime import datetime
import hashlib
import json
from pathlib import Path
from statistics import mean, median
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from qa_ufc4_review import review

def sample(folder):
    run=json.loads((folder/'result.json').read_text())
    if not all(run['checks'].values()):
        raise ValueError('Invalid run '+folder.name)
    log=folder/'runtime.log'
    if run['log']!=hashlib.sha256(log.read_bytes()).hexdigest():
        raise ValueError('Log changed')
    from qa_ufc4_counters import validate_runtime
    validate_runtime(log.read_text(encoding='utf8'))
    report=review(folder)
    report['scenario']=run['scenario']
    origin=datetime.strptime(folder.name,'min-%Y%m%d-%H%M%S')
    # Host timestamps have less precision than the guest clock. Trim both edges.
    with (folder/'host.csv').open(encoding='ascii') as f:
        rows=list(csv.DictReader(f))
    def t(r):
        return (datetime.fromisoformat(r['timestamp']).replace(tzinfo=None)-origin).total_seconds()
    shot=float(next(s.split()[0] for s in (folder/'events.txt').read_text().splitlines()
                    if 'capture requested' in s))
    rows=[r for r in rows if shot+5<t(r)<shot+121]
    if len(rows)>=2:
        report['host_samples']=len(rows)
        report['cpu_cores']=round((float(rows[-1]['cpu_total_s'])-float(rows[0]['cpu_total_s']))/
                                  (t(rows[-1])-t(rows[0])),3)
        report['process_peak_sample_MiB']=round(max(int(x['working_set_bytes']) for x in rows)/2**20)
        for col in ['gpu_pct','gpu_memory_used_MiB','clock_mhz','temp_C','power_W']:
            try:
                report[col+'_mean']=round(mean(float(x[col]) for x in rows),2)
            except (TypeError,ValueError):
                report[col+'_mean']=None
    report['id']=folder.name
    report['profile']=run['profile']
    report['runtime']=run['runtime']
    return report

def series(folders):
    if len(set(p.resolve() for p in folders))!=len(folders) or len(folders)<3:
        raise ValueError('Provide at least three distinct runs')
    runs=[sample(p) for p in folders]
    if len(set((r['profile'], r['runtime'], r.get('scenario')) for r in runs))!=1:
        raise ValueError('Different builds or profiles')
    summary={}
    for field in runs[0]:
        values=[r.get(field) for r in runs]
        if all(isinstance(v,(float,int)) for v in values):
            summary[field]=dict(median=median(values),minimum=min(values),maximum=max(values))
    return dict(runs=runs,summary=summary)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folders',nargs='+',type=Path)
    parser.add_argument('--out',required=True,type=Path)
    args=parser.parse_args()
    data=series(args.folders)
    with args.out.open('x',encoding='utf8') as f:
        json.dump(data,f,indent=2)
    for r in data['runs']:
        print(r['id'],r['flips_per_second'],r['low1'],r['p99_ms'])
