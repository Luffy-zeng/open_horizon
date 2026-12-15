"""Compile metre-space site meshes to spatial batches, original campus transforms and collision data."""
import numpy as np, collections,json,math,struct,pathlib
from pathlib import Path
a=Path('../map/Campus_Heritage/assets')
D=Path('Content/Drive')
meta=json.loads((a/'campus.json').read_text(encoding='utf8'))
maps=['tarmac.jpg','concrete_pavement_02_Diffuse.jpg','brick_pavement_02_Diffuse.jpg','grass.jpg','earth.jpg','brown_mud_leaves_01_Diffuse.jpg','grey_plaster_02_Diffuse.jpg','red_bricks_04_Diffuse.jpg','red_brick_03_Diffuse.jpg','red_brick_Diffuse.jpg','grey_roof_tiles_02_Diffuse.jpg','sash.png','panel.png','newglass.png','bark_brown_02_Diffuse.jpg','crown0.png','crown1.png','crown2.png','island_tree_010.png','island_tree_011.png','fern_020.png','grass_bermuda_010.png','shrub_010.png','shrub_040.png']
maps+=['japanese_camphor_bark_Diffuse.jpg','island_tree_020.png','island_tree_021.png','forest_leaves_03_Diffuse.jpg','mossy_brick_floor_Diffuse.jpg','worn_mossy_plasterwall_Diffuse.jpg','palm_Diffuse.jpg','maxim.png','north.png','south.png','exam.png','pedestal.png']
def material(key,col):
 d=meta['materials'].get(key)
 rgb=np.clip(np.array(col)**(1/2.2)*255,0,255) if d is None else np.array(list(bytes.fromhex(d['c'])))
 img=d.get('map') if d else None
 idx=maps.index(img)+1 if img in maps else 0
 if key in ('rosegranite','silverslab','limeconcrete','砂红铺石'):
  rgb={'rosegranite':[202,154,139],'silverslab':[187,179,168],'limeconcrete':[154,157,155],'砂红铺石':[187,130,114]}[key];idx=2
 if key=='water':idx=37
 if key.startswith('SYSU') and key[4:].isdigit():idx=38+int(key[4:])
 if key in ('turf','fibre','shoot','fern','limeleaf','zoysia','rye','deep'):idx=56
 if key=='edgestone':idx=2
 if key in ('talon','deepbark'):idx=25
 if key=='moss':idx=28
 if key=='grass':rgb=[151,184,111]
 return idx,rgb
# XYZ UE (north,east,up), normal, texture coordinates, sRGB, material data.
def verts(xyz,n,uv,rgb,pr=(0,.7)):
 out=np.empty((len(xyz),10),np.float32)
 out[:,:3]=xyz[:,[1,0,2]]*100;out[:,3:6]=n[:,[1,0,2]]
 out[:,6:8]=uv;out[:,7]=1-uv[:,1];out[:,8:]=pr
 u=out.view('u1').reshape(-1,40);u[:,32:35]=rgb;u[:,35]=255
 u[:,36:38]=np.asarray(pr)*[100,255];u[:,38:40]=0
 return out
def ints(*v):f.write(struct.pack('<'+'i'*len(v),*v))
def emit(idx,v,ii):
 assert np.isfinite(v[:,:8]).all() and ii.max()<len(v) and ii.min()>=0
 ints(idx,len(v),ii.size);v.tofile(f);ii.astype('i').tofile(f)
if __name__=='__main__':
 f=(D/'South.bin').open('wb')
 # Static geometry, regrouped in 80 m cells. All verts include separate hard normals.
 from relief45 import base_faces
 root=Path('QA/Land45')
 cells=collections.defaultdict(list)
 total=0
 from scipy.spatial import cKDTree
 arbor=cKDTree(np.asarray(meta['trees'])[:,:2])
 rng=np.random.default_rng(411)
 detail=[]
 for name,label,cat,mats,src,keep in json.loads((root/'data.json').read_text(encoding='utf8')):
  if cat not in ('01','02','04','05','06'):continue
  with np.load(root/(name+'.npz')) as obj:
   x,n,uv,idm=[obj[i] for i in ['xyz','n','uv','ids']]
  if cat=='04':
   mask=base_faces(cat,np.linalg.norm(np.cross(x[:,1]-x[:,0],x[:,2]-x[:,0]),axis=1),src)
   if not mask.any():continue
   x,n,uv,idm=[field[mask] for field in (x,n,uv,idm)]
  mt=[material(k.split(' · ')[-1],col)for k,col in mats]
  tex=np.array([i for i,c in mt])[idm]
  color=np.array([c for i,c in mt])[idm]
  # UV density of the paving stone overlay, hide urban base underneath.
  uv[tex==2]*=.52
  if '校外地坪' in label:x[:,:,2]-=.04
  centers=x.mean(1)
  if name in ('0','1'):
   # Bake diffuse occlusion around trunks and vary surface colour over several scales.
   dist=arbor.query(x[:,:,:2].reshape(-1,2),workers=5)[0].reshape(len(x),3)
   d=dist.mean(1)
   ax,by=centers[:,:2].T
   k=1-.36*np.exp(-d*d/5.8)-.13*np.exp(-d*d/28.)
   k*=1+.043*np.sin(ax*1.63+by*.44)*np.sin(by*1.1)+.047*np.sin(ax*.72+by*.029)
   color=np.clip(color*k[:,None],0,255)
   if name=='1':
    # Leaf and grass positions use barycentric interpolation on actual lawn faces.
    selected=np.nonzero((tex==4)&(n[:,2]>.92)&(d<10))[0]
    g=selected[rng.random(len(selected))<.19]
    w=rng.dirichlet(np.ones(3),len(g))
    p=(x[g]*w[:,:,None]).sum(1)
    s=rng.uniform(.52,1.48,len(g));p[:,2]-=.025
    detail=np.column_stack([p,rng.uniform(0,6.283,len(g)),s,s,s*.87]).astype('f')
    print('additional grass',len(detail),flush=True)
  ix,iy=np.floor(centers[:,:2].T/80).astype(int)
  ids=((ix+50)*100+iy+50)*100+tex
  sort=np.argsort(ids)
  for g in np.split(sort,np.flatnonzero(np.diff(ids[sort]))+1):
   i=g[0]; key=(ix[i],iy[i],tex[i])
   if abs(key[0])>500 or abs(key[1])>500:raise ValueError('world coordinate overflow')
   v=verts(x[g].reshape(-1,3),n[g].repeat(3,0),uv[g].reshape(-1,2),color[g].repeat(3,0))
   cells[key].append(v)
   total+=len(g)
 print('Static',len(cells),total,flush=True)
 ints(len(cells))
 for (x,y,t),parts in sorted(cells.items()):
  v=np.concatenate(parts);ints(x,y)
  # Triangle soup avoids an extra index buffer on disk.
  ints(t,len(v),0);v.tofile(f)
 del cells
 source=np.memmap(a/'campus.bin',dtype='u1',mode='r')
 models=[]
 for o in meta['items']:
  cat=int(o['cat'][:2]);name=o['name']
  if cat not in [7,8,9]:continue
  if cat==8 and name.startswith(('老榕','草地 · Zoysia','Axonopus','草地 · 碎叶')):cat=18
  loc=np.asarray(o['instances'],dtype='f')
  # V45 supplies its own clipped hedge and turf around the monument.
  if cat in [8,18] and len(loc):loc=loc[~((abs(loc[:,0]-1)<6.1)&(abs(loc[:,1]-150)<4.3))]
  if cat==18 and name.startswith('Axonopus'):loc=np.vstack([loc[::3],detail[int(name[-1])::4]])
  if name.startswith('草地 · Zoysia'):loc=loc[::5]
  if cat==8 and name.startswith('Root'):cat=18
  if len(loc)==0:continue
  models.append((o,cat,loc))
 ints(len(models))
 for o,cat,loc in models:
  ints(cat,len(loc),len(o['parts']));loc.tofile(f)
  for k,offset,nv,ni in o['parts']:
   v=np.ndarray((nv,8),'f',source,offset)
   ii=np.ndarray((ni,),'i',source,offset+32*nv)
   idx,col=material(k,[.2,.3,.09])
   normals=v[:,3:6] if idx!=56 else np.tile([0.,0.,1.],(len(v),1))
   emit(idx,verts(v[:,:3],normals,v[:,6:8],col),ii)
 print('Models',len(models),sum(len(r[2]) for r in models),'size',f.tell())
 f.close()
 f=(D/'Track.bin').open('wb')
 z=np.load(a.parent/'work/grades.npy')
 ints(z.shape[1],z.shape[0]);z.astype('f').tofile(f)
 ints(len(meta['roads']))
 for w,ps in meta['roads']:
  ints(len(ps));np.array([w],'f').tofile(f);np.array(ps,'f').tofile(f)
 solids=[(x,y,.29*s)for x,y,s,*_ in meta['trees']]+meta['hits']
 ints(len(solids));np.array(solids,'f').tofile(f)
 walls=[(*p,*q,h) for name,h,poly in meta['buildings']for p,q in zip(poly,poly[1:]+poly[:1]) if h>1]
 walls.extend([(x,133.25,x,133.75,18) for x in (-.3,2.5)])
 ints(len(walls));np.array(walls,'f').tofile(f)
 f.close()
 print('contacts',len(solids),len(walls))
