#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IslandData.generated.h"

// Persistent domain records, no actor pointers. Grid positions use ~5 m squares.
namespace Tide
{
constexpr double Unit = 500.;
constexpr int DayStart = 6*60;
constexpr int Dusk = 22*60;
constexpr int TripMinutes = 30;
constexpr int Islands = 3;
constexpr int SeasonDays = 14;
constexpr int Version = 6;
enum Item : int32 {
    Grain, Carrot, Tomato, Cotton, Pumpkin, Melon, Fish, Crab, Shell, Timber, Rock, Berry, Milk, Egg,
    Flour, Bread, Juice, Cheese, Cloth, Chair, Stew, Pie, Sandwich, Preserve, Pearl, Honey,
    GrainSeed, CarrotSeed, TomatoSeed, CottonSeed, PumpkinSeed, MelonSeed, Bait, CountItems
};
enum Kind : int32 {
    Road, Garden, Home, Apt, Market, Warehouse, Park, School, Clinic, Well, Recycle, Wind, Stop, Grove, Fence,
    Field, Farm, Coop, Ranch, Orchard, Hive, Fishery, Mill, Bakery, Creamery, JuiceBar, Loom, Workshop, Kitchen, Cannery,
    Inn, Cafe, Pier, Museum, Beach, Camp, Beacon, Station, Hall, Fountain, Lamp, Greenhouse, CountKinds
};
enum NodeType : int32 {Tree, Boulder, Fruit, Pool, TidePool, Vista, Litter, Wildflower};
enum Weather : int32 {Sunny, Cloudy, Showers, Heat, Gale};
enum Ledger : int32 {Sales, Lease, Guests, Export, Grants, DebtIn, Costs, Payroll, Upkeep, Interest, Construction, Freight, DebtOut, Events, CountLedger};
enum Task : int32 {Off, Commute, Working, Shopping, Leisure, Recover, Builder, Studying, Retired, Merchant, Visiting};
enum Policy : int32 {Normal, Green, Tourist, Trade};
enum Theme : int32 {Coastal, Nordic, Tea, Port, Provence, CountStyles};
enum Zone : int32 {Unzoned, Residential, Agriculture, District, Resort};
struct Good { const TCHAR* Label; int Price; uint32 Shade; const TCHAR* Usage; };
struct Blueprint { const TCHAR* Label; int Cost, Upkeep, Jobs, Hours, Group; uint32 Tint; const TCHAR* Info; };
struct Formula { int Kind, A, NA, B, NB, Out, Qty; };
struct Story { const TCHAR* Name; const TCHAR* Letter; const TCHAR* Goal; int Reward; };
struct Dilemma {const TCHAR* Title; const TCHAR* Letter; const TCHAR* Option1; const TCHAR* Option2; int Cost; };
extern const Good Goods[CountItems];
extern const Blueprint Plans[CountKinds];
extern const Formula Recipes[];
extern const int RecipeCount;
extern const Story Chapters[];
extern const int StoryCount;
extern const Dilemma EventsList[];
extern const int EventCount;
extern const TCHAR* Names[];
extern const TCHAR* Isle[Islands];
extern const TCHAR* Styles[CountStyles];
extern const TCHAR* Sky[5];
extern const TCHAR* Season[4];
extern const TCHAR* Jobs[12];
extern const TCHAR* Accounts[CountLedger];
extern const TCHAR* Zones[5];
extern const TCHAR* Traits[];
extern const TCHAR* IslandIntro[Islands];
extern const TCHAR* ResidentLines[];
extern const int GrowHours[6];
extern const int Yields[6];
extern const int FavoredSeason[6];
extern const FIntPoint Cardinal[4];
inline FIntPoint Cell(FVector2D P){return {static_cast<int32>(FMath::RoundToInt(P.X)),static_cast<int32>(FMath::RoundToInt(P.Y))};}
inline FVector2D Pt(FIntPoint P){return FVector2D(P.X,P.Y);}
inline int Range(FIntPoint A,FIntPoint B){return FMath::Abs(A.X-B.X)+FMath::Abs(A.Y-B.Y);}
inline bool IsRoad(int K){return K==Road||K==Stop||K==Lamp;}
inline bool IsHome(int K){return K==Home||K==Apt;}
inline bool OpenTile(int K){return IsRoad(K)||K==Garden||K==Park||K==Field||K==Beach||K==Pier||K==Camp||K==Fountain;}
double Coast(int Island, FVector2D P);
double Ground(int Island, FVector2D P);
FVector WorldAt(int Island, FVector2D P,double H=0);

FString DateText(int Days);
FString Cash(int Money);
FString FormulaText(int Index);
}

USTRUCT()
struct FTIPlace
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Kind=0;
    UPROPERTY() FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY() int32 Turn=0;
    UPROPERTY() int32 Style=0;
    UPROPERTY() int32 Level=1;
    UPROPERTY() int32 Hours=0;
    UPROPERTY() int32 Jobs=0;
    UPROPERTY() int32 TargetJobs=9;
    UPROPERTY() int32 Output=0;
    UPROPERTY() int32 Delivered=0;
    UPROPERTY() int32 Customer=0;
    UPROPERTY() int32 Crop=-1;
    UPROPERTY() int32 Growth=0;
    UPROPERTY() int32 WaterDay=-1;
    UPROPERTY() int32 Owner=0;
    UPROPERTY() int32 BuyDay=0;
    UPROPERTY() int32 PricePaid=0;
    UPROPERTY() int32 Route=0;
    UPROPERTY() int32 Priority=1;
    UPROPERTY() bool Protected=false;
    UPROPERTY() bool Online=true;
    UPROPERTY() bool Upgrade=false;
    UPROPERTY() FString Status;
    bool Ready() const {return Hours==0 && Online;}
    int Capacity() const;
    int JobSlots() const;
    int CostPerDay() const;
    bool Ripe() const;
};
USTRUCT()
struct FTINode
{
    GENERATED_BODY()
    UPROPERTY() int32 Kind=0;
    UPROPERTY() FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY() int32 RestUntil=0;
    UPROPERTY() int32 Variant=0;
    UPROPERTY() int32 Visits=0;
    UPROPERTY() bool Found=false;
};
USTRUCT()
struct FTIPerson
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() FString Name;
    UPROPERTY() int32 Home=0;
    UPROPERTY() int32 Work=0;
    UPROPERTY() int32 Mode=0;
    UPROPERTY() int32 Age=22;
    UPROPERTY() int32 Skill=1;
    UPROPERTY() int32 Wish=0;
    UPROPERTY() int32 Trait=0;
    UPROPERTY() int32 Color=0;
    UPROPERTY() int32 Wage=0;
    UPROPERTY() int32 Balance=100;
    UPROPERTY() int32 Mood=74;
    UPROPERTY() int32 Hunger=90;
    UPROPERTY() int32 Affinity=0;
    UPROPERTY() int32 TalkDay=-1;
    UPROPERTY() int32 GiftDay=-1;
    UPROPERTY() int32 Partner=0;
    UPROPERTY() int32 Parent=0;
    UPROPERTY() int32 FriendId=0;
    UPROPERTY() int32 Relationship=0;
    UPROPERTY() int32 Born=0;
    UPROPERTY() int32 Unhappy=0;
    UPROPERTY() int32 Travel=0;
    UPROPERTY() int32 Shifts=0;
    UPROPERTY() int32 Business=0;
    UPROPERTY() int32 StoryArc=-1;
    UPROPERTY() int32 StoryStage=0;
    UPROPERTY() int32 ActiveStoryId=0;
    UPROPERTY() bool Owner=false;
    UPROPERTY() FVector2D Position=FVector2D::ZeroVector;
    UPROPERTY() int32 Destination=0;
    UPROPERTY() TArray<FIntPoint> Path;
    UPROPERTY() FString Thought;
    bool Adult() const {return Age>=18 && Age<67;}
};
USTRUCT()
struct FTIZoning
{
    GENERATED_BODY()
    UPROPERTY() FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY() int32 Kind=0;
    UPROPERTY() int32 Style=0;
};
USTRUCT()
struct FTIOrder
{
    GENERATED_BODY()
    UPROPERTY() int32 Good=0;
    UPROPERTY() int32 Qty=0;
    UPROPERTY() int32 Due=0;
    UPROPERTY() int32 Pay=0;
    UPROPERTY() FString Who;
};
USTRUCT()
struct FTICargo
{
    GENERATED_BODY()
    UPROPERTY() int32 From=0;
    UPROPERTY() int32 To=0;
    UPROPERTY() int32 Item=0;
    UPROPERTY() int32 Qty=0;
    UPROPERTY() int32 Tick=0;
    UPROPERTY() int32 MaxTicks=0;
    UPROPERTY() int32 Depot=0;
    UPROPERTY() TArray<FIntPoint> Path;
};
UENUM()
enum class ETICommissionKind : uint8
{
    OperatingProfit,
    Ecology,
    SeaLogistics,
    FactoryDelivery,
    SeasonalHarvest,
    Hospitality,
    Friendships,
    Community,
    Count UMETA(Hidden)
};
USTRUCT()
struct FTICommission
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() ETICommissionKind Kind=ETICommissionKind::OperatingProfit;
    UPROPERTY() int32 Island=-1;
    UPROPERTY() int32 Item=-1;
    UPROPERTY() int32 StartDay=1;
    UPROPERTY() int32 DueDay=7;
    UPROPERTY() int32 Target=1;
    UPROPERTY() int32 Progress=0;
    UPROPERTY() int32 Threshold=0;
    UPROPERTY() int32 Reward=150;
    UPROPERTY() int32 Fame=2;
    UPROPERTY() int32 ClaimedDay=0;
    UPROPERTY() int32 LastDay=0;
};
USTRUCT()
struct FTILand
{
    GENERATED_BODY()
    UPROPERTY() bool Owned=false;
    UPROPERTY() int32 Id=0;
    UPROPERTY() FIntPoint Dock=FIntPoint::ZeroValue;
    UPROPERTY() TArray<FTIPlace> Places;
    UPROPERTY() TArray<FTIZoning> Zones;
    UPROPERTY() TArray<FTIPerson> People;
    UPROPERTY() TArray<FTINode> Nodes;
    UPROPERTY() TArray<int32> Stocks;
    UPROPERTY() TArray<int32> Pressure;
    UPROPERTY() TArray<int32> Prices;
    UPROPERTY() TArray<int32> Reserve;
    UPROPERTY() int32 Waste=4;
    UPROPERTY() int32 Clean=92;
    UPROPERTY() int32 Visitors=0;
    UPROPERTY() int32 VisitorLimit=20;
    UPROPERTY() int32 Policy=0;
    UPROPERTY() int32 Promotion=0;
    UPROPERTY() int32 Thirst=0;
    UPROPERTY() int32 Capacity=0;
    UPROPERTY() int32 Used=0;
    UPROPERTY() int32 Power=0;
    UPROPERTY() int32 Demand=0;
    UPROPERTY() int32 Booking=0;
    UPROPERTY() int32 FoodSold=0;
    UPROPERTY() int32 LastProduced=0;
    UPROPERTY() int32 LandTax=8;
    UPROPERTY() int32 Salary=18;
    UPROPERTY() int32 ShipItem=0;
    UPROPERTY() int32 ShipTo=-1;
    UPROPERTY() int32 ShipBatch=0;
    UPROPERTY() int32 LostDays=0;
    UPROPERTY() int32 NextMigrant=0;
    UPROPERTY() int32 Angling=0;
    UPROPERTY() int32 Peak=0;
    UPROPERTY() int32 AutoSell=-1;
    FTIPlace* At(FIntPoint P);
    const FTIPlace* At(FIntPoint P) const;
    FTIPlace* ById(int N);
    const FTIPlace* ById(int N) const;
    FTIPerson* Person(int N);
    const FTIPerson* Person(int N) const;
    FTINode* Node(FIntPoint P);
    const FTINode* Node(FIntPoint P) const;
    int Total(int K) const;
    int Built(int K) const;
    int Housing() const;
    int Jobs() const;
    int Happy() const;
    int StockTotal() const;
    int StockCap() const;
    int AveragePrice(FIntPoint P) const;
    int Value(FIntPoint P) const;
    int Nearest(int Kind,FIntPoint P) const;
    int Occupants(int House) const;
    int FamilyReservations(int House=0) const;
    int ImmigrantVacancy() const;
    int Zone(FIntPoint P) const;
};
USTRUCT()
struct FTIDay
{
    GENERATED_BODY()
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Open=0;
    UPROPERTY() int32 Close=0;
    UPROPERTY() TArray<int32> Flow;
    UPROPERTY() int32 Tourists=0;
    UPROPERTY() int32 Reputation=0;
    UPROPERTY() int32 Population=0;
    int Net() const;
    int OperatingNet() const;
};
USTRUCT()
struct FTISession
{
    GENERATED_BODY()
    UPROPERTY() int32 Version=Tide::Version;
    UPROPERTY() int32 Seed=173;
    UPROPERTY() int32 Next=1;
    UPROPERTY() int32 Local=0;
    UPROPERTY() int32 Day=1;
    UPROPERTY() int32 Minute=420;
    UPROPERTY() int32 Weather=0;
    UPROPERTY() int32 Wallet=1800;
    UPROPERTY() int32 Debt=0;
    UPROPERTY() int32 Grace=0;
    UPROPERTY() int32 Negative=0;
    UPROPERTY() int32 Insolvent=0;
    UPROPERTY() int32 Energy=100;
    UPROPERTY() int32 Fame=8;
    UPROPERTY() int32 Level=1;
    UPROPERTY() int32 XP=0;
    UPROPERTY() int32 Chapter=0;
    UPROPERTY() int32 Event=-1;
    UPROPERTY() int32 Completed=0;
    UPROPERTY() int32 TotalFish=0;
    UPROPERTY() int32 TotalHarvest=0;
    UPROPERTY() int32 TotalGather=0;
    UPROPERTY() int32 TotalSold=0;
    UPROPERTY() int32 TotalBuilt=0;
    UPROPERTY() int32 TotalVisitors=0;
    UPROPERTY() int32 TotalBaked=0;
    UPROPERTY() int32 TotalShipped=0;
    UPROPERTY() int32 TotalMeals=0;
    UPROPERTY() int32 TotalFriends=0;
    UPROPERTY() int32 TotalClean=0;
    UPROPERTY() int32 TotalRoad=0;
    UPROPERTY() int32 TotalTalk=0;
    UPROPERTY() int32 TotalTrees=0;
    UPROPERTY() int32 TotalPlanted=0;
    UPROPERTY() int32 TotalBatches=0;
    UPROPERTY() int32 TotalUpgrades=0;
    UPROPERTY() int32 TotalGuests=0;
    UPROPERTY() int32 Resilience=0;
    UPROPERTY() int32 Rod=0;
    UPROPERTY() int32 Hoe=0;
    UPROPERTY() int32 Boots=0;
    UPROPERTY() int32 Lot=0;
    UPROPERTY() int32 Equipment=0;
    UPROPERTY() int32 Restructure=0;
    UPROPERTY() int32 Machine=0;
    UPROPERTY() int32 LastEvent=0;
    UPROPERTY() int32 Difficulty=1;
    UPROPERTY() int32 Background=0;
    UPROPERTY() int32 Color=0;
    UPROPERTY() int32 Hair=0;
    UPROPERTY() int32 Hat=0;
    UPROPERTY() int32 SelectedSeed=0;
    UPROPERTY() int32 NextName=0;
    UPROPERTY() int32 Venture=0;
    UPROPERTY() int32 LastBonus=0;
    UPROPERTY() int32 WeatherSeed=0;
    UPROPERTY() int32 Credit=0;
    UPROPERTY() int32 CommissionCycle=0;
    UPROPERTY() int32 CommissionRefreshDay=0;
    UPROPERTY() int32 TotalCommissions=0;
    UPROPERTY() double Camera=26.;
    UPROPERTY() double Zoom=5350.;
    UPROPERTY() FVector2D Player=FVector2D(0.,0.);
    UPROPERTY() TArray<int32> Pack;
    UPROPERTY() TArray<int32> Discoveries;
    UPROPERTY() TArray<int32> Medals;
    UPROPERTY() TArray<int32> Outcome;
    UPROPERTY() TArray<FTILand> Lands;
    UPROPERTY() TArray<FTICargo> Cargo;
    UPROPERTY() TArray<FTIOrder> Orders;
    UPROPERTY() TArray<FTICommission> Commissions;
    UPROPERTY() TArray<FTIDay> History;
    UPROPERTY() TArray<FString> Letters;
    UPROPERTY() TArray<FString> Chronicle;
    UPROPERTY() FTIDay Today;
    int Season() const {return ((Day-1)/Tide::SeasonDays)%4;}
    int Year() const {return (Day-1)/(Tide::SeasonDays*4)+1;}
    int Population() const;
    int Owned() const;
    int Vigour() const {return 100 + 5 * (Level-1);}
    int StockMax() const {return 60+30*Lot;}
    int BagSize() const;
};
UCLASS()
class TIDEISLAND_API UIslandSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FTISession State;
    UPROPERTY() FString Stamp;
};



