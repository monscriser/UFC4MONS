"""Summarize BB_READBACK_LOG with a one-second safety margin at each combat edge."""
import csv
import json
import math
import sys
from collections import defaultdict
from pathlib import Path

def bucket(rows,lo,hi):
    groups=defaultdict(list)
    first=last=None
    for r in rows:
        t=float(r['t_s'])
        if first is None:
            first=t
        last=t
        if not lo<=t<hi:
            continue
        ms=float(r['wait_ms'])
        if not math.isfinite(ms) or ms<0:
            raise ValueError('Bad readback duration')
        state='unknown' if int(r['ticks_since_write'])<0 else ('done' if r['write_done']=='1' else 'pending')
        for label in ('all','state:'+state,'thread:'+r['requester'],'queue:'+r['readback_queue'],
                      'write:'+r['is_write'],'size:'+('under1KiB' if int(r['downloaded_kb'])==0 else 'larger'),
                      'joint:'+state+':'+r['requester']+(':small' if int(r['downloaded_kb'])==0 else ':large'),
                      state+':'+r['requester']):
            groups[label].append(ms)
    if first is None or first>lo or last<hi or not groups['all']:
        raise ValueError('Incomplete readback trace')
    total=sum(groups['all'])
    if not total:
        raise ValueError('No time recorded')
    result={}
    for name,values in groups.items():
        values.sort()
        n=len(values)
        result[name]=dict(count=n,ms=round(sum(values),3),pct=round(100*sum(values)/total,3),
                          p50=values[(n-1)//2],p99=values[math.ceil(n*.99)-1],maximum=values[-1])
    return result

def created(path):
    stat=path.stat()
    return getattr(stat,'st_birthtime',stat.st_ctime)

def analyze_file(folder):
    from qa_ufc4_series import sample
    row=sample(folder)
    if row['scenario']!='uncapped-cross3-round1-readbacks':
        raise ValueError('Wrong scenario')
    log=folder/'readbacks.csv'
    shots=sorted(folder.glob('*_present_1920x1080_bgra.raw'))
    origin=created(log)
    lo=created(shots[0])-origin+4
    if abs(created(shots[1])-created(shots[0])-125.25)>.5:
        raise ValueError('Capture timestamps disagree')
    with log.open(encoding='utf8',errors='replace') as f:
        data=bucket(csv.DictReader(line for line in f if not line.startswith('#')),lo,lo+118)
    (folder/'readback-summary.json').write_text(json.dumps(dict(lo=lo,hi=lo+118,groups=data),indent=2))
    print(folder.name,[(k,v['count'],v['pct'],v['p99']) for k,v in data.items() if ':' not in k or k.startswith(('state:','thread:Render','size:','queue:','joint:pending:Render'))])

if __name__=='__main__':
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    for name in sys.argv[1:]:
        analyze_file(Path(name))
