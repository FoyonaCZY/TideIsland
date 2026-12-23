#include "IslandPerformance.h"
#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "TideIsland.h"
#include "Engine/World.h"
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
#if !UE_BUILD_SHIPPING
    static int Requested=0;
    static bool Enabled=FParse::Value(FCommandLine::Get(),TEXT("TidePerformance="),Requested);
    if(!Enabled)return;
    struct FSample
    {
        double Frame,Simulation,Rendering;
    };
    static TArray<FSample> Samples;
    static double Previous=0,Started=0;
    static bool Begun=false;
    if(!Begun)
    {
        Begun=true;Started=FPlatformTime::Seconds();
        Captain.StartNew();Captain.Game.Load(TEXT("TideReview_Grown"));
        if(Captain.Game.S.Local!=0)Captain.Game.Travel(0);
        Captain.Game.Progress(FMath::Max(0,9*60+30-Captain.Game.S.Minute));
        Captain.Game.NewDay=false;Captain.IsPlaying=true;Captain.Show(EPage::Play);
        Captain.Speed=2;
        Requested=FMath::Clamp(Requested,300,18000);
        Samples.Reserve(Requested);
        UE_LOG(LogTideIsland,Display,TEXT("Performance review started, %d real frames with mature simulation."),Requested);
    }
    const double Now=FPlatformTime::Seconds();
    if(Now-Started<6.){Previous=Now;return;}
    if(Previous>0)Samples.Add({(Now-Previous)*1000.,0,0});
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
