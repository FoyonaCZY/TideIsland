#pragma once

#include "CoreMinimal.h"
#include "IslandData.h"

namespace Tide {struct FSim;}
namespace Tide::Clay
{
struct Batch;
// Stage 0 is the building site, 1 to 3 the finished phases. Location is WorldAt(Island, cell, 2), or zero for a picture.
void CommunityLandmark(Batch& Mesh,FVector Location,int Id,int CompletedStage,bool Funded,int HoursRemaining,int SeasonIndex);
// The projects standing on an island as places, so that lamps, smoke, moving parts and see-through treat them like any
// building: Kit::LifeOf, Kit::DrawBlinks, Kit::Moving and Kit::HidesBehind take what this returns. Turn is always 0.
TArray<FTIPlace> Landmarks(const FSim& Sim,int Island);
}
