#include "IslandHarbour.h"
#include "IslandFestival.h"
#include "CoastalScene.h"
#include "IslandClimate.h"
#include "IslandBuildProps.h"
#include "IslandCoach.h"
#include "IslandCaptain.h"
#include "IslandCost.h"
#include "IslandCrowd.h"
#include "IslandRiders.h"
#include "IslandRival.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandVisitors.h"
#include "TideIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Tide::Clay::Harbour
{
using namespace Kit;
// ---------------------------------------------------------------- where the shore runs

static P Climb(int I,const P& Q)                 // points inland, length about 1 per tile
{
    constexpr double E=.05;return P(Coast(I,Q+P(E,0))-Coast(I,Q-P(E,0)),Coast(I,Q+P(0,E))-Coast(I,Q-P(0,E)))/(2*E);
}
static P Onto(int I,P Q,double Level,int Tries)  // nearest point of a contour
{
    for(int N=0;N<Tries;++N){const P G=Climb(I,Q);const double L=G.SizeSquared();if(L<1.e-6)break;Q-=G*(FMath::Clamp(Coast(I,Q)-Level,-1.5,1.5)/L);}
    return Q;
}
static P Along(int I,P Q,double Level,double Step){const P G=Climb(I,Q).GetSafeNormal();return Onto(I,Q+P(-G.Y,G.X)*Step,Level,2);}
FShore Shore(int I,P Near,double Far)
{
    P Q=Onto(I,Near,0,12);const int Steps=FMath::CeilToInt(FMath::Abs(Far)/.12);
    for(int N=0;N<Steps;++N)Q=Along(I,Q,0,Far/Steps);
    const P G=Climb(I,Q);return {Q,FMath::RadiansToDegrees(FMath::Atan2(G.Y,G.X))};
}
FLayout Layout(const FTILand& L,int Island)
{
    FLayout Out;const auto* Port=L.ById(L.Nearest(Station,L.Dock));if(Port&&!Port->Ready())Port=nullptr;
    const P From=Pt(Port?Port->Cell:L.Dock);
    if(Port){static const FIntPoint Fronts[4]={{-1,0},{0,-1},{1,0},{0,1}};Out.Terminal=true;Out.Door=Pt(Port->Cell+Fronts[Port->Turn&3]);}
    // Lots close to the water around a stretch of shore.
    auto Taken=[&](const FShore& S,double Half)
    {
        for(const auto& B:L.Places)
        {
            bool Hit=false;
            ForCells(B,[&](FIntPoint Q){const P At=Pt(Q);if(P::DistSquared(At,S.At)<=16&&Coast(Island,At)<=1.45&&FMath::Abs(S.Frame().InverseTransformPosition(V(At.X*Unit,At.Y*Unit,0)).Y)<Half*Unit)Hit=true;});
            if(Hit)return true;
        }
        return false;
    };
    const bool Pier0=!Port&&L.At(L.Dock);               // on the first island a pier takes the middle: land beside it
    bool Found=false;
    for(double Far:{4.6,6.8,9.4,12.})for(double Side:{1.,-1.})if(!Found)
    {
        const double Shift=Pier0?-Side*1.35:0;const FShore Q=Shore(Island,From,Shift-Side*Far);
        if(Taken(Q,1.9)&&!(Far>11&&Side<0))continue;
        Out.Side=Side;Out.Quay=Q;Out.Berth=Shore(Island,From,Shift);Found=true;
    }
    // A terminal at the water's edge takes the bridge right to its wall.
    for(double X=-240;X<Out.Gate;X+=10)if(const auto* B=L.At(Cell(Out.Berth.Tile(X+16,0)));B&&!IsRoad(B->Kind)&&B->Kind!=Pier){Out.Gate=X;Out.Indoors=true;break;}
    return Out;
}
bool Occupied(const FLayout& Plan,P At)
{
    const V Q(At.X*Unit,At.Y*Unit,0),A=Plan.Berth.Frame().InverseTransformPosition(Q),B=Plan.Quay.Frame().InverseTransformPosition(Q);
    return (FMath::Abs(A.Y)<640&&A.X<420)||(B.Y*Plan.Side>-2200&&B.Y*Plan.Side<860&&B.X<380);
}
bool Rough(const FTISession& S){return S.Weather==Gale||StormEye(S);}
bool Shut(const FTISession& S)
{
    const auto& X=S.Storm;return Rough(S)||X.Phase==StormLanding||(X.Phase==StormWatch&&S.Day>=X.Lands-1)||(X.Phase==StormAfter&&S.Day==X.Lands);
}
FCourse Approach(double E,double Run)
{
    // Straight in from the sea, then one long curve that ends alongside.
    constexpr double R=1750,Most=.92;const double A=FMath::Min(Run/R,Most),Rest=FMath::Max(0.,Run-R*Most);
    return {P(BerthX-R*(1-FMath::Cos(A))-Rest*FMath::Sin(Most),E*(R*FMath::Sin(A)+Rest*FMath::Cos(Most))),P(FMath::Sin(A),-E*FMath::Cos(A))};
}
FCourse Leave(double E,double Run)
{
    constexpr double R=1650,Most=1.24;const double A=FMath::Min(Run/R,Most),Rest=FMath::Max(0.,Run-R*Most);
    return {P(BerthX-R*(1-FMath::Cos(A))-Rest*FMath::Sin(Most),-E*(R*FMath::Sin(A)+Rest*FMath::Cos(Most))),P(-FMath::Sin(A),-E*FMath::Cos(A))};
}
// Free of lots, trees and rocks.
struct FRoom
{
    const FTILand& L;int Island;TArray<P> Lots,Knots;
    FRoom(const FTILand& Land,int I):L(Land),Island(I)
    {
        for(const auto& B:L.Places)ForCells(B,[&](FIntPoint Q){if(Coast(I,Pt(Q))<3.2)Lots.Add(Pt(Q));});
        for(const auto& N:L.Nodes)if(N.Kind!=Litter&&N.Kind!=Wildflower&&Coast(I,Pt(N.Cell))<2.4)Knots.Add(Pt(N.Cell));
    }
    bool Free(const P& Q,double R)const
    {
        for(const P& B:Lots)if(FMath::Abs(Q.X-B.X)<.5+R&&FMath::Abs(Q.Y-B.Y)<.5+R)return false;
        for(const P& B:Knots)if(P::DistSquared(Q,B)<FMath::Square(.34+R))return false;
        return true;
    }
};
void Boards(const FTILand& L,int Island,TArray<FPlank>& Out)
{
    Out.Reset();const FLayout Plan=Layout(L,Island);const FRoom Room0(L,Island);constexpr double Step=.037;
    struct FRail {int Island=-1;P From;TArray<P> Line;};
    static FRail Known;                                 // the contour itself only depends on where the ferry lands
    if(Known.Island!=Island||P::DistSquared(Known.From,Plan.Berth.At)>1.e-4)
    {
        Known.Island=Island;Known.From=Plan.Berth.At;Known.Line.Reset();const P Mid=Onto(Island,Plan.Berth.At,1.36,12);
        TArray<P> West;P Q=Mid;for(int I=0;I<300;++I)West.Add(Q=Along(Island,Q,1.36,-Step));for(int I=West.Num()-1;I>=0;--I)Known.Line.Add(West[I]);
        Q=Mid;Known.Line.Add(Q);for(int I=0;I<300;++I)Known.Line.Add(Q=Along(Island,Q,1.36,Step));
    }
    int From=-1;const auto& Line=Known.Line;
    for(int I=0;I<=Line.Num();++I)
    {
        const bool Good=I<Line.Num()&&Room0.Free(Line[I],.15);
        if(Good){if(From<0)From=I;continue;}
        if(From>=0&&I-From>=44)for(int J=From;J<I;++J){const P G=Climb(Island,Line[J]);Out.Add({Line[J],float(FMath::RadiansToDegrees(FMath::Atan2(G.Y,G.X))),132});}
        From=-1;
    }
    // From the gate of the landing stage to the terminal, or up to the boards.
    if(Plan.Indoors)return;
    const P Gate=Plan.Berth.Tile(262,0),Goal=Plan.Terminal?Plan.Door+(Gate-Plan.Door).GetSafeNormal()*.1:Plan.Berth.Tile(700,0);const P D=(Goal-Gate).GetSafeNormal();
    for(double S=0;S<P::Distance(Gate,Goal);S+=Step){const P Q=Gate+D*S;if(!Plan.Terminal&&(Coast(Island,Q)>1.26||!Room0.Free(Q,.1)))break;Out.Add({Q,float(FMath::RadiansToDegrees(FMath::Atan2(-D.X,D.Y))),156});}
}

// ---------------------------------------------------------------- things to put there

// One character as a solid sign, read from local -X. The foot stands on Z=0, faces are lit after dark.
void Letter(Batch& M,TCHAR What,V At,double Size,double Deep,C Face0,C Side0,double Turn)
{
    const FSpot Spot(M,At,Turn);const double S=Size/100.,W=Size*.118;int N=0;
    for(const auto& Stroke:Roads::Glyph(What))for(int I=0;I+1<Stroke.Num();++I,++N)
    {
        const V A(0,(Stroke[I].X-50)*S*.98,Stroke[I].Y*S),B(0,(Stroke[I+1].X-50)*S*.98,Stroke[I+1].Y*S),D=B-A,Mid=(A+B)*.5;const FRotator Lean(0,0,-FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Y)));
        {const FSkin Shell(M,ESurf::Plastic);Soft(M,Mid+V(N%4*.5,0,0),V(Deep-N%4,D.Size()+W*.92,W),Side0,Lean,Size*.012);}
        const FSkin Shine(M,ESurf::Glow);Soft(M,Mid+V(-Deep*.5-Size*.004-N%5*.12,0,0),V(Size*.012,D.Size()+W*.66,W*.72),Face0,Lean,Size*.003);
    }
}
static void Container(Batch& M,V At,double Yaw,C K,int Icon=0)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Rib(M,ESurf::Ribbed,0,V::UpVector);Soft(M,V(0,0,53),{236,97,98},K,FRotator::ZeroRotator,1.4);}BoxGear(M,242,102,106,K,-1);
    const FSkin Shell(M,ESurf::Plastic);if(Icon)for(double E:{-1.,1.}){const FFace F=E<0?FFace{V(-60,-48.6,0),V(1,0,0),V(0,-1,0)}:FFace{V(60,48.6,0),V(-1,0,0),V(0,1,0)};Plaque(M,F,30,90,28,78,4,0,1.4,.6,K);SignIcon(M,F,60,53,1.8,44,Icon,White);}
}
void Mooring(Batch& M,V At){const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{16,-4,Steel},{16,1.4,Steel},{14.6,3,Steel},{9.4,3.4,Yellow},{8.2,7,Yellow},{7.8,13,Yellow},{8.2,20,Yellow},{11,24,Yellow},{15,26,Yellow},{15.6,28.6,Yellow},{14.4,31.4,Yellow},{10,33.6,Shade(Yellow,1.05)},{0,34.6,Shade(Yellow,1.05)}},18);for(int I=0;I<6;++I)Lathe(M,At+Rad(I*PI/3+.3,12.4,3),{{1.9,0,Alu},{1.9,1.8,Alu},{0,2.6,Alu}},6);for(int I=0;I<3;++I)Lathe(M,At+V(0,0,9+I*2.6),{{8,-1.2,0xd9c99e},{10.4,0,0xefe3c2},{8,1.2,0xd9c99e}},16);}
void Fender(Batch& M,V At,double High){const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{9,0,Shadow0},{12,.6,Rubber0},{13,2.4,Rubber0},{13,High-2.4,Rubber0},{12,High-.6,Shade(Rubber0,1.2)},{6,High,Shade(Rubber0,1.2)},{5,High-3,Shadow0},{0,High-3,Shadow0}},14);for(double T:{.15,.5,.85})Lathe(M,At+V(0,0,High*T-2),{{13,0,Steel},{14.2,.4,Steel},{14.2,3.6,Steel},{13,4,Steel}},14);for(double E:{-1.,1.})Rod(M,At+V(4,E*11,High*.85),At+V(14,E*17,High+9),.9,Steel,5);}
void Floodlight(Batch& M,V At,double Yaw,double High)
{
    // Tapered mast on a bolted foot, a door for the fuses, rungs, a head frame with two lamps that have fins and visors.
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{18,-6,Concrete},{18,3,Concrete},{16.6,4.4,Concrete},{13,4.6,Steel},{13,6.4,Steel},{8,7.4,Steel},{7.4,9,White},{5.8,High*.5,White},{6.2,High*.5+.4,0xdfe5e7},{6.2,High*.5+3,0xdfe5e7},{5.7,High*.5+3.4,White},{4.2,High,White},{0,High+2,White}},14);for(int I=0;I<6;++I)Lathe(M,Rad(I*PI/3,10.6,6.2),{{1.5,0,Alu},{1.5,2,Alu},{0,2.6,Alu}},6);Plaque(M,V(-7.2,3.4,22),V(-7.2,-3.4,22),V(-7,-3.4,46),V(-7,3.4,46),1.6,0,-1,.6,.4,0xdfe5e7,nullptr,-V::ForwardVector);for(int I=0;I<int((High-70)/16);++I)Rod(M,V(5,-6,64+I*16),V(5,6,64+I*16),.8,Steel,4);
        Soft(M,V(-8,0,High-4),{6,78,5},White,FRotator::ZeroRotator,1.4);Rod(M,V(0,0,High-22),V(-8,30,High-5),1.6,White,6);Rod(M,V(0,0,High-22),V(-8,-30,High-5),1.6,White,6);for(double Y:{-24.,24.}){const FSpot Head(M,V(-16,Y,High+2),FRotator(-32,0,0));Stack(M,{{-5,6,-18,18,3,-11,Shade(Ink,.9)},{-7,7,-19,19,3,-10,Ink},{-7,7,-19,19,3,10,Ink},{-5,6,-18,18,3,11,Shade(Ink,1.2)}},true);for(int I=0;I<7;++I)Soft(M,V(8.6,-15+I*5,0),{4,1.2,18},Shade(Ink,1.15),FRotator::ZeroRotator,.3);Soft(M,V(-10,0,11),{10,37,1.4},Ink,FRotator(12,0,0),.5);}}
    const FSkin Shine(M,ESurf::Glow);for(double Y:{-24.,24.}){const FSpot Head(M,V(-16,Y,High+2),FRotator(-32,0,0));for(int I=0;I<2;++I)Plaque(M,V(-7,16-I*17,-8),V(-7,1-I*17,-8),V(-7,1-I*17,8),V(-7,16-I*17,8),2,0,0,.8,.3,0xfff3d6,nullptr,-V::ForwardVector);}
}
struct FBeam {V At;C Paint;double Power;};
// Concrete quay with containers, then the breakwater with the name on it. E points towards the ferry.
static void QuayWorks(Batch& M,double E,int Seed,TArray<FBeam>& Lamps)
{
    auto Slab0=[&](double X0,double X1,double A,double B,double Low0,double Top){Platform(M,V(X0,FMath::Min(E*A,E*B),Low0),V(X1,FMath::Max(E*A,E*B),Top),8,0xd0d7d9,150);};
    constexpr double Top=38,Mole=54;
    Slab0(-960,46,-360,700,-190,Top);Slab0(-1964,-940,-560,-330,-230,Mole);Slab0(-1964,-1716,-1980,-330,-240,Mole);
    {const FSkin S(M,ESurf::Concrete);Soft(M,V(142,E*170,24),{214,270,14},0xcbd2d3,FRotator(-6.4,0,0),3);}
    {
        const FSkin Paint0(M,ESurf::Plastic);
        Soft(M,V(-950,E*170,Top+.5),{15,1050,2},Yellow,FRotator::ZeroRotator,.5);Soft(M,V(-450,E*690,Top+.5),{990,15,2},Yellow,FRotator::ZeroRotator,.5);
        for(int I=0;I<6;++I)Soft(M,V(-620+I*0.,E*(-270+I*180.),Top+.4),{6,120,1.4},White,FRotator::ZeroRotator,.4);
        for(double X:{-878.,-692.})Soft(M,V(X,E*170,Top+1.5),{9,1040,4},Steel,FRotator::ZeroRotator,1);         // crane track
    }
    for(int I=0;I<6;++I)Fender(M,V(-972,E*(-290+I*185.),-40),76);for(int I=0;I<4;++I)Mooring(M,V(-934,E*(-220+I*260.),Top));for(int I=0;I<4;++I)Fender(M,V(-120-I*230,E*712,-34),70);
    // Boxes, up to three high.
    constexpr C Dyes[]={Coral,Teal,Azure,Yellow,White,0x35495a};int N=0;
    for(int I=0;I<4;++I)for(int J=0;J<2;++J){const int High=1+int(Noise(I,J,Seed+7)*2.7);if(I==3&&J==0)continue;for(int H=0;H<High;++H,++N)Container(M,V(-540+I*118,E*(455-J*262)+(Noise(N,3,Seed)-.5)*7,Top+H*107),90+(Noise(N,4,Seed)-.5)*2.4,Dyes[(N*5+I*2+J*3+Seed)%6],N%3==0?26:N%4==1?8:0);}
    Forklift(M,V(-196,E*150,Top),E*90,Yellow);PalletStack(M,V(-60,E*-60,Top),8,3,0,Seed+3);PalletStack(M,V(-64,E*40,Top),-5,2,2,Seed+5);
    // Harbour office in a white box.
    {
        const V O(-240,E*-226,Top);Container(M,O,E>0?90:-90,White);const FSkin Clear(M,ESurf::Glass);const V Lo=O+V(-50,-119,0),Hi=O+V(50,119,106);for(int D:{Front,Back})for(double A:{36.,110.,184.})Pillow(M,SideOf(Lo,Hi,D),A-22,A+42,38,84,.6,2,3,Pane,.1);
        const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo+V(-22,-8,104),Hi+V(22,8,8),6,3,Azure,White);Rod(M,O+V(0,60,112),O+V(0,60,214),2,White,5);Soft(M,O+V(0,60,196),{5,44,6},White,FRotator(0,30,0),1.6);
    }
    Floodlight(M,V(-20,E*650,Top),E*-35,470);Floodlight(M,V(-900,E*-300,Top),180-E*40,430);Lamps.Add({V(-70,E*600,430),0xfff0d0,1.25});Lamps.Add({V(-850,E*-250,390),0xfff0d0,1.1});
    // Walkway out to the letters: railing on the sheltered side, boards underfoot, lit edge.
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<54;++I)Soft(M,V(-980-I*18.3,E*-445,Mole+2),{16.6,150,5},Vary(Decking,I,2,Seed,.06),FRotator::ZeroRotator,1.3);for(int I=0;I<76;++I)Soft(M,V(-1762,E*(-540-I*18.6),Mole+2),{74,16.8,5},Vary(Decking,I,5,Seed,.06),FRotator::ZeroRotator,1.3);}
    Railing(M,V(-960,E*-342,Mole),V(-1726,E*-342,Mole),88,White,8,0xb7dfec);Railing(M,V(-1722,E*-560,Mole),V(-1722,E*-1960,Mole),88,White,14,0xb7dfec);
    {const FSkin Shine(M,ESurf::Glow);Soft(M,V(-1716,E*-1240,Mole-7),{3,1360,4},0xffe2ae,FRotator::ZeroRotator,1);Soft(M,V(-1340,E*-331,Mole-7),{740,3,4},0xffe2ae,FRotator::ZeroRotator,1);}
    // The name of the island. It always reads from left to right for somebody who comes from the sea.
    {const FSkin S(M,ESurf::Concrete);RoundBox(M,V(-1922,FMath::Min(E*-1760,E*-580),Mole),V(-1838,FMath::Max(E*-1760,E*-580),Mole+24),8,4,0xe6eaea,0xf6f8f7,2);}
    static const TCHAR Name[]={TEXT('潮'),TEXT('汐'),TEXT('岛')};for(int I=0;I<3;++I)Letter(M,Name[I],V(-1880,E*-1170+(I-1)*386.,Mole+24),338,50,White,I==1?C(Teal):C(Coral));
    for(int I=0;I<3;++I)Lamps.Add({V(-1960,E*-1170+(I-1)*386.,190),0xfff0dc,1.1});
    // Light at the end of the breakwater.
    {
        const V O(-1840,E*-1894,Mole);const FSkin Shell(M,ESurf::Plastic);Lathe(M,O,{{52,0,0xd5dbdc},{52,12,0xd5dbdc},{38,16,White},{30,150,White},{30,150,0x23a05a},{26,232,0x23a05a},{26,232,White},{25,270,White},{38,276,White},{38,284,White},{18,286,White}},16);
        Lathe(M,O+V(0,0,332),{{24,0,0x23a05a},{20,10,0x23a05a},{0,20,0x23a05a}},14);for(int I=0;I<6;++I){const V Q=O+Rad(I*PI/3,34,284);Rod(M,Q,Q+V(0,0,26),1.6,White,4);}const FSkin Shine(M,ESurf::Glow);Lathe(M,O,{{16,286,0x7dffb0},{17,310,0xc8ffd9},{16,334,0x7dffb0}},12);
    }
    for(double Y:{-1240.,-700.})BenchSeat(M,V(-1752,E*Y,Mole+4),180,Decking,Ink);RubberRing(M,V(-1724,E*-960,Mole+58),20,6,Coral,White,FRotator(90,0,0));
}
static void CraneBase(Batch& M)
{
    const FSkin Shell(M,ESurf::Plastic);
    for(double X:{-93.,93.}){for(double Y:{-105.,105.}){Rod(M,V(X,Y,24),V(X*.62,Y*.56,334),10,White,8);Soft(M,V(X,Y,16),{24,74,22},Ink,FRotator::ZeroRotator,4);for(double T:{-22.,22.})Rod(M,V(X-9,Y+T,8),V(X+9,Y+T,8),8,Steel,8);}Rod(M,V(X,-105,24),V(X,105,24),7,White,6);Rod(M,V(X*.83,-88,122),V(X*.83,88,122),6,Teal,6);}
    for(double Y:{-1.,1.}){Rod(M,V(-84,Y*94,96),V(70,Y*70,250),4.6,White,5);Rod(M,V(84,Y*94,96),V(-70,Y*70,250),4.6,White,5);}
    RoundBox(M,V(-76,-76,328),V(76,76,346),14,4,Teal,Shade(Teal,1.06));Lathe(M,V(0,0,346),{{46,0,Ink},{46,14,Ink},{42,18,Steel},{0,18,Steel}},18);
    for(int I=0;I<13;++I)Rod(M,V(64,-52,40+I*23),V(64,-74,40+I*23),1.8,Yellow,4);for(double Y:{-52.,-74.})Rod(M,V(64,Y,28),V(64,Y,330),2.4,Yellow,4);
}
constexpr double CraneRing=364;
static void CraneTop(Batch& M,C Load)            // turns on the ring, boom towards local -X
{
    const FSkin Shell(M,ESurf::Plastic);
    RoundBox(M,V(-34,-54,0),V(118,54,92),12,5,White,White);Loop(M,V(-34,-54,14),V(118,54,30),12,1,1,Teal,Teal);RoundBox(M,V(112,-46,8),V(154,46,76),7,4,Ink,Ink);for(int I=0;I<4;++I)Soft(M,V(155,-33+I*22,42),{3,11,60},Yellow,FRotator::ZeroRotator,1);
    RoundBox(M,V(-88,-60,14),V(-36,-14,82),7,4,Teal,White);{const FSkin Clear(M,ESurf::Glass);const V Lo(-88,-60,14),Hi(-36,-14,82);Pillow(M,SideOf(Lo,Hi,Front),4,42,20,60,.4,2,4,Pane,.1);for(int D:{Left,Right})Pillow(M,SideOf(Lo,Hi,D),6,46,24,60,.4,2,4,Pane,.1);}
    // Boom: four chords and a zigzag. Mast and stays hold it.
    const V Foot(-30,0,74),Tip(-560,0,330);auto On=[&](double T,double Y,double Z){const double Slim=1-T*.72;return FMath::Lerp(Foot,Tip,T)+V(0,Y*20*Slim,Z*15*Slim);};
    for(double Y:{-1.,1.})for(double Z:{-1.,1.})Rod(M,On(0,Y,Z),On(1,Y,Z),4.2,White,5);
    for(int I=0;I<11;++I)for(double Y:{-1.,1.})Rod(M,On(I/11.,Y,I%2?1:-1),On((I+1)/11.,Y,I%2?-1:1),2.2,White,4);for(int I=0;I<11;++I)Rod(M,On(I/11.,-1,I%2?1:-1),On((I+1)/11.,1,I%2?1:-1),2.2,White,4);
    const V Peak(34,0,262);for(double Y:{-34.,34.}){Rod(M,V(-14,Y,90),Peak,5,Teal,6);Rod(M,V(92,Y,90),Peak,5,Teal,6);}for(double Y:{-1.,1.}){Rod(M,Peak,On(.58,Y,1),1.4,Ink,4);Rod(M,Peak,On(.98,Y,1),1.4,Ink,4);}
    Lathe(M,Tip+V(0,0,-6),{{0,-9,Ink},{12,-5,Yellow},{12,5,Yellow},{0,9,Ink}},10);
    const V Hook=Tip-V(6,0,300);for(double Y:{-5.,5.})Rod(M,Tip+V(-6,Y,-8),Hook+V(0,Y,30),1.1,Ink,3);Soft(M,Hook+V(0,0,20),{22,26,24},Yellow,FRotator::ZeroRotator,5);
    for(double X:{-1.,1.})for(double Y:{-1.,1.})Rod(M,Hook+V(0,0,8),Hook+V(X*40,Y*92,-44),1.2,Ink,3);Soft(M,Hook+V(0,0,-48),{92,232,10},Yellow,FRotator::ZeroRotator,3);Container(M,Hook-V(0,0,160),90,Load,26);
    const FSkin Shine(M,ESurf::Glow);Spark(M,Peak+V(0,0,10),6,0xff5b4a);Spark(M,Tip+V(0,0,16),5,0xff5b4a);Soft(M,V(-60,-37,86),{20,20,5},0xffa733,FRotator::ZeroRotator,2);
}
static void Tetrapod(Batch& M)
{
    // Cast in one piece: four legs that grow out of the middle, a mark of the mould, green where the water reaches.
    const FSkin S(M,ESurf::Concrete);M.Oval(V::ZeroVector,V(33),0xb9c2c5,14,9);
    const V Way[]={V(0,0,1),V(.943,0,-.333),V(-.471,.816,-.333),V(-.471,-.816,-.333)};for(const V& D:Way){const FSpot Leg(M,V::ZeroVector,FRotationMatrix::MakeFromZ(D).Rotator());const C K=D.Z<0?C(0x9fa99a):C(0xc3cbcd);Lathe(M,V::ZeroVector,{{34,4,0xb4bdc1},{28,16,0xb9c2c5},{24,34,Mix(0xb9c2c5,K,.5)},{20.6,68,K},{19.4,74,Shade(K,1.04)},{15,78,Shade(K,1.06)},{0,79,Shade(K,1.06)}},14);Seam(M,{V(26.6,0,22),V(20.9,0,68)},V(1,0,.15),1.2,Shade(K,.84));}
}
// Floats. Z=0 is the water, local -X the ferry.
static void Pontoon(Batch& M,double E,int Seed)
{
    {const FSkin S(M,ESurf::Concrete);RoundBox(M,V(-655,-450,-44),V(-345,450,30),12,4,0x7f939c,0xc9d2d5,2);}
    {const FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);for(int I=0;I<46;++I)Soft(M,V(-500,-437+I*19.4,32.5),{296,17.8,5},Vary(Decking,I,3,Seed,.06),FRotator::ZeroRotator,1.3);}
    {const FSkin Edge(M,ESurf::Plastic);Loop(M,V(-657,-452,24),V(-343,452,37),12,1.5,7,Yellow,Yellow);}{const FSkin Shine(M,ESurf::Glow);Loop(M,V(-656,-451,14),V(-344,451,18),12,1.4,1,0xffe2ae,0xffe2ae);}
    for(double Y:{-400.,-200.,200.,400.}){Mooring(M,V(-634,Y,36));Fender(M,V(-669,Y+60,-24),56);}
    // Shelter over the benches: glass, white roof, ferry sign.
    {
        const FSkin Shell(M,ESurf::Plastic);for(double Y:{-196.,0.,196.}){Soft(M,V(-366,Y,140),{8,8,212},Ink,FRotator::ZeroRotator,2);Pipe(M,{V(-366,Y,234),V(-392,Y,248),V(-470,Y,254)},3,Ink,5);}RoundBox(M,V(-486,-222,252),V(-350,222,264),12,4,White,White);Loop(M,V(-486,-222,254),V(-350,222,261),12,1.2,1,Azure,Azure);
        const FSkin Shine(M,ESurf::Glow);Soft(M,V(-420,0,250.6),{92,410,2},0xfff2da,FRotator::ZeroRotator,.6);
    }
    {const FSkin Clear(M,ESurf::Plastic);for(double Y:{-98.,98.})Flap(M,V(-364,Y-88,226),V(-364,Y+88,226),V(-364,Y+88,64),V(-364,Y-88,64),0xb7dfec);}
    for(double Y:{-98.,98.})BenchSeat(M,V(-392,Y,36),0,White,Azure);LitterBin(M,V(-372,E*-236,36),0,Teal);
    // Ticket kiosk.
    {
        const double Y=E*336;const V Lo(-446,Y-62,35),Hi(-352,Y+62,196);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,10,4,Azure,White);RoundBox(M,Lo-V(26,8,-158),Hi+V(4,8,9),10,4,White,White);Soft(M,V(-456,Y,96),{26,104,5},White,FRotator::ZeroRotator,2);}
        const FFace F=SideOf(Lo,Hi,Front);{const FSkin Clear(M,ESurf::Glass);Pillow(M,F,14,110,66,132,.4,2,4,Pane,.1);}SignIcon(M,F,28,34,1.4,30,26,White);
        const FSkin Shine(M,ESurf::Glow);Soft(M,V(-440,Y,232),{12,104,46},Azure,FRotator::ZeroRotator,4);SignIcon(M,FFace{V(-446.4,Y+52,209),V(0,-1,0),V(-1,0,0)},52,23,.4,38,26,White);
    }
    {const V Q(-362,E*-330,36);const FSkin Shell(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,112),3,White,6);RubberRing(M,Q+V(-7,0,84),19,6,Coral,White,FRotator(90,0,0));}Planter(M,V(-372,E*-404,36),{70,30,28},90,White,Reeds,Seed);
}
// The part of the landing stage that stands still: piles, bridge and gate.
static void Bridge(Batch& M,double End,bool Gated,double Ground0,int Seed)
{
    {const FSkin Shell(M,ESurf::Plastic);for(double X:{-690.,-314.})for(double Y:{-470.,470.})Lathe(M,V(X,Y,-190),{{15,0,Steel},{15,344,Steel},{17,346,White},{17,364,White},{0,376,White}},10);}
    const V A(-376,0,42),B(End,0,Ground0+7),D=B-A;const double Lean=FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.X));
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);const int N=FMath::Max(6,FMath::RoundToInt(D.X/18.6));for(int I=0;I<N;++I)Soft(M,FMath::Lerp(A,B,(I+.5)/N)-V(0,0,2),{D.Size()/N-1.5,146,5},Vary(Decking,I,4,Seed,.06),FRotator(Lean,0,0),1.3);}
    {const FSkin Shell(M,ESurf::Plastic);for(double Y:{-75.,75.})Rod(M,A+V(0,Y,-8),B+V(0,Y,-8),6,Azure,6);for(double X:{-160.,60.})if(X<End-30)for(double Y:{-66.,66.}){const double Z=FMath::Lerp(A.Z,B.Z,(X-A.X)/D.X);Rod(M,V(X,Y,-150),V(X,Y,Z-8),7,Steel,7);}}
    for(double Y:{-73.,73.}){Railing(M,A+V(6,Y,0),B+V(-24,Y,0),92,White,6,0xb7dfec);const FSkin Shine(M,ESurf::Glow);Rod(M,A+V(0,Y*1.09,-6),B+V(0,Y*1.09,-6),2.2,0xffe2ae,4);}
    if(!Gated)return;
    {
        const FSkin Shell(M,ESurf::Plastic);for(double Y:{-104.,104.})Rod(M,V(250,Y,-10),V(250,Y,B.Z+262),7,White,8);RoundBox(M,V(238,-128,B.Z+206),V(262,128,B.Z+270),7,4,Azure,White);
    }
    for(double Face0:{0.,180.}){const FSpot Panel0(M,V(250,0,B.Z+214),Face0);Letter(M,TEXT('码'),V(-13.5,-34,0),46,3,White,White);Letter(M,TEXT('头'),V(-13.5,34,0),46,3,White,White);}
}
static void Sunshade(Batch& M,int Kind)
{
    constexpr C Dyes[]={Teal,Coral,Yellow};const C K=Dyes[Kind%3];Parasol(M,V::ZeroVector,104,214,K,White,.06);
    if(M.Furled)
    {
        // The loungers lie under a cover with two straps, and a line holds them to the pole.
        for(double Y:{-62.,62.}){{const FSkin Cover(M,ESurf::Cloth);Soft(M,V(-26,Y,11),{178,60,19},Y<0?Shade(K,.92):C(0xe9eef0),FRotator::ZeroRotator,7);}const FSkin Strap(M,ESurf::Plastic);for(double X:{-78.,26.})Soft(M,V(X,Y,11.4),{6,61.5,20.4},Ink,FRotator::ZeroRotator,7);Rod(M,V(-18,Y*.55,16),V(0,0,58),1.1,White,3);}
        return;
    }
    for(double Y:{-62.,62.})Lounger(M,V(-26,Y,0),Kind==1?4:-4,Y<0?K:C(White),White);
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(-10,0,0),{{4,0,White},{4,30,White},{22,33,White},{22,37,White},{0,37,White}},12);Rod(M,V(-14,8,37),V(-14,8,52),4,Kind==2?C(Coral):C(0xffb03a),7);Rod(M,V(-14,8,52),V(-10,11,62),.9,White,3);}
    if(Kind==0){const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(44,-30,0),V(76,14,28),5,3,Azure,White);}
    if(Kind==1)RubberRing(M,V(-104,6,9),27,9,0xff8fb0,White);
    if(Kind==2){Bucket(M,V(-112,-10,0),Coral,.8);const FSkin Grit(M,ESurf::Stone);for(int I=0;I<4;++I)Lathe(M,V(-126,-34,0)+Rad(I*PI*.5,15),{{11,0,0xe8d2a2},{10,20,0xe8d2a2},{13,21,0xe8d2a2},{13,26,0xe8d2a2},{0,26,0xe8d2a2}},9);Lathe(M,V(-126,-34,0),{{14,0,0xe8d2a2},{12,34,0xe8d2a2},{0,52,0xe8d2a2}},10);}
}
static void NetCourt(Batch& M)
{
    // Beach volleyball: 700 by 380, net along X.
    {const FSkin Tape(M,ESurf::Plastic);for(double Y:{-350.,350.})Soft(M,V(0,Y,1),{380,7,2},Azure,FRotator::ZeroRotator,.6);for(double X:{-190.,190.})Soft(M,V(X,0,1),{7,700,2},Azure,FRotator::ZeroRotator,.6);for(double X:{-206.,206.}){Rod(M,V(X,0,-10),V(X,0,196),5,White,7);Rod(M,V(X,0,4),V(X,0,120),9,Coral,8);}Soft(M,V(0,0,190),{408,3,8},White,FRotator::ZeroRotator,1);Soft(M,V(0,0,112),{408,3,6},White,FRotator::ZeroRotator,1);}
    const FSkin Net(M,ESurf::Cloth);for(int I=0;I<21;++I)Rod(M,V(-200+I*20,0,114),V(-200+I*20,0,188),.8,0x35424c,3);for(int I=1;I<5;++I)Rod(M,V(-202,0,114+I*15),V(202,0,114+I*15),.8,0x35424c,3);
    Ball(M,V(-70,150,13),V(13),0xffe27a,10,7);
}
static void Buoy(Batch& M){const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,-12),{{6,0,Shade(Coral,.8)},{12.6,4,Coral},{15.6,11,Coral},{15.6,11,White},{16,16,White},{15.6,21,White},{15.6,21,Coral},{12.6,28,Coral},{6,32.6,Coral},{3,33.4,Shade(Coral,.8)},{3,36,Shade(Coral,.8)},{0,36.6,Shade(Coral,.8)}},16);}
static void Channel(Batch& M,C K,C Lamp0)
{
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,-34),{{30,0,K},{44,12,K},{44,44,K},{36,52,K},{16,56,K},{12,142,K},{0,142,K}},14);for(int I=0;I<3;++I){const V D=Rad(I*2*PI/3);Rod(M,D*32.+V(0,0,16),D*10.+V(0,0,112),2.4,White,4);}Lathe(M,V(0,0,108),{{13,0,White},{13,6,White},{8,8,White}},10);}
    const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,116),{{7,0,Lamp0},{8,10,Lamp0},{0,17,Lamp0}},9);
}

// ---------------------------------------------------------------- further out

const V Islets[]={{-13800,-12600,0},{23800,-13500,0},{26500,11500,0},{15000,18800,0},{-12600,15600,0},{-7200,-20500,0}};
static V Sand(int I){return V(1180+I%2*240,820+I%3*110,196);}
static double IsletYaw(int I){return I*73.+19.;}
void Lagoons(Batch& M)
{
    // UV0 as in BuildShore: tiles to the waterline and height of the bed. Runs out to the depth of the open sea.
    for(int I=0;I<UE_ARRAY_COUNT(Islets);++I)
    {
        const FTransform At(FRotator(0,IsletYaw(I),0),Islets[I]);const V R=Sand(I)*.643;constexpr int Around=48,Rings=33;const int First=M.Pos.Num();
        for(int Q=0;Q<=Rings;++Q)for(int K=0;K<Around;++K)
        {
            const double A=K*2*PI/Around,T=-1.2+Q*.2,Out=T<1.5?T:T+FMath::Square(T-1.5)*.85;const P D(FMath::Cos(A),FMath::Sin(A));const double Edge=P(R.X*D.X,R.Y*D.Y).Size();
            const P Rim(R.X*D.X,R.Y*D.Y);const V X=At.TransformPosition(V(Rim.X+Rim.X/Edge*T*Unit,Rim.Y+Rim.Y/Edge*T*Unit,13));            // above the troughs of the open sea below
            M.Vertex(X,V::UpVector,0x2cc0c6,P(-Out,FMath::Max(-160.,-Out*68)));
        }
        for(int Q=0;Q<Rings;++Q)for(int K=0;K<Around;++K){const int A=First+Q*Around+K,B=First+Q*Around+(K+1)%Around;M.TriangleIndex(A,A+Around,B+Around);M.TriangleIndex(A,B+Around,B);}
    }
}

static void Islet(Batch& M,int I,int Look,int Term)
{
    // Sand all round, a green back, palms, on two of them a small modern house with a jetty.
    const V Size=Sand(I);I=Look;M.TileSeed=I*13+5;{const FSkin Beach0(M,ESurf::Soil);M.Oval(V(0,0,-150),Size,0xf2ddb0,34,8,.05);}
    {const FSkin Lawn(M,ESurf::Soil);M.Oval(V(60,-20,-70),V(800+I%2*170,540+I%3*70,196),Term==3?0xdfe6e2:Term==2?0xb5b55a:0x86bb58,30,9,.12);M.Oval(V(230,60,-20),V(420,320,230),Term==3?0xe6ecea:Term==2?0xa9a84e:0x74ad50,24,8,.14);}
    for(int J=0;J<15;++J){const double A=J*2.4+I,R=190+Noise(J,I,3)*470;Plant(M,V(FMath::Cos(A)*R,FMath::Sin(A)*R*.62,112-R*.10),2.5+Noise(J,I,4)*1.5,J%3?Palm:Shrub,J+I*9);}
    for(int J=0;J<5;++J)M.Stone(V(FMath::Cos(J*1.3+I)*1000,FMath::Sin(J*1.3+I)*720,-6),2.2+Noise(J,I,8)*2.4,J+I*3);
    if(I%2==0)
    {
        const FSpot Spot(M,V(-120,-90,118),I*40.);RoundBox(M,V(-150,-120,-80),V(150,120,8),10,3,0xd9dede,0xe9eded);{const FSkin Coat(M,ESurf::Paint);RoundBox(M,V(-90,-100,8),V(120,100,128),8,3,White,0xe3e8e8);RoundBox(M,V(-40,-60,128),V(120,100,230),8,3,White,White);}{const FSkin Clear(M,ESurf::Glass);Pillow(M,SideOf(V(-90,-100,8),V(120,100,128),Front),16,184,14,96,.4,2,3,Pane,.1);Pillow(M,SideOf(V(-40,-60,128),V(120,100,230),Front),14,146,18,84,.4,2,3,Pane,.1);}
        Parasol(M,V(-120,60,8),70,150,Coral,White);const FSkin Wood0(M,ESurf::Wood);Soft(M,V(-640,0,-96),{980,110,12},Decking,FRotator(2,0,0),3);for(int J=0;J<5;++J)Rod(M,V(-300-J*180,48,-230),V(-300-J*180,48,-70),9,Steel,6);
    }
}
static void Turbine(Batch& M){const FSkin Shell(M,ESurf::Paint);Lathe(M,V(0,0,-200),{{150,0,Yellow},{150,420,Yellow},{118,430,White},{70,5000,White},{0,5010,White}},12);Soft(M,V(60,0,5040),{420,150,160},White,FRotator::ZeroRotator,30);const FSkin Shine(M,ESurf::Glow);Spark(M,V(120,0,5150),26,0xff5b4a);}
static void Rotor(Batch& M)
{
    const FSkin Shell(M,ESurf::Paint);Ball(M,V(-40,0,0),V(110,86,86),White,12,8);
    for(int I=0;I<3;++I){const FSpot Blade(M,V(-40,0,0),FRotator(0,0,I*120.));Worm(M,{{V(0,0,60),52,White},{V(0,16,420),78,White},{V(0,6,1500),46,White},{V(0,0,2560),16,White},{V(0,0,2700),2,Coral}},7,V(.24,1,1));}
}
}

// ---------------------------------------------------------------- keeping it in the scene

using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Clay::Harbour;

ACoastalScene* UIslandHarbour::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandHarbour* UIslandHarbour::Start(ACoastalScene& Scene)
{
    auto* H=NewObject<UIslandHarbour>(&Scene);
    auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Shimmer.M_Shimmer"));if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material M_Shimmer"));
    H->ShimmerPaint=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),H);
    H->Shimmer=Scene.MakeLayer(TEXT("Shimmer"));H->Shimmer->SetVisibility(false);
    return H;
}
UStaticMeshComponent* UIslandHarbour::Part(FName Name,Batch& Shape,bool Shadow,double Soft)
{
    auto& Slot=Parts.FindOrAdd(Name);
    if(!Slot)
    {
        Slot=NewObject<UStaticMeshComponent>(Scene());Slot->SetMobility(EComponentMobility::Movable);Slot->SetupAttachment(Scene()->GetRootComponent());
        Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);Slot->SetCanEverAffectNavigation(false);Slot->SetGenerateOverlapEvents(false);Slot->RegisterComponent();
    }
    if(Soft>0)Shape.Occlude(Soft,-1.e5);
    Slot->SetCastShadow(Shadow);Slot->SetStaticMesh(MakeStaticMesh(this,Shape,Scene()->Base));Slot->SetVisibility(true);
    return Slot;
}
// Lamplight on something that stands in the water: the common pools (IslandLight.cpp) lie on the ground below it.
struct FLit {V At;double R;C Paint;double Power;};
static void Pools(Batch& M,std::initializer_list<FLit> All)
{
    M.RawUV=true;
    for(const auto& X:All)
    {
        const FColor K=RGB(X.Paint).ToFColor(false);const int A=M.Pos.Num();constexpr int N=20;
        auto Add=[&](double R,double T){const int I=M.Vertex(X.At+V(FMath::Cos(T)*R*X.R,FMath::Sin(T)*R*X.R,0),V::UpVector,0xffffff,P(FMath::Cos(T)*R,FMath::Sin(T)*R));M.Col[I]=FColor(K.R,K.G,K.B,uint8(X.Power*255));};
        Add(0,0);for(double R:{.5,1.})for(int I=0;I<N;++I)Add(R,I*2*PI/N);
        for(int I=0;I<N;++I){const int J=(I+1)%N;M.TriangleIndex(A,A+1+I,A+1+J);M.TriangleIndex(A+1+I,A+1+N+I,A+1+N+J);M.TriangleIndex(A+1+I,A+1+N+J,A+1+J);}
    }
}
UInstancedStaticMeshComponent* UIslandHarbour::Row(FName Name,TFunctionRef<void(Batch&)> Draw,const TArray<FTransform>& At,bool Shadow)
{
    auto& Slot=Rows.FindOrAdd(Name);
    if(!Slot)
    {
        if(At.IsEmpty())return nullptr;
        Batch M;Draw(M);M.Occlude(.7,-1.e5);
        Slot=NewObject<UInstancedStaticMeshComponent>(Scene());Slot->SetMobility(EComponentMobility::Movable);Slot->SetupAttachment(Scene()->GetRootComponent());Slot->SetStaticMesh(MakeStaticMesh(this,M,Scene()->Base));
        Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);Slot->SetCanEverAffectNavigation(false);Slot->SetGenerateOverlapEvents(false);Slot->SetCastShadow(Shadow);Slot->RegisterComponent();
    }
    Slot->ClearInstances();if(At.Num())Slot->AddInstances(At,false,true);
    return Slot;
}
void UIslandHarbour::Clear()
{
    HarbourKey=BeachKey=GleamKey=0;Island=Season=-1;Swimmers.Reset();Buoys.Reset();Loungers.Reset();Gleams.Reset();
    for(auto& X:Parts)if(X.Value)X.Value->SetVisibility(false);
    for(auto& X:Rows)if(X.Value)X.Value->ClearInstances();
}
void UIslandHarbour::Refresh(const FSim& Sim)
{
    const Cost::FScope Watch(Cost::HarbourWork);
    const auto& L=Sim.Here();const int Term=Sim.S.Season();
    const bool Fresh=Sim.S.Local!=Island||Term!=Season;if(Fresh){Clear();Island=Sim.S.Local;Season=Term;}
    Now=Harbour::Layout(L,Island);
    const uint32 Site=HashCombine(HashCombine(uint32(FMath::RoundToInt(Now.Berth.At.X*50)+9000),uint32(FMath::RoundToInt(Now.Berth.At.Y*50)+9000)),uint32(FMath::RoundToInt(Now.Quay.At.Y*50)+9000+FMath::RoundToInt(Now.Gate)*20000));
    if(Site!=HarbourKey)
    {
        HarbourKey=Site;
        const FTransform At=Now.Quay.Frame();Batch Quay;Quay.SeasonId=Season;TArray<FBeam> Lamps;QuayWorks(Quay,Now.Side,Island*31+5,Lamps);Part(TEXT("Quay"),Quay)->SetWorldTransform(At);
        Batch Legs;CraneBase(Legs);const V Track(-785,Now.Side*330,41);Part(TEXT("CraneBase"),Legs)->SetWorldTransform(FTransform(Track)*At);
        Batch Boom;CraneTop(Boom,Island==1?Kit::Azure:Kit::Coral);Part(TEXT("CraneTop"),Boom)->SetWorldTransform(FTransform(Track+V(0,0,CraneRing))*At);
        Batch Float;Pontoon(Float,Now.Side,Island*7+3);Part(TEXT("Pontoon"),Float)->SetWorldTransform(Now.Berth.Frame());
        const P Land0=Now.Berth.Tile(Now.Gate,0);Batch Way;Bridge(Way,Now.Gate,!Now.Indoors,Ground(Island,Land0),Island*11+1);Part(TEXT("Bridge"),Way)->SetWorldTransform(Now.Berth.Frame());
        // Floodlights on the quay, a warm strip in front of the letters, the shelter on the landing stage.
        {const double E=Now.Side;Batch Glow0;Pools(Glow0,{{V(-150,E*470,42),520,0xfff0d0,.85},{V(-700,E*-60,42),500,0xfff0d0,.75},{V(-560,E*420,42),430,0xffe9c4,.6},{V(-1790,E*-1170,60),420,0xffe6bc,.7},{V(-1790,E*-1620,60),380,0xffe6bc,.6},{V(-1800,E*-740,60),380,0xffe6bc,.6}});
        auto* Lit=Part(TEXT("QuayLight"),Glow0,false,0);Lit->SetMaterial(0,Scene()->PoolMaterial);Lit->SetWorldTransform(At);Lit->SetVisibility(false);
        Batch Glow1;Pools(Glow1,{{V(-470,-100,38),330,0xfff2da,.8},{V(-470,120,38),330,0xfff2da,.8},{V(-520,E*330,38),240,0xd8ecff,.7}});auto* Lit1=Part(TEXT("PierLight"),Glow1,false,0);Lit1->SetMaterial(0,Scene()->PoolMaterial);Lit1->SetVisibility(false);}
        TArray<FTransform> Rocks;auto Drop=[&](double X,double Y,double Z,int I){Rocks.Add(FTransform(FRotator(Noise(I,1,3)*360,Noise(I,2,3)*360,Noise(I,3,3)*360),V(X,Now.Side*Y,Z),V(.92+.34*Noise(I,4,3)))*At);};
        for(int I=0;I<20;++I){const double Y=-300-I*88.;Drop(-2052-Noise(I,5,3)*30,Y,-52,I);Drop(-2010+Noise(I,6,3)*16,Y-40,-4,I+40);if(I%2)Drop(-2130,Y,-88,I+80);}for(int I=0;I<7;++I){Drop(-2010+I*56,-2060,-46+I%2*30,I+120);Drop(-1980+I*50,-2110,-80,I+140);}
        Row(TEXT("Tetrapods"),&Tetrapod,Rocks);
        // Buoys that mark the way in.
        Batch Port0,Star0;Channel(Port0,0xe0402f,0xff6a5a);Channel(Star0,0x1f9a56,0x7dffb0);
        Part(TEXT("ChannelRed"),Port0);Part(TEXT("ChannelGreen"),Star0);
        Gleams.Reset();for(const auto& X:Lamps)Gleams.Add({At.TransformPosition(X.At),X.Paint,float(X.Power)});
        const FTransform Pier=Now.Berth.Frame();for(double Y:{-300.,0.,300.})Gleams.Add({Pier.TransformPosition(V(-560,Y,190)),0xffe6bc,.95f});Gleams.Add({Pier.TransformPosition(V(-60,0,120)),0xffe6bc,.8f});
    }
    if(Fresh)
    {
        // Out at sea nothing depends on the town.
        Batch Out;Out.SeasonId=Season;for(int I=0;I<UE_ARRAY_COUNT(Islets);++I){Out.Set(Islets[I],IsletYaw(I));Islet(Out,I,I+Island*2,Season);}Part(TEXT("Islets"),Out,true,0)->SetWorldTransform(FTransform::Identity);
        TArray<FTransform> Masts;Rotors.Reset();for(int I=0;I<9;++I){const V Q(-52000-(I%3)*7600+I*300,-30000+I/3*9400+(I%3)*2600,0);Masts.Add(FTransform(FRotator(0,24,0),Q));Rotors.Add(Q+FRotator(0,24,0).RotateVector(V(-170,0,5040)));}
        // Three smaller ones stand closer, off the far beach, where the usual camera finds them.
        for(const V& Q:{V(17400,-4300,0),V(19300,700,0),V(17900,5700,0)}){Masts.Add(FTransform(FRotator(0,24,0),Q,V(.42)));Rotors.Add(Q+FRotator(0,24,0).RotateVector(V(-170,0,5040)*.42));}
        Row(TEXT("Turbines"),&Turbine,Masts,false);TArray<FTransform> Hubs;for(int I=0;I<Rotors.Num();++I)Hubs.Add(FTransform(FRotator(0,24,0),Rotors[I],Masts[I].GetScale3D()));Row(TEXT("Rotors"),&Rotor,Hubs,false);
        if(!Rival)Rival=UIslandRival::Start(*Scene());Rival->Refresh(Season);                    // the resort on the horizon
    }
    uint32 Key=HashCombine(uint32(Season+2),LandStamp(Island));for(const auto& B:L.Places)if(Large(B.Kind)||Coast(Island,Pt(B.Cell))<3.2)Key=HashCombine(Key,uint32((FMap::Id(B.Cell)*256+B.Kind*2+int(B.Ready()))*4+B.Turn));for(const auto& N:L.Nodes)if(N.Kind!=Litter&&Coast(Island,Pt(N.Cell))<2.4)Key=HashCombine(Key,uint32(FMap::Id(N.Cell)));Key=HashCombine(Key,Site);
    if(Key==BeachKey)return;
    BeachKey=Key;
    const auto& Land=Roads::Relief(Island);const FRoom Room0(L,Island);
    // Boards.
    TArray<FPlank> Planks;Boards(L,Island,Planks);TArray<FTransform> Lay;
    for(int I=0;I<Planks.Num();++I){const auto& X=Planks[I];const V Up=Land.Up(X.At),Ahead=FRotator(0,X.Yaw,0).Vector();Lay.Add(FTransform(FRotationMatrix::MakeFromZX(Up,Ahead).ToQuat(),Land.World(X.At,5+Noise(I,2,4)*.6),V(X.Wide/132.,1,1)));}
    Row(TEXT("Planks"),[](Batch& M){const Kit::FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);Kit::Soft(M,V(0,0,0),{132,16.6,6},Kit::Decking,FRotator::ZeroRotator,1.4);
        for(double E:{-1.,1.})for(double Y:{-4.2,4.2})M.Oval(V(E*57,Y,2.9),V(1.5,1.5,.5),0x5f5650,6,3);},Lay,false);                  // two screws at either end
    // What carries them: a beam along both edges and round piles that stand up between the boards and the sand.
    TArray<FTransform> Beams,Piles;for(int I=0;I+3<Planks.Num();I+=3)for(double E:{-1.,1.})
    {
        auto Edge=[&](int J){const auto& X=Planks[J];return Land.World(X.At+P(FMath::Cos(FMath::DegreesToRadians(X.Yaw)),FMath::Sin(FMath::DegreesToRadians(X.Yaw)))*E*(X.Wide*.5+1.)/Unit,0);};
        const V A=Edge(I),D=Edge(I+3)-A;if(D.SizeSquared()>90.*90.)continue;                                                    // the next stretch starts somewhere else
        Beams.Add(FTransform(FRotationMatrix::MakeFromXZ(D,V::UpVector).ToQuat(),A+D*.5+V(0,0,1),V(D.Size()/50.,1,1)));if(I%12==0)Piles.Add(FTransform(FRotator(0,I*37.,0),A,V(1.,1.,.92+.16*Noise(I,7,E>0?1:2))));
    }
    Row(TEXT("Beams"),[](Batch& M){const Kit::FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);Kit::Soft(M,V(0,0,0),{52,5.4,11},Shade(Kit::Decking,.80),FRotator::ZeroRotator,1.2);},Beams,false);
    Row(TEXT("Piles"),[](Batch& M){const Kit::FSkin Wood0(M,ESurf::Wood);Kit::Lathe(M,V(0,0,-30),{{7.2,0,0x8a6a4c},{7.2,42,0x9c7a58},{6.4,44.2,0xb08c66},{5.2,45,0xc9a67c},{0,45.4,0xd2b088}},12);for(double Z:{4.,7.})Kit::Lathe(M,V(0,0,Z),{{7.1,0,0xe8dfca},{8.2,1.2,0xe8dfca},{7.1,2.4,0xe8dfca}},12);},Piles);
    TArray<FTransform> Posts;for(int I=8;I<Planks.Num();I+=26)if(Planks[I].Wide<140)for(double E:{-1.,1.})if((I/26+(E>0))%2){const P Q=Planks[I].At+P(FMath::Cos(FMath::DegreesToRadians(Planks[I].Yaw)),FMath::Sin(FMath::DegreesToRadians(Planks[I].Yaw)))*E*74./Unit;Posts.Add(FTransform(FRotator(0,Planks[I].Yaw,0),Land.World(Q,0),V(.8)));}
    Row(TEXT("BoardLights"),[](Batch& M){Roads::Model(M,Roads::EGear::Bollard);},Posts);
    // Sunshades, nets and swimmers belong to a beach that is open.
    TArray<FTransform> Shades[3],Courts;Swimmers.Reset();Buoys.Reset();Loungers.Reset();int Count=0;TArray<P> Used;
    auto Stand=[&](const P& Q,double R)
    {
        if(!Room0.Free(Q,R)||Coast(Island,Q)<.44)return false;for(const P& U:Used)if(P::DistSquared(U,Q)<FMath::Square(R+.42))return false;
        if(P::DistSquared(Q,Now.Berth.Tile(300,0))<1.4||P::DistSquared(Q,Now.Quay.Tile(100,0))<2.4)return false;Used.Add(Q);return true;
    };
    for(const auto& B:L.Places)if(B.Kind==Beach&&B.Ready()&&Season!=3)      // packed away in winter
    {
        const FShore Edge=Shore(Island,Pt(B.Cell));
        for(double S:{4.1,-4.1,5.3}){const FShore X=Shore(Island,Edge.At,S);const P Q=X.Tile(430,0);if(Courts.IsEmpty()&&Stand(Q,.62))Courts.Add(FTransform(FRotator(0,X.Yaw,0),Land.World(Q,1)));}
        for(int I=0;I<14;++I){const double S=(I%2?1:-1)*(.95+(I/2)*.62);const FShore X=Shore(Island,Edge.At,S);const P Q=X.Tile(I/2%2?330:480,0);if(Stand(Q,.2)){const FTransform T(FRotator(0,X.Yaw+(Noise(I,B.Id,2)-.5)*26,0),Land.World(Q,1));Shades[Count%3].Add(T);++Count;for(double Y:{-62.,62.})Loungers.Add({FTransform(FRotator(0,180,0),V(-26,Y,0))*T,0});}}
        auto Safe=[&](const P& Q,double R){const V At=Now.Berth.Frame().InverseTransformPosition(V(Q.X*Unit,Q.Y*Unit,0));for(double Run=-700;Run<7000;Run+=250){const P C0=Run<0?P(BerthX,Now.Side*Run):Approach(Now.Side,Run).At;if(P::DistSquared(C0,P(At.X,At.Y))<R*R)return false;}return true;};
        for(int I=0;I<7;++I){const FShore X=Shore(Island,Edge.At,-2.7+I*.95+Noise(I,3,B.Id)*.5);const P Q=X.Tile(-330-Noise(I,4,B.Id)*330,0);if(Safe(Q,620))Swimmers.Add({FTransform(FRotator(0,Noise(I,5,B.Id)*360,0),V(Q.X*Unit,Q.Y*Unit,0)),I*1.7});}
        for(int I=0;I<=34;++I){const FShore X=Shore(Island,Edge.At,-3.4+I*.2);const P Q=X.Tile(-960+FMath::Square(I-17.)*.8,0);if(Safe(Q,520))Buoys.Add({FTransform(V(Q.X*Unit,Q.Y*Unit,0)),I*.6});}
        break;
    }
    static const TCHAR* Names0[]={TEXT("ShadeA"),TEXT("ShadeB"),TEXT("ShadeC")};for(int K=0;K<3;++K){Stands[K]=Shades[K];Row(Names0[K],[K](Batch& M){Sunshade(M,K);},Shades[K]);}
    static const TCHAR* Shut0[]={TEXT("FoldA"),TEXT("FoldB"),TEXT("FoldC")};for(int K=0;K<3;++K)Row(Shut0[K],[K](Batch& M){M.Furled=true;Sunshade(M,K);},Shades[K]);
    Row(TEXT("Courts"),&NetCourt,Courts);TArray<FTransform> Line;for(const auto& X:Buoys)Line.Add(X.At);Row(TEXT("Buoys"),&Buoy,Line,false);Stowed=-1;Stow(Sim);
}
void UIslandHarbour::Bathe(AIslandCaptain& Captain,double Time)
{
    if(Rival)Rival->Move(Captain,Time);
    if(Island<0||Captain.Game.S.Local!=Island)return;
    const auto& S=Captain.Game.S;auto& Stage=*Scene();const double Sea=Stage.WaterHeight,Wild=1;auto Bob=[&](double Phase){return FMath::Sin(Time*1.02+Phase)*2.4*Wild;};
    // People in the water and on the loungers: summer days without rain, more of them when the island is full.
    const bool Warm=(Season==1||S.Weather==Heat)&&S.Minute>=9*60&&S.Minute<18*60+30&&S.Weather!=Showers&&!Shut(S);
    if(Warm&&Stage.Crowd&&Swimmers.Num())
    {
        auto Seen=[&](const V& At){return FVector::Dist2D(At,Captain.LookAt)<Captain.LensReach*1.1;};int Guests=0;for(const auto& Q:S.VisitorBook.Guests)if(Q.Island==Island)Guests+=Q.Size;
        for(int J=0;J<Swimmers.Num();++J)
        {
            const auto& X=Swimmers[J];const V At=X.At.GetLocation()+V(FMath::Sin(Time*.13+X.Phase)*46,FMath::Cos(Time*.11+X.Phase)*46,0);if(!Seen(At))continue;
            static constexpr int Who[]={Surfer,Student,Couple,Remote};auto Look=Fleet::Cast(Who[J%4],J*17+3,J/4);const bool Ring=J%3!=2;Look.Over=Folk::EOver::None;Look.Hat=Folk::EHat::None;Look.Top=Folk::ETop::Tank;Look.Low=Folk::ELow::Shorts;Look.Bag=Ring?Folk::EBag::Ring:Folk::EBag::None;if(Ring){constexpr C Dye[]={0xff8fb0,0xffc53d,0x3d8bff};Look[Folk::Bag]=Dye[J%3];}
            auto Pose=Folk::Act(J%2?Folk::EAct::LookAround:Folk::EAct::Idle,Time,J*31);const double Paddle=FMath::Sin(Time*1.7+X.Phase*2),Tall=Look.Tall;
            Fleet::Hands(Pose,Look,V(Ring?8+Paddle*7:22+Paddle*14,Ring?-38:-(20+Paddle*12),(Ring?90:103)*Tall),V(Ring?8-Paddle*7:22+Paddle*14,Ring?38:20+Paddle*12,(Ring?90:103)*Tall));Pose[Folk::HipPitch]+=Ring?3:9;
            Stage.Crowd->Show(UIslandCrowd::Extra(8,J),Look,Pose,FTransform(FRotator(FMath::Sin(Time*1.1+X.Phase)*4,X.At.Rotator().Yaw+FMath::Sin(Time*.2+X.Phase)*40,0),At+V(0,0,Sea+Bob(X.Phase)-(Ring?77:100)*Tall)));
        }
        for(int J=0;J<FMath::Min(Loungers.Num(),Guests/5);++J)
        {
            const auto& X=Loungers[(J*5+2)%Loungers.Num()];if(!Seen(X.At.GetLocation()))continue;
            auto Look=Fleet::Cast(J%2?Surfer:Couple,J*13+5,J%2);Look.Bag=Folk::EBag::None;Look.Shoe=Folk::EShoe::Slide;if(J%3)Look.Wear=Folk::EWear::Shades;
            auto Pose=Folk::Act(Folk::EAct::Lounge,Time,J*7+3);Folk::Perch(Pose,Look,33,Folk::EAct::Lounge);Stage.Crowd->Show(UIslandCrowd::Extra(8,40+J),Look,Pose,X.At);
        }
    }
}
void UIslandHarbour::Stow(const Tide::FSim& Sim)
{
    const int Turn=FurlTurn(Sim,Island);if(Turn==Stowed)return;Stowed=Turn;
    static const TCHAR* Names0[][2]={{TEXT("ShadeA"),TEXT("FoldA")},{TEXT("ShadeB"),TEXT("FoldB")},{TEXT("ShadeC"),TEXT("FoldC")}};const FTransform Away(FQuat::Identity,V::ZeroVector,V::ZeroVector);
    for(int K=0;K<3;++K)for(int Shut0=0;Shut0<2;++Shut0)
    {
        auto* X=Rows.FindRef(Names0[K][Shut0]).Get();if(!X||X->GetInstanceCount()!=Stands[K].Num()||Stands[K].IsEmpty())continue;TArray<FTransform> At;
        for(int I=0;I<Stands[K].Num();++I){const uint32 House=uint32(I*3+K)*7u+90001u;At.Add(int(Furled(Sim,Island,House))==Shut0&&!CarriedIn(Sim,Island,House)?Stands[K][I]:Away);}X->BatchUpdateInstancesTransforms(0,At,true,true);
    }
    if(auto* X=Rows.FindRef(TEXT("Courts")).Get())X->SetVisibility(!Furled(Sim,Island,90000u));   // the net comes down first
}
void UIslandHarbour::Move(AIslandCaptain& Captain,double Time)
{
    if(Island<0)return;
    const Cost::FScope Watch(Cost::Harbour);
    const auto& S=Captain.Game.S;auto& Stage=*Scene();const double Sea=Stage.WaterHeight,Wild=S.Weather==Gale?2.4:1.;
    auto Bob=[&](double Phase){return FMath::Sin(Time*1.02+Phase)*2.4*Wild;};
    Stow(Captain.Game);
    const bool Lamplit=Captain.IsPlaying&&Stage.Nightfall()>.02f;for(const TCHAR* Name:{TEXT("QuayLight"),TEXT("PierLight")})if(auto* X=Parts.FindRef(Name).Get();X&&X->IsVisible()!=Lamplit)X->SetVisibility(Lamplit);
    for(const TCHAR* Name:{TEXT("Pontoon"),TEXT("PierLight")})if(auto* X=Parts.FindRef(Name).Get())X->SetWorldTransform(FTransform(FRotator(0,0,FMath::Sin(Time*.9)*.35*Wild),V(0,0,Sea+4+Bob(0)*.4))*Now.Berth.Frame());
    if(auto* X=Parts.FindRef(TEXT("CraneTop")).Get()){const double Swing=Rough(S)?0:Captain.Subtle?.2:FMath::Sin(Time*.085);X->SetWorldTransform(FTransform(FRotator(0,-Now.Side*24+Swing*46,0),V(-785,Now.Side*330,41+CraneRing))*Now.Quay.Frame());}
    const bool Race0=!Island&&FestivalOn(Captain.Game.S.Day)==CanoeRace;const FCourse Fairway=Approach(Now.Side,Race0?6000:3300);   // further out while the canoes go round the island
    int I=0;                            // red to port, green to starboard for whoever comes in
    for(const TCHAR* Name:{TEXT("ChannelRed"),TEXT("ChannelGreen")}){if(auto* X=Parts.FindRef(Name).Get()){const P Q=Fairway.At+P(Fairway.Way.Y,-Fairway.Way.X)*(I?-430:430);X->SetWorldTransform(FTransform(FRotator(FMath::Sin(Time*.9+I)*4*Wild,0,FMath::Sin(Time*1.1+I*2)*5*Wild),V(Q.X,Q.Y,Sea+Bob(I*2)))*Now.Berth.Frame());}++I;}
    if(auto* X=Rows.FindRef(TEXT("Buoys")).Get();X&&X->GetInstanceCount()==Buoys.Num()&&Buoys.Num()){TArray<FTransform> At;for(const auto& Q:Buoys){FTransform T=Q.At;T.AddToTranslation(V(0,0,Sea+Bob(Q.Phase)));At.Add(T);}X->BatchUpdateInstancesTransforms(0,At,true,true);}
    if(auto* X=Rows.FindRef(TEXT("Rotors")).Get();X&&X->GetInstanceCount()==Rotors.Num()){TArray<FTransform> At;for(int J=0;J<Rotors.Num();++J)At.Add(FTransform(FQuat(FRotator(0,24,0))*FQuat(V::ForwardVector,Time*(J<9?.55+.08*(J%3):1.1+.1*J-.9)*Wild+J),Rotors[J],V(J<9?1.:.42)));X->BatchUpdateInstancesTransforms(0,At,true,true);}
    // Night: the lamps of the harbour, and every light near the water a second time, upside down and torn by the waves.
    const float Night=Captain.IsPlaying?Stage.Nightfall():0.f;const bool On=Night>.02f;
    if(Shimmer->IsVisible()!=On)Shimmer->SetVisibility(On);
    if(!On)return;
    for(int J=0;J<Gleams.Num();++J)Stage.Shine(1400000+J,Gleams[J].At,Gleams[J].Paint,Gleams[J].Power,760,0);
    ShimmerPaint->SetScalarParameterValue(TEXT("Amount"),Night*.85f);
    const uint32 Key=HashCombine(HashCombine(uint32(Stage.Revision*31+Stage.SceneRevision),HarbourKey),uint32(FMath::RoundToInt(Captain.LiveYaw)));if(Key==GleamKey)return;GleamKey=Key;
    TArray<FGleam> All=Gleams;const auto& L=Captain.Game.Here();
    for(const auto& B:L.Places)if(B.Ready()&&B.Online&&Coast(Island,Pt(B.Cell))<3.4)if(const auto* Life=Kit::LifeOf(B)){const FTransform At=LotRoot(Island,B);for(const auto& X:Life->Lamps)All.Add({At.TransformPosition(X.At),X.Paint,float(X.Power)});}
    const V Back=FRotator(0,Captain.LiveYaw,0).Vector()*-1.,Aside(-Back.Y,Back.X,0);TArray<V> Pos,Nrm;TArray<int32> Ind;TArray<FVector2D> Uv,Info;TArray<FColor> Col;
    for(int J=0;J<All.Num();++J)
    {
        const auto& X=All[J];const P Foot(X.At.X/Unit,X.At.Y/Unit),Way0(Back.X,Back.Y);double Start=-1;
        for(double T=0;T<3.2;T+=.1)if(Coast(Island,Foot+Way0*T)<-.06){Start=T;break;}
        if(Start<0)continue;const double Fade=1.-Start/3.2,High=FMath::Clamp(X.At.Z,60.,700.),Long=(260+High*.9)*(.6+.4*Fade),Wide=(26+High*.05)*(.8+.2*X.Power);if(Fade<.08)continue;
        const V O(X.At.X+Back.X*Start*Unit,X.At.Y+Back.Y*Start*Unit,13);FColor K=RGB(X.Paint).ToFColor(false);const double Dim=Fade*FMath::Clamp(double(X.Power),.3,1.2)*.85;K=FColor(uint8(K.R*Dim),uint8(K.G*Dim),uint8(K.B*Dim),255);
        const int A=Pos.Num();constexpr int Rows0=6;for(int R=0;R<=Rows0;++R)for(double E:{-1.,1.}){const double T=double(R)/Rows0;Pos.Add(O+Back*Long*T+Aside*E*Wide*(1+T*.7));Nrm.Add(V::UpVector);Uv.Add(P(T,E));Info.Add(P(Long,J*3.7));Col.Add(K);}
        for(int R=0;R<Rows0;++R){const int Q=A+R*2;Ind.Append({Q,Q+1,Q+3,Q,Q+3,Q+2});}
    }
    const TArray<FVector2D> None;if(Pos.IsEmpty())Shimmer->ClearMeshSection(0);else{Shimmer->CreateMeshSection(0,Pos,Ind,Nrm,Uv,Info,None,None,Col,TArray<FProcMeshTangent>(),false);Shimmer->SetMaterial(0,ShimmerPaint);Shimmer->SetCastShadow(false);}
}
