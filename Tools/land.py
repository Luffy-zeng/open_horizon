"""Extract evaluated campus survey in original coordinates. Source is read only."""
import bpy, numpy as np, json, pathlib, collections, math
base=pathlib.Path('QA/Land45')
base.mkdir(exist_ok=True)
import hashlib,subprocess
source=pathlib.Path(bpy.data.filepath)
repo=source.parents[1]
commit='930ad4a9f6a3547b90649f636bbcbf909ff6835b'
def git(*args):return subprocess.check_output(['git','-C',str(repo),*args]).decode().strip()
assert git('rev-parse','sysu-south-v0.45.0-preview^{commit}')==commit
blob=git('rev-parse',commit+':v45/SYSU_South_v45.blend')
sha=hashlib.sha1(('blob %d\0'%source.stat().st_size).encode())
with source.open('rb') as handle:
 for block in iter(lambda:handle.read(4<<20),b''):sha.update(block)
assert sha.hexdigest()==blob
assert not git('diff','--name-only',commit,'--','assets','work/grades.npy')
print('SOURCE',source,commit,blob,flush=True)
graph=bpy.context.evaluated_depsgraph_get()
inventory={c.name:len(c.objects) for c in bpy.data.collections}
print('INVENTORY',str(inventory)[:1800],flush=True)
(base/'version.json').write_text(json.dumps(dict(source=source.name,commit=commit,blob=blob,collections=inventory),ensure_ascii=False,indent=2),encoding='utf8')
manifest=[]
def read(col,k,d,dtype=np.float32):
 data=np.empty(len(col)*d,dtype);col.foreach_get(k,data)
 return data.reshape(-1,d)
for c in bpy.data.collections:
 if not c.name.startswith(('01 ','02 ','04','05','06 ','07R','45 ')) or c.hide_render:continue
 for o in c.objects:
  if o.type!='MESH' or o.hide_render:continue
  m=o.evaluated_get(graph).data if o.modifiers else o.data
  if len(m.polygons)==0 or not len(m.materials):continue
  mat=np.asarray(o.matrix_world,dtype='f')
  v=read(m.vertices,'co',3)@mat[:3,:3].T+mat[:3,3]
  tri=read(m.loop_triangles,'vertices',3,np.int32)
  xyz=v[tri]
  n=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
  size=np.linalg.norm(n,axis=1)
  ids=read(m.loop_triangles,'material_index',1,np.int32).ravel()
  # The V45 master keeps small roof tiles, masonry, flag rope and sculpted detail.
  keep=(size>1.e-11)
  if not keep.any():continue
  n=n[keep]/size[keep,None]
  if c.name[:2]=='45' and m.polygons[0].use_smooth:
   vn=read(m.vertices,'normal',3)@np.linalg.inv(mat[:3,:3])
   vn/=np.maximum(1.e-9,np.linalg.norm(vn,axis=1,keepdims=True))
   n=vn[tri[keep]]
  if m.uv_layers.active:
   loops=read(m.loop_triangles,'loops',3,np.int32)[keep]
   uv=read(m.uv_layers.active.data,'uv',2)[loops]
  else:uv=xyz[keep,:,:2]*.37
  assert np.isfinite(xyz).all() and np.isfinite(uv).all() and np.isfinite(n).all()
  name=str(len(manifest))
  np.savez(base/(name+'.npz'),xyz=xyz[keep],n=n,uv=uv,ids=ids[keep])
  mats=[(a.name,list(a.diffuse_color)[:3]) if a else ('default',[.4]*3) for a in m.materials]
  manifest.append((name,o.name,c.name.split(' ')[0],mats,len(tri),len(n)))
  if len(tri)>100000:print(o.name,len(tri),len(n),flush=True)
 print(c.name,len(manifest),flush=True)
(base/'data.json').write_text(json.dumps(manifest,ensure_ascii=False),encoding='utf8')
print('V45 visible meshes',len(manifest),'triangles',sum(r[4] for r in manifest),sum(r[5] for r in manifest))
assert sum(r[2]=='45' for r in manifest)==63
