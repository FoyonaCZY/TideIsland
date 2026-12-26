#include "IslandEconomics.h"
#include "IslandCompany.h"
#include "IslandOutlook.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
using namespace Tide;
constexpr EAutomationTestFlags NationFlags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter;
bool Site(const FSim& G,int Kind,FIntPoint& At,int& Turn)
{
    for(int R=0;R<30;++R)for(int X=-R;X<=R;++X)for(int Y=-R;Y<=R;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)for(int T=0;T<4;++T)if(G.Quote(Kind,{X+2,Y+2},true,T).Valid()){At={X+2,Y+2};Turn=T;return true;}
    return false;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideNationLots,"TideIsland.Nation.LargeLots",NationFlags)
bool FTideNationLots::RunTest(const FString&)
{
    FSim G;G.StartGame(1,31);G.OpenAll=true;G.Change(Grants,400000);G.S.Treasury.Reserves=100000;auto& L=G.Here();
    for(int Turn=0;Turn<4;++Turn)
    {
        FCells Lot;CellsOf(Airport,{0,0},Turn,Lot);TestEqual(TEXT("An airport takes thirty cells"),Lot.Num(),30);TestTrue(TEXT("The first of them is in the front row"),Lot.Contains(FIntPoint(0,0)));
        FTIPlace B;B.Kind=Airport;B.Turn=Turn;int Hit=0;for(int X=-12;X<=12;++X)for(int Y=-12;Y<=12;++Y){const bool In=Covering(B,{X,Y});Hit+=In;TestEqual(TEXT("Covering agrees with the list"),In,Lot.Contains(FIntPoint(X,Y)));}
        TestEqual(TEXT("Nothing else is covered"),Hit,30);FVector2D Sum(0,0);for(const auto& P:Lot)Sum+=Pt(P);TestTrue(TEXT("The middle is in the middle"),MiddleOf(B).Equals(Sum/30.,1.e-6));
    }
    for(int Kind:{Hospital,Stadium,CargoPort,CruisePier,Airport,Desal,Overwater})
    {
        FIntPoint At;int Turn=0;if(!TestTrue(FString::Printf(TEXT("There is room for %s"),Plans[Kind].Label),Site(G,Kind,At,Turn)))continue;
        const int Before=L.Places.Num();TestTrue(FString(Plans[Kind].Label)+TEXT(" can be built"),G.Build(Kind,At,0,Turn));if(L.Places.Num()==Before)continue;
        const auto B=L.Places.Last();ForCells(B,[&](FIntPoint P){TestEqual(TEXT("Every cell knows the building"),L.At(P)?L.At(P)->Id:0,B.Id);if(Plans[Kind].Site==OnAny)TestTrue(TEXT("The airport stands on land"),Coast(0,Pt(P))>.65);});
        TestFalse(TEXT("Nobody builds on top of it"),G.Quote(Home,At,true).Valid());
        if(Kind==Hospital||Kind==Airport){double High=-1.e6,Low=1.e6;ForCells(B,[&](FIntPoint P){const double Z=Ground(0,Pt(P));High=FMath::Max(High,Z);Low=FMath::Min(Low,Z);});TestTrue(FString::Printf(TEXT("%s stands on level ground (%.1f)"),Plans[Kind].Label,High-Low),High-Low<3.);}
        const FIntPoint Door=G.Map().Approach(B.Cell,{2,2});TestTrue(TEXT("Somebody can walk up to it"),G.Map().Walk(Door)&&Range(Door,B.Cell)<=4);
    }
    // A cell of sea becomes land for good.
    FIntPoint At;int Turn=0;TestTrue(TEXT("There is sea to fill"),Site(G,Landfill,At,Turn));const double Was=Coast(0,Pt(At));TestTrue(TEXT("Filling starts"),G.Build(Landfill,At,0,0));
    for(int I=0;I<60&&L.Filled.IsEmpty();++I)G.Progress(60);
    TestTrue(FString::Printf(TEXT("The sea is land now (%.2f to %.2f)"),Was,Coast(0,Pt(At))),L.Filled.Contains(At)&&Coast(0,Pt(At))>.9&&!L.At(At));
    TestTrue(TEXT("One can build there"),G.Quote(Garden,At,true).Issue.IsEmpty());TestTrue(TEXT("The state is valid"),FSim::Valid(G.S));
    G.StartGame(1,31);TestTrue(TEXT("A new country has its old shore back"),Coast(0,Pt(At))<.65);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideNationMoney,"TideIsland.Nation.TwoPurses",NationFlags)
bool FTideNationMoney::RunTest(const FString&)
{
    FSim G;G.StartGame(1,77);auto& S=G.S;auto& Q=S.Treasury;
    TestEqual(TEXT("Sixty thousand to begin with"),S.Wallet,6000);TestEqual(TEXT("And ten thousand dollars"),Q.Reserves,1300);
    TestEqual(TEXT("Every sum lies in one purse only: sixty percent of it here"),Q.Surrender,60);
    int W=S.Wallet,D=Q.Reserves;EarnDollars(G,Export,DollarExport,100);TestEqual(TEXT("Of a thousand dollars six hundred become ours"),S.Wallet-W,480);TestEqual(TEXT("And four hundred stay dollars"),Q.Reserves-D,40);
    W=S.Wallet;D=Q.Reserves;TestTrue(TEXT("Spending works"),SpendDollars(G,DollarFuel,50));TestEqual(TEXT("Only the dollars pay"),FIntPoint(W-S.Wallet,D-Q.Reserves),FIntPoint(0,50));
    W=S.Wallet;D=Q.Reserves;G.Change(Lease,500);TestEqual(TEXT("Rent stays at home"),FIntPoint(S.Wallet-W,Q.Reserves-D),FIntPoint(500,0));
    W=S.Wallet;D=Q.Reserves;Q.Dust=0;G.Change(Tide::Guests,800);TestEqual(TEXT("What visitors pay is shared out as well"),FIntPoint(S.Wallet-W,Q.Reserves-D),FIntPoint(480,40));
    W=S.Wallet;D=Q.Reserves;TestTrue(TEXT("Dollars can be sold"),SwapDollars(G,100));TestEqual(TEXT("At the course"),FIntPoint(S.Wallet-W,D-Q.Reserves),FIntPoint(800,100));
    SetPeg(G,false);const int C0=Q.Course;TestTrue(TEXT("With a floating course that makes our money dearer"),SwapDollars(G,200)&&Q.Course<C0);SetPeg(G,true);
    Q.Reserves=10;TestFalse(TEXT("Nobody lends dollars"),SpendDollars(G,DollarFuel,50));TestEqual(TEXT("And nothing has moved"),Q.Reserves,10);
    {
        // A building is paid out of both, and taking it back returns both.
        G.StartGame(1,77);W=S.Wallet;D=Q.Reserves;FIntPoint At;int Turn=0;TestTrue(TEXT("Room for a house"),Site(G,Home,At,Turn));const auto Bill=G.Quote(Home,At,false,Turn);TestTrue(TEXT("Something of a house comes by ship"),Bill.Dollars>0);
        TestTrue(TEXT("It is built"),G.Build(Home,At,0,Turn));TestEqual(TEXT("Both purses have paid"),FIntPoint(W-S.Wallet,D-Q.Reserves),FIntPoint(Bill.Price,Bill.Dollars));TestTrue(TEXT("And get it back"),G.Undo()&&S.Wallet==W&&Q.Reserves==D);
    }
    // Printing: rich today, dearer later.
    FSim A,B;A.StartGame(1,5);B.StartGame(1,5);PrintMoney(A,8000);const int Rich=A.S.Wallet-B.S.Wallet;TestEqual(TEXT("New money is there at once"),Rich,8000);
    for(int I=0;I<14;++I)for(FSim* One:{&A,&B})One->Progress(16*60);
    TestTrue(FString::Printf(TEXT("Prices rise where money is printed (%d against %d)"),A.S.Treasury.Prices,B.S.Treasury.Prices),A.S.Treasury.Prices>B.S.Treasury.Prices+60);
    // A peg without dollars does not hold.
    B.S.Treasury.Reserves=-900;const int Course=B.S.Treasury.Course;B.Progress(16*60);TestTrue(TEXT("Without dollars the peg breaks"),!B.S.Treasury.Pegged&&B.S.Treasury.Course>Course*5/4);
    TestTrue(TEXT("Valid afterwards"),FSim::Valid(A.S)&&FSim::Valid(B.S));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideNationBooks,"TideIsland.Nation.TheForecastComesTrue",NationFlags)
bool FTideNationBooks::RunTest(const FString&)
{
    // What the budget page says about tonight is what happens tonight.
    FSim G;G.StartGame(1,9);StateRuns(G);G.OpenAll=true;G.Change(Grants,60000);for(int Kind:{Clinic,School,CoconutGrove,Bazaar,Inn,Police}){FIntPoint At;int Turn=0;if(Site(G,Kind,At,Turn))G.Build(Kind,At,0,Turn);}
    for(int Day=0;Day<9;++Day)
    {
        SetTax(G,TaxIncome,5+Day*4);SetTax(G,TaxHouse,4+Day);SetBudget(G,BudgetHealth,60+Day*10);
        while(G.S.Minute<21*60+55)G.Progress(5);
        const auto Late=Tonight(G);auto Sum=[](const FTIDay& Day0,std::initializer_list<int> Ids){int N=0;for(int Id:Ids)N+=Day0.Flow[Id];return N;};
        const int Payroll0=G.S.Today.Flow[Payroll],Upkeep0=G.S.Today.Flow[Upkeep],Public0=G.S.Today.Flow[PublicSpend],Lease0=G.S.Today.Flow[Lease],Taxes0=G.S.Today.Flow[Taxes];
        G.Progress(5);const auto& Book=G.S.History[0];
        TestEqual(FString::Printf(TEXT("Wages, day %d"),Day+1),-(Book.Flow[Payroll]-Payroll0),Late.Wages);
        TestTrue(FString::Printf(TEXT("Upkeep, day %d (%d against %d)"),Day+1,-(Sum(Book,{Upkeep,PublicSpend})-Upkeep0-Public0),Late.Upkeep),FMath::Abs(-(Sum(Book,{Upkeep,PublicSpend})-Upkeep0-Public0)-Late.Upkeep)<=2);
        TestTrue(FString::Printf(TEXT("Rent and taxes, day %d (%d against %d)"),Day+1,Sum(Book,{Lease,Taxes})-Lease0-Taxes0,Late.Rent),FMath::Abs(Sum(Book,{Lease,Taxes})-Lease0-Taxes0-Late.Rent)<=6);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideNationStart,"TideIsland.Nation.TheFirstWeek",NationFlags)
bool FTideNationStart::RunTest(const FString&)
{
    FSim G;G.StartGame(1,487);const auto& S=G.S;const auto& L=G.Here();
    TestEqual(TEXT("Twenty-four people"),L.People.Num(),24);TestEqual(TEXT("Rank 37 of forty"),S.Company.Rank,37);TestTrue(TEXT("Water and light for everybody"),L.Thirst==0&&L.Demand<=L.Power);
    for(const auto& R:L.People){TestTrue(TEXT("Everybody has a bed"),L.ById(R.Home)!=nullptr);TestTrue(TEXT("And a name from the islands"),R.Name.Len()>0&&R.Name.Len()<=6);}
    AddInfo(FString::Printf(TEXT("thrive %d, open posts %d"),S.Nation.Thrive,L.Jobs()));
    // Doing nothing is no catastrophe in the first week, but it is no plan either.
    for(int Day=0;Day<7;++Day)G.Progress(16*60);
    TestTrue(FString::Printf(TEXT("Still solvent after a week of nothing (%d)"),S.Wallet),S.Wallet>3000&&!S.Insolvent);TestTrue(FString::Printf(TEXT("People eat (%d hungry)"),L.People.FilterByPredicate([](const auto& R){return R.Hunger<38;}).Num()),L.People.FilterByPredicate([](const auto& R){return R.Hunger<38;}).Num()<5);
    TestTrue(FString::Printf(TEXT("A country that makes little pays abroad (%d left)"),S.Treasury.Reserves),S.History.ContainsByPredicate([](const auto& D){return D.DollarsOut>0;}));AddInfo(FString::Printf(TEXT("after a week: %d people, mood %d, wallet %d, dollars %d, thrive %d"),L.People.Num(),L.Happy(),S.Wallet*10,S.Treasury.Reserves*10,S.Nation.Thrive));
    return true;
}
#endif
