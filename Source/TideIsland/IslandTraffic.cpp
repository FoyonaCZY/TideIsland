#include "IslandTraffic.h"
#include "IslandSea.h"
#include "IslandErrand.h"
#include "IslandFestival.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandCost.h"
#include "IslandCrowd.h"
#include "IslandFair.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandStage.h"
#include "IslandVisitors.h"
#include "TideIsland.h"
#include "Algo/BinarySearch.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace Tide;
using namespace Tide::Clay;
using Fleet::EModel;

namespace
{
const FIntPoint Nowhere(-99,-99);
constexpr double Keep=Roads::Lane*.5;            // middle of the right-hand lane
bool TwoWheels(EModel K){return K==EModel::CourierRed||K==EModel::CourierBlue;}
// A game minute lasts half a second, so people on foot cover 4 to 6 metres a second. Everything on wheels has to be quicker than that.
double Cruise(EModel K){return K==EModel::Sweeper?250.:K==EModel::FogTruck?330.:K==EModel::Shuttle?640.:TwoWheels(K)?800.:K==EModel::VanTeal||K==EModel::VanYellow?700.:760.;}
double Size(EModel K){return TwoWheels(K)?1.04:K==EModel::Shuttle?1.:K==EModel::Sweeper?1.06:1.12;}
constexpr double Early=12,Come=26,Stay=26,Go=24;    // minutes: alongside this long before the timetable, on the way in, at the pier, on the way out
uint32 LoadKey(const FTICargo& C0){return HashCombine(HashCombine(uint32(C0.Depot*977+C0.Item*31+C0.MaxTicks),uint32(C0.Qty)),C0.Path.Num()?uint32(FMap::Id(C0.Path[0])):7u)|1u;}
FTransform Facing(const V& At,const V& Ahead,const V& Up,double Scale=1){return FTransform(FRotationMatrix::MakeFromXZ(-Ahead,Up).ToQuat(),At,V(Scale));}
bool Regatta(const FTISession& S,int Island,double Now){return !Island&&FestivalOn(S.Day)==CanoeRace&&Now>10*60&&Now<19*60;}
bool Single(int Mask){return FMath::CountBits64(uint64(Mask))==1;}
// Fun on the water: everybody runs a lying eight along the beach. What is towed follows on the same line, one rope behind.
struct FToy
{
    const TCHAR* Name;EModel Kind;P Mid;double Across,Along,Pace,Phase,Behind,Stern,Wide,Heel;int Slot;
    P Loop(double A)const{return Mid+P(Across*FMath::Sin(2*A+.4),Along*FMath::Sin(A));}
};
const FToy Toys[]={{TEXT("Speedboat"),EModel::Speedboat,P(-3400,0),650,1900,.36,0,0,150,58,.13,120},{TEXT("Banana"),EModel::Banana,P(-3400,0),650,1900,.36,0,590,150,54,.06,124},{TEXT("JetA"),EModel::JetSkiA,P(-2150,-300),330,1300,.50,1.2,0,78,34,.30,128},{TEXT("JetB"),EModel::JetSkiB,P(-4750,500),420,1500,.47,3.6,0,78,34,.30,130}};
// The fishing boats lie behind the breakwater and go straight out from there. U: 0 moored, 1 out at sea. Local to Berth.
P Fishing(int I,double E,double U,P* Way=nullptr)
{
    const P A(-1750-I*340,E*(-5000-I*560)),B(-4300-I*500,E*(-4700-I*500)),Out0(-9000-I*1500,E*(-5600-I*900));if(Way)*Way=(B-A)*(1-U)+(Out0-B)*U;
    return FMath::Lerp(FMath::Lerp(A,B,U),FMath::Lerp(B,Out0,U),U);
}
P Sailing(int I,double E,double A,P* Way=nullptr)
{
    const P Mid=I?P(-13500,-E*1500):P(-4300,-E*8700),R=I?P(1500,4000):P(1000,2100);if(Way)*Way=P(-FMath::Sin(A)*R.X,FMath::Cos(A)*R.Y);
    return Mid+P(FMath::Cos(A)*R.X,FMath::Sin(A)*R.Y);
}
#if TIDE_TOOLS
struct FTally {double Drive=0,Stand=0,Held=0,Way=0,Near=999;int Touch=0,Most=0;};
FTally Tally;FString Watched;
void Report()
{
    static const TCHAR* Names0[]={TEXT("cars"),TEXT("boats"),TEXT("drones"),TEXT("wakes"),TEXT("harbour"),TEXT("rebuild streets"),TEXT("rebuild wear"),TEXT("rebuild harbour"),TEXT("rebuild traffic"),TEXT("lines")};
    FString Line;for(int I=0;I<Cost::Count;++I){auto& R=Cost::Rows[I];if(R.Calls)Line+=FString::Printf(TEXT(" | %s %.3f ms (max %.2f, %d calls)"),Names0[I],R.Sum/R.Calls,R.Most,R.Calls);R={};}
    const double All=FMath::Max(1.e-6,Tally.Drive+Tally.Stand+Tally.Held);
    UE_LOG(LogTideIsland,Display,TEXT("Shore cost%s"),*Line);
    UE_LOG(LogTideIsland,Display,TEXT("Traffic: up to %d vehicles, %.0f vehicle seconds, %.0f%% driving, %.0f%% at a stop, %.0f%% held up, mean speed on the move %.0f cm/s, %d frames with somebody under a moving bonnet, closest %.0f cm from its middle line"),Tally.Most,All,Tally.Drive/All*100,Tally.Stand/All*100,Tally.Held/All*100,Tally.Way/FMath::Max(1.e-6,Tally.Drive),Tally.Touch,Tally.Near);
    Tally={};
}
FAutoConsoleCommand GShore(TEXT("Tide.Shore"),TEXT("Cost of streets, harbour and traffic and how the traffic flows, since the last call, into the log."),FConsoleCommandDelegate::CreateStatic(&Report));
FAutoConsoleCommandWithWorldAndArgs GFerry(TEXT("Tide.Ferry"),TEXT("Tide.Ferry <people> [type]: the ferry comes in twenty minutes. Type as in FTIBoat, below -1 a company outing."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Traffic)It->Traffic->Summon(A.Num()?FCString::Atoi(*A[0]):30,A.Num()>1?FCString::Atoi(*A[1]):-1);}));
FAutoConsoleCommand GWatch(TEXT("Tide.Watch"),TEXT("Tide.Watch <VanTeal|Taxi|...|Ferry|SailA|...>: a reel camera stays with this vehicle. Empty: lets go."),FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A){Watched=A.Num()?A[0]:FString();}));
FAutoConsoleCommandWithWorldAndArgs GRespond(TEXT("Tide.Respond"),TEXT("Tide.Respond <station kind> <x> <y> [seconds]: sends a car with blue lights to that lot."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World){if(A.Num()>2)for(TActorIterator<ACoastalScene> It(World);It;++It)for(TActorIterator<AIslandCaptain> P0(World);P0;++P0)if(It->Traffic)UE_LOG(LogTideIsland,Display,TEXT("Respond: %d"),int(It->Traffic->Respond(P0->Game,FCString::Atoi(*A[0]),FIntPoint(FCString::Atoi(*A[1]),FCString::Atoi(*A[2])),A.Num()>3?FCString::Atod(*A[3]):14.)));}));
#endif
}

ACoastalScene* UIslandTraffic::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandTraffic* UIslandTraffic::Start(ACoastalScene& Scene)
{
    auto* T=NewObject<UIslandTraffic>(&Scene);
    T->Foam=Scene.MakeLayer(TEXT("Wakes"));T->Foam->SetCastShadow(false);
    auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Wake.M_Wake"));if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material M_Wake"));
    T->Glare=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),T);
    for(int I=0;I<int(EModel::Count);++I)T->Shape(EModel(I));  // now, while everything loads, and not in the middle of a day when the ferry first comes in
    return T;
}
UStaticMesh* UIslandTraffic::Shape(EModel Kind)
{
    auto& Mesh=Shapes.FindOrAdd(int(Kind));
    if(!Mesh){Batch M;Fleet::Model(M,Kind);M.Occlude(.6,Kind<=EModel::LastOnRoad?0.:-1.e5);Mesh=MakeStaticMesh(this,M,Scene()->Base);}
    return Mesh;
}
UStaticMeshComponent* UIslandTraffic::Piece(bool Shadow)
{
    auto* Part=NewObject<UStaticMeshComponent>(Scene());Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene()->GetRootComponent());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);Part->SetCastShadow(Shadow);Part->RegisterComponent();
    return Part;
}
UStaticMeshComponent* UIslandTraffic::Boat(FName Name,EModel Kind)
{
    auto& Slot=Afloat.FindOrAdd(Name);if(!Slot){Slot=Piece(true);Slot->SetStaticMesh(Shape(Kind));}
    return Slot;
}
void UIslandTraffic::Clear()
{
    Cars.Reset();Wakes.Reset();Calls.Reset();Claimed.Reset();Sky.Reset();Pax.Reset();Homeward.Reset();Freight=FFreight();Clock=-1;StreetKey=0;Day=-1;Island=-1;Started=false;
    for(auto& X:Bodies)if(X)X->SetVisibility(false);
    for(auto& X:Beams)if(X)X->SetVisibility(false);
    for(auto& X:Flashes)if(X)X->SetVisibility(false);
    for(auto& X:Afloat)if(X.Value)X.Value->SetVisibility(false);
    if(Foam)Foam->ClearAllMeshSections();
}

// ---------------------------------------------------------------- the street network

void UIslandTraffic::Refresh(const FSim& Sim)
{
    const auto& L=Sim.Here();if(Sim.S.Local!=Island){Clear();Island=Sim.S.Local;Seed=Island*911+17;}
    const auto* Streets=Scene()->Streets.Get();if(!Streets)return;
    const Cost::FScope Watch(Cost::TrafficWork);
    uint32 Key=1;for(const auto& B:L.Places)Key=HashCombine(Key,uint32(FMap::Id(B.Cell)*4+(IsRoad(B.Kind)?2:0)+(B.Ready()?1:0)));
    // Before and after a typhoon: a street with a parasol or a branch on it stays closed until somebody has carried it away.
    TSet<FIntPoint> Barred;if(!Island)for(const auto& X:Sim.S.Storm.Loose)if(!X.State&&(X.Kind==LooseParasol||X.Kind>=LooseBranch)&&FMap::Inside(Cell(X.At))){Barred.Add(Cell(X.At));Key=HashCombine(Key,uint32(FMap::Id(Cell(X.At))));}
    if(Key==StreetKey)return;
    PlanWater(L);
    StreetKey=Key;Open.Init(false,FMap::Size);Lanes.Reset();Shops.Reset();Homes.Reset();Depots.Reset();Halts.Reset();
    int Tiles=0;for(const auto& B:L.Places)if(IsRoad(B.Kind)&&B.Ready()&&FMap::Inside(B.Cell)){Open[FMap::Id(B.Cell)]=!Barred.Contains(B.Cell);++Tiles;}
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&B.Ready()&&!Barred.Contains(B.Cell))if(const auto* T=Streets->TileAt(B.Cell);T&&(T->Mask==5||T->Mask==10||Single(T->Mask)))Lanes.Add(B.Cell);
    for(const auto& B:L.Places)if(B.Ready())
    {
        if(B.Kind==Stop){if(const auto At=Kerb(B.Cell);At!=Nowhere)Halts.AddUnique(At);continue;}
        if(IsRoad(B.Kind)||B.Kind==Field||B.Kind==Garden||B.Kind==Fence||B.Kind==Grove)continue;
        const auto At=Kerb(B.Cell);if(At==Nowhere)continue;
        if(IsHome(B.Kind)||B.Kind==Hotel||B.Kind==Inn)Homes.AddUnique(At);else if(B.Kind==Warehouse||B.Kind==ParcelStation||B.Kind==Station)Depots.AddUnique(At);else Shops.AddUnique(At);
    }
    Wanted.Reset();
    if(Tiles>=5&&Lanes.Num()>2)
    {
        auto Ask=[&](EModel A,EModel B,std::initializer_list<int> Steps){int N=0;for(int Least:Steps)if(Tiles>=Least)Wanted.Add(N++%2?B:A);};
        Ask(EModel::VanTeal,EModel::VanYellow,{5,30,75});Ask(EModel::CourierRed,EModel::CourierBlue,{12,36,64,110});Ask(EModel::Taxi,EModel::Taxi,{26,56,100});Ask(EModel::CarCoral,EModel::CarCream,{40,70,120});
        Wanted.SetNum(FMath::Min(Wanted.Num(),2+L.People.Num()/5));  // an empty island has empty streets
        for(const auto& B:L.Places)if(B.Kind==Police&&B.Ready())Wanted.Add(EModel::PoliceCar);
        if(Halts.Num()>=2)Wanted.Add(EModel::Shuttle);
        if(Halts.Num()>=5)Wanted.Add(EModel::Shuttle);
    }
    // Whoever drives over a tile that is gone starts again somewhere else.
    for(auto& Car:Cars){bool Good=Open[FMap::Id(Car.Tile)];for(const auto& T:Car.Cells)Good=Good&&Open[FMap::Id(T)];if(!Good)Car.Leaving=true;}
}
// Cells in the water where somebody has built: boardwalks, bungalows, rafts, quays.
static TArray<V> Standing(const FTILand& L,int Island)
{
    TArray<V> Built;for(const auto& B:L.Places)if(!IsRoad(B.Kind))ForCells(B,[&](FIntPoint Q){if(Coast(Island,Pt(Q))<.4)Built.Add(V(Q.X*Unit,Q.Y*Unit,0));});return Built;
}
static bool Unbuilt(const TArray<V>& Built,const V& W,double Room0){for(const V& Q:Built)if(FVector::DistSquared2D(Q,W)<FMath::Square(Room0))return false;return true;}
void UIslandTraffic::PlanWater(const FTILand& L)
{
    if(Scene()->Harbour)
    {
        // Fishing boats and the yacht: away from the quay first, then the other way, until nothing stands in their course.
        const auto Built=Standing(L,Island);const auto& Port=Scene()->Harbour->Now;const FTransform Berth=Port.Berth.Frame();const double E=Port.Side;
        for(int I=0;I<3;++I)
        {
            // The two of a fishery keep their places to each other: they move together.
            if(I==1&&!Ashore[0]){Ashore[1]=false;Swing[1]=Swing[0];continue;}
            Ashore[I]=true;Swing[I]=0;const double Room0=I==2?560.:500.;
            for(int Try=0;Try<34&&Ashore[I];++Try)
            {
                const double Off=Try<22?E*-Try*420.:E*(Try-21)*420.;bool Good=true;
                auto Look=[&](const P& Q){const V W=Berth.TransformPosition(V(Q.X,Q.Y+Off,0));Good=Good&&Unbuilt(Built,W,Room0)&&(!Try||Coast(Island,P(W.X,W.Y)/Unit)<-1.7);};
                if(I<2)for(int J=I;J<2;++J){for(double U=0;U<=1.&&Good;U+=.04)Look(Fishing(J,E,U));for(double A=0;A<6.3&&Good;A+=.3)Look(Fishing(J,E,1)+P(FMath::Cos(A)-1,FMath::Sin(A))*900);}
                else for(double A=0;A<6.3&&Good;A+=.2)Look(Sailing(0,E,A));
                if(Good){Ashore[I]=false;Swing[I]=Off;}
            }
        }
    }
    Fun=false;const FTIPlace* Resort=nullptr;for(const auto& B:L.Places)if((B.Kind==Beach||B.Kind==SurfShop)&&B.Ready()&&(!Resort||B.Kind==Beach))Resort=&B;
    if(!Resort||!Scene()->Harbour)return;
    // Everything that has the right of way.
    TArray<V> Kept,Lie;Tracks(Lie,Kept);
    // Along the shore, the nearest free piece of water first.
    const auto Built=Standing(L,Island);
    for(int I=0;I<37;++I)
    {
        const auto Edge=Harbour::Shore(Island,Pt(Resort->Cell),(I%2?1:-1)*((I+1)/2)*.6);Lagoon=Edge.Frame();bool Good=true;
        for(const auto& X:Toys)for(double A=0;A<6.28&&Good;A+=.2)
        {
            const P Q=X.Loop(A);const V W=Lagoon.TransformPosition(V(Q.X,Q.Y,0));Good=Coast(Island,P(W.X,W.Y)/Unit)<-2.6&&Unbuilt(Built,W,520.);
            for(int J=0;J<Kept.Num()&&Good;++J)Good=FVector::DistSquared2D(Kept[J],W)>FMath::Square(720.);
        }
        if(Good){Fun=true;return;}
    }
}
void UIslandTraffic::Tracks(TArray<V>& Lie,TArray<V>& Ways)const
{
    if(!Scene()->Harbour)return;const auto& Port=Scene()->Harbour->Now;const FTransform Berth=Port.Berth.Frame(),Quay=Port.Quay.Frame();const double E=Port.Side;
    auto Add=[](TArray<V>& Out,const FTransform& F,const P& Q,double R){V X=F.TransformPosition(V(Q.X,Q.Y,0));X.Z=R;Out.Add(X);};
    for(double Run=-600;Run<10500;Run+=300){Add(Ways,Berth,Run<0?P(Harbour::BerthX,E*Run):Harbour::Approach(E,Run).At,420);Add(Ways,Berth,Harbour::Leave(E,FMath::Max(0.,Run)).At,420);}
    for(double Q=0;Q<9000;Q+=350){Add(Ways,Quay,P(-1140-Q,E*510),420);Add(Ways,Quay,P(-1140-.00016*Q*Q-FMath::Min(Q,700.)*.5,E*(250+Q)),420);}
    for(double Q=0;Q<2200;Q+=350)Add(Ways,Quay,P(-1880,-E*Q),420);
    for(int I=0;I<2;++I)if(!Ashore[I])for(double U=0;U<=1;U+=.08)Add(Ways,Berth,Fishing(I,E,U)+P(0,Swing[I]),300);
    if(!Ashore[2])for(double A=0;A<6.2;A+=.35)Add(Ways,Berth,Sailing(0,E,A)+P(0,Swing[2]),300);
    for(double Y=-560;Y<=560;Y+=280)Add(Lie,Berth,P(Harbour::BerthX,Y),260);for(double Y=-480;Y<=480;Y+=240)Add(Lie,Quay,P(-1140,E*250+Y),230);for(int I=0;I<2;++I)if(!Ashore[I])Add(Lie,Berth,Fishing(I,E,0)+P(0,Swing[I]),300);
}
FIntPoint UIslandTraffic::Kerb(const FIntPoint& Lot)const
{
    FIntPoint Best=Nowhere;int Near=4;for(const auto& T:Lanes){const int D=Range(T,Lot);if(D<Near){Near=D;Best=T;}}
    return Best;
}
// Adds the lane through one more tile: straight on, a tight curve to the right, a wide one to the left, or round a turning bay.
bool UIslandTraffic::Extend(FCar& Car)const
{
    const auto* Tile=Scene()->Streets->TileAt(Car.Tile);if(!Tile||!Open[FMap::Id(Car.Tile)])return false;
    const int In=Car.Heading;const P C0=Pt(Car.Tile)*Unit,D=Pt(Cardinal[In]),R(-D.Y,D.X);const double Best=Cruise(Car.Kind)*(Car.Duty==1?1.35:1.),S=Car.Kind==EModel::Sweeper?Keep+12:Keep;
    auto Add=[&](double F,double Right,double Most)
    {
        const P Q=C0+D*F+R*Right;
        if(Car.Way.Num()){const double Far=P::Distance(Q,Car.Way.Last());if(Far<2)return;Car.Far.Add(Car.Far.Last()+Far);}else Car.Far.Add(0);
        Car.Way.Add(Q);Car.Top.Add(FMath::Min(Best,Most));
    };
    const bool Bay=Single(Tile->Mask);
    if(Car.Turns.IsEmpty())                      // stop at the kerb in the middle of the goal
    {
        if(Car.Halfway)return false;
        Add(-250,S,1.e4);Add(-160,S,1.e4);Add(Bay?-100:0,S,1.e4);Car.Halfway=true;Car.Cells.Add(Car.Tile);return true;
    }
    const int Out=Car.Turns[0];if(!(Tile->Mask>>Out&1))return false;
    Car.Turns.RemoveAt(0);
    switch((Out-In)&3)
    {
    case 0:
        if(!Car.Halfway){Add(-250,S,1.e4);Add(-125,S,1.e4);}
        Add(0,S,1.e4);Add(125,S,1.e4);Add(250,S,1.e4);break;
    case 1:for(int I=0;I<=6;++I){const double A=I*PI/12;Add(-250+(250-S)*FMath::Sin(A),250-(250-S)*FMath::Cos(A),I<6?430:560);}break;
    case 3:for(int I=0;I<=8;++I){const double A=I*PI/16;Add(-250+(250+S)*FMath::Sin(A),-250+(250+S)*FMath::Cos(A),I<8?540:660);}break;
    default:
        if(!Bay)return false;
        if(!Car.Halfway){Add(-250,S,1.e4);Add(-170,S,380);}
        Add(-70,S,270);for(int I=0;I<=11;++I){const double A=FMath::DegreesToRadians(-20.+I*20.);Add(-Roads::BayX-18+72*FMath::Sin(A),72*FMath::Cos(A),250);}
        Add(-70,-S,380);Add(-250,-S,1.e4);break;
    }
    if(!Car.Cells.Contains(Car.Tile))Car.Cells.Add(Car.Tile);
    Car.Tile+=Cardinal[Out];Car.Heading=Out;Car.Halfway=false;
    return true;
}
bool UIslandTraffic::Route(FCar& Car,FIntPoint Goal)const
{
    if(Goal==Nowhere||!FMap::Inside(Goal)||!Open[FMap::Id(Goal)])return false;
    if(!Car.Halfway&&Car.Tile==Goal&&Car.Turns.IsEmpty()){Car.Goal=Goal;return true;}
    TArray<int> From;From.Init(-2,FMap::Size*4);TArray<int> Queue;const int First=FMap::Id(Car.Tile)*4+Car.Heading;From[First]=-1;Queue.Add(First);
    int Found=-1;
    for(int Q=0;Q<Queue.Num()&&Found<0;++Q)
    {
        const int At=Queue[Q];const FIntPoint T=FMap::Coords(At/4);const int In=At%4;const auto* Tile=Scene()->Streets->TileAt(T);if(!Tile)continue;
        const bool Bay=Single(Tile->Mask);
        for(int K=0;K<4;++K)
        {
            const int Out=(In+K)&3;if(!(Tile->Mask>>Out&1)||(K==2&&!Bay))continue;
            const FIntPoint N=T+Cardinal[Out];if(!FMap::Inside(N)||!Open[FMap::Id(N)])continue;
            const int Next=FMap::Id(N)*4+Out;if(From[Next]!=-2)continue;
            From[Next]=At;if(N==Goal){Found=Next;break;}
            Queue.Add(Next);
        }
    }
    if(Found<0)return false;
    Car.Turns.Reset();for(int N=Found;From[N]>=0;N=From[N])Car.Turns.Insert(N%4,0);
    Car.Goal=Goal;return true;
}
bool UIslandTraffic::Place(FCar& Car,FRandomStream& Dice,P Away)const
{
    if(Lanes.IsEmpty())return false;
    for(int Try=0;Try<24;++Try)
    {
        const FIntPoint T=Lanes[Dice.RandHelper(Lanes.Num())];const auto* Tile=Scene()->Streets->TileAt(T);if(!Tile||!Tile->Mask)continue;
        if(Try<16&&P::DistSquared(Pt(T),Away)<72)continue;       // out of sight if the town is big enough
        bool Free=true;for(const auto& X:Cars)Free=Free&&P::DistSquared(X.Pos,Pt(T)*Unit)>FMath::Square(520.);
        if(!Free)continue;
        int Way0=Dice.RandHelper(4);while(!(Tile->Mask>>Way0&1))Way0=(Way0+1)&3;
        Car.Way.Reset();Car.Far.Reset();Car.Top.Reset();Car.Cells.Reset();Car.Turns.Reset();Car.Tile=Car.Goal=T;Car.Heading=Single(Tile->Mask)?(Way0+2)&3:Way0;Car.Halfway=false;
        if(!Extend(Car))continue;
        Car.At=Car.Far.Last()-1;Car.Speed=0;Car.Wait=Dice.FRandRange(.2f,3.f);Car.Pos=Car.Way.Last();return true;
    }
    return false;
}
P UIslandTraffic::On(const FCar& Car,double At)const
{
    const int N=Car.Way.Num();if(N<2)return Car.Pos;
    if(At<=0){const P D=(Car.Way[1]-Car.Way[0]).GetSafeNormal();return Car.Way[0]+D*At;}
    const int I=int(Algo::UpperBound(Car.Far,At))-1;if(I>=N-1){const P D=(Car.Way[N-1]-Car.Way[N-2]).GetSafeNormal();return Car.Way[N-1]+D*(At-Car.Far[N-1]);}
    return FMath::Lerp(Car.Way[I],Car.Way[I+1],(At-Car.Far[I])/(Car.Far[I+1]-Car.Far[I]));
}
// What to do next, once a stop is over.
void UIslandTraffic::Errand(FCar& Car,const FSim& Sim)
{
    ++Seed;FRandomStream Dice(int32(HashCombine(uint32(Seed),uint32(Seed*7919))));
    auto Any=[&](std::initializer_list<const TArray<FIntPoint>*> Lists)
    {
        for(int Try=0;Try<6;++Try)
        {
            const auto& L=**(Lists.begin()+Dice.RandHelper(int(Lists.size())));if(L.IsEmpty())continue;
            const auto T=L[Dice.RandHelper(L.Num())];if(T!=Car.Goal&&Route(Car,T))return true;
        }
        return false;
    };
    if(Car.Duty){if(Car.Duty<3&&Route(Car,Car.Yard))Car.Duty=3;else Car.Leaving=true;return;}
    bool Good=false;
    switch(Car.Kind)
    {
    case EModel::VanTeal:case EModel::VanYellow:
        if(Car.Load&&Car.Step==1){Car.Step=2;Good=Route(Car,Car.Drop);if(Good)break;}
        Car.Load=0;Car.Step=0;
        for(const auto& C0:Sim.S.Cargo)if(C0.From==C0.To&&C0.To==Island&&C0.Path.Num()>1&&!Claimed.Contains(LoadKey(C0)))
        {
            // Goods from a workshop: fetch them, then on to the warehouse.
            const auto Pick=Kerb(C0.Path[0]);const auto* Depot=Sim.Here().ById(C0.Depot);const auto Goal=Depot?Kerb(Depot->Cell):Nowhere;
            Claimed.Add(LoadKey(C0));if(Pick==Nowhere||Goal==Nowhere)continue;
            Car.Load=LoadKey(C0);Car.Drop=Goal;Car.Step=1;
            if(Pick==Car.Goal){Car.Step=2;Good=Route(Car,Goal);}else Good=Route(Car,Pick);
            break;
        }
        if(!Good){Car.Load=0;Car.Step=0;Good=Any({&Depots,&Shops,&Shops,&Homes});}
        break;
    case EModel::CourierRed:case EModel::CourierBlue:Car.Step^=1;Good=Car.Step?Any({&Shops}):Any({&Homes,&Homes,&Depots});break;
    case EModel::Shuttle:for(int Try=0;Try<Halts.Num()&&!Good;++Try){Car.Step=(Car.Step+1)%FMath::Max(1,Halts.Num());Good=Halts[Car.Step]!=Car.Goal&&Route(Car,Halts[Car.Step]);}break;
    case EModel::Sweeper:case EModel::FogTruck:Good=Any({&Lanes});break;
    default:Good=Any({&Homes,&Depots,&Shops});break;
    }
    if(!Good)Good=Any({&Lanes});
    if(!Good)Car.Wait=2.5;
}

void UIslandTraffic::Dress(int I)
{
    if(Bodies.Num()<=I)
    {
        Bodies.Add(Piece(true));auto* Lit=Piece(false);Lit->AttachToComponent(Bodies[I],FAttachmentTransformRules::SnapToTargetIncludingScale);Beams.Add(Lit);
        auto& Cone=Shapes.FindOrAdd(-1);
        if(!Cone&&Scene()->Streets->Haze)
        {
            // Headlights: two soft wedges of light on the asphalt.
            Batch M;M.RawUV=true;
            for(double E:{-1.,1.}){const int A=M.Vertex(V(-104,E*32-13,13),V::UpVector,0xffe2a6,{.03,-1});M.Vertex(V(-104,E*32+13,13),V::UpVector,0xffe2a6,{.03,1});M.Vertex(V(-440,E*46+84,9),V::UpVector,0xffe2a6,{1,1});M.Vertex(V(-440,E*46-84,9),V::UpVector,0xffe2a6,{1,-1});M.TriangleIndex(A,A+1,A+2);M.TriangleIndex(A,A+2,A+3);}
            Cone=MakeStaticMesh(this,M,Scene()->Streets->Haze);
        }
        Lit->SetStaticMesh(Cone);
    }
    Bodies[I]->SetStaticMesh(Shape(Cars[I].Kind));Bodies[I]->SetVisibility(true);
}
bool UIslandTraffic::Respond(const FSim& Sim,int StationKind,FIntPoint Lot,double Seconds)
{
    const auto& L=Sim.Here();if(Island!=Sim.S.Local||Lanes.IsEmpty())return false;const FTIPlace* From=nullptr;for(const auto& B:L.Places)if(B.Kind==StationKind&&B.Ready()&&(!From||Range(B.Cell,Lot)<Range(From->Cell,Lot)))From=&B;
    if(!From)return false;const FIntPoint Yard=Kerb(From->Cell),Goal=Kerb(Lot);if(Yard==Nowhere||Goal==Nowhere)return false;const auto* Tile=Scene()->Streets->TileAt(Yard);if(!Tile||!Tile->Mask)return false;
    for(int Way0=0;Way0<4;++Way0)
    {
        if(!(Tile->Mask>>Way0&1))continue;
        FCar Car;Car.Kind=StationKind==FireHouse?EModel::FireTruck:StationKind==Police?EModel::PoliceCar:EModel::MedicVan;Car.Id=++Cast%60;Car.Duty=1;Car.Stay=Seconds;Car.Yard=Yard;Car.Lot=Lot;
        Car.Tile=Car.Goal=Yard;Car.Heading=Single(Tile->Mask)?(Way0+2)&3:Way0;if(!Extend(Car)||!Route(Car,Goal))continue;
        Car.At=FMath::Max(1.,Car.Far.Last()-1);Car.Pos=Car.Way.Last();Cars.Add(MoveTemp(Car));Dress(Cars.Num()-1);return true;
    }
    return false;
}
bool UIslandTraffic::Responder(FIntPoint Lot,FTransform& Body)const
{
    for(int I=0;I<Cars.Num();++I)if(Cars[I].Lot==Lot&&Cars[I].Duty==2&&Bodies.IsValidIndex(I)){Body=Bodies[I]->GetComponentTransform();return true;}
    return false;
}
void UIslandTraffic::Dismiss(FIntPoint Lot,double Seconds){for(auto& Car:Cars)if(Car.Lot==Lot&&(Car.Duty==1||Car.Duty==2)){Car.Stay=Seconds;if(Car.Duty==2)Car.Wait=FMath::Min(Car.Wait,Seconds);}}
void UIslandTraffic::Each(EModel Kind,TFunctionRef<void(const FTransform&,double)> Do)const{for(int I=0;I<Cars.Num();++I)if(Cars[I].Kind==Kind&&Cars[I].Grown>.5&&Bodies.IsValidIndex(I))Do(Bodies[I]->GetComponentTransform(),Cars[I].Speed);}
int UIslandTraffic::Responding(FIntPoint Lot)const{int Best=0;for(const auto& Car:Cars)if(Car.Lot==Lot&&(Car.Duty==1||Car.Duty==2))Best=FMath::Max(Best,Car.Duty);return Best;}
void UIslandTraffic::Flash(double Time)
{
    // Bulbs that jump from side to side, and after dark two blue beams that sweep the street.
    int Used=0;
    for(int I=0;I<Cars.Num();++I)if(const auto& Car=Cars[I];(Car.Duty==1||Car.Duty==2)&&Car.Grown>.5&&Bodies.IsValidIndex(I))
    {
        while(Flashes.Num()<Used+2)
        {
            const bool Beam=Flashes.Num()%2==1;auto* Part=Piece(false);auto& Mesh=Shapes.FindOrAdd(Beam?-3:-2);
            if(!Mesh)
            {
                Batch M;if(Beam){M.RawUV=true;for(double E:{-1.,1.}){const int A=M.Vertex(V(E*8,-10,0),V::UpVector,0x3d8bff,{.03,-1});M.Vertex(V(E*8,10,0),V::UpVector,0x3d8bff,{.03,1});M.Vertex(V(E*330,70,-78),V::UpVector,0x3d8bff,{1,1});M.Vertex(V(E*330,-70,-78),V::UpVector,0x3d8bff,{1,-1});M.TriangleIndex(A,A+1,A+2);M.TriangleIndex(A,A+2,A+3);M.TriangleIndex(A,A+2,A+1);M.TriangleIndex(A,A+3,A+2);}}
                else Kit::Ball(M,V::ZeroVector,V(13,17,13),0xa8dcff,12,7);
                UMaterialInterface* Paint=Scene()->Glow;if(Beam)Paint=Scene()->Streets->Haze;Mesh=MakeStaticMesh(this,M,Paint);
            }
            Part->SetStaticMesh(Mesh);Flashes.Add(Part);
        }
        const auto& Body=Bodies[I]->GetComponentTransform();const double Side0=FMath::Frac(Time*2.6)<.5?-1:1,X=Car.Kind==EModel::PoliceCar?4:Car.Kind==EModel::MedicVan?-52:-104,Z=Car.Kind==EModel::PoliceCar?100:Car.Kind==EModel::MedicVan?122:115;
        Flashes[Used]->SetVisibility(true);Flashes[Used]->SetWorldTransform(FTransform(Body.GetRotation(),Body.TransformPosition(V(X,Side0*(Car.Kind==EModel::FireTruck?32:20),Z))));
        Flashes[Used+1]->SetVisibility(Scene()->Nightfall()>.02f);Flashes[Used+1]->SetWorldTransform(FTransform(FRotator(0,Time*300,0),Body.TransformPosition(V(X,0,Z))));Used+=2;
    }
    for(int I=Used;I<Flashes.Num();++I)if(Flashes[I]->IsVisible())Flashes[I]->SetVisibility(false);
}

// ---------------------------------------------------------------- on the road

void UIslandTraffic::Vehicles(TArray<FObstacle>& Out)const
{
    Out.Reset();for(const auto& Car:Cars)if(Car.Grown>.5)
    {
        const double A=FMath::DegreesToRadians(Car.Yaw),Big=Size(Car.Kind);const bool Narrow=TwoWheels(Car.Kind);
        FObstacle O;O.At=Car.Pos/Unit;O.Along=FVector2D(FMath::Cos(A),FMath::Sin(A));O.Wide=(Narrow?22.:62.)*Big/Unit;O.Half=FMath::Max(0.,Fleet::Length(Car.Kind)*.5*Big/Unit-O.Wide);Out.Add(O);
    }
}
void UIslandTraffic::Drive(AIslandCaptain& Captain,double Dt)
{
    auto& Stage=*Scene();const auto& S=Captain.Game.S;const auto& Land=Roads::Relief(Island);const P View0(Captain.LookAt.X/Unit,Captain.LookAt.Y/Unit);
    // Who should be out today.
    TArray<EModel> Missing=Wanted;if(Missing.Num()&&((S.Day-1)%7==0||(S.Storm.Phase==StormAfter&&!Island))&&S.Minute<11*60+30)Missing.Add(EModel::Sweeper);
    if(S.Alarms.Fever&&S.Alarms.Sprayed&&Wanted.Num()&&S.Minute>=6*60+30&&S.Minute<20*60)Missing.Add(EModel::FogTruck);
    int Loads=0;for(const auto& C0:S.Cargo)Loads+=C0.From==C0.To&&C0.To==Island;
    if(Loads>3&&Wanted.Num())Missing.Add(EModel::VanYellow);
    if(Loads>7&&Wanted.Num())Missing.Add(EModel::VanTeal);
    if(S.Weather==Gale)Missing.RemoveAll([](EModel K){return TwoWheels(K);});
    if(StormIndoors(S)||StormEye(S))Missing.Reset();        // nobody drives through a typhoon
    const bool Closed=(Captain.Page==EPage::Errand&&Captain.Errand.Mode==FErrand::Race)||(!Island&&FestivalOn(S.Day)==IslandRun&&S.Minute>=7*60+30&&S.Minute<21*60+30&&S.Weather!=Gale);if(Closed){Missing.Reset();for(auto& Car:Cars)Car.Leaving=true;}   // the island run has the streets to itself
    for(auto& Car:Cars)if(!Car.Leaving&&!Car.Duty){const int I=Missing.IndexOfByKey(Car.Kind);if(I!=INDEX_NONE)Missing.RemoveAt(I);else if(!Car.Load)Car.Leaving=true;}
    SpawnIn-=Dt;const bool Fresh=Cars.IsEmpty()&&!Started;Started=true;
    while(Missing.Num()&&(Fresh||SpawnIn<=0))
    {
        FCar Car;Car.Kind=Missing[0];Car.Id=++Cast%60;Missing.RemoveAt(0);++Seed;FRandomStream Dice(int32(HashCombine(uint32(Seed),uint32(Seed*104729))));
        if(!Place(Car,Dice,Fresh?P(1.e4,1.e4):View0)){if(!Fresh)SpawnIn=1.5;continue;}
        Car.Grown=Fresh?1:0;Cars.Add(MoveTemp(Car));const int I=Cars.Num()-1;
        Dress(I);if(!Fresh)SpawnIn=1.2;
    }
    // Everybody on foot, and where they will be in a moment.
    struct FFoot {P At,Soon;FIslandStage::FBody* Who=nullptr;bool Boss=false;};TArray<FFoot> Feet;
    if(Stage.Stage)
    {
        auto Walker=[&](FIslandStage::FBody& B){if(B.Size<=0||!Stage.Streets->TileAt(Cell(B.Flow)))return;const double A=FMath::DegreesToRadians(B.Way);Feet.Add({B.Flow*Unit,B.Flow*Unit+P(FMath::Cos(A),FMath::Sin(A))*B.Speed*.45,&B==&Stage.Stage->Boss||B.Down>0?nullptr:&B,&B==&Stage.Stage->Boss});};
        Walker(Stage.Stage->Boss);
        for(auto& X:Stage.Stage->Residents)Walker(X.Value);
        for(auto& X:Stage.Stage->Parties)for(auto& Q:X.Value.Who)Walker(Q);
    }
    const bool Lit=Stage.Nightfall()>.02f;
    for(int I=Cars.Num()-1;I>=0;--I)
    {
        auto& Car=Cars[I];Car.Grown=FMath::Clamp(Car.Grown+(Car.Leaving?-2.4:2.4)*Dt,0.,1.);
        if(Car.Leaving&&Car.Grown<=0)
        {
            const int Z=Cars.Num()-1;Bodies[I]->SetVisibility(false);Beams[I]->SetVisibility(false);Cars.RemoveAtSwap(I);if(I!=Z){Bodies.Swap(I,Z);Beams.Swap(I,Z);}
            continue;
        }
        const double Half=Fleet::Length(Car.Kind)*.5*Size(Car.Kind);
        while(Car.Far.Num()&&Car.Far.Last()-Car.At<1150)if(!Extend(Car)){if(Car.Turns.Num())Car.Leaving=true;break;}
        if(Car.Way.Num()<2){Car.Leaving=true;continue;}
        // Room ahead: people first, then other vehicles. Between two that block each other the one with the lower number goes first.
        double Room0=1.e9;Car.Bold=FMath::Max(0.,Car.Bold-Dt);
        const double Ahead0=90+Car.Speed*Car.Speed/1900;
        for(double D=8;D<Ahead0+60;D+=46)
        {
            if(D-30>Room0)break;
            const P Q=On(Car,Car.At+Half+D);
            for(const auto& F:Feet)if(((Car.Bold<=0&&Car.Duty!=1)||F.Boss)&&P::DistSquared(FMath::ClosestPointOnSegment2D(Q,F.At,F.Soon),Q)<FMath::Square(68.)){Room0=FMath::Min(Room0,D-36);break;}
            for(int J=0;J<Cars.Num();++J)if(J!=I&&P::DistSquared(Cars[J].Pos,Q)<FMath::Square(TwoWheels(Cars[J].Kind)?76.:102.))
            {
                const bool Same=FMath::Cos(FMath::DegreesToRadians(Cars[J].Yaw-Car.Yaw))>.35;if(Same||(J<I&&Car.Bold<=0))Room0=FMath::Min(Room0,D-60);
            }
        }
        // Nor does it pull away while somebody is still squeezing past.
        if(Car.Speed<40&&Car.Bold<=0)
        {
            const double A=FMath::DegreesToRadians(Car.Yaw);const P Dir0(FMath::Cos(A),FMath::Sin(A));
            for(const auto& F:Feet)if(const P Q=F.At-Car.Pos;FMath::Abs(P::DotProduct(Q,Dir0))<Half+20&&FMath::Abs(P::CrossProduct(Q,Dir0))<(TwoWheels(Car.Kind)?30.:60.)){Room0=0;break;}
        }
        double Most=Cruise(Car.Kind);const int First=FMath::Max(0,int(Algo::UpperBound(Car.Far,Car.At))-1);
        for(int K=First;K<Car.Far.Num()&&Car.Far[K]<Car.At+460;++K)Most=FMath::Min(Most,FMath::Sqrt(Car.Top[K]*Car.Top[K]+2*900.*FMath::Max(0.,Car.Far[K]-Car.At)));
        const double Left0=Car.Far.Last()-Car.At;const bool There=Car.Turns.IsEmpty()&&Car.Halfway;
        if(There)Most=FMath::Min(Most,FMath::Sqrt(2*640.*FMath::Max(0.,Left0-1)));
        if(Room0<1.e8)Most=FMath::Min(Most,FMath::Sqrt(2*1500.*FMath::Max(0.,Room0)));
        if(Car.Bold>0)Most=FMath::Min(Most,130.);
        Car.Speed=Car.Speed<Most?FMath::Min(Most,Car.Speed+(TwoWheels(Car.Kind)?760:560)*Dt):FMath::Max(Most,Car.Speed-2600*Dt);Car.At+=Car.Speed*Dt;
        Car.Blocked=Room0<60&&Car.Speed<10?Car.Blocked+Dt:0;if(Car.Blocked>4.5){Car.Blocked=0;Car.Bold=1.6;}   // nobody waits for ever: roll on at walking pace
        Car.Stuck=Car.Speed>60||Room0>1.e8?0:Car.Stuck+Dt;if(Car.Stuck>24)Car.Leaving=true;                  // but never through the boss: then it takes another way
#if TIDE_TOOLS
        (There&&Left0<5?Tally.Stand:Room0<60&&Car.Speed<40?Tally.Held:Tally.Drive)+=Dt;Tally.Way+=Car.Speed*Dt;Tally.Most=FMath::Max(Tally.Most,Cars.Num());
        if(Car.Speed>150){const P D0(FMath::Cos(FMath::DegreesToRadians(Car.Yaw)),FMath::Sin(FMath::DegreesToRadians(Car.Yaw)));for(const auto& F:Feet){const P Q=F.At-Car.Pos;if(FMath::Abs(P::DotProduct(Q,D0))<Half&&FMath::Abs(P::CrossProduct(Q,D0))<(TwoWheels(Car.Kind)?26.:46.)){++Tally.Touch;Tally.Near=FMath::Min(Tally.Near,FMath::Abs(P::CrossProduct(Q,D0)));break;}}}
#endif
        // Somebody stands where it wanted to stop: near enough, they jump out here.
        const bool Enough=Car.Duty==1&&There&&Left0<900&&Car.Speed<12&&Room0<80;
        if(((There&&Left0<5)||Enough||Car.Duty==2)&&!Car.Leaving)
        {
            if(Car.Duty==1){Car.Duty=2;Car.Wait=Car.Stay;}
            if(Car.Wait<=0)Car.Wait=Car.Kind==EModel::Shuttle?6.:Car.Kind==EModel::Sweeper||Car.Kind==EModel::FogTruck?.1:Car.Load?4.5:3.2;
            Car.Wait-=Dt;if(Car.Wait<=0)Errand(Car,Captain.Game);
        }
        if(Car.Way.Num()>70)if(const int Cut=FMath::Min(First-6,30);Cut>0)
        {
            const double Start0=Car.Far[Cut];Car.Way.RemoveAt(0,Cut);Car.Far.RemoveAt(0,Cut);Car.Top.RemoveAt(0,Cut);for(double& X:Car.Far)X-=Start0;Car.At-=Start0;
        }
        while(Car.Cells.Num()>9)Car.Cells.RemoveAt(0);
        // Front and rear axle both run on the lane, so the tail follows through a corner.
        const double Axle=Half*.6;const P F=On(Car,Car.At+Axle),B=On(Car,Car.At-Axle);Car.Pos=(F+B)*.5;const P Dir=(F-B).GetSafeNormal();
        // Nobody walks through a car: whoever gets too close steps aside, a moment before the bumper is there. Only for the eye, it wears off like any other step aside.
        const double Wide0=TwoWheels(Car.Kind)?42:76,Front=Half+12+Car.Speed*.12;
        for(auto& F0:Feet)if(F0.Who)if(const P Q=F0.At-Car.Pos;Q.SizeSquared()<FMath::Square(Front+Wide0))
        {
            const double L=P::DotProduct(Q,Dir),W=P::CrossProduct(Dir,Q);if(L>Front||L<-Half-12||FMath::Abs(W)>Wide0)continue;
            const P Push=P(-Dir.Y,Dir.X)*((W<0?-1:1)*(Wide0-FMath::Abs(W))*(1.-FMath::Exp(-Dt*30.)));F0.At+=Push;F0.Who->Aside+=Push/Unit;
        }
        // And whoever comes up to its side waits there until it has gone by, or walks along it.
        for(auto& F0:Feet)if(F0.Who)if(const P Q=F0.Who->At*Unit-Car.Pos;Q.SizeSquared()<FMath::Square(Front+180))
        {
            const double L=P::DotProduct(Q,Dir),W=P::CrossProduct(Dir,Q);if(L>Front||L<-Half-16||W*P::CrossProduct(Dir,F0.At-Car.Pos)<0)continue;
            const double A=FMath::DegreesToRadians(F0.Who->Way),Side0=P::CrossProduct(Dir,P(FMath::Cos(A),FMath::Sin(A)))*F0.Who->Speed;
            if(W*Side0<0&&FMath::Abs(Side0)>25&&FMath::Abs(W)-FMath::Abs(Side0)*.2<Wide0+6)F0.Who->Speed=0;
            if(const double Short=Wide0*.88-FMath::Abs(W);Short>0)F0.Who->At+=P(-Dir.Y,Dir.X)*((W<0?-1:1)*Short*(1.-FMath::Exp(-Dt*12.)))/Unit;
        }
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),Turn=Dt>1.e-4?FMath::FindDeltaAngleDegrees(Car.Yaw,Yaw)/Dt:0;Car.Yaw=Yaw;
        const double Tip=TwoWheels(Car.Kind)?FMath::Clamp(Turn*Car.Speed*.00016,-19.,19.):FMath::Clamp(-Turn*Car.Speed*.000028,-3.,3.);Car.Lean=FMath::Lerp(Car.Lean,Tip,1.-FMath::Exp(-Dt*7.));
        const double ZF=Land.At(F/Unit),ZB=Land.At(B/Unit);const V Ahead=V(Dir.X,Dir.Y,(ZF-ZB)/(2*Axle)).GetSafeNormal(),Aside(-Dir.Y,Dir.X,0),Up0=(V::UpVector-Ahead*Ahead.Z).GetSafeNormal();
        const V Up=(Up0+Aside*FMath::Tan(FMath::DegreesToRadians(Car.Lean))).GetSafeNormal();const double Shake=Car.Speed>30?FMath::Sin(Car.At*.06)*.4:0,Pop=Car.Grown<1?FMath::Max(.02,1-FMath::Pow(1-Car.Grown,3.)):1;
        Bodies[I]->SetWorldTransform(Facing(V(Car.Pos.X,Car.Pos.Y,(ZF+ZB)*.5+Roads::Low+.8+Shake),Ahead,Up,Size(Car.Kind)*Pop));
        if(Beams[I]->IsVisible()!=Lit)Beams[I]->SetVisibility(Lit);
    }
}

// ---------------------------------------------------------------- on the water

bool UIslandTraffic::Close(const V& At,double More)const{return FVector::Dist2D(At,Eye)<Reach+More;}
const FTransform* UIslandTraffic::Hull(FName Name)const{const auto* X=Afloat.FindRef(Name).Get();return X&&X->IsVisible()?&X->GetComponentTransform():nullptr;}
bool UIslandTraffic::FerryDue(double From,double To)const{return Voyage.On||Calls.ContainsByPredicate([&](const FCall& Q){return Q.Dock-Come<To&&Q.Dock+Stay+Go>From;});}
void UIslandTraffic::Hide(FName Name){if(auto* X=Afloat.FindRef(Name).Get();X&&X->IsVisible())X->SetVisibility(false);}
void UIslandTraffic::Crew(EModel Kind,int Slot,const FTransform& At,double Time)
{
    if(!Close(At.GetLocation(),200))return;
    const auto Places=Fleet::Seats(Kind);
    for(int I=0;I<Places.Num();++I)
    {
        auto Look=Fleet::Cast(Kind==EModel::Banana?Student:Kind==EModel::Speedboat||Kind==EModel::JetSkiA||Kind==EModel::JetSkiB?Surfer:TwoWheels(Kind)?Remote:I?Couple:Angler,Slot+I*11,I);Look.Bag=Folk::EBag::None;
        if(TwoWheels(Kind)){Look.Top=Folk::ETop::Jacket;Look[Folk::Top]=Kind==EModel::CourierRed?C(Kit::Yellow):C(Kit::Teal);Look[Folk::Trim]=Kit::White;Look.Hat=Folk::EHat::Helmet;Look[Folk::Hat]=Kind==EModel::CourierRed?C(Kit::Coral):C(Kit::White);Look.Low=Folk::ELow::Trousers;Look[Folk::Low]=0x35424c;}
        else if(Kind==EModel::Banana||Kind==EModel::JetSkiA||Kind==EModel::JetSkiB){Look.Over=Folk::EOver::Vest;Look[Folk::Trim]=Kind==EModel::JetSkiB?C(Kit::Yellow):C(0xff6a3d);Look.Hat=Folk::EHat::None;Look.Low=Folk::ELow::Shorts;}
        else if(Kind==EModel::TrawlerRed||Kind==EModel::TrawlerBlue)Folk::Uniform(Look,Fishery);
        Fleet::Ride(Scene()->Crowd,Slot+I,Look,At,Places[I],Time);
    }
}
void UIslandTraffic::Trail(FName Name,const FTransform& At,double Stern,double Wide,double Speed,double Time)
{
    auto& W=Wakes.FindOrAdd(Name);W.Wide=Wide;W.Grow=Wide*.35+Speed*.075;W.Power=FMath::Clamp(Speed/240.,0.,1.);W.Life=FMath::Clamp(2.+Speed*.005,2.2,6.);
    const V Q=At.TransformPosition(V(Stern,0,0));const P Here(Q.X,Q.Y);
    if(W.Trail.Num()&&P::DistSquared(W.Trail.Last(),Here)>FMath::Square(1400.)){W.Trail.Reset();W.Born.Reset();}
    W.Head=Here;W.Goes=Speed>24;
    if(Speed>24&&(W.Trail.IsEmpty()||P::DistSquared(W.Trail.Last(),Here)>FMath::Square(FMath::Max(34.,Speed*.13)))){W.Trail.Add(Here);W.Born.Add(Time);}
}
// A boat at a point of a local frame, looking along Way.
UIslandTraffic::FAfloat UIslandTraffic::Float(FName Name,EModel Kind,const FTransform& Frame,P At,P Way,double Heel,double Phase,double Swell)
{
    auto* X=Boat(Name,Kind);if(!X->IsVisible())X->SetVisibility(true);
    const V W=Frame.TransformVectorNoScale(V(Way.X,Way.Y,0)).GetSafeNormal(),Aside(-W.Y,W.X,0),Q=Frame.TransformPosition(V(At.X,At.Y,0));
    const V Ahead=(W+V(0,0,FMath::Sin(Beat*.94+Phase)*.011*Swell*Wild)).GetSafeNormal(),Up=(V::UpVector+Aside*(Heel+FMath::Sin(Beat*1.13+Phase*2)*.016*Swell*Wild)).GetSafeNormal();
    const FTransform T=Facing(V(Q.X,Q.Y,Sea+FMath::Sin(Beat*1.02+Phase)*1.6*Swell*Wild),Ahead,Up);const V Old=X->GetComponentLocation();X->SetWorldTransform(T);
    return {T,Since>1.e-4?FMath::Min(1200.,FVector::Dist2D(Old,T.GetLocation())/Since):0.};
}
// The ferry keeps the timetable of the simulation, plus the trips that take people home. It is alongside a little early, so the
// first guests walk ashore just when the simulation lets them land.
void UIslandTraffic::Ferry(AIslandCaptain& Captain,double Dt,double Time)
{
    const auto& S=Captain.Game.S;const auto& Port=Scene()->Harbour->Now;const FTransform Berth=Port.Berth.Frame();const double E=Port.Side;const bool Calm=!Harbour::Rough(S);
    if(S.Day!=Day){Calls.Reset();Pax.Reset();Homeward.Reset();Day=S.Day;}
    for(const auto& X:S.VisitorBook.Boats)if(X.Island==Island)
    {
        auto* Known=Calls.FindByPredicate([&](const FCall& Q){return Q.Key==X.Minute;});if(!Known){Known=&Calls.AddDefaulted_GetRef();Known->Key=X.Minute;Known->Dock=X.Minute-Early;}
        Known->People=X.People;Known->Type=X.Type;
    }
    // Whoever walks out of the simulation at the landing turns up on the pier.
    TSet<int> Here;for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Island==Island&&Guest.State==GuestLeaving){Here.Add(Guest.Id);if(!Homeward.Contains(Guest.Id)){FPax Q;Q.Type=Guest.Type;Q.Seed=Guest.Id;Q.Slot=Guest.Size;Homeward.Add(Guest.Id,Q);}}
    for(auto It=Homeward.CreateIterator();It;++It)if(!Here.Contains(It.Key()))
    {
        const auto& G=It.Value();if(Calm)for(int I=0;I<FMath::Min(G.Slot,4)&&Pax.Num()<14;++I){FPax Q=G;Q.Member=I;Q.Since=Now+I*.7;Q.Bag=(Q.Seed+I)%4==0;Q.Slot=0;while(Pax.ContainsByPredicate([&](const FPax& O){return O.Slot==Q.Slot;}))++Q.Slot;Pax.Add(Q);}
        It.RemoveCurrent();
    }
    if(!Calm)Pax.Reset();                        // everybody has gone back to the terminal
    const bool Rush=!Island&&FestivalOn(S.Day)==NationalDay&&Now<19.7*60;     // then there is always another one
    if(Pax.Num()&&!Rush&&!Calls.ContainsByPredicate([&](const FCall& Q){return Q.Dock+Stay-4>Now&&Q.Dock<Now+75;})){auto& Q=Calls.AddDefaulted_GetRef();Q.Dock=Now+Come+3;Q.Key=-int(Now);Q.Home=true;}
    if(Voyage.On&&Voyage.Over){auto& Q=Calls.AddDefaulted_GetRef();Q.Dock=Now-Voyage.T;Q.Key=-int(Now);Q.Home=Q.Bare=true;Voyage=FVoyage();}
    FCall* Call=nullptr;for(auto& Q:Calls)if(Now>=Q.Dock-Come&&Now<=Q.Dock+Stay+Go)Call=&Q;
    FCall Film;if(Voyage.On){Film.Dock=Now-(Voyage.Run>0?-.5:Voyage.T);Film.Home=Film.Bare=true;Call=&Film;}
    FerryAt=-1.e4;
    if(!Call||!Calm){Hide(TEXT("Ferry"));Hide(TEXT("Party"));Hide(TEXT("Ramp"));Wakes.Remove(TEXT("Ferry"));Passengers(Captain,nullptr,FAfloat(),Time);return;}
    // While the canoes come past, the ferry stays out at sea or alongside.
    if(!Voyage.On&&Regatta(S,Island,Now)&&Scene()->Fair)if(const double T0=Now-Call->Dock;(T0>-19.5&&T0<-17.5&&Scene()->Fair->Passing(Berth.TransformPosition(V(Harbour::Approach(E,2700).At,0)),2500,13))||(T0>Stay-1.&&T0<Stay+1.&&Scene()->Fair->Passing(Berth.TransformPosition(V(Harbour::Leave(E,2700).At,0)),2500,17)))Call->Dock+=Minutes;
    const double T=FerryAt=Now-Call->Dock;P At(Harbour::BerthX,0),Way(0,-E);double Heel=0;
    if(T<0){const double Run=Voyage.On?Voyage.Run:10800*FMath::Pow(-T/Come,2.3);const auto In=Harbour::Approach(E,Run);At=In.At;Way=In.Way;Heel=-E*.016*FMath::SmoothStep(300.,900.,Run)*(1-FMath::SmoothStep(1500.,2300.,Run));}
    else if(T>Stay)
    {
        const double Run=13500*FMath::Pow((T-Stay)/Go,1.9);const auto Out=Harbour::Leave(E,Run);At=Out.At;Way=Out.Way;Heel=E*.022*FMath::Sin(FMath::Min(1.,Run/2046)*PI);
    }
    const auto Ship=Float(TEXT("Ferry"),EModel::Ferry,Berth,At,Way,Heel,0,.5);Trail(TEXT("Ferry"),Ship.At,560,150,Ship.Speed,Time);
    if(Call->Type<-1){auto* X=Boat(TEXT("Party"),EModel::Party);if(!X->IsVisible())X->SetVisibility(true);X->SetWorldTransform(Ship.At);}else Hide(TEXT("Party"));
    const double Down=FMath::SmoothStep(.5,2.6,T)*(1-FMath::SmoothStep(Stay-3.,Stay-.6,T));
    if(Down>.01)
    {
        auto* X=Boat(TEXT("Ramp"),EModel::Ramp);if(!X->IsVisible())X->SetVisibility(true);const double A=FMath::DegreesToRadians(FMath::Lerp(82.,-10.,Down));
        const V Out=Berth.TransformVectorNoScale(V(FMath::Cos(A),0,FMath::Sin(A))),Up=Berth.TransformVectorNoScale(V(-FMath::Sin(A),0,FMath::Cos(A)));X->SetWorldTransform(Facing(Berth.TransformPosition(V(Harbour::BerthX+206,-20*E,Sea+64)),Out,Up));
    }
    else Hide(TEXT("Ramp"));
    Passengers(Captain,Call,Ship,Time);
}
// When the whole country travels, more ships fill the gaps of the timetable: one casts off, the next one is already coming in. For the eye
// only, nobody in the simulation is on board.
void UIslandTraffic::Relay(AIslandCaptain& Captain,double Time)
{
    constexpr double Clearing=16;                      // minutes until the one that leaves is out of the way of the one that comes
    static const FName Hulls[]={TEXT("FerryB"),TEXT("FerryC"),TEXT("FerryD")};const auto& S=Captain.Game.S;double Dock[3]={-1.e5,-1.e5,-1.e5};int No[3]={};
    if(!Island&&FestivalOn(S.Day)==NationalDay&&!Harbour::Rough(S)&&!Voyage.On)
    {
        TArray<double> Fixed;for(const auto& Q:Calls)Fixed.Add(Q.Dock);Fixed.Sort();double Free=7*60+20;int N=0;
        for(int I=0;I<=Fixed.Num();++I)
        {
            const double End=I<Fixed.Num()?Fixed[I]-Clearing:19*60+50;for(;Free+Stay<=End;Free+=Stay+Clearing,++N)if(Now>=Free-Come&&Now<=Free+Stay+Go){Dock[N%3]=Free;No[N%3]=N;}
            if(I<Fixed.Num())Free=FMath::Max(Free,Fixed[I]+Stay+Clearing);
        }
    }
    auto& Stage=*Scene();const auto& Port=Stage.Harbour->Now;const FTransform Berth=Port.Berth.Frame();const double E=Port.Side,Pier=Sea+Harbour::PierTop;bool Plank=false;
    for(int I=0;I<3;++I)
    {
        if(Dock[I]<0){Hide(Hulls[I]);Wakes.Remove(Hulls[I]);continue;}
        const double T=Now-Dock[I];P At(Harbour::BerthX,0),Way(0,-E);double Heel=0;
        if(T<0){const double Run=10800*FMath::Pow(-T/Come,2.3);const auto In=Harbour::Approach(E,Run);At=In.At;Way=In.Way;Heel=-E*.016*FMath::SmoothStep(300.,900.,Run)*(1-FMath::SmoothStep(1500.,2300.,Run));}
        else if(T>Stay){const double Run=13500*FMath::Pow((T-Stay)/Go,1.9);const auto Out=Harbour::Leave(E,Run);At=Out.At;Way=Out.Way;Heel=E*.022*FMath::Sin(FMath::Min(1.,Run/2046)*PI);}
        const auto Ship=Float(Hulls[I],EModel::Ferry,Berth,At,Way,Heel,I*1.7+1,.5);Trail(Hulls[I],Ship.At,560,150,Ship.Speed,Time);
        if(const double Down=FMath::SmoothStep(.5,2.6,T)*(1-FMath::SmoothStep(Stay-3.,Stay-.6,T));Down>.01)
        {
            Plank=true;auto* X=Boat(TEXT("RampB"),EModel::Ramp);if(!X->IsVisible())X->SetVisibility(true);const double A=FMath::DegreesToRadians(FMath::Lerp(82.,-10.,Down));
            X->SetWorldTransform(Facing(Berth.TransformPosition(V(Harbour::BerthX+206,-20*E,Sea+64)),Berth.TransformVectorNoScale(V(FMath::Cos(A),0,FMath::Sin(A))),Berth.TransformVectorNoScale(V(-FMath::Sin(A),0,FMath::Cos(A)))));
        }
        // Down the ramp with a suitcase each, over the bridge and into town: from there on the walkers of the festival take over.
        int Gone=0;const double Step=300*Captain.Duration/60.;const V On[]={Berth.TransformPosition(V(Harbour::BerthX+140,-20*E,Sea+64)),Berth.TransformPosition(V(-650,-20*E,Pier)),Berth.TransformPosition(V(-500,-10*E,Pier)),Berth.TransformPosition(V(-376,0,Pier+4)),Roads::Relief(Island).World(Port.Berth.Tile(Port.Gate+4,0),9),Roads::Relief(Island).World(Port.Berth.Tile(Port.Gate+220,0),9)};
        for(int J=0;J<12;++J){const double Way0=(T-2.7-J*.6)*Step;if(Way0<=0)continue;++Gone;if(Close(On[2],900))Fleet::Stroll(Stage.Crowd,300+I*60+J,Fleet::Cast((J/2*5+No[I])%int(CountGuestTypes),No[I]*53+J/2,J%2),MakeArrayView(On),Way0,300,J%3!=1);}
        if(!Close(Ship.At.GetLocation(),900))continue;const auto Places=Fleet::Seats(EModel::Ferry);const int Full=FMath::Min(Places.Num(),T>Stay?9:FMath::Max(3,24-Gone));
        for(int J=0;J<Full;++J){auto Look=Fleet::Cast(!J?int(Angler):(J*3+No[I])%int(CountGuestTypes),No[I]*31+J*7,J%2);if(!J)Folk::Uniform(Look,Station);auto How=Places[J];if(T>-12&&T<0&&J%4==3)How.Act=Folk::EAct::Wave;Fleet::Ride(Stage.Crowd,320+I*60+J,Look,Ship.At,How,Time);}
    }
    if(!Plank)Hide(TEXT("RampB"));
}
void UIslandTraffic::Passengers(AIslandCaptain& Captain,FCall* Call,const FAfloat& Ship,double Time)
{
    auto& Stage=*Scene();const auto& Port=Stage.Harbour->Now;const FTransform Berth=Port.Berth.Frame();const double E=Port.Side,T=Call?Now-Call->Dock:-1.e4,Pier=Sea+Harbour::PierTop;
    constexpr double Pace=300;const double Step=Pace*Captain.Duration/60.;          // cm in a game minute
    const auto& Land=Roads::Relief(Island);const P Gate=Port.Berth.Tile(Port.Gate+4,0),Door=Port.Indoors?Port.Berth.Tile(Port.Gate+60,0):Port.Terminal?Port.Door:Port.Berth.Tile(620,0);
    auto On=[&](double X,double Y,double Z){return Berth.TransformPosition(V(X,Y,Z));};
    const V Inside=On(Harbour::BerthX+140,-20*E,Sea+64),Foot=On(-650,-20*E,Pier),Middle=On(-500,-10*E,Pier),Sill=On(-376,0,Pier+4),Shore=Land.World(Gate,9),Home=Land.World(Door,9);
    const bool Seen=Close(Middle,900);
    // Ashore: down the ramp, across the bridge, into the terminal.
    const int Coming=Call&&!Call->Home&&Call->People>0?FMath::Clamp(2+Call->People/3,3,14):0;int Gone=0;
    for(int I=0;I<Coming;++I)
    {
        const double Way0=(T-2.7-I*.55-Noise(I,Day,5)*.3)*Step;if(Way0<=0)continue;
        ++Gone;if(!Seen)continue;
        const double Off=(Noise(I,3,5)-.5)*70;const V Line[]={Inside,Foot,Middle+Berth.TransformVectorNoScale(V(Off*.6,Off,0)),Sill+Berth.TransformVectorNoScale(V(0,Off*.6,0)),Shore+Berth.TransformVectorNoScale(V(0,Off*.6,0)),Home};
        Fleet::Stroll(Stage.Crowd,40+I,Fleet::Cast(Call->Type<-1?int(Worker):Call->Type>=0?Call->Type:(I/2*5+Day)%int(CountGuestTypes),Day*53+Call->Key+I/2,I%2),MakeArrayView(Line),Way0,Pace,I%3==0);
    }
    // Home: over the bridge to a free spot, wait, and on board once everybody else is off.
    // On the days of the very high tide the landing stage is awash, so they wait at the gate and only cross it to go on board.
    const bool Wet=FloodLevel(Captain.Game,Captain.Game.S.Day)>30.;int Boarded=0;
    for(int I=0;I<Pax.Num();++I)
    {
        auto& Q=Pax[I];const auto Look=Fleet::Cast(Q.Type,Q.Seed,Q.Member);const int K=Q.Slot/2;
        const double Aside=Q.Slot%2?-E*(120+K*44.):E*(80+K*44.);
        const V Spot=Wet?Land.World(Port.Berth.Tile(Port.Gate+34+Q.Slot%3*40,Aside),9):On(-478-Q.Slot%3*40,Aside,Pier),Half=FMath::Lerp(Home,Shore,.5),Turn=FMath::Lerp(Shore,Spot,.3);
        const V In[]={Home,Wet?Half:Shore,Wet?Shore:Sill,Wet?Turn:Middle,Spot},Out[]={Spot,Wet?Sill:Foot,Inside};double Long=0;for(int J=0;J<4;++J)Long+=V::Dist(In[J],In[J+1]);
        const double Way0=(Now-Q.Since)*Step;
        if(Q.Board<0&&T>(Coming?11.:3.4)&&T<Stay-7&&Way0>Long)Q.Board=T+I*.6;
        if(T<-1.e3)Q.Board=-1;
        if(Q.Board>=0&&T>=Q.Board){const double Away=(T-Q.Board)*Step;if(Away>V::Dist(Spot,Out[1])+V::Dist(Out[1],Inside)){++Boarded;continue;}if(Seen)Fleet::Stroll(Stage.Crowd,60+I,Look,MakeArrayView(Out),FMath::Max(1.,Away),Pace,Q.Bag);continue;}
        if(!Seen||Way0<0)continue;
        if(Way0<Long){Fleet::Stroll(Stage.Crowd,60+I,Look,MakeArrayView(In),FMath::Max(1.,Way0),Pace,Q.Bag);continue;}
        // Everybody looks up when she comes in.
        const bool Near=T>-9&&T<2;const V Look0=Near?Ship.At.GetLocation()-Spot:Berth.TransformVectorNoScale(V(-1,E*.5,0));static constexpr Folk::EAct Pass[]={Folk::EAct::Phone,Folk::EAct::Wait,Folk::EAct::LookAround,Folk::EAct::Chat,Folk::EAct::Idle};
        Fleet::FRide How;How.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look0.Y,Look0.X))+(Noise(I,Q.Seed,5)-.5)*(Near?20:70);How.Act=Near?(I%4==0?Folk::EAct::Photo:I%4==1?Folk::EAct::Wave:Folk::EAct::LookAround):Pass[(I+Q.Seed)%5];
        Fleet::Ride(Stage.Crowd,60+I,Look,FTransform(Spot),How,Time);
    }
    if(!Call||T>Stay)Pax.RemoveAll([&](const FPax& Q){return Q.Board>=0&&Call;});
    if(Call&&T<=Stay)Call->Boarded=Boarded;
    // On deck.
    if(!Call||!Close(Ship.At.GetLocation(),900))return;
    const auto Places=Fleet::Seats(EModel::Ferry);
    const int Full=Call->Bare?(Voyage.On?Voyage.Aboard:1):FMath::Min(Places.Num(),FMath::Max(3,(Call->Home?4:FMath::Clamp(7+Call->People/2,7,27))-Gone)+(T>Stay?Call->Boarded:Boarded));
    for(int I=0;I<Full;++I)
    {
        auto Look=Fleet::Cast(!I?int(Angler):Call->Type<-1?int(Worker):Call->Type>=0?Call->Type:(I*3+Day)%int(CountGuestTypes),Day*31+I*7+Call->Key,I%2);if(!I)Folk::Uniform(Look,Station);
        auto How=Places[I];if(T>-12&&T<0&&I%5==3)How.Act=Folk::EAct::Wave;
        Fleet::Ride(Stage.Crowd,I,Look,Ship.At,How,Time);
    }
}
void UIslandTraffic::Sail(AIslandCaptain& Captain,double Dt,double Time)
{
    auto& Stage=*Scene();if(!Stage.Harbour)return;
    const auto& S=Captain.Game.S;const auto& L=Captain.Game.Here();const auto& Port=Stage.Harbour->Now;const FTransform Berth=Port.Berth.Frame(),Quay=Port.Quay.Frame();
    const double E=Port.Side;const bool Calm=!Harbour::Rough(S);Sea=Stage.WaterHeight;Wild=S.Weather==Gale?2.2:1.;Beat=Time;
    Ferry(Captain,Dt,Time);Relay(Captain,Time);

    // Fishing boats: out at dawn, back in the afternoon.
    const bool Race0=!Island&&FestivalOn(S.Day)==CanoeRace;        // the fishermen all paddle, their boats stay where they are, and nobody is in the way
    const int Boats=L.Built(Fishery)>0?2:L.Built(Pier)>0?1:0;static const FName Smacks[]={TEXT("TrawlerA"),TEXT("TrawlerB")};
    for(int I=0;I<2;++I)
    {
        if(I>=Boats||Ashore[I]){Hide(Smacks[I]);Wakes.Remove(Smacks[I]);continue;}
        const double Leave=6*60+25+I*28,Back=15*60+20+I*45,Trip=64,Out=Calm&&!Race0?FMath::Clamp((Now-Leave)/Trip,0.,1.)*(1-FMath::Clamp((Now-Back)/Trip,0.,1.)):0;
        const double U=FMath::SmoothStep(0.,1.,Out);P Way,At=Fishing(I,E,U,&Way)+P(0,Swing[I]);if(Now>=Back)Way=Way*-1.;
        if(Out<=0)Way=P(-1,E*.35);
        if(U>=1){const double W=Flow*.05+I*2;At+=P(FMath::Cos(W)-1,FMath::Sin(W))*900;Way=P(-FMath::Sin(W),FMath::Cos(W));}
        const auto Smack=Float(Smacks[I],I?EModel::TrawlerBlue:EModel::TrawlerRed,Berth,At,Way,0,1.7+I*2.1,1);Trail(Smacks[I],Smack.At,170,64,Smack.Speed,Time);
        if(Out>0)Crew(I?EModel::TrawlerBlue:EModel::TrawlerRed,110+I,Smack.At,Time);
    }

    // Fun on the water: warm days without rain.
    if(Fun&&!Race0&&(S.Season()==1||S.Weather==Heat)&&S.Weather!=Showers&&!Harbour::Shut(S)&&Now>9*60&&Now<18*60+40)for(const auto& X:Toys)
    {
        double A=Flow*X.Pace+X.Phase;P Ahead=X.Loop(A+.02);if(X.Behind>0){Ahead=X.Loop(A);double Rope=0;for(int I=0;I<60&&Rope<X.Behind;++I){Rope+=P::Distance(X.Loop(A),X.Loop(A-.012));A-=.012;}}
        const P At=X.Loop(A),D=(X.Loop(A+.02)-At).GetSafeNormal(),D2=(X.Loop(A+.08)-X.Loop(A+.06)).GetSafeNormal();
        const auto Toy=Float(X.Name,X.Kind,Lagoon,At,(Ahead-At).GetSafeNormal(),FMath::Clamp((D.X*D2.Y-D.Y*D2.X)*2.2,-1.,1.)*X.Heel,X.Phase*3,1.5);Trail(X.Name,Toy.At,X.Stern,X.Wide,Toy.Speed,Time);Crew(X.Kind,X.Slot,Toy.At,Time);
    }
    else for(const TCHAR* Name:{TEXT("Speedboat"),TEXT("Banana"),TEXT("JetA"),TEXT("JetB")}){Hide(Name);Wakes.Remove(Name);}

    // Two sails, one close enough to be seen from the breakwater, whenever the weather is good enough.
    for(int I=0;I<2;++I)
    {
        const TCHAR* Name=I?TEXT("SailB"):TEXT("SailA");if(!Calm||S.Weather==Showers||Now<8*60||Now>19*60+30||(!I&&Ashore[2])){Hide(Name);continue;}
        const double A=Flow*(I?-.017:.03)+I*2.4+.6;P Way;const P At=Sailing(I,E,A,&Way)+P(0,I?0:Swing[2]);if(I)Way=Way*-1.;
        const auto Yacht=Float(Name,I?EModel::SailB:EModel::SailA,Berth,At,Way.GetSafeNormal(),I?-.10:.10,4+I*1.3,1.2);Trail(Name,Yacht.At,190,34,Yacht.Speed*.7,Time);Crew(I?EModel::SailB:EModel::SailA,140+I*4,Yacht.At,Time);
    }

    // Freight between the islands ties up at the quay. The cargo record says when, the ship stays a while after that to unload.
    const FTICargo* Load=nullptr;double T0=1.e9;
    for(const auto& C0:S.Cargo)if(C0.From!=C0.To&&(C0.From==Island||C0.To==Island))
    {
        const double Rest=C0.Tick*60.-FMath::Fmod(Now,60.),Gone=C0.MaxTicks*60.-Rest,When=C0.From==Island?Gone:Rest;if(When<T0&&When<54){T0=When;Load=&C0;}
    }
    if(Load)
    {
        const bool Out=Load->From==Island;const uint32 Key=HashCombine(uint32(Load->From*7+Load->To*3+Load->Item*31),uint32(Load->Qty*64+Load->MaxTicks))|1u;
        if(Key!=Freight.Key){const bool Moored=Freight.Stage==1&&Freight.Phase>-6;Freight={Key,Out?2:1,Out?(Moored?FMath::Min(T0,0.):T0):-T0};}
    }
    if(Freight.Stage==1&&Freight.Phase>44)Freight={Freight.Key,2,0};
    // She waits for the ferry to clear the harbour first.
    if(Freight.Stage){const bool Gives=Race0&&Scene()->Fair&&((Freight.Stage==1&&Freight.Phase>-28&&Freight.Phase<-25)||(Freight.Stage==2&&Freight.Phase<5))&&Scene()->Fair->Passing(Quay.TransformPosition(V(-2600,E*900,0)),2600,24);const bool Hold=Gives||Freight.Stage==2&&Freight.Phase<5&&Freight.Phase+Minutes>=4.5&&FerryAt>Stay-4&&FerryAt<Stay+16;if(!Hold)Freight.Phase+=Minutes;}
    if(!Freight.Stage||(Freight.Stage==2&&Freight.Phase>58)||(!Calm&&Freight.Stage==1&&Freight.Phase<-40)){Freight.Stage=0;Hide(TEXT("CargoShip"));Wakes.Remove(TEXT("CargoShip"));}
    else
    {
        P At(-1140,E*250),Way(0,-E);
        if(Freight.Stage==1){const double Q=FMath::Pow(FMath::Clamp((-Freight.Phase-2)/52.,0.,1.),1.8),Y=11500*Q;At+=P(-.00016*Y*Y-FMath::Min(Y,700.)*.5,E*Y);Way=P(.00032*Y+.35*FMath::SmoothStep(0.,60.,Y)*(1-FMath::SmoothStep(500.,900.,Y)),-E).GetSafeNormal();}
        else
        {
            // Off the quay sideways, round on the spot, out to sea.
            const double Aside=FMath::SmoothStep(5.,20.,Freight.Phase),Turn=FMath::SmoothStep(9.,25.,Freight.Phase)*PI*.5,Run=13500*FMath::Pow(FMath::Clamp((Freight.Phase-19)/39.,0.,1.),2.);
            At+=P(-1500*Aside-Run,E*Aside*260);Way=P(-FMath::Sin(Turn),-E*FMath::Cos(Turn));
        }
        const auto Ship=Float(TEXT("CargoShip"),EModel::CargoShip,Quay,At,Way,0,2.6,.5);Trail(TEXT("CargoShip"),Ship.At,480,110,Ship.Speed,Time);
    }
    if(Stage.Nightfall()>.02f)
    {
        int Id=1410000;const FName Ferry0(TEXT("Ferry"));
        for(const FName& Name:{Ferry0,FName(TEXT("CargoShip")),Smacks[0],Smacks[1]}){const auto* X=Afloat.FindRef(Name).Get();if(!X||!X->IsVisible())continue;Stage.Shine(++Id,X->GetComponentTransform().TransformPosition(V(Name==Ferry0?100:0,0,300)),0xffedc8,Name==Ferry0?1.2f:.7f,900,0);}
    }
}

// ---------------------------------------------------------------- in the air

void UIslandTraffic::Fly(AIslandCaptain& Captain,double Time)
{
    auto& Stage=*Scene();if(!Stage.Harbour)return;
    const auto& S=Captain.Game.S;const auto& L=Captain.Game.Here();
    const auto* Depot=L.ById(L.Nearest(Warehouse,L.Dock));if(!Depot)Depot=L.ById(L.Nearest(Hall,L.Dock));
    const V Drop=WorldAt(Island,Depot?Pt(Depot->Cell):Pt(L.Dock),0),Far0=Stage.Harbour->Now.Berth.Frame().TransformPosition(V(-13000,3200*Stage.Harbour->Now.Side,1500));
    for(auto& X:Sky)X.Seen=false;
    for(const auto& Load:S.Supply.Coming)
    {
        if(!Load.Drone||Load.Island!=Island||Load.Day!=S.Day)continue;
        const double Rest=Load.Minute-Now;if(Rest>26)continue;
        const uint32 Key=uint32(Load.Minute*64+Load.Item)|0x10000u;auto* Known=Sky.FindByPredicate([&](const FSky& Q){return Q.Key==Key;});
        if(!Known){if(Sky.Num()>=3)continue;int Slot=0;while(Sky.ContainsByPredicate([&](const FSky& Q){return Q.Slot==Slot;}))++Slot;Known=&Sky.AddDefaulted_GetRef();Known->Key=Key;Known->Slot=Slot;Known->At=Far0;}
        // In over the sea, then down to the yard.
        Known->Seen=true;Known->Go=0;const V Over=Drop+V(-60+Known->Slot*110,Known->Slot*40-40,0),Old=Known->At;
        const double In=FMath::SmoothStep(0.,1.,1-FMath::Clamp((Rest-4)/22,0.,1.)),Low=FMath::SmoothStep(0.,1.,1-FMath::Clamp((Rest-.6)/3.2,0.,1.));
        Known->At=FMath::Lerp(Far0,Over,In);Known->At.Z=FMath::Lerp(FMath::Lerp(Far0.Z,Over.Z+560,FMath::Pow(In,1.6)),Over.Z+250,Low);const V D=Known->At-Old;if(D.SizeSquared2D()>1)Known->Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
    }
    for(int I=Sky.Num()-1;I>=0;--I)
    {
        auto& X=Sky[I];auto* Body=Boat(FName(TEXT("Drone"),X.Slot+1),EModel::Drone);auto* Load=Boat(FName(TEXT("Parcel"),X.Slot+1),EModel::Parcel);
        if(!X.Seen)
        {
            // The parcel is in the warehouse. Up, round and home over the sea.
            if(X.Go<=0)X.From=X.At;
            X.Go+=FMath::Min(.1,Since);const double Q=FMath::Clamp(X.Go/9.,0.,1.);X.At=FMath::Lerp(X.From,Far0,Q*Q*Q);X.At.Z=FMath::Lerp(X.From.Z,Far0.Z,FMath::SmoothStep(0.,.45,Q));
            const V D=Far0-X.From;X.Yaw+=FMath::FindDeltaAngleDegrees(X.Yaw,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)))*FMath::Min(1.,Since*2.2);
            if(Q>=1){Body->SetVisibility(false);Load->SetVisibility(false);Sky.RemoveAt(I);continue;}
        }
        const FTransform T(FRotator((X.Seen?6:9)+FMath::Sin(Time*1.7)*2,X.Yaw+180,FMath::Cos(Time*1.3)*3),X.At+V(0,0,FMath::Sin(Time*2.1)*4),V(1.5));
        Body->SetVisibility(true);Body->SetWorldTransform(T);Load->SetVisibility(X.Seen);if(X.Seen)Load->SetWorldTransform(FTransform(FRotator(0,X.Yaw,0),T.GetLocation(),V(1.3)));
    }
}
void UIslandTraffic::DrawFoam(double Time)
{
    TArray<V> Pos,Nrm;TArray<int32> Ind;TArray<P> Uv,Info;TArray<FColor> Col;const double Z=Scene()->WaterHeight+7;
    for(auto& Pair:Wakes)
    {
        auto& W=Pair.Value;while(W.Born.Num()&&Time-W.Born[0]>W.Life){W.Born.RemoveAt(0);W.Trail.RemoveAt(0);}
        const int Laid=W.Trail.Num(),N=Laid+int(W.Goes&&Laid&&P::DistSquared(W.Head,W.Trail.Last())>4);if(Laid<3)continue;
        const int A=Pos.Num();double Run=0;auto Spot=[&](int I)->const P&{return I<Laid?W.Trail[I]:W.Head;};   // the last one is the stern itself
        for(int I=0;I<N;++I)
        {
            const double Age=I<Laid?(Time-W.Born[I])/W.Life:0,Half=W.Wide*.5+W.Grow*Age*W.Life*.42;const P D=(Spot(FMath::Min(N-1,I+1))-Spot(FMath::Max(0,I-1))).GetSafeNormal(),Q(-D.Y,D.X);if(I)Run+=P::Distance(Spot(I),Spot(I-1));
            const FColor K(255,255,255,uint8(255*W.Power*(I?1:0)));for(double Across:{-1.,0.,1.}){const P O=Spot(I)+Q*Half*Across;Pos.Add(V(O.X,O.Y,Z));Nrm.Add(V::UpVector);Uv.Add(P(Age,Across));Info.Add(P(Run,Half));Col.Add(K);}
            if(I)for(int S=0;S<2;++S){const int B=A+(I-1)*3+S;Ind.Append({B,B+3,B+4,B,B+4,B+1});}
        }
    }
    const TArray<P> None;if(Pos.IsEmpty()){Foam->ClearMeshSection(0);return;}
    Foam->CreateMeshSection(0,Pos,Ind,Nrm,Uv,Info,None,None,Col,TArray<FProcMeshTangent>(),false);Foam->SetMaterial(0,Glare);
}
void UIslandTraffic::Summon(int People,int Type)
{
    auto& Q=Calls.AddDefaulted_GetRef();Q.Key=9000+Calls.Num();Q.Dock=Now+20;Q.People=People;Q.Type=Type;Q.Home=People<=0;
}
void UIslandTraffic::Move(AIslandCaptain& Captain,double Dt,double Time)
{
    if(Island<0||Captain.Game.S.Local!=Island)return;
    // Traffic lives in game time: it stops with the clock and keeps up when the player speeds things up.
    const auto& S=Captain.Game.S;Now=S.Minute+Captain.ClockDelta;const double Total=(S.Day-1)*1440.+Now;double Run=Clock<0?0:(Total-Clock)*Captain.Duration/60.;Clock=Total;
    if(Run<0||Run>4){Run=0;Pax.Reset();Homeward.Reset();Freight=FFreight();}     // a night's sleep or a loaded game is a cut, not a drive
    Minutes=Run*60./Captain.Duration;Run=FMath::Min(Run,.6);Since=Dt;Flow+=Run;Eye=Captain.LookAt;Reach=Captain.LensReach*1.15;
    if(Claimed.Num()){TSet<uint32> Alive;for(const auto& C0:S.Cargo)if(C0.From==C0.To&&C0.To==Island)Alive.Add(LoadKey(C0));Claimed=Claimed.Intersect(Alive);}
    {
        const Cost::FScope Watch(Cost::Road);
        const int Steps=FMath::Max(1,FMath::CeilToInt(Run/.05));for(int I=0;I<Steps;++I)Drive(Captain,Run/Steps);
        for(int I=0;I<Cars.Num();++I)if(TwoWheels(Cars[I].Kind)&&Cars[I].Grown>.6)Crew(Cars[I].Kind,200+Cars[I].Id,Bodies[I]->GetComponentTransform(),Time);
    }
    Flash(Time);
    {const Cost::FScope Watch(Cost::Sea);Sail(Captain,Dt,Time);}
    {const Cost::FScope Watch(Cost::Air);Fly(Captain,Time);}
    FoamIn-=Dt;if(FoamIn<=0){const Cost::FScope Watch(Cost::Foam);FoamIn=1./30.;DrawFoam(Time);}
#if TIDE_TOOLS
    if(!Watched.IsEmpty()&&Captain.Lensing.Camera)
    {
        const auto* Names0=TEXT("VanTeal,VanYellow,Taxi,CarCoral,CarCream,CourierRed,CourierBlue,Shuttle,Sweeper,PoliceCar,FireTruck,MedicVan,FogTruck");TArray<FString> List;FString(Names0).ParseIntoArray(List,TEXT(","));const int Kind=List.IndexOfByKey(Watched);
        if(const auto* Car=Cars.FindByPredicate([&](const FCar& Q){return int(Q.Kind)==Kind;}))Captain.Lensing.Look=Car->Pos/Unit;
        else if(const auto* X=Afloat.FindRef(FName(*Watched)).Get();X&&X->IsVisible())Captain.Lensing.Look=P(X->GetComponentLocation().X,X->GetComponentLocation().Y)/Unit;
    }
    static const bool Review=[]{int N=0;return FParse::Value(FCommandLine::Get(),TEXT("TidePerformance="),N);}();static int Frames=0;if(Review&&++Frames%600==0)Report();
#endif
}
