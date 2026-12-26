#include "IslandBuildings.h"
#include "IslandPose.h"

// Homes, trade and fun of a country that grows: the residential tower, the gallery block, the villa, the market, the mall, the casino, bungalows on the water and the divers.
namespace Tide::Clay::Kit
{
constexpr C Cream=0xf4ead6,Linen=0xe6d6bb,Turf0=0x91bf5e,Gold=0xffc53d,GoldDeep=0xe3a127;
// Homes are painted softer than shops and carry no light lines, see IslandBuildings_Homes.cpp.
static FLook Quiet(FSite& S)
{
    S.Trace=0;FLook L=S.Look;auto Soften=[](EWall Skin,C K){return Skin==EWall::Render?Mix(K,0xfbf6ec,.56):Skin==EWall::Sheet?Mix(K,0x8d989f,.4):Skin==EWall::Brick?Mix(K,0xd9a68f,.3):K;};
    L.Wall=Soften(L.Skin,L.Wall);L.Wall2=Soften(L.Skin2,L.Wall2);L.Trim=Mix(L.Trim,0x9fb2ae,.35);L.Door=Mix(L.Door,0xc9b79c,.3);S.Look=L;return L;
}
void Flush(Batch& M,const FFace& F,double A,double Z,double W,double H,C Frame,int Panes)
{
    {const FSkin Shell(M,ESurf::Plastic);Pillow(M,F,A-W*.5-4,A+W*.5+4,Z-4,Z+H+4,-.5,3,1.4,Frame,.05);for(int I=1;I<Panes;++I){const double B=A-W*.5+W*I/Panes;Pillow(M,F,B-1.8,B+1.8,Z,Z+H,3,5.4,.8,Frame,.05);}}
    const FSkin Clear(M,ESurf::Glass);Face(M,F.At(A-W*.5,Z,3.4),F.At(A+W*.5,Z,3.4),F.At(A+W*.5,Z+H,3.4),F.At(A-W*.5,Z+H,3.4),Shade(Pane,.74),Shade(Pane,.74),Pane,Pane);
}
void Column(Batch& M,V Foot,double High,double R,C K,int Seg){const FSkin Shell(M,ESurf::Plastic);Lathe(M,Foot,{{R*1.5,0,Shade(K,.94)},{R*1.4,5,K},{R,9,K},{R,High-7,K},{R*1.4,High-2,K},{R*1.4,High,K}},Seg);}

// ---------------------------------------------------------------- homes

void ResidenceTower(FSite& S)
{
    // A slender tower on a base with shops. Round white floors with glass all along, gardens in between, a crown on the highest one.
    Batch& M=S.M;const FLook L=Quiet(S);const int N=S.Level,Floors=N==1?8:N==2?11:14;constexpr double F=8,G=178,High=92,X0=-296,X1=462,W=462,TX0=-166,TX1=226,TY0=-372,TY1=76;const double Base=G+22,Top=Base+Floors*High;S.Reach(Top);
    Pavement(S,-493,493,-493,493,Paving,0xbfe6da,1,66);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    {
        FMass Q(V(X0,-W,F),V(X1,W,G),L.Skin2,L.Wall2,L.Frame);Q.Round=22;Q.Holes[Front].Add({-250,0,212,138,EHole::Store,0,-250});for(double At:{-6.,226.})Q.Holes[Front].Add({At,0,198,138,EHole::Store,0,At});for(double At:{-410.,400.})Q.Holes[Front].Add({At,36,66,86});
        for(int D:{Left,Right})for(int I=0;I<4;++I)Q.Holes[D].Add({X0+98+I*188,24,112,96,EHole::Slide});Q.Holes[Back].Add({-330,0,130,128,EHole::Shutter,Pale});Q.Holes[Back].Add({-190,0,64,124,EHole::Door});for(double At:{-60.,90.,240.,380.})Q.Holes[Back].Add({At,52,84,60});Raise(S,Q);
    }
    Parapet(S,V(X0,-W,0),V(X1,W,G),10,L.Wall2,L.Rim,0xccd1d1,22);
    // Floors. A sky garden splits the tower from level two on, each part steps aside a little.
    V A=V::ZeroVector,B=V::ZeroVector;int Part=0;const C Coat=L.Skin==EWall::Render?L.Wall:Mix(L.Wall,White,.18),Fin=S.Style==0?C(0x7fbfb8):S.Style==1?C(White):S.Style==3?C(Panel):Shade(L.Trim,1.05);
    for(int I=0;I<Floors;++I)
    {
        const double Z=Base+I*High;if(!S.Done()&&S.Cut<Z+14)break;const bool Garden0=(N==2&&I==6)||(N==3&&(I==5||I==10));A=V(TX0+Part*12,TY0+(Part==1?30:Part==2?14:0),0);B=V(TX1,TY1+(Part==1?30:Part==2?-14:0),0);S.Bulk+=V(A.X,A.Y,0);S.Bulk+=V(B.X,B.Y,FMath::Min(S.Cut,Z+High));
        {const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(A.X-38,A.Y-17,Z-8),V(B.X+13,B.Y+17,Z+4),44,2,S.Done()?C(White):C(0xc4c9ca),0xdfe4e5);}
        if(!S.Done()){const FSkin Raw(M,ESurf::Concrete);for(double X:{A.X+24,(A.X+B.X)*.5,B.X-24})for(double E:{A.Y+24,(A.Y+B.Y)*.5,B.Y-24})Soft(M,V(X,E,Z+High*.5),{22,22,High-8},0xb3b8ba);continue;}
        const V Lo(A.X,A.Y,Z+3),Hi(B.X,B.Y,Z+High-7);
        if(Garden0)
        {
            for(double X:{A.X+26,B.X-26})for(int J=0;J<4;++J)Column(M,V(X,FMath::Lerp(A.Y+30,B.Y-30,J/3.),Z+4),High-11,8,White,8);{const FSkin Shell(M,ESurf::Paint);Skirt(M,V(A.X+110,A.Y+120,Z+3),V(B.X-60,B.Y-120,Z+High-7),14,Fin,Fin);}
            for(int J=0;J<5;++J)Plant(M,V(A.X-6,FMath::Lerp(A.Y+16,B.Y-16,J/4.),Z+5),1.15,J%2?Palm:Shrub,S.Seed+I+J);for(int J=0;J<3;++J)for(double E:{A.Y+4,B.Y-4})Plant(M,V(FMath::Lerp(A.X+60,B.X-20,J/2.),E,Z+5),1.05,Shrub,S.Seed+J*3);
            const FSkin Clear(M,ESurf::Plastic);GlassRail(M,V(A.X-36,A.Y-15,Z+4),V(B.X+11,B.Y+15,Z+34),44,0xb7dfec,White,1<<Back);S.Lamp(V(A.X-40,(A.Y+B.Y)*.5,Z+50),0xe9ffd9,.8);++Part;continue;
        }
        {const FSkin Shell(M,ESurf::Paint);Skirt(M,Lo,Hi,34,Shade(Coat,.97),Coat);}
        const FFace Fr=SideOf(Lo,Hi,Front);const double Bay0=(B.Y-A.Y)/4;for(int J=0;J<4;++J)Flush(M,Fr,Bay0*(J+.5),4,Bay0-(J%3?16.:38.),70,L.Frame,2);
        for(int D:{Left,Right})for(int J=0;J<3;++J)Flush(M,SideOf(Lo,Hi,D),(B.X-A.X)*(J+.5)/3,14,J==1?74.:62.,56,L.Frame,1);for(int J=0;J<4;++J)Flush(M,SideOf(Lo,Hi,Back),Bay0*(J+.5),18,54,50,L.Frame,1);
        {const FSkin Clear(M,ESurf::Plastic);GlassRail(M,V(A.X-36,A.Y-15,Z+4),V(B.X+11,B.Y+15,Z+38),44,(I+Part)%4==1?Fin:C(0xb7dfec),White,1<<Back);}
        {const FSkin Shell(M,ESurf::Paint);for(int J=1;J<4;++J)Soft(M,V(A.X-17,A.Y+Bay0*J,Z+High*.5-2),{34,6,High-12},J==2?Fin:Coat,FRotator::ZeroRotator,1.6);}
        for(int J=0;J<4;++J)if(Noise(I,J,S.Seed)<(N==1?.54:N==2?.36:.28)){const FSpot Spot(M,V(A.X-33,A.Y+Bay0*(J+.5),Z+4));BalconyLife(S,Bay0-26,32,S.Seed+I*31+J*7);}
    }
    if(!S.Done())return;
    const double Mid=(A.Y+B.Y)*.5,Rz=Top+5;{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(A.X-38,A.Y-17,Top-8),V(B.X+13,B.Y+17,Top+4),44,2,White,Pale);}Parapet(S,V(A.X-38,A.Y-17,0),V(B.X+13,B.Y+17,Top+20),16,Coat,L.Rim,0xd3d8d9,44);
    // Lift house, and what the people up there made of their roof.
    {const V T0(B.X-128,Mid-74,Rz),T1(B.X-6,Mid+74,Rz+(N==3?108:78));{const FSkin Shell(M,ESurf::Paint);RoundBox(M,T0,T1,16,3,Fin,Pale);}Flush(M,SideOf(T0,T1,Front),50,0,46,66,L.Frame,1);Flush(M,SideOf(T0,T1,Front),112,20,40,38,L.Frame,1);S.Blink(V(B.X-60,Mid,T1.Z+44),6,0xff4a3a,0);const FSkin Metal0(M,ESurf::Metal);Rod(M,V(B.X-60,Mid,T1.Z),V(B.X-60,Mid,T1.Z+42),2.4,White,5);}
    if(N==1){WaterTank(M,V(B.X-50,A.Y+44,Rz),1);WaterTank(M,V(B.X-50,B.Y-44,Rz),1);for(int I=0;I<3;++I)SolarPanel(M,V(A.X+18,A.Y+72+I*98.,Rz),88,84,0);Laundry(M,V(A.X+92,B.Y-60,Rz),V(A.X+92,B.Y-190,Rz),84,S.Seed);Dish(M,V(A.X+90,A.Y+40,Rz),200);}
    if(N==2){Terrace(S,V(A.X-14,A.Y+30,Rz-2),V(A.X+130,B.Y-30,Rz-2),0,White,3,Teal,White);for(int I=0;I<3;++I)Planter(M,V(A.X+150,A.Y+80+I*140,Rz),{100,28,26},90,White,I%2?Shrub:Bloom,S.Seed+I);StringLights(S,V(A.X-10,A.Y+10,Rz+84),V(A.X-10,B.Y-10,Rz+84),16,16);{const FSkin Metal0(M,ESurf::Metal);for(double E:{A.Y+10,B.Y-10})Rod(M,V(A.X-10,E,Rz),V(A.X-10,E,Rz+86),2.6,Ink,5);}}
    if(N==3)
    {
        Pool(M,V(A.X-22,A.Y+18,Rz-3),V(A.X+92,B.Y-90,Rz+20),40);Deck(S,V(A.X+96,A.Y+18,Rz-3),V(A.X+184,B.Y-12,Rz+3),Decking,true);for(int I=0;I<4;++I)Lounger(M,V(A.X+136,A.Y+52+I*62.,Rz+3),0,I%2?C(Coral):C(White));for(int I=0;I<2;++I)Parasol(M,V(A.X+150,A.Y+82+I*124.,Rz+3),62,150,Coral,White);RubberRing(M,V(A.X+30,Mid-30,Rz+22),17,7,Coral,White);for(double E:{A.Y+20,B.Y-20})PotPlant(M,V(A.X-12,E,Rz),1.4,White,Palm,S.Seed+int(E));
        {const FSkin Shell(M,ESurf::Plastic);const double Z=Rz+150;for(double X:{A.X-24,B.X})for(double E:{A.Y+10,B.Y-10})Column(M,V(X,E,Rz-4),154,6.5,White,8);Loop(M,V(A.X-44,A.Y-20,Z),V(B.X+16,B.Y+20,Z+16),46,0,26,White,White);const FSkin Shine(M,ESurf::Glow);Loop(M,V(A.X-44,A.Y-20,Z-4),V(B.X+16,B.Y+20,Z),46,-3,18,LampWarm,LampWarm);}S.Lamp(V(A.X+20,Mid,Rz+40),0x8fe6ff,1.2);
    }
    // Garden on the base.
    {
        const double Z=G-9;{const FSkin Soil0(M,ESurf::Soil);RoundBox(M,V(X0+22,TY1+58,Z-2),V(X1-26,W-24,Z+6),30,1,Turf0,Turf0);}if(N>1){Pool(M,V(-60,196,Z+2),V(230,372,Z+20),46);Deck(S,V(-150,150,Z),V(-74,W-60,Z+8),Decking,true);for(int I=0;I<3;++I)Lounger(M,V(-112,190+I*76,Z+8),180,I%2?C(Yellow):C(White));Parasol(M,V(-100,228,Z+8),70,170,Teal,White);}
        else{Deck(S,V(-120,190,Z),V(140,380,Z+8),Decking);for(int I=0;I<2;++I){TableSet(M,V(-40+I*110,280,Z+8),I*40,White,I?Teal:Coral,3,2);}Parasol(M,V(-30,290,Z+8),78,176,Teal,White);{const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(270,290,Z+6),{{62,0,0xffd98a},{62,10,0xffe3a3},{54,10,0xf6e0ae},{0,9,0xf6e0ae}},18);}Plush(M,V(262,276,Z+16),20,.9,0xe0a566);Bucket(M,V(290,310,Z+15),Azure);}
        for(int I=0;I<4;++I)Plant(M,V(X0+70+I*200,W-60-I%2*20,Z+4),2,I%3==1?Bloom:I%2?Shrub:Palm,S.Seed+I*5);for(int I=0;I<3;++I)Plant(M,V(X1-60,150+I*110,Z+4),1.7,I%2?Palm:Shrub,S.Seed+40+I);for(int I=0;I<2;++I)Planter(M,V(X0+28,TY0+90+I*250,G-10),{120,28,26},90,White,I%2?Bloom:Shrub,S.Seed+I,Coral);
    }
    // Lobby and shops.
    Room(S,V(X0+14,-354,F+1),V(X0+136,-146,F+136),0xfff2dc,0xe2d6c2,[&]{Counter(M,V(X0+92,-296,F+1),V(X0+116,-204,F+56),L.Trim==White?C(Teal):L.Trim,White);for(double E:{-330.,-170.}){Soft(M,V(X0+52,E,F+18),{66,34,26},E<-200?C(Teal):C(Coral),FRotator::ZeroRotator,6);PotPlant(M,V(X0+108,E,F+1),1.1,White,Palm,S.Seed+int(E));}for(int I=0;I<3;++I)Ball(M,V(X0+70,-310+I*60,F+116),V(11),White,8,5);});
    Room(S,V(X0+14,-100,F+1),V(X0+136,88,F+136),0xf3fbf6,0xe3e6df,[&]{const FFace B0=InnerWall(V(X0+14,-100,F+1),V(X0+136,88,F+136),Back);ChillerWall(M,B0,8,92,6,104,S.Seed);WallShelf(M,B0,98,180,20,3,32,S.Seed+4,1.2);Gondola(M,V(X0+66,-46,F+1),0,84,3,S.Seed);Counter(M,V(X0+42,34,F+1),V(X0+72,82,F+58),Leafy,White);Register(M,V(X0+56,58,F+58),0);});
    Room(S,V(X0+14,132,F+1),V(X0+136,320,F+136),0xf3e2c8,0xb98a5c,[&]{Counter(M,V(X0+88,160,F+1),V(X0+114,290,F+60),Panel,White);CoffeeMachine(M,V(X0+102,200,F+60),0);Loaves(M,V(X0+98,258,F+60),0,50,4,3,S.Seed);TableSet(M,V(X0+46,176,F+1),20,Panel,White,2);TableSet(M,V(X0+48,276,F+1),60,Panel,Coral,2);});
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,G),Front);{const double M0=Fr.Map(-6),M1=Fr.Map(226);Awning(S,Fr.At(M0-104,146,2),Fr.At(M0+104,146,2),52,20,Leafy,White,9);Awning(S,Fr.At(M1-104,146,2),Fr.At(M1+104,146,2),52,20,Coral,White,9);LightBox(S,Fr,M0,157,74,20,0x2fa56a,White,25);LightBox(S,Fr,M1,157,74,20,0x8a5236,White,1);}
    Canopy(S,V(X0-86,-364,F+140),V(X0+8,-136,F+150),L.Trim,White,14,LampWarm);for(double E:{-346.,-154.})Column(M,V(X0-72,E,5),F+136,5,White,8);{const FSkin Rug(M,ESurf::Cloth);Soft(M,V(X0-34,-250,7),{62,110,3},L.Door==White?C(Teal):L.Door,FRotator::ZeroRotator,1);}
    // Street side.
    Car(M,S.Floor(-420,360,5),90,S.Odds(4,.5)?C(0xb7c7d6):C(White));Charger(M,S.Floor(-330,446,5),0,Teal);Marks(S,V(-486,236,0),V(-354,236,0),5);Marks(S,V(-486,480,0),V(-354,480,0),5);for(int I=0;I<4;++I)EBike(M,S.Floor(-410+I*3,-470+I*27,5),2,I%2?Yellow:Teal);
    for(int I=0;I<2;++I)Planter(M,S.Floor(-470,-130+I*190,5),{110,32,32},90,White,I%2?Bloom:Shrub,S.Seed+I,Yellow);BenchSeat(M,S.Floor(-380,-80,5),180,Panel);TableSet(M,S.Floor(-392,196,5),25,White,Coral,2);Parasol(M,S.Floor(-388,204,5),68,172,Coral,White);LitterBin(M,S.Floor(-330,106,5),0,Teal);SortBins(M,S.Floor(478,-420,5),180,2);for(double E:{-120.,346.})PotPlant(M,V(X0-24,E,6),1.5,White,Palm,S.Seed+int(E));
    S.Lamp(V(X0-60,-250,120),LampWarm,1.4);S.Lamp(V(X0-60,110,120),LampWarm,1.2);S.Lamp(V(TX0-80,-150,Base+160),LampWarm,.7);S.Lamp(V(60,280,G+80),0xa9f0ff,.8);
}

void SocialHousing(FSite& S)
{
    // A plain block with galleries: every door has its colour, the washing hangs over the rail, the ball has left marks on the wall.
    Batch& M=S.M;const FLook L=Quiet(S);const double Y=S.Side;const int N=S.Level,Floors=N+2;constexpr double F=8,High=106,D=54;const double X0=-4,X1=206,A=FMath::Min(-Y*226,Y*150),B=FMath::Max(-Y*226,Y*150),Top=F+Floors*High;S.Reach(Top+(N>1?54:40));
    constexpr C Doors[]={0xff6b5b,0xffc53d,0x12b5a6,0x3d8bff,0xa98be6,0x7fce5a,0xff9ebb};const C Body=S.Style==0?C(0xfbf8f0):L.Wall;
    Pavement(S,-243,243,-243,243,Paving,0xffe3a0,1);Footing(S,V(X0-D,A,F),V(X1,B,F),5);constexpr int Flats=3;const double Wide=(B-A)/Flats;
    for(int I=0;I<Floors;++I)
    {
        const double Z=F+I*High;if(!S.Done()&&I&&S.Grow<double(I)/Floors)break;FMass Q(V(X0,A,Z),V(X1,B,Z+High+(I==Floors-1?12:0)),L.Skin,Body,L.Frame);Q.Round=5;
        for(int J=0;J<Flats;++J){const double C0=A+Wide*(J+.5);Q.Holes[Front].Add({C0-Wide*.2,0,46,88,EHole::Door,Doors[(I*2+J*3+S.Seed)%7]});Q.Holes[Front].Add({C0+Wide*.2,36,46,44});Q.Holes[Back].Add({C0,34,72,50});}for(int Dir:{Left,Right})Q.Holes[Dir].Add({(X0+X1)*.5+20,36,58,48});Raise(S,Q);
        if(!S.Done())continue;
        // Gallery: slab, coloured panels, things people put out.
        const FSkin Slab0(M,ESurf::Concrete);if(I)Soft(M,V(X0-D*.5,(A+B)*.5,Z-4),{D,B-A,9},White,FRotator::ZeroRotator,2);const FSkin Metal0(M,ESurf::Plastic);
        for(int J=0;J<=Flats;++J)Rod(M,V(X0-D+4,FMath::Lerp(A+5,B-5,double(J)/Flats),Z),V(X0-D+4,FMath::Lerp(A+5,B-5,double(J)/Flats),Z+High-8),3.4,White,6);if(!I)continue;
        for(int J=0;J<Flats*2;++J){const double E=A+Wide*.5*(J+.5);const C K=(J+I)%3==0?Doors[(I+J+S.Seed)%7]:C(0xf4f7f7);Soft(M,V(X0-D+3,E,Z+22),{4,Wide*.5-5,34},K,FRotator::ZeroRotator,1.2);}Rod(M,V(X0-D+3,A+4,Z+44),V(X0-D+3,B-4,Z+44),2.8,White,5);
        for(int J=0;J<Flats;++J)
        {
            const double C0=A+Wide*(J+.5);const int What=int(Noise(I,J,S.Seed+5)*5.99);
            if(What<3){Rod(M,V(X0-D-7,C0-Wide*.4,Z+58),V(X0-D-7,C0+Wide*.4,Z+58),1.1,White,3);for(int T=0;T<4;++T)Garment(M,V(X0-D-7,C0+(T-1.5)*Wide*.2,Z+57),int(Noise(T,I*3+J,S.Seed)*3.99),Doors[int(Noise(J,I*5+T,S.Seed)*6.99)],0,.92);}
            else if(What==3)PotPlant(M,V(X0-15,C0,Z),.72,White,(I+J)%2?Palm:Blades,S.Seed+I+J);else if(What==4){PotPlant(M,V(X0-D+14,C0,Z),.8,Coral,Bloom,S.Seed+J);PotPlant(M,V(X0-D+14,C0+26,Z),.7,Teal,Shrub,S.Seed+J+2);}else Cat(M,V(X0-22,C0+20,Z),60,0xe6a04c,I%2>0);
        }
    }
    Parapet(S,V(X0,A,0),V(X1,B,Top+12),10,Body,L.Rim,0xc9ced0,5);
    // Stair tower with round windows, taller than the block.
    {const double T0=FMath::Min(Y*154,Y*234),T1=FMath::Max(Y*154,Y*234),H=Top+(N>1?54:40);const C K=Doors[S.Brand(3)==0?2:S.Brand(3)==1?0:3];FMass Q(V(-34,T0,F),V(112,T1,H),EWall::Render,S.Style==4?C(0xf3efe6):K,White);Q.Round=22;Q.Holes[Front].Add({(T0+T1)*.5,0,54,104,EHole::GlassDoor});Raise(S,Q);Parapet(S,V(-34,T0,0),V(112,T1,H),7,S.Style==4?C(0xf3efe6):K,White,0xc9ced0,22);
     if(S.Done())for(int I=1;I<Floors;++I)for(int Dir:{Front,Y>0?Right:Left}){const FFace Fr=SideOf(V(-34,T0,F),V(112,T1,H),Dir);const double Mid=Dir==Front?40:73;TArray<V,TInlineAllocator<18>> Ring;for(int J=0;J<=16;++J)Ring.Add(Fr.At(Mid+FMath::Cos(J*PI/8)*21,I*High+44+FMath::Sin(J*PI/8)*21,2));{const FSkin Shell(M,ESurf::Plastic);Pipe(M,Ring,4,White,5);}const FSkin Clear(M,ESurf::Glass);const int O=M.Vertex(Fr.At(Mid,I*High+44,1.6),Fr.N,Pane);for(int J=0;J<16;++J)M.Vertex(Fr.At(Mid+FMath::Cos(J*PI/8)*21,I*High+44+FMath::Sin(J*PI/8)*21,1.6),Fr.N,J<8?C(Pane):Shade(Pane,.8));for(int J=0;J<16;++J)M.TriangleIndex(O,O+1+J,O+1+(J+1)%16);}}
    if(!S.Done())return;
    // Roof: tanks, a shared drying line, panels, later a vegetable garden.
    const double Rz=Top+3;for(int I=0;I<2;++I)WaterTank(M,V(X1-40,-Y*(196-I*66.),Rz),.86);for(int I=0;I<N;++I)SolarPanel(M,V(X1-56,-Y*52+Y*I*84.,Rz),76,76,0);Laundry(M,V(X0+40,-Y*200,Rz),V(X0+40,-Y*60,Rz),82,S.Seed+1);if(N>1)for(int I=0;I<3;++I)Planter(M,V(X0+34+I%2*6,Y*(-30+I*58.),Rz),{50,34,22},90,Panel,I%2?Reeds:Bloom,S.Seed+I,Coral);Dish(M,V(X0+92,Y*120,Rz),200);
    // The ball wall with its painted goal.
    {
        const double C0=-Y*128;{const FSkin Court0(M,ESurf::Asphalt);RoundBox(M,V(-236,C0-104,-12),V(-74,C0+104,7),5,1,0x3f95a8,0x4fb0a8);}const V Lo(-78,C0-104,5),Hi(-64,C0+104,112);{const FSkin Wall0(M,ESurf::Paint);RoundBox(M,Lo,Hi,3,2,0xffb85a,White);}
        const FFace Fr=SideOf(Lo,Hi,Front);const FSkin Line(M,ESurf::Plastic);for(double E:{-1.,1.})PlateOn(M,Fr,104+E*62-3,104+E*62+3,4,78,.8,White);PlateOn(M,Fr,39,169,74,80,.9,White);for(int I=0;I<3;++I)SignIcon(M,Fr,70+I*34,28+I%2*26,1,18,20,I==1?C(Coral):C(Teal));PlateOn(M,SideOf(Lo,Hi,Back),0,208,40,72,.8,0xffd27f);
        const V O(-150,C0+Y*18,8);const FSkin Shell(M,ESurf::Plastic);Ball(M,O+V(0,0,10),V(10),White,10,6);for(int I=0;I<5;++I)Spark(M,O+V(0,0,10)+Rad(I*1.257,8.4,I%2*7-2),3.4,Ink);Marks(S,V(-226,C0-94,9),V(-226,C0+94,9),4);
    }
    for(int I=0;I<4;++I)EBike(M,S.Floor(-150+I*4,Y*(46+I*28.),5),3,I==1?C(Coral):I==2?C(Yellow):C(Teal));{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<5;++I)Pipe(M,{S.Floor(-118,Y*(32+I*28.),4),S.Floor(-118,Y*(32+I*28.),38),S.Floor(-96,Y*(32+I*28.),38),S.Floor(-96,Y*(32+I*28.),4)},2.4,Alu,4);}
    BenchSeat(M,S.Floor(-190,Y*206,5),0,Panel);SortBins(M,S.Floor(-60,Y*222,5),0,1);Planter(M,S.Floor(-214,-Y*6,5),{70,30,30},90,White,Bloom,S.Seed,Yellow);for(int I=0;I<2;++I)Mailbox(M,S.Floor(-70,Y*(174+I*40.)-Y*10,5),0,I?Coral:Teal);
    S.Lamp(V(-60,Y*190,110),LampWarm,.9);S.Lamp(V(X0-D-30,-Y*40,F+High+70),LampWarm,.7);S.Lamp(V(X0-D-30,-Y*40,F+70),LampWarm,.7);
}

void BeachVilla(FSite& S)
{
    // One long flat roof over a glass living room, a pool in front, a car nobody needs on an island.
    Batch& M=S.M;const FLook L=Quiet(S);const double Y=S.Side;const int N=S.Level;constexpr double F=14,H=176;const double X0=-26,X1=204,A=FMath::Min(-Y*150,Y*214),B=FMath::Max(-Y*150,Y*214),Up=N>1?132:0;S.Reach(H+Up);const C Stone0=S.Style==3?C(Panel):S.Style==4?C(0xc98a72):S.Style==2?C(0x5b6770):C(0xc9a67c);
    Lawn(S,-243,243,-243,243,6);Footing(S,V(X0-20,A,F),V(X1,B,F),6,0xe9edee);
    FMass Q(V(X0,A,F),V(X1,B,H),S.Style==0?EWall::Render:L.Skin,S.Style==0?C(White):L.Wall,L.Frame);Q.Round=4;const double Mid=Y*6;Q.Holes[Front].Add({Mid,0,236,140,EHole::Store,0,Mid-Y*64});Q.Holes[Front].Add({Y*170,34,54,84});for(int D:{Left,Right}){Q.Holes[D].Add({X0+70,8,104,128,EHole::Slide});Q.Holes[D].Add({X1-52,46,64,62});}Q.Holes[Back].Add({-Y*70,0,120,132,EHole::Slide});Q.Holes[Back].Add({Y*90,50,90,54});Raise(S,Q);
    // The roof slab reaches far out, over the terrace and over the car.
    const double R0=FMath::Min(-Y*238,Y*230),R1=FMath::Max(-Y*238,Y*230);if(S.Stage>=2){{const FSkin Slab0(M,S.Done()?ESurf::Paint:ESurf::Concrete);RoundBox(M,V(X0-84,R0,H),V(X1+22,R1,H+16),6,2.4,White,0xe6eaea,2);}if(S.Done()){if(N==1)FlatTop(S,V(X0-84,R0,H),V(X1+22,R1,H+16),6,White,2);else{const FSkin Tile0(M,ESurf::Tile);const double Tx=X0-76,Ty=R0+8;const int NX=int((X1+14-Tx)/48),NY=int((R1-8-Ty)/48);for(int I=0;I<NX;++I)for(int J=0;J<NY;++J)Face(M,V(Tx+I*48+1,Ty+J*48+1,H+16.4),V(Tx+I*48+47,Ty+J*48+1,H+16.4),V(Tx+I*48+47,Ty+J*48+47,H+16.4),V(Tx+I*48+1,Ty+J*48+47,H+16.4),Vary(0xe2ddd2,I,J,S.Seed,.03));}const FSkin Wood0(M,ESurf::Wood,0,V::ForwardVector);for(int I=0;I<11;++I)Soft(M,V(X0-40,FMath::Lerp(R0+14,R1-14,I/10.),H-2),{80,30,5},Vary(Panel,I,1,S.Seed,.05),FRotator::ZeroRotator,1);}}
    if(N>1)
    {
        const double C0=FMath::Min(Y*20,Y*224),C1=FMath::Max(Y*20,Y*224);FMass T(V(N>2?-64:-20,C0,H+16),V(X1-16,C1,H+Up),L.Skin2,L.Wall2,L.Frame);T.Holes[Front].Add({(C0+C1)*.5,6,162,92,EHole::Slide});for(int D:{Left,Right})T.Holes[D].Add({70,30,96,60});T.Holes[Back].Add({(C0+C1)*.5,34,100,54});Raise(S,T);if(S.Stage>=2){const FSkin Slab0(M,S.Done()?ESurf::Paint:ESurf::Concrete);RoundBox(M,V(N>2?-104:-52,C0-14,H+Up),V(X1-4,FMath::Min(C1+14,242.),H+Up+12),5,2.4,White,0xe6eaea,2);}FlatTop(S,V(N>2?-104:-52,C0-14,H+Up),V(X1-4,FMath::Min(C1+14,242.),H+Up+12),5,White,N>2?2:1);
    }
    if(!S.Done())return;
    {const FSkin Wall0(M,ESurf::Brick);Soft(M,V(X0-30,Y*222,(H+F)*.5),{120,14,H-F},Stone0,FRotator::ZeroRotator,2);}for(double E:{-Y*226,-Y*120})Column(M,V(X0-70,E,4),H-4,4.6,L.Frame==White?C(Ink):L.Frame,7);
    Room(S,V(X0+12,Mid-116,F+1),V(X0+152,Mid+116,F+138),0xfaf3e6,0xd9b58a,[&]
    {
        const FFace W0=InnerWall(V(X0+12,Mid-116,F+1),V(X0+152,Mid+116,F+138),Back);Pillow(M,W0,40,132,56,112,0,3,1,Ink);Pillow(M,W0,44,128,60,108,2,3.4,1,0x4aa3d8);Pillow(M,W0,156,212,62,112,0,3,1,Coral);Pillow(M,W0,162,206,68,106,2,3.4,1,0xffe3a3);
        Soft(M,V(X0+70,Mid+Y*24,F+20),{54,150,26},0xf6f3ea,FRotator::ZeroRotator,8);Soft(M,V(X0+94,Mid+Y*24,F+40),{14,150,34},0xf6f3ea,FRotator::ZeroRotator,6);for(int I=0;I<3;++I)Soft(M,V(X0+82,Mid+Y*(-26+I*50.),F+44),{16,28,26},I==1?C(Teal):C(Yellow),FRotator(-14,0,0),6);Lathe(M,V(X0+30,Mid+Y*24,F+1),{{20,0,Panel},{30,20,Panel},{30,25,White},{0,26,White}},14);PotPlant(M,V(X0+116,Mid-Y*86,F+1),1.4,White,Palm,S.Seed);Lathe(M,V(X0+40,Mid+Y*20,F+112),{{26,0,0xfff0c4},{18,16,Coral},{2,20,Ink},{1.5,30,Ink}},12);
    });
    // Pool, deck, loungers.
    {const double P0=FMath::Min(-Y*40,Y*150),P1=FMath::Max(-Y*40,Y*150);Deck(S,V(-232,P0-24,0),V(X0-18,P1+24,12),Decking,true);Pool(M,V(-218,P0,4),V(-122,P1,20),N>2?44:18);if(N>1)RubberRing(M,V(-170,Y*20,20),17,7,0xff9ebb,White);for(int I=0;I<2;++I)Lounger(M,V(-84,Y*(20+I*64.),12),0,I?C(Coral):C(White));Parasol(M,V(-74,Y*52,12),66,166,S.Style==0?C(Teal):L.Trim,White);for(double E:{P0+16,P1-16})S.Blink(V(-122,E,24),3.4,0x9feaff,E*.01);
     if(N>2){const FSkin Shell(M,ESurf::Plastic);const V O(-206,Y*132,20);for(double E:{-10.,10.})Pipe(M,{O+V(0,E,0),O+V(0,E,44),O+V(-16,E,44),O+V(-18,E,20)},2,Alu,5);}}
    // Carport under the slab.
    {const double Py=-Y*178;Pad(S,-240,X1,Py-56,Py+56,Kerb,ESurf::Concrete);Car(M,S.Floor(N>1?-60:-20,Py,5),0,N==1?C(White):N==2?C(Coral):C(0x2f3b45),N==2?1:0);Charger(M,V(X1-4,Py+Y*36,6),0,Teal);if(N>2)SpeedBoat(M,S.Floor(128,Py,26),0,.72,White,Coral);}
    if(N>1){SolarPanel(M,V(120,-Y*70,H+16),96,80,0);SolarPanel(M,V(120,-Y*176,H+16),96,80,0);PotPlant(M,V(X0+8,-Y*10,H+16),1.3,White,Palm,S.Seed+1);TableSet(M,V(20,-Y*90,H+16),20,White,Cream,3,2);Parasol(M,V(24,-Y*84,H+16),74,168,Linen,White);Railing(M,V(X0-76,R0+8,H+16),V(X0-76,Y>0?14.:R1-8,H+16),46,L.Frame==White?C(Steel):L.Frame,3,0xb7dfec);}
    else{for(int I=0;I<3;++I)SolarPanel(M,V(130,Y*(140-I*100.),H+16),88,80,0);Condenser(M,V(170,-Y*170,H+16));}if(N>2){{
        // Sun deck on top: a tub, a sail, the head of the stairs.
        const double Z=H+Up+12;Pool(M,V(-88,FMath::Min(Y*34,Y*128),Z-2),V(6,FMath::Max(Y*34,Y*128),Z+24),20);S.Blink(V(-40,Y*82,Z+30),3.4,0x9feaff,.3);{const FSkin Shell0(M,ESurf::Paint);RoundBox(M,V(106,FMath::Min(Y*36,Y*106),Z),V(176,FMath::Max(Y*36,Y*106),Z+86),10,3,L.Wall2,White);const FFace Fr=SideOf(V(106,FMath::Min(Y*36,Y*106),Z),V(176,FMath::Max(Y*36,Y*106),Z+86),Front);Pillow(M,Fr,14,56,2,76,0,2,3,L.Frame);const FSkin Clear(M,ESurf::Glass);Pillow(M,Fr,18,52,6,72,1.4,2.4,3,Pane);}
        const V P0(-72,Y*150,Z+112),P1(64,Y*150,Z+92),P2(64,Y*224,Z+116),P3(-72,Y*224,Z+94);ShadeSail(M,P0,P1,P2,P3,14,S.Style==0?C(Teal):L.Trim);{const FSkin Metal0(M,ESurf::Plastic);for(const V& T0:{P0,P1,P2,P3})Rod(M,V(T0.X,T0.Y,Z),T0,3,White,6);}for(int I=0;I<2;++I)Lounger(M,V(-4,Y*(168+I*42.),Z),0,I?C(Coral):C(White));
        Railing(M,V(-98,FMath::Min(Y*12,Y*234),Z),V(-98,FMath::Max(Y*12,Y*234),Z),44,L.Frame==White?C(Steel):L.Frame,4,0xb7dfec);PotPlant(M,V(150,Y*150,Z),1.2,White,Palm,S.Seed+3);
    }StringLights(S,V(X0-70,-Y*20,H+84),V(X0-70,-Y*214,H+84),14,10);for(double E:{-Y*20,-Y*214})Rod(M,V(X0-70,E,H+16),V(X0-70,E,H+86),2.4,Ink,5);}
    // Hedges, palms, steps.
    Clipped(M,S.Floor(-228,Y*180,0),S.Floor(-228,Y*234,0),40,24,S.Seed);Clipped(M,S.Floor(-206,Y*234,0),S.Floor(-60,Y*234,0),44,20,S.Seed+4);Clipped(M,S.Floor(234,-226,0),S.Floor(234,226,0),46,20,S.Seed+8);{const FSkin Slab0(M,ESurf::Concrete);for(int I=0;I<5;++I)Soft(M,S.Floor(-222+I*42,-Y*96,3),{34,54,9},Vary(Pale,I,1,S.Seed,.03),FRotator::ZeroRotator,2);}
    for(int I=0;I<3;++I)Plant(M,S.Floor(I==2?-60:-214+I*20,Y*(I==2?206:190+I*24),0),I==1?1.3:1.9,I==1?Bloom:Palm,S.Seed+I,Coral);Mailbox(M,S.Floor(-228,-Y*106,2),0,L.Door==White?C(Coral):L.Door);
    S.Lamp(V(-80,Mid,130),LampWarm,1.3);S.Lamp(V(-170,Y*60,50),0x7fe6ff,1.1);S.Lamp(V(-60,-Y*178,120),LampWarm,.7);
}

// ---------------------------------------------------------------- trade

static void GiantPineapple(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Skin0=0xffb52e,Deep=0xe08a1c;auto R=[](double T){return 48*FMath::Pow(FMath::Sin(PI*(.12+.76*T)),.62);};
    Lathe(M,V::ZeroVector,{{26,0,Deep},{38,8,Deep},{46,26,Skin0},{50,56,Skin0},{47,86,Skin0},{36,108,Skin0},{22,118,Deep},{0,119,Deep}},16);
    for(int J=0;J<6;++J)for(int I=0;I<10;++I){const double T=(J+.6)/6.4,A=(I+J%2*.5)*2*PI/10,Z=T*118;Ball(M,Rad(A,R(T)-1,Z),V(9,9,8.6),(I+J)%2?C(0xffc94a):C(0xf7a427),6,4);}
    for(int Ring=0;Ring<3;++Ring)for(int I=0;I<7-Ring*2;++I){const double A=(I+Ring*.5)*2*PI/(7-Ring*2),Out=30-Ring*10,Up=34+Ring*20;Worm(M,Curve({{Rad(A,8,112),9,0x3f9a4a},{Rad(A,14+Out*.3,112+Up*.55),10,I%2?C(0x59b85a):C(0x4aa850)},{Rad(A,16+Out,112+Up),.4,0x86d06a}},2),6,V(1,1,1));}
}
static void Stall(FSite& S,V At,double Yaw,double Long,int Kind,C Tent,C Tent2,int Salt)
{
    // Kind: 0 fruit, 1 fish on ice, 2 flowers, 3 vegetables, 4 coconuts and juice. The front looks along -X.
    Batch& M=S.M;const FSpot Spot(M,At,Yaw);const double H=Long*.5;{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Rod(M,V(28,E*(H-3),0),V(28,E*(H-3),172),2.8,White,5);Rod(M,V(-34,E*(H-3),0),V(-34,E*(H-3),148),2.8,White,5);}}
    // Little ridge of cloth, lower towards the buyer.
    {++M.Shades;if(!M.Furled){const FSkin Cloth0(M,ESurf::Cloth);const int N=FMath::Max(3,int(Long/24));for(int I=0;I<N;++I){const double E0=-H-4+(Long+8)*I/N,E1=-H-4+(Long+8)*(I+1)/N;const C K=I%2?Tent2:Tent;Face(M,V(-52,E1,144),V(-52,E0,144),V(36,E0,178),V(36,E1,178),K,K,Shade(K,1.02),Shade(K,1.02));Face(M,V(-52,E0,142),V(-52,E1,142),V(36,E1,176),V(36,E0,176),Shade(K,.72));Flap(M,V(-52,E1,144),V(-52,E0,144),V(-52,E0,130),V(-52,E1,130),K,.03,.25);if(I){const V Q0(-52,E0,144.5),Q1(36,E0,178.5);const V W(0,.6,0);Face(M,Q0-W,Q1-W,Q1+W,Q0+W,Shade(Tent,.86));}}const FSkin Tube(M,ESurf::Plastic);Rod(M,V(-53,-H-4,144),V(-53,H+4,144),2,White,7);Rod(M,V(36,-H-4,178.6),V(36,H+4,178.6),2.4,White,7);for(double E:{-H-4,H+4})Rod(M,V(-53,E,144),V(36,E,178.6),1.8,White,7);for(double E:{-H+3,H-3})Rod(M,V(-34,E,122),V(-51,E,143),1.4,Alu,6);}
     else{const FSkin Cloth0(M,ESurf::Cloth);Rod(M,V(30,-H,172),V(30,H,172),7,Tent,8);}}
    if(Kind==2)
    {
        for(int R=0;R<3;++R){const FSkin Wood0(M,ESurf::Wood);Soft(M,V(-22+R*22,0,12+R*16),{22,Long-10,5},Panel);}const int N=FMath::Max(3,int(Long/32));for(int R=0;R<3;++R)for(int I=0;I<N;++I){const V Q(-22+R*22,-H+12+(Long-24)*(I+.5)/N,15+R*16);constexpr C Petals[]={0xff9ebb,0xffc53d,0xffffff,0xff6b5b,0xa98be6,0xff8a3d};{const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q,{{6,0,Steel},{9,16,(I+R)%2?C(Teal):C(Alu)},{0,16,0x4f7f4a}},7);}M.Oval(Q+V(0,0,21),V(12,12,9),0x5aa445,7,3);for(int J=0;J<6;++J)Ball(M,Q+V(FMath::Cos(J*1.26)*8.4*(J>0),FMath::Sin(J*1.26)*8.4*(J>0),J?27.:31.),V(5.4,5.4,4.8),Petals[(I+R*2+Salt)%6],5,3);}
        return;
    }
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(2,0,30),{44,Long-10,56},Shade(Panel,.92),FRotator::ZeroRotator,3);}
    const FSpot Lean(M,V(-8,0,66),FRotator(-17,0,0));
    if(Kind==1)
    {
        {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,0),{62,Long-6,9},White,FRotator::ZeroRotator,2);Soft(M,V(0,0,5),{56,Long-14,5},0xdff2f8,FRotator::ZeroRotator,2);}constexpr C Scales[]={0x7fa9c4,0xff8a6b,0xa9c4d2,0x5b8bb0,0xffc53d};const int N=int((Long-20)/14);
        const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<N;++I)for(int R=0;R<2;++R){const double E=-H+14+(Long-28)*(I+.5)/N;const C K=Scales[(I/2+R+Salt)%5];const double X=R*28.-15;Worm(M,{{V(X-13,E,9),.4,K},{V(X-8,E,10),4.4,K},{V(X+4,E,10),4,K},{V(X+10,E,9),1.4,K},{V(X+14,E,9),4,Shade(K,.9)}},6,V(1,1,.7));}
        return;
    }
    // Crates tipped towards the street, each with one sort in it.
    static constexpr C Fruit[4][5]={{0xffb52e,0xe5483a,0xff8a2e,0x9fd05a,0xf4d35e},{0,0,0,0,0},{0x5aa84a,0xe8543f,0x8a5bb0,0xff9a35,0xf1ead2},{0x9b6b3f,0x7a9f45,0xffc53d,0x9b6b3f,0xff7f5a}};const auto& Sort=Fruit[Kind==0?0:Kind==3?2:3];const int N=FMath::Max(2,int(Long/46));
    for(int R=0;R<2;++R)for(int I=0;I<N;++I){const double E=-H+4+(Long-8)*(I+.5)/N,X=R*32.-17,W=(Long-8)/N-3;const C K=Sort[(I+R*2+Salt)%5];{const FSkin Wood0(M,ESurf::Wood);Soft(M,V(X,E,3),{30,W,13},0xe0b478,FRotator::ZeroRotator,1.6);}const FSkin Shell(M,ESurf::Plastic);const TGuardValue<int> Simple(M.Detail,0);const int Row=FMath::Max(2,int(W/15));for(int J=0;J<Row;++J)for(int T=0;T<2;++T)M.Oval(V(X-7+T*14,E-W*.5+W*(J+.5)/Row,12+Noise(I+J,T+R,Salt)*3),V(8.4,8.4,7.6),Vary(K,J,T+I,Salt,.08),6,3);}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<N;++I)Soft(M,V(-35,-H+4+(Long-8)*(I+.5)/N,10),{1.6,17,12},I%2?C(Yellow):C(White),FRotator(-8,0,0),.6);}
}
void CoveredMarket(FSite& S)
{
    // Steel halls with light in the ridge, stalls spilling out to the street, fruit, fish and flowers, and somebody's cat next to the fish.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level,Halls=N==1?2:3;constexpr double F=8;const double X0=N==1?-14:-44,X1=228,W=N==1?204:228,H=N==1?176:190;S.Reach(H);S.Trace=0xfff0c8;
    const C Roof=S.Style==0?C(Teal):S.Style==1?C(0xff8a75):S.Style==2?C(0x596a74):S.Style==3?C(0x6f9f7c):C(0x4b565e),Post=S.Style==2||S.Style==4?C(0x3f4b55):C(White),Mark=S.Style==0?C(Coral):S.Style==1?C(Teal):C(Yellow);
    Pavement(S,-243,243,-243,243,0xdfe3e2,0xf2dfb8,2,54);Footing(S,V(X0,-W,F),V(X1,W,F),4,0xe6e6e0);S.Bulk+=V(X0,-W,0);S.Bulk+=V(X1,W,H);
    // Back wall and steel frame.
    {FMass Q(V(X1-22,-W,F),V(X1,W,H),S.Style==4?EWall::Brick:S.Style==3?EWall::Board:EWall::Render,S.Style==4?C(Clinker):S.Style==3?C(Panel):C(0xfff3da),Post);Q.Holes[Back].Add({0,0,90,126,EHole::Shutter,Mark});for(double E:{-1.,1.})Q.Holes[Back].Add({E*130,66,96,50});Raise(S,Q);}
    if(S.Stage>=1){const double Up=S.Done()?H:FMath::Max(20.,FMath::Min(H,S.Cut));for(int I=0;I<=Halls;++I)for(double X:{X0+8,(X0+X1)*.5-6}){const FSkin Metal0(M,ESurf::Plastic);Soft(M,V(X,FMath::Lerp(-W+5,W-5,double(I)/Halls),(Up+F)*.5),{9,9,Up-F},Post,FRotator::ZeroRotator,1.6);}}
    const double Span=2*W/Halls;for(int I=0;I<Halls;++I){const double E0=-W+I*Span,E1=E0+Span,Rise=(N==3&&I==1?92:58),Z=H+(N==3&&I==1?34:0);Vault(S,V(X0,E0,Z),V(X1,E1,Z),Rise,I%2?Mix(Roof,White,.78):Roof,Mix(Roof,White,.5),true);
        if(S.Done()){const FSkin Clear(M,ESurf::Glass);for(int J=0;J<3;++J){const double A=FMath::Lerp(X0+20,X1-20,(J+.12)/3),B=FMath::Lerp(X0+20,X1-20,(J+.88)/3);for(double E:{-1.,1.}){const double Mid=(E0+E1)*.5,D=Span*.13;const V P0(A,Mid,Z+Rise+4),P1(B,Mid,Z+Rise+4),P2(B,Mid+E*D,Z+Rise+1),P3(A,Mid+E*D,Z+Rise+1);if(E>0)Face(M,P0,P1,P2,P3,Pane);else Face(M,P1,P0,P3,P2,Pane);}}}
        if(N==3&&I==1&&S.Stage>=2){const FSkin Coat(M,ESurf::Paint);for(double E:{E0,E1})Soft(M,V((X0+X1)*.5,E,H+17),{X1-X0,5,36},Mix(Roof,White,.5),FRotator::ZeroRotator,1);}}
    if(!S.Done())return;
    {const FSkin Metal0(M,ESurf::Plastic);for(double X:{X0+8,(X0+X1)*.5-6})Rod(M,V(X,-W+4,H-4),V(X,W-4,H-4),4,Post,5);const FSkin Shine(M,ESurf::Glow);for(int I=0;I<Halls;++I)Soft(M,V((X0+X1)*.5,-W+(I+.5)*Span,H+14),{X1-X0-50,6,5},0xfff3d6,FRotator::ZeroRotator,1);}
    // Inside: counters along the back wall and a middle aisle.
    {const FFace B0=InnerWall(V(X0,-W+4,F),V(X1-22,W-4,H),Back);WallShelf(M,B0,16,W*2-24,54,2,34,S.Seed,1.7,Panel);const FSkin Shine(M,ESurf::Glow);PlateOn(M,B0,10,W*2-18,38,142,.6,0xe9dcbc);}
    Stall(S,V(166,Y*130,F),0,150,3,White,White,S.Seed+1);Stall(S,V(166,-Y*60,F),0,170,0,White,White,S.Seed+2);if(N>1){Stall(S,V(62,-Y*150,F),0,120,1,Azure,White,S.Seed+3);Stall(S,V(62,Y*20,F),0,130,4,Yellow,White,S.Seed+4);}
    // Out on the street.
    const double Front0=N==1?-104:-142;Stall(S,S.Floor(Front0,-Y*150,5),0,138,1,Azure,White,S.Seed);Stall(S,S.Floor(Front0,Y*4,5),0,142,0,Mark,White,S.Seed+5);Stall(S,S.Floor(Front0,Y*160,5),0,132,2,0xff9ebb,White,S.Seed+6);
    Cat(M,S.Floor(Front0-52,-Y*122,5),130,0xe6a04c,false);for(int I=0;I<3;++I)PlasticCrate(M,S.Floor(Front0+20,-Y*(72+I*3),5+I*27),I*6,I%2?C(Yellow):C(Azure),I==2?C(0x9fc4d6):C(0),S.Seed+I);PlasticCrate(M,S.Floor(-206,Y*70,5),8,Coral,0xffb52e,S.Seed+4);PlasticCrate(M,S.Floor(-206,Y*106,5),-5,Teal,0x9b6b3f,S.Seed+5);
    for(int I=0;I<2;++I)Sack(M,S.Floor(-60+I*4,Y*(86-I*28.),5),I*20,.9,I?C(Coral):C(Teal));EBike(M,S.Floor(-210,-Y*30,5),80,Yellow);Scooter(M,S.Floor(-196,-Y*222,5),4,Coral,Coral);LitterBin(M,S.Floor(-216,Y*222,5),0,Teal);
    StringLights(S,V(X0-4,-W+6,H-8),V(-226,-W*.6,150),22,12);StringLights(S,V(X0-4,W-6,H-8),V(-226,W*.6,150),22,12);StringLights(S,V(-226,-W*.6,150),V(-226,W*.6,150),16,12);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-W*.6,W*.6})Rod(M,S.Floor(-226,E,0),V(-226,E,152),3.4,Post,6);}
    {const double Size=N==1?.96:N==2?1.1:1.26,Z=H+(N==1?-6:N==2?56:124);const V Seat(X0+(N==1?26:30),0,Z);Plinth(S,Seat,86*Size,96*Size,White);GiantPineapple(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-90,0,70),0xffd98a,1);}if(N==1){const FSkin Metal0(M,ESurf::Plastic);for(double E:{-30.,30.})Rod(M,V(X0+26,E,F),V(X0+26,E,H),4,Post,6);}
    S.Lamp(V(X0+40,-Y*90,H-40),0xfff0d0,1.3);S.Lamp(V(X0+40,Y*90,H-40),0xfff0d0,1.3);S.Lamp(V(Front0-30,0,120),LampWarm,1);
}

static void GiantBag(Batch& M,V At,double Size,double Yaw,C K,C Grip)
{
    // Shopping bag with a face, two handles, tissue looking out.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);const V Lo(-34,-62,0),Hi(34,62,132);RoundBox(M,Lo,Hi,7,3,K,Shade(K,.6));Loop(M,V(-34,-62,120),V(34,62,132),7,1.6,1,Shade(K,.88),Shade(K,.9));for(double X:{-30.,30.})Pipe(M,{V(X,-26,126),V(X,-24,162),V(X,-12,178),V(X,12,178),V(X,24,162),V(X,26,126)},5,Grip,7);
    for(int I=0;I<3;++I)Soft(M,V(-6+I*8,-34+I*32,136+I%2*8),{26,30,34},I%2?C(0xffe3a3):C(White),FRotator(14,I*30,I*18-18),5);
    const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){Ball(M,V(-35,E*20,82),V(3,6,8),Ink,8,5);Spark(M,V(-38.4,E*20-2,85),2,White);Ball(M,V(-34,E*36,66),V(2,7,4.4),0xffb0a4,7,3);}Pipe(M,{V(-35.4,-15,66),V(-36,-9,58),V(-36.4,0,55),V(-36,9,58),V(-35.4,15,66)},3,Ink,5);
}
void ShoppingMall(FSite& S)
{
    // A glass hall with an escalator, two wings full of windows, terraces that step back, a shopping bag you can see from the harbour.
    Batch& M=S.M;const FLook& L=S.Look;const int N=S.Level;constexpr double F=8,G=190,High=134,X0=-262,X1=456,W=462;const int Low=N,Tall=N+1;const double HL=G+(Low-1)*High,HT=G+(Tall-1)*High,HA=HT+40;S.Reach(HA);const C Rose=0xe8608f,Accent=S.Style==1?L.Wall:S.Style==3?C(0x3f9b8c):S.Style==0?C(Rose):C(Yellow);
    Pavement(S,-493,493,-493,493,0xe6e6e4,Mix(Accent,White,.62),2,70);Footing(S,V(X0,-W,F),V(X1,W,F),7,0xeef1f1);
    // The hall stands between the wings, over the entrance.
    constexpr double A0=-374,A1=-92;const double Cy=(A0+A1)*.5;
    auto Wing=[&](double Y0,double Y1,int Floors,bool Big)
    {
        for(int I=0;I<Floors;++I)
        {
            const double Z=I?G+(I-1)*High:F,Z1=G+I*High,Back0=X0+(I?(Big?I*18.:I*30.):0);if(!S.Done()&&S.Cut<Z+10)break;FMass Q(V(Back0,Y0,Z),V(X1,Y1,Z1),I%2?L.Skin2:L.Skin,I%2?(L.Wall2==Teal?C(0xf6e6ec):L.Wall2):L.Wall,L.Frame);Q.Round=26;const int Across=FMath::Max(1,int((Y1-Y0)/(I?150:240)));
            for(int J=0;J<Across;++J){const double At=FMath::Lerp(Y0,Y1,(J+.5)/Across),Wd=(Y1-Y0)/Across;if(I)Q.Holes[Front].Add({At,14,Wd*.76,96,EHole::Slide});else Q.Holes[Front].Add({At,0,FMath::Min(196.,Wd*.84),148,EHole::Store,0,At});}
            for(int J=0;J<3;++J)Q.Holes[Big?Right:Left].Add({FMath::Lerp(Back0,X1,(J+.5)/3),I?26.:30.,I?120.:130.,I?70.:96.,EHole::Slide});   // the other side looks into the hall
            for(int J=0;J<2;++J)Q.Holes[Back].Add({FMath::Lerp(Y0,Y1,(J+.5)/2),I?40.:0.,I?90.:FMath::Min(130.,(Y1-Y0)*.36),I?56.:134.,I?EHole::Window:EHole::Shutter,Accent});Raise(S,Q);
            if(S.Done()){const FSkin Shell(M,ESurf::Plastic);Loop(M,V(Back0,Y0,Z1-9),V(X1,Y1,Z1+3),26,4,1,I%2?Accent:C(White),I%2?Accent:C(White));const FSkin Shine(M,ESurf::Glow);Loop(M,V(Back0,Y0,Z1-13),V(X1,Y1,Z1-9),26,2,1,LampWarm,LampWarm);}
            if(I)Terrace(S,V(X0+(Big?(I-1)*18.:(I-1)*30.)+6,Y0+12,Z-4),V(Back0-2,Y1-12,Z-4),1,White,0,Accent,White);
        }
        const double Bk=X0+(Floors-1)*(Big?18.:30.);Parapet(S,V(Bk,Y0,0),V(X1,Y1,G+(Floors-1)*High+12),12,(Floors-1)%2?(L.Wall2==Teal?C(0xf6e6ec):L.Wall2):L.Wall,Accent,0xd0d5d6,26);
    };
    Wing(-W,A0-6,Low,false);Wing(A1+6,W,Tall,true);
    {
        FMass Q(V(X0+30,A0,F),V(X1-40,A1,HA),EWall::Render,White,White);Q.Skip=1<<Left|1<<Right;Q.Round=2;Q.Holes[Front].Add({Cy,0,A1-A0-26,150,EHole::Store,0,Cy});Q.Holes[Front].Add({Cy,158,A1-A0-26,HA-F-190,EHole::Open});Q.Holes[Back].Add({Cy,40,150,HA-F-110,EHole::Slide});Raise(S,Q);
        if(!S.Done())return;
        // Curved glass roof over the hall.
        constexpr int Arc=8;const double Ax=X0+18,Bx=X1-46;auto At=[&](double X,int I,double Off=0){const double T=I*PI/Arc;return V(X,Cy-FMath::Cos(T)*((A1-A0)*.5+8+Off),HA+FMath::Sin(T)*(62+Off));};{const FSkin Clear(M,ESurf::Glass);const FSpot Whole(M,V::ZeroVector);for(int I=0;I<Arc;++I){Face(M,At(Ax,I),At(Bx,I),At(Bx,I+1),At(Ax,I+1),Vary(Pane,I,1,S.Seed,.03));}for(double X:{Ax,Bx}){const int O=M.Vertex(V(X,Cy,HA),V(X<0?-1:1,0,0),Pane);for(int I=0;I<=Arc;++I)M.Vertex(At(X,I),V(X<0?-1:1,0,0),Pane);for(int I=0;I<Arc;++I)if(X<0)M.TriangleIndex(O,O+1+I,O+2+I);else M.TriangleIndex(O,O+2+I,O+1+I);}}
        const FSkin Metal0(M,ESurf::Plastic);for(int I=1;I<4;++I)Rod(M,V(X0+27,FMath::Lerp(A0+13,A1-13,I/4.),F+158),V(X0+27,FMath::Lerp(A0+13,A1-13,I/4.),HA-32),2.6,White,4);for(double Z=F+238;Z<HA-50;Z+=80)Rod(M,V(X0+27,A0+13,Z),V(X0+27,A1-13,Z),2.6,White,4);
        for(int J=0;J<=6;++J){TArray<V,TInlineAllocator<12>> Rib;for(int I=0;I<=Arc;++I)Rib.Add(At(FMath::Lerp(Ax,Bx,J/6.),I,1));Pipe(M,Rib,J%6?3.4:6,White,5);}for(int I:{0,4,8})Rod(M,At(Ax,I,1),At(Bx,I,1),4,White,5);
    }
    // Behind the glass: an escalator, palms, hanging banners.
    Room(S,V(X0+44,A0+12,F+1),V(X0+276,A1-12,HA-38),0xfff6ea,0xe9dfcf,[&]
    {
        const V E0(X0+82,Cy+86,F+4),E1(X0+224,Cy+86,G+8);for(int Lane=0;Lane<2;++Lane){const V Off(0,-Lane*50.,0);const V Path[4]={E0+Off-V(26,0,0),E0+Off,E1+Off,E1+Off+V(30,0,0)};{const FSkin Steel0(M,ESurf::Metal);Sweep(M,MakeArrayView(Path,4),40,9,Alu,Steel);}const FSkin Rail0(M,ESurf::Plastic);for(double E:{-20.,20.}){TArray<V,TInlineAllocator<4>> Hand;for(const V& Q:Path)Hand.Add(Q+V(0,E,46));Pipe(M,Hand,4,Ink,5);Flap(M,Path[1]+V(0,E,42),Path[2]+V(0,E,42),Path[2]+V(0,E,6),Path[1]+V(0,E,6),0xbfe3ee);}for(int I=0;I<9;++I)Soft(M,FMath::Lerp(E0,E1,(I+.5)/9)+Off+V(0,0,9),{15,32,8},I%2?C(Steel):C(0xaab4b9),FRotator::ZeroRotator,1);}
        Soft(M,V(X0+252,Cy,G+2),{44,A1-A0-28,10},White);Railing(M,V(X0+232,A0+18,G+6),V(X0+232,Cy+8,G+6),46,White,3,0xbfe3ee);for(double E:{A0+44,Cy-10})PotPlant(M,V(X0+92,E,F+1),2.3,White,Palm,S.Seed+int(E));Counter(M,V(X0+138,A0+60,F+1),V(X0+168,A0+150,F+58),Accent,White);
        constexpr C Dyes[]={Coral,Yellow,Teal,Azure};for(int I=0;I<4;++I)Flap(M,V(X0+60,A0+50+I*50,HA-46),V(X0+60,A0+84+I*50,HA-46),V(X0+60,A0+84+I*50,HA-140-I%2*30),V(X0+60,A0+50+I*50,HA-140-I%2*30),Dyes[(I+S.Seed)%4],.01,.12);
    });
    // Shop windows.
    const double Bay0=(W-A1-6)/2;for(int I=0;I<2;++I)
    {
        const double C0=A1+6+Bay0*(I+.5);Room(S,V(X0+14,C0-92,F+1),V(X0+134,C0+92,F+146),I?C(0xfff0f4):C(0xf0f8ff),0xe2dcd2,[&]{if(I){for(int J=0;J<3;++J)Mannequin(M,V(X0+38,C0-60+J*44,F+1),J*8,J%2?C(Yellow):C(Coral),J%2?C(0x5b7fae):C(White));ClothRail(M,V(X0+96,C0+30,F+1),0,96,S.Seed);WallShelf(M,InnerWall(V(X0+14,C0-92,F+1),V(X0+134,C0+92,F+146),Back),10,170,70,2,30,S.Seed+8,1.4);}
            else{const FFace B0=InnerWall(V(X0+14,C0-92,F+1),V(X0+134,C0+92,F+146),Back);WallShelf(M,B0,10,174,24,4,28,S.Seed,1.7);Counter(M,V(X0+58,C0-40,F+1),V(X0+84,C0+40,F+56),Azure,White);for(int J=0;J<3;++J)Plush(M,V(X0+36,C0-56+J*56,F+1),0,1.6,J==1?C(0xffd257):C(0xe0a566));}});
    }
    Room(S,V(X0+14,-W+16,F+1),V(X0+124,A0-22,F+146),0xf3e2c8,0xb98a5c,[&]{Counter(M,V(X0+76,-W+22,F+1),V(X0+100,A0-28,F+60),Panel,White);CoffeeMachine(M,V(X0+90,-W+44,F+60),0);});
    // Fins, screens and signs on the front of the big wing.
    const FFace Fr=SideOf(V(X0,A1+6,F),V(X1,W,HT),Front);
    {const double Sz=G+(N>1?High:0);constexpr C Fins[]={Coral,Yellow,Teal,Azure,0xa98be6,0xff9ebb};const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<9;++I)if(I!=4)Soft(M,V(X0+(N>1?36:18)-9,A1+34+I*(W-A1-56)/8.,Sz+High*.5),{26,8,High-20},Fins[(I+S.Seed)%6],FRotator::ZeroRotator,2);}
    LightBox(S,Fr,Fr.Map(A1+6+Bay0*.5),G-F-20,150,28,Azure,White,20);LightBox(S,Fr,Fr.Map(A1+6+Bay0*1.5),G-F-20,150,28,Accent,White,17);{const FFace Fl=SideOf(V(X0,-W,F),V(X1,A0-6,HL),Front);LightBox(S,Fl,Fl.Map((A0-6-W)*.5),G-F-20,66,28,0x8a5236,White,1);}
    {const double Size=N==1?1.5:N==2?1.75:2.;const V Seat(X0+(N==1?74:N==2?96:118),180,HT+2);Plinth(S,Seat,100*Size,146*Size,White);GiantBag(M,Seat+V(0,0,14),Size,0,Coral,White);S.Lamp(Seat+V(-140,0,110),0xffd0c4,1.4);for(int I=0;I<12;++I)S.Blink(Seat+V(-51*Size,(I-5.5)*11.6*Size,16),4.6,I%2?0xfff0c4:0xffb0c8,I/12.);}
    // Roofs.
    RoofGear(S,V(40,A1+40,HT+1),V(X1-30,W-40,HT+1),3,N==3?4:7);{const double Rz=HL+1;const double Rx=X0+(Low-1)*30.;Deck(S,V(Rx+20,-W+20,Rz-1),V(Rx+240,A0-24,Rz+6),Decking,true);TableSet(M,V(Rx+80,-W+52,Rz+6),20,White,Accent,2);if(N>1)TableSet(M,V(Rx+178,-W+56,Rz+6),50,White,Teal,2);Parasol(M,V(Rx+88,-W+52,Rz+6),58,164,Accent,White);RoofGear(S,V(60,-W+10,Rz),V(X1-20,A0-20,Rz),5,3);}
    if(N>2)
    {
        // A cinema dome and a little garden on top.
        const V O(250,250,HT+2);{const FSkin Shell(M,ESurf::Paint);Lathe(M,O,{{124,0,White},{124,30,White},{112,64,0x7a6cd0},{84,92,0x7a6cd0},{44,110,0x8d80dc},{0,116,0x8d80dc}},24);}{const FSkin Shine(M,ESurf::Glow);Lathe(M,O+V(0,0,20),{{125,0,LampWarm},{127,3,LampWarm},{125,6,LampWarm}},24);}SignIcon(M,FFace{O+V(-122,32,30),V(0,-1,0),V(-1,0,0)},32,2,2.4,40,20,Yellow);for(int I=0;I<3;++I)Planter(M,V(X0+140+I%2*8,A1+90+I*170,HT+1),{84,30,28},90,White,I%2?Shrub:Palm,S.Seed+I);
    }
    // Plaza.
    Canopy(S,V(X0-74,A0+4,F+152),V(X0+36,A1-4,F+163),Accent,White,18,LampWarm);for(double E:{A0+22,A1-22})Column(M,V(X0-58,E,5),F+148,6,White,8);
    const V O=S.Floor(-392,60,5);{const FSkin Edge(M,ESurf::Tile);Lathe(M,O,{{74,-8,0xd9e3e6},{74,26,White},{62,28,White},{58,22,0xbfe6ee},{58,8,0xbfe6ee}},26);}{const FSkin Water(M,ESurf::Glow);Lathe(M,O,{{59,20,0x35b6d8},{0,21,0x6fd8ec}},26);Worm(M,{{O+V(0,0,18),7,0xd6f4fb},{O+V(0,0,72),9,0xeafaff},{O+V(0,0,92),.4,White}},8);for(int I=0;I<6;++I)Worm(M,Curve({{O+V(0,0,84),4,0xeafaff},{O+Rad(I*PI/3,22,82),4,0xeafaff},{O+Rad(I*PI/3,40,26),.5,0xd6f4fb}},2),5);}S.Lamp(O+V(0,0,70),0x9fe8ff,1.1);
    for(double E:{-1.,1.})BenchSeat(M,O+V(0,E*116,0),E*90,White,Accent);for(int I=0;I<3;++I)Planter(M,S.Floor(-468,-430+I*130,5),{84,34,34},90,White,I%2?Bloom:Palm,S.Seed+I,Accent);for(int I=0;I<3;++I)PotPlant(M,S.Floor(-302,190+I*116,5),1.6,White,Palm,S.Seed+I*3);
    Van(M,S.Floor(-404,410,5),90,White,Accent,20);IceFreezer(M,S.Floor(-318,262,5),0,Azure);Parasol(M,S.Floor(-330,330,5),76,180,Accent,White);TableSet(M,S.Floor(-352,300,5),30,White,Accent,2);ABoard(M,S.Floor(-410,-440,5),0,0x8a5236,1);TableSet(M,S.Floor(-356,-430,5),20,White,Teal,2);LitterBin(M,S.Floor(-330,-80,5),0,Teal);for(int I=0;I<6;++I)Bollard(M,S.Floor(-484,-60+I*46,5),Ink);
    for(int I=0;I<3;++I)EBike(M,S.Floor(-420+I*3,-390+I*27,5),180,I%2?Teal:Yellow);
    S.Lamp(V(X0-60,Cy,130),0xfff2dc,1.6);S.Lamp(V(X0-60,40,130),0xeaf4ff,1.2);S.Lamp(V(X0-60,320,130),0xffe6f0,1.2);S.Lamp(V(X0+80,Cy,HA-60),0xfff2dc,1.2);
}

static void Coin(Batch& M,V O,V U,V W,double R,C K,int Seg=12){const V Nn=V::CrossProduct(U,W);const int I=M.Vertex(O,Nn,K);for(int J=0;J<Seg;++J)M.Vertex(O+U*(FMath::Cos(J*2*PI/Seg)*R)+W*(FMath::Sin(J*2*PI/Seg)*R),Nn,K);for(int J=0;J<Seg;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%Seg);}
static void Die(Batch& M,V At,double Size,FRotator Turn,C K,C Pip)
{
    const FSpot Spot(M,At,Turn);const FSkin Shine(M,ESurf::Glow);const double H=Size*.5,D=Size*.25;Soft(M,V::ZeroVector,V(Size),K,FRotator::ZeroRotator,Size*.14);
    auto Dots=[&](V O,V U,V W,int N){auto Dot=[&](double A,double Z){Coin(M,O+U*(A*D)+W*(Z*D)+V::CrossProduct(U,W)*.8,U,W,Size*.09,Pip);};if(N%2)Dot(0,0);if(N>1){Dot(-1,-1);Dot(1,1);}if(N>3){Dot(1,-1);Dot(-1,1);}if(N>5){Dot(-1,0);Dot(1,0);}};
    const V X=V::ForwardVector,E=V::RightVector,Z=V::UpVector;Dots(-X*H,-E,Z,5);Dots(X*H,E,Z,2);Dots(-E*H,X,Z,3);Dots(E*H,-X,Z,4);Dots(Z*H,X,E,6);
}
constexpr C Rouge=0xd8323f,RougeDeep=0xa8202f;
static double CasinoTop(int N){return N==1?196:N==2?322:336;}
static V CasinoJet(const FSite& S){return V(-156,S.Side*152,5);}
void GoldCasino(FSite& S)
{
    // Round, red and gold, with more light bulbs than sense. A fountain, a carpet, a man in a uniform.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double F=14,H=196,Cx=56;const double R=N==1?164:174,Top=CasinoTop(N);S.Reach(Top);S.Trace=0;const C Red=S.Style==1?C(0x8a3fb0):S.Style==2?C(0x2f3b55):S.Style==3?C(0x1f8a6c):S.Style==4?C(0x9c2f38):Rouge,Deep=Shade(Red,.74);const V O(Cx,0,0);
    Pavement(S,-243,243,-243,243,0xf0ece2,0xf0d9a0,2,54);{const FSkin Slab0(M,ESurf::Concrete);Lathe(M,O,{{R+14,-30,0xe6ddc8},{R+14,F-4,0xf4ecd8},{R+11,F,0xf4ecd8},{0,F,0xf4ecd8}},36);}
    S.Bulk+=V(Cx-R,-R,0);S.Bulk+=V(Cx+R,R,Top);
    constexpr int Seg=28;auto Ring=[&](double Q,double Z0,double Z1,bool Main)
    {
        const double Hi=S.Done()?Z1:FMath::Min(Z1,S.Cut);if(Hi<=Z0+4)return;
        for(int I=0;I<Seg;++I){const double A=(I-.5)*2*PI/Seg+PI,B=(I+.5)*2*PI/Seg+PI;const V P0=O+Rad(A,Q,Z0),P1=O+Rad(B,Q,Z0),P2=O+Rad(B,Q,Hi),P3=O+Rad(A,Q,Hi);{const FSkin Coat(M,S.Done()?ESurf::Paint:ESurf::Concrete);const C K=S.Done()?(I%2?Red:C(0xfff4e0)):C(0xb3b8ba);Face(M,P0,P1,P2,P3,Shade(K,.93),Shade(K,.93),K,K);}
            if(!S.Done())continue;if(I%2==0){const FSkin Clear(M,ESurf::Glass);const double Mid=(A+B)*.5,Hf=(B-A)*.33;const double W0=Z0+(Main?52:26),W1=Hi-(Main?58:34);Face(M,O+Rad(Mid-Hf,Q+1.6,W0),O+Rad(Mid+Hf,Q+1.6,W0),O+Rad(Mid+Hf,Q+1.6,W1),O+Rad(Mid-Hf,Q+1.6,W1),0xe8c98a,0xe8c98a,0xffe2a6,0xffe2a6);}
            const FSkin Shell(M,ESurf::Plastic);Rod(M,P0,P3,3.4,Gold,5);}
        if(!S.Done())return;const FSkin Shell(M,ESurf::Plastic);Lathe(M,O,{{Q+1,Hi-26,GoldDeep},{Q+11,Hi-16,Gold},{Q+13,Hi-6,Gold},{Q+13,Hi+2,0xffe08a},{Q+4,Hi+5,0xffe08a},{0,Hi+5,0xe9ded0}},Seg);Lathe(M,O,{{Q+5,Z0,GoldDeep},{Q+5,Z0+12,Gold},{Q,Z0+15,Gold}},Seg);
        const FSkin Shine(M,ESurf::Glow);Lathe(M,O,{{Q+3,Hi-30,LampWarm},{Q+9,Hi-31,LampWarm}},Seg);
    };
    Ring(R,F,H,true);if(N>1)Ring(R-34,H+4,Top-4,false);
    // Portico with the only straight walls of the house.
    {const double P1=H-34;FMass Q(V(-150,-78,F),V(-88,78,P1),EWall::Render,Red,Gold);Q.Round=14;Q.Skip=1<<Back;Q.Holes[Front].Add({0,0,122,122,EHole::Store,0,0});Raise(S,Q);if(S.Done()){const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-198,-92,P1),V(-84,92,P1+20),26,3,Gold,0xffe08a,5);FlatTop(S,V(-198,-92,P1),V(-84,92,P1+20),26,0xffe08a);for(int I=0;I<9;++I)Pillow(M,SideOf(V(-198,-92,P1),V(-84,92,P1+20),Front),30+I*15.,38+I*15.,5,14,0,2.4,1.2,I%2?C(0xffe9a8):Red);const FSkin Shine(M,ESurf::Glow);Loop(M,V(-198,-92,P1-5),V(-84,92,P1),26,-4,16,LampWarm,LampWarm);}}
    if(!S.Done())return;
    Room(S,V(-138,-62,F+1),V(-40,62,F+122),0x8a2434,0xc79a4a,[&]{const FFace B0=InnerWall(V(-138,-62,F+1),V(-40,62,F+122),Back);for(int I=0;I<4;++I){const V Q(-62,-45+I*30,F+1);RoundBox(M,Q-V(12,12,0),Q+V(12,12,66),4,3,I%2?C(Gold):C(Coral),White);const FFace G=SideOf(Q-V(12,12,0),Q+V(12,12,66),Front);PlateOn(M,G,3,21,34,56,1,0xbdf3ff);for(int J=0;J<3;++J)PlateOn(M,G,4.6+J*5.4,9+J*5.4,40,50,1.6,J==1?C(Coral):C(Gold));}(void)B0;Lathe(M,V(-96,0,F+84),{{4,24,Gold},{26,12,0xfff3c8},{18,2,0xfff3c8},{0,-8,0xfff3c8}},12);});
    for(double E:{-74.,-52.,52.,74.})Column(M,V(-188+(FMath::Abs(E)>60?10:0),E,6),H-34-F-6,5.4,Gold,8);
    // Dome in stripes, and what stands on it.
    {
        const double Q=N>1?R-44:R-22,Rise=N==1?96:92,Z=Top+2;constexpr int Rows=10,Gores=14,Per=4;const FSkin Shell(M,ESurf::Plastic);
        // Fourteen gores of painted sheet, a gold rib over every seam, a course of small lamps halfway up, a gutter where it lands.
        auto Skin1=[&](double A0,double T,double Off){return O+Rad(A0,FMath::Cos(T)*(Q+Off),Z+FMath::Sin(T)*(Rise+Off));};
        for(int G0=0;G0<Gores;++G0)
        {
            const C K=G0%2?C(Gold):Red;const int Base=M.Pos.Num();for(int J=0;J<=Rows;++J)for(int I=0;I<=Per;++I){const double A=(G0+double(I)/Per)*2*PI/Gores,T=FMath::Min(J*PI*.5/Rows,PI*.4995);const V N0=(Rad(A,FMath::Cos(T)/Q)+V(0,0,FMath::Sin(T)/Rise)).GetSafeNormal();M.Vertex(Skin1(A,T,0),N0,Shade(K,.95+.09*J/Rows));}
            for(int J=0;J<Rows;++J)for(int I=0;I<Per;++I){const int A=Base+J*(Per+1)+I;M.TriangleIndex(A,A+1,A+Per+2);M.TriangleIndex(A,A+Per+2,A+Per+1);}
            TArray<V,TInlineAllocator<12>> Rib;for(int J=0;J<=Rows;++J)Rib.Add(Skin1(G0*2*PI/Gores,FMath::Min(J*PI*.5/Rows,1.42),.6));Pipe(M,Rib,2.6,GoldDeep,6);
            for(double T:{.42,.86}){const V D=Skin1((G0+.5)*2*PI/Gores,T,1.2);Ball(M,D,V(4.4),G0%2?C(0xfff4d0):C(Gold),8,5);}
        }
        Lathe(M,O+V(0,0,Z),{{Q+9,-4,GoldDeep},{Q+9,5,Gold},{Q+6,7,0xffe08a},{Q-2,7,0xffe08a}},40);
        const V Tip=O+V(0,0,Z+Rise);if(N<3){Lathe(M,Tip-V(0,0,10),{{30,0,GoldDeep},{30,5,Gold},{24,8,Gold},{22,13,0xffe08a},{11,17,Gold},{7,24,Gold},{7,29,Gold},{10,31,0xffe08a},{0,33,0xffe08a}},20);GiantStar(M,Tip+V(0,0,50),1.1,0,Gold);}S.Blink(Tip+V(0,0,N<3?90:20),6,0xfff0b0,0);
    }
    if(N>2)
    {
        // A sign as tall as the lighthouse: a curved red sail with bulbs along the edge.
        const FSpot SailAt(M,V(150,-Y*64,0),FRotator::ZeroRotator);{const FSkin Shine(M,ESurf::Glow);constexpr int K=9;auto At=[&](int I,double E,double X){const double T=double(I)/K,W=FMath::Lerp(62.,20.,T*T);return V(X+34*T*T,E*W+Y*16*FMath::Sin(T*2.4),F+T*640);};for(int I=0;I<K;++I){const C T=I%2?Red:Shade(Red,1.12);Face(M,At(I,1,-12),At(I,-1,-12),At(I+1,-1,-12),At(I+1,1,-12),T);Face(M,At(I,-1,12),At(I,1,12),At(I+1,1,12),At(I+1,-1,12),T);Face(M,At(I,-1,-12),At(I,-1,12),At(I+1,-1,12),At(I+1,-1,-12),Gold);Face(M,At(I,1,12),At(I,1,-12),At(I+1,1,-12),At(I+1,1,12),Gold);}Face(M,At(K,1,-12),At(K,-1,-12),At(K,-1,12),At(K,1,12),Gold);
            for(int I=1;I<K;++I)for(double E:{-1.,1.})S.Blink(At(I,E,-14),5,I%2?0xfff0b0:0xff9ebb,I/9.);for(int I=0;I<3;++I){const V Q=At(4+I*2,0,-13);SignIcon(M,FFace{Q-V(0,-30,30),V(0,-1,0),V(-1,0,0)},30,30,1,52-I*8,I==1?11:20,I==1?C(White):C(Gold));}}
        S.Lamp(V(-60,0,520),0xffb0a0,1.2);
    }
    // Dice on the edge of the roof, chips next to them.
    {const double Z=H+8;const V D0(Cx-R+(N==1?46:16),Y*34,Z),D1(Cx-R+(N==1?30:12),-Y*30,Z);const double Sz=N==1?58:52;if(N==1){Plinth(S,V(Cx-R+40,0,Z-4),76,150,Gold);}Die(M,D0+V(0,0,Sz*.5+8),Sz,FRotator(0,Y*18,0),White,Red);Die(M,D1+V(-2,0,Sz*.5+8),Sz*.92,FRotator(0,-Y*24,0),Red,White);S.Lamp(D0+V(-90,0,60),0xffe0b0,1);
     const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<5;++I){const C K=I%2?C(Teal):C(Gold);const V Q=S.Floor(-60,-Y*214,5+I*7);Lathe(M,Q,{{20,0,K},{21,2,K},{21,5,K},{19,7,White},{0,7,White}},14);}}
    for(int I=0;I<Seg;++I)S.Blink(O+Rad(I*2*PI/Seg,R+13,H-8),4.8,I%2?0xfff0b0:0xffc0a8,(I%7)/7.);if(N>1)for(int I=0;I<Seg;I+=2)S.Blink(O+Rad(I*2*PI/Seg,R-20,Top-12),4.4,I%4?0xfff0b0:0xffc0a8,(I%8)/8.);for(int I=0;I<9;++I)S.Blink(V(-200,-80+I*20,H-24),4.4,I%2?0xfff0b0:0xff9ebb,I/9.);
    // Carpet, rope, doorman, black car.
    {const FSkin Cloth0(M,ESurf::Cloth);RoundBox(M,V(-242,-40,-4),V(-148,40,8),2,1,Rouge,0xe04452);for(double E:{-1.,1.})Soft(M,V(-195,E*36,8.4),{92,3,1},Gold,FRotator::ZeroRotator,.4);}for(double E:{-1.,1.}){const V Line[3]={V(-234,E*54,5),V(-206,E*54,5),V(-178,E*56,5)};QueueRail(M,MakeArrayView(Line,3),Rouge);}
    {
        const TGuardValue<int> Simple(M.Detail,0);Folk::FLook Man;Man.Hair=Folk::EHair::Crop;Man.Top=Folk::ETop::Jacket;Man.Low=Folk::ELow::Trousers;Man.Hat=Folk::EHat::Cap;Man.Tall=1.05f;Man[Folk::Skin]=0xc98f64;Man[Folk::Top]=0xb3262f;Man[Folk::Trim]=Gold;Man[Folk::Low]=0x2a2f36;Man[Folk::Shoe]=0x20242a;Man[Folk::Hat]=0xb3262f;
        Folk::DrawCharacter(M,Man,Folk::Act(Folk::EAct::Idle,.4,1),FTransform(FRotator(0,180,0),V(-206,Y*76,6)),2);
    }
    {const V Q=S.Floor(-150,-Y*168,5);Car(M,Q,0,0x232b33,0);const FSkin Shell(M,ESurf::Plastic);Soft(M,Q+V(-107,0,34),{4,44,10},Gold,FRotator::ZeroRotator,1.4);for(double E:{-1.,1.})Soft(M,Q+V(0,E*47,38),{150,2.4,3},Gold,FRotator::ZeroRotator,.8);}
    // Fountain basin; the water jumps in the motion layer.
    {const V Q=CasinoJet(S);{const FSkin Edge(M,ESurf::Tile);Lathe(M,Q,{{62,-10,GoldDeep},{62,18,Gold},{56,24,0xffe08a},{50,22,Gold},{46,8,0xbfe6ee}},24);Lathe(M,Q,{{12,8,Gold},{9,34,Gold},{26,42,Gold},{28,47,0xffe08a},{0,45,0x7fdcec}},14);}{const FSkin Water(M,ESurf::Glow);Lathe(M,Q,{{49,16,0x35b6d8},{0,17,0x6fd8ec}},24);}S.Lamp(Q+V(0,0,70),0xffe2a0,1.1);}
    for(double E:{-1.,1.})PotPlant(M,V(-124,E*104,6),1.75,Gold,Palm,S.Seed+int(E));PotPlant(M,S.Floor(214,Y*206,5),1.7,Gold,Palm,S.Seed+4);PotPlant(M,S.Floor(214,-Y*206,5),1.5,Gold,Palm,S.Seed+5);Planter(M,S.Floor(-224,Y*216,5),{40,30,30},90,Gold,Bloom,S.Seed,Rouge);
    S.Lamp(V(-190,0,120),0xffd9a0,1.6);S.Lamp(V(Cx,-R-30,130),0xffc0b0,.9);S.Lamp(V(Cx,R+30,130),0xffc0b0,.9);
}

// ---------------------------------------------------------------- on the water

constexpr double SeaZ=-64;
void Stilts(FSite& S,std::initializer_list<P> At,double R,C K)
{
    // While the deck is not laid yet the beams on top of the piles show.
    if(S.Stage<2){FBox2D Box(ForceInit);for(const P& Q:At)Box+=Q;const FSkin Beam(S.M,ESurf::Wood);for(int I=0;I<3;++I){const double E=FMath::Lerp(Box.Min.Y,Box.Max.Y,I*.5),X=FMath::Lerp(Box.Min.X,Box.Max.X,I*.5);Soft(S.M,V((Box.Min.X+Box.Max.X)*.5,E,-9),{Box.Max.X-Box.Min.X+16,11,11},0xc39a6b,FRotator::ZeroRotator,1.4);Soft(S.M,V(X,(Box.Min.Y+Box.Max.Y)*.5,-19),{11,Box.Max.Y-Box.Min.Y+16,11},0xb0875a,FRotator::ZeroRotator,1.4);}}
    Batch& M=S.M;const FSkin Post0(M,ESurf::Wood);for(const P& Q:At){const double Low=S.Lift(Q.X,Q.Y)-24;Pipe(M,{V(Q.X,Q.Y,Low),V(Q.X,Q.Y,SeaZ+6),V(Q.X,Q.Y,-8)},R,K,8);Lathe(M,V(Q.X,Q.Y,SeaZ-6),{{R+1.4,0,White},{R+1.4,13,White}},8);}
}
void WaterBungalow(FSite& S)
{
    // White boards and warm wood on piles. A ladder goes down into the sea, a net hangs over it, and a piece of the floor is glass.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;S.Trace=0;constexpr double F=12;const double H=N<3?164:158,Up=N>2?120:0,X0=-104,X1=N==1?62:84,A=FMath::Min(-Y*196,Y*52),B=FMath::Max(-Y*196,Y*52);S.Reach(H+Up);
    const C Wood0=S.Style==4?C(0xb98258):S.Style==2?C(0xb9a58c):C(0xd3a673),Coat=S.Style==1?Mix(S.Look.Wall,0xfbf6ec,.5):S.Style==2?C(0xe3e6e6):C(0xfbfaf5),Roof=S.Style==1?C(0xeef2f3):S.Style==2?C(0x55636c):S.Style==4?C(0x6f5a50):S.Style==3?C(0x7c9a84):C(0x4fa6a6),Rail=S.Style==2||S.Style==4?C(0x4a565e):C(White);
    // Deck: a way in as wide as the boardwalk, the platform, and behind it the corner where the net hangs.
    Deck(S,V(-248,-98,-10),V(-122,98,0),Wood0,true);Deck(S,V(-124,-232,-10),V(X1+8,232,0),Wood0,true);Deck(S,V(X1+6,FMath::Min(-Y*232,Y*104),-10),V(234,FMath::Max(-Y*232,Y*104),0),Wood0,true);
    if(S.Stage>=1){const C Post0=0x8a6a4a;Stilts(S,{P(-226,-78),P(-226,78),P(-104,-212),P(-104,0),P(-104,212),P(30,-212),P(30,212),P(210,-Y*212),P(210,-Y*60),P(210,Y*84),P(224,Y*222)},7.4,Post0);}
    FMass Q(V(X0,A,F-12),V(X1,B,H),EWall::Board,Coat,White);const double Mid=(A+B)*.5;Q.Holes[Front].Add({Y*4,12,74,122,EHole::GlassDoor});Q.Holes[Front].Add({-Y*116,48,92,68});Q.Holes[Back].Add({Mid,12,170,126,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,48,84,66,EHole::Slide});Raise(S,Q);
    if(N>2)
    {
        const double C0=FMath::Min(-Y*190,-Y*40),C1=FMath::Max(-Y*190,-Y*40);FMass T(V(X0+10,C0,H+8),V(X1-10,C1,H+Up),EWall::Board,Shade(Panel,1.06),White);T.Holes[Front].Add({(C0+C1)*.5,16,86,72,EHole::Slide});T.Holes[Back].Add({(C0+C1)*.5,6,96,90,EHole::Slide});for(int D:{Left,Right})T.Holes[D].Add({(X0+X1)*.5,26,70,56});
        if(S.Stage>=2){const FSkin Slab0(M,S.Done()?ESurf::Paint:ESurf::Concrete);RoundBox(M,V(X0-22,A-16,H),V(X1+26,B+16,H+10),5,2,White,0xe3e8e8,2);}Raise(S,T);SheetRoof(S,V((X0+X1)*.5,(C0+C1)*.5,H+Up),C1-C0+36,X1-X0+34,34,Roof,White);
    }
    else SheetRoof(S,V((X0+X1)*.5,Mid,H),B-A+44,X1-X0+66,N==1?42:48,Roof,White);
    if(!S.Done())return;
    // Rails, a lit edge, the way in.
    auto Side0=[&](V P0,V P1,int Posts){Railing(M,P0,P1,46,Rail,Posts,0xb7dfec);};for(double E:{-1.,1.})Side0(V(-244,E*92,0),V(-126,E*92,0),2);Side0(V(-118,-Y*228,0),V(228,-Y*228,0),5);Side0(V(-118,-Y*94,0),V(-118,-Y*228,0),2);Side0(V(-118,Y*94,0),V(-118,Y*228,0),2);Side0(V(-118,Y*228,0),V(X1,Y*228,0),3);
    {const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){Soft(M,V(-184,E*99,-6),{120,2.4,3},LampWarm,FRotator::ZeroRotator,.6);Soft(M,V(-60,E*233,-6),{122,2.4,3},LampWarm,FRotator::ZeroRotator,.6);}Soft(M,V(235,-Y*64,-6),{2.4,320,3},LampWarm,FRotator::ZeroRotator,.6);}
    Canopy(S,V(X0-46,Y*4-54,F+128),V(X0+4,Y*4+54,F+135),S.Style==0?C(Teal):Roof,White,5,LampWarm);for(double E:{-1.,1.})PotPlant(M,V(X0-20,Y*4+E*58,0),1.1,White,E>0?Palm:Bloom,S.Seed);{const FSkin Rug(M,ESurf::Cloth);Soft(M,V(X0-24,Y*4,2),{26,52,3},Teal,FRotator::ZeroRotator,1);}
    // Glass in the floor: the reef underneath is lit.
    {
        const V O(-32,Y*142,0);{const FSkin Edge(M,ESurf::Plastic);Loop(M,O-V(62,56,4),O+V(62,56,4),16,5,3,White,White);}{const FSkin Shine(M,ESurf::Glow);RoundBox(M,O-V(60,54,6),O+V(60,54,2),14,.6,0x1f9cc4,0x4fd0e2);constexpr C Fish0[]={0xff8a5b,0xffd257,0xfff6e8,0xff8a5b};for(int I=0;I<4;++I){const V Q0=O+V(-34+I*22,(I%2?1:-1)*(12+I*5),2.6);M.Oval(Q0,V(8,4.4,.8),Fish0[I],8,3);M.Tri(Q0+V(7,0,.6),Q0+V(14,5,.6),Q0+V(14,-5,.6),Fish0[I]);}
         for(int I=0;I<5;++I){const V Q0=O+V(-48+I*24,I%2?40:-42,2.4);for(int J=0;J<3;++J)Soft(M,Q0+Rad(J*2.1+I,5),{12,3.4,1},I%2?C(0xff8fa8):C(0xc78bf0),FRotator(0,J*60+I*20,0),.4);}}const FSkin Bar0(M,ESurf::Plastic);Soft(M,O+V(0,0,3.4),{3,108,1.4},White,FRotator::ZeroRotator,.4);Soft(M,O+V(0,0,3.4),{120,3,1.4},White,FRotator::ZeroRotator,.4);S.Lamp(O+V(0,0,30),0x5fe0f0,1.4);
    }
    // The net. The biggest one has a slide in that corner instead.
    if(N<3)
    {
        const double E0=FMath::Min(Y*112,Y*228),E1=FMath::Max(Y*112,Y*228),NX0=X1+16,NX1=230;{const FSkin Frame0(M,ESurf::Wood);for(double E:{E0,E1})Rod(M,V(NX0-6,E,-5),V(NX1,E,-5),4.6,Wood0,6);for(double X:{NX0,NX1})Rod(M,V(X,E0,-5),V(X,E1,-5),4.6,Wood0,6);}
        const FSkin Rope0(M,ESurf::Cloth);auto Sag=[&](double U,double W){return -4-15*(1-FMath::Square(2*U-1))*(1-FMath::Square(2*W-1));};for(int I=1;I<10;++I){TArray<V,TInlineAllocator<8>> L0,L1;for(int J=0;J<=5;++J){const double U=I/10.,W=J/5.;L0.Add(V(FMath::Lerp(NX0,NX1,U),FMath::Lerp(E0,E1,W),Sag(U,W)));L1.Add(V(FMath::Lerp(NX0,NX1,W),FMath::Lerp(E0,E1,U),Sag(W,U)));}Pipe(M,L0,1.1,0xfff6e2,3);Pipe(M,L1,1.1,0xfff6e2,3);}
        const V Low((NX0+NX1)*.5,(E0+E1)*.5,-14);Soft(M,Low+V(22,Y*18,4),{34,24,12},Coral,FRotator(4,24,0),5);Soft(M,Low+V(-24,-Y*12,4),{30,24,11},Yellow,FRotator(-3,-14,0),5);
    }
    // Ladder, loungers, towels, a kayak on a line.
    {const V O(236,-Y*30,0);const FSkin Metal0(M,ESurf::Metal);for(double E:{-13.,13.})Pipe(M,{O+V(-16,E,0),O+V(-16,E,38),O+V(-2,E,40),O+V(4,E,20),O+V(4,E,-92)},2.6,Alu,6);for(int I=0;I<6;++I)Soft(M,O+V(4,0,-14-I*15),{9,24,3},I%2?C(White):C(Pale),FRotator::ZeroRotator,1);}
    if(N==1){for(int I=0;I<2;++I)Lounger(M,V(150,-Y*(110+I*62.),0),180,I?C(Coral):C(White));Parasol(M,V(146,-Y*140,0),66,166,S.Style==0?C(Teal):C(Coral),White);}
    else{Pool(M,V(X1+34,FMath::Min(-Y*78,-Y*214),-2),V(218,FMath::Max(-Y*78,-Y*214),18),22);for(int I=0;I<2;++I)Lounger(M,V(140,Y*(I*58.-34),0),180,I?C(Coral):C(White));Parasol(M,V(150,-Y*4,0),62,160,S.Style==0?C(Teal):C(Coral),White);S.Lamp(V(160,-Y*146,40),0x7fe6ff,.9);}
    {const FSpot Boat(M,V(-60,-Y*243+Y*2,SeaZ+2),0);const FSkin Shell(M,ESurf::Plastic);Worm(M,Curve({{V(-88,Y*18,10),.5,Yellow},{V(-52,Y*18,2),12,Yellow},{V(0,Y*18,0),16,Yellow},{V(52,Y*18,2),12,Yellow},{V(88,Y*18,10),.5,Yellow}},2),8,V(1,1,.7));Soft(M,V(6,Y*18,10),{40,15,7},Ink,FRotator::ZeroRotator,3);Rod(M,V(-30,Y*10,14),V(44,Y*26,14),1.4,White,4);}
    if(N<3)SolarPanel(M,V(X1-24,Mid,H+30),70,54,0,18);
    else
    {
        // Roof deck next to the upper room, and the quick way down.
        const double D0=FMath::Min(-Y*30,Y*64),D1=FMath::Max(-Y*30,Y*64);Terrace(S,V(X0-16,D0,H+8),V(X1+20,D1,H+8),1|2,Rail,1,Teal,White);StringLights(S,V(X0-10,-Y*30,H+90),V(X0-10,Y*62,H+76),8,8);Rod(M,V(X0-10,Y*62,H+10),V(X0-10,Y*62,H+78),2.4,White,5);
        const auto Path=Curve({{V(-20,Y*66,H+18),18,Coral},{V(8,Y*118,H-14),18,Coral},{V(64,Y*160,H-66),18,Coral},{V(118,Y*190,34),18,Coral},{V(176,Y*216,-22),18,Coral},{V(214,Y*228,SeaZ+18),18,Coral}},3);const FSkin Shell(M,ESurf::Plastic);
        for(int I=0;I+1<Path.Num();++I){const V D=(Path[I+1].At-Path[I].At).GetSafeNormal(),Over=V::CrossProduct(V::UpVector,D).GetSafeNormal();const V D2=(Path[FMath::Min(I+2,Path.Num()-1)].At-Path[I+1].At).GetSafeNormal(),Over2=I+2<Path.Num()?V::CrossProduct(V::UpVector,D2).GetSafeNormal():Over;constexpr double Px[]={-17,-13,0,13,17},Pz[]={12,1,-4,1,12};for(int J=0;J<4;++J){const V A0=Path[I].At+Over*Px[J]+V(0,0,Pz[J]),A1=Path[I].At+Over*Px[J+1]+V(0,0,Pz[J+1]),B0=Path[I+1].At+Over2*Px[J]+V(0,0,Pz[J]),B1=Path[I+1].At+Over2*Px[J+1]+V(0,0,Pz[J+1]);const C K=I%4<2?C(Coral):C(0xff8f82);Face(M,A0,B0,B1,A1,K);Face(M,A1-V(0,0,2),B1-V(0,0,2),B0-V(0,0,2),A0-V(0,0,2),Shade(K,.8));}}
        for(const V& Q0:{V(64,Y*160,H-72),V(118,Y*190,28)})Rod(M,V(Q0.X,Q0.Y,SeaZ-60),Q0,4,White,6);
    }
    DoorLamp(S,SideOf(V(X0,A,0),V(X1,B,H),Front),Y>0?60.:B-A-60,124);S.Lamp(V(X0-50,Y*4,100),LampWarm,1.1);S.Lamp(V(X1+50,Mid,90),LampWarm,1);
}

static void GiantMask(Batch& M,V At,double Size,double Yaw,C K)
{
    // Diving mask with a snorkel, a fish behind the glass.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);RoundBox(M,V(-20,-84,18),V(22,84,120),20,8,Ink,Ink,4);{const V Lo(-26,-84,14),Hi(-18,84,124);const FFace F=SideOf(Lo,Hi,Front);Pillow(M,F,0,168,0,110,0,6,14,K,.3);Pillow(M,F,12,156,12,98,6,9,10,0x3fb6dc,.1);Pillow(M,F,20,148,56,92,9,10,8,0x8fe3f2,.05);for(int I=0;I<2;++I)M.Quad(F.At(34+I*30,20,10.4),F.At(44+I*30,20,10.4),F.At(66+I*30,90,10.4),F.At(56+I*30,90,10.4),0xd9f7fb);SignIcon(M,F,104,44,11.4,56,3,0xff9a35);Pillow(M,F,72,96,-10,22,2,12,8,K,.4);}
    Pipe(M,{V(-14,92,30),V(-14,104,20),V(-14,116,34),V(-10,117,150),V(-6,114,176)},10,Yellow,8);Rod(M,V(-7,115,160),V(-6,114,184),11,Coral,8);for(double E:{-1.,1.})Soft(M,V(6,E*90,70),{30,16,26},K,FRotator::ZeroRotator,5);
}
static void WetSuit(Batch& M,V Top,C K,double Yaw)
{
    const FSpot Spot(M,Top,Yaw);const FSkin Cloth0(M,ESurf::Cloth,.12);Soft(M,V(0,0,-26),{9,30,48},Ink,FRotator::ZeroRotator,4);Soft(M,V(-1,0,-20),{10,12,30},K,FRotator::ZeroRotator,3);for(double E:{-1.,1.}){Soft(M,V(0,E*19,-22),{8,9,40},K,FRotator(0,0,E*-10),3);Soft(M,V(0,E*8,-68),{9,11,44},Ink,FRotator::ZeroRotator,3);Soft(M,V(-1,E*8,-56),{9.6,5,30},K,FRotator::ZeroRotator,1.6);}Pipe(M,{V(0,-9,0),V(0,0,7),V(0,9,0)},1.2,Steel,4);
}
static void RibBoat(Batch& M,V At,double Yaw,double Size,C K)
{
    // Inflatable with a console, benches and an outboard. Bow towards -X.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shell(M,ESurf::Plastic);TArray<FKnot> Tube=Curve({{V(104,-44,34),14,K},{V(20,-46,34),15,K},{V(-60,-38,38),15,K},{V(-108,-14,46),14,K},{V(-108,14,46),14,K},{V(-60,38,38),15,K},{V(20,46,34),15,K},{V(104,44,34),14,K}},2);Worm(M,Tube,9);for(double E:{-1.,1.}){Ball(M,V(108,E*44,34),V(12,13,13),Shade(K,.85),8,5);for(double X:{-36.,24.,76.})Rod(M,V(X-3,E*45,34),V(X+3,E*46,34),15.8,White,10);}
    Worm(M,Curve({{V(100,0,14),26,White},{V(0,0,10),30,White},{V(-70,0,18),20,White},{V(-112,0,36),2,White}},2),8,V(1,1.25,.6));Soft(M,V(6,0,30),{180,62,6},0xc9d3d8,FRotator::ZeroRotator,2);RoundBox(M,V(-14,-18,30),V(12,18,74),6,4,White,White);{const FSkin Clear(M,ESurf::Glass);Soft(M,V(-12,0,84),{3,34,22},Pane,FRotator(22,0,0),1);}for(int I=0;I<2;++I)Soft(M,V(36+I*36,0,42),{22,50,16},Ink,FRotator::ZeroRotator,4);Soft(M,V(118,0,48),{24,22,36},Ink,FRotator::ZeroRotator,6);Soft(M,V(120,0,12),{9,8,36},Steel);
}
void DiveCentre(FSite& S)
{
    // Tanks in a rack, suits on a line, a boat on its trailer and a red flag with a white stripe.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,H=184;const double X0=6,X1=212,W=N==1?168:194,Up=N>1?126:0;S.Reach(H+Up);constexpr C Reef=0x1f9fc4;
    Pavement(S,-243,243,-243,243,0xe9e2d0,0xbfe3ec,1,50);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Band=L.Skin==EWall::Render?28:0;Q.BandPaint=Reef;Q.Holes[Front].Add({-Y*(W-132),0,216,136,EHole::Store,0,-Y*(W-190)});Q.Holes[Front].Add({Y*(W-62),30,92,96,EHole::Open});for(int D:{Left,Right})for(double X:{X0+62,X1-58})Q.Holes[D].Add({X,54,70,60});Q.Holes[Back].Add({0,0,96,130,EHole::Shutter,Reef});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:12,L.Wall,Reef,0xcfd6d8);
    if(N>1){const V T0(N>2?52:86,FMath::Min(-Y*(W-6),Y*(N>2?W-6:40)),H),T1(X1,FMath::Max(-Y*(W-6),Y*(N>2?W-6:40)),H+Up);Storey(S,T0,T1,L.Skin2,L.Wall2,EHole::Slide,N>2?4:2,8,98);Parapet(S,V(T0.X,T0.Y,0),T1,12,L.Wall2,L.Rim,0xcfd6d8);}
    if(!S.Done())return;
    Room(S,V(X0+12,FMath::Min(-Y*(W-28),-Y*(W-236)),F+1),V(X0+136,FMath::Max(-Y*(W-28),-Y*(W-236)),F+138),0xeaf7fa,0xd9c6a2,[&]
    {
        const double C0=-Y*(W-132);const FFace B0=InnerWall(V(X0+12,C0-104,F+1),V(X0+136,C0+104,F+138),Back);{constexpr C Dyes[]={Coral,Yellow,Teal,Azure};for(int I=0;I<6;++I){const FSpot Fin(M,B0.At(24+I*32,40,8),FRotator(0,0,0));Soft(M,V(-2,0,22),{5,16,44},Dyes[I%4],FRotator::ZeroRotator,3);Soft(M,V(-3,0,48),{8,12,14},Ink,FRotator::ZeroRotator,3);}WallShelf(M,B0,14,194,102,1,30,S.Seed,1.5);}
        Counter(M,V(X0+72,C0+Y*20-40,F+1),V(X0+98,C0+Y*20+40,F+56),Reef,White);Register(M,V(X0+84,C0+Y*20,F+56),0);for(int I=0;I<3;++I)Mannequin(M,V(X0+38,C0-Y*(86-I*40.),F+1),I*8,I==1?C(Coral):C(0x2f4a63),Ink);
    });
    // The reef window.
    {
        const double C0=Y*(W-62);Room(S,V(X0+4,C0-46,F+30),V(X0+54,C0+46,F+126),0x1c86b4,0xe7cf9c,[&]{const FSkin Shell(M,ESurf::Plastic);constexpr C Branch[]={0xff7f92,0xff9a3d,0xa98be6,0xffd257};for(int I=0;I<5;++I){const V O(X0+30+I%2*10,C0-34+I*17,F+30);const C K=Branch[(I+S.Seed)%4];if(I%3==2){Ball(M,O+V(0,0,8),V(11,12,11),K,9,6);continue;}for(int J=0;J<4;++J){const double A=(J-1.5)*.42;Worm(M,{{O,4.6,K},{O+V(J%2*4,FMath::Sin(A)*15,22),4,K},{O+V(J%2*6,FMath::Sin(A)*(24),38+J%2*10),2.4,Shade(K,1.1)}},6);}}
            for(int I=0;I<5;++I){const V Q0(X0+18,C0-30+I*15,F+76+I%2*20);const C K=I%2?C(0xffc53d):C(0xff8a5b);M.Oval(Q0,V(3,8,5.4),K,8,5);M.Tri(Q0+V(-1,7,0),Q0+V(-1,14,6),Q0+V(-1,14,-6),K);}for(int I=0;I<8;++I)Spark(M,V(X0+16,C0-40+I*11,F+50+Noise(I,3,S.Seed)*70),1.8,0xd8f7ff);});
        const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);const double Mid=Fr.Map(C0);const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.}){Pillow(M,Fr,Mid+E*50-5,Mid+E*50+5,24,132,-2,6,2,Yellow);}Pillow(M,Fr,Mid-55,Mid+55,20,30,-2,8,2,Yellow);Pillow(M,Fr,Mid-55,Mid+55,126,136,-2,6,2,Yellow);S.Lamp(V(X0-50,C0,90),0x6fd8f5,1.1);
    }
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);Canopy(S,V(X0-48,FMath::Min(-Y*(W-14),-Y*(W-250)),F+143),V(X0+6,FMath::Max(-Y*(W-14),-Y*(W-250)),F+151),Reef,White,7,LampWarm);(void)Fr;
    {const double Size=N==1?.98:N==2?1.1:1.24;const V Seat(X0+(N==1?66:N==2?34:104),N==2?-Y*70:N==1?-Y*18:0,(N>2?H+Up:H)-8);Plinth(S,Seat,72*Size,196*Size,White);GiantMask(M,Seat+V(4,0,2),Size,0,Yellow);S.Lamp(Seat+V(-90,0,70),0x9fe6ff,1);}
    if(N==2)Terrace(S,V(X0+8,FMath::Min(Y*10,Y*(W-8)),H-5),V(X1-8,FMath::Max(Y*10,Y*(W-8)),H-5),15,L.Frame,2,Reef,White);if(N>2)Terrace(S,V(X0+8,-W+10,H-5),V(48,W-10,H-5),1|4|8,L.Frame,0,Reef,White);RoofGear(S,V(N>1?120:120,-W+22,(N>1?H+Up:H)-11),V(X1-12,W-22,(N>1?H+Up:H)-11),4,2);
    // Rack of tanks.
    {
        const V O=S.Floor(-40,-Y*(W+16),5);const int Count=N==1?5:7;{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,O+V(E*(Count*11.+4),0,34),{5,30,68},Reef,FRotator::ZeroRotator,1.4);for(double Z:{24.,56.})Soft(M,O+V(0,-10*Y*-1,Z),{Count*22.+8,4,5},Reef,FRotator::ZeroRotator,1.2);}
        const FSkin Shell(M,ESurf::Metal);for(int I=0;I<Count;++I){const V Q0=O+V((I-(Count-1)*.5)*22,-Y*4,0);const C K=I%3==1?C(White):C(Yellow);Lathe(M,Q0,{{8.6,0,Ink},{9.4,3,Ink},{9.4,9,K},{9.4,56,K},{7,63,K},{3,66,K},{3,70,Alu},{4.6,71,Alu},{4.6,75,Ink},{0,76,Ink}},9);}
    }
    // Suits, boat on its trailer, rinse tub, flag.
    {const V A0=S.Floor(-120,Y*(W+22),5),B0=S.Floor(10,Y*(W+22),5);const FSkin Metal0(M,ESurf::Metal);for(const V& Q0:{A0,B0})Rod(M,Q0,Q0+V(0,0,128),3,White,6);Rod(M,A0+V(0,0,126),B0+V(0,0,126),2.6,White,5);constexpr C Trim0[]={Coral,Teal,Yellow,Azure};for(int I=0;I<4;++I)WetSuit(M,FMath::Lerp(A0,B0,(I+.5)/4)+V(0,0,118),Trim0[I],90);}
    {const V O=S.Floor(-140,-Y*60,5);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){Wheel(M,O+V(34,E*40,17),17,9);Rod(M,O+V(-40,E*30,20),O+V(90,E*30,20),3,Steel,5);}Rod(M,O+V(-92,0,18),O+V(-34,0,20),3.6,Steel,6);Rod(M,O+V(-34,-30,20),O+V(-34,30,20),3,Steel,5);}RibBoat(M,O+V(0,0,20),0,N==1?.82:.9,Coral);}
    {const V O=S.Floor(-150,Y*70,5);const FSkin Shell(M,ESurf::Plastic);Loop(M,O-V(26,42,0),O+V(26,42,34),12,1,5,Azure,Azure);const FSkin Wet(M,ESurf::Glow);RoundBox(M,O-V(22,38,-2),O+V(22,38,27),9,1,0x4fc6e0,0x7fdcee);for(int I=0;I<3;++I)Soft(M,O+V(-6+I*7,-20+I*20,30),{16,10,6},I%2?C(Coral):C(Ink),FRotator(0,I*30,0),2.4);}
    {const V Q0=S.Floor(-222,-Y*190,4);const double Tall=N==1?250:290;{const FSkin Metal0(M,ESurf::Plastic);Lathe(M,Q0,{{14,0,White},{13,6,White},{3.4,8,White},{2.6,Tall,White},{0,Tall+1,White}},8);Ball(M,Q0+V(0,0,Tall+4),V(5),Yellow,8,5);}const FSkin Cloth0(M,ESurf::Cloth);const V T0=Q0+V(0,Y*3,Tall-4);auto Up0=[&](double U,double T){return T0+V(0,Y*86*U,-58*T-3*U);};Flap(M,Up0(0,0),Up0(1,0),Up0(1,1),Up0(0,1),0xe8323f,.12,.42);for(double X:{-1.2,1.2})Flap(M,Up0(0,0)+V(X,0,0),Up0(.26,0)+V(X,0,0),Up0(1,1)+V(X,0,0),Up0(.74,1)+V(X,0,0),White,.12,.42);}
    if(N>2){Pool(M,V(-224,FMath::Min(Y*100,Y*226),0),V(-140,FMath::Max(Y*100,Y*226),30),14);S.Lamp(V(-180,Y*160,60),0x7fe6ff,1);}else BenchSeat(M,S.Floor(-200,Y*170,5),0,White,Reef);ABoard(M,S.Floor(-224,Y*30,5),0,Reef,3);PotPlant(M,V(X0-24,Y*4,6),1.4,White,Palm,S.Seed);
    S.Lamp(V(X0-60,-Y*(W-132),130),0xeafaff,1.2);if(N>1)StringLights(S,V(X0-40,-Y*W,F+138),V(-222,-Y*190,200),20,10);
}

void CityMoving(FSite& S,double Time)
{
    Batch& M=S.M;const bool Live=Time>0;
    if(S.Kind==Casino)
    {
        const V O=CasinoJet(S)+V(0,0,46);const FSkin Water(M,ESurf::Glow);if(Live)for(int I=0;I<8;++I){const double A=I*PI/4+Time*.3,High=30+16*FMath::Sin(Time*1.7+I%2*PI);Worm(M,{{O+Rad(A,6,0),2.6,0xfff2c8},{O+Rad(A,17,High*.8),3,0xeafaff},{O+Rad(A,30,High*.55),3,0xeafaff},{O+Rad(A,44,-24),.5,0xd6f4fb}},5);}if(Live)Worm(M,{{O,4,0xfff2c8},{O+V(0,0,44+10*FMath::Sin(Time*2.1)),5,0xeafaff},{O+V(0,0,62+12*FMath::Sin(Time*2.1)),.4,White}},6);
        return;
    }
}
}
