"""Touch the visible buttons through Android. Verify each event with the UE HUD trace."""
from avdtest import *
import struct,re
assert 'Campus' in run('emu','avd','name').splitlines()
assert app in next(l for l in shell('dumpsys','window').splitlines() if 'mCurrentFocus=' in l)
pid=shell('pidof',app)
w,h=struct.unpack('>II',call('exec-out','screencap','-p')[16:24])
assert w>h
tag=('cutout' if 'hole' in sys.argv else 'check')+str(w)
def trace():return run('logcat','-d','--pid='+pid,'-s','UE:D')
lines=trace()
layout=re.findall(r'PANEL Panel_(\d+)_(\d+)_(\d+)_(\d+) scale (\S+) layout (\S+) (\S+)',lines)[-1]
cw,ch,tx,ty,k,dx,dy=map(float,layout)
edge=.8*dx/k
print(tag,(w,h),layout,flush=True)
# Use Android's window frame, independently of the game's reported tap coordinates.
windows=shell('dumpsys','window','windows')
window=re.split(r'Window #\d+ Window\{[^\n]*'+re.escape(app)+r'/[^\n]+GameActivity\}:',windows)[-1]
frame=re.search(r'Frames: [^\n]*? frame=\[(\d+),(\d+)\]\[(\d+),(\d+)\]',window)
assert frame is not None
left,top,right,bottom=map(int,frame.groups())
print('Android frame',left,top,right,bottom,flush=True)
unit=min((right-left)/1440,(bottom-top)/810)
edge=.8*((right-left)/unit-1440)/2
def tap(x,y,screen):
    xx=round((left+right)/2+(x-720)*unit)
    yy=round((top+bottom)/2+(y-405)*unit)
    shell('input','tap',xx,yy)
    expected.append((x,y,screen,xx,yy))
    time.sleep(.75)
expected=[]
if 'hole' in sys.argv:
    capture(tag+'-garage')
if 'scene' in sys.argv:
    capture(tag+'-garage')
    tap(1230,654,0)
    for i in range(50):
        time.sleep(.6)
        if 'V45 DRAW 1.0 152.0' in trace():break
    time.sleep(.9)
    capture(tag+'-wide')
    tap(257,80,4)
    capture(tag+'-bronze')
    tap(388,80,4)
    capture(tag+'-flags')
    tap(1250,737,4)
    time.sleep(2)
    capture(tag+'-lawn')
    tap(1090+edge,201,1)
    tap(710,335,3)
    time.sleep(10)
if 'cal' in sys.argv:
    tap(425,755,0)
    capture(tag+'-cal')
    for i in range(4):tap(1330+.75*dx/k if i in (1,2) else 110-.75*dx/k,95 if i<2 else 715,0)
    capture(tag+'-saved')
tap(255,693,0)
time.sleep(10)
capture(tag+'-free')
tap(114-edge,309,1)
capture(tag+'-map')
tap(1100,206,2)
tap(135,749,2)
tap(1090+edge,201,1)
capture(tag+'-pause')
tap(710,230,3)
tap(1090+edge,286,1)
tap(158,737,4)
tap(1338+edge,201,1)
time.sleep(.6)
logs=trace()
Path('QA/'+tag+'-trace.txt').write_text('\n'.join(x for x in logs.splitlines() if any(z in x for z in ('PAD ','PANEL ','V45 ','SOUTH READY','Texture pool','Error:','Fatal '))),encoding='utf8')
actual=re.findall(r'PAD \d+ 0 v=[^ ]+ hud=([-.\d]+),([-.\d]+) screen=(\d+)',logs)[-len(expected):]
assert len(expected)==len(actual),(expected,actual)
worst=0
for (x,y,s,xx,yy),(a,b,c) in zip(expected,actual):
    err=max(abs(x-float(a)),abs(y-float(b)))
    print('panel',xx,yy,'hud',a,b,'screen',c,'delta',round(err,2))
    assert int(c)==s and err<5,(x,y,s,a,b,c)
    worst=max(worst,err)
if 'scene' in sys.argv:assert re.search('V45 DRAW 1.0 152.0 .*flags=64000',logs)
print('PASS',len(actual),'taps. Max axis error in 1440x810 layout units',round(worst,2))
