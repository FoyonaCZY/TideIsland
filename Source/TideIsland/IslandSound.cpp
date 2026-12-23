#include "IslandSound.h"
#include "IslandCaptain.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
void UIslandSound::Start(AIslandCaptain* Captain)
{
    Source=Captain;Clips.SetNum(4);Voices.SetNum(4);Streams.SetNum(4);
    for(int i=0;i<4;i++)
    {
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(22050);Wave->NumChannels=1;Wave->Duration=INDEFINITELY_LOOPING_DURATION;Wave->bLooping=true;
        Streams[i]=Wave;Voices[i]=UGameplayStatics::SpawnSound2D(this,Wave,0.f,1.f,0.f,nullptr,true);Offsets[i]=0;
    }
}
void UIslandSound::Update(AIslandCaptain& Captain,float Delta){if(!Captain.IsPlaying)return;}
void UIslandSound::Play(int,float){}
void UIslandSound::Stop(){for(auto Voice:Voices)if(Voice)Voice->Stop();}

