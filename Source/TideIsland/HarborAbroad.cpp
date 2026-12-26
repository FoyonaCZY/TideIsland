#include "HarborAbroad.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"

namespace Harbor
{
using namespace Tide;
bool AbroadPages(AHarborHUD& UI,EPage Page)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Abroad;double X,Y;
    if(Page==EPage::Envoy)
    {
        if(Q.Council)
        {
            UI.Frame(X,Y,980,560,TEXT("国际大会"),Globe2);static const int Pictures[3]={Wave,Handshake,Sleepy};
            for(int I=0;I<3;++I){const double A=X+28+I*312;const double H=UI.Hover(A,Y+126,300,390,TEXT("Council"),I);UI.Card(A,Y+126,300,390,22,H);UI.Dot(A+150,Y+236-H*2,70,I==0?Sky:I==1?Butter:Soft);UI.Icon(Pictures[I],A+150,Y+236-H*2,96);UI.Txt(CouncilWords[I],A+150,Y+346,23,Ink,1,0,1,true);UI.Lines(I==2&&Q.Vote>=0?FString(TEXT("违背承诺，东澜关系 −24")):FString(CouncilGains[I]),A+150,Y+384,16.5,250,Muted,1.4,2,1);}
            return true;
        }
        if(!Q.Visit){UI.Frame(X,Y,700,360,TEXT("外交"),EmbassyIcon);UI.Txt(TEXT("今日无外宾"),X+350,Y+220,20,Muted,1);return true;}
        const auto& M=Matters[Q.VisitKind];const int Who=M.Country;const auto Why=MatterIssue(G,Q.VisitKind);
        UI.Frame(X,Y,860,560,FString(CountryNames[Who])+TEXT("大使"),EmbassyIcon);DrawFlag(UI,X+752,Y+30,0,0,ForeignFlag(Who),0);
        UI.Dot(X+150,Y+232,96,Ice);UI.Face(EnvoyFaces[Who],X+150,Y+226,190);DrawFlag(UI,X+96,Y+338,108,72,ForeignFlag(Who),P.Subtle?0:.5);
        UI.Round(X+290,Y+126,536,110,22,Fresh);UI.Lines(M.Speech,X+318,Y+165,20,482,Ink,1.45,3);
        const FString Rows[2]={M.Give,M.Want};static const TCHAR* Labels_[2]={TEXT("我方获益"),TEXT("对方条件")};
        for(int I=0;I<2;++I){const double U=Y+256+I*76;UI.Round(X+290,U,536,66,18,I?Blush:Leaf);UI.Txt(Labels_[I],X+314,U+33,15.5,I?Brick:Pine,0,0,1,true);UI.Txt(Rows[I],X+400,U+33,20,Ink,0,400,1,true);}
        if(M.Days)UI.Txt(N(M.Days)+TEXT(" 天"),X+826,Y+424,15,Muted,2);
        UI.Button(X+290,Y+452,260,62,TEXT("同意"),TEXT("AnswerEnvoy"),1,0,Primary,Handshake,Why.IsEmpty(),Why);UI.Button(X+566,Y+452,260,62,TEXT("回绝"),TEXT("AnswerEnvoy"),0,0,Neutral);if(!Why.IsEmpty())UI.Txt(Why,X+420,Y+530,15,Brick,1,0,1,true);
        return true;
    }
    if(Page!=EPage::Abroad)return false;
    UI.Frame(X,Y,1216,708,TEXT("外交"),EmbassyIcon);UI.Txt(TEXT("信誉 ")+N(Q.Trust),X+190,Y+47,18,Q.Trust<40?Brick:Muted,0,0,1,true);
    static const TCHAR* Kinds[CountCountries]={TEXT("旅游强国"),TEXT("制造大国"),TEXT("北方富国"),TEXT("油粮大国"),TEXT("邻近岛国")};
    for(int I=0;I<CountCountries;++I)
    {
        const double A=X+24+I*236,U=Y+112;const int Bond=BondWith(G,I);UI.Card(A,U,224,310,20);DrawFlag(UI,A+31,U+24,162,108,ForeignFlag(I),P.Subtle?0:.45);UI.Txt(CountryNames[I],A+112,U+162,22,Ink,1,0,1,true);UI.Txt(Kinds[I],A+112,U+190,15,Muted,1);
        const double Mid=A+112;UI.Round(A+24,U+218,176,14,6,Soft);const double Long=FMath::Max(5.,88.*FMath::Abs(Bond)*.01);UI.Round(Bond>=0?Mid:Mid-Long,U+218,Long,14,5,Bond>=0?Sea:Coral);UI.Rect(Mid-.7,U+212,1.4,26,Ghost);UI.Txt(Sign(Bond),Mid,U+262,24,GoodBad(Bond),1,0,1,true);
        UI.Dot(A+190,U+278,20,Ice);UI.Face(EnvoyFaces[I],A+190,U+276,40);
    }
    UI.Card(X+24,Y+436,756,245,20);UI.Txt(TEXT("条约"),X+48,Y+464,18,Ink,0,0,1,true);int Row=0;
    for(const auto& Pact:Q.Pacts)if(Row<4){const auto& M=Matters[Pact.Matter];const double U=Y+484+Row++*46;DrawFlag(UI,X+48,U+9,39,26,ForeignFlag(M.Country),0);UI.Txt(M.Name,X+102,U+22,17,Ink,0,0,1,true);UI.Txt(M.Give,X+220,U+22,15.5,Pine,0,200);UI.Txt(M.Want,X+430,U+22,15.5,Muted,0,230);UI.Txt(N(FMath::Max(0,Pact.Until-G.S.Day))+TEXT(" 天"),X+756,U+22,15.5,Muted,2,0,1,true);}
    if(!Row)UI.Txt(TEXT("暂无生效条约"),X+402,Y+572,18,Ghost,1);
    UI.Card(X+796,Y+436,396,245,20);UI.Icon(Globe2,X+846,Y+486,58);UI.Txt(TEXT("国际大会"),X+886,Y+474,19,Ink,0,0,1,true);const int Wait=Q.NextCouncil-G.S.Day;UI.Txt(Q.Council?FString(TEXT("召开中")):N(FMath::Max(0,Wait))+TEXT(" 天后"),X+886,Y+500,16,Muted);
    if(Q.Vote>=0)UI.Txt(FString(TEXT("已承诺投票："))+CountryNames[Q.Vote],X+820,Y+556,16,Umber,0,0,1,true);
    const bool Guest=Q.Visit||Q.Council;UI.PageButton(X+820,Y+606,348,52,Q.Council?TEXT("出席大会"):Q.Visit?TEXT("接见大使"):TEXT("暂无外宾"),EPage::Envoy,-1,Guest?Primary:OnLight);return true;
}
bool AbroadCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    (void)B;auto& G=P.Game;
    if(Command==TEXT("AnswerEnvoy")){if(AnswerEnvoy(G,A!=0))P.Show(EPage::Play);return true;}
    if(Command==TEXT("Council")){if(SpeakAtCouncil(G,A))P.Show(EPage::Play);return true;}
    return false;
}
}
