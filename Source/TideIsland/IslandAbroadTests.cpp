#include "IslandTestKit.h"
#include "IslandAbroad.h"
#include "IslandServices.h"

// Five countries, their ambassadors, and what was agreed with them.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;
namespace TideAbroad
{
static void Arrive(FSim& G,int Matter){auto& Q=G.S.Abroad;Q.Visit=Matters[Matter].Country+1;Q.VisitKind=Matter;Q.VisitUntil=G.S.Day+3;Q.Asked[Matter]=G.S.Day;}
static void Quiet(FSim& G){G.S.Abroad.NextVisit=G.S.Abroad.NextCouncil=9999;G.S.Politics.NextVote=9999;} // nobody else calls, no election in between
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideEnvoysTest,"TideIsland.Simulation.AbroadEnvoys",TideKit::Flags)
bool FTideEnvoysTest::RunTest(const FString&)
{
    // tens of dollars that change hands on the spot, one per Tide::EMatter
    static const int Paid[CountMatters]={250,2400,0,900,0,0,0,0,800,-120,0,1600,600,0};
    FSim Base;TideKit::Rich(Base,612);TideAbroad::Quiet(Base);Base.S.Nation.Stage=3;TideKit::Put(Base,Clinic);TideKit::Put(Base,Clinic);SetLaw(Base,LawReserve,true);SetTax(Base,TaxCustoms,10);TideKit::Until(Base,2); // the ministries count once a day
    for(int M=0;M<CountMatters;++M)
    {
        const FString Name=FString(CountryNames[Matters[M].Country])+TEXT(", ")+Matters[M].Name+TEXT(": ");const int Who=Matters[M].Country;
        FSim G=Base;TideAbroad::Arrive(G,M);TestTrue(Name+TEXT("nothing stands against it"),MatterIssue(G,M).IsEmpty());
        const int Dollars=G.S.Treasury.Reserves,Bond=BondWith(G,Who);TestTrue(Name+TEXT("agreed"),AnswerEnvoy(G,true));
        TestEqual(Name+TEXT("the dollars that were named"),G.S.Treasury.Reserves-Dollars,Paid[M]);TestTrue(Name+TEXT("they like us better"),BondWith(G,Who)>Bond);
        TestEqual(Name+TEXT("it runs when it says how long"),PactOn(G,M),Matters[M].Days>0);TestEqual(Name+TEXT("they have gone home"),G.S.Abroad.Visit,0);TestFalse(Name+TEXT("nobody is left to answer"),AnswerEnvoy(G,true));
        TideKit::Sound(*this,G,Name);
        FSim No=Base;TideAbroad::Arrive(No,M);const int Wallet=No.S.Wallet;TestTrue(Name+TEXT("refused"),AnswerEnvoy(No,false));
        TestTrue(Name+TEXT("nothing changes hands"),No.S.Wallet==Wallet&&No.S.Treasury.Reserves==Dollars&&!PactOn(No,M)&&!No.S.Abroad.Visit);TestTrue(Name+TEXT("they mind"),BondWith(No,Who)<Bond);
    }
    // What has to be there first
    FSim G;TideKit::Rich(G,612);TideAbroad::Quiet(G);SetTax(G,TaxCustoms,15);G.S.Treasury.Reserves=100;G.Change(Grants,100-G.S.Wallet);
    for(int M:{MatterClimate,MatterRetired,MatterGrain,MatterStorm,MatterMatch}){TideAbroad::Arrive(G,M);TestFalse(FString(Matters[M].Name)+TEXT(": not like this"),AnswerEnvoy(G,true));TestTrue(TEXT("They wait for another answer"),G.S.Abroad.Visit>0&&!PactOn(G,M));}
    // Nobody waits for ever.
    TideAbroad::Arrive(G,MatterCrabs);const int Bond=BondWith(G,Norland),Until=G.S.Abroad.VisitUntil;TideKit::Until(G,Until,Dusk-1);TestTrue(TEXT("On the last day somebody still sits there"),G.S.Abroad.Visit>0);TideKit::Until(G,Until+1);TestEqual(TEXT("Then they leave"),G.S.Abroad.Visit,0);TestEqual(TEXT("And say so at home"),BondWith(G,Norland),Bond-3);
    // Left alone they come by themselves, one at a time.
    G.StartGame(1,66,0);int Came=0;for(int Day=2;Day<=45;++Day){const bool Was=G.S.Abroad.Visit>0;TideKit::Until(G,Day);Came+=!Was&&G.S.Abroad.Visit>0;}TestTrue(FString::Printf(TEXT("%d ambassadors in six weeks"),Came),Came>=3&&Came<=9);
    return TideKit::Sound(*this,G,TEXT("Six weeks"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePactsTest,"TideIsland.Simulation.AbroadPacts",TideKit::Flags)
bool FTidePactsTest::RunTest(const FString&)
{
    // Everything that runs is signed on the same morning. Each ends on its day, not before and not after.
    FSim G;TideKit::Rich(G,612);TideAbroad::Quiet(G);G.S.Nation.Stage=3;for(int I=0;I<3;++I)TideKit::Put(G,Clinic);SetLaw(G,LawReserve,true);SetTax(G,TaxCustoms,8);TideKit::Until(G,2);const FSim Start=G;auto& Q=G.S.Abroad;
    TArray<int> Run;for(int M=0;M<CountMatters;++M)if(Matters[M].Days){TideAbroad::Arrive(G,M);if(TestTrue(FString(Matters[M].Name)+TEXT(": signed"),AnswerEnvoy(G,true)))Run.Add(M);}
    const int From=G.S.Day;TestEqual(TEXT("Everything runs"),Q.Pacts.Num(),Run.Num());
    for(int Day=From+1;Day<=From+56;++Day)
    {
        G.S.Treasury.Reserves=FMath::Max(G.S.Treasury.Reserves,20000);for(auto& R:G.Here().People)R.Mood=FMath::Max(R.Mood,60);if(!TideKit::Until(G,Day))break;
        for(int M:Run)TestEqual(FString::Printf(TEXT("%s on day %d of %d"),Matters[M].Name,Day-From,Matters[M].Days),PactOn(G,M),Day<From+Matters[M].Days);
        if(const auto* Loan=Q.Pacts.FindByPredicate([](const auto& P){return P.Matter==MatterPortLoan;}))TestEqual(TEXT("The loan gets smaller every evening"),Loan->Left,2800-50*(Day-From));
    }
    TestTrue(TEXT("Nothing is left over"),Q.Pacts.IsEmpty());TideKit::Sound(*this,G,TEXT("Eight weeks of agreements"));
    // Whoever cannot pay it back keeps the debt and loses the name.
    G=Start;TideAbroad::Arrive(G,MatterPortLoan);AnswerEnvoy(G,true);const int Trust=G.S.Abroad.Trust,Bond=BondWith(G,Donglan);for(int I=0;I<5;++I){TideKit::Until(G,G.S.Day,Dusk-1);G.S.Treasury.Reserves=0;G.Progress(1);}
    TestEqual(TEXT("The debt is as high as before"),G.S.Abroad.Pacts[0].Left,2800);TestTrue(TEXT("The banks have noticed"),G.S.Abroad.Trust<=Trust-5);TestEqual(TEXT("So have they"),BondWith(G,Donglan),Bond-10);
    // A condition that no longer holds ends the agreement the next morning.
    auto Break=[&](int Matter,auto&& How){FSim One=Start;TideAbroad::Arrive(One,Matter);AnswerEnvoy(One,true);TideKit::Until(One,One.S.Day+1);const int Was=BondWith(One,Matters[Matter].Country);TestTrue(TEXT("It holds as long as we do"),PactOn(One,Matter));How(One);TideKit::Until(One,One.S.Day+1);TestFalse(FString(Matters[Matter].Name)+TEXT(": gone"),PactOn(One,Matter));TestEqual(TEXT("And taken badly"),BondWith(One,Matters[Matter].Country),Was-16);};
    Break(MatterClimate,[](FSim& One){One.S.Politics.LawDay[LawReserve]=0;SetLaw(One,LawReserve,false);});
    Break(MatterGrain,[](FSim& One){SetTax(One,TaxCustoms,11);});
    Break(MatterRetired,[](FSim& One){for(auto& B:One.Here().Places)if(B.Kind==Clinic)B.Online=false;One.Assign(One.Here());});
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideCouncilTest,"TideIsland.Simulation.AbroadCouncil",TideKit::Flags)
bool FTideCouncilTest::RunTest(const FString&)
{
    FSim Base;TideKit::Rich(Base,88);Base.S.Abroad.NextVisit=9999;TideKit::Until(Base,27);TestFalse(TEXT("Nobody meets yet"),Base.S.Abroad.Council);TestFalse(TEXT("So there is nothing to say"),SpeakAtCouncil(Base,0));TideKit::Until(Base,28);if(!TestTrue(TEXT("The meeting is on"),Base.S.Abroad.Council))return false;
    for(bool Owed:{false,true})for(int What=0;What<3;++What)
    {
        FSim G=Base;auto& Q=G.S.Abroad;Q.Vote=Owed?int(Donglan):-1;const int Dollars=G.S.Treasury.Reserves;const auto Bond=Q.Bond;const FString Name=FString(CouncilWords[What])+(Owed?TEXT(", with a vote promised: "):TEXT(": "));
        TestTrue(Name+TEXT("said"),SpeakAtCouncil(G,What));TestFalse(Name+TEXT("once"),SpeakAtCouncil(G,What));TestEqual(Name+TEXT("what it brings"),G.S.Treasury.Reserves-Dollars,What==0?300+G.S.Nation.Stage*150:What==1?500:0);
        TestEqual(Name+TEXT("Donglan"),BondWith(G,Donglan)-Bond[Donglan],What==1?11:Owed?-24:0);TestEqual(Name+TEXT("Norland"),BondWith(G,Norland)-Bond[Norland],What==0?9:What==1?-10:0);TestEqual(Name+TEXT("the promise is used up"),Q.Vote,-1);TestEqual(Name+TEXT("a year until the next one"),Q.NextCouncil,28+SeasonDays*4);
    }
    TestFalse(TEXT("There is no fourth thing to say"),SpeakAtCouncil(Base,3));TideKit::Until(Base,31);TestFalse(TEXT("Whoever says nothing has listened"),Base.S.Abroad.Council);
    return TideKit::Sound(*this,Base,TEXT("Council"));
}
#endif
