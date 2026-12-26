"""M_Street: asphalt, pavers, kerbs and road paint.  M_Ground: lawn, trodden paths, sand and the wet edge of the beach.

M_Street, vertex contract (IslandRoads.cpp): Color.rgb pigment, Color.a baked occlusion, UV0.x surface id (the ESurf numbers M_Clay uses),
UV0.y how much of a lane this asphalt is (wheel tracks, dust), UV1 position along and across the street in cm. Across is measured
from the middle line on asphalt, from the back of the kerb on pavements and from the kerb face on kerb stones. UV2.x lamplight that falls here at night.
Lines and joints are anti-aliased by hand and fade before they get thinner than a pixel.

M_Ground, vertex contract (IslandShore.cpp): UV0.x tiles from the mean waterline, positive on land, UV0.y light and dark of the lawn.
Color is the tone grass roots take, the lawn itself comes from Turf. Wear is a map of the island: R trodden paths, G shade beside walls,
B bald spots, A which grass: below .5 deep and damp, above it dry and golden (Bald and Veld in IslandFlora.cpp).
"""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade, Waves

STREET = """
float3 dX=ddx(P),dY=ddy(P);
float px=max(length(dX),length(dY))+1e-3;
int S=int(UV.x+.5);
float3 n=normalize(N),eye=normalize(Eye);
float2 s=Way,aa=fwidth(Way)*.75+.12;
float3 c=Pig.rgb;
Rough=.86;Spec=.3;Open=Ao;Lit=0;
float hgt=0,porous=1,gloss=0;
float night=Top.a,wet=Side.a;
float drift=T.n2(P.xy*.0046)-.5,mott=T.n2(P.xy*.021+9.)-.5;
float white=0,catch0=.03;                                  // how much snow lies here, how well it shows at night
[branch] if(S==15)                                         // asphalt and its paint
{
    float line0=saturate((T.lum(c)-.22)*4.);
    float grain=T.n3(P*.60)-.5,near=T.see(2.6,px),coarse=T.n2(P.xy*.17)-.5;
    float lane=saturate(UV.y);
    float a=abs(s.y);
    // Two polished tracks in each lane, a darker oil line between them, dust along the kerb.
    float track=(exp(-pow((a-33.)/15.,2.))+exp(-pow((a-86.)/15.,2.)))*lane;
    float oil=exp(-pow((a-59.)/11.,2.))*lane*(.6+.8*T.n2(float2(s.x*.013,P.x*.003+P.y*.004)));
    float dust=smoothstep(96.,119.,a)*lane;
    float busy=(1.-lane)*(T.n2(P.xy*.011)-.5);
    c*=1.+(1.-line0)*(grain*near*.40+coarse*T.see(8.,px)*.12+drift*.17+mott*.10+track*.105-oil*.10+busy*.20);
    c=lerp(c,float3(.17,.165,.15),dust*.34*(1.-line0));
    // Hairline cracks, filled with tar.
    float crack=smoothstep(.010,.0,abs(T.n2(P.xy*.0041+21.)-.5))*step(.52,T.n2(P.xy*.0017+3.))*T.see(5.,px);
    c*=1.-crack*.36*(1.-line0);
    float wear=smoothstep(.60,.78,T.n3(P*.13))*T.see(8.,px)*.55+track*0.;
    c=lerp(c,float3(.12,.125,.13),line0*wear*.6);c*=1.-line0*(.05+.10*saturate(coarse+.2));
    hgt=grain*near*.7*(1.-line0*.6);Rough=lerp(.86,.80,track)-line0*.12;
    // Ploughed and driven clear: dark wheel tracks, packed snow between them, more towards the kerb.
    float bank0=smoothstep(88.,118.,a)*lane,free0=smoothstep(.16,.52,track+(T.n2(float2(s.x*.012,s.y*.06))-.5)*.35);
    float packed=lerp(.16+.30*smoothstep(.50,.66,T.n2(P.xy*.007)*.6+T.n2(P.xy*.031)*.4),.62*(1.-free0),lane)*(.82+.36*T.n2(P.xy*.045));
    white=saturate(max(packed*(1.-line0*.45),smoothstep(.55,.72,bank0*.66+T.n2(P.xy*.034)*.34+T.n2(P.xy*.009)*.12)));
    catch0=.028+line0*.21;
    gloss=1.;
}
else [branch] if(S==18)                                    // pavers, 50 x 25 cm, laid in running bond
{
    const float2 size=float2(50.,25.);
    float2 q=s/size;float row=floor(q.y);q.x+=.5*fmod(abs(row),2.);
    float2 k=floor(q),f=(q-k)*size,e=min(f,size-f);
    float2 joint2=1.-smoothstep(.55,.55+aa,e);
    joint2*=saturate(float2(size.x,size.y)/max(aa*7.,1e-3)-.6);
    float joint=max(joint2.x,joint2.y);
    float id=T.h(int3(int2(k),3)),id2=T.h(int3(int2(k),8)),a=T.see(18.,px);
    // Mostly one calm grey, now and then a warmer or a darker stone.
    c*=1.+(id-.5)*.13*a+drift*.07+mott*.05;
    c=lerp(c,c*float3(1.05,.985,.90),step(.80,id2)*a*.8);
    float grain=T.n3(P*.55)-.5,near=T.see(2.8,px);
    c*=1.+grain*near*.10;
    c*=1.-joint*.36;
    float stain=smoothstep(.66,.80,T.n2(P.xy*.031+40.));c*=1.-stain*.06;
    hgt=grain*near*.35-joint*1.1+(id-.5)*.25*a;Rough=.82;
    // Trodden free in the middle, white at the back and along the kerb.
    white=smoothstep(.44,.60,T.n2(P.xy*.007+5.)*.45+T.n2(P.xy*.03)*.35+smoothstep(34.,62.,s.y)*.34+smoothstep(16.,2.,s.y)*.22);gloss=.8;catch0=.045;
}
else [branch] if(S==2)                                     // granite kerb, a joint every metre
{
    float f=abs(frac(s.x/100.)-.5)*100.;
    float joint=smoothstep(49.2-aa.x,49.7,f)*saturate(14./max(aa.x,1e-3)*.1);
    float grain=T.n3(P*.62)-.5,near=T.see(3.,px);
    c*=1.+grain*near*.20+mott*.07;c*=1.-joint*.45;
    float scuff=smoothstep(.62,.8,T.n2(float2(s.x*.03,P.z*.2+P.x*.01)))*(1.-saturate(n.z));c*=1.-scuff*.25;
    hgt=grain*near*.5-joint;Rough=.78;gloss=.7;white=smoothstep(.35,.6,T.n2(P.xy*.008+5.))*saturate(n.z*2.-1.);catch0=.05+.11*saturate(n.z*2.-.6);
}
else [branch] if(S==8)                                     // yellow warning studs at a crossing
{
    float2 q=frac(s/8.)-.5;float d=length(q)*8.;float near=saturate(8./max(max(aa.x,aa.y)*3.,1e-3)-.6);
    float stud=1.-smoothstep(2.3,2.3+max(aa.x,aa.y),d);
    c*=lerp(1.,lerp(.80,1.10,stud),near);hgt=stud*near*.8;Rough=.6;gloss=.5;white=.25*T.n2(P.xy*.02);
}
else [branch] if(S==4)                                     // cast iron covers and drains
{
    float2 q=abs(frac((s.x+float2(s.y,-s.y))/7.)-.5);
    float near=T.see(6.,px)*step(length(s),200.);
    float rib=step(.30,q.x)*step(.30,q.y);
    c*=1.+(rib-.35)*.55*near+mott*.2;hgt=rib*near*.6;Rough=.46;Spec=.55;porous=.2;gloss=1.;
}
else [branch] if(S==10)                                    // snow the plough has piled up
{
    float lump=T.n3(P*.10)-.5,grit=T.n3(P*.45)-.5;
    c*=1.+lump*.10+grit*T.see(4.,px)*.07;c=lerp(c,c*float3(.70,.72,.74),smoothstep(.55,.75,T.n2(P.xy*.05))*saturate(.9-n.z)*2.);
    hgt=lump*3.+grit*T.see(4.,px)*.8;Rough=.9;porous=.35;catch0=.10;
}
else                                                       // gravel of a road that is being built
{
    float g0=T.n3(P*.16)-.5,g1=T.n3(P*.43)-.5;
    c*=1.+g0*.34*T.see(8.,px)+g1*.34*T.see(3.5,px)+drift*.15;hgt=g0*1.6*T.see(8.,px)+g1*T.see(3.5,px);Rough=.93;
}
// Snow is swept to the sides and trodden grey.
white*=Snow;c=lerp(c,float3(.80,.86,.92)*(1.+mott*.08),white*.92);Rough=lerp(Rough,.88,white);
// After dark paint, kerbs and paving catch what light there is, so the net of streets can be read from far away.
Lit+=c*float3(.70,.86,1.12)*catch0*night*(1.-.5*saturate(Lit0.x*Lamps));
// Lamplight.
float shine=saturate(Lit0.x)*Lamps;
Lit+=c*float3(1.,.66,.34)*shine*(.55+.45*saturate(Lit0.x))*Warm;
// Rain: darker, glossy, with puddles in the gutter and in the tracks.
float3 r=reflect(-eye,n);
float3 mirror=r.z>0?lerp(Haze.rgb,Zenith.rgb,1.-exp(-r.z*3.6)):Haze.rgb;
float fres=pow(1.-saturate(dot(n,eye)),5.);
[branch] if(wet>.01)
{
    float gutter=S==15?smoothstep(92.,116.,abs(s.y))*saturate(UV.y)*.24:0.;
    float pool=n.z>.9&&(S==15||S==18)?smoothstep(.60,.69,T.n2(P.xy*.0105+3.)*.72+T.n2(P.xy*.031)*.28+gutter):0.;
    c*=lerp(1.,.60,wet*porous*(1.-white));
    Rough=lerp(Rough,lerp(.36,.05,pool),wet*.88*gloss);Spec=lerp(Spec,.5,wet);
    float ring=0;
    [branch] if(pool>.02&&px<4.&&Air.z>.5)
    {
        [unroll] for(int i=0;i<2;i++)
        {
            float2 q=P.xy/(34.+i*15.)+i*3.7;float2 k=floor(q),f=frac(q)-.5;
            float id=T.h(int3(int2(k),40+i)),age=frac(Clock*(.9+id*.5)+id*7.);
            float2 at=(float2(T.h(int3(int2(k),44+i)),id)-.5)*.5;
            float r0=length(f-at),w0=age*.42;
            ring+=sin(saturate(1.-abs(r0-w0)*13.)*3.14159)*(1.-age)*(r0<w0?1.:-.6);
        }
    }
    hgt*=1.-pool*wet;
    Lit+=mirror*wet*(pool*(.12+.5*fres)*(1.+ring*1.6)+.014+.14*fres);
}
// A typhoon turns the streets into brooks: a skin of water runs along the asphalt, faster and whiter in the gutters.
float flood=saturate(Under.a)*(1.-white);
[branch] if(flood>.01&&n.z>.8&&(S==15||S==18||S==4))
{
    float2 f=S==15?s:float2(dot(P.xy,float2(.82,.57)),dot(P.xy,float2(-.57,.82)));
    float gut=S==15?smoothstep(38.,112.,abs(f.y)):.22,run=Clock*170.,warp=(T.n2(f*.008+5.)-.5)*64.;
    float a1=T.n2(float2((f.x-run)*.0105,(f.y+warp)*.050)),a2=T.n2(float2((f.x-run*1.4)*.026,(f.y+warp)*.11)+7.);
    float skin=a1*.6+a2*.4,crest=smoothstep(.52,.76,skin),thread=smoothstep(.56,.70,a2)*smoothstep(.40,.64,a1);
    // Shallow waves come down the street one after the other.
    float roll=frac((f.x-run*1.25)*.0042+(T.n2(f*.012+3.)-.5)*.55);roll=smoothstep(0.,.08,roll)*smoothstep(.36,.08,roll);
    float cover=flood*(.60+.40*gut);
    c=lerp(c,c*.60+float3(.026,.044,.054),cover*.75);c=lerp(c,float3(.52,.61,.66),saturate(thread*(.22+.62*gut)+roll*(.18+.34*skin)+crest*.20)*cover);Rough=lerp(Rough,.08,cover);Spec=lerp(Spec,.5,cover);
    hgt=hgt*(1.-cover)+(skin-.5)*cover*3.4*T.see(14.,px);
    Lit+=mirror*cover*(.08+.30*crest+.45*roll*(.4+.6*skin)+.5*fres)+mirror*thread*cover*(.15+.55*gut);
}
float2 dh=float2(ddx(hgt),ddy(hgt));
float3 r1=cross(dY,n),r2=cross(n,dX);
float det=dot(dX,r1);
float3 slope=(dh.x*r1+dh.y*r2)*sign(det)/max(abs(det),1e-4);
slope*=min(1.,.6/max(length(slope),1e-4));
Nrm=normalize(n-slope);
return saturate(c);
"""


def street(new):
    m = new('M_Street', tangent_space_normal=False)
    pigment = m.color()
    look = Shade.block(m, 'Street surfaces', {
        'Pig': pigment, 'Ao': (pigment, 'A'), 'P': m.pos(), 'UV': m.uv(), 'Way': m.uv(1), 'N': m.node('VertexNormalWS'), 'Eye': m.node('CameraVectorWS'),
        'Snow': m.scalar('Snow', 0.), 'Lit0': m.uv(2), 'Lamps': m.scalar('Lamps', 0.), 'Warm': m.scalar('Warm', .9), 'Clock': m.time(), **Shade.moods(m, 'Top', 'Side', 'Under', 'Haze', 'Zenith', 'Air')},
        STREET, 3, {'Rough': 1, 'Spec': 1, 'Open': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('SPECULAR', look, 'Spec')
    m.out('AMBIENT_OCCLUSION', look, 'Open')
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.save()


GROUND = """
float3 dX=ddx(P),dY=ddy(P);
float px=max(length(dX),length(dY))+1e-3;
float Coast=UV.x,wet=Side.a;
float3 n=normalize(N),eye=normalize(Eye);
float big=T.n2(P.xy*.0019)-.5,mid=T.n2(P.xy*.0071+40.)-.5;
float2 q=float2(P.x*.94+P.y*.34,P.y*.94-P.x*.34);
float dab=T.n2(q*float2(.021,.075)+mid*3.)-.5,blade=T.n2(q*float2(.06,.32)+dab*4.)-.5;
float near=T.see(6.,px),fine=T.see(3.,px),crumb=T.n3(P*.21)*.6+T.n3(P*.52)*.4-.5;
Rough=.93;Spec=.2;Lit=0;
float hgt=0,film=0,drink=1.,pool=0,rim=0;
// ---- lawn, and the paths people have trodden into it ----
float edge=Coast+(T.n2(P.xy*.0085)-.5)*.44+(T.n2(P.xy*.037)-.5)*.13;
float grassy=smoothstep(1.40,1.47,edge);
float3 c=0;
[branch] if(grassy>.001)
{
    float3 lawn=Turf.rgb*(1.+UV.y)*(1.+big*float3(.34,.17,.05)+mid*float3(.22,.15,.12)+dab*T.see(22.,px)*float3(.16,.15,.1)+blade*near*.22);
    lawn*=lerp(1.,float3(1.24,1.03,.72),smoothstep(2.15,1.5,edge)*.55*(1.-Snow));
    // Patches of clover and moss keep big meadows from looking printed.
    float moss=smoothstep(.60,.72,T.n2(P.xy*.0046+70.)*.66+T.n2(P.xy*.017+3.)*.34);
    lawn*=lerp(1.,float3(.80,.95,.86),moss*.55*(1.-Snow));
    // Whole fields lean towards gold or towards deep green, as the plants on them do.
    float veld=(Wear.a*2.-1.)*(1.-Snow);
    lawn*=lerp(float3(1,1,1),veld>0?float3(1.15,1.03,.74):float3(.76,.94,.86),abs(veld)*.52);
    lawn*=1.-Wear.g*.20;
    float trod=Wear.r+(T.n2(P.xy*.034)-.5)*.34*saturate(Wear.r*5.)+(T.n2(P.xy*.11)-.5)*.10*saturate(Wear.r*5.);
    float bald=Wear.b+((T.n2(P.xy*.024+5.)-.5)*.70+(T.n2(P.xy*.083+15.)-.5)*.34)*smoothstep(.0,.25,Wear.b);
    bald=smoothstep(.46,.62,bald);
    float path=max(smoothstep(.26,.36,trod),bald);
    lawn=lerp(lawn,lawn*lerp(float3(1.22,1.02,.66),1.,Snow),smoothstep(.02,.28,trod)*.7);
    float pebble=T.n3(P*.34)-.5;
    float3 earth=float3(.640,.500,.310)*(1.+mid*.16+crumb*near*.20+smoothstep(.22,.36,pebble)*fine*.35);
    earth=lerp(earth,float3(.70,.74,.78)*(1.+crumb*near*.1),Snow*.75);
    earth*=1.-.18*smoothstep(.50,.30,trod)*(1.-bald);
    // Grit and small stones lie in it, darker crumbs between them.
    float2 cellP=P.xy/9.;float2 k0=floor(cellP);float2 at0=k0+.5+(float2(T.h(int3(int2(k0),61)),T.h(int3(int2(k0),62)))-.5)*.6;
    float r0=.10+.26*T.h(int3(int2(k0),63)),d0=length(cellP-at0),chip=(1.-smoothstep(r0*.75,r0,d0))*step(.62,T.h(int3(int2(k0),64)))*T.see(6.,px);
    earth=lerp(earth,float3(.60,.57,.50)*(1.+(T.h(int3(int2(k0),65))-.5)*.5+(at0.x-cellP.x)*.5),chip*(1.-Snow));
    c=lerp(lawn,earth,path);
    hgt=lerp(crumb*near*.5,crumb*near*.7+pebble*fine*.5-path*1.4,path);
    drink=lerp(.86,.66,path);hgt+=chip*path*1.3;
    // Rain stands in the hollows, most of all where nothing grows.
    [branch] if(wet>.02)
    {
        float low=T.n2(P.xy*.0068+31.)*.66+T.n2(P.xy*.027+3.)*.34+path*.12;pool=smoothstep(.70,.76,low)*smoothstep(.985,.996,n.z)*wet*(1.-Snow);
        rim=smoothstep(.62,.70,low)*wet*(1.-Snow);
    }
}
// ---- sand ----
[branch] if(grassy<.999)
{
""" + Waves.WAVES.replace('\n', '\n    ') + """
    float soft=T.n2(P.xy*.0043+60.);
    float3 sand=float3(.905,.765,.510)*(1.+big*.10+mid*.09);
    sand=lerp(sand,sand*float3(.93,.87,.77),smoothstep(.45,.75,soft)*.6);
    sand*=1.+crumb*near*.13+(T.n3(P*.71)-.5)*fine*.12;
    sand*=1.-.15*smoothstep(1.24,1.42,edge);              // grass throws a little shade
    // Along the shore and away from it, in cm. The seam of the angle lies behind the hills.
    float2 e=(P.xy-Isle.xy)/Isle.zw;
    float along=atan2(-e.y,-e.x)*(Isle.z+Isle.w)*.5,across=Coast*500.;
    // Where the last wave reached, and how long ago.
    float reach0=(P.z-Level)/max(swellTall,.5);
    float gone=3.14159-asin(clamp(reach0,-.999,.999));
    float since=fmod(swellPhase-gone+6283.1853,6.28319)/1.02;
    float under=step(reach0,sin(swellPhase));
    float swept=1.-smoothstep(.90,1.,reach0);
    film=max(under,swept*exp(-since*.62));
    float damp=1.-smoothstep(9.,17.,P.z+(soft-.5)*9.+mid*5.);
    float moist=saturate(max(damp*.62,1.-smoothstep(Level+swellTall*.8,Level+swellTall+7.,P.z+mid*4.)));
    // Wind has combed the dry sand.
    float comb=sin((across+T.n2(P.xy*.011)*26.+T.n2(P.xy*.0032)*70.)*6.28318/18.);
    float zone=smoothstep(.44,.60,T.n2(P.xy*.0037+8.))*smoothstep(1.28,1.,Coast)*(1.-moist)*T.see(18.,px);
    sand*=1.+comb*.05*zone;hgt=crumb*near*1.1+comb*.55*zone;
    // Footprints, one trail every few steps up the beach.
    [branch] if(px<4.5&&Coast>.02&&Coast<1.4)
    {
        float lane=(across+T.n2(float2(along*.0023,3.))*150.)/135.,row=floor(lane),fy=(frac(lane)-.5)*135.;
        float walk=along+T.h(int3(int(row),5,9))*400.,pace=floor(walk/41.);
        float used=step(.50,T.n2(float2(walk*.0011+row*3.7,row*5.1)));
        float2 v=float2((frac(walk/41.)-.5)*41.,fy-(fmod(abs(pace),2.)*2.-1.)*9.);
        float foot=(1.-smoothstep(.70,1.15,length(v/float2(11.5,5.2))))*used*T.see(9.,px)*(1.-swept)*(1.-.5*moist);
        sand*=1.-foot*.20;hgt-=foot*1.5;
    }
    float3 soaked=float3(.555,.385,.205)*(1.+big*.10+mid*.12);
    sand=lerp(sand,soaked,moist*.92);
    sand*=1.-.16*film;
    // What the highest tide left behind: weed, bits of shell.
    float line0=exp(-pow((P.z-18.-(soft-.5)*10.-mid*7.)/3.2,2.))*T.see(8.,px);
    float bits=T.n2(P.xy*float2(.115,.135)+31.);
    sand=lerp(sand,float3(.16,.15,.07),smoothstep(.70,.76,bits)*line0*.75);
    sand=lerp(sand,float3(.93,.90,.84),smoothstep(.27,.22,bits)*line0*.8);
    // A last thread of foam where each wave turned back.
    float turn0=smoothstep(.30,.0,abs(reach0-.78-(T.n2(P.xy*.017)-.5)*.9))*exp(-since*.8)*(1.-under);
    sand=lerp(sand,float3(.90,.94,.93),turn0*smoothstep(.42,.60,T.n2(P.xy*.065)*.6+T.n2(P.xy*.17)*.4)*.8);
    sand=lerp(sand,float3(.78,.83,.88)*(1.+mid*.1),Snow*smoothstep(.45,.62,T.n2(P.xy*.006+9.)*.6+T.n2(P.xy*.023)*.4+smoothstep(.7,1.3,Coast)*.22)*(1.-moist));
    film*=1.-grassy;
    c=lerp(sand,c,grassy);
    drink=lerp(.74,drink,grassy);
    Rough=lerp(Rough,.22,film*.9);Spec=lerp(Spec,.34,film);
}
// ---- rain ----
float3 r=reflect(-eye,n);
float3 mirror=lerp(Haze.rgb,Zenith.rgb,1.-exp(-abs(r.z)*3.6));
float fres=pow(1.-saturate(dot(n,eye)),5.);
Lit+=mirror*film*(.07+.6*fres);
c*=lerp(1.,drink,wet)*(1.-rim*.16);
[branch] if(pool>.01)
{
    float ring=0;
    [branch] if(px<4.&&Air.z>.5)[unroll] for(int i=0;i<2;i++)
    {
        float2 q0=P.xy/(34.+i*15.)+i*3.7;float2 k=floor(q0),f=frac(q0)-.5;float id=T.h(int3(int2(k),40+i)),age=frac(Clock*(.9+id*.5)+id*7.);
        float2 at=(float2(T.h(int3(int2(k),44+i)),id)-.5)*.5;float r1=length(f-at),w0=age*.42;ring+=sin(saturate(1.-abs(r1-w0)*13.)*3.14159)*(1.-age)*(r1<w0?1.:-.6);
    }
    c=lerp(c,c*float3(.42,.44,.46),pool);hgt*=1.-pool;n=normalize(lerp(n,float3(0,0,1),pool));
    Lit+=mirror*pool*(.20+.55*fres)*(1.+ring*1.5);Spec=lerp(Spec,.5,pool);
}
Rough=lerp(lerp(Rough,.45,wet*.8),.06,pool);
Lit+=mirror*wet*(.012+.14*fres);
float2 dh=float2(ddx(hgt),ddy(hgt));
float3 r1=cross(dY,n),r2=cross(n,dX);
float det=dot(dX,r1);
float3 slope=(dh.x*r1+dh.y*r2)*sign(det)/max(abs(det),1e-4);
slope*=min(1.,.6/max(length(slope),1e-4))*(1.-film*.8);
Nrm=normalize(n-slope);
return saturate(c);
"""


def ground(new):
    m = new('M_Ground', tangent_space_normal=False)
    pos = m.pos()
    chart = m.custom('Map of the island', {'P': pos}, 'return (P.xy/500.+32.5)/64.;', 2)
    wear = m.node('TextureSampleParameter2D', parameter_name='Wear', texture=u.load_asset('/Engine/EngineResources/Black'))
    m.link(chart, wear, 'Coordinates')
    look = Shade.block(m, 'Lawn, paths and beach', {
        'P': pos, 'UV': m.uv(), 'N': m.node('VertexNormalWS'), 'Eye': m.node('CameraVectorWS'), 'Clock': m.time(), 'Wear': (wear, 'RGBA'),
        'Turf': m.vector('Turf', .28, .52, .12), 'Isle': (m.vector('Isle', 4000, 0, 7750, 9250), 'RGBA'), 'Level': m.scalar('Level', 0.), 'Snow': m.scalar('Snow', 0.),
        **Shade.moods(m, 'Side', 'Haze', 'Zenith', 'Wind', 'Air')},
        GROUND, 3, {'Rough': 1, 'Spec': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('SPECULAR', look, 'Spec')
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.save()


def build(new):
    street(new)
    ground(new)
