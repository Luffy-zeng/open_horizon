"""Exact deduplication for static UE patches. Write seek offsets for cell streaming."""
from pathlib import Path
import numpy as np,struct
root=Path("Content/Pocket")
root.mkdir(exist_ok=True)
count=total=0
with open('Content/Drive/South.bin','rb') as f, (root/'South.bin').open('wb') as w,(root/'World.idx').open('wb') as table:
 def read(n):
  a=f.read(n)
  if len(a)!=n: raise EOFError
  return a
 n=struct.unpack('<i',read(4))[0]
 table.write(struct.pack('<i',n))
 for _ in range(n):
  x,y,mat,nv,ni=struct.unpack('<5i',read(20))
  v=read(nv*40)
  assert not ni and nv%3==0
  _,keep,indices=np.unique(np.frombuffer(v,dtype='V40'),return_index=True,return_inverse=True)
  data=np.frombuffer(v,dtype='V40')[keep].tobytes()
  if len(data)+nv*4<len(v):
   ni=nv
   nv=len(keep)
   v=data+indices.astype('<u4').tobytes()
  table.write(struct.pack('<6i',x,y,mat,nv,ni,w.tell()))
  w.write(v)
  total+=len(indices);count+=nv
 table.write(struct.pack('<i',w.tell()))
 w.write(f.read())
print('Static vertices',total,count,'triangles',total//3)
print('Static bytes on disk', (root/'South.bin').stat().st_size)
