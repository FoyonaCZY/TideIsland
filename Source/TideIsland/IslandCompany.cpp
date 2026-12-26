#include "IslandCompany.h"
#include "HarborCompany.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"

namespace Tide
{
// The other island nations of the world, best first. None of them exists.
static const TCHAR* RivalNames[RivalCount]={
    TEXT("金沙国"),TEXT("鲸湾群岛"),TEXT("蓝礁国"),TEXT("云顶岛"),TEXT("大脚岛"),
    TEXT("南风群岛"),TEXT("椰城"),TEXT("白鹭岛"),TEXT("天镜岛"),TEXT("长滩国"),TEXT("石榴岛"),TEXT("三叉戟岛"),TEXT("月牙礁"),TEXT("飞鱼岛"),TEXT("十二帆群岛"),
    TEXT("信天翁岛"),TEXT("高脚屋国"),TEXT("海盐岛"),TEXT("面包树岛"),TEXT("独木舟群岛"),TEXT("火山嘴"),TEXT("玳瑁岛"),TEXT("椰风群岛"),TEXT("珊瑚礁国"),TEXT("翠微岛"),
    TEXT("花蟹岛"),TEXT("退潮岛"),TEXT("海龟群岛"),TEXT("黑沙岛"),TEXT("风帆群岛"),TEXT("银滩国"),TEXT("双子礁"),TEXT("漂流瓶岛"),TEXT("珍珠礁国"),TEXT("沉船岛"),
    TEXT("望潮岛"),TEXT("莫鲁"),TEXT("红树林国"),TEXT("落日群岛")};
static const TCHAR* Bosses[MajorRivals]={TEXT("老乔"),TEXT("鲸湾林总统"),TEXT("蓝礁钱总统"),TEXT("云顶苏总统"),TEXT("大脚岛牛总统")};
static const int MajorScores[MajorRivals]={905,865,830,800,775};
const TCHAR* RivalName(int Index){return Index>=0&&Index<RivalCount?RivalNames[Index]:TEXT("");}
const TCHAR* RivalBoss(int Index){return Index>=0&&Index<MajorRivals?Bosses[Index]:TEXT("");}
// Prosperity times ten. Three countries begin behind us, everybody else is ahead.
static int BaseScore(int Index,int First)
{
    constexpr int Behind=3;if(Index<MajorRivals)return MajorScores[Index];
    if(Index>=RivalCount-Behind)return FMath::Max(20,First-18*(Index-(RivalCount-Behind)+1));
    const double T=double(Index-MajorRivals)/(RivalCount-Behind-1-MajorRivals);return FMath::RoundToInt32(FMath::Lerp(First+14.,760.,1.-FMath::Pow(T,1.7)));
}
int OwnScore(const FSim& G){return G.S.Nation.Thrive;}
int RankOf(const FTISession& S,int Score)
{
    int Rank=1;for(int Other:S.Company.Rivals)Rank+=Other>Score;return Rank;
}
TArray<int> Chart(const FSim& G)
{
    const auto& Rivals=G.S.Company.Rivals;
    TArray<int> Order;for(int I=0;I<Rivals.Num();++I)Order.Add(I);
    Order.StableSort([&](int A,int B){return Rivals[A]>Rivals[B];});
    Order.Insert(-1,FMath::Clamp(G.S.Company.Rank-1,0,Order.Num()));
    return Order;
}
int LicenceFee(const FSim&,int){return 0;} // nobody owns us any more
int LicenceDay(const FSim& G){return G.S.Day+999;}
double CompanyPull(const FTISession& S){return (S.Company.Trend>0?1.6:1.)*(S.Company.Coupon>0?1.25:1.);}
const FPromo Promos[CountPromos]={
    {TEXT("发放消费券"),TEXT("持续 3 天  物价 −20%  游客 +25%"),0},
    {TEXT("投放广告"),TEXT("持续 3 天  本岛游客 +"),60},
    {TEXT("邀请博主"),TEXT("次日到访  视满意度涨跌人气"),200}
};
FString PromoState(const FTISession& S,int Promo)
{
    if(Promo==PromoCoupon&&S.Company.Coupon>0)return FString::Printf(TEXT("剩余 %d 天"),S.Company.Coupon);
    if(Promo==PromoAds&&S.Lands[S.Local].Promotion>0)return FString::Printf(TEXT("剩余 %d 天"),S.Lands[S.Local].Promotion);
    if(Promo==PromoBlogger&&S.Company.Invite)return TEXT("明日到访");
    if(Promo==PromoBlogger&&S.Company.InviteDay&&S.Day-S.Company.InviteDay<7)return FString::Printf(TEXT("%d 天后可用"),7-(S.Day-S.Company.InviteDay));
    return FString();
}
static void Cut(FTISession& S){for(auto& Shop:S.Market.Shops)Shop.Cut=S.Company.Coupon>0?20:0;}
bool Promote(FSim& G,int Promo)
{
    if(Promo<0||Promo>=CountPromos)return false;
    auto& C=G.S.Company;
    if(!PromoState(G.S,Promo).IsEmpty())return G.Fail(TEXT("进行中"));
    if(!G.CanPay(Promos[Promo].Cost))return false;
    if(Promos[Promo].Cost)G.Change(Events,-Promos[Promo].Cost);
    if(Promo==PromoCoupon){C.Coupon=3;Cut(G.S);G.Report(TEXT("消费券已发放"));}
    else if(Promo==PromoAds){G.Here().Promotion+=3;G.Report(TEXT("广告已投放"));}
    else {C.Invite=1;C.InviteDay=G.S.Day;G.Report(TEXT("博主明日到访"));}
    ++G.Revision;return true;
}
struct FCompanyModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Company");}
    static void Shuffle(FSim& G)
    {
        auto& C=G.S.Company;C.Rivals.SetNum(RivalCount);
        const double Growth=1.+.006*((G.S.Day-1)/7);
        for(int I=0;I<RivalCount;++I)C.Rivals[I]=FMath::RoundToInt32(BaseScore(I,C.First)*Growth)+(G.S.Day>1?G.Roll(13)-6:0);
        // The leader fights back once somebody is close.
        if(C.Rank<=3)C.Rivals[0]+=22;
    }
    void Begin(FSim& G)override
    {
        auto& C=G.S.Company;
        if(C.Started)return;
        C.Started=G.S.Day;C.DawnFame=G.S.Fame;C.First=FMath::Clamp(OwnScore(G),60,560);
        Shuffle(G);C.Rank=C.LastRank=C.BestRank=RankOf(G.S,OwnScore(G));
        Cut(G.S);
    }
    void Hour(FSim& G,int)override{Cut(G.S);}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::CompanyCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::CompanyPages(UI,Page);}
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& C=S.Company;
        int Came=0;for(const auto& Day:S.Market.Today)Came+=Day.Arrived+Day.Stayed;
        C.WeekGuests+=Came;C.BusiestDay=FMath::Max(C.BusiestDay,Came);
        // Something big happened today: the clip is everywhere for three days.
        if(S.Fame-C.DawnFame>=8&&C.Trend==0)
        {
            C.Trend=4;++C.Trended;
            G.Log(S.Nation.Name+TEXT("上了热搜，3 天内游客 +60%"),true);
            G.Emit(EHappen::Trending);
        }
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& C=S.Company;
        C.DawnFame=S.Fame;
        if(C.Trend>0)--C.Trend;
        if(C.Coupon>0&&--C.Coupon==0)G.Log(TEXT("消费券活动结束"));
        Cut(S);
        if((S.Day-1)%7==0&&S.Day>1)
        {
            TArray<int> Before=C.Rivals;const int Old=C.Rank;
            C.LastWeek=C.WeekGuests;C.WeekGuests=0;
            Shuffle(G);
            C.LastRank=Old;C.Rank=RankOf(S,OwnScore(G));C.BestRank=FMath::Min(C.BestRank,C.Rank);
            G.Log(C.Rank!=Old?FString::Printf(TEXT("排名 %d → %d"),Old,C.Rank):FString::Printf(TEXT("排名 %d"),C.Rank),C.Rank!=Old);
            G.Emit(EHappen::Ranked,C.Rank,Old);
        }
    }
    bool Valid(const FTISession& S)const override
    {
        const auto& C=S.Company;
        return C.Rank>=1&&C.Rank<=RivalCount+1&&C.LicencePaid>=0&&C.LicenceLate>=0&&C.LicenceLate<=4&&C.Coupon>=0&&C.Coupon<=9&&C.Trend>=0&&C.Trend<=9&&(C.Rivals.IsEmpty()||C.Rivals.Num()==RivalCount);
    }
};
FModule& CompanyModule()
{
    static FCompanyModule Module;
    return Module;
}
}
