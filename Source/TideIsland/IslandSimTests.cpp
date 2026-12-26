#if WITH_DEV_AUTOMATION_TESTS
#include "IslandEconomics.h"
#include "IslandOutlook.h"
#include "IslandTreasury.h"
#include "Misc/AutomationTest.h"
#include "IslandSim.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr auto SimFlags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;

bool CheckLedger(FAutomationTestBase& Test,const Tide::FSim& Sim,const FString& Context)
{
    int64 TodayNet=0;
    for(int Amount:Sim.S.Today.Flow)TodayNet+=Amount;
    bool Good=Test.TestEqual(Context+TEXT(" current ledger balances"),int64(Sim.S.Today.Open)+TodayNet,int64(Sim.S.Wallet));
    for(const auto& Day:Sim.S.History)
    {
        int64 Net=0;
        for(int Amount:Day.Flow)Net+=Amount;
        Good=Test.TestEqual(FString::Printf(TEXT("%s day %d closing ledger balances"),*Context,Day.Day),int64(Day.Open)+Net,int64(Day.Close))&&Good;
    }
    return Good;
}

int CargoQuantity(const Tide::FSim& Sim,int Island,int Item)
{
    int Total=0;
    for(const auto& Cargo:Sim.S.Cargo)if(Cargo.To==Island&&Cargo.Item==Item)Total+=Cargo.Qty;
    return Total;
}

struct FTemporarySave
{
    FString Slot=TEXT("Automation_TideIsland_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
    ~FTemporarySave()
    {
        UGameplayStatics::DeleteGameInSlot(Slot,0);
        UGameplayStatics::DeleteGameInSlot(Slot+TEXT("_bak"),0);
    }
};

void MakeFlatMap(Tide::FMap& Map)
{
    Map.Land.Init(0,Tide::FMap::Size);
    Map.Solid.Init(0,Tide::FMap::Size);
    Map.Cost.Init(24,Tide::FMap::Size);
    Map.Links.Init(0,Tide::FMap::Size);
    Map.Distance.Init(-1,Tide::FMap::Size);
    for(int X=-10;X<=10;++X)for(int Y=-10;Y<=10;++Y)Map.Land[Tide::FMap::Id({X,Y})]=1;
}

void BeginFixtureDay(Tide::FSim& Sim,int Day)
{
    Sim.S.Day=Day;Sim.S.Minute=Tide::DayStart;
    Sim.S.Today=FTIDay();Sim.S.Today.Day=Day;Sim.S.Today.Open=Sim.S.Wallet;
    Sim.S.Today.Flow.Init(0,Tide::CountLedger);
}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandLedgerTest,"TideIsland.Simulation.LedgerConservation",SimFlags)
bool FTideIslandLedgerTest::RunTest(const FString&)
{
    // Every sum lies in exactly one purse. What is bought from abroad is paid seven tenths in dollars, the rest here.
    Tide::FSim Sim;Sim.StartGame(1,181,0);auto& Q=Sim.S.Treasury;
    const int Open=Sim.S.Wallet,Dollars=Q.Reserves;
    const int BuyPrice=Sim.Ask(Tide::Carrot)*3,Abroad=-FMath::RoundToInt32(-BuyPrice*.7);Q.Dust=0;
    TestTrue(TEXT("Can buy three carrots"),Sim.Buy(Tide::Carrot,3));
    TestEqual(TEXT("Purchase records the part that is paid at home"),Sim.S.Today.Flow[Tide::Costs],Abroad-BuyPrice);
    TestEqual(TEXT("And the dollars for the rest"),(Dollars-Q.Reserves)*1000-Q.Dust,FMath::RoundToInt32(Abroad/Tide::CourseOf(Sim)*1000.));
    TestTrue(TEXT("Can deposit carrots"),Sim.Transfer(Tide::Carrot,3,true));
    const int BeforeTransfer=Sim.S.Wallet;
    TestTrue(TEXT("Can withdraw two carrots"),Sim.Transfer(Tide::Carrot,2,false));
    TestEqual(TEXT("Inventory transfer does not create cash"),Sim.S.Wallet,BeforeTransfer);
    const int SalePrice=Sim.Price(Tide::Carrot)*2,BeforeSale=Q.Reserves;
    TestTrue(TEXT("Can sell two carrots"),Sim.Sell(Tide::Carrot,2));
    TestEqual(TEXT("Sale records exact revenue"),Sim.S.Today.Flow[Tide::Sales],SalePrice);
    TestTrue(TEXT("Can borrow working capital"),Sim.Bank(0));
    const int Principal=Sim.S.Debt;
    TestEqual(TEXT("Borrowed principal is a financing inflow"),Sim.S.Today.Flow[Tide::DebtIn],Principal);
    TestTrue(TEXT("Can repay principal"),Sim.Bank(1));
    TestEqual(TEXT("Repayment extinguishes matching principal"),Sim.S.Debt,0);
    TestEqual(TEXT("Repayment is a financing outflow"),Sim.S.Today.Flow[Tide::DebtOut],-Principal);
    TestEqual(TEXT("Wallet reflects operating transactions"),Sim.S.Wallet,Open-(BuyPrice-Abroad)+SalePrice);
    TestEqual(TEXT("Trade and credit at home move no dollars"),Q.Reserves,BeforeSale);
    const int Wallet=Sim.S.Wallet,Stock=Sim.Here().Stocks[Tide::Carrot];
    TestFalse(TEXT("Overdrawn inventory withdrawal is rejected"),Sim.Transfer(Tide::Carrot,Stock+1,false));
    TestFalse(TEXT("Negative sale quantity is rejected"),Sim.Sell(Tide::Carrot,-1));
    TestFalse(TEXT("Invalid item purchase is rejected"),Sim.Buy(-1,1));
    TestEqual(TEXT("Rejected actions preserve wallet"),Sim.S.Wallet,Wallet);
    TestEqual(TEXT("Rejected actions preserve stock"),Sim.Here().Stocks[Tide::Carrot],Stock);
    CheckLedger(*this,Sim,TEXT("Transactions"));
    Sim.Progress(24*60);
    CheckLedger(*this,Sim,TEXT("Transactions settled"));
    TestTrue(TEXT("Transaction session remains serializable"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandDebtTest,"TideIsland.Simulation.FailureAndRestructure",SimFlags)
bool FTideIslandDebtTest::RunTest(const FString&)
{
    for(int Difficulty=0;Difficulty<3;++Difficulty)
    {
        Tide::FSim Sim;Sim.StartGame(Difficulty,211+Difficulty,0);
        const int GraceDays=Difficulty==0?10:Difficulty==1?7:5; // a state is given longer than the resort was, which had seven, four and three
        for(int Day=1;Day<=GraceDays;++Day)
        {
            Sim.Change(Tide::Events,-1000-Sim.S.Wallet);
            Sim.Progress(24*60);
            TestEqual(FString::Printf(TEXT("Difficulty %d deficit count day %d"),Difficulty,Day),Sim.S.Negative,Day);
            TestEqual(FString::Printf(TEXT("Difficulty %d failure threshold day %d"),Difficulty,Day),Sim.S.Insolvent,Day==GraceDays?1:0);
            CheckLedger(*this,Sim,TEXT("Failure progression"));
        }
        const int FrozenDay=Sim.S.Day,FrozenMinute=Sim.S.Minute;
        Sim.Progress(180);
        TestEqual(TEXT("Insolvency freezes the calendar"),Sim.S.Day,FrozenDay);
        TestEqual(TEXT("Insolvency freezes the clock"),Sim.S.Minute,FrozenMinute);
        const int Wallet=Sim.S.Wallet,Debt=Sim.S.Debt;
        TestTrue(TEXT("One emergency restructure is available"),Sim.Bank(2));
        TestEqual(TEXT("Emergency loan restores positive working capital"),Sim.S.Wallet,500);
        TestEqual(TEXT("Emergency capital is added to principal"),Sim.S.Debt-Debt,500-Wallet);
        TestEqual(TEXT("Restructure enables four grace days"),Sim.S.Grace,4);
        TestEqual(TEXT("Restructure clears insolvency"),Sim.S.Insolvent,0);
        TestEqual(TEXT("Restructure resets consecutive deficit days"),Sim.S.Negative,0);
        TestFalse(TEXT("A second restructure is rejected"),Sim.Bank(2));
        const int BeforeInterest=Sim.S.Today.Flow[Tide::Interest];
        Sim.Progress(24*60);
        TestEqual(TEXT("First grace day charges no interest"),Sim.S.History[0].Flow[Tide::Interest],BeforeInterest);
        TestEqual(TEXT("Restructure permits time to resume"),Sim.S.Day,FrozenDay+1);
        TestTrue(TEXT("Recovered session is valid"),Tide::FSim::Valid(Sim.S));
        CheckLedger(*this,Sim,TEXT("Restructured"));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandProductionTest,"TideIsland.Simulation.ProductionDelivery",SimFlags)
bool FTideIslandProductionTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,271,0);
    auto& L=Sim.Here();
    // Milk becomes cheese. A stable gives what it gives, a works runs two batches for every pair of hands, and only with what lies in the store.
    const int RanchId=Sim.Add(L,Tide::Ranch,{2,-2}).Id;
    const int DairyId=Sim.Add(L,Tide::Creamery,{2,0}).Id;
    Sim.Rebuild(L);
    L.ById(RanchId)->Jobs=1;L.ById(DairyId)->Jobs=1;L.Power=100;L.Demand=0;L.Thirst=0;
    auto Row=[](int Kind){for(int I=0;I<Tide::RecipeCount;++I)if(Tide::Recipes[I].Kind==Kind)return Tide::Recipes[I];return Tide::Formula();};
    const auto Milk=Row(Tide::Ranch),Cheese=Row(Tide::Creamery);constexpr int Runs=2;const int Left=Cheese.NA-1;
    if(!TestTrue(TEXT("The dairy lives on what the ranch makes"),Cheese.A==Milk.Out&&Left+Milk.Qty>=Cheese.NA*Runs))return false;
    L.Stocks[Milk.A]=Milk.NA+1;L.Stocks[Milk.Out]=Left;L.Stocks[Cheese.Out]=0;Sim.S.Treasury.Reserves=0; // no dollars: nothing can be fetched from abroad
    const int DepotId=L.Nearest(Tide::Warehouse,{2,-2});
    const int Delivered=L.ById(DepotId)->Delivered;
    Sim.Produce(L,Tide::RunHour(Tide::Ranch));
    TestEqual(TEXT("The ranch uses up its fodder"),L.Stocks[Milk.A],1);
    TestEqual(TEXT("Its milk stays out of the warehouse during transit"),L.Stocks[Milk.Out],Left);
    TestEqual(TEXT("Exactly what it gave is on the way"),CargoQuantity(Sim,0,Milk.Out),Milk.Qty);
    Sim.Produce(L,Tide::RunHour(Tide::Creamery));
    TestEqual(TEXT("The dairy cannot use milk that has not arrived"),CargoQuantity(Sim,0,Cheese.Out),0);
    for(int Hour=0;Hour<8&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Milk appears only after the cart arrives"),L.Stocks[Milk.Out],Left+Milk.Qty);
    TestEqual(TEXT("Depot records delivered volume"),L.ById(DepotId)->Delivered-Delivered,Milk.Qty);
    Sim.Produce(L,Tide::RunHour(Tide::Creamery));
    TestEqual(TEXT("The dairy uses the delivered milk"),L.Stocks[Milk.Out],Left+Milk.Qty-Cheese.NA*Runs);
    TestEqual(TEXT("The dairy dispatches two batches of cheese"),CargoQuantity(Sim,0,Cheese.Out),Cheese.Qty*Runs);
    TestEqual(TEXT("Cheese remains in transit"),L.Stocks[Cheese.Out],0);
    for(int Hour=0;Hour<8&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Cheese arrives without duplication"),L.Stocks[Cheese.Out],Cheese.Qty*Runs);
    Sim.ProcessCargo();
    TestEqual(TEXT("Processing an empty queue preserves stock"),L.Stocks[Cheese.Out],Cheese.Qty*Runs);
    TestTrue(TEXT("Freight expense is recorded"),Sim.S.Today.Flow[Tide::Freight]<0);
    CheckLedger(*this,Sim,TEXT("Production delivery"));
    TestTrue(TEXT("Production session remains valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandFreightTest,"TideIsland.Simulation.SeaFreight",SimFlags)
bool FTideIslandFreightTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,277,0);Sim.Change(Tide::Grants,10000);
    Sim.S.Lands[0].At(Sim.S.Lands[0].Dock)->Kind=Tide::Station;
    Sim.Rebuild(Sim.S.Lands[0]);
    TestTrue(TEXT("First permit opens a second island"),Sim.Travel(1));
    TestTrue(TEXT("Opened island is valid"),Tide::FSim::Valid(Sim.S));
    auto& Source=Sim.S.Lands[0];auto& Target=Sim.S.Lands[1];
    Source.Stocks[Tide::Timber]=40;
    const int Before=Target.Stocks[Tide::Timber],Wallet=Sim.S.Wallet;
    TestTrue(TEXT("Cross-island shipment can be dispatched"),Sim.Dispatch(0,1,Tide::Timber,18));
    TestEqual(TEXT("Departure removes source goods"),Source.Stocks[Tide::Timber],22);
    TestEqual(TEXT("Departure charges the quoted freight fee"),Sim.S.Wallet,Wallet-Sim.FreightFee(18));
    TestEqual(TEXT("Departure preserves destination stock until arrival"),Target.Stocks[Tide::Timber],Before);
    const int Tick=Sim.S.Cargo.Last().Tick;
    Sim.S.Weather=Tide::Gale;Sim.ProcessCargo();
    TestEqual(TEXT("Storm holds unprotected sea cargo"),Sim.S.Cargo.Last().Tick,Tick);
    Sim.S.Resilience=1;Sim.ProcessCargo();
    TestEqual(TEXT("Resilience lets protected cargo advance"),Sim.S.Cargo.Last().Tick,Tick-1);
    Sim.S.Weather=Tide::Sunny;
    for(int Hour=0;Hour<10&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Arrival adds exact shipped volume"),Target.Stocks[Tide::Timber],Before+18);
    TestEqual(TEXT("Arrival increases shipped achievement volume"),Sim.S.TotalShipped,18);
    TestEqual(TEXT("Cargo plus warehouses conserve timber"),Source.Stocks[Tide::Timber]+Target.Stocks[Tide::Timber],40+Before);
    Target.Stocks.Init(0,Tide::CountItems);Target.Stocks[Tide::Grain]=Target.StockCap()-10;
    TestTrue(TEXT("Shipment reserves remaining destination space"),Sim.Dispatch(0,1,Tide::Timber,8));
    const int SourceAfter=Source.Stocks[Tide::Timber],CashAfter=Sim.S.Wallet;
    TestFalse(TEXT("Concurrent shipment cannot overbook reserved space"),Sim.Dispatch(0,1,Tide::Timber,3));
    TestEqual(TEXT("Rejected shipment does not lose goods"),Source.Stocks[Tide::Timber],SourceAfter);
    TestEqual(TEXT("Rejected shipment does not charge freight"),Sim.S.Wallet,CashAfter);
    TestFalse(TEXT("Unowned destination cannot accept shipments"),Sim.Dispatch(0,2,Tide::Timber,1));
    CheckLedger(*this,Sim,TEXT("Sea freight"));
    TestTrue(TEXT("Freight session remains valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandPathTest,"TideIsland.Simulation.PathMap",SimFlags)
bool FTideIslandPathTest::RunTest(const FString&)
{
    Tide::FMap Map;MakeFlatMap(Map);
    int Cost=-1;
    auto Path=Map.Path({-4,0},{4,0},&Cost);
    TestEqual(TEXT("Direct route has eight steps"),Path.Num(),8);
    TestEqual(TEXT("Direct route charges destination tile costs"),Cost,8*24);
    FIntPoint Previous(-4,0);
    for(auto P:Path){TestTrue(TEXT("Every route step is walkable"),Map.Walk(P));TestEqual(TEXT("Route uses cardinal neighbours"),Tide::Range(P,Previous),1);Previous=P;}
    for(int X=-4;X<=4;++X)Map.Cost[Tide::FMap::Id({X,2})]=6;
    for(int Y=0;Y<=2;++Y){Map.Cost[Tide::FMap::Id({-4,Y})]=6;Map.Cost[Tide::FMap::Id({4,Y})]=6;}
    Path=Map.Path({-4,0},{4,0},&Cost);
    TestTrue(TEXT("A longer road route wins on travel cost"),Cost<8*24);
    TestTrue(TEXT("Road route can be longer than the direct route"),Path.Num()>8);
    Map.Solid[Tide::FMap::Id({4,0})]=1;
    Path=Map.Path({-4,0},{4,0},&Cost);
    TestTrue(TEXT("A solid building is approached from adjacent land"),Cost>=0&&!Path.IsEmpty()&&Path.Last()!=FIntPoint(4,0));
    for(int X=-10;X<=10;++X)for(int Y=-10;Y<=10;++Y)if(X>=0)Map.Land[Tide::FMap::Id({X,Y})]=0;
    Path=Map.Path({-4,0},{8,0},&Cost);
    TestTrue(TEXT("Unreachable water destination has no route"),Path.IsEmpty());
    TestEqual(TEXT("Unreachable water destination reports failure"),Cost,-1);
    Path=Map.Path({-11,0},{-4,0},&Cost);
    TestTrue(TEXT("Off-land origin has no route"),Path.IsEmpty());
    TestEqual(TEXT("Off-land origin reports failure"),Cost,-1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandSaveTest,"TideIsland.Simulation.SaveChecksumAndBackup",SimFlags)
bool FTideIslandSaveTest::RunTest(const FString&)
{
    FTemporarySave Save;
    Tide::FSim Sim;Sim.StartGame(1,313,0);
    const int FirstCash=Sim.S.Wallet,FirstMinute=Sim.S.Minute;
    TestTrue(TEXT("First snapshot saves"),Sim.Save(Save.Slot));
    Sim.Change(Tide::Grants,37);Sim.Progress(60);
    const int SecondCash=Sim.S.Wallet,SecondMinute=Sim.S.Minute;
    TestTrue(TEXT("Second snapshot saves and backs up the first"),Sim.Save(Save.Slot));
    TArray<uint8> MainBytes,BackupBytes;
    TestTrue(TEXT("Primary envelope exists"),UGameplayStatics::LoadDataFromSlot(MainBytes,Save.Slot,0));
    TestTrue(TEXT("Backup envelope exists"),UGameplayStatics::LoadDataFromSlot(BackupBytes,Save.Slot+TEXT("_bak"),0));
    Tide::FSim Loaded;Loaded.StartGame(2,997,2);
    TestTrue(TEXT("Primary snapshot loads"),Loaded.Load(Save.Slot));
    TestEqual(TEXT("Primary restores exact wallet"),Loaded.S.Wallet,SecondCash);
    TestEqual(TEXT("Primary restores exact clock"),Loaded.S.Minute,SecondMinute);
    const int Grain=Sim.S.Pack[Tide::Grain];Sim.S.Pack[Tide::Grain]=-1;
    TestFalse(TEXT("Invalid state cannot overwrite a valid save"),Sim.Save(Save.Slot));
    Sim.S.Pack[Tide::Grain]=Grain;
    TArray<uint8> AfterRejectedSave;UGameplayStatics::LoadDataFromSlot(AfterRejectedSave,Save.Slot,0);
    TestTrue(TEXT("Rejected write preserves every existing byte"),AfterRejectedSave==MainBytes);
    if(MainBytes.Num()<20||BackupBytes.Num()<20)return false;
    MainBytes[MainBytes.Num()/2]^=0x5a;
    TestTrue(TEXT("Test corrupts one primary byte"),UGameplayStatics::SaveDataToSlot(MainBytes,Save.Slot,0));
    TestTrue(TEXT("Checksum failure recovers from backup"),Loaded.Load(Save.Slot));
    TestEqual(TEXT("Recovery restores previous wallet"),Loaded.S.Wallet,FirstCash);
    TestEqual(TEXT("Recovery restores previous clock"),Loaded.S.Minute,FirstMinute);
    TestTrue(TEXT("Summary identifies backup recovery"),Tide::FSim::Summary(Save.Slot).Contains(TEXT("备份")));
    BackupBytes.SetNum(8);
    TestTrue(TEXT("Test truncates backup"),UGameplayStatics::SaveDataToSlot(BackupBytes,Save.Slot+TEXT("_bak"),0));
    const int SafeWallet=Loaded.S.Wallet,SafeDay=Loaded.S.Day,SafeRevision=Loaded.SceneRevision;
    TestFalse(TEXT("Corrupted primary and truncated backup are rejected"),Loaded.Load(Save.Slot));
    TestEqual(TEXT("Failed recovery preserves live wallet"),Loaded.S.Wallet,SafeWallet);
    TestEqual(TEXT("Failed recovery preserves live calendar"),Loaded.S.Day,SafeDay);
    TestEqual(TEXT("Failed recovery does not rebuild the live scene"),Loaded.SceneRevision,SafeRevision);
    TestTrue(TEXT("Unreadable slot has no misleading summary"),Tide::FSim::Summary(Save.Slot).IsEmpty());
    CheckLedger(*this,Loaded,TEXT("Recovered snapshot"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandWarehouseTest,"TideIsland.Simulation.WarehouseReservations",SimFlags)
bool FTideIslandWarehouseTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,379,0);
    auto& Land=Sim.Here();
    const int ExtraWarehouse=Sim.Add(Land,Tide::Warehouse,{6,1}).Id;
    Sim.Rebuild(Land);
    Land.Stocks.Init(0,Tide::CountItems);
    // Without the second warehouse the goods would still fit, but not together with what is on the road.
    const int Smaller=Land.StockCap()-200;Land.Stocks[Tide::Grain]=Smaller-20;
    auto& Cargo=Sim.S.Cargo.AddDefaulted_GetRef();
    Cargo.From=Cargo.To=0;Cargo.Item=Tide::Rock;Cargo.Qty=30;Cargo.Tick=Cargo.MaxTicks=3;
    Cargo.Depot=Land.Nearest(Tide::Warehouse,{0,0});
    TestFalse(TEXT("Warehouse demolition preserves reserved inbound space"),Sim.SellBuilding(ExtraWarehouse));
    TestNotNull(TEXT("Rejected demolition preserves warehouse"),Land.ById(ExtraWarehouse));
    // What a works makes has to leave room for what is already coming.
    Land.Stocks[Tide::Grain]=Land.StockCap()-10;Sim.S.Cargo[0].Qty=8;
    Sim.Add(Land,Tide::Fishery,{2,0}).Jobs=4;Sim.Rebuild(Land);Sim.S.Weather=Tide::Sunny;
    Sim.Produce(Land,Tide::RunHour(Tide::Fishery));
    TestEqual(TEXT("A catch that would take the reserved space is not brought in"),CargoQuantity(Sim,0,Tide::Fish),0);
    Sim.S.Cargo[0].Tick=1;Sim.S.Cargo[0].Qty=10;
    for(int Hour=0;Hour<3;++Hour)Sim.ProcessCargo();
    TestTrue(TEXT("Reserved shipment arrives without being stranded"),Sim.S.Cargo.IsEmpty());
    TestEqual(TEXT("Arrival fills exactly the available capacity"),Land.StockTotal(),Land.StockCap());
    TestTrue(TEXT("Demolition works once the room is free"),(Land.Stocks[Tide::Grain]=20,Land.Stocks[Tide::Rock]=0,Sim.SellBuilding(ExtraWarehouse)));
    TestTrue(TEXT("Warehouse session remains valid"),Tide::FSim::Valid(Sim.S));
    CheckLedger(*this,Sim,TEXT("Warehouse reservation"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandInvalidActionsTest,"TideIsland.Simulation.InvalidActionsAreAtomic",SimFlags)
bool FTideIslandInvalidActionsTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,719,0);
    const FTISession Before=Sim.S;
    const FIntPoint Outside(MAX_int32,MIN_int32);
    TestFalse(TEXT("Unknown bank command rejected"),Sim.Bank(MAX_int32));
    TestFalse(TEXT("Invalid buy item rejected"),Sim.Buy(MAX_int32,1));
    TestFalse(TEXT("Invalid sale item rejected"),Sim.Sell(MAX_int32,1));
    TestFalse(TEXT("Invalid transfer item rejected"),Sim.Transfer(MAX_int32,1,true));
    TestFalse(TEXT("Invalid building sale rejected"),Sim.SellBuilding(-1));
    TestFalse(TEXT("Invalid building improvement rejected"),Sim.Improve(-1));
    TestFalse(TEXT("Invalid business toggle rejected"),Sim.Toggle(-1));
    TestFalse(TEXT("Invalid workplace rejected"),Sim.SetJobs(-1,MAX_int32));
    TestFalse(TEXT("Invalid island rejected"),Sim.Travel(MAX_int32));
    TestFalse(TEXT("Invalid freight endpoints rejected"),Sim.Dispatch(-1,MAX_int32,-1,1));
    TestFalse(TEXT("Invalid recurring route rejected"),Sim.Route(-1,-1,1));
    TestFalse(TEXT("Invalid construction kind rejected"),Sim.Build(-1,{2,-2},0,0));
    TestFalse(TEXT("Off-map construction rejected"),Sim.Build(Tide::Road,Outside,0,0));
    TestFalse(TEXT("Off-map zoning rejected"),Sim.Paint(Outside,1,0));
    Sim.Progress(MIN_int32);
    TestEqual(TEXT("Invalid quote returns zero price"),Sim.Ask(-1),0);
    TestEqual(TEXT("Oversized quote index returns zero price"),Sim.Ask(MAX_int32),0);
    TestEqual(TEXT("Off-map approach safely preserves fallback"),Sim.Map().Approach(Outside,{0,0}),FIntPoint(0,0));
    TestEqual(TEXT("Rejected actions preserve wallet"),Sim.S.Wallet,Before.Wallet);
    TestEqual(TEXT("Rejected actions preserve debt"),Sim.S.Debt,Before.Debt);
    TestEqual(TEXT("Rejected actions preserve clock"),Sim.S.Minute,Before.Minute);
    TestEqual(TEXT("Rejected actions preserve identifier sequence"),Sim.S.Next,Before.Next);
    TestTrue(TEXT("Rejected actions preserve all bag goods"),Sim.S.Pack==Before.Pack);
    TestTrue(TEXT("Rejected actions preserve all warehouse goods"),Sim.Here().Stocks==Before.Lands[0].Stocks);
    TestTrue(TEXT("Rejected actions preserve every ledger category"),Sim.S.Today.Flow==Before.Today.Flow);
    FTISession Invalid=Before;Invalid.Treasury.Taxes[Tide::TaxIncome]=-1;
    TestFalse(TEXT("A tax below zero cannot enter through a save"),Tide::FSim::Valid(Invalid));
    Invalid=Before;Invalid.Lands[0].Prices[Tide::Grain]=-1;
    TestFalse(TEXT("Negative market prices cannot enter through a save"),Tide::FSim::Valid(Invalid));
    Invalid=Before;Invalid.Lands[0].Reserve[Tide::Grain]=-1;
    TestFalse(TEXT("Negative stock reserves cannot enter through a save"),Tide::FSim::Valid(Invalid));
    Invalid=Before;Invalid.Lands[0].Places[0].Hours=-1;
    TestFalse(TEXT("Negative construction time cannot freeze a saved building"),Tide::FSim::Valid(Invalid));
    Invalid=Before;Invalid.Lands[0].People[0].Home=Invalid.Lands[0].Places[0].Id;
    TestFalse(TEXT("Road tiles cannot be loaded as resident homes"),Tide::FSim::Valid(Invalid));
    Invalid=Before;Invalid.Today.Flow[Tide::Sales]=MAX_int32;Invalid.Today.Flow[Tide::Lease]=MAX_int32;
    TestFalse(TEXT("Overflowing ledger data cannot pass save validation"),Tide::FSim::Valid(Invalid));
    Tide::StateRuns(Sim);const int Market=Sim.Here().Nearest(Tide::Market,{0,0});
    TestTrue(TEXT("Large positive workplace adjustment is clamped safely"),Sim.SetJobs(Market,MAX_int32));
    TestEqual(TEXT("Positive adjustment cannot overflow into zero jobs"),Sim.Here().ById(Market)->TargetJobs,Tide::Plans[Tide::Market].Jobs);
    TestTrue(TEXT("Large negative workplace adjustment is clamped safely"),Sim.SetJobs(Market,MIN_int32));
    TestEqual(TEXT("Negative adjustment stops at zero jobs"),Sim.Here().ById(Market)->TargetJobs,0);
    TestTrue(TEXT("Rejected actions leave a valid playable state"),Tide::FSim::Valid(Sim.S));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandApproachTest,"TideIsland.Simulation.ReachableBuildingApproach",SimFlags)
bool FTideIslandApproachTest::RunTest(const FString&)
{
    Tide::FMap Map;MakeFlatMap(Map);
    FTILand Land;Land.Id=0;
    auto Block=[&](FIntPoint Cell)
    {
        auto& Place=Land.Places.AddDefaulted_GetRef();Place.Kind=Tide::Home;Place.Cell=Cell;
    };
    Block({0,0});Block({-2,0});Block({-1,-1});Block({-1,1});
    Map.Rebuild(Land,1);
    const FIntPoint Origin(-4,0),Goal(0,0),Pocket(-1,0);
    TestTrue(TEXT("Sealed pocket itself is walkable"),Map.Walk(Pocket));
    TestTrue(TEXT("Sealed pocket has a different connected component"),Map.Components[Tide::FMap::Id(Pocket)]!=Map.Components[Tide::FMap::Id(Origin)]);
    const FIntPoint Approach=Map.Approach(Goal,Origin);
    TestTrue(TEXT("Building approach avoids the sealed nearest pocket"),Approach!=Pocket);
    TestTrue(TEXT("Chosen approach is reachable from the walker"),Map.Components[Tide::FMap::Id(Approach)]==Map.Components[Tide::FMap::Id(Origin)]);
    int Cost=-1;const auto Path=Map.Path(Origin,Goal,&Cost);
    TestTrue(TEXT("A building remains reachable from another side"),Cost>=0&&!Path.IsEmpty());
    if(!Path.IsEmpty())TestTrue(TEXT("Route ends beside the target building"),FVector2D::Distance(Tide::Pt(Path.Last()),Tide::Pt(Goal))<=1.5);
    Land.Places.RemoveAt(1);Map.Rebuild(Land,1);
    TestTrue(TEXT("Removing a barrier refreshes connectivity"),Map.Components[Tide::FMap::Id(Pocket)]==Map.Components[Tide::FMap::Id(Origin)]);
    TestEqual(TEXT("Reopened nearest approach is available again"),Map.Approach(Goal,Origin),Pocket);
    Tide::FSim Sim;Sim.StartGame(1,727,0);
    auto& Village=Sim.Here();Village.At({0,0})->Kind=Tide::Home;
    Sim.Add(Village,Tide::Home,{2,0});Sim.Rebuild(Village);
    const FIntPoint MarketPocket(1,0),Street(-3,0);
    TestTrue(TEXT("Resident fixture has a walkable isolated market-side pocket"),Sim.Map().Walk(MarketPocket)&&Sim.Map().Walk(Street));
    int Down=0;for(int Index=0;Index<4;++Index)if(Tide::Cardinal[Index]==FIntPoint(0,-1))Down=Index;
    FTIPerson* Shopper=Village.People.FindByPredicate([](const auto& Person){return Person.Id%3!=0;});
    TestNotNull(TEXT("Fixture has a resident who varies shop approach"),Shopper);if(!Shopper)return false;
    const int ShopperId=Shopper->Id;
    const int Day=1+((Down-ShopperId-1)%4+4)%4;
    BeginFixtureDay(Sim,Day);Sim.S.Minute=12*60;
    Shopper->Position=Tide::Pt(Street);Sim.S.Player=Tide::Pt(Street);Sim.Schedule(Village);
    Shopper=Village.Person(ShopperId);
    TestTrue(TEXT("Shopper can reach the market despite a sealed decorative side"),!Shopper->Path.IsEmpty());
    if(!Shopper->Path.IsEmpty())TestTrue(TEXT("Resident variation does not select a disconnected pocket"),Shopper->Path.Last()!=MarketPocket);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandHouseholdTest,"TideIsland.Simulation.HouseholdHousing",SimFlags)
bool FTideIslandHouseholdTest::RunTest(const FString&)
{
    Tide::FSim Opening;Opening.StartGame(1,751,0);
    const auto& Parents=Opening.Here().People;
    TestEqual(TEXT("Opening child lives with its parent"),Parents[6].Home,Parents[0].Home);
    TestEqual(TEXT("Opening partners share a home"),Parents[1].Home,Parents[0].Home);
    TestEqual(TEXT("Opening child identifies its actual parent"),Parents[6].Parent,Parents[0].Id);
    TestEqual(TEXT("Opening parent has a plausible adult age"),Parents[0].Age,36);
    TestEqual(TEXT("Opening partner has a plausible adult age"),Parents[1].Age,34);
    for(int ParentIndex=0;ParentIndex<2;++ParentIndex)
    {
        TestTrue(TEXT("Opening parent was an adult when the child was born"),Parents[ParentIndex].Age-Parents[6].Age>=18);
        TestEqual(TEXT("Opening parent's birth date matches its displayed age"),(Opening.S.Day-Parents[ParentIndex].Born)/(Tide::SeasonDays*4),Parents[ParentIndex].Age);
    }
    Tide::FSim Sim;Sim.StartGame(1,757,0);
    auto& Land=Sim.Here();Land.People.SetNum(3);
    auto& First=Land.People[0];auto& Second=Land.People[1];auto& Child=Land.People[2];
    const int FamilyHome=First.Home;
    First.Age=30;Second.Age=30;Child.Age=5;Child.Parent=First.Id;
    First.Partner=Second.Id;Second.Partner=First.Id;
    for(auto& Person:Land.People){Person.Owner=false;Person.Balance=100;Person.Mood=85;Person.Hunger=90;}
    const int ChildHome=Sim.Add(Land,Tide::Home,{2,-2}).Id;
    Child.Home=ChildHome;
    const int StrangerHome=Sim.Add(Land,Tide::Home,{2,0}).Id;
    Sim.AddImmigrant(Land,StrangerHome,28);const int Stranger=Land.People.Last().Id;
    const int PrivateHome=Sim.Add(Land,Tide::Home,{6,1}).Id;
    Sim.AddImmigrant(Land,PrivateHome,40);Land.ById(PrivateHome)->Owner=Land.People.Last().Id;const int Householder=Land.People.Last().Id;
    const int ParentId=Land.People[0].Id,ChildId=Land.People[2].Id;
    const int BeforeFirst=Land.Person(ParentId)->Home,BeforeChild=Land.Person(ChildId)->Home;
    TestFalse(TEXT("Family cannot move into another person's private house"),Sim.MoveHousehold(Land,ParentId,PrivateHome));
    TestEqual(TEXT("Rejected private move preserves parent home"),Land.Person(ParentId)->Home,BeforeFirst);
    TestEqual(TEXT("Rejected private move preserves child home"),Land.Person(ChildId)->Home,BeforeChild);
    TestFalse(TEXT("Family move cannot displace an unrelated resident"),Sim.MoveHousehold(Land,ParentId,StrangerHome));
    TestEqual(TEXT("Rejected occupied move preserves the unrelated resident"),Land.Person(Stranger)->Home,StrangerHome);
    TestTrue(TEXT("Family can reunite in a house that fits all three"),Sim.MoveHousehold(Land,ParentId,FamilyHome));
    TestEqual(TEXT("Child moves with both parents"),Land.Person(ChildId)->Home,FamilyHome);
    TestEqual(TEXT("Partner moves with the household"),Land.People[1].Home,FamilyHome);
    TestFalse(TEXT("Family stays put when no larger suitable home exists"),Sim.SettleHouseholds(Land));
    TestEqual(TEXT("Unavailable family housing does not split parent home"),Land.Person(ParentId)->Home,FamilyHome);
    TestEqual(TEXT("Unavailable family housing does not split child home"),Land.Person(ChildId)->Home,FamilyHome);
    const int Apartment=Sim.Add(Land,Tide::Apt,{6,0}).Id;
    TestTrue(TEXT("Growing family is settled before immigrants"),Sim.SettleHouseholds(Land));
    TestEqual(TEXT("Growing family chooses a home with room for a child"),Land.Person(ParentId)->Home,Apartment);
    TestEqual(TEXT("Family settlement keeps the dependent child together"),Land.Person(ChildId)->Home,Apartment);
    TestEqual(TEXT("One bed is reserved for a growing family"),Land.FamilyReservations(Apartment),1);
    const int Vacancy=Land.ImmigrantVacancy();
    TestTrue(TEXT("Unreserved public housing remains available"),Vacancy>0);
    const int PrivateOccupants=Land.Occupants(PrivateHome);
    Land.NextMigrant=0;Land.Clean=95;Land.Thirst=0;
    Sim.Development(Land);
    TestEqual(TEXT("Immigration never occupies somebody else's private home"),Land.Occupants(PrivateHome),PrivateOccupants);
    TestTrue(TEXT("Family reserve survives immigration"),Land.ById(Apartment)->Capacity()-Land.Occupants(Apartment)>=Land.FamilyReservations(Apartment));
    TestEqual(TEXT("Family movement does not transfer title ownership"),Land.ById(PrivateHome)->Owner,Householder);
    /* What somebody builds to let takes tenants, though its owner lives elsewhere */
    const int LetHome=Sim.Add(Land,Tide::Home,{8,3}).Id;const int Before=Land.ImmigrantVacancy();Land.ById(LetHome)->Owner=Stranger;
    TestEqual(TEXT("A landlord's empty house counts as free"),Land.ImmigrantVacancy(),Before);
    for(auto& B:Land.Places)if(Tide::IsHome(B.Kind)&&B.Id!=LetHome&&B.Id!=PrivateHome)while(Land.Occupants(B.Id)<B.Capacity())Sim.AddImmigrant(Land,B.Id,75); /* nobody who would be looking for work */
    for(int Day=0;Day<6&&Land.Occupants(LetHome)==0;++Day){Land.NextMigrant=0;Land.Clean=95;Land.Thirst=0;for(auto& R:Land.People)R.Mood=85;Sim.Development(Land);}
    TestTrue(TEXT("Newcomers rent from a landlord"),Land.Occupants(LetHome)>0);
    TestTrue(TEXT("Household changes preserve a valid session"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandBirthTest,"TideIsland.Simulation.FamilyBirthConditions",SimFlags)
bool FTideIslandBirthTest::RunTest(const FString&)
{
    auto MakeFamily=[](int Seed)
    {
        Tide::FSim Sim;Sim.StartGame(1,Seed,0);auto& Land=Sim.Here();Land.People.SetNum(2);
        const int Home=Land.People[0].Home;
        for(auto& Person:Land.People){Person.Home=Home;Person.Age=30;Person.Born=Sim.S.Day-30*56;Person.Mood=90;Person.Hunger=90;Person.Balance=100;Person.Trait=1;Person.Unhappy=0;Person.FriendId=0;Person.Relationship=0;Person.Owner=false;}
        Land.People[0].Partner=Land.People[1].Id;Land.People[1].Partner=Land.People[0].Id;
        Land.Clean=95;Land.Thirst=0;Land.Power=100;Land.Demand=0;
        return Sim;
    };
    Tide::FSim Family=MakeFamily(769);
    for(int Attempt=0;Attempt<512&&Family.Here().People.Num()==2;++Attempt)
    {
        for(auto& Person:Family.Here().People){Person.Mood=90;Person.Hunger=90;Person.Balance=100;Person.Unhappy=0;}
        Family.Life(Family.Here());
    }
    TestEqual(TEXT("A well-served cohabiting couple can have a baby"),Family.Here().People.Num(),3);
    if(Family.Here().People.Num()!=3)return false;
    const int Parent=Family.Here().People[0].Id,Home=Family.Here().People[0].Home;
    const auto& Baby=Family.Here().People.Last();
    TestEqual(TEXT("Baby records its resident parent"),Baby.Parent,Parent);
    TestEqual(TEXT("Baby lives in the family home"),Baby.Home,Home);
    TestEqual(TEXT("Baby starts at age zero"),Baby.Age,0);
    TestEqual(TEXT("Baby's birthday is the actual simulation day"),Baby.Born,Family.S.Day);
    Family.Here().ById(Home)->Level=2;
    for(int Day=2;Day<=14;++Day)
    {
        BeginFixtureDay(Family,Day);
        for(int Attempt=0;Attempt<12;++Attempt)
        {
            for(auto& Person:Family.Here().People){Person.Mood=90;Person.Hunger=90;Person.Balance=100;Person.Unhappy=0;}
            Family.Life(Family.Here());
        }
    }
    TestEqual(TEXT("Family spacing prevents another birth within fourteen days"),Family.Here().People.Num(),3);
    BeginFixtureDay(Family,15);
    for(int Attempt=0;Attempt<512&&Family.Here().People.Num()==3;++Attempt)
    {
        for(auto& Person:Family.Here().People){Person.Mood=90;Person.Hunger=90;Person.Balance=100;Person.Unhappy=0;}
        Family.Life(Family.Here());
    }
    TestEqual(TEXT("A later birth is possible after spacing and with an extra bed"),Family.Here().People.Num(),4);
    for(int Case=0;Case<5;++Case)
    {
        Tide::FSim Blocked=MakeFamily(773+Case);auto& Land=Blocked.Here();
        if(Case==0)Land.People[1].Home=Blocked.Add(Land,Tide::Home,{2,-2}).Id;
        if(Case==1)Land.People[1].Age=50;
        if(Case==2)Land.Thirst=1;
        if(Case==3)Land.People[1].Hunger=49;
        if(Case==4)Land.People[0].Hunger=49;
        for(int Attempt=0;Attempt<96;++Attempt)
        {
            for(auto& Person:Land.People){Person.Mood=90;Person.Balance=100;Person.Unhappy=0;}
            Blocked.Life(Land);
        }
        TestEqual(FString::Printf(TEXT("Unsuitable family condition %d cannot produce a birth"),Case),Land.People.Num(),2);
    }
    TestTrue(TEXT("Birth and spacing preserve valid persistence"),Tide::FSim::Valid(Family.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandOutdoorNavigationTest,"TideIsland.Simulation.CampAndLeisureNavigation",SimFlags)
bool FTideIslandOutdoorNavigationTest::RunTest(const FString&)
{
    Tide::FSim CampSim;CampSim.StartGame(1,947,0);
    const FIntPoint Tent(2,-2);
    const int CampId=CampSim.Add(CampSim.Here(),Tide::Camp,Tent).Id;
    CampSim.Here().ById(CampId)->Priority=2;CampSim.Rebuild(CampSim.Here());CampSim.Assign(CampSim.Here());
    TestFalse(TEXT("Roofed camp tent is not classified as an open ground tile"),Tide::OpenTile(Tide::Camp));
    TestTrue(TEXT("Public parks remain open ground tiles"),Tide::OpenTile(Tide::Park));
    TestTrue(TEXT("Crop fields remain open ground tiles"),Tide::OpenTile(Tide::Field));
    TestFalse(TEXT("Player cannot stand at the geometric tent centre"),CampSim.Map().Stand(Tide::Pt(Tent)));
    TestFalse(TEXT("Camp centre is excluded from grid walking"),CampSim.Map().Walk(Tent));
    const FIntPoint Approach=CampSim.Map().Approach(Tent,{0,0});
    TestTrue(TEXT("Player approaches the tent from walkable surrounding land"),Approach!=Tent&&CampSim.Map().Walk(Approach));
    TestEqual(TEXT("Tent entrance approach remains adjacent"),Tide::Range(Approach,Tent),1);
    int Cost=-1;const auto PlayerPath=CampSim.Map().Path({0,0},Tent,&Cost);
    TestTrue(TEXT("Tent remains reachable without entering its roof volume"),Cost>=0&&!PlayerPath.IsEmpty());
    for(auto Tile:PlayerPath)TestTrue(TEXT("Player route never crosses the occupied tent centre"),Tile!=Tent);
    auto* Worker=CampSim.Here().People.FindByPredicate([&](const auto& Person){return Person.Work==CampId;});
    TestNull(TEXT("A campsite runs without staff"),Worker);
    // Somebody still walks over to tidy up. Their route must respect the tent.
    Worker=CampSim.Here().People.FindByPredicate([](const auto& Person){return Person.Adult();});if(!TestNotNull(TEXT("An adult is around to visit the camp"),Worker))return false;
    Worker->Work=CampId;
    const int WorkerId=Worker->Id;Worker->Position=FVector2D::ZeroVector;
    CampSim.S.Minute=9*60;CampSim.Schedule(CampSim.Here());Worker=CampSim.Here().Person(WorkerId);
    TestEqual(TEXT("Camp worker keeps the actual camp as the scheduled destination"),Worker->Destination,CampId);
    TestTrue(TEXT("Camp worker has a reachable exterior stop"),!Worker->Path.IsEmpty());
    for(auto Tile:Worker->Path)TestTrue(TEXT("Camp worker route avoids the tent centre"),Tile!=Tent);
    CampSim.MovePeople(CampSim.Here(),100.);Worker=CampSim.Here().Person(WorkerId);
    TestTrue(TEXT("Camp worker finishes outside the tent footprint"),FMath::Max(FMath::Abs(Worker->Position.X-Tent.X),FMath::Abs(Worker->Position.Y-Tent.Y))>.70);
    TestTrue(TEXT("Camp worker final position is valid standing land"),CampSim.Map().Stand(Worker->Position));
    FTISession OldStanding=CampSim.S;OldStanding.Player=Tide::Pt(Tent);
    TestTrue(TEXT("Restoring an older tent-centre position rebuilds navigation without a format change"),CampSim.Restore(OldStanding));
    TestTrue(TEXT("Restore moves the player outside the now-occupied tent centre"),Tide::Cell(CampSim.S.Player)!=Tent&&CampSim.Map().Stand(CampSim.S.Player));
    TestTrue(TEXT("Camp navigation correction preserves a save-valid session"),Tide::FSim::Valid(CampSim.S));

    for(int Kind:{Tide::Park,Tide::Fountain})
    {
        Tide::FSim LeisureSim;LeisureSim.StartGame(1,953+Kind,0);auto& Land=LeisureSim.Here();
        Land.Places.RemoveAll([](const auto& Place){return Place.Kind==Tide::Park||Place.Kind==Tide::Fountain||Place.Kind==Tide::Garden;});
        const FIntPoint Centre(2,0),SafeStop(2,-1);
        const int PlaceId=LeisureSim.Add(Land,Kind,Centre).Id;LeisureSim.Rebuild(Land);
        // A single open side exercises water and blocked-neighbour handling.
        LeisureSim.Map().Land[Tide::FMap::Id({1,0})]=0;
        LeisureSim.Map().Solid[Tide::FMap::Id({3,0})]=1;
        TestFalse(TEXT("Leisure fixture contains a water-side neighbour"),LeisureSim.Map().Walk({1,0}));
        TestFalse(TEXT("Leisure fixture contains a blocked-side neighbour"),LeisureSim.Map().Walk({3,0}));
        TestTrue(TEXT("Leisure fixture retains a reachable dry side"),LeisureSim.Map().Walk(SafeStop));
        for(auto& Person:Land.People){Person.Position=FVector2D::ZeroVector;Person.FriendId=0;}
        LeisureSim.S.Minute=19*60;LeisureSim.Schedule(Land);
        int Visitors=0;
        for(const auto& Person:Land.People)if(Person.Destination==PlaceId)
        {
            ++Visitors;
            TestEqual(TEXT("Public leisure visit keeps the intended destination"),Person.Mode,int(Tide::Leisure));
            TestTrue(TEXT("Leisure visit has an exterior dry-land route"),!Person.Path.IsEmpty());
            if(!Person.Path.IsEmpty())TestEqual(TEXT("Leisure visit chooses the sole reachable side instead of basin or hedge centre"),Person.Path.Last(),SafeStop);
        }
        TestTrue(TEXT("Fixture exercises actual scheduled leisure visitors"),Visitors>0);
        if(Kind==Tide::Park)TestEqual(TEXT("Every resident ID variant avoids the central park feature"),Visitors,Land.People.Num());
        LeisureSim.MovePeople(Land,100.);
        for(const auto& Person:Land.People)if(Person.Destination==PlaceId)
        {
            TestEqual(TEXT("Resident ends beside the public feature"),Tide::Cell(Person.Position),SafeStop);
            TestTrue(TEXT("Resident does not stand inside the central fountain or planting"),FVector2D::Distance(Person.Position,Tide::Pt(Centre))>.70);
            TestTrue(TEXT("Resident finishes on actual walkable land"),LeisureSim.Map().Walk(Tide::Cell(Person.Position)));
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandLongRunTest,"TideIsland.Simulation.LongRun120Days",SimFlags)
bool FTideIslandLongRunTest::RunTest(const FString&)
{
    for(int Difficulty=0;Difficulty<3;++Difficulty)
    {
        Tide::FSim Sim;Sim.StartGame(Difficulty,401+Difficulty*113,Difficulty);
        // A recorded test grant isolates long-term integrity from balance tuning.
        Sim.Change(Tide::Grants,1000000);
        Sim.S.Lands[0].At(Sim.S.Lands[0].Dock)->Kind=Tide::Station;
        Sim.Rebuild(Sim.S.Lands[0]);
        TestTrue(TEXT("Long-run opens farm island"),Sim.Travel(1));
        TestTrue(TEXT("Long-run opens reef island"),Sim.Travel(2));
        for(int Day=0;Day<120;++Day)
        {
            // Nobody campaigns here. Being voted out stops the clock, see ElectionLost, so this president is let off.
            Sim.S.Politics.Lost=false;
            const int BeforeDay=Sim.S.Day;
            Sim.Progress(24*60);
            if(!TestEqual(FString::Printf(TEXT("Difficulty %d run %d calendar advances"),Difficulty,Day),Sim.S.Day,BeforeDay+1))return false;
            if(!TestTrue(FString::Printf(TEXT("Difficulty %d day %d valid session"),Difficulty,Sim.S.Day),Tide::FSim::Valid(Sim.S)))return false;
            CheckLedger(*this,Sim,FString::Printf(TEXT("Difficulty %d day %d"),Difficulty,Sim.S.Day));
            for(const auto& Land:Sim.S.Lands)if(Land.Owned)
            {
                // Nobody moves in without a bed. A house that burnt down or lost its roof still counts, its people sleep somewhere until it stands again.
                int Beds=0;for(auto Place:Land.Places)if(Tide::IsHome(Place.Kind)){Place.Hours=0;Place.Online=true;Beds+=Place.Capacity();}
                TestTrue(FString::Printf(TEXT("Population never exceeds housing: difficulty %d, day %d, island %d, %d people, %d beds, %d ready"),Difficulty,Sim.S.Day,Land.Id,Land.People.Num(),Beds,Land.Housing()),Land.People.Num()<=Beds);
                for(int Stock:Land.Stocks)TestTrue(TEXT("Long-run goods never become negative"),Stock>=0);
                for(const auto& Person:Land.People)
                {
                    TestTrue(TEXT("Long-run mood stays in range"),Person.Mood>=0&&Person.Mood<=100);
                    TestTrue(TEXT("Long-run hunger stays in range"),Person.Hunger>=0&&Person.Hunger<=100);
                    TestFalse(TEXT("Resident positions remain finite"),Person.Position.ContainsNaN());
                }
            }
        }
        TestEqual(TEXT("Runs 120 complete day settlements"),Sim.S.Day,121);
        TestEqual(TEXT("Retains a bounded thirty-day ledger"),Sim.S.History.Num(),30);
        TestEqual(TEXT("Three owned islands remain active"),Sim.S.Owned(),3);
        TestEqual(TEXT("Long run reaches year three"),Sim.S.Year(),3);
        TestTrue(TEXT("Long run remains solvent with its test grant"),Sim.S.Insolvent==0);
        AddInfo(FString::Printf(TEXT("Difficulty %d completed 120 days across three islands, population %d, wallet %d"),Difficulty,Sim.S.Population(),Sim.S.Wallet));
    }
    return true;
}
#endif
