#include "IslandLines.h"
#include "CoastalScene.h"
#include "IslandAbroad.h"
#include "IslandAviation.h"
#include "IslandCaptain.h"
#include "IslandCost.h"
#include "IslandCrowd.h"
#include "IslandFair.h"
#include "IslandFestival.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "IslandModules.h"
#include "IslandRiders.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandTraffic.h"
#include "IslandTransit.h"
#include "TideIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Tide;
using namespace Tide::Clay;
using Craft::EShip;

// ---------------------------------------------------------------- the timetable: nothing here knows about pictures

namespace Tide::Clay::Lines
{
using namespace Craft;
namespace
{
constexpr double Fast=400,Taxi=170,Shove=112,Lift0=430,Turnabout=1930,Spin=6.5,RunUp=1750;   // cm a minute. A minute is a third of a second
struct FLeg {double Exit,Heading,Roll,RollTime,Back,BackTime,LineTime;bool Around;};
// The way in: straight off the runway if there is room to slow down, otherwise to its end, round and back.
FLeg LegOf(int Level,const FVisit& F)
{
    FLeg L;const FGlide& G=F.Way;const double E=G.Side,Y=StandY(Level,F.Stand),Down=-E*(2500-G.Inset),Wide0=RunX-StandX,Near=Y-E*Wide0;L.Around=(Near-Down)*E<1650;L.LineTime=StandLong*1.5/Taxi;
    if(!L.Around){L.Heading=E;L.Exit=Near;L.Roll=FMath::Abs(Near-Down);L.RollTime=2*L.Roll/(Fast+Taxi);L.Back=L.BackTime=0;}
    else{L.Heading=-E;L.Exit=Y+E*Wide0;L.Roll=FMath::Abs(E*Turnabout-Down);L.RollTime=2*L.Roll/(Fast+70);L.Back=FMath::Abs(E*Turnabout-L.Exit);L.BackTime=L.Back/Taxi+1.5;}
    return L;
}
// The way out: pushed back along the same line, then to the start unless there is enough runway ahead.
struct FExit {double Push,Start,TaxiTime;bool Around;};
FExit ExitOf(int Level,const FVisit& F)
{
    const FGlide& G=F.Way;const auto L=LegOf(Level,F);FExit X;X.Push=(StandLong+110)*1.35/Shove;X.Start=L.Exit-L.Heading*110;X.Around=L.Heading==G.Side;X.TaxiTime=X.Around?FMath::Abs(G.Side*Turnabout-X.Start)/Taxi+2.5:2.;return X;
}
double Ramp(double T,double D){T=FMath::Max(0.,T);return T<1.5?T*T/3.*Taxi:FMath::Min(D,(T-.75)*Taxi);}
double Up(double D,double Slope,double Soft0){return D<=0?0:Slope*(FMath::Sqrt(D*D+Soft0*Soft0)-Soft0);}
}
double Inbound(int Level,const FVisit& F){const auto L=LegOf(Level,F);return (L.RollTime+(L.Around?Spin+L.BackTime:0)+L.LineTime)/F.Hurry;}
double Outbound(int Level,const FVisit& F){const auto X=ExitOf(Level,F);return (X.Push+X.TaxiTime+(X.Around?Spin:0)+2*RunUp/Lift0)/F.Hurry;}
double PushTime(const FVisit& F){return (StandLong+110)*1.35/Shove/F.Hurry;}
FPosture Where(int Level,const FVisit& F,double Minute)
{
    FPosture Q;const FGlide& G=F.Way;const double E=G.Side,T=(Minute-F.Land)*F.Hurry,Out=(Minute-F.Leave)*F.Hurry;const auto L=LegOf(Level,F);const double Y=StandY(Level,F.Stand),Down=-E*(2500-G.Inset);
    auto Face0=[&](P Way){Q.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X));};
    if(T<-46)return Q;
    Q.Seen=true;
    if(T<0)
    {
        const double D=-T*Fast*(1-T*.004);Q.At=V(RunX,Down-E*D,Up(D,G.Slope,360));Face0(P(0,E));Q.Pitch=-1.2+5.6*FMath::Exp(-D/900.);Q.Pace=Fast;Q.Gear=1-FMath::SmoothStep(5200.,6800.,D);Q.Roll=FMath::Sin(D*.0011)*1.6*FMath::SmoothStep(300.,2400.,D);return Q;
    }
    if(Out<0||Minute<F.Leave)
    {
        double U=T;
        if(U<L.RollTime){const double V1=L.Around?70:Taxi,D=Fast*U-(Fast-V1)*U*U/(2*L.RollTime);Q.At=V(RunX,Down+E*D,0);Face0(P(0,E));Q.Pace=Fast-(Fast-V1)*U/L.RollTime;Q.Pitch=4.4*FMath::Exp(-U*1.1)-1.1*FMath::SmoothStep(1.,2.4,U)*(1-FMath::SmoothStep(L.RollTime*.6,L.RollTime,U));return Q;}
        U-=L.RollTime;
        if(L.Around)
        {
            if(U<Spin){const double A=FMath::SmoothStep(0.,1.,U/Spin)*PI;Q.At=V(RunX-46*FMath::Sin(A),E*Turnabout,0);Face0(P(-FMath::Sin(A),E*FMath::Cos(A)));Q.Pace=60;return Q;}
            U-=Spin;if(U<L.BackTime){Q.At=V(RunX,E*(Turnabout-FMath::Min(L.Back,Ramp(U,L.Back))),0);Face0(P(0,-E));Q.Pace=Taxi;return Q;}
            U-=L.BackTime;
        }
        const double W=FMath::Clamp(U/L.LineTime,0.,1.);P At,Way;StandWay(StandLong*W*(1.5-.5*W*W),Y,L.Heading,At,Way);Q.At=V(At.X,At.Y,0);Face0(Way);Q.Pace=Taxi*(1-W*W);if(W>=1)Q.Pace=0;return Q;
    }
    const auto X=ExitOf(Level,F);double U=Out;
    if(U<X.Push){const double W=FMath::SmoothStep(0.,1.,U/X.Push);P At,Way;StandWay(StandLong-(StandLong+110)*W,Y,L.Heading,At,Way);Q.At=V(At.X,At.Y,0);Face0(Way);Q.Pace=Shove;Q.Pushed=true;return Q;}
    U-=X.Push;double Start=X.Start;
    if(X.Around)
    {
        const double D=FMath::Abs(E*Turnabout-Start);if(U<X.TaxiTime){Q.At=V(RunX,Start+E*FMath::Min(D,Ramp(U,D)),0);Face0(P(0,E));Q.Pace=Taxi;return Q;}
        U-=X.TaxiTime;Start=E*Turnabout;if(U<Spin){const double A=FMath::SmoothStep(0.,1.,U/Spin)*PI;Q.At=V(RunX-46*FMath::Sin(A),Start,0);Face0(P(-FMath::Sin(A),E*FMath::Cos(A)));Q.Pace=60;return Q;}
        U-=Spin;
    }
    else{if(U<X.TaxiTime){Q.At=V(RunX,Start,0);Face0(P(0,-E));Q.Pace=0;return Q;}U-=X.TaxiTime;}
    // Down the runway and up.
    const double Acc=Lift0*Lift0/(2*RunUp),Tl=Lift0/Acc,D=U<Tl?.5*Acc*U*U:RunUp+(U-Tl)*Lift0+(U-Tl)*(U-Tl)*1.6,Air=D-RunUp;Face0(P(0,-E));Q.At=V(RunX,Start-E*D,Up(Air,G.Climb,520));Q.Pace=FMath::Min(Lift0,Acc*U);
    Q.Pitch=9.5*FMath::SmoothStep(-260.,260.,Air)*(1-.35*FMath::SmoothStep(2500.,8000.,Air));Q.Gear=1-FMath::SmoothStep(900.,2300.,Air);Q.Roll=-5*FMath::SmoothStep(5000.,9000.,Air);Q.At.X-=900*FMath::Square(FMath::Max(0.,(Air-5000)/6000));Q.Yaw+=E*9*FMath::SmoothStep(5000.,9000.,Air);Q.Seen=Air<17500;
    return Q;
}
void Timetable(int Level,const FGlide& G,TArrayView<const FWish> Wanted,TArray<FVisit>& Out)
{
    // The minute of landing belongs to the simulation. Which stand, how long they stay and when they leave is found here, so that never
    // two of them need the runway at once. On a busy day everybody taxies faster.
    const TArray<FVisit> Kept=Out;const int Gates=Stands(Level),Old=Kept.Num();if(!Wanted.Num())return;
    double Gap=600;for(int I=1;I<Wanted.Num();++I)Gap=FMath::Min(Gap,Wanted[I].Land-Wanted[I-1].Land);
    for(const double Hurry:{1.,1.25,1.5,1.8,2.2,2.7,3.3})
    {
        Out=Kept;bool Fine=true;for(const auto& W:Wanted){FVisit F;F.Size=FMath::Clamp(W.Size,0,Level-1);F.Country=W.Country;F.Land=W.Land;F.Leave=1.e6;F.Hurry=Hurry;F.Way=G;Out.Add(F);}
        auto Landing=[&](FVisit F,bool Placed){double In=Placed?Inbound(Level,F):0;if(!Placed)for(F.Stand=0;F.Stand<Gates;++F.Stand)In=FMath::Max(In,Inbound(Level,F));return P(F.Land-9,F.Land+In-StandLong*.75/Taxi/F.Hurry);};auto Starting=[&](const FVisit& F){return P(F.Leave+PushTime(F)-4,F.Leave+Outbound(Level,F)+2);};
        for(int I=Old;I<Out.Num();++I)
        {
            auto& F=Out[I];double Free[3]={0,0,0};int Best=(I-Old)%Gates;for(int J=0;J<I;++J)if(Out[J].Stand<Gates)Free[Out[J].Stand]=FMath::Max(Free[Out[J].Stand],Out[J].Leave+PushTime(Out[J])+1);
            for(int K=0;K<Gates;++K)if(const int S=(I-Old+K)%Gates;Free[S]<Free[Best]-1&&Free[Best]>F.Land)Best=S;
            F.Stand=Best;const double In=Inbound(Level,F);Fine&=Free[Best]<=F.Land+In-StandLong*1.5/Taxi/Hurry;
            F.Leave=F.Land+In+FMath::Clamp(Gates*Gap-In-Outbound(Level,F)-14,26.,100.);
            for(int Step=0;Step<240;++Step)
            {
                const P Mine=Starting(F);double Wait=0;for(int J=0;J<Out.Num();++J)if(J!=I){const P A=Landing(Out[J],J<I);if(Mine.X<A.Y&&Mine.Y>A.X)Wait=FMath::Max(Wait,A.Y-Mine.X);if(J<I){const P B=Starting(Out[J]);if(Mine.X<B.Y&&Mine.Y>B.X)Wait=FMath::Max(Wait,B.Y-Mine.X);}}
                if(Wait<=0)break;F.Leave+=Wait+.5;
            }
            if(F.Leave+Outbound(Level,F)>Dusk-4)F.Leave=1.e6;            // too late, it sleeps here
        }
        if(Fine)return;
    }
}
}
using namespace Tide::Clay::Lines;

// ---------------------------------------------------------------- reviews

#if TIDE_TOOLS
namespace
{
FAutoConsoleCommandWithWorldAndArgs GLines(TEXT("Tide.Lines"),TEXT("Tide.Lines routes <n> [size] | transit <ships and planes a day> | cruise | rocket [0] | where | place <kind> [level] [turn] (first lot near the town where the rules allow it) : what comes and goes, for reviews. -1 gives it back to the simulation."),
FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World)
{
    if(A.Num()>1&&A[0]==TEXT("place"))
    {
        for(TActorIterator<AIslandCaptain> It(World);It;++It)
        {
            auto& G=It->Game;auto& Land=G.Here();const int Kind=FCString::Atoi(*A[1]),Only=A.Num()>3?FCString::Atoi(*A[3]):-1;const bool Was0=G.OpenAll;G.OpenAll=true;double Best=1.e9;FIntPoint Where0(0,0);int Turn=0;
            for(int X=-18;X<=34;++X)for(int Y=-26;Y<=26;++Y)for(int R=0;R<4;++R)
            {
                if(Only>=0&&R!=Only)continue;
                const auto Q=G.Quote(Kind,{X,Y},false,R,0);if(!Q.Issue.IsEmpty()&&Q.Link>=0)continue;
                if(!Q.Issue.IsEmpty()&&Q.Issue!=TEXT("需要连接道路")&&!Q.Issue.Contains(TEXT("路")))continue;
                const double Far=(Pt({X,Y})-P(3,1)).Size()+(Q.Link<0?6:0);if(Far<Best){Best=Far;Where0={X,Y};Turn=R;}
            }
            G.OpenAll=Was0;if(Best>1.e8){UE_LOG(LogTemp,Display,TEXT("Tide.Lines place %d: no room"),Kind);continue;}
            FCells Lot;CellsOf(Kind,Where0,Turn,Lot);Land.Nodes.RemoveAll([&](const FTINode& N){return Lot.Contains(N.Cell);});
            auto& B=G.Add(Land,Kind,Where0,0,Turn,true);B.Level=A.Num()>2?FMath::Clamp(FCString::Atoi(*A[2]),1,3):1;B.Hours=0;B.Online=true;G.Rebuild(Land);++G.SceneRevision;++G.Revision;UE_LOG(LogTemp,Display,TEXT("Tide.Lines place %d at %d %d turn %d"),Kind,Where0.X,Where0.Y,Turn);
        }
        return;
    }
    for(TActorIterator<ACoastalScene> It(World);It;++It)if(auto* L=It->Lines.Get())
    {
        const int N=A.Num()>1?FCString::Atoi(*A[1]):1;if(!A.Num())continue;
        if(A[0]==TEXT("where")){for(const auto& X:L->Parts)if(X.Value&&X.Value->IsVisible()){const FVector Q=X.Value->GetComponentLocation()/Unit;UE_LOG(LogTemp,Display,TEXT("Tide.Lines %s at %.1f %.1f %.1f"),*X.Key.ToString(),Q.X,Q.Y,Q.Z);int No=-1;FVector At;const FVector Way(.6,.2,-.7);const bool Hit=L->ShipUnder(X.Value->GetComponentLocation()-Way*6000,Way,&No,&At);if(X.Key.ToString().StartsWith(TEXT("Pass")))UE_LOG(LogTemp,Display,TEXT("Tide.Lines pick %d no %d, beside it %d"),int(Hit),No,int(L->ShipUnder(X.Value->GetComponentLocation()-Way*6000+FVector(1200,0,0),Way)));}continue;}
        if(A[0]==TEXT("routes"))L->Routes=N<0?-1:N+100*(A.Num()>2?FCString::Atoi(*A[2]):3);else if(A[0]==TEXT("transit"))L->Transit=N;else if(A[0]==TEXT("cruise"))L->Cruise=N;else if(A[0]==TEXT("rocket")){L->Blast=0;L->Burst=N==0;}
    }
}));
}
#endif

// ---------------------------------------------------------------- keeping it in the scene

ACoastalScene* UIslandLines::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandLines* UIslandLines::Start(ACoastalScene& Scene){return NewObject<UIslandLines>(&Scene);}
UStaticMesh* UIslandLines::Shape(int Key,TFunctionRef<void(Batch&)> Draw,double Soft0,double GroundZ)
{
    auto& Mesh=Shapes.FindOrAdd(Key);if(!Mesh){Batch M;Draw(M);if(Soft0>0)M.Occlude(Soft0,GroundZ);Mesh=MakeStaticMesh(this,M,Scene()->Base);}
    return Mesh;
}
UStaticMesh* UIslandLines::ShipShape(EShip Kind){return Shape(100+int(Kind),[&](Batch& M){Craft::Ship(M,Kind);});}
UStaticMeshComponent* UIslandLines::Part(FName Name,UStaticMesh* Mesh,bool Shadow)
{
    auto& Slot=Parts.FindOrAdd(Name);
    if(!Slot)
    {
        Slot=NewObject<UStaticMeshComponent>(Scene());Slot->SetMobility(EComponentMobility::Movable);Slot->SetupAttachment(Scene()->GetRootComponent());
        Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);Slot->SetCanEverAffectNavigation(false);Slot->SetGenerateOverlapEvents(false);Slot->SetCastShadow(Shadow);Slot->RegisterComponent();
    }
    if(Slot->GetStaticMesh()!=Mesh)Slot->SetStaticMesh(Mesh);
    return Slot;
}
void UIslandLines::Put(FName Name,UStaticMesh* Mesh,const FTransform& At,bool Shadow)
{
    auto* X=Part(Name,Mesh,Shadow);if(!X->IsVisible())X->SetVisibility(true);
    if(!X->GetComponentTransform().Equals(At,.02))X->SetWorldTransform(At);
}
void UIslandLines::Hide(FName Name){if(auto* X=Parts.FindRef(Name).Get();X&&X->IsVisible())X->SetVisibility(false);}
void UIslandLines::Say(ENoise What,const V& At){if(Jump)return;Noises.Add({What,At,++NoiseCount});if(Noises.Num()>16)Noises.RemoveAt(0,Noises.Num()-16);}
FTransform UIslandLines::Float(const FTransform& Frame,P At,P Way,double Phase,double Swell)const
{
    const V W=Frame.TransformVectorNoScale(V(Way.X,Way.Y,0)).GetSafeNormal(),Aside(-W.Y,W.X,0),Q=Frame.TransformPosition(V(At.X,At.Y,0));
    const V Ahead=(W+V(0,0,FMath::Sin(Beat*.71+Phase)*.008*Swell*Wild)).GetSafeNormal(),Over=(V::UpVector+Aside*FMath::Sin(Beat*.83+Phase*2)*.012*Swell*Wild).GetSafeNormal();
    return FTransform(FRotationMatrix::MakeFromXZ(-Ahead,Over).ToQuat(),V(Q.X,Q.Y,Sea+FMath::Sin(Beat*.77+Phase)*1.8*Swell*Wild));
}
void UIslandLines::Clear()
{
    for(auto& X:Parts)if(X.Value)X.Value->SetVisibility(false);
    for(auto& X:Rows)if(X.Value)X.Value->ClearInstances();
    RowKeys.Reset();Flights.Reset();Ships.Reset();Jets.Reset();ShipKey=JetKey=FieldKey=0;NextLook=0;Closed=-1;Passing.Reset();Round.Reset();RoundFar.Reset();Noises.Reset();Craft::ForgetDuties();Field=Port=Pier=Station=Pad=Power=FLot();
    DayKey=GlideKey=RoundKey=CableKey=0;Island=Day=-1;Clock=-1;TankerAt=-1;TankerDay=-1;Rise=-1;PadDay=0;Jump=true;
}
void UIslandLines::Prepare(const FSim& Sim)
{
    const auto& T=Sim.S.Transit;if(ShipsPerDay(Sim,T.ShipFee)>0)for(EShip Kind:{EShip::Boxes,EShip::BoxesBig,EShip::Bulk,EShip::Cars,EShip::Crude})ShipShape(Kind);
    if(PlanesPerDay(Sim,T.AirFee)>0)Shape(70,[](Batch& M){Craft::TinyJet(M);},0);
    if(Port.Id){ShipShape(EShip::Feeder);for(int I=0;I<10;++I)Shape(300+I,[&](Batch& M){Craft::Box(M,V::ZeroVector,0,Craft::Dye(I));});}else if(Power.Id)ShipShape(EShip::Tanker);
    if(Pier.Id)ShipShape(EShip::Cruise);if(Station.Id)ShipShape(EShip::Patrol);
    if(Pad.Id){Shape(80+Pad.Level,[&](Batch& M){Craft::Rocket(M,V::ZeroVector,Pad.Level);});Shape(84,[](Batch& M){Craft::RocketFire(M);},0);}
    if(Field.Id&&Sim.S.Aviation.Routes.Num())
    {
        Shape(64,[](Batch& M){Craft::BagTrain(M,V::ZeroVector,0,2,5);},.6,0);Shape(65,[](Batch& M){Craft::FuelTruck(M,V::ZeroVector,0);},.6,0);Shape(66,[](Batch& M){Craft::Tug(M,V::ZeroVector,0);},.6,0);
        if(Field.Level==1)Shape(60,[](Batch& M){Craft::StairTruck(M,V::ZeroVector,0,Craft::PlaneOf(0).Sill);},.6,0);
    }
    if(Field.Id)for(const auto& R:Sim.S.Aviation.Routes)
    {
        const int Size=FMath::Clamp(R.Size,0,Field.Level-1);Shape(10+Size,[&](Batch& M){Craft::PlaneBody(M,Size);});Shape(20+Size*8+R.Country,[&](Batch& M){Craft::PlaneDress(M,Size,R.Country);});Shape(50+Size,[&](Batch& M){Craft::PlaneGear(M,Size);},0);
        if(!Size)Shape(56,[](Batch& M){Craft::Propeller(M);},0);
    }
}
void UIslandLines::Refresh(const FSim& Sim)
{
    const auto& L=Sim.Here();if(Sim.S.Local!=Island){Clear();Island=Sim.S.Local;LastEvent=Sim.EventSerial;}
    auto Find=[&](int Kind,FLot& Out){Out=FLot();for(const auto& B:L.Places)if(B.Kind==Kind&&B.Ready()&&B.Level>=Out.Level){Out.Id=B.Id;Out.Level=FMath::Clamp(B.Level,1,3);Out.Root=LotRoot(Island,B);if(Out.Level==3)break;}};
    Find(Airport,Field);if(const auto* Gate=L.ById(L.Nearest(Airport,L.Dock));Gate&&Gate->Ready()){Field.Id=Gate->Id;Field.Level=FMath::Clamp(Gate->Level,1,3);Field.Root=LotRoot(Island,*Gate);}Find(CargoPort,Port);Find(CruisePier,Pier);if(const auto* Gate=L.ById(L.Nearest(CruisePier,L.Dock));Gate&&Gate->Ready()){Pier.Id=Gate->Id;Pier.Level=FMath::Clamp(Gate->Level,1,3);Pier.Root=LotRoot(Island,*Gate);}Find(Patrol,Station);Find(LaunchPad,Pad);Find(Diesel,Power);Moored=Berthed=false;Quays.Reset();if(Pier.Id)for(const auto& B:L.Places)if(B.Id!=Pier.Id&&(Plans[B.Kind].Site==OnQuay||Plans[B.Kind].Site==OnWater||B.Kind==Tide::Pier))ForCells(B,[&](FIntPoint Q){Quays.Add(Pt(Q)*Unit);});Prepare(Sim);
    if(Field.Id)
    {
        // Come in over the sea, or over whatever is lowest, and high enough above every roof.
        uint32 Key=HashCombine(uint32(Field.Id*7+Field.Level),LandStamp(Island));for(const auto& B:L.Places)if(!IsRoad(B.Kind))Key=HashCombine(Key,uint32(FMap::Id(B.Cell)*128+B.Kind));
        if(Key!=GlideKey)
        {
            GlideKey=Key;double Best=1.e9;
            for(double E:{1.,-1.})
            {
                struct FTop {double D,Z;};TArray<FTop> Tops;double Wet0=0;
                for(int I=1;I<=14;++I){const V Q=Field.Root.TransformPosition(V(Craft::RunX,-E*(2500+I*400.),0));const P C0(Q.X/Unit,Q.Y/Unit);if(!FMap::Inside(Cell(C0))){++Wet0;continue;}if(Coast(Island,C0)<0)++Wet0;else Tops.Add({I*400.,Ground(Island,C0)-Field.Root.GetLocation().Z+190});}
                for(const auto& B:L.Places)if(B.Id!=Field.Id&&!IsRoad(B.Kind)&&B.Kind!=Garden&&B.Kind!=int(Tide::Field))
                {
                    const V Q=Field.Root.InverseTransformPosition(LotRoot(Island,B).GetLocation());const double Half=FMath::Max(HalfOf(B.Kind).X,HalfOf(B.Kind).Y)*Unit,D=-E*Q.Y-2500;if(FMath::Abs(Q.X-Craft::RunX)>Half+330||D<-Half||D>9000)continue;
                    const auto* Life=Kit::LifeOf(B);Tops.Add({FMath::Max(60.,D-Half),Q.Z+(Life?Life->High:260)+70});
                }
                for(double Inset:{450.,800.,1150.})
                {
                    double Slope=.17,Climb=.24;for(const auto& Q:Tops){const double A=Q.D+Inset,B=Q.D+500;Slope=FMath::Max(Slope,Q.Z/(FMath::Sqrt(A*A+360.*360)-360));Climb=FMath::Max(Climb,Q.Z/(FMath::Sqrt(B*B+520.*520)-520));}
                    const double Bad=Slope*3+Climb+Inset*.0003-Wet0*.05;if(Bad<Best){Best=Bad;Glide={E,FMath::Min(.5,Slope),FMath::Min(.62,Climb),Inset};}
                }
            }
        }
    }
    if(Station.Id&&RoundKey!=LandStamp(Island)*8+uint32(Island)+1)
    {
        // A line that keeps the same distance from the beach all the way round.
        RoundKey=LandStamp(Island)*8+uint32(Island)+1;Round.Reset();RoundFar.Reset();const P Mid(Island?5:8,0);constexpr int N=96;TArray<double> Far;for(int I=0;I<N;++I){const P D(FMath::Cos(I*2*PI/N),FMath::Sin(I*2*PI/N));double R=26;while(R>4&&Coast(Island,Mid+D*R)<-7.2)R-=.12;Far.Add(R);}
        for(int I=0;I<=N;++I){double R=0;for(int J=-4;J<=4;++J)R+=FMath::Max(Far[(I+J+N)%N],Far[I%N]-.4)/9;const P Q=(Mid+P(FMath::Cos(I*2*PI/N),FMath::Sin(I*2*PI/N))*R)*Unit;RoundFar.Add(Round.Num()?RoundFar.Last()+P::Distance(Q,Round.Last()):0);Round.Add(Q);}
    }
    {
        // From the cable station down the beach and on along the sea bed.
        uint32 Key=HashCombine(LandStamp(Island),uint32(L.Places.Num()));TArray<const FTIPlace*> All;for(const auto& B:L.Places)if(B.Kind==CableStation&&B.Ready()){Key=HashCombine(Key,uint32(FMap::Id(B.Cell)*8+B.Turn*2+int(B.Level>1)));All.Add(&B);}
        if(Key!=CableKey)
        {
            CableKey=Key;Batch M;
            for(const auto* B:All)
            {
                const FTransform Root=LotRoot(Island,*B);const P Mid=Pt(B->Cell);int Best=0;double Low=1.e9;const P Way[4]={P(-1,0),P(1,0),P(0,-1),P(0,1)};for(int I=0;I<4;++I){const V D=Root.TransformVectorNoScale(V(Way[I].X,Way[I].Y,0));double Z=Ground(Island,Mid+P(D.X,D.Y)*.84)+(I?0:-1);if(Z<Low){Low=Z;Best=I;}}
                bool Clear=true;{const V D=Root.TransformVectorNoScale(V(Way[Best].X,Way[Best].Y,0));for(int J=1;J<=6&&Clear;++J){const P Q=Mid+P(D.X,D.Y)*J;if(Coast(Island,Q)<0)break;const auto* O=L.At(Tide::Cell(Q));Clear=!O||O->Id==B->Id;}}if(!Clear)continue;      // somebody built there: it goes on under the ground
                const double Side=Best==2?1:Best==3?-1:(B->Cell.X+B->Cell.Y)&1?1:-1;const P Local=Best<2?P(Best?240:-240,-Side*70):P(-120,Best==2?-240:240),O(-Way[Best].Y,Way[Best].X);
                for(int C0=0;C0<(B->Level>1?2:1);++C0)
                {
                    const V From=Root.TransformPosition(V(Local.X+O.X*C0*44,Local.Y+O.Y*C0*44,0)),D=Root.TransformVectorNoScale(V(Way[Best].X,Way[Best].Y,0)),Aside(-D.Y,D.X,0);TArray<V> Path;
                    for(int I=0;I<44;++I){const V Q=From+D*(I*48.)+Aside*(FMath::Sin(I*.42+C0)*18*FMath::Min(1.,I/6.));const P T(Q.X/Unit,Q.Y/Unit);const double Z=Ground(Island,T);Path.Add(V(Q.X,Q.Y,Z+11));if(Z<-96)break;}if(Ground(Island,P(Path.Last().X/Unit,Path.Last().Y/Unit))>-60)continue;      // no sea on this side
                    const Kit::FSkin Rubber0(M,ESurf::Plastic);Kit::Pipe(M,Path,10,0x2b3238,8);for(int I=3;I+1<Path.Num();I+=5)Kit::Pipe(M,{Path[I],Path[I]+(Path[I+1]-Path[I])*.18},11.6,I%2?Kit::Yellow:Kit::White,8);
                }
            }
            if(M.Pos.IsEmpty())Hide(TEXT("Cable"));else{auto& Mesh=Shapes.FindOrAdd(-1);Mesh=MakeStaticMesh(this,M,Scene()->Base);auto* X=Part(TEXT("Cable"),Mesh);X->SetVisibility(true);X->SetWorldTransform(FTransform::Identity);}
        }
    }
}
// Boxes on a deck or on the quay. One row of instances per colour, filled again only when something changed.
void UIslandLines::Boxes(FName Name,UStaticMeshComponent* Parent,const TArray<TPair<uint32,FTransform>>& All,uint32 Key)
{
    if(RowKeys.FindRef(Name)==Key&&Key)return;
    RowKeys.Add(Name,Key);
    for(int I=0;I<10;++I)
    {
        const uint32 K=Craft::Dye(I);TArray<FTransform> At;for(const auto& X:All)if(X.Key==K)At.Add(X.Value);
        const FName Row(*(Name.ToString()+FString::FromInt(I)));auto& Slot=Rows.FindOrAdd(Row);if(!Slot&&At.IsEmpty())continue;
        if(!Slot)
        {
            Slot=NewObject<UInstancedStaticMeshComponent>(Scene());Slot->SetMobility(EComponentMobility::Movable);Slot->SetupAttachment(Parent?static_cast<USceneComponent*>(Parent):Scene()->GetRootComponent());Slot->SetStaticMesh(Shape(300+I,[&](Batch& M){Craft::Box(M,V::ZeroVector,0,K);}));
            Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);Slot->SetCanEverAffectNavigation(false);Slot->SetGenerateOverlapEvents(false);Slot->RegisterComponent();
        }
        Slot->ClearInstances();if(At.Num())Slot->AddInstances(At,false,!Parent);
    }
}

// ---------------------------------------------------------------- aeroplanes

// What the simulation has on its timetables today. Whoever is under way when a timetable changes finishes the trip.
void UIslandLines::PlanDay(AIslandCaptain& Captain,double Time)
{
    if(!Jump&&Time<NextLook&&Time>NextLook-1.)return;
    NextLook=Time+.5;const auto& G=Captain.Game;const auto& S=G.S;TArray<FWish> Wanted;
    if(Field.Id)
    {
        if(Routes>=0)for(int I=0,N=Routes%100;I<N;++I)Wanted.Add({Routes/100>2?(I+1)%3:Routes/100,I%int(CountCountries),515.+int((I+.5)*660/N)});
        else for(const auto& One:Tide::Flights(G,S.Day))if(S.Aviation.Routes.IsValidIndex(One.Route)){const auto& R=S.Aviation.Routes[One.Route];Wanted.Add({R.Size,R.Country,double(One.Minute)});}
    }
    uint32 Key=HashCombine(HashCombine(uint32(S.Day),GlideKey),uint32(Field.Id*8+Field.Level));for(const auto& W:Wanted)Key=HashCombine(Key,uint32(int(W.Land)*64+W.Size*8+W.Country+1));Key|=1;
    if(Key!=DayKey)
    {
        const bool Same=!Jump&&FieldKey==uint32(S.Day*64+Field.Id*4096+Field.Level)&&DayKey;FieldKey=uint32(S.Day*64+Field.Id*4096+Field.Level);DayKey=Key;
        if(Same){Flights.RemoveAll([&](const FVisit& F){return Now<F.Land-46||Now>F.Leave+95;});Wanted.RemoveAll([&](const FWish& W){return W.Land<Now+46||Flights.ContainsByPredicate([&](const FVisit& F){return FMath::Abs(F.Land-W.Land)<20;});});}else Flights.Reset();
        if(Field.Id)Timetable(Field.Level,Glide,Wanted,Flights);
    }
    auto Trips=[&](TArray<FTrip>& All,const TArray<int>& Fresh,double Half)
    {
        uint32 K=uint32(S.Day)*31+uint32(Fresh.Num());for(int M:Fresh)K=HashCombine(K,uint32(M));uint32& Known=&All==&Ships?ShipKey:JetKey;if(K==Known&&!Jump)return;
        const bool Under=!Jump&&Known;Known=K;if(Under)All.RemoveAll([&](const FTrip& X){return FMath::Abs(Now-X.Abeam)>Half;});else All.Reset();
        for(int I=0;I<Fresh.Num();++I)if(!Under||Fresh[I]-Half>Now-Half*.1)All.Add({double(Fresh[I]),I,-1});
    };
    auto Even=[](int N){TArray<int> Out;for(int I=0;I<N;++I)Out.Add(380+int((I+.5)*912/N));return Out;};
    Trips(Ships,!Good?TArray<int>():Transit>=0?Even(Transit):PassingShips(G,S.Day),Crossing*.5);Trips(Jets,Transit>=0?Even(Transit):PassingPlanes(G,S.Day),Overhead*.5);
}
void UIslandLines::Fly(AIslandCaptain& Captain,double Time)
{
    PlanDay(Captain,Time);auto& Stage=*Scene();constexpr int Most=6;static const FName Names0[Most][5]={{TEXT("PlaneA"),TEXT("PlaneADress"),TEXT("PlaneAGear"),TEXT("PlaneAPropL"),TEXT("PlaneAPropR")},{TEXT("PlaneB"),TEXT("PlaneBDress"),TEXT("PlaneBGear"),TEXT("PlaneBPropL"),TEXT("PlaneBPropR")},{TEXT("PlaneC"),TEXT("PlaneCDress"),TEXT("PlaneCGear"),TEXT("PlaneCPropL"),TEXT("PlaneCPropR")},{TEXT("PlaneD"),TEXT("PlaneDDress"),TEXT("PlaneDGear"),TEXT("PlaneDPropL"),TEXT("PlaneDPropR")},{TEXT("PlaneE"),TEXT("PlaneEDress"),TEXT("PlaneEGear"),TEXT("PlaneEPropL"),TEXT("PlaneEPropR")},{TEXT("PlaneF"),TEXT("PlaneFDress"),TEXT("PlaneFGear"),TEXT("PlaneFPropL"),TEXT("PlaneFPropR")}};
    // In a gale nobody comes or goes. Whoever is here stays on the stand.
    if(!Flying)Closed=Jump||Closed<0?(Jump?0:Now):Closed;else Closed=-1;
    bool Used[Most]={};if(Field.Id){auto& Duty=Craft::DutyOf(Field.Id);for(double& X:Duty.Arm)X=0;}
    for(int I=0;I<Flights.Num();++I)
    {
        const auto& F=Flights[I];if(Now<F.Land-46||Now>F.Leave+95)continue;
        if(!Flying&&(F.Land>Closed||Now>F.Leave))continue;
        const auto Q=Where(Field.Level,F,Now);if(!Q.Seen)continue;
        const int K=I%Most;if(Used[K])continue;Used[K]=true;const double Away=(Q.At-V(Craft::RunX,0,0)).Size2D(),Grow=1-FMath::SmoothStep(15500.,18200.,Away);
        const FTransform At=FTransform(FRotator(-Q.Pitch,Q.Yaw+180,-Q.Roll),Q.At+V(0,0,Q.Pace>60&&Q.At.Z<1&&!Captain.Subtle?FMath::Sin(Now*21)*.7:0),V(FMath::Max(.02,Grow)))*Field.Root;
        Put(Names0[K][0],Shape(10+F.Size,[&](Batch& M){Craft::PlaneBody(M,F.Size);}),At);Put(Names0[K][1],Shape(20+F.Size*8+F.Country,[&](Batch& M){Craft::PlaneDress(M,F.Size,F.Country);}),At);
        if(Q.Gear>.02){const auto& Pl=Craft::PlaneOf(F.Size);Put(Names0[K][2],Shape(50+F.Size,[&](Batch& M){Craft::PlaneGear(M,F.Size);},0),FTransform(FRotator::ZeroRotator,V(0,0,(1-Q.Gear)*(Pl.Mid-Pl.Tall*.6)),V(1,1,Q.Gear))*At);}else Hide(Names0[K][2]);
        for(int J=0;J<2;++J)
        {
            if(F.Size){Hide(Names0[K][3+J]);continue;}
            const double Alive=FMath::SmoothStep(F.Leave-9,F.Leave-2,Now)+1-FMath::SmoothStep(F.Land+Inbound(Field.Level,F)+1,F.Land+Inbound(Field.Level,F)+6,Now);Put(Names0[K][3+J],Shape(56,[](Batch& M){Craft::Propeller(M);},0),FTransform(FRotator(0,0,FMath::Fmod(Now*Alive*(J?710.:-710.)+J*31,360.)),Craft::PropAt(J)+V(-6,0,0))*At);
        }
        // Rubber on the ground, wheels up.
        if(!Jump&&Was<F.Land&&Now>=F.Land){const V Wheel0=At.TransformPosition(V(20,0,0));Say(ENoise::TouchDown,Wheel0);if(Stage.Fx)for(double E:{-1.,1.})for(int J=0;J<5;++J){Fx::FMote M;M.Look=float(Fx::Puff);M.Life=float(1.1+Noise(J,I,3)*.7);M.Tint=float(0xe7ebee);M.Speed=FVector3f(Field.Root.TransformVectorNoScale(V(E*(30+J*14),F.Way.Side*(260-J*34),36+J*12)));M.Drag=2.2f;M.Weight=-20;M.From=float(20+J*4);M.To=float(74+J*16);M.Power=.72f;M.Wind=.3f;Stage.Fx->Throw(M,Field.Root.TransformPosition(V(Craft::RunX+E*64,-F.Way.Side*(2500-F.Way.Inset)+F.Way.Side*J*16,14)),J*.045);}}
        const double Roll=F.Leave+Outbound(Field.Level,F)-8.1/F.Hurry;if(Was<Roll&&Now>=Roll)Say(ENoise::TakeOff,At.GetLocation());
        if(Q.At.Z<1&&Q.Pace>300&&Stage.Fx&&!Jump&&int(Now*2.)!=int(Was*2.)){Fx::FMote M;M.Look=float(Fx::Puff);M.Life=1.2f;M.Tint=float(0xe9edf0);M.Speed=FVector3f(Field.Root.TransformVectorNoScale(FRotator(0,Q.Yaw,0).RotateVector(V(-160,0,30))));M.Drag=1.6f;M.From=16;M.To=90;M.Power=.26f;Stage.Fx->Throw(M,At.TransformPosition(V(Craft::PlaneOf(F.Size).Long*.5,0,60)));}
        Apron(Captain,K,F,Time);
        if(Stage.Nightfall()>.02f&&Q.At.Z<900)Stage.Shine(1430000+K,At.TransformPosition(V(-Craft::PlaneOf(F.Size).Long*.5-60,0,90)),0xfff2d8,.8f,900,0);
    }
    for(int K=0;K<Most;++K)if(!Used[K]&&Parts.Contains(Names0[K][0])){for(const FName& Name:Names0[K])Hide(Name);for(const TCHAR* Name:{TEXT("Stairs"),TEXT("Bags"),TEXT("Tug"),TEXT("Fuel")})Hide(FName(Name,K+1));}
}
// Whoever is busy around an aeroplane on its stand, and the people who get off and on.
void UIslandLines::Apron(AIslandCaptain& Captain,int K,const FVisit& F,double Time)
{
    using namespace Craft;auto& Stage=*Scene();const double T0=F.Land+Inbound(Field.Level,F),T1=F.Leave,Y=StandY(Field.Level,F.Stand);const auto& Pl=PlaneOf(F.Size);const FName Stairs0(TEXT("Stairs"),K+1),Bags0(TEXT("Bags"),K+1),Tug0(TEXT("Tug"),K+1),Fuel0(TEXT("Fuel"),K+1);
    const double Heading=Where(Field.Level,F,T0+.1).Yaw>0?1:-1,DoorY=Y+Heading*-Pl.Door;const bool Bridge0=Field.Level>1;
    const double In=FMath::SmoothStep(T0+1.5,T0+7,Now)*(1-FMath::SmoothStep(T1-8,T1-2.5,Now));
    if(Bridge0){auto& D=DutyOf(Field.Id);D.Arm[F.Stand]=In;D.Way[F.Stand]=Heading;D.Door[F.Stand]=Pl.Sill;D.DoorY[F.Stand]=-Pl.Door;D.ArmLong[F.Stand]=P(StandX-Pl.Wide-30-PivotX,Pl.Door).Size();}
    if(!Bridge0&&In>.001)Put(Stairs0,Shape(60+F.Size,[&](Batch& M){StairTruck(M,V::ZeroVector,0,Pl.Sill);},.6,0),FTransform(FRotator(0,180,0),V(FMath::Lerp(GateX+140.,StandX-Pl.Wide-3,In),DoorY,3))*Field.Root);else Hide(Stairs0);
    // Suitcases come and go behind the wing on the far side.
    {const double B=FMath::SmoothStep(T0+3,T0+12,Now)*(1-FMath::SmoothStep(T1-16,T1-5,Now));if(B>.001)Put(Bags0,Shape(64,[](Batch& M){BagTrain(M,V::ZeroVector,0,2,5);},.6,0),FTransform(FRotator(0,Heading*90,0),V(StandX+Pl.Wide+96,Y-Heading*(150+620*(1-B)),3))*Field.Root);else Hide(Bags0);}
    {const double B=FMath::SmoothStep(T0+12,T0+22,Now)*(1-FMath::SmoothStep(T1-30,T1-20,Now));if(B>.001&&T1-T0>70)Put(Fuel0,Shape(65,[](Batch& M){FuelTruck(M,V::ZeroVector,0);},.6,0),FTransform(FRotator(0,Heading*-90,0),V(StandX+Pl.Wide+110,Y+Heading*(150+700*(1-B)),3))*Field.Root);else Hide(Fuel0);}
    // The tug takes hold of the nose, pushes, lets go and drives home.
    {
        const auto X=Where(Field.Level,F,Now);const double Push=PushTime(F);const double Came=FMath::SmoothStep(T1-12,T1-3,Now),Gone=FMath::SmoothStep(T1+Push,T1+Push+9,Now);
        if(Came>.001&&Gone<.999){const V Fore=FRotator(0,X.Yaw,0).Vector(),Nose=(X.Pushed||Now<T1?X.At:Where(Field.Level,F,T1+Push-.01).At)+(X.Pushed||Now<T1?Fore:V(0,Heading,0))*(Pl.Long*.36+110);const V Home(GateX+110,Y+Heading*(Pl.Long*.5+210),0);const V At=FMath::Lerp(FMath::Lerp(Home,Nose,Came),V(GateX+150,Nose.Y,0),Gone);const double Yaw=Gone>0?FMath::Lerp(X.Pushed?X.Yaw+180:Heading*-90+0.,180.,FMath::Min(1.,Gone*3)):X.Yaw+180;Put(Tug0,Shape(66,[](Batch& M){Tug(M,V::ZeroVector,0);},.6,0),FTransform(FRotator(0,Yaw+180,0),At+V(0,0,4))*Field.Root);}else Hide(Tug0);
    }
    // People between the stairs and the hall. Who comes out at the front is a real guest and belongs to the crowd.
    const V Mid=Field.Root.TransformPosition(V(GateX,DoorY,0));if(FVector::Dist2D(Mid,Eye)>Reach+1600||!Good)return;
    constexpr double Pace=300;const double Step=Pace*Captain.Duration/60.;auto W=[&](double X,double E,double Z){return Field.Root.TransformPosition(V(X,E,Z));};const int Count=F.Size==0?7:F.Size==1?10:13;
    auto Walk=[&](int First,double From,double Gap,TArrayView<const V> Way,bool Cases,int Seed)
    {
        for(int I=0;I<Count;++I){const double Gone=(Now-From-I*Gap-Noise(I,Seed,5)*.5)*Step;if(Gone>0&&Gone<9000)Fleet::Stroll(Stage.Crowd,1000+K*40+First+I,Fleet::Cast((I/2*5+Seed)%int(CountGuestTypes),Seed*41+I/2,I%2),Way,Gone,Pace,Cases&&I%4!=1);}
    };
    const int Seed=int(F.Land)*3+F.Country;
    if(!Bridge0)
    {
        const double Foot=StandX-Pl.Wide-3-FMath::Max(150.,Pl.Sill*1.5)-46;const V Ashore[]={W(StandX-Pl.Wide-34,DoorY,Pl.Sill+3),W(Foot,DoorY,4),W(GateX+80,FMath::Lerp(DoorY,Y,.7),4),W(GateX+4,Y,5)},Aboard[]={W(GateX+4,Y+30,5),W(GateX+90,FMath::Lerp(DoorY,Y,.6),4),W(Foot,DoorY,4),W(StandX-Pl.Wide-34,DoorY,Pl.Sill+3)};
        Walk(0,T0+8,.62,MakeArrayView(Ashore),true,Seed);Walk(20,T1-31,.72,MakeArrayView(Aboard),true,Seed+7);
    }
}
// A trip keeps its component from one end to the other.
int UIslandLines::Slot(TArray<FTrip>& All,FTrip& One,int Most,double Half)
{
    if(One.Slot<0){uint32 Taken=0;for(const auto& X:All)if(X.Slot>=0&&FMath::Abs(Now-X.Abeam)<=Half)Taken|=1u<<X.Slot;for(int K=0;K<Most;++K)if(!(Taken>>K&1)){One.Slot=K;break;}}
    return One.Slot;
}
// Eleven kilometres up, as far as the eye is concerned: tiny, slow, a white line that fades.
void UIslandLines::Above(AIslandCaptain& Captain)
{
    auto& Stage=*Scene();const auto& S=Captain.Game.S;static const FName Names0[]={TEXT("OverA"),TEXT("OverB"),TEXT("OverC")};bool Used[3]={};
    for(auto& X:Jets)
    {
        const int I=X.No;const double At0=X.Abeam-Overhead*.5,T=(Now-At0)/Overhead;if(T<0||T>1)continue;
        const int K=Slot(Jets,X,3,Overhead*.5);if(K<0)continue;Used[K]=true;const double A=(I%2?PI:0)+(.62+Noise(S.Day,I,9)*.7)*(I%3?1:-1),Off=(Noise(S.Day,I,11)-.5)*7000,High=3500+Noise(S.Day,I,13)*500;const V Way(FMath::Cos(A),FMath::Sin(A),0),Aside(-Way.Y,Way.X,0),Mid(1500,0,High);auto On=[&](double U){return Mid+Aside*Off+Way*((U-.5)*34000);};
        const V Q=On(T);Put(Names0[K],Shape(70,[](Batch& M){Craft::TinyJet(M);},0),FTransform(FRotator(0,FMath::RadiansToDegrees(A)+180,0),Q,V(.62)),false);
        const double Step=78,Far=T*34000,Old=FMath::Max((Was-At0)/Overhead*34000,Far-2600);if(!Jump&&Stage.Fx)for(double D=FMath::CeilToDouble(FMath::Max(0.,Old)/Step)*Step;D<Far;D+=Step){Fx::FMote M;M.Look=float(Fx::Puff);M.Life=7.f;M.Tint=float(0xffffff);M.From=44;M.To=84;M.Power=.42f;M.Drag=.2f;Stage.Fx->Throw(M,On(D/34000)-Way*70-V(0,0,4));}
    }
    for(int K=0;K<3;++K)if(!Used[K])Hide(Names0[K]);
}

// ---------------------------------------------------------------- ships

// Straight in from the sea, one long curve, alongside. Local to a quay whose water lies towards +X. Run: cm to go. Way: where the bow points.
static void Alongside(double X0,double E,double R,double Run,P& At,P& Way)
{
    constexpr double Most=1.02;const double A=FMath::Min(Run/R,Most),Rest=FMath::Max(0.,Run-R*Most);At=P(X0+R*(1-FMath::Cos(A))+Rest*FMath::Sin(Most),E*(R*FMath::Sin(A)+Rest*FMath::Cos(Most)));Way=P(-FMath::Sin(A),-E*FMath::Cos(A));
}
static void CastOff(double X0,double E,double R,double Run,P& At,P& Way)
{
    constexpr double Most=1.16;const double A=FMath::Min(Run/R,Most),Rest=FMath::Max(0.,Run-R*Most);At=P(X0+R*(1-FMath::Cos(A))+Rest*FMath::Sin(Most),-E*(R*FMath::Sin(A)+Rest*FMath::Cos(Most)));Way=P(FMath::Sin(A),-E*FMath::Cos(A));
}
void UIslandLines::Tracks(TArray<V>& Lie,TArray<V>& Ways)const
{
    using namespace Craft;auto Add=[](TArray<V>& Out,const V& Q,double R){Out.Add(V(Q.X,Q.Y,R));};P At,Way;
    if(Port.Id)
    {
        const auto Size=SizeOf(EShip::Feeder);for(double E:{-1.,1.})for(double Run=0;Run<12000;Run+=350){Alongside(ShipX,E,2300,Run,At,Way);Add(Ways,Port.Root.TransformPosition(V(At.X+Aground,At.Y,0)),420);CastOff(ShipX+150,E,2300,Run,At,Way);Add(Ways,Port.Root.TransformPosition(V(At.X+Aground,At.Y,0)),420);}
        for(double Y=-Size.Long*.5;Y<=Size.Long*.5;Y+=Size.Long*.2)Add(Lie,Port.Root.TransformPosition(V(ShipX+Aground,Y,0)),Size.Wide*.5+130);
    }
    if(Pier.Id)
    {
        const auto Size=SizeOf(EShip::Cruise);const double E=Pier.Root.InverseTransformPosition(V(Scene()->Harbour?Scene()->Harbour->Now.Berth.At.X*Unit:0,Scene()->Harbour?Scene()->Harbour->Now.Berth.At.Y*Unit:0,0)).Y>0?-1:1;const P Off=Berthed?Mooring0:Berthing(E);
        for(double Run=0;Run<17000;Run+=450){Alongside(LinerX+Off.X,E,4300,Run,At,Way);Add(Ways,Pier.Root.TransformPosition(V(At.X,At.Y+Off.Y,0)),560);CastOff(LinerX+Off.X+330,E,4300,Run,At,Way);Add(Ways,Pier.Root.TransformPosition(V(At.X,At.Y+Off.Y,0)),560);}
        for(int I=0;I<=8;++I)Add(Lie,Pier.Root.TransformPosition(V(LinerX+Off.X,Off.Y+(I/8.-.5)*Size.Long,0)),Size.Wide*.5+150);
    }
    for(const P& Q:Round)Add(Ways,V(Q.X,Q.Y,0),260);
}
// The canoes come past there: whoever can wait does.
bool UIslandLines::Yields(P At,double Radius,double Ahead)const
{
    const auto* Fair=Scene()->Fair.Get();return Fair&&!Jump&&Fair->Passing(V(At.X,At.Y,0),Radius,Ahead);
}
// White water at the stern, and thinner white water that starts at the bow and runs along both sides.
void UIslandLines::Wash(FName Name,const FTransform& At,double Long,double Wide,double Speed,double Time)
{
    auto* Boats=Scene()->Traffic.Get();if(!Boats)return;
    Boats->Trail(Name,At,Long*.46,Wide*.95,Speed,Time);Boats->Trail(FName(Name,8),At,-Long*.43,Wide*1.12,Speed*.52,Time);
}
void UIslandLines::Still(FName Name){if(auto* Boats=Scene()->Traffic.Get()){Boats->Still(Name);Boats->Still(FName(Name,8));}}
void UIslandLines::Strait(AIslandCaptain& Captain,double Time)
{
    auto& Stage=*Scene();const auto& S=Captain.Game.S;constexpr int Most=9;Passing.Reset();bool Used[Most]={};static const FName Names0[]={TEXT("PassA"),TEXT("PassB"),TEXT("PassC"),TEXT("PassD"),TEXT("PassE"),TEXT("PassF"),TEXT("PassG"),TEXT("PassH"),TEXT("PassI")};
    constexpr double Way0=37000;                                  // half way it is abeam of the island, and that is when the fee is due
    for(auto& Trip:Ships)
    {
        const int I=Trip.No;const double T=(Now-Trip.Abeam)/Crossing+.5;if(T<0||T>1)continue;
        const int K=Slot(Ships,Trip,Most,Crossing*.5);if(K<0)continue;Used[K]=true;const double E=(I+S.Day)%2?1:-1;static constexpr EShip Kinds[]={EShip::Boxes,EShip::Bulk,EShip::BoxesBig,EShip::Crude,EShip::Cars,EShip::Boxes};const EShip Kind=Kinds[(I*2+S.Day+int(Noise(S.Day,I,19)*3))%6];
        const double Y=E*(T*2-1)*Way0,X=Lane+(E>0?-1300:1300)+900*FMath::Cos(Y/Way0*PI*.5);const FTransform At=Float(FTransform::Identity,P(X,Y),P(-900*FMath::Sin(Y/Way0*PI*.5)*PI*.5/Way0*E,E).GetSafeNormal(),I*1.7,.35);const double Grow=FMath::SmoothStep(0.,.05,T)*(1-FMath::SmoothStep(.95,1.,T));FTransform Seen=At;Seen.SetScale3D(V(FMath::Max(.02,Grow)));
        Put(Names0[K],ShipShape(Kind),Seen);const auto Size=Craft::SizeOf(Kind);Passing.Add({Names0[K],I,At,Kind});Wash(Names0[K],At,Size.Long,Size.Wide,Minutes>0?235:0,Time);
        if(Stage.Nightfall()>.02f)Stage.Shine(1440000+K,At.TransformPosition(V(Size.Long*.3,0,Size.High)),0xffedc8,.7f,1500,0);
    }
    for(int K=0;K<Most;++K)if(!Used[K]){Hide(Names0[K]);Still(Names0[K]);}
}
bool UIslandLines::ShipUnder(V From,V Ray,int* Which,V* Where0)const
{
    double Near=1.e12;bool Found=false;Ray=Ray.GetSafeNormal();
    for(const auto& X:Passing)
    {
        // The ray in the space of the hull, against a box a little larger than the ship.
        const auto Size=Craft::SizeOf(X.Kind);const V A=X.At.InverseTransformPosition(From),D=X.At.InverseTransformVectorNoScale(Ray),Lo(-Size.Long*.5-160,-Size.Wide*.5-160,-60),Hi(Size.Long*.5+160,Size.Wide*.5+160,Size.High+80);double T0=0,T1=1.e12;
        for(int I=0;I<3;++I){if(FMath::Abs(D[I])<1.e-9){if(A[I]<Lo[I]||A[I]>Hi[I])T1=-1;continue;}double P0=(Lo[I]-A[I])/D[I],P1=(Hi[I]-A[I])/D[I];if(P0>P1)Swap(P0,P1);T0=FMath::Max(T0,P0);T1=FMath::Min(T1,P1);}
        if(T1>=T0&&T0<Near){Near=T0;Found=true;if(Which)*Which=X.No;if(Where0)*Where0=X.At.GetLocation();}
    }
    return Found;
}
// A small box ship, every day at the same hour. The cranes take six boxes off under each of them and put six others on.
void UIslandLines::Feeder(AIslandCaptain& Captain,double Time)
{
    using namespace Craft;static const FName Name(TEXT("Feeder"));auto& Stage=*Scene();if(!Port.Id){Hide(Name);if(RowKeys.Num()){RowKeys.Reset();for(auto& X:Rows)if(X.Value)X.Value->ClearInstances();}Still(Name);return;}
    constexpr double Come=9*60+10,Way0=58;double Go=14*60+50+Waits[0];const int Many=Cranes(Port.Level);if(FMath::Abs(Now-Go)<2.&&Yields(P(Port.Root.TransformPosition(V(ShipX+1500,0,0))),3200,24)){Waits[0]+=Minutes;Go+=Minutes;}const double T=Now-Come,Off=Now-Go;const double E=Port.Root.InverseTransformPosition(V(Stage.Harbour?Stage.Harbour->Now.Berth.At.X*Unit:0,Stage.Harbour?Stage.Harbour->Now.Berth.At.Y*Unit:0,0)).Y>0?-1:1;
    // Somebody may have built the quay where the tide hardly comes. She drops her anchor off the beach then, and the cranes stand still.
    if(!Moored){Moored=true;for(Aground=0;Aground<1600;Aground+=100){bool Wet=true;for(double Y:{-560.,-280.,0.,280.,560.}){const V Q=Port.Root.TransformPosition(V(ShipX+Aground,Y,0));Wet&=Coast(Island,P(Q.X/Unit,Q.Y/Unit))<(Aground>0?-1.6:-.12);}if(Wet)break;}}
    const bool Here=Good&&Aground<1600&&T>-Way0&&Off<Way0+6,Works=Here&&Aground<1;P At(ShipX,0),Way(0,-E);
    if(T<0)Alongside(ShipX,E,2300,12500*FMath::Pow(FMath::Clamp(-T/Way0,0.,1.),2.1),At,Way);else if(Off>0){const double Side0=FMath::SmoothStep(0.,9.,Off)*150;CastOff(ShipX+Side0,E,2300,13500*FMath::Pow(FMath::Clamp((Off-5)/Way0,0.,1.),1.9),At,Way);}
    At.X+=Aground;const FTransform Hull=Float(Port.Root,At,Way,1.3,T>0&&Off<0?.25:.6);UStaticMeshComponent* Ship0=nullptr;
    if(Here){Put(Name,ShipShape(EShip::Feeder),Hull);Ship0=Parts[Name];Wash(Name,Hull,SizeOf(EShip::Feeder).Long,SizeOf(EShip::Feeder).Wide,Minutes>0?(T<0?FMath::Min(260.,-T*9):Off>5?FMath::Min(260.,(Off-5)*9):0):0,Time);if(Stage.Nightfall()>.02f)Stage.Shine(1450000,Hull.TransformPosition(V(480,0,360)),0xffedc8,.9f,900,0);}else{Hide(Name);Still(Name);}
    if(Here&&!Jump&&((Was<Come-34&&Now>=Come-34)||(Was<Go+3&&Now>=Go+3)))Say(ENoise::Horn,Hull.GetLocation());
    // Work. One lift after the other, first off, then on.
    auto& Duty=DutyOf(Port.Id);const int Today=Captain.Game.S.Day;const int Set=Today&1;constexpr int Six=6;const double Begin=Come+9,End=Go-9,Each=(End-Begin)/(Six*2),Work=(Now-Begin)/Each;const double Down=Works?FMath::SmoothStep(Come+1.,Come+8.,Now)*(1-FMath::SmoothStep(Go-8.,Go-1.,Now)):0;
    const double High=GirderZ(Port.Level)-RestDrop()-8-BoxHigh;int State[2]={0,0};
    for(int C0=0;C0<Many;++C0)
    {
        double Reach0=-60,Drop=0;uint32 Load=0;const double W=FMath::Clamp(Work-C0*.35,0.,double(Six*2));const int J=FMath::Min(Six*2-1,int(W));const double U=W-J;State[C0]=Aground<1?int(W)*2:0;
        if(Works&&Now>Begin&&Now<End+Each*.35)
        {
            const bool Unload=J<Six;const int N=Unload?J:J-Six;const V From=Unload?ShipSlot(Six-1-N):QuaySlot(1-Set,Six-1-N),To=Unload?QuaySlot(Set,N):ShipSlot(N);const V Last=J==0?V(-60,0,0):J<=Six?QuaySlot(Set,J-1):ShipSlot(J-Six-1);
            auto Ease=[&](double A,double B){return FMath::SmoothStep(A,B,U);};const double Tb=Ease(0,.18),Pick=Ease(.16,.32),Lift1=Ease(.35,.50),Over=Ease(.46,.70),Set0=Ease(.70,.86),Lift2=Ease(.89,1.);
            Reach0=FMath::Lerp(FMath::Lerp(Last.X,From.X,Tb),To.X,Over);Drop=(High-From.Z)*(Pick-Lift1)+(High-To.Z)*(Set0-Lift2);const uint32 Paint=Unload?Dye(Today*7+N*3+C0*5):Dye((Today-1)*7+(Six-1-N)*3+C0*5);if(U>.335&&U<.875){Load=Paint;State[C0]|=1;}else if(U>=.875)State[C0]+=2;
            if(!Jump&&FMath::FloorToInt((Was-Begin)/Each-C0*.35+.12)!=FMath::FloorToInt((Now-Begin)/Each-C0*.35+.12))Say(ENoise::Hoist,Port.Root.TransformPosition(V(ShipX,CraneY(Port.Level,C0),120)));
        }
        else if(Now>=End&&Aground<1)State[C0]=Six*4;else State[C0]=0;
        Duty.Boom[C0]=1-Down;Duty.Reach[C0]=Reach0;Duty.Drop[C0]=Drop;Duty.Load[C0]=Load;
    }
    // Who lies where. State counts half lifts: odd while a box hangs from the crane.
    const uint32 Key=HashCombine(HashCombine(uint32(Today*64+Many),uint32(State[0]*64+State[1])),uint32(Port.Id*4+Port.Level+int(Good)*1024))|1u;const FTransform Berth=FTransform(FRotator(0,E>0?90:-90,0),V(ShipX,0,-DeckZ));
    if(RowKeys.FindRef(TEXT("QuayBox"))!=Key)
    {
        TArray<TPair<uint32,FTransform>> Land,Deck0;
        for(int C0=0;C0<Many;++C0)
        {
            const double Y=CraneY(Port.Level,C0);const int S0=State[C0],Moved=S0/2,Hung=S0&1;
            for(int I=0;I<Six;++I)
            {
                const FTransform Turn0(FRotator(0,90,0));auto Lay=[&](V Q){FTransform X=Turn0;X.SetLocation(Q+V(0,Y,0));return X;};
                if(I<FMath::Min(Six,Moved))Land.Add({Dye(Today*7+I*3+C0*5),Lay(QuaySlot(Set,I))*Port.Root});                       // came ashore today
                if(I<Six-FMath::Max(0,Moved-Six)-(Moved>=Six?Hung:0))Land.Add({Dye((Today-1)*7+I*3+C0*5),Lay(QuaySlot(1-Set,I))*Port.Root}); // still waits to go on board
                if(I<Six-FMath::Min(Six,Moved)-(Moved<Six?Hung:0))Deck0.Add({Dye(Today*7+(Six-1-I)*3+C0*5),Lay(ShipSlot(I)).GetRelativeTransform(Berth)});
                if(Moved>Six&&I<Moved-Six)Deck0.Add({Dye((Today-1)*7+(Six-1-I)*3+C0*5),Lay(ShipSlot(I)).GetRelativeTransform(Berth)});
            }
        }
        for(double Y:{-330.,0.,330.}){bool Served=false;for(int C0=0;C0<Many;++C0)Served|=FMath::Abs(CraneY(Port.Level,C0)-Y)<1;if(!Served)for(int I=0;I<Six;++I)if(I<3||Noise(I,int(Y),Today)>.3){FTransform X(FRotator(0,90,0));X.SetLocation(ShipSlot(I)+V(0,Y,0));Deck0.Add({Dye(Today+I*3+int(Y)/110+20),X.GetRelativeTransform(Berth)});}}
        Boxes(TEXT("QuayBox"),nullptr,Land,Key);if(Ship0||Parts.Contains(Name))Boxes(TEXT("DeckBox"),Parts[Name],Deck0,Key);
    }
    if(Ship0&&RowKeys.FindRef(TEXT("DeckBox"))!=Key)RowKeys.Remove(TEXT("QuayBox"));       // she has just been built: load her in the next frame
    static const FString Prefix(TEXT("DeckBox"));for(auto& X:Rows)if(X.Value&&X.Key.ToString().StartsWith(Prefix)&&X.Value->IsVisible()!=(Ship0!=nullptr))X.Value->SetVisibility(Ship0!=nullptr);
}
// Diesel for the power station comes to the ferry pier as long as there is no port, whenever no ferry wants it.
void UIslandLines::Tanker(AIslandCaptain& Captain,double Time)
{
    static const FName Name(TEXT("Tanker"));auto& Stage=*Scene();const auto& S=Captain.Game.S;const auto* Boats=Stage.Traffic.Get();const bool Wanted=Power.Id&&!Port.Id&&Good&&Stage.Harbour&&Boats;
    if(!Wanted){Hide(Name);Still(Name);TankerDay=-1;return;}
    constexpr double Way0=34,Stay=62;
    if(TankerDay!=S.Day){TankerDay=S.Day;TankerAt=-1;}
    if(TankerAt<0&&Now>6*60+5&&Now<16*60&&int(Now/5)!=int(Was/5)&&!Boats->FerryDue(Now,Now+Way0+Stay+Way0*.5)){TankerAt=Now+Way0;TankerGo=TankerAt+Stay;}
    if(TankerAt<0||Now<TankerAt-Way0||Now>TankerGo+Way0){Hide(Name);Still(Name);return;}
    if(Now>TankerAt&&Now<TankerGo&&Boats->FerryDue(Now,Now+8))TankerGo=Now;     // somebody else needs the pier now
    if((FMath::Abs(Now-TankerGo)<2.||(Now>TankerAt-20&&Now<TankerAt-17))&&Yields(P(Stage.Harbour->Now.Berth.Frame().TransformPosition(V(-2400,0,0))),3000,20)){if(Now<TankerAt)TankerAt+=Minutes;TankerGo+=Minutes;}
    const auto& Berth=Stage.Harbour->Now;const double E=Berth.Side,Shift=8;Harbour::FCourse C0;if(Now<TankerAt)C0=Harbour::Approach(E,10800*FMath::Pow((TankerAt-Now)/Way0,2.2));else if(Now>TankerGo)C0=Harbour::Leave(E,12500*FMath::Pow((Now-TankerGo)/Way0,1.9));else C0=Harbour::Approach(E,0);
    const FTransform At=Float(Berth.Berth.Frame(),C0.At+P(Shift,0),C0.Way,2.2,.5);Put(Name,ShipShape(EShip::Tanker),At);Wash(Name,At,Craft::SizeOf(EShip::Tanker).Long,Craft::SizeOf(EShip::Tanker).Wide,Minutes>0?(Now<TankerAt?FMath::Min(240.,(TankerAt-Now)*12):Now>TankerGo?FMath::Min(240.,(Now-TankerGo)*12):0):0,Time);
}
// Where the big ship finds room: X further out, Y along the shore. Quays, the ferry, the feeder and the beach are in her way.
// If there is no room at all she stays on the roads, well off the pier.
P UIslandLines::Berthing(double E)const
{
    using namespace Craft;const auto Size=SizeOf(EShip::Cruise),Small=SizeOf(EShip::Feeder);const auto* Port0=Scene()->Harbour.Get();P Best(1700,0);double Least=1.e9;
    for(double Out:{0.,170.,380.,900.,1300.,1700.})for(double Shift:{0.,310.,620.,1200.,1900.})for(double Sign:{E,-E})
    {
        if(Shift>700&&Out<700)continue;                          // the gangway has to meet her side
        double Bad=Out*.02+Shift*.012+(Sign!=E?3:0)+(Out>700?45:0);
        for(int I=0;I<=10;++I)for(double W:{-1.,0.,1.})
        {
            const V Q=Pier.Root.TransformPosition(V(LinerX+Out+W*(Size.Wide*.5+30),Sign*Shift+(I/10.-.5)*(Size.Long+80),0));const P At(Q.X,Q.Y);
            if(Coast(Island,At/Unit)>-.9)Bad+=6;
            for(const P& C0:Quays)if(FMath::Abs(C0.X-At.X)<Unit*.5+20&&FMath::Abs(C0.Y-At.Y)<Unit*.5+20){Bad+=14;break;}
            if(Port0){const V F=Port0->Now.Berth.Frame().InverseTransformPosition(V(At.X,At.Y,0));if(F.X>-1120&&F.X<-380&&FMath::Abs(F.Y)<760)Bad+=9;}
            if(Port.Id){const V F=Port.Root.InverseTransformPosition(V(At.X,At.Y,0));if(FMath::Abs(F.X-ShipX-Aground)<Small.Wide*.5+60&&FMath::Abs(F.Y)<Small.Long*.5+40)Bad+=12;}
        }
        if(Bad<Least){Least=Bad;Best=P(Out,Sign*Shift);}
    }
    return Best;
}
void UIslandLines::Liner(AIslandCaptain& Captain,double Time)
{
    using namespace Craft;static const FName Name(TEXT("Cruise")),Gang(TEXT("Gangway"));auto& Stage=*Scene();const auto& S=Captain.Game.S;constexpr double Come=8*60+56,Way0=80;double Go=17*60+Waits[1];if(Pier.Id&&FMath::Abs(Now-Go)<2.&&Yields(P(Pier.Root.TransformPosition(V(Craft::LinerX+1800,0,0))),4200,40)){Waits[1]+=Minutes;Go+=Minutes;}const bool Here=Pier.Id&&Good&&(Cruise>0||(S.Aviation.Cruise>0&&S.Aviation.Cruise==S.Day))&&Now>Come-Way0&&Now<Go+Way0+8;
    if(!Here){Hide(Name);Hide(Gang);Still(Name);return;}
    const double E=Pier.Root.InverseTransformPosition(V(Stage.Harbour?Stage.Harbour->Now.Berth.At.X*Unit:0,Stage.Harbour?Stage.Harbour->Now.Berth.At.Y*Unit:0,0)).Y>0?-1:1,T=Now-Come,Off=Now-Go;
    if(!Berthed){Berthed=true;Mooring0=Berthing(E);}
    const double Clear0=Mooring0.Y,Off0=Mooring0.X;const bool Roads=Off0>700;P At(LinerX+Off0,0),Way(0,-E);
    if(T<0)Alongside(LinerX+Off0,E,4300,17000*FMath::Pow(-T/Way0,2.1),At,Way);else if(Off>0)CastOff(LinerX+Off0+FMath::SmoothStep(0.,16.,Off)*330,E,4300,19000*FMath::Pow(FMath::Clamp((Off-8)/Way0,0.,1.),1.9),At,Way);
    At.Y+=Clear0;const FTransform Hull=Float(Pier.Root,At,Way,.4,.16);Put(Name,ShipShape(EShip::Cruise),Hull);Wash(Name,Hull,SizeOf(EShip::Cruise).Long,SizeOf(EShip::Cruise).Wide,Minutes>0?(T<0?FMath::Min(300.,-T*8):Off>8?FMath::Min(300.,(Off-8)*8):0):0,Time);
    if(!Jump&&((Was<Come-52&&Now>=Come-52)||(Was<Go-4&&Now>=Go-4)||(Was<Go+10&&Now>=Go+10)))Say(ENoise::Horn,Hull.GetLocation()+V(0,0,600));
    if(Stage.Nightfall()>.02f)for(int I=0;I<3;++I)Stage.Shine(1460000+I,Hull.TransformPosition(V(-700+I*700,0,760)),0xffedc8,1.1f,1900,0);
    // The covered way into her side, and everybody who wants to see the island.
    const double Out=FMath::SmoothStep(Come+.5,Come+5,Now)*(1-FMath::SmoothStep(Go-6,Go-1,Now));
    if(Out>.01&&!Roads)Put(Gang,Shape(72,[](Batch& M){using namespace Kit;const FSkin Shell(M,ESurf::Plastic);Soft(M,V(50,0,46),{100,62,84},White,FRotator::ZeroRotator,4);Soft(M,V(94,0,46),{16,74,94},Coral,FRotator::ZeroRotator,4);const FSkin Clear(M,ESurf::Glass);for(double Q:{-1.,1.})Soft(M,V(46,Q*31.6,54),{72,1.6,34},Pane,FRotator::ZeroRotator,.6);}),FTransform(FRotator::ZeroRotator,V(PierEnd-22,0,116),V(FMath::Max(.05,Out*(LinerX+Off0-SizeOf(EShip::Cruise).Wide*.5+6-PierEnd+22)/100),1,1))*Pier.Root);else Hide(Gang);
    if(T<0||Off>0||Roads||FVector::Dist2D(Pier.Root.GetLocation(),Eye)>Reach+1800)return;
    constexpr double Pace=300;const double Step=Pace*Captain.Duration/60.;auto W=[&](double X,double Y,double Z){return Pier.Root.TransformPosition(V(X,Y,Z));};
    // From the ship to the hall and back. In front of the hall they are the real guests of the simulation, from 9:15 to 16:30.
    for(int I=0;I<52;++I)
    {
        const bool Home=I%2==1;const double Lane0=(Noise(I,3,S.Day)-.5)*70+(Home?34:-34);const V Ashore[]={W(PierEnd-60,0,118),W(PierEnd-104,0,118),W(PierEnd-256,0,5),W(PierEnd-330,Lane0,4),W(-250,Lane0,4),W(-372,Lane0*.4,9),W(-480,0,11)},Back0[]={W(-480,0,11),W(-372,Lane0*.4,9),W(-250,Lane0,4),W(PierEnd-330,Lane0,4),W(PierEnd-256,0,5),W(PierEnd-104,0,118),W(PierEnd-60,0,118)};
        const double From=Home?16*60+12+I/2*.95:Come+7.5+I/2*.95,Gone=(Now-From)*Step;if(Gone<=0||Gone>9000)continue;
        Fleet::Stroll(Stage.Crowd,1400+I,Fleet::Cast((I/2*4+S.Day)%int(CountGuestTypes),S.Day*67+I/4,I/2%2),Home?MakeArrayView(Back0):MakeArrayView(Ashore),Gone,Pace,false);
    }
}
void UIslandLines::Guard(AIslandCaptain& Captain,double Time)
{
    static const FName Name(TEXT("Guard"));auto& Stage=*Scene();if(!Station.Id||!Good||Round.Num()<3){Hide(Name);Still(Name);return;}
    const double Long=RoundFar.Last(),D=FMath::Fmod(Flow*430-Waits[2]+Station.Id*977.+Long*64,Long);auto On=[&](double S0){S0=FMath::Fmod(S0+Long,Long);int I=0;int A=0,B=RoundFar.Num()-1;while(B-A>1){I=(A+B)/2;(RoundFar[I]<=S0?A:B)=I;}return FMath::Lerp(Round[A],Round[A+1],(S0-RoundFar[A])/FMath::Max(1.,RoundFar[A+1]-RoundFar[A]));};
    if(Yields(On(D+500),1900,9))Waits[2]+=Minutes*Captain.Duration/60.*430;
    const FTransform At=Float(FTransform::Identity,On(D),(On(D+160)-On(D-160)).GetSafeNormal(),.9,1.3);Put(Name,ShipShape(EShip::Patrol),FTransform(At.GetRotation(),At.GetLocation(),V(1.35)));Wash(Name,At,430,84,Minutes>0?430:0,Time);
    if(Stage.Nightfall()>.02f)Stage.Shine(1470000,At.TransformPosition(V(-120,0,190)),0xcfe6ff,.8f,900,0);
}

// ---------------------------------------------------------------- the rocket

void UIslandLines::Launch(AIslandCaptain& Captain)
{
    using namespace Craft;static const FName Name(TEXT("Rocket")),Fire0(TEXT("RocketFire"));auto& Stage=*Scene();const auto& G=Captain.Game;
    for(const auto& E:G.Recent)if(E.Serial>LastEvent&&E.Kind==EHappen::RocketUp&&E.Island==Island&&!Jump){Blast=0;Burst=E.A==0;}
    LastEvent=FMath::Max(LastEvent,G.EventSerial);
    if(!Pad.Id){Blast=-1;Hide(Name);Hide(Fire0);return;}
    auto& Duty=DutyOf(Pad.Id);if(Duty.Gone&&Rise<0&&G.S.Day>PadDay)Duty.Gone=false;                       // the next one stands there in the morning
    if(Blast>=0){Blast=-1;Rise=Flow;Puffed=0;PadDay=G.S.Day;Duty.Gone=true;Say(ENoise::Rocket,Pad.Root.TransformPosition(V(PadX,0,PadZ)));}
    if(Rise<0){Hide(Name);Hide(Fire0);return;}
    const double T=Flow-Rise,Up0=FMath::Max(0.,T-2.6),End=Burst?7.4:19.;const V Foot(PadX,0,PadZ+22);
    // Slow at first, as if it had to think about it, then faster and faster, leaning out to sea.
    const double Z=34*Up0*Up0+6.2*Up0*Up0*Up0,Lean=FMath::Clamp((Up0-4)*.034,0.,.42);const V Sea0=[&]{const P C0(Pad.Root.GetLocation().X/Unit,Pad.Root.GetLocation().Y/Unit);const P D=(C0-P(Island?5:8,0)).GetSafeNormal();return D.IsNearlyZero()?V(1,0,0):V(D.X,D.Y,0);}();
    const V Base0=Pad.Root.TransformPosition(Foot),Dir=(V::UpVector+Sea0*FMath::Tan(Lean)).GetSafeNormal(),At=Base0+V(0,0,Z)+Sea0*Z*FMath::Tan(Lean)*.45;const double Shiver=T<3.4&&!Captain.Subtle?FMath::Sin(Flow*61)*1.2:0;
    const FQuat Turn=FQuat::FindBetweenNormals(V::UpVector,Dir)*Pad.Root.GetRotation();const bool Flies=T<End;
    if(Flies){Put(Name,Shape(80+Pad.Level,[&](Batch& M){Rocket(M,V::ZeroVector,Pad.Level);}),FTransform(Turn,At+V(Shiver,0,0)));if(T>.5)Put(Fire0,Shape(84,[](Batch& M){RocketFire(M);},0),FTransform(Turn,At,V(1.1+.12*FMath::Sin(Flow*47),1.1+.12*FMath::Sin(Flow*47),FMath::SmoothStep(.5,2.6,T)*(1+.14*FMath::Sin(Flow*39)))),false);}else{Hide(Name);Hide(Fire0);}
    if(!Stage.Fx){if(T>24)Rise=-1;return;}
    auto Puff0=[&](V Q,V Speed,double From,double To,double Life,uint32 Tint,double Power,uint32 Hot=0){Fx::FMote M;M.Look=float(Fx::Puff);M.Life=float(Life);M.Tint=float(Tint);if(Hot)M.Tint2=float(Hot);M.Speed=FVector3f(Speed);M.Drag=1.1f;M.Weight=-8;M.From=float(From);M.To=float(To);M.Power=float(Power);M.Wind=.35f;Stage.Fx->Throw(M,Q);};
    const int Tick=int(T*24);
    if(Flies&&!Jump)for(int I=int(Puffed*24)+1;I<=Tick;++I)
    {
        const double A=Noise(I,1,3)*2*PI,R=Noise(I,2,3);
        // Out of the trench to the back, and all round the table.
        if(T<7.5){const double Force=T<7?1:.4;const V Back0=Pad.Root.TransformVectorNoScale(V(1,(R-.5)*.7,.08));if(T>.4){Puff0(Pad.Root.TransformPosition(V(PadX+190,(R-.5)*120,30)),Back0*(620+R*420)*Force,70,330+R*160,3.4+R*2.2,I%4==0?0xffe2b8:0xf2f4f6,.86);Puff0(Base0+V(FMath::Cos(A)*90,FMath::Sin(A)*90,-30),V(FMath::Cos(A),FMath::Sin(A),.22)*(230+R*240)*Force,60,250+R*120,3.+R*2.,I%3==0?0xffd9a6:0xeceff2,.84);}}
        if(Up0>.4){Puff0(At-Dir*(110+R*60)+V(FMath::Cos(A)*12,FMath::Sin(A)*12,0),-Dir*(120+R*140)+V(FMath::Cos(A),FMath::Sin(A),0)*26,38,120+FMath::Min(150.,Z*.03)+R*40,6.5+R*3.5,I%5==0?0xffdcae:0xf6f7f8,.82);}
    }
    if(Flies&&T>.6&&int(T*7)!=int(Puffed*7)){const float Force=float(FMath::Clamp(2.5-Up0*.14,.3,2.5));Stage.Fx->Light(At-Dir*160,0xffb765,.34,Force,4200,2600);if(int(T*7)%3==0)Stage.Fx->Reflect(At-Dir*160,460+Up0*18,0xffb765,.6,0,.9);}
    if(Burst&&Puffed<End&&T>=End)
    {
        // It comes apart high above the sea.
        Say(ENoise::Boom,At);Stage.Fx->Light(At,0xffd08a,1.2,3.f,5200,3000);Stage.Fx->Reflect(At,900,0xffc070,1.6);Stage.Fx->Shock(At-V(0,0,60),900,0xfff0d0,.7);
        for(int I=0;I<46;++I){const double A=Noise(I,1,9)*2*PI,B=(Noise(I,2,9)-.35)*PI*.8,R=Noise(I,3,9);const V D(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B));Puff0(At+D*60,D*(260+R*620)+Dir*180,70,250+R*170,2.2+R*2.6,I%3==0?0x8d8f94:I%3==1?0xffb060:0xf0e4d4,.92);}
        for(int I=0;I<18;++I){const double A=I*2.4,R=Noise(I,5,9);Fx::FMote M;M.Look=float(Fx::Spark+Fx::Along);M.Life=float(1.8+R*1.6);M.Tint=float(I%2?0xffe0a0:0xff9a4a);M.Speed=FVector3f(V(FMath::Cos(A)*(420+R*620),FMath::Sin(A)*(420+R*620),260+R*560));M.Drag=.6f;M.Weight=520;M.From=16;M.To=5;M.Aspect=4;Stage.Fx->Throw(M,At);}
        for(int I=0;I<9;++I){Fx::FMote M;M.Look=float(Fx::Tumble);M.Life=4.f;M.Tint=float(I%3?0xf2f4f5:0xff6b5b);M.Speed=FVector3f(V(FMath::Cos(I*.7)*(160+I*46),FMath::Sin(I*.7)*(160+I*46),300-I*20)+Dir*160);M.Drag=.15f;M.Weight=620;M.From=float(1.6+I%3*.8);M.To=M.From;M.Spin=float(4-I);Stage.Fx->Throw(Fx::EBit::Board,M,At);}
    }
    Puffed=T;if(T>End+4)Rise=-1;
}

void UIslandLines::Move(AIslandCaptain& Captain,double Dt,double Time)
{
    if(Island<0||Captain.Game.S.Local!=Island)return;
    const Cost::FScope Watch(Cost::Lines);
    // Everything lives in game time: it stops with the clock and hurries when the player does. A night's sleep or a loaded game is a cut.
    const auto& S=Captain.Game.S;Was=Now;Now=S.Minute+Captain.ClockDelta;const double Total=(S.Day-1)*1440.+Now;double Run=Clock<0?0:(Total-Clock)*Captain.Duration/60.;Jump=Clock<0||Run<0||Run>4;if(Jump){Run=0;Was=Now;if(Rise>=0)Rise=-1;}
    Clock=Total;Minutes=Run*60./Captain.Duration;Run=FMath::Min(Run,.6);Flow+=Run;Since=Dt;Beat+=Minutes>0?Dt:Dt*.25;Eye=Captain.LookAt;Reach=Captain.LensReach*1.15;Sea=Scene()->WaterHeight;Good=!Harbour::Rough(S);Flying=S.Weather!=Gale;Wild=S.Weather==Gale?2.:1.;Calm=Captain.Subtle;Day=S.Day;if(WaitDay!=Day||Jump){WaitDay=Day;Waits[0]=Waits[1]=0;}
    Fly(Captain,Time);Above(Captain);Strait(Captain,Time);Feeder(Captain,Time);Tanker(Captain,Time);Liner(Captain,Time);Guard(Captain,Time);Launch(Captain);
}
