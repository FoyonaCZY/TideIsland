#include "IslandEconomics.h"
#include "IslandTestKit.h"
#include "IslandOutlook.h"

// Two purses: what lies where, and what happens when one of them is empty.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePursesTest,"TideIsland.Simulation.TreasuryPurses",TideKit::Flags)
bool FTidePursesTest::RunTest(const FString&)
{
    for(int Surrender:{0,60,100})for(int Book=0;Book<CountLedger;++Book)for(int Tens:{1000,-1000,7,-3})
    {
        FSim G;G.StartGame(1,77,0);auto& Q=G.S.Treasury;SetSurrender(G,Surrender);Q.Dust=0;
        const int Wallet=G.S.Wallet,Dollars=Q.Reserves;G.Change(Book,Tens);
        const FString Name=FString::Printf(TEXT("%s %d with %d%% changed at once: "),Accounts[Book],Tens,Surrender);
        const int Here=G.S.Wallet-Wallet;const double There=(Q.Reserves-Dollars+Q.Dust*.001)*CourseOf(G);
        TestTrue(Name+FString::Printf(TEXT("%d here and %.2f there make the whole sum"),Here,There),FMath::Abs(Here+There-Tens)<.02);
        TestEqual(Name+TEXT("the books know the part that stays here"),G.S.Today.Flow[Book],Here);
        const double Share=Book==Guests||Book==Export||Book==Royalty||Book==Online||Book==Transit?1.-Surrender*.01:Book==Aid?1.:Book==Costs?.7:Book==Upkeep?.3:0.;
        TestTrue(Name+TEXT("the right part goes abroad"),FMath::Abs(There-Tens*Share)<=.51);
    }
    // Dollars that come in as dollars.
    for(int Surrender:{0,25,100})
    {
        FSim G;G.StartGame(1,77,0);auto& Q=G.S.Treasury;SetSurrender(G,Surrender);const int Wallet=G.S.Wallet,Dollars=Q.Reserves;
        EarnDollars(G,Export,DollarExport,200);
        TestEqual(FString::Printf(TEXT("%d%% of the exports are changed"),Surrender),FIntPoint(G.S.Wallet-Wallet,Q.Reserves-Dollars),FIntPoint(AtHome(G,200*Surrender/100),200-200*Surrender/100));
    }
    FSim G;G.StartGame(1,77,0);auto& Q=G.S.Treasury;
    SetSurrender(G,130);TestEqual(TEXT("Not more than everything"),Q.Surrender,100);SetSurrender(G,-5);TestEqual(TEXT("Not less than nothing"),Q.Surrender,0);
    // Our money never turns into dollars, and nobody spends what is not there.
    const int Wallet=G.S.Wallet;Q.Reserves=50;
    TestFalse(TEXT("No more dollars can be sold than there are"),SwapDollars(G,51));TestFalse(TEXT("Nor fewer than none"),SwapDollars(G,-10));TestFalse(TEXT("A bill abroad that is too high is not paid"),SpendDollars(G,DollarFuel,51));
    TestEqual(TEXT("Nothing has moved"),FIntPoint(G.S.Wallet,Q.Reserves),FIntPoint(Wallet,50));
    G.OpenAll=true;Q.Reserves=0;FIntPoint At(-99,-99);
    for(int X=-10;X<=18&&At.X<-90;++X)for(int Y=-10;Y<=10&&At.X<-90;++Y)if(G.Quote(Clinic,{X,Y},true).Valid())At={X,Y};
    const int Places=G.Here().Places.Num();TestFalse(TEXT("Without dollars nothing is built that comes by ship"),G.Build(Clinic,At,0,0));
    TestTrue(TEXT("And the state is as before"),G.S.Wallet==Wallet&&Q.Reserves==0&&G.Here().Places.Num()==Places);
    return TideKit::Sound(*this,G,TEXT("Purses"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePassTest,"TideIsland.Simulation.TreasuryPassThrough",TideKit::Flags)
bool FTidePassTest::RunTest(const FString&)
{
    // The same island four times: left alone, with dollars sold, with a broken peg, with higher customs.
    FSim Calm,Sold,Broken,Dear;for(FSim* G:{&Calm,&Sold,&Broken,&Dear}){G->StartGame(1,905,0);for(int D=0;D<8;++D)G->Progress(16*60);G->S.Treasury.Reserves=5000;}
    for(FSim* G:{&Calm,&Sold})SetPeg(*G,false);TestTrue(TEXT("Dollars are sold"),SwapDollars(Sold,400));Broken.S.Treasury.Reserves=-900;SetTax(Dear,TaxCustoms,20);
    for(int D=0;D<7;++D)for(FSim* G:{&Calm,&Sold,&Broken,&Dear})G->Progress(16*60);
    const int P=Calm.S.Treasury.Prices;
    TestTrue(FString::Printf(TEXT("A dearer currency makes the shops cheaper (%d against %d)"),Sold.S.Treasury.Prices,P),Sold.S.Treasury.Prices<P-8);
    TestTrue(FString::Printf(TEXT("Within a week a broken peg is in the prices (%d against %d)"),Broken.S.Treasury.Prices,P),Broken.S.Treasury.Prices>P*105/100);
    for(int D=0;D<21;++D)for(FSim* G:{&Calm,&Sold,&Broken,&Dear})G->Progress(16*60);
    for(FSim* G:{&Calm,&Sold,&Broken,&Dear})
    {
        double Sum=1;for(int I=0;I<CountPushes;++I)Sum+=PushOf(*G,I);
        TestTrue(FString::Printf(TEXT("The causes add up to what happened (%.1f%% against %.1f%%, day %d)"),(Sum-1)*100,Inflation(*G)*100,G->S.Day),FMath::Abs(Sum-1-Inflation(*G))<.012);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePegTest,"TideIsland.Simulation.TreasuryPeg",TideKit::Flags)
bool FTidePegTest::RunTest(const FString&)
{
    // With dollars the course stays where the president put it, without them it breaks on the same evening.
    FSim A,B;A.StartGame(1,905,0);B.StartGame(1,905,0);
    for(FSim* G:{&A,&B})TideKit::Until(*G,1,Dusk-1);
    A.S.Treasury.Reserves=5000;B.S.Treasury.Reserves=0;const int Course=B.S.Treasury.Course,Prices=B.S.Treasury.Prices;
    A.Progress(1);B.Progress(1);
    TestTrue(TEXT("A peg with dollars behind it holds"),A.S.Treasury.Pegged&&A.S.Treasury.Course==Course);
    TestFalse(TEXT("A peg without dollars is gone"),B.S.Treasury.Pegged);
    TestTrue(FString::Printf(TEXT("A dollar costs three tenths more (%d, before %d)"),B.S.Treasury.Course,Course),B.S.Treasury.Course>=Course*13/10-1);
    TestTrue(FString::Printf(TEXT("And prices begin to follow the same evening (%d, before %d, elsewhere %d)"),B.S.Treasury.Prices,Prices,A.S.Treasury.Prices),B.S.Treasury.Prices>Prices+8&&B.S.Treasury.Prices>A.S.Treasury.Prices);
    TestTrue(TEXT("The crisis is counted in days"),B.S.Treasury.Crisis==1&&A.S.Treasury.Crisis==0);
    // Pegging again needs something to defend it with.
    B.S.Treasury.Reserves=299;TestFalse(TEXT("Not with less than three thousand"),SetPeg(B,true));TestFalse(TEXT("It floats on"),B.S.Treasury.Pegged);
    B.S.Treasury.Reserves=300;const int Now=B.S.Treasury.Course;TestTrue(TEXT("With three thousand it can be pegged"),SetPeg(B,true)&&B.S.Treasury.Pegged);TestEqual(TEXT("Where it stands"),B.S.Treasury.Course,Now);
    // Held above its worth a course costs dollars every evening.
    B.S.Treasury.Reserves=20000;B.S.Treasury.Fair=B.S.Treasury.Course*13/10;TideKit::Until(B,B.S.Day+1);
    TestTrue(TEXT("Money leaves a country whose course is a wish"),B.S.Treasury.Last[DollarFlight]<0);
    return TideKit::Sound(*this,A,TEXT("Held"))&&TideKit::Sound(*this,B,TEXT("Broken"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePrintingTest,"TideIsland.Simulation.TreasuryPrinting",TideKit::Flags)
bool FTidePrintingTest::RunTest(const FString&)
{
    // The same country three times: nothing printed, a little, a lot.
    const int Sums[3]={0,3000,12000};int Prices[3]={},Loose[3]={};double Wages[3]={};
    for(int I=0;I<3;++I)
    {
        FSim G;G.StartGame(1,5,0);const int Wallet=G.S.Wallet;
        if(I){TestTrue(TEXT("The press runs"),PrintMoney(G,Sums[I]));TestEqual(TEXT("The money is there at once"),G.S.Wallet-Wallet,Sums[I]);TestEqual(TEXT("And counted"),G.S.Treasury.Printed,Sums[I]);}
        TideKit::Until(G,SeasonDays+1);TestEqual(TEXT("A new quarter counts from zero"),G.S.Treasury.Printed,0);
        TideKit::Until(G,SeasonDays*2);Prices[I]=G.S.Treasury.Prices;Loose[I]=G.S.Treasury.Loose;Wages[I]=RealWage(G,G.Here());
        TideKit::Sound(*this,G,FString::Printf(TEXT("After printing %d"),Sums[I]));
    }
    TestTrue(FString::Printf(TEXT("The more is printed, the dearer life gets: %d, %d, %d"),Prices[0],Prices[1],Prices[2]),Prices[0]+20<Prices[1]&&Prices[1]+60<Prices[2]);
    TestTrue(FString::Printf(TEXT("And the less a day of work buys: %.2f, %.2f, %.2f"),Wages[0],Wages[1],Wages[2]),Wages[0]>Wages[1]&&Wages[1]>Wages[2]);
    TestTrue(TEXT("After four weeks nearly all of it has found its goods"),Loose[2]<Sums[2]/20);
    FSim G;G.StartGame(1,5,0);TestFalse(TEXT("Nothing is not printed"),PrintMoney(G,0));TestFalse(TEXT("Nor less than that"),PrintMoney(G,-50));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideDecisionsTest,"TideIsland.Simulation.TreasuryTaxesAndBudgets",TideKit::Flags)
bool FTideDecisionsTest::RunTest(const FString&)
{
    FSim G;G.StartGame(1,63,0);auto& Q=G.S.Treasury;
    for(int Tax=0;Tax<CountTaxes;++Tax)
    {
        TestTrue(TEXT("A tax can be raised"),SetTax(G,Tax,TaxMost[Tax]+50));TestEqual(FString(TaxNames[Tax])+TEXT(": there is a limit"),TaxOf(G,Tax),TaxMost[Tax]);
        SetTax(G,Tax,-4);TestEqual(FString(TaxNames[Tax])+TEXT(": nobody is paid for paying"),TaxOf(G,Tax),0);
    }
    TestFalse(TEXT("There is no sixth tax"),SetTax(G,CountTaxes,5));TestFalse(TEXT("Nor one before the first"),SetTax(G,-1,5));
    const int Prices=Q.Prices;SetTax(G,TaxCustoms,10);TestEqual(TEXT("Customs are in every price at once"),Q.Prices,Prices+20);SetTax(G,TaxCustoms,0);TestEqual(TEXT("And out of it again"),Q.Prices,Prices);
    SetBudget(G,BudgetHealth,400);TestEqual(TEXT("A budget has a top"),BudgetOf(G,BudgetHealth),150);SetBudget(G,BudgetHealth,0);TestEqual(TEXT("And a bottom"),BudgetOf(G,BudgetHealth),50);TestFalse(TEXT("There is no seventh department"),SetBudget(G,CountBudgets,100));
    // What is decided today is in the books tonight. Three countries that differ in one number each.
    auto Evening=[&](auto&& Decide){FSim One;TideKit::Rich(One,63);TideKit::Put(One,Clinic);for(int I=0;I<6;++I)One.Here().People[I].Balance=5;Decide(One);TideKit::Until(One,2);return One.S.History[0].Flow;};
    const auto Plain=Evening([](FSim&){}),Taxed=Evening([](FSim& One){SetTax(One,TaxIncome,TaxOf(One,TaxIncome)+12);}),Cared=Evening([](FSim& One){SetBudget(One,BudgetWelfare,150);}),Healed=Evening([](FSim& One){SetBudget(One,BudgetHealth,150);}),Paid=Evening([](FSim& One){SetWage(One,40);});
    TestTrue(TEXT("A higher tax brings more"),Taxed[Taxes]>Plain[Taxes]);TestTrue(TEXT("More welfare costs more"),Cared[PublicSpend]<Plain[PublicSpend]);TestTrue(TEXT("Doctors with a bigger budget cost more"),Healed[Upkeep]<Plain[Upkeep]);TestTrue(TEXT("Higher wages cost more"),Paid[Payroll]<Plain[Payroll]);
    TestEqual(TEXT("Wages have nothing to do with the tax"),Taxed[Payroll],Plain[Payroll]);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideNightNumbersTest,"TideIsland.Simulation.TreasuryEveningNumbers",TideKit::Flags)
bool FTideNightNumbersTest::RunTest(const FString&)
{
    // Tonight's forecast knows what the laws cost, and the evening report adds up everything it lists.
    FSim G;TideKit::Rich(G,9);for(int Kind:{Clinic,School,Police,Inn,Kitchen})TideKit::Put(G,Kind);
    G.S.Nation.Stage=4;for(int Law:{LawChild,LawLunch,LawPlastic,LawCare})TestTrue(TEXT("The law is passed"),SetLaw(G,Law,true));
    for(int Day=1;Day<=4;++Day)
    {
        TideKit::Until(G,Day,Dusk-1);int Bill=0;for(int Law=0;Law<CountLaws;++Law)if(LawOn(G,Law))Bill+=LawCost(G,Law);
        const auto Late=Tonight(G);const auto Soon=G.S.Today.Flow;G.Progress(1);const auto& Book=G.S.History[0];
        const int Spent=Soon[Upkeep]+Soon[PublicSpend]-Book.Flow[Upkeep]-Book.Flow[PublicSpend];
        TestTrue(FString::Printf(TEXT("Day %d: laws for %d are part of the forecast (%d said, %d paid)"),Day,Bill,Late.Upkeep,Spent),Bill>0&&FMath::Abs(Spent-Late.Upkeep)<=2);
        int Listed=0;for(int I=0;I<CountLedger;++I)if(I!=Construction&&I!=DebtIn&&I!=DebtOut&&I!=Swapped)Listed+=Book.Flow[I];
        TestEqual(FString::Printf(TEXT("Day %d: the result has taxes and public spending in it"),Day),Book.OperatingNet(),Listed);
    }
    return TideKit::Sound(*this,G,TEXT("Four evenings"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFuelTest,"TideIsland.Simulation.TreasuryFuel",TideKit::Flags)
bool FTideFuelTest::RunTest(const FString&)
{
    // The diesel plant lives on dollars. No dollars, no light.
    FSim G;TideKit::Rich(G,31);StateRuns(G);auto& L=G.Here();if(!TestTrue(TEXT("There is a plant"),TideKit::Put(G,Diesel)>0))return false;
    TideKit::Until(G,2);const int Bright=L.Power;TestTrue(TEXT("It runs"),!G.S.Treasury.Dry&&G.S.Treasury.Last[DollarFuel]<0);
    TideKit::Until(G,2,Dusk-1);L.Stocks[Fuel]=0;G.S.Treasury.Reserves=0;G.Progress(1);
    TestTrue(FString::Printf(TEXT("Without dollars it stands still (%d, before %d)"),L.Power,Bright),G.S.Treasury.Dry&&L.Power<=Bright-160);
    TideKit::Until(G,3,Dusk-1);G.S.Treasury.Reserves=0;L.Stocks[Fuel]=500;G.Progress(1);TestFalse(TEXT("Oil in the own store will do"),G.S.Treasury.Dry);
    TideKit::Until(G,4,Dusk-1);G.S.Treasury.Reserves=0;L.Stocks[Fuel]=0;L.Visitors=0;G.S.Economy.Ships=true;for(int& Keep:G.S.Trade.Keep)Keep=-1;G.Progress(1);TestTrue(TEXT("Dark again"),G.S.Treasury.Dry);
    TideKit::Until(G,5,Dusk-1);G.S.Treasury.Reserves=4000;G.Progress(1);TestTrue(TEXT("With dollars the lights come back"),!G.S.Treasury.Dry&&L.Power>=160);
    return TideKit::Sound(*this,G,TEXT("Fuel"));
}
#endif
