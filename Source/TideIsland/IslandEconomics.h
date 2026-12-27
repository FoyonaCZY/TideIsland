#pragma once
#include "CoreMinimal.h"
#include "IslandEconomics.generated.h"

struct FTILand;
struct FTIPlace;
struct FTISession;

// Somebody's business: one place, whoever owns it, and the purse behind it. All sums are tens of our money unless a name says otherwise.
USTRUCT()
struct FTIFirm
{
    GENERATED_BODY()
    UPROPERTY() int32 Place=0;
    UPROPERTY() int32 Island=0;
    UPROPERTY() int32 Country=-1;         // Tide::ECountry of a foreign company, its profits leave the country
    UPROPERTY() int32 Cash=0;
    UPROPERTY() int32 Loan=0;
    UPROPERTY() bool Backed=false;        // the state pays when the loan goes bad
    UPROPERTY() int32 Pay=0;              // offered to an unskilled hand, in single units of our money. 0 = what is usual
    UPROPERTY() int32 Since=0;
    UPROPERTY() int32 Red=0;              // days in the red, a good day takes one away
    UPROPERTY() int32 Short=0;            // mornings in a row with a post left empty
    UPROPERTY() int32 Sold=0;             // since the last evening
    UPROPERTY() int32 Used=0;             // goods taken for it
    UPROPERTY() TArray<int32> Past;       // profit per day before tax, newest first, at most 14
};
// Something somebody proposes to the president. It waits a few days, then the chance is gone.
USTRUCT()
struct FTIOffer
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() int32 Kind=0;             // Tide::EOffer
    UPROPERTY() int32 Building=-1;
    UPROPERTY() int32 Place=0;
    UPROPERTY() int32 Person=0;
    UPROPERTY() int32 Country=-1;
    UPROPERTY() int32 Money=0;            // tens, of dollars where a country pays
    UPROPERTY() int32 Many=0;
    UPROPERTY() int32 Due=0;
};
USTRUCT()
struct FTIEconomy
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<FTIFirm> Firms;
    UPROPERTY() TArray<FTIOffer> Offers;
    UPROPERTY() int32 NextOffer=2;        // day
    UPROPERTY() FTIOffer Grant;           // an accepted offer whose lot has not been chosen yet, Id 0 = none
    UPROPERTY() int32 Wage=180;           // what an average hand earns a day, single units
    UPROPERTY() int32 Hold=20;            // percent of the deposits a bank must not lend
    UPROPERTY() int32 Capital=0;          // of the banks
    UPROPERTY() int32 Trust=80;           // in the banks, 0 to 100
    UPROPERTY() int32 Shut=0;             // the banks stay closed until this day
    UPROPERTY() int32 Works=0;            // paid by builders and for repairs, reaches people in the evening
    UPROPERTY() TArray<int32> Consigned;  // of each thing in the store, how much still belongs to private makers
    UPROPERTY() int32 Output=0;           // of the last day
    UPROPERTY() int32 Strike=0;           // last day on which the state's people do not come to work
    UPROPERTY() int32 Charter=0;          // last day of the charter flights
    UPROPERTY() bool Ships=false;         // what lies in the store above the mark leaves by itself
    UPROPERTY() int32 Opened=0;
    UPROPERTY() int32 Failed=0;
    UPROPERTY() int32 Entry=0;            // Tide::EEntry: who may open something
    UPROPERTY() int32 Cap=0;              // price control: 0 = none, 1 = nothing above the usual price, 2 = everything at the lowest
    UPROPERTY() bool OnePay=false;        // private employers pay what the state pays, no more and no less
    UPROPERTY() int32 Pent=0;             // dearer goods that price control has only put off, millionths
    UPROPERTY() int32 Charged=0;          // what citizens paid yesterday for private water, schools and the like, tens
    UPROPERTY() TArray<int32> Why;        // what moved prices, millionths: a ring of 29 days with one entry per Tide::EPush
    UPROPERTY() TArray<int32> WageLog;    // newest first, at most 56 days
    UPROPERTY() TArray<int32> RentLog;
    UPROPERTY() TArray<int32> IdleLog;    // people without work, per mille
    UPROPERTY() TArray<int32> OutputLog;
    UPROPERTY() TArray<int32> LoanLog;
};
namespace Tide
{
struct FSim;
struct FBill;
enum EPush : int { PushWages, PushRent, PushAbroad, PushMoney, PushDemand, PushRate, CountPushes };
enum EOffer : int { OfferBuilder, OfferLoan, OfferBuyout, OfferRescue, OfferWorkers, OfferCharter, OfferStrike, OfferBank, OfferSwap, OfferTariff, OfferUpgrade, CountOffers }; // saves hold the number: add new ones at the end
enum EEntry : int { EntryFree, EntryLots, EntryNone };     // anybody, only on lots the state has named, nobody
constexpr int Vacant=-2;                                    // owner of a place that went out of business
extern const TCHAR* PushNames[CountPushes];

FTIFirm* FirmAt(FTISession& S,int Place);
const FTIFirm* FirmAt(const FTISession& S,int Place);
bool Leasable(int Kind);                                    // may belong to somebody else. Everything but offices of state, streets and greenery
double FirmProfit(const FTIFirm& F,int Days=7);             // a day, before tax
double Jobless(const FSim& G);                              // share of the grown-ups who could work
double FarmGate(const FSim& G,int Item);                    // what the state's store pays for one, tens
int StepCap(const FSim& G);                                  // the dearest PriceSteps a shop may ask
double LoanRate(const FSim& G);                             // a day
int Deposits(const FSim& G);
int Lent(const FSim& G);
int LendRoom(const FSim& G);
int GroundTax(const FSim& G,const FTILand& L,const FTIPlace& B);
double HomesTaken(const FTILand& L);                        // share of the beds on the free market
// What a day would bring somebody who opened this here, and how long the money would be tied up.
struct FProspect {double Profit=0;int Cost=0;double Days()const{return Profit>.1?Cost/Profit:999.;}};
FProspect Prospect(const FSim& G,const FTILand& L,int Kind,FIntPoint Cell);
double Patience(const FSim& G,const FTILand& L,int Kind=-1);            // days an investor is ready to wait for the money
int BestCropFor(const FSim& G,const FTILand& L,int Kind,int Day,int Air); // crop that brings a farm the best return
double RealRate(const FSim& G);                                         // annualised policy rate less recent inflation, in percent points
bool HasCentralBank(const FSim& G);                                     // a staffed central bank stands
void Earn(FSim& G,int Place,int Tens);
void Spend(FSim& G,int Place,int Tens);
void EarnAbroad(FSim& G,int Why,int Tens);                  // dollars somebody other than the state earned. The central bank takes them all
void Consign(FSim& G,int Item,int Qty);                      // private goods go into the state's store, paid for when they leave it
void Buyout(FSim& G,int Item,int Qty);                       // used up in the country: now the treasury owes the maker
void SoldAbroad(FSim& G,int Item,int Qty,int Dollars);       // a shipment is paid. The makers' share goes past the treasury
// What a day brings a private owner of something that sells nothing over a counter: water, a clinic, a park, a harbour. The users pay,
// for ports those are foreigners, and the state rents warehouses.
struct FTakings {double Folk=0,Abroad=0,State=0;double Sum()const{return Folk+Abroad+State;}};
FTakings TakingsOf(const FSim& G,const FTILand& L,int Kind,int Level,double Wages,bool Planned);
// ---- how much of it all the state runs
double StateShare(const FSim& G);                            // of all who have work
double Drive(const FSim& G);                                 // how hard people work for the state: with next to nobody else to work for, what for?
void SetEntry(FSim& G,int Entry);
void SetCap(FSim& G,int Cap);
void SetOnePay(FSim& G,bool On);
int TakeoverCost(const FSim& G,int Percent);                 // everything private, paid at this share of its worth
bool TakeOver(FSim& G,int Percent);
int SelloutGain(const FSim& G);
bool SellOut(FSim& G);
void PayHands(FSim& G,FTILand& L,int Tens);
void SettleFirms(FSim& G,FTILand& L,const FBill& E);
void Enterprise(FSim& G,FTILand& L);                        // who opens what tonight
FTIFirm& Found(FSim& G,FTILand& L,FTIPlace& B,int Owner,int Cash,int Loan);
void CloseDown(FSim& G,FTILand& L,int Place);
double PriceDrift(FSim& G,double Money);                   // tonight's change of the price level, a fraction
double PushOf(const FSim& G,int Push);                     // what one cause did to prices in the last 28 days, a fraction
void Blame(FSim& G,int Push,double Part);                  // books a change of prices under its cause
bool SetHold(FSim& G,int Percent);
bool Answer(FSim& G,int Offer,bool Yes);
FString OfferTitle(const FTIOffer& Q);
void StateRuns(FSim& G);                                    // hands every business to the state, for checks of the state's own books
const TCHAR* OwnerName(const FSim& G,const FTILand& L,const FTIPlace& B);
}
