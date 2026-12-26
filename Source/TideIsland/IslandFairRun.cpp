#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandErrand.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandRiders.h"
#include "IslandRoads.h"
#include "IslandSoundBank.h"
#include "Components/InstancedStaticMeshComponent.h"

// The run around the island, on the very streets the game of the day uses. Groups start one after the other and are on their way all
// day, after dark with lights in their hands. An arch, a mat and a clock where they start and finish, water on the way, arrows at every
// corner, people who shout when somebody comes past, and at the end of the line a bicycle that collects whoever has had enough.
namespace Tide::Clay::Fair
{
// ---------------------------------------------------------------- on the road
void TimingMat(Batch& M,V At,double Yaw,double Wide)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Rubber0(M,ESurf::Asphalt);Soft(M,V(0,0,1.2),{74,Wide,2.6},Ink,FRotator::ZeroRotator,1);}const FSkin Paint0(M,ESurf::Paint);for(double X:{-26.,26.})Soft(M,V(X,0,2.7),{7,Wide-6,.5},Azure,FRotator::ZeroRotator,.2);
    const int N=int(Wide/46);for(int I=0;I<N;++I)Soft(M,V(0,-Wide*.5+(I+.5)*Wide/N,2.8),{26,15,.5},I%2?C(White):C(Yellow),FRotator::ZeroRotator,.2);
    const FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.}){RoundBox(M,V(-26,S*(Wide*.5+24)-13,0),V(26,S*(Wide*.5+24)+13,30),4,2,Yellow,Ink,2);Rod(M,V(0,S*(Wide*.5+8),2),V(0,S*(Wide*.5+14),6),1.4,Ink,4);Rod(M,V(0,S*(Wide*.5+24),30),V(0,S*(Wide*.5+24),92),1.3,Ink,4);}
}
// The same on both sides. The numbers are drawn afresh all the time, see Watch.
void RaceClock(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.}){Rod(M,V(0,S*52,0),V(0,S*52,168),3,Alu,5);Rod(M,V(-34,S*52,2),V(34,S*52,2),2.8,Steel,4);Rod(M,V(-30,S*52,3),V(0,S*52,50),1.8,Steel,4);Rod(M,V(30,S*52,3),V(0,S*52,50),1.8,Steel,4);}}
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-12,-88,ClockUp-34),V(12,88,ClockUp+34),4,2,Yellow,Yellow,2);for(double S:{-1.,1.})Soft(M,V(S*11.4,0,ClockUp),{3,162,54},0x12181d,FRotator::ZeroRotator,1.6);
}
void Watch(Batch& M,V At,double Yaw,double Seconds,C K)
{
    const int T=FMath::Clamp(int(Seconds),0,5999);const FString Text=FString::Printf(TEXT("%d:%02d"),T/60,T%60);for(int E=0;E<2;++E){const FSpot Side0(M,At,Yaw+E*180);Print(M,V(-13.6,0,ClockUp-20),*Text,52,K,ESurf::Glow);}
}
void RoadArrow(Batch& M)                      // a sticker on the asphalt, points to local +X
{
    const FSkin Paint0(M,ESurf::Paint);auto Tri0=[&](P A,P B,P D,C K){const int J=M.Pos.Num();for(const P& Q:{A,B,D})M.Vertex(V(Q.X,Q.Y,1.1),V::UpVector,K);M.TriangleIndex(J,J+1,J+2);};
    auto Quad0=[&](double X0,double X1,double W,C K){Tri0(P(X0,-W),P(X1,-W),P(X1,W),K);Tri0(P(X0,-W),P(X1,W),P(X0,W),K);};Quad0(-52,6,9,White);Tri0(P(2,-30),P(56,0),P(2,30),White);
}
// Three chevrons where the way turns. Way +-1: to the right or to the left of whoever reads it.
void TurnBoard(Batch& M,V At,double Yaw,int Way,C K)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.}){Rod(M,V(0,S*56,4),V(0,S*56,104),2.4,Alu,5);RoundBox(M,V(-20,S*56-9,0),V(20,S*56+9,11),4,2,Ink,Ink,2);}Soft(M,V(-2,0,76),{5,146,52},K,FRotator::ZeroRotator,3);}
    const FSkin Paint0(M,ESurf::Paint);for(int I=0;I<3;++I){const double Y=(I-1)*43.;for(int J=0;J<2;++J){const double Z=J?1:-1;Face(M,V(-5,Y+Way*13,76),V(-5,Y+Way*-3,76),V(-5,Y+Way*-15,76+Z*19),V(-5,Y+Way*1,76+Z*19),White);Face(M,V(-5,Y+Way*1,76+Z*19),V(-5,Y+Way*-15,76+Z*19),V(-5,Y+Way*-3,76),V(-5,Y+Way*13,76),White);}}
}
// A long table full of cups under a parasol, water in stock behind it. The road is at local -X.
void WaterTable(Batch& M,V At,double Yaw,int Seed)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,76),{58,270,5},White,FRotator::ZeroRotator,1.6);const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-28.6,0,42),{2,266,62},0x2f9bff,FRotator::ZeroRotator,.7);for(int I=0;I<9;++I)Soft(M,V(-30,-120+I*30,18+4*(I%2)),{1.2,17,17},White,FRotator(0,0,45),.4);}
    {const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,0.,1.})for(double X:{-22.,22.})Rod(M,V(X,S*122,0),V(X,S*122,74),2,Alu,4);}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<54;++I){if(Noise(I,Seed,3)<.18)continue;const V Q(-20+(I%4)*12.5,-122+I/4*17.4,78.6);Lathe(M,Q,{{3,0,White},{4,10,White},{3.4,9.6,0xbfe3f4},{0,8.6,0xbfe3f4}},6);}}
    for(int I=0;I<3;++I){const FSkin Shell(M,ESurf::Plastic);const V Q(76,-90+I*46,0);RoundBox(M,Q+V(-19,-19,0),Q+V(19,19,34),4,2,I%2?0x2f9bff:0xf7f8f6,White,2);const FSkin Clear(M,ESurf::Glass);Lathe(M,Q+V(0,0,34),{{6,0,0x7ec4ea},{15,8,0x7ec4ea},{15,40,0x9ad4f2},{0,44,0xb7e2f6}},10);}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I)Soft(M,V(74+(I%2)*6,66+(I%2)*34,12+I/2*23),{40,32,22},Shade(0x9ad4f2,.96+.03*I),FRotator(0,I*4.-6,0),2.4);}
    Parasol(M,V(104,8,0),122,236,0x2f9bff,White,0);LitterBin(M,V(-14,182,0),0,Teal);
}
void SpentCups(Batch& M)                      // what lies about behind it: a handful, to be put down many times
{
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<7;++I){const double A=I*2.4,R=14+I*13.;const V Q(FMath::Cos(A)*R,FMath::Sin(A)*R,3.6);const FSpot Lie(M,Q,FRotator(88,I*67.,0));Lathe(M,V(0,0,-5),{{0,0,White},{2.9,0,White},{3.9,10,White},{3.3,9.6,0xdfe9ee},{0,2,0xdfe9ee}},6);}
}
// ---------------------------------------------------------------- where they come back
void MedalRack(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Wood0(M,ESurf::Wood);Soft(M,V(18,0,74),{56,230,6},Decking,FRotator::ZeroRotator,2);for(double S:{-1.,1.})for(double X:{-4.,40.})Rod(M,V(X,S*102,0),V(X,S*102,72),2.8,Shade(Decking,.86),4);}
    {const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.})Rod(M,V(34,S*104,76),V(34,S*104,188),2.4,Alu,5);for(double Z:{186.,140.})Rod(M,V(34,-106,Z),V(34,106,Z),2.2,Alu,5);}
    static constexpr C Ribbon[]={0x12b5a6,0xffc53d,0xff6b5b};for(int R=0;R<2;++R)for(int I=0;I<11;++I){const double Y=-95+I*19,Z=186-R*46.;const C K=Ribbon[(I+R)%3];{const FSkin Cloth0(M,ESurf::Cloth);for(double S:{-1.,1.})Soft(M,V(31.6,Y+S*2.4,Z-13),{1,2.6,26},K,FRotator(0,0,S*9),.3);}const FSkin Metal0(M,ESurf::Metal);const FSpot Disc0(M,V(31.6,Y,Z-30),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,0,0xffc53d},{6.6,0,0xffc53d},{6.6,2,0xffd766},{4.6,2.4,0xffe08a},{0,2.4,0xffe08a}},10);}
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<12;++I)Soft(M,V(8+(I%2)*17,-92+I/2*22,84+(I%3==0?6:0)),{13,17,13},I%4==0?0xffd65a:I%4==1?0xff8a5c:0x9ad27a,FRotator(0,I*29.,0),5);   // oranges, bananas, apples
}
// A medal as tall as a grown-up, on its ribbon. Everybody wants a picture with it.
void BigMedal(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.})Rod(M,V(16,S*150,0),V(16,S*96,330),4,Alu,6);Rod(M,V(16,-100,330),V(16,100,330),4,Alu,6);for(double S:{-1.,1.})Soft(M,V(16,S*150,6),{70,34,12},Ink,FRotator::ZeroRotator,3);}
    {const FSkin Cloth0(M,ESurf::Cloth);for(double S:{-1.,1.}){Face(M,V(0,S*34+(S>0?22:-0.),330),V(0,S*34-(S>0?0:22),330),V(0,S*6-(S>0?6:16),214),V(0,S*6+(S>0?16:6),214),S>0?0x12b5a6:0xff6b5b);Face(M,V(2,S*34-(S>0?0:22),330),V(2,S*34+(S>0?22:-0.),330),V(2,S*6+(S>0?16:6),214),V(2,S*6-(S>0?6:16),214),S>0?0x12b5a6:0xff6b5b);}}
    const FSpot Disc0(M,V(6,0,128),FRotator(90,0,0));{const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,-8,0xe8a92c},{90,-8,0xe8a92c},{97,-3,0xffc53d},{97,5,0xffc53d},{90,10,0xffd766},{80,10,0xffd766},{78,6,0xf2b233},{0,6,0xf2b233}},30);}
    // A runner in relief: one leg back, arms bent, and the waves below.
    const FSkin Shell(M,ESurf::Plastic);auto On=[](double Y,double Z){return V(Z,Y,9.);};M.Oval(On(14,42),V(12,12,6),White,10,5);Worm(M,{{On(9,27),8,White},{On(0,2),9,White}},8,V(1,1,.6));for(const auto& L:{TPair<P,P>(P(24,-8),P(16,-30)),TPair<P,P>(P(-20,-10),P(-40,0))}){Worm(M,{{On(0,2),7,White},{On(L.Key.X,L.Key.Y),6,White},{On(L.Value.X,L.Value.Y),4.6,White}},7,V(1,1,.6));}
    Worm(M,{{On(8,24),5.4,White},{On(27,14),4.6,White},{On(36,28),3.8,White}},7,V(1,1,.6));Worm(M,{{On(7,24),5.4,White},{On(-14,20),4.6,White},{On(-19,4),3.8,White}},7,V(1,1,.6));
    for(int I=0;I<9;++I){auto Z=[](int J){return -50+5*FMath::Sin(J*1.4);};Rod(M,On(-54+I*12,Z(I)),On(-42+I*12,Z(I+1)),4,Azure,5);}
}
// Shelves with a bag for every number.
void BagDrop(Batch& M,V At,double Yaw,int Seed)
{
    const FSpot Spot(M,At,Yaw);Marquee(M,V::ZeroVector,0,V(200,320,214),Teal,White);{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.})for(double X:{8.,58.})Rod(M,V(X,S*140,0),V(X,S*140,178),2.2,Steel,4);for(double Z:{20.,74.,128.})Soft(M,V(33,0,Z),{54,284,4},Steel,FRotator::ZeroRotator,1);}
    const FSkin Cloth0(M,ESurf::Cloth);for(int R=0;R<3;++R)for(int I=0;I<9;++I)if(Noise(I,R,Seed)>.16){const C K=Party[int(Noise(I,R,Seed+3)*5.99)];Soft(M,V(30+6*Noise(I,R,2),-122+I*30.5,20+R*54.+18),{34,24+4*Noise(I,R,5),32},K,FRotator(0,(Noise(I,R,6)-.5)*24,0),7);}
    const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-70,0,78),{42,270,5},White,FRotator::ZeroRotator,1.6);Soft(M,V(-90,0,42),{2.4,266,66},Teal,FRotator::ZeroRotator,.8);const FFace F{V(-92,131,0),V(0,-1,0),V(-1,0,0)};for(int I=0;I<3;++I)SignIcon(M,F,40+I*91,42,.4,40,17,White);
}
void AidTent(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);Marquee(M,V::ZeroVector,0,V(230,310,214),White,0xe8443a);for(int E=0;E<2;++E){const FSpot Name(M,V::ZeroVector,E*180.);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-126,0,236),{7,74,74},White,FRotator::ZeroRotator,3);}const FFace F{V(-129.8,37,199),V(0,-1,0),V(-1,0,0)};SignIcon(M,F,37,37,.3,56,7,0xe8443a);}
    {const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.})for(double X:{-6.,46.})Rod(M,V(X,-62+S*82,0),V(X,-62+S*82,44),2,Alu,4);}{const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(20,-62,48),{64,186,8},0xbfe6da,FRotator::ZeroRotator,3);Soft(M,V(20,-134,55),{44,30,9},White,FRotator::ZeroRotator,4);}
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(30,86,0),V(84,136,76),5,2,White,White,2);{const FFace F{V(29.6,136,0),V(0,-1,0),V(-1,0,0)};SignIcon(M,F,25,40,.4,30,7,0xe8443a);}Soft(M,V(-72,104,38),{38,38,5},Azure,FRotator::ZeroRotator,2);for(int I=0;I<4;++I)Rod(M,V(-72+(I%2?15:-15),104+(I<2?15:-15),0),V(-72+(I%2?12:-12),104+(I<2?12:-12),37),1.6,Alu,4);
}
}

namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EAct;using Folk::EHold;using Folk::FPose;using Folk::FLook;
enum ERunSpot : int {RunLine,RunClock,RunMedal,RunSpots};
static constexpr int RunFrom=8*60,RunUntil=21*60+20,RunDark=18*60+10;
static constexpr int PackSize=7;static constexpr double Before0=9,After0=8;   // seconds they get ready, seconds they walk it off

// Beside the way: S cm from the start, Off cm to the right of its middle.
struct FBeside {V At,Along;double Yaw=0;P Tile;};
static FBeside Beside(const FPlot& Q,const FRoute& R,double S,double Off){FBeside K;V D;const V A=R.At(S,D);K.Along=D;K.At=A+V(-D.Y,D.X,0)*Off;K.Tile=P(K.At.X,K.At.Y)/Unit;K.At.Z=Q.Soil(K.Tile);K.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));return K;}

void PlanRun(FPlot& Q,const FLawn& Green)
{
    const bool Full=Q.Now.Phase==Open,Before=Q.Now.Phase==SetUp;constexpr C Main=0x12b5a6,Warm0=0xffc53d;auto& Day=Q.Fair.Action;Day=FAction();const auto Tiles=Track(Q.G);const auto& L=Q.G.S.Lands[0];
    if(Tiles.Num()>6)
    {
        const int Way=Q.Lay(Tiles,2,false);if(Way>=0)
        {
            const FRoute R=Q.Route(Way);const double Long=R.Long();Day.Way=Way;Day.Spots.Init(V::ZeroVector,RunSpots);
            // Which side of the start has room for people: the one without houses.
            auto Free0=[&](double S,double Side,double From=345,double Wide=60){const auto K=Beside(Q,R,S,Side*From);return Q.Free(K.At,Wide,true,false);};
            auto Fronted=[&](double S,double Side){const auto K=Beside(Q,R,S,Side*300);const auto* B=L.At(Cell(K.Tile));return B&&!IsRoad(B->Kind);};
            // A straight piece of street: the way does not turn within Reach, and no other street joins.
            auto Straight=[&](double S,double Reach){V A,B;R.At(FMath::Clamp(S-Reach,0.,Long),A);R.At(FMath::Clamp(S+Reach,0.,Long),B);if(FVector::DotProduct(A,B)<.99)return false;for(double E:{-Reach,0.,Reach}){const auto K=Beside(Q,R,FMath::Clamp(S+E,0.,Long),0);int N=0;for(const auto& C0:Cardinal){const auto* X=L.At(Cell(K.Tile)+C0);N+=X&&IsRoad(X->Kind);}if(N>2)return false;}return true;};
            const auto Line=Beside(Q,R,0,0);const double Home=Line.Yaw,Side=Free0(60,1)+Free0(-0.,1)+Free0(260,1)>=Free0(60,-1)+Free0(0.,-1)+Free0(260,-1)?1:-1;Day.Side=Side;Day.Spots[RunLine]=Line.At;
            const auto Post=Beside(Q,R,300,Side*236),Clock0=Beside(Q,R,96,Side*236);Day.Spots[RunMedal]=Post.At;Day.Spots[RunClock]=Clock0.At;const V Foot(Line.At.X,Line.At.Y,Clay::Roads::Relief(0).At(P(Line.At.X,Line.At.Y)/Unit));
            // ---- start and finish
            if(Full)
            {
                Q.Add(Foot,[=](Batch& M){Arch(M,Foot,Home,470,300,TEXT("环岛跑"),Main,Warm0);});Q.Add(Line.At,[=](Batch& M){TimingMat(M,Line.At,Home,232);},0);Q.Lamp(Foot-Line.Along*160+V(0,0,240),0xe6fff8,1.2f,760,360);Q.Lamp(Foot+Line.Along*160+V(0,0,240),0xfff0cf,1.1f,720,330);
                Q.Add(Clock0.At,[=](Batch& M){RaceClock(M,Clock0.At,Home);});Q.Add(Post.At,[=](Batch& M){MedalRack(M,Post.At,Home-Side*90+180);});
                auto Staff=[&](EDuty Duty,double S,double Off,double Yaw,int Group){auto& A=Q.Someone(Duty,Beside(Q,R,S,Off).At,Yaw);A.Kind=-4;A.Group=Group;A.From=RunFrom-20;A.Until=RunUntil;};Staff(EDuty::Water,330,Side*176,Home-Side*90,1);Staff(EDuty::Starter,34,-Side*150,Home+180,0);Staff(EDuty::Helper,118,-Side*158,Home+Side*90,0);
            }
            else {Q.Add(Foot,[=](Batch& M){FlatArch(M,Foot+V(0,0,9),Home,430,Main,Warm0);});}
            // Crowd barriers on both sides, flags between them.
            {
                TArray<V> Rails,Flags;for(double E:{-1.,1.})for(int I=-4;I<=4;++I)
                {
                    const double S=I*216.;if(I==0)continue;const double S1=S<0?Long+S:S;V D;R.At(S1,D);if(FVector::DotProduct(D,Line.Along)<.99||(!Full&&(I+int(E)+8)%3))continue;const auto K=Beside(Q,R,S1,E*137);if(Full&&FMath::Abs(I)>1&&Fronted(S1,E))continue;Rails.Add(K.At);if(FMath::Abs(I)%2==0&&!Fronted(S1,E)){const auto K2=Beside(Q,R,S1+108,E*226);Flags.Add(K2.At);}
                }
                for(int I=0;I<Rails.Num();I+=6){TArray<V> Some;for(int J=I;J<FMath::Min(I+6,Rails.Num());++J)Some.Add(Rails[J]);Q.Add(Some[0],[=](Batch& M){for(const V& X:Some)Barrier(M,X,Home+90);},0);}
                if(Full&&Flags.Num())Q.Add(Flags[0],[=](Batch& M){static constexpr C Dye[][2]={{0x12b5a6,0xffc53d},{0xffc53d,0x12b5a6},{0xff6b5b,0xf7f8f6}};for(int I=0;I<Flags.Num();++I)Feather(M,Flags[I],26+(I%2?14:-12),360,Dye[I%3][0],Dye[I%3][1]);});
            }
            // ---- the way: arrows on the asphalt, a board where it turns, a flag for every kilometre
            {
                for(double S=420;S<Long-300;S+=640){V D;const V A=R.At(S,D);V B;R.At(FMath::Min(Long,S+90),B);if(FVector::DotProduct(D,B)<.97)continue;Q.Put(TEXT("RunArrow"),[](Batch& M){RoadArrow(M);},FTransform(D.Rotation(),A+V(-D.Y,D.X,0)*58));}
                struct FTurn1 {V At;double Yaw;int Way;};TArray<FTurn1> Boards;double Last=-900;for(double S=300;S<Long-250&&Boards.Num()<14;S+=60)
                {
                    V A,B;R.At(S-150,A);R.At(S+190,B);const double Bend=FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2(A.Y,A.X)),FMath::RadiansToDegrees(FMath::Atan2(B.Y,B.X)));if(FMath::Abs(Bend)<60||S-Last<520)continue;
                    // On the outside of the corner, looking at whoever comes.
                    const auto K=Beside(Q,R,S-150,0);const V Out=K.At+A*430;const P T=P(Out.X,Out.Y)/Unit;const auto* X=L.At(Cell(T));if(X&&!IsRoad(X->Kind))continue;const V At0(Out.X,Out.Y,Q.Soil(T));if(X&&IsRoad(X->Kind))continue;Boards.Add({At0,K.Yaw,Bend>0?1:-1});Last=S;
                }
                for(const auto& X:Boards)Q.Add(X.At,[X](Batch& M){TurnBoard(M,X.At,X.Yaw,X.Way,0x12b5a6);},0);
                if(Full)for(int K=1;K*10000.<Long-1200&&K<8;++K)for(double Try=0;Try<900;Try+=150){const double S=K*10000.+Try;if(!Straight(S,120)||Fronted(S,-Side))continue;const auto K0=Beside(Q,R,S,-Side*226);const FString No=FString::FromInt(K);Q.Add(K0.At,[=](Batch& M){Feather(M,K0.At,20,400,Warm0,Main,*No);});break;}
            }
            // ---- water. More streets, a second table
            int Tables=0;double Wet0[2]={-1,-1};for(double Share:{.36,.70,.52,.22,.84,.60})for(double Try:{0.,250.,-250.,500.,-500.,750.,-750.})for(double E:{1.,-1.})if(Tables<(Q.Ready[0]?2:1)&&(Tables==0||FMath::Abs(Long*Share+Try-Wet0[0])>2600))
            {
                const double S=FMath::Clamp(Long*Share+Try,900.,Long-900.);if(!Straight(S,300)||Fronted(S-150,E)||Fronted(S+150,E)||!Free0(S,E,330,70)||!Free0(S-140,E,330,40)||!Free0(S+140,E,330,40))continue;
                const auto K=Beside(Q,R,S,E*262);Q.Free(K.At,130,true,true);const double Face0=K.Yaw+E*90;const int Seed=Tables+3;if(Full)Q.Add(K.At,[=](Batch& M){WaterTable(M,K.At,Face0,Seed);});else if(Before)Q.Add(K.At,[=](Batch& M){Folded(M,K.At,Face0+20,4);Crates(M,K.At+V(20,30,0),Face0,5);});else Q.Add(K.At,[=](Batch& M){Bags(M,K.At,4,Seed);});
                for(int I=0;I<11;++I){const auto C0=Beside(Q,R,S+80+I*66,E*(26+Q.Dice.FRandRange(0.f,170.f)));if(Full||(!Before&&I%2))Q.Put(TEXT("SpentCups"),[](Batch& M){SpentCups(M);},FTransform(FRotator(0,I*71.,0),C0.At));}
                if(Full)for(int I=0;I<3;++I){auto& A=Q.Someone(EDuty::Water,Beside(Q,R,S-130+I*125,E*146).At,Face0+180);A.Kind=-4;A.From=RunFrom;A.Until=RunUntil;}Wet0[Tables]=S*E;++Tables;
            }
            Day.Wet[0]=Wet0[0];Day.Wet[1]=Tables>1?Wet0[1]:-1;
            // ---- people beside the road: a crowd at the finish, small groups on the way
            if(Full)
            {
                int Rank=1,Group=0;auto Watch0=[&](double S,double E,int Count,int First)
                {
                    static constexpr EHold Has[]={EHold::Flaglet,EHold::None,EHold::Balloon,EHold::None,EHold::Glowstick,EHold::None};
                    for(int I=0;I<Count;++I){const double S1=S+(I-(Count-1)*.5)*58+Q.Dice.FRandRange(-9.f,9.f);const auto K=Beside(Q,R,S1<0?Long+S1:S1,E*(168+(I%2)*24+(Count>6&&I%3==2?36:0)+Q.Dice.FRandRange(-5.f,5.f)));auto& A=Q.Visitor(EDuty::Tier,K.At,K.Yaw-E*90,First+I*2+Group%3,RunFrom-10+I*6,RunUntil-10);A.Group=100+Group;A.Off=I/8.;A.Thing=Has[(I+Group)%6];}++Group;
                };
                Watch0(-250,Side,8,Rank);Watch0(650,Side,8,2);Watch0(-260,-Side,5,3);Watch0(430,-Side,4,5);
                int Spots0=0;for(int K=1;K<16&&Spots0<8;++K){const double S=Long*K/16.;if(S<1300||S>Long-1300||(Wet0[0]!=-1&&FMath::Abs(FMath::Abs(Wet0[0])-S)<700))continue;const double E=K%2?1:-1;if(!Straight(S,200))continue;Watch0(S,E,3+K%2,3+Spots0*2);++Spots0;}
            }
            // ---- the field. Fast groups and slow ones, families, somebody with a rubber ring for a bet
            if(Full)
            {
                Day.Gap=FMath::Clamp(Long/304./3.4,20.,42.);Day.Packs=FMath::Clamp(FMath::CeilToInt((Long/254.+After0+Before0+2)/Day.Gap),2,5);Day.Long=Day.Gap;
                for(int G=0;G<Day.Packs;++G)for(int I=0;I<PackSize;++I)
                {
                    const bool Quick=G%3==0;auto& A=Q.Someone(EDuty::Runner,Line.At,Home);static constexpr int Who[]={Student,Couple,Tide::Worker,Student,Family,Couple,Blogger};A.Type=G%3==2&&I<3?int(Retired6):G%3==1&&I<3?int(Family):Who[(I+G)%7];A.Seed=G*61+I*17+5;A.Member=A.Type==Family?I%3:I%2;A.Kind=-7;A.Group=G;A.Off=I;
                    A.Pace=(Quick?352:296)+Q.Dice.FRandRange(-22.f,20.f)-(A.Type==Retired6?18:0);A.Side=28+(I%3)*34+Q.Dice.FRandRange(-7.f,7.f);A.Back=I*.22;A.Route=Way;A.From=RunFrom;A.Until=RunUntil;
                }
                for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Pacer,Line.At,Home);A.Group=I;A.Kind=-4;A.Route=Way;A.From=RunFrom;A.Until=RunUntil;Q.Put(FName(TEXT("RunBike"),I+1),[I](Batch& M){Clay::Kit::EBike(M,V::ZeroVector,0,I?0xff8a2a:0x12b5a6);const Clay::Kit::FSkin Metal0(M,Clay::ESurf::Metal);Clay::Kit::Rod(M,V(56,-12,60),V(56,-12,196),1.4,White,4);Clay::Kit::Flap(M,V(56,-12,194),V(98,-12,190),V(98,-12,160),V(56,-12,164),I?Coral:Yellow,.05,.5);},FTransform(FQuat::Identity,Line.At,V::ZeroVector));}
                Q.Fair.Pops.Add(Line.At+V(0,0,300));
            }
            else
            {
                // The evening before they paint arrows and carry rails, the morning after they sweep up cups.
                const auto K=Beside(Q,R,240,Side*300);if(Q.Free(K.At,120,true,true)){const V Pile=K.At;const double A0=K.Yaw;Q.Add(Pile,[=](Batch& M){for(int I=0;I<6;++I)Barrier(M,Pile+FRotator(0,A0+90,0).RotateVector(V(I*13.-34,0,0)),A0+90);});}
                for(int I=0;I<4;++I){auto& A=Q.Someone(I<2&&Before?EDuty::Carry:Before?EDuty::Hammer:EDuty::Sweep,Beside(Q,R,240+I*30,Side*190).At,Home);A.Kind=Before?-2:int(Recycle);A.Group=I;A.From=Before?SetUpFrom:6*60;A.Until=Before?21*60:OverUntil;if(A.Duty==EDuty::Hammer)A.At=Beside(Q,R,60+I*140,58).At;else {const auto To=Beside(Q,R,A.Duty==EDuty::Sweep?900+I*160:560+I*40,A.Duty==EDuty::Sweep?Side*(60-I*30):Side*150);A.Way={A.At,To.At};}}
                const auto Van0=Beside(Q,R,520,Side*330);if(Q.Free(Van0.At,130,true,true)){const V Car=Van0.At;const double A0=Van0.Yaw+8;Q.Add(Car,[=](Batch& M){Clay::Kit::Van(M,Car,A0,0xf7f8f6,0x12b5a6,21);});}
                Q.Lamp(Foot+V(0,0,260),0xfff0d8,1.f,760,360);
            }
        }
    }
    // ---------------------------------------------------------------- the lawn: stretching, bags, first aid
    if(!Green.Wide)return;Q.Frame=Green.Frame();const double X=Green.Deep*250.,Y=Green.Wide*250.,Turn=Green.Yaw();const double Face0=Seen(Turn,20);
    if(!Full){if(Q.Room(X*.2,0,130)){const V T=Q.At(X*.2,0);Q.Add(T,[=](Batch& M){Folded(M,T,Turn+14,7);});}Crew(Q,-X*.2,-Y*.55,Q.At(X*.3,Y*.3),Turn+90,Before);if(!Before)Sweepers(Q,-X*.3,0,Y*1.4,2);return;}
    auto Put0=[&](std::initializer_list<P> Spots,double R,V& Out){for(const P& B:Spots)if(FMath::Abs(B.X)<X&&FMath::Abs(B.Y)<Y&&Q.Room(B.X,B.Y,R)){Out=Q.At(B.X,B.Y);return true;}return false;};V T;
    if(Put0({P(X-150,-Y*.02),P(X-150,Y*.4),P(X-140,-Y*.45)},150,T)){const V S=T;Q.Add(S,[=](Batch& M){BigMedal(M,S,Face0);});Q.Lamp(S+FRotator(0,Face0,0).RotateVector(V(-160,0,240)),0xfff0cf,1.2f,700,330);auto On=[&](double A,double B){V O=S+FRotator(0,Face0,0).RotateVector(V(A,B,0));O.Z=Clay::Roads::Relief(0).At(P(O.X,O.Y)/Unit);return O;};for(int I=0;I<2;++I){auto& A=Q.Visitor(EDuty::Pose,On(-86,-46+I*92),Face0+180,2+I,9*60,21*60+30);A.Type=Couple;A.Seed=71;A.Member=I;}auto& B=Q.Visitor(EDuty::Watch,On(-330,10),Face0,3,9*60,21*60+30);B.Type=Student;B.Seed=19;B.Group=61;Q.Fair.Pops.Add(S+V(0,0,330));}
    if(Q.Ready[1]&&Put0({P(X-150,-Y+190),P(X-150,Y-190),P(0,-Y+190)},165,T)){const V S=T;Q.Add(S,[=](Batch& M){AidTent(M,S,Face0);});Q.Lamp(S+V(0,0,186),0xf2fbff,.9f,560,260);auto& A=Q.Someone(EDuty::Till,S,Face0,V(-30,-6,0),180);A.Kind=int(Clinic);A.From=RunFrom;A.Until=RunUntil;auto& B=Q.Visitor(EDuty::Bench,S+FRotator(0,Face0,0).RotateVector(V(-72,104,0)),Face0+180,7,9*60,21*60);B.High=41;B.Group=88;}
    if(Put0({P(X-140,Y-190),P(X-140,Y*.45),P(40,Y-180)},160,T)){const V S=T;Q.Add(S,[=](Batch& M){BagDrop(M,S,Face0,5);});Q.Lamp(S+V(0,0,186),0xfff0d8,.8f,520,240);auto& A=Q.Someone(EDuty::Till,S,Face0,V(-34,20,0),180);A.Kind=-4;A.From=RunFrom-30;A.Until=RunUntil;for(int I=0;I<2;++I)Q.Visitor(EDuty::Queue,S+FRotator(0,Face0,0).RotateVector(V(-150-I*62,14+I*8,0)),Face0,6+I*5,RunFrom,20*60).Group=91;}
    if(Q.Ready[2])for(const P& B:{P(-X*.05,-Y+90),P(-X*.05,Y-90)})if(Q.Room(B.X,B.Y,100)&&Q.Room(B.X-125,B.Y,50,false,false)){const V A0=Q.At(B.X-58,B.Y),B0=Q.At(B.X+58,B.Y);const double A1=Turn+(B.Y<0?-90:90)+180;Q.Add(A0,[=](Batch& M){Loo(M,A0,A1,0x2f8fd8);Loo(M,B0,A1,0x12b5a6);});auto& A=Q.Visitor(EDuty::Queue,Q.At(B.X-58,B.Y+(B.Y<0?130:-130)),A1,12,RunFrom,21*60);A.Group=90;break;}
    // Everybody does what the one in front does.
    {
        const V Lead=Q.At(-X+150,-Y*.12);if(Q.Room(-X+150,-Y*.12,50)){auto& A=Q.Someone(EDuty::Class,Lead,Turn);A.Kind=-4;A.From=RunFrom-30;A.Until=20*60;A.Group=0;}
        int N=0;for(int R0=0;R0<3;++R0)for(int I=0;I<4;++I){const double A=-X+330+R0*150,B=-Y*.12+(I-1.5)*142+(R0%2)*20;if(FMath::Abs(B)>Y-70||A>X-300||!Q.Room(A,B,58))continue;const V S=Q.At(A,B,1);const C K=Clay::Fair::Party[(N*3+R0)%6];const double W=Turn+Q.Dice.FRandRange(-5.f,5.f);Q.Add(S,[=](Batch& M){const Clay::Kit::FSpot Spot(M,S,W);const Clay::Kit::FSkin Cloth0(M,Clay::ESurf::Cloth);Soft(M,V(0,0,1),{150,62,2.4},K,FRotator::ZeroRotator,1);Clay::Kit::Rod(M,V(74,-29,3),V(74,29,3),2.6,Clay::Shade(K,.86),6);},0);auto& X0=Q.Visitor(EDuty::Class,S+V(0,0,2),Turn+180,1+N*2,RunFrom-20+N*3,20*60+20);X0.Group=1+N;++N;}
    }
    if(Put0({P(-X+140,Y-150),P(-X+140,-Y+150)},140,T))Q.Trade(T,Turn,SellTea,2,6);
}
}

using namespace Tide;
using namespace Tide::Fest;
// ---------------------------------------------------------------- where everybody is
namespace
{
struct FPlace1 {int Does=0;double S=0,Since=0;};                 // 0 not here, 1 gets ready, 2 runs, 3 walks it off
FPlace1 PlaceOf(const Fest::FPart& A,const FAction& X,double Long)
{
    FPlace1 Q;const double Cycle=X.Gap*X.Packs,All=X.Round*X.Gap+X.T-A.Group*X.Gap,T=All-FMath::FloorToDouble(All/Cycle)*Cycle,Line=-(58+int(A.Off)/3*66.);
    if(T>Cycle-Before0){Q.Does=1;Q.Since=T-(Cycle-Before0);Q.S=Long+Line;return Q;}
    const double Gone=Line+A.Pace*FMath::Max(0.,T-.15-A.Back);if(Gone<Long){Q.Does=2;Q.S=Gone;Q.Since=T;return Q;}
    const double Since=(Gone-Long)/A.Pace;if(Since<After0){Q.Does=3;Q.Since=Since;Q.S=Since*96;}return Q;
}
}
void UIslandFair::RunDirect(AIslandCaptain& Captain,double Time)
{
    auto& X=Action;const auto& S=Captain.Game.S;const int M=S.Minute;if(!Routes.IsValidIndex(X.Way)||X.Packs<1){X.On=false;return;}
    // While the boss runs, the field of the game runs with them. The others wait at the side.
    const bool Own=Captain.Page==EPage::Errand&&Captain.Errand.Mode==FErrand::Race&&Captain.Errand.Stage>0;Beats(Time,X.Gap);X.On=M>=RunFrom&&M<RunUntil&&S.Weather!=Gale&&!Own;
    Pack.Reset();if(Own)Pack.Add(WorldAt(0,Captain.Errand.At,60));if(!X.On)return;const auto& R=Routes[X.Way];const double Long=R.Long();
    for(const auto& A:Parts)if(A.Duty==EDuty::Runner){const auto Q=PlaceOf(A,X,Long);if(Q.Does!=2)continue;V D;V At0=R.At(Q.S<0?Long+Q.S:Q.S,D);Pack.Add(At0+V(0,0,90));if(Q.S>Long-60&&Tick(4+int(A.Off))){Sound(int(A.Off)%3==0?Sound::Clips::cheer_0:Sound::Clips::clap_few,X.Spots[RunLine],.20f);if(int(A.Off)==0)Tell(X.Spots[RunLine]+V(0,0,250),NewsPaper);}}
    if(X.T<1.2&&Tick(0)){Sound(Sound::Clips::horn_long,X.Spots[RunLine],.36f,1.75f);Tell(X.Spots[RunLine]+V(0,0,300),NewsPaper);}
}
void UIslandFair::RunLive(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    const auto& X=Action;if(!Near||Now.Phase!=Open||X.Spots.Num()<RunSpots||!Routes.IsValidIndex(X.Way))return;const int M=Captain.Game.S.Minute;if(M<RunFrom-30||M>RunUntil+20)return;V D;Routes[X.Way].At(0,D);
    // The clock counts from the start of the last group. While the boss runs it is theirs.
    const bool Own=Captain.Page==EPage::Errand&&Captain.Errand.Mode==FErrand::Race&&Captain.Errand.Stage>1;Clay::Fair::Watch(Live,X.Spots[RunClock],FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),Own?Captain.Errand.Clock:X.On?X.T:0,X.On&&X.T<3&&FMath::Frac(Time*2)<.5?0xffffff:0xffb43c);
}
bool UIslandFair::RunTurn(AIslandCaptain& Captain,Fest::FPart& A,int I,Fest::FTurn& X,double Time)
{
    auto& Q=X.Q;const auto& Day=Action;const double K=X.L->Tall;const int M=Captain.Game.S.Minute;const bool Dark=M>=RunDark;using namespace Folk;
    auto Closest=[&](const V& From){double Least=1e9;for(const V& B:Pack)Least=FMath::Min(Least,FVector::Dist2D(B,From));return Least;};
    switch(A.Duty)
    {
    case EDuty::Runner:
    {
        const auto& R=Routes[A.Route];const double Long=R.Long();const auto Q0=Day.On?PlaceOf(A,Day,Long):FPlace1();if(!Q0.Does)return false;V D;const double S=Q0.S<0?Long+Q0.S:Q0.S;V At0=R.At(S,D);const V Right0(-D.Y,D.X,0);X.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));double Side0=A.Side;
        if(Q0.Does==1)
        {
            // Behind the line, on the left half: whoever comes home needs the other one.
            Side0=-A.Side-8;X.Whole=Gently(0,.6,Q0.Since);if(Q0.Since<6.2)Limber(Q,int(A.Off)+int(Q0.Since/3.1),Time+A.Off);else {Q=Act(EAct::Idle,Time,I);const double Low=Gently(6.2,7.4,Q0.Since);Q[HipZ]=float(-9*Low);Q[RibPitch]=float(17*Low);FootAt(Q,-1,12*Low,2);FootAt(Q,1,-14*Low,3,6*Low,22*Low);HandAt(Q,-1,FMath::Lerp(V(2,-30,68),V(16,-24,92),Low),12);HandAt(Q,1,FMath::Lerp(V(2,30,68),V(-9,30,80),Low),12);}
        }
        else if(Q0.Does==2)
        {
            Side0=FMath::Lerp(-A.Side-8,A.Side,Gently(0,520,Q0.S));const double Style=FMath::Max(A.Pace/K,A.Type==Retired6?410.:520.);Q=Walk(FMath::Max(0.,Q0.S+200)/K/StrideAt(Style,X.L->Legs).Length+A.Off*.37,Style,A.Member==2?.6:.3);Q[RibPitch]+=3;Q[HeadPitch]-=3;
            for(double Wet:Day.Wet)if(Wet!=-1)
            {
                // Past the table: over to its side, a hand out, two gulps, away with it.
                const double At1=FMath::Abs(Wet),E=Wet>0?1:-1,L0=S-At1;if(L0<-620||L0>760)continue;const double Over0=Gently(-600,-220,L0)*(1-Gently(150,740,L0));Side0=FMath::Lerp(Side0,E*(84-FMath::Fmod(A.Off,2.)*22),Over0);const int H=E>0?1:-1;const double Out0=Gently(-230,-60,L0)*(1-Gently(60,130,L0)),Has=L0>-20&&L0<520?1:0,Sip=Has*Gently(150,230,L0)*(1-Gently(400,470,L0));
                if(Out0>.01)HandAt(Q,H,FMath::Lerp(V(6,H*31,82),V(20,H*56,112),Out0),14);if(Has>0){HandAt(Q,H,FMath::Lerp(V(20,H*20,98),V(24,H*8,137),Sip),20);(H>0?Q.Right:Q.Left)=H>0?EHold::Cup:EHold::None;Q[HeadPitch]-=float(12*Sip);}
            }
            const double Left=Long-S;if(Q0.S>0&&Left<430){const double Up=Gently(430,180,Left);const double Beat=FMath::Sin(Time*9+I);for(int H:{-1,1})HandAt(Q,H,FMath::Lerp(V(8,H*28,92),V(6,H*31,148+5*Beat),Up),20);Q[Mirth]=1;Q[EyesHappy]=float(Up);Q[Talking]=float(.7*Up);}
            else if(Q0.S>1600)Q[Talking]=float(.25+.15*FMath::Sin(Time*4+I));
        }
        else
        {
            // Home. Slower, hands on the hips, a medal round the neck, and off to the side.
            const double Off=Gently(1.1,4.2,Q0.Since);Side0=FMath::Lerp(A.Side,Day.Side*172,Off);const double Pace=FMath::Lerp(210.,96.,Gently(0,1.2,Q0.Since))/K;Q=Walk(Q0.S/K/StrideAt(96/K,X.L->Legs).Length+A.Off*.2,Pace);X.Whole=1-Gently(After0-.9,After0-.1,Q0.Since);X.Own=*X.L;if(Q0.Since>2.6){X.Own.Over=EOver::Lanyard;X.Own[ESlot::Trim]=0xffc53d;}X.L=&X.Own;Q[Mirth]=1;
            if(int(A.Off)%3==0)for(int H:{-1,1})HandAt(Q,H,V(6,H*31,146+4*FMath::Sin(Time*8)),22);else if(int(A.Off)%3==1){for(int H:{-1,1})HandAt(Q,H,V(4,H*25,83),42);Q[RibPitch]+=6;}
        }
        X.Feet=At0+Right0*Side0;{const P T=P(X.Feet.X,X.Feet.Y)/Unit;X.Feet.Z=Soil(T);}
        if(Dark&&Q.Right==EHold::None){Q.Right=EHold::Glowstick;const V Hand0=X.Feet+FRotator(0,X.Yaw,0).RotateVector(V(18,30,96)*K);Sticks.Add({Hand0,V(.2,0,1).GetSafeNormal(),X.L->Ink[ESlot::Thing],X.Feet.Z});}
        break;
    }
    case EDuty::Pacer:
    {
        // One in front of the first group, one behind the last.
        const auto& R=Routes[A.Route];const double Long=R.Long(),Cycle=Day.Gap*Day.Packs;const int G=A.Group?Day.Packs-1:0;const double All=Day.Round*Day.Gap+Day.T-G*Day.Gap,T=All-FMath::FloorToDouble(All/Cycle)*Cycle;double S=A.Group?-520+FMath::Max(0.,T-1)*252:240+T*350;
        auto* Bike=Rows.FindRef(FName(TEXT("RunBike"),A.Group+1)).Get();auto Lay=[&](const FTransform& B){if(Bike&&Bike->GetInstanceCount())Bike->UpdateInstanceTransform(0,B,true,true,true);};if(!Day.On||S<20||S>Long-60){Lay(FTransform(FQuat::Identity,Day.Spots[RunLine],V::ZeroVector));return false;}
        V D;V At0=R.At(S,D);At0+=V(-D.Y,D.X,0)*(A.Group?62:48);const double Yaw0=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),Lean=2.2*FMath::Sin(Time*2.6+A.Group);const FTransform Craft(FRotator(0,Yaw0+180,Lean),At0);Lay(Craft);
        X.Own=*X.L;X.Own.Hat=EHat::Helmet;X.L=&X.Own;Q=Act(EAct::Sit,Time,I);Perch(Q,*X.L,62,EAct::Sit);const double Turn0=S/34.;for(int H:{-1,1}){const double A1=Turn0+(H>0?PI:0);Q.J[H<0?FootLX:FootRX]+=float(10*FMath::Cos(A1));Q.J[H<0?FootLZ:FootRZ]=float(9+9*FMath::Sin(A1));}
        Q[HipPitch]+=5;Q[RibPitch]+=9;Clay::Fleet::Hands(Q,*X.L,V(50,-19,68),V(50,19,68));if(A.Group==0&&FMath::Frac(Time/7.)<.3){Q[HeadYaw]=54;Q[RibYaw]=14;}X.Root=FTransform(FRotator(0,180,0),V(24,0,14))*Craft;X.Root.SetScale3D(V(1));X.Lies=true;X.Feet=At0;break;
    }
    case EDuty::Water:
    {
        // A cup in every hand that can reach the road. Between two groups they fill up again. Group 1 hands out medals.
        const double Far0=Closest(A.At),Reach=1-Gently(300,620,Far0);const FPose Fills=Act(FMath::Frac(Time/9.+I*.3)<.6?EAct::Stack:EAct::Clap,Time,I);Q=Fills;if(Reach>.01){FPose Out0=Act(EAct::Idle,Time,I);HandAt(Out0,1,V(38+4*FMath::Sin(Time*5+I),14,112),8);PalmAt(Out0,1,96,0);Out0[RibPitch]=9;Out0[HipX]=5;Out0[Mirth]=1;Out0[Talking]=float(.4+.4*FMath::Sin(Time*8+I));Q.Blend(Out0,float(Reach));if(A.Group!=1&&Reach>.4)Q.Right=EHold::Cup;if(Reach>.4)Q.Left=EHold::None;}
        if(Reach<.3&&A.Group!=1)X.Yaw+=180*(1-Reach/.3)*(FMath::Frac(Time/9.+I*.3)<.6?1:0);break;
    }
    case EDuty::Starter:
    {
        const double T=Day.On?(Day.T>Day.Gap-2.6?Day.T-Day.Gap:Day.T):99,Lift=Gently(-2.6,-1.9,T)*(1-Gently(1.6,2.4,T));Q=Act(Lift>.02?EAct::Idle:EAct::Clap,Time,I);if(Lift>.02){const V Hand0=FMath::Lerp(V(6,33,76),V(9,24,196),Lift)*K;Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(4,-31,72),V(10,-15,150),Lift)*K,Hand0);Q[HeadPitch]=float(-8*Lift);Prop(PropHorn,X.Feet+FRotator(0,X.Yaw,0).RotateVector(Hand0+V(2,0,9)),FRotator(0,X.Yaw,0),1.25);}break;
    }
    case EDuty::Class:
    {
        // The same movement for all of them, a beat late for some.
        const double Late=A.Group?.12+.35*Luck(I,3):0,T=Time-Late;Limber(Q,int(T/8.6)*2+1,T);if(A.Group>0&&A.Group%5==0)Q[RibRoll]*=-1;Q[Mirth]=.9f;break;
    }
    default:return false;
    }
    return true;
}
// Whoever stands at the road does not look at one point: they look at whoever comes past, and shout when they are there.
FAction UIslandFair::RunWatch(const FVector& From)const
{
    FAction X=Action;double Least=1e9;for(const V& B:Pack)if(const double D=FVector::Dist2D(B,From);D<Least){Least=D;X.Eye=B;}X.On=Pack.Num()>0&&Least<1500;X.Cheer=1-Gently(330,760,Least);X.Gasp=X.Hush=0;X.Ola=-9;return X;
}
