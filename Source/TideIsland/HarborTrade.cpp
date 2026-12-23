#include "HarborHUD.h"
#include "IslandCaptain.h"
#include "IslandSim.h"
#include "TideIsland.h"

using namespace Harbor;
using namespace Tide;

namespace HarborTrade
{
static bool Food(int I)
{
    return I==Stew||I==Pie||I==Sandwich||I==Juice||I==Bread||I==Cheese||
        I==Carrot||I==Tomato||I==Berry||I==Melon||I==Milk||I==Honey||I==Preserve;
}
static bool Seed(int I){return I>=GrainSeed&&I<=Bait;}
static bool Material(int I)
{
    return I==Tide::Grain||I==Carrot||I==Tomato||I==Cotton||I==Pumpkin||I==Melon||
        I==Tide::Fish||I==Crab||I==Shell||I==Timber||I==Rock||I==Berry||I==Milk||I==Egg;
}
static bool SeaGoods(int I){return I==Tide::Fish||I==Crab||I==Shell||I==Pearl;}
static bool Finished(int I){return I>=Flour&&I<Pearl;}
static int Restore(int I)
{
    if(I==Stew)return 55;
    if(I==Pie||I==Sandwich)return 48;
    if(I==Juice||I==Bread||I==Cheese)return 30;
    if(I==Carrot||I==Tomato||I==Berry||I==Melon||I==Milk||I==Honey||I==Preserve)return 16;
    return 0;
}
static void Metric(AHarborHUD& UI,double X,double Y,int IconType,const FString& Label,int Value,int Max,uint32 Color)
{
    UI.Icon(IconType,X,Y+18,37);UI.Txt(Label,X+48,Y+9,15,Mint);
    UI.Txt(Ratio(Value,Max),X+344,Y+10,16,Fresh,2,150,1,true);
    UI.Meter(X+48,Y+28,296,6,double(Value)/FMath::Max(1,Max),Color,Rule);
}
static void DrawTabs(AHarborHUD& UI,double X,double Y,const TArray<FString>& Labels,int Active)
{
    double Width=646./Labels.Num();
    for(int I=0;I<Labels.Num();I++)UI.Button(X+I*Width,Y,Width-7,42,Labels[I],TEXT("Tab"),I,0,I==Active?Primary:OnLight);
}
static void SelectCard(AHarborHUD& UI,int I,double X,double Y,double W,double H,bool Selected,bool Dim,int Hand,int Depot,bool Personal)
{
    double A=UI.Hover(X,Y,W,H,TEXT("Select"),I);
    UI.Round(X,Y-A*2,W,H,15,Selected?Sea:Rule);
    UI.Round(X+2,Y+2-A*2,W-4,H-4,13,Selected?0xd3ead2:Fresh);
    UI.Good(I,X+W*.5,Y+37-A*3,59+A*5,Dim?.42:1);
    UI.Txt(Goods[I].Label,X+W*.5,Y+76-A*3,17,Ink,1,W-12,1,true);
    if(Personal)
    {
        UI.Icon(Pack,X+18,Y+103-A*3,19);
        UI.Txt(N(Hand),X+38,Y+103-A*3,16,Hand?Sea:Muted,1,38,1,true);
    }
    else
    {
        UI.Icon(Pack,X+16,Y+103-A*3,18);UI.Txt(N(Hand),X+34,Y+103-A*3,15,Hand?Sea:Muted,1,29,1,true);
        UI.Icon(Crate,X+76,Y+103-A*3,18);UI.Txt(N(Depot),X+96,Y+103-A*3,15,Depot?Amber:Muted,1,27,1,true);
    }
    if(Selected){UI.Dot(X+W-14,Y+14-A*2,9,Sea);UI.Txt(TEXT("✓"),X+W-14,Y+14-A*2,13,White,1,15,1,true);}
}
static int SelectItem(TArray<int>& Items,AHarborHUD& UI,int First)
{
    if(Items.IsEmpty())return -1;
    if(!Items.Contains(UI.Captain->Pick))UI.Captain->Pick=Items[First];
    return UI.Captain->Pick;
}
static int FocusItem(TArray<int>& Items,AHarborHUD& UI,int First)
{
    if(Items.IsEmpty())return -1;
    if(!Items.Contains(UI.Captain->Pick))UI.Captain->Pick=Items[First];
    return UI.Captain->Pick;
}
static void Equipment(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;auto& S=P.Game.S;
    const int Costs[]={140,150,130,180,250,580};
    const int Values[]={S.Rod,S.Hoe,S.Boots,S.Lot,S.Equipment,S.Machine};
    const int ToolIcons[]={Harbor::Fish,Hammer,Boat,Pack,Tools,Star};
    const TCHAR* ToolNames[]={TEXT("竹制鱼竿"),TEXT("好锄头"),TEXT("海岸靴"),TEXT("旅行背包"),TEXT("采集工具"),TEXT("生产机械")};
    for(int i=0;i<6;i++)
    {
        const double L=X+36+(i%2)*500,U=Y+132+(i/2)*112;
        const bool Maxed=Values[i]>=3;
        UI.Round(L,U,468,94,18,Maxed?Soft:Fresh);
        UI.Icon(ToolIcons[i],L+53,U+46,56);
        UI.Txt(ToolNames[i],L+100,U+27,21,Ink,0,240,1,true);
        UI.Txt(Maxed?TEXT("已达到最高等级"):FString::Printf(TEXT("等级 %d / 3   ·   升级 %d 元"),Values[i],Costs[i]*(1+Values[i])),L+100,U+59,15,Muted);
        UI.Button(L+337,U+23,111,45,Maxed?TEXT("已满级"):TEXT("升级"),TEXT("Equip"),i,0,Maxed?OnLight:Primary,Tools,!Maxed);
    }
    UI.Txt(TEXT("鱼竿改善渔获，锄头帮助耕作，海岸靴提升行走效率。扩容背包、改良工具，再给工坊装上机械。"),X+37,Y+570,17,Muted,0,970);
}
static void Quantity(AHarborHUD& UI,double X,double Y,int Max)
{
    int Q=FMath::Clamp(UI.Captain->Qty,1,99);
    Max=FMath::Clamp(Max,1,99);
    UI.Txt(TEXT("数量"),X,Y+17,17,Fresh,0,56,1,true);
    UI.Button(X+74,Y,35,34,TEXT("−"),TEXT("Quantity"),0,-1,OnDark,-1,Q>1);
    UI.Txt(N(Q),X+151,Y+17,22,Wheat,1,58,1,true);
    UI.Button(X+187,Y,35,34,TEXT("+"),TEXT("Quantity"),0,1,OnDark,-1,Q<99);
    const int Qs[]={1,5,10};
    for(int I=0;I<3;I++)UI.Button(X+4+I*70,Y+46,62,30,N(Qs[I]),TEXT("Quantity"),Qs[I],0,Q==Qs[I]?Selected:OnDark,-1,true);
    UI.Button(X+216,Y+46,76,30,TEXT("整组"),TEXT("Quantity"),Max,0,OnDark,-1,Max>0);
}
static void Detail(AHarborHUD& UI,int I,double X,double Y,bool Shop,bool Pantry)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    const bool Personal=I>=GrainSeed,IsFood=Food(I),IsSeed=I>=GrainSeed&&I<=MelonSeed;
    const int Hand=S.Pack[I],Stored=L.Stocks[I],Q=FMath::Clamp(P.Qty,1,99);
    UI.Box(X,Y,399,526,22,Dark);
    UI.Mask(7,X+1,Y+3,167,140,Goods[I].Shade,.31);
    UI.Good(I,X+70,Y+67,111);
    UI.Txt(Goods[I].Label,X+135,Y+39,27,Wheat,0,240,1,true);
    UI.Lines(Goods[I].Usage,X+135,Y+77,17,235,Fresh,1.42,2);
    UI.Round(X+23,Y+130,353,45,13,Petrol);
    UI.Icon(Pack,X+47,Y+152,31);UI.Txt(TEXT("随身  ")+N(Hand),X+71,Y+152,17,Fresh,0,117,1,true);
    UI.Icon(Crate,X+215,Y+152,31);UI.Txt(Personal?TEXT("专属口袋"):TEXT("岛仓  ")+N(Stored),X+240,Y+152,17,Fresh,0,126,1,true);
    if(Shop)
    {
        UI.Txt(TEXT("买入  ")+Money(G.Ask(I)),X+27,Y+207,18,Light);
        UI.Txt(TEXT("卖出  ")+Money(G.Price(I)),X+196,Y+207,18,Light);
        int Max=FMath::Max(Stored,Hand);
        if(!Max)Max=FMath::Min(99,S.Wallet/FMath::Max(1,G.Ask(I)));
        Quantity(UI,X+24,Y+240,Max);
        const int Cost=G.Ask(I)*Q,Income=G.Price(I)*Q;
        const bool CanBuy=I!=Pearl&&G.CanHold(I,Q)&&S.Wallet>=Cost;
        const bool CanSell=!Personal&&(Hand>=Q||Stored>=Q);
        FString Hint=I==Pearl?TEXT("珍珠只能通过垂钓或潮池赶海获得。"):!CanBuy?TEXT("余额或背包空间不足。"):TEXT("交易后余额 ")+Money(S.Wallet-Cost);
        HarborTrade::Metric(UI,X+24,Y+333,Heart,TEXT("体力"),S.Energy,S.Vigour(),Coral);
        UI.Txt(Hint,X+199,Y+389,16,CanBuy?Mint:Wheat,1,350);
        UI.Button(X+24,Y+404,167,52,TEXT("买入 ")+Money(Cost),TEXT("Buy"),I,Q,Special,Coin,CanBuy,Hint);
        UI.Button(X+208,Y+404,167,52,TEXT("卖出 ")+Money(Income),(Hand>=Q?FName(TEXT("Sell")):FName(TEXT("SellDepot"))),I,Q,OnDark,-1,CanSell,CanSell?(Hand>=Q?TEXT("出售背包中的物品"):TEXT("出售岛仓中的物品")):TEXT("库存不足"));
        if(Personal&&IsSeed)UI.Button(X+24,Y+471,351,42,S.SelectedSeed==I-GrainSeed?TEXT("当前选中种子"):TEXT("选为当前种子"),TEXT("Seed"),I-GrainSeed,0,OnLight,Shoot,Hand>0);
        return;
    }
    if(IsFood)
    {
        const int Gain=FMath::Min(Restore(I),FMath::Max(0,S.Vigour()-S.Energy));
        UI.Button(X+24,Y+229,351,52,TEXT("食用  ·  体力 +")+N(Gain),TEXT("Eat"),I,0,Primary,Pot,Hand>0&&Gain>0,Hand?TEXT("食用一份"):TEXT("背包没有这份食物"));
    }
    if(IsSeed)UI.Button(X+24,Y+297,351,50,S.SelectedSeed==I-GrainSeed?TEXT("当前选中种子"):TEXT("选为当前种子"),TEXT("Seed"),I-GrainSeed,0,OnLight,Shoot,Hand>0);
    if(!Personal)
    {
        Quantity(UI,X+24,Y+355,FMath::Max(Hand,Stored));
        UI.Button(X+24,Y+465,167,48,TEXT("存入岛仓"),TEXT("Store"),I,Q,OnDark,Crate,Hand>=Q,Hand>=Q?TEXT("从背包存入岛仓"):TEXT("随身库存不足"));
        UI.Button(X+208,Y+465,167,48,TEXT("取入背包"),TEXT("Withdraw"),I,Q,OnDark,Pack,Stored>=Q,Stored>=Q?TEXT("从岛仓取出"):TEXT("岛仓库存不足"));
    }
}
}

using namespace HarborTrade;

void AHarborHUD::TradeScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    const bool Shop=P.Page==EPage::Shop,Pantry=P.Page==EPage::Pantry;
    double X,Y;Frame(X,Y,1148,658,Shop?TEXT("码头集市"):Pantry?TEXT("随身餐盒"):TEXT("背包与岛仓"),Shop?Basket:Pantry?Pot:Pack,Money(S.Wallet));
    if(Shop)HarborTrade::DrawTabs(*this,X+34,Y+108,{TEXT("全部"),TEXT("种子鱼饵"),TEXT("农林"),TEXT("海产"),TEXT("加工")},P.Tab);
    else if(Pantry)HarborTrade::DrawTabs(*this,X+34,Y+108,{TEXT("食物"),TEXT("岛仓"),TEXT("种子鱼饵"),TEXT("背包"),TEXT("全部")},P.Tab);
    else HarborTrade::DrawTabs(*this,X+34,Y+108,{TEXT("背包"),TEXT("岛仓"),TEXT("种子鱼饵"),TEXT("食物"),TEXT("全部")},P.Tab);
    if(Shop)Button(X+880,Y+108,194,42,TEXT("装备升级"),TEXT("Page"),int(EPage::Workshop),0,OnLight,Tools);
    TArray<int> Items;
    for(int I=0;I<CountItems;I++)
    {
        if(Shop)
        {
            if(P.Tab==1&&!Seed(I))continue;
            if(P.Tab==2&&(!Material(I)||SeaGoods(I)))continue;
            if(P.Tab==3&&!SeaGoods(I))continue;
            if(P.Tab==4&&!Finished(I))continue;
        }
        else if(Pantry)
        {
            if(P.Tab==0&&!Food(I))continue;
            if(P.Tab==1&&I>=GrainSeed)continue;
            if(P.Tab==2&&!Seed(I))continue;
            if(P.Tab==3&&(S.Pack[I]<=0))continue;
        }
        else
        {
            if(P.Tab==0&&S.Pack[I]<=0)continue;
            if(P.Tab==1&&I>=GrainSeed)continue;
            if(P.Tab==2&&!Seed(I))continue;
            if(P.Tab==3&&!Food(I))continue;
        }
        Items.Add(I);
    }
    if(Items.IsEmpty()){Icon(Pantry?Pot:Pack,X+380,Y+302,120,.8);Txt(TEXT("这个分类暂时没有物品"),X+380,Y+414,22,Ink,1,430);return;}
    const int Per=15,Total=Items.Num();
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Total-1)/Per));
    const int First=P.Scroll*Per,Last=FMath::Min(First+Per,Total),Selected=FocusItem(Items,*this,First);
    for(int I=First;I<Last;I++)
    {
        int Item=Items[I],Slot=I-First;double Left=X+34+(Slot%5)*133,Top=Y+166+(Slot/5)*127;
        SelectCard(*this,Item,Left,Top,123,117,Selected==Item,!Shop&&!S.Pack[Item]&&!L.Stocks[Item],S.Pack[Item],L.Stocks[Item],Item>=GrainSeed);
    }
    if(Total>Per)Paging(X+34,Y+558,255,Total,Per);
    Txt(TEXT("共 ")+N(Total)+TEXT(" 种"),X+347,Y+570,16,Muted);
    PageButton(X+34,Y+596,194,43,Shop?TEXT("背包岛仓"):TEXT("去集市"),Shop?EPage::Stocks:EPage::Shop,Shop?Pack:Basket);
    PageButton(X+248,Y+596,194,43,TEXT("制作工坊"),EPage::Workshop,Pot);
    PageButton(X+462,Y+596,194,43,TEXT("返回岛上"),EPage::Play,Helm);
    HarborTrade::Detail(*this,Selected,X+713,Y+108,Shop,Pantry);
}

void AHarborHUD::WorkshopScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;Frame(X,Y,1148,684,TEXT("制作与工具工坊"),Tools,TEXT("原料取自背包  ·  每批手作 20 分钟"));
    Tabs(X+34,Y+108,646,{TEXT("制作配方"),TEXT("工具升级")});
    PageButton(X+837,Y+108,278,42,TEXT("整理背包与原料"),EPage::Stocks,Pack,OnLight);
    if(P.Tab==1){HarborTrade::Equipment(*this,X,Y);PageButton(X+35,Y+615,195,43,TEXT("返回岛上"),EPage::Play,Helm);return;}
    const int Total=RecipeCount,Per=8;
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Total-1)/Per));
    P.Pick=FMath::Clamp(P.Pick,0,Total-1);
    for(int I=0;I<Per&&I+P.Scroll*Per<Total;I++)
    {
        int Index=I+P.Scroll*Per;auto& R=Recipes[Index];
        double Left=X+34+(I%2)*333,Top=Y+171+(I/2)*99;
        bool HasA=S.Pack[R.A]>=R.NA,HasB=R.B<0||S.Pack[R.B]>=R.NB;
        bool HasBuilding=L.Built(R.Kind)>0||(R.Kind==Kitchen&&Index>=12);
        bool Ready=HasA&&HasB&&HasBuilding;
        double Hovered=Hover(Left,Top,315,86,TEXT("Select"),Index,0,TEXT("查看配方与原料"));
        Round(Left,Top-Hovered*2,315,86,16,Index==P.Pick?Sea:Rule);
        Round(Left+1.5,Top+1.5-Hovered*2,312,83,14.5,Index==P.Pick?0xd3ead2:Fresh);
        Good(R.Out,Left+43,Top+42-Hovered*2,60,HasBuilding?1:.58);
        Txt(Goods[R.Out].Label,Left+85,Top+25-Hovered*2,21,Ink,0,172,1,true);
        Txt(FString(TEXT("每批 "))+N(R.Qty)+TEXT(" 份"),Left+85,Top+55-Hovered*2,15,Muted,0,129);
        Chip(Left+221,Top+42,78,Ready?TEXT("可制作"):!HasBuilding?TEXT("缺工坊"):TEXT("缺原料"),Ready?Leaf:Soft,Ready?Sea:Muted,26);
        if(Index==P.Pick){Dot(Left+293,Top+15-Hovered*2,7,Sea);Txt(TEXT("✓"),Left+293,Top+15-Hovered*2,11,Fresh,1,13);}
    }
    Paging(X+34,Y+591,300,Total,Per);
    Txt(TEXT("自动工坊从岛仓取料，手作从背包取料。"),X+35,Y+650,16,Muted,0,660);
    const auto& R=Recipes[P.Pick];
    const bool HomeRecipe=R.Kind==Kitchen&&P.Pick>=12;
    const bool Facility=HomeRecipe||L.Built(R.Kind)>0;
    const bool EnoughA=S.Pack[R.A]>=R.NA,EnoughB=R.B<0||S.Pack[R.B]>=R.NB;
    const bool Room=S.BagSize()-R.NA-R.NB+R.Qty<=S.StockMax();
    const bool Time=S.Minute+20<=Dusk;
    const bool Can=Facility&&EnoughA&&EnoughB&&Room&&Time&&S.Energy>=G.EnergyCost(5)&&!S.Insolvent;
    double A=X+713,U=Y+166;
    Box(A,U,401,487,21,Dark);
    Mask(7,A+1,U+1,180,155,Goods[R.Out].Shade,.32);
    Good(R.Out,A+72,U+64,105);
    Txt(Goods[R.Out].Label,A+140,U+38,27,Wheat,0,230,1,true);
    Lines(Goods[R.Out].Usage,A+140,U+78,17,230,Paper,1.45,2);
    Txt(TEXT("原料清单"),A+24,U+140,18,Mint,0,330,1,true);
    auto Ingredient=[&](int Item,int Amount,double Row)
    {
        if(Item<0)return;
        Round(A+21,Row,359,55,13,Petrol);
        Good(Item,A+47,Row+27,42);
        Txt(Goods[Item].Label,A+77,Row+18,19,Fresh,0,150,1,true);
        Txt(TEXT("背包 ")+N(S.Pack[Item])+TEXT("  /  需要 ")+N(Amount),A+77,Row+41,14,S.Pack[Item]>=Amount?Mint:Wheat,0,240);
        const int Needed=FMath::Max(0,Amount-S.Pack[Item]);
        const bool Take=L.Stocks[Item]>=Needed&&Needed>0&&G.CanHold(Item,Needed);
        Button(A+275,Row+10,92,34,S.Pack[Item]>=Amount?TEXT("已备齐"):TEXT("补原料"),TEXT("Withdraw"),Item,Needed,S.Pack[Item]>=Amount?SoftDark:OnDark,-1,S.Pack[Item]<Amount&&Take);
    };
    Ingredient(R.A,R.NA,U+160);
    if(R.B>=0)Ingredient(R.B,R.NB,U+224);
    else
    {
        Round(A+21,U+224,359,55,13,Petrol,.64);
        Txt(TEXT("这份配方只需要一种原料"),A+199,U+251,17,Mint,1,330);
    }
    Drawing(R.Kind,A+56,U+332,73,.95);
    Txt(HomeRecipe?TEXT("随身炊具"):Plans[R.Kind].Label,A+104,U+313,19,Fresh,0,263,1,true);
    Txt(Facility?HomeRecipe?TEXT("无需额外建造工坊"):TEXT("本岛工坊已备好"):TEXT("需要先委托工班建成"),A+104,U+344,16,Facility?Mint:Wheat,0,263);
    FString Why=!Facility?TEXT("先建好对应工坊"):!EnoughA||!EnoughB?TEXT("把缺少的原料放进背包"):!Room?TEXT("背包需要留出成品空间"):!Time?TEXT("今晚时间不足，明早再做"):S.Energy<G.EnergyCost(5)?TEXT("先吃些东西补充体力"):S.Insolvent?TEXT("先处理岛屿的经营赤字"):TEXT("完成后，成品放进随身背包");
    Txt(Why,A+200,U+383,17,Can?Mint:Wheat,1,354);
    Button(A+22,U+406,357,53,Can?TEXT("亲手制作  ")+N(R.Qty)+TEXT(" 份"):TEXT("暂时无法制作"),TEXT("Make"),P.Pick,0,Can?Special:OnDark,Pot,Can,Why);
    Txt(TEXT("耗时 20 分钟   ·   体力 −")+N(G.EnergyCost(5)),A+200,U+475,15,Mint,1,350);
}
