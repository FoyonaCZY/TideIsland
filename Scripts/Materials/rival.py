"""M_Rival: 金沙湾, the resort across the water. The surfaces of M_Clay with four differences. M_RivalWash: foam behind its boats.

  Glow   UV0.y holds a programme (whole number) and a place in it (fraction): steady, swell, rainbow, chase, screen, wink.
         Tens above that number the screens, so that no two of them show the same picture. On a screen Color.r is the height.
  Glass  UV0.y counts the rooms along a facade. The hotels are round, twisted and bent, a grid on the world would tear there.
  Veil   mixes everything towards the haze, for the part of the air that the lens does not add.
  Lights go on earlier and stay on until morning. It is that kind of place.
Vertex contract otherwise as in M_Clay. Everything about where things stand is in IslandRivalArt.cpp.
"""
import os, sys
_scripts = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.append(_scripts); sys.path.append(os.path.join(_scripts, 'Materials'))
import Shade
import clay, water

GLOW = """
{
    float which=floor(UV.y/10.),at=frac(UV.y),go=1.;int play=int(fmod(UV.y,10.));float3 k=c;
    if(play==1)go=.66+.34*sin(Clock*1.25-at*12.57);
    else if(play==2){float3 h=.5+.5*cos(6.28318*(at-Clock*.055+float3(0.,.33,.67)));k=lerp(h*h*1.08+.03,c,.12);}
    else if(play==3){float run=frac(at-Clock*.42);go=.34+1.15*run*run*run;}
    else if(play==5)go=.25+1.1*smoothstep(.10,.18,abs(frac(Clock*.42+at)-.5));
    [branch] if(play==4)
    {
        // Pictures without a word: the sun over the waves, turning rays, dancing bars, bubbles.
        float v=Pig.r,reel=Clock/5.2+which*.37,cut=floor(reel);int show=int(fmod(cut+which*3.,4.));
        float hue=T.h(int3(int(cut),int(which),3));
        float3 p0=hue<.25?float3(1.,.20,.14):hue<.5?float3(.05,.28,1.):hue<.75?float3(1.,.16,.45):float3(.01,.50,.46),p1=hue<.25?float3(1.,.66,.10):hue<.5?float3(.55,.88,1.):hue<.75?float3(.36,.14,.90):float3(1.,.82,.22);
        float2 q=float2((at-.5)*1.8,v-.5);
        if(show==0)
        {
            k=lerp(float3(1.,.42,.22),float3(.95,.16,.42),v);
            float halo=length(q-float2(0,.06));k=lerp(k,float3(1.,.62,.12),smoothstep(.44,.42,halo)*.45);k=lerp(k,float3(1.,.86,.30),smoothstep(.27,.255,halo));
            k=lerp(k,float3(.05,.60,.80),smoothstep(.012,-.012,v-.40-.045*sin(q.x*13.+Clock*1.9)));
            k=lerp(k,float3(.02,.28,.70),smoothstep(.012,-.012,v-.25-.045*sin(q.x*13.+2.2-Clock*1.5)));
        }
        else if(show==1){float a=atan2(q.y,q.x);k=lerp(p0,p1,smoothstep(-.12,.12,sin(a*7.+Clock*1.3)));k=lerp(k,float3(1.,1.,1.),smoothstep(.17,.155,length(q)+.02*sin(Clock*6.)));}
        else if(show==2){float n=floor(at*13.),h0=.16+.36*(1.+sin(Clock*(2.6+fmod(n*3.,5.)*.55)+n*1.7));k=lerp(p0*.10+.01,lerp(p1,p0+.15,v),step(v,h0)*step(.16,frac(at*13.)));}
        else {float2 b0=float2(at*8.,v*4.4-Clock*.55);float id=T.h(int3(int2(floor(b0)),9));k=lerp(p0*.8,p1*1.1+.12,smoothstep(.40*id+.05,.40*id+.02,length(frac(b0)-.5)));}
        k*=smoothstep(0.,.05,frac(reel))*smoothstep(1.,.97,frac(reel));
        Lit=(k*lerp(.80,1.35,night)+k*k*night*.35)*Power;c=.01;Rough=.2;
    }
    else {Lit=(k*lerp(.42,1.75,night)+k*k*night*.45)*Power*go;c=k*.5;Rough=.4;}
}
"""


def surface():
    text = clay.SURFACE
    old = 'Lit=(c*lerp(.45,1.75,night)+c*c*night*.35)*Power;c*=.5;Rough=.4;'
    for a, b in (
            ('{\n    ' + old + '\n}', GLOW.strip()),
            ('if(wall&&UV.y>.5)', 'if(false)'),  # its houses count their rooms in the weight, see below
            ('float3 room=float3(230.,150.,170.);', 'float3 room=float3(300.,300.,300.);'),
            ('float2 q=w/room.xy;int2 k=int2(floor(q));float2 f=q-floor(q);', 'float2 q=UV.y>.001?float2(UV.y,(P.z-96.)/300.):(w-float2(0.,96.))/room.xy;int2 k=int2(floor(q));float2 f=q-floor(q);'),
            ('night-id*.60-.08)*(1.-smoothstep(0.,14.,Air.w-(890.+id2*200.)))', 'night-id*.52+.02)*(1.-smoothstep(0.,14.,Air.w-(1130.+id2*300.)))*step(id3,.93)'),
            ('return saturate(c);', 'Lit=lerp(Lit,Haze.rgb*(1.-.35*night),Veil);Spec*=1.-Veil;return saturate(c)*(1.-Veil);')):
        assert text.count(a) == 1, a
        text = text.replace(a, b)
    return text


def build(new):
    m = new('M_Rival', tangent_space_normal=False)
    pigment, uv, clock = m.color(), m.uv(), m.time()
    pos = m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    look = Shade.block(m, 'What the surface is made of', {
        'Pig': pigment, 'Ao': (pigment, 'A'), 'P': pos, 'UV': uv, 'N': m.node('VertexNormalWS'), 'Tan': m.node('VertexTangentWS'), 'Eye': m.node('CameraVectorWS'), 'Grit': m.scalar('Grit', 1.), 'Power': m.scalar('Power', 1.), 'Veil': m.scalar('Veil', 0.), 'Clock': clock,
        **Shade.moods(m, 'Key', 'KeyDir', 'Top', 'Side', 'Under', 'Haze', 'Zenith', 'Cloud', 'Air')},
        surface(), 3, {'Rough': 1, 'Metal': 1, 'Spec': 1, 'Open': 1, 'Nrm': 3, 'Lit': 3})
    for slot, name in (('BASE_COLOR', 'return'), ('ROUGHNESS', 'Rough'), ('METALLIC', 'Metal'), ('SPECULAR', 'Spec'), ('AMBIENT_OCCLUSION', 'Open'), ('NORMAL', 'Nrm'), ('EMISSIVE_COLOR', 'Lit')):
        m.out(slot, look, name)
    m.out('WORLD_POSITION_OFFSET', m.custom('Sea breeze, not for lights and windows', {'UV': uv, 'Pos': pos, 'Clock': clock, 'Wind': m.scalar('Wind', .9)}, """
float still=abs(UV.x-13.5)<.7?0.:1.;
float phase=Pos.x*.0041+Pos.y*.0033+Pos.z*.002;
float wave=sin(phase+Clock*2.1)+.36*sin(phase*2.13-Clock*3.3);
return float3(wave,sin(phase*.7+Clock*1.6)*.5,.30*sin(phase*1.4+Clock*2.4))*UV.y*Wind*9.*still;
"""))
    m.save()

    m = new('M_RivalWash', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    wash = water.WAKE.replace('Info.y', 'Wide')
    assert wash != water.WAKE
    look = Shade.block(m, 'Foam behind a boat', {'P': m.pos(), 'UV': m.uv(), 'Wide': m.scalar('Wide', 130.), 'Va': (m.color(), 'A'), **Shade.moods(m, 'Key', 'KeyDir', 'Top')}, wash, 3, {'Soft': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Soft')
    m.save()
