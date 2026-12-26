#pragma once
#include "IslandSim.h"

// Questions the interface asks about what the simulation is going to do. They only read. IslandOutlookTests.cpp plays days
// and checks that every answer comes true, so a rule that changes elsewhere shows up there.
namespace Tide
{
// One evening of one island, tens. People: what every resident is left with, in the order of FTILand::People.
struct FBill {int Upkeep=0,Wages=0,Rent=0,Income=0,Trade=0,Ground=0,Experts=0;TMap<int,int> Homes,Paid;TArray<int> People;}; // Homes: rent for private landlords by place. Paid: wages by private place. Trade and Ground are what yesterday suggests
FBill BillOf(const struct FSim& G,const FTILand& L);
int TicketsTonight(const struct FSim& G,int Island);
enum class EHold : uint8 {None,Works,Closed,Staff,Power,Water,Stock,Room,Road,Wind,Dirty}; // why the next batch will not happen
struct FRunPlan
{
    int Hour=0;                 // work starts at this hour
    bool Today=true;            // still to come today, else tomorrow
    int Recipe=-1,Item=-1;
    int Each=0;                 // one batch makes this many
    int Runs=0;                 // batches with the hands, the stock and the room there are now
    int Most=0;                 // batches at this level when nothing is missing
    int Lack=-1;                // the item that is missing
    int Travel=0;               // hours on the road to the warehouse
    int Depot=0;                // the warehouse it goes to
    int Fee=0;                  // seeds per batch, tens of yuan
    int Ordered=0;              // tens of dollars for what has to come by ship
    EHold Hold=EHold::None;
    int Qty()const{return Runs*Each;}
};
bool Makes(int Kind);                                                  // turns out goods once a day
int RunHour(int Kind);
FRunPlan PlanRun(const FSim& G,const FTILand& L,const FTIPlace& B,bool Now=false); // Now: this very hour, the way production asks
int FarmYield(const FSim& G,const FTILand& L,int Kind,int Crop,int Day,int Air);
int Crews(const FSim& G,const FTILand& L);                             // sites worked on at the same time
struct FSiteEnd {int Day=0,Hour=0,Ahead=0;};                           // Ahead: sites the crews go to first
FSiteEnd DoneAt(const FSim& G,const FTILand& L,int Place);
double RentFor(const FTILand& L,const FTIPlace& Home);                    // for one grown-up
int RentOf(const FTILand& L,const FTIPerson& R);                       // tens of yuan, due every evening
int Nudge(int Kind);                                                   // what a building does to the lots within three tiles
int WaterUse(const FSim& G,const FTIPlace& B);                         // what FSim::Utilities counts for it
// What is collected and paid when the books close at ten, with everything as it is now. All islands, tens of yuan.
struct FEvening {int Rent=0,Tickets=0,Wages=0,Upkeep=0,Interest=0,Dollars=0;int Net()const{return Rent+Tickets-Wages-Upkeep-Interest;}}; // Dollars: what the evening takes out of the other purse
FEvening Tonight(const FSim& G);
// Everybody who has a use for an item on this island.
enum class EUser : uint8 {Order,Favour,Project,Recipe,Counter,Site,Wish};
struct FUser
{
    EUser Who=EUser::Wish;
    int Kind=-1;       // the building, for Recipe and Counter
    int Out=-1;        // the item it becomes, or the product it is sold as
    int Qty=0;         // wanted once, or used up in a day
    int Id=0;          // order index, person or project
    bool Here=true;    // the building stands and sells it
};
TArray<FUser> UsersOf(const FSim& G,const FTILand& L,int Item);
int KeepBack(const FSim& G,const FTILand& L,int Item);                 // what all of them need in the next three days
// Rubbish and dirty water of a day, measured in people.
struct FRubbish
{
    int Residents=0,Guests=0,Works=0,Made=0,Taken=0; // Made: all three together, less what the law saves
    int Piles()const{return FMath::Clamp((Made-Taken)/9,-16,14);} // what it adds to the heap over night
};
FRubbish RubbishToday(const FSim& G,const FTILand& L);
}
