#pragma once
#include "CoreMinimal.h"
#include "IslandPerks.generated.h"

namespace Tide
{
struct FSim;
// Little counters behind the achievements that nothing else keeps track of.
enum EFeat : int
{
    FeatFives, FeatBadDay, FeatBadToday, FeatArgued, FeatStormSafe, FeatStormMissed, FeatTwoDays, FeatOverwork, FeatPackets, FeatUnread, FeatBroke,
    FeatUndo, FeatEarly, FeatCombos, FeatStreet, FeatHands, FeatRaceDay, CountFeats
};
void Feat(FSim& G,int Id,int By=1);           // adds
}
USTRUCT()
struct FTIPerks
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Steps;  // of the resort: what the boss had learned
    UPROPERTY() int32 Relearned=0;
    UPROPERTY() TArray<int32> Feats;  // per Tide::EFeat
};
