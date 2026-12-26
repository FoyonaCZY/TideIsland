#include "IslandTestKit.h"
#include "IslandServices.h"
#include "Kismet/GameplayStatics.h"

// Laws, demands, a campaign, and the evening on which the votes are counted.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
namespace TidePolitics
{
// What people think of the president, all six groups alike.
static void Opinion(FSim& G,int Faith,int Mood)
{
    for(int& F:G.S.Politics.Faith)F=Faith;for(auto& L:G.S.Lands)for(auto& R:L.People)R.Mood=Mood;
}
static FTIDemand Wish(const FSim& G,int Kind,int Target,int Many,int Days,bool Promised=false)
{
    FTIDemand D;D.Id=G.S.Next;D.Faction=Workers;D.Kind=Kind;D.Target=Target;D.Many=Many;D.Since=G.S.Day;D.Due=G.S.Day+Days;D.Promised=Promised;return D;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideLawsTest,"TideIsland.Simulation.PoliticsLaws",TideKit::Flags)
bool FTideLawsTest::RunTest(const FString&)
{
    for(int Law=0;Law<CountLaws;++Law)
    {
        const FString Name=FString(Laws[Law].Name)+TEXT(": ");FSim G;TideKit::Rich(G,7);TidePolitics::Opinion(G,50,60);
        if(Laws[Law].From>1){G.S.Nation.Stage=Laws[Law].From-1;TestFalse(Name+TEXT("the country is too young for it"),SetLaw(G,Law,true));TestFalse(Name+TEXT("so it is not in force"),LawOn(G,Law));}
        G.S.Nation.Stage=Laws[Law].From;TestTrue(Name+TEXT("nothing stands against it"),LawIssue(G,Law).IsEmpty());TestTrue(Name+TEXT("passed"),SetLaw(G,Law,true)&&LawOn(G,Law));
        for(int F=0;F<CountFactions;++F)TestEqual(Name+FactionNames[F]+TEXT(" have an opinion"),FaithOf(G,F),50+Laws[Law].Likes[F]/2);
        TestEqual(Name+TEXT("it costs what it costs for everybody who lives here"),LawCost(G,Law),FMath::DivideAndRoundUp(Laws[Law].Daily*G.S.Population(),10));
        // It stays for three days, then it can go again, and everybody thinks the opposite.
        TestFalse(Name+TEXT("not back on the same day"),SetLaw(G,Law,false));TestTrue(Name+TEXT("still in force"),LawOn(G,Law));G.S.Day+=3;TidePolitics::Opinion(G,50,60);
        TestTrue(Name+TEXT("repealed"),SetLaw(G,Law,false)&&!LawOn(G,Law));for(int F=0;F<CountFactions;++F)TestEqual(Name+TEXT("the other way round"),FaithOf(G,F),50-Laws[Law].Likes[F]/2);
    }
    // Room for two in a young country, one more per stage and one for the Capitol.
    FSim G;TideKit::Rich(G,7);TestEqual(TEXT("Room for two laws"),LawRoom(G),2);
    TestTrue(TEXT("Two of them"),SetLaw(G,LawLunch,true)&&SetLaw(G,LawChild,true));const FTIPolitics Before=G.S.Politics;
    TestFalse(TEXT("There is no room for a third"),SetLaw(G,LawPlastic,true));TestTrue(TEXT("And nobody heard of it"),G.S.Politics.Laws==Before.Laws&&G.S.Politics.Faith==Before.Faith);
    G.S.Nation.Stage=3;TestEqual(TEXT("A grown country has room for four"),LawRoom(G),4);if(TideKit::Put(G,Capitol))TestEqual(TEXT("And one more under a dome"),LawRoom(G),5);
    TestTrue(TEXT("Now it fits"),SetLaw(G,LawPlastic,true));
    TestTrue(TEXT("Nobody comes in"),SetLaw(G,LawClosed,true));TestFalse(TEXT("So nobody can be picked either"),SetLaw(G,LawSkilled,true));
    TestFalse(TEXT("There is no such law"),SetLaw(G,CountLaws,true));
    // The bill comes in the evening.
    G.StartGame(1,7,0);TestTrue(TEXT("School lunch"),SetLaw(G,LawLunch,true));TideKit::Until(G,1,Dusk-1);const int Cost=LawCost(G,LawLunch),Welfare=LeviesTonight(G).Public,Was=G.S.Today.Flow[PublicSpend];G.Progress(1);
    TestEqual(TEXT("It is paid for in the evening"),Was-G.S.History[0].Flow[PublicSpend],Cost+Welfare);
    // What a law forbids is forbidden.
    TideKit::Rich(G,7);G.S.Nation.Stage=4;TestFalse(TEXT("No casino without a law"),G.Quote(Casino,{4,0}).Issue.IsEmpty());SetLaw(G,LawSkyline,true);TestFalse(TEXT("No towers under this one"),G.Quote(HighRise,{4,0}).Issue.IsEmpty());
    FIntPoint At;int Turn=0;SetLaw(G,LawCasino,true);TestTrue(TEXT("With the law there is a place for it"),TideKit::Site(G,Casino,{2,0},At,Turn));
    SetLaw(G,LawFreePort,true);SetTax(G,TaxCustoms,20);TestEqual(TEXT("In a free port there are no customs"),TaxOf(G,TaxCustoms),0);
    return TideKit::Sound(*this,G,TEXT("Laws"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideDemandsTest,"TideIsland.Simulation.PoliticsDemands",TideKit::Flags)
bool FTideDemandsTest::RunTest(const FString&)
{
    // Kept or broken, asked for or promised: what a promise from the campaign weighs, and that nothing is counted twice.
    for(bool Promised:{false,true})
    {
        FSim G;TideKit::Rich(G,19);TidePolitics::Opinion(G,50,60);auto& Q=G.S.Politics;Q.NextDemand=99;
        Q.Demands={TidePolitics::Wish(G,DemandTax,TaxIncome,6,5,Promised)};SetTax(G,TaxIncome,20);TideKit::Until(G,1,9*60);
        TestTrue(TEXT("Not done yet"),Q.Demands.Num()==1&&Q.Met==0);SetTax(G,TaxIncome,6);G.Progress(60);
        TestTrue(TEXT("Done, and off the list within the hour"),Q.Demands.IsEmpty()&&Q.Met==1&&Q.Broken==0);TestEqual(TEXT("That is what it is worth"),FaithOf(G,Workers),Promised?63:59);
        TideKit::Until(G,1,14*60);TestEqual(TEXT("Once"),FaithOf(G,Workers),Promised?63:59);
        // The same again, and nobody does anything.
        TidePolitics::Opinion(G,50,60);SetTax(G,TaxIncome,20);Q.Demands={TidePolitics::Wish(G,DemandTax,TaxIncome,6,2,Promised)};const int Due=Q.Demands[0].Due;
        TideKit::Until(G,Due,Dusk-1);TestTrue(TEXT("On the last day there is still time"),Q.Demands.Num()==1&&Q.Broken==0);TidePolitics::Opinion(G,50,60);
        const FSim Eve=G;TideKit::Until(G,Due+1);TestTrue(TEXT("The morning after it is broken"),Q.Demands.IsEmpty()&&Q.Broken==1&&Q.Met==1);
        FSim Calm=Eve;Calm.S.Politics.Demands.Reset();TideKit::Until(Calm,Due+1);TestEqual(TEXT("And that is what it costs"),FaithOf(G,Workers)-FaithOf(Calm,Workers),Promised?-17:-8);
        TideKit::Sound(*this,G,TEXT("Demands"));
    }
    // Every kind of demand is measured against the country.
    FSim G;TideKit::Rich(G,19);G.S.Nation.Stage=2;
    TestFalse(TEXT("No clinic yet"),DemandDone(G,TidePolitics::Wish(G,DemandBuild,Clinic,1,5)));TideKit::Put(G,Clinic);TestTrue(TEXT("There it stands"),DemandDone(G,TidePolitics::Wish(G,DemandBuild,Clinic,1,5)));TestFalse(TEXT("One is not two"),DemandDone(G,TidePolitics::Wish(G,DemandBuild,Clinic,2,5)));
    TestFalse(TEXT("The law is missing"),DemandDone(G,TidePolitics::Wish(G,DemandLaw,LawReserve,1,5)));SetLaw(G,LawReserve,true);TestTrue(TEXT("And passed"),DemandDone(G,TidePolitics::Wish(G,DemandLaw,LawReserve,1,5)));
    G.S.Transit.Stock=69;TestFalse(TEXT("Too few fish"),DemandDone(G,TidePolitics::Wish(G,DemandNumber,MeasureFish,70,5)));G.S.Transit.Stock=70;TestTrue(TEXT("Enough of them"),DemandDone(G,TidePolitics::Wish(G,DemandNumber,MeasureFish,70,5)));
    for(auto& R:G.Here().People)R.Work=0;TestFalse(TEXT("Everybody without work is too many"),DemandDone(G,TidePolitics::Wish(G,DemandNumber,MeasureJobless,5,5)));
    // Left alone they come by themselves, never more than three at a time, and all of them can be met.
    G.StartGame(1,23,0);int Most=0,Seen=0,Last=0;for(int Day=2;Day<=40;++Day){TideKit::Until(G,Day);int Open=0;for(const auto& D:G.S.Politics.Demands){Open+=!D.Promised;Seen+=D.Id>Last;Last=FMath::Max(Last,D.Id);TestTrue(TEXT("Nobody asks for what is locked"),D.Kind!=DemandBuild||!G.Locked(D.Target));TestTrue(TEXT("There is time for it"),D.Due>=D.Since+5);}Most=FMath::Max(Most,Open);}
    TestTrue(FString::Printf(TEXT("%d demands in forty days, %d at a time"),Seen,Most),Seen>=5&&Most<=3);
    return TideKit::Sound(*this,G,TEXT("Forty days"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideElectionTest,"TideIsland.Simulation.PoliticsElection",TideKit::Flags)
bool FTideElectionTest::RunTest(const FString&)
{
    const FString Slot=TEXT("TideTest_Campaign");
    FSim G;TideKit::Rich(G,41);auto& Q=G.S.Politics;const int Vote=Q.NextVote;TestEqual(TEXT("After four quarters there is an election"),Vote,SeasonDays*4);
    TideKit::Until(G,Vote-CampaignDays-1);TestFalse(TEXT("Four days before nobody talks about it"),Campaigning(G));
    TideKit::Until(G,Vote-CampaignDays);if(!TestTrue(TEXT("Three days before everybody does"),Campaigning(G)&&Q.Offers.Num()>MostPromises))return false;
    TestTrue(TEXT("The game keeps the morning of the campaign"),G.Save(Slot));
    // Three promises, no fourth. Taking one back leaves room for another.
    TidePolitics::Opinion(G,50,60);const int First=Q.Offers[0].Faction;
    for(int I=0;I<MostPromises;++I)TestTrue(TEXT("Promised"),Promise(G,I,true));TestEqual(TEXT("They like to hear it"),FaithOf(G,First),56);TestFalse(TEXT("No fourth one"),Promise(G,MostPromises,true));TestFalse(TEXT("Not the same twice"),Promise(G,0,true));
    TestTrue(TEXT("Taken back"),Promise(G,0,false));TestEqual(TEXT("With what it gained"),FaithOf(G,First),50);TestTrue(TEXT("Something else instead"),Promise(G,MostPromises,true));TestFalse(TEXT("There is no such offer"),Promise(G,99,true));
    // Won: the promises are on the list, with four weeks to keep them.
    FSim Won=G;TideKit::Until(Won,Vote,20*60-1);TidePolitics::Opinion(Won,90,90);const auto Chosen=Won.S.Politics.Chosen;const auto Offers=Won.S.Politics.Offers;Won.S.Politics.Demands.Reset();Won.Progress(1);
    TestTrue(FString::Printf(TEXT("A country that is well has us again (%d%%)"),Won.S.Politics.Vote),!Won.S.Politics.Lost&&Won.S.Politics.Terms==1&&Won.S.Politics.Vote>=50&&Won.S.Politics.VoteDay==Vote);
    int Kept=0;for(int I=0;I<Offers.Num();++I)if(Chosen&1<<I)for(const auto& D:Won.S.Politics.Demands)Kept+=D.Promised&&D.Line==Offers[I].Line&&D.Due==Vote+28;TestEqual(TEXT("All three promises are on the list"),Kept,MostPromises);
    TestTrue(TEXT("The campaign is over"),!Campaigning(Won)&&Won.S.Politics.NextVote==Vote+SeasonDays*4);TestTrue(TEXT("And life goes on"),TideKit::Until(Won,Vote+1));TideKit::Sound(*this,Won,TEXT("Won"));
    // Lost: the clock stands still, whatever is tried.
    TideKit::Until(G,Vote,20*60-1);TidePolitics::Opinion(G,5,10);G.Progress(1);TestTrue(FString::Printf(TEXT("An angry country does not (%d%%)"),Q.Vote),Q.Lost&&Q.Vote<50&&Q.Terms==0);
    const FTISession Then=G.S;for(int Minutes:{1,60,24*60})G.Progress(Minutes);TestTrue(TEXT("The clock stands still"),G.S.Day==Vote&&G.S.Minute==20*60&&G.S.Wallet==Then.Wallet);TideKit::Sound(*this,G,TEXT("Lost"));
    // The save from the campaign brings everything back, and this time it can be won.
    if(!TestTrue(TEXT("The campaign can be loaded"),G.Load(Slot)))return false;
    TestTrue(TEXT("It is the morning of the campaign"),!Q.Lost&&G.S.Day==Vote-CampaignDays&&Campaigning(G)&&Q.Chosen==0&&Q.VoteDay==0);TestTrue(TEXT("Something can be promised"),Promise(G,0,true));
    TestTrue(TEXT("The clock runs"),TideKit::Until(G,Vote,20*60-1));TidePolitics::Opinion(G,90,90);G.Progress(1);TestTrue(TEXT("And the second try is a good one"),!Q.Lost&&Q.Terms==1);
    UGameplayStatics::DeleteGameInSlot(Slot,0);UGameplayStatics::DeleteGameInSlot(Slot+TEXT("_bak"),0);return TideKit::Sound(*this,G,TEXT("Won at last"));
}
#endif
