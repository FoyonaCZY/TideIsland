#pragma once
#include "CoreMinimal.h"
#include "HarborHUD.h"

namespace Tide {struct FSim;}

// How things stand, most urgent first: what it is, how much of it, what it means, and the pages where the figures are. What to do
// about it is up to the president. Nothing here ever proposes a building, a test keeps it that way.
namespace Harbor
{
enum EMatter : int {MatterNone,MatterMoney,MatterDollars,MatterPower,MatterWater,MatterJobless,MatterHands,MatterHomes,MatterSupport,MatterPrices,MatterEmpty,MatterService}; // MatterService+n: one of the ten services
struct FWay {FString Name,Note;int Icon=0;EPage Page;int Tab=0;};           // a page that has to do with it
struct FMatter
{
    int Key=MatterNone,Icon=0;
    FString Text,Count,Why;                    // a noun, how much of it, and one sentence on what it means
    bool Bad=false;
    TArray<FWay> Ways;
};
TArray<FMatter> Matters(const Tide::FSim& G);  // empty when all is well
}
