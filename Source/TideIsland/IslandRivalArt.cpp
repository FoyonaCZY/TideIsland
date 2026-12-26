#include "IslandRival.h"
#include "IslandBuildProps.h"
#include "IslandPose.h"
#include "IslandRiders.h"
#include "IslandVisitors.h"

// 金沙湾 as geometry: everything the money of Mr Qiao can buy, side by side. Local -X looks out to sea, so from there Y runs from
// left to right. M_Rival (Scripts/Materials/rival.py) paints it. It is M_Clay with a veil of haze, and with one more thing: the
// wind weight of a Glow surface says how it plays, whole number for the programme and fraction for the place in it (Steady to Wink below),
// and the wind weight of Glass counts the rooms along a facade, so that the lit rooms stay behind their own balconies.
namespace Tide::Clay::GoldBay
{
using namespace Kit;
constexpr C Gold=0xffc638,Honey=0xf2a52b,Dune=0xf7e2b0,Rose=0xff8fb8,Violet=0x9a7bf0,Grape=0x6f5bd6,Navy=0x24508c,Aqua=0x7fdce8,Lime=0x9bdc5a,Pearl=0xf1f4f5,Fleece=0xfbfbf8;
constexpr int Steady=0,Swell=1,Rainbow=2,Chase=3,Screen=4,Wink=5;  // programmes of a light
constexpr C Clubs[][2]={{Coral,White},{Yellow,White},{Teal,White},{Rose,White},{Azure,White},{0xff9d3d,White}};

// ---------------------------------------------------------------- where things are

FTransform Frame(){return FTransform(FRotator(0,150,0),V(-56000,52000,0));}
double Edge(double Y){return 400-2600*FMath::Square(FMath::Clamp(Y,-12500.,12500.)/12000.);}
double Walk(double Y){return Edge(Y)+2700;}
double WheelX(){return Walk(WheelY)-420;}
static bool Clear(double X,double Y)                            // room for a sunshade: not on the lanes, the pier, in front of the stage or under the wheel
{
    if(FMath::Abs(Y-5300)<620||FMath::Abs(Y+1200)<1750||FMath::Abs(FMath::Fmod(Y+30000,2900)-1450)<190)return false;
    return !(FMath::Abs(Y-WheelY)<1750&&X>Edge(Y)+1650);
}

// ---------------------------------------------------------------- pieces of walls

// A quad with a normal per side. A and B are its lower edge, D stands above B and E above A.
static void Panel(Batch& M,V A,V B,V D,V E,V NA,V NB,C Low,C High,double SA=0,double SB=0)
{
    if(V::DotProduct(V::CrossProduct(B-A,D-A)+V::CrossProduct(D-A,E-A),NA+NB)<0){Swap(A,B);Swap(E,D);Swap(NA,NB);Swap(SA,SB);}
    const double Old=M.Sway;if(SA>0)M.Sway=SA;const int I=M.Vertex(A,NA,Low);if(SA>0)M.Sway=SB;M.Vertex(B,NB,Low);M.Vertex(D,NB,High);if(SA>0)M.Sway=SA;M.Vertex(E,NA,High);M.Sway=Old;
    M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);
}
static void Glow(Batch& M,V A,V B,V D,V E,V N,C K,int Play,double From,double To)   // a lit panel, the programme runs along it
{
    const double Old=M.Sway;const ESurf Was=M.Surf;M.Surf=ESurf::Glow;auto Phase=[&](double T){return Play+FMath::Clamp(FMath::Frac(T),.001,.998);};
    if(V::DotProduct(V::CrossProduct(B-A,D-A),N)<0){Swap(A,B);Swap(E,D);Swap(From,To);}
    const C Foot=Play%10==Screen?0x000000:K;                    // a picture wants to know its height
    M.Sway=Phase(From);const int I=M.Vertex(A,N,Foot);M.Sway=Phase(To);M.Vertex(B,N,Foot);M.Vertex(D,N,K);M.Sway=Phase(From);M.Vertex(E,N,K);
    M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);M.Sway=Old;M.Surf=Was;
}
static void Tube(Batch& M,TArrayView<const V> Way,double R,C K,int Play,double Turns=1)   // neon
{
    const double Old=M.Sway;const ESurf Was=M.Surf;M.Surf=ESurf::Glow;
    for(int I=0;I+1<Way.Num();++I){M.Sway=Play+FMath::Clamp(FMath::Frac(double(I)/Way.Num()*Turns),.001,.998);Rod(M,Way[I],Way[I+1],R,K,4);}
    M.Sway=Old;M.Surf=Was;
}
// Storeys on top of each other. Plan gives corner K of a storey on the way up (T 0..1), Lip how far its balcony stands out there and
// Skin what is between K and K+1: 0 wall, 1 wall with a window, 2 glass from floor to ceiling.
struct FBlock
{
    int Floors=12,Around=24,Fins=2,Bay=2,Play=Swell,Seed=1;double High=300,First=0,Band=24;   // Bay: segments per room
    C Wall=White,Slab=White,Rail=0xc4e6ee,Deck=0xead9ba,Fin=White,Led=0,Top=0xdde2e4,Clear=Pane;
    bool Rich=true;                                             // towels, plants and people on the balconies
};
static void Storeys(Batch& M,const FBlock& B,TFunctionRef<P(int,double)> Plan,TFunctionRef<double(int,double)> Lip,TFunctionRef<int(int,int)> Skin)
{
    const int N=B.Around;TArray<P> Q;TArray<V> Out;TArray<double> L;Q.SetNum(N);Out.SetNum(N);L.SetNum(N);constexpr C Dyes[]={Coral,Yellow,Teal,Azure,Rose,White};const V Up=V::UpVector;
    for(int F=0;F<=B.Floors;++F)
    {
        const double T=double(F)/B.Floors,Z=B.First+F*B.High;double Area=0;
        for(int K=0;K<N;++K)Q[K]=Plan(K,T);
        for(int K=0;K<N;++K)Area+=P::CrossProduct(Q[K],Q[(K+1)%N]);
        for(int K=0;K<N;++K){const P D=(Q[(K+1)%N]-Q[(K+N-1)%N]).GetSafeNormal()*(Area>0?1.:-1.);Out[K]=V(D.Y,-D.X,0);L[K]=Lip(K,T);}
        auto In=[&](int K,double H){return V(Q[K].X,Q[K].Y,Z+H);};auto Rim0=[&](int K,double H,double More=0){return V(Q[K].X,Q[K].Y,Z+H)+Out[K]*(L[K]+More);};
        const bool Last=F==B.Floors;
        for(int K=0;K<N;++K)
        {
            const int J=(K+1)%N;const V &A=Out[K],&E=Out[J];const bool Balcony=L[K]>60&&L[J]>60;
            {
                const FSkin Shell(M,ESurf::Paint);
                Panel(M,Rim0(K,0),Rim0(J,0),Rim0(J,B.Band),Rim0(K,B.Band),A,E,Shade(B.Slab,.95),B.Slab);
                if(L[K]+L[J]>24)
                {
                    Panel(M,In(K,0),In(J,0),Rim0(J,0),Rim0(K,0),-Up,-Up,Shade(B.Slab,.82),Shade(B.Slab,.90));
                    if(!Last)Panel(M,In(K,B.Band),In(J,B.Band),Rim0(J,B.Band),Rim0(K,B.Band),Up,Up,B.Deck,B.Deck);
                }
                if(Last)
                {
                    // Parapet around the roof.
                    Panel(M,Rim0(K,B.Band),Rim0(J,B.Band),Rim0(J,B.Band+66),Rim0(K,B.Band+66),A,E,B.Slab,B.Slab);Panel(M,Rim0(K,B.Band+66,-22),Rim0(J,B.Band+66,-22),Rim0(J,B.Band+66),Rim0(K,B.Band+66),Up,Up,B.Slab,B.Slab);
                    Panel(M,Rim0(K,B.Band,-22),Rim0(J,B.Band,-22),Rim0(J,B.Band+66,-22),Rim0(K,B.Band+66,-22),-A,-E,Shade(B.Slab,.85),B.Slab);
                }
            }
            if(B.Led)Glow(M,Rim0(K,Last?B.Band+44:-3,3),Rim0(J,Last?B.Band+44:-3,3),Rim0(J,Last?B.Band+58:8,3),Rim0(K,Last?B.Band+58:8,3),A,B.Led,B.Play,T*1.7+K*.012,T*1.7+(K+1)*.012);
            if(Last)continue;
            const int What=Skin(K,F);const double H0=B.Band,H1=B.High;
            // Rooms are counted to the left of whoever looks at the wall, as the shader does it.
            const bool Left=P::DotProduct(Q[J]-Q[K],P(-A.Y,A.X))>0;const double Room=1+B.Seed%31*61+K/B.Bay,U0=double(K%B.Bay)/B.Bay,U1=double(K%B.Bay+1)/B.Bay;auto Along=[&](double U){return Room+FMath::Clamp(Left?U:1.-U,.002,.998);};
            if(What<2){const FSkin Shell(M,ESurf::Paint);Panel(M,In(K,H0),In(J,H0),In(J,H1),In(K,H1),A,E,B.Wall,B.Wall);}
            else {const FSkin See(M,ESurf::Glass);Panel(M,In(K,H0),In(J,H0),In(J,H1),In(K,H1),A,E,B.Clear,B.Clear,Along(U0),Along(U1));}
            if(What==1){const FSkin See(M,ESurf::Glass);const V A0=FMath::Lerp(In(K,B.High*.32),In(J,B.High*.32),.17)+A*2.5,B0=FMath::Lerp(In(K,B.High*.32),In(J,B.High*.32),.83)+E*2.5,H=Up*B.High*.52;Panel(M,A0,B0,B0+H,A0+H,A,E,B.Clear,B.Clear,Along(FMath::Lerp(U0,U1,.17)),Along(FMath::Lerp(U0,U1,.83)));}
            if(!Balcony)continue;
            {const FSkin Shell(M,ESurf::Plastic);Panel(M,Rim0(K,H0,-4),Rim0(J,H0,-4),Rim0(J,H0+88,-4),Rim0(K,H0+88,-4),A,E,Shade(B.Rail,.93),B.Rail);Panel(M,Rim0(K,H0+88,-1),Rim0(J,H0+88,-1),Rim0(J,H0+97,-1),Rim0(K,H0+97,-1),A,E,White,White);}
            if(B.Fins&&K%B.Fins==0)
            {
                const FSkin Shell(M,ESurf::Paint);const V Side0(-A.Y,A.X,0),W=Side0*7;Panel(M,In(K,H0)-W,Rim0(K,H0)-W,Rim0(K,H1)-W,In(K,H1)-W,-Side0,-Side0,B.Fin,B.Fin);Panel(M,In(K,H0)+W,Rim0(K,H0)+W,Rim0(K,H1)+W,In(K,H1)+W,Side0,Side0,B.Fin,B.Fin);Panel(M,Rim0(K,H0)-W,Rim0(K,H0)+W,Rim0(K,H1)+W,Rim0(K,H1)-W,A,A,B.Fin,B.Fin);
            }
            if(!B.Rich)continue;
            const double Dice=Noise(K,F,B.Seed),Where=.2+.5*Noise(K,F,B.Seed+5);const V Foot=FMath::Lerp(In(K,H0),In(J,H0),Where)+A*L[K]*.5;const C Dye=Dyes[int(Noise(F,K,B.Seed+9)*5.99)];
            if(Dice<.15){const FSkin Cloth0(M,ESurf::Cloth);const V T0=FMath::Lerp(Rim0(K,H0+93,2),Rim0(J,H0+93,2),Where),T1=FMath::Lerp(Rim0(K,H0+93,2),Rim0(J,H0+93,2),FMath::Min(1.,Where+.24)),D(0,0,-62);Panel(M,T0+D,T1+D,T1,T0,A,E,Shade(Dye,.94),Dye);}   // a beach towel dries on the rail
            else if(Dice<.24){const FSkin Leaf0(M,ESurf::Leaf);M.Oval(Foot+V(0,0,86),V(30,30,46),0x6fae4c,6,4,.1);}
            else if(Dice<.33)
            {
                // Somebody looks out to sea.
                const FSkin Shell(M,ESurf::Cloth);const V Stand=FMath::Lerp(In(K,H0),In(J,H0),Where)+A*(L[K]-34);M.Oval(Stand+V(0,0,92),V(20,24,44),Dye,6,4);const FSkin Face0(M,ESurf::Skin);M.Oval(Stand+V(0,0,158),V(25,25,27),0xf2c39c,7,5);M.Oval(Stand+V(6,0,168),V(26,27,23),0x4a342a,6,4);
            }
        }
        if(Last)
        {
            const FSkin Flat0(M,ESurf::Concrete);V Mid=V::ZeroVector;for(int K=0;K<N;++K)Mid+=Rim0(K,B.Band+2);Mid/=N;const int I=M.Vertex(Mid,Up,B.Top);for(int K=0;K<N;++K)M.Vertex(Rim0(K,B.Band+2,-20),Up,B.Top);
            for(int K=0;K<N;++K){const int X=I+1+K,Y=I+1+(K+1)%N;if(Area>0)M.TriangleIndex(I,X,Y);else M.TriangleIndex(I,Y,X);}
        }
    }
}
struct FBox4                                                     // a plan with four straight sides: Front segments face the sea, Side segments the ends
{
    double Wide,Deep;int Front,Side;
    int Num()const{return 2*(Front+Side);}
    P At(int K)const
    {
        const double W=Wide*.5,D=Deep*.5;if(K<Front)return P(-D,-W+Wide*K/Front);K-=Front;if(K<Side)return P(-D+Deep*K/Side,W);K-=Side;if(K<Front)return P(D,W-Wide*K/Front);K-=Front;return P(D-Deep*K/Side,-W);
    }
    bool Sea(int K)const{return K<Front;}                       // segment K looks at the sea
    bool End(int K)const{return (K>=Front&&K<Front+Side)||K>=2*Front+Side;}
};
// The usual hotel: balconies to the sea, windows at the ends.
static void Slab0(Batch& M,FBlock B,const FBox4& Plan,double Lip,TFunctionRef<double(double,double)> Push)
{
    B.Around=Plan.Num();
    Storeys(M,B,[&](int K,double T){P Q=Plan.At(K);if(K<=Plan.Front)Q.X-=Push(double(K)/Plan.Front*2-1,T);return Q;},[&](int K,double){return K<=Plan.Front?Lip:9.;},[&](int K,int){return Plan.Sea(K)?2:Plan.End(K)?1:0;});
}
static double Flat(double,double){return 0;}
static void Put(Batch& M,V At,double Yaw,double Soft0,TFunctionRef<void(Batch&)> Draw)   // draws a thing on its own, with its own contact shade, and stands it there
{
    Batch X;X.SeasonId=M.SeasonId;X.Plain=M.Plain;Draw(X);if(Soft0>0)X.Occlude(Soft0,-1.e5);M.Append(X,FTransform(FRotator(0,Yaw,0),At));
}
// The sign of the house: a golden scallop. Stands on At, faces local -X.
static void Scallop(Batch& M,V At,double R,int Play=Steady,bool Lit=false)
{
    constexpr int Ribs=9;const double Half=.150;
    for(int I=0;I<Ribs;++I)
    {
        const double A=PI*.5+(I-(Ribs-1)*.5)*.292,Long=R*(1.-.018*FMath::Square(I-(Ribs-1)*.5));const V D(0,-FMath::Cos(A),FMath::Sin(A));const C K=I%2?Honey:Gold;
        {const FSkin Shell(M,ESurf::Plastic);Worm(M,{{At+D*R*.10,R*.035,K},{At+D*Long*.42,R*Half*.52,K},{At+D*Long*.80,R*Half*.94,K},{At+D*Long*.95,R*Half*.78,Shade(K,1.12)},{At+D*Long*1.03,R*Half*.10,Shade(K,1.2)}},8,V(.62,1,1));}
        if(Lit){const double Old=M.Sway;const FSkin Shine(M,ESurf::Glow);M.Sway=Play+.05+.9*I/Ribs;const V O=At-V(R*Half*.66,0,0);Rod(M,O+D*Long*.30,O+D*Long*.90,R*.016,0xfff0c0,4);M.Sway=Old;}
    }
    const FSkin Shell(M,ESurf::Plastic);Soft(M,At+V(0,0,R*.07),V(R*.16,R*.52,R*.16),Honey,FRotator::ZeroRotator,R*.03);
}
static void Mast(Batch& M,V At,double High,double R,C K,C Lamp0){{const FSkin Shell(M,ESurf::Plastic);Rod(M,At,At+V(0,0,High),R,K,6,R*.45);}const FSkin Shine(M,ESurf::Glow,Wink+.3);Spark(M,At+V(0,0,High+R),R*2.2,Lamp0);}
static void Flag(Batch& M,V At,double High,double Size,C K){{const FSkin Shell(M,ESurf::Plastic);Rod(M,At,At+V(0,0,High),5,White,5);}const FSkin Cloth0(M,ESurf::Cloth);const V Q=At+V(0,0,High-6);Flap(M,Q,Q+V(18,Size,-Size*.06),Q+V(18,Size,-Size*.62),Q-V(0,0,Size*.56),K,.25,.9);}

// ---------------------------------------------------------------- the ground

void Land(Batch& M,int Term)
{
    const C Lawn=Term==2?0xb4b255:Term==3?0xd9e2dd:0x84bd55,Wood0=Term==2?0xb08f48:Term==3?0xc9d6d3:0x5f9f55;
    auto Strip=[&](ESurf What,TFunctionRef<V(double)> A,TFunctionRef<V(double)> B,C KA,C KB,double Y0,double Y1,int N)
    {
        const FSkin Skin(M,What);const int I=M.Pos.Num();
        for(int J=0;J<=N;++J){const double Y=FMath::Lerp(Y0,Y1,double(J)/N);const V P0=A(Y),P1=B(Y),D=(P1-P0).GetSafeNormal(),Up(-D.Z,0,D.X);M.Vertex(P0,Up,KA);M.Vertex(P1,Up,KB);}
        for(int J=0;J<N;++J){const int Q=I+J*2;M.TriangleIndex(Q,Q+1,Q+3);M.TriangleIndex(Q,Q+3,Q+2);}
    };
    constexpr double Far=12500;constexpr int N=84;
    auto Sea=[](double Off,double Z){return [Off,Z](double Y){return V(Edge(Y)+Off,Y,Z);};};
    Strip(ESurf::Soil,Sea(-900,-150),Sea(40,4),0xd9c08f,0xe6cd9c,-Far,Far,N);Strip(ESurf::Soil,Sea(40,4),Sea(760,40),0xf0dcae,0xfdf0cc,-Far,Far,N);
    Strip(ESurf::Soil,Sea(760,40),Sea(2700,86),0xfdf0cc,0xfff3d6,-Far,Far,N);Strip(ESurf::Concrete,[](double Y){return V(Walk(Y),Y,40);},[](double Y){return V(Walk(Y)+4,Y,Alley+14);},0xe8d6b2,Pearl,-Far,Far,N);
    // Promenade: a red carpet between pale bands, then the gardens.
    auto Inland=[](double Off,double Z){return [Off,Z](double Y){return V(Walk(Y)+Off,Y,Z);};};
    Strip(ESurf::Concrete,Inland(4,Alley+14),Inland(120,Alley+14),Pearl,Pearl,-Far,Far,N);Strip(ESurf::Concrete,Inland(120,Alley),Inland(330,Alley),0xe9dfcb,0xe9dfcb,-Far,Far,N);
    Strip(ESurf::Concrete,Inland(330,Alley+2),Inland(620,Alley+2),0xe88a6e,0xe88a6e,-Far,Far,N);Strip(ESurf::Concrete,Inland(620,Alley),Inland(980,Alley),0xe9dfcb,0xe9dfcb,-Far,Far,N);
    Strip(ESurf::Soil,Inland(980,Alley),[](double Y){return V(12500,Y,Alley+60);},Lawn,Lawn,-21500,22500,60);Strip(ESurf::Soil,[](double Y){return V(12500,Y,Alley+60);},[](double Y){return V(26000,Y,Alley);},Lawn,Wood0,-21500,22500,30);
    // Quays on both sides: liners to the right, yachts to the left.
    {const FSkin Slab1(M,ESurf::Concrete);RoundBox(M,V(-2650,12300,-260),V(6000,22500,Alley+6),60,8,0xb4bec2,0xdbe0e0,3);RoundBox(M,V(-2350,-21500,-260),V(6000,-12300,Alley+6),60,8,0xb4bec2,0xe3ddcf,3);}
    // Hills behind it all.
    const FSkin Green0(M,ESurf::Soil);struct FHill {V At,Size;};static const FHill Hills[]={{V(20500,-15500,-300),V(5400,6400,3700)},{V(22500,-6000,-600),V(5600,7000,4600)},{V(22000,4800,-500),V(5400,6400,3900)},{V(18600,13400,-300),V(4900,5800,5700)},{V(20000,21500,-400),V(5000,6000,3300)},{V(17000,-22500,-400),V(4600,5400,2700)}};
    int I=0;for(const auto& X:Hills){M.TileSeed=11+I;M.Oval(X.At,X.Size,Mix(Wood0,Lawn,.12+.3*Noise(I++,3,71)),26,12,.07);}
    // Rocks where the bay ends.
    const FSkin Stone0(M,ESurf::Stone);for(int J=0;J<16;++J){const double E=J%2?1:-1,Y=E*(12100+Noise(J,1,8)*700);M.TileSeed=J*5+3;M.Oval(V(Edge(Y)-200+Noise(J,2,8)*1500,Y,-20),V(150+Noise(J,3,8)*190,150+Noise(J,4,8)*180,110+Noise(J,5,8)*150),0xb0a898,9,6,.22);}
}

// ---------------------------------------------------------------- the town behind it

void City(Batch& M)
{
    constexpr C Coats0[]={0xf2f5f6,0xd5e4ec,0xf1e2cd,0xbcd3e0,0xe3e9ea,0xf0cdbf};
    for(int I=0;I<38;++I)
    {
        const double Y=-18500+I*1000+(Noise(I,4,5)-.5)*700,X=10600+Noise(I,7,5)*3600,Rise=FMath::Exp(-FMath::Square((Y-1500)/9000)),Gap=1.-.55*FMath::Exp(-FMath::Square((Y+7600)/1500));   // low behind the wheel, so that it stands against the sky
        FBlock B;B.High=450;B.Floors=FMath::Max(4,int((2300+Rise*4300*(.45+.55*Noise(I,5,5)))*Gap/450));B.Wall=Coats0[I%6];B.Slab=Shade(B.Wall,1.03);B.Rich=false;B.Fins=0;B.Seed=I;B.Clear=I%3?0x8fc4da:0x7fb2d0;B.Band=40;
        const FBox4 Plan{900+Noise(I,6,5)*600,800+Noise(I,8,5)*300,4,2};const int Look=I%4;B.Around=Plan.Num();
        const FSpot Spot(M,V(X,Y,Alley));Storeys(M,B,[&](int K,double T){return Plan.At(K)*(Look==3&&T>.7?.72:1.);},[](int,double){return 9.;},[&](int K,int F){return Look==0?2:Look==1?1:(K+(Look==2?F:0))%2?2:0;});
        if(I%5==2)Mast(M,V(0,0,B.Floors*B.High+60),900,16,White,0xff5b4a);
    }
}

// ---------------------------------------------------------------- hotels

static void RoofPool(Batch& M,double Z,double Wide,double Deep,int Seed)
{
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-Deep*.32,-Wide*.32,Z),V(Deep*.12,Wide*.32,Z+30),60,5,White,White,4);}{const FSkin Wet(M,ESurf::Glow,Steady);RoundBox(M,V(-Deep*.32+16,-Wide*.32+16,Z+2),V(Deep*.12-16,Wide*.32-16,Z+33),50,2,0x3fc6da,0x46cfe0,4);}
    for(int I=0;I<6;++I){const FSpot Spot(M,V(-Deep*.36,(I-2.5)*Wide*.12,Z));Parasol(M,V::ZeroVector,92,190,Clubs[(I+Seed)%6][0],White);}
}
void Hotels(Batch& M)
{
    // Wave: every storey swings out a little further than the one below.
    Put(M,V(5600,-10900,Alley),0,.6,[](Batch& X)
    {
        FBlock B;B.Floors=21;B.First=600;B.Rail=0xaee3dc;B.Seed=11;B.Led=0x5fe6d6;B.Play=Swell;const FBox4 Plan{2300,1050,16,3};
        {const FSkin Shell(X,ESurf::Paint);RoundBox(X,V(-700,-1300,0),V(700,1300,600),160,10,White,White,5);}{const FSkin See(X,ESurf::Glass);Loop(X,V(-700,-1300,90),V(700,1300,500),160,4,2,Pane,Pane);}
        Slab0(X,B,Plan,150,[](double U,double T){return 105*FMath::Sin(T*13+U*2.4)+60;});RoofPool(X,600+21*300+26,2300,1050,1);
    });
    // Drum with a line of light that winds up around it.
    Put(M,V(5100,-14300,Alley),0,.6,[](Batch& X)
    {
        FBlock B;B.Floors=16;B.Around=40;B.First=300;B.Rail=0xffb8a4;B.Fins=4;B.Seed=23;const double R=820;{const FSkin Shell(X,ESurf::Paint);Lathe(X,V::ZeroVector,{{960,0,White},{960,300,White},{0,300,White}},36);}
        Storeys(X,B,[&](int K,double){const double A=K*2*PI/40;return P(FMath::Cos(A),FMath::Sin(A))*R;},[](int,double){return 115.;},[](int,int){return 2;});
        TArray<V> Way;for(int I=0;I<=150;++I){const double T=I/150.;Way.Add(Rad(PI+T*2*PI*4,R+128,320+T*16*300));}Tube(X,Way,17,0xff7a5c,Chase,6);
        {const FSkin Shell(X,ESurf::Paint);Lathe(X,V(0,0,300+16*300+20),{{560,0,White},{560,190,White},{640,196,White},{640,230,White},{420,300,Coral},{0,520,Coral}},30);}Mast(X,V(0,0,5600),700,14,White,0xff5b4a);
    });
    // Two towers that carry a garden between them.
    Put(M,V(6700,-4700,Alley),0,.6,[](Batch& X)
    {
        for(double E:{-1.,1.}){FBlock B;B.Floors=20;B.First=300;B.Rail=0xf9e3a4;B.Seed=E<0?31:37;B.Led=0xffd77a;B.Play=Swell;const FBox4 Plan{1400,1100,10,3};const FSpot Spot(X,V(0,E*1080,0),E*-7);{const FSkin Shell(X,ESurf::Paint);RoundBox(X,V(-640,-780,0),V(640,780,300),90,8,White,White,4);}Slab0(X,B,Plan,140,[E](double U,double T){return 260*FMath::Square(1-T)*(1-U*U);});}
        const double Z=6350;{const FSkin Shell(X,ESurf::Paint);RoundBox(X,V(-860,-2750,Z),V(700,2350,Z+210),760,40,Pearl,0xe6d9bd,9);}{const FSkin Wet(X,ESurf::Glow,Steady);RoundBox(X,V(-800,-2200,Z+150),V(-420,1500,Z+222),170,2,0x3fc6da,0x46cfe0,6);}
        const double Old=X.Sway;X.Sway=Rainbow+.4;{const FSkin Shine(X,ESurf::Glow,Rainbow+.4);Loop(X,V(-860,-2750,Z+20),V(700,2350,Z+44),760,6,1,0xffe2a0,0xffe2a0);}X.Sway=Old;
        for(int I=0;I<9;++I){const FSpot Spot(X,V(80+I%2*260,-2100+I*480,Z+206),I*50,1.);Palm(X,I);}for(int I=0;I<8;++I)Parasol(X,V(-240,-2150+I*470,Z+206),96,190,Clubs[I%6][0],White);
    });
    // Gate: a hole in the middle, because the dragon has to get to the sea. That is what the brochure says.
    Put(M,V(6200,7000,Alley),0,.6,[](Batch& X)
    {
        auto Bit=[&](double Y,double Wide,int From,int Floors,int Front,int Seed){FBlock B;B.Floors=Floors;B.First=From*300.;B.Rail=0xcfe0ff;B.Seed=Seed;B.Led=0x7fb2ff;B.Play=Swell;const FBox4 Plan{Wide,1000,Front,3};const FSpot Spot(X,V(0,Y,0));Slab0(X,B,Plan,130,&Flat);};
        Bit(0,3200,0,5,18,41);Bit(-1100,1000,5,9,6,42);Bit(1100,1000,5,9,6,43);Bit(0,3200,14,7,18,44);RoofPool(X,21*300+26,3200,1000,3);
        TArray<V> Way;const V Ring0[]={V(-650,-590,1540),V(-650,590,1540),V(-650,590,4170),V(-650,-590,4170),V(-650,-590,1540)};for(int I=0;I<4;++I)for(int J=0;J<14;++J)Way.Add(FMath::Lerp(Ring0[I],Ring0[I+1],J/14.));Way.Add(Ring0[4]);Tube(X,Way,20,0x8fd0ff,Chase,4);
        Scallop(X,V(-560,0,4420),620,Swell,true);
    });
    // Twist: each floor turned a few degrees.
    Put(M,V(5300,10900,Alley),0,.6,[](Batch& X)
    {
        FBlock B;B.Floors=24;B.Around=36;B.Fins=3;B.Rail=0xe3d4ff;B.Seed=53;B.Led=0xc49bff;B.Play=Rainbow;auto Pw=[](double Q){return FMath::Sign(Q)*FMath::Pow(FMath::Abs(Q),.62);};
        Storeys(X,B,[&](int K,double T){const double A=K*2*PI/36;return P(Pw(FMath::Cos(A)),Pw(FMath::Sin(A))).GetRotated(T*95)*(720-T*90);},[](int,double){return 110.;},[](int,int){return 2;});
        Mast(X,V(0,0,7300),1100,18,White,0xff5b4a);{const FSkin Shell(X,ESurf::Metal);Lathe(X,V(0,0,7240),{{420,0,Gold},{300,160,Gold},{60,420,Honey},{0,440,Honey}},20);}
    });
    // Steps, all in pink, a garden on every one.
    Put(M,V(4200,14200,Alley),0,.6,[](Batch& X)
    {
        double Z=0;for(int S=0;S<4;++S){FBlock B;B.Floors=3+S%2;B.First=Z;B.Wall=0xffb9c8;B.Slab=S%2?C(0xffd3dc):C(White);B.Fin=0xffb9c8;B.Rail=0xffe3ea;B.Seed=61+S;B.Led=0xff86b0;const FBox4 Plan{3300-S*720.,1500-S*250.,18-S*4,4};const FSpot Spot(X,V(S*110.,0,0));Slab0(X,B,Plan,120,&Flat);Z+=B.Floors*300;
            for(double E:{-1.,1.})for(int I=0;I<2;++I){const FSpot Tree0(X,V(-500+S*60,E*(1500-S*360.-I*210),Z+26),I*70+S*40,.8);Palm(X,I+S);}}
        Mast(X,V(330,0,Z),900,14,White,0xff5b4a);
    });
    // Observation needle.
    Put(M,V(9200,-1900,Alley),0,.5,[](Batch& X)
    {
        {const FSkin Shell(X,ESurf::Paint);Lathe(X,V::ZeroVector,{{520,0,White},{230,700,White},{170,4200,Pearl},{150,7600,Pearl},{620,8050,White},{700,8130,White}},24);Lathe(X,V::ZeroVector,{{700,8420,White},{660,8500,White},{300,8720,Coral},{110,8860,White},{60,9600,White},{0,9620,White}},24);Lathe(X,V(0,0,6400),{{150,0,White},{430,120,White},{430,300,White},{150,380,White}},22);}
        {const FSkin See(X,ESurf::Glass);Lathe(X,V::ZeroVector,{{700,8130,Pane},{760,8280,Pane},{700,8420,Pane}},24);Lathe(X,V(0,0,6400),{{434,140,Pane},{434,280,Pane}},22);}
        TArray<V> Way;for(int I=0;I<=40;++I)Way.Add(Rad(I*2*PI/40,772,8280));Tube(X,Way,26,0xff9a5a,Rainbow,1);for(int J=0;J<4;++J){TArray<V> Line0;for(int I=0;I<=26;++I){const double T=I/26.;Line0.Add(Rad(PI+J*PI*.5+.4,FMath::Lerp(232.,158.,T),760+T*5500));}Tube(X,Line0,11,0xffd18a,Chase,3);}
        Mast(X,V(0,0,9600),900,16,White,0xff5b4a);
    });
    // In front: a crescent around a lagoon of pools.
    Put(M,V(3900,-4600,Alley),0,.6,[](Batch& X)
    {
        FBlock B;B.Floors=7;B.First=0;B.Around=52;B.Rail=0xffe08a;B.Seed=71;B.Led=0xffc860;constexpr double W=3900,Deep=760;auto Bow=[](double U){return 1000*(1-U*U);};
        Storeys(X,B,[&](int K,double){if(K<24){const double U=K/24.*2-1;return P(-Deep*.5+Bow(U)-500,U*W*.5);}if(K<26)return P(-Deep*.5-500+Deep*(K-24)/2.,W*.5);if(K<50){const double U=1-(K-26)/24.*2;return P(Deep*.5+Bow(U)-500,U*W*.5);}return P(Deep*.5-500-Deep*(K-50)/2.,-W*.5);},[](int K,double){return K<=24?140.:9.;},[](int K,int){return K<24?2:K<26||K>=50?1:0;});
        {const FSkin Shell(X,ESurf::Plastic);RoundBox(X,V(-1150,-1150,0),V(150,1150,36),420,5,White,White,7);}{const FSkin Wet(X,ESurf::Glow,Steady);RoundBox(X,V(-1120,-1120,2),V(120,1120,40),400,2,0x3fc6da,0x4bd6e6,7);}
        for(int I=0;I<9;++I){const double A=PI*.5+I*PI/8;const FSpot Spot(X,V(-500+FMath::Cos(A)*900,FMath::Sin(A)*1420,0),I*40,.95);Palm(X,I);}
    });
    // A theatre under a golden shell.
    Put(M,V(4500,-1200,Alley),0,.6,[](Batch& X)
    {
        {const FSkin Shell(X,ESurf::Paint);RoundBox(X,V(-620,-1500,0),V(700,1500,760),420,14,White,White,8);RoundBox(X,V(-680,-1560,740),V(740,1560,840),440,14,Gold,Pearl,8);}{const FSkin See(X,ESurf::Glass);Loop(X,V(-620,-1500,90),V(700,1500,620),420,5,2,0xffd9a0,Pane);}
        {const FSkin Shell(X,ESurf::Paint);for(int I=0;I<13;++I){const double Y=-1080+I*180;Soft(X,V(-660,Y,370),{46,34,740},White,FRotator::ZeroRotator,6);}}
        Scallop(X,V(-120,0,800),1750,Rainbow,true);TArray<V> Way;for(int I=0;I<=44;++I)Way.Add(V(-690,-1500+I*3000/44.,790));Tube(X,Way,16,0xffe08a,Chase,5);
    });
    // Beach club, all terraces.
    Put(M,V(3800,3100,Alley),0,.6,[](Batch& X)
    {
        double Z=0;for(int S=0;S<3;++S){FBlock B;B.Floors=2-(S==2);B.First=Z;B.Slab=White;B.Rail=S%2?0xff9c86:0xffc7ba;B.Seed=81+S;B.Led=0xff8f78;const FBox4 Plan{3300-S*700.,1500-S*330.,18-S*4,4};const FSpot Spot(X,V(S*150.,S*160.,0));Slab0(X,B,Plan,150,&Flat);Z+=B.Floors*300;}
        for(int I=0;I<7;++I)Parasol(X,V(-560,-1400+I*150,626),88,185,Clubs[I%6][0],White);{const FSpot Spot(X,V(-420,900,626));RoofPool(X,0,1500,700,2);}
    });
    // Arcade at the foot of the wheel, all signs.
    Put(M,V(3350,-10600,Alley),0,.6,[](Batch& X)
    {
        {const FSkin Shell(X,ESurf::Paint);RoundBox(X,V(-520,-1700,0),V(560,1700,640),90,10,0x7a63d8,0xe6e0f6,4);}{const FSkin See(X,ESurf::Glass);const FFace F=SideOf(V(-520,-1700,0),V(560,1700,640),Front);for(int I=0;I<9;++I)Pillow(X,F,150+I*350,430+I*350,40,300,.5,3,8,I%2?C(0xffb36a):C(Pane),.1);}
        const FFace F=SideOf(V(-520,-1700,0),V(560,1700,640),Front);constexpr int Icons[]={20,21,13,1,11,3};constexpr C Dyes[]={Yellow,Rose,Aqua,Coral,Lime,0xffa24a};
        for(int I=0;I<6;++I){const double A=330+I*550.;{const FSkin Shell(X,ESurf::Plastic);Soft(X,F.At(A,500,18),{60,400,320},Shade(Dyes[I],.8),FRotator::ZeroRotator,16);}const FSkin Shine(X,ESurf::Glow,Wink+.12*I);SignIcon(X,F,A,500,52,250,Icons[I],Dyes[I]);}
        TArray<V> Way;for(int I=0;I<=60;++I)Way.Add(V(-540,-1700+I*3400/60.,648));Tube(X,Way,14,0xffe07a,Chase,8);
    });
}

// ---------------------------------------------------------------- the big wheel

void Rim(Batch& M)
{
    constexpr C Dyes[]={Coral,0xff9d3d,Yellow,Lime,Teal,Azure,Violet,Rose};const double R=WheelR;constexpr int N=52;auto On=[&](double A,double Q,double X){return V(X,FMath::Cos(A)*Q,FMath::Sin(A)*Q);};
    for(double E:{-1.,1.})
    {
        const double X=E*150;TArray<V> Ring0,Ring1;for(int I=0;I<=N;++I){Ring0.Add(On(I*2*PI/N,R,X));Ring1.Add(On(I*2*PI/N,R*.86,X));}
        {const FSkin Shell(M,ESurf::Plastic);Pipe(M,Ring0,34,White,6);Pipe(M,Ring1,20,White,5);for(int I=0;I<Gondolas;++I){const double A=I*2*PI/Gondolas;Rod(M,On(A,150,X*.9),On(A,R,X),13,White,4);}}
        TArray<V> Lit;for(int I=0;I<=N*2;++I)Lit.Add(On(I*PI/N,R+20,X+E*26));Tube(M,Lit,20,0xffffff,Rainbow,3);
        for(int I=0;I<Gondolas;++I){const double A=I*2*PI/Gondolas;TArray<V> Spoke;for(int J=0;J<=8;++J)Spoke.Add(On(A,360+J*(R*.86-380)/8,X*.93+E*20));Tube(M,Spoke,9,Dyes[I%8],Chase,1.4);}
    }
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<N;++I){const double A=I*2*PI/N;Rod(M,On(A,R,-150),On(A,R,150),14,White,4);if(I%2)Rod(M,On(A,R*.86,-150),On(A,R,150),9,White,4);else Rod(M,On(A,R*.86,150),On(A,R,-150),9,White,4);}
    for(double E:{-1.,1.}){const FSpot Hub(M,V(E*190,0,0),FRotator(E*90,0,0));Lathe(M,V::ZeroVector,{{290,-190,Coral},{290,0,Coral},{230,40,Yellow},{110,60,White},{0,66,White}},24);}
    const FSkin Shine(M,ESurf::Glow,Swell+.5);for(int I=0;I<16;++I)Spark(M,On(I*PI/8,262,-250),20,0xffe6a0);
}
void Gondola(Batch& M,C K)                                       // hangs from 0,0,0
{
    const FSkin Shell(M,ESurf::Plastic);Rod(M,V(-120,0,0),V(120,0,0),9,Ink,5);for(double X:{-96.,96.})Rod(M,V(X,0,0),V(X*.9,0,-92),7,White,5);
    RoundBox(M,V(-112,-112,-330),V(112,112,-236),70,14,K,K,5);RoundBox(M,V(-116,-116,-128),V(116,116,-92),74,14,K,White,5);{const FSkin See(M,ESurf::Glass);Loop(M,V(-108,-108,-236),V(108,108,-128),68,1,2,Pane,Pane);}
    for(int I=0;I<4;++I){const V D=Rad(PI*.25+I*PI*.5,136);Rod(M,V(D.X*.86,D.Y*.86,-240),V(D.X*.86,D.Y*.86,-120),6,White,4);}const FSkin Shine(M,ESurf::Glow,Steady);Lathe(M,V(0,0,-338),{{88,0,0xffe7b0},{0,-4,0xffe7b0}},12);
}
static void WheelStand(Batch& M)
{
    const V Hub(0,0,WheelZ-Alley);{const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})for(double S:{-1.,1.}){Rod(M,V(E*760,S*1300,-60),Hub+V(E*300,S*60,60),70,White,8,46);Rod(M,V(E*570,S*730,1180),V(E*570,-S*730,1180),26,White,6);}for(double E:{-1.,1.}){const FSpot Spot(M,Hub+V(E*330,0,0),FRotator(E*90,0,0));Lathe(M,V::ZeroVector,{{180,-60,Ink},{180,60,Ink},{0,70,Ink}},16);}}
    for(double E:{-1.,1.})for(double S:{-1.,1.}){TArray<V> Way;for(int I=0;I<=18;++I)Way.Add(FMath::Lerp(V(E*760-74,S*1300,0),Hub+V(E*300-60,S*60,60),I/18.));Tube(M,Way,13,0xff8ad0,Swell,1);}
    {const FSkin Slab1(M,ESurf::Concrete);RoundBox(M,V(-900,-1650,-140),V(900,1650,4),120,8,0xd6dcdc,0xeef0ee,4);}
    {const FSkin Shell(M,ESurf::Paint);RoundBox(M,V(-420,-330,4),V(420,330,250),60,8,White,Coral,4);}Soft(M,V(-460,0,284),{40,560,70},Yellow,FRotator::ZeroRotator,10);
}

// ---------------------------------------------------------------- tracks

void FTrack::Place(double S,V& Where,V& Ahead,V& Over)const
{
    const int N=At.Num();if(N<2)return;S=FMath::Fmod(FMath::Fmod(S,Long)+Long,Long);int A=0,B=N-1;while(B-A>1){const int C0=(A+B)/2;(Far[C0]<=S?A:B)=C0;}
    const double T=(S-Far[A])/FMath::Max(1.e-6,Far[B]-Far[A]);Where=FMath::Lerp(At[A],At[B],T);const V D0=At[A]-At[(A+N-2)%(N-1)],D1=At[B]-At[A],D2=At[(B+1)%(N-1)==0?1:(B+1)%N]-At[B];
    Ahead=FMath::Lerp((D0.GetSafeNormal()+D1.GetSafeNormal()).GetSafeNormal(),(D1.GetSafeNormal()+D2.GetSafeNormal()).GetSafeNormal(),T).GetSafeNormal();Over=FMath::Lerp(Up[A],Up[B],T).GetSafeNormal();
}
static void Measure(FTrack& T){T.Far.SetNum(T.At.Num());T.Far[0]=0;for(int I=1;I<T.At.Num();++I)T.Far[I]=T.Far[I-1]+V::Dist(T.At[I],T.At[I-1]);T.Long=T.Far.Last();}
const FTrack& Coaster()
{
    static const FTrack Way=[]
    {
        FTrack T;const V Mid(3900,-17600,Alley);auto Base0=[&](double A){return Mid+V(1750*FMath::Cos(A),2850*FMath::Sin(A)*(1+.12*FMath::Cos(2*A)),1000+820*FMath::Sin(2*A+.5)+330*FMath::Sin(3*A));};
        // A round trip over hills, and one loop on the side of the sea.
        constexpr int N=150;constexpr double LoopAt=PI*.98,R=1050;bool Done=false;double Shift=0;
        for(int I=0;I<=N;++I)
        {
            const double A=I*2*PI/N;V Q=Base0(A);const V Ahead=(Base0(A+.02)-Base0(A-.02)).GetSafeNormal(),Side0=V::CrossProduct(V::UpVector,Ahead).GetSafeNormal();const double Bank=.9*FMath::Clamp(FMath::Cos(A*2)*.4+.4,0.,1.);
            if(!Done&&A>=LoopAt)
            {
                Done=true;const V Fwd=V(Ahead.X,Ahead.Y,0).GetSafeNormal();
                for(int J=0;J<=34;++J){const double L=J*2*PI/34;const V O=Q+Fwd*(R*.86*FMath::Sin(L))+V(0,0,R*(1-FMath::Cos(L)))+Side0*(J/34.*300);T.At.Add(O);T.Up.Add((V::UpVector*FMath::Cos(L)-Fwd*FMath::Sin(L)).GetSafeNormal());}
                Shift=300;continue;
            }
            Shift*=.93;T.At.Add(Q+Side0*Shift);T.Up.Add((V::UpVector-Side0*Bank).GetSafeNormal());
        }
        T.At.Last()=T.At[0];T.Up.Last()=T.Up[0];Measure(T);return T;
    }();
    return Way;
}
const FTrack& Ropeway()
{
    static const FTrack Way=[]
    {
        FTrack T;const V Low(4300,9100,Alley+760),High(17200,13000,5760);const V Side0=V::CrossProduct(V::UpVector,(High-Low).GetSafeNormal()).GetSafeNormal()*210;
        auto Hang=[&](double S){return FMath::Lerp(Low,High,S)-V(0,0,520*4*S*(1-S)*.35)+V(0,0,120*FMath::Abs(FMath::Sin(S*PI*3)));};
        for(int I=0;I<=30;++I)T.At.Add(Hang(I/30.)+Side0);for(int I=1;I<6;++I){const double A=I*PI/6;T.At.Add(High+Side0*FMath::Cos(A)+(High-Low).GetSafeNormal2D()*210*FMath::Sin(A));}
        for(int I=30;I>=0;--I)T.At.Add(Hang(I/30.)-Side0);for(int I=1;I<=6;++I){const double A=PI+I*PI/6;T.At.Add(Low+Side0*FMath::Cos(A)+(High-Low).GetSafeNormal2D()*210*FMath::Sin(A));}
        T.Up.Init(V::UpVector,T.At.Num());Measure(T);return T;
    }();
    return Way;
}
static void Tracks(Batch& M)
{
    const auto& T=Coaster();
    {
        const FSkin Shell(M,ESurf::Plastic);TArray<V> Left0,Right0,Spine;for(int I=0;I<T.At.Num();++I){const V D=(T.At[FMath::Min(I+1,T.At.Num()-1)]-T.At[FMath::Max(0,I-1)]).GetSafeNormal(),S=V::CrossProduct(T.Up[I],D).GetSafeNormal();Left0.Add(T.At[I]-S*46);Right0.Add(T.At[I]+S*46);Spine.Add(T.At[I]-T.Up[I]*62);}
        Pipe(M,Left0,12,Coral,5);Pipe(M,Right0,12,Coral,5);Pipe(M,Spine,30,0xe8483c,6);for(int I=0;I<T.At.Num();I+=2)Rod(M,Left0[I],Right0[I],8,Coral,4);
        for(int I=3;I<T.At.Num();I+=6)if(T.Up[I].Z>.4&&T.At[I].Z>260){const V A=Spine[I]-V(0,0,24),B(A.X,A.Y,Alley-20);Rod(M,B,A,24,White,6,17);if(A.Z>1100){const V O(A.X+260,A.Y+90,Alley-20);Rod(M,O,FMath::Lerp(B,A,.82),17,White,5);}}
    }
    TArray<V> Lit;for(int I=0;I<T.At.Num();++I)Lit.Add(T.At[I]-T.Up[I]*96);Tube(M,Lit,10,0xffd070,Chase,14);
    // Up to the hill.
    const auto& W=Ropeway();const FSkin Shell(M,ESurf::Plastic);Pipe(M,W.At,8,Ink,4);
    for(double S:{.17,.33,.5,.67,.83}){const int I=int(S*30);const V A=(W.At[I]+W.At[W.At.Num()-7-I])*.5;const double Ground0=FMath::Max(Alley,5400-FVector2D::Distance(P(A.X,A.Y),P(18600,13400))*.98);Rod(M,V(A.X,A.Y,Ground0-300),A-V(0,0,20),44,White,7,30);const V D=(W.At[I]-A).GetSafeNormal()*270;Soft(M,A-V(0,0,10),{70,520,40},Coral,FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))-90,0),10);}
    {const FSpot Low0(M,V(4300,9100,Alley),17);RoundBox(M,V(-420,-430,0),V(420,430,560),80,10,White,White,4);RoundBox(M,V(-520,-520,840),V(520,520,900),110,14,Coral,White,5);for(double X:{-430.,430.})for(double Y:{-430.,430.})Rod(M,V(X,Y,540),V(X,Y,850),22,White,6);}
    {const FSpot High0(M,V(17200,13000,5080),17);RoundBox(M,V(-520,-560,-300),V(620,560,330),90,10,White,White,4);RoundBox(M,V(-620,-650,820),V(720,650,890),120,14,Coral,White,5);for(double X:{-480.,560.})for(double Y:{-520.,520.})Rod(M,V(X,Y,320),V(X,Y,830),24,White,6);}
}
void Car(Batch& M,bool First)                                    // runs along +X, 0,0,0 is on the rails
{
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-105,-58,14),V(105,58,66),26,8,First?C(Yellow):C(Azure),Ink,4);if(First)M.Oval(V(100,0,44),V(66,50,34),Yellow,10,6);for(double X:{-46.,46.}){Soft(M,V(X-26,0,92),{14,100,66},Ink,FRotator(-8,0,0),5);for(double Y:{-26.,26.}){const FSkin Cloth0(M,ESurf::Cloth);M.Oval(V(X,Y,96),V(18,20,32),X*Y>0?C(Coral):C(Teal),6,4);const FSkin Face0(M,ESurf::Skin);M.Oval(V(X+4,Y,142),V(22,21,23),0xf2c39c,7,5);M.Oval(V(X-3,Y,150),V(22,22,20),Y>0?0x3a2a24:0x8a5638,6,4);for(double E:{-1.,1.})Rod(M,V(X,Y+E*18,118),V(X+10,Y+E*26,176),6,0xf2c39c,4);}}
}
void Cabin(Batch& M,C K){const FSkin Shell(M,ESurf::Plastic);Rod(M,V(0,0,0),V(0,0,-130),9,Ink,5);RoundBox(M,V(-120,-105,-330),V(120,105,-232),60,14,K,K,5);RoundBox(M,V(-124,-109,-152),V(124,109,-126),62,12,K,White,5);{const FSkin See(M,ESurf::Glass);Loop(M,V(-117,-102,-232),V(117,102,-152),58,1,2,Pane,Pane);}const FSkin Shine(M,ESurf::Glow,Steady);Lathe(M,V(0,0,-336),{{70,0,0xffe7b0},{0,-4,0xffe7b0}},10);}

// ---------------------------------------------------------------- everything else that stands still

// Two sails and a mast between them, a hundred metres high. The storeys show through like the battens of a real sail.
static void SailTower(Batch& M)
{
    constexpr double High=300;const double Foot=600;
    auto Wing=[&](double E,double Wide,int Floors,double Belly,int Seed,C Line)
    {
        FBlock B;B.Floors=Floors;B.High=High;B.First=Foot;B.Around=26;B.Fins=0;B.Rich=false;B.Seed=Seed;B.Led=Line;B.Play=Rainbow;B.Band=34;B.Clear=0xa9dcec;constexpr int Face0=18;
        auto Span=[&](double T){return FMath::Max(90.,Wide*FMath::Pow(1-T*.985,.72)*(1+.26*FMath::Sin(T*PI)));};
        Storeys(M,B,[&](int K,double T)
        {
            const double W=Span(T);if(K<=Face0){const double U=double(K)/Face0;return P(-Belly*(.30+.70*(1-T))*FMath::Sin(FMath::Pow(U,.8)*PI),E*(130+U*W));}
            const double U=1-double(K-Face0)/(26-Face0);return P(330*(1-T*.75)*FMath::Sin(FMath::Clamp(U*1.1,0.,1.)*PI*.5+.2),E*(130+U*W));
        },[](int K,double){return K<=Face0?46.:10.;},[&](int K,int F){return K>=Face0?0:(K+F*(E>0?1:2)/2)%9<2?0:2;});
    };
    Wing(1,2850,33,1150,91,0xffd27a);Wing(-1,1750,25,820,97,0xffa07a);
    const double Top=Foot+High*35.5;
    {
        const FSkin Shell(M,ESurf::Paint);Rod(M,V(0,0,0),V(0,0,Top),150,White,12,70);Rod(M,V(0,0,Top),V(0,0,Top+1300),60,White,8,10);for(double T:{.34,.62,.86})Rod(M,V(20,-520*(1.1-T),Foot+T*9600),V(20,700*(1.1-T),Foot+T*9600),34,White,6);
        for(double E:{-1.,1.}){Rod(M,V(-40,0,Top),V(-300,E*(E>0?3900:2500),Foot-160),15,Pearl,4);Rod(M,V(40,0,Top),V(1500,E*2100,120),15,Pearl,4);}
        // The hull it all stands on is the lobby.
        RoundBox(M,V(-1500,-2700,0),V(1100,4100,300),1100,24,White,White,9);RoundBox(M,V(-1320,-2450,300),V(940,3850,Foot),960,20,Pearl,White,9);Loop(M,V(-1500,-2700,250),V(1100,4100,306),1100,16,2,Gold,Gold);
    }
    {const FSkin See(M,ESurf::Glass);Loop(M,V(-1500,-2700,60),V(1100,4100,236),1100,5,2,0xffd9a0,Pane);Loop(M,V(-1320,-2450,350),V(940,3850,500),960,5,2,Pane,Pane);}
    const FSkin Shine(M,ESurf::Glow,Wink+.6);Spark(M,V(0,0,Top+1330),46,0xff5b4a);
}
static void Slides(Batch& M)
{
    // Four flumes that wind down from one tower into the pool.
    constexpr C Dyes[]={Coral,Yellow,0x23c4d8,Violet};constexpr double High=1750;
    {const FSkin Shell(M,ESurf::Plastic);for(double X:{-190.,190.})for(double Y:{-190.,190.})Rod(M,V(X,Y,0),V(X,Y,High+330),24,White,6);for(int I=1;I<7;++I){Soft(M,V(0,0,I*270),{430,430,18},I==6?C(0xcf9f6d):C(Pearl),FRotator::ZeroRotator,4);Rod(M,V(-190,-190,I*270-270),V(-190,190,I*270),10,White,4);}Lathe(M,V(0,0,High+300),{{430,0,Coral},{60,330,Coral},{0,360,Yellow}},8);}
    for(int S=0;S<4;++S)
    {
        TArray<FKnot> Way;const double Start=S*PI*.5+.4,Turns=1.6+S*.35,Wide=560+S*90;constexpr int N=46;
        for(int I=0;I<=N;++I){const double T=double(I)/N,A=Start+T*Turns*2*PI*(S%2?1:-1),R=Wide*FMath::SmoothStep(0.,.16,T)+140;const V Mid=FMath::Lerp(V(0,0,High-60),V(-1000,(S-1.5)*520,70),FMath::Pow(T,1.5));const double Fall=T<.94?T/.94:1.;Way.Add({V(Mid.X+FMath::Cos(A)*R*(1-FMath::Pow(T,5)),Mid.Y+FMath::Sin(A)*R*(1-FMath::Pow(T,5)),FMath::Lerp(High-60.,74.,FMath::Pow(Fall,.92))),78,I%6<3?Dyes[S]:Shade(Dyes[S],1.18)});}
        {const FSkin Shell(M,ESurf::Plastic);Worm(M,Way,9);for(int I=5;I<N-3;I+=6){const V Q=Way[I].At;Rod(M,V(Q.X,Q.Y,0),Q-V(0,0,60),14,White,5);}}
        TArray<V> Lit;for(const auto& K:Way)Lit.Add(K.At+V(0,0,84));Tube(M,Lit,9,Mix(Dyes[S],White,.3),Chase,5);
    }
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-1650,-1450,0),V(-680,1450,44),380,6,White,White,8);}{const FSkin Wet(M,ESurf::Glow,Steady);RoundBox(M,V(-1620,-1420,4),V(-710,1420,48),360,2,0x3fc6da,0x4bd6e6,8);}
    for(int I=0;I<7;++I){const V Q(-1480+I%3*230,-1080+I*340,50);RubberRing(M,Q,34,13,Dyes[I%4],White);}
}
static void PierWorks(Batch& M)
{
    const double In=Walk(5300)+80,Out=-5600,Long=In-Out;
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<int(Long/62);++I)Soft(M,V(Out+31+I*62.,5300,Alley+28),{58,740,14},Vary(Decking,I,3,5,.05),FRotator::ZeroRotator,2);}
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V((In+Out)*.5,5300+E*372,Alley+18),{Long,16,40},White,FRotator::ZeroRotator,3);for(int I=0;I<16;++I)for(double E:{-1.,1.})Rod(M,V(Out+100+I*(Long-500)/15.,5300+E*290,-240),V(Out+100+I*(Long-500)/15.,5300+E*290,Alley+20),26,White,6);}
    for(double E:{-1.,1.})
    {
        Railing(M,V(Out,5300+E*362,Alley+34),V(In-200,5300+E*362,Alley+34),92,White,34);
        for(int I=0;I<11;++I){const V Q(Out+260+I*(Long-700)/10.,5300+E*340,Alley+34);{const FSkin Shell(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,360),7,White,5);}{const FSkin Shine(M,ESurf::Glow,Steady);Ball(M,Q+V(0,0,382),V(26),0xfff0c8,8,6);}if(I%2)Flag(M,Q+V(0,0,300),190,110,Clubs[I%6][0]);}
        TArray<V> Lit;for(int I=0;I<=70;++I)Lit.Add(V(Out+I*(Long-300)/70.,5300+E*384,Alley+6));Tube(M,Lit,9,0xffd890,Chase,12);
    }
    // The head: a round deck with a merry-go-round roof.
    const V Head(Out-560,5300,Alley+34);{const FSkin Slab1(M,ESurf::Wood);Lathe(M,Head,{{1000,-46,White},{1010,-6,White},{1000,0,Decking},{0,0,Decking}},36);}{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<12;++I){const V D=Rad(I*PI/6+.2,820);Rod(M,Head+D-V(0,0,330),Head+D,34,White,6);}}
    for(int I=0;I<22;++I){const double A=I*2*PI/24+PI*.10,B=A+2*PI/24;Railing(M,Head+Rad(A,975),Head+Rad(B,975),92,White,1);}
    for(int I=0;I<14;++I){const V D=Rad(I*2*PI/14,560);{const FSkin Shell(M,ESurf::Plastic);Rod(M,Head+D,Head+D+V(0,0,430),13,I%2?C(Gold):C(White),6);}}
    {const FSkin Cloth0(M,ESurf::Cloth);constexpr int N=28;for(int I=0;I<N;++I){const double A=I*2*PI/N,B=A+2*PI/N;const C K=I%2?C(White):C(Coral);const V T0=Head+V(0,0,900),A0=Head+Rad(A,360,650),B0=Head+Rad(B,360,650),A1=Head+Rad(A,690,430),B1=Head+Rad(B,690,430),Dr(0,0,70);M.Gradient(T0,A0,B0,Shade(K,1.03),K,K);Face(M,A0,A1,B1,B0,K);Face(M,A1-Dr,B1-Dr,B1,A1,Shade(K,.94));}}
    {const FSkin Shell(M,ESurf::Plastic);Rod(M,Head,Head+V(0,0,900),40,White,10);Lathe(M,Head+V(0,0,890),{{70,0,Gold},{46,60,Gold},{0,170,Gold}},12);}Flag(M,Head+V(0,0,1040),360,190,Coral);
    constexpr C Horses[]={White,Rose,Aqua,Yellow};for(int I=0;I<10;++I){const V D=Rad(I*PI/5,420);const FSpot Spot(M,Head+D+V(0,0,20+I%2*26),FMath::RadiansToDegrees(I*PI/5)+90);const FSkin Shell(M,ESurf::Plastic);M.Oval(V(0,0,72),V(52,20,24),Horses[I%4],8,5);M.Oval(V(54,0,108),V(24,13,17),Horses[I%4],7,5);Rod(M,V(38,0,80),V(50,0,108),12,Horses[I%4],5);for(double X:{-34.,30.})Rod(M,V(X,0,60),V(X-10,0,16),6,Horses[I%4],4);Rod(M,V(0,0,0),V(0,0,430),4,Gold,4);}
    TArray<V> Lit;for(int I=0;I<=56;++I)Lit.Add(Head+Rad(I*2*PI/56,700,356));Tube(M,Lit,12,0xffdc7a,Chase,14);
    // A gate at the shore end.
    const V G(In-120,5300,Alley+30);{const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Lathe(M,G+V(0,E*400,0),{{60,0,White},{60,30,White},{44,40,Coral},{44,620,Coral},{64,630,White},{64,670,White},{0,740,Gold}},12);}Scallop(M,G+V(0,0,560),330,Swell,true);TArray<V> Bow;for(int I=0;I<=24;++I){const double A=I*PI/24;Bow.Add(G+V(-30,-FMath::Cos(A)*400,560+FMath::Sin(A)*380));}Tube(M,Bow,16,0xffb45a,Rainbow,1);
}
static void Podium(Batch& M)                                     // music on the beach, faces the sea
{
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-360,-820,0),V(560,820,130),40,6,Ink,0x3a4650,4);for(double E:{-1.,1.})for(int I=0;I<4;++I){Soft(M,V(-200,E*980,70+I*132),{170,210,124},Ink,FRotator(0,E*12,0),8);for(double Y:{-46.,46.}){const FSpot Cone(M,V(-290,E*980+Y,70+I*132),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{42,0,0x5a6670},{30,-14,0x2a3238},{0,-8,0x8795a0}},10);}}}
    // Screen in a frame of light, three arches in front of each other.
    Glow(M,V(470,-660,170),V(470,660,170),V(470,660,840),V(470,-660,840),V(-1,0,0),0xffffff,Screen,.02,.98);
    for(int A=0;A<3;++A){TArray<V> Bow;const double W=860+A*140,H=940+A*170;for(int I=0;I<=40;++I){const double T=I*PI/40;Bow.Add(V(440-A*250,-FMath::Cos(T)*W,130+FMath::Pow(FMath::Max(0.,FMath::Sin(T)),.7)*H));}{const FSkin Shell(M,ESurf::Metal);Pipe(M,Bow,17,Alu,5);}for(V& Q:Bow)Q.X-=24;Tube(M,Bow,20,A==0?0xff6ab0:A==1?0x7a8cff:0x4be0ff,A%2?Chase:Rainbow,3);}
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(60,0,200),{120,460,140},White,FRotator::ZeroRotator,16);}Glow(M,V(-2,-220,146),V(-2,220,146),V(-2,220,256),V(-2,-220,256),V(-1,0,0),0xffffff,Screen+20,.02,.98);
    for(int I=0;I<7;++I){const V Q(330,-720+I*240,130+FMath::Pow(FMath::Sin((I+.5)*PI/7),.7)*860);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q,{40,34,54},Ink,FRotator(30,0,0),6);}
}
static void Liner(Batch& M)                                      // a cruise ship at the quay, bow to the left
{
    constexpr double L=8800;struct FRib2 {double Y,W,Keel,Rim;};static const FRib2 Ribs[]={{-L*.5,30,-10,1120},{-L*.5+420,250,-120,1060},{-L*.5+1000,430,-180,1000},{-L*.5+2000,540,-200,960},{0,570,-200,940},{L*.5-1200,570,-200,940},{L*.5-300,540,-160,960},{L*.5,470,-60,980}};constexpr int N=8;
    {
        const FSkin Shell(M,ESurf::Plastic);const double Lines[]={0,.16,.62,.70,1};const C Dyes[]={0xb23a35,White,Gold,White};
        for(double E:{-1.,1.})for(int R=0;R<4;++R)for(int I=0;I+1<N;++I)
        {
            auto Q=[&](int J,double T){const auto& B=Ribs[J];return V(E*B.W*(T<.16?.72+T*1.75:1.),B.Y,FMath::Lerp(B.Keel,B.Rim,T));};const V A=Q(I,Lines[R]),B=Q(I+1,Lines[R]),D=Q(I+1,Lines[R+1]),F=Q(I,Lines[R+1]);
            const V T=(Q(FMath::Min(N-1,I+1),.5)-Q(FMath::Max(0,I-1),.5)).GetSafeNormal(),U=(Q(FMath::Min(N-1,I+2),.5)-Q(I,.5)).GetSafeNormal();Panel(M,A,B,D,F,V(T.Y,-T.X,0)*E,V(U.Y,-U.X,0)*E,Dyes[R],Dyes[R]);
        }
        const auto& Z=Ribs[N-1];Panel(M,V(-Z.W,Z.Y,-60),V(Z.W,Z.Y,-60),V(Z.W,Z.Y,Z.Rim),V(-Z.W,Z.Y,Z.Rim),V(0,1,0),V(0,1,0),White,White);for(int I=0;I+1<N;++I){const auto &A=Ribs[I],&B=Ribs[I+1];Panel(M,V(-A.W,A.Y,A.Rim-60),V(A.W,A.Y,A.Rim-60),V(B.W,B.Y,B.Rim-60),V(-B.W,B.Y,B.Rim-60),V::UpVector,V::UpVector,Decking,Decking);}
    }
    // Two rows of portholes, lifeboats, five decks of balconies.
    {const FSkin See(M,ESurf::Glass);for(int I=0;I<46;++I)for(double Z:{330.,470.})for(double E:{-1.,1.}){const double Y=-L*.5+1500+I*150;const V Q(E*573,Y,Z);Panel(M,Q+V(0,-34,-30),Q+V(0,34,-30),Q+V(0,34,30),Q+V(0,-34,30),V(E,0,0),V(E,0,0),Pane,Pane);}}
    {FBlock B;B.Floors=5;B.High=250;B.First=940;B.Fins=1;B.Seed=101;B.Rail=0xcfe8f4;B.Led=0xffe2a0;B.Play=Steady;const FBox4 Plan{6500,880,40,3};B.Around=Plan.Num();const FSpot Spot(M,V(0,350,0));Storeys(M,B,[&](int K,double){return Plan.At(K);},[&](int K,double){return K<=Plan.Front||(K>=Plan.Front+Plan.Side&&K<=2*Plan.Front+Plan.Side)?86.:14.;},[&](int K,int){return Plan.End(K)?1:2;});}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<9;++I)for(double E:{-1.,1.})M.Oval(V(E*590,-2100+I*560,900),V(70,190,66),0xff8a2e,9,6);RoundBox(M,V(-560,-3500,1000),V(560,-2700,1900),200,18,White,White,6);RoundBox(M,V(-640,-3560,1900),V(640,-2760,2060),220,18,White,White,6);
        for(double Y:{1500.,2300.}){RoundBox(M,V(-190,Y-230,2230),V(190,Y+230,3050),120,16,White,Navy,6);Loop(M,V(-190,Y-230,2660),V(190,Y+230,2860),120,4,2,Gold,Gold);}Rod(M,V(0,-2500,2230),V(0,-2500,3100),20,White,6);Lathe(M,V(0,-2500,3060),{{0,0,White},{110,40,White},{110,90,White},{0,150,White}},14);}
    {const FSkin See(M,ESurf::Glass);Loop(M,V(-640,-3560,1930),V(640,-2760,2030),220,4,2,Pane,Pane);}{const FSkin Wet(M,ESurf::Glow,Steady);RoundBox(M,V(-300,-1700,2220),V(300,300,2252),110,3,White,0x46cfe0,6);}
    // One more slide, because the ones ashore are not enough.
    {TArray<FKnot> Way;for(int I=0;I<=30;++I){const double T=I/30.,A=T*4*PI;Way.Add({V(FMath::Cos(A)*300,780+FMath::Sin(A)*330-T*500,3000-T*730),52,I%4<2?C(Coral):C(Yellow)});}const FSkin Shell(M,ESurf::Plastic);Worm(M,Way,7);Rod(M,V(0,800,2230),V(0,800,3080),30,White,6);}
    TArray<V> Lit;for(int I=0;I<=60;++I)Lit.Add(V(-600,-L*.5+1000+I*(L-1500)/60.,1046));Tube(M,Lit,13,0xffe6b0,Chase,10);
    // Bunting from the bow over the mast to the stern.
    for(int I=0;I<40;++I){const double T=I/40.;const V A=T<.35?FMath::Lerp(V(0,-L*.5+80,1120),V(0,-2500,3080),T/.35):FMath::Lerp(V(0,-2500,3080),V(0,L*.5-80,1100),(T-.35)/.65);const FSkin Cloth0(M,ESurf::Cloth);Flap(M,A,A+V(0,70,0),A+V(0,44,-80),A+V(0,26,-80),Clubs[I%6][0],0,.4);}
}
static void Marina(Batch& M)
{
    // Pontoons with a boat on each finger, and a mole with a light.
    {const FSkin Slab1(M,ESurf::Concrete);RoundBox(M,V(-6900,-13350,-240),V(-2300,-12950,110),60,8,0xb4bec2,0xdbe0e0,3);RoundBox(M,V(-6900,-17800,-240),V(-6500,-12950,110),60,8,0xb4bec2,0xdbe0e0,3);}
    Lathe(M,V(-6700,-17700,110),{{150,0,White},{130,30,White},{104,260,White},{104,260,Coral},{94,440,Coral},{94,440,White},{86,620,White},{130,630,White},{130,660,White},{60,664,White}},14);{const FSkin Shine(M,ESurf::Glow,Wink+.1);Lathe(M,V(-6700,-17700,770),{{52,0,0xfff2c0},{52,110,0xfff2c0}},10);}Lathe(M,V(-6700,-17700,880),{{74,0,Coral},{0,90,Coral}},12);
    for(int R=0;R<4;++R)
    {
        const double Y=-14300-R*1050.;{const FSkin Wood0(M,ESurf::Wood);Soft(M,V(-4100,Y,30),{3500,150,24},Decking,FRotator::ZeroRotator,4);}
        for(int I=0;I<9;++I)for(double E:{-1.,1.})
        {
            if(Noise(I,R,int(E)+4)<.14)continue;const double Size=.8+Noise(I,R,17)*.7;const FSpot Spot(M,V(-5650+I*370,Y+E*330,0),E*90,Size);const C K=I%4==1?C(Navy):I%4==3?C(Coral):C(White);const FSkin Shell(M,ESurf::Plastic);
            M.Oval(V(0,0,26),V(230,66,52),K,12,5);RoundBox(M,V(-90,-44,60),V(150,44,112),40,8,White,White,4);if(I%3){Rod(M,V(-30,0,100),V(-30,0,680),7,White,5);Rod(M,V(-30,0,160),V(150,0,160),9,Navy,5);Rod(M,V(-222,0,70),V(-30,0,670),2,Steel,3);}else {RoundBox(M,V(-40,-40,112),V(130,40,164),30,8,White,White,4);const FSkin See(M,ESurf::Glass);Loop(M,V(-90,-44,72),V(150,44,100),40,1,1,0x35505c,0x35505c);}
        }
    }
    // Yacht club.
    const FSpot Spot(M,V(-1100,-15700,Alley));{const FSkin Shell(M,ESurf::Paint);RoundBox(M,V(-500,-900,0),V(500,900,330),120,10,White,White,5);RoundBox(M,V(-300,-600,330),V(500,600,610),120,10,White,Navy,5);}{const FSkin See(M,ESurf::Glass);Loop(M,V(-500,-900,70),V(500,900,270),120,3,2,Pane,Pane);Loop(M,V(-300,-600,390),V(500,600,560),120,3,2,Pane,Pane);}Flag(M,V(-420,0,330),620,240,Navy);
}
static void Street(Batch& M)                                     // what stands along the promenade
{
    constexpr int Icons[]={1,13,3,20,11,1,4,13};
    for(int I=0;I<20;++I)
    {
        const double Y=-11600+I*1220;if(FMath::Abs(Y+1200)<1500||FMath::Abs(Y-5300)<700||FMath::Abs(Y-WheelY)<1700)continue;const C K=Clubs[I%6][0];const FSpot Spot(M,V(Walk(Y)+760,Y,Alley));
        {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-120,-190,0),V(120,190,110),30,6,K,White,4);RoundBox(M,V(-130,-200,250),V(130,200,286),30,8,White,White,4);for(double X:{-104.,104.})for(double Y0:{-172.,172.})Rod(M,V(X,Y0,100),V(X,Y0,256),8,White,5);Soft(M,V(-126,0,320),{22,190,96},K,FRotator::ZeroRotator,8);}
        {const FSkin Cloth0(M,ESurf::Cloth);for(int J=0;J<10;++J)Flap(M,V(-128,-200+J*40,262),V(-128,-160+J*40,262),V(-236,-160+J*40,206),V(-236,-200+J*40,206),J%2?C(White):K,0,.1);}{const FSkin Shine(M,ESurf::Glow,Wink+.05*I);SignIcon(M,FFace{V(-138,95,272),V(0,-1,0),V(-1,0,0)},95,48,1,76,Icons[I%8],White);}
    }
    // Big screens, not a word on them.
    int Bill=0;for(double Y:{-9300.,-3400.,2300.,8400.,11300.})
    {
        const FSpot Spot(M,V(Walk(Y)+1150,Y,Alley),Y<0?-7:7);{const FSkin Shell(M,ESurf::Metal);for(double E:{-1.,1.})Rod(M,V(40,E*330,0),V(40,E*330,520),26,Steel,7);}{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(20,0,860),{70,1240,720},Ink,FRotator::ZeroRotator,14);}
        Glow(M,V(-18,-590,530),V(-18,590,530),V(-18,590,1190),V(-18,-590,1190),V(-1,0,0),0xffffff,Screen+30+10*Bill++,.02,.98);
    }
    for(int I=0;I<46;++I){const double Y=-11900+I*530;if(FMath::Abs(Y-5300)<500)continue;const V Q(Walk(Y)+200,Y,Alley);{const FSkin Shell(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,330),7,White,5);}const FSkin Shine(M,ESurf::Glow,Steady);Ball(M,Q+V(0,0,350),V(24),0xffedc0,8,5);if(I%3==0){Flag(M,Q+V(0,40,0),520,170,Clubs[I/3%6][0]);}}
    // Strings of bulbs along the whole beach.
    TArray<V> Lit;for(int I=0;I<=220;++I){const double Y=-12000+I*24000/220.;if(FMath::Abs(Y-5300)<420){if(Lit.Num()>2)Tube(M,Lit,9,0xffe2a0,Chase,18);Lit.Reset();continue;}Lit.Add(V(Walk(Y)-6,Y,Alley-2));}Tube(M,Lit,9,0xffe2a0,Chase,18);
}
void Sights(Batch& M)
{
    Put(M,V(6900,1300,Alley),0,.55,&SailTower);Put(M,V(WheelX(),WheelY,Alley),0,.45,&WheelStand);Tracks(M);
    Put(M,V(Walk(9400)-150,9700,Alley),0,.5,&Slides);PierWorks(M);Put(M,V(Edge(-1200)+1900,-1200,60),0,.5,&Podium);Put(M,V(-3300,17300,0),0,.5,&Liner);Marina(M);Street(M);
    // The sign of the house on top of the hill, seen from everywhere.
    Put(M,V(18400,13500,5250),0,.4,[](Batch& X){{const FSkin Slab1(X,ESurf::Concrete);Lathe(X,V::ZeroVector,{{900,-400,0xd6dcdc},{820,60,Pearl},{0,60,Pearl}},24);}Scallop(X,V(0,0,40),1500,Rainbow,true);});
}

// ---------------------------------------------------------------- the beach

void Shades(Batch& M)
{
    for(int R=0;R<7;++R)for(int I=0;I<82;++I)
    {
        const double Y=-11750+I*290+(R%2)*145,X=Edge(Y)+560+R*298;if(!Clear(X,Y))continue;
        const int Club=((int(FMath::FloorToDouble((Y+30000)/2900))%6)+6)%6;const V O(X+(Noise(I,R,2)-.5)*40,Y+(Noise(I,R,3)-.5)*40,FMath::Lerp(34.,84.,R/6.)+212+Noise(I,R,4)*14);constexpr int N=10;const double Lean=(Noise(I,R,5)-.5)*.16;
        const FSkin Cloth0(M,ESurf::Cloth);for(int K=0;K<N;++K)
        {
            const double A=K*2*PI/N,B=(K+1)*2*PI/N;const C Dye=(R+Club)%4==3?C(White):Clubs[Club][K%2];const V P0=O+Rad(A,118,-44+FMath::Cos(A)*118*Lean),P1=O+Rad(B,118,-44+FMath::Cos(B)*118*Lean),D(0,0,-12);
            M.Gradient(O,P0,P1,Shade(Dye,1.03),Dye,Dye);Face(M,P0+D,P1+D,P1,P0,Shade(Dye,.93));M.Gradient(O-V(0,0,3),P1+D,P0+D,Shade(Dye,.72),Shade(Dye,.80),Shade(Dye,.80));
        }
    }
}
static Folk::FLook Dressed(int I)                                // for the beach
{
    auto L=Fleet::Cast(I%3?Student:Couple,I*17+3,I%2);L.Over=Folk::EOver::None;L.Bag=Folk::EBag::None;L.Hat=I%5==1?Folk::EHat::Bucket:I%5==3?Folk::EHat::Visor:Folk::EHat::None;L.Top=I%3==2?Folk::ETop::Aloha:Folk::ETop::Tank;L.Low=Folk::ELow::Shorts;L.Shoe=Folk::EShoe::Bare;if(I%3==0)L.Wear=Folk::EWear::Shades;
    constexpr C Dyes[]={Coral,Yellow,Teal,Azure,Rose,White,0xff9d3d,Violet};L[Folk::Top]=Dyes[I%8];L[Folk::Low]=Dyes[(I*3+2)%8];return L;
}
void Bed(Batch& M,int I)
{
    const C K=Clubs[I%6][0];{const FSkin Shell(M,ESurf::Plastic);Rod(M,V(0,0,-20),V(0,0,226),5,White,5);Lathe(M,V::ZeroVector,{{24,0,White},{20,8,White},{0,9,White}},8);}
    for(double E:{-1.,1.})
    {
        const FSpot Spot(M,V(-30,E*64,0),(Noise(I,int(E)+3,5)-.5)*10);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-12,0,24),{128,50,8},White,FRotator::ZeroRotator,3);Soft(M,V(66,0,46),{62,50,8},White,FRotator(36,0,0),3);for(double X:{-60.,40.})Soft(M,V(X,0,10),{7,44,22},White,FRotator::ZeroRotator,2);}
        {const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-12,0,31),{122,44,8},E>0?K:C(White),FRotator::ZeroRotator,3);Soft(M,V(65,0,53),{58,44,8},E>0?K:C(White),FRotator(36,0,0),3);}
        if((I+(E>0))%4==3)continue;const auto Look=Dressed(I*2+(E>0));auto Pose=Folk::Act(Folk::EAct::Lounge,I*3.1,I*7+int(E));Folk::Perch(Pose,Look,35,Folk::EAct::Lounge);Folk::DrawCharacter(M,Look,Pose,FTransform(FRotator(0,180,0),V(0,0,0)),2);
    }
    if(I%2){const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-92,-18,0),V(-50,18,34),6,3,Azure,White,3);}
}
void Bather(Batch& M,int I)
{
    using namespace Folk;static constexpr EAct Acts[]={EAct::Cheer,EAct::Dance,EAct::Cheer,EAct::Dance,EAct::Wave,EAct::Selfie,EAct::Chat,EAct::Listen,EAct::Laugh,EAct::Sip,EAct::Photo,EAct::Idle,EAct::LookAround,EAct::Eat,EAct::Clap,EAct::Dance,EAct::Cheer,EAct::Phone};
    const auto Look=Dressed(I*5+1);FPose Pose;if(I<18)Pose=Act(Acts[I],I*1.37,I*3+1);else {Pose=Folk::Walk(.13+I*.31,300);}DrawCharacter(M,Look,Pose,FTransform::Identity,2);
}
void Swimmer(Batch& M,int I)                                     // Z=0 is the water
{
    using namespace Folk;auto Look=Dressed(I*7+2);Look.Top=ETop::Tank;const bool Ring0=I%3!=2;Look.Hat=EHat::None;Look.Bag=Ring0?EBag::Ring:EBag::None;if(Ring0){constexpr C Dye[]={Rose,Yellow,Azure};Look[Folk::Bag]=Dye[I%3];}auto Pose=Act(I%2?EAct::LookAround:EAct::Wave,I*2.1,I*5);DrawCharacter(M,Look,Pose,FTransform(V(0,0,-(Ring0?77:100)*Look.Tall)),2);
}
void Palm(Batch& M,int I)
{
    const double High=430+I%3*80,Lean=.10+.06*(I%3),A0=I*2.1;TArray<FKnot> Stem;for(int J=0;J<=5;++J){const double T=J/5.;Stem.Add({V(FMath::Cos(A0)*High*Lean*T*T,FMath::Sin(A0)*High*Lean*T*T,High*T-10),FMath::Lerp(19.,11.,T),C(J%2?0xa07a52:0xb48d60)});}
    {const FSkin Bark0(M,ESurf::Wood,0,V::RightVector);Worm(M,Stem,6);}const V Top=Stem.Last().At;const FSkin Leaf0(M,ESurf::Leaf,.25);
    for(int J=0;J<11;++J)
    {
        const double A=J*2*PI/11+I,Long=230+Noise(J,I,4)*60,Up=J%2?60.:115.;const V D(FMath::Cos(A),FMath::Sin(A),0),S(-D.Y,D.X,0);const C K=Vary(J%2?0x5aa845:0x74bd4b,J,I,3,.08);V Last=Top,LastW=S*8;
        for(int Q=1;Q<=4;++Q){const double T=Q/4.,W=Q==4?3.:44*FMath::Sin(T*PI*.8+.35);const V At=Top+D*Long*T+V(0,0,Up*T*1.25-FMath::Square(T)*(Up+150)),Side0=S*W-V(0,0,W*.42);const V Dn(0,0,W*.42);
            for(double E:{-1.,1.}){const V A1=Last,B1=Last+(E>0?LastW:-LastW)-Dn*.9,D1=At+S*W*E-Dn,E1=At;const C Tint=E>0?K:Shade(K,.88);if((E>0)){Face(M,A1,E1,D1,B1,Tint);Face(M,A1,B1,D1,E1,Shade(K,.7));}else {Face(M,A1,B1,D1,E1,Tint);Face(M,A1,E1,D1,B1,Shade(K,.7));}}
            Last=At;LastW=S*W;(void)Side0;}
    }
    const FSkin Nut0(M,ESurf::Plastic);for(int J=0;J<3;++J)Ball(M,Top+Rad(J*2.1,20,-14),V(13),0x8a5a34,6,4);
}
void Tree(Batch& M,int I){{const FSkin Bark0(M,ESurf::Wood);Rod(M,V(0,0,-40),V(0,0,150),22,0x8a6446,5);}const FSkin Leaf0(M,ESurf::Leaf,.05);M.TileSeed=I*7+3;const C K=C(M.SeasonId==2?0xc08a3e:M.SeasonId==3?0xc4d2cc:I?0x6db04a:0x57a052);M.Oval(V(0,0,300),V(190,190,190),K,8,6,.12);M.Oval(V(70,60,420),V(130,130,120),Shade(K,1.06),7,5,.12);}
const FSpread& Spread()
{
    static const FSpread All=[]
    {
        FSpread S;auto On=[](double X,double Y){return FMath::Lerp(6.,86.,FMath::Clamp((X-Edge(Y))/2700,0.,1.));};auto Stand=[](double X,double Y,double Z,double Yaw,double Size=1){return FTransform(FRotator(0,Yaw,0),V(X,Y,Z),V(Size));};
        for(int I=0;I<58;++I){const double Y=-12100+I*424;if(FMath::Abs(Y-5300)<420||FMath::Abs(Y+1200)<950||FMath::Abs(Y-WheelY)<1500)continue;S.Palms[I%3].Add(Stand(Walk(Y)+(I%2?1060:470),Y+(Noise(I,1,6)-.5)*90,Alley-6,Noise(I,2,6)*360,1.+Noise(I,3,6)*.35));}
        for(int I=0;I<70;++I){const double Y=-17500+Noise(I,4,6)*37000,X=2300+Noise(I,5,6)*7000;if(X<Walk(Y)+1100)continue;S.Palms[I%3].Add(Stand(X,Y,Alley-6,I*71,1.05+Noise(I,6,6)*.5));}
        for(int I=0;I<240;++I){const double Y=-20500+Noise(I,7,6)*42000,X=9500+Noise(I,8,6)*6500,Sink=0;S.Trees[I%2].Add(Stand(X,Y,Alley+Sink,I*57,1.1+Noise(I,9,6)*1.));}
        for(int R=0;R<7;++R)for(int I=0;I<82;++I){const double Y=-11750+I*290+(R%2)*145,X=Edge(Y)+560+R*298;if(!Clear(X,Y))continue;const V O(X+(Noise(I,R,2)-.5)*40,Y+(Noise(I,R,3)-.5)*40,FMath::Lerp(34.,84.,R/6.)-3);const int Club=((int(FMath::FloorToDouble((Y+30000)/2900))%6)+6)%6;S.Beds[(Club+(I+R)%2*6)%Beds].Add(Stand(O.X,O.Y,O.Z,(Noise(I,R,6)-.5)*16));}
        // In front of the stage they stand close, everywhere else they stroll, chat and take pictures.
        for(int I=0;I<230;++I){const double Y=-1200+(Noise(I,1,9)-.5)*2700,X=Edge(Y)+330+Noise(I,2,9)*1080;static constexpr int Crowd0[]={0,1,2,3,14,15,16,8};S.Bathers[Crowd0[I%8]].Add(Stand(X,Y,On(X,Y),FMath::RadiansToDegrees(FMath::Atan2(-1200-Y,Edge(-1200)+1900-X))+(Noise(I,3,9)-.5)*30,.95+Noise(I,4,9)*.12));}
        for(int I=0;I<360;++I){const double Y=-11900+Noise(I,5,9)*23800;if(FMath::Abs(Y+1200)<1500)continue;const bool Wet=I%3==0;const double X=Wet?Edge(Y)+40+Noise(I,6,9)*330:Edge(Y)+420+Noise(I,6,9)*2150;S.Bathers[4+I%16].Add(Stand(X,Y,On(X,Y),Noise(I,7,9)*360,.92+Noise(I,8,9)*.14));}
        for(int I=0;I<230;++I){const double Y=-11900+Noise(I,9,9)*23800,X=Walk(Y)+150+Noise(I,10,9)*760;if(FMath::Abs(Y-WheelY)<700)continue;S.Bathers[I%2?18+I%4/2:4+I%14].Add(Stand(X,Y,Alley+3,I%2?(Noise(I,11,9)<.5?90:-90)+(Noise(I,12,9)-.5)*24:Noise(I,11,9)*360,.92+Noise(I,13,9)*.14));}
        for(int I=0;I<70;++I){const double X=-5700+Noise(I,14,9)*6500,Y=5300+(Noise(I,15,9)-.5)*560;S.Bathers[4+I%16].Add(Stand(X,Y,Alley+36,Noise(I,16,9)*360));}
        for(int I=0;I<170;++I){const double Y=-11500+Noise(I,17,9)*23000;if(FMath::Abs(Y-5300)<560)continue;S.Swimmers[I%5].Add(Stand(Edge(Y)-190-FMath::Square(Noise(I,18,9))*1050,Y,0,Noise(I,19,9)*360));}
        return S;
    }();
    return All;
}

// ---------------------------------------------------------------- on the water and in the air

TArrayView<const FRound> Rounds()
{
    static const FRound All[]={
        {V(-4100,-6900,0),1500,620,.42,0,8,Racer,0,1.25},{V(-4200,900,0),1900,560,.36,2.1,-6,Racer,1,1.3},{V(-5600,9300,0),1700,700,-.34,1.0,14,Racer,2,1.25},
        {V(-2900,-3600,0),800,330,.78,.4,10,Ski,0,1.05},{V(-2900,2300,0),900,360,-.72,2.6,-14,Ski,1,1.05},{V(-4300,-9700,0),1000,420,.70,4.0,0,Ski,0,1.05},{V(-6100,-1700,0),1300,520,-.60,1.7,20,Ski,1,1.05},{V(-3700,8700,0),850,330,.74,3.1,0,Ski,0,1.05},
        {V(-4700,-4300,0),1700,640,.33,5.2,-10,Raft,0,1.1},
        {V(-9300,-9500,0),2700,1200,.055,.6,20,Yacht,0,1.5},{V(-11500,2600,0),3000,1300,-.048,2.2,-16,Yacht,1,1.7},{V(-8600,11800,0),2400,1000,.06,4.4,8,Yacht,2,1.5},{V(-14500,-5200,0),3400,1500,.04,1.1,30,Yacht,1,1.8},
        {V(-12800,7600,0),4300,1500,.095,3.4,-34,Cat,0,1.},{V(-12500,-12000,0),5600,1700,-.075,.3,28,Cat,1,1.}};
    return MakeArrayView(All);
}
void Boat(Batch& M,int Kind,int Paint)                           // bow at local -X, floats with the water at Z=0
{
    constexpr C Dyes[]={Coral,Azure,Yellow};const C K=Dyes[Paint%3];auto Aboard=[&](V At,double High,Folk::EAct Do,int Who,double Yaw=180){const auto Look=Dressed(Who);auto Pose=Folk::Act(Do,Who*1.7,Who);if(High>0)Folk::Perch(Pose,Look,High,Do);Folk::DrawCharacter(M,Look,Pose,FTransform(FRotator(0,Yaw,0),At),2);};
    switch(Kind)
    {
    case Racer:SpeedBoat(M,V(0,0,2),0,1,White,K);Aboard(V(43,-21,51),23,Folk::EAct::Sit,3+Paint);Aboard(V(45,21,51),23,Folk::EAct::SitChat,8+Paint);break;
    case Ski:
    {
        const FSkin Shell(M,ESurf::Plastic);M.Oval(V(-6,0,18),V(108,40,26),White,14,6);RoundBox(M,V(-70,-28,26),V(76,28,44),22,8,K,K,4);RoundBox(M,V(-8,-15,42),V(74,15,62),10,6,Ink,Ink,3);Soft(M,V(-44,0,54),{52,32,24},K,FRotator(12,0,0),8);Rod(M,V(-34,0,58),V(-26,0,80),4,Ink,6);Rod(M,V(-26,-25,82),V(-26,25,82),3,Ink,6);Aboard(V(20,0,30),30,Folk::EAct::Sit,13+Paint);break;
    }
    case Raft:
    {
        const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-190,0,36),4,0x7a5a2c},{V(-170,0,30),20,Yellow},{V(-90,0,17),30,Yellow},{V(60,0,17),30,Yellow},{V(130,0,26),22,Yellow},{V(150,0,34),5,0x7a5a2c}},4),10);for(double E:{-1.,1.})Worm(M,{{V(-120,E*42,8),6,White},{V(-90,E*46,7),13,White},{V(90,E*46,7),13,White},{V(112,E*42,8),6,White}},8);for(int I=0;I<3;++I)Aboard(V(-74+I*62,0,14),33,Folk::EAct::Sit,21+I);Rod(M,V(-188,0,36),V(-520,0,60),1.8,White,4);{const FSpot Spot(M,V(-640,0,0));Boat(M,Racer,Paint);}break;
    }
    case Yacht:
    {
        const FSkin Shell(M,ESurf::Plastic);M.Oval(V(0,0,24),V(250,66,52),White,16,6);RoundBox(M,V(-96,-34,48),V(70,34,82),16,6,White,White,4);Rod(M,V(-40,0,70),V(-40,0,600),5,White,6);
        const FSkin Cloth0(M,ESurf::Cloth);auto Wing=[&](V A,V B,V Top0,double Belly,C Dye){constexpr int N=5;for(int I=0;I<N;++I)for(int J=0;J<3;++J){auto At=[&](int Q,int W){const double T=double(Q)/N,U=W/3.;V Z=FMath::Lerp(FMath::Lerp(A,B,U),Top0,T);Z.Y+=Belly*FMath::Sin(T*PI*.92+.1)*FMath::Sin(U*PI)*(1-T*.5);return Z;};const C Tint=I==2?C(White):Dye;Face(M,At(I,J),At(I,J+1),At(I+1,J+1),At(I+1,J),Tint);Face(M,At(I,J+1),At(I,J),At(I+1,J),At(I+1,J+1),Tint);}};
        Wing(V(-34,0,112),V(176,0,114),V(-36,0,580),52,K);Wing(V(-242,0,70),V(-52,0,98),V(-44,0,540),42,White);break;
    }
    default:                                                     // the fast ferry of the resort: two hulls, two decks, three times the size of ours
    {
        const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){M.Oval(V(0,E*330,40),V(1500,120,120),Navy,20,7);RoundBox(M,V(-1100,E*330-110,110),V(1420,E*330+110,190),90,8,White,White,4);}
        RoundBox(M,V(-900,-430,170),V(1400,430,440),260,20,White,White,6);RoundBox(M,V(-560,-370,440),V(1200,370,690),220,20,White,White,6);RoundBox(M,V(-420,-260,690),V(200,260,860),150,18,White,Coral,6);{const FSkin See(M,ESurf::Glass);Loop(M,V(-900,-430,250),V(1400,430,370),260,4,2,Pane,Pane);Loop(M,V(-560,-370,500),V(1200,370,620),220,4,2,Pane,Pane);Loop(M,V(-420,-260,730),V(200,260,810),150,4,2,Pane,Pane);}
        Loop(M,V(-900,-430,200),V(1400,430,226),260,5,2,Gold,Gold);for(double E:{-1.,1.})RoundBox(M,V(700,E*220-60,690),V(860,E*220+60,960),40,10,Navy,Gold,4);Scallop(M,V(-900,0,470),210);Flag(M,V(1380,0,440),330,160,Coral);const FSkin Shine(M,ESurf::Glow,Steady);Loop(M,V(-902,-432,404),V(1402,432,416),260,6,1,0xffe8b8,0xffe8b8);break;
    }
    }
}
void Wash(Batch& M,double Long,double Wide,double Power)
{
    // UV0 age and place across, UV1 is not there: M_Rival's own copy of the wake takes its measure from UV0 alone.
    constexpr int N=12;M.RawUV=true;for(int I=0;I<=N;++I){const double T=double(I)/N,W=Wide*(.45+T*1.9);for(double E:{-1.,0.,1.}){const int Q=M.Vertex(V(T*Long,E*W,6),V::UpVector,0xffffff,P(T,E));M.Col[Q].A=uint8(255*Power*(I?1.:0.));}if(I)for(int S=0;S<2;++S){const int B=(I-1)*3+S;M.TriangleIndex(B,B+3,B+4);M.TriangleIndex(B,B+4,B+1);}}
}
void Balloon(Batch& M,int I)
{
    constexpr C Dyes[][2]={{Coral,Yellow},{Azure,White},{Violet,Rose}};const auto& D=Dyes[I%3];{const FSkin Cloth0(M,ESurf::Cloth);constexpr int N=16,R=9;for(int K=0;K<N;++K)for(int J=0;J<R;++J){auto At=[&](int A,int B){const double T=double(B)/R*PI*.93,Q=FMath::Sin(T)*(T>PI*.5?1.-.16*FMath::Square((T-PI*.5)/(PI*.43)):1.),W=A*2*PI/N;return V(FMath::Cos(W)*Q*430,FMath::Sin(W)*Q*430,FMath::Cos(T)*(T>PI*.5?620:430));};const V A=At(K,J+1),B=At(K+1,J+1),E=At(K+1,J),F=At(K,J);Panel(M,A,B,E,F,A.GetSafeNormal(),B.GetSafeNormal(),D[K/2%2],D[K/2%2]);}}
    const FSkin Shell(M,ESurf::Wood);RoundBox(M,V(-70,-70,-860),V(70,70,-760),14,5,0xa8713e,0x6b4527,3);const FSkin Rope0(M,ESurf::Plastic);for(double X:{-62.,62.})for(double Y:{-62.,62.})Rod(M,V(X,Y,-764),V(X*1.3,Y*1.3,-590),3,Ink,3);{const FSkin Shine(M,ESurf::Glow,Swell+.3);Lathe(M,V(0,0,-720),{{22,0,0xffd070},{0,90,0xff8a3a}},8);}
}
void Blimp(Batch& M)
{
    {const FSkin Shell(M,ESurf::Plastic);M.Oval(V::ZeroVector,V(1500,430,430),Fleece,28,14);for(int I=0;I<4;++I){const FSpot Fin(M,V(1180,0,0),FRotator(0,0,I*90+45));Soft(M,V(130,0,390),{430,26,330},Coral,FRotator(-14,0,0),10);}RoundBox(M,V(-420,-90,-520),V(260,90,-400),60,14,White,White,5);}
    for(double E:{-1.,1.})for(int I=0;I<16;++I){const double A=-900+I*112,B=A+112;auto On=[&](double X,double Z){const double Q=FMath::Sqrt(FMath::Max(0.,1-FMath::Square(X/1500)-FMath::Square(Z/430)));return V(X,E*(Q*430+7),Z);};Glow(M,On(A,-120),On(B,-120),On(B,150),On(A,150),V(0,E,0),0xffffff,Screen+10,I/16.,(I+1)/16.);}
}
void Chute(Batch& M,C K)
{
    const V Top(260,0,1150);{const FSkin Cloth0(M,ESurf::Cloth);constexpr int N=12;for(int I=0;I<N;++I)for(int J=0;J<4;++J){auto At=[&](int A,int B){const double T=B/4.*PI*.5,W=A*2*PI/N;return Top+V(FMath::Cos(W)*FMath::Sin(T)*230,FMath::Sin(W)*FMath::Sin(T)*230,FMath::Cos(T)*150);};const V A=At(I,J+1),B=At(I+1,J+1),D=At(I+1,J),E=At(I,J);const V NA=(A-Top).GetSafeNormal(),NB=(B-Top).GetSafeNormal();Panel(M,A,B,D,E,NA,NB,I%2?C(White):K,I%2?C(White):K);Panel(M,A,B,D,E,-NA,-NB,Shade(I%2?C(White):K,.7),Shade(I%2?C(White):K,.7));}}
    const FSkin Shell(M,ESurf::Plastic);const V Seat=Top-V(0,0,330);for(int I=0;I<6;++I)Rod(M,Top+Rad(I*PI/3,226),Seat+V(0,0,130),1.6,White,3);Rod(M,Seat+V(0,0,90),V(0,0,60),1.8,White,3);const auto Look=Dressed(33);auto Pose=Folk::Act(Folk::EAct::Cheer,1.3,5);Folk::DrawCharacter(M,Look,Pose,FTransform(FRotator(0,180,0),Seat-V(0,0,60)),2);
}
void Shaft(Batch& M,C K)
{
    M.RawUV=true;for(int Blade=0;Blade<3;++Blade){const FQuat Roll(V::ForwardVector,Blade*PI/3.);int Last=0;for(int I=0;I<=10;++I){const double T=I/10.,Half=FMath::Lerp(60.,1500.,T);const int A=M.Pos.Num();for(int R=-1;R<=1;++R)M.Vertex(Roll.RotateVector(V(T*14000,R*Half,0)),V::UpVector,K,{T,double(R)});if(I)for(int R=0;R<2;++R){M.TriangleIndex(Last+R,Last+R+1,A+R+1);M.TriangleIndex(Last+R,A+R+1,A+R);}Last=A;}}
}
void Bay(Batch& M)
{
    // Tiles to the waterline and height of the bed, as in BuildShore. Lies a hand above the open sea, like the lagoons of the islets.
    // Where it ends it is as deep as the open sea, so that no edge shows.
    M.RawUV=true;constexpr int N=96,R=34;for(int I=0;I<=N;++I)for(int J=0;J<=R;++J){const double Y=-12900+25800.*I/N,T=-1.4+J*.24,Out0=T<2?T:T+FMath::Square(T-2)*.55,Deep=Out0+18*FMath::SmoothStep(9600.,12700.,FMath::Abs(Y))*FMath::SmoothStep(.2,1.6,Out0);M.Vertex(V(Edge(Y)-Out0*Unit,Y,13),V::UpVector,0x2cc0c6,P(-Deep,FMath::Max(-160.,-Deep*60)));}
    for(int I=0;I<N;++I)for(int J=0;J<R;++J){const int A=I*(R+1)+J,B=A+R+1;M.TriangleIndex(A,B+1,A+1);M.TriangleIndex(A,B,B+1);}
}
}
