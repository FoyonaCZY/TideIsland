#include "IslandWorld.h"
#include "HarborState.h"
#include "IslandCaptain.h"
#include "IslandModules.h"
#include "IslandPress.h"
#include "IslandSim.h"

namespace Tide
{
const FWorldTurn WorldTurns[CountTurns]={
    {TEXT("油价 +60%"),TEXT("国际原油供应吃紧，燃油进口价大涨六成。"),Harbor::Oil,12,false,2},
    {TEXT("油价 −35%"),TEXT("产油国增产抢占市场，国际油价应声回落。"),Harbor::Oil,12,true,2},
    {TEXT("椰子价 +50%"),TEXT("天然椰油护肤品风靡海外，椰子与椰油收购价走高。"),Harbor::Tree,12,true,1},
    {TEXT("糖价 −40%"),TEXT("全球蔗糖丰产叠加减糖风潮，国际糖价大跌。"),Harbor::Trend,12,false,3},
    {TEXT("香草价 +70%"),TEXT("主产区遭遇风灾减产，国际香草价格飙升七成。"),Harbor::Leaflet,14,true,4},
    {TEXT("游客 +25%"),TEXT("热门电影在南太平洋取景，海岛度假预订量暴涨。"),Harbor::Camera,10,true,2},
    {TEXT("游客 −25%"),TEXT("主要客源国经济放缓，长途海岛游预订量下滑。"),Harbor::Umbrella,12,false,3},
    {TEXT("建材 +25%"),TEXT("国际航运干线拥堵，钢材与水泥进口价普遍上涨。"),Harbor::Container,10,false,2},
    {TEXT("鱼价 +40%"),TEXT("北方渔场休渔减产，国际海产与鱼罐头行情看涨。"),Harbor::Fish,12,true,2},
    {TEXT("美元 +10%"),TEXT("美元走强，外汇购买力上升，进口与偿债成本同步增加。"),Harbor::Dollar,14,false,3},
    {TEXT("矿价 +60%"),TEXT("海外农化与电池产业扩产，磷矿石出口价大涨六成。"),Harbor::Rocket,12,true,5},
    {TEXT("珍珠价 +50%"),TEXT("南洋珍珠重回高定珠宝秀场，优质海珠供不应求。"),Harbor::Star,12,true,3},
    {TEXT("海外加息"),TEXT("海外主要央行大幅加息，热钱回流美元，新兴市场汇率承压。"),Harbor::Bank,12,false,4},
    {TEXT("算力热潮"),TEXT("海外云服务与离岸办公需求暴增，写字楼与数据中心创汇大涨。"),Harbor::Wifi,12,true,5}
};
const FWorldTurn* TurnNow(const FSim& G){const auto& Q=G.S.World;return Q.Turn>=0&&Q.Turn<CountTurns&&G.S.Day<=Q.Until?&WorldTurns[Q.Turn]:nullptr;}
double WorldFactor(const FSim& G,int Item)
{
    if(!TurnNow(G))return 1.;
    switch(G.S.World.Turn)
    {
    case TurnOilUp:return Item==Fuel?1.6:1.;case TurnOilDown:return Item==Fuel?.65:1.;case TurnCopra:return Item==Coconuts||Item==CoconutOil?1.5:1.;case TurnSugar:return Item==Sugar?.6:1.;case TurnVanilla:return Item==Vanilla?1.7:1.;
    case TurnFish:return Item==Fish||Item==CannedFish||Item==Crab?1.4:1.;case TurnOre:return Item==Ore?1.6:1.;case TurnPearl:return Item==Pearl?1.5:1.;case TurnBoxes:return Item==SteelSheet||Item==MachineParts||Item==Cement?1.25:1.;default:return 1.;
    }
}
double CargoFactor(const FSim& G){return TurnNow(G)&&G.S.World.Turn==TurnBoxes?1.25:1.;}
double DollarFactor(const FSim& G){return !TurnNow(G)?1.:G.S.World.Turn==TurnDollar?1.1:G.S.World.Turn==TurnFedHike?1.16:1.;}
double DigitalFactor(const FSim& G){return TurnNow(G)&&G.S.World.Turn==TurnChipBoom?1.5:1.;}
struct FWorldModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("World");}
    void Begin(FSim& G)override{auto& Q=G.S.World;if(Q.Started){if(Q.Seen.Num()<CountTurns)Q.Seen.SetNumZeroed(CountTurns);return;}Q=FTIWorld();Q.Started=FMath::Max(1,G.S.Day);Q.Next=G.S.Day+13;Q.Seen.Init(0,CountTurns);}
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.World;Q.Seen.SetNumZeroed(CountTurns);
        if(Q.Turn>=0&&S.Day>Q.Until){Q.Turn=-1;++G.Revision;}
        if(Q.Turn>=0||S.Day<Q.Next)return;
        // What we live off is what the world plays with: goods we have never sold are no news
        auto Ours=[&](int I)
        {
            auto Have=[&](std::initializer_list<int> Kinds){for(int K:Kinds)for(const auto& L:S.Lands)if(L.Owned&&L.Built(K))return true;return false;};
            switch(I){case TurnCopra:return Have({CoconutGrove,OilMill});case TurnSugar:return Have({SugarMill});case TurnVanilla:return Have({VanillaFarm});case TurnFish:return Have({Fishery,FishCannery});case TurnOre:return Have({Phosphate});case TurnPearl:return Have({PearlFarm});case TurnChipBoom:return Have({Offices,DataCentre});case TurnFilm:case TurnSlump:return S.TotalVisitors>40;default:return true;}
        };
        TArray<int> May;int Oldest=MAX_int32;
        for(int I=0;I<CountTurns;++I){if(S.Chapter<WorldTurns[I].From||!Ours(I)||(Q.Seen[I]&&S.Day-Q.Seen[I]<40))continue;if(Q.Seen[I]<Oldest){Oldest=Q.Seen[I];May.Reset();}if(Q.Seen[I]==Oldest)May.Add(I);}
        if(May.IsEmpty()){Q.Next=S.Day+3;return;}
        Q.Turn=May[G.Roll(May.Num())];Q.Seen[Q.Turn]=S.Day;Q.Until=S.Day+WorldTurns[Q.Turn].Days-1;Q.Next=Q.Until+5+G.Roll(6);Print(G,WorldTurns[Q.Turn].Icon,84,WorldTurns[Q.Turn].News,WorldTurns[Q.Turn].Good);++G.Revision;
    }
    double Bonus(const FSim& G,EBonus Kind,int,int)const override
    {
        if(Kind!=EBonus::Demand||!TurnNow(G))return 0;return G.S.World.Turn==TurnFilm?.25:G.S.World.Turn==TurnSlump?-.25:0.;
    }
    bool Valid(const FTISession& S)const override{return S.World.Turn>=-1&&S.World.Turn<CountTurns&&S.World.Seen.Num()<=CountTurns;}
};
FModule& WorldModule(){static FWorldModule Module;return Module;}
}
namespace Harbor
{
void WorldChip(AHarborHUD& UI,double Right,double Y,std::initializer_list<int> Only)
{
    const auto& G=UI.Captain->Game;const auto* T=Tide::TurnNow(G);if(!T)return;if(Only.size()){bool In=false;for(int I:Only)In|=I==G.S.World.Turn;if(!In)return;}
    const FString Text=T->Name,Left=N(G.S.World.Until-G.S.Day+1)+TEXT(" 天");const double A=UI.Len(Text,17,0,true),B=UI.Len(Left,14.5),W=A+B+74,X=Right-W;
    UI.Round(X,Y-20,W,40,20,T->Good?Leaf:Blush);UI.Icon(T->Icon,X+25,Y,29);UI.Txt(Text,X+45,Y+.5,17,T->Good?Pine:Brick,0,0,1,true);UI.Txt(Left,X+W-16,Y+.5,14.5,T->Good?Pine:Brick,2);UI.Hit(X,Y-20,W,40,NAME_None,0,0,FString(T->News));
}
}
