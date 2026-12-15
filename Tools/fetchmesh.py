"""Install the offline geometry optimizer for the asset-build step only."""
from pathlib import Path
import hashlib, urllib.request, tarfile, base64, json
base=Path('QA')
base.mkdir(exist_ok=True)
meta=json.load(urllib.request.urlopen('https://registry.npmjs.org/meshoptimizer/1.3.0'))
tgz=base/'mesh.tgz'
tgz.write_bytes(urllib.request.urlopen('https://registry.npmjs.org/meshoptimizer/-/meshoptimizer-1.3.0.tgz').read())
assert 'sha512-'+base64.b64encode(hashlib.sha512(tgz.read_bytes()).digest()).decode()==meta['dist']['integrity']
with tarfile.open(tgz) as f:
 f.extractall(base/'mesh',filter='data')
