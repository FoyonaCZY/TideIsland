#include "HarborSurf.h"
#include "CoastalScene.h"
#include "HarborFishing.h"
#include "HarborHUD.h"
#include "HarborParty.h"
#include "IslandAvatar.h"
#include "IslandBreaker.h"
#include "IslandBuildKit.h"
#include "IslandCrowd.h"
#include "IslandFestival.h"
#include "IslandFx.h"
#include "IslandGroup.h"
#include "IslandHarbour.h"
#include "IslandParty.h"
#include "IslandPose.h"
#include "IslandRiders.h"
#include "IslandShops.h"
#include "IslandSound.h"
#include "IslandVisitors.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "ProceduralMeshComponent.h"

using namespace Harbor;
using Tide::ESpill;
using Tide::FParty;
using Tide::FPartyNote;
using Tide::FSurfCue;
using Tide::FSurfGame;
using Tide::FSurfPart;
using Tide::Unit;

namespace
{
using V=FVector;
using P2=FVector2D;
namespace Folk=Tide::Folk;
using Tide::Clay::FBreaker;

struct FSurfTrack {double Along=0,High=0,Born=0,Power=0,Run=0;bool Gap=false;};    // where the board has been, on the water
// A sheet of water in the air: thrown off the board in a turn, or a ring around a splash. Every thread flies by itself, the paint tears holes into it.
struct FThread {V At,Fly;double Born=0,Run=0,Power=1,Life=.8;};
struct FSheet {TArray<FThread> Threads;bool Ring=false;double Seed=0;};
struct FSurfSet
{
    TWeakObjectPtr<ACoastalScene> Scene;TWeakObjectPtr<UProceduralMeshComponent> Sheet,Wet;TWeakObjectPtr<UMaterialInstanceDynamic> Paint;TWeakObjectPtr<UMaterialInterface> Froth;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Boards;         // the boss's first, then those of the others
    // The water: where he sits and waits, where the wave runs to, and which way he rides along it. World, cm
    P2 Seat=P2::ZeroVector,Fore=P2(1,0),Down=P2(0,1);double Side=1;bool Ready=false;
    P2 At=P2::ZeroVector;                                        // the crest beside him
    FBreaker Wave;double Clock=0,Breaks=0,Fading=0,LastAlong=0;int Before=-1;P2 Home=P2::ZeroVector,Drift=P2::ZeroVector;V Off=V::ZeroVector; // Home: where he waits for the first one. Off: what is left of a jump
    // The boss
    Folk::FPose Shown;bool Posed=false,Recast=false;FQuat Turned=FQuat::Identity;V Feet=V::ZeroVector,Deck=V::ZeroVector,Nose=V::ForwardVector,Belly=V::UpVector;double Bank=0,Swing=0,Press=0,LastAngle=0;
    // The lens
    V Eye=V::ZeroVector,Look=V::ZeroVector;double Fov=56,Round=24,Far=950,Shake=0;P2 Focus=P2::ZeroVector;double Up=1.3,Lift=.75,Hop=0;bool Cut=true;double Wipe=9;
    TArray<FSurfTrack> Tracks;TArray<FSheet> Sheets;double NextTrack=0,NextMist=0,NextSpray=0,NextThread=0;V Carry=V::ZeroVector;        // Carry: how the water itself moves here, cm/s
    // What the player reads
    int Told=-1,Splashes=9;double ToldAt=-9,CardsAt=-9,FellAt=-9,Got=0,GotShown=0,Pop=0,HintIn=0;FString Hint;FString Verdict;int Judge=0;
    bool KeyAim=false,ByMouse=false,Was=false;P2 Cursor=P2::ZeroVector;double Clicked=0;
    Tide::FSurfer Bot;
} Surf;
double Skill=.65;
double Ease(double Rate,double Dt){return 1-FMath::Exp(-Rate*Dt);}
double Deg(double R){return FMath::RadiansToDegrees(R);}
double Rad(double D){return FMath::DegreesToRadians(D);}
V Place3(const P2& A,double Z=0){return V(A.X,A.Y,Z);}
double SeaTop(const AIslandCaptain& P){return P.Scene?P.Scene->WaterHeight:0;}
bool Surfing(const AIslandCaptain& P){return P.IsPlaying&&P.Page==EPage::Festival&&P.Party.Game==Tide::GameSurf&&P.Party.Stage>0&&Surf.Ready;}
FTransform WaveFrame(const AIslandCaptain& P){return FTransform(FRotator(0,Deg(FMath::Atan2(Surf.Fore.Y,Surf.Fore.X)),0),Place3(Surf.At,SeaTop(P)+2.5));}
V OnWave(const AIslandCaptain& P,const V& LTZ){return WaveFrame(P).TransformPosition(Surf.Wave.Local(LTZ));}
V AlongWave(const AIslandCaptain& P,const V& D){const V L=Surf.Wave.Local(D)*.01;return WaveFrame(P).TransformVectorNoScale(L);}

// ---------------------------------------------------------------- where
void PickWater(AIslandCaptain& P)
{
    // Off the festival beach. The ride leaves the shore at a slant, so the town stays in the picture behind the wave.
    namespace Port=Tide::Clay::Harbour;const auto& L=P.Game.S.Lands[0];const auto Beach=PartyShore(P.Game);const auto Plan=Port::Layout(L,0);
    FLinearColor Sun(0,0,1,1);if(P.Scene&&P.Scene->MoodValues)if(const auto* Values=P.GetWorld()->GetParameterCollectionInstance(P.Scene->MoodValues))Values->GetVectorParameterValue(TEXT("KeyDir"),Sun);
    TArray<P2> Ships;for(double Run=-600;Run<9000;Run+=300){const P2 Q=Run<0?P2(Port::BerthX,Plan.Side*Run):Port::Approach(Plan.Side,Run).At;const V W=Plan.Berth.Frame().TransformPosition(V(Q.X,Q.Y,0));Ships.Add(P2(W.X,W.Y));}
    double Best=-1e9;
    for(double Shift:{0.,2.5,-2.5,5.,-5.,8.,-8.,11.,-11.})for(double Out:{5.6,7.2})for(double Hand:{1.,-1.})
    {
        const auto S=Port::Shore(0,Beach.At,Shift);const double A=Rad(S.Yaw);const P2 Open0(-FMath::Cos(A),-FMath::Sin(A)),Coast0=P2(-FMath::Sin(A),FMath::Cos(A))*Hand;
        const P2 Seat=(S.At+Open0*Out)*Unit,Fore=(Open0*FMath::Cos(Rad(74))+Coast0*FMath::Sin(Rad(74))).GetSafeNormal(),Down=(Open0*FMath::Sin(Rad(74))-Coast0*FMath::Cos(Rad(74))).GetSafeNormal(),Run=(Fore*3.5+Down*2.5).GetSafeNormal();
        double Score=-FMath::Abs(Shift)*.10-(Out>6?.25:0);
        for(double D=-1000;D<=8500;D+=500)
        {
            const P2 Q=Seat+Run*D;const double Land=Tide::Coast(0,Q/Unit);if(Land>-3.)Score-=(Land+3.)*.5+.5;if(Port::Occupied(Plan,Q/Unit))Score-=2;
            for(const P2& B:Ships)if(P2::DistSquared(B,Q)<FMath::Square(1900.)){Score-=.35;break;}
        }
        // What stands behind the wave: houses, near ones most of all, and the sun if there is a choice.
        const P2 View=-(Fore*FMath::Cos(Rad(24))+Down*FMath::Sin(Rad(24)));
        for(double D:{0.,3500.,7500.}){double Town=0;for(const auto& B:L.Places)if(!Tide::OpenTile(B.Kind)&&!Tide::IsRoad(B.Kind)){const P2 To=Tide::Pt(B.Cell)*Unit-(Seat+Run*D);const double Dist=To.Size(),Off=P2::DotProduct(To/Dist,View);if(Off>.86)Town+=2600./FMath::Max(2600.,Dist);}Score+=FMath::Min(2.2,Town*.16);}
        Score+=.5*P2::DotProduct(P2(Sun.R,Sun.G),View);
        if(Score>Best){Best=Score;Surf.Home=Surf.Seat=Seat;Surf.Fore=Fore;Surf.Down=Down;Surf.Side=P2::DotProduct(Down,P2(-Fore.Y,Fore.X))>0?1:-1;}
    }
    Surf.Wave.Side=Surf.Side;Surf.Ready=true;
}
// ---------------------------------------------------------------- things
void DrawBoard(Tide::Clay::Batch& M,uint32 Top,uint32 Band,uint32 Rail)
{
    // Nose at +X, deck up, 206 long. Thin at both ends, the nose curves up.
    namespace K=Tide::Clay::Kit;const K::FSkin Skin(M,Tide::Clay::ESurf::Plastic);constexpr int N=22,R=12;
    auto Half=[](double T){return 25.5*FMath::Pow(FMath::Max(0.,FMath::Sin(PI*FMath::Pow(T,.86))),.62)*(1-.10*T)+.4;};auto Lift=[](double T){return 15.*FMath::Pow(FMath::Max(0.,(T-.58)/.42),2.2)+5.*FMath::Pow(FMath::Max(0.,(.20-T)/.20),2.);};
    const int A=M.Pos.Num();
    for(int I=0;I<=N;++I)
    {
        const double T=double(I)/N,W=Half(T),H=3.3*FMath::Pow(FMath::Max(.02,FMath::Sin(PI*T)),.5),X=-103+206*T;
        for(int J=0;J<R;++J){const double Q=J*2*PI/R,C0=FMath::Cos(Q),S0=FMath::Sin(Q);const V At(X,W*FMath::Sign(C0)*FMath::Pow(FMath::Abs(C0),.75),Lift(T)+H*S0);const bool Under=S0<-.1,Edge=FMath::Abs(C0)>.86;M.Vertex(At,V((Lift(FMath::Max(0.,T-.02))-Lift(FMath::Min(1.,T+.02)))*.12,C0*.55,S0+.02).GetSafeNormal(),Under?0xf4f6f4:Edge?Rail:(T>.60&&T<.70)||(T>.73&&T<.76)?Band:Top);}
    }
    for(int I=0;I<N;++I)for(int J=0;J<R;++J){const int B=A+I*R+J,C=A+I*R+(J+1)%R;M.TriangleIndex(B,C+R,B+R);M.TriangleIndex(B,C,C+R);}
    K::Soft(M,V(-6,0,3.4),{168,1.4,.8},Rail,FRotator::ZeroRotator,.3);                                            // stringer
    K::Soft(M,V(-80,0,4.6),{30,30,1.6},0x2f3b45,FRotator::ZeroRotator,.7);                                         // grip under the back foot
    for(double Y:{-1.,0.,1.})K::Soft(M,V(-82+FMath::Abs(Y)*14,Y*13,-9),{13,1.6,15},Rail,FRotator(-24,0,0),.7);      // fins
}
UStaticMeshComponent* Board(AIslandCaptain& P,int I)
{
    static constexpr uint32 Dyes[][3]={{0xffc53d,0xff6b5b,0xffffff},{0x3d8bff,0xffffff,0x1d4f9e},{0xff6b5b,0xffd65a,0xffffff},{0x12b5a6,0xffffff,0x0b7d73},{0xf7f8f6,0xff8fb0,0xff8fb0}};
    while(Surf.Boards.Num()<=I)Surf.Boards.Add(nullptr);
    if(!Surf.Boards[I].IsValid())
    {
        auto* Part=NewObject<UStaticMeshComponent>(P.Scene.Get());Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(P.Scene->GetRootComponent());Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);Tide::Clay::Batch M;const auto& K=Dyes[I%5];DrawBoard(M,K[0],K[1],K[2]);M.Occlude(.35,-1.e5);
        Part->SetStaticMesh(Tide::Clay::MakeStaticMesh(Part,M,P.Scene->Base));Part->RegisterComponent();P.Scene->AddInstanceComponent(Part);Surf.Boards[I]=Part;
    }
    Surf.Boards[I]->SetVisibility(true);return Surf.Boards[I].Get();
}
bool SurfLayers(AIslandCaptain& P)
{
    auto* S=P.Scene.Get();if(!S)return false;
    if(Surf.Scene.Get()!=S||!Surf.Sheet.IsValid()||!Surf.Wet.IsValid())
    {
        Surf.Scene=S;Surf.Boards.Reset();Surf.Sheet=S->MakeLayer();Surf.Sheet->SetCastShadow(false);Surf.Wet=S->MakeLayer();Surf.Wet->SetTranslucentSortPriority(2);
        if(auto* Made=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Breaker.M_Breaker")))Surf.Paint=UMaterialInstanceDynamic::Create(Made,Surf.Sheet.Get());Surf.Froth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Spray.M_Spray"));
    }
    return Surf.Paint.IsValid();
}
void PackUp()
{
    if(Surf.Sheet.IsValid()){Surf.Sheet->ClearAllMeshSections();Surf.Sheet->SetVisibility(false);}if(Surf.Wet.IsValid())Surf.Wet->ClearAllMeshSections();
    for(auto& B:Surf.Boards)if(B.IsValid())B->SetVisibility(false);
    Surf.Ready=false;
}
// ---------------------------------------------------------------- water in the air
void Hear(AIslandCaptain& P,EFishCue What,double Gain,double Pitch=1){if(P.Audio&&!P.Testing)P.Audio->Cue(What,float(Gain),float(Pitch));}
FRandomStream Wild(91);
double Chance(double A,double B){return Wild.FRandRange(float(A),float(B));}
// Drops, and soft white balls between them. Way in cm/s, seen from the water.
void Throw(AIslandCaptain& P,const V& At,const V& Way,double Size,int Drops,double Wide=.5,double Foamy=.25)
{
    auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;if(!Fx)return;
    using namespace Tide::Fx;if(P.Subtle){Drops/=2;Size*=.7;}
    if(V::DistSquared(At,Surf.Eye)<420.*420.)return;             // right before the lens a drop is as big as a head
    for(int I=0;I<Drops;++I)
    {
        const V Off(Chance(-1,1),Chance(-1,1),Chance(-1,1));const double F=Chance(.45,1.2);FMote M;const bool Fine=Wild.FRand()>=Foamy;
        M.Look=float(Fine?int(Tide::Fx::Drop)+int(Tide::Fx::Along):int(Tide::Fx::Puff));M.Life=float(Fine?Chance(.45,.95):Chance(.35,.75));M.Tint=float(Fine?0xe9fbff:0xf6fdff);
        M.Speed=FVector3f(Way*F+Off*Way.Size()*Wide*.5+Surf.Carry);M.Weight=Fine?900.f:420.f;M.Drag=Fine?0.f:1.5f;M.From=float(Fine?Chance(1.5,4.6)*(Wild.FRand()<.12?1.7:1.):Size*Chance(.10,.20));M.To=float(Fine?M.From*.55:Size*Chance(.32,.62));M.Power=Fine?.95f:.62f;
        Fx->Throw(M,At+Off*Size*.12,Chance(0,.05));
    }
}
// What the wind takes along: soft, thin, slow.
void Mist(AIslandCaptain& P,const V& At,const V& Way,double From,double To,double Life,double Power)
{
    auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;if(!Fx)return;
    Tide::Fx::FMote M;M.Look=float(int(Tide::Fx::Steam));M.Life=float(Life*Chance(.8,1.25));M.Tint=float(0xf4fcff);M.Speed=FVector3f(Way+Surf.Carry*.6);M.Drag=.9f;M.Weight=60;M.From=float(From*Chance(.8,1.2));M.To=float(To*Chance(.8,1.2));M.Power=float(Power);M.Spin=float(Chance(-.6,.6));Fx->Throw(M,At);
}
// White balls on the front of the white water, between two places along the crest.
void Boil(AIslandCaptain& P,double From,double To,int Count,double Size=1)
{
    auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;if(!Fx)return;
    for(int I=0;I<Count;++I)
    {
        const bool Misty=Wild.FRand()<.45;const double L=Chance(From,To),U=Chance(1.02,3.5);const auto C=Surf.Wave.Cut(L);if(C.High<.3)continue;const P2 A=C.At(U),B=C.At(U+.12),D=(B-A).GetSafeNormal();const V Out=AlongWave(P,V(Chance(-.3,.3),D.Y,-D.X));
        Tide::Fx::FMote M;M.Look=float(int(Misty?Tide::Fx::Steam:Tide::Fx::Puff));M.Life=float(Chance(.35,.70));M.Tint=float(Wild.FRand()<.3?0xeaf7fa:0xffffff);const double R=(Misty?Chance(30,62):Chance(9,25))*Size*FMath::Clamp(C.High/2.,.4,1.3);
        M.Speed=FVector3f(Surf.Carry+Out*Chance(10,90)+V(0,0,Chance(-10,70)));M.Weight=320;M.Drag=.4f;M.From=float(R*.62);M.To=float(R*1.25);M.Power=Misty?.62f:1.f;M.Spin=float(Chance(-1.6,1.6));Fx->Throw(M,OnWave(P,V(L,A.X,FMath::Max(.05,A.Y)))+Out*Chance(-10,4),Chance(0,.05));
    }
}
// A ring of water around the place where something falls in. Out and Up in cm/s.
void Splash(const V& At,double Out,double Up,double Power,double Life,const V& Lean=V::ZeroVector)
{
    FSheet Q;Q.Ring=true;Q.Seed=Wild.FRand()*9;constexpr int N=26;const double Turn=Chance(0,6);
    for(int I=0;I<N;++I){const double A=I*2*PI/N,K=.80+.34*FMath::Sin(A*3+Turn)*FMath::Sin(A*5+Turn*2)+Chance(-.13,.13);const V Dir(FMath::Cos(A),FMath::Sin(A),0);Q.Threads.Add({At+Dir*Out*.05,Dir*Out*(.75+.25*K)+V(0,0,Up*K)+Lean,Surf.Clock,I*2*PI/N*FMath::Clamp(Out*.0032,.5,1.6),Power,Life*(.85+.15*K)});}
    Surf.Sheets.Add(MoveTemp(Q));if(Surf.Sheets.Num()>7)Surf.Sheets.RemoveAt(0);
}
// ---------------------------------------------------------------- how he stands on it
void Reach(Folk::FPose& Q,int S,const V& To,double Elbow){const int J=S<0?Folk::HandLX:Folk::HandRX;const V D=To-V(1.5,S*30.5,66);Q.J[J]=float(D.X);Q.J[J+1]=float(S*D.Y);Q.J[J+2]=float(D.Z);Q.J[J+3]=float(Elbow);}
void Palm(Folk::FPose& Q,int S,double Pitch,double Roll=0){const int J=S<0?Folk::PalmLPitch:Folk::PalmRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=0;Q.J[J+3]=1;}
void Foot(Folk::FPose& Q,int S,double X,double Y,double Z=0,double Pitch=0,double Yaw=0){const int J=S<0?Folk::FootLX:Folk::FootRX;Q.J[J]=float(X);Q.J[J+1]=float(Y);Q.J[J+2]=float(Z);Q.J[J+3]=float(Pitch);Q.J[J+4]=float(Yaw);}
// F is the side of the foot in front: 1 right, -1 left. He always shows his front to the lens.
Folk::FPose Stance(int F,double Fold,double Time)
{
    using namespace Folk;FPose Q;const double Sway=FMath::Sin(Time*2.3)*1.5;
    Q[HipZ]=float(-9-27*Fold+Sway*.4);Q[HipX]=float(-4-11*Fold);Q[HipPitch]=float(8+19*Fold);Q[RibPitch]=float(8+18*Fold);Q[HipYaw]=float(F*14);Q[RibYaw]=float(F*20);Q[HeadYaw]=float(F*42);Q[HeadPitch]=float(-6-16*Fold);Q[KneesOut]=float(8+8*Fold);
    Foot(Q,F,3,17,0,0,34);Foot(Q,-F,-2,19,0,0,6);
    Reach(Q,F,V(15,F*(60+Sway),97-10*Fold+Sway*2),12);Palm(Q,F,96,-10);Reach(Q,-F,V(3,-F*(58-Sway),106-6*Fold-Sway*2),18);Palm(Q,-F,92,-14);
    Q[Mirth]=.8f;Q[HairPitch]=-16;return Q;
}
Folk::FPose Surfer(const FSurfGame& G,int F,double Time,double Swing) // Swing: -1 turns down hard .. 1 turns up hard
{
    using namespace Folk;const double Up=FMath::Clamp(Swing,0.,1.),Down=FMath::Clamp(-Swing,0.,1.);
    switch(G.Do)
    {
    case FSurfGame::Rise:
    {
        // From the belly to the feet: hands on the deck, a jump, low, up.
        const double T=FMath::Clamp(G.Since/FSurfGame::Stand,0.,1.);FPose Q=Stance(F,1.-.45*FMath::SmoothStep(.55,1.,T),Time);const double Push=1-FMath::SmoothStep(.15,.60,T);
        Q[RibPitch]+=float(30*Push);Q[HipZ]-=float(10*Push);for(int S:{-1,1}){const int J=S<0?HandLX:HandRX;FPose H;Reach(H,S,V(34,S*17,34),10);for(int I=0;I<4;++I)Q.J[J+I]=FMath::Lerp(Q.J[J+I],H.J[J+I],float(Push));}
        Q[Talking]=float(.5*Push);Q[BrowUp]=.6f;return Q;
    }
    case FSurfGame::Air:
    {
        // Knees up, one hand on the rail, the other one thrown out. Opens before he comes down.
        const double T=G.Since,Open=FMath::SmoothStep(.2,1.4,-G.Climb)*(1-FMath::Clamp(G.Twist/300,0.,1.)),Grab=FMath::SmoothStep(.05,.26,T)*(1-Open);FPose Q=Stance(F,.55+.45*Grab,Time);
        Reach(Q,-F,FMath::Lerp(V(2,-F*60,120),V(31,-F*10,41),Grab),16);Palm(Q,-F,70,10);Reach(Q,F,FMath::Lerp(V(12,F*62,104),V(-2,F*50,143),Grab),20);Palm(Q,F,150,-30);
        Q[RibPitch]+=float(17*Grab);Q[HeadPitch]=float(-12-10*Grab+18*Open);Q[RibYaw]+=float(F*FMath::Clamp(G.Twist/480,0.,1.)*24);Q[Mirth]=1;Q[Talking]=float(.35+.4*Grab);Q[BrowUp]=.7f;return Q;
    }
    default:break;
    }
    bool Covered=false;double Deep0=0;if(const auto* Tube=G.Next(FSurfPart::Tube);Tube&&G.Do==FSurfGame::Ride){Deep0=FMath::SmoothStep(-1.8,.6,G.Along-Tube->From)*FMath::SmoothStep(-.2,1.4,Tube->To-G.Along);Covered=Deep0>.02;}
    const double Fast=FMath::Clamp((G.Speed-5)/5,0.,1.);FPose Q=Stance(F,FMath::Max3(.30+.12*Fast,.95*Up,FMath::Max(.55*Down,.98*Deep0)),Time);
    // Bottom turn: folded up, the hand behind him in the water. Top turn: everything thrown round.
    Reach(Q,-F,FMath::Lerp(FMath::Lerp(V(3,-F*58,106),V(-14,-F*46,58),Up),V(26,-F*48,112),Down),16);Q[RibYaw]+=float(F*(16*Up-46*Down));Q[HeadYaw]+=float(F*(8*Up+10*Down));Q[RibRoll]=float(F*(-8*Up+10*Down));
    Reach(Q,F,FMath::Lerp(FMath::Lerp(V(15,F*60,94),V(30,F*46,100),Up),V(-12,F*56,120),Down),14);
    if(Covered){Reach(Q,F,FMath::Lerp(V(15,F*60,94),V(38,F*42,82),Deep0),12);Reach(Q,-F,FMath::Lerp(V(3,-F*58,104),V(-30,-F*42,99),Deep0),12);Q[HeadPitch]=float(-16-8*Deep0);Q[HeadYaw]=float(F*50);}
    if(G.Graze>0){Q[HeadPitch]+=18;Q[BrowUp]=-.8f;Q[Talking]=.7f;Q[Mirth]=-.3f;}
    if(G.Fear()>.35){Q[BrowUp]=.9f;Q[Talking]=.45f;Q[Mirth]=.1f;}
    return Q;
}
// The sheets of water and the track behind the board: one mesh of one size, so that only positions go to the card.
void DrawWater(AIslandCaptain& P)
{
    auto& S=Surf;const auto& G=P.Party.Surf;if(!S.Froth.IsValid())return;constexpr int R=9,Room=236;static TArray<V> Pos,Nrm;static TArray<P2> Uv,Info;static TArray<FColor> Col;static TArray<int32> Ind;static const TArray<P2> None;static const TArray<FProcMeshTangent> Bare;
    if(Ind.IsEmpty())
    {
        Pos.SetNumZeroed(R*Room);Nrm.Init(V::UpVector,R*Room);Uv.SetNumZeroed(R*Room);Info.SetNumZeroed(R*Room);Col.Init(FColor(0,0,0,0),R*Room);
        for(int I=0;I+1<Room;++I)for(int J=0;J+1<R;++J){const int A=I*R+J,B=A+R;for(int K:{A,A+1,B+1,A,B+1,B})Ind.Add(K);}
    }
    int Row=0;V Rest=S.Deck;auto Shut=[&](const V& At){if(Row>=Room)return;for(int J=0;J<R;++J){const int K=Row*R+J;Pos[K]=At;Col[K]=FColor(0,0,0,0);}++Row;Rest=At;};    // nothing between one sheet and the next
    for(const auto& Q:S.Sheets)
    {
        bool On=false;const int N=Q.Threads.Num();
        for(int I=0;I<N+(Q.Ring?1:0)&&Row<Room-3;++I)
        {
            const auto& T=Q.Threads[I%N];const double A=S.Clock-T.Born,Age=A/T.Life;if(Age>=1||A<0){if(On)Shut(Rest);On=false;continue;}
            const V Base=T.At+S.Carry*A;if(!On)Shut(Base);On=true;
            for(int J=0;J<R;++J){const double K=double(J)/(R-1);const int X=Row*R+J;Pos[X]=Base+T.Fly*(K*A)-V(0,0,400*A*A);Uv[X]=P2(I==N?T.Run+Q.Threads.Last().Run*N/FMath::Max(1,N-1):T.Run,K);Info[X]=P2(Age,Q.Seed);Col[X]=FColor(0,0,0,uint8(255*FMath::Clamp(T.Power,0.,1.)));}
            ++Row;Rest=Base;
        }
        if(On)Shut(Rest);
    }
    bool On=false;const FTransform Frame=WaveFrame(P);
    for(const auto& T:S.Tracks)
    {
        const double Age=(S.Clock-T.Born)/1.9,L=T.Along-G.Along;if((L<S.Wave.Foam-1||T.Gap)&&On){Shut(Rest);On=false;}if(L<S.Wave.Foam-1||Age>=1||Row>=Room-2)continue;
        // The face draws up whatever lies on it.
        const double High=FMath::Clamp(T.High+(S.Clock-T.Born)*.16,0.,.97),Half=(.15+.52*FMath::Sqrt(Age))*T.Power;V N,Up;const V Mid=S.Wave.Face(L,High,&N,&Up);if(!On)Shut(Frame.TransformPosition(S.Wave.Local(Mid)));On=true;
        for(int J=0;J<R;++J){const double O=2.*J/(R-1)-1;const int X=Row*R+J;Pos[X]=Frame.TransformPosition(S.Wave.Local(Mid+Up*Half*O+N*.045));Uv[X]=P2(T.Run,O);Info[X]=P2(Age,Half);Col[X]=FColor(255,0,0,uint8(255*FMath::Clamp(T.Power*1.15,0.,1.)));}
        ++Row;Rest=Pos[Row*R-5];
    }
    while(Row<Room)Shut(Rest);
    auto* Part=S.Wet.Get();if(const auto* Old=Part->GetProcMeshSection(0);Old&&Old->ProcVertexBuffer.Num()==R*Room)Part->UpdateMeshSection(0,Pos,Nrm,Uv,Info,None,None,Col,Bare);else{Part->CreateMeshSection(0,Pos,Ind,Nrm,Uv,Info,None,None,Col,Bare,false);Part->SetCastShadow(false);}
    Part->SetMaterial(0,S.Froth.Get());
}
Folk::FLook SurfClothes(const AIslandCaptain& P)
{
    using namespace Folk;auto L=PlayerLook(P.Game.S.Color,P.Game.S.Hair,0);
    L.Hat=EHat::None;L.Top=ETop::Tee;L.Low=ELow::Shorts;L.Shoe=EShoe::Bare;L.Over=EOver::None;L.Bag=EBag::None;L.Wear=EWear::None;L[ESlot::Low]=0x2b3d5c;return L;
}
FQuat Basis(const V& Fore,const V& Up){return FRotationMatrix::MakeFromZX(Up,Fore).ToQuat();}
}

namespace Harbor
{
void SurfSkill(double Slow){Skill=Slow;}
void BeginSurf(AIslandCaptain& P)
{
    const auto Old=Surf;Surf=FSurfSet();Surf.Scene=Old.Scene;Surf.Sheet=Old.Sheet;Surf.Wet=Old.Wet;Surf.Paint=Old.Paint;Surf.Froth=Old.Froth;Surf.Boards=Old.Boards;Surf.ByMouse=Old.ByMouse;
    Surf.Bot=Tide::FSurfer();Surf.Bot.Slow=Skill;Surf.Cursor=P.Cursor;PickWater(P);
}
// ---------------------------------------------------------------- keys and pointer
void SurfKeys(AIslandCaptain& P,APlayerController& PC,bool Left)
{
    auto& R=P.Party;auto& H=R.Surf.Hand;auto* UI=Cast<AHarborHUD>(PC.GetHUD());auto Down=[&](FKey K){return PC.IsInputKeyDown(K);};auto Press=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
    if(Left&&UI&&OnButton(*UI)){UI->Click();return;}
    const double Steer=double(Down(EKeys::W)||Down(EKeys::Up))-double(Down(EKeys::S)||Down(EKeys::Down));const bool Moved=(P.Cursor-Surf.Cursor).SizeSquared()>9;
    if(Steer!=0)Surf.KeyAim=true;else if(Moved)Surf.KeyAim=false;if(Moved||Steer!=0)Surf.Cursor=P.Cursor;
    const bool Keys=Down(EKeys::SpaceBar)||Down(EKeys::E)||Down(EKeys::Enter),Mouse=Down(EKeys::LeftMouseButton);if(Keys||Mouse)Surf.ByMouse=!Keys;
    H.Press|=Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::Enter)||Left;H.Hold=Keys||Mouse;H.Steer=Steer;H.Pointed=!Surf.KeyAim;
    if(H.Pointed)
    {
        // The pointer stands somewhere beside the face of the wave: that high he should ride.
        FVector2D Low,Top;if(PC.ProjectWorldLocationToScreen(OnWave(P,Surf.Wave.Face(0,0)),Low)&&PC.ProjectWorldLocationToScreen(OnWave(P,Surf.Wave.Face(0,1)),Top)&&Low.Y-Top.Y>20)H.High=FMath::Clamp((Low.Y-P.Cursor.Y)/(Low.Y-Top.Y),-.1,1.6);
    }
}
void SurfHand(AIslandCaptain& P,double Dt,bool Auto){if(Auto&&P.Party.Stage==2)P.Party.Surf.Hand=Surf.Bot.Play(P.Party.Surf,Dt);}
// ---------------------------------------------------------------- every frame
void SurfTick(AIslandCaptain& P,double Dt)
{
    auto& R=P.Party;auto& G=R.Surf;auto& S=Surf;auto& W=S.Wave;if(!S.Ready)return;
    S.Clock+=Dt;S.Wipe+=Dt;for(const auto& C:G.Cues)if(C.Kind==FSurfCue::Set&&C.Much<=0)S.Cut=true;const bool First=S.Cut;if(First&&G.Do==FSurfGame::Wait){S.Seat=S.Home;S.Before=-1;}
    const double Coming=G.Do==FSurfGame::Wait?G.Due+(R.Stage==1?FParty::CountIn-R.Clock:0):0;
    // ---- what just happened
    if(P.Audio)for(const auto& C:G.Cues)P.Audio->Surf(C);
    for(const auto& C:G.Cues)switch(C.Kind)
    {
    case FSurfCue::Near:P.Sfx(1);break;
    case FSurfCue::Up:S.KeyAim=true;S.Cursor=P.Cursor;P.Sfx(C.Much>.9?5:2);Hear(P,EFishCue::Whoosh,.8,.8);S.Tracks.Reset();Throw(P,S.Deck,AlongWave(P,V(-1.,.5,1.2))*230,70,26,.8);break;
    case FSurfCue::Passed:P.Sfx(6);break;
    case FSurfCue::Snap:Hear(P,EFishCue::Whoosh,.35+.55*C.Much,1.12-.25*C.Much);Hear(P,EFishCue::Splash,.25+.6*C.Much,1.15);S.Shake=FMath::Max(S.Shake,.35*C.Much);Throw(P,S.Deck-S.Nose*50,AlongWave(P,V(-1.1,-.5,2.3))*(170+250*C.Much),60+70*C.Much,int(34+90*C.Much),.7,.05);for(int I=0;I<4;++I)Mist(P,S.Deck-S.Nose*50,AlongWave(P,V(-1.1,-.5,2.3))*(150+200*C.Much)*Chance(.6,1.),20,70+70*C.Much,.7,.4);break;
    case FSurfCue::Launch:Hear(P,EFishCue::Whoosh,.95,1.25);Hear(P,EFishCue::Splash,.45,1.3);Throw(P,S.Deck,AlongWave(P,V(-.9,.1,1.7))*240,60,44,.8,.14);Splash(S.Deck-V(0,0,14),150,330,.85,.62,AlongWave(P,V(-1,0,0))*90);break;
    case FSurfCue::Land:case FSurfCue::Wobble:P.Sfx(C.What>0?8:5);Hear(P,EFishCue::Heavy,.8,.95);S.Press=1;S.Shake=.5;Throw(P,S.Deck,AlongWave(P,V(-.7,.5,1.3))*230,90,56,1.,.2);Splash(S.Deck-V(0,0,10),270,330,1,.72,AlongWave(P,V(-.6,.35,0))*110);break;
    case FSurfCue::Cover:Hear(P,EFishCue::Heavy,.9,.55);break;
    case FSurfCue::Spit:P.Sfx(8);Hear(P,EFishCue::Splash,1.,.7);Throw(P,OnWave(P,W.Face(-1.4,.42)),AlongWave(P,V(1.9,.6,.3))*400,150,60,.55,.1);for(int I=0;I<9;++I)Mist(P,OnWave(P,W.Face(-1.6,Chance(.25,.65))+V(0,.5,0)),AlongWave(P,V(1.9,.75,.25))*Chance(260,560),46,190,.75,.55);S.Shake=.3;break;
    case FSurfCue::Told:S.Told=C.What;S.ToldAt=S.Clock;break;
    case FSurfCue::Fall:P.Sfx(6);Hear(P,EFishCue::Heavy,1.1,.72);S.FellAt=S.Clock;S.Shake=1;S.Splashes=0;Throw(P,S.Deck,V(0,0,300),110,40,1.2,.2);break;
    case FSurfCue::Surface:Hear(P,EFishCue::Splash,.6,1.1);break;
    case FSurfCue::Over:P.Sfx(5);break;
    case FSurfCue::Cards:P.Sfx(C.Much>=7?12:10);S.CardsAt=S.Clock;break;
    case FSurfCue::Set:S.Tracks.Reset();break;
    }
    G.Cues.Reset();
    // ---- the wave
    using G0=FSurfGame;constexpr double Roll=9.5,Goes=3.5,Slides=.4;const bool Rides=G.Do==G0::Rise||G.Do==G0::Ride||G.Do==G0::Air,Began=int(G.Do)!=S.Before;S.Before=int(G.Do);
    const double Step=First||!Rides?0:FMath::Clamp(G.Along-S.LastAlong,-.6,.6);S.LastAlong=G.Along;
    S.Carry=Rides?Place3(S.Fore*Goes-S.Down*(1-Slides)*FMath::Max(0.,G.Speed))*100:G.Do==G0::Under?Place3(S.Fore)*350:V::ZeroVector;       // thrown water stays with the water, he rides on
    W.Tall=G.Tall();W.Time=S.Clock;W.Along=G.Along;W.Tubes.Reset();W.Ramps.Reset();W.Steeps.Reset();
    if(Rides)
    {
        W.Foam=G.Foam-G.Along;W.Grow=W.Swell=W.Shown=1;S.Breaks=FMath::Min(1.,S.Breaks+Dt*(G.Do==G0::Rise?1.3:2.));S.At+=(S.Fore*Goes*Dt+S.Down*Step*Slides)*100;
        for(const auto& X:G.Parts)
        {
            const double From=X.From-G.Along,To=X.To-G.Along;if(To<-8||From>40)continue;const double Much=1-FMath::Clamp((From-6)/12,0.,1.);     // grows out of the shoulder as he comes near
            if(X.Kind==FSurfPart::Tube)W.Tubes.Add({From,To,FMath::SmoothStep(0.,1.,FMath::Clamp((3.4-From)/4.4,0.,1.))*(1-FMath::SmoothStep(.2,3.,-To))});else if(X.Kind==FSurfPart::Ramp)W.Ramps.Add({From,To,Much});else W.Steeps.Add({From,To,Much});
        }
    }
    else if(G.Do==G0::Under||G.Do==G0::Out||(G.Again&&Coming>1.95))
    {
        // It rolls on without him and runs out.
        const bool Fell=G.Do==G0::Under;if(Began)S.Fading=0;S.Fading+=Dt;W.Swell=FMath::Min(W.Swell,1-FMath::SmoothStep(Fell?.40:.15,Fell?1.60:1.35,S.Fading));W.Shown=1-FMath::SmoothStep(Fell?1.45:1.1,Fell?2.08:1.5,S.Fading);S.At+=S.Fore*Dt*100*(G.Do==G0::Wait?Roll:Goes);
        if(Fell&&S.Fading>.12&&S.Fading<1.15&&S.Clock>=S.NextMist){S.NextMist=S.Clock+.03;Boil(P,W.Foam-13,W.Foam-.4,P.Subtle?4:11,1.15);}
        if(Fell){S.Breaks=FMath::Min(1.,S.Breaks+Dt*3.);W.Foam+=(3.4-W.Foam)*Ease(5,Dt);}else W.Foam+=Dt*(G.Do==G0::Wait?0:3.);           // it all comes down on him
    }
    else
    {
        // The next one comes in behind him while he sits there.
        S.Fading=0;S.Breaks=0;W.Foam=-4;W.Shown=FMath::Min(1.,W.Shown+Dt*4);if(First)W.Shown=1;const double Long=G.Again?1.95:3.6;W.Swell=G.Again?1-FMath::SmoothStep(.9,1.95,Coming):1.;W.Grow=1-FMath::SmoothStep(.2,Long,Coming);
        S.At=S.Seat-S.Fore*(W.Cut(0).Face(.9).X+FMath::Max(-6.,Coming)*Roll*FMath::Lerp(1.,.62,FMath::Clamp(Coming/6.,0.,1.)))*100;
    }
    W.Breaks=FMath::SmoothStep(0.,1.,S.Breaks);
    auto Place=[&](const P2& At){return P2(P2::DotProduct(At-S.At,S.Down),P2::DotProduct(At-S.At,S.Fore))*.01;};            // world to L and T
    // ---- the board on the water
    const double Turned=FMath::Clamp((G.Angle-S.LastAngle)/FMath::Max(.004,Dt)/5.,-1.,1.);S.LastAngle=G.Angle;S.Swing+=((G.Do==G0::Ride?Turned:0)-S.Swing)*Ease(9,Dt);S.Press=FMath::Max(0.,S.Press-Dt*3.4);
    V Out,Up,On,Nose,Belly,Deck;On=W.Face(0,FMath::Clamp(G.High,.03,1.),&Out,&Up);
    if(!Rides)
    {
        // Afloat: sits, swims or glides out.
        if(Began&&G.Do==G0::Out)S.Drift=(S.Fore*2.4+S.Down*4.2)*100;if(Began&&G.Do==G0::Under)S.Drift=S.Fore*330;if(Began&&G.Do!=G0::Wait)S.Seat=P2(S.Deck.X,S.Deck.Y);
        S.Drift*=FMath::Exp(-1.5*Dt);S.Seat+=S.Drift*Dt;const P2 L=Place(S.Seat);V N;const double Z=W.Water(L.X,L.Y,&N);
        Belly=FMath::Lerp(AlongWave(P,N).GetSafeNormal(),V::UpVector,.25).GetSafeNormal();const V Ahead=G.Do==G0::Out?Place3(S.Drift.GetSafeNormal()):Place3(S.Fore);Nose=(Ahead-Belly*V::DotProduct(Ahead,Belly)).GetSafeNormal();
        Deck=Place3(S.Seat,SeaTop(P)+Z*100+FMath::Sin(S.Clock*1.7)*3+7);
    }
    else
    {
        const V Way=AlongWave(P,V(1,0,0)*FMath::Cos(G.Angle)+Up*FMath::Sin(G.Angle)).GetSafeNormal(),N=AlongWave(P,Out).GetSafeNormal();
        Belly=FMath::Lerp(N,V::UpVector,.34).GetSafeNormal();Nose=(Way-Belly*V::DotProduct(Way,Belly)).GetSafeNormal();Deck=OnWave(P,On)+N*6;
        if(G.Do==G0::Air)
        {
            Deck+=V(0,0,G.Above*100)+Place3(S.Fore)*30*FMath::Min(1.,G.Above);const FQuat Spin(V::UpVector,Rad(G.Turn*-S.Side));const V Level=(AlongWave(P,V(1,.25,0))+V(0,0,FMath::Clamp(G.Climb*.07,-.45,.6))).GetSafeNormal();
            Nose=Spin.RotateVector(Level);Belly=(V::UpVector-Nose*V::DotProduct(V::UpVector,Nose)).GetSafeNormal();
        }
        S.Drift=P2::ZeroVector;
    }
    if(First)S.Off=V::ZeroVector;else if(Began)S.Off=S.Deck-Deck;S.Off*=FMath::Exp(-8.*Dt);S.Deck=Deck+S.Off;            // whatever changes, he does not jump
    if(G.Do==G0::Under)
    {
        // He hits the water, the board shoots out of it, then his head.
        static constexpr double Ats[]={.42,.72,1.22};static constexpr double Big[]={170,95,60};static constexpr int Count[]={80,34,16};
        if(S.Splashes<3&&G.Since>=Ats[S.Splashes]){const int I=S.Splashes++;const V In=S.Deck+Place3(S.Fore)*(I==0?90:I==1?0:-70);Throw(P,In,V(0,0,I==0?430:I==1?330:170),Big[I],Count[I],I==0?1.1:.8,.2);Splash(In-V(0,0,8),I==0?300:I==1?150:120,I==0?560:I==1?390:170,1,I==0?1.05:.8);}
    }
    // Leans into the turn.
    const double Lean=FMath::Clamp(S.Swing*G.Speed*.075,-.62,.62);S.Bank+=(Lean-S.Bank)*Ease(11,Dt);
    if(G.Do==G0::Ride){const V In=AlongWave(P,Up).GetSafeNormal();Belly=(Belly+In*S.Bank*.8).GetSafeNormal();Belly=(Belly-Nose*V::DotProduct(Belly,Nose)).GetSafeNormal();}
    const double Quick=First||G.Do==G0::Air?1.:Ease(G.Do==G0::Ride?20:12,Dt);S.Nose=FMath::Lerp(S.Nose,Nose,Quick).GetSafeNormal();S.Belly=FMath::Lerp(S.Belly,Belly,Quick);S.Belly=(S.Belly-S.Nose*V::DotProduct(S.Belly,S.Nose)).GetSafeNormal();
    // ---- the track on the water, and what flies off the rail
    if((G.Do==FSurfGame::Ride||G.Do==FSurfGame::Rise)&&S.Clock>=S.NextTrack){S.NextTrack=S.Clock+.042;const auto* Last=S.Tracks.Num()?&S.Tracks.Last():nullptr;const double Run=Last?Last->Run+FMath::Sqrt(FMath::Square(G.Along-Last->Along)+FMath::Square((G.High-Last->High)*G.Arc())):0;const bool Gap=!Last||S.Clock-Last->Born>.14;S.Tracks.Add({G.Along,G.High,S.Clock,FMath::Clamp((G.Speed-2)/6,.45,1.)*(.70+.60*FMath::Abs(S.Swing)),Run,Gap});}
    S.Tracks.RemoveAll([&](const FSurfTrack& T){return S.Clock-T.Born>1.9;});
    for(int I=S.Sheets.Num()-1;I>=0;--I){auto& Q=S.Sheets[I];const auto* Last=Q.Threads.Num()?&Q.Threads.Last():nullptr;if(!Last||S.Clock-Last->Born>Last->Life)S.Sheets.RemoveAt(I);}
    if(G.Do==G0::Ride&&FMath::Abs(S.Swing)>.22&&S.Clock>=S.NextThread)
    {
        // A turn throws the water out of the curve: down and forwards at the bottom, up over the lip at the top.
        const double Hard=FMath::Clamp((FMath::Abs(S.Swing)-.15)*1.3,0.,1.)*FMath::Clamp((G.Speed-3.)/5.,.25,1.15);const V Away=S.Swing>0?AlongWave(P,Out*.75-Up*.45):AlongWave(P,Up*1.05+Out*.20);
        if(S.Clock-S.NextThread>.09||S.Sheets.IsEmpty()||S.Sheets.Last().Ring||S.Sheets.Last().Threads.Num()>70){FSheet Q;Q.Seed=Wild.FRand()*9;S.Sheets.Add(MoveTemp(Q));}
        auto& Q=S.Sheets.Last().Threads;const V From=S.Deck-S.Nose*62+Away*8;const double Run=Q.Num()?Q.Last().Run+V::Distance(From,Q.Last().At)*.01:0;
        Q.Add({From,(Away-S.Nose*.42+V(0,0,.30))*(150+430*Hard)*Chance(.86,1.14),S.Clock,Run,FMath::Clamp(.35+Hard,0.,1.),.45+.42*Hard});S.NextThread=S.Clock+.020;
        if(S.Clock>=S.NextSpray){S.NextSpray=S.Clock+.03;Throw(P,From,(Away-S.Nose*.5+V(0,0,.45))*(140+330*Hard),46,int(2+7*Hard),.55,.12);}
    }
    if(Rides&&S.Breaks>.4&&S.Clock>=S.NextMist)
    {
        // The wind takes the top off the wave, drops fall off the edge of the lip, and it boils where it comes down.
        S.NextMist=S.Clock+(P.Subtle?.09:.04);const auto* Hall=G.Here(FSurfPart::Tube,G.Along);const double L=W.Foam+Chance(-5.5,Hall?FMath::Max(5.5,Hall->To-G.Foam+1):5.5);const auto C=W.Cut(L);const P2 Tip=C.At(3.),Top=C.At(3.92);
        if(C.Break>.45)Mist(P,OnWave(P,V(L,Top.X-.1,Top.Y+.05)),AlongWave(P,V(-.15,-1.05,1.05))*Chance(110,210),24,105,.85,.34);
        if(C.Fly>.5){Throw(P,OnWave(P,V(L,Tip.X,Tip.Y)),AlongWave(P,V(.1,.7,-.35))*150,34,4,.8,.0);}
        Boil(P,W.Foam-9,W.Foam-.6,P.Subtle?1:4);Boil(P,W.Foam-2.8,W.Foam+.2,P.Subtle?1:3,.85);
        const double Lands=W.Foam+Chance(-2.6,.5);const auto D=W.Cut(Lands);const P2 Foot0=D.At(3.);if(!Hall||Lands<W.Foam)Throw(P,OnWave(P,V(Lands,Foot0.X+.1,.20)),AlongWave(P,V(.15,.55,1.25))*Chance(210,360),80,6,.8,.12);
    }
    // ---- the lens: in front of the wave and low, further round when he is under the lip
    double Round=24,Far=8.4+W.Tall*.55,Zed=.55+W.Tall*.27,Lift=.55+W.Tall*.24,Fov=57;const auto* Tube=G.Next(FSurfPart::Tube);
    if(!Rides){Round=G.Do==G0::Wait?17:22;Far=7.8;Zed=.95+FMath::Clamp((S.Deck.Z-SeaTop(P))*.01-.15,0.,4.)*(G.Do==G0::Under?.5:.72);Lift=.6;Fov=54;}
    else if(Tube&&G.Do==G0::Ride){const double T=FMath::SmoothStep(-6.,1.,G.Along-Tube->From)*FMath::SmoothStep(-.5,2.,Tube->To-G.Along);Round=FMath::Lerp(24.,47.,T);Far=FMath::Lerp(Far,7.2+W.Tall*.3,T);Zed=FMath::Lerp(Zed,1.2,T);Lift=FMath::Lerp(Lift,.1,T);}
    if(G.Do==G0::Air){Zed+=(W.Tall-1.2)*.60+.35+G.Above*.85;Far+=1.9;}else if(Rides)Zed+=(On.Z-1.2)*.60+FMath::Clamp(G.Speed*FMath::Sin(G.Angle)*.16,-.3,.9);
    const double K=First?1:Ease(P.Subtle?1.6:2.6,Dt);S.Round+=(Round-S.Round)*K;S.Far+=(Far*100-S.Far)*K;S.Up+=(Zed-S.Up)*(First?1:Ease(G.Do==G0::Air?5.5:4.,Dt));S.Fov+=(Fov-S.Fov)*K;S.Lift+=(Lift-S.Lift)*K;
    const P2 Goal=Rides?FMath::Lerp(S.At+S.Fore*W.Tall*38,P2(S.Deck.X,S.Deck.Y),.55)+S.Down*125:S.Seat+S.Down*60;       // more room before him than behind
    if(First)S.Focus=Goal;else{if(Rides)S.Focus+=(S.Fore*Goes*Dt+S.Down*G.Pace()*Slides*Dt)*100;S.Focus+=(Goal-S.Focus)*Ease(Rides?3.2:2.2,Dt);}
    S.Shake=FMath::Max(0.,S.Shake-Dt*2.4);
    const V Way=Place3(S.Fore*FMath::Cos(Rad(S.Round))+S.Down*FMath::Sin(Rad(S.Round))).GetSafeNormal();S.Look=Place3(S.Focus,SeaTop(P)+S.Up*100);S.Eye=S.Look+Way*S.Far+V(0,0,S.Lift*100);
    if(!P.Subtle){const double A=S.Shake*S.Shake*9;S.Eye+=V(FMath::Sin(S.Clock*47),FMath::Sin(S.Clock*53+1),FMath::Sin(S.Clock*61+2))*A;S.Eye.Z+=FMath::Sin(S.Clock*1.3)*5;}
    double Need=0;                                               // nothing of the wave may stand between the lens and him: it is lifted over it in good time
    if(!Rides)for(int I=3;I<=11;++I)
    {
        const double T=I/10.;const V Q=FMath::Lerp(S.Deck+V(0,0,70),S.Eye,T);const P2 L=Place(P2(Q.X,Q.Y));const double High=SeaTop(P)+FMath::Max(W.Water(L.X,L.Y),W.Water(L.X,L.Y-.28*(G.Do==G0::Wait?Roll:Goes)))*100+60;
        Need=FMath::Max(Need,(High-Q.Z)/FMath::Min(1.,T));
    }
    S.Hop=First?0:S.Hop+(FMath::Min(Need,G.Do==G0::Under?230.:640.)-S.Hop)*Ease(Need>S.Hop?10:2.4,Dt);S.Eye.Z+=S.Hop;
    const P2 Lens0=Place(P2(S.Eye.X,S.Eye.Y));S.Eye.Z=FMath::Max(S.Eye.Z,SeaTop(P)+W.Water(Lens0.X,Lens0.Y)*100+48);S.Recast|=First;S.Cut=false;       // floats over whatever comes its way
    if(G.Do==G0::Out&&G.Wave+1<G0::Waves&&G.Since>1.40&&S.Wipe>1)S.Wipe=0;                                                     // covers the cut to the next wave
    S.Got=G.Do==FSurfGame::Out&&G.Cards.Num()?G.Cards.Last().Mean():G.Raw();if(S.Got>S.GotShown+.05)S.Pop=1;S.GotShown+=(S.Got-S.GotShown)*Ease(7,Dt);S.Pop=FMath::Max(0.,S.Pop-Dt*4);
}
void SurfLens(AIslandCaptain& P)
{
    if(!Surfing(P)||P.Lensing.Camera||Surf.Eye.IsZero())return;
    const FRotator Look=(Surf.Look-Surf.Eye).Rotation();P.LookAt=Surf.Look;P.LensReach=2600;P.LiveYaw=Look.Yaw;P.LiveFov=Surf.Fov;P.Cam=P2(Surf.Look.X,Surf.Look.Y)/Unit;
    P.Lens->SetFieldOfView(float(Surf.Fov));P.Lens->SetWorldLocationAndRotation(Surf.Eye,Look);
}
// ---------------------------------------------------------------- everything in the world
void SurfCast(AIslandCaptain& P,double Time)
{
    if(!Surfing(P)){if(Surf.Ready||(Surf.Sheet.IsValid()&&Surf.Sheet->IsVisible()))PackUp();return;}
    if(!SurfLayers(P))return;
    auto& S=Surf;const auto& G=P.Party.Surf;const double Dt=FMath::Min(P.GetWorld()->GetDeltaSeconds(),.1f);
    S.Sheet->SetVisibility(true);S.Sheet->SetWorldTransform(WaveFrame(P));S.Paint->SetScalarParameterValue(TEXT("Falls"),float(S.Wave.Breaks));S.Wave.Draw(S.Sheet.Get(),S.Paint.Get());
    // ---- the board and the boss
    const FQuat Lies=Basis(S.Nose,S.Belly);const int F=S.Side>0?1:-1;auto Look=SurfClothes(P);using namespace Folk;
    V Deck=S.Deck;FQuat Lay=Lies;
    if(G.Do==FSurfGame::Under)
    {
        // The board flies off, goes under, shoots out of the foam on its tail and falls over.
        const double T=G.Since;const V Right0=V::CrossProduct(V::UpVector,Place3(S.Fore));
        if(T<.55){const double K=T/.55;Deck+=Place3(S.Down)*(-95*K)+V(0,0,150*FMath::Sin(PI*K)-60*K*K);Lay=FQuat(Right0,Rad(-250*K))*FQuat(V::UpVector,Rad(-70*K))*Lies;}
        else
        {
            const double Up=FMath::Sin(FMath::Clamp((T-.70)/.70,0.,1.)*PI),Stand=FMath::SmoothStep(.62,.80,T)*(1-FMath::SmoothStep(1.10,1.45,T));
            Deck+=Place3(S.Down)*FMath::Lerp(-95.,-10.,FMath::SmoothStep(.7,1.5,T))+V(0,0,-170*(1-FMath::SmoothStep(.62,.78,T))+105*Up);Lay=FQuat(V::UpVector,Rad(35*(T-.7)))*FQuat(Right0,Rad(-76*Stand))*Basis(Place3(S.Fore*.55+S.Down*.83).GetSafeNormal(),V::UpVector);
        }
    }
    Board(P,0)->SetWorldTransform(FTransform(Lay,Deck));
    FPose Pose;FTransform Root;double Rate=16;
    if(G.Do==FSurfGame::Wait)
    {
        const bool Lies0=G.Due<1.55&&P.Party.Stage==2;
        if(Lies0)
        {
            // On the belly, arms going round: the wave has to be caught.
            const double Row=Time*6.4;Pose=FPose();Pose[HeadPitch]=-52;Pose[RibPitch]=-13;Pose[Mirth]=.4f;Pose[HairPitch]=20;for(int E:{-1,1}){const double A=Row+(E>0?PI:0),C0=FMath::Cos(A),S0=FMath::Sin(A);Reach(Pose,E,V(13+16*FMath::Max(0.,-S0),E*(27+4*FMath::Max(0.,S0)),116+40*C0),20*FMath::Max(0.,S0));Palm(Pose,E,20);Foot(Pose,E,0,0,0,40,4);}
            Root=FTransform(FRotationMatrix::MakeFromZX(S.Nose,-S.Belly).ToQuat(),Deck+S.Belly*16-S.Nose*92*Look.Tall);Rate=9;
        }
        else
        {
            // Sits astride and looks back over the shoulder.
            const double Back=FMath::SmoothStep(-.2,.5,FMath::Sin(S.Clock*1.1+.4));Pose=Act(EAct::Sit,Time,5);Perch(Pose,Look,44,EAct::Sit);Pose[KneesOut]=34;Foot(Pose,-1,12,16,0,20,10);Foot(Pose,1,12,16,0,20,10);Pose[RibYaw]=float(F*30*Back);Pose[HeadYaw]=float(F*62*Back);Pose[HeadPitch]=-4;for(int E:{-1,1}){Reach(Pose,E,V(22,E*17,76),12);Palm(Pose,E,60);}
            Root=FTransform(Basis(S.Nose,S.Belly),Deck+S.Belly*2-S.Nose*22-S.Belly*44);
        }
    }
    else if(G.Do==FSurfGame::Under)
    {
        // Thrown off, over and over, arms and legs everywhere. Then nothing, then his head, and a cough.
        const double T=G.Since,Fly=FMath::Clamp(T/.45,0.,1.),Swim=FMath::SmoothStep(1.15,1.5,T);Pose=FPose();Pose[Mirth]=-.7f;Pose[Talking]=1;Pose[BrowUp]=1;Pose[RibPitch]=float(-14+20*FMath::Sin(T*15));Pose[HeadPitch]=-18;Pose[HairPitch]=float(-30*FMath::Cos(T*11));
        for(int E:{-1,1}){Reach(Pose,E,V(8+24*FMath::Sin(T*21+E),E*(52+10*FMath::Cos(T*17)),128+22*FMath::Sin(T*19+E*1.6)),12);Palm(Pose,E,130);Foot(Pose,E,20*FMath::Sin(T*18+E*1.5),16,22+16*FMath::Cos(T*18+E*1.5),float(24*FMath::Sin(T*18+E)),0);}
        if(Swim>0){Rate=30;Pose=Act(EAct::LookAround,Time,3);for(int E:{-1,1})Reach(Pose,E,V(24+10*FMath::Sin(Time*5+E),E*(34+8*FMath::Cos(Time*5)),100),20);Pose[Talking]=.7f;Pose[BrowUp]=.8f;Pose[HairPitch]=0;}
        if(T<1.1)
        {
            const FQuat Over=FQuat(V::CrossProduct(V::UpVector,Place3(S.Fore)),Rad(330*Fly))*FQuat(Place3(S.Fore),Rad(40*Fly))*Basis(Place3(S.Fore),V::UpVector);
            const V Mid=S.Deck+Place3(S.Fore)*95*Fly+V(0,0,62+95*FMath::Sin(PI*FMath::Min(1.,Fly*1.05))-300*FMath::SmoothStep(.36,.66,T));Root=FTransform(Over,Mid-Over.GetUpVector()*62*Look.Tall);S.Turned=Over;Rate=40;
        }
        else{Root=FTransform(Basis(Place3(S.Fore),V::UpVector),S.Deck-Place3(S.Fore)*70+V(0,0,FMath::Lerp(-240.,-128*Look.Tall+4*FMath::Sin(Time*3),Swim)));S.Turned=Root.GetRotation();}
    }
    else
    {
        Pose=Surfer(G,F,Time,S.Swing);if(S.Press>0){Pose[HipZ]-=float(17*S.Press);Pose[RibPitch]+=float(12*S.Press);}
        if(G.Do==FSurfGame::Out){Pose=Stance(F,.2,Time);if(G.Cards.Num()&&G.Cards.Last().Mean()>=6){for(int E:{-1,1}){Reach(Pose,E,V(6,E*32,146+4*FMath::Sin(Time*9)),22);Palm(Pose,E,172);}Pose[Mirth]=1;Pose[EyesHappy]=1;Pose[Talking]=.8f;}}
        // Across the board: the foot in front is the one on the side he rides to. The body stays more upright than the board.
        const V Axis=S.Nose*F;V Head=FMath::Lerp(S.Belly,V::UpVector,G.Do==FSurfGame::Air?.1:.50);Head=(Head-Axis*V::DotProduct(Head,Axis)).GetSafeNormal();Root=FTransform(FRotationMatrix::MakeFromYZ(Axis,Head).ToQuat(),Deck+S.Belly*4);
        Rate=G.Do==FSurfGame::Rise?20:15;
    }
    if(!S.Posed||S.Recast){S.Shown=Pose;S.Turned=Root.GetRotation();S.Posed=true;S.Recast=false;}else{S.Shown.Blend(Pose,float(Ease(Rate,Dt)));S.Turned=FQuat::Slerp(S.Turned,Root.GetRotation(),G.Do==FSurfGame::Air?1.:Ease(24,Dt));}
    Root.SetRotation(S.Turned);S.Feet=Root.GetLocation();P.Scene->Crowd->Show(UIslandCrowd::Boss(),Look,S.Shown,Root);
    // ---- the four others sit further out and watch. Every wave lifts them first
    for(int I=0;I<4;++I)
    {
        static constexpr double Ats[][2]={{2.7,6.4},{4.9,8.8},{-3.9,7.6},{-6.1,9.8}};const P2 Q=S.Home+(S.Down*Ats[I][0]-S.Fore*Ats[I][1])*100;const P2 L=P2(P2::DotProduct(Q-S.At,S.Down),P2::DotProduct(Q-S.At,S.Fore))*.01;V N;const double Z=S.Wave.Water(L.X,L.Y,&N),Bob=FMath::Sin(Time*1.4+I*1.9);
        const V Top=FMath::Lerp(AlongWave(P,N).GetSafeNormal(),V::UpVector,.3).GetSafeNormal(),Ahead=Place3(S.Fore).RotateAngleAxis(-18+I*15,V::UpVector);const FQuat Lie=FQuat(FRotationMatrix::MakeFromZX(Top,Ahead))*FQuat(FRotator(Bob*3+3,0,Bob*2));const V On(Q.X,Q.Y,SeaTop(P)+Z*100+7+Bob*4);
        Board(P,1+I)->SetWorldTransform(FTransform(Lie,On));auto Them=Tide::Clay::Fleet::Cast(int(Tide::Surfer),I*37+11,I);Them.Bag=EBag::None;Them.Hat=EHat::None;Them.Shoe=EShoe::Bare;
        const bool Glad=G.Do==FSurfGame::Air||(S.CardsAt>0&&S.Clock-S.CardsAt<2);FPose Seat=Act(EAct::Sit,Time,I*7+3);Perch(Seat,Them,44,EAct::Sit);Seat[KneesOut]=34;Foot(Seat,-1,12,16,0,20,10);Foot(Seat,1,12,16,0,20,10);if(Glad)for(int E:{-1,1}){Reach(Seat,E,V(8,E*30,140+4*FMath::Sin(Time*8+I)),22);Palm(Seat,E,170);Seat[Mirth]=1;}
        P.Scene->Crowd->Show(UIslandCrowd::Extra(36,I),Them,Seat,FTransform(Lie,On-Lie.GetUpVector()*42-Lie.GetForwardVector()*20));
    }
    DrawWater(P);
}
}

// ---------------------------------------------------------------- what the player reads
namespace
{
P2 OnScreen(AHarborHUD& UI,const V& At){const V Q=UI.Surface()->Project(At);return P2(Q.X/UI.Sc,Q.Y/UI.Sc);}
void Circle(AHarborHUD& UI,double X,double Y,double R,double From,double To,double Thick,uint32 K,double Alpha=1)
{
    const int Count=FMath::Max(2,FMath::CeilToInt((To-From)*48));P2 Last=P2::ZeroVector;for(int I=0;I<=Count;++I){const double A=(FMath::Lerp(From,To,double(I)/Count)-.25)*2*PI;const P2 At(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R);if(I)UI.Stroke(Last.X,Last.Y,At.X,At.Y,Thick,K,Alpha);Last=At;}
}
FString Mark(double X){return X>=9.95?FString(TEXT("10")):FString::Printf(TEXT("%.1f"),X);}
}
namespace Harbor
{
void SurfScreen(AHarborHUD& UI,const FParty& R)
{
    auto& P=*UI.Captain;const auto& G=R.Surf;auto& S=Surf;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;UI.Mx=P.Cursor.X/UI.Sc;UI.My=P.Cursor.Y/UI.Sc;
    UI.Mask(6,0,0,UI.W,150,0x0a1a24,.34);if(G.Fear()>0)UI.Mask(5,0,UI.H-240,UI.W,240,0xffffff,.30*G.Fear());
    // ---- which wave, how long still, how fast, worth how much
    {
        const double X=UI.W*.5;UI.Shade(X-42,18,84,84,42,.24);UI.Dot(X,60,42,Fresh,.98);const double Left=G.Do==FSurfGame::Out?0:FMath::Clamp(G.Left/FSurfGame::Long,0.,1.);Circle(UI,X,60,34,0,1,6,Rule);if(Left>.004)Circle(UI,X,60,34,0,Left,7,Left<.2?Coral:Sea);
        UI.Txt(N(G.Wave+1),X-7,58,30,Ink,1,0,1,true);UI.Txt(TEXT("/3"),X+13,65,15,Muted,1,0,1,true);
        const double Lx=X-62-208;UI.Round(Lx,38,208,44,18,Fresh,.97);UI.Txt(TEXT("速度"),Lx+18,60.5,16,Muted,0,0,1,true);const double Fast=FMath::Clamp((G.Speed-3)/8.5,0.,1.);const bool Flies=G.Speed>7.4;UI.Round(Lx+60,54,130,12,6,Rule);if(G.Do!=FSurfGame::Wait&&Fast>.02)UI.Round(Lx+60,54,FMath::Max(12.,130*Fast),12,6,Flies?Gold:Sea);
        UI.Round(X+62,38,176,44,18,Fresh,.97);UI.Icon(Harbor::Surfboard,X+88,60,32);UI.Txt(Mark(S.GotShown),X+112,60.5,20+S.Pop*5,S.Pop>.1?Amber:Ink,0,0,1,true);
    }
    {const double A=UI.Hover(28,28,100,40,TEXT("PartyQuit"),0);UI.Round(28,28,100,40,16,Deep,.6+.3*A);UI.Txt(TEXT("退出"),78,48.5,16,White,1,0,1,true);}
    // ---- the others have had their turn
    {
        struct FRow {FString Name;int Face;double Score;bool Me;};TArray<FRow> Row;Row.Add({TEXT("你"),-1,G.Total(),true});for(const auto& One:G.Rivals)Row.Add({One.Name,One.Face,One.Score,false});Row.StableSort([](const FRow& A,const FRow& B){return A.Score>B.Score;});
        const double Y=92,High=54+Row.Num()*38;UI.Shade(24,Y,256,High,22,.24);UI.Round(24,Y,256,High,22,Fresh,.96);UI.Txt(TEXT("冲浪赛"),44,Y+22,15.5,Muted,0,0,1,true);UI.Txt(TEXT("3 道浪"),260,Y+22.5,13.5,Ghost,2);
        for(int I=0;I<Row.Num();++I)
        {
            const uint32 Key=0x5afe+GetTypeHash(Row[I].Name);const double Goal=Y+54+I*38;double& U=UI.Motion.FindOrAdd(Key,Goal);U=P.Subtle?Goal:FMath::FInterpTo(U,Goal,UI.Dt,7.);if(Row[I].Me)UI.Round(32,U-17,240,34,12,0xfff1cc);
            UI.Txt(N(I+1),46,U,16,I==0?Amber:Ghost,1,0,1,true);if(Row[I].Face>=0)UI.Face(Row[I].Face,72,U,31);else UI.Icon(Crown,72,U,25);UI.Txt(Row[I].Name,92,U,15,Ink,0,104,1,true);UI.Txt(Row[I].Me&&!G.Cards.Num()?FString(TEXT("—")):FString::Printf(TEXT("%.1f"),Row[I].Score),262,U,16,Ink,2,60,1,true);
        }
    }
    // ---- the ring that closes when the wave is there
    if(R.Stage==2&&G.Do==FSurfGame::Wait&&G.Due<FSurfGame::Ring+.35)
    {
        const P2 At=OnScreen(UI,S.Deck+V(0,0,55));const double T=FMath::Clamp(G.Due/FSurfGame::Ring,0.,1.),In=FMath::Clamp((FSurfGame::Ring+.35-G.Due)*3.5,0.,1.);const bool Now=FMath::Abs(G.Due)<=FSurfGame::Fine;const uint32 K=Now?Gold:White;
        Circle(UI,At.X,At.Y,70,0,1,Now?9:5,K,In);if(T>0)Circle(UI,At.X,At.Y,70+T*190,0,1,4,White,In*(1-.5*T));
        const FString Key=S.ByMouse?TEXT("左键"):TEXT("空格");const double Kx=At.X,Ky=At.Y+112;UI.Round(Kx-34,Ky-19+(Now?3:0),68,38,11,Now?Gold:White,In);UI.Txt(Key,Kx,Ky+(Now?3:0),17,Ink,1,0,In,true);
    }
    // ---- two arrows on the side he is heading for: pale while the board still runs by itself, gold as soon as the hand decides
    if(R.Stage==2&&G.Do==FSurfGame::Ride&&G.Wave<2&&G.Stunts<6)
    {
        const double In=FMath::Clamp((G.Settled-.5)*2.5,0.,1.)*FMath::Clamp((FSurfGame::Calm+3.6-G.Settled)*1.8,0.,1.),Free=FMath::SmoothStep(FSurfGame::Calm,FSurfGame::Calm+FSurfGame::Handing,G.Settled);
        if(In>0)
        {
            const P2 Head=OnScreen(UI,S.Deck+V(0,0,95)),Back=OnScreen(UI,S.Deck+V(0,0,95)-Place3(S.Down)*100);const double X=Head.X+(Back.X>Head.X?-1:1)*136,Hop=P.Subtle?0:7*Free*FMath::Abs(FMath::Sin(S.Clock*4.2));
            for(double W:{-1.,1.}){const double Y=Head.Y+W*(30+Hop);for(int Pass=0;Pass<2;++Pass)for(double E:{-1.,1.})UI.Stroke(X+E*22,Y-W*4,X,Y+W*16,Pass?9:15,Pass?(Free>.45?Gold:White):Deep,In*(Pass?.92:.45));}
        }
    }
    // ---- words
    for(const auto& Note:R.Notes)
    {
        const double Age=R.Clock-Note.Born,Alpha=FMath::Clamp((1.35-Age)*2.8,0.,1.);if(Alpha<=0||Note.Text.IsEmpty())continue;const bool Great=Note.Kind==FPartyNote::Great,Bad=Note.Kind==FPartyNote::Bad;
        // Beside his head on the side of the foam, where he is not going.
        const double Pop=P.Subtle?1.:1+.35*FMath::Max(0.,1-Age*6),Size=(Great?38:Bad?30:27)*Pop,Wide=UI.Len(Note.Text,Size,0,true)+44;const P2 Head=OnScreen(UI,S.Deck+V(0,0,135)),Back=OnScreen(UI,S.Deck+V(0,0,135)-Place3(S.Down)*100);const double E=Back.X>Head.X?1:-1;
        P2 At(Head.X+E*(92+Wide*.5),Head.Y-22-30*Age);if(At.X+Wide*.5>UI.W-24||At.X-Wide*.5<300){At.X=FMath::Clamp(At.X,300+Wide*.5,UI.W-24-Wide*.5);At.Y=Head.Y-128-30*Age;}At.Y=FMath::Clamp(At.Y,196.,UI.H-170.);
        UI.Round(At.X-Wide*.5,At.Y-Size*.78,Wide,Size*1.56,Size*.78,Bad?0xc93c40:Great?Gold:Deep,Alpha*.93);UI.Txt(Note.Text,At.X,At.Y+.5,Size,Great?0x4a3200:White,1,0,Alpha,true);
    }
    // ---- the beach takes part
    if(const double Age=S.Clock-S.FellAt;Age>.18&&Age<1.75)
    {
        static const TCHAR* Cries[][2]={{TEXT("哎哟！"),TEXT("没事吧？")},{TEXT("哎哟喂！"),TEXT("喝了几口？")},{TEXT("哎哟！"),TEXT("板子还在！")}};const auto& Cry=Cries[G.Falls%3];const P2 Beach=OnScreen(UI,Place3(S.Home-S.Fore*2600,SeaTop(P)+260));
        for(int I=0;I<2;++I){const double T=Age-.18-I*.30;if(T<=0)continue;const double A=FMath::Clamp(FMath::Min(T*7,(1.75-Age)*3.5),0.,1.),Size=I?21:26,Wide=UI.Len(Cry[I],Size,0,true)+36,X=FMath::Clamp(Beach.X+(I?150:-90),330.+Wide*.5,UI.W-60-Wide*.5),Y=FMath::Clamp(Beach.Y-30-I*34,150.,UI.H*.42)-(P.Subtle?0:14*FMath::Min(1.,T*2));UI.Shade(X-Wide*.5,Y-Size*.75,Wide,Size*1.5,Size*.75,.2*A);UI.Round(X-Wide*.5,Y-Size*.75,Wide,Size*1.5,Size*.75,Fresh,.96*A);UI.Txt(Cry[I],X,Y+.5,Size,Ink,1,0,A,true);}
    }
    // ---- the boy with the megaphone calls out what comes
    if(const double Age=S.Clock-S.ToldAt;Age<1.9&&S.Told>=0&&(G.Do==FSurfGame::Ride||G.Do==FSurfGame::Air||G.Do==FSurfGame::Rise))
    {
        static const TCHAR* Calls[][3]={{TEXT("前面要塌，往下冲！"),TEXT("快快快，冲下去！"),TEXT("要塌了！")},{TEXT("要卷了，压低点！"),TEXT("低头！钻过去！"),TEXT("卷了卷了！")},{TEXT("有个坡，冲上去！"),TEXT("坡来了，起飞！"),TEXT("飞！")}};
        const FString Text=Calls[FMath::Clamp(S.Told,0,2)][FMath::Clamp(G.Wave,0,2)];const double In=P.Subtle?1.:FMath::Clamp(Age*6,0.,1.),A=In*FMath::Clamp((1.9-Age)*4,0.,1.),Wide=UI.Len(Text,23,0,true)+92,X=UI.W*.5-Wide*.5,Y=112+(1-In)*-14;
        UI.Shade(X,Y,Wide,52,26,.24*A);UI.Round(X,Y,Wide,52,26,Fresh,.97*A);UI.Dot(X+28,Y+26,24,Leaf,A);UI.Face(5,X+28,Y+25,46,A);UI.Txt(Text,X+62,Y+26.5,23,S.Told==1?Sea:S.Told==0?Red:Amber,0,0,A,true);
    }
    // ---- one line that says what to do now, until he has shown that he can
    {
        const TCHAR* Say=nullptr;
        if(R.Stage==1||(R.Stage==2&&G.Do==FSurfGame::Wait)){if(G.Wave==0&&G.Stunts==0)Say=TEXT("白圈合上时按空格");}
        else if(G.Do==FSurfGame::Air){if(G.Spins==0&&G.Wave<2)Say=TEXT("按住空格旋转，落水前松开");}
        else if(G.Do==FSurfGame::Ride&&G.Wave==0&&G.Stunts<4)Say=TEXT("W 向上，S 向下，冲过浪尖起飞");
        if(Say&&S.Hint!=Say&&S.HintIn<=.02)S.Hint=Say;const bool Same=Say&&S.Hint==Say;S.HintIn=P.Subtle?double(Same):FMath::Clamp(S.HintIn+(Same?UI.Dt*5:-UI.Dt*7),0.,1.);if(P.Subtle&&Say)S.Hint=Say;
        if(S.HintIn>.02){const double A=S.HintIn,Wide=UI.Len(S.Hint,21,0,true)+56,X=UI.W*.5-Wide*.5,Y=UI.H-78+(1-A)*12;UI.Round(X,Y,Wide,46,23,Deep,.86*A);UI.Txt(S.Hint,UI.W*.5,Y+23.5,21,White,1,0,A,true);}
    }
    // ---- three cards, the mean one last
    if(const double Age=S.Clock-S.CardsAt;Age<(R.Stage==2&&G.Wave==FSurfGame::Waves-1&&G.Cards.Num()==FSurfGame::Waves?9.:4.4)&&G.Cards.Num())
    {
        static constexpr int Faces[]={0,2,3};const auto& Card=G.Cards.Last();const double Gone=G.Do==FSurfGame::Wait?FMath::Clamp((1.9-G.Due)*2.5,0.,1.):0;
        for(int I=0;I<3;++I)
        {
            const double T=FMath::Clamp((Age-I*.28)*3.2,0.,1.),E=P.Subtle?FMath::Min(1.,T*2):T<1?1-FMath::Pow(1-T,3)*(1-T*1.2):1.,X=UI.W*.5+(I-1)*150,Y=UI.H-66+(1-E+Gone)*210;if(T<=0)continue;
            UI.Dot(X,Y,43,White);UI.Dot(X,Y,39,I==0?Blush:I==1?Sky:Butter);UI.Face(Faces[I],X,Y,82);UI.Shade(X-49,Y-118,98,68,12,.28);UI.Round(X-49,Y-118,98,68,12,Fresh);UI.Txt(I==1?Mark(Card.Give[I]):Card.Give[I]==FMath::FloorToDouble(Card.Give[I])?N(int(Card.Give[I])):Mark(Card.Give[I]),X,Y-83.5,38,I==2?Red:Ink,1,0,1,true);
        }
    }
    // ---- the picture is cut here, as on television
    if(S.Wipe<.62)
    {
        const double T=S.Wipe/.62;if(P.Subtle)UI.Rect(0,0,UI.W,UI.H,0x0f1f29,1-T);
        else for(int I=0;I<3;++I){const double E=FMath::SmoothStep(0.,1.,FMath::Clamp(T*1.25-I*.12,0.,1.)),X=-UI.W*.35+E*UI.W*1.75,W0=UI.W*(I==1?.95:1.1);static constexpr uint32 Dye[]={0x12b5a6,0xffffff,0xff6b5b};const P2 Points[]={{X-W0*.0,-10.},{X+W0*.35,-10.},{X+W0*.13,UI.H+10},{X-W0*.0,-10.},{X+W0*.13,UI.H+10},{X-W0*.22,UI.H+10}};const double One[]={1,1,1,1,1,1};if(E>0&&E<1)UI.Fan(Points,One,Dye[I]);}
    }
}
}
