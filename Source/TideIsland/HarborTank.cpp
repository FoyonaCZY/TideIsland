#include "HarborFishing.h"
#include "CoastalScene.h"
#include "HarborHUD.h"
#include "IslandBuildKit.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFishModels.h"
#include "IslandMuseum.h"
#include "IslandPose.h"
#include "IslandStage.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace Harbor;

// The big tank of the aquarium page. It stands far away from the islands and has its own light (M_Tank).
// X goes away from the viewer, Y to the right, Z up. The glass is at X=0, the sand at Z=0, the surface at Z=560.
namespace
{
using V=FVector;
using FMesh=Tide::Clay::Batch;
using Tide::Clay::ESurf;
using Tide::Clay::Mix;
using Tide::Clay::Noise;
namespace Kit=Tide::Clay::Kit;
namespace Folk=Tide::Folk;
const V TankSpot(-160000,20000,400);
constexpr double TankTop=560,TankDeep=940;
enum ETankLife : int {Swims,Upright,Floor,Sideways,Sits,Hovers,Backwards};
struct FTankWay {double X,AX,Y,AY,Z,AZ,Pace;int Life;};
const FTankWay TankWays[Tide::RealFish]={
    {420,120,   0,430,300,40,.16,Swims},{560,140,  60,520,392,50,.25,Swims},{300, 90, -60,380,452,34,.27,Swims},{265, 60,-190,220, 58,12,.11,Swims},
    {225, 40, 250,110,215,40,.12,Hovers},{360, 90,-120,330,232,40,.15,Swims},{330,110, 100,430,276,50,.16,Swims},{290, 80,-260,200,182,40,.13,Swims},
    {520, 40,-370, 60,300,34,.09,Upright},{450,110, 160,360,352,50,.14,Swims},{165, 24, -95, 60,  8, 0,.05,Floor},{245, 30, 205, 60, 40, 8,.08,Swims},
    {205, 45, -30,190,262,56,.13,Hovers},{480, 90,-200,300,424,44,.13,Backwards},{300, 60, 330,120,142,34,.10,Hovers},{330,  0,-428,  0,150, 0,.00,Sits},
    {125, 14,  70, 80,  7, 0,.09,Floor},{140, 18,-240,110,  7, 0,.12,Sideways},{640,150,   0,640,322,60,.23,Swims},{380, 60, 380,140,118,26,.08,Hovers},
    {340,100, -30,400,330,56,.15,Swims},{500,220,  80,520,104,54,.12,Swims},{262, 76, 120,330,306,40,.13,Swims},{235, 14, 300, 70, 12, 0,.06,Floor},
    {540,120, -80,560,512,14,.25,Swims},{700,110,   0,760,366,60,.22,Swims},{610, 90,-120,330,306,40,.07,Swims},{400,190,  40,470,196,56,.10,Swims}};
struct FTankView
{
    TWeakObjectPtr<ACoastalScene> Scene;TWeakObjectPtr<UProceduralMeshComponent> Still,Live,Veil,Far[2],Crowd[4]; // Live is made anew every frame, Far and Crowd take turns
    int Frame=0;TWeakObjectPtr<UMaterialInstanceDynamic> Paint;TWeakObjectPtr<UMaterialInterface> Light;
    bool Built=false,Open=false;double Clock=0;
    V Off[Tide::RealFish]={},Speed[Tide::RealFish]={},At[Tide::RealFish]={};double Panic[Tide::RealFish]={},Beat[Tide::RealFish]={};
    TArray<TPair<V,double>> Taps;bool Tapped=false;
} TankView;

double TankSize(int Length){return 34+Length*.104;}
bool TankLayers(ACoastalScene* S)
{
    auto& W=TankView;if(!S)return false;
    if(W.Scene.Get()!=S||!W.Still.IsValid()||!W.Live.IsValid()||!W.Veil.IsValid()||!W.Far[1].IsValid()||!W.Crowd[3].IsValid()||!W.Paint.IsValid())
    {
        W=FTankView();W.Scene=S;
        auto* Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Tank.M_Tank"));if(!Source)return false;
        auto* Mid=UMaterialInstanceDynamic::Create(Source,S);Mid->SetVectorParameterValue(TEXT("Middle"),FLinearColor(TankSpot));Mid->SetVectorParameterValue(TEXT("Way"),FLinearColor(1,0,0));
        Mid->SetScalarParameterValue(TEXT("Front"),0);Mid->SetScalarParameterValue(TEXT("Depth"),float(TankDeep));Mid->SetScalarParameterValue(TEXT("Tall"),float(TankTop));
        W.Paint=Mid;W.Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Shoal.M_Shoal"));
        for(auto* Slot:{&W.Still,&W.Live,&W.Veil,&W.Far[0],&W.Far[1],&W.Crowd[0],&W.Crowd[1],&W.Crowd[2],&W.Crowd[3]}){*Slot=S->MakeLayer();(*Slot)->SetWorldLocation(TankSpot);(*Slot)->SetCastShadow(false);}
        W.Veil->SetTranslucentSortPriority(4);
    }
    return true;
}
void Boulder(FMesh& M,const V& At,const V& R,int Salt,uint32 K)
{
    const int From=M.Pos.Num();Kit::Ball(M,At,R,K,16,10);
    for(int I=From;I<M.Pos.Num();++I)
    {
        const V D=(M.Pos[I]-At)/R;const double A=FMath::Atan2(D.Y,D.X),N=FMath::Sin(A*3+Salt)*.09+FMath::Sin(A*5+D.Z*4+Salt*2)*.07+FMath::Sin(D.Z*7+Salt)*.05;M.Pos[I]=At+D*R*(1+N);
        const double Up=FMath::Clamp(D.Z*.5+.5,0.,1.);const FColor C=Tide::Clay::RGB(Mix(Mix(0x2f4f63,K,Up),0x7fb07a,FMath::Max(0.,D.Z-.35)*.55)).ToFColor(false);M.Col[I]=FColor(C.R,C.G,C.B,M.Col[I].A);
    }
}
void Branch(FMesh& M,const V& At,const V& Dir,double Long,double R,uint32 K,uint32 Tip,int Depth,int Salt)
{
    const V End=At+Dir*Long;Kit::Worm(M,{{At,R,K},{(At+End)*.5+V(0,0,Long*.06),R*.86,K},{End,R*.72,Depth?K:Tip}},7);if(!Depth){Kit::Ball(M,End,V(R*.95),Tip,7,5);return;}
    for(int I=0;I<3;++I){const double A=I*2.1+Salt*.7,S=.55+.3*Noise(I,Salt,7);const V D=(Dir+V(FMath::Cos(A),FMath::Sin(A),.25)*S).GetSafeNormal();Branch(M,End,D,Long*.74,R*.72,Mix(K,Tip,.3),Tip,Depth-1,Salt*3+I);}
}
void Kelp(FMesh& M,const V& At,double High,int Salt,uint32 Low,uint32 Top)
{
    constexpr int N=12;const double Yaw=Noise(Salt,1,3)*3;const V Side(FMath::Cos(Yaw)*.5,FMath::Sin(Yaw)*.5+.6,0);int Old[2]={0,0};M.Surf=ESurf::Leaf;
    for(int Face=0;Face<2;++Face)for(int I=0;I<=N;++I)
    {
        const double T=double(I)/N,Wide=(8+5*FMath::Sin(T*9+Salt))*FMath::Min(1.,(1-T)*3.+.05);const V Q=At+V(FMath::Sin(T*4+Salt)*16*T,FMath::Cos(T*3.4+Salt)*20*T,T*High),Nn=V(Face?1:-1,0,.35).GetSafeNormal();
        M.Sway=T*1.6;const int A=M.Vertex(Q-Side*Wide,Nn,Mix(Low,Top,T)),B=M.Vertex(Q+Side*Wide,Nn,Mix(Low,Top,T*.8));
        if(I){if(Face){M.TriangleIndex(Old[0],Old[1],B);M.TriangleIndex(Old[0],B,A);}else {M.TriangleIndex(Old[0],B,Old[1]);M.TriangleIndex(Old[0],A,B);}}Old[0]=A;Old[1]=B;
    }
    M.Sway=0;M.Surf=ESurf::Paint;
}
void BuildTank()
{
    auto& W=TankView;FMesh M;M.Set(V::ZeroVector);
    // Sand, a little higher towards the back, and the wall of water behind everything.
    constexpr int NX=26,NY=44;M.Surf=ESurf::Soil;const int Base=M.Pos.Num();
    auto High=[](double X,double Y){return 10*FMath::Sin(X*.011+Y*.006)+7*FMath::Sin(Y*.017-X*.008)+FMath::Square(FMath::Max(0.,X-420)/520.)*70+FMath::Square(FMath::Max(0.,FMath::Abs(Y)-420)/600.)*60;};
    for(int I=0;I<=NX;++I)for(int J=0;J<=NY;++J)
    {
        const double X=FMath::Lerp(-40.,TankDeep+80,double(I)/NX),Y=FMath::Lerp(-1250.,1250.,double(J)/NY),Z=High(X,Y);const V N=V(-(High(X+5,Y)-Z)/5,-(High(X,Y+5)-Z)/5,1).GetSafeNormal();
        M.Vertex(V(X,Y,Z),N,Mix(0xe6cf9c,0xc9ab74,Noise(I,J,5)*.7));
    }
    for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){const int A=Base+I*(NY+1)+J,D=A+NY+1;M.TriangleIndex(A,D,D+1);M.TriangleIndex(A,D+1,A+1);}
    M.Surf=ESurf::Paint;
    auto Wall=[&](V A,V B,V C0,V D,V N){const int I=M.Vertex(A,N,0x1c6f8e);M.Vertex(B,N,0x1c6f8e);M.Vertex(C0,N,0x2f9fb8);M.Vertex(D,N,0x2f9fb8);M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);M.TriangleIndex(I,I+2,I+1);M.TriangleIndex(I,I+3,I+2);};
    Wall(V(TankDeep+70,-1300,-60),V(TankDeep+70,1300,-60),V(TankDeep+70,1300,1200),V(TankDeep+70,-1300,1200),V(-1,0,0));
    // Rocks: a cave on the left for the octopus and the eel, a ledge on the right for the grouper.
    Boulder(M,V(360,-470,40),V(130,170,120),1,0x8a8f86);Boulder(M,V(330,-430,116),V(74,84,46),2,0x9a9c8e);Boulder(M,V(520,-640,90),V(150,170,190),3,0x7f8a86);Boulder(M,V(230,-560,10),V(90,110,54),4,0x969a8c);
    Boulder(M,V(430,520,46),V(140,190,86),5,0x8d918a);Boulder(M,V(330,430,14),V(80,96,42),6,0x9c9f92);Boulder(M,V(600,690,120),V(150,150,210),7,0x7c8783);Boulder(M,V(210,250,2),V(58,70,34),8,0xa3a394);Boulder(M,V(760,120,20),V(170,220,80),9,0x7c8783);
    // Corals and fans
    M.Surf=ESurf::Plastic;
    Branch(M,V(300,-350,20),V(.1,.2,1).GetSafeNormal(),52,8,0xe8604f,0xffc2a8,2,1);Branch(M,V(420,410,110),V(-.1,-.1,1).GetSafeNormal(),58,9,0xc05aa8,0xf5b9e6,2,2);Branch(M,V(560,-430,70),V(0,.2,1).GetSafeNormal(),66,10,0xf0953c,0xffe1a0,2,3);
    Branch(M,V(250,380,40),V(0,.1,1).GetSafeNormal(),38,6,0xffc53d,0xfff0b8,2,4);Branch(M,V(680,300,60),V(.1,-.2,1).GetSafeNormal(),72,11,0x4f8fd0,0xbfe0ff,2,5);Branch(M,V(205,-430,50),V(-.2,.1,1).GetSafeNormal(),32,5.5,0xff8fb0,0xffe0ea,2,6);
    for(int I=0;I<26;++I){const V O(210+Noise(I,1,41)*60,240+Noise(I,2,41)*70-20,30+Noise(I,3,41)*6);const double A=I*2.4;M.Sway=0;Kit::Worm(M,{{O,2.6,0x39b59a},{O+V(FMath::Cos(A)*5,FMath::Sin(A)*5,13),2.1,0x5fd6b4},{O+V(FMath::Cos(A)*9,FMath::Sin(A)*9,24),2.9,0xf6e58d}},6);} // an anemone
    for(int I=0;I<9;++I){const double X=130+Noise(I,1,51)*260,Y=(Noise(I,2,51)-.5)*760;for(int K=0;K<5;++K){const double A=K*1.257+I;Kit::Worm(M,{{V(X,Y,High(X,Y)+3),3.4,uint32(I%2?0xff7a4a:0xf2c14e)},{V(X+FMath::Cos(A)*13,Y+FMath::Sin(A)*13,High(X,Y)+1.4),1.2,uint32(I%2?0xffb08a:0xffe08e)}},6);}}
    for(int I=0;I<40;++I){const double X=60+Noise(I,1,61)*420,Y=(Noise(I,2,61)-.5)*1100;Kit::Ball(M,V(X,Y,High(X,Y)+1),V(3+Noise(I,3,61)*8,3+Noise(I,4,61)*9,2+Noise(I,5,61)*4),Mix(0x9aa39c,0xe9dfc8,Noise(I,6,61)),8,5);}
    // The left slipper Lao Fan's tank was famous for
    Tide::Clay::DrawFish(M,Tide::RealFish,FTransform(FRotator(9,38,14),V(150,150,High(150,150)+7)),30);
    M.Surf=ESurf::Paint;
    for(int I=0;I<34;++I){const bool Left=I%2>0;const double X=380+Noise(I,1,71)*500,Y=(Left?-1:1)*(330+Noise(I,2,71)*560);Kelp(M,V(X,Y,High(X,Y)-4),170+Noise(I,3,71)*330,I,0x24634e,I%3?0x7fbf5a:0xb7c95a);}
    for(int I=0;I<16;++I){const double X=120+Noise(I,1,81)*160,Y=(I%2?1:-1)*(250+Noise(I,2,81)*330);Kelp(M,V(X,Y,High(X,Y)-3),46+Noise(I,3,81)*70,I+90,0x2f7a5a,0x9fd873);}
    // The surface from below
    {
        M.Surf=ESurf::Glow;constexpr int N=20;const int From=M.Pos.Num();for(int I=0;I<=N;++I)for(int J=0;J<=N;++J){const double X=FMath::Lerp(-60.,TankDeep+70,double(I)/N),Y=FMath::Lerp(-1300.,1300.,double(J)/N);M.Vertex(V(X,Y,TankTop+8*FMath::Sin(X*.03+Y*.02)),V(0,0,-1),Mix(0x9fe9ee,0x58c4d6,Noise(I,J,9)));}
        for(int I=0;I<N;++I)for(int J=0;J<N;++J){const int A=From+I*(N+1)+J,D=A+N+1;M.TriangleIndex(A,D+1,D);M.TriangleIndex(A,A+1,D+1);}
        M.Surf=ESurf::Paint;
    }
    const int Solid=M.Pos.Num();(void)Solid;M.Bake(W.Still.Get(),W.Paint.Get(),0,false);W.Built=true;
}
// One of the shoal far behind: a flat shape in the haze, 14 points instead of 600.
void Minnow(FMesh& M,const V& At,double Way,double Size,double Swim)
{
    static constexpr double Half[]={.01,.075,.095,.07,.025,.02,.085};const V Fore(0,Way,0);const int From=M.Pos.Num();
    for(int I=0;I<7;++I)
    {
        const double T=I/6.;const V Q=At+Fore*((.5-T)*Size)+V(FMath::Sin(Swim-T*4)*T*T*Size*.10,0,0);M.Vertex(Q+V(0,0,Half[I]*Size),V(-.4,0,.9),0x6fb0c4);M.Vertex(Q-V(0,0,Half[I]*Size),V(-.9,0,-.3),0xd8eef2);
        if(I){const int A=From+I*2-2;M.TriangleIndex(A,A+1,A+3);M.TriangleIndex(A,A+3,A+2);M.TriangleIndex(A,A+3,A+1);M.TriangleIndex(A,A+2,A+3);}
    }
}
int VeilVertex(FMesh& M,const V& At,uint32 K,double Alpha,int Kind){const int I=M.Vertex(At,V(-1,0,0),K,FVector2D(Kind,1));M.Col[I].A=uint8(FMath::Clamp(Alpha*255.,0.,255.));return I;}
void Beam(FMesh& M,double X,double Y,double Wide,double Lean,double Alpha)
{
    int Old[3]={0,0,0};for(int I=0;I<=5;++I)
    {
        const double T=I/5.,Z=TankTop*(1-T*1.02),Yy=Y+Lean*T,Half=Wide*(1+T*.9),A=Alpha*(1-T)*FMath::Min(1.,T*8+.35);
        const int Now[3]={VeilVertex(M,V(X,Yy-Half,Z),0xc9fff2,0,2),VeilVertex(M,V(X,Yy,Z),0xc9fff2,A,2),VeilVertex(M,V(X,Yy+Half,Z),0xc9fff2,0,2)};
        if(I)for(int J=0;J<2;++J){M.TriangleIndex(Old[J],Old[J+1],Now[J+1]);M.TriangleIndex(Old[J],Now[J+1],Now[J]);}for(int J=0;J<3;++J)Old[J]=Now[J];
    }
}
// Where one of them is, without the fright.
V TankPath(int I,double T)
{
    const auto& Q=TankWays[I];const double P0=I*1.73,A=T*Q.Pace*2;
    return V(Q.X+Q.AX*FMath::Cos(A*.93+P0*1.31),Q.Y+Q.AY*FMath::Sin(A+P0),Q.Z+Q.AZ*FMath::Sin(A*.61+P0*2.1));
}
}

namespace Harbor
{
bool TankOpen(const AIslandCaptain& P){return P.IsPlaying&&P.Page==EPage::Museum&&Tide::Aquarium(P.Game)!=nullptr&&TankView.Built;}
void TankLens(const AIslandCaptain& P,FVector& Eye,FRotator& Look,double& Fov)
{
    const double Sway=P.Subtle?0:1;Eye=TankSpot+V(-600,FMath::Sin(P.T*.16)*16*Sway,236+FMath::Sin(P.T*.21)*5*Sway);Look=FRotator(-1.2,FMath::Sin(P.T*.13)*.9*Sway,0);Fov=62;
}
void TankCast(AIslandCaptain& P,double)
{
    auto& W=TankView;const bool Want=P.IsPlaying&&P.Page==EPage::Museum&&Tide::Aquarium(P.Game)!=nullptr;
    if(!Want)
    {
        if(W.Open){W.Open=false;for(auto* Slot:{&W.Still,&W.Live,&W.Veil,&W.Far[0],&W.Far[1],&W.Crowd[0],&W.Crowd[1],&W.Crowd[2],&W.Crowd[3]})if(Slot->IsValid())(*Slot)->SetVisibility(false);}
        return;
    }
    if(!TankLayers(P.Scene.Get()))return;
    if(!W.Built)BuildTank();
    if(!W.Open){W.Open=true;W.Frame=0;W.Clock=100+P.Game.S.Day*7;for(auto* Slot:{&W.Still,&W.Live,&W.Veil,&W.Far[0],&W.Far[1],&W.Crowd[0],&W.Crowd[1],&W.Crowd[2],&W.Crowd[3]})(*Slot)->SetVisibility(true);}
    const double Dt=FMath::Min(P.GetWorld()->GetDeltaSeconds(),.1f);W.Clock+=Dt;const double T=W.Clock;
    FMesh M,Air,Behind[2];M.Deform=Air.Deform=Behind[0].Deform=Behind[1].Deform=true;Air.RawUV=true;for(FMesh* Q:{&M,&Air,&Behind[0],&Behind[1]})Q->Set(V::ZeroVector);const auto& Tank=P.Game.S.Museum.Tank;
    // What is small on the screen moves less than a pixel in a frame: those fish are drawn anew in every second one, half of them each time.
    const bool All=W.Frame==0,Due[]={All||W.Frame%2==0,All||W.Frame%2==1};const int Turn=W.Frame++%4;
    for(int I=0;I<Tide::RealFish&&I<Tank.Num();++I)if(Tank[I]>0)
    {
        const auto& Q=TankWays[I];const V Home=TankPath(I,T),Next=TankPath(I,T+.12);const double Size=TankSize(Tank[I]);
        // Somebody taps the glass: away, and slowly back.
        for(const auto& Tap:W.Taps)if(T-Tap.Value<.06){const V Off=Home+W.Off[I]-Tap.Key;const double D=FVector2D(Off.Y,Off.Z).Size();if(D<230){const double F=(1-D/230)*(Q.Life==Swims?620:300);W.Speed[I]+=V(F*.55,(Off.Y>=0?1:-1)*F,Q.Life==Swims||Q.Life==Hovers?(Off.Z>=0?.3:-.3)*F:0);W.Panic[I]=1;}}
        W.Speed[I]*=FMath::Exp(-Dt*2.1);W.Off[I]+=W.Speed[I]*Dt;W.Off[I]*=FMath::Exp(-Dt*.45);W.Panic[I]=FMath::Max(0.,W.Panic[I]-Dt*.8);
        const V At=Home+W.Off[I],Way=(Next-Home)/.12+W.Speed[I];const double Pace=Way.Size();W.At[I]=At;W.Beat[I]+=Dt*(2.6+Pace/FMath::Max(24.,Size)*5.2);
        Tide::Clay::FFishPose Pose;Pose.Swim=W.Beat[I];Pose.Fins=T*2.2+I;Pose.Wave=FMath::Clamp(.35+Pace/FMath::Max(30.,Size)*.5,.35,1.4);Pose.Fine=Size*900/(At.X+600)>95;
        double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Way.Z,FVector2D(Way.X,Way.Y).Size()+20)),-24.,24.),Roll=0;double Lift=0;
        switch(Q.Life)
        {
        case Upright:Pitch=74+6*FMath::Sin(T*.7);Yaw=T*9;Pose.Wave=.55;break;
        case Floor:Pitch=0;Lift=I==10?2:4;if(I==10){Yaw=150;Pose.Wave=.22+W.Panic[I];Pose.Swim=T*1.4;}else Pose.Wave=.12+W.Panic[I]*.8;Pose.Fins=T*(1.2+Pace*.12);break;
        case Sideways:Yaw=180+18*FMath::Sin(T*.21);Pitch=0;Pose.Fins=T*(1.5+Pace*.22);break;
        case Sits:Yaw=196;Pitch=-6;Pose.Fins=T*.9;break;
        case Hovers:Yaw=180+62*FMath::Sin(T*.13+I);Pitch*=.4;Pose.Wave=.4;break;
        case Backwards:Yaw+=180;Pitch=-Pitch;Pose.Wave=.6;break;
        default:Roll=FMath::Clamp(Way.Y*.05,-6.,6.);
        }
        if(I==12)Pose.Puff=FMath::Min(1.,W.Panic[I]*1.6);
        if(I==21)Pose.Fins=T*1.7;
        if(Pose.Fine)Tide::Clay::DrawFish(M,I,FTransform(FRotator(Pitch,Yaw,Roll),At+V(0,0,Lift)),Size,Pose);
        else if(Due[I%2])Tide::Clay::DrawFish(Behind[I%2],I,FTransform(FRotator(Pitch,Yaw,Roll),At+V(0,0,Lift)),Size,Pose);
    }
    // A shoal far behind, so an empty tank is not a dead one.
    for(int I=0;I<22;++I)if(Due[I%2])
    {
        const double A=T*.16+I*.085,B=T*.6+I*1.9;const V At(830+30*FMath::Sin(B),720*FMath::Sin(A)+40*FMath::Cos(B),330+70*FMath::Sin(A*1.7)+(I%4)*20+8*FMath::Sin(B*1.3));Minnow(Behind[I%2],At,FMath::Cos(A)>0?1:-1,46,T*9+I);
    }
    for(int K=0;K<2;++K)if(Due[K])Behind[K].Bake(W.Far[K].Get(),W.Paint.Get(),0,false);
    // Bubbles
    const V Vents[]={V(340,-300,30),V(470,380,110),V(700,60,80)};M.Surf=ESurf::Plastic;
    for(int S=0;S<3;++S)for(int I=0;I<9;++I){const double U=FMath::Frac(T*(.13+.02*(I%3))+I*.111+S*.3);Kit::Ball(M,Vents[S]+V(FMath::Sin(U*17+I)*7,FMath::Cos(U*13+I*2)*9,U*(TankTop-Vents[S].Z)),V(2.2+3.6*U+(I%3)*.8),0xe6fbff,7,5);}
    M.Surf=ESurf::Paint;
    // Who stands in front of the glass, only as dark shapes
    {
        // Nobody looks at them, so they take turns: one of the four in every frame.
        using namespace Tide::Folk;auto& S=P.Game.S;
        for(int Who=0;Who<4;++Who)if(All||Who==Turn)
        {
            FMesh Body;Body.Deform=true;Body.Set(V::ZeroVector);auto Visitor=[&](const FLook& Look,const FPose& Pose,double X,double Y,double Yaw){DrawCharacter(Body,Look,Pose,FTransform(FRotator(0,Yaw,0),V(X,Y,-34)));};
            FTIGuest Q;Q.Size=1;
            if(Who==0)Visitor(PlayerLook(S.Color,S.Hair,S.Hat),Act(EAct::Idle,T,3),-74,-236,12);
            else if(Who==1){Q.Id=5;Q.Type=4;Q.Look=977;Visitor(LookOf(Q,0),Act(EAct::Photo,T,5),-70,196,-12);}
            else if(Who==2){Q.Id=3;Q.Type=2;Q.Look=4127;Q.Size=2;Visitor(LookOf(Q,0),Act(EAct::LookAround,T,8),-82,-318,18);}
            else {Q.Id=9;Q.Type=1;Q.Look=6151;Visitor(LookOf(Q,0),Act(EAct::Point,T,2),-78,272,-20);}
            for(int I=0;I<Body.Pos.Num();++I){const double Rim=FMath::Clamp(Body.Nrm[I].X*.8+.1,0.,1.)*.5+FMath::Clamp(Body.Nrm[I].Z,0.,1.)*.35;const FColor K=Tide::Clay::RGB(Mix(0x050d14,0x1c5668,Rim)).ToFColor(false);Body.Col[I]=FColor(K.R,K.G,K.B,255);Body.UV[I]=FVector2D(0,0);}
            Body.Bake(W.Crowd[Who].Get(),W.Paint.Get(),0,false);
        }
    }
    M.Bake(W.Live.Get(),W.Paint.Get(),0,false);
    // Light falling in, and rings on the glass where it was tapped
    for(int I=0;I<7;++I)Beam(Air,260+I*82.,-640+I*205+34*FMath::Sin(T*.11+I*1.3),40+12*(I%3),110+20*FMath::Sin(T*.09+I),.085+.05*FMath::Sin(T*.35+I*2.1));
    W.Taps.RemoveAll([&](const auto& Tap){return T-Tap.Value>1.;});
    for(const auto& Tap:W.Taps)for(int R=0;R<2;++R)
    {
        const double U=T-Tap.Value-R*.12;if(U<=0||U>=.8)continue;const double Rad=8+120*FMath::Sqrt(U),Al=.55*(1-U/.8);int Old[2]={0,0};
        for(int I=0;I<=32;++I){const double A=I*PI/16;const V D(0,FMath::Cos(A),FMath::Sin(A));const int Now[2]={VeilVertex(Air,V(-3,Tap.Key.Y,Tap.Key.Z)+D*Rad,0xffffff,Al,2),VeilVertex(Air,V(-3,Tap.Key.Y,Tap.Key.Z)+D*(Rad+4),0xffffff,0,2)};if(I){Air.TriangleIndex(Old[0],Old[1],Now[1]);Air.TriangleIndex(Old[0],Now[1],Now[0]);}Old[0]=Now[0];Old[1]=Now[1];}
    }
    Air.Bake(W.Veil.Get(),W.Light.Get(),0,false);
}
bool TankTap(AIslandCaptain& P)
{
    auto* PC=P.GetWorld()->GetFirstPlayerController();FVector Ray,Dir;if(!TankOpen(P)||!PC||!PC->DeprojectScreenPositionToWorld(float(P.Cursor.X),float(P.Cursor.Y),Ray,Dir)||Dir.X<.1)return false;
    const V Glass=Ray+Dir*((TankSpot.X-Ray.X)/Dir.X)-TankSpot;TankView.Taps.Add({Glass,TankView.Clock});TankView.Tapped=true;return true;
}
void TankPage(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;const auto& M=G.S.Museum;const int Kinds=Tide::TankKinds(G),Extra=Tide::TicketExtra(Kinds);
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;UI.Mx=P.Cursor.X/UI.Sc;UI.My=P.Cursor.Y/UI.Sc;UI.Mask(6,0,0,UI.W,120,0x06131c,.62); // the glass is upright: the pointer needs no ground
    UI.Icon(Eye,56,52,46);UI.Txt(TEXT("海洋馆"),90,44,30,White,0,0,1,true);
    UI.Txt(Ratio(Kinds,Tide::RealFish),92,74,16.5,Mint);
    if(Extra)UI.Chip(228,28,146,FString::Printf(TEXT("门票 +%d"),Extra),Gold,0x4a3200,32);
    // The next step in one line
    const int Next=(Kinds/Tide::KindsPerStep+1)*Tide::KindsPerStep;if(Kinds<Tide::RealFish&&Next<=Tide::RealFish)UI.Txt(FString::Printf(TEXT("%d / %d  门票 +10"),Kinds,Next),Extra?232:92,Extra?76:98,16.5,White,0,0,.86);
    const struct {const TCHAR* Text;EPage Page;int Icon;} All[]={{TEXT("图鉴"),EPage::FishBook,Harbor::Fish},{TEXT("冰桶"),EPage::Catch,Crate}};
    for(int I=0;I<2;++I)UI.PageButton(UI.W-396+I*124,26,116,42,All[I].Text,All[I].Page,All[I].Icon,OnDark);UI.Button(UI.W-138,26,108,42,TEXT("返回"),TEXT("Back"),0,0,OnDark);
    if(!Kinds){UI.Round(UI.W*.5-110,UI.H*.5-32,220,64,24,Deep,.86);UI.Txt(TEXT("暂无展品"),UI.W*.5,UI.H*.5,23,White,1,0,1,true);return;}
    // Whoever is closest to the pointer introduces himself.
    int Best=-1;double Near=74;for(int I=0;I<Tide::RealFish&&I<M.Tank.Num();++I)if(M.Tank[I]>0)
    {
        const FVector Q=UI.Surface()->Project(TankSpot+TankView.At[I]);const double D=FMath::Sqrt(FMath::Square(Q.X/UI.Sc-UI.Mx)+FMath::Square(Q.Y/UI.Sc-UI.My));if(D<Near){Near=D;Best=I;}
    }
    if(Best>=0&&UI.My>110)
    {
        const FVector Q=UI.Surface()->Project(TankSpot+TankView.At[Best]);const FString Name=Tide::FishInfo(Best).Name,Size=Tide::FishSize(M.Tank[Best])+(M.Since.IsValidIndex(Best)&&M.Since[Best]>0?FString::Printf(TEXT("  第 %d 天入馆"),M.Since[Best]):FString());
        const double Wide=FMath::Max(UI.Len(Name,21,0,true),UI.Len(Size,15.5))+36,X=FMath::Clamp(Q.X/UI.Sc-Wide*.5,20.,UI.W-Wide-20),Y=FMath::Max(120.,Q.Y/UI.Sc-104);
        UI.Shade(X+3,Y+3,Wide-6,58,16,.3);UI.Round(X,Y,Wide,60,16,Fresh,.96);UI.Txt(Name,X+18,Y+21,21,Ink,0,0,1,true);UI.Txt(Size,X+18,Y+44,15.5,Muted);
    }
}
}
