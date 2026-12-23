#include "IslandCaptain.h"
#include "HarborHUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"

using namespace Tide;
FActionTile AIslandCaptain::Nearest(FVector2D Location,bool Human)const
{
    FActionTile R;
    auto& L=Game.Here();
    R.P=Cell(Location);
    if(auto* Place=L.At(R.P))R.Place=Place->Id;
    if(auto* Node=L.Node(R.P);Node&&Node->RestUntil<=Game.S.Day)R.Node=int(Node-L.Nodes.GetData());
    bool FromPlayer=Location.Equals(Game.S.Player,.0001);
    if(Human)
    {
        double Best=FromPlayer?.81:.31;
        for(auto& Person:L.People)
        {
            double D=FVector2D::Distance(Location,Person.Position);
            if(D<Best){Best=D;R.Person=Person.Id;R.P=Cell(Person.Position);}
        }
    }
    if(FromPlayer&&!R.Person)
    {
        double Best=1.53;
        R.Place=0;R.Node=-1;
        for(auto& B:L.Places)if(!IsRoad(B.Kind)&&B.Kind!=Fence)
        {
            double D=FVector2D::Distance(Location,Pt(B.Cell))-(B.Kind==Field?.24:0.);
            if(D<Best){Best=D;R.Place=B.Id;R.P=B.Cell;}
        }
        for(int i=0;i<L.Nodes.Num();i++)
        {
            auto& N=L.Nodes[i];
            double D=FVector2D::Distance(Location,Pt(N.Cell));
            if(N.RestUntil<=Game.S.Day&&D<Best){Best=D;R.P=N.Cell;R.Place=0;R.Node=i;}
        }
    }
    return R;
}
FString AIslandCaptain::Prompt(const FActionTile& Target)const
{
    auto& L=Game.Here();
    if(auto* Person=L.Person(Target.Person))return FString(TEXT("和 "))+Person->Name+TEXT(" 聊聊");
    if(auto* B=L.ById(Target.Place))
    {
        if(B->Hours)return FString::Printf(TEXT("%s  ·  还需 %d 工时"),Plans[B->Kind].Label,B->Hours);
        if(B->Kind==Field)
        {
            if(B->Crop<0)return FString(TEXT("播种"))+Goods[Game.S.SelectedSeed].Label;
            if(B->Ripe())return FString(TEXT("收获"))+Goods[B->Crop].Label;
            return FString::Printf(TEXT("%s  ·  %s  ·  约 %d 小时"),Goods[B->Crop].Label,(B->WaterDay==Game.S.Day||Game.S.Weather==Showers)?TEXT("湿润"):TEXT("可浇水"),FMath::Max(1,GrowHours[B->Crop]-B->Growth/2));
        }
        if(!IsRoad(B->Kind))return FString(Plans[B->Kind].Label)+TEXT("  ·  查看");
    }
    if(L.Nodes.IsValidIndex(Target.Node))
    {
        auto& N=L.Nodes[Target.Node];
        const TCHAR* What[]={TEXT("采集木料"),TEXT("开采石料"),TEXT("摘山莓"),TEXT("抛竿钓鱼"),TEXT("潮池赶海"),TEXT("登上观景台"),TEXT("清理沙滩"),TEXT("采野蜂蜜")};
        return N.Kind==TidePool&&!Game.Low()?TEXT("涨潮  ·  等待退潮"):FString(What[N.Kind]);
    }
    if(Coast(L.Id,Game.S.Player)<1.75)return TEXT("岸边垂钓");
    return TEXT("");
}


void AIslandCaptain::UpdateWalk(float Dt)
{
    auto& S=Game.S;
    auto* PC=GetWorld()->GetFirstPlayerController();
    FVector2D Direction=FVector2D::ZeroVector;
    if(PC&&!Testing&&!Demo)
    {
        double F=PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S);
        double R=PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A);
        Direction=FVector2D(F,R).GetRotated(LiveYaw);
    }
    if(!Direction.IsNearlyZero()){Pending=false;Route.Reset();}
    double WalkSpeed=1.43+S.Boots*.13;
    if(Fast)WalkSpeed*=1.67;
    if(Game.Map().Linked(Cell(S.Player)))WalkSpeed*=1.18;
    if(!Route.IsEmpty())
    {
        auto Delta=Pt(Route[0])-S.Player;
        if(!Game.Map().Walk(Route[0])){Route.Reset();Pending=false;Game.Fail(TEXT("道路改变，已停止行走"));}
        else if(Delta.Size()<=WalkSpeed*Dt+.015)
        {
            S.Player=Pt(Route[0]);Route.RemoveAt(0,1,EAllowShrinking::No);
            if(Route.IsEmpty()&&Pending)
            {
                Pending=false;
                if(!Intent.Person&&FVector2D::Distance(S.Player,Pt(Intent.P))>1.68)Game.Fail(TEXT("这里无法靠近目标"));
                else Execute(Intent);
            }
        }
        else Direction=Delta.GetSafeNormal();
    }
    Moving=!Direction.IsNearlyZero();
    if(!Moving)return;
    auto Delta=Direction.GetSafeNormal()*WalkSpeed*Dt;
    auto From=S.Player;
    auto Valid=[&](FVector2D P){return Game.Map().Stand(P)&&Coast(S.Local,P)>.24;};
    if(Valid(S.Player+Delta))S.Player+=Delta;
    else if(Valid(S.Player+FVector2D(Delta.X,0)))S.Player.X+=Delta.X;
    else if(Valid(S.Player+FVector2D(0,Delta.Y)))S.Player.Y+=Delta.Y;
    else if(!Route.IsEmpty()){Pending=false;Route.Reset();Game.Fail(TEXT("到不了那边，换条路试试"));}
    double Travel=FVector2D::Distance(From,S.Player);
    Heading+=FMath::FindDeltaAngleDegrees(Heading,FMath::RadiansToDegrees(FMath::Atan2(Direction.Y,Direction.X)))*FMath::Min(1.f,Dt*17.f);
    Gait+=Travel*7.3;
    Step+=Travel;
    if(Step>.54){Step=0;Sfx(0);}
}
void AIslandCaptain::Paint()
{
    FIntPoint P=Cell(Point);
    if(LastPaint==P)return;
    LastPaint=P;
    if(Remove)
    {
        if(auto* B=Game.Here().At(P)){Focus=B->Id;Confirm=3;Show(EPage::Confirm);}
        else Game.Fail(TEXT("这里没有可以出售的设施"));
    }
    else if(Zone>=0){if(Game.Paint(P,Zone,Style))Sfx(2);}
    else if(Game.Build(Plan,P,Style,Rotate)){Sfx(3);++BuiltAt;}
}
bool AIslandCaptain::ClickGame(double X,double Y)
{
    if(Page==EPage::Fishing){Reel();return true;}
    if(!IsPlaying||!MouseOK)return false;
    if(Planning()){LastPaint={-99,-99};Paint();return true;}
    if(Page!=EPage::Play)return false;
    auto* PC=GetWorld()->GetFirstPlayerController();
    FActionTile Goal=Hover;
    if(PC)
    {
        // Project the upper torso as well as the ground so clicking a visible head selects the resident.
        double Best=FMath::Clamp(110000./LiveZoom,13.,44.);
        for(auto& R:Game.Here().People)
        {
            FVector2D Out;
            if(PC->ProjectWorldLocationToScreen(WorldAt(Game.S.Local,R.Position,115),Out))
            {
                double D=FVector2D::Distance(Cursor,Out);
                if(D<Best){Goal.P=Cell(R.Position);Goal.Person=R.Id;Best=D;}
            }
        }
        if(!Goal.Person&&!Goal.Place&&Goal.Node<0)
        {
            double Closest=FMath::Clamp(166000./LiveZoom,17.,68.);
            for(auto& B:Game.Here().Places)
            {
                if(OpenTile(B.Kind))continue;
                FVector2D Out;
                if(PC->ProjectWorldLocationToScreen(WorldAt(Game.S.Local,Pt(B.Cell),150),Out))
                {
                    double D=FVector2D::Distance(Cursor,Out);
                    if(D<Closest){Goal.P=B.Cell;Goal.Place=B.Id;Closest=D;}
                }
            }
        }
    }
    Route.Reset();Pending=false;Execute(Goal);return true;
}
bool AIslandCaptain::Release(){LastPaint={-99,-99};return true;}
void AIslandCaptain::StartFishing(FIntPoint P)
{
    if(!Game.Cast(P))return;
    Hook=P;CatchTime=T;
    TargetFish=.33+Game.Roll(36)/100.;
    FishWidth=.138+Game.S.Rod*.025;Show(EPage::Fishing);
    Deadline=T+16;Sfx(7);
}
double AIslandCaptain::Bobber()const{return .5-.48*FMath::Cos((T-CatchTime)*3.45);}
void AIslandCaptain::Reel()
{
    if(Page!=EPage::Fishing)return;
    double D=FMath::Abs(Bobber()-TargetFish);
    int Rating=T>Deadline?0:D<FishWidth*.41?2:D<FishWidth?1:0;
    Game.Catch(Hook,Rating);Show(EPage::Play);ActionTime=.47;
    if(Rating)Sfx(4);
}
void AIslandCaptain::HandleInput(float Dt)
{
    auto* PC=GetWorld()->GetFirstPlayerController();if(!PC)return;
    auto* UI=Cast<AHarborHUD>(PC->GetHUD());
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Hold=[&](FKey K){return PC->IsInputKeyDown(K);};
    bool ReturnKey=Press(EKeys::Enter), Left=Press(EKeys::LeftMouseButton), Right=Press(EKeys::RightMouseButton);
    bool WheelUp=Press(EKeys::MouseScrollUp),WheelDown=Press(EKeys::MouseScrollDown);
    int Wheel=int(WheelUp)-int(WheelDown);
    Fast=Hold(EKeys::LeftShift)||Hold(EKeys::RightShift);
    if(Press(EKeys::Escape)){Back();return;}
    if(Page==EPage::Fishing)
    {
        if(Press(EKeys::E)||Left||Press(EKeys::SpaceBar)||T>Deadline)Reel();
        return;
    }
    if(Left&&UI&&UI->Click())return;
    if(Page==EPage::Title){if(ReturnKey)Show(EPage::NewGame);return;}
    if(Page==EPage::NewGame){if(ReturnKey)StartNew();return;}
    if(Page==EPage::Confirm){if(ReturnKey)Command(TEXT("Yes"));return;}
    if(IsPlaying&&Page!=EPage::Failure&&Page!=EPage::Closing)
    {
        if(Press(EKeys::F5)){Save(4);return;}
        if(Press(EKeys::F9)){if(!SaveLabels[4].IsEmpty()){Confirm=2;Choice=4;Show(EPage::Confirm);}else Game.Fail(TEXT("还没有快速存档"));return;}
    }
    if(Page==EPage::Pause&&Press(EKeys::SpaceBar)){Back();return;}
    if(Page==EPage::Closing&&ReturnKey){Back();return;}
    if(Right){if(Page==EPage::Play&&MouseOK){FActionTile Goal;Goal.P=Cell(Point);WalkTo(Goal,false);}else Back();return;}
    if(Page==EPage::Postcard&&Press(EKeys::F12)){Command(TEXT("Snap"));return;}
    if(Page!=EPage::Play&&!Planning()&&Page!=EPage::Postcard)
    {
        if(Wheel||Press(EKeys::PageDown)||Press(EKeys::PageUp))
            Command(TEXT("Scroll"),Wheel?-Wheel:(Press(EKeys::PageDown)?1:-1));
        if(ReturnKey&&Page==EPage::Journal&&Game.Objective()>=100)Command(TEXT("Chapter"));
        return;
    }
    if(Wheel)Game.S.Zoom=FMath::Clamp(Game.S.Zoom*FMath::Pow(.86,double(Wheel)),2400.,15000.);
    if(Press(EKeys::Left))Game.S.Camera-=30;
    if(Press(EKeys::Right))Game.S.Camera+=30;
    if(Press(EKeys::Home)){Game.S.Camera=26;Game.S.Zoom=5350;Offset=Game.S.Player;}
    if(Page==EPage::Postcard)return;
    if(Planning())
    {
        if(Press(EKeys::B)){Show(EPage::Build,Plan,Plans[Plan].Group);return;}
        if(Press(EKeys::Q)||Press(EKeys::R))
        {
            do {Plan=(Plan+(Press(EKeys::R)?1:-1)+CountKinds)%CountKinds;}while(Plan==Hall);
            Zone=-1;Remove=false;
        }
        if(Press(EKeys::C)||Press(EKeys::Z))Rotate=(Rotate+(Press(EKeys::Z)?3:1))%4;
        if(Press(EKeys::V))Style=(Style+1)%CountStyles;
        if(Press(EKeys::Delete))Remove=!Remove;
        FVector2D Move(Hold(EKeys::W)-Hold(EKeys::S),Hold(EKeys::D)-Hold(EKeys::A));
        Offset+=Move.GetRotated(LiveYaw)*(Dt*6.*(Fast?2.:1.));
        Offset.X=FMath::Clamp(Offset.X,-10.,26.);Offset.Y=FMath::Clamp(Offset.Y,-22.,22.);
        if(MouseOK&&(!UI||!UI->Over())&&((Hold(EKeys::LeftMouseButton)&&(Zone>=0||Plan==Road)&&!Remove)||Press(EKeys::E)))Paint();
        if(!Hold(EKeys::LeftMouseButton))Release();
        return;
    }
    if(Press(EKeys::SpaceBar)){Command(TEXT("Speed"),Speed?0:OldSpeed);return;}
    if(Press(EKeys::One))Speed=1;
    if(Press(EKeys::Two))Speed=2;
    if(Press(EKeys::Three))Speed=4;
    if(Press(EKeys::T)){Advance(60);return;}
    if(Press(EKeys::N)){Confirm=4;Show(EPage::Confirm);return;}
    if(Press(EKeys::B)){Show(EPage::Build,Plan,Plans[Plan].Group);return;}
    if(Press(EKeys::I)){Show(EPage::Stocks);return;}
    if(Press(EKeys::J)){Show(EPage::Journal);return;}
    if(Press(EKeys::O)){Show(EPage::Journal,0,1);return;}
    if(Press(EKeys::Tab)){Show(EPage::Map);return;}
    if(Press(EKeys::M)){Show(EPage::Shop);return;}
    if(Press(EKeys::K)){Show(EPage::Finance);return;}
    if(Press(EKeys::L)){Show(EPage::Citizens);return;}
    if(Press(EKeys::H)||Press(EKeys::F1)){Show(EPage::Help);return;}
    if(Press(EKeys::G)){Show(EPage::Workshop);return;}
    if(Press(EKeys::Y)){Show(EPage::Customs);return;}
    if(Press(EKeys::F2)){Show(EPage::Postcard);return;}
    if(Press(EKeys::Q)||Press(EKeys::R))
    {
        Game.S.SelectedSeed=(Game.S.SelectedSeed+(Press(EKeys::R)?1:5))%6;
        Game.Report(FString(TEXT("选择了"))+Goods[GrainSeed+Game.S.SelectedSeed].Label);
    }
    if(Press(EKeys::P))
    {
        FTIPlace* Plot=nullptr;double Best=2.1;
        for(auto& B:Game.Here().Places)if(B.Kind==Field&&B.Ready()&&B.Crop<0)
        {
            double D=FVector2D::Distance(Game.S.Player,Pt(B.Cell));
            if(D<Best){Best=D;Plot=&B;}
        }
        if(!Plot)Game.Fail(TEXT("附近没有空菜畦，按 B 可再建一块"));
        else if(Game.Harvest(*Plot)){ActionTime=.4;Sfx(2);}
    }
    else if(Press(EKeys::F))
    {
        FActionTile Target;Target.bFish=true;Target.P=Cell(Game.S.Player);
        if(Coast(Game.S.Local,Game.S.Player)>1.85)
        {
            int NearestDistance=INT_MAX;
            for(auto& N:Game.Here().Nodes)if(N.Kind==Pool&&Range(N.Cell,Target.P)<NearestDistance)
            {
                NearestDistance=Range(N.Cell,Target.P);Target.P=N.Cell;
            }
            for(auto& B:Game.Here().Places)if(B.Ready()&&(B.Kind==Pier||B.Kind==Fishery)&&Range(B.Cell,Cell(Game.S.Player))<NearestDistance)
            {
                NearestDistance=Range(B.Cell,Cell(Game.S.Player));Target.P=B.Cell;
            }
        }
        Execute(Target);
    }
    else if(Press(EKeys::E))
    {
        auto Near=Nearest(Game.S.Player);
        if(!Near.Place&&!Near.Person&&Near.Node<0)
        {
            if(Coast(Game.S.Local,Game.S.Player)<1.75)StartFishing(Cell(Game.S.Player));
            else Game.Report(TEXT("靠近居民、农田或树木，或点击目标自动前往"));
        }
        else Execute(Near);
    }
}


