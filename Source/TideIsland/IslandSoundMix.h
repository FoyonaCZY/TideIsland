#pragma once
#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "IslandSoundMix.generated.h"

namespace Tide::Sound {class FDesk;}

// The one voice the engine hears. Its samples come from the desk, on the sound thread, without touching any other object.
UCLASS()
class UIslandMix : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    TSharedPtr<Tide::Sound::FDesk,ESPMode::ThreadSafe> Desk;
    virtual int32 OnGeneratePCMAudio(TArray<uint8>& Out,int32 Samples) override;
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override{return Audio::EAudioMixerStreamDataFormat::Float;}
};
