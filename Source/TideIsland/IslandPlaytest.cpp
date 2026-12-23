#include "IslandPlaytest.h"
#include "IslandCaptain.h"
#include "HarborHUD.h"
#include "TideIsland.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/ThreadSafeBool.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if !UE_BUILD_SHIPPING
namespace
{
struct FHarborPlaytestState;
using FHarborQAAction=TFunction<bool(AIslandCaptain&,AHarborHUD&,FHarborPlaytestState&)>;
struct FHarborQAStep
{
    FString Name;
    FHarborQAAction Begin;
    FHarborQAAction Verify;
    double Timeout=7.;
};
struct FHarborQALog:public FOutputDevice
{
    FThreadSafeBool UnknownCommand=false;
    void Serialize(const TCHAR* Text,ELogVerbosity::Type Verbosity,const FName& Category)override
    {
        if(FCString::Stristr(Text,TEXT("Unknown button:")))UnknownCommand=true;
        (void)Verbosity;(void)Category;
    }
};
struct FHarborPlaytestState
{
    TWeakObjectPtr<AIslandCaptain> Owner;
    TArray<FHarborQAStep> Steps;
    TArray<TSharedPtr<FJsonValue>> Assertions,Interactions,Fixtures;
    FTISession Before,Saved;
    FHarborQALog Log;
    FString Failure,Waiting;
    EPage LastPage=EPage::Title;
    double Started=0,StepStarted=0;
    bool Finished=false,LogAttached=false;
    int Passed=0,Failed=0,FieldId=0,ResidentId=0,BuiltId=0,PolicyBefore=0,ReserveBefore=0,StoryPrepItem=0,StoryPrepQuantity=0;
    FIntPoint BuildCell=FIntPoint::ZeroValue;
    Tide::FQuote BuildQuote;

    bool Require(AIslandCaptain& P,const FString& Name,bool Value,const FString& Detail=FString())
    {
        auto Item=MakeShared<FJsonObject>();
        Item->SetStringField(TEXT("name"),Name);Item->SetBoolField(TEXT("passed"),Value);
        Item->SetNumberField(TEXT("seconds"),P.T);Item->SetStringField(TEXT("detail"),Detail);
        Assertions.Add(MakeShared<FJsonValueObject>(Item));
        if(Value)Passed++;else{Failed++;if(Failure.IsEmpty())Failure=Name+(Detail.IsEmpty()?TEXT(""):TEXT(" — ")+Detail);}
        return Value;
    }
    void NoteFixture(const FString& Note)
    {
        Fixtures.Add(MakeShared<FJsonValueString>(Note));
        UE_LOG(LogTideIsland,Display,TEXT("Playtest fixture: %s"),*Note);
    }
    void Add(const FString& Name,FHarborQAAction Begin,FHarborQAAction Verify,double Timeout=7.)
    {
        FHarborQAStep Step;Step.Name=Name;Step.Begin=MoveTemp(Begin);Step.Verify=MoveTemp(Verify);Step.Timeout=Timeout;Steps.Add(MoveTemp(Step));
    }
    bool Click(AIslandCaptain& P,AHarborHUD& UI,FName Id,int A=0,int B=0)
    {
        FVector2D Found;
        if(!UI.Find(Id,A,Found)){Waiting=FString::Printf(TEXT("rendered control %s(%d,%d) is absent or disabled"),*Id.ToString(),A,B);return false;}
        const FTideHit* Chosen=nullptr;
        for(int Index=UI.Hits.Num()-1;Index>=0;Index--)if(UI.Hits[Index].Id==Id&&UI.Hits[Index].A==A&&UI.Hits[Index].B==B){Chosen=&UI.Hits[Index];break;}
        if(!Chosen){Waiting=FString::Printf(TEXT("rendered control %s has no active (%d,%d) variant"),*Id.ToString(),A,B);return false;}
        const double LogicalX=Chosen->X+Chosen->W*.5,LogicalY=Chosen->Y+Chosen->H*.5;
        for(int Index=UI.Hits.Num()-1;Index>=0;Index--)if(UI.Hits[Index].Inside(LogicalX,LogicalY))
        {
            const auto& Front=UI.Hits[Index];
            if(Front.Id!=Id||Front.A!=A||Front.B!=B)
            {
                Failure=FString::Printf(TEXT("Control %s(%d,%d) is covered by %s(%d,%d)"),*Id.ToString(),A,B,*Front.Id.ToString(),Front.A,Front.B);return false;
            }
            break;
        }
        Before=P.Game.S;
        P.Cursor=FVector2D(LogicalX*UI.Sc,LogicalY*UI.Sc);P.MouseOK=true;
        UI.Mx=LogicalX;UI.My=LogicalY;
        auto Item=MakeShared<FJsonObject>();
        Item->SetStringField(TEXT("kind"),TEXT("rendered_ui_click"));Item->SetStringField(TEXT("id"),Id.ToString());
        Item->SetNumberField(TEXT("a"),A);Item->SetNumberField(TEXT("b"),B);Item->SetNumberField(TEXT("page"),int(P.Page));
        Item->SetNumberField(TEXT("x"),LogicalX);Item->SetNumberField(TEXT("y"),LogicalY);Item->SetNumberField(TEXT("seconds"),P.T);
        Interactions.Add(MakeShared<FJsonValueObject>(Item));
        if(!UI.Click()){Failure=TEXT("AHarborHUD::Click rejected a rendered control");return false;}
        return true;
    }
    bool ClickDisabled(AIslandCaptain& P,AHarborHUD& UI,double LogicalX,double LogicalY,const FString& Name)
    {
        const FTideHit* Front=nullptr;
        for(int Index=UI.Hits.Num()-1;Index>=0;Index--)if(UI.Hits[Index].Inside(LogicalX,LogicalY)){Front=&UI.Hits[Index];break;}
        if(!Require(P,Name+TEXT(" is visibly disabled"),Front&&Front->Id.IsNone()))return false;
        Before=P.Game.S;const EPage OldPage=P.Page;
        P.Cursor=FVector2D(LogicalX*UI.Sc,LogicalY*UI.Sc);P.MouseOK=true;UI.Mx=LogicalX;UI.My=LogicalY;
        auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("kind"),TEXT("disabled_ui_click"));Item->SetStringField(TEXT("name"),Name);
        Item->SetNumberField(TEXT("x"),LogicalX);Item->SetNumberField(TEXT("y"),LogicalY);Interactions.Add(MakeShared<FJsonValueObject>(Item));
        if(!UI.Click()){Failure=Name+TEXT(" did not consume the disabled click");return false;}
        bool Same=P.Page==OldPage&&P.Game.S.Wallet==Before.Wallet&&P.Game.S.Debt==Before.Debt&&P.Game.S.Pack==Before.Pack&&P.Game.S.Minute==Before.Minute;
        for(int Index=0;Index<P.Game.S.Lands.Num();Index++)Same&=P.Game.S.Lands[Index].Stocks==Before.Lands[Index].Stocks;
        return Require(P,Name+TEXT(" preserves page and economy"),Same);
    }
    void ClickStep(const FString& Name,EPage From,FName Id,int A,int B,EPage To,FHarborQAAction Check=FHarborQAAction(),double Timeout=7.)
    {
        Add(Name,[From,Id,A,B](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=From){C.Waiting=FString::Printf(TEXT("expected page %d before click, got %d"),int(From),int(P.Page));return false;}
            return C.Click(P,UI,Id,A,B);
        },[To,Check=MoveTemp(Check)](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=To){C.Waiting=FString::Printf(TEXT("expected page %d after click, got %d"),int(To),int(P.Page));return false;}
            return Check?Check(P,UI,C):true;
        },Timeout);
    }
    bool Audit(AIslandCaptain& P,AHarborHUD& UI)
    {
        static const TSet<FName> Commands={
            TEXT("Page"),TEXT("Back"),TEXT("Start"),TEXT("Tab"),TEXT("Scroll"),TEXT("Select"),TEXT("Difficulty"),TEXT("Heritage"),TEXT("Outfit"),TEXT("Coat"),TEXT("Pref"),TEXT("Confirm"),TEXT("Yes"),TEXT("Load"),TEXT("SaveAs"),TEXT("Read"),
            TEXT("SeedNext"),TEXT("Seed"),TEXT("Speed"),TEXT("Snap"),TEXT("Blueprint"),TEXT("BuildMenu"),TEXT("Plan"),TEXT("Zone"),TEXT("Remove"),TEXT("Rotate"),TEXT("Style"),TEXT("Inspect"),TEXT("Resident"),TEXT("GoTo"),TEXT("Upgrade"),TEXT("Toggle"),TEXT("SellBuilding"),TEXT("Jobs"),TEXT("Priority"),TEXT("Crop"),TEXT("Look"),TEXT("Chat"),TEXT("Gift"),TEXT("Story"),TEXT("FishNow"),TEXT("Quantity"),TEXT("Buy"),TEXT("Sell"),TEXT("SellDepot"),TEXT("Store"),TEXT("Withdraw"),TEXT("Eat"),TEXT("Make"),TEXT("Equip"),TEXT("Submit"),TEXT("Bank"),TEXT("Tax"),TEXT("Wage"),TEXT("Policy"),TEXT("TourCap"),TEXT("Reserve"),TEXT("Surplus"),TEXT("Dest"),TEXT("Travel"),TEXT("Dispatch"),TEXT("AutoShip"),TEXT("Chapter"),TEXT("Commission"),TEXT("Respond"),TEXT("Promotion")};
        FString BadHit,Unknown;
        for(const auto& Hit:UI.Hits)if(!Hit.Id.IsNone())
        {
            if(!FMath::IsFinite(Hit.X)||!FMath::IsFinite(Hit.Y)||!FMath::IsFinite(Hit.W)||!FMath::IsFinite(Hit.H)||Hit.W<=0||Hit.H<=0||Hit.X<-.6||Hit.Y<-.6||Hit.X+Hit.W>UI.W+.6||Hit.Y+Hit.H>UI.H+.6)
                BadHit=FString::Printf(TEXT("%s(%d,%d) bounds %.1f,%.1f %.1fx%.1f, viewport %.1fx%.1f"),*Hit.Id.ToString(),Hit.A,Hit.B,Hit.X,Hit.Y,Hit.W,Hit.H,UI.W,UI.H);
            if(!Commands.Contains(Hit.Id))Unknown=Hit.Id.ToString();
        }
        const FString Prefix=FString::Printf(TEXT("%03d %s"),P.DemoStep+1,*Steps[P.DemoStep].Name);
        if(!Require(P,Prefix+TEXT(" / valid simulation"),Tide::FSim::Valid(P.Game.S)))return false;
        if(!Require(P,Prefix+TEXT(" / active controls are on screen"),BadHit.IsEmpty(),BadHit))return false;
        if(!Require(P,Prefix+TEXT(" / commands handled"),Unknown.IsEmpty()&&!Log.UnknownCommand,Unknown))return false;
        FString Glyphs;for(int Code:UI.Missing)Glyphs+=FString::Printf(TEXT("U+%04X "),Code);
        return Require(P,Prefix+TEXT(" / glyph coverage"),UI.Missing.IsEmpty(),Glyphs);
    }
    void Finish(AIslandCaptain& P,bool Success)
    {
        if(Finished)return;Finished=true;
        if(LogAttached&&GLog){GLog->RemoveOutputDevice(&Log);LogAttached=false;}
        if(!Success&&Failed==0)Require(P,TEXT("Integration failure"),false,Failure);
        auto Report=MakeShared<FJsonObject>();
        Report->SetStringField(TEXT("status"),Success?TEXT("passed"):TEXT("failed"));
        Report->SetStringField(TEXT("failure"),Failure);Report->SetNumberField(TEXT("passed_assertions"),Passed);Report->SetNumberField(TEXT("failed_assertions"),Failed);
        Report->SetNumberField(TEXT("completed_steps"),P.DemoStep);Report->SetNumberField(TEXT("planned_steps"),Steps.Num());
        Report->SetNumberField(TEXT("wall_seconds"),FPlatformTime::Seconds()-Started);Report->SetNumberField(TEXT("page"),int(P.Page));
        if(auto* Controller=P.GetWorld()?P.GetWorld()->GetFirstPlayerController():nullptr)if(const auto* UI=Cast<AHarborHUD>(Controller->GetHUD()))
        {
            Report->SetNumberField(TEXT("logical_width"),UI->W);Report->SetNumberField(TEXT("logical_height"),UI->H);Report->SetNumberField(TEXT("hud_scale"),UI->Sc);
            Report->SetNumberField(TEXT("pixel_width"),UI->W*UI->Sc);Report->SetNumberField(TEXT("pixel_height"),UI->H*UI->Sc);
        }
        Report->SetStringField(TEXT("save_slot"),P.SlotName(0));
        Report->SetBoolField(TEXT("economy_fixtures_used"),false);Report->SetBoolField(TEXT("position_fixtures_used"),false);
        Report->SetArrayField(TEXT("fixtures"),Fixtures);Report->SetArrayField(TEXT("assertions"),Assertions);Report->SetArrayField(TEXT("interactions"),Interactions);
        FString Json;auto Writer=TJsonWriterFactory<>::Create(&Json);FJsonSerializer::Serialize(Report,Writer);
        const FString Directory=FPaths::ProjectSavedDir()/TEXT("QA");IFileManager::Get().MakeDirectory(*Directory,true);
        const FString File=Directory/TEXT("Playtest.json");
        if(!FFileHelper::SaveStringToFile(Json,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {
            Success=false;UE_LOG(LogTideIsland,Error,TEXT("Playtest could not write %s"),*File);
        }
        if(Success)
        {
            UE_LOG(LogTideIsland,Display,TEXT("PLAYTEST PASSED: %d assertions, %d UI/world steps. %s"),Passed,P.DemoStep,*File);
        }
        else
        {
            UE_LOG(LogTideIsland,Error,TEXT("PLAYTEST FAILED at step %d: %s. %s"),P.DemoStep+1,*Failure,*File);
        }
        FPlatformMisc::RequestExitWithStatus(false,uint8(Success?0:1),TEXT("TideVerify rendered integration playtest"));
    }
    void BuildSteps()
    {
        auto Back=[&](const FString& Name,EPage From,EPage To=EPage::Play){ClickStep(Name,From,TEXT("Back"),0,0,To);};
        auto Page=[&](const FString& Name,EPage From,EPage To,int Tab=0){ClickStep(Name,From,TEXT("Page"),int(To),Tab,To);};
        Add(TEXT("QA-only title setup"),[](auto& P,auto&,auto& C)
        {
            for(int Index=0;Index<5;Index++)if(!P.SlotName(Index).StartsWith(TEXT("TideQA_"))){C.Failure=TEXT("Unsafe save slot mapping, refusing to run");return false;}
            C.NoteFixture(TEXT("UI-only setup clears IsPlaying and opens Title because -TideVerify initially starts a session. No economy, inventory, time, terrain, or position was edited."));
            P.IsPlaying=false;P.Show(EPage::Title);return true;
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("All save targets use TideQA_"),P.SlotName(0).StartsWith(TEXT("TideQA_")));});
        Page(TEXT("Title opens new game"),EPage::Title,EPage::NewGame);
        ClickStep(TEXT("Choose relaxed difficulty"),EPage::NewGame,TEXT("Difficulty"),0,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Difficulty choice applied"),P.Difficulty==0);});
        ClickStep(TEXT("Choose carpenter heritage"),EPage::NewGame,TEXT("Heritage"),2,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Heritage choice applied"),P.Heritage==2);});
        ClickStep(TEXT("Start from ferry button"),EPage::NewGame,TEXT("Start"),0,0,EPage::Play,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("New game running"),P.IsPlaying)&&C.Require(P,TEXT("Chosen difficulty and heritage reach simulation"),P.Game.S.Difficulty==0&&P.Game.S.Background==2)&&
                C.Require(P,TEXT("Starting money is earned configuration"),P.Game.S.Wallet==3800)&&C.Require(P,TEXT("Carpenter starting kit applied"),P.Game.S.Lot==1&&P.Game.S.Pack[Tide::Timber]==13);
        });
        const EPage Toolbar[]={EPage::Build,EPage::Shop,EPage::Stocks,EPage::Workshop,EPage::Citizens,EPage::Finance,EPage::Customs,EPage::Journal,EPage::Map};
        const TCHAR* Names[]={TEXT("Build"),TEXT("Market"),TEXT("Stocks"),TEXT("Workshop"),TEXT("Citizens"),TEXT("Finance"),TEXT("Customs"),TEXT("Journal"),TEXT("Map")};
        for(int Index=0;Index<UE_ARRAY_COUNT(Toolbar);Index++)
        {
            Page(FString(TEXT("Toolbar opens "))+Names[Index],EPage::Play,Toolbar[Index]);
            Back(FString(TEXT("Close "))+Names[Index],Toolbar[Index]);
        }
        struct FTabSuite {EPage Page;int Count;const TCHAR* Name;};
        const FTabSuite TabSuites[]={
            {EPage::Finance,3,TEXT("Finance")},{EPage::Journal,6,TEXT("Journal")},{EPage::Customs,3,TEXT("Customs")},
            {EPage::Workshop,2,TEXT("Workshop")},{EPage::Citizens,4,TEXT("Citizens")},{EPage::Map,2,TEXT("Map")},{EPage::Build,6,TEXT("Build")}};
        for(const auto& Suite:TabSuites)
        {
            Page(FString(TEXT("Open tab suite "))+Suite.Name,EPage::Play,Suite.Page);
            for(int TabIndex=0;TabIndex<Suite.Count;TabIndex++)
            {
                ClickStep(FString::Printf(TEXT("%s rendered tab %d"),Suite.Name,TabIndex),Suite.Page,TEXT("Tab"),TabIndex,0,Suite.Page,
                    [TabIndex](auto& P,auto&,auto& C){return C.Require(P,TEXT("Rendered tab updates active section"),P.Tab==TabIndex);});
            }
            Back(FString(TEXT("Exit tab suite "))+Suite.Name,Suite.Page);
        }
        Page(TEXT("Open pause for help tab suite"),EPage::Play,EPage::Pause);
        Page(TEXT("Open all help chapters"),EPage::Pause,EPage::Help);
        for(int TabIndex=0;TabIndex<4;TabIndex++)ClickStep(FString::Printf(TEXT("Help rendered tab %d"),TabIndex),EPage::Help,TEXT("Tab"),TabIndex,0,EPage::Help);
        Back(TEXT("Help tab suite restores pause parent"),EPage::Help,EPage::Pause);Back(TEXT("Resume after help tab suite"),EPage::Pause);
        Page(TEXT("Open island policy round trip"),EPage::Play,EPage::Finance);
        ClickStep(TEXT("Open policy controls"),EPage::Finance,TEXT("Tab"),1,0,EPage::Finance);
        ClickStep(TEXT("Raise land tax by one"),EPage::Finance,TEXT("Tax"),0,1,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Tax increase uses live field"),P.Game.Here().LandTax==C.Before.Lands[C.Before.Local].LandTax+1);});
        ClickStep(TEXT("Restore land tax"),EPage::Finance,TEXT("Tax"),0,-1,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Tax decrease reverses previous step"),P.Game.Here().LandTax==C.Before.Lands[C.Before.Local].LandTax-1);});
        ClickStep(TEXT("Raise wage by one"),EPage::Finance,TEXT("Wage"),0,1,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Wage increase updates hiring policy"),P.Game.Here().Salary==C.Before.Lands[C.Before.Local].Salary+1);});
        ClickStep(TEXT("Restore wage"),EPage::Finance,TEXT("Wage"),0,-1,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Wage decrease reverses previous step"),P.Game.Here().Salary==C.Before.Lands[C.Before.Local].Salary-1);});
        Add(TEXT("Select trade policy"),[](auto& P,auto& UI,auto& C){C.PolicyBefore=P.Game.Here().Policy;return P.Page==EPage::Finance&&C.Click(P,UI,TEXT("Policy"),Tide::Trade,0);},
            [](auto& P,auto&,auto& C){return C.Require(P,TEXT("Trade policy is live without immediate treasury edits"),P.Game.Here().Policy==Tide::Trade&&P.Game.S.Wallet==C.Before.Wallet);});
        Add(TEXT("Restore original island policy"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Finance&&C.Click(P,UI,TEXT("Policy"),C.PolicyBefore,0);},
            [](auto& P,auto&,auto& C){return C.Require(P,TEXT("Policy selection is reversible"),P.Game.Here().Policy==C.PolicyBefore);});
        ClickStep(TEXT("Raise visitor capacity by five"),EPage::Finance,TEXT("TourCap"),0,5,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Visitor cap increases through policy control"),P.Game.Here().VisitorLimit==C.Before.Lands[C.Before.Local].VisitorLimit+5);});
        ClickStep(TEXT("Restore visitor capacity"),EPage::Finance,TEXT("TourCap"),0,-5,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Visitor cap returns to its original value"),P.Game.Here().VisitorLimit==C.Before.Lands[C.Before.Local].VisitorLimit-5);});
        Add(TEXT("Disabled repayment is a safe no-op"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Finance)return false;
            if(!C.Require(P,TEXT("No debt before disabled repayment test"),P.Game.S.Debt==0))return false;
            const double Left=(UI.W-1134)*.5,Top=(UI.H-694)*.5;
            return C.ClickDisabled(P,UI,Left+794,Top+464.5,TEXT("Repayment without debt"));
        },[](auto&,auto&,auto&){return true;});
        Back(TEXT("Close restored policy controls"),EPage::Finance);
        Page(TEXT("Open port for disabled freight checks"),EPage::Play,EPage::Customs);
        Page(TEXT("Open freight setup from port"),EPage::Customs,EPage::Freight);
        ClickStep(TEXT("Choose grain for safety stock"),EPage::Freight,TEXT("Select"),Tide::Grain,0,EPage::Freight);
        Add(TEXT("Increase safe reserve by one"),[](auto& P,auto& UI,auto& C){C.ReserveBefore=P.Game.Here().Reserve[Tide::Grain];return P.Page==EPage::Freight&&C.Click(P,UI,TEXT("Reserve"),Tide::Grain,1);},
            [](auto& P,auto&,auto& C){return C.Require(P,TEXT("Reserve changes without moving real stock"),P.Game.Here().Reserve[Tide::Grain]==C.ReserveBefore+1&&P.Game.Here().Stocks==C.Before.Lands[C.Before.Local].Stocks);});
        ClickStep(TEXT("Restore safe reserve"),EPage::Freight,TEXT("Reserve"),Tide::Grain,-1,EPage::Freight,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Reserve returns to original value"),P.Game.Here().Reserve[Tide::Grain]==C.ReserveBefore);});
        Add(TEXT("Disabled dispatch safely preserves cargo and funds"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Freight)return false;
            bool DispatchActive=false;for(const auto& Hit:UI.Hits)DispatchActive|=Hit.Id==TEXT("Dispatch");
            if(!C.Require(P,TEXT("Unopened ports do not expose dispatch action"),!DispatchActive&&P.Game.S.Cargo.IsEmpty()))return false;
            return C.ClickDisabled(P,UI,(UI.W-1260)*.5+994,(UI.H-708)*.5+569.5,TEXT("Dispatch to unopened port"));
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Disabled dispatch creates no cargo"),P.Game.S.Cargo.IsEmpty());});
        Back(TEXT("Close freight setup"),EPage::Freight);
        Page(TEXT("Open market for transactions"),EPage::Play,EPage::Shop);
        ClickStep(TEXT("Select grain in rendered market"),EPage::Shop,TEXT("Select"),Tide::Grain,0,EPage::Shop);
        ClickStep(TEXT("Market quantity is five"),EPage::Shop,TEXT("Quantity"),5,0,EPage::Shop,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Actual market Qty is five"),P.Qty==5);});
        ClickStep(TEXT("Buy exactly five grain"),EPage::Shop,TEXT("Buy"),Tide::Grain,5,EPage::Shop,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Buy uses actual quantity"),P.Game.S.Pack[Tide::Grain]==C.Before.Pack[Tide::Grain]+5)&&
                C.Require(P,TEXT("Buy charges quoted total"),P.Game.S.Wallet==C.Before.Wallet-P.Game.Ask(Tide::Grain)*5);
        });
        ClickStep(TEXT("Market quantity returns to one"),EPage::Shop,TEXT("Quantity"),1,0,EPage::Shop);
        ClickStep(TEXT("Sell exactly one grain"),EPage::Shop,TEXT("Sell"),Tide::Grain,1,EPage::Shop,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Sell takes one carried grain"),P.Game.S.Pack[Tide::Grain]==C.Before.Pack[Tide::Grain]-1)&&
                C.Require(P,TEXT("Sell credits market price"),P.Game.S.Wallet==C.Before.Wallet+P.Game.Price(Tide::Grain));
        });
        Page(TEXT("Market footer opens stocks"),EPage::Shop,EPage::Stocks);
        ClickStep(TEXT("Select carried grain"),EPage::Stocks,TEXT("Select"),Tide::Grain,0,EPage::Stocks);
        ClickStep(TEXT("Deposit one grain"),EPage::Stocks,TEXT("Store"),Tide::Grain,1,EPage::Stocks,[](auto& P,auto&,auto& C)
        {
            const int Local=P.Game.S.Local;
            return C.Require(P,TEXT("Deposit conserves grain"),P.Game.S.Pack[Tide::Grain]==C.Before.Pack[Tide::Grain]-1&&P.Game.Here().Stocks[Tide::Grain]==C.Before.Lands[Local].Stocks[Tide::Grain]+1);
        });
        ClickStep(TEXT("Withdraw one grain"),EPage::Stocks,TEXT("Withdraw"),Tide::Grain,1,EPage::Stocks,[](auto& P,auto&,auto& C)
        {
            const int Local=P.Game.S.Local;
            return C.Require(P,TEXT("Withdrawal conserves grain"),P.Game.S.Pack[Tide::Grain]==C.Before.Pack[Tide::Grain]+1&&P.Game.Here().Stocks[Tide::Grain]==C.Before.Lands[Local].Stocks[Tide::Grain]-1);
        });
        Page(TEXT("Stocks footer opens workshop"),EPage::Stocks,EPage::Workshop);
        ClickStep(TEXT("Browse second recipe page"),EPage::Workshop,TEXT("Scroll"),1,0,EPage::Workshop);
        ClickStep(TEXT("Select portable flour recipe"),EPage::Workshop,TEXT("Select"),13,0,EPage::Workshop);
        ClickStep(TEXT("Cook flour using raw backpack grain"),EPage::Workshop,TEXT("Make"),13,0,EPage::Workshop,[](auto& P,auto&,auto& C)
        {
            const auto& S=P.Game.S;
            return C.Require(P,TEXT("Manual recipe consumes raw backpack ingredients"),S.Pack[Tide::Grain]==C.Before.Pack[Tide::Grain]-2)&&
                C.Require(P,TEXT("Manual recipe yields backpack flour"),S.Pack[Tide::Flour]==C.Before.Pack[Tide::Flour]+1)&&
                C.Require(P,TEXT("Manual recipe leaves island grain alone"),P.Game.Here().Stocks[Tide::Grain]==C.Before.Lands[S.Local].Stocks[Tide::Grain])&&
                C.Require(P,TEXT("Manual recipe advances exactly twenty minutes"),S.Minute==C.Before.Minute+20)&&
                C.Require(P,TEXT("Manual recipe spends actual energy"),S.Energy<C.Before.Energy);
        });
        Back(TEXT("Close workshop after cooking"),EPage::Workshop);
        Page(TEXT("Open stocks to eat"),EPage::Play,EPage::Stocks);
        ClickStep(TEXT("Open food category"),EPage::Stocks,TEXT("Tab"),3,0,EPage::Stocks);
        ClickStep(TEXT("Select bread from food category"),EPage::Stocks,TEXT("Select"),Tide::Bread,0,EPage::Stocks);
        ClickStep(TEXT("Eat carried bread"),EPage::Stocks,TEXT("Eat"),Tide::Bread,0,EPage::Stocks,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Eating consumes one carried food"),P.Game.S.Pack[Tide::Bread]==C.Before.Pack[Tide::Bread]-1)&&
                C.Require(P,TEXT("Eating restores real energy"),P.Game.S.Energy>C.Before.Energy&&P.Game.S.Energy<=P.Game.S.Vigour());
        });
        Back(TEXT("Close food inventory"),EPage::Stocks);
        Page(TEXT("Open construction catalog"),EPage::Play,EPage::Build);
        ClickStep(TEXT("Select road blueprint"),EPage::Build,TEXT("Blueprint"),Tide::Road,0,EPage::Build);
        ClickStep(TEXT("Enter road planning"),EPage::Build,TEXT("Plan"),Tide::Road,0,EPage::Plan,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Blueprint reaches planning tool"),P.Plan==Tide::Road&&P.Planning());});
        Add(TEXT("Paint a legitimately quoted empty road tile"),[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::Plan)return false;
            bool Found=false;int Best=INT_MAX;
            for(int X=-8;X<=8;X++)for(int Y=-8;Y<=8;Y++)
            {
                const FIntPoint Cell(X,Y);const auto Quote=P.Game.Quote(Tide::Road,Cell);
                if(!Quote.Valid()||Quote.Link!=1)continue;
                const int Distance=Tide::Range(Cell,Tide::Cell(P.Game.S.Player));
                if(Distance<Best){Best=Distance;C.BuildCell=Cell;C.BuildQuote=Quote;Found=true;}
            }
            if(!Found){C.Failure=TEXT("No legal empty road tile adjacent to the live road network");return false;}
            C.Before=P.Game.S;P.Point=Tide::Pt(C.BuildCell);P.LastPaint=FIntPoint(-99,-99);P.MouseOK=true;P.Paint();
            auto Action=MakeShared<FJsonObject>();Action->SetStringField(TEXT("kind"),TEXT("world_paint"));
            Action->SetNumberField(TEXT("x"),C.BuildCell.X);Action->SetNumberField(TEXT("y"),C.BuildCell.Y);
            Action->SetNumberField(TEXT("quoted_price"),C.BuildQuote.Price);Action->SetNumberField(TEXT("quoted_hours"),C.BuildQuote.Hours);
            C.Interactions.Add(MakeShared<FJsonValueObject>(Action));
            if(const auto* Place=P.Game.Here().At(C.BuildCell))C.BuiltId=Place->Id;
            return true;
        },[](auto& P,auto&,auto& C)
        {
            const auto* Place=P.Game.Here().ById(C.BuiltId);
            return C.Require(P,TEXT("Paint creates the selected road"),Place&&Place->Kind==Tide::Road)&&
                C.Require(P,TEXT("Construction pays its live quote"),P.Game.S.Wallet==C.Before.Wallet-C.BuildQuote.Price)&&
                C.Require(P,TEXT("Construction consumes quoted real materials"),P.Game.S.Pack[Tide::Timber]==C.Before.Pack[Tide::Timber]-C.BuildQuote.Wood&&P.Game.S.Pack[Tide::Rock]==C.Before.Pack[Tide::Rock]-C.BuildQuote.Stone)&&
                C.Require(P,TEXT("New road begins with actual construction hours"),Place&&Place->Hours==C.BuildQuote.Hours);
        });
        Page(TEXT("Finish planning through rendered button"),EPage::Plan,EPage::Play);
        Add(TEXT("Let the real construction crew work one hour"),[](auto& P,auto&,auto& C)
        {
            C.Before=P.Game.S;P.Advance(60);
            auto Action=MakeShared<FJsonObject>();Action->SetStringField(TEXT("kind"),TEXT("simulation_hour_action"));Action->SetNumberField(TEXT("minutes"),60);
            C.Interactions.Add(MakeShared<FJsonValueObject>(Action));return true;
        },[](auto& P,auto&,auto& C)
        {
            const auto* Place=P.Game.Here().ById(C.BuiltId);
            return C.Require(P,TEXT("Crew completes the road"),Place&&Place->Ready())&&C.Require(P,TEXT("Road completion updates progress"),P.Game.S.TotalRoad==C.Before.TotalRoad+1);
        });
        Page(TEXT("Find a ripe plot on the rendered atlas"),EPage::Play,EPage::Map);
        Add(TEXT("Inspect actual ripe field on atlas"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Map)return false;
            int Best=INT_MAX;
            for(const auto& Place:P.Game.Here().Places)if(Place.Kind==Tide::Field&&Place.Ripe())
            {
                const int Distance=Tide::Range(Place.Cell,Tide::Cell(P.Game.S.Player));if(Distance<Best){Best=Distance;C.FieldId=Place.Id;}
            }
            if(!C.FieldId){C.Failure=TEXT("Starting island has no ripe field to harvest");return false;}
            return C.Click(P,UI,TEXT("Inspect"),C.FieldId,0);
        },[](auto& P,auto&,auto& C){return P.Page==EPage::Project&&C.Require(P,TEXT("Atlas facility selection opens the right project"),P.Focus==C.FieldId);});
        Add(TEXT("Walk to the real field and harvest"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Project&&C.Click(P,UI,TEXT("GoTo"),C.FieldId,0);},[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::Play||P.Game.S.TotalHarvest<=C.Before.TotalHarvest)return false;
            return C.Require(P,TEXT("Field interaction produces actual harvested crops"),P.Game.S.TotalHarvest>C.Before.TotalHarvest)&&
                C.Require(P,TEXT("Harvest follows actual navigation"),FVector2D::Distance(P.Game.S.Player,C.Before.Player)>.1);
        },25.);
        Page(TEXT("Open inventory to prepare a genuine personal-story delivery"),EPage::Play,EPage::Stocks);
        ClickStep(TEXT("Browse warehouse for the story ingredient"),EPage::Stocks,TEXT("Tab"),1,0,EPage::Stocks);
        Add(TEXT("Select the pioneer story ingredient from actual warehouse"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Stocks)return false;
            if(P.Game.Here().People.IsEmpty()){C.Failure=TEXT("No pioneer available for story preparation");return false;}
            const auto& Person=P.Game.Here().People[0];const auto* Definition=Tide::PersonalStoryFor(Person);
            if(!Definition){C.Failure=TEXT("First resident has no uncompleted personal story");return false;}
            C.StoryPrepItem=Definition->Item;C.StoryPrepQuantity=FMath::Max(0,Definition->Quantity-P.Game.S.Pack[Definition->Item]);
            if(P.Game.Here().Stocks[C.StoryPrepItem]<C.StoryPrepQuantity){C.Failure=TEXT("Starting warehouse does not contain the genuine story ingredient");return false;}
            FVector2D Pixel;
            if(!UI.Find(TEXT("Select"),C.StoryPrepItem,Pixel))
            {
                const int Direction=C.StoryPrepItem/15>P.Scroll?1:-1;
                if(C.Click(P,UI,TEXT("Scroll"),Direction,0))P.Deadline=P.T+.23;
                return false;
            }
            return C.Click(P,UI,TEXT("Select"),C.StoryPrepItem,0);
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Inventory selection matches the real next story"),P.Pick==C.StoryPrepItem);});
        Add(TEXT("Set exact missing story ingredient quantity"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Stocks)return false;
            const int Target=FMath::Max(1,C.StoryPrepQuantity);
            if(P.Qty==Target)return true;
            if(C.Click(P,UI,TEXT("Quantity"),0,P.Qty<Target?1:-1))P.Deadline=P.T+.23;
            return false;
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Story preparation quantity uses actual shortage"),P.Qty==FMath::Max(1,C.StoryPrepQuantity));});
        Add(TEXT("Withdraw story ingredient through the real inventory button"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Stocks)return false;
            if(!C.StoryPrepQuantity){C.Before=P.Game.S;return true;}
            return C.Click(P,UI,TEXT("Withdraw"),C.StoryPrepItem,C.StoryPrepQuantity);
        },[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Story preparation takes only actual warehouse stock"),P.Game.S.Pack[C.StoryPrepItem]==C.Before.Pack[C.StoryPrepItem]+C.StoryPrepQuantity&&
                P.Game.Here().Stocks[C.StoryPrepItem]==C.Before.Lands[C.Before.Local].Stocks[C.StoryPrepItem]-C.StoryPrepQuantity)&&
                C.Require(P,TEXT("Story ingredient transfer does not create cash"),P.Game.S.Wallet==C.Before.Wallet);
        });
        Back(TEXT("Close inventory with story ingredient carried"),EPage::Stocks);
        Page(TEXT("Open resident directory for a real conversation"),EPage::Play,EPage::Citizens);
        Add(TEXT("Open first resident profile"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=EPage::Citizens)return false;
            if(P.Game.Here().People.IsEmpty()){C.Failure=TEXT("No resident available");return false;}
            C.ResidentId=P.Game.Here().People[0].Id;return C.Click(P,UI,TEXT("Resident"),C.ResidentId,0);
        },[](auto& P,auto&,auto& C){return P.Page==EPage::Person&&C.Require(P,TEXT("Resident profile retains live identity"),P.Focus==C.ResidentId);});
        Add(TEXT("Walk to actual resident and open chat"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Person&&C.Click(P,UI,TEXT("GoTo"),C.ResidentId,1);},[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::Chat)return false;
            const auto* Person=P.Game.Here().Person(C.ResidentId);
            return C.Require(P,TEXT("Walking to resident opens chat"),Person&&P.Focus==Person->Id)&&
                C.Require(P,TEXT("Chat obeys proximity"),Person&&FVector2D::Distance(Person->Position,P.Game.S.Player)<=1.9)&&
                C.Require(P,TEXT("First daily chat records progress"),Person&&Person->TalkDay==P.Game.S.Day&&P.Game.S.TotalTalk==C.Before.TotalTalk+1);
        },30.);
        Add(TEXT("Give the carried heart-wish gift"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Chat&&C.Click(P,UI,TEXT("Gift"),C.ResidentId,0);},[](auto& P,auto&,auto& C)
        {
            const auto* Person=P.Game.Here().Person(C.ResidentId);const auto* Previous=C.Before.Lands[C.Before.Local].Person(C.ResidentId);
            return C.Require(P,TEXT("Gift consumes a real backpack item"),Person&&Previous&&P.Game.S.Pack[Person->Wish]==C.Before.Pack[Person->Wish]-1)&&
                C.Require(P,TEXT("Gift updates daily record and affinity"),Person&&Previous&&Person->GiftDay==P.Game.S.Day&&Person->Affinity==FMath::Min(100,Previous->Affinity+18));
        });
        ClickStep(TEXT("Open personal-story panel from real chat"),EPage::Chat,TEXT("Tab"),1,0,EPage::Chat,[](auto& P,auto&,auto& C)
        {
            const auto* Person=P.Game.Here().Person(C.ResidentId);const auto* Definition=Person?Tide::PersonalStoryFor(*Person):nullptr;
            return C.Require(P,TEXT("Story panel opens without leaving conversation"),P.Tab==1)&&
                C.Require(P,TEXT("Earned conversation and gift unlock a real personal story"),Person&&Definition&&Person->Affinity>=Definition->Affinity&&Person->ActiveStoryId==Definition->Id)&&
                C.Require(P,TEXT("Story is deliverable from genuine carried items and proximity"),P.Game.CanCompletePersonalStory(C.ResidentId));
        });
        Add(TEXT("Hand-deliver personal-story request through rendered control"),[](auto& P,auto& UI,auto& C)
        {
            return P.Page==EPage::Chat&&P.Tab==1&&C.Click(P,UI,TEXT("Story"),C.ResidentId,0);
        },[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::StoryReward){C.Waiting=TEXT("Successful story handover must open its readable conclusion and reward receipt");return false;}
            const auto* Person=P.Game.Here().Person(C.ResidentId);const auto* Previous=C.Before.Lands[C.Before.Local].Person(C.ResidentId);
            const auto* Definition=Previous?Tide::PersonalStoryFor(*Previous):nullptr;
            if(!Person||!Previous||!Definition)return C.Require(P,TEXT("Story delivery retains pioneer and definition"),false);
            const auto* Next=Tide::PersonalStoryFor(*Person);
            const int ItemAdjustment=Definition->RewardItem==Definition->Item?Definition->RewardQuantity:0;
            const bool RewardCorrect=Definition->RewardItem<0||P.Game.S.Pack[Definition->RewardItem]==C.Before.Pack[Definition->RewardItem]+Definition->RewardQuantity-(Definition->RewardItem==Definition->Item?Definition->Quantity:0);
            return C.Require(P,TEXT("Personal story removes exact requested backpack goods"),P.Game.S.Pack[Definition->Item]==C.Before.Pack[Definition->Item]-Definition->Quantity+ItemAdjustment)&&
                C.Require(P,TEXT("Personal story grants the definition reward item"),RewardCorrect)&&
                C.Require(P,TEXT("Personal story grants only the definition cash reward"),P.Game.S.Wallet==C.Before.Wallet+Definition->Cash)&&
                C.Require(P,TEXT("Personal story advances exactly one stage"),Person->StoryStage==Previous->StoryStage+1)&&
                C.Require(P,TEXT("Next story remains affinity-locked after the first delivery"),Next&&Person->Affinity<Next->Affinity&&Person->ActiveStoryId==0)&&
                C.Require(P,TEXT("Story delivery keeps daily gift and talk records independent"),Person->GiftDay==Previous->GiftDay&&Person->TalkDay==Previous->TalkDay)&&
                C.Require(P,TEXT("Hand delivery remains a nearby in-person action"),FVector2D::Distance(Person->Position,P.Game.S.Player)<=1.9);
        });
        ClickStep(TEXT("Close readable story conclusion through its receipt button"),EPage::StoryReward,TEXT("Back"),0,0,EPage::Chat,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Story receipt restores the same conversation and story panel"),P.Focus==C.ResidentId&&P.Tab==1)&&
                C.Require(P,TEXT("Story receipt suppresses a duplicate multiline toast"),P.Hint<=0);
        });
        ClickStep(TEXT("Return from story panel to everyday chat"),EPage::Chat,TEXT("Tab"),0,0,EPage::Chat,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Daily chat is restored after story delivery"),P.Tab==0);});
        Back(TEXT("Leave conversation through rendered farewell"),EPage::Chat);
        Page(TEXT("Open chapter journal after harvest and chat"),EPage::Play,EPage::Journal);
        ClickStep(TEXT("Claim genuinely completed first chapter"),EPage::Journal,TEXT("Chapter"),0,0,EPage::Journal,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Chapter advances only after actual objectives"),C.Before.TotalHarvest>0&&C.Before.TotalTalk>0&&P.Game.S.Chapter==C.Before.Chapter+1)&&
                C.Require(P,TEXT("Chapter credits advertised construction grant"),P.Game.S.Wallet==C.Before.Wallet+Tide::Chapters[C.Before.Chapter].Reward);
        });
        Back(TEXT("Close claimed chapter"),EPage::Journal);
        Page(TEXT("Open finance for actual bank transactions"),EPage::Play,EPage::Finance);
        ClickStep(TEXT("Open credit tab"),EPage::Finance,TEXT("Tab"),1,0,EPage::Finance);
        ClickStep(TEXT("Borrow actual working capital"),EPage::Finance,TEXT("Bank"),0,0,EPage::Finance,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Borrowed funds create matching debt"),P.Game.S.Wallet-C.Before.Wallet==600&&P.Game.S.Debt-C.Before.Debt==600);
        });
        ClickStep(TEXT("Repay actual principal"),EPage::Finance,TEXT("Bank"),1,0,EPage::Finance,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Repayment removes matching money and debt"),C.Before.Wallet-P.Game.S.Wallet==600&&C.Before.Debt-P.Game.S.Debt==600);
        });
        Back(TEXT("Close bank"),EPage::Finance);
        Page(TEXT("Open pause menu from toolbar gear"),EPage::Play,EPage::Pause);
        Page(TEXT("Open settings from pause menu"),EPage::Pause,EPage::Settings);
        Add(TEXT("Escape from settings restores pause parent"),[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::Settings)return false;C.Before=P.Game.S;P.Back();
            auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("kind"),TEXT("keyboard_escape_handler"));C.Interactions.Add(MakeShared<FJsonValueObject>(Item));return true;
        },[](auto& P,auto&,auto& C){return P.Page==EPage::Pause&&C.Require(P,TEXT("Settings Escape honors pause parent"),P.Parent==EPage::Pause);});
        Page(TEXT("Open help from pause menu"),EPage::Pause,EPage::Help);
        Back(TEXT("Close help restores pause parent"),EPage::Help,EPage::Pause);
        Page(TEXT("Open QA save slots"),EPage::Pause,EPage::Saves);
        Add(TEXT("Save to isolated QA slot zero"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Saves&&C.Click(P,UI,TEXT("SaveAs"),0,0);},[](auto& P,auto&,auto&){return P.Page==EPage::Saves||(P.Page==EPage::Confirm&&P.Confirm==1);});
        Add(TEXT("Complete QA overwrite confirmation if needed"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page==EPage::Confirm&&P.Confirm==1)return C.Click(P,UI,TEXT("Yes"),0,0);
            if(P.Page==EPage::Saves)return true;
            return false;
        },[](auto& P,auto&,auto& C)
        {
            if(P.Page!=EPage::Saves)return false;
            C.Saved=P.Game.S;
            return C.Require(P,TEXT("QA save exists under isolated name"),P.SlotName(0).StartsWith(TEXT("TideQA_"))&&UGameplayStatics::DoesSaveGameExist(P.SlotName(0),0))&&
                C.Require(P,TEXT("Saved slot exposes a readable summary"),P.SaveLabels.IsValidIndex(0)&&!P.SaveLabels[0].IsEmpty());
        });
        Back(TEXT("Close save menu to pause"),EPage::Saves,EPage::Pause);
        Back(TEXT("Resume through pause button"),EPage::Pause);
        Page(TEXT("Open finance to change saved state legitimately"),EPage::Play,EPage::Finance);
        ClickStep(TEXT("Open credit after save"),EPage::Finance,TEXT("Tab"),1,0,EPage::Finance);
        ClickStep(TEXT("Borrow after save to prove restoration"),EPage::Finance,TEXT("Bank"),0,0,EPage::Finance,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Live state differs from saved wallet"),P.Game.S.Wallet==C.Saved.Wallet+600&&P.Game.S.Debt==C.Saved.Debt+600);});
        Back(TEXT("Close finance before load"),EPage::Finance);
        Page(TEXT("Pause before loading"),EPage::Play,EPage::Pause);
        Page(TEXT("Open saved QA game for loading"),EPage::Pause,EPage::Saves);
        ClickStep(TEXT("Read QA slot requests confirmation"),EPage::Saves,TEXT("Read"),0,0,EPage::Confirm,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Load confirmation targets QA slot zero"),P.Confirm==2&&P.Choice==0&&P.SlotName(P.Choice).StartsWith(TEXT("TideQA_")));});
        ClickStep(TEXT("Confirm isolated QA load"),EPage::Confirm,TEXT("Yes"),0,0,EPage::Play,[](auto& P,auto&,auto& C)
        {
            const auto& S=P.Game.S;
            return C.Require(P,TEXT("Load restores saved funds and debt"),S.Wallet==C.Saved.Wallet&&S.Debt==C.Saved.Debt)&&
                C.Require(P,TEXT("Load restores clock and chapter"),S.Day==C.Saved.Day&&S.Minute==C.Saved.Minute&&S.Chapter==C.Saved.Chapter)&&
                C.Require(P,TEXT("Load restores actual backpack"),S.Pack==C.Saved.Pack)&&C.Require(P,TEXT("Load restores player position"),S.Player.Equals(C.Saved.Player,.001));
        });
        ClickStep(TEXT("Lantern opens end-day confirmation"),EPage::Play,TEXT("Confirm"),4,0,EPage::Confirm,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("End-day confirmation has the right action"),P.Confirm==4);});
        ClickStep(TEXT("Confirm end of real trading day"),EPage::Confirm,TEXT("Yes"),0,0,EPage::Closing,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("Day settlement advances calendar"),P.Game.S.Day==C.Before.Day+1&&P.Game.S.Minute==Tide::DayStart)&&
                C.Require(P,TEXT("Settlement creates historical ledger"),P.Game.S.History.Num()==C.Before.History.Num()+1)&&
                C.Require(P,TEXT("Morning restores energy"),P.Game.S.Energy==P.Game.S.Vigour());
        },12.);
        Add(TEXT("Continue from daily closing"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::Closing&&C.Click(P,UI,TEXT("Back"),0,0);},[](auto& P,auto&,auto&){return P.Page==EPage::Play||P.Page==EPage::Event;});
        Add(TEXT("Resolve any genuine morning community letter"),[](auto& P,auto& UI,auto& C)
        {
            if(P.Page==EPage::Event)return C.Click(P,UI,TEXT("Respond"),1,0);
            return P.Page==EPage::Play;
        },[](auto& P,auto&,auto& C){return P.Page==EPage::Play&&C.Require(P,TEXT("Full UI playtest returns to a solvent live island"),P.IsPlaying&&!P.Game.S.Insolvent&&P.Game.S.Wallet>=0);});
    }
};
TUniquePtr<FHarborPlaytestState> HarborPlaytest;
}
#endif

void Tide::RunPlaytest(AIslandCaptain& Captain,float Dt)
{
#if !UE_BUILD_SHIPPING
    if(!Captain.Testing)return;
    if(!HarborPlaytest||HarborPlaytest->Owner.Get()!=&Captain)
    {
        if(HarborPlaytest&&HarborPlaytest->LogAttached&&GLog)GLog->RemoveOutputDevice(&HarborPlaytest->Log);
        HarborPlaytest=MakeUnique<FHarborPlaytestState>();auto& State=*HarborPlaytest;
        State.Owner=&Captain;State.Started=FPlatformTime::Seconds();State.StepStarted=Captain.T;
        State.LastPage=Captain.Page;State.BuildSteps();Captain.DemoStep=0;Captain.Trigger=0;Captain.Deadline=Captain.T+.35;
        if(GLog){GLog->AddOutputDevice(&State.Log);State.LogAttached=true;}
        UE_LOG(LogTideIsland,Display,TEXT("Rendered TideVerify playtest started, %d scripted steps, QA-only save slots."),State.Steps.Num());
    }
    auto& State=*HarborPlaytest;
    if(State.Finished)return;
    if(FPlatformTime::Seconds()-State.Started>180.)
    {
        State.Require(Captain,TEXT("Global rendered playtest timeout"),false,TEXT("180 wall-clock seconds exceeded. A rendered viewport is required, do not use -nullrhi."));State.Finish(Captain,false);return;
    }
    if(Captain.DemoStep>=State.Steps.Num()){State.Finish(Captain,true);return;}
    auto& Step=State.Steps[Captain.DemoStep];
    if(Captain.Page!=State.LastPage)
    {
        State.LastPage=Captain.Page;Captain.Deadline=FMath::Max(Captain.Deadline,Captain.T+.23);
    }
    if(Captain.T-State.StepStarted>Step.Timeout)
    {
        State.Require(Captain,Step.Name,false,FString::Printf(TEXT("Timeout %.1fs, page %d, phase %d. %s. Last notice: %s"),Step.Timeout,int(Captain.Page),Captain.Trigger,*State.Waiting,*Captain.Game.Notice));State.Finish(Captain,false);return;
    }
    if(!State.Failure.IsEmpty()){State.Finish(Captain,false);return;}
    if(Captain.T<Captain.Deadline)return;
    auto* Controller=Captain.GetWorld()?Captain.GetWorld()->GetFirstPlayerController():nullptr;
    auto* UI=Controller?Cast<AHarborHUD>(Controller->GetHUD()):nullptr;
    if(!UI||UI->DrawnPage!=Captain.Page||UI->Hits.IsEmpty())
    {
        State.Waiting=TEXT("AHarborHUD has not rendered active controls for the current page");return;
    }
    if(Captain.Trigger==0)
    {
        State.Waiting.Empty();
        if(Step.Begin(Captain,*UI,State)){Captain.Trigger=1;Captain.Deadline=Captain.T+.23;}
    }
    else if(Step.Verify(Captain,*UI,State))
    {
        if(!State.Audit(Captain,*UI)){State.Finish(Captain,false);return;}
        State.Require(Captain,Step.Name,true);
        UE_LOG(LogTideIsland,Display,TEXT("Playtest %03d/%03d passed: %s"),Captain.DemoStep+1,State.Steps.Num(),*Step.Name);
        Captain.DemoStep++;Captain.Trigger=0;Captain.Deadline=Captain.T+.04;State.StepStarted=Captain.T;State.Waiting.Empty();
    }
    if(!State.Failure.IsEmpty())State.Finish(Captain,false);
#else
    (void)Captain;
#endif
    (void)Dt;
}
