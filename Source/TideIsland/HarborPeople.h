#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;

// The people who live here: everybody at a glance, one person beside the world, and talking to them.
namespace Harbor
{
bool PeoplePages(AHarborHUD& UI,EPage Page);
bool PeopleCommand(AIslandCaptain& P,FName Id,int A,int B);
void PeopleCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
void PeopleTick(AIslandCaptain& P);
void BackToPeople(AIslandCaptain& P); // the list as it was, with the person on it
}
