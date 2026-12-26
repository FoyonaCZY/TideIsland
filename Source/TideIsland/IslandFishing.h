#pragma once
#include "CoreMinimal.h"
#include "IslandFishing.generated.h"

struct FTINode;
struct FTILand;
namespace Tide
{
struct FSim;
// Where a species can be hooked. Combined as a mask.
enum EWater : uint8 { FromShore=1, FromPier=2, FromSchool=4, FromDeep=8, AnyWater=15 };
// How it fights once hooked.
enum class EFight : uint8 { Steady, Darting, Diving, Bulldog, Jumper, DeadWeight };
struct FFishInfo
{
    const TCHAR* Name;
    int Seasons;        // bit per season, 15 = all year
    int From,Until;     // hours of the day, inclusive start, exclusive end
    int Skies;          // bit per Weather value, 31 = any
    int Isles;          // bit per island, 7 = all
    uint8 Water;
    int Small,Large;    // length in millimetres
    int Price;          // yuan for an average specimen
    int Rarity;         // 0 common .. 4 legendary, 5 = rubbish
    EFight Fight;
    uint32 Back,Belly;  // colours for the model
    const TCHAR* Note;  // one spoken line shown the first time it is caught
};
constexpr int RealFish=28;          // species that swim. Whatever comes after them is rubbish
constexpr int BigOne=27;            // the fish of 1.2 metres
constexpr int CreelRoom=20;         // what the ice bucket holds
int FishKinds();
const FFishInfo& FishInfo(int Species);
inline bool IsRubbish(int Species){return Species>=RealFish;}

// ---- The sea around an island
FVector2D Seaward(int Island,FVector2D P);                       // unit vector towards deeper water
bool Wet(const FTILand& L,FVector2D At);                         // open water: no beach, no quay, no landing stage
double WaterEdge(const FTILand& L,FVector2D From,double Angle,double Start=0,double Most=4.,bool Ends=false,double Off=0); // tiles until the water starts in this direction, -1 = none. Ends: until it is over. Off: this far from the beach
FVector2D SchoolAt(const FTILand& L,const FTINode& Pool,double Time); // where the school of a fishing spot swims just now
bool OnPier(const FTILand& L,FVector2D Stand);                   // on a boardwalk or a quay
uint8 WaterAt(const FTILand& L,FVector2D Stand,FVector2D Landing,double Time); // one EWater for a float that lies here
const TCHAR* WaterName(uint8 Water);

// ---- What takes the bait, and what it is worth
struct FHooked {int Species=-1,Length=0;};
bool Bites(const FSim& G,int Species,uint8 Water,bool Pier);     // season, hour, sky, island and water fit
FHooked PickFish(FSim& G,uint8 Water,bool Pier);                 // uses the dice of the simulation
double Averaged(int Species,int Length);                         // 1 = an ordinary one
int FishYuan(int Species,int Length);                            // whole tens of yuan, fresh
int FishYuanNow(const FSim& G,int Species,int Length,int Day,int Before=0); // the fifth sardine of a day brings less than the first, yesterday's too
int FishGoods(int Species,int Length,int& Item);                 // units of stock a kitchen makes of it, 0 = not to be eaten
FString FishSize(int Length);                                    // "62 厘米"

// ---- After it is out of the water
struct FLanded                                                   // what the card tells
{
    int Species=-1,Length=0,Yuan=0,Before=0,Goods=0,Item=-1;     // Before: the longest so far, 0 = never caught
    bool First=false,Record=false,Pearl=false;
};
FLanded LandFish(FSim& G,FHooked Fish,int Rating,FIntPoint Spot); // ends the cast and keeps the records
bool KeepFish(FSim& G,const FLanded& Fish);                      // whole, into the ice bucket. Rubbish goes for scrap
void FreeFish(FSim& G,const FLanded& Fish);                      // back into the sea, which brings luck for the rest of the day
int CreelYuan(const FSim& G,int Index=-1);                       // -1 = the whole bucket
bool SellFish(FSim& G,int Index=-1);
bool ChopFish(FSim& G,int Index=-1);                             // for the kitchens. -1 = everything that can be eaten

// ---- The log
int SpeciesCaught(const FSim& G);
FString WhereFound(int Species);                                 // water, season, hours and weather in plain words
// The fish of 1.2 metres: Shuisheng tells more the better he knows the boss.
constexpr int BigHints=5;
extern const int BigHintAt[BigHints];                            // affinity it takes
extern const TCHAR* BigHint[BigHints];
int HintsHeard(const FSim& G);
}

// One landed fish that has not been sold, given away, donated or chopped up yet.
USTRUCT()
struct FTIFish
{
    GENERATED_BODY()
    UPROPERTY() int32 Species=0;
    UPROPERTY() int32 Length=0; // millimetres
    UPROPERTY() int32 Day=0;
};
// Fish species, personal records and the creel.
USTRUCT()
struct FTIFishing
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Best;   // longest per species, 0 = never caught
    UPROPERTY() TArray<int32> Caught; // number landed per species
    UPROPERTY() TArray<FTIFish> Creel;
    UPROPERTY() TArray<int32> Since;  // day of the first one per species
    UPROPERTY() TArray<int32> Sold;   // sold today per species
    UPROPERTY() int32 Casts=0;        // ever
    UPROPERTY() int32 Fights=0;       // ever, so the hints know when to stop
    UPROPERTY() int32 Lost=0;
    UPROPERTY() int32 Freed=0;        // set free today
    UPROPERTY() int32 Told=0;         // how much Shuisheng has given away about the big one
    UPROPERTY() int32 Near=0;         // casts in the right place at the right time without meeting it
    UPROPERTY() int32 Earned=0;       // yuan ever made with whole fish
};
