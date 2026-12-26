#include "IslandTestKit.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "IslandAffairs.h"

using namespace Tide;

// What lands on the president's desk. That it comes and goes, and the team, the stamps and the world outside, are in IslandFunTests.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDeskAnswersTest,"TideIsland.Simulation.DeskAnswers",TideKit::Flags)
bool FDeskAnswersTest::RunTest(const FString&)
{
    using namespace TideKit;
    // Every answer to every matter, both ways it can turn out
    for(int I=0;I<Affairs().Num();++I)for(int A=0;A<Affairs()[I].Answers.Num();++A)
    {
        const FString Where=FString::Printf(TEXT("Matter %d, answer %d"),I,A);const auto& Answer=Affairs()[I].Answers[A];bool Well=false,Badly=Answer.Odds>=100;
        for(int Seed=0;Seed<40&&!(Well&&Badly);++Seed)
        {
            FSim G;Rich(G,600+Seed);for(int& Item:G.S.Lands[0].Stocks)Item=40;for(int H=0;H<3;++H)Put(G,Home);auto& Q=G.S.Affairs;G.S.Event=I;Q.Until=G.S.Day+2;Q.Answered=-1;for(int K=0;K<Seed;++K)G.Roll(100);
            const auto Before=G.S;if(!TestTrue(Where+TEXT(" can be given"),Decide(G,A)))break;(Q.Lucky?Well:Badly)=true;
            const auto& Gains=Q.Lucky?Answer.Gains:Answer.Otherwise;int Yuan=0,Dollars=0;for(const auto& One:Gains){Yuan+=One.What==GainYuan?One.N:0;Dollars+=One.What==GainDollars?One.N:0;}
            TestEqual(Where+TEXT(": the money is what it says"),G.S.Wallet-Before.Wallet,Yuan);TestEqual(Where+TEXT(": the dollars as well"),G.S.Treasury.Reserves-Before.Treasury.Reserves,Dollars);
            TestFalse(Where+TEXT(" is given once"),Decide(G,A));if(!Sound(*this,G,Where))break;
        }
        TestTrue(Where+TEXT(" turns out both ways"),Well&&Badly);
    }
    return true;
}
#endif
