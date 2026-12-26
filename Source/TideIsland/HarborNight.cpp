#include "HarborNight.h"
#include "HarborGuide.h"
#include "IslandCaptain.h"

namespace
{
struct FNight {double At=-1;int Epoch=-1;} Dark;
constexpr double NightLong=6.5,NightBrief=1.4; // seconds
}
namespace Harbor
{
void NightFalls(AIslandCaptain& P){Dark.At=P.Testing||P.Demo?-1:0;Dark.Epoch=P.Epoch;}
double NightTurn(){return Dark.At;}
double NightHour(){return Dark.At<0?-1.:22.+8.*FMath::SmoothStep(0.,1.,Dark.At);}
bool NightHolds(const AIslandCaptain& P){return Dark.At>=0||(P.Page==EPage::Closing&&(P.Pinned||P.Testing||P.Demo||Guiding(P)));}
void NightTick(AIslandCaptain& P,double Dt)
{
    if(Dark.At>=0)
    {
        if(Dark.Epoch!=P.Epoch||!P.IsPlaying){Dark.At=-1;return;}
        Dark.At+=Dt/(P.Subtle?NightBrief:NightLong);if(Dark.At>=1)Dark.At=-1;
        return;
    }
    // Nobody has to put the report away. It goes when the first boat is due.
    if(P.Page==EPage::Closing&&!NightHolds(P)&&P.Game.S.Minute>=8*60+30)P.Back();
}
}
