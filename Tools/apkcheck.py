"""Verify package signatures, 16 KiB alignment, native libraries and cooked content."""
from pathlib import Path
import hashlib, os,sys,subprocess,zipfile,tempfile,shutil
if not __debug__:
 raise SystemExit("Run without -O. Checks must be enabled.")
release='--release' in sys.argv
if '--publish' in sys.argv and not release:
 raise SystemExit('Use --release --publish for distribution. Debug builds cannot replace Horizon.apk.')
Path('QA').mkdir(exist_ok=True)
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
 apk=Path('QA/Signed/Horizon-'+arch+'.apk') if release else Path('Binaries/Android/South-'+arch+'.apk')
 target=Path('Android/Horizon.apk') if arch=='arm64' else Path('QA/Horizon-1.3.1-x64.apk')
 print('Checking',apk)
 sig=execute(['java','-jar',build/'lib/apksigner.jar','verify','--verbose','--print-certs',apk])
 if release:
  expected=hashlib.sha256(Path('Android/Horizon-release.cer').read_bytes()).hexdigest()
  all_schemes=execute(['java','-jar',build/'lib/apksigner.jar','verify','--min-sdk-version','23','--verbose','--print-certs',apk])
  for results in (sig,all_schemes):
   assert 'Number of signers: 1' in results.splitlines()
   assert 'Signer #1 certificate SHA-256 digest: '+expected in results.splitlines()
  print('Publisher certificate SHA-256',expected)
  for scheme in (1,2,3):
   line=next(s for s in all_schemes.splitlines() if s.startswith(f'Verified using v{scheme} scheme '))
   assert line.endswith(': true'),line
   print(line)
 else:
  print(sig.splitlines()[:5])
 execute([build/'zipalign.exe','-c','-P','16','4',apk])
 print('16 KiB zipalign PASS')
 data=execute([build/'aapt.exe','dump','badging',apk])
 assert "application-label:'Horizon'" in data
 assert "versionCode='14'" in data and "versionName='1.3.1'" in data
 package='cn.southcircuit.horizon' if release else 'cn.southcircuit.campus'
 assert f"package: name='{package}'" in data and "targetSdkVersion:'36'" in data
 assert "sdkVersion:'28'" in data and f"native-code: '{abi}'" in data
 if release:
  assert 'application-debuggable' not in data and 'testOnly' not in data
  print('Non-debuggable Shipping APK PASS')
 print([s for s in data.splitlines() if s.startswith(("package:","native-code","sdkVersion","targetSdkVersion","application-label:"))])
 with zipfile.ZipFile(apk) as z:
  assert not z.testzip()
  assert len(z.namelist())==len(set(z.namelist()))
  if release:
   assert {'META-INF/HORIZON.SF','META-INF/HORIZON.RSA','META-INF/MANIFEST.MF'} <= set(z.namelist())
   assert not any(p.lower().endswith(('.jks','.keystore','.p12','.pfx','.dpapi','.key')) for p in z.namelist())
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
