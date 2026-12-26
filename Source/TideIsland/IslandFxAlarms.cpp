#include "IslandFx.h"
#include "CoastalScene.h"
#include "IslandAlarms.h"
#include "IslandBuildProps.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandInside.h"
#include "IslandLines.h"
#include "IslandRiders.h"
#include "IslandRoads.h"
#include "IslandServices.h"
#include "IslandTraffic.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

// What happens to a country, seen on the island: a house on fire and the engine in front of it, police where somebody stole, the ambulance and
// the truck with the fogger while dengue goes round, fireworks for a better service, a square full of people after a won election.
// It reads the simulation and never writes it.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Fx;
using Folk::EAct;
using Folk::EHold;
using Folk::FLook;
using Folk::FPose;

namespace
{
inline float Paint(C K){return float(K&0xffffff);}
constexpr double Dayful=1440.;
double Total(const FTISession& S){return S.Day*Dayful+S.Minute;}
constexpr int Troops=9;                          // our range of UIslandCrowd::Extra
enum : int {Hose0=0,Watch0=40,Beat0=200,Party0=300};
FMote Billow(C Tint,C Under,double Life,double Rise,double From,double To,double Power,double Wind)
{
    FMote M;M.Look=float(Fx::Puff+Fx::Loose);M.Tint=Paint(Tint);M.Tint2=Paint(Under);M.Life=float(Life);M.Speed=FVector3f(0,0,float(Rise));M.Drag=.30f;M.From=float(From);M.To=float(To);M.Power=float(Power);M.Wind=float(Wind);M.Spin=.30f;M.Sway=float(To*.12);M.Spread=float(From*.55);return M;
}
FMote Tongue(double Radius,double Life,double Rise,double Tall)
{
    FMote M;M.Look=float(Fx::Blaze+Fx::Icon);M.Tint=Paint(0xff8a1c);M.Tint2=Paint(0xe0360f);M.Life=float(Life);M.Speed=FVector3f(0,0,float(Rise));M.From=float(Radius);M.To=float(Radius*.66);M.Aspect=float(Tall);M.Power=1;M.Wind=.30f;M.Spin=.10f;return M;
}
}
struct FFxTrouble
{
    struct FPane {V At,Out;double Wide,High;};   // a window: its middle, which way it looks
    struct FBlaze
    {
        FIntPoint Cell=FIntPoint::ZeroValue;uint32 Shape=0;
        TArray<FPane> Panes;TArray<V> Roof;V Seat=V::ZeroVector;    // nearest to where it broke out first
        int Shown=0;                             // the scars the house was last drawn with
        double Began=-1.e3,Out=-1,OutAt=-1;      // on our clock, and OutAt in game minutes
        bool Burns=false,Saved=true,Called=false,Gone=false;int Tries=0;double Retry=0,Owed=0,Arrived=-1;
        FTransform Truck;bool Here=false;V Spot[2];V Aim=V::ZeroVector;double NextAim=0;
        struct FWatcher {V At;double Yaw;int Seed;};TArray<FWatcher> Watchers;
    };
    struct FBeat {FIntPoint Cell;int Id=0,Station=0;double Until=0,Arrived=-1;bool Got=false;};    // a car with blue light and who gets out of it
    TMap<int,FBlaze> Fires;
    TArray<FBeat> Beats;
    int LastCall=-1;double NextFog=0;
    int Square=0;double CheerFrom=-99,CheerTo=-99,NextCheer=0;
    TArray<V> Crowd;                             // where they stand
    int Route=-1;double Gate=-1,Passed=-1;V At=V::ZeroVector,Way=V::ZeroVector;double Water[2]={0,0};   // the country of a new airline and the gate of water its first aeroplane rolls through
};
static FFxTrouble::FBlaze* Known(TSharedPtr<FFxTrouble>& T,int Id){return T?T->Fires.Find(Id):nullptr;}
namespace
{
// Lost to a fire and hardly begun again. The simulation says so itself, so this also holds after loading.
bool Ruined(const FTIPlace& B)
{
    if(B.Hours<=0||B.Upgrade||B.Repair||IsRoad(B.Kind)||B.Status!=TEXT("重建中"))return false;
    return B.Hours>FMath::Max(4,Plans[B.Kind].Hours*2/3)*.55;
}
void Handle(FPose& Q,const FLook& L,const V& Left,const V& Right){Fleet::Hands(Q,L,Left,Right);Q.Left=Q.Right=EHold::None;}
}

// ---------------------------------------------------------------- the house itself

int UIslandFx::Scar(const FSim& G,const FTIPlace& B)const
{
    if(IsRoad(B.Kind))return Whole;if(Ruined(B))return Ashes;
    for(const auto& F:G.S.Alarms.Fires)if(F.Place==B.Id&&F.Island==G.S.Local)return F.Hours>=1?Ablaze:Alight;
    if(const auto* X=Trouble?Trouble->Fires.Find(B.Id):nullptr;X&&X->OutAt>=0&&X->Saved&&X->Cell==B.Cell&&Total(G.S)<X->OutAt+Dayful)return Clock()<X->Out+11.&&B.Hours>0?Soaking:Sooty;
    if(B.Repair&&B.Hours>0&&G.S.Storm.Phase==StormNone&&B.Status==TEXT("维修中"))return Sooty;       // a game that was loaded during the repairs
    return Whole;
}
// Finds the windows on finished geometry, then blackens the walls around those that burn. The fire keeps to one part of a large house.
void UIslandFx::Char(Batch& M,const FTIPlace& B,int Scar0)
{
    if(!Trouble)Trouble=MakeShared<FFxTrouble>();auto& X=Trouble->Fires.FindOrAdd(B.Id);const FTransform Root=LotRoot(Island,B);const V Mid=Root.GetLocation();const P Half=HalfOf(B.Kind)*Unit;
    const int N=M.Pos.Num();TArray<int> Boss;Boss.SetNumUninitialized(N);for(int I=0;I<N;++I)Boss[I]=I;auto Find=[&](int I){while(Boss[I]!=I)I=Boss[I]=Boss[Boss[I]];return I;};
    auto Clear0=[&](int I){return FMath::Abs(M.UV[I].X-double(ESurf::Glass))<.5&&FMath::Abs(M.Nrm[I].Z)<.55;};
    for(int T=0;T+2<M.Ind.Num();T+=3){const int A=M.Ind[T],D=M.Ind[T+1],E=M.Ind[T+2];if(Clear0(A)&&Clear0(D)&&Clear0(E)){const int R=Find(A);Boss[Find(D)]=R;Boss[Find(E)]=R;}}
    struct FGroup {FBox Box=FBox(ForceInit);V N=V::ZeroVector;};TMap<int,FGroup> Groups;for(int I=0;I<N;++I)if(Clear0(I)){auto& Q=Groups.FindOrAdd(Find(I));Q.Box+=M.Pos[I];Q.N+=M.Nrm[I];}
    const uint32 Shape=HashCombine(uint32(N),uint32(FMap::Id(B.Cell)*16+B.Turn));
    {
        X.Cell=B.Cell;X.Shape=Shape;X.Panes.Reset();
        for(const auto& Q:Groups)
        {
            const V Size=Q.Value.Box.GetSize(),Out=Q.Value.N.GetSafeNormal2D();const double Wide=FMath::Max(Size.X,Size.Y);if(Wide<24||Size.Z<24||Q.Value.Box.Min.Z<Mid.Z+4||Out.IsNearlyZero())continue;
            // One long band of glass burns in several places.
            const int Shares=FMath::Clamp(FMath::RoundToInt32(Wide/115.),1,6);const V Along(-Out.Y,Out.X,0);for(int I=0;I<Shares;++I)X.Panes.Add({Q.Value.Box.GetCenter()+Along*((I+.5)/Shares-.5)*Wide*.96,Out,Wide/Shares,Size.Z});
        }
        const uint32 Luck=uint32(B.Id)*2654435761u;const V Front0=Root.TransformVectorNoScale(V(-1,0,0));
        if(X.Panes.Num())
        {
            // It breaks out where it can be seen from the street.
            int Best=0;double Most=-1e9;for(int I=0;I<X.Panes.Num();++I){const auto& Q=X.Panes[I];const double Mark=V::DotProduct(Q.Out,Front0)*1.9+Clay::Noise(I,int(Luck%977),71)*1.5-FMath::Abs(Q.At.Z-Mid.Z-260.)*.0012;if(Mark>Most){Most=Mark;Best=I;}}
            const V From=X.Panes[Best].At;X.Panes.Sort([&](const auto& A,const auto& D){return V::DistSquared(A.At,From)<V::DistSquared(D.At,From);});X.Seat=From-X.Panes[0].Out*90.;
        }
        else X.Seat=Mid+Front0*Half.X*.3+V(0,0,90);
    }
    const int Burnt=FMath::Min(X.Panes.Num(),Scar0==Alight?4:FMath::Clamp(X.Panes.Num()*2/5,9,20));const double Much=Scar0==Alight?.42:Scar0==Ablaze?.74:.86,Reach0=Scar0==Alight?210.:430.;
    const bool Fire0=Scar0==Alight||Scar0==Ablaze;const FColor Embers(255,118,22),Black(17,15,14);
    for(int I=0;I<N;++I)
    {
        const V& Q=M.Pos[I];FColor& K=M.Col[I];const int Kind=int(M.UV[I].X+.5);double S=0;const bool Pane=Clear0(I);
        for(int J=0;J<Burnt;++J)
        {
            const auto& W=X.Panes[J];const V D=Q-W.At;const double Off=FMath::Abs(V::DotProduct(D,W.Out));if(Off>64.)continue;
            const double Up=D.Z+W.High*.5,Side0=FMath::Abs(D.X*-W.Out.Y+D.Y*W.Out.X);if(Up<-24||Up>W.High+230.)continue;
            if(Pane&&Off<16&&Side0<W.Wide*.62&&Up>-9&&Up<W.High+9){S=2;break;}
            const double Over=FMath::Max(0.,Up-W.High*.55);S=FMath::Max(S,(1.-FMath::SmoothStep(W.Wide*.42+Over*.10,W.Wide*.72+34.+Over*.30,Side0))*(1.-FMath::SmoothStep(40.,215.,Over))*FMath::SmoothStep(-24.,W.High*.55,Up));
        }
        if(S>1.5)
        {
            M.UV[I].Y=0;                                         // a pane carries its size there, see Kit::Glazing
            if(Fire0){K=FColor(Embers.R,Embers.G,Embers.B,K.A);M.UV[I].X=double(ESurf::Glow);}
            else {K=FColor(Black.R,Black.G,Black.B,K.A);M.UV[I].X=double(ESurf::Paint);}
            continue;
        }
        // The roof and what stands on it, around the seat of the fire.
        const double Far=V::Dist2D(Q,X.Seat);if(Q.Z>Mid.Z+60&&Far<Reach0)S=FMath::Max(S,(1.-Far/Reach0)*(.45+.9*Clay::Noise(int(Q.X/38),int(Q.Y/38),int(Q.Z/60)+5))*(M.Nrm[I].Z>.4?1.1:.45));
        if(S<=.01)continue;S=FMath::Min(1.,S)*Much;if(Kind==int(ESurf::Leaf))S*=.6;
        if(Kind==int(ESurf::Glass)&&M.UV[I].Y>0){M.UV[I].Y=0;const FColor Clear=RGB(Kit::Pane).ToFColor(false);K=FColor(Clear.R,Clear.G,Clear.B,K.A);}   // sooty glass shows no room
        const double Keep0=1.-S;K.R=uint8(K.R*Keep0+30*S);K.G=uint8(K.G*Keep0+27*S);K.B=uint8(K.B*Keep0+25*S);if(S>.5&&(Kind==int(ESurf::Glow)||Kind==int(ESurf::Solar)))M.UV[I].X=double(ESurf::Paint);
    }
    X.Shown=Scar0;
}
// What is left the morning after: ash, black posts, bits of wall that did not burn, tape around it.
void UIslandFx::Ruin(Batch& M,const FTIPlace& B)const
{
    using namespace Kit;M.Set(LotRoot(Island,B).GetLocation(),B.Turn*90.);FSite S(M,B,Island,B.Kind);const double HX=S.HX,HY=S.HY;const int Seed0=B.Id*31+7;auto R=[&](int I){return Clay::Noise(I,Seed0%977,83);};
    constexpr C Coal=0x25211f,Ash=0x6b6661,Burnt0=0x3a322d,Wall0=0x8f8a84;const int From=M.Pos.Num();
    Pad(S,-HX+12,HX-12,-HY+12,HY-12,0x4a433d,ESurf::Soil,18);Pad(S,-HX+58,HX-66,-HY+54,HY-58,0x332e2b,ESurf::Soil,26);
    // The footing, with stumps of wall.
    const double X0=-HX+92,X1=HX-58,Y0=-HY+66,Y1=HY-66;const V Four[4]={V(X0,Y0,0),V(X1,Y0,0),V(X1,Y1,0),V(X0,Y1,0)};
    {
        const FSkin Stone0(M,ESurf::Concrete);int I=0;
        for(int Side0=0;Side0<4;++Side0)
        {
            const V A=Four[Side0],D=Four[(Side0+1)%4]-A;const double Long=D.Size();const V W=D/Long;const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(W.Y,W.X));const int Pieces=FMath::Max(3,int(Long/62.));
            for(int J=0;J<Pieces;++J,++I)
            {
                const double Near=FMath::Abs((J+.5)/Pieces-.5)*2.,High=R(I)<.24&&Near<.8?0.:(12+R(I+40)*44)*(.55+.75*Near*Near)+(Near>.8?34.:0.);const V Q=A+W*(Long*(J+.5)/Pieces);if(High<8)continue;
                Soft(M,S.Floor(Q.X,Q.Y,High*.5),V(Long/Pieces+1,15,High),Mix(Wall0,Coal,.18+R(I+80)*.55),FRotator(0,Yaw,0),2.2);
            }
        }
    }
    // Posts and beams, black and split, some still standing.
    {
        const FSkin Wood0(M,ESurf::Wood);const int Posts=FMath::RoundToInt32(HX*HY/6200.);
        for(int I=0;I<Posts;++I){const double X=FMath::Lerp(X0+16,X1-16,R(I+120)),Y=FMath::Lerp(Y0+16,Y1-16,R(I+160)),High=40+R(I+200)*92;const V Foot=S.Floor(X,Y,0);Rod(M,Foot,Foot+V((R(I+240)-.5)*22,(R(I+280)-.5)*22,High),6.2,Mix(Coal,Burnt0,R(I+300)),5,3.);}
        for(int I=0;I<Posts*2;++I){const double X=FMath::Lerp(X0+30,X1-30,R(I+320)),Y=FMath::Lerp(Y0+30,Y1-30,R(I+360)),Long=80+R(I+400)*110,A=R(I+440)*PI;const V Q=S.Floor(X,Y,8+R(I+470)*14),D(FMath::Cos(A)*Long*.5,FMath::Sin(A)*Long*.5,(R(I+500)-.35)*36);Rod(M,Q-D*.8,Q+D,6.6,Mix(Coal,Burnt0,R(I+540)),5,4.);}
    }
    // Heaps of ash and rubble, a bent sheet or two.
    {const FSkin Earth(M,ESurf::Soil);const int Old=M.TileSeed;M.TileSeed=Seed0;const int Heaps=FMath::RoundToInt32(HX*HY/12500.)+1;for(int I=0;I<Heaps;++I)M.Oval(S.Floor(FMath::Lerp(X0+60,X1-60,R(I+600)),FMath::Lerp(Y0+60,Y1-60,R(I+640)),2),V(44+R(I+660)*40,38+R(I+680)*30,12+R(I+700)*16),Mix(Ash,Coal,R(I+720)*.7),9,5,.22);M.TileSeed=Old;}
    {const FSkin Stone0(M,ESurf::Concrete);for(int I=0;I<16;++I)Soft(M,S.Floor(FMath::Lerp(X0,X1,R(I+800)),FMath::Lerp(Y0,Y1,R(I+840)),4),V(12+R(I+860)*18,10+R(I+880)*14,8+R(I+900)*9),Mix(Wall0,Coal,.2+R(I+920)*.6),FRotator(R(I+940)*24-12,R(I+960)*180,0),1.8);}
    // Barrier tape between cones at the front and the sides.
    {
        const FSkin Shell(M,ESurf::Plastic);TArray<V,TInlineAllocator<12>> Way;for(const P& Q:{P(HX-22,-HY+20),P(0,-HY+20),P(-HX+22,-HY+20),P(-HX+20,0),P(-HX+22,HY-20),P(0,HY-20),P(HX-22,HY-20)})Way.Add(S.Floor(Q.X,Q.Y,0));
        for(const V& Q:Way){Soft(M,Q+V(0,0,2),{24,24,4},Coral,FRotator::ZeroRotator,1.4);Lathe(M,Q,{{9,2,Coral},{6.6,14,Coral},{6.6,14,White},{4.6,26,White},{4.6,26,Coral},{2.4,40,Coral},{0,41,Coral}},9);}
        for(int I=0;I+1<Way.Num();++I){const double Long=V::Dist(Way[I],Way[I+1]);const int Pieces=FMath::Max(4,int(Long/30));for(int J=0;J<Pieces;++J){auto At=[&](double T){return FMath::Lerp(Way[I],Way[I+1],T)+V(0,0,39-FMath::Sin(T*PI)*9);};const V P0=At(double(J)/Pieces),P1=At((J+1.)/Pieces);Flap(M,P0,P1,P1-V(0,0,7),P0-V(0,0,7),J%2?C(White):C(Coral),.05,.05);}}
    }
    for(int I=From;I<M.Pos.Num();++I){V Q=S.Root.InverseTransformPosition(M.Pos[I]);Q.X=FMath::Clamp(Q.X,1.-HX,HX-1.);Q.Y=FMath::Clamp(Q.Y,1.-HY,HY-1.);M.Pos[I]=S.Root.TransformPosition(Q);}
    M.Occlude(.7,LotRoot(Island,B).GetLocation().Z-2.);
}

// ---------------------------------------------------------------- steady flames and smoke, asked for twice a second

void UIslandFx::Blazes(AIslandCaptain& Captain)
{
    if(!(GTideFx&1))return;const auto& G=Captain.Game;const auto& L=G.Here();const double Now=Clock();Basin=2;
    const double Rough0=1.+Fury*.5;(void)Rough0;
    for(const auto& B:L.Places)if(Ruined(B))
    {
        // Smoke for some hours, thinner towards the end.
        const int Full=FMath::Max(4,Plans[B.Kind].Hours*2/3);const bool Late=B.Hours<Full*.8;if(Steady(HashCombine(uint32(B.Id)*7919u+401u,uint32(FMap::Id(B.Cell)*2+Late))))continue;
        const P Half=HalfOf(B.Kind)*Unit;const FTransform Root=LotRoot(Island,B);const int Spots=Late?2:FMath::Clamp(int(Half.X*Half.Y/21000.),3,7);
        for(int I=0;I<Spots;++I)
        {
            const V At=Root.TransformPosition(V((Clay::Noise(I,B.Id,61)-.45)*Half.X*1.1,(Clay::Noise(I,B.Id,62)-.5)*Half.Y*1.2,14));
            for(int J=0;J<6;++J)Keep(Billow(Late?0x9a9ea3:0x6d7075,Late?0:0x8a3a18,4.6,Late?58:84,Late?20:30,Late?90:150,Late?.34:.60,1.),At,J/6.);
            if(!Late)for(int J=0;J<2;++J){FMote M;M.Look=float(Fx::Glow+Fx::Loose);M.Life=float(2.3+J*.7);M.Tint=Paint(0xff6a20);M.From=20;M.To=30;M.Spread=float(26+J*16);M.Power=.55f;Keep(M,At-V(0,0,4),J*.5);}
        }
    }
    if(Trouble)for(auto& Pair:Trouble->Fires)
    {
        auto& X=Pair.Value;const auto* B=L.ById(Pair.Key);if(!B)continue;const uint32 Key=HashCombine(uint32(Pair.Key)*7919u,X.Shape+(X.Roof.Num()?1u:0u));
        if(X.Burns&&X.Shown)
        {
            const bool All=X.Shown>=Ablaze;if(Steady(Key+(All?2u:1u)))continue;
            const int Many=FMath::Min(X.Panes.Num(),All?FMath::Clamp(X.Panes.Num()*2/5,9,20):4);
            for(int I=0;I<Many;++I)
            {
                // Out of the window and up the wall.
                const auto& W=X.Panes[I];const double Size=FMath::Clamp(FMath::Min(W.Wide*.52,W.High*.62),21.,62.)*(All?1.12:.92);const V Sill=W.At+W.Out*(Size*.34+9.)-V(0,0,W.High*.34);
                for(int J=0;J<3;++J){auto M=Tongue(Size*(.80+.16*J),.72+.11*J+.05*(I%3),62+J*16,1.5);M.Speed+=FVector3f(W.Out*16.);M.Spread=float(W.Wide*.14);Keep(M,Sill+V(0,0,Size*.85),FMath::Frac(J/3.+I*.21));}
                if(I%2==0)for(int J=0;J<3;++J)Keep(Billow(0x46444a,0xd8561c,2.6,150,Size*.6,Size*3.,.56,.9),W.At+W.Out*26.+V(0,0,W.High*.6),J/3.);
            }
            for(int I=0;I<FMath::Min(X.Roof.Num(),All?15:4);++I)
            {
                const double Size=(All?58.:40.)*(.75+.6*Clay::Noise(I,Pair.Key,64));
                for(int J=0;J<3;++J){auto M=Tongue(Size*(1.06-J*.14),.80+.12*J+.04*(I%4),95+J*26,1.62);M.Spread=float(Size*.45);Keep(M,X.Roof[I]+V(0,0,Size*1.05),FMath::Frac(J/3.+I*.37));}
            }
            // The column leans with the wind and glows from below after dark.
            const V Top0=X.Roof.Num()?X.Roof[0]:X.Seat+V(0,0,140);const int Puffs=All?26:12;
            for(int J=0;J<Puffs;++J){auto M=Billow(J%4==0?0x6e6d73:J%2?0x46454b:0x56555b,0x3c1c12,All?6.4:4.4,All?200:150,All?54:34,All?300:160,All?.80:.68,1.25);M.Spread=All?90.f:40.f;Keep(M,Top0+V(0,0,34),double(J)/Puffs);}
            for(int J=0;J<(All?9:5);++J){auto M=Billow(0x4c4240,0xff6a1e,All?1.9:1.6,170,All?46:30,All?150:92,.66,.9);M.Spread=All?90.f:36.f;Keep(M,Top0+V(0,0,20),J/(All?9.:5.));}
            for(int J=0;J<(All?22:8);++J){FMote M;M.Look=float(Fx::Dab+Fx::Loose);M.Tint=Paint(0xffc257);M.Tint2=Paint(0xff4a16);M.Life=float(1.5+J%5*.23);M.Speed=FVector3f(0,0,float(230+J%4*45));M.Drag=.45f;M.From=float(4.6+J%3*.8);M.To=1.8f;M.Spread=All?130.f:55.f;M.Sway=float(38+J%3*16);M.Power=1.9f;M.Wind=1.1f;Keep(M,Top0+V(0,0,10),J*.137-FMath::FloorToDouble(J*.137));}
            continue;
        }
        if(X.OutAt<0||!X.Saved)continue;const double Since=Total(G.S)-X.OutAt;if(Since>200||Since<0)continue;
        // Wet and black: steam from the windows, water that runs from the sills.
        const bool Early=Since<75;if(Steady(Key+(Early?3u:4u)))continue;
        for(int I=0;I<FMath::Min(X.Panes.Num(),Early?7:3);++I)
        {
            const auto& W=X.Panes[I];for(int J=0;J<4;++J)Keep(Billow(Early?0xe4e8ea:0xb9bdc1,0,Early?2.8:3.6,Early?74:52,Early?18:13,Early?78:60,Early?.42:.30,.95),W.At+W.Out*14.+V(0,0,W.High*.3),J/4.+I*.13-FMath::FloorToDouble(J/4.+I*.13));
            if(!Early)continue;const V Edge=W.At+W.Out*10.-V(0,0,W.High*.5);const double Floor=Top(P(Edge+W.Out*30.)),Fall=FMath::Sqrt(FMath::Max(1.,Edge.Z-Floor-8.)/490.);
            for(int J=0;J<4;++J){const V Q=Edge+V(-W.Out.Y,W.Out.X,0)*(J-1.5)*W.Wide*.27;const double Every=FMath::Max(.75+J*.11,Fall/.36);FMote M;M.Look=float(Fx::Drop+Fx::Drip);M.Life=float(Every);M.Tint=Paint(0xb9e6f7);M.From=M.To=8.4f;M.Floor=float(Floor+5);M.Power=1;Keep(M,Q,J*.23);}
        }
        if(Early&&X.Roof.Num())for(int J=0;J<7;++J)Keep(Billow(0xe3e7ea,0,3.4,96,30,128,.34,1.),X.Roof[0]+V(0,0,10),J/7.);
    }
    Basin=1;
}

// ---------------------------------------------------------------- every frame

void UIslandFx::Jet(const FVector& From,const FVector& To,double Strength,double Dt,double& Owed,const FVector& Hit)
{
    // Water on its way from a nozzle to a window, drop after drop, so that the arc bends and tears when the hose moves.
    const double Big=FMath::Pow(Closeness,.5),Far=V::Dist2D(From,To),T=FMath::Clamp(.42+Far/1500.,.5,1.3);Owed+=Dt*Strength*(Calm?40.:78.);
    for(;Owed>=1.;Owed-=1.)
    {
        const V Aim=To+Dice.GetUnitVector()*(14.+Far*.022);const double Late=Dice.FRand()*Dt,Flight=T*(.985+Dice.FRand()*.03);const V Speed=(Aim-From)/Flight+V(0,0,490*Flight);
        FMote M;M.Look=float(Fx::Drop+Fx::Along);M.Life=float(Flight);M.Tint=Paint(Dice.FRand()<.4?0xffffff:0xbfe9fb);M.Speed=FVector3f(Speed);M.Weight=980;M.From=float((8.5+Dice.FRand()*3.)*Big);M.To=float((15+Dice.FRand()*9.)*Big);M.Aspect=1.9f;M.Power=.95f;Throw(M,From,Late);
        if(Dice.FRand()<.22){FMote S;S.Look=float(Fx::Splash+Fx::Icon);S.Life=.30f;S.Tint=Paint(0xe6f8ff);S.From=S.To=float((22+Dice.FRand()*16)*Big);Throw(S,Aim+Hit*8.,Late+Flight);}
        if(Dice.FRand()<.20){FMote S;S.Look=float(Fx::Steam+Fx::Loose);S.Life=float(1.2+Dice.FRand()*.7);S.Tint=Paint(0xf4f8fa);S.Speed=FVector3f(Hit*60.+V(0,0,95));S.Drag=.9f;S.From=float(24*Big);S.To=float((92+Dice.FRand()*50)*Big);S.Power=.50f;S.Wind=.8f;Throw(S,Aim+Hit*12.,Late+Flight);}
    }
}
void UIslandFx::Alarm(AIslandCaptain& Captain,double Dt)
{
    if(!Trouble)Trouble=MakeShared<FFxTrouble>();auto& T=*Trouble;auto& G=Captain.Game;const auto& S=G.S;const auto& L=G.Here();auto* Stage=Scene();auto* Cars=Stage->Traffic.Get();const double Now=Clock(),Big=FMath::Pow(Closeness,.5);
    if(!Captain.IsPlaying)return;
    for(const auto& F:S.Alarms.Fires)if(F.Island==Island&&!T.Fires.Contains(F.Place)&&L.ById(F.Place)){auto& X=T.Fires.Add(F.Place);X.Cell=L.ById(F.Place)->Cell;}
    for(auto It=T.Fires.CreateIterator();It;++It)
    {
        const int Id=It.Key();auto& X=It.Value();const int Index=L.Places.IndexOfByPredicate([&](const FTIPlace& Q){return Q.Id==Id;});if(Index<0){It.RemoveCurrent();continue;}
        const auto& B=L.Places[Index];const FTIFire* F=S.Alarms.Fires.FindByPredicate([&](const auto& Q){return Q.Place==Id;});const V Mid=Middle(B);const P Half=(B.Turn&1?P(HalfOf(B.Kind).Y,HalfOf(B.Kind).X):HalfOf(B.Kind))*Unit;
        if(F&&!X.Burns)
        {
            const bool JustNow=F->Hours==0;X.Burns=true;X.Began=JustNow?Now:Now-60;X.Out=X.OutAt=-1;X.Saved=true;X.Called=X.Gone=X.Here=false;X.Tries=0;X.Retry=Now+.6;X.Arrived=-1;X.Roof.Reset();X.Watchers.Reset();
            if(JustNow&&Seen(Mid)){const V At=X.Panes.Num()?X.Panes[0].At+X.Panes[0].Out*20.:Mid+V(0,0,130);Light(At,0xff8a30,.8,1.8f,1000,560);for(int I=0;I<9;++I){FMote M=Billow(0x4a4648,0xff7a28,1.5,170,26*Big,120*Big,.8,.6);M.Speed+=FVector3f(Dice.GetUnitVector()*90.);Throw(M,At,Dice.FRand()*.15);}}
        }
        if(!F&&X.Burns)
        {
            X.Burns=false;X.Out=Now;X.OutAt=Total(S);X.Saved=!Ruined(B);if(Cars)Cars->Dismiss(X.Cell,X.Saved?7:2);
            if(!X.Saved&&Seen(Mid))
            {
                // It falls in on itself.
                Dust(Mid,FMath::Max(Half.X,Half.Y)*.9,26,120,0x57504b,0,260);Dust(Mid,FMath::Max(Half.X,Half.Y)*.5,12,150,0x3e3936,.1,170);KickAt=Now;
                for(int I=0;I<46;++I){const V D=Dice.GetUnitVector();FMote M;M.Look=float(Fx::Dab+Fx::Loose);M.Life=float(1.2+Dice.FRand()*1.1);M.Tint=Paint(0xffc257);M.Tint2=Paint(0xff4a16);M.Speed=FVector3f(V(D.X*220,D.Y*220,240+Dice.FRand()*330));M.Drag=.7f;M.Weight=160;M.From=float(7*Big);M.To=float(2*Big);M.Power=1.9f;M.Wind=.8f;Throw(M,Mid+V(D.X*Half.X*.6,D.Y*Half.Y*.6,70),Dice.FRand()*.2);}
                Light(Mid+V(0,0,140),0xff8a30,.9,2.f,1400,800);
            }
        }
        if(const int Want=Scar(G,B);Want!=X.Shown&&Want!=Ashes&&(Want||X.Shown)){X.Shown=Want;Stage->RefreshHouse(G,Index,Want&&!X.Shape);if(Want==Alight||Want==Ablaze)X.Roof.Reset();}
        if(!X.Burns&&X.OutAt>=0&&(Total(S)>X.OutAt+Dayful||!X.Saved)&&X.Shown==0){if(Now>X.Out+30)It.RemoveCurrent();continue;}
        if(X.Burns&&X.Shown&&X.Roof.IsEmpty())if(const auto* Roof=Tops.Find(Id);Roof&&Roof->Z.Num())
        {
            // Flames stand on the roof itself, first above the room where it began.
            for(int I=0;I<60&&X.Roof.Num()<15;++I)
            {
                const double A=I*2.39996+Id,R=22.*FMath::Sqrt(double(I));const P At=P(X.Seat)+P(FMath::Cos(A),FMath::Sin(A))*R*1.15;const double Z=Top(At);if(Z<Mid.Z+90.)continue;
                bool Room0=true;for(const V& Q:X.Roof)Room0=Room0&&P::DistSquared(P(Q),At)>FMath::Square(52.);if(Room0)X.Roof.Add(V(At.X,At.Y,Z));
            }
        }
        if(!X.Burns&&Now>X.Out+9)continue;
        // ---- help
        if(X.Burns&&!X.Called&&Now>=X.Retry&&Cars)
        {
            X.Retry=Now+1.2;if(const auto* From=EngineFor(G,Island,B.Cell)){if(Cars->Respond(G,FireHouse,B.Cell,900))X.Called=true;else if(++X.Tries>3){X.Called=X.Gone=true;}}   // Gone: no street leads there, they come on foot
        }
        X.Here=X.Called&&(X.Gone?true:Cars&&Cars->Responder(X.Cell,X.Truck));
        if(X.Here&&X.Arrived<0)
        {
            X.Arrived=Now;const V Door=Front(B,HalfOf(B.Kind).X*Unit-20);if(X.Gone)X.Truck=FTransform(FRotator(0,B.Turn*90.+180.,0),Front(B,HalfOf(B.Kind).X*Unit+230.));
            const V C0=X.Truck.GetLocation(),Way=(Mid-C0).GetSafeNormal2D(),Aside(-Way.Y,Way.X,0);const double Edge=FMath::Min(Half.X/FMath::Max(.05,FMath::Abs(Way.X)),Half.Y/FMath::Max(.05,FMath::Abs(Way.Y))),Far=V::Dist2D(Mid,C0);(void)Door;
            for(int I=0;I<2;++I){const double Off=FMath::Max(130.,Far-Edge-(I?64.:88.));V Q=C0+Way*Off+Aside*(I?-105.:120.);Q.Z=Top(P(Q));X.Spot[I]=Q;}
        }
        if(X.Here&&X.Burns)
        {
            if(Now>=X.NextAim)
            {
                X.NextAim=Now+2.2+Dice.FRand()*1.6;const V Eye0=X.Truck.GetLocation();double Best=1e18;X.Aim=X.Seat+V(0,0,60);
                for(int I=0;I<FMath::Min(X.Panes.Num(),14);++I){const auto& W=X.Panes[I];if(V::DotProduct(W.Out,(Eye0-W.At).GetSafeNormal2D())<.15)continue;const double D=V::DistSquared(W.At,Eye0)*(.6+Dice.FRand()*.8);if(D<Best){Best=D;X.Aim=W.At;}}
                if((Best>1e17||Dice.FRand()<.4)&&X.Roof.Num())X.Aim=X.Roof[Dice.RandRange(0,FMath::Min(5,X.Roof.Num()-1))]+V(0,0,20);
            }
            const V Back=(X.Truck.GetLocation()-X.Aim).GetSafeNormal2D();
            if(!X.Gone&&Now>X.Arrived+.7){double& Due=X.Owed;Jet(X.Truck.TransformPosition(V(-28,0,128)),X.Aim,1.,Dt,Due,Back);}
        }
        if(X.Burns&&X.Watchers.IsEmpty()&&Now>X.Began+4)
        {
            // Neighbours come out and stare.
            for(int I=0;I<40&&X.Watchers.Num()<7;++I)
            {
                const double A=FMath::DegreesToRadians(B.Turn*90.+180.+(Clay::Noise(I,Id,41)-.5)*230.),R=FMath::Max(Half.X,Half.Y)+170.+Clay::Noise(I,Id,42)*330.;const V Q=Mid+V(FMath::Cos(A),FMath::Sin(A),0)*R;const FIntPoint At=Cell(P(Q)/Unit);if(!FMap::Inside(At)||Coast(Island,P(Q)/Unit)<.5)continue;
                const int Lot0=LotAt.Num()?LotAt[FMap::Id(At)]:0;V Foot=Q;if(Lot0<0&&Stage->Streets){const P On=Stage->Streets->OnFoot(P(Q)/Unit,P(Mid-Q).GetSafeNormal(),I);Foot=V(On.X*Unit,On.Y*Unit,0);}else if(Lot0>0)continue;
                bool Free=X.Arrived<0||V::DistSquared2D(Foot,X.Truck.GetLocation())>FMath::Square(260.);for(const auto& W:X.Watchers)Free=Free&&V::DistSquared2D(W.At,Foot)>FMath::Square(62.);if(!Free)continue;
                Foot.Z=Top(P(Foot));const V Look=Mid-Foot;X.Watchers.Add({Foot,FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X))+(Clay::Noise(I,Id,43)-.5)*24.,Id*17+I});
            }
            if(X.Watchers.IsEmpty())X.Watchers.Add({V::ZeroVector,0,-1});
        }
        // The fire lights up the street.
        if(X.Burns&&X.Shown)
        {
            const double Grown=FMath::Clamp((Now-X.Began)/6.,.15,1.)*(X.Shown>=Ablaze?1.:.62),Beat=.80+.20*FMath::Sin(Now*11.3+Id)*FMath::Sin(Now*7.1+Id*1.7);
            const V Out=X.Panes.Num()?X.Panes[0].At+X.Panes[0].Out*120.:X.Seat;Shining.Add(1850000+Id%4000*2,{Out,0xff7a24,float(1.9*Grown*Beat),1250,760,0,0});if(X.Roof.Num())Shining.Add(1850001+Id%4000*2,{X.Roof[0]+V(0,0,130),0xff8a30,float(1.6*Grown*Beat),1300,0,0,0});
        }
    }
    // ---- blue lights for other reasons
    for(int I=T.Beats.Num()-1;I>=0;--I)
    {
        auto& Q=T.Beats[I];FTransform Body;const bool Here=Cars&&Cars->Responder(Q.Cell,Body);if(Here&&Q.Arrived<0)Q.Arrived=Now;
        if(Q.Arrived>=0?!Here:Now>Q.Until)T.Beats.RemoveAt(I);
    }
    if(S.Alarms.Fever>0&&Cars)
    {
        // Every few hours somebody is worse, and the ambulance fetches them.
        const int H=S.Minute/60,Call=S.Day*24+H;if(T.LastCall==-2||(Call!=T.LastCall&&(H==7||H==10||H==13||H==16||H==19)&&S.Minute%60>=8))
        {
            T.LastCall=Call;TArray<const FTIPerson*> Ill;for(const auto& R:L.People)if(R.Sick>0&&R.Home&&L.ById(R.Home))Ill.Add(&R);if(Ill.IsEmpty())for(const auto& R:L.People)if(R.Home&&L.ById(R.Home))Ill.Add(&R);
            for(int Try=0;Try<4&&Ill.Num();++Try){const auto* B=L.ById(Ill[Dice.RandRange(0,Ill.Num()-1)]->Home);if(Fetch(Captain,*B))break;}
        }
        if(S.Alarms.Sprayed&&Now>=T.NextFog)
        {
            T.NextFog=Now+(Calm?.30:.14);
            Cars->Each(Fleet::EModel::FogTruck,[&](const FTransform& Body,double Speed)
            {
                const V At=Body.TransformPosition(V(118,14,100)),Way=Body.TransformVectorNoScale(V(1,0,.42)).GetSafeNormal();if(Speed<40||!Seen(At,1.3))return;     // it does not spray where it waits
                for(int I=0;I<2;++I){FMote M;M.Look=float(Fx::Puff+Fx::Loose);M.Life=float(5.2+Dice.FRand()*2.6);M.Tint=Paint(I?0xf2f5f4:0xe2e9e8);M.Speed=FVector3f(Way*(170.+Dice.FRand()*80.)+V(Dice.FRandRange(-30.f,30.f),Dice.FRandRange(-30.f,30.f),10));M.Drag=1.5f;M.Weight=5;M.From=float(20);M.To=float(120+Dice.FRand()*80);M.Power=.27f;M.Wind=.35f;M.Spin=float(Dice.FRandRange(-.3f,.3f));Throw(M,At,I*.05);}
            });
        }
    }
    Baptism(Captain,Dt);
    // ---- an evening the president will not forget
    if(Now<T.CheerTo&&Now>=T.NextCheer)
    {
        T.NextCheer=Now+1.5+Dice.FRand()*1.1;if(const auto* B=L.ById(T.Square))
        {
            const FTransform Root=LotRoot(Island,*B);const P Half=HalfOf(B->Kind)*Unit;const double High=FMath::Clamp(Tall(*B),120.,900.);const bool Early=Now<T.CheerFrom+9;
            for(double E:{-1.,1.})Confetti(Root.TransformPosition(V(-Half.X*.55,E*Half.Y*.78,24)),Early?46:22,Festive(Dice.RandRange(0,5)),920,.42,E>0?.12:0.);
            if(Early)Confetti(Root.TransformPosition(V(-Half.X*.1,0,High)),40,Festive(Dice.RandRange(0,5)),520,1.1);
            for(int I=0;I<2;++I){FMote M;M.Look=float(Hover);M.Life=float(6.5+Dice.FRand()*2.);M.Tint=Paint(Festive(Dice.RandRange(0,5)));M.Speed=FVector3f(Dice.FRandRange(-20.f,20.f),Dice.FRandRange(-20.f,20.f),float(150+Dice.FRand()*60));M.From=M.To=float(1.05*Big);M.Sway=9;M.Wind=.3f;Throw(EBit::Balloon,M,Root.TransformPosition(V(-Half.X*.7+Dice.FRandRange(-60.f,60.f),Dice.FRandRange(-1.f,1.f)*Half.Y*.8,40)));}
        }
    }
}
// The first call of an outbreak does not wait for the hour.
void UIslandFx::Alert(){if(!Trouble)Trouble=MakeShared<FFxTrouble>();Trouble->LastCall=-2;}
// The ambulance to one door.
bool UIslandFx::Fetch(AIslandCaptain& Captain,const FTIPlace& B)
{
    auto* Cars=Scene()->Traffic.Get();if(!Cars||!Trouble||Cars->Responding(B.Cell))return false;
    for(int Station0:{int(Hospital),int(Clinic)})if(Cars->Respond(Captain.Game,Station0,B.Cell,16)){FFxTrouble::FBeat Q;Q.Cell=B.Cell;Q.Id=B.Id;Q.Station=Clinic;Q.Until=Clock()+60;Trouble->Beats.Add(Q);return true;}
    return false;
}
void UIslandFx::Patrol(AIslandCaptain& Captain,const FTIPlace& B,bool Got)
{
    auto* Cars=Scene()->Traffic.Get();if(!Trouble)Trouble=MakeShared<FFxTrouble>();if(!Cars||Trouble->Beats.Num()>3||Cars->Responding(B.Cell))return;
    if(Cars->Respond(Captain.Game,Police,B.Cell,60)){FFxTrouble::FBeat Q;Q.Cell=B.Cell;Q.Id=B.Id;Q.Station=Police;Q.Got=Got;Q.Until=Clock()+90;Trouble->Beats.Add(Q);}
}
// ---------------------------------------------------------------- good news

void UIslandFx::Salute(AIslandCaptain& Captain,int Service,int Level)
{
    static constexpr int Homes0[][4]={{Diesel,Solar,Wind,-1},{Desal,Well,-1,-1},{Sewage,Recycle,-1,-1},{GasStation,Stop,-1,-1},{CableStation,Mast,-1,-1},{HighRise,Apt,Social,Home},{Hospital,Clinic,-1,-1},{College,School,-1,-1},{Police,FireHouse,-1,-1},{Airport,CargoPort,CruisePier,Station}};
    static constexpr C Tints0[]={0xffd34a,0x4ac6ff,0x7de07a,0xffa04a,0xb48aff,0xffb68a,0xff6f8a,0xffc53d,0x5a9bff,0x4fe0d0};static_assert(UE_ARRAY_COUNT(Homes0)==CountServices&&UE_ARRAY_COUNT(Tints0)==CountServices);
    if(Service<0||Service>=CountServices)return;const auto& L=Captain.Game.Here();const FTIPlace* Best=nullptr;double Near=1e18;
    for(int J=0;J<4;++J)if(const int K=Homes0[Service][J];K>=0)for(const auto& B:L.Places)if(B.Kind==K&&B.Ready())if(const double D=V::DistSquared2D(Middle(B),Focus)*(1.+J*.4);D<Near){Near=D;Best=&B;}     // the one the player is closest to, rather a large one
    if(!Best)for(const auto& B:L.Places)if(B.Kind==Capitol||B.Kind==Hall)Best=&B;if(!Best)return;
    const double High=FMath::Clamp(Tall(*Best),60.,900.);const V Mid=Middle(*Best,High);const C K=Tints0[Service];static constexpr int Kinds0[]={Peony,Halo,Palms,Posy,Crown};
    for(int I=0;I<5;++I){const double A=I*2.4+.5,R=I==4?0.:190.;Firework(Mid+V(FMath::Cos(A)*R,FMath::Sin(A)*R,0),300.+I*46.,I==4?0xffd36a:I%2?Mix(K,0xffffff,.35):K,Kinds0[I],I*.34+(I==4?.45:0.),I==4?1.05:.74);}
    Icons(Fx::Star,Mid+V(0,0,150),FMath::Clamp(Level,1,5),0xffc93c,0xe08a12,62,3.0,40,122,.5);Shock(Middle(*Best),FMath::Max(HalfOf(Best->Kind).X,HalfOf(Best->Kind).Y)*Unit*1.5,K,.7);
}
void UIslandFx::Cheers(AIslandCaptain& Captain)
{
    if(!Trouble)Trouble=MakeShared<FFxTrouble>();const auto& L=Captain.Game.Here();const FTIPlace* Seat=nullptr;for(const auto& B:L.Places)if(B.Ready()&&(B.Kind==Capitol||(B.Kind==Hall&&!Seat)))Seat=&B;if(!Seat)return;
    Trouble->Square=Seat->Id;Trouble->CheerFrom=Clock();Trouble->CheerTo=Clock()+48;Trouble->NextCheer=0;Trouble->Crowd.Reset();
    const V Mid=Middle(*Seat,FMath::Clamp(Tall(*Seat),60.,900.));for(int I=0;I<4;++I){const double A=I*1.7+.4;Firework(Mid+V(FMath::Cos(A)*320,FMath::Sin(A)*320,-60),380+I*50,Festive(I*2),I%2?Peony:Halo,.5+I*.55,.85);}
}

// Two fire engines stand beside the runway and throw a gate of water over the first aeroplane of a new route.
void UIslandFx::Welcome(AIslandCaptain& Captain,int Country){if(!Trouble)Trouble=MakeShared<FFxTrouble>();Trouble->Route=Country;(void)Captain;}
void UIslandFx::Baptism(AIslandCaptain& Captain,double Dt)
{
    auto& T=*Trouble;auto* Stage=Scene();const double Now=Clock();const auto& L=Captain.Game.Here();
    if(T.Route>=0&&T.Gate<0&&Stage->Lines)
    {
        const FTIPlace* Field=nullptr;for(const auto& B:L.Places)if(B.Kind==Airport&&B.Ready())Field=&B;if(!Field)return;
        const FTransform Root=LotRoot(Island,*Field);const double Floor=Root.GetLocation().Z;
        static const FName Dresses[]={TEXT("PlaneADress"),TEXT("PlaneBDress"),TEXT("PlaneCDress"),TEXT("PlaneDDress"),TEXT("PlaneEDress"),TEXT("PlaneFDress")};
        for(const FName& Name:Dresses)
        {
            const auto* X=Stage->Lines->Parts.FindRef(Name).Get();if(!X||!X->IsVisible())continue;bool Ours=false;for(int Size0=0;Size0<4;++Size0)Ours|=Stage->Lines->Shapes.FindRef(20+Size0*8+T.Route)==X->GetStaticMesh();if(!Ours)continue;
            // On its way down, a few seconds before the wheels touch.
            const V Q=X->GetComponentLocation();const double High=Q.Z-Floor;if(High<120||High>1300)continue;const V Way=Root.TransformVectorNoScale(V(0,Root.InverseTransformPosition(Q).Y<0?1:-1,0));
            const V Touch=Root.TransformPosition(V(Craft::RunX,-V::DotProduct(Way,Root.TransformVectorNoScale(V(0,1,0)))*2050.,0));T.Way=Way;T.At=Touch+Way*1150.;T.At.Z=Floor;T.Gate=Now;T.Passed=-1;break;
        }
        return;
    }
    if(T.Gate<0)return;
    const double Age=Now-T.Gate;const V Side0(-T.Way.Y,T.Way.X,0);const double Water=16.;
    if(Guards.IsEmpty()&&Stage->Traffic)for(int I=0;I<2;++I)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Stage);Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Stage->GetRootComponent());Part->SetStaticMesh(Stage->Traffic->Model(Fleet::EModel::FireTruck));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);Part->RegisterComponent();Guards.Add(Part);
    }
    if(Age>Water+4.){for(auto& X:Guards)if(X)X->DestroyComponent();Guards.Reset();T.Gate=-1;T.Route=-1;return;}
    const double Grown=FMath::SmoothStep(0.,.5,Age)*(1.-FMath::SmoothStep(Water+3.3,Water+3.9,Age));
    for(int I=0;I<2;++I)
    {
        const double E=I?1:-1;const V Foot=T.At+Side0*E*500.;if(Guards.IsValidIndex(I)&&Guards[I])Guards[I]->SetWorldTransform(FTransform(T.Way.Rotation(),Foot+V(0,0,Top(P(Foot))-T.At.Z),V(1.12*FMath::Max(.02,Grown))));
        if(Age<.6||Age>Water||!Seen(T.At,1.4))continue;
        const V From=Foot+V(0,0,Top(P(Foot))-T.At.Z+150.);const double Flight=1.95;double& Owed=T.Water[I];Owed+=Dt*(Calm?70.:150.);
        for(;Owed>=1.;Owed-=1.)
        {
            const V To=T.At-Side0*E*(330.+Dice.FRand()*170.)+T.Way*((Dice.FRand()-.5)*110.)+V(0,0,10);const double T0=Flight*(.97+Dice.FRand()*.06),Late=Dice.FRand()*Dt;const V Speed=(To-From)/T0+V(0,0,490*T0);
            FMote M;M.Look=float(Fx::Drop+Fx::Along);M.Life=float(T0);M.Tint=Paint(Dice.FRand()<.5?0xffffff:0xc4ecfb);M.Speed=FVector3f(Speed);M.Weight=980;M.From=float(11+Dice.FRand()*4);M.To=float(26+Dice.FRand()*16);M.Aspect=1.9f;M.Power=.9f;Throw(M,From,Late);
            if(Dice.FRand()<.16){FMote S;S.Look=float(Fx::Steam+Fx::Loose);S.Life=float(1.3+Dice.FRand());S.Tint=Paint(0xf6fbff);S.Speed=FVector3f(0,0,30);S.From=30;S.To=float(130+Dice.FRand()*80);S.Power=.30f;S.Wind=.7f;Throw(S,To+V(0,0,20),Late+T0);}
        }
    }
}

// ---------------------------------------------------------------- people, shown again every frame before the crowd is finished

void UIslandFx::Troupe(AIslandCaptain& Captain,double Time)
{
    auto* Stage=Scene();auto* Crowd=Stage->Crowd.Get();if(!Crowd||!Trouble||!Captain.IsPlaying||!(GTideFx&1)||Epoch!=Captain.Epoch||Island!=Captain.Game.S.Local)return;auto& T=*Trouble;const double Now=Clock();const auto& L=Captain.Game.Here();
    if(T.Fires.IsEmpty()&&T.Beats.IsEmpty()&&Now>T.CheerTo+2)return;
    auto Pop=[](double In,double Out){return V(FMath::Max(.02,FMath::SmoothStep(0.,.4,In)*(1.-FMath::SmoothStep(0.,.4,Out))));};
    int Group=0;
    for(auto& Pair:T.Fires)
    {
        auto& X=Pair.Value;if(Group>=4)break;const double Out=X.Burns?-1:Now-X.Out;if(!X.Burns&&(X.Out<0||Out>9))continue;++Group;const int Row=Group*8;
        if(X.Here&&X.Arrived>=0&&Seen(X.Truck.GetLocation(),1.3))for(int I=0;I<2;++I)
        {
            // Two of the crew with a hose. They run from the engine, plant their feet and hold on.
            auto Look=Fleet::Cast(I?Worker:Surfer,Pair.Key*3+I,0);Look.Top=Folk::ETop::Jacket;Look[Folk::Top]=0xf0b429;Look[Folk::Trim]=0xeef2f0;Look.Low=Folk::ELow::Trousers;Look[Folk::Low]=0x34414f;Look.Shoe=Folk::EShoe::Boot;Look[Folk::Shoe]=0x22282e;Look.Over=Folk::EOver::None;Look.Bag=Folk::EBag::None;Look.Hat=Folk::EHat::Helmet;Look[Folk::Hat]=0xd8372a;Look.Wear=Folk::EWear::None;
            if(Look.Hair==Folk::EHair::Bun)Look.Hair=Folk::EHair::Ponytail;
            V From=X.Truck.TransformPosition(V(-60,I?-74:74,0));From.Z=X.Spot[I].Z;const V Way[]={From,X.Spot[I]};const double Gone=(Now-X.Arrived-.25-I*.3)*250.,Long=V::Dist(From,X.Spot[I]);
            if(Gone<Long){Crowd->First(UIslandCrowd::Extra(7,900+Row+I),X.Spot[I]);Fleet::Stroll(Crowd,900+Row+I,Look,MakeArrayView(Way),FMath::Max(1.,Gone),250);continue;}
            const V To=X.Aim-X.Spot[I];const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));auto Pose=Folk::Act(EAct::Guard,Time,Row+I);
            if(X.Burns){const double Shake=FMath::Sin(Time*17.+I)*.7;Handle(Pose,Look,V(38,-9,96+Shake),V(18,13,84+Shake));Pose[Folk::RibPitch]=9;Pose[Folk::FootLX]+=13;Pose[Folk::FootRX]-=12;Pose[Folk::HeadPitch]=-8;}else Pose=Folk::Act(I?EAct::Stretch:EAct::LookAround,Time,Row+I);
            Crowd->First(UIslandCrowd::Extra(Troops,Hose0+Row+I),X.Spot[I]);Crowd->Show(UIslandCrowd::Extra(Troops,Hose0+Row+I),Look,Pose,FTransform(FRotator(0,Yaw,0),X.Spot[I],Pop(1,Out-8.5)));
        }
        for(int I=0;I<X.Watchers.Num();++I)
        {
            const auto& W=X.Watchers[I];if(W.Seed<0||!Seen(W.At,1.2))continue;static constexpr EAct Do[]={EAct::Point,EAct::LookAround,EAct::Photo,EAct::Phone,EAct::Chat,EAct::Wait,EAct::Point};
            auto Pose=Folk::Act(!X.Burns?(I%3==0?EAct::Clap:EAct::LookAround):Do[I%7],Time,W.Seed);Pose[Folk::Mirth]=X.Burns?-.2f:.9f;Pose[Folk::HeadPitch]-=X.Burns?6.f:0.f;Crowd->First(UIslandCrowd::Extra(Troops,Watch0+Row*2+I),W.At);Crowd->Show(UIslandCrowd::Extra(Troops,Watch0+Row*2+I),Fleet::Cast((W.Seed*5)%int(CountGuestTypes),W.Seed,W.Seed&1),Pose,FTransform(FRotator(0,W.Yaw,0),W.At,Pop(Now-X.Began-4-I*.7,Out-6-I*.3)));
        }
    }
    for(int J=0;J<T.Beats.Num();++J)
    {
        // Two get out and go to the door. Police write things down, the medic comes back with a bag.
        const auto& Q=T.Beats[J];const auto* B=L.ById(Q.Id);if(!B||Q.Arrived<0||!Seen(Middle(*B),1.2))continue;FTransform Body;if(!Stage->Traffic||!Stage->Traffic->Responder(Q.Cell,Body))continue;const bool Law=Q.Station==Police;
        const double HX=HalfOf(B->Kind).X*Unit;const V Door=Front(*B,HX+(Law?16.:8.));const FVector Side0=FRotator(0,B->Turn*90.,0).RotateVector(V(0,1,0));
        for(int I=0;I<2;++I)
        {
            auto Look=Fleet::Cast(I?Worker:Remote,Q.Id*7+I,I);Look.Bag=Folk::EBag::None;Look.Over=Folk::EOver::None;Look.Wear=Folk::EWear::None;Look.Low=Folk::ELow::Trousers;Look.Shoe=Folk::EShoe::Boot;Look[Folk::Shoe]=0x22282e;
            if(Law){Look.Top=Folk::ETop::Shirt;Look[Folk::Top]=0x7fb0dc;Look[Folk::Trim]=0x24476f;Look[Folk::Low]=0x24476f;Look.Hat=Folk::EHat::Cap;Look[Folk::Hat]=0x24476f;}
            else {Look.Top=Folk::ETop::Polo;Look[Folk::Top]=0xffffff;Look[Folk::Trim]=0xff5b4a;Look[Folk::Low]=0x3a78a8;Look.Over=Folk::EOver::Vest;Look[Folk::Trim]=0xff6a4a;Look.Hat=Folk::EHat::None;}
            if(Look.Hair==Folk::EHair::Bun)Look.Hair=Folk::EHair::Ponytail;
            V From=Body.TransformPosition(V(-20,I?-72:72,0)),To=Door+Side0*(I?-62.:58.);To.Z=Top(P(To));From.Z=Top(P(From));const V Way[]={From,To};const double Gone=(Now-Q.Arrived-.4-I*.5)*200.,Long=V::Dist(From,To);
            if(Gone<Long){Crowd->First(UIslandCrowd::Extra(7,960+J*4+I),To);Fleet::Stroll(Crowd,960+J*4+I,Look,MakeArrayView(Way),FMath::Max(1.,Gone),200,!Law&&I);continue;}
            const V In=Middle(*B)-To;const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X))+(Law?(I?150.:-35.):(I?20.:0.));const EAct What=Law?(I?EAct::Guard:EAct::Check):I?EAct::Wait:EAct::Nurse;
            Crowd->First(UIslandCrowd::Extra(Troops,Beat0+J*4+I),To);Crowd->Show(UIslandCrowd::Extra(Troops,Beat0+J*4+I),Look,Folk::Act(What,Time,Q.Id+I),FTransform(FRotator(0,Yaw,0),To));
        }
    }
    if(Now<T.CheerTo+.6)if(const auto* B=L.ById(T.Square);B&&Seen(Middle(*B),1.3))
    {
        // The square in front of the government, full of flags.
        // The large seat has a forecourt. The small one often looks at a neighbour's wall, then they stand wherever there is room around it.
        const FTransform Root=LotRoot(Island,*B);const P Half=HalfOf(B->Kind)*Unit;const bool Wide=Half.X>300;const int Many=Calm?12:Wide?26:16;
        if(!Wide&&T.Crowd.IsEmpty())
        {
            const V Mid=Middle(*B);const double Ahead=FMath::DegreesToRadians(B->Turn*90.+180.);
            for(int I=0;I<260&&T.Crowd.Num()<Many;++I)
            {
                // First straight in front, then round the corners.
                const double Side0=(I&1?-1:1)*(I/260.)*PI*1.05,R=330.+Clay::Noise(I,2,92)*210.;const V Q=Mid+V(FMath::Cos(Ahead+Side0),FMath::Sin(Ahead+Side0),0)*R;const FIntPoint At=Cell(P(Q)/Unit);
                if(!FMap::Inside(At)||Coast(Island,P(Q)/Unit)<.6||LotAt.IsEmpty())continue;const int Lot0=LotAt[FMap::Id(At)];if(Lot0>0)continue;if(Lot0<0&&Stage->Streets&&(P(Q)/Unit-Pt(At)).GetAbs().GetMax()<.385)continue;     // not on the carriageway
                bool Free=true;for(const V& X:T.Crowd)Free=Free&&V::DistSquared2D(X,Q)>FMath::Square(74.);if(Free)T.Crowd.Add(V(Q.X,Q.Y,Top(P(Q))));
            }
            if(T.Crowd.IsEmpty())T.Crowd.Add(Mid);
        }
        for(int I=0;I<(Wide?Many:T.Crowd.Num());++I)
        {
            const int Line=I%3;const double Y=((I+.5)/Many-.5)*2.*(Half.Y-70.)+(Clay::Noise(I,3,91)-.5)*36.;if(Wide&&FMath::Abs(Y)<58&&Line==0)continue;V At=Wide?Root.TransformPosition(V(-Half.X+46.+Line*66.+(Clay::Noise(I,4,91)-.5)*26.,Y,0)):T.Crowd[I];if(Wide)At.Z=Top(P(At));
            const V To=Root.TransformPosition(V(Half.X*.4,0,0))-At;const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X))+(Clay::Noise(I,5,91)-.5)*36.;static constexpr EAct Do[]={EAct::Cheer,EAct::Clap,EAct::Cheer,EAct::Wave,EAct::Cheer,EAct::Photo,EAct::Dance};
            auto Pose=Folk::Act(Do[(I*3+int(Time*.13+I*.37))%7],Time*(1.+I%5*.03),I*13+5);if(I%3==0)Pose.Right=EHold::Flaglet;else if(I%7==4)Pose.Left=EHold::Balloon;
            Crowd->First(UIslandCrowd::Extra(Troops,Party0+I),At);Crowd->Show(UIslandCrowd::Extra(Troops,Party0+I),Fleet::Cast((I*4+B->Id)%int(CountGuestTypes),I*29+7,I%2),Pose,FTransform(FRotator(0,Yaw,0),At,Pop(Now-T.CheerFrom-.3-Clay::Noise(I,6,91)*2.6,Now-T.CheerTo)));
        }
    }
}
// Hoses, and the thin jet of the crew. Drawn afresh while they last.
void UIslandFx::Hoses(AIslandCaptain& Captain,Batch& M,double Dt)
{
    if(!Trouble)return;using namespace Kit;const double Now=Clock(),Time=Scene()->WorldTime;(void)Captain;
    for(auto& Pair:Trouble->Fires)
    {
        auto& X=Pair.Value;if(!X.Here||X.Arrived<0||(!X.Burns&&Now>X.Out+8.4)||!Seen(X.Truck.GetLocation(),1.3))continue;
        for(int I=0;I<2;++I)
        {
            const V Port=X.Truck.TransformPosition(V(I?20:-8,I?-52:52,52));V Foot=X.Truck.TransformPosition(V(-60,I?-74:74,0));Foot.Z=X.Spot[I].Z;const double Long=V::Dist(Foot,X.Spot[I]),Gone=FMath::Clamp((Now-X.Arrived-.25-I*.3)*250.,0.,Long),Ran=Long>1?Gone/Long:1.;if(Gone<=1)continue;
            const V Man=FMath::Lerp(Foot,X.Spot[I],Ran),To=(X.Aim-Man).GetSafeNormal2D(),Hand=Man+To*34.+V(0,0,Ran<1?70:X.Burns?92:12),Aside(-To.Y,To.X,0);const double G0=X.Spot[I].Z;
            // It lies on the ground in a loose bend and rises to the hands.
            TArray<FKnot,TInlineAllocator<14>> Line;const C Red=I?C(0xf1d36b):C(0xe9563f);auto At=[&](double S)
            {
                const V A(Port.X,Port.Y,0),D(Hand.X,Hand.Y,0);V Q=FMath::Lerp(A,D,S)+Aside*(FMath::Sin(S*PI*2.2+I)*26.*FMath::Sin(S*PI)*Ran);const double Lift=FMath::Max((1.-FMath::SmoothStep(0.,.22,S))*(Port.Z-G0),FMath::SmoothStep(.80,1.,S)*(Hand.Z-G0));Q.Z=G0+5.+Lift;return Q;
            };
            for(int J=0;J<=12;++J)Line.Add({At(J/12.),4.2,Red});{const FSkin Cloth0(M,ESurf::Cloth);Worm(M,MakeArrayView(Line),6);}
            if(Ran<1||!X.Burns)continue;
            const V Tip=Hand+To*30.+V(0,0,9);{const FSkin Metal0(M,ESurf::Metal);Worm(M,{{Hand,5.4,Ink},{Hand+To*8.+V(0,0,2),5.8,Yellow},{Hand+To*20.+V(0,0,6),4.4,Steel},{Tip,5.8,Steel}},8);}
            const V Aim=X.Aim+Aside*(FMath::Sin(Time*1.3+I*2.)*40.)-V(0,0,I?20:-14);double Due=X.Owed*0+JetDue[I];Jet(Tip,Aim,.46,Dt,Due,(X.Truck.GetLocation()-X.Aim).GetSafeNormal2D());JetDue[I]=Due;
        }
    }
}
void UIslandFx::ClearTrouble()
{
    if(auto* Cars=Trouble?Scene()->Traffic.Get():nullptr){for(const auto& X:Trouble->Fires)Cars->Dismiss(X.Value.Cell,.1);for(const auto& Q:Trouble->Beats)Cars->Dismiss(Q.Cell,.1);}
    for(auto& X:Guards)if(X)X->DestroyComponent();Guards.Reset();
    Trouble.Reset();TideKey=0;Reef=ReefShown=-1;JetDue[0]=JetDue[1]=0;}
