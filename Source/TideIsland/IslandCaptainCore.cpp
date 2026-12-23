#include "IslandCaptain.h"
#include "IslandSound.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "TideIsland.h"
#include "Kismet/GameplayStatics.h"
void AIslandCaptain::Show(EPage Next,int Selection,int Section)
{
    if(Page==EPage::Play&&Next!=EPage::Play)OldSpeed=Speed;
    Page=Next;Pick=Selection;Tab=Section;Scroll=0;Route.Reset();Intent=FActionTile();
    if(Page==EPage::Play){Speed=OldSpeed?OldSpeed:1;Game.S.Insolvent=0;}
    if(Page==EPage::Build){Plan=FMath::Clamp(Plan,0,Tide::CountKinds-1);Zone=-1;Remove=false;}
}
void AIslandCaptain::UpdateTest(float Dt)
{
    if(!Demo&&!Testing)return;
    T+=Dt;
    if(CaptureMode==TEXT("Title"))return;
    if(T>2.&&Page==EPage::Title)StartNew();
    if(Testing&&T>15.)UGameplayStatics::GetPlayerController(this,0)->ConsoleCommand(TEXT("quit"));
}


