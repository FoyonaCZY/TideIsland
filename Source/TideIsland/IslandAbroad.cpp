#include "IslandAbroad.h"
#include "HarborAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
const TCHAR* CountryNames[CountCountries]={TEXT("金沙国"),TEXT("东澜"),TEXT("诺尔"),TEXT("巴隆"),TEXT("莫鲁")};
const FMatter Matters[CountMatters]={
 {Jinsha,TEXT("镀金喷泉"),TEXT("乔总统想送贵国一座纯金色的喷泉，只有一个小条件。"),TEXT("$2,500"),TEXT("命名为“老乔喷泉”"),0},
 {Donglan,TEXT("港口贷款"),TEXT("扩建港口的资金我们先垫上，分期慢慢还，不急。"),TEXT("$24,000"),TEXT("56 天还清，让渡两成港务收益"),56},
 {Donglan,TEXT("援建球场"),TEXT("我们想援建贵国一座体育场，设计图纸都备好了。"),TEXT("体育场免建材费"),TEXT("国际大会支持东澜提案"),28},
 {Norland,TEXT("气候基金"),TEXT("贵国海域的珊瑚礁保护很有价值，这是专项资助支票。"),TEXT("$9,000"),TEXT("维持海洋保护区 28 天"),28},
 {Norland,TEXT("康养包机"),TEXT("我国退休老人想来南方过冬，贵国医疗条件跟得上吧？"),TEXT("诺尔航线游客 +60%"),TEXT("医疗覆盖率 ≥80%"),28},
 {Balon,TEXT("平价燃油"),TEXT("油我们多得是，给贵国算友情价。"),TEXT("进口燃油 −45%"),TEXT("巴隆航班免过境费"),28},
 {Balon,TEXT("平价粮食"),TEXT("今年新粮满仓了，低价出给贵国一批。"),TEXT("进口粮食 −40%"),TEXT("关税上限 10%"),28},
 {Jinsha,TEXT("联营渡轮"),TEXT("我们的客船空着也是空着，帮贵国多拉几班游客。"),TEXT("渡轮运力 +24"),TEXT("分走 10% 旅游收入"),28},
 {Jinsha,TEXT("海滩租约"),TEXT("乔总统看中了贵国一片海滩，只租不买，放心。"),TEXT("$8,000"),TEXT("长老、工人好感 −"),28},
 {Moru,TEXT("灾后援助"),TEXT("上回台风把我们学校的屋顶掀了，能不能搭把手？"),TEXT("莫鲁关系大幅提升"),TEXT("$1,200"),0},
 {Moru,TEXT("友谊赛"),TEXT("两家国家队踢一场热身赛？输的一方请晚宴。"),TEXT("全国心情 +4"),TEXT("2,000 贝元"),0},
 {Donglan,TEXT("补给基地"),TEXT("我国远洋船队想借贵国港口补给淡水，绝大部分是民船。"),TEXT("$16,000"),TEXT("诺尔、金沙国关系 −"),28},
 {Norland,TEXT("废料处理"),TEXT("有一船工业废料想请贵国代为处置，货柜最好别拆封。"),TEXT("$6,000"),TEXT("主岛垃圾 +35"),0},
 {Norland,TEXT("生态科考"),TEXT("我国博物学会想上岛普查椰子蟹的种群数量。"),TEXT("人气 +4，双边关系 +"),TEXT("开放全岛科考通行"),0}
};
const TCHAR* CouncilWords[3]={TEXT("呼吁气候援助"),TEXT("支持东澜提案"),TEXT("保持中立")};
const TCHAR* CouncilGains[3]={TEXT("获气候基金，巴隆关系 −"),TEXT("获 $5,000，诺尔关系 −"),TEXT("各方关系不变")};
int BondWith(const FSim& G,int Country){const auto& B=G.S.Abroad.Bond;return B.IsValidIndex(Country)?B[Country]:0;}
void Warm(FSim& G,int Country,int Points){auto& B=G.S.Abroad.Bond;if(B.IsValidIndex(Country))B[Country]=FMath::Clamp(B[Country]+Points,-100,100);}
bool PactOn(const FSim& G,int Matter){return G.S.Abroad.Pacts.ContainsByPredicate([&](const auto& P){return P.Matter==Matter;});}
FString MatterIssue(const FSim& G,int Matter)
{
    switch(Matter)
    {
    case MatterClimate:return LawOn(G,LawReserve)?FString():FString(TEXT("需开启海洋保护区"));
    case MatterRetired:return Covered(G,ServHealth)>=.8?FString():FString(TEXT("医疗覆盖未达 80%"));
    case MatterGrain:return TaxOf(G,TaxCustoms)<=10?FString():FString(TEXT("关税高于 10%"));
    case MatterStorm:return G.S.Treasury.Reserves>=120?FString():FString(TEXT("外汇不足"));
    case MatterMatch:return G.S.Wallet>=200?FString():FString(TEXT("国库不足"));
    default:return FString();
    }
}
static void Start(FSim& G,int Matter,int Left=0){FTIPact P;P.Matter=Matter;P.Since=G.S.Day;P.Until=G.S.Day+Matters[Matter].Days;P.Left=Left;G.S.Abroad.Pacts.Add(P);}
bool AnswerEnvoy(FSim& G,bool Yes)
{
    auto& Q=G.S.Abroad;if(!Q.Visit||Q.VisitKind<0||Q.VisitKind>=CountMatters)return false;
    const int M=Q.VisitKind,Who=Matters[M].Country;
    if(Yes){if(const auto Why=MatterIssue(G,M);!Why.IsEmpty())return G.Fail(Why);}
    Q.Visit=0;auto Aid0=[&](int Tens){MoveDollars(G,DollarAid,Tens);};
    if(!Yes)
    {
        static const int Hurt[CountCountries]={-5,-4,-3,-4,-5};Warm(G,Who,Hurt[Who]);
        if(M==MatterFountain||M==MatterBeach||M==MatterDepot)Sway(G,Elders,4);if(M==MatterRubbish)Sway(G,Greens,5);
    }
    else
    {
        if(Matters[M].Days)Start(G,M);
        switch(M)
        {
        case MatterFountain:Aid0(250);Warm(G,Jinsha,9);Sway(G,Elders,-5);Sway(G,Youth,-3);break;
        case MatterPortLoan:Aid0(2400);G.S.Abroad.Pacts.Last().Left=2800;Warm(G,Donglan,8);break;
        case MatterStadium:Q.Vote=Donglan;Warm(G,Donglan,8);Sway(G,Youth,6);break;
        case MatterClimate:Aid0(900);Warm(G,Norland,10);break;
        case MatterRetired:Warm(G,Norland,6);break;
        case MatterFuel:case MatterGrain:Warm(G,Balon,7);break;
        case MatterFerry:Warm(G,Jinsha,6);break;
        case MatterBeach:Aid0(800);Warm(G,Jinsha,8);Sway(G,Elders,-11);Sway(G,Workers,-5);break;
        case MatterStorm:SpendDollars(G,DollarAid,120);Warm(G,Moru,18);Sway(G,Elders,4);break;
        case MatterMatch:G.Change(Events,-200);Warm(G,Moru,7);for(auto& L:G.S.Lands)for(auto& R:L.People)R.Mood=FMath::Min(100,R.Mood+4);Sway(G,Youth,4);G.Emit(G.Roll(100)<48?EHappen::GameWon:EHappen::GameLost,Moru);break;
        case MatterDepot:Aid0(1600);Warm(G,Donglan,14);Warm(G,Norland,-17);Warm(G,Jinsha,-12);Sway(G,Youth,-7);Sway(G,Fishers,-4);break;
        case MatterRubbish:Aid0(600);G.S.Lands[0].Waste=FMath::Min(100,G.S.Lands[0].Waste+35);Sway(G,Greens,-14);Warm(G,Norland,3);break;
        default:G.Award(0,4);Warm(G,Norland,6);break;
        }
    }
    G.Emit(EHappen::EnvoyAnswered,Who,Yes?1:0);G.Log(FString(CountryNames[Who])+TEXT("  ")+Matters[M].Name+(Yes?TEXT("  同意"):TEXT("  回绝")),true);++G.Revision;return true;
}
bool SpeakAtCouncil(FSim& G,int What)
{
    auto& Q=G.S.Abroad;if(!Q.Council||What<0||What>2)return false;
    Q.Council=false;Q.NextCouncil=G.S.Day+SeasonDays*4;
    if(What==0){const int Fund=300+G.S.Nation.Stage*150;MoveDollars(G,DollarAid,Fund);Warm(G,Norland,9);Warm(G,Moru,7);Warm(G,Balon,-11);Q.Trust=FMath::Min(100,Q.Trust+4);G.Award(0,4);Sway(G,Greens,6);}
    else if(What==1){MoveDollars(G,DollarAid,500);Warm(G,Donglan,11);Warm(G,Norland,-10);}
    if(Q.Vote>=0&&What!=1){Warm(G,Q.Vote,-24);G.Log(FString(CountryNames[Q.Vote])+TEXT("对我国未履约投票表示不满"),true);}
    Q.Vote=-1;G.Emit(EHappen::CouncilHeld,What);G.Log(FString(TEXT("国际大会  "))+CouncilWords[What],true);++G.Revision;return true;
}
struct FAbroadModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Abroad");}
    void Begin(FSim& G)override
    {
        auto& Q=G.S.Abroad;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);
        static const int First[CountCountries]={-10,5,5,0,20};for(int I=Q.Bond.Num();I<CountCountries;++I)Q.Bond.Add(First[I]);
        Q.Asked.SetNumZeroed(CountMatters);
    }
    static bool Fits(const FSim& G,int M)
    {
        const auto& S=G.S;const auto& L=S.Lands[0];const auto& Q=S.Abroad;
        if(PactOn(G,M)||(Q.Asked[M]&&S.Day-Q.Asked[M]<40)||BondWith(G,Matters[M].Country)<-55)return false;
        switch(M)
        {
        case MatterFountain:return !Q.Asked[M];
        case MatterPortLoan:return S.Chapter>=3;case MatterStadium:return S.Chapter>=5&&!L.Built(Stadium);
        case MatterClimate:return S.Nation.Stage>=2;case MatterRetired:return S.Aviation.Routes.ContainsByPredicate([](const auto& R){return R.Country==Norland;});
        case MatterFuel:return L.Built(Diesel)>0;case MatterGrain:return S.Trade.Fed<70;
        case MatterFerry:return S.Day>=10;case MatterBeach:return S.Day>=20;case MatterStorm:return S.Storm.Weathered>0;
        case MatterMatch:return S.Day>=12;case MatterDepot:return S.Day>=35&&S.Lands[0].Built(CargoPort);case MatterRubbish:return S.Day>=25;default:return S.Day>=9;
        }
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Abroad;
        if(Q.Visit&&S.Day>Q.VisitUntil){Warm(G,Q.Visit-1,-3);Q.Visit=0;++G.Revision;}
        for(int I=Q.Pacts.Num()-1;I>=0;--I)
        {
            const auto P=Q.Pacts[I];const int Who=Matters[P.Matter].Country;FString Broken;
            if(P.Matter==MatterClimate&&!LawOn(G,LawReserve))Broken=TEXT("气候基金协议因违约终止");
            if(P.Matter==MatterRetired&&Covered(G,ServHealth)<.6)Broken=TEXT("医疗不足，诺尔康养团撤离");
            if(P.Matter==MatterGrain&&TaxOf(G,TaxCustoms)>10)Broken=TEXT("关税超限，巴隆中止平价粮协议");
            if(!Broken.IsEmpty()){Warm(G,Who,-16);Q.Pacts.RemoveAt(I);G.Log(Broken,true);++G.Revision;continue;}
            if(S.Day>=P.Until&&P.Left<=0){Q.Pacts.RemoveAt(I);G.Log(FString(Matters[P.Matter].Name)+TEXT("到期"),true);++G.Revision;}
        }
        if(S.Day>=Q.NextCouncil&&!Q.Council){Q.Council=true;G.Log(TEXT("国际大会开幕"),true);++G.Revision;}
        if(Q.Council&&S.Day>Q.NextCouncil+2)SpeakAtCouncil(G,2);
        if(Q.Visit||S.Day<Q.NextVisit)return;
        TArray<int> May;for(int M=0;M<CountMatters;++M)if(Fits(G,M))May.Add(M);
        Q.NextVisit=S.Day+5+G.Roll(4);if(May.IsEmpty())return;
        const int M=May.Contains(int(MatterFountain))?int(MatterFountain):May[G.Roll(May.Num())];
        Q.Visit=Matters[M].Country+1;Q.VisitKind=M;Q.VisitUntil=S.Day+3;Q.Asked[M]=S.Day;
        G.Emit(EHappen::EnvoyCame,Matters[M].Country,M);G.Log(FString(CountryNames[Matters[M].Country])+TEXT("大使来访"),true);++G.Revision;
    }
    void Evening(FSim& G)override
    {
        // Loans are paid back in fifty-six slices. Whoever cannot pay loses their good name.
        auto& Q=G.S.Abroad;
        for(auto& P:Q.Pacts)if(P.Left>0)
        {
            const int Slice=FMath::Min(P.Left,50);if(SpendDollars(G,DollarDebt,Slice))P.Left-=Slice;else {Q.Trust=FMath::Max(0,Q.Trust-2);Warm(G,Matters[P.Matter].Country,-2);}
        }
    }
    double Bonus(const FSim& G,EBonus Kind,int A,int)const override
    {
        if(Kind==EBonus::BuildDiscount)return A==Stadium&&PactOn(G,MatterStadium)?.6:0.;
        if(Kind==EBonus::VisitorSpend)return PactOn(G,MatterFerry)?-.1:0.;
        return 0.;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::AbroadCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::AbroadPages(UI,Page);}
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Abroad;if(Q.Trust<0||Q.Trust>100||Q.Visit<0||Q.Visit>CountCountries||Q.VisitKind<0||Q.VisitKind>=CountMatters||Q.Vote<-1||Q.Vote>=CountCountries||Q.Pacts.Num()>CountMatters)return false;
        for(int V:Q.Bond)if(V<-100||V>100)return false;
        for(const auto& P:Q.Pacts)if(P.Matter<0||P.Matter>=CountMatters)return false;
        return true;
    }
};
FModule& AbroadModule(){static FAbroadModule Module;return Module;}
}
