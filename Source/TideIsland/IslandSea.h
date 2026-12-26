#pragma once
#include "CoreMinimal.h"
#include "IslandSea.generated.h"

struct FTILand;

// The sea rises. Twice a month the highest tides come over the low streets.
USTRUCT()
struct FTISea
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Rise=0;             // millimetres since the first day
    UPROPERTY() int32 Reef=78;            // health of the coral, 0 to 100
    UPROPERTY() int32 ReefDust=0;         // hundredths of it
    UPROPERTY() int32 Wet=0;              // cells under water at the last high tide
    UPROPERTY() int32 WetPlaces=0;        // buildings among them
    UPROPERTY() int32 WetDay=0;
    UPROPERTY() int32 Volcano=0;          // 0 asleep, then louder
};
namespace Tide
{
struct FSim;
constexpr int TideDays=14;                                   // from one very high tide to the next
bool KingTide(int Day);                                      // one of the very high ones
int NextKingTide(int Day);                                   // today or later
double FloodLevel(const FSim& G,int Day);                    // centimetres above the usual sea on that day
bool Floods(const FSim& G,const FTILand& L,FIntPoint At,double Level); // does this cell get wet, walls and mangroves counted
int WetSoon(const FSim& G);                                  // buildings that will stand in water at the next very high tide
int ReefGoal(const FSim& G);                                 // where the coral is heading
}
