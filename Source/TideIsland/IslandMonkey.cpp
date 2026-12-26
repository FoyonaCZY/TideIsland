#include "IslandMonkey.h"
#include "IslandCaptain.h"
#include "HarborGuide.h"
#include "HarborHUD.h"
#include "TideIsland.h"
#include "IslandAbroad.h"
#include "IslandAlarms.h"
#include "IslandAviation.h"
#include "IslandPhoto.h"
#include "IslandPolitics.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "HAL/ThreadSafeBool.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/OutputDevice.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

#if TIDE_TOOLS
namespace
{
struct FEar:public FOutputDevice
{
    FString Unknown;
    void Serialize(const TCHAR* Text,ELogVerbosity::Type,const FName&)override{if(Unknown.IsEmpty()&&FCString::Stristr(Text,TEXT("Unknown button:")))Unknown=Text;}
};
struct FMonkey
{
    FRandomStream R;FEar Ear;
    int Seed=0,Stage=0,Clicks=0,Keys=0,Grounds=0,Page=-1,Tries=0,Stuck=0;
    double Start=0,Next=0,Release=0,Length=600,PageSince=0,Checked=0;
    FKey Held;FVector2D Aim=FVector2D::ZeroVector;bool Aiming=false;
    TMap<FName,int> Pressed;TMap<int,int> Seen,Left;TArray<FString> Trail;
    void Note(const FString& What){Trail.Add(What);if(Trail.Num()>30)Trail.RemoveAt(0);}
};
TUniquePtr<FMonkey> Ape;
void Send(APlayerController& PC,FKey Key,bool Down){PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));}
void End(AIslandCaptain& P,const FString& Wrong)
{
    auto& M=*Ape;M.Stage=9;if(GLog)GLog->RemoveOutputDevice(&M.Ear);
    FString Pages;M.Seen.KeySort(TLess<int>());for(const auto& [Page,Many]:M.Seen)Pages+=FString::Printf(TEXT(" %d:%d/%d"),Page,Many,M.Left.FindRef(Page));
    if(!Wrong.IsEmpty())
    {
        UE_LOG(LogTideIsland,Error,TEXT("MONKEY %d FAILED on page %d, day %d %s: %s"),M.Seed,int(P.Page),P.Game.S.Day,*P.Game.TimeText(),*Wrong);
        for(const auto& Line:M.Trail)UE_LOG(LogTideIsland,Display,TEXT("MONKEY   %s"),*Line);
    }
    UE_LOG(LogTideIsland,Display,TEXT("MONKEY %d %s after %.0f s: %d clicks on %d kinds of buttons, %d on the ground, %d keys, day %d, money %d, pages entered/left%s"),M.Seed,Wrong.IsEmpty()?TEXT("fine"):TEXT("stopped"),P.T-M.Start,M.Clicks,M.Pressed.Num(),M.Grounds,M.Keys,P.Game.S.Day,P.Game.S.Wallet*10,*Pages);
    FPlatformMisc::RequestExitWithStatus(false,uint8(Wrong.IsEmpty()?0:1),TEXT("TideMonkey"));
}
// The countries it is let loose in. They are built on the spot, so that they always belong to the present version.
enum class ETown {None,Young,Grown,Campaign,Crisis};
constexpr ETown Towns[]={ETown::None,ETown::Grown,ETown::Young,ETown::None,ETown::Campaign,ETown::Crisis};
constexpr const TCHAR* TownNames[]={TEXT("the title"),TEXT("a young country"),TEXT("a grown country"),TEXT("a campaign"),TEXT("a crisis")};
void Found(Tide::FSim& G,ETown Town,int Seed)
{
    using namespace Tide;
    G.StartGame(1,Seed*131+7,0);G.Change(Grants,Town==ETown::Young?2000:300000);G.S.Treasury.Reserves=60000;auto& S=G.S;
    if(Town!=ETown::Young)S.Chapter=StoryCount-1;                                                  // everything may be built
    static const int Few[]={Home,Home,Well,Fishery,CoconutGrove},Many[]={Airport,CargoPort,CruisePier,Hospital,Apt,Apt,Home,Home,Social,Villa,HighRise,Diesel,Solar,Wind,Well,Desal,Recycle,Sewage,Mast,CableStation,ControlTower,Patrol,Police,FireHouse,Clinic,School,College,Station,Warehouse,Warehouse,
        Fishery,CoconutGrove,OilMill,CaneField,SugarMill,Ranch,Creamery,Loom,Bottler,Kitchen,Cafe,Bakery,JuiceBar,GiftShop,Bazaar,Inn,Hotel,Overwater,Beach,DiveShop,ParcelStation,Museum,Park,Court,Cinema,Assembly,BankHouse,Embassy,Capitol,PostOffice,Stadium,SeaWall,Mangrove,LaunchPad};
    const TArrayView<const int> Kinds=Town==ETown::Young?TArrayView<const int>(Few):TArrayView<const int>(Many);
    auto& L=G.Here();if(Town!=ETown::Young)for(int Y:{-8,9})for(int X=-12;X<=18;++X)if(G.Quote(Road,{X,Y}).Issue.IsEmpty())G.Build(Road,{X,Y},0,0);
    for(int Kind:Kinds)
    {
        bool Done=false;for(int R=1;R<26&&!Done;++R)for(int X=-R;X<=R&&!Done;++X)for(int Y=-R;Y<=R&&!Done;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)
            for(int Turn=0;Turn<(Large(Kind)?4:1)&&!Done;++Turn)if(G.Quote(Kind,{X+2,Y},false,Turn).Issue.IsEmpty())Done=G.Build(Kind,{X+2,Y},Kind%CountStyles,Turn);
    }
    for(auto& B:L.Places)B.Hours=0;G.Rebuild(L);G.Assign(L);G.Utilities(L);
    if(HasAirport(G)){OpenRoute(G,Norland,0);OpenRoute(G,Jinsha,1);}SetShipFee(G,1);SetAirFee(G,2);
    for(int Day=0;Day<(Town==ETown::Young?2:9);++Day)for(int Hour=0;Hour<16;++Hour)G.Progress(60);
    for(int Item:{Honey,Fish,CoconutOil,Sugar,Cloth})L.Stocks[Item]+=30;
    {FTIDeal D;D.Id=S.Next++;D.Item=Honey;D.Country=Moru;D.Qty=60;D.Price=55;D.Due=S.Day+3;S.Trade.Offers.Add(D);}
    S.Abroad.Visit=Donglan+1;S.Abroad.VisitKind=MatterPortLoan;S.Abroad.VisitUntil=S.Day+2;
    if(Town==ETown::Campaign){S.Politics.NextVote=S.Day+CampaignDays+1;S.Politics.Offers.Reset();for(int Hour=0;Hour<16;++Hour)G.Progress(60);}
    if(Town!=ETown::Young)
    {
        // The team has a match today, somebody waits at the desk and there are pictures for stamps
        FoundTeam(G);S.Team.Season=S.Day;S.Event=G.Roll(Affairs().Num());S.Affairs.Until=S.Day+2;S.Affairs.Answered=-1;
        for(int I=0;I<3;++I){FShot Shot;FShotItem Item;Item.Subject=I?SubSea:SubFlowers;Item.Big=.5;Item.Worth=1;Shot.Items.Add(Item);Shot.Main=0;Judge(G,Shot);KeepPhoto(G,Shot,TEXT("none.png"));}
    }
    if(Town==ETown::Crisis)
    {
        SetPeg(G,false);PrintMoney(G,8000);G.Change(Events,-900-S.Wallet);S.Treasury.Reserves=40;S.Alarms.Fever=7;for(int& F:S.Politics.Faith)F=22;S.Abroad.Council=true;
        int Lit=0;for(const auto& B:L.Places)if((B.Kind==Cafe||B.Kind==Loom||B.Kind==Apt)&&Lit++<2){FTIFire Fire;Fire.Place=B.Id;S.Alarms.Fires.Add(Fire);}
    }
}
// A spot on the button that nothing else lies over.
bool Free(const AHarborHUD& UI,int At,FRandomStream& R,FVector2D& Out)
{
    const auto& Hit=UI.Hits[At];
    for(int Try=0;Try<6;++Try)
    {
        const double X=Hit.X+Hit.W*(Try?R.FRandRange(.06f,.94f):.5),Y=Hit.Y+Hit.H*(Try?R.FRandRange(.1f,.9f):.5);if(X<1||Y<1||X>UI.W-1||Y>UI.H-1)continue;
        for(int I=UI.Hits.Num()-1;I>=0;--I)if(UI.Hits[I].Inside(X,Y)){if(I==At){Out=FVector2D(X,Y);return true;}break;}
    }
    return false;
}
}
#endif

bool Tide::RunMonkey(AIslandCaptain& P)
{
#if TIDE_TOOLS
    static const bool Wanted=[]{int Seed=0;return FParse::Value(FCommandLine::Get(),TEXT("TideMonkey="),Seed);}();
    if(!Wanted||!P.Testing)return false;
    auto* PC=P.GetWorld()?P.GetWorld()->GetFirstPlayerController():nullptr;auto* UI=PC?Cast<AHarborHUD>(PC->GetHUD()):nullptr;if(!UI)return true;
    if(!Ape)
    {
        Ape=MakeUnique<FMonkey>();auto& M=*Ape;FParse::Value(FCommandLine::Get(),TEXT("TideMonkey="),M.Seed);FParse::Value(FCommandLine::Get(),TEXT("TideMonkeyLength="),M.Length);
        M.R.Initialize(M.Seed*7919+17);M.Start=P.T;if(GLog)GLog->AddOutputDevice(&M.Ear);
        for(int I=0;I<5;++I)if(!P.SlotName(I).StartsWith(TEXT("TideQA_"))){End(P,TEXT("Unsafe save slots"));return true;}
        // Every third one starts from the title like a new player, the others in a country that has something to press.
        const ETown Town=Towns[FMath::Abs(M.Seed)%UE_ARRAY_COUNT(Towns)];
        if(Town==ETown::None){P.IsPlaying=false;P.Show(EPage::Title);}
        else
        {
            P.StartNew();Found(P.Game,Town,M.Seed);if(!FSim::Valid(P.Game.S)){End(P,TEXT("The country to begin with is not valid"));return true;}
            ++P.Epoch;++P.Game.SceneRevision;P.Game.NewDay=false;P.IsPlaying=true;P.Show(EPage::Play);
        }
        UE_LOG(LogTideIsland,Display,TEXT("MONKEY %d begins in %s with %d buildings and %d people, day %d"),M.Seed,TownNames[int(Town)],P.Game.Here().Places.Num(),P.Game.S.Population(),P.Game.S.Day);
        P.Lensing.Keys=P.Lensing.Pointer=P.Lensing.Clock=true;P.Lensing.Cursor=FVector2D(400,300);M.Next=P.T+1.;M.Stage=1;P.Duration=3;return true; // an hour takes three seconds: evenings, elections and debts have to come up as well
    }
    auto& M=*Ape;if(M.Stage!=1)return true;
    if(P.T-M.Checked>1.)
    {
        M.Checked=P.T;
        if(!FSim::Valid(P.Game.S)){End(P,TEXT("The state of the game is no longer valid"));return true;}
        if(P.Game.S.Player.ContainsNaN()||P.GetActorLocation().ContainsNaN()){End(P,TEXT("A position is not a number"));return true;}
        if(!M.Ear.Unknown.IsEmpty()){End(P,M.Ear.Unknown);return true;}
    }
    if(P.T-M.Start>M.Length){End(P,FString());return true;}
    if(int(P.Page)!=M.Page)
    {
        if(M.Page>=0)++M.Left.FindOrAdd(M.Page);
        M.Page=int(P.Page);++M.Seen.FindOrAdd(M.Page);M.PageSince=P.T;M.Tries=0;M.Note(FString::Printf(TEXT("%6.1f page %d"),P.T-M.Start,M.Page));
    }
    if(M.Aiming){M.Aiming=false;Send(*PC,M.Held,true);M.Release=P.T+(M.R.FRand()<.12f?.6:.06);return true;}
    if(M.Release>0){if(P.T<M.Release)return true;Send(*PC,M.Held,false);M.Release=0;M.Next=P.T+M.R.FRandRange(.05f,.35f);return true;}
    if(P.T<M.Next||UI->DrawnPage!=P.Page)return true;
    // Too long on one page: a player would look for the way out. Escape and the cross have to be enough.
    const double Stay=P.T-M.PageSince;const bool Leave=Stay>25.&&P.Page!=EPage::Play&&P.Page!=EPage::Title;
    if(Leave&&++M.Tries>24)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("QA")/FString::Printf(TEXT("monkey_%d.png"),M.Seed),true,false);
        End(P,FString::Printf(TEXT("No way out of page %d in %.0f s"),int(P.Page),Stay));return true;
    }
    auto Press=[&](FKey Key,FVector2D At){M.Held=Key;if(!At.IsZero())P.Lensing.Cursor=At*UI->Sc;M.Aiming=true;};
    const float Dice=M.R.FRand();
    TArray<int> Can;for(int I=0;I<UI->Hits.Num();++I)if(const auto& Hit=UI->Hits[I];!Hit.Id.IsNone()&&!(Hit.Id==TEXT("Pref")&&Hit.A==8))Can.Add(I);
    if(Leave&&M.Tries%2==1){M.Note(TEXT("       Escape to leave"));Press(EKeys::Escape,FVector2D::ZeroVector);++M.Keys;return true;}
    if(Can.Num()&&(Dice<.72f||Leave))
    {
        // Half of the time what has been pressed least so far.
        int Pick=Can[M.R.RandHelper(Can.Num())];
        if(Leave){for(int I:Can)if(UI->Hits[I].Id==TEXT("Back"))Pick=I;}
        else if(M.R.FRand()<.5f)for(int Try=0;Try<8;++Try){const int I=Can[M.R.RandHelper(Can.Num())];if(M.Pressed.FindRef(UI->Hits[I].Id)<M.Pressed.FindRef(UI->Hits[Pick].Id))Pick=I;}
        FVector2D At;if(!Free(*UI,Pick,M.R,At)){M.Next=P.T+.05;return true;}
        const auto& Hit=UI->Hits[Pick];++M.Pressed.FindOrAdd(Hit.Id);++M.Clicks;M.Note(FString::Printf(TEXT("       %s(%d,%d)"),*Hit.Id.ToString(),Hit.A,Hit.B));
        Press(M.R.FRand()<.03f?EKeys::RightMouseButton:EKeys::LeftMouseButton,At);return true;
    }
    if(Dice<.86f)
    {
        const FVector2D At(UI->W*M.R.FRandRange(.05f,.95f),UI->H*M.R.FRandRange(.08f,.9f));++M.Grounds;M.Note(FString::Printf(TEXT("       ground %.0f,%.0f"),At.X,At.Y));
        Press(M.R.FRand()<.15f?EKeys::RightMouseButton:EKeys::LeftMouseButton,At);return true;
    }
    static const FKey Board[]={EKeys::E,EKeys::E,EKeys::E,EKeys::B,EKeys::Tab,EKeys::C,EKeys::V,EKeys::K,EKeys::M,EKeys::I,EKeys::G,EKeys::U,EKeys::J,EKeys::O,EKeys::L,EKeys::X,EKeys::Y,EKeys::Z,EKeys::F,EKeys::F2,EKeys::P,EKeys::Q,EKeys::R,EKeys::SpaceBar,EKeys::SpaceBar,
        EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::T,EKeys::N,EKeys::Escape,EKeys::Escape,EKeys::H,EKeys::Enter,EKeys::Delete,EKeys::Home,EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down,EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::W,EKeys::A,EKeys::S,EKeys::D,
        EKeys::MouseScrollUp,EKeys::MouseScrollDown,EKeys::F5,EKeys::F9,EKeys::LeftShift};
    const FKey Key=Board[M.R.RandHelper(UE_ARRAY_COUNT(Board))];++M.Keys;M.Note(TEXT("       key ")+Key.ToString());Press(Key,FVector2D::ZeroVector);
    if(Key==EKeys::W||Key==EKeys::A||Key==EKeys::S||Key==EKeys::D){M.Aiming=false;Send(*PC,Key,true);M.Release=P.T+M.R.FRandRange(.3f,1.6f);}
    return true;
#else
    return false;
#endif
}
