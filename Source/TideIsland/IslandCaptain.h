#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "IslandSim.h"
#include "IslandCaptain.generated.h"

class UCameraComponent;
class AHarborHUD;
class UIslandSound;
class ACoastalScene;
enum class EPage : uint8 { Title, NewGame, Saves, Confirm, Settings, Play, Pause, Help, Map, Plan, Finance, Shop, Journal, Build, Stocks, Pantry, Workshop, Citizens, Person, Chat, Customs, Freight, Project, Closing, Event, Fishing, Failure, Ending, Postcard, StoryReward };
struct FActionTile
{
    FIntPoint P=FIntPoint::ZeroValue;
    int Place=0, Node=-1, Person=0;
    bool bFish=false;
};
UCLASS()
class TIDEISLAND_API AIslandCaptain : public APawn
{
    GENERATED_BODY()
public:
    AIslandCaptain();
    void BeginPlay() override;
    void Tick(float Dt) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<ACoastalScene> Scene;
    UPROPERTY() TObjectPtr<UIslandSound> Audio;
    Tide::FSim Game;
    EPage Page=EPage::Title, Previous=EPage::Play, Parent=EPage::Play;
    int Pick=0, Tab=0, Scroll=0, Plan=Tide::Road, Style=0, Rotate=0, Zone=-1, Speed=1, OldSpeed=1;
    int Focus=0, Qty=1, To=1, Difficulty=1, Heritage=0, Coat=0, Hat=0, Hair=0, Slot=0, Confirm=0, SourcePage=0;
    int Music=55, Volume=70, Quality=2, HudScale=100, Duration=30;
    bool IsPlaying=false, Labels=true, Fast=false, ShowGuide=true, FirstRun=false, MouseOK=false, Subtle=false, Remove=false;
    bool Demo=false, Testing=false, Reviewing=false, Crossed=false;
    int DemoStep=0, Trigger=0, BuiltAt=0;
    FString CaptureMode;
    double T=0, Ambient=0, Step=0, Angle=26, Distance=5350, Heading=-135, Gait=0, ActionTime=0, Bounce=0, Hint=0, ClockDelta=0, Deadline=0;
    double CatchTime=0, TargetFish=0, FishWidth=0, LiveYaw=26, LiveZoom=5350;
    double BurstLife=0;
    int BurstKind=0, BurstItem=-1, BurstQty=0;
    FIntPoint BurstAt=FIntPoint::ZeroValue;
    int Seen=-1, Choice=0;
    FVector2D Cursor=FVector2D::ZeroVector, Cam=FVector2D::ZeroVector, OldP=FVector2D::ZeroVector;
    FVector2D Point=FVector2D::ZeroVector, Offset=FVector2D::ZeroVector;
    TArray<FIntPoint> Route;
    TArray<FString> SaveLabels;
    FActionTile Intent, Nearby, Hover;
    bool Pending=false, Moving=false;
    FIntPoint LastPaint=FIntPoint(-99,-99), Hook=FIntPoint::ZeroValue;
    void Show(EPage Next,int Selection=0,int Section=0);
    void Back();
    void Command(FName Id,int A=0,int B=0);
    void StartNew();
    void Advance(int Minutes);
    void BeginTrip(int I);
    void Save(int Which);
    void Load(int Which);
    void RefreshSaves();
    void PositionCamera(float Dt,bool Snap=false);
    bool Pointer();
    FActionTile Nearest(FVector2D P,bool Human=true)const;
    FString Prompt(const FActionTile& X)const;
    bool WalkTo(FActionTile X,bool Interact);
    void Execute(FActionTile X);
    void Paint();
    void HandleInput(float Dt);
    void UpdateWalk(float Dt);
    void UpdateGame(float Dt);
    void UpdateTest(float Dt);
    void SetPrefs(bool Write);
    void StartFishing(FIntPoint P);
    double Bobber()const;
    void Reel();
    void Sfx(int I);
    void Pulse(FIntPoint At,int Kind,int Item,int Amount);
    bool ClickGame(double X,double Y);
    bool Release();
    void OnNotice();
    bool Simulating()const {return IsPlaying&&(Page==EPage::Play||Page==EPage::Fishing)&&Speed>0;}
    bool Planning()const {return Page==EPage::Plan;}
    int BuildCode()const{return Remove?-2:Zone>=0?100+Zone:Plan;}
    FString SlotName(int Index)const;
};
