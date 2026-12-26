#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandRiders.h"
#include "IslandSound.h"
#include "TideIsland.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "ProceduralMeshComponent.h"

// What people at every kind of contest have in common: they follow it with their heads, jump up when it is good and hold their breath when it
// is not. And the switch to the programme of each festival. The festivals themselves have a file each, IslandFairSurf.cpp was the first.
namespace Tide::Fest
{
using namespace Folk;
int32 GWhyNot=0;
void FPlot::WhyNot(V World,double R,int Reason)const{static const TCHAR* Words[]={TEXT("water"),TEXT("a lot, a street, a path or a rock"),TEXT("a crown"),TEXT("something of the festival")};const V Q=Frame.InverseTransformPosition(V(World.X,World.Y,0));UE_LOG(LogTideIsland,Display,TEXT("FAIR no room for %.0f cm at %.0f,%.0f: %s"),R,Q.X,Q.Y,Words[Reason]);}
double FPlot::Edge(double Y)const{double A=-900,B=1500;for(int I=0;I<16;++I){const double X=(A+B)*.5;(Coast(0,Tile(X,Y))<0?A:B)=X;}return A;}
// ---------------------------------------------------------------- small helpers for poses
void HandAt(FPose& Q,int S,const V& To,double Elbow){const int J=S<0?HandLX:HandRX;const V D=To-V(1.5,S*30.5,66);Q.J[J]=float(D.X);Q.J[J+1]=float(S*D.Y);Q.J[J+2]=float(D.Z);Q.J[J+3]=float(Elbow);}
void PalmAt(FPose& Q,int S,double Pitch,double Roll){const int J=S<0?PalmLPitch:PalmRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=0;Q.J[J+3]=1;}
void FootAt(FPose& Q,int S,double X,double Y,double Z,double Pitch,double Yaw){const int J=S<0?FootLX:FootRX;Q.J[J]=float(X);Q.J[J+1]=float(Y);Q.J[J+2]=float(Z);Q.J[J+3]=float(Pitch);Q.J[J+4]=float(Yaw);}
void Follow(Fest::FTurn& X,const FAction& Day,double Much)
{
    const FVector D=Day.Eye-X.Feet;const double Off=FMath::Clamp(FMath::FindDeltaAngleDegrees(X.Yaw,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))),-92.,92.);
    X.Q[RibYaw]+=float(Off*.28*Much);X.Q[HeadYaw]=float(FMath::Lerp(double(X.Q[HeadYaw]),Off*.64,Much));X.Q[HeadPitch]-=float(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Day.Eye.Z-X.Feet.Z-130,FMath::Max(120.,D.Size2D()))),-14.,36.)*.62*Much);X.Q[HeadRoll]*=float(1-.6*Much);X.Q[GazeY]*=float(1-Much);
}
void Glasses(FPose& Q,const FLook& L)
{
    // Both hands go where the eyes are, whatever the body is doing.
    FSkeleton S;Solve(S,L,Q,FTransform(FQuat::Identity,FVector::ZeroVector,FVector(L.Tall)));auto Near0=[&](double Y){return V(Move(S.B[Skull],FVector3f(20.f,float(Y),139.f)));};
    Clay::Fleet::Hands(Q,L,Near0(-10),Near0(9));Q.Right=EHold::Binoculars;Q.Left=EHold::None;Q[ThingRPitch]=0;Q[ThingRYaw]=0;Q[FollowR]=0;Q[EyesClosed]=.2f;
}
void Compete(FLook& L,C Dye,int No)
{
    L.Top=ETop::Tee;L[ESlot::Top]=Dye;L[ESlot::Trim]=0xffffff;L.Low=ELow::Shorts;L[ESlot::Low]=0x27323c;L.Shoe=EShoe::Bare;L.Hat=EHat::None;L.Over=EOver::None;L.Wear=EWear::None;L.Bag=EBag::None;L.No=No;if(L.Hair==EHair::Long||L.Hair==EHair::Wavy)L.Hair=EHair::Ponytail;
}
// Warming up, five ways of it.
void Limber(FPose& Q,int Which,double Time)
{
    switch(((Which%5)+5)%5)
    {
    case 0:Q=Act(EAct::Stretch,Time,Which);break;
    case 1:{const double D=.5-.5*FMath::Cos(Time*2.3);Q=Act(EAct::Idle,Time,Which);Q[HipZ]=float(-34*D);Q[HipX]=float(-13*D);Q[RibPitch]=float(17*D);Q[HipPitch]=float(14*D);Q[KneesOut]=float(12*D);FootAt(Q,-1,0,9,0,0,14);FootAt(Q,1,0,9,0,0,14);for(int S:{-1,1})HandAt(Q,S,FMath::Lerp(V(6,S*31,70),V(40,S*13,116),D),10);break;}  // squats
    case 2:{Q=Act(EAct::Idle,Time,Which);FootAt(Q,-1,0,6);FootAt(Q,1,0,6);const double T=Time*3.1;for(int S:{-1,1}){HandAt(Q,S,V(14*FMath::Sin(T),S*(56-4*FMath::Cos(T)),112+15*FMath::Cos(T)),4);PalmAt(Q,S,96);}Q[HeadPitch]=-5;break;}   // circles with both arms
    case 3:{Q=Walk(Time*1.75,330,.35);Q[RibPitch]-=6;break;}                                                                                                                                              // running on the spot
    default:{const double S0=FMath::Sin(Time*1.15),Hold0=S0*FMath::Min(1.,1.5*FMath::Abs(S0));Q=Act(EAct::Idle,Time,Which);FootAt(Q,-1,0,12);FootAt(Q,1,0,12);Q[RibRoll]=float(27*Hold0);Q[HipRoll]=float(-5*Hold0);Q[HipY]=float(-6*Hold0);const int Up=Hold0>0?-1:1;const double A=FMath::Abs(Hold0);HandAt(Q,Up,FMath::Lerp(V(4,Up*32,72),V(6,Up*4,170),A),24);HandAt(Q,-Up,V(6,-Up*27,78),34);break;} // to the side
    }
}
// On a board: Lead is the side of the foot in front, 1 right, -1 left. Fold 0 upright .. 1 right down.
FPose SurfStance(int Lead,double Fold,double Time)
{
    FPose Q;const double Sway=FMath::Sin(Time*2.3)*1.5;Q[HipZ]=float(-9-27*Fold+Sway*.4);Q[HipX]=float(-4-11*Fold);Q[HipPitch]=float(8+19*Fold);Q[RibPitch]=float(8+18*Fold);Q[HipYaw]=float(Lead*14);Q[RibYaw]=float(Lead*20);Q[HeadYaw]=float(Lead*42);Q[HeadPitch]=float(-6-16*Fold);Q[KneesOut]=float(8+8*Fold);
    FootAt(Q,Lead,3,17,0,0,34);FootAt(Q,-Lead,-2,19,0,0,6);HandAt(Q,Lead,V(15,Lead*(60+Sway),97-10*Fold+Sway*2),12);PalmAt(Q,Lead,96,-10);HandAt(Q,-Lead,V(3,-Lead*(58-Sway),106-6*Fold-Sway*2),18);PalmAt(Q,-Lead,92,-14);Q[Mirth]=.8f;Q[HairPitch]=-12;return Q;
}
void PaddlePose(FPose& Q,double Time,double Much)
{
    // On the belly, arms going round.
    Q=FPose();const double Row=Time*6.4;Q[HeadPitch]=-52;Q[RibPitch]=-13;Q[Mirth]=.4f;Q[HairPitch]=20;
    for(int S:{-1,1}){const double A=Row+(S>0?PI:0),C0=FMath::Cos(A),S0=FMath::Sin(A);HandAt(Q,S,V(13+16*FMath::Max(0.,-S0)*Much,S*(27+4*FMath::Max(0.,S0)),116+40*C0*Much),20*FMath::Max(0.,S0));PalmAt(Q,S,20);FootAt(Q,S,0,0,0,40,4);}
}
void CarryBoard(FPose& Q){HandAt(Q,1,V(3,33,70),4);Q[PalmRPitch]=10;Q[PalmRRoll]=0;Q[PalmRYaw]=0;Q[GripR]=.4f;Q[ThingRPitch]=0;Q[ThingRRoll]=0;Q[ThingRYaw]=0;Q[FollowR]=0;Q.Right=EHold::Board;}

// ---------------------------------------------------------------- whoever watches, on a seat (High above 0) or standing
static void Spectate(Fest::FTurn& X,const Fest::FPart& A,const FAction& Day,int I,double Time)
{
    const double Own=Luck(I,5),K=X.L->Tall;const bool Sits=A.High>0,Busy=Day.On&&(Day.Cheer>.05||Day.Gasp>.05||Day.Hush>.3);
    const double Row=Day.Ola-A.Off*1.9,Ola=Gently(0,.3,Row)*(1-Gently(.5,.95,Row)),Up=FMath::Max(Gently(.22+.5*Own,.46+.5*Own,Day.Cheer),Ola),Shock=Own<.85?Day.Gasp:0;
    const EAct Does=Sits?(Busy?Pick({EAct::Sit,EAct::Sit,EAct::SitChat,EAct::Sit},I,Time,5):Pick({EAct::SitChat,EAct::SitSip,EAct::SitPhone,EAct::SitEat,EAct::Sit,EAct::SitChat},I,Time,7)):
        Busy?Pick({EAct::Point,EAct::Photo,EAct::Idle,EAct::Clap,EAct::Photo},I,Time,4.4):Pick({EAct::Chat,EAct::Listen,EAct::Phone,EAct::LookAround,EAct::Sip,EAct::Laugh},I,Time,6.5);
    X.Q=Act(Does,Time,I);if(Sits)Perch(X.Q,*X.L,A.High,Does);else if(Does==EAct::Chat||Does==EAct::Listen||Does==EAct::Laugh)X.Yaw+=I%2?38:-38;
    if(Busy||Day.Cheer>.05)Follow(X,Day,Does==EAct::SitPhone||Does==EAct::Phone?.3:.95);
    if(Up>.01)
    {
        // Everybody has their own way: both arms up, clapping, a fist in the air.
        FPose To=Act(Own<.32&&Ola<.1?EAct::Clap:EAct::Cheer,Time*(1.+.12*Own),I);To[HeadYaw]=X.Q[HeadYaw]*.7f;To[RibYaw]=X.Q[RibYaw]*.7f;if(Own>.72&&Ola<.1){HandAt(To,-1,V(12,-24,92),18);HandAt(To,1,V(13,24,168+9*FMath::Abs(FMath::Sin(Time*8+I))),14);}
        X.Q.Blend(To,float(Up));if(Sits)X.Feet+=FRotator(0,X.Yaw,0).RotateVector(V(FMath::Min(26.,A.High*.6)*Up,0,A.High<20?0:0));X.Q[Mirth]=1;
    }
    if(Shock>.01)
    {
        // Hands to the head.
        for(int S:{-1,1}){FPose To=X.Q;HandAt(To,S,V(9,S*17,157),40);PalmAt(To,S,168);const int J=S<0?HandLX:HandRX;for(int N=0;N<8;++N)X.Q.J[J+N]=FMath::Lerp(X.Q.J[J+N],To.J[J+N],float(Shock));}X.Q[BrowUp]=float(Shock);X.Q[Talking]=float(.9*Shock);X.Q[Mirth]=float(FMath::Lerp(double(X.Q[Mirth]),-.3,Shock));X.Q[EyesHappy]=0;X.Q[RibPitch]-=float(5*Shock);if(Shock>.4)X.Q.Left=X.Q.Right=EHold::None;
    }
    (void)K;
}
}

using namespace Tide;
using namespace Tide::Fest;
static double GFairShift=0;
#if TIDE_TOOLS
static FAutoConsoleVariableRef CFairWhy(TEXT("Tide.FairWhy"),GWhyNot,TEXT("Writes into the log which part of a festival found no room."));
#endif
void UIslandFair::Beats(double Time,double Long)
{
    auto& X=Action;const double T=(Time+GFairShift)/Long;const int N=FMath::FloorToInt(T);X.Long=Long;X.T=(T-N)*Long;if(N!=X.Round){X.Round=N;X.Told=0;}
}
void UIslandFair::Sound(int Clip,const FVector& At,float Gain,float Pitch,float Delay){if(auto* Ear=UIslandSound::Live();Ear&&Near)Ear->ShootAt(Clip,At,Gain,Pitch*Ear->Vary(.03f),Delay,Tide::Sound::EBus::Air);}
void UIslandFair::Direct2(AIslandCaptain& Captain,double Time,double Dt)
{
    Action.Cheer=Action.Gasp=Action.Hush=0;Action.Ola=-9;if(Now.Phase!=Open){Action.On=false;return;}
    switch(Now.Festival){case SurfCup:SurfDirect(Captain,Time);break;case IslandRun:RunDirect(Captain,Time);break;case NationalDay:NationDirect(Captain,Time);break;case CanoeRace:CanoeDirect(Captain,Time);break;case NewYear:YearDirect(Captain,Time);break;default:Action.On=false;break;}(void)Dt;
}
void UIslandFair::Live2(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    if(Now.Festival!=SurfCup||Now.Phase!=Open){if(Swell&&Swell->IsVisible())Swell->SetVisibility(false);}
    if(Near)
    {
        Live.Set(V::ZeroVector);
        for(const auto& X:Props)switch(X.Kind)
        {
        case PropHorn:Clay::Fair::AirHorn(Live,X.At,X.Turn.Yaw+180);break;
        case PropLens:Clay::Fair::LongLens(Live,X.At,X.Turn.Yaw,X.Turn.Pitch);break;
        case PropTrophy:Clay::Fair::Trophy(Live,X.At,X.Size,X.Tint);break;
        default:break;
        }
    }
    if(Now.Festival==SurfCup)SurfLive(Captain,Live,Time);if(Now.Festival==IslandRun)RunLive(Captain,Live,Time);if(Now.Festival==NationalDay)NationLive(Captain,Live,Time);if(Now.Festival==CanoeRace)CanoeLive(Captain,Live,Time);if(Now.Festival==NewYear)YearLive(Captain,Live,Time);
}
bool UIslandFair::Perform(AIslandCaptain& Captain,Fest::FPart& A,int I,Fest::FTurn& X,double Time,double Dt)
{
    (void)Dt;if(A.Duty==EDuty::Tier){if(Now.Festival==IslandRun)Spectate(X,A,RunWatch(A.At),I,Time);else Spectate(X,A,Action,I,Time);return true;}
    switch(Now.Festival){case SurfCup:return SurfTurn(Captain,A,I,X,Time);case IslandRun:return RunTurn(Captain,A,I,X,Time);case CanoeRace:return CanoeTurn(Captain,A,I,X,Time);case NewYear:return YearTurn(Captain,A,I,X,Time);default:return false;}
}
#if TIDE_TOOLS
// Tide.FairAt 20: the programme of the festival is 20 seconds into its round from now on. For pictures of one moment.
static FAutoConsoleCommandWithWorldAndArgs GFairAt(TEXT("Tide.FairAt"),TEXT("Winds the programme of the festival to this second of its round."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
{
    for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Fair&&Args.Num())GFairShift+=FCString::Atod(*Args[0])-It->Fair->Action.T;
}));
#endif
