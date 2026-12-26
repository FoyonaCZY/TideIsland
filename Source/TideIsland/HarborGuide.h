#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
struct FTIPerson;

// How somebody new finds their way: a walk round the figures and controls of a page the first time it is opened, a card that says
// how things stand. It explains, it never asks for anything to be built.
namespace Harbor
{
bool GuideCommand(AIslandCaptain& P,FName Id,int A,int B);
void GuideTick(AIslandCaptain& P,float Dt);
void GuideOverlay(AHarborHUD& UI);            // over every page
bool GuideCard(AHarborHUD& UI,double Right,double& Down);  // the card at the top right. True while it is unfolded
void MatterRows(AHarborHUD& UI,double Right,double& Down,int Most); // what else is the matter
bool Guiding(const AIslandCaptain& P);
bool Touring(const AIslandCaptain& P);        // a page is being gone through right now
int TourStop();                               // the stop it is at
void TourButton(AHarborHUD& UI,double X,double CY); // a question mark that goes through the page again, if there is anything to go through
bool Watched(const AIslandCaptain& P);        // a real game with the help switched on, pages may hide what has no use yet
bool GuideBelow(const AIslandCaptain& P);     // something stands at the bottom of the screen, other hints stay away
double GuidePace(const AIslandCaptain& P);    // how fast the clock may run, 0 = it waits
void Arrive(AIslandCaptain& P);               // a new owner gets off the boat
#if TIDE_TOOLS
FString GuideBot(AIslandCaptain& P,AHarborHUD& UI); // opens what the card mentions and reads it, and builds nothing at all
FString GuideSays();
int LostStops();                              // stops whose label was not on the page
#endif
double ArrivalRate();                         // how fast the lens follows while it goes up from the pier, 0 = as usual
double ArrivalFade();                         // the interface waits until the walk from the boat is nearly over
bool ArrivalView(const AIslandCaptain& P,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom); // the camera while that lasts, or while there is something to look at
}
