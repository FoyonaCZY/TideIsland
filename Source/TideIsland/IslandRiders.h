#pragma once
#include "IslandClay.h"
#include "IslandPose.h"

class UIslandCrowd;

// People who travel on something or live on the water: riders, crews, ferry passengers, swimmers. They are figures of the common
// crowd (IslandCrowd.h), so they look and move like everybody else. Nobody here exists in the simulation.
namespace Tide::Clay::Fleet
{
// A guest of this kind (EGuestType) with their own face and clothes. The same seed always gives the same person.
Folk::FLook Cast(int Type,int Seed,int Member=0);
// Puts both hands somewhere, given in cm from the feet with +X ahead and +Y to the right, whatever the body is doing.
void Hands(Folk::FPose& Pose,const Folk::FLook& Look,const V& Left,const V& Right,double Grip=1);
struct FRide
{
    V Seat;                             // feet for somebody standing, floor below the seat for somebody sitting. In the space of the craft
    double Yaw=180;                     // crafts point at local -X
    Folk::EAct Act=Folk::EAct::Idle;
    double High=0;                      // seat above its floor
    V Bar=V::ZeroVector;                // handlebar, Y is half the distance between the hands
    double Lean=0,Wide=0;               // leans forward, feet apart
};
void Ride(UIslandCrowd* Crowd,int Member,const Folk::FLook& Look,const FTransform& Craft,const FRide& How,double Time);
// Walks along a line in world space. Gone is the way behind them in cm, Pace how fast it grows. False once they have arrived.
bool Stroll(UIslandCrowd* Crowd,int Member,const Folk::FLook& Look,TArrayView<const V> Way,double Gone,double Pace,bool Luggage=false);
}
