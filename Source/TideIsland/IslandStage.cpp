#include "IslandStage.h"
#include "IslandModules.h"
#include "IslandCrowd.h"
#include "IslandInsideStage.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandFestival.h"
#include "IslandFair.h"
#include "IslandFestivalSite.h"
#include "IslandFx.h"
#include "IslandAvatar.h"
#include "IslandRoads.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandStorm.h"
#include "IslandRegulars.h"
#include "IslandVisitors.h"
#include "Async/ParallelFor.h"
#include "Camera/CameraComponent.h"
#include <algorithm>
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

using namespace Tide;
using namespace Tide::Folk;
using Tide::Clay::Kit::EUse;using Tide::Clay::Kit::FYard;using Tide::Clay::Kit::FDoor;using Tide::Clay::Kit::FLife;using Tide::Clay::Kit::LifeOf;
using Tide::Clay::Noise;
using FBody=FIslandStage::FBody;
using FLot=FIslandStage::FLot;

namespace
{
constexpr double Never=1e9,Pace=50;                      // Pace: distance between two people in a queue, cm
double AngleOf(const P& D){return FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));}
P Towards(double Yaw){const double A=FMath::DegreesToRadians(Yaw);return P(FMath::Cos(A),FMath::Sin(A));}
double Fade(double Dt,double Rate){return 1.-FMath::Exp(-Dt*Rate);}
P Course(const P& A,const P& Else){const double L=A.Size();return L>1e-6?A/L:Else;}
int Hash(int A,int B){return int(Noise(A,B,53)*9973);}
// Somebody does one thing for a while, then the next. Everybody at their own moment.
EAct Pick(std::initializer_list<EAct> From,int Seed,double Time,double Every)
{
    const int Turn=FMath::FloorToInt(Time/Every+Noise(Seed,3,71)*7);
    return From.begin()[FMath::Min(int(From.size())-1,int(Noise(Turn,Seed,77)*From.size()))];
}
bool Idles(EAct A){return A==EAct::Idle||A==EAct::LookAround||A==EAct::Phone||A==EAct::Wait||A==EAct::Stretch;}
int ToYard(double X){return FMath::Clamp(int((X+250)/25),0,FYard::N-1);}
P FromYard(int I){return P(I/FYard::N*25-237.5,I%FYard::N*25-237.5);}

// Cheapest way through the front yard. 1 is something solid, 2 is indoors.
struct FMaze
{
    int Cost[FYard::N*FYard::N];
    static int Toll(const FYard& Y,int I)
    {
        constexpr int N=FYard::N;const int X=I/N,Z=I%N;
        if(Y.Full[I]==1)return 70;
        int Near=0;for(int A=-1;A<=1;++A)for(int B=-1;B<=1;++B)if(X+A>=0&&Z+B>=0&&X+A<N&&Z+B<N&&Y.Full[(X+A)*N+Z+B]==1)Near=A&&B?FMath::Max(Near,2):5;
        return 2+Near+(Y.Full[I]==2?2:0);
    }
    FMaze(const FYard& Y,TConstArrayView<int> From)
    {
        constexpr int N=FYard::N;for(int& C0:Cost)C0=MAX_int32;
        TArray<int,TInlineAllocator<256>> Open;for(int I:From){Cost[I]=0;Open.Add(I);}
        for(int Head=0;Head<Open.Num()&&Head<6000;++Head)
        {
            const int I=Open[Head],X=I/N,Z=I%N;
            for(int K=0;K<8;++K)
            {
                static constexpr int DX[]={1,-1,0,0,1,1,-1,-1},DZ[]={0,0,1,-1,1,-1,1,-1};
                const int A=X+DX[K],B=Z+DZ[K];if(A<0||B<0||A>=N||B>=N)continue;
                const int J=A*N+B,C0=Cost[I]+Toll(Y,J)*(K<4?10:14);if(C0<Cost[J]){Cost[J]=C0;Open.Add(J);}
            }
        }
    }
    int Next(int I)const
    {
        constexpr int N=FYard::N;int Best=I;
        for(int A=-1;A<=1;++A)for(int B=-1;B<=1;++B){const int X=I/N+A,Z=I%N+B;if(X>=0&&Z>=0&&X<N&&Z<N&&Cost[X*N+Z]<Cost[Best])Best=X*N+Z;}
        return Best;
    }
};
bool Passable(const FYard& Y,const P& A,const P& B)
{
    const int Steps=FMath::Max(1,FMath::CeilToInt((B-A).Size()/10));
    for(int I=1;I<Steps;++I){const P Q=FMath::Lerp(A,B,double(I)/Steps);if(Y.Full[FYard::Id(Q.X,Q.Y)]==1)return false;}
    return true;
}
}

// ---------------------------------------------------------------- what a place offers

FLot* FIslandStage::Lot(const FTIPlace& B)
{
    const FLife* Life=LifeOf(B);
    const uint32 Key=1u|HashCombine(HashCombine(uint32(B.Kind*8+B.Turn),uint32(B.Level*4+(B.Hours>0)+2*int(B.Online))),uint32(FMap::Id(B.Cell))*31u+uint32(Life?Life->Uses.Num()+Life->Doors.Num()*100+1:0))^Inside::Stamp(B.Id);
    auto& Slot=Lots.FindOrAdd(B.Id);
    if(!Slot)Slot=MakeUnique<FLot>();
    FLot& L=*Slot;if(L.Key==Key)return &L;
    const TArray<FSeat> Before=MoveTemp(L.Seats);const auto* Bared=Inside::RoomOf(B.Id);
    L=FLot();L.Key=Key;L.Kind=B.Kind;L.Root=LotRoot(Island,B);
    auto Tile=[&](double X,double Y){const V Q=L.Root.TransformPosition(V(X,Y,0));return P(Q.X,Q.Y)/Unit;};
    const double Turn=B.Turn*90.;
    if(Large(B.Kind))
    {
        // Nobody is followed through a hospital or an airport: people go in and come out at the front door.
        const double Edge=-HalfOf(B.Kind).X*Unit;P At(Edge+34,0);
        if(Life)for(const auto& D:Life->Doors)if(!D.Hatch&&D.Out.X<-.5){At=P(D.At.X+26,D.At.Y);break;}
        L.Walls=true;L.Door=Tile(At.X,At.Y);L.DoorYaw=Turn;for(int I=0;I<16;++I)L.Line.Add(Tile(At.X-64-I*43.,At.Y));
        return &L;
    }
    if(Life)
    {
        L.Yard=Bared?Bared->Yard:Life->Yard;
        // Large smooth things leave few marks in the yard map. Nobody stands on a lounger or in the middle of a table.
        for(const auto& U:Life->Uses)if(U.At.Z<34&&(U.What==EUse::Lounge||U.What==EUse::Bean||U.What==EUse::Bench||U.What==EUse::Table))
        {
            const P Along=Towards(U.Yaw),Side(-Along.Y,Along.X);const double Long=U.What==EUse::Lounge?64:U.What==EUse::Bench?14:24,Wide=U.What==EUse::Lounge||U.What==EUse::Table?22:28;
            for(double A=-Long;A<=Long;A+=Long*.25)for(double C0=-Wide;C0<=Wide;C0+=Wide*.5){const P Q=P(U.At.X,U.At.Y)+Along*A+Side*C0;L.Yard.Full[FYard::Id(Q.X,Q.Y)]=1;}
        }
        for(const auto& U:Life->Uses)if(U.At.Z<34&&U.What!=EUse::Table)
        {
            FSeat S;S.At=Tile(U.At.X,U.At.Y);S.Yaw=U.Yaw+Turn;S.High=U.High;S.Floor=L.Root.GetTranslation().Z+FMath::Max(2.,U.At.Z);S.What=U.What;
            (U.What<=EUse::Bean?L.Seats:L.Posts).Add(S);
        }
        // Stools have no back, so they do not say which way they face: towards the middle of the ones around the same table.
        for(auto& Q:L.Seats)if(Q.What==EUse::Stool||Q.What==EUse::HighStool)
        {
            P Mid=P::ZeroVector;int Count=0;double Near=105;
            for(const auto& U:Life->Uses)if(U.What==EUse::Table){const P T=Tile(U.At.X,U.At.Y);const double D=(T-Q.At).Size()*Unit;if(D<Near){Near=D;Mid=T*2;Count=2;}}
            if(!Count)for(const auto& O:L.Seats)if(O.What==Q.What&&(O.At-Q.At).Size()*Unit<118){Mid+=O.At;++Count;}
            if(Count>1&&(Mid/Count-Q.At).Size()>.01)Q.Yaw=AngleOf(Mid/Count-Q.At);
        }
        // Where a waiter fits in between the guests.
        for(const auto& U:Life->Uses)if(U.What==EUse::Table&&U.At.Z<34)
        {
            FSeat S;double Best=44;const P T=Tile(U.At.X,U.At.Y);
            for(int I=0;I<24;++I)
            {
                const P D=Towards(I*15)*(I&1?70:62),Q(U.At.X+D.X,U.At.Y+D.Y);if(FMath::Abs(Q.X)>232||FMath::Abs(Q.Y)>232||L.Yard.Full[FYard::Id(Q.X,Q.Y)])continue;
                const P At=Tile(Q.X,Q.Y);double Room=70;for(const auto& O:L.Seats)Room=FMath::Min(Room,(O.At-At).Size()*Unit);if(Room>Best){Best=Room;S.At=At;}
            }
            if(Best>44){S.Yaw=AngleOf(T-S.At);S.What=EUse::Table;L.Tables.Add(S);}
        }
        const FDoor* Door=nullptr;const FDoor* Hatch=nullptr;
        for(const auto& D:Life->Doors){L.Walls|=!D.Hatch;if(D.Out.X>-.5)continue;if(D.Hatch){if(!Hatch||D.Wide>Hatch->Wide)Hatch=&D;}else if(!Door||D.Wide>Door->Wide)Door=&D;}
        for(const auto* D:{Door,Hatch})if(D)for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J){auto& F=L.Yard.Full[FYard::Id(D->At.X+I*25,D->At.Y+J*25)];if(!D->Hatch||I<0)F=0;}
        // Shops are lower than the people in them. Behind the counter nobody sees the feet, so everybody stands low enough to stay under the roof.
        for(auto& S:L.Posts)if(S.What!=EUse::Stove&&(Door||Hatch)){const V Q=L.Root.InverseTransformPosition(V(S.At.X*Unit,S.At.Y*Unit,0));if(L.Yard.Full[FYard::Id(Q.X,Q.Y)]==2||Door&&(Q-Door->At).X*-Door->Out.X>20)S.Lintel=L.Root.GetTranslation().Z+(Door?Door->Top:Hatch->Top)+26;}
        // The queue starts where things are sold and finds its own way past the tables to the street.
        const FDoor* Till=Hatch?Hatch:Door;
        if(Till)
        {
            const P Head(Till->At.X+Till->Out.X*44,Till->At.Y+Till->Out.Y*44);
            if(Hatch)
            {
                FSeat S;S.Lintel=L.Root.GetTranslation().Z+Hatch->Top-9;S.At=Tile(Hatch->At.X-Hatch->Out.X*40,Hatch->At.Y-Hatch->Out.Y*40);S.Yaw=AngleOf(P(Hatch->Out.X,Hatch->Out.Y))+Turn;S.What=EUse::Till;S.Floor=L.Root.GetTranslation().Z+8;
                L.Posts.RemoveAll([](const FSeat& X){return X.What==EUse::Till;});L.Posts.Insert(S,0);
            }
            TArray<int> Edge;for(int J=1;J<FYard::N-1;++J)if(!L.Yard.Full[J])Edge.Add(J);
            const FMaze M(L.Yard,Edge);TArray<P> Way;if(Bared)for(const P& Q:Bared->Line)Way.Add(P(Q.X,Q.Y*Bared->Y));if(Way.IsEmpty())Way.Add(Head);int I=FYard::Id(Way.Last().X,Way.Last().Y);
            for(int Guard=0;Guard<90&&M.Cost[I]>0;++Guard){const int J=M.Next(I);if(J==I)break;I=J;Way.Add(FromYard(I));}
            // Out on the pavement the line turns and runs along the street.
            const double Bend=Way.Last().Y>0?-1:1;Way.Add(P(-287,Way.Last().Y));Way.Add(P(-296,Way.Last().Y+Bend*40));Way.Add(P(-296,Bend*560));
            for(int Pass=0;Pass<2;++Pass)for(int K=1;K+1<Way.Num();++K)Way[K]=(Way[K-1]+Way[K]*2+Way[K+1])/4;
            double Left=0;P Last=Way[0];L.Line.Add(Tile(Last.X,Last.Y));
            for(int K=1;K<Way.Num()&&L.Line.Num()<26;++K)
            {
                P A=Way[K-1];const double Pace0=Bared?43.:Pace;double Long=(Way[K]-A).Size(),At=Pace0-Left;
                while(At<=Long&&L.Line.Num()<26){const P Q=FMath::Lerp(A,Way[K],At/Long);L.Line.Add(Tile(Q.X,Q.Y));At+=Pace0;}
                Left=FMath::Fmod(Left+Long,Pace0);
            }
            if(Door){L.Door=Tile(Door->At.X-Door->Out.X*26,Door->At.Y-Door->Out.Y*26);L.DoorYaw=AngleOf(-P(Door->Out.X,Door->Out.Y))+Turn;}
            else {L.Door=Tile(Head.X,Head.Y);L.DoorYaw=AngleOf(-P(Till->Out.X,Till->Out.Y))+Turn;}
        }
        if(Bared)Fit(B,L);
        for(auto& Q:L.Seats)for(const auto& Old:Before)if(Old.By&&(Old.At-Q.At).SizeSquared()<1e-5){Q.By=Old.By;break;}   // nobody has to get up because the roof goes
    }
    if(B.Kind==Park){FSeat S;S.What=EUse::Bench;S.High=37;S.Floor=L.Root.GetTranslation().Z+5;for(double Y:{-30.,30.}){S.At=Tile(61,-128+Y);S.Yaw=180+Turn;L.Seats.Add(S);S.At=Tile(128+Y,45);S.Yaw=90+Turn;L.Seats.Add(S);}}
    if(L.Door.IsZero()){L.Door=Tile(-150,0);L.DoorYaw=Turn;}
    if(B.Kind==Garden)
    {
        // Nobody walks on the flowers, one looks at them from the edge.
        const bool Round=(B.Id&3)==0;
        for(int Side=0;Side<4;++Side)for(int I=-2;I<=2;++I)
        {
            const P In=-Towards(Side*90+(Round?I*15:0)),Q=Round?In*-236:In*-241+P(-In.Y,In.X)*double(I*54);
            FSeat S;S.At=Tile(Q.X,Q.Y);S.Yaw=AngleOf(In)+Turn;L.Rim.Add(S);L.Open.Add(S.At);
        }
        return &L;
    }
    // Free ground in front, in pairs that can talk to each other.
    struct FFree {P At;double Rank;};TArray<FFree> Free;
    for(int I=0;I<FYard::N*FYard::N;++I)if(FMaze::Toll(L.Yard,I)<=4&&!L.Yard.Full[I])
    {
        const P Q=FromYard(I);if(FMath::Abs(Q.Y)>232)continue;
        if(Life&&L.Walls&&Q.X>-20)continue;
        Free.Add({Q,Noise(I,B.Id,9)+(Q.X>0?1.5:0)+FMath::Max(0.,FMath::Abs(Q.X+150)-60)*.004});
    }
    Free.Sort([](const FFree& A,const FFree& C0){return A.Rank<C0.Rank;});
    TArray<P> Taken;
    for(const auto& F:Free)
    {
        if(Taken.Num()>=24)break;
        bool Room=true;for(const P& Q:Taken)Room&=(Q-F.At).Size()>105;for(const P& Q:L.Line)Room&=(Q-Tile(F.At.X,F.At.Y)).Size()*Unit>60;
        if(!Room)continue;
        Taken.Add(F.At);
        const FFree* Mate=nullptr;for(const auto& G:Free){const double D=(G.At-F.At).Size();if(D<56||D>84)continue;bool Fine=true;for(int K=0;K+1<Taken.Num();++K)Fine&=(Taken[K]-G.At).Size()>90;if(Fine){Mate=&G;break;}}
        if(Mate)Taken.Add(Mate->At);
    }
    for(const P& Q:Taken)L.Open.Add(Tile(Q.X,Q.Y));
    return &L;
}
const FLot* FIslandStage::Under(const P& At)const
{
    const FIntPoint T=Cell(At);if(!FMap::Inside(T)||!Plots.IsValidIndex(FMap::Id(T)))return nullptr;
    const int Id=Plots[FMap::Id(T)];const auto* L=Id>0?Lots.Find(Id):nullptr;return L?L->Get():nullptr;
}
double FIslandStage::Paving(const P& At)const
{
    namespace Way=Clay::Roads;
    const FIntPoint T=Cell(At);const auto* Tile=Streets?Streets->TileAt(T):nullptr;if(!Tile)return Way::Low+Way::Rise;
    const P Q=(At-Pt(T))*Unit;bool Road=FMath::Max(FMath::Abs(Q.X),FMath::Abs(Q.Y))<Way::Lane;
    for(int I=0;I<4&&!Road;++I)if(Tile->Mask>>I&1){const P D(Cardinal[I].X,Cardinal[I].Y);Road=(D|Q)>0&&FMath::Abs(D.X*Q.Y-D.Y*Q.X)<Way::Lane;}
    return Way::Low+(Road?.4:Way::Rise);
}
double FIslandStage::Floor(const P& At)const
{
    const FIntPoint T=Cell(At);const double Z=WalkHeight(Island,At);
    if(!FMap::Inside(T)||!Plots.IsValidIndex(FMap::Id(T))||!Plots[FMap::Id(T)])return Z+1.5;
    if(Plots[FMap::Id(T)]<0)return Z+Paving(At);
    const auto* L=Under(At);if(!L||!L->Yard.N||Large(L->Kind))return Z+6;
    const V Q=L->Root.InverseTransformPosition(V(At.X*Unit,At.Y*Unit,0));
    int High=0;for(int A=0;A<2&&!High;++A)for(int X=-A;X<=A;++X)for(int Y=-A;Y<=A;++Y)High=FMath::Max(High,int(L->Yard.Floor[FYard::Id(Q.X+X*25,Q.Y+Y*25)]));
    return High?FMath::Max(L->Root.GetTranslation().Z+High,Z+1.):Z+5;
}

// ---------------------------------------------------------------- walking

void FIslandStage::Route(FBody& B,const P& To,const FLot* L)const
{
    B.Trail.Reset();P From=B.At;
    if(const auto* Out=Under(From);Out&&Out->Bare&&Out!=L&&Out->Way.Num()&&Out->Within(From))
    {
        // Out of an open room through its door, not through its walls.
        FBody Step;Step.At=From;Route(Step,Out->Way.Last(),Out);B.Trail.Append(Step.Trail);From=Out->Way.Last();
    }
    if((To-From).Size()>1.9&&Captain)
    {
        // Longer ways go along the streets.
        const auto& Map=Captain->Game.Map();const FIntPoint A=Map.Walk(Cell(From))?Cell(From):Map.Approach(Cell(From),Cell(To)),Z=Map.Walk(Cell(To))?Cell(To):Map.Approach(Cell(To),A);
        for(const auto& Next:Map.Path(A,Z)){const P At=Pt(Next);const double Far=(At-From).Size();if(Far<.05)continue;B.Trail.Add(Streets?Streets->OnFoot(At,(At-From)/Far,B.Seed):At);From=At;}
        if(B.Trail.Num())From=B.Trail.Last();
    }
    if(L&&L->Key)
    {
        auto Local=[&](const P& Q){const V A=L->Root.InverseTransformPosition(V(Q.X*Unit,Q.Y*Unit,0));return P(A.X,A.Y);};
        const P A=Local(From),Z=Local(To);
        const P In(FMath::Clamp(A.X,-245.,245.),FMath::Clamp(A.Y,-245.,245.));
        if(!Passable(L->Yard,In,Z))
        {
            const int Goal=FYard::Id(Z.X,Z.Y);const FMaze M(L->Yard,MakeArrayView(&Goal,1));
            TArray<P,TInlineAllocator<64>> Way;int I=FYard::Id(In.X,In.Y);Way.Add(In);
            for(int Guard=0;Guard<90&&I!=Goal;++Guard){const int J=M.Next(I);if(J==I)break;I=J;Way.Add(FromYard(I));}
            Way.Add(Z);
            // Pull the string: skip every corner that is not needed.
            for(int K=0;K+1<Way.Num();)
            {
                int Far=K+1;for(int J=Way.Num()-1;J>K+1;--J)if(Passable(L->Yard,Way[K],Way[J])){Far=J;break;}
                K=Far;if(K+1<Way.Num()){const V Q=L->Root.TransformPosition(V(Way[K].X,Way[K].Y,0));B.Trail.Add(P(Q.X,Q.Y)/Unit);}
            }
        }
    }
    B.Trail.Add(To);
}
void FIslandStage::Go(FBody& B,const P& To,double Face,EAct Act,const FLot* L)
{
    B.Then=Act;B.Face=Face;B.Lintel=0;
    if((To-B.Goal).SizeSquared()<.0005)return;
    Stand(B);B.Goal=To;B.Cruise=FMath::Min(B.Cruise,250.);Route(B,To,L);
}
void FIslandStage::Stand(FBody& B)
{
    if(!B.Sits)return;
    B.Sits=false;for(auto& L:Lots)for(auto& S:L.Value->Seats)if(S.By==B.Key)S.By=0;
}
bool FIslandStage::Sit(FBody& B,FLot& L,EAct Act,const P* Near,int Only)
{
    // On a deck chair everybody lies down.
    if(B.Sits){for(const auto& S:L.Seats)if(S.By==B.Key){if(Only>=0&&int(S.What)!=Only)return false;B.Then=S.What==EUse::Lounge&&Act!=EAct::SitPhone?EAct::Lounge:Act;return true;}Stand(B);B.Goal=P(Never,Never);}
    FSeat* Best=nullptr;double Least=Never;const P From=Near?*Near:B.At;
    for(auto& S:L.Seats)if(!S.By&&(Only<0||int(S.What)==Only)){const double D=(S.At-From).Size()+Noise(B.Seed,int(S.At.X*50),5)*(Near?.05:.25);if(D<Least){Least=D;Best=&S;}}
    if(!Best)return false;
    const P Way=Best->What==EUse::Lounge?Towards(Best->Yaw+(B.Seed&1?90:-90))*(46./Unit):Towards(Best->Yaw)*(Best->What==EUse::HighStool?24./Unit:27./Unit);
    B.Goal=P(Never,Never);Go(B,Best->At+Way,Best->Yaw,Act,&L);
    if(Best->What==EUse::Lounge&&Act!=EAct::SitPhone)B.Then=EAct::Lounge;
    Best->By=B.Key;B.Seat=*Best;B.Sits=true;
    return true;
}
bool FIslandStage::Nap(FBody& B,FLot& L)
{
    if(B.Sits){for(const auto& S:L.Seats)if(S.By==B.Key){B.Then=B.Now==EAct::Nap||B.Then==EAct::Nap?EAct::Nap:B.Then;return true;}Stand(B);B.Goal=P(Never,Never);}
    for(auto& A:L.Seats)if(!A.By&&A.What==EUse::Bench)for(auto& C0:L.Seats)if(&C0!=&A&&!C0.By&&C0.What==EUse::Bench&&FMath::Abs(FMath::FindDeltaAngleDegrees(A.Yaw,C0.Yaw))<5)
    {
        const double Gap=(A.At-C0.At).Size()*Unit;if(Gap<36||Gap>86)continue;
        const P Mid=(A.At+C0.At)*.5;B.Goal=P(Never,Never);Go(B,Mid+Towards(A.Yaw)*(27./Unit),A.Yaw,EAct::Nap,&L);
        A.By=C0.By=B.Key;B.Seat=A;B.Seat.At=Mid;B.Sits=true;return true;
    }
    return false;
}
void FIslandStage::Inside(FBody& B,const FLot* L)
{
    if(!L||!L->Walls){B.Away=true;return;}
    Go(B,L->Door,L->DoorYaw,EAct::Idle,L);
    if(B.Trail.IsEmpty()&&(B.At-L->Door).Size()<.05)B.Away=true;
}
int FIslandStage::Stretch(const FLot& L,const P& From,int Count,int64 Own)const
{
    // The side they come from, and there where nobody stands yet.
    const int Wide=L.Rim.Num()/4;int Best=0;double Least=Never;Count=FMath::Clamp(Count,1,Wide);
    for(int I=0;I+Count<=L.Rim.Num();++I)if(I/Wide==(I+Count-1)/Wide)
    {
        double Cost0=(L.Rim[I+Count/2].At-From).Size()*1.5+Noise(int(Own>>4&0xffff),I,31)*.3;
        for(int K=0;K<Count;++K)
        {
            const P At=L.Rim[I+K].At;
            for(const auto& Q:Parties)for(const auto& O:Q.Value.Who)if(O.Key>>4!=Own>>4&&(O.Goal-At).SizeSquared()<.006)Cost0+=2;
            for(const auto& O:Residents)if(O.Value.Key!=Own&&(O.Value.Goal-At).SizeSquared()<.006)Cost0+=2;
        }
        if(Cost0<Least){Least=Cost0;Best=I;}
    }
    return Best;
}
void FIslandStage::Move(FBody& B,double Dt)
{
    if(B.Down>0)return;                                  // first get up
    double Left=0;{P A=B.At;for(const P& Q:B.Trail){Left+=(Q-A).Size()*Unit;A=Q;}}
    double Want=0;
    if(Left>1.5)
    {
        const double Lag=FMath::Max(70.,B.Cruise*.52);
        Want=B.Cruise*(Left>Lag?1+(Left-Lag)/Lag*.75:FMath::Lerp(.82,1.,Left/Lag));
        Want=FMath::Max(FMath::Min(Want,FMath::Sqrt(2*700*Left)+10),42.);
    }
    B.Speed+=(Want-B.Speed)*Fade(Dt,Want>B.Speed?6.5:11.);
    if(Left<=1.5&&B.Speed<9)B.Speed=0;
    double Step=B.Speed*Dt/Unit;
    while(B.Trail.Num()>1&&(B.Trail[0]-B.At).Size()<FMath::Max(.055,B.Speed*.00022))B.Trail.RemoveAt(0);
    if(B.Trail.Num())
    {
        const P D=B.Trail[0]-B.At;const double Far=D.Size();
        if(Far<=FMath::Max(Step,.0015)){B.At=B.Trail[0];B.Trail.RemoveAt(0);}
        else
        {
            const double Aim=AngleOf(D),Off=FMath::FindDeltaAngleDegrees(B.Way,Aim);
            if(B.Speed<30)B.Way=Aim;else B.Way+=Off*Fade(Dt,FMath::Max(9.,B.Speed/34.));
            const double Straight=1-FMath::SmoothStep(.05,.22,Far)+(FMath::Abs(Off)>75?.6:0);
            const P Go0=Course(FMath::Lerp(Towards(B.Way),D/Far,FMath::Clamp(Straight,0.,1.)),D/Far);
            B.At+=Go0*FMath::Min(Step*(FMath::Abs(Off)>60?.55:1.),Far);
        }
    }
    B.Phase+=B.Speed/B.Height()*Dt/StrideAt(B.Speed/B.Height(),B.Look.Legs).Length;
}
void FIslandStage::Follow(FBody& B,const P& To,double Speed,double Dt)
{
    // Stays with a place that moves itself: a spot in the group.
    B.Trail.Reset();B.Goal=P(Never,Never);
    if(B.Down>0)return;
    const P Gap=(To-B.At)*Unit;const double Far=Gap.Size();
    if(Far>1500){B.At=To;B.Speed=0;return;}
    const double Want=Far<2?0:FMath::Min(Far*3.2,FMath::Max(Speed*1.55,170.));
    B.Speed+=(Want-B.Speed)*Fade(Dt,8.);if(Want<=0&&B.Speed<12){B.Speed=0;return;}
    if(Far>1e-3)
    {
        const double Aim=AngleOf(Gap),Off=FMath::FindDeltaAngleDegrees(B.Way,Aim);
        if(B.Speed<30)B.Way=Aim;else B.Way+=Off*Fade(Dt,10.);
        B.At+=Course(FMath::Lerp(Towards(B.Way),Gap/Far,1-FMath::SmoothStep(10.,45.,Far)),Gap/Far)*FMath::Min(B.Speed*Dt,Far)/Unit;
    }
    B.Phase+=B.Speed/B.Height()*Dt/StrideAt(B.Speed/B.Height(),B.Look.Legs).Length;
}
void FIslandStage::Settle(FBody& B,double Dt)
{
    const bool Here=B.Trail.IsEmpty()&&B.Speed<20;
    // Down onto the seat and up again.
    if(B.Sits&&Here&&FMath::Abs(FMath::FindDeltaAngleDegrees(B.Yaw,B.Seat.Yaw))<30)B.Down=FMath::Min(1.,B.Down+Dt/.48);
    else if(!B.Sits&&B.Down>0)B.Down=FMath::Max(0.,B.Down-Dt/.36);
    const double Low=FMath::SmoothStep(0.,1.,B.Down);
    const P Was=B.Flow;B.Flow=B.Down>0?FMath::Lerp(B.At,B.Seat.At,Low):B.At;(void)Was;
    // Which way to look.
    const bool Goes=B.Speed>34;
    const double Aim=B.Down>0?B.Seat.Yaw:Goes?B.Way:B.Face<Never?B.Face:B.Yaw;
    const double Off=FMath::FindDeltaAngleDegrees(B.Yaw,Aim);
    const double Turn=Goes?Off*Fade(Dt,10.):FMath::Clamp(Off*Fade(Dt,7.),-Dt*330,Dt*330);
    B.Yaw=FRotator::NormalizeAxis(B.Yaw+Turn);
    const double Rate=Dt>0?Turn/Dt:0;
    B.Bank+=(FMath::Clamp(Goes?Rate*.055:0,-9.,9.)-B.Bank)*Fade(Dt,7.);
    const double Steps=!Goes&&B.Down<=0?FMath::SmoothStep(35.,150.,FMath::Abs(Rate)):0;
    B.Shuffle+=(Steps-B.Shuffle)*Fade(Dt,9.);if(B.Shuffle>.02&&!Goes)B.Phase+=Dt*1.7*B.Shuffle;
    // Luggage stands next to its owner until they move on.
    if(B.Case&&Here&&B.Size>.5)
    {
        if(!B.Put)
        {
            B.Put=true;B.PutSize=0;B.PutYaw=B.Sits?B.Seat.Yaw:B.Face<Never?B.Face:B.Yaw;const P Ahead=Towards(B.PutYaw),Side(-Ahead.Y,Ahead.X);const auto* L=Under(B.At);
            for(const P& Q:{Side*-43-Ahead*4,Side*43-Ahead*4,Ahead*-44,Side*-43-Ahead*4})
            {
                B.PutAt=B.At+Q/Unit;if(!L)break;
                const V In=L->Root.InverseTransformPosition(V(B.PutAt.X*Unit,B.PutAt.Y*Unit,0));if(!L->Yard.Full[FYard::Id(In.X,In.Y)])break;
            }
        }
        B.PutSize=FMath::Min(1.,B.PutSize+Dt/.2);
    }
    else B.Put=false;
    // Feet on whatever is there. Seats bring their own floor.
    if((B.At-B.Stood).SizeSquared()>4e-5||(Beat+B.Seed)%90==0){B.Stood=B.At;B.Ground=Floor(B.At);}
    const double Stood=B.Lintel>0&&B.Trail.IsEmpty()?FMath::Min(B.Ground,B.Lintel-6-190*B.Height()):B.Ground;   // the sill hides that they stand lower
    const double Z=B.Down>0?FMath::Lerp(B.Ground,B.Seat.Floor,Low):Stood;
    B.Feet=B.Feet==0||FMath::Abs(B.Feet-Z)>120?Z:B.Feet+(Z-B.Feet)*Fade(Dt,B.Lintel>0?5.:13.);
    B.Size=FMath::Clamp(B.Size+(B.Away?-Dt/.2:Dt/.28),0.,1.);
    B.Pop=FMath::Max(0.,B.Pop-Dt/.42);
    EAct Next=Here||B.Down>0?B.Then:EAct::Idle;
    if(Weather==Heat&&B.Down<=0&&Idles(Next)&&FMath::Frac(Time/19.+Noise(B.Seed,6,19))<.42)Next=EAct::FanSelf;
    if(Next!=B.Now&&!(B.Down>0&&!B.Sits)){B.Now=Next;B.Began=Time;B.Ease=-1;}      // -1: remember where the body was, see Perform
}

// ---------------------------------------------------------------- the body itself. Runs on many threads, touches only its own figure

static void Arm(FPose& Q,int S,const V& To,double Elbow,double Pitch,double Roll,double Grip,double Much=1)
{
    // Point given on the resting figure, like the poses do.
    static const V Wrist[2]={V(1.5,-30.5,66),V(1.5,30.5,66)};const int J=S<0?HandLX:HandRX;const V D=To-Wrist[S>0];const float T=float(Much);
    auto Set=[&](int K,double X){Q.J[J+K]+=(float(X)-Q.J[J+K])*T;};
    Set(0,D.X);Set(1,S*D.Y);Set(2,D.Z);Set(3,Elbow);Set(4,Pitch);Set(5,Roll);Set(6,0);Set(7,Grip);
}
// What the arm does while the hand is full, on the way or standing about.
static void Burden(FPose& Q,int S,EHold What,double Time,int Seed,double Beat)
{
    auto Have=[&](double Pitch=0,double Roll=0,double Yaw=0,double Along=0){(S<0?Q.Left:Q.Right)=What;const int J=S<0?ThingLPitch:ThingRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=float(Yaw);Q.J[J+3]=float(Along);};
    const double Sway=FMath::Sin(Beat*2*PI)*1.6;
    switch(What)
    {
    case EHold::None:return;
    case EHold::Tea:case EHold::Coffee:case EHold::Beer:case EHold::IceCream:case EHold::Skewer:case EHold::Lolly:
    {
        const double X=FMath::Frac(Time/7.+Noise(Seed,4,15)),K=FMath::SmoothStep(.55,.62,X)*(1-FMath::SmoothStep(.76,.84,X));
        Arm(Q,S,FMath::Lerp(V(19.5,S*21,91+Sway),V(24.5,S*11,121.5),K),FMath::Lerp(5.,30.,K),88,18,1);Have(FMath::Lerp(4.,-15.,K));
        if(K>.5){Q[HeadPitch]+=6;Q[Mirth]*=.4f;}
        break;
    }
    case EHold::Phone:Arm(Q,S,V(18.5,S*12,97+Sway),6,128,12,1);Have(32,0,18);Q[HeadPitch]+=20;Q[GazeZ]=-1;break;
    case EHold::Umbrella:Arm(Q,S,V(15,S*17,97+Sway*.5),6,86,10,1);Have(5,0,0);break;
    case EHold::Flag:Arm(Q,S,V(14,S*25,112+Sway),20,96,0,1);Have(4,0,0);break;
    case EHold::Rod:Arm(Q,S,V(13,S*19,97),6,96,0,1);Have(-52,0,-4);break;
    case EHold::Gimbal:Arm(Q,S,V(30,S*13,110+Sway*.4),12,92,0,1);Have(0);break;
    case EHold::Board:Arm(Q,S,V(3,S*33,70),4,10,0,.4);Have(0,0,0);break;
    case EHold::Trolley:Arm(Q,S,V(-11,S*30,66),0,26,0,0);Have(-Sway*.6);break;
    case EHold::ShopBag:case EHold::PaperBag:case EHold::Bucket:case EHold::Speaker:case EHold::WaterCan:Arm(Q,S,V(2+Sway*2.4,S*32,67),2,8,0,0,.85);Have(-Sway*3);break;
    case EHold::Balloon:Arm(Q,S,V(13,S*22,96+Sway),8,90,0,1);Have(-Sway*2-4);break;
    case EHold::Laptop:case EHold::Tablet:case EHold::Book:case EHold::Clipboard:Arm(Q,S,V(7,S*27,80),18,30,60,.6);Have(20,0,80);break;
    case EHold::Box:for(int E:{-1,1})Arm(Q,E,V(22,E*13.4,88+Sway*.5),16,80,0,1);Q[RibPitch]-=5;Have();break;
    default:Arm(Q,S,V(16,S*22,86+Sway),6,80,0,1);Have(20);break;
    }
}
void FIslandStage::Perform(FBody& B,double Dt)const
{
    if(B.Size<=0)return;
    const double Tall=B.Height(),Quick=B.Speed/Tall,Go0=FMath::SmoothStep(12.,85.,Quick);
    const double T=Calm?Time*.6:Time;
    const bool Solo=B.Now>=EAct::Chop;                   // runs once from 0 to 1
    FPose Q=Act(B.Now,Solo?(Time-B.Began)/.66:T,B.Seed);
    if(B.Down>0)
    {
        Perch(Q,B.Look,B.Seat.High/B.Small,B.Now);
        if(B.Down<1){FPose Up=Act(EAct::Idle,T,B.Seed);Up[HipPitch]=float(16*FMath::Sin(PI*B.Down));Up[RibPitch]+=float(18*FMath::Sin(PI*B.Down));Up.Left=Up.Right=EHold::None;Up.Blend(Q,float(FMath::SmoothStep(0.,1.,B.Down)));Up.Left=Q.Left;Up.Right=Q.Right;Q=Up;}
    }
    if(B.Now==EAct::Serve&&B.Hand==EHold::Tray)Q.Right=EHold::Tray;
    const bool Free=Q.Left==EHold::None&&Q.Right==EHold::None&&B.Down<=0&&!(B.Now>=EAct::Serve);
    if(Free&&Go0<1&&(B.Hand!=EHold::None||B.Other!=EHold::None)&&B.Now!=EAct::Wave&&B.Now!=EAct::Cheer&&B.Now!=EAct::Clap){Burden(Q,1,B.Hand,Time,B.Seed,0);Burden(Q,-1,B.Other,Time,B.Seed+1,0);}
    if(Go0>0)
    {
        const double Hop=B.Look.Tall<.8f&&!Calm?1.:0.;
        FPose W=Walk(B.Phase,Quick,Hop,Calm?0:B.Bank);
        W[HeadYaw]+=Q[HeadYaw]*.5f;W[EyesClosed]=Q[EyesClosed];W[GazeY]=Q[GazeY];W[Mirth]=.6f;
        if(B.Now==EAct::Carry)Burden(W,1,EHold::Box,Time,B.Seed,B.Phase);
        else {Burden(W,1,B.Case?EHold::Trolley:B.Hand,Time,B.Seed,B.Phase);Burden(W,-1,B.Other,Time,B.Seed+1,B.Phase);}
        if(B.Link)
        {
            const double Swing=FMath::Sin(B.Phase*2*PI)*3;
            if(B.Lead>0)Arm(W,B.Link,V(5+Swing,B.Link*18,104),4,150,0,1);else Arm(W,B.Link,V(4+Swing,B.Link*31,67),2,10,0,0);
        }
        const EHold L0=Go0>.45?W.Left:Q.Left,R0=Go0>.45?W.Right:Q.Right;
        Q.Blend(W,float(Go0));Q.Left=L0;Q.Right=R0;
    }
    if(B.Shuffle>.02&&Go0<1)
    {
        const double Up=B.Shuffle*(1-Go0);
        for(int S:{-1,1}){const double L0=FMath::Max(0.,FMath::Sin(2*PI*B.Phase+(S>0?PI:0)));const int J=S<0?FootLX:FootRX;Q.J[J+2]+=float(L0*6*Up);Q.J[J+3]+=float(L0*20*Up);Q.J[J+4]+=float((L0-.4)*18*Up);}
        Q[HipZ]+=float(FMath::Abs(FMath::Sin(2*PI*B.Phase))*1.6*Up);
    }
    if(B.Blue)
    {
        // Has made up their mind to go, and is not happy about it.
        Q[Mirth]=-.85f;Q[EyesHappy]=0;Q[BrowUp]=.8f;Q[HeadPitch]+=B.Now==EAct::Phone?0.f:9.f;Q[RibPitch]+=4;Q[GazeZ]=-.8f;if(Go0>.5){Q[HeadPitch]+=4;Q[RibPitch]+=3;}
    }
    if(B.Sour){Q[Mirth]=-1;Q[EyesHappy]=0;Q[BrowUp]=-1;Q[HeadPitch]+=7;Q[RibPitch]+=6;Q[GazeZ]=-.4f;}
    // Weather. Umbrellas up, faces out of the wind, hands busy with a fan.
    if(Weather==Showers&&(!Snows||B.Seed%4==0)&&!B.Dry&&B.Down<=0&&B.Now<EAct::Serve&&!(B.Now>=EAct::Wave&&B.Now<=EAct::Selfie)&&B.Hand!=EHold::Board&&B.Hand!=EHold::Flag&&B.Look.Hat!=EHat::Hood&&B.Key>1)
    {
        const EHold Keep=Q.Right==EHold::Umbrella?EHold::None:Q.Right;
        Burden(Q,1,EHold::Umbrella,Time,B.Seed,B.Phase);if(Q.Left==EHold::None&&Keep>=EHold::Tea&&Keep<=EHold::Bucket)Burden(Q,-1,Keep,Time,B.Seed+1,B.Phase);
    }
    if(Weather==Gale&&B.Down<=0)
    {
        // The same gusts that bend the trees, and from the same side.
        const double Hard=Storm?1.32:1.,Shiver=Calm?0:2.2*FMath::Sin(Time*2.3+B.Seed)+1.2*FMath::Sin(Time*5.1+B.Seed),Gust=Hard*(8+22*(Breath-1)+Shiver),Head=FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Lee,B.Yaw));
        Q[HipPitch]-=float(Gust*FMath::Cos(Head)*.7);Q[RibPitch]-=float(Gust*FMath::Cos(Head)*.4);Q[HipRoll]+=float(Gust*FMath::Sin(Head)*.7);Q[HeadPitch]+=9;Q[HairPitch]+=float(-Gust*2.6*FMath::Cos(Head));Q[HairRoll]+=float(Gust*2.6*FMath::Sin(Head));Q[EyesClosed]=FMath::Max(Q[EyesClosed],.45f);Q[Mirth]=-.3f;
        if(B.Look.Hat==EHat::Cap||B.Look.Hat==EHat::Bucket)if(Q.Right==EHold::None)Arm(Q,1,V(12,16,162),40,170,30,1);
        // Straight into a real storm: one arm in front of the face.
        if(Storm&&FMath::Cos(Head)<-.2&&Q.Right==EHold::None&&B.Now<EAct::Chop)Arm(Q,1,V(31,3,150+2*FMath::Sin(Time*3.7)),46,150,74,1,.92);
    }
    // Somebody close by turns their head to the boss.
    if(B.Key>1&&B.Down<1&&Go0<.5&&Captain&&Captain->Afoot()&&(Idles(B.Now)||B.Now==EAct::Impatient))
    {
        const P D=Captain->Game.S.Player-B.Flow;const double Near=1-FMath::SmoothStep(.55,.95,D.Size()),Off=FMath::FindDeltaAngleDegrees(B.Yaw,AngleOf(D));
        if(Near>0&&FMath::Abs(Off)<95){const float K=float(Near*.85);Q[HeadYaw]+=(float(FMath::Clamp(Off,-62.,62.))-Q[HeadYaw])*K;Q[HeadPitch]*=1-K;Q[GazeY]*=1-K;Q[BrowUp]+=.5f*K;if(!B.Blue)Q[Mirth]=FMath::Max(Q[Mirth],.8f*K);}
    }
    Q[Squash]+=float(FMath::Sin(B.Pop*PI*3)*B.Pop*(Calm?0:1));
    // From one thing to the next without a jump: carry the difference along and let it fade.
    if(B.Ease<0){for(int I=0;I<JointCount;++I)B.Left.J[I]=B.Shown.J[I]-Q.J[I];B.Ease=B.Size<.05?0:1;}
    if(B.Ease>0)
    {
        const float K=float(FMath::SmoothStep(0.,1.,B.Ease));for(int I=0;I<JointCount;++I)if(I!=EyesClosed&&I!=EyesHappy&&I!=Talking)Q.J[I]+=B.Left.J[I]*K;
        B.Ease=FMath::Max(0.,B.Ease-Dt/.34);
    }
    B.Shown=Q;
}

// ---------------------------------------------------------------- residents

// What the job looks like, at the counter or out in the yard.
static EAct JobAct(int Kind,EUse What,int Rank,int Seed,double Time)
{
    if(What==EUse::Stove)return Kind==Kitchen?EAct::Wok:EAct::Grill;
    if(What==EUse::Desk)return Kind==Loom?EAct::Type:Pick({EAct::Hammer,EAct::Hammer,EAct::Check},Seed,Time,11);
    switch(Kind)
    {
    case JuiceBar:return Rank%2?Pick({EAct::Shake,EAct::Serve},Seed,Time,9):Pick({EAct::Serve,EAct::Serve,EAct::Shake},Seed,Time,8);
    case Bakery:return Pick({EAct::Knead,EAct::Serve,EAct::Serve},Seed,Time,9);
    case Cafe:case GiftShop:case SurfShop:case Cinema:return Pick({EAct::Serve,EAct::Type,EAct::Serve},Seed,Time,8);
    case Kitchen:return Rank==0?EAct::Serve:EAct::Wok;
    case Barbecue:return Rank==0?EAct::Grill:EAct::Serve;
    case Market:case Inn:case Hotel:case Hall:case Station:case ParcelStation:return Pick({EAct::Type,EAct::Serve,EAct::Type},Seed,Time,9);
    case Clinic:return EAct::Nurse;
    case School:case Museum:return EAct::Teach;
    default:return Pick({EAct::Check,EAct::Type},Seed,Time,10);
    }
}
static EAct YardAct(int Kind,int Seed,double Time)
{
    switch(Kind)
    {
    case Farm:case Greenhouse:case Orchard:return Pick({EAct::Hoe,EAct::Water,EAct::Check,EAct::Hoe},Seed,Time,10);
    case Ranch:case Coop:return Pick({EAct::Water,EAct::Sweep,EAct::Check},Seed,Time,10);
    case Hive:case Park:case Garden:return Pick({EAct::Water,EAct::Check,EAct::Sweep},Seed,Time,10);
    case Workshop:return Pick({EAct::Hammer,EAct::Check,EAct::Hammer},Seed,Time,10);
    case Well:case Solar:case Wind:case Mast:return Pick({EAct::Drill,EAct::Check,EAct::Check},Seed,Time,10);
    case Beach:return Pick({EAct::Guard,EAct::LookAround,EAct::Point},Seed,Time,9);
    case Kitchen:case Cafe:case Barbecue:return Pick({EAct::Sweep,EAct::Serve,EAct::Check},Seed,Time,10);
    case School:case Museum:return Pick({EAct::Teach,EAct::Point,EAct::Teach},Seed,Time,9);
    case Clinic:return EAct::Nurse;
    case Ferris:case Station:return Pick({EAct::Guard,EAct::Check,EAct::Point},Seed,Time,9);
    default:return Pick({EAct::Check,EAct::Sweep,EAct::Stack},Seed,Time,10);
    }
}
// Places where the staff also works out front, so they can be seen and the tables get their food.
static bool Waits(int Kind){return Kind==JuiceBar||Kind==Cafe||Kind==Kitchen||Kind==Barbecue||Kind==Bakery;}
static bool Greets(int Kind){return Kind==GiftShop||Kind==SurfShop||Kind==Market||Kind==Cinema||Kind==Inn||Kind==Hotel||Kind==Museum||Kind==Station;}
static bool Hauls(int Kind){return Kind==Warehouse||Kind==ParcelStation||Kind==Fishery||Kind==Market||Kind==Mill||Kind==Cannery||Kind==Creamery||Kind==Recycle||Kind==Station||Kind==Loom;}
static EHold Haul(int Kind){return Kind==Fishery||Kind==Creamery?EHold::Bucket:EHold::Box;}

void FIslandStage::Resident(const FTIPerson& R,FBody& B,int Rank,double Dt)
{
    const auto& L=Captain->Game.Here();const auto& S0=Captain->Game.S;
    const P Sim=R.Position;const int* Branch=Sweeps.Find(R.Id);
    if(!B.Key)
    {
        B.Key=UIslandCrowd::Resident(R.Id);B.Seed=R.Id*131+7;B.At=B.Flow=Sim;B.Said=Sim;B.Heard=Time-5;B.Yaw=B.Way=R.Id*73%360;B.Phase=R.Id*.37;
    }
    // Follow the simulation. Every step it takes is one crumb on the trail.
    const double Gap=(Sim-B.Said).Size();
    if(Gap>.003)
    {
        const double Took=FMath::Clamp(Time-B.Heard,.05,1.1);
        if(Branch){}                                                               // busy, catches up later
        else if((Sim-B.At).Size()>6.){B.At=B.Flow=Sim;B.Trail.Reset();B.Goal=P(Never,Never);Stand(B);B.Down=0;B.Size=0;}
        else
        {
            if(B.Goal.X<Never){Stand(B);B.Goal=P(Never,Never);B.Trail.Reset();B.Face=Never;}
            // The simulation walks down the middle of the street. People use the pavement and the crossings.
            const P Ahead=(Sim-B.Said)/Gap;P Crumb=Streets?Streets->OnFoot(Sim,Ahead,R.Id):Sim;
            Crumb+=P(-Ahead.Y,Ahead.X)*((R.Id*7%5-2)*11./Unit);                    // everybody on a line of their own
            B.Trail.Add(Crumb);while(B.Trail.Num()>10)B.Trail.RemoveAt(0);
            B.Cruise=FMath::Lerp(B.Cruise,FMath::Clamp(Gap*Unit/Took,140.,2600.),.4);
        }
        B.Said=Sim;B.Heard=Time;
    }
    const bool Rests=R.Path.IsEmpty()&&Time-B.Heard>.7;
    const auto* Place=L.ById(R.Destination);
    const bool Works=R.Mode==Working||R.Mode==Merchant,Site=R.Mode==Builder&&Place&&Place->Hours>0,Builds=Site&&!R.Resting;
    const bool Learns=R.AwayFor==LeaveTraining&&OnLeave(R,S0.Day),DayOff=R.Resting&&!Learns,Wet=(Weather==Showers||Weather==Gale)&&!Snows;
    B.Blue=R.Notice>0;B.Case=B.Blue&&!Works&&!Builds;
    if(B.Face0<0)B.Face0=PortraitIndex(R);
    const int Job=Works&&Place?Place->Kind:Builds?-2:R.Mode==Studying?int(School):DayOff?-3:-1;
    const uint32 Dress=uint32(Job+3)+uint32(Season*1000+Weather*8000)+uint32(B.Face0*60000)+(Branch&&Wet?500u:0u);
    if(Dress!=B.Dress)
    {
        if(B.Dress!=MAX_uint32)B.Pop=1;
        B.Dress=Dress;B.Look=LookOf(R,Job);DressForWeather(B.Look,Season,Weather);if(Branch&&Wet)Raincoat(B.Look);
        B.Hand=B.Other=EHold::None;
        if(!Works&&!Builds){if(B.Face0==2)B.Other=EHold::Tablet;if(B.Face0==7)B.Other=EHold::Speaker;}
    }
    FLot* Here=Place&&(Sim-Pt(Place->Cell)).Size()<2.1?Lot(*Place):nullptr;
    if(Learns&&!L.Built(School)){B.Away=true;return;}                              // on a course over on the mainland
    if(Shut)
    {
        // A typhoon. Everybody runs for the nearest door, then there is nobody left outside.
        const bool Close=Rests&&Here&&Here->Walls&&(B.At-Here->Door).Size()<1.1;
        if(Time-ShutAt>7&&!Close)B.Away=true;else if(Rests)Inside(B,Here);
        B.Cruise=FMath::Max(B.Cruise,540.);
        return;
    }
    if(Branch&&S0.Storm.Loose.IsValidIndex(*Branch))
    {
        // The morning after: brooms out.
        const P At=S0.Storm.Loose[*Branch].At,Side=Towards(R.Id*67%360)*(60./Unit);
        B.Away=false;B.Mate=0;B.Hand=B.Other=EHold::None;Go(B,At+Side,AngleOf(-Side),Pick({EAct::Sweep,EAct::Sweep,EAct::Sweep,EAct::Stretch},B.Seed,Time,6));
        if((B.Goal-B.At).Size()>.8)B.Cruise=430;
        return;
    }
    const bool Home0=Place&&Place->Id==R.Home&&(R.Mode==Off||R.Mode==Retired);
    if(Rests&&Home0&&(Minute>=Dusk-55+R.Id*7%50||Minute<DayStart+R.Id*13%35&&S0.Day>1||Wet&&R.Id%4)){Inside(B,Here);return;} // to bed one after the other, or out of the rain. On the very first morning everybody is up
    B.Away=false;
    if(!Rests){B.Mate=0;return;}
    const auto Spot=[&](int I)->P{return Here&&Here->Open.Num()?Here->Open[I%Here->Open.Num()]:Sim+P(Noise(R.Id,1,5)-.5,Noise(R.Id,2,5)-.5)*.3;};
    const double Out=Here?Here->DoorYaw+180:Never,Look=Out<Never?Out+(Noise(R.Id,5,5)-.5)*110:B.Yaw;
    const int Kind=Place?Place->Kind:-1;
    if(Works&&Here&&Here->Bare){Attend(R,B,Rank,*Here);return;}
    if(Works&&Here)
    {
        const double Shift=Time/16.+Noise(R.Id,8,3)*4;const int Turn0=FMath::FloorToInt(Shift);const bool First=FMath::Frac(Shift)<.55;
        const bool Helping=Captain->Page==EPage::Shift&&Captain->Rush.Place==R.Work; // the boss is out front
        const bool Front=!Helping&&(Waits(Kind)||Greets(Kind))&&Noise(Turn0,R.Id,31)<(Rank?.5:.66)&&!(Rank<Here->Posts.Num()&&Here->Posts[Rank].What==EUse::Stove);
        if(Front&&Waits(Kind)&&Here->Tables.Num())
        {
            int Best=0;double Most=-1;
            for(int I=0;I<Here->Tables.Num();++I)
            {
                double N=Noise(Turn0,I*7+R.Id,13)*.9;for(const auto& Q:Here->Seats)if(Q.By&&(Q.At-Here->Tables[I].At).Size()*Unit<150)N+=1;
                for(const auto& O:Residents)if(O.Key!=R.Id&&(O.Value.Goal-Here->Tables[I].At).Size()<.1)N-=9;
                if(N>Most){Most=N;Best=I;}
            }
            const auto& S=Here->Tables[Best];B.Hand=First?EHold::Tray:EHold::None;Go(B,S.At,S.Yaw,First?EAct::Serve:EAct::Check,Here);return;
        }
        if(Front&&Here->Open.Num())
        {
            B.Hand=EHold::None;Go(B,Spot(Turn0*5+Rank*2),Out,Waits(Kind)?EAct::Sweep:Pick({EAct::Wave,EAct::Check,EAct::Sweep,EAct::Browse},B.Seed,Time,5),Here);return;
        }
        if(Rank<Here->Posts.Num()){const auto& S=Here->Posts[Rank];B.Hand=EHold::None;Go(B,S.At,S.Yaw,JobAct(Kind,S.What,Rank,B.Seed,Time),Here);B.Lintel=S.Lintel;return;}
        const int K=Rank-Here->Posts.Num();
        if(Hauls(Kind)&&Here->Open.Num()>1)
        {
            // Back and forth between the door and the yard, loaded one way.
            const double Turn=Time/6.5+Noise(R.Id,8,3)*2;const bool Loaded=FMath::FloorToInt(Turn)&1;
            const P Yard=Spot(K*3+2);B.Hand=Loaded?Haul(Kind):EHold::None;
            const P To=Loaded?Yard:Here->Door+(Yard-Here->Door).GetSafeNormal()*.12+P(K%2*.12,0);
            Go(B,To,Loaded?Out:Here->DoorYaw,Haul(Kind)==EHold::Box&&FMath::Frac(Turn)>.45?EAct::Stack:EAct::Check,Here);
            return;
        }
        Go(B,Spot(K*2),Kind==Beach?Out:Look,YardAct(Kind,B.Seed,Time),Here);
        return;
    }
    if(Builds)
    {
        // Around the site, faces to the work.
        static const P Ring[]={{-214,-110},{-214,70},{-90,-222},{90,222},{-214,-20},{40,-222},{-90,222},{-214,150}};
        const P Q=Ring[Rank%8];const FTransform Root(FRotator(0,Place->Turn*90.,0),WorldAt(Island,Pt(Place->Cell),2));const V At=Root.TransformPosition(V(Q.X,Q.Y,0));const P To=P(At.X,At.Y)/Unit;
        Go(B,To,AngleOf(Pt(Place->Cell)-To),Pick({EAct::Hammer,EAct::Drill,EAct::Hammer,EAct::Check,EAct::Stack},B.Seed,Time,10));
        return;
    }
    if(Learns&&Here)
    {
        // Three days of school, with a notebook.
        if(!Wet&&Sit(B,*Here,EAct::SitWrite))return;
        Go(B,Spot(Rank),Look,Pick({EAct::Read,EAct::Read,EAct::LookAround},B.Seed,Time,9),Here);return;
    }
    if(DayOff&&Site)
    {
        // Nothing to do today: watches the others build.
        static const P Row[]={{-262,-70},{-262,20},{-262,110},{-262,-150}};const P Q=Row[Rank%4];const FTransform Root(FRotator(0,Place->Turn*90.,0),WorldAt(Island,Pt(Place->Cell),2));const V At=Root.TransformPosition(V(Q.X,Q.Y,0));const P To=P(At.X,At.Y)/Unit;
        Go(B,To,AngleOf(Pt(Place->Cell)-To),Pick({EAct::Wait,EAct::Sip,EAct::Wait,EAct::Point,EAct::Phone},B.Seed,Time,9));return;
    }
    if(DayOff&&Here&&!Wet&&R.Mode!=Shopping)
    {
        if(Sit(B,*Here,EAct::Lounge,nullptr,int(EUse::Lounge)))return;
        if(R.Id%2==0&&Nap(B,*Here))return;
    }
    if(Here&&Here->Rim.Num())
    {
        const FSeat* At=Here->Rim.FindByPredicate([&](const FSeat& X){return (X.At-B.Goal).SizeSquared()<.0004;});
        if(!At)At=&Here->Rim[Stretch(*Here,Sim,1,B.Key)];
        Go(B,At->At,At->Yaw,Pick({EAct::Admire,EAct::LookAround,EAct::Snap,EAct::Admire,EAct::Phone},B.Seed,Time,9),Here);return;
    }
    if(R.Mode==Studying&&Here)
    {
        if(Rank%3==2&&Sit(B,*Here,Pick({EAct::Read,EAct::SitPhone,EAct::SitChat},B.Seed,Time,12)))return;
        Go(B,Spot(Rank),Look,Pick({EAct::Read,EAct::Stretch,EAct::Idle,EAct::Phone,EAct::Cheer},B.Seed,Time,9),Here);
        return;
    }
    if(R.Mode==Shopping&&Here)
    {
        if(Kind==Cafe&&Sit(B,*Here,Pick({EAct::SitSip,EAct::SitPhone,EAct::SitChat,EAct::SitEat},B.Seed,Time,11)))return;
        B.Hand=Kind==Market&&R.Id%3?EHold::ShopBag:R.Id%3==1?EHold::Coffee:EHold::None;
        Go(B,Spot(Rank),Look,Pick({EAct::Idle,EAct::Phone,EAct::LookAround,EAct::Idle},B.Seed,Time,9),Here);
        return;
    }
    if(R.Mode==Leisure&&Here&&(Kind==Park||Kind==Fountain||Kind==Beach||Kind==Garden))
    {
        // After dinner the square belongs to the dancers. Everybody on the same beat, in rows, faces to the front.
        if(Minute>=19*60&&Minute<21*60+20&&R.Age>=45&&Weather!=Showers&&Weather!=Gale)
        {
            const V Q=Here->Root.TransformPosition(V(-120-Rank/4*82.,(Rank%4-1.5)*96+Rank/4%2*40,0));
            B.Hand=B.Other=EHold::None;Go(B,P(Q.X,Q.Y)/Unit,Here->DoorYaw,EAct::Dance);return;
        }
        if(Rank%2==0&&!Wet&&Sit(B,*Here,Pick({EAct::Sit,EAct::SitPhone,EAct::SitChat,EAct::SitSip},B.Seed,Time,12)))return;
        Go(B,Spot(Rank),Look,Pick({EAct::Idle,EAct::LookAround,EAct::Phone,EAct::Stretch},B.Seed,Time,10),Here);
        return;
    }
    if(!Here){if(B.Goal.X>=Never)Go(B,B.At+P(Noise(R.Id,1,6)-.5,Noise(R.Id,2,6)-.5)*.2,B.Yaw,EAct::Idle);B.Then=Pick({EAct::Idle,EAct::Phone,EAct::LookAround},B.Seed,Time,10);return;}
    // At home, retired, between two errands.
    B.Hand=EHold::None;
    if((Rank+R.Id)%3==0&&!Wet&&Sit(B,*Here,Pick(R.Age<18?std::initializer_list<EAct>{EAct::SitPhone,EAct::Sit}:std::initializer_list<EAct>{EAct::SitSip,EAct::SitPhone,EAct::SitChat,EAct::Sit},B.Seed,Time,13)))return;
    Go(B,Spot(Rank),Look,R.Age>=60?Pick({EAct::Stretch,EAct::Water,EAct::Idle,EAct::Read,EAct::LookAround},B.Seed,Time,11)
        :R.Age<18?Pick({EAct::Cheer,EAct::Phone,EAct::Stretch,EAct::LookAround},B.Seed,Time,8)
        :Pick({EAct::Phone,EAct::Idle,EAct::Water,EAct::LookAround,EAct::Sweep,EAct::Phone},B.Seed,Time,11),Here);
}

// ---------------------------------------------------------------- guests

static EHold Souvenir(int Kind,int Seed,int Term)
{
    switch(Kind)
    {
    case JuiceBar:return EHold::Tea;case Cafe:return EHold::Coffee;case Bakery:return EHold::PaperBag;case Barbecue:return EHold::Skewer;case GiftShop:return EHold::ShopBag;
    case Market:case Vending:return Term==1||Seed%2?EHold::IceCream:EHold::ShopBag;
    default:return EHold::None;
    }
}
// Places around a point where a small group stands and talks.
static P Circle(int I,int N,double Yaw){if(N<2)return P::ZeroVector;const double R=(N==2?31:N==3?40:46)/Unit;return Towards(Yaw+360.*I/N)*R;}

void FIslandStage::Guests(ACoastalScene& Scene,double Dt)
{
    const auto& G=Captain->Game;const auto& Land=G.Here();
    // Who is how far back in which queue.
    TMap<int,TArray<const FTIGuest*>> Lines;
    for(const auto& Q:G.S.VisitorBook.Guests)if(Q.Island==Island&&Q.State==GuestQueue&&Q.Place)Lines.FindOrAdd(Q.Place).Add(&Q);
    TMap<int,int> First;
    for(auto& Row:Lines)
    {
        Row.Value.Sort([](const FTIGuest& A,const FTIGuest& C0){return A.Waited!=C0.Waited?A.Waited>C0.Waited:A.Id<C0.Id;});
        int At=0;for(const auto* Q:Row.Value){First.Add(Q->Id,At);At+=Q->Type==Family?2:Q->Size;}
    }
    const int Counter=Captain->Page==EPage::Shift?Captain->Rush.Place:0; // the counter game brings its own guests
    for(const auto& Q:G.S.VisitorBook.Guests)
    {
        if(Q.Island!=Island||Q.State==GuestAsleep||(Counter&&Q.Place==Counter))continue;
        FParty& T=Parties.FindOrAdd(Q.Id);T.Seen=Beat;
        const int N=FMath::Clamp(Q.Size,1,6);
        if(T.Who.Num()!=N)
        {
            T.Luggage=Beat>90;T.Who.SetNum(N);T.Head=FBody();T.Head.At=T.Head.Flow=T.Head.Said=Q.Position;T.Head.Heard=Time-5;T.Head.Yaw=T.Head.Way=Q.Id*73%360;T.Head.Look=PlayerLook(0,0,0);T.Head.Seed=Q.Id;T.State=-1;T.Past.Reset();
            for(int I=0;I<N;++I)
            {
                auto& B=T.Who[I];B=FBody();B.Key=UIslandCrowd::Guest(Q.Id,I);B.Seed=Q.Look+I*7919;B.Look=LookOf(Q,I);DressForWeather(B.Look,Season,Weather);B.Dress=uint32(Season*10+Weather);
                B.At=B.Flow=Q.Position+Circle(I,N,Q.Id*40);B.Yaw=B.Way=T.Head.Yaw+I*50;B.Phase=I*.31+Q.Id*.17;B.Size=-FMath::Frac(Q.Id*.37)*1.5;
            }
        }
        for(auto& B:T.Who)if(B.Dress!=uint32(Season*10+Weather)){const int I=int(&B-T.Who.GetData());B.Dress=uint32(Season*10+Weather);B.Look=LookOf(Q,I);DressForWeather(B.Look,Season,Weather);}
        // The head of the group follows the simulation, everybody else follows the head.
        auto& H=T.Head;const double Gap=(Q.Position-H.Said).Size();
        if(Gap>.003)
        {
            if((Q.Position-H.At).Size()>7.){H.At=Q.Position;H.Trail.Reset();T.Past.Reset();for(auto& B:T.Who){B.At=B.Flow=Q.Position;B.Size=0;}}
            else
            {
                H.Trail.Add(Streets?Streets->OnFoot(Q.Position,(Q.Position-H.Said)/Gap,Q.Id):Q.Position);while(H.Trail.Num()>10)H.Trail.RemoveAt(0);
                H.Cruise=FMath::Lerp(H.Cruise,FMath::Clamp(Gap*Unit/FMath::Clamp(Time-H.Heard,.05,1.1),140.,3000.),.4);
            }
            H.Said=Q.Position;H.Heard=Time;
        }
        const auto* Place=Land.ById(Q.Place);
        if(Q.State!=T.State||Q.Place!=T.Place)
        {
            if(T.State==GuestQueue&&Q.State!=GuestInside){T.Cross=Time;if(Inside::Bare(T.Place))Inside::Huff(Scene,T.Who[0].Flow);}else if(Q.State==GuestInside||Q.State==GuestQueue)T.Cross=-99;
            if((T.State==GuestInside||T.State==GuestQueue)&&Q.State!=GuestInside){T.Bought=Souvenir(T.Kind,Q.Look,Season);T.Until=Time+38;}
            if(T.State!=GuestIdle&&T.State>=0&&T.State!=GuestWalking||Q.State==GuestInside)T.Luggage=false;
            if(Q.State==GuestLeaving)T.Luggage=true;
            T.State=Q.State;T.Place=Q.Place;T.Since=Time;T.Kind=Place?Place->Kind:-1;
            T.Spot=-1;for(auto& B:T.Who)if(B.Sits||B.Goal.X<Never){Stand(B);B.Goal=P(Never,Never);}
        }
        T.Stays|=Q.Room>0;
        if(T.Bought!=EHold::None&&Time>T.Until)T.Bought=EHold::None;
        const bool Moves=H.Trail.Num()>0||H.Speed>10||((Q.State==GuestWalking||Q.State==GuestLeaving)&&Time-H.Heard<1.2);
        FLot* Here=Place&&!Moves?Lot(*Place):nullptr;
        for(int I=0;I<N;++I)
        {
            auto& B=T.Who[I];B.Link=0;B.Lead=0;B.Held=false;B.Sour=Time-T.Cross<5;
            const bool Child=Q.Type==Family&&I>=2;
            B.Hand=Q.Type==Angler?EHold::Rod:Q.Type==Surfer?EHold::Board:Q.Type==Blogger?EHold::Gimbal:Q.Type==Retired6&&I==0?EHold::Flag:EHold::None;
            B.Other=Q.Type==Angler?EHold::Bucket:EHold::None;
            B.Case=T.Luggage&&T.Stays&&!Child&&B.Hand==EHold::None;
            if(B.Hand==EHold::None)
            {
                if(T.Bought!=EHold::None&&(T.Bought!=EHold::ShopBag&&T.Bought!=EHold::PaperBag||I==0))B.Hand=Child?EHold::IceCream:T.Bought;
                else if(Child&&Hash(Q.Look,I)%3==0)B.Hand=Hash(Q.Look,I)%2?EHold::Balloon:EHold::Lolly;
                else if(Q.Type==Student&&I==N-1&&Hash(Q.Look,I)%3==0)B.Hand=EHold::Phone;
            }
        }
        if(Moves)
        {
            Move(H,Dt);
            if(T.Past.IsEmpty()||(T.Past[0]-H.At).Size()>.024){T.Past.Insert(H.At,0);if(T.Past.Num()>40)T.Past.SetNum(40);}
            // Walking order: beside each other where two fit, children between or ahead, the tour in pairs behind its flag.
            static const P Pair[]={{0,-31},{0,31}},Kids[]={{0,-34},{0,34},{26,0},{-62,6}},Trio[]={{0,0},{-26,58},{-66,-10}},Tour[]={{46,0},{-34,-32},{-46,34},{-104,-30},{-116,36},{-170,0}};
            for(int I=0;I<N;++I)
            {
                auto& B=T.Who[I];Stand(B);if(Depart(B,Dt))continue;
                const P Off=Q.Type==Retired6||N>4?Tour[I%6]:Q.Type==Family?Kids[I%4]:N==2?Pair[I]:Trio[I%3];
                const P Slot=N==1?P::ZeroVector:Off;
                const double Back=FMath::Max(0.,-Slot.X)/Unit;P At=H.At,Way=Towards(H.Way);
                if(Back>0){double Left=Back;P From=H.At;for(const P& X:T.Past){const double D=(X-From).Size();if(D>1e-5)Way=(From-X)/D;if(D>=Left){At=From-Way*Left;Left=0;break;}Left-=D;From=X;At=X;}}
                else At=H.At+Way*(FMath::Max(0.,Slot.X)/Unit);
                Follow(B,At+P(-Way.Y,Way.X)*(Slot.Y/Unit),H.Speed,Dt);
                B.Then=EAct::Idle;B.Face=Never;
                if(Q.Type==Couple&&N==2&&B.Hand==EHold::None||Q.Type==Couple&&I==0)B.Link=I==0?1:-1;
                if(Q.Type==Family&&N>2){if(I==0&&B.Hand==EHold::None)B.Link=1;if(I==2){B.Link=-1;B.Lead=1;}}
                B.Away=false;
            }
            for(auto& B:T.Who)Settle(B,Dt);
            Scene.GuestPos.Add(Q.Id,T.Who[0].Flow);
            continue;
        }
        H.Speed=0;H.Trail.Reset();
        const bool Inside=Q.State==GuestInside,Open=GuestVisible(G,Q);
        const int Kind=T.Kind;const double Face0=Here?Here->DoorYaw:H.Yaw;
        for(int I=0;I<N;++I)
        {
            auto& B=T.Who[I];const bool Child=Q.Type==Family&&I>=2;
            const EHold Kept=B.Hand;(void)Kept;
            if(Here&&Here->Bare&&Visit(T,B,I,N,Q,*Here))continue;
            if(Q.State==GuestQueue&&Here&&Here->Line.Num()>1)
            {
                const int Base=First.FindRef(Q.Id),Slot=FMath::Min(Q.Type==Family?Base+(I<2?I:I-2):Base+I,Here->Line.Num()-1);
                const P Ahead=Slot?Here->Line[Slot-1]-Here->Line[Slot]:Here->Line[0]-Here->Line[1];
                P At=Here->Line[Slot];if(Q.Type==Family&&I>=2)At+=P(-Ahead.Y,Ahead.X).GetSafeNormal()*(38./Unit);
                const double To=Slot?AngleOf(Ahead):Here->Bare?Here->Head:Here->DoorYaw;
                const EAct Bored=Q.Waited>=15?Pick({EAct::Impatient,EAct::Phone,EAct::Impatient,EAct::Wait},B.Seed,Time,8):Pick({EAct::Phone,EAct::Idle,EAct::LookAround,EAct::Phone,EAct::Wait},B.Seed,Time,9);
                const bool Talks=(N==2||Q.Type==Family&&I<2&&N>1)&&FMath::Frac(Time/17.+Q.Id*.31)<.55&&Slot;
                Go(B,At,Talks?To+(I==0?145:-35):To,Child?Pick({EAct::Cheer,EAct::LookAround,EAct::Idle},B.Seed,Time,6):Talks?(FMath::Frac(Time/7.+Q.Id*.3)<.5==(I==0)?EAct::Chat:EAct::Listen):Slot==0?EAct::LookAround:Bored,Here);
                continue;
            }
            const bool Terrace=Inside&&!Open&&Here&&(Kind==Cafe||Kind==Bakery)&&(B.Sits||Time-T.Since<1.);
            if(Terrace&&Sit(B,*Here,Q.Type==Remote?EAct::SitLaptop:Pick({EAct::SitSip,EAct::SitChat,EAct::SitPhone,EAct::SitSip},B.Seed,Time,9),I?&T.Who[0].Goal:nullptr)){B.Away=false;continue;}
            if((Inside&&!Open)||(Q.State==GuestLooking&&Kind==Toilet)||(Q.Need==NeedSleep&&Place&&Q.State==GuestWalking))
            {
                // In through the door. They come out of it again later.
                if(Here){Go(B,Here->Door,Here->DoorYaw,EAct::Idle,Here);if(B.Trail.IsEmpty()&&(B.At-Here->Door).Size()<.05)B.Away=true;}else B.Away=true;
                continue;
            }
            B.Away=false;
            if(Inside&&Here)
            {
                const P Near=I?T.Who[0].Goal:Here->Open.Num()?Here->Open[Hash(Q.Id,3)%Here->Open.Num()]:B.At;
                const EAct Eats=Kind==Kitchen||Kind==Barbecue?Pick({EAct::SitEat,EAct::SitEat,EAct::SitChat,EAct::SitSip},B.Seed,Time,8):Kind==Beach?EAct::Lounge:Kind==Cinema?Pick({EAct::Sit,EAct::SitSip,EAct::Sit},B.Seed,Time,12)
                    :Q.Type==Remote?EAct::SitLaptop:Pick({EAct::SitSip,EAct::SitChat,EAct::SitPhone,EAct::SitSip},B.Seed,Time,9);
                if(Sit(B,*Here,Eats,&Near))continue;
                const P At=(Here->Open.Num()?Here->Open[(Hash(Q.Id,3)+I)%Here->Open.Num()]:H.At+Circle(I,N,Q.Id*40));
                const EAct Does=Kind==Court?Pick({EAct::Cheer,EAct::Clap,EAct::Stretch,EAct::LookAround},B.Seed,Time,5):Kind==Kitchen||Kind==Barbecue||Kind==JuiceBar||Kind==Vending||Kind==Cafe?Pick({EAct::Sip,EAct::Eat,EAct::Idle},B.Seed,Time,9):Pick({EAct::LookAround,EAct::Phone,EAct::Photo},B.Seed,Time,9);
                Go(B,At,N>1?AngleOf(T.Who[(I+1)%N].At-At):Face0+180,Does,Here);
                continue;
            }
            if(Q.State==GuestLooking&&Here&&Q.Need!=NeedRest&&(Kind==PhotoSign||Kind==Duck||Kind==Beacon||Kind==Ferris||Kind==Fountain||Kind==Museum))
            {
                // The classic: one takes the picture, the others stand in front of the sight and wave.
                const int Shot=FMath::FloorToInt((Time-T.Since)/9)%N;const P Front=Here->Open.Num()?Here->Open[Hash(Q.Id,3)%Here->Open.Num()]:H.At;
                const P In=Towards(Here->DoorYaw),Side(-In.Y,In.X);
                if(N>1&&I==Shot)Go(B,Front-In*.46,Here->DoorYaw,EAct::Photo,Here);
                else if(N>1){const int K=I>Shot?I-1:I;Go(B,Front+Side*((K-(N-2)*.5)*.135)+In*(K%2*.03),Here->DoorYaw+180,Pick({EAct::Cheer,EAct::Wave,EAct::Idle,EAct::Selfie},B.Seed,Time,3.2),Here);}
                else Go(B,Front,FMath::Frac(Time/18.+Q.Id*.2)<.5?Here->DoorYaw+180:Here->DoorYaw,FMath::Frac(Time/18.+Q.Id*.2)<.5?EAct::Selfie:EAct::Photo,Here);
                continue;
            }
            if(Q.State==GuestLooking&&Here&&Here->Rim.Num())
            {
                // In front of the flowers, side by side. One is always down on the heels for a picture.
                if(T.Spot<0)T.Spot=Stretch(*Here,H.At,FMath::Min(N,5),B.Key);
                const auto& S=Here->Rim[FMath::Min(T.Spot+FMath::Min(I,4),Here->Rim.Num()-1)];const P In=Towards(S.Yaw);const int Turn0=FMath::FloorToInt((Time-T.Since)/7.5+.4);
                Go(B,S.At-In*(I>4?.2:0),S.Yaw,Hash(Q.Id+Turn0,7)%N==I&&(N>1||Turn0%2==0)?EAct::Snap:Pick({EAct::Admire,EAct::Point,EAct::Admire,EAct::Photo,EAct::LookAround},B.Seed,Time,7),Here);
                continue;
            }
            if(Q.State==GuestLooking&&Here&&Sit(B,*Here,Pick({EAct::Sit,EAct::SitPhone,EAct::SitChat,EAct::SitSip},B.Seed,Time,10),&H.At))continue;
            // Standing about: in a small circle, or on their own with the phone.
            P Mid=Here&&Here->Open.Num()?Here->Open[Hash(Q.Id,3)%Here->Open.Num()]:H.At+(Place?P::ZeroVector:Towards(Q.Id*137.5)*((38+34*(Q.Id%5))/Unit));const P Off=Circle(I,N,Q.Id*40);
            if(!Place)for(const auto& Wild:Land.Nodes)if(Wild.Kind<=TidePool&&Wild.RestUntil<=G.S.Day)
            {
                // Around the bushes and boulders, not inside them.
                const P D=Mid-Pt(Wild.Cell);const double Far=D.Size();if(Far<.36)Mid=Pt(Wild.Cell)+(Far>.01?D/Far:Towards(Q.Id*137.5))*.36;
            }
            if(P Eye;!Place&&Island==0&&Fest::Watches(G,H.At,Eye))
            {
                // At a festival: a place at a table or in the audience, next to each other. From there on the festival moves them, see UIslandFair::Host.
                if(auto* Fair=Scene.Fair.Get())if(const auto* X0=Fair->Host(Q,I,Minute))
                {
                    const P Spot(X0->At.X/Unit,X0->At.Y/Unit);const bool Low=X0->Duty==Fest::EDuty::Bench||X0->Duty==Fest::EDuty::Ground||X0->High>0;
                    if(!Low){Go(B,Spot,X0->Yaw,EAct::Idle);B.Held=B.Trail.IsEmpty()&&(B.At-Spot).Size()<.03&&B.Down<=0;}
                    else
                    {
                        if(!B.Sits||(B.Seat.At-Spot).SizeSquared()>1e-6)
                        {
                            Stand(B);B.Goal=P(Never,Never);Go(B,Spot+Towards(X0->Yaw)*(27./Unit),X0->Yaw,EAct::SitChat);B.Seat=FSeat();B.Seat.At=Spot;B.Seat.Yaw=X0->Yaw;B.Seat.High=X0->High>0?X0->High:7;B.Seat.Floor=X0->At.Z;B.Sits=true;
                        }
                        B.Then=EAct::SitChat;B.Held=B.Down>=1;
                    }
                    if(B.Held)Fair->Arrived(*X0,B.Look);continue;
                }
                const int Fest0=FestivalOn(G.S.Day);const P Here0=Mid+Off;const bool Concert=Fest0==MusicFest&&Minute>=18*60;
                const EAct Does=Concert?Pick({EAct::Cheer,EAct::Dance,EAct::Clap,EAct::Dance,EAct::Photo},B.Seed,Time,6):FMath::FloorToInt(Time/4.+Q.Id*.3)%N==I?Pick({EAct::Chat,EAct::Point,EAct::Laugh},B.Seed,Time,5):Pick({EAct::Listen,EAct::Photo,EAct::LookAround,EAct::Phone},B.Seed,Time,7);
                Go(B,Here0,Concert||Does==EAct::Photo||Does==EAct::Point||N==1?AngleOf(Eye-Here0):AngleOf(-Off),Does,Here);continue;
            }
            const double Turned=Noise(Q.Id,FMath::FloorToInt(Time/13+Q.Id*.3),4)*360;
            const EAct Does=Island==0&&Minute>=20*60+20&&FestivalOn(G.S.Day)==NewYear?Pick({EAct::Cheer,EAct::Photo,EAct::Point,EAct::Clap,EAct::Cheer},B.Seed,Time,4)      // rockets over the roofs
                :N>1?(FMath::FloorToInt(Time/4.+Q.Id*.3)%N==I?Pick({EAct::Chat,EAct::Chat,EAct::Point,EAct::Laugh},B.Seed,Time,5):Pick({EAct::Listen,EAct::LookAround,EAct::Listen,EAct::Phone},B.Seed,Time,7))
                :Q.Type==Angler&&(Kind==Pier||Kind==Fishery)?EAct::Fish:Pick({EAct::Phone,EAct::LookAround,EAct::Photo,EAct::Phone,EAct::Selfie},B.Seed,Time,8);
            Go(B,Mid+Off,N>1?AngleOf(-Off):Turned,Does,Here);
        }
        if(Q.Regular&&Captain->Page==EPage::Regular&&Captain->Focus==Q.Regular-1)
        {
            // The boss is talking to them: everybody turns round, one answers.
            const P To=G.S.Player-H.At;const double Dir=AngleOf(To);const P Out=Towards(Dir),Side(-Out.Y,Out.X);
            for(int I=0;I<N;++I)
            {
                static const P Around[]={{0,0},{-54,34},{-30,-58},{-96,-14},{-84,60},{-142,22}};
                // Staggered, because the camera looks from the side.
                auto& B=T.Who[I];if(B.Sits||B.Goal.X<Never)Stand(B);
                Go(B,H.At+(Out*Around[I%6].X+Side*Around[I%6].Y)/Unit,AngleOf(G.S.Player-B.At),I==0?(FMath::Frac(Time/6.)<.45?EAct::Listen:Pick({EAct::Chat,EAct::Chat,EAct::Laugh},B.Seed,Time,4)):Pick({EAct::Listen,EAct::Listen,EAct::Laugh,EAct::LookAround},B.Seed,Time,5),nullptr);
            }
        }
        if(Time-T.Robbed<2.3&&T.Who[0].Down<=0){auto& B=T.Who[0];B.Then=Time-T.Robbed<.8?EAct::Cheer:EAct::Impatient;B.Hand=EHold::None;}   // a gull was faster
        for(auto& B:T.Who){Move(B,Dt);Settle(B,Dt);}
        // Whoever of them the pointer is next to stands for the party, so that every one of them can be asked.
        const FBody* Front=T.Who[0].Size>.3?&T.Who[0]:nullptr;
        if(Captain->MouseOK){double Near=1.1;for(const auto& B:T.Who)if(B.Size>.3)if(const double D=(B.Flow-Captain->Point).Size();D<Near){Near=D;Front=&B;}}
        if(Front)Scene.GuestPos.Add(Q.Id,Front->Flow);else Scene.GuestPos.Remove(Q.Id);
    }
    // Off the boat's list: they walk on for a moment and are gone.
    for(auto It=Parties.CreateIterator();It;++It)if(It.Value().Seen!=Beat)
    {
        bool Any=false;for(auto& B:It.Value().Who){Stand(B);B.Away=true;Settle(B,Dt);Any|=B.Size>0;}
        if(!Any){Scene.GuestPos.Remove(It.Key());It.RemoveCurrent();}
    }
}

// ---------------------------------------------------------------- the boss

void FIslandStage::Player(ACoastalScene&,double Dt)
{
    const auto& C0=*Captain;const auto& S=C0.Game.S;auto& B=Boss;
    B.Key=1;B.Look=PlayerLook(S.Color,S.Hair,S.Hat);DressForWeather(B.Look,Season==1?0:Season,Sunny);B.Size=1;if(Weather==Gale)Raincoat(B.Look);
    const double Went=(S.Player-B.At).Size()*Unit;
    const double Now=Went>400||Dt<=0?0:Went/Dt;
    B.Speed+=(Now-B.Speed)*Fade(Dt,Now>B.Speed?16.:20.);if(B.Speed<9)B.Speed=0;
    B.At=B.Flow=S.Player;
    const double Turn=FMath::FindDeltaAngleDegrees(B.Yaw,C0.Heading)*Fade(Dt,18.);B.Yaw=FRotator::NormalizeAxis(B.Yaw+Turn);
    B.Bank+=(FMath::Clamp(Dt>0&&B.Speed>60?Turn/Dt*.03:0,-10.,10.)-B.Bank)*Fade(Dt,8.);
    B.Phase+=B.Speed*Dt/StrideAt(B.Speed).Length;
    const double Z=Floor(B.At);B.Feet=B.Feet==0||FMath::Abs(B.Feet-Z)>120?Z:B.Feet+(Z-B.Feet)*Fade(Dt,16.);
    EAct Do=EAct::Idle;
    if(C0.Moving)B.Heard=Time;
    if(C0.ActionTime>0&&B.Now<EAct::Chop)
    {
        // Something was just done with bare hands. The latest event says what.
        Do=C0.BurstKind==3?EAct::Chop:EAct::Gather;
        if(C0.Game.Recent.Num()){const auto K=C0.Game.Recent.Last().Kind;if(K==EHappen::Planted)Do=EAct::Plant;if(K==EHappen::Watered)Do=EAct::Water;if(K==EHappen::Talked||K==EHappen::Gifted)Do=EAct::Wave;}
    }
    else if(C0.ActionTime>0)Do=B.Now;
    else if(C0.Page==EPage::Fishing)Do=EAct::Idle; // HarborFishing.cpp poses him
    else if(C0.Page==EPage::Person||C0.Page==EPage::Chat||C0.Page==EPage::Regular)Do=FMath::Frac(Time/6.)<.45?EAct::Chat:EAct::Listen;
    else if(C0.Page==EPage::Phone||C0.Page==EPage::GroupChat||C0.Page==EPage::Reviews||C0.Page==EPage::Stores||C0.Page==EPage::Marketing||C0.Page==EPage::Finance)Do=EAct::Phone;
    else if(C0.Page==EPage::Plan||C0.Page==EPage::Build)Do=EAct::Check;
    else if(C0.Page==EPage::Postcard)Do=EAct::Wave;
    else if(Time-B.Heard>14)Do=Pick({EAct::Phone,EAct::Idle,EAct::LookAround,EAct::Stretch,EAct::Idle},5,Time,7);
    else if(Time-B.Heard>4)Do=Pick({EAct::Idle,EAct::LookAround,EAct::Idle},5,Time,5);
    if(Do!=B.Now){B.Now=B.Then=Do;B.Began=Time;B.Ease=-1;}
    B.Hand=Weather==Showers&&!Snows&&Do<EAct::Serve?EHold::Umbrella:EHold::None;
}

// ---------------------------------------------------------------- everybody

void FIslandStage::Helpers()
{
    // The day after a typhoon a few of those who are free go out with a broom, each to the branch closest to them.
    const auto& S=Captain->Game.S;const auto& X=S.Storm;const auto& L=Captain->Game.Here();
    const bool Any=Island==0&&!Shut&&X.Phase==StormAfter&&Weather!=Gale&&Minute>=6*60&&Minute<21*60;
    auto Free=[&](const FTIPerson& R){return Any&&R.Age>=14&&R.Notice<=0&&R.Mode!=Working&&R.Mode!=Merchant&&R.Mode!=Studying&&!(R.AwayFor==LeaveTraining&&OnLeave(R,S.Day));};
    for(auto It=Sweeps.CreateIterator();It;++It){const auto* R=L.Person(It.Key());if(!R||!Free(*R)||!X.Loose.IsValidIndex(It.Value())||X.Loose[It.Value()].State||X.Loose[It.Value()].Kind<LooseBranch){if(auto* B=Residents.Find(It.Key()))B->Goal=P(Never,Never);It.RemoveCurrent();}}
    if(!Any)return;
    TSet<int> Taken;for(const auto& Q:Sweeps)Taken.Add(Q.Value);
    for(int I=0;I<X.Loose.Num()&&Sweeps.Num()<6;++I)
    {
        const auto& Junk=X.Loose[I];if(Junk.State||Junk.Kind<LooseBranch||Taken.Contains(I))continue;
        int Best=0;double Least=11;
        for(const auto& R:L.People)if(Free(R)&&!Sweeps.Contains(R.Id))if(const auto* B=Residents.Find(R.Id)){const double D=(B->At-Junk.At).Size();if(D<Least){Least=D;Best=R.Id;}}
        if(Best){Sweeps.Add(Best,I);Taken.Add(I);if(auto* B=Residents.Find(Best)){Stand(*B);B->Goal=P(Never,Never);}}
    }
}
void FIslandStage::Chatter()
{
    // Two people with nothing to do next to each other start talking.
    TArray<FBody*> Free;TSet<int64> Kept;
    for(auto& R:Residents)
    {
        auto& B=R.Value;const bool Loose=B.Trail.IsEmpty()&&B.Speed<5&&!B.Sits&&B.Down<=0&&B.Goal.X<Never;
        if(!Loose||!(Idles(B.Then)||B.Mate)){B.Mate=0;continue;}
        Free.Add(&B);
    }
    for(auto* A:Free)if(A->Mate)
    {
        auto** O=Free.FindByPredicate([&](const FBody* X){return X->Key==A->Mate;});
        if(!O||(*O)->Mate!=A->Key||((*O)->At-A->At).Size()>.32||Time-A->Meet>16+Noise(A->Seed,2,8)*14)A->Mate=0;
    }
    for(int I=0;I<Free.Num();++I)if(!Free[I]->Mate&&Time-Free[I]->Meet>9)
        for(int J=I+1;J<Free.Num();++J)if(!Free[J]->Mate&&Time-Free[J]->Meet>9&&(Free[J]->At-Free[I]->At).Size()<.24)
        {
            Free[I]->Mate=Free[J]->Key;Free[J]->Mate=Free[I]->Key;Free[I]->Meet=Free[J]->Meet=Time;break;
        }
}
void FIslandStage::MakeWay(TArrayView<FBody*> All,double Dt)
{
    // Nobody walks through anybody. A small step aside, only for the eye.
    TArray<FBody*> Row;for(auto* B:All)if(B->Size>0&&!B->Sits&&B->Down<=0)Row.Add(B);
    Row.Sort([](const FBody& A,const FBody& C0){return A.At.X<C0.At.X;});
    TArray<P> Push;Push.SetNumZeroed(Row.Num());
    for(int I=0;I<Row.Num();++I)for(int J=I+1;J<Row.Num()&&Row[J]->At.X-Row[I]->At.X<.118;++J)
    {
        const auto &A=*Row[I],&B=*Row[J];if(FMath::Abs(A.At.Y-B.At.Y)>.118||A.Link&&B.Link)continue;
        const double Room=(A.Speed>30||B.Speed>30?57.:44.)*A.Small/Unit,Far=(A.At-B.At).Size();if(Far>=Room)continue;
        const P Way=Far>.004?(A.At-B.At)/Far:Towards(A.Seed*37%360);const double Much=Room-Far;
        const double Mine=A.Key==1?0:B.Key==1?1:A.Speed>30==B.Speed>30?.5:A.Speed>30?.85:.15;
        Push[I]+=Way*(Much*Mine);Push[J]-=Way*(Much*(1-Mine));
    }
    for(int I=0;I<Row.Num();++I)
    {
        auto& B=*Row[I];P Want=Push[I];const double L0=Want.Size();if(L0>.09)Want*=.09/L0;
        B.Aside+=(Want-B.Aside)*Fade(Dt,4.5);
    }
    for(auto* B:All)if(B->Key!=1){if(B->Sits||B->Down>0)B->Aside*=1-Fade(Dt,8.);B->Flow+=B->Aside;}
}
void FIslandStage::Run(ACoastalScene& Scene,AIslandCaptain& Owner,double Dt)
{
    const auto& G=Owner.Game;const auto& S=G.S;const auto& L=G.Here();
    if(Island!=S.Local||!Boss.Key){Clear();Island=S.Local;Scene.GuestPos.Reset();}
    Captain=&Owner;Streets=Scene.Streets;Time+=Dt;++Beat;Weather=S.Weather==Showers&&!Raining(S)?int(Cloudy):S.Weather;Snows=Snowing(S);Season=S.Season();Minute=S.Minute;Calm=Owner.Subtle;
    if(const auto* Fx=Scene.Fx.Get()){Breath=Fx->Gusting();Lee=AngleOf(Fx->Way());}
    {const bool Now=Island==0&&StormIndoors(S);if(Now&&!Shut)ShutAt=Beat<90?-99:Time;Shut=Now;Storm=Island==0&&S.Storm.Phase==StormLanding&&Weather==Gale&&!StormEye(S);}
    if(Beat%20==1||Plots.Num()!=FMap::Size)
    {
        Plots.Init(0,FMap::Size);for(const auto& B:L.Places)if(FMap::Inside(B.Cell)){ForCells(B,[&](FIntPoint Q){if(FMap::Inside(Q))Plots[FMap::Id(Q)]=IsRoad(B.Kind)?-1:B.Id;});if(!IsRoad(B.Kind)&&Beat>1)Lot(B);}
    }
    double Began=FPlatformTime::Seconds();auto Bump=[&](int I){const double Now=FPlatformTime::Seconds();Cost[I]+=((Now-Began)*1000.-Cost[I])*.05;Began=Now;};
    Player(Scene,Dt);
    // Residents
    if(Beat%50==7)Helpers();
    TMap<int,int> Ranks;TSet<int> Alive;
    for(const auto& R:L.People)
    {
        Alive.Add(R.Id);auto& B=Residents.FindOrAdd(R.Id);
        const int Post=R.Destination*2+(R.Mode==Working||R.Mode==Merchant?1:0);
        int& Rank=Ranks.FindOrAdd(Post);Resident(R,B,Rank++,Dt);
        const bool Talks=Owner.Afoot()&&Owner.Focus==R.Id&&(B.Flow-S.Player).Size()<2.6;
        if(Talks){B.Face=AngleOf(S.Player-B.Flow);B.Then=FMath::Frac(Time/6.)<.45?EAct::Listen:Pick({EAct::Chat,EAct::Chat,EAct::Laugh},B.Seed,Time,4);}
        else if(B.Mate&&B.Trail.IsEmpty())if(const auto* O=Residents.Find(int(B.Mate&0xffffffff)))
        {
            B.Face=AngleOf(O->At-B.At);const bool Mine=(FMath::FloorToInt((Time-B.Meet)/3.6)&1)==(B.Key<B.Mate?1:0);
            B.Then=Mine?Pick({EAct::Chat,EAct::Chat,EAct::Point},B.Seed,Time,4):Pick({EAct::Listen,EAct::Listen,EAct::Laugh},B.Seed,Time,5);
        }
        // Friends say hello when the boss walks by.
        const double Away=(S.Player-B.Flow).Size();
        if(Owner.Afoot()&&!Talks&&R.Affinity>=40&&B.Down<=0&&Away<1.25&&Away>.25&&!B.Sits)
        {
            if(Time-B.Snack>45)B.Snack=Time;
            if(Time-B.Snack<2.1&&B.Speed<40){B.Then=EAct::Wave;B.Face=AngleOf(S.Player-B.Flow);}
        }
        Move(B,Dt);Settle(B,Dt);
        Scene.RenderYaw.Add(R.Id,B.Yaw);
    }
    for(auto It=Residents.CreateIterator();It;++It)if(!Alive.Contains(It.Key())){Stand(It.Value());Scene.RenderPos.Remove(It.Key());Scene.RenderYaw.Remove(It.Key());It.RemoveCurrent();}
    if(Time-Talked>.5){Talked=Time;Chatter();}
    Bump(0);
    Guests(Scene,Dt);
    Bump(1);
    TArray<FBody*> All;All.Reserve(512);if(Captain->Afoot()&&!(Captain->Page==EPage::Errand&&Captain->Errand.Mode!=FErrand::Race)||!Captain->IsPlaying&&Captain->Page==EPage::NewGame)All.Add(&Boss);for(auto& R:Residents)All.Add(&R.Value);for(auto& Q:Parties)for(auto& B:Q.Value.Who)All.Add(&B);
    for(auto* B:All){B->Small=Inside::Shrink(B->Flow);B->Dry=B->Small<1&&Inside::Roofed(B->Flow);}
    MakeWay(All,Dt);
    for(const auto& R:Residents)if(R.Value.Size>.3)Scene.RenderPos.Add(R.Key,R.Value.Flow);else Scene.RenderPos.Remove(R.Key);
    Scene.Staged=true;
    // Bodies on all cores, then hand them over.
    ParallelFor(TEXT("Acting"),All.Num(),12,[&](int I){Perform(*All[I],Dt);});
    Bump(2);
    // There is room for 512 figures. A big town alone would fill it with people nobody can see, and whoever sails, plays or performs would stay away:
    // with that many about, those outside the picture stay out, and of the rest the nearest to its middle come first.
    constexpr int Plenty=350;double Ring=1e12;const P Middle(Captain->LookAt.X/Unit,Captain->LookAt.Y/Unit);
    if(!Alone&&All.Num()>Plenty)
    {
        const double Half=Captain->LensReach*FMath::Tan(FMath::DegreesToRadians(FMath::Max(10.,Captain->LiveFov)*.5)),Down=FMath::DegreesToRadians(FMath::Clamp(-Captain->Lens->GetComponentRotation().Pitch,14.,90.));Ring=FMath::Square((Half*(1.2+.45/FMath::Sin(Down))+700)/Unit);
        TArray<double> Far;Far.Reserve(All.Num());for(const auto* B:All)if(B->Size>0&&!B->Held)if(const double D=FVector2D::DistSquared(B->Flow,Middle);D<Ring)Far.Add(D);if(Far.Num()>Plenty){std::nth_element(Far.GetData(),Far.GetData()+Plenty,Far.GetData()+Far.Num());Ring=Far[Plenty];}
    }
    if(!Alone)for(const auto* B:All)if(B->Size>0&&!B->Held&&(FVector2D::DistSquared(B->Flow,Middle)<Ring||B==&Boss)&&!Inside::Veiled(B->Flow))Scene.Crowd->Show(B->Key,B->Look,B->Shown,FTransform(FRotator(0,B->Yaw,0),V(B->Flow.X*Unit,B->Flow.Y*Unit,B->Feet),V(FMath::SmoothStep(0.,1.,B->Size)*B->Small)));
    if(!Alone)for(const auto* B:All)if(B->Put&&B->Size>0&&FVector2D::DistSquared(B->Flow,Middle)<Ring)
    {
        static const C Shades[]={0x2f8fd0,0xe2453d,0xf2b632,0x2f343b,0x12b5a6,0xf08cb4,0x8a6fe0};FLook Bare;Bare.Only=EHold::Case;Bare[Folk::Thing]=B->Key>>40==2?B->Look[Folk::Thing]:Shades[uint32(B->Seed)%7];
        Scene.Crowd->Show(B->Key|int64(1)<<44,Bare,FPose(),FTransform(FRotator(0,B->PutYaw+20,0),V(B->PutAt.X*Unit,B->PutAt.Y*Unit,Floor(B->PutAt)),V(FMath::SmoothStep(0.,1.,B->PutSize)*B->Small)));
    }
    Bump(3);
}

void FIslandStage::Report()const
{
    int States[8]={},Drawn=0,Seated=0,Works=0,Hidden=0;
    for(const auto& Q:Parties){++States[FMath::Clamp(Q.Value.State,0,7)];for(const auto& B:Q.Value.Who){Drawn+=B.Size>0;Seated+=B.Sits;}}
    for(const auto& R:Residents){Seated+=R.Value.Sits;Works+=R.Value.Now>=EAct::Serve;Hidden+=R.Value.Size<=0;}
    UE_LOG(LogTemp,Display,TEXT("Folk stage: %d residents (%d at work, %d indoors), %d parties, %d guests drawn, %d people sitting. Parties idle %d, walking %d, queueing %d, inside %d, looking %d, leaving %d. ms: residents %.3f, guests %.3f, bodies %.3f, hand-over %.3f"),
        Residents.Num(),Works,Hidden,Parties.Num(),Drawn,Seated,States[0],States[1],States[2],States[3],States[4],States[5],Cost[0],Cost[1],Cost[2],Cost[3]);
    if(Shut&&Captain)for(const auto& R:Captain->Game.Here().People)if(const auto* B=Residents.Find(R.Id))if(B->Size>0)
        UE_LOG(LogTemp,Display,TEXT("Folk still out, %.1f s in, minute %d: %d mode %d path %d heard %.1f away %d trail %d speed %.0f down %.2f at %.2f,%.2f goal %.2f,%.2f sim %.2f,%.2f"),Time-ShutAt,Minute,R.Id,R.Mode,R.Path.Num(),Time-B->Heard,int(B->Away),B->Trail.Num(),B->Speed,B->Down,B->At.X,B->At.Y,B->Goal.X,B->Goal.Y,R.Position.X,R.Position.Y);
}

// ---------------------------------------------------------------- review line-ups
#if TIDE_TOOLS
static int Packed=0,Most=9999;
static FAutoConsoleCommand GFull(TEXT("Tide.Full"),TEXT("Tide.Full <kind> [most people]: 0 off|1 everybody|2 staff only|3 seats only|4 queues only|5 free ground only|6 naps. Fills every place on the island, to check seats and counters of buildings."),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args){Packed=Args.Num()?FCString::Atoi(*Args[0]):1;Most=Args.Num()>1?FCString::Atoi(*Args[1]):9999;}));
void FIslandStage::Near()const
{
    if(!Captain)return;
    const auto& S=Captain->Game.S;const auto& L=Captain->Game.Here();FString Row;
    for(const auto& B:L.Places)if((Pt(B.Cell)-S.Player).Size()<9&&!IsRoad(B.Kind))Row+=FString::Printf(TEXT(" kind %d at %d,%d grown %d;"),B.Kind,B.Cell.X,B.Cell.Y,B.Growth);
    for(const auto& N:L.Nodes)if((Pt(N.Cell)-S.Player).Size()<9)Row+=FString::Printf(TEXT(" node %d at %d,%d rest %d;"),N.Kind,N.Cell.X,N.Cell.Y,N.RestUntil);
    for(const auto& R:L.People)if((R.Position-S.Player).Size()<9)Row+=FString::Printf(TEXT(" person %d at %.1f,%.1f;"),R.Id,R.Position.X,R.Position.Y);
    for(const auto& Q:S.Storm.Loose)if(!Q.State)Row+=FString::Printf(TEXT(" loose %d at %.1f,%.1f;"),Q.Kind,Q.At.X,Q.At.Y);
    for(const auto& Q:Sweeps)if(const auto* B=Residents.Find(Q.Key))Row+=FString::Printf(TEXT(" broom %d at %.1f,%.1f to thing %d;"),Q.Key,B->At.X,B->At.Y,Q.Value);
    UE_LOG(LogTemp,Display,TEXT("Folk near the boss at %.1f,%.1f:%s"),S.Player.X,S.Player.Y,*Row);
}
static FAutoConsoleCommandWithWorld GNear(TEXT("Tide.Near"),TEXT("What stands around the boss, with coordinates, into the log."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Stage)It->Stage->Near();}));
// Tide.Mood <resident by index, -1 all> <0 back to normal|1 day off|2 wants to leave|3 on a course>
static FAutoConsoleCommandWithWorldAndArgs GMood(TEXT("Tide.Mood"),TEXT("Tide.Mood <resident by index, -1 all> <0 as usual|1 day off|2 wants to leave|3 on a course>: to look at how it shows."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        const int Which=Args.Num()?FCString::Atoi(*Args[0]):-1,What=Args.Num()>1?FCString::Atoi(*Args[1]):1;
        for(TActorIterator<AIslandCaptain> It(World);It;++It)
        {
            auto& G=It->Game;auto& L=G.Here();
            for(int I=0;I<L.People.Num();++I)if(Which<0||I==Which)
            {
                auto& R2=L.People[I];if(R2.Age<18)continue;
                R2.Notice=What==2?G.S.Day:0;R2.AwayFor=What==3?int(LeaveTraining):What==1?int(LeaveDayOff):0;R2.AwayFrom=What==1||What==3?G.S.Day:0;R2.AwayTo=What==1||What==3?G.S.Day+2:0;R2.Resting=What==1||What==3;
            }
            G.Schedule(L);
        }
    }));
void FIslandStage::Fill(ACoastalScene& Scene)
{
    int N=0;static int Told=0;const bool Tell=Told!=Lots.Num();Told=Lots.Num();
    for(const auto& Pair:Lots)
    {
        const auto& L=*Pair.Value;int I=0;
        if(Tell)
        {
            FString Row;for(const auto& S:L.Posts){const V Q=L.Root.InverseTransformPosition(V(S.At.X*Unit,S.At.Y*Unit,S.Floor));Row+=FString::Printf(TEXT(" [%d at %.0f %.0f %.0f yaw %.0f lintel %.0f]"),int(S.What),Q.X,Q.Y,Q.Z,S.Yaw-L.Root.Rotator().Yaw,S.Lintel>0?S.Lintel-L.Root.GetTranslation().Z:0.);}
            UE_LOG(LogTemp,Display,TEXT("Folk lot kind %d: %d seats, %d tables, %d in line, %d open, posts%s"),L.Kind,L.Seats.Num(),L.Tables.Num(),L.Line.Num(),L.Open.Num(),*Row);
        }
        auto Put=[&](const P& At,double Yaw,double Z,EAct Do,int Kind,double High)
        {
            if(N>=Most)return;
            FLook Look=PortraitLook(NamedFaces+Hash(Pair.Key,I++)%(PortraitVariants-NamedFaces));if(Kind>=0)Uniform(Look,Kind);
            FPose Q=Act(Do,Time,Pair.Key*17+I);if(High>0)Perch(Q,Look,High,Do);
            Scene.Crowd->Show(UIslandCrowd::Extra(2,N++),Look,Q,FTransform(FRotator(0,Yaw,0),V(At.X*Unit,At.Y*Unit,Z)));
        };
        if(Packed==1||Packed==2)for(int K=0;K<L.Posts.Num();++K)Put(L.Posts[K].At,L.Posts[K].Yaw,L.Posts[K].Lintel>0?FMath::Min(L.Posts[K].Floor,L.Posts[K].Lintel-196):L.Posts[K].Floor,JobAct(L.Kind,L.Posts[K].What,K,K*31+Pair.Key,Time),L.Kind,0);
        if(Packed==1||Packed==2)for(int K=0;K<L.Tables.Num();++K)Put(L.Tables[K].At,L.Tables[K].Yaw,Floor(L.Tables[K].At),K%2?EAct::Serve:EAct::Check,L.Kind,0);
        if(Packed==6)for(int K=0;K<L.Seats.Num();++K)for(int J=K+1;J<L.Seats.Num();++J)if(const auto &S=L.Seats[K],&S2=L.Seats[J];S.What==EUse::Bench&&S2.What==EUse::Bench&&(S.At-S2.At).Size()*Unit<86&&FMath::Abs(FMath::FindDeltaAngleDegrees(S.Yaw,S2.Yaw))<5)Put((S.At+S2.At)*.5,S.Yaw,S.Floor,EAct::Nap,-1,S.High);
        if(Packed==1||Packed==3)for(const auto& S:L.Seats)Put(S.At,S.Yaw,S.Floor,S.What==EUse::Lounge?EAct::Lounge:L.Kind==Kitchen||L.Kind==Barbecue?EAct::SitEat:EAct::SitSip,-1,S.High);
        if(Packed==1||Packed==4)for(int K=0;K<FMath::Min(8,L.Line.Num());++K)Put(L.Line[K],K?AngleOf(L.Line[K-1]-L.Line[K]):L.DoorYaw,Floor(L.Line[K]),K%2?EAct::Phone:EAct::Idle,-1,0);
        if(Packed==1||Packed==5)for(const auto& S:L.Rim)Put(S.At,S.Yaw,Floor(S.At),I%3==0?EAct::Snap:I%3==1?EAct::Admire:EAct::Photo,-1,0);
        if(Packed==5&&L.Rim.IsEmpty())for(const P& Q:L.Open)Put(Q,L.DoorYaw+180,Floor(Q),EAct::Idle,-1,0);
    }
}
struct FCastMember {double Floor=0;FLook Look;EAct Act=EAct::Idle;FVector2D At=FVector2D::ZeroVector;double Yaw=0,Speed=-1,Phase=0;int Seed=0;EHold Hold=EHold::None;bool Still=false;};
static TArray<FCastMember> Lineup;static bool OnCpu=false;
static void Line(const TArray<FString>& Args,UWorld*)
{
    Lineup.Reset();
    const int Set=Args.Num()?FCString::Atoi(*Args[0]):0;
    const double X=Args.Num()>1?FCString::Atod(*Args[1]):4,Y=Args.Num()>2?FCString::Atod(*Args[2]):0;
    const int Columns=Args.Num()>3?FCString::Atoi(*Args[3]):8;const double Gap=Args.Num()>4?FCString::Atod(*Args[4]):.17,Yaw=Args.Num()>5?FCString::Atod(*Args[5]):206;
    TArray<FCastMember> All;
    auto Add=[&](const FLook& L,EAct A=EAct::Idle){FCastMember& M=All.AddDefaulted_GetRef();M.Look=L;M.Act=A;M.Seed=All.Num();return All.Num()-1;};
    if(Set==0)for(int I=0;I<int(EHair::Count);++I){FLook L=PortraitLook(8+I*3);L.Hat=EHat::None;L.Wear=EWear::None;L.Hair=EHair(I);L.Lash=I>=int(EHair::Bob)&&I<=int(EHair::Pixie);static const C K[]={0x2f2826,0x54392c,0x6d4531,0xa8744a};L[Folk::Hair]=I==int(EHair::Thin)?0xc9cbcd:K[I%4];Add(L);}
    if(Set==1)for(int I=0;I<16;++I){FLook L=PortraitLook(8+I*5);L.Hair=I%2?EHair::Crop:EHair::Long;L.Lash=I%2==0;L.Hat=I<8?EHat(I+1):EHat::None;if(I>=8)L.Wear=EWear((I-8)%4);if(I>=8&&I<13)L.Bag=EBag(I-7);L.Bag=I<8?EBag::None:L.Bag;Add(L);}
    if(Set==2)for(int I=0;I<16;++I){FLook L=PortraitLook(8+I*6);L.Hat=EHat::None;L.Over=EOver::None;L.Bag=EBag::None;if(I<11)L.Top=ETop(I);else {L.Top=ETop::Tee;L.Over=EOver(1+(I-11)%4);}L.Low=ELow(I%6);L.Shoe=EShoe(I%4);Add(L);}
    if(Set==3)for(int I=0;I<8;++I)Add(PortraitLook(I));
    if(Set==4)
    {
        int N=0;for(int T=0;T<CountGuestTypes;++T)for(int Again=0;Again<(T==Retired6?1:2);++Again)
        {
            FTIGuest G;G.Id=100+T*7+Again;G.Type=T;G.Look=T*911+Again*37;G.Size=T==Retired6?5:T==Family?4:T==Couple?2:1;
            for(int M=0;M<G.Size;++M)Add(LookOf(G,M));++N;
        }
    }
    if(Set==5)
    {
        static const int Kinds[]={JuiceBar,Bakery,Cafe,Market,GiftShop,Kitchen,Barbecue,Inn,Clinic,Beach,SurfShop,Farm,ParcelStation,Fishery,Mill,Workshop,Recycle,Museum,Cinema,Station,Camp,-2,School};
        int N=0;for(int K:Kinds){FLook L=PortraitLook(8+(N*11)%80);Uniform(L,K);Add(L);++N;}
    }
    if(Set==6)for(int I=0;I<int(EAct::Chop);++I)Add(PortraitLook(8+(I*13)%80),EAct(I));
    if(Set>=100)for(int I=Set-100;I<Set-94&&I<int(EAct::Count);++I)Add(PortraitLook(8+(I*13)%80),EAct(I)); // six acts from number Set-100
    if(Set==7)for(int I=1;I<int(EHold::Count);++I){const int N=Add(PortraitLook(8+(I*13)%80));All[N].Hold=EHold(I);}
    if(Set==8)for(double S:{130.,435.,620.})for(int I=0;I<8;++I){const int N=Add(PortraitLook(8+I));All[N].Speed=S;All[N].Phase=I/8.;All[N].Still=true;}
    if(Set==9)for(int I=0;I<48;++I)Add(PortraitLook(8+I*17%136));
    if(Set==12) // raincoats and days off
    {
        for(int I=0;I<4;++I){FLook L=I?PortraitLook(8+I*13):PlayerLook(0,0,0);Raincoat(L);Add(L);}
        for(int I=0;I<8;++I){FTIPerson R;R.Id=3+I*5;R.Age=24+I*6;Add(LookOf(R,-3));}
    }
    if(Set==11)for(int I:{9,18,22,30,37,46,51,64,77,85,101})Add(PortraitLook(I));
    if(Set==10)for(double Q:{150.,435.,620.}){const int N=Add(PortraitLook(11+int(Q)%7));All[N].Speed=Q;}
    OnCpu=Args.Num()>6;const double R=FMath::DegreesToRadians(Yaw);const FVector2D Back(-FMath::Cos(R),-FMath::Sin(R)),Side(Back.Y,-Back.X);
    for(int I=0;I<All.Num();++I){All[I].At=FVector2D(X,Y)+Back*(I/Columns*Gap*1.35)+Side*((I%Columns-(Columns-1)*.5)*Gap);All[I].Yaw=Yaw;}
    Lineup=MoveTemp(All);
}
static FAutoConsoleCommandWithWorldAndArgs GLine(TEXT("Tide.Cast"),TEXT("Tide.Cast <set> <x> <y> [columns] [gap] [yaw] [cpu]: a line of people for looking at clothes, poses and gaits. -1 clears."),FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Line));
#endif


void ACoastalScene::AnimatePeople(AIslandCaptain& Captain,double Dt)
{
    if(!Crowd)Crowd=UIslandCrowd::Start(*this);
    if(!Stage)Stage=MakeShared<FIslandStage>();
    const double Began=FPlatformTime::Seconds();
#if TIDE_TOOLS
    Stage->Alone=Lineup.Num()>0;
#endif
    Stage->Run(*this,Captain,Dt);
#if TIDE_TOOLS
    int N=0;Clay::Batch All;All.Deform=true;All.SeasonId=Season;const double Stand=95;
    if(Lineup.Num())
    {
        FBox2D Room(ForceInit);double High=-1e9;for(const auto& M:Lineup){Room+=M.At*Unit;High=FMath::Max(High,WorldAt(Island,M.At,0).Z);}
        for(auto& M:Lineup)M.Floor=High+Stand;
        const FVector2D Mid=Room.GetCenter(),Size=Room.GetSize()+FVector2D(420,420);All.Box(V(Mid.X,Mid.Y,High+Stand-60),V(Size.X,Size.Y,120),0xdfe4e6);
    }
    for(const auto& M:Lineup)
    {
        FPose Pose=M.Speed>0?Walk(M.Still?M.Phase:WorldTime*StrideAt(M.Speed).Rate+M.Phase,M.Speed):Act(M.Act,M.Act>=EAct::Chop?FMath::Frac(WorldTime*.9):WorldTime,M.Seed);
        if(Seated(M.Act))Perch(Pose,M.Look,M.Act==EAct::Lounge?33:44,M.Act);
        if(M.Hold!=EHold::None){Pose=Act(EAct::Sip,0,M.Seed);Pose.Right=M.Hold;}
        const FTransform At(FRotator(0,M.Yaw,0),V(M.At.X*Unit,M.At.Y*Unit,M.Floor));
        if(OnCpu)DrawCharacter(All,M.Look,Pose,At,Captain.LiveZoom<1700?0:1);else Crowd->Show(UIslandCrowd::Extra(1,N++),M.Look,Pose,At);
    }
    if(Lineup.Num()||PeopleLayer->GetNumSections())All.Bake(PeopleLayer,Base,0,true);
    if(Packed)Stage->Fill(*this);
#endif
    for(auto* Module:Modules())Module->Cast(Captain,WorldTime);
    Crowd->Finish(Base);
    Crowd->Acting+=((FPlatformTime::Seconds()-Began)*1000.-Crowd->Acting)*.05;
}
