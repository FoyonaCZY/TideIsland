"""Everything that flies, falls, drips, shines and flutters. The game thread only says what starts where and when.

M_Mote     soft painted sprites: dust, steam, smoke, rings, sparks, stars, hearts, notes, drops, bubbles, rain, fire, a rainbow.
M_Bit      small solid things that tumble: paper strips, petals, leaves, coins, soil, produce, parcels, butterflies.
M_Critter  animals: one stiff mesh per species, up to eight joints turned in the vertex shader.
M_Movie    what runs on the screen of the open-air cinema.
M_Plate    the ground plate under a building that is being placed.

One particle is one instance with 24 floats (struct FMote in IslandFx.h). It is written once and then runs by itself:
  0 birth    1 life      2 look (sprite: picture + 32 * way, solid: way)   3 tint, 24 bit sRGB
  4-6 speed              7 drag
  8 weight   9 size at the start   10 size at the end   11 spin
  12 floor   13 share of the wind  14 second tint       15 seed 0..1
  16 until: 0 plays once, else a new round starts every life until this time
  17 spread of the starting point  18 sway              19 power (opacity or light)
  20 rest: seconds until it lies on the floor           21 aspect   22 share of a round in which nothing shows
The path is the same formula as FMote::Along in C++.
"""
import os, sys
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import Shade

FLY = """
#define MOTE(i) GetPerInstanceCustomData(Parameters,i,0.)
struct FFly
{
    float3 rgb(float k)
    {
        float n=floor(k+.25);float r=floor(n/65536.),g=floor(n/256.)-r*256.,b=n-floor(n/256.)*256.;
        float3 c=saturate(float3(r,g,b)/255.);return c*(c*(c*.305306+.682171)+.012523);
    }
    float3 dice(float s,float c){int a=int(s*65521.),b=int(c);return float3(T.h(int3(a,b,11)),T.h(int3(a,b,23)),T.h(int3(a,b,37)));}
    float glide(float k,float t){return k>.01?(1.-exp(-k*t))/k:t;}
    float3 path(float3 v,float k,float g,float t){float e=glide(k,t);float3 p=v*e;p.z-=k>.01?g/k*(t-e):.5*g*t*t;return p;}
    // The island seen by Tide::Coast and Tide::Ground. Isle: middle and radii in cm, Which: island number.
    float land(float2 w,float4 isle,float which)
    {
        float2 q=(w-isle.xy)/isle.zw;float a=atan2(q.y,q.x);
        float d=(1.-length(q)+.047*sin(a*5.+which)+.026*sin(8.*a-1.2)+.014*sin(13.*a+which))*15.;
        if(d<0.)return max(-160.,d*68.);
        float2 t=w/500.;
        float z=smoothstep(0.,2.15,d)*64.+min(15.,d*14.);
        return z+smoothstep(10.,19.,t.x)*smoothstep(1.,4.,d)*(100.+90.*sin(t.y*.34+which))+smoothstep(1.5,5.,d)*sin(t.y*.57)*4.;
    }
    float3x3 turn(float3 a,float r)
    {
        float s=sin(r),c=cos(r),k=1.-c;
        return float3x3(c+a.x*a.x*k,a.x*a.y*k-a.z*s,a.x*a.z*k+a.y*s, a.y*a.x*k+a.z*s,c+a.y*a.y*k,a.y*a.z*k-a.x*s, a.z*a.x*k-a.y*s,a.z*a.y*k+a.x*s,c+a.z*a.z*k);
    }
};
FFly Y;
"""

# Shared by every vertex block: which round is running and how old it is.
ROUND = """
float t=Clock-MOTE(0),life=max(MOTE(1),.001),round0=0.,seed=MOTE(15);
if(MOTE(16)>0.){round0=floor(t/life);if(t<0.||MOTE(0)+round0*life>MOTE(16))t=-1.;else t-=round0*life;}
bool on=t>=0.&&t<life*(1.-MOTE(22));
if(life>1.e5&&MOTE(16)>0.)on=MOTE(16)>Clock;               // what goes on for good stops when it is told to
life*=1.-MOTE(22);
float u=saturate(t/life);
float3 dice=Y.dice(seed,round0);
float way=floor(MOTE(2)/32.+.001);
"""

SPRITE = """
float3 P0=Pos-TransformLocalVectorToWorld(Parameters,Local);
float2 q=UV*2.-1.;
float3 R=View.ViewRight,U=View.ViewUp,F=-View.ViewForward,p=P0,X=R,Z=U;
float size=lerp(MOTE(9),MOTE(10),1.-(1.-u)*(1.-u)),tall=MOTE(21)>0.?MOTE(21):1.;
if(way>7.5)
{
    // Banks of cloud that stand around the picture and turn: the wall of the storm seen from its eye, or torn scud that races past.
    if(!on||Wall<.01)return P0-Pos;
    float k=frac(seed+Clock*MOTE(11)),a=lerp(-.50,3.64,k),far=Focus.w*(.62+.16*dice.y),out0=MOTE(17)+.16*dice.z;
    float2 half0=float2(1./View.ViewToClip[0][0],1./View.ViewToClip[1][1])*far;
    p=Eye-F*far+R*(cos(a)*out0*half0.x)+U*(sin(a)*out0*half0.y);size=MOTE(9)*(.75+.5*dice.x)*half0.x;
}
else if(way>4.5&&way<5.5)
{
    // The rainbow stands over the roofs and keeps its distance wherever one looks from. Not nearer to the eye: the lens cuts away what is above the roofs.
    if(!on||Bow<.004)return P0-Pos;
    float wide=Focus.w*.90*LensHalf,high=wide*View.ViewSizeAndInvSize.y*View.ViewSizeAndInvSize.z;    // half the picture at that distance
    size=MOTE(9)*wide;p=Focus.xyz+F*Focus.w*.10+U*(high*.95-size*.98)+R*wide*.14;
}
else if(way>3.5&&way<4.5)
{
    // Rain fills a box around the place the camera looks at. Nothing is ever spawned: a drop that leaves on one side comes in on the other.
    float half0=Focus.w*.40,wide=2.*half0;
    if(dice.z>=Storm.w)return P0-Pos;
    float quick=.90+.2*dice.x,H=1700.;
    float fall=frac(seed*61.7+Drift.z*quick/H);
    float2 at=dice.xy*wide+Drift.xy*quick;at=Focus.xy+(frac((at-Focus.xy)/wide+.5)-.5)*wide;
    p=float3(at,Focus.z-330.+H*(1.-fall));
    float3 v=normalize(float3(Storm.xy,-Storm.z));
    float3 d=v-F*dot(v,F);Z=-normalize(d);X=cross(Z,F);
    float close0=step(.86,dice.y);p=lerp(p,Eye,close0*(.34+.30*dice.x));
    size=Focus.w*.00034*(.75+.6*dice.x)*(1.+close0*.5)*(1.+Drift.w*.45);tall=lerp(85.,185.,dice.y)*(1.+Drift.w)*pow(Focus.w/8571.,.55)*length(d)*(1.+close0*.3)/size;
}
else
{
    if(!on)return P0-Pos;
    p.xy+=(dice.xy-.5)*2.*MOTE(17);
    float e=Y.glide(MOTE(7),t);
    float3 v=float3(MOTE(4),MOTE(5),MOTE(6));
    if(way>5.5&&way<6.5)
    {
        // Fireflies, bees, flies: they wander around one spot. Spin is how quick they are.
        float k=Clock*MOTE(11)+seed*90.;float3 r=Y.dice(seed,3.);
        p=P0+MOTE(17)*float3(sin(k*(.7+r.x*.5))+.45*sin(k*2.3+r.y*9.),cos(k*(.8+r.y*.5))+.45*sin(k*1.9+r.z*9.),.55*sin(k*(1.1+r.z*.4))+.3*sin(k*3.1+r.x*9.));
    }
    else if(way>6.5&&way<7.5)
    {
        // A drop hangs under an edge, grows, lets go.
        float hang=.62*life,s=max(t-hang,0.);
        p.z-=490.*s*s;size*=t<hang?.35+.65*smoothstep(0.,hang,t):1.;tall=1.+min(s*9.,1.6);
        if(p.z<MOTE(12))size=0.;
    }
    else
    {
        p+=Y.path(v,MOTE(7),MOTE(8),t);
        p.xy+=Wind.xy*(Wind.z*MOTE(13)*85.*(t-e*.35));
        p+=MOTE(18)*min(t*1.4,1.)*float3(sin(t*2.1+seed*41.),cos(t*1.7+seed*67.),.35*sin(t*2.6+seed*23.));
        if(MOTE(12)>-9.e5)p.z=max(p.z,MOTE(12)+2.);
    }
    if(way<.5){float a=seed*6.283+MOTE(11)*t,c=cos(a),s=sin(a);X=R*c+U*s;Z=U*c-R*s;}
    else if(way<1.5)
    {
        float3 n=v*exp(-MOTE(7)*t);n.z-=MOTE(8)*e;
        float3 G=normalize(Eye-p),d=n-G*dot(n,G);float l=length(d);Z=l>1.?d/l:U;X=cross(Z,G);      // seen from the eye, not along the axis: pieces of a line meet
        tall*=1.+min(l*.0035,2.6);
    }
    else if(way<2.5){float a=seed*6.283+MOTE(11)*t,c=cos(a),s=sin(a);X=float3(c,s,0);Z=float3(-s,c,0);}
    else if(way<3.5)
    {
        // Icons pop in with a small overshoot and duck out.
        float a=saturate(t/.26)-1.,b=saturate((life-t)/.16);
        size*=(1.+2.4*a*a*a+1.4*a*a)*b*b*(3.-2.*b);
        float lean=sin(t*3.1+seed*20.)*MOTE(11),c=cos(lean),s=sin(lean);X=R*c+U*s;Z=U*c-R*s;
    }
    size=max(size,Focus.w*.00016*step(.01,size));
}
// A little closer, so kerbs and grass do not cut into it. Stars, hearts, notes and the grumpy cloud stand in front of the trees.
float look=MOTE(2)-way*32.;bool sign0=way>2.5&&way<3.5&&(look<10.5||abs(look-12.)<.5);
p+=normalize(Eye-p)*(sign0?Focus.w*.045:way>1.5&&way<2.5?34.:16.);
return p+X*q.x*size+Z*q.y*size*tall-Pos;
"""

LOOK = ROUND + """
return float4(MOTE(2)-way*32.,u,seed,MOTE(19));
"""
TINT = ROUND + """
float3 c=Y.rgb(MOTE(3));
float up=smoothstep(0.,.07,u)*(1.-smoothstep(.72,1.,u));
if(way>3.5&&way<4.5)
{
    // Sheets of rain: in a gale the wind carries denser curtains across the town.
    float half0=Focus.w*.40;float2 at=dice.xy*2.*half0+Drift.xy*(.90+.2*dice.x);at=Focus.xy+(frac((at-Focus.xy)/(2.*half0)+.5)-.5)*2.*half0;
    float2 w=float2(dot(at,Wind.xy),dot(at,float2(-Wind.y,Wind.x)));
    up=lerp(1.,smoothstep(.30,.62,T.n2(float2(w.x*.00115-Wind.w*.0011,w.y*.00042)))*1.35+.42,Sheets)*(1.+Drift.w*.35);
}
if(way>.5&&way<1.5&&abs(MOTE(2)-55.)<.5)up=MOTE(21);          // a piece of lightning wants to know how long it is
if(way>7.5){float k=frac(seed+Clock*MOTE(11));up=Wall*smoothstep(0.,.10,k)*smoothstep(1.,.90,k);}
if(way>4.5&&way<5.5)up=Bow;
if(way>5.5&&way<6.5)up=1.;
if(way>6.5&&way<7.5)up=1.;
return float4(c,up);
"""
TWIN = "return Y.rgb(MOTE(14));"

PICTURE = """
struct FInk
{
    float star(float2 p,float r,float k)
    {
        const float2 a=float2(.809017,-.587785),b=float2(-.809017,-.587785);
        p.x=abs(p.x);p-=2.*max(dot(a,p),0.)*a;p-=2.*max(dot(b,p),0.)*b;p.x=abs(p.x);p.y-=r;
        float2 e=k*float2(.587785,.809017)-float2(0,1);float h=clamp(dot(p,e)/dot(e,e),0.,r);
        return length(p-e*h)*sign(p.y*e.x-p.x*e.y);
    }
    float heart(float2 p)
    {
        p.x=abs(p.x);
        if(p.y+p.x>1.)return length(p-float2(.25,.75))-.35355;
        float2 a=p-float2(0,1);float b=.5*max(p.x+p.y,0.);return sqrt(min(dot(a,a),dot(p-b,p-b)))*sign(p.x-p.y);
    }
    float seg(float2 p,float2 a,float2 b){float2 g=p-a,e=b-a;return length(g-e*saturate(dot(g,e)/dot(e,e)));}
};
FInk I;
float2 q=UV*2.-1.;
float2 qx=ddx(q),qy=ddy(q);
float px=max(length(qx)+length(qy),1e-4)*.75;            // one pixel in the space of the picture
float2 sx=normalize(qx+1e-6),sy=-normalize(qy+1e-6);     // where the screen's right and up lie in it
int L=int(A.x+.5);
float u=A.y,s=A.z,power=A.w,up=B.a,r=length(q),al=0.,add=0.;
float3 ca=B.rgb,cb=C,c=ca;
float night=Top.a;
float3 day=Side.rgb*.62+Top.rgb*.42+Key.rgb*.62;         // the light a flat white card would show here
[branch] if(L<2)                                         // 0 dust and smoke, 1 steam
{
    float thin=L;float best=1.-r/.66;float2 n2=q/.66;
    [unroll] for(int i=0;i<5;i++)
    {
        float h=T.h(int3(i,int(s*977.),3)),a=s*40.+i*1.2566+(h-.5)*.9,rr=.34+.20*T.h(int3(i,int(s*977.),5));
        float2 o=float2(cos(a),sin(a))*(.90-rr);float b=(1.-length(q-o)/rr)*rr*1.9;
        if(b>best){best=b;n2=(q-o)/rr;}
    }
    float n=T.n2(q*2.2+s*37.+float2(0.,-u*1.3))*.62+T.n2(q*5.1-s*19.+float2(u,-u*1.9))*.38;
    float dens=best+(n-.5)*lerp(.46,1.05,thin)-lerp(-.05,.72,u*u);
    al=smoothstep(0.,lerp(.13,.70,thin),dens)*up*power;
    n2+=(n-.5)*.7;
    float3 nn=normalize(View.ViewRight*dot(n2,sx)+View.ViewUp*dot(n2,sy)-View.ViewForward*(sqrt(saturate(1.-dot(n2,n2)))+.30));
    float sun=smoothstep(.12,.78,dot(nn,KeyDir.xyz)*.5+.5);
    float3 amb=lerp(lerp(Side.rgb,Under.rgb,saturate(-nn.z)),Top.rgb,saturate(nn.z));
    c=ca*(amb*1.08+Key.rgb*sun*lerp(.74,.60,thin))+cb*saturate(.62-nn.z*.7)*(.25+.75*night);
}
else [branch] if(L==2)                                   // ring that runs outwards and thins
{
    float w=lerp(.30,.045,sqrt(u)),d=abs(r-(1.-w-.02))-w*.5;
    al=smoothstep(w*.55+px,-w*.35,d)*up*power;c=ca*lerp(day,1.25,.65);
}
else [branch] if(L==3)                                   // soft light
{
    float g=saturate(1.-r);add=g*g*(1.+2.*exp(-r*r*18.))*up*power;c=ca;
}
else [branch] if(L==4)                                   // spark with a tail
{
    float head=smoothstep(-1.,.72,q.y)*smoothstep(1.,.80,q.y),w=lerp(.10,.62,saturate(q.y*.5+.5));
    float body=smoothstep(1.,0.,abs(q.x)/w)*head*head;
    float hot=smoothstep(.42,.0,length((q-float2(0,.70))*float2(1.,1.7)));
    float fade=(1.-u*u*u)*lerp(1.,.55+.45*sin(Clock*(31.+s*17.)+s*70.),smoothstep(.55,.95,u));add=(body*.95+hot*1.5)*fade*power;al=body*fade*.35*saturate(T.lum(day)*1.6-.25);c=lerp(lerp(ca,cb,smoothstep(.25,.95,u)),1.25,hot*.55*(1.-u));
}
else [branch] if(L==5)                                   // twinkle, four points
{
    float2 a=abs(q);float v=1.-pow(a.x+1e-4,.60)-pow(a.y+1e-4,.60),live=sin(saturate(u)*3.14159);
    float core=smoothstep(0.,.14+px*.8,v*.5+live*.10-.03),halo=saturate(1.-r);
    al=core*live*power;add=halo*halo*.35*live*power;c=lerp(ca,1.35,saturate(v*2.4));
}
else [branch] if(L==6)                                   // five-pointed star, puffy, with a rim
{
    float2 p=q*1.12+float2(0,.06);float d=I.star(p,.84,.50)-.10,e=smoothstep(px*1.1,-px*1.1,d);
    float inner=smoothstep(px*1.3,-px*1.3,d+.13);
    float3 fill=lerp(ca*.90,lerp(ca,1.12,.42),smoothstep(-.35,.7,p.y-p.x*.35));
    fill=lerp(fill,1.25,smoothstep(.13,.05,length((p-float2(-.23,.30))*float2(1.,1.5)))*.9);
    c=lerp(cb,fill,inner)*lerp(1.,.92,night);al=e*power;
}
else [branch] if(L==7)                                   // drop of water, the round end leads
{
    float2 p=float2(q.x,q.y*1.02);float w=.62*sqrt(saturate((p.y+1.)*.62))*sqrt(saturate(1.-p.y))*1.05;
    float d=abs(p.x)-w;al=smoothstep(px*1.4,-px*1.4,d)*step(abs(p.y),.99)*power*up;
    float3 mirror=lerp(Haze.rgb,Zenith.rgb,.35);
    c=lerp(ca*day,mirror*1.1,.35+.35*saturate(p.y));c+=smoothstep(.24,.10,length((p-float2(-.18,.34))*float2(1.3,1.)))*1.1;
}
else [branch] if(L==8)                                   // bubble
{
    float rim=smoothstep(.60,.93,r)*smoothstep(1.,1.-px*1.6,r),burst=smoothstep(.90,.93,u);
    float a=atan2(q.y,q.x);float3 film=lerp(ca,cb,.5+.5*sin(a*2.+s*9.+Clock*1.1));
    float2 g=float2(dot(q,sx),dot(q,sy));
    float shine=smoothstep(.26,.10,length((g-float2(-.40,.44))*float2(1.,.72)))+.5*smoothstep(.13,.05,length(g-float2(.42,-.46)));
    al=(rim*.96+step(r,.97)*.20)*(1.-burst)*up*power;c=film*lerp(1.,1.25,rim)*lerp(day,1.,.55);add=shine*.95*(1.-burst)*step(r,.95)*power*lerp(.55,1.,T.lum(day));
    float ring=smoothstep(.13,.0,abs(r-lerp(.55,.98,saturate((u-.9)*10.))))*step(.25,sin(a*9.)*.5+.5);
    al=lerp(al,ring*.9*(1.-saturate((u-.92)*12.)),burst);
}
else [branch] if(L==9)                                   // two joined notes
{
    float2 p=q*1.10;
    float d=length((p-float2(-.50,-.52))*float2(1.,1.25))-.25;d=min(d,length((p-float2(.46,-.34))*float2(1.,1.25))-.25);
    d=min(d,I.seg(p,float2(-.31,-.48),float2(-.31,.52))-.065);d=min(d,I.seg(p,float2(.65,-.30),float2(.65,.70))-.065);
    d=min(d,I.seg(p,float2(-.30,.50),float2(.65,.70))-.13);
    al=smoothstep(px*1.2,-px*1.2,d-.085)*power;c=lerp(1.04*lerp(day,1.,.6),ca*lerp(day,1.1,.7),smoothstep(px*1.2,-px*1.2,d));
}
else [branch] if(L==10)                                  // heart
{
    float2 p=q*.62+float2(0,.52);float d=I.heart(p*.98)-.035;
    al=smoothstep(px*.8,-px*.8,d)*power;float in0=smoothstep(px,-px,d+.06);
    c=lerp(cb,lerp(ca,lerp(ca,1.2,.45),smoothstep(.3,1.,p.y-p.x*.3)),in0);
    c=lerp(c,1.2,smoothstep(.10,.04,length((p-float2(-.27,.80))*float2(1.,1.3)))*.9);
}
else [branch] if(L==11)                                  // smell: a line that wriggles upwards
{
    float a=q.y*3.4+Clock*3.2+s*20.,mid=sin(a)*.30*(.45+.55*(q.y*.5+.5)),w=.17*smoothstep(1.,.35,abs(q.y));
    al=smoothstep(w+px*1.5,w-px*1.5,abs(q.x-mid))*smoothstep(1.,.55,abs(q.y))*sin(u*3.14159)*power;c=ca*lerp(day,1.,.35);
}
else [branch] if(L==12)                                  // small grey cloud in a bad mood
{
    float2 p=q*1.06+float2(0,-.24);
    float d=length(p-float2(0,.10))-.40;d=min(d,length(p-float2(-.40,-.06))-.29);d=min(d,length(p-float2(.42,-.04))-.31);
    d=min(d,max(abs(p.y+.16)-.17,abs(p.x)-.52)-.02);
    float body=smoothstep(px,-px,d),rim=smoothstep(px*1.2,-px*1.2,d+.075);
    c=lerp(cb,lerp(ca*.86,lerp(ca,1.1,.5),smoothstep(-.25,.45,p.y-p.x*.2)),rim)*lerp(day,1.,.55);al=body;
    float eye=min(length((p-float2(-.15,.03))*float2(1.,.8)),length((p-float2(.15,.03))*float2(1.,.8)))-.045;
    float mouth=abs(length(p-float2(0,-.24))-.13)-.022;mouth=max(mouth,-(p.y+.19));
    c=lerp(c,float3(.05,.06,.08),smoothstep(px,-px,min(eye,mouth))*body);
    [unroll] for(int i=0;i<3;i++)
    {
        float f=frac(Clock*1.5+i*.37),x0=(i-1)*.36;float2 w=p-float2(x0-f*.05,-.42-f*.50);
        float drop=smoothstep(px*1.2,-px*1.2,length(w*float2(1.,.42))-.052)*(1.-f*f)*(1.-body);
        c=lerp(c,float3(.30,.58,.95)*lerp(day,1.,.5),drop);al=max(al,drop);
    }
    al*=power;
}
else [branch] if(L==13)                                  // a raindrop hits: three short strokes and a flat ring
{
    float k=sin(saturate(u*1.05)*3.14159),grow=sqrt(u),d=1.;
    [unroll] for(int i=-1;i<=1;i++){float2 a=float2(i*(.14+.10*grow),-.62+.55*grow*grow),b=float2(i*(.24+.52*grow),-.45+(i==0?1.15:.78)*k*.95);d=min(d,I.seg(q,a,b)-.055*(1.-u*.4));}
    al=smoothstep(px*1.3,-px*.8,d)*(1.-u*u)*power;
    float2 g=(q-float2(0,-.66))*float2(1.,2.1);float w=.05+.05*(1.-u),ro=lerp(.12,.92,grow);
    al=max(al,smoothstep(w+px,w*.4,abs(length(g)-ro))*(1.-u)*.75*power);c=ca*lerp(day,.95,.45);
}
else [branch] if(L==14)                                  // a stroke of wind that ends in a curl
{
    float2 p=float2(q.y,q.x);float head=u*1.75-.35;
    float line0=.30*sin(p.x*2.4+s*6.)*.32,d=abs(p.y-line0),a=smoothstep(head-.75,head-.05,p.x)*smoothstep(head+.05,head-.02,p.x);
    float w=.030+.045*smoothstep(-.4,.6,p.x-head+.6);al=smoothstep(w+px,w*.2,d)*a*up*power;c=1.05*lerp(day,1.,.4)*ca;
}
else [branch] if(L==15)                                  // streak of rain
{
    float y=q.y*.5+.5,w=lerp(1.,.35,y);al=smoothstep(w,0.,abs(q.x))*smoothstep(0.,.16,y)*smoothstep(1.,.30,y)*power*up;c=lerp(Haze.rgb,float3(1.,1.,1.),.35)*lerp(.62,1.05,saturate(T.lum(day)*1.4))+night*.34;
}
else [branch] if(L==16)                                  // a tongue of fire: wide at the foot, licks upwards and tears
{
    float y=q.y*.5+.5,lick=(T.n2(float2(q.x*1.2+s*31.,y*1.7-Clock*2.1+s*17.))-.5)*1.25*y+(T.n2(float2(q.x*2.9-s*11.,y*3.9-Clock*3.7))-.5)*.62*y;
    float w=.66*pow(saturate(1.-y),.62)*saturate(y*3.6+.42),d=w-abs(q.x+lick),e=smoothstep(0.,.05+px*1.5,d)*smoothstep(0.,.10,y);
    float hot=saturate(d*1.9+(.34-y)*.55);
    c=lerp(cb,ca,smoothstep(.02,.22,hot));c=lerp(c,float3(1.35,.93,.30),smoothstep(.20,.50,hot));c=lerp(c,float3(1.45,1.28,.80),smoothstep(.50,.86,hot));
    al=e*up*power;add=al*.10+saturate(1.-r)*saturate(1.-r)*.10*up*power*night;
}
else [branch] if(L==17)                                  // fly: a dark speck with a blur of wings
{
    float b=smoothstep(.42,.30,length(q*float2(1.,1.3))),w=smoothstep(1.,.4,length(q*float2(.95,2.2)-float2(0,.7)));
    al=max(b,w*.28)*power;c=lerp(ca,.55*day,saturate(w-b));
}
else [branch] if(L==18)                                  // firefly: fades up, holds, goes out
{
    float k=frac(Clock*(.16+.10*s)+s*7.3),live=smoothstep(.0,.12,k)*smoothstep(.62,.34,k),g=saturate(1.-r);
    add=(g*g*.80+smoothstep(.24,.08,r)*2.6)*live*power;c=lerp(ca,1.2,smoothstep(.2,.04,r)*.6);
}
else [branch] if(L==19)                                  // round paint dab for fireworks and flashes, light that still shows by day
{
    float g=smoothstep(1.,.25,r);float blink=.62+.38*sin(Clock*(26.+s*22.)+s*90.)*smoothstep(.35,.8,u);
    float fade=(1.-u*u*u)*blink;add=g*fade*power;al=g*fade*.55*saturate(T.lum(day)*1.6-.25);c=lerp(lerp(ca,cb,smoothstep(.30,.85,u)),1.3,smoothstep(.55,.0,r)*(1.-u)*.75);
}
else [branch] if(L==20)                                  // a beam of coloured light on the ground
{
    float g=saturate(1.-r);add=g*g*(3.-2.*g)*power*up;c=ca;
}
else [branch] if(L==21)                                  // foam ring on water
{
    float n=T.n2(q*4.+s*9.),w=lerp(.24,.06,u);al=smoothstep(w,w*.3,abs(r-(1.-w)+ (n-.5)*.16))*(1.-u)*power;c=ca*lerp(day,1.,.3);
}
else [branch] if(L==22)                                  // a curtain of rain: strokes along its length, torn at the rim
{
    float a1=T.n2(float2(q.x*21.+s*70.,q.y*1.7-Clock*5.2+s*9.)),a2=T.n2(float2(q.x*43.-s*31.,q.y*2.9-Clock*8.1));
    float torn=T.n2(q*float2(2.3,1.2)+s*23.-float2(0.,Clock*.6)),rim=saturate(1.-q.x*q.x)*saturate(1.-q.y*q.y);
    al=(smoothstep(.44,.84,a1*.58+a2*.42)*.80+.14)*rim*rim*smoothstep(.16,.68,torn)*up*power;
    c=lerp(Haze.rgb,float3(1.,1.,1.),.42)*lerp(.66,1.,saturate(T.lum(day)*1.5))+night*.16;
}
else [branch] if(L==23)                                  // one piece of a lightning bolt
{
    // Round at both ends, so that the next piece joins without a seam.
    float k=max(up,1.),ax=fwidth(q.x)*1.4,w=length(float2(q.x,max(abs(q.y)*k-k+1.,0.))),core=smoothstep(.13+ax,.05,w),halo=pow(saturate(1.-w),3.)*.20;
    float live=u<.10?1.:u<.20?.12:u<.34?1.:saturate(1.-(u-.34)/.66);live*=live;
    add=(core*2.8+halo)*live*power;al=core*live*saturate(power);c=lerp(ca,1.35,core);
}
else [branch] if(L==24)                                  // a bank of cloud, bright on top, dissolving at its foot
{
    float best=-1.;float2 n2=0;
    [unroll] for(int i=0;i<8;i++)
    {
        float h=T.h(int3(i,int(s*977.),3)),h1=T.h(int3(i,int(s*977.),5)),x0=(i/7.-.5)*1.34+(h-.5)*.16,env=max(1.-x0*x0*1.8,.34);
        float rr=(.18+.21*h1)*env;float2 o=float2(x0,-.32+.50*h*env);float b=(1.-length(q-o)/rr)*rr;
        if(b>best){best=b;n2=(q-o)/rr;}
    }
    float n=T.n2(q*2.9+s*37.+Clock*.04)*.58+T.n2(q*7.3-s*19.-Clock*.03)*.42;
    al=smoothstep(-.02,.13,best+(n-.5)*.34)*smoothstep(-.86,-.24,q.y+(n-.5)*.4)*up*power;
    n2+=(n-.5)*1.1;float3 nn=normalize(View.ViewRight*dot(n2,sx)+View.ViewUp*dot(n2,sy)-View.ViewForward*(sqrt(saturate(1.-dot(n2,n2)))+.35));
    float sun=smoothstep(.05,.95,dot(nn,KeyDir.xyz)*.5+.5)*smoothstep(-.75,.35,q.y);
    c=lerp(cb*(Top.rgb*.75+Side.rgb*.75),ca*(lerp(Key.rgb,T.lum(Key.rgb)*float3(.97,1.,1.04),.65)*.84+Top.rgb*.60),sun);
}
else [branch] if(L==25)                                  // a candle or a torch: a small flame, its halo breathes
{
    float k=.82+.18*sin(Clock*9.7+s*70.)*sin(Clock*6.1+s*31.),g=saturate(1.-r);
    add=(g*g*.46+smoothstep(.21,.05,length(q*float2(1.25,.80)))*2.4)*k*power*up;c=lerp(ca,1.25,smoothstep(.22,.05,r)*.7);
}
else [branch] if(L==27)                                  // a rainbow, red outside. Only the upper half, and it fades towards its feet
{
    float w=(r-.815)/.165,feet=smoothstep(.03,.46,q.y),band=smoothstep(0.,.30,w)*smoothstep(1.,.70,w);
    float3 hue=float3(smoothstep(.44,.80,w)+.42*smoothstep(.30,.06,w),smoothstep(.18,.46,w)*smoothstep(.96,.62,w),smoothstep(.58,.22,w));
    float in0=smoothstep(.55,.82,r)*smoothstep(.84,.80,r)*.05;                          // the sky inside the bow is a little brighter
    add=(band*.25+in0)*feet*up*power*lerp(.55,1.,T.lum(day));al=band*feet*up*power*.16;c=lerp(hue,1.,in0*step(band,.01));
}
else                                                     // 26 the image of a firework on the sea: a column of light, torn into bars by the waves
{
    // y runs from the viewer (-1) out to sea (1). Narrow far out, wide close by, and nothing left well before the rim of the card.
    float near0=saturate(.5-q.y*.5),wide=lerp(.13,.44,near0),sway=(sin(q.y*9.+Clock*2.3)*.07+sin(q.y*21.-Clock*3.1)*.04)*(.4+.6*near0),x0=(q.x+sway)/wide;
    float bar=T.n2(float2(q.x/wide*.9+s*7.,q.y*lerp(17.,10.,near0)-Clock*1.3))*.6+T.n2(float2(q.x/wide*1.9-s*3.,q.y*lerp(36.,23.,near0)+Clock*1.9))*.4;
    float body=saturate(exp(-x0*x0*1.5)*1.06-.06)*smoothstep(.94,.40,abs(q.x))*smoothstep(-.96,-.30,q.y)*smoothstep(.98,.45,q.y),live=smoothstep(0.,.06,u)*(1.-u)*(1.-u);
    add=body*smoothstep(.40,.70,bar+body*.09)*live*1.6*power;c=lerp(ca,1.15,smoothstep(.62,.9,bar)*.45);
}
// Fade where it runs into something solid.
al*=saturate((Scene-Here+4.)/(L<2?42.:L==22?520.:L==24?260.:6.));
Veil=saturate(al);
return max(c,0.)*Veil+max(c,0.)*add*1.35;
"""

SOLID = """
float3 P0=Pos-TransformLocalVectorToWorld(Parameters,Local);
float3 p=P0,L=Local,axis=normalize(Y.dice(seed,5.)-.5+float3(.02,.01,.03));
way=floor(MOTE(2)+.5);
float size=lerp(MOTE(9),MOTE(10),u)*smoothstep(0.,.05,t)*(1.-smoothstep(life-.28,life,t));
float3 v=float3(MOTE(4),MOTE(5),MOTE(6));
float3x3 M=float3x3(1,0,0,0,1,0,0,0,1);
if(way>4.5&&way<5.5)
{
    // Leaves the storm carries across the picture.
    float half0=Focus.w*.42,wide=2.*half0,quick=.55+.8*dice.x;
    on=dice.z<Storm.w;
    float2 at=dice.xy*wide+Drift.xy*quick;at=Focus.xy+(frac((at-Focus.xy)/wide+.5)-.5)*wide;
    float hop=.5+.5*sin(Clock*(1.1+dice.y)+seed*70.);
    p=float3(at,max(Y.land(at,Isle,Which),0.)+24.+hop*hop*lerp(90.,520.,dice.y));
    M=Y.turn(axis,Clock*(5.+6.*dice.x)+seed*60.);size=MOTE(9)*pow(Focus.w/8571.,.5);
}
else if(way>6.5)
{
    // Butterflies: a wandering path over the flowers, wings beating around the body.
    float k=Clock*MOTE(11)+seed*90.;float3 r=Y.dice(seed,3.);
    float3 a=float3(sin(k*(.5+r.x*.3))+.4*sin(k*1.7+r.y*9.),cos(k*(.6+r.y*.3))+.4*sin(k*1.3+r.z*9.),0);
    k+=.05;float3 b=float3(sin(k*(.5+r.x*.3))+.4*sin(k*1.7+r.y*9.),cos(k*(.6+r.y*.3))+.4*sin(k*1.3+r.z*9.),0);
    float beat=Clock*13.+seed*50.,rest=smoothstep(.62,.80,sin(Clock*.23+seed*30.)*.5+.5);
    p=P0+MOTE(17)*a;p.z+=lerp(46.+22.*sin(k*1.9)+9.*sin(beat),MOTE(18),rest);
    float w=lerp(sin(beat)*1.05,1.12+.16*sin(Clock*2.6+seed*9.),rest)*sign(L.y),c=cos(w),s=sin(w);
    L=float3(L.x,L.y*c-abs(L.z)*0.,abs(L.y)*sin(abs(w))*sign(w)*sign(Local.y)+L.z);
    float2 d=normalize((b-a).xy+1e-5);M=float3x3(d.x,-d.y,0,d.y,d.x,0,0,0,1);size=MOTE(9);on=MOTE(16)>Clock;
}
else if(way>5.5)
{
    // Carried off by the storm: it dashes, hangs in an eddy, turns over and dashes on.
    float2 d=normalize(v.xy+1e-4);float a=t*MOTE(11)*.55+seed*6.283;
    p.xy+=v.xy*(t-.50*(sin(t*2.6+seed*9.)-sin(seed*9.))/2.6)+d*MOTE(18)*.6*cos(a)+float2(-d.y,d.x)*MOTE(18)*.5*sin(a*.7);
    p.z+=v.z*t-.5*MOTE(8)*t*t+MOTE(18)*(1.+sin(a));p.z=max(p.z,Y.land(p.xy,Isle,Which)+22.);
    M=mul(Y.turn(axis,seed*6.+MOTE(11)*t),Y.turn(float3(0,0,1),seed*31.));
}
else if(way>2.5&&way<3.5)
{
    // Into the player's hands.
    float k=u*u*(3.-2.*u);p=lerp(P0+(dice-.5)*float3(1,1,.2)*2.*MOTE(17),Hero.xyz,k);p.z+=MOTE(8)*4.*u*(1.-u);
    M=Y.turn(axis,seed*6.+MOTE(11)*t);size=lerp(MOTE(9),MOTE(10),smoothstep(.7,1.,u))*smoothstep(0.,.12,u)*(1.-smoothstep(.93,1.,u));
}
else if(way>1.5&&way<2.5)
{
    float k=saturate(t/max(MOTE(20),.05));p+=v*k;p.z+=MOTE(8)*4.*k*(1.-k);
    M=Y.turn(normalize(float3(-v.y,v.x,0)+1e-4),MOTE(11)*k);
    if(MOTE(18)<-.5)
    {
        // A fish: nose first along its arc, with a flick of the tail.
        float3 D=normalize(float3(v.xy,v.z+MOTE(8)*4.*(1.-2.*k))+1e-4),X0=-D,Y0=normalize(cross(float3(0,0,1),X0)),Z0=cross(X0,Y0);
        float bend0=sin(t*31.+seed*9.)*.34*smoothstep(-6.,30.,L.x);L.y+=bend0*max(L.x,0.);
        M=transpose(float3x3(X0,Y0,Z0));size=lerp(MOTE(9),MOTE(10),u)*smoothstep(0.,.03,t)*(1.-smoothstep(life-.05,life,t));
    }
}
else if(way>.5&&way<1.5)
{
    // Bounces like a coin: three hops, each lower, then it lies still.
    float g=max(MOTE(8),1.),z=P0.z,vz=v.z,left=t,gone=0.,push=1.;
    float first=(vz+sqrt(max(vz*vz+2.*g*(z-MOTE(12)),0.)))/g;
    if(left<first){p.z=z+vz*left-.5*g*left*left;gone=left;}
    else
    {
        left-=first;gone=first;vz=(g*first-vz)*.46;p.z=MOTE(12);push=.55;
        [unroll] for(int i=0;i<3;i++)
        {
            float hop=2.*vz/g;
            if(left>=0.){if(left<hop){p.z=MOTE(12)+vz*left-.5*g*left*left;gone+=left*push;left=-1.;}else{left-=hop;gone+=hop*push;vz*=.46;push*=.55;}}
        }
    }
    p.xy+=v.xy*gone;
    float a=seed*6.283+MOTE(11)*gone;float3x3 yaw=Y.turn(float3(0,0,1),a);
    float tip=(1.-saturate((t-first*2.2)*3.))*(1.1+.5*sin(gone*9.+seed*9.));
    M=mul(yaw,Y.turn(float3(1,0,0),tip));
}
else if(way>3.5)
{
    p+=v*Y.glide(MOTE(7),t);p.z+=MOTE(18)*sin(Clock*2.1+seed*20.);M=Y.turn(float3(0,0,1),seed*6.283+MOTE(11)*t);
}
else
{
    // Thrown, then it flutters down and lies flat.
    p.xy+=(dice.xy-.5)*2.*MOTE(17);p.z+=(dice.z-.5)*MOTE(17)*step(.5,MOTE(16));
    float land=MOTE(20)>0.?MOTE(20):1.e6,s=min(t,land),e=Y.glide(MOTE(7),s);
    p+=Y.path(v*(MOTE(16)>0.?.75+.5*dice.z:1.),MOTE(7),MOTE(8),s);p.xy+=Wind.xy*(Wind.z*MOTE(13)*85.*(s-e*.35));
    float a=s*(3.4+2.*dice.x)+seed*50.;
    p.xy+=MOTE(18)*min(s*1.5,1.)*float2(sin(a),cos(a*.83));
    if(MOTE(12)>-9.e5)p.z=max(p.z,MOTE(12)+1.6);
    float3x3 fly=mul(Y.turn(axis,seed*6.283+MOTE(11)*s),Y.turn(float3(0,0,1),seed*31.));
    float3x3 lie=Y.turn(float3(0,0,1),seed*31.+s);float k=smoothstep(land-.05,land+.10,t);
    M=fly*(1.-k)+lie*k;
}
if(!on)size=0.;
"""


def sockets(m, storm=True):
    """What every vertex block reads."""
    s = {'Clock': m.time(), 'Birth': m.node('PerInstanceCustomData', data_index=0, const_default_value=0.),
         'Local': m.node('PreSkinnedPosition'), 'Pos': m.pos(), 'UV': m.uv(), 'Eye': m.node('CameraPositionWS'),
         'Wind': Shade.mood(m, 'Wind'), 'Focus': Shade.mood(m, 'Focus'),
         'Drift': (m.vector('Drift', 0, 0, 0, 0), 'RGBA'),       # how far the rain has travelled, xyz. w: how much longer the streaks are in a typhoon
         'Storm': (m.vector('Storm', 0, 0, 1500, 0), 'RGBA'),    # its speed, w the share of drops in use
         'Isle': (m.vector('Isle', 4000, 0, 7750, 9250), 'RGBA'), 'Which': m.scalar('Which', 0), 'Sea': m.scalar('Sea', 0), 'Wall': m.scalar('Wall', 0),   # Wall: how much cloud stands around the picture
         'Hero': (m.vector('Hero', 0, 0, 0, 0), 'RGBA')}
    return s


def ride(m, node):
    r = m.node('VertexInterpolator'); m.link(node, r); return r


def mote(new):
    m = new('M_Mote', unlit=True, blend=u.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True)
    s = sockets(m); bow = m.scalar('Bow', 0)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'Path of a sprite', dict(s, Bow=bow, LensHalf=m.scalar('Lens', .325)), FLY + ROUND + SPRITE))
    small = {k: s[k] for k in ('Clock', 'Birth', 'Wind', 'Focus', 'Drift')}
    small['Sheets'] = m.scalar('Sheets', 0); small['Wall'] = s['Wall']; small['Bow'] = bow
    a = ride(m, Shade.block(m, 'Picture, age, seed, power', small, FLY + LOOK, 4))
    b = ride(m, Shade.block(m, 'Tint and fade', small, FLY + TINT, 4))
    c = ride(m, Shade.block(m, 'Second tint', small, FLY + TWIN, 3))
    look = Shade.block(m, 'Painted pictures', {
        'UV': m.uv(), 'A': a, 'B': b, 'C': c, 'Clock': s['Clock'], 'Scene': m.node('SceneDepth'), 'Here': m.node('PixelDepth'),
        **Shade.moods(m, 'Key', 'KeyDir', 'Top', 'Side', 'Under', 'Haze', 'Zenith')}, PICTURE, 3, {'Veil': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Veil')
    m.save()


def bit(new):
    m = new('M_Bit', two_sided=True, tangent_space_normal=False)
    s = sockets(m)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'Path of a solid', s, FLY + ROUND + SOLID + 'return p+mul(M,L)*size-Pos;'))
    n = ride(m, Shade.block(m, 'Its normal', dict(s, N=m.node('VertexNormalWS')), FLY + ROUND + SOLID + 'return mul(M,N);'))
    tint = ride(m, Shade.block(m, 'Its colour', {'Clock': s['Clock'], 'Birth': s['Birth'], 'V': m.color()}, FLY + 'return V.rgb*Y.rgb(MOTE(3));'))
    side = m.node('TwoSidedSign')
    m.out('BASE_COLOR', m.custom('Back a shade darker', {'C': tint, 'S': side}, 'return C*(S>0.?1.:.86);'))
    m.out('NORMAL', m.custom('Facing', {'N': n, 'S': side}, 'return normalize(N)*S;'))
    m.out('ROUGHNESS', m.custom('Finish', {'UV': m.uv()}, 'return abs(UV.x-4.)<.5?.30:abs(UV.x-17.)<.5?.42:.82;', 1))
    m.out('METALLIC', m.custom('Metal', {'UV': m.uv()}, 'return abs(UV.x-4.)<.5?.55:0.;', 1))
    m.out('SPECULAR', m.scalar('Specular', .34))
    m.out('AMBIENT_OCCLUSION', m.color(), 'A')
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Keeps a little light of its own, more after dark', {'C': tint, 'UV': m.uv(), **Shade.moods(m, 'Top', 'Side', 'Key')},
                                        'return C*(abs(UV.x-13.)<.5?1.4:abs(UV.x-4.)<.5?.30*T.lum(Key.rgb)+.10:.05+.16*Top.a);'))
    m.save()


JOINTS = """
#define JOINT(i) GetPerInstanceCustomData(Parameters,i,0.)
struct FBone
{
    // Kind: 1 nods (around Y), 2 rolls (around X), 3 turns (around Z), 4 stretches along Y, 5 grows from its pivot. A minus sign mirrors it.
    float3 bend(float3 p,float3 o,float a,float kind,float solid)
    {
        float k=abs(kind),s,c;a*=sign(kind);if(k<.5)return p;
        float3 q=p-o*solid;sincos(a,s,c);
        if(k<1.5)q=float3(q.x*c+q.z*s,q.y,q.z*c-q.x*s);
        else if(k<2.5)q=float3(q.x,q.y*c-q.z*s,q.z*c+q.y*s);
        else if(k<3.5)q=float3(q.x*c-q.y*s,q.y*c+q.x*s,q.z);
        else if(k<4.5)q.y*=lerp(1.,1.+abs(a)*sign(a)*sign(kind),solid);
        else q*=lerp(1.,1.+a,solid);
        return q+o*solid;
    }
};
FBone B;
float3 V0=SOLID0>.5?Local:N0;
// The outer joint moves first, then everything rides on the inner one.
V0=B.bend(V0,float3(U4.x,U4.y,U5.x),JOINT(int(U3.y+.5)),U5.y,SOLID0);
V0=B.bend(V0,float3(U2.x,U2.y,U3.x),JOINT(int(U1.x+.5)),U1.y,SOLID0);
"""


def critter(new):
    m = new('M_Critter', tangent_space_normal=False)
    s = {'Local': m.node('PreSkinnedPosition'), 'N0': m.node('PreSkinnedNormal'), 'Pos': m.pos(), 'Any': m.node('PerInstanceCustomData', data_index=0, const_default_value=0.)}
    for i in range(1, 6): s['U%d' % i] = m.uv(i)
    m.out('WORLD_POSITION_OFFSET', Shade.block(m, 'Joints', dict(s, SOLID0=m.node('Constant', r=1.)), JOINTS + 'return TransformLocalVectorToWorld(Parameters,V0-Local);'))
    n = ride(m, Shade.block(m, 'Joints turn the normals too', dict(s, SOLID0=m.node('Constant', r=0.)), JOINTS + 'return TransformLocalVectorToWorld(Parameters,V0);'))
    tint = ride(m, Shade.block(m, 'Coat', {'V': m.color(), 'Any': s['Any']}, """
float k=GetPerInstanceCustomData(Parameters,8,0.),n=floor(k+.25);float3 c=saturate(float3(floor(n/65536.),floor(n/256.)-floor(n/65536.)*256.,n-floor(n/256.)*256.)/255.);
c=c*(c*(c*.305306+.682171)+.012523);return V.rgb*(k>0.?c:float3(1,1,1));"""))
    look = Shade.block(m, 'Feathers and fur', {'C': tint, 'N': n, 'UV': m.uv(), 'P': ride(m, s['Local']), 'Eye': m.node('CameraVectorWS'), **Shade.moods(m, 'Side', 'Key', 'Haze')}, """
float3 nn=normalize(N);float rim=pow(1.-saturate(dot(nn,normalize(Eye))),3.);
float soft=T.n3(P*float3(.16,.5,.5))-.5;bool fuzz=abs(UV.x-12.)<.5;
float3 c=C*(1.+(fuzz?soft*.16:0.))+(fuzz?C*rim*.22:0.);
Rough=fuzz?.92:abs(UV.x-17.)<.5?.30:.62;Lit=abs(UV.x-13.)<.5?C*1.2:0.;Nrm=nn;
return saturate(c);""", 3, {'Rough': 1, 'Lit': 3, 'Nrm': 3})
    m.out('BASE_COLOR', look, 'return'); m.out('ROUGHNESS', look, 'Rough'); m.out('EMISSIVE_COLOR', look, 'Lit'); m.out('NORMAL', look, 'Nrm')
    m.out('SPECULAR', m.scalar('Specular', .40)); m.out('AMBIENT_OCCLUSION', m.color(), 'A')
    m.save()


MOVIE = """
float2 p=UV;p.x*=1.9;float k=Clock/9.,cut=frac(k);int n=int(fmod(floor(k),4.));float t=cut*9.;
float3 c=0;
[branch] if(n==0)                                        // the boat and the very large moon
{
    float y=p.y;c=lerp(float3(1.,.42,.16),float3(.10,.07,.38),smoothstep(.30,1.,y));
    float2 m=p-float2(1.32-t*.02,.60+t*.012);c=lerp(c,float3(1.,.90,.60),smoothstep(.205,.195,length(m)));c+=float3(.5,.3,.12)*exp(-dot(m,m)*9.);
    float w=.34+.018*sin(p.x*13.+t*2.6)+.010*sin(p.x*29.-t*3.4);c=lerp(c,lerp(float3(.02,.14,.36),float3(.06,.36,.62),y/.36),step(y,w));
    float2 b=p-float2(.30+t*.075,.375+.014*sin(t*2.3));b=float2(b.x*cos(.07*sin(t*1.7))-b.y*sin(.07*sin(t*1.7)),b.y);
    c=lerp(c,float3(.95,.93,.86),step(abs(b.x+.0),.17-b.y*-.35)*step(b.y,.03)*step(-.07,b.y));
    c=lerp(c,float3(1.,.24,.18),step(.02,b.x)*step(b.x,.15-(b.y-.05)*.42)*step(.05,b.y)*step(b.y,.40));
    c=lerp(c,float3(1.,.72,.20),step(b.x,.0)*step(-.11+(b.y-.05)*.40,b.x)*step(.05,b.y)*step(b.y,.31));
    c=lerp(c,float3(.02,.14,.36),step(y,w-.045));
}
else [branch] if(n==1)                                   // rocket past a ringed planet
{
    c=float3(.012,.016,.07);float2 g=p*14.+float2(t*2.2,0);float2 i=floor(g),f=frac(g)-.5;float h=T.h(int3(int2(i),3));
    c+=step(.80,h)*smoothstep(.10,.0,length(f+float2(h-.9,0)))*float3(.9,.95,1.);
    float2 q=p-float2(1.42-t*.035,.62);c=lerp(c,lerp(float3(.98,.42,.55),float3(.42,.16,.58),smoothstep(-.2,.2,q.x-q.y+.06*sin(q.y*40.))),smoothstep(.205,.198,length(q)));
    float ring=abs(length(float2(q.x*.94+q.y*.34,(q.y*.94-q.x*.34)*3.6))-.32);c=lerp(c,float3(1.,.82,.45),smoothstep(.028,.016,ring)*step(-.02,.12-q.y*.94+q.x*.34-step(length(q),.2)*.3));
    float2 r=p-float2(.35+t*.055+.0*sin(t),.30+t*.035);r=float2(r.x*.86+r.y*.5,r.y*.86-r.x*.5);
    c+=float3(1.,.55,.12)*smoothstep(.075*(1.+.3*sin(t*41.)),.0,abs(r.y))*smoothstep(-.42,-.13,r.x)*step(r.x,-.10)*1.5;
    float hull=max(abs(r.y)-.075*sqrt(saturate((.20-r.x)*4.)),max(r.x-.20,-.13-r.x));c=lerp(c,float3(.95,.96,1.),step(hull,0.));c=lerp(c,float3(1.,.30,.24),step(hull,0.)*step(.10,r.x));
    c=lerp(c,float3(.25,.75,1.),smoothstep(.036,.030,length(r-float2(.03,0))));c=lerp(c,float3(1.,.30,.24),step(abs(abs(r.y)-.085),.035)*step(-.14,r.x)*step(r.x,-.05));
}
else [branch] if(n==2)                                   // a car chase along the coast road
{
    c=lerp(float3(.30,.78,.98),float3(.96,.96,.88),smoothstep(1.,.35,p.y));
    [unroll] for(int l=0;l<2;l++){float sp=l?.30:.12;float x=p.x*(l?3.1:4.6)+t*sp*9.;float i=floor(x),h=T.h(int3(int(i),l,8)),top=(l?.34:.46)+h*(l?.26:.32);float f=frac(x);
        float3 wall=lerp(l?float3(.98,.55,.42):float3(.55,.72,.86),l?float3(.99,.82,.42):float3(.70,.80,.90),h);
        if(p.y<top&&f>.06&&f<.94){c=wall;float2 w=frac(float2(f*3.,p.y*13.));if(all(abs(w-.5)<.26))c=wall*.62;}}
    if(p.y<.26){c=float3(.25,.27,.32);c=lerp(c,float3(.95,.92,.80),step(abs(p.y-.12),.012)*step(frac(p.x*2.2+t*3.2),.55));}
    [unroll] for(int j=0;j<2;j++){float2 q=p-float2(j?.42+.05*sin(t*1.3):1.22+.07*sin(t*.9+1.),(j?.10:.15)+.006*sin(t*31.+j));float3 paint=j?float3(.16,.36,.95):float3(1.,.24,.20);
        float car=min(max(abs(q.x)-.19,abs(q.y-.075)-.040),max(abs(q.x+.01)-.105+q.y*.18,abs(q.y-.135)-.045));c=lerp(c,paint,step(car,0.));
        c=lerp(c,float3(.80,.95,1.),step(max(abs(q.x+.01)-.075,abs(q.y-.138)-.024),0.));c=lerp(c,float3(.05,.05,.07),step(min(length(q-float2(-.11,.032)),length(q-float2(.11,.032))),.036));
        if(j)c=lerp(c,frac(t*3.)<.5?float3(1.,.2,.2):float3(.3,.5,1.),step(length(q-float2(-.01,.188)),.020));}
}
else                                                     // the end, with a heart and two names nobody can read
{
    c=lerp(float3(.99,.55,.62),float3(.72,.32,.68),p.y);float2 q=(p-float2(.95,.40))*float2(1.,1.);float beat=1.+.07*pow(abs(sin(t*3.)),6.);
    float2 h=q/(.44*beat);h.x=abs(h.x);float d=h.y+h.x>1.?length(h-float2(.25,.75))-.35355:sqrt(min(dot(h-float2(0,1),h-float2(0,1)),dot(h-.5*max(h.x+h.y,0.),h-.5*max(h.x+h.y,0.))))*sign(h.x-h.y);
    c=lerp(c,float3(1.,.93,.90),smoothstep(.02,.0,d-.05));c=lerp(c,float3(.98,.20,.30),smoothstep(.02,.0,d));
    float3 ink=float3(1.,.95,.92);c=lerp(c,ink,step(abs(p.y-.19),.014)*step(abs(p.x-.95),.30*saturate(t*.5)));c=lerp(c,ink,step(abs(p.y-.12),.010)*step(abs(p.x-.95),.17*saturate(t*.5-.4)));
}
c*=smoothstep(0.,.03,cut)*smoothstep(1.,.97,cut);
float bar=step(.055,UV.y)*step(UV.y,.945);c*=bar;
float flick=.95+.05*sin(Clock*47.)*sin(Clock*31.);
return c*Amount*flick;
"""

PLATE = """
// UV runs over the lot in units of half a lot, the door side is -x.
float2 q=UV*2.-1.;q/=1.+.022*sin(Clock*2.6)*Breath;float2 a=abs(q);float px=max(length(ddx(q)),length(ddy(q)))+1e-4;
float2 e=max(a-1.02,0.);float d=length(e)+min(max(a.x,a.y)-1.02,0.)-.13;          // rounded square around the lot
float in0=smoothstep(px,-px,d),rim=smoothstep(px,-px,abs(d+.030)-.022),halo=exp(-max(d,0.)*9.)*(1.-in0);
float corner=step(.66,min(a.x,a.y));
float band=smoothstep(px,-px,abs(d+.030)-.058)*corner;
float slide=frac((q.x+q.y)*2.1-Clock*.32),line0=smoothstep(.0,.06,slide)*smoothstep(.50,.44,slide);
float3 c=lerp(Good.rgb,float3(1.,.115,.075),Bad);
float al=in0*(.26+.12*line0)+rim*.70+band*.98+halo*.22;
// An arrow at the door: this side faces the street.
float2 p=float2(-q.x-1.27-.030*sin(Clock*3.6),q.y);float ar=max(abs(p.y)*.80+p.x-.20,-p.x);
float arrow=smoothstep(px*1.2,-px*1.2,ar)*(1.-Bad)*Arrow;
al=max(al,arrow*.95);
c=lerp(c,1.,saturate(rim*.30+band*.72+arrow*.8));
float a0=saturate(al)*Amount;Veil=a0;
return c*lerp(1.,.55,Night.a)*a0*1.15;
"""


def build(new):
    mote(new)
    bit(new)
    critter(new)

    m = new('M_Movie', unlit=True)
    m.out('EMISSIVE_COLOR', Shade.block(m, 'Tonight on the big screen', {'UV': m.uv(), 'Clock': m.time(), 'Amount': m.scalar('Amount', 1.)}, MOVIE))
    m.save()

    m = new('M_Plate', unlit=True, blend=u.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True)
    look = Shade.block(m, 'The lot under a plan', {'UV': m.uv(), 'Clock': m.time(), 'Bad': m.scalar('Bad', 0), 'Amount': m.scalar('Amount', 1.), 'Arrow': m.scalar('Arrow', 0), 'Breath': m.scalar('Breath', 0),
        'Good': m.vector('Good', .012, .46, .38), 'Night': Shade.mood(m, 'Top')}, PLATE, 3, {'Veil': 1})
    m.out('EMISSIVE_COLOR', look, 'return')
    m.out('OPACITY', look, 'Veil')
    m.out('WORLD_POSITION_OFFSET', m.custom('A little closer to the lens, over kerbs and grass', {'P': m.pos(), 'Eye': m.node('CameraPositionWS')}, 'return normalize(Eye-P)*60.;'))
    m.save()
