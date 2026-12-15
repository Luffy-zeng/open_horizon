"""Audit every streamed page and the exact site revision before publishing."""
from pathlib import Path
import json,struct,numpy as np,hashlib,subprocess
root=Path('Content/Drive');pocket=Path('Content/Pocket')
meta=json.loads(Path('QA/relief45.json').read_text(encoding='utf8'))
assert meta['version']['commit']=='930ad4a9f6a3547b90649f636bbcbf909ff6835b'
def sha(path):
 with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
idx=root/'Relief45.idx';geo=Path('QA/Land45/Relief45.bin')
chunks=sorted(root.glob('Detail45_??.bin'))
assert len(chunks)==27
with geo.open('rb') as source:
 for i,part in enumerate(chunks):
  assert part.name==f'Detail45_{i:02}.bin' and part.read_bytes()==source.read(1<<26)
 assert not source.read(1)
print('Parts match the uncompressed source')
with idx.open('rb') as f:version,count=struct.unpack('<ii',f.read(8))
assert version==45 and idx.stat().st_size==8+56*count
data=np.fromfile(idx,offset=8,dtype='3f,3i,i8,6f')
flags={58:0,59:0};statics=0
with geo.open('rb') as f:
 for center,(mat,n,k),offset,bounds in data:
  assert mat in range(57,64) and 0<n<65536 and k>0 and k%3==0
  assert offset==f.tell() and np.isfinite(bounds).all() and np.isfinite(center).all() and (bounds[3:]>0).all()
  vertices=f.read(int(n)*16)
  assert len(vertices)==n*16
  faces=np.frombuffer(f.read(int(k)*2),'<u2')
  assert faces.size==k and faces.max()<n
  statics+=int(k)//3
  if int(mat) in flags:
   flags[int(mat)]+=int(k)//3
   uv=np.ndarray((n,2),'<f2',vertices,8,(16,2))
   assert np.isfinite(uv).all() and np.ptp(uv)>0
 assert f.tell()==geo.stat().st_size
assert flags=={58:32000,59:32000}
table=np.fromfile(pocket/'World.idx','<i')
base=0
with (pocket/'South.bin').open('rb') as f:
 for x,y,m,n,k,offset in table[1:-1].reshape(-1,6):
  assert offset==f.tell() and 0<=m<57
  f.seek(int(n)*40,1)
  if k:assert np.frombuffer(f.read(int(k)*4),'<u4').max()<n
  base+=int(k or n)//3
 assert table[-1]==f.tell()
assert base==meta['stats']['base'] and statics==meta['stats']['detail']
src=json.loads(Path('QA/Land45/data.json').read_text(encoding='utf8'))
assert base+statics==sum(i[-1] for i in src)
assert sum(i[2]=='45' for i in src)==63
print('Geometry PASS',len(src),base,statics,base+statics,flags,count)
files=[idx,geo,pocket/'South.bin',pocket/'World.idx',root/'Track.bin',root/'Type.bin']
meta['hashes']={file.as_posix():sha(file) for file in files}
meta['flags']=flags
Path('QA/geometry45.json').write_text(json.dumps(meta,ensure_ascii=False,indent=2),encoding='utf8')
print('Hashes PASS')
