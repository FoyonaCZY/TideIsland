#include "IslandCraft.h"
#include "IslandCoach.h"
#include "IslandAbroad.h"
#include "IslandHarbour.h"
#include "IslandTraffic.h"

namespace Tide::Clay::Craft
{
using Fleet::FRib;
// ---------------------------------------------------------------- shapes

// A quad with its own normals, whichever way round it was given.
static void Facet(Batch& M,const V (&Q)[4],const V (&N)[4],C K0,C K1)
{
    const int I=M.Vertex(Q[0],N[0],K0);M.Vertex(Q[1],N[1],K0);M.Vertex(Q[2],N[2],K1);M.Vertex(Q[3],N[3],K1);
    const V Out=V::CrossProduct(Q[1]-Q[0],Q[2]-Q[0])+V::CrossProduct(Q[2]-Q[0],Q[3]-Q[0]);
    if(V::DotProduct(Out,N[0]+N[1]+N[2]+N[3])>=0){M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);}
    else {M.TriangleIndex(I,I+2,I+1);M.TriangleIndex(I,I+3,I+2);}
}
// Bodies that change along X: rounded ends, a belly in another colour.
struct FHoop {double X,Z,Y,H;};                                  // height of the middle, half width, half height
static FHoop HoopAt(TArrayView<const FHoop> T,double X)
{
    int I=0;while(I+2<T.Num()&&T[I+1].X<X)++I;const auto &A=T[I],&B=T[I+1];const double U=FMath::Clamp((X-A.X)/(B.X-A.X),0.,1.);
    return {X,FMath::Lerp(A.Z,B.Z,U),FMath::Lerp(A.Y,B.Y,U),FMath::Lerp(A.H,B.H,U)};
}
// Part of the skin between two X and two angles (0 = +Y, 90 = up). Off lifts it above the body.
static void Skin(Batch& M,TArrayView<const FHoop> T,double X0,double X1,double A0,double A1,int Seg,double Off,TFunctionRef<C(double Up)> Paint)
{
    TArray<double,TInlineAllocator<32>> Xs;Xs.Add(X0);for(const auto& Q:T)if(Q.X>X0+.5&&Q.X<X1-.5)Xs.Add(Q.X);Xs.Add(X1);
    const int Base=M.Pos.Num();const bool Round=A1-A0>359.;
    auto On=[&](double X,double A,double Up){const auto Q=HoopAt(T,X);return V(X,(Q.Y+Up)*FMath::Cos(A),Q.Z+(Q.H+Up)*FMath::Sin(A));};
    for(const double X:Xs)for(int J=0;J<=Seg;++J)
    {
        const double A=FMath::DegreesToRadians(FMath::Lerp(A0,A1,double(J)/Seg)),E=FMath::Max(1.,(T.Last().X-T[0].X)*.004);
        const V Along=On(FMath::Min(T.Last().X,X+E),A,0)-On(FMath::Max(T[0].X,X-E),A,0),Q=On(X,A,Off),Out(0,FMath::Cos(A),FMath::Sin(A));const auto H=HoopAt(T,X);
        const V Around(0,-FMath::Sin(A)*FMath::Max(.5,H.Y),FMath::Cos(A)*FMath::Max(.5,H.H));V N=V::CrossProduct(Around,Along).GetSafeNormal();if(V::DotProduct(N,Out)<0)N=-N;
        if(H.Y<1.5)N=(V(X<0?-1:1,0,0)+N*.2).GetSafeNormal();
        M.Vertex(Q,N,Paint(FMath::Sin(A)));
    }
    (void)Round;const int W=Seg+1;for(int I=0;I+1<Xs.Num();++I)for(int J=0;J<Seg;++J){const int A=Base+I*W+J;M.TriangleIndex(A,A+1,A+W+1);M.TriangleIndex(A,A+W+1,A+W);}
}
// Wing, tail plane or fin: a thin lens between two leading edges, chord along +X.
static void Wing(Batch& M,V A,V B,double CA,double CB,double TA,double TB,V Up,C Top,C Low)
{
    static constexpr double X[]={0,.10,.38,1,.38,.10},Z[]={0,.62,1,.04,-.62,-.44};const V Span=(B-A).GetSafeNormal();Up=(Up-Span*V::DotProduct(Up,Span)).GetSafeNormal();
    auto On=[&](int End,int I){return (End?B:A)+V(X[I]*(End?CB:CA),0,0)+Up*(Z[I]*(End?TB:TA)*.5);};
    static constexpr double Lean[]={-1.4,-.55,.08,.22,.12,-.5};
    for(int I=0;I<6;++I)
    {
        const int J=(I+1)%6;const bool Upper=I<3;auto N=[&](int K,bool Next){(void)Next;const double S=Upper?1:-1;return (V(Lean[K==3?3:K],0,0)+Up*S).GetSafeNormal();};
        const V Q[4]={On(0,I),On(0,J),On(1,J),On(1,I)},Nn[4]={N(I,false),N(J,true),N(J,true),N(I,false)};Facet(M,Q,Nn,Upper?Top:Low,Upper?Top:Low);
    }
    const int I0=M.Pos.Num();for(int I=0;I<6;++I)M.Vertex(On(1,I),Span,Shade(Top,.96));const bool Flip=V::DotProduct(V::CrossProduct(On(1,1)-On(1,0),On(1,2)-On(1,0)),Span)<0;for(int I=1;I<5;++I)if(Flip)M.TriangleIndex(I0,I0+I+1,I0+I);else M.TriangleIndex(I0,I0+I,I0+I+1);
}
// What moves on a wing: slats, flaps in three parts, an aileron, spoilers, tracks under the flaps, wicks at the end.
static void WingGear(Batch& M,V A,V B,double CA,double CB,double TA,double TB,V Up,bool Tracks)
{
    if(!M.Detail||M.Deform)return;const C Line=0xc3cdd3;auto On=[&](double T,double Q,double Side0=1){const double Z=Q<.10?.62*Q/.10:Q<.38?FMath::Lerp(.62,1.,(Q-.10)/.28):FMath::Lerp(1.,.04,(Q-.38)/.62);return FMath::Lerp(A,B,T)+V(Q*FMath::Lerp(CA,CB,T),0,0)+Up*Side0*(Z*FMath::Lerp(TA,TB,T)*.5+.35);};
    auto Cut=[&](double T0,double Q0,double T1,double Q1,double Wide=1.3){Seam(M,{On(T0,Q0),On(FMath::Lerp(T0,T1,.5),FMath::Lerp(Q0,Q1,.5)),On(T1,Q1)},Up,Wide,Line);};
    Cut(.14,.13,.95,.13);Cut(.14,.74,.93,.74);for(double T:{.14,.38,.62,.93})Cut(T,.74,T,.985);if(Tracks){Cut(.18,.56,.58,.56,1);for(double T:{.18,.28,.38,.48,.58})Cut(T,.56,T,.72,1);for(double T:{.3,.7})Seam(M,{On(T,.14),On(T,.55)},Up,.9,Shade(Line,1.05));}
    if(Tracks)for(double T:{.24,.42,.60}){const V P0=On(T,.62,-1),P1=On(T,1.05,-1);Worm(M,{{P0,.5,0xdbe3e7},{FMath::Lerp(P0,P1,.25)-Up*2,5,0xdbe3e7},{FMath::Lerp(P0,P1,.7)-Up*2,4,0xdbe3e7},{P1-Up*1,.5,0xdbe3e7}},8);}
    for(double T:{.84,.90,.96})Rod(M,On(T,.985),On(T,1.)+V(7,0,0),.4,Ink,4);
}
static void Wheels(Batch& M,double X,double Y,double R,double W){for(double E:{-1.,1.})Wheel(M,V(X,E*Y,R),R,W);}
static void Lamps(Batch& M,double Front0,double Back0,double Y,double Z){const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){Soft(M,V(Front0,E*Y,Z),{4,15,8},0xfff2c8,FRotator::ZeroRotator,2);Soft(M,V(Back0,E*Y,Z),{4,12,8},0xe5412f,FRotator::ZeroRotator,2);}}
static void Turning(Batch& M,V At,C K=0xffa733){const FSkin Shine(M,ESurf::Glow);Lathe(M,At,{{8,0,K},{8,6,K},{0,10,K}},8);}

// ---------------------------------------------------------------- containers

C Dye(int I){static constexpr C K[]={Coral,Azure,Teal,Yellow,0x35495a,White,0xc4674b,0x2f6fb5,0x7fb85a,0xff8a3d};return K[((I%10)+10)%10];}
void Box(Batch& M,V At,double Yaw,C K,bool Cold)
{
    const FSpot Spot(M,At,Yaw);if(Cold)K=0xf3f6f7;{const FSkin Rib(M,ESurf::Ribbed,0,V::UpVector);Soft(M,V(0,0,53),{BoxLong-6,BoxWide-5,BoxHigh-6},K,FRotator::ZeroRotator,1.4);}
    if(!M.Detail||M.Deform)
    {
        const FSkin Shell(M,ESurf::Plastic);const C Edge=Shade(K,.84);constexpr double X=BoxLong*.5-3,Y=BoxWide*.5-3;
        for(double E:{-1.,1.}){for(double Q:{-1.,1.})Rod(M,V(Q*X,E*Y,1),V(Q*X,E*Y,BoxHigh),5,Edge,4);for(double Z:{4.,BoxHigh-4})Rod(M,V(-X,E*Y,Z),V(X,E*Y,Z),4.6,Edge,4);for(double Z:{4.,BoxHigh-4})Rod(M,V(E*X,-Y,Z),V(E*X,Y,Z),4.6,Edge,4);}return;
    }
    BoxGear(M,BoxLong,BoxWide,BoxHigh,K,Cold?1:-1);if(!Cold)return;
    // Cooling unit in the front wall: a panel, a fan behind a guard, a control box, the cable in its niche.
    const FSkin Shell(M,ESurf::Plastic);constexpr double X=-BoxLong*.5-.4;const FFace F{V(X,BoxWide*.5,0),V(0,-1,0),V(-1,0,0)};Plaque(M,F,8,BoxWide-8,12,BoxHigh-8,3,-1,2.4,1,0xd7dee1);Louvres(M,F.At(0,0).X<0?FFace{F.At(0,0,2.4),F.U,F.N}:F,14,BoxWide-14,15,33,5,0xc9d1d4);
    {const FSpot Tip(M,F.At(BoxWide*.5-8,66,2.4),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{23,0,Steel},{23,2,Steel},{20,2.4,Steel},{19.4,.4,0x39434b},{0,.4,0x46525a}},20);for(int I=0;I<5;++I){const V D=Rad(I*2*PI/5,18),W=Rad(I*2*PI/5+PI*.5,5);Face(M,W*.3+V(0,0,.8),D-W+V(0,0,.8),D+W+V(0,0,2),W+V(0,0,1.4),0x8f9aa1);}Lathe(M,V::ZeroVector,{{4,1,Steel},{4,2.6,Steel},{0,3,Steel}},10);}Plaque(M,FFace{F.At(0,0,2.4),F.U,F.N},BoxWide-27,BoxWide-13,52,82,1.6,0,2.4,.8,0xe9eef0);
}
static void Glazed(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Round=4)
{
    const FSkin Shell(M,ESurf::Plastic);Plaque(M,F,A0-1.6,A1+1.6,Z0-1.6,Z1+1.6,Round+1,0,1,.6,Rubber0);const V Up0=(F.N*.5+V(0,0,.86)).GetSafeNormal();const FSkin Clear(M,ESurf::Glass);Plaque(M,F.At(A0,Z0),F.At(A1,Z0),F.At(A1,Z1),F.At(A0,Z1),Round,0,1,1.3,.2,Smoked,&Up0,F.N);
}
void ReachStacker(Batch& M,V At,double Yaw,C Load)
{
    // The boom comes over the cab and holds a box in front.
    const FSpot Spot(M,At,Yaw);Wheels(M,-52,46,29,24);Wheels(M,96,40,24,20);const FSkin Shell(M,ESurf::Plastic);
    Stack(M,{{-86,132,-34,34,9,24,Ink},{-88,134,-36,36,10,28,Shade(Yellow,.9)},{-88,134,-36,36,10,58,Yellow},{-84,130,-33,33,9,63,Shade(Yellow,1.05)}},true);Stack(M,{{84,140,-37,37,8,60,Shade(Ink,.9)},{84,144,-38,38,10,64,Ink},{84,144,-38,38,10,84,Ink},{88,138,-34,34,9,88,Shade(Ink,1.25)}});for(int I=0;I<8;++I)Plaque(M,V(134.4,-32+I*8,34),V(134.4,-28+I*8,34),V(134.4,-24+I*8,50),V(134.4,-28+I*8,50),0,0,-.6,.3,.1,I%2?C(Yellow):C(Ink),nullptr,V::ForwardVector);for(int D:{Left,Right})Louvres(M,SideOf(V(84,-38,60),V(144,38,86),D),12,48,5,20,4,Shade(Ink,1.15));
    for(double E:{-1.,1.}){for(int I=0;I<3;++I)Soft(M,V(10+I*12.,E*40,24+I*11),{11,10,2},Steel,FRotator::ZeroRotator,.6);Pipe(M,{V(-14,E*37,62),V(-14,E*37,92),V(-2,E*37,92)},1.2,Ink,6);}
    {const V Lo(0,-30,62),Hi(48,24,128);Stack(M,{{0,48,-30,24,6,60,Shade(Yellow,.8)},{0,48,-30,24,6,64,Yellow},{0,48,-30,24,6,122,Yellow},{-4,51,-33,27,7,123,Shade(Yellow,.85)},{-4,51,-33,27,7,128,Yellow},{0,47,-29,23,6,130.4,Shade(Yellow,1.06)}},true);Glazed(M,SideOf(Lo,Hi,Front),6,48,12,54);for(int D:{Left,Right})Glazed(M,SideOf(Lo,Hi,D),6,42,16,54);Glazed(M,SideOf(Lo,Hi,Back),8,46,24,54);}
    for(double E:{-1.,1.}){Rod(M,V(106,E*26,78),V(98,E*18,150),4.4,Yellow,9);Rod(M,V(-34,E*26,58),V(-44,E*18,122),4.6,Ink,10);Rod(M,V(-44,E*18,122),V(-52,E*14,168),2.8,Chrome,9);}
    {const V A(106,0,145),B(-128,0,214);const FSpot Boom(M,A,(B-A).Rotation());const double L=(B-A).Size();Stack(M,{{-8,L,-13,13,3,-14,Shade(Yellow,.86)},{-8,L,-13,13,3,14,Yellow},{-6,L-2,-11,11,3,15,Shade(Yellow,1.05)}},true);Stack(M,{{L-6,L+40,-9,9,2,-10,Shade(Yellow,.9)},{L-6,L+40,-9,9,2,10,Shade(Yellow,1.06)}},true);for(double E:{-1.,1.}){Seam(M,{V(8,E*13.2,-4),V(L-14,E*13.2,-4)},V(0,E,0),3,Ink);Pipe(M,{V(0,E*8,16),V(L*.5,E*8,17),V(L,E*8,16)},1.1,Rubber0,5);}}
    Soft(M,V(-168,0,208),{26,30,34},Ink,FRotator::ZeroRotator,3);Rod(M,V(-168,0,196),V(-168,0,180),12,Steel,14);{Stack(M,{{-184,-152,-118,118,3,183,Shade(Yellow,.85)},{-184,-152,-118,118,3,193,Yellow}},true);for(double E:{-1.,1.}){Soft(M,V(-168,E*113,187),{92,9,9},Yellow,FRotator::ZeroRotator,1.4);for(double Q:{-1.,1.})Soft(M,V(-168+Q*42,E*113,181),{9,9,8},Steel,FRotator::ZeroRotator,1);for(int I=0;I<4;++I)Plaque(M,V(-184.4,E*(30+I*16),184),V(-184.4,E*(38+I*16),184),V(-184.4,E*(43+I*16),192),V(-184.4,E*(35+I*16),192),0,0,-.4,.2,.1,Ink,nullptr,-V::ForwardVector);}}
    if(Load)Box(M,V(-168,0,78),90,Load);SpinLight(M,V(24,0,130),Amber,7);Lamps(M,-88,144,24,50);
}
void TractorUnit(Batch& M,V At,double Yaw,C Cab,C Load)
{
    // The same cab as every other lorry, a trailer behind it with its own axles, legs and lights.
    const FSpot Spot(M,At,Yaw);{const FSpot Fore(M,V(-54,0,0));LorryFront(M,Cab,112,true);LorryFrame(M,-56,24,{2},50);}
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(62,E*20,34),{246,7,10},Steel,FRotator::ZeroRotator,1.4);for(int I=0;I<9;++I)Soft(M,V(-50+I*28,0,39),{6,90,5},Steel,FRotator::ZeroRotator,1);for(double E:{-1.,1.})Soft(M,V(66,E*46,39),{250,5,7},Shade(Steel,1.15),FRotator::ZeroRotator,1.4);
    {const FSpot Rear(M,V(0,0,0));for(double X:{112.,158.}){Rod(M,V(X,-38,21),V(X,38,21),4,Steel,8);for(double E:{-1.,1.}){Wheel(M,V(X,E*42,21),21,15,Steel);{const TGuardValue<int> Hidden(M.Detail,0);Wheel(M,V(X,E*25,21),20.6,12,Steel);}}}for(double E:{-1.,1.}){Soft(M,V(134,E*36,44),{84,25,2.4},Rubber0,FRotator::ZeroRotator,.7);MudFlap(M,V(184,E*36,32),26,20);Rod(M,V(28,E*34,34),V(28,E*34,6),3,Steel,8);Soft(M,V(28,E*34,3),{14,14,3},Steel,FRotator::ZeroRotator,1);for(int I=0;I<4;++I){const FSkin Shine(M,ESurf::Glow);Soft(M,V(-30+I*58,E*48.8,39),{5,1.4,3},Amber,FRotator::ZeroRotator,.5);}}LorryTail(M,188,50);}
    if(Load)Box(M,V(66,0,42),180,Load);
}

// ---------------------------------------------------------------- aeroplanes

const FPlane& PlaneOf(int Size)
{
    static const FPlane All[]={{760,620,62,66,124,-250,88},{960,600,79,82,150,-318,104},{1120,680,101,106,178,-372,122}};return All[FMath::Clamp(Size,0,2)];
}
const FLivery& LiveryOf(int Country)
{
    static const FLivery All[CountCountries]={{0xf2a92e,0xff6b5b,20},{0x2f74d8,0xffc53d,8},{0x233f73,0x8fd4f0,15},{0x239a6b,0xffc53d,18},{0xff6b5b,0x12b5a6,3}};return All[FMath::Clamp(Country,0,CountCountries-1)];
}
static TArray<FHoop> BodyOf(int Size)
{
    const auto& Q=PlaneOf(Size);const double L=Q.Long*.5,R=Q.Wide,H=Q.Tall,Z=Q.Mid;TArray<FHoop> T;
    // Blunt nose, long belly, the tail runs up.
    T.Append({{-L,Z-H*.16,.4,.4},{-L+3,Z-H*.16,R*.20,H*.20},{-L+14,Z-H*.15,R*.42,H*.40},{-L+36,Z-H*.11,R*.66,H*.62},{-L+68,Z-H*.05,R*.86,H*.83},{-L+112,Z,R*.985,H*.98},{-L+150,Z,R,H},{-L*.3,Z,R,H},{L*.2,Z,R,H},{L*.44,Z+H*.03,R*.97,H*.96},{L*.62,Z+H*.13,R*.82,H*.82},{L*.78,Z+H*.28,R*.58,H*.60},{L*.91,Z+H*.43,R*.33,H*.37},{L-6,Z+H*.53,R*.13,H*.17},{L,Z+H*.55,.4,.4}});return T;
}
void PlaneBody(Batch& M,int Size)
{
    const auto& Q=PlaneOf(Size);const auto T=BodyOf(Size);const double L=Q.Long*.5,R=Q.Wide,H=Q.Tall,Z=Q.Mid;constexpr C Belly=0xc9d3d9;
    {
        const FSkin Shell(M,ESurf::Plastic);Skin(M,T,-L,L,0,360,40,0,[&](double Up){return Up<-.42?Belly:Up<-.18?Mix(Belly,White,(Up+.42)/.24):C(White);});
        if(Size)
        {
            // Low wings, swept, with a small upright tip. Tail plane.
            const double Wx=-L*.17,Sweep=Size>1?150:128,Y1=Q.Span*.5,Zw=Z-H*.62;
            for(double E:{-1.,1.}){const V A(Wx,E*R*.55,Zw),B(Wx+Sweep,E*Y1,Zw+34);Wing(M,A,B,Q.Long*.225,Q.Long*.068,26,9,V::UpVector,0xeef2f4,0xb7c2c9);WingGear(M,A,B,Q.Long*.225,Q.Long*.068,26,9,V::UpVector,true);const V C0(L*.70,E*R*.36,Z+H*.40),D(L*.70+74,E*Q.Span*.225,Z+H*.40+14);Wing(M,C0,D,Q.Long*.105,Q.Long*.05,13,6,V::UpVector,0xeef2f4,0xb7c2c9);WingGear(M,C0,D,Q.Long*.105,Q.Long*.05,13,6,V::UpVector,false);}
            RoundBox(M,V(Wx+8,-R*.72,Z-H-7),V(Wx+Q.Long*.23,R*.72,Z-H*.55),R*.5,6,Belly,Belly,4);
        }
        else
        {
            // High straight wing on the shoulders, engines hang from it, tail plane on top of the fin.
            const double Zw=Z+H*.94;RoundBox(M,V(-72,-R*.62,Zw-16),V(84,R*.62,Zw+14),26,10,White,White,4);for(double E:{-1.,1.}){Wing(M,V(-50,E*20,Zw+4),V(-22,E*Q.Span*.5,Zw+12),104,54,24,9,V::UpVector,0xeef2f4,0xb7c2c9);WingGear(M,V(-50,E*20,Zw+4),V(-22,E*Q.Span*.5,Zw+12),104,54,24,9,V::UpVector,true);}
            for(double E:{-1.,1.})Wing(M,V(L*.80,E*2,Z+H*.2+178),V(L*.86,E*Q.Span*.20,Z+H*.2+184),74,42,13,6,V::UpVector,0xeef2f4,0xb7c2c9);
        }
        // Doors on both sides, in front and behind.
        for(double E:{-1.,1.})for(double X:{Q.Door,L*.40})
        {
            // The door follows the curve of the body: a dark gap, the leaf, its window and handle.
            const auto S=HoopAt(T,X);const double A0=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((Q.Sill-S.Z)/S.H,-.9,.9))),A1=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((Q.Sill+FMath::Min(H*1.02,84.)-S.Z)/S.H,-.9,.94)));auto Leaf=[&](double In,double Deg,double Off,C K,double Low,double High){const double B0=FMath::Lerp(A0,A1,Low)+Deg,B1=FMath::Lerp(A0,A1,High)-Deg;Skin(M,T,X-18+In,X+18-In,E<0?180-B1:B0,E<0?180-B0:B1,6,Off,[&](double){return K;});};
            Leaf(0,0,.8,0x8796a0,0,1);Leaf(1.8,1.6,1.3,White,0,1);Leaf(12,0,1.9,0x3f5f78,.62,.80);Leaf(9,0,1.9,0xc4ced4,.40,.46);
        }
        // Rings where the sections of the body meet, a line along the wing root, an antenna, the radome.
        for(double X=-L+120;X<L*.8;X+=Size?118:104){Skin(M,T,X,X+1.6,-63,243,34,.35,[](double){return C(0xd3dade);});}Skin(M,T,-L+30,-L+31.4,0,360,40,.3,[](double){return C(0xcbd3d8);});for(double X:{-L*.42,L*.12}){const auto S=HoopAt(T,X);Wing(M,V(X,0,S.Z+S.H-1),V(X+9,0,S.Z+S.H+13),13,6,2.4,1.4,V(0,1,0),0xeef2f4,0xeef2f4);}
    }
    {
        const FSkin Clear(M,ESurf::Glass);const int Rows=Size>1?2:1;const double Step=Size>1?46:42;
        for(int Row=0;Row<Rows;++Row)for(double E:{-1.,1.})for(double X=-L+178;X<L*.42;X+=Step)
        {
            if(!Row&&(FMath::Abs(X-Q.Door)<34||FMath::Abs(X-L*.40)<34))continue;if(Row&&(X>L*.12))continue;
            const auto S=HoopAt(T,X);const double A=Row?.80:.22,Y=S.Y*FMath::Cos(A),Zc=S.Z+S.H*FMath::Sin(A);const FSpot Seat(M,V(X,E*Y,Zc),FRotator(0,0,E*FMath::RadiansToDegrees(-A*.9)));const FFace F=E<0?FFace{V(-10,0,-14),V(1,0,0),V(0,-1,0)}:FFace{V(10,0,-14),V(-1,0,0),V(0,1,0)};const double Tall=Row?24:28;{const FSkin Shell(M,ESurf::Plastic);Plaque(M,F,0,20,0,Tall,7,-3,.9,.5,0xdbe2e6);}Plaque(M,F,2.4,17.6,2.4,Tall-2.4,6,.4,1.1,.2,0x2f4f68);
        }
        // Windscreen in four panes.
        for(double E:{-1.,1.}){auto Pane0=[&](double A0,double A1,double X0,double X1){Skin(M,T,X0,X1,E<0?180-A1:A0,E<0?180-A0:A1,3,1.3,[](double){return Shade(Pane,.5);});};Pane0(46,87,-L+27,-L+62);Pane0(16,43,-L+34,-L+84);}
    }
    {const FSkin Shine(M,ESurf::Glow);const double Wz=Size?Z-H*.62+34:Z+H*.94+12,Wx=Size?-L*.17+(Size>1?150:128)+8:-18;Spark(M,V(Wx,-Q.Span*.5-2,Wz),5,0xff4a3a);Spark(M,V(Wx,Q.Span*.5+2,Wz),5,0x4dff8a);Spark(M,V(L,0,Z+H*.55),4.4,0xffffff);Spark(M,V(-20,0,Z+H+(Size?3:30)),4.6,0xff5b4a);Soft(M,V(-L+30,0,Z-H*.62),{10,24,9},0xfff6dc,FRotator::ZeroRotator,3);}
}
void PlaneDress(Batch& M,int Size,int Country)
{
    const auto& Q=PlaneOf(Size);const auto T=BodyOf(Size);const auto& K=LiveryOf(Country);const double L=Q.Long*.5,R=Q.Wide,H=Q.Tall,Z=Q.Mid;const FSkin Shell(M,ESurf::Plastic);
    // Fin with the badge, a sweep of colour over the tail, a line under the windows.
    const double Zf=Z+H*.52,Fh=Size?Q.Long*.205:172,Fx=L*.56,Chord=Size?Q.Long*.20:150,Tip=Size?Q.Long*.09:92,Lean=Size?Q.Long*.155:92;
    Wing(M,V(Fx,0,Zf),V(Fx+Lean,0,Zf+Fh),Chord,Tip,20,11,V(0,1,0),K.Main,K.Main);
    for(double E:{-1.,1.}){Skin(M,T,L*.50,L-7,E<0?90:-34,E<0?214:90,14,1.1,[&](double){return K.Main;});Skin(M,T,L*.43,L*.50,E<0?90:-24,E<0?204:90,13,1.1,[&](double){return K.Second;});}
    for(double E:{-1.,1.})Skin(M,T,-L+66,L*.43,E<0?187:-14,E<0?194:-7,1,1.2,[&](double){return K.Main;});
    for(double E:{-1.,1.}){const V O(Fx+Lean*.52+Chord*.40,0,Zf+Fh*.52);const FFace F=E<0?FFace{O,V(1,0,0),V(0,-1,0)}:FFace{O,V(-1,0,0),V(0,1,0)};SignIcon(M,F,0,0,Size?10.5:9.5,Fh*.50,K.Icon,White);}
    if(Size)for(double E:{-1.,1.})
    {
        const double Y1=Q.Span*.5,Wx=-L*.17+(Size>1?150:128),Wz=Z-H*.62+34;Wing(M,V(Wx,E*(Y1-1),Wz),V(Wx+34,E*(Y1+9),Wz+58),Q.Long*.066,Q.Long*.03,8,5,V(0,1,0),K.Main,K.Main);
        // Engine under the wing, a dark mouth with a fan, on a short pylon.
        const double R0=Size>1?45:36,Ey=Q.Span*.5*.40,Ex=-L*.17+20,Ez=R0+17,Len=Size>1?150:126;Soft(M,V(Ex+22,E*Ey,Ez+R0+9),{92,9,30},0xdfe6ea,FRotator(-6,0,0),3);
        const FSpot Pod(M,V(Ex+34,E*Ey,Ez),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,-Len*.5-14,Steel},{R0*.30,-Len*.5,Steel},{R0*.56,-Len*.5+3,Alu},{R0*.66,-Len*.5+16,Alu},{R0*.66,-Len*.5+16,K.Main},{R0*.97,-Len*.12,K.Main},{R0,Len*.22,K.Main},{R0*.98,Len*.36,K.Main},{R0*.98,Len*.36,0xeef2f4},{R0*.90,Len*.5,0xf6f8f9},{R0*.80,Len*.5,0xdfe6ea},{R0*.76,Len*.42,Ink},{R0*.74,Len*.34,0x46525c}},18);
        Lathe(M,V::ZeroVector,{{R0*.75,Len*.34,0x39444d},{R0*.2,Len*.36,0x66747e},{R0*.2,Len*.36,White},{0,Len*.44,White}},18);
    }
    else for(int I=0;I<2;++I)
    {
        const V P0=PropAt(I);const FSpot Pod(M,P0+V(6,0,0),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,-150,Steel},{9,-146,Steel},{17,-96,K.Main},{27,-50,K.Main},{29,-14,K.Main},{25,0,K.Main},{25,0,Alu},{17,4,Alu},{16,6,K.Second},{11,20,K.Second},{0,30,K.Second}},14);Soft(M,V(0,0,0),{1,1,1},K.Main);
    }
}
V PropAt(int I){return V(-112,I?146:-146,176);}
void PlaneGear(Batch& M,int Size)
{
    // Hangs from the height of the belly, so that it can fold up into it.
    const auto& Q=PlaneOf(Size);const double L=Q.Long*.5,Low=Q.Mid-Q.Tall*.8,R=Size>1?21:Size?17:14;const FSkin Shell(M,ESurf::Plastic);
    Rod(M,V(-L*.72,0,R),V(-L*.72,0,Low),4.4,Alu,6);for(double E:{-1.,1.})Wheel(M,V(-L*.72,E*10,R*.8),R*.8,9);
    const double Y=Size?Q.Wide*.92:Q.Wide*.86;for(double E:{-1.,1.}){Rod(M,V(L*.06,E*Y,R),V(L*.06,E*Y*.86,Low+10),6,Alu,6);for(double S:{-1.,1.})for(int A=0;A<(Size>1?2:1);++A)Wheel(M,V(L*.06+(Size>1?(A*2-1)*24.:0.),E*Y+S*12,R),R,12);}
}
void Propeller(Batch& M)
{
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I){const FSpot Blade0(M,V::ZeroVector,FRotator(0,0,I*72.));const FSpot Pitch0(M,V(-4,0,0),FRotator(0,24,0));Worm(M,{{V(0,0,10),5,Ink},{V(0,0,26),8,Ink},{V(0,0,62),7.4,Ink},{V(0,0,64),7.4,Yellow},{V(0,0,74),5,Yellow},{V(0,0,78),.4,Yellow}},6,V(.28,1,1));}
}
void TinyJet(Batch& M)
{
    const FSkin Shell(M,ESurf::Plastic);Worm(M,{{V(-100,0,0),.4,White},{V(-94,0,0),6,White},{V(-78,0,0),10,White},{V(50,0,0),10,White},{V(92,0,3),3,White},{V(98,0,3),.4,White}},10);
    for(double E:{-1.,1.}){Wing(M,V(-26,E*6,-3),V(30,E*92,3),42,14,6,3,V::UpVector,White,0xc9d3d9);Wing(M,V(64,E*3,3),V(84,E*34,5),20,9,4,2,V::UpVector,White,0xc9d3d9);Rod(M,V(-20,E*32,-8),V(10,E*32,-8),5,0x8fa3b0,8);}Wing(M,V(56,0,7),V(84,0,38),30,13,4,3,V(0,1,0),0x3d6fb0,0x3d6fb0);
}

void StairTruck(Batch& M,V At,double Yaw,double High)
{
    // Low truck with the cab at the foot of the stairs: treads with nosing, side panels, a platform with a rubber lip and gates, jacks.
    const FSpot Spot(M,At,Yaw);const double Long=FMath::Max(150.,High*1.5);Wheels(M,30,34,15,12);Wheels(M,Long-10,34,15,12);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{8,Long+26,-34,34,7,13,Rubber0},{6,Long+28,-37,37,8,16,Shade(White,.9)},{6,Long+28,-37,37,8,27,White},{10,Long+24,-34,34,7,30,White}},true);
    const V Lo(Long-20,-37,28),Hi(Long+34,37,78);Stack(M,{{Lo.X,Hi.X,-37,37,9,28,White},{Lo.X,Hi.X,-37,37,9,44,White},{Lo.X,Hi.X-4,-35,35,9,74,White},{Lo.X+4,Hi.X-8,-31,31,8,79,White}});Glazed(M,FFace{V(Hi.X-1.4,-35,28),V(0,1,0),V(1,0,0)},6,64,18,42);for(int D:{Left,Right})Glazed(M,SideOf(Lo+V(0,1.4,0),Hi-V(0,1.4,0),D),12,42,18,42);for(double E:{-1.,1.}){Seam(M,{V(Lo.X+8,E*37.2,30),V(Lo.X+8,E*37.2,44),V(Lo.X+10,E*36,70)},V(0,E,0),1.1,Shade(White,.7));Rod(M,V(20,E*30,14),V(20,E*30,4),2.4,Steel,8);Soft(M,V(20,E*30,2.4),{12,12,2.4},Steel,FRotator::ZeroRotator,.8);}
    Soft(M,V(26,0,High-3),{62,78,5},Alu,FRotator::ZeroRotator,1);Soft(M,V(-6,0,High-3),{6,80,8},Rubber0,FRotator::ZeroRotator,2.4);for(int I=0;I<6;++I)Seam(M,{V(2+I*9,-36,High-.3),V(2+I*9,36,High-.3)},V::UpVector,1,Steel);
    for(double E:{-1.,1.}){for(double X:{4.,30.,56.})Rod(M,V(X,E*36,High),V(X,E*36,High+50),1.4,Coral,7);Pipe(M,{V(4,E*36,High+38),V(4,E*36,High+50),V(56,E*36,High+50)},1.7,Coral,8);Rod(M,V(4,E*36,High+25),V(56,E*36,High+25),1.1,Coral,6);Rod(M,V(30,E*30,28),V(14,E*30,High-6),3,Steel,8);Rod(M,V(Long*.6,E*30,30),V(34,E*30,High*.72),2.6,Steel,8);}
    Stairs(M,V(Long+20,0,20),V(56,0,High),68,0xd5dcdf,Coral);SpinLight(M,V(Long+8,-26,79),Amber,4.6);Lamps(M,6,Long+35,26,24);
}
void Tug(Batch& M,V At,double Yaw)
{
    // Flat and heavy: a cab with sky in its panes, chequered nose, tow bar with its eye.
    const FSpot Spot(M,At,Yaw);Wheels(M,-34,33,15,14);Wheels(M,38,33,15,14);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-60,62,-36,36,9,11,Ink},{-62,64,-38,38,10,14,Shade(Yellow,.9)},{-62,64,-38,38,10,36,Yellow},{-56,58,-33,33,9,42,Shade(Yellow,1.05)}},true);const V Lo(-14,-30,40),Hi(34,30,84);Stack(M,{{-14,34,-30,30,6,40,Yellow},{-14,34,-30,30,6,79,Yellow},{-18,37,-33,33,7,80,Shade(White,.85)},{-18,37,-33,33,7,84,White},{-12,31,-27,27,6,86,White}},true);Glazed(M,SideOf(Lo,Hi,Front),6,54,11,36);Glazed(M,SideOf(Lo,Hi,Back),6,54,14,36);for(int D:{Left,Right})Glazed(M,SideOf(Lo,Hi,D),6,42,11,36);
    for(int I=0;I<8;++I)for(int J=0;J<2;++J)Plaque(M,V(-62,-32+I*8,20+J*8),V(-62,-24+I*8,20+J*8),V(-62,-24+I*8,28+J*8),V(-62,-32+I*8,28+J*8),0,0,-.6,.3,.1,(I+J)%2?C(Ink):C(Yellow),nullptr,-V::ForwardVector);Louvres(M,FFace{V(64,-24,16),V(0,1,0),V(1,0,0)},4,44,4,18,4,Shade(Yellow,.9));Rod(M,V(-62,0,20),V(-104,0,20),3,Coral,9);{const FSpot Eye(M,V(-108,0,20));Lathe(M,V::ZeroVector,{{4,-1.4,Steel},{6.4,0,Steel},{4,1.4,Steel},{2.6,0,Steel},{4,-1.4,Steel}},14);}SpinLight(M,V(10,0,86),Amber,6);Lamps(M,-62,65,26,34);
}
void BagTrain(Batch& M,V At,double Yaw,int Carts,int Seed)
{
    const FSpot Spot(M,At,Yaw);Wheels(M,-24,24,12,10);Wheels(M,26,24,12,10);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-44,44,-26,26,7,9,Ink},{-46,46,-28,28,8,12,Shade(Azure,.9)},{-46,46,-28,28,8,32,Azure},{-42,42,-25,25,7,38,Shade(Azure,1.05)}},true);Stack(M,{{-1,25,-20,20,5,38,Shade(Ink,.9)},{-2,26,-21,21,6,41,Ink},{0,24,-18,18,5,49,Shade(Ink,1.3)}});Soft(M,V(28,0,58),{6,40,28},Ink,FRotator(-6,0,0),2.4);{const FSpot Turn0(M,V(-8,0,60),FRotator(62,0,0));Lathe(M,V::ZeroVector,{{8,-1,Rubber0},{9.2,0,Rubber0},{8,1,Rubber0},{7,0,Rubber0},{8,-1,Rubber0}},16);}Rod(M,V(-14,0,38),V(-8,0,60),1.8,Ink,7);Grille(M,V(-46,0,25),V(-1,0,0),26,9,3);Rod(M,V(42,-22,38),V(42,-22,90),1,White,5);SpinLight(M,V(42,-22,90),Amber,3.6);
    constexpr C Bags[]={Coral,Teal,Yellow,0x35495a,0xa98be6,Azure};
    for(int I=0;I<Carts;++I)
    {
        // Cart with a curtain rail and roof. Cases with handles, wheels, ribs and a tag.
        const double X=112+I*112.;Rod(M,V(X-66,0,16),V(X-44,0,16),1.8,Steel,7);Wheels(M,X-28,24,9,7);Wheels(M,X+28,24,9,7);Stack(M,{{X-46,X+46,-29,29,3,18,Shade(Steel,.8)},{X-47,X+47,-30,30,3,20,Steel},{X-47,X+47,-30,30,3,24.6,Steel}},true);for(double Q:{-42.,42.}){for(double E:{-1.,1.})Rod(M,V(X+Q,E*26,24),V(X+Q,E*26,84),1.4,Alu,7);Rod(M,V(X+Q,-26,54),V(X+Q,26,54),1,Alu,5);}Stack(M,{{X-48,X+48,-31,31,4,83,Shade(I%2?C(White):C(Azure),.8)},{X-50,X+50,-33,33,5,84,I%2?C(White):C(Azure)},{X-50,X+50,-33,33,5,87,I%2?C(White):C(Azure)},{X-40,X+40,-24,24,5,90,Shade(I%2?C(White):C(Azure),1.05)}},true);
        for(int J=0;J<7;++J){const double Sz=16+Noise(J,I,Seed)*9;const C T=Bags[int(Noise(I,J,Seed+3)*5.99)];const FSpot Case(M,V(X-30+J%3*29,(J/3-1)*17,25+(J>5?20:0)),(Noise(J,I,Seed+5)-.5)*20);Stack(M,{{-12,12,-7,7,2.6,0,Shade(T,.8)},{-12.6,12.6,-7.6,7.6,3,1.4,T},{-12.6,12.6,-7.6,7.6,3,Sz-1.4,T},{-11.4,11.4,-6.4,6.4,2.6,Sz,Shade(T,1.06)}});for(double Q:{-7.,0.,7.})Seam(M,{V(Q,-7.8,2),V(Q,-7.8,Sz-2)},-V::RightVector,1.1,Shade(T,.8));Pipe(M,{V(-4,0,Sz),V(-4,0,Sz+3),V(4,0,Sz+3),V(4,0,Sz)},.7,Ink,5);Plaque(M,V(6,1,Sz+.1),V(10,1,Sz+.1),V(10,5,Sz+.1),V(6,5,Sz+.1),.8,0,0,.3,.1,White,nullptr,V::UpVector);}
    }
}
void FuelTruck(Batch& M,V At,double Yaw)
{
    // Lorry with a polished tank: hoops, manholes on a walkway with a rail, a cabinet with the hose reel.
    const FSpot Spot(M,At,Yaw);LorryFront(M,White,96,false);LorryFrame(M,-56,114,{40,84},50);const FSkin Shell(M,ESurf::Plastic);
    Worm(M,{{V(-47,0,72),.4,White},{V(-46,0,72),24,Shade(White,.9)},{V(-43,0,72),35,White},{V(-37,0,72),40,White},{V(20,0,72),41,White},{V(20,0,72),41.6,Yellow},{V(48,0,72),41.6,Yellow},{V(48,0,72),41,White},{V(100,0,72),40.6,White},{V(107,0,72),35,White},{V(110,0,72),24,Shade(White,.9)},{V(111,0,72),.4,White}},24,V(1,1.08,.92));for(double X:{-26.,6.,62.,90.})Rod(M,V(X-1,0,72),V(X+1,0,72),41.8,0xdfe5e7,24);
    Soft(M,V(32,0,111),{136,22,2},Steel,FRotator::ZeroRotator,.6);for(double X:{-14.,34.,80.})Lathe(M,V(X,0,111),{{10,0,Steel},{10,3,Steel},{11,3.4,Alu},{11,5.4,Alu},{8,7,Alu},{0,7.6,Alu}},14);for(double E:{-1.,1.}){Rod(M,V(-36,E*13,124),V(100,E*13,124),1.2,Steel,6);for(double X:{-36.,-2.,32.,66.,100.})Rod(M,V(X,E*13,110),V(X,E*13,124),1,Steel,5);}
    for(int D:{0,1}){const double E=D?1:-1;const V Lo(4,D?36.:-51.,24),Hi(58,D?51.:-36.,50);Soft(M,(Lo+Hi)*.5,Hi-Lo,0xe3e9eb,FRotator::ZeroRotator,1.6);const FFace F=SideOf(Lo,Hi,D?Right:Left);for(int I=0;I<2;++I)Plaque(M,F,2+I*25.5,26+I*25.5,2,24,1.6,0,.8,.5,White);SignIcon(M,F,39,13,1,18,18,Coral);}
    LadderUp(M,V(113,0,30),V(110,0,112),V(1,0,0),Steel,false);SpinLight(M,V(-86,0,97),Amber,6);LorryTail(M,116,50);
}
void FireTender(Batch& M,V At,double Yaw)
{
    // Airfield tender: high cab with one big pane, shutters, a water cannon on the roof, bull bar.
    const FSpot Spot(M,At,Yaw);constexpr C Red=0xe8432f;Wheels(M,-74,47,24,18);Wheels(M,66,47,24,18);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-122,116,-46,46,10,14,Shadow0},{-124,118,-47,47,11,18,Ink},{-124,118,-47,47,11,28,Ink}},true);
    Stack(M,{{-122,-44,-50,50,14,26,Red},{-122,-44,-50,50,14,46,Red},{-122,-44,-50,50,14,46,White},{-122,-44,-50,50,14,54,White},{-122,-44,-50,50,14,54,Red},{-122,-44,-50,50,14,62,Red},{-112,-44,-45,45,14,100,Red},{-106,-48,-40,40,12,107,Shade(Red,1.05)}});Stack(M,{{-41,116,-50,50,5,26,Red},{-41,116,-50,50,5,46,Red},{-41,116,-50,50,5,46,White},{-41,116,-50,50,5,54,White},{-41,116,-50,50,5,54,Red},{-41,116,-50,50,5,100,Red},{-38,113,-47,47,4,104,Shade(White,.95)}},true);
    Windscreen(M,V(-122.8,-36,65),V(-122.8,36,65),V(-115,33,95),V(-115,-33,95),V(-1,0,.24),2,true,6);for(double E:{-1.,1.}){const V A(-108,E*49.2,64),B(-60,E*49.2,64),Dd(-60,E*45.8,95),F(-104,E*45.8,95);const V Up0(0,E*.5,.86);Plaque(M,A,B,Dd,F,5,-1.6,0,1,.6,Rubber0,nullptr,V(0,E,.1));{const FSkin Clear(M,ESurf::Glass);Plaque(M,A,B,Dd,F,4,0,1,1.4,.2,Smoked,&Up0,V(0,E,.1));}WingMirror(M,V(-112,E*49,76),E,Ink,1.1);HeadLamp(M,V(-122,E*36,38),V(-1,E*.2,0),16,10);if(E>0)for(int I=0;I<3;++I)Rod(M,V(10+I*24,24,104),V(10+I*24,24,110),1.4,Alu,6);}
    for(int D:{Left,Right})for(int I=0;I<3;++I){const FFace F=SideOf(V(-41,-50,26),V(116,50,104),D);const double A=8+I*49.;Plaque(M,F,A,A+44,31,73,2,0,1,.6,Shade(Red,.8));for(int J=0;J<7;++J)Soft(M,F.At(A+22,35+J*5.4,1),{40,1.8,4.6},0xd5dcdf,FRotator::ZeroRotator,.7);Soft(M,F.At(A+22,33,2.4),{12,2,2},Steel,FRotator::ZeroRotator,.6);}
    Lathe(M,V(-74,0,107),{{12,0,Ink},{11,5,Ink},{6,7,Steel},{6,12,Steel},{0,13,Steel}},16);Rod(M,V(-64,0,118),V(-106,0,128),4,Red,10,3);Rod(M,V(-106,0,128),V(-114,0,130),4,Steel,10,4.6);{const FSpot Lad(M,V(4,0,110));for(double E:{-8.,8.})Rod(M,V(0,E+24,0),V(104,E+24,0),1.6,Alu,7);for(int I=0;I<10;++I)Rod(M,V(4+I*10.6,16,0),V(4+I*10.6,32,0),1,Alu,5);}
    Pipe(M,{V(-126,-38,16),V(-132,-34,22),V(-132,-34,36),V(-132,34,36),V(-132,34,22),V(-126,38,16)},2,Ink,8);Grille(M,V(-122.4,0,38),V(-1,0,0),34,10,3);{const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})Soft(M,V(-92,E*24,109.4),{12,20,6},BeaconBlue,FRotator::ZeroRotator,2.4);}Lamps(M,-123,118,34,40);
}
void GolfCart(Batch& M,V At,double Yaw,C K)
{
    // Two rows of seats under a roof, a wheel, a fold of windscreen, a basket behind.
    const FSpot Spot(M,At,Yaw);Wheels(M,-40,26,12,9);Wheels(M,42,26,12,9);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-60,60,-27,27,10,12,Rubber0},{-62,62,-29,29,12,15,Shade(K,.9)},{-62,62,-29,29,12,26,K},{-58,58,-26,26,11,29,Shade(K,1.04)}},true);Stack(M,{{-62,-38,-28,28,9,28,K},{-60,-38,-26,26,9,46,K},{-54,-38,-22,22,8,53,Shade(K,1.05)}});for(double X:{0.,36.}){Stack(M,{{X-13,X+13,-26,26,4,29,Shade(K,.85)},{X-13,X+13,-26,26,4,36,Shade(K,.85)}});Stack(M,{{X-13,X+13,-27,27,5,36,0xe3d7be},{X-13.6,X+13.6,-27.6,27.6,5,39,0xf4ead6},{X-12,X+12,-26,26,5,45,0xfbf3e2}});Soft(M,V(X+13,0,58),{6,54,28},0xf4ead6,FRotator(-8,0,0),2.6);for(double E:{-9.,9.})Seam(M,{V(X+9.6,E,48),V(X+11.6,E,68)},-V::ForwardVector,1,0xd5c7a8);}
    Rod(M,V(-42,-13,50),V(-28,-13,62),1.6,Ink,7);{const FSpot Turn0(M,V(-28,-13,62),FRotator(48,0,0));Lathe(M,V::ZeroVector,{{8.4,-1,Rubber0},{9.6,0,Rubber0},{8.4,1,Rubber0},{7.4,0,Rubber0},{8.4,-1,Rubber0}},16);for(int I=0;I<3;++I)Rod(M,V::ZeroVector,Rad(I*2.094,8),.8,Ink,4);}
    for(double X:{-34.,54.})for(double E:{-1.,1.})Rod(M,V(X+(X<0?-8:0),E*26,30),V(X,E*27,118),1.4,White,7);{const FSkin Clear(M,ESurf::Glass);const V Up0(-.4,0,.9);Plaque(M,V(-41,-23,54),V(-41,23,54),V(-38.4,24,76),V(-38.4,-24,76),6,0,0,.6,.3,Smoked,&Up0,-V::ForwardVector);}Stack(M,{{-44,64,-30,30,8,115,Shade(White,.8)},{-47,67,-33,33,10,116.4,White},{-47,67,-33,33,10,119.6,White},{-38,58,-25,25,9,123,White}},true);Loop(M,V(58,-22,28),V(74,22,46),4,0,1.4,Ink,Ink);Lamps(M,-62,63,20,38);
}
void Windsock(Batch& M,V At,double High,double Yaw)
{
    {const FSkin Metal0(M,ESurf::Plastic);Lathe(M,At,{{14,0,White},{13,6,White},{4,9,White},{3,High,White},{0,High+3,White}},8);}const FSpot Head(M,At+V(0,0,High-14),Yaw);const FSkin Cloth0(M,ESurf::Cloth,.25);
    Worm(M,{{V(6,0,0),20,0xff7a3d},{V(34,0,-1),19,0xff7a3d},{V(34,0,-1),19,White},{V(62,0,-4),17,White},{V(62,0,-4),17,0xff7a3d},{V(92,0,-9),15,0xff7a3d},{V(92,0,-9),15,White},{V(120,0,-16),13,White},{V(120,0,-16),13,0xff7a3d},{V(150,0,-26),10,0xff7a3d}},10);
}
void StandWay(double S,double Y,double E,P& At,P& Way)
{
    // Two quarter circles: off the runway towards the terminal, then along it.
    constexpr double R=(RunX-StandX)*.5;const double Y0=Y-E*2*R,Half=R*PI*.5;
    if(S<=0){At=P(RunX,Y0+E*S);Way=P(0,E);return;}
    if(S<Half){const double A=S/R;At=P(RunX-R*(1-FMath::Cos(A)),Y0+E*R*FMath::Sin(A));Way=P(-FMath::Sin(A),E*FMath::Cos(A));return;}
    const double A=FMath::Min((S-Half)/R,PI*.5);At=P(RunX-R-R*FMath::Sin(A),Y0+E*R+E*R*(1-FMath::Cos(A)));Way=P(-FMath::Cos(A),E*FMath::Sin(A));
}
void JetBridge(Batch& M,double Y,double Out,double Way,double Long,double Door,double DoorY)
{
    // Round head on a column, two tubes that slide into each other, a cab with a rubber lip, driven by two wheels.
    const V Head(PivotX,Y,Door);const double A1=FMath::Atan2(Way*DoorY,FMath::Sqrt(FMath::Max(1.,Long*Long-DoorY*DoorY))),A0=Way*PI*.5,A=FMath::Lerp(A0,A1,Out),L=FMath::Lerp(214.,Long,Out);
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(PivotX,Y,0),{{13,0,Alu},{13,Door-8,Alu}},10);Lathe(M,Head,{{34,-8,White},{36,-2,White},{36,84,White},{32,90,0xdfe5e7},{0,94,0xdfe5e7}},16);Soft(M,V((PivotX+GateX)*.5-6,Y,Door+42),{GateX<PivotX?PivotX-GateX+8:20,62,86},White,FRotator::ZeroRotator,3);
    const FSpot Arm(M,Head,FMath::RadiansToDegrees(A));Soft(M,V(26+L*.29,0,42),{L*.58,56,80},White,FRotator::ZeroRotator,4);Soft(M,V(L*.66,0,41),{L*.56,46,70},0xe6ecee,FRotator::ZeroRotator,4);Soft(M,V(L-10,0,42),{40,66,88},Azure,FRotator::ZeroRotator,6);Soft(M,V(L+11,0,42),{7,56,76},Ink,FRotator::ZeroRotator,3);
    for(double E:{-1.,1.}){const FSkin Clear(M,ESurf::Glass);Soft(M,V(26+L*.29,E*28.6,50),{L*.50,1.6,30},Pane,FRotator::ZeroRotator,.7);}
    for(double E:{-1.,1.})Rod(M,V(L*.76,E*16,8),V(L*.76,E*20,Door>20?10:0),4,Steel,5);Rod(M,V(L*.76,0,6),V(L*.76,0,18-Door),5,Steel,6);for(double E:{-1.,1.})Wheel(M,V(L*.76,E*18,16-Door),16,10);
}

// ---------------------------------------------------------------- cranes

V ShipSlot(int I){return V(ShipX+(I%3-1)*102.,0,FeederDeck-DeckZ+I/3*(BoxHigh+1));}
V QuaySlot(int Set,int I){return V(Set?-118.+I%2*99:110.+I%2*99,0,2+I/2*(BoxHigh+1));}
void CraneBase(Batch& M,int Level)
{
    const double Zg=GirderZ(Level),W=118;const C K=0x2f74b8,K2=White;const FSkin Shell(M,ESurf::Plastic);
    for(double X:{RailA,RailB})
    {
        for(double E:{-1.,1.}){Soft(M,V(X,E*W,15),{26,84,18},Ink,FRotator::ZeroRotator,4);for(double T:{-26.,26.})Rod(M,V(X-9,E*W+T,9),V(X+9,E*W+T,9),9,Steel,9);Rod(M,V(X,E*W,22),V(X,E*(W-14),Zg+10),12,K,8);}
        Soft(M,V(X,0,52),{16,W*2,24},K,FRotator::ZeroRotator,4);Soft(M,V(X,0,Zg-6),{18,W*2-24,24},K,FRotator::ZeroRotator,4);
    }
    for(double E:{-1.,1.}){Soft(M,V((RailA+RailB)*.5,E*(W-3),248),{RailB-RailA,14,18},K,FRotator::ZeroRotator,3);Rod(M,V(RailA,E*(W-2),64),V(RailB,E*(W-3),240),5,K,6);Rod(M,V(RailB,E*(W-4),258),V(RailA,E*(W-11),Zg-10),5,K,6);}
    // Girder over the yard, machine house, mast with stays.
    for(double E:{-1.,1.}){Soft(M,V((HingeX-156)*.5,E*27,Zg+16),{HingeX+156,12,28},K2,FRotator::ZeroRotator,3);Rod(M,V(-150,E*44,Zg+34),V(HingeX-6,E*44,Zg+34),2,Yellow,4);for(int I=0;I<7;++I)Rod(M,V(-140+I*70,E*34,Zg+18),V(-140+I*70,E*44,Zg+34),1.6,Yellow,3);}for(int I=0;I<5;++I)Soft(M,V(-150+I*108,0,Zg+20),{9,54,12},K2,FRotator::ZeroRotator,2);
    RoundBox(M,V(-140,-46,Zg+32),V(-22,46,Zg+98),9,4,K2,K2);Loop(M,V(-140,-46,Zg+50),V(-22,46,Zg+64),9,1.4,1,Coral,Coral);{const FSkin Clear(M,ESurf::Glass);for(int D:{Left,Right})for(int I=0;I<2;++I)Pillow(M,SideOf(V(-140,-46,Zg+32),V(-22,46,Zg+98),D),16+I*48,54+I*48,36,56,.4,1.6,2,Pane,.1);}
    const V Peak(RailB-14,0,Zg+206);for(double E:{-1.,1.}){Rod(M,V(RailB,E*40,Zg+10),Peak+V(0,E*12,0),8,K,7);Rod(M,V(RailA+22,E*30,Zg+20),Peak+V(0,E*10,0),5,K,6);Rod(M,Peak+V(0,E*10,0),V(-146,E*26,Zg+30),2.2,Ink,4);}Soft(M,Peak,{20,40,18},K,FRotator::ZeroRotator,4);
    for(int I=0;I<16;++I)Rod(M,V(RailA-14,W-30,34+I*(Zg-60)/16),V(RailA-14,W-8,34+I*(Zg-60)/16),1.6,Yellow,3);for(double E:{W-30,W-8})Rod(M,V(RailA-14,E,24),V(RailA-14,E,Zg),2,Yellow,4);
    const FSkin Shine(M,ESurf::Glow);Spark(M,Peak+V(0,0,16),7,0xff5b4a);for(double X:{RailA+30,RailB-30})for(double E:{-1.,1.})Soft(M,V(X,E*52,Zg-20),{22,14,6},0xfff2d4,FRotator::ZeroRotator,2);Turning(M,V(RailB,0,64));
}
void CraneArm(Batch& M,int Level,double Up,double Reach,double Drop,C Load)
{
    const double Zg=GirderZ(Level),Long=352,A=Up*FMath::DegreesToRadians(76.);const V Dir(FMath::Cos(A),0,FMath::Sin(A)),High(-Dir.Z,0,Dir.X),Foot(HingeX,0,Zg+16);const FSkin Shell(M,ESurf::Plastic);
    for(double E:{-1.,1.})Rod(M,Foot+V(0,E*27,0),Foot+Dir*Long+V(0,E*27,0),9,White,4);for(int I=0;I<5;++I)Rod(M,Foot+Dir*(20+I*80.)+V(0,-27,0),Foot+Dir*(20+I*80.)+V(0,27,0),4,White,4);Rod(M,Foot+Dir*Long+V(0,-30,0),Foot+Dir*Long+V(0,30,0),8,Coral,6);
    const V Peak(RailB-14,0,Zg+206);for(double E:{-1.,1.})for(double T:{.5,.95}){const V Q=Foot+Dir*Long*T+High*8+V(0,E*24,0);Rod(M,Peak+V(0,E*10,0),Q,1.8,Ink,3);}
    const double Zt=Zg-6;Soft(M,V(Reach,0,Zt),{64,72,16},Coral,FRotator::ZeroRotator,4);RoundBox(M,V(Reach+20,36,Zt-44),V(Reach+66,74,Zt-2),6,3,White,White);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(Reach+20,36,Zt-34),V(Reach+66,74,Zt-14),6,1,1,Pane,Pane);}
    const double Zs=Zg-RestDrop()-Drop;for(double X:{-20.,20.})for(double E:{-1.,1.})Rod(M,V(Reach+X,E*24,Zt-8),V(Reach+X,E*40,Zs+8),1.1,Ink,3);Soft(M,V(Reach,0,Zs+5),{40,96,12},Yellow,FRotator::ZeroRotator,3);Soft(M,V(Reach,0,Zs-3),{86,BoxLong-8,8},Yellow,FRotator::ZeroRotator,2);if(Load)Box(M,V(Reach,0,Zs-8-BoxHigh),90,Load);
    const FSkin Shine(M,ESurf::Glow);Spark(M,Foot+Dir*(Long+6),6,0xff5b4a);
}

// ---------------------------------------------------------------- ships

FHullSize SizeOf(EShip Kind)
{
    static const FHullSize All[]={{1240,322,420},{1700,330,560},{2500,420,760},{1900,340,420},{1760,370,560},{2300,430,460},{880,216,300},{2360,430,980},{330,92,150}};return All[FMath::Min(int(Kind),int(EShip::Count)-1)];
}
// The usual cargo hull: full, straight sides, a bulb, a square stern.
static void Hull0(Batch& M,double L,double W,double Rim,double Bow,C Low0,C Band,C High,C DeckPaint,double Wall=14)
{
    const double H=L*.5,D=W*.5,B=FMath::Min(150.,W*.42);
    const FRib R[]={{-H,D*.06,D*.03,Rim+Bow,-16},{-H+B*.34,D*.42,D*.22,Rim+Bow*.94,-40},{-H+B*.95,D*.76,D*.52,Rim+Bow*.8,-54},{-H+B*1.9,D*.97,D*.83,Rim+Bow*.42,-58},{-H+B*2.7,D,D*.94,Rim,-58},{0,D,D*.95,Rim,-58},{H*.62,D,D*.95,Rim,-58},{H*.88,D*.97,D*.88,Rim,-50},{H,D*.90,D*.74,Rim+4,-38}};
    Fleet::Hull(M,MakeArrayView(R),Low0,Band,High,FMath::Min(46.,Rim*.45),DeckPaint,Wall);
}
static void Bridge0(Batch& M,double X0,double X1,double W,double Z,double High,C K,C Funnel,int Floors)
{
    // Accommodation block with a wheelhouse as wide as the ship, funnel behind it.
    {
        const FSkin Coat(M,ESurf::Plastic);RoundBox(M,V(X0,-W*.42,Z),V(X1,W*.42,Z+High),12,5,White,White,4);RoundBox(M,V(X0-14,-W*.5,Z+High),V(X1-24,W*.5,Z+High+58),12,5,White,White,4);RoundBox(M,V(X0-24,-W*.52,Z+High+56),V(X1-16,W*.52,Z+High+66),14,4,K,White,4);
        RoundBox(M,V(X1+4,-W*.14,Z),V(X1+52,W*.14,Z+High+76),10,4,Funnel,Ink,3);Loop(M,V(X1+4,-W*.14,Z+High+40),V(X1+52,W*.14,Z+High+58),10,1.4,1,White,White);
        Rod(M,V((X0+X1)*.5-6,0,Z+High+60),V((X0+X1)*.5,0,Z+High+148),4,White,6);Rod(M,V((X0+X1)*.5-4,-30,Z+High+116),V((X0+X1)*.5-4,30,Z+High+116),2,White,5);
        for(double E:{-1.,1.})Soft(M,V((X0+X1)*.5+14,E*(W*.42+13),Z+High*.36),{64,22,22},0xff7a3d,FRotator::ZeroRotator,8);
    }
    {const FSkin Clear(M,ESurf::Glass);Loop(M,V(X0-14,-W*.5,Z+High+20),V(X1-24,W*.5,Z+High+48),12,1.4,1,Pane,Pane);for(int F=0;F<Floors;++F){const double Zf=Z+High*(F+.36)/Floors;for(int I=0;I<5;++I)Pillow(M,SideOf(V(X0,-W*.42,Z),V(X1,W*.42,Z+High),Front),W*.84*(I+.5)/5-10,W*.84*(I+.5)/5+10,Zf-Z,Zf-Z+High/Floors*.42,.4,1.8,3,Pane,.1);for(int D:{Left,Right})for(int I=0;I<3;++I){const double A=(X1-X0)*(I+.5)/3;Pillow(M,SideOf(V(X0,-W*.42,Z),V(X1,W*.42,Z+High),D),A-9,A+9,Zf-Z,Zf-Z+High/Floors*.42,.4,1.8,3,Pane,.1);}}}
    Fleet::Beacon(M,V((X0+X1)*.5,0,Z+High+154),0xfff3d0,8);Fleet::Beacon(M,V(X0-18,-W*.52,Z+High+60),0xff4a3a,7);Fleet::Beacon(M,V(X0-18,W*.52,Z+High+60),0x4dff8a,7);
}
static void Foremast(Batch& M,double X,double Z){const FSkin Shell(M,ESurf::Plastic);Rod(M,V(X,0,Z),V(X,0,Z+104),4,White,6);Rod(M,V(X,-20,Z+78),V(X,20,Z+78),2,White,4);for(double E:{-1.,1.}){Lathe(M,V(X+34,E*30,Z),{{12,0,Steel},{12,8,Steel},{6,10,Yellow},{6,18,Yellow},{12,20,Steel},{12,26,Steel},{0,27,Steel}},9);}Fleet::Beacon(M,V(X,0,Z+110),0xfff3d0,7);}
static void Bays(Batch& M,double X0,double X1,double W,double Z,int High,int Seed)
{
    // Boxes seen from far away: plain ribbed blocks, neighbours never the same colour.
    constexpr double Long=122,Tall=56;const int NX=int((X1-X0)/(Long+6)),NY=FMath::Max(2,int(W/62));
    for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){const int H=FMath::Clamp(High-int(Noise(I/2,J,Seed)*2.6),1,High);for(int K=0;K<H;++K){if(J&&J<NY-1&&K<H-1&&Noise(I,J,Seed)<.7&&K<High-3)continue;const FSkin Rib(M,ESurf::Ribbed,0,V::UpVector);Soft(M,V(X0+(I+.5)*(Long+6),(J-(NY-1)*.5)*(W/NY),Z+(K+.5)*Tall),{Long,W/NY-3,Tall-2},Dye(int(Noise(I*3+K,J*5+K,Seed+4)*9.99)),FRotator::ZeroRotator,1.4);}}
}
void PatrolBoat(Batch& M,V At,FRotator Turn,double Size)
{
    // Grey and white with a navy slash, a mast full of radar, a small gun shrouded in grey, a dinghy on the stern.
    const FSpot Spot(M,At,Turn,Size);constexpr C Grey=0xdfe6ea,Navy=0x22406e;static const FRib R[]={{-165,3,2,62,-4},{-146,18,9,59,-16},{-104,37,24,53,-24},{-30,45,38,46,-26},{80,45,40,42,-24},{160,41,35,42,-14}};Fleet::Hull(M,MakeArrayView(R),0x8c3a34,0xc3ccd2,Grey,18,0x7f8d94,6);
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})for(int I=0;I<2;++I){const double X=-78+I*17,W=I?7:11;const V A(X,E*43.4,49),B(X+W,E*43.8,49),D(X+W+15,E*41.6,17),F(X+15,E*41.2,17);if(E<0)Face(M,F,D,B,A,I?C(Coral):Navy);else Face(M,A,B,D,F,I?C(Coral):Navy);}
    RoundBox(M,V(-58,-31,40),V(38,31,86),9,4,White,White,3);RoundBox(M,V(-48,-28,86),V(12,28,116),8,4,White,White,3);RoundBox(M,V(-54,-31,114),V(18,31,120),8,2.4,Navy,White,3);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(-48,-28,94),V(12,28,110),8,1.2,1,Pane,Pane);for(int D:{Left,Right})for(int I=0;I<3;++I)Pillow(M,SideOf(V(-58,-31,40),V(38,31,86),D),14+I*26,30+I*26,20,34,.4,1.6,4,Pane,.1);}
    for(double E:{-1.,1.})Rod(M,V(2,E*16,118),V(8,0,168),2.6,White,5);Rod(M,V(-16,0,118),V(8,0,168),2.6,White,5);Rod(M,V(8,0,164),V(8,0,188),1.8,White,4);Soft(M,V(4,0,150),{6,40,6},White,FRotator(0,20,0),2);M.Oval(V(-26,0,128),V(11,11,10),White,9,6);Lathe(M,V(-104,0,51),{{13,0,0xb4bfc6},{12,12,0xb4bfc6},{0,17,0xc4ced4}},10);Rod(M,V(-108,0,62),V(-134,0,68),2.4,Steel,5);
    SpeedBoat(M,V(108,0,50),0,.36,0xff7a3d,White);Rod(M,V(74,-24,44),V(80,0,86),2.6,Yellow,5);Rod(M,V(80,0,86),V(112,0,92),2.4,Yellow,5);Pipe(M,{V(-60,-42,50),V(-104,-36,72),V(-146,-14,78),V(-156,0,80),V(-146,14,78),V(-104,36,72),V(-60,42,50)},1.4,Alu,4);for(double E:{-1.,1.})Rod(M,V(150,E*36,46),V(150,E*36,66),1.4,Alu,4);
    {const FSkin Cloth0(M,ESurf::Cloth);Rod(M,V(158,0,44),V(166,0,92),1.6,White,4);Flap(M,V(166,0,90),V(194,2,86),V(193,2,66),V(163,0,69),Navy,.1,.5);}const FSkin Shine(M,ESurf::Glow);Spark(M,V(8,0,191),4,0x6fb8ff);Spark(M,V(-46,-31,118),3,0xff4a3a);Spark(M,V(-46,31,118),3,0x4dff8a);
}
static void Liner(Batch& M)
{
    // Cruise ship: seven white decks of balconies, a slide in two colours, pools, a funnel like a fin.
    const double L=2360,H=L*.5,W=420,D=W*.5,Rim=176;constexpr C Navy=0x1f4f8f,Sun=0xffc53d;
    const FRib R[]={{-H,6,3,Rim+58,-14},{-H+44,56,26,Rim+54,-44},{-H+130,120,76,Rim+44,-62},{-H+260,176,136,Rim+26,-68},{-H+430,D-6,184,Rim+8,-70},{-H+620,D,200,Rim,-70},{0,D,202,Rim,-70},{H-420,D,200,Rim,-70},{H-160,D-8,186,Rim,-58},{H,D-26,156,Rim+4,-40}};
    Fleet::Hull(M,MakeArrayView(R),0xb3403a,Navy,White,34,0xc9b796,16);
    {const FSkin Clear(M,ESurf::Glass);for(double E:{-1.,1.})for(int I=0;I<34;++I){const double X=-H+520+I*52;const FFace F=E<0?FFace{V(X-9,-D-.2,92),V(1,0,0),V(0,-1,0)}:FFace{V(X+9,D+.2,92),V(-1,0,0),V(0,1,0)};Pillow(M,F,0,18,0,18,-6,1.6,7,Shade(Pane,.7),.1);}}
    const FSkin Shell(M,ESurf::Plastic);
    // Decks. The front steps back a little on every floor.
    constexpr double Step=70;const int Decks=7;auto X0=[&](int I){return -H+400+FMath::Pow(double(I),1.25)*30;};auto X1=[&](int I){return H-120-I*(I>4?46.:20.);};
    for(int I=0;I<Decks;++I)
    {
        const double Z=Rim+I*Step,A=X0(I),B=X1(I),Out=I==0?D-2:D+4,In=Out-20;const bool Rooms=I>0&&I<6;
        RoundBox(M,V(A,-Out,Z-5),V(B,Out,Z+5),I?110:60,3,White,I==Decks-1?C(Decking):C(0xe6ebec),7);
        {const FSkin Clear(M,ESurf::Glass);RoundBox(M,V(A+22,-In,Z+4),V(B-22,In,Z+Step-4),96,1,I%2?Pane:Shade(Pane,.88),Pane,6);}
        if(Rooms)
        {
            for(double E:{-1.,1.}){{const FSkin Clear(M,ESurf::Plastic);Soft(M,V((A+B)*.5,E*(Out-1.4),Z+17),{B-A-230,2,22},0xbfe0ee,FRotator::ZeroRotator,.8);}Rod(M,V(A+115,E*(Out-1),Z+30),V(B-115,E*(Out-1),Z+30),2,White,4);const int N=int((B-A-230)/58);for(int J=0;J<=N;++J)Soft(M,V(A+115+(B-A-230)*J/N,E*(Out-10),Z+Step*.5),{4,20,Step-8},White,FRotator::ZeroRotator,.8);}
        }
        else if(I==0)for(double E:{-1.,1.})for(int J=0;J<8;++J){const double X=A+260+J*190;Soft(M,V(X,E*(D+2),Z+42),{96,26,28},J%2?C(0xff7a3d):C(0xff8a4d),FRotator::ZeroRotator,10);Soft(M,V(X,E*(D+2),Z+58),{70,22,8},White,FRotator::ZeroRotator,4);for(double Q:{-34.,34.})Rod(M,V(X+Q,E*(D-8),Z+4),V(X+Q,E*(D+3),Z+66),3,White,4);}
        else for(int J=0;J<18;++J)for(double E:{-1.,1.})Soft(M,V(FMath::Lerp(A+90,B-60,(J+.5)/18),E*(In+1),Z+Step*.5),{8,4,Step-10},White,FRotator::ZeroRotator,1);
    }
    // Wheelhouse across the whole ship.
    {const double Z=Rim+5*Step,X=X0(5)-34;RoundBox(M,V(X,-D-40,Z),V(X+120,D+40,Z+58),30,5,White,White,5);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(X,-D-40,Z+18),V(X+120,D+40,Z+46),30,1.6,1,Pane,Pane);}RoundBox(M,V(X-8,-D-46,Z+56),V(X+128,D+46,Z+66),34,4,Navy,White,5);}
    const double Top=Rim+Decks*Step;RoundBox(M,V(X0(6)+18,-D+22,Top-6),V(X1(6)-18,D-22,Top+4),90,3,White,Decking,7);
    // Pools, loungers, glass screen, sports deck.
    for(int I=0;I<2;++I){Pool(M,V(-360+I*330,-86,Top+2),V(-130+I*330,86,Top+20),46);for(int J=0;J<9;++J)for(double E:{-1.,1.}){const V Q(-370+I*330+J*30.,E*(130+J%2*22),Top+8);Soft(M,Q,{17,40,6},J%3?C(White):I?C(Coral):C(Azure),FRotator::ZeroRotator,2);}}
    for(double E:{-1.,1.}){{const FSkin Clear(M,ESurf::Plastic);Soft(M,V(-10,E*(D-26),Top+30),{830,3,50},0xbfe0ee,FRotator::ZeroRotator,1);}for(int I=0;I<11;++I)Rod(M,V(-425+I*83,E*(D-26),Top),V(-425+I*83,E*(D-26),Top+58),2.4,White,4);}
    RoundBox(M,V(650,-108,Top),V(764,108,Top+8),10,2,0x2f8f7f,0x35a08e);for(double X:{654.,760.}){Rod(M,V(X,-104,Top+6),V(X,-104,Top+76),2,White,4);Rod(M,V(X,104,Top+6),V(X,104,Top+76),2,White,4);Rod(M,V(X,-104,Top+74),V(X,104,Top+74),2,White,4);}
    // Slide: a tower, two turns, out along the side.
    {
        const V O(330,0,Top);for(double A:{.8,2.36,3.93,5.5})Rod(M,O+Rad(A,56),O+Rad(A,48,250),5,White,6);Lathe(M,O+V(0,0,246),{{66,0,White},{70,6,White},{70,12,0xe6ebec},{0,12,0xe6ebec}},14);Parasol(M,O+V(0,0,256),78,96,Sun,White);for(int I=0;I<9;++I)Rod(M,O+V(62,-20,20+I*26),O+V(62,20,20+I*26),2,White,3);
        for(int S=0;S<2;++S){TArray<FKnot,TInlineAllocator<44>> Way;const C K=S?C(Coral):C(Sun);for(int I=0;I<=34;++I){const double T=I/34.,A=S*PI+T*(S?3.4:2.6)*PI,Rr=66+FMath::SmoothStep(0.,.3,T)*(S?56:40);const V Mid=FMath::Lerp(V::ZeroVector,V(S?-150:120,S?40:-40,0),FMath::Pow(T,3));Way.Add({O+Mid+Rad(A,Rr,FMath::Lerp(238.,24.,T)),17,K});}Worm(M,Way,9,V(1,1,.72));}
    }
    // Funnel, masts, satellite domes.
    {const FSpot Fin(M,V(560,0,Top),FRotator(0,0,0));RoundBox(M,V(-70,-52,0),V(80,52,96),30,8,White,White,5);Wing(M,V(-60,0,86),V(26,0,232),170,104,96,66,V(0,1,0),Navy,Navy);for(double E:{-1.,1.})SignIcon(M,E<0?FFace{V(40,-46,140),V(1,0,0),V(0,-1,0)}:FFace{V(40,46,140),V(-1,0,0),V(0,1,0)},0,14,0,72,6,Sun);}
    {const double X=X0(6)+120;Rod(M,V(X,0,Top),V(X+14,0,Top+150),7,White,7);Rod(M,V(X+8,-44,Top+92),V(X+8,44,Top+92),3,White,5);for(double E:{-1.,1.})M.Oval(V(X+110,E*74,Top+30),V(34,34,36),White,12,8);Soft(M,V(X-4,0,Top+66),{10,88,10},White,FRotator(0,20,0),3);}
    // Helipad on the bow, lines of small lamps from stem to stern.
    Lathe(M,V(-H+262,0,Rim+18),{{104,0,Steel},{108,4,White},{108,8,White},{102,10,0x46636a},{0,10,0x46636a}},24);Lathe(M,V(-H+262,0,Rim+19),{{80,10,White},{72,10,White}},24);
    {const V A(-H+30,0,Rim+66),B(X0(6)+134,0,Top+148),C0(590,0,Top+226),E0(H-40,0,Rim+70);auto Lights=[&](V P0,V P1,double Sag,int N){{const FSkin Wire(M,ESurf::Plastic);Cord(M,P0,P1,Sag,1.4,Ink,6);}const FSkin Shine(M,ESurf::Glow);for(int I=0;I<N;++I){const double T=(I+.5)/N;Spark(M,FMath::Lerp(P0,P1,T)-V(0,0,Sag*4*T*(1-T)),6,0xffe6ae);}};Lights(A,B,20,14);Lights(B,C0,60,18);Lights(C0,E0,30,14);}
    {const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})for(int I:{1,3,5})Rod(M,V(X0(I)+110,E*(D+1),Rim+I*Step-8),V(X1(I)-110,E*(D+1),Rim+I*Step-8),2.4,0xffedc8,4);}Fleet::Beacon(M,V(X0(6)+134,0,Top+156),0xfff3d0,10);
}
void Ship(Batch& M,EShip Kind)
{
    const auto Q=SizeOf(Kind);const double H=Q.Long*.5;
    switch(Kind)
    {
    case EShip::Feeder:
    {
        Hull0(M,Q.Long,Q.Wide,92,34,0x8c3a34,White,0x1f7f8c,0x7f8d94);Foremast(M,-H+116,112);Bridge0(M,H-158,H-62,Q.Wide,78,196,Teal,Coral,3);
        const FSkin Shell(M,ESurf::Plastic);for(double X:{-458.,-165.,165.,455.}){for(double E:{-1.,1.})Soft(M,V(X,E*(Q.Wide*.5-16),122),{8,10,92},Steel,FRotator::ZeroRotator,2);Soft(M,V(X,0,80),{8,Q.Wide-34,10},Steel,FRotator::ZeroRotator,2);}
        break;
    }
    case EShip::Boxes:Hull0(M,Q.Long,Q.Wide,120,44,0x8c3a34,0x233f73,0x2f5fa8,0x7f8d94);Foremast(M,-H+110,150);Bays(M,-H+190,H-330,Q.Wide-24,110,5,3);Bridge0(M,H-270,H-160,Q.Wide,110,320,Azure,Azure,5);Bays(M,H-104,H+24,Q.Wide-60,110,3,9);break;
    case EShip::BoxesBig:Hull0(M,Q.Long,Q.Wide,150,54,0x9c3a34,0x1d5c46,0x27805f,0x7f8d94);Foremast(M,-H+130,188);Bays(M,-H+230,H*.20,Q.Wide-24,140,7,5);Bridge0(M,H*.24,H*.24+110,Q.Wide,140,440,0x27805f,Yellow,7);Bays(M,H*.24+190,H-60,Q.Wide-30,140,6,8);break;
    case EShip::Bulk:
    {
        Hull0(M,Q.Long,Q.Wide,96,40,0x35495a,0x8c3a34,0xb8483c,0x9a5a4c);Foremast(M,-H+110,122);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I){const double X=-H+300+I*230;RoundBox(M,V(X-78,-Q.Wide*.34,82),V(X+78,Q.Wide*.34,122),6,4,0xd9b48a,0xe8caa4);if(I<4){Rod(M,V(X+115,0,84),V(X+115,0,236),13,Yellow,8);Rod(M,V(X+115,0,222),V(X-30,0,286),6,Yellow,6);Rod(M,V(X+115,0,236),V(X-30,0,290),1.4,Ink,3);Soft(M,V(X+128,0,214),{40,44,34},White,FRotator::ZeroRotator,4);}}Bridge0(M,H-240,H-120,Q.Wide,84,220,Yellow,0xb8483c,4);break;
    }
    case EShip::Cars:
    {
        // A tall box with a round nose and a slanted ramp at the stern.
        Hull0(M,Q.Long,Q.Wide,170,20,0x8c3a34,0x2f3b45,0xf2f5f6,0xdfe5e7);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-H+70,-Q.Wide*.5,150),V(H-30,Q.Wide*.5,420),120,8,0xf2f5f6,0xdfe5e7,7);Loop(M,V(-H+70,-Q.Wide*.5,206),V(H-30,Q.Wide*.5,262),120,1.6,1,0x3f8fd0,0x3f8fd0);for(int I=0;I<9;++I)for(double E:{-1.,1.})Soft(M,V(-H+260+I*160,E*Q.Wide*.5,350),{70,3,16},0x9db0ba,FRotator::ZeroRotator,1);
        RoundBox(M,V(-H+150,-Q.Wide*.5-10,418),V(-H+290,Q.Wide*.5+10,484),30,5,White,White,5);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(-H+150,-Q.Wide*.5-10,440),V(-H+290,Q.Wide*.5+10,470),30,1.6,1,Pane,Pane);}RoundBox(M,V(H-360,-46,418),V(H-250,46,540),16,4,0x3f8fd0,Ink);for(int I=0;I<8;++I)Lathe(M,V(-H+420+I*120,(I%2?1:-1)*90.,419),{{16,0,White},{16,16,White},{22,18,White},{0,26,White}},9);Soft(M,V(H-12,60,250),{10,150,250},0x9db0ba,FRotator(8,0,0),3);Fleet::Beacon(M,V(-H+220,0,500),0xfff3d0,8);break;
    }
    case EShip::Crude:case EShip::Tanker:
    {
        const bool Big=Kind==EShip::Crude;const double Rim=Big?104:70,Z=Rim-14;Hull0(M,Q.Long,Q.Wide,Rim,Big?46:30,0x8c3a34,Big?C(0xb8483c):C(White),Big?C(0x2f3b45):C(0x2a9d8f),Big?C(0xa8574a):C(0xb0584a));Foremast(M,-H+(Big?120:84),Rim+(Big?28:14));
        const FSkin Shell(M,ESurf::Plastic);for(int I=-1;I<=1;++I)Rod(M,V(-H*.62,I*Q.Wide*.09,Z+16),V(H*.52,I*Q.Wide*.09,Z+16),Big?9:6,I?C(Alu):C(Yellow),7);const int N=Big?6:3;for(int I=0;I<N;++I){const double X=-H*.56+I*H*1.02/N;Soft(M,V(X,0,Z+10),{8,Q.Wide*.8,14},Steel,FRotator::ZeroRotator,2);for(double E:{-1.,1.})Lathe(M,V(X+H*.08,E*Q.Wide*.28,Z),{{Q.Wide*.06,0,White},{Q.Wide*.06,10,White},{0,14,White}},12);}
        Rod(M,V(-H*.04,0,Z),V(-H*.04,0,Z+(Big?190:120)),Big?9:6,White,7);Rod(M,V(-H*.04,0,Z+(Big?180:112)),V(H*.12,Q.Wide*.2,Z+(Big?150:92)),Big?6:4,Yellow,6);Bridge0(M,H-(Big?300:210),H-(Big?160:112),Q.Wide,Z,Big?230:118,Coral,Big?C(0xb8483c):C(0x2a9d8f),Big?4:2);break;
    }
    case EShip::Cruise:Liner(M);break;
    default:PatrolBoat(M,V::ZeroVector,FRotator::ZeroRotator,1);break;
    }
}

// ---------------------------------------------------------------- rocket

void Rocket(Batch& M,V At,int Level)
{
    const FSpot Spot(M,At);const FSkin Shell(M,ESurf::Paint);constexpr C Band=Coral;constexpr double R=50;
    Lathe(M,V::ZeroVector,{{R*.52,0,Ink},{R*.36,30,Ink},{R*.36,34,Steel},{R,44,Steel},{R,50,White},{R,238,White},{R,238,Ink},{R+1.6,240,Ink},{R+1.6,262,Ink},{R,264,Ink},{R,264,White},{R,452,White},{R,452,Band},{R,560,Band},{R,560,White},{R,690,White},{R,690,Ink},{R,700,Ink},{R,700,White},{R+9,716,White},{R+9,842,White},{R+3,898,White},{R*.72,946,White},{R*.36,984,White},{R*.12,1004,Band},{0,RocketHigh,Band}},24);
    for(int I=0;I<4;++I){const FSpot Fin(M,V::ZeroVector,45+I*90.);Soft(M,V(R+20,0,58),{42,7,86},Ink,FRotator(12,0,0),3);Soft(M,V(R+2,0,330),{6,12,170},0xdfe5e7,FRotator::ZeroRotator,2);}
    SignIcon(M,FFace{V(-R-.8,0,0),V(0,-1,0),V(-1,0,0)},0,646,2,54,20,Band);
    // More push with every level: two, then four boosters.
    for(int I=0;I<(Level<2?0:Level<3?2:4);++I){const double A=I*(Level<3?PI:PI*.5)+PI*.5;const V O=Rad(A,R+26);Lathe(M,O,{{14,4,Ink},{9,22,Ink},{25,30,Steel},{25,36,White},{25,300,White},{25,300,Band},{25,330,Band},{25,330,White},{23,372,White},{12,414,White},{0,430,White}},14);for(double Z:{80.,320.})Rod(M,O+V(0,0,Z),Rad(A,R,Z),5,Steel,5);}
}
void RocketFire(Batch& M)
{
    const FSkin Fire(M,ESurf::Glow);Worm(M,{{V(0,0,30),20,0xfffbe6},{V(0,0,-30),34,0xfff2b0},{V(0,0,-120),40,0xffd65a},{V(0,0,-240),30,0xff9a2f},{V(0,0,-380),12,0xff6a2b},{V(0,0,-460),.4,0xff5a2b}},14);
}

// ---------------------------------------------------------------- duties

static TMap<int,FDuty>& Book(){static TMap<int,FDuty> All;return All;}
FDuty& DutyOf(int Place){return Book().FindOrAdd(Place);}
const FDuty* FindDuty(int Place){return Book().Find(Place);}
void ForgetDuties(){Book().Reset();}
}
