#pragma once
#include "CoreMinimal.h"
#include "IslandClay.h"
#include "IslandHarbour.h"
#include "IslandRiders.h"
#include "IslandTraffic.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
namespace Tide {struct FSim;struct FObstacle;}
struct FTILand;

// Everything that drives, floats or flies. It reads the simulation and never writes it:
//   ferry        VisitorBook.Boats, plus the trips that take day guests home. Who left the simulation waits on the landing stage
//   vans         S.Cargo inside the island, from the workshop to the warehouse
//   cargo ship   S.Cargo between islands
//   drone        S.Supply.Coming
//   shuttle      between bus stops, when there are two
//   police car   one for every station that is open, on patrol. Fire engine and ambulance only come out for Respond()
//   fog truck    S.Alarms.Sprayed, for as long as the mosquitoes are about
// On the road everybody keeps to the right, takes corners on a curve and stops for people. Console: Tide.Shore, Tide.Watch.
namespace Tide::Clay::Fleet
{
// Road vehicles stand on Z=0, boats float with the water at Z=0. All point at local -X.
enum class EModel : uint8 {VanTeal,VanYellow,Taxi,CarCoral,CarCream,CourierRed,CourierBlue,Shuttle,Sweeper,PoliceCar,FireTruck,MedicVan,FogTruck,LastOnRoad=FogTruck,
    Ferry,Party,Ramp,CargoShip,TrawlerRed,TrawlerBlue,Speedboat,Banana,JetSkiA,JetSkiB,SailA,SailB,Drone,Parcel,Count};
void Model(Batch& M,EModel Kind);
double Length(EModel Kind);
struct FRib {double X,Deck,Water,Rim,Keel;};                   // half widths at the deck edge and at the waterline, heights of rim and keel
void WorkBoat(Batch& M,C K,C Trim);                            // trawler, 374 long, bow at local -X, water at Z=0
void Hull(Batch& M,TArrayView<const FRib> R,C Low0,C Band,C High,double Line0,C DeckPaint,double Wall);   // bow first. Line0: where the band ends
void Beacon(Batch& M,V At,C K,double R=5);
TArrayView<const FRide> Seats(EModel Kind);                    // for whoever travels on it
}

UCLASS()
class TIDEISLAND_API UIslandTraffic : public UObject
{
    GENERATED_BODY()
public:
    static UIslandTraffic* Start(ACoastalScene& Scene);
    void Clear();                                                  // new island
    void Refresh(const Tide::FSim& Sim);                           // the town changed
    void Move(AIslandCaptain& Captain,double Dt,double Time);      // every frame
    void Vehicles(TArray<Tide::FObstacle>& Out)const;              // what is on the road now, in tiles
    // The opening film sails the ferry by hand. Run: cm to go until she is alongside, then T: game minutes since. Over: from here on she
    // is an ordinary call again, stays a while and leaves.
    struct FVoyage {bool On=false,Over=false;double Run=0,T=0;int Aboard=0;} Voyage;
    void Trail(FName Name,const FTransform& At,double Stern,double Wide,double Speed,double Time);   // the wake behind a boat, again every frame
    void Still(FName Name){Wakes.Remove(Name);}
    // Water that belongs to somebody, world cm, Z is how far one stays away. Lie: moorings. Ways: where ships of the harbour go.
    void Tracks(TArray<FVector>& Lie,TArray<FVector>& Ways)const;
    bool FerryDue(double From,double To)const;                     // is a ferry at the landing stage between these minutes of the day, as far as anybody knows now
    const FTransform* Hull(FName Name)const;                       // where a boat is, bow at local -X. Null: not here
    void Summon(int People,int Type);                              // for reviews: the ferry comes in twenty minutes, whatever the timetable says
    // Sends a car with blue lights from the nearest ready station of a kind (Police, FireHouse, Hospital or Clinic) to a lot. It stays there
    // for some seconds and drives home again. False when there is no station or no street between them. Only for the eye, the simulation does not wait.
    bool Respond(const Tide::FSim& Sim,int StationKind,FIntPoint Lot,double Seconds=14);
    int Responding(FIntPoint Lot)const;                            // 0 nobody, 1 on the way, 2 there
    bool Responder(FIntPoint Lot,FTransform& Body)const;           // where the car stands that is there, front at local -X
    void Dismiss(FIntPoint Lot,double Seconds=4);                  // the work is done, it drives home soon
    UStaticMesh* Model(Tide::Clay::Fleet::EModel Kind){return Shape(Kind);}   // for whoever wants to park one somewhere else
    void Each(Tide::Clay::Fleet::EModel Kind,TFunctionRef<void(const FTransform&,double)> Do)const;   // everybody of a kind on the road now, and how fast
    UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flashes;  // blue light that turns above whoever is on duty, two pieces each
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bodies;   // road vehicles, one each
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beams;    // their headlights on the asphalt
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMeshComponent>> Afloat;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Foam;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glare;
private:
    struct FCar
    {
        Tide::Clay::Fleet::EModel Kind=Tide::Clay::Fleet::EModel::Taxi;
        TArray<FVector2D> Way;TArray<double> Far,Top;              // lane in world cm, distance along it, speed allowed there
        TArray<FIntPoint> Cells;                                   // street tiles the lane runs over
        TArray<int> Turns;                                         // headings still to come
        FIntPoint Tile=FIntPoint::ZeroValue,Goal=FIntPoint::ZeroValue;int Heading=0;bool Halfway=false; // where the lane ends
        double At=0,Speed=0,Wait=0,Blocked=0,Bold=0,Stuck=0,Grown=0,Lean=0,Yaw=0;
        FVector2D Pos=FVector2D::ZeroVector;
        int Duty=0;double Stay=0;FIntPoint Yard=FIntPoint::ZeroValue,Lot=FIntPoint::ZeroValue; // 1 on the way to Lot, 2 there, 3 on the way back to Yard
        uint32 Load=0;FIntPoint Drop=FIntPoint::ZeroValue;int Step=0,Id=0;
        bool Leaving=false;
    };
    struct FWake {TArray<FVector2D> Trail;FVector2D Head=FVector2D::ZeroVector;bool Goes=false;TArray<double> Born;double Wide=60,Grow=40,Power=1,Life=5;};
    struct FCall {double Dock=0;int Key=0,People=0,Type=-1,Boarded=0;bool Home=false,Bare=false;};    // alongside from Dock on. Home: takes day guests away. Bare: nobody aboard but the crew
    struct FPax {int Type=0,Seed=0,Member=0,Slot=0;double Since=0,Board=-1;bool Bag=false;}; // left the simulation, waits for the ferry
    struct FAfloat {FTransform At;double Speed=0;};
    struct FFreight {uint32 Key=0;int Stage=0;double Phase=0;};     // cargo ship. Stage 1: comes in and unloads, 2: leaves. Phase: minutes since she tied up or cast off
    struct FSky {uint32 Key=0;FVector At=FVector::ZeroVector,From=FVector::ZeroVector;double Yaw=0,Go=0;int Slot=0;bool Seen=false;}; // a drone
    ACoastalScene* Scene()const;
    UStaticMesh* Shape(Tide::Clay::Fleet::EModel Kind);
    UStaticMeshComponent* Piece(bool Shadow);
    UStaticMeshComponent* Boat(FName Name,Tide::Clay::Fleet::EModel Kind);
    bool Extend(FCar& Car)const;
    bool Route(FCar& Car,FIntPoint Goal)const;
    bool Place(FCar& Car,FRandomStream& Dice,FVector2D Away)const;
    void Dress(int I);                                             // gives car I its body and lights
    void Flash(double Time);
    FVector2D On(const FCar& Car,double At)const;
    FIntPoint Kerb(const FIntPoint& Lot)const;                     // straight street tile beside a lot
    void Errand(FCar& Car,const Tide::FSim& Sim);
    void Drive(AIslandCaptain& Captain,double Dt);
    void Sail(AIslandCaptain& Captain,double Dt,double Time);
    void Ferry(AIslandCaptain& Captain,double Dt,double Time);
    void Relay(AIslandCaptain& Captain,double Time);               // National Day: more ferries between those of the timetable
    void Passengers(AIslandCaptain& Captain,FCall* Call,const FAfloat& Ship,double Time);
    void Crew(Tide::Clay::Fleet::EModel Kind,int Slot,const FTransform& At,double Time);
    FAfloat Float(FName Name,Tide::Clay::Fleet::EModel Kind,const FTransform& Frame,FVector2D At,FVector2D Way,double Heel,double Phase,double Swell);
    void Hide(FName Name);
    void PlanWater(const FTILand& Land);                           // finds the jet skis a bay where they are in nobody's way, and fishing boats and yacht a course around what stands in the sea
    double Swing[3]={0,0,0};bool Ashore[3]={false,false,false};    // how far their course moved along the shore. Ashore: there is none
    bool Close(const FVector& At,double More=0)const;              // near enough to the camera for people to be worth drawing
    void Fly(AIslandCaptain& Captain,double Time);
    void DrawFoam(double Time);
    TArray<FCar> Cars;
    TArray<Tide::Clay::Fleet::EModel> Wanted;
    TArray<FIntPoint> Lanes,Shops,Homes,Depots,Halts;              // straight tiles, and those beside certain lots
    TMap<FName,FWake> Wakes;
    TArray<FCall> Calls;
    TArray<FPax> Pax;
    TMap<int,FPax> Homeward;                                       // guests on their way to the boat
    TSet<uint32> Claimed;
    TArray<FSky> Sky;
    FFreight Freight;
    TBitArray<> Open;                                              // street tiles that are finished
    FTransform Lagoon;                                             // where the jet skis are
    FVector Eye=FVector::ZeroVector;
    double Clock=-1,Flow=0,Since=0,Now=0,Beat=0,Minutes=0,FerryAt=-1.e4,SpawnIn=0,FoamIn=0,Reach=8000,Sea=0,Wild=1;
    uint32 StreetKey=0;
    int Island=-1,Day=-1,Seed=1,Cast=0;
    bool Started=false,Fun=false;
};
