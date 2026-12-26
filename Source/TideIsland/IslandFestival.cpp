#include "IslandFestival.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandFair.h"
#include "IslandSights.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandPress.h"
#include "HarborHUD.h"

namespace Tide
{
const FFestival Festivals[CountFestivals]={
    {TEXT("音乐节"),6,7,1.5,TEXT("青年游客增多"),{TEXT("烧烤摊夜间营业"),TEXT("路灯 ×4"),TEXT("公共厕所")}},
    {TEXT("美食周"),12,14,1.7,TEXT("家庭游客增多"),{TEXT("床位 ×10"),TEXT("渡轮运力 60"),TEXT("全天餐饮店 ×1")}},
    {TEXT("冲浪赛"),20,21,1.5,TEXT("饮品需求上升"),{TEXT("冲浪店"),TEXT("海滨浴场"),TEXT("奶茶店")}},
    {TEXT("海鲜节"),26,28,1.6,TEXT("夜间客流增多"),{TEXT("大排档或烧烤摊 ×2"),TEXT("上架啤酒"),TEXT("环卫站")}},
    {TEXT("环岛跑"),34,35,1.4,TEXT("环岛公路长跑"),{TEXT("马路 ×40"),TEXT("诊所"),TEXT("公共厕所")}},
    {TEXT("国庆"),40,42,2.1,TEXT("全年客流高峰"),{TEXT("床位 ×16"),TEXT("渡轮运力 100"),TEXT("所有店铺配齐员工")}},
    {TEXT("独木舟赛"),47,49,1.6,TEXT("环岛竞渡盛会"),{TEXT("渔船码头"),TEXT("海滨浴场"),TEXT("栈道")}},
    {TEXT("跨年"),55,56,1.8,TEXT("全球最早迎新"),{TEXT("灯塔"),TEXT("打卡景点 ×2"),TEXT("全天营业店铺 ×2")}}
};
int FestivalOn(int Day)
{
    const int Today=(Day-1)%(SeasonDays*4)+1;
    for(int I=0;I<CountFestivals;++I)if(Today>=Festivals[I].From&&Today<=Festivals[I].Until)return I;
    return NoFestival;
}
bool WhaleSeason(int Day){const int Today=(Day-1)%(SeasonDays*4)+1;return Today>=9&&Today<=25;}
int NextFestival(int Day,int& Starts)
{
    const int Year=SeasonDays*4,Today=(Day-1)%Year+1;
    for(int I=0;I<CountFestivals;++I)if(Festivals[I].Until>=Today){Starts=Day+Festivals[I].From-Today;return I;}
    Starts=Day+Year-Today+Festivals[0].From;return 0;
}
bool FestivalReady(const FSim& G,int Festival,int Item)
{
    const auto& S=G.S;const auto& L=S.Lands[0];
    auto Have=[&](int Kind){return L.Built(Kind);};
    auto Beds=[&](){int N=0;for(const auto& B:L.Places)if(Lodging(B.Kind)&&B.Ready())N+=BedsIn(B);return N;};
    auto AllDay=[&](bool Food)
    {
        int N=0;for(const auto& Shop:S.Market.Shops)if(Shop.Island==0&&Shop.Shift==ShiftAll)
        {
            const auto* B=L.ById(Shop.Place);
            if(B&&B->Ready()&&!Lodging(B->Kind)&&B->Kind!=ParcelStation&&(!Food||(Shop.Menu.Num()&&Products[Shop.Menu[0]].Need==NeedEat)))++N;
        }
        return N;
    };
    switch(Festival*3+Item)
    {
    case MusicFest*3:for(const auto& Shop:S.Market.Shops){const auto* B=Shop.Island?nullptr:L.ById(Shop.Place);if(B&&B->Kind==Barbecue&&B->Ready()&&B->Jobs&&Shop.Shift!=ShiftDay)return true;}return false;
    case MusicFest*3+1:return Have(Lamp)>=4;
    case MusicFest*3+2:return Have(Toilet)>0;
    case MayDay*3:return Beds()>=10;
    case MayDay*3+1:return BoatSeats(L)>=60;
    case MayDay*3+2:return AllDay(true)>0;
    case SurfCup*3:return Have(SurfShop)>0;
    case SurfCup*3+1:return Have(Beach)>0;
    case SurfCup*3+2:return Have(JuiceBar)>0;
    case BeerFest*3:return Have(Kitchen)+Have(Barbecue)>=2;
    case BeerFest*3+1:for(const auto& Shop:S.Market.Shops)if(Shop.Island==0&&Shop.Menu.Contains(23))return true;return false;
    case BeerFest*3+2:return Have(Recycle)>0;
    case IslandRun*3:{int N=0;for(const auto& B:L.Places)N+=IsRoad(B.Kind);return N>=40;}
    case IslandRun*3+1:return Have(Clinic)>0;
    case IslandRun*3+2:return Have(Toilet)>0;
    case NationalDay*3:return Beds()>=16;
    case NationalDay*3+1:return BoatSeats(L)>=100;
    case NationalDay*3+2:{int N=0;for(const auto& B:L.Places)if(Sells(B.Kind)&&!B.Owner&&B.Ready()&&Plans[B.Kind].Jobs){if(!B.Jobs)return false;++N;}return N>0;}
    case CanoeRace*3:return Have(Fishery)>0;
    case CanoeRace*3+1:return Have(Beach)>0;
    case CanoeRace*3+2:return Have(Pier)>0;
    case NewYear*3:return Have(Beacon)>0;
    case NewYear*3+1:return Have(PhotoSign)+Have(Duck)+Have(Fountain)>=2;
    case NewYear*3+2:return AllDay(false)>=2;
    default:return false;
    }
}
FIntPoint FestivalGround(const FSim& G)
{
    const auto& L=G.S.Lands[0];
    for(int Kind:{Fountain,Park,Hall})for(const auto& B:L.Places)if(B.Kind==Kind&&B.Ready())return B.Cell;
    return FIntPoint(0,2);
}
bool FestivalOpen(const FSim& G)
{
    return FestivalOn(G.S.Day)!=NoFestival&&G.S.Minute>=10*60&&G.S.Minute<21*60+30;
}
struct FFestivalModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Festival");}
    void Begin(FSim& G)override
    {
        G.S.Festivals.BestScore.SetNumZeroed(CountFestivals);
        if(!G.S.Festivals.Started)G.S.Festivals.Started=G.S.Day;
    }
    static int Score(const FSim& G,int Festival){int N=0;for(int I=0;I<3;++I)N+=FestivalReady(G,Festival,I);return N;}
    void Morning(FSim& G)override
    {
        int Starts=0;const int Festival=NextFestival(G.S.Day,Starts);const auto& Info=Festivals[Festival];
        const int Left=Starts-G.S.Day;
        if(Left==3)G.Log(FString::Printf(TEXT("%s  3 天后"),Info.Name),true);
        if(WhaleSeason(G.S.Day)&&!WhaleSeason(G.S.Day-1)&&G.S.Day>1)Print(G,Harbor::Wave,66,TEXT("迁徙鲸群今日抵达外海，码头挤满举着望远镜的游客。"));
        if(Left==0){G.Log(FString::Printf(TEXT("%s今天开始"),Info.Name),true);G.Emit(EHappen::FestivalStart,Festival);}
    }
    void Evening(FSim& G)override
    {
        const int Festival=FestivalOn(G.S.Day);
        if(Festival==NoFestival||FestivalOn(G.S.Day+1)==Festival)return;
        // Last evening: what the visitors tell people at home depends on whether the basics were there.
        const int Done=Score(G,Festival);
        static const int Fame[4]={-4,1,4,8};
        const bool Joined=G.S.Festivals.PlayedDay>0&&G.S.Day-G.S.Festivals.PlayedDay<=Festivals[Festival].Until-Festivals[Festival].From;
        G.Award(15+Done*15,Fame[Done]+(Joined&&Done?1:0));
        G.S.Festivals.BestScore[Festival]=FMath::Max(G.S.Festivals.BestScore[Festival],Done);
        G.S.Festivals.Held+=Done==3;
        static const TCHAR* Says[4]={TEXT("很差"),TEXT("一般"),TEXT("良好"),TEXT("完美")};
        G.Log(FString::Printf(TEXT("%s结束  %s  人气 %s%d"),Festivals[Festival].Name,Says[Done],Fame[Done]>0?TEXT("+"):TEXT(""),Fame[Done]),true);
        G.Emit(EHappen::FestivalEnd,Festival,Done);
    }
    double Bonus(const FSim& G,EBonus Kind,int,int)const override
    {
        // People come to see the whales as long as the sea is worth a visit
        if(Kind==EBonus::Demand&&WhaleSeason(G.S.Day)&&G.S.Transit.Stock>30)return G.S.Lands[0].Built(DiveShop)?.18:.1;
        return 0;
    }
    void Animate(AIslandCaptain& P,Clay::Batch& M,double Time)override{if(P.Scene){UIslandFair::Of(*P.Scene)->Move(P,M,Time);UIslandSights::Of(*P.Scene)->Move(P,M,Time);}}
    void Cast(AIslandCaptain& P,double Time)override{if(P.Scene){UIslandFair::Of(*P.Scene)->Cast(P,Time);UIslandSights::Of(*P.Scene)->Cast(P,Time);}}
    bool Valid(const FTISession& S)const override{return (S.Festivals.BestScore.Num()==0||S.Festivals.BestScore.Num()==CountFestivals)&&(S.Festivals.BestStars.Num()==0||S.Festivals.BestStars.Num()==CountFestivals);}
};
FModule& FestivalModule()
{
    static FFestivalModule Module;
    return Module;
}
}
