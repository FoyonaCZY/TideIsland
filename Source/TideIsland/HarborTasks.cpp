#include "HarborTasks.h"
#include "IslandCompany.h"
#include "IslandGuide.h"
#include "IslandAims.h"
#include "IslandServices.h"
#include "HarborKit.h"
#include "IslandModules.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double Wide=1200,Tall=704,Inner=1148,Body=584;

TArray<FGoal> Goals(const FSim& G)
{
    using namespace Tide;
    auto Go=[](EPage Page){return FFix{FString(),TEXT("Page"),int(Page),0};};
    TArray<FGoal> Out;
    for(const auto& Aim:AimsOf(G,G.S.Chapter))
    {
        const int V=Aim.Value,T=Aim.Target;
        switch(Aim.What)
        {
        case AimPeople:Out.Add(FGoal{TEXT("国民达到 ")+N(T)+TEXT(" 人"),V,T,Friends,-1,Go(EPage::Nation)});break;
        case AimSupply:
        {
            static const int Signs_[CountServices]={Bolt,Drop,Bin,Truck,Wifi,Cottage,HospitalIcon,SchoolCap,PoliceIcon,Plane};FGoal One{T>=100?FString(ServiceNames[Aim.Kind])+TEXT("满足全岛需求"):FString(ServiceNames[Aim.Kind])+TEXT("满足 ")+N(T)+TEXT("% 需求"),V,T,Signs_[Aim.Kind],-1,Go(EPage::Nation)};One.Percent=true;Out.Add(One);break;
        }
        case AimDollars:Out.Add(FGoal{TEXT("累计出口创汇 $")+N(T*10),V*10,T*10,Dollar,-1,Go(EPage::Trade)});break;
        case AimVisitors:Out.Add(FGoal{TEXT("累计接待游客 ")+N(T)+TEXT(" 人"),V,T,Ticket,-1,Go(EPage::Tourism)});break;
        case AimTransit:Out.Add(FGoal{TEXT("单日过境收入 $")+N(T*10),V*10,T*10,Helm,-1,Go(EPage::Transit)});break;
        case AimRoutes:Out.Add(FGoal{TEXT("开通 ")+N(T)+TEXT(" 条航线"),V,T,Globe,-1,Go(EPage::Tourism)});break;
        case AimTerm:Out.Add(FGoal{TEXT("赢得 1 次大选"),V,T,Medal,-1,Go(EPage::Politics)});break;
        case AimIslands:Out.Add(FGoal{TEXT("拥有 ")+N(T)+TEXT(" 座岛屿"),V,T,Boat,-1,Go(EPage::Map)});break;
        case AimServices:Out.Add(FGoal{TEXT("十项公共服务平均 ")+N(T/10)+TEXT(" 级"),V,T,Layers,-1,Go(EPage::Nation),false,true});break;
        case AimRank:Out.Add(FGoal{TEXT("世界排名升至第 ")+N(T),V,T,Trophy,-1,Go(EPage::Nation),true});break;
        default:break;
        }
    }
    return Out;
}
// Ten stops on the way to the top. What is done carries a tick, what comes next stands out.
void Way(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=G.S;
    static const int Signs[]={Home,CoconutGrove,Beach,School,CargoPort,Airport,-Harbor::Medal,Station,-Harbor::Trophy,-Harbor::Crown};
    UI.Round(X,Y,W,H,22,0xe3f0f2);
    auto Stop=[&](int I){const int Row=I/4,Col=Row%2?3-I%4:I%4;return FVector2D(X+W*.125+Col*W*.25,Y+92+Row*172);};
    for(int Pass=0;Pass<2;++Pass)for(int I=0;I+1<StoryCount;++I)
    {
        const FVector2D A=Stop(I),B=Stop(I+1);const bool Walked=I<S.Chapter;const uint32 Tint=Walked?Jade:0xc3d6da;
        if(FMath::Abs(A.Y-B.Y)<1){if(!Pass)UI.Stroke(A.X,A.Y,B.X,B.Y,11,Tint);}
        else if(!Pass)
        {
            // Round the corner
            const double Side=A.X>X+W*.5?1:-1;FVector2D Last=A;
            for(int K=1;K<=18;++K){const double T=double(K)/18,Bow=FMath::Sin(T*PI)*46*Side;const FVector2D C(A.X+Bow,FMath::Lerp(A.Y,B.Y,T));UI.Stroke(Last.X,Last.Y,C.X,C.Y,11,Tint);Last=C;}
        }
    }
    for(int I=0;I<StoryCount;++I)
    {
        FArrive In(UI,I/2,UI.PageSince,0,10);
        const FVector2D C=Stop(I);const bool Done=I<S.Chapter,Now=I==S.Chapter;const double R=Now?50+(P.Subtle?0:FMath::Sin(P.T*3)*1.6):41;
        if(Now)UI.Dot(C.X,C.Y,R+7,Gold);UI.Shade(C.X-R+4,C.Y-R+6,R*2-8,R*2-6,R-4,.16);UI.Dot(C.X,C.Y,R,Fresh);UI.Dot(C.X,C.Y,R-5,Done?Leaf:Now?Butter:Soft);
        if(Signs[I]>=0)UI.Drawing(Signs[I],C.X,C.Y-3,R*1.7,Done||Now?1.:.42);else UI.Icon(-Signs[I],C.X,C.Y,R*1.2,Now||Done?1.:.42);
        if(Done){UI.Dot(C.X+R*.72,C.Y-R*.72,14,Fresh);UI.Dot(C.X+R*.72,C.Y-R*.72,12,Jade);CheckMark(UI,C.X+R*.72,C.Y-R*.72,5,2.7,White);}
        UI.Txt(Chapters[I].Name,C.X,C.Y+R+20,Now?18.5:15.5,Now?Ink:Done?Pine:Muted,1,150,1,true);
    }
    // The former owner has something to say about it
    const FString Said=S.Chapter<StoryCount?FString(Chapters[S.Chapter].Letter):FString(TEXT("干得漂亮。"));const double Long=UI.Len(Said,17.5)+36,Low=Y+H-62;
    UI.Dot(X+W-52,Low+20,30,Fresh);UI.Face(101,X+W-52,Low+20,58);UI.Round(X+W-98-Long,Low-3,Long,46,18,Fresh);for(int I=0;I<9;++I)UI.Rect(X+W-99+I,Low+20-(9-I)*.7,1.4,(9-I)*1.4,Fresh);UI.Txt(Said,X+W-98-Long*.5,Low+20.5,17.5,Ink,1);
}
void ToDo(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G)
{
    using namespace Tide;
    const auto& S=G.S;UI.Card(X,Y,W,H,22);
    if(S.Chapter>=StoryCount){UI.Icon(Trophy,X+W*.5,Y+H*.5-40,190);UI.PageButton(X+18,Y+H-74,W-36,56,TEXT("排名"),EPage::Marketing,Trophy,Primary);return;}
    const auto& Story=Chapters[S.Chapter];const auto Tasks=Goals(G);const bool Ready=G.Objective()>=100;
    UI.Txt(Story.Name,X+24,Y+45,28,Ink,0,W-140,1,true);
    {const double Share=G.Objective()*.01*Roll(UI,8300,1.,7.);Ring(UI,X+W-54,Y+45,27,8,Share,Ready?Gold:Sea,Rule);UI.Txt(N(FMath::RoundToInt(Share*100)),X+W-54,Y+45.5,16,Ink,1,0,1,true);}
    double U=Y+94;const auto Opens=G.OpenedBy(S.Chapter+1);constexpr int PerRow=6;const int Shelves=FMath::DivideAndRoundUp(Opens.Num(),PerRow);const double Below=Opens.Num()?20+Shelves*62:0,Row=FMath::Min(76.,(H-94-88-Below)/FMath::Max(1,Tasks.Num()));
    for(int I=0;I<Tasks.Num();++I)
    {
        FArrive In(UI,2+I,UI.PageSince);
        const auto& T=Tasks[I];const bool Done=T.Done(),Go=!Done&&!T.Fix.Id.IsNone()&&!(T.Fix.Id==TEXT("Plan")&&G.Locked(T.Fix.A));
        const double Over=Go?UI.Hover(X+16,U,W-32,Row-8,T.Fix.Id,T.Fix.A,T.Fix.B):0.,Mid=U+(Row-8)*.5-Over*1.5;
        UI.Round(X+16,U-Over*1.5,W-32,Row-8,16,Done?Leaf:Soft,Done?1.:.75+.25*Over);
        if(T.Kind>=0)UI.Drawing(T.Kind,X+48,Mid,58);else UI.Icon(T.Icon,X+48,Mid,40);
        UI.Txt(T.Label,X+84,Mid-9,18,Done?Pine:Ink,0,W-220,1,true);UI.Txt(T.Count(),X+W-(Done||Go?56:32),Mid-9,17,Done?Pine:Muted,2,0,1,true);
        UI.Meter(X+84,Mid+12,W-(Done||Go?140:116),7,T.Share()*Roll(UI,uint32(8310+I),1.,8.),Done?Jade:Gold,Done?0xa8e6d8:Rule);
        if(Done){UI.Dot(X+W-36,Mid,12,Jade);CheckMark(UI,X+W-36,Mid,5,2.7,White);}else if(Go)Arrow(UI,X+W-36,Mid,6,3,Over>.3?Sea:Ghost,1);
        U+=Row;
    }
    if(Opens.Num())
    {
        const double Q=Y+H-86-Below,Cell=(W-32)/PerRow;
        for(int I=0;I<Opens.Num();++I)
        {
            const double A=X+16+(I%PerRow)*Cell,V=Q+10+(I/PerRow)*62,Over=UI.Hover(A,V,Cell-5,57,NAME_None,I+1,0,Plans[Opens[I]].Label);
            UI.Round(A,V,Cell-5,57,14,Over>.02?Leaf:Soft,.8);UI.Drawing(Opens[I],A+Cell*.5-2.5,V+28-Over*2,60+Over*4,.75+.25*Over);
            UI.Dot(A+Cell-14,V+10,8.5,Fresh);UI.Icon(Padlock,A+Cell-14,V+10,13);
        }
    }
    UI.Button(X+16,Y+H-74,W-32,58,(Ready?TEXT("领取奖励  "):TEXT("奖励  "))+Tens(Story.Reward),TEXT("Chapter"),0,0,Ready?Special:OnLight,Coin,Ready);
}
void Orders(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=G.S;const auto& L=G.Here();
    if(S.Orders.IsEmpty()){UI.Icon(Parcel,X+Inner*.5,Y+260,170,.4);return;}
    TArray<int> Turn;for(int I=0;I<S.Orders.Num();++I)Turn.Add(I);Turn.StableSort([&](int A,int B){return S.Orders[A].Due<S.Orders[B].Due;});
    constexpr int Per=6;P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Turn.Num()-1)/Per));const double Cw=(Inner-32)/3,Ch=Turn.Num()>Per?262:276;
    for(int K=0;K<Per&&P.Scroll*Per+K<Turn.Num();++K)
    {
        const int I=Turn[P.Scroll*Per+K];const auto& O=S.Orders[I];const double A=X+(K%3)*(Cw+16),U=Y+(K/3)*(Ch+14);
        FArrive In(UI,1+K,UI.PageSince);
        const int Have=S.Pack[O.Good]+L.Stocks[O.Good],Lack=FMath::Max(0,O.Qty-Have);const bool Ready=!Lack;
        // The clock runs until ten in the evening of the last day
        const int Left=FMath::Max(0,(O.Due-S.Day)*(Dusk-DayStart)+Dusk-S.Minute),Hours=Left/60;const bool Hot=O.Due<=S.Day;
        UI.Card(A,U,Cw,Ch,20,Ready?.4:0.);
        UI.Round(A+14,U+14,104,104,22,Goods[O.Good].Shade,.20);UI.Good(O.Good,A+66,U+66,98);
        {const FString Many=TEXT("×")+N(O.Qty);const double W=UI.Len(Many,17,0,true)+18;UI.Round(A+122-W,U+94,W,28,14,Ink);UI.Txt(Many,A+122-W*.5,U+108.5,17,White,1,0,1,true);}
        UI.Txt(Goods[O.Good].Label,A+134,U+32,20,Ink,0,Cw-150,1,true);UI.Txt(O.Who,A+134,U+57,14.5,Muted,0,Cw-148);UI.Icon(Coin,A+146,U+88,28);UI.Txt(Tens(O.Pay),A+164,U+88.5,23,Amber,0,Cw-180,1,true);
        const double Span=4.*(Dusk-DayStart),Share=FMath::Clamp(Left/Span,.02,1.);
        UI.Icon(Clock,A+27,U+142,26,1,Hot&&!P.Subtle?FMath::Sin(P.T*14)*8*FMath::Max(0.,FMath::Sin(P.T*1.4)):0.);
        const FString Until=Hot?(Hours?FString::Printf(TEXT("%d 小时"),Hours):FString::Printf(TEXT("%d 分钟"),Left)):O.Due==S.Day+1?FString(TEXT("明天")):FString::Printf(TEXT("%d 天"),O.Due-S.Day);
        const double Track=Cw-64-FMath::Max(80.,UI.Len(Until,14.5,0,Hot)+14);UI.Round(A+46,U+139,Track,8,4,Rule);UI.Round(A+46,U+139,FMath::Max(8.,Track*Share),8,4,Hot?Coral:Share<.4?Gold:Jade);
        UI.Txt(Until,A+Cw-16,U+143,14.5,Hot?Brick:Muted,2,0,1,Hot);
        UI.Round(A+14,U+160,Cw-28,34,12,Ready?Leaf:Butter);UI.Icon(Pack,A+30,U+177,22);const double Hand=UI.Txt(N(S.Pack[O.Good]),A+44,U+177.5,15,Ready?Pine:Umber,0,0,1,true);UI.Icon(Crate,A+64+Hand,U+177,22);UI.Txt(N(L.Stocks[O.Good]),A+78+Hand,U+177.5,15,Ready?Pine:Umber,0,0,1,true);if(Ready){UI.Dot(A+Cw-34,U+177,10,Jade);CheckMark(UI,A+Cw-34,U+177,4.4,2.4,White);}else UI.Txt(TEXT("还差 ")+N(Lack),A+Cw-28,U+177.5,15,Umber,2,0,1,true);
        if(Ready)UI.Button(A+14,U+Ch-62,Cw-28,48,TEXT("交付"),TEXT("Submit"),I,0,Primary,Truck);
        else
        {
            const int Cost=G.Ask(O.Good)*Lack;const bool Buyable=O.Good!=Pearl,Worth=Cost<O.Pay;
            if(Buyable&&Worth&&G.CanHold(O.Good,Lack))UI.Button(A+14,U+Ch-62,Cw-28,48,TEXT("补齐 ")+Tens(Cost),TEXT("Buy"),O.Good,Lack,Neutral,Basket,S.Wallet>=Cost,TEXT("利润 ")+Swing(O.Pay-Cost));
            else UI.Button(A+14,U+Ch-62,Cw-28,48,Buyable?TEXT("进货"):TEXT("赶海获得"),Buyable?TEXT("Restock"):TEXT("Page"),Buyable?O.Good:int(EPage::Play),0,Neutral,Truck);
        }
    }
    UI.Paging(X,Y+Body-38,360,Turn.Num(),Per);
}
int JobIcon(const FTICommission& Job)
{
    switch(Job.Kind)
    {
    case ETICommissionKind::OperatingProfit:return Trend;case ETICommissionKind::Ecology:return Bin;case ETICommissionKind::SeaLogistics:return Boat;case ETICommissionKind::FactoryDelivery:return Tools;
    case ETICommissionKind::SeasonalHarvest:return Harbor::Grain;case ETICommissionKind::Hospitality:return Bed;case ETICommissionKind::Friendships:return Heart;case ETICommissionKind::Community:return Friends;default:return Mail;
    }
}
const TCHAR* JobUnit(ETICommissionKind Kind)
{
    switch(Kind){case ETICommissionKind::OperatingProfit:case ETICommissionKind::Ecology:case ETICommissionKind::Community:return TEXT("");case ETICommissionKind::Hospitality:case ETICommissionKind::Friendships:return TEXT("");default:return TEXT("");}
}
void Week(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=G.S;const bool Open=S.Day>=15||S.Chapter>=OpeningCount;
    if(!Open||S.Commissions.IsEmpty())
    {
        UI.Card(X,Y,Inner,Body,22);UI.Icon(Open?Calendar:Padlock,X+Inner*.5,Y+200,150,Open?.5:.8);UI.Txt(Open?FString(TEXT("明天更新")):FString::Printf(TEXT("%d 天后开放"),FMath::Max(1,15-S.Day)),X+Inner*.5,Y+316,26,Ink,1,0,1,true);
        if(!Open){UI.Round(X+Inner*.5-190,Y+350,380,10,5,Rule);UI.Round(X+Inner*.5-190,Y+350,FMath::Max(10.,380.*S.Day/15.*Roll(UI,8400,1.)),10,5,Gold);}
        return;
    }
    constexpr int Per=3;P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Commissions.Num()-1)/Per));const double Cw=(Inner-32)/3,Ch=Body-46;
    for(int K=0;K<Per&&P.Scroll*Per+K<S.Commissions.Num();++K)
    {
        const auto& Job=S.Commissions[P.Scroll*Per+K];const auto State=CommissionState(Job,S.Day);const bool Ready=State==ECommissionState::Ready,Claimed=State==ECommissionState::Claimed,Late=State==ECommissionState::Expired;
        FArrive In(UI,1+K,UI.PageSince);const double A=X+K*(Cw+16),C=A+Cw*.5;const int Target=FMath::Max(1,Job.Target),Now=FMath::Clamp(Job.Progress,0,Target);
        UI.Card(A,Y,Cw,Ch,22,Ready?.6:0.,Ready);if(Claimed||Late)UI.Round(A,Y,Cw,Ch,22,Soft,.7);
        const double Share=double(Now)/Target*Roll(UI,uint32(8410+Job.Id%64),1.,6.);Ring(UI,C,Y+112,76,13,Share,Ready?Gold:Late?0xf5a79e:Sea,Rule);
        if(Job.Kind==ETICommissionKind::SeasonalHarvest&&Job.Item>=0&&Job.Item<CountItems)UI.Good(Job.Item,C,Y+112,100,Late?.5:1.);else UI.Icon(JobIcon(Job),C,Y+112,92,Late?.5:1.);
        if(Claimed){UI.Dot(C+56,Y+58,20,Jade);CheckMark(UI,C+56,Y+58,8,4,White);}
        UI.Txt(CommissionTitle(Job),C,Y+222,24,Claimed||Late?Muted:Ink,1,Cw-30,1,true);
        UI.Txt(N(Now)+TEXT(" / ")+N(Job.Target)+JobUnit(Job.Kind),C,Y+256,19,Ready?Umber:Late?Brick:Pine,1,0,1,true);
        const auto Rows=UI.Wrapped(CommissionDetail(Job),15,Cw-48,5);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],C,Y+290+I*23,15,Muted,1);
        UI.Icon(Coin,A+38,Y+Ch-92,30);UI.Txt(Tens(Job.Reward),A+58,Y+Ch-91.5,18,Amber,0,0,1,true);UI.Icon(Flame,A+Cw-66,Y+Ch-92,26);UI.Txt(TEXT("+")+N(Job.Fame),A+Cw-50,Y+Ch-91.5,16,Muted,0,64,1,true);
        UI.Button(A+16,Y+Ch-66,Cw-32,50,Ready?FString(TEXT("领取")):Claimed?FString(TEXT("已领取")):CommissionStatusText(Job,S.Day),TEXT("Commission"),Job.Id,0,Ready?Special:OnLight,Ready?Coin:-1,Ready);
    }
    UI.Txt(S.CommissionRefreshDay>S.Day?FString::Printf(TEXT("%d 天后更新"),S.CommissionRefreshDay-S.Day):FString(TEXT("明天更新")),X+Inner,Y+Body-14,15,Muted,2);
    UI.Paging(X,Y+Body-38,360,S.Commissions.Num(),Per);
}
void Found(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    using namespace Tide;
    auto& P=*UI.Captain;const auto& S=G.S;const auto& L=G.Here();P.Pick=FMath::Clamp(P.Pick,0,int(CountItems)-1);
    auto Known=[&](int I){return S.Discoveries.IsValidIndex(I)&&S.Discoveries[I]!=0;};int Count=0;for(int I=0;I<CountItems;++I)Count+=Known(I);
    const double Left=Inner-360,Cell=Left/9,Row=(Body-44)/4;
    UI.Txt(Ratio(Count,CountItems),X+2,Y+16,18,Ink,0,0,1,true);UI.Round(X+110,Y+12,Left-266,9,4.5,Rule);UI.Round(X+110,Y+12,FMath::Max(9.,(Left-266)*Count/double(CountItems)*Roll(UI,8500,1.)),9,4.5,Jade);
    UI.PageButton(X+Left-142,Y-4,134,38,TEXT("鱼类"),EPage::FishBook,Harbor::Fish);
    for(int I=0;I<CountItems;++I)
    {
        FArrive In(UI,1+I/9,UI.PageSince);const double A=X+(I%9)*Cell,U=Y+44+(I/9)*Row,Cw=Cell-8,Ch=Row-8;const bool On=I==P.Pick,Seen=Known(I);
        const double Over=UI.Hover(A,U,Cw,Ch,TEXT("Select"),I),Q=U-Over*2.5;if(On)UI.Round(A-2.5,Q-2.5,Cw+5,Ch+5,18,Sea);
        UI.Round(A,Q,Cw,Ch,16,On?Leaf:Over>.02?Fresh:Soft,On||Over>.02?1.:.7);UI.Good(I,A+Cw*.5,Q+Ch*.5-14,62+Over*4,Seen?1.:.12);
        if(!Seen)UI.Txt(TEXT("?"),A+Cw*.5,Q+Ch*.5-12,30,Ghost,1,0,1,true);if(Seen)UI.Txt(Goods[I].Label,A+Cw*.5,Q+Ch-20,13.5,Ink,1,Cw-4,1,true);
    }
    const int I=P.Pick;const bool Seen=Known(I);const double A=X+Inner-344,W=344;UI.Card(A,Y,W,Body,22);
    UI.Round(A+W*.5-92,Y+34,184,184,40,Seen?Goods[I].Shade:Rule,Seen?.22:.6);UI.Good(I,A+W*.5,Y+126,170,Seen?1.:.14);if(!Seen)UI.Txt(TEXT("?"),A+W*.5,Y+128,70,Ghost,1,0,1,true);
    UI.Txt(Seen?Goods[I].Label:TEXT("未发现"),A+W*.5,Y+254,27,Seen?Ink:Ghost,1,W-30,1,true);
    if(Seen)
    {
        const double Half=(W-48)*.5;UI.Round(A+18,Y+400,Half,62,16,Soft,.8);UI.Icon(Pack,A+48,Y+431,34);UI.Txt(N(S.Pack[I]),A+74,Y+431.5,20,Ink,0,0,1,true);UI.Round(A+30+Half,Y+400,Half,62,16,Soft,.8);UI.Icon(Crate,A+60+Half,Y+431,34);UI.Txt(N(L.Stocks[I]),A+86+Half,Y+431.5,20,Ink,0,0,1,true);
        UI.Button(A+18,Y+Body-72,W-36,54,TEXT("交易"),TEXT("Fetch"),I,1,Primary,Basket);
    }
}
void Lately(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    // What happened, day by day. The things that matter stand out.
    auto& P=*UI.Captain;const auto& S=G.S;UI.Card(X,Y,Inner,Body,22);
    if(S.Chronicle.IsEmpty()){UI.Icon(Book,X+Inner*.5,Y+260,150,.35);return;}
    constexpr int Per=12;P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(S.Chronicle.Num()-1)/Per));FString Day;double U=Y+18;
    for(int K=0;K<Per&&P.Scroll*Per+K<S.Chronicle.Num();++K,U+=42.5)
    {
        const FString& Line=S.Chronicle[P.Scroll*Per+K];FString When,What;if(!Line.Split(TEXT("  "),&When,&What)){What=Line;When.Reset();}
        const bool Big=S.Letters.Contains(Line),New=When!=Day;Day=When;FArrive In(UI,1+K/3,UI.PageSince);
        UI.Rect(X+146,U+(New&&K?6:0),2,42.5-(New&&K?6:0),Rule);if(New)UI.Txt(When,X+130,U+20,15,Pine,2,0,1,true);
        UI.Dot(X+147,U+20,Big?8:5,Fresh);UI.Dot(X+147,U+20,Big?6.5:4,Big?Gold:Mint);
        if(Big)UI.Round(X+166,U+3,Inner-190,35,12,0xfff8e6);UI.Txt(What,X+180,U+20.5,15.5,Big?Ink:Muted,0,Inner-216,1,Big);
    }
    UI.Paging(X+18,Y+Body-46,Inner-36,S.Chronicle.Num(),Per);
}
// Forty things a country can be proud of, or not.
void Honours(AHarborHUD& UI,double X,double Y,const FSim& G)
{
    static const int Pictures[]={Harbor::Friends,Harbor::Resident,Harbor::Crown,Harbor::Tools,Harbor::Happy,Harbor::SchoolCap,Harbor::Dollar,Harbor::Container,Harbor::Coin,Harbor::Bank,Harbor::Receipt,Harbor::Percent,Harbor::Purse,Harbor::Loaf,Harbor::Handshake,Harbor::Layers,Harbor::Star,Harbor::Bolt,Harbor::Wave,Harbor::Pin,Harbor::Ship,Harbor::Radar,Harbor::Rocket,Harbor::Plane,Harbor::CoralIcon,Harbor::Ticket,Harbor::Bed,Harbor::Like,Harbor::Dislike,Harbor::Storm,Harbor::Vote,Harbor::Megaphone,Harbor::Heart,Harbor::Tick,Harbor::Law,Harbor::Mail,Harbor::EmbassyIcon,Harbor::Rugby,Harbor::Stamp,Harbor::Trophy};
    const auto& S=G.S;constexpr int Across=8,Down=5;const double Cw=(Inner-10*(Across-1))/Across,Ch=(Body-10*(Down-1))/Down;
    for(int I=0;I<UE_ARRAY_COUNT(Pictures)&&I<Tide::BadgeCount;++I)
    {
        FArrive In(UI,1+I/Across,UI.PageSince);const double A=X+(I%Across)*(Cw+10),U=Y+(I/Across)*(Ch+10),C=A+Cw*.5;const bool Done=S.Medals.IsValidIndex(I)&&S.Medals[I]>0;
        const int Goal=FMath::Max(1,Tide::Badges[I].Goal),Now=Done?Goal:FMath::Clamp(G.MedalProgress(I),0,Goal);
        UI.Card(A,U,Cw,Ch,18,Done?.35:0.,Done);if(!Done)UI.Round(A,U,Cw,Ch,18,Soft,.6);
        if(Done)UI.Dot(C,U+33,26,Butter);UI.Icon(Pictures[I],C,U+33,42,Done?1.:.34);
        UI.Txt(Tide::Badges[I].Title,C,U+68,15.5,Done?Ink:Muted,1,Cw-12,1,true);UI.Txt(Tide::Badges[I].Desc,C,U+(Done?90:86),12.5,Muted,1,Cw-10);
        if(Done)CheckMark(UI,A+Cw-20,U+18,6,3,Jade);else {const double Wide0=Cw-44;UI.Round(A+22,U+Ch-11,Wide0,5,2.5,Rule);if(Now)UI.Round(A+22,U+Ch-11,FMath::Max(5.,Wide0*Now/Goal),5,2.5,Jade);}
    }
}
void TaskScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("目标"),Trophy,FString());P.Tab=FMath::Clamp(P.Tab,0,2);
    static const TCHAR* Labels[]={TEXT("目标"),TEXT("成就"),TEXT("大事记")};static const int Pictures[]={Trophy,Medal,Book};double At=X+190;
    for(int I=0;I<3;++I)
    {
        const bool On=P.Tab==I;const double W=UI.Len(Labels[I],17,0,true)+60,Over=UI.Hover(At,Y+25,W,44,TEXT("Tab"),I);
        UI.Round(At,Y+25,W,44,22,On?Ink:Soft,On?1.:.6+.4*Over);UI.Icon(Pictures[I],At+26,Y+47,27+Over*2);UI.Txt(Labels[I],At+45,Y+47.5,17,On?White:Ink,0,0,1,true);At+=W+8;
    }
    const double A=X+26,U=Y+98;
    if(P.Tab==1){Honours(UI,A,U,G);return;}if(P.Tab==2){Lately(UI,A,U,G);return;}
    Way(UI,A,U,660,Body,G);FArrive In(UI,1,UI.PageSince);ToDo(UI,A+676,U,Inner-676,Body,G);
}
}
namespace Harbor
{
FString FGoal::Count()const{return Percent?N(FMath::Min(Value,Target))+TEXT("%"):Rank?TEXT("第 ")+N(Value):Stars?FString::Printf(TEXT("%.1f / %.1f"),Value*.1,Target*.1):Ratio(FMath::Min(Value,Target),Target);}
TArray<FGoal> GoalsNow(const FSim& G){return Goals(G);}
bool TaskPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Journal)return false;
    TaskScreen(UI);return true;
}
}
