#include "IslandSound.h"
#include "IslandCaptain.h"
#include "TideIsland.h"
#include "Audio.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int32 HarborSampleRate=44100;
constexpr int32 HarborBytesPerFrame=4;
constexpr int32 HarborBytesPerSecond=HarborSampleRate*HarborBytesPerFrame;
constexpr int32 HarborBedCount=6;
constexpr int32 HarborEffectCount=10;
constexpr int32 HarborVoiceCount=HarborBedCount+HarborEffectCount;
enum EHarborSoundClip:int32
{
    HarborMusicDay,HarborMusicEvening,HarborOcean,HarborWind,HarborRain,HarborNight,
    HarborGrass0,HarborGrass1,HarborGrass2,HarborRoad0,HarborRoad1,HarborRoad2,
    HarborClick,HarborPlant,HarborChop,HarborHarvest,HarborSave,HarborError,
    HarborWater,HarborCoin,HarborTalk,HarborStart,HarborBoat,HarborReward,
    HarborBuild,HarborFish,HarborBirds,HarborGull,HarborThunder,HarborClipCount
};
const TCHAR* HarborSoundNames[HarborClipCount]=
{
    TEXT("music_day"),TEXT("music_evening"),TEXT("ocean"),TEXT("wind"),TEXT("rain"),TEXT("night"),
    TEXT("step_grass_0"),TEXT("step_grass_1"),TEXT("step_grass_2"),TEXT("step_road_0"),TEXT("step_road_1"),TEXT("step_road_2"),
    TEXT("click"),TEXT("plant"),TEXT("chop"),TEXT("harvest"),TEXT("save"),TEXT("error"),
    TEXT("water"),TEXT("coin"),TEXT("talk"),TEXT("start"),TEXT("boat"),TEXT("reward"),
    TEXT("build"),TEXT("fish"),TEXT("birds"),TEXT("gull"),TEXT("thunder")
};
}

USoundWaveProcedural* UIslandSound::MakeStream(bool Looping)
{
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(HarborSampleRate);
    Wave->NumChannels=2;
    Wave->SampleByteSize=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping=Looping;
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Wave->SoundGroup=Looping?SOUNDGROUP_Music:SOUNDGROUP_Effects;
    Wave->Priority=Looping?.65f:1.1f;
    return Wave;
}

UAudioComponent* UIslandSound::MakeVoice()
{
    if(!Source||!Source->GetWorld())return nullptr;
    auto* Voice=NewObject<UAudioComponent>(Source);
    Voice->bAutoActivate=false;
    Voice->bAutoDestroy=false;
    Voice->bStopWhenOwnerDestroyed=true;
    Voice->bAllowSpatialization=false;
    Voice->bIsUISound=true;
    Voice->RegisterComponentWithWorld(Source->GetWorld());
    return Voice;
}

void UIslandSound::Start(AIslandCaptain* Captain)
{
    Stop();
    if(!Captain)return;
    Source=Captain;
    Clips.SetNum(HarborClipCount);
    ClipSeconds.Init(0.f,HarborClipCount);
    Voices.SetNum(HarborVoiceCount);
    Streams.SetNum(HarborVoiceCount);
    BedOffsets.Init(0,HarborBedCount);
    BedLevels.Init(0.f,HarborBedCount);
    EffectLevels.Init(0.f,HarborVoiceCount);
    EffectEnds.Init(0.,HarborVoiceCount);
    EffectClips.Init(INDEX_NONE,HarborVoiceCount);
    EffectOffsets.Init(0,HarborVoiceCount);
    QuietFrames.Init(0,HarborBytesPerSecond/10);
    LastEffects.Init(-10.,13);
    AudioRandom.Initialize(1730626);
    AudioClock=0;NextEffectVoice=0;FootstepVariant=0;
    NextBird=8;NextGull=22;NextThunder=28;MusicDuckUntil=0;
    int32 Loaded=0,PCMBytes=0;
    for(int32 Index=0;Index<HarborClipCount;Index++)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("Audio")/(FString(HarborSoundNames[Index])+TEXT(".wav"));
        TArray<uint8> File;
        FWaveModInfo Info;
        FString Error;
        if(!FFileHelper::LoadFileToArray(File,*Path)||File.Num()>16*1024*1024||!Info.ReadWaveInfo(File.GetData(),File.Num(),&Error)||
            !Info.pChannels||!Info.pSamplesPerSec||!Info.pBitsPerSample||!Info.pFormatTag||
            *Info.pChannels!=2||*Info.pSamplesPerSec!=HarborSampleRate||*Info.pBitsPerSample!=16||*Info.pFormatTag!=FWaveModInfo::WAVE_INFO_FORMAT_PCM||
            !Info.SampleDataStart||!Info.SampleDataSize||Info.SampleDataSize%HarborBytesPerFrame||PCMBytes+int64(Info.SampleDataSize)>48ll*1024*1024)
        {
            UE_LOG(LogTideIsland,Warning,TEXT("Audio clip unavailable: %s %s"),*Path,*Error);
            continue;
        }
        Clips[Index].Append(Info.SampleDataStart,int32(Info.SampleDataSize));
        ClipSeconds[Index]=float(Info.SampleDataSize)/HarborBytesPerSecond;
        PCMBytes+=int32(Info.SampleDataSize);Loaded++;
    }
    for(int32 Index=0;Index<HarborVoiceCount;Index++)Voices[Index]=MakeVoice();
    bReady=true;bLoggedPlayback=false;
    for(int32 Index=0;Index<HarborBedCount;Index++)if(!Clips[Index].IsEmpty()&&Voices[Index])
    {
        Streams[Index]=MakeStream(true);
        Voices[Index]->SetSound(Streams[Index]);
        Voices[Index]->SetVolumeMultiplier(0.f);
        FillBed(Index);
        Voices[Index]->Play();
    }
    for(int32 Index=HarborBedCount;Index<HarborVoiceCount;Index++)if(Voices[Index])
    {
        Streams[Index]=MakeStream(true);
        Streams[Index]->SoundGroup=SOUNDGROUP_Effects;
        Streams[Index]->Priority=1.1f;
        Voices[Index]->SetSound(Streams[Index]);
        Voices[Index]->SetVolumeMultiplier(0.f);
        FillEffect(Index);
        Voices[Index]->Play();
    }
    UE_LOG(LogTideIsland,Display,TEXT("Coastal audio ready: %d/%d original stereo clips, %.2f MiB PCM, %d bounded voices, 44100 Hz."),Loaded,int32(HarborClipCount),PCMBytes/1048576.,HarborVoiceCount);
}

void UIslandSound::FillEffect(int32 Index)
{
    if(!Streams.IsValidIndex(Index)||!Streams[Index])return;
    auto* Wave=Streams[Index].Get();
    const int32 Available=FMath::Max(0,Wave->GetAvailableAudioByteCount());
    constexpr int32 RefillBelow=HarborBytesPerSecond*55/1000;
    constexpr int32 QueueTarget=HarborBytesPerSecond*90/1000;
    if(Available>=RefillBelow)return;
    int32 Remaining=(QueueTarget-Available)/HarborBytesPerFrame*HarborBytesPerFrame;
    const int32 Clip=EffectClips[Index];
    if(Clips.IsValidIndex(Clip))
    {
        const auto& PCM=Clips[Clip];
        int32& Offset=EffectOffsets[Index];
        const int32 Count=FMath::Min(Remaining,PCM.Num()-Offset);
        if(Count>0){Wave->QueueAudio(PCM.GetData()+Offset,Count);Offset+=Count;Remaining-=Count;}
        if(Offset>=PCM.Num())EffectClips[Index]=INDEX_NONE;
    }
    if(Remaining>0)Wave->QueueAudio(QuietFrames.GetData(),Remaining);
}

void UIslandSound::FillBed(int32 Index)
{
    if(!Streams.IsValidIndex(Index)||!Streams[Index]||!Clips.IsValidIndex(Index)||Clips[Index].IsEmpty())return;
    // QueueAudio copies to Unreal's thread-safe FIFO. PCM and offsets are owned by
    // the game thread. No audio-render callback captures this UObject or its bank.
    auto* Wave=Streams[Index].Get();
    const int32 Available=FMath::Max(0,Wave->GetAvailableAudioByteCount());
    constexpr int32 RefillBelow=HarborBytesPerSecond*35/100;
    constexpr int32 QueueTarget=HarborBytesPerSecond*70/100;
    if(Available>=RefillBelow)return;
    int32 Remaining=(QueueTarget-Available)/HarborBytesPerFrame*HarborBytesPerFrame;
    const auto& PCM=Clips[Index];
    while(Remaining>0)
    {
        int32& Offset=BedOffsets[Index];
        const int32 Count=FMath::Min(Remaining,PCM.Num()-Offset);
        Wave->QueueAudio(PCM.GetData()+Offset,Count);
        Offset=(Offset+Count)%PCM.Num();Remaining-=Count;
    }
}

void UIslandSound::Update(AIslandCaptain& Captain,float Delta)
{
    if(!bReady||Source!=&Captain)return;
    const float SafeDelta=FMath::Clamp(Delta,0.f,.25f);
    AudioClock+=FMath::Max(0.f,Delta);
    const float Master=FMath::Clamp(Captain.Volume*.01f,0.f,1.f);
    const float Music=FMath::Clamp(Captain.Music*.01f,0.f,1.f);
    const auto& State=Captain.Game.S;
    const bool InWorld=Captain.IsPlaying;
    const bool Menu=InWorld&&Captain.Page!=EPage::Play&&Captain.Page!=EPage::Plan&&Captain.Page!=EPage::Fishing&&Captain.Page!=EPage::Chat&&Captain.Page!=EPage::Person&&Captain.Page!=EPage::Postcard;
    const bool Paused=InWorld&&Captain.Speed==0;
    const float Evening=InWorld?float(FMath::SmoothStep(17.*60.,20.*60.,double(State.Minute))):.08f;
    const float WeatherWind=State.Weather==Tide::Gale?1.f:State.Weather==Tide::Heat?.42f:.22f;
    const float Rainfall=State.Weather==Tide::Showers?1.f:State.Weather==Tide::Gale?.73f:0.f;
    const float Coast=InWorld?float(Tide::Coast(State.Local,State.Player)):2.f;
    const float Shore=1.f-.58f*FMath::Clamp(Coast/14.f,0.f,1.f);
    const float Ambience=(InWorld?1.f:.62f)*(Menu?.53f:Paused?.67f:1.f);
    const float Score=Music*.46f*(Menu?.83f:Paused?.83f:1.f)*(AudioClock<MusicDuckUntil?.67f:1.f);
    const float Targets[HarborBedCount]=
    {
        Score*(1.f-Evening),Score*Evening,
        Master*.115f*Shore*Ambience*(State.Weather==Tide::Gale?1.48f:1.f),
        Master*.15f*WeatherWind*Ambience,
        Master*.17f*Rainfall*Ambience,
        Master*.14f*Evening*Ambience*(1.f-.83f*Rainfall)
    };
    for(int32 Index=0;Index<HarborBedCount;Index++)if(Voices[Index]&&Streams[Index])
    {
        FillBed(Index);
        BedLevels[Index]=FMath::FInterpTo(BedLevels[Index],Targets[Index],SafeDelta,Index<2?.75f:1.3f);
        const float Level=(Index<2?Music:Master)<=.0001f?0.f:BedLevels[Index];
        Voices[Index]->SetVolumeMultiplier(Level);
    }
    for(int32 Index=HarborBedCount;Index<HarborVoiceCount;Index++)if(Voices[Index])
    {
        FillEffect(Index);
        if(EffectEnds[Index]>0&&AudioClock>=EffectEnds[Index])
        {
            EffectEnds[Index]=0;EffectLevels[Index]=0;Voices[Index]->SetVolumeMultiplier(0.f);
        }
        else if(EffectEnds[Index]>0)Voices[Index]->SetVolumeMultiplier(Master*EffectLevels[Index]);
    }
    if(Master>.001f&&!Menu&&!Paused)
    {
        if(AudioClock>=NextBird)
        {
            NextBird=AudioClock+AudioRandom.FRandRange(14.f,29.f);
            if(Evening<.55f&&Rainfall<.1f)Trigger(HarborBirds,.24f*(InWorld?1.f:.5f),AudioRandom.FRandRange(.94f,1.055f));
        }
        if(AudioClock>=NextGull)
        {
            NextGull=AudioClock+AudioRandom.FRandRange(31.f,54.f);
            if(Evening<.8f&&State.Weather!=Tide::Gale&&Shore>.59f)Trigger(HarborGull,.23f*Shore,AudioRandom.FRandRange(.94f,1.04f));
        }
        if(AudioClock>=NextThunder)
        {
            NextThunder=AudioClock+AudioRandom.FRandRange(33.f,58.f);
            if(InWorld&&State.Weather==Tide::Gale)Trigger(HarborThunder,.38f,AudioRandom.FRandRange(.90f,1.05f));
        }
    }
    if(!bLoggedPlayback&&AudioClock>1.5)
    {
        bLoggedPlayback=true;
        int32 Playing=0,QueuedBytes=0;
        for(int32 Index=0;Index<HarborBedCount;Index++)if(Voices[Index]&&Streams[Index]){Playing+=Voices[Index]->IsPlaying();QueuedBytes+=Streams[Index]->GetAvailableAudioByteCount();}
        UE_LOG(LogTideIsland,Display,TEXT("Coastal audio playback: %d active beds, %.2f s queued per bed, music %d%%, effects %d%%."),Playing,Playing?double(QueuedBytes)/HarborBytesPerSecond/Playing:0.,Captain.Music,Captain.Volume);
    }
#if !UE_BUILD_SHIPPING
    Tide::ReviewIslandAudio(*this,Captain,Delta);
#endif
}

void UIslandSound::Trigger(int32 Clip,float RelativeGain,float Pitch)
{
    if(!bReady||!Source||!Clips.IsValidIndex(Clip)||Clips[Clip].IsEmpty()||RelativeGain<=0||Source->Volume<=0)return;
    int32 Index=HarborBedCount+NextEffectVoice;
    for(int32 Offset=0;Offset<HarborEffectCount;Offset++)
    {
        const int32 Candidate=HarborBedCount+(NextEffectVoice+Offset)%HarborEffectCount;
        if(EffectEnds[Candidate]<=AudioClock){Index=Candidate;break;}
    }
    NextEffectVoice=(Index-HarborBedCount+1)%HarborEffectCount;
    auto* Voice=Voices[Index].Get();if(!Voice||!Streams[Index])return;
    // These persistent waves consume silence between events. Only short FIFO
    // chunks are copied, with no reset or new UObject allocation on a trigger.
    EffectClips[Index]=Clip;EffectOffsets[Index]=0;
    Pitch=FMath::Clamp(Pitch,.85f,1.15f);
    EffectLevels[Index]=FMath::Clamp(RelativeGain,0.f,1.2f);
    EffectEnds[Index]=AudioClock+ClipSeconds[Clip]/Pitch+.16;
    Voice->SetPitchMultiplier(Pitch);
    Voice->SetVolumeMultiplier(Source->Volume*.01f*EffectLevels[Index]);
    FillEffect(Index);
}

void UIslandSound::Play(int I,float Gain)
{
    if(!bReady||!Source||I<0||I>12||Gain<=0||Source->Volume<=0)return;
    const double Cooldown=I==0?.15:I==1?.035:I==3?.10:.065;
    if(AudioClock-LastEffects[I]<Cooldown)return;
    LastEffects[I]=AudioClock;
    static const int32 Mapped[]={HarborGrass0,HarborClick,HarborPlant,HarborChop,HarborHarvest,HarborSave,HarborError,HarborWater,HarborCoin,HarborTalk,HarborStart,HarborBoat,HarborReward};
    static const float Levels[]={.36f,.52f,.70f,.62f,.65f,.61f,.60f,.60f,.64f,.57f,.74f,.64f,.82f};
    int32 Clip=Mapped[I];
    float Pitch=I==0||I==2||I==3||I==4?AudioRandom.FRandRange(.955f,1.045f):1.f;
    if(I==0)
    {
        const auto* Underfoot=Source->Game.Here().At(Tide::Cell(Source->Game.S.Player));
        const bool Road=Underfoot&&Tide::IsRoad(Underfoot->Kind);
        FootstepVariant=(FootstepVariant+1+AudioRandom.RandRange(0,1))%3;
        Clip=(Road?HarborRoad0:HarborGrass0)+FootstepVariant;
    }
    if(I==3&&Source->Planning())Clip=HarborBuild;
    if(I==7&&Source->Page==EPage::Fishing)Clip=HarborFish;
    if(I==10||I==11||I==12)MusicDuckUntil=AudioClock+(I==12?2.6:1.7);
    const float ExtraGain=FMath::Clamp(Gain/FMath::Max(.01f,Source->Volume*.01f),0.f,1.5f);
    Trigger(Clip,Levels[I]*ExtraGain,Pitch);
}

void UIslandSound::Stop()
{
#if !UE_BUILD_SHIPPING
    Tide::CancelIslandAudioReview(*this);
#endif
    bReady=false;
    for(auto Voice:Voices)if(Voice){Voice->Stop();Voice->DestroyComponent();}
    Voices.Empty();Streams.Empty();Clips.Empty();ClipSeconds.Empty();
    BedOffsets.Empty();BedLevels.Empty();EffectLevels.Empty();EffectEnds.Empty();EffectClips.Empty();EffectOffsets.Empty();QuietFrames.Empty();LastEffects.Empty();
    Source=nullptr;
}

