#include "IslandTestKit.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

// A town with one of everything there is goes into a file and comes out the same.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
namespace TideSave
{
// Where two states part, in the words of the first member that differs. Empty = they are the same.
static FString Parting(const FTISession& A,const FTISession& B)
{
    FString X,Y;FTISession::StaticStruct()->ExportText(X,&A,nullptr,nullptr,PPF_None,nullptr);FTISession::StaticStruct()->ExportText(Y,&B,nullptr,nullptr,PPF_None,nullptr);
    int At=0;while(At<X.Len()&&At<Y.Len()&&X[At]==Y[At])++At;if(At==X.Len()&&At==Y.Len())return FString();
    return X.Mid(FMath::Max(0,At-260),300)+TEXT("  <>  ")+Y.Mid(FMath::Max(0,At-20),60);
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideEverythingTest,"TideIsland.Simulation.SaveEveryBuilding",TideKit::Flags)
bool FTideEverythingTest::RunTest(const FString&)
{
    const FString Slot=TEXT("TideTest_Everything");FSim G;TideKit::Rich(G,108);G.Change(Grants,4000000);G.S.Treasury.Reserves=900000;G.S.Nation.Stage=5;SetLaw(G,LawCasino,true);auto& L=G.Here();
    for(int Y:{-12,-7,7,12})for(int X=-14;X<=22;++X)if(G.Quote(Road,{X,Y}).Issue.IsEmpty())G.Build(Road,{X,Y},0,0);
    // The large ones first, they need the room. Whatever finds no lot is put up without asking.
    TArray<int> Kinds;for(int Kind=0;Kind<CountKinds;++Kind)if(Kind!=Hall)Kinds.Add(Kind);Kinds.StableSort([](int A,int B){return Plans[A].Wide*Plans[A].Deep>Plans[B].Wide*Plans[B].Deep;});TestEqual(TEXT("A hundred and eight kinds"),int(CountKinds),108);
    int Forced=0;
    for(int Kind:Kinds)
    {
        FIntPoint At;int Turn=0;if(TideKit::Site(G,Kind,{2,0},At,Turn)&&G.Build(Kind,At,Kind%CountStyles,Turn))continue;
        ++Forced;AddInfo(FString(Plans[Kind].Label)+TEXT(" found no lot"));bool Done=false;
        for(int I=0;I<FMap::Size&&!Done;++I){FTIPlace B;B.Kind=Kind;B.Cell=FMap::Coords(I);bool Free=true;ForCells(B,[&](FIntPoint C){Free&=FMap::Inside(C)&&!L.At(C)&&!L.Node(C)&&Coast(0,Pt(C))>.65;});if(Free){G.Add(L,Kind,B.Cell);Done=true;}}
        TestTrue(FString(Plans[Kind].Label)+TEXT(" stands somewhere"),Done);
    }
    TestTrue(FString::Printf(TEXT("Nearly all of them find a lot of their own, %d do not"),Forced),Forced<=6);
    TideKit::Finish(G);for(auto& B:L.Places){B.Level=1+B.Id%3;B.Budget=B.Id%3;}TideKit::Finish(G);
    TSet<int> Seen;for(const auto& B:L.Places)Seen.Add(B.Kind);for(int Kind=0;Kind<CountKinds;++Kind)TestTrue(FString(Plans[Kind].Label)+TEXT(" is there"),Seen.Contains(Kind));
    TideKit::Until(G,2); // everybody has looked around once: streets, services, medals
    if(!TestTrue(TEXT("The state is valid"),FSim::Valid(G.S))||!TestTrue(TEXT("Saved"),G.Save(Slot)))return false;
    FSim Back;Back.StartGame(2,3,1);Back.OpenAll=true;if(!TestTrue(TEXT("Loaded"),Back.Load(Slot)))return false;
    const auto& M=Back.Here();TestEqual(TEXT("Nothing is missing"),M.Places.Num(),L.Places.Num());
    for(int I=0;I<FMath::Min(M.Places.Num(),L.Places.Num());++I)
    {
        const auto &A=L.Places[I],&B=M.Places[I];TestTrue(FString(Plans[A.Kind].Label)+TEXT(" is the same"),A.Id==B.Id&&A.Kind==B.Kind&&A.Cell==B.Cell&&A.Turn==B.Turn&&A.Level==B.Level&&A.Style==B.Style&&A.Budget==B.Budget&&A.Jobs==B.Jobs&&A.Hours==B.Hours);
        ForCells(B,[&](FIntPoint C){TestTrue(TEXT("Every cell of it knows whose it is"),M.At(C)==&B);});
    }
    TestEqual(TEXT("The same power"),FIntPoint(M.Power,M.Demand),FIntPoint(L.Power,L.Demand));
    // Three days with all of it at work, in both. The first hour in which they part is worth knowing.
    TestEqual(TEXT("What was loaded is what was saved"),TideSave::Parting(G.S,Back.S),FString());
    for(int Hour=0;Hour<16*3;++Hour)
    {
        for(FSim* One:{&G,&Back})One->Progress(60);
        if(const FString Where=TideSave::Parting(G.S,Back.S);!TestTrue(FString::Printf(TEXT("Both go on alike, day %d %s: %s"),G.S.Day,*G.TimeText(),*Where),Where.IsEmpty()))break;
    }
    for(const FSim* One:{&G,&Back})TideKit::Sound(*this,*One,TEXT("Everything, three days later"));
    UGameplayStatics::DeleteGameInSlot(Slot,0);UGameplayStatics::DeleteGameInSlot(Slot+TEXT("_bak"),0);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFormerSavesTest,"TideIsland.Simulation.SaveFromTheResort",TideKit::Flags)
bool FTideFormerSavesTest::RunTest(const FString&)
{
    // Games from the first release: 33 goods, 16 columns in the books, and no word about their version, because it was the default then.
    const FString Slot=TEXT("TideTest_Resort");
    for(bool Works:{false,true})
    {
        FSim G;G.StartGame(1,81,0);TideKit::Until(G,4);auto Old=G.S;Old.Version=0;const int Wallet=Old.Wallet,People=Old.Population();
        for(auto* List:{&Old.Pack,&Old.Discoveries})List->SetNum(33);for(auto& Land:Old.Lands)for(auto* List:{&Land.Stocks,&Land.Pressure,&Land.Prices,&Land.Reserve})if(List->Num())List->SetNum(33);
        auto Column=[](FTIDay& Day){int Rest=0;for(int I=16;I<Day.Flow.Num();++I)Rest+=Day.Flow[I];Day.Flow.SetNum(16);Day.Flow[Events]+=Rest;};for(auto& Day:Old.History)Column(Day);Column(Old.Today);
        Old.Supply=FTISupply();Old.Nation=FTINation();Old.Treasury=FTITreasury();Old.Politics=FTIPolitics();Old.Transit=FTITransit();Old.Trade=FTITrade();Old.Abroad=FTIAbroad();Old.Services=FTIServices();Old.Sea=FTISea();Old.Alarms=FTIAlarms();Old.Aviation=FTIAviation();Old.Cargo.Reset();
        Old.Orders.AddDefaulted_GetRef().Good=Bread;Old.Orders.Last().Qty=3;for(auto& R:Old.Lands[0].People)R.Wish=Juice;
        if(Works){Old.Chapter=8;Old.CommunityProjects[0].Stage=2;Old.CommunityProjects[1].Funded=true;}
        auto* File=NewObject<UIslandSave>();File->State=Old;File->Stamp=TEXT("12/25 21:00");TArray<uint8> Bytes;if(!TestTrue(TEXT("The old file is written"),UGameplayStatics::SaveGameToMemory(File,Bytes)))return false;
        const uint32 Sum=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());Bytes.Append(reinterpret_cast<const uint8*>(&Sum),4);UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
        FSim Back;Back.StartGame(2,3,1);TestFalse(TEXT("It has a line on the page of saves"),FSim::Summary(Slot).IsEmpty());if(!TestTrue(TEXT("A game from the first release can be loaded"),Back.Load(Slot)))return false;
        TestEqual(TEXT("It belongs to the present now"),Back.S.Version,int(Tide::Version));TestEqual(TEXT("Nobody is missing"),Back.S.Population(),People);TestTrue(TEXT("Nor is any money"),Back.S.Wallet>=Wallet);TestTrue(TEXT("It has become a country"),!Back.S.Nation.Name.IsEmpty()&&Back.S.Treasury.Taxes.Num()==CountTaxes&&Back.S.Politics.Faith.Num()==CountFactions);
        for(int Day=5;Day<=8;++Day)TestTrue(TEXT("And time goes on"),TideKit::Until(Back,Day));TideKit::Sound(*this,Back,TEXT("From the resort"));TestTrue(TEXT("It can be saved again"),Back.Save(Slot)&&Back.Load(Slot));
    }
    UGameplayStatics::DeleteGameInSlot(Slot,0);UGameplayStatics::DeleteGameInSlot(Slot+TEXT("_bak"),0);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFormerTownsTest,"TideIsland.World.FormerTowns",TideKit::Flags)
bool FTideFormerTownsTest::RunTest(const FString&)
{
    // The town behind the title of somebody who has no game yet comes with the game and is as old as the first release.
    {FSim G;G.StartGame(1,1,0);if(TestTrue(TEXT("The town of the title can be loaded"),G.Showcase())){const int From=G.S.Day;TestTrue(TEXT("It lives on"),TideKit::Until(G,From+1));AddInfo(FString::Printf(TEXT("Title: day %d, %d people, %d buildings"),G.S.Day,G.S.Population(),G.Here().Places.Num()));}}
    // Whatever towns of earlier versions lie on this computer. There may be none.
    for(const TCHAR* Town:{TEXT("Town6"),TEXT("Town13"),TEXT("Town20"),TEXT("Town27"),TEXT("Town48"),TEXT("Grown"),TEXT("Stories"),TEXT("Community"),TEXT("AllCommunity")})
    {
        const FString Slot=FString(TEXT("TideReview_"))+Town;if(!UGameplayStatics::DoesSaveGameExist(Slot,0))continue;
        FSim G;G.StartGame(1,1,0);if(!TestTrue(FString(Town)+TEXT(" can still be loaded"),G.Load(Slot)))continue;
        const int From=G.S.Day;for(int Day=From+1;Day<=From+3;++Day)TestTrue(FString(Town)+TEXT(" lives on"),TideKit::Until(G,Day)||G.S.Insolvent||G.S.Politics.Lost);TideKit::Sound(*this,G,Town);
        AddInfo(FString::Printf(TEXT("%s: day %d, %d people, %d buildings, wallet %d, dollars %d"),Town,G.S.Day,G.S.Population(),G.Here().Places.Num(),G.S.Wallet*10,G.S.Treasury.Reserves*10));
    }
    return true;
}
#endif
