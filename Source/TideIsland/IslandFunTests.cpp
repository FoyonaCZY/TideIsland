#include "IslandEconomics.h"
#include "IslandSim.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "HarborAdvice.h"
#include "HarborHUD.h"
#include "IslandAbroad.h"
#include "IslandAffairs.h"
#include "IslandGroup.h"
#include "IslandGuide.h"
#include "HarborTerms.h"
#include "HarborTasks.h"
#include "HarborShops.h"
#include "IslandModules.h"
#include "IslandPhoto.h"
#include "IslandSea.h"
#include "IslandStamps.h"
#include "IslandTeam.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "IslandWorld.h"
#include "Misc/AutomationTest.h"

using namespace Tide;
namespace
{
constexpr EAutomationTestFlags FunFlags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter;
constexpr int DayMinutes=Dusk-DayStart;
bool Raise(FSim& G,int Kind)
{
    // Anywhere it is allowed to stand, finished at once
    auto& L=G.S.Lands[0];for(int R=0;R<30;++R)for(int X=-R;X<=R;++X)for(int Y=-R;Y<=R;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R)for(int T=0;T<4;++T)
    {
        const FIntPoint At(X+2,Y+2);if(!G.Quote(Kind,At,true,T).Valid()||!G.Build(Kind,At,0,T))continue;L.Places.Last().Hours=0;G.Rebuild(L);return true;
    }
    return false;
}
void Town(FSim& G,int People=90)
{
    G.StartGame(1,4711);G.OpenAll=true;G.Change(Grants,300000);G.S.Treasury.Reserves=9000;auto& L=G.S.Lands[0];for(int I=0;I<40&&L.Housing()<People+16;++I)if(!Raise(G,Apt))break;
    G.Change(Grants,90000-G.S.Wallet);G.S.Treasury.Reserves=9000;Settle(G,L,People-L.People.Num());G.S.Chapter=9;G.S.Guide.Led=false;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideAffairsTest,"TideIsland.Nation.Affairs",FunFlags)
bool FTideAffairsTest::RunTest(const FString&)
{
    const auto& All=Affairs();TestTrue(TEXT("There are plenty of them"),All.Num()>=20);TSet<FString> Heads_;
    for(int I=0;I<All.Num();++I)
    {
        const auto& Q=All[I];Heads_.Add(Q.Title);TestTrue(FString(Q.Title)+TEXT(": two or three answers"),Q.Answers.Num()==2||Q.Answers.Num()==3);TestTrue(FString(Q.Title)+TEXT(": a title of at most five characters"),FCString::Strlen(Q.Title)<=5);
        bool Free=false;
        for(int A=0;A<Q.Answers.Num();++A)
        {
            const auto& One=Q.Answers[A];TestTrue(FString(Q.Title)+TEXT(": it is told how it went"),One.Well&&(One.Odds==100||One.Badly));bool Costs=false;for(const auto& Gain:One.Gains)Costs|=Gain.N<0&&(Gain.What==GainYuan||Gain.What==GainDollars||Gain.What==GainGoods)||Gain.What==GainPeople;Free|=!Costs;
            FSim G;Town(G);G.S.Lands[0].Stocks[Fish]=99;G.S.Event=I;G.S.Affairs.Until=G.S.Day+2;const int Wallet=G.S.Wallet,Dollars=G.S.Treasury.Reserves,People=G.S.Population(),Papers=G.S.Press.Stories.Num();
            TestTrue(FString(Q.Title)+TEXT(": can be answered"),Decide(G,A));TestFalse(FString(Q.Title)+TEXT(": but only once"),Decide(G,A));
            int Yuan=0,Usd=0,Heads=0;for(const auto& Gain:G.S.Affairs.Lucky?One.Gains:One.Otherwise){Yuan+=Gain.What==GainYuan?Gain.N:0;Usd+=Gain.What==GainDollars?Gain.N:0;Heads+=Gain.What==GainPeople?Gain.N:0;}
            TestEqual(FString(Q.Title)+TEXT(": the purse moved by what was said"),G.S.Wallet-Wallet,Yuan);TestEqual(FString(Q.Title)+TEXT(": so did the dollars"),G.S.Treasury.Reserves-Dollars,Usd);TestEqual(FString(Q.Title)+TEXT(": and the people"),G.S.Population()-People,Heads);
            TestTrue(FString(Q.Title)+TEXT(": it is in the paper"),G.S.Press.Stories.Num()>Papers);TestTrue(TEXT("Still a valid state"),FSim::Valid(G.S));
        }
        TestTrue(FString(Q.Title)+TEXT(": somebody without money has a way out"),Free);
    }
    TestEqual(TEXT("No title twice"),Heads_.Num(),All.Num());
    // They come by themselves, wait two days and go
    FSim G;Town(G);int Came=0,Longest=0,Here=0;for(int D=0;D<60;++D){G.Progress(DayMinutes);const bool On=AffairNow(G)!=nullptr;Here=On?Here+1:0;Came+=Here==1;Longest=FMath::Max(Longest,Here);if(G.S.Politics.Lost||G.S.Insolvent)break;}
    TestTrue(FString::Printf(TEXT("Somebody comes every week or so: %d in 60 days"),Came),Came>=6&&Came<=16);TestTrue(TEXT("Nobody waits for ever"),Longest<=3);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideTeamTest,"TideIsland.Nation.Team",FunFlags)
bool FTideTeamTest::RunTest(const FString&)
{
    FSim G;Town(G,120);TestTrue(TEXT("A team can be founded"),FoundTeam(G));TestFalse(TEXT("Once"),FoundTeam(G));const auto& T=G.S.Team;TestEqual(TEXT("Seven people"),T.Squad.Num(),int(SquadSize));
    TSet<int> Who;for(const auto& Q:T.Squad){Who.Add(Q.Person);TestTrue(TEXT("They live here"),G.S.Lands[0].Person(Q.Person)!=nullptr);}TestEqual(TEXT("Seven different ones"),Who.Num(),int(SquadSize));
    const int Out=T.Squad[2].Person;TestTrue(TEXT("Somebody can be replaced"),SwapPlayer(G,2));TestTrue(TEXT("By somebody else"),T.Squad[2].Person!=Out);
    TSet<int> Met;for(int R=0;R<CupRounds-1;++R)Met.Add(RivalOf(G,R));TestEqual(TEXT("Everybody is met once"),Met.Num(),int(CountCountries));TestFalse(TEXT("Not against nobody"),Met.Contains(-1));
    {
        // Three days of the dear training, for those who are still here afterwards. This town has nothing to eat, people leave it
        TMap<int,int> Then;for(const auto& Q:T.Squad)Then.Add(Q.Person,Q.Power+Q.Speed+Q.Touch);FSim Later=G;Later.S.Team.Budget=3;Later.Progress(DayMinutes*3);
        int Better=0,Same=0;for(const auto& Q:Later.S.Team.Squad)if(const int* Was=Then.Find(Q.Person)){++Same;Better+=Q.Power+Q.Speed+Q.Touch>*Was;}TestTrue(FString::Printf(TEXT("Training helps: %d of %d are better"),Better,Same),Same>2&&Better==Same);
    }
    G.S.Team.Budget=3;int Played=0;bool Final=false;
    for(int D=0;D<70&&T.Seasons==0;++D)
    {
        G.S.Politics.Support=80;for(auto& F:G.S.Politics.Faith)F=80;
        // Now and then nobody comes, and the coach has to do it. He is not finished before the last whistle.
        if(D%2&&MatchToday(G))
        {
            const int Round=T.Round;G.Progress(9*60);TestTrue(TEXT("Half of it is played by four"),T.Match.Day==G.S.Day&&T.Match.Half>=1&&MatchToday(G));const auto Was=T.Match.Scores.Num();
            G.Progress(DayMinutes-9*60);TestTrue(TEXT("It counts in the evening"),T.Round==Round+1&&T.Match.Half==2&&T.Match.Scores.Num()>=Was);++Played;Final|=Round==CupRounds-1;continue;
        }
        G.Progress(5*60);
        if(MatchToday(G)){const int Round=T.Round;TestTrue(TEXT("First half"),PlayHalf(G,D%3,true));TestTrue(TEXT("Second half"),PlayHalf(G,(D+1)%3,true));TestFalse(TEXT("No third one"),PlayHalf(G,0,true));++Played;Final|=Round==CupRounds-1;for(const auto& Q:T.Match.Scores)TestTrue(TEXT("Tries fall within the match"),Q.Minute>=1&&Q.Minute<=HalfLong*2&&(Q.Points==5||Q.Points==7));}
        G.Progress(DayMinutes-5*60);G.S.Politics.Support=80;for(auto& F:G.S.Politics.Faith)F=80;if(G.S.Insolvent)break;
    }
    TestTrue(FString::Printf(TEXT("Five rounds were played: %d"),Played),Played==5||Played==6);TestTrue(TEXT("Somebody won the cup"),T.Champion>=0&&T.Champion<=CountCountries);TestEqual(TEXT("The cup stands with us if we won it"),T.Cups,int(T.Champion==CountCountries));if(Final)AddInfo(TEXT("We were in the final"));
    int Sum=0;for(int P:T.Points)Sum+=P;TestTrue(FString::Printf(TEXT("Fifteen matches hand out thirty to forty-five points: %d"),Sum),Sum>=30&&Sum<=45);int Margin=0;for(int P:T.Margin)Margin+=P;TestEqual(TEXT("What one wins the other loses"),Margin,0);
    TestTrue(TEXT("Still a valid state"),FSim::Valid(G.S));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideStampsTest,"TideIsland.Nation.Stamps",FunFlags)
bool FTideStampsTest::RunTest(const FString&)
{
    FSim G;Town(G);auto Photo=[&](int Subject,int Score){FTIPhoto Q;Q.Id=G.S.Album.Next++;Q.Day=G.S.Day;Q.Subject=Subject;Q.Score=Score;Q.File=TEXT("none.png");G.S.Album.Photos.Insert(Q,0);return Q.Id;};
    const int First=Photo(SubSea,80);TestFalse(TEXT("Nothing without a post office"),StampIssue(G,First,IssuePlain).IsEmpty());TestTrue(TEXT("One can be built"),Raise(G,PostOffice));TestTrue(TEXT("Now it goes"),StampIssue(G,First,IssuePlain).IsEmpty());
    TestTrue(TEXT("A good picture is worth more"),StampWorth(G,First,IssuePlain)>StampWorth(G,Photo(SubSea,40),IssuePlain));TestTrue(TEXT("A rare print of a good picture sells"),StampWorth(G,First,IssueRare)>StampWorth(G,First,IssuePlain));TestTrue(TEXT("Of a poor one it does not"),StampWorth(G,G.S.Album.Photos[0].Id,IssueRare)<StampWorth(G,G.S.Album.Photos[0].Id,IssuePlain));
    auto* One=IssueStamp(G,First,IssueUpside);TestNotNull(TEXT("Issued"),One);const int Worth=One?One->Worth:0;TestFalse(TEXT("The same picture only once"),StampIssue(G,First,IssuePlain).IsEmpty());TestFalse(TEXT("The press needs its days"),StampIssue(G,G.S.Album.Photos[0].Id,IssuePlain).IsEmpty());
    for(int D=0;D<8;++D)G.Progress(DayMinutes);TestEqual(TEXT("In a week all of it is sold"),G.S.Stamps.Issued[0].Sold,Worth);TestEqual(TEXT("And booked"),G.S.Stamps.Earned,Worth);TestFalse(TEXT("One mistake a year"),StampIssue(G,Photo(SubCat,70),IssueUpside).IsEmpty());
    for(int I=0;I<3;++I){G.S.Stamps.Ready=0;IssueStamp(G,Photo(I?SubFlowers:SubCat,60+I),IssuePlain);}TestTrue(TEXT("Four of a theme make a set"),(G.S.Stamps.Sets&1<<ThemeNature)!=0);TestTrue(TEXT("Still a valid state"),FSim::Valid(G.S));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideWorldTurnsTest,"TideIsland.Nation.World",FunFlags)
bool FTideWorldTurnsTest::RunTest(const FString&)
{
    FSim G;Town(G);const double Oil=WorldPrice(G,Fuel);const int Steel=CostOf(G,Airport,1000).Dollars;G.S.World.Until=G.S.Day+5;
    G.S.World.Turn=TurnOilUp;TestTrue(TEXT("Oil is dearer"),WorldPrice(G,Fuel)>Oil*1.5);G.S.World.Turn=TurnBoxes;TestTrue(TEXT("What comes by ship is dearer"),CostOf(G,Airport,1000).Dollars>Steel);TestEqual(TEXT("What is made at home is not"),CostOf(G,Airport,1000).Yuan,[&]{G.S.World.Turn=-1;return CostOf(G,Airport,1000).Yuan;}());
    G.S.World=FTIWorld();G.S.World.Started=1;G.S.World.Next=G.S.Day+1;TSet<int> Seen;int Days=0;
    for(int D=0;D<120;++D){G.Progress(DayMinutes);if(TurnNow(G)){Seen.Add(G.S.World.Turn);++Days;TestTrue(TEXT("It ends"),G.S.World.Until-G.S.Day<15);}G.S.Politics.Support=80;for(auto& F:G.S.Politics.Faith)F=80;if(G.S.Wallet<20000)G.Change(Grants,20000-G.S.Wallet);G.S.Treasury.Reserves=FMath::Max(G.S.Treasury.Reserves,2000);if(G.S.Politics.Lost)break;}
    TestTrue(FString::Printf(TEXT("Different things happen: %d"),Seen.Num()),Seen.Num()>=4);TestTrue(FString::Printf(TEXT("But not all the time: %d of 120 days"),Days),Days>30&&Days<100);
    TestTrue(TEXT("Prices moved a little"),G.S.Treasury.Prices!=1000&&G.S.Treasury.Prices>850&&G.S.Treasury.Prices<1600);TestTrue(TEXT("Still a valid state"),FSim::Valid(G.S));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideMattersTest,"TideIsland.Nation.Matters",FunFlags)
bool FTideMattersTest::RunTest(const FString&)
{
    // What the screen says about the state of the country, over seven weeks of neglect and in a large town: every matter has a sentence and a
    // page with the figures, and neither the card, the alerts nor the goals ever send anybody to put up a building.
    int Push=0,Bare=0,Seen=0;TSet<int> Kinds;
    auto Look=[&](const FSim& G)
    {
        for(const auto& M:Harbor::Matters(G)){++Seen;Kinds.Add(M.Key);Bare+=M.Ways.IsEmpty()||M.Why.IsEmpty()||M.Text.IsEmpty();for(const auto& Way:M.Ways)Push+=Way.Page==EPage::Build||Way.Page==EPage::Plan||Way.Name.Contains(TEXT("建造"))||Way.Name.Contains(TEXT("营"));}
        for(const auto& A:Harbor::Alerts(G))Push+=A.Fix.Id==TEXT("Plan")||A.Fix.Id==TEXT("PlanNear")||A.Fix.Label.Contains(TEXT("建造"));
        for(const auto& T:Harbor::GoalsNow(G))Push+=T.Fix.Id==TEXT("Plan")||T.Label.IsEmpty();
    };
    {FSim G;G.StartGame(1,4711);for(int Turn=0;Turn<49*8&&!G.S.Politics.Lost&&!G.S.Insolvent;++Turn){Look(G);G.Progress(120);}}
    {FSim G;Town(G);for(int Chapter=0;Chapter<StoryCount;++Chapter){G.S.Chapter=Chapter;Look(G);}for(int Turn=0;Turn<21*8&&!G.S.Politics.Lost;++Turn){Look(G);G.Progress(120);}}
    TestTrue(FString::Printf(TEXT("There was something to say, %d times, %d kinds"),Seen,Kinds.Num()),Seen>20&&Kinds.Num()>=5);TestEqual(TEXT("Nothing asks for a building"),Push,0);TestEqual(TEXT("Everything is explained"),Bare,0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIdleTest,"TideIsland.Nation.Idle",FunFlags)
bool FTideIdleTest::RunTest(const FString&)
{
    // Whether to build is up to the president. Who does nothing at all for three weeks has a small country, not a ruined one.
    for(int Seed:{4711,11,205})
    {
        FSim G;G.StartGame(1,Seed);FString Log;int Last=0;while(G.S.Day<22&&!G.S.Insolvent&&!G.S.Politics.Lost){G.Progress(30);if(G.S.Day!=Last){Last=G.S.Day;Log+=FString::Printf(TEXT(" %d/%d/%d"),G.S.Population(),G.S.Wallet*10,G.S.Treasury.Reserves*10);}}
        UE_LOG(LogTemp,Display,TEXT("IDLE %d:%s"),Seed,*Log);
        TestTrue(TEXT("Still going"),!G.S.Insolvent&&!G.S.Politics.Lost);TestTrue(FString::Printf(TEXT("Still money, %d"),G.S.Wallet*10),G.S.Wallet>0);TestTrue(FString::Printf(TEXT("Nobody runs away, %d"),G.S.Population()),G.S.Population()>=22);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideOwnersTest,"TideIsland.Nation.Owners",FunFlags)
bool FTideOwnersTest::RunTest(const FString&)
{
    // Every building may be the state's or somebody else's, and a president can turn the whole country one way or the other
    TArray<FString> Never;for(int K=0;K<CountKinds;++K)if(!Leasable(K))Never.Add(Plans[K].Label);UE_LOG(LogTemp,Display,TEXT("OWNERS state only: %s"),*FString::Join(Never,TEXT(" ")));
    for(int K:{School,Hospital,Police,FireHouse,Wind,Solar,Diesel,Well,Desal,Recycle,Sewage,Airport,CargoPort,Station,Park,Court,Stadium,NationalMuseum,Warehouse,BankHouse,TvStation,LaunchPad,Home,Farm,Kitchen})TestTrue(FString(Plans[K].Label)+TEXT(" may be private"),Leasable(K));
    auto Report=[](const FSim& G,const TCHAR* What){const auto& Q=G.S.Economy;UE_LOG(LogTemp,Display,TEXT("OWNERS %s day %d: people %d wallet %d dollars %d state %.0f%% firms %d failed %d jobless %.0f%% prices %.1f%% pent %d wage %d trust %d support %d charged %d"),What,G.S.Day,G.S.Population(),G.S.Wallet*10,G.S.Treasury.Reserves*10,StateShare(G)*100,Q.Firms.Num(),Q.Failed,Jobless(G)*100,G.S.Treasury.Prices*.1,Q.Pent,Q.Wage,Q.Trust,G.S.Politics.Support,Q.Charged*10);};
    auto Books=[&](const FSim& G,const TCHAR* What){TestTrue(FString(What)+TEXT(": a valid state"),FSim::Valid(G.S));};
    {
        // Orders: nobody may open anything, everything is taken, prices and pay are set
        FSim G;Town(G);for(int K:{Farm,Farm,Farm,Fishery,Fishery,Fishery,Kitchen,Kitchen,Cafe,Bakery,Market,Market,School,Clinic,Police,Recycle,Well,Wind,Wind,Stop,Workshop,OilMill,CoconutGrove,CoconutGrove,CoconutGrove,Bazaar,Offices,Hospital})Raise(G,K);
        G.Progress(DayMinutes*6);Report(G,TEXT("town"));const int Was=G.S.Economy.Firms.Num(),Cost=TakeoverCost(G,100),Purse=G.S.Wallet;TestTrue(TEXT("There was something to take"),Was>0&&Cost>0);
        SetEntry(G,EntryNone);SetCap(G,1);SetOnePay(G,true);TestTrue(TEXT("Taken over"),TakeOver(G,100));TestEqual(TEXT("At its price"),G.S.Wallet,Purse-Cost);TestEqual(TEXT("No firm is left"),G.S.Economy.Firms.Num(),0);TestTrue(TEXT("All work for the state"),StateShare(G)>.999);Books(G,TEXT("Orders"));Report(G,TEXT("orders"));
        for(int D=0;D<21&&!G.S.Politics.Lost;++D){G.Progress(DayMinutes);if(D%7==6)Report(G,TEXT("orders"));}Books(G,TEXT("Three weeks of orders"));TestEqual(TEXT("Nobody opened anything"),G.S.Economy.Firms.Num(),0);TestTrue(TEXT("The pressure has been put off"),G.S.Economy.Pent>=0);
        for(const auto& Shop:G.S.Market.Shops)TestTrue(TEXT("No shop asks more than it may"),Shop.Step<=2);
        SetEntry(G,EntryFree);SetCap(G,0);SetOnePay(G,false);TestTrue(TEXT("Sold off"),SellOut(G));TestTrue(TEXT("Now most work for others"),StateShare(G)<.35);Books(G,TEXT("Market"));Report(G,TEXT("market"));
        const int Before=G.S.Economy.Failed;for(int D=0;D<21&&!G.S.Politics.Lost;++D){G.Progress(DayMinutes);if(D%7==6)Report(G,TEXT("market"));}Books(G,TEXT("Three weeks of market"));TestTrue(TEXT("People pay for water and schools"),G.S.Economy.Charged>0||G.S.Politics.Lost);TestTrue(FString::Printf(TEXT("Not everything goes under, %d did"),G.S.Economy.Failed-Before),G.S.Economy.Firms.Num()>5||G.S.Politics.Lost);
    }
    {
        // Without a penny for the owners the banks are left with the loans
        FSim G;Town(G);for(int K:{Farm,Farm,Fishery,Fishery,Kitchen,Cafe,Market,OilMill,Workshop})Raise(G,K);SellOut(G);G.Progress(DayMinutes*10);const int Loans=Lent(G),Capital=G.S.Economy.Capital;TestTrue(TEXT("Taken for nothing"),TakeOver(G,0));if(Loans>20)TestTrue(TEXT("The banks lose"),G.S.Economy.Capital<Capital);Books(G,TEXT("Seizure"));for(int D=0;D<10&&!G.S.Politics.Lost;++D)G.Progress(DayMinutes);Report(G,TEXT("seized"));Books(G,TEXT("After the seizure"));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideTermTest,"TideIsland.Nation.Terms",FunFlags)
bool FTideTermTest::RunTest(const FString&)
{
    // Every stop of every walk has its words, no word is explained twice, and nothing is longer than a glance
    TSet<FString> Seen;for(const auto& T:Harbor::AllTerms()){TestFalse(FString(TEXT("Once only: "))+T.Name,Seen.Contains(T.Name));Seen.Add(T.Name);TestTrue(FString(TEXT("Short: "))+T.Name,FString(T.Text).Len()<=48&&FString(T.Name).Len()<=6);}
    for(const auto& Tour:Harbor::Tours()){TestTrue(Tour.Name,Tour.Spots.Num()>0&&Tour.Spots.Num()<=7);for(const auto& Spot:Tour.Spots)if(Spot.Rows.IsEmpty())TestNotNull(FString(Tour.Name)+TEXT("/")+Spot.Term,Harbor::TermOf(Spot.Term));else for(const auto& Row:Spot.Rows)TestNotNull(Row.Key,Harbor::TermOf(Row.Key));}
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideCabinetTest,"TideIsland.Nation.Cabinet",FunFlags)
bool FTideCabinetTest::RunTest(const FString&)
{
    // Every topic finds words, nothing is left with a bracket in it, and everybody who speaks has a name and a face
    FSim G;Town(G);
    struct FCase {EHappen Kind;int A,B;const TCHAR* What;};const FCase Cases[]={{EHappen::Elected,1,60,TEXT("vote")},{EHappen::MoneyPrinted,-1,1000,TEXT("print")},{EHappen::Devalued,-1,1000,TEXT("devalue")},{EHappen::EnvoyCame,Donglan,0,TEXT("envoy")},{EHappen::DealKept,Fish,Balon,TEXT("deal")},{EHappen::RightsSold,-1,30,TEXT("rights")},{EHappen::PoacherCaught,-1,0,TEXT("poacher")},{EHappen::CableCut,-1,0,TEXT("cable")},
        {EHappen::RocketUp,1,0,TEXT("rocket")},{EHappen::RocketUp,0,0,TEXT("rocket lost")},{EHappen::RouteOpened,Norland,0,TEXT("route")},{EHappen::FireOut,Cafe,1,TEXT("fire")},{EHappen::FireOut,Cafe,0,TEXT("fire lost")},{EHappen::Outbreak,-1,12,TEXT("dengue")},{EHappen::Flooded,-1,9,TEXT("flood")},{EHappen::LevelRaised,2,3,TEXT("level")},{EHappen::GameWon,Moru,7,TEXT("won")},{EHappen::GameLost,Moru,-7,TEXT("lost")},{EHappen::StampIssued,0,2,TEXT("stamp")}};
    for(const auto& Q:Cases)
    {
        G.S.Group.Today=0;while(HurryChat(G)){}const int Was=G.S.Group.Count;G.Emit(Q.Kind,Q.A,Q.B);while(HurryChat(G)){}TestTrue(FString(TEXT("They talk about it: "))+Q.What,G.S.Group.Count>Was);
        for(const auto& Line:G.S.Group.Lines){TestFalse(FString(TEXT("Nothing left to fill in: "))+Line.Text,Line.Text.Contains(TEXT("{"))||Line.Text.Contains(TEXT("老板")));if(Line.Speaker!=SystemLine)TestFalse(TEXT("The speaker has a name"),Line.Name.IsEmpty());}
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideSharedIslandsTest,"TideIsland.Nation.Islands",FunFlags)
bool FTideSharedIslandsTest::RunTest(const FString&)
{
    FSim G;Town(G);TestTrue(TEXT("A pier can be built"),Raise(G,Station));const int Fee=G.Permit(1),Wallet=G.S.Wallet,Minute=G.S.Minute;TestTrue(TEXT("The second island can be bought"),G.Travel(1));TestEqual(TEXT("For what it says"),Wallet-G.S.Wallet,Fee);TestEqual(TEXT("Looking at it takes no time"),G.S.Minute,Minute);TestEqual(TEXT("We look at it"),G.S.Local,1);TestTrue(TEXT("And back"),G.Travel(0));
    // The sea says beforehand whom it will visit
    G.S.Sea.Rise=260;while(!KingTide(G.S.Day+1)){G.Progress(DayMinutes);}const int Soon=WetSoon(G);G.Progress(DayMinutes);TestTrue(TEXT("It is the day of the very high tide"),KingTide(G.S.Day));TestEqual(TEXT("As many houses are wet as were announced"),G.S.Sea.WetPlaces,Soon);return true;
}
#endif
