#include "IslandBuildings.h"
#include "IslandCoach.h"

// Industry and heavy supply. Clean toy machines: every outline says what comes out of it, belts and arms move in the motion layer.
namespace Tide::Clay::Kit
{
constexpr C Yard=0xaab3b7,SteelWhite=0xe3eaec,Water0=0x2fa9da;
static C HallPaint(const FSite& S,C Own){return S.Style==0?Own:S.Style==1?S.Look.Wall:S.Style==2?C(0x6b7780):S.Style==3?C(0xe6dcc8):C(Clinker);}
static EWall HallSkin(const FSite& S){return S.Style==4?EWall::Brick:S.Style==3?EWall::Board:EWall::Sheet;}
static C TrimOf(const FSite& S,C Own){return S.Style==0?Own:S.Style==1?C(White):S.Style==2?C(Hazard):S.Style==3?C(Panel):C(Ink);}
// Sign on a round wall: a plate on four bolts that stands clear of the curve.
static void RoundSign(Batch& M,V Axis,double R,double Size,int Icon,C K,C Mark)
{
    const FFace F{Axis+V(-R,Size*.62,-Size*.62),V(0,-1,0),V(-1,0,0)};const double L=Size*1.24,Sag=R-FMath::Sqrt(FMath::Max(1.,R*R-L*L*.25));const FSkin Shell(M,ESurf::Plastic);Plaque(M,F,-1.6,L+1.6,-1.6,L+1.6,L*.2,-Sag-1,1.4,.6,Shade(K,.72));Plaque(M,F,0,L,0,L,L*.18,1.2,2.6,.7,K);Screws(M,F,5,L-5,5,L-5,2.6,1.3);SignIcon(M,F,L*.5,L*.5,2.8,Size*.86,Icon,Mark);
}
// Silo of concrete or steel: plinth with a door, rings, joints, a rail round the lid with a hatch.
static void Silo0(Batch& M,V At,double R,double High,C K,C Band,double Z0,double Z1)
{
    {const FSkin Base(M,ESurf::Concrete);Lathe(M,At,{{R+10,-16,Shade(Concrete,.8)},{R+10,5,Concrete},{R+9,6.4,Shade(Concrete,1.05)},{R,7,Concrete}},28);}
    const FSkin Shell(M,ESurf::Plastic);TArray<FTurn,TInlineAllocator<64>> T;T.Add({R+2,6.4,Shade(K,.8)});T.Add({R+2,10,Shade(K,.8)});T.Add({R,10.6,Shade(K,.9)});const int Rings=FMath::Max(3,FMath::RoundToInt((High-18)/44));auto Dye=[&](double Z){return Z>=Z0&&Z<Z1?Band:K;};double Last=10.6;
    for(int I=1;I<=Rings;++I){const double Z=FMath::Lerp(10.6,High-6,double(I)/Rings);for(double Cut:{Z0,Z1})if(Cut>Last+.5&&Cut<Z-2){T.Add({R,Last,Dye(Last+.1)});T.Add({R,Cut,Dye(Last+.1)});Last=Cut;}T.Add({R,Last,Dye(Last+.1)});T.Add({R,Z-1.8,Dye(Last+.1)});const C H=Shade(Dye(Last+.1),.86);T.Add({R,Z-1.8,H});T.Add({R+1,Z-1.4,H});T.Add({R+1,Z-.4,H});T.Add({R,Z,H});Last=Z;}
    T.Add({R+4,High-5,Shade(White,.86)});T.Add({R+4.6,High-4,White});T.Add({R+4.6,High+2,White});T.Add({R+3.4,High+3.4,White});T.Add({R*.24,High+R*.13,Shade(White,.96)});T.Add({R*.24,High+R*.13,Steel});T.Add({R*.25,High+R*.13+5,Steel});T.Add({0,High+R*.13+7,Alu});Lathe(M,At,T,32);
    for(int I=0;I<8;++I){const double A=(I+.5)*PI/4;Seam(M,{At+Rad(A,R+.15,11),At+Rad(A,R+.15,Z0-1)},Rad(A),.9,Shade(K,.87));if(High>Z1+12)Seam(M,{At+Rad(A,R+.15,Z1+1),At+Rad(A,R+.15,High-7)},Rad(A),.9,Shade(K,.87));Seam(M,{At+Rad(A,R+2,High+3.8),At+Rad(A,R*.26,High+R*.128+.4)},Rad(A,.13,1),1,Shade(K,.88));}
    const FSkin Rail0(M,ESurf::Metal);TArray<V,TInlineAllocator<30>> Top0,Mid0;for(int I=0;I<=24;++I){Top0.Add(At+Rad(I*PI/12,R+1,High+30));Mid0.Add(At+Rad(I*PI/12,R+1,High+17));if(I%3==0&&I<24)Rod(M,At+Rad(I*PI/12,R+1,High+2),At+Rad(I*PI/12,R+1,High+30),1,Yellow,5);}Pipe(M,Top0,1.3,Yellow,6);Pipe(M,Mid0,.8,Yellow,5);
}
// Standing tank with a flat cone on top, a painted band, plates, a stair that winds up to a railed platform, hatch, gauge pipe and a manhole at the foot.
static void RoundTank(Batch& M,V At,double R,double High,C K,C Band,int Icon=0)
{
    {const FSkin Base(M,ESurf::Concrete);Lathe(M,At,{{R+10,-14,Shade(Concrete,.8)},{R+10,4,Concrete},{R+9,5.4,Shade(Concrete,1.05)},{R+1,6,Concrete}},26);}
    {
        const FSkin Shell(M,ESurf::Plastic);TArray<FTurn,TInlineAllocator<40>> T;T.Add({R+2.4,5.6,Shade(K,.8)});T.Add({R+2.4,8,Shade(K,.8)});T.Add({R,8.4,Shade(K,.95)});T.Add({R,8.4,K});const double Top=High-4;constexpr int Rings=5;for(int I=0;I<Rings;++I){const double Z0=FMath::Lerp(8.4,Top,double(I)/Rings),Z1=FMath::Lerp(8.4,Top,double(I+1)/Rings);const C P0=I==3?Band:K;T.Add({R,Z0,P0});T.Add({R,Z1-1.6,P0});T.Add({R,Z1-1.6,Shade(P0,.86)});T.Add({R+.5,Z1-1.2,Shade(P0,.86)});T.Add({R+.5,Z1-.2,Shade(P0,.86)});T.Add({R,Z1,Shade(P0,.86)});}
        T.Add({R+3,High-3,Shade(White,.85)});T.Add({R+3.4,High-2,White});T.Add({R+3.4,High+2,White});T.Add({R+2.4,High+3.4,White});T.Add({R*.2,High+R*.24,Shade(K,1.02)});T.Add({R*.2,High+R*.24,Steel});T.Add({R*.22,High+R*.24+5,Steel});T.Add({R*.16,High+R*.24+8,Alu});T.Add({0,High+R*.24+9,Alu});Lathe(M,At,T,28);
        for(int J=0;J<Rings;++J)for(int I=0;I<7;++I){const double A=(I+J*.5)*2*PI/7;const V Dn=Rad(A);const double Z0=FMath::Lerp(8.4,Top,double(J)/Rings),Z1=FMath::Lerp(8.4,Top,double(J+1)/Rings)-1.8;Seam(M,{At+Dn*(R+.15)+V(0,0,Z0),At+Dn*(R+.15)+V(0,0,Z1)},Dn,.8,Shade(J==3?Band:K,.86));}for(int I=0;I<10;++I){const double A=I*PI/5;Seam(M,{At+Rad(A,R+1,High+3.9),At+Rad(A,R*.24,High+R*.23+.4)},Rad(A,.24,1),1,Shade(K,.88));}
        // Manhole and outlet at the foot, breather on the roof.
        const V Dn=Rad(PI*.93);{const FSpot Hole(M,At+Dn*R+V(0,0,28),FRotationMatrix::MakeFromZ(Dn).Rotator());Lathe(M,V::ZeroVector,{{11,-2,Shade(K,.8)},{11,2.4,Shade(K,.9)},{13,2.4,Steel},{13,4.6,Alu},{0,5.4,Alu}},16);for(int I=0;I<8;++I)Lathe(M,Rad(I*PI/4,11.4,4.6),{{1.3,0,Steel},{1.3,1.4,Steel},{0,1.8,Steel}},6);}Pipe(M,{At+Rad(PI*1.12,R-2,16),At+Rad(PI*1.12,R+13,16),At+Rad(PI*1.12,R+15,2)},3.4,Alu,9);Lathe(M,At+Rad(PI*1.12,R+7,16),{{6,-4,Coral},{6,4,Coral},{2,5,Steel},{2,10,Steel},{6,10.4,Coral},{6,11.6,Coral},{0,12,Coral}},10);
        Pipe(M,{At+Rad(2.2,R*.62,High+R*.09),At+Rad(2.2,R*.62,High+R*.09+15),At+Rad(2.2,R*.74,High+R*.09+18),At+Rad(2.2,R*.80,High+R*.09+12)},2.2,Alu,8);
    }
    // Stairs wind up the side that faces the yard, both rails follow them, brackets hold every third tread.
    {
        const FSkin Rail0(M,ESurf::Metal);const int Rows=int(High/9);TArray<V,TInlineAllocator<48>> Hand,Knee,Stile;for(int I=0;I<=Rows;++I){const double T=double(I)/Rows,A=PI*1.02+T*1.35;const V Q=At+Rad(A,R+11,8+T*(High-6));Soft(M,Q,{12,14,1.8},Steel,FRotator(0,FMath::RadiansToDegrees(A)+90,0),.5);const V Oo=At+Rad(A,R+18.4,8+T*(High-6));Stile.Add(Oo);Hand.Add(Oo+V(0,0,30));Knee.Add(Oo+V(0,0,16));if(I%4==0)Rod(M,Oo,Oo+V(0,0,30),1,Yellow,5);if(I%3==0)Rod(M,At+Rad(A,R,2+T*(High-6)),At+Rad(A,R+17,7+T*(High-6)),.9,Steel,4);}
        const double A1=PI*1.02+1.35;for(int I=1;I<=5;++I){const double A=A1+I*.11;Hand.Add(At+Rad(A,R+3,High+34));Knee.Add(At+Rad(A,R+3,High+18));if(I%2)Rod(M,At+Rad(A,R+3,High+2),At+Rad(A,R+3,High+34),1,Yellow,5);}Pipe(M,Stile,1.3,Steel,5);Pipe(M,Hand,1.3,Yellow,6);Pipe(M,Knee,.8,Yellow,5);
    }
    if(Icon)RoundSign(M,At+V(0,0,High*.70),R,High*.2,Icon,White,Band);
}
// Pipe bridge on portal frames: shoes, braces, flanges on every pipe, bands of colour, a valve.
static void PipeRack(Batch& M,V A,V B,double High,std::initializer_list<C> Paints)
{
    const V Dn=(B-A).GetSafeNormal(),Over=V::CrossProduct(V::UpVector,Dn);const double Len=(B-A).Size(),Half=double(Paints.size())*8+4;const int N=FMath::Max(1,int(Len/130));
    {
        const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<=N;++I){const V Q=FMath::Lerp(A,B,double(I)/N);for(double E:{-1.,1.}){Rod(M,Q+Over*E*Half,Q+Over*E*Half+V(0,0,High),2.6,Steel,8);Lathe(M,Q+Over*E*Half,{{7,-6,Concrete},{7,1.4,Concrete},{6,2,Steel},{6,3.4,Steel},{3.4,4,Steel}},8);Rod(M,Q+Over*E*Half+V(0,0,High-14),Q+Over*E*(Half-12)+V(0,0,High-1),1.5,Steel,6);}for(double Z:{0.,-7.})Rod(M,Q-Over*(Half+4)+V(0,0,High+Z),Q+Over*(Half+4)+V(0,0,High+Z),1.8,Steel,7);}
    }
    const FSkin Shell(M,ESurf::Plastic);int I=0;for(C K:Paints){const V Q=Over*((I-(double(Paints.size())-1)*.5)*16)+V(0,0,High+8);Rod(M,A+Q,B+Q,5.6,K,12);const int F=FMath::Max(2,int(Len/96));for(int J=0;J<=F;++J){const V O=FMath::Lerp(A,B,FMath::Clamp((J+.13*I)/F,.01,.99))+Q;Rod(M,O-Dn*1.4,O+Dn*1.4,7.4,Shade(K,.82),12);if(J<F)Rod(M,O+Dn*Len/F*.5-Dn*4,O+Dn*Len/F*.5+Dn*4,5.9,Mix(K,White,.7),12);}
        if(I==0){const V O=FMath::Lerp(A,B,.37)+Q;Rod(M,O-Dn*7,O+Dn*7,8,Shade(K,.8),12);Rod(M,O,O+V(0,0,17),1.6,Steel,6);Lathe(M,O+V(0,0,16),{{8,0,Coral},{9,1,Coral},{8,2,Coral},{6.6,1,Coral},{8,0,Coral}},14);for(int J=0;J<3;++J)Rod(M,O+V(0,0,17),O+V(0,0,17)+Rad(J*2.094,8),.7,Coral,4);}++I;}
}
static void MixerDrum(Batch& M,V At,double Yaw,double Turn,C K)
{
    // Turns every frame, so it stays simple: a spiral in two colours on a barrel with a proper belly.
    const FSpot Truck0(M,At,Yaw);const FSpot Lean(M,V(28,0,86),FRotator(0,180,0));const FSpot Tip(M,V::ZeroVector,FRotator(72,0,0));const FSkin Shell(M,ESurf::Plastic);
    constexpr int Seg=18,Rows=7;constexpr double R0[]={14,27,36,41,40,33,24,18},Z0[]={-63,-54,-40,-18,8,34,54,67};for(int J=0;J<Rows;++J)for(int I=0;I<Seg;++I){const C T=I%6<3?K:C(White);const int B=M.Pos.Num();for(int Q=0;Q<4;++Q){const int Row=J+(Q>1),Col=I+(Q==1||Q==2);const double A=Col*2*PI/Seg+Turn+Row*.26;const double Sl=Row==0?-.9:Row==Rows?.5:(R0[Row-1]-R0[Row+1])/(Z0[Row+1]-Z0[Row-1]);M.Vertex(Rad(A,R0[Row],Z0[Row]),V(FMath::Cos(A),FMath::Sin(A),Sl).GetSafeNormal(),T);}M.TriangleIndex(B,B+1,B+2);M.TriangleIndex(B,B+2,B+3);}Lathe(M,V::ZeroVector,{{0,-64,Steel},{14,-63,Steel}},12);Lathe(M,V::ZeroVector,{{18,66,Steel},{21,68,Steel},{21,73,Steel},{13,73,Ink},{0,64,Ink}},12);Lathe(M,V::ZeroVector,{{33,33,Steel},{35.6,34,Steel},{35,40,Steel},{31,41,Steel}},18);
}
static void MixerTruck(Batch& M,V At,double Yaw,C Cab)
{
    const FSpot Spot(M,At,Yaw);LorryFront(M,Cab,100,true);LorryFrame(M,-56,116,{34,78},50);const FSkin Shell(M,ESurf::Plastic);
    // Cradle for the drum, hopper with a ladder and platform, chute on its pivot, water tank, hoses.
    for(double E:{-1.,1.}){Rod(M,V(-34,E*24,34),V(-34,E*14,74),3.4,Steel,8);Rod(M,V(-20,E*24,34),V(-34,E*14,70),2.4,Steel,7);Rod(M,V(74,E*25,34),V(76,E*18,88),3.4,Steel,8);Rod(M,V(94,E*25,34),V(77,E*18,84),2.4,Steel,7);Rod(M,V(70,E*13,82),V(82,E*13,86),4,Shade(Steel,.7),9);}Soft(M,V(-37,0,72),{8,32,14},Steel,FRotator::ZeroRotator,2);
    Lathe(M,V(100,0,98),{{8,0,Steel},{10,2,Steel},{20,22,Alu},{21,22,Alu},{21,24,Alu},{19,24,Shade(Steel,.6)},{7,3,Shade(Steel,.5)}},14);for(double E:{-1.,1.})Rod(M,V(100,E*17,62),V(100,E*17,112),1.8,Steel,7);
    {const FSpot Chute(M,V(106,0,84),FRotator(-40,0,0));Sheet(M,2,8,[](double A,double U){const double Q=(U-.5)*PI*.95;return V(A*46,FMath::Sin(Q)*12,-FMath::Cos(Q)*9);},[&](double,double){return C(Alu);},V::UpVector,1.4);for(double X:{4.,40.})Pipe(M,{V(X,-12.6,1),V(X,-9,-8),V(X,0,-11),V(X,9,-8),V(X,12.6,1)},1.1,Steel,5);}Rod(M,V(108,0,36),V(108,0,76),2.6,Steel,8);
    LadderUp(M,V(92,-46,34),V(96,-26,112),V(0,-1,0),Yellow,false);{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(-46,-36,62),V(-46,36,62),8,Alu,12);}LorryTail(M,118,50);
}
static void Fan(Batch& M,V At,double R,double Angle,C K)
{
    const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I){const double A=Angle+I*2*PI/5;const V Out=Rad(A),Side(-Out.Y,Out.X,0);Face(M,At+Out*R*.16-Side*R*.08+V(0,0,1),At+Out*R*.92-Side*R*.15+V(0,0,1),At+Out*R*.94+Side*R*.16+V(0,0,5),At+Out*R*.16+Side*R*.1+V(0,0,3.4),K);}Lathe(M,At,{{R*.2,0,Ink},{R*.2,4,Ink},{R*.14,6.6,Ink},{0,7.4,Shade(Ink,1.3)}},10);
}
static void FanBox(Batch& M,V At,double R,double High,C K,C Rim)
{
    // Cooler on feet: panels with louvres, a bell mouth, guard rings with spokes over the dark.
    const double H=R+7;const V Lo=At-V(H,H,0),Hi=At+V(H,H,High);const FSkin Shell(M,ESurf::Plastic);for(double X:{-1.,1.})for(double Y0:{-1.,1.})Soft(M,At+V(X*(H-7),Y0*(H-7),1.6),{9,9,4},Rubber0,FRotator::ZeroRotator,.8);Stack(M,{{Lo.X+1,Hi.X-1,Lo.Y+1,Hi.Y-1,3,At.Z+3,Shade(K,.7)},{Lo.X,Hi.X,Lo.Y,Hi.Y,4,At.Z+4,Shade(K,.95)},{Lo.X,Hi.X,Lo.Y,Hi.Y,4,Hi.Z-3,K},{Lo.X+3,Hi.X-3,Lo.Y+3,Hi.Y-3,4,Hi.Z,Shade(K,1.04)}},true);
    Lathe(M,At+V(0,0,High),{{R+5,-.4,Shade(Rim,.8)},{R+4.4,1,Rim},{R+3,6.6,Rim},{R+2,8.4,Shade(Rim,1.05)},{R,8.4,Rim},{R-1.4,4,Shade(Rim,.7)},{R-2,1,Ink},{0,.6,0x39434b}},24);
    for(int D=0;D<4;++D){const FFace F=SideOf(Lo,Hi,D);const double W=2*H;for(double A:{.06,.53})Louvres(M,F,W*A,W*(A+.41),High*.18,High*.80,FMath::Max(3,int(High*.09)),Shade(K,.96));Screws(M,F,3.4,W-3.4,High*.10,High*.9,.2,1);}
}
// Something loose that was tipped out: steep in the middle, running out at the foot, with lumps around it.
static void Heap(Batch& M,V At,V Size,C K,int Seed)
{
    const FSkin Loose(M,ESurf::Soil);constexpr int N=30,Rows=8;const int Top=M.Vertex(At+V(Size.X*.04,-Size.Y*.03,Size.Z),V::UpVector,Shade(K,1.04));
    auto On=[&](double A,double R){const double Two=.9*FMath::Exp(-FMath::Square((A-2.2-Seed%3)/.8)),W=1+.10*FMath::Sin(A*3+Seed)+.06*FMath::Sin(A*5+Seed*2.1)+Two*.16;const double Fall=FMath::Pow(1-R,1.25)*.9+.10*(1-R)+.05*FMath::Sin(A*7+R*5+Seed)*R*(1-R)*2;return V(FMath::Cos(A)*Size.X*R*1.12*W,FMath::Sin(A)*Size.Y*R*1.12*W,Size.Z*Fall);};
    const int Base=M.Pos.Num();for(int R=1;R<=Rows;++R)for(int I=0;I<N;++I){const double A=I*2*PI/N,Rr=double(R)/Rows,E=.05;const V Q=On(A,Rr)+V(Noise(I,R,Seed)-.5,Noise(R,I,Seed)-.5,0)*Size.X*.03,Du=On(A+E,Rr)-On(A-E,Rr),Dv=On(A,FMath::Min(1.,Rr+E))-On(A,Rr-E);V Nn=V::CrossProduct(Dv,Du).GetSafeNormal();if(Nn.Z<0)Nn=-Nn;M.Vertex(At+Q-V(0,0,R==Rows?3:0),Nn,Vary(Shade(K,1.03-Rr*.12),I,R,Seed,.05));}
    for(int I=0;I<N;++I)M.TriangleIndex(Top,Base+I,Base+(I+1)%N);for(int R=0;R+1<Rows;++R)for(int I=0;I<N;++I){const int A=Base+R*N+I,B=Base+R*N+(I+1)%N;M.TriangleIndex(A,A+N,B+N);M.TriangleIndex(A,B+N,B);}
    const int Old=M.TileSeed;M.TileSeed=Seed;for(int I=0;I<16;++I){const double A=I*2.4+Seed,R=.72+.42*Noise(I,2,Seed),Sz=Size.X*(.03+.04*Noise(I,3,Seed));const V Q=R<1?On(A,R):V(FMath::Cos(A)*Size.X*R*1.12,FMath::Sin(A)*Size.Y*R*1.12,1);M.Oval(At+Q+V(0,0,Sz*.3),V(Sz*1.2,Sz,Sz*.8),Vary(K,I,4,Seed,.09),6,4,.16);}M.TileSeed=Old;
}
// ---------------------------------------------------------------- food and drink

struct FBelt {V A,B;};
static FBelt CaneBelt(const FSite& S){return {V(-206,S.Side*150,26),V(34,S.Side*150,196)};}
static void SugarCube(Batch& M,V At,double Size,FRotator Turn){const FSpot Spot(M,At,Turn);const FSkin Shine(M,ESurf::Glow);Soft(M,V::ZeroVector,V(Size),0xfdfefe,FRotator::ZeroRotator,Size*.1);for(int D=0;D<4;++D){const FFace F=SideOf(V(-Size*.5),V(Size*.5),D);for(int I=0;I<12;++I){const double A=Size*(.15+.70*FMath::Frac(I*.7548777+D*.31)),Z=Size*(.15+.70*FMath::Frac(I*.5698403+D*.47)),R=Size*(.034+.02*Noise(I,D,5));PlateOn(M,F,A-R,A+R,Z-R,Z+R,.5,I%3==0?C(0xb9d3e4):I%3==1?C(0xd2e3ee):C(0xe3dcf0));}}}
void SugarWorks(FSite& S)
{
    // Cane goes up the belt, sugar rests in a white silo, a cube as big as a car sits on top.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=4,X1=214,A=FMath::Min(Y*-6,Y*216),B=FMath::Max(Y*-6,Y*216),H=N==1?168:N==2?186:200;S.Reach(H);S.Trace=0;const C Wall=HallPaint(S,0xfaf6ea),Trim=TrimOf(S,0xff8f6b);
    YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,A,F),V(X1,B,F),5);
    FMass Q(V(X0,A,F),V(X1,B,H),HallSkin(S),Wall,Trim==White?C(Coral):Trim);Q.Band=24;Q.BandPaint=Trim==White?C(Coral):Trim;Q.Holes[Front].Add({Y*56,0,108,126,EHole::Store,0,Y*56});Q.Holes[Front].Add({Y*150,120,58,46,EHole::Open});for(int D:{Left,Right})for(double X:{X0+58,X1-56})Q.Holes[D].Add({X,62,72,50});Q.Holes[Back].Add({Y*100,0,96,126,EHole::Shutter,Trim==White?C(Coral):Trim});Raise(S,Q);
    Sawtooth(S,V(X0,A,H-2),V(X1,B,H),N==1?2:3,N==1?52:46,S.Style==2?C(0x596a74):S.Style==4?C(0x47535b):C(0xc2cfd4),Trim==White?C(Coral):Trim);
    // Silo, with a smaller one behind it from level two on.
    const V O(44,-Y*128,4);const double R=N==1?78:88,Tall=N==1?214:N==2?262:312;auto Bin=[&](V At,double Q0,double High)
    {
        const double Up=S.Done()?High:FMath::Clamp(High*S.Grow,20.,High);const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);if(!S.Done()){Lathe(M,At,{{Q0+10,-16,Concrete},{Q0+10,6,Concrete},{Q0,8,Concrete}},24);Lathe(M,At,{{Q0,6,0xb3b8ba},{Q0,Up,0xb3b8ba},{Q0-12,Up,0xd2d5d5},{Q0-12,Up-30,0x969b9e}},24);return;}
        const C Belt0=Trim==White?C(Coral):Trim;Silo0(M,At,Q0,High,White,Belt0,High*.2,High*.2+20);const double A0=PI+(Y>0?-.62:.62);LadderUp(M,At+Rad(A0,Q0+9,6),At+Rad(A0,Q0+9,High+20),Rad(A0),Yellow);
    };
    if(S.Stage>=1||S.Done()){Bin(O,R,Tall);if(N>1)Bin(V(170,-Y*166,4),62,Tall-74);if(N>2)Bin(V(-112,-Y*174,4),54,Tall-150);}S.Bulk+=V(-20,-Y*200,0);
    if(!S.Done())return;
    {const double Size=N==1?86:N==2?98:112;const V T0=O+V(0,0,Tall+20);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,T0-V(0,0,14),{{Size*.62,0,Trim==White?C(Coral):Trim},{Size*.62,12,Trim==White?C(Coral):Trim},{0,14,Trim==White?C(Coral):Trim}},20);}SugarCube(M,T0+V(0,0,Size*.5),Size,FRotator(0,Y*18,0));if(N>1)SugarCube(M,V(170,-Y*166,Tall-74+20+34),64,FRotator(0,-Y*24,0));if(N>2)SugarCube(M,V(-112,-Y*174,Tall-150+20+30),56,FRotator(0,Y*34,0));for(int I=0;I<4;++I){const V Q0=T0+Rad(I*1.7+.4,Size*.82,Size*(.55+.2*(I%2)));S.Blink(Q0,4.6,0xffffff,I*.25);}S.Lamp(T0+V(-90,0,50),0xf4fbff,1.1);}
    Room(S,V(X0+10,Y*56-50,F+1),V(X0+128,Y*56+50,F+124),0xf4f1e6,0xc9cfd0,[&]{for(int I=0;I<2;++I)Vat(M,V(X0+84,Y*56-24+I*48,F+1),21,66);for(int I=0;I<3;++I)Sack(M,V(X0+34,Y*56-30+I*30,F+2),90,.9,Coral);});
    // The belt, juice tanks, bags, a cart full of cane.
    const auto Belt=CaneBelt(S);Conveyor(M,Belt.A,Belt.B,48,Yellow,4);{const V H0=Belt.A+V(-4,0,-8);const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,H0+V(6,E*36,14),{52,5,44},Azure,FRotator(0,0,E*-18),2);}
    {const V Q0=S.Floor(-118,Y*(N>2?74:60),4);const FSkin Leaf(M,ESurf::Leaf);for(int I=0;I<12;++I){const double Z=9+I/4*13.,E=-22+I%4*14.5;Rod(M,Q0+V(-46,E,Z),Q0+V(46,E+(Noise(I,1,S.Seed)-.5)*8,Z),6,I%3?C(0xb7ce58):C(0xc98a86),7);}const FSkin Strap(M,ESurf::Plastic);for(double X:{-20.,20.})Soft(M,Q0+V(X,0,22),{3,62,46},Coral,FRotator::ZeroRotator,1);}
    if(N<3)PalletStack(M,S.Floor(-60,-Y*24,4),4,3,1,S.Seed);if(N<3)PalletStack(M,S.Floor(-150,-Y*150,4),-4,2,1,S.Seed+1);if(N>1)Truck(M,S.Floor(-138,-Y*(N>2?62:70),4),0,Coral,White,0,8);else Forklift(M,S.Floor(-150,-Y*50,4),180,Hazard);
    Chimney(S,V(150,Y*180,H+10),14,N==1?150:180,Trim==White?C(Coral):Trim,0);S.Vent(V(150,Y*180,H+(N==1?166:196)),Steam,1.2);S.Vent(O+V(0,0,Tall+30),Steam,.4);{const FSkin Steel0(M,ESurf::Metal);Pipe(M,{V(X0+40,Y*20,H+30),V(X0+30,-Y*20,H+44),V(X0+34,-Y*60,FMath::Min(H+44,Tall-10))},9,Alu,8);}
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);LightBox(S,Fr,Fr.Map(Y*56),142,84,26,Trim==White?C(Coral):Trim,White,20);S.Lamp(V(X0-60,Y*56,110),LampWarm,1.2);S.Lamp(V(-110,-Y*60,90),0xfff0d0,.8);
}

static V PressAt(const FSite& S){return V(56,-S.Side*(S.Level==1?40:52),(S.Level==1?180:S.Level==2?196:212));}
void CoconutPress(FSite& S)
{
    // On the roof a screw press squeezes a coconut, and a golden drop falls into the vat.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double H=PressAt(S).Z-4,X0=-20,X1=208,W=N==1?166:194;S.Reach(H);constexpr C Nut=0x9a6236,Oil=0xffbd2e;
    YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,S.Style==0?C(0xfff3d9):L.Wall,L.Frame);Q.Band=L.Skin==EWall::Render?26:0;Q.BandPaint=0x4a9a52;Q.Holes[Front].Add({-Y*(W-118),0,182,128,EHole::Store,0,-Y*(W-156)});Q.Holes[Front].Add({Y*(W-66),0,104,128,EHole::Shutter,0x4a9a52});for(int D:{Left,Right})for(double X:{X0+62,X1-58})Q.Holes[D].Add({X,56,76,58});Q.Holes[Back].Add({0,0,72,130,EHole::Door});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),10,S.Style==0?C(0xfff3d9):L.Wall,0x4a9a52,0xcfd5d2);
    if(!S.Done())return;
    Room(S,V(X0+12,FMath::Min(-Y*(W-28),-Y*(W-208)),F+1),V(X0+138,FMath::Max(-Y*(W-28),-Y*(W-208)),F+130),0xfaf6e8,0xcfd6cf,[&]{const double C0=-Y*(W-118);for(int I=0;I<2;++I){Vat(M,V(X0+92,C0-44+I*88,F+1),25,66);const FSkin Shine(M,ESurf::Glow);Lathe(M,V(X0+92,C0-44+I*88,F+62),{{23,0,Oil},{0,2,0xffd56a}},14);}const FSkin Shell(M,ESurf::Glow);for(int I=0;I<7;++I)Lathe(M,V(X0+34,C0-72+I*24,F+2),{{7.6,0,Oil},{8,4,Oil},{8,22,0xffcf5a},{3,29,0xffe9b0},{3,34,0xffe9b0},{4,34,White},{4,40,White},{0,41,White}},9);});
    // The press.
    {
        const double K=N==1?1.:N==2?1.14:1.28;const FSpot Frame0(M,PressAt(S),0,K);{const FSkin Wood0(M,ESurf::Plastic);RoundBox(M,V(-62,-88,-2),V(62,88,16),10,3,White,Pale);for(double E:{-1.,1.}){Soft(M,V(0,E*72,104),{24,20,196},Coral,FRotator::ZeroRotator,4);Lathe(M,V(0,E*72,200),{{14,0,Coral},{10,8,Yellow},{0,14,Yellow}},10);}Soft(M,V(0,0,188),{34,170,26},Coral,FRotator::ZeroRotator,6);Lathe(M,V(0,0,16),{{50,0,Steel},{54,4,Alu},{54,10,Alu},{46,12,Steel}},20);}
        const FSkin Shine(M,ESurf::Glow);Ball(M,V(0,0,66),V(48,48,44),Nut,18,11);for(int I=0;I<16;++I){const double A=I*2.4,Z=-.8+I*.1;const V U(FMath::Sqrt(1-Z*Z)*FMath::Cos(A),FMath::Sqrt(1-Z*Z)*FMath::Sin(A),Z);Worm(M,{{V(0,0,66)+U*V(48,48,44)-V(0,0,10),.3,0xb67f4c},{V(0,0,66)+U*V(50,50,46),2.6,0xb67f4c},{V(0,0,66)+U*V(48,48,44)+V(0,0,10),.3,0xb67f4c}},4);}for(int I=0;I<3;++I)Ball(M,V(-44,-12+I%2*24,72+I*8),V(4,6,6),0x4c2f1e,7,4);
        {const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(-58,0,12),{{9,0,Alu},{9,8,Alu},{12,10,Alu}},9);Pipe(M,{V(-40,0,20),V(-66,0,18),V(-74,0,8)},6,Alu,7);Lathe(M,V(-78,0,-76),{{0,0,Shade(Teal,.9)},{20,0,Shade(Teal,.9)},{27,30,Teal},{29,32,Teal},{24,31,Oil},{0,31,0xffd56a}},14);}
        S.Lamp(V(-110,0,60),0xffd98a,1.1);
    }
    {const V Q0=PressAt(S);const FSkin Metal0(M,ESurf::Plastic);const double K=N==1?1.:N==2?1.14:1.28;Rod(M,V(X0-1,Q0.Y-26*K,Q0.Z-82*K),V(Q0.X-78*K,Q0.Y-26*K,Q0.Z-82*K),4,Steel,5);Rod(M,V(X0-1,Q0.Y+26*K,Q0.Z-82*K),V(Q0.X-78*K,Q0.Y+26*K,Q0.Z-82*K),4,Steel,5);Soft(M,V(X0-14*K,Q0.Y,Q0.Z-79*K),{30*K,66*K,5},Steel);}
    // Tanks of oil, nuts in cages, husks in a bin, bottles on pallets.
    for(int I=0;I<(N==1?1:2);++I)Tank(M,V(126,Y*(W-36)-Y*I*54,H+30),V(20,Y*(W-36)-Y*I*54,H+30),24,SteelWhite,Oil);RoofGear(S,V(120,FMath::Min(-Y*(W-20),-Y*(W-110)),H-9),V(X1-12,FMath::Max(-Y*(W-20),-Y*(W-110)),H-9),4,1);
    for(int I=0;I<(N>1?3:2);++I){const V Q0=S.Floor(-150+I%2*4,-Y*(196-I*62.),4);{const FSkin Metal0(M,ESurf::Plastic);Loop(M,Q0-V(27,27,-6),Q0+V(27,27,14),4,0,3,0x4a9a52,0x4a9a52);Loop(M,Q0-V(27,27,-30),Q0+V(27,27,36),4,0,3,0x4a9a52,0x4a9a52);for(double X:{-26.,26.})for(double E:{-26.,26.})Rod(M,Q0+V(X,E,0),Q0+V(X,E,38),2.4,0x4a9a52,4);}const FSkin Husk(M,ESurf::Fur);for(int J=0;J<12;++J)M.Oval(Q0+V(-15+J%3*15,-15+J/3%3*15,12+J/9*13+J%2*3+(J>8?8:0)),V(10,10,10.5),J%4==1?C(0x86a84a):J%3?C(Nut):C(0xb27c49),7,5);}
    PalletStack(M,S.Floor(-70,Y*(W-6),4),4,2,0,S.Seed);Bay(S,Y*(W-66),112,-200,X0-14);if(N>1)Truck(M,S.Floor(-128,Y*(W-66),4),0,0x4a9a52,White,0,18);else Forklift(M,S.Floor(-120,Y*(W-66),4),180,Hazard);if(N>2)Chimney(S,V(170,Y*24,H-8),12,130,0x4a9a52,0);
    PotPlant(M,S.Floor(-60,-Y*(W-4),4),1.8,White,Palm,S.Seed);ABoard(M,S.Floor(-220,-Y*8,4),0,0xe09a1e,18);S.Lamp(V(X0-60,-Y*(W-118),110),LampWarm,1.2);S.Vent(V(150,Y*30,H+20),Steam,.8);
}

static constexpr int CanSeg=26;
static void GiantCan(Batch& M,V At,double R,double High,C Label,double Turn)
{
    // A tin that stands: ribs, paper label with a fish, lid with a ring to pull.
    const FSpot Spot(M,At,Turn);{const FSkin Shell(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{R-3,0,Steel},{R+3,2,0xe4eaec},{R+3,9,0xe4eaec},{R-2,12,Alu},{R-2,22,0xd9e1e4},{R,24,Alu},{R,High*.2,0xd9e1e4}},CanSeg);Lathe(M,V::ZeroVector,{{R,High*.8,0xd9e1e4},{R-2,High-20,Alu},{R-2,High-12,0xd9e1e4},{R+3,High-9,0xe4eaec},{R+3,High,0xf2f6f7},{R-5,High,0xf2f6f7},{R-8,High-7,Alu},{0,High-7,0xdfe6e8}},CanSeg);}
    {const FSkin Shine(M,ESurf::Glow);const C Pale0=0xfff3dc;Lathe(M,V::ZeroVector,{{R+1,High*.2,Yellow},{R+1,High*.25,Yellow},{R+1,High*.25,Label},{R+1,High*.42,Label},{R+1,High*.42,Pale0},{R+1,High*.62,Pale0},{R+1,High*.62,Label},{R+1,High*.75,Label},{R+1,High*.75,Yellow},{R+1,High*.8,Yellow}},CanSeg);
     // Fish bent around the can.
     auto On=[&](double U,double Z,double D){return Rad(PI-U/R,R+1+D,Z);};const double S0=R/92,Zm=High*.52;for(int I=0;I<9;++I){auto Fat=[&](double T){return 27*S0*FMath::Sqrt(FMath::Max(0.,1-FMath::Square(2*T-1)));};const double T0=I/9.,T1=(I+1)/9.,U0=(-56+T0*92)*S0,U1=(-56+T1*92)*S0;Face(M,On(U1,Zm-Fat(T1),2),On(U0,Zm-Fat(T0),2),On(U0,Zm+Fat(T0),2),On(U1,Zm+Fat(T1),2),I<2?Shade(Label,.92):Label);}M.Tri(On(30*S0,Zm,2),On(58*S0,Zm+24*S0,2),On(58*S0,Zm-24*S0,2),Label);Ball(M,On(-38*S0,Zm+7*S0,2),V(3,6,6)*S0,White,8,5);Ball(M,On(-39*S0,Zm+7*S0,4),V(3,3,3)*S0,Ink,6,4);}
    const FSkin Metal0(M,ESurf::Metal);TArray<V,TInlineAllocator<14>> Ring;for(int I=0;I<=12;++I)Ring.Add(V(-R*.26,0,High+3)+V(FMath::Cos(I*PI/6)*R*.34,FMath::Sin(I*PI/6)*R*.26,0));Pipe(M,Ring,R*.05,Steel,6);Ball(M,V(R*.12,0,High),V(R*.12,R*.12,5),Steel,8,4);
}
static FBelt TinBelt(const FSite&){return {V(-8,90,74),V(-214,90,74)};}
void TinFactory(FSite& S)
{
    // Long hall with a saw roof, a tin as tall as the house at its end, small ones running out in front.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8,X0=-4,X1=216;const double H=N==1?160:N==2?176:190,Y0=-250,Y1=476;S.Reach(H);S.Trace=0;const C Wall=HallPaint(S,0xe9f1f4),Trim=TrimOf(S,0x2f8fc4),Mark=Trim==White?C(0x2f8fc4):Trim;
    YardFloor(S,-243,243,-493,493,Yard,ESurf::Concrete);Footing(S,V(X0,Y0,F),V(X1,Y1,F),5);
    FMass Q(V(X0,Y0,F),V(X1,Y1,H),HallSkin(S),Wall,Mark);Q.Band=26;Q.BandPaint=Mark;Q.Holes[Front].Add({-174,0,112,128,EHole::Store,0,-174});Q.Holes[Front].Add({90,44,220,78,EHole::Open});for(double At:{280.,400.})Q.Holes[Front].Add({At,0,100,122,EHole::Shutter,Mark});Q.Holes[Left].Add({X0+60,60,72,50});Q.Holes[Left].Add({X1-60,60,72,50});Q.Holes[Right].Add({X0+60,60,72,50});Q.Holes[Right].Add({X1-60,60,72,50});for(int I=0;I<5;++I)Q.Holes[Back].Add({Y0+80+I*141,I==2?0.:62.,I==2?70.:96.,I==2?124.:46.,I==2?EHole::Door:EHole::Window});Raise(S,Q);
    for(int I=0;I<3;++I)Sawtooth(S,V(X0,Y0+I*242,H-2),V(X1,Y0+(I+1)*242,H),2,54+(N>1&&I==1?22:0),S.Style==2?C(0x596a74):S.Style==4?C(0x47535b):I%2?C(0xb7cbd4):C(0xc6d3d8),Mark);
    const double R=N==1?88:N==2?96:102,Tall=N==1?262:N==2?318:372;const V O(70,-372,F);{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(O.X-R-14,O.Y-R-14,-30),V(O.X+R+14,O.Y+R+14,F),20,2,0xc3ccd0,0xd6dddf);}S.Bulk+=V(O.X-R,O.Y-R,0);
    if(!S.Done()){if(S.Stage>=1){const FSkin Raw(M,ESurf::Metal);Lathe(M,O,{{R,0,0xb9c4c9},{R,FMath::Max(30.,Tall*S.Grow),0xc9d3d8},{R-8,FMath::Max(30.,Tall*S.Grow),0xd9e1e4},{R-8,10,0x8f9aa0}},24);}return;}
    GiantCan(M,O,R,Tall,0xf0584a,8);S.Lamp(O+V(-R-70,0,Tall*.55),0xffd9c8,1.3);for(int I=0;I<12;++I)S.Blink(O+Rad(I*PI/6,R+2,Tall+4),4,I%2?0xfff0c4:0xffb8a8,I/12.);if(N>1){GiantCan(M,V(-116,-420,5),46,110,0x2f9fc4,14);if(N>2)GiantCan(M,V(-150,-318,5),36,84,0xffb02e,-6);}
    {const FSkin Steel0(M,ESurf::Metal);const V P0=O+V(R*.5,R*.7,Tall-40);Pipe(M,{V(150,Y0+60,H+40),V(150,Y0+30,Tall*.72),V(O.X+R*.55,O.Y+R*.7,Tall*.72)},10,Alu,8);(void)P0;}
    Room(S,V(X0+10,-226,F+1),V(X0+116,-122,F+126),0xf6f8f8,0xd3dbde,[&]{Counter(M,V(X0+70,-204,F+1),V(X0+92,-144,F+54),Mark,White);PotPlant(M,V(X0+42,-208,F+1),1.1,White,Palm,S.Seed);WallShelf(M,InnerWall(V(X0+10,-226,F+1),V(X0+116,-122,F+126),Back),8,94,58,2,28,S.Seed,1.4);});
    Room(S,V(X0+10,-14,F+36),V(X0+120,194,F+126),0xf4f8f9,0xd3dbde,[&]{const FSkin Shell(M,ESurf::Metal);Soft(M,V(X0+60,90,F+58),{44,196,7},0xd3dde1);for(int I=0;I<9;++I)Lathe(M,V(X0+52,2+I*22,F+62),{{8,0,Alu},{8.6,2,Coral},{8.6,14,Coral},{8,16,Alu},{0,16,0xe4eaec}},8);for(int I=0;I<2;++I){Soft(M,V(X0+92,40+I*100,F+82),{40,50,50},I?C(Azure):C(Teal),FRotator::ZeroRotator,5);Soft(M,V(X0+72,40+I*100,F+88),{5,30,20},0xbdf3ff,FRotator::ZeroRotator,1);}});
    const auto Belt=TinBelt(S);Conveyor(M,Belt.A,Belt.B,44,Azure,4);PalletStack(M,S.Floor(-216,136,4),0,3,2,S.Seed);PalletStack(M,S.Floor(-150,168,4),4,2,2,S.Seed+1);
    // Fish in, steel in, tins out.
    for(int I=0;I<3;++I){PlasticCrate(M,S.Floor(-70,-24-I*3,4+I*28),I*5-4,I%2?C(Yellow):C(Azure),I==2?C(0xd9eef5):C(0x9fc4d6),S.Seed+I);PlasticCrate(M,S.Floor(-118,-20+I*2,4+I*28),I*4,I%2?C(Teal):C(Coral),I==2?C(0xd9eef5):C(0x7fa9c4),S.Seed+I+5);}{for(int I=0;I<2;++I)for(double E:{-1.,1.}){const FSkin Wood0(M,ESurf::Wood);Soft(M,S.Floor(-176+I*62,-90+E*24,5),{44,14,11},Panel,FRotator(0,0,E*24),1.2);}const FSkin Steel0(M,ESurf::Metal);for(int I=0;I<2;++I){const FSpot Coil(M,S.Floor(-176+I*62,-90,34),FRotator(90,0,0));TArray<FTurn,TInlineAllocator<32>> Coil0;for(int J=0;J<7;++J){const double Q0=13+J*2.85;const double Z0=J%2?.7:0;Coil0.Add({Q0,Z0,Shade(0xc9d3d8,J%2?.8:1)});Coil0.Add({Q0+2.5,Z0,Shade(0xc9d3d8,J%2?.8:1)});}Coil0.Add({33,1,0xdfe6e9});Coil0.Add({33,1,0xdfe6e9});Coil0.Add({33,51,0xdfe6e9});Coil0.Add({33,51,0xdfe6e9});for(int J=6;J>=0;--J){const double Q0=13+J*2.85;const double Z0=J%2?51.3:52;Coil0.Add({Q0+2.5,Z0,Shade(0xc9d3d8,J%2?.8:1)});Coil0.Add({Q0,Z0,Shade(0xc9d3d8,J%2?.8:1)});}Coil0.Add({13,0,Shade(Steel,.7)});Lathe(M,V(0,0,-26),Coil0,28);{const FSkin Shell(M,ESurf::Plastic);for(double Z0:{12.,38.})Lathe(M,V(0,0,-26+Z0),{{33.2,0,Azure},{33.8,.2,Azure},{33.8,2.4,Azure},{33.2,2.6,Azure}},28);}}}
    for(double E:{280.,400.})Bay(S,E,112,-226,X0-14);Truck(M,S.Floor(-128,280,4),0,Mark,White,2,3);if(N>1)Truck(M,S.Floor(-128,400,4),0,Coral,White,0,8);else{Forklift(M,S.Floor(-128,404,4),182,Hazard);PalletStack(M,S.Floor(-196,456,4),0,2,2,S.Seed+4);}
    const FFace Fr=SideOf(V(X0,Y0,F),V(X1,Y1,H),Front);LightBox(S,Fr,Fr.Map(-174),142,76,24,Mark,White,3);for(double E:{280.,400.})DoorLamp(S,Fr,Fr.Map(E),134,Mark);Canopy(S,V(X0-44,-240,F+134),V(X0+4,-110,F+142),Mark,White,7,LampWarm);for(int I=0;I<(N>1?3:2);++I)Condenser(M,V(178,60+I*70,H+8),0,1.1);Chimney(S,V(180,430,H-6),14,N==1?140:176,Coral,0);S.Vent(V(180,430,H+(N==1?140:176)),Steam,1.1);
    BenchSeat(M,S.Floor(-60,-226,4),0,White,Mark);S.Lamp(V(X0-60,-174,110),LampWarm,1.2);S.Lamp(V(X0-60,90,110),0xeaf6ff,1.2);S.Lamp(V(X0-60,340,120),0xfff0d0,1.1);
}

static void Bottle0(Batch& M,V At,double Size,C Band,C Cap,double Lean=0,int Seg=18)
{
    const FSpot Spot(M,At,FRotator(0,0,Lean),Size);const FSkin Shine(M,ESurf::Glow);constexpr C Deep=0x3fa8e4,Lit=0xa8e2fa;
    Lathe(M,V::ZeroVector,{{34,0,Deep},{40,6,Deep},{41,22,0x5bbbea},{38,27,0x5bbbea},{41,32,0x6cc6ef},{41,52,0x6cc6ef},{42.4,52,Band},{42.4,104,Band},{41,104,Lit},{38,110,Lit},{41,116,Lit},{41,128,Lit},{34,152,0xc9eefb},{16,172,0xdff6fd},{16,184,0xdff6fd},{18,184,Cap},{18,204,Cap},{15,208,Shade(Cap,1.06)},{0,208,Shade(Cap,1.06)}},Seg);
    if(Seg>12){SignIcon(M,FFace{V(-43,24,54),V(0,-1,0),V(-1,0,0)},24,24,.6,40,18,White);Soft(M,V(-31,-23,132),{3,5,26},White,FRotator(-14,36,0),1.4);}
}
static FBelt BottleBelt(const FSite& S){return {V(10,-S.Side*128,64),V(-216,-S.Side*128,64)};}
void BottlePlant(FSite& S)
{
    // Bottles bigger than people ride a belt across the roof. The hall below is glass, so one sees the water being filled.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=0,X1=210,W=N==1?178:200,H=N==1?162:N==2?176:190;S.Reach(H);S.Trace=0xa9e6ff;const C Wall=S.Style==0?C(White):L.Wall;constexpr C Aqua=0x2aa9dc;
    YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,-W,F),V(X1,W,F),5);FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,Wall,L.Frame);Q.Round=14;Q.Band=L.Skin==EWall::Render?24:0;Q.BandPaint=Aqua;Q.Holes[Front].Add({Y*(W-124),0,200,130,EHole::Store,0,Y*(W-170)});Q.Holes[Front].Add({-Y*128,34,72,70,EHole::Open});for(int D:{Left,Right})for(double X:{X0+60,X1-58})Q.Holes[D].Add({X,40,84,76,EHole::Slide});Q.Holes[Back].Add({0,0,110,126,EHole::Shutter,Aqua});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),8,Wall,Aqua,0xcbd7dc,14);
    if(!S.Done())return;
    Room(S,V(X0+12,FMath::Min(Y*(W-26),Y*(W-222)),F+1),V(X0+136,FMath::Max(Y*(W-26),Y*(W-222)),F+132),0xeef9fd,0xcfdde2,[&]{const double C0=Y*(W-124);Lathe(M,V(X0+92,C0,F+1),{{44,0,Steel},{44,8,Alu},{38,12,Aqua},{38,30,Aqua},{40,32,White},{40,36,White},{12,38,White},{12,86,Alu},{34,88,Aqua},{34,104,Aqua},{0,106,White}},20);for(int I=0;I<10;++I)Bottle0(M,V(X0+92,C0,F+38)+Rad(I*PI/5,30),.21,Coral,White,0,8);for(int I=0;I<5;++I)Bottle0(M,V(X0+32,C0-76+I*38,F+2),.3,I%2?C(Teal):C(Coral),White,0,8);});
    // The belt on the roof.
    {
        const double Z=H+30,K=N==1?1.02:N==2?1.1:1.16;Conveyor(M,V(X0+46,-W+14,Z),V(X0+46,W-14,Z),84,Yellow,H-10);const int Count=N==1?1:N==2?2:3;constexpr C Bands[]={Coral,Teal,Yellow},Caps[]={Azure,Coral,Teal};for(int I=0;I<Count;++I){const double E=Count==1?0:FMath::Lerp(-W+72,W-72,double(I)/(Count-1));Bottle0(M,V(X0+46,E,Z),K,Bands[(I+S.Seed)%3],Caps[(I+S.Seed)%3]);S.Lamp(V(X0-60,E,Z+90),0xa9e6ff,.9);}
        if(Count==1){const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Bottle0(M,V(X0+46,E*112,Z),.5,Teal,Coral,0,12);}
    }
    // Tanks, pipes, crates of bottles.
    if(N>1)for(int I=0;I<N-1;++I)RoundTank(M,V(154,Y*(-60+I*96),H-8),36,86,White,Aqua);RoofGear(S,V(120,FMath::Min(-Y*(W-14),-Y*110),H-7),V(X1-12,FMath::Max(-Y*(W-14),-Y*110),H-7),3,1);const auto Belt=BottleBelt(S);Conveyor(M,Belt.A,Belt.B,40,Azure,4);
    for(int I=0;I<2;++I){const V Q0=S.Floor(-206+I*74,-Y*(198+I*4),4);Pallet(M,Q0,0);const FSkin Shell(M,ESurf::Plastic);for(int R=0;R<2;++R){Soft(M,Q0+V(0,0,20+R*31),{74,74,8},Aqua,FRotator::ZeroRotator,1.6);const TGuardValue<int> Simple(M.Detail,0);for(int J=0;J<16;++J)Lathe(M,Q0+V(-27+J%4*18,-27+J/4*18,24+R*31),{{7,0,0x6cc6ef},{7,16,0x9fdcf5},{3,21,White},{3,25,J%2?C(Coral):C(Teal)},{0,25,Coral}},6);}}
    if(N>1)Truck(M,S.Floor(-132,Y*(W-60),4),0,Aqua,White,0,18);else{Forklift(M,S.Floor(-130,Y*(W-60),4),180,Hazard,false);}Marks(S,V(-236,Y*(W-124),0),V(-20,Y*(W-124),0),5,LineYellow);if(N<3)Scooter(M,S.Floor(-150,Y*30,4),12,Aqua,White);else{Tank(M,S.Floor(-190,Y*36,40),S.Floor(-80,Y*36,40),25,White,Aqua);}ABoard(M,S.Floor(-222,Y*2,4),0,Aqua,1);PotPlant(M,S.Floor(-44,Y*(W+20),4),1.3,White,Palm,S.Seed);
    Canopy(S,V(X0-42,FMath::Min(Y*(W-24),Y*(W-224)),F+136),V(X0+5,FMath::Max(Y*(W-24),Y*(W-224)),F+144),Aqua,White,8,0xe6f6ff);S.Lamp(V(X0-60,Y*(W-124),110),0xe6f6ff,1.3);
}

// ---------------------------------------------------------------- stone

static constexpr double KilnR=44;static FBelt Kiln(const FSite&){return {V(330,-180,206),V(330,330,166)};}
void CementPlant(FSite& S)
{
    // A tower that heats, a kiln that turns, silos that store, a filter that keeps the dust in. Mixer trucks wait in line.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8;S.Trace=0;const C Wall=HallPaint(S,0xf1f4f4),Trim=TrimOf(S,0x2f9f8a),Mark=Trim==White?C(0xff7a68):Trim;YardFloor(S,-493,493,-493,493,Yard,ESurf::Concrete);const double TowerH=N==1?460:N==2?560:660;S.Reach(200);
    // Office and control room at the gate.
    {FMass Q(V(-150,-420,F),V(20,-160,150),S.Style==0?EWall::Render:S.Look.Skin,S.Style==0?C(White):S.Look.Wall,S.Look.Frame);Q.Holes[Front].Add({-250,0,120,122,EHole::Store,0,-250});Q.Holes[Front].Add({-372,42,64,62});for(int D:{Left,Right})Q.Holes[D].Add({-66,44,110,60,EHole::Slide});Footing(S,Q.Lo,V(Q.Hi.X,Q.Hi.Y,F),6);Raise(S,Q);Parapet(S,V(-150,-420,0),V(20,-160,150),9,S.Style==0?C(White):S.Look.Wall,Mark,0xcdd4d5);
     if(N>1){const V T0(-118,-400,150),T1(14,-240,268);Storey(S,T0,T1,S.Look.Skin2,S.Look.Wall2,EHole::Slide,2,14,82);Parapet(S,V(T0.X,T0.Y,0),T1,8,S.Look.Wall2,Mark,0xcdd4d5);}}
    // Preheater tower: four floors of steel with a cyclone on each.
    const double Up=S.Done()?TowerH:FMath::Max(40.,TowerH*S.Grow);{const FSkin Metal0(M,ESurf::Plastic);const V O(330,-330,0);constexpr double Hf=84;const int Bays=N+3;const double Bay0=TowerH/Bays;for(double X:{-1.,1.})for(double E:{-1.,1.})Soft(M,O+V(X*Hf,E*Hf,Up*.5),{13,13,Up},Mark,FRotator::ZeroRotator,2);for(int I=1;I<=Bays;++I){const double Z=I*Bay0;if(Z>Up+1)break;Soft(M,O+V(0,0,Z),{Hf*2+34,Hf*2+34,8},I%2?C(0xdfe5e6):C(0xcfd7d9),FRotator::ZeroRotator,2);for(double E:{-1.,1.}){Rod(M,O+V(-Hf,E*Hf,Z-Bay0),O+V(Hf,E*Hf,Z),2.6,Mark,4);Rod(M,O+V(E*Hf,-Hf,Z),O+V(E*Hf,Hf,Z-Bay0),2.6,Mark,4);}}
        S.Bulk+=O-V(Hf,Hf,0);S.Bulk+=O+V(Hf,Hf,200);if(S.Done()){for(int I=0;I<Bays;++I){const V Q=O+V(I%2?26:-26,I%2?-20:24,I*Bay0+14);const double T=FMath::Min(1.,Bay0/120);Lathe(M,Q,{{10,0,Steel},{10,14*T,SteelWhite},{40,60*T,SteelWhite},{42,66*T,I%2?Mark:C(0xf0a24a)},{42,84*T,I%2?Mark:C(0xf0a24a)},{42,96*T,SteelWhite},{20,104*T,SteelWhite},{20,112*T,Steel}},14);if(I)Pipe(M,{Q+V(0,0,100*T-Bay0),Q+V(I%2?-40:40,0,96*T-Bay0+20),Q+V(I%2?-40:40,0,40*T)},9,Alu,7);}for(int I=1;I<=Bays;++I){const double Z=I*Bay0+4;Railing(M,O+V(-Hf-15,-Hf-15,Z),O+V(-Hf-15,Hf+15,Z),32,Yellow,3);Railing(M,O+V(-Hf-15,Hf+15,Z),O+V(Hf+15,Hf+15,Z),32,Yellow,3);}
            S.Blink(O+V(0,0,TowerH+80),6,0xff4a3a,0);Rod(M,O+V(0,0,TowerH),O+V(0,0,TowerH+78),3,White,5);S.Lamp(O+V(-120,0,TowerH*.6),0xfff0d0,.9);}}
    // Silos in a row with a bridge on top.
    const int Bins=N==1?2:N==2?3:4;const double Bh=N==1?286:N==2?320:346,Br=66;for(int I=0;I<Bins;++I){const V O(110,96+I*(N==3?124:136),0);const double Hh=S.Done()?Bh:FMath::Clamp(Bh*S.Grow,20.,Bh);if(S.Done())Silo0(M,O,Br,Hh,0xeef1f1,Mark,Hh*.78,Hh*.88);else{const FSkin Base(M,ESurf::Concrete);Lathe(M,O,{{Br+10,-14,Concrete},{Br+10,6,Concrete},{Br,8,Concrete}},22);Lathe(M,O,{{Br,6,0xd9dedf},{Br,Hh*.5,0xeef1f1},{Br+2,Hh*.5+3,0xd3d9da},{Br,Hh*.5+6,0xeef1f1},{Br,Hh*.78,0xeef1f1},{Br,Hh*.78,S.Done()?Mark:C(0xeef1f1)},{Br,Hh*.88,S.Done()?Mark:C(0xeef1f1)},{Br,Hh*.88,0xeef1f1},{Br,Hh-4,0xeef1f1},{Br+4,Hh-2,White},{Br+4,Hh+4,White},{0,Hh+8,0xe3e8e8}},22);}S.Bulk+=O-V(Br,Br,0);S.Bulk+=O+V(Br,Br,150);
        if(S.Done())RoundSign(M,O+V(0,0,Bh*.52),Br,56,I%2?8:22,White,Mark);}
    const auto K=Kiln(S);{const FSkin Slab0(M,ESurf::Concrete);for(double T:{.16,.5,.84}){const V Q=FMath::Lerp(K.A,K.B,T);const double Hh=S.Done()?Q.Z-KilnR+2:FMath::Min(Q.Z-KilnR+2,S.Cut);if(Hh>6)Soft(M,V(Q.X,Q.Y,Hh*.5-6),{KilnR*2.3,46,Hh+10},0xc3ccd0,FRotator::ZeroRotator,4);}}
    if(!S.Done())return;
    Room(S,V(-138,-306,F+1),V(-34,-194,F+124),0xf3f6f6,0xcfd6d6,[&]{Counter(M,V(-84,-284,F+1),V(-62,-216,F+54),Mark,White);PotPlant(M,V(-112,-290,F+1),1.1,White,Palm,S.Seed);});
    // The kiln shell stands still here, its rings and stripes turn in the motion layer.
    {const FSkin Steel0(M,ESurf::Metal);const V D=(K.B-K.A).GetSafeNormal();Worm(M,{{K.A,KilnR-2,0xc98a6a},{K.A+D*4,KilnR,0xd39674},{FMath::Lerp(K.A,K.B,.4),KilnR,0xd8a184},{FMath::Lerp(K.A,K.B,.4),KilnR,SteelWhite},{K.B-D*4,KilnR,SteelWhite},{K.B,KilnR-2,SteelWhite},{K.B,.3,Steel}},20);const FSkin Shell(M,ESurf::Plastic);Panelled(M,V(262,346,F),V(398,440,246),8,Mark,66,Shade(Mark,.8));Panelled(M,V(K.A.X-54,K.A.Y-62,F),V(K.A.X+54,K.A.Y-4,268),6,0xdfe5e6,60,Mark);{const FSkin Shine(M,ESurf::Glow);Soft(M,V(330,344,150),{44,5,34},0xff9a3c,FRotator::ZeroRotator,3);}S.Lamp(V(300,300,150),0xff9a4a,1.1);}
    // Bridge, belt up from the stone yard, filter house with its stack.
    {const double Z=Bh+10,E0=96,E1=96+(Bins-1)*(N==3?124.:136.);Soft(M,V(110,(E0+E1)*.5,Z+22),{54,E1-E0+90,44},Wall,FRotator::ZeroRotator,3);Soft(M,V(110,(E0+E1)*.5,Z+47),{62,E1-E0+98,7},Mark,FRotator::ZeroRotator,2);for(int I=0;I<Bins*2;++I)Flush(M,SideOf(V(83,E0-45,Z),V(137,E1+45,Z+44),Front),(E1-E0+90)*(I+.5)/(Bins*2),12,40,18,Ink,1);Conveyor(M,V(-150,470,40),V(96,E1+20,Z+14),46,Mark,4);}
    Heap(M,V(-190,424,6),V(86,58,58),0xcfc6b4,S.Seed);{const FSkin Slab0(M,ESurf::Concrete);Soft(M,V(-190,486,34),{180,9,70},0xb9c2c5,FRotator::ZeroRotator,2);}
    {const V O(180,-150,F);const FSkin Shell(M,ESurf::Plastic);for(double X:{-1.,1.})for(double E:{-1.,1.})Rod(M,O+V(X*52,E*66,0),O+V(X*52,E*66,70),4,Steel,5);Panelled(M,O+V(-60,-76,70),O+V(60,76,196),4,SteelWhite,52,Mark);for(int I=0;I<3;++I)Lathe(M,O+V(0,-50+I*50,28),{{6,0,Steel},{8,10,SteelWhite},{26,44,SteelWhite}},4);const FFace Fr=SideOf(O+V(-60,-76,70),O+V(60,76,196),Front);(void)Fr;Pipe(M,{O+V(20,-76,150),O+V(20,-110,160),O+V(60,-150,170),V(300,-250,190)},13,Alu,9);Chimney(S,O+V(20,40,196),16,N==1?160:210,Mark,0);S.Vent(O+V(20,40,196+(N==1?160:210)),Steam,1.4);}
    // Trucks, bags, a wheel loader's worth of order.
    MixerTruck(M,S.Floor(-330,230,4),0,Mark);if(N>1)MixerTruck(M,S.Floor(-330,350,4),0,0xffb02e);for(double E:{170.,290.,410.})Marks(S,V(-460,E,0),V(-210,E,0),6,LineYellow);PalletStack(M,S.Floor(-80,-100,4),4,3,1,S.Seed);PalletStack(M,S.Floor(-80,-20,4),-3,2,1,S.Seed+1);Forklift(M,S.Floor(-190,-60,4),182,Hazard);
    RoundTank(M,V(-40,60,4),44,110,SteelWhite,0xf0a24a);Planter(M,S.Floor(-420,-400,4),{120,34,32},90,White,Shrub,S.Seed);Planter(M,S.Floor(-420,-140,4),{120,34,32},90,White,Shrub,S.Seed+1);for(int I=0;I<4;++I)Bollard(M,S.Floor(-470,-60+I*60,4),Hazard);Car(M,S.Floor(-280,-446,5),0,White);Canopy(S,V(-206,-324,F+128),V(-146,-176,F+137),Mark,White,8,LampWarm);PotPlant(M,V(-176,-158,6),1.5,White,Palm,S.Seed);
    S.Lamp(V(-210,-250,110),LampWarm,1.3);S.Lamp(V(20,200,140),0xfff0d0,1);S.Lamp(V(-330,240,130),0xfff0d0,.9);
}

static constexpr double PitX=70,PitY=30;
static double PitStep(int Level){return Level==1?58:Level==2?56:58;}
static V DiggerAt(const FSite& S){return V(40,60,S.Level>1?10:10);}
void PhosphatePit(FSite& S)
{
    // A quarry cut into its own hill: white steps around a floor where the digger works. One more step with every level.
    Batch& M=S.M;const int N=S.Level,Steps0=N+1;constexpr double F=8;S.Trace=0;Pad(S,-493,493,-493,493,0xd9cba8,ESurf::Soil,10);const double Rise=PitStep(N);S.Reach(150);
    {
        // Rings open towards the street. The bank outside carries turf.
        constexpr int Seg=52;constexpr double A0=-2.1,A1=2.1;auto On=[&](double R,int I,double Z,int Salt=0){const double A=FMath::Lerp(A0,A1,double(I)/Seg),Wob=1+(FMath::Lerp(Noise(I/2,Salt,S.Seed),Noise((I+1)/2,Salt,S.Seed),.5)-.5)*.06+(Noise(I,Salt+40,S.Seed)-.5)*.016;const double C0=FMath::Cos(A),S0=FMath::Sin(A),Box=1/FMath::Max(FMath::Pow(FMath::Pow(FMath::Abs(C0),3.4)+FMath::Pow(FMath::Abs(S0),3.4),1/3.4),.5);V Q(PitX+C0*R*Box*Wob,PitY*(1-R/480)+S0*R*Box*Wob*1.06,Z);Q.X=FMath::Min(Q.X,482.);Q.Y=FMath::Clamp(Q.Y,-482.,482.);return Q;};
        const double Inner=N==1?250:N==2?206:170,Wide=(382-Inner)/Steps0;const double Done0=S.Done()?1:FMath::Max(.15,S.Grow);constexpr C Layers[]={0xf0e4c4,0xe8d8b0,0xf3e9cf,0xdcc793};
        for(int K=0;K<Steps0;++K)
        {
            const double R0=Inner+K*Wide,R1=R0+Wide,Z0=K*Rise*Done0+6,Z1=(K+1)*Rise*Done0+6;const FSkin Rock0(M,ESurf::Stone);for(int I=0;I<Seg;++I)
            {
                // Four beds of rock with ledges between them that run round the whole pit, a rounded brow, a dusty berm.
                constexpr double Bed[]={0,.24,.31,.58,.64,.90,1},Out0[]={0,1.6,4.4,5.6,8,9,13};constexpr C Dye0[]={0xe3d2a6,0xf3e9cf,0xd9c594,0xf0e4c4,0xe0cd9b,0xf6eedb};const double A=.5*(Noise(I,K,S.Seed)-.5);
                auto Pt=[&](int Q,int J){return On(R0+Out0[J],Q,FMath::Lerp(Z0,Z1,Bed[J]+(J>0&&J<6?.035*FMath::Sin(Q*.42+J*1.9+K):0)),K);};for(int J=0;J<6;++J){const V P0=Pt(I,J),P1=Pt(I+1,J),P2=Pt(I+1,J+1),P3=Pt(I,J+1);const C T=Shade(Dye0[(J+K)%6],1+A*.05);Face(M,P1,P0,P3,P2,J%2?Shade(T,1.03):Shade(T,.95),J%2?Shade(T,1.03):Shade(T,.95),T,T);}
                const V P2=Pt(I+1,6),P3=Pt(I,6),Q0=On(R1,I,Z1,K+1),Q1=On(R1,I+1,Z1,K+1);Face(M,P2,P3,Q0,Q1,Shade(0xf8f1de,.99+A*.02));
                if(S.Done()&&M.Detail){const V D=(P3-V(PitX,PitY,P3.Z)).GetSafeNormal2D();if(I%2)Seam(M,{Pt(I,3)-D*.4,Pt(I,5)-D*.4,Pt(I,6)-D*.4},-D,2,0xcdb888);if(Noise(I,K+9,S.Seed)>.7){const int Old=M.TileSeed;M.TileSeed=S.Seed+I;const double Sz=3.4+11*FMath::Square(Noise(I,K+3,S.Seed));M.Oval(On(R0,I,Z0,K)-D*(6+10*Noise(I,K+5,S.Seed))+V(0,0,Sz*.3),V(Sz*1.2,Sz,Sz*.8),Vary(0xeadcb6,I,K,S.Seed,.06),6,4,.18);M.TileSeed=Old;}}
            }
        }
        const double Top=Steps0*Rise*Done0+6;const FSkin Turf(M,ESurf::Soil);const C Grass0=S.Done()?C(0x86b657):C(0xb1926a);for(int I=0;I<Seg;++I){const V P0=On(382,I,Top,Steps0),P1=On(382,I+1,Top,Steps0),Q0=On(410,I,Top-4,Steps0),Q1=On(410,I+1,Top-4,Steps0),E0=On(486,I,-10,99),E1=On(486,I+1,-10,99);Face(M,P1,P0,Q0,Q1,Vary(Grass0,I,3,S.Seed,.012));Face(M,Q1,Q0,E0,E1,Vary(Grass0,I,3,S.Seed,.012),Vary(Grass0,I,3,S.Seed,.012),Shade(Grass0,.9),Shade(Grass0,.9));}
        // The two ends of the ring.
        for(int End=0;End<2;++End)for(int K=0;K<Steps0;++K){const FSkin Rock0(M,ESurf::Stone);const int I=End?Seg:0;const V A=On(Inner+K*Wide,I,0,K),B=On(Inner+(K+1)*Wide,I,0,K+1),T=V(0,0,(K+1)*Rise*Done0+6);if(End)Face(M,A,B,B+T,A+T,Layers[(K+1)%4]);else Face(M,B,A,A+T,B+T,Layers[(K+1)%4]);}
        for(int End=0;End<2;++End){const int I=End?Seg:0;const V A=On(382,I,-10,Steps0),B=On(410,I,-10,Steps0),D=On(486,I,-10,99),T(0,0,Top+10);const FSkin Turf0(M,ESurf::Soil);if(End){Face(M,A,B,B+T-V(0,0,4),A+T,Grass0);M.Tri(B,D,B+T-V(0,0,4),Grass0);}else{Face(M,B,A,A+T,B+T-V(0,0,4),Grass0);M.Tri(D,B,B+T-V(0,0,4),Grass0);}}
        if(S.Done())for(int I=0;I<16;++I){const V Q=On(420+Noise(I,2,S.Seed)*30,2+I*48/15,Top*(I%3?.72:.9)-4,Steps0);Plant(M,V(Q.X,Q.Y,FMath::Max(4.,Q.Z-Top*.12)),1.1+Noise(I,4,S.Seed)*.7,I%4==1?Bloom:Shrub,S.Seed+I,0xffffff);}
    }
    S.Bulk+=V(-220,-420,0);S.Bulk+=V(-60,-200,120);
    // Site office by the gate.
    {const V Lo(-330,-400,F),Hi(-176,-180,132);Footing(S,Lo,V(Hi.X,Hi.Y,F),5);FMass Q(Lo,Hi,S.Style==0?EWall::Render:S.Look.Skin,S.Style==0?C(White):S.Look.Wall,S.Look.Frame);Q.Holes[Front].Add({-250,0,76,108,EHole::GlassDoor});Q.Holes[Front].Add({-344,38,72,56});for(int D:{Left,Right})Q.Holes[D].Add({-254,38,84,54});Raise(S,Q);Parapet(S,V(Lo.X,Lo.Y,0),Hi,8,S.Style==0?C(White):S.Look.Wall,Hazard,0xcdd4d5);}
    if(!S.Done())return;
    Heap(M,V(-150,300,6),V(118,96,N==1?86:N==2?104:122),0xfaf5e8,S.Seed);{const auto B0=V(20,130,30),B1=V(-120,278,N==1?142:N==2?160:180);Conveyor(M,B0,B1,46,Hazard,4);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(6,96,F),V(76,164,74),6,3,Hazard,Ink);for(double E:{-1.,1.})Soft(M,V(41,130+E*40,86),{70,6,40},Hazard,FRotator(0,0,E*-24),2);S.Lamp(V(-20,170,110),0xfff0d0,1);}
    // Truck being loaded, cones, a sign, ramps between the steps.
    Truck(M,S.Floor(-330,60,4),0,Hazard,0xc3ccd0,1,0);if(N>1)Truck(M,S.Floor(-350,420,4),0,Coral,0xc3ccd0,1,0);{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I)Lathe(M,S.Floor(-420+I*60,176,4),{{10,0,Coral},{10,3,Coral},{7,12,Coral},{7,12,White},{5,22,White},{5,22,Coral},{2,34,Coral},{0,35,Coral}},9);}
    {const V O(250,-150,0);for(int I=0;I<2;++I){const FSkin Shell(M,ESurf::Plastic);const V Q=V(PitX+(I?140:60),PitY-(I?100:150),6);Heap(M,Q,V(34,30,24),0xefe3c4,S.Seed+I);}(void)O;}
    Conveyor(M,V(-150,362,40),V(-420,420,70),40,Hazard,4);{const FSkin Shell(M,ESurf::Plastic);const V Q=S.Floor(-452,-60,4);for(double E:{-1.,1.})Rod(M,Q+V(0,E*50,0),Q+V(0,E*50,150),3.6,Ink,5);RoundBox(M,Q+V(-5,-66,86),Q+V(5,66,158),7,2,Hazard,Hazard);const FSkin Shine(M,ESurf::Glow);SignIcon(M,SideOf(Q+V(-5,-66,86),Q+V(5,66,158),Front),36,36,1.4,48,22,Ink);SignIcon(M,SideOf(Q+V(-5,-66,86),Q+V(5,66,158),Front),94,36,1.4,48,20,White);S.Lamp(Q+V(-50,0,110),0xffe0a0,.8);}
    Car(M,S.Floor(-420,-300,5),90,White);for(int I=0;I<3;++I){const V Q=V(PitX+Rad(-1.5+I*1.5,1).X*330,PitY+Rad(-1.5+I*1.5,1).Y*330,Steps0*Rise+6);const FSkin Metal0(M,ESurf::Metal);Rod(M,Q,Q+V(0,0,130),3.4,White,5);Soft(M,Q+V(-8,0,130),{34,22,10},Ink,FRotator(-24,0,0),2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(-10,0,124),{28,18,3},0xfff4dc,FRotator(-24,0,0),1);S.Lamp(Q+V(-90,0,60),0xfff2dc,1);}
    S.Lamp(V(-360,-250,100),LampWarm,1.1);PotPlant(M,S.Floor(-350,-160,4),1.3,White,Palm,S.Seed);
}
static void Digger(Batch& M,V At,double Yaw,double T,double Size){Excavator(M,At,Yaw,FMath::Sin(T*.35)*52,.5+.5*FMath::Sin(T*1.05),Size,Hazard);}

// ---------------------------------------------------------------- power, water, data

static V HallFan(int I){return V(-40+I/3*150,-300+I%3*170,0);}
void DieselStation(FSite& S)
{
    // Engine hall, stacks, fuel tanks with a wall around them, a yard full of transformers.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8,X0=-130,X1=236,Y0=-452,Y1=96;const double H=N==1?196:N==2?212:228;S.Reach(H);S.Trace=0;const C Wall=HallPaint(S,0xf2f5f6),Trim=TrimOf(S,0xf0a81e),Mark=Trim==White?C(0xf0a81e):Trim;YardFloor(S,-493,493,-493,493,Yard,ESurf::Concrete);Footing(S,V(X0,Y0,F),V(X1,Y1,F),5);
    FMass Q(V(X0,Y0,F),V(X1,Y1,H),HallSkin(S),Wall,Mark);Q.Band=30;Q.BandPaint=Mark;Q.Holes[Front].Add({-250,0,170,136,EHole::Store,0,-250});Q.Holes[Front].Add({-396,58,76,64});Q.Holes[Front].Add({-90,40,110,H-F-84,EHole::Slide});Q.Holes[Front].Add({36,0,96,138,EHole::Shutter,Mark});for(int D:{Left,Right})for(double X:{X0+70,X0+184,X1-70})Q.Holes[D].Add({X,96,84,48});for(int I=0;I<4;++I)Q.Holes[Back].Add({Y0+80+I*130,I==1?0.:96.,I==1?120.:90.,I==1?136.:48.,I==1?EHole::Shutter:EHole::Window,Mark});Raise(S,Q);Parapet(S,V(X0,Y0,0),V(X1,Y1,H),12,Wall,Mark,0xc8d0d2,4);
    // Stacks at the back. A third and a fourth with the levels.
    const int Stacks=N+1;const double Tall=N==1?430:N==2?500:570;for(int I=0;I<Stacks;++I){const V O(320,-390+I*(N==1?200:N==2?150:130),4);if(S.Done()){Chimney(S,O,N==1?30:28,Tall-I%2*36,Mark,1);const FSkin Steel0(M,ESurf::Metal);Pipe(M,{V(X1-20,O.Y,H-60),V(X1+34,O.Y,H-60),V(O.X-20,O.Y,H-40)},16,Alu,9);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,O+V(0,0,Tall*.55),{{42,0,Steel},{46,4,White},{46,8,White},{30,9,White}},14);}else if(S.Stage>=1){const FSkin Raw(M,ESurf::Concrete);Lathe(M,O,{{30,0,0xb9c0c2},{30,FMath::Max(24.,Tall*S.Grow*.8),0xc9cfd1},{0,FMath::Max(24.,Tall*S.Grow*.8),0x8f9698}},12);}}
    if(!S.Done())return;
    Room(S,V(X0+12,-330,F+1),V(X0+190,-170,F+138),0xeef2f3,0xc3cacb,[&]
    {
        // A diesel engine in ship's green.
        const V O(X0+116,-250,F+1);RoundBox(M,O-V(56,58,0),O+V(56,58,34),6,3,0x2f8f7a,Shade(0x2f8f7a,1.06));RoundBox(M,O+V(-40,-50,34),O+V(40,50,78),6,4,0x3aa58c,0x46b59b);for(int I=0;I<4;++I){Lathe(M,O+V(0,-36+I*24,78),{{9,0,Steel},{9,14,Alu},{6,17,Alu},{0,18,Alu}},9);Pipe(M,{O+V(0,-36+I*24,92),O+V(-20,-36+I*24,100),O+V(-34,-36+I*24,88)},3.6,0xd98f3c,6);}Rod(M,O+V(-34,-52,88),O+V(-34,60,88),7,0xd98f3c,8);Lathe(M,O+V(-58,0,20),{{4,0,Yellow}},6);for(double E:{-1.,1.})Railing(M,V(X0+34,-322,F+1),V(X0+34,-300+E*4,F+1),34,Yellow,1);const FSkin Shine(M,ESurf::Glow);for(int I=0;I<3;++I)Spark(M,O+V(-57,-30+I*12,26),3,I==1?C(0xffb03a):C(0x5fe08a));
    });
    for(int I=0;I<(N>1?6:3);++I){const V Q0=HallFan(I);FanBox(M,V(Q0.X,Q0.Y,H-11),48,40,SteelWhite,Mark);S.Vent(V(Q0.X,Q0.Y,H+34),Steam,.35);}for(int I=0;I<3;++I)SolarPanel(M,V(170,-360+I*110,H-11),84,60,0);
    {const FFace Fr=SideOf(V(X0,Y0,F),V(X1,Y1,H),Front);LightBox(S,Fr,Fr.Map(-250),H-F-24,90,34,Mark,White,9);DoorLamp(S,Fr,Fr.Map(36),156,Mark);Canopy(S,V(X0-56,-350,F+142),V(X0+5,-150,F+151),Mark,White,8,LampWarm);}
    // Fuel: two tanks in a basin.
    {const FSkin Slab0(M,ESurf::Concrete);Loop(M,V(-60,150,-4),V(236,480,40),14,0,9,0xb9c2c5,0xcfd6d8);}RoundTank(M,V(90,238,4),N==1?70:76,N==1?150:176,White,Mark,18);RoundTank(M,V(90,394,4),N==1?66:74,N==1?130:162,White,Mark,18);if(N>2)RoundTank(M,V(-14,316,4),34,120,White,Coral);PipeRack(M,V(-30,200,4),V(-30,60,4),84,{Mark,Alu,Coral});
    // Transformer yard with its portal and lines.
    {
        const int Units=N==1?2:3;for(int I=0;I<Units;++I){const V O(-300,140+I*126,4);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,O-V(40,38,0),O+V(40,38,74),6,3,0x7f98a4,0x93abb6);for(double E:{-1.,1.})for(int J=0;J<5;++J)Soft(M,O+V(-28+J*14,E*46,36),{8,14,56},0x6b8592,FRotator::ZeroRotator,2);for(int J=0;J<3;++J){for(int T=0;T<4;++T)Lathe(M,O+V(-24+J*24,0,74+T*8),{{4,0,0xb5573f},{8,2,0xc7674c},{8,4,0xc7674c},{4,7,0xb5573f}},8);Rod(M,O+V(-24+J*24,0,106),O+V(-24+J*24,0,114),2.4,Alu,5);}{const FSkin Shine(M,ESurf::Glow);SignIcon(M,SideOf(O-V(40,38,0),O+V(40,38,74),Front),38,40,1.2,40,9,Yellow);}}
        const FSkin Metal0(M,ESurf::Metal);const double E0=86,E1=140+(Units-1)*126+64;for(double E:{E0,E1})for(double X:{-1.,1.})Rod(M,V(-212+X*18,E,0),V(-212+X*6,E,262),4,Steel,5);for(double Z:{240.,258.})Rod(M,V(-212,E0-10,Z),V(-212,E1+10,Z),4,Steel,5);for(int I=0;I<8;++I){const double A=FMath::Lerp(E0,E1,I/8.),B=FMath::Lerp(E0,E1,(I+1)/8.);Rod(M,V(-212,A,I%2?258.:240.),V(-212,B,I%2?240.:258.),2.2,Steel,3);}for(int I=0;I<Units;++I)for(int J=0;J<3;++J){const V T(-212,140+I*126+(J-1)*28,240);for(int K=0;K<3;++K)Lathe(M,T-V(0,0,10+K*7),{{3,0,0x7fb8a8},{6,2,0x8fcab8},{3,5,0x7fb8a8}},7);Cord(M,T-V(0,0,26),V(-324+J*24,140+I*126,118),6,1.2,Ink,4);}S.Lamp(V(-300,240,150),0xfff0d0,.9);
        auto Run=[&](P A,P B,int Posts){Railing(M,S.Floor(A.X,A.Y,3),S.Floor(B.X,B.Y,3),60,White,Posts);};Run({-400,70},{-400,E1+20},6);Run({-400,E1+20},{-170,E1+20},4);Run({-400,70},{-170,70},4);
    }
    Truck(M,S.Floor(-330,-60,4),0,Mark,White,0,18);Car(M,S.Floor(-360,-380,5),90,White);PalletStack(M,S.Floor(-180,40,4),0,2,2,S.Seed);Bay(S,36,106,-240,X0-14);for(int I=0;I<3;++I)Planter(M,S.Floor(-470,-420+I*110,4),{90,32,30},90,White,Shrub,S.Seed+I);for(int I=0;I<3;++I)Bollard(M,S.Floor(-200,-170-I*80,4),Hazard);
    S.Lamp(V(X0-70,-250,130),LampWarm,1.5);S.Lamp(V(-60,440,120),0xfff0d0,.8);
}

void DesalPlant(FSite& S)
{
    // Racks of blue tubes behind open doors, a white tank with a drop, a fat pipe that drinks from the sea.
    Batch& M=S.M;const FLook& L=S.Look;const int N=S.Level;constexpr double F=8,X0=-12,X1=196,Y0=-330,Y1=196;constexpr C Tube=0x2f86e0,Aqua=0x35b8e0;const double H=N==1?172:N==2?186:200;S.Reach(H);S.Trace=0xa9e6ff;const C Wall=S.Style==0?C(White):L.Wall;
    Pavement(S,-243,243,-493,493,0xdbe4e8,0xb9dcea,1,58);Footing(S,V(X0,Y0,F),V(X1,Y1,F),5);
    FMass Q(V(X0,Y0,F),V(X1,Y1,H),L.Skin,Wall,L.Frame);Q.Round=16;Q.Band=L.Skin==EWall::Render?26:0;Q.BandPaint=Tube;Q.Holes[Front].Add({-250,0,120,130,EHole::Store,0,-250});Q.Holes[Front].Add({-20,20,330,124,EHole::Open});for(int D:{Left,Right})for(double X:{X0+58,X1-56})Q.Holes[D].Add({X,48,74,64});for(int I=0;I<4;++I)Q.Holes[Back].Add({Y0+66+I*131,I==1?0.:56.,I==1?110.:88.,I==1?130.:52.,I==1?EHole::Shutter:EHole::Window,Tube});Raise(S,Q);
    // Roof like a low wave.
    {
        constexpr int Seg=28;const double R0=Y0-16,R1=Y1+16,Xa=X0-40,Xb=X1+14;auto Zz=[&](double T){return H+20+FMath::Sin(T*PI*3-.6)*14;};if(S.Stage>=2){const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);constexpr int Fine0=Seg*3;for(int Under=0;Under<2;++Under){const int B0=M.Pos.Num();for(int I=0;I<=Fine0;++I){const double T0=double(I)/Fine0,Sl=(Zz(T0+.001)-Zz(T0-.001))/(.002*(R1-R0));for(double X:{Xa,Xb})M.Vertex(V(X,FMath::Lerp(R0,R1,T0),Zz(T0)+(Under?0:11)),V(0,-Sl,1).GetSafeNormal()*(Under?-1:1),Under?C(0xb9cbd3):C(White));}for(int I=0;I<Fine0;++I){const int A0=B0+I*2;if(Under){M.TriangleIndex(A0,A0+3,A0+1);M.TriangleIndex(A0,A0+2,A0+3);}else{M.TriangleIndex(A0,A0+1,A0+3);M.TriangleIndex(A0,A0+3,A0+2);}}}if(S.Done())RoofSheet(M,Xa,Xb,R0,R1,[&](double,double Yy){return Zz((Yy-R0)/(R1-R0))+11;},11,Tube);for(int I=0;I<Seg;++I){const double T0=double(I)/Seg,T1=double(I+1)/Seg,E0=FMath::Lerp(R0,R1,T0),E1=FMath::Lerp(R0,R1,T1);const V A(Xa,E0,Zz(T0)),B(Xb,E0,Zz(T0)),D(Xb,E1,Zz(T1)),E(Xa,E1,Zz(T1)),T(0,0,11);(void)D;Face(M,E,A,A+T,E+T,Tube);Face(M,B,D,D+T,B+T,Tube);}for(int End=0;End<2;++End){const double E=End?R1:R0,Z=Zz(End);const V A(Xa,E,Z),B(Xb,E,Z),T(0,0,11);if(End)Face(M,B,A,A+T,B+T,Tube);else Face(M,A,B,B+T,A+T,Tube);}
            if(S.Done()){const FSkin Clear(M,ESurf::Glass);for(int I=0;I<Seg;++I){const double T0=double(I)/Seg,T1=double(I+1)/Seg,E0=FMath::Lerp(Y0+6.,Y1-6.,T0),E1=FMath::Lerp(Y0+6.,Y1-6.,T1);Face(M,V(X0+4,E1,H-6),V(X0+4,E0,H-6),V(X0+4,E0,Zz(T0)+3),V(X0+4,E1,Zz(T1)+3),Pane);Face(M,V(X1-4,E0,H-6),V(X1-4,E1,H-6),V(X1-4,E1,Zz(T1)+3),V(X1-4,E0,Zz(T0)+3),Pane);}for(int End=0;End<2;++End){const double E=End?Y1-6:Y0+6,Z=Zz(End)+3;if(End)Face(M,V(X1-4,E,H-6),V(X0+4,E,H-6),V(X0+4,E,Z),V(X1-4,E,Z),Pane);else Face(M,V(X0+4,E,H-6),V(X1-4,E,H-6),V(X1-4,E,Z),V(X0+4,E,Z),Pane);}TArray<V,TInlineAllocator<32>> Led;for(int I=0;I<=Seg;++I)Led.Add(V(Xa+2,FMath::Lerp(R0,R1,double(I)/Seg),Zz(double(I)/Seg)-4));Neon(M,Led,2.6,0xe0f6ff);}}
    }
    // Tank tower at the end.
    const V O(70,352,4);const double R=N==1?84:92,Tall=N==1?190:N==2?236:282;if(!S.Done()){if(S.Stage>=1){const FSkin Raw(M,ESurf::Concrete);Lathe(M,O,{{R,0,0xb9c0c2},{R,FMath::Max(30.,Tall*S.Grow),0xc9cfd1},{R-10,FMath::Max(30.,Tall*S.Grow),0xd9dedf},{R-10,8,0x8f9698}},22);}return;}
    RoundTank(M,O,R,Tall,White,Aqua);{const FSpot Drop(M,O+V(-R-4,0,Tall*.44),0,N==1?1.3:1.6);const FSkin Shine(M,ESurf::Glow);Worm(M,Curve({{V(0,0,-30),.5,0x35b8f0},{V(0,0,-26),14,0x35b8f0},{V(0,0,-8),23,0x4ac4f5},{V(0,0,12),14,0x6fd6fa},{V(0,0,38),.5,0xa9eaff}},3),14,V(.5,1,1));Ball(M,V(-10,-8,-10),V(3,4,8),White,7,4);S.Lamp(V(-70,0,0),0x9fe0ff,1.1);}if(N>1)RoundTank(M,V(180,456,4),34,Tall-90,White,Tube);
    // Racks.
    Room(S,V(X0+8,-178,F+14),V(X0+142,138,F+142),0xf1f7f9,0xcfd9dd,[&]
    {
        const int Racks=N==1?2:3;const double Step=300./Racks;for(int K=0;K<Racks;++K){const double C0=-170+Step*(K+.5);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})for(double X:{X0+34.,X0+96.})Soft(M,V(X,C0+E*Step*.42,F+72),{6,6,112},White,FRotator::ZeroRotator,1.4);}
            const FSkin Shell(M,ESurf::Plastic);for(int R1=0;R1<5;++R1)for(int I=0;I<2;++I){const double Z=F+32+R1*21;Rod(M,V(X0+40+I*40,C0-Step*.4,Z),V(X0+40+I*40,C0+Step*.4,Z),8.6,R1%2?Shade(Tube,1.1):Tube,9);if(!I)for(double E:{-1.,1.})Rod(M,V(X0+40,C0+E*Step*.4,Z),V(X0+40,C0+E*(Step*.4+5),Z),9.8,White,9);}}
    });
    Room(S,V(X0+10,-306,F+1),V(X0+112,-194,F+128),0xf6f8f8,0xd3dbde,[&]{Counter(M,V(X0+70,-284,F+1),V(X0+92,-222,F+54),Tube,White);PotPlant(M,V(X0+40,-288,F+1),1.1,White,Palm,S.Seed);});
    {const FSkin Rail0(M,ESurf::Plastic);Soft(M,V(X0-3,-20,F+19),{12,336,7},White,FRotator::ZeroRotator,2);}Railing(M,V(X0-8,-180,F+22),V(X0-8,140,F+22),30,Tube,5);
    // The intake runs out of the lot towards the water at the back and dives at its edge.
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<(N>1?2:1);++I){const double E=268-I*668;Pipe(M,{V(-90,E,30),V(-60,E,30),V(150,E,30),V(212,E,26),V(240,E,-6),V(244,E,-90)},17,I?C(White):C(Tube),12);for(double X:{-20.,90.,190.}){Soft(M,V(X,E,10),{20,48,24},Concrete,FRotator::ZeroRotator,3);Pipe(M,{V(X-3,E,30),V(X+3,E,30)},20,I?C(Tube):C(White),12);}if(!I){Rod(M,V(-90,E,30),V(-106,E,30),17,Tube,12);Rod(M,V(-106,E,30),V(-106,E,2),17,Tube,12);Ball(M,V(-106,E,30),V(17.4),Tube,12,8);}}
     const V W0(20,268,48);Lathe(M,W0,{{14,-3,Shade(0x1f6fb5,.8)},{14,1,0x1f6fb5},{8,2,0x1f6fb5},{8,9,0x1f6fb5},{3,10,Steel},{3,18,Steel},{4.6,18.4,Steel},{4.6,21,Steel},{0,22,Steel}},14);TArray<V,TInlineAllocator<28>> Ring;for(int J=0;J<=24;++J)Ring.Add(W0+V(0,0,17)+Rad(J*PI/12,17));Pipe(M,Ring,2.2,Coral,8);for(int J=0;J<3;++J)Rod(M,W0+V(0,0,17)+Rad(J*PI/3,16),W0+V(0,0,17)-Rad(J*PI/3,16),1.4,Coral,6);}
    // Pumps, salt heap, planting.
    for(int I=0;I<(N>1?3:2);++I){const V Q0=S.Floor(-120,240+I*82,5);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q0+V(0,0,6),{84,50,12},Concrete,FRotator::ZeroRotator,3);Rod(M,Q0+V(-34,0,32),Q0+V(8,0,32),19,Tube,12);Rod(M,Q0+V(8,0,32),Q0+V(30,0,32),23,Coral,12);for(int J=0;J<4;++J)Pipe(M,{Q0+V(-28+J*9,0,32),Q0+V(-26+J*9,0,32)},21,Shade(Tube,.85),12);Pipe(M,{Q0+V(20,0,50),Q0+V(20,0,72),Q0+V(60,0,76)},8,White,8);}
    Heap(M,S.Floor(-190,-440,4),V(38,34,28),0xffffff,S.Seed);for(int I=0;I<2;++I)Sack(M,S.Floor(-130+I*4,-456+I*30,5),I*20,1,Azure);Van(M,S.Floor(-142,-370,5),0,White,Tube,18);for(int I=0;I<3;++I)Planter(M,S.Floor(-212,-140+I*110,5),{84,30,30},90,White,I%2?Reeds:Shrub,S.Seed+I);BenchSeat(M,S.Floor(-120,-150,5),0,White,Tube);ABoard(M,S.Floor(-222,-250,5),0,Tube,6);Canopy(S,V(X0-52,-324,F+136),V(X0+5,-176,F+144),Tube,White,8,0xe6f6ff);
    S.Lamp(V(X0-60,-250,110),0xeaf6ff,1.2);S.Lamp(V(X0-60,-20,110),0x9fd4ff,1.4);S.Vent(V(120,100,H+30),Steam,.5);
}

struct FBasin {V At;double R;};
static FBasin ClarifierAt(int I){return I?FBasin{V(70,288,52),146}:FBasin{V(70,-62,52),146};}
void SewagePlant(FSite& S)
{
    // Two round basins with slow arms, one under a green hood later on, and beds of reeds that do the last part of the work.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8;constexpr C Moss=0x4fa86a,Pool0=0x4aa7a0;S.Trace=0xc9ffd9;Pavement(S,-243,243,-493,493,0xdde4e0,0xc3dccb,1,58);
    for(int I=0;I<2;++I)
    {
        const auto B=ClarifierAt(I);const V O(B.At.X,B.At.Y,0);const double R=B.R,Z=B.At.Z;{const FSkin Wall0(M,ESurf::Concrete);const double Up=S.Done()?Z:FMath::Max(14.,Z*S.Grow);Lathe(M,O,{{R,-34,0xcfd9d6},{R,Up-10,0xe3eae7},{R,Up-10,S.Done()?Moss:C(0xe3eae7)},{R,Up+2,S.Done()?Moss:C(0xe3eae7)},{R+3,Up+3,White},{R+3,Up+10,White},{R-7,Up+10,White},{R-7,Up-8,0x9fcdbd}},34);}S.Bulk+=O-V(R,R,0);S.Bulk+=O+V(R,R,60);if(!S.Done())continue;
        {const FSkin Wall0(M,ESurf::Concrete);for(int J=0;J<16;++J){const double A=J*PI/8;Seam(M,{O+Rad(A,R+.2,2),O+Rad(A,R+.2,Z-11)},Rad(A),1.2,0xb4c0bc);Seam(M,{O+Rad(A+.1,R+2.4,Z+10.3),O+Rad(A+.1,R-6.4,Z+10.3)},V::UpVector,1,0xc4cdca);}}
        if(I==1&&N>1)
        {
            // Hood: a shallow dome of green panels with a duct to the filter.
            const FSkin Shell(M,ESurf::Plastic);constexpr int Seg=20,Rows=4;const double Rise=N==2?70:84;auto At=[&](int A,int J){const double T=J*PI*.5/Rows;return O+Rad(A*2*PI/Seg,FMath::Cos(T)*(R+1),Z+9+FMath::Sin(T)*Rise);};for(int A=0;A<Seg;++A)for(int J=0;J<Rows;++J){const C K=A%5==0?C(White):A%2?C(0x6cc487):C(0x5fb87a);if(J==Rows-1)M.Gradient(At(A,J),At(A+1,J),At(A,J+1),K,K,K);else Face(M,At(A,J),At(A+1,J),At(A+1,J+1),At(A,J+1),K);}Lathe(M,O+V(0,0,Z+6+Rise),{{18,0,White},{18,12,White},{10,18,Steel},{0,20,Steel}},12);continue;
        }
        const FSkin Water(M,ESurf::Glow);Lathe(M,O,{{R-6,Z,Shade(Pool0,.9)},{R*.6,Z+.4,Pool0},{0,Z+.8,0x74c7bb}},34);for(int J=0;J<9;++J){const double T=J*2.4;Soft(M,V(O.X,O.Y,Z+1.4)+Rad(T,R*(.3+.6*Noise(J,I,S.Seed))),{34,2.8,1},0xc4ece2,FRotator(0,FMath::RadiansToDegrees(T)+90,0),.4);}
    }
    // Pump house with a planted roof, the only door.
    const V Lo(-60,-470,F),Hi(180,-236,N==1?136:146);Footing(S,Lo,V(Hi.X,Hi.Y,F),5);{const FLook& L=S.Look;FMass Q(Lo,Hi,L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Round=14;Q.Band=L.Skin==EWall::Render?26:0;Q.BandPaint=Moss;Q.Holes[Front].Add({-300,0,96,112,EHole::Store,0,-300});Q.Holes[Front].Add({-414,44,72,52});for(int D:{Left,Right})for(double X:{0.,116.})Q.Holes[D].Add({X,46,72,50});Q.Holes[Back].Add({-350,0,96,112,EHole::Shutter,Moss});Raise(S,Q);Parapet(S,V(Lo.X,Lo.Y,0),Hi,12,S.Style==0?C(White):L.Wall,Moss,0xcbd6cf,14);if(N>2){const V T0(0,-456,Hi.Z),T1(172,-320,Hi.Z+108);Storey(S,T0,T1,L.Skin2,L.Wall2,EHole::Slide,2,12,76);Parapet(S,V(T0.X,T0.Y,0),T1,9,L.Wall2,Moss,0xcbd6cf);}}
    if(!S.Done())return;
    Room(S,V(-48,-344,F+1),V(56,-256,F+110),0xf2f8f3,0xcfdad2,[&]{for(int I=0;I<2;++I){Rod(M,V(10,-322+I*44,F+30),V(40,-322+I*44,F+30),16,Moss,10);Pipe(M,{V(10,-322+I*44,F+40),V(6,-322+I*44,F+80),V(40,-322+I*44,F+92)},6,White,7);}});
    {const FSkin Leaf(M,ESurf::Leaf,.1);const double Rz=Hi.Z-10;for(int I=0;I<(N>2?10:20);++I){const V Q0(-44+I%5*(N>2?9.:50.),-452+I/5*(N>2?120.:62.)+(I%2)*18,Rz);M.Oval(Q0+V(0,0,5),V(26,30,11),Vary(I%3==1?0x9fd06a:0x6fb552,I,1,S.Seed),7,4,.2);if(I%3==0)Spark(M,Q0+V(-6,4,17),3.4,0xffffff);}}
    // Pipes between the basins and the house, the odour filter, reeds.
    {const FSkin Shell(M,ESurf::Plastic);Pipe(M,{V(60,-236,40),V(60,-214,40),V(60,-206,40)},13,Moss,10);Pipe(M,{V(-90,-62,22),V(-104,-40,22),V(-104,250,22),V(-78,288,22)},13,Moss,10);for(double E:{0.,110.,210.}){Pipe(M,{V(-104,E-3,22),V(-104,E+3,22)},16,White,10);}
     if(N>1){const V Q0(-150,430,5);Lathe(M,Q0,{{34,0,Concrete},{34,6,Concrete},{30,8,White},{30,96,White},{31,96,Moss},{31,112,Moss},{30,112,White},{30,120,White},{12,136,White},{12,170,White},{15,172,Steel},{15,178,Steel},{0,178,Ink}},16);Pipe(M,{V(70,288,N==2?136.:150.),V(0,360,126),V(-90,420,90),V(-124,428,78)},10,Alu,8);S.Vent(Q0+V(0,0,184),Steam,.5);}}
    for(int B=0;B<(N==1?2:3);++B)
    {
        const V O=S.Floor(-196,-160+B*150,4);{const FSkin Edge(M,ESurf::Concrete);Loop(M,O-V(36,62,4),O+V(36,62,18),8,0,7,0xe3eae7,White);}{const FSkin Wet(M,ESurf::Glow);RoundBox(M,O-V(30,56,2),O+V(30,56,11),6,.6,0x5fb0a4,0x74c7bb);}for(int I=0;I<9;++I)Plant(M,O+V(-18+I%3*18+(Noise(I,B,S.Seed)-.5)*8,-40+I/3*40+(Noise(B,I,S.Seed)-.5)*10,8),.95+Noise(I,2,S.Seed)*.3,I%4==1?Bloom:Reeds,S.Seed+I+B*9,I%2?C(0xffd257):C(0xffffff));
    }
    if(N>2){const V Q0(196,112,4);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I)Rod(M,Q0+Rad(I*2*PI/5,34),Q0+Rad(I*2*PI/5,34,70),4,White,5);Ball(M,Q0+V(0,0,84),V(42),White,18,11);Lathe(M,Q0+V(0,0,84),{{42.4,-7,Moss},{42.8,0,Moss},{42.4,7,Moss}},20);}
    Railing(M,V(-140,-70,4),V(-140,-226,4),46,White,3);Van(M,S.Floor(-160,-410,5),0,White,Moss,24);BenchSeat(M,S.Floor(-120,-236,5),0,White,Moss);Planter(M,S.Floor(-216,-300,5),{90,32,30},90,White,Bloom,S.Seed,0xffd257);{const FFace Fr=SideOf(Lo,Hi,Front);LightBox(S,Fr,Fr.Map(-300),124,64,24,Moss,White,24);}Canopy(S,V(-104,-362,F+116),V(-54,-238,F+124),Moss,White,7,0xf0fff4);S.Lamp(V(-110,-300,96),0xf0fff4,1.2);S.Lamp(V(-120,-60,80),0xa9ffe0,.9);
}

static V CoolerAt(int Level,int I){return V((Level>1?-60:20)+I%3*(Level>1?120:128),I<6?-330+(I/3)*140:120+((I-6)/3)*140,0);}
static int Coolers(int Level){return Level==1?6:Level==2?9:12;}
static double DataTop(int Level){return Level==1?232:Level==2?252:300;}
void DataHall(FSite& S)
{
    // No windows. Fins all around, a line of blue light, and on the roof one fan next to the other.
    Batch& M=S.M;const int N=S.Level;constexpr double F=8,X0=-200;const double X1=440,H=DataTop(N),Y0=-456,Y1=N==1?120:456;S.Reach(H);S.Trace=0;constexpr C Blue0=0x3fa8ff;const C Wall=S.Style==0?C(0xf3f6f7):S.Style==1?S.Look.Wall:S.Style==2?C(0x4a5660):S.Style==3?C(0xe6dcc8):C(0x5a4a48),Fin=S.Style==0?C(0x3f4b55):S.Style==1?C(White):S.Style==2?C(0x2f3942):S.Style==3?C(Panel):C(0x2f3942);
    Pavement(S,-493,493,-493,493,0xd9dfe2,0xb7cede,1,70);Footing(S,V(X0,Y0,F),V(X1,Y1,F),6);
    auto Block=[&](double A,double B,double Top){FMass Q(V(X0,A,F),V(X1,B,Top),S.Style==4?EWall::Concrete:EWall::Render,Wall,Fin);Q.Round=18;Q.Holes[Back].Add({(A+B)*.5,0,110,134,EHole::Shutter,Fin});if(A<-300){Q.Holes[Front].Add({-250,0,150,138,EHole::Store,0,-250});}Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,Top),12,Wall,Fin,0xb9c3c8,18);
        if(!S.Done())return;const FSkin Shell(M,ESurf::Plastic);for(int D=0;D<4;++D){double Len=0;const FFace Fr=SideOf(V(X0,A,F),V(X1,B,Top),D,&Len);const int Count=int(Len/44);for(int I=0;I<Count;++I){const double At=(I+.5)*Len/Count;if(D==Front&&A<-300&&FMath::Abs(At-Fr.Map(-250))<96)continue;if(D==Back&&FMath::Abs(At-Len*.5)<70)continue;Pillow(M,Fr,At-5,At+5,20,Top-F-52,-.5,15,2,Fin,.1);}}
        const FSkin Shine(M,ESurf::Glow);Loop(M,V(X0,A,Top-40),V(X1,B,Top-31),18,3,1,Blue0,0x8fd0ff);Loop(M,V(X0,A,F+7),V(X1,B,F+11),18,8,1,Blue0,0x8fd0ff);};
    if(N==1)Block(Y0,Y1,H);else{Block(Y0,-10,H);Block(26,Y1,H-(N==2?24:0));}
    if(!S.Done())return;
    // Lobby: dark, with racks and small lights.
    Room(S,V(X0+14,-318,F+1),V(X0+170,-182,F+138),0x2f3b48,0x46525e,[&]{for(int I=0;I<3;++I){const V Q0(X0+128,-292+I*42,F+1);RoundBox(M,Q0-V(20,17,0),Q0+V(20,17,112),3,2,0x1d2730,0x1d2730);const FFace Fr=SideOf(Q0-V(20,17,0),Q0+V(20,17,112),Front);for(int R=0;R<8;++R)for(int J=0;J<4;++J)PlateOn(M,Fr,5+J*6.6,8+J*6.6,10+R*12.6,13+R*12.6,1,Noise(R+I*8,J,S.Seed)<.5?C(0x5fd8ff):C(0x6ff0a8));}Counter(M,V(X0+58,-286,F+1),V(X0+80,-214,F+56),White,Blue0);for(int I=0;I<2;++I)Soft(M,V(X0+100,-250,F+134),{90,8,4},0xbfe6ff,FRotator::ZeroRotator,1);});
    Canopy(S,V(X0-76,-346,F+144),V(X0+18,-154,F+154),Fin,White,14,0x9fd4ff);for(double E:{-328.,-172.})Column(M,V(X0-62,E,5),F+140,5,Fin,8);
    const double Rz=H-11;for(int I=0;I<Coolers(N);++I){const V Q=CoolerAt(N,I);FanBox(M,V(Q.X,Q.Y,I<6?Rz:Rz-(N==2?24:0)),52,44,SteelWhite,Fin);}{const FSkin Steel0(M,ESurf::Metal);for(double E:{-395.,-260.,186.})if(E<0||N>2)Pipe(M,{V(X1-60,E,Rz),V(X1-60,E,Rz+26),V(X0+60,E,Rz+26),V(X0+60,E,Rz)},9,0x7fb8e0,8);}if(N==2)for(int I=0;I<10;++I)SolarPanel(M,V(-130+I%5*122,I/5?384:270,Rz-24),104,84,0);S.Vent(V(120,-260,Rz+60),Steam,.5);
    // Sign: a cloud with a plug, and masts.
    {const double K=N==1?1.1:1.35;const V O(X0+44,N==1?-20:-120,H);SignPosts(M,O+V(6,-50*K,-8),O+V(6,50*K,-8),34,Fin);const FSpot Spot(M,O+V(0,0,64*K),0,K);const FSkin Shine(M,ESurf::Glow);for(const auto& Q:{TPair<V,double>(V(0,-34,0),30),TPair<V,double>(V(0,2,18),40),TPair<V,double>(V(0,40,0),30)})Ball(M,Q.Key,V(Q.Value*.55,Q.Value,Q.Value*.94),0xeaf6ff,14,9);Soft(M,V(0,2,-14),{32,110,26},0xeaf6ff,FRotator::ZeroRotator,11);{const FSkin Shell(M,ESurf::Glow);for(int I=0;I<3;++I)Soft(M,V(-20,-26+I*28,-4),{6,8,16+I%2*14.},Blue0,FRotator::ZeroRotator,2);}S.Lamp(V(-90,0,10),0x9fd0ff,1.2);}
    if(N>2){const V O(380,390,H-12);const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<3;++I)Rod(M,O+Rad(I*2.094,26),O+V(0,0,220)+Rad(I*2.094,5),3.4,I?C(White):C(Coral),5);for(int J=1;J<6;++J)for(int I=0;I<3;++I){const double R=26-J*4;Rod(M,O+Rad(I*2.094,R,J*38),O+Rad((I+1)*2.094,R,J*38),1.8,White,4);}S.Blink(O+V(0,0,228),6,0xff4a3a,0);for(int I=0;I<2;++I)Dish(M,O+V(-60,-60-I*70,0),180+I*30,1.5);}
    // Generators, a gate, reflecting water in front.
    if(N==1){for(int I=0;I<3;++I){const V Q0=S.Floor(120,196+I*96,5);Panelled(M,Q0-V(110,34,0),Q0+V(110,34,92),4,SteelWhite,62,Fin);const FSkin Shell(M,ESurf::Plastic);for(int Dd:{Left,Right}){const FFace Fr=SideOf(Q0-V(110,34,0),Q0+V(110,34,92),Dd);for(int J=0;J<4;++J){if(J==1){Plaque(M,Fr,72,104,20,72,2,0,1.6,.7,Shade(White,.98));for(double T:{30.,62.})Hinge(M,Fr.At(73,T,1.8),4.4,Steel);Soft(M,Fr.At(99,46,3),{2,2.4,10},Steel,FRotator::ZeroRotator,.5);}else Louvres(M,Fr,8+J*54,52+J*54,24,68,7,Shade(SteelWhite,.94));}}Loop(M,Q0+V(-110,-34,74),Q0+V(110,34,82),6,1,1,Blue0,Blue0);Lathe(M,Q0+V(80,0,92),{{9,0,Steel},{9,34,Alu},{7,36,Ink},{0,34,Ink}},10);}}
    {const V Lo(-470,-60,0),Hi(-300,N==1?430:430,16);const FSkin Edge(M,ESurf::Tile);Loop(M,Lo,Hi,20,0,9,0xe3eaec,White);const FSkin Water(M,ESurf::Glow);RoundBox(M,Lo+V(7,7,0),V(Hi.X-7,Hi.Y-7,11),14,1,0x3a9fd8,0x4fb6e4);for(int I=0;I<7;++I)Soft(M,V(-440+Noise(I,1,S.Seed)*110,-30+I*62,11.6),{42,3,1},0xc4e9f8,FRotator(0,8,0),.4);}for(int I=0;I<4;++I)Plant(M,V(-456+I%2*140,-30+I*140,10),1.2,Reeds,S.Seed+I);S.Lamp(V(-380,180,60),0x6fc4ff,1.4);
    for(int I=0;I<3;++I)PotPlant(M,S.Floor(-280,-60+I*170,5),1.5,White,Palm,S.Seed+I);{RoadGate(M,S.Floor(-440,-140,5),-1,196,false);}Car(M,S.Floor(-420,-420,5),0,0x2f3b45);Charger(M,S.Floor(-300,-446,5),0,Blue0);
    S.Lamp(V(X0-60,-250,130),0xbfe0ff,1.6);S.Lamp(V(X0-50,-20,H-60),0x7fc4ff,1);if(N>1)S.Lamp(V(X0-50,260,H-80),0x7fc4ff,1);
}

void IndustryMoving(FSite& S,double Time)
{
    Batch& M=S.M;const bool Live=Time>0;
    switch(S.Kind)
    {
    case SugarMill:if(Live){const auto Q=CaneBelt(S);const FRotator Turn=(Q.B-Q.A).Rotation();for(int I=0;I<5;++I){const double T=FMath::Frac(Time*24./(Q.B-Q.A).Size()+I/5.);const FSpot Spot(M,FMath::Lerp(Q.A,Q.B,T),Turn);const FSkin Leaf(M,ESurf::Leaf);for(int J=0;J<4;++J)Rod(M,V(-3+J%2*7,-20,5+J/2*8),V(-1+J%2*7,20,5+J/2*8),4.4,J%2?C(0xc98a86):C(0xb7ce58),6);}}break;
    case OilMill:
    {
        // The screw turns, the plate comes down a little, a drop swells and falls.
        const double K=S.Level==1?1.:S.Level==2?1.14:1.28,P0=Live?FMath::Frac(Time*.38):.72,Press=P0<.55?FMath::SmoothStep(0.,1.,P0/.55):1-FMath::SmoothStep(0.,1.,(P0-.55)/.45);const FSpot Frame0(M,PressAt(S),0,K);{const FSkin Shell(M,ESurf::Plastic);const double Z=122-Press*9;Lathe(M,V(0,0,Z),{{44,-12,Steel},{50,-8,Alu},{50,0,Alu},{20,4,Steel},{11,8,Steel},{11,60,Alu}},16);for(int I=0;I<6;++I)Lathe(M,V(0,0,Z+14+I*8),{{11,0,Steel},{13,2,Alu},{11,4,Steel}},10);Lathe(M,V(0,0,Z+66+14),{{13,0,Yellow},{13,14,Yellow},{0,16,Yellow}},10);for(int I=0;I<2;++I){const V D=Rad((Live?Time*1.6:.6)+I*PI*.5,52);Rod(M,V(0,0,Z+88)-D,V(0,0,Z+88)+D,4.4,Yellow,6);for(double E:{-1.,1.})Ball(M,V(0,0,Z+88)+D*E,V(8),Coral,8,5);}}
        const FSkin Shine(M,ESurf::Glow);const double T=Live?FMath::Frac(Time*.38+.4):.35,Fall=T<.5?0:FMath::Square((T-.5)*2),Size=T<.5?T*2:1;Worm(M,{{V(-78,0,6-Fall*46),.4,0xffe08a},{V(-78,0,-2-Fall*46),4*Size,0xffcf4a},{V(-78,0,-10*Size-Fall*46),8*Size,0xffbd2e},{V(-78,0,-17*Size-Fall*46),5*Size,0xffb01e},{V(-78,0,-20*Size-Fall*46),.4,0xffb01e}},9);break;
    }
    case FishCannery:if(Live){const auto Q=TinBelt(S);BeltGoods(M,Q.A,Q.B,8,Time,Tins);}break;
    case Bottler:if(Live){const auto Q=BottleBelt(S);for(int I=0;I<7;++I)Bottle0(M,FMath::Lerp(Q.A,Q.B,FMath::Frac(Time*24./(Q.B-Q.A).Size()+I/7.)),.19,I%2?C(Teal):C(Coral),I%2?C(Coral):C(Azure),0,8);}break;
    case CementWorks:
    {
        const auto Q=Kiln(S);const V D=(Q.B-Q.A).GetSafeNormal();const FSkin Shell(M,ESurf::Plastic);const double Turn=Live?Time*.7:0;for(double T:{.16,.5,.84}){const V O=FMath::Lerp(Q.A,Q.B,T);Pipe(M,{O-D*9,O+D*9},KilnR+7,Steel,18);const V Side=V::CrossProduct(D,V::UpVector).GetSafeNormal(),Up=V::CrossProduct(Side,D);for(int I=0;I<6;++I){const double A=Turn+I*PI/3;const V P0=O+(Side*FMath::Cos(A)+Up*FMath::Sin(A))*(KilnR+6);Rod(M,P0-D*11,P0+D*11,5,Yellow,5);}}
        {const V Side=V::CrossProduct(D,V::UpVector).GetSafeNormal(),Up=V::CrossProduct(Side,D);for(int I=0;I<4;++I){const double A=Turn+I*PI*.5;const V Off=(Side*FMath::Cos(A)+Up*FMath::Sin(A))*(KilnR+1);Rod(M,FMath::Lerp(Q.A,Q.B,.2)+Off,FMath::Lerp(Q.A,Q.B,.46)+Off,3,0xf0b89a,4);Rod(M,FMath::Lerp(Q.A,Q.B,.54)+Off,FMath::Lerp(Q.A,Q.B,.8)+Off,3,White,4);}}
        MixerDrum(M,S.Floor(-330,230,4),0,Live?Time*1.3:0,Coral);if(S.Level>1)MixerDrum(M,S.Floor(-330,350,4),0,Live?-Time*1.1:1,0x2f9f8a);break;
    }
    case Phosphate:Digger(M,DiggerAt(S),30,Live?Time:0,S.Level==1?1.1:1.25);if(Live){const V A(20,130,32),B(-120,278,S.Level==1?144:S.Level==2?162:182);const FSkin Rock0(M,ESurf::Stone);for(int I=0;I<7;++I){const double T=FMath::Frac(Time*.12+I/7.);Ball(M,FMath::Lerp(A,B,T)+V(0,(I%3-1)*7,6),V(9,8,7),I%2?C(0xf7f0dc):C(0xe8d8b0),6,4);}}break;
    case Diesel:for(int I=0;I<(S.Level>1?6:3);++I){const V Q=HallFan(I);Fan(M,V(Q.X,Q.Y,(S.Level==1?196:S.Level==2?212:228)+30),44,Live?Time*(5.+I%3*.4)+I:I,0xf4f8f9);}break;
    case DataCentre:for(int I=0;I<Coolers(S.Level);++I){const V Q=CoolerAt(S.Level,I);Fan(M,V(Q.X,Q.Y,DataTop(S.Level)-11-(I>=6&&S.Level==2?24:0)+45),48,Live?Time*(4.+I%4*.5)+I:I,0xdff1fb);}break;
    case Sewage:for(int I=0;I<(S.Level>1?1:2);++I)
    {
        const auto B=ClarifierAt(I);const FSpot Arm(M,B.At+V(0,0,12),FMath::RadiansToDegrees((Live?Time*(I?-.14:.14):0)+I*1.7));const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V(0,0,-14),{{15,0,White},{15,30,White},{12,34,0x4fa86a},{0,36,0x4fa86a}},12);
        for(double E:{-1.,1.}){Soft(M,V(E*B.R*.5,0,6),{B.R-4,22,5},0xdfe7e4,FRotator::ZeroRotator,1.4);for(double W:{-10.,10.}){Rod(M,V(E*10,W,32),V(E*(B.R-6),W,32),1.7,Yellow,4);for(int J=0;J<4;++J)Rod(M,V(E*(18+J*B.R*.27),W,6),V(E*(18+J*B.R*.27),W,32),1.5,Yellow,3);}Soft(M,V(E*(B.R-4),0,13),{20,28,16},Yellow,FRotator::ZeroRotator,3);for(int J=0;J<5;++J)Rod(M,V(E*B.R*(.18+J*.17),0,-12),V(E*B.R*(.18+J*.17),0,4),2,Steel,4);}
    }break;
    default:break;
    }
}
}
