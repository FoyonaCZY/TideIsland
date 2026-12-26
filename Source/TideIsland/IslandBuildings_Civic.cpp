#include "IslandBuildings.h"
#include "IslandFlag.h"

// What a town needs besides shops: school, clinic, office, toilets, bikes, machines. And the small things people take pictures with.
namespace Tide::Clay::Kit
{
constexpr C Crayons[]={0xff6b5b,0xffc53d,0x12b5a6,0x3d8bff,0xa98be6,0x7fce5a,0xff9ebb};

static void PopFrame(Batch& M,const FFace& F,double A,double Z,double W,double H,C K,double Out=13)
{
    const FSkin Paint0(M,ESurf::Plastic);const FRotator Turn(0,F.Yaw(),0);for(double E:{-1.,1.}){Soft(M,F.At(A+E*(W*.5+3),Z,Out*.5),V(7,Out,H+14),K,Turn,1.6);Soft(M,F.At(A,Z+E*(H*.5+3.5),Out*.5),V(W+2,Out,7),K,Turn,1.6);}
}
static void Clock(Batch& M,const FFace& F,double A,double Z,double R)
{
    auto Disc=[&](double Q,double D,C K){const int I=M.Vertex(F.At(A,Z,D),F.N,K);for(int J=0;J<20;++J)M.Vertex(F.At(A+FMath::Cos(J*PI/10)*Q,Z+FMath::Sin(J*PI/10)*Q,D),F.N,K);for(int J=0;J<20;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%20);};
    {const FSkin Rim(M,ESurf::Plastic);TArray<V,TInlineAllocator<22>> Ring;for(int J=0;J<=20;++J)Ring.Add(F.At(A+FMath::Cos(J*PI/10)*R,Z+FMath::Sin(J*PI/10)*R,3));Pipe(M,Ring,4,Ink,6);}
    const FSkin Shine(M,ESurf::Glow);Disc(R,3,0xfffaf0);for(int J=0;J<12;++J)Spark(M,F.At(A+FMath::Cos(J*PI/6)*R*.8,Z+FMath::Sin(J*PI/6)*R*.8,4),J%3?1.4:2.4,Ink);
    const FSkin Hand(M,ESurf::Plastic);Rod(M,F.At(A,Z,5),F.At(A+R*.36,Z+R*.38,5),2.2,Ink,4);Rod(M,F.At(A,Z,6),F.At(A-R*.36,Z+R*.6,6),1.6,Coral,4);
}
static void Hoop(Batch& M,V At,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{16,0,Ink},{15,5,Ink},{5,8,Ink},{5,120,Ink}},8);Pipe(M,{V(0,0,116),V(-6,0,150),V(-34,0,168)},4.4,Ink,6);
    Soft(M,V(-38,0,180),{4,76,52},White,FRotator::ZeroRotator,1.4);Pillow(M,SideOf(V(-40,-38,154),V(-36,38,206),Front),26,50,12,32,0,1.2,1,K);Pillow(M,SideOf(V(-40,-38,154),V(-36,38,206),Front),29,47,15,29,.6,1.5,1,White);
    TArray<V,TInlineAllocator<14>> Ring;for(int I=0;I<=12;++I)Ring.Add(V(-58,0,162)+Rad(I*PI/6,17));Pipe(M,Ring,2,Coral,5);for(int I=0;I<8;++I)Rod(M,V(-58,0,162)+Rad(I*PI/4,17),V(-58,0,138)+Rad(I*PI/4+.4,10),.8,White,3);
}
static void BasketBall(Batch& M,V At){const FSkin Shell(M,ESurf::Plastic);Ball(M,At+V(0,0,11),V(11),0xe8762c,10,6);for(int I=0;I<2;++I){TArray<V,TInlineAllocator<14>> Ring;for(int J=0;J<=12;++J){const double A=J*PI/6;Ring.Add(At+V(0,0,11)+(I?V(FMath::Cos(A),FMath::Sin(A),0):V(0,FMath::Cos(A),FMath::Sin(A)))*11);}Pipe(M,Ring,.6,Ink,3);}}
static void Pencil(Batch& M,V At,double High,C K)
{
    const FSkin Paint0(M,ESurf::Plastic);Lathe(M,At,{{7.4,-4,K},{7.4,High,K},{7.4,High,0xf0d3a0},{2.6,High+13,0xf0d3a0},{2.6,High+13,Shade(K,.9)},{0,High+19,Shade(K,.9)}},6);
}
static void Flagpole(Batch& M,V At,double High,C K,C Mark,const FTINation* Nation=nullptr)
{
    {const FSkin Metal0(M,ESurf::Plastic);Lathe(M,At,{{13,0,White},{12,6,White},{3,8,White},{2.4,High,White},{0,High+1,White}},8);Ball(M,At+V(0,0,High+4),V(5),Yellow,8,5);}
    if(Nation){Banner(M,At+V(0,2,High-4),66,44,*Nation,-1);return;}
    const FSkin Cloth0(M,ESurf::Cloth);const V A=At+V(0,2,High-4);Flap(M,A,A+V(0,62,-3),A+V(0,62,-45),A+V(0,0,-42),K,.12,.45);for(double E:{-1.,1.}){const double X=E*1.2;TArray<V,TInlineAllocator<8>> Wave;for(int I=0;I<6;++I)Wave.Add(A+V(X,14+I*7,-24+FMath::Sin(I*1.4)*5));Pipe(M,Wave,2.2,Mark,4);}
}

void BrightSchool(FSite& S)
{
    // White wings with window boxes in every colour, a clock tower, a ball court and a pencil fence.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,High=118;const double X0=40,X1=214;const int Tall=N+1,Low=N;const C Tower=S.Style==1?C(White):S.Style==4?C(Yellow):C(Coral);S.Reach(F+Tall*High);
    Pavement(S,-243,243,-243,243,0xdfe2e0,0xd2d8d8,2,54);Footing(S,V(X0,-224,F),V(X1,224,F),5);
    for(int Wing=0;Wing<2;++Wing)
    {
        const double E=Wing?-Y:Y,A=FMath::Min(E*34,E*224),B=FMath::Max(E*34,E*224);const int Floors=Wing?Low:Tall;
        for(int I=0;I<Floors;++I)
        {
            const double Z=F+I*High;if(!S.Done()&&I&&S.Grow<double(I)/Tall)break;const bool Alt=I%2==1;FMass Q(V(X0,A,Z),V(X1,B,Z+High+(I==Floors-1?8:0)),Alt?L.Skin2:L.Skin,Alt&&L.Wall2==Teal?C(0xd9efe9):Alt?L.Wall2:L.Wall,Ink);
            for(double T:{.26,.74}){const double C0=FMath::Lerp(A,B,T);Q.Holes[Front].Add({C0,30,62,60});}for(int D:{Left,Right})for(double X:{X0+48,X1-46})Q.Holes[D].Add({X,36,52,52});for(double T:{.26,.74})Q.Holes[Back].Add({FMath::Lerp(A,B,T),36,62,50});Raise(S,Q);
            if(S.Done()){const FFace Fr=SideOf(Q.Lo,Q.Hi,Front),Sd=SideOf(Q.Lo,Q.Hi,E>0?Right:Left);for(int T=0;T<2;++T)PopFrame(M,Fr,Fr.Map(FMath::Lerp(A,B,T?.74:.26)),60,62,60,Crayons[(I*3+T+Wing*4+S.Seed)%7]);for(double X:{X0+48,X1-46})PopFrame(M,Sd,Sd.Map(X),62,52,52,Crayons[(I*2+int(X)+Wing)%7],9);}
        }
        Parapet(S,V(X0,A,0),V(X1,B,F+Floors*High+8),8,L.Wall,L.Rim,0xccd3d4,7);
    }
    const double Top=F+Tall*High+64;{FMass Q(V(X0-26,-38,F),V(X0+74,38,Top),EWall::Render,Tower,Ink);Q.Round=12;Q.Holes[Front].Add({0,0,58,112,EHole::GlassDoor});for(int I=1;I<Tall;++I)Q.Holes[Front].Add({0,I*High+22,30,54});Raise(S,Q);Parapet(S,V(X0-26,-38,0),V(X0+74,38,Top),8,Tower,White,0xccd3d4,12);}
    if(!S.Done())return;
    const FFace Tw=SideOf(V(X0-26,-38,F),V(X0+74,38,Top),Front);Clock(M,Tw,38,Top-F-40,27);Clock(M,SideOf(V(X0-26,-38,F),V(X0+74,38,Top),Left),52,Top-F-40,24);Canopy(S,V(X0-86,-56,F+120),V(X0-22,56,F+129),Yellow,White,10,LampWarm);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-46.,46.})Rod(M,V(X0-78,E,4),V(X0-78,E,F+121),3.4,White,6);}
    Steps(S,Tw,38,84,1,F-1,30,Concrete);
    // Roof: a play deck on the low wing from level three, panels before that.
    {const double Z=F+Low*High+1,A=FMath::Min(-Y*40,-Y*216),B=FMath::Max(-Y*40,-Y*216);if(N>2){{const FSkin Turf(M,ESurf::Soil);RoundBox(M,V(X0+10,A,Z-2),V(X1-10,B,Z+4),6,1,0x4fc6a6,0x5fd0b2);}const V Q[4]={V(X0+12,A+4,Z),V(X1-12,A+4,Z),V(X1-12,B-4,Z),V(X0+12,B-4,Z)};for(int I=0;I<4;++I)Railing(M,Q[I],Q[(I+1)%4],64,Crayons[I],3,0xd9eef3);Hoop(M,V(X1-24,(A+B)*.5,Z+3),0,Yellow);BasketBall(M,V(X0+60,(A+B)*.5+30,Z+4));}else for(int I=0;I<2;++I)SolarPanel(M,V(X0+90,A+48+I*82,Z),84,76,0);WaterTank(M,V(X1-40,Y*196,F+Tall*High),.8);}
    // Court on one side, slide and pencils on the other.
    {
        const double A=FMath::Min(-Y*62,-Y*234),B=FMath::Max(-Y*62,-Y*234),Cy=(A+B)*.5;{const FSkin Court0(M,ESurf::Asphalt);RoundBox(M,V(-236,A,-12),V(0,B,8),5,1,0x2f7fc8,0x3f95dc);RoundBox(M,V(-90,Cy-34,0),V(0,Cy+34,8.8),2,.4,0xff8a6b,0xff8a6b);}
        const FSkin Line(M,ESurf::Plastic);auto Bar=[&](V P0,V P1,double W0){const V D=P1-P0;Soft(M,(P0+P1)*.5,{FMath::Max(FMath::Abs(D.X),W0),FMath::Max(FMath::Abs(D.Y),W0),1},White,FRotator::ZeroRotator,.3);};const double Z=9;Bar(V(-228,A+8,Z),V(-8,A+8,Z),4);Bar(V(-228,B-8,Z),V(-8,B-8,Z),4);Bar(V(-228,A+8,Z),V(-228,B-8,Z),4);Bar(V(-8,A+8,Z),V(-8,B-8,Z),4);Bar(V(-118,A+8,Z),V(-118,B-8,Z),4);TArray<V,TInlineAllocator<20>> Ring;for(int I=0;I<=16;++I)Ring.Add(V(-118,Cy,Z)+Rad(I*PI/8,28));Pipe(M,Ring,1.8,White,4);Hoop(M,V(-2,Cy,8),0,Coral);BasketBall(M,V(-150,Cy+26,8));
    }
    {
        const V O=S.Floor(-120,Y*150,5);const FSkin Shell(M,ESurf::Plastic);{const FSkin Soil0(M,ESurf::Soil);RoundBox(M,O-V(84,70,8),O+V(84,70,2),30,1,0xffd98a,0xffe3a3,6);}{TArray<V,TInlineAllocator<32>> Rope;auto Arc=[&](double Cx,double Cy,double From){for(int I=0;I<=4;++I)Rope.Add(O+V(Cx,Cy,2)+Rad(From+I*PI/8,30));};Arc(54,40,0);Arc(-54,40,PI*.5);Arc(-54,-40,PI);Arc(54,-40,PI*1.5);const V First=Rope[0];Rope.Add(First);for(int I=0;I+1<Rope.Num();++I){const V A=Rope[I],B=Rope[I+1];const int N0=FMath::Max(1,int((B-A).Size()/13));for(int J=0;J<N0;++J)Rod(M,FMath::Lerp(A,B,(J+.06)/N0),FMath::Lerp(A,B,(J+.94)/N0),3.6,Crayons[(I*5+J)%7],7);}}for(double X:{-1.,1.})for(double E:{-1.,1.})Rod(M,O+V(34+X*22,E*22,0),O+V(34+X*22,E*22,142),3.4,Teal,6);Soft(M,O+V(34,0,70),{54,54,6},Yellow);{const V Apex=O+V(34,0,178);for(int I=0;I<4;++I){const double A=I*PI*.5+PI*.25;const V E0=O+V(34,0,138)+Rad(A,46),E1=O+V(34,0,138)+Rad(A+PI*.5,46);const C T=I%2?C(Coral):C(0xff8a7b);M.Gradient(Apex,E0,E1,Coral,T,T);M.Gradient(Apex-V(0,0,3),E1-V(0,0,3),E0-V(0,0,3),Shade(Coral,.7),Shade(Coral,.7),Shade(Coral,.7));Rod(M,Apex,E0,2,White,6);Rod(M,E0,E1,2.6,White,6);for(int J=1;J<4;++J){const double U=J/4.;Rod(M,FMath::Lerp(E0,Apex,U)+V(0,0,.6),FMath::Lerp(E1,Apex,U)+V(0,0,.6),.8,Shade(Coral,.82),3);}}Ball(M,Apex+V(0,0,3),V(5),Yellow,12,7);for(double E:{-27.,27.}){Rod(M,O+V(8,E,96),O+V(60,E,96),2,Yellow,6);for(int I=0;I<5;++I)Rod(M,O+V(14+I*10,E,72),O+V(14+I*10,E,96),1.3,White,5);}}
        Worm(M,Curve({{O+V(6,0,72),15,Azure},{O+V(-22,0,58),15,Azure},{O+V(-52,0,22),15,Azure},{O+V(-76,0,13),15,Azure}},2),8,V(1,1,.34));for(double E:{-15.,15.})Worm(M,Curve({{O+V(6,E,78),3,White},{O+V(-22,E,64),3,White},{O+V(-52,E,28),3,White},{O+V(-76,E,19),3,White}},2),5);for(int I=0;I<5;++I)Rod(M,O+V(62+(4-I)*4.,-14,8+I*14),O+V(62+(4-I)*4.,14,8+I*14),2.2,White,4);for(double E:{-15.,15.})Rod(M,O+V(80,E,0),O+V(58,E,74),2.4,Teal,5);
    }
    for(int I=0;I<9;++I)Pencil(M,S.Floor(-234,Y*(56+I*21.),4),36+I%2*7,Crayons[(I+S.Seed)%7]);Flagpole(M,S.Floor(-52,Y*62,5),232,Teal,White);if(N>1)Van(M,S.Floor(-138,0,5),180,0xffc53d,Ink,20);else BenchSeat(M,S.Floor(-60,Y*220,5),90*Y,Yellow);
    S.Lamp(V(X0-60,0,110),LampWarm,1.2);S.Lamp(V(X0-60,0,Top-40),0xfff2d4,.8);S.Lamp(V(-110,-Y*148,150),0xeaf4ff,.8);
}

void HealthClinic(FSite& S)
{
    // White rounded floors with a mint band, a lit cross, an ambulance at the door.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,G=140,High=112,W=192;constexpr C MintGreen=0x17c2a0,MintPale=0xc9f0e4;const double X0=2,X1=208,Top=G+(N-1)*High;S.Reach(Top);S.Trace=0xa9f5e0;
    const bool Tinted=S.Style!=0;Pavement(S,-243,243,-243,243,0xe2e8e6,MintPale,1,48);Footing(S,V(X0,-W,F),V(X1,W,F),6,White);
    for(int I=0;I<N;++I)
    {
        const double Z0=I?G+(I-1)*High:F,Z1=I?Z0+High:G;if(!S.Done()&&I&&S.Grow<double(I)/N)break;FMass Q(V(X0,-W,Z0),V(X1,W,Z1+(I==N-1?10:0)),Tinted&&!I&&S.Style>1?L.Skin:EWall::Render,Tinted&&!I&&S.Style>1?L.Wall:S.Style==1&&!I?Mix(L.Wall,White,.55):C(White),0x4a6b6a);Q.Round=36;Q.Band=I?0:26;Q.BandPaint=MintGreen;
        if(!I){Q.Holes[Front].Add({0,0,132,112,EHole::Store,0,0});Q.Holes[Front].Add({-Y*124,42,66,56});Q.Holes[Front].Add({Y*124,42,66,56});}else for(int B=0;B<4;++B)Q.Holes[Front].Add({(B-1.5)*84,30,60,54});for(int D:{Left,Right})for(double X:{X0+66,X1-64})Q.Holes[D].Add({X,I?30.:42.,56,52});for(int B=0;B<3;++B)Q.Holes[Back].Add({(B-1)*110.,I?30.:42.,62,50});Raise(S,Q);
        if(S.Done()){const FSkin Paint0(M,ESurf::Plastic);Loop(M,V(X0,-W,Z1-9),V(X1,W,Z1+1),36,2.4,1,MintGreen,MintGreen);}
    }
    Parapet(S,V(X0,-W,0),V(X1,W,Top+10),8,White,MintGreen,0xd6dedc,36);
    if(!S.Done())return;
    Room(S,V(X0+12,-60,F+1),V(X0+118,60,F+116),0xf4fffb,0xcfe6df,[&]{Counter(M,V(X0+72,-36,F+1),V(X0+94,36,F+54),MintGreen,White);for(int I=0;I<3;++I)Soft(M,V(X0+34,-44+I*20,F+18),{20,17,30},I%2?C(White):C(MintGreen),FRotator::ZeroRotator,3);PotPlant(M,V(X0+38,48,F+1),1,White,Palm,S.Seed);});
    // The cross stands on the roof edge.
    {const double Size=N==1?1.:N==2?1.12:1.28;const V Seat(30,0,Top+2);Plinth(S,Seat,44,128*Size,White);const FSkin Shine(M,ESurf::Glow);const V Mid=Seat+V(0,0,14+62*Size);for(int I=0;I<2;++I)Soft(M,Mid,V(I?25.6:26,I?122:42,I?42:122)*V(1,Size,Size),MintGreen,FRotator::ZeroRotator,6);{const FFace Fr=SideOf(Mid-V(13,60,60),Mid+V(13,60,60),Front);SignIcon(M,Fr,60,60,1.2,46*Size,11,White);}S.Lamp(Mid+V(-80,0,0),0x9ff5e0,1.1);}
    Canopy(S,V(-104,-84,F+118),V(X0+4,84,F+130),MintGreen,White,20,0xe6fff8);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-68.,68.})Lathe(M,V(-90,E,4),{{8,0,MintGreen},{6,8,White},{6,118,White}},10);}Steps(S,SideOf(V(X0,-W,F),V(X1,W,G),Front),W,130,1,F-1,34,White);
    if(N>2)
    {
        // Landing pad on the roof.
        const V Q0(134,-Y*78,Top+2);{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<6;++I)Rod(M,Q0+Rad(I*PI/3,46),Q0+Rad(I*PI/3,56,30),3,Steel,5);}const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q0+V(0,0,30),{{70,0,Steel},{74,4,White},{74,8,White},{70,10,0x46636a},{0,10,0x46636a}},24);Lathe(M,Q0+V(0,0,30.8),{{58,10,White},{51,10,White}},24);for(int I=0;I<2;++I)Soft(M,Q0+V(0,0,41.4),V(I?60:18,I?18:60,1),White,FRotator::ZeroRotator,.3);for(int I=0;I<8;++I)S.Blink(Q0+Rad(I*PI/4,72,40),3.6,0x8ff5dc,I*.125);
    }
    RoofGear(S,V(96,FMath::Min(Y*30,Y*170),Top+2),V(X1-22,FMath::Max(Y*30,Y*170),Top+2),3,N>1?3:2);if(N<3)SolarPanel(M,V(150,-Y*96,Top+2),96,80,0);
    // Ambulance with its blue lamps, wheelchair, benches in the green.
    {const V At=S.Floor(-134,Y*156,5);Van(M,At,0,White,0xff5b4a,7);const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.})Soft(M,At+V(-52,E*24,120),{16,26,9},0x3d9bff,FRotator::ZeroRotator,3);S.Blink(At+V(-52,-24,127),5,0x6fb8ff,0);S.Blink(At+V(-52,24,127),5,0x6fb8ff,.5);Marks(S,V(-238,Y*94,0),V(-30,Y*94,0),5,MintGreen);Marks(S,V(-238,Y*216,0),V(-30,Y*216,0),5,MintGreen);}
    {const FSpot Chair(M,S.Floor(-70,-Y*40,5),-30);for(double E:{-1.,1.})Wheel(M,V(6,E*17,17),17,4,Alu);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,26),{28,28,5},Ink);Soft(M,V(14,0,44),{5,28,36},Ink,FRotator(-8,0,0));for(double E:{-1.,1.})Soft(M,V(-22,E*8,6),{14,9,3},Ink);}
    BenchSeat(M,S.Floor(-150,-Y*84,5),-90*Y,White,MintGreen);Planter(M,S.Floor(-216,-Y*130,5),{150,34,30},90,White,Bloom,S.Seed,0xffffff);Planter(M,S.Floor(-60,-Y*150,5),{90,34,30},0,White,Shrub,S.Seed+2);LitterBin(M,S.Floor(-60,-Y*96,5),0,MintGreen);
    S.Lamp(V(-90,0,110),0xf0fff8,1.4);
}

void TownOffice(FSite& S)
{
    // Where the boss works: glass ground floor, a shifted white box above it, a roof terrace, the notice screen and a flag.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=12,G=158,High=126;const double X0=-6,X1=208,W=188,Top=G+N*High;S.Reach(Top);
    Pavement(S,-243,243,-243,243,0xdfe3e4,0xc3ced2,2,60);Footing(S,V(X0,-W,F),V(X1,W,F),8,0xe9edee);
    {FMass Q(V(X0,-W,F),V(X1,W,G),L.Skin2,L.Wall2==Teal?C(0x2f4a55):L.Wall2,L.Frame);Q.Holes[Front].Add({Y*24,0,W*2-110,128,EHole::Store,0,Y*24});for(int D:{Left,Right}){Q.Holes[D].Add({X0+72,0,110,128,EHole::Slide});Q.Holes[D].Add({X1-46,48,60,60});}Q.Holes[Back].Add({0,0,72,128,EHole::Door});Raise(S,Q);}
    for(int I=0;I<N;++I)
    {
        const double Z=G+I*High,Shift=I%2?22:-26,A=I%2?-W+14:-W-8,B=I%2?W-14:W+8;if(!S.Done()&&I&&S.Grow<double(I+1)/(N+1))break;FMass Q(V(X0+Shift,A,Z),V(X1-(I%2?0:10),B,Z+High),L.Skin,L.Wall,L.Frame);const int Across=4;for(int J=0;J<Across;++J)Q.Holes[Front].Add({FMath::Lerp(A,B,(J+.5)/Across),I%2?14.:30.,(B-A)/Across*.74,I%2?96.:72.,EHole::Slide});for(int D:{Left,Right})for(double X:{X0+66,X1-64})Q.Holes[D].Add({X,34,66,62});for(int J=0;J<3;++J)Q.Holes[Back].Add({FMath::Lerp(A,B,(J+.5)/3),34,72,58});Raise(S,Q);
        if(S.Done()){const FSkin Shell(M,ESurf::Plastic);Loop(M,V(X0+Shift,A,Z-4),V(X1-(I%2?0:10),B,Z+5),7,3,1,L.Trim,L.Trim);const FSkin Shine(M,ESurf::Glow);Loop(M,V(X0+Shift,A,Z-8),V(X1-(I%2?0:10),B,Z-4),7,1,4,LampWarm,LampWarm);}
    }
    const double RX=X0+(N%2?-26:22),RA=N%2?-W-8:-W+14,RB=N%2?W+8:W-14;Parapet(S,V(RX,RA,0),V(X1-(N%2?10:0),RB,Top),8,L.Wall,L.Rim,0xcfd5d6);
    if(!S.Done())return;
    Room(S,V(X0+12,Y*24-W+66,F+1),V(X0+136,Y*24+W-66,F+132),0xfbf2e2,0xd9cdb8,[&]
    {
        Counter(M,V(X0+92,Y*24-52,F+1),V(X0+116,Y*24+52,F+56),L.Trim==White?C(Teal):L.Trim,White);for(int I=0;I<2;++I){Soft(M,V(X0+50,Y*24+(I?92:-92),F+20),{48,64,26},I?C(Coral):C(Azure),FRotator::ZeroRotator,6);Soft(M,V(X0+72,Y*24+(I?92:-92),F+38),{12,64,34},I?C(Coral):C(Azure),FRotator::ZeroRotator,5);}for(int I=0;I<4;++I)Ball(M,V(X0+60,Y*24-84+I*56,F+112),V(10,10,10),0xffffff,8,5);PotPlant(M,V(X0+34,Y*24,F+1),1,White,Palm,S.Seed);
    });
    // Roof terrace with a lounge corner, panels behind it.
    Terrace(S,V(RX+10,RA+12,Top-5),V(RX+98,RB-12,Top-5),1|4|8,L.Frame==White?C(Steel):L.Frame,2,Teal,White);for(int I=0;I<3;++I)SolarPanel(M,V(X1-56,-110+I*92.,Top-8),84,76,0);Condenser(M,V(X1-50,172,Top-8));PotPlant(M,V(RX+26,RB-32,Top),1.2,White,Palm,S.Seed+3);StringLights(S,V(RX+16,RA+16,Top+86),V(RX+16,RB-16,Top+86),18,14);for(double E:{RA+16,RB-16})Rod(M,V(RX+16,E,Top),V(RX+16,E,Top+88),2.6,Ink,5);
    // Notice screen: a chart, a weather row, a heart.
    {
        const V Q0=S.Floor(-160,-Y*140,5);const double Wide=N==1?132:N==2?150:166,Tall=N==1?88:N==2?98:108;const FSpot Panel0(M,Q0,Y*12);{const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(8,E*Wide*.36,28),{10,12,60},Ink);Soft(M,V(8,0,54+Tall*.5),{16,Wide+12,Tall+12},Ink,FRotator::ZeroRotator,4);}
        const FFace F0{V(-.6,Wide*.5,54),V(0,-1,0),V(-1,0,0)};const FSkin Shine(M,ESurf::Glow);PlateOn(M,F0,0,Wide,0,Tall,0,0x123a5a);PlateOn(M,F0,0,Wide,Tall*.8,Tall,.6,Teal);SignIcon(M,F0,12,Tall*.9,1.2,14,6,White);PlateOn(M,F0,26,Wide*.7,Tall*.87,Tall*.92,1.2,0xe6fffb);for(int I=0;I<6;++I)PlateOn(M,F0,10+I*Wide*.09,10+I*Wide*.09+Wide*.06,8,8+Tall*(.16+.44*Noise(I,2,S.Seed)),1,Crayons[I%5]);SignIcon(M,F0,Wide*.8,Tall*.54,1,Tall*.34,11,Coral);for(int I=0;I<3;++I)PlateOn(M,F0,Wide*.64,Wide*.95,8+I*9,12+I*9,1,I?C(0x7fb4d6):C(White));S.Lamp(V(-70,0,90),0x9fd8ff,.8);
    }
    Canopy(S,V(X0-74,Y*24-70,F+130),V(X0+2,Y*24+70,F+140),L.Trim,White,10,LampWarm);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-58.,58.})Rod(M,V(X0-64,Y*24+E,4),V(X0-64,Y*24+E,F+131),3.4,L.Frame==White?C(Steel):L.Frame,6);}Steps(S,SideOf(V(X0,-W,F),V(X1,W,G),Front),W-Y*24,150,2,F*.5,24,0xe9edee);
    Flagpole(M,S.Floor(-196,Y*60,5),286,Teal,White,&Flying());if(N>1)Flagpole(M,S.Floor(-196,Y*96,5),262,Coral,White);
    BenchSeat(M,S.Floor(-150,Y*150,5),0,Panel);Planter(M,S.Floor(-214,Y*174,5),{120,32,30},90,White,Bloom,S.Seed,Yellow);Planter(M,S.Floor(-58,-Y*160,5),{90,34,32},0,White,Shrub,S.Seed+1);for(int I=0;I<2;++I)EBike(M,S.Floor(-70+I*30,Y*196,5),90,I?Coral:Teal);LitterBin(M,S.Floor(-70,Y*132,5),0,Teal);
    S.Gift(S.Floor(-120,-Y*40,5));S.Lamp(V(-70,Y*24,120),LampWarm,1.3);S.Lamp(V(RX+40,0,Top+70),LampWarm,.7);
}

void PublicToilet(FSite& S)
{
    // A clean little pavilion: two coloured doors, slatted walls, basins outside, a green roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8,H=150;const double X0=-24,X1=188,W=N==1?164:N==2?190:206;S.Reach(H);constexpr C Her=0xff8a7b,His=0x4aa3f0;S.Trace=0xe6fbff;
    Pavement(S,-243,243,-243,243,0xdfe6e6,0xc9dcdc,2,48);Footing(S,V(X0,-W,F),V(X1,W,F),6,White);
    for(int I=0;I<2;++I){const double E=I?-1:1,A=FMath::Min(E*26,E*W),B=FMath::Max(E*26,E*W),D=E*(W*.5+18);FMass Q(V(X0,A,F),V(X1,B,H),S.Style==0?EWall::Tile:L.Skin,S.Style==0?C(0xf2f7f7):L.Wall,L.Frame);Q.Round=20;Q.Holes[Front].Add({D,0,66,120,EHole::Open});for(int J=0;J<2;++J)Q.Holes[E>0?Right:Left].Add({X0+62+J*82.,88,56,24});Q.Holes[Back].Add({D,88,90,24});Raise(S,Q);
        if(S.Done())
        {
            const C Tint=I?C(Her):C(His);Room(S,V(X0+10,D-37,F+1),V(X0+116,D+37,F+124),Mix(Tint,White,.55),0xdfe9ea,[&]{for(int J=0;J<2;++J){Soft(M,V(X0+84,D-19+J*36,F+52),{4,32,88},Tint,FRotator::ZeroRotator,1.4);Spark(M,V(X0+80,D-8+J*36,F+50),2,White);}});
            const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(X0-5,D-E*51,F+62),{10,30,124},Tint,FRotator::ZeroRotator,4);}const FSkin Shine(M,ESurf::Glow);auto Man=[&](double A0,double Z0){auto Dot=[&](double A1,double Z1,double R){const int K0=M.Vertex(Fr.At(A1,Z1,10.6),Fr.N,White);for(int T=0;T<12;++T)M.Vertex(Fr.At(A1+FMath::Cos(T*PI/6)*R,Z1+FMath::Sin(T*PI/6)*R,10.6),Fr.N,White);for(int T=0;T<12;++T)M.TriangleIndex(K0,K0+1+T,K0+1+(T+1)%12);};Dot(A0,Z0+30,5.6);if(I)M.Quad(Fr.At(A0-11,Z0-4,10.6),Fr.At(A0+11,Z0-4,10.6),Fr.At(A0+4,Z0+22,10.6),Fr.At(A0-4,Z0+22,10.6),White);else PlateOn(M,Fr,A0-6.6,A0+6.6,Z0-4,Z0+22,10.6,White);PlateOn(M,Fr,A0-5,A0-1,Z0-20,Z0-3,10.6,White);PlateOn(M,Fr,A0+1,A0+5,Z0-20,Z0-3,10.6,White);};Man(Fr.Map(D-E*51),66);
        }
    }
    {const double A=-W-14,B=W+14;const FSkin Slab0(M,S.Done()?ESurf::Plastic:ESurf::Concrete);if(S.Stage>=2)RoundBox(M,V(X0-54,A,H),V(X1+10,B,H+14),30,4,White,0xe6ecec,4);}
    if(!S.Done())return;
    {const FSkin Shine(M,ESurf::Glow);Loop(M,V(X0-54,-W-14,H-3),V(X1+10,W+14,H),30,-6,10,0xe6fbff,0xe6fbff);}
    // Basins between the two halves, a mirror over them.
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(X0+30,0,F+70),{8,52,130},Mint,FRotator::ZeroRotator,2);Soft(M,V(X0+12,0,F+44),{30,50,9},White,FRotator::ZeroRotator,3);{const FSkin Clear(M,ESurf::Glass);Soft(M,V(X0+25,0,F+88),{2,42,46},0xcdeaf2,FRotator::ZeroRotator,1);}for(double E:{-12.,12.}){Pipe(M,{V(X0+24,E,F+49),V(X0+24,E,F+60),V(X0+13,E,F+59)},1.8,Alu,5);Lathe(M,V(X0+12,E,F+47),{{9,2.2,Pale},{6,1.6,0xbfd9de},{0,1,0xbfd9de}},10);}}
    // Planted roof, skylights, panel.
    FlatTop(S,V(X0-54,-W-14,H),V(X1+10,W+14,H+14),30,0xf1f5f4,N>2?0:1);
    {const V T0(X0-42,-W+10,H+13),T1(X0-8,W-10,H+23);{const FSkin Box0(M,ESurf::Plastic);RoundBox(M,T0,T1,5,1.4,Shade(Teal,.94),0x6d5640);Band(M,V(T0.X,T0.Y,T1.Z),V(T1.X,T1.Y,0),5,{P(-4,.2),P(-3.4,2),P(1,2),P(1,-2)},Teal);}Clipped(M,V(X0-25,-W+16,H+22),V(X0-25,W-16,H+22),15,24,S.Seed,0xffb3c4);}
    for(double E:{-.5,.5})Skylight(M,V(70,E*W-26,H+13),V(122,E*W+26,H+22));if(N>1)SolarPanel(M,V(156,0,H+12),96,56,0);
    if(N>2)
    {
        // A planted pergola over the roof, with lights in it.
        const FSkin Wood0(M,ESurf::Wood);for(double X:{0.,150.})for(int I=0;I<4;++I)Rod(M,V(X,FMath::Lerp(-W+20,W-20,I/3.),H+12),V(X,FMath::Lerp(-W+20,W-20,I/3.),H+112),4,Panel,6);for(double X:{-4.,154.})Soft(M,V(X,0,H+114),{9,W*2-10,10},Panel,FRotator::ZeroRotator,2);for(int I=0;I<9;++I)Soft(M,V(75,FMath::Lerp(-W+16,W-16,I/8.),H+123),{186,7,9},Vary(Panel,I,1,S.Seed),FRotator::ZeroRotator,1.6);
        {const FSkin Leaf(M,ESurf::Leaf,.12);for(int I=0;I<16;++I)M.Oval(V(4+Noise(I,4,S.Seed)*142,FMath::Lerp(-W+20,W-20,Noise(I,5,S.Seed)),H+129),V(24,21,10),Vary(I%4==1?0xff9ebb:0x6fb552,I,1,S.Seed),7,4,.2);}StringLights(S,V(0,-W+20,H+106),V(0,W-20,H+106),10,16);BenchSeat(M,V(40,0,H+13),0,White,Teal);
    }
    // The sign on its pole, seen from the far end of the street.
    {const V Q0=S.Floor(-190,Y*(W-6),5);{const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q0,Q0+V(0,0,214),4.6,White,7);Lathe(M,Q0,{{14,0,White},{13,5,White},{5,7,White}},10);}const FSpot Panel0(M,Q0+V(0,-Y*2,226));{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-8,-44,-44),V(8,44,44),7,3,0x2476d8,0x2476d8);}const FSkin Shine(M,ESurf::Glow);for(double X:{-1.,1.}){const FFace Fr=SideOf(V(-8,-44,-44),V(8,44,44),X<0?Front:Back);PlateOn(M,Fr,4,84,4,84,.8,0x3d9bff);Frame(M,Fr,3,85,3,85,1.6,.4,1.6,.4,White);SignIcon(M,Fr,44,44,1.6,64,14,White);}S.Lamp(V(-50,0,-20),0xa9d4ff,.7);}
    BenchSeat(M,S.Floor(-130,-Y*(W-40),5),0,White,Teal);LitterBin(M,S.Floor(-120,Y*30,5),0,Teal);Planter(M,S.Floor(-206,-Y*70,5),{110,30,30},90,White,Bloom,S.Seed,0xff9ebb);if(N>1)for(int I=0;I<2;++I)Planter(M,S.Floor(60+I*70,-Y*(W+24),5),{60,24,30},0,White,Reeds,S.Seed+I);
    S.Lamp(V(X0-40,W*.5,116),0xe6fbff,1);S.Lamp(V(X0-40,-W*.5,116),0xe6fbff,1);
}

void VendingCorner(FSite& S)
{
    // Machines in a row under a light roof, day and night.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level,Count=N==1?3:N==2?4:5;S.Reach(200);const C Roof=S.Style==1?S.Look.Wall:S.Style==2?C(0x3f4b55):S.Style==3?C(Panel):S.Style==4?C(Clinker):C(Teal);S.Trace=0;
    Pavement(S,-243,243,-243,243,0xdfe3e4,Mix(Roof,White,.6),3,48);const double Half=Count*41.+8;S.Bulk+=V(40,-Half,0);S.Bulk+=V(150,Half,190);if(!S.Done())return;
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,S.Floor(94,0,-6)-V(66,Half+20,6),S.Floor(94,0,11)+V(66,Half+20,0),10,2,0xe9edee,0xf2f4f4);}
    constexpr C Shells[]={Coral,Azure,White,Teal,Yellow};for(int I=0;I<Count;++I)VendingMachine(M,V(98,(I-(Count-1)*.5)*82,9),0,Shells[(I+S.Seed)%5],S.Seed+I*3);
    {const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,V(146,E*(Half+4),6),V(146,E*(Half+4),226),5,White,7);Pipe(M,{V(146,E*(Half+4),226),V(130,E*(Half+4),240),V(8,E*(Half+4),232)},4.4,White,6);}Soft(M,V(150,0,112),{6,Half*2+10,206},Mix(Roof,White,.35),FRotator::ZeroRotator,3);}Canopy(S,V(-4,-Half-22,238),V(164,Half+22,250),Roof,White,16,0xf0fbff);
    {const FSpot Panel0(M,V(-6,0,282));{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-9,-74,-34),V(9,74,34),12,3,Roof,Roof);}const FSkin Shine(M,ESurf::Glow);const FFace Fr=SideOf(V(-9,-74,-34),V(9,74,34),Front);Pillow(M,Fr,7,141,7,61,0,2,4,0xf6fdff);SignIcon(M,Fr,36,34,2.6,42,1,Coral);SignIcon(M,Fr,74,34,2.6,42,13,Azure);SignIcon(M,Fr,112,34,2.6,42,2,0xf0a01e);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-50.,50.})Rod(M,V(4,E,-40),V(4,E,-30),4,White,5);S.Lamp(V(-60,0,-10),0xe6f6ff,.9);}
    // Bins, a bench, somewhere to put the cup down.
    SortBins(M,S.Floor(20,Y*(Half+44),5),0,2);BenchSeat(M,S.Floor(-110,-Y*70,5),180,Panel);HighTable(M,S.Floor(-96,Y*64,5),White);for(int I=0;I<2;++I)BarStool(M,S.Floor(-140+I*10,Y*(44+I*46.),5),I?Yellow:Coral);if(N>1){IceFreezer(M,S.Floor(-40,-Y*(Half-10),5),0,Azure);Parasol(M,S.Floor(-90,Y*84,5),72,176,Roof,White);}PotPlant(M,S.Floor(-60,-Y*(Half+20),5),1.4,White,Palm,S.Seed);if(N>2){ABoard(M,S.Floor(-200,Y*30,5),0,Coral,13);Charger(M,S.Floor(-30,-Y*(Half+60),5),0,Teal);}
    S.Lamp(V(20,-Half*.5,150),0xeaf6ff,1.2);S.Lamp(V(20,Half*.5,150),0xeaf6ff,1.2);
}

void BikeDock(FSite& S)
{
    // Shared e-bikes nose to nose under a curved roof, a pay totem, a painted lane.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level,Count=N==1?5:N==2?7:9;S.Reach(180);const C Tint=S.Style==1?S.Look.Wall:C(Teal);S.Trace=0;Pad(S,-243,243,-243,243,0x5b666d,ESurf::Asphalt);
    {const FSkin Lane(M,ESurf::Asphalt);RoundBox(M,V(-243,-243,-12),V(-128,243,6.4),3,1,Tint,Mix(Tint,White,.12));}Marks(S,V(-124,-236,0),V(-124,236,0),6);Marks(S,V(-236,-236,0),V(-236,236,0),6);
    {const FSkin Line(M,ESurf::Plastic);for(double E:{-120.,120.}){const V Q=S.Floor(-182,E,8);for(double T:{-24.,24.}){TArray<V,TInlineAllocator<14>> Ring;for(int I=0;I<=12;++I)Ring.Add(Q+V(0,T,0)+Rad(I*PI/6,13));Pipe(M,Ring,2,White,3);}Pipe(M,{Q+V(0,-24,0),Q+V(-14,-6,0),Q+V(-14,16,0),Q+V(0,24,0)},2,White,3);Pipe(M,{Q+V(-14,-6,0),Q+V(4,2,0),Q+V(-14,16,0)},2,White,3);}}
    S.Bulk+=V(20,-180,0);S.Bulk+=V(170,180,170);if(!S.Done())return;
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(-70,-226,-10),V(190,226,8),8,2,0xe3e7e8,0xeef1f1);}
    const double Half=Count*22.+6;constexpr C Frames[]={Teal,Yellow,Teal,Teal,Coral,Teal,Yellow};
    for(int I=0;I<Count;++I)
    {
        const double Yy=(I-(Count-1)*.5)*44;{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(94,Yy+14,26),{16,12,46},White,FRotator::ZeroRotator,3);Soft(M,V(94,Yy+14,51),{18,14,6},Tint,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Spark(M,V(85,Yy+14,42),3,I%4==2?0xffb03a:0x5fe08a);}
        if(Noise(I,3,S.Seed)>(N==1?.2:.12))EBike(M,V(34,Yy,8),180,Frames[(I+S.Seed)%7]);
    }
    // Roof: white ribs, a shallow curve, solar on top.
    {
        const FSkin Metal0(M,ESurf::Plastic);auto Arc=[&](double T){return V(FMath::Lerp(-56.,150.,T),0,152+FMath::Sin(T*PI*.86+.1)*38);};const double W=Half+16;for(double E:{-W+10,0.,W-10}){Rod(M,V(124,E,6),V(116,E,182),5,White,7);TArray<V,TInlineAllocator<10>> Rib;for(int I=0;I<=8;++I)Rib.Add(Arc(I/8.)+V(0,E,-5));Pipe(M,Rib,3.6,White,5);}
        for(int I=0;I<8;++I){const V A=Arc(I/8.),B=Arc((I+1)/8.);Face(M,V(A.X,-W,A.Z),V(B.X,-W,B.Z),V(B.X,W,B.Z),V(A.X,W,A.Z),Vary(White,I,1,S.Seed,.01));Face(M,V(A.X,W,A.Z-5),V(B.X,W,B.Z-5),V(B.X,-W,B.Z-5),V(A.X,-W,A.Z-5),0xcfe9e6);for(double E:{-1.,1.}){const V P0(A.X,E*W,A.Z-5),P1(B.X,E*W,B.Z-5),P2(B.X,E*W,B.Z),P3(A.X,E*W,A.Z);if(E<0)Face(M,P0,P1,P2,P3,Tint);else Face(M,P1,P0,P3,P2,Tint);}}
        for(int J=0,Many=FMath::Max(3,int(W*2/52));J<=Many;++J){const double E=FMath::Clamp(FMath::Lerp(-W,W,double(J)/Many),-W+1.4,W-1.4);TArray<V,TInlineAllocator<10>> Fold;for(int I=0;I<=8;++I)Fold.Add(Arc(I/8.)+V(0,E,.9));Pipe(M,Fold,1.3,0xdfe6e6,5);if(J<Many)for(double T:{.2,.93}){const V A=Arc(T)+V(0,FMath::Lerp(-W,W,(J+.5)/Many),.5);Lathe(M,A,{{2,0,Steel},{1.6,1.2,Steel},{0,1.4,Steel}},7);}}for(double T:{0.,1.}){const V A=Arc(T);const V Edge[2]={A+V(0,-W,-2),A+V(0,W,-2)};Sweep(M,MakeArrayView(Edge,2),8,9,Tint,Tint);}{const FSkin Shine(M,ESurf::Glow);const V A=Arc(.06);Soft(M,A+V(0,0,-8),{4,W*2-16,3},0xeafcff,FRotator::ZeroRotator,.8);Soft(M,Arc(.5)+V(0,0,-9),{6,W*2-20,3},0xeafcff,FRotator::ZeroRotator,.8);}
        const FSkin Cells(M,ESurf::Solar);const int Rows=FMath::Max(2,int(W*2/90));for(int I=0;I<Rows;++I){const V A=Arc(.46),B=Arc(.86);const double E0=FMath::Lerp(-W+8,W-8,double(I)/Rows)+3,E1=FMath::Lerp(-W+8,W-8,double(I+1)/Rows)-3;Face(M,V(A.X,E0,A.Z+3),V(B.X,E0,B.Z+3),V(B.X,E1,B.Z+3),V(A.X,E1,A.Z+3),0x24427a);}
    }
    // Totem with a big lit bolt.
    {const double E=Y*204;const V Lo(-52,E-20,6),Hi(-20,E+20,N==1?172:190);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,7,4,Tint,Tint);}const FFace Fr=SideOf(Lo,Hi,Front);const FSkin Shine(M,ESurf::Glow);Pillow(M,Fr,4,36,Hi.Z-62,Hi.Z-16,0,2,3,White);SignIcon(M,Fr,20,Hi.Z-39,2.6,40,9,0xf0a01e);Pillow(M,Fr,6,34,62,98,0,1.6,2,0x9fe8ff);SignIcon(M,Fr,20,80,2.2,22,12,Teal);S.Lamp(V(-90,E,110),0xbff5ec,.9);}
    if(N>1){const V Lo(150,-Y*208-30,6),Hi(196,-Y*208+30,120);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,5,3,White,White);const FFace Fr=SideOf(Lo,Hi,Front);for(int R=0;R<4;++R)for(int I=0;I<2;++I)Pillow(M,Fr,5+I*26,29+I*26,10+R*26,32+R*26,0,2,1.6,R%2==I?C(Tint):C(0x3f4b55));}
    BenchSeat(M,S.Floor(214,Y*60,5),0,White,Teal);Bollard(M,S.Floor(-96,-226,5),Yellow);Bollard(M,S.Floor(-96,226,5),Yellow);PotPlant(M,S.Floor(-44,-Y*206,5),1.2,White,Blades,S.Seed);S.Lamp(V(20,0,130),0xeafcff,1.3);
}

void PhotoSpot(FSite& S)
{
    // Road-sign post with a big heart, a white frame to stand in, footprints where the friend with the phone goes.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Reach(200);const C Tint=S.Style==1?S.Look.Wall:S.Style==2?C(0x3f4b55):S.Style==3?C(Panel):S.Style==4?C(Clinker):C(0x2476d8);S.Trace=0;
    Pavement(S,-243,243,-243,243,0xf4e9dd,0xffd3cb,2,60);S.Bulk+=V(0,-120,0);S.Bulk+=V(60,120,180);if(!S.Done())return;
    {
        // The sign itself: two arrows below a plate.
        const double Size=N==1?1.:N==2?1.1:1.2;const FSpot Post(M,S.Floor(46,-Y*96,4),0,Size);{const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{22,0,Ink},{21,6,Ink},{6,9,White},{5.4,300,White},{0,303,White}},12);RoundBox(M,V(-12,-104,196),V(-2,104,292),12,2,White,White,4);}
        const FFace Fr=SideOf(V(-12,-104,196),V(-2,104,292),Front);{const FSkin Shine(M,ESurf::Glow);Pillow(M,Fr,5,203,5,91,.4,1.6,8,Tint==White?C(0x2476d8):Tint,.05);SignIcon(M,Fr,48,48,2.2,66,11,Coral);SignIcon(M,Fr,112,50,2.2,62,6,White);SignIcon(M,Fr,172,48,2.2,56,12,White);}
        for(int I=0;I<2;++I){const FSpot Arm(M,V(-8,I?6:-6,168-I*38),I?-10:8);const C K=I?C(Yellow):C(Teal);const FSkin Shell(M,ESurf::Plastic);const double E=I?-1:1;Soft(M,V(0,E*38,0),{7,92,28},K,FRotator::ZeroRotator,2);for(double X:{-3.5,3.5}){const V A(X,E*84,14),B(X,E*84,-14),D(X,E*104,0);if((X<0)==(E<0))M.Tri(A,D,B,K);else M.Tri(A,B,D,K);}SignIcon(M,SideOf(V(-3.5,E*38-46,-14),V(3.5,E*38+46,14),Front),46,14,.8,20,I?1:3,I?C(Ink):C(White));}
        S.Lamp(V(-60,0,190),0xffe6e0,1);
    }
    {
        // Giant frame with an instant-photo bottom edge, tilted back a little.
        const FSpot Frame0(M,S.Floor(20,Y*92,4),FRotator(-5,Y*-14,0),N==1?1.:1.08);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,26),{14,224,52},White,FRotator::ZeroRotator,4);Soft(M,V(0,0,222),{14,224,22},White,FRotator::ZeroRotator,4);for(double E:{-1.,1.})Soft(M,V(0,E*101,124),{14,22,212},White,FRotator::ZeroRotator,4);
        {const FSkin Shine(M,ESurf::Glow);const FFace Fr{V(-7.4,112,0),V(0,-1,0),V(-1,0,0)};SignIcon(M,Fr,44,27,.6,34,11,Coral);SignIcon(M,Fr,180,27,.6,34,20,Yellow);for(int I=0;I<3;++I)PlateOn(M,Fr,76,150-I*18,17+I*8,20+I*8,.6,0xa9c0ca);}
        for(int I=0;I<18;++I){const double T=double(I)/18*2*(224+232);const V Q=T<224?V(-8,-112+T,232):T<456?V(-8,112,232-(T-224)):T<680?V(-8,112-(T-456),0):V(-8,-112,T-680);if(Q.Z>6)S.Blink(Q,4,I%2?0xffe7a0:0xff9ebb,I/6.);}for(double E:{-1.,1.})Rod(M,V(4,E*96,120),V(56,E*96,6),3,Steel,5);
    }
    // Footprints, phone stand, a plush to hold.
    {const FSkin Print(M,ESurf::Plastic);for(int I=0;I<2;++I)for(double E:{-1.,1.}){const V Q=S.Floor(-180,Y*(I?92:-60)+E*11,8);const FSpot Lie(M,Q+V(-8,0,-.8),FRotator(-90,0,0));const FFace Fl{V::ZeroVector,V(0,-1,0),V(-1,0,0)};Cushion(M,Fl,Rounded2({P(-5,-24),P(5,-24),P(7,-4),P(4.4,6),P(-4.4,6),P(-7,-4)},4,3),0,1.6,.6,Coral,Shade(Coral,1.05));Cushion(M,Fl,Rounded2({P(-5,9),P(5,9),P(4.6,20),P(-4.6,20)},4,3),0,1.6,.6,Coral,Shade(Coral,1.05));for(int J=0;J<4;++J)Pillow(M,Fl,-4+J*.3,4-J*.3,-20+J*5.,-18+J*5.,1.4,2.2,.4,White);}}
    {const V Q=S.Floor(-206,Y*30,5);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I)Rod(M,Q+Rad(I*2.094,20),Q+V(0,0,84),2,Ink,4);Rod(M,Q+V(0,0,84),Q+V(0,0,112),2.4,Ink,5);Soft(M,Q+V(0,0,128),{4,20,38},Ink,FRotator::ZeroRotator,2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(-2.4,0,128),{1,17,34},0x9fdcff,FRotator::ZeroRotator,.4);}
    BenchSeat(M,S.Floor(-60,-Y*206,5),90*Y,White,Coral);Plush(M,S.Floor(-60,-Y*200,30),90*Y,1,0xe0a566);Planter(M,S.Floor(130,-Y*20,5),{150,36,32},90,White,Bloom,S.Seed,0xff9ebb);PotPlant(M,S.Floor(150,-Y*170,5),1.9,White,Palm,S.Seed+1);PotPlant(M,S.Floor(150,Y*176,5),1.7,White,Palm,S.Seed+2);if(N>1){for(double E:{-1.,1.})Rod(M,S.Floor(176,E*224,0),V(176,E*224,206),3.4,White,5);StringLights(S,V(176,-224,204),V(176,224,204),26,18);}if(N>2){IceFreezer(M,S.Floor(160,Y*96,5),0,Coral);HighTable(M,S.Floor(-150,-Y*150,5),White);}
    S.Lamp(V(-40,Y*92,150),0xfff0e0,1);
}

static constexpr double DuckSize[4]={0,1.,1.12,1.24};
void DuckPond(FSite& S)
{
    // Round pool with a white rim. The duck itself floats in the motion layer.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Pavement(S,-243,243,-243,243,0xe3ecef,0xffe3a0,2,54);S.Trace=0;S.Bulk+=V(-150,-150,0);S.Bulk+=V(150,150,60);if(!S.Done())return;
    const double R=N==1?196:206;const V O=S.Floor(20,0,3);{const FSkin Edge(M,ESurf::Tile);Lathe(M,O,{{R+16,-10,0xd9e3e6},{R+16,22,White},{R+12,27,White},{R-2,27,White},{R-6,22,0xbfe6ee},{R-6,6,0xbfe6ee}},36);}{const FSkin Water(M,ESurf::Glow);Lathe(M,O,{{R-5,14,0x2fb4d8},{R*.55,14.6,0x45c4e2},{0,15,0x5fd2ea}},36);for(int I=0;I<13;++I){const double A=I*2.4,Q=R*(.58+.33*Noise(I,1,S.Seed)),Long=.12+.16*Noise(I,2,S.Seed);TArray<FKnot,TInlineAllocator<8>> Wave;for(int J=0;J<=6;++J)Wave.Add({O+Rad(A+Long*(J/6.-.5),Q+FMath::Sin(J*1.4)*1.6,15.2),J==0||J==6?.2:1.5,0xc4f3f8});Worm(M,Wave,5,V(1,1,.4));}}Spokes(M,O,R-3,R+13,27,26,1.2,0xb9c6ca,12);{const FSkin Metal0(M,ESurf::Metal);const V Q=O+Rad(PI*.75,R+2,0);for(double E:{-9.,9.})Pipe(M,{Q+V(-10,E-9,2),Q+V(-10,E-9,44),Q+V(2,E+3,52),Q+V(12,E+13,40),Q+V(12,E+13,10)},1.8,Alu,7);}
    for(int I=0;I<12;++I)S.Blink(O+Rad(I*PI/6,R+5,30),4,I%2?0xffe08a:0x9fe8ff,I/12.);
    // Small ones follow. Rings, a bench, a photo mark.
    RubberRing(M,O+V(-140,Y*96,18),15,6,Coral,White);BenchSeat(M,S.Floor(-214,-Y*150,5),0,White,Yellow);Plush(M,S.Floor(-214,-Y*150,31),0,.9,Yellow);LitterBin(M,S.Floor(-214,-Y*214,5),0,Azure);ABoard(M,S.Floor(-226,Y*190,5),0,Yellow,11);if(N>1)for(double E:{-1.,1.}){PotPlant(M,S.Floor(212,E*206,5),1.6,White,Palm,S.Seed+int(E));}if(N>2){IceFreezer(M,S.Floor(-200,Y*224,5),0,Yellow);}
    S.Lamp(O+V(-150,0,90),0x8fe6ff,1.5);S.Lamp(O+V(0,-150,90),0x8fe6ff,1);
}
static void Duckling(Batch& M,V At,double Yaw,double Size,double Nod)
{
    const FSpot Spot(M,At,FRotator(Nod,Yaw,Nod*.7),Size);const FSkin Shell(M,ESurf::Glow);constexpr C Duck0=0xffcf2e,Bill=0xff8a2a;const bool Big=Size>.6;const int Seg=Big?32:12,Rings=Big?16:7;
    M.Oval(V(4,0,52),V(104,80,62),Duck0,Seg,Rings);Worm(M,Curve({{V(74,0,60),44,Duck0},{V(104,0,86),26,Duck0},{V(122,0,112),.6,Shade(Duck0,1.05)}},Big?4:2),Big?22:8);M.Oval(V(-52,0,154),V(62,58,58),Shade(Duck0,1.02),Seg,Rings);Worm(M,{{V(-46,0,96),46,Duck0},{V(-50,0,118),44,Duck0}},Big?28:9);
    for(double E:{-1.,1.}){Worm(M,Curve({{V(-30,E*70,66),16,0xffc21f},{V(12,E*82,66),30,0xffc21f},{V(62,E*74,76),20,0xffc21f},{V(92,E*62,92),.5,0xffd24a}},Big?4:2),Big?18:7,V(1,.42,1));Ball(M,V(-101,E*25,170),V(9,10,12),Ink,Big?18:7,Big?10:4);if(Big){Ball(M,V(-109,E*22.4,175),V(2.4,3.4,4),White,10,6);Ball(M,V(-108,E*27,166),V(1.4,1.8,2),White,8,5);for(int I=0;I<3;++I)Worm(M,Curve({{V(34+I*17,E*(84-I*3),74+I*3),.3,0xf0b01c},{V(44+I*17,E*(86-I*4),60+I*3),2,0xf0b01c},{V(36+I*17,E*(84-I*3),46+I*3),.3,0xf0b01c}},3),6);}else Spark(M,V(-109,E*22,175),3.4,White);}
    Worm(M,Curve({{V(-100,0,146),22,Bill},{V(-122,0,144),22,Bill},{V(-140,0,146),15,Shade(Bill,1.05)},{V(-150,0,149),.6,Shade(Bill,1.05)}},Big?4:2),Big?20:7,V(1,1.25,.42));if(Big){Worm(M,Curve({{V(-104,-26,143),.4,Shade(Bill,.66)},{V(-130,-22,140),1.6,Shade(Bill,.66)},{V(-147,0,143),1.6,Shade(Bill,.66)},{V(-130,22,140),1.6,Shade(Bill,.66)},{V(-104,26,143),.4,Shade(Bill,.66)}},4),6);for(double E:{-1.,1.})Ball(M,V(-131,E*7,152.6),V(3,1.6,1),Shade(Bill,.6),8,4);}
}
static constexpr double BallHalf=228;
void BallCourtLot(FSite& S)
{
    // Colour-blocked court. People walk across it, so only the hoop at the back stands up.
    Batch& M=S.M;const int N=S.Level;struct FPair {C A,B,Key;};static constexpr FPair Paint0[]={{0x2fa8b5,0x1f7f9e,0xff7a62},{0xff8a6b,0xe8654d,0xffd05a},{0x7a86d8,0x5a66bd,0xff9ebb},{0x58b98a,0x3f9a70,0xffc53d},{0xe07a4e,0xc45f3a,0x3f8fd0}};const auto& K=Paint0[S.Style];Pad(S,-243,243,-243,243,0x6b767c,ESurf::Asphalt);S.Trace=0;
    S.Bulk+=V(120,-60,0);S.Bulk+=V(220,60,120);if(!S.Done())return;
    auto Plate=[&](double X0,double X1,double Y0,double Y1,C T,double Z){const FSkin Skin0(M,ESurf::Asphalt);const int NX=FMath::Max(1,int((X1-X0)/80)),NY=FMath::Max(1,int((Y1-Y0)/80));for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){auto Q=[&](int A,int B){return S.Floor(FMath::Lerp(X0,X1,double(A)/NX),FMath::Lerp(Y0,Y1,double(B)/NY),Z);};Face(M,Q(I,J),Q(I+1,J),Q(I+1,J+1),Q(I,J+1),T);}};
    Plate(-236,236,-236,236,K.B,4.8);Plate(-216,216,-BallHalf+22,BallHalf-22,K.A,5.4);Plate(56,216,-62,62,K.Key,6);Marks(S,V(-216,-BallHalf+22,2),V(216,-BallHalf+22,2),6);Marks(S,V(-216,BallHalf-22,2),V(216,BallHalf-22,2),6);Marks(S,V(216,-206,2),V(216,206,2),6);Marks(S,V(-216,-206,2),V(-216,206,2),6);for(double E:{-62.,62.})Marks(S,V(56,E,2.4),V(216,E,2.4),5);Marks(S,V(56,-62,2.4),V(56,62,2.4),5);
    auto Curve0=[&](V Mid,double R,double A0,double A1){const FSkin Line(M,ESurf::Plastic);constexpr int Seg=18;for(int I=0;I<Seg;++I){const double A=FMath::Lerp(A0,A1,double(I)/Seg),B=FMath::Lerp(A0,A1,double(I+1)/Seg);auto Q=[&](double T,double D){const V P0=Mid+Rad(T,D);return S.Floor(P0.X,P0.Y,7.4);};Face(M,Q(A,R-2.6),Q(A,R+2.6),Q(B,R+2.6),Q(B,R-2.6),LineWhite);}};Curve0(V(56,0,0),62,PI*.5,PI*1.5);Curve0(V(196,0,0),186,PI*.56,PI*1.44);Curve0(V(-216,0,0),70,-PI*.5,PI*.5);
    {const V Star=S.Floor(-216+44,0,7.6);const FSkin Line(M,ESurf::Plastic);for(int I=0;I<5;++I){const double A=I*2*PI/5+PI;const int Q=M.Vertex(Star,V::UpVector,Yellow);M.Vertex(Star+Rad(A-PI/5,10),V::UpVector,Yellow);M.Vertex(Star+Rad(A,24),V::UpVector,Yellow);M.Vertex(Star+Rad(A+PI/5,10),V::UpVector,Yellow);M.TriangleIndex(Q,Q+1,Q+2);M.TriangleIndex(Q,Q+2,Q+3);}}
    Hoop(M,S.Floor(236,0,4),0,K.Key);BasketBall(M,S.Floor(204,90-Noise(1,2,S.Seed)*50,6));
    if(N>1){for(double E:{-1.,1.}){const V Q=S.Floor(238,E*238,0);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q,Q+V(0,0,250),4,Ink,6);Soft(M,Q+V(-14,-E*8,248),{26,30,10},Ink,FRotator(-16,E*-24,0),2);{const FSkin Shine(M,ESurf::Glow);Soft(M,Q+V(-15,-E*8,243),{22,25,3},0xf4f9ff,FRotator(-16,E*-24,0),.8);}S.Lamp(Q+V(-90,-E*90,170),0xeaf3ff,1);}}
    if(N>2)Railing(M,S.Floor(242,-226,4),S.Floor(242,-70,4),150,K.Key,3,0xb9d3dc),Railing(M,S.Floor(242,70,4),S.Floor(242,226,4),150,K.Key,3,0xb9d3dc);
}

static constexpr double JetR[3]={148,84,0};static constexpr int JetN[3]={14,8,1};
static V JetAt(int Ring,int I){return Rad((I+(Ring%2)*.5)*2*PI/FMath::Max(1,JetN[Ring]),JetR[Ring]);}
void MusicFountain(FSite& S)
{
    // Jets rise straight out of the paving. Children run through them, music plays, lamps change colour.
    Batch& M=S.M;const int N=S.Level;Pavement(S,-243,243,-243,243,0xdce3e6,0xc4d3d9,2,60);S.Trace=0;S.Bulk+=V(-120,-120,0);S.Bulk+=V(120,120,30);if(!S.Done())return;
    const V O=S.Floor(0,0,5);{const FSkin Stone0(M,ESurf::Tile);Lathe(M,O,{{186,-10,0x4a5a66},{186,3,0x56687a},{178,4,0x5f7486},{0,4.6,0x6b8294}},40);for(double R:{178.,116.,52.})Lathe(M,O+V(0,0,.8),{{R,4.3,White},{R-7,4.4,White}},40);}{const FSkin Wet(M,ESurf::Glow);Lathe(M,O+V(0,0,1.2),{{170,4,0x3f8fb0},{122,4.2,0x4a9dbe}},48);}Spokes(M,O+V(0,0,1.2),122,170,4.2,24,1,0x357f9e);Spokes(M,O,60,109,4.9,16,1,0x566977);Spokes(M,O,0,45,5,8,1,0x566977);{const FSkin Grate(M,ESurf::Metal);Lathe(M,O+V(0,0,.6),{{192,3.4,Steel},{187,3.8,Steel}},48);}Spokes(M,O+V(0,0,1),186,192,3.8,64,1.6,0x333d43);
    for(int R=0;R<3;++R)for(int I=0;I<JetN[R];++I){const V Q=O+JetAt(R,I);{const FSkin Metal0(M,ESurf::Metal);Lathe(M,Q,{{11,4,Steel},{10,6.4,Alu},{4,6.8,Alu},{3,5,Ink},{0,5,Ink}},10);}const FSkin Shine(M,ESurf::Glow);const C Lit=I%2?0x7fe6ff:0xffb3e0;Lathe(M,Q,{{9.4,6.6,Lit},{6.4,6.9,Lit}},10);}
    // Speakers shaped like notes, curved benches, planters.
    for(double E:{-1.,1.}){const V Q=S.Floor(196,E*178,5);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{17,0,Ink},{17,8,Ink},{15,10,Coral},{15,64,Coral},{11,72,Coral},{0,74,Coral}},12);for(double Z:{26.,50.}){const FSpot Cone(M,Q+V(-15,0,Z),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{9.5,0,White},{8,2,Ink},{3,.6,0x59666e},{0,1.6,0x59666e}},12);}const FSkin Shine(M,ESurf::Glow);SignIcon(M,FFace{Q+V(-2,20,82),V(0,-1,0),V(-1,0,0)},20,16,0,34,21,Yellow);}
    for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;if(I==2&&N<2)continue;const V Q=S.Floor(FMath::Cos(A)*232,FMath::Sin(A)*232,5);if(I%2)Planter(M,Q,{70,40,30},FMath::RadiansToDegrees(A)+90,White,Bloom,S.Seed+I,I==1?0xff9ebb:0xffd257);else BenchSeat(M,Q,FMath::RadiansToDegrees(A),White,Teal);}
    if(N>1)for(double E:{-1.,1.})PotPlant(M,S.Floor(-206,E*206,5),1.7,White,Palm,S.Seed+int(E));if(N>2)for(int I=0;I<16;++I)S.Blink(O+Rad(I*PI/8,182,6),4,I%2?0x9fe8ff:0xffb3e0,I/16.);
    S.Lamp(O+V(-120,0,60),0x8fe0ff,1.3);S.Lamp(O+V(0,-120,60),0xffa8dc,1);S.Lamp(O+V(0,120,60),0xffd98a,1);
}
void RailFence(FSite& S)
{
    // White tube, runs through to the next lot.
    Batch& M=S.M;const C K=S.Style==1?S.Look.Wall:S.Style==2?C(0x4a565e):C(White);S.Trace=0;if(!S.Done()){const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I)Rod(M,S.Floor(0,-186+I*124.,-6),S.Floor(0,-186+I*124.,60),3.4,Steel,5);return;}
    const FSkin Metal0(M,ESurf::Plastic);constexpr int Posts=4;for(int I=0;I<Posts;++I){const V Q=S.Floor(0,-186+I*124.,0);Lathe(M,Q,{{11,-6,Shade(K,.9)},{10,4,Shade(K,.95)},{4.6,6,K},{4.6,72,K},{6.4,74,K},{6.4,79,K},{0,82,K}},8);}
    auto Line=[&](double Z,double R,C T){TArray<V,TInlineAllocator<8>> Path;for(int I=0;I<=6;++I)Path.Add(S.Floor(0,FMath::Lerp(-249.,249.,I/6.),Z));Pipe(M,Path,R,T,6);};Line(68,4,K);Line(46,2.6,K);Line(26,2.6,K);if(S.Level>1)for(int I=0;I<3;++I)Planter(M,S.Floor(0,-124+I*124.,5),{74,26,24},90,K,Bloom,S.Seed+I,Crayons[(I+S.Seed)%7]);
}

void CivicMoving(FSite& S,double Time)
{
    Batch& M=S.M;const bool Live=Time>0;
    if(S.Kind==Duck)
    {
        const double Size=DuckSize[S.Level],Yaw=S.Side*14+(Live?FMath::Sin(Time*.23)*9:0);Duckling(M,V(24,0,18+(Live?FMath::Sin(Time*.9)*3.4:0)),Yaw,Size,Live?FMath::Sin(Time*.8)*2.2:0);
        for(int I=0;I<S.Level+1;++I){const double A=(Live?Time*.09:0)+I*.5+2.6,R=168;Duckling(M,V(20,0,16+(Live?FMath::Sin(Time*1.6+I)*1.6:0))+Rad(A,R),FMath::RadiansToDegrees(A)-90,.17,Live?FMath::Sin(Time*1.9+I)*4:0);}
        return;
    }
    // Fountain: three rings answer each other, the centre jet waits for the chorus.
    if(!Live)return;const double Beat=Time*1.15;constexpr C Tones[]={0xd3f3ff,0xbfe9ff,0xffd9ef,0xfff0c2,0xd6ffe6};const FSkin Water(M,ESurf::Glow);
    for(int R=0;R<3;++R)for(int I=0;I<JetN[R];++I)
    {
        const double Wave=R==0?.55+.45*FMath::Sin(Beat*2-I*2*PI/JetN[0]*2):R==1?.5+.5*FMath::Sin(Beat*1.4+I*PI):FMath::Pow(.5+.5*FMath::Sin(Beat*.7),2.);const double High=(R==0?66:R==1?104:206)*(.14+.86*Wave)*(1+.12*(S.Level-1));const V Q=V(0,0,11)+JetAt(R,I);const C K=Tones[(int(Beat*.5)+R+I/4)%5];const double W=R==2?6.4:4.2;
        Worm(M,{{Q,W*.55,K},{Q+V(0,0,High*.55),W*.8,K},{Q+V(0,0,High*.92),W*1.5,Mix(K,White,.4)},{Q+V(0,0,High),.5,White}},5);for(int J=0;J<(R==2?7:3);++J){const double P0=FMath::Frac(Time*1.2+J*.37+I*.21),A=J*2.4+I,D=(R==2?30:13)*P0;Spark(M,Q+V(0,0,High*(1-P0*P0))+Rad(A,D),2.6*(1-P0*.5),0xeafaff);}
    }
}
}
