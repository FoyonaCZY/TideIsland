#include "IslandBuildState.h"

// Where people live: small modern houses on six plans and balcony blocks. No signs, all life.
namespace Tide::Clay::Kit
{
constexpr C Cream=0xf4ead6,Sage=0xb9cdb4,Linen=0xe6d6bb,Dusk=0xb7c7d6;
// Homes sit back behind the shops: the same five looks with softer paint, and no light lines on the roof.
static FLook Calm(FSite& S)
{
    S.Trace=0;S.Homely=true;FLook L=S.Look;auto Soften=[](EWall Skin,C K){return Skin==EWall::Render?Mix(K,0xfbf6ec,.56):Skin==EWall::Sheet?Mix(K,0x8d989f,.4):Skin==EWall::Brick?Mix(K,0xd9a68f,.3):K;};
    L.Wall=Soften(L.Skin,L.Wall);L.Wall2=Soften(L.Skin2,L.Wall2);L.Trim=Mix(L.Trim,0x9fb2ae,.35);L.Door=Mix(L.Door,0xc9b79c,.3);S.Look=L;return L;
}

// ---------------------------------------------------------------- what people have in the garden

static void Pavers(FSite& S,V From,V To,double Size,C K=Pale)
{
    const FSkin Slab0(S.M,ESurf::Concrete);const double Len=(To-From).Size2D();const int N=FMath::Max(1,FMath::RoundToInt(Len/(Size*1.18)));const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y-From.Y,To.X-From.X));
    for(int I=0;I<N;++I){const V Q=FMath::Lerp(From,To,(I+.5)/N);Soft(S.M,S.Floor(Q.X,Q.Y,2.6),{Size*.94,Size*1.5,8},Vary(K,I,1,S.Seed,.03),FRotator(0,Yaw,0),1.6);}
}
// Four ways to get to the front door: big slabs, two rows of small ones, round stones, boards laid across.
static void Path(FSite& S,V From,V To,int Kind)
{
    Batch& M=S.M;if(Kind==0){Pavers(S,From,To,40);return;}
    const double Len=(To-From).Size2D();const V Dir=(To-From).GetSafeNormal2D(),Over(-Dir.Y,Dir.X,0);const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X));
    if(Kind==1){const FSkin Slab0(M,ESurf::Concrete);const int N=FMath::Max(2,FMath::RoundToInt(Len/25));for(int I=0;I<N;++I)for(int J=0;J<3;++J){const V Q=From+Dir*(Len*(I+.5)/N)+Over*((J-1)*24.);Soft(M,S.Floor(Q.X,Q.Y,2.2),{Len/N-1.8,22.4,8},Vary(I%2==J%2?C(0xd9cdb8):C(0xc9c3b6),I,J,S.Seed,.05),FRotator(0,Yaw,0),1.2);}return;}
    if(Kind==2){const FSkin Slab0(M,ESurf::Stone);const int N=FMath::Max(2,FMath::RoundToInt(Len/38));for(int I=0;I<N;++I){const V Q=From+Dir*(Len*(I+.5)/N)+Over*(I%2?9.:-9.);const double R=17+Noise(I,1,S.Seed)*5;Lathe(M,S.Floor(Q.X,Q.Y,-2),{{R,0,0xaab0ae},{R,7,0xb9bfbc},{R-1.6,8.4,Vary(0xc9cecb,I,2,S.Seed,.05)},{0,8.8,Vary(0xc9cecb,I,2,S.Seed,.05)}},11,V(1,1.18,1));}return;}
    const FSkin Wood0(M,ESurf::Wood,0,Over);const int N=FMath::Max(3,FMath::RoundToInt(Len/13));for(double E:{-20.,20.}){const V Q0=From+Over*E,Q1=To+Over*E;Rod(M,S.Floor(Q0.X,Q0.Y,1),S.Floor(Q1.X,Q1.Y,1),3,0x6b4a34,4);}for(int I=0;I<N;++I){const V Q=From+Dir*(Len*(I+.5)/N);Soft(M,S.Floor(Q.X,Q.Y,4.2),{Len/N-1.6,62,3.4},Vary(Decking,I,3,S.Seed,.09),FRotator(0,Yaw,0),.9);}
}
// Green box of a hedge under a coat of leaves, so that its outline is alive.
void Clipped(Batch& M,V A,V B,double High,double Thick,int Seed,C Flower)
{
    const FSkin Leaf(M,ESurf::Leaf,.05);const V Run=B-A,Dir=Run.GetSafeNormal2D(),Over(-Dir.Y,Dir.X,0);const double Len=Run.Size2D(),Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X));const C K=M.SeasonId==2?0x93a24a:M.SeasonId==3?0x7f9a86:0x84c03e;
    const int N=FMath::Max(1,FMath::RoundToInt(Len/70));for(int I=0;I<N;++I)Soft(M,FMath::Lerp(A,B,(I+.5)/N)+V(0,0,High*.5-3),{Len/N+2,Thick*.86,High*.95},Shade(K,.46),FRotator(0,Yaw,0),4);
    auto Put=[&](double U,double T,double Z,const V& Out,int I)
    {
        const double R=4.6+Noise(I,1,Seed)*2.6,Turn=Noise(I,2,Seed)*6.28;const V Side=V::CrossProduct(FMath::Abs(Out.Z)>.8?V::ForwardVector:V::UpVector,Out).GetSafeNormal(),Up=V::CrossProduct(Out,Side),L=Side*FMath::Cos(Turn)+Up*FMath::Sin(Turn),W=V::CrossProduct(L,Out);
        const V Q=A+Dir*U+Over*T+V(0,0,Z)+Out*(1.+Noise(I,3,Seed)*2.4);const C Tint=Vary(K,I,4,Seed,.17);const V Nn=(Out+V(0,0,.55)).GetSafeNormal();
        const int J=M.Vertex(Q-L*R,Nn,Shade(Tint,.82));M.Vertex(Q+W*R*.62+Out*1.4,Nn,Tint);M.Vertex(Q+L*R+Out*2.2,Nn,Shade(Tint,1.12));M.Vertex(Q-W*R*.62+Out*1.4,Nn,Tint);M.TriangleIndex(J,J+1,J+2);M.TriangleIndex(J,J+2,J+3);
    };
    const double Step=M.Detail?6.6:10.;int I=0;
    for(double U=3;U<Len-1;U+=Step)
    {
        for(double T=-Thick*.40;T<=Thick*.41;T+=Step*.95)Put(U+Noise(I,7,Seed)*4-2,T,High*.96,V::UpVector,I),++I;
        for(int E:{-1,1})for(double Z=4;Z<High-2;Z+=Step*1.1)Put(U+Noise(I,8,Seed)*4-2,E*Thick*.43,Z+Noise(I,9,Seed)*3,Over*double(E),I),++I;
    }
    for(int E:{0,1})for(double T=-Thick*.36;T<=Thick*.37;T+=Step)for(double Z=4;Z<High-2;Z+=Step*1.1)Put(E?Len:0,T,Z,Dir*(E?1.:-1.),I),++I;
    if(Flower){const int Count=int(Len/15);for(int J=0;J<Count;++J)Spark(M,A+Dir*(Len*(J+.5)/Count)+Over*((Noise(J,11,Seed)-.5)*Thick*.7)+V(0,0,High+2.6),2.5,J%4==3?C(White):Flower);}
}
static void Tuft(Batch& M,V At,double Size,int Seed,C K)        // a clump of strap leaves
{
    const FSkin Leaf(M,ESurf::Leaf,.1);for(int I=0;I<7;++I){const double A=I*2.4+Seed,R=(8+Noise(I,1,Seed)*8)*Size,H=(16+Noise(I,2,Seed)*12)*Size;const V D=Rad(A),W=Rad(A+PI*.5,1.8*Size);const C T=Vary(K,I,3,Seed,.12);const V Mid=At+D*R*.45+V(0,0,H*.8),Tip=At+D*R+V(0,0,H*.72);const V Nn=(V(0,0,1)-D*.3).GetSafeNormal();
        const int J=M.Vertex(At-W*.6,Nn,Shade(T,.7));M.Vertex(At+W*.6,Nn,Shade(T,.7));M.Vertex(Mid+W,Nn,T);M.Vertex(Mid-W,Nn,T);M.Vertex(Tip,Nn,Shade(T,1.1));for(int Turn=0;Turn<2;++Turn){const int Q[9]={0,1,2,0,2,3,3,2,4};for(int E=0;E<9;E+=3)if(Turn)M.TriangleIndex(J+Q[E],J+Q[E+2],J+Q[E+1]);else M.TriangleIndex(J+Q[E],J+Q[E+1],J+Q[E+2]);}}
}
static void FlowerBed(FSite& S,V At,double RX,double RY,int Seed)
{
    // Bed with a border of stones, clumps of green, blossoms in two colours.
    Batch& M=S.M;static constexpr C Kinds[][2]={{Coral,White},{0xb68cf0,Yellow},{0xff9ebb,White},{Yellow,0xff8a3d},{0x7fa4ff,White}};const auto& Pick=Kinds[Seed%5];
    {const FSkin Earth(M,ESurf::Soil);Lathe(M,S.Floor(At.X,At.Y,0),{{1,2,0x6a4b35},{.96,6,0x6a4b35},{.6,9,0x74543c},{0,10,0x74543c}},22,V(RX,RY,1));}
    {const FSkin Stone0(M,ESurf::Stone);const int N=int((RX+RY)*.21);for(int I=0;I<N;++I){const double A=I*2*PI/N;Soft(M,S.Floor(At.X+FMath::Cos(A)*RX,At.Y+FMath::Sin(A)*RY,4),{11.+Noise(I,1,Seed)*4,9,8.+Noise(I,2,Seed)*3},Vary(0xc3c4bb,I,3,Seed,.09),FRotator(0,FMath::RadiansToDegrees(A)+90,0),3);}}
    const int N=int(RX*RY/130);for(int I=0;I<N;++I)
    {
        const double A=I*2.4+Seed,U=FMath::Sqrt((I+.5)/N)*.84;const V Q=S.Floor(At.X+FMath::Cos(A)*RX*U,At.Y+FMath::Sin(A)*RY*U,8);
        if(I%4==0){Tuft(M,Q,1.1,Seed+I,I%8?Leafy:Fern);continue;}
        const FSkin Leaf(M,ESurf::Leaf,.08);const int Old=M.TileSeed;M.TileSeed=Seed+I;M.Oval(Q+V(0,0,4),V(9,9,8),Vary(Leafy,I,5,Seed,.12),7,4,.22);M.TileSeed=Old;for(int J=0;J<5;++J){const double B=J*2.5+I,W=.2+.7*Noise(I,J+6,Seed);Spark(M,Q+V(FMath::Cos(B)*9*W,FMath::Sin(B)*9*W,12.4-5*W*W),2.6,Pick[I%3==1]);}
    }
}
static void Vegetables(FSite& S,V At,int Rows,int Seed)
{
    // Raised beds of thick boards: cabbages, carrots, beans on canes. A watering can, a net.
    Batch& M=S.M;for(int R=0;R<Rows;++R)
    {
        const V Q=S.Floor(At.X+(R-(Rows-1)*.5)*58,At.Y,2);{const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.}){Soft(M,Q+V(E*20,0,10),{4,124,20},Vary(0xb98654,R,int(E+2),Seed,.08),FRotator::ZeroRotator,1.2);Soft(M,Q+V(0,E*60,10),{40,4,20},Vary(0xb98654,R,int(E+5),Seed,.08),FRotator::ZeroRotator,1.2);for(double F:{-1.,1.})Soft(M,Q+V(E*17,F*57,12),{6,6,26},0x8f6540,FRotator::ZeroRotator,1);}}
        {const FSkin Earth(M,ESurf::Soil);Soft(M,Q+V(0,0,16.6),{36,116,4},0x5d4230,FRotator::ZeroRotator,1);}
        const int What=(Seed+R)%4;const FSkin Leaf(M,ESurf::Leaf,.08);
        if(What==0)for(int I=0;I<5;++I)for(double E:{-9.,9.}){const V O=Q+V(E,-46+I*23.,19);const C K=I%2?C(0x9fcf6a):C(0x7fbf6f);M.Oval(O+V(0,0,3.6),V(5.4,5.4,5),Shade(K,1.12),8,4);for(int J=0;J<6;++J){const V D=Rad(J*PI/3+I),W=Rad(J*PI/3+I+PI*.5,5);Face(M,O+D*2-W*.5+V(0,0,1),O+D*8.6-W*.8+V(0,0,3.4),O+D*8.6+W*.8+V(0,0,3.4),O+D*2+W*.5+V(0,0,1),Shade(K,.76),K,K,Shade(K,.76));}}
        else if(What==1)for(int I=0;I<8;++I)for(double E:{-9.,9.}){Tuft(M,Q+V(E,-50+I*14.4,18),.52,Seed+I*3+int(E),0x7cc254);const FSkin Root(M,ESurf::Plastic);Lathe(M,Q+V(E,-50+I*14.4,17.6),{{2.6,0,0xff8a3d},{2.2,1.4,0xff8a3d},{0,1.8,0xf07a30}},7);}
        else if(What==2)
        {
            {const FSkin Cane(M,ESurf::Wood);for(int I=0;I<4;++I){const V O=Q+V(0,-45+I*30.,18);for(double E:{-1.,1.})Rod(M,O+V(E*13,0,0),O+V(-E*2,0,66),1.1,0xc9a56a,5);}Rod(M,Q+V(0,-50,80),Q+V(0,50,80),1.1,0xc9a56a,5);}
            for(int I=0;I<22;++I){const double T=Noise(I,1,Seed),Z=22+Noise(I,2,Seed)*58,E=I%2?1:-1;const V O=Q+V(E*(13-15*(Z-18)/66),-48+T*96,Z);Ball(M,O,V(6,7,5.4),Vary(0x6fb84a,I,3,Seed,.14),6,4);if(I%3==0){const FSkin Fruit(M,ESurf::Plastic);Ball(M,O+V(E*5,2,-4),V(3,3,3.2),0xf0503c,7,5);}}
        }
        else for(int I=0;I<9;++I)Tuft(M,Q+V(I%2?8.:-8.,-48+I*12.,18),.8,Seed+I,I%2?0x5fae55:0x9ccc52);
    }
    const FSkin Tin(M,ESurf::Plastic);const V W=S.Floor(At.X+(Rows*.5)*58+4,At.Y+34,2);Lathe(M,W,{{0,0,Teal},{8,0,Teal},{8.6,2,Teal},{8,15,Teal},{8,15,Shade(Teal,.6)},{0,13,Shade(Teal,.6)}},12);Rod(M,W+V(7,0,4),W+V(20,0,16),1.6,Teal,6);Lathe(M,W+V(20.5,0,15),{{1.6,0,Teal},{4,3,Teal},{0,3.6,0xcfe8e4}},8);Pipe(M,{W+V(-7,0,13),W+V(-12,0,17),W+V(-13,0,9),W+V(-8,0,4)},1.2,Shade(Teal,.85),5);
}
static void Kettle(FSite& S,V At,double Yaw,C K)
{
    // Barbecue on three legs with its lid hung at the side, a table of boards, tongs, a bag of coal.
    Batch& M=S.M;const FSpot Spot(M,S.Floor(At.X,At.Y,3),Yaw);const FSkin Shell(M,ESurf::Plastic);
    for(int I=0;I<3;++I)Rod(M,Rad(I*2.094,24),Rad(I*2.094,13,34),1.6,Alu,6);Lathe(M,V(0,0,0),{{0,30,Shade(K,.8)},{12,31,Shade(K,.8)},{21,37,K},{25,46,K},{25,49,Shade(K,1.2)},{23.4,49,Ink},{0,44,Ink}},20);
    {const FSkin Metal0(M,ESurf::Metal);for(int I=-4;I<=4;++I){const double L=FMath::Sqrt(FMath::Max(0.,23.*23-I*I*25.));Rod(M,V(I*5.,-L,48.6),V(I*5.,L,48.6),.7,Alu,3);}}
    for(int I=0;I<5;++I)Soft(M,V(-9+I%3*9.,-8+I/3*13.,50.4),{7,11,3},I%2?0x9a4a2c:0xc9713e,FRotator(0,I*25.,0),1.4);
    {const FSpot Lid(M,V(6,-28,32),FRotator(0,0,-68));Lathe(M,V::ZeroVector,{{25.4,0,Shade(K,.9)},{25,5,K},{19,14,K},{8,19,Shade(K,1.12)},{0,20,Shade(K,1.12)}},20);Pipe(M,{V(-6,0,18),V(-6,0,24),V(6,0,24),V(6,0,18)},1.4,Ink,6);}
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<4;++I)Soft(M,V(-15+I*10.,46,44),{9,34,3},Vary(Panel,I,2,3),FRotator::ZeroRotator,.8);for(double X:{-15.,15.})for(double E:{32.,60.})Rod(M,V(X,E,0),V(X,E,43),1.8,Panel,5);}
    Lathe(M,V(-6,40,45.6),{{0,0,White},{8,.4,White},{9,1.6,White},{0,1,0xeaf0ef}},12);Lathe(M,V(8,56,45.6),{{2.6,0,0xd9483b},{2.6,8,0xd9483b},{1,11,White},{0,12,White}},8);Soft(M,V(12,48,8),{16,22,20},0x8a6a4c,FRotator(0,20,0),5);
    if(S.Odds(33,.5))S.Vent(V(0,0,60),GrillSmoke,.6);
}
static void Rotary(FSite& S,V At,int Seed)
{
    // The umbrella dryer that every garden has: four arms, lines in squares, the week's washing.
    Batch& M=S.M;const FSpot Spot(M,S.Floor(At.X,At.Y,2),20+Noise(1,2,Seed)*40);const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{8,0,Concrete},{8,2,Concrete},{2,2.4,Alu},{2,96,Alu},{3,96,Ink},{3,100,Ink},{0,101,Ink}},8);
    for(int I=0;I<4;++I){Rod(M,V(0,0,70),Rad(I*PI*.5,60,104),1.6,Alu,6);Rod(M,V(0,0,92),Rad(I*PI*.5,30,87),1.1,Alu,5);}
    for(double T:{.5,.75,1.})for(int I=0;I<4;++I)Rod(M,Rad(I*PI*.5,60*T,70+34*T),Rad((I+1)*PI*.5,60*T,70+34*T),.5,White,3);
    static constexpr C Dye[]={Coral,Azure,White,Yellow,Teal,0xa98be6,0xffb6a6};for(int I=0;I<4;++I){if(Noise(I,3,Seed)<.2)continue;const double T=I%2?1.:.75;for(int J=0;J<2;++J){const V Q=FMath::Lerp(Rad(I*PI*.5,60*T,70+34*T),Rad((I+1)*PI*.5,60*T,70+34*T),.32+J*.38);Garment(M,Q,int(Noise(I,J+4,Seed)*3.99),Dye[int(Noise(I,J+6,Seed)*6.99)],45+I*90.,.92);}}
    Soft(M,V(26,-22,7),{34,24,14},0xe8d9b8,FRotator(0,30,0),3);{const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(26,-22,14),{28,18,7},Azure,FRotator(0,30,0),3.4);}
}
static void Pergola(FSite& S,V Lo,V Hi,C K,int Seed,bool Vine)
{
    // Lo.Z is the ground it stands on, Hi.Z the top of the beams. Slats lie across, a climber grows over one corner.
    Batch& M=S.M;const FSkin Wood0(M,ESurf::Wood);const double Z=Hi.Z;for(double X:{Lo.X+5,Hi.X-5})for(double Y:{Lo.Y+5,Hi.Y-5}){Soft(M,V(X,Y,(Lo.Z+Z)*.5-4),{8,8,Z-Lo.Z-8},K,FRotator::ZeroRotator,1.4);Soft(M,V(X,Y,Lo.Z+2),{12,12,5},Steel,FRotator::ZeroRotator,1);}
    for(double X:{Lo.X+5,Hi.X-5})Soft(M,V(X,(Lo.Y+Hi.Y)*.5,Z-5),{6,Hi.Y-Lo.Y+18,11},K,FRotator::ZeroRotator,1.4);
    const int N=FMath::Max(3,FMath::RoundToInt((Hi.Y-Lo.Y)/19));for(int I=0;I<=N;++I)Soft(M,V((Lo.X+Hi.X)*.5,FMath::Lerp(Lo.Y+2,Hi.Y-2,double(I)/N),Z+4),{Hi.X-Lo.X+24,3.6,8},Vary(K,I,2,Seed,.05),FRotator::ZeroRotator,1);
    if(!Vine)return;
    const V Foot(Hi.X-5,Seed%2?Lo.Y+5:Hi.Y-5,Lo.Z);const double E=Seed%2?1:-1;{Pipe(M,{Foot+V(4,E*4,0),Foot+V(6,E*3,40),Foot+V(3,E*6,90),Foot+V(-6,E*14,Z-Lo.Z+4)},2.2,0x7a5a3e,6);}
    const FSkin Leaf(M,ESurf::Leaf,.08);const int Old=M.TileSeed;M.TileSeed=Seed;for(int I=0;I<13;++I){const double U=Noise(I,1,Seed),T=Noise(I,2,Seed);M.Oval(V(Hi.X-8-U*U*(Hi.X-Lo.X)*.8,Foot.Y+E*T*(Hi.Y-Lo.Y)*.62,Z+9+Noise(I,3,Seed)*4),V(15,14,7),Vary(Leafy,I,4,Seed,.14),8,4,.24);}
    for(int I=0;I<24;++I){const double U=Noise(I,5,Seed),T=Noise(I,6,Seed);Spark(M,V(Hi.X-8-U*U*(Hi.X-Lo.X)*.8,Foot.Y+E*T*(Hi.Y-Lo.Y)*.62,Z+16.5+Noise(I,7,Seed)*3),3,Seed%3?C(0xf06ab0):C(0xb68cf0));}M.TileSeed=Old;
}
static void Shed(FSite& S,V At,double Yaw,C K,C Roof)
{
    // Garden shed of boards with a lean-to roof, a door on strap hinges, a rake outside.
    Batch& M=S.M;const FSpot Spot(M,S.Floor(At.X,At.Y,0),Yaw);const V Lo(-34,-46,2),Hi(34,46,96);{const FSkin Base(M,ESurf::Concrete);Soft(M,V(0,0,0),{76,100,8},Concrete,FRotator::ZeroRotator,1.4);}
    {
        const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);for(int D=0;D<4;++D){double Len;const FFace F=SideOf(Lo,Hi,D,&Len);const int N=FMath::RoundToInt(Len/11);for(int I=0;I<N;++I){const double Mid=(I+.5)/N,X=D<2?0:D==Left?Mid:1-Mid,Top=94+(D==Back?20.:D==Front?0.:X*20.);Pillow(M,F,Len*I/N+.4,Len*(I+1)/N-.4,0,Top,-2,1.2,.8,Vary(K,I,D,S.Seed,.08),.05);}}
    }
    {const FSkin Steel0(M,ESurf::Plastic,0,V::ForwardVector);const FSpot Lean(M,V(0,0,108),FRotator(16.2,0,0));Soft(M,V(0,0,0),{92,108,4},Shade(Roof,.8),FRotator::ZeroRotator,1);for(int I=0;I<9;++I)Lap(M,V(-45,-48+I*12.,2),V(45,-48+I*12.,2),5,3,Roof);Soft(M,V(-47,0,0),{4,110,7},Shade(Roof,.7),FRotator::ZeroRotator,1);}
    const FFace F=SideOf(Lo,Hi,Front);{const FSkin Shell(M,ESurf::Plastic);Frame(M,F,20,72,1,84,3.6,.8,3,.8,White);PlateOn(M,F,23,69,4,81,1.5,Shade(K,.72));for(int I=0;I<4;++I)Pillow(M,F,24+I*11.2,34.4+I*11.2,4,80,1.4,2.6,.6,Shade(K,1.08));for(double Z:{16.,64.})Pillow(M,F,25,54,Z,Z+3,2.4,3.6,.4,Ink);Pillow(M,F,62,65,38,48,2.4,4.6,.5,Ink);}
    const FSkin Metal0(M,ESurf::Wood);Rod(M,V(-46,-38,0),V(-37,-40,92),1.2,0xc9a56a,5);const FSkin Tin(M,ESurf::Plastic);Soft(M,V(-37,-40,92),{3,24,3},Coral,FRotator::ZeroRotator,.8);for(int I=0;I<6;++I)Rod(M,V(-37,-51+I*4.4,92),V(-40,-51+I*4.4,98),.6,Coral,3);
}
static void Sandbox(FSite& S,V At,int Seed)
{
    Batch& M=S.M;const V Q=S.Floor(At.X,At.Y,2);{const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.}){Soft(M,Q+V(E*47,0,7),{12,106,14},Vary(0xd0a468,1,int(E+2),Seed),FRotator::ZeroRotator,2);Soft(M,Q+V(0,E*47,7),{84,12,14},Vary(0xd0a468,2,int(E+2),Seed),FRotator::ZeroRotator,2);}}
    {const FSkin Sand(M,ESurf::Soil);Pillow(M,FFace{Q+V(-42,42,8),V(0,-1,0),V(0,0,1)},0,.6,0,.6,0,.1,1,0);RoundBox(M,Q+V(-42,-42,0),Q+V(42,42,9),2,2,0xe9d19c,0xf0dbab);Lathe(M,Q+V(16,-14,8),{{16,0,0xe9d19c},{10,8,0xf0dbab},{9,13,0xf0dbab},{0,14,0xf0dbab}},10);Lathe(M,Q+V(16,-14,21),{{6,0,0xf0dbab},{5,8,0xf0dbab},{0,9,0xf0dbab}},8);}
    const FSkin Toy(M,ESurf::Plastic);Lathe(M,Q+V(-18,16,8),{{0,0,Coral},{7,0,Coral},{9,13,Coral},{9,13,Shade(Coral,.6)},{0,10,0xe9d19c}},12);Pipe(M,{Q+V(-27,16,21),Q+V(-25,16,29),Q+V(-11,16,29),Q+V(-9,16,21)},.8,White,4);Rod(M,Q+V(-4,-22,9),Q+V(14,-34,13),1.2,Yellow,5);Soft(M,Q+V(-8,-19,9.6),{12,9,2},Yellow,FRotator(0,-34,0),1);
    {const FSpot Truck0(M,Q+V(20,24,9),40);Soft(M,V(0,0,9),{26,14,6},Yellow,FRotator::ZeroRotator,1.6);Soft(M,V(-9,0,15),{9,13,9},Azure,FRotator::ZeroRotator,1.8);for(double X:{-8.,8.})for(double E:{-7.,7.}){const FSpot Roll(M,V(X,E,4),FRotator(0,0,90));Lathe(M,V(0,0,-1.6),{{0,0,Ink},{4,0,Ink},{4,3.2,Ink},{0,3.2,Alu}},9);}}
}
static void Hammock(FSite& S,V At,double Yaw,C K,C K2)
{
    Batch& M=S.M;const FSpot Spot(M,S.Floor(At.X,At.Y,2),Yaw);{const FSkin Wood0(M,ESurf::Wood);for(double E:{-1.,1.}){Pipe(M,{V(0,E*30,4),V(0,E*62,6),V(0,E*82,24),V(0,E*92,58)},4,0xb07a4a,7,3);Soft(M,V(0,E*34,3),{64,8,6},0xa06d40,FRotator::ZeroRotator,1.6);}Rod(M,V(0,-34,5),V(0,34,5),4,0xb07a4a,7);}
    const FSkin Cloth0(M,ESurf::Cloth);constexpr int N=10;auto On=[&](double T,double U){const double Q=2*T-1;return V(U*(17-9*Q*Q),Q*70,24+28*Q*Q+U*U*5);};for(int I=0;I<N;++I){const double T0=double(I)/N,T1=double(I+1)/N;for(int J=0;J<4;++J){const double U0=J*.5-1,U1=J*.5-.5;const C T=I%2?K2:K;Face(M,On(T0,U0),On(T0,U1),On(T1,U1),On(T1,U0),T);Face(M,On(T1,U0)-V(0,0,1),On(T1,U1)-V(0,0,1),On(T0,U1)-V(0,0,1),On(T0,U0)-V(0,0,1),Shade(T,.7));}}
    for(double E:{-1.,1.})for(int J=0;J<5;++J)Rod(M,On(E<0?0:1,J*.5-1),V(0,E*91,56),.6,0xe9dcc0,3);Soft(M,On(.84,0)+V(0,0,5),{24,13,6},White,FRotator(0,0,14),2.6);
}
static void Trampoline(FSite& S,V At,int Seed)
{
    Batch& M=S.M;const V Q=S.Floor(At.X,At.Y,2);const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q+V(0,0,32),{{0,3,Ink},{47,4,Ink},{47,4,0x59646b},{50,4.4,0x59646b},{50,3,Azure},{52,6.4,Azure},{59,6.4,Azure},{61,4,Azure},{61,0,Shade(Azure,.8)},{50,-1,Shade(Azure,.6)}},24);
    for(int I=0;I<24;++I){const V D=Rad(I*PI/12);Rod(M,Q+D*46.6+V(0,0,36.2),Q+D*51+V(0,0,37.4),.6,Alu,3);}
    for(int I=0;I<4;++I){const double A=I*PI*.5+.4;Pipe(M,{Q+Rad(A-.26,57,33),Q+Rad(A-.22,58,3),Q+Rad(A+.22,58,3),Q+Rad(A+.26,57,33)},1.8,Alu,6);}
    for(int I=0;I<5;++I)Lathe(M,Q+Rad(I*2*PI/5+.7,60,30),{{1.6,0,0xe8edf0},{1.6,84,0xe8edf0},{2.6,85,Yellow},{0,88,Yellow}},6);Plush(M,Q+V(-4,6,36.4),20,.8,Seed%2?0xe0a566:0xd9c7b0);
}
static void Paddling(FSite& S,V At,double Y)
{
    Batch& M=S.M;const V Q=S.Floor(At.X,At.Y,2);{const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I){TArray<V,TInlineAllocator<28>> Ring;for(int J=0;J<=24;++J)Ring.Add(Q+Rad(J*PI/12,50+I*1.2,6+I*9.));Pipe(M,Ring,5.6,I==1?C(White):C(Azure),8);}}
    {const FSkin Water(M,ESurf::Glow);Lathe(M,Q,{{47,20,0x5fd0e6},{30,20.4,0x7fdcee},{0,20.2,0x74d6ea}},22);}RubberRing(M,Q+V(12,8,21),11,4.4,Coral,White);const FSkin Toy(M,ESurf::Plastic);Ball(M,Q+V(-18,-12,24),V(6.6,6.6,6.6),Yellow,10,7);
    {const V D=Q+V(-14,18,22);Ball(M,D,V(6,4.4,4),Yellow,8,5);Ball(M,D+V(-4.4,0,5.4),V(3,3,3),Yellow,8,5);Soft(M,D+V(-7.8,0,5),{3,2.4,1.4},0xff8a3d,FRotator::ZeroRotator,.5);}(void)Y;
}
// One thing out of ten for a free corner of about a metre and a bit each way.
static void Corner0(FSite& S,V At,double Yaw,int What)
{
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const C Seat=L.Door==White?Teal:L.Door;
    switch(What)
    {
    case 0:Paddling(S,At,Y);break;
    case 1:TableSet(M,S.Floor(At.X,At.Y,4),30,White,Seat,3,3);Parasol(M,S.Floor(At.X+6,At.Y+8,4),76,176,Linen,Cream);break;
    case 2:Vegetables(S,At,2,S.Seed);break;
    case 3:Trampoline(S,At,S.Seed);break;
    case 4:Kettle(S,At+V(22,0,0),Yaw,S.Odds(41,.5)?Coral:Ink);CampChair(M,S.Floor(At.X-42,At.Y-34,2),160,Teal);CampChair(M,S.Floor(At.X-46,At.Y+36,2),200,Yellow);break;
    case 5:Rotary(S,At,S.Seed);break;
    case 6:FlowerBed(S,At,58,50,S.Seed);break;
    case 7:Hammock(S,At,Yaw+24,Mix(Seat,White,.15),White);break;
    case 8:Sandbox(S,At,S.Seed);break;
    default:FlowerBed(S,At+V(0,-20,0),44,34,S.Seed+2);BenchSeat(M,S.Floor(At.X+38,At.Y+36,2),0,Panel);break;
    }
}
// The edge towards the street, with a gap for the path: hedge, pickets, a low wall with planting, or only clumps of grass.
static void Border(FSite& S,double A0,double A1,int Kind,double X=-228)
{
    if(A1<A0)Swap(A0,A1);if(A1-A0<24)return;Batch& M=S.M;const int Seed=S.Seed+int(A0);const V A=S.Floor(X,A0,0),B=S.Floor(X,A1,0);
    switch(Kind)
    {
    case 0:Clipped(M,A,B,30,24,Seed,S.Odds(43,.4)?C(0xff9ebb):C(0));break;
    case 1:PicketFence(M,A,B,44,White);for(int I=0;I<int((A1-A0)/52);++I)Tuft(M,S.Floor(X+17,A0+26+I*52.,1),1.2,Seed+I,I%2?Fern:0x9ccc52);break;
    case 2:
    {
        const FSkin Coat(M,ESurf::Paint);Soft(M,(A+B)*.5+V(0,0,8),{13,A1-A0,36},S.Look.Skin==EWall::Render?Shade(S.Look.Wall,.97):C(0xe6e2d8),FRotator::ZeroRotator,2);const FSkin Stone0(M,ESurf::Concrete);const int N=FMath::Max(1,FMath::RoundToInt((A1-A0)/58));for(int I=0;I<N;++I)Soft(M,FMath::Lerp(A,B,(I+.5)/N)+V(0,0,28),{19,(A1-A0)/N-1,5},Vary(0xd3d5d1,I,1,Seed,.03),FRotator::ZeroRotator,1.4);
        Clipped(M,A+V(20,6,0),B+V(20,-6,0),24,18,Seed+3,C(0xffffff));break;
    }
    default:for(int I=0;I<int((A1-A0)/24);++I){const double T=A0+12+I*24.;Tuft(M,S.Floor(X+(Noise(I,1,Seed)-.5)*14,T,0),1.3+Noise(I,2,Seed)*.5,Seed+I,I%3==0?C(0xc9b45c):I%3==1?Leafy:Fern);}break;
    }
}
// Everything at a front door: step, mat, canopy, light, letter box, path to the street.
static void Entrance(FSite& S,const FFace& Fr,double Door,double Floor0,int Way,double Hood=40)
{
    Batch& M=S.M;const FLook& L=S.Look;const double X=Fr.O.X,Y=S.Side;
    if(Hood>0){Canopy(S,V(X-Hood,Door-48,Floor0+156),V(X+3,Door+48,Floor0+165),L.Trim,L.Rim,5,LampWarm);const FSkin Iron(M,ESurf::Metal);for(double E:{-40.,40.})Rod(M,V(X-Hood+6,Door+E,Floor0+165),V(X-1,Door+E,Floor0+186),1.2,Steel,5);}
    Steps(S,FFace{Fr.At(Fr.Map(Door),0),Fr.U,Fr.N},0,88,1,Floor0-1,30,Concrete);
    {const FSkin Rug(M,ESurf::Cloth);const C Mat=L.Door==White?Teal:L.Door;Soft(M,V(X-16,Door,Floor0+1),{22,48,2.4},Shade(Mat,.8),FRotator::ZeroRotator,1);Soft(M,V(X-16,Door,Floor0+1.6),{17,42,2.4},Mat,FRotator::ZeroRotator,1);}
    {const FSkin Shoe(M,ESurf::Plastic);for(int I=0;I<2;++I)Soft(M,V(X-10-I*1.5,Door+38+I*8.,Floor0+2.6),{17,6.4,5},S.Odds(21,.5)?Coral:Azure,FRotator(0,8.-I*14,0),2.2);}                       // left outside, as one does
    Path(S,V(X-38,Door,0),V(-243,Door,0),Way);Mailbox(M,S.Floor(-224,Door+Y*48,0),0,L.Door==White?Coral:L.Door);
    if(S.Odds(22,.6))PotPlant(M,V(X-13,Door-54,Floor0-2),.82,White,S.Odds(23,.5)?Palm:Blades,S.Seed+5);DoorLamp(S,Fr,Fr.Map(Door)-46,118,Ink);S.Lamp(V(X-34,Door,Floor0+110),LampWarm,.8);
}
static void Drive(FSite& S,double X1,double Mid,bool Car0)
{
    // Two concrete tracks with grass between them, a drain at the end, a car on it.
    Batch& M=S.M;for(double E:{-27.,27.})Pad(S,-243,X1,Mid+E-15,Mid+E+15,Kerb,ESurf::Concrete);Pad(S,X1-40,X1,Mid-46,Mid+46,Kerb,ESurf::Concrete);
    if(Car0){Car(M,S.Floor(-134,Mid,5),0,S.Odds(11,.5)?White:S.Odds(12,.5)?Dusk:Sage,S.Odds(13,.3)?1:0);Charger(M,S.Floor(X1-10,Mid+S.Side*34,4),0,Teal);}
    else if(S.Odds(9,.5))EBike(M,S.Floor(-120,Mid,5),12,Teal);else Scooter(M,S.Floor(-120,Mid,5),10,Coral);
}
static void RoofKit(FSite& S,V Lo,V Hi,int Salt)                // what a private roof carries: panels, hot water, a pipe or two. Lo.Z is the deck
{
    Batch& M=S.M;const double Y=S.Side,W=Hi.Y-Lo.Y,D=Hi.X-Lo.X,Mid=(Lo.Y+Hi.Y)*.5;if(W<110||D<80)return;
    if(S.Odds(Salt,.5)){SolarPanel(M,V(Hi.X-54,Mid+Y*W*.18,Lo.Z),92,66,0);WaterTank(M,V(Hi.X-40,Mid-Y*(W*.5-44),Lo.Z),.60);}
    else {SunHeater(M,V(Hi.X-56,Mid+Y*W*.16,Lo.Z),0,.92);if(W>190)SolarPanel(M,V(Hi.X-54,Mid-Y*W*.28,Lo.Z),72,62,0);}
    if(D>140)VentStack(M,V(Lo.X+42,Mid+Y*(W*.5-38),Lo.Z),2,S.Seed+Salt);
}

// ---------------------------------------------------------------- the plans. Y counts from the middle towards the side where the drive is

namespace
{
struct FHome
{
    FSite& S;Batch& M;const FLook L;const double Y;const int N;const ESide Far,Near;double Top=0;
    FHome(FSite& Site):S(Site),M(Site.M),L(Calm(Site)),Y(Site.Side),N(Site.Level),Far(Site.Side>0?Right:Left),Near(Site.Side>0?Left:Right){}
    V Lo(double X0,double A0,double A1,double Z) const {return V(X0,FMath::Min(Y*A0,Y*A1),Z);}
    V Hi(double X1,double A0,double A1,double Z) const {return V(X1,FMath::Max(Y*A0,Y*A1),Z);}
    FMass Mass(double X0,double X1,double A0,double A1,double Z0,double Z1,bool Second=false) const {return FMass(Lo(X0,A0,A1,Z0),Hi(X1,A0,A1,Z1),Second?L.Skin2:L.Skin,Second?L.Wall2:L.Wall,L.Frame);}
    void Roof(const FMass& Q,double Rim) const {Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),Q.Hi,Rim,Q.Paint,L.Rim,0xd0d4d3);}
    C Rail() const {return L.Frame==White?Steel:L.Frame;}
    int Dress(int I) const {const double R=S.R(60+I);return L.Skin==EWall::Render||L.Skin==EWall::Brick?(R<.34?Shuttered:R<.62?Flowered:R<.74?Cosy:Hooded):R<.5?Flowered:Hooded;}
};
void TwoBoxes(FHome& H)
{
    // Two shifted boxes: the upper one shelters the door, the lower one carries the terrace.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=10,G=182;
    const double Up=N==1?128:136,X0=-44,X1=N>1?196:176,W=N>1?172:142,Sx=S.Odds(31,.5)?-26:-14,Second=N>2?Up*2-14:Up,Low1=N>1?W-40:W-62,High0=-W*.28;S.Reach(G+Second);
    Footing(S,H.Lo(X0,-W,Low1,F),H.Hi(X1,-W,Low1,F),8);const double Door=Y*(W-96);
    FMass A=H.Mass(X0,X1,-W,Low1,F,G);A.Holes[Front].Add({Y*(-W+74),6,112,130,EHole::Slide});A.Holes[Front].Add({Door,0,66,146,EHole::Door,L.Door});if(N>1)A.Holes[Front].Add({Y*-8,52,72,74,EHole::Window,0,1.e9,Flowered});
    A.Holes[H.Near].Add({X0+72,52,74,70,EHole::Window,0,1.e9,H.Dress(1)});A.Holes[H.Near].Add({X1-46,66,48,48});A.Holes[H.Far].Add({X0+76,52,78,70});A.Holes[H.Far].Add({X1-52,62,56,56});A.Holes[Back].Add({Y*(-W+80),0,100,136,EHole::Slide});A.Holes[Back].Add({Y*(W-110),62,60,56});Raise(S,A);H.Roof(A,6);
    const double B0=X0+Sx,B1=X1-(Sx<-20?44:10);FMass B=H.Mass(B0,B1,High0,W,G,G+Up,true);
    if(S.Done()||S.Grow>.5)
    {
        const double Mid=(B.Lo.Y+B.Hi.Y)*.5,Wide=B.Hi.Y-B.Lo.Y;const bool Tall=S.Odds(32,.5);B.Holes[Front].Add({Mid-Y*Wide*.02,Tall?10.:34.,Wide*.5,Tall?102.:76.,Tall?EHole::Slide:EHole::Window,0,1.e9,Tall?Plain:Flowered});if(Wide>220)B.Holes[Front].Add({Mid+Y*Wide*.38,40,38,62});
        B.Holes[H.Far].Add({B0+62,42,62,66,EHole::Window,0,1.e9,H.Dress(2)});B.Holes[H.Far].Add({B1-44,42,44,60});B.Holes[H.Near].Add({B0+62,42,66,66});B.Holes[H.Near].Add({B1-46,42,46,60});B.Holes[Back].Add({Mid-46,44,60,60});B.Holes[Back].Add({Mid+46,44,60,60});Raise(S,B);H.Roof(B,N>2?6:15);
    }
    H.Top=G+Up;FMass T=B;
    if(N>2){T=H.Mass(B0+64,B1,-W*.02,W,G+Up,G+Second);T.Holes[Front].Add({(T.Lo.Y+T.Hi.Y)*.5,8,110,96,EHole::Slide});for(int D:{Left,Right})T.Holes[D].Add({(T.Lo.X+T.Hi.X)*.5,40,60,52});Raise(S,T);H.Roof(T,13);H.Top=G+Second;}
    if(!S.Done())return;
    // Slim posts where the upper box hangs over the garden.
    for(double X:{B0+12,B1-20}){const FSkin Metal0(M,ESurf::Plastic);Soft(M,V(X,Y*(W-10),G*.5),{8,8,G},L.Frame,FRotator::ZeroRotator,1.4);Soft(M,V(X,Y*(W-10),G-3),{14,14,4},Steel,FRotator::ZeroRotator,1);Soft(M,S.Floor(X,Y*(W-10),4),{20,20,10},Concrete,FRotator::ZeroRotator,2);}
    const V Q0=H.Lo(X0+8,-W+8,High0-6,G-5),Q1=H.Hi(X1-8,-W+8,High0-6,G-5);Terrace(S,Q0,Q1,1|(1<<H.Near)|2,H.Rail(),1,Cream,Cream);if(S.Odds(3,.75))Laundry(M,V(X1-70,Q0.Y+12,G),V(X1-70,Q1.Y-8,G),88,S.Seed);PotPlant(M,V(X0+26,Y>0?Q0.Y+20:Q1.Y-20,G),1.05,White,Palm,S.Seed);PotPlant(M,V(X0+28,Y>0?Q1.Y-18:Q0.Y+18,G),.9,L.Door,Blades,S.Seed+1);
    if(N>2){Terrace(S,H.Lo(B0+8,High0+8,W-8,G+Up-5),H.Hi(B0+60,High0+8,W-8,G+Up-5),1|4|8,H.Rail(),1,Linen,Linen);StringLights(S,V(B0+12,B.Lo.Y+12,G+Up+80),V(B0+12,B.Hi.Y-12,G+Up+80),12,9);}
    RoofKit(S,V(T.Lo.X,T.Lo.Y,H.Top-15),V(T.Hi.X,T.Hi.Y,0),51);AirCon(M,SideOf(A.Lo,A.Hi,H.Near),Y>0?150:80,110);Downpipe(M,SideOf(A.Lo,A.Hi,Back),30,G-F-8,L.Rim);
    Entrance(S,SideOf(A.Lo,A.Hi,Front),Door,F,S.Pick(24,4));Drive(S,-20,Y*(W+36),N>1);Border(S,Y*-226,Door-Y*66,S.Pick(25,4));Corner0(S,V(-138,Y*(-W*.68),0),90-Y*30,S.Pick(7,10));
    if(S.Odds(14,.5))Cat(M,V(B0+24,Y*(W-26),G+Up+5),30,S.Odds(15,.5)?0xe6a04c:0x5a6067,true);SortBins(M,S.Floor(118,Y*(W+44),2),90*Y,2);S.Lamp(V(X0-20,Y*(-W*.6),120),LampWarm,.5);
}
void PatioHouse(FHome& H)
{
    // An L of two wings round a deck that the kitchen and the living room open on to.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=10,G=172;const double X0=32,X1=198,W=196,A0=62,Wing=-172,Low=G-16,Up=N>1?130:0;S.Reach(G+Up);
    Footing(S,H.Lo(X0,-W,W,F),H.Hi(X1,-W,W,F),7);Footing(S,H.Lo(Wing,A0,W,F),H.Hi(X0+4,A0,W,F),7);const double Door=Y*(W-46);
    FMass R=H.Mass(X0,X1,-W,W,F,G,true);R.Holes[Front].Add({Y*-72,0,206,136,EHole::Slide});for(double A:{-118.,0.,118.})R.Holes[Back].Add({Y*A,58,72,58,EHole::Window,0,1.e9,A==0?int(Flowered):0});R.Holes[H.Near].Add({X0+84,54,86,66,EHole::Window,0,1.e9,H.Dress(1)});R.Holes[H.Far].Add({X1-60,54,70,60});Raise(S,R);H.Roof(R,N>1?8:15);
    FMass Q=H.Mass(Wing,X0-1,A0,W,F,Low);Q.Skip=1<<Back;Q.Holes[Front].Add({Door,0,66,142,EHole::Door,L.Door});Q.Holes[Front].Add({Y*(A0+34),18,34,112});Q.Holes[H.Near].Add({-74,0,132,132,EHole::Slide});Q.Holes[H.Far].Add({Wing+58,54,66,62,EHole::Window,0,1.e9,H.Dress(2)});Q.Holes[H.Far].Add({-30,54,66,62});Raise(S,Q);H.Roof(Q,N>2?6:14);
    H.Top=G;FMass B=R;
    if(N>1)
    {
        const double C0=N>2?-W+70:20;B=H.Mass(X0-14,X1-6,C0,W-6,G,G+Up);const double Mid=(B.Lo.Y+B.Hi.Y)*.5,Wide=B.Hi.Y-B.Lo.Y;B.Holes[Front].Add({Mid-Y*Wide*.2,8,Wide*.42,100,EHole::Slide});B.Holes[Front].Add({Mid+Y*Wide*.27,38,60,68,EHole::Window,0,1.e9,H.Dress(3)});for(int D:{Left,Right})B.Holes[D].Add({(X0+X1)*.5,40,74,64,EHole::Window,0,1.e9,Hooded});for(double E:{-.25,.25})B.Holes[Back].Add({Mid+Wide*E,42,62,60});
        if(S.Done()||S.Grow>.5)Raise(S,B);H.Roof(B,15);H.Top=G+Up;
    }
    if(!S.Done())return;
    // The deck, a pergola over half of it, a table for the family.
    const V D0=H.Lo(-116,-W+4,A0-6,3),D1=H.Hi(X0-6,-W+4,A0-6,F+1);Deck(S,D0,D1,Decking,true);Pergola(S,H.Lo(-58,-W+10,A0-34,F+1),H.Hi(X0-4,-W+10,A0-34,F+150),Panel,S.Seed,true);{const FSpot Lift(M,V(0,0,F-3));TableSet(M,V(-14,Y*-96,4),12,White,L.Door==White?Teal:L.Door,4,3);}
    Lounger(M,V(-78,Y*-30,F+1),86*Y,Mix(L.Door,White,.2));Planter(M,V(-98,Y*(-W+48),F+1),{84,26,28},90,White,Bloom,S.Seed,Coral);PotPlant(M,V(-20,Y*(A0-26),F+1),1.1,0xc9785a,Palm,S.Seed+2);StringLights(S,V(-54,Y*(-W+14),F+142),V(-54,Y*(A0-38),F+142),6,8);
    if(N>2){Terrace(S,H.Lo(Wing+8,A0+8,W-8,Low-5),H.Hi(X0-16,A0+8,W-8,Low-5),1|(1<<H.Near)|(1<<H.Far),H.Rail(),2,Sage,Cream);Pool(M,S.Floor(-186,Y*-116,-2)-V(38,68,0),S.Floor(-186,Y*-116,14)+V(38,68,0),12);}
    else {RoofKit(S,V(Wing,Q.Lo.Y,Low-14),V(X0,Q.Hi.Y,0),53);if(N>1)FlowerBed(S,V(-172,Y*-126,0),30,72,S.Seed);else Corner0(S,V(-178,Y*-126,0),90,S.Odds(26,.5)?5:8);}
    RoofKit(S,V(B.Lo.X,B.Lo.Y,H.Top-15),V(B.Hi.X,B.Hi.Y,0),52);AirCon(M,SideOf(R.Lo,R.Hi,H.Far),Y>0?110:56,96);Downpipe(M,SideOf(R.Lo,R.Hi,H.Near),Y>0?150:16,G-F-8,L.Rim);
    Entrance(S,SideOf(Q.Lo,Q.Hi,Front),Door,F,S.Pick(24,4),34);Border(S,Y*-226,Door-Y*(N>2?64:132),N>2?2:S.Pick(25,4),-234);if(N<3){if(N>1)Scooter(M,S.Floor(-190,Door-Y*96,3),6,Mint);else EBike(M,S.Floor(-190,Door-Y*96,3),6,Teal);}SortBins(M,S.Floor(-40,Y*(W+28),2),90*Y,2);S.Lamp(V(-40,Y*-80,130),LampWarm,.7);
}
void LongHouse(FHome& H)
{
    // One room deep, seven wide, under a ribbed roof that comes down over a veranda. People live on the veranda.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=22,G=170,Rise0=52;const double X0=14,X1=184,W=208,Px=-92;const C Roof=L.Skin==EWall::Render?Mix(L.Trim,0x7f9aa0,.25):Mix(L.Wall2,0x59686f,.4);S.Reach(G+(N>1?74:Rise0));
    Footing(S,H.Lo(X0,-W,W,F),H.Hi(X1,-W,W,F),6);const double Door=Y*34;
    FMass Q=H.Mass(X0,X1,-W,W,F,G);Q.Gable=Rise0*(X1-X0)/(X1-X0+36);Q.Holes[Front].Add({Door,0,64,134,EHole::Door,L.Door});Q.Holes[Front].Add({Y*-66,0,104,128,EHole::Slide});Q.Holes[Front].Add({Y*-160,44,60,68,EHole::Window,0,1.e9,Shuttered});Q.Holes[Front].Add({Y*132,44,72,68,EHole::Window,0,1.e9,Shuttered});
    for(int D:{Left,Right}){Q.Holes[D].Add({(X0+X1)*.5,46,76,66,EHole::Window,0,1.e9,H.Dress(D)});}for(double A:{-140.,-20.})Q.Holes[Back].Add({Y*A,46,70,62});Q.Holes[Back].Add({Y*112,0,64,134,EHole::Door,L.Frame});Raise(S,Q);SheetRoof(S,V((X0+X1)*.5,0,G),W*2+26,X1-X0+36,Rise0,Roof,L.Rim);
    H.Top=G+Rise0;if(N>1)
    {
        // A box pushed up through the roof: study on level two, the whole length on level three.
        const double C0=N>2?-128:-20,C1=N>2?128:118;FMass B=H.Mass(X0+18,X1-22,C0,C1,G+14,G+142,true);const double Mid=(B.Lo.Y+B.Hi.Y)*.5,Wide=B.Hi.Y-B.Lo.Y;if(N>2){for(double E:{-.24,.24})B.Holes[Front].Add({Mid+Wide*E,48,84,62,EHole::Window,0,1.e9,Hooded});}else B.Holes[Front].Add({Mid,48,96,62,EHole::Window,0,1.e9,Flowered});for(int D:{Left,Right})B.Holes[D].Add({(X0+X1)*.5,52,58,50});B.Holes[Back].Add({Mid,50,80,56});
        if(S.Done()||S.Grow>.5)Raise(S,B);H.Roof(B,14);H.Top=G+142;if(S.Done())RoofKit(S,V(B.Lo.X,B.Lo.Y,H.Top-14),V(B.Hi.X,B.Hi.Y,0),54);
    }
    if(!S.Done())return;
    Deck(S,H.Lo(Px,-W,W,3),H.Hi(X0-7,-W,W,F),Decking,true);const FFace Fr=SideOf(Q.Lo,Q.Hi,Front);
    {
        // Lean-to on six posts.
        const V A=H.Lo(Px-14,-W-8,W+8,G-24),B=H.Hi(Px-14,-W-8,W+8,G-24);Slope(S,B,A,V(X0-Px+10,0,26),Shade(Roof,1.04));Gutter(M,V(Px-15,B.Y-2,G-25),V(Px-15,A.Y+2,G-25),L.Rim);
        const FSkin Wood0(M,ESurf::Plastic);const C Post=L.Rim==White?White:L.Frame;Soft(M,V(Px+6,0,G-33),{8,W*2-4,13},Post,FRotator::ZeroRotator,1.6);const double At[6]={-W+8,-122,-44,-8,76,W-8};for(double A1:At){Soft(M,V(Px+6,Y*A1,(F+G-38)*.5),{8,8,G-38-F},Post,FRotator::ZeroRotator,1.4);Soft(M,V(Px+6,Y*A1,F+3),{13,13,6},Shade(Post,.86),FRotator::ZeroRotator,1.4);for(double E:{-1.,1.})Rod(M,V(Px+6,Y*A1+E*3,G-58),V(Px+6,Y*A1+E*18,G-39),2,Post,5);}
        for(const P& Q2:{P(-W+8,-122),P(-122,-44),P(76,W-8)})Railing(M,V(Px+6,Y*Q2.X,F),V(Px+6,Y*Q2.Y,F),42,Post,FMath::Max(1,int(FMath::Abs(Q2.Y-Q2.X)/64)));for(double E:{-1.,1.})Railing(M,V(Px+10,E*(W-4),F),V(X0-12,E*(W-4),F),42,Post,1);
    }
    Steps(S,FFace{V(Px,Door,F),V(0,-1,0),V(-1,0,0)},0,82,2,10,24,Concrete);Path(S,V(Px-52,Door,0),V(-243,Door,0),S.Pick(24,4));Mailbox(M,S.Floor(-224,Door+Y*48,0),0,L.Door==White?Coral:L.Door);DoorLamp(S,Fr,Fr.Map(Door)-46,112,Ink);{const FSkin Rug(M,ESurf::Cloth);Soft(M,V(X0-26,Door,F+1),{24,50,2.6},L.Door==White?Teal:L.Door,FRotator::ZeroRotator,1);}
    {const FSpot Up0(M,V(0,0,F-3));{const FSpot Small(M,V(-40,Y*150,3),90,.8);BenchSeat(M,V::ZeroVector,-90,Panel);}CafeTable(M,V(-44,Y*-150,3),White,2);CafeChair(M,V(-44,Y*-104,3),90*Y,Teal);CafeChair(M,V(-44,Y*-190,3),-90*Y,Coral);PotPlant(M,V(-70,Y*92,3),1,0xc9785a,Blades,S.Seed);PotPlant(M,V(-8,Y*84,3),.8,White,Bloom,S.Seed+1);}SurfBoard(M,V(X0-9,Y*188,F+2),132,FRotator(-4,0,0),Yellow,White);
    StringLights(S,V(Px+6,Y*(-W+12),G-42),V(Px+6,Y*(W-12),G-42),9,14);AirCon(M,SideOf(Q.Lo,Q.Hi,H.Far),Y>0?34:136,84);
    Corner0(S,V(-168,Y*-142,0),90,S.Pick(7,10));if(N>1)Drive(S,-104,Y*170,true);else Corner0(S,V(-172,Y*160,0),-90,S.Odds(27,.5)?5:2);Border(S,Y*-226,Door-Y*66,S.Pick(25,4),-236);if(N<2)Border(S,Door+Y*76,Y*226,S.Pick(25,4),-236);SortBins(M,S.Floor(212,Y*150,2),0,2);
    S.Lamp(V(-40,Y*-90,120),LampWarm,.8);S.Lamp(V(-50,Door,120),LampWarm,.6);
}
void TowerHouse(FHome& H)
{
    // A narrow house that goes up instead of sideways: three floors, a balcony, boxes that look out, and the garden beside it.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=10,G=158,Up=118;const double X0=-66,X1=N>1?192:150,A0=34,A1=196,Deep=X1-X0;const int Floors=N>1?3:2;H.Top=G+Up*(Floors-1);S.Reach(H.Top+(N>2?104:62));
    Footing(S,H.Lo(X0,A0,A1,F),H.Hi(X1,A0,A1,F),7);const double Mid=Y*(A0+A1)*.5,Door=Y*(A1-46);
    FMass Q=H.Mass(X0,X1,A0,A1,F,G);Q.Holes[Front].Add({Door,0,64,138,EHole::Door,L.Door});Q.Holes[Front].Add({Y*(A0+44),14,58,112});Q.Holes[H.Near].Add({X0+Deep*.62,0,130,130,EHole::Slide});Q.Holes[H.Near].Add({X0+44,50,46,62});Q.Holes[H.Far].Add({X0+Deep*.5,72,120,38});Q.Holes[Back].Add({Mid,50,80,62});Raise(S,Q);
    const double Out=26;FMass B=Q;
    for(int I=1;I<Floors;++I)if(S.Done()||S.Grow>.3*I)
    {
        // Every floor steps a little: out over the door, back for the balcony.
        const double Z=G+(I-1)*Up,C0=I%2?X0-Out:X0+34;B=H.Mass(C0,X1-(I==2?6:0),A0,A1,Z,Z+Up,I%2==1);if(I%2)B.Holes[Front].Add({Mid,34,96,64,EHole::Window,0,1.e9,Flowered});else B.Holes[Front].Add({Mid,6,104,98,EHole::Slide});B.Holes[H.Near].Add({C0+58,38,56,62,EHole::Window,0,1.e9,H.Dress(I)});B.Holes[H.Near].Add({X1-60,38,72,62});B.Holes[H.Far].Add({C0+70,40,60,54});B.Holes[Back].Add({Mid,40,76,56,EHole::Window,0,1.e9,H.Dress(I+2)});Raise(S,B);
    }
    H.Roof(B,N>2?20:15);
    // The stair comes out on the roof in a small box with a round window's worth of light.
    FMass T=H.Mass(X1-(N>2?120:84),X1-12,A0+(N>2?10:56),A1-10,H.Top-13,H.Top+(N>2?96:58),true);if(N>2)T.Holes[Front].Add({(T.Lo.Y+T.Hi.Y)*.5,14,86,80,EHole::Slide});else T.Holes[Front].Add({(T.Lo.Y+T.Hi.Y)*.5,14,40,50,EHole::GlassDoor});Raise(S,T);H.Roof(T,7);
    if(!S.Done())return;
    if(Floors>2){const V Lo=H.Lo(X0-Out+6,A0+6,A1-6,G+Up-5),Hi=H.Hi(X0+30,A0+6,A1-6,G+Up-5);Deck(S,Lo,V(Hi.X,Hi.Y,G+Up+5),Decking,true);Railing(M,V(Lo.X+3,Hi.Y-3,G+Up+5),V(Lo.X+3,Lo.Y+3,G+Up+5),50,H.Rail(),2,0xb7dfec);for(double E:{Lo.Y+3,Hi.Y-3})Railing(M,V(Lo.X+3,E,G+Up+5),V(Hi.X-3,E,G+Up+5),50,H.Rail(),1,0xb7dfec);const FSpot Up0(M,V(X0-2,Mid-30,G+Up+5),90,.82);CafeTable(M,V::ZeroVector,White,1);CafeChair(M,V(44,0,0),0,Yellow);PotPlant(M,V(-46,0,0),.8,White,Blades,S.Seed);}
    else {const FSkin Metal0(M,ESurf::Plastic);for(double E:{A0+10,A1-10}){Soft(M,V(X0-Out+8,Y*E,G*.5),{7,7,G},L.Frame,FRotator::ZeroRotator,1.4);Soft(M,S.Floor(X0-Out+8,Y*E,4),{18,18,9},Concrete,FRotator::ZeroRotator,2);}}
    {const double Z=H.Top-13;SolarPanel(M,V(B.Lo.X+56,Mid,Z),104,60,0);if(N>2)WaterTank(M,V(X1-40,Mid,H.Top+90),.56);Dish(M,V(B.Lo.X+30,B.Lo.Y+34,Z),200,.7);if(N>2){PotPlant(M,V(T.Lo.X-22,Mid+48,Z),1,White,Palm,S.Seed+3);PotPlant(M,V(T.Lo.X-22,Mid-50,Z),.9,0xc9785a,Bloom,S.Seed+4);}}
    AirCon(M,SideOf(Q.Lo,Q.Hi,H.Far),Y>0?64:Deep-64,104);Downpipe(M,SideOf(V(X0,Q.Lo.Y,F),V(X1,Q.Hi.Y,H.Top),H.Far),Y>0?18:Deep-18,G-F-6,L.Rim);
    Entrance(S,SideOf(Q.Lo,Q.Hi,Front),Door,F,S.Pick(24,4),0);
    // The garden takes the other half: something in front, something behind, a terrace at the glass doors between them.
    const double Gm=Y*-104;Deck(S,H.Lo(X0+Deep*.62-74,-54,A0-9,2),H.Hi(X0+Deep*.62+74,-54,A0-9,F),Decking,false);{const FSpot Up0(M,V(0,0,F-4));CafeTable(M,V(X0+Deep*.62-26,Y*-14,4),White,2);CafeChair(M,V(X0+Deep*.62+20,Y*-14,4),0,Coral);CafeChair(M,V(X0+Deep*.62-70,Y*-14,4),180,Teal);}
    Corner0(S,V(-156,N>1?Y*-158:Gm,0),90,N>1&&S.Pick(7,10)==1?6:S.Pick(7,10));if(N>2)Pool(M,S.Floor(76,Gm-Y*46,-2)-V(98,44,0),S.Floor(76,Gm-Y*46,14)+V(98,44,0),14);else if(N>1)Shed(S,V(156,Y*-168,0),0,L.Skin==EWall::Board?0x9cb7a6:0xd0a572,L.Frame==White?Teal:L.Frame);else Vegetables(S,V(90,Y*-158,0),3,S.Seed+4);
    if(N>1)Drive(S,-92,Y*-20,true);Border(S,Y*-226,N>1?Y*-76:Door-Y*66,S.Pick(25,4));SortBins(M,S.Floor(216,Y*70,2),0,2);if(S.Odds(14,.5))Cat(M,V(B.Lo.X+22,Mid+58,H.Top+5),40,0xe6a04c,true);S.Lamp(V(X0+Deep*.62,Y*-20,110),LampWarm,.6);
}
void CourtHouse(FHome& H)
{
    // Four low wings round a court with a tree in it. From the street only the entrance shows, from above everything.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=10;const double X0=-118,X1=202,A0=-206,A1=118,Ix0=-28,Ix1=100,Ia0=-112,Ia1=26,Gr=184,Gf=156,Gs=170,Up=N>1?128:0;S.Reach(Gr+Up);H.Top=Gr+Up;
    Footing(S,H.Lo(X0,A0,A1,F),H.Hi(Ix0,A0,A1,F),7);Footing(S,H.Lo(Ix1,A0,A1,F),H.Hi(X1,A0,A1,F),7);Footing(S,H.Lo(Ix0-6,A0,Ia0,F),H.Hi(Ix1+6,A0,Ia0,F),7);Footing(S,H.Lo(Ix0-6,Ia1,A1,F),H.Hi(Ix1+6,Ia1,A1,F),7);
    const double Door=Y*70;
    FMass Q=H.Mass(X0,Ix0,A0,A1,F,Gf);Q.Holes[Front].Add({Door,0,68,136,EHole::Door,L.Door});Q.Holes[Front].Add({Y*-132,40,66,72,EHole::Window,0,1.e9,H.Dress(1)});Q.Holes[Front].Add({Y*-24,40,60,72,EHole::Window,0,1.e9,H.Dress(1)});Q.Holes[Back].Add({Y*-43,0,112,130,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({(X0+Ix0)*.5,50,50,56});Raise(S,Q);H.Roof(Q,14);
    FMass R=H.Mass(Ix1,X1,A0,A1,F,Gr,true);R.Holes[Front].Add({Y*-43,0,118,136,EHole::Slide});for(double A:{-150.,-44.,62.})R.Holes[Back].Add({Y*A,52,64,64});for(int D:{Left,Right})R.Holes[D].Add({(Ix1+X1)*.5,52,56,62,EHole::Window,0,1.e9,Hooded});Raise(S,R);H.Roof(R,N>1?8:15);
    FMass E0=H.Mass(Ix0-1,Ix1+1,A0,Ia0,F,Gs);E0.Skip=1|2;E0.Holes[H.Far].Add({(Ix0+Ix1)*.5,12,78,112});E0.Holes[H.Near].Add({(Ix0+Ix1)*.5,50,72,60,EHole::Window,0,1.e9,H.Dress(3)});Raise(S,E0);H.Roof(E0,14);
    FMass E1=H.Mass(Ix0-1,Ix1+1,Ia1,A1,F,Gs);E1.Skip=1|2;E1.Holes[H.Near].Add({(Ix0+Ix1)*.5,12,78,112});E1.Holes[H.Far].Add({(Ix0+Ix1)*.5,54,72,56,EHole::Window,0,1.e9,H.Dress(4)});Raise(S,E1);H.Roof(E1,14);
    FMass B=R;if(N>1){B=H.Mass(Ix1-16,X1-4,N>2?A0+6:-60,A1-6,Gr,Gr+Up);const double Mid=(B.Lo.Y+B.Hi.Y)*.5,Wide=B.Hi.Y-B.Lo.Y;B.Holes[Front].Add({Mid-Wide*.2,8,Wide*.34,98,EHole::Slide});B.Holes[Front].Add({Mid+Wide*.24,40,60,62,EHole::Window,0,1.e9,Flowered});for(int D:{Left,Right})B.Holes[D].Add({(Ix1+X1)*.5,40,54,60});for(double E:{-.24,.24})B.Holes[Back].Add({Mid+Wide*E,42,60,58});if(S.Done()||S.Grow>.5)Raise(S,B);H.Roof(B,15);}
    if(!S.Done())return;
    // The court: gravel, a deck along the glass, the tree, water.
    {const FSkin Loose(M,ESurf::Stone);const V A=H.Lo(Ix0,Ia0,Ia1,F-1),D=H.Hi(Ix1,Ia0,Ia1,F-1);Face(M,A,V(D.X,A.Y,A.Z),D,V(A.X,D.Y,A.Z),0xcfc6b4);}Deck(S,H.Lo(Ix1-42,Ia0+3,Ia1-3,F-2),H.Hi(Ix1-7,Ia0+3,Ia1-3,F+3),Decking,true);Deck(S,H.Lo(Ix0+7,Ia0+3,Ia1-3,F-2),H.Hi(Ix0+30,Ia0+3,Ia1-3,F+3),Decking,true);
    const double Cy=Y*(Ia0+Ia1)*.5;{const FSkin Shell(M,ESurf::Concrete);Lathe(M,V(26,Cy+Y*16,F-2),{{32,0,0xb9beb9},{34,12,0xc9cdc8},{34,16,0xd6d9d4},{29,16,0xd6d9d4},{28,13,0x5d4a3c},{0,14,0x5d4a3c}},22);}Tree(S,V(26,Cy+Y*16,F+10),.62,S.Odds(35,.5)?Flora::ESpecies::Citrus:Flora::ESpecies::Cherry,S.Seed%3,1);
    for(int I=0;I<9;++I){const double A=I*2.4;Tuft(M,V(26+FMath::Cos(A)*22,Cy+Y*16+FMath::Sin(A)*22,F+11),.7,S.Seed+I,I%2?Leafy:Fern);}Lounger(M,V(Ix1-26,Cy-Y*26,F+3),90,Mix(L.Door,White,.3));for(int I=0;I<3;++I){const FSkin Slab0(M,ESurf::Stone);Lathe(M,V(-4+I*4,Cy-Y*(14+I*16.),F-1),{{12,0,0xb7bcb8},{11,4,0xc7ccc8},{0,4.4,0xc7ccc8}},10);}
    RoofKit(S,V(Q.Lo.X,Q.Lo.Y,Gf-14),V(Q.Hi.X,Q.Hi.Y,0),56);if(N>1)RoofKit(S,V(B.Lo.X,B.Lo.Y,H.Top-15),V(B.Hi.X,B.Hi.Y,0),57);else SolarPanel(M,V(X1-52,Y*-150,Gr-15),96,62,0),WaterTank(M,V(X1-40,Y*80,Gr-15),.58);
    if(N>2){Terrace(S,H.Lo(X0+12,-40,A1-12,Gf-14),H.Hi(Ix0-12,-40,A1-12,Gf-14),0,H.Rail(),1,Sage,Cream);}AirCon(M,SideOf(E1.Lo,E1.Hi,H.Far),Y>0?98:28,96);Downpipe(M,SideOf(Q.Lo,Q.Hi,H.Near),Y>0?70:16,Gf-F-8,L.Rim);Skylight(M,H.Lo(Ix0+34,Ia1+30,A1-30,Gs-14),H.Hi(Ix1-34,Ia1+30,A1-30,Gs-3));
    Entrance(S,SideOf(Q.Lo,Q.Hi,Front),Door,F,S.Pick(24,4),36);Drive(S,-30,Y*180,N>1);Border(S,Y*-226,Door-Y*64,S.Pick(25,4));FlowerBed(S,V(-174,Y*-130,0),36,66,S.Seed);SortBins(M,S.Floor(60,Y*150,2),90*Y,2);if(S.Odds(36,.6))Rotary(S,V(120,Y*186,0),S.Seed);
    S.Lamp(V(40,Cy,120),LampWarm,.8);S.Lamp(V(X0-30,Y*-90,100),LampWarm,.4);
}
void SplitHouse(FHome& H)
{
    // Half a storey apart: garage and living room under a folded roof on one side, bedrooms under a terrace on the other, a stair outside between garden and terrace.
    FSite& S=H.S;Batch& M=H.M;const FLook& L=H.L;const double Y=H.Y;const int N=H.N;constexpr double F=10,Gar=124,G=164,Rise0=46;const double X0=-40,X1=192,W=192,Cut=-4,Bx=X0-46,Liv=Gar+(N>1?142:122),Up=N>2?122:0;const C Roof=L.Skin==EWall::Render?Mix(L.Trim,0x7f9aa0,.2):Mix(L.Wall2,0x59686f,.4);S.Reach(Liv+Rise0+Up*.4);
    Footing(S,H.Lo(X0,-W,W,F),H.Hi(X1,-W,W,F),7);const double Door=Y*-44;
    FMass Q=H.Mass(X0,X1,-W,Cut,F,G);Q.Holes[Front].Add({Door,0,64,138,EHole::Door,L.Door});Q.Holes[Front].Add({Y*-136,30,72,84,EHole::Window,0,1.e9,H.Dress(1)});Q.Holes[H.Near].Add({X0+70,48,74,66,EHole::Window,0,1.e9,H.Dress(2)});Q.Holes[H.Near].Add({X1-62,48,74,66});Q.Holes[Back].Add({Y*-100,0,120,132,EHole::Slide});Raise(S,Q);H.Roof(Q,6);
    FMass Garage=H.Mass(X0,X1,Cut,W,F,Gar);Garage.Holes[Front].Add({Y*(Cut+W)*.5,0,132,100,EHole::Shutter,Shade(L.Frame==White?C(0xd5dcdd):L.Frame,1.06)});Garage.Holes[H.Far].Add({X1-70,58,90,30});Garage.Holes[Back].Add({Y*96,0,62,106,EHole::Door,L.Frame});Raise(S,Garage);
    FMass B=H.Mass(Bx,X1-8,Cut+2,W+4,Gar,Liv,true);B.Gable=Rise0*(W+2-Cut)/(W+2-Cut+24);B.Ridge=0;const double Mid=Y*(Cut+W+6)*.5;B.Holes[Front].Add({Mid,12,136,98,EHole::Slide});B.Holes[H.Far].Add({Bx+70,40,76,64,EHole::Window,0,1.e9,Hooded});B.Holes[H.Far].Add({X1-70,40,64,64});B.Holes[Back].Add({Mid,40,90,64});B.Holes[H.Near].Add({X0+94,FMath::Max(44.,G-Gar+3),66,74,EHole::GlassDoor});
    if(S.Done()||S.Grow>.4){Raise(S,B);SheetRoof(S,V((Bx+X1-8)*.5,Mid,Liv),X1-8-Bx+22,W+2-Cut+24,Rise0,Roof,L.Rim,90);}H.Top=Liv+Rise0;
    if(N>2){FMass T=H.Mass(X0+88,X1-6,-W+6,Cut,G,G+Up);T.Holes[Front].Add({Y*-98,8,120,98,EHole::Slide});T.Holes[H.Near].Add({X0+88+68,40,66,62,EHole::Window,0,1.e9,Flowered});T.Holes[Back].Add({Y*-98,42,80,58});if(S.Done()||S.Grow>.6)Raise(S,T);H.Roof(T,14);if(S.Done())RoofKit(S,V(T.Lo.X,T.Lo.Y,G+Up-14),V(T.Hi.X,T.Hi.Y,0),58);}
    if(!S.Done())return;
    // Terrace on the bedrooms, the stair to it runs along the front.
    const double Tx=N>2?X0+82:X1-10,Sx=X0-24;Deck(S,H.Lo(X0+8,-W+8,Cut-4,G-5),H.Hi(Tx,-W+8,Cut-4,G),Decking,true);const C R0=H.Rail();auto Rail0=[&](V A,V B0){Railing(M,A,B0,52,R0,FMath::Max(1,int((B0-A).Size()/64)),0xb7dfec);};
    Rail0(V(X0+10,Y*-98,G),V(X0+10,Y*(Cut-8),G));Rail0(V(X0+10,Y*(-W+10),G),V(Tx-3,Y*(-W+10),G));if(N<3)Rail0(V(Tx-3,Y*(-W+10),G),V(Tx-3,Y*(Cut-8),G));Stairs(M,V(-206,Y*-150,4),V(X0-2,Y*-150,G),52,Alu,R0);
    {const FSpot Snug(M,V(X0+(N>2?44:96),Y*-68,G),N>2?70:20,.9);TableSet(M,V::ZeroVector,0,White,Mix(L.Door,White,.1),N>2?2:3);Parasol(M,V(4,6,0),68,164,Cream,Linen);}PotPlant(M,V(X0+28,Y*-112,G),.95,White,Palm,S.Seed);if(N<3){Laundry(M,V(X1-40,Y*(-W+34),G),V(X1-40,Y*-46,G),86,S.Seed);PotPlant(M,V(X1-70,Y*(-W+28),G),.8,0xc9785a,Bloom,S.Seed+1);}
    {const FSkin Metal0(M,ESurf::Plastic);for(double A:{Cut+12.,W-8}){Soft(M,V(Bx+9,Y*A,Gar*.5),{8,8,Gar},L.Frame,FRotator::ZeroRotator,1.4);Soft(M,S.Floor(Bx+9,Y*A,4),{20,20,10},Concrete,FRotator::ZeroRotator,2);}}
    // Panels follow the slope that looks away from the drive.
    {const double Half=(W+2-Cut+24)*.5,Lean0=FMath::RadiansToDegrees(FMath::Atan2(Rise0,Half));const FSpot On(M,V((X0+X1)*.5+16,Mid-Y*Half*.5,Liv+Rise0*.5+9),FRotator(0,0,-Y*Lean0));for(int I=0;I<3;++I){{const FSkin Metal0(M,ESurf::Metal);Soft(M,V(-60+I*48.,0,0),{46,66,4},0xd4dadd,FRotator::ZeroRotator,.9);}const FSkin Cells(M,ESurf::Solar);Face(M,V(-81+I*48.,-31,2.3),V(-39+I*48.,-31,2.3),V(-39+I*48.,31,2.3),V(-81+I*48.,31,2.3),0x1f3f78,0x2b549a,0x2b549a,0x1f3f78);}}
    AirCon(M,SideOf(V(X0,Q.Lo.Y,F),V(X1,Q.Hi.Y,G),H.Near),Y>0?150:82,92);Entrance(S,SideOf(Q.Lo,Q.Hi,Front),Door,F,S.Pick(24,4),30);Drive(S,X0-6,Y*96,N>1);
    Trough(M,S.Floor(-128,Y*-100,3),118,0,S.Odds(27,.5)?C(0xe7ebe8):C(Panel),S.Seed,Coral);EBike(M,S.Floor(-112,Y*-150,3),180,S.Odds(28,.5)?Yellow:Teal);FlowerBed(S,V(-120,Y*-208,0),86,24,S.Seed);SortBins(M,S.Floor(120,Y*222,2),90*Y,2);if(S.Odds(14,.5))Cat(M,V(Bx+24,Mid,Liv+Rise0+8),90,0x5a6067,true);S.Lamp(V(X0+50,Y*-90,G+100),LampWarm,.5);
}
}
void SmallHouse(FSite& S)
{
    // Six plans that never stand next to their own kind.
    static void(*const Plans0[])(FHome&)={&TwoBoxes,&PatioHouse,&LongHouse,&TowerHouse,&CourtHouse,&SplitHouse};
    FHome H(S);Lawn(S,-243,243,-243,243,6);Plans0[S.Brand(6)](H);
}
// A balcony: slab with a drip edge, a drain spout, a railing of its own kind, screens to the neighbours. Frame at the outer edge of the slab, wall at X=D.
void Balcony(FSite& S,double Half,double D,double Fin,int Kind,C Panel0,C Rail,C Side0,C Side1)
{
    Batch& M=S.M;const V Lo(-3,-Half-5,-6.5),Hi(D+1,Half+5,.5);{const FSkin Slab0(M,ESurf::Concrete);Soft(M,(Lo+Hi)*.5,Hi-Lo,0xe9ebe8,FRotator::ZeroRotator,1.4);}
    const FFace F=SideOf(V(-3,-Half-5,-6.5),V(D,Half+5,.5),Front);const double Len=Half*2+10;{const FSkin Metal0(M,ESurf::Plastic);Moulding(M,F,-.6,Len+.6,{P(-4,7.6),P(1.4,7.2),P(1.4,3.4),P(.2,2.8)},Shade(Rail,1.04));}{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(-2,Half-6,-3),V(-10,Half-6,-4.4),1.2,Steel,5);}
    if(Kind==0)
    {
        // Upright bars between two rails.
        const FSkin Metal0(M,ESurf::Metal);Soft(M,V(1,0,45),V(6,Half*2+4,3),Rail,FRotator::ZeroRotator,1.2);Rod(M,V(1,-Half,5),V(1,Half,5),1.3,Rail,4);const int Count=int(Half*2/11);for(int Q=0;Q<=Count;++Q){const double E=-Half+Half*2*Q/Count;if(Q%6==0||Q==Count)Soft(M,V(1,E,22),V(3.4,3,44),Rail,FRotator::ZeroRotator,.7);else Rod(M,V(1,E,5),V(1,E,44),1.05,Rail,3);}
    }
    else if(Kind==1)
    {
        // Coloured panels, hung in front of their posts with a gap below and between them.
        const FSkin Metal0(M,ESurf::Plastic);const int N=Half>34?2:1;for(int I=0;I<N;++I){const double A=-Half+Half*2*I/N+1.2,B=-Half+Half*2*(I+1)/N-1.2;Soft(M,V(-.6,(A+B)*.5,22),V(2.4,B-A,32),Panel0,FRotator::ZeroRotator,.8);const FFace P0{V(-1.8,B,6),V(0,-1,0),V(-1,0,0)};for(double X:{2.,B-A-4})for(double Z:{2.,28.})PlateOn(M,P0,X,X+2,Z,Z+2,.3,Shade(Panel0,.6));}
        for(int I=0;I<=N;++I){const double E=-Half+Half*2*I/N;Soft(M,V(2,E,22),V(3,3.4,44),Rail,FRotator::ZeroRotator,.7);}Soft(M,V(1,0,45),V(6.4,Half*2+4,3.2),Rail,FRotator::ZeroRotator,1.3);
    }
    else Railing(M,V(1,-Half,.5),V(1,Half,.5),43,Rail,Half>34?2:1,0xb7dfec);
    // Screens: a frame with boards or a plain panel, up to the slab above.
    for(double E:{-1.,1.}){const FSkin Wall0(M,ESurf::Paint);Soft(M,V(D*.5,E*(Half+2.6),Fin*.5),{D,5,Fin},E>0?Side0:Side1,FRotator::ZeroRotator,1.2);const FSkin Metal0(M,ESurf::Plastic);Soft(M,V(0,E*(Half+2.6),Fin*.5+.6),{4,7,Fin+2},Shade(Rail,.98),FRotator::ZeroRotator,1);}
    {const FSkin Shine(M,ESurf::Glow);Rosette(M,FFace{V(D-.5,0,0),V(0,-1,0),V(-1,0,0)},-Half+7,60,0,3,2.6,Pale,LampWarm,8);}
}
void ApartmentBlock(FSite& S)
{
    // A slab with a balcony per flat. Every balcony belongs to somebody else.
    Batch& M=S.M;const FLook L=Calm(S);const double Y=S.Side;const int N=S.Level,Floors=N==1?3:N==2?4:5;constexpr double F=8,G=146,High=104,D=46;
    const double X0=-28,X1=N>2?196:186,W=N==1?178:N==2?196:200;const int Bays=N==1?3:4;const double Top=G+Floors*High;S.Reach(Top);
    Pavement(S,-243,243,-243,243,Paving,0xbfe6da,1);Footing(S,V(X0,-W,F),V(X1,W,F),6);const double Wide=2*W/Bays;const bool Bars=S.Style==2||S.Style==4;
    // Lobby floor in the second material, set back under the flats.
    {
        FMass Q(V(X0+22,-W+10,F),V(X1,W-10,G),L.Skin2,L.Wall2,L.Frame);Q.Holes[Front].Add({Y*20,0,128,124,EHole::Store,0,Y*20});Q.Holes[Front].Add({-Y*(W-74),50,86,58});Q.Holes[Front].Add({Y*(W-60),0,72,116,EHole::Shutter,Shade(Pale,.95)});
        for(int Dir:{Left,Right})for(double X:{X0+78,X1-50})Q.Holes[Dir].Add({X,56,58,50});Q.Holes[Back].Add({-Y*60,0,70,124,EHole::Door});Q.Holes[Back].Add({Y*70,62,90,40});Raise(S,Q);
    }
    for(int I=0;I<Floors;++I)
    {
        const double Z=G+I*High;FMass Q(V(X0,-W,Z),V(X1,W,Z+High+(I==Floors-1?22:0)),L.Skin,L.Wall,L.Frame);
        for(int B=0;B<Bays;++B)Q.Holes[Front].Add({-W+Wide*(B+.5),4,Wide*.62,84,EHole::Slide});for(int Dir:{Left,Right})for(double X:{X0+58,X1-54})Q.Holes[Dir].Add({X,36,56,52,EHole::Window,0,1.e9,I==Floors-1&&!Bars?int(Hooded):0});
        for(int B=0;B<Bays;++B)if(B!=1)Q.Holes[Back].Add({-W+Wide*(B+.5),38,60,50});const TGuardValue<int> Coarse(M.Detail,I<1?1:0);if(S.Done()||S.Grow>double(I)/Floors)Raise(S,Q);
    }
    Parapet(S,V(X0,-W,0),V(X1,W,Top+22),20,L.Wall,L.Rim,0xc9ced0);
    // Stair and lift tower with a glazed strip at the back.
    FMass T(V(X1-4,Y*58-34,F),V(X1+34,Y*58+34,Top+52),L.Skin2,L.Wall2,L.Frame);T.Skip=1;for(int I=0;I<=Floors;++I)T.Holes[Back].Add({Y*58,I?G-F+(I-1)*High+18:34,34,High-34,EHole::Window});Raise(S,T);Parapet(S,V(X1-4,Y*58-34,0),V(X1+34,Y*58+34,Top+52),5,L.Wall2,L.Rim,Pale);
    if(!S.Done())return;
    Room(S,V(X0+34,FMath::Min(-Y*46,Y*86),F+1),V(X0+120,FMath::Max(-Y*46,Y*86),F+120),0xfff2dc,0xe2d6c2,[&]{Counter(M,V(X0+86,Y*20-34,F+1),V(X0+106,Y*20+34,F+52),Panel,White);const FFace B=InnerWall(V(X0+34,FMath::Min(-Y*46,Y*86),F+1),V(X0+120,FMath::Max(-Y*46,Y*86),F+120),Back);for(int R=0;R<3;++R)for(int I=0;I<6;++I)Pillow(M,B,14+I*17,29+I*17,56+R*17,71+R*17,0,2.4,1,R==1&&I==2?Coral:Pale);PotPlant(M,V(X0+60,Y*72,F+1),1.05,White,Palm,S.Seed);});
    // Balconies.
    static constexpr C Panels0[]={0xf6bcae,0xf7df9e,0xbcdcf0,Sage};
    for(int I=0;I<Floors;++I)for(int B=0;B<Bays;++B)
    {
        const int Id=S.Seed+I*31+B*7;const double Z=G+I*High,Cy=-W+Wide*(B+.5),Half=Wide*.42;const C Accent=S.Style==1?Panels0[int(Noise(I,B,S.Seed)*3.99)]:Noise(I,B,S.Seed+3)<.3?L.Trim:L.Rim;
        const TGuardValue<int> Near0(M.Detail,I<1?1:0);const FSpot Spot(M,V(X0-D,Cy,Z+4));Balcony(S,Half,D,I==Floors-1?50.:High-12,Bars?0:(I+B)%2?1:2,Accent,Bars?L.Frame:C(White),L.Wall,(I+B)%2?L.Wall:Accent);
        BalconyLife(S,Half*2-8,D,Id);if(Noise(I,B,S.Seed+9)<.34){const TGuardValue<int> Coarse(M.Detail,0);const FSpot Small(M,V(D-2,Half-17,0),0,.62);Condenser(M,V(-28,0,0),90,.8);}
    }
    if(!Bars)Awning(S,V(X0+1,-W+Wide*.12,Top-18),V(X0+1,-W+Wide*.88,Top-18),40,16,L.Trim,White,7);
    for(int I=0;I<Floors;++I)AirCon(M,SideOf(V(X0,-W,G+I*High),V(X1,W,G+(I+1)*High),Y>0?Left:Right),(X1-X0)*.5+(I%2?6:-4),34);Downpipe(M,SideOf(V(X0,-W,F),V(X1,W,Top),Y>0?Right:Left),16,Top-F-4,White);
    // Roof: tanks, panels, somebody's washing, tomatoes in crates, chairs for the evening, a garden on the big one.
    const double Rz=Top+2;WaterTank(M,V(X1-44,-Y*(W-46),Rz),.95);WaterTank(M,V(X1-44,-Y*(W-116),Rz),.95);Pipe(M,{V(X1-44,-Y*(W-46),Rz+14),V(X1-44,-Y*(W-150),Rz+14),V(X1-44,-Y*(W-154),Rz+2)},2.2,White,6);for(int I=0;I<(N>1?3:2);++I)SolarPanel(M,V(X1-50,Y*(W-52)-Y*I*84.,Rz),78,74,0);Laundry(M,V(X0+38,-Y*(W-24),Rz),V(X0+38,-Y*(W-150),Rz),84,S.Seed);Laundry(M,V(X0+72,-Y*(W-24),Rz),V(X0+72,-Y*(W-150),Rz),84,S.Seed+5);
    VentStack(M,V(X0+106,-Y*10,Rz),3,S.Seed+2);CableTray(M,V(X1-88,-Y*30,Rz),V(X1-88,Y*(W-30),Rz));
    if(N>2){Terrace(S,V(X0+12,FMath::Min(-Y*26,Y*(W-12)),Rz),V(X0+92,FMath::Max(-Y*26,Y*(W-12)),Rz),0,White,2,Cream,Linen);for(int I=0;I<3;++I)Planter(M,V(X0+104,Y*(I*62.+20),Rz),{54,26,24},90,White,I%2?Bloom:Shrub,S.Seed+I);StringLights(S,V(X0+14,-Y*20,Rz+72),V(X0+14,Y*(W-14),Rz+72),12,10);}
    else {Dish(M,V(X0+34,Y*(W-30),Rz),200);const TGuardValue<int> Coarse(M.Detail,0);CafeTable(M,V(X0+48,Y*70,Rz),White,2);CafeChair(M,V(X0+48,Y*112,Rz),90*Y,Coral);CafeChair(M,V(X0+48,Y*30,Rz),-90*Y,Teal);for(int I=0;I<3;++I)Planter(M,V(X0+26+I*3,Y*(-18-I*34.),Rz),{28,20,16},90,I%2?C(0x5b8fd0):C(Panel),I%2?Reeds:Bloom,S.Seed+I,Coral);}
    // Street side: canopy on two columns, bells beside the door, letter boxes, bikes, a car.
    const V Entry(X0-24,Y*20,0);Canopy(S,V(X0-52,Entry.Y-78,F+128),V(X0+26,Entry.Y+78,F+138),L.Trim,L.Rim,8,LampWarm);for(double E:{-68.,68.})Column(M,V(X0-42,Entry.Y+E,4),F+124,4,L.Frame==White?C(Alu):L.Frame,10);{const FSkin Rug(M,ESurf::Cloth);Soft(M,V(X0+2,Entry.Y,7),{26,84,2.4},Shade(Teal,.8),FRotator::ZeroRotator,1);Soft(M,V(X0+2,Entry.Y,7.8),{20,78,2.4},Teal,FRotator::ZeroRotator,1);}
    {const FFace Fr=SideOf(V(X0+22,-W+10,F),V(X1,W-10,G),Front);const double A=Fr.Map(Entry.Y)+76;const FSkin Shell(M,ESurf::Metal);Pillow(M,Fr,A,A+15,58,92,0,2.6,.8,Alu);const FSkin Key(M,ESurf::Plastic);PlateOn(M,Fr,A+3,A+12,82,88,2.8,0x2b373f);for(int I=0;I<Floors;++I)for(double E:{3.6,8.8})Pillow(M,Fr,A+E,A+E+3,62+I*3.8,64.4+I*3.8,2.5,3.4,.3,White);}
    for(int I=0;I<3;++I)EBike(M,S.Floor(-150+I*4,-Y*(196-I*30.),5),2,I%2?Yellow:Teal);{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<4;++I)Pipe(M,{S.Floor(-120,-Y*(211-I*30.),4),S.Floor(-120,-Y*(211-I*30.),38),S.Floor(-116,-Y*(211-I*30.),42),S.Floor(-100,-Y*(211-I*30.),42),S.Floor(-96,-Y*(211-I*30.),38),S.Floor(-96,-Y*(211-I*30.),4)},2.2,Alu,6);}
    Marks(S,V(-236,Y*118,0),V(-40,Y*118,0),5);Marks(S,V(-236,Y*224,0),V(-40,Y*224,0),5);Car(M,S.Floor(-140,Y*170,5),0,S.Odds(4,.5)?Dusk:White);{const FSkin Rubber0(M,ESurf::Concrete);Soft(M,S.Floor(-44,Y*171,8),{12,74,9},LineYellow,FRotator::ZeroRotator,2);}if(N>1)Charger(M,S.Floor(-30,Y*206,5),0,Teal);
    BenchSeat(M,S.Floor(-78,-Y*66,5),0,Panel);Planter(M,S.Floor(-210,Y*20,5),{120,34,34},90,White,Shrub,S.Seed+9);Planter(M,S.Floor(-60,-Y*(W-10),5),{60,30,32},0,White,Blades,S.Seed+3);SortBins(M,S.Floor(120,-Y*222,5),-90*Y,3);NoticeBoard(M,S.Floor(-120,Y*92,4),0,L.Frame,S.Seed);
    for(int I=0;I<3;++I)Carton(M,S.Floor(X0-2,Entry.Y-Y*(98-I*2.),5+I*26),{34,34,25},I*14.);
    S.Lamp(V(X0-70,Entry.Y,110),LampWarm,1);if(N>1)S.Lamp(V(X0-60,-Y*120,190),LampWarm,.6);
}
}
