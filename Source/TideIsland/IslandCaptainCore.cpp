#include "IslandCaptain.h"
#include "TideIsland.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Kismet/GameplayStatics.h"
using namespace Tide;

void AIslandCaptain::Show(EPage Next,int Selection,int Section)
{
    if(Page==Next&&Page==EPage::Play)return;
    if(Next==EPage::Saves)RefreshSaves();
    Previous=Page;
    Page=Next;Pick=Selection;Tab=Section;Scroll=0;
    Route.Reset();Pending=Moving=false;Intent=FActionTile();
    Bounce=.32;
    if(Page==EPage::Plan&&Previous!=EPage::Confirm)Offset=Game.S.Player;
    if(Page==EPage::Build){Plan=FMath::Clamp(Plan,0,int(CountKinds)-1);Zone=-1;Remove=false;}
}

void AIslandCaptain::UpdateTest(float Dt)
{
#if !UE_BUILD_SHIPPING
    if(Testing)
    {
        if(T>8.)FPlatformMisc::RequestExit(false);
        return;
    }
    TArray<FString> Views;
    CaptureMode.ParseIntoArray(Views,TEXT("+"),true);
    if(!Views.IsValidIndex(DemoStep))
    {
        if(T>Deadline+.65)FPlatformMisc::RequestExit(false);
        return;
    }
    const FString& View=Views[DemoStep];
    if(Trigger==0)
    {
        if(View==TEXT("Title")||View==TEXT("New"))
        {
            IsPlaying=false;
            Show(View==TEXT("Title")?EPage::Title:EPage::NewGame);
        }
        else
        {
            StartNew();
            if(View==TEXT("Build"))Show(EPage::Build,0,0);
            else if(View==TEXT("Plan")){Plan=Mill;Show(EPage::Plan);Point=FVector2D(2.,-2.);Hover=Nearest(Point);}
            else if(View==TEXT("Market"))Show(EPage::Shop);
            else if(View==TEXT("Night"))Game.Progress(815);
            else if(View==TEXT("Close"))Game.S.Zoom=2700.;
            else if(View==TEXT("Coast")){Game.S.Player=Pt(Game.Here().Dock);Game.S.Camera=143.;Game.S.Zoom=5350.;}
            else if(View==TEXT("Dusk"))Game.Progress(667);
            else if(View==TEXT("Sky")){Game.S.Zoom=13900.;Game.S.Camera=156.;}
            else if(View==TEXT("Autumn")||View==TEXT("Winter"))Game.S.Day=View==TEXT("Autumn")?32:49;
            else if(View==TEXT("Storm"))Game.S.Weather=Gale;
            else if(View==TEXT("Bare"))Show(EPage::Postcard);
            else if(View==TEXT("Map"))Show(EPage::Map);
        }
        Hint=0;Seen=Game.AlertId;MouseOK=false;
        PositionCamera(0,true);
        Trigger=1;Deadline=T+(DemoStep==0?2.25:.88);
        return;
    }
    if(Page==EPage::Plan){Point=FVector2D(2.,-2.);Hover=Nearest(Point);MouseOK=true;}
    else MouseOK=false;
    if(T<Deadline)return;
    if(Trigger==1)
    {
        FString File=FPaths::ProjectSavedDir()/TEXT("Reviews")/(FPaths::MakeValidFileName(View)+TEXT(".png"));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        FScreenshotRequest::RequestScreenshot(File,true,false);
        UE_LOG(LogTideIsland,Display,TEXT("Frame %s at %.2fs"),*View,T);
        Deadline=T+.33;Trigger=2;
    }
    else if(!FScreenshotRequest::IsScreenshotRequested())
    {
        DemoStep++;Trigger=0;Deadline=T;
    }
#endif
}

