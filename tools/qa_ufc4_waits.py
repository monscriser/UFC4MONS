"""Attribute the runtime's six heaviest wait stacks per complete combat window."""
import bisect
import hashlib
import json
import re
import struct
import sys
from collections import Counter
from pathlib import Path

def symbols(data):
    h=struct.unpack_from('<I',data,60)[0]
    if data[h:h+4]!=b'PE\0\0':
        raise ValueError('Not PE')
    sections,_,table,count,size=struct.unpack_from('<HIIIH',data,h+6)
    base=h+24+size
    strings=table+count*18
    syms={}
    i=0
    while i<count:
        name,val,section,kind,storage,aux=struct.unpack_from('<8sIhHBB',data,table+i*18)
        i+=1+aux
        if not 0<section<=sections or storage not in (2,3):
            continue
        if name[:4]==bytes(4):
            off=strings+int.from_bytes(name[4:],'little')
            name=data[off:data.index(b'\0',off)]
        text=name.rstrip(b'\0').decode('ascii','replace')
        if not text or text.startswith(('.','$')):
            continue
        rva=val+struct.unpack_from('<I',data,base+(section-1)*40+12)[0]
        syms[rva]=text
    return syms

def callers(log,syms):
    keys=sorted(syms)
    def symbol(addr):
        idx=bisect.bisect_right(keys,addr)-1
        return syms[keys[idx]] if idx>=0 else '?'
    sites=Counter()
    readbacks=site_windows=0
    last_sites=None
    previous=None
    start=None
    active=False
    windows=0
    total=0
    weights=Counter()
    counts=Counter()
    names={}
    for m,s,line in re.findall(r'^\[(\d+):([\d.]+)\]\s*([^\n]*)',log,re.M):
        t=int(m)*60+float(s)
        if 'Dump: frame 0' in line:
            start=t+3
        site=re.match(r'Readback sites \(write faults, this window\): (\d+): (.*)',line)
        if site:
            if start is not None and last_sites is not None and last_sites>=start and t<=start+120 and 4.8<t-last_sites<5.3:
                readbacks+=int(site[1])
                site_windows+=1
                for item in site[2].split('; '):
                    entry=re.match(r'(.+?) \(from (.*?)\) \[.*?\] (\d+) at ',item)
                    if entry:
                        key=entry[1].split('\\')[-1]+' from '+entry[2]
                        sites[key]+=int(entry[3])
            last_sites=t
        header=re.match(r'GPU tick waits: ([\d.]+)%',line)
        if header:
            active=start is not None and previous is not None and previous>=start and t<=start+120
            if active:
                if not 4.8<t-previous<5.3:
                    raise ValueError('Missing trace window')
                windows+=1
                total+=float(header[1])*(t-previous)*10
                seconds=t-previous
            previous=t
            continue
        if not active:
            continue
        hit=re.match(r'([\d.]+)%\s+(\d+) waits, thread ',line)
        if not hit:
            continue
        frames=[int(x,16) for x in re.findall(r'ufc4-runtime\.exe\+0x([0-9a-fA-F]+)',line)]
        if len(frames)<2 or 'Scheduler4Wait' not in symbol(frames[0]):
            continue
        caller=symbol(frames[1])
        names[hex(frames[1])]=caller
        group=next((tag for key,tag in [('BufferCache10ReadMemory','BufferCache::ReadMemory'),
                    ('StreamBuffer10PrepareMap','StreamBuffer::PrepareMap'),
                    ('Presenter12PrepareFrame','Presenter::PrepareFrame')] if key in caller),caller)
        weights[group]+=float(hit[1])*seconds*10
        counts[group]+=int(hit[2])
    if windows<21 or not total:
        raise ValueError('Insufficient wait trace')
    return dict(windows=windows,site_windows=site_windows,readbacks=readbacks,top_sites=dict(sites.most_common(5)),wait_ms=round(total,2),symbols=names,reported_calls=dict(counts),
                share_pct={k:round(100*v/total,3) for k,v in weights.most_common()})

if __name__=='__main__':
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from qa_ufc4_series import sample
    exe=Path('bin/ufc4-runtime.exe').read_bytes()
    digest=hashlib.sha256(exe).hexdigest()
    if digest!='dc80e2ef31d2a2b7ec6e96aef047ed674a581c98354f6ab00a34f8831791a867':
        raise ValueError('Unexpected control binary')
    syms=symbols(exe)
    for arg in sys.argv[1:]:
        folder=Path(arg)
        row=sample(folder)
        if row['runtime']!=digest or row['scenario']!='uncapped-cross3-round1-wait-trace':
            raise ValueError('Trace configuration mismatch')
        result=callers((folder/'runtime.log').read_text(encoding='utf8'),syms)
        print(folder.name,result['windows'],result['wait_ms'],result['share_pct'])
        (folder/'wait-trace.json').write_text(json.dumps(result,indent=2))
