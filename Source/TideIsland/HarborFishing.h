#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
struct FMinimalViewInfo;
enum class EPage : uint8;

// Fishing by hand on screen. The rules are in IslandAngling.h, this draws them into the living island:
// the boss with the rod, line, float, shades under the water, the fish, and what the player has to know.
//   HarborFishing.cpp   input, camera, everything in the world, the gauge and the card
//   HarborFishLog.cpp   the log, the ice bucket and the tank page
struct FFishingLens {FVector2D At=FVector2D::ZeroVector;double Yaw=0,Pitch=-21,Reach=1400,Lift=40,Fov=46,Rate=5;};   // Rate: how fast the camera gets there
namespace Harbor
{
void BeginFishing(AIslandCaptain& P,FIntPoint Spot);      // walks up to the water
void LeaveFishing(AIslandCaptain& P);                     // winds in whatever was going on
bool SignAway(FIntPoint Cell);                            // the sign of this spot is out of the picture just now
void FishingDemo(AIslandCaptain& P);                      // review: at the water, wherever the boss is
constexpr double FishingPace=.5;                          // minutes of the island per second with the rod in hand
void FishingInput(AIslandCaptain& P,float Dt);            // every frame on the page
bool OnButton(const AHarborHUD& UI);                      // the pointer is on something to press, not on the world
bool FishingCommand(AIslandCaptain& P,FName Id,int A,int B);
bool FishingPages(AHarborHUD& UI,EPage Page);
void FishingTick(AIslandCaptain& P,float Dt);
void FishingCast(AIslandCaptain& P,double Time);          // every frame, with the people
void FishingLamp(AIslandCaptain& P);                      // at the pace of the lamps
FFishingLens FishingView(const AIslandCaptain& P);
double FishingClip(const AIslandCaptain& P,const FMinimalViewInfo& View); // nothing closer than this is drawn, 0 = as usual
bool FishLogPages(AHarborHUD& UI,EPage Page);
bool FishLogKeys(AIslandCaptain& P);                      // arrow keys on the log and the bucket             // EPage::FishBook, Catch and Museum
// The big tank, HarborTank.cpp
void TankCast(AIslandCaptain& P,double Time);
void TankPage(AHarborHUD& UI);
bool TankOpen(const AIslandCaptain& P);
void TankLens(const AIslandCaptain& P,FVector& Eye,FRotator& Look,double& Fov);
bool TankTap(AIslandCaptain& P);                          // on the glass
FString FishWord(const AIslandCaptain& P);                // what Shuisheng says about the one on the card
}
