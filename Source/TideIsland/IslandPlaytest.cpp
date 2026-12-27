#include "IslandEconomics.h"
#include "IslandPlaytest.h"
#include "Async/Async.h"
#include "HAL/PlatformStackWalk.h"
#include <atomic>
#include "IslandCaptain.h"
#include "IslandGuide.h"
#include "IslandMonkey.h"
#include "HarborBuild.h"
#include "IslandAbroad.h"
#include "IslandAviation.h"
#include "IslandPhoto.h"
#include "IslandPolitics.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "HarborGuide.h"
#include "HarborTerms.h"
#include "HarborHUD.h"
#include "TideIsland.h"
#include "CoastalScene.h"
#include "ProceduralMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/ThreadSafeBool.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if TIDE_TOOLS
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
    int Passed=0,Failed=0,ResidentId=0,BuiltId=0,WorldMarketId=0,Kept=0,Aim=0;
    FString Said;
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
        // The middle, or for something large with other things on top of it a spot that is free, the way a person would aim.
        double LogicalX=Chosen->X+Chosen->W*.5,LogicalY=Chosen->Y+Chosen->H*.5;
        if(Chosen->W>UI.W*.5)for(const FVector2D Spot:{FVector2D(.5,.5),FVector2D(.06,.5),FVector2D(.94,.5),FVector2D(.5,.05),FVector2D(.5,.95)})
        {
            const double Sx=Chosen->X+Chosen->W*Spot.X,Sy=Chosen->Y+Chosen->H*Spot.Y;const FTideHit* Top=nullptr;
            for(int Index=UI.Hits.Num()-1;Index>=0&&!Top;Index--)if(UI.Hits[Index].Inside(Sx,Sy))Top=&UI.Hits[Index];
            if(Top==Chosen){LogicalX=Sx;LogicalY=Sy;break;}
        }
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
    // The first control that lies over the edge of the screen
    static FString Outside(const AHarborHUD& UI)
    {
        for(const auto& Hit:UI.Hits)if(!Hit.Id.IsNone())
            if(!FMath::IsFinite(Hit.X)||!FMath::IsFinite(Hit.Y)||!FMath::IsFinite(Hit.W)||!FMath::IsFinite(Hit.H)||Hit.W<=0||Hit.H<=0||Hit.X<-.6||Hit.Y<-.6||Hit.X+Hit.W>UI.W+.6||Hit.Y+Hit.H>UI.H+.6)
                return FString::Printf(TEXT("%s(%d,%d) bounds %.1f,%.1f %.1fx%.1f, viewport %.1fx%.1f"),*Hit.Id.ToString(),Hit.A,Hit.B,Hit.X,Hit.Y,Hit.W,Hit.H,UI.W,UI.H);
        return FString();
    }
    // Some things slide in. They get a second to arrive.
    double Slides=-1;
    bool Sliding(const AIslandCaptain& P,const AHarborHUD& UI)
    {
        const FString Bad=Outside(UI);if(Bad.IsEmpty()){Slides=-1;return false;}
        if(Slides<0)Slides=P.T;Waiting=Bad;return P.T-Slides<1.;
    }
    bool Audit(AIslandCaptain& P,AHarborHUD& UI)
    {
        // Everything one of the pages that are in use answers to
        static const TSet<FName> Commands={
            TEXT("AirFee"),TEXT("Answer"),TEXT("AnswerEnvoy"),TEXT("Aside"),TEXT("Ask"),TEXT("AutoShip"),TEXT("Back"),TEXT("BackToCampaign"),TEXT("Bank"),TEXT("Beside"),TEXT("BudgetOf"),TEXT("BuildLook"),TEXT("Buy"),TEXT("Carry"),
            TEXT("Chapter"),TEXT("Chat"),TEXT("ChatPacketOpen"),TEXT("ChatReply"),TEXT("ChatWho"),TEXT("CloseRoute"),TEXT("Coat"),TEXT("Commission"),TEXT("CommunityFund"),TEXT("CommunityVisit"),TEXT("Confirm"),TEXT("Council"),TEXT("Crop"),TEXT("CropTo"),TEXT("Decide"),TEXT("Demolish"),TEXT("Dest"),
            TEXT("Difficulty"),TEXT("Dispatch"),TEXT("DroneIn"),TEXT("Eat"),TEXT("Equip"),TEXT("Fetch"),TEXT("FishNow"),TEXT("FlagColour"),TEXT("FlagDice"),TEXT("FlagEmblem"),TEXT("FlagPattern"),TEXT("FlagSlot"),TEXT("Flip"),
            TEXT("GetParts"),TEXT("Gift"),TEXT("GoTo"),TEXT("GuideGo"),TEXT("GuideOn"),TEXT("TourNext"),TEXT("TourAgain"),TEXT("TourSkip"),TEXT("CardOff"),TEXT("Matter"),TEXT("Way"),TEXT("Heritage"),TEXT("Hire"),TEXT("Inspect"),TEXT("Jobs"),TEXT("KeepGood"),TEXT("KeepIt"),TEXT("KeepMore"),TEXT("Kickoff"),TEXT("Law"),
            TEXT("Load"),TEXT("Look"),TEXT("LookTo"),TEXT("Make"),TEXT("MakeMany"),TEXT("MatchFast"),TEXT("MendCable"),TEXT("Mercy"),TEXT("NameDice"),TEXT("Naming"),TEXT("Nationalise"),TEXT("Nearer"),TEXT("NextPerson"),TEXT("NextPlan"),
            TEXT("OpenRoute"),TEXT("Outfit"),TEXT("Page"),TEXT("PhotoAgain"),TEXT("PhotoDrop"),TEXT("PhotoPost"),TEXT("PickFaction"),TEXT("PickLevel"),TEXT("Plan"),TEXT("PlanNear"),TEXT("Policy"),TEXT("Pref"),TEXT("PrefTo"),
            TEXT("PrintMoney"),TEXT("SetHold"),TEXT("SetEntry"),TEXT("SetCap"),TEXT("SetOnePay"),TEXT("TakePercent"),TEXT("TakeOver"),TEXT("SellOut"),TEXT("Let"),TEXT("Offer"),TEXT("Priority"),TEXT("PriorityTo"),TEXT("Privatise"),TEXT("PromiseIt"),TEXT("Promote"),TEXT("Promotion"),TEXT("PullDown"),TEXT("Quantity"),TEXT("Read"),TEXT("Registry"),TEXT("Remove"),
            TEXT("Reserve"),TEXT("Resident"),TEXT("Restock"),TEXT("Rotate"),TEXT("RouteFee"),TEXT("RouteFrom"),TEXT("RouteWeekly"),TEXT("Sample"),TEXT("SaveAs"),TEXT("SaveNow"),TEXT("Scroll"),TEXT("SeaTo"),
            TEXT("Seed"),TEXT("SeedNext"),TEXT("SeedTo"),TEXT("Select"),TEXT("Sell"),TEXT("SellBoth"),TEXT("SellBuilding"),TEXT("SellDepot"),TEXT("SellGood"),TEXT("SellRights"),TEXT("SellSpare"),TEXT("SendOne"),TEXT("SetBudget"),
            TEXT("SetPeg"),TEXT("SetRate"),TEXT("SetSurrender"),TEXT("SetTax"),TEXT("SetWage"),TEXT("Shelf"),TEXT("ShipFee"),TEXT("ShopAdd"),TEXT("ShopAuto"),TEXT("ShopItem"),TEXT("ShopManager"),TEXT("ShopPrice"),
            TEXT("ShopShift"),TEXT("ShopSpecial"),TEXT("Shutter"),TEXT("Snap"),TEXT("SortBy"),TEXT("Speed"),TEXT("Spray"),TEXT("Staff"),TEXT("StaffFill"),TEXT("StaffGo"),TEXT("StaffMove"),TEXT("StaffNotice"),TEXT("StaffOff"),
            TEXT("StaffPost"),TEXT("StaffRaise"),TEXT("StaffRest"),TEXT("StaffTalk"),TEXT("StaffTrain"),TEXT("StampIssue"),TEXT("StampPhoto"),TEXT("Start"),TEXT("StockFloor"),TEXT("StopRun"),TEXT("Store"),TEXT("StormGuard"),TEXT("StormOver"),TEXT("StormPlan"),
            TEXT("StormRead"),TEXT("Story"),TEXT("Style"),TEXT("StyleTo"),TEXT("Submit"),TEXT("Surplus"),TEXT("SwapDollars"),TEXT("BuyDollars"),TEXT("Tab"),TEXT("TakeDeal"),TEXT("TalkHear"),TEXT("TalkOn"),TEXT("TalkRaise"),TEXT("TalkRest"),
            TEXT("Tax"),TEXT("TeamBudget"),TEXT("TeamCoach"),TEXT("TeamFocus"),TEXT("TeamFound"),TEXT("TeamSwap"),TEXT("Toggle"),TEXT("TourCap"),TEXT("Travel"),TEXT("Undo"),TEXT("Upgrade"),TEXT("Visa"),TEXT("Wage"),TEXT("WhoSad"),TEXT("Wholesale"),TEXT("Withdraw"),TEXT("Yes"),TEXT("Zone")};
        // Pages of the resort. Their modules are switched off, a button that leads there leads nowhere.
        static const TSet<int> Closed={int(EPage::Fishing),int(EPage::Catch),int(EPage::FishBook),int(EPage::Museum),int(EPage::Festival),int(EPage::Perks),int(EPage::Merchant),int(EPage::Errand),int(EPage::Adoption),int(EPage::Shift),int(EPage::Regular),int(EPage::Regulars)};
        const FString BadHit=Outside(UI);FString Unknown;
        for(const auto& Hit:UI.Hits)if(!Hit.Id.IsNone())
        {
            if(!Commands.Contains(Hit.Id))Unknown=Hit.Id.ToString();
            if(Hit.Id==TEXT("Page")&&Closed.Contains(Hit.A))Unknown=FString::Printf(TEXT("a button to page %d, which is closed"),Hit.A);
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
        Report->SetBoolField(TEXT("fixtures_used"),!Fixtures.IsEmpty());Report->SetNumberField(TEXT("pictures"),Pictured.Num());
        Report->SetArrayField(TEXT("fixtures"),Fixtures);Report->SetArrayField(TEXT("assertions"),Assertions);Report->SetArrayField(TEXT("interactions"),Interactions);
        FString Json;auto Writer=TJsonWriterFactory<>::Create(&Json);FJsonSerializer::Serialize(Report,Writer);
        const FString Directory=FPaths::ProjectSavedDir()/TEXT("QA");IFileManager::Get().MakeDirectory(*Directory,true);
        const FString File=Directory/(P.Newcomer?TEXT("Newcomer.json"):TEXT("Playtest.json"));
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
    // The first days again, played by somebody who only does what the guide says.
    int GuideSeen=-1;double GuideSince=0,FilmSince=0;FString GuidePressed,GuideText;
    void BuildNewcomer()
    {
        Add(TEXT("QA-only title setup"),[](auto& P,auto&,auto& C)
        {
            for(int Index=0;Index<5;Index++)if(!P.SlotName(Index).StartsWith(TEXT("TideQA_"))){C.Failure=TEXT("Unsafe save slot mapping, refusing to run");return false;}
            P.ShowGuide=true;P.IsPlaying=false;P.Show(EPage::Title);return true;
        },[](auto& P,auto&,auto&){return P.Page==EPage::Title;});
        ClickStep(TEXT("Title opens new game"),EPage::Title,TEXT("Page"),int(EPage::NewGame),0,EPage::NewGame);
        Add(TEXT("Start with everything as it is"),[](auto& P,auto& UI,auto& C){return P.Page==EPage::NewGame&&C.Click(P,UI,TEXT("Start"),0,0);},[](auto& P,auto&,auto& C){return P.IsPlaying&&C.Require(P,TEXT("The guide leads the first day"),P.Game.S.Guide.Led);});
        if(FParse::Param(FCommandLine::Get(),TEXT("TideFilm")))Add(TEXT("The film plays to its end and hands over"),[](auto& P,auto&,auto& C){return C.Require(P,TEXT("A new game opens with the film"),P.Page==EPage::Film);},
            [](auto& P,auto&,auto& C){return P.Page==EPage::Play&&C.Require(P,TEXT("No time has passed meanwhile"),P.Game.S.Day==1&&P.Game.S.Minute<=7*60+10,P.Game.TimeText());},60.);
        Add(TEXT("Follow the guide until it lets go"),[](auto& P,auto&,auto&){P.Lensing.Clock=true;return true;},[](auto& P,auto& UI,auto& C)
        {
            using namespace Tide;
            auto& S=P.Game.S;const int Stop=Harbor::TourStop();
            if(const FString Says=Harbor::GuideSays();Says!=C.GuideText)
            {
                C.GuideText=Says;UE_LOG(LogTideIsland,Display,TEXT("NEWCOMER %6.1fs  day %d %s  %s"),P.T-C.GuideSince,S.Day,*P.Game.TimeText(),*Says);
            }
            if(Stop>=0&&Stop!=C.GuideSeen&&P.T-UI.PageSince>1.&&!FScreenshotRequest::IsScreenshotRequested()){C.GuideSeen=Stop;FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("QA")/FString::Printf(TEXT("newcomer_%03d.png"),Stop),true,false);}
            if(S.Day>GuidedDays)
            {
                UE_LOG(LogTideIsland,Display,TEXT("NEWCOMER %6.1fs  day %d %s  on their own, money %d, dollars %d, people %d, chapter %d, %d stops without a label"),P.T-C.GuideSince,S.Day,*P.Game.TimeText(),S.Wallet*10,S.Treasury.Reserves*10,S.Population(),S.Chapter,Harbor::LostStops());
                bool All=true;for(int I=0;I<Harbor::Tours().Num();++I)if(Harbor::Tours()[I].Day&&Harbor::Tours()[I].Page!=EPage::Desk&&Harbor::TourReady(P.Game,I)&&!(S.Guide.Toured>>I&1)){All=false;UE_LOG(LogTideIsland,Display,TEXT("NEWCOMER never saw %s"),Harbor::Tours()[I].Name);}
                return C.Require(P,TEXT("Every page has explained itself"),All)&&C.Require(P,TEXT("Every stop found its label"),Harbor::LostStops()==0)&&
                    C.Require(P,TEXT("The new president still has money"),S.Wallet>0)&&C.Require(P,TEXT("Nobody has run away"),S.Population()>=22)&&C.Require(P,TEXT("Nothing was built that nobody had asked for"),!S.Lands[0].Places.ContainsByPredicate([](const auto& B){return !B.Owner&&B.Hours>0;}));
            }
            // Left alone in between: let the day run at double speed and go to bed when it is dark.
            static double Told=0;if(P.T-Told>12||P.T<Told){Told=P.T;UE_LOG(LogTideIsland,Display,TEXT("NEWCOMER %6.1fs     now %s page %d speed %d step %d says %s, %s"),P.T-C.GuideSince,*P.Game.TimeText(),int(P.Page),P.Speed,Stop,*Harbor::GuideSays(),*P.Game.Notice);}
            if(P.Page==EPage::Play&&Stop<0&&S.Guide.Looked){if(P.Speed<4&&S.Minute<20*60)P.Speed=4;if(S.Minute>=20*60&&!P.Moving){P.Command(TEXT("Confirm"),4,0);P.Command(TEXT("Yes"),0,0);}}
            const FString Did=Harbor::GuideBot(P,UI);
            if(!Did.IsEmpty()&&Did!=C.GuidePressed){UE_LOG(LogTideIsland,Display,TEXT("NEWCOMER %6.1fs     page %d: %s"),P.T-C.GuideSince,int(P.Page),*Did);C.GuidePressed=Did;}
            P.Deadline=P.T+.35;return false;
        },2400.);
    }
    // The largest free piece of roof in the picture, clicked the way a person would click it. The pointer has to find the building by itself.
    bool ClickRoof(AIslandCaptain& P,AHarborHUD& UI)
    {
        auto* Controller=P.GetWorld()->GetFirstPlayerController();if(P.Page!=EPage::Play||!P.Scene||!Controller)return false;
        const auto& L=P.Game.Here();double Largest=0;FVector2D Pixel=FVector2D::ZeroVector;WorldMarketId=0;
        for(int At=0;At<L.Places.Num()&&At<P.Scene->Houses.Num();++At)
        {
            const auto& Place=L.Places[At];auto* Mesh=P.Scene->Houses[At].Get();if(!Mesh||Tide::OpenTile(Place.Kind)||Place.Kind==Tide::Fence)continue;
            const auto Bounds=Mesh->Bounds.GetBox();const FTransform Transform=Mesh->GetComponentTransform();
            for(int Section=0;Section<Mesh->GetNumSections();++Section)if(const auto* Part=Mesh->GetProcMeshSection(Section);Part&&Part->bSectionVisible)for(int I=0;I+2<Part->ProcIndexBuffer.Num();I+=3)
            {
                FVector Q[3];for(int K=0;K<3;++K)Q[K]=Transform.TransformPosition(Part->ProcVertexBuffer[Part->ProcIndexBuffer[I+K]].Position);
                const FVector Normal=FVector::CrossProduct(Q[1]-Q[0],Q[2]-Q[0]),Middle=(Q[0]+Q[1]+Q[2])/3.;const double Area=Normal.Size()*.5;
                if(Area<300.||Area<=Largest||FMath::Abs(Normal.GetSafeNormal().Z)<.55||Middle.Z<Bounds.Min.Z+140.)continue;
                FVector2D On;if(!Controller->ProjectWorldLocationToScreen(Middle,On))continue;
                const FVector2D Spot=On/UI.Sc;bool Covered=Spot.X<20||Spot.X>UI.W-20||Spot.Y<122||Spot.Y>UI.H-114;for(const auto& Hit:UI.Hits)Covered|=Hit.Inside(Spot.X,Spot.Y);if(Covered)continue;
                Largest=Area;Pixel=On;WorldMarketId=Place.Id;
            }
        }
        if(!WorldMarketId){Waiting=TEXT("no roof can be seen between the panels");return false;}
        Before=P.Game.S;P.Hover=FActionTile();P.Cursor=Pixel;P.MouseOK=true;UI.Mx=Pixel.X/UI.Sc;UI.My=Pixel.Y/UI.Sc;
        auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("kind"),TEXT("rendered_world_roof_click"));Item->SetNumberField(TEXT("place_id"),WorldMarketId);Item->SetNumberField(TEXT("pixel_x"),Pixel.X);Item->SetNumberField(TEXT("pixel_y"),Pixel.Y);Item->SetNumberField(TEXT("triangle_area"),Largest);Interactions.Add(MakeShared<FJsonValueObject>(Item));
        const FActionTile Seen=P.Aim();
        if(Seen.Place!=WorldMarketId)WorldMarketId=Seen.Place; // another house stands in front of it, or somebody walks by
        if(!Require(P,TEXT("The pointer finds a building under it"),WorldMarketId>0))return false;
        if(!UI.Click()){Failure=TEXT("AHarborHUD::Click did not dispatch the click into the world");return false;}
        return true;
    }
    // ---- what the present game consists of
    TArray<int> Tabs;int TabAt=0;TSet<int> Pictured;
    bool Photograph(AIslandCaptain& P)
    {
        // One picture of every page and tab, for somebody who wants to look at them all.
        const int Key=int(P.Page)*100+P.Tab;if(Pictured.Contains(Key)||P.Page==EPage::Confirm)return false;Pictured.Add(Key);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("QA/pages")/FString::Printf(TEXT("%02d_%d.png"),int(P.Page),P.Tab),true,false);return true;
    }
    static FVector2D Purses(const FTISession& S){return FVector2D(S.Wallet,S.Treasury.Reserves);}
    static FTIPlace* Building(AIslandCaptain& P,int Kind){return P.Game.Here().Places.FindByPredicate([Kind](const auto& B){return B.Kind==Kind;});}
    void Fixture(const FString& Name,const FString& Note,TFunction<void(AIslandCaptain&)> Do)
    {
        Add(Name,[Note,Do](auto& P,auto&,auto& C){C.NoteFixture(Note);Do(P);++P.Game.Revision;return true;},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The state is still valid"),Tide::FSim::Valid(P.Game.S));});
    }
    // Opens a page with a button a player can press, and looks at every one of its tabs.
    void Visit(const FString& Name,EPage From,EPage Page,int Count,EPage To=EPage::Count)
    {
        if(To==EPage::Count)To=Page;
        Add(Name,[From,Page](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=From)return false;for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Page")&&Hit.A==int(Page))return C.Click(P,UI,TEXT("Page"),Hit.A,Hit.B);
            C.Waiting=FString::Printf(TEXT("there is no button to page %d on page %d"),int(Page),int(From));return false;
        },[To](auto& P,auto&,auto&){return P.Page==To;});
        if(Count<2)return;
        Add(Name+TEXT(", all of it"),[Count](auto& P,auto& UI,auto& C)
        {
            C.Tabs.Reset();C.TabAt=0;for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Tab"))C.Tabs.AddUnique(Hit.A);C.Tabs.Sort();
            return C.Require(P,TEXT("As many tabs as there should be"),C.Tabs.Num()==Count,FString::Printf(TEXT("%d, not %d"),C.Tabs.Num(),Count))&&C.Click(P,UI,TEXT("Tab"),C.Tabs[0],0);
        },[To](auto& P,auto& UI,auto& C)
        {
            if(P.Page!=To||P.Tab!=C.Tabs[C.TabAt]){C.Waiting=FString::Printf(TEXT("tab %d of page %d does not open"),C.Tabs[C.TabAt],int(To));return false;}
            if(C.Sliding(P,UI)||!C.Audit(P,UI))return false;if(C.Photograph(P)){P.Deadline=P.T+.03;return false;}if(++C.TabAt>=C.Tabs.Num())return true;
            if(!C.Click(P,UI,TEXT("Tab"),C.Tabs[C.TabAt],0))return false;P.Deadline=P.T+.2;return false;
        },12.);
    }
    // Presses something and expects one thing of the country.
    void Press(const FString& Name,EPage On,FName Id,int A,int B,TFunction<bool(AIslandCaptain&,FHarborPlaytestState&)> Check,EPage To=EPage::Count)
    {
        ClickStep(Name,On,Id,A,B,To==EPage::Count?On:To,[Name,Check](auto& P,auto&,auto& C){return C.Require(P,Name+TEXT(": it has done what it says"),Check(P,C),P.Game.Notice);});
    }
    void Leave(const FString& Name,EPage From,EPage To=EPage::Play){ClickStep(Name,From,TEXT("Back"),0,0,To);}
    // A cross in the corner, or the arrow of an app that goes back to the phone. Then on with the main screen.
    void Close(const FString& Name,EPage To)
    {
        Add(Name,[To](auto& P,auto& UI,auto& C)
        {
            for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Back")||Hit.Id==TEXT("Page")&&Hit.A==int(EPage::Phone))return P.Page==To&&C.Click(P,UI,Hit.Id,Hit.A,Hit.B);
            C.Waiting=TEXT("the page has no way back");return false;
        },[To](auto& P,auto&,auto&){if(P.Page==To)return false;if(P.Page!=EPage::Play)P.Show(EPage::Play);return true;});
    }
    void App(const FString& Name,EPage Page)
    {
        ClickStep(Name+TEXT(": the phone"),EPage::Play,TEXT("Page"),int(EPage::Phone),0,EPage::Phone);ClickStep(Name,EPage::Phone,TEXT("Page"),int(Page),0,Page);
    }
    // Time passes until then. Evening reports are read and closed on the way.
    void Wait(const FString& Name,TFunction<bool(const AIslandCaptain&)> Done,EPage To=EPage::Play)
    {
        Add(Name,[Done,To](auto& P,auto& UI,auto& C)
        {
            if(Done(P)&&P.Page==To)return true;
            if(P.Page==EPage::Closing){if(C.Click(P,UI,TEXT("Back"),0,0))P.Deadline=P.T+.2;return false;}
            if(P.Page!=EPage::Play){C.Waiting=FString::Printf(TEXT("time stands still on page %d"),int(P.Page));return false;}
            for(int I=0;I<16&&P.Page==EPage::Play&&!Done(P);++I)P.Advance(60-P.Game.S.Minute%60);P.Deadline=P.T+.05;return false;
        },[To](auto& P,auto&,auto&){return P.Page==To;},20.);
    }
    void BuildSteps()
    {
        using namespace Tide;
        Add(TEXT("QA-only title setup"),[](auto& P,auto&,auto& C)
        {
            for(int Index=0;Index<6;Index++)if(!P.SlotName(Index).StartsWith(TEXT("TideQA_"))){C.Failure=TEXT("Unsafe save slot mapping, refusing to run");return false;}
            IFileManager::Get().DeleteDirectory(*(FPaths::ProjectSavedDir()/TEXT("QA/pages")),false,true);
            for(int Index:{0,5}){UGameplayStatics::DeleteGameInSlot(P.SlotName(Index),0);UGameplayStatics::DeleteGameInSlot(P.SlotName(Index)+TEXT("_bak"),0);}P.RefreshSaves();
            C.NoteFixture(TEXT("The title is opened by hand, because -TideVerify begins inside a running country."));
            C.NoteFixture(TEXT("Pages open without movement, so that the pictures show them complete."));P.Subtle=true;
            P.IsPlaying=false;P.Show(EPage::Title);return true;
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("All save targets use TideQA_"),P.SlotName(0).StartsWith(TEXT("TideQA_")));});
        // ---- founding a country
        ClickStep(TEXT("Title opens new game"),EPage::Title,TEXT("Page"),int(EPage::NewGame),0,EPage::NewGame);
        Add(TEXT("Throw the dice for a name"),[](auto& P,auto& UI,auto& C){C.Said=P.Country.Name;return C.Click(P,UI,TEXT("NameDice"));},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("There is a name that fits"),!P.Country.Name.IsEmpty()&&P.Country.Name.Len()<=NameLong,P.Country.Name);});
        ClickStep(TEXT("Throw the dice for a flag"),EPage::NewGame,TEXT("FlagDice"),0,0,EPage::NewGame);
        ClickStep(TEXT("Choose a pattern"),EPage::NewGame,TEXT("FlagPattern"),4,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The pattern is taken"),P.Country.Pattern==4);});
        ClickStep(TEXT("Choose an emblem"),EPage::NewGame,TEXT("FlagEmblem"),3,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The emblem is taken"),P.Country.Emblem==3);});
        ClickStep(TEXT("Take the second colour in hand"),EPage::NewGame,TEXT("FlagSlot"),1,0,EPage::NewGame);
        ClickStep(TEXT("Paint it"),EPage::NewGame,TEXT("FlagColour"),7,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The colour is where it should be"),P.Country.Colours.IsValidIndex(1)&&P.Country.Colours[1]==7);});
        ClickStep(TEXT("Dress the president"),EPage::NewGame,TEXT("Coat"),2,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The coat is on"),P.Coat==2);});
        ClickStep(TEXT("Choose the easy way"),EPage::NewGame,TEXT("PickLevel"),0,0,EPage::NewGame,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Difficulty is taken"),P.Difficulty==0);});
        ClickStep(TEXT("Found the country"),EPage::NewGame,TEXT("Start"),0,0,EPage::Play,[](auto& P,auto&,auto& C)
        {
            const auto& S=P.Game.S;const auto& N=S.Nation;
            return C.Require(P,TEXT("It runs"),P.IsPlaying&&S.Day==1)&&C.Require(P,TEXT("It has the name that was chosen"),N.Name==P.Country.Name,N.Name)&&C.Require(P,TEXT("And the flag"),N.Pattern==4&&N.Emblem==3&&N.Colours==P.Country.Colours)&&
                C.Require(P,TEXT("Both purses are as full as the page said"),S.Difficulty==0&&S.Wallet==9000&&S.Treasury.Reserves>=1600,FString::Printf(TEXT("%d, %d"),S.Wallet,S.Treasury.Reserves))&&C.Require(P,TEXT("Twenty-four people live there"),S.Population()==24);
        });
        // ---- the dock, page by page and tab by tab
        struct FDoor {EPage Page;int Tabs;const TCHAR* Name;};
        for(const FDoor& Door:{FDoor{EPage::Nation,3,TEXT("Nation")},FDoor{EPage::Economy,6,TEXT("Economy")},FDoor{EPage::Treasury,4,TEXT("Treasury")},FDoor{EPage::Trade,2,TEXT("Trade")},FDoor{EPage::Transit,0,TEXT("Transit")},FDoor{EPage::Tourism,2,TEXT("Tourism")},FDoor{EPage::Politics,2,TEXT("Politics")},FDoor{EPage::Abroad,0,TEXT("Abroad")},FDoor{EPage::News,0,TEXT("News")},FDoor{EPage::Calendar,0,TEXT("Calendar")},FDoor{EPage::Weather,0,TEXT("Weather")}})
        {
            Visit(FString(Door.Name)+TEXT(" opens from the main screen"),EPage::Play,Door.Page,Door.Tabs);Leave(FString(Door.Name)+TEXT(" closes"),Door.Page);
        }
        for(const FDoor& Door:{FDoor{EPage::Journal,3,TEXT("Goals")},FDoor{EPage::Map,0,TEXT("Map")},FDoor{EPage::Economy,6,TEXT("Firms")},FDoor{EPage::Citizens,4,TEXT("People")},FDoor{EPage::Marketing,0,TEXT("Promotion")},FDoor{EPage::Reviews,3,TEXT("Reviews")},FDoor{EPage::Album,0,TEXT("Photos")},FDoor{EPage::GroupChat,0,TEXT("Cabinet")},FDoor{EPage::Help,5,TEXT("Help")},FDoor{EPage::Settings,0,TEXT("Settings")}})
        {
            ClickStep(FString(Door.Name)+TEXT(": take out the phone"),EPage::Play,TEXT("Page"),int(EPage::Phone),0,EPage::Phone);
            Visit(FString(Door.Name)+TEXT(" opens on the phone"),EPage::Phone,Door.Page,Door.Tabs);
            if(Door.Page==EPage::Citizens){Visit(TEXT("On to those who work"),EPage::Citizens,EPage::Staff,3);Close(TEXT("Work is over"),EPage::Staff);}else Close(FString(Door.Name)+TEXT(" closes"),Door.Page);
        }
        // ---- money
        ClickStep(TEXT("Open the treasury"),EPage::Play,TEXT("Page"),int(EPage::Treasury),0,EPage::Treasury);
        Add(TEXT("Raise the income tax"),[](auto& P,auto& UI,auto& C){C.Kept=TaxOf(P.Game,TaxIncome);return C.Click(P,UI,TEXT("SetTax"),TaxIncome,C.Kept+2);},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The tax is two points higher"),TaxOf(P.Game,TaxIncome)==C.Kept+2);});
        Add(TEXT("Put the income tax back"),[](auto& P,auto& UI,auto& C){return C.Click(P,UI,TEXT("SetTax"),TaxIncome,C.Kept);},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The tax is what it was, and nothing was paid for it"),TaxOf(P.Game,TaxIncome)==C.Kept&&C.Purses(P.Game.S)==C.Purses(C.Before));});
        Press(TEXT("More for the schools"),EPage::Treasury,TEXT("SetBudget"),BudgetSchool,120,[](auto& P,auto&){return BudgetOf(P.Game,BudgetSchool)==120;});
        Press(TEXT("And the usual again"),EPage::Treasury,TEXT("SetBudget"),BudgetSchool,100,[](auto& P,auto&){return BudgetOf(P.Game,BudgetSchool)==100;});
        Add(TEXT("Raise the wages"),[](auto& P,auto& UI,auto& C){C.Kept=P.Game.Here().Salary;const int More=10+(C.Kept-10)/2*2+2;C.Aim=More;return C.Click(P,UI,TEXT("SetWage"),0,More);},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Wages are higher"),P.Game.Here().Salary==C.Aim&&C.Aim>C.Kept);});
        ClickStep(TEXT("Go to the central bank"),EPage::Treasury,TEXT("Tab"),2,0,EPage::Treasury);
        Press(TEXT("Let the currency float"),EPage::Treasury,TEXT("SetPeg"),0,1,[](auto& P,auto&){return !P.Game.S.Treasury.Pegged;});
        Press(TEXT("Peg it again"),EPage::Treasury,TEXT("SetPeg"),0,0,[](auto& P,auto&){return P.Game.S.Treasury.Pegged;});
        Press(TEXT("Dearer credit"),EPage::Treasury,TEXT("SetRate"),0,9,[](auto& P,auto&){return P.Game.S.Treasury.Rate==9;});
        Press(TEXT("Change half of what comes in"),EPage::Treasury,TEXT("SetSurrender"),0,50,[](auto& P,auto&){return P.Game.S.Treasury.Surrender==50;});
        Press(TEXT("Sell a thousand dollars"),EPage::Treasury,TEXT("SwapDollars"),100,0,[](auto& P,auto& C){return C.Before.Treasury.Reserves-P.Game.S.Treasury.Reserves==100&&P.Game.S.Wallet-C.Before.Wallet==AtHome(P.Game,100);});
        Press(TEXT("Print a little"),EPage::Treasury,TEXT("PrintMoney"),1000,0,[](auto& P,auto& C){return P.Game.S.Wallet-C.Before.Wallet==1000&&P.Game.S.Treasury.Printed==1000&&P.Game.S.Treasury.Reserves==C.Before.Treasury.Reserves;});
        ClickStep(TEXT("Go to the debts"),EPage::Treasury,TEXT("Tab"),3,0,EPage::Treasury);
        Press(TEXT("Borrow from the people"),EPage::Treasury,TEXT("Bank"),0,0,[](auto& P,auto& C){return P.Game.S.Debt==600&&P.Game.S.Wallet-C.Before.Wallet==600;});
        Press(TEXT("Pay it back"),EPage::Treasury,TEXT("Bank"),1,0,[](auto& P,auto& C){return P.Game.S.Debt==0&&C.Before.Wallet-P.Game.S.Wallet==600;});
        Leave(TEXT("Close the treasury"),EPage::Treasury);
        // ---- trade
        Fixture(TEXT("Something to sell"),TEXT("Forty jars of honey in the store, and Norland asks for thirty rolls of cloth."),[](auto& P)
        {
            auto& G=P.Game;G.Here().Stocks[Honey]=40;FTIDeal D;D.Id=G.S.Next++;D.Item=Cloth;D.Country=Norland;D.Qty=30;D.Price=60;D.Due=G.S.Day+3;G.S.Trade.Offers={D};
        });
        ClickStep(TEXT("Open trade"),EPage::Play,TEXT("Page"),int(EPage::Trade),0,EPage::Trade);
        Press(TEXT("Send honey abroad every evening"),EPage::Trade,TEXT("KeepGood"),Honey,0,[](auto& P,auto&){return P.Game.S.Trade.Keep[Honey]==0;});
        Press(TEXT("But keep ten"),EPage::Trade,TEXT("KeepMore"),Honey,10,[](auto& P,auto&){return P.Game.S.Trade.Keep[Honey]==10;});
        Press(TEXT("No, nothing at all"),EPage::Trade,TEXT("KeepGood"),Honey,-1,[](auto& P,auto&){return P.Game.S.Trade.Keep[Honey]==-1;});
        Press(TEXT("Sell all of it now"),EPage::Trade,TEXT("SellGood"),Honey,40,[](auto& P,auto& C){return P.Game.Here().Stocks[Honey]==0&&P.Game.S.Trade.Earned>C.Before.Trade.Earned&&P.Game.S.Wallet>C.Before.Wallet&&P.Game.S.Treasury.Reserves>C.Before.Treasury.Reserves;});
        ClickStep(TEXT("Look at the contracts"),EPage::Trade,TEXT("Tab"),1,0,EPage::Trade);
        Press(TEXT("Sign the contract"),EPage::Trade,TEXT("TakeDeal"),0,0,[](auto& P,auto&){const auto& Q=P.Game.S.Trade;return Q.Offers.IsEmpty()&&Q.Deals.Num()==1&&Q.Deals[0].Due==P.Game.S.Day+DealDays;});
        Leave(TEXT("Close trade"),EPage::Trade);
        // ---- whoever passes by
        ClickStep(TEXT("Open transit"),EPage::Play,TEXT("Page"),int(EPage::Transit),0,EPage::Transit);
        Press(TEXT("Ships pay a middling fee"),EPage::Transit,TEXT("ShipFee"),0,2,[](auto& P,auto&){return P.Game.S.Transit.ShipFee==2;});
        Press(TEXT("Sell twenty days of fishing"),EPage::Transit,TEXT("SellRights"),20,0,[](auto& P,auto& C){return RightsLeft(P.Game)==MostRights-20&&P.Game.S.Treasury.Reserves>C.Before.Treasury.Reserves;});
        Press(TEXT("Keep the boats of poachers"),EPage::Transit,TEXT("Mercy"),0,2,[](auto& P,auto&){return P.Game.S.Transit.Mercy==2;});
        Leave(TEXT("Close transit"),EPage::Transit);
        ClickStep(TEXT("Open tourism"),EPage::Play,TEXT("Page"),int(EPage::Tourism),0,EPage::Tourism);
        Add(TEXT("Everybody may come in"),[](auto& P,auto& UI,auto& C)
        {
            // The switch for the visa stands on the tab with the routes, once there is an airport.
            for(int Tab:{0,1}){for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Visa")&&Hit.B==0)return C.Click(P,UI,TEXT("Visa"),0,0);if(P.Tab==Tab&&Tab==0){C.Click(P,UI,TEXT("Tab"),1,0);P.Deadline=P.T+.2;return false;}}
            C.Before=P.Game.S;C.NoteFixture(TEXT("Without an airport there is no visa to decide on."));return true;
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The door is open, or there is none"),P.Game.S.Aviation.Visa==0||!HasAirport(P.Game));});
        Leave(TEXT("Close tourism"),EPage::Tourism);
        // ---- laws and groups
        ClickStep(TEXT("Open politics"),EPage::Play,TEXT("Page"),int(EPage::Politics),0,EPage::Politics);
        ClickStep(TEXT("Listen to the greens"),EPage::Politics,TEXT("PickFaction"),Greens,0,EPage::Politics,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("They are in front"),P.Pick==Greens);});
        ClickStep(TEXT("Go to the laws"),EPage::Politics,TEXT("Tab"),1,0,EPage::Politics);
        Press(TEXT("Forbid plastic"),EPage::Politics,TEXT("Law"),LawPlastic,1,[](auto& P,auto& C){return LawOn(P.Game,LawPlastic)&&FaithOf(P.Game,Greens)>C.Before.Politics.Faith[Greens];});
        Add(TEXT("It cannot be taken back at once"),[](auto& P,auto& UI,auto& C){bool Switch=false;for(const auto& Hit:UI.Hits)Switch|=Hit.Id==TEXT("Law")&&Hit.A==LawPlastic;C.Before=P.Game.S;return C.Require(P,TEXT("The switch is gone for three days"),!Switch);},[](auto&,auto&,auto&){return true;});
        Leave(TEXT("Close politics"),EPage::Politics);
        // ---- a visitor from abroad
        Fixture(TEXT("Two ambassadors at the door"),TEXT("Balon offers cheap oil today. The next one is set after that."),[](auto& P){auto& Q=P.Game.S.Abroad;Q.Visit=Balon+1;Q.VisitKind=MatterFuel;Q.VisitUntil=P.Game.S.Day+3;Q.NextVisit=P.Game.S.Day+90;});
        ClickStep(TEXT("Open foreign affairs"),EPage::Play,TEXT("Page"),int(EPage::Abroad),0,EPage::Abroad);
        ClickStep(TEXT("Ask the ambassador in"),EPage::Abroad,TEXT("Page"),int(EPage::Envoy),0,EPage::Envoy);
        Press(TEXT("Shake hands on it"),EPage::Envoy,TEXT("AnswerEnvoy"),1,0,[](auto& P,auto& C){return PactOn(P.Game,MatterFuel)&&!P.Game.S.Abroad.Visit&&BondWith(P.Game,Balon)>C.Before.Abroad.Bond[Balon];},EPage::Play);
        Fixture(TEXT("The other one"),TEXT("Donglan would like a harbour for its ships."),[](auto& P){auto& Q=P.Game.S.Abroad;Q.Visit=Donglan+1;Q.VisitKind=MatterDepot;Q.VisitUntil=P.Game.S.Day+3;});
        ClickStep(TEXT("Open foreign affairs again"),EPage::Play,TEXT("Page"),int(EPage::Abroad),0,EPage::Abroad);
        ClickStep(TEXT("Ask the next one in"),EPage::Abroad,TEXT("Page"),int(EPage::Envoy),0,EPage::Envoy);
        Press(TEXT("Show them the door"),EPage::Envoy,TEXT("AnswerEnvoy"),0,0,[](auto& P,auto& C){return !PactOn(P.Game,MatterDepot)&&!P.Game.S.Abroad.Visit&&C.Purses(P.Game.S)==C.Purses(C.Before);},EPage::Play);
        Fixture(TEXT("The council meets"),TEXT("The yearly meeting is held today."),[](auto& P){P.Game.S.Abroad.Council=true;P.Game.S.Abroad.NextCouncil=P.Game.S.Day;});
        ClickStep(TEXT("Open foreign affairs for the council"),EPage::Play,TEXT("Page"),int(EPage::Abroad),0,EPage::Abroad);
        ClickStep(TEXT("Go up to the desk"),EPage::Abroad,TEXT("Page"),int(EPage::Envoy),0,EPage::Envoy);
        Press(TEXT("Speak about the sea"),EPage::Envoy,TEXT("Council"),0,0,[](auto& P,auto& C){return !P.Game.S.Abroad.Council&&P.Game.S.Treasury.Reserves>C.Before.Treasury.Reserves;},EPage::Play);
        // ---- somebody at the president's desk
        Fixture(TEXT("Somebody has come to see the president"),TEXT("The first of the matters is on the desk today."),[](auto& P){auto& S=P.Game.S;S.Event=0;S.Affairs.Until=S.Day+2;S.Affairs.Answered=-1;});
        ClickStep(TEXT("Let them in"),EPage::Play,TEXT("Page"),int(EPage::Event),0,EPage::Event);
        Press(TEXT("Give them the first answer"),EPage::Event,TEXT("Decide"),0,0,[](auto& P,auto& C){return P.Game.S.Affairs.Answered==0&&P.Game.S.Affairs.Settled==C.Before.Affairs.Settled+1&&C.Purses(P.Game.S)!=C.Purses(C.Before);});
        Leave(TEXT("Read how it turned out"),EPage::Event);
        // ---- the cabinet, the team and the stamps, all of them on the phone
        App(TEXT("Read what the cabinet writes"),EPage::GroupChat);
        Press(TEXT("Write something back"),EPage::GroupChat,TEXT("ChatReply"),0,0,[](auto& P,auto& C){return P.Game.S.Group.Count>C.Before.Group.Count;});
        Close(TEXT("Put the chat away"),EPage::GroupChat);
        const auto Chapter=MakeShared<int32>(0);
        Fixture(TEXT("Three goals later"),TEXT("The goals are set to three, a post office stands and there is one photo in the album. All of the goals are set back afterwards."),[Chapter](auto& P)
        {
            auto& G=P.Game;*Chapter=G.S.Chapter;G.S.Chapter=StoryCount-1;auto& L=G.Here();bool Done=false;
            for(int R=2;R<30&&!Done;++R)for(int X=-R;X<=R&&!Done;++X)for(int Y=-R;Y<=R&&!Done;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)
                for(int Turn=0;Turn<(Large(PostOffice)?4:1)&&!Done;++Turn)if(G.Quote(PostOffice,{X,Y},false,Turn).Issue.IsEmpty())Done=G.Build(PostOffice,{X,Y},0,Turn);
            if(Done)L.Places.Last().Hours=0;G.Rebuild(L);G.S.Chapter=3;
            FShot Shot;FShotItem Item;Item.Subject=SubSea;Item.Big=.5;Item.Worth=1;Shot.Items.Add(Item);Shot.Main=0;Shot.Sea=true;Judge(G,Shot);KeepPhoto(G,Shot,TEXT("none.png"));
        });
        App(TEXT("Look at the stamps"),EPage::Stamps);
        Press(TEXT("Print the photo on one"),EPage::Stamps,TEXT("StampIssue"),1,IssuePlain,[](auto& P,auto&){return P.Game.S.Stamps.Issued.Num()==1&&P.Game.S.Stamps.Ready>P.Game.S.Day;});
        Close(TEXT("The stamps are done with"),EPage::Stamps);
        App(TEXT("Look at the team"),EPage::Team);
        Press(TEXT("Found it"),EPage::Team,TEXT("TeamFound"),0,0,[](auto& P,auto& C){return P.Game.S.Team.Squad.Num()==SquadSize&&P.Game.S.Wallet==C.Before.Wallet-300;});
        Press(TEXT("Pay for more training"),EPage::Team,TEXT("TeamBudget"),2,0,[](auto& P,auto&){return P.Game.S.Team.Budget==2;});
        Press(TEXT("Above all run faster"),EPage::Team,TEXT("TeamFocus"),2,0,[](auto& P,auto&){return P.Game.S.Team.Focus==2;});
        Press(TEXT("A coach from abroad"),EPage::Team,TEXT("TeamCoach"),1,0,[](auto& P,auto&){return P.Game.S.Team.Coach;});
        Press(TEXT("And without a coach"),EPage::Team,TEXT("TeamCoach"),0,0,[](auto& P,auto&){return !P.Game.S.Team.Coach;});
        Press(TEXT("Send the first one home"),EPage::Team,TEXT("TeamSwap"),0,0,[](auto& P,auto& C){return P.Game.S.Team.Squad.Num()==SquadSize&&P.Game.S.Team.Squad[0].Person!=C.Before.Team.Squad[0].Person;});
        Fixture(TEXT("The day of the match"),TEXT("The first round of the cup is today instead of next week."),[](auto& P){P.Game.S.Team.Season=P.Game.S.Day;});
        ClickStep(TEXT("Go to the match"),EPage::Team,TEXT("Page"),int(EPage::Match),0,EPage::Match);
        for(int Half=0;Half<2;++Half)
        {
            Press(Half?TEXT("Pass it on, second half"):TEXT("Kick off with a charge"),EPage::Match,TEXT("Kickoff"),Half,0,[Half](auto& P,auto&){return P.Game.S.Team.Match.Half==Half+1;});
            ClickStep(Half?TEXT("Faster, second half"):TEXT("Faster"),EPage::Match,TEXT("MatchFast"),0,0,EPage::Match);
        }
        ClickStep(TEXT("After the last whistle"),EPage::Match,TEXT("Page"),int(EPage::Team),0,EPage::Team,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The round is in the books"),P.Game.S.Team.Round==1&&P.Game.S.Team.Match.Half==2);});
        Close(TEXT("The team goes home"),EPage::Team);
        Fixture(TEXT("Back to the goals as they were"),TEXT("The number of goals reached is what it was before."),[Chapter](auto& P){P.Game.S.Chapter=*Chapter;});
        // ---- building
        ClickStep(TEXT("Open the building shelf"),EPage::Play,TEXT("Page"),int(EPage::Build),0,EPage::Build);
        for(int Shelf=0;Shelf<7;++Shelf)ClickStep(FString::Printf(TEXT("Build shelf %d"),Shelf),EPage::Build,TEXT("Shelf"),Shelf,0,EPage::Build);
        auto Place=[&](int Kind,const TCHAR* Name)
        {
            Add(FString(TEXT("Take in hand: "))+Name,[Kind](auto& P,auto& UI,auto& C)
            {
                // The shelf it stands on may be long: go there, then look along it.
                if(P.Page!=EPage::Build)return false;
                for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Plan")&&Hit.A==Kind&&Hit.X>=0&&Hit.X+Hit.W<=UI.W)return C.Click(P,UI,TEXT("Plan"),Kind,0);
                const int Want=Harbor::ShelfOf(Kind);if(C.Aim!=-100-Want){C.Aim=-100-Want;C.Click(P,UI,TEXT("Shelf"),Want,0);P.Deadline=P.T+.3;return false;}
                for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Scroll")&&Hit.A>0){C.Click(P,UI,TEXT("Scroll"),Hit.A,Hit.B);P.Deadline=P.T+.35;break;}
                C.Waiting=TEXT("the building is not on its shelf");return false;
            },[Kind](auto& P,auto&,auto& C){C.Aim=0;return P.Page==EPage::Plan&&C.Require(P,TEXT("It is in hand"),P.Plan==Kind&&P.Planning());});
            Add(FString(TEXT("Put it down: "))+Name,[Kind](auto& P,auto&,auto& C)
            {
                if(P.Page!=EPage::Plan)return false;
                bool Found=false;for(int R=1;R<14&&!Found;++R)for(int X=-R;X<=R&&!Found;++X)for(int Y=-R;Y<=R&&!Found;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)if(const auto Quote=P.Game.Quote(Kind,{X+2,Y},false,P.Rotate);Quote.Valid()){C.BuildCell={X+2,Y};C.BuildQuote=Quote;Found=true;}
                if(!Found){C.Failure=TEXT("There is no lot for it");return false;}
                C.Before=P.Game.S;P.Point=Tide::Pt(C.BuildCell);P.LastPaint=FIntPoint(-99,-99);P.MouseOK=true;P.Paint();const auto* B=P.Game.Here().At(C.BuildCell);C.BuiltId=B?B->Id:0;return true;
            },[Kind](auto& P,auto&,auto& C)
            {
                const auto* B=P.Game.Here().ById(C.BuiltId);return C.Require(P,TEXT("It stands where it was put"),B&&B->Kind==Kind)&&
                    C.Require(P,TEXT("Both purses have paid what the tag said"),C.Purses(C.Before)-C.Purses(P.Game.S)==FVector2D(C.BuildQuote.Price,C.BuildQuote.Dollars))&&C.Require(P,TEXT("Somebody has to build it first"),B->Hours==C.BuildQuote.Hours);
            });
        };
        // First a lot for others: nothing is paid, and the land is taken. Then the same tool with the money of the state.
        Add(TEXT("Offer a lot"),[](auto& P,auto&,auto& C)
        {
            P.Let=true;P.Command(TEXT("Plan"),Home,0);if(P.Page!=EPage::Plan)return false;C.Before=P.Game.S;const auto Lot=GoodSpot(P.Game,Home);if(Lot.X==-99){C.Failure=TEXT("There is no lot to offer");return false;}
            C.BuildCell=Lot;P.Point=Tide::Pt(Lot);P.LastPaint=FIntPoint(-99,-99);P.MouseOK=true;P.Paint();return true;
        },[](auto& P,auto&,auto& C)
        {
            const auto& L=P.Game.Here();const bool Ok=C.Require(P,TEXT("The lot is on offer"),L.Zones.ContainsByPredicate([&](const auto& Z){return Z.Cell==C.BuildCell&&Z.Want==Home;}))&&C.Require(P,TEXT("It costs the treasury nothing"),C.Purses(C.Before)==C.Purses(P.Game.S))&&
                C.Require(P,TEXT("Nobody else can have it"),!P.Game.Quote(Clinic,C.BuildCell,true,0).Issue.IsEmpty());
            P.Game.Paint(C.BuildCell,0,0);P.Command(TEXT("Let"),0,0);return Ok&&C.Require(P,TEXT("From now on the state pays"),!P.Let)&&(P.Show(EPage::Build),true);
        });
        // What somebody proposes can be turned down and agreed to.
        Add(TEXT("A foreign company asks for a lot"),[](auto& P,auto&,auto& C)
        {
            auto& Q=P.Game.S.Economy;Q.Offers.Reset();for(int I=0;I<2;++I){FTIOffer O;O.Id=9001+I;O.Kind=OfferBuilder;O.Building=Cafe;O.Country=1;O.Money=50;O.Many=3;O.Due=P.Game.S.Day+3;Q.Offers.Add(O);}
            P.Show(EPage::Desk);C.Before=P.Game.S;P.Command(TEXT("Offer"),9001,0);P.Command(TEXT("Offer"),9002,1);return true;
        },[](auto& P,auto&,auto& C)
        {
            const bool Ok=C.Require(P,TEXT("One is gone, for the other a lot is wanted"),P.Game.S.Economy.Offers.IsEmpty()&&P.Game.S.Economy.Grant.Id==9002&&P.Page==EPage::Plan&&P.Plan==Cafe);
            const auto Lot=GoodSpot(P.Game,Cafe);P.Point=Tide::Pt(Lot);P.LastPaint=FIntPoint(-99,-99);P.MouseOK=true;P.Paint();const auto* B=P.Game.Here().At(Lot);
            return Ok&&C.Require(P,TEXT("They build, and pay for the land"),B&&B->Kind==Cafe&&B->Owner==-1&&P.Game.S.Wallet>=C.Before.Wallet&&!P.Game.S.Economy.Grant.Id)&&(P.Show(EPage::Build),true);
        });
        Place(Home,TEXT("a house"));
        ClickStep(TEXT("Take it back"),EPage::Plan,TEXT("Undo"),0,0,EPage::Plan,[](auto& P,auto&,auto& C)
        {
            return C.Require(P,TEXT("The lot is empty again"),!P.Game.Here().At(C.BuildCell))&&C.Require(P,TEXT("And both purses are as full as before"),C.Purses(P.Game.S)==C.Purses(C.Before)+FVector2D(C.BuildQuote.Price,C.BuildQuote.Dollars));
        });
        Add(TEXT("Put the tool away"),[](auto& P,auto&,auto&){P.Back();return true;},[](auto& P,auto&,auto&){return P.Page==EPage::Build;});
        Place(Road,TEXT("a street"));
        ClickStep(TEXT("Leave through the button"),EPage::Plan,TEXT("Page"),int(EPage::Play),0,EPage::Play);
        Add(TEXT("The crew works for an hour"),[](auto& P,auto&,auto& C){C.Before=P.Game.S;P.Advance(60);return true;},[](auto& P,auto&,auto& C){const auto* B=P.Game.Here().ById(C.BuiltId);return C.Require(P,TEXT("The street is finished"),B&&B->Ready()&&P.Game.S.TotalRoad==C.Before.TotalRoad+1);});
        // ---- the world itself
        Add(TEXT("Click a roof in the picture"),[](auto& P,auto& UI,auto& C){return C.ClickRoof(P,UI);},[](auto& P,auto&,auto& C)
        {
            if(P.Page==EPage::Play)return false;const auto* B=P.Game.Here().ById(C.WorldMarketId);
            return C.Require(P,TEXT("What was clicked has opened"),B&&(P.Focus==B->Id||P.Page==EPage::Journal))&&C.Require(P,TEXT("Looking costs nothing"),C.Purses(P.Game.S)==C.Purses(C.Before));
        },15.);
        Add(TEXT("Close it again"),[](auto& P,auto& UI,auto& C){return C.Click(P,UI,TEXT("Back"));},[](auto& P,auto&,auto&){return P.Page==EPage::Play;});
        ClickStep(TEXT("Phone, for the people"),EPage::Play,TEXT("Page"),int(EPage::Phone),0,EPage::Phone);
        ClickStep(TEXT("The list of everybody"),EPage::Phone,TEXT("Page"),int(EPage::Citizens),0,EPage::Citizens);
        Add(TEXT("Look at somebody"),[](auto& P,auto& UI,auto& C)
        {
            for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Resident")){C.ResidentId=Hit.A;return C.Click(P,UI,TEXT("Resident"),Hit.A,Hit.B);}
            for(const auto& Hit:UI.Hits)if(Hit.Id==TEXT("Staff")){C.ResidentId=Hit.A;return C.Click(P,UI,TEXT("Staff"),Hit.A,Hit.B);}
            C.Waiting=TEXT("nobody can be clicked");return false;
        },[](auto& P,auto&,auto& C){return C.Require(P,TEXT("It is somebody who lives here"),P.Game.Here().Person(C.ResidentId)!=nullptr);});
        Add(TEXT("Back to the island"),[](auto& P,auto&,auto&){for(int I=0;I<4&&P.Page!=EPage::Play&&P.Page!=EPage::Pause;++I)P.Back();return true;},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Escape leads out"),P.Page==EPage::Play);});
        // ---- settings, each of them there and back
        ClickStep(TEXT("Pause"),EPage::Play,TEXT("Page"),int(EPage::Pause),0,EPage::Pause);
        ClickStep(TEXT("Settings from the pause menu"),EPage::Pause,TEXT("Page"),int(EPage::Settings),0,EPage::Settings);
        struct FKnob {int Which,By;int AIslandCaptain::*Value;const TCHAR* Name;};
        for(const FKnob& Knob:{FKnob{3,5,&AIslandCaptain::HudScale,TEXT("Size of the interface")},FKnob{4,5,&AIslandCaptain::Duration,TEXT("Length of a day")},FKnob{1,-10,&AIslandCaptain::Volume,TEXT("Volume")},FKnob{9,-10,&AIslandCaptain::Ambience,TEXT("Ambience")}})for(int Way:{1,-1})
            Add(FString(Knob.Name)+(Way>0?TEXT(", changed"):TEXT(", put back")),[Knob,Way](auto& P,auto& UI,auto& C){if(Way>0)C.Kept=P.*Knob.Value;return P.Page==EPage::Settings&&C.Click(P,UI,TEXT("Pref"),Knob.Which,Knob.By*Way);},[Knob,Way](auto& P,auto&,auto& C){return C.Require(P,TEXT("The setting has moved"),P.*Knob.Value==C.Kept+(Way>0?Knob.By:0),FString::FromInt(P.*Knob.Value));});
        struct FFlip {int Which;bool AIslandCaptain::*Value;const TCHAR* Name;};
        for(const FFlip& Flip:{FFlip{10,&AIslandCaptain::Edges,TEXT("Moving at the edges")},FFlip{7,&AIslandCaptain::Subtle,TEXT("Less movement")}})for(int Way:{1,-1})
            Add(FString(Flip.Name)+(Way>0?TEXT(", the other way"):TEXT(", as it was")),[Flip,Way](auto& P,auto& UI,auto& C){if(Way>0)C.Kept=P.*Flip.Value;return P.Page==EPage::Settings&&C.Click(P,UI,TEXT("Pref"),Flip.Which,1);},[Flip,Way](auto& P,auto&,auto& C){return C.Require(P,TEXT("The switch has moved"),(P.*Flip.Value!=(C.Kept!=0))==(Way>0));});
        Add(TEXT("Escape goes back to the pause menu"),[](auto& P,auto&,auto&){P.Back();return true;},[](auto& P,auto&,auto&){return P.Page==EPage::Pause;});
        // ---- a save, a change, and the save again
        ClickStep(TEXT("Open the saves"),EPage::Pause,TEXT("Page"),int(EPage::Saves),0,EPage::Saves);
        ClickStep(TEXT("Save into the first slot"),EPage::Saves,TEXT("SaveAs"),0,0,EPage::Saves,[](auto& P,auto&,auto& C){C.Saved=P.Game.S;return C.Require(P,TEXT("The file is there and has a line of its own"),UGameplayStatics::DoesSaveGameExist(P.SlotName(0),0)&&!P.SaveLabels[0].IsEmpty());});
        Leave(TEXT("Back to the pause menu"),EPage::Saves,EPage::Pause);Leave(TEXT("Go on"),EPage::Pause);
        Add(TEXT("An hour passes, and somebody prints money"),[](auto& P,auto&,auto&){P.Advance(60);PrintMoney(P.Game,500);return true;},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The country is not what was saved"),P.Game.S.Minute==C.Saved.Minute+60&&P.Game.S.Wallet!=C.Saved.Wallet);});
        ClickStep(TEXT("Pause again"),EPage::Play,TEXT("Page"),int(EPage::Pause),0,EPage::Pause);
        ClickStep(TEXT("The saves again"),EPage::Pause,TEXT("Page"),int(EPage::Saves),0,EPage::Saves);
        ClickStep(TEXT("Read the first slot"),EPage::Saves,TEXT("Read"),0,0,EPage::Confirm);
        ClickStep(TEXT("Yes, read it"),EPage::Confirm,TEXT("Yes"),0,0,EPage::Play,[](auto& P,auto&,auto& C)
        {
            const auto& S=P.Game.S;const auto& Old=C.Saved;return C.Require(P,TEXT("Both purses are back"),C.Purses(S)==C.Purses(Old))&&C.Require(P,TEXT("So is the clock"),S.Day==Old.Day&&S.Minute==Old.Minute)&&
                C.Require(P,TEXT("Country, laws, contracts and agreements too"),S.Nation.Name==Old.Nation.Name&&S.Politics.Laws==Old.Politics.Laws&&S.Trade.Deals.Num()==Old.Trade.Deals.Num()&&S.Abroad.Pacts.Num()==Old.Abroad.Pacts.Num()&&S.Transit.ShipFee==Old.Transit.ShipFee);
        });
        // ---- the evening
        Wait(TEXT("The first day goes by"),[](const auto& P){return P.Game.S.Day==2;},EPage::Closing);
        Add(TEXT("Read the evening report"),[](auto& P,auto&,auto& C){C.Before=P.Game.S;return P.Page==EPage::Closing;},[](auto& P,auto&,auto& C)
        {
            const auto& S=P.Game.S;return C.Require(P,TEXT("It is six in the morning of the second day"),S.Day==2&&S.Minute==DayStart)&&C.Require(P,TEXT("Yesterday is in the books"),S.History.Num()==1&&S.History[0].Close==S.Wallet)&&
                C.Require(P,TEXT("With taxes, wages and what ships have paid"),S.History[0].Flow[Taxes]>0&&S.History[0].Flow[Payroll]<0&&S.Transit.LastBy[FromShips]>0);
        });
        Leave(TEXT("Go on to the next day"),EPage::Closing);
        Wait(TEXT("Three days later"),[](const auto& P){return P.Game.S.Day>=4&&P.Game.S.Minute>=8*60;});
        ClickStep(TEXT("The paper of the day"),EPage::Play,TEXT("Page"),int(EPage::News),0,EPage::News);Leave(TEXT("Fold it up"),EPage::News);
        ClickStep(TEXT("Politics once more"),EPage::Play,TEXT("Page"),int(EPage::Politics),0,EPage::Politics);
        ClickStep(TEXT("The laws once more"),EPage::Politics,TEXT("Tab"),1,0,EPage::Politics);
        Press(TEXT("Allow plastic again"),EPage::Politics,TEXT("Law"),LawPlastic,0,[](auto& P,auto& C){return !LawOn(P.Game,LawPlastic)&&FaithOf(P.Game,Greens)<C.Before.Politics.Faith[Greens];});
        Leave(TEXT("Politics are done with"),EPage::Politics);
        // ---- an election, lost and then won
        Fixture(TEXT("The election is moved up"),TEXT("It is held in four days instead of in seven weeks, so the campaign begins tomorrow morning. Nobody else asks for an appointment until then."),[](auto& P){P.Game.S.Affairs.Next=P.Game.S.Day+40;P.Game.S.Politics.NextVote=P.Game.S.Day+CampaignDays+1;P.Game.S.Politics.Demands.Reset();});
        Wait(TEXT("The campaign begins"),[](const auto& P){return Campaigning(P.Game)&&P.Game.S.Minute>=7*60;});
        ClickStep(TEXT("Politics in the campaign"),EPage::Play,TEXT("Page"),int(EPage::Politics),0,EPage::Politics,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The morning of the campaign was saved"),UGameplayStatics::DoesSaveGameExist(P.SlotName(5),0));});
        ClickStep(TEXT("Go on the campaign trail"),EPage::Politics,TEXT("Page"),int(EPage::Election),0,EPage::Election);
        for(int I=0;I<MostPromises;++I)Press(FString::Printf(TEXT("Promise number %d"),I+1),EPage::Election,TEXT("PromiseIt"),I,1,[I](auto& P,auto&){return (P.Game.S.Politics.Chosen&1<<I)!=0;});
        ClickStep(TEXT("One promise too many"),EPage::Election,TEXT("PromiseIt"),MostPromises,1,EPage::Election,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("Three are enough"),FMath::CountBits(uint32(P.Game.S.Politics.Chosen))==MostPromises);});
        Press(TEXT("Take one back"),EPage::Election,TEXT("PromiseIt"),0,0,[](auto& P,auto&){return FMath::CountBits(uint32(P.Game.S.Politics.Chosen))==MostPromises-1;});
        Leave(TEXT("Leave the trail"),EPage::Election);
        Wait(TEXT("Until the evening of the vote"),[](const auto& P){return P.Game.S.Day==P.Game.S.Politics.NextVote&&P.Game.S.Minute>=19*60;});
        Fixture(TEXT("An angry country"),TEXT("Everybody is set to dislike the president, an hour before the count."),[](auto& P){for(int& F:P.Game.S.Politics.Faith)F=4;for(auto& R:P.Game.Here().People)R.Mood=8;});
        Add(TEXT("The votes are counted"),[](auto& P,auto&,auto&){if(P.Page==EPage::Play)P.Advance(5);return P.Page!=EPage::Play;},[](auto& P,auto&,auto& C){return P.Page==EPage::Election&&C.Require(P,TEXT("The count is shown at once, and it is lost"),P.Game.S.Politics.Lost&&P.Game.S.Politics.Vote<50&&P.Game.S.Minute==20*60);},12.);
        Add(TEXT("Nothing goes on after that"),[](auto& P,auto&,auto& C){C.Before=P.Game.S;P.Back();return true;},[](auto& P,auto&,auto& C){return C.Require(P,TEXT("There is no way back to a country that stands still"),P.Page==EPage::Election&&P.Game.S.Minute==C.Before.Minute);});
        ClickStep(TEXT("Back to before the campaign"),EPage::Election,TEXT("BackToCampaign"),0,0,EPage::Election,[](auto& P,auto&,auto& C){const auto& Q=P.Game.S.Politics;return C.Require(P,TEXT("Three days before the vote, with nothing promised"),!Q.Lost&&Campaigning(P.Game)&&!Q.Chosen&&P.Game.S.Day==Q.NextVote-CampaignDays);},9.);
        Press(TEXT("Promise something else"),EPage::Election,TEXT("PromiseIt"),1,1,[](auto& P,auto&){return P.Game.S.Politics.Chosen==2;});
        Leave(TEXT("Back to work"),EPage::Election);
        Wait(TEXT("Until the second count"),[](const auto& P){return P.Game.S.Day==P.Game.S.Politics.NextVote&&P.Game.S.Minute>=19*60;});
        Fixture(TEXT("A happy country"),TEXT("Everybody is set to like the president."),[](auto& P){for(int& F:P.Game.S.Politics.Faith)F=92;for(auto& R:P.Game.Here().People)R.Mood=92;P.Game.S.Politics.Demands.Reset();});
        Wait(TEXT("The night of the second count"),[](const auto& P){return P.Game.S.Politics.Terms==1&&P.Game.S.Minute==DayStart;},EPage::Election);
        Add(TEXT("Won"),[](auto& P,auto&,auto& C){C.Before=P.Game.S;return P.Page==EPage::Election;},[](auto& P,auto&,auto& C){const auto& Q=P.Game.S.Politics;int Kept=0;for(const auto& D:Q.Demands)Kept+=D.Promised;return C.Require(P,TEXT("Another term, and one promise to keep"),!Q.Lost&&Q.Terms==1&&Kept==1);});
        ClickStep(TEXT("On to the evening report"),EPage::Election,TEXT("Page"),int(EPage::Closing),0,EPage::Closing,FHarborQAAction(),9.);
        Leave(TEXT("And to the next day"),EPage::Closing);
        // ---- broke
        Fixture(TEXT("Deep in debt"),TEXT("The treasury has been empty for nine evenings, tonight is the tenth."),[](auto& P){auto& G=P.Game;G.Change(Events,-3000-G.S.Wallet);G.S.Negative=9;});
        Add(TEXT("The tenth evening"),[](auto& P,auto&,auto&){if(P.Page==EPage::Play)P.Advance(60);return P.Page!=EPage::Play;},[](auto& P,auto&,auto& C){return P.Page==EPage::Failure&&C.Require(P,TEXT("The country is broke"),P.Game.S.Insolvent==1);},12.);
        ClickStep(TEXT("The lenders give it one more chance"),EPage::Failure,TEXT("Bank"),2,0,EPage::Play,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("There is something in the treasury again"),!P.Game.S.Insolvent&&P.Game.S.Wallet>=500);});
        ClickStep(TEXT("Pause at the end"),EPage::Play,TEXT("Page"),int(EPage::Pause),0,EPage::Pause);
        ClickStep(TEXT("Go to the title"),EPage::Pause,TEXT("Confirm"),6,0,EPage::Confirm);
        ClickStep(TEXT("Yes, leave"),EPage::Confirm,TEXT("Yes"),0,0,EPage::Title,[](auto& P,auto&,auto& C){return C.Require(P,TEXT("The country was kept on the way out"),!P.IsPlaying&&UGameplayStatics::DoesSaveGameExist(P.SlotName(3),0));});
    }
};
TUniquePtr<FHarborPlaytestState> HarborPlaytest;
}
#endif

void Tide::RunPlaytest(AIslandCaptain& Captain,float Dt)
{
#if TIDE_TOOLS
    if(!Captain.Testing||RunMonkey(Captain))return;
    if(!HarborPlaytest||HarborPlaytest->Owner.Get()!=&Captain)
    {
        if(HarborPlaytest&&HarborPlaytest->LogAttached&&GLog)GLog->RemoveOutputDevice(&HarborPlaytest->Log);
        HarborPlaytest=MakeUnique<FHarborPlaytestState>();auto& State=*HarborPlaytest;
        State.Owner=&Captain;State.Started=FPlatformTime::Seconds();State.StepStarted=Captain.T;
        State.LastPage=Captain.Page;State.GuideSince=Captain.T;if(Captain.Newcomer)State.BuildNewcomer();else State.BuildSteps();Captain.DemoStep=0;Captain.Trigger=0;Captain.Deadline=Captain.T+.35;
        if(GLog){GLog->AddOutputDevice(&State.Log);State.LogAttached=true;}
        UE_LOG(LogTideIsland,Display,TEXT("Rendered TideVerify playtest started, %d scripted steps, QA-only save slots."),State.Steps.Num());
    }
    auto& State=*HarborPlaytest;
    if(State.Finished)return;
    // If the game stands still for ten seconds, the log says where.
    static std::atomic<int> Beat{0};++Beat;
    static const bool Watches=[]{Async(EAsyncExecution::Thread,[]{for(int Last=-1,Still=0;Still<11;){FPlatformProcess::Sleep(1.f);const int Now=Beat;Still=Now==Last?Still+1:0;Last=Now;}
        uint64 Steps[48]={};const int Deep=FPlatformStackWalk::CaptureThreadStackBackTrace(GGameThreadId,Steps,48);FString Text;
        for(int I=0;I<Deep;++I){FProgramCounterSymbolInfo Info;FPlatformStackWalk::ProgramCounterToSymbolInfo(Steps[I],Info);Text+=FString::Printf(TEXT("%s  %s:%d\n"),ANSI_TO_TCHAR(Info.FunctionName),ANSI_TO_TCHAR(Info.Filename),Info.LineNumber);}
        FFileHelper::SaveStringToFile(Text,*(FPaths::ProjectSavedDir()/TEXT("QA/StandsStill.txt")));});return true;}();(void)Watches;
    if(FPlatformTime::Seconds()-State.Started>(Captain.Newcomer?420.:180.))
    {
        State.Require(Captain,TEXT("Global rendered playtest timeout"),false,TEXT("180 wall-clock seconds exceeded. A rendered viewport is required, do not use -nullrhi."));State.Finish(Captain,false);return;
    }
    if(Captain.DemoStep>=State.Steps.Num()){State.Finish(Captain,true);return;}
    auto& Step=State.Steps[Captain.DemoStep];
    if(Captain.Page!=State.LastPage)
    {
        State.LastPage=Captain.Page;Captain.Deadline=FMath::Max(Captain.Deadline,Captain.T+(Captain.Newcomer?.23:.18));
    }
    if(Captain.T-State.StepStarted>Step.Timeout)
    {
        State.Require(Captain,Step.Name,false,FString::Printf(TEXT("Timeout %.1fs, page %d, phase %d. %s. Last notice: %s"),Step.Timeout,int(Captain.Page),Captain.Trigger,*State.Waiting,*Captain.Game.Notice));State.Finish(Captain,false);return;
    }
    if(!State.Failure.IsEmpty()){State.Finish(Captain,false);return;}
    if(Captain.T<Captain.Deadline||!Captain.Newcomer&&FScreenshotRequest::IsScreenshotRequested())return;
    auto* Controller=Captain.GetWorld()?Captain.GetWorld()->GetFirstPlayerController():nullptr;
    auto* UI=Controller?Cast<AHarborHUD>(Controller->GetHUD()):nullptr;
    if(!UI||UI->DrawnPage!=Captain.Page||UI->Hits.IsEmpty()&&Captain.Page!=EPage::Film)
    {
        State.Waiting=TEXT("AHarborHUD has not rendered active controls for the current page");return;
    }
    if(Captain.Trigger==0)
    {
        State.Waiting.Empty();
        if(Step.Begin(Captain,*UI,State)){Captain.Trigger=1;Captain.Deadline=Captain.T+(Captain.Newcomer?.23:.14);}
    }
    else if(!State.Sliding(Captain,*UI)&&Step.Verify(Captain,*UI,State))
    {
        if(!State.Audit(Captain,*UI)){State.Finish(Captain,false);return;}
        State.Require(Captain,Step.Name,true);if(!Captain.Newcomer)State.Photograph(Captain);
        UE_LOG(LogTideIsland,Display,TEXT("Playtest %03d/%03d passed: %s"),Captain.DemoStep+1,State.Steps.Num(),*Step.Name);
        Captain.DemoStep++;Captain.Trigger=0;Captain.Deadline=Captain.T+.04;State.StepStarted=Captain.T;State.Waiting.Empty();
    }
    if(!State.Failure.IsEmpty())State.Finish(Captain,false);
#else
    (void)Captain;
#endif
    (void)Dt;
}
