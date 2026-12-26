"""M_Clay: every painted solid. UV0.x says what it is made of (ESurf), the tangent says which way the grain runs.

Detail is computed from the world position and disappears once it would be smaller than about two pixels,
so close views show stucco, planks, asphalt grain and rooms behind glass while far views stay calm.
Also here: M_Lantern (lamp glow) and M_Silhouette (translucent previews).
"""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

SURFACE = """
float3 dX=ddx(P),dY=ddy(P);
float px=max(length(dX),length(dY))+1e-3;                // world size of one pixel
int S=int(UV.x+.5);
float3 n=normalize(N),eye=normalize(Eye);
float3 t=Tan-n*dot(Tan,n);
t=dot(t,t)>.05?normalize(t):normalize(abs(n.z)<.9?float3(-n.y,n.x,0):float3(1,0,0)-n*n.x);
float3 b=cross(n,t);
float2 g=float2(dot(P,t),dot(P,b));                      // along and across the grain
bool wall=abs(n.z)<.8;
float3 side=wall?normalize(float3(-n.y,n.x,0)):float3(1,0,0);
float2 w=wall?float2(dot(P,side),P.z):P.xy;              // level and upright on walls, plan on flats
float3 c=Pig.rgb;
Rough=.84;Metal=0;Spec=.5;Open=Ao;Lit=0;
float hgt=0,porous=1;
float3 lean=0;
float soft=T.n3(P*.0057)*.65+T.n3(P*.019+7.)*.35-.5;
c*=1.+soft*float3(.075,.06,.045);
float night=Top.a;
// What a mirror would see: haze at the horizon, blue above, warm ground below.
float3 r=reflect(-eye,n);
float puff=smoothstep(.52,.72,T.n2(r.xy/(abs(r.z)+.25)*2.3+Cloud.xy*.00006))*saturate(r.z*4.)*(1.-night);
float3 mirror=r.z>0?lerp(lerp(Haze.rgb,Zenith.rgb,1.-exp(-r.z*3.6)),Haze.rgb*1.08+.06,puff*.7):lerp(Haze.rgb,Under.rgb*.8,saturate(-r.z*4.));
float facing=saturate(dot(n,eye));
float fres=pow(1.-facing,5.);

[branch] if(S==0||S==18)                                 // painted stucco and concrete
{
    float grit=T.n3(P*.62)-.5,near=T.see(3.,px);
    float mott=T.n3(P*.047)-.5;
    float run=wall?T.n2(float2(w.x*.06,w.y*.0035))-.5:0; // rain has run down here
    c*=1.+grit*near*(S==18?.06:.035)*Grit+mott*T.see(30.,px)*(S==18?.11:.03)+run*T.see(24.,px)*(S==18?.07:.03);
    hgt=grit*near*(S==18?.36:.18);
    [branch] if(S==18){float pore=T.n3(P*.37+11.);c*=1.-smoothstep(.77,.88,pore)*T.see(4.,px)*.13;}
}
else [branch] if(S==1)                                   // timber and decking
{
    float wob=T.n2(g*float2(.006,.035))*4.;
    float ring=T.n2(float2(g.x*.011,g.y*.17+wob));
    float fib=T.n2(float2(g.x*.045,g.y*1.15+wob*3.));
    float ra=T.see(11.,px),fa=T.see(2.2,px);
    c*=1.+(ring-.5)*ra*.3+(fib-.5)*fa*.26;
    c=lerp(c,c*float3(.6,.5,.44),smoothstep(.74,.92,ring)*ra*.4);
    hgt=(ring-.5)*ra*1.1+(fib-.5)*fa*.5;Rough=.74;
}
else [branch] if(S==2)                                   // stone
{
    float mott=T.n3(P*.045)*.6+T.n3(P*.13)*.4-.5,near=T.see(3.4,px);
    c*=1.+mott*T.see(20.,px)*float3(.17,.16,.14);
    c=lerp(c,c*.6,smoothstep(.70,.84,T.n3(P*.44))*near*.55);
    c=lerp(c,c*1.25+.04,smoothstep(.74,.88,T.n3(P*.57+31.))*near*.5);
    hgt=mott*T.see(20.,px)*2.2+(T.n3(P*.3)-.5)*near*.8;Rough=.9;
}
else [branch] if(S==3)                                   // woven cloth, awnings
{
    float2 q=g*1.7*3.14159;float weave=sin(q.x)*sin(q.y);
    c*=1.+weave*T.see(2.4,px)*.09+(T.n3(P*.05)-.5)*.09;
    c+=c*pow(1.-facing,3.)*.22;
    Lit=c*Key.rgb*saturate(-dot(n,KeyDir.xyz))*.16;      // sun shining through
    Rough=.96;Spec=.42;
}
else [branch] if(S==4)                                   // bare or brushed metal
{
    float line0=T.n2(float2(g.x*.012,g.y*1.3))-.5,a=T.see(2.2,px);
    c*=1.+line0*a*.16;Rough=.36+line0*a*.2;Metal=.5;porous=.2;
    Lit=mirror*c*(.10+.5*fres);
}
else [branch] if(S==5)                                   // leaves
{
    c*=1.+(T.n3(P*.045)-.5)*float3(.26,.16,.1)*T.see(30.,px);
    Rough=.72;Spec=.2;
}
else [branch] if(S==6)                                   // soil, sand and lawn
{
    float green=saturate((c.g-c.r)*7.);
    float crumb=T.n3(P*.21)*.6+T.n3(P*.52)*.4-.5,near=T.see(6.,px);
    float2 q=float2(P.x*.94+P.y*.34,P.y*.94-P.x*.34);
    float big=T.n2(P.xy*.0019)-.5,mid=T.n2(P.xy*.0071+40.)-.5;
    float dab=T.n2(q*float2(.021,.075)+mid*3.)-.5,blade=T.n2(q*float2(.06,.32)+dab*4.)-.5;
    float3 lawn=c*(1.+big*float3(.34,.17,.05)+mid*float3(.22,.15,.12)+dab*T.see(22.,px)*float3(.16,.15,.1)+blade*T.see(6.,px)*.22);
    float3 dirt=c*(1.+mid*.07+dab*T.see(22.,px)*.05+crumb*near*.16);
    c=lerp(dirt,lawn,green);hgt=crumb*near*lerp(1.1,.5,green);Rough=.93;Spec=.2;
}
else [branch] if(S==7)                                   // skin
{
    Open=max(Open,.62);Rough=.6;Spec=.35;
    Lit=c*(Side.rgb+Under.rgb)*float3(.17,.095,.07);     // light that travels under the skin
}
else [branch] if(S==8)                                   // glazed tile
{
    float shade=T.n3(P*.034)-.5,streak=T.n2(float2(g.x*.09,g.y*.09)*float2(1.,.2))-.5;
    c*=1.+shade*.2+streak*T.see(20.,px)*.08;Rough=.42;porous=.3;
    Lit=mirror*(.035+.4*fres);
}
else [branch] if(S==9)                                   // brick, running bond
{
    float2 q=w/float2(34.,14.);float row=floor(q.y);q.x+=fmod(abs(row),2.)*.5;
    float2 f=frac(q)*float2(34.,14.);float id=T.h(int3(int(floor(q.x)),int(row),3));
    float2 e=min(f,float2(34.,14.)-f);float joint=1.-smoothstep(.4,1.2+px*.5,min(e.x,e.y));
    float a=T.see(12.,px)*(wall?1.:.6);
    c*=1.+(id-.5)*float3(.34,.28,.26)*a+(T.n3(P*.3)-.5)*T.see(5.,px)*.12;
    c=lerp(c,lerp(c,float3(.66,.62,.56),.5),joint*a*.8);hgt=-joint*a*1.2;Rough=.88;
}
else [branch] if(S==10||S==11||S==12)                    // straw, hair and fur
{
    float2 q=S==10?g*float2(.03,.8):S==11?float2(atan2(n.y,n.x)*22.,P.z*.06):float2(dot(P.xy,float2(.5,.5)),P.z*.18);
    float s=T.n2(q)-.5,a=T.see(S==10?2.6:3.5,px);
    c*=1.+s*a*(S==10?.44:.26);
    if(S==11)c+=c*smoothstep(.22,0.,abs(n.z-.52))*.35;   // soft band of light round the head
    c+=c*pow(1.-facing,3.)*.16;Rough=S==11?.58:.9;Spec=.42;
}
else [branch] if(S==13)                                  // neon, LED, lit signs
{
    Lit=(c*lerp(.45,1.75,night)+c*c*night*.35)*Power;c*=.5;Rough=.4;
}
else [branch] if(S==14)                                  // glass: sky outside, a room behind
{
    float3 seen=mirror,tint=c;
    [branch] if(wall&&UV.y>.5)                           // a window drawn by the building kit: it says how big it is and where on it we are
    {
        float code=floor(UV.y+.5),wide=floor(code/32.);
        float2 size=float2(wide,code-wide*32.)*10.,q=Pig.rg*size;
        int who=int(Pig.b*255.+.5);
        float id=T.h(int3(who,3,5)),id2=T.h(int3(who,8,9)),id3=T.h(int3(who,2,12)),id4=T.h(int3(who,7,21));
        // The room is larger than its window, so that wall, floor and ceiling show at a slant.
        float sill=size.y>115.?0.:46.;
        float3 room=float3(size.x+60.+id*50.,size.y+sill+24.,(size.y>115.?96.:78.)+id2*34.);     // shallow: from above one sees what stands along the back wall, not only floor
        float2 off=float2(22.+id*(room.x-size.x-44.),sill);
        float3 d=float3(dot(-eye,side),-eye.z,max(dot(eye,n),.06));
        float2 from=q+off;
        float2 wallT=(step(0.,d.xy)*room.xy-from)/(abs(d.xy)<.001?.001:d.xy);
        float zT=room.z/d.z,hit=min(min(wallT.x,wallT.y),zT);
        float3 at=float3(from,0.)+d*hit;                 // in centimetres, from the lower left corner of the room
        float3 paint=id2<.26?float3(.70,.60,.44):id2<.44?float3(.30,.50,.50):id2<.60?float3(.70,.36,.26):id2<.78?float3(.76,.68,.54):float3(.32,.42,.62);
        bool back=hit==zT,flat0=!back&&hit==wallT.y;
        float3 inside=back?paint:flat0?(d.y>0?float3(.84,.84,.80):float3(.36,.19,.09)):paint*.74;
        if(flat0&&d.y<0)                                 // boards, and a rug under the table
        {
            inside*=.82+.34*T.h(int3(int(floor(at.x/15.)),3,who));
            float2 rug=abs(float2(at.x/room.x-.5,at.z/room.z-.55));if(max(rug.x*1.1,rug.y)<.27)inside=lerp(float3(.52,.10,.07),float3(.05,.20,.32),step(.5,id3))*(max(rug.x*1.1,rug.y)>.23?2.2:1.);
        }
        if(back)
        {
            float cell=floor(at.x/46.),u=frac(at.x/46.),kind=T.h(int3(int(cell),who,7)),high=lerp(46.,112.,kind);
            float3 wood=kind>.66?float3(.26,.12,.06):kind>.33?float3(.80,.80,.76):float3(.09,.18,.25);
            if(at.y<high&&kind>.18&&u>.04&&u<.96)inside=wood*(frac(at.y/24.)<.08||abs(u-.5)<.02?.68:1.);                       // cupboards and a chest of drawers
            else if(at.y<high+13.&&kind>.18&&abs(u-.5)<.16)inside=lerp(float3(.88,.32,.10),float3(.10,.36,.14),step(.5,frac(kind*7.)));   // something stands on them
            float2 frame=abs(float2(at.x-room.x*(.35+.3*id4),at.y-room.y*.70))/float2(24.,16.);float edge=max(frame.x,frame.y);
            if(edge<1.&&at.y>high)inside=edge>.84?float3(.22,.24,.26):lerp(float3(.10,.42,.60),float3(.92,.55,.16),saturate(frame.y+id3-.5));  // a picture
        }
        // Halfway in stands a sofa, a table with its lamp, or a plant: seen against the wall it gives the room its depth.
        float half0=room.z*.52;float3 there=float3(from,0.)+d*(half0/d.z);
        if(half0/d.z<hit)
        {
            float2 k=float2(there.x-room.x*(.32+.36*id4),there.y);float which=T.h(int3(who,11,4));float3 stuff=which<.25?float3(.60,.14,.08):which<.45?float3(.05,.30,.32):which<.62?float3(.80,.50,.10):float3(.62,.60,.54);
            if(which<.62){if(k.y<40.&&abs(k.x)<40.&&(k.y<24.||abs(k.x)<36.))inside=stuff*(k.y>22.?.8:abs(k.x)>30.?1.15:abs(k.x)<1.?.6:1.);}
            else if(which<.84){if(abs(k.x)<30.&&k.y>34.&&k.y<38.)inside=float3(.70,.46,.22);else if(abs(abs(k.x)-26.)<1.8&&k.y<35.)inside=float3(.40,.24,.10);else if(length((k-float2(12.,46.))*float2(1.,.9))<8.)inside=float3(.86,.24,.10);}
            else {if(abs(k.x)<8.&&k.y<17.)inside=float3(.78,.76,.70);else if(k.y>15.&&k.y<74.&&abs(k.x)<lerp(5.,21.,sin(saturate((k.y-15.)/59.)*3.14159))*(.72+.28*sin(k.y*.9+k.x*.35)))inside=float3(.07,.26,.07);}
        }
        // A lamp hangs in the middle of the room, in front of everything on the back wall.
        float3 mid=float3(from,0.)+d*(room.z*.45/d.z);float2 bulb0=float2(mid.x-room.x*.5,mid.y-(room.y-30.));
        float lampOn=0;
        if(room.z*.45/d.z<hit){if(abs(bulb0.x)<1.&&bulb0.y>0)inside=float3(.2,.2,.22);if(bulb0.y>-15.&&bulb0.y<0.&&abs(bulb0.x)<5.-bulb0.y*.9){inside=id3>.5?float3(.98,.80,.42):float3(.96,.95,.90);lampOn=1.;}}
        // Curtains, a blind or slats hang close behind the pane.
        float3 near0=float3(from,0.)+d*(7./d.z);float2 g0=(near0.xy-off)/size;
        float hang=0,cloth0=1.;float3 cloth=id3<.3?float3(.95,.92,.85):id3<.45?float3(.96,.76,.42):id3<.6?float3(.60,.80,.76):id3<.72?float3(.92,.58,.50):id3<.86?float3(.72,.80,.92):float3(.98,.97,.94);
        float fold=sin(near0.x*.75+sin(near0.x*.21+id*9.)*1.6),fseen=T.see(8.4,px);
        if(id4<.52){float part0=(id4<.30?.17:.27)+.03*sin(near0.y*.05+id*6.);hang=step(min(g0.x,1.-g0.x),part0);cloth0=.80+.20*fold*fseen;}
        else if(id4<.68){float drop=1.-(.18+.5*id);hang=step(drop,g0.y);cloth0=g0.y<drop+3.5/size.y?.72:.96;}
        else if(id4<.82){float slat=frac(near0.y/5.2);hang=step(.24+.5*id,g0.y)*(slat<lerp(1.,.62,T.see(5.2,px))?1.:0.);cloth0=.74+.34*slat;cloth=lerp(float3(.93,.94,.93),cloth,.25);}
        hang*=step(0.,g0.x)*step(g0.x,1.);
        float open=1.-smoothstep(0.,14.,Air.w-(890.+id2*200.));
        float on=smoothstep(0.,.10,night-id*.60-.08)*open*Power;
        float3 bulb=id3>.80?float3(.74,.92,1.10):id3>.72?float3(1.12,.66,.60):float3(1.16,.84,.50);
        float fall=1.30-.62*length((at/room-float3(.5,.9,.45))*float3(1.,1.,.8));
        // Lamplight goes round the walls and takes the edge off every colour: from the street a lit window is warm first, a room second.
        float3 warm=lerp(inside,(dot(inside,float3(.30,.55,.15))*.75+.30).xxx,.58+.14*night);
        float3 lit=lampOn>0?bulb*2.6:warm*bulb*fall*lerp(1.6,2.9,night);
        lit=lerp(lit,cloth*bulb*cloth0*lerp(.95,1.35,night),hang);
        float candle=smoothstep(.12,.04,Power)*step(.60,id2)*smoothstep(.10,.30,night);
        [branch] if(candle>.01)
        {
            float live=.82+.18*sin(Clock*8.3+id*41.)*sin(Clock*5.1+id3*77.),close0=saturate(1.45-1.2*length((at/room-float3(.5,.22,.5))*float3(1.,1.15,.7)));
            lit=lerp(inside,float3(.8,.7,.6),hang*.7)*float3(1.45,.74,.25)*close0*close0*2.4*live;on=max(on,candle);
        }
        // Daylight comes in through the window and gets less towards the back. It never goes black, and the back wall is bright enough to see what stands there.
        float deep=saturate(at.z/room.z);
        float3 day=inside*(Side.rgb*lerp(1.18,.98,deep)+Key.rgb*.14*saturate(KeyDir.z)*(1.-deep*.6));
        float3 drape=cloth*cloth0*(Side.rgb*1.05+Key.rgb*.22*saturate(dot(n,KeyDir.xyz)+.35));
        float3 look=lerp(lerp(day,drape,hang),lit,on);
        // The frame throws its shade on the pane, most of it from above.
        look*=lerp(.62,1.,smoothstep(0.,11.,size.y-q.y))*lerp(.84,1.,smoothstep(0.,6.,min(q.x,size.x-q.x)));
        float3 up=normalize(float3(r.xy,abs(r.z)+.06));
        float3 sheen=lerp(Haze.rgb,Zenith.rgb,1.-exp(-up.z*2.6));
        sheen=lerp(sheen,Haze.rgb*1.1+.05*(1.-night),smoothstep(.50,.72,T.n2(up.xy/(up.z+.3)*2.1+q*.0021+Cloud.xy*.00006))*.6*(1.-night));
        float slant=frac((q.x+q.y*.8)/170.+dot(eye.xy,side.xy)*1.3+id*.7);
        float glint=(smoothstep(.0,.02,slant)-smoothstep(.17,.19,slant))+(smoothstep(.23,.25,slant)-smoothstep(.29,.31,slant))*.7;
        float gloss=lerp(.11+.12*smoothstep(.1,1.,Pig.g),.07,on)+.55*fres;
        seen=lerp(look,sheen,saturate(gloss))+sheen*glint*.20*(1.-on*.8)*T.see(14.,px);
    }
    else [branch] if(wall)
    {
        float3 room=float3(230.,150.,170.);
        float3 d=float3(dot(-eye,side),-eye.z,max(dot(eye,n),.06));
        float2 q=w/room.xy;int2 k=int2(floor(q));float2 f=q-floor(q);
        float2 wallT=(step(0.,d.xy)-f)*room.xy/(abs(d.xy)<.001?.001:d.xy);
        float zT=room.z/d.z,hit=min(min(wallT.x,wallT.y),zT);
        float3 at=(float3(f*room.xy,0)+d*hit)/room;       // 0..1 inside the room
        float id=T.h(int3(k,5)),id2=T.h(int3(k,9)),id3=T.h(int3(k,12));
        float3 paint=lerp(lerp(float3(.82,.78,.70),float3(.56,.70,.72),step(.5,id2)),float3(.80,.62,.52),step(.78,id3));
        float3 inside=hit==zT?paint:hit==wallT.y?(d.y>0?float3(.88,.88,.86):float3(.50,.36,.24)):paint*.82;
        float unit=T.h(int3(k*5+int2(int(floor(at.x*5.)),0),7));
        if(hit==zT&&at.y<.16+unit*.5)inside*=lerp(float3(.30,.36,.46),float3(.60,.38,.27),unit); // shelves, a sofa, a fridge
        if(hit==zT&&at.y>.55&&at.y<.82&&abs(at.x-.5)<.13)inside=lerp(inside,float3(.24,.42,.50),.7); // a picture or a screen
        float drape=smoothstep(.12,.10,min(f.x,1.-f.x))*step(.4,id2);
        float on=smoothstep(0.,.10,night-id*.60-.08)*(1.-smoothstep(0.,14.,Air.w-(890.+id2*200.)))*Power;
        float3 bulb=id3>.80?float3(.74,.92,1.10):id3>.70?float3(1.12,.66,.60):float3(1.16,.84,.50);
        float fall=1.25-.70*length((at-float3(.5,.9,.45))*float3(1.,1.,.8));
        float3 lit=inside*bulb*fall*lerp(1.55,2.35,night);
        lit=lerp(lit,lerp(float3(.92,.88,.80),tint+.35,.3)*bulb*lerp(.95,1.40,night),drape);
        // The line is down: here and there a candle behind the glass.
        float candle=smoothstep(.12,.04,Power)*step(.60,id2)*smoothstep(.10,.30,night);
        [branch] if(candle>.01)
        {
            float live=.82+.18*sin(Clock*8.3+id*41.)*sin(Clock*5.1+id3*77.),near0=saturate(1.45-1.2*length((at-float3(.5,.22,.5))*float3(1.,1.15,.7)));
            lit=lerp(inside,float3(.8,.7,.6),drape*.7)*float3(1.45,.74,.25)*near0*near0*2.4*live;on=max(on,candle);
        }
        // By day: a dim room, a clean sheet of sky and two slanting glints that move with the eye.
        float3 dim=lerp(inside*Side.rgb*(.34-.12*at.z),tint*Side.rgb*.55,.35);
        float3 up=normalize(float3(r.xy,abs(r.z)+.06));
        float3 sheen=lerp(Haze.rgb,Zenith.rgb,1.-exp(-up.z*2.6))*lerp(1.02,.80,f.y);
        sheen=lerp(sheen,Haze.rgb*1.1+.05*(1.-night),smoothstep(.50,.72,T.n2(up.xy/(up.z+.3)*2.1+w*.0021+Cloud.xy*.00006))*.6*(1.-night));
        float slant=frac((w.x+w.y*.8)/150.+dot(eye.xy,side.xy)*1.6+id*.7);
        float glint=(smoothstep(.0,.02,slant)-smoothstep(.15,.17,slant))+(smoothstep(.21,.23,slant)-smoothstep(.26,.28,slant))*.7;
        float gloss=lerp(.46,.10,on)+.45*fres;
        seen=lerp(lerp(dim,lit,on),sheen,saturate(gloss))+sheen*glint*.17*(1.-on*.8)*T.see(18.,px);
    }
    else seen=lerp(tint*Side.rgb*.5,mirror,saturate(.42+.5*fres));
    Lit=seen;c=tint*.05;Rough=.08;porous=0;Open=1.;
}
else [branch] if(S==15)                                  // asphalt and the lines painted on it
{
    float grain=T.n3(P*.62)-.5,near=T.see(2.4,px),patch0=T.n2(P.xy*.0052)-.5;
    float line0=saturate((T.lum(c)-.22)*4.);
    float wear=smoothstep(.56,.76,T.n3(P*.12))*T.see(9.,px);
    c*=1.+grain*near*lerp(.42,.1,line0)+patch0*.13*(1.-line0);
    c=lerp(c,float3(.12,.125,.13),line0*wear*lerp(.55,.13,saturate((max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b)))*2.6)));      // white lines wear through, painted courts only fade
    float seam=smoothstep(.012,.0,abs(T.n2(P.xy*.0036+21.)-.5))*T.see(6.,px);
    c*=1.-seam*.34*(1.-line0);
    hgt=grain*near*.8;Rough=.86;Spec=.3;
}
else [branch] if(S==16)                                  // solar panel
{
    float2 q=g/25.,f=abs(frac(q)-.5)*25.;float id=T.h(int3(int2(floor(q)),2));
    float grid=max(smoothstep(11.6-px*.3,12.2,f.x),smoothstep(11.6-px*.3,12.2,f.y))*T.see(14.,px);
    float bus=smoothstep(.4,.1,abs(frac(g.y/8.33)-.5)*8.33)*T.see(5.,px);
    c=lerp(float3(.012,.03,.10),float3(.02,.06,.17),id);
    c=lerp(c,float3(.34,.40,.48),grid*.6+bus*.14);
    Lit=mirror*(.20+.62*fres);Rough=.14;porous=0;
}
else [branch] if(S==17)                                  // moulded plastic
{
    Rough=.36;porous=.15;Lit=mirror*(.03+.35*fres);
}
else [branch] if(S==19)                                  // corrugated painted steel
{
    float a=T.see(13.,px),ph=g.y/13.*6.28318;
    lean=b*clamp(cos(ph)*1.5,-1.,1.)*.62*a;
    c*=1.+clamp(sin(ph)*1.4,-1.,1.)*.09*a;
    float chip=T.n3(P*.10+5.);c=lerp(c,float3(.30,.13,.06),smoothstep(.80,.88,chip)*T.see(8.,px)*.7);
    Rough=.5;porous=.2;Lit=mirror*.03;
}
// Rain darkens what drinks it and leaves a film of water on what faces up.
float wet=Side.a*saturate(n.z*1.5+.35);
[branch] if(wet>.01)
{
    float pool=(S==6||S==15||S==18)&&n.z>.9?smoothstep(.60,.70,T.n2(P.xy*.0105+3.)*.75+T.n2(P.xy*.031)*.25):0;
    if(S==6)pool*=.35*saturate(1.-(c.g-c.r)*9.);
    c*=lerp(1.,S==5||(S==6&&c.g>c.r*1.12)?.86:.66,wet*porous);
    Rough=lerp(Rough,lerp(.42,.06,pool),wet*.85);Spec=lerp(Spec,Spec<.25?.25:.5,wet);
    float ring=0;
    [branch] if(pool>.02&&px<4.&&Air.z>.5)               // drops open rings in the puddles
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
    Lit+=mirror*wet*(pool*(.10+.5*fres)*(1.+ring*1.6)+.012+.14*fres);
}
// Relief from the height field, plus the lean of the ribs.
hgt*=Grit;
float2 dh=float2(ddx(hgt),ddy(hgt));
float3 r1=cross(dY,n),r2=cross(n,dX);
float det=dot(dX,r1);
float3 slope=(dh.x*r1+dh.y*r2)*sign(det)/max(abs(det),1e-4);
slope*=min(1.,.7/max(length(slope),1e-4));
Nrm=normalize(n-slope-lean);
return saturate(c);
"""


def build(new):
    m = new('M_Clay', tangent_space_normal=False)
    pigment, pos, uv, clock = m.color(), m.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), m.uv(), m.time()
    look = Shade.block(m, 'What the surface is made of', {
        'Pig': pigment, 'Ao': (pigment, 'A'), 'P': pos, 'UV': uv, 'N': m.node('VertexNormalWS'), 'Tan': m.node('VertexTangentWS'), 'Eye': m.node('CameraVectorWS'), 'Grit': m.scalar('Grit', 1.), 'Power': m.scalar('Power', 1.), 'Clock': clock,
        **Shade.moods(m, 'Key', 'KeyDir', 'Top', 'Side', 'Under', 'Haze', 'Zenith', 'Cloud', 'Air')},
        SURFACE, 3, {'Rough': 1, 'Metal': 1, 'Spec': 1, 'Open': 1, 'Nrm': 3, 'Lit': 3})
    m.out('BASE_COLOR', look, 'return')
    m.out('ROUGHNESS', look, 'Rough')
    m.out('METALLIC', look, 'Metal')
    m.out('SPECULAR', look, 'Spec')
    m.out('AMBIENT_OCCLUSION', look, 'Open')
    m.out('NORMAL', look, 'Nrm')
    m.out('EMISSIVE_COLOR', look, 'Lit')
    m.out('WORLD_POSITION_OFFSET', m.custom('Coastal breeze', {'UV': uv, 'Pos': pos, 'Clock': clock, 'Wind': m.scalar('Wind', .7)}, """
float phase=Pos.x*.0024+Pos.y*.0017;
float wave=sin(phase+Clock*1.29)+.36*sin(phase*2.13-Clock*1.73);
float loose=abs(UV.x-14.)<.5?0.:UV.y;                  // window glass keeps its measures there
return float3(wave,sin(phase*.7+Clock*.97)*.32,.12*sin(phase*1.4+Clock))*loose*Wind*3.7;
"""))
    m.save()

    m = new('M_Lantern', unlit=True)
    m.out('EMISSIVE_COLOR', m.custom('Lamp glow', {'Pigment': m.color(), 'Amount': m.scalar('Ambient', 1.3)}, 'return Pigment.rgb*Amount;'))
    m.save()

    m = new('M_Silhouette', unlit=True, blend=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    m.out('EMISSIVE_COLOR', m.custom('Preview tint', {'Pigment': m.color(), 'Amount': m.scalar('Ambient', 1.3)}, 'return Pigment.rgb*Amount;'))
    m.out('OPACITY', m.scalar('Opacity', .42))
    m.save()
