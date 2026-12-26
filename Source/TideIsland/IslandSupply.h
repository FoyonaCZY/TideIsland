#pragma once
#include "CoreMinimal.h"
#include "IslandSupply.generated.h"

struct FTIShop;
struct FTILand;
struct FTIPlace;

// Getting goods in: wholesale by the morning ferry, by drone when it is urgent, and standing orders.
// Getting goods out: the online store run from the parcel station.
namespace Tide
{
struct FSim;
constexpr int DroneLimit=20;               // units a day
int WholesalePrice(const FSim& G,int Item,bool Drone); // tens of yuan for one unit
bool Wholesale(FSim& G,int Item,int Qty,bool Drone);
int OnTheWay(const FSim& G,int Island,int Item);
int FloorOf(const FSim& G,int Island,int Item);        // standing order: never less than this in the warehouse
bool SetFloor(FSim& G,int Item,int Qty);
double OnlineDemand(const FSim& G,const FTILand& L,const FTIShop& Shop); // parcels ordered per day
}

USTRUCT()
struct FTIRestock
{
    GENERATED_BODY()
    UPROPERTY() int32 Item=0;
    UPROPERTY() int32 Qty=0;
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Day=0;
    UPROPERTY() int32 Minute=480;
    UPROPERTY() bool Drone=false;
};
USTRUCT()
struct FTISupply
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 Flown=0;            // units the drone carried today
    UPROPERTY() int32 Parcels=0;          // sent in total
    UPROPERTY() TArray<FTIRestock> Coming;
    UPROPERTY() TArray<int32> Floor;      // per island and stock item
};
