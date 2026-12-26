#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;

// A new game: the new owner stands on the pier the way they are going to look, a panel on the right holds the few choices.
namespace Harbor
{
void ShuffleName(AIslandCaptain& P);           // another name for the country
void ShuffleFlag(AIslandCaptain& P);
bool TypeName(const FString& Text);             // with keys, as a hand would do it. For the tryout
void StartScreen(AHarborHUD& UI);
bool StartView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov);
void StartTick(AIslandCaptain& P);   // puts the figure in its place, turned to the camera
}
