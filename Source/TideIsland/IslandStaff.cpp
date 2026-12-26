#include "IslandStaff.h"
#include "HarborStaff.h"
#include "IslandModules.h"
#include "IslandServices.h"
#include "IslandShops.h"
#include "IslandTreasury.h"
#include "IslandSim.h"

namespace Tide
{
const TCHAR* RestNames[CountRest]={TEXT("不休"),TEXT("单休"),TEXT("双休")};
bool OnLeave(const FTIPerson& R,int Day){return R.Sick>0||R.AwayFor!=LeaveNone&&Day>=R.AwayFrom&&Day<=R.AwayTo;}
bool AtWork(const FTIPerson& R){return R.Work!=0&&!R.Resting;}
int StarsOf(const FTIPerson& R){return FMath::Clamp((R.Skill+1)/2,1,5);}
// Skilled work pays more, and a place with a generous budget pays better than one that has to save.
int PayOf(const FTILand& L,const FTIPerson& R)
{
    const auto* Job=R.Work?L.ById(R.Work):nullptr;const int Need=Job?Plans[Job->Kind].Learn:0;
    const double Grade=Need&&R.Learning>=Need?(Need==2?2.2:1.5):1.,Base=Job&&Job->Private()&&Job->Pay>0?Job->Pay*.1:L.Salary,Purse=!Job||Job->Private()?1.:Job->Budget==0?.85:Job->Budget==2?1.25:1.;
    return FMath::RoundToInt32((Base+R.Skill*.5)*Grade*Purse*L.PayLaw*.01)+R.Raise;
}
int TrainingFee(const FSim& G){return FMath::RoundToInt(120*FMath::Clamp(1.-G.Bonus(EBonus::TrainingCut),.2,1.));}
int TrainingDays(const FTILand& L){return L.Built(School)?1:2;}

int MoodGoal(const FSim& G,const FTILand& L,const FTIPerson& R,TArray<FMoodPart>* Parts)
{
    int Goal=69;
    auto Add=[&](int Value,const TCHAR* Label,int Why=WhyNothing){if(!Value)return;Goal+=Value;if(Parts)Parts->Add({Value,Label,Why});};
    const auto* H=L.ById(R.Home);const bool Homeless=!H||!H->Ready();
    const int V=H?L.Value(H->Cell):65;
    if(Homeless)Add(-25+(V-110)/6,Reason::Homeless,WhyHome);
    else Add((V-110)/6,V<110?Reason::PoorHome:Reason::GoodHome,WhyHome);
    Add((L.Clean-75)/5,L.Clean<75?Reason::Dirty:Reason::Tidy,WhyHome);
    // What the country provides. A handful of people forgive a lot, a town does not.
    const double Town=FMath::Clamp((G.S.Population()-20)/60.,0.,1.);
    auto Served=[&](int Service){return Covered(G,Service)*FMath::Clamp(G.S.Services.Quality.IsValidIndex(Service)?G.S.Services.Quality[Service]*.01:1.,.4,1.3);};
    const double Care=Served(ServHealth),Calm=Served(ServSafety);
    Add(Care>=1.?3:-FMath::RoundToInt32(9.*(1.-Care)*Town),Care>=1.?Reason::Services:Reason::NoDoctor);
    if(R.Age<18||R.Parent)Add(-FMath::RoundToInt32(7.*(1.-FMath::Min(1.,Served(ServSchool)))*Town),Reason::NoSchool);
    Add(-FMath::RoundToInt32(8.*(1.-FMath::Min(1.,Calm))*FMath::Clamp((G.S.Population()-45)/80.,0.,1.)),Reason::Unsafe);
    {const double Fun=(L.Total(Park)*18+L.Total(Court)*16+L.Total(Fountain)*10+L.Total(Beach)*14+L.Total(Cinema)*26+L.Total(Stadium)*120+L.Total(Assembly)*24+L.Total(NationalMuseum)*20+L.Total(Garden)*3)/FMath::Max(20.,double(L.People.Num()));Add(FMath::RoundToInt32(FMath::Clamp((Fun-.7)*9.,-7.,6.)),Fun<.7?Reason::Bored:Reason::Fun);}
    // What is left of a day's pay after taxes and prices.
    if(R.Work||R.Adult()){const double Real=RealWage(G,L);Add(FMath::RoundToInt32(FMath::Clamp((Real-1.)*26.,-14.,8.)),Real<1.?Reason::Dear:Reason::GoodPay,WhyPay);}
    Add(FMath::Min(4,R.Affinity/15),Reason::Fond);
    Add(int(G.Bonus(EBonus::MoodGoal,-1,L.Id)),Reason::News);
    if(L.Thirst>0)Add(-FMath::Min(22,L.Thirst*2),Reason::NoWater,WhyUtilities);
    if(L.Demand>L.Power)Add(-6,Reason::NoPower,WhyUtilities);
    if(R.Hunger<38)Add(-25,Reason::NoFood,WhyFood);
    if(R.Balance<18)Add(-14,Reason::Broke,WhyPay);
    if(L.LandTax>10)Add(-(L.LandTax-10)*2,Reason::HighRent,WhyPay);
    if(R.Partner)Add(3,Reason::Couple);
    if(R.Trait==4&&L.Housing()<=L.People.Num())Add(-4,Reason::NoHouse,WhyHome);
    if(R.Adult()&&!R.Work)Add(L.Jobs()<L.People.Num()/3?-8:-2,Reason::Jobless,WhyPay);
    if(const auto* Job=R.Work?L.ById(R.Work):nullptr)
    {
        const bool Own=Job->Owner==R.Id;
        if(R.Travel>40)Add(-10,Reason::FarWork,WhyFar);
        if(!Own)
        {
            Add(Job->Budget==0?-5:Job->Budget==2?4:0,Job->Budget==0?Reason::LowPay:Reason::GoodPay,WhyPay);
            Add(FMath::Min(12,R.Raise*6/5),Reason::Raised,WhyPay);
            if(const auto* Shop=Sells(Job->Kind)&&!Lodging(Job->Kind)?ShopOf(G.S,*Job):nullptr;Shop&&Shop->Shift==ShiftAll&&TalentOf(R)!=TalentNight)Add(-6,Reason::AllDay,WhyTired);
            if(L.RestDays==RestTwo)Add(5,Reason::TwoOff,WhyTired);
            if(L.RestDays==RestNever&&G.S.Day>7)Add(-3,Reason::NoOff,WhyTired);
            if(R.Streak>10)Add(-FMath::Min(4,(R.Streak-6)/4),TEXT("缺少轮休"),WhyTired);
        }
    }
    return Goal;
}
int WhyUnhappy(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);
    int Sum[CountWhy]={};for(const auto& Part:Parts)if(Part.Value<0)Sum[Part.Why]+=Part.Value;
    int Worst=WhyNothing;for(int I=0;I<WhyNothing;++I)if(Sum[I]<Sum[Worst])Worst=I;
    return Worst;
}
static bool WeeklyRest(int Policy,int Slot,int Day)
{
    const int Weekday=(Day-1)%7; // Monday to Thursday, the weekend is what the shops live on
    return Day>7&&Policy!=RestNever&&(Weekday==Slot%4||(Policy==RestTwo&&Weekday==(Slot+2)%4));
}
void RosterRest(FSim& G,FTILand& L)
{
    TMap<int,TArray<FTIPerson*>> Crews;
    for(auto& R:L.People){R.Resting=false;if(R.Work)Crews.FindOrAdd(R.Work).Add(&R);}
    for(auto& Crew:Crews)
    {
        auto* Place=L.ById(Crew.Key);if(!Place)continue;
        auto& Team=Crew.Value;Team.Sort([](const FTIPerson& A,const FTIPerson& B){return A.Id<B.Id;});
        int Off=0;
        for(auto* R:Team)if(OnLeave(*R,G.S.Day)){R->Resting=true;++Off;}
        // Nobody rests on the same day as a colleague unless there are enough others, and the last pair of hands stays.
        for(int I=0;I<Team.Num();++I)if(!Team[I]->Resting&&Place->Owner!=Team[I]->Id&&WeeklyRest(L.RestDays,Place->Id+I,G.S.Day)&&Off<Team.Num()-1){Team[I]->Resting=true;++Off;}
        Place->Jobs=FMath::Max(0,Place->Jobs-Off);
    }
}

// Decisions
static FTIPerson* HiredHand(FSim& G,int Id)
{
    auto* R=G.Here().Person(Id);
    if(!R){G.Fail(TEXT("不在当前岛屿"));return nullptr;}
    if(!R->Adult()){G.Fail(R->Age<18?TEXT("未成年"):TEXT("已退休"));return nullptr;}
    return R;
}
static void PutAtEase(FTIPerson& R){R.Notice=0;R.Unhappy=0;}
bool GiveRaise(FSim& G,int Id,int By)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    const int Now=FMath::Clamp(R->Raise+By,0,RaiseTop),Was=R->Raise;
    if(Now==Was)return G.Fail(By>0?TEXT("已达上限"):TEXT("已是基本工资"));
    R->Raise=Now;auto& L=G.Here();const auto* Job=L.ById(R->Work);
    if(Job&&Job->Owner!=R->Id)R->Wage=PayOf(L,*R);
    R->Mood=FMath::Clamp(R->Mood+(Now>Was?(Now-Was)*2:(Now-Was)*3),1,100);
    if(R->Notice&&Now-Was>=6){PutAtEase(*R);R->Mood=FMath::Max(R->Mood,54);G.Emit(EHappen::Stayed,0,Now,R->Id,Cell(R->Position),L.Id);}
    G.Report(FString::Printf(TEXT("%s  日薪 %s"),*R->Name,*Yuan(PayOf(L,*R))));++G.Revision;return true;
}
bool GiveDayOff(FSim& G,int Id)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    if(!R->Work)return G.Fail(TEXT("当前待业"));
    if(R->AwayFor&&G.S.Day<=R->AwayTo)return G.Fail(R->AwayFor==LeaveTraining?TEXT("培训中"):TEXT("已安排休假"));
    R->AwayFor=LeaveDayOff;R->AwayFrom=R->AwayTo=G.S.Day+1;R->Mood=FMath::Min(100,R->Mood+4);
    int Others=0;for(const auto& P:G.Here().People)Others+=P.Work==R->Work&&P.Id!=R->Id;
    const auto* Job=G.Here().ById(R->Work);
    G.Report(R->Name+TEXT("明天休息")+(Others||!Job?FString():TEXT("，")+FString(Plans[Job->Kind].Label)+TEXT("缺人")));++G.Revision;return true;
}
bool SendToTraining(FSim& G,int Id)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    if(R->Skill>=10)return G.Fail(TEXT("已满级"));
    if(R->AwayFor&&G.S.Day<=R->AwayTo)return G.Fail(TEXT("不在岛上"));
    if(!G.CanPay(TrainingFee(G)))return false;
    const int Days=TrainingDays(G.Here());
    G.Change(Payroll,-TrainingFee(G));R->AwayFor=LeaveTraining;R->AwayFrom=G.S.Day+1;R->AwayTo=G.S.Day+Days;R->Mood=FMath::Min(100,R->Mood+5);
    G.Report(FString::Printf(TEXT("%s明天培训，%d 天"),*R->Name,Days));++G.Revision;return true;
}
bool PutAt(FSim& G,int Id,int PlaceId)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    auto& L=G.Here();
    if(R->Business&&L.ById(R->Business))return G.Fail(TEXT("店主无法调岗"));
    for(auto& Shop:G.S.Market.Shops)if(Shop.Manager==Id&&Shop.Place!=PlaceId)Shop.Manager=0;
    if(!PlaceId){R->Post=0;G.Assign(L);G.Schedule(L);G.Report(R->Name+TEXT("已取消固定"));++G.Revision;return true;}
    const auto* Place=L.ById(PlaceId);
    if(!Place||!Plans[Place->Kind].Jobs)return G.Fail(TEXT("不需要员工"));
    if(Place->Owner)return G.Fail(TEXT("私有店铺"));
    if(!Place->JobSlots())return G.Fail(TEXT("已停业"));
    int Fixed=0;for(const auto& P:L.People)Fixed+=P.Post==PlaceId&&P.Id!=Id&&P.Adult();
    if(Fixed>=Place->JobSlots())return G.Fail(TEXT("员工已满"));
    R->Post=PlaceId;G.Assign(L);G.Schedule(L);
    G.Report(R->Name+TEXT(" → ")+Plans[Place->Kind].Label);++G.Revision;return true;
}
bool HearOut(FSim& G,int Id)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    if(R->Listened&&G.S.Day-R->Listened<5)return G.Fail(TEXT("5 天一次"));
    auto& L=G.Here();R->Listened=G.S.Day;
    // Talking helps with a bad week. It does not pay the rent.
    R->Mood=FMath::Min(100,R->Mood+10+R->Affinity/6);R->Affinity=FMath::Min(100,R->Affinity+3);
    if(R->Notice)
    {
        const bool Stays=R->Mood>=46;
        if(Stays){PutAtEase(*R);G.Emit(EHappen::Stayed,1,0,R->Id,Cell(R->Position),L.Id);}
        else R->Notice=G.S.Day;
        G.Report(R->Name+(Stays?TEXT("说：“行，那我再干干看。”"):TEXT("说：“让我再想两天吧。”")),Stays);
    }
    else G.Report(R->Name+TEXT("说：“没事，说出来好多了。”"));
    ++G.Revision;return true;
}
bool LetGo(FSim& G,int Id)
{
    auto* R=HiredHand(G,Id);if(!R)return false;
    auto& L=G.Here();const FString Name=R->Name;
    if(L.People.Num()<=3)return G.Fail(TEXT("国民过少"));
    G.Emigrate(L,Id,false);G.Assign(L);G.Schedule(L);
    G.Report(Name+TEXT("已离开"));++G.Revision;return true;
}
bool SetRest(FSim& G,int Policy)
{
    auto& L=G.Here();if(Policy<0||Policy>=CountRest)return false;
    if(L.RestDays==Policy)return true;
    const bool Better=Policy>L.RestDays;L.RestDays=Policy;
    for(auto& R:L.People)if(R.Work&&R.Adult())R.Mood=FMath::Clamp(R.Mood+(Better?5:-6),1,100);
    G.Assign(L);G.Schedule(L);G.Emit(EHappen::RestChanged,Policy,Better,0,L.Dock,L.Id);
    G.Report(Policy==RestNever?TEXT("明日实行不休"):Policy==RestOne?TEXT("明日实行单休"):TEXT("明日实行双休"));++G.Revision;return true;
}
int FitAsManager(const FTIPerson& R,const FTIPlace& Place,const FTIShop& Shop)
{
    const bool Food=Place.Kind==Kitchen||Place.Kind==Bakery||Place.Kind==Cafe||Place.Kind==JuiceBar||Place.Kind==Barbecue;
    const int T=TalentOf(R);int V=R.Skill*3;
    if(T==TalentCook)V+=Food?30:0;
    else if(T==TalentCoach)V+=Place.Kind==SurfShop||Place.Kind==Fishery?40:0;
    else if(T==TalentNight)V+=Shop.Shift!=ShiftDay?22:4;
    else if(T==TalentVoice||T==TalentFast)V+=20;
    else if(T==TalentPhoto)V+=Place.Kind==Vending?0:14;
    else V+=8;
    return V;
}
int FillManagers(FSim& G)
{
    auto& L=G.Here();int Done=0;TSet<int> Taken;
    for(const auto& Shop:G.S.Market.Shops)if(Shop.Manager)Taken.Add(Shop.Manager);
    TArray<int> Shops;
    for(const auto& Shop:G.S.Market.Shops)
    {
        const auto* Place=Shop.Island==L.Id?L.ById(Shop.Place):nullptr;
        if(Place&&!Place->Owner&&Place->JobSlots()&&!L.Person(Shop.Manager))Shops.Add(Shop.Place);
    }
    // The busiest shop picks first.
    Shops.StableSort([&](int A,int B){const auto* X=ShopAt(G.S,A);const auto* Y=ShopAt(G.S,B);return (X->Past.Num()?X->Past[0].Revenue:0)>(Y->Past.Num()?Y->Past[0].Revenue:0);});
    for(int Id:Shops)
    {
        const auto* Place=L.ById(Id);const auto* Shop=ShopAt(G.S,Id);if(!Place||!Shop)continue;
        int Best=0,Score=-1;
        for(const auto& R:L.People)
        {
            if(!R.Adult()||Taken.Contains(R.Id)||(R.Business&&L.ById(R.Business))||R.Notice)continue;
            const auto* Now=R.Work&&R.Work!=Id?L.ById(R.Work):nullptr;
            if(Now&&(Now->Jobs<=1||R.Post==Now->Id))continue; // would close another door
            const int V=FitAsManager(R,*Place,*Shop)+(R.Work==Id?12:R.Work?0:8);
            if(V>Score){Score=V;Best=R.Id;}
        }
        if(!Best)continue;
        Taken.Add(Best);
        auto* Mine=ShopAt(G.S,Id);Mine->Manager=Best;L.Person(Best)->Post=Id;++Done;
        G.Assign(L);
    }
    if(Done)G.Schedule(L);
    G.Report(Done?FString::Printf(TEXT("已任命 %d 名店长"),Done):FString(Shops.IsEmpty()?TEXT("店长已配齐"):TEXT("暂无合适人选")),Done>0||Shops.IsEmpty());++G.Revision;
    return Done;
}

struct FStaffModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Staff");}
    void Morning(FSim& G)override
    {
        for(auto& L:G.S.Lands)if(L.Owned)for(auto& R:L.People)
        {
            if(!R.AwayFor||G.S.Day<=R.AwayTo)continue;
            if(R.AwayFor==LeaveTraining)
            {
                R.Skill=FMath::Min(10,R.Skill+2);R.Mood=FMath::Min(100,R.Mood+6);
                G.Emit(EHappen::Trained,-1,StarsOf(R),R.Id,Cell(R.Position),L.Id);
                G.Log(R.Name+TEXT("培训完成，手艺 +1 星"),true);
            }
            else R.Mood=FMath::Min(100,R.Mood+8);
            R.AwayFor=LeaveNone;R.AwayFrom=R.AwayTo=0;
        }
    }
    bool Valid(const FTISession& S)const override
    {
        for(const auto& L:S.Lands)
        {
            if(L.RestDays<0||L.RestDays>=CountRest)return false;
            for(const auto& R:L.People)if(R.Raise<0||R.Raise>RaiseTop||R.Streak<0||R.AwayFor<0||R.AwayFor>LeaveTraining||R.AwayTo<R.AwayFrom||R.Notice<0||R.Post<0)return false;
        }
        return true;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::StaffCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::StaffPages(UI,Page);}
    bool Launcher(const FSim& G,FLauncher& Out)const override{return Harbor::StaffLauncher(G,Out);}
};
FModule& StaffModule()
{
    static FStaffModule Module;
    return Module;
}
}
