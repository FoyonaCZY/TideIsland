#pragma once
#include "CoreMinimal.h"

class AIslandCaptain;

// The seconds between two days: the books are closed, the lamps go out, the sky turns once and the report is on the screen.
namespace Harbor
{
void NightFalls(AIslandCaptain& P);             // closing time
void NightTick(AIslandCaptain& P,double Dt);
double NightTurn();                             // 0 to 1 while it lasts, -1 by day
double NightHour();                             // 22 to 30 while it lasts, -1 by day
bool NightHolds(const AIslandCaptain& P);       // the clock stands: it is still night, or somebody wants to read in peace
}
