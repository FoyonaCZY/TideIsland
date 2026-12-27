#include "HarborTerms.h"
#include "HarborKit.h"
#include "HarborState.h"
#include "IslandCaptain.h"
#include "IslandCompany.h"
#include "IslandEconomics.h"
#include "IslandGuide.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Harbor
{
const TCHAR* TermGroupNames[TermGroups]={TEXT("国家"),TEXT("经济"),TEXT("财政"),TEXT("对外"),TEXT("页面")};
const TArray<FTerm>& AllTerms()
{
    static const TArray<FTerm> All={
    {TEXT("国库"),TEXT("政府的贝元。工资、拨款与国营建设都从这里支出。"),0,EPage::Treasury,0},
    {TEXT("外汇"),TEXT("政府的美元储备。进口燃油、药品与设备须以美元支付。"),0,EPage::Treasury,1},
    {TEXT("人口"),TEXT("有空房、有岗位、生活安稳，就会有新国民迁入。"),0,EPage::Nation,0},
    {TEXT("支持率"),TEXT("由派系好感与国民心情决定。每 56 天大选，得票过半方可连任。"),0,EPage::Politics,0},
    {TEXT("日结"),TEXT("每晚结算当日收支。空格暂停，1、2、3 调节速度。"),0,EPage::Calendar,0},
    {TEXT("目标"),TEXT("达成后可领取奖励，并解锁新的建筑。如何达成由你决定。"),0,EPage::Journal,0},
    {TEXT("排名"),TEXT("由收入、健康、教育、治安、环境与心情综合评定。"),0,EPage::Nation,2},
    {TEXT("公共服务"),TEXT("供给超过需求便会升级；削减拨款会降低效率。"),0,EPage::Nation,0},
    {TEXT("派系"),TEXT("国民分属六个派系，各有在意的事。点击头像查看好感来源。"),0,EPage::Politics,0},
    {TEXT("诉求"),TEXT("按期满足可提升该派系好感，逾期则下降。"),0,EPage::Politics,0},
    {TEXT("法令"),TEXT("每项法令都有人赞成、有人反对，部分需每日拨款维持。"),0,EPage::Politics,1},
    {TEXT("提案"),TEXT("企业、外国与工会提出的请求。批准或驳回皆可，逾期作废。"),0,EPage::Desk,0},
    {TEXT("大潮"),TEXT("每 14 天一次，低洼地带需靠海堤与红树林防护。"),0,EPage::Weather,0},

    {TEXT("国营"),TEXT("国库出资建造，盈亏归国库。"),1,EPage::Build,0},
    {TEXT("民营"),TEXT("只划出地块，由投资人出资建造并经营。学校、医院、水电同样可以，由业主向国民收费。"),1,EPage::Build,0},
    {TEXT("招商"),TEXT("地块已划出，等待投资人接手。预计回本越快，来得越快。"),1,EPage::Build,0},
    {TEXT("造价"),TEXT("贝元付人工与本地材料，美元付进口建材，两笔都要付。民营由投资人支付。"),1,EPage::Build,0},
    {TEXT("回本"),TEXT("按当前生意估算，赚回造价所需的天数。超出投资人可接受的天数，便无人投资。地段不同，天数也不同。"),1,EPage::Build,0},
    {TEXT("利润不足"),TEXT("预计回本过慢，投资人不愿接手。可等待行情好转，或拆除地块另作他用。"),1,EPage::Economy,1},
    {TEXT("招租"),TEXT("原业主倒闭后留下的空铺，等待他人接手。"),1,EPage::Economy,1},
    {TEXT("日产值"),TEXT("全国一天生产与服务的总值。"),1,EPage::Economy,0},
    {TEXT("物价"),TEXT("以建国当日为 100%。涨幅超过工资，国民的实际收入便会下降。"),1,EPage::Economy,0},
    {TEXT("物价成因"),TEXT("向右推高物价，向左压低物价。"),1,EPage::Economy,0},
    {TEXT("失业率"),TEXT("有劳动能力却没有岗位的国民占比。"),1,EPage::Economy,0},
    {TEXT("日均工资"),TEXT("由企业抢人决定：人手紧缺便上涨，人手富余则停滞。"),1,EPage::Economy,0},
    {TEXT("业主"),TEXT("国民或外国公司。外国公司的利润会汇往海外。"),1,EPage::Economy,1},
    {TEXT("日利润"),TEXT("收入减去进货、工资、利息与税。连亏十天便会倒闭。"),1,EPage::Economy,1},
    {TEXT("贷款"),TEXT("企业向银行借的钱。利率越高，利息越重。"),1,EPage::Economy,4},
    {TEXT("空缺岗位"),TEXT("尚未招到人的岗位。空缺越多，工资涨得越快。"),1,EPage::Economy,2},
    {TEXT("公务员日薪"),TEXT("国营单位的工资，由国库支付。低于市场价，人手会流向民营企业。"),1,EPage::Economy,2},
    {TEXT("入住率"),TEXT("已住满的床位占比。越高，房租涨得越快，也越有人愿意建房。"),1,EPage::Economy,3},
    {TEXT("人均日租"),TEXT("国民每日支付的房租，随入住率与工资涨跌。"),1,EPage::Economy,3},
    {TEXT("建房回本"),TEXT("低于投资人可接受的天数，便会有人出资建房。"),1,EPage::Economy,3},
    {TEXT("银行信心"),TEXT("低于 40 停止放贷；跌至 12 银行破产，准备金越高存款损失越小。"),1,EPage::Economy,4},
    {TEXT("利率"),TEXT("调高可压低物价并稳汇率，但贷款与国债利息变贵，投资随之放缓。"),1,EPage::Economy,4},
    {TEXT("实际利率"),TEXT("名义利率减去近期物价涨幅。长期为负会削弱储蓄与银行信心。"),1,EPage::Economy,4},
    {TEXT("准备金"),TEXT("银行须留存、不得放贷的存款比例。调高更稳，可贷的钱更少。"),1,EPage::Economy,4},
    {TEXT("可贷"),TEXT("银行还能借出的钱。为零时，国民难以开店建房。"),1,EPage::Economy,4},

    {TEXT("国营比重"),TEXT("在国营单位工作的人占全部就业的比例。"),1,EPage::Economy,5},
    {TEXT("国营效率"),TEXT("国营比重超过七成后逐步下降：没有竞争，干多干少一个样。"),1,EPage::Economy,5},
    {TEXT("民间投资"),TEXT("决定谁能开办企业。禁止后，一切建设都要由国库出资。"),1,EPage::Economy,5},
    {TEXT("物价管制"),TEXT("限制售价并停涨房租。商家利润下降，压住的涨价会在放开后释放。"),1,EPage::Economy,5},
    {TEXT("民营工资"),TEXT("由企业自行决定，或统一为公务员日薪。"),1,EPage::Economy,5},
    {TEXT("国有化"),TEXT("将全部民营产业收归国库。补偿越少，业主与银行损失越大。"),1,EPage::Economy,5},
    {TEXT("私有化"),TEXT("将国营产业全部出售，盈亏与收费改由业主负责。"),1,EPage::Economy,5},

    {TEXT("所得税"),TEXT("从国民工资中扣除。调高会减少国民的实际收入。"),2,EPage::Treasury,0},
    {TEXT("企业税"),TEXT("对企业利润征收。超过 14% 会引起商会不满。"),2,EPage::Treasury,0},
    {TEXT("关税"),TEXT("向进口征税可保护本土生产，过高会推升物价并招致走私与报复。"),2,EPage::Treasury,0},
    {TEXT("旅客税"),TEXT("按入境游客人头征收。"),2,EPage::Treasury,0},
    {TEXT("房产税"),TEXT("对民营房屋与店铺征收，地段越好，税额越高。"),2,EPage::Treasury,0},
    {TEXT("预算"),TEXT("拨款比例决定服务效率，100% 为标准。"),2,EPage::Treasury,0},
    {TEXT("公务员"),TEXT("国营单位的日薪。低于市场价，人手会流向民营企业。"),2,EPage::Treasury,0},
    {TEXT("汇率"),TEXT("1 美元可兑的贝元。本币贬值利好出口与旅游，但进口会变贵。"),2,EPage::Treasury,2},
    {TEXT("结汇"),TEXT("创汇换成贝元入库的比例。过高易致货币超发与外逃，留汇可降进口成本。"),2,EPage::Treasury,2},
    {TEXT("兑换"),TEXT("央行在汇市买卖美元：卖汇回笼贝元稳汇率，买汇补充储备。"),2,EPage::Treasury,2},
    {TEXT("印钞"),TEXT("增发货币可解燃眉之急，随后数周将推高全岛物价。"),2,EPage::Treasury,2},
    {TEXT("国债"),TEXT("向国内发债回笼闲钱，每日按利率与负债水平付息。"),2,EPage::Treasury,3},
    {TEXT("借贷上限"),TEXT("国库最多可以欠下的本金。"),2,EPage::Treasury,3},
    {TEXT("外债"),TEXT("欠外国的美元与货币互换，按期以外汇偿还。"),2,EPage::Treasury,3},
    {TEXT("货币互换"),TEXT("外汇告急时向友好国家借入美元救急，日后分期归还。"),2,EPage::Treasury,3},

    {TEXT("国际价格"),TEXT("每箱售出可得的美元，每日波动。"),3,EPage::Trade,0},
    {TEXT("自动出口"),TEXT("开启后每日自动装船，按国际价格售出。"),3,EPage::Trade,0},
    {TEXT("保留"),TEXT("自动出口时留下的库存，供国内使用。"),3,EPage::Trade,0},
    {TEXT("日运力"),TEXT("码头每日最多装卸的箱数。"),3,EPage::Trade,0},
    {TEXT("长单"),TEXT("按约定价格分批交货。逾期须赔付，并影响国际信誉。"),3,EPage::Trade,1},
    {TEXT("过境费"),TEXT("途经海峡与领空的船只航班均可收费；费率过高会导致绕航。"),3,EPage::Transit,0},
    {TEXT("渔权"),TEXT("出售捕鱼权可快速创汇，但会消耗鱼群并引起渔民不满。"),3,EPage::Transit,0},
    {TEXT("鱼群"),TEXT("捕捞越多数量越少，渔获随之下降。"),3,EPage::Transit,0},
    {TEXT("方便旗"),TEXT("允许外国船只悬挂本国国旗并缴费，会降低国际信誉。"),3,EPage::Transit,0},
    {TEXT("客源"),TEXT("游客来自哪些国家。"),3,EPage::Tourism,0},
    {TEXT("缺口"),TEXT("游客想要却没有得到满足的需求。"),3,EPage::Tourism,0},
    {TEXT("签证"),TEXT("越宽松，入境游客越多。"),3,EPage::Tourism,1},
    {TEXT("起降费"),TEXT("向航空公司收取的费用；负数即为补贴，用来留住航线。"),3,EPage::Tourism,1},
    {TEXT("信誉"),TEXT("履约上升，违约下降。过低时，外国航空公司不愿开航。"),3,EPage::Abroad,0},
    {TEXT("条约"),TEXT("签署后，双方须持续履行各自的条件。"),3,EPage::Abroad,0},

    {TEXT("建造"),TEXT("全部建筑都在这里。建什么、建在哪、建不建，都由你决定。"),4,EPage::Build,0},
    {TEXT("国情"),TEXT("公共服务、国民名册与世界排名。"),4,EPage::Nation,0},
    {TEXT("经济"),TEXT("企业、就业、住房与银行的运行状况。"),4,EPage::Economy,0},
    {TEXT("财政"),TEXT("税收、预算、外汇、央行与债务。"),4,EPage::Treasury,0},
    {TEXT("贸易"),TEXT("出口物资，签订长单。"),4,EPage::Trade,0},
    {TEXT("过境"),TEXT("向过往船只与航班收费，出售渔权。"),4,EPage::Transit,0},
    {TEXT("旅游"),TEXT("游客、航线与签证。"),4,EPage::Tourism,0},
    {TEXT("政治"),TEXT("派系诉求与法令。"),4,EPage::Politics,0},
    {TEXT("外交"),TEXT("五国关系与条约。"),4,EPage::Abroad,0},
    {TEXT("新闻"),TEXT("每日要闻。"),4,EPage::News,0}};
    return All;
}
const FTerm* TermOf(const FString& Name)
{
    static TMap<FString,int> Where;if(Where.IsEmpty())for(int I=0;I<AllTerms().Num();++I)Where.Add(AllTerms()[I].Name,I);
    const int* At=Where.Find(Name);return At?&AllTerms()[*At]:nullptr;
}
FString TermValue(const Tide::FSim& G,const FString& Name)
{
    using namespace Tide;const auto& S=G.S;const auto& Q=S.Economy;const auto& L=G.Here();auto Percent=[](double V){return FString::Printf(TEXT("%.1f%%"),V*100);};
    if(Name==TEXT("国库"))return Tens(S.Wallet);
    if(Name==TEXT("外汇"))return Dollars(S.Treasury.Reserves);
    if(Name==TEXT("人口"))return N(S.Population());
    if(Name==TEXT("支持率"))return N(S.Politics.Support)+TEXT("%");
    if(Name==TEXT("排名"))return N(S.Company.Rank);
    if(Name==TEXT("日产值"))return Tens(Q.Output);
    if(Name==TEXT("物价"))return Percent(S.Treasury.Prices*.001);
    if(Name==TEXT("失业率"))return Percent(Jobless(G));
    if(Name==TEXT("日均工资"))return N(Q.Wage);
    if(Name==TEXT("公务员日薪")||Name==TEXT("公务员"))return Tens(L.Salary);
    if(Name==TEXT("入住率"))return Percent(HomesTaken(L));
    if(Name==TEXT("银行信心"))return N(Q.Trust);
    if(Name==TEXT("利率"))return N(S.Treasury.Rate)+TEXT("%");
    if(Name==TEXT("实际利率"))return FString::Printf(TEXT("%+.1f%%"),RealRate(G));
    if(Name==TEXT("货币互换"))return Dollars(S.Treasury.SwapDebt);
    if(Name==TEXT("准备金"))return N(Q.Hold)+TEXT("%");
    if(Name==TEXT("可贷"))return Tens(LendRoom(G));
    if(Name==TEXT("汇率"))return FString::Printf(TEXT("%.2f"),S.Treasury.Course*.01);
    if(Name==TEXT("国债"))return Tens(S.Debt);
    if(Name==TEXT("鱼群"))return N(S.Transit.Stock)+TEXT("%");
    if(Name==TEXT("信誉"))return N(S.Abroad.Trust);
    if(Name==TEXT("所得税"))return N(S.Treasury.Taxes[TaxIncome])+TEXT("%");
    if(Name==TEXT("企业税"))return N(S.Treasury.Taxes[TaxTrade])+TEXT("%");
    if(Name==TEXT("关税"))return N(S.Treasury.Taxes[TaxCustoms])+TEXT("%");
    if(Name==TEXT("房产税"))return N(S.Treasury.Taxes[TaxHouse])+TEXT("%");
    return FString();
}
const TArray<FTour>& Tours()
{
    // The order is the order in which the card proposes them
    static const TArray<FTour> All={
    {EPage::Play,0,TEXT("界面"),Eye,0,0,{
        {TEXT("数据"),TEXT("FigureRow"),0,0,0,0,{{TEXT("国库"),TEXT("发工资、拨款、国营建设")},{TEXT("外汇"),TEXT("进口燃油、药品与设备")},{TEXT("人口"),TEXT("有空房、有岗位才会增加")},{TEXT("支持率"),TEXT("每 56 天大选，过半连任")}}},
        {TEXT("日结"),nullptr,0,0,0,0},{TEXT("目标"),TEXT("GoalCard"),4,4,4,4},{TEXT("建造"),nullptr,0,0,0,0},
        {TEXT("国内"),TEXT("DockHome"),0,0,0,0,{{TEXT("国情"),TEXT("公共服务、国民、排名")},{TEXT("经济"),TEXT("企业、就业、住房、银行")},{TEXT("财政"),TEXT("税收、预算、央行、债务")}}},
        {TEXT("对外"),TEXT("DockWorld"),0,0,0,0,{{TEXT("贸易"),TEXT("出口物资，签订长单")},{TEXT("过境"),TEXT("向船只航班收费，卖渔权")},{TEXT("旅游"),TEXT("游客、航线、签证")}}},
        {TEXT("政务"),TEXT("DockState"),0,0,0,0,{{TEXT("政治"),TEXT("派系诉求与法令")},{TEXT("外交"),TEXT("五国关系与条约")},{TEXT("新闻"),TEXT("每日要闻")}}}}},
    {EPage::Build,-1,TEXT("建造"),Tools,1,0,{{TEXT("国营"),nullptr,16,13,16,13},{TEXT("民营"),nullptr,16,13,16,13},{TEXT("造价"),nullptr,0,0,0,0},{TEXT("回本"),nullptr,0,0,0,0}}},
    {EPage::Desk,0,TEXT("提案"),Handshake,1,1,{{TEXT("提案"),TEXT("OfferCard"),0,0,0,0}}},
    {EPage::Economy,0,TEXT("经济"),Trend,1,9*60+30,{{TEXT("日产值"),nullptr,2,2,2,2},{TEXT("物价"),nullptr,2,2,2,2},{TEXT("失业率"),nullptr,2,2,2,2},{TEXT("日均工资"),nullptr,2,2,2,2},{TEXT("物价成因"),nullptr,16,18,250,380}}},
    {EPage::Treasury,0,TEXT("财政"),Harbor::Bank,1,13*60,{{TEXT("所得税"),nullptr,50,16,480,28},{TEXT("企业税"),nullptr,50,16,480,28},{TEXT("预算"),TEXT("教育"),46,16,480,14},{TEXT("公务员"),nullptr,46,16,460,16}}},
    {EPage::Trade,0,TEXT("贸易"),Container,1,16*60,{{TEXT("国际价格"),TEXT("价格")},{TEXT("自动出口")},{TEXT("保留")},{TEXT("日运力")}}},
    {EPage::Nation,0,TEXT("国情"),Layers,2,8*60,{{TEXT("公共服务"),TEXT("ServiceGrid"),0,0,0,0}}},
    {EPage::Economy,1,TEXT("企业"),Basket,2,12*60,{{TEXT("业主"),nullptr,10,9,60,9},{TEXT("日利润")},{TEXT("贷款")}}},
    {EPage::Economy,3,TEXT("住房"),Cottage,2,17*60,{{TEXT("入住率"),nullptr,2,2,2,2},{TEXT("人均日租"),nullptr,2,2,2,2},{TEXT("建房回本"),nullptr,16,16,370,176}}},
    {EPage::Transit,0,TEXT("过境"),Ship,3,8*60,{{TEXT("过境费"),TEXT("过境货轮"),60,20,260,190},{TEXT("渔权")},{TEXT("鱼群"),nullptr,10,12,390,12},{TEXT("方便旗")}}},
    {EPage::Economy,4,TEXT("银行"),Harbor::Bank,3,13*60,{{TEXT("银行信心"),nullptr,60,26,400,28},{TEXT("利率"),nullptr,56,26,480,40},{TEXT("准备金"),nullptr,56,26,480,40},{TEXT("可贷")}}},
    {EPage::Tourism,0,TEXT("旅游"),Plane,3,17*60,{{TEXT("缺口")},{TEXT("客源")}}},
    {EPage::Politics,0,TEXT("政治"),Harbor::Vote,4,8*60,{{TEXT("支持率")},{TEXT("派系"),TEXT("FactionRow"),0,0,0,0},{TEXT("诉求"),TEXT("DemandRow"),0,0,0,0}}},
    {EPage::Economy,2,TEXT("就业"),Friends,4,13*60,{{TEXT("公务员日薪"),nullptr,56,28,490,54},{TEXT("空缺岗位"),nullptr,10,9,440,9}}},
    {EPage::Trade,1,TEXT("长单"),Handshake,2,10*60,{{TEXT("长单"),TEXT("DealCard"),0,0,0,0}}},
    {EPage::Politics,1,TEXT("法令"),Law,5,8*60,{{TEXT("法令"),TEXT("LawCard"),0,0,0,0}}},
    {EPage::Treasury,2,TEXT("央行"),Harbor::Bank,5,13*60,{{TEXT("汇率"),nullptr,16,18,300,200},{TEXT("结汇"),nullptr,60,40,470,60},{TEXT("印钞"),nullptr,60,24,460,190}}},
    {EPage::Economy,5,TEXT("体制"),Law,5,17*60,{{TEXT("国营比重"),nullptr,16,18,440,122},{TEXT("民间投资"),nullptr,62,26,440,120},{TEXT("物价管制"),nullptr,62,26,430,120},{TEXT("国有化"),nullptr,62,26,440,120}}},
    {EPage::Abroad,0,TEXT("外交"),EmbassyIcon,6,8*60,{{TEXT("信誉")},{TEXT("条约")}}},
    {EPage::Treasury,3,TEXT("债务"),Receipt,7,8*60,{{TEXT("国债"),nullptr,74,30,440,220},{TEXT("外债"),nullptr,74,30,440,220}}},
    {EPage::Tourism,1,TEXT("航线"),Globe,0,0,{{TEXT("起降费")},{TEXT("签证")},{TEXT("信誉")}}}};
    return All;
}
int TourAt(EPage Page,int Tab){const auto& All=Tours();for(int I=0;I<All.Num();++I)if(All[I].Page==Page&&(All[I].Tab<0||All[I].Tab==Tab))return I;return -1;}
bool TourReady(const Tide::FSim& G,int Tour)
{
    const auto& One=Tours()[Tour];
    if(One.Page==EPage::Desk)return G.S.Economy.Offers.Num()>0;
    if(One.Page==EPage::Trade&&One.Tab==1)return G.S.Trade.Offers.Num()>0;
    if(One.Page==EPage::Economy&&One.Tab==1)return G.S.Economy.Firms.Num()>0;
    return true;
}

namespace
{
struct FPointed {const FTerm* Term=nullptr;double Since=0,X=0,Y=0,Low=0;uint64 Frame=0;bool Now=false;} Pointed;
bool Reading(const AHarborHUD& UI){const auto& P=*UI.Captain;return P.IsPlaying&&P.Page!=EPage::Film&&P.Page!=EPage::Title&&P.Page!=EPage::NewGame&&P.Page!=EPage::Failure;}
void Point(AHarborHUD& UI,const FTerm* Term,double X,double Top,double Low,bool Now)
{
    if(Pointed.Term!=Term||Pointed.Frame+2<GFrameCounter)Pointed.Since=UI.Captain->T;
    Pointed.Term=Term;Pointed.X=X;Pointed.Y=Top;Pointed.Low=Low;Pointed.Frame=GFrameCounter;Pointed.Now=Now;
}
// Labels a tour stands beside, besides the names of the terms themselves
const TSet<FString>& Anchors()
{
    static TSet<FString> All;if(All.IsEmpty())for(const auto& T:Tours())for(const auto& Spot:T.Spots)All.Add(Spot.At?Spot.At:Spot.Term);return All;
}
}
void NoteLabel(AHarborHUD& UI,const FString& Text,double X,double CY,double Wide,double Size,uint32 Tint,int Align)
{
    if(!UI.Captain||Size>23||!Reading(UI)||UI.Captain->Page==EPage::Play)return;
    int End=0;if(!Text.FindChar(TEXT(' '),End))End=Text.Len();
    if(End<2||End>6||Text[0]<0x4e00||Text[0]>0x9fff)return;
    const FString Word=End<Text.Len()?Text.Left(End):Text;const FTerm* Term=TermOf(Word);
    if(!Term&&!Anchors().Contains(Word))return;
    const double Left=X+UI.ShiftX-(Align==1?Wide*.5:Align==2?Wide:0),Mid=CY+UI.ShiftY;
    if(!UI.Named.Contains(Word))UI.Named.Add(Word,FVector4(Left,Mid-Size*.62,Wide,Size*1.24));
    if(!Term)return;
    // A row of small dots under the word: there is more to know about it
    if(Align==0&&(Tint==Muted||Tint==Ink)&&UI.Captain->Page!=EPage::Build&&UI.Captain->Page!=EPage::Plan)
    {
        const double Long=End<Text.Len()?UI.Len(Word,Size):Wide;for(double A=0;A<Long-1.5;A+=4.6)UI.Rect(X+A,CY+Size*.66,2.1,1.3,Ghost,.9);
    }
    if(UI.Captain->MouseOK&&UI.Mx>=Left-4&&UI.Mx<=Left+Wide+4&&UI.My>=Mid-Size*.8&&UI.My<=Mid+Size*.8)Point(UI,Term,Left+Wide*.5,Mid-Size*.8,Mid+Size*.8,false);
}
void Explain(AHarborHUD& UI,const TCHAR* Name,double X,double Y,double W,double H)
{
    if(!UI.Captain||UI.Opacity<.3)return;
    X+=UI.ShiftX;Y+=UI.ShiftY;UI.Named.Add(Name,FVector4(X,Y,W,H));
    if(UI.Captain->MouseOK&&UI.Mx>=X&&UI.Mx<=X+W&&UI.My>=Y&&UI.My<=Y+H)if(const FTerm* Term=TermOf(Name))Point(UI,Term,X+W*.5,Y,Y+H,true);
}
void TermCard(AHarborHUD& UI)
{
    auto& P=*UI.Captain;if(!Pointed.Term||Pointed.Frame+1<GFrameCounter||!Reading(UI))return;
    const double Age=P.T-Pointed.Since-(Pointed.Now?.25:.12);if(Age<=0)return;
    const auto& Term=*Pointed.Term;const FString Value=TermValue(P.Game,Term.Name);constexpr double Wide=306;
    const auto Rows=UI.Wrapped(Term.Text,15.5,Wide-36,4);const double Tall=50+Rows.Num()*23+8;
    // A key or a change that the control itself wanted to mention stands beside the name
    const FString Extra=UI.Tip.Len()<=16?UI.Tip:FString();UI.Tip.Empty();
    const double X=FMath::Clamp(Pointed.X-Wide*.5,10.,UI.W-Wide-10.);double Y=Pointed.Y-Tall-10;if(Y<10)Y=FMath::Min(UI.H-Tall-10.,Pointed.Low+10);
    const double In=P.Subtle?1.:FMath::Clamp(Age*7.,0.,1.);UI.Opacity=In;UI.Shade(X,Y,Wide,Tall,16,.3);UI.Round(X,Y,Wide,Tall,16,Deep,.97);
    const double Name=UI.Txt(Term.Name,X+18,Y+27,18,White,0,0,1,true);if(!Extra.IsEmpty())UI.Txt(Extra,X+28+Name,Y+28,13.5,0x9fb4bf,0,Wide-150-Name);
    if(!Value.IsEmpty())UI.Txt(Value,X+Wide-18,Y+27,18,0xffd668,2,150,1,true);
    for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],X+18,Y+55+I*23,15.5,0xdfe8ec);
    UI.Opacity=1;
}
void TermScreen(AHarborHUD& UI,double X,double Y,double W,double H)
{
    // Five columns, a click leads to the page where the word is at home
    auto& P=*UI.Captain;constexpr double Gap=12;const int Shares[TermGroups]={1,2,1,1,1};const double Cw=(W-Gap*4)/6.;double A=X;
    for(int G=0;G<TermGroups;++G)
    {
        const int Cols=Shares[G];const double Cell=Cw*Cols+(Cols-1)*0.,Wide=Cell+(G==4?0:0);UI.Card(A,Y,Wide,H,20);UI.Txt(TermGroupNames[G],A+20,Y+28,18,Ink,0,0,1,true);
        int I=0;const int Rows=FMath::Max(1,int((H-62)/34));
        for(const auto& Term:AllTerms())if(Term.Group==G)
        {
            const double L=A+10+(I/Rows)*(Wide/Cols),U=Y+50+(I%Rows)*34,Ww=Wide/Cols-20;++I;
            const bool Can=P.IsPlaying&&Term.Page!=EPage::Desk;const double Over=UI.Hover(L,U,Ww,32,Can?FName(TEXT("Page")):NAME_None,int(Term.Page),Term.Tab);
            if(Over>0)UI.Round(L,U,Ww,32,11,Soft,Over);UI.Txt(Term.Name,L+10,U+16,16,Ink);
        }
        A+=Wide+Gap;
    }
}
}
