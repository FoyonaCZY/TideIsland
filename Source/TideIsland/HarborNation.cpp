#include "HarborNation.h"
#include "HarborTerms.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandAlarms.h"
#include "IslandAviation.h"
#include "IslandCaptain.h"
#include "IslandCompany.h"
#include "IslandFlag.h"
#include "IslandNation.h"
#include "IslandServices.h"
#include "IslandStaff.h"

namespace Harbor
{
namespace
{
using namespace Tide;
const int ServiceIcons[CountServices]={Bolt,Drop,Bin,Truck,Wifi,Cottage,HospitalIcon,SchoolCap,PoliceIcon,Plane};
const uint32 ServiceTints[CountServices]={0xffc53d,0x3d9be9,0x5cab7d,0x7d8b96,0x7a6cd0,0xe07b4f,0xe2453d,0x2f80ed,0x24539c,0x12b5a6};
void ServicesTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& Q=G.S.Services;
    for(int I=0;I<CountServices;++I)
    {
        const double A=X+24+(I/5)*588,U=Y+163+(I%5)*104,W=580;const int Have=Q.Supply.IsValidIndex(I)?Q.Supply[I]:0,Need=Q.Demand.IsValidIndex(I)?Q.Demand[I]:0,Level=LevelOf(G,I);const bool Short=Have<Need;
        UI.Card(A,U,W,96,18);if(!I)Explain(UI,TEXT("ServiceGrid"),A,U,W,96);UI.Dot(A+46,U+48,30,ServiceTints[I],.16);UI.Icon(ServiceIcons[I],A+46,U+48,42);
        UI.Txt(ServiceNames[I],A+88,U+29,19,Ink,0,0,1,true);Pips(UI,A+88+UI.Len(ServiceNames[I],19,0,true)+14,U+25,Level);
        const double Most=FMath::Max3(1,Have,Need)*1.04,Bar=W-116;UI.Round(A+88,U+54,Bar,14,6,Soft);UI.Round(A+88,U+54,FMath::Max(8.,Bar*Have/Most*UI.Fade),14,6,Short?Coral:Sea);
        const double Mark=A+88+Bar*Need/Most;UI.Round(Mark-1.5,U+49,3,24,1.5,Ink);
        UI.Txt(N(Have)+TEXT(" / ")+N(Need),A+88,U+81,14.5,Short?Brick:Muted,0,0,1,Short);UI.Hit(A+80,U+44,Bar+16,46,NAME_None,0,0,TEXT("供应 / 需求"));
    }
}
void PeopleTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;
    int Adults=0,Work=0,Kids=0,Old=0,Sick=0,Poor=0,Rich=0,Learned[3]={},Rooms=0;TMap<FString,int> Why;
    for(const auto& L:S.Lands)if(L.Owned)
    {
        Rooms+=L.Housing();
        for(const auto& R:L.People){Kids+=R.Age<18;Old+=R.Age>=65;Sick+=R.Sick>0;if(R.Adult()){++Adults;Work+=R.Work>0;Poor+=R.Balance<60;Rich+=R.Balance>600;}if(R.Age>=14)++Learned[FMath::Clamp(R.Learning,0,2)];}
    }
    static int Key=-1;static TArray<TPair<FString,double>> Reasons;
    if(Key!=G.Revision+S.Day*100000)
    {
        Key=G.Revision+S.Day*100000;Reasons.Reset();
        for(const auto& L:S.Lands)if(L.Owned)for(const auto& R:L.People){TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);for(const auto& Part:Parts)Why.FindOrAdd(Part.Label.StartsWith(TEXT("连续"))?FString(TEXT("缺少轮休")):Part.Label)+=Part.Value;}
        for(const auto& One:Why)Reasons.Add({One.Key,double(One.Value)/FMath::Max(1,S.Population())});
        Reasons.Sort([](const auto& A,const auto& B){return FMath::Abs(A.Value)>FMath::Abs(B.Value);});
    }
    const int People=S.Population();
    Pocket(UI,X+24,Y+163,280,84,Friends,TEXT("人口"),N(People),Rooms<People?FString():TEXT("空床 ")+N(Rooms-People),Rooms-People);
    Pocket(UI,X+320,Y+163,280,84,Hammer,TEXT("就业"),Ratio(Work,Adults),Adults>Work?TEXT("失业 ")+N(Adults-Work):FString(),Work-Adults);
    Pocket(UI,X+616,Y+163,280,84,Heart,TEXT("患病"),N(Sick),S.Alarms.Fever?FString(TEXT("登革热")):FString(),-1);
    Pocket(UI,X+912,Y+163,280,84,Globe,TEXT("海外务工"),N(S.Nation.Overseas),FString(),0);
    // The whole country in one bar each: age, learning, money
    UI.Card(X+24,Y+261,576,420,20);
    struct FBar {const TCHAR* Name;TArray<int> Parts;TArray<const TCHAR*> Names;};
    const int Middle=FMath::Max(0,Adults-Poor-Rich);
    const TArray<FBar> Bars={{TEXT("年龄"),{Kids,People-Kids-Old,Old},{TEXT("少年"),TEXT("成年"),TEXT("老年")}},{TEXT("学历"),{Learned[0],Learned[1],Learned[2]},{TEXT("初等"),TEXT("中学"),TEXT("大学")}},{TEXT("收入"),{Poor,Middle,Rich},{TEXT("低"),TEXT("中"),TEXT("高")}}};
    static const uint32 Shades[3]={0x9be3d8,0x14b8a6,0x0b5f58};
    for(int I=0;I<Bars.Num();++I)
    {
        const double U=Y+290+I*132;UI.Txt(Bars[I].Name,X+48,U,18,Ink,0,0,1,true);int Sum=0;for(int V:Bars[I].Parts)Sum+=V;double At=X+48;
        for(int K=0;K<3;++K){const double Wide=528.*Bars[I].Parts[K]/FMath::Max(1,Sum);if(Wide>3)UI.Round(At,U+18,Wide-2,30,7,Shades[K]);At+=Wide;}
        for(int K=0;K<3;++K){const double Q=X+48+K*176;UI.Dot(Q+6,U+72,6,Shades[K]);UI.Txt(Bars[I].Names[K],Q+18,U+72,15.5,Muted);UI.Txt(N(Bars[I].Parts[K]),Q+160,U+72,17,Ink,2,0,1,true);}
    }
    UI.Card(X+616,Y+261,576,420,20);const int Mood=S.Lands[0].Happy();UI.Icon(MoodIcon(Mood),X+660,Y+304,50);UI.Txt(TEXT("心情"),X+694,Y+304,19,Ink,0,0,1,true);UI.Txt(N(Mood),X+1168,Y+304,32,Ink,2,0,1,true);
    for(int I=0;I<FMath::Min(8,Reasons.Num());++I)
    {
        const double U=Y+346+I*34,V=Reasons[I].Value,Mid=X+930;UI.Txt(Reasons[I].Key,X+640,U+12,16,Ink,0,140);const double Long=FMath::Clamp(FMath::Abs(V)*13.,3.,150.)*UI.Fade;
        UI.Round(V>0?Mid:Mid-Long,U+5,Long,14,5,V>0?Sea:Coral);UI.Rect(Mid-.6,U,1.2,24,Ghost);UI.Txt(FString::Printf(TEXT("%+.1f"),V),X+1168,U+12,15.5,GoodBad(V),2,0,1,true);
    }
    UI.PageButton(X+1042,Y+630,130,38,TEXT("名册"),EPage::Citizens,Book,OnLight);
}
void RankTab(AHarborHUD& UI,double X,double Y)
{
    const auto& G=UI.Captain->Game;const auto& S=G.S;const auto& C=S.Company;const auto Order=Chart(G);const int Own=OwnScore(G);
    UI.Card(X+24,Y+163,560,518,20);TArray<int> Rows;
    if(C.Rank<=10)for(int I=0;I<10;++I)Rows.Add(I);else {for(int I=0;I<4;++I)Rows.Add(I);Rows.Add(-1);for(int I=FMath::Min(C.Rank-3,35);I<FMath::Min(C.Rank+2,40);++I)if(Order.IsValidIndex(I))Rows.Add(I);}
    double Top=1;for(int Score:C.Rivals)Top=FMath::Max(Top,double(Score));
    for(int Row=0;Row<Rows.Num();++Row)
    {
        const double U=Y+178+Row*49;if(Rows[Row]<0){for(int I=0;I<3;++I)UI.Dot(X+290+I*14,U+22,3,Ghost);continue;}
        const int Who=Order[Rows[Row]],Rank=Rows[Row]+1;const bool Us=Who<0;const int Score=Us?Own:C.Rivals[Who];
        if(Us)UI.Round(X+36,U,536,44,13,Leaf);if(Rank<=3)UI.Icon(Rank==1?Crown:Medal,X+66,U+22,34,Rank==3?.85:1.);else UI.Txt(N(Rank),X+66,U+22,20,Us?Pine:Muted,1,40,1,true);
        if(Us)DrawFlag(UI,X+98,U+11,33,22,S.Nation,0);UI.Txt(Us?S.Nation.Name:FString(RivalName(Who)),X+(Us?140:100),U+22,17.5,Us?Pine:Ink,0,170,1,Us||Rank<=3);
        UI.Round(X+306,U+17,FMath::Max(6.,176.*Score/Top*UI.Fade),10,4,Us?Sea:0xc4d0d7);UI.Txt(FString::Printf(TEXT("%.1f"),Score*.1),X+560,U+22,15.5,Muted,2,70,1,Us);
        if(Us&&C.Rank!=C.LastRank){const bool Up=C.Rank<C.LastRank;UI.Txt((Up?TEXT("↑"):TEXT("↓"))+N(FMath::Abs(C.LastRank-C.Rank)),X+500,U+22,15,Up?Pine:Red,1,0,1,true);}
    }
    const double R=X+600;UI.Round(R,Y+163,592,130,20,Dark);UI.Txt(TEXT("排名"),R+28,Y+192,16,0xa9bcc7,0,0,1,true);UI.Txt(N(C.Rank),R+26,Y+240,58,White,0,0,1,true);
    {const TCHAR* Names_[]={TEXT("上周"),TEXT("最高"),TEXT("繁荣")};const FString Values[]={N(C.LastRank),N(C.BestRank),FString::Printf(TEXT("%.1f"),S.Nation.Thrive*.1)};for(int I=0;I<3;++I){const double Q=R+220+I*124;UI.Txt(Names_[I],Q,Y+206,15.5,0xa9bcc7);UI.Txt(Values[I],Q,Y+246,32,I==2?Wheat:White,0,0,1,true);}}
    UI.Card(R,Y+307,592,374,20);static const int MarkIcons[CountMarks]={Coin,HospitalIcon,SchoolCap,PoliceIcon,CoralIcon,Happy};static const int Share[CountMarks]={32,15,15,12,13,13};
    for(int I=0;I<CountMarks;++I)
    {
        const double U=Y+322+I*58;const int V=S.Nation.Marks.IsValidIndex(I)?S.Nation.Marks[I]:0;UI.Icon(MarkIcons[I],R+44,U+29,36);UI.Txt(MarkNames[I],R+74,U+29,18,Ink,0,0,1,true);UI.Txt(N(Share[I])+TEXT("%"),R+122,U+29,14,Ghost);
        UI.Round(R+176,U+22,320,14,6,Soft);UI.Round(R+176,U+22,FMath::Max(7.,3.2*V*UI.Fade),14,6,V<40?Coral:Sea);UI.Txt(N(V),R+568,U+29,20,Ink,2,0,1,true);
    }
}
}
bool NationPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Nation)return false;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("国情"),Friends);const auto& S=UI.Captain->Game.S;DrawFlag(UI,X+186,Y+30,48,32,S.Nation,UI.Captain->Subtle?0:.6);UI.Txt(S.Nation.Name,X+246,Y+47,18,Muted,0,240,1,true);
    UI.Tabs(X+24,Y+106,1168,{TEXT("基建"),TEXT("国民"),TEXT("排名")});
    switch(UI.Captain->Tab){case 1:PeopleTab(UI,X,Y);break;case 2:RankTab(UI,X,Y);break;default:ServicesTab(UI,X,Y);break;}
    return true;
}
bool NationCommand(AIslandCaptain& P,FName Command,int A,int B){(void)A;(void)B;if(Command==TEXT("Spray"))return Tide::Spray(P.Game),true;return false;}
}
