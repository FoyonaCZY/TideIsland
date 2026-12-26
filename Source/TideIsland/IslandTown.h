#pragma once
#include "CoreMinimal.h"
#include "IslandTown.generated.h"

struct FTILand;
struct FTIPlace;

// Shops that do better side by side.
namespace Tide
{
struct FSim;
enum ECombo : int { TeaStreet, NightStreet, BeachSet, KidsCorner, QuietCorner, FreshCatch, LifeCircle, PhotoRoute, CountCombos };
struct FCombo {const TCHAR* Name;const TCHAR* Needs;const TCHAR* Gain;};
extern const FCombo Combos[CountCombos];
int CombosAt(const FTILand& L,int Kind,FIntPoint At); // bit per combo this building would be part of here
int CombosIn(const FTILand& L);                       // bit per combo that exists on the island
int ComboLacks(const FTILand& L,int Combo,int Kind,FIntPoint At,TArray<int>& Kinds); // what is still missing with this building here. -1 when the building has no part in it
bool Noisy(int Kind);
TArray<int> Disturbed(const FTILand& L,int Kind,FIntPoint At); // places that would suffer, or make trouble for a quiet building here
int Passers(const FSim& G,const FTILand& L,FIntPoint At);      // guests a day on the streets around this lot
int Footfall(const FSim& G,const FTILand& L,FIntPoint At);     // on this very cell
}

USTRUCT()
struct FTITown
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Known=0;       // bit per combo that has been put together once
    UPROPERTY() TArray<int32> Looks; // spare, kept so early saves still load
};
