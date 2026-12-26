#pragma once
#include "CoreMinimal.h"
#include "IslandTransit.generated.h"

// Money for being where we are: ships and planes that pass, a cable on the beach, fish in the sea, two letters at the end of an address.
USTRUCT()
struct FTITransit
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() int32 ShipFee=0;          // 0 none, 1 low, 2 middle, 3 high
    UPROPERTY() int32 AirFee=0;
    UPROPERTY() int32 Ships=0;            // passed today
    UPROPERTY() int32 Planes=0;
    UPROPERTY() int32 LastShips=0;
    UPROPERTY() int32 LastPlanes=0;
    UPROPERTY() int32 Earned=0;           // tens of dollars yesterday, everything on this page
    UPROPERTY() TArray<int32> By;         // dollars today, one per Tide::ESource
    UPROPERTY() TArray<int32> LastBy;     // dollars yesterday
    UPROPERTY() TArray<int32> Past;       // tens of dollars a day, newest first, 28 days
    UPROPERTY() int32 Change=0;           // dollars that did not fill a ten
    UPROPERTY() int32 Rights=0;           // fishing days sold and not used yet
    UPROPERTY() int32 RightsSold=0;       // this quarter
    UPROPERTY() int32 RightsPrice=0;      // dollars a day, what the last buyer paid
    UPROPERTY() int32 RightsBuyer=-1;     // Tide::ECountry
    UPROPERTY() int32 RightsDay=0;        // the day they were last sold
    UPROPERTY() int32 Stock=80;           // fish in our sea, percent
    UPROPERTY() int32 StockDust=0;        // hundredths of it
    UPROPERTY() int32 Poachers=0;         // caught so far
    UPROPERTY() int32 Mercy=1;            // what happens to them: 0 let go, 1 fined, 2 the boat is ours
    UPROPERTY() bool Naming=false;        // names under our ending are for sale
    UPROPERTY() int32 Domain=0;           // sold so far
    UPROPERTY() int32 Registry=-1;        // foreign ships under our flag, -1 = we do not do that
    UPROPERTY() bool CableCut=false;
    UPROPERTY() int32 CableDays=0;        // until it is mended
    UPROPERTY() int32 Launch=0;           // day of the next rocket, 0 = none
};
namespace Tide
{
struct FSim;
enum ESource : int { FromShips, FromPlanes, FromCable, FromNames, FromRights, FromFlag, FromRockets, CountSources };
extern const TCHAR* SourceNames[CountSources];
extern const int ShipFees[4];                                // dollars a ship
extern const int AirFees[4];
struct FBid {int Country=0,Price=0;};                        // dollars for one day of fishing
int ShipsPerDay(const FSim& G,int Fee);
int PlanesPerDay(const FSim& G,int Fee);
TArray<int> PassingShips(const FSim& G,int Day);             // the minutes at which they go by, in order
TArray<int> PassingPlanes(const FSim& G,int Day);
bool SetShipFee(FSim& G,int Fee);
bool SetAirFee(FSim& G,int Fee);
constexpr int MostRights=120;                                // days a quarter
TArray<FBid> Bids(const FSim& G);                            // for our fish, best first
int RightsLeft(const FSim& G);                               // days that can still be sold this quarter
bool SellRights(FSim& G,int Days);                           // to the highest bidder
double CatchFactor(const FSim& G);                           // on what our own boats bring home
bool SetNaming(FSim& G,bool On);
bool SetRegistry(FSim& G,bool On);
bool SetMercy(FSim& G,int How);
int CableFee(const FSim& G);                                 // dollars to have it mended tomorrow
bool MendCable(FSim& G);
void CutCable(FSim& G);
int TransitIncome(const FSim& G);                            // tens of dollars yesterday
}
