#pragma once
#include "CoreMinimal.h"
#include "IslandSound.generated.h"
class AIslandCaptain;
class UAudioComponent;
class USoundWaveProcedural;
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
    int Channel=0;
    int Offsets[4]={};
    double Next=0;
};



