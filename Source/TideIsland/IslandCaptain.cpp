#include "IslandCaptain.h"
#include "IslandPolitics.h"
#include "HarborNight.h"
#include "IslandTune.h"
#include "HarborIntro.h"
#include "HarborStore.h"
#include "HarborStart.h"
#include "HarborFishing.h"
#include "HarborPhoto.h"
#include "HarborParty.h"
#include "HarborSurf.h"
#include "HarborGuide.h"
#include "HarborAtlas.h"
#include "HarborPeople.h"
#include "HarborRegulars.h"
#include "HarborRest.h"
#include "HarborPlace.h"
#include "GameFramework/GameUserSettings.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandFx.h"
#include "IslandSound.h"
#include "IslandPerformance.h"
#include "IslandReel.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"

using namespace Tide;
AIslandCaptain::AIslandCaptain()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("WalkingOrigin"));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("HarborLens"));
    Lens->SetupAttachment(RootComponent);
    Lens->SetUsingAbsoluteLocation(true);
    Lens->SetUsingAbsoluteRotation(true);
    Lens->bUsePawnControlRotation=false;
    Lens->FieldOfView=36;
    Lens->PostProcessSettings.bOverride_AutoExposureMethod=true;
    Lens->PostProcessSettings.AutoExposureMethod=AEM_Manual;
    Lens->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Lens->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;
    Lens->PostProcessSettings.AutoExposureBias=0;
    // Grade, tone curve and vignette are done by M_Finish. The engine tonemapper stays neutral as a fallback.
    Lens->PostProcessSettings.bOverride_ToneCurveAmount=true;
    Lens->PostProcessSettings.ToneCurveAmount=0;
    Lens->PostProcessSettings.bOverride_ExpandGamut=true;
    Lens->PostProcessSettings.ExpandGamut=0;
    Lens->PostProcessSettings.bOverride_BlueCorrection=true;
    Lens->PostProcessSettings.BlueCorrection=0;
    Lens->PostProcessSettings.bOverride_VignetteIntensity=true;
    Lens->PostProcessSettings.VignetteIntensity=0;
    // Only what is brighter than white paper glows.
    Lens->PostProcessSettings.bOverride_BloomIntensity=true;
    Lens->PostProcessSettings.BloomIntensity=.75f;
    Lens->PostProcessSettings.bOverride_BloomThreshold=true;
    Lens->PostProcessSettings.BloomThreshold=1.05f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionIntensity=true;
    Lens->PostProcessSettings.AmbientOcclusionIntensity=.85f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionPower=true;
    Lens->PostProcessSettings.AmbientOcclusionPower=1.6f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadius=true;
    Lens->PostProcessSettings.AmbientOcclusionRadius=95.f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadiusInWS=true;
    Lens->PostProcessSettings.AmbientOcclusionRadiusInWS=true;
    // The long lens stands far away, so contact shade must not fade with distance.
    Lens->PostProcessSettings.bOverride_AmbientOcclusionFadeDistance=true;
    Lens->PostProcessSettings.AmbientOcclusionFadeDistance=90000.f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionFadeRadius=true;
    Lens->PostProcessSettings.AmbientOcclusionFadeRadius=20000.f;
    Lens->PostProcessSettings.bOverride_FilmGrainIntensity=true;
    Lens->PostProcessSettings.FilmGrainIntensity=0.f;
}
void AIslandCaptain::BeginPlay()
{
    Super::BeginPlay();
    Demo=FParse::Value(FCommandLine::Get(),TEXT("TideCapture="),CaptureMode);
    Demo|=Tide::ReelActive();
    Testing=FParse::Param(FCommandLine::Get(),TEXT("TideVerify"));Newcomer=Testing&&FParse::Param(FCommandLine::Get(),TEXT("TideNewcomer"));
    int PerformanceFrames=0;Reviewing=FParse::Value(FCommandLine::Get(),TEXT("TidePerformance="),PerformanceFrames);
    ManualReview=FParse::Param(FCommandLine::Get(),TEXT("TideManualReview"));Reviewing|=ManualReview;
    if(auto* PC=GetWorld()->GetFirstPlayerController())
    {
        PC->bShowMouseCursor=true;
        PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
        PC->SetViewTarget(this);
    }
    SetPrefs(false);
    RefreshSaves();
    Game.StartGame(1,173,0);
    Scene=GetWorld()->SpawnActor<ACoastalScene>(FVector::ZeroVector,FRotator::ZeroRotator);
    Audio=NewObject<UIslandSound>(this);
    Audio->Start(this);
    if(Demo||Testing)
    {
        if(CaptureMode!=TEXT("Title"))StartNew();
    }
    if(!Demo&&!Testing&&!Reviewing)OpenTitle();
    PositionCamera(.1f,true);
    if(Scene)Scene->Sync(*this,0.f);
    UE_LOG(LogTideIsland,Display,TEXT("Harbor ready. %d residents, %d lots, %d natural sites"),Game.S.Population(),Game.Here().Places.Num(),Game.Here().Nodes.Num());
}
void AIslandCaptain::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsPlaying&&Page!=EPage::Film&&!Testing&&!Demo&&!Reviewing&&Reason!=EEndPlayReason::EndPlayInEditor)Game.Save(SlotName(3));
    if(Audio)Audio->Stop();
    Super::EndPlay(Reason);
}
namespace
{
void Picture(int Quality,int Render)
{
    auto Set=[](const TCHAR* Name,int Value){if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByGameOverride);};
    Set(TEXT("r.ShadowQuality"),Quality==0?0:Quality+2);
    Set(TEXT("r.Shadow.FilterMethod"),Quality>=2?1:0);
    Set(TEXT("r.ScreenPercentage"),(Quality==0?80:Quality==1?77:100)*Render/100);
    Set(TEXT("r.AntiAliasingMethod"),Quality==0?2:4); // TSR keeps thin lines still while the camera moves
    Set(TEXT("r.BloomQuality"),Quality==0?0:4);
}
}
void AIslandCaptain::SetPrefs(bool Write)
{
    if(Testing||Demo||Reviewing)
    {
        // The performance check can measure one quality: -TideQuality=0..3
        if(int Asked=2;Reviewing&&FParse::Value(FCommandLine::Get(),TEXT("TideQuality="),Asked)){Quality=FMath::Clamp(Asked,0,3);Picture(Quality,100);}
        return;
    }
    FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TideOptions.ini"));
    if(Write)Tide::OpenOptions(File);
    auto Int=[&](const TCHAR* Key,int& Value,int Lo,int Hi){
        if(Write)GConfig->SetInt(TEXT("Tide"),Key,Value,File);
        else GConfig->GetInt(TEXT("Tide"),Key,Value,File);
        Value=FMath::Clamp(Value,Lo,Hi);
    };
    Int(TEXT("Effects"),Volume,0,100);if(!Write)Ambience=Volume;Int(TEXT("Ambience"),Ambience,0,100);if(int Old=0;!Write&&!GConfig->GetInt(TEXT("Tide"),TEXT("Graphics"),Old,File))Untuned=true;Int(TEXT("Graphics"),Quality,0,3);Int(TEXT("Render"),Render,40,100);
    Int(TEXT("UIScale"),HudScale,85,120); Int(TEXT("HourLength"),Duration,6,60);
    int Guide=ShowGuide,Nameplates=Labels,Reduce=Subtle,Rim=Edges,Pin=Pinned;
    Int(TEXT("EdgeScroll"),Rim,0,1);Int(TEXT("ReportStops"),Pin,0,1);Edges=(Rim!=0);Pinned=(Pin!=0);
    Int(TEXT("Guide"),Guide,0,1);Int(TEXT("Names"),Nameplates,0,1);Int(TEXT("ReduceMotion"),Reduce,0,1);
    ShowGuide=(Guide!=0);Labels=(Nameplates!=0);Subtle=(Reduce!=0);
    if(Write)GConfig->Flush(false,File);
    Picture(Quality,Render);
}
void AIslandCaptain::Sfx(int I){if(Audio&&!Testing)Audio->Play(I);}
void AIslandCaptain::OnNotice()
{
    if(Seen==Game.AlertId)return;
    Seen=Game.AlertId;Hint=4.2;
    if(!Game.GoodNews)Sfx(6);
}
void AIslandCaptain::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Scene||Game.S.Lands.Num()!=Islands)return;
    Tide::TuneQuality(*this);
    Tide::ReviewPerformance(*this,Dt); // before any work: behind the 30 Hz crowd tick even frames would look like 29 and 4 ms
    Dt=FMath::Min(Dt,.10f);
    T+=Dt;
    if(Page==EPage::Play||!IsPlaying||Page==EPage::Postcard||Page==EPage::Pause||Page==EPage::Ending)Ambient+=Dt;
    Hint=FMath::Max(0.,Hint-Dt);
    ActionTime=FMath::Max(0.,ActionTime-Dt);
    BurstLife=FMath::Max(0.,BurstLife-Dt);
    Bounce=FMath::Max(0.,Bounce-Dt);
    MouseOK=Pointer();
    if((!Demo&&!Testing)||Lensing.Keys) HandleInput(Dt);
    Harbor::NightTick(*this,Dt);
    if(Page==EPage::Play||Page==EPage::Fishing||Beside())UpdateGame(Dt);
    // Behind the title people go about their day. Nothing of it is kept.
    if(!IsPlaying&&!Testing&&!Demo&&(Page==EPage::Title||Page==EPage::NewGame)&&Game.S.Minute<21*60)
    {
        MenuClock+=Dt*60./Duration;
        if(MenuClock>=1.){const int Minutes=int(MenuClock);MenuClock-=Minutes;Game.Progress(Minutes);Game.S.Event=-1;}
    }
    if(Signing>0){Signing+=Dt;if(Signing>.5){Signing=0;StartNew();}}
    if(Demo||Testing)UpdateTest(Dt);
    for(auto* Module:Modules())Module->Tick(*this,Dt);
    Harbor::StartTick(*this);
    PositionCamera(Dt);
    OnNotice();
    Scene->Sync(*this,Dt);
    if(Audio)Audio->Update(*this,Dt);
}
void AIslandCaptain::UpdateGame(float Dt)
{
    const bool Rod=IsPlaying&&Page==EPage::Fishing; // the island takes it slowly then, and closing time waits for whoever has one on the hook
    if((Rod||Simulating())&&((!Demo&&!Testing)||Lensing.Clock))
    {
        ClockDelta+=Rod?Angling.Stage>=EAngle::Wait&&Game.S.Minute>=Dusk-2?0.:Dt*Harbor::FishingPace:Dt*60.*Speed/Duration*Harbor::GuidePace(*this);
        if(ClockDelta>=1.){int Minutes=int(ClockDelta);ClockDelta-=Minutes;Advance(Minutes);}
    }
}
bool AIslandCaptain::Simulating()const{return IsPlaying&&(Page==EPage::Play||Page==EPage::Fishing||Beside())&&Speed>0&&!Harbor::NightHolds(*this);}
void AIslandCaptain::Advance(int Minutes)
{
    Game.Progress(Minutes);
    // Voted out: the clock stands still at the count, eight in the evening, and no new day will come to show it.
    if(Game.S.Politics.Lost&&!Game.NewDay){ClockDelta=0;if(Page!=EPage::Election){Show(EPage::Election);Sfx(SfxFlop);}return;}
    if(Game.NewDay)
    {
        Game.NewDay=false;
        ClockDelta=0;
        const auto& Vote=Game.S.Politics;const bool Lost=Vote.Lost,Counted=Vote.VoteDay>0&&Vote.VoteDay>=Game.S.Day-1;
        if(!Testing&&!Demo&&!Reviewing&&!Lost&&Game.Save(SlotName(3)))Harbor::PictureOfTown(*this,3);
        if(!Demo&&!Reviewing&&!Lost&&Game.S.Day==Vote.NextVote-Tide::CampaignDays)Game.Save(SlotName(5)); // a test has a slot of its own
        Show(Game.S.Insolvent?EPage::Failure:Counted?EPage::Election:EPage::Closing);
        if(!Game.S.Insolvent&&!Counted)Harbor::NightFalls(*this);
        Sfx(Game.S.Insolvent||Counted&&Lost?SfxFlop:SfxDay);
        return;
    }
    /* A goal that is reached opens its page, once: nobody has to notice that a card changed its colour. */
    static int Told=-1;const int Goal=Epoch*100+Game.S.Chapter;
    if(Page==EPage::Play&&!Testing&&!Reviewing&&(!Demo||Lensing.Clock)&&Told!=Goal&&Game.S.Chapter<Tide::StoryCount&&Game.Objective()>=100){Told=Goal;ClockDelta=0;Show(EPage::Journal);Sfx(12);}
}
void AIslandCaptain::PositionCamera(float Dt,bool Snap)
{
    const bool Menu=!IsPlaying;
    auto& S=Game.S;
    bool Map=Page==EPage::Map;
    FVector2D Target=S.Player;
    double Yaw=S.Camera,Zoom=S.Zoom,Pitch=-47.,Lift=85.,Wide=36.,Rate=9.;
    // Close up the view is lower and shows faces, from far away it looks down on the whole town.
    if(!Menu)Pitch=Zoom<5350.?FMath::Lerp(-35.,-47.,FMath::Clamp((Zoom-1500.)/3850.,0.,1.)):FMath::Lerp(-47.,-57.,FMath::Clamp((Zoom-5350.)/10650.,0.,1.));
    if(!Menu)Harbor::ArrivalView(*this,Target,Yaw,Pitch,Zoom);
    if(const double Slow=Harbor::ArrivalRate();Slow>0)Rate=Slow;
    const bool Film=Harbor::FilmOn(*this)&&Harbor::FilmView(*this,Target,Yaw,Pitch,Zoom,Lift,Wide);
    if(Film)Snap=true;
    else if(Harbor::StartView(*this,Target,Yaw,Pitch,Zoom,Lift,Wide)){}
    else if(Menu)
    {
        Target=FVector2D(-1.8,.6);Yaw=147.+(Subtle?0:FMath::Sin(Ambient*.072)*7.);
        Pitch=-34.;Zoom=7150.;
        if(Page==EPage::Title)Target+=FVector2D(-FMath::Sin(Yaw*PI/180.),FMath::Cos(Yaw*PI/180.))*(-1.9);
    }
    else if(Map)Harbor::AtlasCamera(*this,Target,Yaw,Pitch,Zoom);
    else if(Page==EPage::Pause||Page==EPage::Ending)Harbor::RestCamera(*this,Target,Yaw,Pitch,Zoom);
    else if(Designing())
    {
        Target=Offset;Zoom=FMath::Clamp(Zoom*1.34,4900.,17500.);Pitch=-59.;
    }
    else if(Page==EPage::Shift)
    {
        // From the street, the counter in the upper middle and the controls below it.
        if(auto* B=Game.Here().ById(Rush.Place)){Yaw=B->Turn*90.+8.;Target=Pt(B->Cell)+FVector2D(FRotator(0,B->Turn*90.,0).RotateVector(FVector(-1.02,0,0)));}
        Zoom=1560.;Pitch=-25.;
    }
    else if(Page==EPage::Errand)
    {
        // Looks ahead of the ride and stays high enough to see over the roofs.
        Target=S.Player+Errand.Way*.42;Zoom=Errand.Mode!=FErrand::Race?3750.+FMath::Min(800.,Errand.Way.Size()*140.):3350.;Pitch=-54.;
    }
    else if(Harbor::PartyView(*this,Target,Yaw,Pitch,Zoom,Lift)){}
    else if(Harbor::StoreCamera(*this,Target,Yaw,Pitch,Zoom,Lift,Wide)){}
    else if(Page==EPage::Closing)
    {
        // The report covers the right, so the town moves to the left, and turns a little while the night goes by.
        Zoom=FMath::Clamp(Zoom,5600.,9000.);Pitch=-44.;if(!Subtle)Yaw+=Harbor::NightTurn()<0?0.:7.*(1.-Harbor::NightTurn());
        const double Turn_=FMath::DegreesToRadians(Yaw);Target+=FVector2D(-FMath::Sin(Turn_),FMath::Cos(Turn_))*(Zoom*.16/Unit);
    }
    else if(Page==EPage::Project)Harbor::PlaceCamera(*this,Target,Yaw,Pitch,Zoom);
    else if(Page==EPage::Chat||Page==EPage::Person||Page==EPage::StoryReward)
        Harbor::PeopleCamera(*this,Target,Yaw,Pitch,Zoom);
    else if(Page==EPage::Regular)Harbor::RegularCamera(*this,Target,Yaw,Pitch,Zoom);
    else if(Page==EPage::Fishing&&Angling.Stage!=EAngle::Off)
    {
        const auto Q=Harbor::FishingView(*this);Target=Q.At;Yaw=Q.Yaw;Pitch=Q.Pitch;Lift=Q.Lift;Wide=Q.Fov;Rate=Q.Rate;Zoom=Q.Reach*FMath::Tan(FMath::DegreesToRadians(Q.Fov*.5))/FMath::Tan(FMath::DegreesToRadians(27.5));
    }
    else if(Page==EPage::Postcard){Target=Harbor::Finder.At;Yaw=Harbor::Finder.Yaw;Pitch=Harbor::Finder.Pitch;Zoom=Harbor::Finder.Zoom;}
    if(Lensing.Camera){Target=Lensing.Look;Yaw=Lensing.Yaw;Pitch=Lensing.Pitch;Zoom=Lensing.Zoom;Lift=Lensing.Lift;Wide=36.;Snap=true;}
    const double L=Snap||Subtle?1.:1.-FMath::Exp(-Dt*Rate);
    LiveZoom=FMath::Lerp(LiveZoom,Zoom,L);
    LiveYaw+=FMath::FindDeltaAngleDegrees(LiveYaw,Yaw)*L;
    Angle=FMath::Lerp(Angle,Pitch,L);LiveFov=FMath::Lerp(LiveFov,Wide,L);LiveLift=FMath::Lerp(LiveLift,Lift,L);
    Cam=FMath::Lerp(Cam,Target,L);
    const FRotator R(Angle,LiveYaw,0);
    LookAt=WorldAt(S.Local,Cam,LiveLift);
    SetActorLocation(WorldAt(S.Local,S.Player,4.));
    // A long lens from further away. Zoom keeps the framing it always had with the old 55 degree lens.
    const double Fov=Lensing.Fov>0?Lensing.Fov:LiveFov;
    LensReach=LiveZoom*FMath::Tan(FMath::DegreesToRadians(27.5))/FMath::Tan(FMath::DegreesToRadians(Fov*.5));
    Lens->SetFieldOfView(float(Fov));
    Lens->SetWorldLocationAndRotation(LookAt-R.Vector()*LensReach,Scene&&Scene->Fx&&!Menu&&!Map?R+Scene->Fx->Tremble():R);
    if(Harbor::TankOpen(*this)){FVector Eye;FRotator Look;double Open=60;Harbor::TankLens(*this,Eye,Look,Open);Lens->SetFieldOfView(float(Open));Lens->SetWorldLocationAndRotation(Eye,Look);}
    Harbor::SurfLens(*this);
}
void AIslandCaptain::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Super::CalcCamera(Dt,View);
    // Nothing stands between the lens and the rooftops, so shadow detail starts there.
    const double Steep=FMath::DegreesToRadians(FMath::Clamp(-Angle+12.,5.,90.)),Roofs=LensReach>13000.?3300.:1000.;
    View.PerspectiveNearClipPlane=float(FMath::Max(12.,(View.Location.Z-Roofs)/FMath::Sin(Steep)*.94));
    if(const double Clip=Harbor::FishingClip(*this,View);Clip>0)View.PerspectiveNearClipPlane=float(Clip);
}
bool AIslandCaptain::Pointer()
{
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(!PC)return false;
    float X=0,Y=0;
    if(Lensing.Pointer){X=float(Lensing.Cursor.X);Y=float(Lensing.Cursor.Y);}
    else if(!PC->GetMousePosition(X,Y))return false;
    Cursor=FVector2D(X,Y);
    FVector Ray,Dir;
    if(!PC->DeprojectScreenPositionToWorld(X,Y,Ray,Dir)||Dir.Z>=-.02)return false;
    double H=70;
    for(int n=0;n<4;n++)
    {
        FVector W=Ray+(H-Ray.Z)/Dir.Z*Dir;
        Point=FVector2D(W.X,W.Y)/Unit;
        H=Ground(Game.S.Local,Point);
    }
    Hover=Nearest(Point);
    return true;
}
void AIslandCaptain::StartNew()
{
    const bool First=ShowGuide&&!Demo&&(!Testing||Newcomer)&&!Reviewing;Game.Guided=First;Game.Founded=Country;
    Game.StartGame(Difficulty,(Demo||Testing||Reviewing)?173:FMath::RandRange(1,10000000),Heritage);Game.Guided=false;
    Game.S.Hair=Hair;Game.S.Color=Coat;Game.S.Hat=Hat;
    ++Epoch;IsPlaying=true;Crossed=false;Speed=OldSpeed=1;ClockDelta=0;Glide=FVector2D::ZeroVector;Holding=0;Style=0;Plan=Road;Rotate=0;Zone=-1;Remove=false;
    FirstRun=First;
    Show(EPage::Play);
    if(FirstRun)Harbor::StartFilm(*this);
    PositionCamera(0,true);Sfx(10);
}
FString AIslandCaptain::SlotName(int Index)const
{
    const TCHAR* Slots[]={TEXT("State_A"),TEXT("State_B"),TEXT("State_C"),TEXT("State_Auto"),TEXT("State_Quick"),TEXT("State_Campaign")};
    if(ManualReview)return FString::Printf(TEXT("TideManual_%d"),Index);
    return (Demo||Testing||Reviewing)?FString::Printf(TEXT("TideQA_%d"),Index):FString(Slots[FMath::Clamp(Index,0,5)]);
}
void AIslandCaptain::Save(int Which)
{
    if(!IsPlaying||Which<0||Which>=5)return;
    if(Game.Save(SlotName(Which))){Harbor::PictureOfTown(*this,Which);Sfx(5);RefreshSaves();}
}
void AIslandCaptain::Load(int Which)
{
    if(Which<0||Which>=5)return;
    if(Game.Load(SlotName(Which)))
    {
        ++Epoch;IsPlaying=true;Crossed=Game.S.Chapter==StoryCount;Speed=1;ClockDelta=0;FirstRun=false;
        Show(Game.S.Insolvent?EPage::Failure:Game.S.Politics.Lost?EPage::Election:EPage::Play);PositionCamera(0,true);Sfx(10);
    }
}
void AIslandCaptain::ReloadCampaign()
{
    if(!Game.Load(SlotName(5)))return;
    ++Epoch;IsPlaying=true;Speed=0;OldSpeed=1;ClockDelta=0;FirstRun=false;
    Show(EPage::Election);PositionCamera(0,true);Sfx(SfxDay);
}
bool AIslandCaptain::Fullscreen()const
{
    const auto* User=GEngine?GEngine->GetGameUserSettings():nullptr;
    return User&&User->GetFullscreenMode()!=EWindowMode::Windowed;
}
void AIslandCaptain::SetFullscreen(bool On)
{
    auto* User=GEngine?GEngine->GetGameUserSettings():nullptr;
    if(!User||Testing||Demo||Reviewing)return;
    const FIntPoint Desk=User->GetDesktopResolution();
    User->SetFullscreenMode(On?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
    User->SetScreenResolution(On?Desk:FIntPoint(FMath::Min(1600,Desk.X*4/5),FMath::Min(900,Desk.Y*4/5)));
    User->ApplyResolutionSettings(false);User->SaveSettings();
}
void AIslandCaptain::OpenTitle()
{
    RefreshSaves();IsPlaying=false;
    // Your own island if there is one, at the hour it is where you are.
    bool Mine=false;
    if(!Testing)for(int I:{3,4,0,1,2})if(!Mine&&!SaveLabels[I].IsEmpty())Mine=Game.Load(SlotName(I));
    if(!Mine&&(Testing||!Game.Showcase()))Game.StartGame(1,173,0);
    auto& S=Game.S;const FDateTime Now=FDateTime::Now();
    if(!Testing)S.Minute=FMath::Clamp(Now.GetHour()*60+Now.GetMinute(),7*60+30,20*60+40)/5*5;
    if(S.Weather>=Showers)S.Weather=Cloudy;
    if(S.Local!=0&&S.Lands[0].Owned){S.Local=0;S.Player=FVector2D(0,-1);}
    S.Event=-1;Game.NewDay=Game.NewEvent=false;++Epoch;++Game.SceneRevision;MenuClock=0;Signing=0;
    Show(EPage::Title);PositionCamera(0,true);
}
void AIslandCaptain::RefreshSaves()
{
    SaveLabels.SetNum(5);
    for(int i=0;i<5;i++) SaveLabels[i]=Game.Summary(SlotName(i));
}
void AIslandCaptain::BeginTrip(int I)
{
    if(Game.Travel(I)){Show(EPage::Play);PositionCamera(0,true);Sfx(11);}
}
