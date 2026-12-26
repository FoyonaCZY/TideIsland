#include "IslandTeam.h"
#include "HarborHUD.h"
#include "HarborTeam.h"
#include "IslandAbroad.h"
#include "IslandAvatar.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandPress.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
const TCHAR* TacticNames[CountTactics]={TEXT("强突"),TEXT("快传"),TEXT("远踢")};
const int RivalHabit[5][CountTactics]={{20,20,60},{20,60,20},{65,15,20},{34,33,33},{50,40,10}};
const int TrainingCost[4]={0,40,100,200};
static const int Levels[5]={66,58,52,45,34};
int RivalLevel(const FSim& G,int Country){return FMath::Min(92,Levels[FMath::Clamp(Country,0,4)]+G.S.Team.Seasons*3);}
static bool Strong(const FTIPlayer& Q){return Q.Hurt==0;}
double TeamLevel(const FSim& G,int Tactic)
{
    const auto& T=G.S.Team;double Sum=0;int Heads=0;
    for(const auto& Q:T.Squad)if(Strong(Q))
    {
        const double A[3]={Q.Power*.1,Q.Speed*.1,Q.Touch*.1},All=(A[0]+A[1]+A[2])/3.;
        Sum+=(Tactic<0?All:A[Tactic]*.6+All*.4)*(.78+.0022*Q.Fresh);++Heads;
    }
    return Heads?Sum/SquadSize:0.;                           // a missing man is a hole
}
static TArray<const FTIPerson*> Candidates(const FSim& G)
{
    const auto& T=G.S.Team;TArray<const FTIPerson*> Out;
    for(const auto& L:G.S.Lands)for(const auto& R:L.People)if(R.Age>=17&&R.Age<=33&&!R.Notice&&!R.Sick&&!T.Benched.Contains(R.Id)&&!T.Squad.ContainsByPredicate([&](const auto& Q){return Q.Person==R.Id;}))Out.Add(&R);
    auto Gift=[](const FTIPerson& R){return int(HashCombine(GetTypeHash(R.Id*37),911u)%100);};
    Out.StableSort([&](const FTIPerson& A,const FTIPerson& B){return Gift(A)>Gift(B);});return Out;
}
static FTIPlayer Sign(const FTIPerson& R)
{
    FTIPlayer Q;Q.Person=R.Id;Q.Name=R.Name;Q.Face=PortraitIndex(R);const uint32 H=HashCombine(GetTypeHash(R.Id*37),911u);const int Gift=int(H%100);
    auto Of=[&](uint32 Salt){return 260+Gift*2+int(HashCombine(H,Salt)%200);};Q.Power=Of(3);Q.Speed=Of(7);Q.Touch=Of(11);return Q;
}
static void Fill(FSim& G)
{
    auto& T=G.S.Team;const auto Free=Candidates(G);for(int I=0;I<Free.Num()&&T.Squad.Num()<SquadSize;++I)T.Squad.Add(Sign(*Free[I]));
}
FString TeamIssue(const FSim& G)
{
    if(G.S.Chapter<3)return TEXT("目标 3 解锁");if(G.S.Wallet<300)return TEXT("国库不足");if(Candidates(G).Num()<SquadSize)return TEXT("适龄国民不足");return FString();
}
static void OpenSeason(FSim& G,int From)
{
    auto& T=G.S.Team;T.Season=From;while((T.Season-1)%7!=2)++T.Season;T.Round=0;T.Points.Init(0,CountCountries+1);T.Margin.Init(0,CountCountries+1);
}
bool FoundTeam(FSim& G)
{
    auto& T=G.S.Team;if(T.Founded)return false;if(const auto Why=TeamIssue(G);!Why.IsEmpty())return G.Fail(Why);
    G.Change(Events,-300);T.Founded=G.S.Day;Fill(G);OpenSeason(G,G.S.Day+4);Sway(G,Youth,6);Print(G,Harbor::Rugby,64,TEXT("七人制橄榄球国家队正式成立，首批队员开始集训。"));++G.Revision;return true;
}
bool SwapPlayer(FSim& G,int Index)
{
    auto& T=G.S.Team;if(!T.Squad.IsValidIndex(Index)||T.Match.Day==G.S.Day&&T.Match.Half==1)return false;
    auto Free=Candidates(G);if(Free.IsEmpty()){T.Benched.Reset();Free=Candidates(G);}if(Free.IsEmpty())return G.Fail(TEXT("无替补人选"));
    T.Benched.Add(T.Squad[Index].Person);T.Squad[Index]=Sign(*Free[0]);++G.Revision;return true;
}
int MatchDayOf(const FSim& G,int Round){return G.S.Team.Season+Round*7;}
TArray<int> CupTable(const FSim& G)
{
    const auto& T=G.S.Team;TArray<int> Out;for(int I=0;I<=CountCountries;++I)Out.Add(I);if(T.Points.Num()<=CountCountries||T.Margin.Num()<=CountCountries)return Out;
    Out.StableSort([&](int A,int B){return T.Points[A]!=T.Points[B]?T.Points[A]>T.Points[B]:T.Margin[A]>T.Margin[B];});return Out;
}
// Everybody against everybody, the circle way: one stays put and the rest move round. Who meets whom in a round of the league.
static TArray<FIntPoint> Pairs(int Round)
{
    int Ring[6]={CountCountries,Moru,Balon,Norland,Donglan,Jinsha};                 // the small ones first, the neighbour last
    TArray<FIntPoint> Out;int At[6];At[0]=Ring[0];for(int I=1;I<6;++I)At[I]=Ring[1+(I-1+Round)%5];
    Out.Add({At[0],At[1]});Out.Add({At[2],At[5]});Out.Add({At[3],At[4]});return Out;
}
int RivalOf(const FSim& G,int Round)
{
    if(!G.S.Team.Founded||Round<0||Round>=CupRounds)return -1;
    if(Round<CupRounds-1)return Pairs(Round)[0].Y;
    if(G.S.Team.Round<CupRounds-1)return -1;const auto Order=CupTable(G);return Order[0]==CountCountries?Order[1]:Order[1]==CountCountries?Order[0]:-1;
}
bool MatchToday(const FSim& G){const auto& T=G.S.Team;return T.Founded&&T.Round<CupRounds&&MatchDayOf(G,T.Round)==G.S.Day&&RivalOf(G,T.Round)>=0;} // the round moves on when it is booked
FIntPoint ScoreOf(const FTIMatch& Match,double Until){FIntPoint Out(0,0);for(const auto& Q:Match.Scores)if(Q.Minute<=Until)(Q.Ours?Out.X:Out.Y)+=Q.Points;return Out;}
static int Tries(FSim& G,double Expect){int N=0;for(int I=0;I<6;++I)if(G.Roll(1000)<Expect/6.*1000)++N;return N;}
// Two of the others meet somewhere out of sight.
static void Elsewhere(FSim& G,int A,int B)
{
    auto& T=G.S.Team;const int Gap=RivalLevel(G,A)-RivalLevel(G,B)+G.Roll(41)-20;const int By=FMath::Max(1,FMath::Abs(Gap)/2);const int Win=Gap>=0?A:B,Lose=Gap>=0?B:A;T.Points[Win]+=3;T.Margin[Win]+=By;T.Margin[Lose]-=By;
}
static void Crown(FSim& G,int Who)
{
    auto& S=G.S;auto& T=S.Team;T.Champion=Who;++T.Seasons;T.Round=CupRounds;
    if(Who==CountCountries)
    {
        ++T.Cups;MoveDollars(G,DollarAid,600);for(int F=0;F<CountFactions;++F)Sway(G,F,3);for(auto& L:S.Lands)for(auto& R:L.People)R.Mood=FMath::Min(100,R.Mood+8);S.Fame=FMath::Min(100,S.Fame+8);
        Print(G,Harbor::Trophy,99,FString::Printf(TEXT("%s夺得太平洋杯冠军，举国欢庆！"),*S.Nation.Name));
    }
    else Print(G,Harbor::Trophy,58,FString::Printf(TEXT("%s夺得本届太平洋杯冠军。"),CountryNames[FMath::Clamp(Who,0,CountCountries-1)]),false);
}
static void Finish(FSim& G)
{
    auto& S=G.S;auto& T=S.Team;auto& M=T.Match;FIntPoint Sum=ScoreOf(M);
    if(M.Final&&Sum.X==Sum.Y){FTIScore Last;Last.Minute=HalfLong*2;Last.Ours=TeamLevel(G)+G.Roll(21)-10>=RivalLevel(G,M.Rival);Last.Who=G.Roll(FMath::Max(1,T.Squad.Num()));M.Scores.Add(Last);Sum=ScoreOf(M);}
    const bool Win=Sum.X>Sum.Y,Draw=Sum.X==Sum.Y;const int By=Sum.X-Sum.Y;
    for(const auto& Q:M.Scores)if(Q.Ours&&T.Squad.IsValidIndex(Q.Who))++T.Squad[Q.Who].Tries;
    for(auto& Q:T.Squad)if(Strong(Q)){++Q.Caps;Q.Fresh=FMath::Max(10,Q.Fresh-28);if(G.Roll(100)<7)Q.Hurt=4+G.Roll(9);}
    (Win?T.Won:T.Lost)+=Draw?0:1;
    // The stands
    if(S.Lands[0].Built(Stadium)){int Crowd=S.Lands[0].People.Num()/3+S.VisitorBook.Guests.Num()/2;G.Change(Events,FMath::Min(900,Crowd*2*(M.Final?2:1)));}
    const int Joy=Win?(M.Final?0:3)+(M.Watched?1:0):Draw?1:M.Rival==Moru?-4:-1;for(auto& L:S.Lands)for(auto& R:L.People)R.Mood=FMath::Clamp(R.Mood+Joy,0,100);
    Sway(G,Youth,Win?3:-1);Sway(G,Workers,Win?2:0);if(Win){S.Fame=FMath::Min(100,S.Fame+1);if(M.Rival!=Moru)Warm(G,M.Rival,-2);}else Warm(G,M.Rival,2);
    const FString Line=FString::Printf(TEXT("%d:%d"),Sum.X,Sum.Y);const TCHAR* Them=CountryNames[M.Rival];
    if(!M.Final)Print(G,Harbor::Rugby,Win?74:62,Win?FString::Printf(TEXT("国家队以 %s 战胜%s。"),*Line,Them):Draw?FString::Printf(TEXT("国家队以 %s 战平%s。"),*Line,Them):FString::Printf(TEXT("国家队以 %s 负于%s。"),*Line,Them),Win||Draw);
    G.Emit(Win?EHappen::GameWon:EHappen::GameLost,M.Rival,By);
    if(M.Final)Crown(G,Win?int(CountCountries):M.Rival);
    else
    {
        T.Points[CountCountries]+=Win?3:Draw?1:0;T.Points[M.Rival]+=Win?0:Draw?1:3;T.Margin[CountCountries]+=By;T.Margin[M.Rival]-=By;
        for(const auto& Pair:Pairs(T.Round))if(Pair.X!=CountCountries&&Pair.Y!=CountCountries)Elsewhere(G,Pair.X,Pair.Y);
        ++T.Round;
    }
    ++G.Revision;
}
bool PlayHalf(FSim& G,int Tactic,bool Watched)
{
    auto& T=G.S.Team;auto& M=T.Match;if(!MatchToday(G)||Tactic<0||Tactic>=CountTactics)return false;
    if(M.Day==G.S.Day&&M.Half>=2)return false;                                       // decided already, it is only not booked yet
    if(M.Day!=G.S.Day){M=FTIMatch();M.Day=G.S.Day;M.Rival=RivalOf(G,T.Round);M.Final=T.Round==CupRounds-1;}
    int Dice=G.Roll(100),Style=0;while(Style<CountTactics-1&&Dice>=RivalHabit[M.Rival][Style])Dice-=RivalHabit[M.Rival][Style++];
    const int Edge=Tactic==(Style+1)%3?9:Style==(Tactic+1)%3?-9:0;                  // PlayCrash 0 < PlaySpread 1 < PlayKick 2 < PlayCrash
    const double Us=TeamLevel(G,Tactic)+Edge+(G.S.Lands[0].Built(Stadium)?4:0)+(T.Coach?3:0)+(Watched?2:0),Them=RivalLevel(G,M.Rival);
    M.Ours.Add(Tactic);M.Theirs.Add(Style);M.Watched|=Watched;TArray<int> Free;for(int I=1;I<=HalfLong;++I)Free.Add(M.Half*HalfLong+I);
    auto Score=[&](bool Ours,int Many){for(int I=0;I<Many&&Free.Num();++I){FTIScore Q;const int K=G.Roll(Free.Num());Q.Minute=Free[K];Free.RemoveAt(K);Q.Ours=Ours;Q.Points=G.Roll(100)<(Ours?35+int(TeamLevel(G,PlayKick)*.5):35+int(Them*.5))?7:5;Q.Who=G.Roll(FMath::Max(1,T.Squad.Num()));if(Ours)for(int Go=0;Go<7&&T.Squad.IsValidIndex(Q.Who)&&T.Squad[Q.Who].Hurt;++Go)Q.Who=(Q.Who+1)%T.Squad.Num();M.Scores.Add(Q);}};
    Score(true,Tries(G,FMath::Min(4.,1.5*FMath::Exp((Us-Them)/24.))));Score(false,Tries(G,FMath::Min(4.,1.5*FMath::Exp((Them-Us)/24.))));
    M.Scores.Sort([](const FTIScore& A,const FTIScore& B){return A.Minute<B.Minute;});++M.Half;if(M.Half>=2&&Watched)Finish(G);++G.Revision;return true;
}
struct FTeamModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Team");}
    void Begin(FSim& G)override{auto& T=G.S.Team;if(!T.Started){T=FTITeam();T.Started=FMath::Max(1,G.S.Day);}}
    static int Best(const FSim& G){int Out=0;for(int I=1;I<CountTactics;++I)if(TeamLevel(G,I)>TeamLevel(G,Out))Out=I;return Out;}
    // Nobody came to choose: the coach decides at kick-off and after the break. The books wait for the last whistle, so that what is seen on the
    // pitch meanwhile is the match that counts.
    void Hour(FSim& G,int Now)override
    {
        if(!G.S.Team.Founded||!MatchToday(G))return;const auto& M=G.S.Team.Match;const int Halves=M.Day==G.S.Day?M.Half:0;
        if(Now>=14&&Halves<1||Now>=16&&Halves<2)PlayHalf(G,Best(G),false);
        if(Now>=17&&M.Day==G.S.Day&&M.Half>=2)Finish(G);
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& T=S.Team;if(!T.Founded)return;
        for(int I=0;I<2&&MatchToday(G);++I)if(!PlayHalf(G,Best(G),false))break;       // they play without the president, too
        if(MatchToday(G)&&T.Match.Day==S.Day&&T.Match.Half>=2)Finish(G);
        if(T.Round==CupRounds-1&&S.Day>=MatchDayOf(G,T.Round)&&RivalOf(G,T.Round)<0)
        {
            const auto Order=CupTable(G);Crown(G,RivalLevel(G,Order[0])+G.Roll(21)-10>=RivalLevel(G,Order[1])?Order[0]:Order[1]);
        }
        G.Change(Events,-TrainingCost[FMath::Clamp(T.Budget,0,3)]);
        if(T.Coach&&!SpendDollars(G,DollarExperts,CoachCost)){T.Coach=false;G.Report(TEXT("外汇不足，外籍教练离任"));}
    }
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& T=S.Team;if(!T.Founded)return;
        const int Before=T.Squad.Num();
        T.Squad.RemoveAll([&](const FTIPlayer& Q){const FTIPerson* Who=nullptr;for(const auto& L:S.Lands)if((Who=L.Person(Q.Person))!=nullptr)break;return !Who||Who->Age>36;});
        if(T.Squad.Num()<Before)G.Report(TEXT("国家队老将退役"));Fill(G);
        static const double Grow[4]={0,2.2,4.4,6.5};const double Step=Grow[FMath::Clamp(T.Budget,0,3)]*(T.Coach?1.5:1.)*(S.Lands[0].Built(Stadium)?1.2:1.);
        for(auto& Q:T.Squad)
        {
            if(Q.Hurt>0){--Q.Hurt;continue;}
            int32* All[3]={&Q.Power,&Q.Speed,&Q.Touch};
            for(int I=0;I<3;++I){const double Much=Step*(T.Focus==0?1.:T.Focus==I+1?2.:.4)*(1.-*All[I]/1060.);*All[I]=FMath::Min(1000,*All[I]+int(Much)+(G.Roll(100)<FMath::Frac(Much)*100));}
            Q.Fresh=FMath::Min(100,Q.Fresh+7-T.Budget);
        }
        if(T.Round>=CupRounds&&S.Day>=T.Season+SeasonLong-7)OpenSeason(G,S.Day+5);
        ++G.Revision;
    }
    double Bonus(const FSim& G,EBonus Kind,int,int)const override{return Kind==EBonus::MoodGoal&&G.S.Team.Founded&&G.S.Team.Champion==CountCountries?2.:0.;}
    bool Valid(const FTISession& S)const override
    {
        const auto& T=S.Team;if(T.Squad.Num()>SquadSize||T.Budget<0||T.Budget>3||T.Focus<0||T.Focus>3||T.Round<0||T.Round>CupRounds||T.Match.Rival<0||T.Match.Rival>=CountCountries||T.Match.Scores.Num()>40)return false;
        return !T.Founded||T.Points.Num()==CountCountries+1&&T.Margin.Num()==CountCountries+1;
    }
    bool Command(AIslandCaptain& P,FName Id,int A,int B)override{return Harbor::TeamCommand(P,Id,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::TeamPages(UI,Page);}
};
FModule& TeamModule(){static FTeamModule Module;return Module;}
}
