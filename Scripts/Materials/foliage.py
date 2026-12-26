"""Leaves, grass and crops: wind, wake, seasons and see-through crowns, all in the vertex shader.

M_Grass  everything rooted in the ground that bends as a whole: lawn, meadow, flowers, crops.
M_Leaf   trees, shrubs and hedges. Every leaf knows its own hinge and can rock, shrink or drop.

Vertex contract (see IslandFlora.h). Color.rgb pigment, Color.a baked occlusion.
  UV0.x  surface id + .9 * extra.  M_Grass: extra = how far up the blade (0 root, 1 pure pigment).
                                   M_Leaf:  extra = leaf phase, 0 for wood and fruit.
  UV0.y  bend 0..1
  UV1.xy, UV2.x  vertex minus leaf hinge, local space.   UV2.y  drop order 0..1   (M_Leaf only)
Bark and leaves get their finest detail per pixel, see BARK.
Instance data: 0-2 ground colour (grass) or tint (leaf), 3 dryness -1..1 (grass) or thinning 0..1 (leaf),
  4 birth time (negative: time it started to vanish), 5 size it grows from.
"""

import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

# Furrows along a stem, a little mottle on a leaf. Fades before it gets thinner than two pixels.
BARK = """
float px=max(length(ddx(P)),length(ddy(P)))+1e-3;
float3 c=Surface;
[branch] if(Leafy<.25)
{
    float wob=T.n3(P*float3(.05,.05,.02))*3.;
    float deep=T.n3(P*float3(.42,.42,.045)+wob)-.5,fine=T.n3(P*float3(1.1,1.1,.16)+wob)-.5,mott=T.n3(P*.045)-.5;
    c*=1.+deep*.62*T.see(4.5,px)+fine*.30*T.see(2.,px)+mott*.16;
}
else c*=1.+(T.n3(P*.055)-.5)*float3(.20,.13,.10)*T.see(26.,px)+(T.n3(P*.42)-.5)*.10*T.see(5.,px);
return c;
"""

AIR = """
struct FAir{
 float gust(float2 p,float4 b,float clock){
  float2 d=b.xy,s=float2(-d.y,d.x);
  float t=dot(p,d)-b.w,c=dot(p,s);
  float warp=sin(c*.0017+clock*.13)*210.+sin(c*.0046+t*.0009)*80.;
  float f=saturate(sin((t+warp)*.0041)*.62+sin((t*1.37+warp*1.6+c*.7)*.0079+1.3)*.38);
  return f*f*(.35+.65*(.5+.5*sin(t*.00087+c*.00061)));
 }
 float grown(float clock,float birth,float from){
  if(birth<0.)return 1.-smoothstep(0.,.30,clock+birth);
  float a=(clock-birth)/.62;
  if(a>=1.)return 1.;
  a=saturate(a);float b=a-1.;
  return lerp(from,1.,1.+2.1*b*b*b+1.1*b*b);
 }
 float2 jolt(float2 p,float clock,float4 j){
  float a=clock-j.w;
  if(a<0.||a>1.4||j.z<1.)return 0;
  float q=saturate(1.-length(p-j.xy)/j.z);
  return float2(sin(a*31.),cos(a*27.)*.6)*exp(-a*4.2)*sqrt(q);
 }
} air;
"""

FILL = """
float3 n=normalize(Normal);
return Surface*Open*Amount*lerp(Bounce.rgb,Sky.rgb,n.z*.5+.5);
"""


def shared(m):
    """Parameters both materials read. IslandFlora.cpp drives them. Ambient is copied from M_Clay by name while it has one."""
    s = {'Clock': m.time(), 'Breeze': (m.vector('Breeze', .9, .436, .6, 0), 'RGBA')}
    for i in range(3): s['J%d' % i] = (m.vector('Jolt%d' % i, 0, 0, 0, -100), 'RGBA')
    s['Birth'] = m.node('PerInstanceCustomData', data_index=4, const_default_value=0.)
    s['From'] = m.node('PerInstanceCustomData', data_index=5, const_default_value=1.)
    s['Local'] = m.node('PreSkinnedPosition')
    s['Pos'] = m.pos()
    return s


def finish(m, color, normal, extra=None):
    m.out('NORMAL', normal)
    m.out('ROUGHNESS', m.scalar('Roughness', .86))
    m.out('SPECULAR', m.scalar('Specular', .10))
    m.out('AMBIENT_OCCLUSION', m.color(), 'A')
    m.out('EMISSIVE_COLOR', m.custom('Ambient fill', {
        'Surface': color, 'Normal': normal, 'Open': (m.color(), 'A'), 'Amount': m.scalar('Ambient', 0.),
        'Sky': m.vector('SkyFill', 1, 1, 1), 'Bounce': m.vector('GroundFill', 1, 1, 1)}, FILL))
    m.save()


def grass(new):
    m = new('M_Grass', two_sided=True, tangent_space_normal=False)
    air = shared(m)
    uv = m.uv()
    walkers = {'W%d' % i: (m.vector('Walker%d' % i, 0, 0, 0, 1), 'RGBA') for i in range(6)}
    m.out('WORLD_POSITION_OFFSET', m.custom('Meadow wind, wake and growth', dict(air, UV=uv, **walkers), AIR + """
float3 arm=TransformLocalVectorToWorld(Parameters,Local);
float2 root=Pos.xy-arm.xy;
float2 d=Breeze.xy,s=float2(-d.y,d.x);
float k=Breeze.z,g=air.gust(root,Breeze,Clock);
float slow=sin(Clock*1.6+root.x*.011+root.y*.017);
float quick=sin(Clock*6.1+root.x*.071+root.y*.053+arm.x*.09);
float h=max(arm.z,0.);
float2 lean=d*k*(.07+.74*g+.05*slow+.035*quick*(1.+2.5*g))+s*k*(.05*slow+.03*quick);
float4 W[6]={W0,W1,W2,W3,W4,W5};
float2 flat_=0;
for(int i=0;i<6;i++){
 float2 v=root-W[i].xy;float r=length(v);
 float q=saturate(1.-r/max(W[i].w,1.));
 flat_+=v/max(r,1.)*q*(2.-q)*W[i].z*1.7;
}
lean+=flat_+(air.jolt(root,Clock,J0)+air.jolt(root,Clock,J1)+air.jolt(root,Clock,J2))*.55;
float2 o=lean*h*UV.y;
float far=length(o),most=h*.94;
o*=1./sqrt(1.+far*far/max(most*most,.01));
float3 move=float3(o,sqrt(max(h*h-dot(o,o),0.))-h);
return move+(arm+move)*(air.grown(Clock,Birth,From)-1.);
"""))
    ground = m.node('PerInstanceCustomData3Vector', data_index=0, const_default_value=u.LinearColor(.27, .52, .11, 1))
    dry = m.node('PerInstanceCustomData', data_index=3, const_default_value=0.)
    tint = m.custom('Root melts into the ground, gusts brighten the tips', {
        'Pigment': m.color(), 'UV': uv, 'Ground': ground, 'Dry': dry, 'Pos': air['Pos'], 'Clock': air['Clock'], 'Breeze': air['Breeze'],
        'Sheen': m.scalar('Sheen', .42)}, AIR + """
float rise=saturate(frac(UV.x)/.9);
float3 p=Pigment.rgb;
float lum=dot(p,float3(.3,.59,.11)),gl=max(dot(Ground.rgb,float3(.3,.59,.11)),.02);
if(rise<.97){
 p=lerp(p,Ground.rgb*lum/gl,.24*saturate((Ground.g-Ground.r)*10.));
 p=lerp(p,lum*float3(1.62,1.14,.36),saturate(Dry)*.7);
 p=lerp(p,p*float3(.60,.88,.80),saturate(-Dry)*.75);
 p*=1.+air.gust(Pos.xy,Breeze,Clock)*rise*Sheen*min(Breeze.z*1.5,1.6);
}
return lerp(Ground.rgb,p,smoothstep(0.,.72,rise));
""")
    ride = m.node('VertexInterpolator')
    m.link(tint, ride)
    m.out('BASE_COLOR', ride)
    finish(m, ride, m.node('VertexNormalWS'))


def leaf(new):
    m = new('M_Leaf', two_sided=True, tangent_space_normal=False, shading=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    air = shared(m)
    uv = m.uv()
    thin = m.node('PerInstanceCustomData', data_index=3, const_default_value=0.)
    m.out('WORLD_POSITION_OFFSET', m.custom('Boughs sway, leaves flutter, crowns open for the player', dict(
        air, UV=uv, UVb=m.uv(1), UVc=m.uv(2), Thin=thin, Eye=m.node('CameraPositionWS'), Hero=(m.vector('Hero', 0, 0, 0, 0), 'RGBA'),
        Shed=m.scalar('Shed', 0.)), AIR + """
float3 arm=TransformLocalVectorToWorld(Parameters,Local);
float3 tip=TransformLocalVectorToWorld(Parameters,float3(UVb.x,UVb.y,UVc.x));
float3 hinge=Pos-tip;
float2 root=Pos.xy-arm.xy;
float2 d=Breeze.xy,s=float2(-d.y,d.x);
float k=Breeze.z,g=air.gust(root,Breeze,Clock);
float phase=frac(UV.x)/.9;
float h=max(arm.z-tip.z,0.);
float slow=sin(Clock*1.15+root.x*.007+root.y*.005),mid=sin(Clock*2.3+hinge.x*.013+hinge.y*.017+hinge.z*.011);
float2 o=(d*k*(.012+.062*g+.014*slow+.010*mid)+s*k*(.011*slow+.008*mid))*h*UV.y;
o+=(air.jolt(root,Clock,J0)+air.jolt(root,Clock,J1)+air.jolt(root,Clock,J2))*h*UV.y*.055;
float3 move=float3(o,-dot(o,o)/max(h*2.,1.));
float size=1.;
float reach=length(tip);
if(reach>.5){
 float beat=sin(Clock*(4.6+phase*4.1)+phase*41.+hinge.x*.021+hinge.y*.017)*(.09+.30*g)*min(k,1.7);
 move+=cross(float3(d.x*.6,d.y*.6,.8),tip)*beat*step(.01,phase);
 size*=step(max(Shed,Thin),UVc.y+.001);
 if(Hero.w>1.){
  float3 ray=Hero.xyz-Eye;float t=dot(hinge-Eye,ray)/max(dot(ray,ray),1.);
  float away=length(hinge-Eye-ray*t)-reach*.55;
  size*=lerp(1.,smoothstep(Hero.w*.62,Hero.w,away),step(t,.985));
 }
}
return move+tip*(size-1.)+(arm+move)*(air.grown(Clock,Birth,From)-1.);
"""))
    tint = m.node('PerInstanceCustomData3Vector', data_index=0, const_default_value=u.LinearColor(1, 1, 1, 1))
    look = m.custom('Leaf pigment', {'Pigment': m.color(), 'UV': uv, 'Tint': tint}, """
float phase=frac(UV.x)/.9;
float leafy=step(.01,phase)*.5+.5*step(.5,abs(floor(UV.x+.01)-1.));     // 0 bark, .5 the shade inside a crown and fruit, 1 leaves
return float4(Pigment.rgb*lerp(float3(1,1,1),Tint.rgb,step(.25,leafy)),leafy);
""", 4)
    ride = m.node('VertexInterpolator')
    m.link(look, ride)
    color = m.node('ComponentMask', r=True, g=True, b=True, a=False); m.link(ride, color)
    leafy = m.node('ComponentMask', r=False, g=False, b=False, a=True); m.link(ride, leafy)
    color = Shade.block(m, 'Bark and leaf up close', {'Surface': color, 'Leafy': leafy, 'P': m.pos()}, BARK)
    m.out('BASE_COLOR', color)
    m.out('SUBSURFACE_COLOR', m.custom('Sun through the leaves', {'Surface': color, 'Leafy': leafy, 'Glow': m.scalar('Translucency', .55)},
                                       'return Surface*float3(1.15,1.12,.55)*saturate(Leafy*2.-1.)*Glow;'))
    finish(m, color, m.node('VertexNormalWS'))


def build(new):
    grass(new)
    leaf(new)
