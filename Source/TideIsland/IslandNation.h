#pragma once
#include "CoreMinimal.h"
#include "IslandNation.generated.h"

// The country itself: what it is called, what its flag looks like, how well it is doing.
USTRUCT()
struct FTINation
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() FString Name;             // 潮汐国
    UPROPERTY() FString Coin;             // 贝元
    UPROPERTY() int32 Pattern=0;          // of the flag, below Tide::FlagPatterns
    UPROPERTY() int32 Emblem=0;           // below Tide::FlagEmblems, 0 = none
    UPROPERTY() TArray<int32> Colours;    // three, index into Tide::FlagShades
    UPROPERTY() int32 Stage=1;            // 1 to 5, how grand the government looks
    UPROPERTY() int32 Thrive=0;           // prosperity times ten, as of this morning
    UPROPERTY() int32 Overseas=0;         // citizens who work abroad
    UPROPERTY() TArray<int32> Marks;      // the six numbers behind it, 0 to 100, one per Tide::EMark
};
namespace Tide
{
struct FSim;
enum EMark : int { MarkWealth, MarkHealth, MarkLearning, MarkSafety, MarkNature, MarkJoy, CountMarks };
constexpr int NameLong=6;                 // characters in the name of a country
constexpr int FlagPatterns=8,FlagEmblems=11,FlagColours=12;
extern const uint32 FlagShades[FlagColours];
extern const TCHAR* MarkNames[CountMarks];
double Prosperity(const FSim& G);         // 0 to 100
}
