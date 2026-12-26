#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;
class AHarborHUD;
enum class EPage : uint8;
namespace Tide::Clay {struct Batch;}

// The delivery ride and the island run on screen: a street map in the corner, arrows at the edge, people waiting at their doors.
namespace Harbor
{
bool ErrandCommand(AIslandCaptain& P,FName Id,int A,int B);
bool ErrandPages(AHarborHUD& UI,EPage Page);
void ErrandTick(AIslandCaptain& P,float Dt);
void ErrandCast(AIslandCaptain& P,double Time);
void ErrandProps(AIslandCaptain& P,Tide::Clay::Batch& M,double Time);
}
