#pragma once
#include "CoreMinimal.h"

struct FTIPlace;
namespace Tide
{
struct FSim;
// Standing in at a counter for one hour: a minute of orders, burners and timing. Pure rules, no drawing. Lives with the captain, never in a save.
struct FRushGuest
{
    int Id=0,Look=0;TArray<int> Wants;TArray<bool> Got; // menu slots
    double Patience=1,Left=1,Born=0,Gone=-1;            // seconds. Gone: when they walked off
    bool Happy=false;int Paid=0,Tip=0;                  // yuan
    int Open()const{int N=0;for(bool B:Got)N+=!B;return N;}
};
struct FRushBurner {int Slot=-1;double T=0,Need=1;bool Hit=false;double Flash=0;};
struct FRushReady {int Slot=-1;double Left=0;bool Golden=false;};
struct FRushNote {enum EKind {Money,Golden,Waste,Walkout,Serve,Miss,Combo} Kind=Money;double Born=0;int Guest=-1,Burner=-1,Value=0;};
// The people at the next stalls in the contest: a steady hand, a flourish now and then.
struct FRushRival {const TCHAR* Name;int Face;double Goal,Sway;int Points(double Clock)const;};
struct FRush
{
    TArray<FRushRival> Rivals;       // only in the barbecue contest
    bool Contest()const{return Rivals.Num()>0;}
    int Points()const{return Served*3+Goldens;}
    int Rank()const{int N=1;for(const auto& One:Rivals)N+=One.Points(Clock)>Points();return N;}
    static constexpr double Length=60,CountIn=3;
    double Window=.76;               // the golden part of a ring starts here
    static constexpr int Places=5,Shelf=3;
    int Place=0,Kind=-1,Stage=0;     // 0 off, 1 counting in, 2 playing, 3 finished
    double Clock=0,Next=0;
    TArray<int> Menu;                // products
    TArray<double> Make;             // seconds per product
    TArray<FRushBurner> Burners;
    TArray<FRushReady> Ready;        // finished and not needed yet
    TArray<FRushGuest> Line;         // index = place at the counter. Id 0 = free
    TArray<FRushNote> Notes;
    double Pace=1;                   // how quickly people arrive, grows with practice
    int Served=0,Lost=0,Wasted=0,Combo=0,Best=0,Goldens=0,Sales=0,Tips=0,LastId=0;
    TArray<int> Sold;                // portions per menu slot
    FRandomStream Dice;
    bool Busy()const{return Stage==1||Stage==2;}
    double Left()const{return FMath::Max(0.,Length-Clock);}
    int Stars()const;                // 0 to 3
    void Tick(double Dt);
    bool Start(int Slot);            // put something on
    bool Hit();                      // catch a ring in its golden part
private:
    void Hand(int Slot,bool Golden,int Burner);
    void Arrive();
};
bool CanStandIn(int Kind);
bool OpenRush(FSim& G,int Place,FRush& R);  // checks energy and the shop, then counts in
bool OpenContest(FSim& G,FRush& R);         // the barbecue contest of the beer festival
struct FRushPay {int Tips=0,Sales=0,Speed=0;};
FRushPay CloseRush(FSim& G,FRush& R);       // money, rating and faster service for the next hour
}
