#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class FJsonObject;

namespace Tide
{
// Scripted review shots: -TideReel=<spec.json> -TideReelOut=<directory>.
// Every shot can stage a scene, open a page, replay input and record single
// frames or evenly spaced sequences on a fixed 30 Hz clock. QA builds only.
bool ReelActive();
void RunReel(AIslandCaptain& Captain);
void ReviewSound(AIslandCaptain& Captain,const FJsonObject& Shot,int Tick,int Taken); // IslandSoundReview.cpp: records the mix of a shot that asks for it
}
