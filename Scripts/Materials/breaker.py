"""M_Breaker: the wave of the surfing contest. M_Spray: water in the air and the track behind the board.

M_Breaker, vertex contract (IslandBreaker.cpp): Color.r white water, Color.g thin water that lets light through, Color.b depth of
the hollow under the lip, Color.a what is left of the sheet towards its rim. UV0 metres along the crest and up the face, both
fixed to the water. UV1.x metres ahead of the foam, UV1.y how far the lip has come over. UV2.x how far out on the lip, 0 its root,
1 its edge, UV2.y how much the crest foams.

M_Spray, vertex contract (HarborSurf.cpp): Color.r 0 a sheet of water in the air, 1 the track on the water. Color.a power.
UV0.x metres along it. UV0.y sheet: 0 where it leaves the water, 1 its edge, track: -1..1 across. UV1.x age 0..1, UV1.y seed.
"""
import os, sys
import unreal as u
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade, Waves

CELLS = """
struct FFoam
{
    // Round holes around scattered points. x: how far the next point is, in cells, y: how much further the one after it.
    float2 at(float2 q)
    {
        float2 i=floor(q),f=q-i;float a=9.,b=9.;
        [unroll] for(int y=-1;y<=1;y++)[unroll] for(int x=-1;x<=1;x++)
        {
            float2 o=float2(x,y);int2 k=int2(i+o);
            uint n=asuint(k.x)*1973u+asuint(k.y)*9277u+77u;n=(n<<13u)^n;n=n*(n*n*15731u+789221u)+1376312589u;
            float2 r=o+float2(float(n&0xffffu),float((n>>12u)&0xffffu))/65535.*.80+.10-f;float d=dot(r,r);
            if(d<a){b=a;a=d;}else if(d<b)b=d;
        }
        a=sqrt(a);return float2(a,sqrt(b)-a);
    }
    // Noise with its exact slope: x value, yz slope.
    float3 nd(float2 p)
    {
        float2 i=floor(p),f=p-i,u=f*f*f*(f*(f*6.-15.)+10.),du=30.*f*f*(f*(f-2.)+1.);int2 k=int2(i);
        float a=T.h(int3(k,0)),b=T.h(int3(k+int2(1,0),0)),c=T.h(int3(k+int2(0,1),0)),d=T.h(int3(k+int2(1,1),0)),k1=b-a,k2=c-a,k4=a-b-c+d;
        return float3(a+k1*u.x+k2*u.y+k4*u.x*u.y,du*(float2(k1,k2)+k4*u.yx));
    }
};
FFoam F;
"""

WAVE = CELLS + """
float churn=V.r,thin=V.g,deep=V.b,away=Info.x,tip=Part.x,crest=Part.y;
float3 dX=ddx(P),dY=ddy(P);float px=max(length(dX),length(dY))+1e-3;
float3 eye=normalize(Eye),n=normalize(N);if(dot(n,eye)<0)n=-n;
// The water runs towards the wave, up its face and over. Whatever is painted on it goes along.
float2 q=float2(UV.x,UV.y-Clock*3.1);
float2 warp=float2(T.n2(q*.62),T.n2(q*.62+9.))-.5;
float line0=T.n2(float2(UV.x*2.3+warp.x*1.6,q.y*.20))*.55+T.n2(float2(UV.x*6.1+warp.x,q.y*.38)+9.)*.45;
float roam=T.n2(q*float2(.27,.15)+3.)*.62+T.n2(q*float2(.71,.42)+17.)*.38;
// ---- green water ----
float3 body=lerp(float3(.010,.138,.245),float3(.016,.355,.410),saturate(thin*1.5+.10));
body*=.80+.42*line0;
float3 glow=float3(.10,.72,.56)*thin*thin*(.72+.56*line0)*(1.-deep*.42);
// ---- old foam: a skin with holes of every size. Off the white water it thins until only shreds are left ----
float close=exp(-max(away,0.)*.17)*Falls,flat0=saturate(-UV.y*.45);
float2 w=q*float2(1.12,.62)+warp*1.7;
float fine0=T.n2(q*3.1+warp*2.)-.5,grain=T.n2(q*float2(8.3,6.1))-.5;
float2 cell=F.at(w),pore=F.at(w*2.35+fine0*.9+5.);
float skin=cell.x*.50+pore.x*.36+cell.y*pore.x*-.22+fine0*.34*T.see(30.,px)+grain*.11*T.see(14.,px);      // high on the bridges, low in the holes
float cover=smoothstep(.40,.95,roam+close*.40+flat0*.05*Falls-saturate(UV.y*.22)*.08*(1.-close)-(1.-Falls)*.24);
float cut=lerp(.76,.15,pow(cover,.8)),soft0=clamp(px*.008,.035,.20);
float net=smoothstep(cut-soft0,cut+soft0,skin)*smoothstep(.02,.18,cover);
net*=.62+.38*smoothstep(cut+.02,cut+.24,skin);                       // thin at its rims, thick where it piles up
body=lerp(body,float3(.055,.430,.470),saturate(cover*1.3)*.46);      // the water around it is full of small bubbles
// ---- the lip: a clear sheet at its root, white fingers further out, torn at the edge ----
float run=UV.y-Clock*2.3;
float comb=T.n2(float2(UV.x*1.9+warp.y*.8,run*.30))*.50+T.n2(float2(UV.x*4.7,run*.55)+5.)*.32+T.n2(float2(UV.x*11.3,run*1.1)+13.)*.18;
float fringe=smoothstep(.40,.74,tip*1.04+(comb-.5)*1.45)*saturate(crest*1.4);
float feather=smoothstep(.46,.86,crest*.70+(comb-.5)*1.30)*(1.-tip);
glow=lerp(glow,float3(.150,.80,.66)*(.60+.66*comb),saturate(tip*2.5)*(1.-fringe));
float torn=tip*1.06-.80+(.5-comb)*.66+grain*.05;Hole=1.-smoothstep(0.,max(fwidth(torn)*1.6,.012),torn)*step(.01,tip);
// ---- white water: lumps that roll ----
float2 b=float2(UV.x*1.55,UV.y*1.55+Clock*2.3)+warp*.8;
float3 l1=F.nd(b*1.35),l2=F.nd(b*3.3+7.),l3=F.nd(b*7.7+3.);
float r1=abs(l1.x*2.-1.),r2=abs(l2.x*2.-1.);float lumps=r1*.42+r2*.36+l3.x*.22;      // round tops, sharp valleys
float2 bub=F.at(b*2.2+l1.x*.6);float froth=lumps*.55+bub.x*.62+grain*.12;      // bubbles in bubbles, and green water between them
float white=saturate(max(max(net*(1.-churn)*(1.-tip),fringe),max(feather,smoothstep(.10,.42,churn*1.12-(.62-froth)*1.05)*smoothstep(.0,.22,churn))));
float3 snow=lerp(float3(.62,.86,.89),float3(.95,.975,.975),smoothstep(.22,.55,froth));
snow=lerp(float3(.89,.950,.950),snow,churn);
snow=lerp(snow,float3(.66,.91,.89),fringe*(1.-smoothstep(.45,1.05,tip+(comb-.5)))*.80);  // light still comes through where the lip is thin
// ---- relief: ripples on the water, bubbles on the foam. Slopes in cm per metre along the crest and up the face ----
float2 g=float2(UV.x,UV.y-Clock*2.4)+warp*.35;
float2 k1=float2(1.1,2.1),k2=float2(2.7,4.9),k3=float2(6.3,9.7);
float2 dh=F.nd(g*k1).yz*k1*4.6*T.see(60.,px)+F.nd(g*k2+Clock*.25).yz*k2*1.25*T.see(26.,px)+F.nd(g*k3-Clock*.4).yz*k3*.30*T.see(12.,px);
float2 dl=(l1.yz*2.*sign(l1.x*2.-1.)*2.1*.42+l2.yz*2.*sign(l2.x*2.-1.)*5.1*.36+l3.yz*11.9*.22)*4.2*T.see(30.,px);
dh=lerp(dh*(1.-.75*white),dl,churn);
dh.x+=(T.n2(float2(UV.x*4.7+.12,run*.55)+5.)-T.n2(float2(UV.x*4.7-.12,run*.55)+5.))*46.*tip;             // the lip hangs in cords
float2 uX=ddx(UV),uY=ddy(UV);float det=uX.x*uY.y-uY.x*uX.y;det=abs(det)<1e-9?1e-9:det;
float3 tu=(dX*uY.y-dY*uX.y)/det,tv=(dY*uX.x-dX*uY.x)/det;
float3 slope=tu/max(dot(tu,tu),1.)*dh.x+tv/max(dot(tv,tv),1.)*dh.y;
slope*=min(1.,.72/max(length(slope),1e-4));
n=normalize(n-slope);Nrm=n;
float3 c=lerp(body,snow,white);
// ---- light ----
float3 r=reflect(-eye,n);r.z=abs(r.z);
float fres=(.035+.72*pow(1.-saturate(dot(n,eye)),4.5))*(1.-white);
float3 sky=lerp(Haze.rgb,Zenith.rgb,1.-exp(-r.z*3.));
float back=saturate(dot(-eye,KeyDir.xyz)*.5+.5),behind=saturate(.35-dot(n,KeyDir.xyz)*.65);
Lit=glow*(Key.rgb*(.18+.55*back)+Top.rgb*.42)*(1.-white*.86)+sky*fres*(1.-deep*.6);
Lit+=Key.rgb*pow(saturate(dot(r,KeyDir.xyz)),170.)*(1.-white)*(1.-deep)*(1.-tip)*.60;
Lit+=snow*white*((.08+.16*deep+.34*churn+.12*tip)*Top.rgb+Key.rgb*behind*(.12+.40*fringe+.20*churn));     // foam is full of light, also on the side away from the sun
Rough=lerp(.17,.85,white);
return saturate(c*(1.-fres));
"""

RIM = """
float2 s=Parameters.SvPosition.xy;
return min(Va,Hole)-InterleavedGradientNoise(s,View.StateFrameIndexMod8)*.98+.33;     // nothing at all shows where it is 0
"""

SPRAY = Waves.LACE + """
float age=saturate(Info.x),seed=Info.y,a=0.;float3 tone=float3(.93,.975,.975);
[branch] if(V.r<.5)
{
    // A whole sheet at first, then holes open, then strings are left, then drops.
    float v=saturate(UV.y);float2 k=float2(UV.x*1.25+seed*7.,v*1.5-age*.55);
    float rough=T.n2(k*float2(1.3,1.7))*.6+T.n2(k*float2(3.7,2.9)+9.)*.4;
    float2 w=k*float2(2.1,2.3)+rough*1.1;float lace=max(L.at(w),L.at(w*2.2+3.)*.72);
    float thread=T.n2(float2(k.x*9.+rough,v*.9-age*2.))*.6+T.n2(float2(k.x*21.,v*1.7-age*3.)+5.)*.4;          // it flies in strings
    float whole=lerp(1.12,.08,smoothstep(.0,.95,age))-v*v*(.38+.50*age)+(rough-.5)*.75+(thread-.5)*lerp(.55,1.15,v);
    a=smoothstep(.04,.40,whole-(1.-lace)*lerp(.48,1.05,smoothstep(.0,.5,age)))*smoothstep(1.02,.86,v+(thread-.5)*.45);
    float thick=saturate(whole-.35)*(.55+.45*lace);tone=lerp(float3(.46,.84,.84),tone,smoothstep(.05,.55,thick+age*.35));
    a*=lerp(.72,.97,saturate(thick))*smoothstep(1.,.80,age);
}
else
{
    // The track: churned white at the board, two rims that run apart, then a net that dissolves.
    float side=abs(UV.y);float2 k=float2(UV.x,UV.y*Info.y);
    float rough=T.n2(k*float2(2.1,3.)+4.)*.6+T.n2(k*float2(6.3,8.))*.4;
    float2 w=k*float2(3.1,4.)+rough*1.2;float lace=max(L.at(w),L.at(w*2.1+3.)*.75);
    float mid=smoothstep(.34,.0,age)*smoothstep(1.,.30,side+(rough-.5)*.5),rim=smoothstep(.40,.72,side+(rough-.5)*.22)*smoothstep(1.02,.86,side+(rough-.5)*.18)*smoothstep(.95,.20,age);
    a=smoothstep(.08,.55,max(mid*1.25,max(rim,.62*(1.-age)*smoothstep(1.,.4,side)))-(1.-lace)*lerp(.22,.95,smoothstep(.0,.40,age)))*smoothstep(1.,.70,age)*.95;
}
Soft=saturate(a*Va)*saturate((Scene-Here+3.)/9.);
return tone*(Key.rgb*saturate(KeyDir.w)*.95+Top.rgb);
"""


def wave(new):
    m = new('M_Breaker', blend=u.BlendMode.BLEND_MASKED, two_sided=True, tangent_space_normal=False)
    look = Shade.block(m, 'Green water, foam and sky', {
        'P': m.pos(), 'UV': m.uv(), 'Info': m.uv(1), 'Part': m.uv(2), 'V': m.color(), 'N': m.node('VertexNormalWS'), 'Eye': m.node('CameraVectorWS'), 'Clock': m.time(), 'Falls': m.scalar('Falls', 1.),
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Side', 'Haze', 'Zenith')}, WAVE, 3, {'Rough': 1, 'Nrm': 3, 'Lit': 3, 'Hole': 1})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('SPECULAR', m.scalar('Specular', 0.))
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.out('OPACITY_MASK', m.custom('Torn edge, and fades out into the sea', {'Va': (m.color(), 'A'), 'Hole': (look, 'Hole')}, RIM, 1))
    m.save()


def spray(new):
    m = new('M_Spray', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    look = Shade.block(m, 'Sheets of water', {
        'UV': m.uv(), 'Info': m.uv(1), 'V': m.color(), 'Va': (m.color(), 'A'), 'Scene': m.node('SceneDepth'), 'Here': m.node('PixelDepth'),
        **Shade.moods(m, 'Key', 'KeyDir', 'Top')}, SPRAY, 3, {'Soft': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Soft')
    m.save()


def build(new):
    wave(new)
    spray(new)
