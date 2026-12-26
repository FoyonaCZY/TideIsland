#pragma once
#include "IslandClay.h"

// Fish, shellfish and what else comes up on a hook. Every model is built once: straight, 100 long, nose at +X, back at +Z.
// DrawFish bends it: the body swings, fins, legs and arms move by themselves.
namespace Tide::Clay
{
struct FFishPose
{
    double Swim=0;      // phase of the tail in radians
    double Wave=1;      // how much the body swings, 0 = still
    double Curl=0;      // radians from nose to tail, sideways
    double Arch=0;      // radians from nose to tail, up and down. Positive: nose and tail hang
    double Fins=0;      // phase of fins, legs and arms
    double Puff=0;      // the puffer blows itself up
    bool Fine=true;     // false for the school, small windows and whatever is far away
};
void DrawFish(Batch& M,int Species,const FTransform& At,double Size,const FFishPose& Pose={}); // Size is the length in cm. In the frame of M
FBox FishBulk(int Species);              // of the straight model, 100 long
bool LiesFlat(int Species);              // flounder, skate, crab and the like show their back, not their side
TArray<FIntPoint>& FishExhibit();         // species and length of what the windows of the aquariums show, empty = a few usual ones
void WarmFish(int Species);              // builds both versions now instead of at the first look
}
