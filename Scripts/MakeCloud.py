"""Author the soft translucent mesh-cloud surface."""
import unreal as u
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
store=u.EditorAssetLibrary
path='/Game/Materials/M_Cloud'
if store.does_asset_exist(path):
    m=store.load_asset(path);edit.delete_all_material_expressions(m)
else:m=tools.create_asset('M_Cloud','/Game/Materials',u.Material,u.MaterialFactoryNew())
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('two_sided',False)
def node(cls,x,y,**kw):
    n=edit.create_material_expression(m,cls,x,y)
    for k,v in kw.items():n.set_editor_property(k,v)
    return n
def link(a,b,to='',out=''):assert edit.connect_material_expressions(a,out,b,to),(a,b,to)
def result(a,p):assert edit.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+p))
vertex=node(u.MaterialExpressionVertexColor,-700,0)
ambient=node(u.MaterialExpressionScalarParameter,-700,200,parameter_name='Ambient',default_value=1.)
light=node(u.MaterialExpressionMultiply,-400,0);link(vertex,light,'A');link(ambient,light,'B');result(light,'EMISSIVE_COLOR')
inputs=[]
for name in ['Normal','Eye','Amount']:
    i=u.CustomInput();i.set_editor_property('input_name',name);inputs.append(i)
edge=node(u.MaterialExpressionCustom,-300,400,inputs=inputs,description='Soft cloud silhouette',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
 code='float f=saturate(dot(normalize(Normal),normalize(Eye)));return (smoothstep(.04,.67,f)*Amount).xxx;')
link(node(u.MaterialExpressionPixelNormalWS,-800,400),edge,'Normal')
link(node(u.MaterialExpressionCameraVectorWS,-800,600),edge,'Eye')
link(node(u.MaterialExpressionScalarParameter,-800,800,parameter_name='Opacity',default_value=.17),edge,'Amount')
result(edge,'OPACITY')
edit.layout_material_expressions(m);edit.recompile_material(m)
assert store.save_loaded_asset(m,False)
u.log('TIDE_MAT OK M_Cloud')

