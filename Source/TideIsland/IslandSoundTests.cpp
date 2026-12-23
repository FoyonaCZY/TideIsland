#include "IslandSound.h"

#if !UE_BUILD_SHIPPING
#include "IslandCaptain.h"
#include "TideIsland.h"
#include "Audio.h"
#include "AudioDeviceManager.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
struct FHarborAudioReview
{
    TWeakObjectPtr<UIslandSound> Owner;
    TWeakObjectPtr<AIslandCaptain> Captain;
    TArray<TSharedPtr<FJsonValue>> Events,Checks,Segments;
    int SavedMusic=0,SavedVolume=0,NextEffect=0,NextMuteEffect=0,Phase=0,Passed=0,Failed=0;
    double Opened=0,Recorded=0,Exported=0,LastFileChange=0,LastPoll=0;
    int64 LastFileSize=-1;
    uint32 PrefsBefore=0;
    FString Directory,Failure;
    bool Active=false,Finished=false,Restored=false;
    void Check(const FString& Name,bool Success,const FString& Detail=FString())
    {
        auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("name"),Name);Item->SetBoolField(TEXT("passed"),Success);Item->SetStringField(TEXT("detail"),Detail);
        Checks.Add(MakeShared<FJsonValueObject>(Item));
        if(Success)Passed++;else{Failed++;if(Failure.IsEmpty())Failure=Name+TEXT(" ")+Detail;}
    }
    void Event(const FString& Name,double At,int Effect=-1)
    {
        auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("name"),Name);Item->SetNumberField(TEXT("seconds"),At);
        if(Effect>=0)Item->SetNumberField(TEXT("effect"),Effect);
        Events.Add(MakeShared<FJsonValueObject>(Item));UE_LOG(LogTideIsland,Display,TEXT("Audio review %.3fs: %s"),At,*Name);
    }
};
FHarborAudioReview HarborAudioReview;

uint32 HarborAudioPreferencesHash()
{
    TArray<uint8> Bytes;
    return FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectSavedDir()/TEXT("TideOptions.ini")))?FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()):0;
}
struct FHarborAudioMeasure
{
    double RMS=0,Peak=0;
    int64 Samples=0,Clipped=0;
};
FHarborAudioMeasure HarborMeasurePCM(const int16* PCM,int64 Count,int Channels,int Rate,double Begin,double End)
{
    FHarborAudioMeasure Result;
    const int64 First=FMath::Clamp<int64>(int64(Begin*Rate)*Channels,0,Count),Last=FMath::Clamp<int64>(int64(End*Rate)*Channels,First,Count);
    double Energy=0;
    for(int64 Index=First;Index<Last;Index++)
    {
        const double Value=double(PCM[Index])/32768.;Energy+=Value*Value;Result.Peak=FMath::Max(Result.Peak,FMath::Abs(Value));Result.Clipped+=FMath::Abs(int32(PCM[Index]))>=32760;
    }
    Result.Samples=Last-First;Result.RMS=Result.Samples?FMath::Sqrt(Energy/Result.Samples):0.;return Result;
}
void HarborRestoreAudioPreferences(FHarborAudioReview& Review)
{
    if(Review.Restored)return;
    if(auto* Captain=Review.Captain.Get()){Captain->Music=Review.SavedMusic;Captain->Volume=Review.SavedVolume;}
    Review.Restored=true;
}
void HarborFinishAudioReview(bool Success)
{
    auto& Review=HarborAudioReview;if(Review.Finished)return;
    HarborRestoreAudioPreferences(Review);Review.Active=false;Review.Finished=true;
    Review.Check(TEXT("Preferences file was never changed"),HarborAudioPreferencesHash()==Review.PrefsBefore);
    if(auto* Captain=Review.Captain.Get())Review.Check(TEXT("In-memory music and effects settings restored"),Captain->Music==Review.SavedMusic&&Captain->Volume==Review.SavedVolume);
    if(Review.Failed)Success=false;
    auto Report=MakeShared<FJsonObject>();Report->SetStringField(TEXT("status"),Success?TEXT("passed"):TEXT("failed"));Report->SetStringField(TEXT("failure"),Review.Failure);
    Report->SetNumberField(TEXT("passed_assertions"),Review.Passed);Report->SetNumberField(TEXT("failed_assertions"),Review.Failed);
    Report->SetNumberField(TEXT("wall_seconds"),FPlatformTime::Seconds()-Review.Opened);Report->SetNumberField(TEXT("effect_ids_tested"),Review.NextEffect);
    Report->SetStringField(TEXT("recording"),Review.Directory/TEXT("ActualMix.wav"));Report->SetBoolField(TEXT("simulation_state_modified"),false);
    Report->SetBoolField(TEXT("preferences_written"),false);Report->SetNumberField(TEXT("original_music"),Review.SavedMusic);Report->SetNumberField(TEXT("original_effects"),Review.SavedVolume);
    Report->SetArrayField(TEXT("events"),Review.Events);Report->SetArrayField(TEXT("checks"),Review.Checks);Report->SetArrayField(TEXT("segments"),Review.Segments);
    FString Json;auto Writer=TJsonWriterFactory<>::Create(&Json);FJsonSerializer::Serialize(Report,Writer);
    if(!FFileHelper::SaveStringToFile(Json,*(Review.Directory/TEXT("AudioReview.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))Success=false;
    if(Success)
    {
        UE_LOG(LogTideIsland,Display,TEXT("AUDIO REVIEW PASSED: %d checks, 13 Sfx IDs, real master mix recorded. %s"),Review.Passed,*(Review.Directory/TEXT("ActualMix.wav")));
    }
    else
    {
        UE_LOG(LogTideIsland,Error,TEXT("AUDIO REVIEW FAILED: %s"),*Review.Failure);
    }
    FPlatformMisc::RequestExitWithStatus(false,uint8(Success?0:1),TEXT("TideAudioReview master mix recording"));
}
bool HarborInspectRecordedMix()
{
    auto& Review=HarborAudioReview;TArray<uint8> Bytes;FWaveModInfo Info;FString Error;
    if(!FFileHelper::LoadFileToArray(Bytes,*(Review.Directory/TEXT("ActualMix.wav")))||!Info.ReadWaveInfo(Bytes.GetData(),Bytes.Num(),&Error))return false;
    if(!Info.pChannels||!Info.pSamplesPerSec||!Info.pBitsPerSample||!Info.SampleDataStart)return false;
    const int Channels=*Info.pChannels,Rate=*Info.pSamplesPerSec;
    Review.Check(TEXT("Engine recording is stereo PCM16"),Channels==2&&*Info.pBitsPerSample==16);
    if(Channels!=2||*Info.pBitsPerSample!=16||Rate<=0)return true;
    const int64 Count=Info.SampleDataSize/2;const auto* PCM=reinterpret_cast<const int16*>(Info.SampleDataStart);
    const double Duration=double(Count)/Channels/Rate;
    Review.Check(TEXT("Master recording covers sixty real seconds"),Duration>=58.8&&Duration<=63.,FString::Printf(TEXT("%.3f seconds at %d Hz"),Duration,Rate));
    const auto Whole=HarborMeasurePCM(PCM,Count,Channels,Rate,0,Duration);
    Review.Check(TEXT("Actual master mix is audible"),Whole.RMS>.002,FString::Printf(TEXT("RMS %.6f, peak %.6f"),Whole.RMS,Whole.Peak));
    Review.Check(TEXT("Actual master mix has no clipped PCM samples"),Whole.Clipped==0,FString::Printf(TEXT("%lld clipped samples, peak %.6f"),static_cast<long long>(Whole.Clipped),Whole.Peak));
    auto Segment=[&](const TCHAR* Name,double Begin,double End)
    {
        const auto Value=HarborMeasurePCM(PCM,Count,Channels,Rate,Begin,End);
        auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("name"),Name);Item->SetNumberField(TEXT("start"),Begin);Item->SetNumberField(TEXT("end"),End);
        Item->SetNumberField(TEXT("rms"),Value.RMS);Item->SetNumberField(TEXT("peak"),Value.Peak);Item->SetNumberField(TEXT("clipped_samples"),double(Value.Clipped));Review.Segments.Add(MakeShared<FJsonValueObject>(Item));return Value;
    };
    const auto Normal=Segment(TEXT("Normal music and coastal ambience"),.5,3.5);
    const auto Effects=Segment(TEXT("All thirteen gameplay and UI effects"),4.,19.7);
    const auto MusicOnly=Segment(TEXT("Effects volume zero, music retained"),22.,25.7);
    const auto Silence=Segment(TEXT("Music and effects both zero"),28.,31.7);
    const auto Ambience=Segment(TEXT("Music zero, coastal ambience retained"),34.,37.7);
    const auto EffectOnly=Segment(TEXT("Music zero, effects still responsive"),39.,53.7);
    const auto Restored=Segment(TEXT("Normal mix restored"),55.,59.7);
    Review.Check(TEXT("Normal music and ambience render"),Normal.RMS>.002);
    Review.Check(TEXT("Effects section renders actual sound"),Effects.Peak>.015);
    Review.Check(TEXT("Music remains audible when effects volume is zero"),MusicOnly.RMS>.002);
    Review.Check(TEXT("Zero music and effects produce silence"),Silence.RMS<.00005&&Silence.Peak<.0005,FString::Printf(TEXT("RMS %.8f, peak %.8f"),Silence.RMS,Silence.Peak));
    Review.Check(TEXT("Ambient coast remains with music muted"),Ambience.RMS>.0001&&Ambience.RMS<MusicOnly.RMS*.6);
    Review.Check(TEXT("Effects remain audible with music muted"),EffectOnly.Peak>Ambience.Peak*1.5);
    Review.Check(TEXT("Normal mix returns after mute tests"),Restored.RMS>.002);
    return true;
}
}

void Tide::ReviewIslandAudio(UIslandSound& Sound,AIslandCaptain& Captain,float Dt)
{
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("TideAudioReview"));
    if(!Requested)return;
    auto& Review=HarborAudioReview;
    if(!Review.Owner.IsValid())
    {
        Review.Owner=&Sound;Review.Captain=&Captain;Review.Opened=FPlatformTime::Seconds();
        Review.SavedMusic=Captain.Music;Review.SavedVolume=Captain.Volume;Review.PrefsBefore=HarborAudioPreferencesHash();
        Review.Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA"));IFileManager::Get().MakeDirectory(*Review.Directory,true);
        UE_LOG(LogTideIsland,Display,TEXT("TideAudioReview armed. Normal title, real-time master recording, no simulation or preference-file edits."));
    }
    if(Review.Owner.Get()!=&Sound||Review.Finished)return;
    const double Now=FPlatformTime::Seconds();
    if(Now-Review.Opened>100.)
    {
        Review.Check(TEXT("Audio review completed within deadline"),false,TEXT("100-second timeout waiting for mixer or export"));HarborFinishAudioReview(false);return;
    }
    if(!Review.Active&&Review.Phase==0)
    {
        if(Now-Review.Opened<2.)return;
        if(!FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(&Captain))
        {
            Review.Check(TEXT("Real audio mixer is available"),false,TEXT("Remove -nosound and allow an audio device"));HarborFinishAudioReview(false);return;
        }
        Review.Check(TEXT("Audio-only review does not use simulation playtest or capture exit"),!Captain.Testing&&!Captain.Demo);
        Review.Check(TEXT("Audio renderer uses the real-time device"),UAudioMixerBlueprintLibrary::GetAudioDeviceRenderMode(&Captain)==EAudioDeviceRenderMode::Realtime);
        int Loaded=0;for(const auto& Clip:Sound.Clips)Loaded+=!Clip.IsEmpty();Review.Check(TEXT("All original clips are loaded"),Loaded==29);
        Review.Check(TEXT("Procedural voice pool stays at sixteen"),Sound.Voices.Num()==16&&Sound.Streams.Num()==16);
        IFileManager::Get().Delete(*(Review.Directory/TEXT("ActualMix.wav")),false,true);
        Captain.Music=55;Captain.Volume=70;
        UAudioMixerBlueprintLibrary::StartRecordingOutput(&Captain,61.f);
        Review.Recorded=Now;Review.Active=true;Review.Phase=1;Review.Event(TEXT("Start real-time master recording at music55/effects70"),0.);
    }
    if(Review.Active)
    {
        const double Elapsed=Now-Review.Recorded;
        static const TCHAR* EffectNames[]={TEXT("Footstep"),TEXT("UI click"),TEXT("Plant"),TEXT("Chop"),TEXT("Harvest"),TEXT("Save"),TEXT("Error"),TEXT("Water"),TEXT("Coin"),TEXT("Talk"),TEXT("Start"),TEXT("Boat arrival"),TEXT("Reward")};
        if(Review.NextEffect<13&&Elapsed>=4.+Review.NextEffect*1.05)
        {
            const int Effect=Review.NextEffect++;Sound.Play(Effect,Captain.Volume*.01f);Review.Event(EffectNames[Effect],Elapsed,Effect);
        }
        if(Review.Phase==1&&Elapsed>=20.)
        {
            Captain.Volume=0;Review.Phase=2;Sound.Play(1,1.f);Review.Event(TEXT("Effects and ambience volume zero, music remains55"),Elapsed);
        }
        if(Review.Phase==2&&Elapsed>=26.)
        {
            Captain.Music=0;Captain.Volume=0;Review.Phase=3;Sound.Play(12,1.f);Review.Event(TEXT("Music and effects zero, attempted reward must stay silent"),Elapsed);
        }
        if(Review.Phase==3&&Elapsed>=32.)
        {
            Captain.Volume=70;Captain.Music=0;Review.Phase=4;Review.Event(TEXT("Music stays zero, restore effects and coastal ambience70"),Elapsed);
        }
        if(Review.NextMuteEffect<13&&Elapsed>=39.+Review.NextMuteEffect*1.05)
        {
            const int Effect=Review.NextMuteEffect++;Sound.Play(Effect,Captain.Volume*.01f);Review.Event(FString(TEXT("Music-muted "))+EffectNames[Effect],Elapsed,Effect);
        }
        if(Review.Phase==4&&Elapsed>=54.)
        {
            Captain.Music=55;Captain.Volume=70;Review.Phase=5;Review.Event(TEXT("Restore normal music55/effects70 for closing section"),Elapsed);
        }
        if(Elapsed>=60.)
        {
            Review.Active=false;Review.Phase=6;Review.Exported=Now;
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(&Captain,EAudioRecordingExportType::WavFile,TEXT("ActualMix"),Review.Directory);
            Review.Event(TEXT("Stop recording after sixty seconds, export asynchronously"),Elapsed);HarborRestoreAudioPreferences(Review);
        }
    }
    if(Review.Phase==6&&Now-Review.Exported>1.&&Now-Review.LastPoll>.2)
    {
        Review.LastPoll=Now;const int64 Size=IFileManager::Get().FileSize(*(Review.Directory/TEXT("ActualMix.wav")));
        if(Size!=Review.LastFileSize){Review.LastFileSize=Size;Review.LastFileChange=Now;}
        if(Size>1024*1024&&Now-Review.LastFileChange>.65&&HarborInspectRecordedMix())HarborFinishAudioReview(true);
        else if(Now-Review.Exported>15.)
        {
            Review.Check(TEXT("Master WAV export completed"),false,FString::Printf(TEXT("File size %lld"),static_cast<long long>(Size)));HarborFinishAudioReview(false);
        }
    }
    (void)Dt;
}

void Tide::CancelIslandAudioReview(UIslandSound& Sound)
{
    auto& Review=HarborAudioReview;
    if(Review.Owner.Get()==&Sound&&!Review.Finished)
    {
        if(Review.Active&&Review.Captain.IsValid())UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(Review.Captain.Get(),EAudioRecordingExportType::WavFile,TEXT("ActualMixInterrupted"),Review.Directory);
        HarborRestoreAudioPreferences(Review);Review.Active=false;Review.Finished=true;
    }
}
#endif
