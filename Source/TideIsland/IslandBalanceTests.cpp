#include "IslandAbroad.h"
#include "IslandAlarms.h"
#include "IslandAviation.h"
#include "IslandCompany.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"
#include "IslandHomes.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS
// A president who does the obvious thing every morning, in three temperaments: holidays, ships and trade, factories.
// Writes Saved/Balance/president_<style>_<difficulty>.csv, one line per day, so the numbers can be judged against the design.
namespace
{
using namespace Tide;
enum EStyle : int {Holidays,Ships,Factories};
enum ERegime : int {Mixed,AllSold,Orders}; // business private and services public, everything private, everything the state's
struct FPresident
{
    FSim& G;int Style;FString Built;int Regime=Mixed;
    bool Others(int K)const{return Leasable(K)&&Regime!=Orders&&(Regime==AllSold||IsHome(K)||ServiceOf(K)<0&&DepartmentOf(K)<0&&Plans[K].Jobs>0&&K!=Warehouse&&K!=BankHouse&&K!=TvStation&&K!=LaunchPad);}
    int Count(int Kind)const{int N=0;for(const auto& B:G.Here().Places)N+=B.Kind==Kind;for(const auto& Z:G.Here().Zones)N+=Z.Want==Kind;return N;}
    int Idle()const{int N=0;for(const auto& R:G.Here().People)N+=R.Adult()&&!R.Work;return N;}
    int Open()const{int N=0;for(const auto& B:G.Here().Places)N+=B.Hours>0&&!B.Upgrade?Plans[B.Kind].Jobs:FMath::Max(0,B.JobSlots()-B.Jobs);return N;}
    int Beds()const{const auto& L=G.Here();int N=0;for(const auto& B:L.Places)if(IsHome(B.Kind)&&!OwnHome(L,B)){auto Copy=B;Copy.Hours=0;Copy.Online=true;N+=FMath::Max(0,Copy.Capacity()-L.Occupants(B.Id)-L.FamilyReservations(B.Id));}return N;} // the beds a newcomer can have, as on the housing page
    // What stands already and what is being built.
    int Planned(int Now,std::initializer_list<TPair<int,int>> Gives)const{for(const auto& B:G.Here().Places)if(B.Hours>0&&!B.Upgrade)for(const auto& One:Gives)if(B.Kind==One.Key)Now+=One.Value;return Now;}
    static bool Loud(int K){return Plans[K].Group==3||K==Diesel||K==Recycle||K==Sewage||K==CargoPort||K==BoxYard||K==Airport;}
    // The street plan. Nothing else is built on it, so that the town can always grow.
    static bool Planned(FIntPoint P){for(int X:{-4,0,4,9,14,19,24})if(P.X==X)return true;for(int Y:{-13,-8,-3,2,7,12})if(P.Y==Y)return true;return false;}
    bool Put(int Kind,int Reserve,int Limit=99)
    {
        auto& S=G.S;const auto& L=G.Here();const bool Gift=S.Economy.Grant.Id&&S.Economy.Grant.Building==Kind,Lets=Gift||Others(Kind);if(!Gift&&(Count(Kind)>=Limit||G.Locked(Kind)||!Lets&&S.Wallet<Plans[Kind].Cost+Reserve))return false;
        // Living on savings: only what keeps the lights on.
        if(!Lets&&S.Wallet<4500&&S.History.Num()>2&&S.History[0].OperatingNet()+S.History[1].OperatingNet()<0&&Kind!=Diesel&&Kind!=Solar&&Kind!=Wind&&Kind!=Well&&Kind!=Recycle&&Kind!=Social&&Kind!=Station&&Kind!=CargoPort)return false;
        if(Lets&&!Gift){int Lots=0;for(const auto& Z:L.Zones)Lots+=Z.Want>=0;if(Lots>4+L.People.Num()/20||Prospect(G,L,Kind,{2,3}).Days()>Patience(G,L,Kind)*1.2)return false;}
        static const FIntPoint Middle(2,2);FIntPoint Best(-99,-99);int Way=0,Least=MAX_int32;
        auto Try=[&](FIntPoint P,int Turn)
        {
            if(!FMap::Inside(P))return;
            if(Kind!=Airport&&Plans[Kind].Site!=OnWater){FCells Lot;CellsOf(Kind,P,Turn,Lot);for(const auto& C:Lot)if(Planned(C)&&Coast(L.Id,Pt(C))>.7)return;}
            int Score=Range(P,Middle)*2;for(const auto& B:L.Places)if(const int Far=Range(B.Cell,P);Far<5&&!IsRoad(B.Kind))Score+=(Loud(Kind)&&IsHome(B.Kind))||(Loud(B.Kind)&&(IsHome(Kind)||Plans[Kind].Group==4))?(5-Far)*8:0;
            if(Score>=Least)return;
            for(const auto& Z:L.Zones)if(Z.Cell==P)return;const auto Q=G.Quote(Kind,P,Lets,Turn);if(!Q.Valid()||!Lets&&S.Wallet<Q.Price+Reserve||(Q.Link<1&&Plans[Kind].Site!=OnWater&&Kind!=SeaWall))return;
            Least=Score;Best=P;Way=Turn;
        };
        if(Plans[Kind].Site==OnWater)for(int X=-20;X<=28;++X)for(int Y=-24;Y<=24;++Y)Try({X,Y},0);
        else for(const auto& B:L.Places)if(IsRoad(B.Kind))for(int T=0;T<4;++T)Try(B.Cell+QuarterTurn({1,0},T),T);
        if(Best.X==-99)return Street(Kind,Reserve);
        if(!(Lets&&!Gift?G.LetLot(Kind,Best,(Best.X*3+Best.Y*7)&3,Way):G.Build(Kind,Best,(Best.X*3+Best.Y*7)&3,Way)))return false;
        Built+=FString(Plans[Kind].Label)+TEXT(" ");return true;
    }
    bool Street(int Kind,int Reserve)
    {
        // The next few cells of the street plan that touch a road, near the middle first, near the sea for whatever needs it.
        const auto& L=G.Here();if(G.S.Wallet<Plans[Road].Cost*5+Reserve)return false;
        const bool Shore=Plans[Kind].Site!=OnLand||Kind==Beach||Kind==Fishery||Kind==Station;FIntPoint From(-99,-99),Dir(0,0);double Best=1.e9;
        for(const auto& B:L.Places)if(IsRoad(B.Kind))for(const FIntPoint& D:Cardinal)
        {
            const FIntPoint Q=B.Cell+D;if(!Planned(Q)||L.At(Q)||!G.Quote(Road,Q).Issue.IsEmpty())continue;
            const double Score=Range(Q,{2,2})+(Shore?FMath::Clamp(Coast(L.Id,Pt(Q)),0.,9.)*2.:0.);if(Score<Best){Best=Score;From=B.Cell;Dir=D;}
        }
        if(From.X==-99){Built+=FString(TEXT("no road for "))+Plans[Kind].Label+TEXT(" ");return false;}
        int Done=0;for(int I=1;I<=5;++I){const FIntPoint Q=From+Dir*I;if(!Planned(Q)||!G.Build(Road,Q,0,0))break;++Done;}
        Built+=FString::Printf(TEXT("路%d "),Done);return Done>0;
    }
    // Share of the places of one kind that stand still because something is missing or there is no room.
    double Stuck(int Kind)const
    {
        int N=0,Bad=0;for(const auto& B:G.Here().Places)if(B.Kind==Kind&&B.Ready()){++N;Bad+=B.Status.Contains(TEXT("缺"))||B.Status.Contains(TEXT("满"));}
        return N?double(Bad)/N:0.;
    }
    // How many dollars to keep and how many to turn into our own money.
    void Purses()
    {
        auto& Q=G.S.Treasury;const int Out=G.S.History.Num()?G.S.History[0].DollarsOut:60,Need=FMath::Max(300,Out*8);
        SetSurrender(G,Q.Reserves<Need/2?30:Q.Reserves<Need?50:80);
        if(Q.Reserves>Need*2&&G.S.Wallet<3000)SwapDollars(G,FMath::Min(Q.Reserves-Need*2,400));
    }
    // Buy it, or if only money is missing, stop spending until it is there.
    bool Saving=false;
    bool Want(int Kind,int Reserve,int Limit=99)
    {
        if(Saving||Count(Kind)>=Limit||G.Locked(Kind))return false;if(Others(Kind))return Put(Kind,Reserve,Limit);
        const auto Bill=CostOf(G,Kind,Plans[Kind].Cost);
        if(G.S.Wallet<Bill.Yuan+Reserve||G.S.Treasury.Reserves<Bill.Dollars+30){Saving=true;return false;}
        return Put(Kind,Reserve,Limit);
    }
    // A works and the fields that feed it. Whichever of the two is behind comes next.
    struct FChain {int Main=0,Raw=-1;double Each=0;double Heads=50;};
    bool Chain(const TArray<FChain>& List,int Reserve)
    {
        const int People=G.Here().People.Num();const FChain* Pick=nullptr;double Least=1.e9;
        for(const auto& One:List)
        {
            if(G.Locked(One.Main)||Stuck(One.Main)>.5&&One.Raw<0)continue;
            const double Full=Count(One.Main)/FMath::Max(.05,.4+People/One.Heads);if(Full<Least){Least=Full;Pick=&One;}
        }
        if(!Pick)return false;
        if(Pick->Raw>=0&&Count(Pick->Raw)<Pick->Each*(Count(Pick->Main)+1)-.5)return Put(Pick->Raw,Reserve);
        return Want(Pick->Main,Reserve);
    }
    void Round()
    {
        auto& S=G.S;auto& L=G.Here();Saving=false;
        if(S.Event>=0&&S.Affairs.Answered<0)for(int I=0;I<3;++I)if(Decide(G,(I+S.Day)%3))break;
        while(S.Chapter<StoryCount&&G.Objective()>=100)if(!G.ChapterReward())break;
        L.Zones.RemoveAll([&](const auto& Z){return Z.Want>=0&&Z.Days>Patience(G,L,Z.Want)*1.4;});
        for(int I=S.Economy.Offers.Num()-1;I>=0;--I)if(const auto O=S.Economy.Offers[I];!S.Economy.Grant.Id&&O.Kind!=OfferBuyout)Answer(G,O.Id,O.Kind==OfferRescue?S.Wallet>O.Money*4:O.Kind==OfferLoan?Prospect(G,L,O.Building,{2,3}).Days()<Patience(G,L):true);
        if(S.Economy.Grant.Id&&!Put(S.Economy.Grant.Building,0))S.Economy.Grant=FTIOffer();
        SetInterest(G,FMath::RoundToInt32(4.+Inflation(G)*100.));
        {
            // Taxes follow the balance, and there is always some land on offer along the streets.
            double Net=0;const int N=FMath::Min(5,S.History.Num());for(int I=0;I<N;++I)Net+=S.History[I].OperatingNet()/double(N);const int Step=S.Wallet+Net*12<800?2:S.Wallet>6000&&Net>250?-2:0;
            if(N&&S.Day%2==0&&Step){SetTax(G,TaxIncome,FMath::Clamp(TaxOf(G,TaxIncome)+Step,8,22));SetTax(G,TaxTrade,FMath::Clamp(TaxOf(G,TaxTrade)+Step,12,28));SetTax(G,TaxHouse,FMath::Clamp(TaxOf(G,TaxHouse)+Step/2,6,14));}
            int Open=0;for(const auto& Z:L.Zones)Open+=Z.Want<0;TArray<FIntPoint> Edge;for(const auto& B:L.Places)if(IsRoad(B.Kind))for(const auto& D:Cardinal){const auto Q=B.Cell+D;if(!L.At(Q)&&!Planned(Q)&&!L.Zone(Q))Edge.AddUnique(Q);}
            for(int I=0;I<Edge.Num()&&Open<8;++I){const auto Q=Edge[(I*7+S.Day*3)%Edge.Num()];if(G.Paint(Q,Coast(L.Id,Pt(Q))<4.?int(Resort):Open%2?int(District):int(Residential),0))++Open;}
        }
        const int People=L.People.Num(),Safe=S.Difficulty==2?120:180;Purses();
        for(int Item=0;Item<CountItems;++Item)if(Exports(Item))
        {
            int Keep=Item==Fish||Item==Coconuts?People/10+4:0;
            if(Item==Coconuts)Keep+=Count(OilMill)*16;if(Item==Fish&&Count(FishCannery))Keep+=Count(FishCannery)*32;SetKeep(G,Item,Keep);
        }
        // The world outside: a middling toll, routes from friends, whatever the ambassadors bring that we can say yes to.
        SetShipFee(G,2);if(Count(ControlTower))SetAirFee(G,2);if(!S.Transit.Naming)SetNaming(G,true);
        if(Style==Ships&&RightsLeft(G)>40&&S.Transit.Stock>62)SellRights(G,40);
        for(int C:{Donglan,Norland,Balon,Jinsha,Moru})if(HasAirport(G)&&RouteIssue(G,C,0).IsEmpty()&&!S.Aviation.Routes.ContainsByPredicate([&](const auto& R){return R.Country==C;}))OpenRoute(G,C,FMath::Min(AirportLevel(G)-1,1));
        for(int I=0;I<S.Aviation.Routes.Num();++I){const auto& R=S.Aviation.Routes[I];const int Fill=RouteFill(G,R);if(Fill>=95&&R.Weekly<14)ChangeRoute(G,I,R.Weekly+1,R.Fee);else if(Fill<RouteNeeds(R)&&R.Weekly>1)ChangeRoute(G,I,R.Weekly-1,R.Fee);}
        if(S.Abroad.Visit){const int M=S.Abroad.VisitKind;AnswerEnvoy(G,M!=MatterDepot&&M!=MatterRubbish&&MatterIssue(G,M).IsEmpty());}
        if(S.Abroad.Council)SpeakAtCouncil(G,0);
        while(S.Trade.Offers.Num()&&S.Trade.Deals.Num()<2)if(!TakeDeal(G,0))break;
        if(S.Alarms.Fever&&!S.Alarms.Sprayed)Spray(G);
        SetWage(G,FMath::RoundToInt32(WageAsked(G)*S.Treasury.Prices*(S.Wallet>3000?.001:.0009)));if(Count(FireHouse)<People/120)Put(FireHouse,Safe);
        for(int Law:{LawLunch,LawPlastic,LawCare,LawReserve,LawSunny})if(S.Wallet>Safe*3&&!LawOn(G,Law)&&LawIssue(G,Law).IsEmpty()&&(Law!=LawReserve||Style==Holidays))SetLaw(G,Law,true);
        for(int I=0;I<S.Politics.Offers.Num();++I)if(!(S.Politics.Chosen&1<<I)&&FMath::CountBits(uint32(S.Politics.Chosen))<MostPromises&&S.Politics.Offers[I].Kind==DemandBuild)Promise(G,I,true);
        int Aim=S.Chapter==2?Station:S.Chapter==3?(Count(School)?Count(Clinic)?Police:Clinic:School):S.Chapter==4?(Count(CargoPort)?Beacon:CargoPort):S.Chapter==5?Airport:-1;
        if(Aim>=0&&Count(Aim))Aim=-1;
        if(Aim<0)for(const auto& D:S.Politics.Demands)if(D.Kind==DemandBuild&&!DemandDone(G,D)&&!G.Locked(D.Target)&&Plans[D.Target].Cost<S.Wallet){if(Count(D.Target)<D.Many){Put(D.Target,Safe);break;}}
        for(const auto& D:S.Politics.Demands)if(D.Kind==DemandTax&&!DemandDone(G,D)&&D.Promised)SetTax(G,D.Target,D.Many);
        for(int Pass=0;Pass<6;++Pass)
        {
            const int Work=Open()-Idle(),Free=Beds();
            if(L.Demand+6+People/12>Planned(L.Power,{{Diesel,160},{Solar,10},{Wind,24}})&&(Put(Diesel,20)||Put(Solar,20)||Put(Wind,20)))continue;
            if(L.Used+8+People/10>Planned(L.Capacity,{{Well,24},{Desal,120}})&&(People>120&&Put(Desal,Safe)||Put(Well,20)))continue;
            if(L.Waste>24&&Planned(0,{{Sewage,1},{Recycle,1}})==0&&(People>160&&Put(Sewage,Safe)||Put(Recycle,20)))continue;
            // Full stores mean that too little leaves the country: a port first, then a roof for what is left
            if(S.Trade.Load>85&&Planned(0,{{CargoPort,1},{Station,1}})==0&&(!G.Locked(CargoPort)&&Want(CargoPort,Safe,3)||Count(Station)<3&&Put(Station,Safe)))continue;
            if(L.StockTotal()>Planned(L.StockCap(),{{Warehouse,StoreRoom}})*.85&&Count(Warehouse)<3+People/40&&Put(Warehouse,20))continue;
            // Somewhere to live comes first when hands are missing, something to do when they are not.
            if(Free<2+People/16&&Work>0&&(S.Wallet>3500&&Put(HighRise,Safe+400)||S.Wallet>900&&Put(Apt,Safe)||Put(S.Wallet<600?Social:Home,40)))continue;
            if(Work>People/12+1&&Free<=0){Want(Social,40);if(!Saving)continue;break;}
            if(S.Market.Last.Num()&&S.Market.Last[0].NoSeat>8&&Planned(0,{{Station,1},{Airport,1}})==0&&Count(Station)<1+People/150&&Want(Station,Safe))continue;
            if(Aim>=0&&!Count(Aim)&&(Work>-People/8||S.Wallet>Plans[Aim].Cost/2)&&Want(Aim,40))continue;
            if(People>32)
            {
                bool Did=false;
                for(int Service:{ServHealth,ServSchool,ServSafety,ServRoads,ServNet})if(!Did&&!Saving&&Covered(G,Service)<.8)if(const int Kind=ServiceKind(G,Service);Kind>=0&&Kind!=Road&&Kind!=Lamp&&Planned(0,{{Kind,1}})==0)Did=Want(Kind,Safe);
                if(Did)continue;
            }
            if(People>40&&Count(Park)+Count(Court)<People/30&&Put(Count(Park)>Count(Court)?Court:Park,Safe))continue;
            if(Work<2+Free/2)
            {
                static const TArray<FChain> Base={{Fishery,-1,0,45},{Farm,-1,0,90},{Bazaar,-1,0,110},{CoconutGrove,-1,0,14}};
                static const TArray<FChain> Lists[3]={
                    {{OilMill,CoconutGrove,2,90},{Beach,-1,0,120},{Inn,-1,0,22},{Kitchen,-1,0,45},{JuiceBar,-1,0,55},{Cafe,-1,0,60},{GiftShop,-1,0,55},{SurfShop,-1,0,120},{DiveShop,-1,0,120},{Barbecue,-1,0,70},{Hotel,-1,0,90},{Overwater,-1,0,30},{Museum,-1,0,200},{Cinema,-1,0,160},{Casino,-1,0,400},{Mall,-1,0,300}},
                    {{OilMill,CoconutGrove,2,24},{SugarMill,CaneField,2,28},{VanillaFarm,-1,0,22},{Offices,-1,0,60},{Inn,-1,0,60},{Kitchen,-1,0,90},{PearlFarm,-1,0,40},{Bottler,-1,0,90},{Shipyard,-1,0,500},{Mall,-1,0,300}},
                    {{OilMill,CoconutGrove,2,24},{SugarMill,CaneField,2,26},{FishCannery,Fishery,6,90},{Bottler,-1,0,60},{Loom,-1,0,60},{Workshop,-1,0,60},{CementWorks,-1,0,140},{Offices,-1,0,90},{DataCentre,-1,0,300},{Mall,-1,0,300}}};
                double Low=1.e9;for(const auto& One:Base)Low=FMath::Min(Low,Count(One.Main)/(.4+People/One.Heads));
                if(Low<1.&&Chain(Base,40))continue;
                if(Chain(Lists[Style],60))continue;
            }
            if(!Saving&&Free<2&&(S.Chapter<1||Work>-People/10)&&Put(Home,60))continue;
            if(!Saving&&S.Wallet>Safe*5&&Put(Garden,Safe,People/16))continue;
            break;
        }
    }
};
void Rule(FAutomationTestBase& Test,int Style,int Difficulty,int Days,int Regime=Mixed)
{
    if(const FString Short=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_DAYS"));!Short.IsEmpty())Days=FCString::Atoi(*Short); // a quick look while numbers are being tuned
    FSim G;const FString Seed=FPlatformMisc::GetEnvironmentVariable(TEXT("TIDE_SEED"));G.StartGame(Difficulty,Seed.IsEmpty()?487:FCString::Atoi(*Seed),0);FPresident P{G,Style};P.Regime=Regime;if(Regime==Orders){SetEntry(G,EntryNone);SetOnePay(G,true);SetCap(G,1);TakeOver(G,100);}if(Regime==AllSold)SetTax(G,TaxIncome,4);/* who no longer pays for schools can do with less */const double Start=FPlatformTime::Seconds();
    FString Csv=TEXT("day,people,idle,open,beds,learned,sick,visitors,noseat,wallet,dollars,net,netd,taxes,rent,shops,tourism,export,swap,wages,upkeep,goods,build,power,use,water,used,waste,store,cap,mood,fed,course,fair,prices,thrive,rank,goal,support,transit,stock,reef,crime,met,broken,services,built\n");
    int Broke=0;FString Mkt=TEXT("day,people,jobless,firms,red,opened,failed,wage,rents,taken,prices,rate,course,trust,deposits,loans,capital,output,wallet,dollars,offers,lots,support,mood,secs\n");
    for(int Day=1;Day<=Days&&!Broke;++Day)
    {
        if(Difficulty==1&&Regime==Mixed)for(int Mark:{8,28,55,84,112})if(Day==Mark)G.Save(FString::Printf(TEXT("TideReview_p%d_%d"),Style,Mark)); // towns to take pictures of
        P.Built.Reset();
        P.Round();G.Progress(5*60);P.Round();G.Progress(4*60);P.Round();while(G.S.Day==Day&&!G.S.Insolvent&&!G.S.Politics.Lost)G.Progress(60);
        const auto& S=G.S;const auto& L=G.Here();const auto& Books=S.History[0];const int* F=Books.Flow.GetData();
        {int Red=0,Lots=0;for(const auto& One:S.Economy.Firms)Red+=One.Red>2;for(const auto& Z:L.Zones)Lots+=Z.Want>=0;const auto& E=S.Economy;
        for(int V:{Day,L.People.Num(),FMath::RoundToInt32(Jobless(G)*100),E.Firms.Num(),Red,E.Opened,E.Failed,E.Wage,L.Rents,FMath::RoundToInt32(HomesTaken(L)*100),S.Treasury.Prices,S.Treasury.Rate,S.Treasury.Course,E.Trust,Deposits(G),Lent(G),E.Capital,E.Output,S.Wallet,S.Treasury.Reserves,E.Offers.Num(),Lots,S.Politics.Support,L.Happy(),int((FPlatformTime::Seconds()-Start)*10)})Mkt+=FString::Printf(TEXT("%d,"),V);Mkt+=TEXT("\n");if(Day%7==0)FFileHelper::SaveStringToFile(Mkt,*(FPaths::ProjectSavedDir()/TEXT("Balance")/FString::Printf(TEXT("market_%d_%d.csv"),Style+Regime*10,Difficulty)),FFileHelper::EEncodingOptions::ForceUTF8);}
        int Learned=0,Sick=0;for(const auto& R:L.People){Learned+=R.Learning>0;Sick+=R.Sick>0;}
        FString Levels;for(int I=0;I<CountServices;++I)Levels+=FString::Printf(TEXT("%d"),LevelOf(G,I));
        const auto& Trade=S.Market.Last[0];
        for(int V:{Day,L.People.Num(),P.Idle(),P.Open(),P.Beds(),Learned,Sick,Trade.Arrived+Trade.Stayed,Trade.NoSeat,S.Wallet*10,S.Treasury.Reserves*10,Books.Net()*10,(Books.DollarsIn-Books.DollarsOut)*10,F[Taxes]*10,F[Lease]*10,F[Tide::Sales]*10,F[Guests]*10,F[Export]*10,F[Swapped]*10,F[Payroll]*10,F[Upkeep]*10,F[Costs]*10,F[Construction]*10,L.Power,L.Demand,L.Capacity,L.Used,L.Waste,L.StockTotal(),L.StockCap(),L.Happy(),S.Trade.Fed,S.Treasury.Course,S.Treasury.Fair,S.Treasury.Prices,S.Nation.Thrive,S.Company.Rank,S.Chapter+1,S.Politics.Support,S.Transit.Earned*10,S.Transit.Stock,S.Sea.Reef,S.Alarms.Crime,S.Politics.Met,S.Politics.Broken})Csv+=FString::FromInt(V)+TEXT(",");
        Csv+=Levels+TEXT(",")+P.Built+TEXT("\n");
        if(S.Insolvent||S.Politics.Lost)Broke=Day;
    }
    {
        const auto& L=G.Here();TMap<FString,int> Said;for(const auto& B:L.Places)if(!B.Status.IsEmpty()&&B.Ready())++Said.FindOrAdd(FString(Plans[B.Kind].Label)+TEXT(": ")+B.Status);
        static const TCHAR* Heads[]={TEXT("wealth"),TEXT("health"),TEXT("learning"),TEXT("safety"),TEXT("nature"),TEXT("joy")};Csv+=TEXT("\n");for(int I=0;I<6;++I)Csv+=FString::Printf(TEXT("%s %d  "),Heads[I],G.S.Nation.Marks[I]);
        Csv+=FString::Printf(TEXT("\nterms %d, last vote %d, routes %d, landed %d, crimes %d caught %d, burnt %d, deals kept %d, wet %d, trust %d, bonds"),G.S.Politics.Terms,G.S.Politics.Vote,G.S.Aviation.Routes.Num(),G.S.Aviation.Landed,G.S.Alarms.Crimes,G.S.Alarms.Caught,G.S.Alarms.Burnt,G.S.Trade.Kept,G.S.Sea.WetPlaces,G.S.Abroad.Trust);for(int V:G.S.Abroad.Bond)Csv+=FString::Printf(TEXT(" %d"),V);Csv+=TEXT("\n");
        for(int I=0;I<CountFactions;++I){TArray<FFaithPart> Parts;FaithGoal(G,I,&Parts);Csv+=FString::Printf(TEXT("%s %d:"),FactionNames[I],FaithOf(G,I));for(const auto& Part:Parts)Csv+=FString::Printf(TEXT(" %s%+d"),Part.Label,Part.Value);Csv+=TEXT("\n");}
        TMap<FString,int> Moods;for(const auto& R:L.People){TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);for(const auto& Part:Parts)Moods.FindOrAdd(Part.Label)+=Part.Value;}
        Csv+=TEXT("\n");for(const auto& One:Moods)if(FMath::Abs(One.Value)>L.People.Num()/3)Csv+=FString::Printf(TEXT("%s %+.1f  "),*One.Key,double(One.Value)/L.People.Num());
        Csv+=FString::Printf(TEXT("\nstore %d of %d, quay %d of %d\n"),L.StockTotal(),L.StockCap(),G.S.Trade.Handled,QuayRoom(G));
        for(int I=0;I<CountItems;++I)if(Storable(I)&&(L.Stocks[I]||G.S.Trade.Gone[I]))Csv+=FString::Printf(TEXT("%s: %d in store, %d left yesterday, price %d%%\n"),Goods[I].Label,L.Stocks[I],G.S.Trade.Gone[I],G.S.Trade.Market[I]);
        for(const auto& One:Said)Csv+=FString::Printf(TEXT("%s  x%d\n"),*One.Key,One.Value);
        TMap<int,FIntPoint> Work;for(const auto& B:L.Places)if(Plans[B.Kind].Jobs){auto& W=Work.FindOrAdd(B.Kind);W.X+=B.Jobs;W.Y+=B.JobSlots();}for(const auto& W:Work)Csv+=FString::Printf(TEXT("%s %d/%d  "),Plans[W.Key].Label,W.Value.X,W.Value.Y);
    }
    Csv+=FString::Printf(TEXT("\nseconds,%.2f\nbroke,%d\n"),FPlatformTime::Seconds()-Start,Broke);
    Mkt+=TEXT("BOOKS a day: ");for(int I=0;I<CountLedger;++I){double Sum=0;const int N=FMath::Min(14,G.S.History.Num());for(int D=0;D<N;++D)Sum+=G.S.History[D].Flow[I];if(FMath::Abs(Sum)>N*3)Mkt+=FString::Printf(TEXT("%s %+.0f, "),Accounts[I],Sum/FMath::Max(1,N));}Mkt+=TEXT("\n");
    for(const auto& Line:G.S.Chronicle)if(Line.Contains(TEXT("倒闭"))||Line.Contains(TEXT("银行")))Mkt+=Line+TEXT("\n");
    {TMap<int,FVector> Kinds;const auto& L=G.Here();for(const auto& One:G.S.Economy.Firms)if(const auto* B=L.ById(One.Place)){auto& K=Kinds.FindOrAdd(B->Kind);K.X+=1;K.Y+=FirmProfit(One);K.Z+=B->Jobs;}for(const auto& K:Kinds)Mkt+=FString::Printf(TEXT("%s x%.0f profit %.1f jobs %.0f\n"),Plans[K.Key].Label,K.Value.X,K.Value.Y/K.Value.X,K.Value.Z);}
    FFileHelper::SaveStringToFile(Mkt,*(FPaths::ProjectSavedDir()/TEXT("Balance")/FString::Printf(TEXT("market_%d_%d.csv"),Style+Regime*10,Difficulty)),FFileHelper::EEncodingOptions::ForceUTF8);
    FFileHelper::SaveStringToFile(Csv,*(FPaths::ProjectSavedDir()/TEXT("Balance")/FString::Printf(TEXT("president_%d_%d.csv"),Style+Regime*10,Difficulty)),FFileHelper::EEncodingOptions::ForceUTF8);
    UE_LOG(LogTemp,Display,TEXT("RULE seed %d style %d regime %d: day %d, people %d, treasury %d, dollars %d, state %.0f%%, jobless %.0f%%, prices %.0f%%, support %d, trust %d, terms %d, failed %d, rank %d, goal %d"),G.S.Seed,Style,Regime,G.S.Day,G.S.Population(),G.S.Wallet*10,G.S.Treasury.Reserves*10,StateShare(G)*100,Jobless(G)*100,G.S.Treasury.Prices*.1,G.S.Politics.Support,G.S.Economy.Trust,G.S.Politics.Terms,G.S.Economy.Failed,G.S.Company.Rank,G.S.Chapter+1);
    if(Regime==Mixed)Test.TestEqual(TEXT("A sensible president stays in office"),Broke,0);else Test.TestTrue(FString::Printf(TEXT("There is a first term in it, %d"),Broke),!Broke||Broke>=56);Test.TestTrue(TEXT("The state can be saved at the end"),FSim::Valid(G.S));
    Test.AddInfo(FString::Printf(TEXT("style %d: %d people, %d in the treasury, rank %d, goal %d, %.1f s"),Style,G.S.Population(),G.S.Wallet*10,G.S.Company.Rank,G.S.Chapter+1,FPlatformTime::Seconds()-Start));
}
constexpr EAutomationTestFlags PresidentFlags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePresidentHolidays,"TideIsland.Balance.PresidentHolidays",PresidentFlags)
bool FTidePresidentHolidays::RunTest(const FString&){Rule(*this,Holidays,1,112);return true;}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePresidentShips,"TideIsland.Balance.PresidentShips",PresidentFlags)
bool FTidePresidentShips::RunTest(const FString&){Rule(*this,Ships,1,112);return true;}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePresidentFactories,"TideIsland.Balance.PresidentFactories",PresidentFlags)
bool FTidePresidentFactories::RunTest(const FString&){Rule(*this,Factories,1,112);return true;}
// The two ends of the scale. Neither has to be wise, both have to be possible.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePresidentMarket,"TideIsland.Balance.PresidentMarket",PresidentFlags)
bool FTidePresidentMarket::RunTest(const FString&){Rule(*this,Ships,1,112,AllSold);return true;}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTidePresidentOrders,"TideIsland.Balance.PresidentOrders",PresidentFlags)
bool FTidePresidentOrders::RunTest(const FString&){Rule(*this,Ships,1,112,Orders);return true;}
#endif
