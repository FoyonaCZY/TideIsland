#include "HarborIntro.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "CoastalScene.h"
#include "HarborGuide.h"
#include "HarborHUD.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandCompany.h"
#include "IslandCrowd.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "IslandModules.h"
#include "IslandMood.h"
#include "IslandRiders.h"
#include "IslandRival.h"
#include "IslandRoads.h"
#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "IslandStage.h"
#include "IslandTraffic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

// Everything here is a function of the seconds since the film began: where the ferry, the boss and the lens are, what hour the light
// shows, which line stands below. So any moment can be looked at on its own, and a skip only has to stop the clock.
using Tide::Clay::V;
using Tide::Clay::P;
using namespace Tide;
namespace Bay=Tide::Clay::GoldBay;
namespace Port=Tide::Clay::Harbour;
namespace Clips=Tide::Sound::Clips;

namespace
{
// ---------------------------------------------------------------- the clock

enum EFilmShot : int {AtSea,Streets,Chairs,Across,Ashore};
constexpr double Cuts[]={0,6.6,10.6,13.4,20.4};                 // when a shot begins. From the chairs across the water it is one move
constexpr double Alongside=1.7,StepOff=2.5;                     // in the last shot: the ferry lies still, the boss walks
constexpr double Bar=72;                                        // black above and below
struct FLine {double From,To;const TCHAR* Words;};
const FLine Lines0[]={{1.0,6.2,TEXT("南太平洋深处，有一座鲜为人知的岛国。")},{7.1,13.0,TEXT("%s，国民 24 人，昨日宣布独立。")},{14.1,19.9,TEXT("海峡对岸的金沙国，灯火彻夜通明。")},{24.0,28.4,TEXT("从今天起，你就是总统。")}};

struct FFilm
{
    bool On=false,Held=false,Mouse=true,Calm=false;             // Calm: reduced motion
    int Epoch=-1,Ticked=0,Take=0;double Morning=7,T=0,Was=0,Length=28,Beat=0,Foam=0;    // Beat: real seconds, for wind and wings. Foam: when the bow throws up the next bit. Length: until the boss has walked far enough. Morning: the hour the game begins
    double After=9,Dark=0;                                      // seconds since the film ended, and how dark it was then
    TArray<V> Way;TArray<double> Far;                           // off the boat, over the bridge, onto the island
    TWeakObjectPtr<UStaticMeshComponent> Seats;                 // two empty chairs on the beach
    Folk::FPose Pose;                                           // the boss, as drawn last
} Film;

int ShotAt(double T){int I=0;while(I+1<UE_ARRAY_COUNT(Cuts)&&T>=Cuts[I+1])++I;return I;}
double Soft3(double X){X=FMath::Clamp(X,0.,1.);return X*X*X*(X*(X*6-15)+10);}
double Rise(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
// The time a picture is taken from: with reduced motion every shot is one still.
double Still(double T)
{
    static constexpr double Best[]={6.1,9.4,11.9,18.4,24.35};return Film.Calm?Best[ShotAt(T)]:T;
}

// ---------------------------------------------------------------- where everything is

struct FPlace {FTransform Berth;double E=1,Sea=0;int Island=0;};
bool Where(const AIslandCaptain& C,FPlace& Out)
{
    if(!C.Scene||!C.Scene->Harbour)return false;
    const auto& Plan=C.Scene->Harbour->Now;Out.Berth=Plan.Berth.Frame();Out.E=Plan.Side;Out.Sea=C.Scene->WaterHeight;Out.Island=C.Game.S.Local;return true;
}
double ToGo(double T)                                           // cm the ferry still has to go
{
    if(T<Cuts[Streets])return 9700-455*T;
    const double S=T-Cuts[Ashore];return S<0?0:560*FMath::Square(FMath::Max(0.,1.-S/Alongside));
}
FTransform Hull(const FPlace& X,double T)                       // the ferry without the swell, bow at local -X
{
    const auto At=Port::Approach(X.E,ToGo(T));const V Q=X.Berth.TransformPosition(V(At.At.X,At.At.Y,0)),W=X.Berth.TransformVectorNoScale(V(At.Way.X,At.Way.Y,0));
    return FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(W.Y,W.X))+180,0),V(Q.X,Q.Y,X.Sea));
}
const V Bow(-545,0,112);
P ChairsAt(){return P(-6.86,5.02);}
constexpr double Across0=138.2;                                 // bearing of the resort from our western beach

// The walk in the last shot, stepped the same way at any frame rate. Lens follows it exactly like the camera of the game does.
struct FStep {double Gone=0,Pace=0,Phase=0;V Feet=V::ZeroVector,Lens=V::ZeroVector;double Yaw=0;};
V On(double S,double* Yaw=nullptr)
{
    const auto& W=Film.Way;const auto& F=Film.Far;if(W.Num()<2)return V::ZeroVector;
    S=FMath::Clamp(S,0.,F.Last());int I=0;while(I+2<F.Num()&&F[I+1]<S)++I;
    if(Yaw){const V D=W[FMath::Min(I+2,W.Num()-1)]-W[FMath::Max(0,I-1)];*Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));}
    return FMath::Lerp(W[I],W[I+1],(S-F[I])/FMath::Max(1.,F[I+1]-F[I]));
}
FStep StepAt(double S)                                          // S: seconds into the last shot
{
    static double Last=-1;static int Of=-1;static FStep Known;if(S==Last&&Of==Film.Take)return Known;   // lens, boss and footsteps ask for the same moment
    FStep X;X.Feet=On(0,&X.Yaw);X.Lens=X.Feet;constexpr double Dt=1/120.;
    for(double Q=StepOff;Q<S;Q+=Dt)
    {
        // Down the ramp, a moment to take it in, and then off to work.
        const double D=FMath::Min(Dt,S-Q),Since=Q-StepOff,Want=Since<.58?300:Since<1.75?0:Since<2.6?330:715;X.Pace+=(Want-X.Pace)*(1-FMath::Exp(-D*(Want>400?2.1:6.)));
        X.Gone+=X.Pace*D;X.Phase+=X.Pace*D/Folk::StrideAt(X.Pace).Length;X.Feet=On(X.Gone);X.Lens+=(X.Feet-X.Lens)*(1-FMath::Exp(-D*9));
    }
    On(X.Gone,&X.Yaw);Last=S;Of=Film.Take;Known=X;return X;
}

// ---------------------------------------------------------------- the lens

struct FShotView {V Eye=V::ZeroVector,At=V::ZeroVector;double Fov=36,Focus=0;}; // Focus: how far the lens is set, 0 up to At. The haze begins behind it
V Toward(const V& Eye,const V& A,const V& B,double K){const double L=FMath::Lerp(V::Dist(Eye,A),V::Dist(Eye,B),K);return Eye+FMath::Lerp((A-Eye).GetSafeNormal(),(B-Eye).GetSafeNormal(),K).GetSafeNormal()*L;}
FShotView LensAt(const AIslandCaptain& C,const FPlace& X,double T)
{
    FShotView Out;const int Shot=ShotAt(T);const double S=T-Cuts[Shot];const FTransform Home=Bay::Frame();
    switch(Shot)
    {
    case AtSea:
    {
        // Around the boss at the bow, from the face to over the shoulder. There lies the island.
        const FTransform Ship=Hull(X,T);const double K=FMath::Lerp(S/6.6,Soft3((S-.2)/5.3),.72),Turn=FMath::DegreesToRadians(FMath::Lerp(17.,141.,K)),R=FMath::Lerp(1210.,570.,Soft3((S-.2)/5.5));
        Out.Eye=Ship.TransformPosition(Bow+V(-FMath::Cos(Turn)*R,-FMath::Sin(Turn)*R,FMath::Lerp(48.,218.,Soft3((S-.4)/5.8))));
        const FRotator Boss=(Ship.TransformPosition(Bow+V(0,0,FMath::Lerp(34.,84.,Rise(.8,3.,S))))-Out.Eye).Rotation();Out.At=Out.Eye+FRotator(FMath::Lerp(Boss.Pitch,-3.0,Rise(1.8,5.8,S)),Boss.Yaw+17.*Rise(1.,4.6,S),0).Vector()*6000;Out.Fov=FMath::Lerp(40.,45.,Rise(2.4,5.2,S));Out.Focus=FMath::Lerp(5000.,12000.,Rise(1.,5.,S));
        break;
    }
    case Streets:
        Out.Eye=V(FMath::Lerp(-.12,-.02,S/4.)*Unit,FMath::Lerp(-3.12,-1.92,S/4.)*Unit,FMath::Lerp(322.,232.,S/4.));Out.At=V(FMath::Lerp(.06,-.02,S/4.)*Unit,1.9*Unit,FMath::Lerp(196.,186.,S/4.));Out.Fov=38;Out.Focus=2600;break;
    case Chairs:case Across:
    {
        // Past the chairs, out over the water, along the beach on the other side. One move, two blends.
        const double Q=T-Cuts[Chairs],Go=Soft3((Q-2.45)/2.9),Turn=FMath::DegreesToRadians(Across0);const P Seat=ChairsAt();const V Ahead(FMath::Cos(Turn),FMath::Sin(Turn),0);
        const V Near=V(Seat.X*Unit,Seat.Y*Unit,176)-Ahead*(800-46*Q);
        const double L=Q-5.1,In=FMath::Clamp(L/4.9,-.12,1.1),Close=FMath::Lerp(In,Rise(0,1,In),.55);const V Far=Home.TransformPosition(V(FMath::Lerp(-9300.,-4000.,Close),FMath::Lerp(-5600.,-3200.,Close),FMath::Lerp(760.,470.,Close)));
        Out.Eye=FMath::Lerp(Near,Far,Go)+V(0,0,1500*FMath::Sin(Go*PI)*(1-Go*.3));
        const V Low=Home.TransformPosition(V(3000,-700,-2700)),High=Home.TransformPosition(V(4600,FMath::Lerp(-1300.,-250.,Close),FMath::Lerp(3000.,2400.,Close)));Out.At=Toward(Out.Eye,Low,High,Go);
        Out.Fov=FMath::Lerp(43.,FMath::Lerp(58.,52.,Close),Rise(.15,.9,Go));Out.Focus=FMath::Lerp(22000.,14000.,Rise(.5,1.,Go));break;
    }
    default:
    {
        // The ferry slides past the lens and comes alongside, the boss walks onto the island, and the lens falls in behind.
        const FStep Now=StepAt(S);const double End=Film.Length-Cuts[Ashore],K=Soft3((S-3.7)/(End-3.7)),Come=Rise(0,2.6,S);
        const V Eye0=X.Berth.TransformPosition(V(FMath::Lerp(-450.,-548.,Come),X.E*FMath::Lerp(1330.,790.,Come),FMath::Lerp(300.,190.,Come)+260*Rise(3.5,5.2,S))),At0=X.Berth.TransformPosition(V(FMath::Lerp(-700.,-560.,Rise(1.,4.,S)),X.E*(-30),FMath::Lerp(190.,142.,Come)));
        const P Cam(Now.Lens.X/Unit,Now.Lens.Y/Unit);const V AtF=WorldAt(X.Island,Cam,85);const double Reach=2300*FMath::Tan(FMath::DegreesToRadians(27.5))/FMath::Tan(FMath::DegreesToRadians(18.));
        const V EyeF=AtF-FRotator(-21,C.Game.S.Camera-64,0).Vector()*Reach;
        Out.Eye=FMath::Lerp(Eye0,EyeF,K);Out.At=FMath::Lerp(At0,AtF,Soft3((S-3.3)/(End-3.6)));Out.Fov=FMath::Lerp(42.,36.,K);if(K>=1)Out.At=AtF;break;
    }
    }
    return Out;
}

// ---------------------------------------------------------------- props and people

void SetChairs(AIslandCaptain& C,bool On)
{
    auto* Seats=Film.Seats.Get();
    if(!On){if(Seats)Seats->DestroyComponent();Film.Seats.Reset();return;}
    if(Seats||!C.Scene)return;
    Clay::Batch M;const P At=ChairsAt();const auto& Land=Clay::Roads::Relief(C.Game.S.Local);auto On0=[&](double X,double Y){const V D=FRotator(0,Across0+180,0).RotateVector(V(X,Y,0));return V(X,Y,Land.At(At+P(D.X,D.Y)/Unit)-Land.At(At));}; // local -X looks out to sea
    {const Clay::Kit::FSpot Spot(M,On0(0,-96),0,1.04);Clay::Kit::Lounger(M,V::ZeroVector,4,Clay::Kit::Teal,Clay::Kit::White);}{const Clay::Kit::FSpot Spot(M,On0(16,66),0,1.04);Clay::Kit::Lounger(M,V::ZeroVector,-6,Clay::Kit::Yellow,Clay::Kit::White);}
    Clay::Kit::Parasol(M,On0(20,-206),112,232,Clay::Kit::Coral,Clay::Kit::White,-6);M.Occlude(.7,-1.e5);
    Seats=NewObject<UStaticMeshComponent>(C.Scene);Seats->SetMobility(EComponentMobility::Movable);Seats->SetupAttachment(C.Scene->GetRootComponent());Seats->SetCollisionEnabled(ECollisionEnabled::NoCollision);Seats->SetCanEverAffectNavigation(false);Seats->SetGenerateOverlapEvents(false);
    Seats->SetStaticMesh(Clay::MakeStaticMesh(C.Scene,M,C.Scene->Base));Seats->RegisterComponent();Seats->SetWorldTransform(FTransform(FRotator(0,Across0+180,0),Land.World(At,3)));Film.Seats=Seats;
}
void PlanWalk(const AIslandCaptain& C,const FPlace& X)
{
    // From the side deck down the ramp, over the landing stage and the bridge, and a few steps along the shore, where the usual walk takes over.
    const auto& Land=Clay::Roads::Relief(X.Island);const double Pier=X.Sea+Port::PierTop;auto Q=[&](double A,double B,double Z){return X.Berth.TransformPosition(V(A,X.E*B,Z));};
    const auto& Plan=C.Scene->Harbour->Now;const double Gate=Plan.Gate;auto Shore=[&](double A,double B){const V At=Q(A,B,0);return Land.World(P(At.X,At.Y)/Unit,9);};
    const TArray<V> Knots={Q(Port::BerthX+186,-20,X.Sea+91),Q(-676,-20,X.Sea+69),Q(-560,-17,X.Sea+47),Q(-500,-11,Pier),Q(-376,0,Pier+4),Q(-60,0,FMath::Lerp(Pier+4,Shore(Gate+4,0).Z,.5)),Shore(Gate+4,0),Shore(Gate+130,36),Shore(Gate+250,118)};
    Film.Way.Reset();Film.Far.Reset();
    for(int I=0;I+1<Knots.Num();++I)for(int J=0;J<8;++J)
    {
        const V A=Knots[FMath::Max(0,I-1)],B=Knots[I],D=Knots[I+1],E=Knots[FMath::Min(Knots.Num()-1,I+2)];const double T=J/8.;V At=FMath::CubicInterp(B,(D-A)*.33,D,(E-B)*.33,T);At.Z=FMath::Lerp(B.Z,D.Z,T);Film.Way.Add(At);
    }
    Film.Way.Add(Knots.Last());double Sum=0;for(int I=0;I<Film.Way.Num();++I){if(I)Sum+=V::Dist(Film.Way[I],Film.Way[I-1]);Film.Far.Add(Sum);}
    double S=StepOff+1;while(S<12&&StepAt(S).Gone<Sum-2)S+=1/60.;Film.Length=Cuts[Ashore]+S;
}

// ---------------------------------------------------------------- start and end

void Quit(AIslandCaptain& C)
{
    Film.On=false;Film.After=0;SetChairs(C,false);C.ClockDelta=0;C.Hint=0;
    if(auto* World=C.GetWorld())if(auto* PC=World->GetFirstPlayerController())PC->bShowMouseCursor=Film.Mouse;
    if(!C.Scene)return;
    if(C.Scene->Fx)C.Scene->Fx->GullCount=-1;
    if(auto* Boats=C.Scene->Traffic.Get();Boats&&Boats->Voyage.On){auto& X=Boats->Voyage;X.Run=0;X.T=FMath::Max(3.,X.T);X.Over=true;}   // the ferry stays a while and leaves by itself
    if(C.Scene->Harbour&&C.Scene->Harbour->Rival){C.Scene->Harbour->Rival->Party=-1;C.Scene->Harbour->Rival->Clock=-1;}
}
void Open(AIslandCaptain& C,double T=0)
{
    FPlace X;if(!Where(C,X))return;
    const bool Mouse=Film.On?Film.Mouse:true;SetChairs(C,false);static int Takes=0;Film=FFilm();Film.Take=++Takes;Film.Morning=C.Game.S.Minute/60.;Film.On=true;Film.Calm=C.Subtle;Film.Epoch=C.Epoch;Film.T=Film.Was=T;Film.Mouse=Mouse;
    if(auto* World=C.GetWorld())if(auto* PC=World->GetFirstPlayerController()){if(!C.Demo)Film.Mouse=PC->bShowMouseCursor;PC->bShowMouseCursor=false;}
    PlanWalk(C,X);SetChairs(C,true);
    if(T>0&&C.Scene->Harbour->Rival)while(!C.Scene->Harbour->Rival->Close())C.Scene->Harbour->Rival->Approach();
}
}

namespace Harbor
{
bool FilmOn(const AIslandCaptain& C){return C.Page==EPage::Film;}
void FilmGrade(FMood& M)
{
    if(!Film.On)return;
    const double T=Still(Film.T),Open0=1-Rise(Cuts[Streets]-.02,Cuts[Streets],T),Beach=Rise(Cuts[Chairs]-.02,Cuts[Chairs],T)*(1-Rise(Cuts[Ashore]-.02,Cuts[Ashore],T)),Pier=Rise(Cuts[Ashore]-.02,Cuts[Ashore],T)*(1-Rise(Cuts[Ashore]+3,Film.Length-.6,T));
    const float Clear=float(FMath::Max(Open0,FMath::Max(Beach*.75,Pier*.35))),Rich=float(FMath::Max(Open0,FMath::Max(Pier*.4,.8*Beach*(1-Rise(Cuts[Chairs]+1.9,Cuts[Chairs]+2.9,T)))));
    const float Thick=M.Haze.A*(1-.72f*Clear);M.Haze=FMath::Lerp(M.Haze,FLinearColor(.66f,.85f,1.f,Thick),.55f*Rich);M.Haze.A=Thick;
    M.Sea=FMath::Lerp(M.Sea,FLinearColor(.74f,.92f,1.02f,M.Sea.A),Rich);M.Zenith=FMath::Lerp(M.Zenith,FLinearColor(.13f,.42f,.92f,M.Zenith.A),.6f*Rich);M.Gain.A+=.07f*Rich;M.Punch+=.10f*Rich;
}
double FilmShade()
{
    if(!Film.On)return -1;
    const double T=Still(Film.T);return T<Cuts[Streets]?7000:T<Cuts[Chairs]?-1:T<Cuts[Ashore]?FMath::Lerp(3200.,26000.,Rise(Cuts[Chairs]+2.8,Cuts[Chairs]+4.6,T)):-1;
}
double FilmParty(){const double T=Still(Film.T);return Film.On?Rise(Cuts[Chairs]+3.3,Cuts[Chairs]+5.2,T)*(1-Rise(Cuts[Ashore]-.5,Cuts[Ashore],T)):0;}
double FilmHour()
{
    if(!Film.On)return -1;
    const double T=Still(Film.T);if(T<Cuts[Streets])return 7.35+T*.012;if(T<Cuts[Chairs]+1.9||T>=Cuts[Ashore])return Film.Morning;
    // The whole day goes by while the lens leaves the beach. On the other side the lights come on.
    const double Q=T-Cuts[Chairs]-1.9;return FMath::Lerp(Film.Morning,18.05,Soft3(Q/2.2))+.70*Rise(2.2,7.6,Q);
}
void StartFilm(AIslandCaptain& C)
{
    static const bool Watched=FParse::Param(FCommandLine::Get(),TEXT("TideFilm"));
    FPlace X;if(C.Testing&&!Watched||C.Demo||C.Reviewing||!Where(C,X)){Arrive(C);return;}   // runs that check or measure the game begin with the walk, unless they want to see the film
    C.Show(EPage::Film);Open(C);if(!Film.On){C.Show(EPage::Play);Arrive(C);}
}
void EndFilm(AIslandCaptain& C)
{
    if(Film.On&&Film.T<.3)return;                               // still the click that started the game
    const bool Skipped=Film.On;Film.Dark=Skipped?1:0;Quit(C);C.Show(EPage::Play);Arrive(C);
    if(Skipped){const auto& S=C.Game.S;C.Cam=S.Player;C.LiveYaw=S.Camera-28.;C.LiveZoom=3300.;C.Angle=-28.;C.LiveFov=36.;C.LiveLift=85.;}
}
bool FilmView(const AIslandCaptain& C,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov)
{
    FPlace X;if(!Film.On||!Where(C,X))return false;
    const FShotView View=LensAt(C,X,Still(Film.T));const V D=View.At-View.Eye;const double Reach=View.Focus>0?View.Focus:D.Size();const V Q=View.Eye+D.GetSafeNormal()*Reach;const FRotator R=D.Rotation();
    Look=FVector2D(Q.X,Q.Y)/Unit;Yaw=R.Yaw;Pitch=R.Pitch;Fov=View.Fov;Zoom=Reach*FMath::Tan(FMath::DegreesToRadians(Fov*.5))/FMath::Tan(FMath::DegreesToRadians(27.5));Lift=Q.Z-WorldAt(X.Island,Look,0).Z;return true;
}
}

namespace
{
// From the beach the lens goes up by itself, see Harbor::Arrive.
void HandOver(AIslandCaptain& C){Film.Dark=0;Quit(C);C.Show(EPage::Play);Harbor::Arrive(C);}
void Noises(AIslandCaptain& C)
{
    auto* Ear=C.Audio.Get();if(!Ear||Film.Held)return;
    auto Past=[&](double T){return Film.Was<T&&Film.T>=T;};auto Two=[&](int Clip,double T,float Gain,float Pitch,float Pan){if(Past(T))Ear->Shoot(Clip,Gain,Pitch,0,Tide::Sound::EBus::Town,Pan,Pan,4200);};
    using namespace Clips;const double A=Cuts[Ashore],Q=Cuts[Chairs];
    Two(gull_0,1.7,.20f,1,.4f);Two(gull_2,4.3,.15f,1.03f,-.5f);Two(bird_1,7.6,.16f,1,.4f);Two(rooster,8.9,.07f,1,-.6f);
    Two(swish,Q+3.05,.34f,.52f,0);Two(cheer_0,Q+5.1,.26f,1,-.2f);Two(rise_0,Q+5.6,.10f,1,.3f);Two(burst_1,Q+6.5,.13f,.92f,.3f);Two(ooh_0,Q+6.8,.20f,1,.1f);Two(burst_2,Q+7.6,.10f,.9f,-.3f);Two(cheer_1,Q+8.3,.22f,1,.2f);
    Two(horn_long,A+.15,.36f,1,-.2f);Two(creak_1,A+Alongside,.18f,1,0);Two(box_heavy,A+StepOff-.25,.20f,.9f,0);
    // Steps: wood under the feet, then sand.
    if(Film.T>=A+StepOff){const double Was=StepAt(Film.Was-A).Phase*2;const FStep Now=StepAt(Film.T-A);if(FMath::FloorToInt(Now.Phase*2)!=FMath::FloorToInt(Was))Ear->Shoot(Ear->Any(Now.Gone<940?step_wood_0:step_sand_0,3),.13f,Ear->Vary(),0,Tide::Sound::EBus::Town);}
}
void Spray(AIslandCaptain& C,const FPlace& X,double T)          // she pushes a white moustache
{
    auto& F=Film;F.Foam=F.Beat+.045;const FTransform Ship=Hull(X,T);
    for(double E:{-1.,1.})
    {
        const double Dice=FMath::FRand();const V At=Ship.TransformPosition(V(-638+Dice*34,E*(9+Dice*13),0));const V Out=Ship.TransformVectorNoScale(V(-.55,E*1.,0));
        Fx::FMote M;M.Look=float(Fx::Foam+Fx::Flat);M.Life=float(1.25+Dice*.5);M.Tint=float(0xffffff);M.From=float(15+Dice*8);M.To=float(74+Dice*44);M.Speed=FVector3f(Out*(105+Dice*60));M.Drag=1.1f;M.Power=.85f;M.Spin=float(Dice*2-1);C.Scene->Fx->Throw(M,V(At.X,At.Y,X.Sea+9));
        if(Dice<.55){Fx::FMote Q;Q.Look=float(Fx::Puff+Fx::Loose);Q.Life=float(.5+Dice*.4);Q.Tint=float(0xffffff);Q.From=float(4+Dice*5);Q.To=float(13+Dice*12);Q.Speed=FVector3f(Out*(90+Dice*110)+V(0,0,150+Dice*150));Q.Weight=520;Q.Drag=.8f;Q.Power=.75f;C.Scene->Fx->Throw(Q,V(At.X,At.Y,X.Sea+12));}
    }
}
void Advance0(AIslandCaptain& C,double Dt)
{
    auto& F=Film;FPlace X;if(!Where(C,X))return;
    F.Calm=C.Subtle;F.Beat+=Dt;F.Was=F.T;if(!F.Held)F.T+=Dt;
    C.Hint=0;C.ClockDelta+=Dt*.8;
    const double T=Still(F.T);const int Shot=ShotAt(T);auto& S=*C.Scene;
    if(S.Traffic){auto& Boat=S.Traffic->Voyage;Boat.On=true;Boat.Run=ToGo(T);Boat.T=T<Cuts[Ashore]?0:FMath::Max(0.,T-Cuts[Ashore]-Alongside)*2.4;Boat.Aboard=0;}
    if(S.Fx)S.Fx->GullCount=Shot==AtSea||(Shot==Across&&T>Cuts[Across]+.6)?0:Shot==Ashore?5:3;
    if(auto* R=S.Harbour->Rival.Get()){if(T>.5||C.Subtle)R->Approach();R->Party=T>Cuts[Chairs]+2.7&&T<Cuts[Ashore]?1:-1;R->Clock=T>=Cuts[Chairs]&&T<Cuts[Ashore]?52+T:-1;}
    if(Shot==AtSea&&!C.Subtle&&S.Fx&&F.Beat>=F.Foam)Spray(C,X,T);
    Noises(C);
    if(F.T+Dt*.5>=F.Length){if(C.Subtle)Harbor::EndFilm(C);else HandOver(C);}
}

// ---------------------------------------------------------------- who is in the picture

void ShowBoss(AIslandCaptain& C,const FPlace& X,double T,double Time)
{
    auto& Crowd=*C.Scene->Crowd;auto& Body=C.Scene->Stage->Boss;const auto& Look=Body.Look;const int Shot=ShotAt(T);
    if(Shot==AtSea)
    {
        // Straps in both hands, hair in the wind, a look around and then only ahead.
        const auto* Ship=C.Scene->Traffic->Hull(TEXT("Ferry"));if(!Ship)return;
        Folk::FPose Q=Folk::Act(Folk::EAct::Idle,Time,5);const double Calm=Rise(1.6,3.4,T);
        Clay::Fleet::Hands(Q,Look,V(17,-17,97)*Look.Tall,V(17,17,97)*Look.Tall);
        Q[Folk::HeadYaw]=float(FMath::Lerp(22.,3.,Calm));Q[Folk::HeadPitch]=float(FMath::Lerp(-3.,-6.,Calm));Q[Folk::RibYaw]=float(FMath::Lerp(7.,0.,Calm));Q[Folk::Mirth]=.95f;Q[Folk::EyesHappy]=float(.25*(1-Calm));
        const double Gust=.75+.25*FMath::Sin(Time*1.7);Q[Folk::HairPitch]=float(-(13+5*FMath::Sin(Time*7.3)+3*FMath::Sin(Time*11.9))*Gust);Q[Folk::HairRoll]=float(6*FMath::Sin(Time*5.1)*Gust);Q[Folk::RibRoll]+=float(FMath::Sin(Time*.94)*1.4);
        Crowd.Show(Body.Key,Look,Q,FTransform(FRotator(0,180,0),Bow)*FTransform(Ship->GetRotation(),Ship->GetLocation()));return;
    }
    if(Shot!=Ashore){Crowd.Show(Body.Key,Look,Folk::FPose(),FTransform(V(0,0,-9000)));return;}
    const FStep Now=StepAt(T-Cuts[Ashore]);const double Quick=Now.Pace/Look.Tall,Go=Rise(12,85,Quick);
    Folk::FPose Q=Folk::Act(Folk::EAct::LookAround,Time,5);if(Go>0){Folk::FPose W=Folk::Walk(Now.Phase,Quick);W[Folk::Mirth]=.6f;Q.Blend(W,float(Go));}
    if(const double S=T-Cuts[Ashore],Rest=Rise(StepOff+.5,StepOff+.95,S)*(1-Rise(StepOff+1.55,StepOff+2.1,S));Rest>0)   // so this is it
    {
        Q[Folk::HeadYaw]=float(FMath::Lerp(double(Q[Folk::HeadYaw]),34.,Rest));Q[Folk::RibYaw]+=float(13*Rest);Q[Folk::HeadPitch]-=float(7*Rest);Q[Folk::Mirth]=.95f;Q[Folk::EyesHappy]=float(.3*Rest);
    }
    V Feet=Now.Feet;double Yaw=Now.Yaw;
    if(T<Cuts[Ashore]+Alongside+1.)                             // aboard until the ramp is down: goes along with the ship
    {
        const FTransform Ship=Hull(X,T),There=Hull(X,Cuts[Ashore]+Alongside);const FTransform Moved=FTransform(FRotator(0,Yaw,0),Feet)*There.Inverse()*Ship;Feet=Moved.GetLocation();Yaw=Moved.Rotator().Yaw;
    }
    Film.Pose=Q;Crowd.Show(Body.Key,Look,Q,FTransform(FRotator(0,Yaw,0),Feet));
}
void ShowGulls(AIslandCaptain& C,const FPlace& X,double T)
{
    if(ShotAt(T)!=AtSea||!C.Scene->Fx)return;
    // Four that keep up with the ship, each on a wandering place of its own.
    const FTransform Ship=Hull(X,T);static const V Spots[]={V(-930,-560,395),V(-1180,250,470),V(-690,520,360),V(-1520,-190,560)};const double B=Film.Beat;
    for(int I=0;I<4;++I)
    {
        const V Q=Spots[I]+V(FMath::Sin(B*.43+I*1.9)*120,FMath::Sin(B*.61+I*2.6)*95,FMath::Sin(B*.83+I*1.3)*46);const double Glide=FMath::Clamp(.5+.9*FMath::Sin(B*.9+I*2.2),.06,1.),Side=FMath::Cos(B*.61+I*2.6);
        C.Scene->Fx->Gull(Ship.TransformPosition(Q),FRotator(3*FMath::Cos(B*.83+I*1.3),Ship.Rotator().Yaw+180-Side*7,Side*15),B*(12.5+I)+I*2,Glide);
    }
}
void ShowNeighbours(AIslandCaptain& C,double T,double Time)
{
    if(ShotAt(T)!=Streets||!C.Scene->Stage)return;
    // A morning like any other. They stand in the picture only, the simulation has them where they are.
    auto& Stage=*C.Scene->Stage;TArray<const FTIPerson*> Free;for(const auto& R:C.Game.Here().People)if(R.Age>=18&&Stage.Residents.Contains(R.Id))Free.Add(&R);
    const auto& Land=Clay::Roads::Relief(C.Game.S.Local);const double S=T-Cuts[Streets];int Next=0;
    auto Put=[&](P At,double Yaw,Folk::EAct Act,double Up=9,double Pace=0)
    {
        if(!Free.IsValidIndex(Next))return;const auto& R=*Free[Next++];const auto& Look=Stage.Residents[R.Id].Look;Folk::FPose Q=Folk::Act(Act,Time,R.Id*7);
        if(Pace>0)Q=Folk::Walk(S*Pace/Look.Tall/Folk::StrideAt(Pace/Look.Tall,Look.Legs).Length+R.Id*.3,Pace/Look.Tall);C.Scene->Crowd->Show(UIslandCrowd::Resident(R.Id),Look,Q,FTransform(FRotator(0,Yaw,0),Land.World(At,Up)));
    };
    Put(P(.40,1.02),150,Folk::EAct::Sweep);Put(P(-.40,2.9-S*.19),-90,Folk::EAct::Idle,9,95);Put(P(.38,-.30),78,Folk::EAct::Chat);Put(P(.27,.06),-68,Folk::EAct::Laugh);Put(P(-1.02,-1.28),35,Folk::EAct::Hoe,6);
    // Nobody drives here, so the cat takes the middle of the road.
    if(C.Scene->Fx){const double Gone=S*52;C.Scene->Fx->Cat(Land.World(P(.27-Gone/Unit,.17+Gone*.12/Unit),2),173,Gone/52*9.6);}
}

// ---------------------------------------------------------------- on the screen

void Column(AHarborHUD& UI,AIslandCaptain& C,double T)
{
    // The chart: the first place stays on top, the others roll by until ours comes up.
    const double S=T-Cuts[Ashore];const TArray<int> Order=Chart(C.Game);const int Mine=Order.IndexOfByKey(-1);if(S<.35||Mine<0)return;
    constexpr double Row=37,Wide=292;const double X=UI.W-Wide-70,Top=UI.H*.5-205,Focus=Top+Row*9.6,Show=Rise(.35,.95,S)*(1-Rise(Film.Length-.75,Film.Length-.25,T));if(Show<=0)return;
    const double Roll=Soft3((S-1.15)/2.3),At=FMath::Lerp(9.,double(Mine),Roll),Lit=Rise(3.5,3.8,S),Slide=(1-Rise(.35,.95,S))*34;
    if(const int Now=FMath::RoundToInt(At);Now!=Film.Ticked){if(Film.Ticked&&!Film.Held)C.Sfx(SfxTick);Film.Ticked=Now;}
    UI.Opacity=Show;UI.Round(X+Slide,Top-Row*.5-8,Wide,Row*10.6+24,16,Harbor::Deep,.50);
    auto Entry=[&](int I,double Y,double Alpha,uint32 Tint,bool Bold){UI.Txt(FString::FromInt(I+1),X+Slide+54,Y,19,Tint,2,0,Alpha,true);UI.Txt(RivalName(Order[I]),X+Slide+72,Y,18,Tint,0,Wide-92,Alpha,Bold);};
    UI.Round(X+Slide+8,Top-Row*.5,Wide-16,Row,11,Harbor::Gold,.96);Entry(0,Top,1,0x3a2a08,true);
    for(int I=1;I<Mine;++I){const double Y=Focus+(I-At)*Row,Alpha=FMath::Clamp((Y-Top-Row*.72)/(Row*.8),0.,1.)*FMath::Clamp((Focus+Row*.75-Y)/(Row*.5),0.,1.);if(Alpha>.01)Entry(I,Y,Alpha*.86*(1-.35*Lit),Harbor::White,false);}
    const double Y=Focus+(Mine-At)*Row;
    if(Y<Focus+Row*.8)
    {
        const double Pop=1+.10*FMath::Sin(FMath::Clamp((S-3.5)/.5,0.,1.)*PI),W0=(Wide-16)*Pop,H0=(Row+4)*Pop,Near=FMath::Clamp((Focus+Row*.75-Y)/(Row*.5),0.,1.);
        if(Lit>0){UI.Shade(X+Slide+Wide*.5-W0*.5,Y-H0*.5,W0,H0,12,.4*Lit);UI.Round(X+Slide+Wide*.5-W0*.5,Y-H0*.5,W0,H0,12,Harbor::Jade,Lit);}
        Entry(Mine,Y,Near,Harbor::White,true);
        if(Lit>0)
        {
            const double Hop=C.Subtle?0:FMath::Abs(FMath::Sin((S-3.5)*4.2))*7*Lit,AX=X+Slide+Wide-38,AY=Y+3-Hop;
            for(int E:{-1,1})UI.Stroke(AX,AY-11,AX+E*8.5,AY-2,4.2,Harbor::White,Lit);UI.Stroke(AX,AY-10,AX,AY+8,4.2,Harbor::White,Lit);
        }
    }
    if(!Film.Held&&Film.Was<Cuts[Ashore]+3.5&&Film.T>=Cuts[Ashore]+3.5&&C.Subtle==false){static double Rung=-9;if(FMath::Abs(C.T-Rung)>1){Rung=C.T;C.Sfx(SfxGo);}}
    UI.Opacity=1;
}
double Black(const AIslandCaptain& C,double T)                  // how dark the picture is
{
    const double End=Film.Length,Slow=C.Subtle?.45:.22;double Dark=1-Rise(.05,C.Subtle?.6:1.1,T);
    for(int I=1;I<UE_ARRAY_COUNT(Cuts);++I)
    {
        if(I==Across&&!C.Subtle)continue;                       // one move, no cut
        const double Q=I==Chairs&&!C.Subtle?.14:Slow;Dark=FMath::Max(Dark,T<Cuts[I]?Rise(Cuts[I]-Q,Cuts[I]-.03,T):1-Rise(Cuts[I]+.03,Cuts[I]+Q*1.5,T));
    }
    if(C.Subtle)Dark=FMath::Max(Dark,Rise(End-.5,End-.05,T));
    return Dark;
}
void Words(AHarborHUD& UI,const AIslandCaptain& C,double T)
{
    const double Y=UI.H-Bar*.5-1;constexpr double Size=31,Gap=.05;
    for(const auto& L:Lines0)
    {
        if(T<L.From||T>L.To)continue;
        const FString Text=FString(L.Words).Replace(TEXT("%s"),*C.Game.S.Nation.Name);const double Gone=FMath::Min(L.To,Film.Length-.12),Out=1-Rise(Gone-.45,Gone,T),Wide=UI.Len(Text,Size,Gap,true);double X=(UI.W-Wide)*.5;
        for(int I=0;I<Text.Len();++I)
        {
            const FString One=Text.Mid(I,1);const double In=C.Subtle?Rise(0,.6,T-L.From):Rise(0,.34,T-L.From-I*.05);if(In>0)UI.Txt(One,X,Y+(1-In)*5,Size,Harbor::White,0,0,In*Out,true);
            X+=UI.Len(Text.Left(I+1),Size,Gap,true)-UI.Len(Text.Left(I),Size,Gap,true);
        }
    }
}
}
namespace Tide
{
struct FFilmModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Film");}
    void Tick(AIslandCaptain& C,float Dt)override
    {
        Film.After+=Dt;
        if(C.Page!=EPage::Film){if(Film.On)Quit(C);return;}
        if(!Film.On||Film.Epoch!=C.Epoch)Open(C);
        if(Film.On)Advance0(C,FMath::Min(Dt,.05f));
    }
    void Cast(AIslandCaptain& C,double Time)override
    {
        FPlace X;if(!Film.On||C.Page!=EPage::Film||!Where(C,X)||!C.Scene->Crowd||!C.Scene->Stage||!C.Scene->Traffic)return;
        const double T=Still(Film.T);ShowBoss(C,X,T,Time);ShowGulls(C,X,T);ShowNeighbours(C,T,Time);
    }
    bool Command(AIslandCaptain& C,FName Id,int A,int B)override
    {
#if TIDE_TOOLS
        if(Id==TEXT("FilmAt")){if(C.Page!=EPage::Film)C.Show(EPage::Film);Open(C,A+B*.01);return true;}
        if(Id==TEXT("FilmHold")){Film.Held=A!=0;return true;}
#endif
        return false;
    }
    bool Screen(AHarborHUD& UI,EPage Page)override
    {
        if(Page!=EPage::Film)return false;
        auto& C=*UI.Captain;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;const double T=Film.T,In=C.Subtle?1:Rise(0,.9,T)*(1-Rise(Film.Length-.85,Film.Length-.08,T));
        if(T>=Cuts[Ashore])Column(UI,C,Still(T)<T?FMath::Max(T,Still(T)):T);
        if(const double Dark=Black(C,T);Dark>.003)UI.Rect(0,0,UI.W,UI.H,0x000000,Dark);
        UI.Rect(0,-2,UI.W,Bar*In+2,0x000000);UI.Rect(0,UI.H-Bar*In,UI.W,Bar*In+2,0x000000);Words(UI,C,T);
        const double Y=UI.H-Bar*.5;UI.Opacity=In*Rise(.6,1.4,T);UI.Hotkey(UI.W-128,Y-11,38,TEXT("Esc"),false);UI.Txt(TEXT("跳过"),UI.W-80,Y,16,Harbor::White,0,0,.78);UI.Opacity=1;
        return true;
    }
    void Overlay(AHarborHUD& UI)override
    {
        if(Film.On||Film.After>.45||Film.Dark<=0)return;
        UI.Rect(0,0,UI.W,UI.H,0x000000,Film.Dark*(1-Rise(.05,.45,Film.After)));
    }
};
FModule& FilmModule()
{
    static FFilmModule Module;
    return Module;
}
}
