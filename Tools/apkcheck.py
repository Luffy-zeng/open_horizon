"""Verify package signatures, 16 KiB alignment, native libraries and cooked content."""
from pathlib import Path
import hashlib, os,sys,subprocess,zipfile,tempfile,shutil
build=Path(os.environ['ANDROID_HOME'])/'build-tools/36.0.0'
engine=Path('H:/UE/UE_5.9/Engine')
pak='South/Content/Paks/South-Android_ASTC.pak'
def digest(f):return hashlib.file_digest(f,'sha256').hexdigest()
def execute(cmd):
 p=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
 msg=p.stdout.decode('utf-8','replace')
 if p.returncode: raise RuntimeError(msg[-1400:])
 return msg
def check(arch,abi):
 apk=Path('Binaries/Android/South-'+arch+'.apk')
 target=Path('Android/Horizon.apk') if arch=='arm64' else Path('QA/模拟测试-v13-x64.apk')
 print('Checking',apk)
 sig=execute(['java','-jar',build/'lib/apksigner.jar','verify','--verbose','--print-certs',apk])
 print(sig.splitlines()[:5])
 if arch=='arm64' and Path('Android/horizonsysu.apk').exists():
  old=execute(['java','-jar',build/'lib/apksigner.jar','verify','--print-certs','Android/horizonsysu.apk'])
  cert=lambda s:next(v for v in s.splitlines() if 'certificate SHA-256 digest:' in v)
  assert cert(old)==cert(sig)
  print('Same signing certificate as v1.2 PASS')
 execute([build/'zipalign.exe','-c','-P','16','4',apk])
 print('16 KiB zipalign PASS')
 data=execute([build/'aapt.exe','dump','badging',apk])
 assert "application-label:'Horizon'" in data
 assert "versionCode='13'" in data and "versionName='1.3'" in data
 assert "package: name='cn.southcircuit.campus'" in data and "targetSdkVersion:'36'" in data
 print([s for s in data.splitlines() if s.startswith(("package:","native-code","sdkVersion","targetSdkVersion","application-label:"))])
 with zipfile.ZipFile(apk) as z:
  assert not z.testzip()
  libs=[f for f in z.namelist() if f.endswith('/libUnreal.so') or f.endswith('/libUE4.so')]
  print('Engine',libs)
  assert 'lib/'+abi+'/libUnreal.so' in libs
  with tempfile.TemporaryFile(dir='QA') as tmp:
   with z.open('assets/main.obb.png') as stream:shutil.copyfileobj(stream,tmp,4*1024*1024)
   tmp.seek(0)
   with zipfile.ZipFile(tmp) as contents:
    with contents.open(pak) as game: assert digest(game)==pakhash
  print('Embedded game data PASS')
 print('SHA256',digest(apk.open('rb')),apk.stat().st_size)
 if '--publish' in sys.argv:
  shutil.copyfile(apk,target)
  assert digest(apk.open('rb'))==digest(target.open('rb'))
  print('Verified',target)
game=Path('Saved/StagedBuilds/Android_ASTC')/pak
pakhash=digest(game.open('rb'))
listing=execute([engine/'Binaries/Win64/UnrealPak.exe',game.resolve(),'-List'])
Path('QA/android-pak.txt').write_text(listing,encoding='utf8')
for required in ('Drive/Track.bin','Drive/Type.bin','Drive/Song1.pcm','Drive/Song2.pcm','Art/Coach.uasset','Art/Heritage45.uasset','Art/Silk45.uasset','Art/T58.uasset','Art/T59.uasset',*(f'Drive/Detail45_{i:02}.bin' for i in range(27)),'Drive/Relief45.idx'):
 assert required in listing,required
if '--publish' in sys.argv:
 for required in ('Pocket/World.idx','Pocket/South.bin','Pocket/Car0.bin','Pocket/Car1.bin','Pocket/Car2.bin'):
  assert required in listing,required
 for desktop in ('Drive/South.bin','Drive/Car1.bin'):
  assert desktop not in listing,desktop
print('Game assets PASS',pakhash)
check('arm64','arm64-v8a')
if '--arm' not in sys.argv:
 check('x64','x86_64')
