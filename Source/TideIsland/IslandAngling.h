#pragma once
#include "CoreMinimal.h"
#include "IslandFishing.h"

namespace Tide
{
// One outing with the rod: aim and throw, watch the float, fight, land. Pure rules, no drawing.
// It lives with the captain and never goes into a save. AnglingStep ties it to the simulation: bait, energy, dice, records.
// Places are in tiles, angles in radians in the plan of the island, heights in cm.
struct FAngleHand                        // what the player does in this step
{
    bool Hold=false,Press=false;         // the one button: load, strike, reel. Press only in the step it went down
    double Lean=0;                       // -1 left .. 1 right: keys turn the aim, in a fight the rod leans
    bool Pointed=false;double Way=0;     // the pointer aims this way
};
enum class EAngle : uint8 {Off,Walk,Ready,Load,Fly,Wait,Fight,Haul,Show};
enum class EMiss : uint8 {None,Early,Late,Snapped,Slack,Sand,Recalled};
struct FAngleNote                        // something to hear, see or feel right now
{
    enum EKind : uint8 {Throw,Plop,Nudge,Bite,Strike,Run,Leap,Splash,Dash,Tired,Haul,Miss,Landed} Kind=Throw;
    double Born=0;FVector2D At=FVector2D::ZeroVector;double Much=0;
};
struct FShade                            // a fish under the surface while the float lies out
{
    enum EDo : uint8 {Pass,Come,Look,Nudge,Bite,Flee} Do=Pass;
    int Species=0;bool Real=false;
    FVector2D At=FVector2D::ZeroVector;double Way=0,Size=40,Swim=0,Seen=0; // Size in cm, Swim is the phase of the tail, Seen 0..1
    FVector2D From=FVector2D::ZeroVector,Knee=FVector2D::ZeroVector,To=FVector2D::ZeroVector;
    double Since=0,Long=1,Orbit=0,Radius=.6,Pace=.3;
};
struct FAngling
{
    static constexpr double Snap=.80,Loose=1.6,Swing=1.05;       // seconds above the limit, seconds without tension, seconds to full power
    EAngle Stage=EAngle::Off;
    double Clock=0,Since=0,Time=0;       // seconds of this outing, seconds in this stage, clock of the world for the schools
    // Where
    int Island=0,Rod=0;double Room=0;    // Room is EBonus::FishRoom
    bool Novice=false;                   // the first fights are kinder
    FIntPoint Spot=FIntPoint::ZeroValue;
    FVector2D Start=FVector2D::ZeroVector,Stand=FVector2D::ZeroVector;bool Pier=false;
    double Sea=0,Aim=0,Loaded=0,Power=0; // Sea: the best way out. Power 0..1
    // Water around the stand: where it begins and ends along rays, fanned out around Straight. Port and Starboard limit the aim.
    static constexpr int Rays=61;static constexpr double Fan=1.5;
    double Straight=0,Port=-1.15,Starboard=1.15;float Begins[Rays]={},Stops[Rays]={};
    FVector2D Target=FVector2D::ZeroVector,Float=FVector2D::ZeroVector;
    double Flight=.7;uint8 Water=0;
    double Dip=0,DipSpeed=0;bool Under=false;double Window=.7,Gone=0; // the float: cm below its place. Under: strike now
    // Who is down there
    FHooked Fish;TArray<FShade> Shades;int Nudges=0;double Snag=0;
    // The fight
    double Far=1,Side=0,SideSpeed=0,Deep=.4,High=0,HighSpeed=0,Lean=0;
    double Tension=.4,Effort=0,Strain=0,Slack=0,Tired=0,Strong=1,Stamina=12;
    double Dug=0;                        // seconds reeled against a run: the longer, the harder it pulls
    bool Running=false,Stuck=false,Leaping=false,Airborne=false,Reeling=false;
    double Left=0,Whole=1,Pull=.2,Turn=0,Depth=.3; // the phase the fish is in
    int Dashes=0,Leaps=0;bool Quick=false;double WorstStrain=0,WorstSlack=0;
    FVector2D FishAt=FVector2D::ZeroVector;double FishWay=0,FishSwim=0;
    // How it ended
    EMiss Miss=EMiss::None;double MissAt=-9;
    FLanded Got;
    TArray<FAngleNote> Notes;
    FRandomStream Dice;
    bool Armed=false;                    // the button has been up since the last thing ended
    // For AnglingStep: happened in this step
    bool Threw=false,Fell=false,Struck=false,Ended=false,Hauled=false;

    double Longest()const{return 2.45+.2*Rod+(Pier?.35:0.);} // a pier stands further out
    void Survey(const FTILand& L,double Out);
    double Edge(double Angle)const;      // tiles to the water in this direction, -1 = none
    double End(double Angle)const;       // tiles until that water is over
    double Open(double Angle)const;      // how much of it there is around this direction
    FVector2D Along(double Angle,double Tiles)const{return Stand+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Tiles;}
    FVector2D Reach(double Much)const;   // where a throw with this power comes down
    FVector2D Place()const;              // where the boss stands, walking up to the water included
    double SnapsAfter()const{return Snap+.12*Rod+.5*Room;}
    double SlipsAfter()const{return Loose+.15*Rod+.6*Room;}
    double Force()const{return FMath::Max(0.,Effort)*Strong;} // how hard it pulls just now
    bool GiveLine()const{return Leaping||Airborne||(Running&&!Stuck&&Force()>.46);} // what an old hand would do
    int Rating()const{return Quick&&WorstStrain<.35&&WorstSlack<.9?2:1;}
    bool Busy()const{return Stage>=EAngle::Fly&&Stage<=EAngle::Haul;}
    void Say(FAngleNote::EKind Kind,FVector2D At=FVector2D::ZeroVector,double Much=0){Notes.Add({Kind,Clock,At,Much});}
    void Go(EAngle Next){Stage=Next;Since=0;}
    void Bring(FHooked Hooked);          // the float lies in the water and this will take the bait
    void Tick(double Dt,const FAngleHand& Hand);
private:
    void Watch(double Dt,const FAngleHand& Hand);
    void Struggle(double Dt,const FAngleHand& Hand);
    void NextPhase(bool First=false);
    void Lose(EMiss Why);
    void Scatter();
};
bool BeginAngling(FSim& G,FAngling& A,FIntPoint Spot,double Time);         // walks up to the water. Says why not
void AnglingStep(FSim& G,FAngling& A,const FAngleHand& Hand,double Dt);    // one frame of it
void AgainAngling(FAngling& A);                                            // the card is dealt with, rod in hand again

// Somebody who plays by himself, for the tests and for review pictures.
struct FAngler
{
    enum EKind : uint8 {Careful,Sloppy,Careless,Hasty,Idle} Kind=Careful; // Sloppy is somebody who has understood it but looks at his phone
    double React=.24,Wish=.7;            // seconds until he sees something, how far he throws
    bool Leans=false;                    // works the rod against the runs
    FAngleHand Play(const FAngling& A,double Dt);
private:
    struct FSeen {double At=0,Tension=0,Turn=0;bool Under=false,Give=false,Dipped=false;};
    TArray<FSeen> Seen;double Clock=0;bool Down=false;
};
}
