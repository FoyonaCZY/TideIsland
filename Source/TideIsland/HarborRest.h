#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// Taking a break: the pause menu in front of the town seen from the air, the saves with a picture of the town in each,
// and the short questions in between.
namespace Harbor
{
bool RestPages(AHarborHUD& UI,EPage Page);
bool RestCommand(AIslandCaptain& P,FName Id,int A,int B);
void RestCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
void PictureOfTown(AIslandCaptain& P,int Slot); // goes next to the save that was just written
}
