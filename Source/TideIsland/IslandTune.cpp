#include "IslandTune.h"
#include "IslandCaptain.h"
#include "TideIsland.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
constexpr int Sample=75;             // frames
constexpr float Smooth=1.f/54.f;     // slower than this in the middle of a sample is too slow: a busy town takes more than the title
struct FTune {double Wait=5.,Last=0;TArray<float> Frames;float Before=0;} Tune;
bool Looking()
{
#if TIDE_TOOLS
    static const bool Asked=FParse::Param(FCommandLine::Get(),TEXT("TideTune"));if(Asked)return true; // the check has no window
#endif
    return FApp::HasFocus();
}
void Finish(AIslandCaptain& P){P.Untuned=false;P.SetPrefs(true);UE_LOG(LogTideIsland,Display,TEXT("Picture quality settled at %d, %d%%"),P.Quality,P.Render);}
}
void Tide::TuneQuality(AIslandCaptain& P)
{
    if(!P.Untuned||P.Testing||P.Demo||P.Reviewing||P.Page==EPage::Film||!Looking()){Tune.Last=0;return;}
    // The clock on the wall: what the engine hands out is smoothed and capped.
    const double Now=FPlatformTime::Seconds();const float FrameTime=Tune.Last>0?float(Now-Tune.Last):0.f;Tune.Last=Now;if(FrameTime<=0)return;
    if(Tune.Wait>0){Tune.Wait-=FMath::Min(FrameTime,.1f);return;} // loading and the first look at everything do not count
    Tune.Frames.Add(FrameTime);if(Tune.Frames.Num()<Sample)return;
    Tune.Frames.Sort();const float Middle=Tune.Frames[Sample/2];Tune.Frames.Reset();Tune.Wait=1.5;
    if(Middle<=Smooth){Finish(P);return;}
    if(Tune.Before>0&&Middle>Tune.Before*.94f)
    {
        // It is not the picture that takes the time: give the last step back.
        if(P.Render<100)P.Render=FMath::Min(100,P.Render+20);else P.Quality=FMath::Min(3,P.Quality+1);
        Finish(P);return;
    }
    if(P.Quality==0&&P.Render<=60){Finish(P);return;}
    Tune.Before=Middle;if(P.Quality>0)--P.Quality;else P.Render-=20;
    P.SetPrefs(true);
}
void Tide::OpenOptions(const FString& File){if(!GConfig->Find(File))GConfig->Add(File,FConfigFile());}
