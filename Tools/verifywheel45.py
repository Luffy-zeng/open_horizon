"""End to end input trace on the private AVD. Run in free drive with -SouthTrace."""
from avdtest import *
import struct,re
assert 'Campus' in run('emu','avd','name').splitlines()
assert app in next(l for l in shell('dumpsys','window').splitlines() if 'mCurrentFocus=' in l)
pid=shell('pidof',app)
w,h=struct.unpack('>II',call('exec-out','screencap','-p')[16:24])
assert w>h
name=sys.argv[1] if len(sys.argv)>1 else 'neo'
def trace():
 return [x.split('LogTemp:')[-1].strip() for x in run('logcat','-d','--pid='+pid,'-s','UE:D').splitlines() if any(k in x for k in ('PAD ','WHEEL ','PANEL ','V45 DRAW'))]
print(run('install','-r','-t','QA/gesture45/gesture-qa.apk'))
windows=shell('dumpsys','window','windows')
window=re.split(r'Window #\d+ Window\{[^\n]*'+re.escape(app)+r'/[^\n]+GameActivity\}:',windows)[-1]
frame=re.search(r'Frames: [^\n]*? frame=\[(\d+),(\d+)\]\[(\d+),(\d+)\]',window)
left,top,right,bottom=map(int,frame.groups())
print('Android frame',left,top,right,bottom)
result=shell('am','instrument','-w','-e','left',left,'-e','top',top,'-e','width',right-left,'-e','height',bottom-top,'cn.southcircuit.gesturetest/.Gesture45')
print('size',w,h,result)
assert 'PASS wheel gesture' in result
time.sleep(.65)
lines=trace()
i=next(i for i,x in reversed(list(enumerate(lines))) if 'PAD 0 0 ' in x)
lines=lines[i:]
Path('QA/'+name+'-touch.txt').write_text('\n'.join(lines))
data=[tuple(map(float,m.groups())) for x in lines if (m:=re.search(r'WHEEL angle=([-.\d]+) steer=([-.\d]+) gas=(\d+)',x))]
print('trace',len(data),lines[0],lines[1],lines[-2],lines[-1],sep='\n')
a,s,g=zip(*data)
print('angle', min(a),max(a),'steer',min(s),max(s),'gas',min(g))
assert 61<max(a)<67 and -67<min(a)<-61 and min(g)==1 and min(s)<-.52 and max(s)>.52
j=a.index(max(a))
assert all(y>=x-.1 for x,y in zip(a[:j],a[1:j+1]))
assert all(y<=x+.1 for x,y in zip(a[j:],a[j+1:]))
assert 'PAD 1 ' in lines[-2] and 'PAD 0 ' in lines[-1]
print('PASS simultaneous gas, both turns, angle wrap, release')
