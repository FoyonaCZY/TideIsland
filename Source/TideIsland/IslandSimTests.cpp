#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "IslandSim.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandSimulationTest,"TideIsland.Simulation.DayEconomy",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTideIslandSimulationTest::RunTest(const FString&)
{
    Tide::FSim Sim;
    Sim.StartGame(1,173,0);
    TestEqual(TEXT("Starts on the main island"),Sim.S.Local,0);
    TestEqual(TEXT("Starts with twelve residents"),Sim.S.Lands[0].People.Num(),12);
    TestTrue(TEXT("Starting map has roads"),Sim.S.Lands[0].Built(Tide::Road)>0);
    TestTrue(TEXT("Starting stock has wheat seed"),Sim.S.Pack[Tide::GrainSeed]>0);
    const int32 StartingMoney=Sim.S.Wallet;
    Sim.Progress(60);
    TestEqual(TEXT("One hour advances the clock"),Sim.S.Minute,Tide::DayStart+120);
    TestTrue(TEXT("Maintenance and payroll are reflected in the wallet"),Sim.S.Wallet<=StartingMoney);
    TestTrue(TEXT("Simulation state passes save validation"),Tide::FSim::Valid(Sim.S));
    Sim.S.Pack[Tide::Timber]=100;
    const bool Built=Sim.Build(Tide::Road,FIntPoint(7,2),0,0);
    TestTrue(TEXT("A connected road can be commissioned"),Built);
    TestTrue(TEXT("Commissioned road appears in the island"),Sim.S.Lands[0].At(FIntPoint(7,2))!=nullptr);
    return true;
}
#endif
