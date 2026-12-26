#pragma once
#include "CoreMinimal.h"
#include "IslandCraft.h"
#include "IslandLines.generated.h"

class ACoastalScene;
class AIslandCaptain;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FTILand;
struct FTIPlace;
namespace Tide {struct FSim;}

// How the world comes and goes: aeroplanes and what fusses about them, freighters in the strait, the feeder at the cargo port, the
// cruise ship, a small tanker, the patrol boat, jets far above, the rocket. It reads the simulation and never writes it.
//   aeroplanes    Flights(): the wheels touch the ground at that minute. Stand, stay and departure are found here
//   overflights   PassingPlanes(): overhead at that minute
//   freighters    PassingShips(): abeam of the island at that minute
//   cruise ship   S.Aviation.Cruise == S.Day
//   rocket        EHappen::RocketUp
// Where everything is follows from the minute of the day, so it stops, hurries and jumps with the clock.
// Console, for reviews: Tide.Lines
namespace Tide::Clay::Lines
{
// Which end of the runway looks at the sea, how steep the way down has to be to clear the roofs, where the wheels touch.
struct FGlide {double Side=1,Slope=.17,Climb=.24,Inset=450;};
struct FWish {int Size=0,Country=0;double Land=0;};                // what the simulation wants to land, and when
// One aeroplane for a day. Land: wheels down. Leave: pushed back, 1.e6 if it stays the night. Minutes of the day. Hurry: 1 on a quiet day.
struct FVisit {int Stand=0,Size=0,Country=0;double Land=0,Leave=0,Hurry=1;FGlide Way;};
struct FPosture {V At=V::ZeroVector;double Yaw=0,Pitch=0,Roll=0,Gear=1,Pace=0;bool Seen=false,Pushed=false;}; // lot space of the airport. Pace: cm a minute
double Inbound(int Level,const FVisit& F);                         // minutes from the wheels down to the stand
double Outbound(int Level,const FVisit& F);                        // minutes from the stand into the air
double PushTime(const FVisit& F);
FPosture Where(int Level,const FVisit& F,double Minute);
void Timetable(int Level,const FGlide& G,TArrayView<const FWish> Wanted,TArray<FVisit>& Out);         // what is in Out already stays as it is
constexpr double Crossing=330,Overhead=62;                         // minutes a freighter is to be seen in the strait, and a jet above us
constexpr double Lane=-19500;                                     // the middle of the strait, world X
}

UCLASS()
class TIDEISLAND_API UIslandLines : public UObject
{
    GENERATED_BODY()
public:
    static UIslandLines* Start(ACoastalScene& Scene);
    void Clear();                                                  // new island or another game
    void Refresh(const Tide::FSim& Sim);                           // the town changed
    void Move(AIslandCaptain& Captain,double Dt,double Time);      // every frame, before the crowd is finished
    bool ShipUnder(FVector RayFrom,FVector RayWay,int* Which=nullptr,FVector* At=nullptr)const; // a freighter in the strait. Which: the how manyth of today
    void Tracks(TArray<FVector>& Lie,TArray<FVector>& Ways)const;  // see UIslandTraffic::Tracks
    // What makes a noise. Sound asks for the position while the thing is there.
    enum class ENoise : uint8 {TouchDown,TakeOff,Horn,Hoist,Rocket,Boom};
    struct FNoise {ENoise What;FVector At;int Serial;};
    TArray<FNoise> Noises;                                         // the latest ones, newest last, at most sixteen
    // Reviews
    int Routes=-1,Transit=-1,Cruise=0;double Blast=-1;bool Burst=false;

    UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TMap<FName,TObjectPtr<UInstancedStaticMeshComponent>> Rows;
private:
    struct FTrip {double Abeam=0;int No=0,Slot=-1;};                // one that passes, at the minute the simulation has for it
    struct FLot {int Id=0,Level=1;FTransform Root;};
    ACoastalScene* Scene()const;
    UStaticMesh* Shape(int Key,TFunctionRef<void(Tide::Clay::Batch&)> Draw,double Soft=.6,double GroundZ=-1.e5);
    UStaticMeshComponent* Part(FName Name,UStaticMesh* Mesh,bool Shadow=true);
    void Put(FName Name,UStaticMesh* Mesh,const FTransform& At,bool Shadow=true);
    void Hide(FName Name);
    void Prepare(const Tide::FSim& Sim);                           // builds what will be wanted soon, so that nothing stutters when it arrives
    UStaticMesh* ShipShape(Tide::Clay::Craft::EShip Kind);
    FVector2D Berthing(double E)const;
    FTransform Float(const FTransform& Frame,FVector2D At,FVector2D Way,double Phase,double Swell)const;   // a hull on the water
    void Wash(FName Name,const FTransform& At,double Long,double Wide,double Speed,double Time);
    void Still(FName Name);
    void Say(ENoise What,const FVector& At);
    void PlanDay(AIslandCaptain& Captain,double Time);
    int Slot(TArray<FTrip>& All,FTrip& One,int Most,double Half);
    void Fly(AIslandCaptain& Captain,double Time);
    void Apron(AIslandCaptain& Captain,int I,const Tide::Clay::Lines::FVisit& F,double Time);
    void Above(AIslandCaptain& Captain);
    void Strait(AIslandCaptain& Captain,double Time);
    void Feeder(AIslandCaptain& Captain,double Time);
    void Tanker(AIslandCaptain& Captain,double Time);
    void Liner(AIslandCaptain& Captain,double Time);
    void Guard(AIslandCaptain& Captain,double Time);
    void Launch(AIslandCaptain& Captain);
    void Boxes(FName Name,UStaticMeshComponent* Parent,const TArray<TPair<uint32,FTransform>>& All,uint32 Key);
    FLot Field,Port,Pier,Station,Pad,Power;
    Tide::Clay::Lines::FGlide Glide;
    TArray<Tide::Clay::Lines::FVisit> Flights;
    TArray<FTrip> Ships,Jets;
    TArray<FVector2D> Round;                                       // the way of the patrol boat, world cm
    TArray<double> RoundFar;
    TArray<FVector2D> Quays;                                       // cells in the water where somebody built, world cm
    FVector2D Mooring0=FVector2D::ZeroVector;bool Moored=false,Berthed=false;double Aground=0;   // Aground: cm the feeder has to stay off because the beach reaches past the quay
    TMap<FName,uint32> RowKeys;
    struct FPass {FName Name;int No=0;FTransform At;Tide::Clay::Craft::EShip Kind=Tide::Clay::Craft::EShip::Boxes;};
    TArray<FPass> Passing;
    double Clock=-1,Now=0,Was=0,Minutes=0,Since=0,Flow=0,Sea=0,Wild=1,Beat=0,Reach=8000,TankerAt=-1,TankerGo=0,Rise=-1,Puffed=0;
    FVector Eye=FVector::ZeroVector;
    double NextLook=0,Closed=-1,Waits[3]={0,0,0};int WaitDay=-1;     // Waits: minutes the feeder and the cruise ship stay longer, cm the patrol boat is behind, because of the canoe race
    bool Yields(FVector2D At,double Radius,double Ahead)const;
    uint32 ShipKey=0,JetKey=0,FieldKey=0,DayKey=0,GlideKey=0,RoundKey=0,CableKey=0;
    int Island=-1,Day=-1,LastEvent=-1,NoiseCount=0,PadDay=0,TankerDay=-1;
    bool Good=true,Flying=true,Calm=false,Jump=true;
};
