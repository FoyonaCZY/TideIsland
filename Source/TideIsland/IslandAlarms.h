#pragma once
#include "CoreMinimal.h"
#include "IslandAlarms.generated.h"

struct FTIPlace;

USTRUCT()
struct FTIFire
{
    GENERATED_BODY()
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Place=0;
    UPROPERTY() int32 Hours=0;            // it has been burning
    UPROPERTY() bool Engine=false;        // somebody is there with a hose
};
// Thieves, fires and mosquitoes.
USTRUCT()
struct FTIAlarms
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Crime=0;            // 0 to 100
    UPROPERTY() int32 Crimes=0;           // so far
    UPROPERTY() int32 Caught=0;
    UPROPERTY() TArray<FTIFire> Fires;
    UPROPERTY() int32 Burnt=0;            // buildings lost so far
    UPROPERTY() int32 Fever=0;            // days that dengue is still going round, 0 = no
    UPROPERTY() int32 FeverHit=0;         // people who caught it this time
    UPROPERTY() bool Sprayed=false;
};
namespace Tide
{
struct FSim;
int CrimeGoal(const FSim& G);                                // where crime is heading
bool Burning(const FSim& G,const FTIPlace& B);
const FTIPlace* EngineFor(const FSim& G,int Island,FIntPoint At); // the fire station that gets there in time
constexpr int SprayCost=40;                                  // tens of dollars
bool Spray(FSim& G);
}
