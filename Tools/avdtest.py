"""Exercise only this project's private Android 14 test device."""
from pathlib import Path
import subprocess, sys,time,os
adb=Path('H:/UE/Android/SDK/platform-tools/adb.exe')
device='emulator-5584'
app='cn.southcircuit.campus'
def call(*args,timeout=100):
 return subprocess.check_output([str(adb),'-s',device,*map(str,args)],timeout=timeout)
def run(*args,timeout=100):
 return call(*args,timeout=timeout).decode('utf-8','replace').strip()
def shell(*args):return run('shell',*args)
def capture(name):
 p=Path('QA/phone-'+name+'.png')
 b=call('exec-out','screencap','-p')
 assert b[:4]==b'\x89PNG'
 p.write_bytes(b)
 print(p)
def launch(extra=''):
 activity=shell('cmd','package','resolve-activity','--brief',app).splitlines()[-1]
 assert activity.startswith(app+'/'),activity
 shell('am','force-stop',app)
 args=['am','start','-n',activity]
 if extra:args+=['--es','cmdline','"'+extra+'"']
 print(shell(*args))
def logs():
 pid=run('shell','pidof '+app+' || true')
 if pid:
  lines=run('logcat','-d','--pid='+pid,'-t','2000')
 else:
  lines=run('logcat','-d','-t','1500')
 fname=Path('QA/mobile-log.txt')
 fname.write_text(lines,encoding='utf-8')
 print('pid',pid)
 for line in [x for x in lines.splitlines() if any(w in x for w in ('SOUTH READY','TOUCH ','Campus streaming','Fatal error','Fatal signal','Assertion failed','Error:','Exception:', 'FATAL EXCEPTION','AndroidRuntime: Caused by','LogRHI: Using','LogVulkanRHI: Display: Found','Device Profile:','Failed to load'))][-17:]:
  print(line[:240])
def test():
 assert 'Campus' in run('emu','avd','name').splitlines()
 for a in sys.argv[1:]:
  if a=='install':
   files=list(Path('Binaries/Android').glob('South*ASTC*x64*.apk'))+list(Path('Binaries/Android').glob('South*x64*.apk'))
   if not files:files=list(Path('Binaries/Android').glob('South*.apk'))
   target=max(files,key=lambda p:p.stat().st_mtime)
   print(target,target.stat().st_size)
   print(run('install','-r',target,timeout=240))
  elif a=='open':launch()
  elif a.startswith('start:'):launch(a[6:])
  elif a=='log':logs()
  elif a.startswith('wait:'):time.sleep(float(a[5:]))
  elif a.startswith('shot:'):capture(a[5:])
  elif a.startswith('tap:'):shell('input','tap',*a[4:].split(','))
  elif a.startswith('hold:'):
   x,y,d=a[5:].split(',')
   shell('input','swipe',x,y,x,y,d)
  elif a=='stop':shell('am','force-stop',app)
  elif a=='info':
   print(shell('getprop','ro.build.version.release'),shell('getprop','ro.product.cpu.abi'),shell('wm','size'))
  else:raise ValueError(a)
if __name__=='__main__':test()
