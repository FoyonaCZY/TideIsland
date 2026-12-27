#include "IslandPolitics.h"
#include "IslandEconomics.h"
#include "HarborPolitics.h"
#include "IslandModules.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTrade.h"
#include "IslandTransit.h"
#include "IslandTreasury.h"

namespace Tide
{
const TCHAR* FactionNames[CountFactions]={TEXT("渔民"),TEXT("工人"),TEXT("商会"),TEXT("环保"),TEXT("青年"),TEXT("长老")};
//                                                                                     fish work  biz green young old
const FLaw Laws[CountLaws]={
 {TEXT("外国专家"),TEXT("技术岗缺人时自动外聘，消耗外汇"),{0,-4,3,0,-6,-2},0,1},
 {TEXT("技术移民"),TEXT("新移民均具学历，迁入放缓"),{-1,-3,4,0,0,-2},0,1},
 {TEXT("停止移民"),TEXT("暂停接收新移民"),{2,4,-6,2,-2,4},0,1},
 {TEXT("海洋保护区"),TEXT("珊瑚与鱼群加速恢复，捕鱼量 −20%"),{-9,0,-2,11,3,1},1,2},
 {TEXT("免费午餐"),TEXT("教育进度 +25%"),{2,4,-2,0,7,3},4,1},
 {TEXT("最低工资"),TEXT("基础薪资 +12%"),{2,11,-9,0,3,0},0,1},
 {TEXT("禁塑令"),TEXT("垃圾产生 −25%"),{0,-1,-4,9,3,-2},1,1},
 {TEXT("宵禁"),TEXT("犯罪率 −50%，游客 −10%"),{-1,-2,-6,0,-11,7},0,2},
 {TEXT("赌场合法"),TEXT("允许建造赌场"),{0,0,7,-1,1,-12},0,2},
 {TEXT("双语教学"),TEXT("游客消费 +5%，教育开支 +20%"),{-1,0,5,0,5,-5},1,2},
 {TEXT("星期天休市"),TEXT("周日全岛商铺歇业"),{3,7,-9,1,-3,8},0,1},
 {TEXT("离岸公司"),TEXT("每日 +$120，国际信誉持续下降"),{0,-1,6,-2,-1,-2},0,2},
 {TEXT("出售护照"),TEXT("每日 +$220，国际信誉大幅下降"),{-1,-3,3,-1,-5,-6},0,3},
 {TEXT("自由港"),TEXT("关税归零，过境货轮 +3"),{0,-2,11,-2,0,-1},0,3},
 {TEXT("光伏补贴"),TEXT("光伏与风电造价 −30%"),{0,0,-1,8,3,0},1,2},
 {TEXT("育儿津贴"),TEXT("新生儿出生率 +100%"),{2,5,-1,-1,1,5},3,1},
 {TEXT("全民医保"),TEXT("医疗覆盖率 +30%"),{2,6,-4,0,1,9},6,2},
 {TEXT("限高令"),TEXT("禁止建造高层公寓"),{0,-2,-7,3,-1,9},0,2}
};
const FWant Pleas[]={
 {Fishers,DemandBuild,Fishery,1,TEXT("船不够，年轻人闲着没活干。")},
 {Fishers,DemandBuild,Beacon,1,TEXT("夜里回来，看不见礁石在哪。")},
 {Fishers,DemandBuild,Patrol,1,TEXT("昨晚又有外国船来偷鱼，就在我眼前。")},
 {Fishers,DemandNumber,MeasureFish,70,TEXT("今年一条大的都没见着，别再卖渔权了。")},
 {Fishers,DemandBuild,Warehouse,1,TEXT("鱼捞上来没地方放，臭了一半。")},
 {Workers,DemandBuild,Social,1,TEXT("八个人挤一间房，谁受得了。")},
 {Workers,DemandBuild,Clinic,1,TEXT("我儿子发烧，排了一上午。")},
 {Workers,DemandBuild,Bazaar,1,TEXT("买个菜要走半个岛。")},
 {Workers,DemandTax,TaxIncome,8,TEXT("税扣完，剩下的只够买泡面。")},
 {Workers,DemandBuild,Stop,1,TEXT("上班走一小时，鞋都磨平了。")},
 {Workers,DemandNumber,MeasureJobless,5,TEXT("我弟失业三个月了，天天在家打游戏。")},
 {Merchants,DemandTax,TaxTrade,10,TEXT("税再不降，我把店搬金沙国去。")},
 {Merchants,DemandBuild,Station,1,TEXT("船票卖光了，客人在对岸干着急。")},
 {Merchants,DemandBuild,BankHouse,1,TEXT("贷个款要坐船去外国。")},
 {Merchants,DemandBuild,GasStation,1,TEXT("送货的车天天趴窝。")},
 {Merchants,DemandBuild,CargoPort,1,TEXT("货在码头堆成山了。")},
 {Merchants,DemandBuild,Airport,1,TEXT("没有机场，谁知道有我们这个国家。")},
 {Merchants,DemandTax,TaxCustoms,5,TEXT("进一箱货，关税比货贵。")},
 {Greens,DemandBuild,Solar,2,TEXT("太阳这么大，我们在烧柴油。")},
 {Greens,DemandBuild,Recycle,1,TEXT("海龟在吃塑料袋，我有照片。")},
 {Greens,DemandBuild,Mangrove,4,TEXT("红树林不值钱，等浪上街就值钱了。")},
 {Greens,DemandBuild,Sewage,1,TEXT("你知道污水现在排到哪吗？")},
 {Greens,DemandNumber,MeasureReef,72,TEXT("珊瑚白了一片，潜下去像看雪。")},
 {Greens,DemandLaw,LawPlastic,1,TEXT("禁塑令写好了，就差你签字。")},
 {Greens,DemandLaw,LawReserve,1,TEXT("北边那片礁，划成保护区吧。")},
 {Youth,DemandBuild,School,1,TEXT("我们在食堂里上课，边上有人炸鱼。")},
 {Youth,DemandBuild,Court,1,TEXT("放学能去哪？就码头。")},
 {Youth,DemandBuild,Mast,1,TEXT("发个视频要爬到山顶。")},
 {Youth,DemandBuild,Cinema,1,TEXT("想看场电影，得坐两小时船。")},
 {Youth,DemandBuild,College,1,TEXT("考上大学就得走，走了就不回来了。")},
 {Youth,DemandBuild,Stadium,1,TEXT("国家队在停车场训练。")},
 {Youth,DemandNumber,MeasureSchooled,60,TEXT("我们班一半人没念完。")},
 {Elders,DemandBuild,Assembly,1,TEXT("开会都在我家院子，椅子不够。")},
 {Elders,DemandBuild,Park,1,TEXT("想找个有树荫的地方坐坐。")},
 {Elders,DemandBuild,Lamp,4,TEXT("晚上那条路黑，我摔过一次。")},
 {Elders,DemandBuild,Hospital,1,TEXT("心脏不好的，都不敢住这儿。")},
 {Elders,DemandBuild,NationalMuseum,1,TEXT("我爷爷的独木舟，还在床底下。")},
 {Elders,DemandLaw,LawSunday,1,TEXT("星期天就该歇着，你也歇着。")}
};
const int PleaCount=UE_ARRAY_COUNT(Pleas);
static const FTIPlace* JobOf(const FSim& G,const FTIPerson& R){if(R.Work)for(const auto& L:G.S.Lands)if(L.Owned)if(const auto* B=L.ById(R.Work))return B;return nullptr;}
int FactionOf(const FSim& G,const FTIPerson& R)
{
    if(R.Age>=60)return Elders;
    const auto* Job=JobOf(G,R);
    if(Job&&(Job->Kind==Fishery||Job->Kind==FishCannery||Job->Kind==PearlFarm))return Fishers;
    if(R.Business)return Merchants;
    if(R.Age<27)return Youth;
    return R.Id%7==3?int(Greens):R.Id%5==2?int(Merchants):int(Workers);
}
int FactionSize(const FSim& G,int Faction){int N=0;for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)N+=R.Adult()&&FactionOf(G,R)==Faction;return N;}
int FaithOf(const FSim& G,int Faction){const auto& F=G.S.Politics.Faith;return F.IsValidIndex(Faction)?F[Faction]:60;}
int SupportOf(const FSim& G){return G.S.Politics.Support;}
void Sway(FSim& G,int Faction,int Points){auto& F=G.S.Politics.Faith;if(F.IsValidIndex(Faction))F[Faction]=FMath::Clamp(F[Faction]+Points,0,100);}
bool LawOn(const FSim& G,int Law){return Law>=0&&Law<31&&(G.S.Politics.Laws&1<<Law)!=0;}
// ---- what moves a group
struct FTown // counted once for all six
{
    int Kinds[CountKinds]={};int People=0,Adults=0,Idle=0,Guests=0,Private=0,Young=0,YoungIdle=0,Room=0,Clean=0,Lands=0;double Real=1.;
    explicit FTown(const FSim& G)
    {
        for(const auto& L:G.S.Lands)if(L.Owned)
        {
            ++Lands;Clean+=L.Clean;Guests+=L.Visitors;Room+=L.Housing();if(L.Id==0)Real=RealWage(G,L);
            for(const auto& B:L.Places)if(B.Ready()){++Kinds[B.Kind];Private+=B.Private()&&!IsHome(B.Kind);}
            for(const auto& R:L.People){++People;if(!R.Adult())continue;++Adults;const bool No=!R.Work;Idle+=No;if(R.Age<27){++Young;YoungIdle+=No;}}
        }
        Clean/=FMath::Max(1,Lands);
    }
};
static int Weigh(const FSim& G,const FTown& T,int Faction,TArray<FFaithPart>* Parts)
{
    const auto& S=G.S;const double Heads=FMath::Max(1,T.People);const auto& K=T.Kinds;int Sum=46;
    auto Add=[&](double Value,const TCHAR* Label){const int V=FMath::RoundToInt32(Value);if(!V)return;Sum+=V;if(Parts)Parts->Add({V,Label});};
    auto Fit=[](double V,double Low,double High){return FMath::Clamp(V,Low,High);};
    const double Jobless=double(T.Idle)/FMath::Max(1,T.Adults);
    const auto& Q=S.Economy;const double Bills=FMath::Clamp(Q.Charged*10./FMath::Max(1.,Heads*Q.Wage)-.05,0.,1.); // private water, schools and doctors, what goes beyond a twentieth of the wages
    switch(Faction)
    {
    case Fishers:
        Add(Fit((K[Fishery]/Heads-.028)*300.,-8,10),TEXT("渔船"));Add(Fit((S.Transit.Stock-62)*.4,-20,12),TEXT("鱼群"));
        Add(-Fit((MostRights-RightsLeft(G))/7.,0,16),TEXT("卖渔权"));Add(K[Beacon]?5:0,TEXT("灯塔"));Add(K[Patrol]?5:0,TEXT("巡逻站"));Add(-3*K[Overwater]/4.,TEXT("水上屋占海域"));break;
    case Workers:
        Add(Fit((T.Real-1.)*45.,-18,14),T.Real<1.?TEXT("物价高"):TEXT("实际收入高"));Add(Fit((.07-Jobless)*110.,-18,5),Jobless>.07?TEXT("失业"):TEXT("就业充分"));
        Add(T.Room>=T.People?3:-8,T.Room>=T.People?TEXT("住房充足"):TEXT("住房紧张"));Add(Fit((Covered(G,ServHealth)-.7)*16.,-9,5),TEXT("医疗"));
        Add(-Fit(Bills*90.,0,9),TEXT("公共服务收费"));Add(Q.Cap*3,TEXT("物价管制"));break;
    case Merchants:
        Add(Fit((14-TaxOf(G,TaxTrade))*.9,-20,12),TEXT("企业税"));Add(Fit((10-TaxOf(G,TaxCustoms))*.35,-12,4),TEXT("关税"));Add(Fit(T.Guests/18.,0,10),TEXT("游客"));
        Add(Fit(T.Private*1.5,0,9),TEXT("私营企业"));Add((LevelOf(G,ServPorts)-2)*3,TEXT("港口航空"));Add(K[BankHouse]?4:0,TEXT("银行"));
        Add(S.Treasury.Surrender>=75?-Fit((S.Treasury.Surrender-70)*.2,1,6):S.Treasury.Surrender<=30?3:0,S.Treasury.Surrender>=75?TEXT("强制结汇"):TEXT("自由留汇"));
        Add(Q.Entry==EntryNone?-16:Q.Entry==EntryLots?-3:0,Q.Entry==EntryNone?TEXT("禁止民间投资"):TEXT("投资审批"));Add(-5*Q.Cap,TEXT("物价管制"));Add(Q.OnePay?-4:0,TEXT("工资管制"));break;
    case Greens:
        Add(Fit((S.Sea.Reef-66)*.4,-22,10),TEXT("珊瑚"));Add(Fit((T.Clean-72)*.3,-16,7),TEXT("环境"));Add(-Fit(4.*K[Diesel],0,13),TEXT("柴油电厂"));
        Add(-Fit(9.*K[Phosphate]+5.*K[CementWorks]+3.*K[CruisePier],0,24),TEXT("采矿、水泥、邮轮"));Add(SelfPowered(G)*14.,TEXT("光伏风电"));Add(Fit(K[Mangrove]*.8,0,7),TEXT("红树林"));break;
    case Youth:
        Add((LevelOf(G,ServSchool)-2)*4+(K[College]?5:0),TEXT("教育"));Add((LevelOf(G,ServNet)-2)*4,TEXT("网络"));
        Add(Fit(K[Court]*2+K[Cinema]*4+K[Stadium]*7+K[Beach]-Heads/60.,-6,11),TEXT("文娱设施"));Add(-Fit(26.*T.YoungIdle/FMath::Max(1,T.Young)-3.,0,16),TEXT("青年失业"));
        Add(-Fit(S.Nation.Overseas*30./Heads,0,9),TEXT("人才外流"));break;
    default:
        Add(Fit((Covered(G,ServHealth)-.7)*20.,-11,6),TEXT("医疗"));Add(K[Assembly]?6:0,TEXT("会堂"));Add(Fit(K[Park]*2.-Heads/45.,-5,6),TEXT("公园"));
        Add(-Fit(2.5*K[HighRise],0,10),TEXT("高楼"));Add(-10*FMath::Min(1,K[Casino]),TEXT("赌场"));Add((BudgetOf(G,BudgetWelfare)-50)*.13,TEXT("福利"));Add(-Fit(Bills*80.,0,8),TEXT("公共服务收费"));
        Add(RealRate(G)<-3.?-Fit((-RealRate(G)-3.)*.6,1,6):0,TEXT("存款缩水"));
        Add(T.Guests>T.People?-Fit((T.Guests/Heads-1.)*9.,1,12):0,TEXT("游客过载"));break;
    }
    for(int I=0;I<CountLaws;++I)if(LawOn(G,I))Add(Laws[I].Likes[Faction],Laws[I].Name);
    Add(-2.*FMath::Min(4,S.Politics.Terms),TEXT("长期执政"));
    return FMath::Clamp(Sum,0,100);
}
int FaithGoal(const FSim& G,int Faction,TArray<FFaithPart>* Parts){return Weigh(G,FTown(G),Faction,Parts);}
static int Count(const FSim& G)
{
    // Everybody votes with their purse, their mood and what their group thinks.
    double Sum=0;int N=0;int Group[CountFactions];for(int I=0;I<CountFactions;++I)Group[I]=FaithOf(G,I);
    for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)if(R.Adult()){++N;Sum+=1./(1.+FMath::Exp(-(.58*Group[FactionOf(G,R)]+.42*R.Mood-57.)/8.));}
    return N?FMath::RoundToInt32(100.*Sum/N):50;
}
// ---- laws
int LawRoom(const FSim& G){int Halls=0;for(const auto& L:G.S.Lands)if(L.Owned)Halls+=L.Built(Capitol);return G.S.Nation.Stage+1+FMath::Min(1,Halls);}
static int LawsOn(const FSim& G){return FMath::CountBits(uint32(G.S.Politics.Laws));}
int LawCost(const FSim& G,int Law){return FMath::DivideAndRoundUp(Laws[Law].Daily*G.S.Population(),10);}
FString LawIssue(const FSim& G,int Law)
{
    const auto& Q=G.S.Politics;if(Law<0||Law>=CountLaws)return TEXT("无效法令");
    if(Q.LawDay.IsValidIndex(Law)&&Q.LawDay[Law]&&G.S.Day-Q.LawDay[Law]<3)return FString::Printf(TEXT("%d 天后可改"),3-(G.S.Day-Q.LawDay[Law]));
    if(LawOn(G,Law))return FString();
    if(G.S.Nation.Stage<Laws[Law].From)return FString::Printf(TEXT("国家 %d 级"),Laws[Law].From);
    if(LawsOn(G)>=LawRoom(G))return TEXT("法令名额已满");
    if(Law==LawSkilled&&LawOn(G,LawClosed))return TEXT("与停止移民冲突");
    return FString();
}
bool SetLaw(FSim& G,int Law,bool On)
{
    auto& Q=G.S.Politics;if(On==LawOn(G,Law))return true;
    if(const auto Why=LawIssue(G,Law);!Why.IsEmpty())return G.Fail(Why);
    Q.LawDay.SetNumZeroed(CountLaws);Q.LawDay[Law]=G.S.Day;if(On)Q.Laws|=1<<Law;else Q.Laws&=~(1<<Law);
    for(int I=0;I<CountFactions;++I)Sway(G,I,(On?1:-1)*Laws[Law].Likes[I]/2);
    if(On&&Law==LawClosed)Q.Laws&=~(1<<LawSkilled);
    G.Emit(On?EHappen::LawPassed:EHappen::LawEnded,Law);G.Log(FString(Laws[Law].Name)+(On?TEXT("正式生效"):TEXT("已废止")),true);
    for(auto& L:G.S.Lands)if(L.Owned)G.Assign(L);
    ++G.Revision;return true;
}
// ---- demands
int DemandNow(const FSim& G,const FTIDemand& D)
{
    switch(D.Kind)
    {
    case DemandBuild:{int N=0;for(const auto& L:G.S.Lands)if(L.Owned)N+=L.Built(D.Target);return N;}
    case DemandTax:return TaxOf(G,D.Target);
    case DemandLaw:return LawOn(G,D.Target)?1:0;
    default:break;
    }
    int All=0,Part=0;
    switch(D.Target)
    {
    case MeasureFish:return G.S.Transit.Stock;
    case MeasureReef:return G.S.Sea.Reef;
    case MeasureJobless:for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)if(R.Adult()){++All;Part+=!R.Work;}break;
    default:for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& R:L.People)if(R.Age>=14){++All;Part+=R.Learning>0;}break;
    }
    return 100*Part/FMath::Max(1,All);
}
bool DemandDone(const FSim& G,const FTIDemand& D){const int Now=DemandNow(G,D);return D.Kind==DemandTax||(D.Kind==DemandNumber&&D.Target==MeasureJobless)?Now<=D.Many:Now>=D.Many;}
static bool Shape(FSim& G,int Line,FTIDemand& D)
{
    const auto& W=Pleas[Line];D=FTIDemand();D.Faction=W.Faction;D.Kind=W.Kind;D.Target=W.Target;D.Line=Line;D.Since=G.S.Day;
    if(W.Kind==DemandBuild)
    {
        if(G.Locked(W.Target))return false;
        const bool Once=Large(W.Target)||W.Target==Beacon||W.Target==Assembly||W.Target==BankHouse||W.Target==Patrol||W.Target==NationalMuseum;
        D.Many=0;D.Many=DemandNow(G,D)+W.Many;if(Once&&D.Many>1)return false;
        D.Due=G.S.Day+(Plans[W.Target].Cost>=2000?16:9);
    }
    else if(W.Kind==DemandTax){D.Many=W.Many;if(DemandDone(G,D))return false;D.Many=FMath::Max(W.Many,TaxOf(G,W.Target)*2/3);D.Due=G.S.Day+5;}
    else if(W.Kind==DemandLaw){D.Many=1;if(LawOn(G,W.Target)||G.S.Nation.Stage<Laws[W.Target].From)return false;D.Due=G.S.Day+7;}
    else {D.Many=W.Many;if(DemandDone(G,D))return false;D.Due=G.S.Day+14;}
    return true;
}
static int NextWant(FSim& G,const TArray<int>& Not,int Only=-1)
{
    // The angrier a group, the more often it is them.
    TArray<int> Fit;TArray<int> Weight;int Sum=0;FTIDemand Try;
    for(int I=0;I<PleaCount;++I)if(!Not.Contains(I)&&I!=G.S.Politics.LastWant&&(Only<0||Pleas[I].Faction==Only)&&FactionSize(G,Pleas[I].Faction)>0&&Shape(G,I,Try)){const int W=20+FMath::Max(0,70-FaithOf(G,Pleas[I].Faction));Fit.Add(I);Weight.Add(W);Sum+=W;}
    int Dice=Sum?G.Roll(Sum):0;for(int I=0;I<Fit.Num();++I){Dice-=Weight[I];if(Dice<0)return Fit[I];}
    return -1;
}
bool Campaigning(const FSim& G){const auto& Q=G.S.Politics;return !Q.Offers.IsEmpty();}
bool Promise(FSim& G,int Offer,bool On)
{
    auto& Q=G.S.Politics;if(!Q.Offers.IsValidIndex(Offer)||On==((Q.Chosen&1<<Offer)!=0))return false;
    if(On&&FMath::CountBits(uint32(Q.Chosen))>=MostPromises)return G.Fail(TEXT("最多三条"));
    Q.Chosen^=1<<Offer;Sway(G,Q.Offers[Offer].Faction,On?6:-6);++G.Revision;return true;
}
struct FPoliticsModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Politics");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Politics;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);
        for(int I=Q.Faith.Num();I<CountFactions;++I)Q.Faith.Add(58);
        Q.LawDay.SetNumZeroed(CountLaws);
    }
    static void Settle(FSim& G)
    {
        auto& Q=G.S.Politics;
        for(int I=Q.Demands.Num()-1;I>=0;--I)
        {
            const auto D=Q.Demands[I];
            if(DemandDone(G,D))
            {
                Q.Demands.RemoveAt(I);++Q.Met;Sway(G,D.Faction,D.Promised?13:9);G.Award(10,1);G.Emit(EHappen::DemandMet,D.Faction,0,D.Id);
                G.Log(FString(FactionNames[D.Faction])+TEXT("诉求已兑现"),true);++G.Revision;
            }
            else if(G.S.Day>D.Due)
            {
                Q.Demands.RemoveAt(I);++Q.Broken;Sway(G,D.Faction,D.Promised?-17:-8);G.Emit(EHappen::DemandFailed,D.Faction,0,D.Id);
                G.Log(FString(FactionNames[D.Faction])+(D.Promised?TEXT("指责竞选违约"):TEXT("诉求逾期未决")),true);++G.Revision;
            }
        }
    }
    void Hour(FSim& G,int)override
    {
        Settle(G);auto& Q=G.S.Politics;
        if(G.S.Day==Q.NextVote&&G.S.Minute==8*60)G.Emit(EHappen::VoteDay);
        if(G.S.Day==Q.NextVote&&G.S.Minute==20*60)Tally(G);
    }
    static void Tally(FSim& G)
    {
        auto& Q=G.S.Politics;Q.Vote=FMath::Clamp(Count(G)+G.Roll(7)-3,3,98);Q.VoteDay=G.S.Day;const bool Won=Q.Vote>=50;
        if(Won)
        {
            ++Q.Terms;for(int I=0;I<Q.Offers.Num();++I)if(Q.Chosen&1<<I){auto D=Q.Offers[I];D.Id=G.S.Next++;D.Promised=true;D.Since=G.S.Day;D.Due=G.S.Day+28;Q.Demands.Add(D);}
            G.Award(60,5);
        }
        else Q.Lost=true;
        Q.Offers.Reset();Q.Chosen=0;Q.NextVote=G.S.Day+SeasonDays*4;
        G.Emit(EHappen::Elected,Won?1:0,Q.Vote);G.Log(FString::Printf(TEXT("%s，得票 %d%%"),Won?TEXT("连任"):TEXT("落选"),Q.Vote),true);++G.Revision;
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Politics;const FTown T(G);
        for(int I=0;I<CountFactions;++I){const int Gap=Weigh(G,T,I,nullptr)-Q.Faith[I];Q.Faith[I]=FMath::Clamp(Q.Faith[I]+(FMath::Abs(Gap)<6?FMath::Sign(Gap):Gap/6),0,100);}
        Q.Support=(Q.Support*2+Count(G))/3;Q.Log.Insert(Q.Support,0);if(Q.Log.Num()>SeasonDays*4)Q.Log.SetNum(SeasonDays*4);
        if(const int Bill=LeviesTonight(G).Laws)G.Change(PublicSpend,-Bill);
        auto& Trust=S.Abroad.Trust;
        if(LawOn(G,LawOffshore)){EarnDollars(G,Transit,DollarTransit,12);Trust=FMath::Max(0,Trust-int(G.Roll(100)<70));}
        if(LawOn(G,LawPassport)){EarnDollars(G,Transit,DollarTransit,22);Trust=FMath::Max(0,Trust-1);}
        if(!LawOn(G,LawOffshore)&&!LawOn(G,LawPassport)&&Trust<70&&G.Roll(100)<35)++Trust;
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Politics;Settle(G);
        TArray<int> Busy;for(const auto& D:Q.Demands)Busy.Add(D.Line);
        if(S.Day==Q.NextVote-CampaignDays&&Q.Offers.IsEmpty())
        {
            for(int I=0;I<CountFactions;++I)if(const int Line=NextWant(G,Busy,I);Line>=0){FTIDemand D;if(Shape(G,Line,D)){Q.Offers.Add(D);Busy.Add(Line);}}
            Q.Chosen=0;G.Log(TEXT("大选将于三日后举行"),true);++G.Revision;
        }
        if(S.Day>=Q.NextDemand&&Q.Offers.IsEmpty())
        {
            Q.NextDemand=S.Day+4+G.Roll(3);
            int Open=0;for(const auto& D:Q.Demands)Open+=!D.Promised;
            if(Open<3)if(const int Line=NextWant(G,Busy);Line>=0)
            {
                FTIDemand D;Shape(G,Line,D);D.Id=S.Next++;Q.LastWant=Line;Q.Demands.Add(D);
                G.Emit(EHappen::DemandMade,D.Faction,0,D.Id);G.Log(FString(FactionNames[D.Faction])+TEXT("提出新诉求"),true);++G.Revision;
            }
        }
    }
    double Bonus(const FSim& G,EBonus Kind,int A,int)const override
    {
        if(Kind==EBonus::Demand)return LawOn(G,LawCurfew)?-.1:0.;
        if(Kind==EBonus::GuestMoney)return LawOn(G,LawBilingual)?.05:0.;
        if(Kind==EBonus::BuildDiscount)return LawOn(G,LawSunny)&&(A==Solar||A==Wind)?.3:0.;
        return 0.;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::PoliticsCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::PoliticsPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Politics;if(Q.Support<0||Q.Support>100||Q.Demands.Num()>16||Q.Offers.Num()>CountFactions||(Q.Faith.Num()&&Q.Faith.Num()!=CountFactions))return false;
        for(int V:Q.Faith)if(V<0||V>100)return false;
        for(const auto* List:{&Q.Demands,&Q.Offers})for(const auto& D:*List)if(D.Faction<0||D.Faction>=CountFactions||D.Kind<0||D.Kind>=CountDemands||D.Line<0||D.Line>=PleaCount||(D.Kind==DemandBuild&&(D.Target<0||D.Target>=CountKinds)))return false;
        return true;
    }
};
FModule& PoliticsModule(){static FPoliticsModule Module;return Module;}
}
