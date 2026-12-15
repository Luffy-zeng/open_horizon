"""Quantized streaming pages for the original v45 campus, including the 04C–Q updates.
Only geometric degenerates are discarded. Each face belongs to one distance band."""
from pathlib import Path
import numpy as np, json, struct, collections, re, time
root=Path('QA/Land45')
out=Path('Content/Drive')
meta=json.loads((root/'data.json').read_text(encoding='utf8'))
version=json.loads((root/'version.json').read_text(encoding='utf8'))
assert version['commit'].startswith('930ad4a')
def base_faces(cat,size,src):
 if cat not in ('01','02','04','05','06'):return np.zeros(len(size),bool)
 threshold=(.044 if src>250000 else .012 if src>35000 else .0006) if cat=='04' else 0
 return size>threshold
def shader(mat,cat):
 key=mat.split(' · ')[-1]
 if cat=='45':
  if key in ['铸铜','发丝','铜脊','深铜','基铜','旗杆']:return 57
  if key=='校印':return 58
  if key=='五星':return 59
  if key in ['浅浮雕','石板','细斩石']:return 60
  if key in ['红边','白边','旗绳']:return 61
  return 62
 if re.search('明窗|玻窗|反光|窗影|glass|window|glaz|pane[0-9]',key,re.I):return 63
 if re.search('turf|leaf|leaves|foliage|grass|crown|shoot|greenery|bush|fern|草叶|芽|灌|叶|草茵|树冠',key,re.I):return 62
 return 61
def page(x,n,uv,rgb,mat,reach,cx,cy):
 # Block-local positions and octahedral normals retain smooth portrait shading.
 count=len(x)
 q=np.empty((count*3,16),'u1')
 lo=x.min((0,1)); extent=np.maximum(x.max((0,1))-lo,.00001)
 q[:,:6]=np.ascontiguousarray(np.rint((x.reshape(-1,3)-lo)*(65535/extent)).clip(0,65535).astype('<u2')).view('u1')
 a=n.reshape(-1,3); ab=a[:,:2]/np.maximum(abs(a).sum(1,keepdims=True),1.e-8)
 b=np.where(a[:,2:]<0,(1-abs(ab[:,::-1]))*np.where(ab<0,-1,1),ab)
 q[:,6:8]=np.rint(b*127+127).clip(0,254).astype('u1').repeat(1 if n.ndim==3 else 3,0)
 if mat in (58,59):
  q[:,8:12]=np.ascontiguousarray(uv.reshape(-1,2).clip(-65000,65000).astype('<f2')).view('u1')
 else:q[:,8:12]=0
 q[:,12:15]=np.repeat(rgb,3,axis=0);q[:,15]=255
 packed,ix=np.unique(q.view('V16').ravel(),return_inverse=True)
 assert len(packed)<65536
 offset=f.tell()
 f.write(packed.tobytes());f.write(ix.astype('<u2').tobytes())
 table.append(struct.pack('<fffiiiQ6f',cx,cy,reach,mat,len(packed),count*3,offset,*lo,*extent))
 return len(packed)
def build():
 global f,table
 table=[];counts=collections.Counter(); start=time.time()
 f=(Path('QA/Land45')/'Relief45.bin').open('wb')
 for num,label,cat,slots,src,total in meta:
  if cat in ('01','02','05','06'):
   counts['base']+=total;continue
  with np.load(root/(num+'.npz')) as obj:
   x,n,uv,m=[obj[k] for k in ('xyz','n','uv','ids')]
  ar=np.linalg.norm(np.cross(x[:,1]-x[:,0],x[:,2]-x[:,0]),axis=1)
  base=base_faces(cat,ar,src)
  counts['base']+=int(base.sum())
  if base.all():continue
  if base.any():x,n,uv,m,ar=[i[~base] for i in (x,n,uv,m,ar)]
  mid=x.mean(1)
  tex=np.array([shader(k,cat) for k,c in slots])[m]
  colors=np.clip(np.array([c for k,c in slots]),0,1)
  rgb=np.rint(np.power(colors,1/2.2)*255).astype('u1')[m]
  # Additive LOD. Keep the largest architectural faces to the horizon of the drive cells.
  radius=np.select([ar>.075,ar>.012,ar>.002,ar>.00032],[142,90,58,37],default=22)
  if '草叶' in label or '细草' in label or '地被' in label: radius[:]=15
  if cat=='45':
   radius[:]=107 if tex[0] in (58,59) or '旗' in label else 74 if tex[0]==57 else 62
   if tex[0]==62:radius[:]=13 if '草坪' in label else 24
  elif cat=='07R':radius=np.minimum(radius,48)
  elif cat=='05B':radius=np.minimum(radius,108)
  if cat!='45':radius=np.where(tex==62,np.minimum(radius,35),radius)
  width=np.where(radius<=25,8,np.where(radius<65,16,32))
  ij=np.floor(mid[:,:2]/width[:,None]).astype('i')
  code=((ij[:,0].astype('int64')+4096)*8192+ij[:,1]+4096)*100000+radius*100+tex
  order=np.argsort(code,kind='stable')
  for g in np.split(order,1+np.flatnonzero(np.diff(code[order]))):
   i=g[0];r=int(radius[i]);mat=int(tex[i]);cx,cy=(ij[i]+.5)*width[i]
   for chunk in np.array_split(g,(len(g)+20479)//20480):
    counts['verts']+=page(x[chunk],n[chunk],uv[chunk],rgb[chunk],mat,r,cx,cy)
    counts['detail']+=len(chunk)
    if cat=='45':counts['V45']+=len(chunk)
  if int(num)%100==0 or len(x)>500000:print(num,label,len(table),f.tell(),round(time.time()-start,1),flush=True)
 f.close()
 from chunk45 import split
 split()
 assert counts['base']+counts['detail']==sum(r[5] for r in meta)
 assert counts['V45']==1827772
 (out/'Relief45.idx').write_bytes(struct.pack('<ii',45,len(table))+b''.join(table))
 print(dict(counts),'pages',len(table),'bytes',f.tell() if not f.closed else (Path('QA/Land45')/'Relief45.bin').stat().st_size)
 (Path('QA')/'relief45.json').write_text(json.dumps(dict(version=version,stats=counts,pages=len(table)),ensure_ascii=False,indent=2),encoding='utf8')
if __name__=='__main__':build()
