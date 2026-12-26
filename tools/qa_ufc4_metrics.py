"""Analyze complete BB_FRAME_LOG intervals. Times are relative to first flip."""
import argparse
import csv
import json
import math
from pathlib import Path

def metrics(rows):
    values = sorted(r['frame_ms'] for r in rows)
    n = len(values)
    if n < 2 or any(not math.isfinite(x) or x <= 0 for x in values):
        raise ValueError('Insufficient or invalid intervals')
    def low(fraction):
        count = math.ceil(n * fraction)
        return round(1000 * count / sum(values[-count:]), 3)
    result = dict(n=n, seconds=round(sum(values)/1000,3),
                  flips_per_second=round(1000*n/sum(values),3),
                  low1=low(.01),low01=low(.001),worst_ms=max(values),
                  over50=sum(x>50 for x in values),
                  compiles=sum(int(r['compiles']) for r in rows),
                  over50_with_compile=sum(r['frame_ms']>50 and r['compiles']>0 for r in rows))
    for p in (50,95,99):
        result[f'p{p}_ms']=values[math.ceil(n*p/100)-1]
    for name in ('stage_a_cpu_ms','tick_wait_ms','present_wait_ms','draws','submissions'):
        result[name+'_mean']=round(sum(r[name] for r in rows)/n,3)
    return result

def analyze(path, start, end):
    with path.open(encoding='utf8') as f:
        data = [{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]
    if not data or data[-1]['t_s'] < end or start < 0 or end <= start:
        raise ValueError('Window outside trace')
    if any(b['t_s'] < a['t_s'] for a,b in zip(data,data[1:])):
        raise ValueError('Clock regression')
    rows = [r for r in data if start <= r['t_s']-r['frame_ms']/1000 and r['t_s']<=end and r['frame_ms']>0]
    if sum(r['frame_ms'] for r in rows) < (end-start)*980:
        raise ValueError('Incomplete coverage')
    return dict(start=start,end=end,**metrics(rows))

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv',type=Path)
    parser.add_argument('start',type=float)
    parser.add_argument('end',type=float)
    args=parser.parse_args()
    print(json.dumps(analyze(args.csv,args.start,args.end),indent=2))
