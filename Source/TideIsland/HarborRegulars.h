#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;struct FLauncher;}

// Regular guests on screen: the face over their head, the talk with them, and the page with everybody you know.
namespace Harbor
{
bool RegularPages(AHarborHUD& UI,EPage Page);
bool RegularCommand(AIslandCaptain& P,FName Id,int A,int B);
bool RegularLauncher(const Tide::FSim& G,Tide::FLauncher& Out);
void RegularSigns(AHarborHUD& UI);
void RegularTick(AIslandCaptain& P,float Dt);
void RegularCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
bool MeetRegular(AIslandCaptain& P,int Who);  // walks the last steps when they have moved on, then starts talking
bool TalkingTo(const AIslandCaptain& P,int Who);
}
