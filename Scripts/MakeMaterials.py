"""Create the original clay, lamp and shallow water shaders. Editor only."""
import unreal as u
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
store = u.EditorAssetLibrary
def material(name, unlit=False):
    path = '/Game/Materials/' + name
    if store.does_asset_exist(path):
        m = store.load_asset(path)
        edit.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(name, '/Game/Materials', u.Material, u.MaterialFactoryNew())
    m.set_editor_property('two_sided',False)
    m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT if unlit else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    return m
def node(cls,x,y,**kwargs):
    n=edit.create_material_expression(m,cls,x,y)
    for k,v in kwargs.items(): n.set_editor_property(k,v)
    return n
def val(x,y,name,value):
    return node(u.MaterialExpressionScalarParameter,x,y,parameter_name=name,default_value=value)
def link(src,dst,to='',out=''):
    assert edit.connect_material_expressions(src,out,dst,to),(src,dst,to,out)
def result(src,prop):
    assert edit.connect_material_property(src,'',getattr(u.MaterialProperty,'MP_'+prop)),prop
def save():
    edit.layout_material_expressions(m)
    edit.recompile_material(m)
    assert store.save_loaded_asset(m, False)
    u.log('TIDE_MAT OK '+m.get_name())
for name in ['M_Clay','M_Lantern','M_Silhouette']:
    m=material(name,name!='M_Clay')
    c=node(u.MaterialExpressionVertexColor,-1100,0)
    if name=='M_Clay':
        result(c,'BASE_COLOR')
        result(val(-600,220,'Roughness',0.89),'ROUGHNESS')
        result(val(-600,400,'Specular',0.09),'SPECULAR')
    if name=='M_Silhouette':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property('two_sided',True)
        result(val(-600,220,'Opacity',0.52),'OPACITY')
    mul=node(u.MaterialExpressionMultiply,-400,0)
    link(c,mul,'A')
    link(val(-600,-300,'Ambient',0.35 if name=='M_Clay' else 1.3),mul,'B')
    result(mul,'EMISSIVE_COLOR')
    save()
m=material('M_Lagoon',True)
inputs=[]
for s in ('Tint','Pos','Clock','Depth','Sun'):
    inp=u.CustomInput()
    inp.set_editor_property('input_name',s)
    inputs.append(inp)
ocean=node(u.MaterialExpressionCustom,-400,0,inputs=inputs,description='Tide Island • wind ripples',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
    code="""
float2 p = Pos.xy * 0.004;
float t = Clock * 0.85;
float d = Depth.x;
float g = sin(p.x*0.43+p.y*0.86+t*0.52)+0.45*sin(p.y*2.13+p.x*0.71-t*0.66);
float wave = sin(p.x*4.35+g*1.18+t*1.47) + 0.52*sin(p.x*3.41-p.y*1.9+g-t);
float bands = smoothstep(1.36,1.50,wave)*smoothstep(-0.1,0.77,sin(p.y*4.2-p.x+t+g));
float edge = 1.0 - smoothstep(0.02,0.19,abs(d-0.33+g*0.10+sin(t*1.3)*0.085));
float foam = edge*0.48+0.44*(1.0-smoothstep(0.04,0.18,d+0.085*g));
float caustic = smoothstep(1.82,1.99,sin(p.y*4.4+g+t)+sin(p.x*3.8-g+t*0.6));
float3 blue = Tint.rgb*(0.985 + wave*0.023 + g*0.027);
return (lerp(blue,float3(0.78,0.98,0.94),saturate(foam+bands*0.79+caustic*0.09)))*Sun;
""")
for n,s in zip([node(u.MaterialExpressionVertexColor,-1400,0),node(u.MaterialExpressionWorldPosition,-1400,200),node(u.MaterialExpressionTime,-1400,400),node(u.MaterialExpressionTextureCoordinate,-1400,600),val(-1400,800,'Sun',1.0)],['Tint','Pos','Clock','Depth','Sun']):
    link(n,ocean,s)
result(ocean,'EMISSIVE_COLOR')
save()
u.log('TIDE_MAT FINISHED')
