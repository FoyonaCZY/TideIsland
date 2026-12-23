#include "HarborHUD.h"

using namespace Harbor;

namespace HarborCivic
{
struct FGoalLine
{
    FString Label;
    int Value;
    int Target;
};

static TArray<FGoalLine> Goals(const Tide::FSim& G)
{
    const auto& S=G.S;
    const auto& L=S.Lands[0];
    switch(S.Chapter)
    {
    case 0:return {{TEXT("收下第一份庄稼"),S.TotalHarvest,1},{TEXT("与邻居聊一次天"),S.TotalTalk,1}};
    case 1:return {{TEXT("累计商品销售额"),S.TotalSold,50},{TEXT("建成石板路"),S.TotalRoad,2}};
    case 2:return {{TEXT("主岛建成风车磨坊"),L.Built(Tide::Mill),1},{TEXT("主岛建成面包房"),L.Built(Tide::Bakery),1},{TEXT("累计制作面包"),S.TotalBaked,4}};
    case 3:return {{TEXT("群岛常住居民"),S.Population(),16},{TEXT("完成商会订单"),S.Completed,2}};
    case 4:return {{TEXT("主岛建成民宿或露营地"),L.Built(Tide::Inn)+L.Built(Tide::Camp),1},{TEXT("累计接待旅客"),S.TotalVisitors,20}};
    case 5:return {{TEXT("主岛建成渡轮站"),L.Built(Tide::Station),1},{TEXT("已开通岛屿"),S.Owned(),2}};
    case 6:return {{TEXT("已开通岛屿"),S.Owned(),3},{TEXT("跨岛货物送达"),S.TotalShipped,20}};
    case 7:return {{TEXT("主岛建成灯塔"),L.Built(Tide::Beacon),1},{TEXT("群岛常住居民"),S.Population(),40},{TEXT("群岛声望"),S.Fame,70},{TEXT("主岛居民幸福"),L.Happy(),70}};
    default:return {};
    }
}

static const TCHAR* Priority(int Value)
{
    return Value==2?TEXT("优先"):Value==0?TEXT("稍后"):TEXT("常规");
}

static FString Status(const FTIPlace& B)
{
    if(B.Hours>0)return FString(B.Upgrade?TEXT("升级中"):TEXT("施工中"))+TEXT(" · 余 ")+N(B.Hours)+TEXT(" 工时");
    if(!B.Online)return TEXT("已暂停营业");
    if(!B.Status.IsEmpty())return B.Status;
    if(Tide::Plans[B.Kind].Jobs&&B.Jobs==0)return TEXT("等待工人到岗");
    return TEXT("已投入使用");
}

static void Metric(AHarborHUD& UI,double X,double Y,double Width,const FString& Label,const FString& Value,int I,uint32 Tint=Sea)
{
    UI.Round(X,Y,Width,83,16,Fresh);
    UI.Icon(I,X+29,Y+29,33);
    UI.Txt(Label,X+53,Y+25,16,Muted,0,Width-65);
    UI.Txt(Value,X+Width-19,Y+58,25,Tint,2,Width-37,1,true);
}

static void Resource(AHarborHUD& UI,double X,double Y,double Width,const FString& Label,int Used,int Capacity,uint32 Tint)
{
    UI.Txt(Label,X,Y+10,18,Ink,0,Width*.54,1,true);
    UI.Txt(Ratio(Used,Capacity),X+Width,Y+10,17,Used>Capacity?Red:Muted,2,Width*.49);
    UI.Meter(X,Y+31,Width,8,double(Used)/FMath::Max(1,Capacity),Used>Capacity?Coral:Tint,Rule);
}

static void Chapter(AHarborHUD& UI,double X,double Y,double Width,double Height)
{
    auto& G=UI.Captain->Game;
    const auto& S=G.S;
    UI.Round(X,Y,Width,Height,20,Fresh);
    UI.Icon(Mail,X+40,Y+34,42,1,-7);
    if(S.Chapter>=Tide::StoryCount)
    {
        UI.Txt(TEXT("万家灯火，故事仍在继续"),X+76,Y+34,26,Sea,0,Width-98,1,true);
        UI.Lines(TEXT("八封来信都已经写进手记。渡轮照常靠岸，街角的烤炉照常升温。接下来，按你喜欢的节奏照顾这片海。"),X+28,Y+99,22,Width-56,Muted,1.6,4);
        Metric(UI,X+25,Y+234,(Width-65)*.5,TEXT("已完成章节"),Ratio(S.Chapter,Tide::StoryCount),Book);
        Metric(UI,X+40+(Width-65)*.5,Y+234,(Width-65)*.5,TEXT("岛屿声望"),N(S.Fame),Star);
        UI.PageButton(X+26,Y+Height-68,Width-52,45,TEXT("为岛屿添一处新风景"),EPage::Build,Hammer,Primary);
        return;
    }
    const auto& Story=Tide::Chapters[S.Chapter];
    UI.Txt(Story.Name,X+77,Y+34,27,Sea,0,Width-190,1,true);
    UI.Chip(X+Width-104,Y+20,80,TEXT("第 ")+N(S.Chapter+1)+TEXT(" 章"),Soft,Amber);
    UI.Lines(Story.Letter,X+28,Y+87,20,Width-56,Muted,1.52,3);
    UI.Rect(X+26,Y+157,Width-52,1,Rule);
    UI.Txt(TEXT("把这几件小事做好"),X+28,Y+178,17,Muted,0,Width-56);
    const auto Tasks=Goals(G);
    for(int I=0;I<Tasks.Num();++I)
    {
        const auto& Task=Tasks[I];
        const double U=Y+210+I*42.;
        const bool Done=Task.Value>=Task.Target;
        UI.Dot(X+38,U,10,Done?Sea:Soft);
        UI.Txt(Done?TEXT("✓"):TEXT("·"),X+38,U,16,Done?Fresh:Muted,1,17,1,true);
        UI.Txt(Task.Label,X+58,U-4,18,Ink,0,Width-194,1,true);
        UI.Txt(Ratio(FMath::Min(Task.Value,Task.Target),Task.Target),X+Width-27,U-4,17,Done?Sea:Muted,2,103);
        UI.Meter(X+58,U+12,Width-86,4,double(Task.Value)/FMath::Max(1,Task.Target),Done?Jade:Gold,Rule);
    }
    const bool Ready=G.Objective()>=100;
    UI.Txt(TEXT("建设金  ")+Money(Story.Reward)+TEXT("   ·   声望 +6"),X+28,Y+Height-83,17,Amber,0,Width-55,1,true);
    UI.Button(X+26,Y+Height-62,Width-52,43,Ready?TEXT("收下本章建设金"):TEXT("目标进行中  ·  ")+N(G.Objective())+TEXT("%"),TEXT("Chapter"),0,0,Ready?Special:OnLight,Ready?Coin:Book,Ready);
}

static int PolicyMaintenance(int Policy)
{
    return Policy==Tide::Green?22:Policy==Tide::Tourist?30:Policy==Tide::Trade?25:0;
}

static int CommissionIcon(ETICommissionKind Kind)
{
    switch(Kind)
    {
    case ETICommissionKind::OperatingProfit:return Purse;
    case ETICommissionKind::Ecology:return Leaflet;
    case ETICommissionKind::SeaLogistics:return Boat;
    case ETICommissionKind::FactoryDelivery:return Tools;
    case ETICommissionKind::SeasonalHarvest:return Harbor::Grain;
    case ETICommissionKind::Hospitality:return Cottage;
    case ETICommissionKind::Friendships:return Friends;
    case ETICommissionKind::Community:return Lighthouse;
    default:return Mail;
    }
}

static FString CommissionMeasure(ETICommissionKind Kind)
{
    switch(Kind)
    {
    case ETICommissionKind::OperatingProfit:
    case ETICommissionKind::Community:return TEXT("连续达标");
    case ETICommissionKind::Ecology:return TEXT("达标天数");
    case ETICommissionKind::Hospitality:return TEXT("过夜旅客");
    case ETICommissionKind::Friendships:return TEXT("新交朋友");
    default:return TEXT("实际完成");
    }
}

static const TCHAR* CommissionUnit(ETICommissionKind Kind)
{
    switch(Kind)
    {
    case ETICommissionKind::OperatingProfit:
    case ETICommissionKind::Ecology:
    case ETICommissionKind::Community:return TEXT(" 天");
    case ETICommissionKind::Hospitality:return TEXT(" 人夜");
    case ETICommissionKind::Friendships:return TEXT(" 位");
    default:return TEXT(" 份");
    }
}

static void Commissions(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;
    const auto& S=P.Game.S;
    const bool Unlocked=S.Day>=15||S.Chapter>=Tide::StoryCount;
    if(!Unlocked)
    {
        UI.Round(X+34,Y+174,420,474,20,Deep);
        UI.Mask(7,X+49,Y+190,390,293,Mint,.20);
        UI.Drawing(Tide::Hall,X+244,Y+350,249);
        UI.Icon(Mail,X+343,Y+246,78,1,-13);
        UI.Txt(TEXT("等下一阵海风"),X+244,Y+502,29,Wheat,1,374,1,true);
        UI.Txt(TEXT("第 15 天，或完成全部 ")+N(Tide::StoryCount)+TEXT(" 章后开放"),X+244,Y+545,18,Mint,1,377);
        UI.Meter(X+65,Y+582,358,7,double(S.Day)/15.,Gold,Petrol);
        UI.Txt(TEXT("已经在岛上生活 ")+N(S.Day)+TEXT(" 天"),X+244,Y+615,18,Paper,1,370);
        UI.Round(X+476,Y+174,634,474,20,Fresh);
        UI.Txt(TEXT("委托布告还在准备中"),X+503,Y+216,28,Sea,0,580,1,true);
        UI.Lines(TEXT("岛民会在第 15 天把每周委托钉上布告栏。提前完成全部章节来信，也能开启这份新约定。"),X+503,Y+274,21,575,Muted,1.55,3);
        const int Icons0[]={Tools,Boat,Heart};
        const TCHAR* Titles[]={TEXT("把日常做得更稳"),TEXT("让群岛互相照应"),TEXT("按自己的节奏来")};
        const TCHAR* Notes[]={TEXT("练习稳定结余、生态照料与长久社区。"),TEXT("采收、加工、远航与待客都有新的目标。"),TEXT("没有报名费，未完成不扣款，完成酬谢会保留。")};
        for(int I=0;I<3;++I)
        {
            const double U=Y+385+I*73.;
            UI.Dot(X+526,U+10,23,Soft);
            UI.Icon(Icons0[I],X+526,U+10,35);
            UI.Txt(Titles[I],X+564,U,21,Ink,0,513,1,true);
            UI.Txt(Notes[I],X+564,U+28,17,Muted,0,512);
        }
        UI.PageButton(X+503,Y+594,580,43,TEXT("继续写下当前章节"),EPage::Journal,Book,Primary,0);
        return;
    }
    UI.Round(X+34,Y+173,1076,49,16,Deep);
    UI.Icon(Mail,X+65,Y+197,36);
    UI.Txt(TEXT("每周委托"),X+94,Y+197,24,Paper,0,314,1,true);
    UI.Txt(TEXT("累计完成 ")+N(S.TotalCommissions)+TEXT(" 份"),X+438,Y+198,18,Mint,0,281);
    const FString Refresh=S.CommissionRefreshDay>S.Day?
        TEXT("下次更新 第 ")+N(S.CommissionRefreshDay)+TEXT(" 天  ·  余 ")+N(S.CommissionRefreshDay-S.Day)+TEXT(" 天"):
        FString(TEXT("新一轮布告将在清晨送达"));
    UI.Txt(Refresh,X+1086,Y+198,18,Mint,2,354);
    if(S.Commissions.IsEmpty())
    {
        UI.Round(X+34,Y+238,1076,390,20,Fresh);
        UI.Dot(X+215,Y+396,98,Soft);
        UI.Icon(Mail,X+215,Y+386,127,1,-9);
        UI.Txt(TEXT("邮差正把新布告带来"),X+373,Y+326,29,Sea,0,690,1,true);
        UI.Lines(TEXT("新的七日委托会在清晨张贴。岛民会按照群岛已有的产业与生活，挑选适合眼下的目标。"),X+374,Y+386,21,671,Muted,1.55,3);
        UI.Txt(TEXT("未完成不扣款，已经完成的酬谢会一直为你保留。"),X+374,Y+503,18,Amber,0,674);
        UI.PageButton(X+373,Y+552,325,45,TEXT("看看今日经营"),EPage::Finance,Purse,Primary);
        UI.PageButton(X+717,Y+552,356,45,TEXT("翻回章节来信"),EPage::Journal,Book,OnLight,0);
        return;
    }
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Commissions.Num()-1)/3));
    for(int K=0;K<3&&K+P.Scroll*3<S.Commissions.Num();++K)
    {
        const auto& Entry=S.Commissions[K+P.Scroll*3];
        const auto State=Tide::CommissionState(Entry,S.Day);
        const bool Ready=State==Tide::ECommissionState::Ready;
        const bool Claimed=State==Tide::ECommissionState::Claimed;
        const bool Expired=State==Tide::ECommissionState::Expired;
        const uint32 Tint=Ready?Sea:Claimed?Muted:Expired?Red:Amber;
        const uint32 Stamp=Ready?Leaf:Claimed?Soft:Expired?0xf1d7c2:Wheat;
        const double A=X+34,U=Y+236+K*134.;
        UI.Round(A,U,1076,124,17,Ready?Sea:Rule);
        UI.Round(A+2,U+2,1072,120,15,Claimed?Soft:Fresh);
        UI.Dot(A+49,U+57,35,Stamp);
        if(Entry.Kind==ETICommissionKind::SeasonalHarvest&&Entry.Item>=0&&Entry.Item<Tide::CountItems)
            UI.Good(Entry.Item,A+49,U+55,60,Expired?.55:1.);
        else UI.Icon(CommissionIcon(Entry.Kind),A+49,U+55,51,Expired?.55:Claimed?.72:1.);
        UI.Txt(Tide::CommissionTitle(Entry),A+98,U+23,24,Ink,0,411,1,true);
        UI.Chip(A+525,U+9,182,Tide::CommissionStatusText(Entry,S.Day),Stamp,Tint,27);
        const FString Area=Entry.Island>=0&&Entry.Island<Tide::Islands?FString(Tide::Isle[Entry.Island]):FString(TEXT("群岛共同经营"));
        UI.Txt(Area+TEXT("  ·  第 ")+N(Entry.StartDay)+TEXT(" — ")+N(Entry.DueDay)+TEXT(" 天"),A+99,U+46,16,Muted,0,608);
        UI.Lines(Tide::CommissionDetail(Entry),A+99,U+72,17,608,Muted,1.2,3);
        UI.Rect(A+724,U+14,1,96,Rule);
        const int Target=FMath::Max(1,Entry.Target),Progress=FMath::Clamp(Entry.Progress,0,Target);
        UI.Txt(CommissionMeasure(Entry.Kind),A+744,U+19,16,Muted,0,137);
        UI.Txt(Ratio(Progress,Entry.Target)+CommissionUnit(Entry.Kind),A+1057,U+19,18,Tint,2,165,1,true);
        UI.Meter(A+744,U+36,312,6,double(Progress)/Target,Ready?Jade:Claimed?Gold:Expired?Coral:Sea,Rule);
        UI.Icon(Coin,A+757,U+59,28);
        UI.Txt(Money(Entry.Reward),A+778,U+59,22,Amber,0,142,1,true);
        UI.Icon(Star,A+955,U+58,25);
        UI.Txt(TEXT("+")+N(Entry.Fame)+TEXT(" 声望"),A+1055,U+59,17,Muted,2,83,1,true);
        const FString Label=Ready?FString(TEXT("收下委托酬谢")):Claimed?
            TEXT("第 ")+N(Entry.ClaimedDay)+TEXT(" 天已领取"):Expired?FString(TEXT("本期已结束")):FString(TEXT("目标进行中"));
        UI.Button(A+744,U+79,312,34,Label,TEXT("Commission"),Entry.Id,0,Ready?Special:OnLight,Ready?Coin:-1,Ready);
    }
    UI.Paging(X+38,Y+641,389,S.Commissions.Num(),3);
    UI.Txt(TEXT("未完成不扣款，已完成的酬谢会保留。"),X+1090,Y+663,17,Muted,2,644);
}
}

void AHarborHUD::FinanceScreen()
{
    auto& P=*Captain;
    auto& G=P.Game;
    auto& S=G.S;
    auto& L=G.Here();
    double X,Y;
    Frame(X,Y,1134,694,TEXT("港湾账房"),Purse,FString(Tide::Isle[S.Local])+TEXT("  ·  共同账户"));
    Tabs(X+34,Y+108,1066,{TEXT("每日账簿"),TEXT("岛务与信贷"),TEXT("设施与资源")});
    const int Tab=FMath::Clamp(P.Tab,0,2);
    if(Tab==0)
    {
        const int Count=S.History.Num()+1;
        P.Pick=FMath::Clamp(P.Pick,0,Count-1);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Count-1)/8));
        const FTIDay& Day=P.Pick==0?S.Today:S.History[P.Pick-1];
        const int Close=P.Pick==0?S.Wallet:Day.Close;
        Round(X+34,Y+173,718,110,20,Deep);
        const TCHAR* Titles[]={TEXT("开账余额"),TEXT("当日净变化"),TEXT("账上结余")};
        const int Values[]={Day.Open,Day.Net(),Close};
        for(int I=0;I<3;++I)
        {
            const double C=X+154+I*239.;
            Txt(Titles[I],C,Y+200,16,Mint,1,212);
            Txt(I==1?Sign(Values[I]):Money(Values[I]),C,Y+244,29,Values[I]<0?0xffa581:Wheat,1,215,1,true);
            if(I<2)Rect(X+273+I*239,Y+198,1,57,Petrol);
        }
        Txt((P.Pick==0?FString(TEXT("今日流水")):Tide::DateText(Day.Day))+TEXT("  ·  元"),X+49,Y+310,20,Ink,0,421,1,true);
        Txt(TEXT("营业结余  ")+Sign(Day.OperatingNet()),X+735,Y+310,18,Day.OperatingNet()<0?Red:Sea,2,267,1,true);
        Hit(X+475,Y+293,263,32,NAME_None,0,0,TEXT("不含补贴、借还款与建设投资，按实际营业收支计算。"));
        for(int I=0;I<Tide::CountLedger;++I)
        {
            const int Col=I/7,Row=I%7;
            const double A=X+34+Col*366.,U=Y+334+Row*35.;
            const int Value=Day.Flow.IsValidIndex(I)?Day.Flow[I]:0;
            if(Row%2==0)Round(A,U,352,32,9,Soft,.66);
            Txt(Tide::Accounts[I],A+14,U+16,18,Muted,0,184);
            Txt(Sign(Value),A+336,U+16,19,Value<0?Red:Value>0?Sea:Ghost,2,145,1,true);
        }
        Round(X+34,Y+601,718,49,13,Soft);
        Txt(P.Pick==0?TEXT("今日尚未日结，工资、维护和利息会在晚间入账。"):TEXT("日结记录合并所有已开通岛屿的收支。"),X+51,Y+625,17,Muted,0,684);
        Round(X+774,Y+173,326,477,19,Fresh);
        Icon(Book,X+808,Y+205,34);
        Txt(TEXT("翻阅旧账"),X+837,Y+205,22,Ink,0,232,1,true);
        Txt(TEXT("最近三十天，逐日留存"),X+793,Y+239,16,Muted,0,286);
        for(int K=0;K<8&&P.Scroll*8+K<Count;++K)
        {
            const int I=P.Scroll*8+K;
            const FTIDay& Record=I==0?S.Today:S.History[I-1];
            const double U=Y+265+K*39.;
            const bool Selected=P.Pick==I;
            const double A=Hover(X+789,U,296,35,TEXT("Select"),I);
            Round(X+789,U,296,35,10,Selected?Sea:Soft,Selected?1.:.35+.4*A);
            Txt(I==0?TEXT("今天  ·  进行中"):TEXT("第 ")+N(Record.Day)+TEXT(" 天"),X+802,U+18,17,Selected?Fresh:Muted,0,175,1,Selected);
            Txt(Sign(Record.Net()),X+1072,U+18,18,Selected?Wheat:Record.Net()<0?Red:Sea,2,100,1,true);
        }
        Paging(X+790,Y+599,294,Count,8);
        return;
    }
    if(Tab==1)
    {
        const TCHAR* PolicyNames[]={TEXT("日常经营"),TEXT("生态优先"),TEXT("旅客友好"),TEXT("商贸扶持")};
        const TCHAR* PolicyInfo[]={TEXT("维持日常服务，无额外政策开销。"),TEXT("日增 5 份供水，减轻垃圾。维护 +22。"),TEXT("增加旅游吸引力。每日维护 +30。"),TEXT("商品报价加成。每日维护 +25。")};
        const int PolicyIcons[]={Cottage,Leaflet,Boat,Crate};
        const uint32 PolicyTints[]={Soft,Leaf,Wheat,0xcce7e3};
        for(int I=0;I<2;++I)
        {
            const double A=X+34+I*321.;
            Round(A,Y+173,305,105,18,Fresh);
            Txt(I?TEXT("居民基础日薪"):TEXT("本岛土地税率"),A+19,Y+197,18,Muted,0,265,1,true);
            const int Value=I?L.Salary:L.LandTax;
            Button(A+17,Y+225,35,35,TEXT("−"),I?FName(TEXT("Wage")):FName(TEXT("Tax")),0,-1,OnLight,-1,Value>(I?12:0));
            Txt(N(Value)+(I?TEXT(" 元"):TEXT("%")),A+152,Y+243,25,Sea,1,184,1,true);
            Button(A+253,Y+225,35,35,TEXT("+"),I?FName(TEXT("Wage")):FName(TEXT("Tax")),0,1,OnLight,-1,Value<(I?48:20));
        }
        Txt(TEXT("给岛屿定一个步调"),X+36,Y+309,21,Ink,0,620,1,true);
        for(int I=0;I<4;++I)
        {
            const double A=X+34+(I%2)*321.,U=Y+332+(I/2)*112.;
            const bool Selected=L.Policy==I;
            const double Hovered=Hover(A,U,305,100,TEXT("Policy"),I);
            Round(A,U-Hovered*2,305,100,16,Selected?Sea:Rule);
            Round(A+2,U+2-Hovered*2,301,96,14,PolicyTints[I]);
            Icon(PolicyIcons[I],A+34,U+32,42);
            Txt(PolicyNames[I],A+64,U+28,21,Ink,0,206,1,true);
            if(Selected)Txt(TEXT("✓"),A+278,U+27,22,Sea,1,21,1,true);
            Lines(PolicyInfo[I],A+16,U+65,16.5,273,Muted,1.35,2);
        }
        Round(X+34,Y+570,626,80,17,Soft);
        Txt(TEXT("每日游客接待上限"),X+52,Y+593,18,Ink,0,272,1,true);
        Txt(TEXT("实际客流还取决于床位与吸引力"),X+52,Y+625,15.5,Muted,0,289);
        Stepper(X+363,Y+591,276,N(L.VisitorLimit)+TEXT(" 人"),TEXT("TourCap"),0,5);
        Round(X+682,Y+173,418,477,20,Deep);
        Icon(Purse,X+721,Y+211,47);
        Txt(TEXT("海港合作银行"),X+757,Y+211,25,Paper,0,310,1,true);
        Txt(TEXT("未偿本金"),X+709,Y+258,17,Mint);
        Txt(Money(S.Debt),X+1073,Y+260,30,Wheat,2,240,1,true);
        Meter(X+709,Y+292,364,8,double(S.Debt)/FMath::Max(1,G.Limit()),Gold,Petrol);
        Txt(TEXT("信用额度  ")+Money(G.Limit()),X+709,Y+318,17,Mint,0,364);
        Txt(TEXT("日息  ")+Money(G.InterestDue())+(S.Grace?TEXT("  ·  免息余 ")+N(S.Grace)+TEXT(" 天"):TEXT("")),X+709,Y+350,18,Paper,0,364);
        const int Borrow=FMath::Max(0,FMath::Min(600,G.Limit()-S.Debt));
        const int Repay=FMath::Max(0,FMath::Min3(600,S.Wallet,S.Debt));
        Button(X+705,Y+381,372,46,TEXT("借入周转金  ")+Money(Borrow),TEXT("Bank"),0,0,Special,Coin,Borrow>0);
        Button(X+705,Y+443,178,43,TEXT("偿还 ")+N(Repay),TEXT("Bank"),1,0,OnDark,-1,Repay>0);
        Button(X+899,Y+443,178,43,TEXT("尽量还清"),TEXT("Bank"),3,0,OnDark,-1,S.Wallet>0&&S.Debt>0);
        Rect(X+708,Y+508,365,1,Petrol);
        const bool Restructure=!S.Restructure&&(S.Negative||S.Insolvent||S.Wallet<0);
        Txt(S.Restructure?TEXT("本轮已经使用债务重组"):TEXT("出现赤字时可申请一次重组"),X+709,Y+534,17,Mint,0,364);
        Button(X+705,Y+558,372,43,TEXT("应急重组  ·  四天免息"),TEXT("Bank"),2,0,OnDark,Purse,Restructure);
        Txt(TEXT("重组降低 8 点声望，并增加应急借款。"),X+891,Y+625,15,Mint,1,374);
        return;
    }
    TArray<int> Sites;
    int Wages=0,Maintenance=HarborCivic::PolicyMaintenance(L.Policy),Employed=0;
    for(const auto& R:L.People){if(R.Work){Wages+=R.Wage;++Employed;}}
    for(const auto& B:L.Places)
    {
        Maintenance+=B.CostPerDay();
        if(!Tide::IsRoad(B.Kind)&&B.Kind!=Tide::Fence&&B.Kind!=Tide::Field)Sites.Add(B.Id);
    }
    if(S.Difficulty==0)Maintenance=Maintenance*3/4;
    if(S.Difficulty==2)Maintenance=Maintenance*3/2;
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Sites.Num()-1)/6));
    Txt(TEXT("设施日常"),X+38,Y+190,22,Ink,0,690,1,true);
    Txt(TEXT("点击查看岗位、施工与维护"),X+735,Y+191,17,Muted,2,350);
    for(int K=0;K<6&&K+P.Scroll*6<Sites.Num();++K)
    {
        const auto& B=*L.ById(Sites[K+P.Scroll*6]);
        const double U=Y+220+K*58.;
        Round(X+34,U,719,52,13,K%2?Soft:Fresh);
        Drawing(B.Kind,X+64,U+25,56);
        Txt(Tide::Plans[B.Kind].Label,X+100,U+17,19,Ink,0,211,1,true);
        Txt(B.Owner?TEXT("私人产业"):TEXT("日维护 ")+Money(B.CostPerDay()),X+100,U+39,15,Muted,0,212);
        Txt(HarborCivic::Status(B),X+322,U+26,16,B.Hours>0?Amber:Muted,0,273);
        Button(X+637,U+8,101,35,TEXT("查看"),TEXT("Inspect"),B.Id,0,OnLight);
    }
    Paging(X+37,Y+598,713,Sites.Num(),6);
    Round(X+775,Y+173,325,477,19,Fresh);
    Txt(TEXT("本岛资源余量"),X+796,Y+205,23,Ink,0,282,1,true);
    HarborCivic::Resource(*this,X+796,Y+238,282,TEXT("淡水"),L.Used,L.Capacity,Sea);
    HarborCivic::Resource(*this,X+796,Y+301,282,TEXT("供电"),L.Demand,L.Power,Gold);
    HarborCivic::Resource(*this,X+796,Y+364,282,TEXT("岛仓"),L.StockTotal(),L.StockCap(),Jade);
    Rect(X+797,Y+427,279,1,Rule);
    Txt(TEXT("当前在岗"),X+798,Y+455,18,Muted);
    Txt(N(Employed)+TEXT(" 人"),X+1075,Y+455,20,Sea,2,150,1,true);
    Txt(TEXT("预计日工资"),X+798,Y+491,18,Muted);
    Txt(Money(Wages),X+1075,Y+491,20,Amber,2,166,1,true);
    Txt(TEXT("预计日维护"),X+798,Y+527,18,Muted);
    Txt(Money(Maintenance),X+1075,Y+527,20,Amber,2,166,1,true);
    Lines(TEXT("按当前在岗与设施计算。日结前的施工、招聘和政策变化会改变实际开支。"),X+798,Y+574,17,279,Muted,1.45,3);
}

void AHarborHUD::JournalScreen()
{
    auto& P=*Captain;
    auto& G=P.Game;
    auto& S=G.S;
    auto& L=G.Here();
    double X,Y;
    Frame(X,Y,1144,696,TEXT("岛屿手记"),Book,Tide::DateText(S.Day));
    Tabs(X+34,Y+108,1076,{TEXT("来信与目标"),TEXT("商会订单"),TEXT("物产图鉴"),TEXT("岛屿勋章"),TEXT("生活年鉴"),TEXT("委托布告")});
    const int Tab=FMath::Clamp(P.Tab,0,5);
    if(Tab==5){HarborCivic::Commissions(*this,X,Y);return;}
    if(Tab==0)
    {
        P.Pick=FMath::Clamp(P.Pick,0,S.Letters.Num());
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Letters.Num()-1)/6));
        if(P.Pick==0)HarborCivic::Chapter(*this,X+34,Y+174,688,474);
        else
        {
            Round(X+34,Y+174,688,474,20,Fresh);
            Icon(Mail,X+78,Y+213,52,1,-9);
            Txt(TEXT("夹在手记里的来信"),X+119,Y+212,27,Sea,0,568,1,true);
            Txt(TEXT("每一件大事，都有人替岛屿记着。"),X+61,Y+267,18,Muted,0,630);
            Rect(X+61,Y+295,634,1,Rule);
            Lines(S.Letters[P.Pick-1],X+62,Y+338,22,630,Ink,1.65,7);
            Button(X+60,Y+579,313,45,TEXT("翻回当前建设目标"),TEXT("Select"),0,0,Primary,Book);
            PageButton(X+389,Y+579,307,45,TEXT("查看岛上生活年鉴"),EPage::Journal,Foldout,OnLight,4);
        }
        Round(X+743,Y+174,367,474,20,Soft);
        Txt(TEXT("海风邮袋"),X+765,Y+206,24,Ink,0,318,1,true);
        Button(X+759,Y+233,335,42,S.Chapter<Tide::StoryCount?TEXT("正在写的第 ")+N(S.Chapter+1)+TEXT(" 章"):TEXT("自由发展手记"),TEXT("Select"),0,0,P.Pick==0?Primary:Neutral,Book);
        if(S.Letters.IsEmpty())Lines(TEXT("先和邻居聊聊天。竣工、节庆和新勋章，会慢慢变成邮袋里的来信。"),X+767,Y+328,20,318,Muted,1.62,4);
        for(int K=0;K<6&&K+P.Scroll*6<S.Letters.Num();++K)
        {
            const int I=K+P.Scroll*6;
            const double U=Y+291+K*39.;
            const bool Selected=P.Pick==I+1;
            const double A=Hover(X+759,U,335,34,TEXT("Select"),I+1);
            Round(X+759,U,335,34,9,Selected?Sea:Fresh,Selected?1.:.5+.5*A);
            Dot(X+774,U+17,3,Selected?Gold:Coral);
            Txt(S.Letters[I],X+788,U+17,16,Selected?Fresh:Muted,0,291);
        }
        Paging(X+760,Y+541,334,S.Letters.Num(),6);
        Button(X+759,Y+595,335,36,S.Event>=0?TEXT("阅读待议的社区提案"):TEXT("暂时没有待议提案"),TEXT("Page"),int(EPage::Event),0,S.Event>=0?Special:OnLight,Mail,S.Event>=0);
        return;
    }
    if(Tab==1)
    {
        Txt(TEXT("把岛上的好东西，送到想念它的人手里。"),X+37,Y+179,19,Muted,0,1070);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Orders.Num()-1)/4));
        for(int K=0;K<4&&K+P.Scroll*4<S.Orders.Num();++K)
        {
            const int I=K+P.Scroll*4;
            const auto& O=S.Orders[I];
            const double A=X+34+(K%2)*550.,U=Y+209+(K/2)*188.;
            const int Bag=S.Pack.IsValidIndex(O.Good)?S.Pack[O.Good]:0;
            const int Stock=L.Stocks.IsValidIndex(O.Good)?L.Stocks[O.Good]:0;
            const bool Ready=Bag+Stock>=O.Qty;
            Round(A,U,526,173,18,Fresh);
            Chip(A+360,U+14,148,O.Due==S.Day?TEXT("今日截止"):TEXT("余 ")+N(FMath::Max(0,O.Due-S.Day))+TEXT(" 天"),O.Due==S.Day?Wheat:Soft,O.Due==S.Day?Amber:Muted);
            Good(O.Good,A+54,U+64,84);
            Txt(O.Who+TEXT(" 的货单"),A+108,U+30,21,Ink,0,247,1,true);
            Txt(FString(Tide::Goods[O.Good].Label)+TEXT(" × ")+N(O.Qty),A+108,U+65,24,Sea,0,385,1,true);
            Txt(TEXT("背包 ")+N(Bag)+TEXT("  +  本岛仓 ")+N(Stock),A+108,U+99,16,Muted,0,385);
            Txt(TEXT("报酬  ")+Money(O.Pay),A+22,U+140,21,Amber,0,271,1,true);
            Button(A+304,U+120,203,37,Ready?TEXT("交付这份订单"):TEXT("还差 ")+N(O.Qty-Bag-Stock)+TEXT(" 份"),TEXT("Submit"),I,0,Ready?Primary:OnLight,Crate,Ready);
        }
        if(S.Orders.IsEmpty())
        {
            Icon(Mail,X+572,Y+329,112);
            Txt(TEXT("今天的货单已经送妥"),X+572,Y+422,28,Sea,1,1000,1,true);
            Txt(TEXT("商会会在下次清晨补充新订单。"),X+572,Y+466,20,Muted,1,1000);
        }
        Paging(X+36,Y+604,365,S.Orders.Num(),4);
        Txt(TEXT("交付时先取背包，不足的部分从本岛仓补齐。"),X+39,Y+666,16,Muted,0,688);
        PageButton(X+722,Y+605,184,43,TEXT("整理背包"),EPage::Stocks,Pack,OnLight);
        PageButton(X+923,Y+605,185,43,TEXT("去市场补货"),EPage::Shop,Basket,Primary);
        return;
    }
    if(Tab==2)
    {
        int Known=0;
        for(int I=0;I<Tide::CountItems;++I)Known+=S.Discoveries.IsValidIndex(I)&&S.Discoveries[I]!=0;
        P.Pick=FMath::Clamp(P.Pick,0,int(Tide::CountItems)-1);
        P.Scroll=FMath::Clamp(P.Scroll,0,(int(Tide::CountItems)-1)/12);
        Txt(TEXT("已收录 ")+Ratio(Known,Tide::CountItems)+TEXT(" 种物产"),X+38,Y+179,19,Muted,0,700);
        for(int K=0;K<12&&K+P.Scroll*12<Tide::CountItems;++K)
        {
            const int I=K+P.Scroll*12;
            const bool Found=S.Discoveries.IsValidIndex(I)&&S.Discoveries[I];
            const bool Selected=I==P.Pick;
            const double A=X+34+(K%4)*177.,U=Y+208+(K/4)*124.;
            const double Hovered=Hover(A,U,165,113,TEXT("Select"),I);
            Round(A,U-Hovered*2,165,113,15,Selected?Sea:Rule);
            Round(A+2,U+2-Hovered*2,161,109,13,Selected?0xd3ead2:Fresh);
            Good(I,A+82,U+42-Hovered*2,65,Found?1.:.16);
            Txt(Found?Tide::Goods[I].Label:TEXT("未收录"),A+82,U+86,18,Found?Ink:Ghost,1,147,1,Found);
        }
        Paging(X+37,Y+603,696,Tide::CountItems,12);
        Round(X+762,Y+174,348,474,20,Deep);
        const int I=P.Pick;
        const bool Found=S.Discoveries.IsValidIndex(I)&&S.Discoveries[I];
        Good(I,X+936,Y+266,135,Found?1.:.2);
        Txt(Found?Tide::Goods[I].Label:TEXT("下一份海岛发现"),X+936,Y+362,28,Wheat,1,306,1,true);
        Lines(Found?FString(Tide::Goods[I].Usage):FString(TEXT("亲手收获、采集、加工或买入物品，就会把它收进这本图鉴。")),X+788,Y+411,20,294,Paper,1.55,3);
        if(Found)
        {
            Txt(TEXT("随身 ")+N(S.Pack[I])+TEXT("     本岛仓 ")+N(L.Stocks[I]),X+936,Y+516,18,Mint,1,300);
            Txt(TEXT("本岛市价  ")+Money(G.Price(I)),X+936,Y+550,19,Gold,1,300,1,true);
        }
        PageButton(X+785,Y+588,302,42,TEXT("查看背包与岛仓"),EPage::Stocks,Pack,OnDark);
        return;
    }
    if(Tab==3)
    {
        int Earned=0;
        for(int I=0;I<Tide::BadgeCount;++I)Earned+=S.Medals.IsValidIndex(I)&&S.Medals[I]>0;
        Txt(TEXT("已获得 ")+Ratio(Earned,Tide::BadgeCount)+TEXT(" 枚勋章  ·  达成时自动记入手记"),X+38,Y+180,19,Muted,0,1066);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Tide::BadgeCount-1)/8));
        for(int K=0;K<8&&K+P.Scroll*8<Tide::BadgeCount;++K)
        {
            const int I=K+P.Scroll*8;
            const auto& B=Tide::Badges[I];
            const bool Done=S.Medals.IsValidIndex(I)&&S.Medals[I]>0;
            const int Progress=FMath::Min(G.MedalProgress(I),B.Goal);
            const double A=X+34+(K%2)*550.,U=Y+209+(K/2)*96.;
            Round(A,U,526,85,16,Done?0xf8e8b5:Fresh);
            Dot(A+40,U+39,27,Done?Gold:Soft);
            Icon(Star,A+40,U+36,43,Done?1.:.35);
            Txt(B.Title,A+81,U+21,21,Done?Amber:Ink,0,310,1,true);
            Txt(Done?TEXT("第 ")+N(S.Medals[I])+TEXT(" 天"):Ratio(Progress,B.Goal),A+506,U+23,16,Done?Amber:Muted,2,126);
            Txt(B.Desc,A+81,U+48,16,Muted,0,422);
            Meter(A+82,U+68,423,5,double(Progress)/FMath::Max(1,B.Goal),Done?Coral:Sea,Rule);
        }
        Paging(X+38,Y+612,1068,Tide::BadgeCount,8);
        return;
    }
    Txt(TEXT("岛上的每一天，都值得留一行字。"),X+38,Y+180,19,Muted,0,1068);
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Chronicle.Num()-1)/7));
    for(int K=0;K<7&&K+P.Scroll*7<S.Chronicle.Num();++K)
    {
        const int I=K+P.Scroll*7;
        const double U=Y+209+K*54.;
        Round(X+34,U,1076,48,12,K%2?Soft:Fresh);
        Dot(X+54,U+23,4,I==0?Coral:Sea);
        Lines(S.Chronicle[I],X+73,U+23,18,1018,Ink,1.2,2);
    }
    if(S.Chronicle.IsEmpty())
    {
        Icon(Book,X+572,Y+321,110);
        Txt(TEXT("新的一页，从今天开始"),X+572,Y+424,28,Sea,1,1000,1,true);
    }
    Paging(X+38,Y+612,1068,S.Chronicle.Num(),7);
}

void AHarborHUD::ProjectScreen()
{
    auto& P=*Captain;
    auto& G=P.Game;
    auto& S=G.S;
    auto& L=G.Here();
    double X,Y;
    Frame(X,Y,1170,696,TEXT("工班与岛务"),Hammer,FString(Tide::Isle[S.Local])+TEXT("  ·  ")+Money(S.Wallet));
    Tabs(X+34,Y+108,1102,{TEXT("设施详情"),TEXT("施工队列"),TEXT("岗位与排班"),TEXT("建设目标")});
    const int Tab=FMath::Clamp(P.Tab,0,3);
    if(Tab==3)
    {
        HarborCivic::Chapter(*this,X+34,Y+174,718,474);
        Round(X+774,Y+174,362,474,20,Soft);
        Txt(TEXT("一座岛，八封来信"),X+794,Y+208,23,Ink,0,321,1,true);
        for(int I=0;I<Tide::StoryCount;++I)
        {
            const double U=Y+254+I*43.;
            const bool Done=I<S.Chapter,Current=I==S.Chapter;
            Dot(X+804,U,12,Done?Sea:Current?Coral:Rule);
            Txt(Done?TEXT("✓"):N(I+1),X+804,U,15,Done||Current?Fresh:Muted,1,20,1,true);
            Txt(Tide::Chapters[I].Name,X+830,U,19,Current?Sea:Done?Ink:Muted,0,278,1,Current);
            if(I<Tide::StoryCount-1)Stroke(X+804,U+14,X+804,U+29,2,Rule);
        }
        return;
    }
    if(Tab==1)
    {
        TArray<int> Queue;
        int Hours=0;
        for(const auto& B:L.Places)if(B.Hours>0){Queue.Add(B.Id);Hours+=B.Hours;}
        Queue.StableSort([&](int A,int B){return L.ById(A)->Priority>L.ById(B)->Priority;});
        const int Crews=2+FMath::Min(4,L.People.Num()/14);
        HarborCivic::Metric(*this,X+34,Y+173,353,TEXT("待办工程"),N(Queue.Num())+TEXT(" 项"),Hammer);
        HarborCivic::Metric(*this,X+408,Y+173,353,TEXT("剩余施工量"),N(Hours)+TEXT(" 工时"),Tools,Amber);
        HarborCivic::Metric(*this,X+782,Y+173,354,TEXT("工班并行上限"),N(Crews)+TEXT(" 个项目"),Friends);
        Txt(TEXT("优先项目先开工，同一优先级按委托顺序推进。"),X+39,Y+285,18,Muted,0,1089);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Queue.Num()-1)/5));
        for(int K=0;K<5&&K+P.Scroll*5<Queue.Num();++K)
        {
            const auto& B=*L.ById(Queue[K+P.Scroll*5]);
            const double U=Y+311+K*54.;
            const int Total=B.Upgrade?FMath::Max(1,Tide::Plans[B.Kind].Hours/2):FMath::Max(1,Tide::Plans[B.Kind].Hours);
            Round(X+34,U,1102,48,13,Fresh);
            Drawing(B.Kind,X+64,U+24,53);
            Txt(FString(Tide::Plans[B.Kind].Label)+(B.Upgrade?TEXT(" · 升级"):TEXT("")),X+101,U+17,19,Ink,0,317,1,true);
            Meter(X+102,U+35,306,4,1.-double(B.Hours)/Total,Sea,Rule);
            Txt(TEXT("余 ")+N(B.Hours)+TEXT(" 工时"),X+439,U+25,18,Amber,0,153,1,true);
            Button(X+615,U+7,125,34,FString(TEXT("顺序 · "))+HarborCivic::Priority(B.Priority),TEXT("Priority"),B.Id,0,B.Priority==2?Selected:OnLight);
            Button(X+761,U+7,163,34,TEXT("查看工程"),TEXT("Inspect"),B.Id,0,OnLight,Book);
            Button(X+941,U+7,176,34,TEXT("去施工现场"),TEXT("GoTo"),B.Id,0,Primary,Hammer);
        }
        if(Queue.IsEmpty())
        {
            Icon(Hammer,X+585,Y+374,88,1,-12);
            Txt(TEXT("工班今天可以歇一歇"),X+585,Y+459,27,Sea,1,1000,1,true);
            Txt(TEXT("所有委托都已完工。新的图纸会从这里开始。"),X+585,Y+503,19,Muted,1,1000);
        }
        Paging(X+38,Y+610,715,Queue.Num(),5);
        PageButton(X+789,Y+606,329,45,TEXT("翻开建造图册"),EPage::Build,Book,Primary);
        return;
    }
    if(Tab==2)
    {
        TArray<int> Workplaces;
        int Adults=0,Employed=0,Payroll=0;
        for(const auto& R:L.People)if(R.Adult()){++Adults;if(R.Work){++Employed;Payroll+=R.Wage;}}
        for(const auto& B:L.Places)if(Tide::Plans[B.Kind].Jobs>0)Workplaces.Add(B.Id);
        Workplaces.StableSort([&](int A,int B){return L.ById(A)->Priority>L.ById(B)->Priority;});
        HarborCivic::Metric(*this,X+34,Y+173,353,TEXT("成年在岗"),Ratio(Employed,Adults)+TEXT(" 人"),Friends);
        HarborCivic::Metric(*this,X+408,Y+173,353,TEXT("开放岗位"),N(L.Jobs())+TEXT(" 个"),Tools);
        HarborCivic::Metric(*this,X+782,Y+173,354,TEXT("当前日工资"),Money(Payroll),Coin,Amber);
        Txt(TEXT("提高优先级可先招聘。私人产业由居民自行经营。"),X+39,Y+285,18,Muted,0,1095);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Workplaces.Num()-1)/5));
        for(int K=0;K<5&&K+P.Scroll*5<Workplaces.Num();++K)
        {
            const auto& B=*L.ById(Workplaces[K+P.Scroll*5]);
            const double U=Y+311+K*54.;
            const int Maximum=Tide::Plans[B.Kind].Jobs+B.Level-1;
            const int Target=FMath::Min(B.TargetJobs,Maximum);
            const bool Editable=B.Ready()&&!B.Owner;
            Round(X+34,U,1102,48,13,Fresh);
            Drawing(B.Kind,X+63,U+24,52);
            Txt(Tide::Plans[B.Kind].Label,X+100,U+17,19,Ink,0,247,1,true);
            Txt(B.Owner?TEXT("私人产业"):HarborCivic::Status(B),X+100,U+38,14.5,Muted,0,248);
            Txt(TEXT("在岗 ")+Ratio(B.Jobs,B.JobSlots()),X+371,U+25,17,Sea,0,168,1,true);
            Button(X+550,U+7,34,34,TEXT("−"),TEXT("Jobs"),B.Id,-1,OnLight,-1,Editable&&Target>0);
            Txt(N(Target)+TEXT(" 席"),X+636,U+25,18,Ink,1,88,1,true);
            Button(X+689,U+7,34,34,TEXT("+"),TEXT("Jobs"),B.Id,1,OnLight,-1,Editable&&Target<Maximum);
            Button(X+746,U+7,146,34,FString(TEXT("招聘 · "))+HarborCivic::Priority(B.Priority),TEXT("Priority"),B.Id,0,B.Priority==2?Selected:OnLight);
            Button(X+911,U+7,206,34,TEXT("查看设施"),TEXT("Inspect"),B.Id,0,OnLight,Book);
        }
        if(Workplaces.IsEmpty())Txt(TEXT("新建农场、商店或工坊后，就能在这里安排岗位。"),X+585,Y+423,23,Muted,1,1000);
        Paging(X+38,Y+610,1090,Workplaces.Num(),5);
        return;
    }
    FTIPlace* Site=L.ById(P.Focus);
    if(!Site)
    {
        for(auto& B:L.Places)if(B.Hours>0){Site=&B;break;}
        if(!Site&&!L.Places.IsEmpty())Site=&L.Places[0];
        if(Site)P.Focus=Site->Id;
    }
    if(!Site)
    {
        Txt(TEXT("先把第一张图纸交给工班吧。"),X+585,Y+326,27,Sea,1,1040,1,true);
        PageButton(X+383,Y+413,404,52,TEXT("翻开建造图册"),EPage::Build,Book,Primary);
        return;
    }
    const auto& B=*Site;
    const auto& Plan=Tide::Plans[B.Kind];
    Round(X+34,Y+174,334,474,20,Deep);
    Mask(7,X+47,Y+184,308,229,Mint,.22);
    Drawing(B.Kind,X+201,Y+286,231);
    Txt(Plan.Label,X+201,Y+421,29,Wheat,1,294,1,true);
    Txt(FString(Tide::Styles[FMath::Clamp(B.Style,0,int(Tide::CountStyles)-1)])+TEXT("  ·  等级 ")+N(B.Level),X+201,Y+458,18,Mint,1,290);
    Lines(Plan.Info,X+59,Y+502,19,284,Paper,1.5,3);
    Button(X+57,Y+590,288,39,TEXT("换一种街区外观"),TEXT("Look"),B.Id,0,OnDark,Cottage);
    Txt(HarborCivic::Status(B),X+393,Y+191,24,B.Hours>0?Amber:B.Online?Sea:Red,0,722,1,true);
    FString Ownership=TEXT("村社经营");
    if(B.Owner){const auto* ResidentOwner=L.Person(B.Owner);Ownership=ResidentOwner?ResidentOwner->Name+TEXT(" 的私人产业"):FString(TEXT("私人产业"));}
    else if(B.Protected)Ownership=TEXT("公共村产");
    Txt(Ownership+TEXT("  ·  地块 (")+N(B.Cell.X)+TEXT(", ")+N(B.Cell.Y)+TEXT(")"),X+394,Y+226,17,Muted,0,720);
    HarborCivic::Metric(*this,X+391,Y+252,235,TEXT("日常维护"),Money(B.CostPerDay()),Coin,Amber);
    HarborCivic::Metric(*this,X+646,Y+252,235,TEXT("当前岗位"),Ratio(B.Jobs,B.JobSlots()),Friends);
    HarborCivic::Metric(*this,X+901,Y+252,235,TEXT("今日发货"),N(B.Output)+TEXT(" 份"),Crate);
    Round(X+391,Y+354,745,95,17,Soft);
    const int Maximum=Plan.Jobs?Plan.Jobs+B.Level-1:0;
    const int Target=FMath::Min(B.TargetJobs,Maximum);
    const bool EditJobs=B.Ready()&&!B.Owner&&Plan.Jobs>0;
    Txt(TEXT("招聘上限"),X+410,Y+380,18,Ink,0,180,1,true);
    Txt(Plan.Jobs?TEXT("按居民距离、技能与优先级分配"):TEXT("这处设施无需常驻岗位"),X+410,Y+418,16,Muted,0,317);
    Button(X+746,Y+378,35,35,TEXT("−"),TEXT("Jobs"),B.Id,-1,Neutral,-1,EditJobs&&Target>0);
    Txt(N(Target)+TEXT(" / ")+N(Maximum)+TEXT(" 席"),X+870,Y+396,23,Sea,1,163,1,true);
    Button(X+958,Y+378,35,35,TEXT("+"),TEXT("Jobs"),B.Id,1,Neutral,-1,EditJobs&&Target<Maximum);
    Button(X+1007,Y+378,110,35,HarborCivic::Priority(B.Priority),TEXT("Priority"),B.Id,0,B.Priority==2?Selected:Neutral);
    if(B.Hours>0)
    {
        const int Total=B.Upgrade?FMath::Max(1,Plan.Hours/2):FMath::Max(1,Plan.Hours);
        Txt(TEXT("工班正在推进这份委托"),X+394,Y+480,20,Ink,0,700,1,true);
        Txt(TEXT("剩余 ")+N(B.Hours)+TEXT(" 工时  ·  施工顺序 ")+HarborCivic::Priority(B.Priority),X+394,Y+517,18,Muted,0,700);
        Meter(X+394,Y+545,720,9,1.-double(B.Hours)/Total,Sea,Rule);
    }
    else if((B.Kind==Tide::Farm||B.Kind==Tide::Greenhouse)&&!B.Owner)
    {
        Txt(TEXT("下次种植作物"),X+394,Y+484,20,Ink,0,293,1,true);
        const int Crop=FMath::Clamp(B.Crop,0,5);
        Good(Crop,X+740,Y+502,58);
        Stepper(X+788,Y+485,329,Tide::Goods[Crop].Label,TEXT("Crop"),B.Id);
        Txt(TEXT("农场在每日 09:00 采购种子并安排产出。"),X+394,Y+535,17,Muted,0,720);
    }
    else
    {
        Txt(TEXT("设施札记"),X+394,Y+480,20,Ink,0,720,1,true);
        FString Note;
        if(Tide::IsHome(B.Kind))Note=TEXT("住户 ")+Ratio(L.Occupants(B.Id),B.Capacity())+TEXT(" 人。空置房间会吸引新邻居。 ");
        else if(B.Kind==Tide::Warehouse)Note=TEXT("本岛库存 ")+Ratio(L.StockTotal(),L.StockCap())+TEXT("。仓储与生产货运共用这份空间。");
        else if(Plan.Group==3)Note=TEXT("工坊使用本岛仓原料。当前可支持 ")+N(G.BatchesFor(B))+TEXT(" 批基础配方，货物到仓后才能继续加工。");
        else if(B.Kind==Tide::Field)Note=B.Crop<0?TEXT("空菜畦正等着种子。前往田边，亲手播种和浇水。"):B.Ripe()?TEXT("这块菜畦已经成熟，前往田边就可以收获。"):TEXT("作物正在生长。走近浇水能提早成熟并增加收成。");
        else Note=B.Owner?TEXT("店主自行承担投资，岗位和经营由居民安排。村社按本岛税率获得收入。"):TEXT("维护费与工资会在每日晚间结算。优先设施会先获得招聘和施工安排。");
        Lines(Note,X+394,Y+517,18,720,Muted,1.48,2);
    }
    const int UpgradeFee=Plan.Cost*(B.Level+1)/3;
    const bool Upgrade=B.Kind!=Tide::Hall&&!B.Owner&&B.Ready()&&B.Level<3&&S.Wallet>=UpgradeFee;
    const bool Toggle=!B.Owner&&B.Hours==0&&!B.Protected&&!Tide::IsHome(B.Kind)&&!Tide::IsRoad(B.Kind)&&B.Kind!=Tide::Warehouse;
    const bool Recycle=!B.Protected&&!B.Owner&&(!Tide::IsHome(B.Kind)||L.Occupants(B.Id)==0)&&(B.Kind!=Tide::Warehouse||L.StockTotal()<=L.StockCap()-120*B.Level);
    Button(X+391,Y+589,174,43,TEXT("前往设施"),TEXT("GoTo"),B.Id,0,Primary,Boat);
    Button(X+582,Y+589,174,43,B.Level>=3?TEXT("已达三级"):TEXT("升级 ")+N(UpgradeFee),TEXT("Upgrade"),B.Id,0,Special,Hammer,Upgrade);
    Button(X+773,Y+589,174,43,B.Online?TEXT("暂停营业"):TEXT("恢复营业"),TEXT("Toggle"),B.Id,0,OnLight,-1,Toggle);
    Button(X+964,Y+589,172,43,TEXT("回收 ")+N(G.Refund(B)),TEXT("SellBuilding"),B.Id,0,OnLight,-1,Recycle);
}
