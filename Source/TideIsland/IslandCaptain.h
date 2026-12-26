#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "IslandSim.h"
#include "IslandShift.h"
#include "IslandAngling.h"
#include "IslandErrand.h"
#include "IslandParty.h"
#include "IslandSfx.h"
#include "IslandCaptain.generated.h"

class UCameraComponent;
class AHarborHUD;
class UIslandSound;
class ACoastalScene;
enum class EPage : uint8 { Title, NewGame, Saves, Confirm, Settings, Play, Pause, Help, Map, Plan, Finance, Shop, Journal, Build, Stocks, Pantry, Workshop, Citizens, Person, Chat, Customs, Freight, Project, Closing, Event, Fishing, Failure, Ending, Postcard, StoryReward, Community,
    Phone, GroupChat, Catch, FishBook, Museum, Calendar, Festival, Perks, Reviews, Merchant, Errand, Adoption, Album, Weather, Stores, Marketing, Wholesale, Shift, Staff, Regular /* talking to one */, Regulars, Film /* the opening */,
    Nation /* people, services, rank */, Treasury, Trade, Transit, Tourism, Abroad, Politics, News, Election, Envoy, Team, Match, Stamps, Economy, Desk, Count };
struct FActionTile
{
    FIntPoint P=FIntPoint::ZeroValue;
    int Place=0, Node=-1, Person=0;
    bool bFish=false;
    int Module=-1, Thing=0; // object offered by a gameplay module
};
// Review-only overrides used by scripted captures. Inactive during normal play.
struct FReelLens
{
    bool Camera=false,Pointer=false,Keys=false,Clock=false,NoHud=false;
    FVector2D Look=FVector2D::ZeroVector,Cursor=FVector2D::ZeroVector;
    double Yaw=26,Pitch=-47,Zoom=5350,Lift=85,Fov=0;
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
    void CalcCamera(float Dt,struct FMinimalViewInfo& View) override;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<ACoastalScene> Scene;
    UPROPERTY() TObjectPtr<UIslandSound> Audio;
    Tide::FSim Game;
    EPage Page=EPage::Title, Previous=EPage::Play, Parent=EPage::Play;
    int Pick=0, Tab=0, Scroll=0, Plan=Tide::Road, Style=0, Rotate=0, Zone=-1, Speed=1, OldSpeed=1;
    int Focus=0, Qty=1, To=1, Difficulty=1, Heritage=0, Coat=0, Hat=0, Hair=0, Slot=0, Confirm=0, SourcePage=0;
    int Ambience=70, Volume=70, Quality=2, HudScale=100, Duration=10;
    bool Let=false; // what is put up belongs to whoever wants to open it, the state only names the lot
    int Render=100;             // percent of the resolution that belongs to the quality, only the first start turns it down
    bool Untuned=false;         // no quality has been chosen on this computer yet
    bool IsPlaying=false, Labels=true, Fast=false, ShowGuide=true, FirstRun=false, MouseOK=false, Subtle=false, Remove=false;
    bool Demo=false, Testing=false, Reviewing=false, ManualReview=false, Crossed=false;
    bool Newcomer=false;          // a test run that plays a real first day with the guide on
    int DemoStep=0, Trigger=0, BuiltAt=0;
    bool Fullscreen()const;
    void SetFullscreen(bool On);
    void OpenTitle();      // the title with a living town behind it
    Tide::FRush Rush;      // standing in at a counter
    Tide::FAngling Angling; // out with the rod
    Tide::FErrand Errand;  // parcels by scooter, the island run
    Tide::FParty Party;    // the games of the big days
    FVector2D Steer=FVector2D::ZeroVector; // where the keys or the pointer ask to go, world space
    double Signing=0;      // seconds since a new game was asked for
    double MenuClock=0;
    int Epoch=0; // counts new games and loads, so the interface does not animate from the old one
    FString CaptureMode;
    FReelLens Lensing;
    double T=0, Ambient=0, Step=0, Angle=26, Distance=5350, Heading=-135, Gait=0, ActionTime=0, Bounce=0, Hint=0, ClockDelta=0, Deadline=0;
    double CatchTime=0, LiveYaw=26, LiveZoom=5350, LiveFov=36, LiveLift=85;
    double BurstLife=0;
    double LensReach=8800; FVector LookAt=FVector::ZeroVector; // lens distance and the point it looks at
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
    FTINation Country;       // what the next new game will be called, and its flag
    void ReloadCampaign();   // back to the morning the campaign began, after a lost vote
    void RefreshSaves();
    void PositionCamera(float Dt,bool Snap=false);
    bool Pointer();
    FActionTile Nearest(FVector2D P,bool Human=true)const;
    FString Prompt(const FActionTile& X)const;
    bool WalkTo(FActionTile X,bool Interact);
    void Execute(FActionTile X);
    void Paint();
    void HandleInput(float Dt);
    void MoveView(float Dt);    // keys, the edges of the screen and a held mouse button move the view. Nobody walks
    void UpdateGame(float Dt);
    void UpdateTest(float Dt);
    void SetPrefs(bool Write);
    void StartFishing(FIntPoint P);
    void Sfx(int I);
    void Pulse(FIntPoint At,int Kind,int Item,int Amount);
    bool ClickGame(double X,double Y);
    bool Release();
    void OnNotice();
    bool Beside()const {return Page==EPage::Stores||Page==EPage::Project||Page==EPage::Person||Page==EPage::Map||Page==EPage::Closing;} // pages that stand in the running world
    bool Afoot()const {return Page==EPage::Fishing||Page==EPage::Errand;} // the few games in which the owner is there in person
    bool Simulating()const;
    bool Letting()const;                                                  // a click names a lot for others instead of spending the treasury
    bool Granting()const;                                                 // the tool in hand is a lot promised to somebody
    bool Planning()const {return Page==EPage::Plan;}                       // a tool is in hand
    bool Designing()const {return Page==EPage::Plan||Page==EPage::Build;} // looking at the town from above, with or without a tool
    int BuildCode()const{return Remove?-2:Zone>=0?1000+Zone:Plan;}
    int Carry=0;     // the building being moved
    int Chosen=0;    // the building picked in build mode
    // The view rests on Game.S.Player, a spot on the ground. There is no figure to steer.
    FVector2D Glide=FVector2D::ZeroVector;                                 // tiles a second
    FVector2D Grab=FVector2D::ZeroVector,GrabAt=FVector2D::ZeroVector;     // the spot the right button holds on to, and where on the screen it was taken
    int Holding=0;                                                         // 0 not held, 1 pressed, 2 dragging
    double Twist=0;bool Twisting=false;                                    // the middle button turns the view
    bool Edges=true;                                                       // the edges of the screen move the view
    bool Pinned=false;                                                     // the day report stops the clock every evening
    FActionTile Aim()const; // what the pointer is really on, walls and crowns included
    void DropTool();
    FString SlotName(int Index)const;
};
