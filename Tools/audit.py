import bpy,collections,os,mathutils
obs=[o for o in bpy.context.scene.objects if o.type=='MESH' and not o.hide_render]
print(len(obs),len(bpy.data.meshes),len(bpy.data.materials))
with open('QA/campus.tsv','w',encoding='utf8') as f:
 for o in obs:
  box=list(zip(*(o.matrix_world@mathutils.Vector(p) for p in o.bound_box)))
  print(o.users_collection[0].name,o.name,o.data.name,len(o.data.polygons),*[round(v,2) for b in box for v in (min(b),max(b))],','.join(m.name for m in o.data.materials if m),sep='\t',file=f)
for c in bpy.data.collections:
 group=[o for o in c.objects if o.type=='MESH' and not o.hide_render]; unique={o.data for o in group}
 if group: print(c.name,len(group),len(unique),sum(len(o.data.polygons) for o in group),sum(len(m.polygons) for m in unique))
print('heavy',[(m.name,m.users,len(m.polygons)) for m in sorted(bpy.data.meshes,key=lambda x:-len(x.polygons))[:15]])
print('types',collections.Counter(o.type for o in bpy.context.scene.objects))
print('imgs',[(i.name,list(i.size)) for i in bpy.data.images][:70])
