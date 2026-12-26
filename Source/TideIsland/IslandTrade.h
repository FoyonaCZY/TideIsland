#pragma once
#include "CoreMinimal.h"
#include "IslandTrade.generated.h"

// An order from another country: so many crates until a certain day, at a fixed price.
USTRUCT()
struct FTIDeal
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Country=0;          // Tide::ECountry
    UPROPERTY() int32 Item=0;
    UPROPERTY() int32 Qty=0;
    UPROPERTY() int32 Sent=0;
    UPROPERTY() int32 Due=0;              // last day
    UPROPERTY() int32 Price=0;            // dollars a crate
    UPROPERTY() int32 Fine=0;             // tens of dollars when it is not kept
};
USTRUCT()
struct FTITrade
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Market;     // world price of every good in percent of the usual one
    UPROPERTY() TArray<int32> Drift;
    UPROPERTY() TArray<int32> Log;        // the last 28 days of Market, newest first, CountItems entries a day
    UPROPERTY() int32 Shared=0;           // crates that went from one of our islands to another last night
    UPROPERTY() TArray<int32> Keep;       // per good: sell abroad what is above this, -1 = nothing goes abroad
    UPROPERTY() TArray<int32> Gone;       // units shipped yesterday
    UPROPERTY() TArray<int32> Came;       // units bought abroad yesterday
    UPROPERTY() int32 Handled=0;          // crates over the quay today
    UPROPERTY() int32 Waiting=0;          // crates that found no room
    UPROPERTY() int32 Earned=0;           // tens of dollars from exports since the beginning
    UPROPERTY() TArray<FTIDeal> Offers;
    UPROPERTY() TArray<FTIDeal> Deals;
    UPROPERTY() int32 Kept=0;             // deals fulfilled
    UPROPERTY() int32 OwnMeals=0;         // eaten today out of our own stores
    UPROPERTY() int32 ShippedMeals=0;     // that came by ship
    UPROPERTY() int32 Load=0;             // percent of the quay that was used last night
    UPROPERTY() int32 Fed=50;             // percent of the food that was our own, rolling
};
namespace Tide
{
struct FSim;
double WorldPrice(const FSim& G,int Item);                   // dollars for one unit
bool Exports(int Item);                                      // is this something the world buys from us
bool Imports(int Item);                                      // is this something that has to come from abroad
int QuayRoom(const FSim& G);                                 // crates a day the harbours can handle
bool SetKeep(FSim& G,int Item,int Keep);
bool SellAbroad(FSim& G,int Item,int Qty);                   // at once, at today's price
constexpr int DealDays=14;
bool TakeDeal(FSim& G,int Index);                            // one of the offers
double SelfFed(const FSim& G);                               // the part of our food that is our own, 0 to 1
double SelfPowered(const FSim& G);
}
