#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IslandFishing.h"
#include "IslandGuide.h"
#include "IslandPhoto.h"
#include "IslandStorm.h"
#include "IslandMuseum.h"
#include "IslandFestival.h"
#include "IslandTown.h"
#include "IslandVisitors.h"
#include "IslandPerks.h"
#include "IslandHappenings.h"
#include "IslandGroup.h"
#include "IslandPets.h"
#include "IslandRegulars.h"
#include "IslandShops.h"
#include "IslandCompany.h"
#include "IslandNation.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"
#include "IslandServices.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandAviation.h"
#include "IslandPolitics.h"
#include "IslandAbroad.h"
#include "IslandAlarms.h"
#include "IslandPress.h"
#include "IslandAffairs.h"
#include "IslandTeam.h"
#include "IslandStamps.h"
#include "IslandWorld.h"
#include "IslandSea.h"
#include "IslandSupply.h"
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
constexpr int Version = 11;
constexpr int CommunityProjectCount = 6;
enum Item : int32 {
    Grain, Carrot, Tomato, Cotton, Pumpkin, Melon, Fish, Crab, Shell, Timber, Rock, Berry, Milk, Egg,
    Flour, Bread, Juice, Cheese, Cloth, Chair, Stew, Pie, Sandwich, Preserve, Pearl, Honey,
    GrainSeed, CarrotSeed, TomatoSeed, CottonSeed, PumpkinSeed, MelonSeed, Bait,
    Coconuts, CoconutOil, Cane, Sugar, Vanilla, CannedFish, BottledWater, Ore, Cement, Fuel, SteelSheet, MachineParts, Medicine, CountItems
};
inline bool Storable(int I){return (I>=0&&I<GrainSeed&&I!=Bread&&I!=Juice&&I!=Stew&&I!=Pie&&I!=Sandwich)||(I>Bait&&I<CountItems);} // lies in a warehouse. Dishes are made where they are sold
enum Kind : int32 {
    Road, Garden, Home, Apt, Market, Warehouse, Park, School, Clinic, Well, Recycle, Wind, Stop, Grove, Fence,
    Field, Farm, Coop, Ranch, Orchard, Hive, Fishery, Mill, Bakery, Creamery, JuiceBar, Loom, Workshop, Kitchen, Cannery,
    Inn, Cafe, Pier, Museum, Beach, Camp, Beacon, Station, Hall, Fountain, Lamp, Greenhouse,
    Solar, ParcelStation, EbikeDock, Barbecue, SurfShop, Hotel, Toilet, Vending, PhotoSign, Duck, Cinema, Court, Mast, Ferris, GiftShop,
    HighRise, Social, Villa, Bazaar, Mall, BankHouse, GasStation, Offices, Overwater, DiveShop, Casino,
    CoconutGrove, VanillaFarm, PearlFarm, CaneField, SugarMill, OilMill, FishCannery, Bottler, Shipyard, CementWorks, Phosphate, BoxYard,
    College, Hospital, Police, FireHouse, PostOffice, TvStation, Stadium, NationalMuseum, Assembly, Capitol, CentralBank, Embassy, Patrol,
    CargoPort, CruisePier, Airport, ControlTower, Diesel, Desal, Sewage, CableStation, SeaWall, Mangrove, Landfill, Statue, FlagPole, LaunchPad, DataCentre, CountKinds
};
// Where a building may stand. Shore: dry, close to the water. Quay: its front on land, its back in the water. Any: the sea is filled up for it.
enum ESite : int32 {OnLand, OnShore, OnQuay, OnWater, OnAny};
enum NodeType : int32 {Tree, Boulder, Fruit, Pool, TidePool, Vista, Litter, Wildflower};
enum Weather : int32 {Sunny, Cloudy, Showers, Heat, Gale};
enum Ledger : int32 {Sales, Lease, Guests, Export, Grants, DebtIn, Costs, Payroll, Upkeep, Interest, Construction, Freight, DebtOut, Events, Royalty, Online, Taxes, PublicSpend, Transit, Aid, Swapped, Purchases, CountLedger};
enum Task : int32 {Off, Commute, Working, Shopping, Leisure, Recover, Builder, Studying, Retired, Merchant, Visiting};
enum Policy : int32 {Normal, Green, Tourist, Trade};
enum Theme : int32 {Coastal, Nordic, Tea, Port, Provence, CountStyles};
enum Zone : int32 {Unzoned, Residential, Agriculture, District, Resort};
struct Good { const TCHAR* Label; int Price; uint32 Shade; const TCHAR* Usage; };
struct Blueprint { const TCHAR* Label; int Cost, Upkeep, Jobs, Hours, Group; uint32 Tint; const TCHAR* Info;
    int Wide=1,Deep=1;    // cells along the front and away from it, before turning
    int Site=OnLand;      // ESite
    int Learn=0; };       // what half of the people working there must have learned: 0 nothing, 1 school, 2 college
struct Formula { int Kind, A, NA, B, NB, Out, Qty; };
struct Story { const TCHAR* Name; const TCHAR* Letter; int Reward; }; // Letter: what 老范 has to say about it
extern const Good Goods[CountItems];
bool Fetched(int Item);
extern const Blueprint Plans[CountKinds];
extern const Formula Recipes[];
extern const int RecipeCount;
extern const Story Chapters[];
extern const int StoryCount;
constexpr int OpeningCount=99; // the joint projects of the resort stay closed
extern const TCHAR* Names[];
constexpr int NameCount=40;
constexpr int StoreRoom=200; // crates in a warehouse
extern const TCHAR* MenNames[NameCount];
extern const TCHAR* WomenNames[NameCount];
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
inline bool IsHome(int K){return K==Home||K==Apt||K==HighRise||K==Social||K==Villa;}
inline bool Large(int K){return K>=0&&K<CountKinds&&Plans[K].Wide*Plans[K].Deep>1;}
using FCells=TArray<FIntPoint,TInlineAllocator<32>>;
FIntPoint QuarterTurn(FIntPoint P,int Turn);
void CellsOf(int Kind,FIntPoint At,int Turn,FCells& Out);        // At is the middle of the front row, which comes first
FVector2D MiddleOf(int Kind,FIntPoint At,int Turn);              // of the whole lot, in cells
FVector2D HalfOf(int Kind);                                      // from the middle to its edges in cells before turning: X away from the front, Y along it
// What people did to the ground: sea filled up, lots levelled, decks above the water. The simulation lays it out anew whenever a town changes.
// Coast() and Ground() know about it, so whoever asks for the shore or the height of the land sees it too.
enum class EWork : uint8 {Fill,Level,Deck};
struct FEarthwork {FVector2D Lo,Hi;EWork What=EWork::Fill;double High=0;}; // in cells
void ShapeLand(int Island,TArray<FEarthwork> Works);             // does nothing when they are the same as before
uint32 LandStamp(int Island);                                    // another number whenever the shape changed
double WalkHeight(int Island,FVector2D P);                       // the ground, or the deck above it
constexpr double DeckZ=64;                                       // where people walk above the water: decks, quays, bungalows
inline bool OpenTile(int K){return IsRoad(K)||K==Garden||K==Park||K==Field||K==Beach||K==Pier||K==Fountain||K==Court;}
double Coast(int Island, FVector2D P);
double Ground(int Island, FVector2D P);
FVector WorldAt(int Island, FVector2D P,double H=0);

FString DateText(int Days);
FString Cash(int Money);
FString Yuan(int Money); // what the player reads. One unit of account is ten yuan.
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
    UPROPERTY() bool Repair=false;  // Hours are repairs, nothing gets better by them
    UPROPERTY() int32 Combo=0; // bit per Tide::ECombo it is part of
    UPROPERTY() int32 Pay=0;    // what a private place offers an unskilled hand a day, single units
    UPROPERTY() int32 Budget=1; // 0 low, 1 middle, 2 high: wages, service and upkeep
    UPROPERTY() int32 Height=0; // of the levelled ground under a large lot, cm
    UPROPERTY() TArray<FIntPoint> Wet; // cells of a large lot that were sea
    UPROPERTY() bool Soaked=false;       // the tide stands in it today
    UPROPERTY() int32 Experts=0; // people from abroad who fill what nobody here has learned
    bool Private() const {return Owner!=0;} // a resident, or -1 for a company
    UPROPERTY() FString Status;
    mutable int32 ShopSlot=-1; // where its shop record was last found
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
    UPROPERTY() int32 Face=-1;       // portrait number of somebody who was a regular guest before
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
    // Work, see IslandStaff.h
    UPROPERTY() int32 Talent=-1;    // Tide::Talents, -1 = as it always was for this person
    UPROPERTY() int32 Post=0;       // the place they were put in for good, 0 = wherever hands are missing
    UPROPERTY() int32 Raise=0;      // tens of yuan a day on top of the usual
    UPROPERTY() int32 Streak=0;     // days worked in a row
    UPROPERTY() int32 AwayFor=0;    // ELeave, from the first to the last day below
    UPROPERTY() int32 AwayFrom=0;
    UPROPERTY() int32 AwayTo=0;
    UPROPERTY() int32 Notice=0;     // the day they said they want to go
    UPROPERTY() int32 Listened=0;   // the day of the last heart-to-heart
    UPROPERTY() bool Resting=false; // has a job and is off today
    UPROPERTY() int32 Learning=0;   // 0 none, 1 school, 2 college
    UPROPERTY() int32 Studied=0;    // days towards the next of them
    UPROPERTY() int32 Sick=0;       // days until well again
    uint32 TravelKey=0;             // what Travel was worked out for, not saved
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
    UPROPERTY() int32 Want=-1;      // the one building this lot is let for, -1 = whatever pays
    UPROPERTY() int32 Turn=0;
    UPROPERTY() int32 Days=0;       // how long an investor would wait for the money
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
struct FTICommunityProject
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Stage=0;
    UPROPERTY() bool Funded=false;
    UPROPERTY() int32 HoursRemaining=0;
    UPROPERTY() int32 QualifiedDays=0;
    UPROPERTY() int32 UseToday=0;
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
    UPROPERTY() int32 VisitorLimit=400;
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
    UPROPERTY() int32 RestDays=1;   // days off a week for everybody
    UPROPERTY() int32 ShipItem=0;
    UPROPERTY() int32 ShipTo=-1;
    UPROPERTY() int32 ShipBatch=0;
    UPROPERTY() int32 LostDays=0;
    UPROPERTY() int32 NextMigrant=0;
    UPROPERTY() int32 Angling=0;
    UPROPERTY() int32 Peak=0;
    UPROPERTY() int32 AutoSell=-1;
    UPROPERTY() TArray<int32> Steps;   // guests who walked over each cell today, by FMap::Id
    UPROPERTY() TArray<int32> Traffic; // ten times the usual number per day
    UPROPERTY() TArray<FIntPoint> Filled;  // land won from the sea
    UPROPERTY() int32 Rents=1000;         // the market's level, per mille of the first day
    UPROPERTY() int32 PayLaw=100;         // percent, the minimum wage
    UPROPERTY() TArray<FIntPoint> Spoiled; // mined out, nothing grows here again
    int ProjectStorageBonus=0; // Rebuilt from completed community projects after loading.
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
    int PileCap() const;                 // of one thing. No single crop may fill the whole store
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
    UPROPERTY() int32 Made=0;        // tens, everything the country earned, in both purses
    UPROPERTY() int32 DollarsIn=0;   // tens of dollars
    UPROPERTY() int32 DollarsOut=0;
    UPROPERTY() int32 Reserves=0;    // at the end of the day
    int Net() const;
    int OperatingNet() const;                                        // everything but building, loans and changing one money into the other
};
USTRUCT()
struct FTISession
{
    GENERATED_BODY()
    UPROPERTY() int32 Version=0; // set by StartGame. A default is not written to the file, so the default must never be a real version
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
    UPROPERTY() TArray<FTICommunityProject> CommunityProjects;
    UPROPERTY() FTIGuide Guide;
    UPROPERTY() FTIAlbum Album;
    UPROPERTY() FTIStorm Storm;
    UPROPERTY() FTIFishing Fishing;
    UPROPERTY() FTIMuseum Museum;
    UPROPERTY() FTIFestivals Festivals;
    UPROPERTY() FTITown Town;
    UPROPERTY() FTIVisitorBook VisitorBook;
    UPROPERTY() FTIPerks Perks;
    UPROPERTY() FTIHappenings Happenings;
    UPROPERTY() FTIGroup Group;
    UPROPERTY() FTIPets Pets;
    UPROPERTY() FTIRegulars Regulars;
    UPROPERTY() FTIMarket Market;
    UPROPERTY() FTICompany Company;
    UPROPERTY() FTISupply Supply;
    UPROPERTY() FTINation Nation;
    UPROPERTY() FTITreasury Treasury;
    UPROPERTY() FTIEconomy Economy;
    UPROPERTY() FTIServices Services;
    UPROPERTY() FTITrade Trade;
    UPROPERTY() FTITransit Transit;
    UPROPERTY() FTIAviation Aviation;
    UPROPERTY() FTIPolitics Politics;
    UPROPERTY() FTIAbroad Abroad;
    UPROPERTY() FTISea Sea;
    UPROPERTY() FTIAlarms Alarms;
    UPROPERTY() FTIPress Press;
    UPROPERTY() FTIAffairs Affairs;
    UPROPERTY() FTITeam Team;
    UPROPERTY() FTIStamps Stamps;
    UPROPERTY() FTIWorld World;
    UPROPERTY() TArray<FTIDay> History;
    UPROPERTY() TArray<FString> Letters;
    UPROPERTY() TArray<FString> Chronicle;
    UPROPERTY() FTIDay Today;
    int Term() const {return ((Day-1)/Tide::SeasonDays)%4;}                                      // quarter of the year: two dry ones, two wet ones
    int Season() const {static const int Looks[4]={0,1,1,0};return Looks[Term()];}              // how trees and lawns look: in flower or in full leaf, never bare
    int Crops() const {static const int Fields[4]={0,1,2,1};return Fields[Term()];}             // what the fields like, see FavoredSeason
    int Year() const {return (Day-1)/(Tide::SeasonDays*4)+1;}
    int Population() const;
    int Owned() const;
    int Vigour() const {return 100 + 5 * (Level-1) + (Perks.Steps.IsValidIndex(1)&&Perks.Steps[1]>=6?30:0);}
    int StockMax() const {return 60+30*Lot;}
    int BagSize() const;
};
namespace Tide
{
bool Covering(const FTIPlace& B,FIntPoint P);                    // does its lot take this cell
FTransform LotRoot(int Island,const FTIPlace& B);               // the middle of its lot on the ground. The front is at local -X
inline FVector2D MiddleOf(const FTIPlace& B){return MiddleOf(B.Kind,B.Cell,B.Turn);}
template<class FDo> void ForCells(const FTIPlace& B,FDo&& Do){if(!Large(B.Kind)){Do(B.Cell);return;}FCells Lot;CellsOf(B.Kind,B.Cell,B.Turn,Lot);for(const FIntPoint& P:Lot)Do(P);}
}
UCLASS()
class TIDEISLAND_API UIslandSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FTISession State;
    UPROPERTY() FString Stamp;
};



