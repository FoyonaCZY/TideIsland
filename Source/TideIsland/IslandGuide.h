#pragma once
#include "CoreMinimal.h"
#include "IslandGuide.generated.h"

struct FTIPlace;

// What a new president has been shown so far. Everything is on the screen from the first minute, and a page explains its words and
// figures the first time it is opened. Nothing here ever asks for anything to be built.
USTRUCT()
struct FTIGuide
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;      // the day the island was taken over
    UPROPERTY() bool Led=false;       // the first days of somebody new: nobody comes with odd requests yet
    UPROPERTY() bool Looked=false;    // has moved the view
    UPROPERTY() int64 Toured=0;       // bit per entry of Harbor::Tours that has been gone through or waved off
};
namespace Tide
{
struct FSim;
constexpr int FirstSettlers=6,GuidedDays=9;
FIntPoint GoodSpot(const FSim& G,int Kind); // where most people pass, (-99,-99) when there is none
}
