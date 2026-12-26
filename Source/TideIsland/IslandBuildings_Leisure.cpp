#include "IslandFishModels.h"
#include "IslandBuildings.h"

// Where guests sleep and play. Bigger silhouettes than the shops, white and open, with one thing to photograph each.
namespace Tide::Clay::Kit
{
constexpr C Sand=0xf6e6c2;

// Balcony with rounded corners and a glass rail. Lo.X is the outer edge, Hi.X sits in the wall.
static void RoundBalcony(Batch& M,V Lo,V Hi,double Round,C Edge,C Clear)
{
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,Lo,V(Hi.X,Hi.Y,Lo.Z+8),Round,2,Edge,Shade(Edge,.97));}
    const FSkin Rail(M,ESurf::Plastic);GlassRail(M,V(Lo.X+2,Lo.Y+2,Lo.Z+8),V(Hi.X,Hi.Y-2,Lo.Z+41),Round-2,Clear,White,1<<Back);Band(M,V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,0),Round,{P(-.4,1.4),P(1,1),P(1,-1.6),P(-3,-1.6)},Shade(Edge,.88));
}
static void Climber(Batch& M,V Foot,V Top,double Spread,C Flower,int Seed)
{
    // A stem, clumps of leaves on it, and bracts in the colour of the flower on the outside where the sun gets them.
    {const FSkin Bark(M,ESurf::Wood);Worm(M,Curve({{Foot,3.4,0x7a5a42},{FMath::Lerp(Foot,Top,.5)+V(0,Spread*.24,0),2.6,0x7a5a42},{Top,1,0x7a5a42}},3),6);}
    const FSkin Leaf(M,ESurf::Leaf,.08);constexpr int N=8,Each=34;
    for(int I=0;I<N;++I)
    {
        const double T=double(I)/(N-1),R=12+T*9;const V Q=FMath::Lerp(Foot,Top,T)+V((Noise(I,1,Seed)-.5)*6,(Noise(I,2,Seed)-.5)*Spread*(1+T),0);M.Oval(Q,V(R*.45,R*.8,R*.72),0x3f7a33,8,5,.2);
        for(int J=0;J<Each;++J)
        {
            const double A=J*2.39996+I,Z=1-2*(J+.5)/Each,Flat=FMath::Sqrt(1-Z*Z);const V D(FMath::Cos(A)*Flat,FMath::Sin(A)*Flat,Z),At=Q+D*V(R*.62,R*1.12,R*.96)*(.86+.3*Noise(I,J,Seed));const V Side=V::CrossProduct(D,V::UpVector).GetSafeNormal(.01,V::RightVector),Up=V::CrossProduct(Side,D);
            const double Turn=Noise(J,I,Seed+3)*6.28,Size=4.2+Noise(J,I,Seed+5)*2.4;const V L=Side*FMath::Cos(Turn)+Up*FMath::Sin(Turn),W=V::CrossProduct(L,D);const bool Bract=(D.Z>-.35&&Noise(J,I,Seed+7)<.62);const C K=Vary(Bract?Flower:C(0x6fb03c),J,I,Seed,.16);const V Nn=(D+V(0,0,.5)).GetSafeNormal();
            const int B=M.Vertex(At-L*Size,Nn,Shade(K,.84));M.Vertex(At+W*Size*.66+D*1.2,Nn,K);M.Vertex(At+L*Size+D*1.8,Nn,Shade(K,1.1));M.Vertex(At-W*Size*.66+D*1.2,Nn,K);M.TriangleIndex(B,B+1,B+2);M.TriangleIndex(B,B+2,B+3);
        }
    }
}
static void Flags(FSite& S,V From,V Step,std::initializer_list<C> Dyes,double High)
{
    Batch& M=S.M;int I=0;for(const C K:Dyes){const V At=From+Step*I++;{const FSkin Metal0(M,ESurf::Plastic);Rod(M,At,At+V(0,0,High),2.8,White,5);Ball(M,At+V(0,0,High+2),V(4),Yellow,6,4);}const FSkin Cloth0(M,ESurf::Cloth);Flap(M,At+V(0,0,High-3),At+V(50,0,High-7),At+V(50,0,High-40),At+V(0,0,High-36),K,.12,.4);}
}

void GuestHouse(FSite& S)
{
    // White floors with round balconies towards the sea, loungers on the roof, and a room key you cannot miss.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level,Floors=N==1?2:3;constexpr double F=10,G=164,High=122;
    const double X0=-4,X1=204,W=N==1?138:N==2?160:186;const double Top=G+Floors*High;S.Reach(Top);const C Upper=S.Style==1?L.Wall:White;
    Pavement(S,-243,243,-243,243,0xe9e6dc,0xdcd4c2,1,48);Deck(S,V(-236,FMath::Min(-Y*230,Y*70),0),V(X0-6,FMath::Max(-Y*230,Y*70),F),Decking,true);Footing(S,V(X0,-W,F),V(X1,W,F),6,White);
    {
        FMass Q(V(X0,-W,F),V(X1,W,G),S.Style==0?EWall::Render:L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Round=22;Q.Holes[Front].Add({-Y*(W-92),0,146,132,EHole::Store,0,-Y*(W-92)});Q.Holes[Front].Add({Y*(W-66),8,86,118,EHole::Slide});
        for(int D:{Left,Right})for(double X:{X0+66,X1-54})Q.Holes[D].Add({X,48,66,66});Q.Holes[Back].Add({0,0,70,136,EHole::Door});Q.Holes[Back].Add({-Y*(W-56),60,66,52});Raise(S,Q);
    }
    const int Bays=N<3?2:3;const double Wide=(2*W-24)/Bays;
    for(int I=0;I<Floors;++I)
    {
        const double Z=G+I*High;FMass Q(V(X0,-W,Z),V(X1,W,Z+High+(I==Floors-1?10:0)),EWall::Render,Upper,L.Frame==White?C(0x59707a):L.Frame);Q.Round=22;for(int B=0;B<Bays;++B)Q.Holes[Front].Add({-W+12+Wide*(B+.5),4,Wide*.62,98,EHole::Slide});
        for(int D:{Left,Right})for(double X:{X0+66,X1-54})Q.Holes[D].Add({X,40,58,60});for(double E:{-.5,.5})Q.Holes[Back].Add({E*W,44,62,54});if(S.Done()||S.Grow>double(I+1)/(Floors+1))Raise(S,Q);
    }
    Parapet(S,V(X0,-W,0),V(X1,W,Top+10),8,Upper,White,0xd8d5cc,22);
    if(!S.Done())return;
    const double Hall=-Y*(W-92);
    Room(S,V(X0+11,Hall-76,F+1),V(X0+104,Hall+76,F+136),0xffefd6,0xd7b58a,[&]
    {
        Counter(M,V(X0+62,Hall-40,F+1),V(X0+84,Hall+40,F+58),Panel,White);Register(M,V(X0+72,Hall+20,F+58),0);
        const FFace B=InnerWall(V(X0+11,Hall-76,F+1),V(X0+104,Hall+76,F+136),Back);for(int R=0;R<2;++R)for(int I=0;I<7;++I){Pillow(M,B,28+I*14,38+I*14,78+R*18,92+R*18,0,2,.8,Panel);if((I*3+R)%4)Ball(M,B.At(33+I*14,83+R*18,4),V(2.4,2.4,4),Yellow,5,3);}
        PotPlant(M,V(X0+40,Hall-Y*56,F+1),1.05,White,Palm,S.Seed);
    });
    for(int I=0;I<Floors;++I)for(int B=0;B<Bays;++B)
    {
        const double Cy=-W+12+Wide*(B+.5),Z=G+I*High-4;RoundBalcony(M,V(X0-46,Cy-Wide*.44,Z),V(X0+16,Cy+Wide*.44,Z),18,White,0xb7dfec);const FSpot Spot(M,V(X0-38,Cy,Z+9));const TGuardValue<int> Simple(M.Detail,0);
        switch((S.Seed+I*3+B*5)%4)
        {
        case 0:{const FSpot Small(M,V(22,0,0),90,.62);Lounger(M,V::ZeroVector,0,Coral);break;}
        case 1:{const FSpot Small(M,V(20,0,0),0,.7);CafeTable(M,V::ZeroVector,White,2);CafeChair(M,V(0,40,0),90,Teal);CafeChair(M,V(0,-40,0),-90,Teal);break;}
        case 2:PotPlant(M,V(18,-Wide*.3,0),.95,White,Palm,S.Seed+B);Garment(M,V(-5,16,36),2,Azure);break;
        default:PotPlant(M,V(16,Wide*.3,0),.8,0xc9785a,Bloom,S.Seed+B);StringLights(S,V(0,-Wide*.42,60),V(0,Wide*.42,60),6,6);break;
        }
    }
    Climber(M,V(X0-8,Y*(W-8),F+4),V(X0-2,Y*(W-26),G+72),22,0xf0569a,S.Seed);Climber(M,V(X0+30,-Y*(W+6),F+4),V(X0+36,-Y*(W+4),G+30),18,0xf0569a,S.Seed+3);
    // Roof deck.
    const double Rz=Top+2;Terrace(S,V(X0+14,-W+14,Rz),V(X0+118,W-14,Rz),0,White,0,White,White);
    for(int I=0;I<(N==1?3:4);++I){const double Cy=-W+48+I*(2*W-96)/(N==1?2:3);Lounger(M,V(X0+72,Cy,Rz+5),0,I%2?Coral:Yellow);if(I%2==0)Parasol(M,V(X0+84,Cy+30,Rz+5),62,150,White,I?Teal:Coral);}
    WaterTank(M,V(X1-34,Y*(W-36),Rz),.8);SolarPanel(M,V(X1-44,-Y*(W-60),Rz),84,64,0);SolarPanel(M,V(X1-44,-Y*(W-152),Rz),74,64,0);
    if(N>2){StringLights(S,V(X0+16,-W+16,Rz+92),V(X0+16,W-16,Rz+92),14,13);for(double E:{-1.,1.})Rod(M,V(X0+16,E*(W-16),Rz),V(X0+16,E*(W-16),Rz+94),2.6,White,5);}
    // The key hangs from its own post by the path, close to the street.
    const V Post(-176,Y*(N>1?176:158),5);{const FSkin Metal0(M,ESurf::Plastic);RoundBox(M,Post+V(-32,-32,-6),Post+V(32,32,13),10,3,White,White);Pipe(M,{Post+V(0,Y*34,8),Post+V(0,Y*34,238),Post+V(0,Y*22,252),Post+V(0,-Y*10,252)},5,L.Frame==White?Steel:L.Frame,7);}
    GiantKey(M,Post+V(0,-Y*4,N==1?46:22),N==1?1.04:1.2,0,Yellow,Coral);
    // Front deck: a breakfast table first, a pool from level two.
    if(N>1){Pool(M,V(-214,FMath::Min(-Y*210,-Y*84),F-2),V(-104,FMath::Max(-Y*210,-Y*84),F+8),26);RubberRing(M,V(-158,-Y*140,F+9),16,6,Coral,White);for(int I=0;I<2;++I)Lounger(M,V(-52,-Y*(206-I*66.),F),0,I?Teal:Yellow);Parasol(M,V(-56,-Y*172,F),70,172,White,Coral);S.Lamp(V(-150,-Y*146,46),0x7fe6f5,.9);}
    else {TableSet(M,V(-150,-Y*150,F),20,White,Teal,3,3);Parasol(M,V(-146,-Y*142,F),80,180,White,Coral);Lounger(M,V(-96,-Y*34,F),16,Yellow);}
    PotPlant(M,V(X0-30,-Y*6,F),1.5,White,Palm,S.Seed+7);Planter(M,S.Floor(-60,Y*206,5),{150,34,32},0,White,Bloom,S.Seed+1,0xf0569a);for(int I=0;I<2;++I)EBike(M,S.Floor(-60+I*34,Y*150,5),84,I?Yellow:Teal);
    if(N>2){SurfBoard(M,S.Floor(-224,Y*70,5),130,FRotator(-8,0,6),Coral,White);SurfBoard(M,S.Floor(-220,Y*44,5),122,FRotator(-8,0,-4),Azure,Yellow);}
    S.Gift(V(-206,-Y*22,F));S.Lamp(V(X0-50,Hall,130),LampWarm,1.1);S.Lamp(Post+V(-50,0,150),0xffd98a,.8);
}

void SeaViewHotel(FSite& S)
{
    // Wavy white floors over a glass lobby, a pool deck in front, five stars on the roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level,Floors=N==1?5:N==2?6:7;constexpr double F=8,G=132,High=84;
    const double X0=26,X1=206,W=N==1?186:206;const double Top=G+22+Floors*High;S.Reach(Top);const C Accent=S.Style==1?L.Wall:S.Style==2?C(0x3f4b55):S.Style==3?C(Panel):S.Style==4?C(Clinker):C(Teal);
    Pavement(S,-243,243,-243,243,0xdfe3e4,0xc9d2d4,2,54);Footing(S,V(-14,-W,F),V(X1,W,F),6);
    {
        FMass Q(V(-14,-W,F),V(X1,W,G),S.Style==0?EWall::Render:L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Round=20;Q.Holes[Front].Add({Y*30,0,W*2-150,112,EHole::Store,0,Y*30});
        for(int D:{Left,Right}){Q.Holes[D].Add({44,0,86,112,EHole::Slide});Q.Holes[D].Add({150,40,70,58});}Q.Holes[Back].Add({0,0,120,112,EHole::Shutter,Pale});Raise(S,Q);
    }
    Parapet(S,V(-14,-W,0),V(X1,W,G+8),8,White,White,0xd8dcdc,20);
    if(!S.Done())
    {
        for(int I=0;I<Floors;++I)if(S.Grow>double(I+1)/(Floors+1)||S.Stage==2){FMass Q(V(X0,-W+10,G+22+I*High),V(X1-10,W-10,G+22+(I+1)*High),EWall::Concrete,Concrete,Ink);for(int B=-2;B<=2;++B)Q.Holes[Front].Add({B*72.,8,56,62,EHole::Open});Raise(S,Q);}
        return;
    }
    const V In(-2,FMath::Min(-Y*92,Y*152),F+1),Out(110,FMath::Max(-Y*92,Y*152),F+116);
    Room(S,In,Out,0xfff0d8,0xe6dccb,[&]
    {
        Counter(M,V(70,Y*30-70,F+1),V(94,Y*30+70,F+54),Accent,White);for(int I=0;I<3;++I)Ball(M,V(44,Y*(I*70.-40),F+98),V(12,12,12),0xffffff,8,5);
        for(double E:{-52.,112.}){Soft(M,V(34,Y*E,F+16),{44,60,22},0xf0b69c,FRotator::ZeroRotator,5);Soft(M,V(54,Y*E,F+32),{12,60,30},0xf0b69c,FRotator::ZeroRotator,5);}PotPlant(M,V(24,Y*138,F+1),1.2,White,Palm,S.Seed);
    });
    // Floors: glass core, a slab that swings in and out, glass rail, party walls between the rooms.
    for(int I=0;I<Floors;++I)
    {
        const double Z=G+22+I*High,Swing=FMath::Sin(I*1.05+.4)*14;
        {const FSkin Clear(M,ESurf::Glass);RoundBox(M,V(X0+4,-W+16,Z),V(X1-8,W-16,Z+High-8),44,1,Pane,Pane);}
        const V Lo(X0-44+Swing,-W+2-Swing*.4,Z-8),Hi(X1,W-2+Swing*.4,Z);{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,Lo,Hi,58,3,White,0xeceeed);}
        {const FSkin Rail(M,ESurf::Plastic);GlassRail(M,V(Lo.X+3,Lo.Y+3,Z+2),V(Hi.X-3,Hi.Y-3,Z+31),55,0xb9e0ec,White,1<<Back);}
        if(I%2==0){const FSkin Led(M,ESurf::Glow);Loop(M,V(Lo.X,Lo.Y,Z-11),V(Hi.X,Hi.Y,Z-8),58,-5,8,0xffe9c4,0xffe9c4);}
        constexpr int Rooms=5;{const FSkin Party(M,ESurf::Paint);for(int B=0;B<=Rooms;++B){const double Cy=FMath::Lerp(-W+52,W-52,double(B)/Rooms);Soft(M,V(X0-14+Swing*.5,Cy,Z+High*.5-6),{44,6,High-12},B%2?White:Accent,FRotator::ZeroRotator,1.6);}}
        const TGuardValue<int> Simple(M.Detail,0);for(int B=0;B<Rooms;++B)if(Noise(B,I,S.Seed)<.42){const double Cy=FMath::Lerp(-W+52,W-52,(B+.5)/Rooms);const FSpot Small(M,V(X0-18+Swing,Cy,Z),80,.5);if(Noise(I,B,S.Seed+2)<.5)Lounger(M,V::ZeroVector,0,B%2?Coral:Yellow);else Garment(M,V(-6,0,66),2,B%2?Azure:Coral,90,1.5);}
    }
    // Lift tower, roof bar, stars.
    {const FSkin Coat(M,ESurf::Paint);RoundBox(M,V(X1-74,Y*(W-96)-36,G),V(X1+22,Y*(W-96)+36,Top+58),18,4,Accent,Shade(Accent,1.04));}{const V T0(X1-74,Y*(W-96)-36,Top),T1(X1+22,Y*(W-96)+36,Top+58);FlatTop(S,T0,T1,18,Shade(Accent,1.02));const FFace Lf=SideOf(T0,T1,Front);const FSkin Leaf0(M,ESurf::Plastic);Frame(M,Lf,16,44,4,48,2.4,0,2.4,.7,White);Pillow(M,Lf,18.4,41.6,4,45.6,.2,1.2,.5,Shade(Accent,.8));Ball(M,Lf.At(22.6,25,2.4),V(1.5),Alu,8,5);Louvre(M,Lf,50,64,26,44,.6,Pale);for(int D:{Left,Right})Louvre(M,SideOf(T0,T1,D),30,66,18,42,.6,Shade(Accent,.86));}
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(X0-30,-W+8,Top-8),V(X1,W-8,Top+4),58,3,White,0xd9dddd);}
    {const FSkin Rail(M,ESurf::Plastic);GlassRail(M,V(X0-27,-W+11,Top+3),V(X1-3,W-11,Top+34),55,0xb9e0ec,White);}
    if(N>2){Pool(M,V(X0-12,FMath::Min(-Y*(W-40),-Y*(W-190)),Top+2),V(X0+78,FMath::Max(-Y*(W-40),-Y*(W-190)),Top+14),30);S.Lamp(V(X0+30,-Y*(W-115),Top+50),0x7fe6f5,.8);}
    else for(int I=0;I<2;++I)Lounger(M,V(X0+38,-Y*(W-66-I*64.),Top+4),0,I?Coral:Yellow);
    Parasol(M,V(X0+92,-Y*(W-60),Top+4),58,140,White,Accent);Condenser(M,V(X1-44,-Y*(W-46),Top+4));Condenser(M,V(X1-44,-Y*(W-112),Top+4));
    {const double Z=Top+74;SignPosts(M,V(X0+18,-124,Top+4),V(X0+18,124,Top+4),46,Steel);for(int I=0;I<5;++I){GiantStar(M,V(X0+10,(I-2)*62,Z+(I%2?0:4)),N==1?.92:1.04,0,Yellow);S.Blink(V(X0-6,(I-2)*62,Z-38),4.4,0xffe7a0,I*.2);}}
    // Entrance canopy and the pool deck.
    Canopy(S,V(-108,Y*30-88,F+108),V(-4,Y*30+88,F+120),White,White,30,LampWarm);{const FSkin Column(M,ESurf::Plastic);for(double E:{-1.,1.})Lathe(M,V(-90,Y*30+E*64,5),{{9,0,Accent},{7,8,Accent},{7,108,Accent}},10);}{const FSkin Rug(M,ESurf::Cloth);Soft(M,V(-66,Y*30,7),{118,54,4},Coral,FRotator::ZeroRotator,1.4);}
    const double P0=-Y*230,P1=-Y*76;Deck(S,V(-238,FMath::Min(P0,P1),0),V(-26,FMath::Max(P0,P1),12),Decking,false);Pool(M,V(-226,FMath::Min(P0+Y*8,P1-Y*54),12),V(-64,FMath::Max(P0+Y*8,P1-Y*54),22),36);RubberRing(M,V(-150,-Y*176,23),17,6.5,Yellow,White);RubberRing(M,V(-186,-Y*150,23),15,6,0xff9ebb,White);
    for(int I=0;I<2;++I)Lounger(M,V(-172+I*100,P1-Y*28,12),0,I%2?Yellow:Coral);Parasol(M,V(-46,-Y*204,12),62,166,White,Accent);PotPlant(M,V(-46,-Y*112,12),1.4,White,Palm,S.Seed);
    PotPlant(M,S.Floor(-140,Y*128,5),1.75,White,Palm,S.Seed+1);PotPlant(M,S.Floor(-132,-Y*52,5),1.75,White,Palm,S.Seed+3);Car(M,S.Floor(-140,Y*(N>1?196:188),5),180,White);Planter(M,S.Floor(-226,Y*116,5),{120,30,28},90,White,Bloom,S.Seed+4,Yellow);
    Flags(S,S.Floor(-226,-Y*62,5),V(0,Y*17,0),{Coral,Yellow,Azure},214);
    S.Lamp(V(-90,Y*30,100),LampWarm,1.4);S.Lamp(V(-140,-Y*160,50),0x7fe6f5,1);S.Lamp(V(X0-60,0,Top+70),0xffe2a0,1);
}

void OceanPark(FSite& S)
{
    // A hall under a wave of white roof, a porthole big enough to walk through, and a whale on top.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;constexpr C SeaBlue=0x2f8fd8;
    const double X0=-20,X1=N>1?222:208,W=N==1?186:212,H=N==1?176:N==2?192:210;S.Reach(H);
    Pavement(S,-243,243,-243,243,0xd3e4ea,0xa9d3e0,3,46);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    const double Gate=Y*(W-84);const C Body=S.Style==0?C(0xe8f5fa):L.Wall;FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,Body,L.Frame);Q.Round=30;Q.Band=S.Style<2?36:0;Q.BandPaint=SeaBlue;Q.Holes[Front].Add({Gate,0,120,140,EHole::Store,0,Gate});
    for(int D:{Left,Right}){Q.Holes[D].Add({X0+86,54,96,70});Q.Holes[D].Add({X1-52,54,62,70});}Q.Holes[Back].Add({-Y*90,0,110,130,EHole::Shutter,SeaBlue});Q.Holes[Back].Add({Y*80,0,70,140,EHole::Door});Raise(S,Q);
    // Wave roof: a thick white sheet that rises and falls along the front.
    const double A0=-W-22,A1=W+22,B0=X0-40,B1=FMath::Min(X1+18,246.);const double Swell=N==1?46:58;
    auto Crest=[&](double X,double Yy){const double T=(Yy-A0)/(A1-A0)*Y+(Y<0?1:0),U=(X-B0)/(B1-B0);return H+14+(FMath::Sin(T*PI*2.1+.5)*.5+.5)*Swell*(1.-.25*U)+(N>2?18*FMath::Sin(T*PI):0);};
    if(S.Stage>=2)
    {
        constexpr int NY=36,NX=6;const FSkin Shell(M,S.Done()?ESurf::Paint:ESurf::Concrete);auto Px=[&](int I){return FMath::Lerp(B0,B1,double(I)/NX);};auto Py=[&](int J){return FMath::Lerp(A0,A1,double(J)/NY);};
        for(int Under=0;Under<2;++Under)
        {
            const int Base=M.Pos.Num();for(int J=0;J<=NY;++J)for(int I=0;I<=NX;++I)
            {
                const double X=Px(I),Yy=Py(J);const V Nn=V(-(Crest(X+4,Yy)-Crest(X-4,Yy))/8,-(Crest(X,Yy+4)-Crest(X,Yy-4))/8,1).GetSafeNormal()*(Under?-1:1);
                M.Vertex(V(X,Yy,Crest(X,Yy)-(Under?13:0)),Nn,Under?C(0x9fd0e6):Vary(0xeef2f2,J/3,0,S.Seed,.022));
            }
            for(int J=0;J<NY;++J)for(int I=0;I<NX;++I){const int A=Base+J*(NX+1)+I;if(Under){M.TriangleIndex(A,A+NX+2,A+1);M.TriangleIndex(A,A+NX+1,A+NX+2);}else {M.TriangleIndex(A,A+1,A+NX+2);M.TriangleIndex(A,A+NX+2,A+NX+1);}}
        }
        auto Edge=[&](V A,V B){Face(M,V(A.X,A.Y,Crest(A.X,A.Y)-13),V(B.X,B.Y,Crest(B.X,B.Y)-13),V(B.X,B.Y,Crest(B.X,B.Y)),V(A.X,A.Y,Crest(A.X,A.Y)),White);};
        for(int J=0;J<NY;++J){Edge(V(B0,Py(J+1),0),V(B0,Py(J),0));Edge(V(B1,Py(J),0),V(B1,Py(J+1),0));}for(int I=0;I<NX;++I){Edge(V(Px(I),A0,0),V(Px(I+1),A0,0));Edge(V(Px(I+1),A1,0),V(Px(I),A1,0));}
        if(S.Done())
        {
            // Glass fills the gap between wall and wave, a lit edge follows the front.
            {const FSkin Clear(M,ESurf::Glass);auto Fill=[&](V A,V B,int Cells){for(int I=0;I<Cells;++I){const V P0=FMath::Lerp(A,B,double(I)/Cells),P1=FMath::Lerp(A,B,double(I+1)/Cells);Face(M,V(P0.X,P0.Y,H-2),V(P1.X,P1.Y,H-2),V(P1.X,P1.Y,Crest(P1.X,P1.Y)-12),V(P0.X,P0.Y,Crest(P0.X,P0.Y)-12),Shade(Pane,.85),Shade(Pane,.85),Pane,Pane);}};
             const double E=10;Fill(V(X0+E,W-E,0),V(X0+E,-W+E,0),10);Fill(V(X1-E,-W+E,0),V(X1-E,W-E,0),8);Fill(V(X0+E,-W+E,0),V(X1-E,-W+E,0),4);Fill(V(X1-E,W-E,0),V(X0+E,W-E,0),4);}
            // The sheets run from the front to the back and lock together in raised seams, clips hold them, a trim closes the open ends.
            {const FSkin Metal0(M,ESurf::Plastic);for(int J=0;J<=NY;J+=3){const double Yy=FMath::Clamp(Py(J),A0+3,A1-3);TArray<V,TInlineAllocator<10>> Fold;for(int I=0;I<=NX;++I)Fold.Add(V(FMath::Clamp(Px(I),B0+2,B1-2),Yy,Crest(Px(I),Yy)+1.2));Pipe(M,Fold,1.7,0xdfe6e8,5);if(J&&J<NY)for(double U:{.22,.5,.78}){const double X=FMath::Lerp(B0,B1,U);Soft(M,V(X,Yy,Crest(X,Yy)+1.8),{6,8,3},0xc3cdd0,FRotator::ZeroRotator,.8);}}
             for(double Yy:{A0+1,A1-1}){TArray<V,TInlineAllocator<10>> Side0;for(int I=0;I<=NX;++I)Side0.Add(V(Px(I),Yy,Crest(Px(I),Yy)-5));Pipe(M,Side0,6.6,White,7);}TArray<V,TInlineAllocator<40>> Rear;for(int J=0;J<=NY;++J)Rear.Add(V(B1+3,Py(J),Crest(B1,Py(J))-4));Pipe(M,Rear,6,0xcfd8da,6);}
            TArray<V,TInlineAllocator<40>> Rim;for(int J=0;J<=NY;++J)Rim.Add(V(B0-1,Py(J),Crest(B0,Py(J))-7));{const FSkin Skin0(M,ESurf::Plastic);Pipe(M,Rim,8,White,6);}for(V& E:Rim)E+=V(-6,0,-4);Neon(M,Rim,3,0x7fe0ff);
        }
    }
    if(!S.Done())return;
    Parapet(S,V(X0,-W,0),V(X1,W,H+1),4,Body,White,0xc7d4d8,30);
    // Porthole tank.
    {
        const double R0=N==1?64:73;const FSpot Spot(M,V(X0-3,-Y*(W-(N==1?116:122)),F+R0+16));
        {const FSkin Shell(M,ESurf::Metal);TArray<V,TInlineAllocator<26>> Rim;for(int I=0;I<=24;++I){const double A=I*PI/12;Rim.Add(V(0,FMath::Sin(A)*(R0+7),FMath::Cos(A)*(R0+7)));}Pipe(M,Rim,9,SeaBlue,7);for(int I=0;I<12;++I){const double A=I*PI/6;Spark(M,V(-8,FMath::Sin(A)*(R0+7),FMath::Cos(A)*(R0+7)),4.4,White);}}
        const FSkin Water(M,ESurf::Glow);const int I0=M.Vertex(V(-2,0,0),V(-1,0,0),0x3fb0dc);for(int I=0;I<24;++I){const double A=I*PI/12;M.Vertex(V(-2,FMath::Sin(A)*R0,FMath::Cos(A)*R0),V(-1,0,0),Mix(0x1b5f9e,0x5fd0e8,FMath::Cos(A)*.5+.5));}for(int I=0;I<24;++I)M.TriangleIndex(I0,I0+1+I,I0+1+(I+1)%24);
        for(int I=0;I<7;++I)Spark(M,V(-5,(Noise(I,4,S.Seed)-.5)*R0,-R0*.6+I*R0*.2),2.6+I%3,0xd8f6fc);for(int I=0;I<6;++I){const double Yy=(I-2.5)*R0*.24;Worm(M,{{V(-4,Yy,-R0*.86+FMath::Abs(I-2.5)*4),4,0x2f9f6a},{V(-5,Yy+4,-R0*.6),3.4,0x3fbf7a},{V(-5,Yy-3,-R0*.38),.2,0x6fdc92}},5);}
        S.Lamp(V(-60,0,0),0x6fd6f5,1.3);
    }
    Room(S,V(X0+12,Gate-62,F+1),V(X0+120,Gate+62,F+142),0xbfe6f5,0x6fa9c6,[&]{Counter(M,V(X0+62,Gate-34,F+1),V(X0+84,Gate+34,F+58),SeaBlue,White);Register(M,V(X0+72,Gate,F+58),0);LiveTank(M,V(X0+104,Gate,F),0,{30,96,96},1,S.Seed);for(int I=0;I<2;++I)Plush(M,V(X0+44,Gate-44+I*88.,F+20),0,.9,0x7fb6e8);});
    {const double Cy=-Y*(N==1?16:30);GiantWhale(M,V(96,Cy,Crest(96,Cy)-16),N==1?1.12:N==2?1.28:1.46,Y>0?0:180,0x3f8fe0);}
    if(N>1)
    {
        // A tall tank out front.
        const FSpot Whole(M,V::ZeroVector);const V At(X0-60,Y*(W-196),4);const double Tall=N>2?178:134;{const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{0,0,SeaBlue},{44,0,SeaBlue},{44,16,SeaBlue},{38,20,White}},18);Lathe(M,At+V(0,0,18+Tall),{{38,0,White},{46,3,SeaBlue},{46,16,SeaBlue},{0,18,White}},18);}
        const FSkin Water(M,ESurf::Glow);Lathe(M,At+V(0,0,20),{{38,0,0x1f74b4},{38,Tall*.5,0x3fa9d8},{38,Tall,0x7fdcee}},18);
        for(int I=0;I<10;++I)Spark(M,At+Rad(I*1.7,39,28+I*Tall/11),3,0xd8f6fc);S.Lamp(At+V(-60,0,90),0x6fd6f5,1);
    }
    {const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);LightBox(S,Fr,Fr.Map(Gate),160,84,26,Coral,White,3);}
    // Plaza: penguins in a row, ticket rail, ice cream.
    for(int I=0;I<4;++I)
    {
        const FSpot Pen(M,S.Floor(-150+I*24,Y*(214-I*6.),5),-20+I*9,.9+I%2*.16);constexpr C Coat=0x2f3b4a;const FSkin Shell(M,ESurf::Plastic);M.Oval(V(0,0,19),V(12,13,19),Coat,8,6);M.Oval(V(-4,0,18),V(9.4,10,16),White,8,5);Ball(M,V(-1,0,40),V(10),Coat,8,5);Worm(M,{{V(-9,0,39),3,Yellow},{V(-17,0,37),.2,Yellow}},5);
        for(double E:{-1.,1.}){Spark(M,V(-9.4,E*3.6,43),1.8,White);Ball(M,V(-5,E*6,2),V(7,4.6,2.6),Yellow,6,3);Worm(M,{{V(0,E*11,28),3.6,Coat},{V(-2,E*17,16),3,Coat},{V(-3,E*18,10),.2,Coat}},5);}
    }
    {const V Lane[3]={S.Floor(-92,Gate-Y*66,5),S.Floor(-92,Gate,5),S.Floor(-92,Gate+Y*50,5)};QueueRail(M,MakeArrayView(Lane,3),Azure);}BenchSeat(M,S.Floor(-196,-Y*26,5),0,White,SeaBlue);IceFreezer(M,S.Floor(-120,-Y*210,5),0,Coral);Parasol(M,S.Floor(-150,-Y*166,5),70,170,Azure,White);
    Planter(M,S.Floor(-222,Y*96,5),{96,30,28},90,White,Reeds,S.Seed);LitterBin(M,S.Floor(-210,-Y*96,5),0,SeaBlue);ABoard(M,S.Floor(-170,Y*132,5),0,SeaBlue,3);if(N>2)StringLights(S,V(X0-38,-W,H-10),V(X0-38,W,H-10),20,16,0xa9e8ff);
    S.Gift(S.Floor(-206,Y*30,5));S.Lamp(V(X0-60,Gate,130),LampWarm,1);
}

// What swims behind the porthole and in the tall tank out front. IslandMuseum.cpp says who lives there.
void OceanLife(FSite& S,double Time)
{
    Batch& M=S.M;const double Y=S.Side,X0=-20;const int N=S.Level;constexpr double F=8;const double W=N==1?186:212,R0=N==1?64:73;
    static const FIntPoint Usual[]={{20,520},{5,240},{9,300},{12,260},{24,320}};
    const auto& Mine=FishExhibit();const FIntPoint* Who=Mine.Num()?Mine.GetData():Usual;const int Count=Mine.Num()?Mine.Num():5;
    // Everybody gets a turn at the window.
    auto Turn=[&](int Slot,double Long,double& Shown){const double U=Time/Long+Slot*.37;const int K=FMath::FloorToInt(U);const double Part=U-K;Shown=FMath::SmoothStep(0.,.06,Part)*(1-FMath::SmoothStep(.94,1.,Part));return Who[(K*5+Slot*(Count>7?3:1))%Count];};
    {
        const FSpot Spot(M,V(X0-3,-Y*(W-(N==1?116:122)),F+R0+16));const int Slots=FMath::Min(Count,5);
        for(int I=0;I<Slots;++I)
        {
            double Shown=1;const FIntPoint Q=Turn(I,17+I*2.,Shown);const double A=Time*(.42+.05*I)+I*1.26,Size=(21+FMath::Min(25.,Q.Y*.017))*Shown,Yy=FMath::Cos(A)*R0*.46,Zz=FMath::Sin(A*1.31+I)*R0*.40+(I-2)*5;if(Shown<.03)continue;
            FFishPose Pose;Pose.Fine=false;Pose.Swim=Time*6.5+I*2;Pose.Fins=Time*3+I;const double Way=FMath::Sin(A)>0?-90:90;
            DrawFish(M,Q.X,FTransform(FRotator(FMath::Cos(A*1.31+I)*(Way>0?9:-9),Way,LiesFlat(Q.X)?(Way>0?-62:62):0),V(-8-I*1.2,Yy,Zz),V(1,.5,1)),Size,Pose);
        }
    }
    if(N>1)
    {
        const V At(X0-60,Y*(W-196),24);const double Tall=N>2?178:134;const int Slots=FMath::Min(Count,N>2?5:4);
        for(int I=0;I<Slots;++I)
        {
            double Shown=1;const FIntPoint Q=Turn(I+7,23,Shown);const double Side=I%2?1:-1,A=Side*Time*.45+I*1.5,Size=(20+FMath::Min(20.,Q.Y*.014))*Shown;if(Shown<.03)continue;
            FFishPose Pose;Pose.Fine=false;Pose.Swim=Time*6+I;Pose.Fins=Time*3+I;Pose.Curl=Side*.4;
            DrawFish(M,Q.X,FTransform(FRotator(0,FMath::RadiansToDegrees(A)+90*Side,0),At+Rad(A,41,22+(I+.4)*(Tall-34)/Slots+5*FMath::Sin(Time*.8+I)),V(1,.42,1)),Size,Pose);
        }
    }
}

void BathingBeach(FSite& S)
{
    // Parasols in pairs, the lifeguard on stilts, a rack of rubber rings.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Pad(S,-243,243,-243,243,Sand,ESurf::Soil,26);
    if(!S.Done()){S.Bulk+=V(-60,-60,0);S.Bulk+=V(60,60,90);return;}
    auto At=[&](double X,double Yy,double Z=5){return S.Floor(X,Y*Yy,Z);};static constexpr C Pairs[][2]={{Coral,White},{Azure,White},{Yellow,White},{Teal,White}};
    // Boards from the back to the water line.
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<15;++I)Soft(M,At(218-I*31,22,4),{26,64,6},Vary(Decking,I,1,S.Seed,.05),FRotator(0,(Noise(I,2,S.Seed)-.5)*4,0),1.5);}
    LifeguardTower(S,At(94,-150,4),0);
    const P Spots[]={{-150,-160},{-140,-54},{-150,128},{20,112}};
    for(int I=0;I<(N==1?3:4);++I)
    {
        const V Q=At(Spots[I].X,Spots[I].Y);const auto& K=Pairs[(I+S.Pick(3,4))%4];for(double E:{-1.,1.})Lounger(M,Q+V(0,E*34,0),(Noise(I,int(E)+2,S.Seed)-.5)*10,E>0?K[0]:C(White),White);Parasol(M,Q+V(26,0,0),88,188,K[0],K[1],-6);
        const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(-24,0,9),{22,18,18},K[0],FRotator(0,12,0),4);Soft(M,Q+V(-24,0,19),{24,20,5},White,FRotator(0,12,0),2);
    }
    // Ring stand. A flamingo float leans against it.
    {
        const FSpot Stand(M,At(196,140),0);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-72.,72.})Rod(M,V(0,E,-4),V(0,E,150),4,White,6);for(double Z:{66.,140.})Rod(M,V(0,-72,Z),V(0,72,Z),3.4,White,6);
        constexpr C Rings[]={Coral,Yellow,Azure,0xff9ebb,Teal,0xa98be6};for(int R=0;R<2;++R)for(int I=0;I<3;++I)RubberRing(M,V(-10,(I-1)*46,R?112.:38.),16,6.4,Rings[R*3+I],White,FRotator(82,0,0));
        const FSpot Float(M,V(-50,Y*30,10),-30,1.3);constexpr C Pink=0xff8fb4;RubberRing(M,V::ZeroVector,22,9.5,Pink,Pink);Worm(M,Curve({{V(-20,0,6),7,Pink},{V(-32,0,26),5.6,Pink},{V(-24,0,48),5,Pink},{V(-34,0,60),7.6,Pink}},2),7);Worm(M,{{V(-40,0,60),4.4,White},{V(-49,0,53),2.4,Ink}},6);for(double E:{-1.,1.})Spark(M,V(-37,E*6.4,63),1.8,Ink);
    }
    // Showers.
    {const V Q=At(208,-20);{const FSkin Slab0(M,ESurf::Concrete);Soft(M,Q+V(-16,0,1),{76,110,8},Pale);}const FSkin Metal0(M,ESurf::Metal);for(double E:{-28.,28.}){Pipe(M,{Q+V(4,E,4),Q+V(4,E,168),Q+V(-6,E,178),Q+V(-26,E,176)},3.6,Alu,6);Lathe(M,Q+V(-28,E,168),{{12,0,Steel},{10,5,Alu},{0,7,Alu}},8);Spark(M,Q+V(-1,E,96),4,Coral);}}
    // A ball, a sandcastle, a bucket.
    {const FSkin Shell(M,ESurf::Plastic);const V Q=At(-56,52,18);constexpr C Slices[]={Coral,White,Yellow,White,Azure,White};for(int I=0;I<6;++I){const double A=I*PI/3,B=(I+1)*PI/3;for(int J=0;J<4;++J){auto Pt0=[&](double T,int R){const double E=-PI*.5+R*PI/4;return Q+V(FMath::Cos(T)*FMath::Cos(E),FMath::Sin(T)*FMath::Cos(E),FMath::Sin(E))*15;};const int Base=M.Pos.Num();for(const V& P0:{Pt0(A,J),Pt0(B,J),Pt0(B,J+1),Pt0(A,J+1)})M.Vertex(P0,(P0-Q).GetSafeNormal(),Slices[I]);M.TriangleIndex(Base,Base+1,Base+2);M.TriangleIndex(Base,Base+2,Base+3);}}}
    {const FSkin Sand0(M,ESurf::Soil);const V Q=At(-216,-104,2);for(int I=0;I<4;++I)Lathe(M,Q+V((I/2)*30.-15,(I%2)*30.-15,0),{{12,0,0xe3c994},{9,24,0xecd6a6},{11,26,0xecd6a6},{11,31,0xecd6a6},{0,31,0xecd6a6}},8);Soft(M,Q+V(0,0,8),{40,40,16},0xe3c994,FRotator::ZeroRotator,3);Bucket(M,Q+V(-4,40,2),Azure,.8);}
    if(N>1)
    {
        // Beach bar.
        const FSpot Bar(M,At(150,46,4));Counter(M,V(-26,-50,0),V(6,50,64),Teal,White);{const FSkin Post(M,ESurf::Plastic);for(double A:{-30.,34.})for(double B:{-54.,54.})Rod(M,V(A,B,0),V(A,B,150),3.4,White,6);}Canopy(S,V(-52,-68,148),V(48,68,158),Coral,White,12,LampWarm);WallShelf(M,SideOf(V(32,-48,0),V(34,48,140),Front),4,92,70,2,30,S.Seed,1.2,White);for(int I=0;I<3;++I)BarStool(M,V(-52,-34+I*34,0),I%2?Coral:Yellow);
        const FSkin Shine(M,ESurf::Glow);SignIcon(M,SideOf(V(-52,-68,148),V(48,68,158),Front),68,30,2,42,1,Coral);S.Lamp(V(-50,0,130),LampWarm,1.1);
    }
    if(N>2)
    {
        // Volleyball net, and boards to rent.
        const FSkin Metal0(M,ESurf::Plastic);const V N0=At(-34,-236,0),N1=At(-34,-108,0);for(const V& Q:{N0,N1})Rod(M,Q,Q+V(0,0,122),3.8,Yellow,6);for(int I=0;I<=9;++I){const V Q=FMath::Lerp(N0,N1,I/9.)+V(0,0,118);Rod(M,Q,Q-V(0,0,44),1,White,3);}for(int I=0;I<4;++I)Rod(M,N0+V(0,0,118-I*14.6),N1+V(0,0,118-I*14.6),I==0?2.2:1,White,3);
        StringLights(S,At(94,-104,196),At(150,-20,164),14,9);SurfBoard(M,At(222,226,2),140,FRotator(-6,0,5),Azure,White);SurfBoard(M,At(60,212,2),132,FRotator(-6,0,-3),Yellow,Coral);
    }
    S.Lamp(At(60,-150,190),LampWarm,.8);
}

void Campsite(FSite& S)
{
    // Dome tents round a fire, fairy lights between the poles. Later a camper van moves in.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Lawn(S,-243,243,-243,243,10);
    if(!S.Done()){S.Bulk+=V(-80,-80,0);S.Bulk+=V(80,80,80);return;}
    auto At=[&](double X,double Yy,double Z=4){return S.Floor(X,Y*Yy,Z);};
    constexpr double Fx=-92,Fy=-26;{const FSkin Grit(M,ESurf::Soil);RoundBox(M,At(Fx,Fy,-6)-V(78,78,0),At(Fx,Fy,3)+V(78,78,0),76,2,0xcdbb95,0xd8c8a3,5);}
    FireBowl(S,At(Fx,Fy,5));for(int I=0;I<4;++I){const double A=95+I*78.;CampChair(M,At(Fx,Fy,5)+V(FMath::Cos(FMath::DegreesToRadians(A)),Y*FMath::Sin(FMath::DegreesToRadians(A)),0)*62,Y*A,I%2?Azure:Coral);}
    struct FPitch{double X,Yy,Turn,R;C A,B;};const FPitch Pitches[]={{N>1?44.:74.,-146,30,72,0xff8a3d,0xfff0d2},{126,88,-14,82,0x3f9fd8,0xf4f8f9},{-122,166,-34,58,Yellow,0xfff6dc}};
    for(int I=0;I<(N==1?2:3);++I)
    {
        const auto& T=Pitches[I];const V Q=At(T.X,T.Yy,3);{const FSkin Tarp(M,ESurf::Cloth);RoundBox(M,Q-V(T.R*1.24,T.R*1.14,5),Q+V(T.R*1.24,T.R*1.14,1),16,1,0x7f8f8a,0x8b9a94);}
        DomeTent(M,Q,Y*T.Turn,T.R,T.A,T.B);S.Lamp(Q+Rad(FMath::DegreesToRadians(Y*T.Turn+180),T.R+30,50),0xffcf8a,.6);
    }
    // Poles with fairy lights.
    const V Poles[]={At(-226,-206,0),At(-20,-232,0),At(-228,86,0),At(-14,196,0)},Up(0,0,172);{const FSkin Wood0(M,ESurf::Wood);for(const V& Q:Poles)Rod(M,Q,Q+V(0,0,176),4,Panel,6);}
    StringLights(S,Poles[0]+Up,Poles[1]+Up,22,13);StringLights(S,Poles[1]+Up,Poles[3]+Up,34,20);StringLights(S,Poles[0]+Up,Poles[2]+Up,26,16);StringLights(S,Poles[2]+Up,Poles[3]+Up,20,13);
    // Cool box, guitar, firewood, bike.
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,At(-186,-134,15),{34,46,28},Azure,FRotator(0,14*Y,0),5);Soft(M,At(-186,-134,31),{36,48,7},White,FRotator(0,14*Y,0),3);}
    {const FSpot Guitar(M,At(-34,-84,6),FRotator(-20,20*Y,0));const FSkin Wood0(M,ESurf::Wood);M.Oval(V(0,0,14),V(6,15,14),0xd98f45,9,5);M.Oval(V(0,0,34),V(5,11,11),0xd98f45,9,5);Rod(M,V(0,0,40),V(0,0,84),2.6,0x6b4630,5);Soft(M,V(0,0,87),{4,9,12},0x6b4630);Ball(M,V(-5,0,24),V(1.6,5,5),Ink,8,3);}
    {const FSkin Wood0(M,ESurf::Wood);for(int R=0;R<3;++R)for(int I=0;I<4-R;++I){const V Q=At(6,-20+I*17.+R*8.5,12+R*14.);Rod(M,Q-V(26,0,0),Q+V(26,0,0),8,Vary(0x9a6a42,I,R,S.Seed),7);Lathe(M,Q-V(26.4,0,0),{{1,0,0xe0bd8a},{7,.5,0xd0a873}},7);}}
    EBike(M,At(214,214,3),Y*20,Yellow);
    if(N>1){Van(M,At(194,-128,3),90,0xf3e6cf,Coral,0,true);{const double E0=FMath::Min(Y*-60,Y*30),E1=FMath::Max(Y*-60,Y*30);const V Lift0=At(100,-16,0);auto Pt0=[&](double X,double Yy,double Z){return V(X,Yy,Lift0.Z+Z);};ShadeSail(M,Pt0(68,E0,116),Pt0(150,E0,130),Pt0(150,E1,130),Pt0(68,E1,116),5,Coral);const FSkin Pole(M,ESurf::Metal);for(double E:{E0,E1})Rod(M,Pt0(68,E,0),Pt0(68,E,118),2.2,White,5);}TableSet(M,At(100,-16,4),20,Panel,Teal,2,3);}
    if(N>2)
    {
        // A hammock between two posts.
        const V A=At(18,226,0),B=At(-104,234,0);{const FSkin Wood0(M,ESurf::Wood);for(const V& Q:{A,B})Rod(M,Q,Q+V(0,0,112),5,Panel,6);}const FSkin Cloth0(M,ESurf::Cloth);const V D=(B-A).GetSafeNormal(),O(-D.Y,D.X,0);
        auto Q=[&](double T,double E){return FMath::Lerp(A,B,.1+T*.8)+O*E*26*FMath::Sin(PI*(.12+.76*T))+V(0,0,92-50*FMath::Sin(PI*T)+FMath::Abs(E)*12);};
        for(int I=0;I<5;++I){const double T0=I/5.,T1=(I+1)/5.;Flap(M,Q(T0,-1),Q(T1,-1),Q(T1,0),Q(T0,0),I%2?Coral:White,.1,.2);Flap(M,Q(T0,0),Q(T1,0),Q(T1,1),Q(T0,1),I%2?Coral:White,.2,.1);}
    }
    S.Gift(At(-200,30,4));
}

void SurfClub(FSite& S)
{
    // Timber hut under a breaking wave, boards in the rack, wetsuits drying.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=12,H=196,Up=124;constexpr C Lagoon=0x25bfc6,DeepSea=0x1479a8;const double X0=16,X1=N>1?214:200,W=N==1?142:178;S.Reach(H+(N>2?Up:0));
    Pad(S,-243,243,-243,243,Sand,ESurf::Soil,18);Deck(S,V(-120,-W-40,0),V(X0,W+40,F),Decking,true);Footing(S,V(X0,-W,F),V(X1,W,F),6,Shade(Decking,.8));
    const bool Beachy=S.Style==0;const C Wall=Beachy?C(0xe9f3f3):L.Wall;const double Gate=-Y*(W-104);
    FMass Q(V(X0,-W,F),V(X1,W,H),Beachy?EWall::Board:L.Skin,Wall,Beachy?C(Teal):L.Frame);Q.Holes[Front].Add({Gate,0,170,144,EHole::Store,0,Gate-Y*24});Q.Holes[Front].Add({Y*(W-58),62,84,76,EHole::Open});Q.Holes[Left].Add({X0+70,56,74,66});Q.Holes[Right].Add({X0+70,56,74,66});Q.Holes[Back].Add({0,0,120,140,EHole::Shutter,Teal});Raise(S,Q);
    Parapet(S,V(X0,-W,0),V(X1,W,H),14,Wall,Teal,0xcfd6d6,2);const double Bx=134;
    if(N>2){Storey(S,V(Bx,-W+8,H-12),V(X1,W-8,H+Up),L.Skin2,L.Wall2,EHole::Slide,3,8,98);Parapet(S,V(Bx,-W+8,0),V(X1,W-8,H+Up),10,L.Wall2,White,0xcfd6d6);}
    if(!S.Done())return;
    const V In(X0+12,-W+9,F+1),Out(X1-60,W-9,152);
    Room(S,In,Out,0xf6ead2,0xc99a67,[&]
    {
        const FFace B=InnerWall(In,Out,Back);for(int I=0;I<6;++I)SurfBoard(M,B.At(B.Map(Gate)-66+I*26,12,12),118,FRotator::ZeroRotator,I%3==0?Coral:I%3==1?Yellow:Azure,White);
        {const FSkin Metal0(M,ESurf::Metal);Rod(M,V(X0+62,Gate-Y*70,F+106),V(X0+62,Gate+Y*50,F+106),2.4,Alu,5);}for(int I=0;I<6;++I)Garment(M,V(X0+62,Gate-Y*(60-I*20.),F+104),I%2?3:0,I%2?C(Ink):I%3?C(Coral):C(Teal),90,1.5);
        Counter(M,V(X0+30,FMath::Min(Y*(W-102),Y*(W-20)),F+1),V(X0+52,FMath::Max(Y*(W-102),Y*(W-20)),F+58),Teal,White);Register(M,V(X0+40,Y*(W-44),F+58),0);WallShelf(M,B,B.Map(Y*(W-58))-44,B.Map(Y*(W-58))+44,50,3,28,S.Seed,1.2,White);
    });
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);const double Hatch=Fr.Map(Y*(W-58));{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(X0-26,Y*(W-58)-50,F+54),V(X0+6,Y*(W-58)+50,F+61),6,2,White,White);}
    Awning(S,Fr.At(Hatch-54,150,2),Fr.At(Hatch+54,150,2),44,18,Coral,White,6);Canopy(S,V(X0-52,Gate-96,F+150),V(X0+4,Gate+96,F+159),Teal,White,7,LampWarm);
    // The wave stands on a lit plinth that reaches over the front.
    {
        const double Size=N==1?1.04:N==2?1.2:1.3;const V Seat(X0+36,0,H+8);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(X0-28,-104*Size,H-6),V(X0+36+72*Size,104*Size,H+9),16,3,White,White);}{const FSkin Shine(M,ESurf::Glow);Loop(M,V(X0-28,-104*Size,H-3),V(X0+36+72*Size,104*Size,H+3),16,1.6,1,0x8ff0f4,0x8ff0f4);}
        GiantWave(M,Seat,Size,0,Lagoon,DeepSea);SurfBoard(M,Seat+V(46,Y*40,122)*Size,140*Size,FRotator(-84,180+Y*16,0),Yellow,Coral);
        {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<9;++I)Ball(M,Seat+V(-60-I%3*9,(I-4)*24,92+I*5%4*9)*Size,V(3.4+I%3),White,9,6);}for(int I=0;I<8;++I)S.Blink(V(X0-32,(I-3.5)*27*Size,H+1),4,0x9feaf2,I*.125);
    }
    if(N==2)Terrace(S,V(Bx+6,-W+10,H-13),V(X1-10,W-10,H-13),2|4|8,White,2,Teal,White);if(N>2){Terrace(S,V(Bx+6,-W+16,H+Up-9),V(X1-8,W-16,H+Up-9),15,White,3,Teal,White);StringLights(S,V(-116,-W-36,150),V(-116,W+36,150),18,14);for(double E:{-1.,1.})Rod(M,V(-116,E*(W+36),F),V(-116,E*(W+36),152),2.6,White,5);}
    // Rental boards in a rack out front.
    {
        const V R0=S.Floor(-176,-Y*(W-10),4),R1=S.Floor(-176,Y*(W-112),4);{const FSkin Wood0(M,ESurf::Wood);for(double T:{0.,1.}){const V Q0=FMath::Lerp(R0,R1,T);Rod(M,Q0,Q0+V(20,0,92),4.4,Panel,6);}Rod(M,R0+V(16,0,74),R1+V(16,0,74),4,Panel,6);Rod(M,R0+V(4,0,22),R1+V(4,0,22),4,Panel,6);}
        constexpr C Boards[][2]={{Coral,White},{Yellow,Teal},{Azure,White},{White,Coral},{Teal,Yellow},{0xff9ebb,White},{0xa98be6,Yellow}};const int Count=N==1?5:7;for(int I=0;I<Count;++I)SurfBoard(M,FMath::Lerp(R0,R1,(I+.5)/Count)-V(4,0,0),142+(I*37)%26,FRotator(-9,0,(Noise(I,1,S.Seed)-.5)*5),Boards[(I+S.Seed)%7][0],Boards[(I+S.Seed)%7][1]);
    }
    {const FSpot Whole(M,V::ZeroVector);{const FSkin Metal0(M,ESurf::Metal);for(double T:{22.,-66.})Rod(M,V(-92,Y*(W+T),F),V(-92,Y*(W+T),F+112),3,White,5);Rod(M,V(-92,Y*(W+22),F+110),V(-92,Y*(W-66),F+110),2.4,White,5);}for(int I=0;I<4;++I)Garment(M,V(-92,Y*(W+6-I*20.),F+108),I%2?1:0,I%2?C(Ink):I?C(Coral):C(Azure),0,1.3);}
    if(N==1)Car(M,S.Floor(-60,Y*214,4),Y*4,Yellow,1);{const FSkin Metal0(M,ESurf::Metal);const V Q0=S.Floor(150,-Y*(W+44),0);Pipe(M,{Q0,Q0+V(0,0,160),Q0+V(-12,0,170),Q0+V(-32,0,168)},3.6,Alu,6);}
    BenchSeat(M,V(-84,Y*4,F),0,Panel);PotPlant(M,V(X0-20,Y*(W-120),F),1.35,White,Palm,S.Seed);ABoard(M,S.Floor(-206,Y*(W-70),4),0,Teal,6);
    S.Lamp(V(X0-50,Gate,130),LampWarm,1.2);S.Lamp(V(X0-60,0,H+60),0x8fe8f0,1);
}

void StarCinema(FSite& S)
{
    // Big screen at the back, beanbags on the turf, a popcorn box you can see from the pier.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;Pad(S,-243,243,-243,243,0x5b666d,ESurf::Asphalt);const double Wide=N==1?300:N==2?344:392,Tall=Wide*.5,Low=N==1?58:66,X=196;
    {const FSkin Turf(M,ESurf::Soil);RoundBox(M,S.Floor(-214,0,2)-V(0,206,4),S.Floor(92,0,7)+V(0,206,0),26,2,0x5fae52,0x72c25c);}S.Reach(Low+Tall);
    // Truss, frame, picture.
    {
        const FSkin Metal0(M,ESurf::Metal);const double Up=FMath::Min(S.Cut,Low+Tall+20),Step=(Low+Tall)/6;
        for(double E:{-1.,1.}){const V A(X+10,E*(Wide*.5+6),-6);for(double D:{-9.,9.})for(double B:{-9.,9.})Rod(M,A+V(D,B,0),A+V(D,B,Up),2.8,Steel,4);for(int I=0;I<6;++I)if(I*Step+30<S.Cut){Rod(M,A+V(-9,-9,I*Step),A+V(-9,9,(I+1)*Step),1.8,Steel,3);Rod(M,A+V(9,-9,I*Step),A+V(-9,-9,(I+1)*Step),1.8,Steel,3);}Rod(M,A+V(40,0,0),A+V(4,0,Up*.7),3.4,Steel,4);}
    }
    S.Bulk+=V(X-10,-Wide*.5,0);S.Bulk+=V(X+20,Wide*.5,Low+Tall);if(!S.Done())return;
    {
        const FSpot Screen(M,V(X,0,Low));{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(6,0,Tall*.5),{12,Wide+18,Tall+18},Ink,FRotator::ZeroRotator,4);}
        const FFace F{V(-.6,Wide*.5,0),V(0,-1,0),V(-1,0,0)};const FSkin Shine(M,ESurf::Glow);
        // Tonight: a boat, a whale and a very large moon.
        for(int I=0;I<4;++I){const C A=Mix(0xffb35c,0x5a4fb8,I/4.),B=Mix(0xffb35c,0x5a4fb8,(I+1)/4.);Face(M,F.At(0,Tall*(.36+I*.16)),F.At(Wide,Tall*(.36+I*.16)),F.At(Wide,Tall*(.52+I*.16)),F.At(0,Tall*(.52+I*.16)),A,A,B,B);}Face(M,F.At(0,0),F.At(Wide,0),F.At(Wide,Tall*.36),F.At(0,Tall*.36),0x1d5f9e,0x1d5f9e,0x3f9fd0,0x3f9fd0);
        const int I0=M.Vertex(F.At(Wide*.7,Tall*.62,.8),F.N,0xfff6d0);for(int I=0;I<18;++I)M.Vertex(F.At(Wide*.7+FMath::Cos(I*PI/9)*Tall*.2,Tall*.62+FMath::Sin(I*PI/9)*Tall*.2,.8),F.N,0xffe9a0);for(int I=0;I<18;++I)M.TriangleIndex(I0,I0+1+I,I0+1+(I+1)%18);
        auto Poly=[&](std::initializer_list<P> Q,C K,double D){const P* T=Q.begin();const int Base=M.Pos.Num(),Cnt=int(Q.size());for(int I=0;I<Cnt;++I)M.Vertex(F.At(Wide*T[I].X,Tall*T[I].Y,D),F.N,K);for(int I=1;I+1<Cnt;++I)M.TriangleIndex(Base,Base+I,Base+I+1);};
        Poly({{.12,.28},{.42,.28},{.46,.38},{.08,.38}},0xf4f1e8,1.2);Poly({{.25,.4},{.265,.4},{.265,.74},{.25,.74}},0x4a3b57,1.2);Poly({{.27,.42},{.41,.42},{.27,.72}},0xff6b5b,1.3);Poly({{.14,.42},{.24,.42},{.24,.66}},0xffd65a,1.3);
        Poly({{.58,.14},{.7,.08},{.84,.12},{.9,.2},{.96,.3},{.88,.27},{.8,.26},{.66,.28},{.58,.22}},0x2b3f78,1.4);for(int I=0;I<6;++I){const double D=(I%2)*.03;Poly({{.05+I*.16,.34-D},{.13+I*.16,.335-D},{.13+I*.16,.35-D},{.05+I*.16,.355-D}},0xcdeef8,1.1);}
        if(N>1){const int Count=N>2?30:22;for(int I=0;I<Count;++I){const double T=double(I)/Count*2*(Wide+Tall);const V Q=T<Wide?F.At(T,Tall+5,4):T<Wide+Tall?F.At(Wide+5,Tall-(T-Wide),4):T<2*Wide+Tall?F.At(Wide-(T-Wide-Tall),-5,4):F.At(-5,T-2*Wide-Tall,4);S.Blink(Q,4.6,I%2?0xffe08a:0xff8a5c,I*.0909);}}
    }
    for(double E:{-1.,1.})
    {
        const FSkin Shell(M,ESurf::Plastic);const V Q=S.Floor(150,E*(Wide*.5-10),0);RoundBox(M,Q-V(18,18,0),Q+V(18,18,96),5,3,Ink,Ink);
        for(double Z:{30.,70.}){const V Cone=Q+V(-19,0,Z);const int I=M.Vertex(Cone,-V::ForwardVector,0x7b8890);for(int J=0;J<10;++J)M.Vertex(Cone+V(0,-FMath::Cos(J*PI*.2)*13,FMath::Sin(J*PI*.2)*13),-V::ForwardVector,0x596670);for(int J=0;J<10;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%10);}
    }
    // Beanbags in staggered rows facing the screen.
    constexpr C Bags[]={Coral,Yellow,Teal,Azure,0xa98be6,0xff9ebb};const int Rows=N==1?3:4;const double Booth=Y*(N>1?150:140);
    for(int R=0;R<Rows;++R)for(int I=0;I<(R%2?4:5);++I)
    {
        const int Id=R*5+I;const double Yy=(I-(R%2?1.5:2.))*78;if(Noise(Id,3,S.Seed)<.08||(R>2&&FMath::Abs(Yy-Booth)<96))continue;const V Q=S.Floor(56-R*62,Yy,6);const C K=Bags[int(Noise(Id,4,S.Seed)*5.99)];
        if(R==Rows-1&&N>1){Lounger(M,Q,180,K);continue;}BeanBag(M,Q,180,K);
        if(Id%3==1){const FSkin Paper(M,ESurf::Plastic);Lathe(M,Q+V(8,34,0),{{6,0,Coral},{8,14,White},{0,17,0xfff3cf}},7);}
    }
    // Popcorn stand with the projector hatch at its back.
    {
        const FSpot Stand(M,S.Floor(-186,Booth,5));const V Lo(-40,-54,0),Hi(44,54,146);FMass B(Lo,Hi,EWall::Render,0xee4335,White);B.Round=10;B.Holes[Front].Add({0,56,82,62,EHole::Open});B.Holes[Back].Add({0,84,30,24,EHole::Open});B.Holes[Y>0?Right:Left].Add({6,0,56,128,EHole::Door,White});const FBox Keep=S.Bulk;Raise(S,B);S.Bulk=Keep;
        Room(S,V(-36,-48,44),V(30,48,132),0xffe3b0,0xd9cbb0,[&]{Counter(M,V(-20,-44,44),V(0,44,58),White,White);for(int I=0;I<4;++I)Lathe(M,V(-10,-32+I*21,58),{{6,0,Coral},{8,17,White},{8,17,0xfff3cf},{0,23,0xfff3cf}},7);Goods(M,InnerWall(V(-36,-48,44),V(30,48,132),Back),8,88,34,12,S.Seed,1.2);});
        {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<7;++I)Soft(M,V(-46,-48+I*16,132),{22,16,18},I%2?C(White):C(0xee4335),FRotator::ZeroRotator,2);RoundBox(M,V(-46,-60,146),V(50,60,154),8,2.4,White,White);RoundBox(M,V(-58,-46,52),V(-38,46,58),4,2,White,White);}
        GiantPopcorn(M,V(2,0,154),N==1?.94:1.12,0);S.Lamp(V(-70,0,100),0xffd9a0,1.1);const FSkin Shine(M,ESurf::Glow);Ball(M,V(45,0,96),V(4,9,9),0xe8f3ff,8,5);
    }
    // Lights over the lawn.
    for(double E:{-1.,1.}){Rod(M,S.Floor(-222,E*222,0),S.Floor(-222,E*222,196),3.6,Ink,5);StringLights(S,V(-222,E*222,194),V(X-6,E*(Wide*.5+4),Low+Tall*.9),30,15);}StringLights(S,V(-222,-222,194),V(-222,222,194),30,16);
    ABoard(M,S.Floor(-222,-Y*40,5),0,0xee4335,2);LitterBin(M,S.Floor(-224,-Y*110,5),0,Coral);if(N>1){VendingMachine(M,S.Floor(-190,-Y*206,5),0,Azure,S.Seed);HighTable(M,S.Floor(-196,-Y*76,5),White);}
    S.Lamp(V(X-90,0,Low+Tall*.5),0xd9c6ff,1.5);S.Lamp(V(-60,0,120),LampWarm,.7);
}

// ---------------------------------------------------------------- ferris wheel

static constexpr double WheelZ[4]={0,238,252,268},WheelR[4]={0,176,190,206};
static constexpr C Cabins[]={Coral,Yellow,Teal,Azure,0xa98be6,0xff9ebb};
void WheelMoving(Batch& M,int Level,double Time)
{
    const double R=WheelR[Level],Turn=Time*.085;const int Count=Level==1?10:12;const FSpot Hub(M,V(20,0,WheelZ[Level]));auto Rim0=[&](double X,double A,double Q){return V(X,FMath::Sin(A)*Q,FMath::Cos(A)*Q);};
    {
        const FSkin Metal0(M,ESurf::Plastic);
        for(double X:{-17.,17.})
        {
            TArray<V,TInlineAllocator<40>> Rim;for(int I=0;I<=32;++I)Rim.Add(Rim0(X,I*PI/16+Turn,R));Pipe(M,Rim,4.4,White,5);for(int I=0;I<Count;++I){const double A=I*2*PI/Count+Turn;Rod(M,Rim0(X*.5,A,16),Rim0(X,A,R),2.4,I%2?C(White):C(0xbfe3f2),3);}
        }
        const FSpot Axle(M,V::ZeroVector,FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,-20,Coral},{22,-20,Coral},{24,0,Coral},{22,20,Coral},{0,20,Coral}},10);
    }
    {
        // Colours run along the rim, light bars sit on the spokes.
        const FSkin Shine(M,ESurf::Glow);const int Bars=Count*3,Step=int(Time*3.);
        for(int I=0;I<Bars;++I){const double A=I*2*PI/Bars+Turn,B=A+2*PI/Bars*.82;const C K=Cabins[(Step+I)%6];for(double X:{-23.,23.})Rod(M,Rim0(X,A,R+1),Rim0(X,B,R+1),4,K,4);}
        for(int I=0;I<Count;++I){const double A=I*2*PI/Count+Turn;Rod(M,Rim0(-19,A,30),Rim0(-20,A,R*.9),2.6,(I+Step/2)%2?C(0xfff1c0):C(0x7fe0ff),3);}
        for(int I=0;I<16;++I)Spark(M,Rim0(-24,I*PI/8-Turn,17),3.4,(I+Step)%2?0xfff1c0:0xff8a75);
    }
    for(int I=0;I<Count;++I)
    {
        // Cabins stay upright and swing a little.
        const FSpot Cabin(M,Rim0(0,I*2*PI/Count+Turn,R),FRotator(0,0,FMath::Sin(Time*1.1+I)*3.));const C K=Cabins[I%6];
        {const FSkin Metal0(M,ESurf::Plastic);Rod(M,V(-19,0,0),V(19,0,0),2.6,Steel,4);Soft(M,V(0,0,-8),{42,36,8},Shade(K,1.05),FRotator::ZeroRotator,3);Soft(M,V(0,0,-41),{42,38,19},K,FRotator::ZeroRotator,5);for(double X:{-18.,18.})for(double Y:{-15.,15.})Rod(M,V(X,Y,-34),V(X,Y,-10),1.8,White,3);}
        const FSkin Clear(M,ESurf::Glass);Soft(M,V(0,0,-22),{36,31,24},Pane,FRotator::ZeroRotator,3);
    }
}
void BigWheel(FSite& S)
{
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;const double Z=WheelZ[N];Pavement(S,-243,243,-243,243,0xdde3e6,0xffd9cf,1,52);S.Reach(120);
    {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(-96,-150,2),V(136,150,16),22,3,White,0xe9edee);}
    if(S.Stage>=1)
    {
        // Four legs meet at the axle.
        const FSkin Metal0(M,ESurf::Plastic);const double Share=S.Stage>=2?1.:.5;for(double X:{-1.,1.})for(double E:{-1.,1.}){const V Foot(20+X*70,E*124,14),Axle(20+X*32,0,Z);Rod(M,Foot,FMath::Lerp(Foot,Axle,Share),9,White,7,7);Soft(M,Foot+V(0,0,4),{34,34,14},Coral,FRotator::ZeroRotator,3);}
        if(Share>=1){for(double X:{-1.,1.})Rod(M,V(20+X*54,-72,14+(Z-14)*.42),V(20+X*54,72,14+(Z-14)*.42),4,White,5);Rod(M,V(-18,0,Z),V(58,0,Z),9,Steel,8);}
    }
    S.Bulk+=V(-60,-130,0);S.Bulk+=V(110,130,S.Done()?120:FMath::Min(Z,S.Cut));if(!S.Done())return;
    // Boarding deck, ticket booth, queue.
    Deck(S,V(-60,-74,14),V(100,74,26),Decking,true);for(double E:{-1.,1.})Railing(M,V(-56,E*72,26),V(96,E*72,26),40,White,3,0xb7dfec);Steps(S,FFace{V(-60,0,26),V(0,-1,0),V(-1,0,0)},0,84,2,10,26,White);
    {
        const FSpot Booth(M,S.Floor(-150,Y*150,5));FMass Q(V(-38,-42,0),V(38,42,132),EWall::Render,Coral,White);Q.Round=16;Q.Holes[Front].Add({0,56,54,52,EHole::Open});Q.Holes[Left].Add({0,56,36,48});Q.Holes[Right].Add({0,56,36,48});Q.Holes[Back].Add({0,0,44,116,EHole::Door,White});const FBox Keep=S.Bulk;Raise(S,Q);S.Bulk=Keep;
        Room(S,V(-34,-36,40),V(20,36,118),0xffefcf,0xd9cbb0,[&]{Counter(M,V(-22,-32,40),V(-6,32,54),White,White);Register(M,V(-12,10,54),180);});
        {const FSkin Shell(M,ESurf::Cloth);for(int I=0;I<10;++I){const double A=I*PI*.2,B=(I+1)*PI*.2;const C K=I%2?C(White):C(Yellow);M.Gradient(V(0,0,182),Rad(A,60,132),Rad(B,60,132),K,K,K);Face(M,Rad(A,60,120),Rad(B,60,120),Rad(B,60,132),Rad(A,60,132),K);}}{const FSkin Shine(M,ESurf::Glow);Ball(M,V(0,0,186),V(9),0xffe27a,8,5);}S.Lamp(V(-60,0,100),LampWarm,1);
    }
    {const V Lane[4]={S.Floor(-108,-Y*74,5),S.Floor(-108,-Y*8,5),S.Floor(-160,-Y*8,5),S.Floor(-160,-Y*74,5)};QueueRail(M,MakeArrayView(Lane,4),Coral);}
    BenchSeat(M,S.Floor(-212,-Y*160,5),0,White,Coral);Planter(M,S.Floor(-216,Y*40,5),{110,30,28},90,White,Bloom,S.Seed,Yellow);for(double E:{-1.,1.})Planter(M,S.Floor(196,E*196,5),{70,70,34},0,White,Palm,S.Seed+int(E));LitterBin(M,S.Floor(-160,-Y*214,5),0,Coral);
    if(N>1){IceFreezer(M,S.Floor(-130,-Y*190,5),0,Azure);for(double E:{-1.,1.})Rod(M,S.Floor(-228,E*228,0),V(-228,E*228,170),3.4,Ink,5);StringLights(S,V(-228,-228,168),V(-228,228,168),24,16);}
    if(N>2){for(double E:{-1.,1.}){const V Q=S.Floor(166,E*110,5);HighTable(M,Q,White);BarStool(M,Q+V(30,0,0),Coral);}for(int I=0;I<8;++I)S.Blink(V(-98,(I-3.5)*40,20),4.4,I%2?0xffe08a:0x7fe0ff,I*.125);}
    S.Lamp(V(-60,0,Z*.55),0xffd6f0,1.6);S.Lamp(V(-80,0,60),0x9fdcff,.9);
}
}
