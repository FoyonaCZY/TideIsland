#include "HarborWeather.h"
#include "HarborTerms.h"
#include "HarborKit.h"
#include "IslandSea.h"
#include "HarborHUD.h"
#include "IslandClimate.h"
#include "IslandCompany.h"
#include "IslandFestival.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandStorm.h"
#include "IslandVisitors.h"
#include "GameFramework/PlayerController.h"

using namespace Harbor;

namespace
{
int WindForce(const Tide::FSim& G)
{
    const auto& X=G.S.Storm;
    if(X.Phase==Tide::StormLanding)return Tide::StormEye(G.S)?2:G.S.Minute<9*60?8:G.S.Minute<19*60?12:7;
    return G.S.Weather==Tide::Gale?8:G.S.Weather==Tide::Showers?5:G.S.Weather==Tide::Heat?1:3;
}
// A turning typhoon: two arms around a small calm eye.
void Swirl(AHarborHUD& UI,double X,double Y,double R,double Turn,uint32 Paint,double Alpha)
{
    for(int Arm=0;Arm<2;++Arm)
    {
        FVector2D Last=FVector2D::ZeroVector;
        for(int I=0;I<=18;++I)
        {
            const double T=I/18.,A=Turn+Arm*PI+T*3.5,D=R*(.30+.70*T);const FVector2D At(X+FMath::Cos(A)*D,Y+FMath::Sin(A)*D);
            if(I)UI.Stroke(Last.X,Last.Y,At.X,At.Y,R*.30*(1.05-T),Paint,Alpha);
            Last=At;
        }
    }
    UI.Dot(X,Y,R*.38,Paint,Alpha);UI.Dot(X,Y,R*.16,0x173447,Alpha);
}
void StormMap(AHarborHUD& UI,double X,double Y,double Wide,double Tall,const Tide::FSim& G)
{
    auto& P=*UI.Captain;const auto& S=G.S;const auto& Q=S.Storm;
    UI.Round(X,Y,Wide,Tall,18,0x1f5b78);
    // Coast of the mainland in the upper left corner
    const FVector2D Coast[]={{-1.,-.38},{-.78,-.30},{-.62,-.46},{-.44,-.42},{-.30,-.62},{-.10,-.66},{.02,-.86},{.16,-1.}};
    auto Map=[&](FVector2D At){return FVector2D(X+Wide*(.5+At.X*.5),Y+Tall*(.5+At.Y*.5));};
    for(int I=0;I+1<int(UE_ARRAY_COUNT(Coast));++I)
    {
        const auto A=Map(Coast[I]),B=Map(Coast[I+1]);const int Steps=FMath::Max(2,int((B.X-A.X)/3));
        for(int K=0;K<Steps;++K){const double T=double(K)/Steps,U=FMath::Lerp(A.X,B.X,T),V=FMath::Lerp(A.Y,B.Y,T);UI.Rect(U,Y+(U<X+18?18-(U-X)*.7:2),(B.X-A.X)/Steps+1,FMath::Max(0.,V-Y-(U<X+18?18-(U-X)*.7:2)),0x5e8f6a);}
        UI.Stroke(A.X,A.Y,B.X,B.Y,4,0xe9d9a8);
    }
    for(int I=1;I<6;++I){UI.Rect(X+Wide*I/6.,Y+2,1,Tall-4,White,.07);if(I<4)UI.Rect(X+2,Y+Tall*I/4.,Wide-4,1,White,.07);}
    UI.Txt(TEXT("大陆"),X+Wide*.13,Y+Tall*.15,15,White,1,0,.9,true);
    const auto Home=Map({0,0}),Rival=Map({.30,.34}),Sanya=Map({-.80,.80});
    const double Now=S.Day+(S.Minute-Tide::DayStart)/double(Tide::Dusk-Tide::DayStart)*.95;
    const bool Coming=Q.Phase==Tide::StormWatch||Q.Phase==Tide::StormLanding;
    // Before it is certain the map shows the expected path, straight at us, with a cone that says how little anybody knows.
    auto Expected=[&](double Day)
    {
        const FVector2D Real=Tide::StormTrack(Q,Day),Here=Tide::StormTrack(Q,FMath::Min(Now,Day));
        if(Day<=Now||Q.Phase==Tide::StormLanding)return Real;
        FTIStorm Guess=Q;Guess.Turn=Q.Odds>=50?int(Tide::TurnHit):int(Tide::TurnBrush);
        return Here+(Tide::StormTrack(Guess,Day)-Tide::StormTrack(Guess,Now));
    };
    if(Q.Lands)
    {
        const double First=Q.Lands-3.2,Last=Q.Lands+1.4;
        if(Coming)for(double D=Last;D>Now;D-=.09){const auto At=Map(Expected(D));if(At.X>X+8&&At.Y>Y+8&&At.X<X+Wide-8&&At.Y<Y+Tall-8){const double R=FMath::Min3(6.+(D-Now)*24.*(1.15-Q.Odds*.006),FMath::Min(At.X-X,X+Wide-At.X)-2,FMath::Min(At.Y-Y,Y+Tall-At.Y)-2);UI.Dot(At.X,At.Y,FMath::Max(3.,R),0x3d7f9c);}}
        FVector2D Before=FVector2D::ZeroVector;bool Any=false;
        for(double D=First;D<=Last;D+=.12)
        {
            const auto At=Map(Coming?Expected(D):Tide::StormTrack(Q,D));const bool In=At.X>X+6&&At.Y>Y+6&&At.X<X+Wide-6&&At.Y<Y+Tall-6;
            if(In&&Any&&(D<=Now||!Coming||int(D/.12)%2))UI.Stroke(Before.X,Before.Y,At.X,At.Y,D<=Now||!Coming?4:3,D<=Now||!Coming?0xffb3a6:White,D<=Now||!Coming?1.:.85);
            Before=At;Any=In;
        }
        if(Coming)for(int Day=S.Day+1;Day<=Q.Lands+1;++Day)
        {
            const auto At=Map(Expected(Day));if(At.X<X+30||At.Y<Y+20||At.X>X+Wide-30||At.Y>Y+Tall-26)continue;
            // Names keep off the island and the storm itself.
            const auto Eye=Map(Expected(Now));UI.Dot(At.X,At.Y,6,White);
            if(FVector2D::Distance(At,Eye)<46)continue;
            const bool Near_=FVector2D::Distance(At,Home)<34;const double Lx=At.X+(Near_?30:0),Ly=At.Y+(Near_?26:20);
            UI.Round(Lx-22,Ly-10,44,20,9,0x173447,.75);UI.Txt(Tide::WeekdayName(Day),Lx,Ly+.5,13.5,White,1,0,1,true);
        }
    }
    UI.Dot(Home.X,Home.Y,13,White,.35+.2*FMath::Sin(P.Subtle?0:P.T*3));UI.Dot(Home.X,Home.Y,8,Gold);UI.Txt(TEXT("潮汐岛"),Home.X-10,Home.Y-24,16,White,2,0,1,true);
    UI.Dot(Rival.X,Rival.Y,5,0xd7e2e8);UI.Txt(TEXT("金沙国"),Rival.X+10,Rival.Y,13.5,0xd7e2e8);
    UI.Dot(Sanya.X,Sanya.Y,5,0xd7e2e8);UI.Txt(TEXT("东澜"),Sanya.X+10,Sanya.Y,13.5,0xd7e2e8);
    if(Q.Lands)
    {
        auto At=Map(Coming?Expected(Now):Tide::StormTrack(Q,Q.Lands+1.3));
        At.X=FMath::Clamp(At.X,X+34,X+Wide-34);At.Y=FMath::Clamp(At.Y,Y+34,Y+Tall-34);
        if(Coming){Swirl(UI,At.X,At.Y,28,P.Subtle?.4:-P.T*1.6,White,1);const FString Name=FString(TEXT("“"))+Tide::StormWord(Q)+TEXT("”");const double Nw=UI.Len(Name,15,0,true)+20;UI.Round(At.X-Nw*.5,FMath::Min(At.Y+34,Y+Tall-28),Nw,25,11,Coral);UI.Txt(Name,At.X,FMath::Min(At.Y+34,Y+Tall-28)+13,15,White,1,0,1,true);}
    }
}
void Week(AHarborHUD& UI,double X,double Y,double Wide,double Tall,const Tide::FSim& G,int Days)
{
    const auto& S=G.S;const auto& L=G.Here();const auto& Q=S.Storm;const double Cell=(Wide-(Days-1)*8)/Days;
    for(int I=0;I<Days;++I)
    {
        const int Day=S.Day+I,Over=I?G.Forecast(Day):S.Weather;const double A=X+I*(Cell+8);
        const bool Storm=(Q.Phase==Tide::StormWatch||Q.Phase==Tide::StormLanding)&&Day==Q.Lands,Rest=(Day-1)%7>=5;
        UI.Card(A,Y,Cell,Tall,16);
        if(Storm)UI.Round(A+1.5,Y+1.5,Cell-3,Tall-3,15,Blush);
        if(!I)UI.Round(A+Cell*.5-28,Y+9,56,24,11,Sea);
        UI.Txt(I?FString(Tide::WeekdayName(Day)):FString(TEXT("今天")),A+Cell*.5,Y+21,15,I?(Rest?0xc93f3a:Muted):White,1,0,1,true);
        if(Storm){UI.Dot(A+Cell*.5,Y+66,25,0x2f6f8d);Swirl(UI,A+Cell*.5,Y+66,20,UI.Captain->Subtle?.4:-UI.Captain->T*1.6,White,1);}
        else UI.Icon(Tide::SkyIcon(Day,Over),A+Cell*.5,Y+66,52);
        const int Hi=Tide::Degrees(Day,Over,true),Lo=Tide::Degrees(Day,Over,false);
        const FString Top_=N(Hi)+TEXT("°"),Low_=N(Lo)+TEXT("°");const double Tw=UI.Len(Top_,20,0,true),Lw=UI.Len(Low_,14.5),Start=A+(Cell-Tw-Lw-7)*.5;
        UI.Txt(Top_,Start,Y+112,20,Ink,0,0,1,true);UI.Txt(Low_,Start+Tw+7,Y+114,14.5,Ghost);
        const int Coming=Tide::BoatsHalted(S,Day)&&L.Id==0?0:FMath::RoundToInt(FMath::Min(double(Tide::BoatSeats(L)),Tide::Demand(G,L,Day,Over)));
        const int Party=Tide::FestivalOn(Day);
        UI.Txt(Party>=0?FString(Tide::Festivals[Party].Name):Storm?FString::Printf(TEXT("%d%%"),Q.Phase==Tide::StormLanding?100:Q.Odds):TEXT("约 ")+N(Coming),A+Cell*.5,Y+Tall-20,13.5,Storm?0xb3322f:Party>=0?Amber:Muted,1,Cell-8,1,Storm||Party>=0);
    }
}
void TideCurve(AHarborHUD& UI,double X,double Y,double Wide,double Tall,const Tide::FSim& G)
{
    const auto& S=G.S;
    UI.Card(X,Y,Wide,Tall,20);UI.Txt(TEXT("潮汐"),X+22,Y+28,18.5,Ink,0,0,1,true);
    const double L0=X+26,W0=Wide-52,Top=Y+62,High=Tall-96;
    auto Low=[&](int Minute){const int T=(Minute+(S.Day-1)*49)%720;return T>=420&&T<(S.Local==2&&G.HasCommunityProject(5)?690:630);};
    auto Level=[&](int Minute){return .5+.42*FMath::Cos(((Minute+(S.Day-1)*49)%720-165)/720.*2*PI);}; // lowest in the middle of the low window
    // Water under the curve
    const int Steps=64;TArray<FIntPoint> Windows;int Since=-1;
    for(int Minute=Tide::DayStart;Minute<=Tide::Dusk;Minute+=5){const bool Now=Low(Minute);if(Now&&Since<0)Since=Minute;if((!Now||Minute>=Tide::Dusk)&&Since>=0){Windows.Add({Since,Minute});Since=-1;}}
    for(int Dry=0;Dry<2;++Dry)
    {
        // Two triangles to a step, so the surface runs smoothly
        TArray<FVector2D> Points;TArray<double> Shares;
        for(int I=0;I<Steps;++I)
        {
            const int A=Tide::DayStart+(Tide::Dusk-Tide::DayStart)*I/Steps,B=Tide::DayStart+(Tide::Dusk-Tide::DayStart)*(I+1)/Steps;if(int(Low(A))!=Dry)continue;
            const FVector2D Ua(L0+W0*I/Steps,Top+High*(1-Level(A))),Ub(L0+W0*(I+1)/Steps,Top+High*(1-Level(B))),La(Ua.X,Top+High),Lb(Ub.X,Top+High);
            Points.Append({Ua,Ub,Lb,Ua,Lb,La});for(int J=0;J<6;++J)Shares.Add(1);
        }
        UI.Fan(Points,Shares,Dry?0xf6e2b3:0xbfe6ec);
    }
    FVector2D Last=FVector2D::ZeroVector;
    for(int I=0;I<=Steps;++I){const int M=Tide::DayStart+(Tide::Dusk-Tide::DayStart)*I/Steps;const FVector2D At(L0+W0*I/Steps,Top+High*(1-Level(M)));if(I)UI.Stroke(Last.X,Last.Y,At.X,At.Y,3.4,Low(M)?0xe0a93a:0x1b97a8);Last=At;}
    for(int H=6;H<=22;H+=4)UI.Txt(N(H),L0+W0*(H-6)/16.,Top+High+17,13.5,Ghost,H==6?0:H==22?2:1);
    const double Now=L0+W0*FMath::Clamp(double(S.Minute-Tide::DayStart)/(Tide::Dusk-Tide::DayStart),0.,1.);
    UI.Rect(Now-1,Top-6,2,High+6,Coral);UI.Dot(Now,Top+High*(1-Level(S.Minute)),7,Fresh);UI.Dot(Now,Top+High*(1-Level(S.Minute)),5,Coral);
    FString Text;
    auto Clock=[](int M){return FString::Printf(TEXT("%d:%02d"),M/60,M%60);};
    for(const auto& Window:Windows)Text+=(Text.IsEmpty()?TEXT(""):TEXT("   "))+Clock(Window.X)+TEXT("–")+Clock(Window.Y);
    if(Windows.Num())UI.Txt(TEXT("退潮 ")+Text,X+Wide-22,Y+29,16.5,0xb87a00,2,400,1,true);
}
void Guard(AHarborHUD& UI,double X,double Y,double Wide,const Tide::FSim& G)
{
    const auto& S=G.S;const auto& Q=S.Storm;
    const double Tall=47;
    for(int I=0;I<Tide::CountGuards;++I)
    {
        const auto& Item=Tide::Guards[I];const bool On=(Q.Guard&1<<I)!=0,Open=Q.Phase==Tide::StormWatch&&(I==Tide::GuardBoats||!On)&&!(I==Tide::GuardBoards&&Q.Guard&1<<Tide::GuardFull);
        const double U=Y+I*(Tall+5);
        UI.Round(X,U,Wide,Tall,14,On?Leaf:Fresh,On||Open?1.:.6);
        UI.Icon(Item.Icon,X+30,U+23.5,34,On||Open?1.:.5);
        UI.Txt(Item.Label,X+58,U+15,16.5,Ink,0,230,1,true);UI.Txt(Item.Info,X+58,U+34,13,Muted,0,Wide-190);
        const int Cost=Tide::GuardCost(G,I);
        if(On&&I!=Tide::GuardBoats)UI.Chip(X+Wide-92,U+9.5,78,TEXT("已完成"),Sea,White,28);
        else UI.Button(X+Wide-(Cost?116:92),U+6,Cost?104:80,35,I==Tide::GuardBoats?(On?TEXT("恢复"):TEXT("停航")):Tens(Cost),TEXT("StormGuard"),I,0,On?Neutral:Primary,-1,Open);
    }
}
void WeatherScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;const auto& Q=S.Storm;
    const bool Storm=Q.Phase!=Tide::StormNone;
    double X,Y;UI.Frame(X,Y,1216,708,TEXT("天气"),Storm?int(Harbor::Storm):int(Harbor::Sun));
    // Now
    const bool Night=S.Minute>=19*60||S.Minute<6*60;const uint32 Tone=S.Weather==Tide::Gale?0x3f5569:S.Weather==Tide::Showers?0x5b7f97:Night?0x2c4a7c:S.Weather==Tide::Heat?0xf08a4b:S.Weather==Tide::Cloudy?0x6fa3bf:0x34a8dd;
    UI.Round(X+24,Y+108,460,184,22,Tone);
    UI.Icon(Tide::SkyIcon(S.Day,S.Weather),X+110,Y+190,124,1,P.Subtle?0:FMath::Sin(P.T*.9)*4);
    UI.Txt(N(Tide::DegreesNow(S))+TEXT("°"),X+196,Y+172,64,White,0,0,1,true);
    UI.Txt(FString(Tide::StormEye(S)?TEXT("风眼"):Tide::SkyName(S.Day,S.Weather))+TEXT("   ")+N(WindForce(G))+TEXT(" 级风"),X+200,Y+222,20,White,0,260,1,true);
    static const TCHAR* Tips[5]={TEXT("沙滩浴场 +"),TEXT(""),TEXT("游客 −40%"),TEXT("饮品 +30%"),TEXT("可能停航")};
    UI.Txt(Tide::StormIndoors(S)?FString(TEXT("禁止外出")):Tide::StormEye(S)?FString(TEXT("15:00 结束")):FString(Tips[FMath::Clamp(S.Weather,0,4)]),X+200,Y+252,15.5,White,0,270);
    if(!Storm)
    {
        Week(UI,X+24,Y+306,1168,168,G,7);
        TideCurve(UI,X+500,Y+108,692,184,G);
        // What the sky does to the till, and the two things that come from the sea
        const double Cw=(1168-28)/3.;
        UI.Card(X+24,Y+488,Cw,196,20);UI.Icon(Trend,X+58,Y+522,38);UI.Txt(TEXT("影响"),X+84,Y+522,18.5,Ink,0,0,1,true);
        const FString Rows[][2]={{TEXT("晴天"),TEXT("沙滩浴场 +")},{TEXT("高温"),TEXT("饮品 +30%  水电 +")},{TEXT("下雨"),TEXT("游客 −40%")},{TEXT("大风"),TEXT("无灯塔时停航")}};
        const int Pics[]={Sun,Heatwave,Rain,Harbor::Storm};
        for(int I=0;I<4;++I){const double U=Y+556+I*31;UI.Icon(Pics[I],X+58,U,27);UI.Txt(Rows[I][0],X+82,U,16,Ink,0,0,1,true);UI.Txt(Rows[I][1],X+140,U,15.5,Muted,0,240);}
        {
            const double A=X+24+Cw+14;UI.Card(A,Y+488,Cw,196,20);UI.Icon(Harbor::Storm,A+34,Y+522,38);UI.Txt(TEXT("台风"),A+60,Y+522,18.5,Ink,0,0,1,true);
            const int Year=(S.Day-1)%(Tide::SeasonDays*4)+1;UI.Txt(Year>Tide::SeasonDays*2?FString(TEXT("雨季")):N(Tide::SeasonDays*2+1-Year)+TEXT(" 天后入雨季"),A+Cw-20,Y+522,16,Muted,2);
            UI.Lines(TEXT("雨季多发，提前 3 天预警。"),A+24,Y+566,16.5,Cw-48,Muted,1.5,2);UI.Txt(TEXT("防风林可减少损坏"),A+24,Y+610,16.5,Pine,0,Cw-48,1,true);
        }
        {
            const double A=X+24+(Cw+14)*2;const int Next=Tide::NextKingTide(S.Day),Left=Next-S.Day,Wet=Tide::WetSoon(G);UI.Card(A,Y+488,Cw,196,20);UI.Icon(Harbor::Wave,A+34,Y+522,38);UI.Txt(TEXT("大潮"),A+60,Y+522,18.5,Ink,0,0,1,true);
            UI.Txt(Left?N(Left)+TEXT(" 天后"):FString(TEXT("今天")),A+Cw-20,Y+522,17,Left<3?Brick:Muted,2,0,1,true);
            UI.Icon(Harbor::Cottage,A+38,Y+568,30);UI.Txt(Wet?N(Wet)+TEXT(" 栋有进水风险"):FString(TEXT("无进水风险")),A+62,Y+568.5,17,Wet?Brick:Pine,0,0,1,true);UI.Txt(TEXT("海面 +")+FString::Printf(TEXT("%.1f"),S.Sea.Rise*.1)+TEXT(" 厘米"),A+Cw-20,Y+568.5,15,Muted,2);
            UI.Lines(TermOf(TEXT("大潮"))->Text,A+24,Y+610,16,Cw-48,Muted,1.5,2);
        }
        return;
    }
    // The map, and what it means for us
    StormMap(UI,X+500,Y+108,692,300,G);
    const int Away=Q.Lands-S.Day;const bool Landed=Q.Phase==Tide::StormLanding,Over=Q.Phase==Tide::StormAfter;
    UI.Card(X+24,Y+304,460,104,20);
    UI.Txt(Tide::StormName(Q),X+44,Y+330,19,Ink,0,300,1,true);
    if(Over)
    {
        UI.Txt(Q.Turn==Tide::TurnHit?TEXT("已过境"):Q.Turn==Tide::TurnBrush?TEXT("擦边而过"):TEXT("已转向"),X+44,Y+362,17,Muted,0,420);
        UI.Txt(Q.Turn==Tide::TurnHit?(Tide::LooseLeft(Q)?FString::Printf(TEXT("%d 处断枝待清"),Tide::LooseLeft(Q)):FString(TEXT("已清理"))):FString(),X+44,Y+388,15.5,0x0b7d73,0,420,1,true);
    }
    else if(Landed)
    {
        UI.Txt(Tide::StormEye(S)?FString(TEXT("风眼 15:00 结束")):S.Minute<Tide::EyeFrom?FString(TEXT("风眼 13:00–15:00")):FString(TEXT("19:00 减弱")),X+44,Y+360,16,Muted,0,420);
        // The day at a glance
        const double L0=X+44,W0=420;UI.Round(L0,Y+380,W0,12,6,0xffc9c0);
        auto At=[&](int M){return L0+W0*FMath::Clamp(double(M-Tide::DayStart)/(Tide::Dusk-Tide::DayStart),0.,1.);};
        UI.Round(At(Tide::StormFrom),Y+380,At(Tide::StormTo)-At(Tide::StormFrom),12,6,Coral);UI.Rect(At(Tide::EyeFrom),Y+380,At(Tide::EyeTo)-At(Tide::EyeFrom),12,0xbfe6ec);
        UI.Dot(At(S.Minute),Y+386,10,Fresh);UI.Dot(At(S.Minute),Y+386,7,Ink);
    }
    else
    {
        UI.Txt(FString::Printf(TEXT("%s   %d 天后"),Tide::WeekdayName(Q.Lands),Away),X+44,Y+360,17,Muted,0,250);
        UI.Txt(N(Q.Odds)+TEXT("%"),X+462,Y+346,42,Q.Odds>=60?Red:Q.Odds>=35?Amber:0x0b7d73,2,0,1,true);UI.Txt(TEXT("登陆概率"),X+462,Y+386,14.5,Muted,2);
    }
    if(Q.Phase==Tide::StormWatch)
    {
        Week(UI,X+24,Y+420,460,168,G,5);
        const int Left=Tide::LooseLeft(Q);
        UI.Round(X+24,Y+600,460,84,20,Dark);UI.Icon(Away<=1&&Left?Warn:Bell,X+62,Y+642,40);
        UI.Lines(Away>1?FString(TEXT("登陆前一日可加固室外设施")):Left?FString::Printf(TEXT("%d 处室外设施未加固"),Left):FString(TEXT("室外设施已加固")),X+94,Y+630,16,372,0xe8eff3,1.5,2);
        Guard(UI,X+500,Y+420,692,G);
        return;
    }
    // While it is here, and afterwards
    int People=0,Happy=0;for(const auto& Guest:S.VisitorBook.Guests)if(Guest.Island==0){People+=Guest.Size;if(Guest.Mood>=74)Happy+=Guest.Size;}
    if(Over){People=Q.Stranded;Happy=Q.Praised;}
    const bool Hit=Q.Turn==Tide::TurnHit;
    const TCHAR* Names[]={TEXT("丢失"),TEXT("损坏"),TEXT("维修费"),TEXT("滞留游客"),TEXT("好评")};
    const FString Values[]={N(Q.Lost),N(Q.Hurt),Tens(Q.Bill),N(People),N(Happy)};
    const int Pics[]={Umbrella,Hammer,Coin,Friends,Star};
    for(int I=0;I<5;++I)
    {
        const double A=X+24+I*235.6,U=Y+422;UI.Card(A,U,226,112,18);
        UI.Icon(Pics[I],A+40,U+56,48);UI.Txt(Names[I],A+74,U+38,14.5,Muted);UI.Txt(Hit?Values[I]:FString(TEXT("0")),A+74,U+70,23,I<3&&Hit&&(I==0?Q.Lost:I==1?Q.Hurt:Q.Bill)>0?Red:Ink,0,146,1,true);
    }
    UI.Round(X+24,Y+546,1168,138,20,Dark);
    UI.Dot(X+78,Y+602,34,0x35505f);UI.Face(101,X+78,Y+602,68);UI.Txt(TEXT("老范"),X+128,Y+576,14.5,0xa9bcc7,0,0,1,true);
    FString Said;
    if(Landed)Said=TEXT("我在电视上看见咱们岛了。记者身后那把飞过去的伞，是不是咱们的？");
    else if(Q.Turn==Tide::TurnAway)Said=TEXT("拐弯了？我就说嘛，台风也怕我。准备的东西别扔，明年还来。");
    else if(Q.Turn==Tide::TurnBrush)Said=TEXT("就下了场雨？那你多睡一会儿。我那年也是准备了三天，最后来了只海鸥。");
    else if(Q.Hurt==0)Said=TEXT("一处没坏？我当年那次，办公室的门是在金沙国找着的。你行，比我行。");
    else if(Q.Praised*2>=FMath::Max(1,Q.Stranded))Said=TEXT("坏几处不怕，修好就行。滞留的游客都在夸你，这钱花得值。");
    else Said=TEXT("人没事就好。招牌飞了再做一个，记得做重一点的。");
    UI.Lines(Said,X+128,Y+606,18,Over?760:1000,White,1.5,2);
    if(Over)
    {
        UI.Txt(Q.Fame?TEXT("人气 ")+Sign(Q.Fame):FString(),X+1164,Y+580,18,Q.Fame<0?0xffb0a6:Wheat,2,0,1,true);
        UI.Button(X+984,Y+610,180,50,TEXT("确定"),TEXT("StormRead"),0,0,Primary);
    }
    else UI.Txt(Q.Dark>S.Minute?FString::Printf(TEXT("停电至 %d:%02d"),Q.Dark/60,Q.Dark%60):FString(TEXT("供电正常")),X+1164,Y+580,16,Q.Dark>S.Minute?0xffb0a6:Mint,2,0,1,true);
}
}
namespace Harbor
{
bool WeatherPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Weather)return false;
    WeatherScreen(UI);return true;
}
bool WeatherCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;auto& G=P.Game;
    if(Id==TEXT("StormGuard")){if(Tide::SetGuard(G,A))P.Sfx(8);return true;}
    if(Id==TEXT("StormRead")){G.S.Storm.Unread=false;P.Show(EPage::Play);return true;}
#if TIDE_TOOLS
    if(Id==TEXT("StormOver")){G.S.Minute=FMath::Max(G.S.Minute,18*60+30);G.Progress(40);return true;}
    if(Id==TEXT("StormPlan")){Tide::PlanStorm(G,G.S.Day+A,B);++G.SceneRevision;return true;} // for screenshots
#endif
    return false;
}
bool WeatherLauncher(const Tide::FSim& G,Tide::FLauncher& Out)
{
    const auto& Q=G.S.Storm;const bool Storm=Q.Phase==Tide::StormWatch||Q.Phase==Tide::StormLanding;
    Out.Icon=Storm?int(Harbor::Storm):G.S.Weather;Out.Label=TEXT("天气");Out.Page=EPage::Weather;Out.Tab=0;Out.Badge=Q.Unread||Storm?1:0;
    return true;
}
void StormSigns(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Q=G.S.Storm;
    if(G.S.Local!=0||Q.Loose.IsEmpty()||P.Page!=EPage::Play||P.LiveZoom>9000)return;
    auto* PC=UI.GetOwningPlayerController();if(!PC)return;
    static const int Pictures[Tide::CountLoose]={Umbrella,Bench,Megaphone,Bin,Surfboard,Bench,Tree,Hammer};
    for(int I=0;I<Q.Loose.Num();++I)
    {
        const auto& Thing=Q.Loose[I];if(Thing.State)continue;
        FVector2D At;if(!PC->ProjectWorldLocationToScreen(Tide::WorldAt(0,Thing.At,Thing.Kind>=Tide::LooseBranch?90:240),At))continue;
        At/=UI.Sc;if(At.X<30||At.X>UI.W-30||At.Y<110||At.Y>UI.H-130)continue;
        const double Bob=P.Subtle?0.:FMath::Sin(P.T*3.4+I)*3.,Near=FVector2D::Distance(Thing.At,G.S.Player)<1.7?1.:0.,R=17+Near*3;
        UI.Shade(At.X-R,At.Y-R+Bob,R*2,R*2,R,.24);UI.Dot(At.X,At.Y+Bob,R,Near>0?Gold:Fresh,.97);UI.Icon(Pictures[Thing.Kind],At.X,At.Y+Bob,R*1.45);
    }
}
}
