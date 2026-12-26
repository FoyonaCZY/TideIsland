"""The sky dome, clouds, the lighthouse beam and pools of lamplight."""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

DOME = """
struct FHeap
{
    // Round heaps, 0..1. The nearest of a few scattered centres decides the bump.
    float puff(float2 p){float2 i=floor(p),f=p-i;float m=1.;
        for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float2 o=float2(x,y);int2 c=int2(i+o);
            float2 r=o+float2(T.h(int3(c,21)),T.h(int3(c,22)))*.8+.1-f;m=min(m,dot(r,r));}
        return 1.-m;}
    // Density of a bank of fair-weather cloud. x along the horizon, y height above it.
    float bank(float2 p,float foot,float tall,float cover,float seed)
    {
        float mass=smoothstep(.62-cover*.55,.98-cover*.45,T.n2(float2(p.x*2.1+seed,seed))*.72+T.n2(float2(p.x*5.7+seed,seed+4.))*.28);
        float rise=(p.y-foot)/tall;
        return mass*1.25-rise+puff(p*15.+seed)*.46+puff(p*33.-seed)*.21+puff(p*74.+seed)*.085-.74-smoothstep(.10,-.06,rise)*1.6;
    }
};
FHeap Q;
float3 d=normalize(P-Cam);
float h=max(d.z,0);
float3 k=normalize(KeyDir.xyz);
float3 c=lerp(Haze.rgb,Zenith.rgb,1.-exp(-h*5.2));
// Warm side of the sky at sunrise and sunset.
float2 fd=normalize(d.xy+1e-4),fk=normalize(k.xy+1e-4);
float toward=pow(saturate(dot(fd,fk)*.5+.5),5.);
c=lerp(c,Glare.rgb,toward*exp(-h*5.)*Glare.a*.9);
// Stars, the bigger ones twinkle.
[branch] if(Zenith.a>.02&&h>.02)
{
    [unroll] for(int g=0;g<2;g++)
    {
        float2 q=float2(atan2(d.y,d.x)*(38.+g*47.),asin(d.z)*(52.+g*64.));float2 i=floor(q),f=frac(q)-.5;
        float id=T.h(int3(int2(i),1+g));float2 at=float2(T.h(int3(int2(i),2+g)),T.h(int3(int2(i),4+g)))*.7-.35;
        float s=step(.74,id)*smoothstep(g?.075:.055,.0,length(f-at))*(g?.45:1.)*(.4+.6*frac(id*37.));
        c+=s*Zenith.a*saturate(h*6.)*(.72+.28*sin(Clock*(1.+id*3.)+id*90.))*lerp(float3(.75,.88,1.2),float3(1.15,.95,.8),frac(id*91.));
    }
}
// Sun or moon.
float a=dot(d,k),sun=Key.a;
float disc=smoothstep(lerp(.99885,.99962,sun),lerp(.99905,.99972,sun),a);
float3 face=sun>.5?Glare.rgb*2.4+1.:float3(.95,.98,1.05)*(.84+.18*T.n3(d*46.));
c+=(sun>.5?Glare.rgb*Glare.a:float3(.16,.24,.42))*(pow(saturate(a),900.)*.6+pow(saturate(a),90.)*.20);
c=lerp(c,face,disc*saturate(h*30.)*lerp(1.,saturate(Glare.a*4.),sun));
// Clouds: thin streaks overhead, heaped banks above the horizon. Lit from above and from the sun's side.
float day=saturate(T.lum(Key.rgb)*1.2)*sun;
float3 bright=lerp(Haze.rgb*1.04,float3(1.,1.,1.)*max(T.lum(Haze.rgb)*1.06,.02)+Key.rgb*.14*sun,.8);
bright=lerp(bright,Glare.rgb,toward*Glare.a*.35);
float3 shade=lerp(Haze.rgb,Zenith.rgb,.34)*lerp(.92,1.,day);
float2 q1=d.xy/(h+.16)*float2(1.,1.7)+Cloud.xy*.000016;
float f1=T.f2(q1),veil=smoothstep(.70-Cloud.w*.4,1.-Cloud.w*.35,f1)*smoothstep(.12,.40,h);
c=lerp(c,lerp(shade,bright,saturate(.6+(f1-T.f2(q1+fk*.2))*2.4)),veil*.72);
float az=atan2(d.y,d.x);
float lean=clamp(fk.x*-fd.y+fk.y*fd.x,-1.,1.);          // which way along the horizon the light stands
[unroll] for(int i=1;i>=0;i--)
{
    float2 p=float2(az*(1.+i*.35)+Cloud.x*.0000022*(2.-i),h*(1.+i*.7));
    float foot=.030-i*.012,tall=.150-i*.05,seed=i*7.3+1.7;
    float e=Q.bank(p,foot,tall,Cloud.w,seed);
    [branch] if(e>0.)
    {
        float l=e-Q.bank(p+float2(lean*.010,.013),foot,tall,Cloud.w,seed);
        float body=saturate(.42+l*2.7+(p.y-foot)/tall*.34-exp(-e*5.)*-.22);
        float3 col=lerp(shade,bright,body);
        col=lerp(col,Haze.rgb,saturate(exp(-h*26.)*.8+i*.28));
        c=lerp(c,col,smoothstep(0.,.075,e)*(i?.85:.97));
    }
}
return c;
"""

CLOUD = """
float3 n=normalize(N),e=normalize(Eye);
float f=saturate(dot(n,e));
float3 lit=Side.rgb*.62+lerp(Under.rgb,Top.rgb,n.z*.5+.5)*.55+Key.rgb*saturate(dot(n,KeyDir.xyz)*.6+.4)*.62;
float fray=T.n3(P*.0065+float3(Clock*.03,0,0))*.6+T.n3(P*.017)*.4;
Soft=smoothstep(.10,.80,f+(fray-.5)*.55)*Amount*Va;
return lit*lerp(float3(1,1,1),V.rgb,.35);
"""

BEAM = """
// UV0.x runs along the beam, UV0.y from -1 to 1 across it.
// Blades seen edge-on and blades close to the lens fade out, otherwise they read as sheets of glass.
float3 blade=normalize(cross(ddx(P),ddy(P))),e=P-Cam;float far0=length(e);
float s=pow(saturate(1.-abs(UV.y)),1.6)*pow(saturate(1.-UV.x),1.7)*smoothstep(0.,.03,UV.x);
s*=smoothstep(.03,.40,abs(dot(blade,e/far0)))*smoothstep(.34,.80,far0/max(Focus.w,2000.));
return V.rgb*s*Amount;
"""

POOL = """
// Lamplight on whatever lies below: the ground answers in its own colour, so grass stays green and paving stays grey.
float r=saturate(1.-length(UV));
float3 own=lerp(Base.rgb,T.lum(Base.rgb)*float3(1.17,.97,.62),.68*(1.-smoothstep(.26,.32,Spec.r)));
return own*V.rgb*(r*r*(.35+.65*r))*Va*Amount*saturate(Nrm.z*1.4-.1);
"""


def build(new):
    m = new('M_Sky', unlit=True, two_sided=True, instanced=False)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Sky, stars, sun and painted clouds', {
        'P': m.pos(), 'Cam': m.node('CameraPositionWS'), 'Clock': m.time(),
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Haze', 'Glare', 'Zenith', 'Cloud')}, DOME))
    m.save()

    m = new('M_Cloud', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT)
    tint = m.color()
    look = Shade.block(m, 'Sunlit cloud with a frayed rim', {
        'V': tint, 'Va': (tint, 'A'), 'P': m.pos(), 'N': m.node('PixelNormalWS'), 'Eye': m.node('CameraVectorWS'), 'Clock': m.time(), 'Amount': m.scalar('Opacity', .6),
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Side', 'Under')}, CLOUD, 3, {'Soft': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Soft')
    m.save()

    m = new('M_Beam', unlit=True, blend=u.BlendMode.BLEND_ADDITIVE, two_sided=True)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Light in the air', {
        'V': m.color(), 'UV': m.uv(), 'Amount': m.scalar('Amount', 1.), 'P': m.pos(), 'Cam': m.node('CameraPositionWS'), **Shade.moods(m, 'Focus')}, BEAM))
    m.out('OPACITY', m.scalar('Opacity', 1.))
    m.save()

    m = new('M_Pool', unlit=True, blend=u.BlendMode.BLEND_ADDITIVE, two_sided=True)
    tint = m.color()
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Pool of lamplight', {
        'V': tint, 'Va': (tint, 'A'), 'UV': m.uv(), 'Amount': m.scalar('Amount', 1.), 'Base': Shade.texture(m, 'BASE_COLOR'), 'Nrm': Shade.texture(m, 'WORLD_NORMAL'), 'Spec': Shade.texture(m, 'SPECULAR')}, POOL))
    m.out('OPACITY', m.scalar('Opacity', 1.))
    m.save()
