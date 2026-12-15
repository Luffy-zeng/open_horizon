from pathlib import Path
import json, re,numpy as np
m=json.load(open('../map/Campus_Heritage/assets/campus.json',encoding='utf8'))
src=''.join(Path('Source/South/Drive.inl').read_text(encoding='utf8').split())
b=np.array([(*p,*q,h) for name,h,poly in m['buildings']for p,q in zip(poly,poly[1:]+poly[:1]) if h>1])
o=np.array([(x,y,s*.29)for x,y,s,*_ in m['trees']]+m['hits'])
for i,r in enumerate(re.findall(r'\{\{[-\d.,{}]+\}\}',src)):
 path=np.array(json.loads(r.replace('{','[').replace('}',']')))
 for p,q in zip(path,path[1:]):
  pts=np.linspace(p,q,int(np.linalg.norm(q-p)*3))
  n=np.where((o[:,0]>min(p[0],q[0])-4)&(o[:,0]<max(p[0],q[0])+4)&(o[:,1]>min(p[1],q[1])-4)&(o[:,1]<max(p[1],q[1])+4))[0]
  if not len(n):continue
  dx=np.min(np.linalg.norm(pts[:,None,:]-o[n,:2],axis=2),axis=0)-o[n,2]
  if dx.min()<1.2: print(i,p,q,'near',o[n[dx<1.2]],dx.min())
  pa=pts[:,None,:]-b[:,:2];v=b[:,2:4]-b[:,:2]
  d=np.linalg.norm(pa-(np.clip((pa*v).sum(2)/((v*v).sum(1)+1e-9),0,1))[:,:,None]*v,axis=-1)
  if d.min()<1.2:print(i,p,q,'wall',b[d.min(0).argmin()],d.min())
