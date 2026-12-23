#include "IslandCaptain.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandSound.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

using namespace Tide;
void AIslandCaptain::Back()
{
    if(Page==EPage::Play){Show(EPage::Pause);return;}
    if(Page==EPage::Pause||Page==EPage::Closing){Show(EPage::Play);return;}
    if(Page==EPage::Event)return;
    if(Page==EPage::Title)return;
    if(Page==EPage::NewGame||Page==EPage::Saves||Page==EPage::Settings||Page==EPage::Help)Show(EPage::Title);
    else if(Page==EPage::Fishing){Show(EPage::Play);}
    else Show(EPage::Play);
}
bool AIslandCaptain::WalkTo(FActionTile Goal,bool Interact)
{
    TArray<FIntPoint> P=Game.Map().Path(Cell(Game.S.Player),Goal.P);
    if(P.IsEmpty()&&Goal.P!=Cell(Game.S.Player))return Game.Fail(TEXT("这条路被挡住了。可以从附近的石板路绕过去。"));
    Route=MoveTemp(P);Intent=Goal;Pending=Interact;Moving=!Route.IsEmpty();
    if(!Moving&&Interact)Execute(Goal);
    return true;
}
void AIslandCaptain::Execute(FActionTile Hit)
{
    if(Hit.Person)
    {
        if(auto* R=Game.Here().Person(Hit.Person))
        {
            if(FVector2D::Distance(R->Position,Game.S.Player)<2.1)Game.Chat(*R,false);
            else WalkTo(Hit,true);
            return;
        }
    }
    if(Hit.Place)
    {
        auto* B=Game.Here().ById(Hit.Place);if(!B)return;
        if(B->Kind==Field)
        {
            if(FVector2D::Distance(Game.S.Player,Pt(B->Cell))<1.65)Game.Harvest(*B);
            else WalkTo(Hit,true);
            return;
        }
        if(B->Kind==Market){Show(EPage::Shop);return;}
        if(B->Kind==Hall){Show(EPage::Journal);return;}
        Focus=B->Id;Show(IsHome(B->Kind)?EPage::Person:EPage::Project,B->Id);return;
    }
    if(auto* N=Game.Here().Node(Hit.P))
    {
        if(N->Kind==Pool){if(Game.S.Rod)StartFishing(Hit.P);else Game.Fail(TEXT("可以垂钓，但还需要鱼竿。按 M 打开市场。"));return;}
        if(N->Kind==TidePool&&!Game.Low()){Game.Fail(TEXT("等退潮后，再沿着礁石赶海。"));return;}
        if(FVector2D::Distance(Game.S.Player,Pt(Hit.P))<1.45)Game.Gather(*N);
        else WalkTo(Hit,true);
        return;
    }
    if(!WalkTo(Hit,false))return;

}
void AIslandCaptain::Command(FName Id,int A,int B)
{
    if(Id==TEXT("Page"))Show(static_cast<EPage>(A),B);
    else if(Id==TEXT("Start"))StartNew();
    else if(Id==TEXT("Difficulty"))Difficulty=FMath::Clamp(A,0,2);
    else if(Id==TEXT("Heritage"))Heritage=FMath::Clamp(A,0,2);
    else if(Id==TEXT("Build")){Plan=FMath::Clamp(A,0,CountKinds-1);Show(EPage::Build,Plan);}
    else if(Id==TEXT("Place")){Game.Build(Plan,Intent.P,Style,Rotate);Show(EPage::Play);}
    else if(Id==TEXT("NextBuild"))Plan=(Plan+1)%CountKinds;
    else if(Id==TEXT("PreviousBuild"))Plan=(Plan+CountKinds-1)%CountKinds;
    else if(Id==TEXT("Travel"))BeginTrip(A);
    else if(Id==TEXT("Save"))Save(A);
    else if(Id==TEXT("Load"))Load(A);
    else if(Id==TEXT("Return")){IsPlaying=false;Show(EPage::Title);}
    else if(Id==TEXT("Chapter"))Game.ChapterReward();
    else if(Id==TEXT("Respond"))Game.Respond(A);
    else if(Id==TEXT("Bank"))Game.Bank(A);
    else if(Id==TEXT("Buy"))Game.Buy(A,B);
    else if(Id==TEXT("Sell"))Game.Sell(A,B);
    else if(Id==TEXT("Deliver"))Game.Deliver(A);
    else if(Id==TEXT("Craft"))Game.Cook(A);
    else if(Id==TEXT("Tool"))Game.PurchaseTool(A);
    else if(Id==TEXT("Upgrade"))Game.Improve(A);
    else if(Id==TEXT("Toggle"))Game.Toggle(A);
    else if(Id==TEXT("SellBuilding"))Game.SellBuilding(A);
    else if(Id==TEXT("Jobs"))Game.SetJobs(A,B);
    else if(Id==TEXT("Chat")){if(auto* R=Game.Here().Person(A))Game.Chat(*R,false);}
    else if(Id==TEXT("Gift")){if(auto* R=Game.Here().Person(A))Game.Chat(*R,true);}
    else if(Id==TEXT("Paint"))Game.Paint(Intent.P,A,Style);
    else if(Id==TEXT("Food"))Game.Food(A);
    else if(Id==TEXT("Mode")){Game.Here().Policy=A%4;Game.Report(TEXT("社区政策调整了。")); }
    else if(Id==TEXT("Freight"))Game.Dispatch(Game.S.Local,A,B,Qty);
    else if(Id==TEXT("ReturnToPlay"))Show(EPage::Play);
    else if(Id==TEXT("Speed")){Speed=A?FMath::Clamp(A,0,3):0;}
    else if(Id==TEXT("Options")){SetPrefs(true);Game.Report(TEXT("设置已保存"));}
    else if(Id==TEXT("UpgradeMode"))Game.Improve(A);
    if(Audio&&Id!=TEXT("Chat"))Sfx(3);
}


