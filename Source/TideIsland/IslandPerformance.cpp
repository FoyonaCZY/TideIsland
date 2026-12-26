#include "IslandPerformance.h"
#include "IslandCaptain.h"
#include "HarborFishing.h"
#include "IslandStorm.h"
#include "CoastalScene.h"
#include "TideIsland.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void Tide::ReviewPerformance(AIslandCaptain& Captain,float Dt)
{
#if TIDE_TOOLS
    static int Requested=0;
    static bool Enabled=FParse::Value(FCommandLine::Get(),TEXT("TidePerformance="),Requested);
    if(!Enabled)return;
    struct FSample
    {
        double Frame,Game,Render,RHI,GameWait,RenderWait,GPU,Swap;
    };
    static TArray<FSample> Samples;
    static double Previous=0,Started=0;
    static bool Begun=false;
    static int Held=0;
    static bool Film=false,Beach=false;
    if(!Begun)
    {
        Begun=true;Started=FPlatformTime::Seconds();
        // Another town, hour or sky without touching the harness: TIDE_PERF_SAVE=Town27 TIDE_PERF_MINUTE=720 TIDE_PERF_WEATHER=2 tide perf. TIDE_PERF_STORM=1 brings the typhoon.
        // TIDE_PERF_DAY=56 picks the day, TIDE_PERF_HOLD=1 keeps the clock within eight minutes of the hour: a finale that lasts as long as it is measured.
        const FString Town=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_SAVE")),Hour=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_MINUTE")),Sky0=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_WEATHER"));
        Captain.StartNew();Captain.Game.Load(TEXT("TideReview_")+(Town.IsEmpty()?FString(TEXT("Grown")):Town));
        if(Captain.Game.S.Local!=0)Captain.Game.Travel(0);
        if(Town.IsEmpty())Captain.Game.Progress(FMath::Max(0,9*60+30-Captain.Game.S.Minute));
        if(const FString Date=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_DAY"));Date.Len())Captain.Game.S.Day=Captain.Game.S.Today.Day=FMath::Max(1,FCString::Atoi(*Date));
        if(Hour.Len())Captain.Game.S.Minute=FMath::Clamp(FCString::Atoi(*Hour),DayStart,Dusk-1);
        if(FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_HOLD")).Len())Held=Captain.Game.S.Minute;
        if(Sky0.Len())Captain.Game.S.Weather=FMath::Clamp(FCString::Atoi(*Sky0),0,4);
        if(auto* Log0=IConsoleManager::Get().FindConsoleVariable(TEXT("Tide.FxCost")))Log0->Set(1,ECVF_SetByCode);
        // TIDE_PERF_DO="Tide.Happen burn 3 1;Tide.Happen fever 5 1": console commands before the clock starts to count.
        TArray<FString> Orders;FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_DO")).ParseIntoArray(Orders,TEXT(";"));for(const auto& Order:Orders)GEngine->Exec(Captain.GetWorld(),*Order);
        const FString Off=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_FX"));
        if(auto* Layers=IConsoleManager::Get().FindConsoleVariable(TEXT("Tide.Fx"));Layers&&Off.Len())Layers->Set(FCString::Atoi(*Off),ECVF_SetByCode);
        if(FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_STORM")).Len()){Tide::PlanStorm(Captain.Game,Captain.Game.S.Day,Tide::TurnHit);Captain.Game.Progress(12);}     // the typhoon, in the hour of TIDE_PERF_MINUTE
        Captain.Game.NewDay=false;Captain.IsPlaying=true;Captain.Show(EPage::Play);
        // TIDE_PERF_PAGE=Fishing: a long fight, played by itself. TIDE_PERF_PAGE=Museum: the big tank with every species. TIDE_PERF_PAGE=Surf: a wave of the contest, ridden by itself.
        // TIDE_PERF_PAGE=Film: the opening film, again and again. TIDE_PERF_PAGE=Beach: from our beach out to sea, with the resort on the horizon.
        // TIDE_PERF_PAGE=Stores: a shop with its roof off, TIDE_PERF_KIND picks the building kind.
        const FString Scene0=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_PAGE"));
        if(Scene0==TEXT("Fishing")){Harbor::FishingDemo(Captain);Captain.Command(TEXT("FishForce"),27,1200);Captain.Command(TEXT("FishBot"),0,75);Captain.Command(TEXT("FishSkip"),6,2);}
        else if(Scene0==TEXT("Museum")){Captain.Command(TEXT("FishStock"),28,28);Captain.Show(EPage::Museum);}
        else if(Scene0==TEXT("Surf")){Captain.Command(TEXT("PartyAuto"),1);Captain.Command(TEXT("Party"),0,3);}
        else if(Scene0==TEXT("Stores")){const FString Which=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_PERF_KIND"));Captain.Focus=Captain.Game.Here().Nearest(Which.Len()?FCString::Atoi(*Which):int(Tide::JuiceBar),Tide::Cell(Captain.Game.S.Player));Captain.Show(EPage::Stores);} // a shop with its roof off
        Film=Scene0==TEXT("Film");Beach=Scene0==TEXT("Beach");
        Captain.Speed=2;
        Requested=FMath::Clamp(Requested,300,18000);
        if(GEngine)if(auto* Settings=GEngine->GetGameUserSettings()){Settings->SetFrameRateLimit(FParse::Param(FCommandLine::Get(),TEXT("TideUncapped"))?0.f:60.f);Settings->SetVSyncEnabled(false);Settings->ApplyNonResolutionSettings();}
        if(auto* Limit=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))Limit->Set(FParse::Param(FCommandLine::Get(),TEXT("TideUncapped"))?0.f:60.f,ECVF_SetByCode);
        if(auto* Sync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))Sync->Set(0,ECVF_SetByCode);
        Samples.Reserve(Requested);
        UE_LOG(LogTideIsland,Display,TEXT("Performance review started, %d real frames with mature simulation."),Requested);
    }
    if(Held&&Captain.Game.S.Minute>Held+8)Captain.Game.S.Minute=Held;
    if(Film&&Captain.Page!=EPage::Film)Captain.Show(EPage::Film);
    if(Beach){auto& Lens=Captain.Lensing;Lens.Camera=true;Lens.Look=FVector2D(-6,3.4);Lens.Yaw=138.+FMath::Sin(FPlatformTime::Seconds()*.2)*24.;Lens.Pitch=-7;Lens.Zoom=2400;Lens.Lift=85;}
    const double Now=FPlatformTime::Seconds();
    if(Now-Started<6.){Previous=Now;return;}
    if(Previous>0)Samples.Add({(Now-Previous)*1000.,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GRHIThreadTime),FPlatformTime::ToMilliseconds(GGameThreadWaitTime),FPlatformTime::ToMilliseconds(GRenderThreadWaitTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GSwapBufferTime)});
    // Name the slow ones: an hour that turns, a town that is drawn again, a tree that falls.
    static int Scene0=0,Revision0=0;
    if(Previous>0&&Now-Previous>.045)UE_LOG(LogTideIsland,Display,TEXT("SLOW FRAME %.0f ms at %d:%02d, game %.1f render %.1f ms, town drawn again %d, changed %d"),(Now-Previous)*1000.,Captain.Game.S.Minute/60,Captain.Game.S.Minute%60,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),Captain.Game.SceneRevision-Scene0,Captain.Game.Revision-Revision0);
    Scene0=Captain.Game.SceneRevision;Revision0=Captain.Game.Revision;
    Previous=Now;
    const double Time=Now-Started;
    Captain.Game.S.Camera=26.+FMath::Sin(Time*.11)*54.;
    Captain.Game.S.Zoom=4600.+(.5+.5*FMath::Sin(Time*.17))*3500.;
    if(Samples.Num()<Requested)return;
    TArray<double> Frames;double Total=0,Maximum=0;
    for(auto& Row:Samples){Frames.Add(Row.Frame);Total+=Row.Frame;Maximum=FMath::Max(Maximum,Row.Frame);}
    Frames.Sort();
    auto Quantile=[&](double P){return Frames[FMath::Clamp(int(P*(Frames.Num()-1)),0,Frames.Num()-1)];};
    auto Json=MakeShared<FJsonObject>();
    Json->SetNumberField(TEXT("frames"),Frames.Num());Json->SetNumberField(TEXT("wall_seconds"),Time);
    Json->SetNumberField(TEXT("mean_ms"),Total/Frames.Num());Json->SetNumberField(TEXT("median_ms"),Quantile(.5));
    Json->SetNumberField(TEXT("p95_ms"),Quantile(.95));Json->SetNumberField(TEXT("p99_ms"),Quantile(.99));Json->SetNumberField(TEXT("maximum_ms"),Maximum);
    Json->SetNumberField(TEXT("mean_fps"),1000.*Frames.Num()/Total);
    Json->SetNumberField(TEXT("population"),Captain.Game.S.Population());Json->SetNumberField(TEXT("local_population"),Captain.Game.Here().People.Num());
    Json->SetNumberField(TEXT("local_buildings"),Captain.Game.Here().Places.Num());Json->SetNumberField(TEXT("quality"),Captain.Quality);
    auto ThreadStats=[&](const TCHAR* Label,int Field)
    {
        TArray<double> Values;double Sum=0;
        for(const auto& Row:Samples)
        {
            const double Numbers[]={Row.Game,Row.Render,Row.RHI,Row.GameWait,Row.RenderWait,Row.GPU,Row.Swap};
            const double V=Numbers[Field];Values.Add(V);Sum+=V;
        }
        Values.Sort();auto Result=MakeShared<FJsonObject>();
        Result->SetNumberField(TEXT("mean_ms"),Sum/Values.Num());
        Result->SetNumberField(TEXT("p95_ms"),Values[FMath::Clamp(int(.95*(Values.Num()-1)),0,Values.Num()-1)]);
        Json->SetObjectField(Label,Result);
    };
    ThreadStats(TEXT("game_thread_active"),0);ThreadStats(TEXT("render_thread_active"),1);ThreadStats(TEXT("rhi_thread_active"),2);
    ThreadStats(TEXT("game_thread_wait"),3);ThreadStats(TEXT("render_thread_wait"),4);ThreadStats(TEXT("gpu_frame"),5);ThreadStats(TEXT("swap_present"),6);
    Json->SetNumberField(TEXT("requested_frame_limit"),FParse::Param(FCommandLine::Get(),TEXT("TideUncapped"))?0:60);
    Json->SetBoolField(TEXT("offscreen"),FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")));
    Json->SetBoolField(TEXT("valid_simulation"),FSim::Valid(Captain.Game.S));
    Json->SetStringField(TEXT("method"),TEXT("Real wall-clock frame intervals after six-second warmup, mature save, live simulation speed2, orbit and zoom. Offscreen rendering can bypass display synchronization. This measures observed frame intervals for this machine and scene."));
    FString Body;auto Writer=TJsonWriterFactory<>::Create(&Body);FJsonSerializer::Serialize(Json,Writer);
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("QA");IFileManager::Get().MakeDirectory(*Dir,true);
    FFileHelper::SaveStringToFile(Body,*(Dir/TEXT("Performance.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTideIsland,Display,TEXT("PERFORMANCE REVIEW %d frames mean %.2fms p95 %.2fms p99 %.2fms"),Frames.Num(),Total/Frames.Num(),Quantile(.95),Quantile(.99));
    Enabled=false;FPlatformMisc::RequestExitWithStatus(false,FSim::Valid(Captain.Game.S)?0:1,TEXT("TidePerformance frame review"));
#else
    (void)Captain;
#endif
    (void)Dt;
}
