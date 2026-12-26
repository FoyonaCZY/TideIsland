#include "IslandBuildState.h"

// Public buildings and offices on one lot each: police, fire brigade, post, television, museum, meeting hall, banks, embassy, offices.
namespace Tide::Clay::Kit
{
using Flora::ESpecies;
static V LoY(double X,double A,double B,double Z){return V(X,FMath::Min(A,B),Z);}
static V HiY(double X,double A,double B,double Z){return V(X,FMath::Max(A,B),Z);}

// ---------------------------------------------------------------- police
static V SirenAt(const FSite& S){const int N=S.Level;return V(64,S.Side*98,N==1?168:N==2?282:396);}
void PoliceStation(FSite& S)
{
    // White over navy. Office with a watch desk, garage with the car on its way out, a big blue lamp for the whole street.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,X0=16,X1=212,First=142,High=114;S.Reach(F+First+(N-1)*High);S.Trace=0x9fd0ff;
    Pavement(S,-243,243,-243,243,0xdfe4e8,0xb9cbe0,1,54);const V A=LoY(X0,-Y*22,Y*226,F),B=HiY(X1,-Y*22,Y*226,0),GA=LoY(X0-14,-Y*226,-Y*28,F),GB=HiY(X1,-Y*226,-Y*28,F+(N>2?150.:138.));Footing(S,V(X0,-226,F),V(X1,226,F),7,0xe9edee);
    FBlock Q;Q.Lo=A;Q.Hi=B;Q.Floors=N;Q.First=First;Q.High=High;Q.Skin=S.Style==0?EWall::Render:L.Skin;Q.Skin2=S.Style==0?EWall::Render:L.Skin2;Q.Wall=S.Style==0?C(White):L.Wall;Q.Wall2=S.Style==0||L.Wall2==Teal?C(White):L.Wall2;Q.Frame=Navy;Q.Across=3;Q.Deep=2;Q.Rear=2;Q.Sill=32;Q.Tall=62;Q.Belt=Navy;Q.Band=30;Q.BandPaint=Navy;Q.Round=14;
    Q.Own=true;Q.Ground={{Y*66,0,120,118,EHole::Store,0,Y*66},{Y*176,40,58,58}};const double Top=Rise(S,Q);
    {FMass G(GA,GB,EWall::Render,Navy,White);G.Round=12;G.Holes[Front].Add({-Y*127,0,146,114,EHole::Shutter,White});G.Holes[Y>0?Left:Right].Add({X1-70,60,80,40});G.Holes[Back].Add({-Y*127,56,90,44});Raise(S,G);Parapet(S,V(GA.X,GA.Y,0),V(GB.X,GB.Y,GB.Z+(N>1?4:9)),N>1?4:9,Navy,White,0xccd3d4,12);}
    if(!S.Done())return;
    Room(S,V(X0+12,FMath::Min(Y*4,Y*128),F+1),V(X0+124,FMath::Max(Y*4,Y*128),F+122),0xf1f6fb,0xc9d3da,[&]{Counter(M,V(X0+74,FMath::Min(Y*20,Y*112),F+1),V(X0+98,FMath::Max(Y*20,Y*112),F+56),Navy,White);const FFace W0=InnerWall(V(X0+12,FMath::Min(Y*4,Y*128),F+1),V(X0+124,FMath::Max(Y*4,Y*128),F+122),Back);PlateOn(M,W0,20,104,58,108,1,0x8fd0e8);for(int I=0;I<4;++I)PlateOn(M,W0,30+I*17,40+I*17+I%2*6,68+I%2*8,82+I%3*7,1.6,0x8cc152);SignIcon(M,W0,82,96,2.4,12,20,Coral);Soft(M,V(X0+40,Y*66,F+16),{26,90,8},Azure,FRotator::ZeroRotator,3);});
    Canopy(S,V(X0-58,FMath::Min(Y*2,Y*130),F+124),V(X0+3,FMath::Max(Y*2,Y*130),F+135),Navy,White,12,0xd9ecff);Steps(S,SideOf(A,V(B.X,B.Y,F+1),Front),SideOf(A,B,Front).Map(Y*66),120,1,F-1,28,0xe9edee);
    // Shield with a star on the front, siren on the roof.
    {const FFace Fr=SideOf(V(X0-4,-226,0),V(X1,226,Top),Front);const double Am=Fr.Map(Y*176),Z=F+First-26;(void)Z;const FFace Gr=SideOf(V(GA.X,GA.Y,0),GB,Front);LightBox(S,Gr,Gr.Map(-Y*127),GB.Z-13,120,20,0x3d8bff,White);LightBox(S,Fr,Am,F+First-24,44,44,0x3d8bff,White,20);}
    {const V Q0=SirenAt(S);const double Size=N==1?.62:N==2?.72:.82;Plinth(S,Q0-V(0,0,14),104*Size/.62*.9,150*Size/.62*.8,White);GiantSiren(M,Q0,Size,0x2f7dff);S.Lamp(Q0+V(-70,0,60),0x6fb0ff,1.5);S.Blink(Q0+V(-34*Size,-38*Size,80*Size),4,0xbfe0ff,0);S.Blink(Q0+V(-34*Size,38*Size,80*Size),4,0xbfe0ff,.5);}
    // Mast with aerials, deck over the garage, gear.
    {const V O(X1-34,Y*192,Top-4);const FSkin Metal0(M,ESurf::Plastic);Rod(M,O,O+V(0,0,N==1?120:170),3.4,White,6);for(int I=0;I<3;++I)Rod(M,O+V(0,-22+I*4,70+I*26),O+V(0,22-I*4,70+I*26),1.8,Alu,4);}Dish(M,V(X1-40,Y*30,Top-4),20,1);RoofGear(S,V(122,FMath::Min(Y*0,Y*170),Top-4),V(X1-54,FMath::Max(Y*0,Y*170),Top-4),3,2);
    const FCoarse Far0(M);if(N>1)Terrace(S,V(GA.X+8,GA.Y+8,GB.Z-3),V(GB.X-8,GB.Y-6,GB.Z-3),1|2|(Y>0?4:8),White,2,Azure,White);else SolarPanel(M,V(110,-Y*127,GB.Z),150,110,0);
    PoliceCar(M,V(-96,-Y*127,5),0);Bay(S,-Y*127,170,-238,-6);if(N>2){PoliceCar(M,S.Floor(-150,Y*170,5),20*Y);}else{Scooter(M,S.Floor(-150,Y*176,5),30*Y,White,Azure);}
    Fly(S,S.Floor(-212,Y*20,5),236,62,Flying());BenchSeat(M,S.Floor(-46,Y*190,5),0,White,Navy);Planter(M,S.Floor(-218,Y*110,5),{100,30,28},90,White,Shrub,S.Seed);Kiosk(M,S.Floor(-60,-Y*16,5),0,Navy,20);LitterBin(M,S.Floor(-26,-Y*8,5),0,Azure);for(int I=0;I<2;++I)Bollard(M,S.Floor(-232,-Y*(40+I*176.),5),Yellow);
    S.Lamp(V(X0-50,Y*66,110),0xeaf4ff,1.3);S.Lamp(V(-60,-Y*127,100),0xdcebff,.9);
}

// ---------------------------------------------------------------- fire brigade
void FireStation(FSite& S)
{
    // Red doors with the engine half out, a slim tower where the hoses dry.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8,X0=24,X1=214,Hall0=164;constexpr C Red=0xe0402f;const double Up=N==1?0:112,Tw=N==1?308:N==2?392:470;S.Reach(FMath::Max(F+Hall0+Up*(N-1),Tw));
    Pavement(S,-243,243,-243,243,0xdadfe0,0xc9d0d2,2,54);const EWall Skin=S.Style==0?EWall::Render:L.Skin;const C Wall=S.Style==0?C(White):S.Style==1?Mix(L.Wall,White,.35):L.Wall,Trim0=S.Style==2||S.Style==4?C(Ink):C(Red);
    // Engine hall. One bay at first, two later.
    const int Bays=N==1?1:2;const double HB=N==1?Y*60:Y*140;const V A=LoY(X0,-Y*226,HB,F),B=HiY(X1,-Y*226,HB,F+Hall0);Footing(S,V(X0,-226,F),V(X1,226,F),7);
    {FMass Q(A,B,Skin,Wall,Trim0);Q.Round=10;for(int I=0;I<Bays;++I)Q.Holes[Front].Add({N==1?-Y*88.:-Y*(136-I*178.),0,N==1?164.:154.,132,EHole::Shutter,Red});for(int I=0;I<2;++I)Q.Holes[Y>0?Left:Right].Add({X0+50+I*88.,70,60,54});Q.Holes[Back].Add({-Y*90,60,150,50,EHole::Slide});Raise(S,Q);Parapet(S,V(A.X,A.Y,0),V(B.X,B.Y,B.Z+(N>1?5:10)),N>1?5:10,Wall,Red,0xccd3d4,10);}
    if(N==1){FMass Q(LoY(X0+20,Y*56,Y*156,F),HiY(X1,Y*56,Y*156,F+124),Skin,Wall,Trim0);Q.Holes[Front].Add({Y*106,0,66,108,EHole::GlassDoor});Q.Holes[Back].Add({Y*106,50,60,50});Raise(S,Q);Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,Q.Hi.Z+9),9,Wall,Red,0xccd3d4);}
    else
    {
        // The watch lives upstairs.
        FBlock Q;Q.Lo=LoY(N==2?84:60,-Y*226,HB,F+Hall0);Q.Hi=HiY(X1,-Y*226,HB,0);Q.Floors=N-1;Q.First=Q.High=Up;Q.Skin=Q.Skin2=S.Style==0?EWall::Render:L.Skin2;Q.Wall=Q.Wall2=S.Style==0||L.Wall2==Teal?C(0xf4d9d2):L.Wall2;Q.Frame=S.Style==2||S.Style==4?C(White):C(Ink);Q.Across=4;Q.Deep=1;Q.Rear=3;Q.Sill=26;Q.Tall=62;Q.Kind=EHole::Slide;Q.Belt=Red;Q.Rim=Red;Rise(S,Q);
        FMass E(LoY(X0+6,Y*134,Y*226,F),HiY(X1-60,Y*134,Y*226,F+126),Skin,Wall,Trim0);E.Holes[Front].Add({Y*180,0,60,108,EHole::GlassDoor});Raise(S,E);Parapet(S,V(E.Lo.X,E.Lo.Y,0),V(E.Hi.X,E.Hi.Y,E.Hi.Z+8),8,Wall,Red,0xccd3d4);
    }
    // The tower: slats at the top, a bell under its roof.
    const double Ty=Y*190,Tx=N==1?170:180;{FMass Q(V(Tx-36,Ty-36,F),V(Tx+36,Ty+36,Tw-64),EWall::Render,Red,White);Q.Round=8;for(int I=0;I<(N==1?2:3);++I)Q.Holes[Front].Add({Ty,N==1?118.+I*62:140.+I*70,24,40});Raise(S,Q);}
    if(S.Stage>=2){const FSkin Shell(M,S.Done()?ESurf::Plastic:ESurf::Metal);for(double E:{-1.,1.})for(double T:{-1.,1.})Rod(M,V(Tx+E*30,Ty+T*30,Tw-66),V(Tx+E*30,Ty+T*30,Tw),4.4,White,6);RoundBox(M,V(Tx-36,Ty-36,Tw-66),V(Tx+36,Ty+36,Tw-60),6,2,White,0xdfe5e7);RoundBox(M,V(Tx-46,Ty-46,Tw),V(Tx+46,Ty+46,Tw+11),10,3,White,Red);}
    if(!S.Done())return;
    {const FSkin Metal0(M,ESurf::Metal);Lathe(M,V(Tx,Ty,Tw-44),{{24,0,Gold},{22,4,Gold},{16,16,Gold},{13,30,Gold},{5,37,Gold},{4,44,Steel}},14);Ball(M,V(Tx,Ty,Tw-46),V(6),Shade(Gold,.8),8,5);}S.Blink(V(Tx,Ty,Tw+20),6,0xff5b4a,0);{const FSkin Shine(M,ESurf::Glow);Lathe(M,V(Tx,Ty,Tw+11),{{8,0,Coral},{8,8,Coral},{0,13,0xffa9a0}},10);}S.Lamp(V(Tx-60,Ty,Tw-30),0xffd9b0,.8);
    // Hoses hang from the tower.
    {const FSkin Cloth0(M,ESurf::Cloth);for(int I=0;I<3;++I){const double E=Ty-18+I*18;Flap(M,V(Tx-40,E-5,Tw-62),V(Tx-40,E+5,Tw-62),V(Tx-41,E+5,Tw-(N==1?170:210)-I*14),V(Tx-41,E-5,Tw-(N==1?170:210)-I*14),I%2?C(0xf4ead6):C(0xffd65a),.05,.5);}}
    const double Roof0=F+Hall0+Up*(N-1);{const double Size=N==1?.95:N==2?1.05:1.2;const V Seat(N==1?96:N==2?140:126,N==1?-Y*88.:-Y*60.,Roof0+2);Plinth(S,Seat,150*Size,150*Size,White);GiantHelmet(M,Seat+V(0,0,12),Size,0,Red,Gold);S.Lamp(Seat+V(-110,0,60),0xffb9a0,1.1);}
    if(N>1)RoofGear(S,V(N==2?100:80,FMath::Min(-Y*216,-Y*132),Roof0+2),V(X1-14,FMath::Max(-Y*216,-Y*132),Roof0+2),4,2);
    for(int I=0;I<Bays;++I){const double E=N==1?-Y*88:-Y*(136-I*178);Bay(S,E,150,-238,X0-10);const FFace Fr=SideOf(V(A.X,A.Y,F),B,Front);LightBox(S,Fr,Fr.Map(E),147,60,20,Red,White);DoorLamp(S,Fr,Fr.Map(E)-(N==1?96:92),128,Ink);}
    FireEngine(M,V(-92,N==1?-Y*88.:-Y*136.,5),0);if(N>2)FireEngine(M,V(-60,Y*42,5),0,14);else if(N>1){const FSpot Kit0(M,V(-70,Y*42,5));for(int I=0;I<3;++I)Lathe(M,V(I*36-20,0,0),{{13,0,Coral},{13,3,Coral},{8,4,Coral},{5,20,White},{3,32,Coral},{0,33,Coral}},10);}
    // Hydrant, rolled hoses, boots in a row, a bench for waiting.
    {const V Q0=S.Floor(-206,Y*196,5);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q0,{{17,0,Red},{17,6,Red},{12,8,Red},{12,40,Red},{16,42,Red},{16,48,Red},{12,56,Red},{5,62,Red},{5,67,Gold},{0,68,Gold}},12);for(double E:{-1.,1.})Rod(M,Q0+V(0,0,32),Q0+V(0,E*21,32),7,Gold,9);Rod(M,Q0+V(0,0,32),Q0+V(-19,0,32),8,Gold,9);}
    for(int I=0;I<3;++I){const V Q0=S.Floor(-20,Y*(N==1?96:176)+Y*I*0.,5);const FSpot Coil(M,V(Q0.X-I*30-8,Y*222,24),FRotator(90,0,0));if(I<2)Lathe(M,V(0,0,-5),{{8,0,0xf4ead6},{20,0,0xf4ead6},{21,5,0xf4ead6},{20,10,0xf4ead6},{8,10,0xf4ead6}},16);}
    for(int I=0;I<3;++I){const FSkin Shell(M,ESurf::Plastic);for(double E:{-6.,6.}){const V Q0=S.Floor(-24-I*28,Y*(N==1?160:236)-Y*20,5)+V(0,E,0);Soft(M,Q0+V(-4,0,4),{20,9,8},Ink,FRotator::ZeroRotator,2.4);Soft(M,Q0+V(2,0,15),{10,9,22},Ink,FRotator::ZeroRotator,2);Soft(M,Q0+V(2,0,26),{11,10,4},Yellow,FRotator::ZeroRotator,1);}}
    BenchSeat(M,S.Floor(-120,Y*(N==1?120:206),5),0,Red,Ink);Fly(S,S.Floor(-222,Y*(N==1?60:134),5),232,62,Flying());PotPlant(M,S.Floor(-60,Y*(N==1?180:150),5),1.3,White,Shrub,S.Seed);
    S.Lamp(V(X0-60,-Y*88,110),0xffe9d2,1.4);S.Lamp(V(X0-50,Y*(N==1?106:180),100),LampWarm,.8);
}

// ---------------------------------------------------------------- post
void StampOffice(FSite& S)
{
    // Green front, parcels behind the glass, a stamp with the flag as tall as the house.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr C Post0=0x2f9e5b;constexpr double F=8,X0=-8,X1=206,W=192,H=178;const double Up=(N-1)*118.;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,0xe2e5e0,0xc3e2cf,1,54);Footing(S,V(X0,-W,F),V(X1,W,F),7);
    {FMass Q(V(X0,-W,F),V(X1,W,H),S.Style==0?EWall::Render:L.Skin,S.Style==0?C(White):L.Wall,S.Style==1||S.Style==3?C(White):C(0x1f5a3c));Q.Holes[Front].Add({-Y*34,0,240,134,EHole::Store,0,Y*36});Q.Holes[Front].Add({Y*146,52,52,60});for(int D:{Left,Right}){Q.Holes[D].Add({X0+66,30,96,96,EHole::Slide});Q.Holes[D].Add({X1-48,62,56,56});}Q.Holes[Back].Add({-Y*60,0,90,124,EHole::Shutter,Post0});Q.Holes[Back].Add({Y*90,62,80,52});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:14,S.Style==0?C(White):L.Wall,Post0,0xccd3d4);}
    const double Back0=N==2?70:46;if(N>1){for(int I=1;I<N;++I){Storey(S,V(Back0+(I-1)*30,-W,H+(I-1)*118.),V(X1,W,H+I*118.),S.Style==0?EWall::Render:L.Skin2,S.Style==0||L.Wall2==Teal?C(0xd9efe0):L.Wall2,EHole::Slide,4,26,70);}Parapet(S,V(Back0+(N-2)*30,-W,0),V(X1,W,H+Up+8),8,S.Style==0||L.Wall2==Teal?C(0xd9efe0):L.Wall2,Post0,0xccd3d4);}
    if(!S.Done())return;
    const V In(X0+12,-Y*34-114,F+1),Out(X0+142,-Y*34+114,150);Room(S,In,Out,0xf2faf4,0xd9d3c4,[&]
    {
        const FFace B=InnerWall(In,Out,Back);for(int R=0;R<4;++R){Pillow(M,B,10,150,24+R*28,27+R*28,0,22,1,White,.05);for(int I=0;I<5;++I)if(Noise(I,R,S.Seed)>.16){const double A=22+I*27;const FSpot Box0(M,B.At(A,27+R*28,11));Carton(M,V::ZeroVector,{18,22-Noise(I,R,2)*6,14+Noise(I,R,4)*10},0,Vary(I%4==1?0xf4ead6:0xcf9f66,I,R,S.Seed));}}
        for(int R=0;R<4;++R)for(int I=0;I<4;++I)Pillow(M,B,164+I*15,177+I*15,30+R*22,50+R*22,0,2,1,(R+I)%3?C(Post0):C(0x43b873),.05);
        Counter(M,V(X0+72,-Y*34-92,F+1),V(X0+98,-Y*34+30,F+58),Post0,White);Register(M,V(X0+84,-Y*34,F+58),0);Carton(M,V(X0+84,-Y*34-50,F+58),{24,30,20},8);
    });
    Fascia(S,V(X0,-W,H-34),V(X1,W,H-10),12,{Post0,0xeaf6ee},9);const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);Awning(S,Fr.At(Fr.Map(-Y*34)-124,136,2),Fr.At(Fr.Map(-Y*34)+124,136,2),46,18,Post0,White,11);
    {const double Size=N==1?.96:N==2?1.1:1.28;const V Seat(N==1?44:N==2?112:116,0,H+Up+(N==1?-10:2));Plinth(S,Seat,46,190*Size,Post0);GiantStamp(M,Seat+V(0,0,12),Size,0,0xfbfaf4,Flying());S.Lamp(Seat+V(-90,0,70),0xf4fff4,1.1);}
    RoofGear(S,V(N==1?100:140,-W+14,H+Up+(N==1?-13:1)),V(X1-12,W-14,H+Up+(N==1?-13:1)),3,N==1?3:2);if(N>1){const FCoarse Far0(M);Terrace(S,V(X0+8,-W+8,H-5),V(Back0-4,W-8,H-5),1|4|8,White,N>2?2:3,Post0,White);}
    // Letter boxes, parcels, a round on wheels.
    for(int I=0;I<2;++I){const V Q0=S.Floor(-66,Y*(128+I*46),5);const FSkin Shell(M,ESurf::Plastic);const C K=I?C(Azure):C(Post0);Lathe(M,Q0,{{16,0,Ink},{16,6,Ink},{17,8,K},{17,72,K},{20,74,K},{20,80,K},{14,90,K},{0,94,K}},14);Soft(M,Q0+V(-17,0,62),{4,20,4},Ink,FRotator::ZeroRotator,1);Soft(M,Q0+V(-17,0,42),{2,16,14},White,FRotator::ZeroRotator,1);}
    Scooter(M,S.Floor(-190,Y*150,5),40*Y,Post0,Post0);if(N>1)Van(M,S.Floor(-134,-Y*190,5),0,Post0,White,8);else for(int I=0;I<4;++I)Carton(M,S.Floor(-90-I%2*40,-Y*(168+I/2*40),5),{36,34,28.+I*4},I*14-10);
    PalletStack(M,S.Floor(-50,-Y*216,5),0,2,0,S.Seed);BenchSeat(M,S.Floor(-150,Y*40,5),180,White,Post0);Planter(M,S.Floor(-216,Y*36,5),{90,30,28},90,White,Bloom,S.Seed,Yellow);ABoard(M,S.Floor(-196,-Y*40,5),0,Post0,8);LitterBin(M,S.Floor(-40,Y*216,5),0,Post0);
    S.Lamp(V(X0-50,-Y*34,120),LampWarm,1.3);S.Lamp(V(X0-50,Y*140,100),0xe8ffee,.7);
}

// ---------------------------------------------------------------- television
constexpr C Violet=0x7a4fb0;
static FBox ScreenAt(const FSite& S){const int N=S.Level;const double Y=S.Side,W=N==1?104:N==2?118:130,H=N==1?86:N==2?100:118,Z=N==1?178:N==2?186:196;return FBox(V(-52,-Y*46-W,Z),V(-40,-Y*46+W,Z+H));}
void TvStudio(FSite& S)
{
    // Boxes pushed over each other, a wall that shows the programme, a lattice mast behind.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,G=146,High=132;S.Reach(G+High+(N-1)*104.);S.Trace=0xd9c2ff;
    Pavement(S,-243,243,-243,243,0xe1e0e6,0xcfc4e2,2,54);const double X0=6,X1=208,W=186;Footing(S,V(X0,-W,F),V(X1,W,F),7);const C Shell0=S.Style==0?C(White):L.Wall;const EWall Skin=S.Style==0?EWall::Render:L.Skin;
    {FMass Q(V(X0,-W,F),V(X1,W,G),EWall::Concrete,Slate,White);Q.Holes[Front].Add({Y*56,0,190,120,EHole::Store,0,Y*56});Q.Holes[Front].Add({-Y*118,34,96,64,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({X0+84,30,120,80,EHole::Slide});Q.Holes[Back].Add({0,0,80,118,EHole::Door,Violet});Raise(S,Q);}
    {FMass Q(V(X0-46,-Y*46-(N==1?150:164),G),V(X1-14,-Y*46+(N==1?150:164),G+High),Skin,Shell0,Ink);Q.Lo.Y=FMath::Max(Q.Lo.Y,-228.);Q.Hi.Y=FMath::Min(Q.Hi.Y,228.);Q.Round=12;for(int D:{Left,Right})for(double X:{40.,130.})Q.Holes[D].Add({X,34,62,62});Q.Holes[Back].Add({-Y*40,36,150,54,EHole::Slide});Raise(S,Q);Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,G+High+9),9,Shell0,Violet,0xccd3d4,12);
        if(S.Done()){const FSkin Shine(M,ESurf::Glow);Loop(M,V(Q.Lo.X,Q.Lo.Y,G-4),V(Q.Hi.X,Q.Hi.Y,G),12,-2,8,0xe6d6ff,0xe6d6ff);}}
    double Roof0=G+High;for(int I=1;I<N;++I)
    {
        // Every new floor sits a little further along.
        const double Mid=I==1?Y*70:-Y*60,Half=I==1?128:112,A=I==1?30:4;if(!S.Done()&&Roof0>S.Cut-8)break;FMass Q(V(A,FMath::Max(-230.,Mid-Half),Roof0),V(I==1?200:172,FMath::Min(230.,Mid+Half),Roof0+104),I==1?EWall::Render:EWall::Sheet,I==1?C(Violet):C(Slate),White);Q.Round=12;Q.Holes[Front].Add({(Q.Lo.Y+Q.Hi.Y)*.5,24,Q.Hi.Y-Q.Lo.Y-50,60,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({(Q.Lo.X+Q.Hi.X)*.5,28,80,54});Q.Holes[Back].Add({(Q.Lo.Y+Q.Hi.Y)*.5,28,100,50});Raise(S,Q);Roof0+=104;Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,Roof0+8),8,Q.Paint,White,0xccd3d4,12);
    }
    if(!S.Done())return;
    Room(S,V(X0+12,Y*56-86,F+1),V(X0+132,Y*56+86,F+122),0xf6f0ff,0xb9adc9,[&]
    {
        // The studio itself: desk, two cameras, lamps on a rail, a city painted on the wall.
        const FFace B=InnerWall(V(X0+12,Y*56-86,F+1),V(X0+132,Y*56+86,F+122),Back);PlateOn(M,B,14,158,18,108,1,0x2f6fd6);for(int I=0;I<8;++I)PlateOn(M,B,22+I*16,34+I*16,18,38+Noise(I,3,S.Seed)*34,1.6,0x6fb0f2);SignIcon(M,B,126,88,2,22,20,White);
        RoundBox(M,V(X0+76,Y*56-46,F+1),V(X0+100,Y*56+46,F+44),12,3,Violet,White);for(double E:{-1.,1.}){const V Q0(X0+36,Y*56+E*52,F+1);for(int I=0;I<3;++I)Rod(M,Q0+Rad(I*2.09,14),Q0+V(0,0,40),2,Ink,4);Soft(M,Q0+V(4,0,50),{30,16,18},Ink,FRotator(0,E*-20,0),3);Rod(M,Q0+V(18,0,50),Q0+V(26,E*-3,50),6,Slate,8);}
        for(int I=0;I<4;++I)Soft(M,V(X0+60,Y*56-60+I*40,F+114),{16,14,12},Yellow,FRotator(20,0,0),2);
    });
    Canopy(S,V(X0-70,Y*56-56,F+122),V(X0+2,Y*56+56,F+132),Violet,White,12,0xefe4ff);Steps(S,SideOf(V(X0,-W,F),V(X1,W,G),Front),SideOf(V(X0,-W,F),V(X1,W,G),Front).Map(Y*56),130,1,F-1,28);
    // Frame of the screen wall. What is on, changes in the motion layer.
    {const FBox Q=ScreenAt(S);{const FSkin Metal0(M,ESurf::Plastic);Soft(M,V(-45,(Q.Min.Y+Q.Max.Y)*.5,(Q.Min.Z+Q.Max.Z)*.5),{10,Q.Max.Y-Q.Min.Y+12,Q.Max.Z-Q.Min.Z+12},Ink,FRotator::ZeroRotator,3);}S.Lamp(V(-140,(Q.Min.Y+Q.Max.Y)*.5,Q.Min.Z),0xbfd8ff,1.6);}
    // Mast, dishes.
    {
        const V O(168,Y*(N==1?120:N==2?-96:150),N==1?G:N==2?G+High:G+High+104);const double High0=N==1?300:N==2?350:400;const FSkin Metal0(M,ESurf::Plastic);constexpr int Parts0=8;auto Leg=[&](int I,double T){return O+Rad(I*2*PI/3+.3,FMath::Lerp(26.,5.,T),T*High0);};
        for(int J=0;J<Parts0;++J){const double T0=double(J)/Parts0,T1=double(J+1)/Parts0;const C K=J%2?C(White):C(Coral);for(int I=0;I<3;++I){Rod(M,Leg(I,T0),Leg(I,T1),3.2,K,5);Rod(M,Leg(I,T0),Leg((I+1)%3,T1),1.8,K,3);Rod(M,Leg(I,T1),Leg((I+1)%3,T1),1.8,K,3);}}
        Rod(M,O+V(0,0,High0),O+V(0,0,High0+60),2.4,White,5);S.Blink(O+V(0,0,High0+66),6,0xff5b4a,0);S.Blink(O+V(-16,0,High0*.5),4,0xff5b4a,.5);for(int I=0;I<2+N;++I){const double A=PI+(I-1)*.9;const FSpot Drum0(M,O+V(0,0,High0*(.42+I*.11))+Rad(A,20),FRotator(90,FMath::RadiansToDegrees(A)-180,0));Lathe(M,V(0,0,-2),{{12,0,Pale},{13,10,White},{11,12,White},{0,14,White}},12);}
    }
    {const double Z=N==1?G+High+2:N==2?G+High+106:G+High+210;Dish(M,V(60,-Y*(N==2?-70:40),Z),24,1.7);if(N!=2)Dish(M,V(120,-Y*110,Z),-10,1.25);RoofGear(S,V(70,N==1?-30:-20,N==1?Z:G+High+2),V(150,N==1?70:60,N==1?Z:G+High+2),4,N==1?1:0);}
    if(N>1){const double Z=G+High+3;Dish(M,V(20,-Y*170,Z),10,1.3);Condenser(M,V(110,-Y*176,Z));}
    // Outside broadcast van, a camera on wheels, posters, a red carpet.
    {const V At=S.Floor(-134,-Y*170,5);Van(M,At,0,White,Violet,10);Dish(M,At+V(40,0,118),0,.9);}
    {const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-150,Y*56,6),{180,66,2.4},0xd63a4a,FRotator::ZeroRotator,.8);}{const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.}){for(int I=0;I<3;++I){const V Q0(-230+I*78,Y*56+E*44,5);Lathe(M,Q0,{{9,0,Gold},{8,3,Gold},{2,5,Gold},{2,46,Gold},{4.4,48,Gold},{0,53,Gold}},8);if(I<2)Cord(M,Q0+V(0,0,44),Q0+V(78,0,44),10,2.4,0xd63a4a,6);}}}
    {const V Q0=S.Floor(-190,Y*168,5);const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<3;++I)Rod(M,Q0+Rad(I*2.09,20),Q0+V(0,0,62),2.4,Ink,5);const FSpot Head(M,Q0+V(0,0,74),0-30*Y);Soft(M,V(4,0,0),{44,22,24},Slate,FRotator::ZeroRotator,4);Rod(M,V(-18,0,0),V(-32,0,0),9,Ink,10);Soft(M,V(8,0,17),{20,8,8},Ink);const FSkin Shine(M,ESurf::Glow);Spark(M,V(-16,8,12),3,0xff4a3d);}
    BenchSeat(M,S.Floor(-40,Y*206,5),0,White,Violet);PotPlant(M,S.Floor(-46,Y*150,5),1.4,White,Palm,S.Seed);LitterBin(M,S.Floor(-36,-Y*70,5),0,Violet);if(N>1)Kiosk(M,S.Floor(-222,Y*216,5),0,Violet,20);
    S.Lamp(V(X0-60,Y*56,110),0xf4eaff,1.2);
}
static void TvShow(FSite& S,double Time)
{
    // Five programmes, four seconds each, wiped from side to side.
    Batch& M=S.M;const FBox Q=ScreenAt(S);const FFace F{V(-50.6,Q.Max.Y,Q.Min.Z),V(0,-1,0),V(-1,0,0)};const double W=Q.Max.Y-Q.Min.Y,H=Q.Max.Z-Q.Min.Z;const FSkin Shine(M,ESurf::Glow);const int Show=int(Time*.25)%5;const double T=FMath::Frac(Time*.25);
    auto Plate=[&](double A0,double A1,double Z0,double Z1,double D,C K){PlateOn(M,F,FMath::Clamp(A0,0.,1.)*W,FMath::Clamp(A1,0.,1.)*W,FMath::Clamp(Z0,0.,1.)*H,FMath::Clamp(Z1,0.,1.)*H,D,K);};
    switch(Show)
    {
    case 0:Plate(0,1,0,1,0,0x5cc3ea);Plate(0,1,0,.34,.5,0x2c9fc6);SignIcon(M,F,W*.76,H*(.62+.04*FMath::Sin(Time*2)),1,H*.52,20,Yellow);SignIcon(M,F,W*(.62-.3*T),H*.36,1.4,H*.42,6,White);for(int I=0;I<3;++I)Plate(.05+I*.12,.14+I*.12,.10,.16+.05*FMath::Sin(Time*3+I),1.6,White);break;          // surf forecast
    case 1:Plate(0,1,0,1,0,0x123a5a);SignIcon(M,F,W*(.9-.75*T),H*(.6+.05*FMath::Sin(Time*5)),1,H*.86,3,Coral);Plate(0,1,0,.24,1.6,0xe84d4d);Plate(.06,.62,.09,.15,2,White);Plate(.68,.94,.09,.15,2,0xffd65a);break;                                                                              // the fish of the day
    case 2:Plate(0,1,0,1,0,0xf6f8f8);for(int I=0;I<7;++I)Plate(.08+I*.125,.17+I*.125,.12,.12+(.2+.5*Noise(I,2,S.Seed))*FMath::Min(1.,T*3.-I*.12+.2),1,I%3==0?C(Teal):I%3==1?C(Azure):C(Yellow));Plate(.08,.92,.86,.91,1,Violet);break;                                                       // figures
    case 3:Plate(0,1,0,1,0,0x5fb352);for(int I=0;I<4;++I)Plate(I*.25,I*.25+.125,0,1,.4,0x6cc25e);Plate(.49,.51,0,1,.8,White);Plate(.06,.94,.78,.94,1,0x1d2b35);SignIcon(M,F,W*(.2+.6*FMath::Abs(2*T-1)),H*(.4+.14*FMath::Sin(T*18)),1.4,H*.22,23,0xe8762c);Plate(.12,.3,.83,.89,1.6,Yellow);Plate(.7,.88,.83,.89,1.6,White);break;   // rugby
    default:FlagPlate(M,F,W*.5,H*.5,W,H,0,Flying());break;                                                                                                                                                                                                                                     // the anthem before closing time
    }
    if(T<.08){const double E=T/.08;Plate(E,1,0,1,3.2,Violet);}
}

// ---------------------------------------------------------------- museum
static void Canoe(Batch& M,V At,double Yaw,double Size,bool Sail0,C K=0xa8653a)
{
    // Outrigger canoe along local Y, bow towards +Y.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);
    Worm(M,Curve({{V(0,-138,34),1,K},{V(0,-118,20),9,K},{V(0,-60,10),17,K},{V(0,40,10),17,K},{V(0,112,20),9,K},{V(0,140,38),1,K}},3),10,V(.8,1,1));Soft(M,V(0,-6,24),{17,186,5},Shade(K,.55),FRotator::ZeroRotator,1.6);
    Worm(M,Curve({{V(66,-84,6),1,0xd9b383},{V(66,-60,2),6,0xd9b383},{V(66,60,2),6,0xd9b383},{V(66,92,10),1,0xd9b383}},3),8);for(double E:{-44.,44.})Pipe(M,{V(-14,E,28),V(24,E,34),V(56,E,22),V(66,E,6)},3,0xc99a67,6);for(double E:{-30.,18.})Soft(M,V(0,E,27),{30,12,4},0xd9b383,FRotator::ZeroRotator,1.4);
    if(Sail0){Rod(M,V(0,20,24),V(0,30,176),3.4,0xc99a67,6);const FSkin Cloth0(M,ESurf::Cloth);const V A(0,46,30),B(0,96,208),D(0,-86,162);constexpr int N=5;for(int I=0;I<N;++I){const double T0=double(I)/N,T1=double(I+1)/N;auto Low=[&](double T){return FMath::Lerp(A,D,T)-V(9*FMath::Sin(T*PI),0,0);};auto Up=[&](double T){return FMath::Lerp(A,B,T)-V(9*FMath::Sin(T*PI),0,0);};Flap(M,Up(T0),Up(T1),Low(T1),Low(T0),I%2?C(Coral):C(0xfff4dc),.02,.05);}Rod(M,A,B,3,0xc99a67,6);Rod(M,A,D,3,0xc99a67,6);}
}
void CanoeMuseum(FSite& S)
{
    // Calm: one pale box floats on glass. Behind the glass an outrigger canoe hangs in the light.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=14,G=186,X0=-6,X1=212,W=206;const double High=N==1?84:N==2?124:128,Top=G+High+(N>2?112:0);S.Reach(Top);const C Pale0=S.Style==0?C(0xf2eee6):S.Style==1?Mix(L.Wall,White,.5):L.Wall;const EWall Skin=S.Style==0?EWall::Concrete:L.Skin;
    Pavement(S,-243,243,-243,243,0xe6e1d6,0xd9d2c4,3,60);Footing(S,V(X0,-W,F),V(X1,W,F),8,0xefeae0);
    {FMass Q(V(X0+18,-W+14,F),V(X1,W-14,G),EWall::Render,White,0x2f3b45);Q.Holes[Front].Add({0,0,W*2-70,154,EHole::Store,0,Y*108});for(int D:{Left,Right}){Q.Holes[D].Add({X0+92,0,120,150,EHole::Slide});}Q.Holes[Back].Add({0,0,80,130,EHole::Door});Raise(S,Q);}
    {FMass Q(V(X0-34,-W-12,G),V(X1+4,W+12,G+High),Skin,Pale0,0x2f3b45);Q.Round=6;if(N>1)Q.Holes[Front].Add({-Y*96,30,150,70,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({110,30,60,FMath::Min(64.,High-46)});Q.Holes[Back].Add({0,28,200,44,EHole::Slide});Raise(S,Q);Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,G+High+8),8,Pale0,Bronze,0xd6d3ca,6);}
    if(N>2){FMass Q(LoY(60,-Y*60,Y*W,G+High),HiY(X1,-Y*60,Y*W,Top),Skin,Pale0,0x2f3b45);Q.Holes[Front].Add({Y*73,20,200,76,EHole::Slide});for(int D:{Left,Right})Q.Holes[D].Add({136,26,90,60,EHole::Slide});Raise(S,Q);Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,Top+8),8,Pale0,Bronze,0xd6d3ca,6);}
    if(!S.Done())return;
    Room(S,V(X0+30,-W+44,F+1),V(X0+168,W-44,G-16),0xf7f1e4,0xc9b18e,[&]
    {
        Canoe(M,V(X0+86,-Y*42,F+24),0,.92,false);const FSkin Metal0(M,ESurf::Metal);for(double E:{-50.,50.})Rod(M,V(X0+86,-Y*42+E,F+14),V(X0+86,-Y*42+E,F+36),3,Steel,5);Soft(M,V(X0+92,-Y*42,F+8),{120,220,12},0xefe6d4,FRotator::ZeroRotator,2);
        const FFace B=InnerWall(V(X0+30,-W+44,F+1),V(X0+168,W-44,G-16),Back);for(int I=0;I<3;++I){Pillow(M,B,24+I*62,74+I*62,72,118,0,3,1,White);PlateOn(M,B,28+I*62,70+I*62,76,114,3.4,I==0?C(0x2c9fc6):I==1?C(0xf2b941):C(0xd9705a));SignIcon(M,B,49+I*62,95,4,26,I==0?6:I==1?24:3,White);}
        for(double E:{88.,128.}){RoundBox(M,V(X0+76,Y*E-15,F+1),V(X0+106,Y*E+15,F+42),4,2,White,White);if(E<100)Ball(M,V(X0+91,Y*E,F+52),V(10,10,12),Bronze,10,6);else Worm(M,{{V(X0+91,Y*E,F+42),7,0xe8c9a0},{V(X0+91,Y*E,F+56),10,0xe8c9a0},{V(X0+91,Y*E,F+66),.5,0xf6e3c4}},9);}
    });
    // Fine upright blades over the box, long banners, wide shallow steps.
    {const FSkin Fin(M,ESurf::Plastic);const int Count=N==1?26:12;for(int I=0;I<Count;++I){const double A=N==1?FMath::Lerp(-W-4,W+4,(I+.5)/Count):Y*(4+I*17.5);Soft(M,V(X0-39,A,G+High*.5),{9,4,High-14},Bronze,FRotator::ZeroRotator,1);}}
    Steps(S,SideOf(V(X0+4,-W,F),V(X1,W,G),Front),W,W*2-40,2,F*.5,30,0xefeae0);{const FSkin Cloth0(M,ESurf::Cloth);constexpr C Hangs[]={0xd9705a,0x2c9fc6,0xf2b941};for(int I=0;I<2;++I){const double A=Y*(I?-1.:1.)*(W-8);const C K=Hangs[(I+S.Seed)%3];Flap(M,V(X0-42,A+18,G-4),V(X0-42,A-18,G-4),V(X0-42,A-18,40),V(X0-42,A+18,40),K,.02,.12);SignIcon(M,FFace{V(X0-43.4,A+18,0),V(0,-1,0),V(-1,0,0)},18,G-44,0,28,I?3:6,White);}}
    // The sail over the roof tells from afar what is kept here.
    {const V Seat(N>2?26:80,N>2?-Y*112.:-Y*20.,G+High+2);Plinth(S,Seat,80,190*(N==1?.9:1),White);const double Size=N==1?.98:N==2?1.1:1.2;const FSpot Up0(M,Seat+V(0,0,12),0,Size);const FSkin Shine(M,ESurf::Glow);Worm(M,Curve({{V(0,-96,34),1,Bronze},{V(0,-78,18),8,Bronze},{V(0,-20,8),14,Bronze},{V(0,40,10),13,Bronze},{V(0,84,20),7,Bronze},{V(0,100,38),1,Bronze}},2),9);Rod(M,V(0,6,14),V(0,14,150),3.6,0xd9b383,6);
        const FFace Fr{V(0,0,0),V(0,-1,0),V(-1,0,0)};for(int D=0;D<2;++D){auto Q0=[&](double A,double Z){return V(D?1.4:-1.4,A,Z);};constexpr int Seg=6;for(int I=0;I<Seg;++I){const double T0=double(I)/Seg,T1=double(I+1)/Seg;auto Lu=[&](double T){return P(30+T*46+FMath::Sin(T*PI)*13,20+T*164);};auto Le=[&](double T){return P(30-T*108,20+T*104-FMath::Sin(T*PI)*16);};const V A=Q0(Lu(T0).X,Lu(T0).Y),B=Q0(Lu(T1).X,Lu(T1).Y),C0=Q0(Le(T1).X,Le(T1).Y),E0=Q0(Le(T0).X,Le(T0).Y);const C K=I%2?C(Coral):C(0xfff1d6);if(D)Face(M,A,B,C0,E0,K);else Face(M,E0,C0,B,A,K);}}(void)Fr;S.Lamp(V(-80,0,80),0xfff0d8,1);}
    RoofGear(S,V(N>2?70:120,N>2?FMath::Min(-Y*40,Y*190):-W+10,(N>2?Top:G+High)+2),V(X1-10,N>2?FMath::Max(-Y*40,Y*190):W-10,(N>2?Top:G+High)+2),3,3);
    BenchSeat(M,S.Floor(-150,-Y*70,5),0,0xd9b383,0x2f3b45);Trees(S);{const FSkin Shell(M,ESurf::Concrete);Lathe(M,S.Floor(-190,-Y*180,2),{{40,0,0xefeae0},{40,14,0xefeae0},{34,16,0xefeae0},{32,11,0x6a5140},{0,13,0x6a5140}},18);}Planter(M,S.Floor(-80,-Y*204,5),{90,30,26},0,0xefeae0,Reeds,S.Seed);Kiosk(M,S.Floor(-214,Y*196,5),0,Bronze,6);Fly(S,S.Floor(-214,Y*110,5),232,64,Flying());
    S.Lamp(V(X0-60,-Y*70,120),0xffe9c4,1.4);S.Lamp(V(X0-60,Y*90,120),0xffe9c4,1);
}

// ---------------------------------------------------------------- meeting hall
void GatherHall(FSite& S)
{
    // Glued timber frames under one wide roof, open on every side. Benches, a stage, the big drum.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;S.Trace=0;constexpr double F=16;const double X0=N==1?-60:-120,X1=218,W=N==1?168:200,Eave=N==1?142:152,Climb=N==1?84:N==2?104:112;const C Roof0=S.Style==0?C(White):S.Style==1?L.Wall:S.Style==2?C(Slate):S.Style==3?C(0x3f9b8c):C(Clinker),Beam0=0xc98d55;S.Reach(Eave+Climb);
    Pavement(S,-243,243,-243,243,0xe3ddd0,0xd8cbb4,1,54);Footing(S,V(X0,-W,F-7),V(X1,W,F-7),10,0xdcdad2);S.Bulk+=V(X0,-W,0);S.Bulk+=V(X1,W,Eave+Climb*.6);
    const int Frames=N==1?4:5;
    {
        // Portal frames: raking posts, rafters, a tie.
        const FSkin Wood0(M,ESurf::Wood);const double Up=S.Done()?1:S.Stage==0?.12:FMath::Clamp(S.Grow*1.1,.2,1.);
        for(int I=0;I<Frames;++I){const double X=FMath::Lerp(X0+12,X1-14,double(I)/(Frames-1));for(double E:{-1.,1.}){const V Foot0(X,E*(W-6),F-4),Knee(X,E*(W-34),Eave),Peak(X,0,Eave+Climb-8);M.Beam(Foot0,FMath::Lerp(Foot0,Knee,Up),13,20,Vary(Beam0,I,1,S.Seed));if(S.Stage>=2){M.Beam(FMath::Lerp(Knee,Peak,-.24),Peak,12,19,Vary(Beam0,I,2,S.Seed));M.Beam(V(X,E*(W-20),Eave-46),V(X,E*(W-92),Eave+22),9,9,Shade(Beam0,.92));}}if(S.Stage>=2)M.Beam(V(X,-W+34,Eave+4),V(X,W-34,Eave+4),8,11,Shade(Beam0,.95));}
        if(S.Stage>=2)for(double T:{.12,.5,.86})for(double E:{-1.,1.})M.Beam(V(X0-16,E*(W-34)*(1-T),Eave+Climb*T),V(X1+16,E*(W-34)*(1-T),Eave+Climb*T),7,9,Shade(Beam0,.97));
    }
    Deck(S,V(X0,-W+4,F-9),V(X1,W-4,F),0xc99a67);
    {const double Out=FMath::Min(W+34,240.),Ez=Eave-Climb*(Out-(W-34))/(W-34);SheetRoof(S,V((X0+X1)*.5-6,0,Ez+18),FMath::Min(X1-X0+48.,462.),Out*2,Climb+Eave-Ez,Roof0,Beam0,90);
     if(N>2&&S.Stage>=2){const FSpot High0(M,V(0,0,0));for(double X:{X0+70,(X0+X1)*.5,X1-70})for(double E:{-1.,1.})Rod(M,V(X,E*52,Eave+Climb-16),V(X,E*52,Eave+Climb+48),4,S.Done()?Beam0:C(Steel),5);SheetRoof(S,V((X0+X1)*.5,0,Eave+Climb+44),X1-X0-60,170,44,Roof0,Beam0,90);if(S.Done()){const FSkin Clear(M,ESurf::Glass);for(double E:{-1.,1.}){const V A(X0+50,E*50,Eave+Climb-4),B(X1-50,E*50,Eave+Climb+42);if(E<0)Face(M,V(A.X,A.Y,A.Z),V(B.X,A.Y,A.Z),V(B.X,A.Y,B.Z),V(A.X,A.Y,B.Z),Pane);else Face(M,V(B.X,A.Y,A.Z),V(A.X,A.Y,A.Z),V(A.X,A.Y,B.Z),V(B.X,A.Y,B.Z),Pane);}}}
     if(N==2&&S.Done())for(int I=0;I<3;++I)for(double E:{-1.,1.}){const double X=X0+70+I*100;const FSpot Lean(M,V(X,E*92,Eave+Climb*(1-92./(W-34))+30),FRotator(0,0,E*FMath::RadiansToDegrees(FMath::Atan2(Climb,W-34))*1.));SolarPanel(M,V(0,0,-2),72,86,0,0);}}
    if(!S.Done())return;
    // Stage at the back with a wall of slats and the flag, benches in rows.
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(X1-44,0,F+7),{74,W*1.3,15},0xb98250,FRotator::ZeroRotator,2);for(int I=0;I<17;++I)Soft(M,V(X1-10,FMath::Lerp(-W*.62,W*.62,I/16.),F+66),{6,9,118},Vary(0xd9a873,I,1,S.Seed),FRotator::ZeroRotator,1.4);}
    {const FFace Fr=SideOf(V(X1-14,-W,F),V(X1-8,W,F+120),Front);FlagPlate(M,Fr,W,78,108,72,1,Flying());}{const V Q0(X1-60,Y*-46,F+14);const FSkin Wood0(M,ESurf::Wood);Soft(M,Q0+V(0,0,22),{18,34,44},Panel,FRotator::ZeroRotator,2);Soft(M,Q0+V(-2,0,46),{26,42,5},Shade(Panel,1.05),FRotator(14,0,0),1.4);Rod(M,Q0+V(-4,8,48),Q0+V(-12,8,66),1.4,Ink,4);Spark(M,Q0+V(-13,8,68),3.4,Ink);}
    const int Rows=N==1?3:4;for(int R=0;R<Rows;++R)for(double E:{-1.,1.}){const double X=X0+34+R*46;const FSkin Wood0(M,ESurf::Wood);Soft(M,V(X,E*W*.42,F+20),{22,W*.62,5},Vary(0xd9a873,R,2,S.Seed),FRotator::ZeroRotator,1.6);for(double T:{-.24,.24})Soft(M,V(X,E*W*.42+T*W,F+9),{16,7,18},Shade(Panel,.8));for(double T:{-.18,0.,.18})Use(M,V(X,E*W*.42+T*W,F),0,20,EUse::Bench);}
    // The drum: a hollow trunk on a cradle, taller than whoever beats it.
    {
        const double Size=N==1?.9:N==2?1.05:1.2;const FSpot Spot(M,S.Floor(N==1?-150:-184,-Y*(N==1?120:134),5),-24*Y,Size);{const FSkin Wood0(M,ESurf::Wood);for(double E:{-34.,34.}){Soft(M,V(0,E,10),{74,12,20},Shade(Panel,.75),FRotator::ZeroRotator,2.4);for(double T:{-1.,1.})Soft(M,V(T*32,E,28),{10,12,40},Shade(Panel,.8),FRotator(T*16,0,0),2);}}
        const FSpot Lie(M,V(0,0,66),FRotator(0,0,90));{const FSkin Wood0(M,ESurf::Wood);Lathe(M,V(0,0,-62),{{0,2,0x8a5230},{38,2,0x8a5230},{42,0,0x9a5c36},{45,20,0xa8653a},{47,62,0xb06c3e},{45,104,0xa8653a},{42,124,0x9a5c36},{0,122,0x8a5230}},20);}{const FSkin Shell(M,ESurf::Plastic);for(double Z:{-48.,42.})Lathe(M,V(0,0,Z),{{46.6,0,Coral},{47.6,3,Coral},{46.6,6,Coral}},20);for(double E:{-1.,1.})Lathe(M,V(0,0,E>0?60.4:-61.4),E>0?std::initializer_list<FTurn>{{40,0,0xf4e6cc},{36,1.4,0xf4e6cc},{0,1.6,0xfaf0dc}}:std::initializer_list<FTurn>{{0,-.6,0xfaf0dc},{36,-.4,0xf4e6cc},{40,1,0xf4e6cc}},20);}
    }
    for(int I=0;I<(N==1?2:3);++I){const double X=FMath::Lerp(X0+50,X1-60,double(I)/(N==1?1:2));const V Q0(X,0,Eave-6);{const FSkin Wire(M,ESurf::Plastic);Rod(M,Q0+V(0,0,Climb*.6),Q0,1.2,Ink,3);}const FSkin Shine(M,ESurf::Glow);Lathe(M,Q0+V(0,0,-20),{{22,0,0xfff0cc},{24,4,0xfff0cc},{14,18,0xffe2a8},{0,21,0xffe2a8}},14);S.Lamp(Q0+V(0,0,-24),0xffdf9f,1.1);}
    StringLights(S,V(X0-10,-W+20,Eave-4),V(X0-10,W-20,Eave-4),12,16);
    {const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,F+1),Front);Steps(S,Fr,W,170,2,F*.4,26,0xe6e1d6);}Trees(S);NoticeBoard(M,S.Floor(-214,Y*92,5),0,Beam0,S.Seed);PotPlant(M,S.Floor(X0-34,Y*(W-20),5),1.3,White,Palm,S.Seed);BenchSeat(M,S.Floor(-170,Y*160,5),40*Y,Panel);LitterBin(M,S.Floor(-120,Y*(W+26),5),0,Teal);
}

// ---------------------------------------------------------------- the bank that prints
void CoinBank(FSite& S)
{
    // Stone piers, bronze between them, a coin over the door. It gets taller by steps and never smiles.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=20,X0=26,X1=212,W=204,First=170,High=108;S.Trace=0xffdf9f;const C Stone0=S.Style==1?Mix(L.Wall,White,.55):S.Style==2?C(0xc3c8c8):S.Style==3?C(0xe3cfa9):S.Style==4?C(0xc98a72):C(StoneWarm);S.Reach(F+First+N*High);
    Pavement(S,-243,243,-243,243,0xe4dfd3,0xcfc6b4,2,60);{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(X0-46,-W-16,-46),V(X1+16,W+16,F),6,3,Shade(Stone0,.9),Shade(Stone0,1.03));}{const FFace Fr=SideOf(V(X0-46,-W-16,F),V(X1,W+16,F+1),Front);Steps(S,Fr,W+16,220,2,F*.36,26,Shade(Stone0,1.02));}
    double Z=F,In=0;for(int I=0;I<=N;++I)
    {
        const double H=I?High:First;if(!S.Done()&&I&&Z>S.Cut-8)break;FMass Q(V(X0+In,-W+In,Z),V(X1-In*.4,W-In,Z+H),EWall::Concrete,I%2?Shade(Stone0,1.03):Stone0,Bronze);Q.Round=5;const int Bays=I==0?4:N>1&&I==2?4:5;const double Wd=(Q.Hi.Y-Q.Lo.Y)/(Bays+(I?0:1));
        if(!I){Q.Holes[Front].Add({0,0,94,132,EHole::GlassDoor,Bronze});for(double E:{-1.,1.})for(int J=0;J<2;++J)Q.Holes[Front].Add({E*(92+J*68.),34,38,104,EHole::Window});}else for(int J=0;J<Bays;++J)Q.Holes[Front].Add({Q.Lo.Y+Wd*(J+.5),20,40,70,EHole::Window});
        for(int D:{Left,Right})for(int J=0;J<3;++J)Q.Holes[D].Add({FMath::Lerp(Q.Lo.X,Q.Hi.X,(J+.5)/3),I?20.:34.,34,I?70.:104.,EHole::Window});for(int J=0;J<3;++J)Q.Holes[Back].Add({(J-1)*110.,I?20.:40.,40,66});Raise(S,Q);
        if(S.Done())
        {
            // Piers between the windows, a bronze band on every step.
            const FSkin Stone1(M,ESurf::Concrete);if(!I){for(double T:{-1.,1.})for(double A:{58.,126.,194.})Soft(M,V(Q.Lo.X-7,T*A,Z+H*.5-4),{18,20,H-8},Shade(Stone0,1.05),FRotator::ZeroRotator,2.4);}else for(int J=0;J<=Bays;++J)Soft(M,V(Q.Lo.X-5,FMath::Clamp(Q.Lo.Y+Wd*J,Q.Lo.Y+7,Q.Hi.Y-7),Z+H*.5),{13,14,H},Shade(Stone0,1.05),FRotator::ZeroRotator,2);
            const FSkin Metal0(M,ESurf::Metal);Loop(M,V(Q.Lo.X,Q.Lo.Y,Z+H-9),V(Q.Hi.X,Q.Hi.Y,Z+H+1),5,I?9:14,2,Bronze,Shade(Bronze,1.1));
        }
        Z+=H;const double Cap=I==N?10:4;Parapet(S,V(Q.Lo.X,Q.Lo.Y,0),V(Q.Hi.X,Q.Hi.Y,Z+Cap),Cap,Stone0,Shade(Stone0,1.04),0xd3cec2,5);In+=I==0?24:20;
    }
    if(!S.Done())return;
    // Bronze gate, coin.
    {const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,F+First),Front);const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.}){Pillow(M,Fr,W+E*66-9,W+E*66+9,0,140,0,6,2,Bronze);}Pillow(M,Fr,W-76,W+76,136,150,0,10,2,Bronze);for(double E:{-1.,1.})for(int R=0;R<3;++R)Pillow(M,Fr,W+E*26-17,W+E*26+17,10+R*40,44+R*40,-6,-3,3,Shade(Bronze,.9+R*.05));}
    {const double Size=N==1?.86:N==2?1.02:1.18;const V Q0(X0-4,0,F+First+8);const FSkin Metal0(M,ESurf::Metal);Soft(M,Q0+V(4,0,2),{58,104*Size,14},Bronze,FRotator::ZeroRotator,3);for(double E:{-1.,1.})Soft(M,Q0+V(6,E*40*Size,-14),{44,12,24},Shade(Bronze,.9),FRotator::ZeroRotator,3);GiantCoin(M,Q0+V(0,0,8),Size,0,Gold,0xd9923a);S.Lamp(Q0+V(-90,0,70),0xffdf9f,1.4);}
    RoofGear(S,V(X0+In+20,-W+In+10,Z+1),V(X1-20,W-In-10,Z+1),3,2);{const V Q0(X1-In*.4-40,Y*(W-In-30),Z);FlagMast(M,Q0,130,.8);const double Yaw=Lee(S,Q0,64);const FSpot Spot(M,Q0+V(0,0,126),Yaw);Banner(M,V(0,2,0),64,43,Flying(),-1);}
    // Money truck, cameras, bollards, clipped green, the gauge with today's rate.
    {const V At=S.Floor(-140,-Y*176,5);Truck(M,At,0,Slate,0xd9d2c2,0,0);const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,At+V(30,E*51,84),{70,3,16},Gold,FRotator::ZeroRotator,1);}for(int I=0;I<5;++I)Bollard(M,S.Floor(-232,Y*(-60+I*64.),5),Bronze);
    for(double E:{-1.,1.}){const V Q0(X0-6,E*(W-4),F+First-24);const FSkin Shell(M,ESurf::Plastic);Rod(M,Q0,Q0+V(-14,0,0),2,Ink,4);Soft(M,Q0+V(-22,0,-2),{20,9,9},White,FRotator(-18,E*18,0),2);}
    for(double E:{-1.,1.}){Planter(M,V(X0-26,E*(W-20),F),{34,34,30},0,Shade(Stone0,1.04),Shrub,S.Seed+int(E));}BenchSeat(M,S.Floor(-140,Y*190,5),0,Bronze,Ink);Kiosk(M,S.Floor(-190,Y*216,5),0,Bronze,20);
    S.Lamp(V(X0-60,0,110),0xffe2ac,1.3);for(double E:{-1.,1.}){S.Lamp(V(X0-34,E*150,50),0xffd99a,.9);}
}

// ---------------------------------------------------------------- embassy
static V EmbassyMast(const FSite& S){return V(-150,S.Side*150,5);}
void EmbassyVilla(FSite& S)
{
    // A white fence, a gate, a villa in the garden. The flag says whose garden it is.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level,Land=S.Style%CountCountries;const FTINation N0=ForeignFlag(Land);constexpr double F=14;S.Reach(F+(N==1?2:N)*112.+20);
    struct FHouse {C Wall,Wall2,Trim,Roof;EWall Skin;int Icon;};static constexpr FHouse Houses[]={{0xfff1cf,White,0xe0a020,0xff8f4a,EWall::Render,20},{0xc3cacc,Slate,0xff7f50,Slate,EWall::Concrete,22},{0xf4f8fa,0xa9d3e6,0x0e3a66,0x7fbcd6,EWall::Board,15},{0xf0dcb4,0xf6e9cf,0x9a5a2c,0xe08a4e,EWall::Render,5},{0xffd3e2,White,0x2f9e5b,0xf29ac0,EWall::Board,11}};const FHouse& H=Houses[Land];
    Lawn(S,-243,243,-243,243);Pavement(S,-243,20,-34,34,0xe6e4de,0xd9d4ca,3,40);{const double A=FMath::Min(-Y*226,-Y*120),B=FMath::Max(-Y*226,-Y*120);Pavement(S,-243,-10,A,B,0xd9dcdc,0,0,56);}
    const V A=LoY(N==1?36:16,-Y*150,Y*130,F),B=HiY(212,-Y*150,Y*130,0);Footing(S,A,V(B.X,B.Y,F),7,0xe9edee);
    FBlock Q;Q.Lo=A;Q.Hi=B;Q.Floors=N==1?2:N;Q.First=124;Q.High=110;Q.Skin=H.Skin;Q.Skin2=EWall::Render;Q.Wall=H.Wall;Q.Wall2=H.Wall2;Q.Frame=H.Trim;Q.Across=N==1?3:4;Q.Deep=2;Q.Rear=3;Q.Sill=26;Q.Tall=68;Q.Kind=EHole::Slide;Q.Belt=H.Trim;Q.Rim=H.Trim;Q.Round=10;Q.Own=true;Q.Ground={{0,0,84,112,EHole::GlassDoor,H.Trim},{-Y*104,28,62,66},{Y*92,28,58,66}};const double Top=Rise(S,Q);
    if(N>1){FMass G(LoY(70,Y*124,Y*226,F),HiY(200,Y*124,Y*226,F+122),Q.Skin2,H.Wall2,H.Trim);G.Holes[Front].Add({Y*175,14,76,86,EHole::Slide});G.Holes[Y>0?Right:Left].Add({135,14,90,86,EHole::Slide});Raise(S,G);Parapet(S,V(G.Lo.X,G.Lo.Y,0),V(G.Hi.X,G.Hi.Y,G.Hi.Z+(N>2?4:9)),N>2?4:9,H.Wall2,H.Trim,0xccd3d4);if(S.Done()&&N>2)Terrace(S,V(G.Lo.X+6,G.Lo.Y+6,G.Hi.Z-2),V(G.Hi.X-6,G.Hi.Y-6,G.Hi.Z-2),Y>0?1|2|8:1|2|4,White,1,H.Trim,White);}
    if(!S.Done()){for(double E:{-1.,1.})Rod(M,V(-226,E*40,0),V(-226,E*40,60),4,Steel,5);return;}
    // Porch with the shield of the country, balcony above it.
    Canopy(S,V(A.X-62,-58,F+118),V(A.X+3,58,F+129),H.Trim,White,10,LampWarm);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-46.,46.})Lathe(M,V(A.X-50,E,4),{{9,0,White},{6,5,White},{6,F+114,White}},9);Railing(M,V(A.X-58,54,F+129),V(A.X-58,-54,F+129),40,White,4);for(double E:{-54.,54.})Railing(M,V(A.X-58,E,F+129),V(A.X,E,F+129),40,White,2);}
    {const FFace Fr=SideOf(A,V(B.X,B.Y,Top),Front);const FSkin Shell(M,ESurf::Plastic);const double Am=Fr.Map(0);Pillow(M,Fr,Am-31,Am+31,150-F,196-F,8,12,3,White);FlagPlate(M,Fr,Am,173-F,54,36,12.4,N0);}Steps(S,SideOf(A,V(B.X,B.Y,F+1),Front),SideOf(A,B,Front).Map(0),110,2,F*.45,24);
    // On the roof: shade, plants, a dish that listens home.
    Dish(M,V(168,-Y*110,Top+3),30,1.6);Condenser(M,V(170,-Y*40,Top+3));SolarPanel(M,V(160,Y*70,Top+3),90,80,0);if(N>1){const FCoarse Far0(M);Terrace(S,V(A.X+8,FMath::Min(-Y*140,Y*120),Top+1),V(A.X+92,FMath::Max(-Y*140,Y*120),Top+1),1|(Y>0?4|8:4|8),White,2,H.Roof,White);}else PotPlant(M,V(80,Y*90,Top+3),1.2,White,Palm,S.Seed);
    // Fence, gate posts, guard box, flag, car, garden.
    for(double E:{-1.,1.}){PicketFence(M,V(-236,E*44,4),V(-236,E*(E*Y<0?112:236),4),58,White);PicketFence(M,V(-236,E*238,4),V(236,E*238,4),52,White);const V Q0(-236,E*42,0);const FSkin Shell(M,ESurf::Concrete);Soft(M,Q0+V(0,0,40),{22,22,88},White,FRotator::ZeroRotator,3);Soft(M,Q0+V(0,0,86),{28,28,8},H.Trim,FRotator::ZeroRotator,3);const FSkin Shine(M,ESurf::Glow);Ball(M,Q0+V(0,0,99),V(9),0xfff0cc,10,6);S.Lamp(Q0+V(-6,0,96),0xfff0cc,.7);}
    {const FFace Fr=SideOf(V(-247,-53,0),V(-225,-31,84),Front);FlagPlate(M,FFace{V(-247.6,Y>0?-31.:53.,0),V(0,-1,0),V(-1,0,0)},11,54,18,12,.4,N0);(void)Fr;}
    {const V Lo(-222,-Y*78-22,4),Hi(-178,-Y*78+22,126);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,V(Hi.X,Hi.Y,62),6,2,White,White);for(double E:{-1.,1.})for(double T:{-1.,1.})Rod(M,V(-200+E*18,-Y*78+T*18,60),V(-200+E*18,-Y*78+T*18,122),2.6,White,5);RoundBox(M,Lo+V(-6,-6,116),Hi+V(6,6,4),8,3,H.Trim,H.Trim);}const FSkin Clear(M,ESurf::Glass);RoundBox(M,V(Lo.X+3,Lo.Y+3,60),V(Hi.X-3,Hi.Y-3,117),5,1,Pane,Pane);}
    {const V Q0=EmbassyMast(S);FlagMast(M,Q0,N==1?300:350,N==1?300./280:350./280);const FSkin Shell(M,ESurf::Concrete);Lathe(M,Q0-V(0,0,4),{{34,0,White},{34,10,White},{28,14,White},{0,14,White}},18);for(int I=0;I<5;++I)Plant(M,Q0+Rad(I*PI*2/5,42,-3),.8,Bloom,S.Seed+I,I%2?H.Roof:C(White));}
    Car(M,S.Floor(-96,-Y*173,5),0,Land==0?C(0xe0a020):Land==4?C(0x8ccbf2):C(0x26323b));Clipped(M,V(-222,Y*222,3),V(30,Y*222,3),30,20,S.Seed);Clipped(M,V(-222,Y*60,3),V(-222,Y*214,3),26,18,S.Seed+1);Trees(S);BenchSeat(M,S.Floor(-60,Y*76,4),90*-Y,White,H.Trim);PotPlant(M,V(A.X-24,-Y*76,5),1.1,White,Bloom,S.Seed);PotPlant(M,V(A.X-24,Y*76,5),1.1,White,Bloom,S.Seed+2);
    S.Lamp(V(A.X-60,0,100),LampWarm,1.2);S.Lamp(EmbassyMast(S)+V(-30,0,60),0xfff2d8,.8);
}

// ---------------------------------------------------------------- the bank next door
void PiggyBank(FSite& S)
{
    // Blue glass, machines in the wall, and a pig that is being fed.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr C Blue0=0x2f74d8,BluePale=0xd6e6fb;constexpr double F=10,X0=-6,X1=208,W=192,First=164;const double High=112;S.Reach(F+First+(N-1)*High);S.Trace=0xbfe0ff;
    Pavement(S,-243,243,-243,243,0xdfe4e8,BluePale,2,54);Footing(S,V(X0,-W,F),V(X1,W,F),7,0xe9edee);const EWall Skin=S.Style==0?EWall::Render:L.Skin;const C Wall=S.Style==0?C(White):L.Wall;
    FBlock Q;Q.Lo=V(X0,-W,F);Q.Hi=V(X1,W,0);Q.Floors=N;Q.First=First;Q.High=High;Q.Skin=Skin;Q.Skin2=S.Style==0?EWall::Render:L.Skin2;Q.Wall=Wall;Q.Wall2=S.Style==0||L.Wall2==Teal?C(White):L.Wall2;Q.Frame=S.Style==1?C(White):C(0x23456e);Q.Across=4;Q.Deep=2;Q.Rear=3;Q.Kind=EHole::Slide;Q.Sill=18;Q.Tall=82;Q.Share=.8;Q.Belt=Blue0;Q.Rim=Blue0;Q.Round=18;
    Q.Own=true;Q.Ground={{-Y*48,0,220,130,EHole::Store,0,-Y*20},{Y*132,0,86,130,EHole::Open}};const double Top=Rise(S,Q);if(!S.Done())return;
    const V In(X0+12,-Y*48-106,F+1),Out(X0+140,-Y*48+106,F+134);Room(S,In,Out,0xf2f7fd,0xc9d3dc,[&]
    {
        Counter(M,V(X0+92,-Y*48-90,F+1),V(X0+116,-Y*48+90,F+56),Blue0,White);for(int I=0;I<3;++I){Soft(M,V(X0+92,-Y*48-60+I*60,F+76),{2,46,34},0xbfe0f2,FRotator::ZeroRotator,.8);}const FFace B=InnerWall(In,Out,Back);PlateOn(M,B,20,192,84,122,1,Blue0);for(int I=0;I<9;++I)PlateOn(M,B,30+I*17,40+I*17,88,92+Noise(I,1,S.Seed)*24,1.6,I%4==3?C(Coral):C(0x9fe8c0));
        for(int I=0;I<3;++I)Soft(M,V(X0+44,-Y*48-54+I*30,F+18),{22,26,28},I%2?C(White):C(Azure),FRotator::ZeroRotator,4);PotPlant(M,V(X0+40,-Y*48+80,F+1),1,White,Palm,S.Seed);
    });
    // Two machines in a lit niche.
    Room(S,V(X0+2,Y*132-42,F+1),V(X0+60,Y*132+42,F+131),0xe4effd,0xc9d3dc,[&]{for(double E:{-20.,20.}){const V Lo(X0+30,Y*132+E-17,F+1),Hi(X0+58,Y*132+E+17,F+108);RoundBox(M,Lo,Hi,4,2,Blue0,Blue0);const FFace Fr=SideOf(Lo,Hi,Front);Pillow(M,Fr,5,29,62,88,0,1.4,2,0x9fe8ff);Pillow(M,Fr,7,27,46,56,0,2,1,Ink);SignIcon(M,Fr,17,98,1,14,20,Yellow);}});
    Fascia(S,V(X0,-W,F+First-26),V(X1,W,F+First-6),10,{Blue0,BluePale},18);{const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,F+First),Front);LightBox(S,Fr,Fr.Map(Y*132),First-14,72,24,Blue0,White,20);}Canopy(S,V(X0-56,-Y*48-112,F+134),V(X0+2,-Y*48+112,F+143),Blue0,White,10,0xe4f0ff);
    {const double Size=N==1?.96:N==2?1.1:1.26;const V Seat(N==1?84:96,-Y*20,Top+3);Plinth(S,Seat,150*Size,136*Size,Blue0);GiantPig(M,Seat+V(0,0,13),Size,-16*Y,0xff9ebb);S.Lamp(Seat+V(-120,0,80),0xffd0dc,1.2);}
    RoofGear(S,V(20,FMath::Min(Y*96,Y*180),Top+2),V(X1-14,FMath::Max(Y*96,Y*180),Top+2),3,2);SolarPanel(M,V(150,-Y*144,Top+3),90,90,0);
    BenchSeat(M,S.Floor(-120,Y*196,5),0,White,Blue0);for(int I=0;I<3;++I)Planter(M,S.Floor(-214,-Y*(170-I*106.),5),{78,30,28},90,White,I%2?Shrub:Bloom,S.Seed+I,0xffd257);Car(M,S.Floor(-128,-Y*200,5),0,0xf4ead6);Kiosk(M,S.Floor(-150,Y*40,5),0,Blue0,20);ABoard(M,S.Floor(-190,Y*100,5),0,Blue0,20);LitterBin(M,S.Floor(-36,Y*66,5),0,Blue0);if(N>1)EBike(M,S.Floor(-60,Y*216,5),0,Azure);
    S.Lamp(V(X0-60,-Y*48,120),0xe8f2ff,1.3);S.Lamp(V(X0-50,Y*132,100),0xcfe4ff,1);
}

// ---------------------------------------------------------------- offices
void GlassOffices(FSite& S)
{
    // Glass floors that step back from each other. Everything that grows on the terraces is watered by somebody in accounting.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level,Floors=N+2;constexpr double F=10,First=138,High=104;S.Reach(F+First+(Floors-1)*High);S.Trace=0xe6f6ff;const C Trim0=S.Style==0?C(White):S.Style==1?L.Wall:S.Style==2?C(Slate):S.Style==3?C(Panel):C(Clinker),Frame0=S.Style==0||S.Style==3?C(0x3b5560):S.Style==1?C(White):C(Ink);
    Pavement(S,-243,243,-243,243,0xdde2e4,Mix(Trim0,White,.6),2,54);Footing(S,V(-26,-204,F),V(212,204,F),7,0xe9edee);
    double Z=F;FBox Last(ForceInit);
    for(int I=0;I<Floors;++I)
    {
        // Which corner is cut away changes from floor to floor.
        const double H=I?High:First;if(!S.Done()&&I&&Z>S.Cut-8)break;const double A=I==0?-20:I%3==1?-26:I%3==2?24:-2,Cl=I==0?0:I%2?46:0,Cr=I==0?0:I%2?0:(I==Floors-1?110.:58.);const V Lo=LoY(A,-Y*(204-Cl),Y*(204-Cr),Z),Hi=HiY(208,-Y*(204-Cl),Y*(204-Cr),Z+H);
        FMass Q(Lo,Hi,EWall::Render,I?Trim0:C(White),Frame0);Q.Round=16;const double Wd=Hi.Y-Lo.Y,Dp=Hi.X-Lo.X;
        if(!I){Q.Holes[Front].Add({0,0,150,114,EHole::Store,0,0});for(double E:{-1.,1.})Q.Holes[Front].Add({E*142,10,104,102,EHole::Slide});}else for(int J=0;J<3;++J)Q.Holes[Front].Add({FMath::Lerp(Lo.Y,Hi.Y,(J+.5)/3),12,Wd/3-9,76,EHole::Slide});
        for(int D:{Left,Right})for(int J=0;J<2;++J)Q.Holes[D].Add({FMath::Lerp(Lo.X,Hi.X,(J+.5)/2),12,Dp*.5-10,I?76.:100.,EHole::Slide});Q.Holes[Back].Add({(Lo.Y+Hi.Y)*.5,14,Wd-60,I?72.:96.,EHole::Slide});Raise(S,Q);
        if(S.Done())
        {
            {const FSkin Shell(M,ESurf::Plastic);Loop(M,V(Lo.X,Lo.Y,Z+H-7),V(Hi.X,Hi.Y,Z+H+3),16,5,1,White,White);}
            // The roof left over from the floor below is a garden.
            if(I&&Last.IsValid)
            {
                const double Deck0=Z+1;const double E=Cl>Cr?-Y:Y,Cut=FMath::Max(Cl,Cr);if(Cut>40){const double A0=E*(204-Cut),B0=E*200;const V P0(FMath::Max(Lo.X,Last.Min.X)+6,FMath::Min(A0,B0)+(E>0?4:2),Deck0),P1(200,FMath::Max(A0,B0)-(E>0?2:4),Deck0);Trough(M,V((P0.X+P1.X)*.5,E*184,Deck0),P1.X-P0.X-20,0,White,S.Seed+I,0xff9ebb);{const FSkin Metal0(M,ESurf::Plastic);Railing(M,V(P0.X,E*200,Deck0),V(P1.X,E*200,Deck0),44,White,4,0xb7dfec);}if(Cut>50){PotPlant(M,V(P0.X+30,E*158,Deck0),1.1,White,Palm,S.Seed+I);const FCoarse Far0(M);TableSet(M,V(P0.X+110,E*156,Deck0),I*40,White,Trim0==White?C(Teal):Trim0,2);}}
                if(Last.Min.X<Lo.X-26){Trough(M,V(Last.Min.X+22,(Lo.Y+Hi.Y)*.5,Deck0),Wd-60,90,White,S.Seed+I*3,0xffd257);}
            }
        }
        Z+=H;Parapet(S,V(Lo.X,Lo.Y,0),V(Hi.X,Hi.Y,Z+(I==Floors-1?9:3)),I==Floors-1?9:3,I?Trim0:C(White),White,0xcfd8d4,16);Last=FBox(Lo,Hi);
    }
    if(!S.Done())return;
    Room(S,V(-8,-74,F+1),V(110,74,F+118),0xf6f8f8,0xc9cfd2,[&]{Counter(M,V(70,-40,F+1),V(92,40,F+54),Trim0==White?C(Teal):Trim0,White);for(double E:{-1.,1.}){Soft(M,V(30,E*50,F+16),{44,30,22},E>0?C(Coral):C(Azure),FRotator::ZeroRotator,5);PotPlant(M,V(80,E*62,F+1),1,White,Palm,S.Seed+int(E));}const FFace B=InnerWall(V(-8,-74,F+1),V(110,74,F+118),Back);for(int R=0;R<3;++R)for(int I=0;I<4;++I)PlateOn(M,B,22+I*28,42+I*28,60+R*16,70+R*16,1,(R+I)%3?C(0x8fa9b6):C(Teal));});
    Canopy(S,V(-92,-90,F+118),V(-16,90,F+129),Trim0==White?C(Teal):Trim0,White,14,0xeaf6ff);{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-74.,74.})Rod(M,V(-80,E,4),V(-80,E,F+119),4,White,7);}
    // Roof: garden, glass room, panels.
    {const double Mid=(Last.Min.Y+Last.Max.Y)*.5;for(int I=0;I<2;++I)SolarPanel(M,V(150,Mid-54+I*100,Z+1),92,84,0);Condenser(M,V(40,Last.Max.Y-40,Z+1));for(int I=0;I<3;++I)PotPlant(M,V(Last.Min.X+34,Mid-80+I*70,Z+1),1.2+I%2*.3,White,I%2?Shrub:Palm,S.Seed+I);StringLights(S,V(Last.Min.X+18,Last.Min.Y+18,Z+70),V(Last.Min.X+18,Last.Max.Y-18,Z+70),12,12);for(double E:{Last.Min.Y+18,Last.Max.Y-18.})Rod(M,V(Last.Min.X+18,E,Z),V(Last.Min.X+18,E,Z+72),2.4,Ink,5);}
    // Street side: smokers' bench, scooters, coffee cart, sign with the firms.
    EBike(M,S.Floor(-150,Y*200,5),0,Teal);EBike(M,S.Floor(-150,Y*166,5),0,Coral);Car(M,S.Floor(-140,-Y*196,5),0,N>2?C(0x26323b):C(White));if(N>1)Charger(M,S.Floor(-34,-Y*226,5),0,Teal);{const V Lo(-222,-Y*100-34,4),Hi(-204,-Y*100+34,130);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,5,3,Slate,Slate);}const FSkin Shine(M,ESurf::Glow);const FFace Fr=SideOf(Lo,Hi,Front);constexpr int Icons0[]={20,10,9,24};for(int I=0;I<Floors-1&&I<4;++I){SignIcon(M,Fr,54,108-I*26,1,16,Icons0[I],I==0?C(Yellow):C(White));PlateOn(M,Fr,10,40-I%2*8,105-I*26,111-I*26,1,0x9fb4bf);}}
    BenchSeat(M,S.Floor(-60,Y*150,5),0,White,Trim0==White?C(Teal):Trim0);Planter(M,S.Floor(-216,Y*60,5),{120,34,32},90,White,Reeds,S.Seed);PotPlant(M,S.Floor(-56,-Y*120,5),1.7,White,Palm,S.Seed+4);LitterBin(M,S.Floor(-44,Y*108,5),0,Teal);S.Lamp(V(-70,0,110),0xeaf6ff,1.4);S.Lamp(V(-70,-Y*150,100),0xeaf6ff,.8);
}

void StateTownMoving(FSite& S,double Time)
{
    switch(S.Kind)
    {
    case Tide::Police:GiantSiren(S.M,SirenAt(S),S.Level==1?.62:S.Level==2?.72:.82,0x2f7dff,FMath::Max(0.,Time));break;
    case Tide::TvStation:if(Time>0)TvShow(S,Time);break;
    case Tide::Embassy:FlyMoving(S,EmbassyMast(S),S.Level==1?300:350,S.Level==1?78:86,ForeignFlag(S.Style%CountCountries),Time);break;
    default:StateOpenMoving(S,Time);break;
    }
}
}
