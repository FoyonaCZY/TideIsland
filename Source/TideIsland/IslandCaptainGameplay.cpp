#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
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
    if(Page==EPage::Closing){Show(Game.S.Event>=0?EPage::Event:EPage::Play);return;}
    if(!IsPlaying){Show(EPage::Title);return;}
    if(Game.S.Insolvent){Show(EPage::Failure);return;}
    if(Page==EPage::Play){Show(EPage::Pause);return;}
    if(Page==EPage::Plan||Page==EPage::Build) {Show(EPage::Play);return;}
    if(Page==EPage::Saves||Page==EPage::Settings||Page==EPage::Help)
    {
        Show(Parent==EPage::Pause?EPage::Pause:EPage::Play);
        return;
    }
    if(Page==EPage::Person&&Previous==EPage::Citizens)
    {
        auto Id=Focus;
        Show(EPage::Citizens);
        Scroll=FMath::Max(0,Game.Here().People.IndexOfByPredicate([Id](auto& R){return R.Id==Id;})/8);
        return;
    }
    if(Page==EPage::Project&&Previous==EPage::Finance){Show(EPage::Finance,0,2);return;}
    if(Page==EPage::Fishing)Game.Report(TEXT("已收起钓竿，鱼饵随水漂走了。"),false);
    Show(EPage::Play);
}
bool AIslandCaptain::WalkTo(FActionTile Goal,bool Interact)
{
    auto& G=Game.Map();
    auto A=Cell(Game.S.Player);
    if(!FMap::Inside(Goal.P)||Coast(Game.S.Local,Pt(Goal.P))<-.15)return Game.Fail(TEXT("前面是海，试试靠岸一点的位置"));
    FIntPoint End=G.Approach(Goal.P,A);
    if(!G.Walk(End))return Game.Fail(TEXT("前方无法通行"));
    int Cost=0;
    auto Path=G.Path(A,End,&Cost);
    if(Cost<0)return Game.Fail(TEXT("路被挡住了，从另一侧试试"));
    Intent=Goal;Route=MoveTemp(Path);Pending=Interact;
    if(Route.IsEmpty()&&FVector2D::Distance(Pt(End),Game.S.Player)>.16)Route.Add(End);
    Moving=!Route.IsEmpty();
    if(!Moving&&Pending)
    {
        Pending=false;
        if(FVector2D::Distance(Game.S.Player,Pt(Goal.P))<=1.65)Execute(Goal);
        else return Game.Fail(TEXT("没有可以靠近的位置"));
    }
    return true;
}
void AIslandCaptain::Execute(FActionTile Goal)
{
    auto& L=Game.Here();
    if(auto* R=L.Person(Goal.Person))
    {
        if(FVector2D::Distance(R->Position,Game.S.Player)>1.9)
        {
            Goal.P=Cell(R->Position);
            if(Goal.P==Cell(Game.S.Player))return;
            WalkTo(Goal,true);return;
        }
        Focus=R->Id;
        Game.Chat(*R);Show(EPage::Chat,Focus);
        Hint=0;Seen=Game.AlertId;Sfx(9);return;
    }
    auto* B=L.ById(Goal.Place);
    if(!Goal.bFish&&Goal.Node<0&&(!B||IsRoad(B->Kind))){WalkTo(Goal,false);return;}
    if(FVector2D::Distance(Game.S.Player,Pt(Goal.P))>1.68){WalkTo(Goal,true);return;}
    Route.Reset();Pending=false;FirstRun=false;
    FVector2D D=Pt(Goal.P)-Game.S.Player;
    if(D.Size()>.08)Heading=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
    if(Goal.bFish){StartFishing(Goal.P);return;}
    if(B)
    {
        Focus=B->Id;
        if(B->Kind==Field&&B->Ready())
        {
            int Effect=B->Ripe()?4:B->Crop<0?2:7;
            int Item=B->Crop>=0?B->Crop:GrainSeed+Game.S.SelectedSeed,Prev=Game.S.Pack[Item];
            if(Game.Harvest(*B)){Sfx(Effect);Pulse(B->Cell,Effect,Item,Game.S.Pack[Item]-Prev);}
        }
        else if(B->Kind==Market&&B->Ready())Show(EPage::Shop);
        else if(B->Kind==Hall)Show(EPage::Journal);
        else if(B->Kind==Warehouse&&B->Ready())Show(EPage::Stocks,0,1);
        else if(B->Kind==Station&&B->Ready())Show(EPage::Customs);
        else Show(EPage::Project,B->Id);
    }
    else if(auto* Site=L.Node(Goal.P))
    {
        if(Site->Kind==Pool){StartFishing(Goal.P);return;}
        TArray<int> Prev=Game.S.Pack;
        if(Game.Gather(*Site))
        {
            int I=0;while(I<CountItems&&Prev[I]==Game.S.Pack[I])++I;
            int Effect=Site->Kind==Tree||Site->Kind==Boulder?3:4;
            Sfx(Effect);Pulse(Goal.P,Effect,I==CountItems?-1:I,I==CountItems?0:Game.S.Pack[I]-Prev[I]);
        }
    }
    Game.CheckBadges();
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
        if(A<0||A>int(EPage::Postcard))return;
        EPage Target=static_cast<EPage>(A);
        if(Target==EPage::Saves||Target==EPage::Help||Target==EPage::Settings)Parent=Page;
        if(Target==EPage::Build)Show(Target,Plan,B==5?5:Plans[Plan].Group);
        else Show(Target,0,B);
        if(Target==EPage::Postcard)Hint=2.5;
    }
    else if(Id==TEXT("Back"))Back();
    else if(Id==TEXT("Start")){StartNew();return;}
    else if(Id==TEXT("Tab")){Tab=A;Scroll=0;Pick=0;Bounce=.09;}
    else if(Id==TEXT("Scroll"))Scroll=FMath::Max(0,Scroll+A);
    else if(Id==TEXT("Select"))Pick=A;
    else if(Id==TEXT("Difficulty"))Difficulty=FMath::Clamp(A,0,2);
    else if(Id==TEXT("Heritage"))Heritage=FMath::Clamp(A,0,2);
    else if(Id==TEXT("Outfit")){int& Part=A==1?Hat:Hair;Part=(Part+B+4)%4;}
    else if(Id==TEXT("Coat"))Coat=FMath::Clamp(A,0,5);
    else if(Id==TEXT("Pref"))
    {
        switch(A)
        {
        case 0:Music+=B;break;case 1:Volume+=B;break;case 2:Quality+=B;break;case 3:HudScale+=B;break;case 4:Duration+=B;break;
        case 5:Labels=!Labels;break;case 6:ShowGuide=!ShowGuide;break;case 7:Subtle=!Subtle;break;
        }
        Music=FMath::Clamp(Music,0,100);Volume=FMath::Clamp(Volume,0,100);Quality=FMath::Clamp(Quality,0,3);
        HudScale=FMath::Clamp(HudScale,85,120);Duration=FMath::Clamp(Duration,15,60);
        SetPrefs(true);
    }
    else if(Id==TEXT("Confirm")){Confirm=A;Choice=B;Show(EPage::Confirm);}
    else if(Id==TEXT("Yes"))
    {
        int What=Confirm;
        Back();
        if(What==1)Save(Choice);
        if(What==2)Load(Choice);
        if(What==3&&G.SellBuilding(Focus)){if(Page!=EPage::Plan)Show(EPage::Play);Sfx(3);}
        if(What==4)Advance(Dusk-S.Minute);
        if(What==5||What==6)
        {
            if(IsPlaying&&!G.Save(SlotName(3)))return;
            IsPlaying=false;
            if(What==5&&!Testing&&!Demo){FPlatformMisc::RequestExit(false);return;}
            RefreshSaves();G.StartGame(1,173,0);Show(EPage::Title);PositionCamera(0,true);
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
    else if(Id==TEXT("SeedNext")){S.SelectedSeed=(S.SelectedSeed+A+6)%6;G.Report(FString(TEXT("播种选择  ·  "))+Goods[S.SelectedSeed+GrainSeed].Label);}
    else if(Id==TEXT("Seed")){S.SelectedSeed=A;Show(EPage::Play);G.Report(FString(TEXT("已选择"))+Goods[A+GrainSeed].Label);}
    else if(Id==TEXT("Speed"))
    {
        if(A==0&&Speed>0)OldSpeed=Speed;
        Speed=FMath::Clamp(A,0,4);
    }
    else if(Id==TEXT("Snap"))
    {
        FString Name=FPaths::ProjectSavedDir()/TEXT("Postcards")/(FDateTime::Now().ToString(TEXT("Tide-%Y%m%d-%H%M%S"))+TEXT(".png"));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Name),true);
        Hint=0;FScreenshotRequest::RequestScreenshot(Name,false,false);Sfx(5);G.Log(TEXT("拍摄了一张海岛明信片，保存在 Postcards。"));
    }
    else if(Id==TEXT("Blueprint")){Pick=Plan=A;}
    else if(Id==TEXT("BuildMenu"))Show(EPage::Build,Plan,Plans[Plan].Group);
    else if(Id==TEXT("Plan")){Plan=A;Remove=false;Zone=-1;Show(EPage::Plan,A);}
    else if(Id==TEXT("Zone")){Zone=A;Remove=false;Show(EPage::Plan);}
    else if(Id==TEXT("Remove")){Remove=Page==EPage::Plan?!Remove:true;Zone=-1;if(Page!=EPage::Plan)Show(EPage::Plan);}
    else if(Id==TEXT("Rotate"))Rotate=(Rotate+A+4)%4;
    else if(Id==TEXT("Style"))Style=(Style+B+CountStyles)%CountStyles;
    else if(Id==TEXT("Inspect")){Focus=A;Show(EPage::Project,A);}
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
        if(auto* Site=L.ById(A)){Site->Priority=(Site->Priority+1)%3;G.Assign(L);G.Schedule(L);G.Report(TEXT("工班和招聘顺序已更新"));}
    }
    else if(Id==TEXT("Crop"))
    {
        if(auto* Site=L.ById(A)){Site->Crop=(Site->Crop+B+6)%6;++G.Revision;G.Report(FString(TEXT("下次改种"))+Goods[Site->Crop].Label);}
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
    else if(Id==TEXT("Store"))G.Transfer(A,B,true);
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
        if(Id==TEXT("TourCap"))L.VisitorLimit=FMath::Clamp(L.VisitorLimit+B,0,80);
        G.Assign(L);G.Utilities(L);
    }
    else if(Id==TEXT("Reserve"))L.Reserve[A]=FMath::Clamp(L.Reserve[A]+B,0,100);
    else if(Id==TEXT("Surplus")){L.AutoSell=L.AutoSell==A?-1:A;G.Report(L.AutoSell<0?TEXT("已取消自动出口"):TEXT("每日 18 点出口余货，至少保留 4 份"));}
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
    else if(Id==TEXT("Respond")){if(G.Respond(A))Show(EPage::Play);}
    else if(Id==TEXT("Commission"))G.ClaimCommission(A);
    else if(Id==TEXT("Story"))
    {
        if(G.CompletePersonalStory(A))
        {
            Focus=A;Sfx(12);if(auto* Resident=L.Person(A))Pulse(Cell(Resident->Position),4,-1,0);
            Show(EPage::StoryReward,A);Hint=0;
        }
    }
    else if(Id==TEXT("Promotion"))
    {
        if(G.CanPay(90)){G.Change(Events,-90);L.Promotion+=3;G.Report(TEXT("宣传单已送出，未来三天增加旅客"));}
    }
    else {UE_LOG(LogTideIsland,Warning,TEXT("Unknown button: %s"),*Id.ToString());return;}
    if(IsPlaying&&G.NewDay)
    {
        G.NewDay=false;ClockDelta=0;
        if(!Testing&&!Demo)G.Save(SlotName(3));
        Show(S.Insolvent?EPage::Failure:EPage::Closing);Sfx(12);
    }
    if(G.AlertId==Alerts||G.GoodNews)Sfx((Id==TEXT("Buy")||Id==TEXT("Sell")||Id==TEXT("Submit"))?8:1);
    if(IsPlaying){G.CheckBadges();if(Page==EPage::Play&&S.Insolvent)Show(EPage::Failure);}
}
