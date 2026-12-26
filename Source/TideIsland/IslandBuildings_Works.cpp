#include "IslandBuildings.h"

// Where goods are made and kept. Steel, clean colours, wide doors you can look into, one giant product on the roof.
namespace Tide::Clay::Kit
{
constexpr C Yard=0xaab3b7;

struct FBelt {V A,B;};
static FBelt FlourBelt(const FSite& S){return {V(-22,S.Side*150,104),V(-176,S.Side*150,34)};}
static FBelt FishBelt(const FSite& S){return {V(-30,-S.Side*52,62),V(-186,-S.Side*52,62)};}
static double BladeSize(int Level);
static V BladeAt(const FSite& S){const int N=S.Level;return V(26,S.Side*(N==1?34:40),(N==1?184:N==2?190:320)+BladeSize(N)*1.04);}
static double BladeSize(int Level){return Level==1?72:Level==2?82:92;}

void StorageShed(FSite& S)
{
    // Corrugated steel, gable to the street, roller doors. A white cold store with condensers joins it at level two.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8,Rise=46;const double X0=-34,X1=214,H=N<3?176:216,Y0=-Y*(N>1?84:134),Y1=Y*214,A=FMath::Min(Y0,Y1),B=FMath::Max(Y0,Y1),Mid=(A+B)*.5;
    const C Skin0=S.Style==0?C(0xe6eef1):S.Style==1?L.Wall:S.Style==2?C(0x66747d):S.Style==3?C(0xd7e2dc):C(0xb85c45),Trim=S.Style==0?C(Teal):S.Style==1?C(White):S.Style==4?C(Ink):S.Style==3?C(Panel):C(Yellow);S.Reach(H);
    YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,A,F),V(X1,B,F),5);
    const double D1=FMath::Lerp(Y0,Y1,.27),D2=FMath::Lerp(Y0,Y1,.73);FMass Q(V(X0,A,F),V(X1,B,H),EWall::Sheet,Skin0,Trim);Q.Gable=Rise;Q.Ridge=0;Q.Band=26;Q.BandPaint=Shade(Skin0,.72);Q.Holes[Front].Add({D1,0,100,122,EHole::Shutter,Trim==White?C(Yellow):Trim});Q.Holes[Front].Add({D2,0,100,122,EHole::Open});
    for(int D:{Left,Right})for(int I=0;I<3;++I)Q.Holes[D].Add({FMath::Lerp(X0,X1,.2+I*.3),H-F-62,52,30,EHole::Window});Q.Holes[Back].Add({D1,0,64,130,EHole::Door,Trim});Raise(S,Q);
    SheetRoof(S,V((X0+X1)*.5,Mid,H),X1-X0+26,B-A+22,Rise,S.Style==1?C(0xf2f5f5):S.Style==2?C(0x55636c):C(0xc3ced2),Trim,90);
    if(N>1)
    {
        const double C0=-Y*92,C1=-Y*228,Lo=FMath::Min(C0,C1),Hi=FMath::Max(C0,C1),High=N>2?166:140;Footing(S,V(6,Lo,F),V(X1-8,Hi,F),5);FMass Cold(V(6,Lo,F),V(X1-8,Hi,High),EWall::Render,0xfafcfc,Azure);Cold.Round=5;Cold.Band=16;Cold.BandPaint=Azure;Cold.Holes[Front].Add({(Lo+Hi)*.5,0,78,102,EHole::Shutter,0xdfe8ec});Raise(S,Cold);Parapet(S,V(6,Lo,0),V(X1-8,Hi,High),8,0xfafcfc,Azure,0xd9e0e3,5);
        if(S.Done()){const FFace Fr=SideOf(V(6,Lo,F),V(X1-8,Hi,High),Front);LightBox(S,Fr,Fr.Map((Lo+Hi)*.5),High-F-22,44,34,Azure,White,15);for(int I=0;I<(N>2?3:2);++I)Condenser(M,V(66+I*56,(Lo+Hi)*.5,High-8),0,1.06);Duct(M,TArray<V>{V(150,Y*-90,High-20),V(150,Y*-70,High+16),V(150,Y*-70,H-10)},9,0xdfe6e9);S.Lamp(V(-30,(Lo+Hi)*.5,High-20),0xa9d4ff,1);
            const FSkin Strip(M,ESurf::Plastic);for(int I=0;I<7;++I)Soft(M,V(3,(Lo+Hi)*.5-33+I*11,F+46),{1.6,9.4,92},Vary(0xa9dcf0,I,1,S.Seed),FRotator::ZeroRotator,.6);}
    }
    if(!S.Done())return;
    Room(S,V(X0+8,D2-49,F+1),V(X0+118,D2+49,F+121),0xe8edef,0xb7bfc3,[&]
    {
        for(double E:{-34.,34.}){const FSkin Metal0(M,ESurf::Plastic);for(double X:{X0+62,X0+110})Rod(M,V(X,D2+E,F),V(X,D2+E,F+112),3,Azure,4);}for(double Z:{0.,40.,80.}){Soft(M,V(X0+86,D2,F+Z+2),{50,82,4},Coral);for(int I=0;I<3;++I)Carton(M,V(X0+82+I%2*6,D2-28+I*28,F+Z+4),{36,25,24+I%2*8.},I*4-4,I%2?0xe6bf8a:0xcf9f66);}
    });
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);DoorLamp(S,Fr,Fr.Map(D1),146);DoorLamp(S,Fr,Fr.Map(D2),146);LightBox(S,Fr,Fr.Map(Mid),H-F+4,72,52,N>1?C(Coral):Trim==White?C(Coral):Trim,White,8);Downpipe(M,Fr,8,H-F-6,Pale);
    Bay(S,D1,116,-206,X0-16);Bay(S,D2,116,-206,X0-16);Forklift(M,S.Floor(-126,D2,4),178,Hazard);PalletStack(M,S.Floor(-96,D1+Y*4,4),4,3,0,S.Seed);PalletStack(M,S.Floor(-172,D1-Y*10,4),-6,2,1,S.Seed+1);
    if(N<2){for(int I=0;I<4;++I)Pallet(M,S.Floor(120,-Y*196,4+I*11),2-I*2);PalletStack(M,S.Floor(30,-Y*196,4),0,3,0,S.Seed+2);}
    if(N>2)Truck(M,S.Floor(-118,-Y*166,4),0,Coral,White,0,8);else if(N>1){PalletStack(M,S.Floor(-60,-Y*150,4),6,2,2,S.Seed+3);Bollard(M,S.Floor(-30,-Y*222,4),Hazard);Bollard(M,S.Floor(-30,-Y*98,4),Hazard);}
    if(N>2)for(int I=0;I<2;++I)Skylight(M,V(60+I*70,Mid-60,H+16),V(96+I*70,Mid-24,H+24));
    S.Lamp(V(X0-60,D1,120),0xfff0d0,1);S.Lamp(V(X0-50,D2,110),0xfff0d0,1.2);
}

void FlourMill(FSite& S)
{
    // Steel silos, a bagging hall, sacks riding down the belt to the yard.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=-16,X1=208,H=N==1?186:196,Up=N>1?(N>2?150:112):0,A=FMath::Min(-Y*16,Y*214),B=FMath::Max(-Y*16,Y*214);S.Reach(H+Up);
    YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,A,F),V(X1,B,F),5);
    FMass Q(V(X0,A,F),V(X1,B,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({Y*150,74,78,56,EHole::Open});Q.Holes[Front].Add({Y*40,0,86,128,EHole::Shutter,L.Trim==White?C(Yellow):L.Trim});for(int D:{Left,Right})for(double X:{X0+62,X1-60})Q.Holes[D].Add({X,70,74,52});Q.Holes[Back].Add({Y*100,0,72,136,EHole::Door});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),10,L.Wall,L.Rim,0xc6cccd);
    if(N>1){const V T0(110,FMath::Min(Y*66,Y*206),H),T1(X1-4,FMath::Max(Y*66,Y*206),H+Up);Storey(S,T0,T1,EWall::Sheet,L.Skin2==EWall::Sheet?L.Wall2:C(0xdfe6e8),EHole::Window,2,Up*.4,46);Parapet(S,V(T0.X,T0.Y,0),T1,8,0xdfe6e8,L.Rim,0xc6cccd);}
    const double Tall=N==1?292:N==2?330:366;struct FBin{double X,Y0,R,H;};const FBin Bins[]={{128,-134,70,Tall},{-14,-142,62,Tall-54},{-140,-150,52,Tall-128}};
    if(S.Stage>=1)for(int I=0;I<N;++I)Silo(M,S.Floor(Bins[I].X,Y*Bins[I].Y0,4),Bins[I].R,S.Done()?Bins[I].H:FMath::Max(40.,Bins[I].H*S.Grow),L.Trim==White?C(Yellow):L.Trim);
    if(!S.Done())return;
    // Pipes from the silo heads into the hall, and a walkway between two silos.
    {const V Head(128,Y*-134,Bins[0].H+50);const double In=H+(N>1?Up-26:14);{const FSkin Steel0(M,ESurf::Metal);Pipe(M,{Head,Head+V(0,Y*40,26),V(140,Y*20,In+90),V(150,Y*(N>1?90:60),In+30),V(150,Y*(N>1?90:60),In-8)},9,Alu,8);}
     if(N>1){const V B0(-14,Y*-142,Bins[1].H+44);const FSkin Steel0(M,ESurf::Metal);Pipe(M,{B0,B0+V(20,0,40),Head+V(-24,0,20),Head},8,Alu,8);const double Zw=Bins[1].H+12;Soft(M,V(56,Y*-138,Zw),{150,30,5},Steel);for(double E:{-14.,14.})Railing(M,V(-10,Y*-138+E,Zw+2),V(104,Y*-138+E,Zw+2),34,Yellow,3);}}
    {const double Size=N==1?1.05:N==2?1.22:1.38;const V Seat(44,Y*(N>1?108:98),H-8);Plinth(S,Seat,104*Size,150*Size,L.Trim==White?C(Azure):L.Trim);GiantFlour(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-90,0,90*Size),0xfff0cf,.9);}
    RoofGear(S,V(110,FMath::Min(-Y*4,Y*54),H-10),V(X1-12,FMath::Max(-Y*4,Y*54),H-10),3,1);
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);Room(S,V(X0+8,Y*150-39,F+20),V(X0+96,Y*150+39,F+129),0xe9eef0,0xb7bfc3,[&]{Vat(M,V(X0+66,Y*150-12,F+20),17,70);Sack(M,V(X0+22,Y*150,F+84),90,1,Azure);});
    const auto Belt=FlourBelt(S);Conveyor(M,Belt.A,Belt.B,46,Yellow,S.Lift(-120,Y*150));PalletStack(M,S.Floor(-208,Y*150,4),0,3,1,S.Seed);PalletStack(M,S.Floor(-150,Y*214,4),0,2,1,S.Seed+1);
    Canopy(S,V(X0-46,Y*40-58,F+138),V(X0+4,Y*40+58,F+147),L.Trim,L.Rim,6,LampWarm);Bay(S,Y*40,104,-206,X0-16);if(N>1)Forklift(M,S.Floor(-120,Y*40,4),180,Hazard);else {PalletStack(M,S.Floor(-150,Y*30,4),6,2,1,S.Seed+2);}
    if(N>2)Truck(M,S.Floor(-126,-Y*62,4),0,Azure,White,0,2);WheatEar(M,V(X0-2,Y*(-4),F+26),V(X0-3,Y*(-4),F+116),1.9,0xffc53d);
    S.Lamp(V(X0-50,Y*40,120),LampWarm,1);S.Lamp(V(X0-50,Y*150,110),0xfff0d0,.9);S.Vent(V(150,Y*140,H+Up+20),Steam,.7);
}

void CheeseStudio(FSite& S)
{
    // Steel vats behind glass, wheels on wooden shelves, a wedge of cheese as big as a car.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,H=182;const double X0=-14,X1=206,W=N==1?166:188,Up=N>1?122:0;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,0xdcdedb,0xffe3a0,1);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({-Y*(W-132),0,236,140,EHole::Store,0,-Y*(W-60)});Q.Holes[Front].Add({Y*(W-46),52,58,70});Q.Holes[Left].Add({X0+72,30,100,96,EHole::Slide});Q.Holes[Left].Add({X1-52,60,56,56});Q.Holes[Right].Add({X0+72,30,100,96,EHole::Slide});Q.Holes[Right].Add({X1-52,60,56,56});Q.Holes[Back].Add({0,0,72,140,EHole::Door});Raise(S,Q);
    Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:14,L.Wall,L.Rim,0xcfd2cf);
    if(N>1){const V T0(N>2?84:98,-W+10,H),T1(X1,W-10,H+Up);Storey(S,T0,T1,L.Skin2,L.Wall2,EHole::Slide,3,10,92);Parapet(S,V(T0.X,T0.Y,0),T1,12,L.Wall2,L.Rim,0xcfd2cf);}
    if(!S.Done())return;
    const V In(X0+12,FMath::Min(-Y*(W-12),Y*(256-W)),F+1),Out(X0+150,FMath::Max(-Y*(W-12),Y*(256-W)),F+146);
    Room(S,In,Out,0xf6f3e8,0xd9dcd8,[&]
    {
        for(int I=0;I<3;++I)Vat(M,V(X0+74,-Y*(W-128-I*(N==1?48:52)),F+1),25,62);const FFace B=InnerWall(In,Out,Back);{const FSkin Wood0(M,ESurf::Wood);for(int R=0;R<4;++R)PlateOn(M,B,14,Out.Y-In.Y-14,24+R*28,28+R*28,15,Panel);}
        constexpr C Rinds[]={0xffc53d,0xf08a3c,0xfff0c4,0xe8a23a};for(int R=0;R<4;++R)for(int I=0;I<9;++I)if(Noise(R,I,S.Seed)>.16)CheeseWheel(M,B.At(28+I*(Out.Y-In.Y-50)/8.5,28+R*28,8),12.5,14,Rinds[(R+I*3)%4]);Counter(M,V(X0+40,-Y*(W-60)-26,F+1),V(X0+58,-Y*(W-60)+26,F+54),Panel,White);
    });
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);const double Pane0=Fr.Map(-Y*(W-132));Awning(S,Fr.At(Pane0-122,152,2),Fr.At(Pane0+122,152,2),56,24,Yellow,White,11);if(N<2)LightBox(S,Fr,Fr.Map(Y*(W-46)),144,40,30,Yellow,White,18);
    {const double Size=N==1?.98:N==2?1.08:1.28,Z=N>2?H+Up-4:H-10,X=N==1?70:N==2?26:112;const V Seat(X,Y*(N==2?28:0),Z);Plinth(S,Seat+V(12*Size,-4*Size,0),170*Size,226*Size,White);GiantCheese(M,Seat+V(0,-20*Size,14),Size,0);S.Lamp(Seat+V(-90,0,70),0xffdf9a,1);}
    if(N>2){Terrace(S,V(X0+8,-W+10,H-5),V(78,W-10,H-5),1|4|8,L.Frame,3,Yellow,White);StringLights(S,V(X0+12,-W+14,H+92),V(X0+12,W-14,H+92),18,12);for(double E:{-1.,1.})Rod(M,V(X0+12,E*(W-14),H),V(X0+12,E*(W-14),H+94),2.6,Ink,5);}
    if(N>1)RoofGear(S,V(140,-W+24,H+Up-12),V(X1-12,W-24,H+Up-12),5,N>2?1:3);else RoofGear(S,V(146,-W+16,H-14),V(X1-12,W-16,H-14),5,2);
    // Out front: a shelf of ripening wheels, milk cans, somewhere to taste.
    {
        const V R0=S.Floor(-60,Y*(W-34),5);{const FSkin Wood0(M,ESurf::Wood);for(double E:{-52.,52.})Soft(M,R0+V(0,E,52),{36,6,104},Panel);for(int R=0;R<3;++R)Soft(M,R0+V(0,0,16+R*33),{34,104,5},0xe0b478);Soft(M,R0+V(0,0,106),{44,118,6},Yellow,FRotator(6,0,0),2);}
        constexpr C Rinds[]={0xffc53d,0xf08a3c,0xfff0c4};for(int R=0;R<3;++R)for(int I=0;I<4;++I)CheeseWheel(M,R0+V(-2,-36+I*24,19+R*33),11.4,13+I%2*6,Rinds[(R+I)%3]);
    }
    for(int I=0;I<3;++I)MilkCan(M,S.Floor(-84-I%2*30,Y*(W-112-I*26.),5),1.04);TableSet(M,S.Floor(-158,-Y*(W-96),5),15,Panel,Yellow,3,2);CheeseWheel(M,S.Floor(-150,-Y*(W-104),75),10,7,0xffc53d);Parasol(M,S.Floor(-152,-Y*(W-86),5),80,182,Yellow,White);
    ABoard(M,S.Floor(-196,Y*30,5),0,0xf0a01e,18);Planter(M,S.Floor(-216,-Y*30,5),{100,30,28},90,White,Bloom,S.Seed,Yellow);if(N>1)Van(M,S.Floor(-138,Y*(W+2),5),180,White,Yellow,18);else Scooter(M,S.Floor(-160,Y*170,5),8,Yellow,White);
    AirCon(M,SideOf(V(X0,-W,F),V(X1,W,H),Y>0?Right:Left),150,118);S.Lamp(V(X0-56,-Y*(W-132),130),LampWarm,1.3);S.Vent(V(156,-Y*(W-40),H+Up+26),Steam,.8);
}

void ClothStudio(FSite& S)
{
    // Mannequins in the window, machines humming behind them, long dyed cloth drying on the roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=10,H=184;const double X0=-18,X1=206,W=N==1?164:190,Up=N>1?128:0;S.Reach(H+Up);constexpr C Dye[]={Coral,Yellow,Teal,Azure,0xa98be6,0xff9ebb};
    Pavement(S,-243,243,-243,243,Paving,0xffd9d2,1,48);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({0,0,2*W-52,144,EHole::Store,0,Y*20});for(int D:{Left,Right}){Q.Holes[D].Add({X0+76,20,110,110,EHole::Slide});Q.Holes[D].Add({X1-52,62,60,58});}Q.Holes[Back].Add({0,0,72,140,EHole::Door});Q.Holes[Back].Add({-Y*110,60,80,56});Raise(S,Q);
    Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:14,L.Wall,L.Rim,0xcfd2cf);
    if(N>1){const V T0(N>2?66:86,FMath::Min(Y*-(W-8),Y*(N>2?W-8:44)),H),T1(X1,FMath::Max(Y*-(W-8),Y*(N>2?W-8:44)),H+Up);Storey(S,T0,T1,L.Skin2,L.Wall2,EHole::Slide,N>2?4:2,8,100);Parapet(S,V(T0.X,T0.Y,0),T1,12,L.Wall2,L.Rim,0xcfd2cf);}
    if(!S.Done())return;
    const V In(X0+12,-W+10,F+1),Out(X0+158,W-10,F+150);
    Room(S,In,Out,0xfaf4ea,0xd6b48c,[&]
    {
        for(int I=0;I<3;++I)Mannequin(M,V(X0+34,-Y*(W-40-I*46.),F+1),I*9-8,Dye[(I+S.Seed)%6],I%2?C(0x5b7fae):C(White));for(int I=0;I<3;++I)SewingTable(M,V(X0+92,Y*(W-56-I*92.),F+1),0,Dye[(I*2+S.Seed+1)%6]);ClothRail(M,V(X0+128,-Y*(W-80),F+1),0,116,S.Seed);
        const FFace B=InnerWall(In,Out,Back);WallShelf(M,B,B.Map(Y*(W*.4))-80,B.Map(Y*(W*.4))+80,84,2,28,S.Seed,1.5,White);for(int I=0;I<4;++I)Lathe(M,V(X0+60,(I-1.5)*W*.46,F+116),{{14,0,0xfff0c4},{9,10,Coral},{1.5,12,Ink},{1.5,34,Ink}},9);
    });
    Canopy(S,V(X0-42,-W-4,F+148),V(X0+6,W+4,F+157),L.Trim,L.Rim,8,LampWarm);
    {const double Size=N==1?1.24:N==2?1.4:1.56;const V Seat(N>2?116:N>1?22:54,N==2?Y*(W-92):N>2?0:Y*8,N>2?H+Up-10:H-10);Plinth(S,Seat,64*Size,120*Size,White);GiantShirt(M,Seat+V(0,0,16),Size,0,S.Style==1?C(White):C(Coral),S.Style==1?C(Coral):C(White));S.Lamp(Seat+V(-80,0,80),0xffd9d0,.9);}
    // Dyed cloth on a frame.
    {
        const double Z=H+(N>1?-4:-12),X=N>1?34:150,Tall=N==1?92:112,C0=N==1?-W+18:N==2?FMath::Min(-Y*(W-14),Y*34):-W+18,C1=N==1?W-18:N==2?FMath::Max(-Y*(W-14),Y*34):W-18;const FSkin Metal0(M,ESurf::Metal);for(double E:{C0,C1})Rod(M,V(X,E,Z),V(X,E,Z+Tall+8),3,White,5);Rod(M,V(X,C0,Z+Tall+6),V(X,C1,Z+Tall+6),2.4,White,5);
        const FSkin Cloth0(M,ESurf::Cloth);const int Count=FMath::Max(3,int((C1-C0)/54));for(int I=0;I<Count;++I){const double E0=FMath::Lerp(C0,C1,(I+.1)/Count),E1=FMath::Lerp(C0,C1,(I+.9)/Count);const C K=Dye[(I+S.Seed)%6];Flap(M,V(X,E0,Z+Tall+6),V(X,E1,Z+Tall+6),V(X,E1,Z+Tall*.45),V(X,E0,Z+Tall*.45),K,.02,.4);Flap(M,V(X,E0,Z+Tall*.45),V(X,E1,Z+Tall*.45),V(X-6,E1,Z+12),V(X-6,E0,Z+12),Mix(K,White,.18),.4,.8);}
    }
    if(N>2){Terrace(S,V(X0+8,-W+10,H-5),V(20,W-10,H-5),1|4|8,L.Frame,0,Coral,White);}RoofGear(S,V(N>1?140:172,-W+20,(N>1?H+Up-12:H-14)),V(X1-10,W-20,(N>1?H+Up-12:H-14)),7,2);
    ClothRail(M,S.Floor(-98,-Y*(W-54),5),0,130,S.Seed+3);FabricRolls(M,S.Floor(-70,Y*(W-34),5),0,5,S.Seed);Mannequin(M,S.Floor(-150,Y*(W-60),5),16,Yellow,0x5b7fae);{const FSkin Metal0(M,ESurf::Plastic);const V Q0=S.Floor(-150,-Y*(W-170),5);Soft(M,Q0+V(0,0,62),{7,56,118},White,FRotator(-9,0,0),3);const FSkin Clear(M,ESurf::Glass);Soft(M,Q0+V(-4.6,0,62),{2,46,106},0xd5ecf4,FRotator(-9,0,0),1);}
    BenchSeat(M,S.Floor(-190,Y*10,5),0,White,Coral);PotPlant(M,S.Floor(-60,-Y*(W-10),5),1.3,White,Palm,S.Seed);ABoard(M,S.Floor(-204,-Y*(W-60),5),0,Coral,17);if(N>1)Van(M,S.Floor(-138,Y*(W+4),5),180,White,Coral,17);LitterBin(M,S.Floor(-216,Y*90,5),0,Teal);
    S.Lamp(V(X0-60,-Y*70,130),LampWarm,1.2);S.Lamp(V(X0-60,Y*80,130),LampWarm,1);
}

void WoodStudio(FSite& S)
{
    // Workshop with a sawtooth roof. A plank the length of the shop goes through a turning blade.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=-24,X1=204,W=N==1?158:186,H=N==1?172:178,Up=N>2?130:0;S.Reach(H+Up);
    YardFloor(S,-243,243,-243,243,0xb9bdba,ESurf::Concrete);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);const double Gate=-Y*(W-122);Q.Holes[Front].Add({Gate,0,204,136,EHole::Open});Q.Holes[Front].Add({Y*(W-46),0,62,138,EHole::GlassDoor});for(int D:{Left,Right})for(double X:{X0+62,X1-58})Q.Holes[D].Add({X,58,78,58});Q.Holes[Back].Add({0,0,110,136,EHole::Shutter,L.Trim});Raise(S,Q);
    const double Split=82;if(N>2){Storey(S,V(X0+6,-W+8,H),V(Split,W-8,H+Up),L.Skin2,L.Wall2,EHole::Slide,3,8,100);Parapet(S,V(X0+6,-W+8,0),V(Split,W-8,H+Up),12,L.Wall2,L.Rim,0xcfd2cf);}
    else Parapet(S,V(X0,-W,0),V(Split,W,H),10,L.Wall,L.Rim,0xcfd2cf,4);
    Sawtooth(S,V(Split,-W,H-4),V(X1,W,H),2,58,S.Style==2?C(0x596a74):S.Style==4?C(0x47535b):C(0xb9c6cb),L.Frame);
    if(!S.Done())return;
    const V In(X0+14,Gate-101,F+1),Out(X0+150,Gate+101,F+135);
    Room(S,In,Out,0xf0dcbc,0xc4a27a,[&]
    {
        Workbench(M,V(X0+74,Gate-46,F+1),0,S.Seed);Workbench(M,V(X0+74,Gate+58,F+1),4,S.Seed+1);const FFace B=InnerWall(In,Out,Back);Pillow(M,B,16,186,52,122,0,3,1,0xe6c79a);
        constexpr C Tools[]={Coral,Yellow,Azure,Ink,Teal};for(int I=0;I<8;++I){const double A=30+I*20;Pillow(M,B,A-2.6,A+2.6,62,92,3,6,1,Tools[I%5]);Pillow(M,B,A-7,A+7,90,102,3,6,1,I%2?Steel:Alu);}CampChair(M,V(X0+38,Gate+8,F+1),10,Coral);
    });
    {const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);const double Slid=Gate+Y*136;for(int I=0;I<5;++I)Soft(M,V(X0-7,Slid-32+I*16,F+68),{6,15.4,134},Vary(Panel,I,2,S.Seed,.06),FRotator::ZeroRotator,1.4);const FSkin Metal0(M,ESurf::Metal);Rod(M,V(X0-9,Gate-104,F+141),V(X0-9,Gate+104+Y*62,F+141),2.8,Ink,5);}
    // The plank rests on two trestles, the blade itself turns in the motion layer.
    {
        const V Blade=BladeAt(S);const double R=BladeSize(N),Z=Blade.Z-4,Half=N==1?146:N==2?166:176;{const FSkin Shine(M,ESurf::Glow,0,V::RightVector);const double Cut=Blade.Y,Long=Half*2;for(double E:{-1.,1.}){Soft(M,V(Blade.X+E*15.5,0,Z),{25,Long,15},E<0?0xf2c98c:0xe3b272,FRotator::ZeroRotator,2.4);}Soft(M,V(Blade.X,(Cut-R*.7*Y-Half*Y)*.5,Z),{8,FMath::Abs(Cut-R*.7*Y+Half*Y),14},0xe8bb7c,FRotator::ZeroRotator,1);}
        const FSkin Shell(M,ESurf::Plastic);for(double E:{-.72,.8}){const double Yy=E*Half,Foot=N>2?H+Up-8:H-8;for(double X:{-1.,1.}){Rod(M,V(Blade.X+X*8,Yy,Z-10),V(Blade.X+X*30,Yy-16,Foot),4.4,Coral,5);Rod(M,V(Blade.X+X*8,Yy,Z-10),V(Blade.X+X*30,Yy+16,Foot),4.4,Coral,5);}Soft(M,V(Blade.X,Yy,Z-10),{50,12,7},Coral);}
        S.Lamp(Blade+V(-90,0,10),0xffe6bf,.9);
    }
    // Dust extractor at the side.
    {
        const V D=S.Floor(86,-Y*(W+30),4);{const FSkin Steel0(M,ESurf::Metal);for(int I=0;I<4;++I)Rod(M,D+Rad(I*PI*.5+.78,26),D+Rad(I*PI*.5+.78,22,96),2.6,Steel,4);Lathe(M,D,{{17,8,Azure},{19,12,Azure},{19,46,Azure},{15,50,Azure}},12);Lathe(M,D+V(0,0,50),{{8,0,Alu},{26,58,Alu},{27,62,0xd5dde0},{27,112,0xd5dde0},{20,124,Alu},{9,128,Alu},{9,138,Steel},{0,140,Steel}},14);
        Pipe(M,{D+V(0,Y*16,150),D+V(0,Y*30,152),V(86,-Y*(W-18),F+148)},8,0xd5dde0,8);Pipe(M,{D+V(0,0,186),D+V(0,0,206),D+V(28,0,214),D+V(60,Y*8,210)},7,Alu,7);}
    }
    // Yard: stacked planks, a sawhorse, three finished chairs round a crate.
    PlankStack(M,S.Floor(-88,-Y*(W-20),4),84,150,4,S.Seed);PlankStack(M,S.Floor(-190,-Y*(W-60),4),90,118,2,S.Seed+1);for(int I=0;I<3;++I)CampChair(M,S.Floor(-164+I*34,Y*(W-112+I*46.),4),-24+I*22,I==0?Coral:I==1?Teal:Yellow);Carton(M,S.Floor(-176,Y*(W-60),4),{30,30,26},12,0xe0b478);
    if(N>1)Truck(M,S.Floor(-128,Y*(W+10),4),0,Yellow,0xf0dcb4,0,0);ABoard(M,S.Floor(-214,-Y*10,4),0,0xd98f45,22);{const FSkin Bits(M,ESurf::Wood);for(int I=0;I<9;++I)Soft(M,S.Floor(-60+Noise(I,1,S.Seed)*40,Gate+(Noise(I,2,S.Seed)-.5)*150,5),{8,4,2},0xf0d29c,FRotator(0,I*47,0),.8);}
    S.Lamp(V(X0-60,Gate,120),LampWarm,1.3);
}

void SeafoodPlant(FSite& S)
{
    // Two stainless vaults, a striped chimney, jars and tins running out on a belt.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=-28,X1=206,W=N==1?172:196,H=N==1?128:142,Rise=N==1?58:66;S.Reach(H);constexpr C Shine0=0xd3dde1;
    const C Trim=S.Style==1?L.Wall:S.Style==0?C(Teal):S.Style==2?C(Yellow):S.Style==3?C(Panel):C(Clinker);YardFloor(S,-243,243,-243,243,Yard,ESurf::Concrete);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),EWall::Sheet,S.Style==4?C(Clinker):S.Style==3?C(0xe9e4d8):C(0xe3eaec),Trim);if(S.Style==4)Q.Skin=EWall::Brick;Q.Band=22;Q.BandPaint=Trim;Q.Holes[Front].Add({-Y*W*.5,34,W-50,72,EHole::Open});Q.Holes[Front].Add({Y*W*.5,0,104,108,EHole::Shutter,Trim});for(int D:{Left,Right})for(double X:{X0+62,X1-60})Q.Holes[D].Add({X,54,76,42});Q.Holes[Back].Add({-Y*W*.5,0,70,112,EHole::Door,Trim});Raise(S,Q);
    for(double E:{-1.,1.})Vault(S,V(X0,FMath::Min(0.,E*W),H),V(X1,FMath::Max(0.,E*W),H),Rise,Shine0,S.Style==4?C(Clinker):C(0xeef3f4));
    if(N>2){const V T0(96,-54,H+20),T1(X1-8,54,H+Rise+86);FMass Up(T0,T1,EWall::Render,White,Trim);Up.Round=8;Up.Holes[Front].Add({0,Rise+2,92,46});for(int D:{Left,Right})Up.Holes[D].Add({150,Rise+2,60,46});Raise(S,Up);Parapet(S,V(T0.X,T0.Y,0),T1,8,White,Trim,0xcfd6d8,8);}
    if(S.Stage>=1){Chimney(S,V(150,Y*(W-34),H+20),N==1?14:16,S.Done()?(N==1?190:220):40,Trim,1);if(N>1)Chimney(S,V(150,Y*(W-78),H+30),12,S.Done()?166:30,Trim,0);}
    if(!S.Done())return;
    const V In(X0+10,FMath::Min(-Y*24,-Y*(W-26)),F+30),Out(X0+126,FMath::Max(-Y*24,-Y*(W-26)),F+110);
    Room(S,In,Out,0xf4f8f9,0xd3dbde,[&]{for(int I=0;I<2;++I)Vat(M,V(X0+92,-Y*(56+I*62.),F+14),24,56);const FSkin Shell(M,ESurf::Metal);Soft(M,V(X0+44,-Y*W*.5,F+48),{34,W-60,6},Shine0);for(int I=0;I<7;++I){const FSkin Jar(M,ESurf::Plastic);const C Sauce=I%2?0xe0523a:0xf29a3a;Lathe(M,V(X0+44,-Y*(44+I*15.),F+51),{{6,0,Sauce},{6.6,3,Sauce},{6.6,14,Sauce},{5,17,White},{0,18,White}},8);}});
    const auto Belt=FishBelt(S);Conveyor(M,Belt.A,Belt.B,38,Azure,S.Lift(-110,-Y*52));PlasticCrate(M,S.Floor(-214,-Y*52,4),0,Azure,Coral,S.Seed);PlasticCrate(M,S.Floor(-214,-Y*52,32),6,Azure,Coral,S.Seed+1);
    {const double Size=N==1?1.02:N==2?1.16:1.3;const V Seat(X0+44,0,H+Rise*.4);SignPosts(M,Seat+V(0,-70*Size,0),Seat+V(0,70*Size,0),46,Trim);GiantTin(M,Seat+V(34*Size,0,40),Size,0,Coral);S.Lamp(Seat+V(-100,0,60),0xffe0d0,.9);}
    // Steel tanks at the side, crates of fish on ice, the chiller truck.
    if(N>1){const double Yy=-Y*(W+26);Tank(M,S.Floor(60,Yy,46),S.Floor(190,Yy,46),22,Shine0,Azure);}else for(int I=0;I<2;++I)GasBottle(M,S.Floor(170-I*26,-Y*(W+22),4));
    for(int I=0;I<3;++I)PlasticCrate(M,S.Floor(-80,-Y*(W-10-I*2.),4+I*28),I*5-4,I%2?Yellow:Azure,I==2?0xd9eef5:0x9fc4d6,S.Seed+I);PalletStack(M,S.Floor(-120,-Y*(W-40),4),4,2,2,S.Seed);
    Bay(S,Y*W*.5,124,-214,X0-16);if(N>1)Truck(M,S.Floor(-116,Y*W*.5,4),0,Trim,White,2,3);else{Forklift(M,S.Floor(-126,Y*W*.5,4),182,Hazard);PalletStack(M,S.Floor(-190,Y*(W-6),4),0,2,2,S.Seed+2);}
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);DoorLamp(S,Fr,Fr.Map(Y*W*.5),124);LightBox(S,Fr,Fr.Map(Y*W*.5),H+18,60,40,Azure,White,3);Duct(M,TArray<V>{V(60,Y*(W+3),F+40),V(60,Y*(W+16),F+40),V(60,Y*(W+16),H+26),V(60,Y*(W-20),H+46)},10);
    S.Lamp(V(X0-60,Y*W*.5,110),0xfff0d0,1.1);S.Lamp(V(X0-60,-Y*W*.5,100),0xe0f0ff,1);S.Vent(V(40,-Y*W*.5,H+Rise+6),Steam,1);
}

void WorksMoving(FSite& S,double Time)
{
    switch(S.Kind)
    {
    case Mill:{const auto Q=FlourBelt(S);BeltGoods(S.M,Q.A,Q.B,4,Time,Sacks);break;}
    case Cannery:{const auto Q=FishBelt(S);BeltGoods(S.M,Q.A,Q.B,6,Time,Tins);break;}
    case Workshop:SawBlade(S.M,BladeAt(S),BladeSize(S.Level),Time*46.);break;
    default:break;
    }
}
}
