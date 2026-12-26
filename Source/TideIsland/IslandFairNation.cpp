#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandRoads.h"
#include "IslandShops.h"
#include "IslandSoundBank.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// National Day: everybody comes at once and brings a suitcase. Small flags over the main street, a bed of flowers with a basket as high as
// a house, ice cream on three wheels, one ferry after the other (IslandTraffic), and when it is dark lights go up over the sea and draw pictures.
namespace Tide::Clay::Fair
{
static void Bloom1(Batch& M,V At,double R,C K){M.Oval(At,V(R,R,R*.78),K,6,3);}
void RoundBed(Batch& M,V At,double R,int Seed)
{
    // Rings of flowers on a mound inside a white rim, in the middle a basket that is taller than the people in front of it.
    const FSpot Spot(M,At);{const FSkin Rim0(M,ESurf::Concrete);Lathe(M,V::ZeroVector,{{R,-20,White},{R,24,White},{R-4,28,White},{R-16,28,White},{R-18,20,Concrete}},36);}
    {const FSkin Green0(M,ESurf::Leaf);Lathe(M,V(0,0,18),{{R-16,0,0x4d8a4b},{R*.72,16,0x5a9a50},{R*.42,34,0x5a9a50},{0,38,0x5a9a50}},30);}
    static constexpr C Dye[]={0xe0352b,0xffc53d,0xe0352b,0xff8a3c,0xffc53d,0xe0352b,0xfff3d6};
    {const FSkin Petals(M,ESurf::Leaf,.16);int Ring=0;for(double A=R-28;A>R*.36;A-=21,++Ring){const int N=int(2*PI*A/22);const double Up=18+38*FMath::Pow(1-A/(R-16),.8);for(int I=0;I<N;++I){const double T=2*PI*(I+(Ring&1)*.5)/N;Bloom1(M,V(FMath::Cos(T)*A,FMath::Sin(T)*A,Up+9+3*Noise(I,Ring,Seed)),12.5,Dye[(Ring/2)%7]);}}}
    {const FSkin Weave(M,ESurf::Straw);Lathe(M,V(0,0,48),{{R*.24,0,0xc98a45},{R*.31,26,0xd99a52},{R*.35,64,0xe0a65e},{R*.37,70,0xc98a45},{R*.33,72,0x8a5a30},{R*.30,62,0x6b4526}},18);
        TArray<FKnot> Bow;for(int I=0;I<=12;++I){const double A=PI*I/12;Bow.Add({V(0,-FMath::Cos(A)*R*.35,112+FMath::Sin(A)*R*.80),4.4,I%2?C(0xd99a52):C(0xc98a45)});}Worm(M,Bow,7);}
    {const FSkin Cloth0(M,ESurf::Cloth);Lathe(M,V(0,0,82),{{R*.352,0,0xe0352b},{R*.36,9,0xe0352b},{R*.362,18,0xe0352b}},18);}
    const FSkin Petals(M,ESurf::Leaf,.14);for(int I=0;I<26;++I){const double A=I*2.4,Q=R*.31*FMath::Sqrt((I+.5)/26.);const double Up=124+46*FMath::Sqrt(FMath::Max(0.,1-FMath::Square(Q/(R*.36))));M.Oval(V(FMath::Cos(A)*Q,FMath::Sin(A)*Q,Up),V(21,21,17),Dye[(I*3+Seed)%7],8,5);if(I%3==0)M.Oval(V(FMath::Cos(A+.6)*Q*1.12,FMath::Sin(A+.6)*Q*1.12,Up-15),V(20,20,10),Fern,6,4);}
}
// A box of ice on three wheels under a parasol, a cone as tall as a child in front. Customers come to local -X, whoever sells stands at local X=+58.
void IceCart(Batch& M,V At,double Yaw,C K,int Seed)
{
    const FSpot Spot(M,At,Yaw);for(double S:{-1.,1.})Wheel(M,V(-8,S*46,24),24,7,Yellow);Wheel(M,V(64,0,20),20,6,Yellow);
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-38,-62,22),V(30,62,92),10,5,White,White,3);Soft(M,V(-38.6,0,44),{3,112,18},K,FRotator::ZeroRotator,1);Soft(M,V(-4,0,94),{74,130,5},K,FRotator::ZeroRotator,2);for(int I=0;I<3;++I)Lathe(M,V(-12,-38+I*38,96),{{14,0,Alu},{14,3,Alu},{3,6,Alu},{3,10,Ink},{0,11,Ink}},12);}
    {const FSkin Metal0(M,ESurf::Metal);Pipe(M,{V(30,-30,60),V(70,-26,88),V(70,26,88),V(30,30,60)},2.4,K,5);Rod(M,V(64,0,20),V(66,0,86),2.6,K,5);}
    const FFace F{V(-40.4,50,24),V(0,-1,0),V(-1,0,0)};for(int I=0;I<3;++I)SignIcon(M,F,18+I*32,44,.4,26,13,I%2?K:C(Coral));
    {
        const V Q(-66,-44,0);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{16,0,Ink},{16,5,Ink},{5,7,Ink},{5,16,0xe0a65e},{24,82,0xe8b26c},{25,86,0xe0a65e},{0,86,0xe0a65e}},12);constexpr C Scoop[]={0xff8fb8,0xfff3d6,0x9fe0d6};M.Oval(Q+V(0,-9,98),V(19,19,18),Scoop[Seed%3],10,7);M.Oval(Q+V(0,10,99),V(19,19,18),Scoop[(Seed+1)%3],10,7);M.Oval(Q+V(0,0,122),V(18,18,17),Scoop[(Seed+2)%3],10,7);Ball(M,Q+V(0,0,142),V(5),Coral,8,5);
    }
    Parasol(M,V(16,0,22),104,214,K,White,.08);
}
void DoorFlag(Batch& M,double High)
{
    {const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,0,Ink},{15,0,Ink},{14,6,Ink},{2.4,8,Alu},{2,High,Alu},{0,High+1,Alu}},8);}Ball(M,V(0,0,High+3),V(3.6),Yellow,6,4);
    const FSkin Cloth0(M,ESurf::Cloth);const V T0(0,2,High-3),T1(0,62,High-7),Down(0,0,-42);Flap(M,T0,T1,T1+Down,T0+Down,0xe0352b,.04,.34);Flap(M,T0+V(0,54,-3),T1,T1+Down,T0+V(0,54,-3)+Down,0xffd36a,.30,.36);
}
void Bunting(Batch& M,V A,V B,double Drop,int Count,C K,C K2)
{
    Cord(M,A,B,Drop,1.1,White,8);const FSkin Cloth0(M,ESurf::Cloth);const V Way=(B-A).GetSafeNormal2D(),N=V::CrossProduct(V::UpVector,Way);
    for(int I=0;I<Count;++I){const double T=(I+.5)/Count;const V Q=FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T));const C K0=I%2?K2:K;for(int S=0;S<2;++S){const int J=M.Pos.Num();const V Out=S?N:-N;M.Sway=.05;M.Vertex(Q-Way*15,Out,K0);M.Vertex(Q+Way*15,Out,K0);M.Sway=.46;M.Vertex(Q-V(0,0,38),Out,Shade(K0,.9));if(S)M.TriangleIndex(J,J+1,J+2);else M.TriangleIndex(J,J+2,J+1);}}
}
void Suitcases(Batch& M,V At,double Yaw,int Count,int Seed)
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<Count;++I){const V Q((I%2)*34-17,(I/2)*42-Count*10.5,0);const double H=62+18*Noise(I,Seed,2);const C K=Party[(I*5+Seed)%6];const FSpot One(M,Q,(Noise(I,Seed,4)-.5)*50);RoundBox(M,V(-13,-20,5),V(13,20,H),5,3,K,Shade(K,1.05),2);for(double S:{-1.,1.}){Rod(M,V(4,S*10,H),V(4,S*10,H+30),1,Alu,4);Ball(M,V(-8,S*14,4),V(3.6),Ink,6,4);}Rod(M,V(4,-10,H+30),V(4,10,H+30),1.7,Ink,4);Soft(M,V(-13.4,0,H*.5),{1.2,30,3},Shade(K,.8),FRotator::ZeroRotator,.4);}
}
// Where the lights start from in the evening: a black mat with a grid on it.
void FlightMat(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(0,0,.6),{320,320,2},0x2b3640,FRotator::ZeroRotator,.6);}
    const FSkin Paint0(M,ESurf::Paint);for(int I=0;I<=8;++I){Soft(M,V(-152+I*38,0,2),{2.4,306,.6},0x55707f,FRotator::ZeroRotator,.2);Soft(M,V(0,-152+I*38,2),{306,2.4,.6},0x55707f,FRotator::ZeroRotator,.2);}
}
}

namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EHold;
static constexpr int LightsFrom=19*60,LightsUntil=21*60+20,Dots=216;
static constexpr double PictureLong=11.5,PictureTurn=3.4,PictureWide=780;           // seconds: one picture, of that the way there. cm: half as wide as it is

// ---------------------------------------------------------------- pictures made of lights. Points between -1 and 1 across, -.6 and .6 up
struct FDot {P At=P::ZeroVector;C K=0;};
static void Along0(TArray<FDot>& Out,const TArray<P>& Line,int Count,C K,bool Shut=false)
{
    // Evenly along a line. Shut: it ends where it began.
    double Long=0;const int N=Line.Num()-(Shut?0:1);for(int I=0;I<N;++I)Long+=P::Distance(Line[I],Line[(I+1)%Line.Num()]);
    for(int J=0;J<Count;++J){double S=Shut?Long*J/Count:Long*J/FMath::Max(1,Count-1);for(int I=0;I<N;++I){const P A=Line[I],B=Line[(I+1)%Line.Num()];const double D=P::Distance(A,B);if(S<=D||I==N-1){Out.Add({FMath::Lerp(A,B,FMath::Clamp(S/FMath::Max(1e-6,D),0.,1.)),K});break;}S-=D;}}
}
static TArray<P> Bow0(P Mid,double R,double Squash,double From,double To,int N=28){TArray<P> L;for(int I=0;I<=N;++I){const double A=FMath::Lerp(From,To,double(I)/N);L.Add(Mid+P(FMath::Cos(A)*R,FMath::Sin(A)*R*Squash));}return L;}
static TArray<P> Swell0(double Low,double High,double Phase){TArray<P> L;for(int I=0;I<=40;++I)L.Add(P(-.92+I*.046,Low+High*FMath::Sin(I*.8+Phase)));return L;}
static const TArray<FDot>& Drawing(int Which)
{
    static TArray<FDot> Known[6];auto& Q=Known[Which];if(Q.Num())return Q;constexpr C Red=0xff4a3d,Gold=0xffc84a,Clear0=0xf4fbff,Blue0=0x3fb8ff,Mint0=0x5ff0d0,Pink0=0xff8fc4;
    if(Which==0)
    {
        // Three flowers on stems, the one in the middle larger.
        for(int F=0;F<3;++F){const P Mid((F-1)*.62,F==1?.16:-.02);const double R=F==1?.36:.25;const C K=F==1?Red:Gold;auto Leaf0=[&](double Size,double Deep){TArray<P> L;for(int I=0;I<80;++I){const double A=I*2*PI/80;L.Add(Mid+P(FMath::Cos(A),FMath::Sin(A))*Size*(1-Deep+Deep*FMath::Cos(5*(A-PI*.5))));}return L;};Along0(Q,Leaf0(R,.30),F==1?52:34,K,true);Along0(Q,Leaf0(R*.40,.16),F==1?16:10,F==1?Gold:Red,true);Along0(Q,{Mid-P(0,R*.80),P(Mid.X*.86,-.6)},F==1?14:9,Mint0);}
    }
    else if(Which==1)
    {
        // The island's lighthouse: a tower with bands, the lamp, two beams, the sea.
        Along0(Q,{P(-.17,-.34),P(-.10,.24),P(.10,.24),P(.17,-.34)},52,Clear0,true);for(double Z:{-.17,.0,.14}){const double W=.13-(Z+.05)*.12;Along0(Q,{P(-W,Z),P(W,Z)},8,Red);}Along0(Q,{P(-.075,.27),P(-.075,.39),P(.075,.39),P(.075,.27)},18,Gold,true);Along0(Q,{P(-.11,.40),P(0,.52),P(.11,.40)},13,Red);
        for(double S:{-1.,1.})for(double Up:{-.10,.13})Along0(Q,{P(S*.14,.33),P(S*.92,.33+Up*(S<0?1.:1.6))},15,Gold);for(int W=0;W<2;++W)Along0(Q,Swell0(-.43-W*.13,.035,W*2),24,Blue0);
    }
    else if(Which==2)
    {
        // A fish that jumps.
        TArray<P> Body;for(int I=0;I<40;++I){const double A=I*2*PI/40;Body.Add(P(-.12+.56*FMath::Cos(A),.05+.27*FMath::Sin(A)*(1-.25*FMath::Cos(A))));}Along0(Q,Body,74,Blue0,true);Along0(Q,{P(.42,.05),P(.76,.33),P(.64,.05),P(.76,-.23)},34,Mint0,true);
        Along0(Q,Bow0(P(-.42,.13),.055,1,0,2*PI,12),8,Clear0,true);Along0(Q,Bow0(P(-.28,.05),.20,1,-1.,1.,10),11,Mint0);Along0(Q,{P(-.16,.31),P(.04,.47),P(.16,.27)},15,Mint0);for(int R=0;R<3;++R)Along0(Q,Bow0(P(.02+R*.13,.04),.11,1,-1.1,1.1,8),7,0x86d8ff);
        for(int W=0;W<2;++W)Along0(Q,Swell0(-.44-W*.12,.04,W*2),24,W?Blue0:Clear0);
    }
    else if(Which==3)
    {
        // A sailing boat under a round sun.
        Along0(Q,{P(-.56,-.24),P(.56,-.24),P(.36,-.44),P(-.38,-.44)},50,Red,true);Along0(Q,{P(.02,-.22),P(.02,.56)},18,Clear0);Along0(Q,{P(.08,.52),P(.52,-.14),P(.08,-.14)},50,Clear0,true);Along0(Q,{P(-.04,.42),P(-.44,-.14),P(-.04,-.14)},40,Gold,true);
        Along0(Q,Swell0(-.56,.04,0),36,Blue0);Along0(Q,Bow0(P(-.72,.38),.11,1,0,2*PI,14),16,Gold,true);
    }
    else if(Which==4)
    {
        // The two characters, stroke by stroke.
        const P A(-.52,0),B(.52,0);const double Z=.98;auto On=[&](const P& Mid,std::initializer_list<P> Line){TArray<P> L;for(const P& X:Line)L.Add(Mid+X*Z);return L;};
        Along0(Q,On(A,{P(-.42,.42),P(.42,.42),P(.42,-.46),P(-.42,-.46)}),48,Red,true);for(const auto& L:{On(A,{P(-.25,.25),P(.25,.25)}),On(A,{P(-.21,.0),P(.21,.0)}),On(A,{P(-.29,-.28),P(.29,-.28)})})Along0(Q,L,12,Red);Along0(Q,On(A,{P(0,.20),P(0,-.23)}),9,Red);Along0(Q,On(A,{P(.13,-.10),P(.21,-.19)}),3,Red);
        Along0(Q,On(B,{P(.0,.54),P(.05,.44)}),3,Gold);Along0(Q,On(B,{P(.46,.36),P(-.36,.36),P(-.36,.0),P(-.40,-.24),P(-.49,-.48)}),38,Gold);Along0(Q,On(B,{P(-.24,.10),P(.42,.10)}),16,Gold);Along0(Q,On(B,{P(.09,.27),P(.08,.05),P(-.01,-.20),P(-.24,-.46)}),19,Gold);Along0(Q,On(B,{P(.11,.02),P(.23,-.24),P(.46,-.46)}),13,Gold);
    }
    else
    {
        // Hearts inside each other, sparks around them.
        for(int R=0;R<3;++R){TArray<P> L;const double K=1-R*.24;for(int I=0;I<70;++I){const double T=I*2*PI/70,S0=FMath::Sin(T);L.Add(P(16*S0*S0*S0,13*FMath::Cos(T)-5*FMath::Cos(2*T)-2*FMath::Cos(3*T)-FMath::Cos(4*T)+2.5)*(.034*K));}Along0(Q,L,int(86*K),R==0?Red:R==1?Pink0:Gold,true);}for(int I=0;I<16;++I){const double A=I*2*PI/16;Q.Add({P(FMath::Cos(A)*.88,.02+FMath::Sin(A)*.56),I%2?Clear0:Gold});}
    }
    // Exactly as many points as there are lights, from left to right: so nobody has far to fly between two pictures, and no two cross.
    TArray<FDot> Some;const int All=Q.Num();for(int I=0;I<Dots;++I){FDot X=Q[I*All/Dots];if(All<Dots)X.At+=P(Luck(I,71)-.5,Luck(I,72)-.5)*.012;Some.Add(X);}Q=MoveTemp(Some);Q.Sort([](const FDot& A,const FDot& B){return A.At.X*2.1+A.At.Y<B.At.X*2.1+B.At.Y;});return Q;
}

// ---------------------------------------------------------------- the town
void PlanNational(FPlot& Q,const FSea& Sea,const FLawn& Green)
{
    const bool Full=Q.Now.Phase==Open;const auto& L=Q.G.S.Lands[0];constexpr C Red=0xe0352b,Gold=0xffc53d;auto& Day=Q.Fair.Action;Day=FAction();Troughs(Q,0xfffdf6,Red,Gold,60);
    // Every shop has somebody at the counter: then each of them has put a flag beside its door.
    if(Q.Ready[2])for(const auto& B:L.Places)if(Sells(B.Kind)&&B.Ready())for(double E:{-206.,206.}){P W(-262,E);for(int I=0;I<(B.Turn&3);++I)W=P(-W.Y,W.X);W=Pt(B.Cell)+W/Unit;Q.Put(TEXT("DoorFlag"),[](Batch& M){DoorFlag(M,214);},FTransform(FRotator(0,B.Turn*90,0),V(W.X*Unit,W.Y*Unit,Q.Soil(W)-1)));}
    const FQuay Quay=Landing(Q,Q.Ready[1]?3:2,Red,Q.Ready[1],TEXT("国庆"));
    // Flags over the main street, from the landing to the middle of town.
    if(const int Main=Quay.In>=0?Quay.In:Q.Walkway(Quay.Ashore,FestivalGround(Q.G),0,nullptr);Main>=0)
    {
        const FRoute R=Q.Route(Main);double Last=-600;int N=0;for(double S=260;S<R.Long()-120&&N<11;S+=50)
        {
            if(S-Last<520)continue;V D;const V A=R.At(S,D);const FIntPoint T=Cell(P(A.X,A.Y)/Unit);const auto* B=L.At(T);if(!B||!IsRoad(B->Kind)||FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<.985)continue;const bool Level=FMath::Abs(D.X)>.5;const FIntPoint Next=Level?FIntPoint(1,0):FIntPoint(0,1),Side0(Next.Y,Next.X);
            const auto *A0=L.At(T+Next),*A1=L.At(T-Next),*B0=L.At(T+Side0),*B1=L.At(T-Side0);if(!A0||!A1||!IsRoad(A0->Kind)||!IsRoad(A1->Kind)||(B0&&IsRoad(B0->Kind))||(B1&&IsRoad(B1->Kind)))continue;
            // Two thin masts at the kerb between two tiles, two lines of flags between them.
            const V Mid(T.X*Unit+Next.X*150.,T.Y*Unit+Next.Y*150.,0);V Foot[2];for(int E=0;E<2;++E){Foot[E]=Mid+V(Side0.X,Side0.Y,0)*(E?206.:-206.);Foot[E].Z=Q.Soil(P(Foot[E].X,Foot[E].Y)/Unit);}Last=S;++N;const V F0=Foot[0],F1=Foot[1];
            Q.Add(Mid+V(0,0,F0.Z),[=](Batch& M){for(const V& X:{F0,F1}){{const Clay::Kit::FSkin Metal0(M,Clay::ESurf::Metal);Clay::Kit::Rod(M,X,X+V(0,0,372),2.6,White,5);}Clay::Kit::Ball(M,X+V(0,0,375),V(5),Yellow,6,4);}if(Full){Bunting(M,F0+V(0,0,364),F1+V(0,0,364),26,11,0xe0352b,0xffd36a);Bunting(M,F0+V(0,0,322),F1+V(0,0,322),26,11,0xffc53d,0xf7f8f6);}},0);
        }
    }
    P At;
    if(Full)
    {
        Walkers(Q,Quay.In,11,1,1.,EHold::Flaglet);Tourists(Q,Quay.In,10,3);if(Q.Ready[0])Shuttle(Q,Quay.Side);
        // Those who already know where they sleep: straight from the boat to the hotels.
        int N=0;for(const auto& B:L.Places)if(N<2&&(B.Kind==Inn||B.Kind==Hotel)&&B.Ready()){const int Way=Q.Walkway(Quay.Ashore,B.Cell,-.2,&Quay.Gate);if(Way>=0){Walkers(Q,Way,5,2+N*3,1.,EHold::Balloon);++N;}}
        if(Stretch(Q,430,900,160,1300,Quay.Side,74,60,70,At)){const V T=Q.At(At.X,At.Y);const double A=Q.Yaw(20);Q.Add(T,[=](Batch& M){Suitcases(M,T,A,9,4);});}
    }
    else QuayCrew(Q,Quay);
    // ---- ice cream on wheels: at the landing, on the lawn, on the beach
    int Carts=0;auto Cart=[&](V T,double Yaw,int Line,int First)
    {
        static constexpr C Dye[]={0xff6b5b,0x12b5a6,0x3d8bff,0xffa93d};const C K=Dye[Carts%4];const int Seed=Carts++;Q.Add(T,[=](Batch& M){IceCart(M,T,Yaw,K,Seed);});auto& A=Q.Someone(EDuty::Till,T,Yaw,V(66,0,0),180);A.Kind=int(JuiceBar);A.Group=SellIce;A.From=9*60;A.Until=21*60+20;Q.Lamp(T+V(0,0,176),0xffe8c4,.7f,460,220);
        for(int I=0;I<Line;++I){V O=T+FRotator(0,Yaw,0).RotateVector(V(-112-I*60,12+Q.Dice.FRandRange(-9.f,9.f),0));O.Z=Q.Soil(P(O.X,O.Y)/Unit);auto& B=Q.Visitor(EDuty::Queue,O,Yaw,First+I*3,9*60+30,21*60);B.Group=60+Seed;}
    };
    if(Full&&Stretch(Q,430,900,160,1300,-Quay.Side,84,60,130,At))Cart(Q.At(At.X,At.Y),Seen(Q.Yaw(),40),3,3);
    // ---- the lawn: flowers, big letters, children with paper flags
    if(Green.Wide)
    {
        Q.Frame=Green.Frame();const double X=Green.Deep*250.,Y=Green.Wide*250.,Turn=Green.Yaw(),R=FMath::Clamp(FMath::Min(X,Y)-150,105.,262.);const V Bed=Q.At(X-R-60,0);Q.Room(X-R-60,0,R+10);
        if(Q.Now.Phase!=SetUp)Q.Add(Bed,[=](Batch& M){RoundBed(M,Bed,R,5);});
        else {Q.Add(Bed,[=](Batch& M){Crates(M,Bed,20,2);Folded(M,Bed+V(-150,120,0),40,5);for(int I=0;I<7;++I){const Clay::Kit::FSpot Box0(M,Bed+V(120-I%4*46,-150+I/4*70,0),I*11.);Trough(M,0xfffdf6,0xe0352b,0xffc53d);}});Crew(Q,-X*.2,-Y*.5,Q.At(X-R-60,-R*.4),Turn+90,true);}
        if(Q.Now.Phase==Over)Sweepers(Q,-X*.3,0,Y*1.5,3);
        if(Full)
        {
            const V Sign=Q.At(X-2*R-150,0);for(double B:{-150.,0.,150.})Q.Room(X-2*R-150,B,80,true);Portrait(Q,Sign,Seen(Turn),TEXT("国庆"),FMath::Min(138.,Y*.46),0);Q.Lamp(Bed+V(0,0,330),0xffd9a8,1.3f,860,440);Q.Lamp(Bed+V(-R,0,200),0xffe2c0,.9f,620,300);
            for(int I=0;I<9;++I){const double A=(I*37+20)%360;const V O=FRotator(0,A,0).RotateVector(V(R+58,0,0));const P W(X-R-60+O.X,O.Y);if(FMath::Abs(W.Y)>Y||W.X>X+40||(W.X<X-2*R-40&&FMath::Abs(W.Y)<230))continue;const bool Child=I%2==0;auto& B=Q.Visitor(Child?EDuty::Cheer:EDuty::Stand,Q.At(W.X,W.Y),Q.Yaw(A+180+(I%3-1)*16),3+I*3,8*60,21*60);B.Type=Family;B.Seed=I/2*13+2;B.Member=Child?2:I%4==1?1:0;B.Thing=Child?EHold::Flaglet:EHold::None;}
            for(const P& B:{P(-X+130,Y-130),P(-X+130,-Y+130)})if(Q.Room(B.X,B.Y,80,false,false)&&Q.Room(B.X-130,B.Y,40,true,false)){Q.Room(B.X,B.Y,80);Cart(Q.At(B.X,B.Y),Seen(Turn,30),2,5);break;}
            KiteSpot(Q,X-90,Y-90,62,1.1,6,4);
            int N=0;for(const P& B:{P(-X+300,-Y*.42),P(-X+330,Y*.40),P(-X+190,-Y*.02),P(X-120,-Y+110)})if(Q.Room(B.X,B.Y,96))
            {
                const V T=Q.At(B.X,B.Y,1);const double A=Turn+Q.Dice.FRandRange(-24.f,24.f);const C K=Clay::Fair::Party[(N*2+1)%6];const int Seed=N+4;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);},0);
                for(int I=0;I<(N%2?2:3);++I){auto& W=Q.Visitor(EDuty::Ground,T+FRotator(0,A,0).RotateVector(V(I==2?-46:8,I==2?0:-46+I*78,3)),A+(I==2?0:I?-150:150),5+N*4+I,9*60,20*60);W.Type=N%2?int(Couple):int(Family);W.Seed=N*19+13;W.Member=I;W.Group=200+N;}++N;
            }
            Q.Fair.Pops.Add(Bed+V(0,0,200));
        }
    }
    // ---- the beach: from half past six on everybody who can walk sits on the sand and looks up
    Q.Frame=Sea.Shore.Frame();const double Turn=Sea.Shore.Yaw,F=FMath::FindDeltaAngleDegrees(Turn,206.)<=0?1:-1;Day.Side=F;Day.Spots={Q.At(-1180,F*40),Q.At(470,-F*560,2)};
    if(!Full)return;auto Wet=[&](double X,double Y){return P(X+Q.Edge(F*Y),F*Y);};
    if(Q.Room(470,-F*560,170))
    {
        const V T=Day.Spots[1];Q.Add(T,[=](Batch& M){FlightMat(M,T,Turn);});auto& A=Q.Someone(EDuty::Foreman,Q.At(510,-F*765),Turn+180);A.Kind=-4;A.From=17*60;A.Until=22*60;
        for(double E:{-1.,1.}){const V B=Q.At(655,-F*560+E*120);Q.Add(B,[=](Batch& M){FlightCase(M,B,Turn+E*8,V(62,96,58));});}
    }
    int N=0;for(int R=0;R<4;++R)for(int I=0;I<9;++I)
    {
        const P W=Wet(205+R*84,-260+I*106+(R%2)*50+Q.Dice.FRandRange(-16.f,16.f));if(!Q.Room(W.X,W.Y,R<2?26:14,true))continue;auto& A=Q.Visitor(EDuty::Tier,Q.At(W.X,W.Y),Turn+180+F*Q.Dice.FRandRange(4.f,30.f),1+(N*5)%9,18*60+20+N,21*60+50);A.High=R<2?7:0;A.Group=140+R;A.Off=I/9.;A.Thing=N%4==0?EHold::Flaglet:EHold::None;++N;
    }
    {
        // Bulbs on poles behind them, and lamps between the blankets.
        TArray<V> Tops;for(double B:{-330.,130.,590.,1050.}){const P W=Wet(610,B);if(Q.Room(W.X,W.Y,16,true)){const V T=Q.At(W.X,W.Y);Q.Add(T,[=](Batch& M){Pole(M,T,300);});Tops.Add(T+V(0,0,296));}}for(int I=0;I+1<Tops.Num();++I)Q.String(Tops[I],Tops[I+1],46,46,.7f);
        for(int I=0;I<4;++I){const P W=Wet(196+I%2*70,-190+I*318);const V T=Q.At(W.X,W.Y);Q.Add(T,[=](Batch& M){Stake(M,T);},0,false);Q.Fair.Sparks.Add({T+V(0,0,43),0xffc46a});Q.Pool(T,230,0xffcf8a,.6);}
    }
    for(double B:{620.,-160.})if(Q.Room(560,F*B,90)){Cart(Q.At(560,F*B),Turn+F*40,3,4);break;}
    {TArray<V> Row0;for(const P& B:{Wet(150,860),Wet(150,-1010),Wet(420,1000),Wet(150,1120)})if(Q.Room(B.X,B.Y,20,true))Row0.Add(Q.At(B.X,B.Y));if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],Seen(Turn+F*90,40),390,I%2?Gold:Red,I%2?Red:Gold);});}
}
}

using namespace Tide;
using namespace Tide::Fest;
void UIslandFair::NationDirect(AIslandCaptain& Captain,double Time)
{
    auto& X=Action;const int M=Captain.Game.S.Minute;const auto Over0=Captain.Game.S.Weather;Beats(Time,PictureLong);if(X.Spots.Num()<2){X.On=false;return;}
    X.Eye=X.Spots[0]+V(0,0,820);X.On=M>=LightsFrom&&M<LightsUntil&&Over0!=Gale&&Over0!=Showers;
    // Up: when the first one left the ground. Down: when they were called home.
    // Called home by a shower they start again once they have landed.
    if(X.On&&(Rose<0||(Fell>=0&&Time-Fell>6.8))){Rose=Snap?Time-60:Time;Fell=-1;}if(!X.On&&Rose>=0){if(Fell<0)Fell=Time;else if(Time-Fell>8)Rose=Fell=-1;}if(!X.On)return;
    X.Hush=.5;X.Cheer=.85*Gently(PictureTurn-.6,PictureTurn+.3,X.T)*(1-Gently(PictureTurn+2.4,PictureTurn+4,X.T));
    if(X.T>PictureTurn&&X.T<PictureTurn+1&&Tick(0))Sound(X.Round%3==0?Sound::Clips::cheer_1:X.Round%3==1?Sound::Clips::kids_wow:Sound::Clips::ooh_1,X.Spots[1],.26f);
}
void UIslandFair::NationLive(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    if(Now.Phase!=Open||Rose<0||!Near||Action.Spots.Num()<2||!Captain.Lens)return;
    // The picture looks half at the beach and half at the usual camera, and leans back a little, because everybody sees it from above.
    const double Water=Scene()->WaterHeight,T=Time-Rose,Home=Fell>=0?Time-Fell:-1,Sea0=Sea.Shore.Yaw,Face0=Sea0+FMath::FindDeltaAngleDegrees(Sea0,206.)*.62;const V Out=FRotator(0,Face0,0).Vector(),Mid=Action.Spots[0]+V(0,0,Water-Action.Spots[0].Z+880),Pad=Action.Spots[1];
    V Across=V::CrossProduct(V::UpVector,Out);if(V::DotProduct(Across,FRotator(0,26+90,0).Vector())<0)Across=-Across;const V Upward=(V::UpVector*.88-Out*.47).GetSafeNormal();
    const V Lens=Captain.Lens->GetComponentLocation(),Away=Sight.GetSafeNormal2D(),Beside0(-Away.Y,Away.X,0);
    const auto &To=Drawing(((Action.Round%6)+6)%6),&From=Drawing(((Action.Round%6)+5)%6);const double S=Gently(0,PictureTurn,Action.T);
    const Clay::Kit::FSkin Shine(Live,Clay::ESurf::Glow);Live.Set(V::ZeroVector);
    for(int I=0;I<Dots;++I)
    {
        auto In=[&](const FDot& D){return Mid+Across*(D.At.X*PictureWide)+Upward*(D.At.Y*PictureWide);};const double Off=S<=0||S>=1?S:Gently(.12*Luck(I,33),1-.12*Luck(I,34),S);
        V At=FMath::Lerp(In(From[I]),In(To[I]),Off)+Out*(FMath::Sin(PI*Off)*(Luck(I,31)-.5)*330)+V(FMath::Sin(Time*1.1+I)*3,FMath::Cos(Time*.9+I*2)*3,FMath::Sin(Time*1.3+I*.7)*4);C K=Clay::Mix(From[I].K,To[I].K,Off);
        // Off the mat row by row, and back onto it.
        const V Start=Pad+FRotator(0,Sea0,0).RotateVector(V((I%15-7)*20.,(I/15-7)*20.,6)),High=Start+V(0,0,420);
        if(const double Rise=Gently(I%15*.09,3.6+I%15*.09,T);Rise<1){At=Rise<.4?FMath::Lerp(Start,High,Gently(0,.4,Rise)):FMath::Lerp(High,At,Gently(.4,1,Rise));K=Clay::Mix(0xf4fbff,K,Rise);}
        if(Home>=0){const double Fall=Gently(I%15*.12,5.4+I%15*.12,Home);if(Fall>.995)continue;At=Fall<.6?FMath::Lerp(At,High,Gently(0,.6,Fall)):FMath::Lerp(High,Start,Gently(.6,1,Fall));K=Clay::Mix(K,0xf4fbff,Fall);}
        const double Beat=Calm?1:.88+.12*FMath::Sin(Time*3.1+I*1.7);const double Dim=FMath::Clamp((At.Z-Pad.Z)/700.,.10,1.);Clay::Kit::Spark(Live,At,8,Clay::Mix(K,0xffffff,.45));Glimmer(At,52,K,.80*Beat*Dim);
        // Its image on the water lies where the eye would meet it, long and trembling.
        if(Lens.Z>Water+50){const V Under(At.X,At.Y,2*Water-At.Z),W=FMath::Lerp(Lens,Under,(Lens.Z-Water)/FMath::Max(1.,Lens.Z-Under.Z));if(Coast(0,P(W.X,W.Y)/Unit)<-.3)Glimmer(V(W.X+FMath::Sin(Time*2.3+I)*9,W.Y+FMath::Cos(Time*1.9+I)*9,Water+6),Beside0*34,Away*(125+34*FMath::Sin(Time*1.7+I*1.3)),K,.30*Beat*Dim);}
    }
}
