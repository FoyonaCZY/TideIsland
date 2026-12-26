#pragma once
#include "CoreMinimal.h"
#include "IslandShops.generated.h"

struct FTISession;
struct FTILand;
struct FTIPlace;
struct FTIShop;
struct FTIPerson;

// Shops: what they sell, how they are run and what they earned.
// Money in here is in yuan. The town's books count tens of yuan, so each till is banked in whole tens every hour.
namespace Tide
{
struct FSim;
enum ENeed : int { NeedEat, NeedDrink, NeedPlay, NeedSee, NeedBuy, NeedSleep, NeedRest, CountNeeds };
enum ECause : int { CauseNone, CauseClosed, CauseSoldOut, CauseFar, CountCauses }; // why a wish went unmet: nothing built, shut, sold out, too far or too crowded
enum ELoss : int { LossQueue, LossPrice, LossStock, LossClosed, LossMenu, CountLosses };
enum EShift : int { ShiftDay, ShiftEvening, ShiftAll, CountShifts };
enum EAddOn : int { AddScan, AddCooling, AddSeats, AddLights, AddMember, CountAddOns };
enum ETalent : int { TalentVoice, TalentFast, TalentCook, TalentHaggle, TalentTidy, TalentFix, TalentEnglish, TalentPhoto, TalentNight, TalentCoach, CountTalents };
namespace Tag { enum : uint32 { Cold=1, Rain=2, Night=4, Morning=8, Kids=16, Photo=32, Meal=64, Sun=128, Sweet=256, Alcohol=512 }; }

struct FProduct
{
    const TCHAR* Label;
    int Kind;          // the building that sells it
    int Price;         // yuan per portion at the normal price
    int ItemA,PerA;    // stock item and how many portions one unit makes. -1 = none
    int ItemB,PerB;
    int BuyIn;         // yuan per portion when it is bought in instead. 0 = only from our own stock
    int Need;
    int Appeal;        // 1 plain to 5 special
    int Stay;          // minutes a party spends on it
    uint32 Tags;
};
constexpr int ProductCount=60;
extern const FProduct Products[ProductCount];
extern const TCHAR* NeedNames[CountNeeds];
extern const TCHAR* LossNames[CountLosses];
extern const TCHAR* ShiftNames[CountShifts];
extern const TCHAR* PriceNames[5];
extern const double PriceSteps[5];
struct FAddOn {const TCHAR* Label;const TCHAR* Info;int Cost;}; // cost in tens of yuan
extern const FAddOn AddOns[CountAddOns];
struct FTalent {const TCHAR* Label;const TCHAR* Info;};
extern const FTalent Talents[CountTalents];

bool Sells(int Kind);                       // has products of its own
bool SellsThis(int Kind,int Product);       // may this building sell that product
bool Lodging(int Kind);
int ShopKindProducts(int Kind,int Index);   // Index-th product of a building kind, or -1
int MenuSlots(const FTIPlace& Place);
int TalentOf(const FTIPerson& Person);
int Suggest(const FTILand& L,int Need);     // the building that would help most when guests find nowhere to go
int BedsIn(const FTIPlace& Place);
FTIShop* ShopAt(FTISession& S,int Place);
const FTIShop* ShopAt(const FTISession& S,int Place);
FTIShop* ShopOf(FTISession& S,const FTIPlace& Place); // the same without searching
const FTIShop* ShopOf(const FTISession& S,const FTIPlace& Place);
FTIShop& OpenShop(FSim& G,int Island,const FTIPlace& Place); // finds it or sets it up with sensible defaults
bool OnShift(const FTISession& S,const FTIPlace& Place,int Hour);
bool Trading(const FSim& G,const FTILand& L,const FTIPlace& Place,int Minute); // open, staffed and able to serve now
double ServiceRate(const FSim& G,const FTILand& L,const FTIPlace& Place);      // people per hour
int PriceOf(const FTIShop& Shop,int Product);   // yuan, with the shop's price step
int PortionsLeft(const FTILand& L,const FTIShop& Shop,int Product); // from own stock
bool CanServe(const FTILand& L,const FTIShop& Shop,int Product);
bool Ingredients(FSim& G,FTILand& L,FTIShop& Shop,int Product,int Portions); // true when everything came from our own stock
void Ring(FSim& G,FTILand& L,FTIShop& Shop,int Product,int Portions,int Yuan); // takes the money
void Lose(FSim& G,FTILand& L,FTIShop& Shop,int Reason);
void RateShop(FTIShop& Shop,double Stars);
int QueueAt(const FSim& G,int Place);           // people waiting

// Player decisions. All report through FSim::Report and return false when refused.
bool SetPrice(FSim& G,int Place,int Step);
bool SetShift(FSim& G,int Place,int Shift);
bool ToggleProduct(FSim& G,int Place,int Product);
bool SetSpecial(FSim& G,int Place,int Product);
bool SetManager(FSim& G,int Place,int Person);
bool InstallAddOn(FSim& G,int Place,int AddOn);
bool SetAutoBuy(FSim& G,int Place,bool On);
}

USTRUCT()
struct FTIShopDay
{
    GENERATED_BODY()
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Served=0;   // people
    UPROPERTY() int32 Revenue=0;  // yuan
    UPROPERTY() int32 Bought=0;   // yuan spent on bought-in goods
    UPROPERTY() int32 Wages=0;    // yuan
    UPROPERTY() int32 Upkeep=0;   // yuan
    UPROPERTY() TArray<int32> Lost; // people per ELoss
    int Net()const{return Revenue-Bought-Wages-Upkeep;}
    int Missed()const{int N=0;for(int V:Lost)N+=V;return N;}
};
USTRUCT()
struct FTIShop
{
    GENERATED_BODY()
    UPROPERTY() int32 Place=0;
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Step=2;        // index into PriceSteps
    UPROPERTY() int32 Shift=0;
    UPROPERTY() int32 Manager=0;     // person id
    UPROPERTY() int32 Special=-1;    // product pushed today
    UPROPERTY() int32 Cut=0;         // percent off for everybody while coupons are out
    UPROPERTY() int32 Tag=1000;      // the general level of prices this morning, per mille
    UPROPERTY() int32 Local=0;       // yuan owed to the state's store for goods of the country, private shops only
    UPROPERTY() int32 Extra=0;       // yuan on top of the usual price, the fish in the aquarium earn it
    UPROPERTY() TArray<int32> Basket;// online orders waiting, parallel to Menu. Parcel station only
    UPROPERTY() int32 AddOns=0;      // bit per EAddOn
    UPROPERTY() bool AutoBuy=true;
    UPROPERTY() TArray<int32> Menu;  // product ids on sale
    UPROPERTY() TArray<int32> Sold;  // portions today, parallel to Menu
    UPROPERTY() TArray<int32> Larder;// portions left from opened units, one entry per stock item
    UPROPERTY() TArray<int32> Rush;  // people served per hour today, from 6:00
    UPROPERTY() TArray<int32> Before;// the same for yesterday
    UPROPERTY() int32 Till=0;        // yuan not banked yet
    UPROPERTY() int32 Abroad=0;      // the part of it that visitors paid
    UPROPERTY() int32 Due=0;         // yuan not paid yet
    UPROPERTY() int32 Stars=0;       // rolling average times a hundred, 0 = nobody has rated it
    UPROPERTY() int32 Rated=0;
    UPROPERTY() int32 Cover=0;       // minute of the day until which the boss is standing in
    UPROPERTY() int32 Help=14;       // people an hour that adds
    UPROPERTY() FTIShopDay Today;
    UPROPERTY() TArray<FTIShopDay> Past; // newest first
    double Credit=0;                 // people the staff could serve right now
};
// One island's trade today and yesterday, for the evening report.
USTRUCT()
struct FTIMarketDay
{
    GENERATED_BODY()
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Arrived=0;
    UPROPERTY() int32 Stayed=0;
    UPROPERTY() int32 NoSeat=0;        // wanted to come, the boats were full
    UPROPERTY() int32 NoRoom=0;        // wanted to stay the night
    UPROPERTY() int32 Spent=0;         // yuan
    UPROPERTY() TArray<int32> Unmet;   // people per ENeed who found nowhere to go
    UPROPERTY() TArray<int32> Causes;  // the same people by ECause, CountCauses entries per need
    UPROPERTY() int32 Dear=0;          // people who found everything too expensive
};
USTRUCT()
struct FTIMarket
{
    GENERATED_BODY()
    UPROPERTY() int32 StoodIn=0;    // times the boss worked a counter
    UPROPERTY() int32 BestRush=0;   // most people served in one go
    UPROPERTY() TArray<FTIShop> Shops;
    UPROPERTY() TArray<FTIMarketDay> Today; // one per island
    UPROPERTY() TArray<FTIMarketDay> Last;
};
