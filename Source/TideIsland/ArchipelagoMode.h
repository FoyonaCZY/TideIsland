#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ArchipelagoMode.generated.h"

UCLASS()
class TIDEISLAND_API AArchipelagoMode:public AGameModeBase
{
    GENERATED_BODY()
public:
    AArchipelagoMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* P) override;
private:
    UPROPERTY() TObjectPtr<class APlayerStart> Berth;
};

