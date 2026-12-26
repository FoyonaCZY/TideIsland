"""M_Crowd: people. The surfaces of M_Clay on figures that are bent in the vertex shader.

One texture row per person: 32 bones of three texels each (a 3x4 matrix straight into the world), then ten paints at column 96.
Rows 0-511 and 512-1023 take turns, so the shader also knows the frame before and moving people stay sharp.
Vertex contract (see IslandCrowd.cpp):
  Color.rgb  ink, half as bright for painted slots.  Color.a  baked occlusion
  UV0.x  ESurf + 32 * paint slot     UV0.y  how much the wind moves it
  UV1.x  bone A + 32 * bone B        UV1.y  bone C        UV2  weights of A and B
Instance data 0: the row. Row 0 is empty, so everything that points there is invisible.
The bones hold world positions, so the weights that are used must add up to one: a missing .002 pulls a vertex 16 cm at the shore.
"""
import os, sys
_scripts = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.append(_scripts); sys.path.append(os.path.join(_scripts, 'Materials'))
import Shade
import clay

SKIN = """
int y=int(Row+.5)+int(Half+.5)*512;
int a=int(fmod(UVb.x+.5,32.)),b=int((UVb.x+.5)/32.),d=int(UVb.y+.5);
float wa=UVc.x,wb=UVc.y,wd=saturate(1.-wa-wb);
if(wb<=.002){wa+=wb;wb=0.;}
if(wd<=.002){wa+=wd;wd=0.;}
float4 r0=Bones.Load(int3(a*3,y,0))*wa,r1=Bones.Load(int3(a*3+1,y,0))*wa,r2=Bones.Load(int3(a*3+2,y,0))*wa;
[branch] if(wb>.002){r0+=Bones.Load(int3(b*3,y,0))*wb;r1+=Bones.Load(int3(b*3+1,y,0))*wb;r2+=Bones.Load(int3(b*3+2,y,0))*wb;}
[branch] if(wd>.002){r0+=Bones.Load(int3(d*3,y,0))*wd;r1+=Bones.Load(int3(d*3+1,y,0))*wd;r2+=Bones.Load(int3(d*3+2,y,0))*wd;}
"""
MOVE = SKIN + """
float4 p=float4(Local,1.);
float3 q=float3(dot(r0,p),dot(r1,p),dot(r2,p));
float phase=q.x*.0024+q.y*.0017;
float wave=sin(phase*9.+Clock*3.1)+.36*sin(phase*21.-Clock*4.7);
q+=float3(wave,sin(phase*7.+Clock*2.3)*.4,.16*sin(phase*14.+Clock*3.7))*UV.y*Wind*1.9;
return q-At;
"""
COAT = SKIN + """
Nrm=normalize(float3(dot(r0.xyz,Normal),dot(r1.xyz,Normal),dot(r2.xyz,Normal))+float3(0,0,1e-6));
int slot=int((UV.x+.5)/32.);
float3 k=Ink.rgb;
[branch] if(slot>0)k*=2.*Bones.Load(int3(96+slot,y,0)).rgb;
return k;
"""


def surface():
    """The clay shader, with patterns that stick to the body instead of the world."""
    text = clay.SURFACE
    for old, new in (
            ('int S=int(UV.x+.5);', 'int S=int(fmod(UV.x+.5,32.));'),
            ('float2 g=float2(dot(P,t),dot(P,b));', 'float3 rn=abs(cross(dX,dY));float2 g=rn.z>max(rn.x,rn.y)?P.xy:rn.y>rn.x?P.xz:P.yz;'),
            ('float2(atan2(n.y,n.x)*22.,P.z*.06)', 'float2(atan2(P.y,P.x+2.)*22.,P.z*.06)')):
        assert old in text, old
        text = text.replace(old, new)
    return text


def build(new):
    m = new('M_Crowd', tangent_space_normal=False)
    uv, clock = m.uv(), m.time()
    common = {
        'Bones': m.node('TextureObjectParameter', parameter_name='Bones', texture=u.EditorAssetLibrary.load_asset('/Engine/EngineResources/DefaultTexture')),
        'Row': m.node('PerInstanceCustomData', data_index=0, const_default_value=0.), 'UV': uv, 'UVb': m.uv(1), 'UVc': m.uv(2)}
    local, wind = m.node('PreSkinnedPosition'), m.scalar('Wind', .7)
    at = m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    now, before = m.scalar('Half', 0.), m.scalar('Before', 1.)
    bend = lambda half: m.custom('Bones move the skin', dict(common, Half=half, Local=local, At=at, Clock=clock, Wind=wind), MOVE)
    turn = m.node('PreviousFrameSwitch')
    m.link(bend(now), turn, 'Current Frame'); m.link(bend(before), turn, 'Previous Frame')
    m.out('WORLD_POSITION_OFFSET', turn)

    coat = Shade.block(m, 'Paint of the slot, normal of the bent skin', dict(common, Half=now, Normal=m.node('PreSkinnedNormal'), Ink=m.color()), COAT, 3, {'Nrm': 3})

    def ride(source, pin=''):
        n = m.node('VertexInterpolator'); m.link(source, n, '', pin); return n
    moods = Shade.moods(m, 'Key', 'KeyDir', 'Top', 'Under', 'Haze', 'Zenith', 'Cloud', 'Air')
    moods['Side'] = m.custom('People dry faster than streets', {'Side': Shade.mood(m, 'Side')}, 'return float4(Side.rgb,Side.a*.4);', 4)
    look = Shade.block(m, 'What the surface is made of', dict(moods, **{
        'Pig': ride(coat, 'return'), 'Ao': (m.color(), 'A'), 'P': ride(local), 'UV': uv, 'N': ride(coat, 'Nrm'),
        'Tan': m.node('Constant3Vector', constant=u.LinearColor(1, 0, 0)), 'Eye': m.node('CameraVectorWS'), 'Grit': m.node('Constant', r=0.),
        'Power': m.node('Constant', r=1.), 'Clock': clock}),  # phones run on batteries, also in a blackout
        surface(), 3, {'Rough': 1, 'Metal': 1, 'Spec': 1, 'Open': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('METALLIC', look, 'Metal')
    m.out('SPECULAR', look, 'Spec')
    m.out('AMBIENT_OCCLUSION', look, 'Open')
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.save()
