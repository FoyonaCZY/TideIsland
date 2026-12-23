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
    if(Finale)RefreshCommissions();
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
    if(S.Insolvent)return S.Restructure?TEXT("经营已暂停。出售背包或岛仓存货，让现金回到零以上后可继续经营。"):TEXT("经营已暂停。银行可提供一次债务重组和四天免息期，先保留能赚钱的产业。");
    if(S.Chapter<StoryCount&&Objective()>=100)return TEXT("本章已完成，打开岛屿手记领取建设金，再安排下一笔投资。");
    if(S.Wallet<0)return S.Debt<Limit()?TEXT("现金已经赤字。先交付现成订单、出售库存或借一笔周转款，避免连续亏空。"):TEXT("贷款已接近额度。先出售库存，暂停低效设施的工资和维护支出。");
    if(L.Thirst)return TEXT("供水吃紧，在建造的基础设施里选择公共水井。");
    if(L.Demand>L.Power)return TEXT("电力紧张，修建风力机，或暂停低优先级生产。");
    if(L.Waste>34)return TEXT("垃圾增加了。建造回收站或切换生态政策。");
    if(S.Energy<18)return TEXT("按 I 打开背包，吃点面包或山莓补充体力。");
    if(S.BagSize()>=S.StockMax()-4)return TEXT("背包快满了。向岛仓转存，或按 M 售出物资。");
    if(S.Chapter>=3&&L.ImmigrantVacancy()==0&&L.People.Num()<40)
        return L.FamilyReservations()>0?TEXT("空床里有家人为新成员留的位置。再建一处公共小屋，才能接纳新的移民。"):TEXT("公共住房已经住满，私人房产不会安排陌生住户。扩建住区，也给分住的家人留出团聚空间。");
    for(const auto& Person:L.People)if(Person.ActiveStoryId)
        return FString::Printf(TEXT("%s有个小心愿「%s」。走近聊聊，看看要带什么；个人心愿没有期限。"),*Person.Name,*StoryTitle(Person));
    if(Forecast(S.Day+1)==Gale)return TEXT("明天有大风，防风林和灯塔能减少维修费。");
    if(!S.TotalHarvest)return TEXT("金黄色的小麦已成熟，点击田地就会走过去收割。");
    if(!S.TotalTalk)return TEXT("点击一个居民，走近以后和他打声招呼。");
    if(S.Chapter==1)
        return S.TotalSold<50?TEXT("把一部分收成拿去市场出售，或交付商会订单，累计收入达到 50 元。"):TEXT("按 B 进入规划，在现有道路旁铺两格石板路。完工后可领取本章建设金。");
    if(S.Chapter==2)
    {
        auto& Main=S.Lands[0];
        auto Underway=[&](int Kind){return Main.Places.ContainsByPredicate([&](const auto& Place){return Place.Kind==Kind&&Place.Hours>0;});};
        if(!Main.Built(Mill))return Underway(Mill)?TEXT("磨坊正在施工，工班每小时推进。先收庄稼、交订单，完工后留足岛仓里的小麦。"):TEXT("先委托建造风车磨坊。它每天 12 点从岛仓取 3 小麦，磨出 2 面粉。");
        if(!Main.Built(Bakery))return Underway(Bakery)?TEXT("面包房正在施工。先把磨出的面粉留在岛仓，烤炉完工后的 15 点会开始生产。"):TEXT("接着建造面包房。把它靠近仓库，磨坊的面粉才来得及送到烤炉边。");
        return TEXT("面粉须先由货车送达岛仓。面包房每天 15 点开工，手作一批则需要 20 分钟。");
    }
    if(S.Chapter==3)return S.Population()<16?TEXT("常住人口目标为 16 人。原有小屋只能住 15 人，再建一座小屋并照顾好饮食和供水。"):TEXT("在商会完成两笔订单。交货会先取背包，再取岛仓，按报价一次性到账。");
    if(S.Chapter==4)return S.Lands[0].Built(Inn)+S.Lands[0].Built(Camp)==0?TEXT("主岛建一处露营地或民宿，开始接待过夜旅客。林地和公园能吸引更多人。"):TEXT("累计接待 20 人次游客即可完成本章。准备口粮、保持海岸整洁，等清晨的班船靠岸。");
    if(S.Chapter==5)return !S.Lands[0].Built(Station)?TEXT("在主岛岸边建渡轮站。除施工款外，先留出 1200 元用于青柑屿的首次开航。"):TEXT("前往青柑屿首次开航需要 1200 元，每程航行 30 分钟。出发前给主岛留一些周转现金。");
    if(S.Chapter==6)
    {
        if(S.Owned()<3)return TEXT("白礁岛首次开航需要 1650 元。三座岛各有独立仓库和收支，先稳住现有产业再扩张。");
        return S.Cargo.IsEmpty()?TEXT("在航运页把富余商品发往另一座岛，累计送达 20 件。目的岛要留出卸货仓位。"):TEXT("货物正在途中，送达才计入目标。大风会延迟无防护的海运，灯塔可以守护出发港。");
    }
    if(S.Chapter==7)
    {
        if(!S.Lands[0].Built(Beacon))return TEXT("在主岛海岸点亮灯塔，保护远航货轮，也给旅客一个值得驻足的地方。");
        if(S.Population()<40)return TEXT("三岛常住人口合计需要 40 人。增加小屋和岗位，再检查淡水、食物与通勤。");
        if(S.Fame<70)return TEXT("声望还需达到 70。完成订单、结交居民、照顾海岸，新的勋章也会带来声望。");
        return TEXT("让主岛平均幸福达到 70。查看居民的想法，优先解决饥饿、缺水和过长的通勤。");
    }
    for(const auto& Commission:S.Commissions)if(CommissionState(Commission,S.Day)==ECommissionState::Ready)
        return TEXT("有一份岛屿委托已经完成，去岛屿手记领取酬谢。完成的酬谢会为你保留。");
    if(S.Season()==3&&L.Built(Orchard))return TEXT("冬季果园休养，收成降到平时的约三分之二。留意口粮库存，萝卜和温室能接上供应。");
    if(S.Season()==1&&L.Built(Greenhouse))return TEXT("夏季温室每级额外消耗 2 份淡水。提前检查公共水井，别让热浪打断采收。");
    if(!S.Commissions.IsEmpty())return TEXT("岛屿委托每七天更新，过期不扣款。选择适合自己的目标，经营结余不包含补贴和借款。");
    return Low()?TEXT("正在退潮！海边潮池里能捡贝壳，偶尔还会有珍珠。"):TEXT("海岛每天 22 点结算。按 T 可快进一小时。");
}
}


