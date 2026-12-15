"""Build both Android Shipping APKs. These intermediates must be signed again."""
from pathlib import Path
import os
import subprocess

base = Path(__file__).resolve().parents[1]
os.chdir(base)
config = base / 'Config/Android/AndroidEngine.ini'
original = config.read_bytes()
if b'KeyStore=' in original or b'KeyAlias=' in original:
    raise SystemExit('Existing signing configuration found, check AndroidEngine.ini')
# UAT's distribution step requires a keystore. Only a disposable intermediate
# goes through Gradle. The release key is never provided to Unreal or Gradle.
temporary = base / 'Intermediate/SigningStage'
temporary.mkdir(exist_ok=True, parents=True)
store = temporary / 'temporary.p12'
if store.exists():
    raise SystemExit('Previous build still active or interrupted. Check ' + str(store))
subprocess.run(['keytool', '-genkeypair', '-keystore', store, '-storetype', 'PKCS12',
                '-alias', 'temporary', '-dname', 'CN=Do Not Distribute', '-validity', '2',
                '-keyalg', 'RSA', '-keysize', '2048', '-storepass', 'temporary'], check=True)
staged = original + f"""
[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]
PackageName=cn.southcircuit.horizon
KeyStore={store.as_posix()}
KeyAlias=temporary
KeyStorePassword=temporary
""".encode()
try:
    config.write_bytes(staged)
    subprocess.run([r'H:\UE\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat',
        'BuildCookRun', f'-project={base / "South.uproject"}', '-platform=Android',
        '-cookflavor=ASTC', '-clientconfig=Shipping', '-distribution', '-build',
        '-cook', '-stage', '-pak', '-compressed', '-skipiostore', '-package',
        '-unattended', '-nop4', '-utf8output', '-nocompileuat'], check=True)
finally:
    if config.read_bytes() == staged:
        config.write_bytes(original)
    else:
        print('Config changed during build. Review AndroidEngine.ini before committing.')
    store.unlink(missing_ok=True)
