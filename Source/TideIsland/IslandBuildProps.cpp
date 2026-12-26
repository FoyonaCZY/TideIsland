#include "IslandBuildProps.h"
#include "IslandFlora.h"
#include "IslandCoach.h"

namespace Tide::Clay::Kit
{
// ---------------------------------------------------------------- plants

// Grown once per season in IslandPlants.cpp (Potted) and stamped in: real leaves, and cheaper to build than the balls they replace.
void Plant(Batch& M,V At,double Size,int Kind,int Seed,C Flower)
{
    static constexpr int Sorts[]={Flora::PotShrub,Flora::PotBloom,Flora::PotBlades,Flora::PotPalm,Flora::PotReeds};
    const int Sort=Kind==Shrub?Sorts[0]:Kind==Bloom?Sorts[1]:Kind==Blades?Sorts[2]:Kind==Palm?Sorts[3]:Sorts[4];
    Flora::Stamp(M,Flora::Key(Flora::EPlant::Potted,Sort*4+int(Noise(Seed,Kind,17)*3.99),M.SeasonId),FTransform(FRotator(0,Seed*67%360,0),At,V(Size)*(.94+.12*Noise(Seed,3,29))),M.Detail?0:1,Kind==Bloom&&Seed%4==3?Mix(Flower,White,.8):Flower);
}
void Planter(Batch& M,V At,V Size,double Yaw,C K,int Kind,int Seed,C Flower)
{
    // Trough on two feet: a shadow gap, a lip, joints where the moulds met, crumbs of earth.
    const FSpot Spot(M,At,Yaw);const double X=Size.X*.5,Y=Size.Y*.5,Z=Size.Z,Foot0=FMath::Min(4.,Z*.16),Lip=FMath::Min(5.,Z*.2);
    {
        const FSkin Shell(M,ESurf::Paint);
        if(M.Detail){for(double E:{-1.,1.})Soft(M,V(E*X*.68,0,Foot0*.5),{X*.34,Size.Y-7,Foot0+1},Shade(K,.62),FRotator::ZeroRotator,1);Stack(M,{{-X+2.4,X-2.4,-Y+2.4,Y-2.4,4,Foot0-.6,Shade(K,.8)},{-X+1.4,X-1.4,-Y+1.4,Y-1.4,5,Foot0+1,Shade(K,.94)},{-X+.8,X-.8,-Y+.8,Y-.8,5,Z-Lip,K},{-X+.8,X-.8,-Y+.8,Y-.8,5,Z-Lip,Shade(K,.72)},{-X-.6,X+.6,-Y-.6,Y+.6,6,Z-Lip+.6,K},{-X-.6,X+.6,-Y-.6,Y+.6,6,Z-1,K},{-X+.4,X-.4,-Y+.4,Y-.4,5,Z,Shade(K,1.05)},{-X+3.6,X-3.6,-Y+3.6,Y-3.6,3,Z,Shade(K,1.05)},{-X+4,X-4,-Y+4,Y-4,3,Z-4.4,Shade(K,.6)}});}
        else RoundBox(M,V(-X,-Y,0),V(X,Y,Z),5,2.4,K,Shade(K,1.02));
        if(M.Detail&&Size.X>70)for(double E:{-1.,1.})for(int I=1;I<int(Size.X/44);++I){const double Q=-X+I*Size.X/int(Size.X/44);Seam(M,{V(Q,E*(Y-1.1),Foot0+1.6),V(Q,E*(Y-.6),Z-Lip-.4)},V(0,E,0),1,Shade(K,.76));}
    }
    {const FSkin Mould(M,ESurf::Soil);Soft(M,V(0,0,Z-3),V(Size.X-7.4,Size.Y-7.4,5),0x5d4a3c,FRotator::ZeroRotator,1.8);if(M.Detail)for(int I=0;I<int(Size.X/9);++I)Spark(M,V((Noise(I,1,Seed)-.5)*(Size.X-14),(Noise(I,2,Seed)-.5)*(Size.Y-13),Z-.4),1.1+Noise(I,3,Seed)*1.3,I%3?C(0x765e4b):C(0x46372c));}
    const int N=FMath::Max(1,FMath::RoundToInt(Size.X/(Kind==Blades||Kind==Reeds?24.:33.)));const double Scale=FMath::Clamp(Size.Y/38.,.6,1.25);
    for(int I=0;I<N;++I)Plant(M,V(((I+.5)/N-.5)*(Size.X-10),0,Size.Z-3),Scale*(.92+.16*Noise(I,6,Seed)),Kind,Seed+I*3,Flower);
}
void PotPlant(Batch& M,V At,double Size,C K,int Kind,int Seed)
{
    // Pot in its saucer, a band below the rim, earth a little lower than the edge.
    const FSpot Spot(M,At,0,Size);{const FSkin Shell(M,ESurf::Plastic);if(M.Detail)Lathe(M,V::ZeroVector,{{0,0,Shade(K,.7)},{15,0,Shade(K,.7)},{18.6,1,Shade(K,.8)},{19.4,3.4,Shade(K,.86)},{18,3.6,Shade(K,.8)},{14,2,Shade(K,.55)},{13.2,2.4,Shade(K,.8)},{13.6,4,K},{17.4,21,K},{17.4,21,Shade(K,.74)},{18.8,21.6,K},{19.8,29,K},{19.2,30.4,Shade(K,1.05)},{16.6,30.4,Shade(K,1.05)},{16,29.6,Shade(K,.9)},{15.4,26,Shade(K,.6)}},14);else Lathe(M,V::ZeroVector,{{0,0,K},{13,0,K},{19,30,K},{19,30,Shade(K,1.03)},{15,30,Shade(K,1.03)},{15,27,0x5d4a3c},{0,27,0x5d4a3c}},8);}
    if(M.Detail){const FSkin Mould(M,ESurf::Soil);Lathe(M,V::ZeroVector,{{15.6,26,0x5d4a3c},{9,27.6,0x6b5645},{0,28,0x5d4a3c}},12);}
    Plant(M,V(0,0,25),Kind==Palm?.95:.86,Kind,Seed);
}
// ---------------------------------------------------------------- street

void LitterBin(Batch& M,V At,double Yaw,C K)
{
    // Body on a plinth, a door with hinge and lock, a hood with a slot on two sides, an ash plate on top.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);
    Stack(M,{{-16,16,-16,16,6,0,Shadow0},{-16,16,-16,16,6,5,Shadow0}});Stack(M,{{-17.6,17.6,-17.6,17.6,7,4,Shade(K,.75)},{-18.6,18.6,-18.6,18.6,8,5.6,Shade(K,.92)},{-19,19,-19,19,8,53,K},{-18,18,-18,18,7,54,Shade(K,.9)}},true);
    // Four posts carry the hood, so there is a dark opening all around.
    Stack(M,{{-15,15,-15,15,6,52,Shadow0},{-15,15,-15,15,6,64,Shadow0}});for(double X:{-1.,1.})for(double Y:{-1.,1.})Soft(M,V(X*15,Y*15,58),{5,5,11},Shade(K,.9),FRotator::ZeroRotator,1.4);
    Stack(M,{{-19,19,-19,19,8,62,Shade(White,.8)},{-20.6,20.6,-20.6,20.6,9,63.4,0xf0f3f3},{-20.6,20.6,-20.6,20.6,9,66,White},{-17,17,-17,17,8,70,White},{-10,10,-10,10,6,71.4,White}},true);Lathe(M,V(0,0,71),{{7,0,Steel},{7.4,.8,Alu},{6.4,1.4,Alu},{5.8,.6,Shade(Steel,.6)},{0,.6,Shade(Steel,.6)}},16);
    const FFace F=SideOf(V(-19,-19,5),V(19,19,54),Front);Plaque(M,F,5,33,4,45,3,0,.8,.6,Shade(K,1.04));for(double Z:{11.,38.})Hinge(M,F.At(4.4,Z,.8),6,Shade(K,.7));Spark(M,F.At(30.4,25,1.2),1.5,Steel);
    // Pictogram: somebody drops something into a bin.
    Plaque(M,F,13,25,15,22,1,.8,1,.1,White);Plaque(M,F.At(12,24,.9),F.At(26,24,.9),F.At(26,25.6,.9),F.At(12,25.6,.9),.4,0,0,.15,.05,White,nullptr,F.N);Plaque(M,F.At(17,29,.9),F.At(21,29,.9),F.At(21,33,.9),F.At(17,33,.9),1.8,0,0,.15,.05,White,nullptr,F.N);
}
void SortBins(Batch& M,V At,double Yaw,int Count)
{
    // Wheelie bins: a body that narrows downwards, ribs, a lid on its hinge bar, a handle, a coloured label.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);constexpr C Kinds[4]={0x3178c6,0x49a35c,0xd9483b,0x7a858c};
    for(int I=0;I<Count;++I)
    {
        const double Y=(I-(Count-1)*.5)*43;const C K=Kinds[I%4],Deep=Shade(K,.8);
        Stack(M,{{-14.6,13,Y-13.6,Y+13.6,4,6,Deep},{-18.6,17,Y-16.4,Y+16.4,5,58,K},{-18.6,17,Y-16.4,Y+16.4,5,58,Deep},{-20.4,19,Y-18.4,Y+18.4,6,59.4,K},{-20.4,19,Y-18.4,Y+18.4,6,64.6,K}},true);
        {const FSpot Lid(M,V(18,Y,65),FRotator(-3,0,0));Stack(M,{{-40,2,-18.8,18.8,6,0,Shade(K,.7)},{-41,3,-19.4,19.4,7,1,Shade(K,.9)},{-41,3,-19.4,19.4,7,3.6,Shade(K,.94)},{-36,-2,-15,15,8,7.2,Shade(K,1.02)},{-28,-9,-8,8,6,8.2,Shade(K,1.04)}},true);Soft(M,V(-42.4,0,2.2),{4,14,2.4},Shade(K,.9),FRotator::ZeroRotator,.8);for(double E:{-1.,1.})Lathe(M,V(3.6,E*12,.4),{{2.2,-2.4,Deep},{2.2,2.4,Deep}},8);}
        Rod(M,V(23.4,Y-15,60),V(23.4,Y+15,60),1.7,Deep,8);{const FSpot Own(M,V(0,Y,0));const TGuardValue<int> Simple(M.Detail,0);for(double E:{-1.,1.}){Soft(M,V(20,E*13,60.4),{8,3,4.6},Deep,FRotator::ZeroRotator,1);Wheel(M,V(15,E*18.6,7),7,5,Shade(Steel,1.1));}}Rod(M,V(15,Y-17,7),V(15,Y+17,7),1.2,Steel,6);
        const FFace F{V(-14.8,Y+20,6),V(0,-1,0),V(-1,0,-.076)};auto On=[&](double A,double Z,double D){return V(-14.6-Z*.0765-D,Y+20-A,6+Z);};for(double A:{9.,31.})Seam(M,{On(A,5,.3),On(A,49,.3)},V(-1,0,0),1.6,Shade(K,1.12));Plaque(M,On(12,28,0),On(28,28,0),On(28,43,0),On(12,43,0),1.8,0,-.4,.7,.3,White,nullptr,V(-1,0,0));(void)F;
        SignIcon(M,FFace{On(12,28,0),V(0,-1,0),V(-1,0,0)},8,7.6,2.2,10,I%4==0?8:I%4==1?24:I%4==2?9:1,K);
    }
}
void Bollard(Batch& M,V At,C K)
{
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{12,0,Shade(Steel,.8)},{12,1,Steel},{11,1.8,Steel},{8.8,2,K},{8.2,4,K},{8,8,K},{8,34,K},{8.5,34.4,HiVis},{8.5,40.6,HiVis},{8,41,K},{8,48,K},{7.4,51.6,K},{5,54.6,Shade(K,1.15)},{0,56,Shade(K,1.15)}},14);
    for(int I=0;I<4;++I)Lathe(M,At+Rad(I*PI*.5+.78,10.4,1.6),{{1.2,0,Alu},{1.2,1.2,Alu},{0,1.6,Alu}},6);Lathe(M,At,{{8.2,24,White},{8.2,27,White}},14);
}
void BenchSeat(Batch& M,V At,double Yaw,C Seat,C Frame)
{
    // Cast side frames with a curved foot, slats that follow the seat, screws where they meet, a rail at each end.
    const FSpot Spot(M,At,Yaw);for(double Y:{-31.,31.})Use(M,V(-6,Y,0),180,29,EUse::Bench);
    {
        const FSkin Metal0(M,ESurf::Plastic);for(double Y:{-46.,46.})
        {
            auto Bar=[&](std::initializer_list<V> Path,double R){TArray<FKnot,TInlineAllocator<10>> Q;for(const V& X:Path)Q.Add({X+V(0,Y,0),R,Frame});const V A=Q[0].At,B=Q.Last().At,Da=(A-Q[1].At).GetSafeNormal(),Db=(B-Q.Last(1).At).GetSafeNormal();Q.Insert({A+Da*R*.4,R*.3,Frame},0);Q.Add({B+Db*R*.4,R*.3,Frame});Worm(M,Q,8);};
            Bar({V(-19,0,1.4),V(-15.4,0,3),V(-13.6,0,8),V(-14,0,18),V(-15,0,23)},2.6);Bar({V(23,0,1.4),V(19,0,3),V(16.4,0,8),V(16,0,20),V(20,0,42),V(24.4,0,70)},2.6);Bar({V(-15,0,22.6),V(0,0,21.6),V(16,0,22.4)},2.8);Bar({V(-13,0,10),V(1,0,15),V(16,0,10)},1.5);
            for(double X:{-19.,23.})Lathe(M,V(X,Y,0),{{4.4,0,Frame},{4.4,1.4,Frame},{2.6,2.4,Frame}},10);
            Bar({V(-12.6,0,25),V(-14,0,38),V(-8,0,43),V(8,0,43),V(19.6,0,41)},1.8);
        }
        Rod(M,V(16.2,-46,12),V(16.2,46,12),1.4,Frame,6);
    }
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<4;++I)Soft(M,V(-15+I*9.6,0,26.4+(I==0?-.8:I==3?.6:0)),{8.4,122,3.6},Vary(Seat,I,1,3),FRotator(I==0?-10:0,0,0),1.4);for(int I=0;I<3;++I)Soft(M,V(18.6+I*2.3,0,42+I*11.4),{3.4,122,8.6},Vary(Seat,I,2,3),FRotator(-11,0,0),1.4);}
    if(M.Detail){const FSkin Metal0(M,ESurf::Metal);for(double Y:{-46.,46.}){for(int I=0;I<4;++I)Spark(M,V(-15+I*9.6,Y,28.3),.95,Steel);for(int I=0;I<3;++I)Spark(M,V(16.6+I*2.3,Y,42+I*11.4),.95,Steel);}}
}
void ABoard(Batch& M,V At,double Yaw,C K,int Icon)
{
    // Two framed boards on a hinge, chalk on slate, a chain so that they do not slip.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);
    for(double E:{-1.,1.})
    {
        const FSpot Lean(M,V(E*9,0,38),FRotator(E*10,0,0));auto Bar=[&](V A,V Size){Soft(M,A,Size,K,FRotator::ZeroRotator,1.4);};for(double Y:{-1.,1.})Bar(V(0,Y*22.6,0),{4.6,5.4,79});Bar(V(0,0,36.6),{4.6,42,5.6});Bar(V(0,0,-27),{4.6,42,5.6});
        for(double Side0:{-1.,1.})Plaque(M,V(Side0*1.4,-20,-24.6),V(Side0*1.4,20,-24.6),V(Side0*1.4,20,34),V(Side0*1.4,-20,34),.6,0,-1.4,.2,.1,Ink,nullptr,V(Side0,0,0));for(double Y:{-22.6,22.6})Soft(M,V(0,Y,-39.6),{5.4,6,2.4},Rubber0,FRotator::ZeroRotator,.8);
    }
    for(double Y:{-13.,13.})Rod(M,V(0,Y-4,76.6),V(0,Y+4,76.6),1.5,Steel,8);{const FSkin Metal0(M,ESurf::Metal);Cord(M,V(-12.6,-22,22),V(12.6,-22,22),2.4,.45,Steel,5);}
    const FSpot Lean(M,V(-9,0,38),FRotator(-10,0,0));const FFace F{V(-1.4,20,-26),V(0,-1,0),V(-1,0,0)};
    SignIcon(M,F,20,37,.5,28,Icon,Yellow);for(int I=0;I<3;++I)Plaque(M,F,I==1?5.:9.,I==1?35.:31.,6.4+I*4.6,8.4+I*4.6,.9,.2,.45,.1,I==1?C(0xffe1a0):C(White));for(double A:{4.,36.})for(double Z:{4.6,56.})Plaque(M,F,A-1.6,A+1.6,Z-.5,Z+.5,.4,.2,.4,.1,0x8fd6c8);
}
void QueueRail(Batch& M,TArrayView<const V> Path,C Belt)
{
    const FSkin Metal0(M,ESurf::Metal);
    for(int I=0;I<Path.Num();++I)
    {
        // Weighted foot with a rubber ring, post, the cassette the belt comes out of.
        Lathe(M,Path[I],{{12.6,0,Rubber0},{12.6,1.4,Rubber0},{12,1.8,Steel},{11,3,Steel},{5,5.4,Alu},{3.6,7,Alu},{3.2,52,Alu},{4.4,52,Rubber0},{5.6,53,Rubber0},{5.6,60,Rubber0},{4.6,62,Rubber0},{0,63,Shade(Rubber0,1.3)}},14);
        if(I){const V A=Path[I-1]+V(0,0,56.6),B=Path[I]+V(0,0,56.6),D=(B-A).GetSafeNormal(),Down(0,0,4.4);Flap(M,A+D*5.4+Down*.5,B-D*5.4+Down*.5,B-D*5.4-Down*.5,A+D*5.4-Down*.5,Belt,0,.1);for(const V& Q:{A+D*6,B-D*6}){const FSkin Shell(M,ESurf::Plastic);Soft(M,Q,{3,3.4,6.4},Rubber0,FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),0),.8);}}
    }
}
// Closed round its pole with a strap, sandbags on the foot.
static void ParasolShut(Batch& M,double R,double High,C K,C K2)
{
    constexpr int N=8,Rows=5;static constexpr double Down[Rows+1]={0,.16,.42,.66,.72,1.},Wide[Rows+1]={.035,.085,.135,.075,.080,.150};const double Foot=FMath::Max(36.,High-R*1.06);
    const FSkin Cloth0(M,ESurf::Cloth,.03);auto Q=[&](double A,int Row,bool Ridge){return Rad(A,3.+R*Wide[Row]*(Ridge?1.:.56),FMath::Lerp(High,Foot,Down[Row]));};
    for(int I=0;I<N;++I)for(int Row=0;Row<Rows;++Row)
    {
        const double A=I*2*PI/N,B=(I+.5)*2*PI/N,D=(I+1)*2*PI/N;const C Tint=I%2?K2:K,Deep=Shade(Tint,.78);
        Face(M,Q(A,Row,false),Q(A,Row+1,false),Q(B,Row+1,true),Q(B,Row,true),Deep,Deep,Tint,Tint);Face(M,Q(B,Row,true),Q(B,Row+1,true),Q(D,Row+1,false),Q(D,Row,false),Tint,Tint,Deep,Deep);
    }
    {const FSkin Strap(M,ESurf::Plastic);const double Z=FMath::Lerp(High,Foot,.69),W=4.+R*.080;Lathe(M,V(0,0,Z-3),{{W,0,Ink},{W+1.2,1,Ink},{W+1.2,5,Ink},{W,6,Ink}},9);}
    for(int I=0;I<3;++I)Soft(M,Rad(I*2.094+.6,19,12),{27,17,11},I%2?0xb99a68:0xc9ab77,FRotator(0,I*120.+34,0),4.5);
}
void Parasol(Batch& M,V At,double R,double High,C K,C K2,double Tilt)
{
    // Eight panels that belly between their ribs, a scalloped valance, a small second roof for the wind, a crank, and a foot that is filled with water.
    ++M.Shades;const FSpot Spot(M,At,FRotator(M.Furled?0.:Tilt,0,0));constexpr int N=8;const bool Fine=M.Detail>0&&!M.Deform;
    {
        const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{0,0,Shade(Concrete,.8)},{21,0,Shade(Concrete,.8)},{22,1.4,Shade(Concrete,.95)},{21.6,6,Concrete},{19,8.4,Shade(Concrete,1.05)},{7,9.4,Shade(Concrete,1.05)},{5,9.8,Steel},{4.6,20,Steel},{5.2,20.4,Steel},{5.2,22.6,Steel},{3.1,23,White},{2.9,High+1,White}},12);
        if(Fine){Pipe(M,{V(0,3,10),V(0,9,10.6),V(0,12,14),V(0,9,17.4),V(0,3,17.6)},1.1,Shade(Concrete,.9),6);Rod(M,V(3,0,17),V(8,0,17),1.1,Steel,6);Ball(M,V(9,0,17),V(2.6),Rubber0,8,5);
            // Crank and its box, half way up.
            const double Zc=FMath::Min(High*.52,96.);Stack(M,{{-4.4,4.4,-4,4,2,Zc-7,Rubber0},{-4.4,4.4,-4,4,2,Zc+7,Rubber0}},true);Pipe(M,{V(0,-4,Zc),V(0,-7.6,Zc),V(0,-8.4,Zc-7),V(0,-11.6,Zc-7)},.9,Steel,6);Rod(M,V(0,-10,Zc-7),V(0,-14,Zc-7),1.6,Rubber0,7);}
    }
    if(M.Furled){{const FSkin Metal0(M,ESurf::Plastic);Ball(M,V(0,0,High+3),V(5),K2,8,5);}ParasolShut(M,R,High,K,K2);return;}
    const double Drop=R*.34;const int Rows=Fine?6:3,Cuts=Fine?6:2;const double Low=8.6;
    // S: along the rib 0..1, U: across the panel 0..1. Cloth is highest over the ribs and hangs between them.
    auto On=[&](int I,double U,double S)
    {
        const double A=(I+U)*2*PI/N,A0=I*2*PI/N,A1=(I+1)*2*PI/N;const V P0=Rad(A0,R*S),P1=Rad(A1,R*S);V Q=FMath::Lerp(P0,P1,U);const double Out=FMath::Sin(PI*U);Q+=Rad(A,R*S*.045*Out*S);
        Q.Z=High-Drop*(S*.62+S*S*.38)-Out*S*R*.026;return Q;
    };
    auto Up=[&](int I,double U,double S){const double H=.04;const V Du=On(I,FMath::Min(1.,U+H),S)-On(I,FMath::Max(0.,U-H),S),Ds=On(I,U,FMath::Min(1.,S+H))-On(I,U,FMath::Max(.05,S-H));V X=V::CrossProduct(Du,Ds).GetSafeNormal();return X.Z<0?-X:X;};
    {
        const FSkin Cloth0(M,ESurf::Cloth,.1);
        for(int I=0;I<N;++I)
        {
            const C Tint=I%2?K2:K;
            for(int Face0=0;Face0<2;++Face0)
            {
                const int Base=M.Pos.Num();for(int S=0;S<=Rows;++S)for(int U=0;U<=Cuts;++U){const double T=FMath::Max(.03,double(S)/Rows),W=double(U)/Cuts;const V Nn=Up(I,W,T);const double Seam0=FMath::Min(W,1-W)*Cuts;M.Vertex(On(I,W,T)-V(0,0,Face0?1.:0.),Face0?-Nn:Nn,Shade(Tint,Face0?.74+.08*T:(Seam0<.5?.96:1.02)-T*.03));}
                for(int S=0;S<Rows;++S)for(int U=0;U<Cuts;++U){const int A=Base+S*(Cuts+1)+U;Sew(M,A,A+1,A+Cuts+2,A+Cuts+1);}
            }
            // Valance: three scallops on every panel, sewn on with a pale tape.
            const int Points=Fine?9:3,Base=M.Pos.Num();const C Hem=I%2?K:K2;
            for(int Face0=0;Face0<2;++Face0)for(int J=0;J<=Points;++J){const double W=double(J)/Points;const V Q=On(I,W,1.),Out=V(Q.X,Q.Y,0).GetSafeNormal()*(Face0?-1.:1.);const double Hang=Low*(.62+.38*FMath::Abs(FMath::Sin(W*PI*3)));const double Old=M.Sway;M.Vertex(Q+Out*.2,Out,Shade(Tint,Face0?.72:.98));M.Vertex(Q+Out*.4-V(0,0,1.8),Out,Shade(Tint,Face0?.72:.98));M.Sway=Old+.22;M.Vertex(Q+Out*.5-V(0,0,Hang),Out,Shade(Tint,Face0?.72:.92));M.Sway=Old;}
            for(int Face0=0;Face0<2;++Face0)for(int J=0;J<Points;++J)for(int R0=0;R0<2;++R0){const int A=Base+Face0*(Points+1)*3+J*3+R0;Sew(M,A,A+1,A+4,A+3);}
            if(Fine){TArray<V,TInlineAllocator<12>> Tape;for(int J=0;J<=Points;++J){const double W=double(J)/Points;const V Q=On(I,W,1.);Tape.Add(Q+V(Q.X,Q.Y,0).GetSafeNormal()*.6-V(0,0,1.2));}Seam(M,Tape,On(I,.5,1.)*V(1,1,0),1.5,Mix(Hem,White,.55));}
        }
        // The second roof.
        for(int I=0;I<N;++I){const C Tint=I%2?K2:K;const double Lift=2.4;const int Base=M.Pos.Num();for(int S=0;S<2;++S)for(int U=0;U<=Cuts;++U){const double W=double(U)/Cuts,T=S?.30:.03;V Q=On(I,W,T);Q.Z+=Lift*(S?1.:.8);M.Vertex(Q,Up(I,W,FMath::Max(.1,T)),Shade(Tint,S?.98:1.05));}for(int U=0;U<Cuts;++U)Sew(M,Base+U,Base+U+1,Base+Cuts+2+U,Base+Cuts+1+U);if(Fine){TArray<V,TInlineAllocator<10>> Edge;for(int U=0;U<=Cuts;++U){V Q=On(I,double(U)/Cuts,.30);Q.Z+=Lift-.6;Edge.Add(Q);}Seam(M,Edge,On(I,.5,1.)*V(1,1,.8),1.6,Shade(Tint,.8));}}
    }
    const FSkin Metal0(M,ESurf::Plastic);
    if(Fine)
    {
        // Piping over every rib, the ribs with their struts below, caps on their ends.
        for(int I=0;I<N;++I){TArray<V,TInlineAllocator<8>> Rib,Under;for(int S=1;S<=4;++S){Rib.Add(On(I,0,S/4.)+V(0,0,.5));Under.Add(On(I,0,S/4.)-V(0,0,2.2));}Pipe(M,Rib,.8,Mix(I%2?K2:K,White,.35),4);Pipe(M,Under,.9,0xd9dfe0,4);Rod(M,V(0,0,High-R*.52)+Rad(I*2*PI/N,3),On(I,0,.56)-V(0,0,2.4),.8,0xd9dfe0,4);Ball(M,On(I,0,1.)+Rad(I*2*PI/N,1.2),V(1.7),White,6,4);}
        Lathe(M,V(0,0,High-R*.52-2.4),{{3.2,0,Rubber0},{4.4,.6,Rubber0},{4.4,4,Rubber0},{3.2,4.6,Rubber0}},10);
    }
    Lathe(M,V(0,0,High+1.6),{{5.4,0,Shade(K2,.85)},{5,1.4,K2},{2.2,2.6,K2},{3.2,4.4,K2},{3,6.4,K2},{1.2,8.4,Shade(K2,1.05)},{0,9,Shade(K2,1.05)}},10);
}
// ---------------------------------------------------------------- seats and tables

static void Cup(Batch& M,V At,C K,double Size=1)               // takeaway cup with a sleeve, a lid and a straw
{
    const FSkin Shell(M,ESurf::Plastic);
    if(!M.Detail){Lathe(M,At,{{0,0,K},{4.2*Size,0,K},{5.6*Size,13*Size,K},{5.6*Size,13*Size,White},{6*Size,14.5*Size,White},{0,16*Size,White}},7);Rod(M,At+V(0,0,14)*Size,At+V(2,1,23)*Size,1.1*Size,Coral,3);return;}
    const C Sleeve=Mix(K,White,.6);Lathe(M,At,{{4,0,Shade(K,.8)},{4.4,.8,K},{4.7,4,K},{4.7,4,Sleeve},{5.2,4.4,Sleeve},{5.6,9.4,Sleeve},{5.2,9.8,Sleeve},{5.2,9.8,K},{5.6,13,K},{5.6,13,White},{6.3,13.2,White},{6.2,14.4,White},{5,15.4,White},{4.6,14.9,Pale},{0,14.9,Pale}},10,V(Size));Pipe(M,{At+V(1.4,.6,14)*Size,At+V(2.2,1,20)*Size,At+V(5,1.6,22.6)*Size},.75*Size,Coral,5);
}
static void Plate(Batch& M,V At,double R,C Food,int Seed)
{
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{R*.5,0,Pale},{R*.6,.8,Pale},{R,2.6,White},{R*1.02,3.2,White},{R*.92,3,White},{R*.66,1.8,Pale},{0,1.7,White}},12);Lathe(M,At,{{R*.97,3.35,Mix(Food,White,.4)},{R*.9,3.15,Mix(Food,White,.4)}},12);}
    const FSkin Dish0(M,ESurf::Skin);const int Old=M.TileSeed;M.TileSeed=Seed;M.Oval(At+V(-R*.08,R*.05,3.2),V(R*.5,R*.44,R*.28),Food,8,5,.12);M.Oval(At+V(R*.3,-R*.26,2.6),V(R*.24,R*.22,R*.2),Shade(Food,.86),6,4,.14);M.TileSeed=Old;const FSkin Leaf0(M,ESurf::Leaf);for(int I=0;I<3;++I)M.Oval(At+Rad(I*2.1+Seed,R*(.16+.3*(I>0)),R*.26+2.4),V(R*.14,R*.09,R*.05),I%2?C(0x8fcf5a):C(Leafy),5,3);
}
// Round top with a rounded rim, a pale inlay line and its underside.
static void TopOf(Batch& M,double Z,double R,C Top,ESurf Surf)
{
    const FSkin Face0(M,Surf);Lathe(M,V(0,0,Z),{{R*.2,0,Shade(Top,.6)},{R-2.4,0,Shade(Top,.72)},{R-.5,1,Shade(Top,.9)},{R,2.4,Top},{R,4,Top},{R-.8,5.6,Shade(Top,1.03)},{R-2.4,6.3,Shade(Top,1.03)},{0,6.5,Top}},20);if(M.Detail)Lathe(M,V(0,0,Z),{{R-3.6,6.62,Shade(Top,.86)},{R-4.6,6.64,Shade(Top,.86)}},20);
}
// Cast foot with four toes, a turned column.
static void FootOf(Batch& M,double High,double R)
{
    const FSkin Shell(M,ESurf::Plastic);if(!M.Detail){Lathe(M,V::ZeroVector,{{0,0,Ink},{R,0,Ink},{R-1,4,Ink},{4,6,Ink},{4,High,Ink}},8);return;}
    for(int I=0;I<4;++I){const double A=I*PI*.5+.78;Worm(M,{{Rad(A,R,1.6),1.4,Ink},{Rad(A,R*.92,2.4),2.6,Ink},{Rad(A,R*.5,5.6),2.8,Ink},{Rad(A,2,9),3.2,Ink}},8,V(1,1,.8));Lathe(M,Rad(A,R*.94),{{2.4,-.2,Rubber0},{2.4,1.4,Rubber0}},7);}
    Lathe(M,V::ZeroVector,{{5.4,5,Ink},{6,8,Ink},{4.6,11,Ink},{3.4,13,Ink},{3.2,High*.5,Ink},{4,High*.52,Ink},{3.2,High*.54,Ink},{3.2,High-5,Ink},{7,High-1,Ink},{11,High,Ink}},10);
}
void CafeTable(Batch& M,V At,C Top,int Cups)
{
    Use(M,At,0,70,EUse::Table);const FSpot Spot(M,At);FootOf(M,64,19);TopOf(M,64,33,Top,Top==White||Top==Pale?ESurf::Plastic:ESurf::Wood);
    for(int I=0;I<Cups;++I)Cup(M,Rad(I*2.6+.7,14,70.6),I%2?Teal:0xb98a5e);if(Cups>2)Plate(M,V(2,-2,70.6),9,0xe3a64f,3);
    if(M.Detail&&Cups){const FSkin Shell(M,ESurf::Plastic);const V Q=Rad(Cups*2.6+.9,16,70.6);Stack(M,{{Q.X-4,Q.X+4,Q.Y-5,Q.Y+5,1,Q.Z,Ink},{Q.X-4,Q.X+4,Q.Y-5,Q.Y+5,1,Q.Z+5,Ink}});Stack(M,{{Q.X-2.8,Q.X+2.8,Q.Y-4,Q.Y+4,.6,Q.Z+5,White},{Q.X-2.2,Q.X+2.6,Q.Y-3.8,Q.Y+3.8,.6,Q.Z+7.4,White}});}
}
void CafeChair(Batch& M,V At,double Yaw,C K)
{
    // Moulded shell on wire legs: seat and back are one sheet that curves up, with an opening to lift it by.
    const FSpot Spot(M,At,Yaw);Use(M,V::ZeroVector,180,43.5,EUse::Chair);
    {
        const FSkin Metal0(M,ESurf::Plastic);const int Sides=M.Detail?6:4;for(double X:{-1.,1.})for(double Y:{-1.,1.}){Rod(M,V(X*14.6,Y*14.6,0),V(X*9.6,Y*10.4,38.4),1.5,Ink,Sides);if(M.Detail)Lathe(M,V(X*14.6,Y*14.6,0),{{2.2,0,Rubber0},{2.2,1.6,Rubber0}},6);}
        if(M.Detail){for(double Y:{-1.,1.})Rod(M,V(-10.4,Y*11.2,31),V(10.4,Y*11.2,31),.9,Ink,4);Rod(M,V(-10.6,-11,31),V(10.6,11,31),.8,Ink,4);}
    }
    const FSkin Shell(M,ESurf::Plastic);const int Rows=M.Detail?8:4,Cuts=M.Detail?6:4;
    // S runs from the front edge of the seat over the bend to the top of the back.
    auto On=[&](double S,double U){const double Wide=S<.5?17.4-1.4*FMath::Square(1-S*2):FMath::Lerp(16.4,12.6,FMath::Square((S-.5)*2)),E=U*2-1;double X,Z;if(S<.42){const double T=S/.42;X=-17+27*T;Z=42.6-1.6*T*T+(T<.12?-(.12-T)*14:0);}else if(S<.58){const double T=(S-.42)/.16;X=10+5.4*FMath::Sin(T*PI*.5);Z=41+7*(1-FMath::Cos(T*PI*.5));}else {const double T=(S-.58)/.42;X=15.4+5*T;Z=48+31*T;}
        const double Curl=E*E;if(S<.5)Z+=Curl*3;else X-=Curl*(5.6-1.6*S);if(S>.9){Z-=Curl*3.4*(S-.9)*10;}return V(X,E*Wide,Z);};
    for(int Face0=0;Face0<2;++Face0)
    {
        const int Base=M.Pos.Num();for(int R=0;R<=Rows;++R)for(int Q=0;Q<=Cuts;++Q)
        {
            const double S=double(R)/Rows,U=double(Q)/Cuts;const V Ds=On(FMath::Min(1.,S+.03),U)-On(FMath::Max(0.,S-.03),U),Du=On(S,FMath::Min(1.,U+.05))-On(S,FMath::Max(0.,U-.05));V Nn=V::CrossProduct(Ds,Du).GetSafeNormal();if(Nn.Z-Nn.X<0)Nn=-Nn;M.Vertex(On(S,U)-Nn*(Face0?2.2:0),Face0?-Nn:Nn,Shade(K,Face0?.84:.96+.08*S));
        }
        for(int R=0;R<Rows;++R)for(int Q=0;Q<Cuts;++Q){const int A=Base+R*(Cuts+1)+Q;Sew(M,A,A+1,A+Cuts+2,A+Cuts+1);}
    }
    {
        // Rolled edge all around.
        TArray<V,TInlineAllocator<32>> Edge;for(int R=0;R<=Rows;++R)Edge.Add(On(double(R)/Rows,0));for(int Q=1;Q<=Cuts;++Q)Edge.Add(On(1,double(Q)/Cuts));for(int R=Rows-1;R>=0;--R)Edge.Add(On(double(R)/Rows,1));for(int Q=Cuts-1;Q>=0;--Q)Edge.Add(On(0,double(Q)/Cuts));Pipe(M,Edge,1.4,Shade(K,1.05),M.Detail?5:3);
        if(M.Detail){const V A=On(.82,.32),B=On(.82,.68),D=On(.90,.66),E=On(.90,.34);Plaque(M,A,B,D,E,2.4,0,0,.25,.1,Shade(K,.45),nullptr,V(-1,0,.1));const V Off(2.4,0,0);Plaque(M,A+Off,B+Off,D+Off,E+Off,2.4,0,0,.3,.1,Shade(K,.45),nullptr,V(1,0,-.1));}
    }
}
void HighTable(Batch& M,V At,C Top)
{
    Use(M,At,0,98,EUse::Table);const FSpot Spot(M,At);FootOf(M,92,20);TopOf(M,92,29,Top,ESurf::Plastic);if(M.Detail){const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,26),{{13,-1,Steel},{14,0,Steel},{13,1,Steel},{12,0,Steel},{13,-1,Steel}},16);for(int I=0;I<3;++I)Rod(M,Rad(I*2.094,3,26),Rad(I*2.094,12.4,26),.8,Steel,4);}Cup(M,V(-8,6,98.5),0xe0b083);Cup(M,V(9,-7,98.5),0xf3a7c3);
}
void BarStool(Batch& M,V At,C K)
{
    Use(M,At,180,70,EUse::HighStool);const FSpot Spot(M,At);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<4;++I){Rod(M,Rad(I*PI*.5+.78,17),Rad(I*PI*.5+.78,9.6,62),1.7,Ink,6);if(M.Detail)Lathe(M,Rad(I*PI*.5+.78,17),{{2.4,0,Rubber0},{2.4,1.6,Rubber0}},6);}
    Lathe(M,V(0,0,22),{{14.4,-1.1,Steel},{15.6,0,Steel},{14.4,1.1,Steel},{13.2,0,Steel},{14.4,-1.1,Steel}},16);
    Lathe(M,V(0,0,61),{{9,0,Ink},{14,1,Shade(K,.7)},{16.4,2.4,Shade(K,.9)},{17,5,K},{16.6,7.4,K},{14.4,9,Shade(K,1.04)},{6,8.4,K},{0,8.2,K}},16);if(M.Detail){Lathe(M,V(0,0,61),{{17.3,4,Shade(K,.72)},{17.3,5,Shade(K,.72)}},16);Spark(M,V(0,0,69.4),1.2,Shade(K,.7));}
}
void PlasticStool(Batch& M,V At,C K)
{
    // The stool every food stall has: a tapered block with cut-out sides, a rim, a slot in the seat to lift it by.
    Use(M,At,180,45.5,EUse::Stool);const FSpot Spot(M,At,double(int(At.X*7+At.Y*3)%40));const FSkin Shell(M,ESurf::Plastic);const C Deep=Shade(K,.78);
    for(double X:{-1.,1.})for(double Y:{-1.,1.}){Soft(M,V(X*14.6,Y*14.6,19),{5.6,5.6,40},Shade(K,.92),FRotator(X*7,0,-Y*7),1.6);if(M.Detail)Soft(M,V(X*16.6,Y*16.6,1.2),{7.4,7.4,2.6},Deep,FRotator::ZeroRotator,.8);}
    for(double E:{-1.,1.}){Soft(M,V(E*13,0,34),{2.4,23,8},Shade(K,.86),FRotator::ZeroRotator,.8);Soft(M,V(0,E*13,34),{23,2.4,8},Shade(K,.86),FRotator::ZeroRotator,.8);if(M.Detail){Soft(M,V(E*15,0,16),{2,26,3.4},Shade(K,.86),FRotator::ZeroRotator,.8);Soft(M,V(0,E*15,16),{26,2,3.4},Shade(K,.86),FRotator::ZeroRotator,.8);}}
    Stack(M,{{-14.6,14.6,-14.6,14.6,4,37,Deep},{-16,16,-16,16,5,38.4,K},{-16,16,-16,16,5,42.6,K},{-14.4,14.4,-14.4,14.4,4,45,Shade(K,1.05)},{-11,11,-11,11,3,45,Shade(K,1.05)},{-10.4,10.4,-10.4,10.4,3,44.2,Shade(K,.96)}},true);if(M.Detail)Plaque(M,V(-5,-1.6,44.2),V(5,-1.6,44.2),V(5,1.6,44.2),V(-5,1.6,44.2),1.5,0,0,.2,.1,Shade(K,.45),nullptr,V::UpVector);
}
void RoundTable(Batch& M,V At,double R,C Cloth,int Dishes,int Seed)
{
    // Folding legs, a cloth that falls in soft folds, a turntable in the middle.
    Use(M,At,0,69,EUse::Table);const FSpot Spot(M,At);{const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<4;++I){const double A=I*PI*.5+.78;Rod(M,Rad(A,R*.6),Rad(A+.7,R*.3,62),2,Alu,6);Lathe(M,Rad(A,R*.6),{{3,0,Rubber0},{3,2,Rubber0}},7);}Lathe(M,V(0,0,30),{{R*.4,-1,Alu},{R*.4+1.2,0,Alu},{R*.4,1,Alu}},14);}
    if(M.Detail)
    {
        const FSkin Top(M,ESurf::Cloth,.02);const int N=48,Base=M.Pos.Num();auto Edge=[&](int I,double Down){const double A=I*2*PI/N;return Rad(A,R+2+Down*(1.4+2.6*(.5+.5*FMath::Sin(A*12+Seed))),69.2-Down*13);};
        for(int I=0;I<N;++I){const double A=I*2*PI/N;const V Out=Rad(A);M.Vertex(Rad(A,R-1,69.6),V::UpVector,Cloth);M.Vertex(Edge(I,.06),(Out+V(0,0,1)).GetSafeNormal(),Shade(Cloth,1.02));const V Side(-Out.Y,Out.X,0);const V Fold=(Out-Side*FMath::Cos(A*12+Seed)*.55).GetSafeNormal();M.Vertex(Edge(I,.5),Fold,Shade(Cloth,.96));M.Vertex(Edge(I,1),Fold,Shade(Cloth,.9));}
        for(int I=0;I<N;++I)for(int J=0;J<3;++J){const int A=Base+I*4+J,B=Base+(I+1)%N*4+J;M.TriangleIndex(A,A+1,B+1);M.TriangleIndex(A,B+1,B);}
        const int Mid=M.Vertex(V(0,0,69.6),V::UpVector,Cloth);for(int I=0;I<N;++I)M.TriangleIndex(Mid,Base+I*4,Base+(I+1)%N*4);const FSkin Plain(M,ESurf::Plastic);if(Dishes>3)Lathe(M,V(0,0,69.6),{{R*.44,0,Shade(Alu,.9)},{R*.45,1,White},{R*.43,1.7,White},{0,1.7,0xe9f2f4}},24);
    }
    else {const FSkin Top(M,ESurf::Plastic);Lathe(M,V(0,0,62),{{0,0,Shade(Cloth,.6)},{R,0,Shade(Cloth,.7)},{R+2,3,Cloth},{R+2,6,Cloth},{R,7.5,Cloth},{0,7.5,Cloth}},12);}
    constexpr C Food[]={0xe9683f,0xe8b04a,0x7fb04d,0xd9573f,0xf0d9a4,0xb9643c};
    for(int I=0;I<Dishes;++I){const double A=I*2*PI/FMath::Max(1,Dishes)+Seed;Plate(M,Rad(A,I==0&&Dishes>3?0:R*.62,I==0&&Dishes>3?71.4:69.8),I==0?R*.3:R*.21,Food[(I+Seed)%6],Seed+I);}
    const FSkin Drink(M,ESurf::Glow);for(int I=0;I<2;++I){const double A=I*2.2+1+Seed;Lathe(M,Rad(A,R*.84,69.6),{{3.8,0,0x3f8f52},{4.2,1,0x3f8f52},{4.2,4,0x3f8f52},{4.3,4,0xf4ead0},{4.3,9,0xf4ead0},{4.2,9,0x3f8f52},{4,12,0x3f8f52},{1.8,16.4,0x4fa562},{1.6,20,0x4fa562},{2,20,0xd6b04a},{2,22,0xd6b04a},{0,22.4,0xd6b04a}},9);}
}
void TableSet(Batch& M,V At,double Yaw,C Top,C Seats,int Chairs,int Cups)
{
    const FSpot Spot(M,At,Yaw);CafeTable(M,V::ZeroVector,Top,Cups);
    for(int I=0;I<Chairs;++I){const double A=I*360./Chairs+(I%2?6:-5);CafeChair(M,Rad(FMath::DegreesToRadians(A),50),A,Seats);}
}
void Lounger(Batch& M,V At,double Yaw,C K,C Frame)
{
    // Frame of bent tube with a hinge under the back, cushions in tufted fields with piping, a towel over the end.
    const FSpot Spot(M,At,Yaw);Use(M,V(12,0,0),180,33,EUse::Lounge);
    {
        const FSkin Shell(M,ESurf::Plastic);for(double Y:{-24.,24.}){Pipe(M,{V(-73,Y,20),V(-71,Y,22.6),V(-60,Y,23),V(24,Y,23),V(33,Y,24)},2.5,Frame,8);Pipe(M,{V(30,Y,25),V(77,Y,62)},2.5,Frame,8);Pipe(M,{V(-62,Y,23),V(-65,Y,12),V(-66,Y,0)},2.3,Frame,7);Pipe(M,{V(22,Y,23),V(26,Y,12),V(27,Y,0)},2.3,Frame,7);for(double X:{-66.,27.})Lathe(M,V(X,Y,0),{{3.2,0,Rubber0},{3.2,2.4,Rubber0}},8);Lathe(M,V(31,Y,24.6),{{3.6,-2,Steel},{3.6,2,Steel},{0,2.4,Steel}},8);Rod(M,V(56,Y*.9,45),V(47,Y*.9,24),1.4,Steel,6);}
        for(double X:{-72.,-20.,24.})Rod(M,V(X,-24,22.6),V(X,24,22.6),1.8,Frame,6);Rod(M,V(77,-24,62),V(77,24,62),2.4,Frame,8);Rod(M,V(47,-22,24),V(47,22,24),1.4,Steel,6);
    }
    const FSkin Cloth0(M,ESurf::Cloth);const C Pipe0=Mix(K,White,.5);auto Pad=[&](double X0,double X1,int Fields){for(int I=0;I<Fields;++I){const double A=FMath::Lerp(X0,X1,double(I)/Fields)+.5,B=FMath::Lerp(X0,X1,double(I+1)/Fields)-.5;Stack(M,{{A+1,B-1,-21.6,21.6,3,0,Shade(K,.8)},{A,B,-23,23,4,2.4,Shade(K,.95)},{A,B,-23,23,4,5.6,K},{A+3.4,B-3.4,-19.6,19.6,4,8.6,Shade(K,1.04)}});if(M.Detail)for(double Y:{-9.,9.})Spark(M,V((A+B)*.5,Y,8.5),1.2,Pipe0);}};
    {const FSpot Flat(M,V(0,0,24.6));Pad(-70,30,4);}{const FSpot Lean(M,V(31,0,25.6),FRotator(38,0,0));Pad(0,58,2);Stack(M,{{36,54,-17,17,6,7,Shade(White,.88)},{34.6,55.4,-18,18,7,10,White},{36,54,-17,17,6,14,White},{41,49,-11,11,4,15.4,White}});}
}
// ---------------------------------------------------------------- goods

static constexpr C Packs[]={0xff6b5b,0xffc53d,0x12b5a6,0x3d8bff,0xf7f8f6,0x8b6fe0,0xff9ebb,0x59b85a,0xff8a3d,0x2f3b45};
void Goods(Batch& M,const FFace& F,double A0,double A1,double Z,double D,int Seed,double Size)
{
    const FSkin Shell(M,ESurf::Plastic);double A=A0;int I=0;
    while(A<A1-5*Size)
    {
        // Two or three of a kind next to each other, like a real shelf: boxes with a label, bottles with a neck and cap, bags, jars with a lid.
        const int Kind=int(Noise(I/2,3,Seed)*1000);const double W=(8+Kind%5*2.)*Size,H=(11+Kind%7*1.7)*Size;if(A+W>A1)break;
        const C K=Packs[Kind%UE_ARRAY_COUNT(Packs)],Label=K==0xf7f8f6?C(Coral):Mix(K,White,.72);const double B=A+W,Back0=D-6*Size;const int Form=M.Detail?Kind/7%4:0;
        if(Form==1){const double Mid=(A+B)*.5,N0=W*.17;Pillow(M,F,A+W*.12,B-W*.12,Z,Z+H*.7,Back0,D,1.6*Size,K,.5);Pillow(M,F,Mid-N0,Mid+N0,Z+H*.68,Z+H,Back0+1.6*Size,D-1.6*Size,.7*Size,Label,.3);PlateOn(M,F,A+W*.24,B-W*.24,Z+H*.16,Z+H*.46,D+.12,Label);}
        else if(Form==2){Pillow(M,F,A+.8,B-.8,Z,Z+H*.9,Back0,D,2.4*Size,K,.7);PlateOn(M,F,A+W*.3,B-W*.3,Z+H*.28,Z+H*.6,D+.12,Label);}
        else if(Form==3){Pillow(M,F,A+W*.1,B-W*.1,Z,Z+H*.62,Back0,D,1.2*Size,K,.4);Pillow(M,F,A+W*.06,B-W*.06,Z+H*.62,Z+H*.78,Back0-.3,D+.3,.6*Size,Label,.2);}
        else {Pillow(M,F,A+.5,B-.5,Z,Z+H,Back0,D,.7*Size,K,.12);if(M.Detail){PlateOn(M,F,A+W*.14,B-W*.14,Z+H*.52,Z+H*.84,D+.12,Label);PlateOn(M,F,A+W*.14,B-W*.4,Z+H*.2,Z+H*.28,D+.12,Label);}}
        A+=W+1.;++I;
    }
}
// Edge of a shelf: a lip with price tags.
static void Lip(Batch& M,const FFace& F,double A0,double A1,double Z,double D,C K,int Seed)
{
    Pillow(M,F,A0,A1,Z-3,Z,0,D,.6,K,.05);if(M.Detail)for(double A=A0+4;A<A1-6;A+=13.)PlateOn(M,F,A,A+5.4,Z-2.6,Z-.4,D+.15,Noise(int(A),int(Z),Seed)<.25?C(0xffd23f):C(White));
}
void WallShelf(Batch& M,const FFace& F,double A0,double A1,double Z0,int Rows,double Step,int Seed,double Size,C K)
{
    const FSkin Shell(M,ESurf::Plastic);
    for(int I=0;I<Rows;++I){const double Z=Z0+I*Step;Lip(M,F,A0,A1,Z,14*Size,K,Seed);if(M.Detail)for(double A:{A0+3,A1-3})M.Tri(F.At(A,Z-3,0),F.At(A,Z-3,11*Size),F.At(A,Z-11,0),Shade(K,.7));Goods(M,F,A0+2,A1-2,Z,12*Size,Seed+I*11,Size);}
}
void Gondola(Batch& M,V At,double Yaw,double Long,int Rows,int Seed)
{
    // Back panel between two end posts, a kick plate, a price strip on every shelf, a board on top.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);const double High=Rows*30.+10;
    Soft(M,V(0,0,High*.5),V(4,Long-4,High),Pale,FRotator::ZeroRotator,1);for(double E:{-1.,1.})Soft(M,V(0,E*(Long*.5-1),High*.5+1),V(7,3,High+3),Shade(Alu,.9),FRotator::ZeroRotator,1);Soft(M,V(0,0,2),V(38,Long-3,4),Rubber0,FRotator::ZeroRotator,.6);Soft(M,V(0,0,7),V(44,Long,7),White,FRotator::ZeroRotator,1);
    for(int Dir:{Front,Back}){if(Dir==Back&&Rows<4)continue;const FFace F=SideOf(V(-3,-Long*.5,0),V(3,Long*.5,High),Dir);for(int I=0;I<Rows;++I){const double Z=11+I*30.;if(I)Lip(M,F,0,Long,Z,17,White,Seed+I);else if(M.Detail)for(double A=5;A<Long-6;A+=13.)PlateOn(M,F,A,A+5.4,8,10.4,19.2,White);Goods(M,F,2,Long-2,Z,15,Seed+I*7+Dir*31,1.1);}Plaque(M,F,Long*.5-22,Long*.5+22,High+1.4,High+11,2,-3,-1.6,.5,Packs[Seed%4]);}
}
void ChillerWall(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,int Seed)
{
    const FSkin Shell(M,ESurf::Plastic);Pillow(M,F,A0,A1,Z0,Z1,0,2,1,0xe6f4fb,.02);const int Rows=FMath::Max(2,int((Z1-Z0)/27));
    constexpr C Drinks[]={0x3d8bff,0x49b96a,0xff8a3d,0xf7f8f6,0xd9483b,0xffc53d,0x8fd6ee};
    for(int R=0;R<Rows;++R)
    {
        const double Z=Z0+5+R*(Z1-Z0-6)/Rows;Lip(M,F,A0,A1,Z,13,White,Seed+R);
        for(double A=A0+4;A<A1-11;A+=13.){const C K=Drinks[int(Noise(int((A-A0)/31),R,Seed)*6.99)];Pillow(M,F,A,A+10.4,Z,Z+13,3,11,3,K,.4);Pillow(M,F,A+3,A+7.4,Z+12.6,Z+17,4,9.5,1.6,Shade(K,.86),.4);if(M.Detail){Pillow(M,F,A+3.2,A+7.2,Z+17,Z+19.5,4.4,9.2,.6,White,.2);PlateOn(M,F,A+2,A+8.4,Z+4,Z+9.6,11.9,K==0xf7f8f6?C(Azure):Mix(K,White,.75));}}
    }
    // Door frames with handles, a lit sign above, a grille at the foot.
    const int Doors=FMath::Max(1,int((A1-A0)/58));for(int I=0;I<=Doors;++I)Pillow(M,F,A0+(A1-A0)*I/Doors-1.6,A0+(A1-A0)*I/Doors+1.6,Z0,Z1,12,16,1,Alu,.05);if(M.Detail)for(int I=0;I<Doors;++I){const double A=A0+(A1-A0)*(I+.86)/Doors;Pillow(M,F,A-1,A+1,Z0+(Z1-Z0)*.36,Z0+(Z1-Z0)*.66,16,18.6,.8,Rubber0,.1);for(double Z:{Z0+1.6,Z1-1.6})Pillow(M,F,A0+(A1-A0)*I/Doors,A0+(A1-A0)*(I+1)/Doors,Z-1.4,Z+1.4,12,15,.8,Alu,.05);}
    Pillow(M,F,A0-3,A1+3,Z1,Z1+13,0,17,2,Azure,.08);if(M.Detail)Plaque(M,F,A0+2,A1-2,Z1+3,Z1+10,1.4,17.2,17.8,.3,Mix(Azure,White,.35));
}
void Loaves(Batch& M,V At,double Yaw,double Long,int Count,int Kind,int Seed)
{
    const FSpot Spot(M,At,Yaw);const FSkin Crust(M,ESurf::Skin);const int Old=M.TileSeed;M.TileSeed=Seed;
    for(int I=0;I<Count;++I)
    {
        const V Q(0,((I+.5)/Count-.5)*Long,0);const C K=Vary(Kind==3?0xf6d9c2:0xe0a04c,I,Kind,Seed,.08),Cut=Mix(K,0xfff0cf,.55);const double W=Long/Count*.46;
        if(Kind==0){M.Oval(Q+V(0,0,W*.5),V(W*1.05,W,W*.72),K,10,6);if(M.Detail)for(double E:{-.35,.35})Seam(M,{Q+V(-W*.55,E*W-W*.1,W*1.1),Q+V(0,E*W,W*1.2),Q+V(W*.55,E*W+W*.1,W*1.1)},V::UpVector,W*.16,Cut);}
        else if(Kind==1){Worm(M,{{Q+V(-22,0,5),.2,K},{Q+V(-18,0,5),4,K},{Q+V(0,0,6),5.5,Shade(K,1.05)},{Q+V(18,0,5),4,K},{Q+V(22,0,5),.2,K}},9);if(M.Detail)for(int J=-2;J<=2;++J)Seam(M,{Q+V(J*7.-3,-2.6,10.4-FMath::Abs(J)*.5),Q+V(J*7.+3,2.6,10.4-FMath::Abs(J)*.5)},V::UpVector,1.6,Cut);}
        else if(Kind==2){Worm(M,{{Q+V(5,-W*.95,3),.2,0xb9702f},{Q+V(1,-W*.62,5),3.4,K},{Q+V(-1.4,-W*.34,5.6),4.4,Shade(K,.86)},{Q+V(-1.8,-W*.3,5.6),5,K},{Q+V(-3,-W*.08,6),5.2,Shade(K,.88)},{Q+V(-3,0,6),6,Shade(K,1.06)},{Q+V(-3,W*.08,6),5.2,Shade(K,.88)},{Q+V(-1.8,W*.3,5.6),5,K},{Q+V(-1.4,W*.34,5.6),4.4,Shade(K,.86)},{Q+V(1,W*.62,5),3.4,K},{Q+V(5,W*.95,3),.2,0xb9702f}},9);}
        else {Lathe(M,Q,{{W*.7,0,Shade(K,.8)},{W*.8,0,K},{W*.9,4.4,K},{W*.92,4.4,White},{W*.92,5.8,White},{W*.9,5.8,K},{W*.92,9,K},{W*.97,9,White},{W*.98,11,White},{W*.86,12.6,White},{0,12.8,White}},12);if(M.Detail)for(int J=0;J<5;++J)M.Oval(Q+Rad(J*2*PI/5,W*.62,13),V(2,2,1.5),White,6,3);Ball(M,Q+V(0,0,15),V(3),Coral,7,5);}
    }
    M.TileSeed=Old;
}
void PlasticCrate(Batch& M,V At,double Yaw,C K,C Fill,int Seed)
{
    // Stacking crate: slotted sides between corner posts, a grip in both ends, a double rim.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);
    if(!M.Detail){Loop(M,V(-20,-28,0),V(20,28,27),4,0,3,K,Shade(K,1.04));Loop(M,V(-20,-28,20),V(20,28,24),4,1.6,3,Shade(K,.88),Shade(K,.95));Soft(M,V(0,0,3),{36,52,5},Shade(K,.7));}
    else
    {
        Loop(M,V(-19,-27,1),V(19,27,26),4,0,2.4,Shade(K,.97),K);Loop(M,V(-19,-27,0),V(19,27,4),4,1,1,Shade(K,.86),K);Loop(M,V(-19,-27,18.6),V(19,27,20.6),4,1.2,1,Shade(K,.86),K);Loop(M,V(-19,-27,24.4),V(19,27,27),4,1.6,3.2,Shade(K,.95),Shade(K,1.07));Soft(M,V(0,0,2.6),{36,52,3},Shade(K,.7),FRotator::ZeroRotator,.8);
        for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(V(-19,-27,0),V(19,27,27),D,&L);const int N=D<2?4:3;for(int I=0;I<N;++I){const double A=5+(L-10)*(I+.12)/N,B=5+(L-10)*(I+.88)/N;Plaque(M,F,A,B,6.4,16.4,1.4,0,.14,.1,Shade(K,.42));for(int J=1;J<3;++J)PlateOn(M,F,FMath::Lerp(A,B,J/3.)-.7,FMath::Lerp(A,B,J/3.)+.7,6.4,16.4,.4,K);}if(D>=2)Plaque(M,F,L*.5-7,L*.5+7,21.2,23.8,1.2,0,.2,.1,Shade(K,.42));for(double A:{3.,L-3})Plaque(M,F,A-1.6,A+1.6,4,24.6,.6,0,.9,.4,Shade(K,1.04));}
    }
    if(Fill)for(int I=0;I<6;++I){const V Q((I%2)*17.-8.5,(I/2)*17.-17,21+Noise(I,1,Seed)*4);M.Oval(Q,V(9,9.5,8),Vary(Fill,I,2,Seed,.1),7,4);if(M.Detail&&I%3)M.Oval(Q+V(4,6,4.6),V(5.4,5.6,5),Vary(Fill,I,5,Seed,.12),6,4);}
}
void Carton(Batch& M,V At,V Size,double Yaw,C K)
{
    // Folded box: flaps that meet under a strip of tape, a label with lines, two printed marks.
    const FSpot Spot(M,At,Yaw);const FSkin Card(M,ESurf::Paint);const V H=Size*.5;const double Z=Size.Z;Soft(M,V(0,0,H.Z),Size,K,FRotator::ZeroRotator,1.1);
    const C Tape=Mix(K,0xf6e6c4,.55);if(M.Detail)Seam(M,{V(-H.X+1,0,Z+.12),V(H.X-1,0,Z+.12)},V::UpVector,.8,Shade(K,.62));
    const double W=FMath::Min(3.4,Size.Y*.09);for(double E:{-1.,1.})Face(M,V(E*(H.X+.25),-E*W,Z*.72),V(E*(H.X+.25),E*W,Z*.72),V(E*(H.X+.25),E*W,Z+.2),V(E*(H.X+.25),-E*W,Z+.2),Shade(Tape,.95));Face(M,V(-H.X-.25,-W,Z+.2),V(H.X+.25,-W,Z+.2),V(H.X+.25,W,Z+.2),V(-H.X-.25,W,Z+.2),Tape);
    const FFace F=SideOf(V(-H.X,-H.Y,0),V(H.X,H.Y,Z),Front);Plaque(M,F,Size.Y*.58,Size.Y*.92,Z*.5,Z*.84,.8,0,.35,.1,White);
    if(M.Detail){for(int I=0;I<2;++I)PlateOn(M,F,Size.Y*.62,Size.Y*(.86-I*.08),Z*(.72-I*.09),Z*(.755-I*.09),.45,0x59646c);PlateOn(M,F,Size.Y*.62,Size.Y*.7,Z*.54,Z*.6,.45,0x59646c);for(int I=0;I<2;++I){const double A=Size.Y*(.1+I*.13);Plaque(M,F.At(A,Z*.12,.1),F.At(A+Size.Y*.08,Z*.12,.1),F.At(A+Size.Y*.08,Z*.12+Size.Y*.1,.1),F.At(A,Z*.12+Size.Y*.1,.1),.5,0,0,.2,.05,Shade(K,.66),nullptr,F.N);}for(double E:{-1.,1.})for(double Q:{-1.,1.})Seam(M,{V(Q*H.X*.5,E*(H.Y+.2),Z*.97),V(Q*H.X*.5,E*(H.Y+.2),Z*.9)},V(0,E,0),.6,Shade(K,.7));}
}
void Pallet(Batch& M,V At,double Yaw)
{
    // Nine blocks between boards, nails in every crossing.
    const FSpot Spot(M,At,Yaw);const FSkin Wood0(M,ESurf::Wood);
    if(!M.Detail){for(int I=-1;I<=1;++I)Soft(M,V(0,I*34.,5),{84,9,9},0xb98c58);for(int I=0;I<5;++I)Soft(M,V(-36+I*18.,0,12),{14,82,4},Vary(0xcda06a,I,1,5,.06));return;}
    for(int I=-1;I<=1;++I){Soft(M,V(0,I*34.,1.2),{84,11,2.4},Vary(0xb98c58,I+2,1,5,.06),FRotator::ZeroRotator,.6);for(int J=-1;J<=1;++J)Soft(M,V(J*35.,I*34.,5.4),{13,11,6.4},Vary(0xa97c4b,I+2,J+3,5,.08),FRotator::ZeroRotator,.8);}for(int J=-1;J<=1;++J)Soft(M,V(J*35.,0,9.6),{12,82,2.4},0xb98c58,FRotator::ZeroRotator,.6);
    for(int I=0;I<6;++I)Soft(M,V(-36.6+I*14.64,(Noise(I,2,5)-.5)*1.6,12.2),{I%5?11.:13.,82,3},Vary(0xcda06a,I,1,5,.07),FRotator(0,(Noise(I,3,5)-.5)*1.2,0),.8);const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<6;++I)for(int J=-1;J<=1;++J){const V Q(-36.6+I*14.64+(J?1.6:-1.6),J*34.,13.78);Plaque(M,Q+V(-.7,-.7,0),Q+V(.7,-.7,0),Q+V(.7,.7,0),Q+V(-.7,.7,0),0,0,0,.1,.05,0x6d747a,nullptr,V::UpVector);}
}
void GasBottle(Batch& M,V At,C K)
{
    const FSkin Shell(M,ESurf::Metal);Lathe(M,At,{{12.4,0,Shade(K,.7)},{13,0,Shade(K,.7)},{13,3,Shade(K,.8)},{12,3.4,Shade(K,.7)},{14,4.4,K},{15,7,K},{15,22,K},{15.4,22.4,Shade(K,.86)},{15.4,24.4,Shade(K,.86)},{15,24.8,K},{15,38,K},{13.4,43,K},{10,46.6,K},{5,48.6,K},{4,49,Steel},{4,52,Steel},{0,52.4,Steel}},16);
    // Collar with its openings, valve and hand wheel.
    Loop(M,At+V(-9.6,-9.6,46),At+V(9.6,9.6,61),9.6,0,1.6,K,Shade(K,1.08));for(double E:{-1.,1.})Plaque(M,At+V(E*9.7,-4.6,50),At+V(E*9.7,4.6,50),At+V(E*9.7,4.6,57),At+V(E*9.7,-4.6,57),2.6,0,0,.3,.1,Shadow0,nullptr,V(E,0,0));Rod(M,At+V(0,0,52),At+V(0,0,58),2,0xd9b25a,8);Rod(M,At+V(0,0,55),At+V(5.4,0,55),1.4,0xd9b25a,7);Lathe(M,At+V(0,0,57.4),{{5,0,Coral},{5.6,.9,Coral},{5,1.8,Coral},{0,1.6,Shade(Coral,.9)}},10);
}
void Bucket(Batch& M,V At,C K,double Size)
{
    const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{0,0,Shade(K,.7)},{10.6,0,Shade(K,.7)},{11.2,.8,K},{13.6,17,K},{14.6,17.4,Shade(K,1.06)},{14.8,18.8,Shade(K,1.06)},{14,19.2,K},{14.8,24.6,K},{16.6,25,Shade(K,1.06)},{16.8,26.2,Shade(K,1.06)},{15.8,26.8,K},{14.2,26,Shade(K,.8)},{12,8,Shade(K,.55)},{0,8,Shade(K,.55)}},16,V(Size));
    if(M.Detail){const FSkin Wire(M,ESurf::Metal);for(double E:{-1.,1.})Lathe(M,At+V(0,E*16.4,22.6)*Size,{{2.2*Size,-1.4*Size,K},{2.2*Size,1.4*Size,K}},7);Pipe(M,{At+V(0,-16.6,23)*Size,At+V(9,-14,26)*Size,At+V(15.4,-6,28)*Size,At+V(16.6,0,28.4)*Size,At+V(15.4,6,28)*Size,At+V(9,14,26)*Size,At+V(0,16.6,23)*Size},.5*Size,Steel,4);}
}
void Plush(Batch& M,V At,double Yaw,double Size,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Fuzz(M,ESurf::Fur);const C Pale0=Shade(K,1.28);
    Worm(M,{{V(3,0,1),.3,K},{V(2,0,3),11,K},{V(1,0,12),14,K},{V(0,0,22),11.6,K},{V(-1,0,31),7,K},{V(-1,0,34),.3,K}},12);M.Oval(V(-9.4,0,16),V(6,8.6,10),Pale0,9,6);
    M.Oval(V(-1,0,41),V(13.4,15,12.6),K,12,8);for(double E:{-1.,1.}){M.Oval(V(1,E*11.6,51.4),V(3.8,5.8,5.8),K,8,5);M.Oval(V(-1.6,E*11.6,51.4),V(2.6,3.8,3.8),Pale0,7,4);Worm(M,{{V(0,E*9,6),6,K},{V(-10,E*12.4,5.6),6.4,K},{V(-17,E*13.6,6.6),5.8,K},{V(-19.6,E*13.8,7),.3,K}},9);M.Oval(V(-20,E*13.8,7),V(1.4,4,4),Pale0,8,4);Worm(M,{{V(0,E*10.6,29),5,K},{V(-4,E*16.4,22),5.2,K},{V(-10,E*17,15.6),4.8,K},{V(-12.4,E*16.6,14),.3,K}},9);}
    M.Oval(V(-12.4,0,37.4),V(5,6.6,5),Pale0,9,6);{const FSkin Shell(M,ESurf::Plastic);M.Oval(V(-17,0,39.4),V(1.6,2.4,1.7),Ink,7,4);for(double E:{-1.,1.}){M.Oval(V(-13,E*5.6,43.4),V(1.2,1.8,2),Ink,7,4);Spark(M,V(-14.2,E*5.2,44.2),.6,White);}}Seam(M,{V(-17.4,0,37.8),V(-17.2,0,35.4)},-V::ForwardVector,.7,Ink);
    const FSkin Cloth0(M,ESurf::Cloth);for(double E:{-1.,1.}){const FSpot Bow(M,V(-9.4,0,29.6),FRotator(0,0,E*12));Worm(M,{{V(0,0,0),1.6,Coral},{V(-.6,E*5,0),3.4,Coral},{V(0,E*9,0),3,Coral},{V(.4,E*9.6,0),.3,Coral}},7,V(.5,1,1));}M.Oval(V(-10.6,0,29.6),V(1.8,2,2),Shade(Coral,.85),7,4);
}
void CardRack(Batch& M,V At,double Yaw,int Seed)
{
    const FSpot Spot(M,At,Yaw);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{18,0,Rubber0},{18.4,1,Ink},{17,3,Ink},{5,5,Ink},{2.6,7,Ink},{2.4,110,Ink},{4,111,Coral},{4,114,Coral},{0,116,Coral}},14);
    for(int Dir=0;Dir<4;++Dir){const FFace F=SideOf(V(-9,-14,24),V(9,14,108),Dir);const double L=Dir<2?28:18;for(int R=0;R<4;++R){Pillow(M,F,0,L,R*21.-1,R*21.+.4,0,4.4,.4,Alu,.05);Pillow(M,F,0,L,R*21.+4,R*21.+5,3.6,4.4,.3,Chrome,.05);for(int I=0;I<2;++I){const double A=I*L*.5+1,B=(I+1)*L*.5-1;const C K=Packs[int(Noise(I+R*2,Dir,Seed)*9.99)];Pillow(M,F,A,B,R*21.+.4,R*21.+17,.6,2.8,.4,K,.05);PlateOn(M,F,A+1,B-1,R*21.+8,R*21.+15.4,2.95,Mix(K,White,.55));PlateOn(M,F,A+1,A+(B-A)*.6,R*21.+8,R*21.+11,3,Shade(K,.8));}}}
}
void Cat(Batch& M,V At,double Yaw,C K,bool Asleep)
{
    const FSpot Spot(M,At,Yaw);const FSkin Fuzz(M,ESurf::Fur);const C Pale0=Mix(K,White,.72),Mark=Shade(K,.72);
    auto Head=[&](V Q)
    {
        // Cheeks, muzzle, ears with pink inside, whiskers, three stripes on the brow.
        M.Oval(Q,V(8.4,10,8.4),K,11,7);for(double E:{-1.,1.}){M.Oval(Q+V(-3.4,E*4.8,-2.4),V(4.6,5,4.6),K,8,5);M.Oval(Q+V(-7.2,E*2,-3),V(2.6,2.8,2.4),Pale0,7,4);const V Root=Q+V(.4,E*6,5.4),Tip=Root+V(-.6,E*2.6,8);Worm(M,{{Root,4.4,K},{Root+(Tip-Root)*.55,2.6,K},{Tip,.3,Mark}},6,V(.55,1,1));Worm(M,{{Root+V(-2,0,.6),2.6,0xf2a7a0},{Tip+V(-1.2,-E*.6,-2),.3,0xf2a7a0}},5,V(.4,1,1));
            if(M.Detail)for(int I=0;I<2;++I)Rod(M,Q+V(-8,E*3.6,-2.6-I*1.2),Q+V(-9.4,E*11.6,-1.4-I*2.6),.22,White,3);if(!Asleep){const FSkin Wet(M,ESurf::Plastic);M.Oval(Q+V(-7.4,E*3.9,1.6),V(1.4,1.9,2.3),0x8fc25a,8,5);M.Oval(Q+V(-8.5,E*3.8,1.6),V(.6,.8,1.9),Ink,6,4);Spark(M,Q+V(-9,E*3.3,2.6),.45,White);}else Seam(M,{Q+V(-8.2,E*2.2,1.2),Q+V(-8.5,E*3.9,.5),Q+V(-7.8,E*5.6,1.3)},V(-1,E*.2,.3),.8,Ink);}
        for(int I=-1;I<=1;++I)Seam(M,{Q+V(-6.4,I*2.4,5.6),Q+V(-3,I*2.8,8),Q+V(.6,I*3,8.6)},V(-.5,I*.1,1),1.3,Mark);M.Oval(Q+V(-9.2,0,-1.4),V(1.1,1.5,1),0xe88f86,6,4);
    };
    if(Asleep)
    {
        // Curled up: a ring of back with stripes, the tail over the paws.
        Worm(M,Curve({{V(-6,13,5),3,K},{V(4,14,7.6),7.6,K},{V(16,8,9),9.4,K},{V(19,-3,9),9.8,K},{V(10,-13,7.6),8,K},{V(0,-15,5.4),4.6,K},{V(-4,-15.6,4),.4,K}},3),11);M.Oval(V(4,0,7),V(15,13,7.4),K,11,6);if(M.Detail)for(int I=0;I<5;++I){const double A=1.2-I*.62;const V D=Rad(A);Seam(M,{V(7,0,0)+D*V(8,8,0)+V(0,0,15.4),V(7,0,0)+D*V(14,13,0)+V(0,0,17.6),V(7,0,0)+D*V(20,18,0)+V(0,0,13.4)},D*.4+V(0,0,1),2.2,Mark);}
        Head(V(-13,7,9));Worm(M,Curve({{V(17,-10,4.4),3.4,K},{V(6,-19,4),3.3,K},{V(-8,-17.6,4),3.1,Mark},{V(-17,-9,4),2.9,K},{V(-19.4,-3,4),.3,Pale0}},3),8);for(double E:{-3.,3.})M.Oval(V(-15+E*.3,-4+E,3),V(4.4,2.6,2.6),Pale0,7,4);
    }
    else
    {
        Worm(M,Curve({{V(10,0,.6),.3,K},{V(9,0,4),11,K},{V(6,0,13),11.6,K},{V(0,0,23),8.6,K},{V(-3,0,30),6,K},{V(-4,0,33),.3,K}},2),12);M.Oval(V(-6.4,0,20),V(4.6,5.8,8),Pale0,9,6);if(M.Detail)for(int I=0;I<4;++I)Seam(M,{V(12.6-I*3.4,-7,10+I*5.6),V(17.4-I*3.6,0,12+I*5.4),V(12.6-I*3.4,7,10+I*5.6)},V(1,0,.4),1.8,Mark);
        Head(V(-6.4,0,38));for(double E:{-1.,1.}){Worm(M,{{V(-7,E*4,22),3.8,K},{V(-10,E*4.2,10),3,K},{V(-11,E*4.2,3),3,Pale0},{V(-13.6,E*4.2,1.8),2.6,Pale0},{V(-15,E*4.2,1.6),.3,Pale0}},8);Worm(M,{{V(12,E*9,7),6.4,K},{V(4,E*10.6,4),5,K},{V(-3,E*10.6,2.2),2.8,Pale0},{V(-5,E*10.4,2),.3,Pale0}},8);}
        Worm(M,Curve({{V(18,0,3.4),3.6,K},{V(26,7,4),3.4,K},{V(22,17,5),3.2,Mark},{V(10,22,6),3,K},{V(2,21,9),.4,Pale0}},3),8);const FSkin Band0(M,ESurf::Plastic);Lathe(M,V(-3.4,0,30),{{6.6,-1,Coral},{7.2,0,Coral},{6.6,1,Coral}},12);M.Oval(V(-10.4,0,28.4),V(1.6),0xffc53d,7,4);
    }
}
// ---------------------------------------------------------------- machines

void Counter(Batch& M,V Lo,V Hi,C FrontPaint,C Top)
{
    // Panels on a recessed plinth, a slab with a drip edge.
    if(Hi.Y-Lo.Y>50)Use(M,V(Hi.X+17,(Lo.Y+Hi.Y)*.5,Lo.Z),180,Hi.Z-Lo.Z,EUse::Till);
    {const FSkin Shell(M,ESurf::Paint);const double Z0=Lo.Z,High=Hi.Z-Lo.Z;Stack(M,{{Lo.X+3,Hi.X-1,Lo.Y+3,Hi.Y-3,3,Z0,Shade(FrontPaint,.42)},{Lo.X+3,Hi.X-1,Lo.Y+3,Hi.Y-3,3,Z0+5,Shade(FrontPaint,.42)}});Stack(M,{{Lo.X,Hi.X,Lo.Y,Hi.Y,4,Z0+5,Shade(FrontPaint,.8)},{Lo.X,Hi.X,Lo.Y,Hi.Y,4,Hi.Z-5,FrontPaint}});
     if(M.Detail){const FFace F=SideOf(V(Lo.X,Lo.Y,Z0),V(Hi.X,Hi.Y,Hi.Z),Front);const double L=Hi.Y-Lo.Y;const int N=FMath::Max(1,FMath::RoundToInt(L/34));for(int I=0;I<N;++I)Plaque(M,F,4+I*(L-8)/N+1.4,4+(I+1)*(L-8)/N-1.4,8.4,High-8.4,1.6,0,.8,.6,Shade(FrontPaint,1.03));}}
    const FSkin Slab0(M,ESurf::Plastic);Stack(M,{{Lo.X-4,Hi.X+2,Lo.Y-4,Hi.Y+4,5,Hi.Z-6,Shade(Top,.8)},{Lo.X-5,Hi.X+3,Lo.Y-5,Hi.Y+5,6,Hi.Z-5,Shade(Top,.94)},{Lo.X-5,Hi.X+3,Lo.Y-5,Hi.Y+5,6,Hi.Z-1.4,Top},{Lo.X-3.6,Hi.X+1.6,Lo.Y-3.6,Hi.Y+3.6,5,Hi.Z,Shade(Top,1.03)}},true);
}
void Register(Batch& M,V At,double Yaw)
{
    // Screen on an arm, drawer with a lock, a card reader on its cable.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-9,9,-11,11,2,0,Shade(Ink,.8)},{-9.4,9.4,-11.4,11.4,2.4,1,Ink},{-9.4,9.4,-11.4,11.4,2.4,6,Ink},{-8,8,-10,10,2,7,Shade(Ink,1.2)}});Rod(M,V(3,0,7),V(4,0,24),1.5,Steel,7);{const FSpot Lean0(M,V(-2,0,26),FRotator(-14,0,0));Stack(M,{{-1.6,2,-14,14,1.6,-10,Shade(Ink,.9)},{-2,2.4,-14.6,14.6,2,-9,Ink},{-2,2.4,-14.6,14.6,2,9.4,Ink},{-1.6,2,-14,14,1.6,10,Shade(Ink,1.2)}},true);}
    if(M.Detail){Soft(M,V(-8,15,2.4),{9,5.4,3},Rubber0,FRotator(-8,0,0),1);Plaque(M,V(-9.5,-7,2),V(-9.5,7,2),V(-9.5,7,5),V(-9.5,-7,5),.6,0,0,.5,.2,Shade(Ink,1.4),nullptr,V(-1,0,0));}
    const FSkin Shine(M,ESurf::Glow);const FSpot Lean(M,V(-4.4,0,26),FRotator(-14,0,0));const FFace F{V(0,13,-8),V(0,-1,0),V(-1,0,0)};Plaque(M,F,0,26,0,16,1,0,.2,.1,0x3f8fb0);if(M.Detail){for(int I=0;I<6;++I)Plaque(M,F,2+I%3*5.4,6.4+I%3*5.4,2.4+I/3*6.4,7.4+I/3*6.4,.8,.2,.4,.1,I%4==1?C(0xffd166):I%4==2?C(0x8fe0c0):C(0xbfe9f7));Plaque(M,F,19,24.4,2.4,13.8,.8,.2,.4,.1,0xeaf7fb);}
}
void CoffeeMachine(Batch& M,V At,double Yaw)
{
    // Two groups with their portafilters, steam wands, gauges, cups warming on top, a drip tray.
    const FSpot Spot(M,At,Yaw);const FSkin Metal0(M,ESurf::Metal);if(!M.Detail){RoundBox(M,V(-12,-27,26),V(18,27,46),5,2.5,0xdfe5e7,0xeef2f3);Soft(M,V(8,0,14),{20,50,26},Shade(Alu,.9));Soft(M,V(0,0,2),{34,54,4},Steel);return;}
    for(double X:{-13.,15.})for(double Y:{-24.,24.})Rod(M,V(X,Y,0),V(X,Y,3),1.8,Rubber0,7);Stack(M,{{-17,18,-27,27,3,2.6,Steel},{-17,18,-27,27,3,6,Alu},{-16,17,-26,26,2,6.6,Shade(Steel,.7)}});for(int I=0;I<7;++I)Rod(M,V(-14,-21+I*7,7),V(-1,-21+I*7,7),.5,Chrome,4);
    Stack(M,{{0,17,-25,25,3,6,Shade(Alu,.86)},{0,17,-25,25,3,27,Shade(Alu,.95)}});Stack(M,{{-12,18,-27,27,4,26,Shade(Alu,.8)},{-13,19,-28,28,5,28,0xdfe5e7},{-13,19,-28,28,5,42,0xdfe5e7},{-11,17,-26,26,4,44.6,0xeef2f3}},true);Loop(M,V(-10,-25,44.6),V(16,25,48),3,.4,.8,Chrome,Chrome);
    for(double Y:{-13.,13.}){Lathe(M,V(-7,Y,19),{{4.2,0,Chrome},{5.4,2,Chrome},{5.4,5,Steel},{6,5.6,Steel},{6,8,Steel}},12);Rod(M,V(-10,Y,21),V(-20,Y,19.6),1.7,Rubber0,8);Rod(M,V(-7,Y-1.6,19),V(-7,Y-1.6,16.6),.8,Steel,5);Cup(M,V(-7,Y,7.4),White,.62);Pipe(M,{V(-12,Y*1.72,27),V(-15,Y*1.76,22),V(-13.6,Y*1.8,12)},.7,Chrome,6);}
    {const FSkin Shell(M,ESurf::Plastic);const FFace F=SideOf(V(-13,-28,26),V(19,28,44),Front);for(double A:{12.,44.}){Plaque(M,F,A-3,A+3,6,12,3,0,.8,.3,White);PlateOn(M,F,A-.3,A+.3,9,11.4,.9,Ink);}for(int I=0;I<4;++I)Plaque(M,F,20.6+I*4.4,23.8+I*4.4,7,10.4,1.4,0,.8,.3,I==3?C(Coral):C(Rubber0));}
    for(int I=0;I<8;++I)Lathe(M,V(-4+I/4*9.,-18+I%4*12.,44.8),{{2.4,0,White},{3.6,1,White},{4,5.4,White},{3.4,5.4,White},{2.6,1.6,Pale},{0,1.4,Pale}},9);
}
void VendingMachine(Batch& M,V At,double Yaw,C K,int Seed)
{
    // Steel case with a door: a lit window with cans on shelves, price tags, keypad, coin slot, note reader, the flap at the bottom, cooling slots.
    const FSpot Spot(M,At,Yaw);const V Lo(-27,-34,3),Hi(27,34,152);const C Lit=Shade(K,1.05);
    {const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-22,23,-30,30,3,0,Shadow0},{-22,23,-30,30,3,6,Shadow0}});Stack(M,{{-25,27,-34,34,4,4,Shade(K,.74)},{-25,27,-34,34,4,150,K},{-22,24,-31,31,4,152.6,Lit}});
     Stack(M,{{-29,-24.6,-34.4,34.4,3,5,Shade(K,.8)},{-29,-24.6,-34.4,34.4,3,151,Lit},{-28.4,-25,-33.6,33.6,3,152,Lit}},true);Stack(M,{{-14,16,-24,24,3,152,Shade(K,.8)},{-14,16,-24,24,3,154,Shade(K,.86)}});for(int I=0;I<5;++I)Seam(M,{V(-9+I*5,-20,154.2),V(-9+I*5,20,154.2)},V::UpVector,1.6,Shade(K,.45));
     for(int D:{Left,Right}){const FFace G=SideOf(V(-25,-34,4),V(27,34,152),D);Louvres(M,G,10,42,12,34,6,Shade(K,.86));Plaque(M,G,5,47,46,140,4,0,.7,.6,Shade(K,1.02));}}
    const FFace F=SideOf(V(-29,-34,3),V(27,34,152),Front);
    {
        const FSkin Shell(M,ESurf::Plastic);Plaque(M,F,3.4,48.6,39,143,3,-.4,.8,.5,Rubber0);
    }
    {
        // The window is one light box with cans in front of it.
        const FSkin Shine(M,ESurf::Glow);Plaque(M,F,5.4,46.6,41,141,2,.8,1,.1,0xcfeaf5);
        constexpr C Cans[]={0xe85d4c,0x3f86e8,0x4fb364,0xf5b93a,0xa77be0,0xf08a3c};
        for(int R=0;R<4;++R)for(int I=0;I<5;++I){const C T=Shade(Cans[int(Noise(I/2,R,Seed)*5.99)],.75);const V O=F.At(10.2+I*7.9,48+R*23.2,3.6);if(M.Detail)Lathe(M,O,{{2.3,0,Chrome},{3.1,.8,T},{3.1,6,T},{3.1,6,Mix(T,White,.65)},{3.1,9.4,Mix(T,White,.65)},{3.1,9.4,T},{3.1,14.6,T},{2.3,15.8,Chrome},{0,15.8,Chrome}},8);else Pillow(M,F,7+I*8,13.4+I*8,48+R*23.,64+R*23.,1,5,1.8,T,.4);}
        Plaque(M,F,51.6,64,112,126,1.2,-.2,.9,.4,0x8fe3f0);PlateOn(M,F,53,60,120,122,1,0x1f5f78);PlateOn(M,F,53,58,116,118,1,0x1f5f78);Plaque(M,F,51.6,64,132,143,1.4,-.2,.7,.3,0xfff0c8);
    }
    const FSkin Shell(M,ESurf::Plastic);for(int R=0;R<4;++R){Soft(M,F.At(26,46.6+R*23.2,3.4),{6,41,2},White,FRotator::ZeroRotator,.6);if(M.Detail)for(int I=0;I<5;++I)PlateOn(M,F,8.2+I*7.9,12.2+I*7.9,45.4+R*23.2,47.6+R*23.2,6.6,I%2?C(0xffe27a):C(White));}
    Plaque(M,F,9,43,13,31,3,-.3,1,.7,Rubber0);{const FSpot Flap0(M,F.At(26,27.6,1.4),FRotator(9,0,0));Plaque(M,V(0,15,-12),V(0,-15,-12),V(0,-15,0),V(0,15,0),2,0,-.4,.9,.5,Shade(Rubber0,1.35),nullptr,V(-1,0,0));}
    Plaque(M,F,51.6,64,86,108,1.6,-.2,.6,.4,Shade(K,.7));for(int I=0;I<9;++I)Plaque(M,F,53.2+(I%3)*3.4,55.8+(I%3)*3.4,89+(I/3)*5.4,93+(I/3)*5.4,.8,.6,1.4,.3,White);Plaque(M,F,51.6,64,72,82,1.4,-.2,1,.5,Alu);PlateOn(M,F,57.2,58.4,74,80,1.2,Shadow0);Plaque(M,F,51.6,64,56,68,1.6,-.2,1.6,.7,0x59c46b);PlateOn(M,F,53.4,62.2,61,62.6,1.8,Shadow0);Soft(M,F.At(66,80,1.2),{2.4,2.4,16},Chrome,FRotator::ZeroRotator,.8);
}
void IceFreezer(Batch& M,V At,double Yaw,C K)
{
    // Chest on castors: a coloured belt, bumper, two sliding panes in a frame over the ices, a price board.
    const FSpot Spot(M,At,Yaw);const V Lo(-32,-52,8),Hi(32,52,74);
    {const FSkin Shell(M,ESurf::Plastic);for(double X:{-24.,24.})for(double Y:{-42.,42.}){Rod(M,V(X,Y-2,3.4),V(X,Y+2,3.4),3.4,Rubber0,10);Soft(M,V(X,Y,7.4),{6,7,3},Steel,FRotator::ZeroRotator,.8);}Stack(M,{{-30,30,-50,50,7,8,Shade(White,.7)},{-32,32,-52,52,8,10,Shade(White,.92)},{-32,32,-52,52,8,73,White}},true);Loop(M,V(-32,-52,10),V(32,52,14),8,1.2,1,Rubber0,Rubber0);Loop(M,V(-32,-52,27),V(32,52,50),8,.6,1,K,Shade(K,1.1));Loop(M,V(-32,-52,51.4),V(32,52,53),8,.6,1,Shade(K,1.25),Shade(K,1.25));Loop(M,V(-32,-52,70),V(32,52,79),8,2,7,Alu,0xe9eef0);Loop(M,V(-25,-45,75),V(25,45,78.4),2,.4,2,Shade(Alu,.85),Alu);Louvres(M,SideOf(Lo,Hi,Right),14,50,5,16,3,Pale);}
    const FSkin Shell(M,ESurf::Glow);Face(M,V(-26,-46,72),V(26,-46,72),V(26,46,72),V(-26,46,72),0x8fbcd2);
    constexpr C Treats[]={0xf0708f,0xf2c14a,0x7a4a35,0x70c9a6,0xe7e2d6,0xef8347};
    for(int I=0;I<18;++I){const double X=-18+(I%3)*18.,Y=-38+(I/3)*15.2;const C T=Shade(Treats[(I/3+I%3*2)%6],.8);const FSpot One(M,V(X,Y,75),FRotator(0,(I*37)%30-15.,0));if((I/3+I%3)%2){Lathe(M,V(0,0,-1),{{4.4,0,Shade(T,.8)},{5.4,2.6,T},{5.4,2.6,White},{5.8,3.4,White},{0,3.8,Mix(T,White,.5)}},10);}else {Plaque(M,V(-7,-4.6,0),V(7,-4.6,0),V(7,4.6,0),V(-7,4.6,0),1.6,0,-1,1.6,1.2,T,nullptr,V::UpVector);Plaque(M,V(-4,-2.6,1.6),V(4,-2.6,1.6),V(4,2.6,1.6),V(-4,2.6,1.6),1.2,0,0,.2,.1,Mix(T,White,.55),nullptr,V::UpVector);}}
    {const FSkin Clear(M,ESurf::Glass);for(int I=0;I<2;++I){const double Y0=I?-2.:-44.;Face(M,V(-18,Y0+6,78+I*.4),V(-13.6,Y0+6,78+I*.4),V(1.4,Y0+36,78+I*.4),V(-3,Y0+36,78+I*.4),0xe6f6fb);}}{const FSkin Rail0(M,ESurf::Plastic);Soft(M,V(0,-2,78.6),{49,3,2},Alu,FRotator::ZeroRotator,.7);for(double Y:{-6.,2.})Soft(M,V(-14,Y,79.6),{12,1.6,1.4},Rubber0,FRotator::ZeroRotator,.5);}
    const FFace F=SideOf(Lo,Hi,Front);SignIcon(M,F,52,30.5,1.4,19,13,White);for(double A:{25.,79.})SignIcon(M,F,A,31.5,1.4,14,13,White);
}
void LiveTank(Batch& M,V At,double Yaw,V Size,int Tiers,int Seed)
{
    // Stacked tanks: frame, pump box, gravel, weed, fish with fins, air rising from a stone, pipes at the back.
    const FSpot Spot(M,At,Yaw);const double X=Size.X*.5,Y=Size.Y*.5,High=Size.Z;
    for(int T=0;T<Tiers;++T)
    {
        const double Z=14+T*(High+13);
        {const FSkin Shell(M,ESurf::Plastic);Stack(M,{{-X-2,X+2,-Y-2,Y+2,2,Z-12,Shade(C(0x2b6fae),.7)},{-X-3,X+3,-Y-3,Y+3,2.4,Z-11,0x2b6fae},{-X-3,X+3,-Y-3,Y+3,2.4,Z-1,0x2b6fae},{-X-2,X+2,-Y-2,Y+2,2,Z,0x3a82c4}});Louvres(M,SideOf(V(-X-3,-Y-3,Z-12),V(X+3,Y+3,Z),Front),6,24,2,10,3,0x2b6fae);{const FFace F=SideOf(V(-X-3,-Y-3,Z-12),V(X+3,Y+3,Z),Front);for(int I=0;I<3;++I)Spark(M,F.At(Size.Y-6-I*5,6,.6),1.3,I?C(White):C(0x7fe08a));}
         for(double A:{-1.,1.})for(double B:{-1.,1.})Soft(M,V(A*X,B*Y,Z+High*.5),{3.6,3.6,High+2},Alu,FRotator::ZeroRotator,.8);Loop(M,V(-X,-Y,Z+High-2),V(X,Y,Z+High+2),2,1.8,3,Alu,Shade(Alu,1.06));Loop(M,V(-X,-Y,Z-.4),V(X,Y,Z+1.6),2,1.6,1,Alu,Alu);if(M.Detail)Pipe(M,{V(X-4,Y*.5,Z+High+1),V(X-4,Y*.5,Z+High+5),V(X+4,Y*.5,Z+High+5),V(X+4,Y*.5,Z-8)},1.3,White,6);}
        // Water glows a little, so tanks read as tanks at night.
        const FSkin Water(M,ESurf::Glow);const double H=High-8;
        for(int Dir=0;Dir<4;++Dir)
        {
            double L=0;const FFace F=SideOf(V(-X+1,-Y+1,Z),V(X-1,Y-1,Z+H),Dir,&L);Face(M,F.At(0,0),F.At(L,0),F.At(L,H),F.At(0,H),0x1d7fae,0x1d7fae,0x62cbe2,0x62cbe2);
            const int G=M.Detail?FMath::Max(3,int(L/6)):0;for(int I=0;I<G;++I)PlateOn(M,F,L*I/G,L*(I+1)/G,0,2.4+2.4*Noise(I,Dir,Seed+T),.25,Vary(0xd8b98a,I,T,Seed,.2));if(M.Detail)for(int I=0;I<int(L/16);++I){const double A=6+I*16+Noise(I,4,Seed)*7,B=High*(.2+.24*Noise(I,5,Seed+Dir));Seam(M,{F.At(A,2,.4),F.At(A+1.6,B*.5,.4),F.At(A-1,B,.4)},F.N,1.7,I%2?C(0x3fa56b):C(0x57c07f));}
            const int N=FMath::Max(1,int(L/34));for(int I=0;I<N;++I)
            {
                const double A=L*(I+.5)/N,B=High*(.3+.34*Noise(I,Dir+T*5,Seed)),Way=Noise(I,Dir,Seed+3)<.5?-1:1;const C K=I%3==0?0xff8a5b:I%3==1?0xe9eef0:0xf2b84a;auto Q=[&](double U,double W,double D){return F.At(A+U*Way,B+W,D);};
                Plaque(M,Q(-7,-3.2,0),Q(6,-3.2,0),Q(6,3.6,0),Q(-7,3.6,0),3.2,0,.4,1.6,1.1,K,nullptr,F.N);const int J=M.Pos.Num();M.Vertex(Q(5,.3,1),F.N,Shade(K,.9));M.Vertex(Q(11.6,-4,1),F.N,Shade(K,.8));M.Vertex(Q(9.6,.2,1),F.N,Shade(K,.8));M.Vertex(Q(11.6,4.8,1),F.N,Shade(K,.8));Sew(M,J,J+1,J+2,J+3);
                if(M.Detail){const int J1=M.Pos.Num();M.Vertex(Q(-3,3.2,1),F.N,Shade(K,.85));M.Vertex(Q(3,3.2,1),F.N,Shade(K,.85));M.Vertex(Q(3.6,6,1),F.N,Shade(K,.75));M.Vertex(Q(.4,6.2,1),F.N,Shade(K,.75));Sew(M,J1,J1+1,J1+2,J1+3);Spark(M,Q(-4.6,1.2,1.8),.8,Ink);PlateOn(M,F,FMath::Min(A-1.*Way,A+.6*Way),FMath::Max(A-1.*Way,A+.6*Way),B-2.6,B+3,1.75,Mix(K,White,.6));}
            }
            if(M.Detail)for(int I=0;I<5;++I)Spark(M,F.At(L*.82+FMath::Sin(I*2.1)*1.6,8+I*(H-14)/5,.8),.7+I*.16,0xd8f4fb);
        }
        Face(M,V(-X+1,-Y+1,Z+H),V(X-1,-Y+1,Z+H),V(X-1,Y-1,Z+H),V(-X+1,Y-1,Z+H),0x86dcec);for(int I=0;I<4;++I){const V Q((Noise(I,1,Seed+T)-.5)*X,(I-1.5)*Y*.4,Z+H+.2);TArray<V,TInlineAllocator<8>> Arc;for(int J=0;J<=4;++J)Arc.Add(Q+Rad(J*.5+I,4.+I));Seam(M,Arc,V::UpVector,.8,0xd8f4fb);}
        for(int I=0;I<3;++I){const V Q((Noise(I,1,Seed+T)-.5)*X,(I-1)*Y*.6,Z+H-.4);const C K=I%2?0xff8a5b:0xdfe8ea;M.Oval(Q,V(7,3.4,1.6),K,8,4);M.Tri(Q+V(6,0,1),Q+V(11,3.4,.6),Q+V(11,-3.4,.6),Shade(K,.85));}
    }
    const FSkin Legs(M,ESurf::Plastic);for(double A:{-1.,1.})for(double B:{-1.,1.})Lathe(M,V(A*(X-2),B*(Y-2),0),{{4,0,Rubber0},{4,1.6,Rubber0},{2.4,2,Steel},{2.4,4,Steel}},8);
}
void Grill(Batch& M,V At,double Yaw,double Long,int Seed)
{
    // Trough of steel on a frame with a shelf, air slots, a grate over the coals, skewers, tongs on a hook.
    const FSpot Spot(M,At,Yaw);const double Y=Long*.5;Use(M,V(38,0,0),180,70,EUse::Stove);
    {
        const FSkin Shell(M,ESurf::Metal);for(double A:{-1.,1.})for(double B:{-1.,1.}){Rod(M,V(A*14,B*(Y-7),0),V(A*13,B*(Y-8),54),2,Ink,7);Lathe(M,V(A*14,B*(Y-7),0),{{3,0,Rubber0},{3,2,Rubber0}},7);}for(double B:{-1.,1.})Rod(M,V(-13.6,B*(Y-7.4),30),V(13.6,B*(Y-7.4),30),1.3,Ink,5);
        Stack(M,{{-15,15,-Y+4,Y-4,3,49,0x2a3137},{-19,19,-Y,Y,3,56,0x39434a},{-19,19,-Y,Y,3,69,0x414b52},{-20.6,20.6,-Y-1.6,Y+1.6,4,69.6,0x59646c},{-20.6,20.6,-Y-1.6,Y+1.6,4,71,0x59646c},{-16.4,16.4,-Y+2.6,Y-2.6,2,71,0x4b565d},{-16,16,-Y+3,Y-3,2,67,0x20262b}},true);Stack(M,{{-14,14,-Y+9,Y-9,2,18,Steel},{-14,14,-Y+9,Y-9,2,20,Alu}},true);
        if(M.Detail){const FFace F=SideOf(V(-19,-Y,56),V(19,Y,70),Front);const int N=int(Long/16);for(int I=0;I<N;++I)Plaque(M,F,8+I*(Long-16)/N,13+I*(Long-16)/N,3,6,1.2,0,.2,.1,0x12171b);for(double E:{-1.,1.})Pipe(M,{V(-6,E*(Y+1.6),64),V(-6,E*(Y+6),64),V(6,E*(Y+6),64),V(6,E*(Y+1.6),64)},1,Chrome,6);Rod(M,V(-21,-Y+6,58),V(-23,-Y+6,57),.8,Chrome,5);Pipe(M,{V(-23,-Y+4,57),V(-22.6,-Y+5,40),V(-22.6,-Y+8,34)},.8,Chrome,5);}
        for(int I=0;I<int(Long/7);++I)Rod(M,V(-16,-Y+6+I*(Long-12)/int(Long/7),71),V(16,-Y+6+I*(Long-12)/int(Long/7),71),.55,0x8b969d,3);
    }
    {const FSkin Fire(M,ESurf::Glow);Face(M,V(-15,-Y+4,67.4),V(15,-Y+4,67.4),V(15,Y-4,67.4),V(-15,Y-4,67.4),0xc2401d);for(int I=0;I<int(Long/4.4);++I)M.Oval(V((Noise(I,1,Seed)-.5)*25,-Y+6+I*4.2,67.6),V(3.4,3,2),Noise(I,2,Seed)<.45?0xff8a2b:Noise(I,2,Seed)<.7?0xe2541f:0x5a241a,5,3);}
    const FSkin Food(M,ESurf::Skin);const int N=int(Long/14);
    for(int I=0;I<N;++I){const double B=-Y+9+I*(Long-18)/FMath::Max(1,N-1);{const FSkin Wood0(M,ESurf::Wood);Rod(M,V(-31,B,75.6),V(16,B,75.6),.75,0xd9b27a,4);}for(int J=0;J<4;++J){const C T=J%2&&I%3==0?C(0x6fae4c):J==1&&I%3==1?C(0xf0c94a):Vary(I%2?0x9b4a2c:0xc9693c,I,J,Seed,.1);Soft(M,V(-10+J*7.,B,75.8),{5.8,7.4,5.8},T,FRotator(0,(J-1)*6.,J*24.),2);if(M.Detail)Seam(M,{V(-12+J*7.,B-3,78.8),V(-8+J*7.,B+3,78.8)},V::UpVector,.8,Shade(T,.5));}}
}
void Hood(Batch& M,V At,V Size,double Flue)
{
    // Folded steel: a gutter for the fat, filters inside, seams at the corners, a flue in sections.
    const FSpot Spot(M,At);const FSkin Metal0(M,ESurf::Metal);const double X=Size.X*.5,Y=Size.Y*.5,H=Size.Z;
    const V Low[4]={V(-X,-Y,0),V(X,-Y,0),V(X,Y,0),V(-X,Y,0)};V Up[4];for(int I=0;I<4;++I)Up[I]=Low[I]*.45+V(0,0,H);
    for(int I=0;I<4;++I){const int J=(I+1)%4;Face(M,Low[I],Low[J],Up[J],Up[I],Alu,Alu,0xe0e6e8,0xe0e6e8);const V Out=(Low[I]+Low[J])*V(1,1,0)+V(0,0,20);if(M.Detail){Seam(M,{Low[I]*1.004,Up[I]*V(1.01,1.01,1)},Low[I]*V(1,1,0),1.4,Shade(Alu,.78));const double L=(Low[J]-Low[I]).Size();for(int Q=1;Q<int(L/48);++Q){const double T=Q/double(int(L/48));Seam(M,{FMath::Lerp(Low[I],Low[J],T)+Out.GetSafeNormal()*.2,FMath::Lerp(Up[I],Up[J],T)+Out.GetSafeNormal()*.2},Out,1,Shade(Alu,.8));}}}
    Loop(M,V(-X,-Y,-9),V(X,Y,1),2,1,4,Alu,Shade(Alu,1.05));Loop(M,V(-X,-Y,-9.6),V(X,Y,-7.6),2,1.8,2,Chrome,Chrome);for(double Q:{-1.,1.})for(int I=0;I<int(Size.Y/22);++I)Soft(M,V(Q*X*.4,-Y+11+I*22,3),{X*.7,20,1.6},I%2?C(Steel):Shade(Steel,.9),FRotator(Q*24,0,0),.4);{const FSkin Shine(M,ESurf::Glow);Soft(M,V(0,0,-1),{6,Size.Y*.5,2},LampWarm,FRotator::ZeroRotator,.6);}
    const double R=X*.42;Lathe(M,V(0,0,H-4),{{R+2.6,2,Steel},{R+2.6,5,Steel},{R,5.4,Alu},{R,Flue*.5+2,0xd7dee1},{R+1.2,Flue*.5+2.4,Alu},{R+1.2,Flue*.5+4.4,Alu},{R,Flue*.5+4.8,0xd7dee1},{R,FMath::Max(Flue,8.),0xd7dee1},{0,FMath::Max(Flue,8.),0xb9c2c6}},14);
}
// ---------------------------------------------------------------- vehicles

void Wheel(Batch& M,V At,double R,double W,C Hub)
{
    // Looks outwards: away from the middle line, both ways when it stands on it. Narrow ones are bicycle wheels.
    const double Way=At.Y<-4?-1.:1.;const FSpot Spot(M,At,FRotator(0,0,90*Way));const FSkin Tyre(M,ESurf::Plastic);constexpr C Dark0=0x1b2126,Tread=0x2f373e;const double H=W*.5;
    if(!M.Detail){Lathe(M,V(0,0,-H),{{0,0,Hub},{R*.52,0,Hub},{R*.56,0,Rubber},{R*.92,0,Rubber},{R,H,Rubber},{R*.92,W,Rubber},{R*.56,W,Rubber},{R*.52,W,Hub},{0,W,Hub}},8);return;}
    if(W<R*.32)
    {
        Lathe(M,V::ZeroVector,{{R*.84,-H*.5,Rubber},{R*.92,-H,Rubber},{R,-H*.3,Tread},{R,H*.3,Tread},{R*.92,H,Rubber},{R*.84,H*.5,Rubber},{R*.84,-H*.5,Rubber}},26);Lathe(M,V::ZeroVector,{{R*.78,-H*.5,Hub},{R*.86,-H*.6,Hub},{R*.86,H*.6,Hub},{R*.78,H*.5,Hub},{R*.78,-H*.5,Hub}},26);
        const FSkin Steel0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,-H*1.2,Steel},{R*.1,-H*1.2,Steel},{R*.1,H*1.2,Steel},{0,H*1.2,Steel}},8);for(int I=0;I<14;++I){const double A=I*2*PI/14;Rod(M,Rad(A+(I%2?.5:-.5),R*.09,(I%2?1:-1)*H*.8),Rad(A,R*.8),.42,0xe4eaec,3);}
        Rod(M,Rad(1.2,R*.78),Rad(1.2,R*.62),.9,Steel,4);return;
    }
    Lathe(M,V::ZeroVector,{{0,-H*.8,Dark0},{R*.6,-H*.8,Dark0},{R*.64,-H,Rubber},{R*.88,-H,Rubber},{R*.975,-H*.72,Tread},{R,-H*.3,Tread},{R*.975,-H*.22,Dark0},{R*.975,H*.22,Dark0},{R,H*.3,Tread},{R*.975,H*.72,Tread},{R*.88,H,Rubber},{R*.76,H*1.05,Shade(Rubber,1.12)},{R*.66,H,Rubber}},16);
    auto Rim=[&](double E)
    {
        // Ring, brake disc in the dark, five spokes, a cap and its nuts.
        const FSpot Side0(M,V::ZeroVector,FRotator(0,0,E>0?0:180));Lathe(M,V::ZeroVector,{{R*.67,H*.98,Hub},{R*.65,H*1.08,Shade(Hub,1.05)},{R*.59,H*1.04,Hub},{R*.55,H*.5,Shade(Hub,.7)},{R*.55,H*.42,Dark0},{0,H*.42,Dark0}},16);Lathe(M,V::ZeroVector,{{R*.4,H*.44,Shade(Steel,.8)},{R*.4,H*.5,Shade(Steel,.8)},{0,H*.52,Shade(Steel,.8)}},12);
        for(int I=0;I<5;++I){const double A=I*72+18.;const V D=Rad(FMath::DegreesToRadians(A));Soft(M,D*R*.38+V(0,0,H*.84),{R*.44,R*.19,H*.34},Hub,FRotator(0,A,0),1);if(R>14)Spark(M,Rad(FMath::DegreesToRadians(A+36),R*.15,H*1.02),R*.034,Steel);}
        Lathe(M,V::ZeroVector,{{R*.23,H*.7,Shade(Hub,.92)},{R*.22,H*1.0,Hub},{R*.1,H*1.02,Hub},{R*.09,H*1.14,Shade(Hub,.8)},{0,H*1.18,Shade(Hub,.85)}},10);
    };
    Rim(1);if(FMath::Abs(At.Y)<=4)Rim(-1);
}
void Scooter(Batch& M,V At,double Yaw,C K,C Box)
{
    // Leg shield, floor, a tail that covers the engine, a long seat. The box sits on a carrier.
    const FSpot Spot(M,At,Yaw);Wheel(M,V(-46,0,15),15,9.4);Wheel(M,V(40,0,15),15,10.4);const FSkin Shell(M,ESurf::Plastic);const C Lit=Shade(K,1.05),Deep=Shade(K,.82);
    // Fork with its mudguard.
    {const FSkin Steel0(M,ESurf::Metal);for(double E:{-1.,1.}){Rod(M,V(-46,E*6.4,15),V(-39,E*6.4,40),1.7,Chrome,7);}}{TArray<V,TInlineAllocator<8>> G;for(int I=0;I<=6;++I){const double T=PI*(.10+.74*I/6.);G.Add(V(-46-FMath::Cos(T)*17.6,0,15+FMath::Sin(T)*17.6));}for(int I=0;I<6;++I)Soft(M,(G[I]+G[I+1])*.5,{(G[I+1]-G[I]).Size()+1.8,11.6,2.2},K,(G[I+1]-G[I]).Rotation(),.8);}
    // Leg shield: outer skin, inner lining, a hook for a bag.
    {const FSpot Lean(M,V(-34,0,22),FRotator(15,0,0));Stack(M,{{-4,3,-9,9,3,0,Deep},{-5,3,-15,15,4,6,K},{-5,3,-16,16,4,32,K},{-6,3,-11,11,4,46,Lit},{-6,3,-9,9,4,50,Lit}},true);Plaque(M,V(3,-12,8),V(3,12,8),V(3,10,40),V(3,-10,40),3,0,-.4,.6,.4,Rubber0,nullptr,V(1,0,0));Soft(M,V(4.4,0,31),{3,3,3},Chrome,FRotator::ZeroRotator,1);Plaque(M,V(-5,-6,14),V(-5,6,14),V(-5.2,5,28),V(-5.2,-5,28),2,0,-.4,.5,.3,Deep,nullptr,V(-1,0,0));}
    Stack(M,{{-36,16,-10,10,4,14,Rubber0},{-37,18,-12.6,12.6,5,17,Deep},{-37,18,-12.6,12.6,5,21,K},{-35,16,-11,11,4,22.6,Rubber0}},true);for(int I=0;I<4;++I)Seam(M,{V(-30,-7.5+I*5.,23),V(6,-7.5+I*5.,23)},V::UpVector,1.5,Shade(Rubber0,1.7));
    // Tail and seat.
    Stack(M,{{12,50,-9,9,6,20,Deep},{9,56,-13.4,13.4,8,28,K},{8,58,-13.6,13.6,9,38,K},{10,58,-12,12,8,47,Lit}},true);for(double E:{-1.,1.}){Seam(M,{V(14,E*13.8,31),V(36,E*14.2,30),V(52,E*13.6,37)},V(0,E,0),1.3,Deep);Plaque(M,V(18,E*13.2,24),V(30,E*13.2,24),V(30,E*13.8,30),V(18,E*13.8,30),1.6,0,-.8,.6,.4,Rubber0,nullptr,V(0,E,0));}
    Stack(M,{{6,50,-9,9,6,46,Rubber0},{4,53,-12.4,12.4,8,49,Rubber0},{4,54,-12.6,12.6,8,53,Rubber0},{9,50,-9.6,9.6,7,57,Shade(Rubber0,1.3)}});Seam(M,{V(30,-12.8,52),V(30,-9,57.2),V(30,9,57.2),V(30,12.8,52)},V(0,0,1),1,Shade(Rubber0,1.9));
    // Engine, exhaust, stand.
    Soft(M,V(30,-7.6,16),{26,8,11},Steel,FRotator::ZeroRotator,3);{const FSkin Steel0(M,ESurf::Metal);Worm(M,{{V(18,9.6,13),1.6,Steel},{V(28,11,14),1.8,Steel},{V(32,11.6,15),4.4,Chrome},{V(56,12,21),4.6,Chrome},{V(57,12,21.3),3,Shadow0}},10);Rod(M,V(4,-9,17),V(9,-16,1),1.3,Steel,5);Rod(M,V(40,8,16),V(48,9.6,40),1.6,Chrome,6);}
    // Bars, screen, mirrors, lamps.
    Rod(M,V(-41,0,34),V(-30,0,79),2.6,Steel,8);Pipe(M,{V(-24,-23,81),V(-30,-12,79),V(-31,0,79),V(-30,12,79),V(-24,23,81)},1.6,Chrome,7);for(double E:{-1.,1.}){Rod(M,V(-24.6,E*15.6,80.4),V(-21.6,E*24.4,81.4),2.4,Rubber0,8);Rod(M,V(-29,E*15,80),V(-30,E*23,81),.7,Chrome,4);Pipe(M,{V(-29,E*13,80),V(-31,E*17,90),V(-29,E*20,97)},.8,Rubber0,5);const FSpot Glass0(M,V(-28.6,E*22,100),FRotator(78,0,0));Lathe(M,V::ZeroVector,{{4.2,-1.4,Rubber0},{5.6,0,Rubber0},{5.4,1.4,Rubber0},{4.8,1.4,0xbcdbe6},{0,1.4,0xd4ecf4}},12,V(.8,1.1,1));}
    Stack(M,{{-42,-27,-8,8,5,70,K},{-44,-26,-10,10,6,74,K},{-43,-26,-9,9,6,82,Lit},{-38,-27,-6,6,4,85,Lit}},true);HeadLamp(M,V(-44,0,76.4),V(-1,0,.1),11,9);{const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){Soft(M,V(-40.6,E*11,66),{4,5,3.4},Amber,FRotator(0,E*-20,0),1.2);Soft(M,V(56.4,E*9.6,41),{3,4.4,4},Amber,FRotator::ZeroRotator,1);}Soft(M,V(58,0,42),{3,13,5},0xe5412f,FRotator::ZeroRotator,1.4);}
    Plaque(M,V(58.6,-6,28),V(58.6,6,28),V(59.4,6,34),V(59.4,-6,34),1,0,-.6,.7,.3,White,nullptr,V(1,0,.1));Soft(M,V(56,0,25),{3,11,14},Rubber0,FRotator(-18,0,0),.8);
    for(double E:{-1.,1.})Pipe(M,{V(36,E*9,52),V(56,E*10,56),V(63,E*7,56)},1.2,Chrome,6);
    if(Box)
    {
        Soft(M,V(46,0,58.6),{36,28,2.4},Steel,FRotator::ZeroRotator,.8);Stack(M,{{25,65,-21,21,5,60,Shade(Box,.86)},{23.6,66.4,-22.4,22.4,6,62,Box},{23.6,66.4,-22.4,22.4,6,88,Box},{23.6,66.4,-22.4,22.4,6,88,Shade(Box,.7)},{22.6,67.4,-23.4,23.4,6.6,88.6,Shade(Box,1.03)},{22.6,67.4,-23.4,23.4,6.6,93,Shade(Box,1.03)},{26,64,-20,20,6,97,Shade(Box,1.07)}},true);
        for(double E:{-1.,1.}){Plaque(M,V(29,E*22.4,65),V(61,E*22.4,65),V(61,E*22.4,84),V(29,E*22.4,84),3,0,-.4,.6,.5,White,nullptr,V(0,E,0));Soft(M,V(23,E*11,87),{2,5,5},Steel,FRotator::ZeroRotator,.8);}Plaque(M,V(66.4,-15,66),V(66.4,15,66),V(66.4,15,84),V(66.4,-15,84),3,0,-.4,.6,.5,White,nullptr,V(1,0,0));{const FSkin Shine(M,ESurf::Glow);Soft(M,V(67.2,0,69),{1.6,24,2.4},0xe5412f,FRotator::ZeroRotator,.6);}
    }
}
void EBike(Batch& M,V At,double Yaw,C K)
{
    // Step-through frame with the battery in its tube, basket, chain guard, lock and lamps.
    const FSpot Spot(M,At,Yaw);Wheel(M,V(-40,0,24),24,5,White);Wheel(M,V(40,0,24),24,5,White);const FSkin Shell(M,ESurf::Plastic);const C Lit=Shade(K,1.06);
    Pipe(M,{V(-29,0,64),V(-22,0,48),V(-12,0,34),V(2,0,27.4),V(14,0,27),V(18,0,28)},4.3,K,10);Rod(M,V(15,0,26),V(23.6,0,66),3,K,8);for(double E:{-1.,1.}){Pipe(M,{V(16,E*2,27),V(26,E*3.6,25),V(40,E*4.2,24)},1.7,K,6);Pipe(M,{V(22,E*2.4,60),V(32,E*3.8,42),V(40,E*4.2,25)},1.5,K,6);Pipe(M,{V(-30.4,E*2.6,56),V(-34,E*4,46),V(-40,E*4.2,24)},1.8,Lit,6);}
    Rod(M,V(-32,0,54),V(-26.4,0,79),2.7,K,8);Rod(M,V(-32.6,0,52),V(-31.8,0,56),3.8,Rubber0,8);Seam(M,{V(-19,-4.5,44),V(-10,-4.5,33.4),V(1,-4.5,28.4)},V(0,-1,.2),2.6,White);Seam(M,{V(-19,4.5,44),V(-10,4.5,33.4),V(1,4.5,28.4)},V(0,1,.2),2.6,White);
    // Mudguards.
    for(double X:{-40.,40.}){TArray<V,TInlineAllocator<10>> G;const double A0=X<0?.16:.02,A1=X<0?.72:.80;for(int I=0;I<=8;++I){const double T=PI*FMath::Lerp(A0,A1,I/8.);G.Add(V(X-FMath::Cos(T)*(X<0?1:-1)*26,0,24+FMath::Sin(T)*26));}for(int I=0;I<8;++I)Soft(M,(G[I]+G[I+1])*.5,{(G[I+1]-G[I]).Size()+1.4,7,1.2},K,(G[I+1]-G[I]).Rotation(),.5);for(double E:{-1.,1.})Rod(M,V(X,E*3.8,24),G[X<0?1:1]+V(0,E*3,0),.6,Steel,4);}
    // Cranks, chain guard, stand.
    {const FSpot Crank(M,V(16,0,26),FRotator(0,0,90));Lathe(M,V::ZeroVector,{{0,-6,Steel},{6,-6,Steel},{7,-5,Rubber0},{7,-3.4,Rubber0},{0,-3.4,Rubber0}},14);}Rod(M,V(16,-7,26),V(10,-8,14),1.1,Chrome,5);Rod(M,V(16,7,26),V(22,8,38),1.1,Chrome,5);Soft(M,V(9,-11.4,13.4),{8,6,2},Rubber0,FRotator::ZeroRotator,.7);Soft(M,V(23,11.4,38.6),{8,6,2},Rubber0,FRotator::ZeroRotator,.7);Soft(M,V(28,-5.6,25),{26,1.4,5},Shade(K,.85),FRotator::ZeroRotator,.6);Rod(M,V(28,4,24),V(33,13,1),1.2,Steel,5);
    // Bars with grips, brake levers, a bell, the basket of wire on its plate.
    Pipe(M,{V(-18,-19,84),V(-25,-12,82),V(-26.4,0,79),V(-25,12,82),V(-18,19,84)},1.4,Rubber0,7);for(double E:{-1.,1.}){Rod(M,V(-20.6,E*15,83.4),V(-14,E*22,85),2,Rubber0,8);Rod(M,V(-24.4,E*13,82),V(-24,E*20,83.4),.6,Steel,4);Pipe(M,{V(-24.4,E*12.4,82),V(-32,E*7,74),V(-34,E*3,58)},.45,Rubber0,4);}Lathe(M,V(-23,-9,83),{{2.4,0,Chrome},{2.2,1.6,Chrome},{0,2.6,Chrome}},8);
    {
        const double Zb=56,Zt=74;Stack(M,{{-55,-35,-11,11,4,Zb,Shade(K,.9)},{-55,-35,-11,11,4,Zb+1.4,Shade(K,.9)}},true);for(double T:{.36,.7,1.}){const double G=T*3.4;TArray<V,TInlineAllocator<8>> Loop0;for(const V& Q:{V(-55-G,-11-G,0),V(-35+G*.3,-11-G,0),V(-35+G*.3,11+G,0),V(-55-G,11+G,0),V(-55-G,-11-G,0)})Loop0.Add(Q+V(0,0,FMath::Lerp(Zb,Zt,T)));Pipe(M,Loop0,T==1.?1.3:.6,T==1.?C(Rubber0):C(0x4d5961),T==1.?6:4);}
        for(int I=0;I<5;++I){const double S=I/4.;Rod(M,V(-55,FMath::Lerp(-11.,11.,S),Zb),V(-58.4,FMath::Lerp(-14.4,14.4,S),Zt),.5,0x4d5961,3);for(double E:{-1.,1.})Rod(M,V(FMath::Lerp(-55.,-35.,S),E*11,Zb),V(FMath::Lerp(-58.4,-34.,S),E*14.4,Zt),.5,0x4d5961,3);}Rod(M,V(-34,0,60),V(-31,0,64),1.6,Steel,5);
    }
    // Seat with springs, carrier with a lamp, a panel for the lock.
    Rod(M,V(22.4,0,60),V(24.6,0,71),1.9,Chrome,7);Worm(M,{{V(10,0,76),.4,Rubber0},{V(12,0,75.6),2.6,Rubber0},{V(20,0,75.4),3.6,Rubber0},{V(30,0,76),7.4,Rubber0},{V(35,0,76.6),6.8,Rubber0},{V(38,0,77),.4,Rubber0}},10,V(1,1,.5));for(double E:{-1.,1.})Rod(M,V(31,E*4,70),V(31,E*4,74.6),1.3,Steel,6);
    for(double E:{-1.,1.})Rod(M,V(26,E*5,52),V(58,E*5,53),1,Rubber0,5);for(double X:{32.,42.,52.})Rod(M,V(X,-5,52.4),V(X,5,52.6),.9,Rubber0,5);Soft(M,V(40,0,54),{26,9,2},Shade(K,.94),FRotator::ZeroRotator,.8);Soft(M,V(48,0,47),{10,8,9},Rubber0,FRotator::ZeroRotator,2);
    const FSkin Shine(M,ESurf::Glow);Soft(M,V(-57.6,0,52),{4,6,5},0xfff2c8,FRotator::ZeroRotator,1.8);Soft(M,V(59.6,0,50),{2,7,3.4},0xe5412f,FRotator::ZeroRotator,1);
}
}
