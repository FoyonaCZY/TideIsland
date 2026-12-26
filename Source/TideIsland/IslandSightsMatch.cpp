#include "IslandSights.h"
#include "CoastalScene.h"
#include "IslandAbroad.h"
#include "IslandBuildProps.h"
#include "IslandBuildings.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandCrowd.h"
#include "IslandFlag.h"
#include "IslandFx.h"
#include "IslandRiders.h"
#include "IslandSim.h"
#include "IslandSoundBank.h"
#include "IslandTeam.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// The match. From two to five the stadium is full: people of both countries on the seats of StadiumBowl, fourteen on the grass and a ball that
// never lies still. The simulation says who scores and when, in between they do as they like. If the president plays the match on the page it is over here too.
// Those on the seats are the figures of the game, cast once into a dozen meshes, sitting and jumping, and shown many times.
namespace Tide::Sight
{
using namespace Clay;using namespace Clay::Kit;using Folk::EAct;using Folk::FPose;using Folk::FLook;
constexpr double HalfX=236,HalfY=404,Grass=7,TryLine=HalfY-66;              // the pitch of StadiumBowl
constexpr int DoorsOpen=13*60+15,KickOff=14*60,LastWhistle=17*60,Fans=12;    // Fans: how many different people there are on the seats
static double Ease(double From,double To,double X){return FMath::SmoothStep(From,To,X);}
const FTIPlace* Arena(const FSim& G){if(G.S.Lands.IsEmpty())return nullptr;for(const auto& B:G.S.Lands[0].Places)if(B.Kind==Tide::Stadium&&B.Ready())return &B;return nullptr;}
static bool Dayoff(const FSim& G){return G.S.Weather==Gale;}
bool Playing(const FSim& G){return G.S.Local==0&&G.S.Minute>=KickOff&&G.S.Minute<LastWhistle&&MatchToday(G)&&!Dayoff(G)&&Arena(G);}
// A colour of the flag that can be told from grass and from the other side, like on the page of the match.
static C Jersey(const FTINation& Flag,C Not=0)
{
    auto Far=[](C A,C B){double D=0;for(int S:{0,8,16})D+=FMath::Square(double(A>>S&255)-double(B>>S&255));return D>5200.;};
    for(int I=0;I<Flag.Colours.Num();++I){const C K=FlagShades[FMath::Clamp(Flag.Colours[I],0,FlagColours-1)];if(Far(K,0x6fb55a)&&Far(K,0xffffff)&&(!Not||Far(K,Not)))return K;}return Not&&!Far(0x22313c,Not)?0xe0523f:0x22313c;
}
// Every second row, all of them would only stand in each other. Same numbers as Terraces in IslandBuildings_State.cpp.
static void Seats(TArray<FSeat>& Out,const FTIPlace& B)
{
    const FTransform Root=LotRoot(0,B);const int N=FMath::Clamp(B.Level,1,3);auto Add=[&](V At,double Yaw,int Block){FSeat S;S.At=FTransform(FRotator(0,Yaw,0),At)*Root;S.At.SetScale3D(V(1));S.Block=Block;S.Rank=Noise(Out.Num(),B.Id,71);const double Taste=Noise(Out.Num(),B.Id,72);S.Fan=Block==1&&Taste<.62?10+int(Taste*100)%2:int(Noise(Out.Num(),B.Id,70)*10.4)%Fans;Out.Add(S);};
    // Lift: the roof above the last row, 0 = none. Those far up stay seated, and the last row stays empty.
    auto Rows=[&](V Foot,double Yaw,double Long,int Count,int Aisles,int Block,double Lift)
    {
        const FRotator Way(0,Yaw,0);const double Part=Long/Aisles;const int Chairs=FMath::Max(2,int((Part-22)/58));const double Wd=(Part-20)/Chairs;
        for(int R=1;R<Count;R+=2)for(int A=0;A<Aisles;++A)for(int I=0;I<Chairs;++I)if(const double Roof=Lift>0?(22+Count*15+Lift)+34*(1-(R*27+39)/(Count*27.+42))-(22+R*15):999;Roof>128&&Noise(R*31+A,I+Block*7,73)<.95){Add(Foot+Way.RotateVector(V(R*27+13,-Long*.5+Part*(A+.5)-(Part-20)*.5+Wd*(I+.5)+(Noise(R,A*5+I,74)-.5)*7,22+R*15)),Yaw+180,Block);Out.Last().Low=Roof<186;}
    };
    auto Bank=[&](V Foot,double Yaw,double Long,double Deep,double High,int Block)
    {
        const FRotator Way(0,Yaw,0);for(int R=0;R<2;++R)for(int I=0;I<3;++I)for(double E:{-1.,0.,1.}){const double X=Deep*(.24+R*.24);Add(Foot+Way.RotateVector(V(X,(I-1)*Long*.25+E*Long*.062,High*(.24+R*.24)/.62+9)),Yaw+180,Block);}
        for(int I=0;I<int(Long/62);++I)if(Noise(I,Block,75)<.8){const double T=-Long*.40+I*62+Noise(I,Block,76)*20;Add(Foot+Way.RotateVector(V(Deep*(.62+.05*Noise(I,Block,77)),T,High-2)),Yaw+180,Block);Out.Last().Stands=true;}
    };
    const double BackX=HalfX+44,EndY=HalfY+44;
    if(N==1){Bank(V(BackX,0,0),0,760,210,96,0);for(double E:{-1.,1.})Bank(V(0,E*EndY,0),E>0?90:-90,430,200,64,E>0?1:2);}
    else
    {
        Rows(V(BackX,0,0),0,N==2?640:800,N==2?8:10,N==2?5:7,0,N==2?92:104);
        for(double E:{-1.,1.})if(N==2)Bank(V(0,E*EndY,0),E>0?90:-90,430,200,70,E>0?1:2);else {Rows(V(0,E*EndY,0),E>0?90:-90,470,8,4,E>0?1:2,92);Rows(V(-HalfX-44,E*262,0),180,300,5,3,3,0);}
    }
}
static FLook Fan(int I,C Ours,C Theirs)
{
    // The last two came with the visitors and have one end to themselves, the others wear ours, or what they had on.
    static constexpr int Kinds[]={Student,Couple,Worker,Family,Surfer,Angler,Student,Couple,Family,Worker,Student,Angler};auto L=Clay::Fleet::Cast(Kinds[I],I*37+11,I&1);L.Bag=Folk::EBag::None;L.Stoop=0;if(L.Tall<.86f)L.Tall=.86f;if(L.Top==Folk::ETop::Tank)L.Top=Folk::ETop::Tee;
    const bool Away=I>=10;if(Away||I%4!=3){L[Folk::Top]=Away?Theirs:I%4==1?Clay::Mix(Ours,0xffffff,.82):Ours;L[Folk::Trim]=Away?C(0xffffff):I%4==1?Ours:C(0xffffff);L.Over=Folk::EOver::None;}if(I%5==2){L.Hat=Folk::EHat::Cap;L[Folk::Hat]=Away?Theirs:Ours;}return L;
}
static void OvalBall(Batch& M){const FSkin Skin0(M,ESurf::Plastic);M.Oval(V::ZeroVector,V(22,13.5,13.5),0xe9e2cf,14,9);for(double E:{-1.,1.})M.Oval(V(E*13.2,0,0),V(9.4,10.2,10.2),Coral,12,7);Rod(M,V(-8,0,13.2),V(8,0,13.2),1.3,White,4);}
}

using namespace Tide;
using namespace Tide::Sight;
using Clay::Noise;
void UIslandSights::Undress(){for(auto& X:Stands)if(X)X->DestroyComponent();Stands.Reset();for(auto& X:Cloths)if(X)X->DestroyComponent();Cloths.Reset();Seated.Reset();Stadium=0;}
// Twelve people, once on their seat and once on their feet with both arms up.
void UIslandSights::Fill(AIslandCaptain& Captain,const FTIPlace& Where)
{
    const auto& G=Captain.Game;const auto& T=G.S.Team;const int Rival=T.Match.Day==G.S.Day?T.Match.Rival:RivalOf(G,T.Round);const FTINation Theirs=ForeignFlag(FMath::Max(0,Rival));Dyes[0]=Jersey(Clay::Kit::Flying());Dyes[1]=Jersey(Theirs,Dyes[0]);
    const uint32 Code=HashCombine(HashCombine(HashCombine(uint32(Where.Id+1),uint32(Where.Level*8+Where.Turn)),Dyes[0]),HashCombine(Dyes[1],uint32(G.S.Season()+Captain.Epoch*4)));if(Code==Stadium)return;Undress();Stadium=Code;Sewn=0;Seats(Seated,Where);
    for(int I=0;I<4;++I)
    {
        Clay::Batch M;M.SeasonId=Scene()->Season;{const Clay::Kit::FSkin Shell(M,Clay::ESurf::Plastic);Clay::Kit::Rod(M,V(0,0,-24),V(0,0,196),2.2,0xffffff,5);}Clay::Kit::Ball(M,V(0,0,199),V(4),0xffc53d,6,4);{const Clay::Kit::FSpot Spot(M,V(0,0,192),0.);Clay::Kit::Banner(M,V(0,3,0),128,85,I>1?Theirs:Clay::Kit::Flying(),1.7+I);}
        auto* X=NewObject<UStaticMeshComponent>(Scene());X->SetMobility(EComponentMobility::Movable);X->SetupAttachment(Scene()->GetRootComponent());X->SetCollisionEnabled(ECollisionEnabled::NoCollision);X->SetCanEverAffectNavigation(false);X->SetGenerateOverlapEvents(false);X->SetStaticMesh(Clay::MakeStaticMesh(this,M,Scene()->Base));X->SetVisibility(false);X->RegisterComponent();Cloths.Add(X);
    }
    TArray<int> Many;Many.SetNumZeroed(Fans);for(auto& S:Seated){S.Index=Many[S.Fan]++;S.Now=0;S.Size=0;}
}
// One mesh each time, nobody has to wait for all of them.
void UIslandSights::Sew()
{
    {
        const int Up=Sewn/Fans,F=Sewn%Fans;++Sewn;
        Clay::Batch M;M.SeasonId=Scene()->Season;auto L=Fan(F,Dyes[0],Dyes[1]);FPose Pose;
        if(Up){Pose=Folk::Act(EAct::Cheer,.35+F*.21,F);Clay::Fleet::Hands(Pose,L,V(6,-24-F%3*5,158-F%4*7),V(6,24+F%2*7,158-F%3*8));Pose[Folk::Mirth]=1;Pose[Folk::Talking]=.8f;if(F%4==2)Pose.Right=Folk::EHold::Flaglet;}
        else {static const EAct Ways[]={EAct::Sit,EAct::SitSip,EAct::Sit,EAct::SitEat,EAct::Sit,EAct::SitChat};Pose=Folk::Act(Ways[F%6],F*1.7,F);Folk::Perch(Pose,L,8,EAct::Sit);Pose[Folk::RibPitch]+=float(4+F%3*3);}
        Folk::DrawCharacter(M,L,Pose,FTransform::Identity,2);
        auto* X=NewObject<UInstancedStaticMeshComponent>(Scene());X->SetMobility(EComponentMobility::Movable);X->SetupAttachment(Scene()->GetRootComponent());X->SetCollisionEnabled(ECollisionEnabled::NoCollision);X->SetCanEverAffectNavigation(false);X->SetGenerateOverlapEvents(false);X->SetCastShadow(Up==0);X->SetStaticMesh(Clay::MakeStaticMesh(this,M,Scene()->Base));X->RegisterComponent();Stands.Add(X);
        TArray<FTransform> All;for(const auto& S:Seated)if(S.Fan==F){FTransform W=S.At;W.SetScale3D(V::ZeroVector);All.Add(W);}X->AddInstances(All,false,true);X->SetVisibility(Shown);
    }
}
void UIslandSights::Match(AIslandCaptain& Captain,Clay::Batch& Live,double Time,double Dt)
{
    const auto& G=Captain.Game;const auto& S=G.S;const FTIPlace* Where=S.Local==0&&S.Team.Founded?Arena(G):nullptr;const double M=S.Minute+Captain.ClockDelta;
    // The match of the day may be over already, because the president was there.
    const bool Today=Where&&(MatchToday(G)||S.Team.Match.Day==S.Day)&&!Dayoff(G),Over=Today&&!MatchToday(G);if(!Today){Ended=-1;if(Stadium)Undress();Crowded=false;}
    if(Over&&Ended<0)Ended=Watching?M:0;Watching=Today&&!Over;if(Ended>M)Ended=M;
    const double Out=Over?Ended+12:LastWhistle+4;Crowded=Today&&M>=DoorsOpen&&M<Out+46&&FVector::Dist2D(LotRoot(0,*Where).GetLocation(),Captain.LookAt)<Captain.LensReach*1.05+900;
    if(Today&&M>=KickOff-120&&M<Out+46){Fill(Captain,*Where);if(Sewn<Fans*2)for(int I=0;I<(M>=DoorsOpen+4?6:1)&&Sewn<Fans*2;++I)Sew();}
    if(Sewn<Fans*2)Crowded=false;double Began=FPlatformTime::Seconds();auto Bill=[&](int I){const double Now0=FPlatformTime::Seconds();Parts[I]+=((Now0-Began)*1000.*.5-Parts[I])*.05;Began=Now0;};
    const bool On=Today&&!Over&&M>=KickOff&&M<LastWhistle;if(Crowded!=Shown){Shown=Crowded;for(auto& X:Stands)if(X)X->SetVisibility(Crowded);if(!Crowded)for(auto& X:Cloths)if(X)X->SetVisibility(false);}
    if(Crowded)
    {
        // Who has come already, who is on their feet. A cheer runs through the block, sometimes a wave goes around all of them.
        for(auto& X:Heat)X=FMath::Max(0.,X-Dt*.34);if(On&&Time>NextOla){NextOla=Time+34+FMath::FRand()*30;Ola=Time;Shout(1,.16f);}
        bool Dirty[Fans*2]={};int I=0;const FVector Mid=LotRoot(0,*Where).GetLocation();
        for(auto& X:Seated)
        {
            const bool In=M>=DoorsOpen+X.Rank*42&&M<Out+X.Rank*40;X.Size=FMath::FInterpConstantTo(X.Size,In?1.:0.,Dt,2.4);const int Side=X.Fan>=10;const V Q=X.At.GetLocation()-Mid;const double Round=FMath::Frac(FMath::Atan2(Q.Y,Q.X)/(2*PI)+1),Wave=(Time-Ola)/7.5-Round;
            const double Joy=FMath::Clamp(Heat[Side]*1.35-Noise(I,3,78)*.62,0.,1.),Some=On&&Noise(I,FMath::FloorToInt(Time/2.3+I*.37),79)<.045?.6:0;const bool Glad=X.Size>.6&&(Joy>.05||Some>0||(Wave>0&&Wave<.085));const int Want=X.Size<=0?0:X.Stands||(Glad&&!X.Low)?2:1;const double Hop=Glad?FMath::Abs(FMath::Sin(Time*(Captain.Subtle?2.:6.4)+I*1.7))*(X.Low?3+4*Joy:4+13*Joy):0;
            if(Want!=X.Now||Glad||(X.Size>0&&X.Size<1)||X.Fresh)
            {
                FTransform W=X.At;W.SetScale3D(V(FMath::SmoothStep(0.,1.,X.Size)));W.AddToTranslation(V(0,0,Hop));FTransform None=X.At;None.SetScale3D(V::ZeroVector);X.Fresh=Glad||(X.Size>0&&X.Size<1);
                if(Want!=X.Now||Want==1){Stands[X.Fan]->UpdateInstanceTransform(X.Index,Want==1?W:None,true,false,true);Dirty[X.Fan]=true;}
                if(Want!=X.Now||Want==2){Stands[Fans+X.Fan]->UpdateInstanceTransform(X.Index,Want==2?W:None,true,false,true);Dirty[Fans+X.Fan]=true;}X.Now=Want;
            }
            ++I;
        }
        for(int F=0;F<Fans*2;++F)if(Dirty[F])Stands[F]->MarkRenderInstancesDirty();Bill(0);
        // One big flag in each corner behind the posts, swung by somebody who has had no lunch.
        const FTransform Root=LotRoot(0,*Where);const int Rival=S.Team.Match.Day==S.Day?S.Team.Match.Rival:RivalOf(G,S.Team.Round);
        if(M>=KickOff-25&&M<Out)for(int E=0;E<2;++E)for(double T:{-1.,1.})
        {
            const double Swing=FMath::Sin(Time*(Captain.Subtle?.8:1.9)+E*1.7+T)*(18+14*Heat[E]),Yaw=E?90:-90;Flagger[E*2+int(T>0)]=FTransform(FRotator(0,Yaw+180,0),V(T*196,(E?1:-1)*(HalfY+20),Grass))*Root;
            // The cloth is sewn once: painting four flags thirty times a second would cost more than all the rest.
            if(auto* X=Cloths.IsValidIndex(E*2+int(T>0))?Cloths[E*2+int(T>0)].Get():nullptr){X->SetWorldTransform(FTransform(FRotator(-22+4*FMath::Sin(Time*1.1+E),0,Swing),V(26,0,104))*Flagger[E*2+int(T>0)]);if(!X->IsVisible())X->SetVisibility(true);}
        }
        else {for(auto& X:Flagger)X=FTransform::Identity;for(auto& X:Cloths)if(X&&X->IsVisible())X->SetVisibility(false);}Bill(1);
    }
    if(On||(Today&&M>=KickOff-14&&M<Out)){Field=LotRoot(0,*Where);Game=On?1:2;}else Game=0;
    // In the morning the seven run round the pitch and throw the ball along a line. The evening before a match under lights.
    if(!Game&&Where&&!Dayoff(G)&&!Raining(S))
    {
        const int Before=S.Team.Round<CupRounds&&MatchDayOf(G,S.Team.Round)==S.Day+1&&RivalOf(G,S.Team.Round)>=0;if((M>=7*60&&M<9*60+20&&!Today)||(Before&&M>=18*60&&M<20*60)){Field=LotRoot(0,*Where);Game=3;}
    }
    if(Game!=GameWas){GameWas=Game;Kickoff(Game==1?0:-1);}
    // Lamps, when it is dark and somebody is there.
    const double Night=Scene()->Nightfall();if(Where&&Where->Level>1&&Night>.05&&(Crowded||Game)&&!Captain.Subtle)
    {
        const FTransform Root=LotRoot(0,*Where);const int N=Where->Level;for(double E:{-1.,1.})for(double X:N==2?TArray<double>{HalfX+20}:TArray<double>{690.,-470.}){const V From=Root.TransformPosition(V(X-(N==2?4:4*FMath::Sign(X)),E*(N==2?HalfY+70:690.),N==2?330:X>0?470:430)),To=Root.TransformPosition(V(X*.18,E*170,Grass));Beam(From,FMath::Lerp(From,To,.92),46,190,0xeaf4ff,.20*Night);Glare(From,150,0xf2f8ff,.8*Night);}
    }
    Bill(2);
}
void UIslandSights::Shout(int How,float Gain)
{
    const V At=Field.GetLocation();switch(How){case 0:Sound(Sound::Clips::stadium,At,Gain);Sound(Sound::Clips::clap_many,At,Gain*.8f,1,.5f);break;case 1:Sound(Sound::Clips::cheer_1,At,Gain);break;case 2:Sound(FMath::RandBool()?Sound::Clips::ooh_0:Sound::Clips::ooh_1,At,Gain);break;default:Sound(Sound::Clips::clap_few,At,Gain);break;}
}
// ---------------------------------------------------------------- fourteen people and a ball
void UIslandSights::Kickoff(int Side)
{
    // Half of each side stands wide, the one in the middle has the ball.
    auto& Q=Ruck;Q.Attack=FMath::Max(0,Side);Q.Phase=Side<0?9:0;Q.Since=0;Q.Has=Q.Attack*7+3;Q.Flies=0;for(int I=0;I<14;++I){const int T=I/7,K=I%7;Q.Goal[I]=P((K-3)*62,(T?1:-1)*(T==Q.Attack?(K==3?16:60+8*(K%2)):150+34*(K%3)));if(Side<0||Q.At[I].IsZero())Q.At[I]=Q.Goal[I]+P(0,(T?1:-1)*60);Q.Fell[I]=0;}
}
void UIslandSights::Run(double Dt,double Time,int Due,double Left,bool Free)
{
    // A few seconds before a try the side that gets it has the ball and a gap in front of it.
    const bool Rush=Due>=0&&Left<(Ruck.Phase==0||Ruck.Phase==3?2.6:5.5);
    if(auto& R=Ruck;Rush&&(R.Attack!=Due||R.Phase!=1||(R.Has<0&&R.Flies<=0)))
    {
        const P Loose(R.Ball.X,R.Ball.Y);int Best=Due*7;double Least=1e9;for(int I=Due*7;I<Due*7+7;++I)if(const double D=P::DistSquared(R.At[I],Loose)+(R.Fell[I]>0?4e4:0);D<Least){Least=D;Best=I;}
        R.Attack=Due;R.Phase=1;R.Has=Best;R.Fell[Best]=0;R.Flies=0;R.Since=0;
    }
    // They play towards the other end: 0 runs to +Y, 1 to -Y. Backwards passes only, whoever is caught goes down and the ball comes out again.
    auto& Q=Ruck;Q.Since+=Dt;const double Way=Q.Attack?-1:1;auto Mate=[&](int From){int Best=-1;double Least=1e9;for(int I=Q.Attack*7;I<Q.Attack*7+7;++I)if(I!=From&&Q.Fell[I]<=0){const P D=Q.At[I]-Q.At[From];const double Far=D.Size(),Back=-D.Y*Way;if(Back<-6||Far<40)continue;const double Cost=Far+(FMath::FRand()*120);if(Cost<Least){Least=Cost;Best=I;}}return Best;};
    auto Throw=[&](int To,double Long,double High){Q.From=Q.Ball;Q.To=To;Q.Flies=Long;Q.Flown=0;Q.High=High;};
    for(auto& X:Q.Fell)X=FMath::Max(0.,X-Dt);
    if(Q.Phase==0)
    {
        Q.Ball=V(Q.At[Q.Has].X,Q.At[Q.Has].Y+Way*12,Grass+11);if(Q.Since>2.4){const int To=(1-Q.Attack)*7+1+int(FMath::FRand()*5);Throw(To,1.7,250);Q.Phase=1;Q.Attack=1-Q.Attack;Q.Has=-1;Q.Since=0;Sound(Sound::Clips::ball,Field.GetLocation(),.20f,.8f);Heat[0]=FMath::Max(Heat[0],.35);}
    }
    else if(Q.Phase==1)
    {
        if(Q.Has>=0)
        {
            const P Me=Q.At[Q.Has];int Near0=-1;double Least=1e9;for(int I=(1-Q.Attack)*7;I<(1-Q.Attack)*7+7;++I)if(Q.Fell[I]<=0)if(const double D=P::Distance(Q.At[I],Me);D<Least){Least=D;Near0=I;}
            if(Rush&&Left<.12&&Me.Y*Way<TryLine+15)Q.At[Q.Has].Y=Way*(TryLine+15);
            if(!Free&&!Rush&&Me.Y*Way>TryLine-26)
            {
                // Held up on the line: this one does not count
                Q.Phase=2;Q.Since=0;Q.Fell[Q.Has]=1.9;if(Near0>=0)Q.Fell[Near0]=1.5;Heat[Q.Attack]=FMath::Max(Heat[Q.Attack],.55);Shout(2,.24f);
            }
            else if(Me.Y*Way>TryLine+14){Q.Phase=3;Q.Since=0;Q.Hero=Q.Has;Heat[Q.Attack]=1.45;Shout(Q.Attack?1:0,Q.Attack?.20f:.46f);if(Scene()->Fx&&!Q.Attack)for(double E:{-1.,1.})Scene()->Fx->Confetti(Field.TransformPosition(V(E*200,(HalfY+30)*Way,120)),34,Dyes[0],620,.5);}
            else if(Rush){}
            else if(Least<34&&Q.Held<=0)
            {
                Q.Held=.5;const int To=Mate(Q.Has);if(To>=0&&FMath::FRand()<.52){Throw(To,.22+P::Distance(Q.At[To],Me)/620.,26);Q.Has=-1;Q.Fell[Near0]=1.1;}
                else {Q.Phase=2;Q.Since=0;Q.Fell[Q.Has]=1.9;Q.Fell[Near0]=1.5;if(Me.Y*Way>TryLine-90&&FMath::FRand()<.7){Heat[Q.Attack]=FMath::Max(Heat[Q.Attack],.55);Shout(2,.24f);}Sound(Sound::Clips::box_0,Field.TransformPosition(V(Me.X,Me.Y,20)),.09f,.7f);}
            }
            else if(Q.Since>Q.NextPass){Q.Since=0;Q.NextPass=1.1+FMath::FRand()*1.5;if(const int To=Mate(Q.Has);To>=0){Throw(To,.22+P::Distance(Q.At[To],Me)/620.,26);Q.Has=-1;}}
        }
        Q.Held-=Dt;
    }
    else if(Q.Phase==2)
    {
        const P Me=Q.At[Q.Has>=0?Q.Has:0];Q.Ball=V(Me.X+8,Me.Y-Way*20,Grass+10);
        if(Q.Since>1.45){if(FMath::FRand()<.24){Q.Attack=1-Q.Attack;Heat[Q.Attack]=FMath::Max(Heat[Q.Attack],.45);}int To=-1;double Least=1e9;for(int I=Q.Attack*7;I<Q.Attack*7+7;++I)if(Q.Fell[I]<=0)if(const double D=FMath::Abs(P::Distance(Q.At[I],Me)-90);D<Least){Least=D;To=I;}if(To<0)To=Q.Attack*7;Throw(To,.42,20);Q.Has=-1;Q.Phase=1;Q.Since=0;Q.NextPass=.9+FMath::FRand()*1.4;Q.Held=.7;}
    }
    else if(Q.Phase==3){Q.Ball=V(Q.At[Q.Hero].X+14,Q.At[Q.Hero].Y+Way*16,Grass+10);if(Q.Since>5.2){const int Next=1-Q.Attack;Kickoff(Next);}}
    if(Q.Flies>0)
    {
        Q.Flown+=Dt;const double T=FMath::Min(1.,Q.Flown/Q.Flies);const V End(Q.At[Q.To].X,Q.At[Q.To].Y,Grass+88);Q.Ball=FMath::Lerp(Q.From,End,T)+V(0,0,4*Q.High*T*(1-T));Q.Spin+=Dt*900;if(T>=1){Q.Flies=0;Q.Has=Q.To;Q.Since=0;Q.NextPass=1.+FMath::FRand()*1.6;Q.Held=FMath::Max(Q.Held,.35);}
    }
    // Where everybody wants to be.
    const P Ball(Q.Ball.X,Q.Ball.Y);for(int I=0;I<14;++I)
    {
        const int T=I/7,K=I%7;const double Mine=T?-1:1;P To=Q.Goal[I];double Fast=150;
        if(Q.Phase==1||Q.Phase==2)
        {
            Fast=212;const double Wide=(K-3)*66.;
            if(T==Q.Attack)
            {
                if(I==Q.Has&&Rush){const double Far=FMath::Max(0.,TryLine+24-Q.At[I].Y*Mine);To=P(Q.At[I].X*.96,Mine*(TryLine+90));Fast=FMath::Clamp(Far/FMath::Max(.2,Left),110.,520.);}
                else if(I==Q.Has&&Q.Phase==1){P Away(0,0);for(int J=(1-T)*7;J<(1-T)*7+7;++J){const P D=Q.At[I]-Q.At[J];const double L=D.Size();if(L<130&&L>1&&(Q.At[J].Y-Q.At[I].Y)*Mine>-20)Away+=D/L*(130-L)/60;}To=Q.At[I]+P(FMath::Clamp(Away.X*70,-90.,90.)-Q.At[I].X*.12,Mine*120);Fast=226;}
                else {To=P(FMath::Clamp(Ball.X*.55+Wide,-HalfX+16,HalfX-16),Ball.Y-Mine*(30+30*FMath::Abs(K-3)*.8));if(Q.Phase==2&&P::Distance(Q.At[I],Ball)<120&&K%3==0)To=Ball-P((K-3)*9,Mine*24);}
            }
            else
            {
                To=P(FMath::Clamp(Ball.X*.6+Wide*.94,-HalfX+16,HalfX-16),FMath::Clamp(Ball.Y-Mine*(92+16*(K%2)),-TryLine-20,TryLine+20));Fast=196;int Closer=0;for(int J=T*7;J<T*7+7;++J)if(J!=I&&Q.Fell[J]<=0&&P::DistSquared(Q.At[J],Ball)<P::DistSquared(Q.At[I],Ball))++Closer;
                if(Q.Phase==1&&Q.Has>=0&&Closer<2){To=Ball+P(0,-Mine*4)+(Closer?P((K%2?22:-22),0):P(0,0));Fast=Rush?120:218;}else if(Q.Phase==2&&Closer<2)To=Ball+P((K-3)*10,-Mine*34);
            }
        }
        else if(Q.Phase==3){if(T==Q.Attack){To=I==Q.Hero?Q.At[I]:Q.At[Q.Hero]+P(FMath::Cos(K*.9)*42,FMath::Sin(K*.9)*42);Fast=190;}else {To=P((K-3)*58,-Mine*(TryLine-30));Fast=70;}}
        else if(Q.Phase==9)To=Q.At[I];
        if(Q.Fell[I]>0)Fast=0;
        P Want=To-Q.At[I];const double L=Want.Size();Want=L>1?Want/L*FMath::Min(Fast,L*4.5):P(0,0);for(int J=0;J<14;++J)if(J!=I){const P D=Q.At[I]-Q.At[J];const double R=D.SizeSquared();if(R<30*30&&R>.01)Want+=D/FMath::Sqrt(R)*46;}
        Q.Go[I]+=(Want-Q.Go[I])*FMath::Min(1.,Dt*(Fast>0?5.5:9.));Q.At[I]+=Q.Go[I]*Dt;Q.At[I].X=FMath::Clamp(Q.At[I].X,-HalfX-8,HalfX+8);Q.At[I].Y=FMath::Clamp(Q.At[I].Y,-HalfY+4,HalfY-4);Q.Step[I]+=Q.Go[I].Size()*Dt;
        const P Look0=Q.Go[I].Size()>26?Q.Go[I]:Ball-Q.At[I];if(Look0.SizeSquared()>1){const double Goal=FMath::RadiansToDegrees(FMath::Atan2(Look0.Y,Look0.X));Q.Turn[I]+=FMath::FindDeltaAngleDegrees(Q.Turn[I],Goal)*FMath::Min(1.,Dt*9);}
    }
    if(Q.Phase==1&&Q.Has>=0){const FRotator R(0,Q.Turn[Q.Has],0);const V O=R.RotateVector(V(17,6,0));Q.Ball=V(Q.At[Q.Has].X+O.X,Q.At[Q.Has].Y+O.Y,Grass+84);Q.Spin=0;}(void)Time;
}
void UIslandSights::Players(AIslandCaptain& Captain,double Time,double Dt)
{
    const auto& G=Captain.Game;const auto& T=G.S.Team;if(!Game||FVector::Dist2D(Field.GetLocation(),Captain.LookAt)>Captain.LensReach*1.05+700){if(Oval&&Oval->IsVisible())Oval->SetVisibility(false);return;}
    auto& Q=Ruck;const double M=G.S.Minute+Captain.ClockDelta;auto Ground=[&](P At,double Up=Grass){return Field.TransformPosition(V(At.X,At.Y,Up));};const double Turned=Field.Rotator().Yaw;const C Ours=Dyes[0]?Dyes[0]:Jersey(Clay::Kit::Flying());
    auto Dressed=[&](int I)
    {
        // Ours have the faces of the squad, theirs come from the ship.
        const int Side=I/7,K=I%7;Folk::FLook L;const FTIPerson* Who=nullptr;if(!Side&&T.Squad.IsValidIndex(K))for(const auto& Land:G.S.Lands)if((Who=Land.Person(T.Squad[K].Person))!=nullptr)break;if(Who)L=Folk::LookOf(*Who,-3);else {static constexpr int Kinds[]={Student,Surfer,Worker,Angler};L=Clay::Fleet::Cast(Kinds[(K+Side)%4],Side*400+K*29+7+FMath::Max(0,T.Round)*50,0);}
        Fest::Compete(L,Side?Dyes[1]:Ours,100+K+1);L.Shoe=Folk::EShoe::Sneaker;L[Folk::Shoe]=0x27323c;L[Folk::Low]=Side?Clay::Shade(Dyes[1],.55):0x27323c;L.Stoop=0;L.Tall=FMath::Clamp(L.Tall,.94f,1.1f);return L;
    };
    if(!Oval){Clay::Batch B;OvalBall(B);Oval=NewObject<UStaticMeshComponent>(Scene());Oval->SetMobility(EComponentMobility::Movable);Oval->SetupAttachment(Scene()->GetRootComponent());Oval->SetCollisionEnabled(ECollisionEnabled::NoCollision);Oval->SetGenerateOverlapEvents(false);Oval->SetStaticMesh(Clay::MakeStaticMesh(this,B,Scene()->Base));Oval->RegisterComponent();}
    FTransform Ball(FRotator(Q.Spin,40,0),Q.Ball);
    if(Game==3)
    {
        // Laps in pairs first, then up and down the grass in a line while the ball goes from hand to hand.
        const bool Evening0=M>12*60;const double From=Evening0?18*60:7*60,Until=Evening0?20*60:9*60+20,Laps=From+(Until-From)*.42,In=Ease(0,6,M-From)*(1-Ease(Until-6,Until,M));const int N=FMath::Min(7,T.Squad.Num()?T.Squad.Num():7);const double Beat=Time*1.25;const int Pass=FMath::FloorToInt(Beat),Leg=Pass%12,Has=Leg<6?Leg:12-Leg,Next=Leg<6?Leg+1:11-Leg;
        for(int I=0;I<N;++I)
        {
            if(T.Squad.IsValidIndex(I)&&T.Squad[I].Hurt>0)continue;auto L=Dressed(I);P At,Go;double Fast=0;
            if(M<Laps){const double Wx=HalfX-34+(I%2)*36.,Wy=HalfY-40+(I%2)*36.,Long=4*(Wx+Wy);double S=FMath::Fmod(Time*138-(I/2)*92+Long*50,Long);auto Side=[&](double A){A=FMath::Fmod(A+Long,Long);return A<2*Wy?P(Wx,-Wy+A):A<2*Wy+2*Wx?P(Wx-(A-2*Wy),Wy):A<4*Wy+2*Wx?P(-Wx,Wy-(A-2*Wy-2*Wx)):P(-Wx+(A-4*Wy-2*Wx),-Wy);};At=(Side(S-34)+Side(S)+Side(S+34))/3;Go=Side(S+34)-Side(S-34);Fast=138;}
            else {constexpr double Lap=13.;const double U=FMath::Fmod(Time,Lap*2),F=U<Lap?Ease(0,Lap-2.2,U):1-Ease(Lap,Lap*2-2.2,U);const double D=U<Lap?1:-1;Fast=(U<Lap?U<Lap-2.2:U<Lap*2-2.2)?96:0;At=P((I-3)*66,FMath::Lerp(-300.,300.,F)-D*FMath::Abs(I-Has)*13);Go=P(0,D);}
            const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Go.Y,Go.X));FPose Pose=Fast>0?Folk::Walk(Time*(Fast>120?1.9:1.55)+I*.31,Fast>120?380:230,.4):Folk::Act(I%2?EAct::Stretch:EAct::Clap,Time,I);if(M>=Laps&&Fast>0){const double Give=I==Has?1-FMath::Frac(Beat):I==Next?FMath::Frac(Beat):.25;const double Aside=(Next>Has?1:-1)*(I==Has?1:-1);Clay::Fleet::Hands(Pose,L,V(24,-13+Aside*8,84+10*Give),V(24,13+Aside*8,84+10*Give));Pose[Folk::HeadYaw]=float(FMath::Clamp((Has-I)*14.,-40.,40.));}
            if(In>.01)Scene()->Crowd->Show(UIslandCrowd::Extra(42,I),L,Pose,FTransform(FRotator(0,Turned+Yaw,0),Ground(At),V(In)));
            if(M>=Laps){const double B=FMath::Frac(Beat);if(I==Has)Q.From=V(At.X+(Next>Has?16:-16),At.Y+(Go.Y>0?20:-20),Grass+88);if(I==Next)Ball.SetLocation(FMath::Lerp(Q.From,V(At.X,At.Y+(Go.Y>0?20:-20),Grass+88),Ease(.25,1.,B))+V(0,0,4*24*Ease(.25,1.,B)*(1-Ease(.25,1.,B))));}
        }
        if(M<Laps)Ball=FTransform(FRotator(0,30,0),V(HalfX+18,40,Grass+10));
        {auto L=Clay::Fleet::Cast(Worker,G.S.Team.Coach?771:772,0);L.Hat=Folk::EHat::Cap;L[Folk::Hat]=Ours;L.Top=Folk::ETop::Jacket;L[Folk::Top]=Ours;L.Bag=Folk::EBag::None;auto Pose=Folk::Act(Fest::Pick(T.Coach?std::initializer_list<EAct>{EAct::Point,EAct::Clap,EAct::Check,EAct::Cheer}:std::initializer_list<EAct>{EAct::Check,EAct::Clap,EAct::LookAround},3,Time,5),Time,3);if(In>.01)Scene()->Crowd->Show(UIslandCrowd::Extra(42,20),L,Pose,FTransform(FRotator(0,Turned+180,0),Ground(P(HalfX+16,0)),V(In)));}
    }
    else
    {
        if(Game==1)
        {
            // First half from two to half past three, second from four to five
            const auto& R=T.Match;const bool Known=R.Day==G.S.Day&&R.Half>0;int Due=-1,Key=0;double Left=99;const double Each=Captain.Speed>0?Captain.Duration/60./Captain.Speed:1e6;
            if(Known)for(const auto& One:R.Scores)
            {
                const int Name=R.Day*100+One.Minute;if(Name<=Q.Told)continue;
                const double At=One.Minute<=HalfLong?KickOff+(One.Minute-.1)*90./HalfLong:16*60+(One.Minute-HalfLong-.1)*60./HalfLong,In=(At-M)*Each;
                if(In<-6){Q.Told=Name;continue;}
                Due=One.Ours?0:1;Left=FMath::Max(.05,In);Key=Name;break;
            }
            const int Was=Q.Phase;Run(FMath::Min(.05,Dt),Time,Due,Left,!Known);if(Due>=0&&Was!=3&&Q.Phase==3&&Q.Attack==Due)Q.Told=Key;
        }
        const bool Done=Game==2&&(M>=LastWhistle||!MatchToday(G));const auto& R=T.Match;const FIntPoint Sum=ScoreOf(R);const bool Won=R.Day==G.S.Day&&R.Half>=2&&Sum.X>Sum.Y;const double Gone=Game==2?(Done?1-Ease((Ended>0?Ended:LastWhistle)+10,(Ended>0?Ended:LastWhistle)+15,M):Ease(KickOff-14,KickOff-11,M)):1;
        for(int I=0;I<14;++I)
        {
            auto L=Dressed(I);const int Side=I/7,K=I%7;FPose Pose;P At=Q.At[I];double Yaw=Q.Turn[I];const double Fast=Q.Go[I].Size();
            if(Game==2)
            {
                // Before: a line in front of the main stand. After: they thank the people, or dance if there is a reason.
                At=P(Done?150:128,(Side?1:-1)*(34+K*40.));Yaw=0;Pose=Done?(Won&&!Side?Folk::Act(EAct::Cheer,Time+I*.3,I):Folk::Act(EAct::Clap,Time,I)):Folk::Act(EAct::Idle,Time,I);if(!Done&&!Side)Clay::Fleet::Hands(Pose,L,V(5,-30,74),V(17,-9,108));Q.At[I]=At;Q.Go[I]=P(0,0);
            }
            else if(Q.Fell[I]>0)
            {
                // Down on the grass, and up again before it is worth a photograph.
                const double Low=FMath::Min(1.,Q.Fell[I]*3.2);Pose=Folk::Act(EAct::Idle,Time,I);const double Pitch=78*Low;const FTransform Lie=FTransform(FRotator(-Pitch,Turned+Yaw,0),Ground(At,Grass+15*Low));Clay::Fleet::Hands(Pose,L,V(34,-22,96),V(34,22,96));Pose[Folk::HeadPitch]=float(-34*Low);Scene()->Crowd->Show(UIslandCrowd::Extra(42,I),L,Pose,Lie);continue;
            }
            else if(Q.Phase==3&&Side==Q.Attack)Pose=Folk::Act(I==Q.Hero?EAct::Cheer:K%2?EAct::Clap:EAct::Cheer,Time+I*.4,I);
            else if(Fast>30){const double Style=FMath::Clamp(Fast*2.05,120.,470.);Pose=Folk::Walk(Q.Step[I]/(Folk::StrideAt(Style,L.Legs).Length*.56)+I*.37,Style,.5);Pose[Folk::RibPitch]+=5;if(I==Q.Has){Clay::Fleet::Hands(Pose,L,V(24,-9,82),V(22,13,86));}else if(Side!=Q.Attack&&P::Distance(At,P(Q.Ball.X,Q.Ball.Y))<90)Clay::Fleet::Hands(Pose,L,V(34,-26,92),V(34,26,92));}
            else {Pose=Folk::Act(EAct::Idle,Time,I);if(Q.Phase==2&&P::Distance(At,P(Q.Ball.X,Q.Ball.Y))<60){Pose[Folk::RibPitch]=46;Pose[Folk::HipZ]-=12;Pose[Folk::HeadPitch]=-26;Clay::Fleet::Hands(Pose,L,V(38,-14,46),V(38,14,46));}else {Pose[Folk::RibPitch]=15;Pose[Folk::HipZ]-=5;Clay::Fleet::Hands(Pose,L,V(20,-20,66),V(20,20,66));}}
            if(Gone>.01)Scene()->Crowd->Show(UIslandCrowd::Extra(42,I),L,Pose,FTransform(FRotator(0,Turned+Yaw,0),Ground(At),V(Gone)));
        }
        // The referee keeps up as well as possible.
        const P To(FMath::Clamp(Q.Ball.X-120.,-HalfX+10,HalfX-10),FMath::Clamp(Q.Ball.Y*.86,-HalfY+20,HalfY-20));const P Step=(To-Umpire)*FMath::Min(1.,Dt*1.5);Umpire+=Step;UmpireGone+=Step.Size();const double Fast=Dt>1e-4?Step.Size()/Dt:0;auto L=Clay::Fleet::Cast(Worker,93,0);Fest::Compete(L,0xf6e04c,-1);L.Shoe=Folk::EShoe::Sneaker;L[Folk::Low]=0x1f262d;const P Eye=P(Q.Ball.X,Q.Ball.Y)-Umpire;
        FPose Pose=Fast>34?Folk::Walk(UmpireGone/72,FMath::Clamp(Fast*2.,120.,360.),.3):Folk::Act(Q.Phase==3&&Q.Since<2.4?EAct::Cheer:EAct::Idle,Time,5);if(Gone>.01)Scene()->Crowd->Show(UIslandCrowd::Extra(42,21),L,Pose,FTransform(FRotator(0,Turned+FMath::RadiansToDegrees(FMath::Atan2(Eye.Y,Eye.X)),0),Ground(Umpire),V(Gone)));
        if(Game==2)Ball=FTransform(FRotator(0,30,0),V(0,0,Grass+10));
        // And those who swing the flags behind the posts.
        for(int I=0;I<4;++I)if(!Flagger[I].GetLocation().IsNearlyZero()&&Crowded){auto F=Fan(I<2?I*4:10+I%2,Dyes[0],Dyes[1]);auto Swing=Folk::Act(EAct::Idle,Time,I);const double W=FMath::Sin(Time*(Captain.Subtle?.8:1.9)+(I/2)*1.7+(I%2?1:-1));Clay::Fleet::Hands(Swing,F,V(27,-7+W*5,88),V(27,6-W*4,112));Swing[Folk::RibRoll]=float(W*6);Swing[Folk::Mirth]=1;Swing[Folk::Talking]=.6f;Scene()->Crowd->Show(UIslandCrowd::Extra(42,30+I),F,Swing,Flagger[I]);}
    }
    Oval->SetWorldTransform(Ball*Field);if(!Oval->IsVisible())Oval->SetVisibility(true);
}
// ---------------------------------------------------------------- light in the air, like at the fairs
void UIslandSights::Glare(const FVector& At,double R,uint32 K,double Power)
{
    const C Tint=Clay::Mix(0x000000,K,FMath::Min(1.,Power));constexpr int N=10;const int J=Air.Pos.Num();const V Q=At-Sight*12;Air.Vertex(Q,V::UpVector,Tint,P(.03,0));for(int I=0;I<N;++I){const double T=I*2*PI/N;Air.Vertex(Q+Beside*R*FMath::Cos(T)+Above*R*FMath::Sin(T),V::UpVector,Tint,P(1,0));}for(int I=0;I<N;++I)Air.TriangleIndex(J,J+1+I,J+1+(I+1)%N);
}
void UIslandSights::Beam(const FVector& From,const FVector& To,double Thin,double Thick,uint32 K,double Power)
{
    const V Dir=(To-From).GetSafeNormal();V Side=V::CrossProduct(Dir,Sight).GetSafeNormal();if(Side.IsNearlyZero())Side=V::RightVector;int Was=0;const C Tint=Clay::Mix(0x000000,K,FMath::Min(1.,Power));
    for(int I=0;I<=6;++I){const double A=I/6.;const int First=Air.Pos.Num();for(int R=-1;R<=1;++R)Air.Vertex(FMath::Lerp(From,To,A)+Side*R*FMath::Lerp(Thin,Thick,A),V::UpVector,Tint,P(.02+A*.94,R));if(I)for(int R=0;R<2;++R){Air.TriangleIndex(Was+R,Was+R+1,First+R+1);Air.TriangleIndex(Was+R,First+R+1,First+R);}Was=First;}
}
void UIslandSights::DrawAir()
{
    const bool Lit=Air.Pos.Num()>0;if(Lit&&!Halo){Halo=Scene()->MakeLayer(TEXT("SightLight"));Halo->SetCastShadow(false);Halo->SetTranslucentSortPriority(3);auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Beam.M_Beam"));HaloPaint=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),this);HaloPaint->SetScalarParameterValue(TEXT("Amount"),1.8f);}
    if(Lit)Air.Bake(Halo,HaloPaint,0,false);if(Halo&&Halo->IsVisible()!=Lit)Halo->SetVisibility(Lit);
}
