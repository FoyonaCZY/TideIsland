#if WITH_DEV_AUTOMATION_TESTS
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

bool Commission(Tide::FSim& Sim,int Kind,int CashReserve=0)
{
    for(int Radius=1;Radius<=20;++Radius)
    for(int X=-Radius;X<=Radius;++X)for(int Y=-Radius;Y<=Radius;++Y)
    {
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Radius)continue;
        const FIntPoint Tile(X,Y);
        const auto Quote=Sim.Quote(Kind,Tile);
        if(Quote.Valid()&&Sim.S.Wallet>=Quote.Price+CashReserve)return Sim.Build(Kind,Tile,0,0);
    }
    return false;
}

void WalkPlayerTo(Tide::FSim& Sim,FIntPoint Goal)
{
    const auto Route=Sim.Map().Path(Tide::Cell(Sim.S.Player),Goal);
    for(auto Tile:Route)
    {
        if(Sim.S.Minute>=20*60||Sim.S.Insolvent)break;
        Sim.S.Player=Tide::Pt(Tile);
        Sim.Progress(2);
    }
}

void TendKitchenGarden(Tide::FSim& Sim)
{
    TArray<int> Fields;
    for(const auto& Place:Sim.Here().Places)if(Place.Kind==Tide::Field&&Place.Ready())Fields.Add(Place.Id);
    Sim.S.SelectedSeed=0;
    for(int Id:Fields)
    {
        auto* Field=Sim.Here().ById(Id);
        if(!Field||Sim.S.Energy<15||Sim.S.Minute>=20*60)break;
        WalkPlayerTo(Sim,Field->Cell);
        if(Field->Ripe())Sim.Harvest(*Field);
        if(Field->Crop<0)
        {
            if(!Sim.S.Pack[Tide::GrainSeed]&&Sim.S.Wallet>50)Sim.Buy(Tide::GrainSeed,10);
            if(Sim.S.Pack[Tide::GrainSeed])Sim.Harvest(*Field);
        }
        if(Field->Crop>=0&&!Field->Ripe()&&Field->WaterDay!=Sim.S.Day&&Sim.S.Weather!=Tide::Showers)Sim.Harvest(*Field,true);
    }
}

void ClaimEarnedChapters(Tide::FSim& Sim)
{
    while(Sim.S.Chapter<Tide::StoryCount&&Sim.Objective()>=100)if(!Sim.ChapterReward())break;
}

void BeginFixtureDay(Tide::FSim& Sim,int Day)
{
    Sim.S.Day=Day;Sim.S.Minute=Tide::DayStart;
    Sim.S.Today=FTIDay();Sim.S.Today.Day=Day;Sim.S.Today.Open=Sim.S.Wallet;
    Sim.S.Today.Flow.Init(0,Tide::CountLedger);
}

FTICommission& AddCommissionFixture(Tide::FSim& Sim,ETICommissionKind Kind,int Island,int Target=10)
{
    auto& Commission=Sim.S.Commissions.AddDefaulted_GetRef();
    Commission.Id=Sim.S.Next++;Commission.Kind=Kind;Commission.Island=Island;
    Commission.StartDay=Sim.S.Day;Commission.DueDay=Sim.S.Day+6;
    Commission.Target=Target;Commission.Reward=250;Commission.Fame=2;
    Sim.S.CommissionCycle=1;Sim.S.CommissionRefreshDay=Sim.S.Day+7;
    return Commission;
}

bool WriteEnvelope(const FString& Slot,const FTISession& State,int LegacyVersion=0)
{
    auto* Save=NewObject<UIslandSave>();Save->State=State;Save->Stamp=TEXT("automation fixture");
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(Save,Bytes))return false;
    if(LegacyVersion)
    {
        struct FLegacyArchive final : FObjectAndNameAsStringProxyArchive
        {
            mutable int Skipped=0;
            int LegacyVersion;
            explicit FLegacyArchive(FArchive& Inner,int InVersion):FObjectAndNameAsStringProxyArchive(Inner,false),LegacyVersion(InVersion){}
            bool ShouldSkipProperty(const FProperty* Property)const override
            {
                const FName Name=Property->GetFName();
                const bool CommissionField=Property->GetOwnerStruct()==FTISession::StaticStruct()&&(Name==TEXT("Commissions")||Name==TEXT("CommissionCycle")||Name==TEXT("CommissionRefreshDay")||Name==TEXT("TotalCommissions"));
                const bool StoryField=Property->GetOwnerStruct()==FTIPerson::StaticStruct()&&(Name==TEXT("StoryArc")||Name==TEXT("StoryStage")||Name==TEXT("ActiveStoryId"));
                const bool Skip=StoryField||(LegacyVersion<=4&&CommissionField);
                Skipped+=Skip;
                return Skip;
            }
        };
        auto Reader=UGameplayStatics::StripSaveGameHeader(Bytes);
        const int64 HeaderSize=Reader.Tell();
        if(HeaderSize<=0||HeaderSize>=Bytes.Num())return false;
        Bytes.SetNum(static_cast<int32>(HeaderSize));
        FMemoryWriter Writer(Bytes,true);Writer.Seek(HeaderSize);
        FLegacyArchive Archive(Writer,LegacyVersion);Save->Serialize(Archive);
        if(Archive.IsError()||Archive.Skipped<(LegacyVersion<=4?7:3))return false;
    }
    const uint32 Crc=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Bytes.Append(reinterpret_cast<const uint8*>(&Crc),sizeof(Crc));
    return UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandSimulationTest,"TideIsland.Simulation.DayEconomy",SimFlags)
bool FTideIslandSimulationTest::RunTest(const FString&)
{
    Tide::FSim Sim;
    Sim.StartGame(1,173,0);
    TestEqual(TEXT("Starts on the main island"),Sim.S.Local,0);
    TestEqual(TEXT("Starts with twelve residents"),Sim.Here().People.Num(),12);
    TestTrue(TEXT("Starting map has roads"),Sim.Here().Built(Tide::Road)>0);
    TestTrue(TEXT("Starting stock has wheat seed"),Sim.S.Pack[Tide::GrainSeed]>0);
    Sim.Progress(60);
    TestEqual(TEXT("One hour advances from the opening 07:00"),Sim.S.Minute,Tide::DayStart+120);
    TestTrue(TEXT("Opening state passes save validation"),Tide::FSim::Valid(Sim.S));
    CheckLedger(*this,Sim,TEXT("Opening hour"));
    TestTrue(TEXT("A connected road can be commissioned"),Sim.Build(Tide::Road,FIntPoint(7,2),0,0));
    const FTIPlace* Road=Sim.Here().At(FIntPoint(7,2));
    TestNotNull(TEXT("Commissioned road appears in the island"),Road);
    if(Road)TestTrue(TEXT("Construction begins with outstanding work"),Road->Hours>0);
    const int StartDay=Sim.S.Day;
    Sim.Progress(24*60);
    TestEqual(TEXT("A long step settles exactly one day"),Sim.S.Day,StartDay+1);
    TestEqual(TEXT("A settled day stops at the next morning"),Sim.S.Minute,Tide::DayStart);
    TestTrue(TEXT("Day end produces a valid state"),Tide::FSim::Valid(Sim.S));
    TestTrue(TEXT("Mood remains bounded"),Sim.Here().Happy()>=0&&Sim.Here().Happy()<=100);
    TestTrue(TEXT("Starting settlement remains navigable"),!Sim.Map().Path(Tide::Cell(Sim.S.Player),FIntPoint(1,1)).IsEmpty());
    CheckLedger(*this,Sim,TEXT("Day settlement"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandLedgerTest,"TideIsland.Simulation.LedgerConservation",SimFlags)
bool FTideIslandLedgerTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,181,0);
    const int Open=Sim.S.Wallet;
    const int BuyPrice=Sim.Ask(Tide::Carrot)*3;
    TestTrue(TEXT("Can buy three carrots"),Sim.Buy(Tide::Carrot,3));
    TestEqual(TEXT("Purchase records its exact debit"),Sim.S.Today.Flow[Tide::Costs],-BuyPrice);
    TestTrue(TEXT("Can deposit carrots"),Sim.Transfer(Tide::Carrot,3,true));
    const int BeforeTransfer=Sim.S.Wallet;
    TestTrue(TEXT("Can withdraw two carrots"),Sim.Transfer(Tide::Carrot,2,false));
    TestEqual(TEXT("Inventory transfer does not create cash"),Sim.S.Wallet,BeforeTransfer);
    const int SalePrice=Sim.Price(Tide::Carrot)*2;
    TestTrue(TEXT("Can sell two carrots"),Sim.Sell(Tide::Carrot,2));
    TestEqual(TEXT("Sale records exact revenue"),Sim.S.Today.Flow[Tide::Sales],SalePrice);
    TestTrue(TEXT("Can borrow working capital"),Sim.Bank(0));
    const int Principal=Sim.S.Debt;
    TestEqual(TEXT("Borrowed principal is a financing inflow"),Sim.S.Today.Flow[Tide::DebtIn],Principal);
    TestTrue(TEXT("Can repay principal"),Sim.Bank(1));
    TestEqual(TEXT("Repayment extinguishes matching principal"),Sim.S.Debt,0);
    TestEqual(TEXT("Repayment is a financing outflow"),Sim.S.Today.Flow[Tide::DebtOut],-Principal);
    TestEqual(TEXT("Wallet reflects operating transactions"),Sim.S.Wallet,Open-BuyPrice+SalePrice);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandOrderTest,"TideIsland.Simulation.OrderDelivery",SimFlags)
bool FTideIslandOrderTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,181,0);
    TestEqual(TEXT("Opening board has four orders"),Sim.S.Orders.Num(),4);
    if(Sim.S.Orders.IsEmpty())return false;
    const FTIOrder Order=Sim.S.Orders[0];
    Sim.S.Pack[Order.Good]=1;
    Sim.Here().Stocks[Order.Good]=Order.Qty-1;
    const int Before=Sim.S.Wallet;
    TestTrue(TEXT("Order can combine bag and warehouse goods"),Sim.Deliver(0));
    TestEqual(TEXT("Fulfilled order is removed"),Sim.S.Orders.Num(),3);
    TestEqual(TEXT("Bag goods consumed exactly once"),Sim.S.Pack[Order.Good],0);
    TestEqual(TEXT("Warehouse remainder consumed exactly once"),Sim.Here().Stocks[Order.Good],0);
    TestEqual(TEXT("Delivery pays quoted amount"),Sim.S.Wallet,Before+Order.Pay);
    TestEqual(TEXT("Delivery is export revenue"),Sim.S.Today.Flow[Tide::Export],Order.Pay);
    TestEqual(TEXT("Completion increments exactly once"),Sim.S.Completed,1);
    Sim.RefreshOrders();
    TestEqual(TEXT("Board refills to four orders"),Sim.S.Orders.Num(),4);
    for(const auto& O:Sim.S.Orders)TestTrue(TEXT("Refreshed order has a future deadline"),O.Due>=Sim.S.Day);
    CheckLedger(*this,Sim,TEXT("Order delivery"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandDebtTest,"TideIsland.Simulation.FailureAndRestructure",SimFlags)
bool FTideIslandDebtTest::RunTest(const FString&)
{
    for(int Difficulty=0;Difficulty<3;++Difficulty)
    {
        Tide::FSim Sim;Sim.StartGame(Difficulty,211+Difficulty,0);
        const int GraceDays=Difficulty==0?7:Difficulty==1?4:3;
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
    const int MillId=Sim.Add(L,Tide::Mill,{2,-2}).Id;
    const int BakeryId=Sim.Add(L,Tide::Bakery,{2,0}).Id;
    Sim.Rebuild(L);
    L.ById(MillId)->Jobs=1;L.ById(BakeryId)->Jobs=1;L.Power=100;L.Demand=0;
    L.Stocks[Tide::Grain]=9;L.Stocks[Tide::Flour]=0;L.Stocks[Tide::Bread]=0;
    const int DepotId=L.Nearest(Tide::Warehouse,{2,-2});
    const int Delivered=L.ById(DepotId)->Delivered;
    Sim.Produce(L,12);
    TestEqual(TEXT("Mill consumes one recipe batch"),L.Stocks[Tide::Grain],6);
    TestEqual(TEXT("Produced flour stays out of the warehouse during transit"),L.Stocks[Tide::Flour],0);
    TestEqual(TEXT("Mill dispatches exactly two flour"),CargoQuantity(Sim,0,Tide::Flour),2);
    Sim.Produce(L,15);
    TestEqual(TEXT("Bakery cannot consume undelivered flour"),CargoQuantity(Sim,0,Tide::Bread),0);
    for(int Hour=0;Hour<8&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Flour appears only after the cart arrives"),L.Stocks[Tide::Flour],2);
    TestEqual(TEXT("Depot records delivered volume"),L.ById(DepotId)->Delivered-Delivered,2);
    Sim.Produce(L,15);
    TestEqual(TEXT("Bakery consumes delivered flour"),L.Stocks[Tide::Flour],0);
    TestEqual(TEXT("Bakery dispatches four bread"),CargoQuantity(Sim,0,Tide::Bread),4);
    TestEqual(TEXT("Bread remains in transit"),L.Stocks[Tide::Bread],0);
    for(int Hour=0;Hour<8&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Bread arrives without duplication"),L.Stocks[Tide::Bread],4);
    const int Bread=L.Stocks[Tide::Bread];Sim.ProcessCargo();
    TestEqual(TEXT("Processing an empty queue preserves stock"),L.Stocks[Tide::Bread],Bread);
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
    AddCommissionFixture(Sim,ETICommissionKind::SeaLogistics,1,18);
    Sim.CommissionProgress(ETICommissionKind::SeaLogistics,0,18);
    TestEqual(TEXT("Wrong destination cannot advance an island commission"),Sim.S.Commissions[0].Progress,0);
    auto& Source=Sim.S.Lands[0];auto& Target=Sim.S.Lands[1];
    Source.Stocks[Tide::Timber]=40;
    const int Before=Target.Stocks[Tide::Timber],Wallet=Sim.S.Wallet;
    TestTrue(TEXT("Cross-island shipment can be dispatched"),Sim.Dispatch(0,1,Tide::Timber,18));
    TestEqual(TEXT("Departure removes source goods"),Source.Stocks[Tide::Timber],22);
    TestEqual(TEXT("Departure charges the quoted freight fee"),Sim.S.Wallet,Wallet-Sim.FreightFee(18));
    TestEqual(TEXT("Departure preserves destination stock until arrival"),Target.Stocks[Tide::Timber],Before);
    TestEqual(TEXT("Dispatch alone does not advance sea-delivery commission"),Sim.S.Commissions[0].Progress,0);
    const int Tick=Sim.S.Cargo.Last().Tick;
    Sim.S.Weather=Tide::Gale;Sim.ProcessCargo();
    TestEqual(TEXT("Storm holds unprotected sea cargo"),Sim.S.Cargo.Last().Tick,Tick);
    Sim.S.Resilience=1;Sim.ProcessCargo();
    TestEqual(TEXT("Resilience lets protected cargo advance"),Sim.S.Cargo.Last().Tick,Tick-1);
    Sim.S.Weather=Tide::Sunny;
    for(int Hour=0;Hour<10&&!Sim.S.Cargo.IsEmpty();++Hour)Sim.ProcessCargo();
    TestEqual(TEXT("Arrival adds exact shipped volume"),Target.Stocks[Tide::Timber],Before+18);
    TestEqual(TEXT("Arrival increases shipped achievement volume"),Sim.S.TotalShipped,18);
    TestEqual(TEXT("Actual arrival advances the assigned sea-delivery commission"),Sim.S.Commissions[0].Progress,18);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandEquipmentTest,"TideIsland.Simulation.GatheringEquipment",SimFlags)
bool FTideIslandEquipmentTest::RunTest(const FString&)
{
    for(int Tier=0;Tier<=3;++Tier)
    {
        Tide::FSim Sim;Sim.StartGame(1,353,0);Sim.Change(Tide::Grants,10000);
        for(int Upgrade=0;Upgrade<Tier;++Upgrade)TestTrue(TEXT("Axe and pick upgrade can be purchased"),Sim.PurchaseTool(4));
        TestEqual(TEXT("Equipment records the purchased tier"),Sim.S.Equipment,Tier);
        FTINode Tree;Tree.Kind=Tide::Tree;Tree.Cell={-2,0};
        const int Wood=Sim.S.Pack[Tide::Timber];
        TestTrue(TEXT("Ready tree can be gathered"),Sim.Gather(Tree));
        TestEqual(TEXT("Each equipment tier adds one timber"),Sim.S.Pack[Tide::Timber]-Wood,4+Tier);
        TestEqual(TEXT("Gathered tree receives its recovery period"),Tree.RestUntil,Sim.S.Day+4);
        const int AfterWood=Sim.S.Pack[Tide::Timber],AfterEnergy=Sim.S.Energy;
        TestFalse(TEXT("Recovering tree cannot be gathered twice"),Sim.Gather(Tree));
        TestEqual(TEXT("Rejected gather preserves timber"),Sim.S.Pack[Tide::Timber],AfterWood);
        TestEqual(TEXT("Rejected gather preserves energy"),Sim.S.Energy,AfterEnergy);
        FTINode Stone;Stone.Kind=Tide::Boulder;Stone.Cell={-3,-2};
        const int Rock=Sim.S.Pack[Tide::Rock];
        TestTrue(TEXT("Ready boulder can be gathered"),Sim.Gather(Stone));
        TestEqual(TEXT("Each equipment tier adds one stone"),Sim.S.Pack[Tide::Rock]-Rock,4+Tier);
        if(Tier==3)TestFalse(TEXT("Maximum equipment tier cannot be upgraded again"),Sim.PurchaseTool(4));
        CheckLedger(*this,Sim,TEXT("Equipment purchase"));
        TestTrue(TEXT("Gathering equipment session remains valid"),Tide::FSim::Valid(Sim.S));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCropTest,"TideIsland.Simulation.CropCycle",SimFlags)
bool FTideIslandCropTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,367,0);
    FTIPlace* Field=Sim.Here().Places.FindByPredicate([](const auto& B){return B.Kind==Tide::Field&&B.Crop<0;});
    TestNotNull(TEXT("Opening island includes an empty field"),Field);
    if(!Field)return false;
    Sim.S.SelectedSeed=0;
    const int Seeds=Sim.S.Pack[Tide::GrainSeed];
    TestFalse(TEXT("An empty field cannot be watered before planting"),Sim.Harvest(*Field,true));
    TestTrue(TEXT("Planting consumes a seed"),Sim.Harvest(*Field));
    TestEqual(TEXT("Planting consumes exactly one seed"),Sim.S.Pack[Tide::GrainSeed],Seeds-1);
    TestTrue(TEXT("A planted field can be watered"),Sim.Harvest(*Field,true));
    const int Growth=Field->Growth,Energy=Sim.S.Energy;
    TestFalse(TEXT("A field cannot be watered twice in one day"),Sim.Harvest(*Field,true));
    TestEqual(TEXT("Repeated watering does not add growth"),Field->Growth,Growth);
    TestEqual(TEXT("Repeated watering does not consume energy"),Sim.S.Energy,Energy);
    for(int Hour=0;Hour<24&&!Field->Ripe();++Hour)Sim.Produce(Sim.Here(),10);
    TestTrue(TEXT("Hourly crop growth eventually ripens"),Field->Ripe());
    const int Grain=Sim.S.Pack[Tide::Grain];
    const int Expected=Tide::Yields[Tide::Grain]+int(Sim.S.Season()==Tide::FavoredSeason[Tide::Grain])+1;
    TestTrue(TEXT("Ripe grain can be harvested"),Sim.Harvest(*Field));
    TestEqual(TEXT("Harvest includes seasonal and watering bonuses"),Sim.S.Pack[Tide::Grain]-Grain,Expected);
    TestEqual(TEXT("Harvest resets the field"),Field->Crop,-1);
    TestEqual(TEXT("Harvest resets crop growth"),Field->Growth,0);
    TestEqual(TEXT("Harvest statistic counts actual goods"),Sim.S.TotalHarvest,Expected);
    TestTrue(TEXT("Crop cycle remains valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCookingTimeTest,"TideIsland.Simulation.ManualCookingTime",SimFlags)
bool FTideIslandCookingTimeTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,373,0);
    TestTrue(TEXT("Ordinary cash can purchase cooking ingredients"),Sim.Buy(Tide::Flour,4));
    const int StartMinute=Sim.S.Minute,StartBread=Sim.S.Pack[Tide::Bread];
    TestTrue(TEXT("Handmade bread can be prepared without a bakery"),Sim.Cook(14));
    TestEqual(TEXT("Manual batch advances exactly twenty game minutes"),Sim.S.Minute,StartMinute+20);
    TestEqual(TEXT("Manual batch consumes its ingredients exactly once"),Sim.S.Pack[Tide::Flour],2);
    TestEqual(TEXT("Manual batch produces its quoted output"),Sim.S.Pack[Tide::Bread],StartBread+3);
    Sim.Progress(Tide::Dusk-10-Sim.S.Minute);
    const int Flour=Sim.S.Pack[Tide::Flour],Bread=Sim.S.Pack[Tide::Bread],Energy=Sim.S.Energy;
    TestFalse(TEXT("A batch cannot be started with fewer than twenty minutes remaining"),Sim.Cook(14));
    TestEqual(TEXT("Rejected late batch preserves flour"),Sim.S.Pack[Tide::Flour],Flour);
    TestEqual(TEXT("Rejected late batch preserves bread"),Sim.S.Pack[Tide::Bread],Bread);
    TestEqual(TEXT("Rejected late batch preserves energy"),Sim.S.Energy,Energy);
    TestEqual(TEXT("Rejected late batch does not skip the night"),Sim.S.Minute,Tide::Dusk-10);
    Tide::FSim Closing;Closing.StartGame(1,379,0);Closing.Buy(Tide::Flour,2);
    Closing.Progress(Tide::Dusk-20-Closing.S.Minute);
    const int ClosingBread=Closing.S.Pack[Tide::Bread];
    TestTrue(TEXT("A batch can finish exactly at closing time"),Closing.Cook(14));
    TestEqual(TEXT("Finishing at closing settles exactly one day"),Closing.S.Day,2);
    TestEqual(TEXT("Finishing at closing stops at next morning"),Closing.S.Minute,Tide::DayStart);
    TestTrue(TEXT("Closing batch raises the new-day notification"),Closing.NewDay);
    TestEqual(TEXT("Closing batch output survives daily settlement"),Closing.S.Pack[Tide::Bread],ClosingBread+3);
    Closing.S.Insolvent=1;
    TestFalse(TEXT("An insolvent business cannot bypass its paused clock by crafting"),Closing.Cook(14));
    CheckLedger(*this,Sim,TEXT("Manual cooking"));
    CheckLedger(*this,Closing,TEXT("Closing-time cooking"));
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
    Land.Stocks[Tide::Grain]=220;
    auto& Cargo=Sim.S.Cargo.AddDefaulted_GetRef();
    Cargo.From=Cargo.To=0;Cargo.Item=Tide::Rock;Cargo.Qty=30;Cargo.Tick=Cargo.MaxTicks=3;
    Cargo.Depot=Land.Nearest(Tide::Warehouse,{0,0});
    TestFalse(TEXT("Warehouse demolition preserves reserved inbound space"),Sim.SellBuilding(ExtraWarehouse));
    TestNotNull(TEXT("Rejected demolition preserves warehouse"),Land.ById(ExtraWarehouse));
    Land.Stocks[Tide::Grain]=Land.StockCap()-10;
    Sim.S.Cargo[0].Qty=8;Sim.S.Pack[Tide::Rock]=3;
    const int Rock=Sim.S.Pack[Tide::Rock];
    TestFalse(TEXT("Manual deposits cannot take reserved freight space"),Sim.Transfer(Tide::Rock,3,true));
    TestEqual(TEXT("Rejected deposit preserves bag goods"),Sim.S.Pack[Tide::Rock],Rock);
    TestTrue(TEXT("Deposit can use unreserved capacity"),Sim.Transfer(Tide::Rock,2,true));
    for(int Hour=0;Hour<3;++Hour)Sim.ProcessCargo();
    TestTrue(TEXT("Reserved shipment arrives without being stranded"),Sim.S.Cargo.IsEmpty());
    TestEqual(TEXT("Arrival fills exactly the available capacity"),Land.StockTotal(),Land.StockCap());
    TestTrue(TEXT("Warehouse session remains valid"),Tide::FSim::Valid(Sim.S));
    CheckLedger(*this,Sim,TEXT("Warehouse reservation"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandManagedTest,"TideIsland.Simulation.Managed30Days",SimFlags)
bool FTideIslandManagedTest::RunTest(const FString&)
{
    for(int Difficulty=0;Difficulty<3;++Difficulty)
    {
        Tide::FSim Sim;Sim.StartGame(Difficulty,487,0);
        TestTrue(TEXT("Managed plan takes an ordinary startup loan"),Sim.Bank(0));
        const int InitialVisitors=Sim.S.TotalVisitors;
        int LowestCash=Sim.S.Wallet;
        auto SellGardenSurplus=[&]()
        {
            for(int Item=0;Item<Tide::GrainSeed;++Item)
            {
                const int Keep=Item==Tide::Bread?2:Item==Tide::Timber?6:Item==Tide::Rock?4:0;
                const int Excess=Sim.S.Pack[Item]-Keep;
                if(Excess>0)Sim.Sell(Item,Excess);
            }
        };
        for(int Day=0;Day<30;++Day)
        {
            if(Sim.S.Local)Sim.Travel(0);
            if(Sim.S.Event>=0)Sim.Respond(1);
            TendKitchenGarden(Sim);
            if(!Sim.Here().People.IsEmpty())
            {
                const int PersonId=Sim.Here().People[Day%Sim.Here().People.Num()].Id;
                auto* Person=Sim.Here().Person(PersonId);
                WalkPlayerTo(Sim,Tide::Cell(Person->Position));
                Person=Sim.Here().Person(PersonId);
                if(Person&&FVector2D::Distance(Person->Position,Sim.S.Player)<=1.9)Sim.Chat(*Person);
            }
            for(int Order=Sim.S.Orders.Num()-1;Order>=0;--Order)
            {
                const auto& Request=Sim.S.Orders[Order];
                if(Sim.S.Pack[Request.Good]+Sim.Here().Stocks[Request.Good]>=Request.Qty)Sim.Deliver(Order);
            }
            SellGardenSurplus();ClaimEarnedChapters(Sim);
            if(Sim.S.TotalRoad<2)
            {
                int Underway=0;for(const auto& Place:Sim.Here().Places)if(Place.Kind==Tide::Road&&!Place.Protected)++Underway;
                while(Underway<2&&Commission(Sim,Tide::Road,150))++Underway;
            }
            auto HasPlace=[&](int Kind)
            {
                for(const auto& Place:Sim.Here().Places)if(Place.Kind==Kind)return true;
                return false;
            };
            if(Sim.S.Chapter>=2&&!HasPlace(Tide::Mill))Commission(Sim,Tide::Mill,180);
            if(Sim.S.Chapter>=2&&HasPlace(Tide::Mill)&&!HasPlace(Tide::Bakery))Commission(Sim,Tide::Bakery,180);
            if(Sim.S.Chapter>=3&&Sim.Here().Housing()<21)Commission(Sim,Tide::Home,250);
            if(Sim.S.Chapter>=4&&!HasPlace(Tide::Camp))Commission(Sim,Tide::Camp,250);
            if(Sim.Here().Demand>Sim.Here().Power&&!HasPlace(Tide::Wind))Commission(Sim,Tide::Wind,180);
            if(Sim.Here().Thirst>0&&Sim.Here().Built(Tide::Well)<2)Commission(Sim,Tide::Well,180);
            if(Sim.S.Chapter>=5&&!HasPlace(Tide::Station))Commission(Sim,Tide::Station,350);
            if(Sim.S.Chapter>=7&&!HasPlace(Tide::Beacon))Commission(Sim,Tide::Beacon,400);
            if(Sim.Here().Built(Tide::Station))
            {
                for(int Island=1;Island<Tide::Islands;++Island)if(!Sim.S.Lands[Island].Owned&&Sim.S.Wallet>Sim.Permit(Island)+400)
                {
                    Sim.Travel(Island);Commission(Sim,Tide::Home,200);Sim.Travel(0);
                }
            }
            if(Sim.S.Chapter==6&&Sim.S.Owned()==3&&Sim.S.TotalShipped<20&&Sim.Here().Stocks[Tide::Grain]>=10)
                Sim.Dispatch(0,1,Tide::Grain,10);
            if(Sim.S.Minute<14*60)Sim.Progress(14*60-Sim.S.Minute);
            SellGardenSurplus();TendKitchenGarden(Sim);SellGardenSurplus();ClaimEarnedChapters(Sim);
            if(Sim.S.Wallet>1800&&Sim.S.Debt)Sim.Bank(3);
            const int BeforeDay=Sim.S.Day;
            Sim.Progress(24*60);
            LowestCash=FMath::Min(LowestCash,Sim.S.Wallet);
            if(!TestEqual(FString::Printf(TEXT("Managed difficulty %d day %d advances"),Difficulty,Day),Sim.S.Day,BeforeDay+1))return false;
            if(!TestTrue(FString::Printf(TEXT("Managed difficulty %d day %d remains valid"),Difficulty,Day),Tide::FSim::Valid(Sim.S)))return false;
            if(!TestEqual(FString::Printf(TEXT("Managed difficulty %d day %d avoids insolvency"),Difficulty,Day),Sim.S.Insolvent,0))return false;
            CheckLedger(*this,Sim,TEXT("Managed plan"));
            AddInfo(FString::Printf(TEXT("Managed difficulty %d day %d cash %d debt %d chapter %d residents %d baked %d"),Difficulty,Sim.S.Day,Sim.S.Wallet,Sim.S.Debt,Sim.S.Chapter,Sim.S.Population(),Sim.S.TotalBaked));
        }
        TestTrue(TEXT("Normal funds support the early chapter sequence"),Sim.S.Chapter>=5);
        TestTrue(TEXT("Managed plan builds a working mill"),Sim.S.Lands[0].Built(Tide::Mill)>0);
        TestTrue(TEXT("Managed plan builds a working bakery"),Sim.S.Lands[0].Built(Tide::Bakery)>0);
        TestTrue(TEXT("Managed production bakes at least forty bread"),Sim.S.TotalBaked>=40);
        TestTrue(TEXT("Managed tourism receives overnight guests"),Sim.S.TotalGuests>0);
        TestTrue(TEXT("Managed plan expands visitor activity"),Sim.S.TotalVisitors>InitialVisitors+60);
        TestTrue(TEXT("Managed plan grows the original population"),Sim.S.Population()>=18);
        TestTrue(TEXT("Managed plan retains positive working capital"),Sim.S.Wallet>0);
        AddInfo(FString::Printf(TEXT("Managed difficulty %d finished 30 days without debug grants, wallet %d, minimum %d, debt %d, chapter %d, islands %d, guests %d"),Difficulty,Sim.S.Wallet,LowestCash,Sim.S.Debt,Sim.S.Chapter,Sim.S.Owned(),Sim.S.TotalGuests));
        if(Difficulty==1)
        {
            const FString ReviewSlot=TEXT("TideReview_Grown");
            TestTrue(TEXT("Retains an ordinary-action mature-world QA snapshot"),Sim.Save(ReviewSlot));
            AddInfo(FString::Printf(TEXT("Mature-world review snapshot retained in slot %s at %s"),*ReviewSlot,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),ReviewSlot+TEXT(".sav"))));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCommissionBoardTest,"TideIsland.Simulation.CommissionBoardLifecycle",SimFlags)
bool FTideIslandCommissionBoardTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,613,0);
    Sim.RefreshCommissions();TestTrue(TEXT("Newcomers are not given endgame commissions immediately"),Sim.S.Commissions.IsEmpty());
    BeginFixtureDay(Sim,15);Sim.RefreshCommissions();
    TestEqual(TEXT("First board offers three commissions"),Sim.S.Commissions.Num(),3);
    TestEqual(TEXT("First board lasts seven days from unlock"),Sim.S.CommissionRefreshDay,22);
    const int NextId=Sim.S.Next,FirstId=Sim.S.Commissions[0].Id;
    Sim.RefreshCommissions();
    TestEqual(TEXT("Same-week refresh cannot reroll goals"),Sim.S.Next,NextId);
    TestEqual(TEXT("Same-week refresh preserves identity"),Sim.S.Commissions[0].Id,FirstId);
    for(const auto& Commission:Sim.S.Commissions)
    {
        TestFalse(TEXT("Every goal exports a player-facing title"),Tide::CommissionTitle(Commission).IsEmpty());
        TestFalse(TEXT("Every goal exports a player-facing description"),Tide::CommissionDetail(Commission).IsEmpty());
        TestEqual(TEXT("New goals start active"),int(Tide::CommissionState(Commission,Sim.S.Day)),int(Tide::ECommissionState::Active));
        TestTrue(TEXT("Island-specific goals only target owned islands"),Commission.Island==-1||Sim.S.Lands[Commission.Island].Owned);
        TestTrue(TEXT("Rewards have a bounded budget"),Commission.Reward<=750);
    }
    Sim.S.Commissions[0].Progress=Sim.S.Commissions[0].Target;
    Sim.S.Commissions[1].Progress=Sim.S.Commissions[1].Target;
    const int Reward=Sim.S.Commissions[0].Reward,Wallet=Sim.S.Wallet;
    const int RetainedId=Sim.S.Commissions[1].Id;
    TestTrue(TEXT("Completed goal pays its quoted reward"),Sim.ClaimCommission(FirstId));
    TestEqual(TEXT("Commission payout records an earned grant"),Sim.S.Today.Flow[Tide::Grants],Reward);
    TestEqual(TEXT("Commission payout credits exact cash"),Sim.S.Wallet,Wallet+Reward);
    TestFalse(TEXT("Commission cannot be claimed twice"),Sim.ClaimCommission(FirstId));
    TestEqual(TEXT("Repeat claim preserves wallet"),Sim.S.Wallet,Wallet+Reward);
    TestEqual(TEXT("Successful claims count once"),Sim.S.TotalCommissions,1);
    const int BeforeRefresh=Sim.S.Wallet;
    BeginFixtureDay(Sim,22);Sim.RefreshCommissions();
    TestEqual(TEXT("New week fills board back to three"),Sim.S.Commissions.Num(),3);
    TestNotNull(TEXT("Completed unclaimed reward survives weekly refresh"),Sim.S.Commissions.FindByPredicate([&](const auto& C){return C.Id==RetainedId;}));
    TestNull(TEXT("Claimed row rotates out next week"),Sim.S.Commissions.FindByPredicate([&](const auto& C){return C.Id==FirstId;}));
    TestEqual(TEXT("Expired optional goals charge no penalty"),Sim.S.Wallet,BeforeRefresh);
    TestTrue(TEXT("Prior-week earned reward can still be claimed"),Sim.ClaimCommission(RetainedId));
    TestTrue(TEXT("Refreshed commission state is save-valid"),Tide::FSim::Valid(Sim.S));
    FTemporarySave Save;TestTrue(TEXT("Commission board saves in current format"),Sim.Save(Save.Slot));
    Tide::FSim Reloaded;Reloaded.StartGame(2,997,0);
    TestTrue(TEXT("Commission board loads after a full roundtrip"),Reloaded.Load(Save.Slot));
    TestEqual(TEXT("Roundtrip preserves commission count"),Reloaded.S.Commissions.Num(),Sim.S.Commissions.Num());
    TestEqual(TEXT("Roundtrip preserves lifetime commission completions"),Reloaded.S.TotalCommissions,Sim.S.TotalCommissions);
    TestEqual(TEXT("Roundtrip preserves next weekly refresh"),Reloaded.S.CommissionRefreshDay,Sim.S.CommissionRefreshDay);
    for(int Index=0;Index<Sim.S.Commissions.Num();++Index)
    {
        const auto& Expected=Sim.S.Commissions[Index];const auto& Actual=Reloaded.S.Commissions[Index];
        TestEqual(TEXT("Roundtrip preserves commission identity"),Actual.Id,Expected.Id);
        TestEqual(TEXT("Roundtrip preserves typed goal kind"),int(Actual.Kind),int(Expected.Kind));
        TestEqual(TEXT("Roundtrip preserves goal progress"),Actual.Progress,Expected.Progress);
        TestEqual(TEXT("Roundtrip preserves claim date"),Actual.ClaimedDay,Expected.ClaimedDay);
    }
    CheckLedger(*this,Sim,TEXT("Commission board"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCommissionAccountingTest,"TideIsland.Simulation.CommissionAccounting",SimFlags)
bool FTideIslandCommissionAccountingTest::RunTest(const FString&)
{
    FTIDay Day;Day.Flow.Init(0,Tide::CountLedger);
    Day.Flow[Tide::Sales]=1000;Day.Flow[Tide::Lease]=100;Day.Flow[Tide::Guests]=100;Day.Flow[Tide::Export]=200;
    Day.Flow[Tide::Costs]=-300;Day.Flow[Tide::Payroll]=-200;Day.Flow[Tide::Upkeep]=-100;Day.Flow[Tide::Interest]=-10;Day.Flow[Tide::Freight]=-20;Day.Flow[Tide::Events]=-15;
    Day.Flow[Tide::Grants]=5000;Day.Flow[Tide::DebtIn]=600;Day.Flow[Tide::DebtOut]=-600;Day.Flow[Tide::Construction]=-1000;
    TestEqual(TEXT("Operating surplus excludes financing, grants and capital investment"),Day.OperatingNet(),755);
    Tide::FSim Capital;Capital.StartGame(1,617,0);
    TestTrue(TEXT("Ordinary tool investment succeeds"),Capital.PurchaseTool(0));
    TestEqual(TEXT("Tool investment is capital expenditure"),Capital.S.Today.Flow[Tide::Construction],-140);
    TestEqual(TEXT("Tool investment does not fake an operating loss"),Capital.S.Today.OperatingNet(),0);
    const int ParkId=Capital.Add(Capital.Here(),Tide::Park,{2,-2}).Id;
    TestTrue(TEXT("Owned asset can be sold"),Capital.SellBuilding(ParkId));
    TestEqual(TEXT("Selling an asset does not fake operating profit"),Capital.S.Today.OperatingNet(),0);
    auto& Owner=Capital.Here().People[0];Owner.Trait=4;Owner.Balance=10000;
    Capital.Life(Capital.Here());
    TestEqual(TEXT("Resident purchase of municipal property is a capital receipt"),Capital.S.Today.OperatingNet(),0);
    Tide::FSim Sim;Sim.StartGame(1,619,0);
    auto& Goal=AddCommissionFixture(Sim,ETICommissionKind::OperatingProfit,-1,3);Goal.Threshold=50;
    Sim.Change(Tide::Grants,1000);Sim.SettleCommissions();
    TestEqual(TEXT("A grant cannot satisfy profit progress"),Sim.S.Commissions[0].Progress,0);
    BeginFixtureDay(Sim,2);Sim.Change(Tide::Sales,100);Sim.SettleCommissions();
    TestEqual(TEXT("Real operating surplus advances streak"),Sim.S.Commissions[0].Progress,1);
    Sim.SettleCommissions();TestEqual(TEXT("Daily progress cannot be counted twice"),Sim.S.Commissions[0].Progress,1);
    BeginFixtureDay(Sim,3);Sim.Change(Tide::Costs,-100);Sim.SettleCommissions();
    TestEqual(TEXT("An operating loss breaks the continuous streak"),Sim.S.Commissions[0].Progress,0);
    for(int D=4;D<=6;++D){BeginFixtureDay(Sim,D);Sim.Change(Tide::Sales,100);Sim.SettleCommissions();}
    TestEqual(TEXT("Three consecutive profitable days complete the goal"),int(Tide::CommissionState(Sim.S.Commissions[0],Sim.S.Day)),int(Tide::ECommissionState::Ready));
    CheckLedger(*this,Capital,TEXT("Capital receipts"));CheckLedger(*this,Sim,TEXT("Profit commission"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCommissionActivityTest,"TideIsland.Simulation.CommissionActivityIsolation",SimFlags)
bool FTideIslandCommissionActivityTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,631,0);
    auto& CropGoal=AddCommissionFixture(Sim,ETICommissionKind::SeasonalHarvest,0,100);CropGoal.Item=Tide::Grain;
    AddCommissionFixture(Sim,ETICommissionKind::FactoryDelivery,0,10);
    AddCommissionFixture(Sim,ETICommissionKind::Friendships,0,1);
    auto* Ripe=Sim.Here().Places.FindByPredicate([](const auto& Place){return Place.Kind==Tide::Field&&Place.Crop==Tide::Grain&&Place.Ripe();});
    TestNotNull(TEXT("Fixture has a ripe grain field"),Ripe);if(!Ripe)return false;
    const int Harvest=Sim.S.TotalHarvest;
    Sim.Harvest(*Ripe);
    TestEqual(TEXT("Actual manual crop harvest advances seasonal goal"),Sim.S.Commissions[0].Progress,Sim.S.TotalHarvest-Harvest);
    const int Before=Sim.S.Commissions[0].Progress;
    Sim.CommissionProgress(ETICommissionKind::SeasonalHarvest,1,10,Tide::Grain);
    Sim.CommissionProgress(ETICommissionKind::SeasonalHarvest,0,10,Tide::Carrot);
    TestEqual(TEXT("Other island or crop cannot advance seasonal goal"),Sim.S.Commissions[0].Progress,Before);
    const int MillId=Sim.Add(Sim.Here(),Tide::Mill,{2,-2}).Id;Sim.Rebuild(Sim.Here());
    Sim.Here().ById(MillId)->Jobs=1;Sim.Here().Power=100;Sim.Here().Demand=0;Sim.Here().Stocks[Tide::Grain]=9;
    Sim.Produce(Sim.Here(),12);
    TestEqual(TEXT("Dispatch alone cannot satisfy factory-delivery goal"),Sim.S.Commissions[1].Progress,0);
    for(int H=0;H<8&&!Sim.S.Cargo.IsEmpty();++H)Sim.ProcessCargo();
    TestEqual(TEXT("Actual cart arrival credits factory volume"),Sim.S.Commissions[1].Progress,2);
    const int PersonId=Sim.Here().People[0].Id;
    auto* Person=Sim.Here().Person(PersonId);Sim.S.Player=Person->Position;
    Sim.Chat(*Person);Sim.Chat(*Person,true);
    TestEqual(TEXT("Unfinished friendship does not count"),Sim.S.Commissions[2].Progress,0);
    Sim.Progress(24*60);
    Person=Sim.Here().Person(PersonId);TestNotNull(TEXT("Neighbour remains on island"),Person);if(!Person)return false;
    Sim.S.Player=Person->Position;Sim.Chat(*Person);Sim.Chat(*Person,true);
    TestEqual(TEXT("New friendship credits the assigned island"),Sim.S.Commissions[2].Progress,1);
    Sim.Chat(*Person);TestEqual(TEXT("Repeated conversation cannot duplicate friendship reward"),Sim.S.Commissions[2].Progress,1);
    TestTrue(TEXT("Activity-linked goals remain save-valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCommissionDailyTest,"TideIsland.Simulation.CommissionDailyQuality",SimFlags)
bool FTideIslandCommissionDailyTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,641,0);
    AddCommissionFixture(Sim,ETICommissionKind::Ecology,0,3);
    AddCommissionFixture(Sim,ETICommissionKind::Hospitality,0,12);
    auto& Land=Sim.Here();for(auto& Person:Land.People){Person.Mood=80;Person.Hunger=90;}
    Land.Clean=95;Land.Thirst=0;Land.Power=100;Land.Demand=10;Land.Booking=3;
    Sim.SettleCommissions();Sim.SettleCommissions();
    TestEqual(TEXT("Clean service day counts once"),Sim.S.Commissions[0].Progress,1);
    TestEqual(TEXT("Guest-nights count once per day"),Sim.S.Commissions[1].Progress,3);
    BeginFixtureDay(Sim,2);Land.Thirst=2;Sim.SettleCommissions();
    TestEqual(TEXT("Water shortage cannot satisfy ecology goal"),Sim.S.Commissions[0].Progress,1);
    TestEqual(TEXT("Guest-night goal still follows its own quality conditions"),Sim.S.Commissions[1].Progress,6);
    BeginFixtureDay(Sim,3);Land.Thirst=0;Land.Clean=70;Sim.SettleCommissions();
    TestEqual(TEXT("Poor cleanliness cannot satisfy hospitality goal"),Sim.S.Commissions[1].Progress,6);
    Sim.S.Commissions.Reset();BeginFixtureDay(Sim,4);
    Sim.Add(Land,Tide::School,{2,-2});Sim.Add(Land,Tide::Clinic,{2,0});Sim.Rebuild(Land);Sim.Assign(Land);
    auto& Community=AddCommissionFixture(Sim,ETICommissionKind::Community,0,2);Community.Threshold=Land.People.Num();
    Land.Clean=95;Land.Thirst=0;Land.Power=100;Land.Demand=10;
    Sim.SettleCommissions();TestEqual(TEXT("Serviced working community advances"),Sim.S.Commissions[0].Progress,1);
    BeginFixtureDay(Sim,5);Land.Thirst=1;Sim.SettleCommissions();
    TestEqual(TEXT("Community service interruption breaks its streak"),Sim.S.Commissions[0].Progress,0);
    for(int D=6;D<=7;++D){BeginFixtureDay(Sim,D);Land.Thirst=0;Sim.SettleCommissions();}
    TestEqual(TEXT("Consecutive well-served days complete community goal"),int(Tide::CommissionState(Sim.S.Commissions[0],Sim.S.Day)),int(Tide::ECommissionState::Ready));
    TestTrue(TEXT("Daily quality goals remain valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandMigrationTest,"TideIsland.Simulation.Version4Migration",SimFlags)
bool FTideIslandMigrationTest::RunTest(const FString&)
{
    FTemporarySave Save;
    Tide::FSim Legacy;Legacy.StartGame(1,653,2);Legacy.Buy(Tide::Carrot,2);Legacy.Progress(43);
    Legacy.S.Version=4;
    TestTrue(TEXT("Writes a version-four envelope with no commission or story properties"),WriteEnvelope(Save.Slot,Legacy.S,4));
    Tide::FSim Loaded;Loaded.StartGame(2,997,0);
    TestTrue(TEXT("Version-four primary migrates successfully"),Loaded.Load(Save.Slot));
    TestEqual(TEXT("Migrated session uses current version"),Loaded.S.Version,Tide::Version);
    TestEqual(TEXT("Migration preserves exact wallet"),Loaded.S.Wallet,Legacy.S.Wallet);
    TestEqual(TEXT("Migration preserves exact clock"),Loaded.S.Minute,Legacy.S.Minute);
    TestTrue(TEXT("Migration preserves every bag item"),Loaded.S.Pack==Legacy.S.Pack);
    TestEqual(TEXT("Migration preserves resident identity"),Loaded.Here().People[0].Id,Legacy.Here().People[0].Id);
    TestTrue(TEXT("Migration does not invent premature commissions"),Loaded.S.Commissions.IsEmpty());
    TestTrue(TEXT("Migrated state saves in new format"),Loaded.Save(Save.Slot));
    TArray<uint8> Bytes;UGameplayStatics::LoadDataFromSlot(Bytes,Save.Slot,0);
    if(Bytes.Num()<20)return false;
    Bytes[Bytes.Num()/2]^=0x33;UGameplayStatics::SaveDataToSlot(Bytes,Save.Slot,0);
    TestTrue(TEXT("Version-four backup still recovers after a new-format write"),Loaded.Load(Save.Slot));
    TestEqual(TEXT("Recovered legacy backup is upgraded"),Loaded.S.Version,Tide::Version);
    TestEqual(TEXT("Recovered legacy backup preserves money"),Loaded.S.Wallet,Legacy.S.Wallet);
    FTemporarySave Future;
    FTISession Unsupported=Loaded.S;Unsupported.Version=Tide::Version+1;
    TestTrue(TEXT("Writes future-version test envelope"),WriteEnvelope(Future.Slot,Unsupported));
    const int SafeWallet=Loaded.S.Wallet;
    TestFalse(TEXT("Unknown future format is rejected safely"),Loaded.Load(Future.Slot));
    TestEqual(TEXT("Rejected future save preserves current money"),Loaded.S.Wallet,SafeWallet);
    TestTrue(TEXT("Migrated legacy state passes current validation"),Tide::FSim::Valid(Loaded.S));
    CheckLedger(*this,Loaded,TEXT("Legacy migration"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandSeasonalTest,"TideIsland.Simulation.SeasonalOperations",SimFlags)
bool FTideIslandSeasonalTest::RunTest(const FString&)
{
    Tide::FSim Spring;Spring.StartGame(1,661,0);Spring.Produce(Spring.Here(),9);
    const int SpringBerries=CargoQuantity(Spring,0,Tide::Berry);
    Tide::FSim Winter;Winter.StartGame(1,661,0);BeginFixtureDay(Winter,43);Winter.Produce(Winter.Here(),9);
    TestEqual(TEXT("Winter orchard yield is reduced with a two-item floor"),CargoQuantity(Winter,0,Tide::Berry),FMath::Max(2,SpringBerries*2/3));
    Tide::FSim Summer;Summer.StartGame(1,673,0);
    const int Greenhouse=Summer.Add(Summer.Here(),Tide::Greenhouse,{2,-2}).Id;
    for(int Level=1;Level<=3;++Level)
    {
        Summer.Here().ById(Greenhouse)->Level=Level;
        BeginFixtureDay(Summer,1);Summer.Utilities(Summer.Here());const int BaseWater=Summer.Here().Used;
        BeginFixtureDay(Summer,15);Summer.Utilities(Summer.Here());
        TestEqual(TEXT("Summer greenhouse water increase scales by level"),Summer.Here().Used-BaseWater,Level*2);
    }
    int BulkOrders=0;
    for(int Season=0;Season<4;++Season)
    {
        Tide::FSim Demand;Demand.StartGame(1,683+Season,0);BeginFixtureDay(Demand,57+Season*14);
        for(int Batch=0;Batch<8;++Batch)
        {
            Demand.S.Orders.Reset();Demand.RefreshOrders();
            TestEqual(TEXT("Seasonal demand keeps the familiar four-order board"),Demand.S.Orders.Num(),4);
            for(const auto& Order:Demand.S.Orders)
            {
                if(Order.Qty>=8){++BulkOrders;TestTrue(TEXT("Bulk demand leaves at least three days"),Order.Due>=Demand.S.Day+3);}
                TestTrue(TEXT("Seasonal orders have positive quoted payment"),Order.Pay>0);
            }
        }
    }
    TestTrue(TEXT("Established islands receive bulk seasonal demand"),BulkOrders>10);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandCommissionValidationTest,"TideIsland.Simulation.CommissionValidation",SimFlags)
bool FTideIslandCommissionValidationTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,691,0);BeginFixtureDay(Sim,15);Sim.RefreshCommissions();
    TestTrue(TEXT("Generated commission board passes validation"),Tide::FSim::Valid(Sim.S));
    auto Reject=[&](const FString& Label,TFunction<void(FTISession&)> Mutate)
    {
        FTISession Changed=Sim.S;Mutate(Changed);TestFalse(Label,Tide::FSim::Valid(Changed));
    };
    Reject(TEXT("Unknown commission kind rejected"),[](auto& State){State.Commissions[0].Kind=static_cast<ETICommissionKind>(255);});
    Reject(TEXT("Unowned island goal rejected"),[](auto& State){State.Commissions[0].Kind=ETICommissionKind::Ecology;State.Commissions[0].Island=2;});
    Reject(TEXT("Future start date rejected"),[](auto& State){State.Commissions[0].StartDay=State.Day+1;});
    Reject(TEXT("Malformed seven-day deadline rejected"),[](auto& State){++State.Commissions[0].DueDay;});
    Reject(TEXT("Zero target rejected"),[](auto& State){State.Commissions[0].Target=0;});
    Reject(TEXT("Progress exceeding target rejected"),[](auto& State){State.Commissions[0].Progress=State.Commissions[0].Target+1;});
    Reject(TEXT("Excessive commission payout rejected"),[](auto& State){State.Commissions[0].Reward=751;});
    Reject(TEXT("Claimed incomplete goal rejected"),[](auto& State){State.Commissions[0].ClaimedDay=State.Day;State.Commissions[0].Progress=0;});
    Reject(TEXT("Duplicate commission identity rejected"),[](auto& State){State.Commissions[1].Id=State.Commissions[0].Id;});
    Reject(TEXT("Duplicate commission kind rejected"),[](auto& State){State.Commissions[1].Kind=State.Commissions[0].Kind;});
    Reject(TEXT("Uninitialized board cycle rejected"),[](auto& State){State.CommissionCycle=0;});
    Reject(TEXT("Remote board refresh date rejected"),[](auto& State){State.CommissionRefreshDay=State.Day+8;});
    Reject(TEXT("Negative completion counter rejected"),[](auto& State){State.TotalCommissions=-1;});
    const int Wallet=Sim.S.Wallet,Revision=Sim.SceneRevision;
    FTISession Invalid=Sim.S;Invalid.Commissions[0].Target=0;
    TestFalse(TEXT("Invalid restored contract cannot replace a live island"),Sim.Restore(Invalid));
    TestEqual(TEXT("Invalid restore preserves live wallet"),Sim.S.Wallet,Wallet);
    TestEqual(TEXT("Invalid restore preserves live scene revision"),Sim.SceneRevision,Revision);
    FTemporarySave Save;TestTrue(TEXT("Writes malformed semantic test envelope"),WriteEnvelope(Save.Slot,Invalid));
    TestFalse(TEXT("Checksum-valid but malformed contract save is rejected"),Sim.Load(Save.Slot));
    TestEqual(TEXT("Rejected semantic save preserves live money"),Sim.S.Wallet,Wallet);
    Tide::FSim Legacy;Legacy.StartGame(1,701,0);BeginFixtureDay(Legacy,43);Legacy.S.Version=4;
    const int OldWallet=Legacy.S.Wallet,OldPopulation=Legacy.S.Population();
    TestTrue(TEXT("Late-game version-four session migrates"),Sim.Restore(Legacy.S));
    TestEqual(TEXT("Late legacy migration preserves money"),Sim.S.Wallet,OldWallet);
    TestEqual(TEXT("Late legacy migration preserves residents"),Sim.S.Population(),OldPopulation);
    TestEqual(TEXT("Late legacy migration opens the current commission board"),Sim.S.Commissions.Num(),3);
    TestEqual(TEXT("Late legacy migration grants a full seven-day period"),Sim.S.CommissionRefreshDay,50);
    TestTrue(TEXT("Late migrated session is fully valid"),Tide::FSim::Valid(Sim.S));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandFishingTest,"TideIsland.Simulation.FishingAttemptLifecycle",SimFlags)
bool FTideIslandFishingTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,709,1);
    auto* Pool=Sim.Here().Nodes.FindByPredicate([](const auto& Node){return Node.Kind==Tide::Pool;});
    TestNotNull(TEXT("Opening shore contains a fishing pool"),Pool);if(!Pool)return false;
    const FIntPoint Point=Pool->Cell;
    TestFalse(TEXT("A reel callback cannot grant fish before a cast"),Sim.Catch(Point,2));
    Sim.S.Player=Tide::Pt({6,2});
    const int BeforeBag=Sim.S.BagSize(),BeforeBait=Sim.S.Pack[Tide::Bait],BeforeEnergy=Sim.S.Energy;
    TestFalse(TEXT("Distant casting is rejected before spending bait"),Sim.Cast(Point));
    TestEqual(TEXT("Rejected distant cast preserves bait"),Sim.S.Pack[Tide::Bait],BeforeBait);
    Sim.S.Player=Tide::Pt(Sim.Map().Approach(Point,{0,0}));
    TestTrue(TEXT("Nearby fishing pool accepts a cast"),Sim.Cast(Point));
    TestEqual(TEXT("Cast consumes one bait"),Sim.S.Pack[Tide::Bait],BeforeBait-1);
    TestEqual(TEXT("Cast consumes its quoted energy"),Sim.S.Energy,BeforeEnergy-Sim.EnergyCost(2));
    TestTrue(TEXT("Cast creates one pending attempt"),Sim.FishingPending);
    TestFalse(TEXT("Invalid rating is rejected"),Sim.Catch(Point,MAX_int32));
    TestTrue(TEXT("Invalid callback does not destroy a valid attempt"),Sim.FishingPending);
    TestFalse(TEXT("Failed timing ends the attempt"),Sim.Catch(Point,0));
    TestFalse(TEXT("Failed attempt cannot be reeled a second time"),Sim.Catch(Point,2));
    TestEqual(TEXT("Failed attempt grants no goods"),Sim.S.BagSize(),BeforeBag);
    TestTrue(TEXT("A fresh cast can follow a failed attempt"),Sim.Cast(Point));
    TestTrue(TEXT("Successful timing grants one catch"),Sim.Catch(Point,2));
    const int AfterCatch=Sim.S.BagSize();
    TestEqual(TEXT("Successful catch counts once"),Sim.S.TotalFish,1);
    TestFalse(TEXT("Repeated success callback cannot duplicate goods"),Sim.Catch(Point,2));
    TestEqual(TEXT("Repeated callback preserves bag"),Sim.S.BagSize(),AfterCatch);
    TestTrue(TEXT("A cancelled cast can be replaced by a new cast"),Sim.Cast(Point));
    TestTrue(TEXT("Recasting after cancellation remains possible"),Sim.Cast(Point));
    FTISession Snapshot=Sim.S;
    TestTrue(TEXT("Restoring a session cancels transient fishing state"),Sim.Restore(Snapshot));
    TestFalse(TEXT("Restored session cannot use an old reel callback"),Sim.Catch(Point,2));
    TestFalse(TEXT("Restore clears pending flag"),Sim.FishingPending);
    TestTrue(TEXT("Fishing session passes save validation"),Tide::FSim::Valid(Sim.S));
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
    TestFalse(TEXT("Invalid gift item rejected"),Sim.Give(-1,1));
    TestFalse(TEXT("Invalid use item rejected"),Sim.Use(-1,1));
    TestFalse(TEXT("Invalid food item rejected"),Sim.Food(-1));
    TestFalse(TEXT("Invalid recipe rejected"),Sim.Cook(-1));
    TestFalse(TEXT("Invalid order id rejected"),Sim.Deliver(-1));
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
    TestFalse(TEXT("Off-map cast rejected"),Sim.Cast(Outside));
    TestFalse(TEXT("Unissued catch callback rejected"),Sim.Catch({0,0},2));
    TestFalse(TEXT("Invalid commission id rejected"),Sim.ClaimCommission(MAX_int32));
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
    FTISession Invalid=Before;Invalid.Equipment=-1;
    TestFalse(TEXT("Negative tool tiers cannot enter through a save"),Tide::FSim::Valid(Invalid));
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
    const int Market=Sim.Here().Nearest(Tide::Market,{0,0});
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandTravelTimeTest,"TideIsland.Simulation.PassengerTravelTime",SimFlags)
bool FTideIslandTravelTimeTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(0,733,0);
    Sim.Here().At(Sim.Here().Dock)->Kind=Tide::Station;Sim.Rebuild(Sim.Here());
    const int StartMinute=Sim.S.Minute,StartMoney=Sim.S.Wallet;
    TestTrue(TEXT("First passenger trip opens an affordable island"),Sim.Travel(1));
    TestEqual(TEXT("Passenger journey advances exactly thirty minutes"),Sim.S.Minute,StartMinute+Tide::TripMinutes);
    TestEqual(TEXT("First journey charges the published opening permit"),Sim.S.Wallet,StartMoney-Sim.Permit(1));
    const int AfterPermit=Sim.S.Wallet;
    TestTrue(TEXT("Return passenger journey succeeds"),Sim.Travel(0));
    TestEqual(TEXT("Return journey also advances thirty minutes"),Sim.S.Minute,StartMinute+Tide::TripMinutes*2);
    TestEqual(TEXT("Return journey has no recurring fare"),Sim.S.Wallet,AfterPermit);
    Sim.Progress(Tide::Dusk-Tide::TripMinutes+1-Sim.S.Minute);
    const int LateMinute=Sim.S.Minute,LateWallet=Sim.S.Wallet,LateNext=Sim.S.Next,LateLocal=Sim.S.Local;
    const int LateCargo=Sim.S.Cargo.Num();
    TestFalse(TEXT("Late trip is rejected before buying an opening permit"),Sim.Travel(2));
    TestEqual(TEXT("Rejected late trip preserves wallet"),Sim.S.Wallet,LateWallet);
    TestEqual(TEXT("Rejected late trip preserves clock"),Sim.S.Minute,LateMinute);
    TestEqual(TEXT("Rejected late trip preserves current island"),Sim.S.Local,LateLocal);
    TestEqual(TEXT("Rejected late trip preserves identifier sequence"),Sim.S.Next,LateNext);
    TestEqual(TEXT("Rejected late trip preserves cargo queue"),Sim.S.Cargo.Num(),LateCargo);
    TestFalse(TEXT("Rejected late trip does not open the target"),Sim.S.Lands[2].Owned);
    Tide::FSim Closing;Closing.StartGame(0,739,0);Closing.Setup(1);
    Closing.Progress(Tide::Dusk-Tide::TripMinutes-Closing.S.Minute);
    TestTrue(TEXT("Passenger journey may finish exactly at closing"),Closing.Travel(1));
    TestEqual(TEXT("Exact-closing journey settles one day"),Closing.S.Day,2);
    TestEqual(TEXT("Exact-closing journey stops next morning"),Closing.S.Minute,Tide::DayStart);
    TestEqual(TEXT("Exact-closing journey preserves destination"),Closing.S.Local,1);
    TestTrue(TEXT("Exact-closing journey raises the standard new-day signal"),Closing.NewDay);
    Tide::FSim Poor;Poor.StartGame(2,743,0);Poor.Here().At(Poor.Here().Dock)->Kind=Tide::Station;Poor.Rebuild(Poor.Here());
    const int PoorWallet=Poor.S.Wallet,PoorMinute=Poor.S.Minute;
    TestFalse(TEXT("Unaffordable opening permit is rejected before departure"),Poor.Travel(1));
    TestEqual(TEXT("Unaffordable journey preserves money"),Poor.S.Wallet,PoorWallet);
    TestEqual(TEXT("Unaffordable journey preserves time"),Poor.S.Minute,PoorMinute);
    TestFalse(TEXT("Unaffordable journey does not create a target town"),Poor.S.Lands[1].Owned);
    TestTrue(TEXT("Passenger-trip session remains valid"),Tide::FSim::Valid(Sim.S));
    TestTrue(TEXT("Exact-closing destination remains valid"),Tide::FSim::Valid(Closing.S));
    CheckLedger(*this,Sim,TEXT("Passenger travel"));CheckLedger(*this,Closing,TEXT("Closing-time passenger travel"));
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
    Land.ById(PrivateHome)->Owner=Stranger;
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
    TestEqual(TEXT("Family movement does not transfer title ownership"),Land.ById(PrivateHome)->Owner,Stranger);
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandPersonalStoryDefinitionsTest,"TideIsland.Simulation.PersonalStoryDefinitions",SimFlags)
bool FTideIslandPersonalStoryDefinitionsTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,809,0);
    TSet<int> Ids;
    for(int Arc=0;Arc<6;++Arc)
    {
        const auto& Person=Sim.Here().People[Arc];
        TestEqual(TEXT("Opening pioneer retains its stable story identity"),Person.StoryArc,Arc);
        TestEqual(TEXT("Opening story starts uncompleted"),Person.StoryStage,0);
        TestEqual(TEXT("Opening request waits for acquaintance"),Person.ActiveStoryId,0);
        TestNotNull(TEXT("Locked next request can be previewed"),Tide::PersonalStoryFor(Person));
        TestTrue(TEXT("Locked requirement explains needed affinity"),Sim.StoryRequirement(Person).Contains(TEXT("好感")));
        for(int Stage=0;Stage<3;++Stage)
        {
            const int Id=(Arc+1)*100+Stage+1;
            const auto* Story=Tide::PersonalStoryDefinition(Id);
            TestNotNull(TEXT("All eighteen stable personal story IDs exist"),Story);if(!Story)return false;
            TestFalse(TEXT("Personal story identity is unique"),Ids.Contains(Id));Ids.Add(Id);
            TestEqual(TEXT("Story definition has its expected arc"),Story->Arc,Arc);
            TestEqual(TEXT("Story definition has its expected stage"),Story->Stage,Stage);
            TestEqual(TEXT("Story affinity gate follows the three relationship stages"),Story->Affinity,Stage==0?16:Stage==1?40:72);
            TestTrue(TEXT("Personal request has a valid bag item and modest quantity"),Story->Item>=0&&Story->Item<Tide::GrainSeed&&Story->Quantity>=1&&Story->Quantity<=8);
            TestTrue(TEXT("Personal request checks an actual facility"),Story->Facility>=0&&Story->Facility<Tide::CountKinds);
            TestTrue(TEXT("Personal story reward has a practical item"),Story->RewardItem>=0&&Story->RewardItem<Tide::CountItems&&Story->RewardQuantity>0);
            TestTrue(TEXT("Personal story cash is modest and bounded"),Story->Cash>=0&&Story->Cash<=200);
            TestTrue(TEXT("Every personal request has handwritten scene text"),FString(Story->Request).Len()>70);
            TestTrue(TEXT("Every personal request has a handwritten conclusion"),FString(Story->Thanks).Len()>35);
        }
    }
    TestEqual(TEXT("Exactly eighteen personal stories are defined"),Ids.Num(),18);
    TestNull(TEXT("Unknown personal-story ID has no definition"),Tide::PersonalStoryDefinition(999));
    TestNull(TEXT("Generic resident has no pioneer story"),Tide::PersonalStoryFor(Sim.Here().People[6]));
    TestTrue(TEXT("Generic resident has no misleading story title"),Tide::StoryTitle(Sim.Here().People[6]).IsEmpty());
    TestTrue(TEXT("Opening pioneer identities remain valid"),Tide::FSim::Valid(Sim.S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandPersonalStoryArcsTest,"TideIsland.Simulation.PersonalStorySixArcs",SimFlags)
bool FTideIslandPersonalStoryArcsTest::RunTest(const FString&)
{
    for(int Arc=0;Arc<6;++Arc)
    {
        Tide::FSim Sim;Sim.StartGame(1,821+Arc,0);
        const int PersonId=Sim.Here().People[Arc].Id;
        int EarnedCash=0;
        for(int Stage=0;Stage<3;++Stage)
        {
            auto* Person=Sim.Here().Person(PersonId);
            const auto Definition=*Tide::PersonalStoryFor(*Person);
            Person->Affinity=Definition.Affinity-1;Sim.RefreshPersonalStories();
            TestEqual(TEXT("Request cannot activate before its affinity gate"),Person->ActiveStoryId,0);
            TestFalse(TEXT("Locked personal request cannot be completed"),Sim.CanCompletePersonalStory(PersonId));
            Person->Affinity=Definition.Affinity;Sim.RefreshPersonalStories();
            TestEqual(TEXT("Affinity gate activates the stable stage ID"),Person->ActiveStoryId,Definition.Id);
            if(!Sim.Here().Built(Definition.Facility))
            {
                const FIntPoint Tile(12+Stage,Arc-8);
                Sim.Here().Nodes.RemoveAll([&](const auto& Node){return Node.Cell==Tile;});
                Sim.Add(Sim.Here(),Definition.Facility,Tile);
                Sim.Rebuild(Sim.Here());
            }
            Sim.S.Pack[Definition.Item]=Definition.Quantity;
            Sim.S.Player=Person->Position;
            const int BeforeItem=Sim.S.Pack[Definition.Item],BeforeReward=Sim.S.Pack[Definition.RewardItem],BeforeWallet=Sim.S.Wallet;
            const int BeforeGift=Person->GiftDay,BeforeTalk=Person->TalkDay,BeforeAffinity=Person->Affinity,BeforeFame=Sim.S.Fame;
            TestTrue(TEXT("Activated nearby request with actual facility and bag goods is completable"),Sim.CanCompletePersonalStory(PersonId));
            TestTrue(TEXT("Personal story stage completes"),Sim.CompletePersonalStory(PersonId));
            Person=Sim.Here().Person(PersonId);
            TestEqual(TEXT("Story delivery consumes the exact requested bag goods"),Sim.S.Pack[Definition.Item],BeforeItem-Definition.Quantity+(Definition.Item==Definition.RewardItem?Definition.RewardQuantity:0));
            TestEqual(TEXT("Story delivery grants the exact quoted practical reward"),Sim.S.Pack[Definition.RewardItem],BeforeReward+Definition.RewardQuantity-(Definition.Item==Definition.RewardItem?Definition.Quantity:0));
            TestEqual(TEXT("Story delivery pays exact modest cash"),Sim.S.Wallet,BeforeWallet+Definition.Cash);
            TestEqual(TEXT("Story delivery awards one reputation"),Sim.S.Fame,BeforeFame+1);
            TestEqual(TEXT("Story advances exactly one stage"),Person->StoryStage,Stage+1);
            TestEqual(TEXT("Story delivery does not occupy daily gift"),Person->GiftDay,BeforeGift);
            TestEqual(TEXT("Story delivery does not duplicate daily conversation"),Person->TalkDay,BeforeTalk);
            TestEqual(TEXT("Story reward does not bypass the next friendship gate"),Person->Affinity,BeforeAffinity);
            TestFalse(TEXT("A repeated completion callback cannot claim another reward"),Sim.CompletePersonalStory(PersonId));
            TestEqual(TEXT("Repeated completion preserves wallet"),Sim.S.Wallet,BeforeWallet+Definition.Cash);
            EarnedCash+=Definition.Cash;
            TestEqual(TEXT("Personal rewards use earned-grant ledger"),Sim.S.Today.Flow[Tide::Grants],EarnedCash);
            TestTrue(TEXT("Each completed stage remains save-valid"),Tide::FSim::Valid(Sim.S));
            CheckLedger(*this,Sim,TEXT("Personal story stage"));
        }
        const auto* Person=Sim.Here().Person(PersonId);
        TestNull(TEXT("Completed arc has no further request definition"),Tide::PersonalStoryFor(*Person));
        TestFalse(TEXT("Completed arc retains a warm title"),Tide::StoryTitle(*Person).IsEmpty());
        TestTrue(TEXT("Completed arc retains a personal epilogue"),Tide::StoryText(*Person).Len()>30);
        TestTrue(TEXT("Completed arc is clearly identified in requirement text"),Sim.StoryRequirement(*Person).Contains(TEXT("完成")));
        TestFalse(TEXT("Completed arc cannot pay again"),Sim.CanCompletePersonalStory(PersonId));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandPersonalStoryAtomicityTest,"TideIsland.Simulation.PersonalStoryRequirements",SimFlags)
bool FTideIslandPersonalStoryAtomicityTest::RunTest(const FString&)
{
    Tide::FSim Sim;Sim.StartGame(1,839,0);
    const int PersonId=Sim.Here().People[0].Id;auto* Person=Sim.Here().Person(PersonId);
    Person->Affinity=16;Sim.RefreshPersonalStories();
    const auto Definition=*Tide::PersonalStoryFor(*Person);
    BeginFixtureDay(Sim,100);Sim.RefreshPersonalStories();
    TestEqual(TEXT("An unfinished personal request has no expiry or replacement"),Person->ActiveStoryId,Definition.Id);
    Sim.S.Pack[Definition.Item]=0;Sim.Here().Stocks[Definition.Item]=99;Sim.S.Player=Person->Position;
    const int Cash=Sim.S.Wallet,Stage=Person->StoryStage;
    TestFalse(TEXT("Warehouse goods cannot replace a personal hand delivery"),Sim.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Failed story handover does not consume warehouse stock"),Sim.Here().Stocks[Definition.Item],99);
    TestEqual(TEXT("Failed story handover does not pay cash"),Sim.S.Wallet,Cash);
    TestEqual(TEXT("Failed story handover does not advance stage"),Person->StoryStage,Stage);
    TestTrue(TEXT("Requirement states exact bag shortage"),Sim.StoryRequirement(*Person).Contains(TEXT("需要 3，背包 0")));
    Sim.S.Pack[Definition.Item]=Definition.Quantity;
    TArray<int> Fields;for(auto& Place:Sim.Here().Places)if(Place.Kind==Definition.Facility){Fields.Add(Place.Id);Place.Hours=1;}
    TestFalse(TEXT("Unfinished facility cannot satisfy a personal request"),Sim.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Failed facility check preserves delivery goods"),Sim.S.Pack[Definition.Item],Definition.Quantity);
    TestTrue(TEXT("Requirement identifies missing ready facility"),Sim.StoryRequirement(*Person).Contains(Tide::Plans[Definition.Facility].Label));
    for(int Id:Fields){Sim.Here().ById(Id)->Hours=0;Sim.Here().ById(Id)->Online=false;}
    TestFalse(TEXT("Closed facility cannot satisfy a personal request"),Sim.CompletePersonalStory(PersonId));
    for(int Id:Fields)Sim.Here().ById(Id)->Online=true;
    Sim.S.Player=Person->Position+FVector2D(3,0);
    TestFalse(TEXT("Distant resident cannot receive a hand delivery"),Sim.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Failed distance check preserves delivery goods"),Sim.S.Pack[Definition.Item],Definition.Quantity);
    Sim.S.Player=Person->Position;
    Sim.S.Pack[Definition.RewardItem]=999;
    TestFalse(TEXT("Full seed pocket blocks delivery before consuming requested goods"),Sim.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Rejected full-pocket reward preserves requested goods"),Sim.S.Pack[Definition.Item],Definition.Quantity);
    TestEqual(TEXT("Rejected full-pocket reward preserves story stage"),Person->StoryStage,Stage);
    Sim.S.Pack[Definition.RewardItem]=0;
    Person->GiftDay=Sim.S.Day;
    TestTrue(TEXT("A story handover still works after today's ordinary gift"),Sim.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Story handover preserves the existing gift date"),Person->GiftDay,Sim.S.Day);
    const int Generic=Sim.Here().People[6].Id;
    TestFalse(TEXT("Generic resident cannot claim a pioneer story reward"),Sim.CompletePersonalStory(Generic));
    TestFalse(TEXT("Unknown resident cannot claim a personal reward"),Sim.CompletePersonalStory(MAX_int32));
    Sim.Setup(1);Sim.S.Local=1;
    TestFalse(TEXT("Personal handover requires being on the resident's island"),Sim.CanCompletePersonalStory(PersonId));
    Sim.S.Local=0;
    Tide::FSim FullBag;FullBag.StartGame(1,847,0);
    auto* Maker=FullBag.Here().People.FindByPredicate([](const auto& Resident){return Resident.StoryArc==3;});
    TestNotNull(TEXT("Fixture includes the woodworking pioneer"),Maker);if(!Maker)return false;
    Maker->StoryStage=1;Maker->Affinity=40;FullBag.RefreshPersonalStories();
    FullBag.Add(FullBag.Here(),Tide::Workshop,{12,-8});
    FullBag.S.Pack.Init(0,Tide::CountItems);FullBag.S.Pack[Tide::Chair]=1;FullBag.S.Pack[Tide::Rock]=59;
    FullBag.S.Player=Maker->Position;
    const int MakerId=Maker->Id,FullCash=FullBag.S.Wallet;
    TestFalse(TEXT("A bulky reward is preflighted against post-handover bag capacity"),FullBag.CompletePersonalStory(MakerId));
    TestEqual(TEXT("Rejected bulky reward preserves requested chair"),FullBag.S.Pack[Tide::Chair],1);
    TestEqual(TEXT("Rejected bulky reward preserves wallet"),FullBag.S.Wallet,FullCash);
    TestEqual(TEXT("Rejected bulky reward preserves story stage"),Maker->StoryStage,1);
    FullBag.S.Pack[Tide::Rock]=52;
    TestTrue(TEXT("Freeing exactly enough bag space permits the personal reward"),FullBag.CompletePersonalStory(MakerId));
    TestEqual(TEXT("Accepted bulky reward stays within bag capacity"),FullBag.S.BagSize(),60);
    for(int Deficit:{20,100})
    {
        Tide::FSim Recovery;Recovery.StartGame(1,851,0);
        auto& Neighbour=Recovery.Here().People[0];Neighbour.Affinity=16;Recovery.RefreshPersonalStories();
        Recovery.S.Pack[Tide::Carrot]=3;Recovery.S.Player=Neighbour.Position;
        Recovery.Change(Tide::Events,-Recovery.S.Wallet-Deficit);Recovery.S.Insolvent=1;Recovery.S.Negative=4;
        TestTrue(TEXT("A finite earned personal handover remains available during financial recovery"),Recovery.CompletePersonalStory(Neighbour.Id));
        TestEqual(TEXT("Personal payout credits its exact amount during recovery"),Recovery.S.Wallet,35-Deficit);
        TestEqual(TEXT("Only a fully funded recovery clears insolvency"),Recovery.S.Insolvent,Deficit<35?0:1);
        TestEqual(TEXT("Fully funded recovery resets consecutive negative days"),Recovery.S.Negative,Deficit<35?0:4);
        const int Minute=Recovery.S.Minute;Recovery.Progress(1);
        TestEqual(TEXT("Clock resumes only after cash is restored"),Recovery.S.Minute,Minute+(Deficit<35?1:0));
        CheckLedger(*this,Recovery,TEXT("Earned personal recovery"));
        TestTrue(TEXT("Personal financial recovery stays save-valid"),Tide::FSim::Valid(Recovery.S));
    }
    TestTrue(TEXT("Story requirement failures leave a valid playable state"),Tide::FSim::Valid(Sim.S));
    CheckLedger(*this,Sim,TEXT("Personal story atomicity"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideIslandPersonalStorySaveTest,"TideIsland.Simulation.PersonalStorySaveMigration",SimFlags)
bool FTideIslandPersonalStorySaveTest::RunTest(const FString&)
{
    FTemporarySave LegacySave;
    Tide::FSim Legacy;Legacy.StartGame(1,853,0);BeginFixtureDay(Legacy,15);Legacy.RefreshCommissions();Legacy.S.Version=5;
    Legacy.Here().People[0].Affinity=50;Legacy.Here().People[1].Affinity=20;
    const int PersonId=Legacy.Here().People[0].Id,PartnerAge=Legacy.Here().People[1].Age,ChildHome=Legacy.Here().People[6].Home;
    TestTrue(TEXT("Writes real version-five envelope with all story properties absent"),WriteEnvelope(LegacySave.Slot,Legacy.S,5));
    Tide::FSim Loaded;Loaded.StartGame(2,997,0);
    TestTrue(TEXT("Version-five save with no story fields migrates"),Loaded.Load(LegacySave.Slot));
    TestEqual(TEXT("Version-five migration reaches version six"),Loaded.S.Version,Tide::Version);
    TestEqual(TEXT("Legacy story identity assigned by surviving pioneer's stable name"),Loaded.Here().Person(PersonId)->StoryArc,0);
    TestEqual(TEXT("Legacy affinity activates only first unfinished stage"),Loaded.Here().Person(PersonId)->ActiveStoryId,101);
    TestEqual(TEXT("Legacy migration does not invent completed personal stages"),Loaded.Here().Person(PersonId)->StoryStage,0);
    TestEqual(TEXT("Story migration preserves family ages"),Loaded.Here().People[1].Age,PartnerAge);
    TestEqual(TEXT("Story migration preserves child housing"),Loaded.Here().People[6].Home,ChildHome);
    TestEqual(TEXT("Version-five story migration preserves existing commission count"),Loaded.S.Commissions.Num(),Legacy.S.Commissions.Num());
    TestEqual(TEXT("Version-five story migration preserves weekly refresh day"),Loaded.S.CommissionRefreshDay,Legacy.S.CommissionRefreshDay);
    TestEqual(TEXT("Version-five story migration preserves commission identity"),Loaded.S.Commissions[0].Id,Legacy.S.Commissions[0].Id);
    auto* Person=Loaded.Here().Person(PersonId);Loaded.S.Player=Person->Position;Loaded.S.Pack[Tide::Carrot]=3;
    TestTrue(TEXT("Migrated personal request can be completed"),Loaded.CompletePersonalStory(PersonId));
    TestEqual(TEXT("Next earned request activates after first completion"),Person->ActiveStoryId,102);
    const int Wallet=Loaded.S.Wallet;
    Person->Name=TEXT("小满的新名字");
    FTemporarySave CurrentSave;TestTrue(TEXT("Version-six personal progress saves"),Loaded.Save(CurrentSave.Slot));
    Tide::FSim Restored;Restored.StartGame(1,859,0);
    TestTrue(TEXT("Version-six personal progress reloads"),Restored.Load(CurrentSave.Slot));
    Person=Restored.Here().Person(PersonId);
    TestEqual(TEXT("Stable story arc survives display-name change"),Person->StoryArc,0);
    TestEqual(TEXT("Completed personal stage survives reload"),Person->StoryStage,1);
    TestEqual(TEXT("Active personal request identity survives reload"),Person->ActiveStoryId,102);
    TestEqual(TEXT("Personal reward cannot be repaid by reload"),Restored.S.Wallet,Wallet);
    FTISession Invalid=Restored.S;Invalid.Lands[0].People[0].StoryStage=4;
    TestFalse(TEXT("Out-of-range personal stage is rejected"),Tide::FSim::Valid(Invalid));
    Invalid=Restored.S;Invalid.Lands[0].People[0].ActiveStoryId=603;
    TestFalse(TEXT("Mismatched active personal identity is rejected"),Tide::FSim::Valid(Invalid));
    Invalid=Restored.S;Invalid.Lands[0].People[1].StoryArc=0;
    TestFalse(TEXT("Duplicate pioneer story identity is rejected"),Tide::FSim::Valid(Invalid));
    Invalid=Restored.S;Invalid.Lands[0].People[6].StoryStage=1;
    TestFalse(TEXT("Generic resident cannot carry hidden personal progress"),Tide::FSim::Valid(Invalid));
    Tide::FSim Absent;Absent.StartGame(1,863,0);const int Departed=Absent.Here().People[2].Id;
    Absent.Emigrate(Absent.Here(),Departed,false);Absent.S.Version=5;
    FTemporarySave AbsentSave;TestTrue(TEXT("Writes legacy town after pioneer departure"),WriteEnvelope(AbsentSave.Slot,Absent.S,5));
    TestTrue(TEXT("Legacy migration accepts a departed pioneer"),Restored.Load(AbsentSave.Slot));
    TestNull(TEXT("Migration never recreates a departed resident"),Restored.Here().Person(Departed));
    int SurvivingArcs=0;for(const auto& Resident:Restored.Here().People)SurvivingArcs+=Resident.StoryArc>=0;
    TestEqual(TEXT("Only five surviving pioneers gain personal stories"),SurvivingArcs,5);
    TestTrue(TEXT("Migrated personal stories remain valid"),Tide::FSim::Valid(Restored.S));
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
            if(Sim.S.Event>=0)Sim.Respond(Day%2);
            const int BeforeDay=Sim.S.Day;
            Sim.Progress(24*60);
            if(!TestEqual(FString::Printf(TEXT("Difficulty %d run %d calendar advances"),Difficulty,Day),Sim.S.Day,BeforeDay+1))return false;
            if(!TestTrue(FString::Printf(TEXT("Difficulty %d day %d valid session"),Difficulty,Sim.S.Day),Tide::FSim::Valid(Sim.S)))return false;
            CheckLedger(*this,Sim,FString::Printf(TEXT("Difficulty %d day %d"),Difficulty,Sim.S.Day));
            for(const auto& Land:Sim.S.Lands)if(Land.Owned)
            {
                TestTrue(TEXT("Population never exceeds housing"),Land.People.Num()<=Land.Housing());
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
