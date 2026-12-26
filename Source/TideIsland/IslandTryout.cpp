// A short run of the real game without a hand on it, for what the scripted interface checks leave out: typing the name of the
// country with keys, and a save that brings back exactly what was there. Started with -TideTryout, not part of a shipped game.
#include "TideIsland.h"
#if TIDE_TOOLS
#include "HarborIntro.h"
#include "HarborStart.h"
#include "IslandCaptain.h"
#include "IslandGroup.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"

namespace
{
struct FTryout
{
    int Step=0,Fails=0;double Wait=0,All=0;FTISession Before;
    void Check(bool Good,const FString& What){Fails+=!Good;UE_LOG(LogTideIsland,Display,TEXT("TRYOUT %s  %s"),Good?TEXT("ok  "):TEXT("FAIL"),*What);}
    AIslandCaptain* Captain()const
    {
        if(GEngine)for(const auto& Context:GEngine->GetWorldContexts())if(auto* World=Context.World();World&&World->IsGameWorld())for(TActorIterator<AIslandCaptain> It(World);It;++It)return *It;
        return nullptr;
    }
    static FString Text(const FTISession& S)
    {
        // Everything that is saved, as text
        FString Out;FTISession::StaticStruct()->ExportText(Out,&S,nullptr,nullptr,PPF_None,nullptr);return Out;
    }
    bool Tick(float Dt)
    {
        All+=Dt;Wait-=Dt;if(Wait>0)return true;auto* P=Captain();if(!P)return true;auto& G=P->Game;
        if(All>240){Check(false,FString::Printf(TEXT("Finished in time, stuck at step %d on page %d"),Step,int(P->Page)));Step=99;}
        switch(Step++)
        {
        case 0:if(P->Page!=EPage::Title){--Step;return true;}Wait=2;P->Show(EPage::NewGame);break;
        case 1:Check(Harbor::TypeName(TEXT("珊瑚国")),TEXT("The name can be typed"));Wait=.5;break;
        case 2:Check(P->Country.Name==TEXT("珊瑚国"),TEXT("The country is called what was typed: ")+P->Country.Name);Harbor::TypeName(TEXT("一二三四五六七八九"));Wait=.5;break;
        case 3:Check(P->Country.Name.Len()<=Tide::NameLong&&!P->Country.Name.IsEmpty(),TEXT("A long name is cut: ")+P->Country.Name);Harbor::TypeName(TEXT("珊瑚国"));Wait=.5;break;
        case 4:P->Command(TEXT("Start"));Wait=3;break;
        case 5:if(P->Page==EPage::Film){Harbor::EndFilm(*P);--Step;Wait=2;return true;}Check(P->Page==EPage::Play,TEXT("The game runs"));Check(G.S.Nation.Name==TEXT("珊瑚国"),TEXT("The country has the name"));P->Command(TEXT("Speed"),4);Wait=12;break;
        case 6:P->Show(EPage::Play);P->Command(TEXT("Speed"),0);Wait=.5;break;
        case 7:G.Progress(60*26);P->Show(EPage::Play);Tide::FlushChat(G);P->Save(3);Before=G.S;Wait=2;break;
        case 8:G.Progress(60*30);G.Change(Tide::Events,777);Check(Text(G.S)!=Text(Before),TEXT("Time went on after saving"));P->Load(3);[[fallthrough]];
        case 9:
        {
            Check(G.S.Day==Before.Day&&G.S.Wallet==Before.Wallet&&G.S.Nation.Name==Before.Nation.Name,FString::Printf(TEXT("Loaded day %d with %d, saved day %d with %d"),G.S.Day,G.S.Wallet,Before.Day,Before.Wallet));
            // Field by field, so that a difference has a name
            FString Odd;for(TFieldIterator<FProperty> It(FTISession::StaticStruct());It;++It)if(!It->Identical_InContainer(&G.S,&Before))Odd+=It->GetName()+TEXT(" ");
            Check(Odd.IsEmpty(),TEXT("Every field came back: ")+Odd);break;
        }
        default:UE_LOG(LogTideIsland,Display,TEXT("TRYOUT %s"),Fails?TEXT("FAILED"):TEXT("PASSED"));FPlatformMisc::RequestExitWithStatus(false,Fails?3:0);return false;
        }
        return true;
    }
} Run;
struct FStarter
{
    FStarter(){FCoreDelegates::GetOnPostEngineInit().AddLambda([]{if(FParse::Param(FCommandLine::Get(),TEXT("TideTryout")))FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float Dt){return Run.Tick(Dt);}));});}
} Starter;
}
#endif
