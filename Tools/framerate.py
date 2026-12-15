from avdtest import run,shell,app
import statistics,sys,time
from pathlib import Path
assert 'Campus' in run('emu','avd','name').splitlines()
layer=next(x for x in shell('dumpsys','SurfaceFlinger','--list').splitlines() if x.startswith('SurfaceView['+app) and '(BLAST)' in x)
def stamps():
 rows=shell('dumpsys SurfaceFlinger --latency "'+layer+'"').splitlines()
 return [int(t.split()[1]) for t in rows if len(t.split())==3 and 0<int(t.split()[1])<2**63-1]
initial=stamps()
times=set()
end=time.monotonic()+float(sys.argv[1])
while time.monotonic()<end:
 time.sleep(.75)
 times.update(t for t in stamps() if t>max(initial,default=0))
s=sorted(times)
if len(s)<5:
 print('no timing samples',len(s))
else:
 dt=[(b-a)/1e6 for a,b in zip(s,s[1:])]
 print('frames',len(dt),'duration',round(sum(dt)*.001,2),'fps',round(1000*len(dt)/sum(dt),1),'median_ms',round(statistics.median(dt),2),'p95_ms',round(sorted(dt)[int(len(dt)*.95)],2))
 if len(sys.argv)>2:Path(sys.argv[2]).write_text('\n'.join(map(str,s)))
