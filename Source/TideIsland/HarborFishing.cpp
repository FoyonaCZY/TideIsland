#include "HarborFishing.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandAngling.h"
#include "IslandBuildKit.h"
#include "IslandCrowd.h"
#include "IslandFishModels.h"
#include "IslandFx.h"
#include "IslandMuseum.h"
#include "IslandPose.h"
#include "IslandSound.h"
#include "IslandStage.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "ProceduralMeshComponent.h"

using namespace Harbor;
using Tide::EAngle;
using Tide::EMiss;
using Tide::FAngleNote;
using Tide::FAngling;
using Tide::FShade;
using Tide::Unit;

namespace
{
using V=FVector;
using P2=FVector2D;
using FMesh=Tide::Clay::Batch;
using Tide::Clay::Mix;
namespace Folk=Tide::Folk;
enum EWet : int {UnderWater,Froth,Shining,Thread};       // UV0.x of M_Shoal

struct FAnglerRing {P2 At=P2::ZeroVector;double Born=0,Size=80,Life=1.2,Power=1;};
struct FAnglerWake {P2 At=P2::ZeroVector;double Born=0,Power=1;};
struct FAnglerView
{
    TWeakObjectPtr<ACoastalScene> Scene;TWeakObjectPtr<UProceduralMeshComponent> Dry,Wet;TWeakObjectPtr<UMaterialInterface> Paint;
    Tide::FAngleHand Hand;bool Ignore=false,KeyAim=false,Was=false,ByMouse=false;P2 Cursor=P2::ZeroVector;
    Folk::FPose Shown;bool Posed=false;
    double Yaw=0,RodPitch=52,RodYaw=0,Bend=0,Crank=0,Shake=0,Jolt=0,Danger=0,Loose=0;
    V Tip=V::ZeroVector,Hang=V::ZeroVector,HangSpeed=V::ZeroVector,Release=V::ZeroVector,Mouth=V::ZeroVector,Hands=V::ZeroVector;
    TArray<FAnglerRing> Rings;TArray<FAnglerWake> Trail;double NextRing=0,NextWake=0,NextTick=0,NextCreak=0,NextTrail=0;
    bool Quiet=false;P2 Place=P2::ZeroVector;double Lull=0;   // Quiet: signs and guests around Place step aside. Lull: the school has gone
    double Way=0,Far=1.6,Slant=24,ShowYaw=0;               // what the camera follows, eased. Slant: how far it looks past the line, in degrees
    TArray<int> Hidden;int Epoch=-1;
    double Counted=0;int Counts=0;
    Tide::FAngler Bot;bool Auto=false;int Force=-1,ForceLength=0;
} AnglerView;

double Ease0(double Rate,double Dt){return 1.-FMath::Exp(-Rate*Dt);}
double Deg(double R){return FMath::RadiansToDegrees(R);}

// ---------------------------------------------------------------- the sea as the material draws it (Scripts/Waves.py)
struct FSeaNow {double Clock=0,Wind=1,Level=0;int Island=0;};
double SeaNoise(double X,double Y)
{
    auto H=[](int32 A,int32 B){uint32 N=uint32(A)*1973u+uint32(B)*9277u;N=(N<<13)^N;N=N*(N*N*15731u+789221u)+1376312589u;return double(N&0x00ffffffu)/16777215.;};
    const int32 A=FMath::FloorToInt32(X),B=FMath::FloorToInt32(Y);double U=X-A,W=Y-B;U=U*U*(3-2*U);W=W*W*(3-2*W);
    return FMath::Lerp(FMath::Lerp(H(A,B),H(A+1,B),U),FMath::Lerp(H(A,B+1),H(A+1,B+1),U),W);
}
FSeaNow SeaNow(const AIslandCaptain& P)
{
    FSeaNow S;S.Clock=P.GetWorld()->GetTimeSeconds();S.Island=P.Game.S.Local;S.Level=P.Scene?P.Scene->WaterHeight:0;
    if(P.Scene&&P.Scene->MoodValues)if(const auto* Values=P.GetWorld()->GetParameterCollectionInstance(P.Scene->MoodValues)){FLinearColor Blow;if(Values->GetVectorParameterValue(TEXT("Wind"),Blow))S.Wind=Blow.B;}
    return S;
}
double SeaLift(const FSeaNow& S,const P2& Tile)
{
    const double Shore=Tide::Coast(S.Island,Tile),Roam=SeaNoise(Tile.X*Unit*.00085,Tile.Y*Unit*.00085)-.5,Phase=S.Clock*1.02-Shore*3.3+Roam*7.5;
    return S.Level+FMath::Lerp(3.6,9.,FMath::Clamp((S.Wind-.7)/1.9,0.,1.))*FMath::Exp(FMath::Min(Shore,0.)*.30)*(.74+.26*FMath::Sin(S.Clock*.23+Roam*9.))*FMath::Sin(Phase);
}
V OnSea(const FSeaNow& S,const P2& Tile,double Up=0){return V(Tile.X*Unit,Tile.Y*Unit,SeaLift(S,Tile)+Up);}

// ---------------------------------------------------------------- flat things on the water
int WetVertex(FMesh& W,const V& At,uint32 K,double Alpha,int Kind,double U=0)
{
    const int I=W.Vertex(At,V::UpVector,K,P2(Kind,U));W.Col[I].A=uint8(FMath::Clamp(Alpha*255.,0.,255.));return I;
}
void WetQuad(FMesh& W,int A,int B,int D,int E){W.TriangleIndex(A,B,D);W.TriangleIndex(A,D,E);}
void Ripple(FMesh& W,const FSeaNow& S,const P2& At,double Radius,double Wide,uint32 K,double Alpha,int Kind=Froth,int Steps=30)
{
    int Old[3]={0,0,0},First[3]={0,0,0};
    for(int I=0;I<=Steps;++I)
    {
        int Now[3];
        if(I<Steps)
        {
            const double A=I*2*PI/Steps;const P2 Way(FMath::Cos(A),FMath::Sin(A));
            for(int J=0;J<3;++J){const P2 Q=At+Way*(Radius+(J-1)*Wide)/Unit;Now[J]=WetVertex(W,OnSea(S,Q,3.5),K,J==1?Alpha:0,Kind,J==1?1:0);}
        }
        else for(int J=0;J<3;++J)Now[J]=First[J];
        if(I){WetQuad(W,Old[0],Old[1],Now[1],Now[0]);WetQuad(W,Old[1],Old[2],Now[2],Now[1]);}
        else for(int J=0;J<3;++J)First[J]=Now[J];
        for(int J=0;J<3;++J)Old[J]=Now[J];
    }
}
void Blot(FMesh& W,const V& At,const V& X,const V& Y,double Radius,uint32 K,double Alpha,int Kind,int Steps=10) // a soft disc
{
    const int M=WetVertex(W,At,K,Alpha,Kind,1);int Last[2]={0,0},First[2]={0,0};
    for(int I=0;I<=Steps;++I)
    {
        int Now[2];
        if(I<Steps){const double A=I*2*PI/Steps;const V D=X*FMath::Cos(A)+Y*FMath::Sin(A);Now[0]=WetVertex(W,At+D*Radius*.72,K,Alpha,Kind,1);Now[1]=WetVertex(W,At+D*Radius,K,0,Kind,0);}
        else {Now[0]=First[0];Now[1]=First[1];}
        if(I){W.TriangleIndex(M,Last[0],Now[0]);WetQuad(W,Last[0],Last[1],Now[1],Now[0]);}else {First[0]=Now[0];First[1]=Now[1];}
        Last[0]=Now[0];Last[1]=Now[1];
    }
}
// A fish seen from above through the water: half widths from the nose to the end of the tail, in lengths.
constexpr int ShadeCuts=12;
void DrawShade(FMesh& W,const FSeaNow& S,int Species,const P2& At,double Way,double Size,double Swim,double Alpha,double Under)
{
    static const double Shape[7][ShadeCuts+1]={
        {.004,.070,.108,.130,.134,.128,.112,.086,.058,.035,.032,.072,.096},   // fish
        {.004,.030,.036,.038,.038,.038,.037,.035,.031,.026,.020,.013,.004},   // eel, belt
        {.004,.12,.21,.27,.29,.27,.23,.17,.10,.055,.045,.085,.105},           // flounder
        {.004,.07,.19,.30,.385,.33,.15,.045,.025,.018,.014,.010,.005},        // skate
        {.24,.38,.47,.50,.50,.47,.42,.36,.29,.22,.15,.09,.03},                // crab, drawn half as long
        {.03,.055,.07,.06,.082,.104,.106,.100,.090,.120,.140,.078,.004},      // squid
        {.004,.11,.18,.21,.22,.21,.18,.135,.09,.06,.06,.085,.095}};           // round ones
    const int Kind=Species==8||Species==11?1:Species==10?2:Species==21?3:Species==17?4:Species==13||Species==14?5:Species==12||Species==15||Species==26||Species>=Tide::RealFish?6:0;
    if(Alpha<=.01)return;
    const double Long=Size*(Kind==4?.45:1.),Swing=Kind==1?.55:Kind==3||Kind==4?.05:.28,Turns=Kind==1?1.2:.62,Fat=1.+.12*Under;
    const uint32 K=Mix(Mix(0x0a2a3a,Species<Tide::RealFish?Tide::FishInfo(Species).Back:0x24333a,.34),0x0e4a63,Under*.45);
    const P2 Fore(FMath::Cos(Way),FMath::Sin(Way)),Left(-Fore.Y,Fore.X);
    // The water is nearly flat over the length of a fish: measure it at three points.
    const double H0=SeaLift(S,At),Hx=SeaLift(S,At+Fore*.2)-H0,Hy=SeaLift(S,At+Left*.2)-H0;
    auto Put=[&](double Ahead,double Aside,double A){const P2 Q=At+(Fore*Ahead+Left*Aside)/Unit;return WetVertex(W,V(Q.X*Unit,Q.Y*Unit,H0+(Hx*Ahead+Hy*Aside)/(Unit*.2)+2.6),K,A,UnderWater);};
    int Old[5]={0,0,0,0,0};double Side=0,Turn=0;const double Rim=4.5+Size*.035+Under*9;
    for(int I=0;I<=ShadeCuts;++I)
    {
        const double T=double(I)/ShadeCuts,E=FMath::Pow(FMath::Max(0.,(T-.12)/.88),1.3);
        Turn=Swing*E*FMath::Sin(Swim-2*PI*Turns*T);if(I)Side-=FMath::Sin(Turn)*Long/ShadeCuts;
        const double Ahead=(.5-T)*Long,Half=Shape[Kind][I]*Size*Fat;const int Now[5]={Put(Ahead,Side-Half-Rim,0),Put(Ahead,Side-Half,Alpha),Put(Ahead,Side,Alpha),Put(Ahead,Side+Half,Alpha),Put(Ahead,Side+Half+Rim,0)};
        if(I)for(int J=0;J<4;++J)WetQuad(W,Old[J],Old[J+1],Now[J+1],Now[J]);
        for(int J=0;J<5;++J)Old[J]=Now[J];
    }
}
// White water behind something that swims fast under the surface: two arms that spread and fade.
void DrawWake(FMesh& W,const FSeaNow& S,const TArray<FAnglerWake>& Trail,double Now,double Size)
{
    constexpr double Life=1.05;int Old[6]={};bool Any=false;
    for(int I=Trail.Num()-1;I>=0;--I)
    {
        const double Age=(Now-Trail[I].Born)/Life;if(Age>1)break;
        const P2 Way=(Trail[FMath::Min(Trail.Num()-1,I+1)].At-Trail[FMath::Max(0,I-1)].At).GetSafeNormal();if(Way.IsZero()){Any=false;continue;}
        const P2 Left(-Way.Y,Way.X);const double Half=(Size*.08+Age*Size*.40)/Unit,Al=Trail[I].Power*(1-Age);static const double At[]={-1.2,-.96,-.55,.55,.96,1.2},Of[]={0,1.,.22,.22,1.,0};
        int Now0[6];for(int J=0;J<6;++J)Now0[J]=WetVertex(W,OnSea(S,Trail[I].At+Left*Half*At[J],3.2),0xf2fcff,Al*Of[J],Froth,Of[J]);
        if(Any)for(int J=0;J<5;++J)WetQuad(W,Old[J],Old[J+1],Now0[J+1],Now0[J]);
        for(int J=0;J<6;++J)Old[J]=Now0[J];Any=true;
    }
}
// A thread that always faces the lens and never gets thinner than a pixel.
void DrawThread(FMesh& W,TArrayView<const V> Path,const V& Eye,double Pixel,uint32 K,double Alpha,double Half=.35)
{
    int Old[2]={0,0};
    for(int I=0;I<Path.Num();++I)
    {
        const V Dir=(Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(0,I-1)]).GetSafeNormal(),To=Eye-Path[I];
        const V Side=V::CrossProduct(Dir,To.GetSafeNormal()).GetSafeNormal()*FMath::Max(Half,To.Size()*Pixel*.72);
        const int Now[2]={WetVertex(W,Path[I]+Side,K,Alpha,Thread),WetVertex(W,Path[I]-Side,K,Alpha,Thread)};
        if(I)WetQuad(W,Old[0],Old[1],Now[1],Now[0]);Old[0]=Now[0];Old[1]=Now[1];
    }
}
TArray<V> Slack(const V& A,const V& B,double Sag,int Steps=14)
{
    TArray<V> Path;for(int I=0;I<=Steps;++I){const double T=double(I)/Steps;Path.Add(FMath::Lerp(A,B,T)-V(0,0,Sag*4*T*(1-T)));}return Path;
}

// ---------------------------------------------------------------- drops and foam from the shared effects
void Spray(AIslandCaptain& P,const V& At,double Size,int Drops,double Up=1)
{
    auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;if(!Fx)return;
    using namespace Tide::Fx;
    static FRandomStream Dice(77);if(P.Subtle)Drops/=2;
    for(int I=0;I<3;++I){FMote R;R.Look=float(int(Tide::Fx::Foam)+int(Tide::Fx::Flat));R.Life=float(.8+I*.22);R.Tint=float(0xf4fdff);R.From=float(Size*.2);R.To=float(Size*(.8+I*.4));R.Power=float(.85-I*.2);Fx->Throw(R,At+V(0,0,3),I*.10);}
    for(int I=0;I<Drops;++I)
    {
        const double A=Dice.FRand()*2*PI,F=.25+Dice.FRand()*.75;FMote M;M.Look=float(int(Tide::Fx::Drop)+int(Tide::Fx::Along));M.Life=float(.5+Dice.FRand()*.35);M.Tint=float(0xbdeaf6);
        M.Speed=FVector3f(V(FMath::Cos(A)*F*Size*1.3,FMath::Sin(A)*F*Size*1.3,Size*(2.2+Dice.FRand()*2.8)*Up));M.Weight=980;M.From=float(2.2+Dice.FRand()*2.6+Size*.012);M.To=M.From*.6f;
        Fx->Throw(M,At+V(FMath::Cos(A),FMath::Sin(A),0)*Size*.12,Dice.FRand()*.06);
    }
}
void AddRing(const P2& At,double Size,double Life=1.2,double Power=1){auto& R=AnglerView.Rings.AddDefaulted_GetRef();R.At=At;R.Born=-1;R.Size=Size;R.Life=Life;R.Power=Power;}
void Cue(AIslandCaptain& P,EFishCue What,float Gain=1,float Pitch=1){if(P.Audio&&!P.Testing)P.Audio->Cue(What,Gain,Pitch);}

bool AnglerLayers(AIslandCaptain& P)
{
    auto& W=AnglerView;auto* S=P.Scene.Get();if(!S)return false;
    if(W.Scene.Get()!=S||!W.Dry.IsValid()||!W.Wet.IsValid())
    {
        W.Scene=S;W.Dry=S->MakeLayer();W.Wet=S->MakeLayer();W.Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Shoal.M_Shoal"));
        W.Wet->SetTranslucentSortPriority(1);
    }
    return true;
}
void ShowHouses(AIslandCaptain& P)
{
    if(P.Scene)for(int I:AnglerView.Hidden)if(P.Scene->Houses.IsValidIndex(I)&&P.Scene->Houses[I])P.Scene->Houses[I]->SetVisibility(true);
    AnglerView.Hidden.Reset();
}
// Nothing stands between the lens and the water.
void ClearSight(AIslandCaptain& P)
{
    ShowHouses(P);if(!P.Scene)return;
    const auto& A=P.Angling;const auto Lens=FishingView(P);const P2 Back(-FMath::Cos(FMath::DegreesToRadians(Lens.Yaw)),-FMath::Sin(FMath::DegreesToRadians(Lens.Yaw))),Side(-Back.Y,Back.X);
    const auto& Places=P.Game.Here().Places;
    for(int I=0;I<Places.Num()&&I<P.Scene->Houses.Num();++I)
    {
        const P2 Off=Tide::Pt(Places[I].Cell)-A.Stand;const double Behind=P2::DotProduct(Off,Back),Wide=FMath::Abs(P2::DotProduct(Off,Side));
        if(Behind>.35&&Behind<4.2&&Wide<1.1+Behind*.62&&!Tide::OpenTile(Places[I].Kind)&&P.Scene->Houses[I]){P.Scene->Houses[I]->SetVisibility(false);AnglerView.Hidden.Add(I);}
    }
}

// Whatever is this much closer to the lens than the boss is cut away: palm crowns, signs, gulls.
double CutBefore(const AIslandCaptain& P){return P.Angling.Stage==EAngle::Show?115:150;}
P2 LensPlace(const FFishingLens& Q){const double R=FMath::DegreesToRadians(Q.Yaw);return Q.At-P2(FMath::Cos(R),FMath::Sin(R))*(Q.Reach*FMath::Cos(FMath::DegreesToRadians(Q.Pitch))/Unit);}
// How much of the picture beyond the boss is open water, 0..1.
double SeaInView(const AIslandCaptain& P,const FFishingLens& Q)
{
    const auto& L=P.Game.Here();const P2 Eye=LensPlace(Q);const double R=FMath::DegreesToRadians(Q.Yaw);const P2 Fore(FMath::Cos(R),FMath::Sin(R)),Right(-Fore.Y,Fore.X);int Sum=0,All=0;
    for(int I=0;I<6;++I)for(int J=-4;J<=4;++J){const double D=2.4+I*.55;Sum+=Tide::Wet(L,Eye+Fore*D+Right*(J*.1*D));++All;}
    return double(Sum)/All;
}
// How much stands between the lens and him, 0..1: lamps, benches, railings. The effects system keeps a height map of every building.
double InTheWay(const AIslandCaptain& P,const FFishingLens& Q)
{
    const auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;if(!Fx)return 0;
    const V Feet=Tide::WorldAt(P.Game.S.Local,P.Angling.Stand,0);const P2 Eye=LensPlace(Q)*Unit;
    const V From(Eye.X,Eye.Y,Tide::WorldAt(P.Game.S.Local,Q.At,Q.Lift).Z-Q.Reach*FMath::Sin(FMath::DegreesToRadians(Q.Pitch))),Way=(Feet-From).GetSafeNormal2D(),Side(-Way.Y,Way.X,0);
    static constexpr double Wide[]={0,0,-62,62,0},High[]={150,100,100,100,60},Worth[]={.34,.26,.15,.15,.10};double Sum=0;const double Cut=CutBefore(P);
    for(int I=0;I<5;++I)
    {
        const V To=Feet+Side*Wide[I]+V(0,0,High[I]),Line=From-To;const double Long=Line.Size();
        for(double D=42;D<FMath::Min(Long-20,420.);D+=13){const V At=To+Line*(D/Long);if(Fx->Top(P2(At))>At.Z+3){Sum+=Worth[I]*(D<Cut?1.:.45);break;}} // what is cut away still leaves an edge
    }
    return Sum;
}
double PickSlant(const AIslandCaptain& P)
{
    auto& W=AnglerView;const double Way=W.Way,Far0=W.Far;double Best=24,Most=-1e9;W.Far=1.75;W.Way=P.Angling.Sea;
    for(double Side:{1.,-1.})for(double Much:{24.,17.,32.}){W.Slant=Much*Side;const auto Lens=FishingView(P);const double Score=SeaInView(P,Lens)-FMath::Abs(Much-24)*.006-InTheWay(P,Lens)*.35;if(Score>Most+.01){Most=Score;Best=W.Slant;}}
    W.Way=Way;W.Far=Far0;return Best;
}
double PickShow(const AIslandCaptain& P) // the sea behind him, not the quay, and no lamp post before his nose
{
    auto& W=AnglerView;const auto& A=P.Angling;double Best=0,Least=1e9;
    for(int I=-8;I<=8;++I)
    {
        W.ShowYaw=Deg(A.Sea)-W.Slant+I*11.;const double Cost=FMath::Abs(I)*.055+FMath::Max(0.,1.8-A.Open(FMath::DegreesToRadians(W.ShowYaw)))*.3+InTheWay(P,FishingView(P))*2.2;if(Cost<Least){Least=Cost;Best=W.ShowYaw;}
    }
    return Best;
}
// The signs of the fishing spot come and go with the rod.
void HushSpot(AIslandCaptain& P,bool On){auto& W=AnglerView;if(W.Quiet==On)return;W.Quiet=On;if(On)W.Place=P.Angling.Stand;if(P.Scene)P.Scene->RefreshWild(P.Game);}

// ---------------------------------------------------------------- the boss
V RestHand(int S){return V(1.5,S*30.5,66);}
void ReachTo(Folk::FPose& Q,int S,const V& To,double Elbow)
{
    const int J=S<0?Folk::HandLX:Folk::HandRX;const V D=To-RestHand(S);Q.J[J]=float(D.X);Q.J[J+1]=float(S*D.Y);Q.J[J+2]=float(D.Z);Q.J[J+3]=float(Elbow);
}
void PalmTo(Folk::FPose& Q,int S,double Pitch,double Roll){const int J=S<0?Folk::PalmLPitch:Folk::PalmRPitch;Q.J[J]=float(Pitch);Q.J[J+1]=float(Roll);Q.J[J+2]=0;Q.J[J+3]=1;}
void FeetTo(Folk::FPose& Q,int S,double X,double Y,double Yaw){const int J=S<0?Folk::FootLX:Folk::FootRX;Q.J[J]=float(X);Q.J[J+1]=float(Y);Q.J[J+4]=float(Yaw);}
double ThrowHigh(double Far){return 32+Far*.075;} // the float and the dots fly the same curve, and it stays in the picture
double InWater(int Length){return 50+Length*.108;}
double InHands(int Species,int Length){return FMath::Min(24.+Length*.085,Species==26?104.:178.);}
// How far it reaches above and below his hands, and how far to the sides, once it is lying in them.
struct FArmful {double Long=60,Below=6,Above=10,Reach=20;bool Flat=false,Claws=false,Sits=false;}; // Claws: shows its back, front up. Sits: upright on his hands
FArmful Armful(int Species,int Length)
{
    FArmful Q;if(Species<0)return Q;const FBox B=Tide::Clay::FishBulk(Species);Q.Long=InHands(Species,Length);const double K=Q.Long*.01;Q.Claws=Species==17;Q.Sits=Species==15;Q.Flat=!Q.Claws&&!Q.Sits&&Tide::Clay::LiesFlat(Species);
    Q.Below=(Q.Claws?-B.Min.X:Q.Flat?-B.Min.Y:-B.Min.Z)*K;Q.Above=(Q.Claws?B.Max.X:Q.Flat?B.Max.Y:B.Max.Z)*K;Q.Reach=FMath::Clamp((Q.Claws||Q.Sits?B.Max.Y*.75:50.)*K*.54,7.,25.);return Q;
}
double HoldHigh(const FArmful& Q){return FMath::Clamp(113.-Q.Above-FMath::Min(Q.Below*.62,34.),42.,95.);} // the face stays free
Folk::FPose AnglerPose(const AIslandCaptain& P,double Time,const V& Rod) // Rod: where it points, seen from the body
{
    using namespace Folk;const auto& A=P.Angling;const auto& W=AnglerView;
    FPose Q=Act(EAct::Idle,Time,7);Q.Left=Q.Right=EHold::None;
    auto Grip=[&](const V& G,double Along,double Reel){ReachTo(Q,1,G,10);PalmTo(Q,1,70,10);ReachTo(Q,-1,G+Rod*Along+V(0,-6,-3.5)+V(FMath::Cos(W.Crank),0,FMath::Sin(W.Crank))*4.6*Reel,16);PalmTo(Q,-1,70,46);};
    FeetTo(Q,-1,8,3,12);FeetTo(Q,1,-6,3,16);
    switch(A.Stage)
    {
    case EAngle::Load:
    {
        const double K=FMath::SmoothStep(0.,.24,A.Loaded);
        Grip(FMath::Lerp(V(20,8,86),V(5,17,119),K),9,0);Q[RibYaw]=float(17*K);Q[RibPitch]=float(-7*K);Q[HipX]=float(-4*K);Q[HeadYaw]=float(-15*K);Q[HeadPitch]=-2;Q[Mirth]=.3f;Q[BrowUp]=.3f;
        break;
    }
    case EAngle::Fly:
    {
        const double K=FMath::Clamp(A.Since*7.,0.,1.),Back=FMath::SmoothStep(.18,.5,A.Since);
        Grip(FMath::Lerp(V(35,7,106),V(20,8,86),Back),9,0);Q[RibPitch]=float(FMath::Lerp(13*K,2.,Back));Q[RibYaw]=float(FMath::Lerp(-9*K,0.,Back));Q[HipX]=float(FMath::Lerp(5*K,0.,Back));Q[HeadPitch]=-5;Q[Mirth]=.5f;
        break;
    }
    case EAngle::Wait:
    {
        double Near=0;for(const auto& S:A.Shades)if(S.Do==FShade::Look||S.Do==FShade::Nudge||S.Do==FShade::Bite)Near=1;
        Grip(V(20+Near*3,8,85+Near*2),9,0);Q[HeadPitch]=float(7+Near*3);Q[BrowUp]=float(Near*.8);Q[RibPitch]=float(2+Near*5);Q[Mirth]=.2f;
        break;
    }
    case EAngle::Fight:
    {
        const double T=FMath::Clamp(A.Tension,0.,1.2),J=A.Strain*3.2;
        Grip(V(18-5*T,8+A.Lean*6,87+5*T)+V(FMath::Sin(Time*47.)*J,0,FMath::Cos(Time*53.)*J),8,A.Reeling?1:.25);
        Q[RibPitch]=float(-3-11*T);Q[HipX]=float(-2-6*T);Q[HipZ]=float(-3-4*T);Q[KneesOut]=float(7*T);Q[RibYaw]=float(A.Lean*15);Q[RibRoll]=float(A.Lean*-7);Q[HeadPitch]=8;Q[HeadYaw]=float(A.Lean*-9);
        Q[Mirth]=float(.35-T*.55);Q[BrowUp]=float(-.8*T);Q[Talking]=float(FMath::Clamp(A.Strain*1.4,0.,.6));FeetTo(Q,-1,13,4,8);FeetTo(Q,1,-10,5,20);
        break;
    }
    case EAngle::Haul:
        Grip(V(9,8,100),8,0);Q[RibPitch]=-15;Q[HipX]=-8;Q[HipZ]=-5;Q[HeadPitch]=-7;Q[Mirth]=.9f;Q[Talking]=.55f;Q[BrowUp]=.8f;FeetTo(Q,-1,13,4,8);FeetTo(Q,1,-10,5,20);
        break;
    case EAngle::Show:
    {
        const int Id=A.Got.Species;const auto Load=Armful(Id,A.Got.Length);const double Heave=Tide::IsRubbish(Id)?.2:FMath::Clamp((Load.Long-70)/90.,0.,1.),High=HoldHigh(Load);
        const double Up=FMath::Sin(FMath::Clamp(A.Since*3.4,0.,1.)*PI*.5)*(1.+.16*FMath::Sin(FMath::Clamp(A.Since*3.4,0.,1.)*PI));
        for(int S:{-1,1}){ReachTo(Q,S,V(FMath::Lerp(16.,29.,Up),S*Load.Reach,FMath::Lerp(High-20,High,Up)+FMath::Sin(Time*2.1)*.7),18);PalmTo(Q,S,84,0);}
        Q[RibPitch]=float(-4-7*Heave);Q[HipX]=float(-4*Heave);Q[HeadPitch]=-3;Q[HeadRoll]=float(5*FMath::Sin(Time*.9));
        if(Tide::IsRubbish(Id)){Q[Mirth]=-.25f;Q[BrowUp]=.7f;Q[HeadPitch]=13;Q[HeadRoll]=9;}
        else {Q[Mirth]=1;Q[EyesHappy]=FMath::Fmod(A.Since,3.4)<2.2?1.f:0.f;Q[Talking]=float(A.Got.First||A.Got.Record?.75*FMath::Clamp(1.9-A.Since,0.,1.):0.);}
        FeetTo(Q,-1,3,4,-10);FeetTo(Q,1,-3,4,14);
        break;
    }
    default:
    {
        const double Sad=A.Miss!=EMiss::None&&A.Miss!=EMiss::Recalled?FMath::Clamp(1.8-(A.Clock-A.MissAt),0.,1.):0;
        Grip(V(20,8,86),9,0);Q[HeadPitch]=float(4+Sad*15);Q[Mirth]=float(.5-Sad*1.2);Q[BrowUp]=float(-Sad*.6);Q[RibPitch]=float(1+Sad*7);
        break;
    }
    }
    return Q;
}
struct FRodLook {uint32 Blank,Wrap,Grip,Reel;double Long;};
const FRodLook& RodLook(int Level)
{
    static const FRodLook All[]={{0x2f8f86,0xffc53d,0xc99a67,0x9aa6ac,150},{0xe8663d,0xfff1dc,0xc99a67,0x2f3b45,158},{0x2b3d5c,0xffc53d,0x3a4148,0xd7dee2,166},{0xf4f6f6,0xe0474c,0x2f3b45,0xffc53d,174}};
    return All[FMath::Clamp(Level,0,3)];
}
// The rod out of the right hand, bent towards Pull. Returns the points from the reel to the tip.
TArray<V> DrawRod(FMesh& M,const V& Hand,const V& Way,const V& Pull,double Bend,double Whip,int Level)
{
    namespace K=Tide::Clay::Kit;const auto& L=RodLook(Level);const V Side=V::CrossProduct(V::UpVector,Way).GetSafeNormal(),Under=V::CrossProduct(Way,Side).GetSafeNormal()*-1;
    TArray<K::FKnot> Blank;TArray<V> Path;V At=Hand+Way*9;constexpr int N=13;
    for(int I=0;I<=N;++I)
    {
        const double T=double(I)/N;Path.Add(At);Blank.Add({At,FMath::Lerp(1.65,.5,FMath::Pow(T,.8)),I%4==1&&I>1?L.Wrap:L.Blank});
        const double Take=FMath::Clamp(Bend*FMath::Pow(T,1.5),0.,.93);const V Dir=(Way*(1-Take)+Pull*Take+Side*Whip*T*T).GetSafeNormal();At+=Dir*L.Long/N;
    }
    {K::FSkin Skin(M,Tide::Clay::ESurf::Straw);K::Worm(M,{{Hand-Way*20,1.9,L.Grip},{Hand-Way*19,2.6,L.Grip},{Hand-Way*4,2.3,L.Grip},{Hand+Way*8,2.2,L.Grip},{Hand+Way*9.5,1.7,L.Grip}},9);}
    K::FSkin Skin(M,Tide::Clay::ESurf::Plastic);
    K::Worm(M,Blank,8);K::Ball(M,Hand-Way*20.5,V(2.7),L.Wrap,8,6);
    for(int I:{4,7,10,13}){const V Down=(Path[I]-(Path[FMath::Max(0,I-1)])).GetSafeNormal();const V U=V::CrossProduct(Down,Side).GetSafeNormal()*-1;K::Pipe(M,{Path[I]-Down*1.8,Path[I]+U*(3.6-I*.17),Path[I]+Down*1.8},.36,0xd7dee2,4);}
    // Reel with its handle on the left, turning.
    const V Hub=Hand+Way*4+Under*7.5;K::Rod(M,Hand+Way*4,Hub,.95,L.Reel,6);
    K::Worm(M,{{Hub-Way*4.6,.4,L.Reel},{Hub-Way*4.5,3.6,L.Reel},{Hub-Way*1,3.7,L.Wrap},{Hub+Way*2.6,3.3,L.Reel},{Hub+Way*2.7,.4,L.Reel}},11);
    const double C0=AnglerView.Crank;const V Knob=Hub-Side*8.4+(Way*FMath::Cos(C0)+Under*-FMath::Sin(C0))*5.2;K::Rod(M,Hub-Side*3,Hub-Side*8,.7,L.Reel,5);K::Rod(M,Hub-Side*8,Knob,.7,L.Reel,5);K::Ball(M,Knob-Side*1.4,V(1.7),0x2b3238,7,5);
    return Path;
}
void DrawFloat(FMesh& M,const V& At,const FQuat& Turn,double Size=1)
{
    namespace K=Tide::Clay::Kit;K::FSpot Spot(M,At,Turn.Rotator(),Size);K::FSkin Skin(M,Tide::Clay::ESurf::Plastic);
    K::Lathe(M,V::ZeroVector,{{.3,-19,0xf4f6f6},{1.1,-13,0xf4f6f6},{6.4,-7,0xffffff},{9.2,0,0xffffff},{9.3,1.2,0xff5a3c},{8.1,6,0xff5a3c},{3,11.5,0xff5a3c},{1.3,13,0xff5a3c},{1.1,26,0xffe04a},{1.9,27,0xff5a3c},{1.9,31,0xff5a3c},{0,33,0xff5a3c}},12);
}
}

namespace Harbor
{
// ---------------------------------------------------------------- start, stop, input
void BeginFishing(AIslandCaptain& P,FIntPoint Spot)
{
    auto& W=AnglerView;const auto Old=W;
    if(!Tide::BeginAngling(P.Game,P.Angling,Spot,P.T))return;
    W=FAnglerView();W.Scene=Old.Scene;W.Dry=Old.Dry;W.Wet=Old.Wet;W.Paint=Old.Paint;W.Hidden=Old.Hidden;W.Lull=Old.Lull;W.ByMouse=Old.ByMouse;
    auto& A=P.Angling;P.Moving=false;P.Route.Reset();P.Pending=false;P.Hook=Spot;P.CatchTime=P.T;
    W.Epoch=P.Epoch;W.Way=A.Sea;W.Slant=PickSlant(P);W.Yaw=P.Heading;W.RodYaw=Deg(A.Sea);P.Heading=Deg(A.Sea);W.Ignore=true;W.Cursor=P.Cursor;
    P.Show(EPage::Fishing);ClearSight(P);HushSpot(P,true);
}
bool SignAway(FIntPoint Cell){return AnglerView.Quiet&&(Tide::Pt(Cell)-AnglerView.Place).SizeSquared()<5.;}
void FishingDemo(AIslandCaptain& P)
{
    auto& G=P.Game;auto& S=G.S;S.Pack[Tide::Bait]=FMath::Max(20,S.Pack[Tide::Bait]);S.Energy=S.Vigour();
    FIntPoint Spot=Tide::Cell(S.Player);
    if(Tide::Coast(S.Local,S.Player)>1.6)for(const auto& N:G.Here().Nodes)if(N.Kind==Tide::Pool){Spot=N.Cell;S.Player=Tide::Pt(G.Map().Approach(N.Cell,Spot));break;}
    BeginFishing(P,Spot);
}
void LeaveFishing(AIslandCaptain& P)
{
    auto& A=P.Angling;auto& G=P.Game;
    if(A.Stage==EAngle::Show&&A.Got.Species>=0){if(!Tide::KeepFish(G,A.Got))Tide::FreeFish(G,A.Got);}
    else if(A.Stage==EAngle::Fight||A.Stage==EAngle::Haul){++G.S.Fishing.Lost;G.Report(TEXT("已放弃"),false);}
    else if(A.Busy()){G.S.Pack[Tide::Bait]=FMath::Min(999,G.S.Pack[Tide::Bait]+1);G.Report(TEXT("已收竿"));}
    G.FishingPending=false;G.FishingIsland=-1;
    if(A.Stage!=EAngle::Off){P.Heading=Deg(A.Aim);G.S.Player=A.Place();}
    A.Stage=EAngle::Off;AnglerView.Auto=false;ShowHouses(P);HushSpot(P,false);
}
// Click() and Over() say yes for every spot of a page. Here only real buttons count, the rest of the screen is water.
bool OnButton(const AHarborHUD& UI)
{
    if(!UI.Captain||UI.Sc<=0)return false;const P2 At=UI.Captain->Cursor/UI.Sc;
    for(const auto& Hit:UI.Hits)if(!Hit.Id.IsNone()&&Hit.Inside(At.X,At.Y))return true;
    return false;
}
void FishingInput(AIslandCaptain& P,float)
{
    auto* PC=P.GetWorld()->GetFirstPlayerController();if(!PC)return;
    auto& W=AnglerView;auto& A=P.Angling;auto* UI=Cast<AHarborHUD>(PC->GetHUD());
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};auto Hold=[&](FKey K){return PC->IsInputKeyDown(K);};
    const bool Click=Press(EKeys::LeftMouseButton);
    if(Click&&UI&&OnButton(*UI)){W.Ignore=true;UI->Click();if(P.Page!=EPage::Fishing)return;}
    if(Press(EKeys::B)){FishingCommand(P,TEXT("FishLog"),0,0);return;}
    if(A.Stage==EAngle::Show)
    {
        W.Hand=Tide::FAngleHand();if(A.Since<.55)return;
        if(Press(EKeys::E)||Press(EKeys::SpaceBar)||Press(EKeys::Enter)||Press(EKeys::One))FishingCommand(P,TEXT("FishKeep"),0,0);
        else if(Press(EKeys::Two)||Press(EKeys::F))FishingCommand(P,TEXT("FishFree"),0,0);
        else if(Press(EKeys::Three)||Press(EKeys::G))FishingCommand(P,TEXT("FishGive"),0,0);
        W.Ignore=true;return;
    }
    const bool Mouse=Hold(EKeys::LeftMouseButton);if(!Mouse)W.Ignore=false;
    auto& H=W.Hand;const bool Keys=Hold(EKeys::E)||Hold(EKeys::SpaceBar),Clicks=Mouse&&!W.Ignore;H.Hold=Keys||Clicks;if(Keys||Clicks)W.ByMouse=!Keys;
    const double Side=double(Hold(EKeys::D)||Hold(EKeys::Right))-double(Hold(EKeys::A)||Hold(EKeys::Left));
    const bool Moves=(P.Cursor-W.Cursor).SizeSquared()>2;if(Side!=0)W.KeyAim=true;else if((P.Cursor-W.Cursor).SizeSquared()>9)W.KeyAim=false;
    W.Cursor=P.Cursor;H.Lean=Side;H.Pointed=false;
    int X=0,Y=0;PC->GetViewportSize(X,Y);
    if(!W.KeyAim&&X>0)
    {
        if(A.Stage==EAngle::Fight)
        {
            // The pointer left or right of the fish leans the rod that way.
            FVector2D Screen;if(PC->ProjectWorldLocationToScreen(W.Mouth,Screen)){const double Off=(P.Cursor.X-Screen.X)/(X*.16);H.Lean=FMath::Abs(Off)<.35?0:FMath::Clamp(Off-FMath::Sign(Off)*.25,-1.,1.);}
        }
        else
        {
            V Ray,Dir;
            if(PC->DeprojectScreenPositionToWorld(float(P.Cursor.X),float(P.Cursor.Y),Ray,Dir))
            {
                const double T=Dir.Z<-.02?(P.Scene->WaterHeight-Ray.Z)/Dir.Z:60000.;const P2 On=P2(Ray+Dir*FMath::Min(T,60000.))/Unit-A.Stand;
                if(On.SizeSquared()>.02&&(Moves||A.Stage!=EAngle::Load)){H.Pointed=true;H.Way=FMath::Atan2(On.Y,On.X);}
            }
        }
    }
}
bool FishingCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& Q=P.Angling;auto& G=P.Game;
    if(Id==TEXT("FishKeep")||Id==TEXT("FishFree")||Id==TEXT("FishGive"))
    {
        if(Q.Stage!=EAngle::Show||Q.Got.Species<0)return true;
        const int Species=Q.Got.Species;
        if(Id==TEXT("FishKeep")){if(!Tide::KeepFish(G,Q.Got))return true;P.Sfx(Tide::IsRubbish(Species)?8:5);}
        else if(Id==TEXT("FishFree")){Tide::FreeFish(G,Q.Got);Cue(P,EFishCue::Splash,.8f);AddRing(Q.Along(Q.Aim,.9),110);if(!Tide::IsRubbish(Species))Spray(P,OnSea(SeaNow(P),Q.Along(Q.Aim,.9)),46,10);}
        else {if(!Tide::DonateFish(G,Species,Q.Got.Length))return true;P.Sfx(12);}
        AnglerView.Counts=0;Tide::AgainAngling(Q);return true;
    }
    if(Id==TEXT("FishLog")){P.Show(EPage::FishBook,FMath::Clamp(Q.Stage==EAngle::Show?Q.Got.Species:A,0,Tide::FishKinds()-1),B);return true;}
    if(Id==TEXT("FishBucket")){P.Show(EPage::Catch);return true;}
    if(Id==TEXT("FishPick")){P.Pick=FMath::Clamp(A,0,Tide::FishKinds()-1);P.Sfx(1);return true;}
    if(Id==TEXT("FishSell")){if(Tide::SellFish(G,A))P.Sfx(8);return true;}
    if(Id==TEXT("FishChop")){if(Tide::ChopFish(G,A))P.Sfx(4);return true;}
    if(Id==TEXT("FishTank"))
    {
        // From the bucket into the tank.
        auto& Creel=G.S.Fishing.Creel;if(Creel.IsValidIndex(A)&&Tide::DonateFish(G,Creel[A].Species,Creel[A].Length)){Creel.RemoveAt(A);P.Sfx(12);}
        return true;
    }
#if TIDE_TOOLS
    // For review pictures: somebody plays by himself, and everything up to a moment happens at once.
    if(Id==TEXT("FishBot")){AnglerView.Auto=A>=0;AnglerView.Bot=Tide::FAngler();AnglerView.Bot.Kind=Tide::FAngler::EKind(FMath::Clamp(A,0,4));if(B>0)AnglerView.Bot.Wish=B*.01;return true;}
    if(Id==TEXT("FishForce")){AnglerView.Force=A;AnglerView.ForceLength=B;return true;}
    if(Id==TEXT("FishStock")) // A: kinds in the log, B: kinds in the aquarium. Builds one if there is none
    {
        auto& F=G.S.Fishing;
        for(int I=0;I<Tide::FishKinds();++I)if(I<A||(I>=Tide::RealFish&&A>20)){const auto& X=Tide::FishInfo(I);F.Caught[I]=1+I*7%5;F.Best[I]=X.Small+(X.Large-X.Small)*(40+I*13%55)/100;F.Since[I]=1+I%FMath::Max(1,G.S.Day);}
        F.Creel.Reset();for(int I=0;I<FMath::Min(A,13);++I){auto& One=F.Creel.AddDefaulted_GetRef();One.Species=I*5%FMath::Clamp(A,1,Tide::RealFish);const auto& X=Tide::FishInfo(One.Species);One.Length=X.Small+(X.Large-X.Small)*(20+I*17%70)/100;One.Day=FMath::Max(1,G.S.Day-(I%5==3));}
        if(B>0&&!Tide::Aquarium(G))
        {
            G.OpenAll=true;G.Change(Tide::Grants,20000);auto& L=G.Here();FIntPoint Best(-99,-99);int Near=MAX_int32;
            for(int X=-12;X<=22;++X)for(int Y=-18;Y<=18;++Y){const FIntPoint At(X,Y);const int D=Tide::Range(At,Tide::Cell(G.S.Player));if(D<Near&&G.Quote(Tide::Museum,At,true).Valid()){Near=D;Best=At;}}
            if(Best.X>-90&&G.Build(Tide::Museum,Best,0,0))for(auto& Place:L.Places)Place.Hours=0;G.Rebuild(L);++G.SceneRevision;
        }
        for(int I=0;I<B&&I<Tide::RealFish;++I){const int K=B<Tide::RealFish?I*5%Tide::RealFish:I;Tide::DonateFish(G,K,Tide::FishInfo(K).Small+(Tide::FishInfo(K).Large-Tide::FishInfo(K).Small)*(45+K*11%50)/100);}
        F.Told=A>10?3:1;return true;
    }
    if(Id==TEXT("FishSpot")) // A: a fishing spot by number, -1: the first pier
    {
        if(Q.Stage!=EAngle::Off)LeaveFishing(P);
        FIntPoint Spot(-99,-99);int I=0;
        if(A<0){for(const auto& Place:G.Here().Places)if(Place.Kind==Tide::Pier&&Place.Ready()){Spot=Place.Cell;break;}}
        else for(const auto& N:G.Here().Nodes)if(N.Kind==Tide::Pool&&I++==A){Spot=N.Cell;break;}
        if(Spot.X>-90){G.S.Player=Tide::Pt(G.Map().Walk(Spot)?Spot:G.Map().Approach(Spot,Tide::Cell(G.S.Player)));BeginFishing(P,Spot);}
        return true;
    }
    if(Id==TEXT("FishAim")){Q.Aim=Q.Sea+FMath::DegreesToRadians(double(A));AnglerView.KeyAim=true;AnglerView.Cursor=P.Cursor;return true;}
    if(Id==TEXT("FishSkip")) // A: stage to reach, B: tenths of a second further
    {
        if(P.Page!=EPage::Fishing)return true;
        const bool Was=AnglerView.Auto;AnglerView.Auto=true;double Later=-1;
        for(int I=0;I<60*240;++I){FishingTick(P,1.f/60);if(Later<0&&Q.Stage==EAngle(A))Later=B*.1;if(Later>=0&&(Later-=1./60)<=0)break;}
        AnglerView.Auto=Was;return true;
    }
#endif
    return false;
}

// ---------------------------------------------------------------- every frame
void FishingTick(AIslandCaptain& P,float Dt)
{
    auto& A=P.Angling;auto& W=AnglerView;auto& G=P.Game;
    if(A.Stage!=EAngle::Off&&W.Epoch!=P.Epoch){A=FAngling();ShowHouses(P);HushSpot(P,false);} // another game was started or loaded
    if(auto* Crowd=P.Scene?P.Scene->Crowd.Get():nullptr)
    {
        const bool Fishes=A.Stage!=EAngle::Off;Crowd->Room=Fishes?FMath::Min(290.,Crowd->Room+Dt*900.):0;Crowd->Host=P.Scene->Stage?P.Scene->Stage->Boss.Key:0;
        const P2 Mid=A.Stand+P2(FMath::Cos(A.Sea),FMath::Sin(A.Sea))*.22;Crowd->Clearing=V(Mid.X*Unit,Mid.Y*Unit,0);
    }
    const bool Near=A.Stage>=EAngle::Wait&&A.Stage<=EAngle::Haul;W.Lull+=((Near?1.:0.)-W.Lull)*Ease0(Near?5.:.8,Dt);
    if(P.Page!=EPage::Fishing||A.Stage==EAngle::Off)
    {
        const bool Aside=P.Page==EPage::FishBook||P.Page==EPage::Catch||P.Page==EPage::Museum||P.Page==EPage::Fishing;
        if(A.Stage!=EAngle::Off&&!Aside)LeaveFishing(P);
        return;
    }
    if(W.Auto)W.Hand=W.Bot.Play(A,Dt);
    W.Hand.Press=W.Hand.Hold&&!W.Was;W.Was=W.Hand.Hold;
    A.Time=P.T;const EAngle Before=A.Stage;
    if(W.Force>=0&&A.Stage==EAngle::Fly&&A.Since+Dt>=A.Flight)
    {
        // Review: this species is waiting there.
        A.Tick(Dt,W.Hand);A.Water=FMath::Max<uint8>(1,Tide::WaterAt(G.Here(),A.Stand,A.Target,A.Time));A.Bring({W.Force,W.ForceLength>0?W.ForceLength:(Tide::FishInfo(W.Force).Small+Tide::FishInfo(W.Force).Large)/2});
    }
    else Tide::AnglingStep(G,A,W.Hand,Dt);
    W.Hand=Tide::FAngleHand();
    if(A.Stage==EAngle::Walk)
    {
        const P2 Old=G.S.Player;G.S.Player=A.Place();const P2 Went=G.S.Player-Old;if(Went.SizeSquared()>1e-8)P.Heading=Deg(FMath::Atan2(Went.Y,Went.X));
    }
    else {G.S.Player=A.Stand;P.Heading=Deg(A.Aim);}
    if(A.Stage!=Before&&A.Stage==EAngle::Show)W.ShowYaw=PickShow(P);
    if(A.Stage!=Before&&(A.Stage==EAngle::Wait||A.Stage==EAngle::Show))ClearSight(P);
    const auto Tide0=SeaNow(P);auto* Fx=P.Scene?P.Scene->Fx.Get():nullptr;(void)Fx;
    for(const auto& N:A.Notes)if(N.Born>=A.Clock-1e-9)switch(N.Kind)
    {
    case FAngleNote::Throw:W.Release=W.Hang;Cue(P,EFishCue::Whoosh,.55f+.4f*float(N.Much),1.06f);break;
    case FAngleNote::Plop:Cue(P,EFishCue::Plop,.6f);AddRing(N.At,78);AddRing(N.At,128,1.7,.7);Spray(P,OnSea(Tide0,N.At),30,8);break;
    case FAngleNote::Nudge:Cue(P,EFishCue::Tick,.55f,.9f);AddRing(N.At,44,.8,.8);W.Jolt=FMath::Max(W.Jolt,.25);break;
    case FAngleNote::Bite:Cue(P,EFishCue::Bite,1.f,1.04f);Cue(P,EFishCue::Splash,.8f,1.1f);AddRing(N.At,96,.9);AddRing(N.At,150,1.3,.8);Spray(P,OnSea(Tide0,N.At),40,12);W.Jolt=1;break;
    case FAngleNote::Strike:W.Trail.Reset();W.NextTrail=0;Cue(P,EFishCue::Whoosh,.9f,1.12f);Cue(P,EFishCue::Splash,.7f);AddRing(N.At,120);Spray(P,OnSea(Tide0,N.At),46,14);W.Jolt=1;W.RodPitch=84;break;
    case FAngleNote::Run:AddRing(N.At,70,.9,.8);Cue(P,EFishCue::Plop,.35f,.92f);break;
    case FAngleNote::Dash:AddRing(N.At,120);Cue(P,EFishCue::Splash,.9f,.95f);Spray(P,OnSea(Tide0,N.At),52,14);W.Jolt=.8;break;
    case FAngleNote::Leap:{const double Big=40+N.Much*.06;Cue(P,EFishCue::Splash,1.f,.95f);AddRing(N.At,Big*1.6);AddRing(N.At,Big*2.4,1.6,.7);Spray(P,OnSea(Tide0,N.At),Big,26,1.2);break;}
    case FAngleNote::Splash:{const double Big=46+N.Much*.07;Cue(P,EFishCue::Heavy,1.f,.92f);AddRing(N.At,Big*1.9);AddRing(N.At,Big*3.,1.8,.8);Spray(P,OnSea(Tide0,N.At),Big*1.1,30);W.Jolt=.9;break;}
    case FAngleNote::Tired:Cue(P,EFishCue::Tick,.8f,1.1f);break;
    case FAngleNote::Haul:{const double Big=40+N.Much*.06;Cue(P,EFishCue::Heavy,1.f);AddRing(N.At,Big*1.8);Spray(P,OnSea(Tide0,N.At),Big,28,1.15);W.Mouth=OnSea(Tide0,N.At);break;}
    case FAngleNote::Miss:
        if(N.Much==int(EMiss::Snapped)){Cue(P,EFishCue::Snap,1.f,1.1f);W.Jolt=1;}else if(N.Much!=int(EMiss::Recalled))P.Sfx(6);
        AddRing(N.At,90);if(N.Much!=int(EMiss::Recalled))Spray(P,OnSea(Tide0,N.At),34,8);break;
    case FAngleNote::Landed:W.Counted=0;W.Counts=0;P.Sfx(12);if(P.Scene&&P.Scene->Fx&&A.Got.First&&!Tide::IsRubbish(A.Got.Species))P.Scene->Fx->Sparkle(W.Hands,80,12,0xffe28a,9,.15,1.);break;
    default:break;
    }
    // The reel ticks while it winds, sings while line runs out, and the rod creaks before anything breaks.
    if(A.Stage==EAngle::Fight)
    {
        const double Rate=A.Reeling?(A.Stuck?0:10.5-3.5*A.Force()):A.Running?17.*A.Force():0;W.Crank+=Dt*(A.Reeling?(A.Stuck?.8:9.5-4*A.Force()):0);
        if(Rate>1&&A.Clock>=W.NextTick){W.NextTick=A.Clock+1./Rate;Cue(P,EFishCue::Tick,A.Reeling?.20f:.15f,A.Reeling?float(.92+.14*A.Tension):1.14f);}
        if(A.Tension>.93&&A.Clock>=W.NextCreak){W.NextCreak=A.Clock+FMath::Lerp(.34,.12,FMath::Clamp(A.Strain,0.,1.));Cue(P,EFishCue::Creak,float(.35+.5*A.Strain),float(.90+.2*A.Strain));}
        if(A.Running&&!A.Airborne&&A.Deep<.75&&A.Clock>=W.NextWake){W.NextWake=A.Clock+.17;AddRing(A.FishAt,44+A.Fish.Length*.04,.8,.8);}
        else if(A.Deep>=.55&&A.Clock>=W.NextWake){W.NextWake=A.Clock+.5;AddRing(A.FishAt,34,1.,.6);} // only the line cuts the water
        if(!A.Airborne&&A.Clock>=W.NextTrail)
        {
            W.NextTrail=A.Clock+.035;const P2 Was=W.Trail.Num()?W.Trail.Last().At:A.FishAt;auto& D=W.Trail.AddDefaulted_GetRef();D.At=A.FishAt;D.Born=A.Clock;D.Power=FMath::Clamp((A.FishAt-Was).Size()*52.,0.,1.15)*FMath::Clamp(1.4-A.Deep*1.5,0.,1.);
        }
        W.Trail.RemoveAll([&](const FAnglerWake& D){return A.Clock-D.Born>1.1;});
    }
    if(A.Stage==EAngle::Wait&&!A.Under&&A.Clock>=W.NextRing){W.NextRing=A.Clock+1.9;AddRing(A.Float,42,1.5,.35);}
    for(auto& R:W.Rings)if(R.Born<0)R.Born=A.Clock;
    W.Rings.RemoveAll([&](const FAnglerRing& R){return A.Clock-R.Born>R.Life;});
    W.Jolt=FMath::Max(0.,W.Jolt-Dt*3.2);
    const double Danger=A.Stage==EAngle::Fight?FMath::Clamp(A.Strain/A.SnapsAfter()*1.1+(A.Tension>1?.25:0),0.,1.):0,Loose=A.Stage==EAngle::Fight?FMath::Clamp(A.Slack/A.SlipsAfter(),0.,1.):0;
    W.Danger+=(Danger-W.Danger)*Ease0(Danger>W.Danger?14:5,Dt);W.Loose+=(Loose-W.Loose)*Ease0(8,Dt);
    // What the lens follows
    const bool Out=A.Stage==EAngle::Fight,Rests=A.Stage==EAngle::Haul||A.Stage==EAngle::Show; // calm: a slow, even pan and a wider lens instead of quick turns
    const P2 Off=(Out?A.FishAt:A.Stage>=EAngle::Fly&&A.Stage<=EAngle::Haul?A.Target:A.Along(W.KeyAim?A.Aim:A.Sea,A.Stage==EAngle::Load?FMath::Max(1.75,(A.Reach(A.Power)-A.Stand).Size()):1.75))-A.Stand;
    const double Way=FMath::Atan2(Off.Y,Off.X),L=P.Subtle&&!Out?1.:Ease0(Out?P.Subtle?.8:1.9:A.Stage==EAngle::Load?5.5:3.,Dt);
    if(!Rests){W.Way+=FMath::UnwindRadians(Way-W.Way)*L;W.Far+=(FMath::Max(1.05,Off.Size())-W.Far)*L;}
}
FFishingLens FishingView(const AIslandCaptain& P)
{
    const auto& A=P.Angling;const auto& W=AnglerView;FFishingLens Q;
    if(A.Stage==EAngle::Show)
    {
        // Eye to eye with the catch, the sea behind it, room for the card on the right.
        const double Long=InHands(FMath::Max(0,A.Got.Species),A.Got.Length),R0=FMath::DegreesToRadians(W.ShowYaw);
        Q.Yaw=W.ShowYaw;Q.Fov=40;Q.Pitch=-6;Q.Lift=103;Q.Reach=470+FMath::Max(0.,Long-70)*2.3;Q.At=A.Stand+P2(-FMath::Sin(R0),FMath::Cos(R0))*(Q.Reach*.165)/Unit;return Q;
    }
    const double Mild=A.Sea+FMath::UnwindRadians(W.Way-A.Sea)*.72,Far=W.Far*Unit;Q.Yaw=Deg(Mild)-W.Slant;Q.Fov=P.Subtle?55:46;Q.Pitch=-24;Q.Lift=0;
    const double R=FMath::DegreesToRadians(Q.Yaw);const P2 Fore(FMath::Cos(W.Way),FMath::Sin(W.Way)),Ahead(FMath::Cos(R),FMath::Sin(R)),Right(-Ahead.Y,Ahead.X);
    // His feet stay near the lower edge, float or fish below the row of buttons, and both equally far from the sides.
    // .6886 and .3042 are the slopes of the two rays, 1.194 and .9135 turn distances on the ground into depth.
    const double Deep0=FMath::Max(0.,P2::DotProduct(Fore,Ahead))*Far,Wide=P2::DotProduct(Fore,Right)*Far,Back=FMath::Max(760.,Deep0*.79),Near=Back*1.194,Past=Near+Deep0*.9135,Aside0=Wide*Near/(Near+Past);
    Q.Reach=Back*1.693;Q.At=A.Stand+(Ahead*Back*.5466+Right*Aside0)/Unit;
    if(A.Stage==EAngle::Haul){Q.Reach*=.86;Q.Lift=60;}
    if(!P.Subtle)
    {
        // A strike, a splash, a line about to go: the hand feels it.
        const double Hit=W.Jolt*W.Jolt,Fear=W.Danger*W.Danger*.5;Q.Yaw+=(Hit*1.5+Fear*.6)*FMath::Sin(P.T*47);Q.Pitch+=(Hit*1.1+Fear*.5)*FMath::Sin(P.T*39+1);Q.Reach*=1-.045*Hit;
        if(A.Airborne)Q.Lift+=16;
    }
    return Q;
}

double FishingClip(const AIslandCaptain& P,const FMinimalViewInfo& View)
{
    const auto& A=P.Angling;if(P.Page!=EPage::Fishing||A.Stage==EAngle::Off)return 0;
    // Never as far as the ground at the lower edge of the picture.
    const V Feet=Tide::WorldAt(P.Game.S.Local,A.Stand,0);const double Boss=V::DotProduct(Feet+V(0,0,90)-View.Location,View.Rotation.Vector()),Half=FMath::Atan(FMath::Tan(FMath::DegreesToRadians(View.FOV*.5))/1.5);
    const double Down=FMath::Clamp(FMath::DegreesToRadians(-View.Rotation.Pitch)+Half,.05,1.5),Ground=(View.Location.Z-Feet.Z-45)/FMath::Sin(Down)*FMath::Cos(Half);
    return FMath::Clamp(FMath::Min(Boss-CutBefore(P),Ground),12.,3000.);
}

// ---------------------------------------------------------------- everything in the world
// After dark a lamp comes on for the picture with the catch.
void FishingLamp(AIslandCaptain& P)
{
    const auto& A=P.Angling;if(P.Page!=EPage::Fishing||!P.Scene||A.Stage<EAngle::Haul)return;
    const double R=FMath::DegreesToRadians(AnglerView.Yaw);P.Scene->Shine(1000077,AnglerView.Hands+V(FMath::Cos(R)*190,FMath::Sin(R)*190,95),0xfff0d6,1.15f,620,0);
}
void FishingCast(AIslandCaptain& P,double Time)
{
    auto& A=P.Angling;auto& W=AnglerView;if(!P.Scene||!AnglerLayers(P))return;
    const bool On=P.IsPlaying&&A.Stage!=EAngle::Off&&(P.Page==EPage::Fishing||P.Page==EPage::Catch||P.Page==EPage::FishBook);
    FMesh Dry,Wet;Dry.Deform=Wet.Deform=true;Wet.RawUV=true;Dry.Set(V::ZeroVector);Wet.Set(V::ZeroVector);
    const auto Tide0=SeaNow(P);const V Eye=P.Lens->GetComponentLocation();const double Pixel=2*FMath::Tan(FMath::DegreesToRadians(P.Lens->FieldOfView*.5))/1600.;
    // Schools circle at the fishing spots, whether somebody fishes or not.
    if(P.IsPlaying&&(On||P.Page==EPage::Play)&&P.LensReach<16000)for(const auto& N:P.Game.Here().Nodes)if(N.Kind==Tide::Pool&&(Tide::Pt(N.Cell)-P.Cam).SizeSquared()<144)
    {
        const P2 At=Tide::SchoolAt(P.Game.Here(),N,P.T);const double There=(A.Float-At).SizeSquared()<3.2?1-W.Lull:1;if(There<.03)continue;
        for(int I=0;I<7;++I)
        {
            const double Turn=P.T*(.46+.05*(I%3))+I*.92,R=.20+.055*(I%4)+.03*FMath::Sin(P.T*.6+I);const P2 Q=At+P2(FMath::Cos(Turn),FMath::Sin(Turn)*.82)*R;
            if(Tide::Coast(P.Game.S.Local,Q)<-.25)DrawShade(Wet,Tide0,2,Q,Turn+PI*.5,58+9*(I%3),P.T*7+I*1.7,.50*There,.25);
        }
    }
    if(On)
    {
        const double Dt=FMath::Min(P.GetWorld()->GetDeltaSeconds(),.1f);auto& Boss=P.Scene->Stage->Boss;const bool Show=A.Stage==EAngle::Show;
        // ---- the boss turns to where it happens
        const double Look0=A.Stage==EAngle::Fight?Deg(A.Aim+A.Side):Deg(A.Aim),Face=Show?FishingView(P).Yaw+180-13:Look0;
        W.Yaw=FRotator::NormalizeAxis(W.Yaw+FMath::FindDeltaAngleDegrees(W.Yaw,Face)*Ease0(Show?7:9,Dt));
        double Pitch=54,Turn=0,Bend=.05,Rate=8;
        switch(A.Stage)
        {
        case EAngle::Load:Pitch=FMath::Lerp(64.,128.,FMath::SmoothStep(0.,.30,A.Loaded))+5*FMath::Sin(A.Loaded*6);Bend=-.10;Rate=13;break;
        case EAngle::Fly:Pitch=A.Since<.15?14:42;Bend=A.Since<.15?-.35:.10;Rate=A.Since<.15?30:7;break;
        case EAngle::Wait:Pitch=43;Bend=.07+FMath::Clamp(A.Dip*.006,0.,.3);break;
        case EAngle::Fight:Pitch=69-17*FMath::Clamp(A.Tension,0.,1.2)+(A.Leaping||A.Airborne?-22:0);Turn=A.Lean*40;Bend=.16+.66*FMath::Clamp(A.Tension,0.,1.25);Rate=9;break;
        case EAngle::Haul:Pitch=86;Bend=.72;Rate=12;break;
        default:break;
        }
        W.RodPitch+=(Pitch-W.RodPitch)*Ease0(Rate,Dt);W.RodYaw+=FMath::FindDeltaAngleDegrees(W.RodYaw,Look0+Turn)*Ease0(8,Dt);W.Bend+=(Bend-W.Bend)*Ease0(A.Stage==EAngle::Fight?13:10,Dt);
        const V Way=FRotator(W.RodPitch,W.RodYaw,0).Vector();
        if(A.Stage!=EAngle::Walk)
        {
            const auto Stand0=AnglerPose(P,Time,FRotator(0,-W.Yaw,0).RotateVector(Way));
            if(!W.Posed){W.Shown=Stand0;W.Posed=true;}else {W.Shown.Blend(Stand0,float(Ease0(A.Stage==EAngle::Fly?24:Show?9:12,Dt)));W.Shown.Left=Stand0.Left;W.Shown.Right=Stand0.Right;}
            const FTransform Root(FRotator(0,W.Yaw,0),V(Boss.Flow.X*Unit,Boss.Flow.Y*Unit,Boss.Feet));
            P.Scene->Crowd->Show(Boss.Key,Boss.Look,W.Shown,Root);
            Folk::FSkeleton Bones;Folk::Solve(Bones,Boss.Look,W.Shown,Root);
            const V HandR(Folk::Move(Bones.B[Folk::HoldR],FVector3f::ZeroVector)),HandL(Folk::Move(Bones.B[Folk::HoldL],FVector3f::ZeroVector));W.Hands=(HandR+HandL)*.5;
            // ---- the fish, first in the water, then in the air, then in his arms
            const int Id=A.Got.Species>=0?A.Got.Species:A.Fish.Species;const int Length=A.Got.Species>=0?A.Got.Length:A.Fish.Length;const double Size=InWater(Length);V Mouth=W.Mouth;
            Tide::Clay::FFishPose Pose;Pose.Swim=A.FishSwim;Pose.Fins=A.FishSwim*.6;
            if(A.Stage==EAngle::Fight&&Id>=0)
            {
                const bool Junk=Tide::IsRubbish(Id);const V Fore(FMath::Cos(A.FishWay),FMath::Sin(A.FishWay),0);const P2 Middle=A.FishAt-P2(Fore)*Size*.2/Unit;
                const double Level=SeaLift(Tide0,Middle),Tall=FMath::Max(9.,Tide::Clay::FishBulk(Id).Max.Z*.01*Size);
                Pose.Wave=Junk?0:.8+.5*FMath::Min(1.3,A.Force())+(A.Airborne?.6:0);Pose.Puff=Id==12?FMath::Clamp(A.Tired*1.4,0.,1.):0;
                const double Up=A.Airborne?A.High+Tall*.4:Tall*(.20-2.2*A.Deep+.15*FMath::Sin(A.FishSwim*.31));
                FRotator Aim(A.Airborne?FMath::Clamp(A.HighSpeed*.17,-62.,62.):A.Leaping?24:A.Running?-6*A.Deep:5*(1-A.Deep),Deg(A.FishWay),A.Airborne?FMath::Sin(A.Clock*9)*38:FMath::Clamp(A.SideSpeed*-16,-24.,24.));
                const V At(Middle.X*Unit,Middle.Y*Unit,Level+Up);
                if(A.Deep<.75||A.Airborne)Tide::Clay::DrawFish(Dry,Id,FTransform(Aim,At),Size,Pose);
                DrawWake(Wet,Tide0,W.Trail,A.Clock,Size);
                if(!A.Airborne&&A.Deep<.55)Blot(Wet,V(At.X,At.Y,Level+3)+Fore*Size*.30,Fore*1.15,V(-Fore.Y,Fore.X,0)*.72,Size*.20,0xf4fdff,.95*(1-A.Deep*1.5),Froth,14); // where the head pushes through
                DrawShade(Wet,Tide0,Id,Middle,A.FishWay,Size*(A.Airborne?.8:1.),A.FishSwim,(A.Airborne?.22:.78)-.20*FMath::Min(1.,A.Deep),FMath::Min(1.,A.Deep));
                Mouth=At+Aim.Vector()*Size*.46;if(!A.Airborne)Mouth.Z=FMath::Max(Mouth.Z,Level+2);W.Mouth=Mouth; // the line ends where it goes under
            }
            const double Held=InHands(FMath::Max(0,Id),Length);
            if((A.Stage==EAngle::Haul||Show)&&Id>=0)
            {
                // Flat ones show their back. The nose points to his right hand.
                const auto Load=Armful(Id,Length);const bool Junk=Tide::IsRubbish(Id);const FQuat Body=FRotator(0,W.Yaw,0).Quaternion();
                // Claws: the front points up and the back looks at us. Otherwise the nose goes to his right hand.
                const FQuat Rest=Load.Sits?Body:Load.Claws?Body*FRotationMatrix::MakeFromXZ(V(.26,0,.97),V(.97,0,-.26)).ToQuat():Body*FQuat(V::UpVector,Id==31?PI:PI*.5)*FQuat(V::ForwardVector,FMath::DegreesToRadians(Load.Flat?74.:0.));
                const V Seat=W.Hands+FRotator(0,W.Yaw,0).RotateVector(V(Load.Flat||Load.Claws||Load.Sits?5:2,0,FMath::Min(Load.Below*(Junk?.9:.62),34.)+2.));
                double T=Show?1.:FMath::Clamp(A.Since/.72,0.,1.);const double Calm=Show?FMath::Exp(-A.Since*.9):1.,Flap=Show&&!Junk?FMath::Max(0.,FMath::Sin(A.Since*1.15)-.72)*3.:0;
                Pose.Wave=Junk?0:Show?.16+1.05*Calm+1.1*Flap:1.4;Pose.Swim=Show?A.FishSwim+A.Since*(7+16*Calm+14*Flap):A.FishSwim*1.4;Pose.Fins=Pose.Swim*.45;Pose.Arch=Junk?0:Id==8||Id==11?.95:FMath::Clamp((Held-80)*.0035,0.,.30);Pose.Puff=1;
                const double Grow=FMath::Lerp(Size,Held,FMath::SmoothStep(.35,1.,T));V At=Seat;FQuat Way0=Rest;
                if(!Show){const V From=W.Mouth;At=FMath::Lerp(From,Seat,FMath::SmoothStep(0.,1.,T))+V(0,0,(150+Held*.4)*4*T*(1-T)*.62);Way0=FQuat::Slerp(FRotator(62,Deg(A.FishWay),0).Quaternion(),Rest,FMath::SmoothStep(.3,1.,T));}
                Tide::Clay::DrawFish(Dry,Id,FTransform(Way0,At),Grow,Pose);Mouth=At+Way0.GetForwardVector()*Grow*.46;
                if(!Show&&A.Clock>=W.NextWake){W.NextWake=A.Clock+.05;Spray(P,At,14,3,.2);}
            }
            // ---- rod, line, float
            if(!Show)
            {
                const V To=A.Stage==EAngle::Fight||A.Stage==EAngle::Haul?Mouth:A.Stage==EAngle::Wait?OnSea(Tide0,A.Float):A.Stage==EAngle::Fly?W.Hang:W.Tip-V(0,0,100);
                const V Pull=A.Stage==EAngle::Load||A.Stage==EAngle::Fly?-V::UpVector:(To-(HandR+Way*140)).GetSafeNormal();
                const auto Path=DrawRod(Dry,HandR,Way,Pull,W.Bend,A.Strain*.10*FMath::Sin(Time*71.),A.Rod);W.Tip=Path.Last();
                uint32 Tone=0xeaf4f6;V End=W.Hang;FQuat Tilt=FQuat::Identity;bool Out=false;double Sag=0;
                if(A.Stage==EAngle::Fly)
                {
                    const double T=FMath::Clamp(A.Since/A.Flight,0.,1.);const V Goal=OnSea(Tide0,A.Target,4);End=FMath::Lerp(W.Release,Goal,T)+V(0,0,ThrowHigh((Goal-W.Release).Size())*4*T*(1-T));
                    Tilt=FRotator(-Time*700,Deg(A.Aim),0).Quaternion();W.Hang=End;Out=true;Sag=22+40*T;
                }
                else if(A.Stage==EAngle::Wait)
                {
                    const double Lift=SeaLift(Tide0,A.Float),E=.12;const V Up=V(-(SeaLift(Tide0,A.Float+P2(E,0))-Lift)/(E*Unit),-(SeaLift(Tide0,A.Float+P2(0,E))-Lift)/(E*Unit),1).GetSafeNormal();
                    End=V(A.Float.X*Unit,A.Float.Y*Unit,Lift+3-A.Dip*1.5);Tilt=FQuat::FindBetweenNormals(V::UpVector,Up)*FRotator(A.DipSpeed*-.10+FMath::Sin(Time*1.7)*4,Deg(A.Aim),0).Quaternion();W.Hang=End;Out=true;Sag=A.Under?6:30;
                }
                else if(A.Stage==EAngle::Fight||A.Stage==EAngle::Haul)
                {
                    const double T=A.Tension;Tone=T>.86?Mix(0xffd86a,0xff5a4a,FMath::Clamp((T-.86)*5.,0.,1.)):T<.22?0xbfd4ec:0xf4fafb;End=Mouth;Out=true;Sag=A.Stage==EAngle::Haul?4:FMath::Clamp(.42-T,0.,.42)*170;
                }
                else
                {
                    // The float dangles on a short line.
                    const V Rest=W.Tip-V(0,0,34);if(W.Hang.IsZero()||(W.Hang-Rest).SizeSquared()>90000)W.Hang=Rest;
                    W.HangSpeed+=((Rest-W.Hang)*95.-W.HangSpeed*4.6)*Dt;W.Hang+=W.HangSpeed*Dt;W.Hang.Z=FMath::Min(W.Hang.Z,W.Tip.Z-20);End=W.Hang;Tilt=FQuat::FindBetweenNormals(V::UpVector,(W.Tip-W.Hang).GetSafeNormal());Sag=0;
                }
                if(A.Stage!=EAngle::Fight&&A.Stage!=EAngle::Haul&&!(A.Stage==EAngle::Wait&&A.Under&&A.Dip>19))DrawFloat(Dry,End,Tilt,Out?1.15:.62);
                TArray<V> Along;for(int I=0;I<Path.Num();I+=2)Along.Add(Path[I]-V(0,0,FMath::Lerp(3.4,1.,double(I)/Path.Num())));Along.Add(W.Tip);
                const double Shake=A.Stage==EAngle::Fight?A.Strain*3.:0;auto Line=Slack(W.Tip,End+Tilt.RotateVector(V(0,0,Out&&A.Stage==EAngle::Wait?8:0)),Sag,Out?18:3);
                if(Shake>0)for(int I=1;I+1<Line.Num();++I)Line[I]+=V(FMath::Sin(Time*83+I*1.9),FMath::Cos(Time*77+I*2.3),0)*Shake;
                DrawThread(Wet,Along,Eye,Pixel,Tone,.75);DrawThread(Wet,Line,Eye,Pixel*(A.Stage==EAngle::Fight?1.35:1.),Tone,.95);
            }
        }
        // ---- who is down there
        for(const auto& S:A.Shades){const double Near=S.Do==FShade::Pass?.55:S.Do==FShade::Come?.30:.12;DrawShade(Wet,Tide0,S.Species,S.At,S.Way,S.Size,S.Swim,(S.Real?.66:.48)*S.Seen,Near);}
        for(const auto& R:W.Rings){const double T=FMath::Clamp((A.Clock-R.Born)/R.Life,0.,1.),E=1-FMath::Square(1-T);Ripple(Wet,Tide0,R.At,6+R.Size*E,5+R.Size*.075,0xf2fcff,FMath::Min(1.2,R.Power*1.25)*(1-T));}
        // ---- where it will land
        if(A.Stage==EAngle::Load||A.Stage==EAngle::Ready)
        {
            const bool Loading=A.Stage==EAngle::Load;const P2 Goal=A.Reach(Loading?A.Power:.0);const uint8 There=Tide::WaterAt(P.Game.Here(),A.Stand,Goal,A.Time);
            const uint32 K=There&Tide::FromSchool?0xffd23f:There&Tide::FromDeep?0x9db8ff:There?0xffffff:0xff6b5b;const V To=OnSea(Tide0,Goal,4),From=W.Hang.IsZero()?To:W.Hang;
            if(Loading)
            {
                const double Hop=ThrowHigh((To-From).Size());
                for(int I=1;I<16;++I)
                {
                    const double T=(I+FMath::Frac(P.T*1.6))/16.;const V At=FMath::Lerp(From,To,T)+V(0,0,Hop*4*T*(1-T)),D=(Eye-At).GetSafeNormal(),X=V::CrossProduct(D,V::UpVector).GetSafeNormal();
                    const double Dot0=FMath::Max(3.6,(Eye-At).Size()*Pixel*5.),Clear=FMath::Min(1.,T*5.)*FMath::Min(1.,(1-T)*7.);Blot(Wet,At-D*3,X,V::CrossProduct(X,D),Dot0*1.5,0x0b3046,.55*Clear,Shining,10);Blot(Wet,At,X,V::CrossProduct(X,D),Dot0,K,.98*Clear,Shining,10);
                }
                const double Beat=P.Subtle?0:3*FMath::Sin(P.T*9);Ripple(Wet,Tide0,Goal,44+Beat,17,0x0b3046,.50,Shining,36);Ripple(Wet,Tide0,Goal,44+Beat,9,K,1.,Shining,36);Blot(Wet,OnSea(Tide0,Goal,5),V::ForwardVector,V::RightVector,15,K,.95,Shining,14);
            }
            else for(int I=1;I<7;++I) // a hint of the direction
            {
                const P2 Q=A.Along(A.Aim,.55+I*.26);if(Tide::Coast(A.Island,Q)<-.12){Blot(Wet,OnSea(Tide0,Q,4),V::ForwardVector,V::RightVector,12,0x0b3046,.32*(1-I/9.),Shining,10);Blot(Wet,OnSea(Tide0,Q,5),V::ForwardVector,V::RightVector,8,0xffffff,.80*(1-I/9.),Shining,10);}
            }
        }
    }
    Dry.Bake(W.Dry.Get(),P.Scene->Base,0,true);if(W.Paint.IsValid())Wet.Bake(W.Wet.Get(),W.Paint.Get(),0,false);
}

// ---------------------------------------------------------------- what the player reads
namespace
{
P2 OnScreen(AHarborHUD& UI,const V& At){const V Q=UI.Surface()->Project(At);return P2(Q.X/UI.Sc,Q.Y/UI.Sc);}
void KeyCap(AHarborHUD& UI,double X,double Y,double Wide,const FString& Label,bool Down,uint32 Tint=0xffffff)
{
    const double Sink=Down?3:0;UI.Round(X-Wide*.5,Y-17,Wide,38,10,0x0c1a22,.55);UI.Round(X-Wide*.5,Y-19+Sink,Wide,36,10,Tint);UI.Txt(Label,X,Y-1+Sink,17,Ink,1,Wide-8,1,true);
}
double Hint(AHarborHUD& UI,double X,double Y,const FString& Key,const FString& Text) // returns the width
{
    const double Kw=FMath::Max(32.,UI.Len(Key,15,0,true)+20);UI.Round(X,Y-15,Kw,30,9,White,.95);UI.Txt(Key,X+Kw*.5,Y,15,Ink,1,Kw,1,true);UI.Txt(Text,X+Kw+9,Y,16.5,White,0,0,.96);
    return Kw+9+UI.Len(Text,16.5)+24;
}
void Bent(AHarborHUD& UI,double X,double Y,double R,double From,double To,double Thick,uint32 K,double Alpha=1) // part of a circle, in degrees
{
    const int Count=FMath::Max(1,FMath::CeilToInt((To-From)/2.));const double Lap=Alpha>=1?.5:0;
    for(int I=0;I<Count;++I){const double A=FMath::DegreesToRadians(FMath::Lerp(From,To,double(I)/Count)-(I?Lap:0)),B=FMath::DegreesToRadians(FMath::Lerp(From,To,double(I+1)/Count)+(I+1<Count?Lap:0));UI.Stroke(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R,Thick,K,Alpha);}
    if(Alpha>=1){const double A0=FMath::DegreesToRadians(From),A1=FMath::DegreesToRadians(To);UI.Dot(X+FMath::Cos(A0)*R,Y+FMath::Sin(A0)*R,Thick*.5,K);UI.Dot(X+FMath::Cos(A1)*R,Y+FMath::Sin(A1)*R,Thick*.5,K);}
}
void Gauge(AHarborHUD& UI,const FAngling& A)
{
    auto& P=*UI.Captain;const auto& W=AnglerView;const double Shake=P.Subtle?0:W.Danger*3.;
    const double X=UI.W*.5+FMath::Sin(P.T*67)*Shake,Y=UI.H-58+FMath::Cos(P.T*59)*Shake,R=150;
    auto At=[](double T){return 200+140*FMath::Clamp(T/1.28,0.,1.);};
    UI.Mask(5,0,UI.H-250,UI.W,250,0x0a1a24,.42);
    Bent(UI,X,Y,R,199,341,27,0x0d1f2a,1);
    const uint32 Tone[]={0x7fb4e6,0x3ccfae,0xffc53d,0xf0524a};const double Cuts[]={.24,.84,1.,1.28};for(int I=3;I>=0;--I)Bent(UI,X,Y,R,At(0),At(Cuts[I]),15,Tone[I],1);
    // How much is left in it: the inner arc runs empty.
    const double Left=FMath::Clamp(1.-A.Tired,0.,1.);Bent(UI,X,Y,R-28,204,336,8,0x0d1f2a,.9);if(Left>.01)Bent(UI,X,Y,R-28,204,204+132*Left,5,Left<.3?0x9be3d8:0xff9d86,.98);
    const double B=FMath::DegreesToRadians(At(A.Tension));const P2 Tip0(X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R);
    UI.Stroke(X+FMath::Cos(B)*(R-52),Y+FMath::Sin(B)*(R-52),Tip0.X,Tip0.Y,5,White,.95);UI.Dot(Tip0.X,Tip0.Y,16,0x0d1f2a,.9);UI.Dot(Tip0.X,Tip0.Y,12.5,White);UI.Dot(Tip0.X,Tip0.Y,7,Tone[A.Tension>1?3:A.Tension>.84?2:A.Tension>.24?1:0]);
    KeyCap(UI,X,Y-38,62,W.ByMouse?TEXT("左键"):TEXT("E"),A.Reeling,A.Reeling?0x9be3d8:0xffffff);
    const bool Loud=W.Danger>.12,Limp=W.Loose>.22;
    const TCHAR* Say=Loud?TEXT("快松手！"):Limp?TEXT("快收线！"):A.Leaping||A.Airborne?TEXT("松手"):A.Stuck?TEXT("左右拉"):A.Tired>=1?TEXT("收线！"):A.GiveLine()?TEXT("松手"):A.Reeling?TEXT("收线"):TEXT("按住收线");
    if(Loud||Limp){const double Wide=UI.Len(Say,20,0,true)+36;UI.Round(X-Wide*.5,Y-19,Wide,34,17,Loud?0xd8393f:0x2f6fc0,.97);UI.Txt(Say,X,Y-2,20,White,1,0,1,true);}
    else UI.Txt(Say,X,Y-3,17,White,1,0,1,true);
    // Lean against a run
    if(A.Running&&!A.Stuck&&FMath::Abs(A.Turn)>.4)
    {
        const int Side=A.Turn>0?-1:1;const bool Does=A.Lean*Side>.3;const double Kx=X+Side*(R+62),Pulse0=P.Subtle?0:4*FMath::Sin(P.T*10);
        KeyCap(UI,Kx+Side*Pulse0,Y-52,W.ByMouse?62:48,W.ByMouse?TEXT("鼠标"):Side<0?TEXT("A"):TEXT("D"),Does,Does?0x9be3d8:0xffffff);UI.Txt(Side<0?TEXT("左"):TEXT("右"),Kx,Y-20,14.5,White,1,0,.9);
    }
}
void CatchCard(AHarborHUD& UI,FAngling& A)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& W=AnglerView;const auto& C=A.Got;const auto& F=Tide::FishInfo(C.Species);const bool Junk=Tide::IsRubbish(C.Species);
    const FString Word=FishWord(P);const auto Rows=UI.Wrapped(Word,17.5,272);const double Price=Junk?154:240,Talk0=Price+(C.Pearl?36:0)+32,Bubble=FMath::Max(62.,Rows.Num()*25.+28),Tall=Talk0+Bubble+24+54+28,Wide=424;
    const double In=P.Subtle?1.:FMath::Clamp((A.Since-.12)*3.6,0.,1.),E=1-FMath::Pow(1-In,3.),X=UI.W-476+(1-E)*120,Y=(UI.H-Tall)*.5-8;if(In<=0)return;
    UI.Opacity=E;UI.Box(X,Y,Wide,Tall,26,Fresh);
    const uint32 Tone=Junk?0x8c98a0:F.Rarity>=4?0xe0474c:F.Rarity==3?0xb86e00:F.Rarity==2?0x7a5ae0:F.Rarity==1?0x2f80ed:Sea;
    const FString Badge=Junk?TEXT("杂物"):C.First?TEXT("新发现"):C.Record?TEXT("新纪录"):TEXT("×")+N(G.S.Fishing.Caught[C.Species]);const bool Proud=!Junk&&(C.First||C.Record);
    UI.Chip(X+28,Y+30,FMath::Max(96.,UI.Len(Badge,17.4,0,true)+30),Badge,Proud?Gold:Soft,Proud?0x4a3200:Muted,30);
    if(!Junk)for(int I=0;I<=FMath::Min(4,F.Rarity);++I)UI.Icon(Star,X+Wide-40-I*27,Y+45,25);
    UI.Txt(F.Name,X+28,Y+98,42,Ink,0,Wide-56,1,true);
    if(!Junk)
    {
        // The tape measure runs out
        const double Run=P.Subtle?1.:FMath::Clamp((A.Since-.35)/.85,0.,1.);const int Now=FMath::RoundToInt32(C.Length*(1-FMath::Pow(1-Run,2.2))/10)*10;
        UI.Txt(Tide::FishSize(Now),X+28,Y+160,48,Tone,0,240,1,true);
        UI.Txt(C.Before>0?TEXT("最大 ")+Tide::FishSize(C.Before):FString(TEXT("图鉴")),X+Wide-28,Y+168,16,C.Before>0?Muted:Sea,2,176);if(C.Before<=0)UI.Hit(X+Wide-168,Y+152,144,32,TEXT("FishLog"),0,0,TEXT("图鉴   B"));
        if(Run<1&&A.Since-W.Counted>.07){W.Counted=A.Since;Cue(P,EFishCue::Tick,.22f,float(.95+Run*.2));}
        auto At=[&](double Length){return FMath::Clamp((Length-F.Small*.6)/(F.Large-F.Small*.6),0.,1.);};
        UI.Round(X+28,Y+198,Wide-56,10,5,Rule);UI.Round(X+28,Y+198,FMath::Max(10.,(Wide-56)*At(Now)),10,5,Tone);if(C.Before>0)UI.Rect(X+28+(Wide-56)*At(C.Before)-1.5,Y+194,3,18,Ink,.7);
    }
    double Line=Y+Price;UI.Icon(Coin,X+44,Line,34);UI.Txt(Tens(C.Yuan/10),X+68,Line,23,Ink,0,0,1,true);
    if(C.Goods>0){UI.Good(C.Item,X+Wide-150,Line,34);UI.Txt(TEXT("×")+N(C.Goods),X+Wide-126,Line,17,Muted,0,104);}
    else if(!Junk)UI.Txt(TEXT("不可食用"),X+Wide-28,Line,17,Red,2,120,1,true);
    if(C.Pearl){Line+=36;UI.Good(Tide::Pearl,X+44,Line,32);UI.Txt(TEXT("珍珠 ×1"),X+68,Line,17,Ink,0,300,1,true);}
    // Shuisheng
    const double Talk=Y+Talk0;UI.Round(X+98,Talk,Wide-126,Bubble,16,0xeaf6f4);for(int K=0;K<8;++K)UI.Rect(X+91+K,Talk+Bubble*.5-K*.9,1.4,K*1.8,0xeaf6f4);
    UI.Dot(X+58,Talk+Bubble*.5,31,Leaf);UI.Face(1,X+58,Talk+Bubble*.5-2,62);UI.Lines(Word,X+116,Talk+Bubble*.5-(Rows.Num()-1)*12.5,17.5,272,Ink,1.43,3);
    const double By=Talk+Bubble+24;const FString Full=G.S.Fishing.Creel.Num()>=Tide::CreelRoom?TEXT("冰桶已满"):TEXT("");
    if(Junk)
    {
        const double Bw=(Wide-68)*.5;UI.Button(X+28,By,Bw,54,TEXT("出售"),TEXT("FishKeep"),0,0,Primary,Coin);UI.Button(X+40+Bw,By,Bw,54,TEXT("丢弃"),TEXT("FishFree"),0,0,OnLight);
        for(int I=0;I<2;++I)UI.Txt(N(I+1),X+42+I*(Bw+12),By+13,11.5,I?Muted:White,1,0,.8,true);
        UI.Opacity=1;return;
    }
    const double Bw=(Wide-76)/3;FString Why;const bool Tank=Tide::CanDonate(G,C.Species,C.Length,&Why);
    UI.Button(X+28,By,Bw,54,TEXT("放入冰桶"),TEXT("FishKeep"),0,0,Primary,-1,Full.IsEmpty(),Full);UI.Button(X+38+Bw,By,Bw,54,TEXT("放生"),TEXT("FishFree"),0,0,OnLight);UI.Button(X+48+Bw*2,By,Bw,54,TEXT("捐赠"),TEXT("FishGive"),0,0,OnLight,-1,Tank,Why);
    for(int I=0;I<3;++I)UI.Txt(N(I+1),X+42+I*(Bw+10),By+13,11.5,I?Muted:White,1,0,.8,true);
    UI.Opacity=1;
}
}
FString FishWord(const AIslandCaptain& P)
{
    const auto& C=P.Angling.Got;const auto& S=P.Game.S.Fishing;if(C.Species<0)return FString();
    const auto& F=Tide::FishInfo(C.Species);const int Count=S.Caught.IsValidIndex(C.Species)?S.Caught[C.Species]:1;if(Count<=1)return F.Name?F.Note:TEXT("");
    if(C.Species==28){const TCHAR* L[]={TEXT("又是左脚的。"),TEXT("第三只左脚的。谁光丢左脚？"),TEXT("第四只。右脚的呢？"),TEXT("五只左脚。开店吧。"),TEXT("别数了，左脚的。")};return L[FMath::Min(Count-2,4)];}
    if(C.Species==29)return Count%2?TEXT("又一张。海里干净点了。"):TEXT("网比鱼多。");
    if(C.Species==30)return Count%2?TEXT("不是同一个人的。"):TEXT("又断一根。得多大的鱼？");
    if(C.Species==31)return Count%2?TEXT("桶够了。真够了。"):TEXT("凑一对，挑水。");
    if(C.Species==Tide::BigOne)return TEXT("一米二。没长。它跟我一样，不长了。");
    if(C.Species==12)return Count%2?TEXT("别吃。"):TEXT("气鼓鼓的。别吃。");
    if(C.Record)return C.Length-C.Before>=80?TEXT("大不少。留着跟人吹。"):TEXT("比上回长。量两遍了。");
    const double Big=double(C.Length-F.Small)/FMath::Max(1,F.Large-F.Small);
    const TCHAR* Great[]={TEXT("这条像样。"),TEXT("行啊你。"),TEXT("够沉。胳膊酸没？")};
    const TCHAR* Plain[]={TEXT("正常个头。"),TEXT("能吃。"),TEXT("还行。"),TEXT("凑一盘。"),TEXT("老样子。")};
    const TCHAR* Tiny[]={TEXT("小了，放了吧。"),TEXT("没断奶呢。"),TEXT("它妈在找它。")};
    return Big>.72?Great[Count%3]:Big<.24?Tiny[Count%3]:Plain[Count%5];
}
bool FishingPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Fishing)return FishLogPages(UI,Page);
    auto& P=*UI.Captain;auto& A=P.Angling;auto& W=AnglerView;auto& S=P.Game.S;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    UI.Mx=P.Cursor.X/UI.Sc;UI.My=P.Cursor.Y/UI.Sc; // also above the horizon, where the pointer meets no ground
    const bool Show=A.Stage==EAngle::Show;
    if(W.Danger>.02){UI.Mask(6,0,0,UI.W,190,0xe0474c,W.Danger*.5);UI.Mask(5,0,UI.H-190,UI.W,190,0xe0474c,W.Danger*.5);}
    if(!Show&&A.Stage!=EAngle::Fight)UI.Mask(5,0,UI.H-170,UI.W,170,0x0a1a24,.44);
    // ---- what is left
    if(!Show)
    {
        const FString Bait0=N(S.Pack[Tide::Bait]),Room=Ratio(S.Fishing.Creel.Num(),Tide::CreelRoom),Breath=N(S.Energy);double X=30;const double Y=36;
        auto Pill=[&](int Icon0,const FString& Text,bool Low,FName Id,const FString& Help){const double Wide=60+UI.Len(Text,18,0,true);UI.Round(X,Y,Wide,42,21,Low?0xffe3df:Fresh,.95);if(Icon0==Basket)UI.Sprite(TEXT("Fishing"),31,X+24,Y+20,32);else if(Icon0<0)UI.Good(-Icon0,X+24,Y+21,30);else UI.Icon(Icon0,X+24,Y+21,28);UI.Txt(Text,X+44,Y+21.5,18,Low?Red:Ink,0,0,1,true);if(!Id.IsNone())UI.Hit(X,Y,Wide,42,Id,0,0,Help);X+=Wide+10;};
        Pill(-Tide::Bait,Bait0,S.Pack[Tide::Bait]<3,NAME_None,FString());Pill(Heart,Breath,S.Energy<P.Game.EnergyCost(2)*2,NAME_None,FString());Pill(Basket,Room,S.Fishing.Creel.Num()>=Tide::CreelRoom-1,TEXT("FishBucket"),TEXT("冰桶"));
        UI.Button(X+4,Y,96,42,TEXT("图鉴"),TEXT("FishLog"),0,0,OnDark,Book);
        UI.Button(UI.W-138,Y,108,42,TEXT("收竿"),TEXT("Back"),0,0,OnDark);
    }
    const double Low=UI.H-46;
    if(A.Stage==EAngle::Ready||A.Stage==EAngle::Walk||A.Stage==EAngle::Load)
    {
        const bool Fresh0=A.Miss!=EMiss::None&&A.Clock-A.MissAt<2.4;
        if(Fresh0&&A.Stage!=EAngle::Load)
        {
            const TCHAR* Why[]={TEXT(""),TEXT("提竿过早"),TEXT("提竿过晚"),TEXT("线断了"),TEXT("脱钩"),TEXT("没抛进水里"),TEXT("已收竿")};
            const FString Text=Why[int(A.Miss)];const double Age=A.Clock-A.MissAt,Pop=P.Subtle?1.:FMath::Clamp(Age*6.,0.,1.),Wide=UI.Len(Text,22,0,true)+56,Alpha=Pop*FMath::Clamp((2.4-Age)*3.,0.,1.);
            UI.Round((UI.W-Wide)*.5,UI.H-160-8*Pop,Wide,50,25,A.Miss==EMiss::Recalled||A.Miss==EMiss::Sand?Deep:0xc93c40,.94*Alpha);UI.Txt(Text,UI.W*.5,UI.H-135-8*Pop,22,White,1,0,Alpha,true);
        }
        if(A.Stage==EAngle::Load)
        {
            // What kind of water that is
            const P2 Goal=A.Reach(A.Power);const uint8 There=Tide::WaterAt(P.Game.Here(),A.Stand,Goal,A.Time);const P2 At=OnScreen(UI,V(Goal.X*Unit,Goal.Y*Unit,P.Scene->WaterHeight));
            const FString Name=Tide::WaterName(There);const double Wide=UI.Len(Name,18,0,true)+30;const double Lx=FMath::Clamp(At.X,Wide*.5+24,UI.W-Wide*.5-24),Ly=At.Y-72<92?At.Y+30:At.Y-72;UI.Round(Lx-Wide*.5,Ly,Wide,34,17,There&Tide::FromSchool?Gold:There&Tide::FromDeep?0x3b57b8:There?Deep:Red,.94);UI.Txt(Name,Lx,Ly+17,18,There&Tide::FromSchool?0x4a3200:White,1,0,1,true);
            UI.Txt(TEXT("松开抛竿"),UI.W*.5,Low,20,White,1,0,1,true);
        }
        else
        {
            double X=UI.W*.5-150;X+=Hint(UI,X,Low,TEXT("E"),TEXT("按住蓄力"));Hint(UI,X,Low,TEXT("A D"),TEXT("方向"));
        }
    }
    else if(A.Stage==EAngle::Fly||A.Stage==EAngle::Wait)
    {
        const P2 At=OnScreen(UI,V(A.Float.X*Unit,A.Float.Y*Unit,P.Scene->WaterHeight));
        if(A.Under)
        {
            const double Pop=P.Subtle?1.:1.+.5*FMath::Exp(-A.Gone*9.);UI.Dot(At.X,At.Y-74,34*Pop,Gold);UI.Round(At.X-4.5*Pop,At.Y-74-19*Pop,9*Pop,23*Pop,4,0x3a2a00);UI.Dot(At.X,At.Y-74+13*Pop,5*Pop,0x3a2a00);
            KeyCap(UI,UI.W*.5-62,UI.H-104,64,W.ByMouse?TEXT("左键"):TEXT("E"),false,Gold);UI.Txt(TEXT("提竿！"),UI.W*.5-20,UI.H-105,34,White,0,0,1,true);
        }
        else if(A.Stage==EAngle::Wait)
        {
            bool Close=false;for(const auto& Q:A.Shades)Close|=Q.Do==FShade::Look||Q.Do==FShade::Nudge;
            const int Fights=S.Fishing.Fights;UI.Txt(Fights<4&&Close?TEXT("浮漂沉下去再提竿"):TEXT("等待"),UI.W*.5,Low,19,White,1,0,.95,true);
        }
    }
    else if(A.Stage==EAngle::Fight)Gauge(UI,A);
    else if(Show)CatchCard(UI,A);
    return true;
}
}
