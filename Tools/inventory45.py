import bpy,json,collections,pathlib
out={}
for c in bpy.data.collections:
 items=[o for o in c.objects if o.type=='MESH' and not o.hide_render]
 data=collections.Counter(o.data.name for o in items)
 if not data:continue
 count=sum(len(o.data.polygons) for o in items)
 which=sorted(items,key=lambda o:-len(o.data.polygons))
 out[c.name]=[c.hide_render,len(data),len(items),count,[(o.name,len(o.data.polygons),o.data.name,[a.name for a in o.data.materials][:8]) for o in which[:4]],dict(collections.Counter(a.name for o in items for a in o.data.materials if a))]
 print(c.name,c.hide_render,len(data),len(items),count,which[0].name,len(which[0].data.polygons))
pathlib.Path('QA/campus_inventory.json').write_text(json.dumps(out,ensure_ascii=False,indent=2),encoding='utf8')
