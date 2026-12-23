#pragma once
#include "CoreMinimal.h"
#include "IslandSound.generated.h"
class AIslandCaptain;
class UAudioComponent;
class USoundWaveProcedural;
class UIslandSound;
#if !UE_BUILD_SHIPPING
namespace Tide
{
void ReviewIslandAudio(UIslandSound& Sound,AIslandCaptain& Captain,float Dt);
void CancelIslandAudioReview(UIslandSound& Sound);
}
#endif
UCLASS()
class TIDEISLAND_API UIslandSound:public UObject
{
    GENERATED_BODY()
public:
    void Start(AIslandCaptain* Captain);
    void Update(AIslandCaptain& Captain,float Dt);
    void Play(int I,float Gain=1.f);
    void Stop();
private:
    UPROPERTY() TObjectPtr<AIslandCaptain> Source;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
    UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> Streams;
    TArray<TArray<uint8>> Clips;
    TArray<float> ClipSeconds;
    TArray<int32> BedOffsets;
    TArray<float> BedLevels;
    TArray<float> EffectLevels;
    TArray<double> EffectEnds;
    TArray<int32> EffectClips;
    TArray<int32> EffectOffsets;
    TArray<uint8> QuietFrames;
    TArray<double> LastEffects;
    FRandomStream AudioRandom;
    int32 NextEffectVoice=0;
    int32 FootstepVariant=0;
    double AudioClock=0;
    double NextBird=8;
    double NextGull=22;
    double NextThunder=28;
    double MusicDuckUntil=0;
    bool bReady=false;
    bool bLoggedPlayback=false;
    USoundWaveProcedural* MakeStream(bool Looping);
    UAudioComponent* MakeVoice();
    void FillBed(int32 Index);
    void FillEffect(int32 Index);
    void Trigger(int32 Clip,float RelativeGain,float Pitch=1.f);
#if !UE_BUILD_SHIPPING
    friend void Tide::ReviewIslandAudio(UIslandSound& Sound,AIslandCaptain& Captain,float Dt);
    friend void Tide::CancelIslandAudioReview(UIslandSound& Sound);
#endif
};



