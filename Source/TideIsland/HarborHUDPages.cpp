#include "HarborHUD.h"
#include "IslandCaptain.h"
#include "IslandSound.h"
#include "TideIsland.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"

using namespace Tide;
namespace
{
FString Pad(const FString& S,int Max){if(S.Len()<=Max)return S;return S.Left(Max-1)+TEXT("…");}
}
static void DrawStandardPage(AHarborHUD* HUD,AIslandCaptain* P,float W,float H)
{
    using namespace Tide;
    if(!HUD||!P)return;
}
void AHarborHUD::BuildScreen()
{
    auto& P=*OwnerPawn;auto& G=P.Game;
    const float X=38,Y=133,WW=W-76,HH=H-225;
    Panel(20,16,W-40,97,Ink);
    Text(TEXT("规划与建设"),42,31,22,Paper);
    Text(TEXT("道路、住宅、产业与公共设施共同构成岛屿社区。"),43,69,14,Muted);
    Button(W-235,31,186,52,TEXT("返回岛屿  Esc"),TEXT("Page"),int(EPage::Play),0,true);
    Panel(X,Y,WW,HH,Ink);
    Text(TEXT("选择施工图纸"),X+19,Y+18,16,Gold);
    const int PageCount=(Tide::CountKinds+29)/30;
    const int Page=FMath::Clamp(P.Scroll,0,PageCount-1);
    Text(FString::Printf(TEXT("现有资金 %d 元   ·   第 %d / %d 页"),G.S.Wallet,Page+1,PageCount),X+WW-330,Y+18,15,Paper);
    const float GridX=X+19,GridY=Y+66,Column=(WW-52)/3;
    const int First=Page*30,Last=FMath::Min<int>(static_cast<int>(Tide::CountKinds),First+30);
    for(int i=First;i<Last;i++)
    {
        const int Local=i-First,Row=Local/3,Col=Local%3;
        const float BX=GridX+Col*Column,BY=GridY+Row*57;
        const auto& D=Tide::Plans[i];
        const FString Label=FString::Printf(TEXT("%s     %d 元"),D.Label,D.Cost);
        const bool Affordable=G.S.Wallet>=D.Cost;
        Button(BX,BY,Column-12,48,Label,TEXT("Build"),i,0,i==P.Plan,Affordable);
        const TCHAR* Category=D.Group==0?TEXT("公共 / 交通"):D.Group==1?TEXT("社区 / 服务"):D.Group==2?TEXT("农业 / 资源"):D.Group==3?TEXT("加工 / 工业"):TEXT("旅游 / 海岸");
        Text(Category,BX+13,BY+31,11,Affordable?Muted:FLinearColor(.5f,.34f,.31f));
    }
    Button(X+19,Y+HH-58,105,39,TEXT("上一页"),TEXT("Scroll"),-1,0,false,Page>0);
    Button(X+137,Y+HH-58,105,39,TEXT("下一页"),TEXT("Scroll"),1,0,false,Page+1<PageCount);
    Text(TEXT("点击地面预览，E 落位。Q/R 切换，Z/C 转向，Delete 拆除。"),X+270,Y+HH-48,14,Paper);
    Text(FString::Printf(TEXT("风格 %s   ·   最多消耗 3 木料 + 2 石料   ·   道路可降低运输成本"),Tide::Styles[P.Style%Tide::CountStyles]),X+20,Y+HH-82,13,Muted);
    Button(X+WW-254,Y+HH-57,229,43,TEXT("区域规划 / 分区折扣"),TEXT("Page"),int(EPage::Plan),0);
}
void AHarborHUD::ProjectScreen()
{
    auto& P=*OwnerPawn;auto* B=P.Game.Here().ById(P.Focus);
    Panel(45,100,W-90,H-175,Ink);
    Text(TEXT("设施详情"),72,128,23,Paper);
    if(!B){Text(TEXT("设施已不存在"),75,195,16,Muted);Button(W-190,32,150,46,TEXT("返回"),TEXT("Page"),int(EPage::Play));return;}
    Text(Plans[B->Kind].Label,74,190,31,Gold);
    Text(Plans[B->Kind].Info,76,242,17,Paper);
    Text(FString::Printf(TEXT("等级 %d    岗位 %d/%d    施工 %d 小时"),B->Level,B->Jobs,B->JobSlots(),B->Hours),76,292,16,Muted);
    Text(FString::Printf(TEXT("库存/日维护 %d    运输路线 %s    周边地价 %d"),B->Output,B->Route>=0?TEXT("已接入"):TEXT("尚未接入"),P.Game.Here().Value(B->Cell)*4),76,329,16,Muted);
    float X=77,Y=397;
    if(B->Hours==0)
    {
        Button(X,Y,200,52,TEXT("升级设施"),TEXT("Upgrade"),B->Id);
        Button(X+216,Y,200,52,B->Online?TEXT("暂停营业"):TEXT("恢复营业"),TEXT("Toggle"),B->Id);
        Button(X+432,Y,200,52,TEXT("减少岗位"),TEXT("Jobs"),B->Id,-1);
        Button(X+648,Y,200,52,TEXT("增加岗位"),TEXT("Jobs"),B->Id,1);
        Button(X,Y+75,200,52,TEXT("出售 / 拆除"),TEXT("Confirm"),3,B->Id);
    }
    else Text(TEXT("工班正在进行施工。道路连通后的项目会优先完成。"),78,Y+12,15,Paper);
    Button(W-205,H-105,160,48,TEXT("返回岛屿"),TEXT("Page"),int(EPage::Play));
}
void AHarborHUD::CitizenScreen()
{
    auto& P=*OwnerPawn;auto& L=P.Game.Here();auto* R=L.Person(P.Focus);
    Panel(45,100,W-90,H-175,Ink);
    Text(R?R->Name:TEXT("岛民"),74,127,27,Paper);
    if(R)
    {
        Text(FString::Printf(TEXT("%d 岁  ·  %s  ·  %s"),R->Age,R->Work&&L.ById(R->Work)?Plans[L.ById(R->Work)->Kind].Label:TEXT("岛上居民"),Traits[R->Trait]),76,190,18,Gold);
        Text(FString::Printf(TEXT("幸福 %d   好感 %d   技能 %d   口粮 %d"),R->Mood,R->Affinity,R->Skill,R->Hunger),76,228,15,Paper);
        Text(R->Thought.IsEmpty()?ResidentLines[(R->Id+P.Game.S.Day)%12]:R->Thought,76,271,16,Muted);
        Button(76,346,218,55,TEXT("聊聊天"),TEXT("Chat"),R->Id);
        Button(312,346,218,55,FString::Printf(TEXT("送礼：%s"),Goods[R->Wish].Label),TEXT("Gift"),R->Id);
        auto* Home=L.ById(R->Home);
        if(Home)Text(FString::Printf(TEXT("住所  ·  %s  ·  入住 %d/%d"),Plans[Home->Kind].Label,L.Occupants(Home->Id),Home->Capacity()),76,446,16,Paper);
    }
    Text(TEXT("居民会按日程独立工作、消费、结交朋友和搬家。"),76,520,15,Muted);
    Button(W-205,H-105,160,48,TEXT("返回岛屿"),TEXT("Page"),int(EPage::Play));
}
void AHarborHUD::MapScreen()
{
    auto& P=*OwnerPawn;auto& S=P.Game.S;
    Panel(42,85,W-84,H-143,Ink);
    Text(TEXT("海图与群岛"),68,109,24,Paper);
    Button(W-210,27,165,43,TEXT("返回  Esc"),TEXT("Page"),int(EPage::Play));
    for(int i=0;i<Islands;i++)
    {
        float X=76+i*294,Y=176;
        bool Owned=S.Lands[i].Owned;
        Card(X,Y,270,206,Tide::Isle[i],IslandIntro[i],Owned?Green:Muted);
        Text(FString::Printf(TEXT("人口 %d   清洁 %d   地价 %d"),S.Lands[i].People.Num(),S.Lands[i].Clean,S.Lands[i].AveragePrice({1,1})),X+15,Y+111,13,Paper);
        Text(FString::Printf(TEXT("主季节：%s    港口 %s"),Season[(S.Day/14+i)%4],Owned?TEXT("开放"):TEXT("待开通")),X+15,Y+145,13,Muted);
        Button(X+14,Y+165,240,31,Owned?TEXT("前往岛屿"):FString::Printf(TEXT("开通航线  %d 元"),P.Game.Permit(i)),Owned?TEXT("Travel"):TEXT("Travel"),i,0,i==S.Local||Owned,S.Lands[0].Built(Station)>0||i==0);
    }
    Text(TEXT("三座岛风土各异。建好渡轮站后，可开拓南方果林与北岸浅滩。"),76,H-120,16,Paper);
}
void AHarborHUD::OrderScreen()
{
    auto& P=*OwnerPawn;auto& S=P.Game.S;auto& L=P.Game.Here();
    Panel(44,88,W-88,H-145,Ink);
    Text(P.Page==EPage::Shop?TEXT("岛市与贸易"):TEXT("商会订单"),70,112,23,Paper);
    Text(FString::Printf(TEXT("现银 %s    岛仓 %d/%d"),*Cash(S.Wallet),L.StockTotal(),L.StockCap()),W-438,121,15,Gold);
    Button(W-213,30,166,43,TEXT("返回岛屿"),TEXT("Page"),int(EPage::Play));
    if(P.Page==EPage::Shop)
    {
        auto G0={Grain,Carrot,Tomato,Fish,Berry,Timber,Rock,Bread};
        int Row=0;for(int I:G0)
        {
            float Y=174+Row*56;
            Text(FString::Printf(TEXT("%s  ·  %d 元  ·  随身 %d  ·  岛仓 %d"),Goods[I].Label,P.Game.Price(I),S.Pack[I],L.Stocks[I]),76,Y+9,15,Paper);
            Button(W-390,Y,125,41,TEXT("+ 1"),TEXT("Buy"),I,1,true,S.Wallet>=P.Game.Ask(I));
            Button(W-254,Y,173,41,TEXT("售出随身 ×3"),TEXT("Sell"),I,FMath::Min(3,S.Pack[I]),false,S.Pack[I]>0);
            ++Row;
        }
    }
    else
    {
        if(S.Orders.IsEmpty())Text(TEXT("今日没有待交货单。"),76,187,17,Muted);
        for(int i=0;i<S.Orders.Num();i++)
        {
            const auto& O=S.Orders[i];float Y=170+i*85;
            FString D=FString::Printf(TEXT("%s 要 %s ×%d  ·  付款 %d  ·  %d 天后截止"),*O.Who,Goods[O.Good].Label,O.Qty,O.Pay,O.Due-S.Day);
            Card(76,Y,768,69,TEXT("商会来信"),D,Gold);
            Button(865,Y+11,201,48,TEXT("核对并交付"),TEXT("Deliver"),i,0,S.Pack[O.Good]>=O.Qty);
        }
        Button(76,H-154,180,43,TEXT("货运预约"),TEXT("Page"),int(EPage::Customs));
    }
    Button(76,H-100,164,43,TEXT("市场"),TEXT("Page"),int(EPage::Shop));
    Button(250,H-100,164,43,TEXT("岛仓"),TEXT("Page"),int(EPage::Stocks));
}
void AHarborHUD::FinanceScreen()
{
    auto& P=*OwnerPawn;auto& S=P.Game.S;
    Panel(47,91,W-94,H-145,Ink);
    Text(TEXT("财务与现金流"),72,120,25,Paper);
    Text(FString::Printf(TEXT("账户余额  %s 元"),*Cash(S.Wallet)),75,186,22,Gold);
    Text(FString::Printf(TEXT("贷款余额  %s 元   ·   信用额度 %s   ·   今日利息 %d 元"),*Cash(S.Debt),*Cash(P.Game.Limit()),P.Game.InterestDue()),76,230,16,Muted);
    Text(FString::Printf(TEXT("负资产提醒：连续赤字 %d 天  ·  危机保护 %d 天"),S.Negative,S.Grace),76,268,15,Paper);
    Button(76,324,260,58,TEXT("申请小额周转"),TEXT("Bank"),0,0,true,S.Debt<P.Game.Limit());
    Button(353,324,250,58,TEXT("偿还贷款本金"),TEXT("Bank"),1,0,false,S.Wallet>0&&S.Debt>0);
    Button(621,324,250,58,TEXT("一次性还清"),TEXT("Bank"),3,0,false,S.Wallet>0&&S.Debt>0);
    Button(76,400,260,58,TEXT("重组债务"),TEXT("Bank"),2,0,false,S.Restructure==0&&S.Wallet<0);
    Text(TEXT("平稳经营的小窍门"),76,500,17,Gold);
    Text(TEXT("暂停维护昂贵而空置的工坊，恢复材料供应后再开工。房租、游客消费和每日生产都会自动计入现金流。"),76,538,16,Paper);
    Button(W-202,H-106,156,46,TEXT("返回岛屿"),TEXT("Page"),int(EPage::Play));
}
void AHarborHUD::StockScreen()
{
    auto& P=*OwnerPawn;auto& L=P.Game.Here();auto& S=P.Game.S;
    Panel(44,89,W-88,H-145,Ink);
    Text(TEXT("岛仓与库存"),73,117,25,Paper);
    Text(FString::Printf(TEXT("岛仓容量  %d / %d"),L.StockTotal(),L.StockCap()),W-390,123,16,Gold);
    Button(W-210,29,165,44,TEXT("返回岛屿"),TEXT("Page"),int(EPage::Play));
    int Items[]={Grain,Carrot,Tomato,Cotton,Pumpkin,Melon,Fish,Crab,Timber,Rock,Bread,Flour};
    for(int n=0;n<12;n++)
    {
        int I=Items[n];float X=74+(n%3)*356,Y=171+(n/3)*75;
        Text(FString::Printf(TEXT("%s   %d  /  随身 %d"),Goods[I].Label,L.Stocks[I],S.Pack[I]),X,Y+8,15,Paper);
        Button(X+207,Y,62,38,TEXT("存"),TEXT("WarehouseIn"),I,FMath::Min(5,S.Pack[I]),false,S.Pack[I]>0);
        Button(X+276,Y,62,38,TEXT("取"),TEXT("WarehouseOut"),I,FMath::Min(5,L.Stocks[I]),false,L.Stocks[I]>0);
    }
    Button(74,H-115,210,45,TEXT("打开市场"),TEXT("Page"),int(EPage::Shop));
    Button(296,H-115,210,45,TEXT("经营复盘"),TEXT("Page"),int(EPage::Finance));
}
void AHarborHUD::JournalScreen()
{
    auto& P=*OwnerPawn;auto& S=P.Game.S;
    Panel(48,80,W-96,H-130,Ink);
    Text(TEXT("岛屿年鉴"),75,103,24,Paper);
    Button(W-214,28,166,44,TEXT("返回村庄"),TEXT("Page"),int(EPage::Play));
    float X=76,Y=164;
    Text(TEXT("来信与故事"),X,Y,18,Gold);
    if(S.Chapter<StoryCount)
    {
        Text(Chapters[S.Chapter].Name,X,Y+43,20,Paper);
        Text(Chapters[S.Chapter].Letter,X,Y+80,15,Muted);
        Text(Chapters[S.Chapter].Goal,X,Y+126,15,Paper);
        Panel(X,Y+166,500,10,FLinearColor(.18,.29,.29));Panel(X,Y+166,5*P.Game.Objective(),10,Green);
        if(P.Game.Objective()>=100)Button(X,Y+189,212,41,FString::Printf(TEXT("领取 %d 元建设金"),Chapters[S.Chapter].Reward),TEXT("Chapter"),0,0,true);
    }
    else Text(TEXT("所有篇章都已完成。岛屿故事继续由居民共同书写。"),X,Y+43,16,Paper);
    Text(TEXT("最近的岛上记录"),X,Y+255,17,Gold);
    for(int i=0;i<FMath::Min(5,S.Chronicle.Num());i++)Text(S.Chronicle[i],X,Y+291+i*29,13,Muted);
    Text(FString::Printf(TEXT("累计交易 %d 元  ·  作物 %d  ·  访客 %d  ·  交友 %d  ·  远洋货运 %d"),S.TotalSold,S.TotalHarvest,S.TotalVisitors,S.TotalFriends,S.TotalShipped),X,Y+455,14,Paper);
}
void AHarborHUD::EventScreen()
{
    auto& P=*OwnerPawn;auto& S=P.Game.S;
    if(S.Event<0){P.Show(EPage::Play);GameScreen();return;}
    const auto& E=EventsList[S.Event];
    Panel(W*.5-349,H*.5-246,698,492,Ink);
    Text(TEXT("岛民提案"),W*.5-315,H*.5-212,14,Gold);
    Text(E.Title,W*.5-315,H*.5-165,26,Paper);
    Text(E.Letter,W*.5-315,H*.5-111,16,Muted);
    Button(W*.5-312,H*.5+13,282,89,E.Option1,TEXT("Respond"),0,0,true,S.Wallet>=E.Cost);
    Button(W*.5+23,H*.5+13,282,89,E.Option2,TEXT("Respond"),1,0,false);
    Text(FString::Printf(TEXT("所需预算  %d 元   ·   当前余额 %d 元"),E.Cost,S.Wallet),W*.5-305,H*.5+146,14,Gold);
    Text(TEXT("决定会写入岛屿年鉴，随后回到日常经营。"),W*.5-305,H*.5+186,13,Muted);
}



