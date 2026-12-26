#include "HarborTeam.h"
#include "HarborState.h"
#include "IslandAbroad.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"
#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandTeam.h"

using namespace Tide;
namespace Harbor
{
namespace
{
FTINation FlagFor(const FSim& G,int Who){return Who==CountCountries?G.S.Nation:ForeignFlag(Who);}
FString NameFor(const FSim& G,int Who){return Who==CountCountries?G.S.Nation.Name:FString(CountryNames[FMath::Clamp(Who,0,CountCountries-1)]);}
uint32 Shirt(const FTINation& Flag,uint32 Not=0)
{
    // The first colour of the flag that can be told from grass and from the other side
    auto Far=[](uint32 A,uint32 B){double D=0;for(int S:{0,8,16})D+=FMath::Square(double(A>>S&255)-double(B>>S&255));return D>5200.;};
    for(int I=0;I<Flag.Colours.Num();++I){const uint32 C=FlagShades[FMath::Clamp(Flag.Colours[I],0,FlagColours-1)];if(Far(C,0x6fb55a)&&Far(C,White)&&(!Not||Far(C,Not)))return C;}
    return Not&&!Far(0x22313c,Not)?0xe0523f:0x22313c;
}
// ---- the team
void Bars(AHarborHUD& UI,double X,double Y,double W,const FTIPlayer& Q)
{
    static const TCHAR* Labels_[3]={TEXT("力量"),TEXT("速度"),TEXT("配合")};const int Values[3]={Q.Power/10,Q.Speed/10,Q.Touch/10};
    for(int I=0;I<3;++I){const double U=Y+I*22;UI.Txt(Labels_[I],X,U,13,Muted);UI.Meter(X+34,U-4,W-62,8,Values[I]*.01,I==0?Coral:I==1?Sea:Gold,Rule);UI.Txt(N(Values[I]),X+W,U,13.5,Ink,2,0,1,true);}
}
void TeamScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& T=G.S.Team;double X,Y;UI.Frame(X,Y,1216,708,TEXT("国家队"),Rugby);
    if(!T.Founded)
    {
        const auto Why=TeamIssue(G);UI.Icon(Rugby,X+608,Y+300,210);UI.Txt(TEXT("7 名国民，5 个对手，1 座奖杯"),X+608,Y+452,21,Ink,1,0,1,true);
        UI.Button(X+458,Y+500,300,62,TEXT("组队  3,000"),TEXT("TeamFound"),0,0,Primary,-1,Why.IsEmpty(),Why);return;
    }
    // Seven people
    for(int I=0;I<SquadSize;++I)
    {
        const double W=112,A=X+24+I*(W+5),U=Y+108;FArrive In(UI,I,UI.PageSince);UI.Card(A,U,W,238,18);
        if(!T.Squad.IsValidIndex(I)){UI.Icon(Recruit,A+W*.5,U+96,56,.3);UI.Txt(TEXT("空缺"),A+W*.5,U+150,15,Muted,1);continue;}
        const auto& Q=T.Squad[I];UI.Dot(A+W*.5,U+46,35,Q.Hurt?Blush:Ice);UI.Face(Q.Face,A+W*.5,U+43,70,Q.Hurt?.5:1);UI.Txt(Q.Name,A+W*.5,U+94,15.5,Ink,1,W-12,1,true);
        if(Q.Hurt)UI.Chip(A+W*.5-40,U+104,80,TEXT("伤 ")+N(Q.Hurt)+TEXT(" 天"),Blush,Brick,22);else {UI.Icon(Heart,A+26,U+115,16);UI.Meter(A+38,U+111,W-56,8,Q.Fresh*.01,Q.Fresh<45?Coral:Jade,Rule);}
        Bars(UI,A+9,U+142,W-18,Q);const double O=UI.Hover(A+9,U+204,W-18,27,TEXT("TeamSwap"),I);UI.Round(A+9,U+204,W-18,27,13,O>0?Leaf:Soft);UI.Txt(TEXT("换人"),A+W*.5,U+218,14,O>.3?Pine:Muted,1,0,1,true);
    }
    // Training
    {
        const double A=X+24,U=Y+360;UI.Card(A,U,814,324,20);
        UI.Txt(TEXT("训练费"),A+22,U+34,17,Ink,0,0,1,true);
        for(int I=0;I<4;++I){const bool On=T.Budget==I;const double L=A+130+I*166,O=UI.Hover(L,U+14,158,42,TEXT("TeamBudget"),I);UI.Round(L,U+14,158,42,15,On?Ink:Soft,On?1.:.7+.3*O);UI.Icon(Coin,L+32,U+35,24);UI.Txt(I?Tens(TrainingCost[I])+TEXT(" / 天"):FString(TEXT("停训")),L+50,U+35.5,16,On?White:Ink,0,0,1,true);}
        UI.Txt(TEXT("重点"),A+22,U+88,17,Ink,0,0,1,true);static const TCHAR* What[4]={TEXT("均衡"),TEXT("力量"),TEXT("速度"),TEXT("配合")};
        for(int I=0;I<4;++I){const bool On=T.Focus==I;const double L=A+130+I*166,O=UI.Hover(L,U+68,158,42,TEXT("TeamFocus"),I);UI.Round(L,U+68,158,42,15,On?Ink:Soft,On?1.:.7+.3*O);UI.Txt(What[I],L+79,U+89.5,16,On?White:Ink,1,0,1,true);}
        UI.Txt(TEXT("教练"),A+22,U+142,17,Ink,0,0,1,true);
        for(int I=0;I<2;++I){const bool On=T.Coach==(I==1);const double L=A+130+I*332,O=UI.Hover(L,U+122,324,42,TEXT("TeamCoach"),I);UI.Round(L,U+122,324,42,15,On?Ink:Soft,On?1.:.7+.3*O);UI.Txt(I?TEXT("外籍教练  成长 +50%  ")+Dollars(CoachCost)+TEXT(" / 天"):FString(TEXT("本土教练")),L+162,U+143.5,16,On?White:Ink,1,0,1,true);}
        UI.Rect(A+22,U+184,770,1,Rule);
        const double L3=(814-44-24)/3.;static const int Pictures_[3]={Hammer,Forward,Rugby};
        for(int I=0;I<3;++I){const double L=A+22+I*(L3+12);UI.Round(L,U+200,L3,104,16,Soft,.7);UI.Txt(TacticNames[I],L+20,U+228,18,Ink,0,0,1,true);UI.Txt(N(FMath::RoundToInt(TeamLevel(G,I))),L+20,U+270,38,I==0?Coral:I==1?Sea:Amber,0,0,1,true);UI.Txt(TEXT("克制"),L+L3-92,U+228,14,Muted);UI.Txt(TacticNames[(I+2)%3],L+L3-20,U+228,15,Pine,2,0,1,true);UI.Meter(L+86,U+266,L3-108,9,TeamLevel(G,I)*.01,I==0?Coral:I==1?Sea:Gold,Rule);}
    }
    // The cup
    const double A=X+852,W=340;
    {
        const double U=Y+108;UI.Card(A,U,W,318,20);UI.Icon(Trophy,A+34,U+32,34);UI.Txt(TEXT("太平洋杯"),A+58,U+32.5,18,Ink,0,0,1,true);if(T.Cups)UI.Txt(TEXT("×")+N(T.Cups),A+W-20,U+32.5,18,Amber,2,0,1,true);
        const auto Order=CupTable(G);
        for(int I=0;I<Order.Num();++I)
        {
            const int Who=Order[I];const bool Us=Who==CountCountries;const double V=U+62+I*41;if(Us)UI.Round(A+10,V,W-20,38,12,Leaf);UI.Txt(N(I+1),A+32,V+19.5,16,I<2?Amber:Muted,1,0,1,true);DrawFlag(UI,A+50,V+8,33,22,FlagFor(G,Who),0);
            UI.Txt(NameFor(G,Who),A+94,V+19.5,16.5,Us?Pine:Ink,0,130,1,true);UI.Txt(Sign(T.Margin.IsValidIndex(Who)?T.Margin[Who]:0),A+W-68,V+19.5,14,Muted,2);UI.Txt(N(T.Points.IsValidIndex(Who)?T.Points[Who]:0),A+W-26,V+19.5,18,Ink,2,0,1,true);if(I==1)UI.Rect(A+20,V+39.5,W-40,1.5,Gold,.8);
        }
    }
    {
        const double U=Y+438;UI.Card(A,U,W,246,20);
        if(T.Round>=CupRounds)
        {
            const int Who=T.Champion;UI.Txt(TEXT("冠军"),A+W*.5,U+32,17,Muted,1);if(Who>=0){DrawFlag(UI,A+W*.5-54,U+54,108,72,FlagFor(G,Who),P.Subtle?0:.6);UI.Txt(NameFor(G,Who),A+W*.5,U+154,21,Ink,1,0,1,true);}
            UI.Txt(TEXT("下一届  ")+N(FMath::Max(1,T.Season+SeasonLong-2-G.S.Day))+TEXT(" 天后"),A+W*.5,U+206,16,Muted,1);return;
        }
        const int Rival=RivalOf(G,T.Round),Left=MatchDayOf(G,T.Round)-G.S.Day;UI.Txt(T.Round==CupRounds-1?TEXT("决赛"):TEXT("第 ")+N(T.Round+1)+TEXT(" 轮"),A+22,U+30,17,Ink,0,0,1,true);
        UI.Txt(Left<=0?FString(TEXT("今天")):N(Left)+TEXT(" 天后"),A+W-22,U+30,16,Left<=0?Brick:Muted,2,0,1,true);
        if(Rival<0){UI.Txt(TEXT("未进决赛"),A+W*.5,U+120,20,Muted,1,0,1,true);return;}
        DrawFlag(UI,A+22,U+54,81,54,G.S.Nation,P.Subtle?0:.5);DrawFlag(UI,A+W-103,U+54,81,54,ForeignFlag(Rival),P.Subtle?0:.5);UI.Txt(TEXT("对"),A+W*.5,U+81,18,Muted,1);
        UI.Txt(N(FMath::RoundToInt(TeamLevel(G))),A+62,U+130,24,Ink,1,0,1,true);UI.Txt(N(RivalLevel(G,Rival)),A+W-62,U+130,24,Ink,1,0,1,true);UI.Txt(CountryNames[Rival],A+W*.5,U+130,15,Muted,1);
        UI.Button(A+22,U+168,W-44,56,Left<=0?TEXT("观赛"):TEXT("未到赛日"),TEXT("Page"),int(EPage::Match),0,Left<=0?Special:OnLight,Rugby,MatchToday(G),TEXT("未到比赛日"));
    }
}
// ---- a match
struct FShow {int Heard=0,Day=0,Half=0;double Since=0;bool Fast=false;double Clock=0,Seen=0;} Show_;
constexpr double Pace=.56;                                   // minutes of play a second
double ClockNow(const AIslandCaptain& P,const FTIMatch& M)
{
    if(Show_.Day!=M.Day||Show_.Half!=M.Half){Show_.Day=M.Day;Show_.Half=M.Half;Show_.Clock=FMath::Max(0,M.Half-1)*double(HalfLong);Show_.Seen=P.T;Show_.Fast=false;}
    const double Step=FMath::Clamp(P.T-Show_.Seen,0.,.1);Show_.Seen=P.T;const double End=M.Half*double(HalfLong)+.45;Show_.Clock=FMath::Min(End,Show_.Clock+Step*Pace*(Show_.Fast?7.:1.));return Show_.Clock;
}
// Where the ball is at a minute: from the middle to a line for every try, and back again. X from our line 0 to theirs 1.
FVector2D BallAt(const FTIMatch& M,double T)
{
    double A=0,B=.5,C=HalfLong*double(M.Half),D=.5;const double From=(M.Half-1)*double(HalfLong);A=From;
    for(const auto& Q:M.Scores)
    {
        if(Q.Minute<=From||Q.Minute>M.Half*HalfLong)continue;const double Goal=Q.Ours?.985:.015,Hit=Q.Minute-.04,Back=Q.Minute+.36;
        if(T>=Back){A=Back;B=.5;continue;}if(T>=Hit)return {FMath::Lerp(Goal,.5,FMath::SmoothStep(0.,1.,FMath::Clamp((T-Q.Minute-.16)/.2,0.,1.))),.5+.3*FMath::Sin(Q.Minute*7.)*(1-FMath::Clamp((T-Hit)/.4,0.,1.))};
        C=Hit;D=Goal;break;
    }
    const double K=FMath::Clamp((T-A)/FMath::Max(.05,C-A),0.,1.),Late=FMath::Pow(K,2.4),Sway_=(.17*FMath::Sin(T*2.9+M.Rival)+.09*FMath::Sin(T*6.7))*FMath::Sin(K*PI);
    return {FMath::Clamp(FMath::Lerp(B,D,Late)+Sway_,.04,.985),.5+.33*FMath::Sin(T*2.1+M.Day)*FMath::Cos(T*.8)};
}
const TCHAR* OurLines[]={TEXT("%s突破防线，扑球达阵！"),TEXT("%s强行冲线得分，铲起一大块草皮！"),TEXT("%s边路奔袭达阵，看台一片欢呼！"),TEXT("%s连过两人冲入达阵区！"),TEXT("%s假动作晃开防守，稳稳得分！")};
const TCHAR* TheirLines[]={TEXT("%s撕开防线达阵，裁判确认有效。"),TEXT("%s趁我方盯防漏人，边路得分。"),TEXT("%s从中路强突得手。"),TEXT("%s反击达阵，看台顿时安静下来。")};
const TCHAR* IdleLines[]={TEXT("皮球踢出边线落海，球童划船去捞。"),TEXT("场边有只流浪狗试图进场，被边裁抱了出去。"),TEXT("双方在中场连续拼抢，球权几度易手。"),TEXT("海风骤起，长传球在空中拐了个弯。"),TEXT("双方前锋撞作一团，裁判鸣哨争球。"),TEXT("中场陷入缠斗，两队防线都咬得很紧。"),TEXT("场边教练高声调度，队员迅速拉开阵型。")};
void Pitch(AHarborHUD& UI,double X,double Y,double W,double H,const FSim& G,const FTIMatch& M,double T)
{
    auto& P=*UI.Captain;const auto Theirs=ForeignFlag(M.Rival);const uint32 Us=Shirt(G.S.Nation),Them=Shirt(Theirs,Us);
    UI.Round(X,Y,W,H,20,0x5da84f);for(int I=0;I<10;I+=2)UI.Rect(X+W*.07+W*.086*I,Y+4,W*.086,H-8,0x69b45a);
    UI.Rect(X+4,Y+16,W*.066-4,H-32,Us,.30);UI.Rect(X+W*.934,Y+16,W*.066-4,H-32,Them,.30);
    for(double K:{.07,.5,.93})UI.Rect(X+W*K-1.5,Y+10,3,H-20,White,.85);for(double K:{.285,.715})for(int I=0;I<14;++I)UI.Rect(X+W*K-1,Y+14+I*(H-28)/14,2,(H-28)/28,White,.6);UI.Rect(X+10,Y+9,W-20,2.5,White,.8);UI.Rect(X+10,Y+H-11,W-20,2.5,White,.8);
    for(int S:{0,1}){const double C=X+W*(S?.93:.07);for(int E:{-1,1})UI.Rect(C-2,Y+H*.5+E*24-2,4,4,White);UI.Rect(C-2,Y+H*.5-24,4,48,0xffe08a,.9);}
    const double Tb=P.Subtle?FMath::FloorToDouble(T*2)*.5:T;const auto Ball=BallAt(M,Tb),Next=BallAt(M,Tb+.12);const bool Forward_=Next.X>=Ball.X;       // whoever moves towards the other line has it
    auto Spot=[&](FVector2D At){return FVector2D(X+W*(.03+.94*At.X),Y+26+(H-52)*FMath::Clamp(At.Y,.02,.98));};
    const auto& Squad=G.S.Team.Squad;
    for(int Side=0;Side<2;++Side)for(int I=0;I<7;++I)
    {
        const bool Has_=(Side==0)==Forward_;const double Way=Side?-1.:1.,Row=(I-3)/6.5;const double J=.018*FMath::Sin(Tb*5.+I*1.9+Side*3);
        FVector2D At;if(Has_)At={Ball.X-Way*(.012+.034*FMath::Abs(I-3)),Ball.Y+Row*.62+J};else At={Ball.X+Way*(.055+.02*(I%2))+J*.6,.5+Row*.86+(Ball.Y-.5)*.42+J};
        if(Has_&&I==3)At=Ball;const auto Q=Spot({FMath::Clamp(At.X,.0,1.),At.Y});const double Hop=P.Subtle?0.:FMath::Abs(FMath::Sin(Tb*22+I*1.3))*3;
        UI.Dot(Q.X,Q.Y+13,11,0x24472a,.28);UI.Dot(Q.X,Q.Y-Hop,16,Side?Them:Us);
        if(!Side&&Squad.IsValidIndex(I)){UI.Dot(Q.X,Q.Y-Hop,13.4,0xf4efe2);UI.Face(Squad[I].Face,Q.X,Q.Y-Hop-1,27);}else UI.Txt(N(I+1),Q.X,Q.Y-Hop+.5,14,White,1,0,1,true);
    }
    const auto B=Spot(Ball);UI.Icon(Rugby,B.X+13,B.Y-13-(P.Subtle?0.:FMath::Abs(FMath::Sin(Tb*14))*5),25);
}
void Choices(AHarborHUD& UI,double X,double Y,double W,const FSim& G,int Rival)
{
    const double Cw=(W-28)/3.;
    for(int I=0;I<CountTactics;++I)
    {
        const double L=X+I*(Cw+14),O=UI.Hover(L,Y,Cw,132,TEXT("Kickoff"),I),V=Y-O*3;UI.Card(L,Y,Cw,132,20,O);UI.Txt(TacticNames[I],L+24,V+36,23,Ink,0,0,1,true);UI.Txt(N(FMath::RoundToInt(TeamLevel(G,I))),L+Cw-24,V+38,34,I==0?Coral:I==1?Sea:Amber,2,0,1,true);
        UI.Txt(TEXT("克制  ")+FString(TacticNames[(I+2)%3]),L+24,V+72,15.5,Pine,0,0,1,true);UI.Txt(TEXT("对方常用  ")+N(RivalHabit[Rival][(I+2)%3])+TEXT("%"),L+24,V+100,15,Muted);
    }
}
void MatchScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& T=G.S.Team;const auto& M=T.Match;const bool Mine=M.Day==G.S.Day&&M.Half>0;if(!Mine&&!MatchToday(G)){P.Show(EPage::Team);return;}
    const int Rival=Mine?M.Rival:RivalOf(G,T.Round);const double Wide=1160,X=(UI.W-Wide)*.5,Y=FMath::Max(12.,(UI.H-690)*.5);UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});UI.Shade(X,Y,Wide,690,30,.4);UI.Round(X,Y,Wide,690,30,Paper);UI.Hits.Add({X,Y,Wide,690,NAME_None,0,0});
    const double Clock=Mine?ClockNow(P,M):0.;const bool Playing=Mine&&Clock<M.Half*HalfLong+.4,Over=Mine&&M.Half>=2&&!Playing;const FIntPoint Sum=Mine?ScoreOf(M,Clock):FIntPoint(0,0);
    // The score
    UI.Round(X+Wide*.5-330,Y+18,660,74,24,0x15242e);DrawFlag(UI,X+Wide*.5-308,Y+35,60,40,G.S.Nation,P.Subtle?0:.5);DrawFlag(UI,X+Wide*.5+248,Y+35,60,40,ForeignFlag(Rival),P.Subtle?0:.5);
    UI.Txt(G.S.Nation.Name,X+Wide*.5-234,Y+55.5,19,White,0,130,1,true);UI.Txt(CountryNames[Rival],X+Wide*.5+234,Y+55.5,19,White,2,130,1,true);UI.Txt(N(Sum.X),X+Wide*.5-48,Y+55,40,White,2,0,1,true);UI.Txt(N(Sum.Y),X+Wide*.5+48,Y+55,40,White,0,0,1,true);
    UI.Txt(Mine?FString::Printf(TEXT("%d′"),FMath::Clamp(int(Clock)+1,1,HalfLong*2)):TEXT("–"),X+Wide*.5,Y+55,17,0xffd23f,1,0,1,true);
    const double Px=X+30,Py=Y+110,Pw=Wide-60,Ph=386;
    if(Mine)Pitch(UI,Px,Py,Pw,Ph,G,M,Clock);
    else
    {
        FTIMatch Before;Before.Half=1;Before.Rival=Rival;Before.Day=G.S.Day;Pitch(UI,Px,Py,Pw,Ph,G,Before,0);
    }
    if(!Mine||(!Playing&&!Over)){Choices(UI,Px,Y+520,Pw,G,Rival);UI.Chip(Px+Pw*.5-52,Py+22,104,Mine?TEXT("下半场"):TEXT("上半场"),0x15242e,White,38);return;}
    // What just happened
    const FTIScore* Last=nullptr;for(const auto& Q:M.Scores)if(Q.Minute<=Clock)Last=&Q;
    // The stands answer
    if(!Last)Show_.Heard=0;else if(Show_.Heard!=M.Day*100+Last->Minute){Show_.Heard=M.Day*100+Last->Minute;if(auto* Ear=UIslandSound::Live())Ear->Shoot(Last->Ours?Tide::Sound::Clips::stadium:Tide::Sound::Clips::ooh_1,Last->Ours?.34f:.22f,1,0,Tide::Sound::EBus::Town);}
    const double Age=Last?Clock-Last->Minute:99;FString Words;bool Big=false;
    if(Last&&Age<.95)
    {
        Big=true;const FString Who=Last->Ours?(T.Squad.IsValidIndex(Last->Who)?T.Squad[Last->Who].Name:G.S.Nation.Name):FString(CountryNames[Rival]);const TCHAR* Line=Last->Ours?OurLines[(Last->Minute+M.Day)%UE_ARRAY_COUNT(OurLines)]:TheirLines[(Last->Minute+M.Day)%UE_ARRAY_COUNT(TheirLines)];Words=FString(Line).Replace(TEXT("%s"),*Who);
        if(!P.Subtle&&Last->Ours){const double K=FMath::Clamp(Age/.5,0.,1.);UI.Txt(TEXT("+")+N(Last->Points),Px+Pw*.5,Py+Ph*.42-K*24,96,0xffe27a,1,0,1.-K*K,true);}
    }
    else Words=IdleLines[(int(Clock*1.1)*5+M.Day+M.Rival)%UE_ARRAY_COUNT(IdleLines)];
    if(!Over)
    {
        UI.Round(Px,Y+520,Pw-190,72,22,Big?(Last->Ours?Leaf:Blush):Fresh);UI.Icon(Megaphone,Px+38,Y+556,38);UI.Txt(Words,Px+70,Y+556.5,20,Ink,0,Pw-280,1,Big);
        UI.Button(Px+Pw-174,Y+528,174,56,TEXT("快进"),TEXT("MatchFast"),0,0,Show_.Fast?Selected:OnLight,Forward);
        for(int I=0;I<M.Half;++I){const int A=M.Ours[I],B=M.Theirs[I];const bool Good=A==(B+1)%3,Bad=B==(A+1)%3;const double L=Px+I*(Pw*.5);UI.Txt(I?TEXT("下半场"):TEXT("上半场"),L+4,Y+630,15,Muted);UI.Chip(L+64,Y+614,82,TacticNames[A],Good?Leaf:Bad?Blush:Soft,Good?Pine:Bad?Brick:Ink,32);UI.Txt(TEXT("对"),L+168,Y+630,15,Muted,1);UI.Chip(L+190,Y+614,82,TacticNames[B],Soft,Ink,32);}
        return;
    }
    const bool Win=Sum.X>Sum.Y,Draw=Sum.X==Sum.Y;UI.Round(Px,Y+520,Pw,140,24,Win?Leaf:Draw?Soft:Blush);UI.Icon(Win?(M.Final?Trophy:Medal):Rugby,Px+82,Y+590,104);
    UI.Txt(Win?(M.Final?TEXT("夺冠"):TEXT("获胜")):Draw?TEXT("平局"):TEXT("落败"),Px+156,Y+560,34,Win?Pine:Draw?Ink:Brick,0,0,1,true);
    int Best=-1,Many=0;for(int I=0;I<T.Squad.Num();++I){int K=0;for(const auto& Q:M.Scores)K+=Q.Ours&&Q.Who==I;if(K>Many){Many=K;Best=I;}}
    if(Best>=0){UI.Face(T.Squad[Best].Face,Px+178,Y+620,48);UI.Txt(T.Squad[Best].Name+TEXT("  达阵 ")+N(Many),Px+208,Y+620,16.5,Ink,0,0,1,true);}
    UI.Button(Px+Pw-270,Y+558,240,64,TEXT("继续"),TEXT("Page"),int(EPage::Team),0,Primary);
}
}
bool TeamPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Team){TeamScreen(UI);return true;}
    if(Page==EPage::Match){MatchScreen(UI);return true;}
    return false;
}
bool TeamCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;auto& G=P.Game;auto& T=G.S.Team;
    if(Id==TEXT("TeamFound")){if(FoundTeam(G))P.Sfx(SfxReward);return true;}
    if(Id==TEXT("TeamBudget")){T.Budget=FMath::Clamp(A,0,3);P.Sfx(SfxSwitch);return true;}
    if(Id==TEXT("TeamFocus")){T.Focus=FMath::Clamp(A,0,3);P.Sfx(SfxSwitch);return true;}
    if(Id==TEXT("TeamCoach")){T.Coach=A==1;P.Sfx(SfxSwitch);return true;}
    if(Id==TEXT("TeamSwap")){if(SwapPlayer(G,A))P.Sfx(SfxSwitch);return true;}
    if(Id==TEXT("Kickoff")){if(PlayHalf(G,A,true))P.Sfx(SfxGo);return true;}
    if(Id==TEXT("MatchFast")){Show_.Fast=!Show_.Fast;return true;}
    return false;
}
}
