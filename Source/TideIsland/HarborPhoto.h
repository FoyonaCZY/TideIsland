#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;struct FLauncher;}

// The camera: a finder with something to look for, a shutter, a print, and the island's feed.
namespace Harbor
{
struct FFinder {FVector2D At=FVector2D::ZeroVector;double Yaw=26,Pitch=-33,Zoom=3400;bool Hide=false;}; // Hide: no interface for this frame, the picture is being taken
extern FFinder Finder;
bool PhotoCommand(AIslandCaptain& P,FName Id,int A,int B);
bool PhotoPages(AHarborHUD& UI,EPage Page);
void PhotoTick(AIslandCaptain& P,float Dt);
void PhotoFile(AHarborHUD& UI,const FString& File,double X,double Y,double W,double H,bool Upside=false); // a picture from the album, upright or not
FString KeepPhotoFile(const FString& File,const FString& As);  // a copy that outlives the album. Returns the name it got
bool PhotoLauncher(const Tide::FSim& G,Tide::FLauncher& Out);
}
