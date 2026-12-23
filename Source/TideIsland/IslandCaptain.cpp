#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandSound.h"
#include "IslandPerformance.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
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
    Lens->FieldOfView=55;
    Lens->PostProcessSettings.bOverride_AutoExposureMethod=true;
    Lens->PostProcessSettings.AutoExposureMethod=AEM_Manual;
    Lens->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Lens->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;
    Lens->PostProcessSettings.AutoExposureBias=0;
    Lens->PostProcessSettings.bOverride_VignetteIntensity=true;
    Lens->PostProcessSettings.VignetteIntensity=.22f;
    Lens->PostProcessSettings.bOverride_BloomIntensity=true;
    Lens->PostProcessSettings.BloomIntensity=.13f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionIntensity=true;
    Lens->PostProcessSettings.AmbientOcclusionIntensity=.74f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadius=true;
    Lens->PostProcessSettings.AmbientOcclusionRadius=115.f;
    Lens->PostProcessSettings.bOverride_ColorSaturation=true;
    Lens->PostProcessSettings.ColorSaturation=FVector4(.97f,.98f,1.f,1.f);
}
void AIslandCaptain::BeginPlay()
{
    Super::BeginPlay();
    Demo=FParse::Value(FCommandLine::Get(),TEXT("TideCapture="),CaptureMode);
    Testing=FParse::Param(FCommandLine::Get(),TEXT("TideVerify"));
    int PerformanceFrames=0;Reviewing=FParse::Value(FCommandLine::Get(),TEXT("TidePerformance="),PerformanceFrames);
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
        Game.Report(TEXT("点一下金黄的麦田，收下今天的第一把麦穗。"));
    }
    PositionCamera(.1f,true);
    if(Scene)Scene->Sync(*this,0.f);
    UE_LOG(LogTideIsland,Display,TEXT("Harbor ready. %d residents, %d lots, %d natural sites"),Game.S.Population(),Game.Here().Places.Num(),Game.Here().Nodes.Num());
}
void AIslandCaptain::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsPlaying&&!Testing&&!Demo&&!Reviewing&&Reason!=EEndPlayReason::EndPlayInEditor)Game.Save(SlotName(3));
    if(Audio)Audio->Stop();
    Super::EndPlay(Reason);
}
void AIslandCaptain::SetPrefs(bool Write)
{
    if(Testing||Demo||Reviewing)return;
    FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TideOptions.ini"));
    auto Int=[&](const TCHAR* Key,int& Value,int Lo,int Hi){
        if(Write)GConfig->SetInt(TEXT("Tide"),Key,Value,File);
        else GConfig->GetInt(TEXT("Tide"),Key,Value,File);
        Value=FMath::Clamp(Value,Lo,Hi);
    };
    Int(TEXT("Music"),Music,0,100);Int(TEXT("Effects"),Volume,0,100);Int(TEXT("Graphics"),Quality,0,3);
    Int(TEXT("UIScale"),HudScale,85,120); Int(TEXT("HourLength"),Duration,15,60);
    int Guide=ShowGuide,Nameplates=Labels,Reduce=Subtle;
    Int(TEXT("Guide"),Guide,0,1);Int(TEXT("Names"),Nameplates,0,1);Int(TEXT("ReduceMotion"),Reduce,0,1);
    ShowGuide=(Guide!=0);Labels=(Nameplates!=0);Subtle=(Reduce!=0);
    if(Write)GConfig->Flush(false,File);
    auto Set=[](const TCHAR* Name,int Value){if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByGameOverride);};
    Set(TEXT("r.ShadowQuality"),Quality==0?0:Quality+2);
    Set(TEXT("r.ScreenPercentage"),Quality==0?80:Quality==1?90:100);
    Set(TEXT("r.BloomQuality"),Quality==0?0:3);
}
void AIslandCaptain::Sfx(int I){if(Audio&&!Testing)Audio->Play(I,Volume*.01f);}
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
    Dt=FMath::Min(Dt,.10f);
    T+=Dt;
    if(Page==EPage::Play||!IsPlaying||Page==EPage::Postcard)Ambient+=Dt;
    Hint=FMath::Max(0.,Hint-Dt);
    ActionTime=FMath::Max(0.,ActionTime-Dt);
    BurstLife=FMath::Max(0.,BurstLife-Dt);
    Bounce=FMath::Max(0.,Bounce-Dt);
    MouseOK=Pointer();
    if(!Demo&&!Testing) HandleInput(Dt);
    if(Page==EPage::Play||Page==EPage::Fishing)UpdateGame(Dt);
    if(Demo||Testing)UpdateTest(Dt);
    PositionCamera(Dt);
    OnNotice();
    Scene->Sync(*this,Dt);
    if(Audio)Audio->Update(*this,Dt);
    Tide::ReviewPerformance(*this,Dt);
}
void AIslandCaptain::UpdateGame(float Dt)
{
    if(Simulating()&&!Demo&&!Testing)
    {
        ClockDelta+=Dt*60.*Speed/Duration;
        if(ClockDelta>=1.){int Minutes=int(ClockDelta);ClockDelta-=Minutes;Advance(Minutes);}
    }
    if(Page!=EPage::Play)return;
    UpdateWalk(Dt);
    Nearby=Nearest(Game.S.Player);
}
void AIslandCaptain::Advance(int Minutes)
{
    Game.Progress(Minutes);
    if(Game.NewDay)
    {
        Game.NewDay=false;
        ClockDelta=0;
        if(!Testing&&!Demo&&!Reviewing)Game.Save(SlotName(3));
        Show(Game.S.Insolvent?EPage::Failure:EPage::Closing);
        Sfx(12);
    }
}
void AIslandCaptain::PositionCamera(float Dt,bool Snap)
{
    const bool Menu=!IsPlaying;
    auto& S=Game.S;
    bool Map=Page==EPage::Map;
    FVector2D Target=S.Player;
    double Yaw=S.Camera,Zoom=S.Zoom,Pitch=-47.;
    if(Menu)
    {
        Target=FVector2D(-1.8,.6);Yaw=147.+(Subtle?0:FMath::Sin(Ambient*.072)*7.);
        Pitch=-34.;Zoom=7150.;
        if(Page==EPage::Title)Target+=FVector2D(-FMath::Sin(Yaw*PI/180.),FMath::Cos(Yaw*PI/180.))*(-1.9);
    }
    else if(Map)
    {
        Target=FVector2D(S.Local?5.:8.,0.);Yaw=0;Pitch=-86.;Zoom=34000.;
    }
    else if(Planning())
    {
        Target=Offset;Zoom=FMath::Clamp(Zoom*1.34,4900.,17500.);Pitch=-59.;
    }
    else if(Page==EPage::Chat||Page==EPage::Person||Page==EPage::StoryReward||Page==EPage::Project)
    {
        if(Page==EPage::Project){if(auto* B=Game.Here().ById(Focus))Target=Pt(B->Cell);}
        else if(auto* R=Game.Here().Person(Focus))Target=R->Position;
        Zoom=Page==EPage::Project?2900.:2350.;Pitch=-34.;
        Target+=FVector2D(-FMath::Sin(Yaw*PI/180.),FMath::Cos(Yaw*PI/180.))*.85;
    }
    else if(Page==EPage::Fishing){Target=Pt(Hook);Pitch=-36.;Zoom=3100.;}
    else if(Page==EPage::Postcard)Pitch=-33.;
    const double L=Snap||Subtle?1.:1.-FMath::Exp(-Dt*9.);
    LiveZoom=FMath::Lerp(LiveZoom,Zoom,L);
    LiveYaw+=FMath::FindDeltaAngleDegrees(LiveYaw,Yaw)*L;
    Angle=FMath::Lerp(Angle,Pitch,L);
    Cam=FMath::Lerp(Cam,Target,L);
    const FRotator R(Angle,LiveYaw,0);
    FVector Look=WorldAt(S.Local,Cam,85.);
    SetActorLocation(WorldAt(S.Local,S.Player,4.));
    Lens->SetWorldLocationAndRotation(Look-R.Vector()*LiveZoom,R);
}
bool AIslandCaptain::Pointer()
{
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(!PC)return false;
    float X=0,Y=0;
    if(!PC->GetMousePosition(X,Y))return false;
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
    Game.StartGame(Difficulty,(Demo||Testing||Reviewing)?173:FMath::RandRange(1,10000000),Heritage);
    Game.S.Hair=Hair;Game.S.Color=Coat;Game.S.Hat=Hat;
    IsPlaying=true;Crossed=false;Speed=1;ClockDelta=0;Heading=-135.;Style=0;Plan=Road;Rotate=0;Zone=-1;Remove=false;
    FirstRun=ShowGuide&&!Demo&&!Testing;
    Show(EPage::Play);
    PositionCamera(0,true);Sfx(10);
}
FString AIslandCaptain::SlotName(int Index)const
{
    const TCHAR* Slots[]={TEXT("Tide_A"),TEXT("Tide_B"),TEXT("Tide_C"),TEXT("Tide_Auto"),TEXT("Tide_Quick")};
    return (Demo||Testing||Reviewing)?FString::Printf(TEXT("TideQA_%d"),Index):FString(Slots[FMath::Clamp(Index,0,4)]);
}
void AIslandCaptain::Save(int Which)
{
    if(!IsPlaying||Which<0||Which>=5)return;
    if(Game.Save(SlotName(Which))){Sfx(5);RefreshSaves();}
}
void AIslandCaptain::Load(int Which)
{
    if(Which<0||Which>=5)return;
    if(Game.Load(SlotName(Which)))
    {
        IsPlaying=true;Crossed=Game.S.Chapter==StoryCount;Speed=1;ClockDelta=0;FirstRun=false;
        Show(Game.S.Insolvent?EPage::Failure:EPage::Play);PositionCamera(0,true);Sfx(10);
    }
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
