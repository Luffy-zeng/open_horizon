"""Time actual presentation of frames while a single Android gesture holds the accelerator."""
from avdtest import *
assert 'Campus' in run('emu','avd','name').splitlines()
name=sys.argv[1]
print('Starting',name)
import struct
w,h=struct.unpack('>II',call('exec-out','screencap','-p')[16:24])
k=min(w/1440,h/810)
x,y=str(round(1298*k+.9*(w-1440*k))),str(round(647*k+.5*(h-810*k)))
if 'atlas' in sys.argv:
 shell('input','tap',round(114*k+.1*(w-1440*k)),round(309*k+.5*(h-810*k)))
 time.sleep(.9)
 shell('input','tap',round(w/2+529*k),round(h/2+294*k))
else:
 shell('input','tap',w//2,round(169*k+.5*(h-810*k)))
time.sleep(3)
capture(name+'-start')
pedal=subprocess.Popen([str(adb),'-s',device,'shell','input','swipe',x,y,x,y,'15500'])
time.sleep(.8)
timing=subprocess.Popen([sys.executable,'Tools/framerate.py','12','QA/'+name+'-frames.txt'])
time.sleep(5)
capture(name+'-drive')
time.sleep(5)
capture(name+'-late')
timing.wait()
pedal.wait()
time.sleep(1.6)
capture(name+'-finish')
print(shell('dumpsys','meminfo',app).split('TOTAL PSS:')[-1][:74])
