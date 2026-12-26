#include "IslandTestKit.h"
#include "IslandAbroad.h"
#include "IslandTransit.h"

// Money for lying in the way: ships, planes, fish and a cable.
#if WITH_DEV_AUTOMATION_TESTS
using namespace Tide;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideShipFeeTest,"TideIsland.Simulation.TransitFees",TideKit::Flags)
bool FTideShipFeeTest::RunTest(const FString&)
{
    FSim G;TideKit::Rich(G,487);auto& Q=G.S.Transit;
    for(int Fee=1;Fee<4;++Fee)TestTrue(TEXT("The dearer it is, the fewer come this way"),ShipsPerDay(G,Fee)<ShipsPerDay(G,Fee-1)&&ShipFees[Fee]>ShipFees[Fee-1]);
    SetShipFee(G,9);TestEqual(TEXT("There are four steps"),Q.ShipFee,3);SetShipFee(G,-2);TestEqual(TEXT("The lowest is free"),Q.ShipFee,0);
    const int Few=ShipsPerDay(G,0);if(TideKit::Put(G,Beacon))TestTrue(TEXT("A light brings more of them past"),ShipsPerDay(G,0)>Few);
    TestFalse(TEXT("Nobody asks planes for money without a tower"),SetAirFee(G,2));TestEqual(TEXT("And none are counted"),PlanesPerDay(G,0),0);
    // Every ship pays once, in the hour in which it goes by. All of it ends up in one purse or the other.
    for(int Fee=0;Fee<4;++Fee)for(int Surrender:{0,100})
    {
        SetShipFee(G,Fee);SetSurrender(G,Surrender);const int Day=G.S.Day;G.S.Weather=Sunny;Q.Change=0;
        const auto Ships=PassingShips(G,Day);for(int I=0;I<Ships.Num();++I)TestTrue(TEXT("They come by day, one after the other"),Ships[I]>=DayStart&&Ships[I]<Dusk&&(!I||Ships[I]>=Ships[I-1]));
        TideKit::Until(G,Day,13*60);int Gone=0;for(int Minute:Ships)Gone+=Minute<=13*60;TestEqual(TEXT("By one o'clock those have paid that are past"),FIntPoint(Q.Ships,Q.By[FromShips]),FIntPoint(Gone,Gone*ShipFees[Fee]));
        TideKit::Until(G,Day+1);const int Due=Ships.Num()*ShipFees[Fee];
        TestEqual(FString::Printf(TEXT("Fee %d: all ships of the day are counted"),Fee),Q.LastShips,Ships.Num());TestEqual(TEXT("All of them have paid"),Q.LastBy[FromShips],Due);
        TestEqual(TEXT("The money is there"),Surrender?G.S.History[0].Flow[Transit]:G.S.Treasury.Last[DollarTransit],Surrender?AtHome(G,Due/10):Due/10);
        TestEqual(TEXT("And what does not fill a ten waits for tomorrow"),Q.Change,Due%10);
    }
    G.S.Weather=Gale;TestTrue(TEXT("In a gale nobody goes by"),PassingShips(G,G.S.Day).IsEmpty());
    // Planes
    if(TestTrue(TEXT("There is room for a tower"),TideKit::Put(G,ControlTower)>0))
    {
        if(auto* B=G.Here().Places.FindByPredicate([](const auto& P){return P.Kind==ControlTower;});B&&!B->Jobs)B->Jobs=1;
        TestTrue(TEXT("Now planes can be asked"),SetAirFee(G,2));SetShipFee(G,0);const int Day=G.S.Day;TideKit::Until(G,Day+1);
        TestTrue(FString::Printf(TEXT("%d planes have paid %d"),Q.LastPlanes,Q.LastBy[FromPlanes]),Q.LastPlanes>0&&Q.LastBy[FromPlanes]==Q.LastPlanes*AirFees[2]);
    }
    return TideKit::Sound(*this,G,TEXT("Fees"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideRightsTest,"TideIsland.Simulation.TransitFishingRights",TideKit::Flags)
bool FTideRightsTest::RunTest(const FString&)
{
    FSim G;TideKit::Rich(G,731);auto& Q=G.S.Transit;SetSurrender(G,0);
    auto Listed=[](const FSim& Of){TArray<FFaithPart> Parts;FaithGoal(Of,Fishers,&Parts);int Sum=0;for(const auto& P:Parts)if(FString(P.Label)==TEXT("卖渔权"))Sum+=P.Value;return Sum;};
    const auto Bid=Bids(G);if(!TestTrue(TEXT("Somebody wants our fish"),Bid.Num()>1))return false;
    for(int I=1;I<Bid.Num();++I)TestTrue(TEXT("The best offer comes first"),Bid[I-1].Price>=Bid[I].Price);
    TestEqual(TEXT("A quarter has so many days for sale"),RightsLeft(G),MostRights);TestEqual(TEXT("Fishers have nothing to complain about yet"),Listed(G),0);
    const FSim Kept=G;const int Fish=FaithOf(G,Fishers),Green=FaithOf(G,Greens),Bond=BondWith(G,Bid[0].Country),Dollars=G.S.Treasury.Reserves;
    TestFalse(TEXT("Not more than there are"),SellRights(G,MostRights+1));TestFalse(TEXT("Not none"),SellRights(G,0));TestEqual(TEXT("Nothing was sold"),FIntPoint(Q.Rights,G.S.Treasury.Reserves),FIntPoint(0,Dollars));
    TestTrue(TEXT("Fifty days are sold"),SellRights(G,50));
    TestEqual(TEXT("To the best bidder"),FIntPoint(Q.RightsBuyer,Q.RightsPrice),FIntPoint(Bid[0].Country,Bid[0].Price));TestEqual(TEXT("At that price"),(G.S.Treasury.Reserves-Dollars)*10+Q.Change,50*Bid[0].Price);
    TestEqual(TEXT("Seventy are left"),RightsLeft(G),MostRights-50);TestEqual(TEXT("Fishers do not like it"),FaithOf(G,Fishers),Fish-4);TestEqual(TEXT("Nor do the greens"),FaithOf(G,Greens),Green-2);TestEqual(TEXT("The buyer does"),BondWith(G,Bid[0].Country),Bond+2);
    TestFalse(TEXT("Seventy-one is one too many"),SellRights(G,71));TestTrue(TEXT("Seventy are not"),SellRights(G,70));TestEqual(TEXT("Sold out"),RightsLeft(G),0);TestFalse(TEXT("Not a day more this quarter"),SellRights(G,1));
    TestTrue(TEXT("Fishers remember it"),Listed(G)<=-15);
    // A quarter later the days are used up, the sea is emptier than it would have been, and the count begins again.
    FSim Other=Kept;TideKit::Until(G,SeasonDays);TideKit::Until(Other,SeasonDays);TestEqual(TEXT("On the last day it is still sold out"),RightsLeft(G),0);
    TideKit::Until(G,SeasonDays+1);TideKit::Until(Other,SeasonDays+1);
    TestEqual(TEXT("The boats have come and gone"),Q.Rights,0);TestTrue(FString::Printf(TEXT("There are fewer fish (%d, else %d)"),Q.Stock,Other.S.Transit.Stock),Q.Stock<Other.S.Transit.Stock);
    TestEqual(TEXT("A new quarter, a new hundred and twenty"),RightsLeft(G),MostRights);TestEqual(TEXT("And the fishers let the old one rest"),Listed(G),0);
    TestTrue(TEXT("Which can be sold"),SellRights(G,20));TestEqual(TEXT("And are counted from the beginning"),RightsLeft(G),MostRights-20);
    // Whoever does not like us does not bid.
    for(int C=0;C<CountCountries;++C)G.S.Abroad.Bond[C]=-90;TestTrue(TEXT("No friends, no bids"),Bids(G).IsEmpty()&&!SellRights(G,5));
    return TideKit::Sound(*this,G,TEXT("Rights"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideCableTest,"TideIsland.Simulation.TransitCable",TideKit::Flags)
bool FTideCableTest::RunTest(const FString&)
{
    FSim G;TideKit::Rich(G,52);auto& Q=G.S.Transit;
    TestFalse(TEXT("No names without a net"),SetNaming(G,true));TestFalse(TEXT("No flags without a port"),SetRegistry(G,true));
    CutCable(G);TestFalse(TEXT("What is not there does not break"),Q.CableCut);
    if(!TestTrue(TEXT("The cable comes ashore"),TideKit::Put(G,CableStation)>0))return false;
    auto Night=[&]{const int Day=G.S.Day;TideKit::Until(G,Day+1);return Q.LastBy[FromCable];};
    TestEqual(TEXT("It pays every day"),Night(),70);if(Q.CableCut){Q.CableCut=false;Q.CableDays=0;}
    // Left alone it takes six evenings, somebody who is paid does it in one.
    CutCable(G);TestTrue(TEXT("An anchor, and it is gone"),Q.CableCut);int Days=0;while(Q.CableCut&&Days<20){TestEqual(TEXT("A torn cable pays nothing"),Night(),0);++Days;}TestEqual(TEXT("Mended after six days"),Days,6);
    CutCable(G);const int Dollars=G.S.Treasury.Reserves;TestTrue(TEXT("A ship is sent"),MendCable(G));TestEqual(TEXT("For its fee"),Dollars-G.S.Treasury.Reserves,CableFee(G)/10);TestFalse(TEXT("Which is paid once"),MendCable(G));TestEqual(TEXT("Not twice"),Dollars-G.S.Treasury.Reserves,CableFee(G)/10);Night();TestFalse(TEXT("Done the next morning"),Q.CableCut);TestFalse(TEXT("A whole cable needs nobody"),MendCable(G));
    CutCable(G);G.S.Treasury.Reserves=CableFee(G)/10-1;TestFalse(TEXT("Nobody sails for nothing"),MendCable(G));
    return TideKit::Sound(*this,G,TEXT("Cable"));
}
#endif
