"""Convert the two existing glTF exports. Keep spinning assemblies rigid about the original hubs."""
import world as w,numpy as np,json,struct,collections
for car,file in enumerate(('../roadster/game/Roadster_InPlace.glb','../M4_GT4_EVO.glb','../roadster/game/Roadster_Race.glb')):
 with open(file,'rb') as reader:
  reader.seek(12);n,_=struct.unpack('<II',reader.read(8));doc=json.loads(reader.read(n));reader.read(8);buf=reader.read()
 def data(k):
  d=doc['accessors'][k];v=doc['bufferViews'][d['bufferView']]
  return np.ndarray((d['count'],{'SCALAR':1,'VEC2':2,'VEC3':3}[d['type']]),{5123:'H',5125:'I',5126:'f',5121:'B'}[d['componentType']],buf,v.get('byteOffset',0)+d.get('byteOffset',0))
 groups=collections.defaultdict(list);pivots={};bbox=[];wheels=['FL','FR','RL','RR']
 def ue(p):return p[..., [2,0,1]]*np.array([1.,-1.,1.])
 def visit(idx,parent=np.zeros(3)):
  node=doc['nodes'][idx];name=node['name']
  if name.startswith('FX_'):return
  xyz=parent+node.get('translation',[0,0,0])
  if 'mesh' in node:
   wheel=next((j+1 for j,l in enumerate(wheels) if '_'+l in name and ('rolling' in name or 'Wheel' in name)),0)
   if wheel:pivots[wheel]=ue(xyz)
   for prim in doc['meshes'][node['mesh']]['primitives']:
    k=prim['material'];m=doc['materials'][k];p=m['pbrMetallicRoughness']
    paint=k in ((0,3,4,8,9) if car==1 else (0,))
    glass=k in ((5,21) if car==1 else (6,8,9))
    lamp=k==(23 if car==1 else 12)
    typ=1 if glass else 2 if lamp else 3 if m.get('emissiveFactor',[0,0,0])[0]>.1 else 0
    pt=ue(data(prim['attributes']['POSITION'])+xyz)
    normal=ue(data(prim['attributes']['NORMAL']))
    bbox.append((pt.min(0),pt.max(0)))
    ii=data(prim['indices']).reshape(-1,3).astype('i')
    tri=pt[ii];area=np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1)
    ii=ii[area>1e-11]
    if not len(ii):continue
    col=np.clip(np.array(p.get('baseColorFactor',[1,1,1,1])[:3])**(1/2.2)*255,0,255)
    r=.167 if paint else max(.08,min(.91,p.get('roughnessFactor',.58)))
    local=pt-pivots.get(wheel,0)
    v=w.verts(local[:,[1,0,2]],normal[:,[1,0,2]],pt[:,:2],col,(2 if paint else p.get('metallicFactor',.12),r))
    v[:,7]=pt[:,1]
    if car==1 and paint:
     typ=4+p['baseColorTexture']['index']
     v[:,6:8]=data(prim['attributes']['TEXCOORD_0'])
     assert np.isfinite(v[:,6:8]).all() and wheel==0
    groups[wheel,typ].append((v,ii))
  for i in node.get('children',[]):visit(i,xyz)
 for i in doc['scenes'][0]['nodes']:visit(i)
 mn=np.min(bbox,axis=(0,1));mx=np.max(bbox,axis=(0,1))
 print(file,mn,mx,'size',mx-mn,'pivots',pivots)
 assert len(pivots)==4 and 4.4<mx[0]-mn[0]<5.2 and abs(mn[2])<.07
 w.f=(w.D/('Car%d.bin'%car)).open('wb')
 w.ints(len(groups))
 for (wheel,typ),parts in sorted(groups.items()):
  w.ints(wheel);np.array(pivots.get(wheel,[0.,0.,0.]),'f').__mul__(100).tofile(w.f)
  offset=0;indices=[]
  for v,i in parts:indices.append(i+offset);offset+=len(v)
  w.emit(typ,np.concatenate([v for v,i in parts]),np.concatenate(indices))
 print(sum(len(i)for group in groups.values()for v,i in group),'triangles',w.f.tell(),'bytes');w.f.close()

