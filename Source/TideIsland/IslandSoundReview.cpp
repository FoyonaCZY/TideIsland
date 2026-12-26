#include "IslandSound.h"

#if TIDE_TOOLS
#include "IslandCaptain.h"
#include "IslandReel.h"
#include "TideIsland.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// Listening without ears. A shot of the reel with "sound":12 records the last twelve seconds before its picture from the master
// mix of the engine, into <name>.wav next to <name>.png, and logs what the desk was doing. Scripts/SoundReview.py starts the
// game with -TideAudioReview -DeterministicAudio (the engine then renders its real mix step by step, nobody hears it), measures
// the files and draws their spectrograms.
namespace Tide
{
void ReviewSound(AIslandCaptain& P,const FJsonObject& Shot,int Tick,int Taken)
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("TideAudioReview"));double Seconds=0;
    if(!On||!P.Audio||!Shot.TryGetNumberField(TEXT("sound"),Seconds)||Seconds<=0)return;
    auto& Sound=*P.Audio;const int From=FMath::Max(1,Taken-FMath::RoundToInt(Seconds*30.));const FString Name=Shot.GetStringField(TEXT("name"));
    static int Most=0,Loops=0;static double Cost=0;static int Ticks=0;static TArray<FString> Diary;
    if(Tick==1){double V=70;Shot.TryGetNumberField(TEXT("ambience"),V);P.Ambience=int(V);V=70;Shot.TryGetNumberField(TEXT("effects"),V);P.Volume=int(V);}
    if(Tick==From)
    {
        Most=Loops=Ticks=0;Cost=0;Sound.Worst=0;Diary.Reset();Sound.Diary=&Diary;if(Sound.Desk){Sound.Desk->Most=0;Sound.Desk->Peak=0;Sound.Desk->Squeezed=1;Sound.Desk->Dropped=0;}
        UAudioMixerBlueprintLibrary::StartRecordingOutput(&P,float(Seconds+1.));
        UE_LOG(LogTideIsland,Display,TEXT("SOUND %s starts at %.3f, render mode %d, bank %s"),*Name,Sound.Time(),int(UAudioMixerBlueprintLibrary::GetAudioDeviceRenderMode(&P)),Sound.Desk?TEXT("ready"):TEXT("missing"));
    }
    if(Tick>From&&Tick<=Taken){Loops=FMath::Max(Loops,Sound.Placed());Cost+=Sound.Cost;++Ticks;}
    if(Tick!=Taken)return;
    Sound.Diary=nullptr;for(const auto& Line:Diary)UE_LOG(LogTideIsland,Display,TEXT("SOUND %s diary %s"),*Name,*Line);
    FString Out;if(!FParse::Value(FCommandLine::Get(),TEXT("TideReelOut="),Out))Out=FPaths::ProjectSavedDir()/TEXT("Reel");
    UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(&P,EAudioRecordingExportType::WavFile,Name,Out);
    if(Sound.Desk)UE_LOG(LogTideIsland,Display,TEXT("SOUND %s voices %d loops %d placed %d peak %.3f limiter %.2f dropped %d cost %.4f ms worst %.4f ms"),*Name,Sound.Desk->Most.load(),Sound.Desk->Running.load(),Loops,
        Sound.Desk->Peak.load(),Sound.Desk->Squeezed.load(),Sound.Desk->Dropped.load(),Cost/FMath::Max(1,Ticks),Sound.Worst);
}
}
#endif
