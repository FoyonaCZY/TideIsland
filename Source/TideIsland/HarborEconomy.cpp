#include "HarborEconomy.h"
#include "IslandHomes.h"
#include "HarborTerms.h"
#include "HarborState.h"
#include "HarborShops.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandEconomics.h"
#include "IslandOutlook.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandTrade.h"
#include "IslandTreasury.h"
#include "GameFramework/PlayerController.h"

namespace Harbor
{
namespace
{
using namespace Tide;
double Change(const TArray<int32>& Log,int Days){return Log.Num()>1?double(Log[0])/FMath::Max(1,Log[FMath::Min(Days,Log.Num()-1)])-1.:0.;}
FString Share(double V,int Digits=1){return FString::Printf(TEXT("%.*f%%"),Digits,V*100);}
double Weekly(const TArray<int32>& Log){double A=0,B=0;if(Log.Num()<10)return 0.;const int N=FMath::Min(7,Log.Num()/2);for(int I=0;I<N;++I){A+=Log[I];B+=Log[I+N];}return A/FMath::Max(1.,B)-1.;}
FString Swung(double V){return FString::Printf(TEXT("%+.1f%%"),V*100);}
int HoursOf(double Days){return FMath::Clamp(FMath::RoundToInt32(Days),0,999);}
void Overview(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& Q=S.Economy;const double Idle=Jobless(G),Up=Inflation(G),Grow=Weekly(Q.OutputLog),Pay=Change(Q.WageLog,14);
    const double W=280;
    Pocket(UI,X+24,Y+163,W,76,Trend,TEXT("日产值"),Tens(Q.Output),Q.OutputLog.Num()>9?Swung(Grow):FString(),Grow);
    Pocket(UI,X+24+(W+16),Y+163,W,76,Basket,TEXT("物价"),FString::Printf(TEXT("%.1f%%"),S.Treasury.Prices*.1),Swung(Up),-Up);
    Pocket(UI,X+24+(W+16)*2,Y+163,W,76,Friends,TEXT("失业率"),Share(Idle),FString(),0,Idle>.12?Blush:Fresh);
    Pocket(UI,X+24+(W+16)*3,Y+163,W,76,Coin,TEXT("日均工资"),N(Q.Wage),Q.WageLog.Num()>1?Swung(Pay):FString(),Pay);
    UI.Card(X+24,Y+255,680,206,20);UI.Txt(TEXT("产值"),X+48,Y+281,17,Muted,0,0,1,true);Trail(UI,X+48,Y+300,632,140,Q.OutputLog,Sea,10);
    UI.Card(X+24,Y+475,680,206,20);UI.Txt(TEXT("失业率"),X+48,Y+501,17,Muted,0,0,1,true);Trail(UI,X+48,Y+520,632,140,Q.IdleLog,Coral,.1,TEXT("%"),1);
    // What pushed prices in the last four weeks
    UI.Card(X+720,Y+255,472,426,20);UI.Txt(TEXT("物价成因"),X+746,Y+284,19,Ink,0,0,1,true);UI.Txt(TEXT("近 28 天"),X+1168,Y+284,15,Muted,2);
    static const int Icons_[CountPushes]={Friends,Cottage,Container,Coin,Basket,Harbor::Bank};
    static const TCHAR* PushTips[CountPushes]={TEXT("工资增速超出产出增长的部分"),TEXT("住房紧张带动的房租与店租涨跌"),TEXT("汇率涨跌、关税高低与海外物价传导"),TEXT("印钞与高比例强制结汇投放的贝元"),TEXT("总需求冷热与放开限价后的补涨"),TEXT("政策利率对信贷与通胀预期的抑制")};
    double Most=.01;for(int I=0;I<CountPushes;++I)Most=FMath::Max(Most,FMath::Abs(PushOf(G,I)));
    for(int I=0;I<CountPushes;++I)
    {
        const double V=PushOf(G,I),U=Y+312+I*59,Mid=X+982;UI.Icon(Icons_[I],X+762,U+27,34);UI.Txt(PushNames[I],X+788,U+27,17.5,Ink,0,0,1,true);
        UI.Rect(Mid,U+8,1.2,38,Rule);const double Long=FMath::Abs(V)/Most*92*UI.Fade;if(Long>1)UI.Round(V>0?Mid+2:Mid-Long-1,U+17,Long,20,6,V>0?Coral:Sea);
        UI.Txt(Swung(V),X+1168,U+27,17,V>.0005?Brick:V<-.0005?Pine:Muted,2,0,1,true);
        UI.Hit(X+736,U+4,440,48,NAME_None,0,0,PushTips[I]);
    }
}
void Firms(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;const auto& L=G.Here();
    struct FRow {const FTIPlace* B;const FTIFirm* F;double Gain;};TArray<FRow> Rows;int Good=0;
    for(const auto& B:L.Places)if(B.Private()&&!IsHome(B.Kind)){const auto* F=FirmAt(S,B.Id);const double Gain=F?FirmProfit(*F):0;Good+=Gain>0;Rows.Add({&B,F,B.Owner==Vacant?-1.e6:Gain});}
    Rows.Sort([](const FRow& A,const FRow& B){return A.Gain<B.Gain;});
    UI.Card(X+24,Y+163,1168,518,20);constexpr int Per=9;P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,Rows.Num()-1)/Per);
    const double C1=X+350,C2=X+560,C3=X+730,C4=X+890;
    for(const auto& [A,Text]:{TPair<double,const TCHAR*>(X+92,TEXT("企业")),TPair<double,const TCHAR*>(C1,TEXT("业主")),TPair<double,const TCHAR*>(C2,TEXT("日利润")),TPair<double,const TCHAR*>(C3,TEXT("贷款")),TPair<double,const TCHAR*>(C4,TEXT("员工"))})UI.Txt(Text,A,Y+186,15,Muted);
    UI.Txt(FString::Printf(TEXT("盈利 %d / %d"),Good,Rows.Num()),X+1168,Y+186,15,Muted,2);
    for(int I=0;I<Per&&P.Scroll*Per+I<Rows.Num();++I)
    {
        const auto& R=Rows[P.Scroll*Per+I];const double U=Y+202+I*52,A=UI.Hover(X+34,U,1148,50,TEXT("Inspect"),R.B->Id);if(A>0)UI.Round(X+34,U,1148,50,14,Soft,A);
        const bool Empty=R.B->Owner==Vacant,Raw=R.B->Hours>0;const int Lossy=R.F?R.F->Red:0;
        UI.Drawing(R.B->Kind,X+62,U+25,46,Empty?.5:1.);UI.Txt(Plans[R.B->Kind].Label,X+92,U+25,17.5,Empty?Muted:Ink,0,240,1,true);UI.Txt(OwnerName(G,L,*R.B),C1,U+25,16.5,Muted,0,190);
        if(!Empty){UI.Txt(Raw&&!R.B->Upgrade?FString(TEXT("–")):Swing(FMath::RoundToInt32(R.Gain)),C2,U+25,17.5,GoodBad(R.Gain),0,0,1,true);UI.Txt(R.F&&R.F->Loan?Tens(R.F->Loan):FString(TEXT("–")),C3,U+25,16.5,Muted);UI.Txt(N(R.B->Jobs)+TEXT(" / ")+N(R.B->JobSlots()),C4,U+25,16.5,R.B->Jobs<R.B->JobSlots()?Brick:Muted);}
        const FString State=Empty?TEXT("招租"):Raw?TEXT("施工中"):Lossy>3?FString::Printf(TEXT("亏损 %d 天"),Lossy):R.Gain>=.5?TEXT("盈利"):R.Gain<=-.5?TEXT("亏损"):TEXT("持平");const double Wide=UI.Len(State,15,0,true)+24;
        UI.Chip(X+1168-Wide,U+11,Wide,State,Empty?Soft:Raw?Butter:Lossy>3?Blush:R.Gain>0?Leaf:Soft,Empty?Muted:Lossy>3?Brick:R.Gain>0?Pine:Ink,28);
    }
    if(Rows.IsEmpty())UI.Txt(TEXT("暂无"),X+608,Y+420,18,Ghost,1);
}
void Work(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& Q=S.Economy;const auto& L=G.Here();
    UI.Card(X+24,Y+163,576,250,20);UI.Txt(TEXT("日均工资"),X+48,Y+190,17,Muted,0,0,1,true);UI.Txt(N(Q.Wage),X+48,Y+222,34,Ink,0,0,1,true);Trail(UI,X+48,Y+258,528,130,Q.WageLog,Sea);
    UI.Card(X+24,Y+427,576,254,20);
    int Hands=0,State=0,Own=0,Out=0,Sick=0,Empty=0;for(const auto& R:L.People)if(R.Adult()){++Hands;const auto* B=R.Work?L.ById(R.Work):nullptr;if(R.Sick)++Sick;else if(!B)++Out;else if(B->Private())++Own;else ++State;}
    for(const auto& B:L.Places)Empty+=FMath::Max(0,B.JobSlots()-B.Jobs);
    double U=Y+441;const FString Per=TEXT(" 人");
    for(const auto& [Name,V,Tint]:{TTuple<const TCHAR*,int,uint32>(TEXT("民营就业"),Own,Ink),TTuple<const TCHAR*,int,uint32>(TEXT("国营就业"),State,Ink),TTuple<const TCHAR*,int,uint32>(TEXT("待业"),Out,Out*8>Hands?Brick:Ink),TTuple<const TCHAR*,int,uint32>(TEXT("空缺岗位"),Empty,Ink),TTuple<const TCHAR*,int,uint32>(TEXT("海外务工"),S.Nation.Overseas,Ink)})U+=Fact(UI,X+48,U,528,-1,Name,N(V)+Per,Tint)+3;
    // Who pays what
    UI.Card(X+616,Y+163,576,518,20);UI.Icon(Friends,X+652,Y+200,38);UI.Txt(TEXT("公务员日薪"),X+680,Y+200,18,Ink,0,0,1,true);UI.Txt(Tens(L.Salary),X+1168,Y+200,20,L.Salary*10<Q.Wage*85/100?Brick:Ink,2,0,1,true);
    Notches(UI,X+640,Y+218,528,10,60,2,L.Salary,TEXT("SetWage"),0,L.Salary*10<Q.Wage*85/100?Coral:Sea);
    const double Mark=X+640+528*FMath::Clamp((Q.Wage*.1-10)/50.,0.,1.);UI.Rect(Mark-1,Y+250,2,8,Muted);UI.Txt(TEXT("市场 ")+N(Q.Wage),FMath::Clamp(Mark,X+680,X+1120),Y+268,14,Muted,1);
    TMap<int,FIntVector> Kinds;for(const auto& R:L.People)if(const auto* B=R.Work?L.ById(R.Work):nullptr;B&&R.Wage){auto& K=Kinds.FindOrAdd(B->Kind);K.X+=R.Wage*10;++K.Y;}
    Kinds.ValueSort([](const FIntVector& A,const FIntVector& B){return A.X/A.Y>B.X/B.Y;});int Row=0,Top=1;for(const auto& K:Kinds)Top=FMath::Max(Top,K.Value.X/K.Value.Y);
    for(const auto& K:Kinds)
    {
        if(Row>=8)break;const double V=Y+290+Row++*48;const int One=K.Value.X/K.Value.Y;UI.Drawing(K.Key,X+656,V+23,42);UI.Txt(Plans[K.Key].Label,X+684,V+23,16.5,Ink,0,130,1,true);
        UI.Round(X+824,V+15,FMath::Max(6.,250.*One/Top*UI.Fade),16,6,Sea,.85);UI.Txt(N(One),X+1168,V+23,16.5,Ink,2,0,1,true);
    }
}
void Homes(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& Q=S.Economy;const auto& L=G.Here();
    int Beds=0,Full=0,Own=0,Rented=0,State=0,Coming=0,Sum=0,Payers=0;
    for(const auto& B:L.Places)if(IsHome(B.Kind)){if(B.Hours>0&&!B.Upgrade){auto C=B;C.Hours=0;Coming+=C.Capacity();continue;}Beds+=B.Capacity();Full+=L.Occupants(B.Id);(OwnHome(L,B)?Own:B.Owner?Rented:State)+=B.Capacity();}
    for(const auto& R:L.People)if(const int Rent=RentOf(L,R);Rent&&!R.Owner){Sum+=Rent*10;++Payers;}
    const int Mean=Payers?Sum/Payers:0;const double W=280,Taken=Beds?HomesTaken(L):0.; /* the same sum as in the glossary: a bed in somebody's own house is not to let */
    Pocket(UI,X+24,Y+163,W,76,Cottage,TEXT("入住率"),Share(Taken,0),FString(),0,Taken>.97?Blush:Fresh);
    Pocket(UI,X+24+(W+16),Y+163,W,76,Coin,TEXT("人均日租"),N(Mean),Q.RentLog.Num()>1?Swung(Change(Q.RentLog,14)):FString(),-Change(Q.RentLog,14));
    Pocket(UI,X+24+(W+16)*2,Y+163,W,76,Receipt,TEXT("房租占工资"),Share(double(Mean)/FMath::Max(1,Q.Wage),0),FString(),0,Mean*3>Q.Wage?Blush:Fresh);
    Pocket(UI,X+24+(W+16)*3,Y+163,W,76,Hammer,TEXT("在建床位"),N(Coming),FString(),0);
    UI.Card(X+24,Y+255,680,426,20);UI.Txt(TEXT("租金水平"),X+48,Y+282,17,Muted,0,0,1,true);Trail(UI,X+48,Y+306,632,350,Q.RentLog,Coral,.1,TEXT("%"),0);
    UI.Card(X+720,Y+255,472,190,20);double U=Y+270;const FString Bed=TEXT(" 床");for(const auto& [Name,V]:{TPair<const TCHAR*,int>(TEXT("国有住房"),State),TPair<const TCHAR*,int>(TEXT("出租住房"),Rented),TPair<const TCHAR*,int>(TEXT("自有住房"),Own),TPair<const TCHAR*,int>(TEXT("可入住"),L.ImmigrantVacancy())})U+=Fact(UI,X+744,U,424,-1,Name,N(V)+Bed)+3;
    // Would anybody build now?
    UI.Card(X+720,Y+459,472,222,20);UI.Txt(TEXT("建房回本"),X+746,Y+486,17,Muted,0,0,1,true);UI.Txt(TEXT("投资人可接受 ")+N(HoursOf(Patience(G,L,Home)))+TEXT(" 天"),X+1168,Y+486,15,Muted,2);
    int Row=0;for(int K:{Home,Apt,HighRise})
    {
        const double Days=Prospect(G,L,K,UsualLot(L)).Days(),V=Y+506+Row++*56;UI.Drawing(K,X+764,V+27,46,G.Locked(K)?.4:1.);UI.Txt(Plans[K].Label,X+794,V+27,17,Ink,0,0,1,true);
        UI.Txt(Days>=900?FString(TEXT("亏本")):N(HoursOf(Days))+TEXT(" 天"),X+1168,V+27,18,Days<Patience(G,L,K)?Pine:Brick,2,0,1,true);
    }
}
void Banks(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& Q=S.Economy;const int In=Deposits(G),Out=Lent(G),Room=LendRoom(G);const bool Shut=Q.Shut>=S.Day;
    UI.Card(X+24,Y+163,572,238,20);UI.Icon(Harbor::Bank,X+66,Y+206,50);UI.Txt(TEXT("银行信心"),X+102,Y+206,20,Ink,0,0,1,true);
    UI.Txt(Shut?FString::Printf(TEXT("停业 %d 天"),Q.Shut-S.Day+1):N(Q.Trust),X+572,Y+206,24,Shut||Q.Trust<40?Red:Q.Trust<60?Brick:Pine,2,0,1,true);UI.Meter(X+48,Y+240,524,10,Q.Trust*.01,Q.Trust<40?Red:Q.Trust<60?Gold:Jade,Rule);
    double U=Y+262;for(const auto& [Name,V]:{TPair<const TCHAR*,int>(TEXT("存款"),In),TPair<const TCHAR*,int>(TEXT("贷款"),Out),TPair<const TCHAR*,int>(TEXT("自有资本"),Q.Capital)})U+=Fact(UI,X+48,U,524,-1,Name,Tens(V),V<0?Brick:Ink)+3;
    const double Real=RealRate(G);
    UI.Card(X+612,Y+163,580,112,20);UI.Icon(Percent,X+652,Y+219,42);UI.Txt(TEXT("利率"),X+682,Y+207,18,Ink,0,0,1,true);UI.Txt(N(S.Treasury.Rate)+TEXT("%"),X+682,Y+232,16,Muted,0,0,1,true);UI.Txt(FString::Printf(TEXT("实际利率 %+.1f%%"),Real),X+1166,Y+184,14,Real<-2.?Brick:Muted,2,0,1,true);Notches(UI,X+760,Y+206,406,0,20,1,S.Treasury.Rate,TEXT("SetRate"),0,S.Treasury.Rate>12?Coral:Sea);
    UI.Card(X+612,Y+289,580,112,20);UI.Icon(Padlock,X+652,Y+345,40);UI.Txt(TEXT("准备金"),X+682,Y+333,18,Ink,0,0,1,true);UI.Txt(N(Q.Hold)+TEXT("%"),X+682,Y+358,16,Muted,0,0,1,true);Notches(UI,X+760,Y+332,406,5,60,5,Q.Hold,TEXT("SetHold"),0);
    UI.Card(X+24,Y+415,572,266,20);UI.Txt(TEXT("贷款余额"),X+48,Y+442,17,Muted,0,0,1,true);UI.Txt(TEXT("可贷 ")+Tens(Room),X+572,Y+442,16,Room?Pine:Brick,2,0,1,true);Trail(UI,X+48,Y+462,524,196,Q.LoanLog,Blue,10);
    // The largest debtors
    UI.Card(X+612,Y+415,580,266,20);UI.Txt(TEXT("主要借款人"),X+636,Y+442,17,Muted,0,0,1,true);TArray<const FTIFirm*> Owe;for(const auto& F:Q.Firms)if(F.Loan>0)Owe.Add(&F);Owe.Sort([](const FTIFirm& A,const FTIFirm& B){return A.Loan>B.Loan;});
    for(int I=0;I<FMath::Min(4,Owe.Num());++I)
    {
        const auto& F=*Owe[I];const auto& L=S.Lands[F.Island];const auto* B=L.ById(F.Place);if(!B)continue;const double V=Y+460+I*53,A=UI.Hover(X+622,V,560,51,TEXT("Inspect"),B->Id);if(A>0)UI.Round(X+622,V,560,51,14,Soft,A);
        UI.Drawing(B->Kind,X+656,V+25,44);UI.Txt(Plans[B->Kind].Label,X+686,V+25,17,Ink,0,160,1,true);UI.Txt(OwnerName(G,L,*B),X+850,V+25,15.5,Muted,0,130);if(F.Red>3)UI.Icon(Warn,X+1010,V+25,24);UI.Txt(Tens(F.Loan),X+1168,V+25,17,F.Red>3?Brick:Ink,2,0,1,true);
    }
    if(Owe.IsEmpty())UI.Txt(TEXT("暂无"),X+902,Y+560,18,Ghost,1);
}
// ---- who decides: the market or the president
struct FTurn {int Percent=0,Armed=0;double At=-9;} Verdict;         // Percent: 0 full, 1 half, 2 nothing. Armed: which of the two great buttons has been pressed once
constexpr int Shares[3]={100,50,0};
void Order(AHarborHUD& UI,double X,double Y,double W,int Icon,const TCHAR* Name,const TArray<FString>& Ways,int Now,FName Id,const TCHAR* Effect)
{
    UI.Card(X,Y,W,166,20);UI.Icon(Icon,X+42,Y+37,40);UI.Txt(Name,X+72,Y+37,19,Ink,0,0,1,true);UI.Segments(X+W-26-Ways.Num()*96,Y+17,Ways.Num()*96+6,42,Ways,Now,Id,0);
    UI.Lines(Effect,X+26,Y+92,16.5,W-52,Muted,1.55,2);
}
void Regime(AHarborHUD& UI,double X,double Y)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Economy;const double L=X+24,R=X+612,Wl=572,Wr=580;
    {
        int Ours=0,Theirs=0;for(const auto& Land:G.S.Lands)if(Land.Owned)for(const auto& B:Land.Places)if(Leasable(B.Kind)&&B.Owner!=Vacant)++(B.Owner?Theirs:Ours);
        const double Share0=StateShare(G),W=Wl-52;UI.Card(L,Y+163,Wl,166,20);UI.Txt(TEXT("国营比重"),L+26,Y+196,19,Ink,0,0,1,true);UI.Txt(Share(Share0,0),L+Wl-26,Y+196,28,Ink,2,0,1,true);
        UI.Round(L+26,Y+222,W,18,8,Sea);UI.Round(L+26,Y+222,FMath::Max(16.,W*Share0*UI.Fade),18,8,Gold);UI.Txt(TEXT("按就业人数"),L+26,Y+262,15,Muted);
        UI.Dot(L+30,Y+298,6,Gold);UI.Txt(TEXT("国营 ")+N(Ours)+TEXT(" 处"),L+44,Y+298.5,17,Ink,0,0,1,true);UI.Dot(L+214,Y+298,6,Sea);UI.Txt(TEXT("民营 ")+N(Theirs)+TEXT(" 处"),L+228,Y+298.5,17,Ink,0,0,1,true);
        const double Zeal=Drive(G);UI.Txt(Share(Zeal,0),L+Wl-26,Y+298.5,17,Zeal<.99?Brick:Ink,2,0,1,true);UI.Txt(TEXT("国营效率"),L+Wl-146,Y+298.5,16,Muted);
    }
    static const TCHAR* Entry_[3]={TEXT("国民与外资可自行开业，也可接手你划出的地块。"),TEXT("只有你划出的民营地块可以开业。"),TEXT("不再有新的民营企业，现有企业照常经营。商会强烈不满。")};
    static const TCHAR* Cap_[3]={TEXT("商家自行定价，缺货就涨，滞销就降。"),TEXT("售价不得高于原价，房租停涨。涨价压力会积累，放开后一并释放。"),TEXT("一律按最低价出售，房租停涨。顾客增多，商家利润大减。")};
    Order(UI,R,Y+163,Wr,Handshake,TEXT("民间投资"),{TEXT("自由"),TEXT("审批"),TEXT("禁止")},Q.Entry,TEXT("SetEntry"),Entry_[FMath::Clamp(Q.Entry,0,2)]);
    Order(UI,L,Y+339,Wl,Receipt,TEXT("物价管制"),{TEXT("放开"),TEXT("限价"),TEXT("低价")},Q.Cap,TEXT("SetCap"),Cap_[FMath::Clamp(Q.Cap,0,2)]);
    Order(UI,R,Y+339,Wr,Coin,TEXT("民营工资"),{TEXT("市场"),TEXT("统一")},int(Q.OnePay),TEXT("SetOnePay"),Q.OnePay?TEXT("与公务员日薪相同，由你一并决定。"):TEXT("企业自行定薪，人手紧缺时上涨。"));
    if(P.T-Verdict.At>4)Verdict.Armed=0;
    {
        static const TCHAR* Take_[3]={TEXT("业主得到全额补偿，贷款照常归还。"),TEXT("补偿只有一半，部分贷款成为银行坏账。业主与商会不满。"),TEXT("没有补偿，全部贷款成为银行坏账。商会、长老与外国强烈不满。")};
        const int Cost=TakeoverCost(G,Shares[Verdict.Percent]);const bool Any=TakeoverCost(G,100)>0;Order(UI,L,Y+515,Wl,Harbor::Vote,TEXT("国有化"),{TEXT("足额"),TEXT("半价"),TEXT("无偿")},Verdict.Percent,TEXT("TakePercent"),Take_[Verdict.Percent]);
        UI.Button(L+Wl-236,Y+631,210,40,Verdict.Armed==1?FString(TEXT("确认收归")):Any?TEXT("全部收归 ")+(Cost?Tens(-Cost):FString(TEXT("0"))):FString(TEXT("已全部国营")),TEXT("TakeOver"),0,0,Verdict.Armed==1?Danger:Neutral,-1,Any&&G.S.Wallet>=Cost,Any?TEXT("国库不足"):TEXT(""));
    }
    {
        const int Gain=SelloutGain(G);UI.Card(R,Y+515,Wr,166,20);UI.Icon(Arrows,R+42,Y+552,38);UI.Txt(TEXT("私有化"),R+72,Y+552,19,Ink,0,0,1,true);UI.Lines(TEXT("全部国营产业按七折出售。工人与长老不满，电价、水价与学费改由业主收取。"),R+26,Y+592,16.5,Wr-52,Muted,1.55,2);
        UI.Button(R+Wr-236,Y+631,210,40,Verdict.Armed==2?FString(TEXT("确认出售")):TEXT("全部出售 +")+Tens(Gain),TEXT("SellOut"),0,0,Verdict.Armed==2?Danger:Neutral,-1,Gain>0);
    }
}
// ---- the desk
struct FLine {FString Name,Value;uint32 Tint=Ink;};
int OfferIcon(int Kind){static const int Icons_[CountOffers]={Globe,Handshake,Coin,Heart,Friends,Plane,Arrows,Container,Gear,Megaphone,Harbor::Bank};return Icons_[FMath::Clamp(Kind,0,CountOffers-1)];}
TArray<FLine> Terms(const FSim& G,const FTIOffer& Q)
{
    TArray<FLine> Out;const auto& L=G.S.Lands[0];const auto* R=L.Person(Q.Person);const int C=FMath::Clamp(Q.Country,0,int(CountCountries)-1);
    auto Add=[&](const TCHAR* Name,const FString& Value,uint32 Tint=Ink){Out.Add({Name,Value,Tint});};
    switch(Q.Kind)
    {
    case OfferBuilder:Add(TEXT("投资方"),CountryNames[C]);Add(TEXT("土地款"),TEXT("+")+Dollars(Q.Money),Pine);Add(TEXT("新增岗位"),N(Q.Many));Add(TEXT("利润"),TEXT("汇往海外"),Brick);break;
    case OfferLoan:Add(TEXT("申请人"),R?R->Name:FString(TEXT("–")));Add(TEXT("贷款"),Tens(Q.Money));Add(TEXT("预计回本"),N(HoursOf(Prospect(G,L,Q.Building,L.Dock+FIntPoint(6,0)).Days()))+TEXT(" 天"));Add(TEXT("倒闭时"),TEXT("国库代偿"),Brick);break;
    case OfferBuyout:{Add(TEXT("出价"),TEXT("+")+Tens(Q.Money),Pine);const auto* Shop=ShopAt(G.S,Q.Place);if(Shop&&Shop->Past.Num())Add(TEXT("昨日利润"),Swing(Shop->Past[0].Net()/10),GoodBad(Shop->Past[0].Net()));Add(TEXT("工人派系"),TEXT("−2"),Brick);break;}
    case OfferRescue:{const auto* F=FirmAt(G.S,Q.Place);Add(TEXT("补贴"),TEXT("−")+Tens(Q.Money),Brick);if(F){Add(TEXT("连续亏损"),N(F->Red)+TEXT(" 天"),Brick);Add(TEXT("日亏损"),Tens(FMath::Abs(FMath::RoundToInt32(FirmProfit(*F)))),Brick);}Add(TEXT("涉及员工"),N(Q.Many)+TEXT(" 人"));break;}
    case OfferWorkers:Add(TEXT("来源"),CountryNames[C]);Add(TEXT("人数"),N(Q.Many)+TEXT(" 人"));Add(TEXT("民营工资"),TEXT("−3%"));Add(TEXT("工人派系"),TEXT("−4"),Brick);break;
    case OfferCharter:Add(TEXT("客源"),CountryNames[C]);Add(TEXT("包机费"),TEXT("+")+Dollars(Q.Money),Pine);Add(TEXT("客流"),TEXT("+45%，5 天"));break;
    case OfferSwap:Add(TEXT("合作方"),CountryNames[C]);Add(TEXT("即期入账"),TEXT("+")+Dollars(Q.Money),Pine);Add(TEXT("远期归还"),TEXT("−")+Dollars(Q.Many),Brick);Add(TEXT("还款节奏"),TEXT("每日 $800"));break;
    case OfferTariff:Add(TEXT("谈判方"),CountryNames[C]);Add(TEXT("关税下调"),N(TaxOf(G,TaxCustoms))+TEXT("% → ")+N(Q.Many)+TEXT("%"));Add(TEXT("采购订单"),TEXT("+")+Dollars(Q.Money),Pine);Add(TEXT("驳回"),TEXT("出口遭报复关税"),Brick);break;
    case OfferUpgrade:{Add(TEXT("合资方"),CountryNames[C]);Add(TEXT("外资投入"),TEXT("+")+Dollars(Q.Money),Pine);if(const auto* B=L.ById(Q.Place))Add(TEXT("产线等级"),N(B->Level)+TEXT(" → ")+N(B->Level+1),Pine);Add(TEXT("工期"),TEXT("减半立即开工"));break;}
    case OfferStrike:Add(TEXT("公务员日薪"),Tens(L.Salary)+TEXT(" → ")+Tens(Q.Many));Add(TEXT("驳回"),TEXT("国营单位停工 3 天"),Brick);break;
    default:Add(TEXT("注资"),TEXT("−")+Tens(Q.Money),Brick);Add(TEXT("银行信心"),N(G.S.Economy.Trust),Brick);Add(TEXT("国民存款"),Tens(Deposits(G)));break;
    }
    return Out;
}
void Desk(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Economy;const int Many=FMath::Max(1,FMath::Min(3,Q.Offers.Num()));const double Cw=356,Wide=Many*(Cw+16)+32;
    double X,Y;UI.Frame(X,Y,FMath::Max(560.,Wide),560,TEXT("提案"),Handshake);const double Left=X+(FMath::Max(560.,Wide)-Many*(Cw+16)+16)*.5;
    if(Q.Offers.IsEmpty()){UI.Txt(TEXT("暂无提案"),X+FMath::Max(560.,Wide)*.5,Y+320,18,Ghost,1);return;}
    for(int I=0;I<FMath::Min(3,Q.Offers.Num());++I)
    {
        const auto& O=Q.Offers[I];const double A=Left+I*(Cw+16),U=Y+106;UI.Card(A,U,Cw,430,22);if(!I)Explain(UI,TEXT("OfferCard"),A,U,Cw,430);
        UI.Dot(A+Cw*.5,U+82,60,Soft);if(O.Building>=0)UI.Drawing(O.Building,A+Cw*.5,U+80,124);else UI.Icon(OfferIcon(O.Kind),A+Cw*.5,U+82,78);
        const FString Days=O.Due<=G.S.Day?FString(TEXT("今日截止")):N(O.Due-G.S.Day)+TEXT(" 天");const double Long=UI.Len(Days,14,0,true)+22;UI.Chip(A+Cw-Long-14,U+14,Long,Days,O.Due<=G.S.Day?Blush:Soft,O.Due<=G.S.Day?Brick:Muted,26);
        UI.Txt(OfferTitle(O),A+Cw*.5,U+166,21,Ink,1,0,1,true);if(O.Building>=0)UI.Txt(Plans[O.Building].Label,A+Cw*.5,U+192,16,Muted,1);
        double V=U+214;for(const auto& Line:Terms(G,O)){UI.Txt(Line.Name,A+24,V+15,16,Muted);UI.Txt(Line.Value,A+Cw-24,V+15,16.5,Line.Tint,2,210,1,true);V+=33;}
        const int Cost=O.Kind==OfferRescue||O.Kind==OfferBank?O.Money:0;
        UI.Button(A+20,U+366,(Cw-52)*.5,48,TEXT("驳回"),TEXT("Offer"),O.Id,0,Neutral);UI.Button(A+32+(Cw-52)*.5,U+366,(Cw-52)*.5,48,O.Kind==OfferBuilder||O.Kind==OfferLoan?TEXT("批准选址"):TEXT("批准"),TEXT("Offer"),O.Id,1,Primary,-1,G.S.Wallet>=Cost||!Cost,TEXT("国库不足"));
    }
}
}
bool EconomyPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Desk){Desk(UI);return true;}
    if(Page!=EPage::Economy)return false;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("经济"),Trend);UI.Tabs(X+24,Y+106,1168,{TEXT("概况"),TEXT("企业"),TEXT("就业"),TEXT("住房"),TEXT("银行"),TEXT("体制")});
    switch(UI.Captain->Tab){case 5:Regime(UI,X,Y);break;case 1:Firms(UI,X,Y);break;case 2:Work(UI,X,Y);break;case 3:Homes(UI,X,Y);break;case 4:Banks(UI,X,Y);break;default:Overview(UI,X,Y);break;}
    return true;
}
bool EconomyCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;
    if(Command==TEXT("SetEntry"))return SetEntry(G,B),true;
    if(Command==TEXT("SetCap"))return SetCap(G,B),true;
    if(Command==TEXT("SetOnePay"))return SetOnePay(G,B!=0),true;
    if(Command==TEXT("TakePercent")){Verdict.Percent=FMath::Clamp(B,0,2);Verdict.Armed=0;return true;}
    if(Command==TEXT("TakeOver")||Command==TEXT("SellOut"))
    {
        // Twice, so that it is no slip of the hand
        const int Which=Command==TEXT("TakeOver")?1:2;if(Verdict.Armed!=Which||P.T-Verdict.At>4){Verdict.Armed=Which;Verdict.At=P.T;return true;}
        Verdict.Armed=0;if(Which==1?TakeOver(G,Shares[Verdict.Percent]):SellOut(G))P.Sfx(SfxBuzz);return true;
    }
    if(Command==TEXT("SetHold"))return SetHold(G,B),true;
    if(Command==TEXT("Let")){P.Let=B!=0;return true;}
    if(Command==TEXT("Offer"))
    {
        const auto* O=G.S.Economy.Offers.FindByPredicate([A](const auto& One){return One.Id==A;});const int Kind=O?O->Kind:-1,Building=O?O->Building:-1;
        if(!Tide::Answer(G,A,B!=0))return true;
        if(B&&(Kind==OfferBuilder||Kind==OfferLoan)){P.DropTool();P.Let=false;P.Plan=Building;P.Rotate=0;P.Show(EPage::Plan);}
        else if(G.S.Economy.Offers.IsEmpty())P.Show(EPage::Play);
        return true;
    }
    return false;
}
void DeskRows(AHarborHUD& UI,double Right,double& Down)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Economy;constexpr double Wide=300;const double X=Right-Wide;
    auto Row=[&](int Icon,int Building,const FString& Title,const FString& Note,bool Late,EPage Page,FName Id,int A1)
    {
        const double A=UI.Hover(X,Down,Wide,50,Id,A1),U=Down-A*1.5;UI.Shade(X,U,Wide,50,18,.2);UI.Round(X,U,Wide,50,18,Fresh,.97);UI.Round(X,U+10,4,30,2,Late?Coral:Gold);(void)Page;
        if(Building>=0)UI.Drawing(Building,X+34,U+25,44);else UI.Icon(Icon,X+34,U+25,32);UI.Txt(Title,X+62,U+25.5,17,Ink,0,140,1,true);UI.Txt(Note,X+Wide-34,U+25.5,15,Late?Brick:Muted,2,90,1,true);Arrow(UI,X+Wide-18,U+25,4.6,2.4,A>.3?Sea:Ghost,1);Down+=58;
    };
    if(Q.Grant.Id)Row(Handshake,Q.Grant.Building,TEXT("待选址"),Plans[Q.Grant.Building].Label,true,EPage::Plan,TEXT("Plan"),Q.Grant.Building);
    for(int I=0;I<FMath::Min(3,Q.Offers.Num());++I){const auto& O=Q.Offers[I];const int Days=O.Due-G.S.Day;Row(OfferIcon(O.Kind),O.Building,OfferTitle(O),Days<=0?FString(TEXT("今日截止")):N(Days)+TEXT(" 天"),Days<=0,EPage::Desk,TEXT("Page"),int(EPage::Desk));}
}
void MarketSigns(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& L=P.Game.Here();auto* PC=UI.GetOwningPlayerController();if(!PC||P.LiveZoom>11500.)return;
    auto Sign=[&](FVector2D At,int Kind,const FString& Text,uint32 Back,uint32 Fore)
    {
        FVector2D V;if(!PC->ProjectWorldLocationToScreen(WorldAt(L.Id,At,250),V))return;V/=UI.Sc;if(V.X<60||V.X>UI.W-60||V.Y<104||V.Y>UI.H-126)return;
        const double Wide=UI.Len(Text,14.5,0,true)+(Kind>=0?54:24);UI.Shade(V.X-Wide*.5,V.Y-17,Wide,34,17,.2);UI.Round(V.X-Wide*.5,V.Y-17,Wide,34,17,Back,.97);if(Kind>=0)UI.Drawing(Kind,V.X-Wide*.5+22,V.Y,30);UI.Txt(Text,V.X+(Kind>=0?14:0),V.Y+.5,14.5,Fore,1,0,1,true);
    };
    for(const auto& Z:L.Zones)if(Z.Want>=0){const double Wait=Patience(P.Game,L,Z.Want);Sign(MiddleOf(Z.Want,Z.Cell,Z.Turn),Z.Want,Z.Days>Wait*1.25?TEXT("利润不足"):TEXT("招商"),Z.Days>Wait*1.25?Blush:Fresh,Z.Days>Wait*1.25?Brick:Pine);}
    for(const auto& B:L.Places)if(B.Owner==Vacant)Sign(MiddleOf(B.Kind,B.Cell,B.Turn),-1,TEXT("招租"),Deep,White);
}
}
