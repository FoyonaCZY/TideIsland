#include "IslandCaptain.h"
#include "HarborStart.h"
#include "HarborFishing.h"
#include "HarborNight.h"
#include "IslandPerks.h"
#include "CoastalScene.h"
#include "IslandShops.h"
#include "HarborHUD.h"
#include "HarborAtlas.h"
#include "HarborPeople.h"
#include "HarborRest.h"
#include "IslandSound.h"
#include "TideIsland.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Misc/DateTime.h"

using namespace Tide;

void AIslandCaptain::Back()
{
    if(Page==EPage::Title)return;
    if(Page==EPage::StoryReward)
    {
        const auto ReturnPage=Previous==EPage::Person?EPage::Person:EPage::Chat;
        Show(ReturnPage,Focus,1);Hint=0;return;
    }
    if(Page==EPage::Confirm)
    {
        auto BackTo=Previous;
        Page=BackTo;
        Bounce=.24;
        return;
    }
    if(Page==EPage::Failure)return;
    if(Page==EPage::Closing){Show(Game.S.Event>=0&&Game.S.Affairs.Answered<0?EPage::Event:EPage::Play);return;}
    if(!IsPlaying){Show(EPage::Title);return;}
    if(Game.S.Insolvent){Show(EPage::Failure);return;}
    if(Game.S.Politics.Lost){if(Page!=EPage::Election)Show(EPage::Election);return;} // nothing goes on until the president starts again
    if(Page==EPage::Play){Show(EPage::Pause);return;}
    if(Page==EPage::Plan){DropTool();Show(EPage::Build);return;}
    if(Page==EPage::Build){if(Chosen){Chosen=0;return;}Show(EPage::Play);return;}
    if(Page==EPage::Saves||Page==EPage::Settings||Page==EPage::Help)
    {
        Show(Parent==EPage::Pause?EPage::Pause:EPage::Play);
        return;
    }
    if(Harbor::BackToMap(*this))return;
    if(Page==EPage::Person&&Previous==EPage::Citizens){Harbor::BackToPeople(*this);return;}
    if((Page==EPage::FishBook||Page==EPage::Catch||Page==EPage::Museum)&&Angling.Stage!=EAngle::Off){Show(EPage::Fishing);return;} // the rod is still out
    if(Page==EPage::Fishing)Harbor::LeaveFishing(*this);
    Show(EPage::Play);
}
// The view goes there at once. Whoever is meant opens up, nobody has to walk up to them first.
bool AIslandCaptain::WalkTo(FActionTile Goal,bool Interact)
{
    if(!FMap::Inside(Goal.P))return Game.Fail(TEXT("无法到达"));
    Game.S.Player=Pt(Goal.P);Route.Reset();Pending=Moving=false;Intent=Goal;
    if(Interact)Execute(Goal);
    return true;
}
// What a click on something does.
void AIslandCaptain::Execute(FActionTile Goal)
{
    auto& L=Game.Here();FirstRun=false;
    if(Modules().IsValidIndex(Goal.Module)){Modules()[Goal.Module]->Execute(*this,Goal);return;}
    if(const auto* R=L.Person(Goal.Person)){Focus=R->Id;Sfx(SfxTick);Show(EPage::Person,Focus);return;}
    const auto* B=L.ById(Goal.Place);if(!B||IsRoad(B->Kind))return;
    Focus=B->Id;Sfx(SfxTick);
    if(Sells(B->Kind)&&B->Ready()&&!B->Owner)Show(EPage::Stores);
    else if(B->Kind==Hall)Show(EPage::Journal);
    else if(B->Kind==Warehouse&&B->Ready())Show(EPage::Trade);
    else if(B->Kind==Station&&B->Ready())Show(EPage::Customs);
    else Show(EPage::Project,B->Id);
}
void AIslandCaptain::Pulse(FIntPoint At,int Kind,int Item,int Amount)
{
    BurstAt=At;BurstKind=Kind;BurstItem=Item;BurstQty=Amount;ActionTime=.66;BurstLife=1.25;
}
void AIslandCaptain::Command(FName Id,int A,int B)
{
    if(Id.IsNone())return;
    auto& G=Game;auto& S=Game.S;auto& L=G.Here();
    const int Alerts=G.AlertId;
    if(Id==TEXT("Page"))
    {
        if(A<0||A>=int(EPage::Count))return;
        EPage Target=static_cast<EPage>(A);
        if(Target==EPage::Title&&IsPlaying){OpenTitle();return;} // after a lost vote: the game that is over does not wait behind the title
        if(Target==EPage::Finance)Target=EPage::Treasury;
        if(Target==EPage::Stocks||Target==EPage::Shop||Target==EPage::Pantry||Target==EPage::Workshop||Target==EPage::Wholesale)Target=EPage::Trade;
        if(Target==EPage::Saves||Target==EPage::Help||Target==EPage::Settings)Parent=Page;
        if(Target==EPage::Build)Show(Target,Plan,B==5?5:Plans[Plan].Group);
        else Show(Target,0,B);
        if(Target==EPage::Postcard)Hint=2.5;
    }
    else if(Id==TEXT("Back"))Back();
    else if(Id==TEXT("Start")){if(Testing||Subtle)StartNew();else if(Signing<=0){Signing=.001;Sfx(14);}return;}
    else if(Id==TEXT("Tab")){Tab=A;if(Page!=EPage::Stores)Scroll=0;Pick=0;Bounce=.09;}
    else if(Id==TEXT("Scroll"))Scroll=FMath::Max(0,Scroll+A);
    else if(Id==TEXT("Select"))Pick=A;
    else if(Id==TEXT("Difficulty"))Difficulty=FMath::Clamp(A,0,2);
    else if(Id==TEXT("PickLevel"))Difficulty=FMath::Clamp(B,0,2);
    else if(Id==TEXT("Heritage"))Heritage=FMath::Clamp(A,0,2);
    else if(Id==TEXT("Outfit")){int& Part=A==1?Hat:Hair;Part=(Part+B+4)%4;}
    else if(Id==TEXT("Coat"))Coat=FMath::Clamp(A,0,5);
    else if(Id==TEXT("FlagPattern"))Country.Pattern=FMath::Clamp(A,0,FlagPatterns-1);
    else if(Id==TEXT("FlagEmblem"))Country.Emblem=FMath::Clamp(A,0,FlagEmblems-1);
    else if(Id==TEXT("FlagSlot"))Pick=FMath::Clamp(A,0,2);
    else if(Id==TEXT("FlagColour")){if(Country.Colours.IsValidIndex(Pick))Country.Colours[Pick]=FMath::Clamp(A,0,FlagColours-1);}
    else if(Id==TEXT("FlagDice"))Harbor::ShuffleFlag(*this);
    else if(Id==TEXT("NameDice"))Harbor::ShuffleName(*this);
    else if(Id==TEXT("Pref"))
    {
        switch(A)
        {
        case 1:Volume+=B;break;case 2:Quality+=B;Render=100;Untuned=false;break;case 3:HudScale+=B;break;case 4:Duration+=B;break;
        case 5:Labels=!Labels;break;case 6:ShowGuide=!ShowGuide;break;case 7:Subtle=!Subtle;break;
        case 8:SetFullscreen(!Fullscreen());break;case 9:Ambience+=B;break;case 10:Edges=!Edges;break;case 11:Pinned=!Pinned;break;
        }
        Volume=FMath::Clamp(Volume,0,100);Ambience=FMath::Clamp(Ambience,0,100);Quality=FMath::Clamp(Quality,0,3);
        HudScale=FMath::Clamp(HudScale,85,120);Duration=FMath::Clamp(Duration,10,60);
        SetPrefs(true);
    }
    else if(Id==TEXT("PrefTo")){if(A==2){Quality=FMath::Clamp(B,0,3);Render=100;Untuned=false;}SetPrefs(true);}
    else if(Id==TEXT("Confirm")){Confirm=A;Choice=B;Show(EPage::Confirm);}
    else if(Id==TEXT("Yes"))
    {
        int What=Confirm;
        Back();
        if(What==1)Save(Choice);
        if(What==2)Load(Choice);
        if(What==3&&G.SellBuilding(Focus)){Chosen=0;if(!Designing())Show(EPage::Play);Sfx(3);}
        if(What==4){if(S.Minute<18*60)Tide::Feat(G,Tide::FeatEarly);Advance(Dusk-S.Minute);}
        if(What==5||What==6)
        {
            if(IsPlaying&&!G.Save(SlotName(3)))return;
            if(IsPlaying)Harbor::PictureOfTown(*this,3);
            IsPlaying=false;
            if(What==5&&!Testing&&!Demo){FPlatformMisc::RequestExit(false);return;}
            OpenTitle();
        }
        if(What==7)BeginTrip(Choice);
        if(What==8){IsPlaying=false;Show(EPage::NewGame);}
        if(What==9)G.Route(-1,0,0);
    }
    else if(Id==TEXT("Load"))Load(A);
    else if(Id==TEXT("SaveAs"))
    {
        if(SaveLabels.IsValidIndex(A)&&!SaveLabels[A].IsEmpty()){Confirm=1;Choice=A;Show(EPage::Confirm);}
        else Save(A);
    }
    else if(Id==TEXT("Read"))
    {
        if(!IsPlaying)Load(A);else {Confirm=2;Choice=A;Show(EPage::Confirm);}
    }
    else if(Id==TEXT("SeedNext")){S.SelectedSeed=(S.SelectedSeed+A+6)%6;G.Report(FString()+Goods[S.SelectedSeed+GrainSeed].Label);}
    else if(Id==TEXT("Seed")){S.SelectedSeed=A;Show(EPage::Play);G.Report(FString()+Goods[A+GrainSeed].Label);}
    else if(Id==TEXT("Speed"))
    {
        if(A==0&&Speed>0)OldSpeed=Speed;
        Speed=FMath::Clamp(A,0,4);
    }
    else if(Id==TEXT("Plan"))
    {
        if(A<0||A>=CountKinds)return;
        if(const int Need=G.Locked(A)){G.Fail(FString::Printf(TEXT("%s  目标 %d 解锁"),Plans[A].Label,Need));return;}
        // Clicking the card in hand puts it back.
        if(Page==EPage::Plan&&Plan==A&&!Remove&&Zone<0&&!Carry){Show(EPage::Build);return;}
        DropTool();Chosen=0;Plan=A;if(B)Let=B==1;Show(EPage::Plan,A);
    }
    else if(Id==TEXT("Zone")){const bool Same=Page==EPage::Plan&&Zone==A;DropTool();Chosen=0;if(Same){Show(EPage::Build);return;}Zone=A;Show(EPage::Plan);}
    else if(Id==TEXT("Remove")){const bool Was=Page==EPage::Plan&&Remove;DropTool();Chosen=0;if(Was){Show(EPage::Build);return;}Remove=true;Show(EPage::Plan);}
    else if(Id==TEXT("Carry"))
    {
        const auto* House=L.ById(A);
        if(!House||House->Kind==Hall||House->Owner||IsRoad(House->Kind)){G.Fail(TEXT("无法搬迁"));return;}
        if(House->Hours){G.Fail(TEXT("施工中"));return;}
        DropTool();Chosen=0;Plan=House->Kind;Style=House->Style;Rotate=House->Turn;Carry=A;Show(EPage::Plan,A);
    }
    else if(Id==TEXT("Demolish")){Focus=A;Confirm=3;Show(EPage::Confirm);}
    else if(Id==TEXT("Undo")){if(G.Undo()){Chosen=0;Sfx(3);}}
    else if(Id==TEXT("Sample"))
    {
        if(const auto* House=L.ById(A);House&&House->Kind!=Hall){const int Kind=House->Kind,Look=House->Style,Way=House->Turn;DropTool();Chosen=0;Plan=Kind;Style=Look;Rotate=Way;if(!G.Locked(Kind))Show(EPage::Plan,Kind);}
    }
    else if(Id==TEXT("StyleTo"))Style=FMath::Clamp(B,0,int(CountStyles)-1);
    else if(Id==TEXT("Rotate"))Rotate=(Rotate+A+4)%4;
    else if(Id==TEXT("Style"))Style=(Style+B+CountStyles)%CountStyles;
    else if(Id==TEXT("Inspect")){Focus=A;const auto* Site=L.ById(A);Show(Site&&Sells(Site->Kind)&&Site->Ready()&&!Site->Owner&&!B?EPage::Stores:EPage::Project,A);}
    else if(Id==TEXT("Resident")){Focus=A;Show(EPage::Person,A);}
    else if(Id==TEXT("GoTo"))
    {
        FActionTile Goal;
        if(B==1){if(auto* R=L.Person(A)){Goal.P=Cell(R->Position);Goal.Person=A;}else return;}
        else if(B==2){if(!L.Nodes.IsValidIndex(A))return;Goal.Node=A;Goal.P=L.Nodes[A].Cell;}
        else if(B==3){Goal.P=FIntPoint(A/64-32,A%64-32);}
        else {if(auto* Place=L.ById(A)){Goal.P=Place->Cell;Goal.Place=A;}else return;}
        Show(EPage::Play);WalkTo(Goal,B!=3);
    }
    else if(Id==TEXT("Upgrade"))G.Improve(A);
    else if(Id==TEXT("Toggle"))G.Toggle(A);
    else if(Id==TEXT("SellBuilding")){Focus=A;Confirm=3;Show(EPage::Confirm);}
    else if(Id==TEXT("Jobs"))G.SetJobs(A,B);
    else if(Id==TEXT("Priority"))
    {
        if(auto* Site=L.ById(A)){Site->Priority=(Site->Priority+1)%3;G.Assign(L);G.Schedule(L);G.Report(TEXT("优先级已调整"));}
    }
    else if(Id==TEXT("Crop"))
    {
        if(auto* Site=L.ById(A)){Site->Crop=(Site->Crop+B+6)%6;++G.Revision;G.Report(FString(TEXT("作物改为"))+Goods[Site->Crop].Label);}
    }
    else if(Id==TEXT("Look"))
    {
        if(auto* Site=L.ById(A)){Site->Style=(Site->Style+1)%CountStyles;++G.Revision;}
    }
    else if(Id==TEXT("Chat")||Id==TEXT("Gift"))
    {
        if(auto* R=L.Person(A))if(G.Chat(*R,Id==TEXT("Gift"))&&Page!=EPage::Chat){Focus=A;Show(EPage::Chat,A);}
    }
    else if(Id==TEXT("FishNow")){auto* Site=L.ById(A);if(Site){FActionTile Goal;Goal.P=Site->Cell;Goal.bFish=true;Show(EPage::Play);Execute(Goal);}}
    else if(Id==TEXT("Quantity"))Qty=FMath::Clamp(A>0?A:Qty+B,1,99);
    else if(Id==TEXT("Buy"))G.Buy(A,B);
    else if(Id==TEXT("Sell"))G.Sell(A,B,false);
    else if(Id==TEXT("SellDepot"))G.Sell(A,B,true);
    else if(Id==TEXT("Store")&&(Page==EPage::Stocks||Page==EPage::Pantry||Page==EPage::Shop))G.Transfer(A,B,true); // elsewhere it opens a shop, see HarborShops.cpp
    else if(Id==TEXT("Withdraw"))G.Transfer(A,B,false);
    else if(Id==TEXT("Eat"))G.Food(A);
    else if(Id==TEXT("Make"))G.Cook(A);
    else if(Id==TEXT("Equip"))G.PurchaseTool(A);
    else if(Id==TEXT("Submit")){G.Deliver(A);Pick=0;}
    else if(Id==TEXT("Bank"))
    {
        if(G.Bank(A)&&Page==EPage::Failure&&!S.Insolvent)Show(EPage::Play);
    }
    else if(Id==TEXT("Tax")||Id==TEXT("Wage")||Id==TEXT("Policy")||Id==TEXT("TourCap"))
    {
        if(Id==TEXT("Tax"))L.LandTax=FMath::Clamp(L.LandTax+B,0,20);
        if(Id==TEXT("Wage"))L.Salary=FMath::Clamp(L.Salary+B,12,48);
        if(Id==TEXT("Policy"))L.Policy=A;
        if(Id==TEXT("TourCap"))L.VisitorLimit=FMath::Clamp(L.VisitorLimit+B,0,600);
        G.Assign(L);G.Utilities(L);
    }
    else if(Id==TEXT("Reserve"))L.Reserve[A]=FMath::Clamp(L.Reserve[A]+B,0,100);
    else if(Id==TEXT("Surplus")){L.AutoSell=L.AutoSell==A?-1:A;G.Report(L.AutoSell<0?TEXT("自动出售已关闭"):TEXT("每日 18:00 自动出售"));}
    else if(Id==TEXT("Dest"))To=A;
    else if(Id==TEXT("Travel"))
    {
        if(S.Lands[A].Owned)BeginTrip(A);
        else {Confirm=7;Choice=A;Show(EPage::Confirm);}
    }
    else if(Id==TEXT("Dispatch"))G.Dispatch(S.Local,To,A,B);
    else if(Id==TEXT("AutoShip"))G.Route(To,A,B);
    else if(Id==TEXT("Chapter"))
    {
        if(G.ChapterReward()){Sfx(12);if(G.Finale){G.Finale=false;Show(EPage::Ending);}}
    }
    else if(Id==TEXT("Commission"))G.ClaimCommission(A);
    else if(Id==TEXT("Story"))
    {
        if(G.CompletePersonalStory(A))
        {
            Focus=A;Sfx(12);if(auto* Resident=L.Person(A))Pulse(Cell(Resident->Position),4,-1,0);
            Show(EPage::StoryReward,A);Hint=0;
        }
    }
    else if(Id==TEXT("CommunityFund"))G.FundCommunityProject(A);
    else if(Id==TEXT("CommunityVisit"))
    {
        FIntPoint At;
        const auto* Definition=CommunityProjectDefinition(A);
        if(Definition&&G.CommunityProjectSite(A,At))
        {
            const bool Arrived=Definition->Island==S.Local||G.Travel(Definition->Island);
            if(Arrived&&!G.NewDay)
            {
                Show(EPage::Play);
                FActionTile Goal;Goal.P=At;Goal.Node=G.Here().Nodes.IndexOfByPredicate([At](const FTINode& Node){return Node.Cell==At;});
                WalkTo(Goal,true);
            }
        }
    }
    else if(Id==TEXT("Promotion"))
    {
        Promote(G,PromoAds);
    }
    else
    {
        bool Handled=false;
        for(auto* Module:Modules())if(Module->Command(*this,Id,A,B)){Handled=true;break;}
        if(!Handled){UE_LOG(LogTideIsland,Warning,TEXT("Unknown button: %s"),*Id.ToString());return;}
    }
    if(IsPlaying&&G.NewDay)
    {
        G.NewDay=false;ClockDelta=0;
        if(!Testing&&!Demo&&!Reviewing&&G.Save(SlotName(3)))Harbor::PictureOfTown(*this,3);
        Show(S.Insolvent?EPage::Failure:EPage::Closing);Sfx(S.Insolvent?SfxFlop:SfxDay);if(!S.Insolvent)Harbor::NightFalls(*this);
    }
    if(G.AlertId==Alerts||G.GoodNews)Sfx((Id==TEXT("Buy")||Id==TEXT("Sell")||Id==TEXT("Submit"))?8:1);
    if(IsPlaying){G.CheckBadges();if(Page==EPage::Play&&S.Insolvent)Show(EPage::Failure);}
}
