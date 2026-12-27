#pragma once
#include "CoreMinimal.h"
#include "IslandWorld.generated.h"

// The world outside does what it likes for a week or two, and a small country has to live with it.
USTRUCT()
struct FTIWorld
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Turn=-1;            // Tide::ETurn, -1 = nothing special
    UPROPERTY() int32 Until=0;            // the last day of it
    UPROPERTY() int32 Next=0;             // the day something new may happen
    UPROPERTY() TArray<int32> Seen;       // the day each of them last began
};
class AHarborHUD;
namespace Tide
{
struct FSim;
enum ETurn : int { TurnOilUp, TurnOilDown, TurnCopra, TurnSugar, TurnVanilla, TurnFilm, TurnSlump, TurnBoxes, TurnFish, TurnDollar, TurnOre, TurnPearl, TurnFedHike, TurnChipBoom, CountTurns };
struct FWorldTurn
{
    const TCHAR* Name;       // on the chip: 油价 +60%
    const TCHAR* News;
    int Icon;                // Harbor::EIcon
    int Days;
    bool Good;
    int From;                // goals done before it can happen
};
extern const FWorldTurn WorldTurns[CountTurns];
const FWorldTurn* TurnNow(const FSim& G);
double WorldFactor(const FSim& G,int Item);                  // on the world price of a good
double CargoFactor(const FSim& G);                           // on everything for building that comes by ship
double DollarFactor(const FSim& G);                          // on the fair course
double DigitalFactor(const FSim& G);                         // on cross-border office and data centre earnings
}
namespace Harbor
{
void WorldChip(AHarborHUD& UI,double Right,double Y,std::initializer_list<int> Only={}); // what is going on out there, right-aligned in the head of a page
}
