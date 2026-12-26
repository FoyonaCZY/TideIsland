#include "IslandReel.h"
#include "IslandCaptain.h"
#include "HarborFishing.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandFair.h"
#include "IslandFestival.h"
#include "IslandSights.h"
#include "TideIsland.h"
#include "IslandBuildKit.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

namespace Tide
{
#if TIDE_TOOLS
namespace
{
using FJson=TSharedPtr<FJsonObject>;
struct FReelState
{
    bool Checked=false,Enabled=false;
    FString Out;
    TArray<FJson> Shots;
    int Shot=-1,Tick=0,Taken=0,Cue=0,Settle=0;
    TArray<TPair<FKey,int>> Held;
};
FReelState Reel;

const TMap<FString,EPage>& ReelPages()
{
    static const TMap<FString,EPage> Pages={
        {TEXT("Title"),EPage::Title},{TEXT("New"),EPage::NewGame},{TEXT("Saves"),EPage::Saves},{TEXT("Confirm"),EPage::Confirm},
        {TEXT("Settings"),EPage::Settings},{TEXT("Play"),EPage::Play},{TEXT("Pause"),EPage::Pause},{TEXT("Help"),EPage::Help},
        {TEXT("Map"),EPage::Map},{TEXT("Plan"),EPage::Plan},{TEXT("Finance"),EPage::Treasury},{TEXT("Shop"),EPage::Shop},
        {TEXT("Journal"),EPage::Journal},{TEXT("Build"),EPage::Build},{TEXT("Stocks"),EPage::Stocks},{TEXT("Pantry"),EPage::Pantry},
        {TEXT("Workshop"),EPage::Workshop},{TEXT("Citizens"),EPage::Citizens},{TEXT("Person"),EPage::Person},{TEXT("Chat"),EPage::Chat},
        {TEXT("Customs"),EPage::Customs},{TEXT("Nation"),EPage::Nation},{TEXT("Treasury"),EPage::Treasury},{TEXT("Economy"),EPage::Economy},{TEXT("Desk"),EPage::Desk},{TEXT("Trade"),EPage::Trade},{TEXT("Transit"),EPage::Transit},{TEXT("Tourism"),EPage::Tourism},{TEXT("Team"),EPage::Team},{TEXT("Match"),EPage::Match},{TEXT("Stamps"),EPage::Stamps},{TEXT("Abroad"),EPage::Abroad},{TEXT("Politics"),EPage::Politics},{TEXT("News"),EPage::News},{TEXT("Election"),EPage::Election},{TEXT("Envoy"),EPage::Envoy},{TEXT("Freight"),EPage::Freight},{TEXT("Project"),EPage::Project},{TEXT("Closing"),EPage::Closing},
        {TEXT("Event"),EPage::Event},{TEXT("Fishing"),EPage::Fishing},{TEXT("Failure"),EPage::Failure},{TEXT("Ending"),EPage::Ending},
        {TEXT("Postcard"),EPage::Postcard},{TEXT("StoryReward"),EPage::StoryReward},{TEXT("Community"),EPage::Community},
        {TEXT("Phone"),EPage::Phone},{TEXT("Shift"),EPage::Shift},{TEXT("Staff"),EPage::Staff},{TEXT("Weather"),EPage::Weather},{TEXT("GroupChat"),EPage::GroupChat},{TEXT("Catch"),EPage::Catch},{TEXT("FishBook"),EPage::FishBook},{TEXT("Museum"),EPage::Museum},
        {TEXT("Calendar"),EPage::Calendar},{TEXT("Festival"),EPage::Festival},{TEXT("Reviews"),EPage::Reviews},{TEXT("Merchant"),EPage::Merchant},
        {TEXT("Errand"),EPage::Errand},{TEXT("Adoption"),EPage::Adoption},{TEXT("Album"),EPage::Album},{TEXT("Weather"),EPage::Weather},{TEXT("Stores"),EPage::Stores},{TEXT("Marketing"),EPage::Marketing},{TEXT("Wholesale"),EPage::Wholesale},{TEXT("Regulars"),EPage::Regulars},{TEXT("Regular"),EPage::Regular},{TEXT("Film"),EPage::Film}};
    return Pages;
}
double Num(const FJson& J,const TCHAR* Key,double Default)
{
    double V=Default;J->TryGetNumberField(Key,V);return V;
}
bool Pair(const FJson& J,const TCHAR* Key,FVector2D& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
    if(!J->TryGetArrayField(Key,A)||A->Num()<2)return false;
    Out=FVector2D((*A)[0]->AsNumber(),(*A)[1]->AsNumber());return true;
}
void Emptied(FSim& G)
{
    auto& L=G.Here();
    L.Places.Reset();L.Nodes.Reset();L.Zones.Reset();
}
// One flat display lawn: buildings are laid out on every other tile in view order.
void StageGallery(AIslandCaptain& P,const FJson& J)
{
    auto& G=P.Game;auto& L=G.Here();
    const TArray<TSharedPtr<FJsonValue>>* List=nullptr;
    TArray<int> Kinds;
    if(J->TryGetArrayField(TEXT("kinds"),List))for(const auto& V:*List)Kinds.Add(FMath::Clamp(int(V->AsNumber()),0,int(Clay::Kit::KitKinds)-1));
    else for(int K=0;K<CountKinds;++K)Kinds.Add(K);
    Emptied(G);
    L.People.SetNum(FMath::Min(L.People.Num(),int(Num(J,TEXT("people"),0))));
    const int Columns=FMath::Max(1,int(Num(J,TEXT("columns"),7))),Gap=FMath::Max(1,int(Num(J,TEXT("gap"),2)));
    const int Style=int(Num(J,TEXT("style"),0)),Level=FMath::Clamp(int(Num(J,TEXT("level"),1)),1,3);
    const int Turn=int(Num(J,TEXT("turn"),0)),Hours=int(Num(J,TEXT("hours"),0));
    // Optional lists walk along with the kinds: "styles":[0,1,2], "levels":[1,2,3], "hourly":[0,1,4].
    auto Each=[&](const TCHAR* Key,int I,int Default){const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;return J->TryGetArrayField(Key,Values)&&Values->Num()?int((*Values)[I%Values->Num()]->AsNumber()):Default;};
    FVector2D From(4,-Gap*(Columns-1)/2);Pair(J,TEXT("origin"),From);const FIntPoint Origin=Cell(From);   // "origin":[x,y] puts the first lot elsewhere, say on the shore
    for(int I=0;I<Kinds.Num();++I)
    {
        const FIntPoint At=Origin+FIntPoint(I/Columns*Gap,I%Columns*Gap);
        auto& B=G.Add(L,Kinds[I],At,Each(TEXT("styles"),I,Style)%CountStyles,Each(TEXT("turns"),I,Turn),true);
        B.Level=FMath::Clamp(Each(TEXT("levels"),I,Level),1,3);B.Hours=Each(TEXT("hourly"),I,Hours);B.Online=Num(J,TEXT("closed"),0)<=0;B.Upgrade=Num(J,TEXT("upgrade"),0)>0;
        if(Kinds[I]==Field)
        {
            const int Crop=int(Num(J,TEXT("crop"),I%6));
            B.Crop=Crop;B.Growth=int(GrowHours[Crop]*2*Num(J,TEXT("grown"),1.));
        }
    }
    G.Rebuild(L);++G.SceneRevision;
}
void StageCrowd(AIslandCaptain& P,const FJson& J)
{
    auto& G=P.Game;auto& L=G.Here();
    const int Columns=FMath::Max(1,int(Num(J,TEXT("columns"),8)));
    const double Gap=Num(J,TEXT("gap"),.36);
    FVector2D Origin(6,0);Pair(J,TEXT("origin"),Origin);
    if(Num(J,TEXT("clear"),1)>0)Emptied(G);
    for(int I=0;I<L.People.Num();++I)
    {
        auto& R=L.People[I];
        R.Position=Origin+FVector2D(I/Columns*Gap*1.6,(I%Columns-(Columns-1)*.5)*Gap);
        R.Path.Reset();R.Mode=int(Num(J,TEXT("mode"),I%11));
        if(J->HasField(TEXT("ages"))&&I%4==1)R.Age=12;
        if(J->HasField(TEXT("ages"))&&I%4==3)R.Age=71;
    }
    G.Rebuild(L);++G.SceneRevision;
}
void Perform(AIslandCaptain& P,const FJson& C)
{
    auto* PC=P.GetWorld()->GetFirstPlayerController();
    auto* UI=PC?Cast<AHarborHUD>(PC->GetHUD()):nullptr;
    int X=0,Y=0;if(PC)PC->GetViewportSize(X,Y);
    FVector2D V;
    const TArray<TSharedPtr<FJsonValue>>* Cmd=nullptr;
    FString Text;
    if(C->TryGetArrayField(TEXT("cmd"),Cmd)&&Cmd->Num())
        P.Command(FName(*(*Cmd)[0]->AsString()),Cmd->Num()>1?int((*Cmd)[1]->AsNumber()):0,Cmd->Num()>2?int((*Cmd)[2]->AsNumber()):0);
    if(Pair(C,TEXT("mouse"),V)){P.Lensing.Pointer=true;P.Lensing.Cursor=FVector2D(V.X*X,V.Y*Y);}
    if(Pair(C,TEXT("click"),V))
    {
        P.Lensing.Pointer=true;P.Lensing.Cursor=P.Cursor=FVector2D(V.X*X,V.Y*Y);P.MouseOK=P.Pointer();
        if(UI)UI->Click();
    }
    if(Pair(C,TEXT("act"),V)){FActionTile Goal=P.Nearest(V);P.Execute(Goal);}
    if(Pair(C,TEXT("walk"),V)){FActionTile Goal;Goal.P=Cell(V);P.WalkTo(Goal,false);}
    if(Pair(C,TEXT("face"),V))P.Heading=FMath::RadiansToDegrees(FMath::Atan2(V.Y-P.Game.S.Player.Y,V.X-P.Game.S.Player.X));
    if(C->TryGetStringField(TEXT("page"),Text))if(const auto* Page=ReelPages().Find(Text))P.Show(*Page,int(Num(C,TEXT("pick"),0)),int(Num(C,TEXT("tab"),0)));
    if(C->TryGetStringField(TEXT("console"),Text)&&PC)PC->ConsoleCommand(Text);
    if(C->HasField(TEXT("run"))){P.Game.Progress(int(Num(C,TEXT("run"),0)));}
    if(C->TryGetStringField(TEXT("key"),Text)&&PC)
    {
        const FKey Key(*Text);
        P.Lensing.Keys=true;
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f));
        Reel.Held.Add({Key,Reel.Tick+FMath::Max(1,FMath::RoundToInt(Num(C,TEXT("hold"),.04)*30.))});
    }
}
void Stage(AIslandCaptain& P,const FJson& J)
{
    auto& G=P.Game;
    FString Text,Save=TEXT("new");J->TryGetStringField(TEXT("save"),Save);
    P.Lensing=FReelLens();
    P.Difficulty=1;P.Heritage=0;P.Coat=int(Num(J,TEXT("coat"),0));P.Hat=int(Num(J,TEXT("hat"),0));P.Hair=int(Num(J,TEXT("hair"),0));
    P.StartNew();
    if(Save!=TEXT("new")&&!G.Load(TEXT("TideReview_")+Save))UE_LOG(LogTideIsland,Error,TEXT("Reel: missing save TideReview_%s"),*Save);
    ++P.Epoch;
    const int Island=int(Num(J,TEXT("island"),0));
    if(Island!=G.S.Local)
    {
        if(!G.S.Lands[Island].Owned)G.Setup(Island);
        G.S.Local=Island;++G.SceneRevision;
    }
    auto& L=G.Here();
    if(J->HasField(TEXT("day"))){G.S.Day=int(Num(J,TEXT("day"),1));G.S.Today.Day=G.S.Day;}
    if(J->HasField(TEXT("run")))G.Progress(int(Num(J,TEXT("run"),0)));
    if(J->HasField(TEXT("minute")))G.S.Minute=FMath::Clamp(int(Num(J,TEXT("minute"),540)),DayStart,Dusk-1);
    if(J->HasField(TEXT("weather")))G.S.Weather=FMath::Clamp(int(Num(J,TEXT("weather"),0)),0,4);
    G.NewDay=false;P.IsPlaying=true;
    if(J->TryGetStringField(TEXT("stage"),Text)){if(Text==TEXT("gallery"))StageGallery(P,J);else if(Text==TEXT("crowd"))StageCrowd(P,J);else if(Text==TEXT("surfaces")){Emptied(G);G.Rebuild(L);++G.SceneRevision;}}
    if(P.Scene)P.Scene->ShowSurfaces(Text==TEXT("surfaces"));
    // "projects":[2,0,-1,...] finished phases of the six joint projects, a negative number is the phase being built
    const TArray<TSharedPtr<FJsonValue>>* Marks=nullptr;
    if(J->TryGetArrayField(TEXT("projects"),Marks))
    {
        for(int I=0;I<Marks->Num()&&I<G.S.CommunityProjects.Num();++I){auto& Mark=G.S.CommunityProjects[I];const int Now=int((*Marks)[I]->AsNumber());Mark.Stage=FMath::Clamp(FMath::Abs(Now)-int(Now<0),0,3);Mark.Funded=Now<0;Mark.HoursRemaining=Now<0?4:0;}
        ++G.SceneRevision;
    }
    FVector2D At;
    if(Pair(J,TEXT("at"),At))G.S.Player=At;
    P.Heading=Num(J,TEXT("heading"),P.Heading);
    G.S.Camera=Num(J,TEXT("yaw"),G.S.Camera);G.S.Zoom=Num(J,TEXT("zoom"),G.S.Zoom);
    FVector2D Look=G.S.Player;bool Free=Pair(J,TEXT("look"),Look);
    if(J->HasField(TEXT("kind")))
    {
        const int Id=L.Nearest(int(Num(J,TEXT("kind"),0)),Cell(G.S.Player));
        if(const auto* B=L.ById(Id)){Look=Pt(B->Cell);Free=true;P.Focus=Id;if(J->HasField(TEXT("front")))G.S.Camera=26.+B->Turn*90.+Num(J,TEXT("front"),0);}
        else UE_LOG(LogTideIsland,Error,TEXT("Reel: no building of kind %d"),int(Num(J,TEXT("kind"),0)));
    }
    // "stadium":level puts one up where the town has the most room for it, founds a team in the middle of a cup and looks there.
    // "match":0 today, 1 tomorrow, 2 the day after
    if(const int Level=int(Num(J,TEXT("stadium"),0));Level>0&&L.Places.Num())
    {
        FTIPlace B;B.Kind=Tide::Stadium;B.Level=Level;B.Hours=0;double Best=-1e9;
        if(const auto* Old=L.Places.FindByPredicate([](const FTIPlace& Q){return Q.Kind==Tide::Stadium;})){B.Cell=Old->Cell;B.Turn=Old->Turn;const int Id=Old->Id;L.Places.RemoveAll([&](const FTIPlace& Q){return Q.Id==Id;});}
        else for(int X=-7;X<=22;++X)for(int Y=-14;Y<=14;++Y)for(int Turn=0;Turn<4;++Turn)
        {
            FTIPlace T=B;T.Cell=FIntPoint(X,Y);T.Turn=Turn;double Score=-.12*FVector2D::Distance(FVector2D(X,Y),FVector2D(7,1))-(Turn?.4:0);TArray<FIntPoint> Mine;Tide::ForCells(T,[&](FIntPoint Q){Mine.Add(Q);if(Coast(0,Pt(Q))<1.2)Score-=1000;});
            for(const auto& Q:L.Places)Tide::ForCells(Q,[&](FIntPoint C){if(Mine.Contains(C))Score-=Tide::IsRoad(Q.Kind)?100:Tide::Large(Q.Kind)?30:3;});if(Score>Best){Best=Score;B.Cell=T.Cell;B.Turn=Turn;}
        }
        TArray<FIntPoint> Mine;Tide::ForCells(B,[&](FIntPoint Q){Mine.Add(Q);});L.Places.RemoveAll([&](const FTIPlace& Q){bool Hit=false;Tide::ForCells(Q,[&](FIntPoint C){Hit|=Mine.Contains(C);});return Hit;});
        int Id=1;for(const auto& Q:L.Places)Id=FMath::Max(Id,Q.Id+1);B.Id=Id+900;L.Places.Add(B);FVector2D Mid(0,0);for(const auto& Q:Mine)Mid+=Pt(Q)/Mine.Num();if(!J->HasField(TEXT("look")))Look=Mid;Free=true;
        auto& T=G.S.Team;G.S.Chapter=FMath::Max(G.S.Chapter,3);G.S.Wallet+=300;if(!T.Founded)Tide::FoundTeam(G);const int Round=int(Num(J,TEXT("round"),2));T.Round=Round;T.Season=G.S.Day-Tide::MatchDayOf(G,Round)+T.Season+int(Num(J,TEXT("match"),0));G.Rebuild(L);++G.SceneRevision;
    }
    // "fest":[x,y] aims at the beach of today's festival: cm inland from the water, cm to the right for whoever comes from the sea
    if(FVector2D Local;Pair(J,TEXT("fest"),Local)){const int Today=FestivalOn(G.S.Day);Look=Fest::Waterside(G,Today<0?int(NewYear):Today).Shore.Tile(Local.X,Local.Y);Free=true;}
    if(J->HasField(TEXT("focuskind")))P.Focus=L.Nearest(int(Num(J,TEXT("focuskind"),0)),Cell(G.S.Player));
    if(J->HasField(TEXT("person")))
    {
        const int Index=int(Num(J,TEXT("person"),0));
        if(L.People.IsValidIndex(Index)){Look=L.People[Index].Position;Free=true;P.Focus=L.People[Index].Id;}
    }
    if(Free||J->HasField(TEXT("pitch"))||J->HasField(TEXT("fov"))||J->HasField(TEXT("lift"))||J->HasField(TEXT("boat"))||J->HasField(TEXT("whale")))
    {
        auto& V=P.Lensing;V.Camera=true;V.Look=Look;V.Yaw=G.S.Camera;V.Zoom=G.S.Zoom;
        V.Pitch=Num(J,TEXT("pitch"),-47);V.Lift=Num(J,TEXT("lift"),85);V.Fov=Num(J,TEXT("fov"),0);
    }
    P.Speed=int(Num(J,TEXT("speed"),0));P.Lensing.Clock=P.Speed>0;
    P.Subtle=Num(J,TEXT("subtle"),0)>0;P.Hint=0;P.Seen=G.AlertId;P.Labels=Num(J,TEXT("labels"),1)>0;
    FString Page=TEXT("Play");J->TryGetStringField(TEXT("page"),Page);
    bool Hud=true;J->TryGetBoolField(TEXT("hud"),Hud);
    P.Lensing.NoHud=!Hud;
    if(Page==TEXT("Title")||Page==TEXT("New"))P.IsPlaying=false;
    if(J->HasField(TEXT("turn"))){G.S.World.Turn=int(Num(J,TEXT("turn"),0));G.S.World.Until=G.S.Day+8;}
    if(Page==TEXT("Team")||Page==TEXT("Match"))
    {
        // A team in the middle of a cup, with a match today
        auto& T=G.S.Team;G.S.Chapter=FMath::Max(G.S.Chapter,3);G.S.Wallet+=300;if(!T.Founded)Tide::FoundTeam(G);const int Round=int(Num(J,TEXT("round"),2));
        T.Season=G.S.Day-Round*7;T.Round=Round;for(int I=0;I<T.Points.Num();++I){T.Points[I]=(I*5+Round*2)%(Round*3+1);T.Margin[I]=(I*17)%31-12;}for(auto& Q:T.Squad){Q.Power=FMath::Min(900,Q.Power+150);Q.Fresh=60+Q.Person%40;}
    }
    if(Page==TEXT("Stamps"))
    {
        // Pictures that were put into Saved/Photos by hand
        if(!G.S.Lands[0].Built(Tide::PostOffice))for(auto& B:G.S.Lands[0].Places)if(B.Kind==Tide::Park&&B.Ready()){B.Kind=Tide::PostOffice;break;}
        const int Many=int(Num(J,TEXT("photos"),6));for(int I=0;I<Many;++I){FTIPhoto Q;Q.Id=G.S.Album.Next++;Q.Day=G.S.Day-I;Q.Subject=(I*3+2)%Tide::CountSubjects;Q.Mood=I%4;Q.Score=52+I*7%45;Q.File=FString::Printf(TEXT("review_%d.png"),I%6);G.S.Album.Photos.Insert(Q,0);}
        const int Out=int(Num(J,TEXT("issued"),4));for(int I=0;I<Out;++I){G.S.Stamps.Ready=0;G.S.Stamps.Upside=0;Tide::IssueStamp(G,G.S.Album.Photos[I+1].Id,I%3);}G.S.Stamps.Ready=0;
    }
    if(Page==TEXT("Event"))G.S.Event=int(Num(J,TEXT("pick"),0));
    if(Page==TEXT("Fishing"))Harbor::FishingDemo(P);
    if(J->HasField(TEXT("focus")))P.Focus=int(Num(J,TEXT("focus"),0));
    if(const int Index=int(Num(J,TEXT("who"),-1));L.People.IsValidIndex(Index)){P.Focus=L.People[Index].Id;if(Num(J,TEXT("beside"),0)>0)G.S.Player=L.People[Index].Position+FVector2D(.62,.42);}
    if((Page==TEXT("Person")||Page==TEXT("Chat"))&&!L.Person(P.Focus)&&L.People.Num())P.Focus=L.People[0].Id;
    if(Page==TEXT("Project")&&!L.ById(P.Focus)&&L.Places.Num())P.Focus=L.Places.Last().Id;
    if(const auto* Target=ReelPages().Find(Page))P.Show(*Target,int(Num(J,TEXT("pick"),0)),int(Num(J,TEXT("tab"),0)));
    P.Hint=0;P.Plan=int(Num(J,TEXT("plan"),P.Plan));P.Focus=P.Focus;
    if(Pair(J,TEXT("mouse"),At))
    {
        int X=0,Y=0;if(auto* PC=P.GetWorld()->GetFirstPlayerController())PC->GetViewportSize(X,Y);
        P.Lensing.Pointer=true;P.Lensing.Cursor=FVector2D(At.X*X,At.Y*Y);
    }
    const TArray<TSharedPtr<FJsonValue>>* Lines=nullptr;
    if(J->TryGetArrayField(TEXT("console"),Lines))if(auto* PC=P.GetWorld()->GetFirstPlayerController())for(const auto& Line:*Lines)PC->ConsoleCommand(Line->AsString());
    P.PositionCamera(0,true);
}
}
bool ReelActive()
{
    if(!Reel.Checked)
    {
        Reel.Checked=true;
        FString Spec,Body;
        if(FParse::Value(FCommandLine::Get(),TEXT("TideReel="),Spec)&&FFileHelper::LoadFileToString(Body,*Spec))
        {
            FJson Root;auto Reader=TJsonReaderFactory<>::Create(Body);
            const TArray<TSharedPtr<FJsonValue>>* List=nullptr;
            if(FJsonSerializer::Deserialize(Reader,Root)&&Root.IsValid()&&Root->TryGetArrayField(TEXT("shots"),List))
                for(const auto& V:*List)Reel.Shots.Add(V->AsObject());
            else UE_LOG(LogTideIsland,Error,TEXT("Reel: unreadable spec %s"),*Spec);
            if(!FParse::Value(FCommandLine::Get(),TEXT("TideReelOut="),Reel.Out))Reel.Out=FPaths::ProjectSavedDir()/TEXT("Reel");
            IFileManager::Get().MakeDirectory(*Reel.Out,true);
            Reel.Enabled=true;
        }
    }
    return Reel.Enabled;
}
void RunReel(AIslandCaptain& P)
{
    if(!Reel.Enabled)return;
    auto& R=Reel;
    if(R.Shot<0)
    {
        // Let streaming, shaders and the first scene build finish on the wall clock, then lock the clock.
        if(++R.Settle<45)return;
        FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(1./30.);
        R.Shot=0;R.Tick=0;R.Taken=0;R.Cue=0;
        if(R.Shots.IsEmpty()){FPlatformMisc::RequestExit(false);return;}
        Stage(P,R.Shots[0]);return;
    }
    if(!R.Shots.IsValidIndex(R.Shot))
    {
        if(++R.Settle>45+20&&!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& J=R.Shots[R.Shot];
    ++R.Tick;
    if(auto* PC=P.GetWorld()->GetFirstPlayerController())for(int I=R.Held.Num()-1;I>=0;--I)if(R.Tick>=R.Held[I].Value)
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(R.Held[I].Key,IE_Released,0.f));R.Held.RemoveAt(I);
    }
    // "boat":0..5 stays with one of the canoes
    if(const int Boat=int(Num(J,TEXT("boat"),-1));Boat>=0&&P.Scene&&P.Scene->Fair&&P.Scene->Fair->Boats.IsValidIndex(Boat)){const FVector At=P.Scene->Fair->Boats[Boat].At.GetLocation();P.Lensing.Look=FVector2D(At.X,At.Y)/Unit;}
    // "whale":cm along their way, looks there. "round":seconds into a round of theirs is up to "wait"
    if(J->HasField(TEXT("whale"))&&P.Scene&&P.Scene->Sights&&P.Scene->Sights->Lane.Way.Num()){FVector D;const FVector At=P.Scene->Sights->Lane.At(Num(J,TEXT("whale"),0),D);P.Lensing.Look=FVector2D(At.X,At.Y)/Unit;}
    const double Wait=Num(J,TEXT("wait"),1.);
    const int Start=FMath::Max(2,FMath::RoundToInt(Wait*30.)),Frames=FMath::Max(1,int(Num(J,TEXT("frames"),1))),Every=FMath::Max(1,int(Num(J,TEXT("every"),3)));
    ReviewSound(P,*J,R.Tick,Start);
    // Cue times count from the first recorded frame, so negative times run during the warm-up.
    const TArray<TSharedPtr<FJsonValue>>* Script=nullptr;
    if(J->TryGetArrayField(TEXT("script"),Script))while(R.Cue<Script->Num())
    {
        const auto C=(*Script)[R.Cue]->AsObject();
        if(R.Tick<Start+FMath::RoundToInt(Num(C,TEXT("t"),0)*30.))break;
        Perform(P,C);++R.Cue;
    }
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(R.Taken<Frames)
    {
        if(R.Tick>=Start+R.Taken*Every)
        {
            FString Name=TEXT("shot");J->TryGetStringField(TEXT("name"),Name);
            const FString File=R.Out/(Frames>1?FString::Printf(TEXT("%s_%03d.png"),*Name,R.Taken):Name+TEXT(".png"));
            if(auto* PC=P.GetWorld()->GetFirstPlayerController())if(const auto* UI=Cast<AHarborHUD>(PC->GetHUD());UI&&!P.Lensing.NoHud)
                UE_LOG(LogTideIsland,Display,TEXT("WORDS %s %d | %s"),*Name,UI->Written,*FString::Join(UI->Wrote,TEXT(" / ")));
            FScreenshotRequest::RequestScreenshot(File,true,false);++R.Taken;
        }
        return;
    }
    for(const auto& Key:R.Held)if(auto* PC=P.GetWorld()->GetFirstPlayerController())PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key.Key,IE_Released,0.f));
    R.Held.Reset();
    ++R.Shot;R.Tick=0;R.Taken=0;R.Cue=0;R.Settle=45;
    if(R.Shots.IsValidIndex(R.Shot))Stage(P,R.Shots[R.Shot]);
}
#else
bool ReelActive(){return false;}
void RunReel(AIslandCaptain&){}
#endif
}
