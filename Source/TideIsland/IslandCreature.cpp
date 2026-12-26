#include "IslandMold.h"
#include "IslandFx.h"

// Heads, hair, hats, clothes, shoes and bags. Numbers are cm on the adult reference (IslandMold.h, Rest).
namespace Tide::Folk
{
namespace
{
constexpr C Lash0=0x2a2220,White0=0xf6f6f3,Black0=0x2b2f36,HiVis=0xd7f04a,Silver=0xe6ebee;
double Curve(std::initializer_list<P> Keys,double X)
{
    const P* K=Keys.begin();const int N=int(Keys.size());
    if(X<=K[0].X)return K[0].Y;
    for(int I=0;I+1<N;++I)if(X<=K[I+1].X)return FMath::Lerp(K[I].Y,K[I+1].Y,FMath::SmoothStep(0.,1.,(X-K[I].X)/(K[I+1].X-K[I].X)));
    return K[N-1].Y;
}

// ---------------------------------------------------------------- head
const FHoops& Head()
{
    static const FHoops H={
        Disc(V(5,0,123.4),0),Hoop(V(4.6,0,125.4),13,11,11.5,2.1),Hoop(V(4,0,130.5),19.6,17.5,18.2,2.1),Hoop(V(3,0,138.5),24.2,22.6,24.4,2.15),
        Hoop(V(2,0,147.5),26,25.8,27.6,2.2),Hoop(V(1.5,0,156.5),26.2,27.2,27.8,2.2),Hoop(V(1,0,165.5),24.4,26.4,25.8,2.15),
        Hoop(V(.5,0,173.5),19.2,21.6,20.6,2.1),Hoop(V(0,0,179.2),10.4,12.4,11.4,2),Disc(V(0,0,181.4),0)};
    return H;
}
// A point on the front of the face, and Lift above it.
V OnFace(double Y,double Z,double Lift=0)
{
    auto At=[](double Q,double H)
    {
        const FHoop R=HoopAt(Head(),H);
        const double S=FMath::Clamp(FMath::Abs(Q/FMath::Max(1.,R.Side)),0.,.98);
        return V(R.At.X+R.Front*FMath::Pow(1.-FMath::Pow(S,R.Pow),1./R.Pow),Q,H);
    };
    const V A=At(Y,Z);if(!Lift)return A;
    return A+V::CrossProduct(At(Y+.6,Z)-At(Y-.6,Z),At(Y,Z+.6)-At(Y,Z-.6)).GetSafeNormal()*Lift;
}
// A small dome that hugs the face. Flat squeezes the upper half, for open mouths.
void Spot(FMold& M,double Y,double Z,double RY,double RZ,double Lift,int Sides=12,double Flat=1,double Under=.7)
{
    static const double Ring[3]={.58,.93,1.05};const double High[3]={Lift*.86,Lift*.34,-Under};
    const int N=M.Around(Sides);TArray<V> Points;Points.Add(OnFace(Y,Z,Lift));
    for(int J=0;J<3;++J)for(int K=0;K<N;++K)
    {
        const double A=2*PI*K/N,S=FMath::Sin(A);
        Points.Add(OnFace(Y+RY*Ring[J]*FMath::Cos(A),Z+RZ*Ring[J]*(S>0?S*Flat:S),High[J]));
    }
    M.Grid(Points,{},{},3,N,true);
}
void Line(FMold& M,std::initializer_list<P> Path,double R0,double R1,double Lift=.35,int Sides=5)
{
    TArray<V> Points;for(const P& Q:Path)Points.Add(OnFace(Q.X,Q.Y,Lift));
    M.Cord(Points,R0,R1,Sides,2);
}
void BuildFace(FMold& M,int Kind)
{
    const bool Lashes=Kind&1,Old=(Kind&2)!=0;
    M.Made(ESurf::Skin);
    M.Paint(Skin).On(NeckRig);
    M.Loft({Hoop(V(-1.6,0,108),10,10,10.4,2,1,.75),Hoop(V(-1.4,0,116),9.6,9.8,9.8,2,1,.8),Hoop(V(-.6,0,124),9.8,10,10,2,.98,.68),Hoop(V(0,0,132),10.5,10.5,10.5,2,.95,.5)},16,2);
    M.On(Skull);
    const int From=M.Out.Points.Num();
    M.Loft(Head(),28,2);
    for(int I=From;I<M.Out.Points.Num();++I)
    {
        auto& Q=M.Out.Points[I];
        const double Cheek=FMath::Exp(-(FMath::Square((FMath::Abs(Q.At.Y)-16.8)/5.6)+FMath::Square((Q.At.Z-142.5)/4.6)))*(Q.At.X>8?.62:0.);
        Q.Ink*=FMath::Lerp(FVector3f(1),FVector3f(1.02f,.62f,.58f),float(Cheek));
        Q.Open=float(FMath::Lerp(.74,1.,FMath::SmoothStep(123.,133.,double(Q.At.Z))));
    }
    M.Paint(Skin,0xf2dcd2);Spot(M,0,145.4,2.9,2.4,2.7,10);
    for(int S:{-1,1})
    {
        M.Paint(Skin,0xfaf0ec);M.Ball(V(-.5,S*27.4,150.3),V(4.2,2.7,6.3),8,6,FRotator(0,S*16,S*-6));
        if(M.Fine()){M.Paint(Skin,0xd9aa9a);M.Ball(V(.9,S*29.,150.2),V(2.5,1.5,4.),7,4,FRotator(0,S*16,S*-6));}
    }
    if(Old&&M.Fine())for(int S:{-1,1}){M.Paint(Skin,0xe0c0b2);Line(M,{{S*14.6,148.2},{S*17.4,147.2}},.3,.2,.05,4);Line(M,{{S*14.8,150.2},{S*17.8,150.6}},.3,.2,.05,4);}
    // Eyes: glossy and dark, one sharp light in each.
    M.On(Eyes).Made(ESurf(17));
    for(int S:{-1,1})
    {
        const double Y=S*9.8,Z=151.2;
        M.Paint(Fixed,Lash0);Spot(M,Y,Z,3.7,5.3,1.5,14);
        if(M.Fine()){M.Paint(Fixed,0x5b4033);Spot(M,Y,Z-1.9,2.5,2.5,1.72,10,.6,-.9);}
        if(M.Near()){M.Paint(Fixed,0xffffff);Spot(M,Y+1.15,Z+2.1,1.35,1.5,2.05,8,1,-1.1);}
        if(M.Fine()){M.Paint(Fixed,0xd9d2cc);Spot(M,Y-1.3,Z-2.5,.7,.75,1.95,6,1,-1.1);}
        if(Lashes&&M.Near()){M.Paint(Fixed,Lash0).Made(ESurf::Paint);Line(M,{{Y-S*3.5,Z+4.2},{Y-S*.4,Z+6.2},{Y+S*3.1,Z+5.2},{Y+S*5.5,Z+3.4}},.8,.45,.5);M.Made(ESurf(17));}
    }
    M.On(Lids).Made(ESurf::Paint).Paint(Fixed,Lash0);
    if(M.Near())for(int S:{-1,1})Line(M,{{S*9.8-4.1,149.6},{S*9.8-2.2,152.3},{S*9.8,153.2},{S*9.8+2.2,152.3},{S*9.8+4.1,149.6}},.95,.95,.4);
    M.On(Brows).Paint(Hair,0xb8b0ac).Made(ESurf::Hair);
    if(M.Near())for(int S:{-1,1})Line(M,{{S*6.,162.8},{S*10.,164.6},{S*14.6,161.9}},Lashes?.75:1.05,Lashes?.45:.7,.4);
    M.On(Smile).Made(ESurf::Paint).Paint(Fixed,0x9b4a40);
    if(M.Near())Line(M,{{-6.3,141.3},{-3.6,138.4},{0,137.3},{3.6,138.4},{6.3,141.3}},.8,.8,.25);
    M.On(Mouth);
    if(M.Near())
    {
        M.Paint(Fixed,0x7a2d30);Spot(M,0,139.4,5.2,4.8,.75,14,.34);
        if(M.Fine()){M.Paint(Fixed,0xf08e88);Spot(M,0,136.7,3.1,1.7,1.05,10,1,-.3);M.Paint(Fixed,0xffffff);Spot(M,0,140.1,3.7,.9,1.1,10,.7,-.3);}
    }
}

// ---------------------------------------------------------------- hair
FRig HairRig(const V& A)
{
    // The crown can shrink under a hat, everything below the brim stays.
    FRig R;R.A=Skull;R.B=R.D=Scalp;const double T=FMath::SmoothStep(159.,167.5,A.Z);R.WA=float(1-T);R.WB=float(T);return R;
}
FRig LongRig(const V& A)
{
    if(A.Z>146)return HairRig(A);
    FRig R;R.A=Tail;R.B=R.D=Skull;const double T=FMath::SmoothStep(0.,1.,FMath::Clamp((146.-A.Z)/22.,0.,1.));R.WA=float(T);R.WB=float(1-T);return R;
}
using FAround=TFunctionRef<double(double)>;
// A shell over the skull from the crown down to a hairline. Angle 0 is the forehead, 180 the nape. Below the ears hair hangs straight.
// Lined: hair that hangs free of the jaw needs an inside, or one looks right through it from the front.
void Cap(FMold& M,FAround Edge,FAround Full,double Top,int Sides=28,int Most=7,double Lip=1.8,bool Lined=false)
{
    // Up close the shell falls into ten locks that bend a little on their way down and end in soft points.
    const bool Strands=M.Fine()&&M.Surf==ESurf::Hair;const int N=Strands?50:M.Around(Sides),R=M.Lod==0?Most+(Strands?1:0):M.Lod==1?4:3,Rows=R+1+(Lined?2:0);
    TArray<V> Points;TArray<double> Light,Clear;
    Points.Add(V(-2,0,181.4+Top*.78));Light.Add(1);Clear.Add(1);
    for(int J=1;J<=Rows;++J)
    {
        const double T=FMath::Min(1.,double(J)/R);
        for(int K=0;K<N;++K)
        {
            const double A=360.*K/N,Q=A>180?360-A:A,Turn=A/36.+.45*T*T*(A>180?-1:1)+.22*FMath::Sin(A*.0349+1.),In0=FMath::Abs(FMath::Frac(Turn)-.5)*2.,Comb=Strands?FMath::Pow(In0,2.6)*FMath::SmoothStep(.22,.75,T):0.;
            const double Low=Edge(Q)+(Strands&&Q>30?2.6*Comb-.7:0.);
            if(J>R+1){V In=OnHoop(HoopAt(Head(),FMath::Max(Low,148.)),A,J==R+2?-2.6:-3.8);In.Z=J==R+2?Low+3.5:FMath::Max(Low+6,150.);Points.Add(In);Light.Add(.5);Clear.Add(.3);continue;}
            const double Z=Low+(181.2-Low)*FMath::Cos(T*PI*.5);
            const FHoop H=HoopAt(Head(),FMath::Max(Z,148.));
            const double Body0=FMath::Lerp(Top,Full(Q),FMath::SmoothStep(0.,.75,T)),Lift=J>R?-1.2:Body0*(J==R?.72:1.)-Comb*FMath::Min(1.5,Body0*.36);
            V Q0=OnHoop(H,A,Lift*FMath::Min(1.,H.Side/14.));Q0.Z=(J>R?Z+Lip:Z)+Top*FMath::Square(FMath::Max(0.,1.-H.Side/27.));
            Points.Add(Q0);Light.Add(FMath::Lerp(1.05,.9,T)*(1.-.20*Comb));Clear.Add(J>R?.35:FMath::Lerp(1.,.8,T*T));
        }
    }
    M.Grid(Points,Light,Clear,Rows,N,true);
}
void Fringe(FMold& M,int Count,double From,double To,double Low,double Sweep,double Wide,double Thick)
{
    if(M.Lod==2)Count=FMath::Max(2,Count/2),Wide*=1.7;
    for(int I=0;I<Count;++I)
    {
        const double T=Count>1?double(I)/(Count-1):.5,Y=FMath::Lerp(From,To,T),W=1.-FMath::Square(T*2-1)*.12;
        const double End=Low+FMath::Square(Y/22)*3.+((I*7)%3-1)*1.1;
        M.Lock({V(7,Y*.62,178.5),V(19.4,Y*.93+Sweep*.4,177.2),OnFace(FMath::Clamp(Y+Sweep*.8,-24.,24.),FMath::Lerp(End,176.,.45),3.2),OnFace(FMath::Clamp(Y+Sweep,-24.,24.),End,1.5)},Wide*W,Thick,M.Lod==2?.74:.24,Rest::Face,7,3,.85);
    }
}
void BuildHair(FMold& M,EHair Style)
{
    M.Made(ESurf::Hair).Paint(Hair).On(HairRig);
    auto Short=[](double A){return Curve({{0,169},{34,168},{54,162},{70,151},{80,146},{88,149},{102,154},{118,144},{140,135},{180,132}},A);};
    auto Tight=[](double A){return Curve({{0,170},{38,167},{62,158},{78,150},{92,153},{106,150},{130,142},{180,139}},A);};
    switch(Style)
    {
    case EHair::Crop:
        Cap(M,Short,[](double A){return Curve({{0,4.8},{50,3.4},{85,2.3},{130,3.2},{180,4}},A);},5.4);
        Fringe(M,6,-18,14,166.5,4.5,6.8,2.3);break;
    case EHair::Quiff:
        Cap(M,Short,[](double A){return Curve({{0,5},{45,3},{80,1.7},{180,3.2}},A);},6);
        for(int I=0,N=M.Lod==2?3:5;I<N;++I)
        {
            // Swept up and over to one side, lower towards the ears.
            const double Y=FMath::Lerp(-16.,15.,double(I)/(N-1)),W=N==3?1.6:1.,Low=FMath::Square((Y-3)/18.)*6.5;
            M.Lock({V(22,Y*1.02,170),V(28.4-Low*.35,Y*1.04+1,177.8-Low*.4),V(23.5-Low*.3,Y*1.02+3,187-Low),V(8,Y*.95+4,190.4-Low),V(-10,Y*.8+3,186.2-Low*.7),V(-21,Y*.6+1,177.5)},7.2*W,5,.34,Rest::Face,8,3,.75);
        }
        break;
    case EHair::Fade:
        M.Paint(Hair,0xb9aca6);Cap(M,Short,[](double){return 1.;},2);
        M.Paint(Hair);Cap(M,[](double A){return Curve({{0,170.5},{30,169.5},{50,167},{90,163},{140,158},{180,156}},A)+1.1*FMath::Cos(A*.22);},[](double A){return Curve({{0,3.6},{60,2.2},{110,1.8},{180,2.2}},A);},7.6,28,6);
        Fringe(M,6,-19,15,165.2,-3.4,6.4,2.4);break;
    case EHair::Curtain:
        Cap(M,[](double A){return Curve({{0,174},{26,170},{50,162},{70,150},{86,145},{110,142},{140,134},{180,131}},A);},[](double A){return Curve({{0,4},{50,4.6},{90,4.2},{180,4.6}},A);},5.6,28,7,1.8,true);
        for(int S:{-1,1})
        {
            M.Lock({V(7,S*1.5,180.5),V(21.5,S*7,180.6),V(28,S*15,172.5),V(24.5,S*23.5,160.5),V(19.5,S*26.5,152.5)},7.4,4.4,.3,Rest::Face,8,3,.6);
            M.Lock({V(2,S*4,180.5),V(14.5,S*16,182),V(16,S*26,170),V(10,S*30,156),V(8,S*29.5,147.5)},8.4,4.4,.35,Rest::Face,8,3,.6);
        }
        break;
    case EHair::Bob:
        Cap(M,[](double A){return Curve({{0,168},{38,166},{52,152},{64,133},{84,128.5},{130,127},{180,126.5}},A);},[](double A){return Curve({{0,4},{50,5.2},{80,6.2},{180,5.4}},A);},5.8,30,8,3,true);
        Fringe(M,7,-18.5,18.5,159.2,.6,6.2,2.2);
        for(int S:{-1,1})M.Lock({V(17,S*19,176),V(21.5,S*25.5,163),V(19,S*29.8,146),V(18,S*27.5,129.5)},5.6,4,.5,Rest::Face,8,3,.7);
        break;
    case EHair::Long:case EHair::Wavy:
    {
        const bool Wave=Style==EHair::Wavy;
        M.On(LongRig);
        Cap(M,[Wave](double A){return Curve({{0,Wave?172.:168.},{36,168},{52,152},{66,134},{84,126},{180,122}},A);},[](double A){return Curve({{0,4},{60,5},{90,5.6},{180,5.6}},A);},5.8,30,8,3,true);
        if(Wave)for(int S:{-1,1})
        {
            M.Lock({V(8,S*(S>0?1:4),181),V(24.5,S*9,180.4),V(29,S*19,170),V(22,S*29,156),V(24,S*31,142),V(18,S*27,128),V(21,S*28,114),V(15,S*23,104)},7.6,5.6,.3,V(2,0,140),8,3,.6);
            M.Lock({V(2,S*28,160),V(4,S*33,146),V(0,S*31,132),V(4,S*33,118),V(-1,S*28,104)},8.6,6,.35,V(0,0,140),8,3,.7);
        }
        else
        {
            Fringe(M,7,-18.5,18.5,159.8,-.8,6.2,2.2);
            for(int S:{-1,1})M.Lock({V(14,S*20,175),V(18,S*26,162),V(14.5,S*29.6,144),V(12.5,S*27.5,127),V(12.5,S*24,111)},8,3.6,.35,V(0,0,138),8,3,.8);
        }
        const double Swell=Wave?2.2:0;const auto Whole=M.Mark();
        M.Shell({Hoop(V(0,0,164),24,29.6,30.4,2.1),Hoop(V(0,0,155),25.6,32,33.2,2.1),Hoop(V(-.4,0,145),26,33+Swell*.3,34.4+Swell*.3,2.1),Hoop(V(-1,0,134),26,33.2+Swell,34.4+Swell,2.1),Hoop(V(-1.8,0,124),23.5,31+Swell,32+Swell,2.15),Hoop(V(-2.6,0,114),20,27.4+Swell,28+Swell,2.2),Hoop(V(-3,0,103),18,23.5,24,2.2,.95),Hoop(V(-3,0,97),15,18.5,18,2.2,.9)},80,280,7,M.Fine()?48:16,2);
        if(M.Fine())M.Press(Whole,[Wave](const V& A){const double Q=FMath::RadiansToDegrees(FMath::Atan2(A.Y,-A.X)),U=(Q+100.)/22.+(Wave?.42*FMath::Sin(A.Z*.21):.10*FMath::Sin(A.Z*.12)),In0=FMath::Abs(FMath::Frac(U)-.5)*2.;return -1.9*FMath::Pow(In0,2.4)*FMath::SmoothStep(158.,142.,A.Z)+(FMath::FloorToInt(U)%2?.35:-.2);});
        break;
    }
    case EHair::Ponytail:
        Cap(M,Tight,[](double A){return Curve({{0,3},{90,2.5},{180,3.6}},A);},4);
        for(int S:{-1,1})M.Lock({V(19,S*20.5,170),V(22.6,S*23.6,160),V(21,S*26,149),V(18.6,S*26.6,142)},2,1.3,.2,Rest::Face,6,3,.8);
        M.Lock({V(3,-9,179.5),V(17,-3.5,179.6),V(24.4,8,172),V(22.6,18.6,162.5)},6.4,2.6,.35,Rest::Face,7,3,.6);
        M.On(Tail);M.Squeeze=nullptr;                                          // comes out at the back of the cap
        const auto Whole=M.Mark();M.Loft({Disc(V(-20,0,164),5),Disc(V(-27,0,167),5.4,1,.7),Disc(V(-35,0,166),9.4),Disc(V(-41.5,0,154),11.2),Disc(V(-43,0,138),10.4),Disc(V(-39.5,0,122),7),Disc(V(-36.5,0,112),0)},M.Fine()?24:11,M.Fine()?4:3,V::RightVector);
        if(M.Fine())M.Press(Whole,[](const V& A){const double U=FMath::Atan2(A.Y,-A.X-34.+(A.Z<120?-4.:0.))/.785+.5*FMath::Sin(A.Z*.09);return -1.5*FMath::Pow(FMath::Abs(FMath::Frac(U)-.5)*2.,2.4)*FMath::SmoothStep(176.,160.,A.Z);});
        M.Paint(Trim).Made(ESurf::Cloth);M.Loft({Disc(V(-24.2,0,166),6.6),Disc(V(-26.6,0,167),7.6),Disc(V(-29,0,167.2),6.6)},10,1,V::UpVector);
        break;
    case EHair::Bun:
        Cap(M,Tight,[](double A){return Curve({{0,3.2},{90,2.6},{180,3.4}},A);},4.4);
        for(int S:{-1,1})M.Lock({V(20,S*20,170),V(23.2,S*23.2,161),V(21.8,S*26,150),V(19.4,S*27.2,142.5)},1.9,1.3,.2,Rest::Face,6,3,.8);
        M.Ball(V(-9,0,193.5),V(13.4,13.8,11.6),14,9);
        if(M.Near()){M.Lock({V(3,-6,198),V(-6,2,206),V(-18,7,200),V(-21,4,190)},5,3,.4,V(-9,0,193),7,3,.5);M.Lock({V(-2,12,196),V(-11,9,204.5),V(-20,-3,200),V(-18,-11,191)},4.6,2.8,.4,V(-9,0,193),7,3,.5);}
        M.Paint(Trim).Made(ESurf::Cloth);M.Loft({Disc(V(-7,0,183.5),9.8),Disc(V(-7.6,0,186),11.4),Disc(V(-8,0,188.4),10)},12,1);
        break;
    case EHair::Twins:
        Cap(M,Tight,[](double A){return Curve({{0,3},{90,3.4},{180,3.4}},A);},4.4);
        Fringe(M,6,-17,17,160.4,.6,6.4,2.2);
        for(int S:{-1,1})
        {
            M.On(Tail).Paint(Hair).Made(ESurf::Hair);
            M.Loft({Disc(V(-8,S*25,147),4),Disc(V(-9,S*32,149),5.4),Disc(V(-9.5,S*39,142),7.8),Disc(V(-8.5,S*40.5,130),7.2),Disc(V(-7,S*37,118),4),Disc(V(-6,S*35.4,112.5),0)},9,3);
            M.Paint(Trim).Made(ESurf::Cloth);M.Ball(V(-8.6,S*30.6,148.6),V(4.6,4.2,5.2),8,5);
        }
        break;
    case EHair::Perm:
    {
        Cap(M,Short,[](double){return 5.;},7);
        const int N=M.Lod==0?34:M.Lod==1?22:12;const double Size=M.Lod==0?8.6:M.Lod==1?10:13;
        for(int I=0;I<N;++I)
        {
            const double U=1-1.32*(I+.5)/N,A=I*137.508,R=FMath::Sqrt(FMath::Max(0.,1-U*U)),X=FMath::Cos(FMath::DegreesToRadians(A))*R,Y=FMath::Sin(FMath::DegreesToRadians(A))*R;
            if(X>.55&&U<.42)continue;
            const double K=.9+Clay::Noise(I,3,77)*.25;
            M.Ball(V(-1+X*27.5,Y*29.5,159+U*25.5),V(Size*K,Size*K,Size*K*.95),8,5);
        }
        break;
    }
    case EHair::Pixie:
        Cap(M,[](double A){return Curve({{0,169},{36,167},{56,158},{72,146},{84,141},{96,145},{120,141},{180,131}},A);},[](double A){return Curve({{0,4.4},{60,3.8},{180,4.6}},A);},6);
        for(int I=0;I<(M.Lod==2?2:4);++I){const double Q=I*4.6;M.Lock({V(3-Q*.3,-11+Q,180.5),V(17.5,-3+Q*1.05,180.4),V(26.4,7+Q*.9,172),V(25,17+Q*.45,161-Q*.35)},6.2,3.2,.3,Rest::Face,7,3,.6);}
        break;
    case EHair::Thin:
    {
        // What is left: a soft band from temple to temple, and a few strands that do their best on top.
        M.On(Skull);
        const int N=M.Lod==0?20:M.Lod==1?12:7,Rows=M.Lod==2?3:5;TArray<V> Band;TArray<double> Light;
        for(int J=0;J<Rows;++J)for(int K=0;K<=N;++K)
        {
            const double A=FMath::Lerp(70.,290.,double(K)/N),Q=A>180?360-A:A,T=double(J)/(Rows-1);
            const double Low=Curve({{70,145},{84,142},{98,149},{116,143},{140,136},{180,132}},Q),High=Curve({{70,151},{82,158},{100,165},{130,168.5},{180,170}},Q),Z=FMath::Lerp(High,Low,T);
            const double Lift=J==0||J==Rows-1||K==0||K==N?-.9:4.3*FMath::Pow(FMath::Sin(PI*T),.45)*FMath::Lerp(.45,1.,FMath::SmoothStep(70.,96.,Q));
            Band.Add(OnHoop(HoopAt(Head(),Z),A,Lift));Light.Add(FMath::Lerp(1.05,.88,T));
        }
        M.Grid(Band,Light,{},Rows,N+1,false);
        if(M.Near())
        {
            auto Top=[](double X,double Y){double A=150,B=181.4;for(int I=0;I<14;++I){const double Z=(A+B)*.5;const FHoop H=HoopAt(Head(),Z);const double Dx=X-H.At.X;(FMath::Square(Dx/FMath::Max(.1,Dx>0?H.Front:H.Back))+FMath::Square(Y/FMath::Max(.1,H.Side))<1?A:B)=Z;}return V(X,Y,(A+B)*.5+.7);};
            for(int I=0;I<(M.Fine()?4:3);++I){const double X=9.5-I*(M.Fine()?5.6:7.6);M.Lock({Top(X,-24.6),Top(X-.8,-17),Top(X-2,-3),Top(X-3.2,11),Top(X-4.4,21)},1.9,.9,.3,V(0,0,150),6,3,.8);}
        }
        break;
    }
    default:break;
    }
}

// ---------------------------------------------------------------- hats and glasses
void Peak(FMold& M,double Long,double Z,double Droop) // the visor of a cap
{
    const int N=M.Lod==0?12:M.Lod==1?8:5;TArray<V> Points;
    for(int I=0;I<=N;++I)
    {
        const double U=2.*I/N-1,A=U*66,Out=Long*FMath::Pow(FMath::Max(0.,1-FMath::Pow(FMath::Abs(U),2.6)),.6);
        const V In=OnHoop(Hoop(V(0,0,Z),29.4,30,30.2),A),Far=In+V(Out,U*Out*.12,-Droop*Out/Long);const double Side=-U*U*3.4;
        for(const V& Q:{In+V(-2,0,Side+1),FMath::Lerp(In,Far,.55)+V(0,0,Side*.75+1.4),Far+V(0,0,Side*.6+.7),Far+V(-.4,0,Side*.6-.7),FMath::Lerp(In,Far,.5)+V(0,0,Side*.75-.4),In+V(-2,0,Side-1)})Points.Add(Q);
    }
    M.Grid(Points,{},{},N+1,6,true);
}
// Anything with a brim sits a little to the back of the head. The camera looks down on people, and this way it still finds their eyes.
const FTransform& Tipped()
{
    static const FTransform T=[]{const FRotator Up(8,0,0);const V Pivot(-12,0,164);return FTransform(Up,Pivot-Up.RotateVector(Pivot));}();
    return T;
}
void BuildHat(FMold& M,EHat Kind)
{
    M.Made(ESurf::Cloth).Paint(Hat).On(Skull);
    if(Kind==EHat::Cap||Kind==EHat::Bucket||Kind==EHat::Visor)M.Frame=Tipped();
    switch(Kind)
    {
    case EHat::Hood: // up against the weather: open around the face, down to the shoulders
    {
        M.Made(ESurf(17)).On(TFunction<FRig(const V&)>([](const V& A){FRig R;R.A=Skull;R.B=R.D=Chest;const double T=FMath::SmoothStep(113.,140.,A.Z);R.WA=float(.35+.65*T);R.WB=float(.65-.65*T);return R;}));
        const int N=M.Around(32),R0=M.Lod==0?9:M.Lod==1?5:4,Rows=R0+3;TArray<V> Q;TArray<double> Light,Clear;Q.Add(V(-4.5,0,189));Light.Add(1);Clear.Add(1);
        auto Edge=[](double A){return FMath::Lerp(171.,113.,FMath::SmoothStep(30.,74.,A));};
        auto At=[](double A,double Z,double Lift)
        {
            const FHoop H=HoopAt(Head(),FMath::Max(Z,149.));V P0=OnHoop(H,A,Lift*FMath::Min(1.,H.Side/14.));const double Slim=FMath::Lerp(.6,1.,FMath::SmoothStep(109.,147.,Z));
            P0.X=P0.X*Slim-1-3.5*FMath::SmoothStep(166.,184.,Z);P0.Y*=Slim;P0.Z=Z+7.5*FMath::Square(FMath::Max(0.,1.-H.Side/27.));return P0;
        };
        for(int J=1;J<=Rows;++J)for(int K=0;K<N;++K)
        {
            const double A=360.*K/N,Side=A>180?360-A:A,Low=Edge(Side),T=FMath::Min(1.,double(J)/R0);const int In=J-R0;
            if(In>0){Q.Add(At(A,In==1?Low-.7:Low+(In==2?2.5:10.),In==1?4.2:2.));Light.Add(In==1?.8:.5);Clear.Add(In==3?.3:.6);}
            else {Q.Add(At(A,Low+(181.2-Low)*FMath::Cos(T*PI*.5),6.4));Light.Add(1);Clear.Add(FMath::Lerp(1.,.8,T*T));}
        }
        M.Grid(Q,Light,Clear,Rows,N,true);
        M.Paint(Hat,0xd9d9d9);TArray<V> Rim;for(int I=-13;I<=13;++I)Rim.Add(At(I*6,Edge(FMath::Abs(I*6)),5.8));M.Cord(Rim,1.7,-1,6,1);
        if(M.Near()){M.Paint(Fixed,0xffffff);for(int S:{-1,1})M.Cord({V(15.4,S*7,117),V(18.4,S*7.4,111),V(20.6,S*7.2,102)},.7,.7,5,2);}
        break;
    }
    case EHat::Cap:case EHat::CapBack:
        if(Kind==EHat::CapBack)M.Frame=FTransform(FRotator(0,180,0),V(-1,0,0));
        M.Loft({Hoop(V(0,0,166),27,28,28,2,.6,.4),Hoop(V(0,0,161.5),29.4,30,30,2.1,.97,1,true),Hoop(V(0,0,169.5),28.8,29.2,29.4,2.1),Hoop(V(-.5,0,178.5),24,24.8,24.8),Hoop(V(-1,0,185.4),13.6,14.2,14.2),Disc(V(-1,0,187.8),0)},26,3);
        M.Paint(Hat,0xf0f0f0);if(Kind==EHat::Cap)Peak(M,18,163.2,1.2);else Peak(M,21,162.4,5);
        M.Paint(Trim);if(M.Near())M.Ball(V(-1,0,188),V(2,2,1.2),6,3);
        if(Kind==EHat::Cap)M.Ball(V(27.4,0,172.6),V(1.5,6.2,4.6),12,6,FRotator(24,0,0));
        if(M.Fine()){M.Paint(Hat,0xc8c8c8);for(double A:{30.,90.,150.,210.,270.,330.}){const P D(FMath::Cos(A*PI/180),FMath::Sin(A*PI/180));M.Cord({V(D.X*29.8,D.Y*30.2,163),V(D.X*29,D.Y*29.5,170.5),V(D.X*24.2,D.Y*24.8,179.2),V(D.X*13.4-.5,D.Y*13.8,185.9),V(-1,0,188)},.3,.3,4,2);}}
        break;
    case EHat::Bucket:
        M.Loft({Disc(V(0,0,187.6),0),Hoop(V(0,0,187.4),14,14,14,2),Hoop(V(0,0,184.8),20.6,21.2,21.2,2,1.04,1,true),Hoop(V(0,0,176),26.4,27,27,2.1),Hoop(V(0,0,167),29.4,30.2,30.2,2.1,.96,.85,true),Hoop(V(0,0,161),34,33.6,33.4),Hoop(V(0,0,155.6),37.6,36.4,36.2,2,1.03,1,true),Hoop(V(0,0,156.6),36.2,35,34.8,2,.8,.7),Hoop(V(0,0,166),28.4,29.2,29.2,2,.6,.4)},28,3);
        if(M.Fine()){M.Paint(Hat,0xc4c4c4);for(double T:{.3,.62}){TArray<V> Q;const FHoop A=Hoop(V(0,0,FMath::Lerp(167.,155.6,T)),29.8+T*8,30.4+T*6.2,30.2+T*6);for(int I=0;I<=24;++I)Q.Add(OnHoop(A,I*15,.25));M.Cord(Q,.28,.28,4,1);}}
        M.Paint(Trim);if(M.Near())M.Ball(V(27.6,0,173.4),V(1.4,4.4,3.6),10,5,FRotator(18,0,0));
        break;
    case EHat::Beanie:
        M.Loft({Hoop(V(-1,0,164),29,30,30),Hoop(V(-2,0,176),28,29.4,29),Hoop(V(-4.5,0,187),18.6,20.4,19.8),Hoop(V(-6,0,193.6),7,8,7.6),Disc(V(-6.4,0,195),0)},24,3);
        M.Paint(Hat,0xe4e4e4);
        M.Loft({Hoop(V(-1,0,159.5),29.6,30.4,30.4,2,.9,.6),Hoop(V(-1,0,158.5),31.6,32.2,32.4,2),Hoop(V(-1,0,164),32.6,33.2,33.4),Hoop(V(-1,0,169.5),31.2,32,32),Hoop(V(-1.4,0,170.5),28.6,29.4,29.4,2,.8,.6)},M.Fine()?44:24,2);
        if(M.Fine())for(int I=0;I<M.Out.Points.Num();++I){auto& Q=M.Out.Points[I];const double R=FMath::Cos(FMath::Atan2(Q.At.Y,Q.At.X+1)*22);Q.Ink*=float(.93+.07*R);}
        M.Paint(Trim);if(M.Near())M.Patch({Hoop(V(-1,0,158.5),31.8,32.4,32.6),Hoop(V(-1,0,164),32.8,33.4,33.6),Hoop(V(-1,0,169.5),31.4,32.2,32.2)},-9,9,160.6,167,.5,3);
        break;
    case EHat::Visor:
        M.Loft({Hoop(V(0,0,161),29.4,30.2,30.2),Hoop(V(0,0,161),30.8,31.4,31.6),Hoop(V(0,0,168),30.4,31,31.2),Hoop(V(0,0,168.4),28.8,29.4,29.6)},24,1);
        Peak(M,18,163,1.4);M.Paint(Trim);M.Patch({Hoop(V(0,0,161),31,31.6,31.8),Hoop(V(0,0,168),30.6,31.2,31.4)},-12,12,162.4,167.4,.6,4);
        break;
    case EHat::Helmet:
        M.Made(ESurf(17));
        M.Loft({Hoop(V(0,0,166),27,28,28,2,.55,.4),Hoop(V(0,0,161.4),31.6,32.4,31.8,2.1,.95,1,true),Hoop(V(0,0,172),31.6,32.4,31.6,2.1),Hoop(V(-.5,0,184),24.4,25.4,24.6),Hoop(V(-.8,0,191.4),12,12.6,12),Disc(V(-.8,0,193.2),0)},26,3);
        M.Loft({Hoop(V(1,0,160.6),30,31,30.4),Hoop(V(1.5,0,160.4),36.4,34.4,34.2),Hoop(V(1,0,162.6),36,34.2,34),Hoop(V(0,0,164),31,32,31.4)},26,1);
        for(double Y:{-6.,0.,6.}){const double H=FMath::Square(Y/13);M.Cord({V(30.6,Y,168),V(25,Y,183-H*2),V(12,Y,192.4-H*2.4),V(-13,Y,192-H*2.4),V(-27,Y,181-H*2),V(-32,Y,168)},Y?1.1:1.9,-1,6,2);}
        M.Paint(Trim);M.Patch({Hoop(V(0,0,161.4),31.6,32.4,31.8,2.1),Hoop(V(0,0,172),31.6,32.4,31.6,2.1)},-14,14,165.5,172,.8,4);
        break;
    case EHat::Toque:
        M.Loft({Hoop(V(0,0,166),26,27,27,2,.7,.5),Hoop(V(0,0,161),29.8,30.6,30.6,2.1,1,1,true),Hoop(V(0,0,172),30,30.8,30.8),Hoop(V(-.5,0,174.5),30,30.6,30.6,2,.88,.7),Hoop(V(-1,0,181),35,35.6,35.6),Hoop(V(-1.5,0,189),34,34.6,34.6),Hoop(V(-2,0,195),24,24.4,24.4),Disc(V(-2,0,197.4),0)},26,3);
        if(M.Fine())for(int I=0;I<M.Out.Points.Num();++I){auto& Q=M.Out.Points[I];if(Q.At.Z>174)Q.Ink*=float(.965+.035*FMath::Cos(FMath::Atan2(Q.At.Y,Q.At.X)*13));}
        break;
    case EHat::Headphones:
        M.Made(ESurf(17));
        M.Cord({V(-1,-31.5,152),V(-1,-32.4,166),V(-1,-25,181.5),V(-1,-12,189.6),V(-1,0,191.6),V(-1,12,189.6),V(-1,25,181.5),V(-1,32.4,166),V(-1,31.5,152)},2.3,2.3,8,2);
        for(int S:{-1,1})
        {
            M.Paint(Hat);M.Loft({Disc(V(-.5,S*29,150.5),7.4),Disc(V(-.5,S*32.4,150.5),9.8),Disc(V(-.5,S*36,150.5),8.8),Disc(V(-.5,S*37.2,150.5),0)},14,2);
            M.Paint(Fixed,Black0).Made(ESurf::Cloth);M.Loft({Disc(V(-.5,S*27.4,150.5),7),Disc(V(-.5,S*29.4,150.5),9.4),Disc(V(-.5,S*31.4,150.5),8.4)},12,1);M.Made(ESurf(17));
            if(M.Fine()){M.Paint(Trim);M.Loft({Disc(V(-.5,S*36.6,150.5),4),Disc(V(-.5,S*37.8,150.5),3.6),Disc(V(-.5,S*38,150.5),0)},10,1);}
        }
        break;
    default:break;
    }
}
void BuildWear(FMold& M,EWear Kind)
{
    M.Made(ESurf(17)).On(Skull);
    if(Kind==EWear::Pencil) // the builder's, always behind the right ear
    {
        const V A(17,30.6,155),B(-8,33.4,160.4);const V D=(B-A).GetSafeNormal();
        M.Paint(Fixed,0xf6b62f);M.Cord({A+D*3.4,B-D*3},1.25,1.25,6,1);M.Paint(Fixed,0xf2d3a0);M.Cord({A+D*3.5,A+D*.9},1.2,.45,6,1);M.Paint(Fixed,Black0);M.Cord({A+D,A},.5,.1,5,1);
        M.Paint(Fixed,Silver);M.Cord({B-D*3.1,B-D*1.6},1.34,1.34,6,1);M.Paint(Fixed,0xf28c96);M.Cord({B-D*1.7,B},1.25,1.1,6,1);
        return;
    }
    if(Kind==EWear::Flour) // the baker missed a spot. And another one
    {
        M.Made(ESurf::Paint).Paint(Fixed,0xffffff);
        Spot(M,16.2,144.6,3.9,2.2,.42,11,.8,.2);if(M.Near()){Spot(M,19.2,146.9,2.1,1.5,.4,9,1,.2);Spot(M,1.2,147.9,1.9,1.1,3.1,8,1,-1.6);Spot(M,-9.5,166.2,3.2,1.4,.45,9,1,.2);}
        return;
    }
    const bool Dark=Kind==EWear::Shades,Round=Kind==EWear::Round;
    const double RY=Round?7.4:7.8,RZ=Round?7.4:Dark?5.8:6.2,Pow=Round?2:3.2;
    for(int S:{-1,1})
    {
        TArray<V> Loop;const int N=Round?14:16;
        for(int I=0;I<=N;++I)
        {
            const double A=2*PI*(I%N)/N,Cs=FMath::Cos(A),Sn=FMath::Sin(A),E=2/Pow;
            Loop.Add(OnFace(S*9.9+RY*FMath::Pow(FMath::Abs(Cs),E)*(Cs<0?-1:1),151+RZ*FMath::Pow(FMath::Abs(Sn),E)*(Sn<0?-1:1),3.6));
        }
        M.Paint(Fixed,Round?0xb98a4a:Black0);M.Cord(Loop,Round?.6:.95,-1,5,1);
        if(Dark){M.Paint(Fixed,0x2a323c);Spot(M,S*9.9,151,RY,RZ,4.3,14,1,-2.4);if(M.Fine()){M.Paint(Fixed,0x7f97a8);Spot(M,S*9.9-2.4,153.2,1.5,1.2,4.45,7,1,-3.6);}}
        M.Paint(Fixed,Round?0xb98a4a:Black0);
        if(M.Near())M.Cord({OnFace(S*17.2,152.4,3.6),V(16,S*28.2,153.4),V(2,S*29.6,153.4),V(-3.5,S*28.4,150)},.65,.55,4,2);
    }
    if(M.Near())M.Cord({OnFace(-2.6,152.6,3.7),OnFace(0,153.4,3.9),OnFace(2.6,152.6,3.7)},.6,.6,4,1);
}

// ---------------------------------------------------------------- clothes
// The body under every top. Loose makes room, Hem is where it ends.
FHoops Trunk(double Loose,double Hem)
{
    const double G=Loose;
    return {Hoop(V(0,0,Hem),14.4+G,14.2+G,19.4+G,2.3,.97,.88),Hoop(V(0,0,FMath::Max(80.,Hem+9)),13.7+G,13+G,18.5+G,2.3),Hoop(V(.4,0,92),14.7+G,13+G,19.3+G,2.3),
        Hoop(V(.4,0,102),14.6+G,13.4+G,20+G,2.25),Hoop(V(0,0,109.4),12.4+G*.8,12.4+G*.8,18.2+G*.8,2.15),Hoop(V(-.6,0,114),10.6+G*.35,11+G*.35,13.2+G*.35,2.05),Hoop(V(-.9,0,117.2),10,10.3,10.7,2,1,.8)};
}
void Body(FMold& M,const FHoops& H,double Inner=3){FHoops Q=H;FHoop In=H[0];In.At.Z+=2.5;In.Front-=Inner;In.Back-=Inner;In.Side-=Inner;In.Ink=.55;In.Open=.4;In.Hard=false;Q[0].Hard=true;Q.Insert(In,0);M.On(TorsoRig);
    const auto Whole=M.Mark();M.Loft(Q,M.Fine()?26:20,M.Fine()?4:3);
    if(!M.Fine()||M.Surf!=ESurf::Cloth)return;
    // A shirt bunches a little over the waist, more at the sides than in front, and pulls from the armpits.
    M.Press(Whole,[](const V& A)
    {
        const double Turn=FMath::Atan2(A.Y,A.X),Side=FMath::Abs(FMath::Sin(Turn));
        return .62*FMath::Sin(A.Z*.74+1.9*FMath::Sin(Turn*2.+.7)+Turn)*FMath::Exp(-FMath::Square((A.Z-75.)/7.5))*(.30+.70*Side)+.55*FMath::Sin(A.Z*.52+Side*7.)*FMath::Exp(-FMath::Square((A.Z-99.)/7.))*FMath::SmoothStep(.35,.75,Side)*FMath::SmoothStep(1.02,.86,Side);
    });
    if(H[0].At.Z<65.6){const int Was=M.Slot;const C Ink0=M.Ink;M.Paint(Was,Clay::Mix(Ink0,0x000000,.07));FHoops R;for(double K:{H[0].At.Z+.15,H[0].At.Z+1.4,H[0].At.Z+2.7}){FHoop A=HoopAt(H,K);const double Up=K>H[0].At.Z+2?.25:.5;A.Front+=Up;A.Back+=Up;A.Side+=Up;A.Hard=false;R.Add(A);}M.Shell(R,0,359.9,.9,32,1);M.Paint(Was,Ink0);}   // the hem, sewn over
}
void Hand(FMold& M,int S)
{
    const int Old=M.Slot;const C Was=M.Ink;const ESurf Made=M.Surf;
    M.Paint(Skin).Made(ESurf::Skin).On(EBone(S<0?PalmL:PalmR));
    if(M.Fine())
    {
        // Palm, four fingers side by side and a thumb, all a little curled as a hand is when nobody thinks of it.
        M.Loft({Hoop(V(1.5,S*30.5,67.4),4.1,4.,3.9),Hoop(V(2.2,S*30.9,62.8),5,4.6,3.7),Hoop(V(3,S*31.2,58.4),5.7,5.3,3.5),Hoop(V(3.2,S*31.2,55.2),5.4,5.1,2.9),Hoop(V(3.3,S*31.1,53.8),4.2,4,1.9)},12,2);
        static constexpr double Reach[4]={5.6,6.6,6.2,4.7},Wide[4]={1.66,1.70,1.64,1.42};
        for(int I=0;I<4;++I){const double X=7.2-I*2.62,L=Reach[I];M.Paint(Skin,I%2?0xfbf4f1:0xffffff);M.Cord({V(X,S*31.3,57.6),V(X+.1,S*31.4,54.6-L*.32),V(X+.05,S*30.5,54.6-L*.76),V(X-.1,S*28.9,54.4-L)},Wide[I],Wide[I]*.82,6,1);}
        M.Paint(Skin);M.Cord({V(5.2,S*30.2,63.4),V(8.8,S*29.3,60),V(9.7,S*28.5,56.9),V(9.2,S*27.8,54.4)},2.3,1.55,8,2);M.Paint(Old,Was).Made(Made);return;
    }
    M.Loft({Hoop(V(1.5,S*30.5,67.4),4.1,4.,3.9),Hoop(V(2.2,S*30.9,62.8),5,4.5,3.7),Hoop(V(3.1,S*31.2,58),5.6,5,3.9),Hoop(V(3.9,S*31.1,53),4.9,4.5,3.3),Hoop(V(4.3,S*30.8,49.8),2.9,2.7,2),Disc(V(4.4,S*30.7,48.8),0)},10,2);
    if(M.Near())M.Cord({V(5.2,S*30.3,62.6),V(8.8,S*29.4,59.2),V(9.8,S*29.1,55.4)},2.2,1.7,6,2);
    M.Paint(Old,Was).Made(Made);
}
void BareArm(FMold& M,int S,double From=101)
{
    const int Old=M.Slot;const C Was=M.Ink;const ESurf Made=M.Surf;
    M.Paint(Skin).Made(ESurf::Skin).On(ArmRig(S));
    FHoops H;
    if(From>104)for(const FHoop& Q:{Disc(V(-.6,S*9.5,106.6),5.4),Disc(V(-.5,S*14.4,107.6),7.2),Disc(V(-.6,S*19.4,106.4),7.7),Disc(V(-.8,S*23.6,101),6.9)})H.Add(Q);   // a bare shoulder, rounded into the trunk
    else H.Add(Disc(V(-.7,S*23.5,From),6.2,1,.7));
    H.Add(Disc(V(-1,S*25.4,95),6));H.Add(Disc(Rest::Elbow(S),5.3));H.Add(Disc(V(0,S*29.1,76),5.1));H.Add(Disc(V(1.5,S*30.5,66.4),4.1));
    M.Loft(H,11,3);M.Paint(Old,Was).Made(Made);
    Hand(M,S);
}
// Short: ends above the elbow. Rolled: just below it. Long: at the wrist.
void Sleeve(FMold& M,int S,int Kind,double G=0,double Cuff=0)
{
    M.On(ArmRig(S));
    FHoops H={Disc(V(-.5,S*12.5,108.4),7.6+G*.6,1,.8),Disc(V(-.5,S*19.4,108),8+G),Disc(V(-.8,S*23.8,102.2),7.7+G)};
    if(Kind==0){H.Add(Disc(V(-1.1,S*26,93.6),7.9+G,.97,1,true));H.Add(Disc(V(-1.1,S*26,95),6.4+G,.55,.4));}
    else
    {
        H.Add(Disc(V(-1.2,S*25.8,95),7.1+G));H.Add(Disc(Rest::Elbow(S),6.7+G));
        if(Kind==1){H.Add(Disc(V(-.4,S*28.6,80.6),7+G,1,1,true));H.Add(Disc(V(-.5,S*28.5,82),5.6+G,.55,.4));}
        else {H.Add(Disc(V(.2,S*29.3,75.5),6.6+G));H.Add(Disc(V(1.2,S*30.2,68.6),6.1+G*.8,.98,1,true));H.Add(Disc(V(1.1,S*30.1,70),4.8,.55,.4));}
    }
    const auto Whole=M.Mark();M.Loft(H,M.Fine()?15:13,M.Fine()?5:3);
    if(M.Fine()&&M.Surf==ESurf::Cloth)
    {
        // Folds in the crook of the arm and where a long sleeve meets the hand.
        if(Kind)M.Press(Whole,[Kind](const V& A){return (.60*FMath::Exp(-FMath::Square((A.Z-87.)/6.))*FMath::SmoothStep(-6.,3.,A.X)+(Kind==2?.42*FMath::Exp(-FMath::Square((A.Z-73.)/4.)):0.)+.34*FMath::Exp(-FMath::Square((A.Z-101.)/5.)))*FMath::Sin(A.Z*1.02+A.X*.22);});
        else if(Cuff<=0){const int Was=M.Slot;const C Ink0=M.Ink;M.Paint(Was,Clay::Mix(Ink0,0x000000,.07));M.Loft({Disc(V(-1.1,S*26,93.5),7+G,.8,.6),Disc(V(-1.1,S*26,93.4),8.3+G),Disc(V(-1.1,S*25.8,95.6),8.35+G),Disc(V(-1,S*25.7,96.3),7.6+G)},18,1);M.Paint(Was,Ink0);}
    }
    if(Cuff>0)
    {
        const V A=Kind==2?V(1.4,S*30.4,67.4):Kind==1?V(-.4,S*28.7,79.8):V(-1.1,S*26.2,94.2),B=Kind==2?V(.9,S*29.9,71.4):Kind==1?V(-.7,S*28.3,84.2):V(-1,S*25.7,96.4);
        const double R=(Kind==2?6.1+G*.7:Kind==1?7.3+G:8.5+G);
        M.Loft({Disc(A,R-1.6,.7,.5),Disc(A,R+Cuff*.5),Disc((A+B)*.5,R+Cuff),Disc(B,R+Cuff*.5),Disc(B,R-1.2)},13,1);
    }
    if(Kind==2)Hand(M,S);else if(Kind==1){const int Old=M.Slot;const C Was=M.Ink;M.Paint(Skin).Made(ESurf::Skin);M.Loft({Disc(V(-.8,S*28,84),5.3,1,.6),Disc(V(0,S*29.1,76),5.1),Disc(V(1.5,S*30.5,66.4),4.1)},11,2);Hand(M,S);M.Paint(Old,Was).Made(ESurf::Cloth);}
    else BareArm(M,S);
}
void NeckBand(FMold& M,double R,double Thick,double Front=115.2,double Back=118.2)
{
    TArray<V> Q;const int N=M.Around(16);for(int I=0;I<=N;++I){const double A=2*PI*(I%N)/N;Q.Add(V(-1.2+(R+.2)*FMath::Cos(A),(R+.5)*FMath::Sin(A),FMath::Lerp(Back,Front,.5+.5*FMath::Cos(A))));}
    M.On(TorsoRig);M.Cord(Q,Thick,-1,6,1);
}
void Collar(FMold& M,double Gap,double High,double Out=0) // standing or folded, open at the front
{
    M.On(TorsoRig);
    M.Shell({Hoop(V(-.8,0,113.4),12+Out,12.2+Out,13+Out),Hoop(V(-1,0,116.6),11.8+Out,12.2+Out,12.4+Out),Hoop(V(-1.3,0,116.6+High),11.4+Out,12.2+Out,11.8+Out)},Gap,360-Gap,1.7,18,1);
}
void Wings(FMold& M) // points of a shirt collar
{
    if(M.Lod==2)return;M.On(TorsoRig);
    for(int S:{-1,1})
    {
        const V A(9.4,S*3.4,117.2),B(3.2,S*11.8,118.4),D(13.8,S*9.2,109.8);
        const V N=V::CrossProduct(B-A,D-A).GetSafeNormal()*double(S);const V Out=N.X<0?-N:N;TArray<V> Q;Q.Add((A+B+D)/3+Out*1.5);
        for(double K:{1.3,-.6})for(const V& X:{A,(A+B)*.5,B,(B+D)*.5+V(0,S*.5,0),D,(A+D)*.5})Q.Add(X+Out*K);
        M.Grid(Q,{},{},2,6,true);
    }
}
void Buttons(FMold& M,const FHoops& B,std::initializer_list<double> Heights,double Angle,C K,double R=.9)
{
    if(!M.Fine())return;const int Old=M.Slot;const C Was=M.Ink;M.Paint(Fixed,K).Made(ESurf(17));
    for(double Z:Heights){const V A=OnHoop(HoopAt(B,Z),Angle,.4);M.Ball(A,V(.7,R,R),6,4,FRotator(0,Angle,0));}
    M.Paint(Old,Was).Made(ESurf::Cloth);
}
// A badge that lies on a body: 0 round, 1 heart, 2 star, 3 wave.
void Badge(FMold& M,const FHoops& B,double Angle,double Z,double Size,int Shape,double Lift=.9)
{
    const int N=M.Lod==0?(Shape==2?20:18):M.Lod==1?10:6;TArray<V> Q;
    auto At=[&](double Y,double H,double Up){const FHoop R=HoopAt(B,Z+H);return OnHoop(R,Angle+FMath::RadiansToDegrees(Y/FMath::Max(6.,R.Front)),Up);};
    Q.Add(At(0,Shape==1?-.1*Size:0,Lift));
    for(int J=0;J<3;++J)for(int K=0;K<N;++K)
    {
        const double A=2*PI*K/N,Sn=FMath::Sin(A),Cs=FMath::Cos(A);double Y=Cs,H=Sn;
        if(Shape==1){const double T=PI*.5-A,X0=FMath::Sin(T);Y=X0*X0*X0*1.05;H=(13*FMath::Cos(T)-5*FMath::Cos(2*T)-2*FMath::Cos(3*T)-FMath::Cos(4*T))/15.;}
        if(Shape==2){const double R=.72+.30*FMath::Cos(5*(A-PI*.5));Y*=R*1.1;H*=R*1.1;}
        if(Shape==3){Y*=1.25;H=H*.42+FMath::Sin(Y*3.4)*.28;}
        const double R=J==0?.55:J==1?.94:1.04;Q.Add(At(Y*R*Size,H*R*Size,J==0?Lift*.94:J==1?Lift*.55:-.7));
    }
    M.Grid(Q,{},{},3,N,true);
}
void BuildTop(FMold& M,ETop Kind)
{
    M.Made(ESurf::Cloth).Paint(Top).On(TorsoRig);
    switch(Kind)
    {
    case ETop::Tee:case ETop::Stripe:case ETop::Print:
    {
        const FHoops B=Trunk(.8,64.5);Body(M,B);for(int S:{-1,1})Sleeve(M,S,0);
        M.Paint(Top,0xe2e2e2);NeckBand(M,10.4,1.5);
        M.Paint(Trim).On(TorsoRig);
        if(Kind==ETop::Stripe)for(double Z:M.Near()?std::initializer_list<double>{74.,83.,92.}:std::initializer_list<double>{79.,90.}){FHoops R;for(double K:{Z,Z+(M.Near()?3.6:5.4)}){FHoop Q=HoopAt(B,K);Q.Front+=.35;Q.Back+=.35;Q.Side+=.35;Q.Hard=false;R.Add(Q);}M.Shell(R,0,359.9,.8,20,1);}
        if(Kind==ETop::Print)Badge(M,B,0,92.5,8.6,1);
        if(Kind==ETop::Tee&&M.Near())Badge(M,B,-24,99,2.6,0);
        break;
    }
    case ETop::Polo:
    {
        const FHoops B=Trunk(.6,65);Body(M,B);for(int S:{-1,1})Sleeve(M,S,0);
        M.Paint(Trim);for(int S:{-1,1}){M.On(ArmRig(S));M.Loft({Disc(V(-1.1,S*26.3,94),7),Disc(V(-1.1,S*26.3,94),8.9),Disc(V(-1,S*25.9,96.2),9),Disc(V(-1,S*25.9,96.2),7.4)},13,1);}
        Collar(M,20,-1.2,.9);Wings(M);
        M.Paint(Top,0xececec).On(TorsoRig);M.Patch(B,-7,7,101,112.4,.5,3);Buttons(M,B,{104.5,108.5},0,White0);
        break;
    }
    case ETop::Shirt:
    {
        const FHoops B=Trunk(1.2,63);Body(M,B);for(int S:{-1,1})Sleeve(M,S,1,.1,.7);
        Collar(M,18,.6,.5);Wings(M);
        M.Paint(Top,0xf4f4f4).On(TorsoRig);M.Patch(B,-6,6,63.5,112.6,.5,3);
        if(M.Near()){M.Paint(Top,0xe6e6e6);M.Patch(B,-44,-22,94,102.5,.55,4);}
        if(M.Fine()){M.Paint(Top,0xd8d8d8);M.Patch(B,-45,-21,100.4,103,1.0,5);M.Paint(Fixed,White0).Made(ESurf(17));M.Ball(OnHoop(HoopAt(B,101.4),-33,1.2),V(.6,.8,.8),6,4,FRotator(0,-33,0));M.Made(ESurf::Cloth);}
        Buttons(M,B,{70,78,86,94,102,109},0,White0);
        break;
    }
    case ETop::Aloha: // holiday shirt: open collar, big flowers, a few leaves
    {
        const FHoops B=Trunk(1.5,64);Body(M,B);for(int S:{-1,1})Sleeve(M,S,0,.6);
        Collar(M,30,.2,1);Wings(M);
        M.Paint(Top,0xf2f2f2).On(TorsoRig);M.Patch(B,-5,5,64.5,110,.45,3);
        static const double Spots[][3]={{-34,97,5.6},{30,103,4.4},{36,82,6},{-24,76,5},{88,94,5},{-86,86,5.6},{140,98,6},{-146,100,5},{178,82,6.4},{118,74,4.6},{-116,72,4.4}};
        int I=0;for(const auto& Q:Spots){if(M.Lod==2&&I>4)break;const bool Leaf=I%4==3;if(Leaf)M.Paint(Fixed,0x3f9468);else M.Paint(Trim);Badge(M,B,Q[0],Q[1],Q[2],Leaf?3:2,.6);if(!Leaf&&M.Fine()){M.Paint(Fixed,0xffd65a);Badge(M,B,Q[0],Q[1],Q[2]*.26,0,1);}++I;}
        Buttons(M,B,{72,81,90,99},0,White0);
        break;
    }
    case ETop::Hoodie:
    {
        const FHoops B=Trunk(2.8,66);Body(M,B);
        M.Paint(Top,0xe0e0e0);M.Loft({Hoop(V(0,0,66),13,13,18,2.3,.7,.5),Hoop(V(0,0,62.4),16.2,16,21.2,2.3),Hoop(V(0,0,67.4),17.4,17.2,22.4,2.3),Hoop(V(0,0,68),15,15,20,2.3)},20,1);
        for(int S:{-1,1}){M.Paint(Top);Sleeve(M,S,2,1.1);M.Paint(Top,0xe0e0e0).On(ArmRig(S));M.Loft({Disc(V(1.5,S*30.5,66.4),4.6,.7,.5),Disc(V(1.5,S*30.5,66.4),6.1),Disc(V(.8,S*29.8,71.6),6.7),Disc(V(.7,S*29.7,72.2),5.4)},12,1);}
        // The hood lies on the shoulders like a thick scarf with a bag behind.
        M.Paint(Top,0xf2f2f2).On(TorsoRig);
        M.Loft({Hoop(V(11.6,-7,110.6),2.6,2.6,2.6),Hoop(V(7,-12.6,115.4),4.6,4.4,4.8),Hoop(V(-3,-14.6,118.4),5.8,5.2,6),Hoop(V(-12.5,-9,119.4),6.6,6,6.8),Hoop(V(-16,0,119.4),7,6.6,7),Hoop(V(-12.5,9,119.4),6.6,6,6.8),Hoop(V(-3,14.6,118.4),5.8,5.2,6),Hoop(V(7,12.6,115.4),4.6,4.4,4.8),Hoop(V(11.6,7,110.6),2.6,2.6,2.6)},9,2,V::UpVector);
        M.Ball(V(-17.4,0,110),V(6.4,11.5,9.4),12,7);
        M.Paint(Top,0xe8e8e8);M.Patch(B,-50,50,70,85,1.1,8);
        if(M.Fine()){M.Paint(Top,0xc4c4c4);for(int S:{-1,1})M.Cord({OnHoop(HoopAt(B,70.6),S*49,1.2),OnHoop(HoopAt(B,75),S*47,1.4),OnHoop(HoopAt(B,80),S*38,1.6),OnHoop(HoopAt(B,84.6),S*31,1.4)},.55,.55,5,2);M.Paint(Fixed,Silver).Made(ESurf::Metal);for(int S:{-1,1})M.Ball(V(13.4,S*4.6,112.2),V(.8,1.2,1.2),7,4);M.Made(ESurf::Cloth).Paint(Trim);for(int S:{-1,1})M.Ball(V(17.8,S*4.6,97.2-S),V(1.1,1.1,1.6),6,4);}
        if(M.Near()){M.Paint(Trim);for(int S:{-1,1})M.Cord({V(13.6,S*4.6,112),V(16.6,S*5,105),V(17.8,S*4.6,97.5-S)},.75,.75,5,2);}
        break;
    }
    case ETop::Jacket:
    {
        M.Paint(Trim);Body(M,Trunk(.2,66));NeckBand(M,10.2,1.4);
        const FHoops B=Trunk(2.8,62);M.Paint(Top).On(TorsoRig);M.Shell(B,17,343,2.2,22,3);
        for(int S:{-1,1})Sleeve(M,S,2,.9,.9);
        Collar(M,26,3.2,1.6);
        if(M.Near()){M.Paint(Fixed,Silver).Made(ESurf::Metal);for(int S:{-1,1})M.Cord({OnHoop(HoopAt(B,63),S*17,.2),OnHoop(HoopAt(B,80),S*17,.2),OnHoop(HoopAt(B,96),S*17,.2),OnHoop(HoopAt(B,110),S*18,.2)},.55,-1,4,2);M.Made(ESurf::Cloth);}
        M.Paint(Top,0xd9d9d9);for(int S:{-1,1})M.Patch(B,S>0?30:-56,S>0?56:-30,70,72.4,.6,4);
        break;
    }
    case ETop::Cardigan:
    {
        M.Paint(Trim);Body(M,Trunk(0,67));NeckBand(M,10.2,1.4);
        const FHoops B=Trunk(2.2,57);M.Paint(Top).On(TorsoRig);
        M.Shell(B,24,336,2,22,3);for(int S:{-1,1})Sleeve(M,S,2,.8,.6);
        M.Paint(Top,0xdadada).On(TorsoRig);
        for(int S:{-1,1})M.Shell(B,S>0?20:-29,S>0?29:-20,2.6,3,3);
        M.Loft({Hoop(V(0,0,59),13,13,18,2.3,.7,.5),Hoop(V(0,0,55.4),14.6,16.4,21.4,2.3),Hoop(V(0,0,59.6),14.8,17,22,2.3),Hoop(V(0,0,60),13,15,20,2.3)},20,1);
        Buttons(M,B,{66,75,84,93},24,White0,1.1);
        break;
    }
    case ETop::Tank:
    {
        M.Paint(Skin).Made(ESurf::Skin);M.On(TorsoRig);
        M.Loft({Hoop(V(0,0,94),13,12,18,2.3),Hoop(V(.4,0,102),14,12.8,19.4,2.25),Hoop(V(0,0,109.4),12,12,17.8,2.15),Hoop(V(-.6,0,114),10.4,10.8,13,2.05),Hoop(V(-.9,0,117.2),9.6,9.8,10,2)},18,2);
        for(int S:{-1,1})BareArm(M,S,110);
        M.Paint(Top).Made(ESurf::Cloth).On(TorsoRig);
        const FHoops B={Hoop(V(0,0,64.5),15,14.8,20,2.3,.97,.9),Hoop(V(0,0,80),14.4,13.7,19.1,2.3),Hoop(V(.4,0,92),15.4,13.7,19.9,2.3),Hoop(V(.4,0,101),15,13.9,20,2.25),Hoop(V(.4,0,103),12,11,16,2.25)};
        Body(M,B);
        for(int S:{-1,1})M.Loft({Hoop(V(14,S*8.6,99),1.2,1.2,3.4),Hoop(V(12.6,S*9.2,108),1.2,1.2,3),Hoop(V(5,S*9.8,114.6),1.2,1.2,2.8),Hoop(V(-6,S*9.8,114.8),1.2,1.2,2.8),Hoop(V(-12.6,S*9.2,107),1.2,1.2,3),Hoop(V(-13,S*8.6,99),1.2,1.2,3.4)},6,2,V::UpVector);
        M.Paint(Trim);Badge(M,B,0,87,7.4,3);
        break;
    }
    case ETop::Track:
    {
        const FHoops B=Trunk(2,63.5);Body(M,B);
        for(int S:{-1,1}){M.Paint(Top);Sleeve(M,S,2,.8,.5);if(M.Near()){M.Paint(Trim).On(ArmRig(S));M.Loft({Hoop(V(-.8,S*32.6,102),1.1,1.1,2),Hoop(V(-1.2,S*34,95),1.1,1.1,2),Hoop(V(-1.5,S*35.2,86.5),1.1,1.1,2),Hoop(V(.2,S*36.2,75.5),1.1,1.1,2),Hoop(V(1.2,S*36.2,70),1.1,1.1,2)},5,2,V::ForwardVector);}}
        M.Paint(Trim).On(TorsoRig);
        // Pale yoke over chest and shoulders, the way school tracksuits are cut.
        FHoops Yoke;for(double Z:{99.,103.,107.,110.,113.}){FHoop Q=HoopAt(B,Z);Q.Front+=.7;Q.Back+=.7;Q.Side+=.7;Yoke.Add(Q);}
        M.Loft(Yoke,20,1);Collar(M,9,3.6,.8);
        if(M.Near()){M.Paint(Fixed,Silver).Made(ESurf::Metal);M.Cord({OnHoop(HoopAt(B,64),0,.3),OnHoop(HoopAt(B,80),0,.3),OnHoop(HoopAt(B,96),0,.4),OnHoop(HoopAt(B,110),0,1.2)},.6,-1,4,2);}
        break;
    }
    case ETop::Cook:
    {
        const FHoops B=Trunk(1.4,62);Body(M,B);for(int S:{-1,1})Sleeve(M,S,1,.5,1);
        Collar(M,12,2.4,.4);
        M.Paint(Top,0xe9e9e9).On(TorsoRig);M.Shell({HoopAt(B,63),HoopAt(B,80),HoopAt(B,96),HoopAt(B,111)},-20,24,1.6,5,2);
        for(double A:{-13.,16.})Buttons(M,B,{74,84,94,104},A,Black0,1.3);
        M.Paint(Trim);NeckBand(M,11,2,113.4,117.4);if(M.Near()){M.Ball(V(11.4,0,112),V(2.6,3,2.6),7,4);for(int S:{-1,1})M.Lock({V(12.4,S*1,111),V(14.6,S*3.6,107),V(15.8,S*5.4,102)},2.8,1.2,.6,V(0,0,106),6,2,.5);}
        break;
    }
    case ETop::LabCoat:
    {
        M.Paint(Trim);Body(M,Trunk(0,68));Collar(M,20,.4);Wings(M);
        const FHoops B=Trunk(2.2,80);M.Paint(Top).On(TorsoRig);M.Shell(B,15,345,2,22,2);for(int S:{-1,1})Sleeve(M,S,2,.8,.4);
        M.Paint(Top).On(TFunction<FRig(const V&)>(SkirtRig));
        M.Shell({Hoop(V(0,0,42),19,18,24,2.3,.95),Hoop(V(0,0,60),17.4,17,22.6,2.3),Hoop(V(0,0,82),15.9,15.2,20.7,2.3)},13,347,2,22,3);
        M.Paint(Top,0xefefef).On(TorsoRig);
        if(M.Near())for(int S:{-1,1})M.Lock({V(6.6,S*10,115.6),V(13.4,S*9.4,109),V(17,S*6.6,99),V(17,S*4.4,90)},4,1.4,.25,V(0,0,100),6,2,.7);
        M.Paint(Top,0xe2e2e2);M.Patch(B,-46,-26,94,102,.7,4);if(M.Fine()){M.Paint(Fixed,0x3d8bff).Made(ESurf(17));const V A=OnHoop(HoopAt(B,102),-33,1.4);M.Cord({A-V(0,0,4),A+V(0,0,2.4)},.6,.6,5,1);}
        break;
    }
    case ETop::Raincoat: // down to the knee, shiny, wide sleeves. Its hood is EHat::Hood
    {
        const ESurf Wet=ESurf(17);M.Made(Wet);const FHoops B=Trunk(3.6,66);Body(M,B,4);
        M.On(TFunction<FRig(const V&)>(SkirtRig));
        M.Loft({Hoop(V(0,0,50),17,16,22,2.3,.5,.4),Hoop(V(0,0,42.4),21.6,20.6,26.8,2.3,.96,1,true),Hoop(V(0,0,60),19,18.6,24.2,2.3),Hoop(V(0,0,84),17.2,16.5,22,2.3)},22,3);
        for(int S:{-1,1}){M.Paint(Top).Made(Wet);Sleeve(M,S,2,2.4,1.3);}
        M.Paint(Top).Made(Wet);Collar(M,24,3.4,2.2);
        M.Paint(Top,0xdadada).On(TorsoRig);M.Patch(B,-8,8,67,111,.9,4);
        if(M.Near())for(int S:{-1,1})M.Patch(B,S>0?30:-58,S>0?58:-30,71,76.4,.9,4);
        Buttons(M,B,{72,83,94,105},0,White0,1.5);
        // A strip that shines in the headlights.
        M.Paint(Fixed,0xe6edf0).Made(ESurf::Metal).On(TFunction<FRig(const V&)>(SkirtRig));M.Shell({Hoop(V(0,0,50),20.9,20.2,25.9,2.3),Hoop(V(0,0,54.6),20.2,19.6,25.2,2.3)},0,359.9,.7,22,1);
        break;
    }
    case ETop::Puffer:
    {
        FHoops B=Trunk(4,62);FHoops Q;
        const double Seams[]={64.,73.,82.,91.,100.,108.5};
        for(int I=0;I<6;++I){FHoop A=HoopAt(B,Seams[I]);A.Front-=1.4;A.Back-=1.4;A.Side-=1.4;A.Ink=.72;A.Open=.7;A.Hard=false;Q.Add(A);if(I<5){FHoop F=HoopAt(B,(Seams[I]+Seams[I+1])*.5);F.Front+=.9;F.Back+=.9;F.Side+=.9;F.Hard=false;F.Ink=1.03;Q.Add(F);}}
        Q.Add(Hoop(V(-.6,0,114),12.6,13,15));Q.Add(Hoop(V(-.9,0,117),10,10.4,10.8));
        M.Loft(Q,20,2);
        for(int S:{-1,1})
        {
            M.Paint(Top).On(ArmRig(S));FHoops A;const V J[]={V(-.5,S*13,108.4),V(-.5,S*20,108.2),V(-.8,S*24.6,102),V(-1.1,S*26.4,95.6),V(-1.3,S*27.4,90),Rest::Elbow(S),V(-.6,S*28.6,80.6),V(.2,S*29.4,75),V(1.2,S*30.2,69)};
            for(int I=0;I<9;++I)A.Add(Hoop(J[I],I==0?9:I%2?10.6-I*.12:9.2-I*.14,I%2?1.03:.76,I%2?1:.75));M.Loft(A,13,2);Hand(M,S);
        }
        M.Paint(Trim).On(TorsoRig);M.Loft({Hoop(V(-.8,0,113.6),11.6,12,13),Hoop(V(-.9,0,116),13.6,14,14.4),Hoop(V(-1,0,120.4),14,14.6,14.6),Hoop(V(-1,0,122.6),12.6,13.2,13.2),Hoop(V(-1,0,121),11,11.4,11.4,2,.7,.5)},18,2); // scarf
        if(M.Near())M.Loft({Hoop(V(12.6,5,117),3,3,4.6),Hoop(V(17,7,110),2.4,2,5),Hoop(V(20,7.4,100),2,2,5),Hoop(V(20.4,7.2,92),1.8,1.8,5,2,.9)},8,2);
        break;
    }
    default:break;
    }
}
void BuildOver(FMold& M,EOver Kind)
{
    M.Made(ESurf::Cloth).Paint(Trim).On(TorsoRig);
    const FHoops B=Trunk(3.6,64);
    switch(Kind)
    {
    case EOver::Apron:
    {
        FHoops Bib;for(double Z:{82.,90.,98.,105.}){FHoop Q=HoopAt(B,Z);Bib.Add(Q);}
        M.Shell(Bib,-38,38,1.8,9,2);
        M.On(TFunction<FRig(const V&)>(SkirtRig));
        M.Shell({Hoop(V(0,0,45),20.4,18,24.6,2.3,.95),Hoop(V(0,0,62),18.8,18,23.6,2.3),Hoop(V(0,0,85),17.6,16.6,22,2.3)},-78,78,1.8,14,3);
        M.On(TorsoRig).Paint(Trim,0xd0d0d0);
        M.Loft({Hoop(V(0,0,82.4),15.6,15,20.4,2.3),Hoop(V(0,0,82.4),18.4,17.4,22.8,2.3),Hoop(V(0,0,86),18.4,17.4,22.8,2.3),Hoop(V(0,0,86),15.6,15,20.4,2.3)},20,1);
        if(M.Near())
        {
            for(int S:{-1,1})M.Cord({OnHoop(HoopAt(B,104),S*32,-.6),V(11,S*11.5,112.6),V(2,S*12.8,117),V(-8,S*10,118.6),V(-12.6,0,119)},1.1,1.1,5,2);
            for(int S:{-1,1}){M.Lock({V(-17.4,0,84.4),V(-20.6,S*5,88),V(-20.6,S*10,87),V(-18.4,S*6,83.4)},2.6,1.2,.5,V(0,0,84),6,2,.4);M.Lock({V(-17.6,0,84),V(-20,S*3.4,77),V(-19.6,S*5,69)},1.8,.9,.6,V(0,0,84),5,2,.6);}
            M.Paint(Trim,0xdedede);M.On(TFunction<FRig(const V&)>(SkirtRig));M.Shell({Hoop(V(0,0,62),19.8,19,24.6,2.3),Hoop(V(0,0,74),19,18,23.6,2.3)},-28,28,1.6,6,1);
        }
        M.On(TorsoRig).Paint(Fixed,White0);if(M.Near())Badge(M,B,0,95,4.6,1,2.6);
        break;
    }
    case EOver::Vest:
    {
        M.Paint(Trim);FHoops Q;for(double Z:{65.,78.,92.,102.,109.5,113.}){FHoop A=HoopAt(B,Z);if(Z>105)A.Side-=(Z-105)*.4;Q.Add(A);}
        M.Shell(Q,9,351,1.7,22,2);
        M.Paint(Fixed,Silver).Made(ESurf::Metal);
        for(double Z:{72.,87.}){FHoops R;for(double K:{Z,Z+4.6}){FHoop A=HoopAt(B,K);A.Front+=.5;A.Back+=.5;A.Side+=.5;R.Add(A);}M.Shell(R,9.5,350.5,1.2,22,1);}
        for(int S:{-1,1})M.Loft({Hoop(V(17.8,S*9.6,91),.9,.9,2.4),Hoop(V(18,S*9.8,101),.9,.9,2.4),Hoop(V(13.6,S*11,112),.9,.9,2.4),Hoop(V(3,S*11.6,117.4),.9,.9,2.4),Hoop(V(-9,S*11.2,116.4),.9,.9,2.4),Hoop(V(-16.4,S*10,107),.9,.9,2.4),Hoop(V(-17,S*9.6,91),.9,.9,2.4)},6,2,V::UpVector);
        break;
    }
    case EOver::Bib:
    {
        M.Paint(Low);FHoops Q;for(double Z:{76.,84.,94.,102.})Q.Add(HoopAt(B,Z));
        M.Shell(Q,-36,36,1.8,9,2);
        M.Loft({Hoop(V(0,0,72),15,15,20.6,2.3),Hoop(V(0,0,72),17,17,22.6,2.3),Hoop(V(0,0,84),17.4,16.6,22,2.3),Hoop(V(0,0,85),15,14.4,20,2.3)},20,1);
        for(int S:{-1,1})M.Loft({Hoop(OnHoop(HoopAt(B,100),S*27,.4),1,1,2.2),Hoop(V(12.6,S*11.4,112.4),1,1,2.2),Hoop(V(2,S*12,117.4),1,1,2.2),Hoop(V(-10,S*9.6,115.6),1,1,2.2),Hoop(V(-16.6,S*5,104),1,1,2.2),Hoop(V(-17,S*3,86),1,1,2.2)},6,2,V::UpVector);
        M.Paint(Low,0xdedede);M.Patch(B,-15,15,88,97.5,1,5);
        if(M.Near()){M.Paint(Fixed,0xe2b44c).Made(ESurf::Metal);for(int S:{-1,1})M.Ball(OnHoop(HoopAt(B,100.5),S*27,1.6),V(1.2,1.5,1.5),7,4);}
        break;
    }
    case EOver::Lanyard:
        for(int S:{-1,1})M.Cord({V(-11,0,118.4),V(-4,S*11.6,117.4),V(8,S*10.6,113),V(15.6,S*5,102),V(17.2,0,92)},.75,.75,4,2);
        M.Paint(Fixed,White0).Made(ESurf(17));M.Block(V(17.8,0,86.6),V(1.2,8.4,11.4),.5,FRotator(-3,0,0));
        M.Paint(Trim);M.Block(V(18.3,0,90.2),V(.8,8,3),.3,FRotator(-3,0,0));
        break;
    default:break;
    }
}
// A number to compete with. 0 is the paper bib in front and behind, 1..30 the digits as tens, as ones and alone, 31..60 the same in white for a jersey.
void BuildNumber(FMold& M,int Index)
{
    M.On(TorsoRig).Made(ESurf::Paint);const FHoops B=Trunk(3.4,64);constexpr double Turn=180./(PI*17.6);
    if(Index==0)
    {
        M.Paint(Fixed,0xfdfdfb);for(double Mid:{0.,180.}){M.Patch(B,Mid-39,Mid+39,79,103,1.0,9);}M.Paint(Fixed,0x12b5a6);for(double Mid:{0.,180.})M.Patch(B,Mid-39,Mid+39,100,103,1.25,9);return;
    }
    // Seven strokes: top, upper right, lower right, bottom, lower left, upper left, middle.
    static constexpr uint8 Lit[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};const bool Jersey=Index>30;const int Digit=(Index-1)%10,Place=(Index-1)%30/10;
    const double K=Jersey?1.25:1.,W=7.6*K,H=13.6*K,T=2.5*K,Low=(Jersey?90.:89.)-H*.5,X0=Place==0?-W-.9:Place==1?.9:-W*.5,Up=1.7;M.Paint(Fixed,Jersey?0xffffff:0x1c2830);
    const double Bars[7][4]={{0,W,H-T,H},{W-T,W,H*.5,H},{W-T,W,0,H*.5},{0,W,0,T},{0,T,0,H*.5},{0,T,H*.5,H},{0,W,(H-T)*.5,(H+T)*.5}};
    for(int I=0;I<7;++I)if(Lit[Digit]>>I&1){const double L=X0+Bars[I][0],R=X0+Bars[I][1],Z0=Low+Bars[I][2],Z1=Low+Bars[I][3];M.Patch(B,-R*Turn,-L*Turn,Z0,Z1,Up+I*.03,I==0||I==3||I==6?4:2);M.Patch(B,180-R*Turn,180-L*Turn,Z0,Z1,Up+I*.03,I==0||I==3||I==6?4:2);}
}
FRig PantsRig(const V& A)
{
    if(A.Z>70)return TorsoRig(A);
    const double Down=FMath::SmoothStep(0.,1.,FMath::Clamp((65.-A.Z)/11.,0.,1.))*.72,Side=FMath::SmoothStep(-7.,7.,A.Y);
    FRig R;R.A=ThighL;R.B=ThighR;R.D=Pelvis;R.WA=float(Down*(1-Side));R.WB=float(Down*Side);return R;
}
void Seat(FMold& M,double G=0)
{
    M.On(TFunction<FRig(const V&)>(PantsRig));
    M.Loft({Hoop(V(0,0,84),11.6+G,11+G,15.8+G,2.3),Hoop(V(0,0,76),11.8+G,11.3+G,16.2+G,2.3),Hoop(V(-.2,0,68),12.1+G,12+G,17+G,2.3),Hoop(V(-.3,0,61.5),11.4+G,12.6+G,16.6+G,2.2,.94,.8),Hoop(V(0,0,57.8),5,6,8,2,.9,.6)},20,2);
}
void BareLeg(FMold& M,int S,double From)
{
    const int Old=M.Slot;const C Was=M.Ink;const ESurf Made=M.Surf;
    M.Paint(Skin).Made(ESurf::Skin).On(LegRig(S));
    FHoops H;if(From>55)H.Add(Disc(V(.4,S*9.5,From),8.4,1,.7));
    H.Add(Disc(V(1,S*9.8,FMath::Min(From,50.)),7.6,1,.75));H.Add(Hoop(V(1.6,S*9.9,39.5),6.9,6.2,6.4));H.Add(Hoop(V(.2,S*10,29),5.9,7,6.2));H.Add(Hoop(V(-1,S*10.3,17),4.7,5,4.7));H.Add(Hoop(V(-1.5,S*10.4,7),4.7,5,4.7));
    M.Loft(H,12,3);
    M.Paint(Old,Was).Made(Made);
}
void Leg(FMold& M,int S,double Hem,double G=0,double Flare=0)
{
    M.On(LegRig(S));
    FHoops H={Hoop(V(0,S*8.2,72),9.4+G,9.6+G,8.6+G,2,1,.9),Hoop(V(.2,S*9.2,60),10+G,10.6+G,9.4+G,2,1,.9)};
    if(Hem<40)
    {
        H.Add(Hoop(V(1.2,S*9.8,47),8.9+G,9+G,8.7+G));H.Add(Hoop(V(1.6,S*9.9,38.5),8.3+G,8.1+G,8.1+G));H.Add(Hoop(V(.4,S*10,27),7.8+G,8.4+G,7.9+G));
        H.Add(Hoop(V(-.9,S*10.3,Hem),8.3+G+Flare,8.5+G+Flare,8.2+G+Flare,2,.97,1,true));H.Add(Hoop(V(-.9,S*10.3,Hem+2),6.2,6.4,6.2,2,.5,.4));
    }
    else {H.Add(Hoop(V(.9,S*9.9,Hem),10.4+G+Flare,10.8+G+Flare,10.2+G+Flare,2,.98,1,true));H.Add(Hoop(V(.9,S*9.9,Hem+2.4),8.2+G,8.6+G,8.2+G,2,.5,.4));}
    const auto Whole=M.Mark();M.Loft(H,M.Fine()?16:14,M.Fine()?5:3);if(!M.Fine())return;
    const bool Short=Hem>40;
    M.Press(Whole,[Hem,Short](const V& A)
    {
        if(Short)return .42*FMath::Sin(A.Z*.55+A.X*.35)*FMath::Exp(-FMath::Square((A.Z-59.)/5.));
        return FMath::Sin(A.Z*.86+A.X*.30)*(.62*FMath::Exp(-FMath::Square((A.Z-38.5)/6.))*FMath::SmoothStep(4.,-5.,A.X)+.60*FMath::Exp(-FMath::Square((A.Z-Hem-6.)/4.5))+.35*FMath::Exp(-FMath::Square((A.Z-60.)/5.)));
    });
    const int Was=M.Slot;const C Ink0=M.Ink;
    if(Short)
    {
        // Sewn hem and a cargo pocket with a flap on the outside.
        M.Paint(Was,Clay::Mix(Ink0,0x000000,.09));FHoops R;for(double K:{Hem+.1,Hem+1.5,Hem+2.8}){FHoop A=HoopAt(H,K);A.Front+=.42;A.Back+=.42;A.Side+=.42;A.Hard=false;R.Add(A);}M.Shell(R,0,359.9,.9,20,1);
        M.Paint(Was,Clay::Mix(Ink0,0x000000,.05));M.Patch(H,S*90-34,S*90+34,48.6,54.4,.9,6);M.Paint(Was,Clay::Mix(Ink0,0x000000,.14));M.Patch(H,S*90-36,S*90+36,53,55.4,1.4,6);
    }
    else
    {
        M.Paint(Was,Clay::Mix(Ink0,0x000000,.16));TArray<V> Seam;for(double K:{61.,53.,45.,38.5,32.,24.,17.,Hem+1.})Seam.Add(OnHoop(HoopAt(H,K),S*96,.05));M.Cord(Seam,.42,.42,4,1);   // the outer seam
        M.Paint(Was,Clay::Mix(Ink0,0x000000,.08));M.Patch(H,S*150-24,S*150+24,55,64,.7,5);
    }
    M.Paint(Was,Ink0);
}
void BuildLow(FMold& M,ELow Kind)
{
    M.Made(ESurf::Cloth).Paint(Low);
    switch(Kind)
    {
    case ELow::Trousers:Seat(M);for(int S:{-1,1})Leg(M,S,9);
        break;
    case ELow::Jeans:
        Seat(M);
        for(int S:{-1,1})
        {
            M.Paint(Low);Leg(M,S,13);
            M.Loft({Disc(V(-.9,S*10.3,10),6.6,.8,.5),Disc(V(-.9,S*10.3,9.6),9.2,1.55),Disc(V(-.8,S*10.3,14.6),9.4,1.6),Disc(V(-.8,S*10.3,14.8),7.6,1.2)},14,1);
            if(M.Fine()){M.Paint(Fixed,0xd9a24a);for(double Z:{10.8,13.6}){TArray<V> Q;for(int I=0;I<=14;++I){const double A=(I%14)*PI/7;Q.Add(V(-.85+9.35*FMath::Cos(A),S*10.3+9.35*FMath::Sin(A),Z));}M.Cord(Q,.24,.24,4,1);}M.Paint(Low);}   // gold thread
        }
        break;
    case ELow::Track:
        Seat(M,.4);
        for(int S:{-1,1})
        {
            M.Paint(Low);Leg(M,S,9,.5);
            M.Paint(Trim).On(LegRig(S));M.Loft({Hoop(V(0,S*18.6,72),1.9,1.9,.8),Hoop(V(.3,S*19.4,60),1.9,1.9,.8),Hoop(V(1.2,S*19.1,47),1.9,1.9,.8),Hoop(V(1.6,S*18.6,38.5),1.9,1.9,.8),Hoop(V(.4,S*18.5,27),1.9,1.9,.8),Hoop(V(-.9,S*19.1,9.4),1.9,1.9,.8)},6,2);
        }
        break;
    case ELow::Shorts:Seat(M,.3);for(int S:{-1,1}){Leg(M,S,45.5,.5,.6);BareLeg(M,S,52);}
        break;
    case ELow::Skirt:case ELow::Midi:
    {
        const bool Midi=Kind==ELow::Midi;const double Hem=Midi?25:46.5;
        M.On(TFunction<FRig(const V&)>(SkirtRig));const int From=M.Out.Points.Num();const auto Whole=M.Mark();const int Round0=M.Fine()?78:26;
        if(Midi)M.Loft({Hoop(V(0,0,28),20,19.6,21,2,.45,.35),Hoop(V(0,0,Hem),24.4,24,25.4,2,.97,1,true),Hoop(V(0,0,40),21.6,21,23,2.1),Hoop(V(0,0,55),17.4,17.6,20.2,2.2),Hoop(V(0,0,65),12.6,12.8,17,2.3),Hoop(V(0,0,76),11.8,11.6,16.2,2.3),Hoop(V(0,0,84),11.4,11,15.6,2.3)},Round0,3);
        else M.Loft({Hoop(V(0,0,50),19,18.6,20.6,2,.45,.35),Hoop(V(0,0,Hem),24.4,24,26,2,.97,1,true),Hoop(V(0,0,55),19.6,19.6,22.2,2.1),Hoop(V(0,0,65),12.8,13,17.2,2.3),Hoop(V(0,0,76),11.8,11.6,16.2,2.3),Hoop(V(0,0,84),11.4,11,15.6,2.3)},Round0,3);
        for(int I=From;M.Near()&&I<M.Out.Points.Num();++I)
        {
            auto& Q=M.Out.Points[I];const double A=FMath::Atan2(Q.At.Y,Q.At.X),K=FMath::Clamp((61-Q.At.Z)/16,0.,1.),W=FMath::Cos(A*(M.Fine()?13:7));
            Q.At.X*=float(1+.035*K*W);Q.At.Y*=float(1+.035*K*W);Q.Ink*=float(1-.10*K*(1-W)*.5);Q.Sway=float(.25*K);
        }
        if(M.Fine())M.Press(Whole,[](const V&){return 0.;});                   // the light has to know about the pleats
        for(int S:{-1,1})BareLeg(M,S,Midi?34:60);
        break;
    }
    default:break;
    }
}
constexpr int Lap=32;                                            // part id of a skirt whose wearer sits
void BuildLap(FMold& M,ELow Kind) // cloth over two knees. The hem hugs the legs, nobody looks into it
{
    const bool Midi=Kind==ELow::Midi;
    M.Made(ESurf::Cloth).Paint(Low).On(TFunction<FRig(const V&)>([](const V& A)->FRig{return A.Z>67?TorsoRig(A):LegRig(A.Y<0?-1:1)(A);}));
    if(Midi)M.Loft({Hoop(V(1,0,27),10.4,11.4,19,2.4,.4,.35),Hoop(V(1,0,23),12.6,14,21.6,2.4,.97,1,true),Hoop(V(1.2,0,31),12,13,21,2.5),Hoop(V(1.6,0,39),11.8,10.8,20.4,2.6),Hoop(V(1,0,50),11.4,10.6,20,2.6),Hoop(V(.2,0,62),12.2,12.4,18.4,2.4),Hoop(V(0,0,72),12,12,16.8,2.3),Hoop(V(0,0,84),11.4,11,15.6,2.3)},24,3);
    else M.Loft({Hoop(V(1.2,0,49),8.6,8.4,18,2.6,.4,.35),Hoop(V(1.2,0,45),10.6,10,20.4,2.6,.97,1,true),Hoop(V(.9,0,54),11.6,10.8,20.2,2.6),Hoop(V(.2,0,63),12.2,12.4,18.2,2.4),Hoop(V(0,0,72),12,12,16.8,2.3),Hoop(V(0,0,84),11.4,11,15.6,2.3)},24,3);
    for(int S:{-1,1})BareLeg(M,S,Midi?34:60);
}
void BuildShoe(FMold& M,EShoe Kind)
{
    for(int S:{-1,1})
    {
        const V O(0,S*10.7,0);
        M.On(EBone(S<0?SoleL:SoleR));M.Frame=FTransform(FRotator(0,S*5,0),O-FRotator(0,S*5,0).RotateVector(V(-1,0,0))+V(-1,0,0));
        auto SolePlate=[&](C K,double High,double G=0){M.Made(ESurf(17)).Paint(Fixed,K);M.Loft({Hoop(V(3.2,0,.2),14+G,13.4+G,7.6+G,2.5,.9,.8),Hoop(V(3.2,0,1.2),15+G,14.2+G,8.5+G,2.5),Hoop(V(3.2,0,High),15+G,14+G,8.5+G,2.5,1,1,true),Hoop(V(3.2,0,High+.1),13.4,12.4,7.4,2.5)},M.Fine()?26:18,1);
            if(M.Fine()){M.Paint(Fixed,Clay::Mix(K,((K>>8)&255)>140?C(0x6f7a84):C(0xffffff),.34));M.Shell({Hoop(V(3.2,0,High*.46),15.25+G,14.35+G,8.75+G,2.5),Hoop(V(3.2,0,High*.68),15.25+G,14.35+G,8.75+G,2.5)},0,359.9,.6,26,1);M.Paint(Fixed,K);}};   // the line round the sole
        switch(Kind)
        {
        case EShoe::Sneaker:
            SolePlate(White0,4);
            M.Made(ESurf::Cloth).Paint(Shoe);
            M.Loft({Hoop(V(3.2,0,3.6),14.2,13.2,8,2.4,.96,.9),Hoop(V(2.6,0,7.4),13.4,12.4,7.8,2.2),Hoop(V(-.4,0,11.4),9.8,9,6.8,2.1),Hoop(V(-2.6,0,15),6.2,6.8,6,2,1.03,1,true),Hoop(V(-2.6,0,13),4.6,5,4.4,2,.45,.4)},16,3);
            if(M.Near()){M.Paint(Trim);for(int Q:{-1,1})M.Cord({V(-6,Q*7.9,4.6),V(-1,Q*8.2,8.6),V(5,Q*7.8,5.2)},.85,.6,4,2);}
            if(M.Fine()){M.Paint(Fixed,White0);for(int I=0;I<3;++I)M.Cord({V(8.4-I*3,-3.4,9.4+I*1.7),V(9-I*3,0,10.2+I*1.7),V(8.4-I*3,3.4,9.4+I*1.7)},.55,.55,4,1);
                // Bow, toe cap, tongue and a tab at the heel.
                for(int Q:{-1,1}){M.Cord({V(2.2,Q*.4,14),V(4.6,Q*3.6,14.4),V(6.4,Q*5.2,12.2),V(4.8,Q*3.8,12.2),V(2.4,Q*.6,13.6)},.45,.45,4,2);M.Cord({V(2.3,Q*.3,13.9),V(5.4,Q*1.7,12.6),V(7.6,Q*3.,10.8)},.42,.42,4,1);}
                M.Shell({Hoop(V(3.2,0,3.8),14.6,13.4,8.5,2.4),Hoop(V(2.9,0,6),14.2,13,8.3,2.3),Hoop(V(2.6,0,7.7),13.4,12.6,7.9,2.2)},-58,58,.9,12,1);
                M.Paint(Shoe,0xe6e6e6);M.Lock({V(6.4,0,10.8),V(3.6,0,13.4),V(2.6,0,17.2)},3.2,1.1,.8,V(-4,0,10),7,2,.8);M.Paint(Trim);M.Lock({V(-12.6,0,7),V(-10.2,0,11.4),V(-9.2,0,16.2)},2.2,.9,.8,V(0,0,10),6,2,.8);}
            if(M.Lod<2){M.Frame=FTransform::Identity;M.Paint(Fixed,White0).Made(ESurf::Cloth).On(LegRig(S));M.Loft({Disc(V(-1.4,S*10.4,9),5.2),Disc(V(-1.1,S*10.3,15.4),5.7),Disc(V(-1,S*10.3,18.6),5.9),Disc(V(-1,S*10.3,18.8),4.8,.8)},12,1);} // socks belong to sneakers
            break;
        case EShoe::Slide:
            SolePlate(0x3a424b,4.4);
            M.Made(ESurf::Skin).Paint(Skin);
            M.Loft({Hoop(V(2.8,0,4.2),13,11.4,6.6,2.3,.96,.8),Hoop(V(2.4,0,6.6),12,11.6,6.5,2.2),Hoop(V(-.6,0,10),8.4,8.8,5.6),Hoop(V(-1.8,0,15),4.8,5.2,4.9)},14,2);
            if(M.Fine())for(int I=0;I<5;++I)M.Ball(V(14.6-I*I*.32,S*(-3.8+I*2.1),6),V(2.4-I*.18,1.5-I*.08,1.8),6,4);
            M.Made(ESurf(17)).Paint(Shoe);
            M.Shell({Hoop(V(5.4,0,4.6),4.4,4.4,8.9),Hoop(V(5.4,0,8),4.2,4.2,8.4),Hoop(V(5.2,0,10.6),4,4,5.6),Hoop(V(5.1,0,11.4),3.8,3.8,2)},0,360,1.2,14,2);
            break;
        case EShoe::Boot:
            SolePlate(0x4b4f55,3.6,.4);
            M.Made(ESurf(17)).Paint(Shoe).On(LegRig(S));
            M.Loft({Hoop(V(3,0,3.4),14.2,13,8.2,2.4,.95,.9),Hoop(V(2.2,0,8),13,12.4,8.6),Hoop(V(-.4,0,13.6),11,10.8,10),Hoop(V(-.2,0,20),10.6,10.8,10.4),Hoop(V(.4,0,27.4),11.2,11.2,11,2,1.06,1,true),Hoop(V(.4,0,25.6),9.4,9.6,9.2,2,.45,.4)},M.Fine()?22:16,3);
            if(M.Fine()){M.Paint(Shoe,0xdcdcdc);M.Loft({Disc(V(.4,0,25.2),10.9),Disc(V(.4,0,25.4),11.9),Disc(V(.4,0,27.8),12),Disc(V(.4,0,28),10.8)},22,1);M.Shell({Hoop(V(3,0,3.8),14.7,13.4,8.8,2.4),Hoop(V(2.6,0,6.6),14.1,13.1,9,2.2)},0,359.9,.8,22,1);for(int Q:{-1,1})M.Cord({V(-1.6,Q*11.4,26),V(-.2,Q*12.4,30.6),V(1.8,Q*11.4,26)},.8,.8,5,2);}
            break;
        case EShoe::Loafer:
            SolePlate(0x2c2a2a,2.6);
            M.Made(ESurf(17)).Paint(Shoe);
            M.Loft({Hoop(V(3.2,0,2.4),14.4,13,7.8,2.4,.95,.9),Hoop(V(2.6,0,6),13.6,12.4,7.6,2.2),Hoop(V(-.8,0,9.6),9.4,9,6.4),Hoop(V(-2.6,0,12),6,6.8,5.8,2,1.04,1,true),Hoop(V(-2.6,0,10.4),4.6,5.2,4.6,2,.45,.4)},M.Fine()?22:16,3);
            if(M.Fine()){M.Paint(Shoe,0xc8c8c8);M.Shell({Hoop(V(5.6,0,3),2.4,2.4,8.3,2.2),Hoop(V(5.4,0,6.6),2.5,2.5,7.8,2.2),Hoop(V(5,0,9),2.4,2.4,5.2),Hoop(V(4.8,0,9.9),2.2,2.2,2)},0,360,1,16,2);M.Shell({Hoop(V(3.2,0,2.8),14.7,13.3,8.1,2.4),Hoop(V(3,0,4),14.5,13.2,8.1,2.3)},0,359.9,.6,22,1);}
            break;
        case EShoe::Bare:                                       // on a board and in the water
            M.Made(ESurf::Skin).Paint(Skin);
            M.Loft({Hoop(V(2.6,0,.2),12,10.6,6,2.3,.9,.8),Hoop(V(2.8,0,2.2),13.4,11.8,7,2.2),Hoop(V(2.3,0,5.4),12,11.4,6.6,2.2),Hoop(V(-.6,0,9.6),8.4,8.8,5.6),Hoop(V(-1.8,0,15),4.8,5.2,4.9)},14,2);
            if(M.Fine())for(int I=0;I<5;++I)M.Ball(V(14.8-I*I*.32,S*(-3.9+I*2.15),2.6),V(2.5-I*.18,1.55-I*.08,1.9),6,4);
            break;
        default:break;
        }
    }
    M.Frame=FTransform::Identity;
}
void BuildBag(FMold& M,EBag Kind)
{
    M.Made(ESurf::Cloth).Paint(Bag).On(Chest);
    switch(Kind)
    {
    case EBag::Backpack:
    {
        const FHoops B={Hoop(V(-20,0,74),4.6,5.4,10,3),Hoop(V(-20.4,0,80),6.4,8.4,13.4,3),Hoop(V(-20.6,0,94),6.6,9,14,3),Hoop(V(-20,0,104),6.2,7.6,12.6,2.8),Hoop(V(-18.6,0,111),4.4,4.6,8.4,2.5)};
        M.Loft(Dome(Dome(B,1.6,false),2,true),18,2);
        M.Paint(Bag,0xdcdcdc);M.Patch(B,142,218,77,92,2.4,7);
        M.Paint(Trim);if(M.Near()){TArray<V> Z;for(int I=0;I<=8;++I)Z.Add(OnHoop(HoopAt(B,98+FMath::Sin(I*PI/8)*4.4),118+I*15.5,.2));M.Cord(Z,.7,.7,4,1);}
        M.Paint(Bag,0xc6c6c6);
        for(int S:{-1,1})M.Loft({Hoop(V(-16,S*9,108),1.4,1.4,2.8),Hoop(V(-6,S*12,116),1.4,1.4,2.8),Hoop(V(5,S*12.6,115.8),1.4,1.4,2.8),Hoop(V(14.4,S*12,105),1.4,1.4,2.8),Hoop(V(15.6,S*13.4,95),1.3,1.3,2.6),Hoop(V(9.6,S*18.4,85),1.2,1.2,2),Hoop(V(-4,S*19.4,80),1.1,1.1,1.8),Hoop(V(-14,S*15,79),1.1,1.1,1.8)},7,2,V::UpVector);
        M.Cord({V(-16.4,-3,112),V(-15.6,0,116.4),V(-16.4,3,112)},1,1,5,2);
        if(M.Fine())
        {
            // Net pockets at the sides with a bottle in one, straps that hold it all together, buckles.
            M.Paint(Bag,0xc9c9c9);for(int S:{-1,1})M.Patch(B,180+S*62-22,180+S*62+22,76,88,1.7,6);
            M.Paint(Bag,0xb4b4b4);for(int S:{-1,1})M.Cord({OnHoop(HoopAt(B,76.5),180+S*13,2.6),OnHoop(HoopAt(B,84),180+S*13,3.),OnHoop(HoopAt(B,95),180+S*13,.7),OnHoop(HoopAt(B,103),180+S*13,.6)},.9,.9,5,2);
            M.Cord({OnHoop(HoopAt(B,91.4),146,2.7),OnHoop(HoopAt(B,91.4),163,2.9),OnHoop(HoopAt(B,91.4),180,2.9),OnHoop(HoopAt(B,91.4),197,2.9),OnHoop(HoopAt(B,91.4),214,2.7)},.6,.6,4,1);
            M.Paint(Fixed,0x8fd0e6).Made(ESurf(17));const V Side0=OnHoop(HoopAt(B,86),242,1.);M.Loft({Disc(Side0-V(0,0,7),3),Disc(Side0+V(0,0,4),3.1),Disc(Side0+V(0,0,7),2.2)},12,1);M.Paint(Fixed,White0);M.Loft({Disc(Side0+V(0,0,6.6),2.1),Disc(Side0+V(0,0,9.4),2.)},10,1);
            M.Paint(Fixed,Silver).Made(ESurf::Metal);for(int S:{-1,1}){M.Block(V(16.5,S*13.2,96),V(1.4,6.6,2.6),.5);M.Block(OnHoop(HoopAt(B,87),180+S*13,3.4),V(1.6,3.,3.4),.5);}M.Ball(OnHoop(HoopAt(B,98),118,1.1),V(1.1,.9,1.8),7,4);M.Made(ESurf::Cloth);
        }
        break;
    }
    case EBag::Tote:
        M.On(TFunction<FRig(const V&)>([](const V& A){FRig R;R.A=Chest;R.B=R.D=Pelvis;const double T=FMath::SmoothStep(70.,100.,A.Z);R.WA=float(T);R.WB=float(1-T);return R;}));
        M.Loft({Hoop(V(-6,-29,50),8.6,8.6,3.4,3.4),Hoop(V(-6,-29.4,54),10.4,10.4,4.4,3.4),Hoop(V(-6,-29,70),11,11,3.6,3.4),Hoop(V(-6,-28.6,76),11.2,11.2,2.6,3.4,1,1,true),Hoop(V(-6,-28.6,75),10,10,1.6,3.4,.5,.4)},14,2);
        M.Paint(Trim);if(M.Near())M.Ball(V(-6,-33.6,62),V(5,.9,5),10,4);
        M.Paint(Bag,0xdddddd);for(int S:{-1,1})M.Cord({V(-6+S*7.6,-29,75),V(-4+S*6,-28,92),V(-1.4+S*3.4,-21.5,111.5),V(-.6+S*3,-15,115.6)},.9,.9,5,2);
        if(M.Fine()){M.Paint(Bag,0xd0d0d0);M.Loft({Hoop(V(-6,-28.8,72.6),11.2,11.2,3.2,3.4),Hoop(V(-6,-28.8,72.8),11.7,11.7,3.8,3.4),Hoop(V(-6,-28.6,76.4),11.8,11.8,3.3,3.4),Hoop(V(-6,-28.6,76.5),10.6,10.6,2.2,3.4)},20,1);M.Paint(Bag,0xb8b8b8);for(int S:{-1,1})for(double Y:{-32.7,-25.}){M.Block(V(-6+S*7.6,Y,71),V(3.4,.9,6.4),.4);}}
        break;
    case EBag::Sling:
        M.Loft({Hoop(V(9,-13,113.6),1,1,2.2),Hoop(V(16.6,-5,103),1,1,2.2),Hoop(V(17.6,6,91),1,1,2.2),Hoop(V(12,19,79),1,1,2.2)},6,2,V::UpVector);
        M.Loft({Hoop(V(9,-13,113.6),1,1,2.2),Hoop(V(-1,-14.4,117),1,1,2.2),Hoop(V(-13,-9,110),1,1,2.2),Hoop(V(-16.8,4,96),1,1,2.2),Hoop(V(-11,19.4,79),1,1,2.2)},6,2,V::UpVector);
        M.On(TFunction<FRig(const V&)>([](const V&){FRig R;R.A=Pelvis;R.B=R.D=Waist;R.WA=.6f;R.WB=.4f;return R;}));
        M.Block(V(1,25.6,68),V(27,7,19),2.6);M.Paint(Bag,0xd8d8d8);M.Block(V(1,29.4,72),V(27.6,1.6,12),1);
        M.Paint(Trim).Made(ESurf::Metal);if(M.Near())M.Block(V(1,30.6,66.6),V(5,1.2,2.6),.5);
        if(M.Fine()){for(double X:{-13.4,15.4})M.Ball(V(X,25.4,76.6),V(1.,.8,1.2),8,5);M.On(Chest);M.Block(V(18.6,2.,96.),V(1.2,5.2,3.),.5,FRotator(0,0,-42));}
        break;
    case EBag::Camera:
        M.Paint(Bag);for(int S:{-1,1})M.Cord({V(-11.6,0,118),V(-3,S*12,117.4),V(9,S*11.4,112),V(16.6,S*8.6,101),V(18.6,S*7.4,94)},.95,.95,5,2);
        M.Made(ESurf(17)).Paint(Fixed,Black0);M.Block(V(19,0,90),V(7,16.6,10.6),1.4);M.Block(V(19,0,96),V(6,7,3),.9);
        M.Loft({Disc(V(22,0,90),4.6),Disc(V(27,0,90),4.8),Disc(V(28,0,90),4,.8,1,true),Disc(V(27,0,90),3)},12,1,V::UpVector);
        M.Paint(Fixed,0x5f8fb8);M.Ball(V(26.8,0,90),V(1,3.2,3.2),8,4);
        break;
    case EBag::Ring:
        M.Made(ESurf(17)).On(TFunction<FRig(const V&)>([](const V&){FRig R;R.A=Pelvis;R.B=R.D=Waist;R.WA=.5f;R.WB=.5f;return R;}));
        for(int I=0;I<8;++I)
        {
            TArray<V> Q;for(int K=0;K<=3;++K){const double A=(I+K/3.)*PI/4;Q.Add(V(25*FMath::Cos(A),30*FMath::Sin(A),78));}
            FHoops H;for(const V& A:Q)H.Add(Disc(A,8));if(I%2)M.Paint(Fixed,0xffffff);else M.Paint(Bag);M.Loft(H,10,1,V::UpVector);
        }
        break;
    default:break;
    }
}
}

static constexpr int Covered=64;                                // added to a hairstyle worn under a hat
const TArray<uint16>& AllParts()
{
    static const TArray<uint16> List=[]
    {
        TArray<uint16> Out;auto Add=[&](EGroup G,int From,int Count,int Flag=0){for(int I=From;I<Count;++I)Out.Add(PartId(G,I|Flag));};
        Add(EGroup::Face,0,4);Add(EGroup::Hair,1,int(EHair::Count));Add(EGroup::Top,0,int(ETop::Count));Add(EGroup::Low,0,int(ELow::Count));Add(EGroup::Shoe,0,int(EShoe::Count));
        Add(EGroup::Hat,1,int(EHat::Count));Add(EGroup::Hair,1,int(EHair::Count),Covered);Add(EGroup::Bag,1,int(EBag::Count));Add(EGroup::Over,1,int(EOver::Count));Add(EGroup::Wear,1,int(EWear::Count));
        Add(EGroup::Low,int(ELow::Skirt),int(ELow::Count),Lap);Add(EGroup::Hold,1,int(EHold::Count));
        for(EHold H:{EHold::Bucket,EHold::Umbrella,EHold::Tea,EHold::Coffee,EHold::Tablet,EHold::Speaker,EHold::Fan,EHold::Ladle,EHold::Trolley,EHold::ShopBag,EHold::PaperBag,EHold::Book,EHold::Sticks,EHold::Guitar})Out.Add(PartId(EGroup::Hold,int(H)|128));
        return Out;
    }();
    return List;
}
const FPart& PartMesh(uint16 Id,int Lod)
{
    static TMap<uint32,TUniquePtr<FPart>> Known;
    check(IsInGameThread());
    Lod=FMath::Clamp(Lod,0,Lods-1);
    auto& Slot=Known.FindOrAdd(uint32(Id)<<2|uint32(Lod));
    if(Slot)return *Slot;
    Slot=MakeUnique<FPart>();
    FMold M(*Slot,Lod);const int I=Id&255;
    switch(EGroup(Id>>8))
    {
    case EGroup::Face:BuildFace(M,I);break;
    case EGroup::Hair:
        if(I&Covered)M.Squeeze=[](const V& A0)
        {
            auto Fit=[](const V& A)
            {
                // Inside of every hat: nothing above the brim may be wider than this.
                static const double Z[]={150,155,160,166,171,176,180,184,187},R[]={40,30.6,28.6,27.4,26,22.4,17.6,10,3};
                if(A.Z<Z[0])return A;
                double Wide=R[8];for(int K=0;K<8;++K)if(A.Z<Z[K+1]){Wide=FMath::Lerp(R[K],R[K+1],(A.Z-Z[K])/(Z[K+1]-Z[K]));break;}
                const double D=FVector2D(A.X,A.Y).Size(),T=D>Wide?Wide/D:1.;return V(A.X*T,A.Y*T,FMath::Min(A.Z,186.));
            };
            const auto& Tip=Tipped();return Tip.TransformPosition(Fit(Tip.InverseTransformPosition(Fit(A0)))); // straight on the head or tipped back
        };
        BuildHair(M,EHair(I&(Covered-1)));break;
    case EGroup::Hat:BuildHat(M,EHat(I));break;
    case EGroup::Wear:BuildWear(M,EWear(I));break;
    case EGroup::Top:BuildTop(M,ETop(I));break;
    case EGroup::Over:BuildOver(M,EOver(I));break;
    case EGroup::Low:if(I&Lap)BuildLap(M,ELow(I&(Lap-1)));else BuildLow(M,ELow(I));break;
    case EGroup::Shoe:BuildShoe(M,EShoe(I));break;
    case EGroup::Bag:BuildBag(M,EBag(I));break;
    case EGroup::Hold:M.On(EBone(I&128?HoldL:HoldR));BuildHold(M,EHold(I&127));break;
    case EGroup::Number:BuildNumber(M,I);break;
    }
    return *Slot;
}
void PartsOf(const FLook& Look,const FPose& Pose,FParts& Out)
{
    const EHold Left=Pose.Left,Right=Pose.Right;
    Out.Reset();
    if(Look.Only!=EHold::None){Out.Add(PartId(EGroup::Hold,int(Look.Only)));return;}
    Out.Add(PartId(EGroup::Face,int(Look.Lash)+(Look.Grey?2:0)));
    const bool Under=Look.Hat==EHat::Cap||Look.Hat==EHat::CapBack||Look.Hat==EHat::Bucket||Look.Hat==EHat::Beanie||Look.Hat==EHat::Helmet||Look.Hat==EHat::Toque,Hood=Look.Hat==EHat::Hood;
    if(Look.Hair!=EHair::Bald)Out.Add(PartId(EGroup::Hair,int(Hood?EHair::Crop:Look.Hair)|(Under||Hood?Covered:0)));
    if(Look.Hat!=EHat::None)Out.Add(PartId(EGroup::Hat,int(Look.Hat)));
    if(Look.Wear!=EWear::None)Out.Add(PartId(EGroup::Wear,int(Look.Wear)));
    Out.Add(PartId(EGroup::Top,int(Look.Top)));
    if(Look.Over!=EOver::None)Out.Add(PartId(EGroup::Over,int(Look.Over)));
    if(Look.No>=0){const int No=Look.No%100,Plain=Look.No>=100?30:0;if(!Plain)Out.Add(PartId(EGroup::Number,0));if(No>9){Out.Add(PartId(EGroup::Number,1+No/10+Plain));Out.Add(PartId(EGroup::Number,11+No%10+Plain));}else Out.Add(PartId(EGroup::Number,21+No+Plain));}
    const bool Knees=(Pose[FootLX]+Pose[FootRX])*.5f-Pose[HipX]>16||Pose[HipZ]<-18; // both legs out in front, or deep down
    Out.Add(PartId(EGroup::Low,int(Look.Low)|(Knees&&(Look.Low==ELow::Skirt||Look.Low==ELow::Midi)?Lap:0)));
    Out.Add(PartId(EGroup::Shoe,int(Look.Shoe)));
    if(Look.Bag!=EBag::None)Out.Add(PartId(EGroup::Bag,int(Look.Bag)));
    if(Right!=EHold::None)Out.Add(PartId(EGroup::Hold,int(Right)));
    if(Left!=EHold::None)Out.Add(PartId(EGroup::Hold,int(Left)|128));
}
}

namespace Tide::Clay
{
// Kept for everything that still speaks the old language: twelve coats, four hairstyles, four hats, a gait and an activity clock.
void Batch::Person(V P0,double Yaw,double Walk,double Power,int SkinTone,int Coat,int HairStyle,int HatKind,int Age,bool Hero,double Activity)
{
    Folk::FLook Look=Hero?Folk::PlayerLook(Coat,HairStyle,HatKind):Folk::PortraitLook((Age<18?48:Age>65?96:0)+FMath::Abs(Coat)%12*4+FMath::Abs(HairStyle)%4);
    if(!Hero){static const C Tones[]={0xf6cfac,0xe9b288,0xc98f64,0xfbdcc0,0xd8a175,0xf0c199};Look[Folk::Skin]=Tones[FMath::Abs(SkinTone)%6];}
    const auto Pose=Power>.05?Folk::Walk(Walk*.27,Power*420.):Folk::Act(Folk::EAct::Idle,Activity,Coat);
    Folk::DrawCharacter(*this,Look,Pose,FTransform(FRotator(0,Yaw,0),P0),Detail>0?0:2);
}

void Batch::Animal(V P0,double Yaw,int Type,double)
{
    // Same bodies as the live ones in IslandFxLife.cpp.
    const auto Saved=Frame;Local(P0,FRotator(0,Yaw,0));Tide::Fx::Beast(*this,Type);Frame=Saved;
}
}
