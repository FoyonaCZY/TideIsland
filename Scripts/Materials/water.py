"""M_Lagoon: the sea around the islands. M_Shimmer: lights of the town mirrored in it at night. M_Wake: foam behind boats.
M_Flood: the skin of water on streets and lots while a king tide stands in them, and the puddles it leaves.

Vertex contract (IslandShore.cpp): UV0.x distance to the mean waterline in tiles, negative at sea, UV0.y height of the sea bed in cm.
Vertex alpha: 1 where the tide may rise, less where a wall or mangroves hold it back, 0 where M_Flood shows it instead. Only matters while Surge is not 0.
The surface is lit like everything else, so boats and quays throw shadows on it. The bottom that shows through the
shallows is painted, not seen: the mesh stays opaque and costs one draw.
"""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade, Waves

SEA = """
float3 dX=ddx(P),dY=ddy(P);
float px=max(length(dX),length(dY))+1e-3;
float Coast=UV.x,away=-UV.x,deep=max(P.z-UV.y,0.);         // tiles from the land, water below in cm
float3 eye=normalize(Eye);
float night=Top.a,gale=saturate((Wind.z-1.05)/1.2),fury=saturate((Wind.z-2.75)/1.3);   // fury: a typhoon, most of all in its gusts
""" + Waves.WAVES + Waves.LACE + """
float s0=sin(swellPhase);
float past=fmod(swellPhase-1.5708+6283.1853,6.28319);      // since the crest went by, 0..2pi
// Wind chop, three sizes that slide over each other.
float2 way=Wind.xy,side=float2(-way.y,way.x),w=float2(dot(P.xy,way),dot(P.xy,side));
float a1=T.n2(w*float2(.0058,.0036)-float2(Clock*.17,0)),a2=T.n2(w*float2(.0125,.0098)+float2(-Clock*.23,Clock*.05)+7.);
float a3=T.n2(w*float2(.034,.025)+float2(-Clock*.42,-Clock*.09)+19.);
float chop=a1*.5+a2*.32+a3*.18-.5;
float hgt=(a1-.5)*lerp(20.,44.,gale)+(a2-.5)*lerp(7.,14.,gale)+(a3-.5)*2.6*T.see(34.,px);
// ---- colour: sand, turquoise, blue ----
float roam=T.n2(P.xy*.0011+3.)-.5,far0=away+roam*2.1*smoothstep(.3,3.,away)+chop*.25;
float3 body=lerp(float3(.255,.790,.690),float3(.030,.545,.575),smoothstep(.10,2.1,far0));
body=lerp(body,float3(.011,.225,.480),smoothstep(1.9,6.8,far0));
body=lerp(body,float3(.015,.110,.330),smoothstep(6.5,15.,far0));
// Meadows of sea grass and pale sand banks under the lagoon. The deeper they lie, the softer they show.
float weed=T.n2(P.xy*.0023+11.)*.62+T.n2(P.xy*.0071)*.27+T.n2(P.xy*.019)*.11;
float mid0=smoothstep(.7,1.7,away)*smoothstep(8.,2.4,away),blur=lerp(.045,.15,smoothstep(1.,5.,away));
body=lerp(body,body*float3(.45,.60,.70),smoothstep(.605-blur,.605+blur,weed)*mid0*.72);
body=lerp(body,float3(.16,.70,.66),smoothstep(.405+blur,.405-blur,weed)*mid0*.36);
// The reef: heads of coral on the floor of the lagoon, in loose gardens. When the water is bad each of them pales at its own moment.
[branch] if(Reef.y>.01&&away>1.&&away<7.5)
{
    float bed=smoothstep(.555,.70,T.n2(P.xy*.0013+41.)*.62+T.n2(P.xy*.0043+8.)*.38)*smoothstep(1.,1.9,away)*smoothstep(7.4,4.6,away)*Reef.y;
    [branch] if(bed>.01)
    {
        float2 q=P.xy+hgt*3.-eye.xy/max(eye.z,.25)*min(deep,90.)*.5;float3 tone=0;float cover=0;
        float knob=T.n2(q*.030+3.)-.5,polyp=T.n2(q*.085+17.)-.5;
        // The rock they grow on.
        body=lerp(body,lerp(float3(.05,.17,.22),float3(.15,.24,.19),saturate(knob*1.4+.5)),smoothstep(.0,.8,bed+knob*.5)*.46*exp(-deep*.004));
        [unroll] for(int i=0;i<3;i++)
        {
            float2 g=q/(i==0?190.:i==1?124.:78.)+i*7.3,k=floor(g);
            float id=T.h(int3(int2(k),51+i)),id2=T.h(int3(int2(k),57+i)),id3=T.h(int3(int2(k),61+i));
            float2 v=g-k-.5-(float2(id2,id3)-.5)*.30;
            float m0=length(v)/(.25+.13*id)+knob*.62+polyp*.22,a0=smoothstep(1.08,.82,m0)*step(.34,id3);
            float n0=polyp*1.3+knob*.4;
            float3 hue=id2<.27?float3(.90,.10,.30):id2<.50?float3(.98,.30,.05):id2<.64?float3(.93,.62,.07):id2<.83?float3(.40,.17,.78):float3(.04,.58,.34);
            float alive=smoothstep(id*.55+.26,id*.55+.40,Reef.x);
            float3 one=lerp(float3(.66,.76,.71),hue,alive)*(.66+.30*smoothstep(1.,.2,m0)+.30*smoothstep(.50,.72,m0)*smoothstep(.98,.80,m0)+n0*.34);
            tone=lerp(tone,one,a0);cover=max(cover,a0);
        }
        float near0=T.see(90.,px);
        float3 seen=lerp(body*(.72+.62*dot(tone,float3(.3,.5,.2))),tone*float3(.62,.92,.95),.34);
        body=lerp(body,seen,cover*smoothstep(.05,.75,bed)*lerp(.38,.74,exp(-deep*.010))*lerp(.22,1.,near0));
    }
}
float clear=exp(-deep*.034);
float see0=smoothstep(.02,.12,clear);
[branch] if(see0>.01)
{
    // The bottom, shifted a little by the waves, with a net of sunlight dancing on it.
    float2 q=P.xy+hgt*2.2-eye.xy/max(eye.z,.25)*deep*.5;
    float ripple=sin((Coast*500.+T.n2(q*.010)*30.)*.30);
    float3 sand=float3(.80,.64,.40)*(1.+(T.n2(q*.012)-.5)*.16+ripple*.05*T.see(20.,px));
    sand=lerp(sand,sand*.72,smoothstep(.70,.82,T.n2(q*.030+5.))*.6);
    float2 k=q*.0125;
    float n1=1.-abs(T.n2(k+Clock*.13+chop*.8)*2.-1.),n2=1.-abs(T.n2(k*1.43-Clock*.15+5.)*2.-1.);
    float web=pow(saturate(n1*n2),6.)*1.9*T.see(70.,px)*smoothstep(1.,9.,deep)*Key.a*(1.-Side.a);
    sand*=1.+web;
    body=lerp(body*(1.+web*.35),sand*float3(.74,1.,.93),clear*.92);
}
float3 c=body;
// ---- swell: light shines through a crest, the back lies in shade ----
float close=exp(-max(away,0.)*.34);
c=lerp(c,float3(.30,.84,.74),smoothstep(.25,1.,s0)*close*.30*smoothstep(.05,.4,away));
c*=1.-smoothstep(.1,1.,-s0)*close*.10;
c*=1.+chop*.22;
// ---- foam ----
float foam=0;
float ragged=T.n2(P.xy*.0105+Clock*.05)-.5;
float strength=lerp(1.,1.25,gale);
[branch] if(away<3.4)
{
    float2 q=P.xy*.0195+float2(T.n2(P.xy*.013),T.n2(P.xy*.013+9.))*1.6+way*Clock*.02;
    float lace=L.at(q);lace=max(lace,L.at(q*2.1+3.)*.72);
    // Breakers: a solid front that opens into threads behind.
    float reach=smoothstep(lerp(1.75,3.2,gale),.55,away+ragged*1.1);
    float roll=saturate(exp(-past*.85)-.06)*reach;
    float front=smoothstep(6.05,6.283,past)*reach;
    foam=smoothstep(.0,.30,max(roll,front)*1.55*strength-(1.-lace)*.92);
    // The edge that runs up the beach and back.
    float rim=saturate(1.-deep/(lerp(9.,21.,saturate(.5+.5*s0))*(.75+ragged*1.1)));
    foam=max(foam,smoothstep(0.,.28,rim*1.55-(1.-lace)*1.05+ragged*.4));
    foam=max(foam*lerp(1.,.16,smoothstep(.85,2.3,away)*(1.-gale)),smoothstep(2.4,.8,deep-ragged*1.6));   // threads dissolve on their way out
}
[branch] if(gale>.02)                                      // white horses: short crests across the wind that tear into threads
{
    float crest=T.n2(w*float2(.0078,.0030)-float2(Clock*.85,0))*.60+T.n2(w*float2(.0190,.0085)-float2(Clock*1.25,0)+3.)*.40;
    float2 q=P.xy*.031+float2(T.n2(P.xy*.012),T.n2(P.xy*.012+9.))*1.5-way*Clock*.32;
    float lace=max(L.at(q),L.at(q*2.2+5.)*.70);
    float cap=smoothstep(.64,.86,crest)*smoothstep(.3,1.3,away);
    foam=max(foam,smoothstep(.05,.62,cap*1.35-(1.-lace)*.95)*gale*.92);
}
[branch] if(fury>.01)                                      // spume torn into long lines, white squalls that race over the water
{
    float line0=T.n2(float2(w.x*.0012-Clock*.95,w.y*.021))*.62+T.n2(float2(w.x*.0028-Clock*1.7,w.y*.047)+9.)*.38;
    float squall=smoothstep(.46,.74,T.n2(w*float2(.00062,.00040)-float2(Clock*.46,0)+31.)*.70+T.n2(w*float2(.0021,.0013)-float2(Clock*1.1,0))*.30);
    float open0=smoothstep(.2,1.4,away);
    foam=max(foam,smoothstep(.55,.80,line0)*(.30+.70*squall)*fury*open0);
    float grain=T.n2(float2(w.x*.0065-Clock*4.2,w.y*.060));
    c=lerp(c,float3(.62,.70,.73),squall*(.22+.46*grain)*fury*open0);
}
c=lerp(c,(T.lum(c)*.85+.030)*float3(.62,.92,1.04),fury*.72);            // no blue is left under this sky
foam=saturate(foam);
c=lerp(c,float3(.90,.955,.955),foam);
// ---- normal, sky and sun ----
[branch] if(Air.z>.4&&px<6.)                               // rain opens rings
{
    [unroll] for(int i=0;i<2;i++)
    {
        float2 q=P.xy/(44.+i*21.)+i*3.7;float2 k=floor(q),f=frac(q)-.5;
        float id=T.h(int3(int2(k),40+i)),age=frac(Clock*(.8+id*.5)+id*7.);
        float2 at=(float2(T.h(int3(int2(k),44+i)),id)-.5)*.5;
        float r0=length(f-at),w0=age*.44;
        hgt+=sin(saturate(1.-abs(r0-w0)*11.)*3.14159)*(1.-age)*1.7;
    }
}
float2 dh=float2(ddx(hgt),ddy(hgt));
float3 up=float3(0,0,1),r1=cross(dY,up),r2=cross(up,dX);
float det=dot(dX,r1);
float3 slope=(dh.x*r1+dh.y*r2)*sign(det)/max(abs(det),1e-4);
slope*=min(1.,.42/max(length(slope),1e-4))*saturate(26./px);
float3 n=normalize(up-slope);
Nrm=normalize(up-slope*.75);
float3 r=reflect(-eye,n);r.z=abs(r.z);
float fres=.025+.80*pow(1.-saturate(dot(n,eye)),5.);
fres*=1.-foam;
float3 sky=lerp(Haze.rgb,Zenith.rgb,1.-exp(-r.z*3.2));
c*=1.-fres;Lit=sky*fres*lerp(1.,.75,Side.a);
// Sun on the water: a soft path of light and single sparkles that blink.
float3 mean=reflect(-eye,up);
float path=pow(saturate(dot(mean,KeyDir.xyz)),lerp(5.,9.,Key.a));
float hot=pow(saturate(dot(r,KeyDir.xyz)),120.);
Lit+=Key.rgb*hot*Sea.a*1.5*(1.-foam);
float unit=15.*exp2(max(0.,ceil(log2(px*5.5/15.))));
float2 g=P.xy/unit+hgt*.04;int2 gk=int2(floor(g));float id=T.h(int3(gk,31)),id2=T.h(int3(gk,33));
float blink=pow(saturate(sin(Clock*(1.1+id2*2.3)+id*63.)),18.);
float2 gf=frac(g)-.5-(float2(id2,frac(id*17.))-.5)*.5;
float dot0=smoothstep(.20,.05,length(gf*float2(1.,1.5)));
float many=(.018+.36*path)*Sea.a*(1.-foam)*smoothstep(.15,.8,away);
Lit+=(Key.rgb*.9+Haze.rgb*.25)*dot0*blink*step(1.-many,frac(id*91.7))*1.5;
c*=lerp(1.,.86,Side.a);
Rough=lerp(lerp(.16,.30,Side.a),.85,foam);
return saturate(c);
"""

LIFT = """
float Coast=UV.x;
""" + Waves.WAVES + """
return float3(0,0,swellTall*sin(swellPhase)-Surge*(1.-Va));
"""

FLOOD_LIFT = """
// UV0.x how much this spot belongs to the sheet, UV0.y height of the ground. Va: how far the tide gets here. Level: the sea now, Surge: how much of it is tide.
return float3(0,0,max(Level-Surge*(1.-Va),UV.y+8.)-P.z);
"""

FLOOD = Waves.LACE + """
float3 dX=ddx(P),dY=ddy(P);
float px=max(length(dX),length(dY))+1e-3;
float deep=Level-Surge*(1.-Va)-UV.y;                        // cm of water, negative where only puddles are left
float2 way=Wind.xy;
float n0=T.n2(P.xy*.0105)-.5,n1=T.n2(P.xy*.035+5.)-.5;
float body=smoothstep(-1.,6.,deep+n0*7.+n1*3.);             // it comes in through the low places first
float pool=Damp*smoothstep(.53,.60,T.n2(P.xy*.0078+3.)*.64+T.n2(P.xy*.023+11.)*.36);
float cover=max(body,pool)*smoothstep(.04,.36,UV.x+n0*.34+n1*.12);
if(cover<.004){Veil=0;return 0;}
// Small ripples that wander with the wind.
float a1=T.n2(P.xy*.0125-way*Clock*.21),a2=T.n2(P.xy*.034+float2(Clock*.33,-Clock*.21)),a3=T.n2(P.xy*.085-way*Clock*.62+7.);
float hgt=((a1-.5)*6.5+(a2-.5)*2.6*T.see(28.,px)+(a3-.5)*.9*T.see(11.,px))*lerp(.25,1.,body);
[branch] if(Air.z>.4&&px<5.)
{
    [unroll] for(int i=0;i<2;i++)
    {
        float2 q=P.xy/(40.+i*19.)+i*3.7;float2 k=floor(q),f=frac(q)-.5;
        float id=T.h(int3(int2(k),40+i)),age=frac(Clock*(.8+id*.5)+id*7.);
        float2 at=(float2(T.h(int3(int2(k),44+i)),id)-.5)*.5;float r0=length(f-at),w0=age*.44;
        hgt+=sin(saturate(1.-abs(r0-w0)*11.)*3.14159)*(1.-age)*1.5;
    }
}
float2 dh=float2(ddx(hgt),ddy(hgt));
float3 up=float3(0,0,1),r1=cross(dY,up),r2=cross(up,dX);
float det=dot(dX,r1);
float3 slope=(dh.x*r1+dh.y*r2)*sign(det)/max(abs(det),1e-4);
slope*=min(1.,.34/max(length(slope),1e-4));
float3 n=normalize(up-slope),eye=normalize(Eye),r=reflect(-eye,n);r.z=abs(r.z);
// The sky lies in it, with its clouds.
float facing=saturate(dot(n,eye)),fres=lerp(.24,.46,saturate(1.-px/9.)*.5+.5)*.62+.60*pow(1.-facing,3.);
float3 sky=lerp(Haze.rgb,Zenith.rgb,1.-exp(-r.z*2.1));
float puff=smoothstep(.50,.66,T.n2(r.xy/(r.z+.2)*1.7+Cloud.xy*.00006+P.xy*.00055))*(1.-Top.a);
sky=lerp(sky,Haze.rgb*1.08+.06,puff*.62);
float thick=saturate(deep/46.)*body;
float3 murk=lerp(float3(.30,.46,.42),float3(.10,.42,.44),thick)*(Top.rgb*.62+Side.rgb*.30+Key.rgb*.42);
float veil=(.16+.54*thick)*cover;
float a0=fres*cover;
float3 c=murk*veil*(1.-a0)+sky*a0;
c+=Key.rgb*pow(saturate(dot(r,KeyDir.xyz)),70.)*1.1*cover*Sea.a;
float2 g=P.xy/22.+hgt*.05;int2 gk=int2(floor(g));float id0=T.h(int3(gk,31)),id1=T.h(int3(gk,33));
float dot0=smoothstep(.20,.05,length((frac(g)-.5-(float2(id1,frac(id0*17.))-.5)*.5)*float2(1.,1.5)));
c+=(Key.rgb*.8+Haze.rgb*.25)*dot0*pow(saturate(sin(Clock*(1.1+id1*2.3)+id0*63.)),18.)*step(.972,frac(id0*91.7))*body*Sea.a*T.see(16.,px);
// A thread of foam where it creeps forward.
float rim=smoothstep(0.,2.4,deep+n0*7.+n1*3.)*smoothstep(8.,3.,deep+n0*7.+n1*3.)*smoothstep(.36,.62,T.n2(P.xy*.075+Clock*.12)*.6+T.n2(P.xy*.17-Clock*.09)*.4)*smoothstep(.1,.4,UV.x);
float3 white=float3(.90,.955,.955)*(Key.rgb*saturate(KeyDir.w)+Top.rgb);
Veil=saturate(veil*(1.-a0)+a0);
// Threads of foam where it meets the open sea.
float seam=UV.x+n0*.5+n1*.2;
[branch] if(seam<1.&&UV.x<.98&&body>.02)
{
    float2 q=P.xy*.0195+float2(T.n2(P.xy*.013),T.n2(P.xy*.013+9.))*1.6+way*Clock*.02;float lace=L.at(q);lace=max(lace,L.at(q*2.1+3.)*.72);
    rim=max(rim,smoothstep(.05,.40,smoothstep(.0,.30,seam)*smoothstep(1.,.45,seam)*1.35-(1.-lace)*.95)*body*1.6);
}
c=lerp(c,white,saturate(rim*.55));Veil=lerp(Veil,1.,saturate(rim*.55));
return max(c,0.);
"""

SHIMMER = """
// A lamp's image on moving water: a column of light, torn into streaks that slide sideways.
// UV0.x along the column (0 below the lamp, 1 at its end), UV0.y -1..1 across. UV1 its length in cm and a seed.
float wave=sin(P.x*.045+P.y*.031+Clock*2.1)*.5+sin(P.y*.083-P.x*.022-Clock*2.9)*.35;
float y=UV.y+wave*(.15+.35*UV.x);
float bar=T.n2(float2(UV.x*Info.x*.055-Clock*.9,UV.y*.6+Info.y));
float tear=smoothstep(.34,.62,bar+(1.-UV.x)*.16);
float body=pow(saturate(1.-abs(y)),1.8)*pow(saturate(1.-UV.x),1.15)*smoothstep(0.,.03,UV.x);
return V.rgb*body*tear*Amount*lerp(1.,.55,Side.a);
"""

WAKE = """
// UV0.x age 0..1, UV0.y -1..1 across. Churned water behind the stern, then two arms that run apart and fall to threads.
""" + Waves.LACE + """
// UV1.y half width in cm, for froth of the same size behind a jet ski and behind a ferry.
float age=saturate(UV.x),side=abs(UV.y),rough=T.n2(P.xy*.034)*.6+T.n2(P.xy*.083)*.4-.5;
float2 warp=float2(T.n2(P.xy*.015),T.n2(P.xy*.015+9.))*1.8;
float lace=max(L.at(P.xy*.045+warp),L.at(P.xy*.021+warp*.6+4.)*.85);
float out0=saturate((1.-side)*Info.y/26.);                   // frays out at the rim
float churn=smoothstep(.55,.02,age+rough*.18)*smoothstep(1.,.35,side+rough*.5);
float arm=smoothstep(.45,.78,side+rough*.12)*smoothstep(.85,.22,age);
float f=max(churn*lerp(1.05,1.35,saturate(Info.y/110.)),max(arm*.62,smoothstep(1.,.2,side)*(1.-age)*.50))*out0;
Soft=saturate(smoothstep(.12,.62,f+rough*.35-(1.-lace)*lerp(.40,.86,smoothstep(.0,.35,age)))*smoothstep(1.,.62,age)*Va*.94);
return float3(.90,.955,.955)*(Key.rgb*saturate(KeyDir.w)+Top.rgb);
"""


def wake(new):
    m = new('M_Wake', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    look = Shade.block(m, 'Foam behind a boat', {'P': m.pos(), 'UV': m.uv(), 'Info': m.uv(1), 'Va': (m.color(), 'A'), **Shade.moods(m, 'Key', 'KeyDir', 'Top')}, WAKE, 3, {'Soft': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Soft')
    m.save()


def sea(new):
    m = new('M_Lagoon', tangent_space_normal=False)
    look = Shade.block(m, 'Sand, turquoise, foam and sky', {
        'P': m.pos(), 'UV': m.uv(), 'Eye': m.node('CameraVectorWS'), 'Clock': m.time(),
        'Reef': (m.vector('Reef', .8, 0, 0, 0), 'RGBA'),
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Side', 'Haze', 'Zenith', 'Sea', 'Wind', 'Air')},
        SEA, 3, {'Rough': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('SPECULAR', m.scalar('Specular', .3))
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    still = m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'Swell', {'P': still, 'UV': m.uv(), 'Clock': m.time(), 'Wind': Shade.mood(m, 'Wind'), 'Va': (m.color(), 'A'), 'Surge': m.scalar('Surge', 0.)}, LIFT))
    m.save()


def flood(new):
    m = new('M_Flood', unlit=True, blend=u.BlendMode.BLEND_ALPHA_COMPOSITE)
    held = {'UV': m.uv(), 'Va': (m.color(), 'A'), 'Level': m.scalar('Level', 0.), 'Surge': m.scalar('Surge', 0.)}
    look = Shade.block(m, 'Sky on a skin of water', {
        'P': m.pos(), 'Eye': m.node('CameraVectorWS'), 'Clock': m.time(), 'Damp': m.scalar('Damp', 0.), **held,
        **Shade.moods(m, 'KeyDir', 'Key', 'Top', 'Side', 'Haze', 'Zenith', 'Sea', 'Wind', 'Air', 'Cloud')}, FLOOD, 3, {'Veil': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Veil')
    still = m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'As high as the tide, never below the ground', {'P': still, **held}, FLOOD_LIFT))
    m.save()


def shimmer(new):
    m = new('M_Shimmer', unlit=True, blend=u.BlendMode.BLEND_ADDITIVE, two_sided=True)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Broken reflection', {
        'V': m.color(), 'UV': m.uv(), 'P': m.pos(), 'Clock': m.time(), 'Info': m.uv(1),
        'Amount': m.scalar('Amount', 0.), 'Side': Shade.mood(m, 'Side')}, SHIMMER))
    m.save()


def build(new):
    sea(new)
    flood(new)
    shimmer(new)
    wake(new)
