#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// The island from above, the real one. Filters put signs on the roofs: takings, moods, empty posts, empty shelves, noise.
// Wheel and drag move the view, a click on a roof goes there, a click on the ground walks there.
namespace Harbor
{
bool AtlasPages(AHarborHUD& UI,EPage Page);
bool AtlasCommand(AIslandCaptain& P,FName Id,int A,int B);
void AtlasTick(AIslandCaptain& P,double Dt);
void AtlasCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
bool BackToMap(AIslandCaptain& P); // a building or a person that was opened on the map leads back to it
}
