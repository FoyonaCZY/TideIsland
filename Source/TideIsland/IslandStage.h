#pragma once
#include "CoreMinimal.h"
#include "IslandBuildKit.h"
#include "IslandPose.h"

class ACoastalScene;
class AIslandCaptain;
class UIslandStreets;
struct FTIPerson;
struct FTIGuest;
struct FTIPlace;

// Everybody's director. The simulation only knows tiles, jobs and queues. Here that turns into people who keep to the pavement,
// stand in line, sit on the chairs that are really there, stay behind their counter, turn to whoever they talk to.
// Nothing in here changes the simulation. Drawing is in IslandCrowd.cpp, poses are in IslandPose.cpp, clothes in IslandLooks.cpp.
struct FIslandStage
{
    using P=Tide::Clay::P;
    using V=Tide::Clay::V;
    using EAct=Tide::Folk::EAct;
    using EHold=Tide::Folk::EHold;
    using EUse=Tide::Clay::Kit::EUse;

    struct FSeat {P At;double Yaw=0,High=44,Floor=6;EUse What=EUse::Chair;int64 By=0;double Lintel=0;}; // tiles, world yaw. High is the seat above its floor, Lintel the top of the window somebody works behind
    struct FLot                                          // what is known about one place, read from the finished building
    {
        uint32 Key=0;int Kind=0;FTransform Root;Tide::Clay::Kit::FYard Yard;
        TArray<FSeat> Seats,Posts,Tables;                // to sit on, to work at, and where a waiter stands at each table
        TArray<FSeat> Rim;                               // flower beds: five places to stand along each side, looking in
        TArray<P> Line,Open;                             // queue from the counter outwards, free ground in front
        P Door=P::ZeroVector;double DoorYaw=0;           // yaw looks into the building
        bool Walls=false;
        // While the roof is off, see IslandInside_People.cpp
        bool Bare=false;TArray<FSeat> Browse;            // Posts, Seats and Line are those of the real room. Browse: where one stands and looks at things
        TArray<TArray<EAct,TInlineAllocator<4>>> Duties,Pastimes; // what they do there, one list per post and per Browse
        TArray<P> Way;P Take=P::ZeroVector;double Head=0,TakeYaw=0,Busy=0,Sale=-99; // Way: from the middle of the room out to the street. Take: where things are handed over. Busy: until when the counter is, Sale: since when
        int Place=0,Gives=0;                             // Gives: the post that hands things over

        FBox2D Hall=FBox2D(ForceInit);                   // lot space, inside the walls
        bool Within(const P& At)const{const V Q=Root.InverseTransformPosition(V(At.X*Tide::Unit,At.Y*Tide::Unit,0));return Hall.bIsValid&&Hall.IsInside(P(Q.X,Q.Y));}
    };
    struct FBody
    {
        int64 Key=0;int Seed=0,Face0=-1;                 // Face0: which portrait, looked up once
        // Walking
        P At=P::ZeroVector,Flow=P::ZeroVector,Aside=P::ZeroVector;TArray<P,TInlineAllocator<12>> Trail;
        double Yaw=0,Way=0,Speed=0,Cruise=430,Phase=0,Feet=0,Shuffle=0,Bank=0;
        P Stood=P(1e9,1e9);double Ground=0;              // where the ground was last measured
        P Said=P(1e9,1e9);double Heard=0;                // last position from the simulation, and when
        // Doing
        EAct Now=EAct::Idle,Then=EAct::Idle;double Began=0,Face=1e9;
        P Goal=P(1e9,1e9);double Lintel=0;               // Lintel: works behind a low window and must still be seen through it
        bool Sits=false;FSeat Seat;double Down=0;        // wants to sit, where, and how far down already
        EHold Hand=EHold::None,Other=EHold::None;double Snack=0; // right and left hand while out and about, and until when
        int Link=0;double Lead=0;                        // holds hands on this side (-1 left, 1 right). Lead: 1 child reaching up
        int64 Mate=0;double Meet=0;                      // who they are talking to
        bool Away=false,Held=false;double Size=0;        // gone through a door, and how much of them is there. Held: stands in the crowd of a festival, which draws them
        bool Blue=false;                                 // wants to leave the island
        bool Sour=false;                                 // waited for nothing
        int Nook=-1,Stop=-1;                             // which Browse place of an open room, and the how manyth stop on the way round
        bool Case=false,Put=false;P PutAt=P::ZeroVector;double PutYaw=0,PutSize=0; // has a suitcase with them. Put: it stands next to them right now
        // Looking like
        Tide::Folk::FLook Look;uint32 Dress=MAX_uint32;double Pop=0;
        Tide::Folk::FPose Shown,Left;double Ease=0;
        double Small=1;bool Dry=false;                   // see Inside::Shrink. Dry: stands in an open room, no umbrella up
        double Height()const{return Look.Tall*Small;}
    };
    struct FParty
    {
        FBody Head;                                      // walks where the simulation says
        TArray<FBody> Who;TArray<P> Past;                // members, and where the head was, newest first
        int State=-1,Place=0,Kind=-1;double Since=0;int Seen=0;
        EHold Bought=EHold::None;double Until=0;
        bool Stays=false,Luggage=false;                  // has a bed here, and still pulls the suitcase
        int Spot=-1;                                     // first place along a flower bed
        double Robbed=-9;                                // when a gull took their snack
        double Cross=-99,Served=-99;int Product=-1;bool Given=false; // Cross: left a queue with nothing. Served: when their turn at an open counter comes, and what they get
    };

    void Run(ACoastalScene& Scene,AIslandCaptain& Captain,double Dt);
    void Rob(int Guest){if(auto* T=Parties.Find(Guest)){T->Bought=EHold::None;T->Robbed=Time;}}
    void Clear(){Lots.Reset();Residents.Reset();Parties.Reset();Boss=FBody();Boss.Key=1;}
    TMap<int,TUniquePtr<FLot>> Lots;
    TMap<int,FBody> Residents;
    TMap<int,FParty> Parties;
    FBody Boss;
    bool Alone=false;                                    // review: a line-up is on, everybody else stays out of the picture
private:
    FLot* Lot(const FTIPlace& B);
    const FLot* Under(const P& At)const;
    double Floor(const P& At)const;
    double Paving(const P& At)const;                     // pavement or asphalt above the terrain
    void Route(FBody& B,const P& To,const FLot* L)const;
    void Go(FBody& B,const P& To,double Face,EAct Act,const FLot* L=nullptr);
    bool Sit(FBody& B,FLot& L,EAct Act,const P* Near=nullptr,int Only=-1); // Only: one kind of seat
    bool Nap(FBody& B,FLot& L);                          // a whole bench
    void Inside(FBody& B,const FLot* L);                 // in through the door
    void Helpers();                                      // who clears up after the storm
    int Stretch(const FLot& L,const P& From,int Count,int64 Own)const; // free places next to each other along a flower bed
    void Stand(FBody& B);
    void Move(FBody& B,double Dt);
    void Follow(FBody& B,const P& To,double Speed,double Dt);
    void Settle(FBody& B,double Dt);
    void Perform(FBody& B,double Dt)const;
    void Resident(const FTIPerson& R,FBody& B,int Rank,double Dt);
    void Guests(ACoastalScene& Scene,double Dt);
    // An open room: IslandInside_People.cpp
    void Fit(const FTIPlace& Place,FLot& L)const;        // seats, posts and queue of the room instead of what one guesses from outside
    void Attend(const FTIPerson& R,FBody& B,int Rank,FLot& L);
    bool Visit(FParty& T,FBody& B,int I,int N,const FTIGuest& Q,FLot& L);  // false: they are not in the room, everything as usual
    bool Depart(FBody& B,double Dt);                     // true while they are still on their way to the door
    void Player(ACoastalScene& Scene,double Dt);
    void Chatter();
    void MakeWay(TArrayView<FBody*> All,double Dt);
public:
    void Report()const;
    void Fill(ACoastalScene& Scene);                     // review: every seat, post and queue taken, see Tide.Full
    void Near()const;                                    // review: what can be used around the boss, into the log
private:
    double Cost[4]={0,0,0,0};                            // smoothed ms: residents, guests, bodies, hand-over
    const AIslandCaptain* Captain=nullptr;const UIslandStreets* Streets=nullptr;
    TArray<int> Plots;                                   // place id per tile
    double Time=0,Talked=0,Breath=1,Lee=25.8;            // Breath: how hard it blows just now, Lee: heading of the wind
    int Island=0,Weather=0,Season=0,Minute=0,Beat=0;bool Snows=false;   // Snows: the showers are snow
    bool Calm=false,Shut=false,Storm=false;double ShutAt=-99; // Shut: a typhoon, nobody is outside. Storm: it is the day it comes ashore
    TMap<int,int> Sweeps;                                // resident id, thing left behind by the storm
};
