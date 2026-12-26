#include "IslandBuildings.h"
#include "IslandCoach.h"

// What grows for the warehouse and for export: coconuts, vanilla, cane, pearls. The palms and the cane belong to the plot code (IslandPlots.cpp), the rest is here.
namespace Tide::Clay::Kit
{
constexpr C Husk0=0x9a6236,GreenNut=0x86a84a,Pod=0x5a3524;
static void Nuts(Batch& M,V At,double R,int Count,int Seed)
{
    const FSkin Fuzz(M,ESurf::Fur);for(int I=0;I<Count;++I){const double T=I*2.4,Q=FMath::Sqrt(double(I)/Count)*R;const C K=I%4==1?C(GreenNut):I%5==2?C(0xb27c49):C(Husk0);M.Oval(At+Rad(T,Q,8+FMath::Max(0.,R*.62-Q*.66)),V(10,10,10.6),Vary(K,I,1,Seed,.07),7,5);}
}
static void HalfNut(Batch& M,V At,double Size,FRotator Turn)
{
    const FSpot Spot(M,At,Turn,Size);{const FSkin Fuzz(M,ESurf::Fur);Lathe(M,V::ZeroVector,{{0,-11,Husk0},{7,-9,Husk0},{11,-3,Husk0},{12,0,Husk0}},11);}const FSkin Shell(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{12,0,White},{9,.4,White},{7,-4,White},{0,-6,0xdff2f5}},11);
}
void PalmGrove(FSite& S)
{
    // Palms, heaps of nuts, an open hut where the husks come off. A hammock, because the work waits until the sun is lower.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;Lawn(S,-243,243,-243,243,8);const double A=FMath::Min(Y*70,Y*226),B=FMath::Max(Y*70,Y*226),X0=60,X1=214,H=126;S.Reach(H);constexpr double F=8;
    Patch(S,V(-60,Y*90,0),310,250,0xe9d8ac,S.Seed%50);Footing(S,V(X0,A,F),V(X1,B,F),4);S.Bulk+=V(X0,A,0);S.Bulk+=V(X1,B,H);
    const C Roof=S.Style==0?C(0x4fa66a):S.Style==1?S.Look.Wall:S.Style==2?C(0x596a74):S.Style==3?C(0x7c9a84):C(0x4b565e),Wall=S.Style==4?C(Clinker):S.Style==2?C(0xb9bec0):S.Style==3?C(Panel):C(White);
    {FMass Q(V(X1-60,A,F),V(X1,B,H),S.Style==4?EWall::Brick:S.Style==3?EWall::Board:EWall::Render,Wall,Roof);Q.Round=4;Q.Holes[Front].Add({(A+B)*.5,0,70,104,EHole::GlassDoor});Q.Holes[Back].Add({(A+B)*.5,52,70,40});Raise(S,Q);}if(S.Stage>=1){const double Up=S.Done()?H:FMath::Min(H,FMath::Max(12.,S.Cut));for(double E:{A+5,B-5})Column(M,V(X0+4,E,F),Up-F,5,White,8);}SheetRoof(S,V((X0+X1)*.5-6,(A+B)*.5,H),B-A+34,X1-X0+44,44,Roof,White);
    if(!S.Done())return;
    // Under the roof: bench, scale, sacks. Heaps in front.
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(X0+34,(A+B)*.5+Y*20,F+46),{40,92,6},Panel);for(double E:{-38.,38.})Soft(M,V(X0+34,(A+B)*.5+Y*20+E,F+22),{30,6,44},Shade(Panel,.86));}for(int I=0;I<4;++I)HalfNut(M,V(X0+28+I%2*10,(A+B)*.5+Y*20-30+I*20,F+60),1,FRotator(-24,I*50,0));for(int I=0;I<2;++I)Sack(M,V(X0+70,A+24+I*30,F+1),I*24,.95,Leafy);
    Nuts(M,S.Floor(-20,Y*150,2),40,N==1?22:30,S.Seed);if(N>1)Nuts(M,S.Floor(-34,Y*60,2),32,22,S.Seed+4);
    for(int I=0;I<N;++I){const V Q0=S.Floor(-126+I*52,Y*216,3);PlasticCrate(M,Q0,I*6-4,I%2?C(Yellow):C(0x4fa66a),Husk0,S.Seed+I);}
    {const FSkin Metal0(M,ESurf::Metal);const V Q0=S.Floor(X0-14,A-10,3);for(double E:{-9.,9.})Rod(M,Q0+V(-26,E,0),V(X0+30,A-10+E,H+20),2,Alu,4);for(int I=0;I<7;++I)Rod(M,FMath::Lerp(Q0+V(-26,-9,0),V(X0+30,A-19,H+20),(I+.7)/7.4),FMath::Lerp(Q0+V(-26,9,0),V(X0+30,A-1,H+20),(I+.7)/7.4),1.6,Alu,4);}
    // Hammock on two posts of its own.
    {const V P0=S.Floor(-196,-Y*30,0),P1=S.Floor(-196,Y*92,0);const FSkin Metal0(M,ESurf::Wood);for(const V& Q0:{P0,P1})Rod(M,Q0,Q0+V(0,0,92),4,Panel,7);const FSkin Cloth0(M,ESurf::Cloth,.1);constexpr int K=8;auto On=[&](int I,double E){const double T=.12+.76*I/K;return FMath::Lerp(P0,P1,T)+V(E*(18*FMath::Sin(PI*I/K)+3),0,84-44*FMath::Sin(PI*T)+FMath::Abs(E)*6);};for(int I=0;I<K;++I)Flap(M,On(I,-1),On(I+1,-1),On(I+1,1),On(I,1),I%2?C(White):C(Coral));for(int I:{0,K}){Rod(M,(I?P1:P0)+V(0,0,84),On(I,-1),.9,White,3);Rod(M,(I?P1:P0)+V(0,0,84),On(I,1),.9,White,3);}}
    if(N>1){Parasol(M,S.Floor(-120,-Y*20,3),66,168,0x4fa66a,White);{const FSkin Wood0(M,ESurf::Wood);Soft(M,S.Floor(-120,-Y*20,40),{54,84,5},Panel);}for(int I=0;I<5;++I){const V Q0=S.Floor(-128+I%2*16,-Y*20-30+I*15,43);const FSkin Shell(M,ESurf::Plastic);M.Oval(Q0+V(0,0,8),V(8.6,8.6,9.4),GreenNut,8,5);Rod(M,Q0+V(0,0,15),Q0+V(-3,2,25),1.2,Coral,3);}ABoard(M,S.Floor(-216,-Y*104,3),0,0x4fa66a,1);}
    if(N>2)Truck(M,S.Floor(-130,-Y*184,3),0,0x4fa66a,0xe0b478,1,24);else EBike(M,S.Floor(-150,-Y*190,3),10,Yellow);if(N>2)StringLights(S,V(X0-10,A,H-4),S.Floor(-196,-Y*30,92),18,11);
    S.Lamp(V(X0-20,(A+B)*.5,H-26),LampWarm,1.2);
}

static void VanillaPost(Batch& M,V At,double High,int Seed,bool Blooms)
{
    {const FSkin Post0(M,ESurf::Wood);Pipe(M,{At,At+V(0,0,High)},4.4,0xa98a63,6);}const FSkin Leaf(M,ESurf::Leaf,.08);TArray<V,TInlineAllocator<24>> Vine;constexpr int Turns=12;for(int I=0;I<=Turns;++I)Vine.Add(At+Rad(I*1.1+Seed,7.5,4+High*.94*I/Turns));for(int I=0;I<4;++I)Vine.Add(At+Rad((Turns+I)*1.1+Seed,11+I*3,High*(.94-I*.15)));Pipe(M,Vine,2,0x5f9f3f,4);
    for(int I=0;I<9;++I){const double A=I*2.1+Seed;const V Q=At+Rad(A,12,12+High*.84*I/9);const FSpot One(M,Q,FRotator(-24,FMath::RadiansToDegrees(A),0));M.Oval(V(7,0,0),V(11,5.6,2.6),Vary(I%3?0x5aa445:0x7dbd58,I,1,Seed,.07),6,3);}
    if(Blooms)for(int I=0;I<3;++I){const double A=I*2.1+Seed+.7;const V Q=At+Rad(A,14,High*(.4+.2*I));const FSkin Shell(M,ESurf::Plastic,.08);for(int J=0;J<5;++J)Spark(M,Q+V(FMath::Cos(J*1.257)*4.4*-FMath::Sin(A),FMath::Cos(J*1.257)*4.4*FMath::Cos(A),FMath::Sin(J*1.257)*4.4),3.7,0xfff6d2);Spark(M,Q+Rad(A,2.4),2.6,0xffc53d);}
    else for(int I=0;I<3;++I){const double A=I*2.1+Seed+.7;const V Q=At+Rad(A,13,High*(.46+.18*I));for(int J=0;J<3;++J)Rod(M,Q+V((J-1)*2.4,0,0),Q+V((J-1)*3.4,0,-20-J*3),1.3,0x86b04a,4);}
}
void VanillaShade(FSite& S)
{
    // White posts under strips of shade cloth, a vine on every one. Pods dry on trays in front of the hut.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double F=8;S.Trace=0;const double X0=96,X1=226,A=FMath::Min(Y*10,Y*226),B=FMath::Max(Y*10,Y*226),H=N==1?132:146,Up=N>2?108:0;S.Reach(H+Up);
    Lawn(S,-243,243,-243,243,8);{const FSkin Soil0(M,ESurf::Soil);RoundBox(M,S.Floor(-76,0,-10)-V(160,232,0),S.Floor(-76,0,5)+V(160,232,0),10,1.6,0x7a5a42,0x8a674a,2);}
    Footing(S,V(X0,A,F),V(X1,B,F),5);FMass Q(V(X0,A,F),V(X1,B,H),S.Look.Skin,S.Look.Wall,S.Look.Frame);const double Mid=(A+B)*.5;Q.Holes[Front].Add({Mid,0,150,108,EHole::Store,0,Mid-Y*40});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,48,62,52});Q.Holes[Back].Add({Mid,0,62,104,EHole::Door});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),N>2?5:10,S.Look.Wall,S.Look.Rim,0xcfd2cf);
    if(N>2){Storey(S,V(X0+22,A+6,H),V(X1,B-6,H+Up),S.Look.Skin2,S.Look.Wall2,EHole::Slide,2,8,82);Parapet(S,V(X0+22,A+6,0),V(X1,B-6,H+Up),9,S.Look.Wall2,S.Look.Rim,0xcfd2cf);}
    // Frame of the shade house.
    const double High=N==1?150:164;constexpr double Xa=-228,Xb=74;const int Bays=4;{const double Post0=S.Done()?High:FMath::Max(16.,FMath::Min(High,S.Cut));const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<=2;++I)for(int J=0;J<=Bays;++J)if(!(I==2&&(J==0||J==Bays)&&false))Rod(M,V(FMath::Lerp(Xa,Xb,I*.5),FMath::Lerp(-224.,224.,double(J)/Bays),2),V(FMath::Lerp(Xa,Xb,I*.5),FMath::Lerp(-224.,224.,double(J)/Bays),Post0),3.6,White,9);
        if(S.Stage>=2){for(int I=0;I<=2;++I)Rod(M,V(FMath::Lerp(Xa,Xb,I*.5),-224,High),V(FMath::Lerp(Xa,Xb,I*.5),224,High),3,White,5);for(int J=0;J<=Bays;++J)Rod(M,V(Xa,FMath::Lerp(-224.,224.,double(J)/Bays),High),V(Xb,FMath::Lerp(-224.,224.,double(J)/Bays),High),3,White,8);
            // Clamps where pipes meet, footings, braces in the end bays, wires that carry the cloth.
            if(S.Done())for(int I=0;I<=2;++I)for(int J=0;J<=Bays;++J){const V Q0(FMath::Lerp(Xa,Xb,I*.5),FMath::Lerp(-224.,224.,double(J)/Bays),0);Lathe(M,Q0+V(0,0,High-9),{{4.4,0,Alu},{5,.6,Alu},{5,11,Alu},{4,13,Alu},{0,14,Alu}},9);for(double E:{-1.,1.})if(FMath::Abs(Q0.Y+E*9)<226)Rod(M,Q0+V(0,E*4,High),Q0+V(0,E*10,High),4.2,Alu,8);Lathe(M,S.Floor(Q0.X,Q0.Y,2),{{10,-6,Concrete},{10,3,Concrete},{8,4.6,Concrete},{4.6,4.8,Steel},{4.6,9,Steel}},10);if((J==0||J==Bays)&&I<2){Rod(M,Q0+V(3,0,High-36),Q0+V(38,0,High-2),1.6,White,6);Rod(M,V(FMath::Lerp(Xa,Xb,(I+1)*.5)-3,Q0.Y,High-36),V(FMath::Lerp(Xa,Xb,(I+1)*.5)-38,Q0.Y,High-2),1.6,White,6);}}
            for(int I=1;I<6;++I){const double X=FMath::Lerp(Xa+90,Xb,I/6.);Rod(M,V(X,-224,High+1.4),V(X,224,High+1.4),.5,Steel,4);}}}
    if(!S.Done())return;
    // Cloth in strips with sky between them, thicker towards the hut.
    {const FSkin Cloth0(M,ESurf::Cloth);const int Strips=N==1?7:9;for(int I=0;I<Strips;++I){const double E0=-220+440.*(I+.08)/Strips,E1=-220+440.*(I+.5)/Strips;const C K=I%3==1?C(0x5fae7c):C(0x7cc496);constexpr int Cut0=6;for(int J=0;J<Cut0;++J){const double P0=FMath::Lerp(Xa+90,Xb,double(J)/Cut0),P1=FMath::Lerp(Xa+90,Xb,double(J+1)/Cut0),D0=6*FMath::Sin(PI*J/Cut0),D1=6*FMath::Sin(PI*(J+1)/Cut0);Flap(M,V(P0,E0,High+3-D0),V(P1,E0,High+3-D1),V(P1,E1,High+3-D1),V(P0,E1,High+3-D0),K,.02,.02);}}}
    for(int R=0;R<3;++R)for(int I=0;I<6;++I){if(R==2&&I*(Y>0?1:-1)>(Y>0?3:-2)*1.)if((I-2.5)*Y>0)continue;VanillaPost(M,S.Floor(-190+R*88,-190+I*76,4),108+Noise(I,R,S.Seed)*14,S.Seed+I*7+R,(I+R)%2==0);}
    for(int R=0;R<2;++R){const FSkin Mulch(M,ESurf::Soil);RoundBox(M,S.Floor(-146+R*88,0,2)-V(13,222,0),S.Floor(-146+R*88,0,7)+V(13,222,0),6,1,0xc9a878,0xd6b88a,2);}
    Room(S,V(X0+10,A+10,F+1),V(X1-18,B-10,F+112),0xfff4dc,0xd9b98a,[&]{const FFace W0=InnerWall(V(X0+10,A+10,F+1),V(X1-18,B-10,F+112),Back);for(int R=0;R<3;++R){PlateOn(M,W0,10,186,28+R*28,31+R*28,18,Panel);for(int I=0;I<8;++I)if(Noise(R,I,S.Seed)>.15){const FSkin Shell(M,ESurf::Glow);Lathe(M,W0.At(20+I*22,31+R*28,10),{{5,0,0xe9f4f2},{6,2,0xe9f4f2},{6,14,0xe9f4f2},{5,14,Pod},{5,18,Pod},{0,18,Pod}},7);}}Counter(M,V(X0+34,Mid-34,F+1),V(X0+54,Mid+34,F+52),Panel,White);});
    // Drying trays.
    for(int I=0;I<(N>1?3:2);++I){const V Q0=S.Floor(76,-Y*(46+I*64),4);{const FSkin Wood0(M,ESurf::Wood);for(double X:{-24.,24.})for(double E:{-24.,24.})Soft(M,Q0+V(X,E,16),{5,5,32},Panel);Soft(M,Q0+V(0,0,34),{60,58,5},0xe0b478);}const FSkin Shell(M,ESurf::Plastic);for(int J=0;J<9;++J)Rod(M,Q0+V(-22,-22+J*5.5,38),Q0+V(22,-21+J*5.4,38),1.9,J%4==2?C(0x7a4a30):C(Pod),5);}
    {const V Seat(X0+58,Mid,H+Up-8);const double K=N==1?1.:N==2?1.15:1.25;Plinth(S,Seat,56*K,116*K,White);const FSpot Spot(M,Seat+V(0,0,64*K),0,K);const FSkin Shine(M,ESurf::Glow);for(int I=0;I<5;++I){const double T=I*2*PI/5;const V D(0,FMath::Sin(T),FMath::Cos(T));Worm(M,Curve({{V(4,0,0)+D*8,6,0xfff0b8},{V(-4,0,0)+D*30,17,0xfffbe6},{V(-12,0,0)+D*52,.4,0xfffdf2}},2),7,V(.5,1,1));}{const FSpot Cup0(M,V(-8,0,0),FRotator(-90,0,0));(void)Cup0;}Worm(M,{{V(0,0,0),12,0xffd257},{V(-18,0,0),15,0xffd257},{V(-28,0,0),20,0xffe08a}},12);Ball(M,V(-24,0,0),V(4,13,13),0xe89a2c,10,6);for(double E:{-1.,1.})Worm(M,Curve({{V(6,E*10,-20),4,Pod},{V(2,E*34,-34),5,Pod},{V(0,E*62,-34),4,Pod},{V(-2,E*80,-24),.5,Pod}},2),7);S.Lamp(V(-90,0,20),0xfff0c4,1);}
    for(int I=0;I<3;++I)Carton(M,S.Floor(X0-22,Y*(196-I*4),5+I*20),{34,34,19},I*12);if(N>1)EBike(M,S.Floor(150,-Y*120,3),20,Yellow);if(N>2){WaterTank(M,S.Floor(190,-Y*200,3),1.1);Scooter(M,S.Floor(150,-Y*60,3),160,Teal,Yellow);}else Bucket(M,S.Floor(60,Y*30,5),Teal);S.Lamp(V(X0-40,Mid,96),LampWarm,1.2);S.Lamp(V(-100,-Y*60,120),0xd9ffd0,.7);
}

static void Harvester(Batch& M,V At,double Yaw,C K,double Turn)
{
    // Tall cab with sky in its panes, crop dividers like two screws, a reel with teeth, a boom that throws the cane behind.
    const FSpot Spot(M,At,Yaw);for(double E:{-1.,1.}){Wheel(M,V(34,E*34,27),27,17,Yellow);Wheel(M,V(-40,E*32,18),18,13,Yellow);}const FSkin Shell(M,ESurf::Plastic);
    Stack(M,{{-50,58,-24,24,6,22,Shadow0},{-52,60,-27,27,8,27,Shade(K,.85)},{-52,60,-27,27,8,70,K},{-48,57,-24,24,7,77,Shade(K,1.05)}},true);Stack(M,{{-4,54,-22,22,6,77,Shade(White,.85)},{-6,56,-24,24,7,79,White},{-6,56,-24,24,7,96,White},{-2,52,-20,20,6,101,White}});for(int D:{Left,Right}){const FFace F=SideOf(V(-52,-27,27),V(60,27,77),D);Louvres(M,F,62,102,12,38,7,Shade(K,.9));Seam(M,{F.At(54,1,.2),F.At(54,46,.2)},F.N,1.2,Shade(K,.7));Plaque(M,F,8,48,16,42,3,0,1,.5,Shade(K,1.03));for(double T:{12.,34.})Hinge(M,F.At(8.6,16+T*.6,1.2),4,Steel);}Lathe(M,V(40,-14,100),{{3,0,Steel},{3,14,Steel},{2.4,14.6,Ink},{2.4,24,Ink},{0,22,Shadow0}},9);
    Stack(M,{{-54,-10,-22,22,6,72,Shade(K,.9)},{-56,-9,-23,23,7,76,K},{-56,-9,-23,23,7,82,K},{-54,-10,-21,21,6,84,Shade(K,.8)}},true);for(double X:{-52.,-13.})for(double E:{-1.,1.})Soft(M,V(X,E*19.6,101),{3.6,3.6,40},K,FRotator::ZeroRotator,1.2);Soft(M,V(-26,0,90),{16,18,22},Shade(Ink,1.3),FRotator(-6,0,0),3);{const FSkin Clear(M,ESurf::Glass);for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(V(-55,-22,84),V(-10,22,121),D,&L);const V Up0=(F.N*.5+V(0,0,.86)).GetSafeNormal();Plaque(M,F.At(2,1),F.At(L-2,1),F.At(L-2,36),F.At(2,36),4,-1,0,.6,.2,Smoked,&Up0,F.N);}}Stack(M,{{-60,-5,-26,26,7,119,Shade(K,.8)},{-62,-3,-28,28,8,121,K},{-62,-3,-28,28,8,125,K},{-54,-11,-21,21,7,129,Shade(K,1.06)}},true);for(double E:{-1.,1.}){Soft(M,V(-61,E*17,116),{5,9,6},Ink,FRotator::ZeroRotator,1.4);const FSkin Shine(M,ESurf::Glow);Soft(M,V(-64,E*17,116),{1.4,7,4.4},0xfff2c8,FRotator::ZeroRotator,.6);HeadLamp(M,V(-52.4,E*17,60),V(-1,0,0),12,7);}Grille(M,V(-52.3,0,46),V(-1,0,0),26,10,3);SpinLight(M,V(-32,0,129),Amber,5);
    for(double E:{-1.,1.}){Rod(M,V(-46,E*24,40),V(-84,E*36,26),4,Ink,8);const V A(-74,E*41,18),B(-104,E*41,62);Rod(M,A,B,3.4,Yellow,9,2);const V Dn=(B-A).GetSafeNormal();TArray<V,TInlineAllocator<40>> Way;for(int I=0;I<=30;++I){const double T=I/30.;const V U=V::CrossProduct(Dn,V::RightVector).GetSafeNormal(),W=V::CrossProduct(Dn,U);const double An=I*.9+Turn;Way.Add(FMath::Lerp(A,B,T)+(U*FMath::Cos(An)+W*FMath::Sin(An))*(7-2.6*T));}Pipe(M,Way,1,Coral,5);Soft(M,V(-92,E*41,12),{44,7,14},Yellow,FRotator(-10,0,0),2.4);}
    {const FSpot Reel(M,V(-88,0,24),FRotator(0,0,90));Lathe(M,V(0,0,-34),{{0,0,Ink},{5,0,Ink},{5,68,Ink},{0,68,Ink}},10);for(double Z:{-33.,33.})Lathe(M,V(0,0,Z-1),{{0,0,Steel},{17,0,Steel},{17,2,Steel},{0,2,Steel}},16);for(int I=0;I<5;++I){const V D=Rad(Turn+I*2*PI/5,18);Rod(M,D-V(0,0,34),D+V(0,0,34),1.8,I%2?C(Coral):C(Yellow),7);for(int J=0;J<7;++J)Rod(M,D+V(0,0,-30+J*10),D*1.34+V(0,0,-30+J*10),.7,Steel,4);}}
    Worm(M,Curve({{V(50,10,92),6.4,K},{V(66,16,142),6.4,K},{V(96,22,148),6.4,K},{V(110,24,126),6.4,K}},4),10);Lathe(M,V(50,10,96),{{12,0,Steel},{12,4,Steel},{8,6,Steel}},14);Soft(M,V(111,24,120),{16,16,16},Shade(K,.9),FRotator(-20,0,0),3);Pipe(M,{V(52,2,100),V(60,6,130),V(78,12,143)},1.6,Chrome,6);LadderUp(M,V(-18,-31,14),V(-18,-31,76),V(0,-1,0),Steel,false);
}
void CaneRows(FSite& S)
{
    // Rows taller than people, a lane cut through them, the harvester in it.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;Lawn(S,-243,243,-243,243,8);{const FSkin Soil0(M,ESurf::Soil);RoundBox(M,S.Floor(0,0,-10)-V(238,238,0),S.Floor(0,0,5)+V(238,238,0),12,1.6,0x85603f,0x977049,2);}S.Bulk+=V(60,Y*110,0);S.Bulk+=V(200,Y*200,90);if(!S.Done())return;
    // Lane in stubble.
    {const FSkin Straw(M,ESurf::Soil);RoundBox(M,S.Floor(0,Y*78,2)-V(236,50,0),S.Floor(0,Y*78,7)+V(236,50,0),8,1,0xd8bf80,0xe3cd92,2);}{const FSkin Leaf(M,ESurf::Leaf);for(int I=0;I<26;++I){const V Q0=S.Floor(-60+I/2*22.+(I%2)*6,Y*78+(I%2?30:-30),6);Rod(M,Q0,Q0+V(0,0,9+I%3*3.),3,0xc9b25a,5);}}
    Harvester(M,S.Floor(N>1?6:-30,Y*78,7),0,S.Style==1?C(Azure):C(Coral),.6);
    auto Bundle=[&](V Q0,double Yaw){const FSpot Spot(M,Q0,Yaw);const FSkin Leaf(M,ESurf::Leaf);for(int I=0;I<9;++I){const double E=(I<4?-19.5+I*13:I<7?-13+(I-4)*13.:-6.5+(I-7)*13),Z=6+(I<4?0:I<7?11:22);Rod(M,V(-44,E,Z),V(44,E,Z),5.6,I%3==1?C(0xc98a86):C(0xb7ce58),7);}const FSkin Strap(M,ESurf::Plastic);for(double X:{-20.,20.})Soft(M,V(X,0,17),{3,54,36},Coral,FRotator::ZeroRotator,1);};
    Bundle(S.Floor(-176,Y*78,6),90);Bundle(S.Floor(150,Y*64,6),4);if(N>1)Bundle(S.Floor(160,Y*104,6),-4);
    if(N>2){const V Q0=S.Floor(-150,Y*78,7);(void)Q0;}
    // Tap, crate, hut on the bigger field.
    {const V Q0=S.Floor(-222,Y*20,4);const FSkin Shell(M,ESurf::Plastic);Rod(M,Q0,Q0+V(0,0,52),3,0x3f8fe0,6);Soft(M,Q0+V(-4,0,50),{14,6,6},Alu);ABoard(M,S.Floor(-224,Y*138,4),0,0x7fae3f,24);}
    if(N>1){const V Lo=S.Floor(156,Y*196,4)-V(48,34,0),Hi=Lo+V(96,68,86);FMass Q(Lo,Hi,EWall::Sheet,S.Style==1?S.Look.Wall:C(0xeef3f4),0x7fae3f);Q.Holes[Front].Add({(Lo.Y+Hi.Y)*.5,0,44,74,EHole::Door,0x7fae3f});Raise(S,Q);SheetRoof(S,V((Lo.X+Hi.X)*.5,(Lo.Y+Hi.Y)*.5,Hi.Z),86,116,22,0x7fae3f,White);S.Lamp(V(Lo.X-30,(Lo.Y+Hi.Y)*.5,70),LampWarm,.9);}
    S.Lamp(V(-120,Y*78,110),LampWarm,.6);
}

static FVector2D BuoyAt(const FSite& S,int Row,int I){return P(FMath::Lerp(-196.,216.,Row/double(S.Level+1)),S.Side*(-206+I*34.));}
static int BuoyCount(){return 7;}
void PearlRafts(FSite& S)
{
    // Lines of floats with baskets under them, a raft with a hut, shells on the table, a boat to go around.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double SeaZ=-64;S.Trace=0;const C Wood0=S.Style==4?C(0xb98258):S.Style==2?C(0xb9a58c):C(0xd3a673),Mark=S.Style==1?S.Look.Wall:C(0x8f7fd6);
    const double E0=FMath::Min(Y*36,Y*226),E1=FMath::Max(Y*36,Y*226);Deck(S,V(-248,-98,-10),V(-136,98,0),Wood0,true);Deck(S,V(-138,E0,-10),V(206,E1,0),Wood0,true);Deck(S,V(-138,FMath::Min(-Y*98,Y*40),-10),V(-70,FMath::Max(-Y*98,Y*40),0),Wood0,true);
    if(S.Stage>=1)Stilts(S,{P(-226,-78),P(-226,78),P(-90,-Y*80),P(-120,Y*210),P(20,Y*210),P(190,Y*210),P(190,Y*52),P(40,Y*52)},7.4,0x8a6a4a);
    const double A=FMath::Min(Y*62,Y*210),B=FMath::Max(Y*62,Y*210),H=N==1?118:128,X0=34,X1=180;S.Reach(H+(N>2?96:0));{FMass Q(V(X0,A,0),V(X1,B,H),EWall::Board,S.Style==1?Mix(S.Look.Wall,White,.5):C(0xf6f7f4),Mark);Q.Holes[Front].Add({(A+B)*.5-Y*28,4,60,98,EHole::GlassDoor});Q.Holes[Front].Add({(A+B)*.5+Y*38,42,52,48});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,42,84,50,EHole::Slide});Q.Holes[Back].Add({(A+B)*.5,42,84,50});Raise(S,Q);}
    if(N>2){FMass T(V(X0+24,A+10,H+6),V(X1-24,B-10,H+96),EWall::Board,Shade(Panel,1.05),White);T.Holes[Front].Add({(A+B)*.5,20,90,54,EHole::Slide});for(int D:{Left,Right})T.Holes[D].Add({(X0+X1)*.5,24,56,46});if(S.Stage>=2){const FSkin Slab0(M,S.Done()?ESurf::Paint:ESurf::Concrete);RoundBox(M,V(X0-14,A-10,H),V(X1+14,B+10,H+8),5,2,White,Pale,2);}Raise(S,T);SheetRoof(S,V((X0+X1)*.5,(A+B)*.5,H+96),B-A+16,X1-X0-10,28,Mark,White);}
    else SheetRoof(S,V((X0+X1)*.5,(A+B)*.5,H),B-A+30,X1-X0+42,38,Mark,White);
    if(!S.Done())return;
    // Ropes between the end posts of every line. The floats bob in the motion layer.
    for(int R=0;R<N+2;++R){const double X=BuoyAt(S,R,0).X;if(FMath::Abs(X)<0)continue;for(double E:{-Y*228,Y*18}){if(X<-120&&E*Y>-100)continue;Rod(M,V(X,E,S.Lift(X,E)-10),V(X,E,SeaZ+44),4,0x8a6a4a,6);const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(X,E,SeaZ+44),{{5,0,Mark},{5,8,Mark},{0,12,Mark}},7);}}
    // Baskets on the deck, the sorting table, shells.
    {
        const V T0(-60,Y*150,0);{const FSkin Wood1(M,ESurf::Wood);Soft(M,T0+V(0,0,44),{52,104,6},Panel);for(double X:{-20.,20.})for(double E:{-44.,44.})Soft(M,T0+V(X,E,21),{5,5,42},Shade(Panel,.85));}const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I){const FSpot One(M,T0+V(-10+I%2*18,-38+I*19,50),FRotator(0,I*40,0));Lathe(M,V::ZeroVector,{{4,0,0x8f7fb8},{11,3,0xa99ad0},{13,6,0xc9bfe6},{9,4,0xf6eefb},{0,2,0xf6eefb}},9,V(1,1.2,1));if(I%2==0)Ball(M,V(0,0,7),V(4),White,8,5);const FSpot Lid(M,V(11,0,6),FRotator(64,0,0));Lathe(M,V::ZeroVector,{{0,0,0xf6eefb},{9,2,0xf6eefb},{12,4,0xc9bfe6},{10,-1,0x9a8bc4},{0,-3,0x8f7fb8}},9,V(1,1.2,1));}
        Parasol(M,T0+V(10,0,0),70,172,Mark,White);
        auto Basket=[&](V Q0){Loop(M,Q0-V(18,18,0),Q0+V(18,18,4),10,0,2,Ink,Ink);Loop(M,Q0-V(18,18,-26),Q0+V(18,18,30),10,0,2,Ink,Ink);for(int I=0;I<8;++I)Rod(M,Q0+Rad(I*PI/4,17,2),Q0+Rad(I*PI/4,17,28),1,Ink,3);for(int I=0;I<4;++I)Lathe(M,Q0+Rad(I*1.6,8,5),{{8,0,0x9a8bc4},{9,4,0xc9bfe6},{0,8,0xc9bfe6}},7,V(1,.8,1));};for(int I=0;I<(N>1?5:3);++I)Basket(V(-108+I%3*42,Y*(70+I/3*40.),0));
    }
    // One great pearl in its shell on the roof.
    {const double K=N==1?1.:N==2?1.15:1.3;const V Seat((X0+X1)*.5-14,(A+B)*.5,(N>2?H+118:H+30));{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Seat-V(40,52,18),Seat+V(40,52,6),9,3,White,White);}const FSpot Spot(M,Seat+V(0,0,6),0,K);const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,2),{{16,0,0x7f6fc0},{42,12,0x9a8bd8},{54,26,0xb9aced},{46,25,0xf3e8fb},{20,14,0xf3e8fb},{0,12,0xf3e8fb}},18,V(.9,1.1,1));{const FSpot Lid(M,V(30,0,20),FRotator(66,0,0));constexpr int Rib0=11;for(int I=0;I<Rib0;++I){auto At=[&](int J,double R){const double A=-1.35+2.7*J/Rib0;return V(FMath::Cos(A)*92*R,FMath::Sin(A)*62*R,-20*FMath::Sin(PI*FMath::Min(1.,R*.86))-(J%2?3.:0.));};const V O=V::ZeroVector,D(0,0,-3);const C T=I%2?C(0xb9aced):C(0x9a8bd8);M.Tri(O,At(I,.55),At(I+1,.55),0xf3e8fb);Face(M,At(I,.55),At(I,1),At(I+1,1),At(I+1,.55),0xf9f1fd);M.Tri(O+D,At(I+1,.55)+D,At(I,.55)+D,T);Face(M,At(I+1,.55)+D,At(I+1,1)+D,At(I,1)+D,At(I,.55)+D,T);}}Ball(M,V(-8,0,40),V(25),0xfffdf8,16,10);Ball(M,V(-24,-10,52),V(5,6,6),White,7,4);S.Lamp(V(-80,0,50),0xf3e8ff,1.1);}
    SpeedBoat(M,V(N==1?112:N==2?148:164,-Y*20+Y*4,SeaZ-6),90*Y,.72,White,Mark);{const FSkin Metal0(M,ESurf::Metal);for(double E:{-13.,13.})Pipe(M,{V(214+E*0,Y*128+E,-2),V(214,Y*128+E,34),V(222,Y*128+E,34),V(226,Y*128+E,-86)},2.4,Alu,5);for(int I=0;I<5;++I)Rod(M,V(226,Y*128-13,-16-I*15),V(226,Y*128+13,-16-I*15),2.2,Alu,4);}
    for(double E:{-1.,1.})Railing(M,V(-244,E*92,0),V(-142,E*92,0),44,White,2,0xb7dfec);RubberRing(M,V(X0-3,(A+B)*.5+Y*2,74),13,4.6,Coral,White,FRotator(90,0,0));LiveTank(M,V(8,Y*196,0),0,{30,54,34},1,S.Seed);Bucket(M,V(-20,Y*76,0),Teal);if(N>1){const V O(196,Y*52,0);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,O,{{13,0,Ink},{13,5,Ink},{7,8,Mark},{6,84,Mark},{0,86,Mark}},9);Rod(M,O+V(0,0,80),O+V(-10,-Y*74,122),4.6,Mark,6);Rod(M,O+V(-10,-Y*74,122),O+V(-10,-Y*74,40),1.1,Ink,3);}
    if(N>1)StringLights(S,V(X0-10,Y*62,H-6),V(-126,Y*216,96),18,10);Rod(M,V(-126,Y*216,0),V(-126,Y*216,98),2.6,White,5);S.Lamp(V(X0-40,(A+B)*.5,90),LampWarm,1.2);S.Lamp(V(-60,-Y*120,20),0x9fe6ff,.6);
}

void FieldsMoving(FSite& S,double Time)
{
    if(S.Kind!=PearlFarm)return;Batch& M=S.M;const bool Live=Time>0;const TGuardValue<int> Simple(M.Detail,0);
    for(int R=0;R<S.Level+2;++R)
    {
        V Last=V::ZeroVector;for(int I=0;I<BuoyCount();++I)
        {
            const P Q=BuoyAt(S,R,I);if(Q.X<-66&&Q.Y*S.Side>-110)continue;const double Ph=Time*1.1+Q.X*.012+Q.Y*.016,Z=-64+(Live?FMath::Sin(Ph)*4:0);const V At(Q.X+(Live?FMath::Sin(Ph*.7)*2:0),Q.Y,Z);const FSkin Shell(M,ESurf::Plastic);M.Oval(At+V(0,0,4),V(12,12,11),(I+R)%3==1?C(0xff8a3d):(I+R)%3?C(White):C(0x8f7fd6),8,5);Rod(M,At+V(0,0,13),At+V(0,0,19),2.6,Ink,4);if(!Last.IsZero())Rod(M,Last+V(0,0,3),At+V(0,0,3),1.3,0xf0e4c0,3);Last=At;
        }
    }
}
}
