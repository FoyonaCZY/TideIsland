#include "ArchipelagoMode.h"
#include "GameFramework/PlayerStart.h"
#include "IslandCaptain.h"
#include "HarborHUD.h"

AArchipelagoMode::AArchipelagoMode()
{
    DefaultPawnClass=AIslandCaptain::StaticClass();
    HUDClass=AHarborHUD::StaticClass();
}
AActor* AArchipelagoMode::ChoosePlayerStart_Implementation(AController* P)
{
    if(!Berth) Berth=GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,185),FRotator::ZeroRotator);
    return Berth.Get();
}

