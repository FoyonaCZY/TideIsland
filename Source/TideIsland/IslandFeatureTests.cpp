#include "IslandEconomics.h"
#include "IslandTune.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "IslandSim.h"
#include "IslandCompany.h"
#include "IslandFestival.h"
#include "IslandModules.h"
#include "IslandPhoto.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandStorm.h"
#include "IslandSupply.h"
#include "IslandTown.h"
#include "IslandVisitors.h"
#include "IslandAbroad.h"
#include "IslandAlarms.h"
#include "IslandPolitics.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace TideFeature
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
// A small working resort with one of nearly everything, so every happening has somebody to happen to.
static void Resort(Tide::FSim& G,int Seed)
{
    using namespace Tide;
    G.StartGame(1,Seed,0);G.OpenAll=true;G.Change(Grants,30000);G.S.Chapter=StoryCount;G.S.Fame=55;
    auto& L=G.Here();
    const int Kinds[]={Kitchen,Bakery,Cafe,JuiceBar,Inn,Hotel,ParcelStation,EbikeDock,Barbecue,Toilet,Well,Well,Wind,Wind,Recycle,Station,Home,Home,Apt,Beach,GiftShop};
    int Made=0;
    for(int Kind:Kinds)
    {
        FIntPoint Best(-99,-99);int Far=MAX_int32;
        for(int X=-10;X<=20;++X)for(int Y=-16;Y<=16;++Y){const FIntPoint At(X,Y);if(!G.Quote(Kind,At,true).Valid())continue;const int D=Range(At,FIntPoint(2,0));if(D<Far){Far=D;Best=At;}}
        if(Best.X>-90&&G.Build(Kind,Best,Made%CountStyles,Made%4))++Made;
    }
    for(auto& B:L.Places)B.Hours=0;
    G.Rebuild(L);G.Assign(L);G.Utilities(L);
    G.Progress(24*60);G.Progress(24*60);
}
static bool Books(FAutomationTestBase& T,const Tide::FSim& G,const TCHAR* Where)
{
    int64 Sum=G.S.Today.Open;for(int V:G.S.Today.Flow)Sum+=V;
    return T.TestEqual(FString(Where)+TEXT(": the wallet matches the books"),int64(G.S.Wallet),Sum)&&T.TestTrue(FString(Where)+TEXT(": the session can be saved"),Tide::FSim::Valid(G.S));
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFirstOptionsTest,"TideIsland.Simulation.OptionsOnANewComputer",TideFeature::Flags)
bool FTideFirstOptionsTest::RunTest(const FString&)
{
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA/NewComputer.ini"));IFileManager::Get().Delete(*File,false,true,true);
    Tide::OpenOptions(File);GConfig->SetInt(TEXT("Tide"),TEXT("Graphics"),1,File);GConfig->Flush(true,File);
    FString Text;TestTrue(TEXT("The options file is written although there was none"),FFileHelper::LoadFileToString(Text,*File)&&Text.Contains(TEXT("Graphics=1")));
    int Back=0;TestTrue(TEXT("And read again"),GConfig->GetInt(TEXT("Tide"),TEXT("Graphics"),Back,File)&&Back==1);
    IFileManager::Get().Delete(*File,false,true,true);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideBuildToolsTest,"TideIsland.Simulation.BuildTools",TideFeature::Flags)
bool FTideBuildToolsTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;G.StartGame(1,733,0);G.Change(Grants,5000);auto& L=G.Here();
    auto Lot=[&](int Kind){for(int R=1;R<14;++R)for(int X=-R;X<=R;++X)for(int Y=-R;Y<=R;++Y)if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))==R&&G.Quote(Kind,{X,Y},true).Valid())return FIntPoint(X,Y);return FIntPoint(-99,-99);};
    // Chapters
    TestTrue(TEXT("A hotel is not for the first day"),G.Locked(Hotel)==3&&!G.Build(Hotel,Lot(Hotel),0,0));
    TestEqual(TEXT("Homes are there from the start"),G.Locked(Home),0);
    int Total=0;for(int Chapter=0;Chapter<=StoryCount;++Chapter)Total+=G.OpenedBy(Chapter).Num();
    TestEqual(TEXT("Every building opens in exactly one chapter"),Total,int(CountKinds));
    // Undo gives everything back, to both purses
    const int Wallet=G.S.Wallet,Dollars=G.S.Treasury.Reserves,Places=L.Places.Num();
    const FIntPoint At=Lot(Home);const auto Bill=G.Quote(Home,At,false,2);
    TestTrue(TEXT("A home costs both"),Bill.Price>0&&Bill.Dollars>0);
    TestTrue(TEXT("A home can be built"),G.Build(Home,At,1,2)&&L.Places.Num()==Places+1);
    TestEqual(TEXT("At the price on the tag"),FIntPoint(Wallet-G.S.Wallet,Dollars-G.S.Treasury.Reserves),FIntPoint(Bill.Price,Bill.Dollars));
    TestEqual(TEXT("One step can be taken back"),G.Undoable(),1);
    TestTrue(TEXT("Undo works"),G.Undo());
    TestTrue(TEXT("Undo returns money, dollars and lot"),G.S.Wallet==Wallet&&G.S.Treasury.Reserves==Dollars&&!L.At(At));
    TestTrue(TEXT("Build again"),G.Build(Home,At,1,2));G.Progress(5);
    TestEqual(TEXT("Once the clock moves it stays"),G.Undoable(),0);
    // Moving keeps the building whole
    StateRuns(G);
    auto* Shop=L.Places.FindByPredicate([](const auto& B){return B.Kind==Market;});
    if(!TestNotNull(TEXT("There is a store"),Shop))return false;
    const int Id=Shop->Id;const FIntPoint From=Shop->Cell;Shop->Level=2;
    auto& Till=OpenShop(G,L.Id,*Shop);Till.Stars=412;SetPrice(G,Id,3);
    const FIntPoint To=Lot(Market);const int Before=G.S.Wallet,Fee=G.MovingFee(*L.ById(Id));
    TestTrue(TEXT("The store moves"),G.Relocate(Id,To,3));
    TestTrue(TEXT("It arrives with level, price and rating"),L.ById(Id)->Cell==To&&L.ById(Id)->Turn==3&&L.ById(Id)->Level==2&&ShopAt(G.S,Id)&&ShopAt(G.S,Id)->Step==3&&ShopAt(G.S,Id)->Stars==412);
    TestTrue(TEXT("The fee is paid and the old lot is free"),G.S.Wallet==Before-Fee&&!L.At(From));
    TestTrue(TEXT("A move can be taken back too"),G.Undo()&&L.ById(Id)->Cell==From&&G.S.Wallet==Before);
    TestFalse(TEXT("Not onto somebody else"),G.Relocate(Id,L.Places[0].Cell,0));
    TideFeature::Books(*this,G,TEXT("After building, moving and undoing"));
    // Footfall
    FSim Busy;TideFeature::Resort(Busy,877);for(int Day=0;Day<5;++Day)Busy.Progress(24*60);
    int Most=0,Paved=0,Walked=0;
    for(const auto& B:Busy.Here().Places)if(IsRoad(B.Kind)){const int N=Footfall(Busy,Busy.Here(),B.Cell);Most=FMath::Max(Most,N);++Paved;Walked+=N>0;}
    TestTrue(FString::Printf(TEXT("Streets near the landing are walked: busiest %d, %d of %d used"),Most,Walked,Paved),Most>=20&&Walked>=5);
    TArray<int> Lacks;
    const auto* House=Busy.Here().Places.FindByPredicate([](const auto& B){return B.Kind==Cafe;});
    if(House)
    {
        const int Missing=ComboLacks(Busy.Here(),TeaStreet,Cafe,House->Cell,Lacks);
        TestTrue(TEXT("What a combo lacks and whether it holds agree"),(Missing==0)==((CombosAt(Busy.Here(),Cafe,House->Cell)&1<<TeaStreet)!=0));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideFeatureSaveTest,"TideIsland.Simulation.FeatureSaves",TideFeature::Flags)
bool FTideFeatureSaveTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;TideFeature::Resort(G,991);
    // Something of everything that runs over days: a law, a promise to somebody, ships, fish, a contract, an agreement, a fire and an illness.
    auto& S=G.S;S.Treasury.Reserves=9000;SetTax(G,TaxIncome,22);SetBudget(G,BudgetHealth,130);SetPeg(G,false);PrintMoney(G,300);
    TestTrue(TEXT("A law is passed"),SetLaw(G,LawPlastic,true));SetShipFee(G,2);TestTrue(TEXT("Fishing days are sold"),SellRights(G,10));
    {FTIDemand D;D.Id=S.Next++;D.Faction=Fishers;D.Kind=DemandTax;D.Target=TaxTrade;D.Many=0;D.Since=S.Day;D.Due=S.Day+9;S.Politics.Demands.Add(D);}
    {FTIDeal D;D.Id=S.Next++;D.Item=Fish;D.Country=Balon;D.Qty=900;D.Price=40;D.Due=S.Day+3;S.Trade.Offers.Add(D);TestTrue(TEXT("A contract is signed"),TakeDeal(G,S.Trade.Offers.Num()-1));}
    {FTIPact Pact;Pact.Matter=MatterFuel;Pact.Since=S.Day;Pact.Until=S.Day+5;S.Abroad.Pacts.Add(Pact);}
    {FTIFire Fire;for(const auto& B:G.Here().Places)if(B.Kind==Cafe)Fire.Place=B.Id;S.Alarms.Fires.Add(Fire);S.Alarms.Fever=6;}
    for(int Day=0;Day<4;++Day)G.Progress(24*60);
    if(!TestTrue(TEXT("Saves"),G.Save(TEXT("TideTest_Features"))))return false;
    FSim Back;Back.StartGame(1,5,0);
    if(!TestTrue(TEXT("Loads"),Back.Load(TEXT("TideTest_Features"))))return false;
    TestTrue(TEXT("The law is still in force"),LawOn(Back,LawPlastic));
    TestEqual(TEXT("Taxes and budgets survive"),FIntPoint(TaxOf(Back,TaxIncome),BudgetOf(Back,BudgetHealth)),FIntPoint(22,130));
    TestEqual(TEXT("So do both purses"),FIntPoint(Back.S.Wallet,Back.S.Treasury.Reserves),FIntPoint(S.Wallet,S.Treasury.Reserves));
    TestTrue(TEXT("What was agreed abroad runs on"),PactOn(Back,MatterFuel)&&Back.S.Trade.Deals.Num()==S.Trade.Deals.Num()&&Back.S.Trade.Deals.Num()>0);
    TestEqual(TEXT("Fishing days that were sold survive"),Back.S.Transit.Rights,S.Transit.Rights);
    TestEqual(TEXT("Demands survive"),Back.S.Politics.Demands.Num(),S.Politics.Demands.Num());
    TestEqual(TEXT("The dengue goes on"),Back.S.Alarms.Fever,S.Alarms.Fever);
    TestEqual(TEXT("Shops survive"),Back.S.Market.Shops.Num(),G.S.Market.Shops.Num());
    TestEqual(TEXT("Footfall survives"),Back.Here().Traffic.Num(),G.Here().Traffic.Num());
    for(int Day=0;Day<3;++Day){G.Progress(24*60);Back.Progress(24*60);}
    TestEqual(TEXT("A loaded game goes on exactly like the original"),Back.S.Wallet,G.S.Wallet);
    TestEqual(TEXT("In dollars as well"),Back.S.Treasury.Reserves,G.S.Treasury.Reserves);
    TestEqual(TEXT("And in what people think"),Back.S.Politics.Faith,G.S.Politics.Faith);
    return TideFeature::Books(*this,Back,TEXT("Loaded game three days later"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideStaffTest,"TideIsland.Simulation.StaffAndRest",TideFeature::Flags)
bool FTideStaffTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;TideFeature::Resort(G,733);auto& L=G.Here();
    const int Made=FillManagers(G);
    TestTrue(TEXT("Shops found a manager"),Made>0);
    TestEqual(TEXT("A second pass has nothing left it could do for those"),FillManagers(G),0);
    TMap<int,int> Led;for(const auto& Shop:G.S.Market.Shops)if(Shop.Manager)Led.Add(Shop.Place,Shop.Manager);
    int Days=0,Rested=0,Alone=0;
    for(int Day=0;Day<14;++Day)
    {
        G.Progress(24*60);++Days;
        TMap<int,int> Team,Off,Ill;
        for(const auto& R:L.People)if(R.Work){++Team.FindOrAdd(R.Work);if(R.Resting){++Off.FindOrAdd(R.Work);if(OnLeave(R,G.S.Day))++Ill.FindOrAdd(R.Work);else ++Rested;}}
        for(const auto& Row:Team)
        {
            const auto* B=L.ById(Row.Key);const int Away=Off.FindRef(Row.Key);
            TestTrue(TEXT("Weekly rest never shuts a shop, only an illness can"),Away<Row.Value||Away==Ill.FindRef(Row.Key));
            TestEqual(TEXT("Hands on duty are counted right"),B->Jobs,Row.Value-Away);
            Alone+=Row.Value==1;
        }
        for(const auto& Row:Led)
        {
            const auto* Boss=L.Person(Row.Value);const auto* Shop=ShopAt(G.S,Row.Key);
            if(Boss&&Boss->Adult()&&Shop&&Shop->Manager==Row.Value&&L.ById(Row.Key)->JobSlots())TestEqual(TEXT("A manager stays with the shop over night"),Boss->Work,Row.Key);
        }
        if(!TideFeature::Books(*this,G,*FString::Printf(TEXT("Staff day %d"),Day)))return false;
    }
    TestTrue(TEXT("People get days off after the first week"),Rested>0);
    AddInfo(FString::Printf(TEXT("%d days off in %d days, %d single-handed shifts"),Rested,Days,Alone));
    // Money, training, a day off, a new place
    FTIPerson* R=L.People.FindByPredicate([&](const auto& P){return P.Adult()&&P.Work&&!P.AwayFor&&P.Skill<7&&!(L.ById(P.Work)->Owner);});
    if(!TestNotNull(TEXT("There is somebody to look after"),R))return false;
    const int Id=R->Id,Wage=R->Wage;
    TestTrue(TEXT("A raise is given"),GiveRaise(G,Id,4));TestEqual(TEXT("It is paid from today"),L.Person(Id)->Wage,Wage+4);
    TestFalse(TEXT("Nobody earns less than the usual"),GiveRaise(G,Id,-4)&&GiveRaise(G,Id,-4));
    const int Skill=L.Person(Id)->Skill,Money=G.S.Wallet;
    TestTrue(TEXT("Training is booked"),SendToTraining(G,Id));TestEqual(TEXT("It costs what it says"),G.S.Wallet,Money-TrainingFee(G));
    TestFalse(TEXT("Not twice at once"),SendToTraining(G,Id));
    G.Progress(24*60);TestTrue(TEXT("Away the next day"),L.Person(Id)->Resting||!L.Person(Id)->Work);
    G.Progress(24*60);G.Progress(24*60);
    TestTrue(TEXT("Back and better"),L.Person(Id)&&!L.Person(Id)->Resting==!(OnLeave(*L.Person(Id),G.S.Day))||L.Person(Id)->Skill>Skill);
    TestTrue(TEXT("Skill went up"),L.Person(Id)&&L.Person(Id)->Skill>=Skill+2);
    // Somebody has enough
    R=L.Person(Id);R->Mood=20;R->Unhappy=3;R->Notice=G.S.Day;
    TestTrue(TEXT("More money keeps them"),GiveRaise(G,Id,6));TestEqual(TEXT("The notice is off the table"),L.Person(Id)->Notice,0);
    R=L.Person(Id);R->Mood=44;R->Notice=G.S.Day;R->Listened=0;
    TestTrue(TEXT("Listening helps"),HearOut(G,Id));TestFalse(TEXT("But not every day"),HearOut(G,Id));
    const int People=L.People.Num();
    R=L.Person(Id);R->Notice=G.S.Day-NoticeDays;R->Mood=5;R->Hunger=0;R->Balance=0;
    G.Progress(24*60);TestTrue(TEXT("Ignored for days, they leave"),!L.Person(Id)||L.Person(Id)->Mood>=54);
    AddInfo(FString::Printf(TEXT("%d people before, %d after"),People,L.People.Num()));
    for(int Policy=0;Policy<CountRest;++Policy){TestTrue(TEXT("The rest policy can be set"),SetRest(G,Policy));G.Progress(24*60);TestTrue(TEXT("And saved"),FSim::Valid(G.S));}
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideStormTest,"TideIsland.Simulation.Typhoon",TideFeature::Flags)
bool FTideStormTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim Base;TideFeature::Resort(Base,644);
    // Nothing done, a careful owner, and one who keeps the guests and feeds them. Then the two ways it can miss.
    int Hurt[3]={},Bill[3]={},Praised[3]={},Stranded[3]={},Fame[3]={},Paid[3]={};
    for(int Round=0;Round<6;++Round)for(int Way=0;Way<3;++Way)
    {
        FSim G=Base;G.S.WeatherSeed+=Round*131;for(int D=0;D<Round%3;++D)G.Progress(24*60);
        PlanStorm(G,G.S.Day+3,TurnHit);auto& X=G.S.Storm;
        TestEqual(TEXT("The forecast says it is on the way"),X.Phase,int(StormWatch));
        const int Before=G.S.Wallet;
        if(Way){SetGuard(G,GuardFull);SetGuard(G,GuardSupplies);}
        if(Way==1){SetGuard(G,GuardBoats);SetGuard(G,GuardRefund);}
        Paid[Way]+=Before-G.S.Wallet;
        TestTrue(TEXT("Nothing is bought twice"),!Way||!SetGuard(G,GuardFull));
        G.Progress(24*60);G.Progress(24*60);
        TestEqual(TEXT("Tomorrow"),X.Lands-G.S.Day,1);TestTrue(TEXT("Things lie about outside"),X.Loose.Num()>=4);
        if(Way)for(int I=0;I<X.Loose.Num();++I){G.S.Energy=50;TakeIn(G,I);}
        if(Way)TestEqual(TEXT("Everything is inside"),LooseLeft(X),0);
        G.Progress(24*60);
        TestEqual(TEXT("It is here"),X.Phase,int(StormLanding));TestEqual(TEXT("And it blows"),G.S.Weather,int(Gale));
        TestFalse(TEXT("No boat lands in a typhoon"),G.S.VisitorBook.Boats.ContainsByPredicate([](const auto& Boat){return Boat.Island==0;}));
        G.Progress(12*60-G.S.Minute);
        TestTrue(TEXT("Everybody is inside"),StormIndoors(G.S)&&!G.S.VisitorBook.Guests.ContainsByPredicate([&](const auto& Guest){return Guest.Island==0&&Guest.State!=GuestAsleep;}));
        G.Progress(14*60-G.S.Minute);TestTrue(TEXT("The eye is quiet"),StormEye(G.S)&&G.S.Weather!=Gale);
        G.Progress(16*60-G.S.Minute);TestEqual(TEXT("Then it is back"),G.S.Weather,int(Gale));
        G.Progress(20*60-G.S.Minute);TestEqual(TEXT("Over by the evening"),X.Phase,int(StormAfter));TestTrue(TEXT("There is a summary"),X.Unread);
        Hurt[Way]+=X.Hurt;Bill[Way]+=X.Bill;Praised[Way]+=X.Praised;Stranded[Way]+=X.Stranded;Fame[Way]+=X.Fame;
        if(!TideFeature::Books(*this,G,TEXT("After the typhoon")))return false;
        for(int Day=0;Day<5;++Day)G.Progress(24*60);
        TestEqual(TEXT("Cleared up"),X.Phase,int(StormNone));
        TestFalse(TEXT("Every building is mended"),G.Here().Places.ContainsByPredicate([](const auto& B){return B.Repair;}));
        if(!TideFeature::Books(*this,G,TEXT("Days after the typhoon")))return false;
    }
    const TCHAR* Who[]={TEXT("Careless"),TEXT("Careful"),TEXT("Hosting")};
    for(int Way=0;Way<3;++Way)AddInfo(FString::Printf(TEXT("%s, six storms: %d buildings hurt, bill %d, %d stranded, %d pleased, fame %+d, spent %d"),Who[Way],Hurt[Way],Bill[Way]*10,Stranded[Way],Praised[Way],Fame[Way],Paid[Way]*10));
    TestTrue(TEXT("Preparing pays"),Hurt[1]*2<Hurt[0]&&Bill[1]<Bill[0]);
    TestTrue(TEXT("Guests who are looked after say so"),Praised[2]>Praised[0]&&Fame[2]>Fame[0]);
    TestTrue(TEXT("Fewer are stuck when the boats stop in time"),Stranded[1]<Stranded[0]);
    for(int Turn:{int(TurnBrush),int(TurnAway)})
    {
        FSim G=Base;PlanStorm(G,G.S.Day+3,Turn);for(int Day=0;Day<3;++Day)G.Progress(24*60);
        TestTrue(TEXT("It went past"),G.S.Storm.Phase==StormAfter&&G.S.Weather!=Gale&&G.S.Storm.Hurt==0);
        for(int Day=0;Day<4;++Day)G.Progress(24*60);
        TestEqual(TEXT("And is forgotten"),G.S.Storm.Phase,int(StormNone));
    }
    // Left to itself the first summer brings one, and it stays off the festivals.
    FSim G;G.StartGame(1,58,0);int Seen=0,First=0;
    for(int Day=0;Day<56*2&&!G.S.Insolvent;++Day)
    {
        const int Phase=G.S.Storm.Phase;G.Progress(24*60);G.Change(Grants,40);
        if(Phase==StormNone&&G.S.Storm.Phase==StormWatch){++Seen;if(!First)First=G.S.Storm.Lands;TestTrue(TEXT("Never on a festival"),FestivalOn(G.S.Storm.Lands)<0);}
    }
    TestTrue(FString::Printf(TEXT("One to four typhoons in two years, got %d"),Seen),Seen>=1&&Seen<=4);
    TestTrue(TEXT("The first comes in the first wet season"),First>28&&First<=56);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePhotoTest,"TideIsland.Simulation.PhotosAndFeed",TideFeature::Flags)
bool FTidePhotoTest::RunTest(const FString&)
{
    using namespace Tide;
    FSim G;TideFeature::Resort(G,611);auto& S=G.S;S.Weather=Sunny;S.Minute=17*60;
    auto One=[](int Kind,double U,double V,double Big){FShotItem X;X.Info=Kind;X.Worth=InterestOf(Kind,X.Subject);X.U=U;X.V=V;X.Big=Big;X.Name=Plans[Kind].Label;return X;};
    FShot Good;Good.Items={One(Beacon,.33,-.05,.3),One(Home,-.6,.2,.2)};Good.People=6;Judge(G,Good);
    TestEqual(TEXT("The lighthouse is what it is about"),Good.Main,0);TestTrue(TEXT("Evening light is good light"),Good.Mood==LightGolden&&Good.Light>=18);TestTrue(FString::Printf(TEXT("A good picture scores well, %d"),Good.Score),Good.Score>=75);
    FShot Bad;Bad.Items={One(Home,.93,.9,.05)};S.Minute=12*60;Judge(G,Bad);TestTrue(FString::Printf(TEXT("A bad one does not, %d"),Bad.Score),Bad.Score<35);
    FShot Empty;Judge(G,Empty);TestEqual(TEXT("Nothing in it"),Empty.Main,-1);TestTrue(TEXT("Still a picture"),Empty.Score>=1);
    S.Minute=17*60;const int Fame=S.Fame;
    const int First=KeepPhoto(G,Good,TEXT("a.jpg")).Id;TestFalse(TEXT("It has a caption"),PhotoCaption(S.Album.Photos[0]).IsEmpty());
    TestTrue(TEXT("It can be posted"),PostPhoto(G,First));TestFalse(TEXT("Once"),PostPhoto(G,First));TestTrue(TEXT("People like it"),S.Album.Photos[0].Likes>40);TestTrue(TEXT("And hear of the island"),S.Fame>Fame||Fame>=100);
    TestTrue(TEXT("They have something to say"),Remarks(G,S.Album.Photos[0]).Num()>=2);
    FShot Same=Good;Judge(G,Same);TestTrue(TEXT("The same picture again is worth less"),Same.Stale&&Same.Score<Good.Score);
    // Every subject in every light has a caption and comments without holes
    for(int Subject=0;Subject<CountSubjects;++Subject)for(int Light=0;Light<CountLights;++Light)for(int Line=0;Line<4;++Line)
    {
        FTIPhoto P;P.Id=Subject*40+Light*5+Line;P.Subject=Subject;P.Mood=Light;P.Line=Line;P.People=7;P.Score=80;P.Info=Subject==SubPerson?G.Here().People[0].Id:int(Kitchen);P.Name=G.Here().People[0].Name;
        const FString Text=PhotoCaption(P);TestFalse(TEXT("Captions are complete"),Text.IsEmpty()||Text.Contains(TEXT("{"))||Text.Contains(TEXT("  ")));
        const auto Said=Remarks(G,P);TestTrue(FString::Printf(TEXT("Somebody comments on %d in light %d"),Subject,Light),Said.Num()>=1);
        for(const auto& R:Said)TestFalse(TEXT("Comments are complete"),R.Name.IsEmpty()||R.Text.IsEmpty()||R.Text.Contains(TEXT("{")));
    }
    for(int I=0;I<60;++I)KeepPhoto(G,Good,FString::Printf(TEXT("%d.jpg"),I));
    TestEqual(TEXT("The album has an end"),S.Album.Photos.Num(),AlbumSize);TestTrue(TEXT("Posted ones stay longest"),S.Album.Photos.ContainsByPredicate([&](const auto& P){return P.Id==First;}));
    int Gained=0;for(int I=0;I<5;++I){const int Before=S.Fame;PostPhoto(G,S.Album.Photos[I].Id);Gained+=S.Fame-Before;}
    TestTrue(TEXT("Flooding the feed does not help"),Gained<=3);
    S.Album.Photos[0].File=TEXT("../x.jpg");TestFalse(TEXT("Files stay in their folder"),FSim::Valid(S));S.Album.Photos[0].File=TEXT("x.jpg");
    return TideFeature::Books(*this,G,TEXT("After the photos"));
}
#endif
