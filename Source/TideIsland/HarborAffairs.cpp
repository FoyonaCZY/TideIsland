#include "HarborAffairs.h"
#include "HarborState.h"
#include "IslandAffairs.h"
#include "IslandCaptain.h"

namespace Harbor
{
namespace
{
// Pictures with a number each, in as many rows as it takes. Returns the height.
double GainChips(AHarborHUD& UI,double X,double Y,double W,const TArray<Tide::FAffairGain>& Gains,bool Middle)
{
    TArray<TArray<TPair<const Tide::FAffairGain*,double>>> Rows;double Room=0;
    for(const auto& One:Gains){const double Wide=UI.Len(Tide::GainText(One),15.5,0,true)+46;if(Rows.IsEmpty()||Room+Wide>W){Rows.AddDefaulted();Room=0;}Rows.Last().Add({&One,Wide});Room+=Wide+7;}
    for(int R=0;R<Rows.Num();++R)
    {
        double Sum=-7;for(const auto& One:Rows[R])Sum+=One.Value+7;double A=Middle?X+(W-Sum)*.5:X;
        for(const auto& One:Rows[R]){const bool Good=Tide::GainGood(*One.Key);const double U=Y+R*39;UI.Round(A,U,One.Value,32,16,Good?Leaf:Blush);UI.Icon(Tide::GainIcon(*One.Key),A+19,U+16,25);UI.Txt(Tide::GainText(*One.Key),A+35,U+16.5,15.5,Good?Pine:Brick,0,0,1,true);A+=One.Value+7;}
    }
    return Rows.Num()*39.;
}
}
bool AffairPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Event)return false;
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Affairs;const auto* Now=Tide::AffairNow(G);double X,Y;
    if(!Now){P.Show(EPage::Play);return true;}
    const bool Done=Q.Answered>=0;const int Many=Now->Answers.Num();const double Wide=FMath::Max(860.,Many*300.+56);UI.Frame(X,Y,Wide,Done?452:620,Now->Title,Now->Picture,FString(),true);
    UI.Dot(X+136,Y+206,86,Ice);UI.Face(Now->Face,X+136,Y+201,170);UI.Txt(Now->Who,X+136,Y+312,17,Ink,1,210,1,true);
    if(Done)
    {
        const auto& A=Now->Answers[Q.Answered];const TCHAR* How=Q.Lucky?A.Well:A.Badly;UI.Round(X+252,Y+126,Wide-284,150,24,Fresh);UI.Lines(How?How:TEXT("已批示执行。"),X+284,Y+170,22,Wide-350,Ink,1.45,3);
        GainChips(UI,X+252,Y+296,Wide-284,Q.Lucky?A.Gains:A.Otherwise,false);UI.Icon(Q.Lucky?Harbor::Like:Harbor::Dislike,X+Wide-84,Y+138,58);UI.Button(X+Wide-300,Y+360,268,62,TEXT("继续"),TEXT("Back"),0,0,Primary);return true;
    }
    UI.Round(X+252,Y+122,Wide-284,176,24,Fresh);UI.Lines(Now->Speech,X+280,Y+158,19.5,Wide-340,Ink,1.45,5);
    const double Cw=(Wide-56-(Many-1)*14)/Many,U=Y+344,H=246;
    for(int I=0;I<Many;++I)
    {
        const auto& A=Now->Answers[I];const auto Why=Tide::AffairIssue(G,I);const bool Able=Why.IsEmpty();const double L=X+28+I*(Cw+14),Over=Able?UI.Hover(L,U,Cw,H,TEXT("Decide"),I):double(UI.Hit(L,U,Cw,H,NAME_None,0,0,Why))*0.;
        UI.Card(L,U,Cw,H,22,Over);const double V=U-Over*2.5;UI.Txt(A.Text,L+Cw*.5,V+34,21,Able?Ink:Ghost,1,Cw-20,1,true);UI.Rect(L+22,V+60,Cw-44,1,Rule);
        double R=V+74;if(A.Odds<100){UI.Txt(N(A.Odds)+TEXT("%"),L+Cw*.5,R+9,14.5,Muted,1,0,1,true);R+=22;}
        if(A.Gains.Num())R+=GainChips(UI,L+12,R,Cw-24,A.Gains,true);else {UI.Txt(TEXT("–"),L+Cw*.5,R+16,20,Ghost,1);R+=39;}
        if(A.Odds<100){UI.Txt(N(100-A.Odds)+TEXT("%"),L+Cw*.5,R+9,14.5,Muted,1,0,1,true);R+=22;if(A.Otherwise.Num())GainChips(UI,L+12,R,Cw-24,A.Otherwise,true);else UI.Txt(TEXT("–"),L+Cw*.5,R+16,20,Ghost,1);}
        if(!Able)UI.Chip(L+Cw*.5-52,V+H-40,104,Why,Blush,Brick,28);
    }
    return true;
}
bool AffairCommand(AIslandCaptain& P,FName Command,int A,int B)
{
    (void)B;if(Command!=TEXT("Decide"))return false;
    if(Tide::Decide(P.Game,A))P.Sfx(P.Game.S.Affairs.Lucky?SfxCoin:SfxFlop);return true;
}
}
