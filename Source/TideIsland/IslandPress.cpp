#include "IslandPress.h"
#include "HarborNews.h"
#include "HarborHUD.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
namespace
{
// What fills the lower corner of page one. Nobody checks these.
const TCHAR* const OddNotes[]={
 TEXT("失物招领：左脚人字拖一只，请到码头认领。"),TEXT("渔业部长再次声明，上周脱钩那条鱼真有一米二。"),TEXT("菜市场的橘猫连续三周当选最佳店员。"),TEXT("码头旗杆国旗挂反三天，今晨已纠正。"),
 TEXT("教育部长预报今日晴朗，建议出门带伞。"),TEXT("政府唯一的打印机卡纸送修，今日暂停印发公文。"),TEXT("熟椰子坠落砸凹邮筒，邮政处申请采购安全帽。"),TEXT("金沙国老乔昨晚连发八条动态晒新游艇。"),
 TEXT("一只芦花公鸡闯入跑道散步，早班机延误十分钟。"),TEXT("全国首次出现交通拥堵，现场共有三辆车。"),TEXT("工程部长回应栈桥倾角质疑：水平仪量过，是海浪斜。"),TEXT("寻物启事：昨日在栈桥借走鱼竿的朋友请归还。"),
 TEXT("本报昨日误将阵雨印成晴天，特向读者致歉。"),TEXT("有游客在路口打听市中心在哪，他脚下就是。"),TEXT("前总统老范院里的木瓜熟了，共计两个。"),TEXT("全国象棋决赛因大风吹翻棋盘顺延至明日。"),
 TEXT("海龟慢吞吞横穿环岛路，来往车辆耐心等候四十分钟。"),TEXT("傍晚渡轮晚点八分钟，船长解释当时晚霞太好看。"),TEXT("会堂麦克风终于修好，本周例会时长随之翻倍。"),TEXT("有钓友在浅水区钓起旧轮胎一只，正在寻找失主。"),
 TEXT("央行催缴通知措辞过于客气，收件人误以为是拜年信。"),TEXT("小学作文题《我的家乡》，全班同学不约而同写了螃蟹。"),TEXT("本报长期征集读者趣闻，一经采用稿酬椰子两颗。"),TEXT("昨日遗失在长椅上的钱包已完璧归赵，内有零钱三块。"),
 TEXT("旅游部长官号涨粉至 313 人，新增关注者系其母亲。"),TEXT("午后海风凉爽，电视台因观众全都下海游泳暂停播映两小时。"),TEXT("长老会提议把广场舞推迟半小时，避开傍晚涨潮声。"),TEXT("一头家猪今晨游到对面礁石，午饭前又自己游了回来。"),
 TEXT("便利店新进一批雨伞，店员凭经验保证近期不会下雨。"),TEXT("外交部长今日连赶三场使馆午宴，晚饭表示免了。"),TEXT("灯塔昨晚检修两小时，夜航渔船改看码头路灯进港。"),TEXT("海鸟在限速牌顶筑巢孵蛋，该路段临时改用口头提醒。"),
 TEXT("昨夜轻微震感已查明原因：隔壁仓库在挪冰柜。"),TEXT("本报诚聘见习记者一名，自备自行车者优先。"),TEXT("诊所温馨提示：请勿徒手逗弄椰子蟹，本周已包扎六人。"),TEXT("一对新人在渡轮甲板举办婚礼，新郎全程扶栏晕船。"),
 TEXT("外地游客报警称海水突然消失，警局解释系正常退潮。"),TEXT("沙滩排球友谊赛未能决出胜负，比赛用球已随潮水漂走。"),TEXT("消防队耗时四十分钟从椰子树顶抱下一只猫。"),TEXT("国家图书馆现有藏书二百零三册，今日外借一册。")};
constexpr int OddCount=UE_ARRAY_COUNT(OddNotes);
}
void Print(FSim& G,int Icon,int Weight,const FString& Text,bool Good)
{
    auto& Q=G.S.Press;
    for(const auto& Old:Q.Stories){if(Old.Day!=G.S.Day)break;if(Old.Text==Text||Old.Icon==Icon&&Old.Weight==Weight&&Weight<30)return;} // one of a kind a day is enough
    FTIStory One;One.Day=G.S.Day;One.Icon=Icon;One.Weight=Weight;One.Text=Text;One.Good=Good;Q.Stories.Insert(One,0);if(Q.Stories.Num()>90)Q.Stories.SetNum(90);
}
TArray<const FTIStory*> PaperOf(const FSim& G,int Day)
{
    TArray<const FTIStory*> Out;for(const auto& One:G.S.Press.Stories)if(One.Day==Day)Out.Add(&One);
    Out.StableSort([](const FTIStory& A,const FTIStory& B){return A.Weight>B.Weight;});return Out;
}
int Unread(const FSim& G){int Count=0;for(const auto& One:G.S.Press.Stories){if(One.Day<=G.S.Press.Read)break;Count+=One.Weight>=30;}return Count;}
struct FPressModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Press");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Press;if(Q.Started)return;Q=FTIPress();Q.Started=FMath::Max(1,G.S.Day);
        if(G.S.Day==1){Print(G,Harbor::EmbassyIcon,100,G.S.Nation.Name+TEXT("昨日正式独立，全岛今日照常开工。"));Print(G,Harbor::Newspaper,5,TEXT("本报今日创刊，后续视纸张库存不定期加印。"));}
    }
    void Morning(FSim& G)override
    {
        auto& Q=G.S.Press;const int People=G.S.Population();
        static const int Round[]={30,50,75,100,150,200,250,300,400,500,600};for(int N:Round)if(People>=N&&Q.Crowd<N){Q.Crowd=N;Print(G,Harbor::Friends,N>=100?88:58,FString::Printf(TEXT("全国人口突破 %d 人。"),N));}
        TArray<int> Free;for(int I=0;I<OddCount;++I)if(!Q.Odd.Contains(I))Free.Add(I);
        if(Free.Num()){const int Pick=Free[(uint32(G.S.Day)*2654435761u>>16)%uint32(Free.Num())];Q.Odd.Add(Pick);if(Q.Odd.Num()>28)Q.Odd.RemoveAt(0);Print(G,Harbor::Newspaper,5,OddNotes[Pick]);}
        if(G.S.Weather==Heat)Print(G,Harbor::Heatwave,18,TEXT("今日高温酷暑，诊所提醒国民注意防暑补水。"),false);
    }
    bool Valid(const FTISession& S)const override{return S.Press.Stories.Num()<=90&&S.Press.Odd.Num()<=OddCount&&!S.Press.Odd.ContainsByPredicate([](int I){return I<0||I>=OddCount;});}
    void React(FSim& G,const FTideEvent& E)override
    {
        using namespace Harbor;auto F=[&](int Icon,int Weight,const FString& Text,bool Good=true){Print(G,Icon,Weight,Text,Good);};
        const auto Who=[&]{return FString(FactionNames[FMath::Clamp(E.A,0,CountFactions-1)]);};const auto From=[&](int C){return FString(CountryNames[FMath::Clamp(C,0,CountCountries-1)]);};
        const auto What=[&]{return FString(Plans[FMath::Clamp(E.A,0,CountKinds-1)].Label);};
        switch(E.Kind)
        {
        case EHappen::FirmOpened:F(Shopfront,26,FString(TEXT("新店筹建："))+What()+TEXT("动工，业主自筹资金。"));break;
        case EHappen::FirmClosed:F(Shopfront,46,What()+TEXT("经营不善宣告倒闭，员工另谋出路。"),false);break;
        case EHappen::BankRun:F(Harbor::Bank,92,TEXT("银行门口排起长队，储户争相提款，放贷业务暂停。"),false);break;
        case EHappen::BankFailed:F(Harbor::Bank,98,TEXT("银行宣告破产，国民存款损失 ")+Yuan(E.B)+TEXT("。"),false);break;
        case EHappen::DealKept:F(Handshake,62,From(E.B)+TEXT("的")+Goods[FMath::Clamp(E.A,0,CountItems-1)].Label+TEXT("长单如期交付。"));break;
        case EHappen::DealLost:F(Container,66,From(E.B)+TEXT("的")+Goods[FMath::Clamp(E.A,0,CountItems-1)].Label+TEXT("长单逾期违约，外方表示不满。"),false);break;
        case EHappen::RightsSold:F(Harbor::Fish,60,From(E.A)+FString::Printf(TEXT("购得 %d 天捕鱼权，本地渔民表示担忧。"),E.B));break;
        case EHappen::CableCut:F(Wifi,82,TEXT("海底光缆受损中断，全岛网络通信受阻。"),false);break;
        case EHappen::PoacherCaught:F(Radar,55,TEXT("海警巡逻船查扣一艘越境偷捕渔船。"));break;
        case EHappen::RocketUp:F(Rocket,E.A?92:90,E.A?TEXT("商业火箭顺利升空，全岛国民驻足观看。"):TEXT("火箭升空后坠入外海，所幸无人员伤亡。"),E.A!=0);break;
        case EHappen::RouteOpened:F(Plane,86,TEXT("直飞")+From(E.A)+TEXT("航线正式通航。"));break;
        case EHappen::DemandMet:F(Megaphone,48,Who()+TEXT("诉求得以落实，派系代表表示满意。"));break;
        case EHappen::DemandFailed:F(Megaphone,64,Who()+TEXT("诉求逾期未决，派系支持度下滑。"),false);break;
        case EHappen::Elected:F(Vote,99,E.A?FString::Printf(TEXT("大选揭晓，总统以 %d%% 得票率成功连任。"),E.B):FString::Printf(TEXT("大选揭晓，总统得票率仅 %d%%，未能连任。"),E.B),E.A!=0);break;
        case EHappen::EnvoyAnswered:F(EmbassyIcon,54,E.B?TEXT("总统府应允")+From(E.A)+TEXT("特使提议，晚宴气氛融洽。"):TEXT("总统府婉拒")+From(E.A)+TEXT("特使提议，会谈草草收场。"),E.B!=0);break;
        case EHappen::CouncilHeld:F(Globe2,80,E.A==0?TEXT("总统在国际大会呼吁关注海平面上升，全场肃然。"):E.A==1?TEXT("总统在国际大会广交盟友，多国代表上前寒暄。"):TEXT("总统在国际大会保持低调，未作公开发言。"));break;
        case EHappen::FireOut:F(Flame,E.B?56:78,What()+(E.B?TEXT("突发火情，消防队及时扑灭。"):TEXT("大火失控焚毁，所幸无人伤亡。")),E.B!=0);break;
        case EHappen::CrimeDone:if(const auto* B=G.S.Lands[0].ById(E.Id))F(PoliceIcon,E.A?34:46,Plans[B->Kind].Label+(E.A?FString(TEXT("发生窃案，嫌犯被当场抓获。")):FString(TEXT("发生窃案，损失 "))+Yuan(E.B)+TEXT("。")),E.A!=0);break;
        case EHappen::Outbreak:F(HospitalIcon,84,TEXT("岛上出现登革热病例，卫生部门呼吁清理积水。"),false);break;
        case EHappen::OutbreakOver:F(HospitalIcon,50,FString::Printf(TEXT("登革热疫情结束，累计确诊 %d 人。"),E.B));break;
        case EHappen::Flooded:if(E.B>0)F(Harbor::Wave,72,FString::Printf(TEXT("天文大潮漫上低洼海岸，%d 处地块受淹。"),E.B),false);break;
        case EHappen::LevelRaised:F(Star,76,FString(TEXT("全国"))+ServiceNames[FMath::Clamp(E.A,0,CountServices-1)]+FString::Printf(TEXT("评级升至 %d 级。"),E.B));break;
        case EHappen::Devalued:F(Percent,96,FString::Printf(TEXT("贝元汇率下调，1 美元现兑 %.1f 贝元。"),E.B*.01),false);break;
        case EHappen::MoneyPrinted:F(Harbor::Bank,70,TEXT("央行连夜增发货币，市场担忧物价上涨。"),false);break;
        case EHappen::Ranked:if(E.A!=E.B)F(Trophy,E.A<E.B?68:44,FString(E.A<E.B?TEXT("国家综合排名升至第 "):TEXT("国家综合排名跌至第 "))+N(E.A)+TEXT(" 名。"),E.A<E.B);break;
        case EHappen::StormPassed:F(Harbor::Storm,94,E.B>0?FString::Printf(TEXT("台风过境，全岛 %d 栋建筑受损待修。"),E.B):FString(TEXT("台风擦边过境，岛上建筑安然无恙。")),E.B<=0);break;
        case EHappen::LawPassed:F(Law,58,FString(TEXT("《"))+Laws[FMath::Clamp(E.A,0,CountLaws-1)].Name+TEXT("》今日正式生效。"));break;
        case EHappen::LawEnded:F(Law,42,FString(TEXT("《"))+Laws[FMath::Clamp(E.A,0,CountLaws-1)].Name+TEXT("》今日正式废止。"));break;
        case EHappen::TaxSet:F(Receipt,40,FString(TaxNames[FMath::Clamp(E.A,0,CountTaxes-1)])+(E.A==TaxVisitor?FString::Printf(TEXT("调整为 %d 贝元。"),E.B):FString::Printf(TEXT("调整为 %d%%。"),E.B)));break;
        case EHappen::BuildDone:if(Large(E.A)||E.A==Hospital||E.A==School||E.A==Police||E.A==Clinic||E.A==FireHouse)F(Hammer,Large(E.A)?74:52,What()+TEXT("竣工落成。"));break;
        case EHappen::Born:F(Harbor::Heart,28,TEXT("昨夜岛上迎来了新出生的国民。"));break;
        default:break;
        }
    }
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::NewsPages(UI,Page);}
};
FModule& PressModule(){static FPressModule Module;return Module;}
}
