#include "IslandSights.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFestival.h"
#include "IslandFx.h"
#include "IslandLines.h"
#include "IslandRiders.h"
#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandTraffic.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Whales. In the dry months a pod stays off the island: a back that rolls through the surface, a breath that stands in the air, a tail that goes
// under, and now and then somebody who has to jump. Where they are follows from the clock alone, so nothing has to be remembered. They swim
// only where no ship lies and none passes.
namespace Tide::Sight
{
using namespace Clay;using namespace Clay::Kit;using Fest::FRoute;
static constexpr C Back0=0x36597a,Back1=0x456f93,Belly0=0xf0f6f5,Groove=0xbfd3db;
static double Ease(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
static double Bump(double X){return FMath::Abs(X)<1?.5+.5*FMath::Cos(X*PI):0;}

// ---------------------------------------------------------------- one whale, along any spine. Spine 0 is the nose, the last one the root of the tail
struct FShape {double T,R,Wide,Low;};    // share of the length, radius, width and depth of the belly in radii
static constexpr FShape Shapes[]={{0,.026,1.1,.8},{.014,.062,1.1,.8},{.05,.092,1.08,.95},{.10,.108,1.04,1.1},{.17,.130,1.02,1.16},{.25,.142,1,1.18},{.34,.143,1,1.14},{.43,.134,1,1.08},{.52,.119,.98,1.02},{.61,.099,.95,1},{.70,.077,.90,1},{.78,.057,.84,1},{.86,.040,.78,1},{.93,.029,.74,1},{1,.022,.8,1}};
constexpr int Rings=UE_ARRAY_COUNT(Shapes);
// A flat, tapering limb. Each knot: middle, half its breadth as a vector, half its thickness.
struct FFin {V At,Broad;double Thick;C K;};
static void Fin(Batch& M,TArrayView<const FFin> Raw,const C& Under)
{
    // Round lines between the knots.
    TArray<FFin,TInlineAllocator<16>> Q;const int Knots=Raw.Num();for(int I=0;I<Knots;++I){Q.Add(Raw[I]);if(I+1==Knots)break;const auto &A=Raw[FMath::Max(0,I-1)],&B=Raw[I],&D=Raw[I+1],&E=Raw[FMath::Min(Knots-1,I+2)];FFin F;F.At=(B.At+D.At)*.5625-(A.At+E.At)*.0625;F.Broad=(B.Broad+D.Broad)*.5625-(A.Broad+E.Broad)*.0625;F.Thick=(B.Thick+D.Thick)*.5;F.K=B.K;Q.Add(F);}
    constexpr int N=8;const int S=M.Pos.Num(),L=Q.Num();
    for(int I=0;I<L;++I)
    {
        const V Along=(Q[FMath::Min(L-1,I+1)].At-Q[FMath::Max(0,I-1)].At).GetSafeNormal(),Wide=Q[I].Broad.GetSafeNormal(),Up=V::CrossProduct(Along,Wide).GetSafeNormal();const double B=Q[I].Broad.Size();
        for(int J=0;J<N;++J){const double A=J*2*PI/N,X=FMath::Cos(A),Z=FMath::Sin(A);M.Vertex(Q[I].At+Wide*X*B+Up*Z*Q[I].Thick,(Wide*X*Q[I].Thick+Up*Z*B).GetSafeNormal(),Z<-.3?Under:Q[I].K);}
    }
    for(int I=0;I+1<L;++I)for(int J=0;J<N;++J){const int A=S+I*N+J,B=S+I*N+(J+1)%N;M.TriangleIndex(A,B+N,B);M.TriangleIndex(A,A+N,B+N);}
}
// Flap: flippers from lying at the side (0) to stretched out (1). Flukes: how far the tail is bent, radians.
void Whale(Batch& M,TArrayView<const FSpine> Q,double Long,double Flap,double Flukes,double Look=0)
{
    check(Q.Num()==Rings);const FSkin Wet(M,ESurf::Plastic);constexpr int N=16;const int S=M.Pos.Num();
    for(int I=0;I<Rings;++I)
    {
        const auto& X=Shapes[I];const V Side=V::CrossProduct(Q[I].Up,Q[I].Fore).GetSafeNormal();const double R=X.R*Long;
        for(int J=0;J<N;++J)
        {
            // Dark above, pale below, the line between them climbs towards the mouth. The throat has folds.
            const double A=J*2*PI/N,Y=FMath::Cos(A),Z=FMath::Sin(A);const V Out=Side*Y*X.Wide+Q[I].Up*Z*(Z<0?X.Low:1);const double Line=I<2?.30:X.T<.42?-.18-.10*X.T:X.T<.74?-.50:-1.2;
            const bool Light0=Z<Line;const C K=Light0?(X.T<.46&&X.T>.03&&J%2?Groove:Belly0):Z>.72?Back1:Back0;M.Vertex(Q[I].At+Out*R,(Side*Y/X.Wide+Q[I].Up*Z).GetSafeNormal(),K);
        }
    }
    for(int I=0;I+1<Rings;++I)for(int J=0;J<N;++J){const int A=S+I*N+J,B=S+I*N+(J+1)%N;M.TriangleIndex(A,B+N,B);M.TriangleIndex(A,A+N,B+N);}
    auto On=[&](double T,double Y,double Z){int I=0;while(I<Rings-2&&Shapes[I+1].T<T)++I;const double W=FMath::Clamp((T-Shapes[I].T)/(Shapes[I+1].T-Shapes[I].T),0.,1.);const V Side=V::CrossProduct(Q[I].Up,Q[I].Fore).GetSafeNormal();return FMath::Lerp(Q[I].At,Q[I+1].At,W)+(Side*Y+Q[I].Up*Z)*FMath::Lerp(Shapes[I].R,Shapes[I+1].R,W)*Long;};
    auto Dir=[&](int I){return Q[I].Fore;};auto Across=[&](int I){return V::CrossProduct(Q[I].Up,Q[I].Fore).GetSafeNormal();};
    // A small fin far back, knuckles behind it, bumps on the head.
    {const V F=Dir(8),U=Q[8].Up;const FFin D[]={{On(.60,0,.86),F*Long*.052,Long*.022,Back1},{On(.62,0,.98)+U*Long*.026,F*Long*.033,Long*.014,Back1},{On(.655,0,1.0)+U*Long*.046,F*Long*.012,Long*.006,Back1}};Fin(M,MakeArrayView(D),Back1);}
    for(int I=0;I<3;++I)Ball(M,On(.70+I*.05,0,.94),V(Long*.012),Back0,6,4);for(double E:{-1.,1.})for(int I=0;I<4;++I)Ball(M,On(.035+I*.03,E*(.62+I*.02),.72),V(Long*.0085),Back1,6,4);for(int I=0;I<3;++I)Ball(M,On(.03+I*.035,0,.98),V(Long*.0085),Back1,6,4);
    for(double E:{-1.,1.})
    {
        // Eye, mouth, and the long flippers a humpback has, white below.
        const V Eye=On(.135,E*.985,-.02);Ball(M,Eye,V(Long*.017),0xffffff,8,5);Ball(M,Eye+(On(.10,E*1.06,.02)-Eye).GetSafeNormal()*Long*.009,V(Long*.0125),Ink,7,4);
        {const V A=On(.014,E*.5,-.25),B=On(.055,E*1.05,-.30),D=On(.115,E*1.04,-.26);Pipe(M,{A,B,D},Long*.0042,0x24415c,4);}
        const V F=Dir(5),U=Q[5].Up,W=Across(5)*E,Root=On(.255,E*.93,-.42),Swing=FMath::Lerp((W*.42-F*.86-U*.30).GetSafeNormal(),(W*.93-F*.18-U*(.32-.5*Look)).GetSafeNormal(),Flap),Broad=V::CrossProduct(Swing,V::CrossProduct(F,Swing)).GetSafeNormal();
        const FFin Arm[]={{Root,Broad*Long*.034,Long*.016,Back0},{Root+Swing*Long*.07,Broad*Long*.040,Long*.013,Back0},{Root+Swing*Long*.15-F*Long*.012,Broad*Long*.034,Long*.010,Back1},{Root+Swing*Long*.225-F*Long*.034,Broad*Long*.022,Long*.007,Back1},{Root+Swing*Long*.268-F*Long*.055,Broad*Long*.004,Long*.002,Belly0}};Fin(M,MakeArrayView(Arm),Belly0);
        // Half of the tail.
        const V Tail=Q.Last().At,Ta=Q.Last().Fore,Tu=Q.Last().Up,Tw=Across(Rings-1)*E;const V Bent=(-Ta*FMath::Cos(Flukes)+Tu*FMath::Sin(Flukes)).GetSafeNormal();
        const FFin Half[]={{Tail+Ta*Long*.012,Bent*Long*.030,Long*.016,Back0},{Tail+Tw*Long*.045+Bent*Long*.010,Bent*Long*.047,Long*.013,Back0},{Tail+Tw*Long*.098+Bent*Long*.018,Bent*Long*.046,Long*.010,Back1},{Tail+Tw*Long*.152+Bent*Long*.046,Bent*Long*.031,Long*.006,Back1},{Tail+Tw*Long*.182+Bent*Long*.082,Bent*Long*.004,Long*.002,Back1}};Fin(M,MakeArrayView(Half),0xdde8ea);
    }
}
// An inflatable with a frame at the back and three rows to sit astride, six visitors and whoever steers.
static const Fleet::FRide Places[]={{V(-86,0,30),180,Folk::EAct::Idle,0,V(-26,14,84)},{V(2,-27,30),168,Folk::EAct::Sit,30},{V(2,27,30),192,Folk::EAct::Sit,30},{V(66,-27,30),164,Folk::EAct::Sit,30},{V(66,27,30),196,Folk::EAct::Sit,30},{V(130,-27,30),160,Folk::EAct::Sit,30},{V(130,27,30),200,Folk::EAct::Sit,30}};
static void WatchBoat(Batch& M)
{
    {const FSkin Rubber0(M,ESurf::Plastic);for(double E:{-1.,1.}){Worm(M,Curve({{V(-262,0,60),20,0xff8a35},{V(-236,E*34,50),25,0xff8a35},{V(-176,E*70,40),27,0xff8a35},{V(-60,E*82,34),27,0xff8a35},{V(120,E*82,34),27,0xff8a35},{V(206,E*80,36),25,0xff8a35},{V(238,E*78,38),4,White}},3),12);for(double X:{-120.,-10.,100.})Rod(M,V(X-13,E*82,34),V(X+13,E*82,34),28,White,12);Cord(M,V(-150,E*108,46),V(180,E*110,46),7,1.4,White,7);}}
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,6),{420,120,40},White,FRotator::ZeroRotator,16);Soft(M,V(-176,0,26),{120,74,22},White,FRotator::ZeroRotator,10);}
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(10,0,27),{390,118,6},Decking,FRotator::ZeroRotator,2);}
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-124,0,62),{34,56,66},White,FRotator(-8,0,0),7);Soft(M,V(-120,0,96),{26,50,6},Ink,FRotator(-18,0,0),2);for(double Y:{-27.,27.})for(double X:{2.,66.,130.}){Soft(M,V(X,Y,42),{52,20,24},White,FRotator::ZeroRotator,6);Soft(M,V(X,Y,57),{54,24,8},Teal,FRotator::ZeroRotator,4);Soft(M,V(X+27,Y,70),{5,20,24},Teal,FRotator(8,0,0),2.4);}for(double E:{-1.,1.}){Soft(M,V(232,E*24,62),{34,24,46},Ink,FRotator::ZeroRotator,7);Soft(M,V(234,E*24,88),{40,28,10},Shade(Ink,1.4),FRotator::ZeroRotator,5);Soft(M,V(252,E*24,18),{16,10,60},Ink,FRotator::ZeroRotator,4);}}
    {const FSkin Clear(M,ESurf::Glass);Soft(M,V(-140,0,112),{4,60,34},Pane,FRotator(-24,0,0),2);}
    {const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.}){Pipe(M,{V(180,E*62,40),V(190,E*62,150),V(196,E*50,176),V(196,0,180)},3.4,Alu,7);Rod(M,V(188,E*62,110),V(224,E*40,60),2.4,Alu,5);}Rod(M,V(196,0,180),V(196,0,262),1.8,White,5);const FSpot Wheel0(M,V(-104,0,88),FRotator(-62,0,0));for(int I=0;I<10;++I){const double A=I*PI/5,B=A+PI/5;Rod(M,V(0,FMath::Cos(A)*14,FMath::Sin(A)*14),V(0,FMath::Cos(B)*14,FMath::Sin(B)*14),1.8,Ink,5);}}
    {const FSkin Cloth0(M,ESurf::Cloth);Flap(M,V(197,0,258),V(252,4,254),V(252,4,218),V(197,0,220),Azure,.05,.6);}{const FSkin Shine(M,ESurf::Glow);Ball(M,V(196,0,184),V(5),0xfff2c8,7,5);}
}

// ---------------------------------------------------------------- their water
bool WhaleWater(TArrayView<const V> Lie,TArrayView<const V> Ways,P Near,FRoute& Out)
{
    // Rings around the island, further and further out. On each the best piece no ship comes near to.
    Out=FRoute();const P Mid(8,0);constexpr int N=180;double Best=-1e9;
    for(double Off:{7.2,8.6,10.2,12.,14.})
    {
        double R[N];for(int I=0;I<N;++I){const P D(FMath::Cos(I*2*PI/N),FMath::Sin(I*2*PI/N));double Q=34;while(Q>8&&Coast(0,Mid+D*Q)<-Off)Q-=.25;R[I]=Q;}
        TArray<V> Ring;for(int I=0;I<N;++I){double Sum=0,All=0,Most=0;for(int J=-8;J<=8;++J){const double W=1+FMath::Cos(J*PI/9);Sum+=W*R[(I+J+N)%N];All+=W;Most=FMath::Max(Most,FMath::Abs(J)<3?R[(I+J+N)%N]:0.);}const P Q=Mid+P(FMath::Cos(I*2*PI/N),FMath::Sin(I*2*PI/N))*FMath::Lerp(Sum/All,Most,.5);Ring.Add(V(Q.X*Unit,Q.Y*Unit,0));}
        bool Free[N];for(int I=0;I<N;++I){Free[I]=true;for(const auto& X:Lie)if(FMath::Square(X.X-Ring[I].X)+FMath::Square(X.Y-Ring[I].Y)<FMath::Square(X.Z+900))Free[I]=false;for(const auto& X:Ways)if(FMath::Square(X.X-Ring[I].X)+FMath::Square(X.Y-Ring[I].Y)<FMath::Square(X.Z+900))Free[I]=false;}
        // Every piece long enough for one round, in steps of four degrees.
        for(int A=0;A<N;A+=2)
        {
            double Long=0;int B=A;while(Free[B%N]&&B-A<N&&Long<7600){Long+=V::Dist2D(Ring[B%N],Ring[(B+1)%N]);++B;}if(Long<5600)continue;
            // Better if the usual camera sees it over the beach and not over the roofs, and if it is where the people live.
            const V Q=Ring[((A+B)/2)%N];const P Here(Q.X/Unit,Q.Y/Unit);const double Score=FMath::Min(Long,7600.)/2600-FMath::Max(0.,Off-8)*.32-.05*P::Distance(Here,Near);if(Score<=Best)continue;
            Best=Score;Out=FRoute();double S=0;for(int I=A;I<=B;++I){if(I>A)S+=V::Dist2D(Ring[I%N],Ring[(I-1)%N]);Out.Way.Add(Ring[I%N]);Out.Far.Add(S);}
        }
    }
    return Out.Way.Num()>1;
}
}

using namespace Tide;
using namespace Tide::Sight;
using Fx::FMote;
ACoastalScene* UIslandSights::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandSights* UIslandSights::Of(ACoastalScene& S){if(!S.Sights)S.Sights=NewObject<UIslandSights>(&S);return S.Sights;}
void UIslandSights::Sound(int Clip,const FVector& At,float Gain,float Pitch,float Delay){if(auto* Ear=UIslandSound::Live())Ear->ShootAt(Clip,At,Gain,Pitch*Ear->Vary(.05f),Delay,Tide::Sound::EBus::Air);}
void UIslandSights::Chart(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;const auto& L=G.S.Lands[0];auto* Stage=Scene();TArray<V> Lie,Ways;if(Stage->Traffic)Stage->Traffic->Tracks(Lie,Ways);if(Stage->Lines)Stage->Lines->Tracks(Lie,Ways);for(const auto& B:L.Places)ForCells(B,[&](FIntPoint T){if(Coast(0,Pt(T))<.4)Lie.Add(V(T.X*Unit,T.Y*Unit,430));});
    uint32 Code=HashCombine(uint32(G.S.Day),uint32(Captain.Epoch));for(const auto& X:Lie)Code=HashCombine(Code,uint32(int(X.X)*31+int(X.Y)));for(const auto& X:Ways)Code=HashCombine(Code,uint32(int(X.X)*17+int(X.Y)));
    P Town(0,0);int N=0;const FTIPlace* Office=nullptr;for(const auto& B:L.Places)if(!IsRoad(B.Kind)){Town+=Pt(B.Cell);++N;if(B.Ready()&&(B.Kind==DiveShop||(B.Kind==Station&&!Office)))Office=&B;}if(N)Town/=N;
    Code=HashCombine(Code,Office?uint32(Office->Id+1):0u);if(Code==Charted)return;Charted=Code;Pod.Reset();Trip=FRoute();
    if(!WhaleWater(Lie,Ways,Town,Lane))return;
    // Two or three big ones and a calf beside its mother.
    const int Day0=G.S.Day,Big=2+int(Noise(Day0,3,801)*2);
    for(int I=0;I<Big;++I){FWhale W;W.Long=760+Noise(Day0,I,802)*130;W.Lag=I*(2.1+Noise(Day0,I,803));W.Side=I==0?-160:I==1?330:820;W.Bow=-I*330.;W.Rolls=2;W.Dive=3150;Pod.Add(W);}
    {FWhale W=Pod[0];W.Long=390;W.Calf=true;W.Side=Pod[0].Side-290;W.Lag=Pod[0].Lag+.7;W.Bow=-150;W.Rolls=5;W.Dive=3560;Pod.Add(W);}
    if(!Office)return;
    // The boat goes along the coast from the office and stops well short of them. If a ship's way lies between, they board nearer to the whales.
    FRoute Coast0;const V Mid=Lane.Way[Lane.Way.Num()/2];const P MidT(Mid.X/Unit,Mid.Y/Unit),In=(P(8,0)-MidT).GetSafeNormal();if(!Fest::CanoeCourse(MidT,Lie,.55,Coast0))return;
    const int M=Coast0.Way.Num()-1;auto At=[&](int I){return Coast0.Way[((I%M)+M)%M];};int Home=0;for(int I=0;I<M;++I)if(V::Dist2D(At(I),V(Pt(Office->Cell).X*Unit,Pt(Office->Cell).Y*Unit,0))<V::Dist2D(At(Home),V(Pt(Office->Cell).X*Unit,Pt(Office->Cell).Y*Unit,0)))Home=I;
    TArray<V> Way;double Least=1e9;for(int Dir:{-1,1})
    {
        TArray<V> Try;double Long=0;for(int I=Home;;I+=Dir){Try.Add(At(I));if(Try.Num()>1)Long+=V::Dist2D(Try.Last(),Try[Try.Num()-2]);if(((I%M)+M)%M==0||Try.Num()>M)break;for(const auto& X:Ways)if(V::Dist2D(X,At(I))<X.Z+160)Long+=9000;}
        if(Long<Least){Least=Long;Way=MoveTemp(Try);}
    }
    if(Least>30000){Way.Reset();for(int I=-14;I<=0;++I)Way.Add(At(I));}
    const V Post=Mid+V(In.X,In.Y,0)*1650,From=Way.Last(),Turn=Way.Num()>1?(From-Way[Way.Num()-2]).GetSafeNormal2D():V(In.X,In.Y,0);for(int I=1;I<=10;++I){const double T=I/10.;const V A=From+Turn*500;Way.Add(FMath::Lerp(FMath::Lerp(From,A,T),FMath::Lerp(A,Post,T),T));}
    double S=0;for(int I=0;I<Way.Num();++I){Way[I].Z=0;if(I)S+=V::Dist2D(Way[I],Way[I-1]);Trip.Way.Add(Way[I]);Trip.Far.Add(S);}
}
// White water: soft balls that fall back, drops, and foam that spreads where it happened.
void UIslandSights::Burst(const FVector& At,const FVector& Way,double Size,bool Fell)
{
    auto* Fx0=Scene()->Fx.Get();if(!Fx0)return;const double Big=FMath::Max(.6,FMath::Min(1.4,Fx0->Zoom()));const int Balls=int((Fell?46:9)*Size),Drops=int((Fell?60:10)*Size);const V Side(-Way.Y,Way.X,0);
    for(int I=0;I<Balls;++I){const double A=FMath::FRand()*2*PI,R=FMath::Sqrt(FMath::FRand());const V Off=(Way*FMath::Cos(A)*(Fell?330:120)+Side*FMath::Sin(A)*(Fell?150:80))*R*Size;FMote M;M.Look=float(Fx::Puff+Fx::Loose);M.Life=float((Fell?.9:.55)+FMath::FRand()*.6);M.Tint=M.Tint2=float(0xf6fdff);const V Out=Off.GetSafeNormal()*(Fell?190:70);M.Speed=FVector3f(Out+V(0,0,(Fell?430:170)*(1.15-R*.7)*(.7+FMath::FRand()*.5)*FMath::Sqrt(Size)));M.Weight=Fell?640:460;M.Drag=.7f;M.From=float((Fell?26:14)*Size*Big);M.To=float((Fell?96:46)*Size*Big);M.Power=.85f;Fx0->Throw(M,At+Off,FMath::FRand()*(Fell?.16:.06));}
    for(int I=0;I<Drops;++I){const double A=FMath::FRand()*2*PI;const V Off=(Way*FMath::Cos(A)*(Fell?260:80)+Side*FMath::Sin(A)*(Fell?120:50))*Size;FMote M;M.Look=float(Fx::Drop+Fx::Along);M.Life=float((Fell?1.1:.6)+FMath::FRand()*.4);M.Tint=M.Tint2=float(0xe9fbff);M.Speed=FVector3f(Off.GetSafeNormal()*(60+FMath::FRand()*260)+V(0,0,(Fell?620:280)*(.6+FMath::FRand()*.6)));M.Weight=980;M.From=M.To=float((Fell?9:6)*Big);M.Aspect=1.4f;Fx0->Throw(M,At+Off,FMath::FRand()*.12);}
    // A patch of small foam, not one big ring.
    for(int I=0;I<(Fell?44:5);++I){const double A=FMath::FRand()*2*PI,R=FMath::Sqrt(FMath::FRand());FMote M;M.Look=float(Fx::Puff+Fx::Flat);M.Life=float((Fell?1.8:1.)+FMath::FRand()*2.2);M.Tint=M.Tint2=float(0xe9fbff);M.From=float((Fell?66:26)*Size*(.5+FMath::FRand()*.7));M.To=float((Fell?30:12)*Size);M.Power=float(Fell?.72:.5);M.Speed=FVector3f((Way*FMath::Cos(A)+Side*FMath::Sin(A))*(Fell?46:12)*R);Fx0->Throw(M,V(At.X,At.Y,Scene()->WaterHeight+3+(I&3))+(Way*FMath::Cos(A)*(Fell?380:70)+Side*FMath::Sin(A)*(Fell?230:60))*R*Size,FMath::FRand()*(Fell?.3:.1));}
}
void UIslandSights::Whales(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    Time+=Shift;
    const auto& S=Captain.Game.S;auto* Fx0=Scene()->Fx.Get();const double Water=Scene()->WaterHeight;const int M=S.Minute;if(Lane.Way.Num()<2||!Fx0||S.Weather==Gale||M<6*60||M>=20*60)return;
    const int Round=FMath::FloorToInt(Time/WhaleRound);const double T0=Time-Round*WhaleRound,Long=Lane.Long();const bool Forth=((Round&1)!=0);const double Room=FMath::Max(0.,Long-4700),Start=Forth?Room*Noise(Round,7,811):Long-Room*Noise(Round,8,811);
    auto On=[&](double U,double Side){V Way;const double Q=Forth?Start+U:Start-U;const V At=Lane.At(FMath::Clamp(Q,0.,Long),Way);if(!Forth)Way=-Way;const V Over=Q<0||Q>Long?Way*(Forth?Q-FMath::Clamp(Q,0.,Long):FMath::Clamp(Q,0.,Long)-Q):V::ZeroVector;return At+Over+V(Way.Y,-Way.X,0)*Side*(Forth?1:-1);};
    const V Eye=On(2300,0);if(!Fx0->Seen(V(Eye.X,Eye.Y,Water),1.9)&&!Fx0->Seen(On(600,0),1.3)&&!Fx0->Seen(On(4200,0),1.3))return;
    Live.Set(V::ZeroVector);FSpine Q[Rings];
    for(int W=0;W<Pod.Num();++W)
    {
        const auto& A=Pod[W];const double T=T0-A.Lag;if(T<0||T>WhaleRound-7)continue;const double L=A.Long,U=T*WhalePace,R=.143*L,Deep=-R*1.35-120,Top=-R*.34,Wide=A.Calf?330:560,Gap=(A.Dive-Wide-60)/A.Rolls;
        // The water has a height for every point of the way: up for each breath, over the hump at the last one and down.
        auto Path=[&](double X){double Z=Deep-FMath::Max(0.,Wide*.9-X)*.25;for(int I=0;I<A.Rolls;++I)Z=FMath::Max(Z,FMath::Lerp(Deep,Top,Bump((X-Wide-I*Gap)/Wide)));const double D=X-A.Dive;const double Last=(A.Calf?0:1)*R*.30;if(D<0)Z=FMath::Max(Z,FMath::Lerp(Deep,Top+Last,Bump(D/(Wide*1.1))));else Z=Top+Last-(A.Calf?.0013:.00135)*D*D+(D>560?(A.Calf?.0013:.00135)*FMath::Square(D-560):0.);return Z;};
        const double Late=U-A.Dive-L,Lift=A.Calf?0:L*.27*Bump(Late/(L*.62));double High=-1e9;
        for(int I=0;I<Rings;++I){const double Tt=Shapes[I].T,X=U-Tt*L;V At=On(X+A.Bow,A.Side);At.Z=Water+Path(X)+Lift*FMath::Pow(Ease(.50,1.,Tt),1.35);Q[I].At=At;High=FMath::Max(High,At.Z+Shapes[I].R*L-Water);}
        for(int I=0;I<Rings;++I){Q[I].Fore=(Q[FMath::Max(0,I-1)].At-Q[FMath::Min(Rings-1,I+1)].At).GetSafeNormal();const V Side=V::CrossProduct(V::UpVector,Q[I].Fore).GetSafeNormal();Q[I].Up=V::CrossProduct(Q[I].Fore,Side).GetSafeNormal();}
        if(High>-6&&Fx0->Seen(Q[6].At,1.35))Whale(Live,MakeArrayView(Q),L,.12,Lift>4?-.25+.7*FMath::Clamp(Late/(L*.5),-1.,1.):.12*FMath::Sin(T*3));
        // Its breath, when the top of the head comes through. And a little white where the back cuts the surface.
        const double Nose=U-.15*L;for(int I=0;I<=A.Rolls;++I){const double Where=I<A.Rolls?Wide+I*Gap:A.Dive;const int Key=Round*16+I+1;if(Nose>Where-Wide*.42&&Nose<Where&&Told[W]!=Key)
        {
            Told[W]=Key;const V Hole=Q[3].At+Q[3].Up*Shapes[3].R*L,Way=Q[3].Fore;const double Big=L/820;
            for(int J=0;J<(A.Calf?10:26);++J){FMote X;X.Look=float((J%3?Fx::Steam:Fx::Puff)+Fx::Loose);X.Life=float(.95+FMath::FRand()*.95);X.Tint=X.Tint2=float(0xffffff);X.Speed=FVector3f(Way*(26+FMath::FRand()*60)+V(FMath::FRandRange(-34.,34.),FMath::FRandRange(-34.,34.),(470+FMath::FRand()*330)*FMath::Sqrt(Big)));X.Drag=2.1f;X.Weight=34;X.Wind=.5f;X.From=float(12*Big);X.To=float((52+FMath::FRand()*60)*Big);X.Power=float(J%3?.82:.6);Fx0->Throw(X,V(Hole.X,Hole.Y,FMath::Max(Hole.Z,Water+8)),J*.018);}
            Sound(Sound::Clips::hiss,Hole,A.Calf?.045f:.085f,A.Calf?1.5f:.85f);Burst(V(Q[1].At.X,Q[1].At.Y,Water),V(Way.X,Way.Y,0).GetSafeNormal(),A.Calf?.5:.9,false);
        }}
        if(Time-Foamed[W]>.34&&High>12)
        {
            Foamed[W]=Time;int A0=-1,A1=-1;for(int I=0;I<Rings;++I)if(Q[I].At.Z+Shapes[I].R*L*.8>Water){if(A0<0)A0=I;A1=I;}
            if(A0>=0)for(double E:{-1.,1.}){const int I=A0;const V Side=V::CrossProduct(Q[I].Up,Q[I].Fore).GetSafeNormal();for(int J=0;J<2;++J){FMote X;X.Look=float(Fx::Puff+Fx::Loose);X.Life=float(.5+FMath::FRand()*.4);X.Tint=X.Tint2=float(0xf6fdff);X.From=float(9*L/820);X.To=float((22+FMath::FRand()*16)*L/820);X.Power=.7f;X.Weight=200;X.Speed=FVector3f(Side*E*(40+FMath::FRand()*50)+V(0,0,60));Fx0->Throw(X,V(Q[I].At.X,Q[I].At.Y,Water+4)+Side*E*Shapes[I].R*L*.8-Q[I].Fore*FMath::FRand()*60,FMath::FRand()*.2);}}
        }
        // Where the tail went under, the water stays smooth and round for a moment.
        if(!A.Calf&&Late>L*.40&&Late<L*.40+400&&Told[W]!=Round*16+15){Told[W]=Round*16+15;const V At(Q[Rings-1].At.X,Q[Rings-1].At.Y,Water);Burst(At,Q[6].Fore.GetSafeNormal2D(),.8,false);Sound(Sound::Clips::plop_0,At,.16f,.6f);}
    }
    // Under water the last third of a round, and then sometimes one of them comes straight up.
    const bool Leap=Leaps>=0?Leaps>0&&Round%FMath::Max(1,int(Leaps))==0:Noise(Round,S.Day,812)<.42;const double B=T0-(WhaleRound-9.5);if(!Leap||B<0||B>4.6)return;
    const int Who=Pod.Num()>3&&Noise(Round,S.Day,813)<.3?Pod.Num()-1:int(Noise(Round,S.Day,814)*(Pod.Num()-1));const double L=Pod[Who].Long,Fly=2.75*FMath::Sqrt(L/820),X=FMath::Min(1.45,B/Fly);
    // The middle of the body flies like a stone, the nose goes over, it turns on its back and lands beside itself.
    const double Up0=.42*L,Dig=-.62*L,Z=X<1?Dig+(Up0-Dig)*4*X*(1-X):Dig,Steep=FMath::DegreesToRadians(FMath::Lerp(74.,8.,Ease(.34,.92,X))),Twist=FMath::DegreesToRadians(150*Ease(.16,.86,X)),Hit=.885;V Way=(On(2600,0)-On(2400,0)).GetSafeNormal2D();
    const V Side(-Way.Y,Way.X,0);V At=On(2500,-120)+Way*(L*.42*X);double Sunk=0;if(X>Hit)Sunk=FMath::Square(X-Hit)*L*2.1;const double Low=X>Hit?FMath::Max(Z,-.12*L):Z;At.Z=Water+Low-Sunk;
    for(int I=0;I<Rings;++I)
    {
        const double D=(.45-Shapes[I].T)*L,Bend=.55*(1-Ease(.5,.95,X))*D/L;const double A=Steep+Bend;const V Fore=(Way*FMath::Cos(A)+V::UpVector*FMath::Sin(A)).GetSafeNormal(),Up=V::CrossProduct(Fore,-Side).GetSafeNormal()*-1;
        const V Mean=(Way*FMath::Cos(Steep+Bend*.5)+V::UpVector*FMath::Sin(Steep+Bend*.5)).GetSafeNormal();Q[I].At=At+Mean*D;Q[I].Fore=Fore;const V U=Up.Z<0&&FMath::Abs(Up.Z)>.01?-Up:Up;Q[I].Up=(U*FMath::Cos(Twist)+V::CrossProduct(Fore,U)*FMath::Sin(Twist)).GetSafeNormal();
    }
    if(X<1.4)Whale(Live,MakeArrayView(Q),L,Ease(.1,.45,X),.3*FMath::Sin(B*7),1);
    const int Key=Round*4+1;const V Spot(At.X,At.Y,Water);
    if(X>.12&&Told[6]!=Key){Told[6]=Key;Burst(Spot-Way*L*.1,Way,L/820*.62,true);Sound(Sound::Clips::splash_0,Spot,.22f,.7f);}
    if(X>Hit&&Told[7]!=Key){Told[7]=Key;Burst(Spot+Way*L*.12,Way,L/820*1.25,true);Sound(Sound::Clips::splash_big,Spot,L>600?.5f:.3f,L>600?.86f:1.15f);}
    if(X>.12&&X<Hit&&Time-Foamed[7]>.05){Foamed[7]=Time;for(int J=0;J<2;++J){const int I=2+int(FMath::FRand()*9);if(Q[I].At.Z<Water+30)continue;FMote D;D.Look=float(Fx::Drop+Fx::Along);D.Life=.9f;D.Tint=D.Tint2=float(0xe9fbff);D.Speed=FVector3f(Way*60+V(FMath::FRandRange(-60.,60.),FMath::FRandRange(-60.,60.),60));D.Weight=900;D.From=D.To=8;D.Aspect=1.4f;Fx0->Throw(D,Q[I].At);}}   // it drips
}
void UIslandSights::Guests(AIslandCaptain& Captain,double Time)
{
    const auto& S=Captain.Game.S;const double M=S.Minute+Captain.ClockDelta;Sails=Trip.Way.Num()>1&&WhaleSeason(S.Day)&&S.Local==0;const bool Rough0=S.Weather==Gale;
    if(!Sails){if(Tender&&Tender->IsVisible())Tender->SetVisibility(false);if(Scene()->Traffic)Scene()->Traffic->Still(TEXT("WatchBoat"));return;}
    if(!Tender)
    {
        Clay::Batch Mesh;WatchBoat(Mesh);Mesh.Occlude(.5,-1.e5);Tender=NewObject<UStaticMeshComponent>(Scene());Tender->SetMobility(EComponentMobility::Movable);Tender->SetupAttachment(Scene()->GetRootComponent());Tender->SetCollisionEnabled(ECollisionEnabled::NoCollision);Tender->SetCanEverAffectNavigation(false);Tender->SetGenerateOverlapEvents(false);Tender->SetStaticMesh(Clay::MakeStaticMesh(this,Mesh,Scene()->Base));Tender->RegisterComponent();
    }
    const double Out=Rough0?0:Ease(8*60+50,10*60+20,M)*(1-Ease(16*60+20,17*60+50,M)),Long=Trip.Long();V Way,None;V At=Trip.At(Long*Out,None);const double A=FMath::Min(Long,Long*Out+170),B=FMath::Max(0.,Long*Out-170);Way=(Trip.At(A,None)-Trip.At(B,None)).GetSafeNormal2D();if(M>13*60)Way=-Way;
    // Out there it lies across and drifts, and turns slowly towards them.
    const double Rest=Ease(.985,1.,Out)+(1-Ease(0.,.004,Out));if(Out>.98){const V Mid=Lane.Way[Lane.Way.Num()/2],To=(Mid-At).GetSafeNormal2D();const double Turn=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X))+58+14*FMath::Sin(Time*.05);const V Lies=FRotator(0,Turn,0).Vector();At+=V(-To.Y,To.X,0)*FMath::Sin(Time*.021)*210*Ease(.985,1.,Out);Way=FMath::Lerp(Way,Lies,Ease(.985,1.,Out)).GetSafeNormal2D();}
    const double Water=Scene()->WaterHeight;const V Was=Boat.GetLocation();const FQuat Goal=FRotationMatrix::MakeFromXZ(-(Way+V(0,0,(1-Rest)*.055+.02*FMath::Sin(Time*1.1))).GetSafeNormal(),(V::UpVector+V(-Way.Y,Way.X,0)*.03*FMath::Sin(Time*.83)).GetSafeNormal()).ToQuat();
    const double Dt=Asked>=0?FMath::Clamp(Time-Asked,0.,.1):0;const FQuat Turned=V::Dist2D(Was,At)>800||Dt<=0?Goal:FQuat::Slerp(Boat.GetRotation(),Goal,FMath::Min(1.,Dt*2.4));Boat=FTransform(Turned,V(At.X,At.Y,Water+FMath::Sin(Time*1.02+2)*2.2));
    Tender->SetWorldTransform(Boat);if(!Tender->IsVisible())Tender->SetVisibility(true);const double Speed=Dt>1e-4?V::Dist2D(Was,At)/Dt:0;if(auto* Wake=Scene()->Traffic.Get())Wake->Trail(TEXT("WatchBoat"),Boat,190,74,Rest>.5||Speed>4000?0:FMath::Min(430.,Speed*.5),Time);Asked=Time;
    if(FVector::Dist2D(At,Captain.LookAt)>Captain.LensReach*1.1||M<8*60+20||M>18*60+10||Rough0)return;
    // Whoever sits there looks to the side where something happens.
    const double T0=FMath::Fmod(Time,WhaleRound);const bool There=Out>.985,Up=There&&T0<24;
    static const Folk::EAct Glad[]={Folk::EAct::Photo,Folk::EAct::Point,Folk::EAct::Cheer,Folk::EAct::Photo,Folk::EAct::Clap,Folk::EAct::Point};static constexpr int Kinds[]={Angler,Couple,Couple,Family,Blogger,Student,Family};
    for(int I=0;I<UE_ARRAY_COUNT(Places);++I)
    {
        auto L=Clay::Fleet::Cast(Kinds[I],S.Day*7+I*13+5,I);L.Bag=Folk::EBag::None;L.Over=Folk::EOver::Vest;L[Folk::Trim]=I?0xffc53d:0xff6a3d;L.Stoop=0;auto How=Places[I];
        if(!I||!There){Clay::Fleet::Ride(Scene()->Crowd,980+I,L,Boat,How,Time);continue;}
        const V Seat=Boat.TransformPosition(How.Seat);const V Mid=Lane.Way[Lane.Way.Num()/2];const double Face=FMath::RadiansToDegrees(FMath::Atan2(Mid.Y-Seat.Y,Mid.X-Seat.X)),Own=Boat.Rotator().Yaw+How.Yaw,Bend=FMath::Clamp(FMath::FindDeltaAngleDegrees(Own,Face),-82.,82.);
        auto Pose=Folk::Act(Up?Fest::Pick({Glad[I%6],Glad[(I+2)%6],Folk::EAct::LookAround},I*5+3,Time,5.5):Fest::Pick({Folk::EAct::Chat,Folk::EAct::LookAround,Folk::EAct::Listen,Folk::EAct::Sip},I*3+1,Time,7),Time,I);Folk::Perch(Pose,L,How.High,Folk::EAct::Sit);Pose[Folk::RibYaw]=float(FMath::Clamp(Bend*.42,-32.,32.));Pose[Folk::HeadYaw]=float(FMath::Clamp(Bend*.5,-44.,44.));if(Up)Pose[Folk::Mirth]=1;
        Scene()->Crowd->Show(UIslandCrowd::Extra(41,I),L,Pose,FTransform(FQuat(V::UpVector,FMath::DegreesToRadians(How.Yaw))*FQuat::Identity,How.Seat)*Boat);
    }
}
void UIslandSights::Move(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    const double Began=FPlatformTime::Seconds();const auto& S=Captain.Game.S;
    if(S.Local==0&&WhaleSeason(S.Day)&&!S.Lands.IsEmpty())
    {
        if(Day!=S.Day||FMath::Abs(Time-Took0)>3){Day=S.Day;Took0=Time;Chart(Captain);}
        Whales(Captain,Live,Time);
    }
    const double Dt=FMath::Clamp(Time-Last,0.,.1);Last=Time;Air.Pos.Reset();Air.Nrm.Reset();Air.Ind.Reset();Air.UV.Reset();Air.Col.Reset();Air.Tangents.Reset();Air.RawUV=Air.Deform=true;if(Captain.Lens){Sight=Captain.Lens->GetForwardVector();Beside=V::CrossProduct(V::UpVector,Sight).GetSafeNormal();Above=V::CrossProduct(Sight,Beside).GetSafeNormal();}
    Live.Set(V::ZeroVector);if(!S.Lands.IsEmpty())Match(Captain,Live,Time,Dt);DrawAir();
    Took+=((FPlatformTime::Seconds()-Began)*1000.*.5-Took)*.05;
}
void UIslandSights::Cast(AIslandCaptain& Captain,double Time)
{
    const double Began=FPlatformTime::Seconds();if(Captain.Game.S.Lands.IsEmpty())return;Guests(Captain,Time);{const double Dt=FMath::Clamp(Time-Drawn,0.,.05);Drawn=Time;Players(Captain,Time,Dt);}Acting+=((FPlatformTime::Seconds()-Began)*1000.-Acting)*.05;
}
void UIslandSights::Report()const{UE_LOG(LogTideIsland,Display,TEXT("SIGHTS COST %.3f ms per frame scenery, %.3f people. Whales %d, lane %.0f m from (%.1f,%.1f) to (%.1f,%.1f), boat %.0f m. Seats %.3f, flags %.3f, lamps %.3f"),Took,Acting,Pod.Num(),Lane.Long()/100,Lane.Way.Num()?Lane.Way[0].X/Unit:0.,Lane.Way.Num()?Lane.Way[0].Y/Unit:0.,Lane.Way.Num()?Lane.Way.Last().X/Unit:0.,Lane.Way.Num()?Lane.Way.Last().Y/Unit:0.,Trip.Long()/100,Parts[0],Parts[1],Parts[2]);}
#if TIDE_TOOLS
static FAutoConsoleCommandWithWorld GSightCost(TEXT("Tide.SightCost"),TEXT("What whales and the match cost, into the log."),FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Sights)It->Sights->Report();}));
static FAutoConsoleCommandWithWorldAndArgs GRound(TEXT("Tide.WhaleRound"),TEXT("Winds their clock to so many seconds into a round of forty."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Sights&&Args.Num())It->Sights->Shift=WhaleRound*3+FCString::Atod(*Args[0])-FMath::Fmod(It->WorldTime,WhaleRound*2)+(Args.Num()>1?WhaleRound:0);}));
static FAutoConsoleCommandWithWorldAndArgs GLeaps(TEXT("Tide.WhaleLeaps"),TEXT("One of the whales jumps in every Nth round. -1: as it comes."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Sights)It->Sights->Leaps=Args.Num()?FCString::Atod(*Args[0]):-1;}));
#endif
