#include "HarborAdvice.h"
#include "HarborHUD.h"
#include "HarborState.h"
#include "IslandAims.h"
#include "IslandEconomics.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"

namespace Harbor
{
using namespace Tide;
namespace
{
int Earning(const FSim& G){int Net=0;const int Days=FMath::Min(3,G.S.History.Num());for(int I=0;I<Days;++I)Net+=G.S.History[I].OperatingNet();return Days?Net/Days:0;} // tens a day
FString DaysText(double Days){return N(FMath::RoundToInt32(Days))+TEXT(" 天");}
FWay ToPage(const TCHAR* Name,const FString& Note,int Icon,EPage Page,int Tab=0){return {Name,Note,Icon,Page,Tab};}
int Posts(const FTILand& L){int Out=0;for(const auto& B:L.Places)if(B.Ready())Out+=FMath::Max(0,B.JobSlots()-B.Jobs);return Out;}
}
TArray<FMatter> Matters(const FSim& G)
{
    TArray<FMatter> Out;const auto& S=G.S;const auto& L=G.Here();const int People=L.People.Num();
    auto Add=[&](int Key,int Icon,const FString& Text,const FString& Count,const TCHAR* Why,bool Bad)->FMatter&{auto& M=Out.AddDefaulted_GetRef();M.Key=Key;M.Icon=Icon;M.Text=Text;M.Count=Count;M.Why=Why;M.Bad=Bad;return M;};
    const int Net=Earning(G);
    if(S.Wallet<0||Net<0&&S.Wallet<-Net*10)
    {
        auto& M=Add(MatterMoney,Coin,S.Wallet<0?TEXT("国库赤字"):TEXT("国库吃紧"),S.Wallet<0?Tens(S.Wallet):TEXT("余 ")+DaysText(double(S.Wallet)/FMath::Max(1,-Net)),TEXT("近几日入不敷出。国库长期赤字，国家便会破产。"),true);
        M.Ways.Add(ToPage(TEXT("税率与预算"),TEXT("所得税 ")+N(S.Treasury.Taxes[TaxIncome])+TEXT("%"),Receipt,EPage::Treasury,0));
        if(S.Treasury.Reserves>300)M.Ways.Add(ToPage(TEXT("兑换外汇"),Dollars(S.Treasury.Reserves),Arrows,EPage::Treasury,2));
        M.Ways.Add(ToPage(TEXT("发行国债"),TEXT("上限 ")+Tens(G.Limit()),Harbor::Bank,EPage::Treasury,3));
    }
    {
        // One day alone would count the power station that was bought on it
        int Spent=0,Change=0;const int Days=FMath::Min(4,S.History.Num());for(int I=0;I<Days;++I){Spent+=S.History[I].DollarsOut;Change+=S.History[I].DollarsIn-S.History[I].DollarsOut;}
        if(Days)Spent/=Days;const bool Low=S.Treasury.Reserves<FMath::Max(60,Days>2?Spent*6:0),Falling=Days>2&&Change<0&&S.Treasury.Reserves<-Change*20/Days;
        if(Low||Falling)
        {
            auto& M=Add(MatterDollars,Dollar,TEXT("外汇吃紧"),Spent?TEXT("余 ")+DaysText(double(S.Treasury.Reserves)/Spent):Dollars(S.Treasury.Reserves),TEXT("外汇耗尽后，贝元会大幅贬值，进口随之涨价。"),true);
            M.Ways.Add(ToPage(TEXT("出口物资"),FString(),Container,EPage::Trade,0));M.Ways.Add(ToPage(TEXT("过境费与渔权"),FString(),Ship,EPage::Transit));
            M.Ways.Add(ToPage(TEXT("结汇比例"),N(S.Treasury.Surrender)+TEXT("%"),Arrows,EPage::Treasury,2));
        }
    }
    if(L.Power<L.Demand){auto& M=Add(MatterPower,Bolt,TEXT("电力不足"),TEXT("缺 ")+N(L.Demand-L.Power),TEXT("用电超过发电，部分店铺与工厂会停工。"),true);M.Ways.Add(ToPage(TEXT("公共服务"),FString(),Layers,EPage::Nation,0));}
    if(L.Capacity<L.Used){auto& M=Add(MatterWater,Drop,TEXT("供水不足"),TEXT("缺 ")+N(L.Used-L.Capacity),TEXT("缺水会让国民生病，心情下降。"),true);M.Ways.Add(ToPage(TEXT("公共服务"),FString(),Layers,EPage::Nation,0));}
    int Grown=0,Idle=0;for(const auto& R:L.People)if(R.Adult()&&!R.Sick){++Grown;Idle+=!R.Work;}
    const int Open=Posts(L);
    if(Idle>=3&&Idle*8>Grown)
    {
        auto& M=Add(MatterJobless,Recruit,TEXT("失业"),N(Idle)+TEXT(" 人"),TEXT("没有工资便没有消费，工人好感也会下降。"),Idle*5>Grown);
        M.Ways.Add(ToPage(TEXT("就业状况"),FString(),Friends,EPage::Economy,2));
    }
    const int Room=L.ImmigrantVacancy();
    if(Room<3&&L.Happy()>=50)
    {
        auto& M=Add(MatterHomes,Cottage,TEXT("住房已满"),TEXT("空床 ")+N(FMath::Max(0,Room)),TEXT("没有空房，新国民无法迁入，房租也会上涨。"),false);
        M.Ways.Add(ToPage(TEXT("住房状况"),FString(),Cottage,EPage::Economy,3));
    }
    if(Open>FMath::Max(4,People/8)&&Idle<=2)
    {
        auto& M=Add(MatterHands,Friends,TEXT("人手不足"),TEXT("缺 ")+N(Open)+TEXT(" 人"),TEXT("岗位多于国民。缺人的店铺无法全力营业，工资随之上涨。"),false);
        M.Ways.Add(ToPage(TEXT("就业状况"),FString(),Friends,EPage::Economy,2));
    }
    if(S.Politics.Support<50&&S.Day>4)
    {
        auto& M=Add(MatterSupport,Harbor::Vote,TEXT("支持率偏低"),N(S.Politics.Support)+TEXT("%"),TEXT("大选得票不足五成即落选。"),S.Politics.NextVote-S.Day<14);
        M.Ways.Add(ToPage(TEXT("派系诉求"),S.Politics.Demands.Num()?N(S.Politics.Demands.Num())+TEXT(" 项"):FString(),Megaphone,EPage::Politics,0));M.Ways.Add(ToPage(TEXT("法令"),FString(),Law,EPage::Politics,1));M.Ways.Add(ToPage(TEXT("税率与预算"),FString(),Receipt,EPage::Treasury,0));
    }
    if(S.Services.Demand.Num()==CountServices&&S.Services.Supply.Num()==CountServices)
    {
        static const int Icons_[CountServices]={Bolt,Drop,Bin,Truck,Wifi,Cottage,HospitalIcon,SchoolCap,PoliceIcon,Plane};
        static const TCHAR* Whys[CountServices]={TEXT(""),TEXT(""),TEXT("垃圾堆积会赶走游客，也会增加疾病。"),TEXT("出行不便，运货与上班都会变慢。"),TEXT("网络不畅，青年与游客都会不满。"),TEXT(""),TEXT("病人好得慢，工人与长老都会不满。"),TEXT("孩子无处上学，技术岗位日后会缺人。"),TEXT("治安不佳，失窃增多。"),TEXT("进出港能力不足，游客与货物受限。")};
        int Low=-1;double Least=S.Day<8?.35:.75;for(int I=0;I<CountServices;++I)if(*Whys[I]&&S.Services.Demand[I]>0&&ServiceKind(G,I)>=0)if(const double Have=Covered(G,I);Have<Least){Least=Have;Low=I;}
        if(Low>=0)
        {
            auto& M=Add(MatterService+Low,Icons_[Low],FString(ServiceNames[Low])+TEXT("不足"),N(FMath::RoundToInt32(Least*100))+TEXT("%"),Whys[Low],false);M.Ways.Add(ToPage(TEXT("公共服务"),FString(),Layers,EPage::Nation,0));
            if(Low==ServHealth||Low==ServSchool||Low==ServSafety)M.Ways.Add(ToPage(TEXT("预算拨款"),FString(),Receipt,EPage::Treasury,0));
        }
    }
    if(const double Up=Inflation(G);Up>.035)
    {
        auto& M=Add(MatterPrices,Trend,TEXT("物价上涨"),FString::Printf(TEXT("%+.1f%%"),Up*100),TEXT("工资追不上物价，国民的实际收入便会下降。"),Up>.08);
        M.Ways.Add(ToPage(TEXT("物价成因"),FString(),Trend,EPage::Economy,0));M.Ways.Add(ToPage(TEXT("利率"),N(S.Treasury.Rate)+TEXT("%"),Percent,EPage::Treasury,2));
    }
    if(int Shut=0;[&]{for(const auto& B:L.Places)Shut+=B.Owner==Vacant;return Shut>0;}())
    {
        auto& M=Add(MatterEmpty,Padlock,TEXT("空铺"),N(Shut)+TEXT(" 间"),TEXT("原业主倒闭后留下，有利可图时会有人接手。"),false);
        M.Ways.Add(ToPage(TEXT("企业状况"),FString(),Basket,EPage::Economy,1));M.Ways.Add(ToPage(TEXT("企业税"),N(S.Treasury.Taxes[TaxTrade])+TEXT("%"),Receipt,EPage::Treasury,0));M.Ways.Add(ToPage(TEXT("利率"),N(S.Treasury.Rate)+TEXT("%"),Percent,EPage::Economy,4));
    }
    Out.StableSort([](const FMatter& A,const FMatter& B){return A.Bad&&!B.Bad;});
    return Out;
}
}
