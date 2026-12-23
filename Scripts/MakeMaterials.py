"""Author the original matte-painted surfaces, glass, lantern and tidal water."""
import unreal as u
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
store=u.EditorAssetLibrary
def material(name,unlit=False):
    path='/Game/Materials/'+name
    if store.does_asset_exist(path):
        m=store.load_asset(path);edit.delete_all_material_expressions(m)
    else:m=tools.create_asset(name,'/Game/Materials',u.Material,u.MaterialFactoryNew())
    m.set_editor_property('two_sided',False)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT if unlit else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    return m
def node(cls,x,y,**kw):
    n=edit.create_material_expression(m,cls,x,y)
    for k,v in kw.items():n.set_editor_property(k,v)
    return n
def val(x,y,name,value):
    return node(u.MaterialExpressionScalarParameter,x,y,parameter_name=name,default_value=value)
def link(a,b,to='',out=''):
    assert edit.connect_material_expressions(a,out,b,to),(a,b,to,out)
def result(a,prop):
    assert edit.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+prop)),prop
def custom(x,y,description,names,code):
    ins=[]
    for name in names:
        i=u.CustomInput();i.set_editor_property('input_name',name);ins.append(i)
    return node(u.MaterialExpressionCustom,x,y,inputs=ins,description=description,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code=code)
def save():
    edit.layout_material_expressions(m);edit.recompile_material(m)
    assert store.save_loaded_asset(m,False)
    u.log('TIDE_MAT OK '+m.get_name())
for name in ['M_Clay','M_Lantern','M_Silhouette']:
    m=material(name,name!='M_Clay')
    color=node(u.MaterialExpressionVertexColor,-1300,0)
    surface=color
    if name=='M_Clay':
        pos=node(u.MaterialExpressionWorldPosition,-1300,200)
        surface=custom(-900,0,'Hand-painted plaster, wood and leaf pigment',['Pigment','Pos'],"""
float3 p=Pos*.01;
float broad=sin(p.x*2.31+p.z*.83)*sin(p.y*1.77-p.z*1.13)+.42*sin(dot(p,float3(.7,1.3,2.7)));
float fine=sin(dot(Pos,float3(.071,.053,.091)))*sin(dot(Pos,float3(-.039,.087,.047)));
float wood=saturate((Pigment.r-Pigment.g)*7)*saturate((Pigment.g-Pigment.b)*8)*saturate(1.2-Pigment.r);
float rings=sin(p.x*39.+sin(p.z*1.9+p.y*7.)*1.2);
float value=1.+broad*.029+fine*.012+wood*rings*.023;
return saturate(Pigment.rgb*value);
""")
        link(color,surface,'Pigment');link(pos,surface,'Pos');result(surface,'BASE_COLOR')
        result(val(-500,200,'Roughness',.92),'ROUGHNESS')
        result(val(-500,400,'Specular',.075),'SPECULAR')
        sway=custom(-800,650,'Coastal breeze through leaves',['Pigment','Pos','Clock','Wind'],"""
float green=saturate((Pigment.g-max(Pigment.r,Pigment.b)*1.04)*9.);
float high=smoothstep(130.,270.,Pos.z);
float phase=Pos.x*.0024+Pos.y*.0017;
float wave=sin(phase+Clock*1.29)+.36*sin(phase*2.13-Clock*1.73);
return float3(wave, sin(phase*.7+Clock*.97)*.32, .12*sin(phase*1.4+Clock))*green*high*Wind*3.7;
""")
        link(color,sway,'Pigment');link(pos,sway,'Pos')
        link(node(u.MaterialExpressionTime,-1300,700),sway,'Clock')
        link(val(-1300,900,'Wind',.7),sway,'Wind');result(sway,'WORLD_POSITION_OFFSET')
    if name=='M_Silhouette':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property('two_sided',True)
        result(val(-600,220,'Opacity',.42),'OPACITY')
    mul=node(u.MaterialExpressionMultiply,-300,0)
    link(surface,mul,'A')
    link(val(-600,-260,'Ambient',.09 if name=='M_Clay' else 1.3),mul,'B')
    result(mul,'EMISSIVE_COLOR');save()
m=material('M_Lagoon',True)
ocean=custom(-400,0,'Slow tidal ribbons, sheltered lagoon and open water',['Tint','Pos','Clock','Depth','Sun'],"""
float2 p=Pos.xy*.0016;
float t=Clock*.21;
float d=Depth.x;
float swell=sin(p.x*.81+p.y*1.31+t)+.36*sin(p.x*1.51-p.y*.42-t*.73);
float ripple=sin(p.x*8.4+p.y*3.1+swell*.52+t*3.4);
float ribbon=smoothstep(.95,.998,ripple)*smoothstep(.1,.84,sin(p.y*4.2-p.x*.4+t*.7+swell));
float shore=abs(d-.19-sin(t*2.1)*.045-swell*.023);
float foam=(1.-smoothstep(.018,.095,shore))*.54;
float wash=(1.-smoothstep(.01,.12,d))*.13;
float glimmer=smoothstep(.988,1.,sin(p.x*13.7+p.y*5.1+t*3.8))*smoothstep(.64,.98,sin(p.y*17.1-p.x*6.3+swell+t*2.3))*.12;
float3 blue=Tint.rgb*(.986+swell*.018+ripple*.009);
return lerp(blue,float3(.72,.91,.84),saturate(foam+wash+ribbon*.13+glimmer))*Sun;
""")
for n,s in zip([node(u.MaterialExpressionVertexColor,-1400,0),node(u.MaterialExpressionWorldPosition,-1400,200),node(u.MaterialExpressionTime,-1400,400),node(u.MaterialExpressionTextureCoordinate,-1400,600),val(-1400,800,'Sun',1.)],['Tint','Pos','Clock','Depth','Sun']):link(n,ocean,s)
result(ocean,'EMISSIVE_COLOR');save()
u.log('TIDE_MAT FINISHED')
