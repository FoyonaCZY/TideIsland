"""M_Shoal: what lies on the water while somebody fishes: shades of fish, rings, foam, the aim line and the fishing line.
M_Tank: the big tank of the aquarium page: its own light, no sun, no weather.

M_Shoal, vertex contract (HarborFishing.cpp): Color.rgb pigment, Color.a cover, UV0.x what it is, UV0.y free.
  0 a shade under water   1 foam   2 shines by itself   3 the line, lit but never lost in the dark
M_Tank, vertex contract as for solids (IslandClay.h), UV0.y sways weed. Everything stands around the parameter Middle.
"""
import os, sys
import unreal as u
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

SHOAL = """
int K=int(UV.x+.5);
float3 light=Key.rgb*saturate(KeyDir.w)+Top.rgb;
float3 c=V.rgb;Soft=Va;
[branch] if(K==0)
{
    // Seen through moving water: patches of it come and go, the rim is never quite still.
    float a=T.n2(P.xy*.027+float2(Clock*.31,-Clock*.19)),b=T.n2(P.xy*.069-float2(Clock*.44,Clock*.27));
    Soft*=saturate(.66+.62*(a*.6+b*.4));
    c*=lerp(light,float3(1,1,1),.12);
}
else if(K==1)
{
    float a=T.n2(P.xy*.052+3.)*.6+T.n2(P.xy*.13)*.4;
    // Crisp like the foam of the sea: it does not fade, it breaks up into patches.
    Soft=smoothstep(.29,.45,Va*(.42+1.15*a));
    c*=max(light*1.08,float3(.36,.41,.50));
}
else if(K==3)c*=max(light,float3(.62,.64,.70));
return c;
"""

TANK = """
int S=int(UV.x+.5);
float3 n=normalize(N),eye=normalize(Eye),q=P-Middle.rgb;
float up=saturate(n.z*.5+.5);
// Light falls through the surface: bright from above, blue from the sides, a warm lamp in front.
float key=saturate(dot(n,normalize(float3(-.25,-.35,.90)))),front=saturate(dot(n,eye));
float3 c=V.rgb;
float3 lit=float3(.20,.34,.44)*(.55+.45*up)+float3(.86,.98,.94)*key*.72+float3(.62,.60,.54)*front*.34;
// A net of sunlight that wanders over everything that looks up.
float2 g=q.xy*.0165+q.z*.006;
float a=1.-abs(T.n2(g+Clock*.16)*2.-1.),b=1.-abs(T.n2(g*1.47-Clock*.18+5.)*2.-1.);
float web=pow(saturate(a*b),5.)*2.4*saturate(n.z*1.3+.15);
float open=lerp(.42,1.,Va);
c*=lit*open+web*float3(.62,.95,.86)*.62*open;
// Wet skins catch the lamps.
float3 h=normalize(eye+normalize(float3(-.35,-.55,.76)));
float shine=S==17?pow(saturate(dot(n,h)),42.)*.55+pow(1.-front,3.)*.16:S==4?pow(saturate(dot(n,h)),30.)*.5:0.;
c+=shine*float3(.80,.96,1.);
if(S==13)c=V.rgb*1.25;
// Water between the glass and the thing: farther means bluer.
float far0=saturate((dot(q,Way.rgb)+Front)/max(1.,Depth));
float3 deep=lerp(float3(.012,.115,.205),float3(.045,.36,.46),saturate(q.z/Tall+.10));
c=lerp(c,deep,(1.-exp(-far0*far0*2.6))*.92);
return c;
"""

SWAY = """
float2 q=P.xy*.011;
return float3(sin(Clock*.9+q.x+q.y*1.7+P.z*.012),cos(Clock*.7+q.y-q.x*1.3+P.z*.010),0)*UV.y*17.;
"""


def shoal(new):
    m = new('M_Shoal', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    look = Shade.block(m, 'On and under the water', {'P': m.pos(), 'UV': m.uv(), 'V': m.color(), 'Va': (m.color(), 'A'), 'Clock': m.time(), **Shade.moods(m, 'Key', 'KeyDir', 'Top')}, SHOAL, 3, {'Soft': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Soft')
    m.save()


def tank(new):
    m = new('M_Tank', unlit=True)
    look = Shade.block(m, 'Behind the glass', {'P': m.pos(), 'N': m.node('VertexNormalWS'), 'Eye': m.node('CameraVectorWS'), 'UV': m.uv(), 'V': m.color(), 'Va': (m.color(), 'A'), 'Clock': m.time(),
        'Middle': m.vector('Middle', 0, 0, 0), 'Way': m.vector('Way', 1, 0, 0), 'Front': m.scalar('Front', 450), 'Depth': m.scalar('Depth', 900), 'Tall': m.scalar('Tall', 560)}, TANK)
    m.out('EMISSIVE_COLOR', look)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'Weed', {'P': m.pos(), 'UV': m.uv(), 'Clock': m.time()}, SWAY))
    m.save()


def build(new):
    shoal(new)
    tank(new)
