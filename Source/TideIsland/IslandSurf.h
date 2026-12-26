#pragma once
#include "CoreMinimal.h"

namespace Tide
{
struct FParty;
struct FSim;
// The surfing contest: one heat, three waves, each a little bigger. Pure rules, no drawing. Lives in FParty (IslandParty.h).
// Metres and seconds. Along runs along the crest, the way the ride goes, and the foam comes from behind.
// High is the place on the face of the wave: 0 the trough, 1 the lip.
struct FSurfHand
{
    bool Pointed=false;double High=.45;      // the pointer asks for this height, above 1 it is over the lip
    double Steer=0;                          // keys: -1 down .. 1 up, 0 goes on straight
    bool Press=false,Hold=false;             // the one button. Press only in the step it went down
};
struct FSurfPart                             // a stretch of the wave with a shape of its own
{
    enum EKind : uint8 {Steep,Tube,Ramp} Kind=Steep;
    double From=0,To=0,Phase=0;bool Told=false;
    double In=0,Rode=0;                      // tube: seconds under the lip, and how many of them at the right height
};
struct FSurfCue                              // something to hear, see or feel right now. Only those of the last Tick are kept
{
    enum EKind : uint8 {Near,Up,Passed,Snap,Launch,Land,Wobble,Cover,Spit,Told,Fall,Surface,Over,Cards,Set} Kind=Near;
    double Much=0;int What=0;
};
enum class ESpill : uint8 {None,Nose,Lip,Foam,Short,Far}; // too early, the lip came down on him, the foam caught him, turned too little, turned too far
struct FSurfCard {double Give[3]={0,0,0};double Mean()const{return FMath::RoundToDouble((Give[0]+Give[1]+Give[2])/3*10)/10;}};
struct FSurfRival {const TCHAR* Name;int Face;double Score;};
struct FSurfGame
{
    enum EDo : uint8 {Wait,Rise,Ride,Air,Under,Out};
    enum ETrick : uint8 {Turns,Jumps,Tubes,TrickCount};
    static constexpr int Waves=3;
    static constexpr double Ring=1.35,Perfect=.12,Fine=.30,Early=.95; // seconds: how long the ring takes to close, and how far off is still good
    static constexpr double Long=19.6,Stand=.60;                       // seconds: one wave, getting up
    static constexpr double Calm=2.,Handing=1.2;                      // seconds on his feet in which the board runs by itself, and in which the hand takes over bit by bit
    static constexpr double Room=.19;                                 // so much of the face on both sides of the best line is safe in a tube
    EDo Do=Wait;int Wave=0;
    FSurfHand Hand;                          // set before every Tick
    double Since=0,Due=3,Left=Long;          // seconds in this state, until the wave is under the board, of this wave
    double Along=0,Foam=-4,High=.9,Angle=0,Speed=0;                   // Angle in radians, up is positive. Speed in m/s
    double Above=0,Climb=0,Turn=0,Twist=0,Top=0;                      // in the air: metres above the lip, m/s, degrees, degrees per second, highest point
    double Settled=0,Took=0;                 // seconds on the wave since he got up, seconds since the hand first asked for something
    double Graze=0,Gain=0,Best=0,Deepest=0;  // seconds with the head in the lip. Points of this wave. Highest jump in m, longest tube in s
    bool Again=false,Neat=false,Boost=false,Primed=true;
    double Peak=-9,Deaf=0,Clock=0;
    double Worth[TrickCount+1]={};            // points of this wave by what they were for, the last one for standing close to the foam
    int Count[TrickCount]={},Falls=0,Missed=0,Stunts=0,Spins=0;
    ESpill Spill=ESpill::None;
    TArray<FSurfPart> Parts;
    TArray<FSurfCard> Cards;
    TArray<FSurfRival> Rivals;
    TArray<FSurfCue> Cues;

    double Tall()const{static constexpr double H[]={2.9,3.4,4.0};return H[FMath::Clamp(Wave,0,Waves-1)];} // metres from trough to lip
    double Arc()const{return Tall()*1.2+.5;}                          // the way up the face
    double Pace()const;                      // how fast the foam runs just now
    double Ahead()const{return Along-Foam;}
    double Own()const{return FMath::SmoothStep(Calm,Calm+Handing,Settled)*FMath::SmoothStep(0.,.45,Took);} // how much of the steering is his, 0..1
    double Fear()const{return Do==Ride?FMath::Clamp((2.4-Ahead())/1.7,0.,1.):0.;} // the foam is close
    const FSurfPart* Here(FSurfPart::EKind Kind,double At)const;
    const FSurfPart* Next(FSurfPart::EKind Kind)const;                // the one he is in or comes to
    double Eye(const FSurfPart& Tube)const;  // best height in this tube just now
    double Lift()const{return 3.3;}          // m/s upwards that carry him over the lip
    double Total()const{double Sum=0;for(const auto& C:Cards)Sum+=C.Mean();return Sum;}
    double Raw()const{return 10*(1-FMath::Exp(-FMath::Max(0.,Gain)/62.));} // what the wave is worth so far, 0..10
    int Rank()const{int N=1;for(const auto& One:Rivals)N+=One.Score>Total();return N;}
    int Stars()const{const int N=Rank();return N==1?3:N<=3?2:N==4?1:0;}
    void Say(FSurfCue::EKind Kind,double Much=0,int What=0){Cues.Add({Kind,Much,What});}
    void Go(EDo Next_){Do=Next_;Since=0;}
};
// Somebody who plays by himself, for the tests and for pictures. Slow .65 is quick, 1 usual, 1.9 slow.
struct FSurfer
{
    double Slow=1;bool Idle=false;
    FSurfHand Play(const FSurfGame& Q,double Dt);
private:
    FRandomStream Dice=FRandomStream(4711);
    double Clock=0,Look=0,Aim=.4,Goal=.4,Next=.4,Offset=0,Held=0,Wish=0;bool Chosen=false,Down=false,Flying=false;int Side=0;
};
FString SurfIssue(const FSim& G);            // why nobody surfs now, empty when it works
int SurfPrize(int Rank);                     // yuan
}
