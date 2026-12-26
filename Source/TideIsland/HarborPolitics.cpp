#include "HarborPolitics.h"
#include "HarborTerms.h"
#include "HarborState.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"
#include "IslandPolitics.h"
#include "IslandTreasury.h"

namespace Harbor
{
FString DemandText(const FTIDemand& D)
{
    using namespace Tide;
    switch(D.Kind)
    {
    case DemandBuild:return FString(Plans[D.Target].Label)+TEXT(" ×")+N(D.Many);
    case DemandTax:return FString(TaxNames[D.Target])+TEXT("降至 ")+N(D.Many)+(D.Target==TaxVisitor?TEXT(""):TEXT("%"));
    case DemandLaw:return FString(TEXT("法令：")) +Laws[D.Target].Name;
    default:break;
    }
    static const TCHAR* Labels_[CountMeasures]={TEXT("鱼群恢复至 "),TEXT("珊瑚恢复至 "),TEXT("失业率降至 "),TEXT("受教育率达 ")};return FString(Labels_[FMath::Clamp(D.Target,0,CountMeasures-1)])+N(D.Many)+TEXT("%");
}
FFix DemandFix(const FTIDemand& D)
{
    using namespace Tide;
    switch(D.Kind){case DemandBuild:return {};case DemandTax:return {TEXT("税率"),TEXT("Page"),int(EPage::Treasury),0};case DemandLaw:return {TEXT("法令"),TEXT("Page"),int(EPage::Politics),1};default:break;}
    switch(D.Target){case MeasureFish:case MeasureReef:return {TEXT("过境"),TEXT("Page"),int(EPage::Transit),0};default:return {TEXT("国民"),TEXT("Page"),int(EPage::Nation),1};}
}
namespace
{
using namespace Tide;
void DemandRow(AHarborHUD& UI,double A,double U,double W,const FTIDemand& D)
{
    const auto& G=UI.Captain->Game;const int Left=D.Due-G.S.Day;const auto Fix=DemandFix(D);
    UI.Card(A,U,W,92,18);UI.Dot(A+46,U+46,32,MoodPaper(FaithOf(G,D.Faction)));UI.Face(FactionFaces[D.Faction],A+46,U+43,64);
    UI.Lines(Pleas[D.Line].Line,A+90,U+(UI.Len(Pleas[D.Line].Line,15,0)>W-236?22:28),15,W-236,Muted,1.3,2);UI.Txt(DemandText(D),A+90,U+69,18,Ink,0,W-330,1,true);
    UI.Txt(TEXT("剩余 ")+N(Left)+TEXT(" 天"),A+W-140,U+69,15,Left<3?Brick:Muted,2,0,1,true);if(!Fix.Id.IsNone())UI.Button(A+W-124,U+27,106,40,Fix.Label,Fix.Id,Fix.A,Fix.B,Primary);if(D.Promised)UI.Icon(Megaphone,A+76,U+74,24);
}
void PeopleTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& Q=G.S.Politics;
    UI.Card(X+24,Y+163,356,196,20);UI.Txt(TEXT("支持率"),X+48,Y+190,16,Muted,0,0,1,true);UI.Txt(N(Q.Support)+TEXT("%"),X+48,Y+226,42,Q.Support<50?Red:Ink,0,0,1,true);
    const int Vote=Q.NextVote-G.S.Day;UI.Txt(TEXT("大选"),X+356,Y+190,15,Muted,2);UI.Txt(Vote>0?N(Vote)+TEXT(" 天后"):FString(TEXT("今天")),X+356,Y+216,19,Vote<=5?Brick:Ink,2,0,1,true);
    if(Campaigning(G))UI.PageButton(X+256,Y+232,104,34,TEXT("竞选"),EPage::Election,-1,Special);Trail(UI,X+48,Y+274,308,62,Q.Log,Q.Support<50?Coral:Sea,1,TEXT("%"));
    // Six groups. Press one for what moves it.
    const int Open=FMath::Clamp(UI.Captain->Pick,0,CountFactions-1);
    for(int I=0;I<CountFactions;++I)
    {
        const double A=X+396+(I%3)*266,U=Y+163+(I/3)*100;const int Faith=FaithOf(G,I);const double H=UI.Hover(A,U,258,92,TEXT("PickFaction"),I);UI.Card(A,U,258,92,18,H,I==Open);UI.Dot(A+48,U+46-H*2.5,34,MoodPaper(Faith));UI.Face(FactionFaces[I],A+48,U+43-H*2.5,68);
        UI.Txt(FactionNames[I],A+94,U+30-H*2.5,18,Ink,0,0,1,true);UI.Txt(N(FactionSize(G,I))+TEXT(" 人"),A+240,U+30-H*2.5,14.5,Muted,2);UI.Meter(A+94,U+56-H*2.5,110,11,Faith*.01,Faith<40?Coral:Sea,Soft);UI.Txt(N(Faith),A+240,U+62-H*2.5,20,Faith<40?Brick:Ink,2,0,1,true);
    }
    Explain(UI,TEXT("FactionRow"),X+396,Y+163,790,192);Explain(UI,TEXT("DemandRow"),X+396,Y+373,796,Q.Demands.Num()?92:308);
    UI.Card(X+24,Y+373,356,308,20);UI.Txt(FactionNames[Open],X+48,Y+400,18,Ink,0,0,1,true);
    static int Key=-1;static TArray<FFaithPart> Parts;static int Goal=0;if(Key!=G.Revision*8+Open){Key=G.Revision*8+Open;Parts.Reset();Goal=FaithGoal(G,Open,&Parts);Parts.Sort([](const auto& A,const auto& B){return FMath::Abs(A.Value)>FMath::Abs(B.Value);});}
    UI.Txt(N(FaithOf(G,Open))+TEXT(" → ")+N(Goal),X+356,Y+400,18,GoodBad(Goal-FaithOf(G,Open)),2,0,1,true);
    for(int I=0;I<FMath::Min(7,Parts.Num());++I){const double U=Y+424+I*35;const double V=Parts[I].Value;UI.Txt(Parts[I].Label,X+48,U+15,16,Ink,0,160);const double Long=FMath::Clamp(FMath::Abs(V)*3.6,3.,76.);UI.Round(V>0?X+268:X+264-Long,U+9,Long,12,4,V>0?Sea:Coral);UI.Txt(Sign(Parts[I].Value),X+362,U+15,16,GoodBad(V),2,0,1,true);}
    int Row=0;for(const auto& D:Q.Demands)if(Row<3)DemandRow(UI,X+396,Y+373+Row++*102,796,D);
    if(!Row){UI.Card(X+396,Y+373,796,308,20);UI.Icon(Happy,X+794,Y+500,76);UI.Txt(TEXT("暂无派系诉求"),X+794,Y+560,18,Muted,1);}
}
void LawTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const int Room=LawRoom(G),On0=FMath::CountBits(uint32(G.S.Politics.Laws));
    for(int I=0;I<CountLaws;++I)
    {
        const double A=X+24+(I%3)*394,U=Y+163+(I/3)*87;const bool On=LawOn(G,I);const auto Why=LawIssue(G,I);const bool Able=Why.IsEmpty();
        UI.Card(A,U,380,80,16,0,On);if(!I)Explain(UI,TEXT("LawCard"),A,U,380,80);UI.Txt(Laws[I].Name,A+18,U+24,17.5,On||Able?Ink:Muted,0,0,1,true);
        if(const int Cost=LawCost(G,I))UI.Txt(Tens(-Cost),A+26+UI.Len(Laws[I].Name,17.5,0,true),U+25,14,Brick,0,0,1,true);
        UI.Txt(Laws[I].Info,A+18,U+51,14,Muted,0,250);
        // Who likes it, who does not
        int Seen=0;for(int F=0;F<CountFactions;++F)if(FMath::Abs(Laws[I].Likes[F])>=5&&Seen<3){const double Px=A+300-Seen++*30;UI.Dot(Px-14,U+25,13,Laws[I].Likes[F]>0?Leaf:Blush);UI.Face(FactionFaces[F],Px-14,U+24,26);UI.Hit(Px-28,U+10,28,30,NAME_None,0,0,FString(FactionNames[F])+TEXT(" ")+Sign(Laws[I].Likes[F]));}
        if(Able)UI.Switch(A+314,U+26,On,TEXT("Law"),I,On?0:1);else UI.Txt(Why,A+366,U+(Seen?56:42),13.5,Ghost,2,130,1,true);
    }
    (void)Room;(void)On0;
}
}
bool PoliticsPages(AHarborHUD& UI,EPage Page)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Politics;double X,Y;
    if(Page==EPage::Politics)
    {
        UI.Frame(X,Y,1216,708,TEXT("政治"),Vote);const FString Laws0=TEXT("法令  ")+Ratio(FMath::CountBits(uint32(Q.Laws)),LawRoom(G));UI.Tabs(X+24,Y+106,1168,{TEXT("派系"),Laws0});
        if(P.Tab==1)LawTab(UI,X,Y);else PeopleTab(UI,X,Y);return true;
    }
    if(Page!=EPage::Election)return false;
    if(!Campaigning(G)&&Q.VoteDay)
    {
        // The count
        const bool Won=!Q.Lost;UI.Frame(X,Y,820,520,TEXT("大选"),Harbor::Vote,FString(),false);const double T=FMath::Clamp((P.T-UI.PageSince-.3)/2.4,0.,1.),Now=P.Subtle?Q.Vote:Q.Vote*Ease(T);const bool Done=T>=1||P.Subtle;
        UI.Round(X+80,Y+250,660,46,16,Blush);UI.Round(X+80,Y+250,FMath::Max(20.,660*Now*.01),46,16,Sea);UI.Rect(X+409,Y+236,3,74,Ink);UI.Txt(N(FMath::RoundToInt32(Now))+TEXT("%"),X+410,Y+180,72,Done?(Won?Pine:Brick):Ink,1,0,1,true);
        if(Done){UI.Txt(Won?TEXT("连任"):TEXT("落选"),X+410,Y+350,30,Ink,1,0,1,true);if(Won)UI.PageButton(X+270,Y+420,280,58,TEXT("继续"),EPage::Closing,-1,Primary);else {UI.Button(X+130,Y+420,270,58,TEXT("回到选前"),TEXT("BackToCampaign"),0,0,Primary);UI.PageButton(X+420,Y+420,270,58,TEXT("返回标题"),EPage::Title,-1,Neutral);}}
        return true;
    }
    UI.Frame(X,Y,1100,640,TEXT("竞选"),Megaphone);const int Left=Q.NextVote-G.S.Day,Chosen=FMath::CountBits(uint32(Q.Chosen));
    UI.Txt(TEXT("支持率 ")+N(Q.Support)+TEXT("%"),X+190,Y+47,18,Q.Support<50?Brick:Muted,0,0,1,true);UI.Txt(TEXT("承诺"),X+32,Y+128,17,Ink,0,0,1,true);UI.Txt(Ratio(Chosen,MostPromises)+TEXT("    ")+(Left>0?N(Left)+TEXT(" 天后投票"):FString(TEXT("今晚投票"))),X+1068,Y+128,17,Muted,2,0,1,true);
    for(int I=0;I<Q.Offers.Num();++I)
    {
        const auto& D=Q.Offers[I];const double A=X+24+(I%2)*530,U=Y+156+(I/2)*148;const bool On=(Q.Chosen&1<<I)!=0;const double H=UI.Hover(A,U,522,136,TEXT("PromiseIt"),I,On?0:1);UI.Card(A,U,522,136,20,H,On);
        UI.Dot(A+66,U+66-H*2,46,MoodPaper(FaithOf(G,D.Faction)));UI.Face(FactionFaces[D.Faction],A+66,U+62-H*2,92);UI.Txt(FactionNames[D.Faction],A+128,U+30-H*2,16,Muted,0,0,1,true);UI.Txt(DemandText(D),A+128,U+58-H*2,21,Ink,0,330,1,true);UI.Lines(Pleas[D.Line].Line,A+128,U+88-H*2,15,340,Muted,1.35,2);
        UI.Dot(A+488,U+34-H*2,15,On?Sea:Soft);if(On)CheckMark(UI,A+488,U+34-H*2,6,3,White);
    }
    return true;
}
bool PoliticsCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    auto& G=P.Game;
    if(Command==TEXT("PickFaction")){P.Pick=A;return true;}
    if(Command==TEXT("Law"))return SetLaw(G,A,B!=0),true;
    if(Command==TEXT("PromiseIt"))return Promise(G,A,B!=0),true;
    if(Command==TEXT("BackToCampaign")){P.ReloadCampaign();return true;}
    return false;
}
}
