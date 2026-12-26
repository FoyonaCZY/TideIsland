#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide {struct FSim;}
struct FTILand;struct FTIPlace;

// The panel you get by clicking a building that is not one of your shops: who lives there, what it makes, what it is short of.
namespace Harbor
{
bool PlacePages(AHarborHUD& UI,EPage Page);
struct FPlaceNow {FString Text;uint32 Back=0,Fore=0;bool Bad=false;int Icon=-1;}; // the line under the name
FPlaceNow PlaceNow(const Tide::FSim& G,const FTILand& L,const FTIPlace& B);
bool PlaceCommand(AIslandCaptain& P,FName Id,int A,int B);
void PlaceCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom);
}
