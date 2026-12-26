#include "CoastalScene.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandHarbour.h"
#include "IslandVisitors.h"

// Festivals that happen all over town instead of on one piece of ground: at the landing stage, along the main street, on a lawn.
namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EHold;
namespace Port=Clay::Harbour;
namespace Path=Clay::Roads;

static P Quarter(P Q,int Turn){for(int I=0;I<(Turn&3);++I)Q=P(-Q.Y,Q.X);return Q;}

// ---------------------------------------------------------------- ways through the town

const FRoute& FPlot::Route(int I)const{return Fair.Routes[I];}
int FPlot::Toy(const FToy& T){return Fair.Toys.Add(T);}
bool FPlot::Paved(P Q)const{const auto* Streets=Fair.Scene()->Streets.Get();return Streets&&Streets->TileAt(Cell(Q));}
double FPlot::Soil(P Q)const{return Fair.Soil(Q);}
int FPlot::Lay(TArray<P> Raw,int Round,bool Ring)
{
    // Corners get cut twice, then nobody turns on the spot.
    for(int N=0;N<Round&&Raw.Num()>2;++N)
    {
        TArray<P> Next;if(!Ring)Next.Add(Raw[0]);const int Last=Ring?Raw.Num():Raw.Num()-1;
        for(int I=0;I<Last;++I){const P A=Raw[I],B=Raw[(I+1)%Raw.Num()];Next.Add(FMath::Lerp(A,B,.25));Next.Add(FMath::Lerp(A,B,.75));}if(!Ring)Next.Add(Raw.Last());Raw=MoveTemp(Next);
    }
    if(Ring&&Raw.Num())Raw.Add(P(Raw[0]));
    FRoute R;double S=0;for(const P& Q:Raw){const V At0(Q.X*Unit,Q.Y*Unit,Soil(Q));if(R.Way.Num()){const double D=V::Dist2D(R.Way.Last(),At0);if(D<4)continue;S+=D;}R.Way.Add(At0);R.Far.Add(S);}
    return R.Way.Num()>1?Fair.Routes.Add(MoveTemp(R)):-1;
}
int FPlot::Walkway(FIntPoint From,FIntPoint To,double Side,const V* First)
{
    const auto* Streets=Fair.Scene()->Streets.Get();const auto& M=G.Maps[0];const FIntPoint A=M.Walk(From)?From:M.Approach(From,To),B=M.Walk(To)?To:M.Approach(To,A);if(!M.Walk(A)||!M.Walk(B))return -1;
    TArray<P> Raw;if(First)Raw.Add(P(First->X,First->Y)/Unit);TArray<FIntPoint> Cells=M.Path(A,B);if(Cells.IsEmpty()||Cells[0]!=A)Cells.Insert(A,0);if(Cells.Num()<3)return -1;
    for(int I=First?1:0;I<Cells.Num();++I)
    {
        const P Here=Pt(Cells[I]),Was=I?Pt(Cells[I-1]):Here,Next=I+1<Cells.Num()?Pt(Cells[I+1]):Here,D=(Next-Was).GetSafeNormal();const P Q=Here+P(-D.Y,D.X)*Side;Raw.Add(Streets?Streets->OnFoot(Q,D,0):Q);
    }
    return Lay(MoveTemp(Raw),2,false);
}
// The nearest free row of three circles: something wide with people in front of it.
bool Stretch(FPlot& Q,double X0,double X1,double Y0,double Y1,double Side,double R,double Half,double Front,P& Out)
{
    for(double S:{Side,-Side})for(double X=X0;X<=X1;X+=80)for(double Y=Y0;Y<=Y1;Y+=70)
    {
        bool Good=true;for(double E:{-1.,0.,1.})Good=Good&&Q.Room(X,S*Y+E*Half,R,false,false)&&(Front<=0||Q.Room(X-Front,S*Y+E*Half*.7,46,true,false));if(!Good)continue;
        for(double E:{-1.,0.,1.}){Q.Room(X,S*Y+E*Half,R);if(Front>0)Q.Room(X-Front,S*Y+E*Half*.7,46,true);}Out=P(X,S*Y);return true;
    }
    return false;
}

// ---------------------------------------------------------------- people on the move

// Families and couples who have just arrived and walk into town with their suitcases.
void Walkers(FPlot& Q,int Route,int Count,int FirstRank,double Luggage,EHold Toy)
{
    if(Route<0)return;
    for(int I=0;I<Count;++I)
    {
        const double Off=(I+Q.Dice.FRandRange(.1f,.8f))/Count,Pace=70+Q.Dice.FRandRange(-6.f,9.f);const bool Kid=I%3!=2;const int Seed=I*37+Q.Now.Festival*113+5;const bool Case=Q.Dice.FRand()<Luggage;
        for(int J=0;J<(Kid?3:2);++J)
        {
            auto& A=Q.Visitor(EDuty::Arrive,Q.Route(Route).Way[0],0,FirstRank+I*4+J,7*60,20*60+30);A.Route=Route;A.Off=Off;A.Pace=Pace;A.Side=J==0?-30:J==1?34:2;A.Back=J==2?52:J*9;A.Type=Kid?int(Family):int(Couple);A.Seed=Seed;A.Member=J;
            A.Thing=J==0&&Case?EHold::Trolley:J==2?Toy:EHold::None;
        }
    }
}
// A guide with flag and megaphone, behind them everybody in a red cap.
void Tourists(FPlot& Q,int Route,int Count,int FirstRank)
{
    if(Route<0)return;const int Seed=Q.Now.Festival*7+3;
    for(int I=0;I<=Count;++I){auto& A=Q.Visitor(I?EDuty::Follow:EDuty::Guide,Q.Route(Route).Way[0],0,FirstRank+(I+1)/2*2,9*60,18*60+30);A.Route=Route;A.Pace=66;A.Back=I?96+((I-1)/2)*70:0;A.Side=I?(I%2?-27:25)+Q.Dice.FRandRange(-6.f,6.f):0;A.Type=Retired6;A.Seed=Seed;A.Member=I;A.Group=I;}
}
// Flower boxes on the green strip between pavement and lots, the ones in the middle of town first.
void Troughs(FPlot& Q,C Box,C Flower,C Flower2,int Most)
{
    const auto& L=Q.G.S.Lands[0];const P Mid=Pt(FestivalGround(Q.G));struct FPlace0 {FTransform T;double Far;};TArray<FPlace0> All;
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&B.Kind!=Stop&&B.Hours<=0)
    {
        const auto Tile0=Path::Look([&](FIntPoint C0){return L.At(C0);},B.Cell);const auto F=Path::FormOf(Tile0.Mask);if(F.Kind!=Path::EForm::Straight)continue;
        for(int Local:{1,3})for(double E:{-150.,150.})
        {
            const bool Paved=Tile0.Front>>((Local+F.Turn)&3)&1;if(Paved&&E<0)continue;       // in front of a shop one is enough
            const P W=Pt(B.Cell)+Quarter(P(E,(Local==1?1:-1)*(Path::Strip-3)),F.Turn)/Unit;All.Add({FTransform(FRotator(0,F.Turn*90+90,0),V(W.X*Unit,W.Y*Unit,Path::Relief(0).At(W)+(Paved?Path::Low+Path::Rise-1:1))),P::Distance(W,Mid)});
        }
    }
    All.Sort([](const FPlace0& A,const FPlace0& B){return A.Far<B.Far;});for(int I=0;I<All.Num()&&I<Most;++I)Q.Put(TEXT("Trough"),[=](Batch& M){Trough(M,Box,Flower,Flower2);},All[I].T);
}
// An arch over the way into town, where there is room for its feet.
static bool Spanned(FPlot& Q,int Route,double From,double To,double Wide,double High,const TCHAR* Text,C K,C K2,const V& Off)       // Off: keeps away from there
{
    if(Route<0)return false;const auto Line=Q.Route(Route);
    for(double S=From;S<=FMath::Min(To,Line.Long()-200);S+=45)
    {
        V D;const V At0=Line.At(S,D);if(V::DistSquared2D(At0,Off)<640*640)continue;const double Yaw=Seen(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)));const V Side=FRotator(0,Yaw,0).RotateVector(V(0,Wide*.5,0));bool Good=true;
        for(double E:{-1.,1.})Good=Good&&Q.Free(At0+Side*E,40,true,false)&&!Q.Paved(P(At0.X+Side.X*E,At0.Y+Side.Y*E)/Unit);if(!Good)continue;
        for(double E:{-1.,1.})Q.Free(At0+Side*E,40,true,true);const V Foot(At0.X,At0.Y,Path::Relief(0).At(P(At0.X,At0.Y)/Unit));Q.Add(Foot,[=](Batch& M){Arch(M,Foot,Yaw,Wide,High,Text,K,K2);});Q.Lamp(Foot+FRotator(0,Yaw,0).RotateVector(V(-150,0,230)),0xffe2b8,1.f,680,320);return true;
    }
    return false;
}

// ---------------------------------------------------------------- the landing stage

// Barriers for the queue on the side of the bridge with more free sand. Everybody who stands there wants to go home by boat.
FQuay Landing(FPlot& Q,int Most,C K,bool Voice,const TCHAR* Text)
{
    FQuay Out;const auto& L=Q.G.S.Lands[0];const auto Plan=Port::Layout(L,0);Q.Frame=Plan.Berth.Frame();const double Turn=Plan.Berth.Yaw,Gate=Plan.Gate;const bool Full=Q.Now.Phase==Open;Out.Yaw=Turn;
    {TArray<Port::FPlank> Planks;Port::Boards(L,0,Planks);for(int I=0;I<Planks.Num();I+=5)if(P::Distance(Planks[I].At,Plan.Berth.At)<5)Q.Used.Add({Planks[I].At,.16});}for(double X=0;X<Gate+50;X+=50)Q.Used.Add({Q.Tile(X,0),.2});
    Out.Gate=Q.At(Gate+26,0,2);Out.Ashore=Cell(Q.Tile(Gate+150,0));
    // Whoever has just arrived must get through, so nothing stands on that way.
    if(Full&&(Out.In=Q.Walkway(Out.Ashore,FestivalGround(Q.G),.2,&Out.Gate))>=0){const FRoute R=Q.Route(Out.In);for(double S0=120;S0<FMath::Min(1700.,R.Long());S0+=45){V D;const V X=R.At(S0,D);Q.Used.Add({P(X.X,X.Y)/Unit,.085});}}
    int Best=-1;for(double S:{1.,-1.}){int N=0;for(double X=262;X<=450;X+=62)for(double Y=150;Y<=800;Y+=65)N+=Q.Room(X,S*Y,30,true,false);if(N>Best){Best=N;Out.Side=S;}}
    const double S=Out.Side,X0=262;double A0=0,B0=1e9;
    for(int R=0;R<Most;++R)
    {
        double A=0,B=0,From=0;bool In=false;for(double Y=130;Y<=830;Y+=35){const bool Free=Y<830&&Q.Room(X0+R*92,S*Y,32,true,false);if(Free&&!In){From=Y;In=true;}if(!Free&&In){if(Y-35-From>B-A){A=From;B=Y-35;}In=false;}}
        const double A1=FMath::Max(A,A0),B1=FMath::Min(B,FMath::Min(B0,A1+640));if(B1-A1<230)break;A0=A1;B0=B1;++Out.Lanes;
    }
    if(!Out.Lanes)return Out;
    // Where the queue turns there is a gap: at the far end behind the first lane, at the near end behind the second.
    TArray<V> Rails;for(int R=0;R<=Out.Lanes;++R)
    {
        const bool Inner=R>0&&R<Out.Lanes;const double From=A0-26+(Inner&&R%2==0?96:0),To=B0+26-(Inner&&R%2?96:0);const int N=FMath::Max(1,FMath::RoundToInt((To-From)/214));
        for(int I=0;I<N;++I){if(!Full&&(R+I)%2)continue;Rails.Add(Q.At(X0-46+R*92,S*(From+(I+.5)*(To-From)/N)));}
    }
    for(int I=0;I<Rails.Num();I+=6){TArray<V> Some;for(int J=I;J<FMath::Min(I+6,Rails.Num());++J)Some.Add(Rails[J]);Q.Add(Some[0],[=](Batch& M){for(const V& X:Some)Barrier(M,X,Turn);},0);}
    for(int R=0;R<Out.Lanes;++R)for(double Y=A0;Y<=B0;Y+=70)Q.Room(X0+R*92,S*Y,38,true);
    const double Back=X0-46+Out.Lanes*92,Mid=(A0+B0)*.5,Wide=FMath::Clamp(B0-A0+40,300.,420.);
    if(!Full)return Out;
    // The banner hangs behind the queue, its posts beside the way.
    double Hang=Back+34;for(double X=Back+34;X<Back+330;X+=30)if(Q.Room(X,S*(Mid-Wide*.5),26,true,false)&&Q.Room(X,S*(Mid+Wide*.5),26,true,false)){Hang=X;break;}for(double E:{-.5,.5})Q.Room(Hang,S*(Mid+Wide*E),26,true);
    const V Name=Out.Name=Q.At(Hang,S*Mid);Q.Add(Name,[=](Batch& M){Banner(M,Name,Turn,Wide,104,204,K,White,Text);});Q.Lamp(Name+V(0,0,330),0xfff0d0,.9f,760,340);
    // From the bridge back to the end of the line.
    TArray<P> Raw={Q.Tile(Gate+16,S*62)};for(int R=0;R<Out.Lanes;++R)for(double Y:{R%2?B0:A0,R%2?A0:B0})Raw.Add(Q.Tile(X0+R*92,S*Y));const int Route=Q.Lay(Raw,1,false);if(Route<0)return Out;
    const int N=FMath::Clamp(int(Q.Route(Route).Long()/61)-1,4,26);int Seed=0,Left=0,Type=Couple;
    for(int I=0;I<N;++I)
    {
        if(!Left){++Seed;static constexpr int Kinds[]={Family,Couple,Student,Family,Couple,Retired6,Worker};Type=Kinds[Seed%7];Left=Type==Family?3:Type==Worker?1:2;}--Left;const int Member=(Type==Family?2:Type==Worker?0:1)-Left;
        auto& A=Q.Visitor(EDuty::Line,Q.Route(Route).Way[0],Turn,I*28/N,7*60+30,20*60+30);A.Route=Route;A.Off=I;A.Group=77;A.Type=Type;A.Seed=Seed*41+Q.Now.Festival;A.Member=Type==Retired6?Member+1:Member;A.Thing=Member==0&&Seed%3?EHold::Trolley:Member==2?EHold::Lolly:EHold::None;
    }
    if(Voice){const double End=Out.Lanes%2?B0:A0;auto& A=Q.Someone(EDuty::Helper,Q.At(Back+66,S*(End+(Out.Lanes%2?-30:30))),Turn+180);A.Kind=Station;A.From=7*60+30;A.Until=20*60+30;}
    return Out;
}
// A stop for the hotel's shuttle: bed for the night, somebody picks you up.
void Shuttle(FPlot& Q,double Side)
{
    P At;if(!Stretch(Q,440,900,330,1500,-Side,82,70,0,At))return;const V Car=Q.At(At.X,At.Y),Post=Q.At(At.X-96,At.Y+110*(At.Y>0?1:-1));const double Turn=Q.Yaw(90);
    Q.Add(Car,[=](Batch& M){Clay::Kit::Van(M,Car,Turn,0xfdfdfb,0x2f6fd0,19);});Q.Add(Post,[=,Yaw=Seen(Q.Yaw())](Batch& M){PickUp(M,Post,Yaw,TEXT("接站"),0x2f6fd0);});auto& A=Q.Someone(EDuty::Guard,Q.At(At.X-104,At.Y),Q.Yaw(180));A.Kind=Inn;A.From=7*60+30;A.Until=20*60;
}
// Big letters with people in front of them, and somebody who takes the picture.
bool Portrait(FPlot& Q,const V& At,double Yaw,const TCHAR* Text,double Size,int FirstRank)
{
    Q.Add(At,[=](Batch& M){Welcome(M,At,Yaw,Text,Size);});auto On=[&](double X,double Y){V O=At+FRotator(0,Yaw,0).RotateVector(V(X,Y,0));O.Z=Q.Soil(P(O.X,O.Y)/Unit);return O;};
    for(int I=0;I<3;++I){auto& A=Q.Visitor(EDuty::Pose,On(-122-(I==2)*24,-52+I*52),Yaw+180,FirstRank+I,8*60,21*60+30);A.Type=Family;A.Seed=61;A.Member=I;}
    auto& B=Q.Visitor(EDuty::Watch,On(-330,6),Yaw,FirstRank+1,8*60,21*60+30);B.Type=Student;B.Seed=17;B.Group=61;for(int I=0;I<2;++I){auto& A=Q.Visitor(EDuty::Queue,On(-300-I*20,170+I*44),Yaw-30,FirstRank+9+I*4,8*60,21*60);A.Type=Couple;A.Seed=33;A.Member=I;}
    Q.Lamp(On(-170,0)+V(0,0,210),0xffedcf,1.2f,720,340);Q.Fair.Pops.Add(At+V(0,0,Size+40));return true;
}
static void Ball(FPlot& Q,double X,double Y,double Angle,int FirstRank,int Seed)
{
    const FRotator Way(0,Angle,0);for(double F:{0.,165.,330.,470.,590.}){const V O=Way.RotateVector(V(F,0,0));if(!Q.Room(X+O.X,Y+O.Y,F>300?64:44,true,false))return;}
    for(double F:{0.,165.,330.,470.,590.}){const V O=Way.RotateVector(V(F,0,0));Q.Room(X+O.X,Y+O.Y,F>300?64:44,true);}
    FToy T;T.Kind=ToyBall;T.At=Q.At(X,Y);T.Yaw=Q.Yaw(Angle);T.Size=1.3;T.Seed=Seed;const int I=Q.Toy(T);for(int J=0;J<2;++J){auto& A=Q.Visitor(J?EDuty::Kid:EDuty::Parent,T.At,T.Yaw,FirstRank,9*60,20*60+30);A.Group=I;A.Type=Family;A.Seed=Seed*29+7;A.Member=J?2:Seed%2;}
}
void KiteSpot(FPlot& Q,double X,double Y,double Wind,double High,int FirstRank,int Seed)
{
    if(!Q.Room(X,Y,52,false))return;FToy T;T.Kind=ToyKite;T.At=Q.At(X,Y);T.Yaw=Wind;T.Size=High;T.Seed=Seed;const int I=Q.Toy(T);auto& A=Q.Visitor(EDuty::Flyer,T.At,Wind,FirstRank,9*60,19*60);A.Group=I;A.Type=Family;A.Seed=Seed*31+3;A.Member=Seed%2?2:0;
}
// Whoever puts it up: a van beside the landing stage, two who carry, one with the list. The morning after somebody sweeps.
void QuayCrew(FPlot& Q,const FQuay& Quay)
{
    const double S=Quay.Side;P At;if(!Stretch(Q,430,820,170,900,S,84,60,0,At))return;const V Car=Q.At(At.X,At.Y),Work=Q.At(330,S*190);const double Turn=Q.Yaw(80);const bool After=Q.Now.Phase==Over;const int From=After?6*60+30:15*60,Until=After?OverUntil:21*60;
    Q.Add(Car,[=](Batch& M){Clay::Kit::Van(M,Car,Turn,0xf7f8f6,0x12b5a6,21);});const V Pile=Q.At(At.X-10,At.Y+S*190);if(Q.Room(At.X-10,At.Y+S*190,70))Q.Add(Pile,[=,Seed=Q.Now.Festival](Batch& M){Crates(M,Pile,Turn+30,Seed);});
    for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Carry,Q.At(At.X-110,At.Y-40+I*50),0);A.Way={A.At,Work+V(I*40,I*56-28,0)};A.Kind=-2;A.Group=I;A.From=From;A.Until=Until;}
    auto& B=Q.Someone(After?EDuty::Drill:EDuty::Hammer,Q.At(262,S*250),Q.Yaw(180));B.Kind=-2;B.From=From;B.Until=Until;auto& D=Q.Someone(EDuty::Foreman,Q.At(At.X-170,At.Y+S*90),Q.Yaw(180));D.Kind=-2;D.From=From;D.Until=Until;
    if(After)for(int I=0;I<3;++I){auto& A=Q.Someone(EDuty::Sweep,Q.At(300+I*120,S*(150+I*60)),0);A.Way={A.At,Q.At(330+I*100,S*(720-I*70))};A.Kind=int(Recycle);A.Group=I;A.From=6*60;A.Until=OverUntil;}
}

// ---------------------------------------------------------------- the first of May: everybody comes at once

void PlanMay(FPlot& Q,const FLawn& Green)
{
    const bool Full=Q.Now.Phase==Open;Troughs(Q,0xfdf7ea,0xff6b8a,0xffc53d,46);
    const FQuay Quay=Landing(Q,Q.Ready[1]?3:2,0xff6b5b,Q.Ready[1],TEXT("美食周"));if(!Full){QuayCrew(Q,Quay);return;}
    const int In=Quay.In;Spanned(Q,In,190,1700,430,300,TEXT("欢迎来潮汐岛"),0xff6b5b,0xffc53d,Quay.Name);
    P At;if(Stretch(Q,430,900,300,1300,-Quay.Side,74,178,200,At))Portrait(Q,Q.At(At.X,At.Y),Seen(Quay.Yaw),TEXT("潮汐岛"),158,1);
    if(Stretch(Q,430,900,200,1300,Quay.Side,96,70,120,At)){const V T=Q.At(At.X,At.Y);const double Yaw=Seen(Q.Yaw(),24);Q.Add(T,[=](Batch& M){HelpTent(M,T,Yaw);});for(int I=0;I<2;++I){auto& A=Q.Someone(EDuty::Till,T,Yaw,V(6,I?-70:30,0),180);A.Kind=-4;A.Group=I;A.From=7*60+30;A.Until=20*60;}Q.Visitor(EDuty::Queue,T+FRotator(0,Yaw,0).RotateVector(V(-150,16,0)),Yaw,6,8*60,20*60);Q.Lamp(T+V(0,0,180),0xffe2b0,.7f,520,230);}
    if(Q.Ready[2]&&Stretch(Q,430,900,200,1500,Quay.Side,96,70,150,At))Q.Trade(Q.At(At.X,At.Y),Q.Yaw(),SellRice,4,3);
    if(Q.Ready[0])Shuttle(Q,Quay.Side);
    Walkers(Q,In,7,2,.85,EHold::Balloon);Tourists(Q,In,10,3);
    // Families on the grass.
    if(!Green.Wide)return;Q.Frame=Green.Frame();const double X=Green.Deep*250.,Y=Green.Wide*250.,Turn=Green.Yaw();
    // The way in from the street carries the name.
    const bool Wide=Green.Wide>1;const double Half=Wide?215:165;const V In0=Q.At(-X+45,0);const double Face0=Seen(Turn,18);Q.Add(In0,[=](Batch& M){Arch(M,In0,Face0,Half*2,Wide?300:270,TEXT("美食周"),0xff6b5b,0xffc53d);});Q.Room(-X+45,-Half,44,true);Q.Room(-X+45,Half,44,true);Q.Lamp(In0+FRotator(0,Face0,0).RotateVector(V(-160,0,230)),0xffe2b8,1.f,680,320);
    if(Wide)for(double E:{-1.,1.})if(Q.Room(-X+45,E*(Y-36),14,true)){const V T=Q.At(-X+45,E*(Y-36));Q.Add(T,[=](Batch& M){Pole(M,T,250);});const V A=T+V(0,0,246),B=In0+FRotator(0,Face0,0).RotateVector(V(0,E*(Half-20),236));Q.Add((A+B)*.5,[=](Batch& M){Pennants(M,A,B,30,int(V::Dist(A,B)/42),E>0?2:0);},0,false);}
    Ball(Q,-X+175,-Y+110,90,4,1);KiteSpot(Q,X-130,Y-120,58,1.05,6,6);if(Green.Wide>2)KiteSpot(Q,X-330,-Y+150,64,.86,13,7);
    int N=0;for(const P& B:{P(X-140,-Y*.35),P(X-150,Y*.25),P(X-420,Y-160),P(X-150,-Y+130)})if(Q.Room(B.X,B.Y,115)){const V T=Q.At(B.X,B.Y);const double A=Turn+Q.Dice.FRandRange(-24.f,24.f);const C K=Clay::Fair::Party[(N*2+1)%6];Q.Add(T,[=](Batch& M){Tent(M,T,A,K,0xfffdf6);});++N;}
    N=0;for(const P& B:{P(-60,-Y*.42),P(-X+330,Y*.12),P(40,Y*.10),P(-X+380,Y-200),P(X-420,-Y+190),P(-X+180,Y*.45),P(60,-Y+330),P(X-360,Y*.40),P(-X+470,-60)})if(Q.Room(B.X,B.Y,92))
    {
        const V T=Q.At(B.X,B.Y,1);const double A=Turn+Q.Dice.FRandRange(-24.f,24.f);const C K=Clay::Fair::Party[(N+2)%6];const int Seed=N;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);},0);
        for(int I=0;I<(N%2?2:3);++I){auto& W=Q.Visitor(EDuty::Ground,T+FRotator(0,A,0).RotateVector(V(I==2?-46:8,I==2?0:-46+I*78,3)),A+(I==2?0:I?-150:150),5+N*4+I,9*60,20*60);W.Type=N%2?int(Couple):int(Family);W.Seed=N*19+9;W.Member=I;W.Group=N;}++N;
    }
    if(Q.Room(-X+140,Y-150,140))Q.Trade(Q.At(-X+140,Y-150),Turn,SellIce,2,8);
    Q.Fair.Pops.Add(Q.At(0,0,60));
}
}
double UIslandFair::Soil(FVector2D Q)const
{
    using namespace Tide;namespace Path=Clay::Roads;const double Z=Path::Relief(0).At(Q);const FIntPoint T=Cell(Q);const auto* Streets=Scene()->Streets.Get();const auto* Tile0=Streets?Streets->TileAt(T):nullptr;if(!Tile0)return Z+1.5;
    const FVector2D D=(Q-Pt(T))*Unit;bool Road0=FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<Path::Lane;for(int I=0;I<4&&!Road0;++I)if(Tile0->Mask>>I&1){const FVector2D E=Pt(Cardinal[I]);Road0=FVector2D::DotProduct(E,D)>0&&FMath::Abs(E.X*D.Y-E.Y*D.X)<Path::Lane;}
    return Z+Path::Low+(Road0?.4:Path::Rise);
}
