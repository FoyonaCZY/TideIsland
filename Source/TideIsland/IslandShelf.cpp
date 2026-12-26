#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandCoach.h"
#include "IslandCraft.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandTraffic.h"
#include "TideIsland.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "ProceduralMeshComponent.h"

#if TIDE_TOOLS
// A shelf to look at models on their own: Tide.Shelf <cars|works|two|boats|gear|props|goods> [x] [y] puts them in rows on the lawn around that tile and
// writes how many vertices each one has. For pictures, with "stage":"gallery","kinds":[].
namespace
{
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Clay::Kit;
struct FItem {const TCHAR* Name;TFunction<void(Batch&)> Draw;double Wide=230;};
TArray<FItem> Row(const FString& What)
{
    TArray<FItem> A;const V O=V::ZeroVector;
    if(What==TEXT("cars"))
    {
        A.Add({TEXT("hatch"),[=](Batch& M){Car(M,O,0,Coral);}});A.Add({TEXT("cream"),[=](Batch& M){Car(M,O,0,0xf4ead6);}});A.Add({TEXT("buggy"),[=](Batch& M){Car(M,O,0,Yellow,1);}});A.Add({TEXT("police"),[=](Batch& M){PoliceCar(M,O,0);}});A.Add({TEXT("taxi"),[=](Batch& M){Fleet::Model(M,Fleet::EModel::Taxi);}});
        A.Add({TEXT("van"),[=](Batch& M){Van(M,O,0,White,Teal,8);}});A.Add({TEXT("yellow"),[=](Batch& M){Van(M,O,0,Yellow,White,8);}});A.Add({TEXT("camper"),[=](Batch& M){Van(M,O,0,0xf3e6cf,Coral,0,true);}});A.Add({TEXT("ambulance"),[=](Batch& M){Ambulance(M,O,0);}});A.Add({TEXT("bus"),[=](Batch& M){Fleet::Model(M,Fleet::EModel::Shuttle);},330});
    }
    else if(What==TEXT("works"))
    {
        A.Add({TEXT("box"),[=](Batch& M){Truck(M,O,0,Coral,White,0,8);},270});A.Add({TEXT("refuse"),[=](Batch& M){Truck(M,O,0,White,0x35b56a,1,24);},270});A.Add({TEXT("chiller"),[=](Batch& M){Truck(M,O,0,Teal,White,2,3);},270});A.Add({TEXT("fire"),[=](Batch& M){FireEngine(M,O,0,14);},300});
        A.Add({TEXT("forklift"),[=](Batch& M){Forklift(M,O,0,Yellow);}});A.Add({TEXT("tractor"),[=](Batch& M){Tractor(M,O,0,Azure);}});A.Add({TEXT("sweeper"),[=](Batch& M){Fleet::Model(M,Fleet::EModel::Sweeper);},290});A.Add({TEXT("fogger"),[=](Batch& M){Fleet::Model(M,Fleet::EModel::FogTruck);},270});
    }
    else if(What==TEXT("two")){A.Add({TEXT("scooter"),[=](Batch& M){Scooter(M,O,0,Coral);},140});A.Add({TEXT("courier"),[=](Batch& M){Scooter(M,O,0,Azure,Teal);},140});A.Add({TEXT("ebike"),[=](Batch& M){EBike(M,O,0,Teal);},140});A.Add({TEXT("ebike2"),[=](Batch& M){EBike(M,O,0,Coral);},140});}
    else if(What==TEXT("boats"))for(const auto& Q:{Fleet::EModel::Speedboat,Fleet::EModel::TrawlerRed,Fleet::EModel::JetSkiA,Fleet::EModel::Banana,Fleet::EModel::SailA})A.Add({TEXT("boat"),[=](Batch& M){M.Local(V(0,0,30));Fleet::Model(M,Q);},460});
    else if(What==TEXT("port"))
    {
        using namespace Craft;A.Add({TEXT("box"),[=](Batch& M){Box(M,O,0,Dye(1));},290});A.Add({TEXT("cold"),[=](Batch& M){Box(M,O,0,White,true);},290});A.Add({TEXT("stacker"),[=](Batch& M){ReachStacker(M,V(60,0,0),0,Dye(0));},420});A.Add({TEXT("lorry"),[=](Batch& M){TractorUnit(M,O,0,Teal,Dye(3));},420});
        A.Add({TEXT("stairs"),[=](Batch& M){StairTruck(M,V(-120,0,0),0,104);},330});A.Add({TEXT("tug"),[=](Batch& M){Tug(M,O,0);},220});A.Add({TEXT("bags"),[=](Batch& M){BagTrain(M,V(-120,0,0),0,2,5);},380});A.Add({TEXT("fuel"),[=](Batch& M){FuelTruck(M,O,0);},300});A.Add({TEXT("fire"),[=](Batch& M){FireTender(M,O,0);},300});A.Add({TEXT("golf"),[=](Batch& M){GolfCart(M,O,0,Teal);},200});A.Add({TEXT("digger"),[=](Batch& M){Excavator(M,O,0,24,.3,1,Yellow);},330});
    }
    else if(What==TEXT("planes"))for(int I=0;I<3;++I)A.Add({TEXT("plane"),[=](Batch& M){Craft::PlaneBody(M,I);Craft::PlaneDress(M,I,I);Craft::PlaneGear(M,I);if(!I)for(int J=0;J<2;++J){const FSpot Hub(M,Craft::PropAt(J));Craft::Propeller(M);}},1300});
    else if(What==TEXT("ships"))for(const auto& Q:{Fleet::EModel::Ferry,Fleet::EModel::CargoShip})A.Add({TEXT("ship"),[=](Batch& M){M.Local(V(0,0,60));Fleet::Model(M,Q);},1400});
    else if(What==TEXT("gear"))for(int I=0;I<int(Roads::EGear::Count);++I)A.Add({TEXT("gear"),[=](Batch& M){Roads::Model(M,Roads::EGear(I));},I==int(Roads::EGear::Shelter)?300.:210.});
    else if(What==TEXT("props"))
    {
        A.Add({TEXT("parasol"),[=](Batch& M){Parasol(M,O,76,182,Coral,White);},200});A.Add({TEXT("tableset"),[=](Batch& M){TableSet(M,O,15,White,Teal,3,3);},200});A.Add({TEXT("round"),[=](Batch& M){RoundTable(M,O,44,0xf7e6c8,4,3);for(int I=0;I<4;++I)PlasticStool(M,Rad(I*PI*.5,74),Coral);},220});A.Add({TEXT("lounger"),[=](Batch& M){Lounger(M,O,0,Teal);},180});A.Add({TEXT("bench"),[=](Batch& M){BenchSeat(M,O,0,Decking);},160});A.Add({TEXT("litter"),[=](Batch& M){LitterBin(M,O,0,Teal);},100});A.Add({TEXT("sort"),[=](Batch& M){SortBins(M,O,0,4);},220});A.Add({TEXT("aboard"),[=](Batch& M){ABoard(M,O,0,Coral,1);},100});
        A.Add({TEXT("vending"),[=](Batch& M){VendingMachine(M,O,0,Coral,3);},120});A.Add({TEXT("freezer"),[=](Batch& M){IceFreezer(M,O,0,Azure);},150});A.Add({TEXT("mailbox"),[=](Batch& M){Mailbox(M,O,0,Teal);},90});A.Add({TEXT("bollard"),[=](Batch& M){Bollard(M,O);},70});A.Add({TEXT("stool"),[=](Batch& M){BarStool(M,V(0,-50,0),Coral);HighTable(M,O,White);},160});A.Add({TEXT("planter"),[=](Batch& M){Planter(M,O,{120,34,32},0,White,Bloom,3);},120});A.Add({TEXT("pot"),[=](Batch& M){PotPlant(M,O,1.3,White,Palm,3);},110});A.Add({TEXT("queue"),[=](Batch& M){const V Q[3]={V(0,-60,0),V(0,0,0),V(0,60,0)};QueueRail(M,MakeArrayView(Q,3),Coral);},180});
        A.Add({TEXT("cat"),[=](Batch& M){Cat(M,O,0,0xe6a04c,false);Cat(M,V(0,60,0),0,0x565c62,true);},150});A.Add({TEXT("beanbag"),[=](Batch& M){BeanBag(M,O,0,Coral);},110});A.Add({TEXT("laundry"),[=](Batch& M){Laundry(M,V(0,-80,0),V(0,80,0),120,3);},220});A.Add({TEXT("board"),[=](Batch& M){SurfBoard(M,O,170,FRotator(-6,0,4),Coral,White);},110});A.Add({TEXT("grill"),[=](Batch& M){Grill(M,O,0,120,2);},170});A.Add({TEXT("camp"),[=](Batch& M){CampChair(M,O,0,Coral);},100});A.Add({TEXT("tent"),[=](Batch& M){DomeTent(M,O,0,90,Coral,Yellow);},240});A.Add({TEXT("charger"),[=](Batch& M){Charger(M,O,0,Teal);},100});
    }
    else if(What==TEXT("goods"))
    {
        A.Add({TEXT("crate"),[=](Batch& M){PlasticCrate(M,O,0,Azure,Coral,3);},90});A.Add({TEXT("carton"),[=](Batch& M){Carton(M,O,{44,40,34},8);},90});A.Add({TEXT("pallet"),[=](Batch& M){Pallet(M,O,0);},130});A.Add({TEXT("cartons"),[=](Batch& M){PalletStack(M,O,0,3,0,2);},130});A.Add({TEXT("sacks"),[=](Batch& M){PalletStack(M,O,0,3,1,2);},130});A.Add({TEXT("tins"),[=](Batch& M){PalletStack(M,O,0,3,2,2);},130});A.Add({TEXT("bale"),[=](Batch& M){HayBale(M,O,20);},100});A.Add({TEXT("hive"),[=](Batch& M){BeeHive(M,O,0,2,Yellow,Alu);},90});A.Add({TEXT("gas"),[=](Batch& M){GasBottle(M,O);},70});A.Add({TEXT("can"),[=](Batch& M){MilkCan(M,O);},70});A.Add({TEXT("bucket"),[=](Batch& M){Bucket(M,O,Teal);},70});
        A.Add({TEXT("vat"),[=](Batch& M){Vat(M,O,25,62);},100});A.Add({TEXT("feed"),[=](Batch& M){FeedBin(M,O,21,190,Coral);},150});A.Add({TEXT("planks"),[=](Batch& M){PlankStack(M,O,0,150,4,2);},180});A.Add({TEXT("bench"),[=](Batch& M){Workbench(M,O,0,2);},150});A.Add({TEXT("sewing"),[=](Batch& M){SewingTable(M,O,0,Coral);},140});A.Add({TEXT("dummy"),[=](Batch& M){Mannequin(M,O,0,Coral,0x5b7fae);},90});A.Add({TEXT("rail"),[=](Batch& M){ClothRail(M,O,0,120,2);},160});A.Add({TEXT("drone"),[=](Batch& M){Drone(M,V(0,0,50),0,0,White);},120});A.Add({TEXT("tank"),[=](Batch& M){LiveTank(M,O,0,{40,60,40},2,2);},110});A.Add({TEXT("plush"),[=](Batch& M){Plush(M,O,0,1,0xb07a4c);},80});A.Add({TEXT("fire"),[=](Batch& M){Sack(M,O,0,1,Azure);},80});
    }
    return A;
}
TWeakObjectPtr<UProceduralMeshComponent> Shelf0;
FAutoConsoleCommandWithWorldAndArgs GShelf(TEXT("Tide.Shelf"),TEXT("Tide.Shelf <cars|works|two|boats|ships|gear|props|goods> [x] [y] [yaw] [across]: shows models in rows."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World)
{
    for(TActorIterator<ACoastalScene> It(World);It;++It)for(TActorIterator<AIslandCaptain> P0(World);P0;++P0)
    {
        const auto Items=Row(A.Num()?A[0]:TEXT("cars"));const int Island=P0->Game.S.Local;const P Tile(A.Num()>1?FCString::Atod(*A[1]):4.,A.Num()>2?FCString::Atod(*A[2]):0.);const double Yaw=A.Num()>3?FCString::Atod(*A[3]):0,Across=A.Num()>4?FCString::Atod(*A[4]):1100;
        const V Mid=WorldAt(Island,Tile,62);Batch M;double Y=-Across*.5,X=0;const double Deep=A.Num()&&(A[0]==TEXT("ships")||A[0]==TEXT("planes"))?1100:A.Num()&&A[0]==TEXT("boats")?420:A.Num()&&(A[0]==TEXT("cars")||A[0]==TEXT("works")||A[0]==TEXT("port"))?330:240;
        // A stone platform, so that the meadow does not hide the feet.
        {double Rows0=1,Y0=-Across*.5;for(const auto& I:Items){if(Y0+I.Wide>Across*.5+1){Y0=-Across*.5;++Rows0;}Y0+=I.Wide;}M.Set(Mid);const FSkin Slab(M,ESurf::Concrete);Soft(M,V((Rows0-1)*Deep*.5,0,-30),{Rows0*Deep+40,Across+60,59},0xc9cdc8,FRotator::ZeroRotator,3);}
        for(const auto& I:Items)
        {
            if(Y+I.Wide>Across*.5+1){Y=-Across*.5;X+=Deep;}const int From=M.Pos.Num(),Face0=M.Ind.Num();M.Set(Mid+V(X,Y+I.Wide*.5,0),Yaw);M.Surf=ESurf::Paint;I.Draw(M);for(int Q=From,Said=0;Q<M.Pos.Num()&&Said<3;++Q)if(FMath::Abs(M.Pos[Q].X-Mid.X-X)>I.Wide*1.5||FMath::Abs(M.Pos[Q].Y-Mid.Y-Y-I.Wide*.5)>I.Wide*1.5||M.Pos[Q].Z-Mid.Z>640||M.Pos[Q].ContainsNaN()){++Said;UE_LOG(LogTideIsland,Warning,TEXT("Shelf %s: vertex %d strays to %s, colour %s, before it %s"),I.Name,Q-From,*(M.Pos[Q]-Mid-V(X,Y+I.Wide*.5,0)).ToString(),*M.Col[Q].ToHex(),Q>From?*(M.Pos[Q-1]-Mid-V(X,Y+I.Wide*.5,0)).ToString():TEXT(""));}
            {
                // Triangles that look away from their normals, told in the coordinates of the model.
                int Wrong=0;FString Where;for(int T=Face0;T+2<M.Ind.Num();T+=3){const int A0=M.Ind[T],B0=M.Ind[T+1],C0=M.Ind[T+2];if(int(M.UV[A0].X)==int(ESurf::Leaf))continue;const V Out=V::CrossProduct(M.Pos[C0]-M.Pos[A0],M.Pos[B0]-M.Pos[A0]);if(Out.Size()>.6&&V::DotProduct(Out.GetSafeNormal(),(M.Nrm[A0]+M.Nrm[B0]+M.Nrm[C0]).GetSafeNormal())<-.12){++Wrong;if(Where.Len()<150){const V Q=M.Frame.InverseTransformPosition((M.Pos[A0]+M.Pos[B0]+M.Pos[C0])/3.);Where+=FString::Printf(TEXT("(%d,%d,%d)"),int(Q.X),int(Q.Y),int(Q.Z));}}}
                if(Wrong)UE_LOG(LogTideIsland,Display,TEXT("Shelf %s %s: %d inside out %s"),A.Num()?*A[0]:TEXT(""),I.Name,Wrong,*Where);
            }
            M.Occlude(.62,Mid.Z,From);Y+=I.Wide;UE_LOG(LogTideIsland,Display,TEXT("Shelf %s %s: %d vertices, %d triangles"),A.Num()?*A[0]:TEXT(""),I.Name,M.Pos.Num()-From,(M.Ind.Num()-Face0)/3);
        }
        if(!Shelf0.IsValid())Shelf0=It->MakeLayer(TEXT("Shelf"));M.Bake(Shelf0.Get(),It->Base);
    }
}));
}
#endif
