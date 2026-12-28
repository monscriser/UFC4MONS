"""Summarize BB_READBACK_LOG with a one-second safety margin at each combat edge."""
import csv
import json
import math
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

GPU_WRITE_RE = re.compile(
    r'# waited for GPU write (0x[0-9a-fA-F]+)\+(\d+) \((-?\d+) ticks before\), '
    r'downloaded (0x[0-9a-fA-F]+)\.\.(0x[0-9a-fA-F]+)'
)
READBACK_SITE_RE = re.compile(
    r'([+\w:\\.\-]+ \(from [+\w:\-]+\) \[[^\]]+\]) (\d+) at (0x[0-9a-fA-F]+)'
)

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

def overlap_summary(lines, lo, hi, log_text=''):
    """Correlate pending RenderThread <1 KiB readbacks with GPU write spans and exact fault sites."""
    header = None
    cur_row = None
    cur_writes = []
    pages = defaultdict(lambda: [0, 0.0])
    spans = defaultdict(lambda: [0, 0.0])
    gpu_writes = Counter()
    ticks_hist = Counter()
    total_count = 0
    total_ms = 0.0
    write_faults = 0

    def flush(row, writes):
        nonlocal total_count, total_ms, write_faults
        if row is None:
            return
        t = float(row['t_s'])
        if not lo <= t < hi:
            return
        ms = float(row['wait_ms'])
        if not math.isfinite(ms) or ms < 0:
            raise ValueError('Bad readback duration')
        pending = int(row['ticks_since_write']) >= 0 and row['write_done'] != '1'
        if not (pending and row['requester'] == 'RenderThread' and int(row['downloaded_kb']) == 0):
            return
        total_count += 1
        total_ms += ms
        if row['is_write'] == '1':
            write_faults += 1
        page = hex(int(row['address'], 16) & ~0xFFF)
        pages[page][0] += 1
        pages[page][1] += ms
        ticks_hist[int(row['ticks_since_write'])] += 1
        if writes:
            span = f'{writes[0][3]}..{writes[0][4]}'
            spans[span][0] += 1
            spans[span][1] += ms
            for gaddr, gsize, _, _, _ in writes:
                gpu_writes[(gaddr, gsize)] += 1
        else:
            spans['none'][0] += 1
            spans['none'][1] += ms

    for raw in lines:
        line = raw.strip()
        if not line:
            continue
        if header is None:
            if line.startswith('#'):
                continue
            header = line.split(',')
            continue
        if line.startswith('#'):
            m = GPU_WRITE_RE.match(line)
            if m:
                cur_writes.append((m.group(1), int(m.group(2)), int(m.group(3)), m.group(4), m.group(5)))
            continue
        flush(cur_row, cur_writes)
        parts = line.split(',')
        cur_row = dict(zip(header, parts)) if len(parts) == len(header) else None
        cur_writes = []
    flush(cur_row, cur_writes)

    top_pages = [
        dict(page=p, count=c, ms=round(m, 3))
        for p, (c, m) in sorted(pages.items(), key=lambda x: -x[1][1])[:5]
    ]
    top_spans = [
        dict(span=s, count=c, ms=round(m, 3))
        for s, (c, m) in sorted(spans.items(), key=lambda x: -x[1][1])[:8]
    ]
    top_writes = [
        dict(addr=a, size=sz, count=c)
        for (a, sz), c in gpu_writes.most_common(8)
    ]

    site_overlap = []
    if log_text and top_pages:
        hot_page = int(top_pages[0]['page'], 16)
        site_counts = Counter()
        for line in log_text.splitlines():
            if 'Readback sites (write faults' not in line:
                continue
            for m in READBACK_SITE_RE.finditer(line):
                addr = int(m.group(3), 16)
                if (addr & ~0xFFF) == hot_page:
                    site_counts[(m.group(3), m.group(1))] += int(m.group(2))
        write_ranges = [(int(w['addr'], 16), int(w['addr'], 16) + w['size']) for w in top_writes]
        for (addr_s, desc), cnt in site_counts.most_common(8):
            addr_v = int(addr_s, 16)
            overlaps = any(lo_w <= addr_v < hi_w for lo_w, hi_w in write_ranges)
            min_dist = min(
                (0 if lo_w <= addr_v < hi_w else min(abs(addr_v - lo_w), abs(addr_v - hi_w))
                 for lo_w, hi_w in write_ranges),
                default=None,
            )
            site_overlap.append(dict(
                addr=addr_s, count=cnt, site=desc,
                overlaps_top_gpu_write=overlaps, min_distance_bytes=min_dist,
            ))

    return dict(
        count=total_count,
        ms=round(total_ms, 3),
        write_faults=write_faults,
        ticks_since_write={str(k): v for k, v in ticks_hist.most_common(8)},
        top_pages=top_pages,
        top_spans=top_spans,
        top_gpu_writes=top_writes,
        hot_page_write_sites=site_overlap,
    )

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
    rt_log = folder/'runtime.log'
    rt_text = rt_log.read_text(encoding='utf8',errors='replace') if rt_log.exists() else ''
    with log.open(encoding='utf8',errors='replace') as f:
        overlap=overlap_summary(f,lo,lo+118,rt_text)
    (folder/'readback-summary.json').write_text(json.dumps(dict(lo=lo,hi=lo+118,groups=data,overlap=overlap),indent=2))
    print(folder.name,[(k,v['count'],v['pct'],v['p99']) for k,v in data.items() if ':' not in k or k.startswith(('state:','thread:Render','size:','queue:','joint:pending:Render'))])

if __name__=='__main__':
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    for name in sys.argv[1:]:
        analyze_file(Path(name))
