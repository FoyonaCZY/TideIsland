#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;}
namespace Tide::Clay {struct Batch;}
namespace Tide::Clay::Harbour {struct FShore;}

// The festival games on screen: a packing table, the front desk, fireworks over the sea, a stage on the water.
namespace Harbor
{
bool PartyCommand(AIslandCaptain& P,FName Id,int A,int B);
bool PartyPages(AHarborHUD& UI,EPage Page);
void PartyTick(AIslandCaptain& P,float Dt);
bool PartyKeys(AIslandCaptain& P,class APlayerController& PC,bool Left);          // true when the input is spent
bool PartyView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift);
void PartyCast(AIslandCaptain& P,double Time);
Tide::Clay::Harbour::FShore PartyShore(const Tide::FSim& G);                        // the stretch of beach it all happens on
}
