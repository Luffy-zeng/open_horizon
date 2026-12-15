import unreal as u, os, pathlib,json
root=pathlib.Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assets=root.parent/'map'/'Campus_Heritage'/'assets'
at=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
el=u.MaterialEditingLibrary
out='/Game/Art'
def imp(src,name):
 p=out+'/'+name
 if not lib.does_asset_exist(p):
  task=u.AssetImportTask()
  for k,v in dict(filename=str(src),destination_path=out,destination_name=name,automated=True,replace_existing=True,save=True).items():task.set_editor_property(k,v)
  at.import_asset_tasks([task])
  if not lib.does_asset_exist(p):
   orig=out+'/'+src.stem
   if lib.does_asset_exist(orig):lib.rename_asset(orig,p)
 return lib.load_asset(p)
def mat(name,lit=True,alpha=False,glass=False,sky=False):
 global m,n
 n=0
 m=lib.load_asset(out+'/'+name) if lib.does_asset_exist(out+'/'+name) else at.create_asset(name,out,u.Material,u.MaterialFactoryNew())
 el.delete_all_material_expressions(m)
 m.set_editor_property('two_sided',True)
 if alpha:m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
 if glass:m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
 if not lit:m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 if sky:m.set_editor_property('is_sky',True)
def node(cls,**kwargs):
 global n
 n+=1
 x=el.create_material_expression(m,getattr(u,'MaterialExpression'+cls),-1350+((n-1)//5)*250,((n-1)%5)*280)
 for a,b in kwargs.items():x.set_editor_property(a,b)
 return x
def wire(a,b,j='',k=''):
 if not el.connect_material_expressions(a,k,b,j):raise RuntimeError((a,b,j,k))
def prop(a,b,k=''):
 if not el.connect_material_property(a,k,getattr(u.MaterialProperty,'MP_'+b)):raise RuntimeError((a,b))
def expr(code,typ='3',**inputs):
 args=[]
 for k in inputs:
  a=u.CustomInput();a.set_editor_property('input_name',k);args.append(a)
 q=node('Custom',code=code,inputs=args,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+typ))
 for k,v in inputs.items():wire(v,q,k)
 return q
def finish():
 el.layout_material_expressions(m);el.recompile_material(m);lib.save_loaded_asset(m,False)
 u.log('SOUTH ART '+m.get_path_name())
def scalar(k,v=0.0):return node('ScalarParameter',parameter_name=k,default_value=float(v))
def vec(k):return node('VectorParameter',parameter_name=k,default_value=u.LinearColor(1,1,1,1))
def uv(i=0):return node('TextureCoordinate',coordinate_index=i)
sky=imp(next(assets.glob('*.hdr')),'Clouds')
u.log('SOUTH CUBE '+str(sky))
maps=['tarmac.jpg','concrete_pavement_02_Diffuse.jpg','brick_pavement_02_Diffuse.jpg','grass.jpg','earth.jpg','brown_mud_leaves_01_Diffuse.jpg','grey_plaster_02_Diffuse.jpg','red_bricks_04_Diffuse.jpg','red_brick_03_Diffuse.jpg','red_brick_Diffuse.jpg','grey_roof_tiles_02_Diffuse.jpg','sash.png','panel.png','newglass.png','bark_brown_02_Diffuse.jpg','crown0.png','crown1.png','crown2.png','island_tree_010.png','island_tree_011.png','fern_020.png','grass_bermuda_010.png','shrub_010.png','shrub_040.png']
maps+=['japanese_camphor_bark_Diffuse.jpg','island_tree_020.png','island_tree_021.png','forest_leaves_03_Diffuse.jpg','mossy_brick_floor_Diffuse.jpg','worn_mossy_plasterwall_Diffuse.jpg','palm_Diffuse.jpg','maxim.png','north.png','south.png','exam.png','pedestal.png']
for i,file in enumerate(['side-1','side1','deck','nose','tail']):
 t=imp(root.parent/'source'/(file+'.png'),'Race%d'%i)
 if hasattr(u.TexturePowerOfTwoSetting,'STRETCH_TO_POWER_OF_TWO'):
  t.set_editor_property('power_of_two_mode',u.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
 lib.save_loaded_asset(t,False)
for i,f in enumerate(maps,1):
 if (assets/f).is_file():imp(assets/f,'T%02d'%i)
 else:u.log_warning('MISSING '+f)
for i,f in enumerate(maps,1):
 p=assets/('asphNormal.jpg' if i==1 else 'grass_bermuda_01_nor_gl.jpg' if i==4 else f.replace('_Diffuse.jpg','_nor_gl.jpg'))
 if p.is_file() and p.name!=f:
  t=imp(p,'N%02d'%i)
  t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
  t.set_editor_property('srgb',False)
  if i!=1:t.set_editor_property('flip_green_channel',True)
  lib.save_loaded_asset(t,False)
def env():
 q=node('TextureSample',texture=sky);wire(node('ReflectionVectorWS'),q,'UVs');return q
for i in range(18):imp(assets/('SYSU%d.png'%i),'T%02d'%(i+38))
for i,src in enumerate(['sysu','star'],58):
 flag=imp(root/'QA'/(src+'45.png'),'T%02d'%i)
 flag.set_editor_property('power_of_two_mode',u.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
 flag.set_editor_property('lod_bias',0)
 lib.save_loaded_asset(flag,False)
mat('Silk45')
cloth=node('TextureSampleParameter2D',texture=lib.load_asset(out+'/T58'),parameter_name='Albedo')
prop(cloth,'BASE_COLOR');prop(scalar('Rough',.67),'ROUGHNESS')
prop(expr('return C*.18;',C=cloth),'EMISSIVE_COLOR')
finish()
mat('Heritage45')
grain=node('TextureSample',texture=lib.load_asset(out+'/T02'))
wire(expr('return float2(P.x+.39*P.z,P.y+.87*P.z)*.0058;','2',P=node('WorldPosition')),grain,'UVs')
detail=expr("""float3 albedo=pow(saturate(V),2.2);
float f=dot(G,float3(.26,.63,.11));
float g=sin(P.x*.105+sin(P.z*.22))*sin(P.y*.074-P.z*.063);
float patina=(.72+f*.59+.065*g);
return albedo*lerp(.84+f*.30,patina*float3(.86,1.04,1.03),B);""",V=node('VertexColor'),G=grain,P=node('WorldPosition'),B=scalar('Bronze'))
prop(detail,'BASE_COLOR')
prop(scalar('Metal',.02),'METALLIC')
prop(expr('return saturate(R+.13*(C.r-.5));','1',R=scalar('Rough',.72),C=grain),'ROUGHNESS')
prop(expr('float fres=pow(1.-saturate(dot(N,V)),3.);return C*(.115+F*.09)+min(E,2.4)*S*(.33+.67*fres);',C=detail,E=env(),N=node('PixelNormalWS'),V=node('CameraVectorWS'),S=scalar('Sheen'),F=scalar('Foliage')),'EMISSIVE_COLOR')
finish()
mat('Lawn')
grass=expr('return pow(V,2.2)*float3(.72,.87,.61)+float3(.025,.045,.014);',V=node('VertexColor'))
prop(grass,'BASE_COLOR')
prop(expr('return float3(0,0,S);',S=node('TwoSidedSign')),'NORMAL')
prop(scalar('Rough',.98),'ROUGHNESS')
prop(scalar('Spec',.025),'SPECULAR')
prop(expr('return G*.14;',G=grass),'EMISSIVE_COLOR')
prop(expr('float k=saturate((distance(P,C)-1450.)/1250.);return float3(sin(T*1.28+P.x*.027+P.y*.019)*.77,0,-26.*k*k);',P=node('WorldPosition'),C=node('CameraPositionWS'),T=node('Time')),'WORLD_POSITION_OFFSET')
finish()
mat('Firmament',False,sky=True)
q=node('TextureSample',texture=sky);wire(expr('return -V;',V=node('CameraVectorWS')),q,'UVs')
prop(expr('return lerp(min(10.0,C*2.2), (.26+dot(C,float3(.24,.57,.19))*.29)*float3(.64,.72,.84), W);',C=q,W=scalar('Cloud')),'EMISSIVE_COLOR')
finish()
for mode in range(4):
 mat(['Village','Leaf','Paving','Brick'][mode],alpha=mode==1)
 v=node('VertexColor');wet=scalar('Wet')
 if mode:
  q=node('TextureSampleParameter2D',texture=lib.load_asset(out+('/T16' if mode==1 else '/T01')),parameter_name='Albedo')
  if mode==1:prop(q,'OPACITY_MASK','A')
  base=expr('return pow(saturate(V),2.2)*C*'+['','1.13','(1.0-W*.5)','1.05'][mode]+';',C=q,V=v,W=wet)
 else:base=expr('return pow(saturate(V),2.2);',V=v)
 if mode in (2,3):
  normal=node('TextureSampleParameter2D',texture=lib.load_asset(out+'/N02'),parameter_name='Bump',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
  strength=scalar('Relief',0)
  prop(expr('return normalize(lerp(float3(0,0,1),N,B*(1-.38*W)));',N=normal,B=strength,W=wet),'NORMAL')
  detail=scalar('Meadow')
  # Sample a second, larger layer in world space. Mask the high-frequency detail at long distances.
  coarse=node('TextureSample',texture=lib.load_asset(out+'/T04'))
  wire(expr('return P.xy*.00069;','2',P=node('WorldPosition')),coarse,'UVs')
  base=expr('float g=saturate(dot(M,float3(.28,.62,.10)));return C*lerp(.92+g*.14,float3(.69,.96,.58)*(.62+g*1.09),G);',C=base,M=coarse,G=detail)
 prop(base,'BASE_COLOR')
 if mode==0:
  prop(expr('return C*.096;',C=base),'EMISSIVE_COLOR')
 if mode==3:
  prop(expr('return lerp(.37,.012,G);','1',G=detail),'SPECULAR')
  prop(expr('return min(E,2.)*.21*G+C*(.10+.08*L);',G=scalar('Window'),E=env(),C=base,L=detail),'EMISSIVE_COLOR')
 if mode==1:
  prop(expr('return C*.21;',C=base),'EMISSIVE_COLOR')
  prop(expr('float k=sin(P.x*.005+P.y*.002+T*1.2)+.49*cos(P.x*.014+T*2.31);return float3(k*1.95,k*.53,.25*k)*saturate(P.z*.017);',P=node('WorldPosition'),T=node('Time')),'WORLD_POSITION_OFFSET')
 if mode==2:
  prop(expr('return lerp(.76,.085+abs(C.r-C.g)*1.22,W);','1',W=wet,C=base),'ROUGHNESS')
  prop(expr('return C*.085+min(2.,E)*(.009+.14*W)*pow(1-saturate(dot(N,V)),3);',C=base,W=wet,E=env(),N=node('PixelNormalWS'),V=node('CameraVectorWS')),'EMISSIVE_COLOR')
 else:prop(scalar('Rough',.78),'ROUGHNESS')
 finish()
mat('Coach')
col=node('VertexColor');attrs=uv(1);paint=vec('Tint');style=scalar('Wrap')
stock=node('TextureSampleParameter2D',texture=lib.load_asset(out+'/Race0'),parameter_name='RaceArt')
wire(uv(2),stock,'UVs')
base=expr("""float2 p=Coord;
float3 c=pow(saturate(V),2.2);
if (A.x>1.5) {
 if(S>2.5)return Race;
 c=Tint;
 float t=abs(p.y);
 if(S>0.5&&S<1.5){
 if(t<.287 && t>.032 || abs(t-.335)<.012)c=float3(.86,.89,.91);
 if(t>.85 && p.x<.9 && p.x>-.7)c=float3(.014,.02,.034);
 } else if(S>=1.5){
 float k=frac((p.x-.84*t)*.68+.22);
 float r=step(.69,k)+step(.06,k)*step(k,.105);
 c=lerp(c, float3(.008,.018,.033),smoothstep(.43,.46,t+.15*p.x)*.93);
 c=lerp(c, float3(.47,1,.023),saturate(r)*step(.34,t));
 if(t<.30 && abs(p.x-.9)<.33)c=float3(.018,.021,.029);
 }
}
return c;""",V=col,Coord=uv(),A=attrs,Tint=paint,S=style,Race=stock)
prop(base,'BASE_COLOR');prop(expr('return A.y;','1',A=attrs),'ROUGHNESS');prop(expr('return A.x>1.5?.53:A.x;','1',A=attrs),'METALLIC')
prop(expr('float f=pow(1-saturate(dot(N,V)),3);return C*L*(1+B*4)+min(4,E)*(.045+.25*f)*pow(1-A.y,3);',E=env(),C=base,B=scalar('Brake'),L=scalar('Glow'),N=node('PixelNormalWS'),V=node('CameraVectorWS'),A=attrs),'EMISSIVE_COLOR')
finish()
mat('Glazing',False,glass=True)
prop(expr('return min(E,2.0)*.19+float3(.009,.025,.038);',E=env()),'EMISSIVE_COLOR')
prop(scalar('Opacity',.46),'OPACITY');finish()
mat('Signal',False)
prop(vec('Tint'),'EMISSIVE_COLOR');finish()
mat('Mist',False,glass=True)
prop(vec('Tint'),'EMISSIVE_COLOR');prop(scalar('Opacity',.35),'OPACITY');finish()
u.log('SOUTH ART READY')
