#include "HarborNews.h"
#include "HarborPhoto.h"
#include "HarborState.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandFlag.h"
#include "IslandPress.h"

namespace
{
using namespace Harbor;
constexpr uint32 Print0=0x23201a,Pale0=0x6d675a,Hair0=0xcfc8b6;
// A thin line through the last four weeks, the way a paper prints it.
void Trace(AHarborHUD& UI,const TArray<int32>& Log,int Skip,double X,double Y,double W,double H)
{
    const int Count=FMath::Min(28,Log.Num()-Skip);if(Count<2)return;int Low=MAX_int32,High=MIN_int32;for(int I=0;I<Count;++I){Low=FMath::Min(Low,Log[Skip+I]);High=FMath::Max(High,Log[Skip+I]);}
    const double Span=FMath::Max(1.,double(High-Low)),Flat=High==Low?.5:0.;auto At=[&](int I){return FVector2D(X+W*(1.-double(I)/(Count-1)),Y+H*(1.-(Log[Skip+I]-Low)/Span-Flat));};
    UI.Rect(X,Y+H+4,W,1,Hair0);for(int I=1;I<Count;++I){const auto A=At(I),B=At(I-1);UI.Stroke(A.X,A.Y,B.X,B.Y,2,Print0,.8);}const auto End=At(0);UI.Dot(End.X,End.Y,3.6,Coral);
}
// The lower half of page one: weather, opinion, money, and a picture somebody sent in.
void Columns(AHarborHUD& UI,double X,double Y,double W,double H,int Day)
{
    using namespace Tide;
    const auto& G=UI.Captain->Game;const auto& S=G.S;const int Skip=FMath::Max(0,S.Day-Day);constexpr int Many=4;const double Cw=W/Many;UI.Rect(X,Y-12,W,1,Hair0);
    for(int I=1;I<Many;++I)UI.Rect(X+Cw*I,Y+2,1,H-4,0xdad3c2);
    auto Head=[&](int I,const TCHAR* Title){UI.Txt(Title,X+Cw*I+(I?18:4),Y+11,15,Pale0,0,0,1,true);};
    Head(0,TEXT("明日天气"));UI.Icon(SkyIcon(Day+1,G.Forecast(Day+1)),X+44,Y+H*.5+10,FMath::Min(78.,H-34));UI.Txt(WeekdayName(Day+1),X+96,Y+H*.5+10,22,Print0,0,0,1,true);
    const auto& Faith=S.Politics.Log;const int Share=Faith.IsValidIndex(Skip)?Faith[Skip]:S.Politics.Support;
    Head(1,TEXT("支持率"));UI.Txt(N(Share)+TEXT("%"),X+Cw+18,Y+43,30,Print0,0,0,1,true);Trace(UI,Faith,Skip,X+Cw+18,Y+68,Cw-44,H-78);
    const auto& Safe=S.Treasury.ReserveLog;const int Money=Safe.IsValidIndex(Skip)?Safe[Skip]:S.Treasury.Reserves;
    Head(2,TEXT("外汇"));UI.Txt(TEXT("$")+Tens(Money),X+Cw*2+18,Y+43,30,Print0,0,Cw-36,1,true);Trace(UI,Safe,Skip,X+Cw*2+18,Y+68,Cw-44,H-78);
    const FTIPhoto* Shot=nullptr;for(const auto& Q:S.Album.Photos)if(Q.Day<=Day&&Q.Day>=Day-6){Shot=&Q;break;}
    const double A=X+Cw*3+18,Pw=Cw-22;
    if(Shot){Head(3,TEXT("读者来稿"));const double Ph=FMath::Min(H-26,Pw*9/16.),Fw=Ph*16/9.;PhotoFile(UI,Shot->File,A,Y+26,Fw,Ph);return;}
    // Nobody has sent one: the newest building
    const FTIPlace* New=nullptr;for(const auto& L:S.Lands)if(L.Owned)for(const auto& B:L.Places)if(B.Hours==0&&!OpenTile(B.Kind)&&(!New||B.Id>New->Id))New=&B;
    if(New&&!Skip){Head(3,TEXT("竣工"));UI.Drawing(New->Kind,A+Pw*.5,Y+H*.5+4,FMath::Min(Pw,H-26),1,FMath::Clamp(New->Level,1,3));UI.Txt(Plans[New->Kind].Label,A+Pw,Y+11,15,Print0,2,Pw-50,1,true);}
    else {Head(3,TEXT("汇率"));UI.Txt(FString::Printf(TEXT("%.2f"),(S.Treasury.CourseLog.IsValidIndex(Skip)?S.Treasury.CourseLog[Skip]:S.Treasury.Course)*.01),A,Y+43,30,Print0,0,0,1,true);Trace(UI,S.Treasury.CourseLog,Skip,A,Y+68,Cw-44,H-78);}
}
}
namespace Harbor
{
bool NewsPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::News)return false;
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;const auto& S=G.S;constexpr double Wide=980,Tall=700;
    // Older papers are behind the arrows. Days on which nothing was printed do not exist.
    int Days=0,Last=0;for(const auto& One:S.Press.Stories)if(One.Day!=Last){Last=One.Day;++Days;}P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,Days-1));
    int Day=S.Day,Seen=-1;Last=0;for(const auto& One:S.Press.Stories)if(One.Day!=Last){Last=One.Day;if(++Seen==P.Scroll){Day=Last;break;}}
    if(!P.Scroll)G.S.Press.Read=S.Day;const auto Sheet_=PaperOf(G,Day);
    const double X=FMath::RoundToDouble((UI.W-Wide)*.5),Y=FMath::RoundToDouble((UI.H-Tall)*.5);UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Back"),0,0});UI.Hits.Add({X,Y,Wide,Tall,NAME_None,0,0});
    // A sheet of paper, the one below it a little askew
    UI.Shade(X,Y,Wide,Tall,10,.4);UI.Round(X+7,Y+9,Wide,Tall,8,0xe6e0d2);UI.Round(X,Y,Wide,Tall,8,0xfbf8ef);
    const FString Name=S.Nation.Name+TEXT("日报");const double Long=UI.Len(Name,46,6,true);UI.Txt(Name,X+Wide*.5,Y+58,46,0x23201a,1,0,1,true,6);DrawFlag(UI,X+Wide*.5-Long*.5-82,Y+38,57,38,S.Nation,0);
    UI.Txt(TEXT("第 ")+N(Day)+TEXT(" 期"),X+44,Y+58,16,0x6d675a);UI.Icon(SkyIcon(Day,Day==S.Day?S.Weather:G.Forecast(Day)),X+Wide-148,Y+58,34);UI.Txt(WeekdayName(Day),X+Wide-124,Y+58,16,0x6d675a);
    UI.Rect(X+40,Y+100,Wide-80,3,0x23201a);UI.Rect(X+40,Y+106,Wide-80,1,0x23201a);
    {const double A=UI.Hover(X+Wide-54,Y+16,38,38,TEXT("Back"),0,0,TEXT("关闭   Esc"));Cross(UI,X+Wide-35,Y+35,7+A,2.4,A>.3?Coral:0x8c8676);}
    if(Sheet_.Num())
    {
        const auto& Lead=*Sheet_[0];UI.Round(X+40,Y+126,300,250,6,Lead.Good?0xdff0ea:0xf6dfd8);UI.Icon(Lead.Icon,X+190,Y+251,170);UI.Rect(X+40,Y+126,300,1.4,0xcfc8b6);
        UI.Lines(Lead.Text,X+366,Y+165,34,Wide-420,0x23201a,1.35,4,0,true);
    }
    if(Sheet_.Num()<2)UI.Txt(TEXT("今日无其他要闻。"),X+366,Y+350,18,0x8c8676);
    UI.Rect(X+40,Y+398,Wide-80,1,0xcfc8b6);const double Half=(Wide-110)*.5;
    for(int I=1;I<FMath::Min(9,Sheet_.Num());++I)
    {
        const auto& One=*Sheet_[I];const double A=X+40+((I-1)%2)*(Half+30),U=Y+412+((I-1)/2)*58;UI.Icon(One.Icon,A+22,U+28,38);UI.Lines(One.Text,A+52,U+(UI.Len(One.Text,17.5)>Half-60?17:28),17.5,Half-60,0x37332a,1.3,2);
        if((I-1)%2==0)UI.Rect(X+40+Half+15,U+4,1,48,0xdad3c2);
    }
    {const int Rows=FMath::Max(1,(FMath::Min(9,Sheet_.Num()))/2);const double Free=Y+424+Rows*58,Left=Y+Tall-70-Free;if(Left>=104)Columns(UI,X+40,Free,Wide-80,Left,Day);}
    UI.Rect(X+40,Y+Tall-56,Wide-80,1,0x23201a);UI.Txt(TEXT("1 美元 = ")+FString::Printf(TEXT("%.2f 贝元"),S.Treasury.Course*.01),X+44,Y+Tall-28,15.5,0x6d675a);UI.Txt(TEXT("售价：1 贝元"),X+Wide*.5,Y+Tall-28,15.5,0x6d675a,1);
    for(int Way:{-1,1})
    {
        // Yesterday to the left, today to the right
        const bool Able=Way<0?P.Scroll<Days-1:P.Scroll>0;const double A=X+Wide-(Way<0?104:60),H=UI.Hover(A-20,Y+Tall-48,40,40,Able?FName(TEXT("Scroll")):NAME_None,-Way);Arrow(UI,A,Y+Tall-28,7,2.8,Able?(H>.3?Sea:0x23201a):0xcfc8b6,Way);
    }
    return true;
}
}
