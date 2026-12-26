#pragma once
#include "CoreMinimal.h"
#include "IslandServices.generated.h"

struct FTILand;

// Ten things a country has to provide, each from level 1 to 5: how much of it there is, for how many, and how good.
USTRUCT()
struct FTIServices
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Level;      // one per Tide::EService, 1 to 5
    UPROPERTY() TArray<int32> Best;       // the best level so far, so that fireworks go up only once
    UPROPERTY() TArray<int32> Supply;
    UPROPERTY() TArray<int32> Demand;
    UPROPERTY() TArray<int32> Quality;    // percent, budget and staff
    UPROPERTY() int32 Schooled=0;         // people who finished school here
    UPROPERTY() int32 Graduates=0;
};
namespace Tide
{
struct FSim;
enum EService : int { ServPower, ServWater, ServWaste, ServRoads, ServNet, ServHomes, ServHealth, ServSchool, ServSafety, ServPorts, CountServices };
extern const TCHAR* ServiceNames[CountServices];
int LevelOf(const FSim& G,int Service);                      // 1 to 5
double Covered(const FSim& G,int Service);                   // supply for demand, 0 to 1
double CoveredAt(const FSim& G,const FTILand& L,int Service,FIntPoint At); // for what has a reach: doctors, police, fire engines. 0 to 1
double ServiceMean(const FSim& G);
int ServiceOf(int Kind);                                     // the service a building works for, -1 = none
int ServiceWorth(const FSim& G,int Kind,int Level);          // what it adds with everybody at work
int ServiceKind(const FSim& G,int Service);                  // the building that would help most now
}
