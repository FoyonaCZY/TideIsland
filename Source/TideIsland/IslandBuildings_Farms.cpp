#include "IslandBuildings.h"

// Farms. What grows on the farm, greenhouse, berry and park lots belongs to the plot code, these functions add the buildings.
namespace Tide::Clay::Kit
{
bool Shared(int Kind){return Kind==Farm||Kind==Greenhouse||Kind==Orchard||Kind==Park||Kind==CoconutGrove||Kind==CaneField;}
constexpr C GrowPink=0xff78e4;
struct FBelt {V A,B;};
static FBelt EggBelt(const FSite& S){return {V(-4,S.Side*174,62),V(-150,S.Side*174,62)};}
static int CropOf(const FSite& S){return FMath::Clamp(S.Place.Crop,0,5);}
static C Produce(const FSite& S){const C K=Tide::Goods[CropOf(S)].Shade;return K;}

void CropFarm(FSite& S)
{
    // Barn, silo and drone pad on a concrete yard along the back, crops in front of it.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=28;const double X0=72,X1=230,A=FMath::Min(Y*44,Y*228),B=FMath::Max(Y*44,Y*228),D=(A+B)*.5,Eaves=F+(N==1?98:N==2?116:134),Rise=N==1?62:72;S.Reach(Eaves);
    if(!S.Done())Pad(S,-243,243,-243,243,0x8a6242,ESurf::Soil,8);
    Platform(M,V(FarmYard,-242,-16),V(243,242,F),6,0xc4cbcc,118);
    const C Wall=S.Style==0?C(0xf4f7f6):S.Style==2?C(0x62707a):L.Wall,Roof=S.Style==0?C(Teal):S.Style==1?C(White):S.Style==2?C(0x3f4b55):S.Style==3?C(0x7c9a84):C(0x4b565e),Mark=S.Style==1?C(Coral):S.Style==2?C(Yellow):Roof;
    FMass Q(V(X0,A,F),V(X1,B,Eaves),S.Style<3?EWall::Sheet:L.Skin,Wall,S.Style==0?C(Teal):L.Frame);Q.Round=3;Q.Holes[Front].Add({D,0,122,Eaves-F-8,EHole::Open});for(int Dir:{Left,Right})for(double X:{X0+46,X1-42})Q.Holes[Dir].Add({X,44,48,34});Q.Holes[Back].Add({D,0,66,86,EHole::Door});Raise(S,Q);
    Vault(S,V(X0,A,Eaves),V(X1,B,Eaves),Rise,Roof,Wall);
    const double P0=FMath::Min(Y*38,Y*-46),P1=FMath::Max(Y*38,Y*-46),High=F+(N==1?82:98);{FMass R(V(110,P0,F),V(226,P1,High),EWall::Render,White,L.Frame);R.Round=6;R.Band=18;R.BandPaint=Mark;R.Holes[Front].Add({(P0+P1)*.5,30,56,38});Raise(S,R);Parapet(S,V(110,P0,0),V(226,P1,High),7,White,L.Rim,0xcdd3d4,6);}
    if(S.Stage>=1){Silo(M,V(180,-Y*106,F),44,S.Done()?(N==1?172:N==2?210:246):FMath::Max(30.,172*S.Grow),Mark);if(N>1)Silo(M,V(86,-Y*110,F),34,S.Done()?(N==2?136:172):30,Mark);}
    if(!S.Done())return;
    Room(S,V(X0+8,D-60,F+1),V(X1-22,D+60,Eaves-8),0xd6c9ae,0xa9b0b2,[&]{HayBale(M,V(X1-56,D-34,F+1),0,.9);HayBale(M,V(X1-56,D+22,F+1),0,.9);for(int I=0;I<3;++I)Sack(M,V(X1-86,D+46,F+2+I*15),90,.8,Mark);});
    Tractor(M,V(116,D,F+1),0,S.Style==4||S.Style==1?C(Azure):C(Coral));
    {const FSkin Slab0(M,ESurf::Concrete);const V R0(-18,D+48,2),R1(-18,D-48,2),R2(FarmYard+3,D-48,F),R3(FarmYard+3,D+48,F);Face(M,R0,R1,R2,R3,0xc2c8ca);M.Tri(R1,V(FarmYard+3,D-48,0),R2,0xa3abad);M.Tri(V(FarmYard+3,D+48,0),R0,R3,0xa3abad);}
    for(int I=0;I<3;++I){PlasticCrate(M,V(56,Y*(26-I*36),F),I*4-4,I%2?C(Azure):C(Coral),Produce(S),S.Seed+I);if(I<2)PlasticCrate(M,V(56,Y*(12-I*36),F+27),I*5,I%2?C(Coral):C(Azure),Produce(S),S.Seed+I+4);}
    {const double Size=N==1?.95:N==2?1.12:1.3;const V Seat(164,(P0+P1)*.5,High-6);Plinth(S,Seat,96,84,Mark);GiantCrop(M,Seat+V(0,0,14),Size,0,CropOf(S));S.Lamp(Seat+V(-80,0,70),0xfff0cf,.9);}
    {
        // Drone pad with lights around the rim.
        const V Q0(118,-Y*190,F);const FSkin Shell(M,ESurf::Plastic);Lathe(M,Q0,{{37,0,Ink},{37,5,Ink},{34,7,0x46525b},{0,7,0x46525b}},20);Lathe(M,Q0+V(0,0,.8),{{28,6.6,White},{23,6.6,White}},20);Soft(M,Q0+V(0,0,8),{26,6,1.2},Yellow,FRotator::ZeroRotator,.4);Soft(M,Q0+V(0,0,8),{6,26,1.2},Yellow,FRotator::ZeroRotator,.4);for(int I=0;I<6;++I)S.Blink(Q0+Rad(I*PI/3,37,7),3.6,0x8fe8ff,I/6.);
        Cabinet(M,V(182,-Y*212-21,F),V(218,-Y*212+21,F+62),Front,White,2,9,Teal);
    }
    if(N>2){const FSkin Pole(M,ESurf::Metal);const V Q0(48,Y*234,F);Rod(M,Q0,Q0+V(0,0,196),3,Steel,6);for(double E:{-1.,1.}){Soft(M,Q0+V(-4,E*14,194),{12,22,14},Ink,FRotator(-24,0,0),2);const FSkin Shine(M,ESurf::Glow);Soft(M,Q0+V(-10,E*14,191),{2,18,10},0xf4f8ff,FRotator(-24,0,0),.6);}S.Lamp(Q0+V(-60,0,120),0xf0f4ff,1);}
    S.Lamp(V(X0-50,D,F+70),LampWarm,1.1);
}

void HenHouse(FSite& S)
{
    // Long shed with a straw run in front. Eggs ride out on a belt, a chick looks out of the roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8,W=214;const double X0=4,X1=212,H=N==1?116:N==2?146:172,Rise=N==1?48:54;S.Reach(H);
    Lawn(S,-243,243,-243,243,8);{const FSkin Straw(M,ESurf::Soil);RoundBox(M,S.Floor(-138,-9,-6)-V(92,112,0),S.Floor(-138,-9,3)+V(92,112,0),14,1.4,0xd8bd78,0xe9d191,3);}Footing(S,V(X0,-W,F),V(X1,W,F),5);
    const C Wall=S.Style==0?C(0xf6f4ec):S.Style==2?C(0x6b7780):L.Wall,Trim=S.Style==1?C(White):S.Style==4?C(Ink):S.Style==2?C(Yellow):S.Style==3?C(Panel):C(Coral),Roof=S.Style==4?C(0x4b565e):S.Style==2?C(0x47535c):S.Style==3?C(0x7c9a84):C(0xeef2f3);
    FMass Q(V(X0,-W,F),V(X1,W,H),S.Style<3?EWall::Sheet:L.Skin,Wall,Trim);Q.Gable=Rise;Q.Ridge=1;Q.Band=20;Q.BandPaint=Trim;Q.Holes[Front].Add({Y*174,38,50,40,EHole::Open});Q.Holes[Front].Add({-Y*182,0,48,96,EHole::Door,Trim});for(int I=0;I<3;++I)Q.Holes[Front].Add({-78+I*66.,0,38,42,EHole::Open});
    for(int R=0;R<(N>1?2:1);++R)for(int I=0;I<4;++I)Q.Holes[Front].Add({-108+I*62.,R?H-F-40:62,44,24});for(int D:{Left,Right})for(double X:{X0+58,X1-58})Q.Holes[D].Add({X,48,56,40});for(int I=0;I<3;++I)Q.Holes[Back].Add({-130+I*130.,50,70,34});Raise(S,Q);
    SheetRoof(S,V((X0+X1)*.5,0,H),W*2+20,X1-X0+36,Rise,Roof,Trim==White?C(0xdfe5e7):Trim);
    if(!S.Done())return;
    Room(S,V(X0+8,-106,F+1),V(X0+66,84,F+43),0xf2dca8,0xe2c57c,[&]{const TGuardValue<int> Simple(M.Detail,0);for(int I=0;I<3;++I){const FSpot Hen(M,V(X0+30,-70+I*62.,F+2),160+I*30,.62);M.Animal(V::ZeroVector,0,3,I*1.3);}});
    Room(S,V(X0+8,Y*174-24,F+38),V(X0+60,Y*174+24,F+77),0xe8eef0,0xaab3b7,[&]{});
    // Ramps for the hens, rails around the run, water and feed.
    {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<3;++I){Soft(M,V(X0-20,-78+I*66.,5),{44,30,3},0xe0b478,FRotator(13,0,0),1);for(int J=0;J<4;++J)Soft(M,V(X0-34+J*9,-78+I*66.,3.6+J*2.1),{2,28,3},0xb98a52,FRotator(13,0,0),.6);}}
    auto Run=[&](P Q0,P Q1,int Posts){Railing(M,S.Floor(Q0.X,Q0.Y,2),S.Floor(Q1.X,Q1.Y,2),46,White,Posts);};Run({-232,-122},{-232,-28},2);Run({-232,28},{-232,104},2);Run({-232,-122},{-46,-122},4);Run({-232,104},{-46,104},4);Run({-46,-122},{-12,-122},1);Run({-46,104},{-12,104},1);
    {const FSkin Shell(M,ESurf::Plastic);for(double E:{-1.,1.})Lathe(M,S.Floor(-60,-9+E*92,3),{{15,0,Coral},{16,3,Coral},{11,5,Coral},{11,22,White},{0,30,Coral}},10);}
    // Feed bins at the corner.
    for(int I=0;I<(N>1?2:1);++I)FeedBin(M,S.Floor(-32,-Y*(152+I*58),4),21,(N==1?168:N==2?196:226)-I*22,Trim);
    // Belt, packing table, trays.
    {const auto Belt=EggBelt(S);Conveyor(M,Belt.A,Belt.B,34,Yellow,S.Lift(-80,Y*174));const V T0=S.Floor(-188,Y*176,4);{const FSkin Metal0(M,ESurf::Plastic);Soft(M,T0+V(0,0,52),{62,86,6},White,FRotator::ZeroRotator,2);for(double X:{-25.,25.})for(double E:{-36.,36.})Rod(M,T0+V(X,E,0),T0+V(X,E,50),2.4,Steel,4);}EggTrays(M,T0+V(4,-20,55),0,3);EggTrays(M,T0+V(4,24,55),4,N>1?4:2);Parasol(M,T0+V(14,0,0),70,176,Yellow,White);ABoard(M,S.Floor(-222,Y*128,4),0,Coral,23);}
    // Roof: vents, and the egg on a plinth across the ridge.
    {const FSkin Metal0(M,ESurf::Metal);for(double E:{-150.,150.}){const V Q0((X0+X1)*.5,E,H+Rise);Lathe(M,Q0,{{13,-8,Steel},{13,6,Steel},{17,10,Alu},{20,20,0xdfe6e8},{17,30,Alu},{0,35,Alu}},12);for(int I=0;I<8;++I)Rod(M,Q0+Rad(I*PI/4,17,11),Q0+Rad(I*PI/4+.5,17,30),1.2,Steel,3);}}
    {const double Size=N==1?.92:N==2?1.08:1.26;const V Seat(74,0,H+Rise-6);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(22,-62,H+2),V(134,62,Seat.Z),8,3,White,White);}Plinth(S,Seat,112,124,Trim==White?C(Coral):Trim);GiantEgg(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-86,0,80),0xfff0cf,1);}
    if(N>2){for(double E:{-1.,1.}){const FSpot Tilt(M,V((X0+X1)*.5-62,E*112,H+Rise*.52+4),FRotator(22,0,0));const FSkin Cells(M,ESurf::Solar);Soft(M,V::ZeroVector,{70,92,4},0x24427a,FRotator::ZeroRotator,1);}}
    S.Lamp(V(X0-60,-Y*150,90),LampWarm,.8);S.Lamp(V(X0-40,Y*150,90),LampWarm,.8);
}

void DairyBarn(FSite& S)
{
    // Cows look out of an airy arch hall, milk goes through the white room next door.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=6,X1=214,Eaves=N==1?90:N==2?104:118,Rise=N==1?94:N==2?104:114,A=FMath::Min(Y*-224,Y*84),B=FMath::Max(Y*-224,Y*84),Mid=(A+B)*.5;S.Reach(Eaves);
    const C Trim=S.Style==0?C(Teal):S.Style==1?L.Wall:S.Style==2?C(Yellow):S.Style==3?C(Panel):C(Clinker);
    Lawn(S,-243,243,-243,243,8);Footing(S,V(X0-36,A,F),V(X1,B,F),4);
    FMass Q(V(X0,A,F),V(X1,B,F+50),S.Style==4?EWall::Brick:S.Style==3?EWall::Board:EWall::Concrete,S.Style==4?C(Clinker):S.Style==3?L.Wall:C(0xd6dbdc),Trim);Q.Round=2;Q.Skip=1<<Front;Raise(S,Q);
    if(S.Stage>=1)
    {
        const FSkin Metal0(M,ESurf::Plastic);for(double E:{A+4,B-4})for(int I=0;I<=4;++I){const double X=FMath::Lerp(X0+4,X1-4,I/4.);Rod(M,V(X,E,F+44),V(X,E,Eaves+2),4,Trim,6);}for(double E:{-56.,56.}){const double T=E/((B-A)*.5);Rod(M,V(X0+4,Mid+E,F),V(X0+4,Mid+E,Eaves+Rise*FMath::Sqrt(1-T*T)-3),4,Trim,6);}
        for(double E:{A+2,B-2})Rod(M,V(X0+4,E,F+66),V(X1-4,E,F+66),5.4,0xeaf2f4,7);
    }
    Vault(S,V(X0,A,Eaves),V(X1,B,Eaves),Rise,0xeef3f5,White,true);
    const double C0=FMath::Min(Y*92,Y*226),C1=FMath::Max(Y*92,Y*226),Cm=(C0+C1)*.5,High=N==1?126:N==2?142:148,Loft=N>2?104:0;Footing(S,V(-14,C0,F),V(208,C1,F),4);FMass R(V(-14,C0,F),V(208,C1,High),L.Skin,L.Wall,L.Frame);R.Holes[Front].Add({Cm,0,106,High-F-22,EHole::Store,0,Cm+Y*24});for(int D:{Left,Right})for(double X:{50.,146.})R.Holes[D].Add({X,48,60,44});R.Holes[Back].Add({Cm,0,64,102,EHole::Door});Raise(S,R);Parapet(S,V(-14,C0,0),V(208,C1,High),N>2?5:8,L.Wall,L.Rim,0xcfd5d6);
    if(N>2){Storey(S,V(20,C0+4,High),V(208,C1-4,High+Loft),L.Skin2,L.Wall2,EHole::Slide,1,8,78);Parapet(S,V(20,C0+4,0),V(208,C1-4,High+Loft),8,L.Wall2,L.Rim,0xcfd5d6);}
    if(!S.Done())return;
    // Inside the hall: feed along the front, headlocks, cows, light bars under the arch.
    {const FSkin Slab0(M,ESurf::Concrete);Soft(M,V(X0-18,Mid,F+8),{30,B-A-24,16},0xbcc4c7,FRotator::ZeroRotator,3);}{const FSkin Straw(M,ESurf::Cloth);for(int I=0;I<9;++I)Soft(M,V(X0-18,FMath::Lerp(A+30,B-30,I/8.),F+17),{22,30,12+I%3*3.},I%2?0xd8c86a:0xc3bd5e,FRotator(0,I*23,0),4);}
    Railing(M,V(X0+2,A+10,F),V(X0+2,B-10,F),46,Alu,9);const int Herd=N==1?3:4;for(int I=0;I<Herd;++I){const FSpot Stall(M,V(X0+62,FMath::Lerp(A+48,B-48,double(I)/(Herd-1)),F+1),180,.66);M.Animal(V::ZeroVector,0,I%2,I*.9);}
    {const FSkin Rail0(M,ESurf::Metal);for(int I=0;I<Herd-1;++I){const double E=FMath::Lerp(A+48,B-48,(I+.5)/(Herd-1));Pipe(M,{V(X0+20,E,F),V(X0+20,E,F+48),V(X0+104,E,F+48),V(X0+118,E,F)},2.4,Alu,5);}}
    {const FSkin Shine(M,ESurf::Glow);for(double X:{X0+40,X0+130})Soft(M,V(X,Mid,Eaves+Rise*.62),{7,(B-A)*.6,5},0xfff6e0,FRotator::ZeroRotator,1);}S.Lamp(V(X0+30,Mid,Eaves),0xfff0d6,1.4);
    Room(S,V(-4,Cm-51,F+1),V(96,Cm+51,High-20),0xf2f8f9,0xc9dde2,[&]{for(double E:{-26.,26.})Vat(M,V(66,Cm+E,F+1),20,52);const FSkin Shell(M,ESurf::Plastic);Soft(M,V(26,Cm-Y*30,F+34),{22,26,66},Azure,FRotator::ZeroRotator,3);Pipe(M,{V(26,Cm-Y*30,F+62),V(20,Cm-Y*8,F+70),V(18,Cm+Y*10,F+46)},4,White,6);});
    {const double Size=N==1?1.02:N==2?1.18:1.38;const V Seat(N>2?86:46,Cm,High+Loft-8);Plinth(S,Seat,104*Size,FMath::Min(116.,100*Size),Trim);GiantMilk(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-80,0,90),0xe8f4ff,1);}
    if(N>1)SolarPanel(M,V(178,Cm,High+Loft-8),56,92,0);
    // Cooling tank with cow patches, cans, bales, the paddock.
    {const double Yy=Y*198;const V T0=S.Floor(-192,Yy,46),T1=S.Floor(-78,Yy,46);Tank(M,T0,T1,28,0xf2f6f7,Azure);const FSkin Skin0(M,ESurf::Plastic);for(int I=0;I<7;++I){const double T=.08+I*.14,U=(Noise(I,2,S.Seed)-.5)*2.4;const V Out(0,FMath::Sin(U)*28.4,FMath::Cos(U)*28.4);const FSpot On(M,FMath::Lerp(T0,T1,T)+Out,FRotator(0,0,-FMath::RadiansToDegrees(U)));Lathe(M,V::ZeroVector,{{11+I%3*3.,-2.4,0x2f3440},{8+I%3*3.,.5,0x2f3440},{0,.9,0x2f3440}},9,V(1.25,.8,1));}}
    for(int I=0;I<(N>1?4:3);++I)MilkCan(M,S.Floor(-46-I%2*26,Cm-Y*(40-I*18.),5),1);for(int I=0;I<(N>1?3:2);++I)HayBale(M,S.Floor(I==2?-206:-208,(I==1?-1:1)*(I==2?64:120)-10,3),I*14,.82);
    auto Run=[&](P Q0,P Q1,int Posts){Railing(M,S.Floor(Q0.X,Q0.Y,2),S.Floor(Q1.X,Q1.Y,2),54,White,Posts);};Run({-238,-158},{-238,136},5);Run({-238,-158},{-32,-158},4);Run({-238,136},{-32,136},4);
    {const FSkin Shell(M,ESurf::Plastic);const V W0=S.Floor(-60,-10,3);Loop(M,W0-V(17,46,3),W0+V(17,46,20),12,0,5,Azure,Azure);const FSkin Wet(M,ESurf::Glow);RoundBox(M,W0-V(13,42,2),W0+V(13,42,15),9,1,0x6fd0ea,0x8fe0f2);}
    ABoard(M,S.Floor(-222,Y*158,4),0,Azure,18);S.Lamp(V(-60,Cm,100),LampWarm,1);
}

static void Lavender(Batch& M,V At,double Size,int Seed)
{
    const FSkin Leaf(M,ESurf::Leaf,.35);M.Oval(At+V(0,0,6*Size),V(12,12,8)*Size,0x6f9a62,6,4,.1);for(int I=0;I<7;++I){const double A=I*.9+Seed;const V T=At+Rad(A,(I?6:0)*Size,12*Size),U=At+Rad(A,(I?13:2)*Size,(26+Noise(I,1,Seed)*9)*Size);Worm(M,{{T,1.1*Size,0x7fae6a},{U,1*Size,0x8a7ed0},{U+V(0,0,4)*Size,3.4*Size,0x9a7be6},{U+V(0,0,17)*Size,.3,0xb79af4}},4);}
}
static void HoneyJar(Batch& M,V At,double Size)
{
    {const FSkin Shine(M,ESurf::Glow);Lathe(M,At,{{5*Size,0,0xe07f10},{6*Size,2*Size,0xffab1f},{6*Size,10*Size,0xffc23f}},8);}const FSkin Lid(M,ESurf::Plastic);Lathe(M,At+V(0,0,10*Size),{{6*Size,0,White},{5.4*Size,0,Coral},{5.4*Size,4*Size,Coral},{0,4.4*Size,Coral}},8);
}
void BeeYard(FSite& S)
{
    // Painted hives between rows of lavender, the honey house behind, a van that sells jars.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;const int N=S.Level;constexpr double F=8;const double X0=100,X1=228,A=FMath::Min(Y*0,Y*226),B=FMath::Max(Y*0,Y*226),Mid=(A+B)*.5,H=N==1?134:148,Up=N>2?112:0;S.Reach(H+Up);
    Lawn(S,-243,243,-243,243,8);Footing(S,V(X0,A,F),V(X1,B,F),5);
    FMass Q(V(X0,A,F),V(X1,B,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({Mid,0,170,108,EHole::Store,0,Mid-Y*54});for(int D:{Left,Right})Q.Holes[D].Add({(X0+X1)*.5,52,64,50});Q.Holes[Back].Add({Mid,0,64,108,EHole::Door});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),N>2?5:12,L.Wall,L.Rim,0xcfd2cf);
    if(N>2){const V T0(X0+30,FMath::Min(Y*108,Y*218),H),T1(X1,FMath::Max(Y*108,Y*218),H+Up);Storey(S,T0,T1,L.Skin2,L.Wall2,EHole::Slide,1,8,84);Parapet(S,V(T0.X,T0.Y,0),T1,10,L.Wall2,L.Rim,0xcfd2cf);}
    if(!S.Done())return;
    const V In(X0+10,A+10,F+1),Out(X1-22,B-10,F+116);Room(S,In,Out,0xfff0cc,0xd9b98a,[&]{const FFace W0=InnerWall(In,Out,Back);{const FSkin Wood0(M,ESurf::Wood);for(int R=0;R<3;++R)PlateOn(M,W0,10,196,26+R*30,30+R*30,18,Panel);}for(int R=0;R<3;++R)for(int I=0;I<11;++I)if(Noise(R,I,S.Seed)>.12)HoneyJar(M,W0.At(20+I*16.6,30+R*30,10),1.25);Vat(M,V(X0+58,Mid+Y*76,F+1),19,44);Counter(M,V(X0+30,Mid-28,F+1),V(X0+48,Mid+28,F+52),Panel,White);});
    const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);Awning(S,Fr.At(Fr.Map(Mid)-92,118,2),Fr.At(Fr.Map(Mid)+92,118,2),42,18,Yellow,White,9);
    {const double Size=N==1?.92:N==2?1.1:1.22;const V Seat(X0+62,N>2?Y*52:Mid,H-(N>2?4:10));Plinth(S,Seat,122*Size*.95,124*Size,White);GiantHoney(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-90,0,80),0xffcf70,1.1);}
    if(N>2){Terrace(S,V(X0+8,FMath::Min(Y*108,Y*218),H-5),V(X0+28,FMath::Max(Y*108,Y*218),H-5),1,L.Frame,0,White,White);}
    // Hives in rows with lavender between them.
    constexpr C Pastel[]={0xffd257,0x9fd8ce,0xffb6a6,0xa9cdf0,0xf4f1e6,0xc9b7ec};const int Cols=N==1?2:3;for(int I=0;I<Cols;++I)for(int J=0;J<3;++J){const int Id=I*3+J;BeeHive(M,S.Floor(-92+I*66,-78+J*78,4),(Noise(Id,2,S.Seed)-.5)*16,(N>2?3:2)+(Noise(Id,3,S.Seed)>.6),Pastel[(Id+S.Seed)%6],Noise(Id,4,S.Seed)<.5?C(Alu):C(White));}
    for(int I=0;I<Cols;++I)for(int J=0;J<9;++J){const double Yy=-104+J*26.;Lavender(M,S.Floor(-58+I*66,Yy+(Noise(I,J,S.Seed)-.5)*7,1),.95+Noise(J,I,S.Seed)*.25,S.Seed+I*9+J);}
    for(int J=0;J<7;++J)Lavender(M,S.Floor(-222,Y*(-70+J*28),1),1.1,S.Seed+50+J);
    // Stall and van.
    {const V T0=S.Floor(-150,Y*186,4);{const FSkin Wood0(M,ESurf::Wood);Soft(M,T0+V(0,0,50),{48,96,5},Panel);for(double X:{-18.,18.})for(double E:{-42.,42.})Soft(M,T0+V(X,E,24),{5,5,48},0xb98a52);}for(int I=0;I<9;++I)HoneyJar(M,T0+V(-10+I%2*18,-38+I*9.4,53),1.15);Parasol(M,T0+V(18,0,0),74,178,Yellow,White);}
    if(N>1)Van(M,S.Floor(136,-Y*142,4),0,0xffd257,White,16);else EBike(M,S.Floor(150,-Y*120,4),20,Yellow);ABoard(M,S.Floor(-216,-Y*112,4),0,0xf0a01e,16);
    {const FSkin Slab0(M,ESurf::Concrete);for(int I=0;I<7;++I)Soft(M,S.Floor(-232+I*48,Y*132,2),{34,52,7},Vary(Pale,I,1,S.Seed,.03),FRotator(0,(Noise(I,7,S.Seed)-.5)*8,0),2);}if(N>1)StringLights(S,V(X0-2,A+8,H-8),V(-160,Y*150,150),22,12);if(N>1){const FSkin Wood0(M,ESurf::Wood);Rod(M,S.Floor(-160,Y*150,0),V(-160,Y*150,152),4,Panel,6);}
    S.Lamp(V(X0-50,Mid,90),LampWarm,1.2);
}

void GlassHouse(FSite& S)
{
    // White frame, pink grow lights. Glass is drawn on the far side only, so the beds stay visible from every direction.
    Batch& M=S.M;const double Y=S.Side;const int N=S.Level;constexpr double W=224,X0=-222,X1=222;const double Eaves=N==1?112:N==2?126:140,Rise=N==1?92:N==2?106:118;S.Reach(Eaves);const C Frame=S.Style==2||S.Style==4?C(0x4a565e):C(White);
    if(!S.Done())Pad(S,-243,243,-243,243,0x8a6242,ESurf::Soil,8);{const FSkin Kerb0(M,ESurf::Concrete);Loop(M,V(X0-7,-W-7,-18),V(X1+7,W+7,20),5,0,13,0xdfe4e5,0xeff2f2);}
    constexpr int Arc=10;const int Bays=N==1?5:6;auto At=[&](double X,int I,double Off=0){const double A=I*PI/Arc;return V(X,-FMath::Cos(A)*(W+Off),Eaves+FMath::Sin(A)*(Rise+Off));};auto Px=[&](int B){return FMath::Lerp(X0,X1,double(B)/Bays);};
    {
        const FSkin Metal0(M,ESurf::Plastic);for(int B=0;B<=Bays;++B){const bool End=B==0||B==Bays;if(!S.Done()&&S.Stage==1){for(double E:{-W,W})Rod(M,V(Px(B),E,10),V(Px(B),E,FMath::Max(24.,Eaves*S.Grow)),4.4,Frame,5);continue;}if(S.Stage<2)continue;TArray<V,TInlineAllocator<16>> Rib;Rib.Add(V(Px(B),-W,12));for(int I=0;I<=Arc;++I)Rib.Add(At(Px(B),I));Rib.Add(V(Px(B),W,12));Pipe(M,Rib,End?6:4,Frame,5);}
        if(S.Stage>=2)for(int I:{0,2,5,8,10})Rod(M,At(X0,I),At(X1,I),I==5?4.4:2.8,Frame,4);
    }
    S.Bulk+=V(-120,-120,0);S.Bulk+=V(120,120,Eaves);if(!S.Done())return;
    {
        const FSkin Clear(M,ESurf::Glass);const C Tint=0xbfe4ea;
        for(int B=0;B<Bays;++B)
        {
            const double A=Px(B),D=Px(B+1);for(int I=0;I<Arc;++I)Face(M,At(A,I+1),At(D,I+1),At(D,I),At(A,I),Vary(Tint,B,I,S.Seed,.03));
            Face(M,V(A,-W,Eaves),V(D,-W,Eaves),V(D,-W,18),V(A,-W,18),Tint);Face(M,V(A,W,18),V(D,W,18),V(D,W,Eaves),V(A,W,Eaves),Tint);
        }
        // Gable ends, seen from inside only.
        for(int End=0;End<2;++End){const double X=End?X1:X0;const int Mid=M.Vertex(V(X,0,Eaves),V(End?-1:1,0,0),Tint);for(int I=0;I<=Arc;++I)M.Vertex(At(X,I),V(End?-1:1,0,0),Tint);for(int I=0;I<Arc;++I)if(End)M.TriangleIndex(Mid,Mid+1+I,Mid+2+I);else M.TriangleIndex(Mid,Mid+2+I,Mid+1+I);if(End)Face(M,V(X,W,18),V(X,-W,18),V(X,-W,Eaves),V(X,W,Eaves),Tint);else{Face(M,V(X,-W,18),V(X,-50,18),V(X,-50,Eaves),V(X,-W,Eaves),Tint);Face(M,V(X,50,18),V(X,W,18),V(X,W,Eaves),V(X,50,Eaves),Tint);}}
        // A few streaks of light on the outside say that there is glass at all.
        const FSkin Streak(M,ESurf::Plastic);for(int B=0;B<Bays;++B)for(int J=0;J<2;++J){const double A=FMath::Lerp(Px(B),Px(B+1),.2+J*.16),D=A+(J?4:9);for(int I=2;I<5;++I)Face(M,At(A,I,2),At(D,I,2),At(D,I+1,2),At(A,I+1,2),0xf8fdff);}
    }
    {
        // Street gable: mullions, header, sliding doors standing open.
        const FSkin Metal0(M,ESurf::Plastic);for(double E:{-150.,-50.,50.,150.}){const double T=E/W;Rod(M,V(X0,E,12),V(X0,E,Eaves+Rise*FMath::Sqrt(1-T*T)),3.4,Frame,4);}Rod(M,V(X0,-W,Eaves),V(X0,W,Eaves),4,Frame,5);Soft(M,V(X0-4,0,Eaves-6),{14,214,14},S.Style==1?C(Coral):C(Teal),FRotator::ZeroRotator,3);
        for(double E:{-1.,1.}){for(double Q:{54.,98.})Rod(M,V(X0-7,E*Q,8),V(X0-7,E*Q,Eaves-14),2.8,Frame,4);for(double Z:{10.,(Eaves-14)*.5,Eaves-16})Rod(M,V(X0-7,E*54,Z),V(X0-7,E*98,Z),2.6,Frame,4);}{const FSkin Slab0(M,ESurf::Concrete);Soft(M,V(X0-10,0,4),{28,112,20},Pale);}
    }
    // Grow lights between the beds, racks of lettuce along the back.
    {const FSkin Shine(M,ESurf::Glow);for(int I=0;I<5;++I)Soft(M,V(-10,-136+I*68.,Eaves-6),{372,7,5},GrowPink,FRotator::ZeroRotator,1);}{const FSkin Wire(M,ESurf::Metal);for(int I=0;I<5;++I)for(double X:{-150.,130.})Rod(M,V(X,-136+I*68.,Eaves-4),V(X,-136+I*68.,Eaves+Rise*.55),1,Steel,3);}
    for(int B=0;B<4;++B)
    {
        const double C0=-165+B*110.;{const FSkin Metal0(M,ESurf::Plastic);for(double E:{-48.,48.})Rod(M,V(202,C0+E,10),V(202,C0+E,Eaves-16),2.4,White,4);for(int R=0;R<3;++R)Soft(M,V(204,C0,30+R*30),{26,98,4},White,FRotator::ZeroRotator,1);}
        {const FSkin Shine(M,ESurf::Glow);for(int R=0;R<3;++R)Soft(M,V(194,C0,54+R*30),{3,92,2.4},GrowPink,FRotator::ZeroRotator,.6);}const FSkin Leaf(M,ESurf::Leaf);for(int R=0;R<3;++R)for(int I=0;I<6;++I)M.Oval(V(202,C0-39+I*15.6,37+R*30),V(9,8,7),I%3==1?0xa04a6a:R%2?0x8fd45a:0x6fc05a,6,4,.2);
    }
    {const double Size=N==1?.86:N==2?1.:1.16;const V Seat(X0+26,0,Eaves+Rise+2);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Seat-V(24,46,10),Seat+V(24,46,9),8,3,White,White);}GiantCrop(M,Seat+V(0,0,8),Size,0,CropOf(S));S.Lamp(Seat+V(-70,0,50),0xffe6f6,.8);}
    if(N>1)for(int B=1;B<Bays;B+=2)for(double E:{-1.,1.}){const FSkin Clear(M,ESurf::Plastic);Soft(M,V((Px(B)+Px(B+1))*.5,E*42,Eaves+Rise+7),{Px(1)-Px(0)-10,64,3},0xd9f0f3,FRotator(0,0,E*5),1);Rod(M,V((Px(B)+Px(B+1))*.5,E*66,Eaves+Rise-10),V((Px(B)+Px(B+1))*.5,E*66,Eaves+Rise+5),1.8,Frame,4);}
    if(N>2)
    {
        // Solar strip along the ridge, light in the arches, a little weather station.
        for(int B=1;B<Bays;++B){const FSkin Cells(M,ESurf::Solar);for(double E:{-1.,1.}){const double A=Px(B)+5,D=Px(B+1)-5,Z=Eaves+Rise+8;if(E<0)Face(M,V(A,-82,Z-22),V(D,-82,Z-22),V(D,-8,Z),V(A,-8,Z),0x24427a);else Face(M,V(A,8,Z),V(D,8,Z),V(D,82,Z-22),V(A,82,Z-22),0x24427a);}}
        for(int B:{0,2,4,6}){TArray<V,TInlineAllocator<16>> Led;for(int I=0;I<=Arc;++I)Led.Add(At(Px(B),I,-7));Neon(M,Led,2,GrowPink);}const V Q0(206,-Y*206,Eaves+30);const FSkin Metal0(M,ESurf::Plastic);Rod(M,Q0,Q0+V(0,0,130),2.6,White,5);for(int I=0;I<3;++I){const V T=Q0+V(0,0,126)+Rad(I*2.094,17);Rod(M,Q0+V(0,0,126),T,1.4,Steel,3);Ball(M,T,V(5),Coral,7,4);}Soft(M,Q0+V(-8,0,96),{4,26,18},0x24427a,FRotator(-30,0,0),1);
    }
    {const FSkin Shell(M,ESurf::Plastic);const V Q0=S.Floor(-204,Y*150,6);RoundBox(M,Q0-V(12,24,8),Q0+V(12,24,80),4,3,White,White);const FSkin Shine(M,ESurf::Glow);Soft(M,Q0+V(-12.6,0,58),{1.6,34,24},0x7fe6c8,FRotator::ZeroRotator,.4);for(int I=0;I<3;++I)Soft(M,Q0+V(-13.4,-10+I*10,54+I*3),{1.4,6,8+I*5.},0x2f9f8a,FRotator::ZeroRotator,.2);}
    S.Gift(S.Floor(-150,-Y*212,8));S.Lamp(V(-70,-100,86),0xff9aec,1.2);S.Lamp(V(-70,100,86),0xff9aec,1.2);S.Lamp(V(110,0,86),0xff9aec,1);
}

void BerryFarm(FSite& S)
{
    // A white net house over the rows and a hut where people hand back their full buckets.
    Batch& M=S.M;const FLook& L=S.Look;const int N=S.Level;constexpr double F=18,X0=106,X1=238,A=110,B=240;const double H=N==1?126:138,Up=N>2?110:0;S.Reach(H+Up);constexpr C BerryBlue=0x4a6fd6;
    if(!S.Done())Lawn(S,-243,243,-243,243,8);Footing(S,V(X0-34,A,F),V(X1,B,F),3);
    FMass Q(V(X0,A,F),V(X1,B,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({(A+B)*.5,42,96,58,EHole::Open});Q.Holes[Left].Add({X1-46,0,58,96,EHole::Door,BerryBlue});Q.Holes[Back].Add({(A+B)*.5,46,56,44});Raise(S,Q);Parapet(S,V(X0,A,0),V(X1,B,H),N>2?5:10,L.Wall,L.Rim,0xcfd2cf,6);
    if(N>2){Storey(S,V(X0+26,A+4,H),V(X1,B-4,H+Up),L.Skin2,L.Wall2,EHole::Slide,1,8,82);Parapet(S,V(X0+26,A+4,0),V(X1,B-4,H+Up),10,L.Wall2,L.Rim,0xcfd2cf,6);}
    if(!S.Done())return;
    // Two hooped bays, the second one stops at the hut. Netting is drawn on the far side only.
    const double Eaves=N==1?96:108,Rise=N==1?66:74;constexpr int Arc=8;
    for(int Bay0=0;Bay0<2;++Bay0)
    {
        const double C0=Bay0?106:-106,W=104,E0=-214,E1=Bay0?86:214;const int Hoops=Bay0?3:4;auto At=[&](double X,int I){const double T=I*PI/Arc;return V(X,C0-FMath::Cos(T)*W,Eaves+FMath::Sin(T)*Rise);};auto Px=[&](int I){return FMath::Lerp(E0,E1,double(I)/Hoops);};
        {const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<=Hoops;++I){TArray<V,TInlineAllocator<12>> Rib;Rib.Add(V(Px(I),C0-W,-4));for(int J=0;J<=Arc;++J)Rib.Add(At(Px(I),J));Rib.Add(V(Px(I),C0+W,-4));Pipe(M,Rib,3.2,White,5);}for(int J:{0,2,4,6,8})Rod(M,At(E0,J),At(E1,J),J==4?2.6:1.6,White,3);}
        const FSkin Net(M,ESurf::Cloth);const C Mesh=0xe6f0f4;for(int I=0;I<Hoops;++I)for(int J=0;J<Arc;++J)Face(M,At(Px(I),J+1),At(Px(I+1),J+1),At(Px(I+1),J),At(Px(I),J),Mesh);
        {const int Mid=M.Vertex(V(E1,C0,Eaves),-V::ForwardVector,Mesh);for(int J=0;J<=Arc;++J)M.Vertex(At(E1,J),-V::ForwardVector,Mesh);for(int J=0;J<Arc;++J)M.TriangleIndex(Mid,Mid+1+J,Mid+2+J);}
    }
    Room(S,V(X0+8,A+10,F+42),V(X0+70,B-10,H-14),0xeef3fa,0xd9c3a0,[&]{const FFace W0=InnerWall(V(X0+8,A+10,F+42),V(X0+70,B-10,H-14),Back);for(int R=0;R<2;++R){PlateOn(M,W0,6,104,8+R*24,11+R*24,14,Panel);for(int I=0;I<7;++I)if(Noise(R,I,S.Seed)>.15)Soft(M,W0.At(14+I*14,17+R*24,7),{10,11,9},I%3==1?C(White):C(BerryBlue),FRotator::ZeroRotator,2.4);}});
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(X0-22,(A+B)*.5-56,F+36),V(X0+6,(A+B)*.5+56,F+43),6,2,White,White);}const FFace Fr=SideOf(V(X0,A,F),V(X1,B,H),Front);Awning(S,Fr.At(8,106,2),Fr.At(122,106,2),40,16,0x6f8fe6,White,7);
    {const double Size=N==1?.76:N==2?.9:1.02;const V Seat(N>2?186:172,(A+B)*.5,H+Up-8);Plinth(S,Seat,100,118,White);GiantBerries(M,Seat+V(0,0,14),Size,0);S.Lamp(Seat+V(-80,0,70),0xcfdcff,.9);}
    // Full crates, buckets in the aisles, a board at the street.
    for(int I=0;I<3;++I)PlasticCrate(M,V(X0-48,A+24+I*36,F-6),I*4-4,I%2?C(White):C(Teal),BerryBlue,S.Seed+I);for(int I=0;I<5;++I){const V Q0=S.Floor(-190+I*74,I%2?-2:-106,3);Bucket(M,Q0,I%2?C(Teal):C(Yellow),.95);const FSkin Leaf(M,ESurf::Plastic);M.Oval(Q0+V(0,0,21),V(9,9,4),BerryBlue,7,4,.2);}
    ABoard(M,S.Floor(-228,106,3),0,BerryBlue,25);if(N>1){BenchSeat(M,S.Floor(-226,0,3),0,White,BerryBlue);StringLights(S,V(X0-4,A+6,H-6),V(-214,-2,Eaves+4),26,18);}S.Lamp(V(X0-50,(A+B)*.5,F+76),LampWarm,1.1);
}

constexpr double SwingX=-152,SwingY=152,SwingHigh=134;
void PlayCorner(FSite& S)
{
    // The park itself is planted and paved by the plot code. This adds swings on a soft mat.
    if(!S.Done()){Lawn(S,-243,243,-243,243,8);S.Bulk+=V(-80,-80,0);S.Bulk+=V(80,80,70);return;}
    Batch& M=S.M;const V O=S.Floor(SwingX,SwingY,0);{const FSkin Mat0(M,ESurf::Asphalt);RoundBox(M,O-V(76,80,8),O+V(76,80,4),44,1.4,0x35b3a4,0x4fc6b6,5);RoundBox(M,O+V(-40,-44,0),O+V(40,44,5),30,.6,0xffd982,0xffd982,4);}
    const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.}){for(double X:{-1.,1.})Rod(M,O+V(X*44,E*70,0),O+V(0,E*62,SwingHigh),4.4,Coral,6);Rod(M,O+V(-26,E*66.6,SwingHigh*.42),O+V(26,E*66.6,SwingHigh*.42),2.8,Coral,5);}Rod(M,O+V(0,-66,SwingHigh),O+V(0,66,SwingHigh),4.6,Yellow,7);
    if(S.Level>1)
    {
        // Spring duck.
        const V D=S.Floor(-88,214,0);for(int I=0;I<5;++I)Lathe(M,D+V(0,0,4+I*4),{{8,0,Steel},{9.5,2,Alu},{8,4,Steel}},9);M.Oval(D+V(0,0,36),V(24,14,14),Yellow,10,6);M.Oval(D+V(-18,0,56),V(12,11,11),Yellow,9,6);Worm(M,{{D+V(-28,0,55),4.4,0xff8f2e},{D+V(-37,0,53),.4,0xff8f2e}},6,V(1,1.6,.8));for(double E:{-1.,1.})Spark(M,D+V(-26,E*6.5,60),2,Ink);Rod(M,D+V(-10,-16,52),D+V(-10,16,52),2,Coral,5);
    }
    if(S.Level>2)StringLights(S,S.Floor(-96,86,206),O+V(0,66,SwingHigh+6),22,11);
}

void FarmsMoving(FSite& S,double Time)
{
    Batch& M=S.M;const bool Live=Time>0;
    switch(S.Kind)
    {
    case Coop:{const auto Q=EggBelt(S);BeltGoods(M,Q.A+V(0,0,1),Q.B+V(0,0,1),9,Time,Eggs);break;}
    case Farm:for(int I=0;I<FMath::Min(2,S.Level);++I)
    {
        // Drones fly slow loops over the beds and water as they go. Without power the first one waits on its pad.
        if(!Live){if(!I)Drone(M,V(118,-S.Side*190,58),0,0,White);break;}
        const double T=Time*.24+I*3.3;const V At(-90+FMath::Sin(T)*74,FMath::Sin(T*.62+I)*162,196+FMath::Sin(T*2.3)*10+I*34);const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(T*.62+I)*162*.62,FMath::Cos(T)*74))+180;Drone(M,At,Yaw,Time+I,I?C(Coral):C(White));
        const FSkin Wet(M,ESurf::Glow);for(int J=0;J<7;++J){const double P0=FMath::Frac(Time*1.3+J/7.);Spark(M,At+Rad(J*2.4,5+P0*20,-20-P0*96),2.2*(1-P0*.4),0x9fe4ff);}
    }break;
    case Greenhouse:
    {
        // Watering boom on its rail.
        const double Eaves=S.Level==1?112:S.Level==2?126:140,X=Live?FMath::Sin(Time*.22)*168:-176;{const FSkin Metal0(M,ESurf::Plastic);Soft(M,V(X,0,Eaves-24),{12,430,8},White,FRotator::ZeroRotator,2);for(double E:{-1.,1.})Soft(M,V(X,E*212,Eaves-16),{30,12,18},Yellow,FRotator::ZeroRotator,2);for(int I=0;I<8;++I)Rod(M,V(X,-189+I*54.,Eaves-40),V(X,-189+I*54.,Eaves-27),2,Azure,4);}
        if(Live){const FSkin Wet(M,ESurf::Glow);for(int I=0;I<16;++I){const double P0=FMath::Frac(Time*1.5+I*.37);Spark(M,V(X+(Noise(I,1,3)-.5)*22*P0,-189+I%8*54.+(I/8-.5)*20*P0,Eaves-42-P0*46),2,0xa9e8ff);}}
        break;
    }
    case Park:
    {
        const V O(SwingX,SwingY,SwingHigh);for(double E:{-1.,1.}){const double A=Live?FMath::Sin(Time*(1.5+E*.12)+E)*.42:0;const V Seat=O+V(FMath::Sin(A)*96,E*30,-FMath::Cos(A)*96);{const FSkin Wire(M,ESurf::Metal);for(double Q:{-13.,13.})Rod(M,O+V(0,E*30+Q,0),Seat+V(0,Q,0),1.1,Steel,3);}const FSkin Shell(M,ESurf::Plastic);Soft(M,Seat,{16,32,4},E>0?C(Azure):C(Teal),FRotator(FMath::RadiansToDegrees(A),0,0),1.4);}
        break;
    }
    default:break;
    }
}
}
