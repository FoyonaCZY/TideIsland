#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class UMaterialInterface;

// Looking into a building: the roof and the walls towards the camera come off, and behind them people work, queue, eat and sleep.
//   IslandInside.cpp          takes the house apart, moves the parts, clears the view
//   IslandInsideKit.h         what the rooms are made of, and which files draw them
//   IslandInside_People.cpp   who stands where and what goes over the counter
namespace Harbor
{
bool HasInside(int Kind);                      // there is something to see in this kind of building
void LookInside(AIslandCaptain& P,int Place);  // open this one, and close the one that was open. 0 = close
double Opened(int Place);                      // 0 shut to 1 open, eased
// The camera on an open building. Cover is the part of the screen on the right that a panel hides: the building stands in the middle of the rest.
bool InsideView(const AIslandCaptain& P,int Place,double Cover,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov);
}
// For the scene, the crowd and the effects. All of this is cheap while nothing is open.
namespace Tide::Inside
{
int Watched();                                 // the place somebody asked to look into, 0 for none
bool Bare(int Place);                          // its roof is off, or it had to make way for one whose roof is off: no steam, no blinking sign
UMaterialInterface* Coat(int Place);           // what a house wears while it dissolves. Null: its own
bool Veiled(const FVector2D& Tile);            // whoever stands here is on the lot of a house that had to make way
bool Roofed(const FVector2D& Tile);            // inside the walls of an open room
double Shrink(const FVector2D& Tile);          // people are drawn a little smaller around an open room: the figures of the town have large heads, and rooms are real rooms
}
