#include "IslandSim.h"
namespace Tide
{
int FSim::Objective()const
{
    const auto& L=S.Lands[0];
    switch(S.Chapter)
    {
        case 0:return int(S.TotalHarvest>0)*50+int(S.TotalTalk>0)*50;
        case 1:return FMath::Min(50,S.TotalSold)+FMath::Min(2,S.TotalRoad)*25;
        case 2:return int(L.Built(Mill)>0)*25+int(L.Built(Bakery)>0)*25+FMath::Min(4,S.TotalBaked)*50/4;
        case 3:return FMath::Min(16,S.Population())*50/16+FMath::Min(2,S.Completed)*25;
        case 4:return int(L.Built(Inn)+L.Built(Camp)>0)*40+FMath::Min(20,S.TotalVisitors)*3;
        case 5:return int(L.Built(Station)>0)*50+int(S.Owned()>1)*50;
        case 6:return int(S.Owned()==3)*50+FMath::Min(20,S.TotalShipped)*50/20;
        case 7:return int(L.Built(Beacon)>0)*25+int(S.Population()>=40)*25+int(S.Fame>=70)*25+int(L.Happy()>=70)*25;
        default:return 100;
    }
}
bool FSim::ChapterReward()
{
    if(S.Chapter>=StoryCount)return Fail(TEXT("岛屿已进入自由发展阶段"));
    if(Objective()<100)return Fail(TEXT("还有些工作没完成，看看来信里的目标"));
    auto& StoryData=Chapters[S.Chapter++];
    Change(Grants,StoryData.Reward);
    Award(48,6);
    Log(FString::Printf(TEXT("完成「%s」，获得 %d 元建设金。"),StoryData.Name,StoryData.Reward),true);
    Finale=S.Chapter==StoryCount;
    Report(FString::Printf(TEXT("收到建设金 %d 元  ·  声望 +6"),StoryData.Reward));
    CheckBadges();return true;
}
int FSim::MedalProgress(int Index)const
{
    int crops=0;for(int i=0;i<6;i++)crops+=S.Outcome[i];
    int N[]={S.TotalHarvest,S.TotalHarvest,S.TotalFish,S.TotalRoad,S.TotalFriends,S.Population(),S.TotalShipped,int(S.Lands[0].Built(Beacon)>0&&S.Fame>=80),
        crops,S.Outcome[6],S.TotalBaked,S.TotalVisitors,S.TotalClean,S.TotalUpgrades,S.Day-1,S.Chapter};
    return Index>=0&&Index<UE_ARRAY_COUNT(N)?N[Index]:0;
}
void FSim::CheckBadges()
{
    for(int i=0;i<BadgeCount;i++)if(!S.Medals[i]&&MedalProgress(i)>=Badges[i].Goal)
    {
        S.Medals[i]=S.Day;
        Award(20,1);
        Log(FString::Printf(TEXT("新勋章「%s」  ·  %s"),Badges[i].Title,Badges[i].Desc),true);
    }
}
bool FSim::Respond(int Choice)
{
    if(S.Event<0||S.Event>=EventCount||Choice<0||Choice>1)return Fail(TEXT("没有待议提案"));
    auto& E=EventsList[S.Event];
    bool A=Choice==0;
    if(A&&!CanPay(E.Cost))return false;
    if(A)Change(Events,-E.Cost);
    auto& L=Here();
    auto Happy=[&](int V){ for(auto& R:L.People)R.Mood=FMath::Min(100,R.Mood+V); };
    switch(S.Event)
    {
    case 0:if(A)S.Resilience=2;break;
    case 1:if(A)L.Promotion+=3;else Happy(4);break;
    case 2:if(A){L.Waste=FMath::Max(0,L.Waste-30);L.Clean=FMath::Min(100,L.Clean+22);}else S.Energy=FMath::Min(S.Vigour(),S.Energy+25);break;
    case 3:if(A){for(auto& R:L.People)if(R.Adult())R.Balance+=75;}else Pickup(Timber,3,L);break;
    case 4:Award(0,A?6:1);break;
    case 5:if(A)Happy(8);else Pickup(Bread,2,L);break;
    case 6:if(A)Award(0,4);else{L.Promotion+=3;L.Waste=FMath::Min(100,L.Waste+8);}break;
    case 7:if(A){for(auto& R:L.People)if(R.Adult())R.Skill=FMath::Min(10,R.Skill+1);}else Award(0,2);break;
    default:break;
    }
    Log(FString::Printf(TEXT("%s  ·  %s"),E.Title,A?E.Option1:E.Option2),true);
    S.Event=-1;NewEvent=false;Award(9);
    Report(TEXT("决定已记入岛屿年鉴"));return true;
}
FString FSim::Tips()const
{
    auto& L=Here();
    if(S.Wallet<0)return TEXT("先卖出存货或申请贷款。连续赤字会导致经营失败。");
    if(L.Thirst)return TEXT("供水吃紧，在建造的基础设施里选择集水塔。");
    if(L.Demand>L.Power)return TEXT("电力紧张，修建风力机，或暂停低优先级生产。");
    if(L.Waste>34)return TEXT("垃圾增加了。建造回收站或切换生态政策。");
    if(S.Energy<18)return TEXT("按 I 打开背包，吃点面包或山莓补充体力。");
    if(S.BagSize()>=S.StockMax()-4)return TEXT("背包快满了。向岛仓转存，或按 M 售出物资。");
    if(Forecast(S.Day+1)==Gale)return TEXT("明天有大风，防风林和灯塔能减少维修费。");
    if(S.Chapter<StoryCount&&Objective()>=100)return TEXT("本章已完成，打开岛屿手记领取建设金。");
    if(!S.TotalHarvest)return TEXT("金黄色的小麦已成熟，点击田地就会走过去收割。");
    if(!S.TotalTalk)return TEXT("点击一个居民，走近以后和他打声招呼。");
    if(!S.TotalRoad)return TEXT("按 B 进入规划，选择石板路，再点击相邻空地。");
    if(S.Chapter==2)return TEXT("合作农场的麦子会送到岛仓。12 点磨粉，15 点烤面包。");
    return Low()?TEXT("正在退潮！海边潮池里能捡贝壳，偶尔还会有珍珠。"):TEXT("海岛每天 22 点结算。按 T 可快进一小时。");
}
}


