"""The finished image.

M_Air     scene colour before depth of field and temporal AA: cloud shadow, crisp edges, mist and distance haze.
M_Finish  replaces the tonemapper: sharpening, bloom, grade, a neutral shoulder that keeps whites white, vignette.
Set Studio to 1 on both for art bakes: plain light, no haze, no vignette.
"""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

AIR = """
float3 c=Scene.rgb;
float d=Depth.r;
if(Studio>.5||d>230000.)return c;
float2 res=View.ViewSizeAndInvSize.xy;
float px=d*2./(View.ViewToClip[0][0]*res.x);             // world size of a pixel here
float3 n=normalize(Nrm.xyz+1e-5);
float night=Top.a;
// Cloud shadow takes away key light only, so shaded places do not darken twice.
float cl=T.cloud(P,KeyDir,Cloud)*CloudShade.a;
[branch] if(cl>.004)
{
    [branch] if(Model.r<.5){if(P.z<16.)c*=lerp(1.,CloudShade.rgb*.6+.4,cl);}
    else
    {
        float3 amb=Base.rgb*lerp(lerp(Side.rgb,Under.rgb,saturate(-n.z)),Top.rgb,saturate(n.z))*min(Open.r,Near.r);
        c-=max(c-amb,0)*(1.-CloudShade.rgb)*cl;
    }
}
// Moonlight: lawns, trees and roofs sink into blue so that the walls, which keep their own colour, stand out against them.
[branch] if(night>.01&&Model.r>.5)
{
    float seen=T.lum(c);
    float lamp=smoothstep(1.15,2.6,seen/(max(T.lum(Base.rgb),.03)*(T.lum(Key.rgb)+T.lum(Top.rgb))+1e-4));
    float plant=1.-smoothstep(.26,.32,Spec.r);
    float high=smoothstep(80.,210.,P.z-Focus.z),flat0=smoothstep(.25,.85,n.z);   // crowns and roofs keep more of their colour than the ground
    float drain=lerp(flat0*lerp(.52,.30,high),lerp(.84,.52,high),plant);
    c=lerp(c,seen*lerp(float3(.12,.31,.88),float3(.22,.43,1.0),high),night*(1.-lamp)*drain);
    c=lerp(c,seen*float3(1.17,.97,.62),night*lamp*plant*.66);          // a lawn under a lamp is soft, not lime
    c*=1.+night*Shadow*exp(-seen*11.)*(1.-plant)*(1.-.75*flat0);        // dark brick and concrete show their hue instead of black
}
// Edges: creases that face out catch a little light, creases that fold in hold a little shade.
[branch] if(Model.r>.5&&Spec.r>.36&&px<9.)
{
    float o=max(1.,floor(res.y/1000.+.3));
    float4 z=float4(SceneTextureFetch(PPI_SceneDepth,float2(-o,0)).r,SceneTextureFetch(PPI_SceneDepth,float2(o,0)).r,
                    SceneTextureFetch(PPI_SceneDepth,float2(0,-o)).r,SceneTextureFetch(PPI_SceneDepth,float2(0,o)).r);
    float3 nl=SceneTextureFetch(PPI_WorldNormal,float2(-o,0)).xyz,nr=SceneTextureFetch(PPI_WorldNormal,float2(o,0)).xyz;
    float3 nu=SceneTextureFetch(PPI_WorldNormal,float2(0,-o)).xyz,nd=SceneTextureFetch(PPI_WorldNormal,float2(0,o)).xyz;
    float3 right=View.ViewRight,up=View.ViewUp;
    float jump=max(max(abs(z.x-d),abs(z.y-d)),max(abs(z.z-d),abs(z.w-d)))/px;
    float same=1.-smoothstep(9.,22.,jump);
    float bend=(dot(nr-nl,right)+dot(nu-nd,up))*same;
    float fade=1.-smoothstep(4.5,9.,px);
    c*=1.+saturate(bend*.8-.06)*.30*fade*Edge*(1.-night*.5);
    c*=lerp(1.,float3(.70,.72,.80),saturate(-bend*.8-.06)*fade*Edge);
    float drop=max(z.x+z.y,z.z+z.w)-2.*d;                // the scene falls away behind this pixel
    c*=lerp(1.,float3(.60,.62,.72),smoothstep(12.,40.,drop/px)*fade*Line);
}
// Air between the camera and the scene.
float3 ray=normalize(P-Cam);
if(Model.r<.5&&P.z<16.)c=lerp(c,lerp(Haze.rgb,Zenith.rgb,.62),pow(1.-saturate(-ray.z),5.)*.5*SeaSheen); // far water mirrors the sky
float toward=pow(saturate(dot(ray,KeyDir.xyz)*.5+.5),4.);
float3 veil=lerp(Haze.rgb,Glare.rgb,toward*Glare.a*.7);
float far0=max(d-Focus.w*1.06,0.)/max(Focus.w,9000.);
float low=exp(-max(P.z-60.,0.)/900.);
c=lerp(c,veil,saturate(Haze.a*3.1)*(1.-exp(-far0*(.16+Haze.a*1.1)))*lerp(.75,1.,low));
[branch] if(Air.x>.01)
{
    // Low mist lies in torn sheets and slides along with the wind.
    float2 q=float2(dot(P.xy,Wind.xy),dot(P.xy,float2(-Wind.y,Wind.x)))*float2(.00052,.00078)-float2(Wind.w*.00016,0);
    float2 warp=float2(T.n2(q*1.7+3.),T.n2(q*1.7+31.))-.5;
    float m=T.f2(q+warp*.9)*.62+T.f2(q*3.3+warp*1.6+5.)*.38;
    float bank=smoothstep(.43,.74,m)*exp(-max(P.z-14.,0.)/80.);
    float3 fog=lerp(veil,Glare.rgb*T.lum(veil)/max(T.lum(Glare.rgb),.05),.25)*1.05+.02*(1.-night);
    c=lerp(c,fog,saturate(bank*Air.x*.78));
}
return c;
"""

FINISH = """
float2 res=View.ViewSizeAndInvSize.xy;
float2 uv=Uv-.5;
float2 off=0;
[branch] if(Air.y>.01&&Studio<.5)                          // hot air over the ground
{
    float rise=saturate(1.05-Uv.y*1.25);
    off=float2(sin(Uv.y*190.+Clock*5.1)+sin(Uv.y*83.-Clock*3.3),sin(Uv.x*61.+Clock*4.2))*Air.y*rise*res.y/900.*.62;
}
float3 c=SceneTextureFetch(PPI_PostProcessInput0,off).rgb;
float3 e=SceneTextureFetch(PPI_PostProcessInput0,off+float2(1,0)).rgb,w=SceneTextureFetch(PPI_PostProcessInput0,off-float2(1,0)).rgb;
float3 s=SceneTextureFetch(PPI_PostProcessInput0,off+float2(0,1)).rgb,n=SceneTextureFetch(PPI_PostProcessInput0,off-float2(0,1)).rgb;
float3 lo=min(c,min(min(e,w),min(s,n))),hi=max(c,max(max(e,w),max(s,n)));
c=clamp(c+(c-(e+w+s+n)*.25)*Sharp,lo*.92,hi*1.06+.004);
c=(c+Bloom.rgb)*View.OneOverPreExposure;
// Rain in front of the lens, three depths of falling streaks. Thin, fast and never denser than the picture can bear.
[branch] if(Streaks>.01&&Studio<.5)
{
    float2 q=float2(uv.x*res.x/res.y,uv.y);
    float fall=0;
    [unroll] for(int i=0;i<3;i++)
    {
        float s0=1.+i*.55,lean=.10+Slant*.55;
        float2 p=float2(q.x+q.y*lean,q.y)*float2(54.,3.1)*s0;
        float col=floor(p.x);p.y-=Clock*(5.2+i*.7)*(1.+Slant*.4)+T.h(int3(int(col),i,7))*9.;
        float2 f=frac(p);int3 k=int3(int(col),int(floor(p.y)),i);
        float len=.16+.22*T.h(k+int3(0,0,31));
        float thin=smoothstep(.10+.02*s0,.0,abs(f.x-.5-(T.h(k)-.5)*.7));
        fall+=step(.42,T.h(k+int3(0,0,17)))*thin*smoothstep(0.,len,f.y)*smoothstep(len+.03,len,f.y)*(.55-.13*i);
    }
    c=lerp(c,c*.6+Fog*.62,saturate(fall*Streaks));
}
// Grade.
float l=T.lum(c);
c=max(lerp(l.xxx,c,Sat),0.)*Gain;
float warmth=saturate((c.r-c.b)*2.2+(max(c.r,max(c.g,c.b))-.55)*1.4);
c=lerp(c,T.lum(c)*float3(.50,.84,1.55),Night*.12*(1.-warmth));
c+=Lift*exp(-l*7.);
// Neutral shoulder: pigments pass untouched, only the brightest light rolls off and stays white.
float peak=max(c.r,max(c.g,c.b));
const float knee=.80;
if(peak>knee)
{
    float q=1.-knee,top=1.-q*q/(peak+q-knee);
    c*=top/peak;c=lerp(c,top.xxx,1.-1./(.10*(peak-top)+1.));
}
c=saturate(c);
// Art bakes write to an sRGB target that encodes by itself, the screen does not.
if(Studio<.5)
{
    c=lerp(c*12.92,1.055*pow(max(c,1e-5),1./2.4)-.055,step(.0031308,c));
    c=lerp(c,c*c*(3.-2.*c),Punch);
    float2 v=uv*float2(min(res.x/res.y,1.9)*.62,1.);
    c*=1.-Vignette*smoothstep(.32,.98,length(v)*1.35);
}
int2 pix=int2(Uv*res);
c+=(T.h(int3(pix,int(View.StateFrameIndexMod8)))-.5)/255.;
return c;
"""


def build(new):
    post = dict(unlit=True, domain=u.MaterialDomain.MD_POST_PROCESS, instanced=False)
    m = new('M_Air', blendable_location=u.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF, **post)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Cloud shadow, edges, mist and haze', {
        'Scene': Shade.texture(m, 'POST_PROCESS_INPUT0'), 'Depth': Shade.texture(m, 'SCENE_DEPTH'), 'Nrm': Shade.texture(m, 'WORLD_NORMAL'),
        'Base': Shade.texture(m, 'BASE_COLOR'), 'Spec': Shade.texture(m, 'SPECULAR'), 'Model': Shade.texture(m, 'SHADING_MODEL_ID'),
        'Open': Shade.texture(m, 'MATERIAL_AO'), 'Near': Shade.texture(m, 'AMBIENT_OCCLUSION'),
        'P': m.pos(), 'Cam': m.node('CameraPositionWS'),
        'Studio': m.scalar('Studio', 0), 'Edge': m.scalar('Edge', 1.), 'Line': m.scalar('Line', .3), 'Shadow': m.scalar('Shadow', 1.1), 'SeaSheen': m.scalar('SeaSheen', 1.),
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Side', 'Under', 'Haze', 'Glare', 'Zenith', 'Cloud', 'CloudShade', 'Focus', 'Wind', 'Air')}, AIR))
    m.save()

    m = new('M_Finish', blendable_location=u.BlendableLocation.BL_REPLACING_TONEMAPPER, **post)
    gain = m.vector('Gain', 1, 1, 1, 1.06)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Sharpen, bloom, grade and tone', {
        'Scene': Shade.texture(m, 'POST_PROCESS_INPUT0'), 'Bloom': Shade.texture(m, 'POST_PROCESS_INPUT2'), 'Uv': m.uv(), 'Clock': m.time(),
        'Gain': gain, 'Sat': (gain, 'A'), 'Lift': m.vector('Lift', .004, .007, .014, 0),
        'Night': m.scalar('Night', 0), 'Studio': m.scalar('Studio', 0), 'Sharp': m.scalar('Sharp', .35), 'Punch': m.scalar('Punch', .22),
        'Vignette': m.scalar('Vignette', .09), 'Streaks': m.scalar('Streaks', 0), 'Slant': m.scalar('Slant', 0), 'Fog': Shade.rgb(m, 'Haze'), 'Air': Shade.mood(m, 'Air')}, FINISH))
    m.save()
