#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandLines.h"
#include "IslandRiders.h"
#include "IslandSoundBank.h"
#include "IslandTraffic.h"
#include "Components/InstancedStaticMeshComponent.h"

// The turn of the year. A stage on floats off the beach, on it a clock with four leaning sides that shows the time, and from half past eight on how
// long it still takes: twenty, nineteen, one every three minutes, nothing left at half past nine. Around it swim things that shine, and from
// the sand people send small lights out to sea, one for whatever they want from next year. The rockets follow the same clock, see IslandFxShops.cpp.
namespace Tide::Clay::Fair
{
constexpr double CubeUp=306,CubeHigh=250,CubeLow=216,CubeTop=88,CubeBack=-70;       // cm: foot and height of the clock, half its width below and above, how far it stands behind the middle of the boards
void YearTower(Batch& M,double Yaw,double Share)
{
    // Four trusses, the clock, a star on top. The sides lean back, because most people see it from above. Yaw: the way one of them looks, against the boards.
    const FSpot Mid(M,V(CubeBack,0,0),Yaw+180);for(double X:{-1.,1.})for(double Y:{-1.,1.})Truss(M,V(X*112,Y*112,Fest::StageUp-6),V(X*112,Y*112,Share<.5?210:CubeUp+6),24);if(Share<.5)return;
    for(int I=0;I<4;++I){const double A=I*PI*.5;const V D(FMath::Cos(A),FMath::Sin(A),0),S(-D.Y,D.X,0);Truss(M,D*112+S*100+V(0,0,CubeUp-10),D*112-S*100+V(0,0,CubeUp-10),20);}
    constexpr double Z0=CubeUp,Z1=CubeUp+CubeHigh;auto At=[&](int I,double T){const double A=(I+.5)*PI*.5,H=FMath::Lerp(CubeLow,CubeTop,T)*UE_SQRT_2;return V(FMath::Cos(A)*H,FMath::Sin(A)*H,FMath::Lerp(Z0,Z1,T));};
    {
        const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I){const V A=At(I,0),B=At(I+1,0),D=At(I+1,1),E=At(I,1);Face(M,A,B,D,E,0x16213c);Face(M,E,D,B,A,0x16213c);Rod(M,A,B,9,0xffc53d,8);Rod(M,E,D,7,0xffc53d,8);Rod(M,A,E,7,0xffc53d,8);Ball(M,A,V(11),0xffc53d,8,6);Ball(M,E,V(9),0xffc53d,8,6);}
        Soft(M,V(0,0,Z0-4),{CubeLow*2-6,CubeLow*2-6,10},0x101a30,FRotator::ZeroRotator,2);Soft(M,V(0,0,Z1+2),{CubeTop*2-6,CubeTop*2-6,10},0x101a30,FRotator::ZeroRotator,2);Lathe(M,V(0,0,Z1+4),{{40,0,0xffc53d},{34,12,0xffc53d},{10,16,White},{7,40,White}},12);
    }
    if(Share<1)return;const FSkin Shine(M,ESurf::Glow);for(int I=0;I<4;++I)for(double T:{.055,.945}){const int N=T<.5?11:5;for(int J=0;J<N;++J){const V Q=FMath::Lerp(At(I,T),At(I+1,T),(J+.5)/N);Ball(M,Q+V(Q.X,Q.Y,0).GetSafeNormal()*3,V(5.6),J%2?C(0xffe7b0):C(0xffffff),7,5);}}
    {const FSpot Up(M,V(0,0,Z1+112),FRotator(-34,0,0));GiantStar(M,V::ZeroVector,1.9,0,0xffc53d);}
}
void YearStage(Batch& M,double W,double D)
{
    // Steps of light along the edge, two rows of small lamps, speakers.
    {const FSkin Shine(M,ESurf::Glow);static constexpr C Run[]={0xffc53d,0xff8fb8,0x6fd3ff,0xfff3d6};for(int I=0;I<16;++I)Soft(M,V(D+1,-W+22+I*(2*W-44)/15.,Fest::StageUp-18),{5,24,16},Run[I%4],FRotator::ZeroRotator,3);for(double E:{-1.,1.})for(int I=0;I<10;++I)Soft(M,V(-D+22+I*(2*D-44)/9.,E*(W+1),Fest::StageUp-18),{24,5,16},Run[(I+1)%4],FRotator::ZeroRotator,3);}
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})for(int I=0;I<3;++I){Soft(M,V(D-46,E*(W-44),Fest::StageUp+32+I*62),{54,62,58},Ink,FRotator(0,E*10,0),6);const FSpot Front(M,V(D-46,E*(W-44),Fest::StageUp+32+I*62),FRotator(0,E*10,0));Lathe(M,V(27.5,0,0),{{0,0,0x3a4650}},8);Ball(M,V(26,0,0),V(4,20,20),0x3a4650,12,7);}
}
void YearFloat(Batch& M,int Kind)
{
    // A round raft with a string of bulbs, and somebody large on it.
    const FSkin Shell(M,ESurf::Plastic);static constexpr C Rim[]={0x3d5be0,0xffffff,0x12b5a6,0xff8fb8,0xffc53d};Lathe(M,V::ZeroVector,{{0,-20,White},{150,-20,White},{168,-4,Rim[Kind%5]},{168,18,Rim[Kind%5]},{152,30,White},{0,32,White}},22);
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<18;++I)Ball(M,Rad(I*PI/9,160,31),V(8),I%2?C(0xffe7b0):C(0xffffff),7,5);}
    switch(Kind%5)
    {
    case 0:GiantWhale(M,V(0,0,34),1.55,0,0x4f8fe8);break;
    case 1:{const FSpot Up(M,V(0,0,186),FRotator(-34,0,0));GiantStar(M,V::ZeroVector,2.6,0,0xffc53d);}{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(0,0,30),V(0,0,120),7,White,8);}break;
    case 2:GiantFish(M,V(0,0,170),2.3,0,0xff8a5c,0xffe2b0);{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(0,0,30),V(0,0,130),7,White,8);}break;
    case 3:GiantCrab(M,V(0,0,36),2.2,0,0xff6b5b);break;
    default:
    {
        // A palm with coloured nuts, the only fir tree there is.
        TArray<V,TInlineAllocator<8>> Stem;for(int I=0;I<=6;++I)Stem.Add(V(0,FMath::Sin(I*.4)*26-10,30+I*52));{const FSkin Wood0(M,ESurf::Glow);Pipe(M,Stem,13,0xd9a066,8);}const V Top=Stem.Last();const FSkin Shine(M,ESurf::Glow);
        for(int I=0;I<9;++I){const double A=I*2*PI/9;Worm(M,Curve({{Top,8,0x35b56a},{Top+Rad(A,64,34),15,0x35b56a},{Top+Rad(A,122,2),12,0x5fd08a},{Top+Rad(A,150,-52),.4,0x9be8a8}},2),7,V(1,1,.45));}static constexpr C Nuts[]={0xffc53d,0xff6b5b,0x6fd3ff,0xff8fb8,0xffffff};for(int I=0;I<5;++I)Ball(M,Top+Rad(I*1.26,24,-16),V(13),Nuts[I],9,6);break;
    }
    }
}
void SeaLamp(Batch& M,C K)
{
    // A folded paper cup on a slice of cork.
    {const FSkin Wood0(M,ESurf::Wood);Lathe(M,V::ZeroVector,{{0,-5,0xc99a5f},{19,-5,0xc99a5f},{20,1,0xd9ab6e},{0,2,0xd9ab6e}},10);}const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{0,2,K},{12,2,K},{17,15,K},{16,31,Mix(K,0xffffff,.45)},{13,31,Mix(K,0xffffff,.7)},{0,20,0xfffbe8}},8);
}
}

namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EAct;using Folk::EHold;using Folk::FPose;using Folk::FLook;
enum EYearSpot : int {YearGate,YearBoard,YearFeet,YearSand,YearSpots};
constexpr int Midnight=21*60+30,CountFrom=20*60+30,Slots=5;constexpr double Step=3,Round0=15.5;    // minutes for one number; Slots lights of each sender are out there, one more every Round0 seconds
constexpr C Lights0[]={0xffd08a,0xffa978,0xa8dcff,0xffb5cf};
static double Ease(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
void YearLook(FPart& A)
{
    static constexpr C Dye[]={0xffc53d,0xff6b8a,0x3fc6ff,0xff8a4c,0x9b7bff,0x35cf9a};auto& L=A.Look;const int I=A.Kind-100;L=Clay::Fleet::Cast(I?Student:Couple,I*53+17,I&1);L.Bag=Folk::EBag::None;L.Stoop=0;L.Hat=Folk::EHat::None;L.Over=Folk::EOver::None;L.Tall=1;
    if(!I){L.Top=Folk::ETop::Jacket;L[Folk::Top]=0x2b3f9e;L[Folk::Trim]=0xffd36a;L.Low=Folk::ELow::Trousers;L[Folk::Low]=0x1d2a5e;return;}L.Top=Folk::ETop::Tank;L[Folk::Top]=Dye[I%6];L[Folk::Trim]=0xffffff;L.Low=Folk::ELow::Shorts;L[Folk::Low]=0xfaf6ea;L.Shoe=Folk::EShoe::Sneaker;L[Folk::Shoe]=0xffffff;
}
void PlanYear(FPlot& Q,const FSea& Sea)
{
    const bool Full=Q.Now.Phase==Open,Before=Q.Now.Phase==SetUp;const double Turn=Sea.Shore.Yaw;Q.Frame=Sea.Shore.Frame();auto& Fair=Q.Fair;auto& Day=Fair.Action;Day=FAction();Day.Side=1;Day.Spots.Init(V::ZeroVector,YearSpots);constexpr double W=330,D=226;
    const V Deck=Sea.Stage(P(0,.12),-StageUp);auto On=[=](Batch& M){M.Set(V::ZeroVector,Turn);};auto OnDeck=[=](double X,double Y,double Z){return Deck+FRotator(0,Turn,0).RotateVector(V(X,Y,Z));};
    // One side looks at the usual camera, whichever way the beach lies. It has four, so that the sand always sees one as well.
    const double Cube=FMath::FindDeltaAngleDegrees(Turn,206.);Day.Gap=Turn+Cube;Day.Spots[YearBoard]=OnDeck(CubeBack,0,CubeUp+CubeHigh*.5);Day.Spots[YearFeet]=OnDeck(130,0,StageUp);Day.Spots[YearSand]=Q.At(240,0);Day.Spots[YearGate]=Q.At(900,0);
    Q.Add(Deck,[=](Batch& M){On(M);StageFloor(M,W,D,StageUp);});Q.Add(Deck,[=](Batch& M){On(M);YearTower(M,Cube,Full?1.:Before?.4:.8);});
    const V A0=OnDeck(D-4,W-80,StageUp-8),B0=Q.At(34,W-80,14);Q.Add(A0,[=](Batch& M){Gangway(M,A0,B0,110);});Q.Used.Add({Q.Tile(60,W-80),.24});
    if(!Full)
    {
        Crew(Q,560,-420,OnDeck(120,-60,StageUp),Turn+180,Before,{B0+V(0,0,6),A0+V(0,0,6)});if(Q.Room(330,260,100)){const V S=Q.At(330,260);Q.Add(S,[=](Batch& M){for(int I=0;I<4;++I)Truss(M,S+V(0,I*36-54,16),S+V(280,I*36-54+I*4,16),24);});}
        if(!Before){Sweepers(Q,230,0,900,3);if(Q.Room(420,90,60)){const V S=Q.At(420,90);Q.Add(S,[=](Batch& M){Bags(M,S,6,4);});}}return;
    }
    Q.Add(Deck,[=](Batch& M){On(M);YearStage(M,W,D);});
    // ---- what swims around it
    {
        static constexpr double Lies[][2]={{-620,650},{-640,-660},{-420,1080},{-440,-1090},{-1500,420}};static constexpr C Glow0[]={0x7fb4ff,0xffd98a,0xffb08a,0xff9a8a,0xa8f0b8};TArray<V> Lie,Ways;auto* Scene=CastChecked<ACoastalScene>(Fair.GetOuter());if(Scene->Traffic)Scene->Traffic->Tracks(Lie,Ways);if(Scene->Lines)Scene->Lines->Tracks(Lie,Ways);Lie.Append(Ways);
        for(int I=0;I<5;++I)for(double More:{0.,-260.,-520.}){const P T=Q.Tile(Lies[I][0]+More+Q.Edge(Lies[I][1]),Lies[I][1]);if(Coast(0,T)>-.62||Lie.ContainsByPredicate([&](const V& X){return P::Distance(P(X.X,X.Y),T*Unit)<X.Z+190;}))continue;const V At(T.X*Unit,T.Y*Unit,Sea.Stage(P(0,0),-StageUp).Z);Q.Put(FName(TEXT("YearFloat"),I+1),[I](Batch& M){YearFloat(M,I);},FTransform(FRotator(0,Seen(Turn+180,112),0),At));Q.Lamp(At+V(0,0,260),Glow0[I],1.f,860,520);break;}
    }
    Entrance(Q,TEXT("跨年"),0x3d5be0,0xffc53d,0xffe2a8,0xffd9a0);
    // ---- those who send a light out, at the edge of the water, and then the others behind them
    Fair.Senders.Reset();for(double Y:{-430.,-560.,430.,-300.,-700.,560.,-180.,700.,-860.,860.,-50.,90.})
    {
        const double X=Q.Edge(Y)+30;const P T=Q.Tile(X,Y);if(!Clear(Q.G,T,.05,false)||FMath::Abs(Y-(W-80))<90)continue;const int N=Fair.Senders.Num();auto& A=Q.Visitor(EDuty::Wisher,Q.At(X,Y),Turn+180+Q.Dice.FRandRange(-12.f,12.f),(N*3)%16,18*60+10+N*5,Midnight+22);A.Group=N;Q.Used.Add({T,.11});Fair.Senders.Add(Q.Index(A));
    }
    for(int K=0;K<4;++K)for(int I=0;I<Fair.Senders.Num()*Slots;++I)if(I%4==K)Q.Put(FName(TEXT("SeaLamp"),K+1),[K](Batch& M){SeaLamp(M,Lights0[K]);},FTransform(FQuat::Identity,Deck,V::ZeroVector));
    {
        int N=0;for(int R=0;R<5;++R)for(int I=-7;I<=7;++I)
        {
            const P T(Q.Edge(I*96)+128+R*86+FMath::Sin(I*2.3+R)*15,I*96+(R%2)*46+FMath::Sin(I*3.7+R*2)*13);if(FMath::Abs(T.Y)>690||!Q.Room(T.X,T.Y,12,true))continue;
            auto& A=Q.Visitor(EDuty::Tier,Q.At(T.X,T.Y),Turn+180+Q.Dice.FRandRange(-12.f,12.f),(N*7+R*4)%30,17*60+30+(N*17)%150,21*60+52+N%7);A.Group=90+R;A.Off=FMath::Frac(N*.137);A.Thing=N%4==0?EHold::Sparkler:N%4==2?EHold::Glowstick:N%9==1?EHold::Balloon:EHold::None;++N;
        }
        N=0;for(const auto& X:{V(560,-430,0),V(560,430,0),V(640,-60,0),V(420,-820,0),V(420,840,0)})if(N<4&&Q.Room(X.X,X.Y,92)){const V T=Q.At(X.X,X.Y,1);const double A=Turn+Q.Dice.FRandRange(-22.f,22.f);const C K=Clay::Fair::Party[(N*2+3)%6];const int Seed=N+4;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);},0);for(int I=0;I<2;++I){auto& B=Q.Visitor(EDuty::Tier,T+FRotator(0,A,0).RotateVector(V(6+I*5,-42+I*62,3)),A+180+(I?-10:10),2+N*6+I,17*60,22*60);B.High=7;B.Group=40+N;B.Off=.5;}++N;}
    }
    // ---- on the boards: one who talks, five who dance
    {auto& A=Q.Someone(EDuty::Wisher,Deck,Turn,V(176,0,StageUp),0);A.Kind=100;A.Group=100;A.From=18*60+30;A.Until=22*60;}for(int I=0;I<5;++I){auto& A=Q.Someone(EDuty::Wisher,Deck,Turn,V(I%2?150:112,(I-2)*104,StageUp),0);A.Kind=101+I;A.Group=101+I;A.From=18*60+30;A.Until=22*60;}
    // ---- food, cloth, light
    {
        static constexpr double Lots[][3]={{880,520,0},{880,-520,0},{880,860,0},{880,-860,0},{560,960,80},{560,-980,-80},{1200,420,0},{1200,-430,0},{1200,790,0},{1200,-790,0}};static const int Wares[]={SellSkewers,SellTea,SellRice,SellMerch,SellSquid};int Next=0;
        for(const auto& X:Lots)if(Next<(Q.Ready[1]?5:4)&&Q.Room(X[0],X[1],150)){Q.Trade(Q.At(X[0],X[1]),Turn+X[2],Wares[Next],Wares[Next]==SellMerch?1:3,1+Next*5);++Next;}
    }
    TArray<V> Posts;for(double Y:{-720.,-250.,250.,720.})for(double X:{690.,620.,760.,540.})if(Q.Room(X,Y,22)){const V T=Q.At(X,Y);Q.Add(T,[=](Batch& M){Pole(M,T,330);});Posts.Add(T+V(0,0,328));break;}
    for(int I=0;I+1<Posts.Num();++I){if(V::Dist2D(Posts[I],Posts[I+1])>820)continue;Q.String(Posts[I],Posts[I+1],52,44,.9f);}if(Posts.Num()>1){Q.String(Posts[0],OnDeck(D-46,-W+44,StageUp+225),70,48,.7f);Q.String(Posts.Last(),OnDeck(D-46,W-44,StageUp+225),70,48,.7f);}
    {TArray<V> Row0;for(double E:{-1.,1.})for(int I=0;I<3;++I)if(const double Y=E*(760+I*150);Q.Room(Q.Edge(Y)+150+I*16,Y,20,true))Row0.Add(Q.At(Q.Edge(Y)+150+I*16,Y));if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){static constexpr C Tint[][2]={{0x3d5be0,0xffd36a},{0xffc53d,0xfff3e2},{0xff8fb8,0x3d5be0}};for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],Seen(Turn+90,40)+(I%2?-8:8),390,Tint[I%3][0],Tint[I%3][1],I%2?nullptr:TEXT("跨年"));});}
    Q.Lamp(OnDeck(120,0,StageUp+260),0xfff0d2,1.7f,900,0);Q.Lamp(OnDeck(CubeBack,0,CubeUp-60),0x8fb4ff,1.2f,900,620);for(double E:{-1.,1.})Q.Lamp(Q.At(230,E*330,230),E<0?0xffc27a:0xffa9c4,1.1f,860,440);Q.Lamp(Q.At(420,0,230),0xffe2b0,.9f,820,430);
    Fair.Pops.Add(Q.At(300,0,60));for(double Y:{-900.,0.,900.})Q.Mark(Q.At(-700,Y));
}
// How much is still left, in numbers. Below 0: it has happened.
static double Remains(const AIslandCaptain& Captain,bool& Final0){const auto& S=Captain.Game.S;Final0=(S.Day-1)%(SeasonDays*4)+1==Festivals[NewYear].Until;return (Midnight-S.Minute-Captain.ClockDelta)/Step;}
}

using namespace Tide;
using namespace Tide::Fest;
void UIslandFair::YearDirect(AIslandCaptain& Captain,double Time)
{
    auto& X=Action;if(X.Spots.Num()<YearSpots){X.On=false;return;}const auto& S=Captain.Game.S;bool Final0=false;const double N=Remains(Captain,Final0);const int M=S.Minute;X.Eye=X.Spots[YearBoard];X.On=M>=18*60+30&&S.Weather!=Gale;X.Long=1;if(!X.On)return;
    const int Beat0=FMath::FloorToInt(N);if(X.Round!=S.Day){X.Round=S.Day;X.Packs=Beat0;X.Told=N<-1?0xffff:0;}
    // Dancing first, a hand for every number, then the last three together, and then nobody can hear anything any more.
    X.Cheer=.34*Ease(.55,.62,FMath::Frac(Time/13.))*(1-Ease(.86,.94,FMath::Frac(Time/13.)));
    if(!Final0)return;const double In=1-FMath::Frac(N);if(N>0&&N<=10){X.Cheer=FMath::Lerp(.35,.85,1-N/10)*(1-Ease(.5,.95,In));X.Hush=N<1?.7*Ease(.3,.8,In):0;}if(N<=0)X.Cheer=1-.45*Ease(6,10,-N);if(N>0&&N<4)X.Eye=X.Spots[YearBoard]+V(0,0,40);if(N<=-.6)X.Eye=X.Spots[YearBoard]+V(0,0,900);
    if(Beat0!=X.Packs){X.Packs=Beat0;if(N>0&&Beat0<10&&Beat0>=0){Sound(Sound::Clips::box_heavy,X.Spots[YearBoard],Beat0<3?.40f:.28f,Beat0<3?.95f:.8f);Sound(Sound::Clips::clap_few,X.Spots[YearSand],.16f+.02f*(10-Beat0),1.05f);}}
    if(N<=0&&N>-3&&Tick(0))
    {
        // Every ship in the harbour blows its horn.
        const V Sand=X.Spots[YearSand];Sound(Sound::Clips::cheer_0,Sand,.55f);Sound(Sound::Clips::cheer_1,Sand,.42f,1.06f,.5f);Sound(Sound::Clips::clap_many,Sand,.40f,1,1.2f);Sound(Sound::Clips::fog_horn,X.Spots[YearBoard],.30f,.9f,.3f);Sound(Sound::Clips::fog_horn,X.Spots[YearBoard],.22f,1.2f,1.1f);Sound(Sound::Clips::kids_wow,Sand,.3f,1,1.9f);
        for(double E:{-1.,1.}){Tell(X.Spots[YearFeet]+FRotator(0,Sea.Shore.Yaw,0).RotateVector(V(40,E*250,70)),NewsPaper);Tell(Sand+FRotator(0,Sea.Shore.Yaw,0).RotateVector(V(0,E*330,120)),NewsPaper);}Tell(X.Spots[YearBoard]+V(0,0,190),NewsPaper);
    }
    if(N<-1.6&&N>-5&&Tick(1)){for(double E:{-1.,0.,1.})Tell(X.Spots[YearSand]+FRotator(0,Sea.Shore.Yaw,0).RotateVector(V(90,E*420,130)),NewsPaper);Sound(Sound::Clips::cheer_0,X.Spots[YearSand],.42f,.94f);}
}
// Seven bars to a number, in the plane of R (to the right) and U (up).
static void Number(Clay::Batch& M,const V& Mid,const V& R,const V& U,int What,int Least,double High,C K)
{
    static constexpr int Seg[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};int D[6],Many=0;int Rest=FMath::Abs(What);do{D[Many++]=Rest%10;Rest/=10;}while((Rest||Many<Least)&&Many<6);
    const double H=High*.5,W=H*.52,T=High*.13,Gap=W*2+T*2.1;auto Bar=[&](const V& At,double Hy,double Hz){Clay::Kit::Face(M,At-R*Hy-U*Hz,At+R*Hy-U*Hz,At+R*Hy+U*Hz,At-R*Hy+U*Hz,K);Clay::Kit::Face(M,At-R*Hy+U*Hz,At+R*Hy+U*Hz,At+R*Hy-U*Hz,At-R*Hy-U*Hz,K);};
    for(int I=0;I<Many;++I)
    {
        const V O=Mid+R*(((Many-1)*.5-I)*Gap);const int B=Seg[D[I]];const double Q=H*.5,L=Q-T*.28,F=W-T*.28;
if(B&1)Bar(O+U*H,F,T*.5);if(B&8)Bar(O-U*H,F,T*.5);if(B&64)Bar(O,F,T*.5);if(B&2)Bar(O+R*W+U*Q,T*.5,L);if(B&4)Bar(O+R*W-U*Q,T*.5,L);if(B&16)Bar(O-R*W-U*Q,T*.5,L);if(B&32)Bar(O-R*W+U*Q,T*.5,L);
    }
}
// And a star when there is nothing left to count.
static void Star(Clay::Batch& M,const V& Mid,const V& R,const V& U,double Size,double Turn,C K)
{
    for(int I=0;I<5;++I){auto At=[&](double A,double L){A=A*PI/5+Turn;return Mid+(R*FMath::Sin(A)+U*FMath::Cos(A))*L*Size;};const V A=At(I*2-1,.46),B=At(I*2,1),D=At(I*2+1,.46);Clay::Kit::Face(M,Mid,A,B,D,Clay::Mix(K,0xffffff,.4),K,K,K);Clay::Kit::Face(M,D,B,A,Mid,K,K,K,Clay::Mix(K,0xffffff,.4));}
}
void UIslandFair::YearLive(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    if(!Near||Now.Phase!=Open||Action.Spots.Num()<YearSpots)return;
    Swim({TEXT("YearFloat")},5,Time,1.1,2.2);const auto& S=Captain.Game.S;const double Water=Scene()->WaterHeight,Night=Scene()->Nightfall();bool Final0=false;const double N=Remains(Captain,Final0);
    // ---- the cube
    {
        Live.Set(V::ZeroVector);const Clay::Kit::FSkin Shine(Live,Clay::ESurf::Glow);const V Mid=Action.Spots[YearBoard];const bool Counts=Final0&&S.Minute>=CountFrom&&N>0,After=Final0&&N<=0;const double In=1-FMath::Frac(N),Pulse=Counts&&!Calm?1+.10*(1-Ease(0,.35,In)):1;
        for(int F=0;F<4;++F)
        {
            constexpr double Lean=(CubeLow-CubeTop)/CubeHigh;const V Out=FRotator(0,Action.Gap+F*90,0).Vector(),R=V::CrossProduct(V::UpVector,-Out),U=(V::UpVector-Out*Lean).GetSafeNormal(),N0=(Out+V::UpVector*Lean).GetSafeNormal();if(V::DotProduct(N0,Sight)>.05)continue;const V At=Mid+Out*(CubeLow+CubeTop)*.5+N0*4;
            if(Counts)
            {
                // Ten lamps under the number, one goes out with each of the last ten.
                const int What=FMath::CeilToInt(N);const C K=What<=3?0xff7a5c:What<=10?0xffd25a:0xfff3d6;Number(Live,At+U*12,R,U,What,1,168*Pulse,K);for(int I=0;I<10;++I)Clay::Kit::Ball(Live,At+R*((I-4.5)*34)-U*101,V(7.6),I<What?K:C(0x33415f),7,4);
            }
            else if(After)
            {
                static constexpr C Glad[]={0xffd25a,0xff8fb8,0x6fd3ff,0x9be86a};if(N>-.8)Number(Live,At,R,U,0,1,190,0xffffff);else {const double Bounce=Calm?0:.08*FMath::Sin(Time*6);Star(Live,At-U*8,R,U,104*(1+Bounce),Calm?0:.16*FMath::Sin(Time*3),Glad[(FMath::FloorToInt(Time*1.6)+F)&3]);for(double E:{-1.,1.})Star(Live,At+R*E*128-U*66,R,U,34*(1-Bounce),-E*.2,Glad[(FMath::FloorToInt(Time*1.6)+F+2)&3]);}
            }
            else
            {
                const int Hour=S.Minute/60,Min=S.Minute%60;const C K=0xfff3d6;const V O=At-U*40;Number(Live,O-R*83,R,U,Hour,2,92,K);Number(Live,O+R*83,R,U,Min,2,92,K);for(double Z:{-20.,20.})Clay::Kit::Ball(Live,O+U*Z,V(7.5),K,7,4);
            }
        }
        const double Strong=After?1.2:Counts?.85:.55;Glimmer(Mid+V(0,0,CubeHigh*.5+112),Calm?170:170+14*FMath::Sin(Time*2.3),0xffd98a,.55*Night*Strong);if(Counts||After)Glimmer(Mid,360,After?C(0xffd98a):C(0xffc27a),.26*Night);
    }
    // ---- the small lights
    const double Evening=S.Weather==Gale||Raining(S)?0:Ease(18*60+10,19*60,S.Minute);const FTransform Shore=Sea.Shore.Frame();UInstancedStaticMeshComponent* Row0[4];for(int K=0;K<4;++K)Row0[K]=Rows.FindRef(FName(TEXT("SeaLamp"),K+1)).Get();int At0[4]={};
    for(int I=0;I<Senders.Num()*Slots;++I)
    {
        const int K=I%4,Mine=At0[K]++;auto* To=Row0[K];if(!To||Mine>=To->GetInstanceCount())continue;const int Who=I/Slots,Slot=I%Slots;if(!Parts.IsValidIndex(Senders[Who]))continue;const auto& A=Parts[Senders[Who]];
        const double Clock=Time+Who*4.3,Age=FMath::Fmod(Clock,Round0)+Slot*Round0,Life=Slots*Round0;const int Birth=FMath::FloorToInt(Clock/Round0)-Slot;const double Own=Clay::Noise(Birth,Who,91),Odd=Clay::Noise(Birth,Who,92)-.5;double Size=(Evening>Own*.9+.02?1:0)*(1-Ease(Life-9,Life-1,Age))*(.86+.3*Own);
        const V From=Shore.InverseTransformPosition(V(A.At.X,A.At.Y,0));const double Out=FMath::Max(0.,Age-3.3),Far=62+Out*(15+9*Own)+10*Ease(0,3,Out);V Q=Shore.TransformPosition(V(From.X-Far,From.Y+Odd*Out*5.4+FMath::Sign(From.Y)*Out*3.4+FMath::Sin(Time*.23+Birth)*18*Ease(0,20,Out),0));Q.Z=Water+2+FMath::Sin(Time*1.4+I)*1.6;
        if(Slot==0&&Age<3.3)
        {
            // Still in somebody's hands. They look at it for a moment, then they bend down.
            const double Low=Ease(1.5,3.1,Age);const FRotator R(0,A.Yaw,0);if(A.Size<.5)Size=0;else Q=FMath::Lerp(A.At+R.RotateVector(V(27,0,92)),V(Q.X,Q.Y,Water+2),Low);
        }
        else if(Coast(0,P(Q.X,Q.Y)/Unit)>-.06)Size=0;
        To->UpdateInstanceTransform(Mine,FTransform(FRotator(FMath::Sin(Time*1.1+I)*4,Own*360+Time*3,FMath::Cos(Time*1.3+I)*4),Q,V(Size*1.25)),true,I+4>=Senders.Num()*Slots,true);
        if(Size>.05&&Night>.02){const double P0=Size*Night*(Calm?1:.86+.14*FMath::Sin(Time*5.3+I*2.1));Glimmer(Q+V(0,0,22),46,Lights0[K],.62*P0);if(Q.Z<Water+8)Glimmer(V(Q.X,Q.Y,Water+5),V(74,0,0),V(0,74,0),Lights0[K],.34*P0);}
    }
}
bool UIslandFair::YearTurn(AIslandCaptain& Captain,Fest::FPart& A,int I,Fest::FTurn& X,double Time)
{
    auto& Q=X.Q;using namespace Folk;if(A.Duty!=EDuty::Wisher)return false;const double K=X.L->Tall;bool Final0=false;const double N=Remains(Captain,Final0);const bool Down0=Final0&&N>0&&N<=10,After=Final0&&N<=0;
    if(A.Kind>=100)
    {
        const int Me=A.Kind-100;
        if(!Me)
        {
            // Talks, counts with one arm in the air, and gives up talking after zero.
            Q=After?Act(EAct::Cheer,Time,I):Act(EAct::Sing,Time*.6,3);if(!After)Q.Right=EHold::Mic;if(Down0){const double Up=1-Ease(.45,.9,1-FMath::Frac(N));Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(8,-30,96),V(8,-26,190),Up)*K,V(20,8,132)*K);Q[Talking]=float(.3+.7*Up);}return true;
        }
        // All on the same beat. For the last ten they stand and point at the cube.
        if(After){Q=Act(Me%2?EAct::Cheer:EAct::Dance,Time*1.15+Me*.2,Me);return true;}
        if(Down0){Q=Act(EAct::Idle,Time,Me);const double Up=1-Ease(.5,.95,1-FMath::Frac(N));Clay::Fleet::Hands(Q,*X.L,V(6,-24,120+66*Up)*K,V(6,24,120+66*Up)*K);Q[HipZ]-=float(5*Up);Q[Mirth]=1;Q[Talking]=float(Up);return true;}
        const double Bar=Time*1.05,S0=FMath::Sin(Bar*PI),S1=FMath::Sin(Bar*PI*2);const int Part=FMath::FloorToInt(Time/7.6)%3;
        if(Part==0)Q=Act(EAct::Dance,Time,2);
        else {Q=Act(EAct::Idle,Time,Me);Q[HipY]+=float(S0*10);Q[HipZ]-=float(4+4*S1);Q[RibRoll]+=float(-S0*9);Q[HeadRoll]+=float(-S0*6);Q[Mirth]=1;const double H=Part==1?150+36*FMath::Abs(S0):104+16*S1;Clay::Fleet::Hands(Q,*X.L,V(Part==1?8:24,-30-S0*20,H)*K,V(Part==1?8:24,30-S0*20,H)*K);if(Part==2)X.Yaw+=360*Ease(6.2,7.4,FMath::Fmod(Time,7.6));}
        return true;
    }
    // Whoever sends a light: holds it, thinks of something, puts it on the water, looks after it.
    const double Age=FMath::Fmod(Time+A.Group*4.3,Round0);const bool Early=Captain.Game.S.Minute<18*60+20;
    if(Early||Age>4.6){if(After&&Age>5)Q=Act(Fest::Pick({EAct::Cheer,EAct::Clap,EAct::Photo},I,Time,4),Time,I);else Q=Act(Fest::Pick({EAct::LookAround,EAct::Photo,EAct::Chat,EAct::Point,EAct::Wave},I,Time,5.4),Time,I);if(After)Follow(X,Action,.8);return true;}
    const double Low=Ease(1.4,3.1,Age)*(1-Ease(3.5,4.5,Age)),Has=1-Ease(3.4,3.9,Age);Q=Act(EAct::Idle,Time,I);Q[HipZ]=float(-34*Low);Q[HipX]=float(-9*Low);Q[RibPitch]=float(8+40*Low);Q[HeadPitch]=float(14-18*Low);Q[KneesOut]=float(9*Low);FootAt(Q,-1,8*Low,4*Low);FootAt(Q,1,-10*Low,4*Low,5*Low,26*Low);
    const V Hold0(FMath::Lerp(26.,62.,Low),0,FMath::Lerp(90.,20.,Low));Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(5,-29,72),Hold0+V(0,-15,0),Has)*K,FMath::Lerp(V(5,29,72),Hold0+V(0,15,0),Has)*K);Q[EyesClosed]=Age>.4&&Age<1.4?.9f:0.f;Q[Mirth]=.7f;return true;
}
