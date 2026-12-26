#pragma once
#include "CoreMinimal.h"
#include "IslandAviation.generated.h"

struct FTILand;

// How people from far away get here.
USTRUCT()
struct FTIRoute
{
    GENERATED_BODY()
    UPROPERTY() int32 Country=0;          // Tide::ECountry
    UPROPERTY() int32 Weekly=2;           // flights
    UPROPERTY() int32 Size=0;             // 0 propeller, 1 narrow, 2 wide body
    UPROPERTY() int32 Fee=0;              // tens of dollars a flight, below zero we pay them for coming
    UPROPERTY() int32 Filled=60;          // percent of the seats, rolling
    UPROPERTY() int32 Losing=0;           // days on which it was not worth it for the airline
    UPROPERTY() int32 Since=0;
};
USTRUCT()
struct FTIAviation
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<FTIRoute> Routes;
    UPROPERTY() int32 Landed=0;           // flights so far
    UPROPERTY() int32 Visa=1;             // 0 free, 1 on arrival, 2 by application
    UPROPERTY() int32 Cruise=0;           // day of the next cruise ship, 0 = none
    UPROPERTY() int32 Cruises=0;          // that have been here
};
namespace Tide
{
struct FSim;
constexpr int PlaneSeats[3]={12,34,70};
constexpr int CruisePeople=110;
struct FFlight {int Route=0,Minute=0;};                      // Minute: wheels on the ground
bool HasAirport(const FSim& G);
int AirportLevel(const FSim& G);
int RouteRoom(const FSim& G);                                // how many routes the airport can take
TArray<FFlight> Flights(const FSim& G,int Day);              // of that day, by time
int FlightsOn(const FSim& G,int Day);
int AirSeats(const FSim& G,int Day);                         // seats that arrive that day
double RouteWish(const FSim& G,int Country);                 // people a week who would like to fly here from there
int RouteFill(const FSim& G,const FTIRoute& Route);          // percent, what it is heading for
int RouteNeeds(const FTIRoute& Route);                       // percent the airline wants to see
int RouteCost(int Size);                                     // tens of dollars to get one started
FString RouteIssue(const FSim& G,int Country,int Size);      // why not, empty = fine
bool OpenRoute(FSim& G,int Country,int Size);
bool ChangeRoute(FSim& G,int Index,int Weekly,int Fee);
bool CloseRoute(FSim& G,int Index);
bool SetVisa(FSim& G,int Visa);
extern const TCHAR* PlaneNames[3];
extern const TCHAR* VisaNames[3];
}
