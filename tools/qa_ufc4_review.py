"""Check raw HUD samples and calculate an exact wall-clock window between them."""
import csv
import json
import re
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from qa_ufc4_metrics import analyze

def hud(path):
    # Raw BGRA. Check saturated corner bars and clock glyphs, not the game logo.
    data = path.read_bytes()
    if len(data) != 1920*1080*4:
        raise ValueError('Unexpected resolution')
    def count(x1,x2,y1,y2,channel):
        total = 0
        for y in range(y1,y2):
            for x in range(x1,x2):
                i=4*(1920*y+x)
                total += data[i+channel]>120 and data[i+channel]>data[i+2-channel]+70
        return total
    clock = bytes(data[(y*1920+x)*4+1] > 180 for y in range(965,1010) for x in range(970,1070))
    top = bytes(data[(y*1920+x)*4+1] > 180 for y in range(96,146) for x in range(912,1012))
    if not 200 < sum(clock) < 1650 and 150 < sum(top) < 1650:
        clock = top
    return count(65,395,40,95,2),count(1525,1855,40,95,0),clock

def verify(first,last):
    a,b = hud(first),hud(last)
    for red,blue,clock in (a,b):
        if min(red,blue)<1700 or not 150<sum(clock)<2000:
            raise ValueError('No combat HUD at both ends')
    if sum(x!=y for x,y in zip(a[2],b[2]))<60:
        raise ValueError('Clock region unchanged')
    return [list(s[:2]) for s in (a,b)]

def check_visibility(events):
    shots=[float(s.split()[0]) for s in events if 'capture requested' in s]
    if len(shots)!=2:
        raise ValueError('Missing capture timestamps')
    if any(shots[0]<=float(s.split()[0])<=shots[1] for s in events if 'window unconfirmed' in s):
        raise ValueError('Minimized state unconfirmed during combat')

def check_cross(events,log):
    shots=[float(s.split()[0]) for s in events if 'capture requested' in s]
    presses=[float(s.split()[0]) for s in events if s.split()[1:]==['cross']]
    if len(shots)!=2 or len(presses)<42 or presses[0]>shots[0] or shots[1]-presses[-1]>3.25:
        raise ValueError('Missing Cross coverage')
    if any(abs(y-x-3)>.25 for x,y in zip(presses,presses[1:])):
        raise ValueError('Cross cadence drift')
    if log.count('pad file: buttons 0x4000')<len(presses):
        raise ValueError('Cross not acknowledged')

def review(folder):
    check_visibility((folder/'events.txt').read_text().splitlines())
    snaps=sorted(folder.glob('*_present_1920x1080_bgra.raw'))
    if len(snaps)!=2:
        raise ValueError('Expected two unscaled HUD samples')
    evidence=verify(*snaps)
    log=(folder/'runtime.log').read_text(encoding='utf8')
    events=(folder/'events.txt').read_text().splitlines()
    if any('uncapped-cross3' in s for s in events):
        check_cross(events,log)
    def times(pattern):
        return [int(m)*60+float(s) for m,s in re.findall(r'\[(\d+):([\d.]+)\] '+pattern,log)]
    shots=times('Dump: frame')
    if len(shots)!=2 or shots[1]-shots[0]<125:
        raise ValueError('HUD evidence too close')
    if any(shots[0] <= t <= shots[1] for t in times(r'.*ingame_ftue/ingame_ftue')):
        raise ValueError('Tutorial interrupted fight')
    first=times('Frame stats:')[0]
    start=round(shots[0]-first+8,3)
    csv_path=folder/'frames.csv'
    summary=analyze(csv_path,start,start+120)
    with csv_path.open() as f:
        rows=[r for r in csv.DictReader(f) if start<=float(r['t_s'])<=start+120]
    if not rows or abs(summary['seconds']-120)>.15:
        raise ValueError('Window missing intervals')
    if any(abs(float(b['t_s'])-float(a['t_s'])-float(b['frame_ms'])/1000)>.001 for a,b in zip(rows,rows[1:])):
        raise ValueError('Non-contiguous flip intervals')
    summary.update(hud_pixels=evidence,zero_draw_rows=sum(float(r['draws'])==0 for r in rows),
                   status='HUD markers and clock change detected; confirm scene and fighters')
    (folder/'combat.json').write_text(json.dumps(summary,indent=2))
    return summary

if __name__=='__main__':
    print(review(Path(sys.argv[1])))
