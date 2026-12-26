#include "IslandTraffic.h"
#include "IslandCoach.h"
#include "IslandRiders.h"

// Shapes of everything that moves on the road, on the water and in the air. Local -X is the front.
namespace Tide::Clay::Fleet
{
using namespace Kit;
using Folk::EAct;
// ---- hulls ----
void Hull(Batch& M,TArrayView<const FRib> Given,C Low0,C Band,C High,double Line0,C DeckPaint,double Wall)
{
    const FSkin Shell(M,ESurf::Plastic);
    // A fair curve through the ribs that were given: three more between every two.
    TArray<FRib,TInlineAllocator<48>> R;
    {
        const int G=Given.Num(),More=M.Detail?4:1;auto Field=[&](int I,int F){const auto& Q=Given[I];return F==0?Q.Deck:F==1?Q.Water:F==2?Q.Rim:Q.Keel;};
        auto Slope0=[&](int I,int F){if(I==0)return (Field(1,F)-Field(0,F))/(Given[1].X-Given[0].X);if(I==G-1)return (Field(G-1,F)-Field(G-2,F))/(Given[G-1].X-Given[G-2].X);const double H0=Given[I].X-Given[I-1].X,H1=Given[I+1].X-Given[I].X,D0=(Field(I,F)-Field(I-1,F))/H0,D1=(Field(I+1,F)-Field(I,F))/H1;return (D0*H1+D1*H0)/(H0+H1);};
        for(int I=0;I+1<G;++I)for(int J=0;J<More;++J)
        {
            const double T=double(J)/More,H=Given[I+1].X-Given[I].X;double Out[4];for(int F=0;F<4;++F)Out[F]=FMath::CubicInterp(Field(I,F),Slope0(I,F)*H,Field(I+1,F),Slope0(I+1,F)*H,T);R.Add({Given[I].X+H*T,FMath::Max(.6,Out[0]),FMath::Max(.4,Out[1]),Out[2],Out[3]});
        }
        R.Add(Given[G-1]);
    }
    const int N=R.Num();const double Long=R[N-1].X-R[0].X,Cap=FMath::Clamp(Wall*.16,1.4,3.4);
    auto Q=[&](int I,int Row,double E)
    {
        const auto& B=R[I];switch(Row){case 0:return V(B.X,0,B.Keel);case 1:return V(B.X,E*B.Water*.84,B.Keel*.5);case 2:return V(B.X,E*B.Water,3);case 3:return V(B.X,E*FMath::Lerp(B.Water,B.Deck,.62),Line0);default:return V(B.X,E*B.Deck,B.Rim);}
    };
    auto Strip=[&](TFunctionRef<V(int)> A,TFunctionRef<V(int)> B,V Look,C KA,C KB)
    {
        // Two rows along the boat. Look says roughly where they face.
        const int Base=M.Pos.Num();for(int I=0;I<N;++I){const V D=A(FMath::Min(N-1,I+1))-A(FMath::Max(0,I-1));V Nn=V::CrossProduct(D,B(I)-A(I)).GetSafeNormal();if(Nn.IsNearlyZero())Nn=Look;if((Nn|Look)<0)Nn=-Nn;M.Vertex(A(I),Nn,KA);M.Vertex(B(I),Nn,KB);}
        for(int I=0;I+1<N;++I){const int S=Base+I*2;Sew(M,S,S+1,S+3,S+2);}
    };
    for(double E:{-1.,1.})
    {
        for(int Row=0;Row<4;++Row){const C K=Row<2?Low0:Row==2?Band:High;Strip([&](int I){return Q(I,Row,E);},[&](int I){return Q(I,Row+1,E);},V(-.2,E,Row<1?-1.:0.),Shade(K,.95),K);}
        // White line over the water, a rubber strake below the rim, the bulwark inside, the capping on top.
        const double Boot=FMath::Clamp(Wall*.18,1.4,3.6);Strip([&](int I){return Q(I,2,E)+V(0,E*.5,0);},[&](int I){V T=FMath::Lerp(Q(I,2,E),Q(I,3,E),Boot/FMath::Max(1.,Line0-3));return T+V(0,E*.5,0);},V(-.2,E,0),White,White);
        {TArray<V,TInlineAllocator<48>> Belt;for(int I=1;I<N;++I){const double T=FMath::Clamp((R[I].Rim-Wall*.62-Line0)/FMath::Max(1.,R[I].Rim-Line0),.1,.9);Belt.Add(FMath::Lerp(Q(I,3,E),Q(I,4,E),T)+V(0,E*.6,0));}Pipe(M,Belt,FMath::Clamp(Wall*.13,1.2,3.4),Rubber0,6);}
        auto In=[&](int I){return E*FMath::Max(.3,R[I].Deck-4);};Strip([&](int I){return V(R[I].X,In(I),R[I].Rim-Wall);},[&](int I){return V(R[I].X,In(I),R[I].Rim);},V(0,-E,0),Shade(High,.82),Shade(High,.95));
        auto Edge=[&](int I,double Off,double Up){return V(R[I].X-(I?0.:Cap),E*FMath::Max(.2,R[I].Deck+Off),R[I].Rim+Up);};
        Strip([&](int I){return Edge(I,Cap*.9,-Cap*.6);},[&](int I){return Edge(I,Cap*.9,Cap*.7);},V(0,E,0),Shade(White,.88),White);Strip([&](int I){return Edge(I,Cap*.9,Cap*.7);},[&](int I){return Edge(I,-4-Cap*.6,Cap*.7);},V(0,0,1),White,White);Strip([&](int I){return Edge(I,-4-Cap*.6,Cap*.7);},[&](int I){return Edge(I,-4-Cap*.6,-Cap*.6);},V(0,-E,0),White,Shade(White,.85));
        // Plates of a steel ship.
        if(Long>520)for(double X=R[0].X+130;X<R[N-1].X-30;X+=118){int I=1;while(I<N-1&&R[I].X<X)++I;Seam(M,{Q(I,2,E)+V(0,E*.6,5),Q(I,3,E)+V(0,E*.6,0),Q(I,4,E)+V(0,E*.6,-5)},V(0,E,0),1.5,Shade(High,.80));}
    }
    {const auto& F=R[0];const double Thick=FMath::Max(2.,F.Deck);Rod(M,V(F.X+Thick*.4,0,F.Keel*.5),V(F.X+Thick*.4,0,Line0),Thick*.8,Band,8,Thick);Rod(M,V(F.X+Thick*.4,0,Line0),V(F.X+Thick*.4,0,F.Rim),Thick,High,8);}   // the stem, where the two sides meet
    const auto& Z=R[N-1];Face(M,V(Z.X,-Z.Deck,Z.Rim),V(Z.X,-Z.Water*.84,Z.Keel*.5),V(Z.X,Z.Water*.84,Z.Keel*.5),V(Z.X,Z.Deck,Z.Rim),High);Seam(M,{V(Z.X+.4,-Z.Deck*.86,Z.Rim-Wall*.7),V(Z.X+.4,Z.Deck*.86,Z.Rim-Wall*.7)},V(1,0,0),FMath::Clamp(Wall*.2,1.2,4.),Band);
    Strip([&](int I){return V(R[I].X,-FMath::Max(.3,R[I].Deck-4),R[I].Rim-Wall);},[&](int I){return V(R[I].X,FMath::Max(.3,R[I].Deck-4),R[I].Rim-Wall);},V(0,0,1),DeckPaint,DeckPaint);
    if(M.Detail)
    {
        // Seams of the deck run from stem to stern, each as long as there is room for it.
        const double Most=[&]{double W=0;for(const auto& B:R)W=FMath::Max(W,B.Deck-4);return W;}(),Step=Most>90?26.:Most>50?11.:8.;for(double Y=Step*.5;Y<Most;Y+=Step)for(double E:{-1.,1.}){TArray<V,TInlineAllocator<48>> Line;for(int I=0;I<N;++I)if(R[I].Deck-4>Y+1)Line.Add(V(R[I].X,E*Y,R[I].Rim-Wall+.35));if(Line.Num()>1)Seam(M,Line,V::UpVector,Most>90?1.6:.9,Shade(DeckPaint,.80));}
    }
}
void Beacon(Batch& M,V At,C K,double R){const FSkin Shine(M,ESurf::Glow);Spark(M,At,R,K);}

static void FerryBoat(Batch& M)
{
    static const FRib Ribs[]={{-650,8,4,136,-16},{-612,70,34,131,-46},{-540,134,88,125,-60},{-430,178,146,119,-66},{-260,202,182,114,-68},{0,208,196,111,-68},{300,208,197,110,-66},{500,202,188,112,-56},{590,190,170,115,-40}};
    Hull(M,MakeArrayView(Ribs),0x24505e,Teal,White,44,0x8fb6b4,20);
    // Rubbing strake, doors on both sides amidships, anchor.
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){TArray<V,TInlineAllocator<12>> Belt;for(int I=2;I<9;++I)Belt.Add(V(Ribs[I].X,E*(Ribs[I].Deck+1),84));Pipe(M,Belt,6,0x35495a,6);Soft(M,V(20,E*209,70),{128,5,86},0x35495a,FRotator::ZeroRotator,2);Soft(M,V(20,E*211,70),{112,5,74},Teal,FRotator::ZeroRotator,2);Soft(M,V(-560,E*126,84),{20,10,26},Ink,FRotator(0,E*22,0),4);}}
    // Saloon: one long ribbon of glass.
    const V Lo(-396,-160,90),Hi(486,160,238);
    {
        const FSkin Coat(M,ESurf::Plastic);RoundBox(M,Lo,Hi,46,6,White,0xdfe6e7,5);Loop(M,V(Lo.X,Lo.Y,112),V(Hi.X,Hi.Y,126),46,1.4,1,Teal,Teal);Loop(M,V(Lo.X-4,Lo.Y-4,232),V(Hi.X+4,Hi.Y+4,244),50,3,8,White,White);
    }
    {const FSkin Clear(M,ESurf::Glass);Loop(M,V(Lo.X,Lo.Y,146),V(Hi.X,Hi.Y,208),46,1.6,1,Pane,Pane);}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<12;++I)for(double E:{-1.,1.})Soft(M,V(-330+I*68,E*161.6,177),{7,5,64},White,FRotator::ZeroRotator,1.4);for(double Y:{-70.,0.,70.})Soft(M,V(Lo.X-1.6,Y,177),{5,7,64},White,FRotator::ZeroRotator,1.4);}
    // Sun deck with benches, awning and rails.
    {const FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);Soft(M,V(150,0,245),{600,286,6},Decking,FRotator::ZeroRotator,2);}
    for(double E:{-1.,1.})Railing(M,V(-120,E*152,246),V(470,E*152,246),60,White,8,0xb7dfec);Railing(M,V(474,-148,246),V(474,148,246),60,White,4,0xb7dfec);
    for(int I=0;I<4;++I)for(double E:{-1.,1.}){const V Q(110+I*88,E*66,248);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(0,0,24),{34,92,6},White,FRotator::ZeroRotator,2);Soft(M,Q+V(16,0,46),{6,92,34},Teal,FRotator(-10,0,0),2);for(double Y:{-34.,34.})Soft(M,Q+V(0,Y,11),{24,5,22},Steel,FRotator::ZeroRotator,1);}
    {const FSkin Shell(M,ESurf::Plastic);for(double X:{84.,250.,424.})for(double E:{-1.,1.})Rod(M,V(X,E*134,246),V(X,E*134,450),3.4,White,6);for(int I=0;I<8;++I)Soft(M,V(254,-131+I*37.4,454-FMath::Square((I-3.5)/3.5)*9),{366,37.6,5},I%2?C(White):C(Teal),FRotator(0,0,(I-3.5)*2.2),1.4);}
    // Her name on both sides, to be read from the shore.
    static const TCHAR Name[]={TEXT('潮'),TEXT('汐'),TEXT('岛')};
    for(double E:{-1.,1.}){{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(306,E*155,281),{224,5,54},Teal,FRotator::ZeroRotator,2);}for(int I=0;I<3;++I)Harbour::Letter(M,Name[I],V(306+E*(I-1)*64,E*159,260),42,2,White,White,E*-90);}
    // Wheelhouse, funnel, mast.
    const V Wl(-346,-108,240),Wh(-132,108,350);{const FSkin Coat(M,ESurf::Plastic);RoundBox(M,Wl,Wh,28,6,White,White,4);RoundBox(M,Wl+V(-26,-14,108),Wh+V(14,14,14),30,5,Teal,White,4);}{const FSkin Clear(M,ESurf::Glass);Loop(M,V(Wl.X,Wl.Y,278),V(Wh.X,Wh.Y,332),28,1.6,1,Pane,Pane);}
    {const FSkin Shell(M,ESurf::Plastic);for(double Y:{-64.,-22.,22.,64.})Soft(M,V(Wl.X-1.4,Y,305),{4,5,56},White,FRotator::ZeroRotator,1);for(double X:{-300.,-240.,-180.})for(double E:{-1.,1.})Soft(M,V(X,E*109.4,305),{5,4,56},White,FRotator::ZeroRotator,1);}
    {
        const V Fl(-88,-40,240),Fh(-6,40,432);const FSkin Coat(M,ESurf::Plastic);RoundBox(M,Fl,Fh,18,6,Teal,Ink,4);Loop(M,V(Fl.X,Fl.Y,398),V(Fh.X,Fh.Y,416),18,1.2,1,Ink,Ink);for(int D:{Left,Right})SignIcon(M,SideOf(Fl,Fh,D),41,112,1.6,56,6,White);
        const V Foot(-206,0,364);Rod(M,Foot,Foot+V(16,0,132),5,White,6);Rod(M,Foot+V(10,-38,84),Foot+V(10,38,84),2.6,White,5);Soft(M,Foot+V(-10,0,64),{10,78,10},White,FRotator(0,24,0),3);M.Oval(Foot+V(66,0,20),V(26,26,24),White,12,7);Rod(M,Foot+V(66,0,-4),Foot+V(66,0,8),8,White,6);
    }
    for(double E:{-1.,1.})for(int I=0;I<2;++I){const FSkin Shell(M,ESurf::Plastic);Rod(M,V(-58+I*62.,E*142,262),V(-14+I*62.,E*142,262),17,White,10);RubberRing(M,V(-330+I*560.,E*164,196),18,6,Coral,White,FRotator(0,0,90));}
    {const FSkin Cloth0(M,ESurf::Cloth);const V Q(580,0,112);{const FSkin Shell(M,ESurf::Plastic);Rod(M,Q,Q+V(16,0,110),2.4,White,5);}Flap(M,Q+V(16,0,106),Q+V(82,4,100),Q+V(80,4,62),Q+V(12,0,66),Coral,.1,.5);}
    Beacon(M,V(-190,0,502),0xfff3d0,8);Beacon(M,V(-352,-112,346),0xff4a3a,7);Beacon(M,V(-352,112,346),0x4dff8a,7);
    {const FSkin Shine(M,ESurf::Glow);Loop(M,V(Lo.X-2,Lo.Y-2,226),V(Hi.X+2,Hi.Y+2,230),48,2,1,0xfff0cc,0xfff0cc);for(double E:{-1.,1.})Rod(M,V(80,E*138,443),V(430,E*138,443),2.2,0xffe6ae,4);Soft(M,V(-640,0,122),{8,20,10},0xfff6dc,FRotator::ZeroRotator,3);}
}
// A booked company outing brings its own banner and balloons.
static void Party0(Batch& M)
{
    constexpr C Dyes[]={Coral,Yellow,Teal,Azure,0xff9fb5};
    for(double E:{-1.,1.}){const FSkin Cloth0(M,ESurf::Cloth);Flap(M,V(-120,E*157,304),V(176,E*157,304),V(176,E*157,256),V(-120,E*157,256),Coral,.02,.10);const FFace F=E<0?FFace{V(-120,-159,256),V(1,0,0),V(0,-1,0)}:FFace{V(176,159,256),V(-1,0,0),V(0,1,0)};for(int I=0;I<5;++I)PlateOn(M,F,28+I*50,58+I*50,14,34,.6,I%2?C(White):C(Yellow));}
    for(int I=0;I<11;++I)
    {
        const V O(462-Noise(I,1,4)*20,(I-5)*25.,300),Q=O+V(20,0,30)+V((Noise(I,2,4)-.5)*50,(Noise(I,3,4)-.5)*40,120+Noise(I,4,4)*80);{const FSkin Line0(M,ESurf::Cloth);Rod(M,O,Q,.7,White,3);}const FSkin Shell(M,ESurf::Plastic);M.Oval(Q+V(0,0,16),V(16,16,20),Dyes[I%5],9,7);
    }
}
// Hangs on the side of the ferry and folds down onto the landing stage. The hinge is the origin, the ramp lies along local -X.
static void Ramp0(Batch& M)
{
    {const FSkin Plate(M,ESurf::Metal);Soft(M,V(-66,0,0),{136,108,6},Alu,FRotator::ZeroRotator,1.6);for(int I=0;I<7;++I)Soft(M,V(-14-I*18.,0,4),{4,96,2},Steel,FRotator::ZeroRotator,.6);}
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){for(double X:{-8.,-124.})Rod(M,V(X,E*52,2),V(X,E*52,58),2.4,White,5);Rod(M,V(-8,E*52,58),V(-124,E*52,58),2.4,White,5);Soft(M,V(-66,E*54,3),{136,5,9},Yellow,FRotator::ZeroRotator,1.4);}
}
// Windows of a wheelhouse: a frame, a pane that mirrors the sky, two streaks of light.
static void Port0(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Round,C Frame0)
{
    {const FSkin Shell(M,ESurf::Plastic);Plaque(M,F,A0-2.4,A1+2.4,Z0-2.4,Z1+2.4,Round+1.6,0,1.4,.9,Frame0);}const V Up0n=(F.N*.5+V(0,0,.86)).GetSafeNormal();{const FSkin Clear(M,ESurf::Glass);Plaque(M,F.At(A0,Z0),F.At(A1,Z0),F.At(A1,Z1),F.At(A0,Z1),Round,0,1.4,1.7,.2,Smoked,&Up0n,F.N);}
    if(!M.Detail)return;const FSkin Shell(M,ESurf::Plastic);const double W=A1-A0,H=Z1-Z0;for(int I=0;I<2;++I)Seam(M,{F.At(A0+W*(.16+I*.16),Z0+H*.16,1.9),F.At(A0+W*(.36+I*.16),Z0+H*.84,1.9)},F.N,I?1.2:2.6,0x9fcdec);
}
// Hung on ropes from the rail.
static void Dangle(Batch& M,V Rail,V Out,double Down,double R){{const FSkin Rope(M,ESurf::Cloth);Rod(M,Rail,Rail+Out*(R*.35)-V(0,0,Down-R*.8),1,0xe9dcb8,4);}Tyre(M,Rail+Out*1-V(0,0,Down),Out,R);}
void WorkBoat(Batch& M,C K,C Trim)
{
    static const FRib Ribs[]={{-196,4,2,104,-6},{-172,36,16,97,-24},{-120,66,42,82,-34},{-40,78,66,66,-38},{70,80,70,58,-38},{150,74,62,58,-30},{178,68,54,60,-22}};
    Hull(M,MakeArrayView(Ribs),0x9c3f36,K,K,26,0xb9a98c,13);constexpr double Deck=45;const V Lo(-74,-40,Deck),Hi(26,40,142);
    {
        // Wheelhouse with a coaming, a band under the windows, a brow, a door on each side.
        const FSkin Coat(M,ESurf::Plastic);Stack(M,{{-77,29,-43,43,13,Deck,Shade(White,.7)},{-77,29,-43,43,13,Deck+6,Shade(White,.86)},{-74,26,-40,40,12,Deck+8,White},{-74,26,-40,40,12,78,White},{-74,26,-40,40,12,78,Trim==White?K:Trim},{-74,26,-40,40,12,85,Trim==White?K:Trim},{-74,26,-40,40,12,85,White},{-74,26,-40,40,12,137,White},{-74,26,-40,40,12,137,Shade(White,.7)},{-92,40,-48,48,15,139,Shade(Trim,.86)},{-93,41,-49,49,16,141,Trim},{-93,41,-49,49,16,146,Trim},{-88,36,-44,44,14,149.4,Shade(Trim,1.05)}},true,4);
    }
    {const FFace F=SideOf(Lo,Hi,Front);for(int I=0;I<3;++I)Port0(M,F,7+I*23,25.4+I*23,48,79,4,Rubber0);for(int D:{Left,Right}){const FFace G=SideOf(Lo,Hi,D);const bool Flip=D==Right;auto A=[&](double Q){return Flip?100-Q:Q;};Port0(M,G,FMath::Min(A(10),A(34)),FMath::Max(A(10),A(34)),48,79,4,Rubber0);const FSkin Coat(M,ESurf::Plastic);const double D0=FMath::Min(A(44),A(70)),D1=FMath::Max(A(44),A(70));Plaque(M,G,D0,D1,9,82,5,0,1.6,.9,Shade(White,.94));Port0(M,G,D0+5,D1-5,50,75,4,Rubber0);Soft(M,G.At(Flip?D0+3.4:D1-3.4,38,2.6),{6,2,1.8},Chrome,FRotator::ZeroRotator,.6);for(double Z:{18.,70.})Hinge(M,G.At(Flip?D1-.6:D0+.6,Z,1.6),5,Steel);RubberRing(M,G.At(A(86),62,3),10,3.2,Coral,White,FRotator(0,0,90));}
     Port0(M,SideOf(Lo,Hi,Back),28,52,50,76,4,Rubber0);}
    // On the roof: mast with rungs, radar on its bracket, dome, raft in its drum, horn, search light.
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(-10,0,148),{{8,0,Shade(White,.8)},{8,2,White},{4.4,4,White},{3.4,60,White},{3,104,White},{0,106,White}},10);for(int I=0;I<7;++I)Rod(M,V(-10,-6,158+I*11),V(-10,6,158+I*11),.9,White,5);Rod(M,V(-10,-30,232),V(-10,30,232),1.8,White,7);for(double E:{-1.,1.})for(double Y:{16.,29.})Rod(M,V(-10,E*Y,232),V(-10,E*Y,232+(Y>20?30:18)),.6,White,4);
    Soft(M,V(-23,0,198),{24,9,2.4},White,FRotator::ZeroRotator,.8);Lathe(M,V(-30,0,199),{{5,0,Steel},{5,5,White},{3,7,White}},10);Soft(M,V(-30,0,208),{5,46,5},White,FRotator(0,24,0),2);Lathe(M,V(-58,-24,148),{{8,0,White},{9.6,2,White},{9.6,8,White},{7,13,White},{0,16,White}},14);
    {const FSpot Lie(M,V(18,-22,158),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,-16,White},{7.4,-15,White},{8.4,-13,White},{8.4,-.6,White},{8.9,0,Ink},{8.4,.6,White},{8.4,13,White},{7.4,15,White},{0,16,White}},14);}for(double X:{8.,28.})Soft(M,V(X,-22,150.4),{3,20,4},Steel,FRotator::ZeroRotator,.8);
    {const FSpot Search(M,V(-70,20,158),FRotator(80,0,0));Lathe(M,V::ZeroVector,{{4,-7,Ink},{7,0,Ink},{7.4,3,Chrome},{6,3,0xfff2c8},{0,4,0xfff6dc}},12);}Rod(M,V(-70,20,148),V(-70,20,154),1.6,Ink,6);
    // Gallows at the stern, two booms with their stays, blocks and wires.
    auto Arm=[&](V A,V B,double R){Rod(M,A,B,R,Yellow,9);};for(double E:{-1.,1.}){Arm(V(56,E*31,Deck),V(56,E*31,170),3.2);Flange(M,V(56,E*31,Deck),8,3.2,Steel);Arm(V(56,E*30,58),V(66,E*104,210),2.8);Rod(M,V(-10,0,234),V(66,E*104,208),.7,Ink,4);Rod(M,V(56,E*31,168),V(66,E*104,208),.6,Ink,4);Soft(M,V(66,E*103,203),{5,5,9},Steel,FRotator::ZeroRotator,1.4);Rod(M,V(66,E*103,199),V(70,E*60,Deck+20),.5,Ink,4);Pipe(M,{V(56,E*31,120),V(74,E*31,96),V(92,E*31,Deck)},2.2,Yellow,8);
        // Otter boards hang below the gallows.
        Soft(M,V(98,E*62,84),{34,4,30},0x8a5a34,FRotator(0,0,E*6),1.2);for(double Z:{74.,94.})Soft(M,V(98,E*64.4,Z),{35,1.4,4},Steel,FRotator(0,0,E*6),.5);}Arm(V(56,-34,168),V(56,34,168),3.4);for(double Y:{-14.,14.}){Soft(M,V(56,Y,161),{5,5,9},Steel,FRotator::ZeroRotator,1.4);Rod(M,V(56,Y,157),V(122,Y,86),.6,Ink,4);}
    // Net drum between its cheeks, the net wound in thick turns; winch in front of it.
    {const FSpot Drum(M,V(124,0,68),FRotator(0,0,90));TArray<FTurn,TInlineAllocator<40>> T;for(int I=0;I<=14;++I){const double Z=-32+I*64./14;const C N0=I%3==0?0x48b8a2:I%3==1?0x2f9f8a:0x278574;T.Add({17.5+2.4*Noise(I,2,5),Z,N0});if(I<14)T.Add({14.5+2*Noise(I,3,5),Z+2.3,Shade(N0,.8)});}Lathe(M,V::ZeroVector,T,16);for(double E:{-1.,1.})Lathe(M,V(0,0,E*35.5),{{0,-2,Steel},{24,-2,Steel},{25,-1,Steel},{25,1,Steel},{24,2,Steel},{8,2,Steel},{8,4,Ink},{0,4.4,Ink}},20);}for(double E:{-1.,1.}){Rod(M,V(110,E*41,Deck),V(124,E*41,70),2.6,Steel,7);Rod(M,V(138,E*41,Deck),V(124,E*41,70),2.6,Steel,7);}
    {const FSpot W0(M,V(78,0,62),FRotator(0,0,90));Lathe(M,V::ZeroVector,{{0,-20,Ink},{9,-19,Ink},{9,-16,Ink},{5,-15,Steel},{7,-12,0x8f9aa1},{7,-2,0x8f9aa1},{9,-1.6,Ink},{9,1.6,Ink},{7,2,0x8f9aa1},{7,12,0x8f9aa1},{5,15,Steel},{9,16,Ink},{9,19,Ink},{0,20,Ink}},14);}Soft(M,V(78,0,52),{22,44,8},Shade(K,.8),FRotator::ZeroRotator,1.6);
    // Hatch, crates of fish, floats on a line, boxes on the fore deck, windlass and anchor, a rail round the bow.
    Stack(M,{{34,52,-18,18,3,Deck,Shade(White,.8)},{34,52,-18,18,3,Deck+7,White},{33,53,-19,19,3,Deck+8,Steel},{33,53,-19,19,3,Deck+10,Alu}},true);for(int I=0;I<5;++I)M.Oval(V(148+I%2*9,-30+I*15,Deck+9),V(8.4),I%2?C(White):C(0xff8a3d),10,7);{const TGuardValue<int> Simple(M.Detail,0);for(int I=0;I<3;++I)PlasticCrate(M,V(-104+I*3,-30+I*30,Deck+5),I*7,I%2?C(Yellow):C(Azure),0xa9c4d2,I);PlasticCrate(M,V(-104,-14,Deck+32),94,White,0xa9c4d2,8);}
    {const V Q(-146,0,Deck+18);Soft(M,Q,{16,26,10},Steel,FRotator::ZeroRotator,2);const FSpot W0(M,Q+V(0,0,8),FRotator(0,0,90));Lathe(M,V::ZeroVector,{{0,-17,Ink},{6,-16,Ink},{4,-12,Ink},{6,-9,Ink},{6,9,Steel},{4,12,Ink},{6,16,Ink},{0,17,Ink}},12);}for(int I=0;I<7;++I)M.Oval(V(-154-I*3.4,0,Deck+25+I*4.2),I%2?V(2.4,1,1.8):V(2.4,2,1),Steel,6,4);
    {TArray<V,TInlineAllocator<12>> Rail0;for(int E:{-1,1})for(int J=0;J<4;++J){const int I=E<0?3-J:J;constexpr double X[]={-190,-172,-142,-104},W0[]={7,33,54,68},Z0[]={104,98,90,79};Rail0.Add(V(X[I],E*W0[I],Z0[I]+26));Rod(M,V(X[I],E*W0[I],Z0[I]),V(X[I],E*W0[I],Z0[I]+26),1.1,Chrome,6);}Pipe(M,Rail0,1.4,Chrome,7);for(V& Q:Rail0)Q.Z-=12;Pipe(M,Rail0,.9,Chrome,6);}
    for(double E:{-1.,1.}){for(int I=0;I<4;++I)Dangle(M,V(-66+I*54,E*(77+I*.6-(I==0?1.4:0)),66-I*2.6),V(0,E,0),30,12);Soft(M,V(-164,E*36,78),{18,3,3},Steel,FRotator(-8,E*-32,0),.8);Rod(M,V(-160,E*39,84),V(-162,E*38,66),1.6,Steel,6);}
    Beacon(M,V(-10,0,256),0xfff3d0,4.6);Beacon(M,V(-88,-46,153),0xff4a3a,3.6);Beacon(M,V(-88,46,153),0x4dff8a,3.6);Beacon(M,V(62,0,174),0xffe6b0,4);{const FSkin Shine(M,ESurf::Glow);for(double Y:{-20.,20.})Soft(M,V(38,Y,144),{4,12,5},0xfff2cc,FRotator::ZeroRotator,1.4);}
}
static void CargoShip0(Batch& M)
{
    static const FRib Ribs[]={{-520,8,4,132,-14},{-488,62,34,126,-40},{-420,112,80,114,-52},{-300,138,122,100,-56},{0,144,134,92,-56},{260,144,134,92,-56},{430,138,124,96,-48},{500,128,108,100,-36}};
    Hull(M,MakeArrayView(Ribs),0x8c3a34,0x2a5f9e,0x2f6fb5,40,0x7f8d94,16);constexpr C Dyes[]={Coral,Teal,Yellow,Azure,White,0x35495a},Hullb=0x2f6fb5;int N=0;
    // Boxes in their cell guides: posts, rails, the doors of the last row.
    for(int I=0;I<5;++I)for(double E:{-1.,1.})for(int H=0;H<1+(I+int(E>0))%3;++H,++N)
    {
        const V O(-330+I*108.,E*62,78+H*98.);const C K=Dyes[(N*5+I)%6],Edge=Shade(K,.82);{const FSkin Rib(M,ESurf::Ribbed,0,V::UpVector);Soft(M,O+V(0,0,48),{97,115,92},K,FRotator::ZeroRotator,1.6);}
        const FSkin Shell(M,ESurf::Plastic);for(double X:{-49.,49.})for(double Y:{-58.,58.})Soft(M,O+V(X,Y,48),{5,5,95},Edge,FRotator::ZeroRotator,.8);for(double Z:{3.,93.}){for(double X:{-49.,49.})Soft(M,O+V(X,0,Z),{4,112,5},Edge,FRotator::ZeroRotator,.8);for(double Y:{-58.,58.})Soft(M,O+V(0,Y,Z),{94,4,5},Edge,FRotator::ZeroRotator,.8);}
    }
    {const FSkin Shell(M,ESurf::Plastic);for(int I=1;I<=5;++I)for(double E:{-1.,1.})Soft(M,V(-384+I*108.,E*124,100),{6,5,50},Yellow,FRotator::ZeroRotator,1);Stack(M,{{-392,226,-128,128,6,66,0x5e6c74},{-392,226,-128,128,6,76,0x74828a}});}
    // Quarters: three floors with portholes and doors, the bridge with its wings over them.
    const V Lo(268,-112,80),Hi(440,112,240);
    {
        const FSkin Coat(M,ESurf::Plastic);Stack(M,{{265,443,-115,115,16,76,Shade(White,.7)},{265,443,-115,115,16,86,Shade(White,.85)},{268,440,-112,112,14,88,White},{268,440,-112,112,14,236,White},{268,440,-112,112,14,236,Shade(White,.7)},{250,446,-140,140,16,238,Shade(White,.85)},{250,446,-140,140,16,243,White},{252,444,-138,138,15,244,0x9fb0b8}},true);
        Stack(M,{{254,400,-136,136,14,244,White},{252,400,-138,138,14,262,White},{252,400,-138,138,14,310,White},{252,400,-138,138,14,310,Shade(White,.7)},{238,412,-148,148,18,316,Shade(Azure,.85)},{236,414,-150,150,20,319,Azure},{236,414,-150,150,20,326,Azure},{240,410,-146,146,18,330,White},{262,390,-120,120,14,334,White}},true);
        for(int F0=0;F0<2;++F0)for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(Lo,Hi,D,&L);const double Z=8+(F0+1)*50.;Seam(M,{F.At(14,Z,.2),F.At(L-14,Z,.2)},F.N,1.4,Shade(White,.8));}
    }
    for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(Lo,Hi,D,&L);const int Count=D==Front||D==Back?4:3;for(int F0=0;F0<3;++F0)for(int I=0;I<Count;++I){const double At=L*(I+.5)/Count;if(D!=Front&&D!=Back&&F0==0&&I==1){const FSkin Coat(M,ESurf::Plastic);Plaque(M,F,At-12,At+12,8,46,3,0,2,.8,Shade(White,.92));Hinge(M,F.At(At-11,18,2.2),5,Steel);Hinge(M,F.At(At-11,38,2.2),5,Steel);continue;}Port0(M,F,At-8,At+8,18+F0*50.,34+F0*50.,7.6,Shade(Azure,.8));}}
    for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(V(252,-138,244),V(400,138,310),D,&L);const int Count=D==Front?9:D==Back?7:5;for(int I=0;I<Count;++I)Port0(M,F,8+(L-16)*(I+.06)/Count,8+(L-16)*(I+.94)/Count,24,56,3,Rubber0);}
    {
        // Rails round both decks, a stair, two boats in their davits, funnel with a band, mast with radar.
        const FSkin Shell(M,ESurf::Plastic);auto Rail1=[&](V A,V B,int Posts){for(double Z:{34.,18.})Rod(M,A+V(0,0,Z),B+V(0,0,Z),Z>30?1.6:1,White,6);for(int I=0;I<=Posts;++I){const V Q=FMath::Lerp(A,B,double(I)/Posts);Rod(M,Q,Q+V(0,0,34),1.3,White,6);}};Rail1(V(404,-136,243),V(442,-136,243),2);Rail1(V(442,-136,243),V(442,136,243),6);Rail1(V(442,136,243),V(404,136,243),2);Rail1(V(244,-142,330),V(244,142,330),7);
        for(double E:{-1.,1.}){for(double X:{312.,396.}){Pipe(M,{V(X,E*113,150),V(X,E*136,172),V(X,E*140,206)},3,White,8);Rod(M,V(X,E*138,204),V(X,E*138,186),1,Ink,5);}Worm(M,Curve({{V(296,E*138,172),1,0xff8a3d},{V(308,E*138,170),11,0xff8a3d},{V(354,E*138,168),14,0xff7a3d},{V(400,E*138,170),11,0xff8a3d},{V(412,E*138,172),1,0xff8a3d}},4),14,V(1,.9,1.05));Soft(M,V(354,E*138,181),{52,17,9},White,FRotator::ZeroRotator,3);}
        Stack(M,{{416,484,-40,40,14,100,Shade(Azure,.8)},{418,482,-38,38,14,104,Azure},{420,480,-36,36,14,300,Azure},{420,480,-36,36,14,300,White},{420,480,-36,36,14,326,White},{420,480,-36,36,14,326,Azure},{422,478,-35,35,14,350,Azure},{419,481,-38,38,15,352,Ink},{419,481,-38,38,15,368,Ink},{426,474,-31,31,12,370,Shadow0}});for(double Y:{-14.,14.})Lathe(M,V(450,Y,366),{{9,0,Steel},{9,18,Steel},{7.4,18.4,Ink},{6.6,8,Shadow0},{0,8,Shadow0}},14);for(int D:{Left,Right})Louvres(M,SideOf(V(420,-36,104),V(480,36,350),D),12,48,120,172,8,Shade(Azure,.9));
        Lathe(M,V(326,0,332),{{14,0,Shade(White,.8)},{14,4,White},{7,8,White},{5,60,White},{3.4,108,White},{0,110,White}},12);for(double Z:{44.,74.})Rod(M,V(326,-40+Z*.2,332+Z),V(326,40-Z*.2,332+Z),2,White,7);Soft(M,V(310,0,390),{26,16,3},White,FRotator::ZeroRotator,1);Lathe(M,V(304,0,391),{{7,0,Steel},{7,7,White},{4,9,White}},10);Soft(M,V(304,0,403),{7,64,7},White,FRotator(0,18,0),2.4);Lathe(M,V(372,-80,333),{{13,0,White},{16,3,White},{16,14,White},{12,24,White},{0,29,White}},16);LadderUp(M,V(405,-90,244),V(405,-90,326),V(1,0,0),White,false);
        // Windlass, hatch and anchors at the bow.
        const V Q(-448,0,116);for(double E:{-1.,1.}){const FSpot W0(M,Q+V(0,E*24,12),FRotator(0,0,90));Lathe(M,V::ZeroVector,{{0,-13,Ink},{13,-12,Ink},{13,-9,Ink},{8,-8,Steel},{8,8,Steel},{13,9,Ink},{13,12,Ink},{0,13,Ink}},14);Soft(M,V(-478,E*52,104),{8,7,30},Ink,FRotator(12,E*-34,0),2);}Soft(M,Q+V(6,0,4),{34,84,9},Shade(Hullb,.8),FRotator::ZeroRotator,2);for(double E:{-1.,1.})for(double X:{-400.,470.})for(double Dx:{-8.,8.})Lathe(M,V(X+Dx,E*(X<0?96.:112.),X<0?108.:98.),{{4.4,0,Yellow},{4,11,Yellow},{6,12,Yellow},{6,15,Yellow},{0,16,Yellow}},10);
    }
    for(double E:{-1.,1.})for(int I=0;I<5;++I)Dangle(M,V(-250+I*130,E*(145-FMath::Abs(I-2)*.6),96),V(0,E,0),44,17);
    Beacon(M,V(326,0,446),0xfff3d0,7);Beacon(M,V(252,-138,332),0xff4a3a,6);Beacon(M,V(252,138,332),0x4dff8a,6);
}
static void Trawler(Batch& M,C K,C Trim){WorkBoat(M,K,Trim);}
static void Tow(Batch& M)                                          // banana boat with three friends
{
    // Welded bands, seat pads with their straps, a nose cone with the towing eye, floats tied on by webbing.
    const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-190,0,36),4,0x7a5a2c},{V(-170,0,30),20,Yellow},{V(-90,0,17),30,Yellow},{V(60,0,17),30,Yellow},{V(130,0,26),22,Yellow},{V(150,0,34),5,0x7a5a2c}},4),16);for(double E:{-1.,1.}){Worm(M,{{V(-126,E*42,9),.4,Shade(White,.8)},{V(-120,E*42,8),6,White},{V(-100,E*45,7),12,White},{V(-84,E*46,7),13,White},{V(-60,E*46,7),13,White},{V(-60,E*46,7),13.4,Coral},{V(-52,E*46,7),13.4,Coral},{V(-52,E*46,7),13,White},{V(48,E*46,7),13,White},{V(48,E*46,7),13.4,Coral},{V(56,E*46,7),13.4,Coral},{V(56,E*46,7),13,White},{V(84,E*46,7),13,White},{V(104,E*43,8),8,White},{V(114,E*41,9),.4,Shade(White,.8)}},14);for(double X:{-72.,-6.,60.})Soft(M,V(X,E*30,17),{13,20,2},Ink,FRotator(0,0,E*-16),.7);}
    for(int I=0;I<4;++I){const double X=-118+I*62;TArray<V,TInlineAllocator<12>> Ring;for(int J=0;J<=9;++J){const double A=-.5+J*(PI+1)/9;Ring.Add(V(X,-FMath::Cos(A)*30.2,17+FMath::Sin(A)*30.2));}Seam(M,Ring,V(0,0,1),2,0xd99a1c);}
    for(int I=0;I<3;++I){Pipe(M,{V(-102+I*62,-19,38),V(-108+I*62,-15,60),V(-109+I*62,0,63),V(-108+I*62,15,60),V(-102+I*62,19,38)},2,Ink,7);Rod(M,V(-109+I*62,-8,62.6),V(-109+I*62,8,62.6),2.8,Coral,8);Stack(M,{{-92+I*62.,-62+I*62.,-15,15,7,42,Shade(Ink,.9)},{-92+I*62.,-62+I*62.,-15,15,7,47.4,Ink},{-88+I*62.,-66+I*62.,-11,11,6,48.6,Shade(Ink,1.4)}});}
    Lathe(M,V(-186,0,33),{{6,-2,Steel},{6,6,Steel},{0,7,Steel}},8);Rod(M,V(-188,0,36),V(-442,0,64),1.4,White,5);                   // tow rope
}
static void JetSki(Batch& M,C K)
{
    // Hull with a chine, raised saddle with stitching, cowl with a dash, mirrors, mats for the feet, jet at the stern.
    static const FRib Ribs[]={{-104,3,2,46,4},{-84,24,14,44,-6},{-40,36,28,36,-12},{20,38,32,32,-12},{74,34,28,34,-8},{88,30,24,34,-4}};Hull(M,MakeArrayView(Ribs),White,K,White,18,Shade(Ink,1.3),5);
    const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-20,80,-19,19,9,28,Shade(K,.8)},{-20,78,-17,17,9,42,K},{-16,76,-15,15,8,46,K},{-14,75,-14.6,14.6,8,46,Ink},{-14,75,-15.4,15.4,8,50,Ink},{-11,72,-13,13,7,55,Shade(Ink,1.15)},{-6,67,-8,8,5,57,Shade(Ink,1.3)}});for(double X:{12.,34.})Seam(M,{V(X,-12.6,55.4),V(X,0,57.3),V(X,12.6,55.4)},V::UpVector,1.1,K);Soft(M,V(76,0,56),{10,26,4},Shade(Ink,1.2),FRotator(-24,0,0),1.6);
    {const FSpot Nose(M,V(-46,0,40),FRotator(11,0,0));Stack(M,{{-38,30,-20,20,12,-6,Shade(K,.8)},{-37,30,-19,19,13,4,K},{-28,26,-14,14,10,13,K},{-14,20,-9,9,7,18,Shade(K,1.05)}});for(double E:{-1.,1.}){Seam(M,{V(-34,E*10,6),V(-10,E*14.6,9),V(24,E*17,6)},V(0,E*.6,1),2.4,White);Louvres(M,FFace{V(E<0?4:22,E*18.4,-2),V(E<0?1:-1,0,0),V(0,E,0)},0,18,1,8,3,Shade(K,.7));}}
    Soft(M,V(-22,0,62),{14,24,3},Ink,FRotator(-34,0,0),1.2);{const FSkin Shine(M,ESurf::Glow);Soft(M,V(-20.6,0,64),{7,12,1},0x8fe3f0,FRotator(-34,0,0),.4);}{const FSkin Clear(M,ESurf::Glass);const V Up0n(-.4,0,.9);Plaque(M,V(-38,-14,57),V(-38,14,57),V(-26,10,73),V(-26,-10,73),5,0,0,.8,.4,Smoked,&Up0n,-V::ForwardVector);}
    Rod(M,V(-24,0,56),V(-18,0,73),3,Ink,9);Pipe(M,{V(-6,-26,76),V(-14,-15,76),V(-17,0,74),V(-14,15,76),V(-6,26,76)},1.6,Steel,8);for(double E:{-1.,1.}){Rod(M,V(-10,E*20,76),V(-4,E*28.6,76),2.4,Rubber0,8);Rod(M,V(-40,E*17,52),V(-38,E*25,63),1,Ink,5);Soft(M,V(-38,E*27,65),{4,9,7},K,FRotator::ZeroRotator,1.8);for(int I=0;I<4;++I)Soft(M,V(6+I*17,E*25,32),{12,9,1.6},Rubber0,FRotator::ZeroRotator,.6);}
    {const FSpot Jet(M,V(88,0,12),FRotator(-90,0,0));Lathe(M,V::ZeroVector,{{11,-4,Steel},{11,3,Steel},{8,6,Ink},{5,5,Shadow0},{0,2,Shadow0}},14);}Pipe(M,{V(88,-14,20),V(97,-12,22),V(97,12,22),V(88,14,20)},1.4,Chrome,7);
}
static void Yacht(Batch& M,C Stripe,C Sheet)
{
    static const FRib Ribs[]={{-250,4,2,58,-10},{-216,30,16,56,-24},{-140,56,42,50,-34},{0,66,56,46,-40},{130,60,50,46,-34},{200,48,38,48,-22}};Hull(M,MakeArrayView(Ribs),Stripe,White,White,20,Decking,8);
    {
        // Cabin with long ports and a hatch, a cockpit with benches, wheel and winches, a pulpit, lifelines on their posts.
        const FSkin Coat(M,ESurf::Plastic);Stack(M,{{-99,63,-37,37,15,38,Shade(White,.75)},{-98,62,-36,36,15,41,White},{-94,58,-32,32,14,64,White},{-90,54,-29,29,13,69,White},{-80,44,-22,22,10,71.6,White}});for(double E:{-1.,1.}){for(int I=0;I<3;++I){const double X=-78+I*46;const V A(X,E*34.4,48),B(X+34,E*34.4,48),D(X+31,E*32.6,61),F(X+5,E*32.6,61);const V Up0n=V(0,E*.5,.86);Plaque(M,A,B,D,F,5,-1.6,0,1,.6,Rubber0,nullptr,V(0,E,0));const FSkin Clear(M,ESurf::Glass);Plaque(M,A,B,D,F,4,0,1,1.4,.2,Smoked,&Up0n,V(0,E,0));}Soft(M,V(-20,E*26,71),{128,2,2.4},Panel,FRotator::ZeroRotator,.8);}
        Stack(M,{{-84,-60,-12,12,3,69,Shade(White,.85)},{-84,-60,-12,12,3,73,White}},true);{const FSkin Clear(M,ESurf::Glass);Plaque(M,V(-81,-9,73.4),V(-63,-9,73.4),V(-63,9,73.4),V(-81,9,73.4),2,0,0,.4,.2,Smoked,nullptr,V::UpVector);}Soft(M,V(52,0,64),{24,26,16},Shade(White,.92),FRotator::ZeroRotator,2);Plaque(M,V(64.4,-9,50),V(64.4,9,50),V(64.4,9,70),V(64.4,-9,70),2,0,0,.4,.2,Panel,nullptr,V::ForwardVector);
        Lathe(M,V(-40,0,70),{{7,0,Steel},{7,2,Alu},{4.6,4,White},{4.4,200,White},{3.6,488,White},{0,490,White}},12);for(double Z:{210.,360.})for(double E:{-1.,1.}){Rod(M,V(-40,0,Z),V(-36,E*30,Z+4),1.4,White,6);Rod(M,V(-36,E*30,Z+4),V(-40,0,556),.5,Steel,4);Rod(M,V(-36,E*30,Z+4),V(-34,E*58,50),.5,Steel,4);}
        Rod(M,V(-38,0,102),V(170,0,106),3.4,White,10);Rod(M,V(170,0,105),V(174,0,105),3.8,Ink,9);Rod(M,V(-40,0,78),V(24,0,102),1.6,Steel,7);Rod(M,V(-246,0,58),V(-40,0,540),.7,Steel,4);Rod(M,V(196,0,48),V(-40,0,556),.7,Steel,4);for(int I=0;I<2;++I)Rod(M,V(120,I*4-2,102),V(116,I*4-2,56),.7,White,4);
        const FSpot Post0(M,V(150,0,44));Lathe(M,V::ZeroVector,{{7,0,White},{6,24,White},{8,28,White},{0,32,White}},10);{const FSpot Turn0(M,V(-8,0,34),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{17,-1,Chrome},{18.4,0,Chrome},{17,1,Chrome},{15.8,0,Chrome},{17,-1,Chrome}},24);for(int I=0;I<6;++I)Rod(M,V::ZeroVector,Rad(I*PI/3,17),.7,Chrome,4);}
    }
    {const FSkin Coat(M,ESurf::Plastic);constexpr double X[]={-238,-196,-140,-70,0,70,140,194},W0[]={15,36,54,60,63,61,56,47},Z0[]={58,55,50,48,46,46,46,48};for(double E:{-1.,1.}){TArray<V,TInlineAllocator<10>> A,B;for(int I=0;I<8;++I){const V Q(X[I],E*W0[I],Z0[I]);Rod(M,Q,Q+V(0,0,24),.8,Chrome,5);A.Add(Q+V(0,0,24));B.Add(Q+V(0,0,13));}Pipe(M,A,.45,White,4);Pipe(M,B,.4,White,4);Lathe(M,V(96,E*46,50),{{6,0,Steel},{5,3,Chrome},{4,7,Chrome},{5,9,Chrome},{0,10,Steel}},12);for(double Q:{-40.,70.})Worm(M,{{V(Q,E*64,42),.4,White},{V(Q,E*65,38),4,Ink},{V(Q,E*66,34),5.6,White},{V(Q,E*66,18),5.6,White},{V(Q,E*65,13),3,Ink},{V(Q,E*65,11),.4,Ink}},10);}Pipe(M,{V(-238,-15,82),V(-252,-6,84),V(-252,6,84),V(-238,15,82)},1.2,Chrome,7);}
    // Two full sails that belly out to one side.
    const FSkin Cloth0(M,ESurf::Cloth);auto Wing=[&](V A,V B,V Top,double Belly,C K)
    {
        constexpr int N=7;const int S=M.Pos.Num();auto At=[&](int I,int J){const double T=double(I)/N,W=double(J)/N;const V Low=FMath::Lerp(A,B,W);V Q=FMath::Lerp(Low,Top,T);Q.Y+=Belly*FMath::Sin(T*PI*.92+.1)*FMath::Sin(W*PI)*(1-T*.5);return Q;};
        for(double Way:{1.,-1.})for(int I=0;I<=N;++I)for(int J=0;J<=N;++J){const V U=At(I,FMath::Min(N,J+1))-At(I,FMath::Max(0,J-1)),W=At(FMath::Min(N,I+1),J)-At(FMath::Max(0,I-1),J);M.Vertex(At(I,J)+V(0,Way*.4,0),V::CrossProduct(W,U).GetSafeNormal()*Way,I==4||I==5?Sheet:C(0xfbfbf7));}
        const int L=(N+1)*(N+1);for(int I=0;I<N;++I)for(int J=0;J<N;++J){const int Q=S+I*(N+1)+J;M.TriangleIndex(Q,Q+N+1,Q+N+2);M.TriangleIndex(Q,Q+N+2,Q+1);const int R=Q+L;M.TriangleIndex(R,R+N+2,R+N+1);M.TriangleIndex(R,R+1,R+N+2);}
    };
    Wing(V(-34,0,112),V(164,0,114),V(-36,0,540),46,Sheet);Wing(V(-236,0,70),V(-52,0,98),V(-44,0,500),38,Sheet);{const FSkin Tape(M,ESurf::Plastic);for(int I=1;I<6;++I){const double T=I/6.2;Seam(M,{FMath::Lerp(V(164,-1.4,114),V(-36,-1.4,540),T),FMath::Lerp(V(164,-4,114),V(-36,-4,540),T)+V(-26*(1-T),0,2)},V(0,-1,0),2,0xd9dedf);}}
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){Soft(M,V(140,E*34,47),{98,24,18},White,FRotator::ZeroRotator,3);for(int I=0;I<3;++I)Soft(M,V(108+I*32,E*34,58),{30.6,21,5},Shade(Sheet,.95),FRotator::ZeroRotator,2);}
}

static void MiniBus(Batch& M)
{
    // Electric island shuttle: a ribbon of windows, one wide door on the kerb side, batteries on the roof.
    FCoach B;B.X0=-152;B.X1=150;B.Half=52;B.Sill=18;B.Waist=74;B.Top=156;B.Nose=30;B.Tail=14;B.Corner=12;B.Lean=4;B.Edge=11;B.Crown=2.6;B.Rake=13;B.Back=2;B.Hub=20.5;B.Arch=26;B.Axles={-98,94};B.Side=White;B.Skirt=Teal;B.Lid=White;
    B.Body(M);B.Wheels(M,21.5,16,White);B.Stripe(M,66,71,Yellow);const FSkin Shell(M,ESurf::Plastic);
    Windscreen(M,B.Ahead(-41,82,.2),B.Ahead(41,82,.2),B.Ahead(38,133,.2),B.Ahead(-38,133,.2),V(-1,0,.2),2,true,8);for(double E:{0.,1.}){Seam(M,{B.Ahead(-30+E*36,84,1.8),B.Ahead(-8+E*36,112,1.8)},V(-1,0,.2),1.6,Rubber0);}
    Plaque(M,B.Ahead(-38,137,.2),B.Ahead(38,137,.2),B.Ahead(36,150,.2),B.Ahead(-36,150,.2),4,0,-.4,1.2,.8,Rubber0,nullptr,V(-1,0,.2));{const FSkin Shine(M,ESurf::Glow);Plaque(M,B.Ahead(-32,139.4,1),B.Ahead(20,139.4,1),B.Ahead(20,147.6,1),B.Ahead(-32,147.6,1),1,0,.4,.8,.2,0xffd35a,nullptr,V(-1,0,.2));Plaque(M,B.Ahead(24,139.4,1),B.Ahead(33,139.4,1),B.Ahead(33,147.6,1),B.Ahead(24,147.6,1),1,0,.4,.8,.2,0x8fe3f0,nullptr,V(-1,0,.2));}
    for(double E:{-1.,1.})
    {
        // Side windows, the upper pane of each one slides. The door is on the right, that is -Y.
        const double Edges[]={-116,-72,-68,-20,-14,36,40,90,94,132};for(int I=0;I<5;++I)
        {
            const double A=Edges[I*2],D=Edges[I*2+1];if(E<0&&I==1)continue;B.Glass(M,E,A,D,82,134,I?0:8,0,I?2:1);if(I)Seam(M,{B.On(A+3,117,E,1.3),B.On(D-3,117,E,1.3)},V(0,E,0),1.4,Rubber0);
        }
        if(E<0)
        {
            B.Cut(M,E,{{-70,19},{-70,138},{-18,138},{-18,19}},1.8);for(int I=0;I<2;++I)Windscreen(M,B.On(-67+I*24,26,E),B.On(-46+I*24,26,E),B.On(-46+I*24,134,E),B.On(-67+I*24,134,E),V(0,E,.05),1,false,3);Rod(M,B.On(-47,50,E,2),B.On(-47,100,E,2),1.2,Yellow,6);Rod(M,B.On(-41,50,E,2),B.On(-41,100,E,2),1.2,Yellow,6);B.Panel(M,E,-68,-20,18.6,22.6,.6,1.6,Yellow);
        }
        for(double X:{-6.,46.})B.Cut(M,E,{{X,30},{X,62},{X+44,62},{X+44,30},{X,30}},1.1,Shade(Teal,.6));B.Handle(M,E,20,55);Louvres(M,SideOf(V(0,-49.4,0),V(100,49.4,60),E<0?Left:Right),E<0?106.:-32.,E<0?132.:-6.,32,56,5,Shade(Teal,.85));
        HeadLamp(M,B.Ahead(E*37,48),V(-1,E*.4,.05),19,12);{const FSkin Shine(M,ESurf::Glow);Soft(M,B.Ahead(E*37,36,.6),{3,14,4},Amber,FRotator(0,E*-22,0),1.4);for(double X:{-40.,20.,62.})B.Panel(M,E,X-3,X+3,21,24,.8,.9,Amber);}
        TailLamp(M,B.Behind(E*42,62),V(1,E*.4,0),9,30);Pipe(M,{B.On(-132,132,E),B.On(-150,130,E,6),B.On(-154,118,E,10)},1.4,Rubber0,6);Stack(M,{{-157,-149,E*62-5.,E*62+5.,3,98,Rubber0},{-158,-148,E*62-6.,E*62+6.,4,101,Rubber0},{-158,-148,E*62-6.,E*62+6.,4,115,Rubber0},{-156,-150,E*62-4.,E*62+4.,3,118,Rubber0}},true);
    }
    // Face and back.
    Stack(M,{{B.X0-4,B.X0+16,-46,46,14,12,Shade(Rubber0,.9)},{B.X0-5,B.X0+16,-47,47,14,14,Rubber0},{B.X0-5,B.X0+16,-47,47,14,28,Rubber0},{B.X0-3,B.X0+16,-45,45,13,31,Shade(Rubber0,1.15)}});NumberPlate(M,V(B.X0-4.8,0,21),V(-1,0,0));SignIcon(M,FFace{B.Ahead(16,40,.6),V(0,-1,0),V(-1,0,0)},16,17,.2,24,6,White);
    Windscreen(M,B.Behind(-36,86,.2),B.Behind(36,86,.2),B.Behind(35,132,.2),B.Behind(-35,132,.2),V(1,0,.1),3,false,7);Seam(M,{B.Behind(-32,34,.4),B.Behind(-32,60,.4),B.Behind(32,60,.4),B.Behind(32,34,.4),B.Behind(-32,34,.4)},V(1,0,0),1.2,Shade(Teal,.55));Louvres(M,FFace{B.Behind(-24,40),V(0,1,0),V(1,0,0)},0,48,0,14,4,Shade(Teal,.85));Stack(M,{{B.X1-14,B.X1+4,-46,46,10,12,Shade(Rubber0,.9)},{B.X1-14,B.X1+5,-47,47,10,14,Rubber0},{B.X1-14,B.X1+5,-47,47,10,28,Rubber0},{B.X1-14,B.X1+3,-45,45,9,30,Shade(Rubber0,1.15)}});NumberPlate(M,V(B.X1+4.8,0,21),V(1,0,0));{const FSkin Shine(M,ESurf::Glow);Soft(M,B.Behind(0,142,.6),{2,40,4},LampRed,FRotator::ZeroRotator,1);}
    // Roof: cooling unit, battery case, hatch, all with their seams.
    const double Z=B.Top+B.Crown-.6;Stack(M,{{-62,8,-33,33,8,Z-2,0xc9d3d7},{-64,10,-35,35,9,Z+2,0xdfe6e8},{-64,10,-35,35,9,Z+8,0xdfe6e8},{-58,4,-29,29,7,Z+11.6,White}});for(double X:{-44.,-10.}){Lathe(M,V(X,0,Z+11),{{13,0,Rubber0},{13,1.6,Rubber0},{11,1.8,Shadow0},{0,1.4,Shadow0}},16);for(int I=0;I<4;++I)Rod(M,V(X,0,Z+12.6)-Rad(I*PI/4,12),V(X,0,Z+12.6)+Rad(I*PI/4,12),.6,Steel,3);}
    Stack(M,{{24,104,-36,36,7,Z-2,0xc9d3d7},{22,106,-38,38,8,Z+1,White},{22,106,-38,38,8,Z+7,White},{26,102,-34,34,7,Z+9.4,White}});for(int I=1;I<4;++I)Seam(M,{V(22+I*21,-34,Z+9.8),V(22+I*21,34,Z+9.8)},V::UpVector,1.4,0xb7c2c6);{const FSkin Cells(M,ESurf::Solar);for(int I=0;I<4;++I)Plaque(M,V(25+I*21,-31,Z+9.4),V(42+I*21,-31,Z+9.4),V(42+I*21,31,Z+9.4),V(25+I*21,31,Z+9.4),1,0,0,.8,.3,0x24427a,nullptr,V::UpVector);}Stack(M,{{116,136,-14,14,4,Z-2,0xc9d3d7},{115,137,-15,15,5,Z+1.6,White},{117,135,-13,13,4,Z+3.4,White}});
}
static void Cleaner(Batch& M)
{
    // Compact street sweeper: round brushes in front, a big glass cab, the tank behind with its suction hose.
    FCoach B;B.X0=-94;B.X1=-14;B.Half=42;B.Sill=17;B.Waist=46;B.Top=112;B.Nose=20;B.Tail=6;B.Corner=9;B.Lean=4;B.Edge=9;B.Rake=12;B.Hub=17.5;B.Arch=22;B.Axles={-52};B.Side=HiVis;B.Skirt=HiVis;B.Lid=White;B.Body(M);B.Wheels(M,18,13,White);const FSkin Shell(M,ESurf::Plastic);
    Windscreen(M,B.Ahead(-32,48,.2),B.Ahead(32,48,.2),B.Ahead(29,101,.2),B.Ahead(-29,101,.2),V(-1,0,.2),2,true,7);Seam(M,{B.Ahead(-8,50,1.8),B.Ahead(10,82,1.8)},V(-1,0,.2),1.5,Rubber0);for(double E:{-1.,1.}){B.Glass(M,E,-78,-26,50,100,8,0);B.Cut(M,E,{{-22,26},{-22,103},{-70,103},{-82,50},{-80,42}});B.Handle(M,E,-28,45);WingMirror(M,B.On(-80,66,E),E,Rubber0,1.2);HeadLamp(M,B.Ahead(E*26,36),V(-1,E*.3,0),14,9);}
    Stack(M,{{-98,-80,-37,37,9,14,Rubber0},{-99,-80,-38,38,10,16,Rubber0},{-99,-80,-38,38,10,25,Rubber0},{-97,-80,-36,36,9,27,Shade(Rubber0,1.2)}});NumberPlate(M,V(-98.8,0,20),V(-1,0,0),18);
    // Tank with a lid, ribs, a stripe, the fan inlet and a hazard border.
    FCoach T;T.X0=-13;T.X1=110;T.Half=44;T.Sill=22;T.Waist=48;T.Top=100;T.Nose=6;T.Tail=8;T.Corner=5;T.Lean=2;T.Edge=10;T.Hub=17.5;T.Arch=22;T.Axles={66};T.Side=White;T.Skirt=0xe4eaec;T.Lid=White;T.Body(M);T.Wheels(M,18,13,White);T.Stripe(M,54,64,HiVis);
    for(double E:{-1.,1.}){for(double X:{18.,50.,82.})T.Cut(M,E,{{X,46},{X,92}},1.4,0xb9c6cb);T.Cut(M,E,{{-8,82},{104,82}},1.4,0xb9c6cb);T.Panel(M,E,-6,34,26,43,2,.9,0xd2dbde);Screws(M,SideOf(V(-6,-T.Half-.2,26),V(34,T.Half+.2,43),E<0?Left:Right),3,37,2.4,14.6,.9);TailLamp(M,T.Behind(E*33,48),V(1,E*.2,0),9,17);}
    for(int I=0;I<6;++I)Plaque(M,T.Behind(-30+I*10,30,.4),T.Behind(-20+I*10,30,.4),T.Behind(-20+I*10,38,.4),T.Behind(-30+I*10,38,.4),0,0,0,.4,.1,I%2?C(White):C(LampRed),nullptr,V(1,0,0));Rod(M,V(111,-36,84),V(111,36,84),1.6,Rubber0,6);NumberPlate(M,T.Behind(0,46,.4),V(1,0,0),18);
    Lathe(M,V(30,0,101),{{22,-2,0xc9d3d7},{23,2,White},{23,5,White},{19,7,White},{19,7,Shadow0},{0,6.4,Shadow0}},18);for(int I=0;I<5;++I)Rod(M,V(30,0,107.4)-Rad(I*PI/5,20),V(30,0,107.4)+Rad(I*PI/5,20),.8,Steel,4);Rod(M,V(30,0,107.4),V(30,0,109),4,Steel,8);
    Pipe(M,{V(70,0,98),V(70,0,108),V(78,0,113),V(108,0,113),V(118,0,106),V(121,0,90),V(121,0,40)},7.6,Rubber0,12);for(double Z:{52.,66.,80.})Lathe(M,V(121,0,Z),{{8,-1,Yellow},{8.8,0,Yellow},{8,1,Yellow}},12);
    // Brushes: a disc of bristles, motor and arm.
    for(double E:{-1.,1.})
    {
        const V O(-114,E*40,2);Rod(M,V(-84,E*32,28),V(-110,E*39,22),3,Steel,8);Rod(M,V(-84,E*30,38),V(-104,E*37,25),1.6,Chrome,6);Lathe(M,O,{{33,0,0xe07a2c},{31,2,0xf08a3a},{24,8,0xf08a3a},{20,10,Shade(0xf08a3a,.8)},{18,11,Rubber0},{17,14,Rubber0},{8,16,Rubber0},{7,23,Steel},{0,24,Steel}},26);for(int I=0;I<22;++I){const double A=I*2*PI/22;Seam(M,{O+Rad(A,19,10.4),O+Rad(A+.16,25,7.6),O+Rad(A+.3,32,1.6)},Rad(A,.5,1),1.2,I%2?C(0xb8591c):C(0xffab66));}
    }
    Soft(M,V(-60,0,9),{58,54,6},Rubber0,FRotator::ZeroRotator,2);SpinLight(M,B.Above(-50,0,.6),Amber,8);SpinLight(M,V(100,-30,100),Amber,6);
}

static void Fogger(Batch& M)
{
    // A small pick-up with a tank and a blower in its bed, against mosquitoes.
    constexpr C Coat0=0xf4f1e6,Band=0x3aa66a;FCoach B;B.X0=-108;B.X1=106;B.Half=46;B.Sill=17;B.Waist=44;B.Top=60;B.Nose=20;B.Tail=6;B.Corner=9;B.Lean=2.6;B.Edge=5;B.Droop=5;B.Bonnet=-66;B.Hub=19;B.Arch=24;B.Axles={-64,62};B.Side=Coat0;B.Skirt=Shade(Coat0,.96);B.Lid=Coat0;B.Body(M);B.Wheels(M,20,14.5,White);B.Stripe(M,46,52,Band);const FSkin Shell(M,ESurf::Plastic);
    FCabin Up;Up.F0=-74;Up.B0=-8;Up.W0=40;Up.Z0=60;Up.F1=-54;Up.B1=-12;Up.W1=35;Up.Z1=96;Up.Round=10;Up.Paint=Coat0;Up.Roof=White;Up.Draw(M,{});
    Seam(M,{B.Above(-74,-33,.3),B.Above(-94,-31,.3),B.Above(-103,-24,.3),B.Above(-103,24,.3),B.Above(-94,31,.3),B.Above(-74,33,.3)},V(-.1,0,1),1.2,Shade(Coat0,.5));
    for(double E:{-1.,1.}){B.Cut(M,E,{{-40,43.5},{-46,57}});B.Cut(M,E,{{-6,19},{-6,57}});B.Cut(M,E,{{-38,19},{-6,19}},1);B.Handle(M,E,-14,55,Shade(Coat0,.7));WingMirror(M,Up.Flank(.15,.12,E),E,Rubber0,1.1);HeadLamp(M,B.Ahead(E*31,42),V(-1,E*.4,.1),14,10);TailLamp(M,B.Behind(E*38,42),V(1,E*.3,0),8,17);}
    Grille(M,B.Ahead(0,40),V(-1,0,.1),36,10,3);Stack(M,{{-112,-94,-41,41,10,11,Rubber0},{-113,-94,-42,42,11,13,Rubber0},{-113,-94,-42,42,11,25,Rubber0},{-111,-94,-40,40,10,27,Shade(Rubber0,1.2)}});NumberPlate(M,V(-112.8,0,19),V(-1,0,0));Stack(M,{{98,111,-42,42,6,12,Rubber0},{98,112,-43,43,7,14,Rubber0},{98,112,-43,43,7,23,Rubber0},{98,110,-41,41,6,25,Shade(Rubber0,1.2)}});NumberPlate(M,V(111.8,0,18.6),V(1,0,0),20);
    // Bed with its ribs, rails and a drop side at the back.
    Plaque(M,V(-4,-38,61.4),V(101,-38,61.4),V(101,38,61.4),V(-4,38,61.4),3,0,0,.8,.3,0x4d5961,nullptr,V::UpVector);for(int I=0;I<7;++I)Soft(M,V(48,-33+I*11.,62.6),{102,3,1.6},0x5d6a73,FRotator::ZeroRotator,.5);for(double E:{-1.,1.}){Soft(M,V(48,E*40,66),{108,4,10},Coat0,FRotator::ZeroRotator,1.2);Pipe(M,{V(-3,E*40,70),V(-3,E*40,82),V(20,E*40,82),V(44,E*40,71)},1.7,Rubber0,7);}Soft(M,V(103,0,66),{4,80,10},Coat0,FRotator::ZeroRotator,1.2);Soft(M,V(105.4,0,55),{1.6,16,3},Rubber0,FRotator::ZeroRotator,.6);
    // Tank on its cradle, blower with a pull start, the nozzle that points backwards and up.
    Tank(M,V(10,-18,82),V(52,-18,82),17,Yellow,White);Stack(M,{{16,62,6,38,4,63,Rubber0},{16,62,6,38,4,67,0xf08a3a},{16,62,6,38,4,88,0xf08a3a},{19,59,9,35,3,91,Shade(0xf08a3a,1.08)}});Louvres(M,SideOf(V(16,6,63),V(62,38,91),Right),6,40,5,22,4,Shade(0xf08a3a,.85));Lathe(M,V(30,22,91),{{7,0,Rubber0},{7,4,Rubber0},{3,5,Rubber0},{0,6,Rubber0}},10);
    Lathe(M,V(78,14,63),{{14,0,Steel},{15,3,Steel},{15,12,Steel},{9,17,Steel},{8,22,Steel}},14);Worm(M,{{V(78,14,83),8,Alu},{V(85,14,94),9,Alu},{V(101,14,103),12,Alu},{V(117,14,110),17,Steel},{V(118,14,110.5),17.6,Rubber0},{V(118.4,14,110.8),13,Shadow0},{V(112,14,107),12,Shadow0}},14);Pipe(M,{V(52,-18,88),V(62,-10,96),V(74,4,92),V(78,10,82)},2.2,Rubber0,7);for(double E:{-1.,1.})Rod(M,V(92,14+E*8,63),V(98,14+E*6,94),1.4,Steel,5);
    SpinLight(M,V(-36,0,103),Amber,8);
}

void Model(Batch& M,EModel Kind)
{
    switch(Kind)
    {
    case EModel::VanTeal:Van(M,V::ZeroVector,0,White,Teal,8);break;
    case EModel::VanYellow:Van(M,V::ZeroVector,0,Yellow,White,8);break;
    case EModel::CarCoral:Car(M,V::ZeroVector,0,Coral);break;
    case EModel::CarCream:Car(M,V::ZeroVector,0,0xf4ead6);break;
    case EModel::Taxi:
        Car(M,V::ZeroVector,0,Teal);{const FSkin Shell(M,ESurf::Plastic);Stack(M,{{0,24,-19,19,3,89,Rubber0},{0,24,-19,19,3,92,Rubber0}});}{const FSkin Shine(M,ESurf::Glow);Stack(M,{{3,21,-17,17,4,92,0xfff0a8},{5,19,-16,16,4,101,0xfff0a8},{8,16,-13,13,3,103,0xfff6cc}});for(double E:{-1.,1.})for(int I=0;I<5;++I)Plaque(M,V(12+E*8.4,-12+I*5.,94.4),V(12+E*8.4,-9.4+I*5.,94.4),V(12+E*7.6,-9.4+I*5.,98),V(12+E*7.6,-12+I*5.,98),.4,0,0,.5,.1,Ink,nullptr,V(E,0,.1));}
        {const FSkin Coat(M,ESurf::Plastic);FCoach B;B.Axles={-63,60};for(double E:{-1.,1.})for(int I=0;I<12;++I)for(int J=0;J<2;++J)if((I+J)%2)B.Panel(M,E,-36+I*5.7,-36+(I+1)*5.7,33+J*3.2,36.2+J*3.2,0,.6,White);}break;
    case EModel::CourierRed:Scooter(M,V::ZeroVector,0,Coral,Yellow);break;
    case EModel::CourierBlue:Scooter(M,V::ZeroVector,0,Azure,Teal);break;
    case EModel::Shuttle:MiniBus(M);break;
    case EModel::Sweeper:Cleaner(M);break;
    case EModel::PoliceCar:Kit::PoliceCar(M,V::ZeroVector,0);break;
    case EModel::FireTruck:FireEngine(M,V::ZeroVector,0);break;
    case EModel::MedicVan:Ambulance(M,V::ZeroVector,0);break;
    case EModel::FogTruck:Fogger(M);break;
    case EModel::Ferry:FerryBoat(M);break;
    case EModel::Party:Party0(M);break;
    case EModel::Ramp:Ramp0(M);break;
    case EModel::CargoShip:CargoShip0(M);break;
    case EModel::TrawlerRed:Trawler(M,Coral,White);break;
    case EModel::TrawlerBlue:Trawler(M,Azure,Yellow);break;
    case EModel::Speedboat:SpeedBoat(M,V(0,0,2),0,1.25,White,Coral);break;
    case EModel::Banana:Tow(M);break;
    case EModel::JetSkiA:JetSki(M,Coral);break;
    case EModel::JetSkiB:JetSki(M,Azure);break;
    case EModel::SailA:Yacht(M,Azure,Coral);break;
    case EModel::SailB:Yacht(M,Coral,Teal);break;
    case EModel::Drone:Kit::Drone(M,V::ZeroVector,0,.3,White);break;
    default:Carton(M,V(0,0,-40),{34,30,26},0);break;
    }
}
// Who sits or stands where. The first ones get on first.
TArrayView<const FRide> Seats(EModel Kind)
{
    static const TArray<FRide> Deck=[]
    {
        TArray<FRide> A;auto Add=[&](V At,double Yaw,EAct Act,double High=0){FRide Q;Q.Seat=At;Q.Yaw=Yaw;Q.Act=Act;Q.High=High;A.Add(Q);};
        // A deckhand at the bow, then the rails and the foredeck where there is something to see, then the benches.
        Add(V(-478,-92,104),200,EAct::Wait);Add(V(-60,-126,249),-90,EAct::Photo);Add(V(-14,-128,249),-78,EAct::LookAround);Add(V(40,126,249),84,EAct::Wave);Add(V(-548,34,110),176,EAct::Point);Add(V(-512,-22,107),190,EAct::Selfie);
        Add(V(66,-124,249),-104,EAct::Chat);Add(V(-6,128,249),96,EAct::LookAround);Add(V(-468,70,104),150,EAct::Phone);Add(V(26,-126,249),-86,EAct::Listen);Add(V(-96,122,249),70,EAct::Photo);
        for(int I=0;I<4;++I)for(double E:{-1.,1.})for(double Y:{-21.,21.})Add(V(106+I*88,E*66+Y,248),180,(I+int(E>0)+int(Y>0))%3==0?EAct::SitPhone:(I+int(Y>0))%2?EAct::SitChat:EAct::Sit,29);
        return A;
    }();
    auto One=[](V At,EAct Act,double High,V Bar,double Lean,double Wide,double Yaw=180){FRide Q;Q.Seat=At;Q.Act=Act;Q.High=High;Q.Bar=Bar;Q.Lean=Lean;Q.Wide=Wide;Q.Yaw=Yaw;return Q;};
    static const FRide Moped[]={One(V(14,0,22),EAct::Sit,36,V(-29,22,81),9,0)},Jet[]={One(V(22,0,28),EAct::Sit,28,V(-26,23,79),22,12)},Smack[]={One(V(94,-46,45),EAct::Wait,0,V::ZeroVector,0,0,150)};
    static const FRide Boat0[]={One(V(43,-21,51),EAct::Sit,23,V(-4,13,82),6,0),One(V(45,21,51),EAct::SitChat,23,V::ZeroVector,0,0)};
    static const FRide Fruit[]={One(V(-74,0,14),EAct::Sit,33,V(-108,13,62),10,26),One(V(-12,0,14),EAct::Sit,33,V(-46,13,62),10,26),One(V(50,0,14),EAct::Sit,33,V(16,13,62),10,26)};
    static const FRide Cockpit[]={One(V(150,-24,39),EAct::Sit,19,V::ZeroVector,0,0,90),One(V(132,24,39),EAct::SitSip,19,V::ZeroVector,0,0,-90)};
    switch(Kind)
    {
    case EModel::Ferry:return Deck;case EModel::CourierRed:case EModel::CourierBlue:return MakeArrayView(Moped);case EModel::JetSkiA:case EModel::JetSkiB:return MakeArrayView(Jet);
    case EModel::TrawlerRed:case EModel::TrawlerBlue:return MakeArrayView(Smack);case EModel::Speedboat:return MakeArrayView(Boat0);case EModel::Banana:return MakeArrayView(Fruit);
    case EModel::SailA:case EModel::SailB:return MakeArrayView(Cockpit);default:return {};
    }
}
double Length(EModel Kind)
{
    switch(Kind){case EModel::CourierRed:case EModel::CourierBlue:return 130;case EModel::Shuttle:return 310;case EModel::Sweeper:return 260;case EModel::Taxi:case EModel::CarCoral:case EModel::CarCream:case EModel::PoliceCar:return 212;case EModel::FireTruck:return 268;default:return 246;}
}
}
