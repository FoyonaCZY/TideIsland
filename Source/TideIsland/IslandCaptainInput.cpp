#include "IslandCaptain.h"
#include "IslandLines.h"
#include "HarborIntro.h"
#include "HarborGuide.h"
#include "IslandGuide.h"
#include "HarborFishing.h"
#include "HarborPhoto.h"
#include "HarborParty.h"
#include "HarborHUD.h"
#include "CoastalScene.h"
#include "IslandCommunityArt.h"
#include "IslandFlora.h"
#include "ProceduralMeshComponent.h"
#include "IslandClay.h"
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
            // The scene lets people keep to the pavement and sit on chairs, so either place will do. Nobody talks to somebody who is indoors.
            const auto* Drawn=Scene?Scene->RenderPos.Find(Person.Id):nullptr;
            double D=FVector2D::Distance(Location,Person.Position);
            if(Scene&&!Scene->Seen(Person.Id)||Drawn&&(FVector2D::Distance(*Drawn,Person.Position)>1.85||FromPlayer&&D>1.88))continue;
            if(Drawn)D=FMath::Min(D,FVector2D::Distance(Location,*Drawn));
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
    double Reach=FromPlayer?1.15:.46;
    for(const auto* Module:Modules())Module->Nearest(*this,Location,R,Reach);
    return R;
}
FString AIslandCaptain::Prompt(const FActionTile& Target)const
{
    auto& L=Game.Here();
    if(Modules().IsValidIndex(Target.Module))return Modules()[Target.Module]->Prompt(*this,Target);
    if(auto* Person=L.Person(Target.Person))return TEXT("交谈");
    if(auto* B=L.ById(Target.Place))
    {
        if(B->Hours)return FString::Printf(TEXT("施工中 %d 小时"),B->Hours);
        if(B->Kind==Field)
        {
            if(B->Crop<0)return FString(TEXT("播种"));
            if(B->Ripe())return FString(TEXT("收获"));
            return B->WaterDay==Game.S.Day||Game.S.Weather==Showers?FString::Printf(TEXT("%d 小时后成熟"),FMath::Max(1,GrowHours[B->Crop]-B->Growth/2)):FString(TEXT("浇水"));
        }
        if(!IsRoad(B->Kind))return FString(Plans[B->Kind].Label)+TEXT("");
    }
    if(L.Nodes.IsValidIndex(Target.Node))
    {
        auto& N=L.Nodes[Target.Node];
        const TCHAR* What[]={TEXT("修剪"),TEXT("清理"),TEXT("采摘"),TEXT("钓鱼"),TEXT("赶海"),TEXT("查看"),TEXT("捡垃圾"),TEXT("取蜂蜜")};
        return N.Kind==TidePool&&!Game.Low()?TEXT("等待退潮"):FString(What[N.Kind]);
    }
    if(Coast(L.Id,Game.S.Player)<1.75)return TEXT("钓鱼");
    return TEXT("");
}


void AIslandCaptain::MoveView(float Dt)
{
    auto* PC=GetWorld()->GetFirstPlayerController();if(!PC)return;
    auto& S=Game.S;auto Hold=[&](FKey K){return PC->IsInputKeyDown(K);};
    auto* UI=Cast<AHarborHUD>(PC->GetHUD());const bool OverUI=UI&&UI->Over();
    FVector2D Way(double(Hold(EKeys::W)||Hold(EKeys::Up))-double(Hold(EKeys::S)||Hold(EKeys::Down)),double(Hold(EKeys::D)||Hold(EKeys::Right))-double(Hold(EKeys::A)||Hold(EKeys::Left)));
    if(Hold(EKeys::LeftControl)||Hold(EKeys::RightControl))Way=FVector2D::ZeroVector;
    if(Edges&&Way.IsNearlyZero()&&MouseOK&&!Holding&&!Lensing.Keys&&Fullscreen())
    {
        int W=0,H=0;PC->GetViewportSize(W,H);constexpr double Rim=2;
        Way=FVector2D(double(Cursor.Y<=Rim)-double(Cursor.Y>=H-1-Rim),double(Cursor.X>=W-1-Rim)-double(Cursor.X<=Rim));
    }
    const double Pace=6.4*FMath::Clamp(LiveZoom/5350.,.3,2.6)*(Fast?2.:1.);
    const FVector2D Want=Way.IsNearlyZero()?FVector2D::ZeroVector:Way.GetSafeNormal().GetRotated(LiveYaw)*Pace;
    Glide+=(Want-Glide)*(1.-FMath::Exp(-Dt*(Want.IsNearlyZero()?12.:9.)));if(Want.IsNearlyZero()&&Glide.Size()<.02)Glide=FVector2D::ZeroVector;
    S.Player+=Glide*Dt;
    // The right button takes hold of the ground, and the ground stays under the pointer.
    const bool Down=Hold(EKeys::RightMouseButton);
    if(Down&&!Holding&&!OverUI&&MouseOK){Holding=1;Grab=Point;GrabAt=Cursor;}
    else if(Down&&Holding==1&&FVector2D::Distance(Cursor,GrabAt)>6)Holding=2;
    if(Holding==2&&MouseOK){S.Player=Grab-(Point-Cam);Cam=S.Player;Glide=FVector2D::ZeroVector;}
    const bool Tapped=!Down&&Holding==1;if(!Down)Holding=0;
    if(Hold(EKeys::MiddleMouseButton)){if(Twisting)S.Camera+=(Cursor.X-Twist)*.22;Twisting=true;Twist=Cursor.X;}else Twisting=false;
    S.Camera+=(double(Hold(EKeys::E))-double(Hold(EKeys::Q)))*Dt*85.;
    S.Player.X=FMath::Clamp(S.Player.X,-11.,26.);S.Player.Y=FMath::Clamp(S.Player.Y,-21.,21.);
    if(Designing())Offset=S.Player;
    if(Tapped&&Designing())Back(); // pressed and let go without dragging: put the tool away
}
void AIslandCaptain::Paint()
{
    FIntPoint P=Cell(Point);
    if(LastPaint==P)return;
    LastPaint=P;
    if(Remove)
    {
        const auto* B=Game.Here().At(P);
        if(!B&&Game.Here().Zone(P)){if(Game.Paint(P,0,0))Sfx(3);}
        else if(!B)Game.Fail(TEXT("未选中建筑"));
        // Small things go at once, anything that hurts asks first.
        else if(B->Level==1&&(IsRoad(B->Kind)||B->Kind==Garden||B->Kind==Grove||B->Kind==Fence||(B->Kind==Field&&B->Crop<0))){if(Game.SellBuilding(B->Id))Sfx(3);}
        else {Focus=B->Id;Confirm=3;Show(EPage::Confirm);}
    }
    else if(Zone>=0){if(Game.Paint(P,Zone,Style))Sfx(2);}
    else if(Carry)
    {
        const int Id=Carry;
        if(!Game.Relocate(Id,P,Rotate))return;
        Sfx(3);DropTool();Show(EPage::Build);Chosen=Id;
    }
    else if(Letting()){if(Game.LetLot(Plan,P,Style,Rotate))Sfx(2);}
    else if(const bool Gift=Granting();Game.Build(Plan,P,Style,Rotate)){Sfx(3);++BuiltAt;if(Gift)Show(EPage::Play);}
}
bool AIslandCaptain::Letting()const{return Let&&Tide::Leasable(Plan)&&!Granting();}
bool AIslandCaptain::Granting()const{const auto& Q=Game.S.Economy.Grant;return Q.Id&&Q.Building==Plan;}
void AIslandCaptain::DropTool(){Carry=0;Zone=-1;Remove=false;}
bool AIslandCaptain::ClickGame(double X,double Y)
{
    if(Page==EPage::Fishing)return true;
    if(!IsPlaying||!MouseOK)return false;
    if(Planning()){LastPaint={-99,-99};Paint();return true;}
    if(Page==EPage::Build)
    {
        const auto* B=Game.Here().ById(Aim().Place);
        Chosen=B&&B->Id!=Chosen?B->Id:0;if(Chosen)Sfx(SfxTick);
        return true;
    }
    if(Page!=EPage::Play)return false;
    const FActionTile Goal=Aim();
    // A ship in the strait: that is where the money passes by
    if(!Goal.Place&&Goal.Node<0&&!Goal.Person&&Goal.Module<0&&Scene&&Scene->Lines)
    {
        FVector From,Way;auto* PC=GetWorld()->GetFirstPlayerController();
        if(PC&&PC->DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,From,Way)&&Scene->Lines->ShipUnder(From,Way)){Sfx(SfxPress);Show(EPage::Transit);return true;}
    }
    Route.Reset();Pending=false;Execute(Goal);return true;
}
FActionTile AIslandCaptain::Aim()const
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    FActionTile Goal=Hover;
    if(PC&&Scene&&Goal.Module<0)
    {
        FVector Ray,Direction;
        if(PC->DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Ray,Direction))
        {
            double Best=DBL_MAX;
            auto Intersect=[&](const FBox& Bounds,double& At)
            {
                double Near=0,Far=50000.;
                for(int Axis=0;Axis<3;Axis++)
                {
                    if(FMath::Abs(Direction[Axis])<.000001)
                    {
                        if(Ray[Axis]<Bounds.Min[Axis]||Ray[Axis]>Bounds.Max[Axis])return false;
                        continue;
                    }
                    double A=(Bounds.Min[Axis]-Ray[Axis])/Direction[Axis],B=(Bounds.Max[Axis]-Ray[Axis])/Direction[Axis];
                    if(A>B)Swap(A,B);
                    Near=FMath::Max(Near,A);Far=FMath::Min(Far,B);
                    if(Far<Near)return false;
                }
                At=Near;return Far>=0;
            };
            auto Triangle=[&](const FVector& A,const FVector& B,const FVector& D,double& RayDepth)
            {
                const FVector Edge=B-A,Other=D-A;
                const FVector Cross=FVector::CrossProduct(Direction,Other);
                const double Determinant=FVector::DotProduct(Edge,Cross);
                if(FMath::Abs(Determinant)<.0000001)return false;
                const double Inverse=1./Determinant;
                const FVector From=Ray-A;
                const double U=FVector::DotProduct(From,Cross)*Inverse;
                if(U<0||U>1)return false;
                const FVector Q=FVector::CrossProduct(From,Edge);
                const double V=FVector::DotProduct(Direction,Q)*Inverse;
                if(V<0||U+V>1)return false;
                RayDepth=FVector::DotProduct(Other,Q)*Inverse;
                return RayDepth>=0&&RayDepth<50000.;
            };
            auto MeshHit=[&](UProceduralMeshComponent* Mesh,double& Hit)
            {
                const FTransform Transform=Mesh->GetComponentTransform();
                bool Any=false;Hit=DBL_MAX;
                for(int Section=0;Section<Mesh->GetNumSections();Section++)if(const auto* Part=Mesh->GetProcMeshSection(Section))
                {
                    if(!Part->bSectionVisible)continue;
                    for(int Index=0;Index+2<Part->ProcIndexBuffer.Num();Index+=3)
                    {
                        const FVector A=Transform.TransformPosition(FVector(Part->ProcVertexBuffer[Part->ProcIndexBuffer[Index]].Position));
                        const FVector B=Transform.TransformPosition(FVector(Part->ProcVertexBuffer[Part->ProcIndexBuffer[Index+1]].Position));
                        const FVector D=Transform.TransformPosition(FVector(Part->ProcVertexBuffer[Part->ProcIndexBuffer[Index+2]].Position));
                        double At=0;
                        if(Triangle(A,B,D,At)&&At<Hit){Hit=At;Any=true;}
                    }
                }
                return Any;
            };
            for(int I=0;I<Game.Here().Places.Num()&&I<Scene->Houses.Num();I++)
            {
                const auto& Building=Game.Here().Places[I];
                if(OpenTile(Building.Kind)||Building.Kind==Fence||!Scene->Houses[I])continue;
                double At=0;
                if(Intersect(Scene->Houses[I]->Bounds.GetBox(),At)&&At<Best&&MeshHit(Scene->Houses[I],At)&&At<Best)
                {
                    Best=At;Goal=FActionTile();Goal.P=Building.Cell;Goal.Place=Building.Id;
                }
                if((Building.Kind==Grove||Building.Kind==Orchard)&&Scene->Flora)
                {
                    // Trees and berry rows are instanced, so test their crowns directly.
                    const FVector Middle=WorldAt(Game.S.Local,Pt(Building.Cell),0);
                    if(Intersect(FBox(Middle-FVector(260,260,20),Middle+FVector(260,260,470)),At)&&At<Best&&Scene->Flora->Trace(Building,Game.S.Local,Game.S.Season(),Ray,Direction,At)&&At<Best)
                    {
                        Best=At;Goal=FActionTile();Goal.P=Building.Cell;Goal.Place=Building.Id;
                    }
                }
            }
            // Joint projects are drawn after the places. A click anywhere on them means the site they stand on.
            const auto Marks=Tide::Clay::Landmarks(Game,Game.S.Local);
            for(int I=0;I<Marks.Num();I++)
            {
                const int Layer=Game.Here().Places.Num()+I;double At=0;if(!Scene->Houses.IsValidIndex(Layer)||!Scene->Houses[Layer])continue;
                if(Intersect(Scene->Houses[Layer]->Bounds.GetBox(),At)&&At<Best&&MeshHit(Scene->Houses[Layer],At)&&At<Best)
                {
                    Best=At;Goal=FActionTile();Goal.P=Marks[I].Cell;Goal.Node=Game.Here().Nodes.IndexOfByPredicate([&](const auto& Entry){return Entry.Cell==Marks[I].Cell;});
                }
            }
            for(int I=0;I<Game.Here().Nodes.Num();I++)
            {
                const auto& Node=Game.Here().Nodes[I];
                if(Node.RestUntil>Game.S.Day||Node.Kind==Pool||Node.Kind==TidePool)continue;
                if(Node.Kind==Vista&&Marks.ContainsByPredicate([&](const auto& Mark){return Mark.Cell==Node.Cell;}))continue;
                double Radius=Node.Kind==Tree?230.:Node.Kind==Boulder?110.:Node.Kind==Fruit?82.:Node.Kind==Vista?112.:47.;
                double Height=Node.Kind==Tree?590.:Node.Kind==Vista?190.:Node.Kind==Boulder?116.:Node.Kind==Fruit?102.:43.;
                const FVector Center=WorldAt(Game.S.Local,Pt(Node.Cell),0);
                double At=0;
                if(Intersect(FBox(Center-FVector(Radius,Radius,0),Center+FVector(Radius,Radius,Height)),At)&&At<Best)
                {
                    Tide::Clay::Batch Object;Object.Detail=0;Object.SeasonId=Game.S.Season();
                    Object.Object(Node,Game.S.Local,Game.S.Day,Game.Low());
                    double Hit=DBL_MAX;
                    for(int Index=0;Index+2<Object.Ind.Num();Index+=3)
                    {
                        double RayDepth=0;
                        if(Triangle(Object.Pos[Object.Ind[Index]],Object.Pos[Object.Ind[Index+1]],Object.Pos[Object.Ind[Index+2]],RayDepth))Hit=FMath::Min(Hit,RayDepth);
                    }
                    if(Hit<Best){Best=Hit;Goal=FActionTile();Goal.P=Node.Cell;Goal.Node=I;}
                }
            }
            for(const auto& Resident:Game.Here().People)
            {
                auto At=Resident.Position;if(const auto* Rendered=Scene->RenderPos.Find(Resident.Id))At=*Rendered;else if(!Scene->Seen(Resident.Id))continue;
                const FVector Center=WorldAt(Game.S.Local,At,8);
                double RayDepth=0;
                if(Intersect(FBox(Center-FVector(33,33,0),Center+FVector(33,33,Resident.Age<18?144.:198.)),RayDepth)&&RayDepth<Best)
                {
                    Best=RayDepth;Goal=FActionTile();Goal.P=Cell(Resident.Position);Goal.Person=Resident.Id;
                }
            }
        }
    }
    return Goal;
}
bool AIslandCaptain::Release(){LastPaint={-99,-99};return true;}
void AIslandCaptain::StartFishing(FIntPoint P){Harbor::BeginFishing(*this,P);}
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
    if(Page==EPage::Film){if(Left||Right||Press(EKeys::AnyKey))Harbor::EndFilm(*this);return;}
    if(Press(EKeys::Escape)){Back();return;}
    if(Page==EPage::Fishing){Harbor::FishingInput(*this,Dt);return;}
    if(Page==EPage::Shift)
    {
        const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five},Pads[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive};
        for(int I=0;I<5;++I)if(Press(Digits[I])||Press(Pads[I]))Command(TEXT("ShiftMake"),I);
        if(Press(EKeys::SpaceBar))Command(TEXT("ShiftHit"));
        if(ReturnKey&&Rush.Stage==3){Command(TEXT("ShiftDone"));return;}
        if(Left&&UI)UI->Click();
        return;
    }
    if(Page==EPage::Postcard)
    {
        auto& Q=Harbor::Finder;
        FVector2D Walk(double(Hold(EKeys::W))-double(Hold(EKeys::S)),double(Hold(EKeys::D))-double(Hold(EKeys::A)));
        Q.At+=Walk.GetRotated(LiveYaw)*(Dt*Q.Zoom*.0011);
        const FVector2D Off=Q.At-Game.S.Player;if(Off.Size()>14.)Q.At=Game.S.Player+Off.GetSafeNormal()*14.;
        Q.Yaw+=(double(Hold(EKeys::E)||Hold(EKeys::Right))-double(Hold(EKeys::Q)||Hold(EKeys::Left)))*Dt*62.;
        Q.Pitch=FMath::Clamp(Q.Pitch+(double(Hold(EKeys::R)||Hold(EKeys::Up))-double(Hold(EKeys::F)||Hold(EKeys::Down)))*Dt*26.,-72.,-9.);
        if(Wheel)Q.Zoom=FMath::Clamp(Q.Zoom*FMath::Pow(.88,double(Wheel)),900.,9500.);
        if(Press(EKeys::SpaceBar)||Press(EKeys::F12)){Command(TEXT("Shutter"));return;}
        if(Right){Back();return;}
        if(Left&&UI)UI->Click();
        return;
    }
    if(Page==EPage::Festival&&Party.Stage){Harbor::PartyKeys(*this,*PC,Left);return;}
    if(Page==EPage::Errand)
    {
        double F=double(Hold(EKeys::W)||Hold(EKeys::Up))-double(Hold(EKeys::S)||Hold(EKeys::Down)),Rt=double(Hold(EKeys::D)||Hold(EKeys::Right))-double(Hold(EKeys::A)||Hold(EKeys::Left));
        Steer=FVector2D(F,Rt).GetRotated(LiveYaw);
        if(Left&&UI&&Errand.Stage==3){UI->Click();return;}
        if(Left&&UI&&Cursor.Y<150*UI->Sc&&Cursor.X<140*UI->Sc){UI->Click();return;}
        if(Steer.IsNearlyZero()&&Hold(EKeys::LeftMouseButton)&&MouseOK){const FVector2D Toward=Point-Game.S.Player;if(Toward.Size()>.35)Steer=Toward.GetSafeNormal();}
        Fast=Fast||Hold(EKeys::SpaceBar);
        if(ReturnKey&&Errand.Stage==3)Command(TEXT("ErrandDone"));
        return;
    }
    if(Left&&Page==EPage::Museum&&UI&&!Harbor::OnButton(*UI)&&Harbor::TankTap(*this)){Sfx(7);return;}
    if(Left&&UI&&UI->Click())return;
    if(Harbor::FishLogKeys(*this))return;
    if(Page==EPage::Title){if(ReturnKey)Show(EPage::NewGame);return;}
    if(Page==EPage::NewGame){if(ReturnKey)StartNew();return;}
    if(Page==EPage::Confirm){if(ReturnKey)Command(TEXT("Yes"));return;}
    if(IsPlaying&&Page!=EPage::Failure&&Page!=EPage::Closing)
    {
        if(Press(EKeys::F5)){Save(4);return;}
        if(Press(EKeys::F9)){if(!SaveLabels[4].IsEmpty()){Confirm=2;Choice=4;Show(EPage::Confirm);}else Game.Fail(TEXT("暂无快速存档"));return;}
    }
    if(Page==EPage::Pause&&Press(EKeys::SpaceBar)){Back();return;}
    if(Page==EPage::Phone&&Press(EKeys::Tab)){Back();return;}
    if(Page==EPage::Closing&&ReturnKey){Back();return;}
    if(Right&&Page!=EPage::Play&&!Designing()){Back();return;}
    if(Page!=EPage::Play&&!Designing())
    {
        if(Wheel||Press(EKeys::PageDown)||Press(EKeys::PageUp))
            Command(TEXT("Scroll"),Wheel?-Wheel:(Press(EKeys::PageDown)?1:-1));
        if(ReturnKey&&Page==EPage::Journal&&Game.Objective()>=100)Command(TEXT("Chapter"));
        return;
    }
    const bool OverUI=UI&&UI->Over();
    if(Wheel&&Designing()&&OverUI)Command(TEXT("Scroll"),-Wheel);
    else if(Wheel&&!OverUI)
    {
        // Towards the pointer: what is under it stays there.
        const double Was=Game.S.Zoom;Game.S.Zoom=FMath::Clamp(Was*FMath::Pow(.84,double(Wheel)),1500.,16000.);
        if(MouseOK&&Game.S.Zoom!=Was&&LiveZoom>100.){Game.S.Player=Point-(Point-Cam)*(Game.S.Zoom/LiveZoom);if(Designing())Offset=Game.S.Player;}
    }
    if(Press(EKeys::Home)){Game.S.Camera=26;Game.S.Zoom=6000;Game.S.Player=Offset=FVector2D(.8,1.7);}
    if(Designing())
    {
        const bool Ctrl=Hold(EKeys::LeftControl)||Hold(EKeys::RightControl);
        if(Press(EKeys::B)){DropTool();Show(EPage::Play);return;}
        if(Ctrl&&Press(EKeys::Z)){Command(TEXT("Undo"));return;}
        if(Press(EKeys::PageUp)||Press(EKeys::PageDown)){Command(TEXT("NextPlan"),Press(EKeys::PageDown)?1:-1);return;}
        if(Press(EKeys::R))Rotate=(Rotate+(Fast?3:1))%4;
        if(Press(EKeys::V))Style=(Style+1)%CountStyles;
        if(Press(EKeys::Delete)||Press(EKeys::X)){Command(TEXT("Remove"));return;}
        if(Press(EKeys::F)&&MouseOK&&!OverUI){Command(TEXT("Sample"),Aim().Place);return;}
        MoveView(Dt);if(!Designing())return;
        const bool Drags=!Carry&&(Zone>=0||Remove||Plan==Road||Plan==Lamp||Plan==Garden||Plan==Grove||Plan==Fence||Plan==Field);
        if(Planning()&&MouseOK&&!OverUI&&Hold(EKeys::LeftMouseButton)&&Drags)Paint();
        if(!Hold(EKeys::LeftMouseButton))Release();
        return;
    }
    if(Press(EKeys::SpaceBar)){Command(TEXT("Speed"),Speed?0:FMath::Max(1,OldSpeed));return;}
    if(Press(EKeys::One))Command(TEXT("Speed"),1);
    if(Press(EKeys::Two))Command(TEXT("Speed"),2);
    if(Press(EKeys::Three))Command(TEXT("Speed"),4);
    if(Press(EKeys::B)){Show(EPage::Build,Plan,Plans[Plan].Group);return;}
    struct FKeyPage {FKey Key;EPage Page;};
    const FKeyPage Pages[]={{EKeys::N,EPage::Nation},{EKeys::K,EPage::Treasury},{EKeys::J,EPage::Economy},{EKeys::U,EPage::Trade},{EKeys::T,EPage::Transit},{EKeys::G,EPage::Tourism},{EKeys::P,EPage::Politics},
        {EKeys::O,EPage::Abroad},{EKeys::I,EPage::News},{EKeys::Tab,EPage::Phone},{EKeys::C,EPage::Stores},{EKeys::V,EPage::Reviews}};
    if(Press(EKeys::R)){Show(EPage::Nation,0,2);return;}
    for(const auto& Q:Pages)if(Press(Q.Key)){Command(TEXT("Page"),int(Q.Page));return;}
    if(Press(EKeys::J)){Show(EPage::Journal);return;}
    if(Press(EKeys::M)){Show(EPage::Map);return;}
    if(Press(EKeys::Z)){Show(EPage::Calendar);return;}
    if(Press(EKeys::H)||Press(EKeys::F1)){Show(EPage::Help);return;}
    if(Press(EKeys::F2)||Press(EKeys::F12)){Show(EPage::Postcard);return;}
    MoveView(Dt);
}
