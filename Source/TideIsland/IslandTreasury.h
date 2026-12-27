#pragma once
#include "CoreMinimal.h"
#include "IslandTreasury.generated.h"

struct FTILand;

// Two purses, and every sum lies in exactly one of them. The treasury (FTISession::Wallet) holds our own money: taxes, rent and wages.
// The reserves are dollars: visitors, exports and transit bring them, fuel, food and machines take them.
// Of every dollar earned a share is turned into our money at once (Surrender). Our money never turns into dollars.
USTRUCT()
struct FTITreasury
{
    GENERATED_BODY()
    UPROPERTY() int32 Started=0;
    UPROPERTY() TArray<int32> Taxes;      // one per Tide::ETax. Percent, the visitor tax in our money a head
    UPROPERTY() TArray<int32> Budgets;    // one per Tide::EBudget, percent, 50 to 150
    UPROPERTY() int32 Reserves=1000;      // tens of dollars
    UPROPERTY() int32 Surrender=60;       // percent of what comes from abroad that is changed into our money at once
    UPROPERTY() int32 Course=800;         // our money for a hundred dollars
    UPROPERTY() int32 Fair=800;           // what it would be if nobody held it
    UPROPERTY() bool Pegged=true;
    UPROPERTY() int32 Rate=5;             // of interest, percent, 0 to 20
    UPROPERTY() int32 Prices=1000;        // price level times ten, 1000 = as on the first day
    UPROPERTY() int32 PriceDust=0;        // millionths of a change that is too small to show yet
    UPROPERTY() int32 Printed=0;          // tens, this quarter
    UPROPERTY() int32 Loose=0;            // tens of it that prices have not caught up with yet
    UPROPERTY() int32 Dust=0;             // thousandths of ten dollars that are waiting for the next booking
    UPROPERTY() int32 Crisis=0;           // days without dollars
    UPROPERTY() bool Dry=false;           // no fuel tonight, the diesel plants stand still
    UPROPERTY() int32 Consumed=0;         // tens of foreign goods people bought today, customs are taken on them
    UPROPERTY() int32 BoughtToday=0;      // tens of dollars bought on the market today
    UPROPERTY() int32 Sterilized=0;       // tens of domestic liquidity soaked up by bonds or dollar sales
    UPROPERTY() int32 ReserveYield=0;     // tens of dollars earned last night on reserves
    UPROPERTY() int32 Leaked=0;           // tens of dollars kept offshore yesterday to dodge high surrender
    UPROPERTY() int32 SwapDebt=0;         // tens of dollars owed on central bank currency swap lines
    UPROPERTY() TArray<int32> Flow;       // tens of dollars today, in and out, one per Tide::EDollar
    UPROPERTY() TArray<int32> Last;       // the same for yesterday
    UPROPERTY() TArray<int32> CourseLog;  // newest first, at most 56 days
    UPROPERTY() TArray<int32> ReserveLog;
    UPROPERTY() TArray<int32> PriceLog;
};
namespace Tide
{
struct FSim;
enum ETax : int { TaxIncome, TaxTrade, TaxCustoms, TaxVisitor, TaxHouse, CountTaxes };
enum EBudget : int { BudgetSchool, BudgetHealth, BudgetSafety, BudgetWorks, BudgetWelfare, BudgetTourism, CountBudgets };
enum EDollar : int { DollarGuests, DollarExport, DollarTransit, DollarHome, DollarAid, DollarFuel, DollarFood, DollarGoods, DollarBuild, DollarKeep, DollarExperts, DollarDebt, DollarFlight, DollarSwap, DollarInvest, DollarProfit, CountDollars };
extern const TCHAR* TaxNames[CountTaxes];
extern const TCHAR* BudgetNames[CountBudgets];
extern const TCHAR* DollarNames[CountDollars];
extern const int TaxMost[CountTaxes];
int TaxOf(const FSim& G,int Tax);
bool SetTax(FSim& G,int Tax,int Value);
int BudgetOf(const FSim& G,int Budget);                      // percent
bool SetBudget(FSim& G,int Budget,int Percent);
double CourseOf(const FSim& G);                              // our money for one dollar
int Foreign(const FSim& G,int Tens);                         // our money in dollars
int AtHome(const FSim& G,int Dollars);                       // dollars in our money
// A price in both purses, tens of our money and tens of dollars.
struct FCost {int Yuan=0,Dollars=0;};
double AbroadShare(int Kind);                                // how much of a building comes by ship
FCost CostOf(const FSim& G,int Kind,int Tens);               // a sum from the table of buildings, at today's prices
void MoveDollars(FSim& G,int Why,int Dollars);               // the dollar purse alone
void EarnDollars(FSim& G,int Ledger,int Why,int Dollars);    // Surrender decides how much of it ends up in the treasury, under Ledger
bool SpendDollars(FSim& G,int Why,int Dollars);              // false and nothing happens when there are not enough
int Across(FSim& G,int Ledger,int Tens);                     // FSim::Change asks this first: moves the dollar part of a booking and says how much that was
bool SwapDollars(FSim& G,int Dollars);                       // sells dollars for our money
int SellDollarsYield(const FSim& G,int Dollars);             // tens of our money these dollars bring
double CustomsKept(const FSim& G,int Tariff);                // share of the customs that is really paid, the rest is smuggled past
int BuyDollarsLimit(const FSim& G);                          // tens of dollars the market can offer today
int BuyDollarsCost(const FSim& G,int Dollars);               // tens of our money needed to buy these dollars
bool BuyDollars(FSim& G,int Dollars);                        // buys dollars on the market with our money
void CloseTreasuryEvening(FSim& G);                          // settles exchange rate, inflation and dollar books after all evening flows
bool SetSurrender(FSim& G,int Percent);
bool PrintMoney(FSim& G,int Tens);
bool SetPeg(FSim& G,bool On);
bool SetInterest(FSim& G,int Rate);
double BudgetFactor(const FSim& G,int Kind);                 // on the upkeep of a building, by the department it belongs to
int DepartmentOf(int Kind);                                  // Tide::EBudget, -1 = none
struct FLevies {int Customs=0,Public=0,Fuel=0,Laws=0;}; // tens, Fuel in dollars. What the laws cost is booked by IslandPolitics.cpp. Taxes on pay and trade are in BillOf, see IslandOutlook.h
FLevies LeviesTonight(const FSim& G);
double WageAsked(const FSim& G);                    // tens a day that people think is fair, more in a richer country
bool SetWage(FSim& G,int Tens);                      // what the state pays an unskilled hand
double Inflation(const FSim& G,int Days=28);                 // of the last weeks, 0.02 = two percent
double Overheat(const FSim& G);                                // how much faster than comfortable money is made, 0 = calm
double RealWage(const FSim& G,const FTILand& L);    // what a day of work buys, 1 = as on the first day
}
