"""Verify the full UE project or restore missing game resources from the matching Release."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
import argparse, hashlib, shutil, subprocess

ROOT = Path(__file__).resolve().parents[1]
TAG = 'v1.3.1'
ARCHIVE = 'Horizon-1.3.1-UE.zip'

def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def check():
    manifest = (ROOT/'Content-SHA256.txt').read_text(encoding='utf8').splitlines()
    missing = {}
    seen = set()
    for line in manifest:
        sha, name = line.split('  ', 1)
        path = ROOT / name
        if name in seen or not path.resolve().is_relative_to(ROOT/'Content'):
            raise SystemExit(f'Invalid content path {name}')
        seen.add(name)
        if not path.exists():
            missing[name] = sha
        elif digest(path) != sha:
            raise SystemExit(f'Local changes or a damaged file found at {name}. Original left intact.')
    if not seen:
        raise SystemExit('Empty content manifest')
    print(f'Checked {len(seen)} assets, {len(missing)} missing.')
    return missing

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument('--archive', type=Path, help='Local copy of '+ARCHIVE)
    source.add_argument('--download', action='store_true', help='Download with the signed-in GitHub CLI')
    args = parser.parse_args()
    missing = check()
    if not missing:
        return
    if not (args.archive or args.download):
        raise SystemExit('Use --download or --archive <file> to restore missing assets.')
    with TemporaryDirectory(dir=ROOT) as temp:
        archive = args.archive
        if args.download:
            subprocess.run(['gh','release','download',TAG,'--pattern',ARCHIVE,'--dir',temp], cwd=ROOT,check=True)
            archive = Path(temp)/ARCHIVE
        with ZipFile(archive) as z:
            for name, sha in missing.items():
                dest = ROOT/name
                dest.parent.mkdir(exist_ok=True,parents=True)
                part = Path(temp)/'asset.tmp'
                with z.open('Horizon/'+name) as src, part.open('wb') as dst:
                    shutil.copyfileobj(src,dst,1024*1024)
                if digest(part) != sha:
                    raise SystemExit(f'Invalid SHA-256 for {name}')
                if dest.exists():
                    raise SystemExit(f'Refusing to overwrite {name}')
                part.rename(dest)
    if check():
        raise SystemExit('Incomplete project')

if __name__=='__main__':
    main()
