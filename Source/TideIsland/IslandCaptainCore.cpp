#include "IslandCaptain.h"
#include "HarborFishing.h"
#include "IslandArt.h"
#include "IslandPlaytest.h"
#include "IslandReel.h"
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
    if(Designing()&&Previous!=EPage::Confirm&&Previous!=EPage::Plan&&Previous!=EPage::Build){Offset=Game.S.Player;Chosen=0;}
    if(Page==EPage::Build){Plan=FMath::Clamp(Plan,0,int(CountKinds)-1);DropTool();}
}

void AIslandCaptain::UpdateTest(float Dt)
{
#if TIDE_TOOLS
    if(Tide::ReelActive()){Tide::RunReel(*this);return;}
    if(CaptureMode==TEXT("Art")||CaptureMode==TEXT("Plants")||CaptureMode==TEXT("CommunityArt")||CaptureMode==TEXT("Activities")||CaptureMode.StartsWith(TEXT("Sprites")))
    {
        if(T<2.5)return;
        if(!Tide::BakeIllustration(*this,DemoStep++))FPlatformMisc::RequestExit(false);
        return;
    }
    if(Testing)
    {
        Tide::RunPlaytest(*this,Dt);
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
    FString SceneView=View;
    bool Late=SceneView.RemoveFromStart(TEXT("Late"));
    const bool Public=SceneView.RemoveFromStart(TEXT("Public"));Late|=Public;
    const bool Stories=SceneView.RemoveFromStart(TEXT("Stories"));Late|=Stories;
    const bool AllWorks=SceneView.RemoveFromStart(TEXT("AllWorks"));Late|=AllWorks;
    if(Trigger==0)
    {
        if(SceneView==TEXT("Title")||SceneView==TEXT("New")||SceneView==TEXT("NewLook"))
        {
            IsPlaying=false;
            Show(SceneView==TEXT("Title")?EPage::Title:EPage::NewGame);
            if(SceneView==TEXT("NewLook")){Coat=3;Hat=1;Hair=2;}
        }
        else
        {
            StartNew();
            if(Late)
            {
                if(Game.Load(Stories?TEXT("TideReview_Stories"):AllWorks?TEXT("TideReview_AllCommunity"):Public?TEXT("TideReview_Community"):TEXT("TideReview_Grown")))
                {
                    if(Game.S.Local!=0)Game.Travel(0);
                    Game.Progress(FMath::Max(0,570-Game.S.Minute));Game.NewDay=false;
                }
                else UE_LOG(LogTideIsland,Error,TEXT("Mature review snapshot unavailable"));
            }
            if(SceneView==TEXT("Build"))Show(EPage::Build,0,0);
            else if(SceneView==TEXT("Plan")){Plan=Mill;Show(EPage::Plan);Point=FVector2D(2.,-2.);Hover=Nearest(Point);}
            else if(SceneView==TEXT("Market"))Show(EPage::Shop);
            else if(SceneView==TEXT("Night"))Game.Progress(815);
            else if(SceneView==TEXT("Close"))Game.S.Zoom=2700.;
            else if(SceneView==TEXT("Coast")){Game.S.Player=Pt(Game.Here().Dock);Game.S.Camera=143.;Game.S.Zoom=5350.;}
            else if(SceneView==TEXT("Dusk"))Game.Progress(667);
            else if(SceneView==TEXT("Sky")){Game.S.Zoom=13900.;Game.S.Camera=156.;}
            else if(SceneView==TEXT("Autumn")||SceneView==TEXT("Winter"))Game.S.Day=SceneView==TEXT("Autumn")?32:49;
            else if(SceneView==TEXT("Storm"))Game.S.Weather=Gale;
            else if(SceneView.StartsWith(TEXT("Keepsake")))
            {
                const int Arc=FCString::Atoi(*SceneView.Mid(8));
                const int Facilities[]={Greenhouse,Pier,Museum,Inn,Cafe,Camp};
                if(Arc>=0&&Arc<6)if(const auto* Site=Game.Here().ById(Game.Here().Nearest(Facilities[Arc],Cell(Game.S.Player))))
                {
                    Game.S.Player=Pt(Game.Map().Approach(Site->Cell,Cell(Game.S.Player)));
                    Game.S.Zoom=2450.;Game.S.Camera=26.+Site->Turn*90.;Show(EPage::Postcard);
                    UE_LOG(LogTideIsland,Display,TEXT("Visual camera at earned story keepsake arc %d, real saved story completion, no progress mutation"),Arc);
                }
            }
            else if(SceneView.StartsWith(TEXT("Site")))
            {
                const int Id=FCString::Atoi(*SceneView.Mid(4));
                FIntPoint Site;const auto* Definition=CommunityProjectDefinition(Id);
                if(Definition&&Game.CommunityProjectSite(Id,Site))
                {
                    if(Definition->Island!=Game.S.Local)Game.Travel(Definition->Island);
                    Game.S.Player=Pt(Game.Map().Approach(Site,Cell(Game.S.Player)));
                    Game.S.Zoom=2850.;Game.S.Camera=143.;Show(EPage::Postcard);
                    UE_LOG(LogTideIsland,Display,TEXT("Visual camera placement at actual project %d, completed stage %d, save %s"),Id,Game.S.CommunityProjects[Id].Stage,Public?TEXT("TideReview_Community"):TEXT("TideReview_Grown"));
                }
            }
            else if(SceneView==TEXT("Bare"))Show(EPage::Postcard);
            else if(SceneView==TEXT("Map"))Show(EPage::Map);
            else
            {
                const TMap<FString,EPage> Pages={
                    {TEXT("Team"),EPage::Team},{TEXT("Match"),EPage::Match},{TEXT("Stamps"),EPage::Stamps},{TEXT("Finance"),EPage::Treasury},{TEXT("Journal"),EPage::Journal},{TEXT("Citizens"),EPage::Citizens},
                    {TEXT("Person"),EPage::Person},{TEXT("Chat"),EPage::Chat},{TEXT("Customs"),EPage::Customs},
                    {TEXT("Freight"),EPage::Freight},{TEXT("Project"),EPage::Project},{TEXT("Stocks"),EPage::Stocks},
                    {TEXT("Pantry"),EPage::Pantry},{TEXT("Workshop"),EPage::Workshop},{TEXT("Settings"),EPage::Settings},
                    {TEXT("Help"),EPage::Help},{TEXT("Saves"),EPage::Saves},{TEXT("Pause"),EPage::Pause},
                    {TEXT("Closing"),EPage::Closing},{TEXT("Failure"),EPage::Failure},{TEXT("Ending"),EPage::Ending},
                    {TEXT("Event"),EPage::Event},{TEXT("Fishing"),EPage::Fishing},{TEXT("Community"),EPage::Community}
                };
                FString Base=SceneView;int Section=0;int Sep=INDEX_NONE;
                if(SceneView.FindChar(TCHAR('_'),Sep)){Base=SceneView.Left(Sep);Section=FCString::Atoi(*SceneView.Mid(Sep+1));}
                if(const EPage* Target=Pages.Find(Base))
                {
                    if(*Target==EPage::Closing){Game.Progress(Dusk-Game.S.Minute);Game.NewDay=false;}
                    if(*Target==EPage::Event)Game.S.Event=0;
                    if(*Target==EPage::Fishing)Harbor::FishingDemo(*this);
                    if(*Target==EPage::Failure){Game.Change(Events,-2400);Game.S.Insolvent=1;Game.S.Negative=4;}
                    if(*Target==EPage::Project)Focus=Game.Here().Places.FindByPredicate([](auto& B){return B.Kind==Home;})->Id;
                    if(*Target==EPage::Person||*Target==EPage::Chat)Focus=Game.Here().People[1].Id;
                    Show(*Target,Focus,Section);
                }
            }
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
