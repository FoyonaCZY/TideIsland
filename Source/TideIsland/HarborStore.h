#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;

// The page of a shop: the shop itself stands open on the left, a slim panel on the right holds what can be changed, and a row
// of round pictures along the bottom leads to the others.
namespace Harbor
{
void StoreScreen(AHarborHUD& UI);
void StoreTick(AIslandCaptain& P);   // lifts the roof of the shop on the page, and puts it back
bool StoreCamera(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov);
}
