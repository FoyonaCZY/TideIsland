#include "IslandCommunityArt.h"
#include "IslandBuildings.h"
#include "IslandFlora.h"
#include "IslandSim.h"
#if TIDE_TOOLS
#include "HAL/IConsoleManager.h"
#endif

// The six joint projects, built from the same kit as every other building. The functions follow the order of
// Tide::CommunityProjects and S.Level is the phase. Each phase adds what its description promises, big enough to
// notice from the usual camera. A project owns one tile of open ground, faces -X and is never turned.
namespace Tide::Clay
{
namespace Kit
{
// ---------------------------------------------------------------- flat pictures and giant signs

static const FFace Flat{V::ZeroVector,V(0,-1,0),V(-1,0,0)};                                 // picture plane through the origin of a frame
static void Badge(Batch& M,const FFace& F,double A,double Z,double D,double RA,double RZ,C K,int N=18)
{
    const int I=M.Vertex(F.At(A,Z,D),F.N,K);
    for(int J=0;J<N;++J){const double T=J*2*PI/N;M.Vertex(F.At(A+FMath::Cos(T)*RA,Z+FMath::Sin(T)*RZ,D),F.N,K);}
    for(int J=0;J<N;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%N);
}
static void Stroke(Batch& M,const FFace& F,P A,P B,double Wide,double D,C K)
{
    const P Dir=(B-A).GetSafeNormal(),Over=P(-Dir.Y,Dir.X)*Wide*.5;auto On=[&](P Q){return F.At(Q.X,Q.Y,D);};
    Face(M,On(A-Over),On(B-Over),On(B+Over),On(A+Over),K);
}
static void Luggage(Batch& M,V At,double Yaw,double High,C K)
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);const double W=High*.36,D=High*.2;
    RoundBox(M,V(-D,-W,5),V(D,W,High),6,3,K,Shade(K,1.06));for(int I=-1;I<=1;++I)Soft(M,V(0,I*W*.52,High*.52),V(D*2+1.6,3.4,High*.74),Shade(K,.88),FRotator::ZeroRotator,1);
    for(double E:{-1.,1.}){Rod(M,V(D*.5,E*W*.5,High-2),V(D*.5,E*W*.5,High+24),1.2,Alu,4);Ball(M,V(-D*.6,E*W*.7,3.6),V(3.8,3,3.8),Ink,6,4);}
    Soft(M,V(D*.5,0,High+25),V(4.4,W*1.2,4.4),Ink,FRotator::ZeroRotator,1.4);
}
static void GiantSuitcase(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const V Lo(-32,-64,13),Hi(32,64,170);
    {
        const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,20,12,K,Shade(K,1.05),5);
        for(int I=-2;I<=2;++I)if(I)Soft(M,V(0,I*21.,90),{67,7,134},Shade(K,.92),FRotator::ZeroRotator,3);
        Soft(M,V(0,0,90),{5,129.6,150},Shade(K,.72),FRotator::ZeroRotator,2);
        for(double X:{-20.,20.})for(double E:{-48.,48.}){Soft(M,V(X,E,13),{16,13,10},Steel,FRotator::ZeroRotator,2);Ball(M,V(X,E,7),V(8,5,7.6),Ink,9,6);}
        for(double E:{-26.,26.})Rod(M,V(14,E,168),V(14,E,216),3.2,Alu,6);Soft(M,V(14,0,220),{13,66,12},Ink,FRotator::ZeroRotator,4);
        Pipe(M,{V(-8,-22,169),V(-8,-18,181),V(-8,18,181),V(-8,22,169)},3.4,Ink,6);
    }
    // Stickers of the places it has seen.
    const FSkin Shine(M,ESurf::Glow);const FFace Fr=SideOf(Lo,Hi,Front);
    Badge(M,Fr,88,112,2.6,25,25,White);SignIcon(M,Fr,88,110,3.2,36,6,Azure);Badge(M,Fr,42,74,2.6,21,21,Coral);SignIcon(M,Fr,42,74,3.2,28,20,White);
    Badge(M,Fr,44,126,2.6,16,16,Teal);SignIcon(M,Fr,44,126,3.2,20,11,White);Badge(M,Fr,92,54,2.6,18,18,Ink);SignIcon(M,Fr,92,54,3.2,26,3,Yellow);
}
static void GiantSpeaker(FSite& S,V At,double Size,double Yaw)
{
    // The loudspeaker that every dancing square in the country knows: on wheels, lights running round the cones.
    Batch& M=S.M;const FSpot Spot(M,At,Yaw,Size);const V Lo(-42,-62,14),Hi(42,62,208);constexpr C Pink=0xff5fa8,Cyan=0x43d9ff;
    {
        const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,18,10,0x2f3a45,0x46535f,4);
        for(double E:{-1.,1.}){RoundBox(M,V(-46,E*58-10,18),V(46,E*58+10,203),9,7,Coral,Shade(Coral,1.06));Wheel(M,V(26,E*58,12),13,9);}
        Soft(M,V(-26,0,9),{20,92,14},Ink);Pipe(M,{V(6,-38,204),V(6,-35,229),V(6,35,229),V(6,38,204)},5,Ink,7);
    }
    auto Cone=[&](double Z,double R,C Ring)
    {
        const FSpot Out(M,V(-42,0,Z),FRotator(90,0,0));                                      // up now looks out of the front
        {const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{R+5,0,Ink},{R+5,6,Ink},{R-2,8,0x1d252c},{R*.42,2,0x5b6873},{R*.42,2,0x8fa0ad},{R*.28,8,0xc4d0d8},{0,10,0xd5dfe5}},22);}
        const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{R+10,1,Ring},{R+9,7,Ring},{R+5,7.4,Ring},{R+5,4,Ring}},24);
    };
    Cone(64,36,Pink);Cone(146,26,Cyan);
    {const FSkin Shine(M,ESurf::Glow);const FFace Fr=SideOf(Lo,Hi,Front);for(int I=0;I<9;++I)PlateOn(M,Fr,28+I*8,33.5+I*8,173,177+Noise(I,1,5)*11,1,I<4?0x6fe6a0:I<7?0xffd65a:0xff6b5b);}
    for(int I=0;I<10;++I){const double T=I*PI*.2;S.Blink(V(-52,FMath::Cos(T)*41,64+FMath::Sin(T)*41),4,I%2?0xff5fa8:0xffe27a,I*.1);}
    S.Lamp(V(-90,0,110),0xff9fd0,1.1);
}
static void GiantCooler(Batch& M,V At,double Size,double Yaw)
{
    // An office water cooler, bottle and all.
    const FSpot Spot(M,At,Yaw,Size);const V Lo(-38,-42,0),Hi(38,42,128);
    {
        const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,12,6,White,0xe6edf0,4);const FFace Fr=SideOf(Lo,Hi,Front);
        Pillow(M,Fr,12,72,46,102,0,1.4,1,0x3b6377,.02);Soft(M,V(-43,0,47),{16,58,6},0xa9b8bf);Pillow(M,Fr,18,66,8,34,0,1.4,1.4,0xdfe8eb,.02);
        for(double E:{-1.,1.}){const C K=E<0?Azure:Coral;Soft(M,V(-44,E*15,93),{16,12,13},K,FRotator::ZeroRotator,3);Rod(M,V(-48,E*15,88),V(-48,E*15,77),3,K,6);}
        Lathe(M,V(-45,-15,50),{{6,0,White},{8.4,18,White},{7,18,White},{5.6,4,0xbfe4f5},{0,4,0xbfe4f5}},10);
    }
    const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,126),{{14,0,0xaee2ff},{15,9,0x86d0fc},{37,24,0x5fbcf7},{39,38,0x4fb2f4},{35.5,43,0x3fa4ec},{39,48,0x5fbcf7},{39,72,0x5fbcf7},{35.5,77,0x3fa4ec},{39,82,0x5fbcf7},{38,104,0x86d0fc},{24,115,0xaee2ff},{0,117,0xc9ecff}},22);
    SignIcon(M,Flat,0,186,41,40,18,White);for(int I=0;I<5;++I)Spark(M,V(-36,-20+I*9.,152+Noise(I,2,3)*18),2.6,White);
}
static void GiantHat(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    Lathe(M,V::ZeroVector,{{45,0,0xe9e2d4},{47,3,White},{47,11,White},{47,11,Coral},{48,14,Coral},{48,24,Coral},{47,27,Coral},{47,27,White},{46,48,0xfdfaf4},{42,52,0xf1ece2}},28);
    // The puffed top: a turned shape with seven soft lobes.
    struct FBand {double R,Z;};constexpr FBand Puff[]={{42,46},{51,55},{61,69},{65,84},{61,100},{47,113},{25,120},{0,121}};constexpr int Rings=UE_ARRAY_COUNT(Puff),Seg=49,Lobes=7;const int Base=M.Pos.Num();
    auto On=[&](int R0,double A){const double Q=Puff[R0].R*(1-.085*(1-FMath::Cos(A*Lobes))*FMath::Min(1.,Puff[R0].R/40));return V(FMath::Cos(A)*Q,FMath::Sin(A)*Q,Puff[R0].Z);};
    for(int R0=0;R0<Rings;++R0)for(int J=0;J<=Seg;++J)
    {
        const double A=J*2*PI/Seg;const V Way=V::CrossProduct(On(R0,A+.02)-On(R0,A-.02),On(FMath::Min(R0+1,Rings-1),A)-On(FMath::Max(R0-1,0),A)).GetSafeNormal();
        M.Vertex(On(R0,A),Way.IsNearlyZero()?V(0,0,1):Way,Shade(0xfffdf8,1-.07*(1-FMath::Cos(A*Lobes))));
    }
    for(int R0=0;R0+1<Rings;++R0)for(int J=0;J<Seg;++J){const int Q=Base+R0*(Seg+1)+J;M.TriangleIndex(Q,Q+1,Q+Seg+2);M.TriangleIndex(Q,Q+Seg+2,Q+Seg+1);}
}
static void GiantPenguin(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Coat=0x2b4a6b,Orange=0xff9a2e,Bib=0xf8fbfd;
    Ball(M,V(2,0,66),V(44,48,64),Coat,18,12);Ball(M,V(-13,0,60),V(36,38,54),Bib,16,11);
    Ball(M,V(0,0,134),V(35,37,33),Coat,16,11);for(double E:{-1.,1.})Ball(M,V(-14.4,E*12.5,134),V(23,17.5,23),Bib,14,10);
    {const FSpot Beak(M,V(-34,0,126),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{10,0,Orange},{8,8,Orange},{0,22,0xffb85c}},10,V(.72,1,1));}
    for(double E:{-1.,1.}){Ball(M,V(-34,E*14.5,136),V(5,6.2,7.6),0x1d2833,10,7);Spark(M,V(-38.8,E*14.5-2,139.4),2.2,White);Ball(M,V(-31,E*24,125),V(4,6.4,4.4),0xff9db0,8,5);Ball(M,V(-20,E*20,5),V(25,15,7),Orange,10,5);}
    Lathe(M,V(-1,0,104),{{35,-8,Coral},{45,-5,Coral},{47,2,Shade(Coral,1.06)},{38,9,Coral}},20);Soft(M,V(-43,19,85),{8,16,38},Coral,FRotator(8,0,-10),3);Soft(M,V(-45.4,21.6,72),{8,16.6,6},White,FRotator(8,0,-10),1);
    {const FSpot Wing(M,V(2,-42,94),FRotator(0,0,20));Ball(M,V(0,0,-27),V(16,6.4,33),Shade(Coat,.92),10,7);}
    {const FSpot Wing(M,V(2,42,96),FRotator(0,0,-128));Ball(M,V(0,0,-27),V(16,6.4,33),Shade(Coat,1.06),10,7);}
}
static void GiantNoodles(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Bowl=0x2f7fe0,Noodle=0xffd978;
    Lathe(M,V::ZeroVector,{{26,0,White},{28,7,White},{31,9,Bowl},{53,26,Bowl},{62,45,Bowl},{62,45,White},{64,52,White},{60,53,White},{58,47,0xe8e2d4},{57,46,0xd9772f},{0,47.5,0xe98f42}},26);
    for(int L=0;L<5;++L)
    {
        TArray<FKnot,TInlineAllocator<16>> Loop0;for(int J=0;J<=11;++J){const double A=J*.52+L*1.31,Q=15+L*7.5+3*FMath::Sin(J*1.9+L);Loop0.Add({V(FMath::Cos(A)*Q,FMath::Sin(A)*Q,50+2.6*FMath::Sin(J*1.3+L*2)),3.6,Vary(Noodle,J,L,7,.05)});}Worm(M,Loop0,6);
    }
    Ball(M,V(-26,-22,52),V(16,14,9),0xfffaf0,12,6);Ball(M,V(-27,-22,57.5),V(8,8,5),0xffa62e,10,5);
    Worm(M,Curve({{V(-40,10,52),3,Coral},{V(-42,24,60),8,Coral},{V(-28,36,63),8.6,White},{V(-14,34,60),7,Coral},{V(-8,26,56),3,0xffc3b4}},2),8);
    for(int I=0;I<3;++I)Ball(M,V(14+I*12,-34+I*9,52),V(10,8,5),I%2?0x7fcb4f:0x4faa52,8,5);
    // Chopsticks lift the next bite.
    for(double E:{-1.,1.}){const V A(-20,18+E*3.4,104),B(34,-54+E*9,136);Rod(M,A,FMath::Lerp(A,B,.8),2.6,Coral,6,3.4);Rod(M,FMath::Lerp(A,B,.8),B,3.4,0xffd65a,6,3.6);}
    for(int I=0;I<5;++I)Worm(M,Curve({{V(-14+I*2.4,14-I*3.,109),3,Noodle},{V(-17+I*3.,16-I*3.4,84),3.4,Shade(Noodle,1.03)},{V(-16+I*5.,12-I*5.,48),3.4,Noodle}},2),6);
}
static void GiantPhone(FSite& S,V At,double Size,double Yaw)
{
    // Tap to water. The picture on the screen is the whole manual.
    Batch& M=S.M;const FSpot Spot(M,At,FRotator(-12,Yaw,0),Size);
    {
        const FSkin Shell(M,ESurf::Plastic);for(double Turn:{90.,-90.}){const FSpot Half(M,V(0,0,120),FRotator(Turn,0,0));RoundBox(M,V(-120,-61,0),V(120,61,7),17,3,0x2b3642,0x36434f,5);}
        for(double Z:{150.,176.})Soft(M,V(0,-62,Z),{5,3,18},Ink,FRotator::ZeroRotator,1);
    }
    const FSkin Shine(M,ESurf::Glow);{const FSpot Half(M,V(0,0,120),FRotator(90,0,0));RoundBox(M,V(-112,-54,6.4),V(112,54,8),13,.8,0x2f9be8,0x2f9be8,5);}
    const FFace Fr{V(-8.2,60,0),V(0,-1,0),V(-1,0,0)};
    Stroke(M,Fr,P(46,227),P(74,227),6,.5,0x1f6fb0);SignIcon(M,Fr,22,214,.5,15,10,White);PlateOn(M,Fr,84,102,209,218,.5,White);
    Badge(M,Fr,60,146,.5,44,44,0x8fd6ff,26);Badge(M,Fr,60,146,.9,36,36,White,24);SignIcon(M,Fr,60,146,1.3,56,18,0x2f9be8);
    Badge(M,Fr,80,76,.6,17,17,0x35d07f);Badge(M,Fr,40,76,.6,17,17,0x35d07f);PlateOn(M,Fr,40,80,59,93,.6,0x35d07f);Badge(M,Fr,40,76,1.1,13.5,13.5,White);
    for(int I=0;I<5;++I)PlateOn(M,Fr,18+I*18,30+I*18,18,26+Noise(I,2,9)*22,.6,I==2?Yellow:0xbfe6ff);
    S.Lamp(V(-70,0,120),0xa9dcff,1.2);for(int I=0;I<3;++I)S.Blink(V(-12,-20+I*20.,108),3,White,I/3.);
}
static void CrabSign(FSite& S,V At,double Size)
{
    // Road sign: crabs crossing.
    Batch& M=S.M;{const FSkin Metal0(M,ESurf::Plastic);Rod(M,At,At+V(0,0,268*Size),4.6*Size,Alu,8);Lathe(M,At,{{16*Size,0,Concrete},{16*Size,7,Concrete},{6*Size,11,Concrete}},10);}
    const FSpot Spot(M,At+V(-6*Size,0,204*Size),0,Size);
    for(double Turn:{90.,-90.}){const FSpot Half(M,V::ZeroVector,FRotator(Turn,0,0));const FSpot Diamond(M,V::ZeroVector,45.);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-52,-52,0),V(52,52,4),12,1.6,Ink,Turn>0?Ink:Alu,4);if(Turn>0){const FSkin Shine(M,ESurf::Glow);RoundBox(M,V(-47,-47,3.4),V(47,47,5.4),9,.8,Yellow,Yellow,4);}}
    const FSkin Shine(M,ESurf::Glow);constexpr double D=5.8;Badge(M,Flat,0,-8,D,27,18,Ink,20);
    for(double E:{-1.,1.})
    {
        Stroke(M,Flat,P(E*8,6),P(E*10,20),4,D,Ink);Badge(M,Flat,E*10,22,D,5,5,Ink,10);Stroke(M,Flat,P(E*22,0),P(E*38,12),6,D,Ink);
        Badge(M,Flat,E*40,24,D,11,13,Ink,14);Stroke(M,Flat,P(E*40,22),P(E*36,40),6,D+.4,Yellow);
        for(int I=0;I<3;++I)Stroke(M,Flat,P(E*(20-I*3),-14-I*3),P(E*(39-I*6),-20-I*7),4.4,D,Ink);
    }
}
static void Digger(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Track(M,ESurf::Plastic);for(double E:{-1.,1.})RoundBox(M,V(-44,E*26-9,0),V(44,E*26+9,22),9,5,Ink,0x4d5963);}
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-30,-29,24),V(44,29,50),9,4,Yellow,Shade(Yellow,1.04));RoundBox(M,V(18,-29,48),V(46,29,72),8,5,0x46525d,0x55636f);
    {const FSkin Clear(M,ESurf::Glass);RoundBox(M,V(-26,0,50),V(16,27,102),5,2,Pane,Pane);}Soft(M,V(-4,13,104),{50,34,6},Yellow,FRotator::ZeroRotator,2);for(double X:{-25.,15.})for(double E:{1.,26.})Rod(M,V(X,E,48),V(X,E,103),1.8,Ink,4);
    Rod(M,V(-26,-14,48),V(-78,-14,112),7.4,Yellow,6,6);Rod(M,V(-74,-14,114),V(-122,-14,58),6,Yellow,6,5);Rod(M,V(-34,-14,66),V(-66,-14,84),2.6,Alu,5);Rod(M,V(-62,-14,112),V(-92,-14,100),2.6,Alu,5);
    Soft(M,V(-122,-14,40),{28,30,26},0x59656f,FRotator(24,0,0),4);
}
static void QrStand(Batch& M,V At,double Yaw,double Size)
{
    const FSpot Spot(M,At,Yaw,Size);{const FSkin Shell(M,ESurf::Plastic);Rod(M,V(6,0,0),V(6,0,40),3,Alu,6);Lathe(M,V(6,0,0),{{15,0,Ink},{14,4,Ink},{4,6,Ink}},10);Soft(M,V(4,0,72),{8,66,76},Teal,FRotator::ZeroRotator,2.4);}
    const FSkin Shine(M,ESurf::Glow);const FFace Fr{V(-.6,30,38),V(0,-1,0),V(-1,0,0)};PlateOn(M,Fr,0,60,2,66,0,White);auto Cell=[&](int I,int J,int W,C K,double D){PlateOn(M,Fr,5+I*5.55,5+(I+W)*5.55,8.5+J*5.55,8.5+(J+W)*5.55,D,K);};
    for(const P& Q:{P(0,0),P(0,6),P(6,6)}){Cell(int(Q.X),int(Q.Y),3,Ink,.4);Cell(int(Q.X)+1,int(Q.Y)+1,1,White,.8);}
    for(int I=0;I<9;++I)for(int J=0;J<9;++J)if(!(I<4&&(J<4||J>4))&&!(I>4&&J>4)&&Noise(I,J,11)>.46)Cell(I,J,1,Ink,.4);
}

// ---------------------------------------------------------------- 0 ferry waiting hall

void WaitingHall(FSite& S)
{
    // The roof is a ferry ticket. Under it people wait on camping chairs, behind it stands a cool glass hall, on top the departures.
    Batch& M=S.M;const int N=S.Level;constexpr double F=6,X0=-132,X1=152,R=216,Tear=104,Band=100;constexpr C Sea0=0x2f86e0;constexpr C Dye[]={Coral,Yellow,Teal,Azure};
    S.Reach(240);Pavement(S,-238,238,-238,238,0xdfe5e6,0xffd78a,1,60);S.Bulk+=FBox(V(-98,-166,0),V(118,166,214));
    auto Top=[&](double X,double E){const double T=FMath::Abs(E)/R;return 204+(X-X0)/(X1-X0)*60+24*T*T*T*T;};
    auto Normal=[&](double X,double E){return V(-60/(X1-X0),-(Top(X,E+3)-Top(X,E-3))/6,1).GetSafeNormal();};
    if(N>1)
    {
        const V Lo(66,-198,F),Hi(214,198,184);Footing(S,Lo,Hi,8);FMass Q(Lo,Hi,EWall::Render,White,0x2b5f66);Q.Round=14;Q.Holes[Front].Add({0,0,344,152,EHole::Store,0,0});
        for(int D:{Left,Right})Q.Holes[D].Add({140,24,96,112,EHole::Slide});for(double E:{-100.,100.})Q.Holes[Back].Add({E,40,116,84});
        Raise(S,Q);Parapet(S,V(Lo.X,Lo.Y,0),V(Hi.X,Hi.Y,188),8,White,Sea0,0xcfd6d8,14);AirCon(M,SideOf(Lo,Hi,Left),30,126);AirCon(M,SideOf(Lo,Hi,Back),198,120);
        const V In(Lo.X+12,Lo.Y+16,F+1),Out(Lo.X+104,Hi.Y-16,166);
        Room(S,In,Out,0xeef6fa,0xd6dad8,[&]
        {
            for(int I=0;I<3;++I)for(int J=0;J<3;++J){const double E=(I-1)*100.-24+J*24;Soft(M,V(Lo.X+62,E,F+22),{22,21,6},Dye[I],FRotator::ZeroRotator,2);Soft(M,V(Lo.X+74,E,F+38),{5,21,28},Dye[I],FRotator(-8,0,0),2);}
            for(double E:{-1.,1.}){Soft(M,V(Lo.X+88,E*160,F+62),{24,34,122},White,FRotator::ZeroRotator,4);Soft(M,V(Lo.X+75,E*160,F+108),{3,26,14},0x8fd8ff,FRotator::ZeroRotator,1);}
        });
    }
    {
        const FSkin Metal0(M,ESurf::Plastic);
        for(double X:{-86.,108.})for(double E:{-150.,0.,150.})
        {
            const bool Inside=N>1&&X>66;const double Foot=Inside?178.:F,Head=FMath::Min(Top(X,E)-11,S.Cut);if(Head<Foot+20)continue;
            const double Fork=Inside?Head-30:Head-54;Rod(M,V(X,E,Foot),V(X,E,Fork),7,White,10);if(S.Stage<2)continue;
            for(double DX:{-1.,1.})for(double DY:{-1.,1.}){const double Xb=X+DX*36,Yb=E+DY*48;Rod(M,V(X,E,Fork-5),V(Xb,Yb,Top(Xb,Yb)-9),4.4,White,6);}
        }
    }
    if(S.Stage<2)return;
    TArray<double,TInlineAllocator<48>> Row;for(int I=0;I<=16;++I){const double E=FMath::Lerp(-R,R,I/16.);if(FMath::Abs(E-Tear)>24)Row.Add(E);}for(double Q:{-212.,-206.,206.,212.})Row.Add(Q);for(int I=0;I<=8;++I)Row.Add(Tear-FMath::Cos(I*PI/8)*22);Row.Sort();
    auto Bite=[&](double E){const double D=FMath::Abs(E-Tear),Q=FMath::Abs(E)-(R-16);double B=D<22?FMath::Sqrt(FMath::Max(0.,484-D*D)):0;if(Q>0)B=FMath::Max(B,16-FMath::Sqrt(FMath::Max(0.,256-Q*Q)));return B;};
    auto Sheet=[&](double XA,double XB,double EA,double EB,double Up,C K,bool Under)
    {
        int Last=-1;constexpr int NX=3;
        for(double E:Row)if(E>EA-.1&&E<EB+.1)
        {
            const double A=FMath::Max(XA,X0+Bite(E)),B=FMath::Max(A,FMath::Min(XB,X1-Bite(E)));const int Now=M.Pos.Num();
            for(int I=0;I<=NX;++I){const double X=FMath::Lerp(A,B,double(I)/NX);const V Nn=Normal(X,E);M.Vertex(V(X,E,Top(X,E)+Up),Under?-Nn:Nn,K);}
            if(Last>=0)for(int I=0;I<NX;++I){const int A0=Last+I,A1=Now+I;if(Under){M.TriangleIndex(A0,A1+1,A0+1);M.TriangleIndex(A0,A1,A1+1);}else {M.TriangleIndex(A0,A0+1,A1+1);M.TriangleIndex(A0,A1+1,A1);}}
            Last=Now;
        }
    };
    {
        const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Metal);const C Paper=S.Done()?0xfffaf0:0xc3ccd0,Lip=S.Done()?C(Coral):C(Steel);
        Sheet(X0,X1,-R,R,0,Paper,false);Sheet(X0,X1,-R,R,-10,0xe8d9bd,true);
        auto Rim=[&](double E,bool Far,double Down){const double X=Far?X1-Bite(E):X0+Bite(E);return V(X,E,Top(X,E)-Down);};
        for(int I=0;I+1<Row.Num();++I){const double E0=Row[I],E1=Row[I+1];Face(M,Rim(E1,false,10),Rim(E0,false,10),Rim(E0,false,0),Rim(E1,false,0),Lip);Face(M,Rim(E0,true,10),Rim(E1,true,10),Rim(E1,true,0),Rim(E0,true,0),Lip);}
        Face(M,Rim(-R,false,10),Rim(-R,true,10),Rim(-R,true,0),Rim(-R,false,0),Lip);Face(M,Rim(R,true,10),Rim(R,false,10),Rim(R,false,0),Rim(R,true,0),Lip);
    }
    if(!S.Done())return;
    // What is printed on the ticket: ferry, route, barcode on the stub.
    {const FSkin Print(M,ESurf::Paint);Sheet(Band,X1,-R,R,1.1,Coral,false);Sheet(X0,Band,Tear,R,1.1,0xffd9cd,false);for(int I=0;I<9;++I){const double X=FMath::Lerp(X0+32,Band-8,I/8.);Soft(M,V(X,Tear,Top(X,Tear)+.8),{15,5,2},0xd9a596,FRotator(FMath::RadiansToDegrees(FMath::Atan2(60.,X1-X0)),0,0),.5);}}
    auto Lay=[&](double X,double E){return FSpot(M,V(X,E,Top(X,E)),FRotationMatrix::MakeFromXZ(-Normal(X,E),V(1,0,60/(X1-X0)).GetSafeNormal()).Rotator());};
    {
        const FSkin Shine(M,ESurf::Glow);
        {const auto Here=Lay(-18,-132);SignIcon(M,Flat,0,4,5,132,26,Sea0);}
        {
            const auto Here=Lay(-18,12);Badge(M,Flat,64,52,3,10,10,Sea0);Badge(M,Flat,-60,52,3,10,10,Coral);for(int I=0;I<7;++I)PlateOn(M,Flat,-42+I*13.,-34+I*13.,49.5,54.5,3,0x8fb4d8);
            PlateOn(M,Flat,-66,72,12,26,3,0xbfd0dc);PlateOn(M,Flat,-10,72,-14,0,3,0xbfd0dc);PlateOn(M,Flat,-66,-24,-14,0,3,Yellow);PlateOn(M,Flat,14,72,-40,-26,3,0xbfd0dc);PlateOn(M,Flat,-66,0,-40,-26,3,0xbfd0dc);PlateOn(M,Flat,-66,72,-72,-58,3,0xbfd0dc);
        }
        {const auto Here=Lay(126,-150);for(int I=0;I<3;++I)SignIcon(M,Flat,32-I*32.,0,4,26,20,White);}{const auto Here=Lay(126,0);PlateOn(M,Flat,-60,70,-6,6,3,0xffd0c8);}
    }
    {const auto Here=Lay(-18,163);const FSkin Print(M,ESurf::Paint);double A=-33;for(int I=0;A<30;++I){const double W0=2.2+int(Noise(I,3,5)*3)*2.2;PlateOn(M,Flat,A,A+W0,-82,86,4,0x2b3a48);A+=W0+3+int(Noise(I,4,5)*2)*2.4;}}
    {TArray<V,TInlineAllocator<48>> Led;for(double E:Row)Led.Add(V(X0+Bite(E)+3,E,Top(X0,E)-13));Neon(M,Led,2.6,LampWarm);}
    for(double E:{-150.,0.,150.})S.Lamp(V(-70,E,150),0xfff0d2,.9);
    auto Case=[&](double X,double E,double Yaw,double High,int K){Luggage(M,S.Floor(X,E,5),Yaw,High,Dye[K%4]);};
    ABoard(M,S.Floor(-206,-70,5),0,Sea0,26);PotPlant(M,S.Floor(-208,-206,5),1.7,White,Palm,S.Seed);LitterBin(M,S.Floor(-150,206,5),0,Teal);
    if(N==1)
    {
        // Nothing to sit on yet, so everybody sits on their luggage.
        Case(-62,-122,20,62,0);Case(-36,-86,-35,48,1);Case(-56,-40,10,70,2);Case(16,-104,50,52,3);Case(26,-34,-15,64,0);Case(-46,86,30,54,3);Case(-4,116,-20,68,1);Case(-60,136,5,46,2);Case(30,72,40,56,2);Bollard(M,S.Floor(-190,20,5),Yellow);Bollard(M,S.Floor(-190,80,5),Yellow);return;
    }
    for(int I=0;I<12;++I)CampChair(M,S.Floor(I<6?-52.:22.,-184+I%6*40.,5),(Noise(I,1,7)-.5)*16,Dye[(I+I/6)%4]);Case(-92,-164,15,54,1);Case(-14,-124,-30,60,3);Case(-90,-44,-12,48,2);
    Counter(M,V(-40,82,F),V(-8,190,F+60),Sea0,White);Register(M,V(-24,112,F+60),0);SignIcon(M,SideOf(V(-40,82,F),V(-8,190,F+60),Front),54,29,1.6,38,26,White);for(int I=0;I<3;++I)Soft(M,V(-22,160,F+63+I*5),{26,24,5},Dye[I],FRotator(0,I*4,0),1.6);
    GiantSuitcase(M,S.Floor(-184,154,5),1.2,10,Yellow);S.Lamp(V(-232,140,120),0xffe2a0,.9);
    if(N<3)return;
    {
        const V Lo(142,-152,286),Hi(158,152,406);
        {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,5,3,0x2b3642,0x36434f);for(double E:{-104.,0.,104.}){Rod(M,V(150,E,Top(140,E)-6),V(150,E,292),5.4,White,6);Rod(M,V(204,E,182),V(160,E,350),4,White,5);}Pillow(M,SideOf(Lo,Hi,Back),12,292,14,106,0,2,2,Sea0,.02);}
        const FFace Fr=SideOf(Lo,Hi,Front);{const FSkin Shine(M,ESurf::Glow);Pillow(M,Fr,7,297,7,113,0,2,2,0x123a5a,.02);SignIcon(M,Fr,246,68,3,82,26,0x9fe3ff);Loop(M,V(Lo.X,Lo.Y,Hi.Z-5),V(Hi.X,Hi.Y,Hi.Z-1),5,2,1,Yellow,Yellow);
            for(int I=0;I<4;++I){const double Z=96-I*24.;const C State0=I==1?C(Yellow):C(0x4fdb95);Badge(M,Fr,188,Z,3,6,6,State0,12);PlateOn(M,Fr,116,176-I%2*16,Z-5,Z+5,3,0xeaf7ff);PlateOn(M,Fr,66,104,Z-5,Z+5,3,0x8fc8ff);Pillow(M,Fr,18,54,Z-7,Z+7,2,4,2,State0,.02);}}
        for(int I=0;I<8;++I)S.Blink(V(138,152-(284-I*11.),304),3.6,0x9fe3ff,1-I*.125);S.Lamp(V(90,-90,350),0xbfe6ff,1);S.Lamp(V(90,90,350),0xbfe6ff,1);
        {const FSkin Shell(M,ESurf::Plastic);const FSpot Clock(M,V(150,0,406),0);Rod(M,V(0,0,0),V(0,0,16),4,Ink,6);const FSpot Out(M,V(-7,0,44),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{31,-14,Coral},{33,-10,Coral},{33,4,Coral},{30,7,Coral}},24);const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{30,6,White},{0,6.4,White}},24);}
        {const FSpot Clock(M,V(134,0,450));Stroke(M,Flat,P(0,0),P(0,20),4,2,Ink);Stroke(M,Flat,P(0,0),P(-14,-6),4,2.4,Ink);Badge(M,Flat,0,0,2.8,4,4,Coral,10);}
    }
    ClothRail(M,S.Floor(-112,72,5),0,86,3);StringLights(S,V(-126,-204,206),V(-184,146,258),26,18);PotPlant(M,S.Floor(-206,40,5),1.5,White,Palm,S.Seed+4);
}

// ---------------------------------------------------------------- 1 community centre

void CommunityHouse(FSite& S)
{
    // First the taped dance floor and a loudspeaker as tall as a house, then the long table under its own roof, then drinking water and a clubroom upstairs.
    Batch& M=S.M;const int N=S.Level;constexpr double F=6,Cx=-84,Cy=-78,R=146,Y0=-226,Y1=50,H=178;constexpr C Dye[]={Coral,Yellow,Teal};
    S.Reach(N>2?326:N>1?190:120);Pavement(S,-238,238,-238,238,0xe9e5dd,0xd8dedd,2,60);if(!S.Done()){S.Bulk+=FBox(V(-200,-190,0),V(30,30,60));}
    auto At=[&](double A,double Q,double Z){return S.Floor(Cx+FMath::Cos(A)*Q,Cy+FMath::Sin(A)*Q,Z);};
    if(S.Stage>0)
    {
        const FSkin Floor0(M,ESurf::Paint);constexpr int Seg=32;
        for(int J=0;J<Seg;++J)
        {
            const double A0=J*2*PI/Seg,A1=(J+1)*2*PI/Seg;const double Way=FMath::Abs(FMath::Fmod((A0+A1)*.5+.55,PI)-PI*.5);const bool Lit=Way<.2;auto Piece=[&](double Q0,double Q1,double Z,C T){Face(M,At(A0,Q0,Z),At(A0,Q1,Z),At(A1,Q1,Z),At(A1,Q0,Z),T);};
            if(S.Stage<2){Piece(1,R,8,0xc9cdcb);continue;}
            // A record as big as a dance floor: label, grooves, two streaks of light. The yellow tape was there first.
            Piece(1,40,8,Coral);Piece(40,46,8,White);for(int T=0;T<6;++T){const C Groove=T%2?0x4a5cb0:0x3f4f9c;Piece(46+T*14.,60+T*14.,8,Lit?Mix(Groove,White,.42):Groove);}Piece(130,139,8,0x34427f);Piece(139,R,8.6,J%4==3?C(Ink):C(Yellow));
        }
    }
    if(N>1)
    {
        const V Lo(166,Y0,F),Hi(228,Y1,H);Footing(S,V(50,Y0,F),V(228,Y1,F),6,0xe6dfd2);FMass Q(Lo,Hi,EWall::Render,Teal,White);Q.Holes[Front].Add({Y0+44,0,60,140,EHole::Door,White});for(double E:{-150.,-30.})Q.Holes[Back].Add({E,50,84,70});Raise(S,Q);
        {const FSkin Metal0(M,ESurf::Plastic);for(double E:{Y0+12,(Y0+Y1)*.5,Y1-12})Rod(M,V(62,E,F),V(62,E,H),6.4,White,9);}
        Canopy(S,V(44,Y0-6,H),V(234,Y1+8,H+18),Coral,0xf4f1ea,16,LampWarm);
    }
    if(N>2)
    {
        const V Lo(104,Y0+6,H+18),Hi(228,Y1-4,H+146);Storey(S,Lo,Hi,EWall::Render,White,EHole::Slide,3,12,98);Parapet(S,V(Lo.X,Lo.Y,0),V(Hi.X,Hi.Y,H+148),9,White,Yellow,0xd5dada);
    }
    if(!S.Done())return;
    {const FSpot Note(M,S.Floor(Cx,Cy,9.4),FRotator(-90,0,0));SignIcon(M,Flat,2,0,0,46,21,White);}
    for(int I=0;I<8;++I){const double A=I*PI*.25+.2;const FSpot Feet(M,At(A,88,9.2),FRotator(-90,FMath::RadiansToDegrees(A)+90,0));for(double E:{-1.,1.})Badge(M,Flat,E*8,E*5,0,4.8,9.5,0xe9edff,10);}
    {TArray<V,TInlineAllocator<40>> Ring;for(int I=0;I<=32;++I)Ring.Add(At(I*PI/16,R+3,9));Neon(M,Ring,2.6,0xffb1d4);}for(int I=0;I<12;++I)S.Blink(At(I*PI/6,R+3,14),4,I%3==0?0xff6bb0:I%3==1?0x5fe0ff:0xffe27a,I/12.);
    GiantSpeaker(S,S.Floor(78,152,5),1.24,32);S.Lamp(V(Cx,Cy,130),0xffc4dd,1);
    const V Pole[3]={S.Floor(-228,-228,4),S.Floor(-228,82,4),S.Floor(26,92,4)};{const FSkin Metal0(M,ESurf::Plastic);for(const V& Q:Pole){Rod(M,Q,Q+V(0,0,204),3.4,White,6);Lathe(M,Q,{{12,0,Coral},{11,8,Coral},{4,10,Coral}},10);}}
    StringLights(S,Pole[0]+V(0,0,202),Pole[1]+V(0,0,202),34,12);StringLights(S,Pole[1]+V(0,0,202),Pole[2]+V(0,0,202),28,11);if(N>1)StringLights(S,Pole[0]+V(0,0,202),V(46,Y0,H+14),30,12);
    ABoard(M,S.Floor(-206,122,5),0,Coral,21);LitterBin(M,S.Floor(216,216,5),0,Teal);
    if(N==1)
    {
        for(int I=0;I<3;++I)BenchSeat(M,S.Floor(112,-190+I*92.,5),0,Dye[I],White);for(int I=0;I<4;++I)PlasticStool(M,S.Floor(150+I%2*30,60+I*16.,5),Dye[I%3]);PotPlant(M,S.Floor(206,-210,5),1.6,White,Palm,S.Seed);PotPlant(M,S.Floor(206,20,5),1.4,White,Bloom,S.Seed+3);
        for(int I=0;I<4;++I){const V Q=S.Floor(-222+I*26.,214-I%2*18,5);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(0,0,1),{22,22,3},Coral,FRotator::ZeroRotator,1);Lathe(M,Q,{{8.6,2,Coral},{6.4,11,Coral},{6.4,11,White},{4.6,20,White},{4.6,20,Coral},{0,31,Coral}},9);}
        S.Lamp(V(70,-120,120),LampWarm,.7);return;
    }
    // The long table: homework at one end, cards at the other.
    const double Ym=(Y0+Y1)*.5,Tx=112;
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(Tx,Ym,F+53),{54,226,7},Panel,FRotator::ZeroRotator,2.4);}{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-88.,0.,88.})for(double X:{-18.,18.})Rod(M,V(Tx+X,Ym+E,F),V(Tx+X*.8,Ym+E,F+50),3,White,5);}
    for(int I=0;I<5;++I)for(double E:{-1.,1.})CafeChair(M,V(Tx+E*50,Ym-88+I*44,F),E<0?180:0,Dye[(I+(E>0?1:0))%3]);
    {const FSkin Paper(M,ESurf::Paint);for(int I=0;I<9;++I){const double E=Ym-98+I*24.5;if(I<4){Soft(M,V(Tx+(I%2?-10:12),E,F+58),{18,14,3},Dye[I%3],FRotator(0,I*17,0),.8);Soft(M,V(Tx+(I%2?10:-12),E+3,F+57.4),{15,20,1.6},White,FRotator(0,I*9,0),.4);}else for(int J=0;J<3;++J)Soft(M,V(Tx-12+J*11,E+(J%2)*5,F+57.4),{8,6,1.4},J%2?C(0xffd9d2):C(White),FRotator(0,I*31+J*40,0),.4);Lathe(M,V(Tx+(I%2?20:-20),E+9,F+56.6),{{3.4,0,Dye[I%3]},{4,9,Dye[I%3]},{3,9,White},{0,8,0x8a5a3c}},8);}}
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<4;++I){const V Q(Tx,Ym-84+I*56,H-34);Rod(M,Q,Q+V(0,0,34),1.2,Ink,3);Lathe(M,Q,{{17,0,Dye[I%3]},{14,10,Dye[I%3]},{4,17,Dye[I%3]}},12);Lathe(M,Q,{{0,1,LampWarm},{15,1.4,LampWarm}},12);}}for(double E:{-70.,70.})S.Lamp(V(60,Ym+E,130),0xffe6bd,1.1);
    {const FFace Fr=SideOf(V(166,Y0,F),V(228,Y1,H),Front);WallShelf(M,Fr,18,168,56,3,34,S.Seed,1.1);}
    {const FFace Fr=SideOf(V(44,Y0-6,H+18),V(60,Y1+8,H+82),Front);constexpr int Icons[]={11,21,20};if(N==2)for(int I=0;I<3;++I)LightBox(S,Fr,84+I*62,30,54,54,Dye[I],White,Icons[I]);else for(int I=0;I<3;++I)LightBox(S,SideOf(V(104,Y0+6,H+18),V(228,Y1-4,H+146),Front),46+I*88,156,58,58,Dye[I],White,Icons[I]);}
    if(N==2){SolarPanel(M,V(170,-150,H+18),92,70,0);Planter(M,V(200,-20,H+18),{110,30,26},90,White,Bloom,S.Seed,Coral);PotPlant(M,S.Floor(-190,190,5),1.8,White,Palm,S.Seed+2);BenchSeat(M,S.Floor(-120,196,5),-90,Yellow,White);return;}
    Railing(M,V(52,Y0+4,H+18),V(52,Y1,H+18),50,White,6,0xb7dfec);for(int I=0;I<3;++I)Planter(M,V(66,Y0+44+I*92,H+18),{58,18,18},90,White,Bloom,S.Seed+I,Dye[I]);for(int I=0;I<2;++I)SolarPanel(M,V(170,-146+I*112.,H+140),92,80,0);
    // Drinking water for everybody, a cooler the size of a kiosk.
    {const V Q=S.Floor(-172,176,5);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{64,-20,0xbfe4f5},{64,3,0xbfe4f5},{61,6,0xe4f4fb},{0,6,0xe4f4fb}},24);}GiantCooler(M,S.Floor(-172,176,11),1.3,14);S.Lamp(V(-228,150,150),0xa9dcff,1.1);
    {const V Q=S.Floor(-56,206,5);Counter(M,Q-V(20,52,0),Q+V(20,52,62),White,Teal);const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I){const double E=-36+I*24.;Pipe(M,{Q+V(8,E,62),Q+V(8,E,84),Q+V(-8,E,86),Q+V(-12,E,78)},2.2,Alu,5);Lathe(M,Q+V(-12,E,62),{{4,0,Dye[I%3]},{5,11,Dye[I%3]},{4,11,White},{0,9,0xbfe4f5}},8);}}
}

// ---------------------------------------------------------------- 2 shared kitchen

void SharedKitchen(FSite& S)
{
    // Two old brick halls get a new roof and a chef's hat between the gables. Then the big oven moves in, then the tasting tables.
    // The tables stand on the left because a big tree grows in front of the right corner.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8,X0=-6,X1=218,W=216,H=174,Rise=60;S.Reach(H+Rise);
    Pavement(S,-238,238,-238,238,0xd9dddc,0xc9d1cf,2,60);Footing(S,V(X0,-W,F),V(X1,W,F),8);
    for(const bool Bakes:{false,true})
    {
        const double A=Bakes?0:-W,B=Bakes?W:0,Cm=(A+B)*.5;FMass Q(V(X0,A,F),V(X1,B,H),EWall::Brick,Clinker,0x2b343c);Q.Gable=Rise;Q.Ridge=0;Q.Skip=1<<(Bakes?Left:Right);
        if(Bakes&&N<2)Q.Holes[Front].Add({Cm,0,132,128,EHole::Shutter,Teal});else Q.Holes[Front].Add({Cm,0,178,140,EHole::Store,0,Bakes?Cm-58:Cm-44});
        for(double X:{64.,152.})Q.Holes[Bakes?Right:Left].Add({X,42,70,78});Q.Holes[Back].Add({Cm,Bakes?42.:0.,84,Bakes?78.:132.,Bakes?EHole::Window:EHole::Shutter,Teal});
        Raise(S,Q);SheetRoof(S,V((X0+X1)*.5,Cm,H),X1-X0+26,B-A+6,Rise,0xeef2f2,Teal,90);
        if(!S.Done())continue;
        // Glass strips in the new roof.
        const FSkin Clear(M,ESurf::Glass);const double Half=(B-A)*.5+3;for(double E:{-1.,1.})for(int J=0;J<2;++J){const double Xa=42+J*84,Xb=Xa+56;auto On=[&](double X,double T){return V(X,Cm+E*Half*T,H+Rise*(1-T)+5);};if(E<0)Face(M,On(Xa,.78),On(Xb,.78),On(Xb,.3),On(Xa,.3),Pane);else Face(M,On(Xb,.78),On(Xa,.78),On(Xa,.3),On(Xb,.3),Pane);}
    }
    if(!S.Done())return;
    if(N>1)
    {
        // The oven: eight trays at once, seen through the front.
        const V In(X0+12,16,F+1),Out(X0+126,W-16,H-8);
        Room(S,In,Out,0xf2e4d2,0xc9b9a6,[&]
        {
            const V Lo(X0+62,36,F+2),Hi(X0+118,196,F+136);Soft(M,(Lo+Hi)*.5,Hi-Lo,0xaab6bc,FRotator::ZeroRotator,5);const FFace Fr=SideOf(Lo,Hi,Front);
            for(int J=0;J<8;++J){const double A=12+J%2*72,Z=14+J/2*28;Pillow(M,Fr,A,A+64,Z,Z+22,0,2,1.4,0xffa13c,.02);Loaves(M,Fr.At(A+32,Z+3,5),0,54,4,J%3==2?1:0,S.Seed+J);}
            for(double E:{54.,176.}){for(int J=0;J<4;++J){Soft(M,V(X0+34,E,F+22+J*24),{26,40,3},Alu);Loaves(M,V(X0+34,E,F+24+J*24),0,36,3,J%3,S.Seed+J*5);}for(double Q0:{-20.,20.})Rod(M,V(X0+34,E+Q0,F),V(X0+34,E+Q0,F+108),1.6,Steel,4);}
        });
        S.Lamp(V(X0-50,110,96),0xffb066,1.5);Chimney(S,V(168,150,H+18),16,214,Coral,1);Chimney(S,V(168,66,H+18),13,176,Teal,1);
    }
    Room(S,V(X0+12,-W+16,F+1),V(X0+126,-16,H-8),0xf4f1ea,0xcfd2cf,[&]
    {
        Counter(M,V(X0+44,-150,F+2),V(X0+78,-40,F+56),White,Alu);for(int I=0;I<3;++I)Lathe(M,V(X0+60,-58-I*34.,F+57),{{11,0,Alu},{12,15,Alu},{10,15,Steel},{0,13,I%2?C(0xd9772f):C(0xf0d9a4)}},12);
        const FFace B=InnerWall(V(X0+12,-W+16,F+1),V(X0+126,-16,H-8),Back);Hood(M,V(X0+100,-96,F+104),{44,110,26},30);WallShelf(M,B,114,172,70,2,30,S.Seed+4);Soft(M,V(X0+104,-184,F+48),{34,34,94},Alu,FRotator::ZeroRotator,3);
    });
    {const double Size=N==1?1.24:N==2?1.4:1.56;const V Seat(X0+34,0,H+2);SignPosts(M,Seat+V(6,-54,0),Seat+V(6,54,0),44,Teal);Plinth(S,Seat+V(2,0,34),84*Size*.8,100*Size,Teal);GiantHat(M,Seat+V(2,0,48),Size,0);S.Lamp(Seat+V(-90,0,90),0xfff0d8,1.1);}
    Awning(S,V(X0-2,-18,150),V(X0-2,-W+14,150),52,22,Teal,White,10);{const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);for(double E:{-W+12,0.,W-12})Sconce(S,Fr,Fr.Map(E),112);}
    if(N==1)
    {
        // The roof has just been mended. Flour is piling up, and the buckets for the drips are still out.
        for(int I=0;I<3;++I)PalletStack(M,S.Floor(-96-I%2*8,-184+I*82.,5),I*7,I==1?3:4,1,S.Seed+I);Forklift(M,S.Floor(-150,70,5),12,Yellow);PlankStack(M,S.Floor(-190,-150,5),90,150,3,S.Seed);
        for(int I=0;I<3;++I)Bucket(M,S.Floor(-60+I*20,150+I%2*24,5),I%2?C(Azure):C(Coral),1.2);PotPlant(M,S.Floor(-206,206,5),1.6,White,Palm,S.Seed);return;
    }
    Van(M,S.Floor(-122,164,5),0,White,Coral,2);PalletStack(M,S.Floor(-60,66,5),4,4,1,S.Seed+2);EBike(M,S.Floor(-190,60,5),110,Teal);
    if(N==2){Forklift(M,S.Floor(-120,-60,5),-20,Yellow);PlasticCrate(M,S.Floor(-56,-200,5),0,Yellow,0xe0a04c,S.Seed);PlasticCrate(M,S.Floor(-56,-200,32),6,Coral,0xe0a04c,S.Seed+1);PlasticCrate(M,S.Floor(-96,-204,5),12,Teal,0x7fb04d,S.Seed+2);PotPlant(M,S.Floor(-206,-206,5),1.6,White,Palm,S.Seed);return;}
    // Try before you buy.
    const double Z=S.Lift(-140,-120)+11;Deck(S,V(-232,-234,S.Lift(-140,-120)),V(-46,-14,Z),Decking,true);constexpr C Dye[]={Coral,Teal,Yellow};
    for(int I=0;I<4;++I){const V Q(I%2?-86.:-184.,-62-I/2*104.-I%2*18,Z);TableSet(M,Q,I*40,White,Dye[I%3],3,3);Loaves(M,Q+V(0,0,58),30,22,3,I%3,S.Seed+I);if(I==0||I==3)Parasol(M,Q+V(4,6,0),70,188,I?C(Teal):C(Coral),White);}
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-20.,-228.})Rod(M,V(-227,E,Z),V(-227,E,Z+190),3,Ink,6);}StringLights(S,V(-227,-228,Z+188),V(-227,-20,Z+188),22,13);StringLights(S,V(-227,-20,Z+188),V(X0,-10,H-4),24,13);StringLights(S,V(-227,-228,Z+188),V(X0,-W+6,H-4),24,13);
    CheeseWheel(M,V(-62,-212,Z),24,18,0xffcb45);for(int I=0;I<2;++I)Planter(M,V(-220,-62-I*122.,Z),{74,20,24},90,White,Bloom,S.Seed+I,Coral);ABoard(M,S.Floor(-212,12,5),0,Coral,2);S.Lamp(V(-150,-120,120),0xffdfae,1.2);
}

// ---------------------------------------------------------------- 3 smart irrigation

static TArray<V> Brook(const FSite& S)
{
    TArray<V> Out;for(const auto& Q:Curve({{V(238,44,0),1,0},{V(178,30,0),1,0},{V(112,-34,0),1,0},{V(34,-34,0),1,0},{V(8,44,0),1,0},{V(-34,112,0),1,0},{V(-92,132,0),1,0}},4))Out.Add(S.Floor(Q.At.X,Q.At.Y,0));return Out;
}
static V Beside(const TArray<V>& Path,int I,double Off)
{
    V D=Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(I-1,0)];D.Z=0;D=D.GetSafeNormal();return Path[I]+V(-D.Y,D.X,0)*Off;
}
static const P WaterBeds[3][2]={{P(-226,-226),P(-42,-140)},{P(-226,-118),P(-42,-32)},{P(6,112),P(100,226)}};
void SmartWater(FSite& S)
{
    // A brook in a concrete bed down to a pond, beds of vegetables along it. Phase 2 plants the banks, phase 3 waters by phone.
    Batch& M=S.M;const int N=S.Level;S.Reach(60);constexpr double Half=24;constexpr C Bed0=0xdfe4e5;const auto Path=Brook(S);const V Pond=S.Floor(-150,132,0);
    Lawn(S,-238,238,-238,238,10);
    const int Upto=S.Done()?Path.Num():FMath::Max(2,int(Path.Num()*FMath::Max(.15,S.Grow)));
    for(double E:{-1.,1.}){TArray<V,TInlineAllocator<40>> Kerb0;for(int I=0;I<Upto;++I)Kerb0.Add(Beside(Path,I,E*Half)-V(0,0,14));const FSkin Slab0(M,ESurf::Concrete);Sweep(M,Kerb0,11,32,Shade(Bed0,.9),Bed0);}
    if(!S.Done())
    {
        {const FSkin Earth(M,ESurf::Soil);for(int I=0;I+1<Upto;++I)Face(M,Beside(Path,I,-Half)+V(0,0,7),Beside(Path,I+1,-Half)+V(0,0,7),Beside(Path,I+1,Half)+V(0,0,7),Beside(Path,I,Half)+V(0,0,7),0x7a5a40);M.Oval(S.Floor(-60,-90,2),V(70,54,42),0x8a6646,10,6,.12);M.Oval(Pond,V(76,70,16),0x8a6646,12,5,.12);}
        Digger(M,S.Floor(60,60,4),200);BuildSite(S);return;
    }
    {
        const FSkin Water(M,ESurf::Glow);for(int I=0;I+1<Path.Num();++I)Face(M,Beside(Path,I,-Half+5)+V(0,0,10),Beside(Path,I+1,-Half+5)+V(0,0,10),Beside(Path,I+1,Half-5)+V(0,0,10),Beside(Path,I,Half-5)+V(0,0,10),I%2?0x46bfe6:0x3cb4e0);
    }
    {const FSkin Slab0(M,ESurf::Concrete);Lathe(M,Pond,{{86,-24,Shade(Bed0,.9)},{86,15,Bed0},{83,18,Bed0},{74,18,Bed0},{71,15,Shade(Bed0,.9)},{71,4,Shade(Bed0,.8)}},32);}{const FSkin Water(M,ESurf::Glow);Lathe(M,Pond,{{72,11,0x35b0dd},{40,11.6,0x49c4ea},{0,12,0x5fd2f2}},28);for(int I=0;I<3;++I)Soft(M,Pond+V(-20+I*18.,-24+I*22.,12.6),{26,2.4,.8},0xc4f3f8,FRotator(0,20,0),.3);}
    // Sluices: two posts, a yellow gate, a hand wheel.
    for(int I:{6,14,22})if(I+1<Path.Num())
    {
        const V A=Beside(Path,I,-Half),B=Beside(Path,I,Half);const FSkin Metal0(M,ESurf::Plastic);for(const V& Q:{A,B})Soft(M,Q+V(0,0,34),{9,9,56},Teal,FRotator::ZeroRotator,1.6);
        Rod(M,A+V(0,0,62),B+V(0,0,62),4,Teal,6);const V Mid=(A+B)*.5;Face(M,A+V(0,0,16),B+V(0,0,16),B+V(0,0,44),A+V(0,0,44),Yellow);Face(M,B+V(0,0,16),A+V(0,0,16),A+V(0,0,44),B+V(0,0,44),Yellow);Rod(M,Mid+V(0,0,44),Mid+V(0,0,76),2,Alu,5);Lathe(M,Mid+V(0,0,75),{{12,0,Coral},{14,2,Coral},{12,4,Coral}},12);
    }
    // Vegetable beds on pipes from the brook.
    constexpr int Crops[]={1,2,4};
    for(int I=0;I<3;++I)
    {
        const P A=WaterBeds[I][0],B=WaterBeds[I][1];Pad(S,A.X,B.X,A.Y,B.Y,0x7a5a42,ESurf::Soil);
        {const FSkin Rim(M,ESurf::Plastic);const P Corner[4]={A,P(B.X,A.Y),B,P(A.X,B.Y)};for(int J=0;J<4;++J){const P Q0=Corner[J],Q1=Corner[(J+1)%4];TArray<V,TInlineAllocator<8>> Edge;for(int K0=0;K0<=4;++K0){const P Q=FMath::Lerp(Q0,Q1,K0/4.);Edge.Add(S.Floor(Q.X,Q.Y,-8));}Sweep(M,Edge,7,24,0xe9eceb,White);}}
        const int NX=FMath::RoundToInt((B.X-A.X)/36.),NY=2;for(int X=0;X<NX;++X)for(int Y=0;Y<NY;++Y){const V Q=S.Floor(FMath::Lerp(A.X,B.X,(X+.5)/NX),FMath::Lerp(A.Y,B.Y,(Y+.5)/NY),6);Flora::Stamp(M,Flora::CropKey(Crops[I],FMath::Clamp(N,1,3),M.SeasonId),FTransform(FRotator(0,Noise(X,Y,I)*360,0),Q,V(1)),2);}
        const FSkin Hose(M,ESurf::Plastic);for(int Y=0;Y<NY;++Y){const double Yy=FMath::Lerp(A.Y,B.Y,(Y+.5)/NY)+16;TArray<V,TInlineAllocator<8>> Run;for(int K0=0;K0<=4;++K0)Run.Add(S.Floor(FMath::Lerp(A.X+4,B.X+(I<2?14:-4),K0/4.),Yy,9));Pipe(M,Run,2.4,Azure,5);}
    }
    {
        // The pump that feeds the pipes.
        const FSpot Pump(M,S.Floor(-4,-126,4));const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,4),{56,40,10},Concrete);RoundBox(M,V(-20,-13,10),V(10,13,38),11,5,Azure,Shade(Azure,1.08));Rod(M,V(8,0,24),V(26,0,24),8,Alu,8);Pipe(M,{V(-14,0,36),V(-14,0,62),V(-34,0,62),V(-34,0,6)},4.4,Azure,7);Pipe(M,{V(22,0,24),V(38,0,24),V(38,34,24),V(38,78,8)},4.4,Azure,7);const FSkin Shine(M,ESurf::Glow);Spark(M,V(-21,0,30),3.4,0x6fe6a0);
    }
    S.Lamp(Pond+V(0,0,70),0x9fe0ff,.9);S.Lamp(V(20,-10,70),0x9fe0ff,.8);
    // A path between beds and pond, low lights along it.
    {const FSkin Slab0(M,ESurf::Concrete);for(int I=0;I<7;++I){const V Q=S.Floor(-222+I*33.,8+I%2*5,3);Soft(M,Q,{28,52,12},Vary(0xe3e6e4,I,1,S.Seed,.03),FRotator(0,(I%3-1)*3,0),2.4);}}
    for(int I=0;I<(N>1?3:2);++I){const V Q=S.Floor(-206+I*80.,-24+I%2*66,3);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{5,0,White},{5,34,White}},8);Lathe(M,Q,{{9,42,White},{10,46,White},{0,49,White}},10);}const FSkin Shine(M,ESurf::Glow);Lathe(M,Q,{{6,34,0xfff0c4},{7,42,0xfff0c4}},8);S.Lamp(Q+V(0,0,44),0xffeec8,.5);}
    if(N==1){Digger(M,S.Floor(150,-150,4),150);{const FSkin Earth(M,ESurf::Soil);M.Oval(S.Floor(74,-176,2),V(54,46,34),0x8a6646,10,6,.12);}ABoard(M,S.Floor(-222,34,4),0,Azure,18);Bucket(M,S.Floor(-216,64,4),Coral,1.2);return;}
    // Citrus and reeds hold the banks.
    struct FTree {double X,Y,Size;int Lod;};static constexpr FTree Trees[]={{202,-24,.7,2},{122,50,.66,1},{182,146,.76,1}};   // fine leaves only where one sees them
    for(int I=0;I<UE_ARRAY_COUNT(Trees);++I)
    {
        const V Q=S.Floor(Trees[I].X,Trees[I].Y,2);Flora::Stamp(M,Flora::TreeKey(Flora::ESpecies::Citrus,I,M.SeasonId),FTransform(FRotator(0,I*67.,0),Q,V(Trees[I].Size)),Trees[I].Lod);
        const FSkin Stake(M,ESurf::Wood);for(double E:{-1.,1.})Rod(M,Q+V(E*20,E*10,0),Q+V(E*4,E*2,66),2,Panel,4);
    }
    for(int I=2;I<Path.Num()-2;I+=2)Plant(M,Beside(Path,I,(I%4?1:-1)*(Half+18)),.72+.2*Noise(I,1,3),I%6==0?Bloom:I%3==0?Shrub:Reeds,S.Seed+I,I%4?Coral:Yellow);for(int I=0;I<6;++I)Plant(M,Pond+Rad(I*1.05+.4,98),.8,I%2?Reeds:Bloom,S.Seed+40+I,0xa98be6);
    if(N==2){ABoard(M,S.Floor(120,-150,4),0,Leafy,24);PotPlant(M,S.Floor(180,-190,4),1.5,White,Bloom,S.Seed);return;}
    // The control corner.
    {const V Q=S.Floor(138,-160,0);const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,Q-V(86,68,40),Q+V(86,68,9),12,3,0xd9dee0,0xeceeee);}const double Zc=S.Lift(138,-160)+9;Plinth(S,V(128,-160,Zc),60,146,White);GiantPhone(S,V(122,-160,Zc+10),1.14,16);
    {const V Lo(176,-140,Zc),Hi(206,-96,Zc+86);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,4,3,White,0xe6edf0);const FFace Fr=SideOf(Lo,Hi,Front);Pillow(M,Fr,6,38,8,60,0,1.6,1.4,0xdfe6e8,.02);const FSkin Shine(M,ESurf::Glow);SignIcon(M,Fr,22,70,1,18,9,Yellow);for(int I=0;I<3;++I)Spark(M,Fr.At(12+I*10,50,3),2.4,0x6fe6a0);}
    {
        // Weather mast with its own panel.
        const V Q=S.Floor(208,-214,4);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,220),3.4,White,6);Rod(M,Q+V(0,-22,196),Q+V(0,22,196),2,White,5);Soft(M,Q+V(-9,0,150),{4,46,32},0x24427a,FRotator(-34,0,0),1);Ball(M,Q+V(0,22,206),V(7),White,9,6);{const FSkin Shine(M,ESurf::Glow);Spark(M,Q+V(0,0,223),4,0xff5b4a);}S.Blink(Q+V(0,0,224),5,0xff5b4a,0);
    }
    for(int I=0;I<3;++I)for(int J=0;J<2;++J){const V Q=S.Floor(FMath::Lerp(WaterBeds[I][0].X,WaterBeds[I][1].X,.27+J*.46),(WaterBeds[I][0].Y+WaterBeds[I][1].Y)*.5,4);const FSkin Shell(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,46),2.2,Alu,5);Lathe(M,Q+V(0,0,44),{{5,0,Azure},{6,5,Azure},{3,9,Azure},{0,10,Azure}},8);S.Blink(Q+V(-5,0,38),2.8,0x6fe6a0,(I*2+J)/6.);}
    S.Lamp(V(-134,-130,90),0xd9f5c4,.7);
}

// ---------------------------------------------------------------- 4 cold store

void ColdStore(FSite& S)
{
    // Racks under a roof first, then the cold room with the penguin, then a noodle bar for whoever waits for the boat.
    Batch& M=S.M;const int N=S.Level;constexpr double F=10,H=214;constexpr C Ice=0x2f9be8;constexpr C Dye[]={Azure,Coral,Yellow,Teal};
    S.Reach(N>1?H:180);Pavement(S,-238,238,-238,238,0xd3dbde,0xbccad0,2,60);Footing(S,V(26,-226,F),V(222,4,F),4);S.Bulk+=FBox(V(30,-222,0),V(218,0,176));
    {
        // Rack frames in blue and orange.
        const FSkin Metal0(M,ESurf::Plastic);const double Tall=FMath::Min(166.,S.Cut);if(Tall>30)for(double X:{52.,112.,152.,212.})for(int I=0;I<4;++I)Rod(M,V(X,-214+I*70.,F),V(X,-214+I*70.,Tall),3.6,Ice,4);
        if(Tall>70)for(double X:{52.,112.,152.,212.})for(double Z:{66.,118.})if(Z<Tall)Rod(M,V(X,-214,Z),V(X,-4,Z),3,0xff8a2e,4);
    }
    if(S.Done())
    {
        for(int I=0;I<3;++I)for(int L=0;L<3;++L)for(int Deep=0;Deep<2;++Deep)
        {
            const V Q(82+Deep*100.,-179+I*70.,F+L*54+(L?6:0));if(Deep&&L<2&&I)continue;const int What=(I+L*2+Deep)%4;
            if(L){const FSkin Shell(M,ESurf::Wood);Soft(M,Q-V(0,0,2),{62,62,4},Panel,FRotator::ZeroRotator,1);}
            if(What==0)for(int J=0;J<4;++J)PlasticCrate(M,Q+V(J%2*30.-15,0,J/2*20.),90,Dye[(I+J)%4],0,S.Seed+J);
            else if(What==1){const FSkin Shell(M,ESurf::Plastic);for(int J=0;J<2;++J)Soft(M,Q+V(0,J*30.-15,20),{54,28,38},J?C(0xeef4f6):C(0xd6ecf6),FRotator::ZeroRotator,3);PlateOn(M,SideOf(Q-V(27,29,0),Q+V(27,29,38),Front),8,22,10,26,.8,Ice);PlateOn(M,SideOf(Q-V(27,29,0),Q+V(27,29,38),Front),36,50,10,26,.8,Ice);}
            else if(What==2)for(int J=0;J<4;++J)Carton(M,Q+V(J%2*28.-14,J/2*28.-14,0),{27,27,32},J*3);
            else for(int J=0;J<3;++J){const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q+V(0,J*20.-20,0),{{9,0,Dye[J]},{10,3,Dye[J]},{10,30,Dye[J]},{8,34,Dye[J]},{0,34,White}},10);}
        }
        Canopy(S,V(26,-232,174),V(226,N>1?8.:12.,188),Ice,0xf2f6f7,8,0xd9f0ff);for(int I=0;I<2;++I)SolarPanel(M,V(130,-170+I*110.,188),92,120,0);S.Lamp(V(0,-110,120),0xdff2ff,1);
    }
    if(N>1)
    {
        const V Lo(14,16,F),Hi(222,232,H);Footing(S,Lo,Hi,8,0xc9d3d7);FMass Q(Lo,Hi,EWall::Render,0xf4fafc,Ice);Q.Round=8;Q.Band=46;Q.BandPaint=Ice;Q.Holes[Front].Add({86,0,112,138,EHole::Shutter,0xd9e6ec});Q.Holes[Right].Add({150,54,70,60});Q.Holes[Back].Add({180,0,62,132,EHole::Door,Ice});Raise(S,Q);Parapet(S,V(Lo.X,Lo.Y,0),Hi,10,0xf4fafc,Ice,0xdfe8ec,8);
        const FFace Fr=SideOf(Lo,Hi,Front);LightBox(S,Fr,Fr.Map(188),128,66,66,Ice,White,15);LightBox(S,Fr,Fr.Map(86),160,128,26,0x123a5a,White);
        {const FSkin Shine(M,ESurf::Glow);SignIcon(M,Fr,Fr.Map(44),160,16,18,15,0x9fe3ff);for(int I=0;I<6;++I)PlateOn(M,Fr,Fr.Map(132-I*12.),Fr.Map(124-I*12.),154,166,16,I<4?0x6fd6ff:0x2f5f80);const FFace Strip=SideOf(Lo,Hi,Front);for(int I=0;I<8;++I)PlateOn(M,Strip,Strip.Map(138-I*13.),Strip.Map(127-I*13.),2,70,3.4,I%2?0xbfe8f8:0xdff5fc);}
        for(int I=0;I<3;++I)Condenser(M,V(186,58+I*58.,H-10),0,1.15);{const double Size=N==2?1.26:1.42;const V Seat(74,124,H-10);Plinth(S,Seat,96*Size*.8,112*Size,Ice);GiantPenguin(M,Seat+V(4,0,14),Size,6);S.Lamp(Seat+V(-100,-20,90),0xcfeaff,1.2);}
        S.Vent(V(-4,86,30),Steam,.9);Bay(S,86,112,-120,8);S.Lamp(V(-40,120,120),0xcfeaff,1);
    }
    if(!S.Done())return;
    if(N==1)
    {
        // Fish straight from the boat, still on the ground.
        for(int I=0;I<5;++I)PlasticCrate(M,S.Floor(-60+I%3*44.,60+I/3*52.,5+(I>2?0:0)),I*8,Dye[I%4],0x9fc3d6,S.Seed+I);PlasticCrate(M,S.Floor(-60,60,32),6,Yellow,0x9fc3d6,S.Seed+9);IceFreezer(M,S.Floor(120,150,5),0,Azure);PalletStack(M,S.Floor(150,60,5),8,3,0,S.Seed+3);PalletStack(M,S.Floor(60,200,5),-5,2,2,S.Seed+5);
        Forklift(M,S.Floor(-110,-90,5),10,Yellow);ABoard(M,S.Floor(-206,120,5),0,Ice,3);Bay(S,-110,150,-200,20);PotPlant(M,S.Floor(-208,206,5),1.6,White,Palm,S.Seed);return;
    }
    Truck(M,S.Floor(-186,-112,5),90,Ice,White,2,15);if(N==2){Forklift(M,S.Floor(-90,90,5),0,Yellow);PlasticCrate(M,S.Floor(-110,200,5),0,Coral,0x9fc3d6,S.Seed);PlasticCrate(M,S.Floor(-60,204,5),8,Azure,0x9fc3d6,S.Seed+1);PlasticCrate(M,S.Floor(-60,204,32),2,Yellow,0x9fc3d6,S.Seed+2);PotPlant(M,S.Floor(-208,206,5),1.6,White,Palm,S.Seed);return;}
    // Noodles in seafood sauce. Scan to pay.
    {
        const double Z=S.Lift(-160,150)+8;{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(-208,70,Z-40),V(-108,232,Z),8,2,0xd9dee0,0xe6e9e9);}Counter(M,V(-190,84,Z),V(-152,218,Z+58),Coral,White);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-126,78,Z),V(-114,226,Z+122),4,2,White,White);for(double X:{-200.,-122.})for(double E:{80.,224.})Rod(M,V(X,E,Z),V(X,E,Z+122),3.4,White,6);}
        {const FFace B{V(-126.4,222,Z),V(0,-1,0),V(-1,0,0)};WallShelf(M,B,10,130,58,2,30,S.Seed+7,.9);}for(int I=0;I<3;++I)Lathe(M,V(-172,104+I*26.,Z+58),{{8,0,White},{14,9,Dye[I]},{12,9,0xe98f42},{0,10,0xffd978}},12);Lathe(M,V(-168,196,Z+58),{{15,0,Alu},{16,24,Alu},{13,24,Steel},{0,22,0xe98f42}},14);S.Vent(V(-168,196,Z+86),Steam,.7);
        Canopy(S,V(-222,68,Z+122),V(-106,234,Z+136),Coral,0xfff4e6,10,LampWarm);{const FFace Fr=SideOf(V(-222,68,Z+122),V(-106,234,Z+136),Front);Awning(S,Fr.At(8,2,0),Fr.At(158,2,0),14,16,Yellow,White,10);}
        Plinth(S,V(-160,151,Z+134),84,132,Yellow);GiantNoodles(M,V(-160,151,Z+148),1.02,0);S.Lamp(V(-232,150,Z+100),0xffd09a,1.3);for(int I=0;I<3;++I)BarStool(M,V(-218,104+I*46.,Z-3),Dye[I]);QrStand(M,S.Floor(-92,52,5),12,1);
    }
    StringLights(S,V(-222,70,144),V(14,20,H-6),30,16);
}

// ---------------------------------------------------------------- 5 boardwalk

static constexpr double RingIn=104,RingOut=180;
void ShoreWalk(FSite& S)
{
    // A round boardwalk keeps feet off the crab holes. Phase 2 adds a look-out and the coloured bins, phase 3 chairs, shade and honey water.
    Batch& M=S.M;const int N=S.Level;S.Reach(120);auto On=[&](double A,double Q,double Z){return S.Floor(FMath::Cos(A)*Q,FMath::Sin(A)*Q,Z);};constexpr double Up=20;constexpr int Boards=52;
    Pad(S,-238,238,-238,238,0xeed9a4,ESurf::Soil,26);const int Built=S.Done()?Boards:FMath::Max(3,int(Boards*FMath::Max(.1,S.Grow)));
    // Boards laid like rays, painted edges, legs below.
    for(int J=0;J<Built;++J)
    {
        const double A0=PI+J*2*PI/Boards+.008,A1=PI+(J+1)*2*PI/Boards-.008,Am=(A0+A1)*.5;const C K=Vary(Decking,J,2,S.Seed,.07);
        {const FSkin Wood0(M,ESurf::Wood,0,V(FMath::Cos(Am),FMath::Sin(Am),0));const V A=On(A0,RingIn,Up),B=On(A0,RingOut,Up),D=On(A1,RingOut,Up),E=On(A1,RingIn,Up),Low(0,0,-9);Face(M,A,B,D,E,K);Face(M,B+Low,D+Low,D,B,Shade(K,.62));Face(M,E+Low,A+Low,A,E,Shade(K,.62));}
        if(S.Done()){const FSkin Paint0(M,ESurf::Paint);for(const P& Q:{P(RingIn+5,RingIn+11),P(RingOut-11,RingOut-5)})Face(M,On(A0,Q.X,Up+.8),On(A0,Q.Y,Up+.8),On(A1,Q.Y,Up+.8),On(A1,Q.X,Up+.8),J%4<2?C(White):C(Coral));}
        if(J%4==0){const FSkin Leg(M,ESurf::Plastic);for(double Q:{RingIn+8,RingOut-8})Rod(M,On(A0,Q,-16),On(A0,Q,Up-6),4.4,Steel,5);}
    }
    if(!S.Done()){PlankStack(M,S.Floor(60,-40,4),30,150,4,S.Seed);BuildSite(S);return;}
    auto Ramp=[&](V A,V B,double Wide){const V Dir=(B-A).GetSafeNormal2D(),Over=V(-Dir.Y,Dir.X,0)*Wide*.5;const int Rows=FMath::Max(2,int((B-A).Size2D()/16));const FSkin Wood0(M,ESurf::Wood,0,Over.GetSafeNormal());for(int I=0;I<Rows;++I){const V Q0=FMath::Lerp(A,B,(I+.05)/Rows),Q1=FMath::Lerp(A,B,(I+.95)/Rows);const C K=Vary(Decking,I,5,S.Seed,.07);Face(M,Q0-Over,Q1-Over,Q1+Over,Q0+Over,K);for(double E:{-1.,1.}){const V O=Over*E;const V L(0,0,-9);if(E<0)Face(M,Q0+O+L,Q1+O+L,Q1+O,Q0+O,Shade(K,.62));else Face(M,Q1+O+L,Q0+O+L,Q0+O,Q1+O,Shade(K,.62));}}};
    Ramp(S.Floor(-240,0,7),S.Floor(-RingOut+3,0,Up),70);Ramp(S.Floor(RingOut-3,0,Up),S.Floor(240,0,7),70);
    // Inside the ring: a pool, stones, crab holes. Look, do not step.
    {
        const V O=S.Floor(14,10,0);{const FSkin Sand(M,ESurf::Soil);Lathe(M,O,{{60,1,0xe2c98f},{56,8,0xf0dcaa},{48,7,0xe2c98f},{46,3,0xc9ad74}},24,V(1,1.15,1));}{const FSkin Water(M,ESurf::Glow);Lathe(M,O,{{48,5.4,0x36b6d2},{24,5.8,0x4fcfe4},{0,6,0x6fe0ef}},24,V(1,1.15,1));}
        const int Old=M.TileSeed;M.TileSeed=S.Seed;{const FSkin Rock(M,ESurf::Stone);for(int I=0;I<7;++I){const double A=I*.9+.5;M.Oval(O+V(FMath::Cos(A)*56,FMath::Sin(A)*64,6),V(15+Noise(I,1,3)*9,13+Noise(I,2,3)*8,10+Noise(I,3,3)*8),I%2?0xb9b3a6:0xa7a69f,8,5,.14);}}M.TileSeed=Old;
        const FSkin Hole(M,ESurf::Soil);for(int I=0;I<9;++I){const double A=I*2.4,Q=70+Noise(I,4,3)*22;Lathe(M,On(A,Q,4),{{8,0,0xf4e3b6},{7,3.4,0xf6e8c2},{4.4,3.6,0xe2c98f},{4,1,0x5c4a38},{0,.8,0x4a3b2d}},9);}
        for(int I=0;I<4;++I)Plant(M,On(I*1.7+.9,92,2),.6,Reeds,S.Seed+I);{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I)Ball(M,On(I*1.3+.2,84,5),V(5,6,3.4),I%2?0xffb6a6:0xfff1df,7,4);}
    }
    for(int I=0;I<14;++I){const double A0=PI+(I+.5)*2*PI/14-.19,A1=A0+.38;Railing(M,On(A0,RingIn+2,Up),On(A1,RingIn+2,Up),42,White,1,0xbfe6f0);}
    for(int I=0;I<10;++I){const double A=PI+.32+I*(2*PI-.64)/9;if(FMath::Abs(FMath::Sin(A))<.3&&FMath::Cos(A)>0)continue;const V Q=On(A,RingOut-3,Up);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{5,0,White},{5,30,White},{4,33,White}},8);}const FSkin Shine(M,ESurf::Glow);Lathe(M,Q+V(0,0,24),{{5.6,0,0xfff0c4},{5.6,6,0xfff0c4}},8);S.Lamp(Q+V(0,0,34),0xffeec8,.45);}
    CrabSign(S,S.Floor(-206,206,4),N==1?1.1:1.2);S.Lamp(V(-236,200,150),0xffe28a,.9);
    if(N==1){ABoard(M,S.Floor(-216,-84,4),0,Coral,12);for(int I=0;I<3;++I)Bollard(M,S.Floor(-222,-52-I%2*0+I*52.,4),Yellow);PotPlant(M,S.Floor(204,206,4),1.7,White,Palm,S.Seed);return;}
    // Look-out on the corner, with a telescope.
    {
        const double Z=FMath::Max(S.Lift(180,170),S.Lift(120,110))+104;{const FSkin Metal0(M,ESurf::Plastic);for(double X:{110.,230.})for(double E:{100.,232.})Rod(M,S.Floor(X,E,-10),V(X,E,Z),6,White,7);Rod(M,S.Floor(110,100,10),V(230,100,Z-10),3,White,5);Rod(M,S.Floor(230,232,10),V(230,100,Z-10),3,White,5);}
        Deck(S,V(100,90,Z-8),V(240,240,Z+4),Decking,true);const V Q[4]={V(104,94,Z+4),V(236,94,Z+4),V(236,236,Z+4),V(104,236,Z+4)};Railing(M,Q[1],Q[2],50,White,2,0xbfe6f0);Railing(M,Q[2],Q[3],50,White,2,0xbfe6f0);Railing(M,V(104,140,Z+4),Q[0],50,White,1,0xbfe6f0);Railing(M,Q[0],Q[1],50,White,2,0xbfe6f0);
        Stairs(M,S.Floor(-20,190,4),V(100,190,Z+4),56,Panel,White);{const FSkin Metal0(M,ESurf::Plastic);const V T(200,120,Z+4);Rod(M,T,T+V(0,0,44),4,Azure,7);const FSpot Tube(M,T+V(0,0,50),FRotator(-8,40,0));RoundBox(M,V(-20,-9,-9),V(18,9,9),5,3,Azure,Azure);for(double E:{-5.,5.}){Rod(M,V(-20,E,0),V(-30,E,0),4.4,Ink,8);}}
        {const FSkin Shine(M,ESurf::Glow);Loop(M,V(98,88,Z-5),V(242,242,Z-1),4,1.6,1,LampWarm,LampWarm);}S.Lamp(V(90,150,Z-20),LampWarm,1);
        const FSkin Metal0(M,ESurf::Plastic);if(N>2){Rod(M,V(234,234,Z+4),V(234,234,Z+150),4,White,7);Rod(M,V(110,236,Z+4),V(110,236,Z+132),4,White,7);Rod(M,V(110,96,Z+4),V(110,96,Z+112),4,White,7);Rod(M,V(234,96,Z+4),V(234,96,Z+132),4,White,7);ShadeSail(M,V(110,96,Z+110),V(234,96,Z+130),V(234,234,Z+148),V(110,236,Z+130),18,Coral);}
        for(int I=0;I<(N>2?2:1);++I)CampChair(M,V(158,140+I*50.,Z+4),-20+I*30,I?C(Teal):C(Yellow));
    }
    {const FSpot Bins(M,S.Floor(-206,-144,4),0,1.02);SortBins(M,V::ZeroVector,0,4);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-88.,88.})Rod(M,V(26,E,0),V(26,E,118),3,White,6);Canopy(S,V(-34,-96,116),V(38,96,126),Teal,White,8,LampWarm);S.Lamp(V(-40,0,90),LampWarm,.8);}
    if(N==2){PotPlant(M,S.Floor(204,-204,4),1.8,White,Palm,S.Seed);BenchSeat(M,On(-1.1,(RingIn+RingOut)*.5+18,Up),63,White,Teal);BenchSeat(M,On(-2.1,(RingIn+RingOut)*.5+18,Up),120,White,Teal);return;}
    // Honey water, ten a cup, scan to pay.
    {
        const double Z=S.Lift(156,-160)+8;const FSpot Hut(M,V(160,-166,Z),20);{const FSkin Slab0(M,ESurf::Concrete);Lathe(M,V::ZeroVector,{{76,-40,0xd9dee0},{76,-2,0xe6e9e9},{74,0,0xeceeee},{0,0,0xeceeee}},6);}
        {const FSkin Shell(M,ESurf::Paint);Lathe(M,V::ZeroVector,{{56,0,0xffb52e},{56,56,0xffb52e},{56,56,White},{60,57,White},{60,62,White},{44,62,White}},6);Lathe(M,V::ZeroVector,{{46,60,0x7a5230},{46,128,0x7a5230}},6);}
        {const FSkin Shine(M,ESurf::Glow);Lathe(M,V::ZeroVector,{{47,72,0xffe3a0},{47,116,0xffe3a0}},6);}{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{0,126,Shade(Yellow,.8)},{78,126,Yellow},{80,130,Yellow},{80,138,Yellow},{76,141,0xffe08a},{0,146,0xffe08a}},6);for(int I=0;I<6;++I)Rod(M,Rad(I*PI/3,70,0),Rad(I*PI/3,70,127),3,White,6);}
        GiantHoney(M,V(0,0,143),.86,0);for(int I=0;I<3;++I)Lathe(M,V(-50+I*4.,-22+I*20.,62),{{4,0,0xffd36b},{5,12,0xffd36b},{4,12,White},{0,11,0xffb52e}},8);S.Lamp(V(-96,0,90),0xffd68a,1.2);
    }
    QrStand(M,S.Floor(78,-196,4),10,1);for(int I=0;I<3;++I){const double A=1.86+I*.42;constexpr C Dye[]={Coral,Yellow,Teal};Lounger(M,On(A,(RingIn+RingOut)*.5+4,Up),FMath::RadiansToDegrees(A)+90,Dye[I]);}Parasol(M,On(-1.72,RingOut-22,Up),62,168,Yellow,White);CampChair(M,On(-1.95,RingOut-34,Up),70,Coral);CampChair(M,On(-1.46,RingOut-34,Up),100,Teal);
    {const V Q=S.Floor(-40,-226,4);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,190),3.4,White,6);StringLights(S,Q+V(0,0,188),V(106,-190,158),20,10);StringLights(S,Q+V(0,0,188),V(-180,-226,122),16,8);}
}

// ---------------------------------------------------------------- moving parts

void LandmarkMoving(FSite& S,double Time)
{
    Batch& M=S.M;
    if(S.Kind==LandmarkKind+3)
    {
        const auto Path=Brook(S);const FSkin Water(M,ESurf::Glow);
        for(int I=0;I<9;++I)
        {
            // Light streaks drift with the current.
            const double T=FMath::Frac(Time*.045+I/9.)*(Path.Num()-2);const int J=int(T);const V Q=FMath::Lerp(Beside(Path,J,I%3*9.-9),Beside(Path,J+1,I%3*9.-9),T-J)+V(0,0,11.4),D=(Path[J+1]-Path[J]).GetSafeNormal2D()*10,Over=V(-D.Y,D.X,0)*.13;Face(M,Q-D-Over,Q+D-Over,Q+D+Over,Q-D+Over,0xd6f7fc);
        }
        if(S.Level>2)for(int I=0;I<3;++I)for(int J=0;J<2;++J)
        {
            const V Q=S.Floor(FMath::Lerp(WaterBeds[I][0].X,WaterBeds[I][1].X,.27+J*.46),(WaterBeds[I][0].Y+WaterBeds[I][1].Y)*.5,54);const double Turn=Time*(J?-1.9:1.9)+I;
            for(int Arm=0;Arm<2;++Arm)for(int K=0;K<6;++K){const double U=FMath::Frac(Time*1.6+K/6.);Spark(M,Q+Rad(Turn+Arm*PI-U*.5,U*46,FMath::Sin(U*PI)*16-U*U*42),2.6-U*.8,0xd6f4ff);}
        }
    }
    if(S.Kind==LandmarkKind+3&&S.Level>2){const double A=Time*.35;Drone(M,V(-122+FMath::Cos(A)*54,-129+FMath::Sin(A*2)*42,176+FMath::Sin(Time*.9)*8),FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(A*2)*84,-FMath::Sin(A)*54))+180,Time,White);}
    if(S.Kind==LandmarkKind+5)for(int I=0;I<3;++I)
    {
        // Crabs go sideways, stop, and go back.
        const double Beat=FMath::Sin(Time*(.31+I*.07)+I*2.1),A=I*2.1+.7+Beat*.34,Q=78+I%2*8;const FSpot Crab(M,S.Floor(FMath::Cos(A)*Q,FMath::Sin(A)*Q,4),FMath::RadiansToDegrees(A)+180);const FSkin Shell(M,ESurf::Plastic);
        const double Step=FMath::Abs(FMath::Cos(Time*(.31+I*.07)+I*2.1))>.25?FMath::Sin(Time*16+I):0;const TGuardValue<int> Simple(M.Detail,0);
        Ball(M,V(0,0,8),V(8,11,6),I%2?C(0xff7f5c):C(Coral),8,5);for(double E:{-1.,1.}){Ball(M,V(-9,E*11,12+Step*E),V(5,4.4,3.6),Coral,6,4);Spark(M,V(-6,E*3.4,15),1.8,Ink);for(int L=0;L<3;++L)Rod(M,V(-3+L*4.,E*9,7),V(-5+L*5.,E*17,1+FMath::Max(0.,Step*(L%2?1:-1)*E)*4),1.1,Coral,3);}
    }
}
static FTIPlace LandmarkPlace(int Id,FIntPoint Cell,int Stage,int Hours)
{
    FTIPlace B;B.Id=LandmarkId+Id;B.Kind=LandmarkKind+Id;B.Cell=Cell;B.Level=FMath::Max(1,Stage);B.Hours=Hours;B.Upgrade=Stage>0&&Hours>0;return B;
}
}

TArray<FTIPlace> Landmarks(const FSim& Sim,int Island)
{
    TArray<FTIPlace> Out;FIntPoint Cell;
    for(const auto& Project:Sim.S.CommunityProjects)
    {
        const auto* Plan=CommunityProjectDefinition(Project.Id);if(!Plan||Plan->Island!=Island||(Project.Stage==0&&!Project.Funded)||!Sim.CommunityProjectSite(Project.Id,Cell))continue;
        const bool Building=Project.Funded&&Project.HoursRemaining>0&&Project.Stage<3;Out.Add(Kit::LandmarkPlace(Project.Id,Cell,FMath::Clamp(Project.Stage+int(Project.Funded&&!Building),0,3),Building?Project.HoursRemaining:0));
    }
    return Out;
}
void CommunityLandmark(Batch& Mesh,FVector Location,int Id,int CompletedStage,bool Funded,int HoursRemaining,int SeasonIndex)
{
    const auto* Plan=CommunityProjectDefinition(Id);if(!Plan||Location.ContainsNaN())return;
    const int Stage=FMath::Clamp(CompletedStage+int(Funded&&HoursRemaining==0),0,3);if(Stage==0&&!Funded)return;
    const auto SavedFrame=Mesh.Frame;const int SavedSeason=Mesh.SeasonId,SavedSeed=Mesh.TileSeed,From=Mesh.Pos.Num();
    Mesh.Set(Location);Mesh.SeasonId=FMath::Clamp(SeasonIndex,0,3);Mesh.TileSeed=Id*97+7;
    {
        // Pictures are taken at the origin, there the flat middle of the first island serves as ground.
        const FIntPoint Cell(FMath::RoundToInt(Location.X/Unit),FMath::RoundToInt(Location.Y/Unit));const auto Site=Kit::LandmarkPlace(Id,Cell,Stage,Funded&&CompletedStage<3?FMath::Max(0,HoursRemaining):0);
        Kit::FSite S(Mesh,Site,Location.IsZero()?0:Plan->Island,Site.Kind);if(Stage==0)S.Progress(1.-double(Site.Hours)/FMath::Max(1,Plan->Phases[0].Hours));
        Kit::Construct(S);Kit::KeepLife(S);
    }
    if(Mesh.Detail)Mesh.Occlude(.75,Location.Z,From);
    Mesh.Frame=SavedFrame;Mesh.SeasonId=SavedSeason;Mesh.TileSeed=SavedSeed;
}

#if TIDE_TOOLS
static FAutoConsoleCommand GCommunityGeometryProbe(
    TEXT("Tide.ProbeCommunityArt"),
    TEXT("Check community landmark footprints, finite vertices, progression and transform restoration."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        int Cases=0,Failures=0;
        for(int Id=0;Id<CommunityProjectCount;++Id)
        {
            double PeakHalfXY=0,PeakHeight=0;int PeakVertices=0,ByStage[4]={0,0,0,0},Wrong=0,Turning=0;
            const auto* Plan=CommunityProjectDefinition(Id);const FIntPoint Sites[3]={{10,2},{6,-12},{5,11}};
            const V Real=WorldAt(Plan->Island,Pt(Sites[Plan->VistaVariant]),2);
            for(int Detail=0;Detail<=1;++Detail)for(int Stage=0;Stage<=3;++Stage)for(int State=0;State<3;++State)for(int SeasonIndex=0;SeasonIndex<4;++SeasonIndex)for(int There=0;There<2;++There)
            {
                Batch Mesh;Mesh.Detail=Detail;Mesh.Set({713,-421,31},27.,.87);const FTransform Saved=Mesh.Frame;Mesh.SeasonId=2;Mesh.TileSeed=81;
                const V Origin=There?Real:V::ZeroVector;CommunityLandmark(Mesh,Origin,Id,Stage,State>0,State==1?FMath::Max(1,Stage<3?Plan->Phases[Stage].Hours/2:1):0,SeasonIndex);
                const bool Restored=Mesh.Frame.Equals(Saved)&&Mesh.SeasonId==2&&Mesh.TileSeed==81;const int Still=Mesh.Pos.Num();
                if(There&&Still){FTIPlace Site;Site.Id=Kit::LandmarkId+Id;Site.Kind=Kit::LandmarkKind+Id;Site.Cell=Sites[Plan->VistaVariant];Site.Level=FMath::Max(1,Stage);Mesh.Set(Origin);Kit::Moving(Mesh,Site,SeasonIndex*3.7);Turning=FMath::Max(Turning,Mesh.Pos.Num()-Still);}
                FBox Bounds(ForceInit);bool Finite=true;for(const V& Point:Mesh.Pos){Finite&=!Point.ContainsNaN();Bounds+=Point-Origin;}for(const V& Way:Mesh.Nrm)Finite&=!Way.ContainsNaN();
                for(int I=0;I+2<Mesh.Ind.Num();I+=3)
                {
                    const int A=Mesh.Ind[I],D=Mesh.Ind[I+1],E=Mesh.Ind[I+2];const V Out=V::CrossProduct(Mesh.Pos[E]-Mesh.Pos[A],Mesh.Pos[D]-Mesh.Pos[A]);
                    Wrong+=Out.Size()>.6&&V::DotProduct(Out.GetSafeNormal(),(Mesh.Nrm[A]+Mesh.Nrm[D]+Mesh.Nrm[E]).GetSafeNormal())<-.12;
                }
                const double HalfXY=Mesh.Pos.IsEmpty()?0:FMath::Max(FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X)),FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y)));
                PeakHalfXY=FMath::Max(PeakHalfXY,HalfXY);PeakHeight=FMath::Max(PeakHeight,Mesh.Pos.IsEmpty()?0.:Bounds.GetSize().Z);PeakVertices=FMath::Max(PeakVertices,Still);if(State==0&&Detail)ByStage[Stage]=FMath::Max(ByStage[Stage],Still);++Cases;
                if(HalfXY>250.05||!Finite||!Restored||Still>28000)
                {
                    ++Failures;UE_LOG(LogTemp,Warning,TEXT("CommunityArtProbe failure id=%d stage=%d state=%d season=%d detail=%d there=%d halfXY=%.2f vertices=%d finite=%d restored=%d"),Id,Stage,State,SeasonIndex,Detail,There,HalfXY,Still,Finite,Restored);
                }
            }
            const V Low=Real-V(0,0,2);auto Rise=[&](double X,double Y){return Ground(Plan->Island,Pt(Sites[Plan->VistaVariant])+P(X,Y)*.5)-Low.Z;};
            UE_LOG(LogTemp,Display,TEXT("CommunityArtProbe id=%d halfXY=%.2f height=%.1f vertices=%d stages=%d/%d/%d moving=%d inside-out=%d slope front=%.0f back=%.0f left=%.0f right=%.0f"),Id,PeakHalfXY,PeakHeight,PeakVertices,ByStage[1],ByStage[2],ByStage[3],Turning,Wrong,Rise(-1,0),Rise(1,0),Rise(0,-1),Rise(0,1));
        }
        UE_LOG(LogTemp,Display,TEXT("CommunityArtProbe summary cases=%d failures=%d lotLimit=250.05 vertexLimit=28000"),Cases,Failures);
    }));
#endif
}
