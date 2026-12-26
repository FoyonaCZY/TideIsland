"""Shared pieces for the material scripts: the island mood, noise and drifting cloud shadow.

    import sys, os; sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    import Shade
    haze = Shade.mood(m, 'Haze')          # node that reads one value of MPC_Mood
    n = Shade.block(m, 'What it does', {'P': m.pos(), 'Haze': haze}, 'return T.n3(P*.01).xxx;')

IslandLight.cpp writes MPC_Mood while the clock runs. Any material may read it. Colours are linear and
already include brightness: a lit surface is about pigment * (Key * facing * shadow + ambient).
"""
import unreal as u

PATH = '/Game/Materials/MPC_Mood'
# name: (default, meaning)
VALUES = {
    'KeyDir': ((.5, .5, .7, .7), 'xyz direction towards the sun or moon, w its height (sine)'),
    'Key': ((.95, .85, .65, 1.), 'rgb key light on a white card that faces it, a 1 for sun and 0 for moon'),
    'Top': ((.38, .45, .57, 0.), 'rgb ambient light from above, a night 0..1'),
    'Side': ((.42, .47, .56, 0.), 'rgb ambient light from the horizon, a wetness 0..1'),
    'Under': ((.28, .26, .2, 0.), 'rgb light bounced up from the ground, a water running down the streets 0..1'),
    'Haze': ((.72, .86, .94, .16), 'rgb horizon colour, a haze strength'),
    'Glare': ((1., .9, .7, .3), 'rgb haze towards the key light, a strength'),
    'Zenith': ((.17, .44, .84, 0.), 'rgb top of the sky, a stars 0..1'),
    'Cloud': ((0., 0., .00014, .5), 'xy drift in world units, z scale, w cover 0..1'),
    'CloudShade': ((.5, .55, .66, .5), 'rgb what a cloud shadow leaves of the key light, a strength'),
    'Focus': ((0., 0., 0., 8800.), 'xyz where the camera looks, w how far away it is'),
    'Wind': ((.9, .44, .7, 0.), 'xy direction, z strength (.7 calm day, 2.6 gale), w travel of the gusts'),
    'Sea': ((1., 1., 1., 1.), 'rgb tint of the water at this hour, a sun glitter'),
    'Air': ((0., 0., 0., 0.), 'x ground mist, y heat shimmer, z rain, w minutes since six'),
}

# Small HLSL toolbox. Declared inside every block as T.
TOOLS = """
struct FTide
{
    float h(int3 c){uint n=asuint(c.x)*1973u+asuint(c.y)*9277u+asuint(c.z)*26699u;n=(n<<13u)^n;n=n*(n*n*15731u+789221u)+1376312589u;return float(n&0x00ffffffu)/16777215.;}
    float n2(float2 p){float2 i=floor(p),f=p-i;f=f*f*(3.-2.*f);int2 k=int2(i);
        return lerp(lerp(h(int3(k,0)),h(int3(k+int2(1,0),0)),f.x),lerp(h(int3(k+int2(0,1),0)),h(int3(k+int2(1,1),0)),f.x),f.y);}
    float n3(float3 p){float3 i=floor(p),f=p-i;f=f*f*(3.-2.*f);int3 k=int3(i);
        float a=lerp(lerp(h(k),h(k+int3(1,0,0)),f.x),lerp(h(k+int3(0,1,0)),h(k+int3(1,1,0)),f.x),f.y);
        float b=lerp(lerp(h(k+int3(0,0,1)),h(k+int3(1,0,1)),f.x),lerp(h(k+int3(0,1,1)),h(k+int3(1,1,1)),f.x),f.y);
        return lerp(a,b,f.z);}
    float f2(float2 p){return n2(p)*.55+n2(p*2.03+17.1)*.28+n2(p*4.11-9.7)*.17;}
    // How much of a detail with this world period survives at the current pixel size.
    float see(float period,float pixel){return saturate((period/pixel-2.)*.3);}
    float lum(float3 c){return dot(c,float3(.2126,.7152,.0722));}
    // Drifting cloud shadow at a world position: 0 clear, 1 under a cloud.
    float cloud(float3 at,float4 dir,float4 cl)
    {
        float2 q=(at.xy-dir.xy/max(dir.z,.25)*at.z-cl.xy)*cl.z;
        float d=n2(q)*.62+n2(q*2.31+3.7)*.26+n2(q*5.3-8.1)*.12;
        float edge=.5+(.5-cl.w)*.5;
        return smoothstep(edge-.045,edge+.06,d);
    }
};
FTide T;
"""


def collection():
    """Create or extend MPC_Mood. Existing values keep their ids, so finished materials stay valid."""
    lib = u.EditorAssetLibrary
    if lib.does_asset_exist(PATH):
        c = lib.load_asset(PATH)
    else:
        c = u.AssetToolsHelpers.get_asset_tools().create_asset('MPC_Mood', '/Game/Materials', u.MaterialParameterCollection, u.MaterialParameterCollectionFactoryNew())
    have = list(c.get_editor_property('vector_parameters'))
    names = [str(p.get_editor_property('parameter_name')) for p in have]
    missing = [k for k in VALUES if k not in names]
    if missing:
        for k in missing:
            p = u.CollectionVectorParameter()
            p.set_editor_property('parameter_name', k)
            p.set_editor_property('default_value', u.LinearColor(*VALUES[k][0]))
            have.append(p)
        c.set_editor_property('vector_parameters', have)
        assert lib.save_loaded_asset(c, False)
        u.log('TIDE_MAT mood values added: ' + ', '.join(missing))
    return c


def mood(m, name):
    assert name in VALUES, name
    return m.node('CollectionParameter', collection=collection(), parameter_name=name)


def rgb(m, name):
    """Only the colour of a mood value, as float3."""
    k = m.node('ComponentMask', r=True, g=True, b=True, a=False)
    m.link(mood(m, name), k)
    return k


def moods(m, *names):
    return {n: mood(m, n) for n in names}


def block(m, description, inputs, code, size=3, extra=None):
    """Custom HLSL with the toolbox and optional extra outputs, {'Rough': 1, 'Nrm': 3}."""
    slots = []
    for name in inputs:
        i = u.CustomInput(); i.set_editor_property('input_name', name); slots.append(i)
    outs = []
    for name, n in (extra or {}).items():
        o = u.CustomOutput(); o.set_editor_property('output_name', name)
        o.set_editor_property('output_type', getattr(u.CustomMaterialOutputType, 'CMOT_FLOAT%d' % n)); outs.append(o)
    node = m.node('Custom', inputs=slots, description=description, code=TOOLS + code,
                  output_type=getattr(u.CustomMaterialOutputType, 'CMOT_FLOAT%d' % size))
    if outs: node.set_editor_property('additional_outputs', outs)
    for name, source in inputs.items():
        if isinstance(source, tuple): m.link(source[0], node, name, source[1])
        else: m.link(source, node, name)
    return node


def texture(m, name):
    """Scene texture for post-process materials: 'POST_PROCESS_INPUT0', 'SCENE_DEPTH', 'WORLD_NORMAL', ..."""
    return m.node('SceneTexture', scene_texture_id=getattr(u.SceneTextureId, 'PPI_' + name))
