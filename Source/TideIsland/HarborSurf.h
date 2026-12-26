#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
namespace Tide {struct FParty;}

// The surfing contest on screen. The rules are in IslandSurf.h, the shape of the wave in IslandBreaker.h. This puts both on the sea
// off the festival beach: the boss on the board, lens, spray, standings, judges. HarborParty.cpp calls it for GameSurf.
namespace Harbor
{
void BeginSurf(AIslandCaptain& P);                                   // the heat is on: picks the water
void SurfKeys(AIslandCaptain& P,class APlayerController& PC,bool Left); // while it counts in or runs
void SurfHand(AIslandCaptain& P,double Dt,bool Auto);                // before the rules move on: what the player wants. Auto: somebody plays by himself, for pictures
void SurfTick(AIslandCaptain& P,double Dt);                          // after the rules have moved on, every frame, on the card as well
void SurfScreen(AHarborHUD& UI,const Tide::FParty& R);
void SurfCast(AIslandCaptain& P,double Time);                        // every frame, also when nobody surfs: clears up
void SurfLens(AIslandCaptain& P);                                    // takes over the camera while the contest is on
void SurfSkill(double Slow);                                         // for pictures: how good that somebody is
}
