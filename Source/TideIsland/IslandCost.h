#pragma once
#include "CoreMinimal.h"

// Game thread time of streets, harbour and traffic. Console command Tide.Shore prints it together with the traffic figures.
// Every line is the mean per call, so one-off work such as a rebuilt street district does not hide in an average per frame.
namespace Tide::Cost
{
enum EPart : int {Road,Sea,Air,Foam,Harbour,StreetWork,WearWork,HarbourWork,TrafficWork,Lines,Count};
#if !TIDE_TOOLS
struct FScope {explicit FScope(EPart){}};
#else
struct FRow {double Sum=0,Most=0;int Calls=0;};
inline FRow Rows[Count];
struct FScope
{
    EPart Part;uint64 From=FPlatformTime::Cycles64();
    explicit FScope(EPart P):Part(P){}
    ~FScope(){const double Ms=FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64()-From);auto& R=Rows[Part];R.Sum+=Ms;R.Most=FMath::Max(R.Most,Ms);++R.Calls;}
};
#endif
}
