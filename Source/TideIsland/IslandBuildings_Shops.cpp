#include "IslandBuildings.h"

// The shops. The game lives on them, so each one has to be read from the normal camera by its sign and its shape alone.
namespace Tide::Clay::Kit
{
static constexpr C WarmWhite=0xfdf3e3;

// Low plinth that carries a roof sign, with a glowing edge.
static void SignBase(FSite& S,V Lo,V Hi,C K)
{
    Batch& M=S.M;const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,Hi,10,2.5,K,Shade(K,1.04));
    // A tray for its top, bolts through a flange, and two small floodlights on arms that shine on the figure after dark.
    Band(M,V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,0),10,{P(-7,.2),P(-6.4,1.8),P(-3.4,1.8),P(-2.8,.2)},Shade(K,.88));Band(M,V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,0),10,{P(-1,2.6),P(4,2),P(4,0)},Shade(K,.8));
    for(double E:{.12,.88})
    {
        const V Q(Lo.X-3,FMath::Lerp(Lo.Y,Hi.Y,E),Hi.Z-6);{const FSkin Metal0(M,ESurf::Metal);Pipe(M,{Q,Q+V(-9,0,1),Q+V(-12,0,5)},1.5,Steel,5);}const FSpot Head(M,Q+V(-12,0,8),FRotator(38,0,0));Soft(M,V(0,0,0),{8,15,10},Ink,FRotator::ZeroRotator,1.6);const FSkin Lamp0(M,ESurf::Glow);Soft(M,V(4.2,0,0),{1,12,7},0xfff0cf,FRotator::ZeroRotator,.4);
    }
    const FSkin Shine(S.M,ESurf::Glow);Loop(S.M,V(Lo.X,Lo.Y,Lo.Z+3),V(Hi.X,Hi.Y,Lo.Z+7),10,1.4,1,LampWarm,LampWarm);
}
static void Totem(FSite& S,V At,double High,C A,C B,C D,int Icon)
{
    Batch& M=S.M;const FSpot Spot(M,At);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,4),{44,84,10},Concrete);RoundBox(M,V(-13,-32,8),V(13,32,High),5,3,Ink,Ink);}
    const FFace F=SideOf(V(-13,-32,8),V(13,32,High),Front),G=SideOf(V(-13,-32,8),V(13,32,High),Back);const FSkin Shine(M,ESurf::Glow);const double H=High-14;
    for(const FFace& Q:{F,G}){Pillow(M,Q,5,59,H-58,H,0,2,2,D);SignIcon(M,Q,32,H-29,2.6,46,Icon,White);Pillow(M,Q,5,59,H*.5-8,H-64,0,2,2,A);Pillow(M,Q,5,59,14,H*.5-14,0,2,2,B);}if(Notes)Notes->Aloft.Add({Spot.From,M.Pos.Num()});
    S.Lamp(V(-30,0,High-40),D,.5);
}

void ConvenienceStore(FSite& S)
{
    // A glass box with a striped light band. Machines hum on one side, the freezer stands outside.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Milk=0xeef2ef;
    // Three chains, so two stores in one street need not be the same brand.
    struct FBrand {C Main,Second,Basket;};static constexpr FBrand Brands[]={{0x1fa66a,0xff8a3d,Coral},{0x2f74d8,0xffc53d,0x3f8ff0},{0xe84d4d,0x17b3a2,0xffb52e}};const auto& Brand=Brands[S.Brand(3)];const C Leaf=Brand.Main,Orange=Brand.Second;
    const int N=S.Level;const double X0=-58,X1=N>1?214:200,W=196,F=6,H=202;
    const double Up=N==1?0:N==2?138:146;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,Paving,LineYellow,4);Footing(S,V(X0,-W,F),V(X1,W,F),7);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);
    Q.Holes[Front].Add({-Y*52,0,276,142,EHole::Store,0,-Y*40});
    Q.Holes[Y>0?Left:Right].Add({X0+66,0,104,142,EHole::Store});
    Q.Holes[Y>0?Right:Left].Add({X1-60,62,64,58});Q.Holes[Back].Add({Y*70,0,72,152,EHole::Door,Shade(L.Frame,1.05)});Q.Holes[Back].Add({-Y*70,84,92,44});
    Raise(S,Q);
    Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:20,L.Wall,L.Rim,0xc9cfd1);
    if(N>1)
    {
        const double A=N==2?64:18;
        Storey(S,V(A,-W,H),V(X1,W,H+Up),L.Skin2,L.Wall2,EHole::Window,4,46,66);Parapet(S,V(A,-W,0),V(X1,W,H+Up),18,L.Wall2,L.Rim,0xc9cfd1);
    }
    if(!S.Done())return;
    const V In(X0+12,-W+9,F+1),Out(X1-62,W-9,150);
    Room(S,In,Out,WarmWhite,0xe7e3da,[&]
    {
        ChillerWall(M,InnerWall(In,Out,Back),14,W*2-120,4,118,S.Seed);
        for(int I=0;I<2;++I)Gondola(M,V(X0+76+I*50,-Y*92,F+1),0,150,3,S.Seed+I*5);
        Counter(M,V(X0+40,FMath::Min(Y*52,Y*150),F+1),V(X0+74,FMath::Max(Y*52,Y*150),F+62),Leaf,White);Register(M,V(X0+58,Y*84,F+62),0);
        WallShelf(M,InnerWall(In,Out,Y>0?Right:Left),8,150,40,3,30,S.Seed+9);
        for(int I=0;I<3;++I)Soft(M,V(X0+50+I*38,-Y*30,148),{10,290,3},0xffffff,FRotator::ZeroRotator,1);
    });
    Fascia(S,V(X0,-W,152),V(X1,W,194),13,{Leaf,Milk,Orange},9);
    {const FSkin Shine(M,ESurf::Glow);Loop(M,V(X0,-W,147),V(X1,W,151),9,12,4,LampWarm,LampWarm);}
    const double Top=H+Up;
    if(N==1){SignBase(S,V(X0+6,-Y*66-104,Top-16),V(X0+130,-Y*66+104,Top+6),Leaf);GiantBasket(M,V(X0+68,-Y*66,Top+6),1.2,0,Brand.Basket);}
    else {SignBase(S,V(N==2?70:26,-Y*60-120,Top-12),V(N==2?206:176,-Y*60+120,Top+8),Leaf);GiantBasket(M,V(N==2?138:100,-Y*60,Top+8),N==2?1.35:1.6,0,Brand.Basket);}
    RoofGear(S,V(N>1?90:100,Y>0?66:-W+16,Top-18),V(X1-14,Y>0?W-16:-66,Top-18),3,N+1);
    if(N>1)Terrace(S,V(X0+8,-W+8,H-5),V((N==2?64:18)-4,W-8,H-5),1|4|8,L.Frame,3,Leaf,White);
    // Outside.
    VendingMachine(M,S.Floor(X0-34,Y*170,5),0,Coral,S.Seed);VendingMachine(M,S.Floor(X0-34,Y*100,5),0,Azure,S.Seed+3);
    IceFreezer(M,S.Floor(X0-52,-Y*146,5),0,Azure);Parasol(M,S.Floor(X0-98,-Y*192,5),66,166,Orange,White);
    LitterBin(M,S.Floor(X0-34,Y*46,5),0,Leaf);SortBins(M,S.Floor(150,-Y*222,5),-90*Y,3);
    Scooter(M,S.Floor(-172,Y*170,5),58*Y,Yellow,Yellow);ABoard(M,S.Floor(-150,-Y*24,5),0,Orange,13);
    for(int I=0;I<3;++I)PlasticCrate(M,S.Floor(X0+22,-Y*218,5+I*27),4,I%2?Azure:Coral,I==2?0x59b85a:0,S.Seed+I);
    PlasticCrate(M,S.Floor(X0+72,-Y*218,5),-3,Orange,Yellow,S.Seed+4);
    if(N>1){TableSet(M,S.Floor(-172,-Y*112,5),20,White,Leaf,2);BenchSeat(M,S.Floor(-150,Y*88,5),0,Panel);}
    if(N>2)Totem(S,S.Floor(-216,-Y*206,4),250,Leaf,Orange,Azure,1);
    for(int I=0;I<N+1;++I)Bollard(M,S.Floor(-232,-Y*(150-I*62.),5));
    AirCon(M,SideOf(V(X0,-W,F),V(X1,W,H),Y>0?Right:Left),Y>0?70:190,70);if(S.Odds(5,.5))Cat(M,V(X1-40,Y*(W+17),F+114),90*Y,0xe6a04c,true);
    S.Lamp(V(X0-60,-Y*60,120),0xfff0cf,1.3);S.Lamp(V(X0-60,Y*130,100),0xcfeaff,.8);if(N>1)S.Lamp(V(20,0,H+100),LampWarm,.8);
}

void TeaShop(FSite& S)
{
    // A rounded kiosk under a cup as tall as itself. You order at the window and the queue has a rail.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Cream=0xfff1df;
    struct FBrand {C Main,Second;};static constexpr FBrand Brands[]={{0xff9ebb,0xa98be6},{0x58cdb0,0xffc94a},{0xff9660,0x8a5a44}};const auto& Brand=Brands[S.Brand(3)];const C Pink=Brand.Main,Taro=Brand.Second;
    S.Trace=Pink;
    const int N=S.Level;const double X0=-24,X1=186,W0=-128,W1=N>1?206:128,F=6,H=190,Up=N>2?140:0;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,0xe9e4ea,Mix(Pink,White,.5),1);
    const V Lo(X0,FMath::Min(Y*W0,Y*W1),F),Hi(X1,FMath::Max(Y*W0,Y*W1),H);Footing(S,Lo,Hi,8,0xe3d9e6);
    const bool Flat=L.Skin==EWall::Render;const C Body=S.Style==0?Mix(Taro,White,.84):L.Wall;
    FMass Q(Lo,Hi,L.Skin,Body,L.Frame);Q.Round=30;Q.Band=Flat?46:0;Q.BandPaint=Taro;
    Q.Holes[Front].Add({-Y*34,64,144,84,EHole::Open});Q.Holes[Front].Add({Y*68,0,52,154,EHole::Door,Taro});
    if(N>1)Q.Holes[Front].Add({Y*162,8,72,140,EHole::Slide});
    Q.Holes[Y>0?Left:Right].Add({X0+112,70,96,66});Q.Holes[Y>0?Right:Left].Add({X0+112,N>1?8.:70.,96,N>1?140.:66.,N>1?EHole::Slide:EHole::Window});Q.Holes[Back].Add({Y*60,0,68,150,EHole::Door,Taro});
    Raise(S,Q);Parapet(S,V(Lo.X,Lo.Y,0),Hi,14,Body,Pink,0xd9d3dd,30);
    if(N>2){const V A(60,FMath::Min(-Y*110,Y*60),H),B(X1,FMath::Max(-Y*110,Y*60),H+Up);FMass T(A,B,L.Skin2,L.Wall2,L.Frame);T.Round=26;T.Holes[Front].Add({-Y*25,8,130,108,EHole::Slide});T.Holes[Left].Add({122,40,80,66});T.Holes[Right].Add({122,40,80,66});Raise(S,T);Parapet(S,V(A.X,A.Y,0),B,14,L.Wall2,Pink,0xd9d3dd,26);}
    if(!S.Done())return;
    const V In(X0+4,FMath::Min(-Y*112,Y*50),F+44),Out(X1-60,FMath::Max(-Y*112,Y*50),160);
    Room(S,In,Out,0xffe3ec,0xefe6ee,[&]
    {
        const FFace B=InnerWall(In,Out,Back);WallShelf(M,B,8,154,56,2,30,S.Seed,1.1,White);
        Counter(M,V(X0+14,In.Y+4,F+44),V(X0+34,Out.Y-4,F+60),Taro,White);CoffeeMachine(M,V(X0+96,-Y*78,F+62),0);
        Counter(M,V(X0+84,In.Y+4,F+44),V(X0+116,Out.Y-4,F+62),White,Pale);Register(M,V(X0+24,Y*22,F+60),180);
        for(int I=0;I<4;++I)Lathe(M,V(X0+26,-Y*(86-I*20.),F+60),{{5,0,Cream},{7,17,I%2?Pink:0xd9a46c},{7,17,White},{0,19,White}},7);
        for(int I=0;I<3;++I)Ball(M,V(X0+46,-Y*(84-I*52.),150),V(11,11,9),0xffffff,8,5);
    });
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(X0-26,-Y*30-86,F+55),V(X0+8,-Y*30+86,F+63),8,2.4,White,White);}
    const FFace Fr=SideOf(Lo,Hi,Front);const double Mid=Fr.Map(-Y*30);
    Awning(S,Fr.At(Mid-88,152,2),Fr.At(Mid+88,152,2),46,22,Pink,White,9);
    for(int I=0;I<3;++I)LightBox(S,Fr,Mid-54+I*54,170,46,26,I==1?Pink:Taro,White,1);
    {const FSkin Shine(M,ESurf::Glow);Loop(M,V(Lo.X,Lo.Y,H-20),V(Hi.X,Hi.Y,H-15),30,2.2,1,Pink,Pink);}
    // The cup.
    const double Top=H+Up,Size=N==1?1.12:N==2?1.28:1.42;const V Seat(N>2?120:62,-Y*(N>2?25:34),Top-14);
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,Seat,{{0,0,White},{74*Size*.8,0,White},{74*Size*.8,18,White},{70*Size*.8,22,Pale},{0,22,Pale}},18);}
    {const FSkin Shine(M,ESurf::Glow);Lathe(M,Seat+V(0,0,8),{{74*Size*.8,0,Pink},{74*Size*.8+3,2,Pink},{74*Size*.8+3,6,Pink},{74*Size*.8,8,Pink}},18);}
    GiantTea(M,Seat+V(0,0,21),Size,0,Pink,Taro);
    for(int I=0;I<10;++I)S.Blink(Seat+Rad(I*PI*.2,74*Size*.8+2,27),4.2,I%2?0xfff3c0:0xffc0d6,I*.1);
    RoofGear(S,V(122,Y>0?46:-122,H-13),V(X1-12,Y>0?122:-46,H-13),4,1);
    if(N>1)Terrace(S,V(X0+12,FMath::Min(Y*70,Y*(W1-12)),H-13),V(X1-14,FMath::Max(Y*70,Y*(W1-12)),H-13),15,White,2,Pink,White);
    // Queue and high tables.
    // In at the side of the door, up to the till, and the cup is handed over next to the door again.
    {const V Lane[3]={S.Floor(-86,-Y*62,5),S.Floor(-86,-Y*11,5),S.Floor(-86,Y*40,5)};QueueRail(M,MakeArrayView(Lane,3),Taro);const V Back0[4]={S.Floor(-142,Y*40,5),S.Floor(-142,-Y*27,5),S.Floor(-142,-Y*94,5),S.Floor(-86,-Y*94,5)};QueueRail(M,MakeArrayView(Back0,4),Taro);}
    for(int I=0;I<(N>1?3:2);++I){const V At=S.Floor(-172+I*(N>1?26:42),Y*(110+I*(N>1?56.:78.)),5);HighTable(M,At,White);BarStool(M,At+V(-34,8,0),Pink);BarStool(M,At+V(20,Y*32,0),Taro);}
    if(N>1)Parasol(M,S.Floor(-150,Y*150,5),84,196,Pink,White);
    ABoard(M,S.Floor(-196,-Y*150,5),0,Taro,1);LitterBin(M,S.Floor(-60,Y*132,5),0,Pink);Planter(M,S.Floor(X0-22,Y*(N>1?122:150),5),{44,26,30},90,White,Bloom,S.Seed,Pink);
    Planter(M,S.Floor(70,-Y*164,5),{150,32,34},0,White,Bloom,S.Seed+1,Taro);Scooter(M,S.Floor(-208,-Y*172,5),82*Y,Teal,Teal);if(N<2)EBike(M,S.Floor(60,Y*196,5),8,Pink);
    if(N>2){Totem(S,S.Floor(-216,Y*36,4),220,Pink,Taro,Taro,1);StringLights(S,V(X0+16,Y*(W1-14),H+140),V(60,-Y*20,H+Up+10),18,8,0xffc9dc);}
    S.Lamp(V(X0-50,-Y*30,140),0xffc4dc,1.2);S.Lamp(Seat+V(-40,0,120),0xffd0b0,1);
}

void BakeryShop(FSite& S)
{
    // Bread in the whole window, a croissant on the roof, a steel flue from the oven.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Butter=0xffd76a,Toast=0xe39a3f;static constexpr C Stripes0[]={Yellow,Coral,Teal};const C Stripe=Stripes0[S.Brand(3)];
    const int N=S.Level;const double X0=-46,X1=204,W=182,F=6,H=198,Up=N==1?0:N==2?136:142;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,Paving,0xe9d3ab,1);Footing(S,V(X0,-W,F),V(X1,W,F),7);
    const C Body=S.Style==0?0xfff7e6:L.Wall;
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,Body,L.Frame);Q.Holes[Front].Add({-Y*38,0,270,140,EHole::Store,0,Y*44});
    Q.Holes[Front].Add({Y*140,60,60,66});Q.Holes[Y>0?Left:Right].Add({X0+70,24,104,116,EHole::Store});Q.Holes[Y>0?Left:Right].Add({X1-46,60,58,66});Q.Holes[Y>0?Right:Left].Add({X0+70,60,70,66});
    Q.Holes[Back].Add({-Y*90,0,72,152,EHole::Door});Q.Holes[Back].Add({Y*40,66,70,56});Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:18,Body,L.Rim,0xd3d3cc);
    if(N>1){const double A=N==2?70:30;Storey(S,V(A,-W,H),V(X1,W,H+Up),L.Skin2,L.Wall2==Teal?Butter:L.Wall2,N>2?EHole::Slide:EHole::Window,3,N>2?8:44,N>2?112:68);Parapet(S,V(A,-W,0),V(X1,W,H+Up),18,L.Wall2==Teal?Butter:L.Wall2,L.Rim,0xd3d3cc);}
    if(!S.Done())return;
    const V In(X0+12,-W+9,F+1),Out(X1-64,W-9,150);
    Room(S,In,Out,0xffedcf,0xd9b88a,[&]
    {
        // Stepped display right behind the glass, tall racks at the back.
        for(int R=0;R<3;++R){Soft(M,V(X0+28+R*17,-Y*86,20+R*17.),{17,168,8},Panel);Loaves(M,V(X0+28+R*17,-Y*86,24+R*17.),0,156,R==1?7:9,R==0?2:R==1?1:0,S.Seed+R);}
        const FFace B=InnerWall(In,Out,Back);for(int R=0;R<4;++R){Pillow(M,B,12,240,28+R*28.,31+R*28.,0,22,1,Panel,.05);const V Row=B.At(126,31+R*28.,11);Loaves(M,Row,0,214,R%2?11:15,R%3,S.Seed+R*3);}
        Counter(M,V(X0+58,FMath::Min(Y*96,Y*160),F+1),V(X0+90,FMath::Max(Y*96,Y*160),F+60),Butter,White);Register(M,V(X0+72,Y*112,F+60),0);Loaves(M,V(X0+74,Y*140,F+60),0,34,3,3,S.Seed);
        {const V O(X1-92,Y*128,F+1);Soft(M,O+V(0,0,56),{54,76,112},0x9aa4a8);for(int I=0;I<3;++I)PlateOn(M,SideOf(O-V(27,38,0),O+V(27,38,112),Front),8,68,14+I*32.,38+I*32.,1,0xff9a3c);}
        for(int I=0;I<4;++I)Lathe(M,V(X0+46,-Y*(140-I*50.),122),{{13,0,0xfff2cc},{9,10,Butter},{2,14,Butter},{1.4,28,Ink}},9);
    });
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);const double Mid=Fr.Map(-Y*38);
    Awning(S,Fr.At(Mid-140,150,2),Fr.At(Mid+140,150,2),58,24,Stripe,White,12);LightBox(S,Fr,Fr.Map(Y*140),156,72,34,Toast,White,2);
    const double Top=H+Up,Sx=N==1?X0+36:N==2?104:76;const double Size=N==1?1.24:N==2?1.4:1.62;
    SignBase(S,V(Sx-34,-Y*24-126*Size*.86,Top-14),V(Sx+34,-Y*24+126*Size*.86,Top+7),Butter);GiantCroissant(M,V(Sx,-Y*24,Top-10),Size,0);{const FSkin Post(M,ESurf::Metal);for(double E:{-1.,1.})Rod(M,V(Sx+6,-Y*24+E*66*Size,Top),V(Sx+4,-Y*24+E*64*Size,Top+44*Size),3.6,Steel,5);}
    for(int I=0;I<9;++I)S.Blink(V(Sx-36,-Y*24+(I-4)*26*Size*.92,Top+2),4,0xffe2a0,I*.111);
    {const V Run[3]={V(166,Y*128,H-10),V(166,Y*128,H+Up+92),V(166,Y*128,H+Up+96)};Duct(M,MakeArrayView(Run,3),13);const FSkin Metal0(M,ESurf::Metal);Lathe(M,V(166,Y*128,H+Up+96),{{13,0,Alu},{13,10,Alu},{24,14,Steel},{22,20,Steel},{0,28,Alu}},9);S.Vent(V(166,Y*128,H+Up+130),Smoke,1);}
    RoofGear(S,V(100,Y>0?-W+18:40,Top-17),V(X1-14,Y>0?-40:W-18,Top-17),5,N+1);
    if(N>1)Terrace(S,V(X0+8,-W+8,H-5),V((N==2?70:30)-4,W-8,H-5),1|4|8,L.Frame,3,Stripe,White);
    // Outside.
    {
        const FSpot Cart(M,S.Floor(-108,-Y*96,5));const FSkin Wood0(M,ESurf::Wood);for(int R=0;R<2;++R){Soft(M,V(R*16.,0,34+R*20.),{26,128,6},Panel);const FSkin Pan(M,ESurf::Wood);Loop(M,V(R*16.-13,-64,37+R*20.),V(R*16.+13,64,43+R*20.),3,0,3,Shade(Panel,.9),Panel);Loaves(M,V(R*16.,0,38+R*20.),0,116,R?6:9,R?1:0,S.Seed+R+7);}
        for(double A:{-56.,56.}){Soft(M,V(-8,A,17),{6,6,34},Shade(Panel,.8));Soft(M,V(20,A,27),{6,6,54},Shade(Panel,.8));}
    }
    TableSet(M,S.Floor(-166,Y*74,5),30,White,Yellow,2,3);TableSet(M,S.Floor(-180,Y*182,5),80,White,Toast,2);if(N>1)Parasol(M,S.Floor(-166,Y*128,5),78,176,Stripe,White);
    ABoard(M,S.Floor(-196,-Y*36,5),0,Toast,2);Planter(M,S.Floor(X0-20,Y*148,5),{64,28,30},90,White,Bloom,S.Seed,Yellow);EBike(M,S.Floor(-200,-Y*168,5),78*Y,Butter);LitterBin(M,S.Floor(-74,Y*206,5),0,Panel);
    for(int I=0;I<2;++I)Carton(M,S.Floor(150,-Y*212,5+I*30),{46,40,30},12+I*20);PlasticCrate(M,S.Floor(94,-Y*214,5),90,Yellow,0,S.Seed);
    if(N>2){Totem(S,S.Floor(-216,Y*8,4),226,Yellow,Toast,Toast,2);StringLights(S,V(X0+14,-W+14,H+66),V(X0+14,W-14,H+66),16,11);}
    S.Lamp(V(X0-60,-Y*40,120),0xffdca0,1.3);S.Lamp(V(Sx-50,-Y*24,Top+80),0xffc879,1);
}

void CoffeeShop(FSite& S)
{
    // Timber deck with parasols, open glass front, a cup of latte on the roof.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Milk=0xfffaf0;static constexpr C Brands[]={0x1f6b57,0x8a5236,0x2c4f86};const C Pine0=Brands[S.Brand(3)];
    const int N=S.Level;const double X0=-34,X1=204,W=N>1?186:166,F=12,H=202,Up=N>2?144:0;S.Reach(H+Up);
    Pad(S,-243,243,-243,243,Paving);Deck(S,V(-236,-226,0),V(X0,226,F),Decking,true);Footing(S,V(X0,-W,F),V(X1,W,F),5);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({0,0,W*2-46,144,EHole::Store,0,Y*46});
    Q.Holes[Y>0?Left:Right].Add({X0+72,0,110,144,EHole::Store});Q.Holes[Y>0?Left:Right].Add({X1-48,64,60,64});Q.Holes[Y>0?Right:Left].Add({X0+62,64,70,64});Q.Holes[Y>0?Right:Left].Add({X1-60,64,70,64});Q.Holes[Back].Add({0,0,72,152,EHole::Door});
    Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:18,L.Wall,Pine0,0xcfd2cf);
    if(N>2){const V A(84,FMath::Min(-Y*W,Y*40),H),B(X1,FMath::Max(-Y*W,Y*40),H+Up);Storey(S,A,B,L.Skin2,L.Wall2==Teal?Pine0:L.Wall2,EHole::Slide,2,8,114);Parapet(S,V(A.X,A.Y,0),B,16,L.Wall2==Teal?Pine0:L.Wall2,L.Rim,0xcfd2cf);}
    if(!S.Done())return;
    const V In(X0+12,-W+9,F+1),Out(X1-58,W-9,154);
    Room(S,In,Out,0xf3e2c8,0xb98a5c,[&]
    {
        const FFace B=InnerWall(In,Out,Back);Pillow(M,B,20,W*2-60,40,136,0,3,1,Pine0,.03);for(int R=0;R<2;++R){Pillow(M,B,34,W*2-150,66+R*32.,69+R*32.,0,20,1,Panel,.05);Goods(M,B,40,W*2-160,69+R*32.,16,S.Seed+R,1.15);}
        for(int I=0;I<3;++I)PlateOn(M,B,W*2-138+I*24.,W*2-118+I*24.,78,126,4,Milk);
        Counter(M,V(X0+66,FMath::Min(-Y*146,Y*8),F+1),V(X0+100,FMath::Max(-Y*146,Y*8),F+64),Panel,White);CoffeeMachine(M,V(X0+84,-Y*108,F+64),0);Register(M,V(X0+80,-Y*20,F+64),0);Loaves(M,V(X0+78,-Y*56,F+64),0,40,3,3,S.Seed);
        TableSet(M,V(X0+46,Y*116,F+1),15,Panel,Pine0,2);
        for(int I=0;I<5;++I)Lathe(M,V(X0+58,-Y*(130-I*62.),118),{{15,0,0xfff0c4},{10,11,Pine0},{2,15,Pine0},{1.5,36,Ink}},9);
    });
    Canopy(S,V(X0-46,-W-6,158),V(X0+8,W+6,168),L.Frame,L.Rim,8,LampWarm);
    const FFace Fr=SideOf(V(X0,-W,F),V(X1,W,H),Front);LightBox(S,Fr,Fr.Map(Y*(W-40)),174,56,30,Pine0,White,1);
    const double Top=H+Up;const double Size=N==1?1.14:N==2?1.26:1.42;const V Seat(N==1?60:246-97*Size,-Y*(N>1?72:62),Top-14);
    SignBase(S,Seat+V(-58*Size,-62*Size,0),Seat+V(58*Size,62*Size,20),Pine0);GiantCoffee(M,Seat+V(0,0,20),Size,-Y*22,Milk,Pine0);
    RoofGear(S,V(N>1?110:96,Y>0?(N>2?54:34):-W+16,H-(N>1?6:17)),V(X1-14,Y>0?W-16:(N>2?-54:-34),H-(N>1?6:17)),6,N>2?1:N>1?2:3);
    if(N>1){Terrace(S,V(X0+8,-W+8,H-5),V(N>2?80:84,W-8,H-5),1|4|8,L.Frame,3,Pine0,White);Stairs(M,V(-150,Y*(W+24),F),V(X0+20,Y*(W+24),H-2),40,0x59666e,L.Frame);
        for(double E:{-1.,1.}){Rod(M,V(X0+14,E*(W-14),H),V(X0+14,E*(W-14),H+104),2.8,Ink,5);}StringLights(S,V(X0+14,-W+14,H+102),V(X0+14,W-14,H+102),20,12);}
    // The deck.
    const int Sets=N==1?3:4;for(int I=0;I<Sets;++I)
    {
        const V At(-166+(I%2)*62,-Y*(158-I*(N==1?146.:104.)),F);TableSet(M,At,25+I*50,Panel,I%2?White:Pine0,2,I%2?2:3);if(I%2==0)Parasol(M,At+V(8,Y*10,0),78,182,I%2?Milk:Pine0,I%2?Pine0:Milk);
    }
    for(int I=0;I<3;++I)Planter(M,V(-222,-Y*(188-I*150.),F),{84,24,26},90,Ink,I%2?Bloom:Reeds,S.Seed+I,White);PotPlant(M,V(X0-26,-Y*(W-20),F),1.35,White,Palm,S.Seed);PotPlant(M,V(X0-26,Y*(W-18),F),1.1,Ink,Blades,S.Seed+4);
    ABoard(M,V(-90,Y*206,F),0,Pine0,1);
    if(S.Odds(6,.6))Cat(M,V(-200,-Y*118,F),30,0x4a4f55,false);
    if(N>1){Rod(M,V(-228,-218,F),V(-228,-218,196),3.4,Ink,5);Rod(M,V(-228,218,F),V(-228,218,196),3.4,Ink,5);StringLights(S,V(-228,-218,194),V(X0-40,-W,172),16,9);StringLights(S,V(-228,218,194),V(X0-40,W,172),16,9);}
    if(N>2)Totem(S,S.Floor(-214,Y*150,F),214,Pine0,Panel,Pine0,1);
    S.Gift(S.Floor(60,-Y*213,5));S.Lamp(V(X0-60,0,130),LampWarm,1.3);S.Vent(Seat+V(0,0,20+110*Size),Steam,1.1);S.Lamp(Seat+V(-60,0,90),0xffe6bf,.9);if(N>1)S.Lamp(V(20,0,H+70),LampWarm,.8);
}

void SeafoodDiner(FSite& S)
{
    // Open kitchen at the back, live tanks at the side, round tables all over the front, and the crab.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Sea0=0x2b8fd0;static constexpr C Brands[]={0xf0483e,0x2f74d8,0xff8a2e};const C Red=Brands[S.Brand(3)];
    const int N=S.Level;const double X0=44,X1=230,W=214,F=6,H=204,Up=N==1?0:N==2?134:140;S.Reach(H+Up);
    Pavement(S,-243,243,-243,243,0xc6cdd0,0xb5bfc4,2,54);Footing(S,V(X0,-W,F),V(X1,W,F),6);
    FMass Q(V(X0,-W,F),V(X1,W,H),L.Skin,L.Wall,L.Frame);Q.Holes[Front].Add({0,0,W*2-40,150,EHole::Open});Q.Holes[Left].Add({X1-60,66,70,58});Q.Holes[Right].Add({X1-60,66,70,58});Q.Holes[Back].Add({Y*120,0,74,152,EHole::Door});Q.Holes[Back].Add({-Y*40,84,120,42});
    Raise(S,Q);Parapet(S,V(X0,-W,0),V(X1,W,H),N>1?6:20,L.Wall,Red,0xc9cfd1);
    if(N>1){const double A=N==2?120:96;Storey(S,V(A,-W,H),V(X1,W,H+Up),L.Skin2,L.Wall2,EHole::Slide,4,8,108);Parapet(S,V(A,-W,0),V(X1,W,H+Up),18,L.Wall2,Red,0xc9cfd1);}
    if(!S.Done())return;
    const V In(X0+3,-W+9,F+1),Out(X1-30,W-9,164);
    Room(S,In,Out,0xeef6f7,0xcfd8da,[&]
    {
        const FFace B=InnerWall(In,Out,Back);
        // The catch lies on ice at the front, tilted towards the guests.
        Counter(M,V(X0+58,FMath::Min(-Y*60,Y*190),F+1),V(X0+84,FMath::Max(-Y*60,Y*190),F+66),Azure,Pale);
        {
            const FSpot Ice(M,V(X0+34,Y*65,F+44),FRotator(-24,0,0));Soft(M,V(0,0,-14),{56,244,26},Azure,FRotator::ZeroRotator,3);Soft(M,V(0,0,1),{52,238,6},0xf4fbff,FRotator::ZeroRotator,2.5);
            for(int I=0;I<18;++I)
            {
                const V At(I%2?13:-12,-108+I*12.7,6);const C K=I%5==0?0xff7a52:I%5==1?0xb9c7cf:I%5==2?0xf0564a:I%5==3?0x8fb3c4:0xffa23f;const FSpot Catch(M,At,I*41%50-25.);
                if(I%5==2){M.Oval(V::ZeroVector,V(8,10,5),K,7,3);for(double E:{-1.,1.})Worm(M,{{V(-3,E*8,1),2.6,K},{V(-11,E*13,3),2.4,K},{V(-16,E*9,3),.2,K}},5);}
                else {Worm(M,{{V(-15,0,1),.2,K},{V(-9,0,1),4.6,K},{V(2,0,1),5.4,K},{V(11,0,1),1.8,K}},6,V(1,1,.7));M.Tri(V(9,0,2),V(18,6,2),V(18,-6,2),Shade(K,.85));Spark(M,V(-10,0,4.4),1.4,Ink);}
            }
        }
        for(int I=0;I<3;++I)
        {
            // Woks with fire under them.
            const V Fire(X0+118,Y*(24+I*62.),F+1);Soft(M,Fire+V(0,0,28),{46,54,56},Alu);Lathe(M,Fire+V(0,0,58),{{5,0,0x353d43},{21,11,0x353d43},{24,16,0x4c565d},{20,13,0x20262a},{0,6,0x20262a}},10);
            for(int J=0;J<6;++J)Lathe(M,Fire+Rad(J*PI/3.,13,54),{{4,0,0xffb340},{0,11,0xff6a2b}},4);
        }
        Hood(M,V(X0+118,Y*86,126),{54,204,26},8);for(int I=0;I<4;++I)PlateOn(M,B,22+I*40.,54+I*40.,84,130,1.5,I%2?0xffd65a:0xff8a75);
        for(int I=0;I<3;++I)SignIcon(M,B,38+I*40.,107,2.4,28,3,I%2?Red:White);
        for(int I=0;I<5;++I)Lathe(M,V(X0+72,Y*(-44+I*46.),F+66),{{0,0,White},{11,1,White},{13,4,White},{0,4,C(I%2?0xe9683f:0xf2b84a)}},8);
        WallShelf(M,B,200,380,62,2,34,S.Seed,1.3,Alu);
    });
    Canopy(S,V(X0-74,-W-2,166),V(X0+10,W+2,178),Red,Shade(Red,1.02),9,LampWarm);for(double E:{-1.,1.})Rod(M,S.Floor(X0-64,E*(W-12),0),V(X0-64,E*(W-12),168),4.2,White,6);
    const FFace Edge=SideOf(V(X0-74,-W,166),V(X0,W,178),Front);for(int I=0;I<2;++I)LightBox(S,Edge,W+(I?1:-1)*W*.66,-12,96,28,I?Sea0:Red,White,3);
    // Tanks.
    LiveTank(M,S.Floor(X0-30,-Y*152,5),0,{54,104,40},2,S.Seed);LiveTank(M,S.Floor(X0-30,-Y*36,5),0,{54,96,40},N>1?2:1,S.Seed+5);
    for(int I=0;I<3;++I)PlasticCrate(M,S.Floor(X0-92,-Y*(196-I*2.),5+I*27),90,I%2?Sea0:White,I==2?0xff8a5b:0,S.Seed+I);PlasticCrate(M,S.Floor(X0-92,-Y*138,5),80,Sea0,0xff7a52,S.Seed+6);Bucket(M,S.Floor(X0-80,-Y*92,5),Red,1.1);
    // The crab sits on the canopy edge so it leans over the guests.
    const double Top=H+Up;const V Seat(N==1?X0+34:N==2?150:132,0,Top-12);const double Size=N==1?1.04:N==2?1.16:1.34;
    SignBase(S,Seat+V(-34,-76*Size,0),Seat+V(48,76*Size,22),White);GiantCrab(M,Seat+V(4,0,8),Size,0,0xf0483e);
    for(int I=0;I<8;++I)S.Blink(Seat+V(-36,(I-3.5)*19*Size,10),4,0xffe2a0,I*.125);
    RoofGear(S,V(X1-86,Y>0?100:-W+16,Top-19),V(X1-12,Y>0?W-16:-100,Top-19),7,2);S.Vent(V(X0+118,Y*86,Top+40),Steam,1.3);{const V Run[2]={V(X0+118,Y*150,H-10),V(X0+118,Y*150,Top+44)};Duct(M,MakeArrayView(Run,2),14);}
    if(N>1)Terrace(S,V(X0+8,-W+8,H-5),V((N==2?120:96)-4,W-8,H-5),1|4|8,White,N==2?3:4,Red,White);
    // Tables.
    const P Spots[]={{-160,-150},{-76,-14},{-166,30},{-84,140},{-166,166}};constexpr C Seats[]={Coral,Azure};
    for(int I=0;I<(N==1?4:5);++I)
    {
        const V At=S.Floor(Spots[I].X,Y*Spots[I].Y,5);RoundTable(M,At,40,I%2?0xf7f8f6:0xffd9cf,4,S.Seed+I);const int Count=5;
        for(int J=0;J<Count;++J){const double A=J*2*PI/Count+I*.7;if(J==4&&S.Odds(I+30,.4))continue;PlasticStool(M,At+Rad(A,62+J%2*4.),Seats[I%2]);}
    }
    if(N>1)Parasol(M,S.Floor(-184,Y*12,5),92,200,Red,White);
    for(double E:{-1.,1.}){Rod(M,S.Floor(-232,E*226,0),V(-232,E*226,206),3.6,Ink,5);StringLights(S,V(-232,E*226,204),V(X0-74,E*W*.55,176),20,10);}StringLights(S,V(-232,-226,204),V(-232,226,204),30,16);
    GasBottle(M,S.Floor(X1-20,Y*232,5));GasBottle(M,S.Floor(X1-54,Y*232,5),Coral);LitterBin(M,S.Floor(-222,-Y*60,5),0,Sea0);if(S.Odds(8,.7))Cat(M,S.Floor(-128,-Y*92,5),-60*Y,0xf2f0ea,false);
    if(N>2)Totem(S,S.Floor(-216,Y*96,4),236,Red,Sea0,Red,3);
    S.Lamp(V(-20,0,150),0xffd9a0,1.4);S.Lamp(V(-150,0,150),LampWarm,1);S.Lamp(V(X0-60,-Y*110,70),0x9fe4ff,.8);
}

void GiftStore(FSite& S)
{
    // The shop is the present: a box with a lid, ribbon round it, bow on top. Each level adds another box.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;static constexpr C Ribbons[]={Coral,Teal,0x8a74e0};const C Ribbon=Ribbons[S.Brand(3)];
    static constexpr C Wrap[]={0x8fdccb,0xffd65a,0x9fc8f5,0xffb6a6};
    const int N=S.Level;const double X0=-36,X1=196,W=124,F=6,H=186,Cy=N>1?-Y*78:0;const bool Plain=S.Style<2;const C Body=Plain?Wrap[S.Pick(4,2)]:L.Wall;
    S.Reach(H+(N>1?120:0));Pavement(S,-243,243,-243,243,Paving,0xf6d9d2,2,60);
    auto Present=[&](V Lo,V Hi,EWall Skin,C K,C Lid0,C Band,double Bow,bool Shop)
    {
        FMass Q(Lo,Hi,Skin,K,L.Frame);Q.Round=10;const double Mid=(Lo.Y+Hi.Y)*.5,Xc=(Lo.X+Hi.X)*.5,Tall=Hi.Z-Lo.Z;
        if(Shop){Q.Holes[Front].Add({Mid,0,(Hi.Y-Lo.Y)-84,132,EHole::Store,0,Mid+Y*28});for(int D:{Left,Right})Q.Holes[D].Add({Lo.X+70,24,96,104,EHole::Store});Q.Holes[Back].Add({Mid+50,0,70,150,EHole::Door});}
        else {for(double E:{-.27,.27})Q.Holes[Front].Add({Mid+E*(Hi.Y-Lo.Y),24,56,58});for(int D:{Left,Right})Q.Holes[D].Add({Lo.X+42,24,50,58});}
        Raise(S,Q);if(S.Stage<2)return;
        if(!S.Done()){Parapet(S,Lo,Hi,6,K,K,Pale);return;}
        const FSkin Shell(M,ESurf::Plastic);const double R0=17;
        // Lid with a lip, then the ribbon over lid and walls.
        RoundBox(M,V(Lo.X-9,Lo.Y-9,Hi.Z-34),V(Hi.X+9,Hi.Y+9,Hi.Z+10),13,5,Lid0,Shade(Lid0,1.03));
        for(int D=0;D<4;++D){const FFace G=SideOf(Lo,Hi,D);const double A=D<2?(Hi.Y-Lo.Y)*.5:(Hi.X-Lo.X)*.5;const double Low=Shop?(D==0?134:D==1?0:0):0;if(!(Shop&&D>1))Pillow(M,G,A-R0,A+R0,Low,Tall-33,0,3.4,1.2,Band,.05);Pillow(M,G,A-R0,A+R0,Tall-34,Tall+8,8,12.6,2,Shade(Band,1.03),.05);}
        Soft(M,V(Xc,Mid,Hi.Z+10),V(Hi.X-Lo.X+22,R0*2,6),Shade(Band,1.03),FRotator::ZeroRotator,2);Soft(M,V(Xc,Mid,Hi.Z+10),V(R0*2,Hi.Y-Lo.Y+22,6.6),Shade(Band,1.03),FRotator::ZeroRotator,2);
        {const FSkin Shine(M,ESurf::Glow);Loop(M,V(Lo.X-9,Lo.Y-9,Hi.Z-38),V(Hi.X+9,Hi.Y+9,Hi.Z-34),13,-1.5,3,LampWarm,LampWarm);}
        // Printed paper: dots in rows on the lid, a crease where it was folded over the edge.
        {const FSkin Print(M,ESurf::Plastic);const C Ink0=Mix(Lid0,Band,.42);const int NX=int((Hi.X-Lo.X)/26),NY=int((Hi.Y-Lo.Y)/26);for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){const V At(FMath::Lerp(Lo.X,Hi.X,(I+(J%2?.75:.25))/NX),FMath::Lerp(Lo.Y,Hi.Y,(J+.5)/NY),Hi.Z+10.3);if(FMath::Abs(At.X-Xc)<R0+7||FMath::Abs(At.Y-Mid)<R0+7||At.X>Hi.X-5)continue;const int B0=M.Pos.Num();for(int E=0;E<8;++E)M.Vertex(At+Rad(E*PI/4,4.6),V::UpVector,Ink0);for(int E=1;E<7;++E)M.TriangleIndex(B0,B0+E,B0+E+1);}
        Kit::Band(M,V(Lo.X-9,Lo.Y-9,Hi.Z-34),V(Hi.X+9,Hi.Y+9,0),13,{P(-.2,3),P(1.4,2.4),P(1.4,-.6),P(-1,-1)},Shade(Lid0,.9));}
        GiantBow(M,V(Xc,Mid,Hi.Z+12),Bow,0,Band);
        if(M.SeasonId==3){const FSkin Cold(M,ESurf::Paint);for(double A:{-1.,1.})for(double B:{-1.,1.})RoundBox(M,V(Xc+(A<0?-(Xc-Lo.X):R0+4),Mid+(B<0?-(Mid-Lo.Y):R0+4),Hi.Z+8),V(Xc+(A<0?-R0-4:(Hi.X-Xc)),Mid+(B<0?-R0-4:(Hi.Y-Mid)),Hi.Z+16),10,4,0xdbe6ec,Snow);}
    };
    const V Lo(X0,Cy-W,F),Hi(X1,Cy+W,H);Footing(S,Lo,Hi,8);Present(Lo,Hi,L.Skin,Body,Plain?White:Shade(L.Wall,1.12),Ribbon,N==1?1.36:1.1,true);
    if(N>1)
    {
        const double Y0=FMath::Min(Y*70,Y*226),Y1=FMath::Max(Y*70,Y*226);Footing(S,V(20,Y0,F),V(X1,Y1,F),6);Present(V(20,Y0,F),V(X1,Y1,N>2?168:138),EWall::Render,Wrap[2],White,Yellow,1.,false);
    }
    if(N>2){const FSpot Turned(M,V(92,Cy,H+11),7*Y);Present(V(-74,-76,0),V(74,76,118),EWall::Render,Wrap[3],White,Teal,1.15,false);}
    if(!S.Done())return;
    const V In(X0+12,Cy-W+9,F+1),Out(X1-58,Cy+W-9,140);
    Room(S,In,Out,0xfff0e2,0xe3cfae,[&]
    {
        const FFace B=InnerWall(In,Out,Back);WallShelf(M,B,10,W*2-28,30,4,28,S.Seed,1.25,White);
        for(int I=0;I<3;++I)Plush(M,V(X0+34,Cy-Y*(92-I*34.),F+26),(I-1)*14,.86,I%2?0xd9a066:0xf3e3c8);Soft(M,V(X0+34,Cy-Y*58,F+13),{34,124,26},0xffd9cf);
        Counter(M,V(X0+72,FMath::Min(Cy+Y*20,Cy+Y*96),F+1),V(X0+102,FMath::Max(Cy+Y*20,Cy+Y*96),F+58),Teal,White);Register(M,V(X0+88,Cy+Y*56,F+58),0);
        for(int I=0;I<4;++I){const V At(X0+80,Cy-Y*(84-I*26.),F+1);Soft(M,At+V(0,0,14+I%2*8.),{22,22,28+I%2*16.},Wrap[I]);Soft(M,At+V(0,0,15+I%2*8.),{23,5,29+I%2*16.},Coral);}
    });
    // Outside: card racks, plush on a bench, wrapped parcels.
    CardRack(M,S.Floor(X0-40,Cy-Y*104,5),18,S.Seed);CardRack(M,S.Floor(X0-52,Cy-Y*66,5),-24,S.Seed+3);
    BenchSeat(M,S.Floor(-160,Cy-Y*20,5),0,0xf6d9d2,White);Plush(M,S.Floor(-166,Cy-Y*44,34),10,1.3,0xe0a566);Plush(M,S.Floor(-164,Cy+Y*2,34),-14,1.05,0xf2e2c6);
    ABoard(M,S.Floor(-118,Cy+Y*92,5),0,Coral,4);Planter(M,S.Floor(X0-20,Cy+Y*(W+22),5),{40,40,34},0,White,Shrub,S.Seed);Planter(M,S.Floor(X0-20,Cy-Y*(W+22),5),{40,40,34},0,White,Shrub,S.Seed+1);
    for(int I=0;I<3;++I){const V At=S.Floor(-196+I*14,Y*(150+I*34.),5);const double Z=26+I%2*16.;const FSkin Shell(M,ESurf::Plastic);Soft(M,At+V(0,0,Z*.5),{36,36,Z},Wrap[(I+1)%4],FRotator(0,I*17,0),2);Soft(M,At+V(0,0,Z*.5+.6),{37,8,Z+1},Ribbon,FRotator(0,I*17,0),1);Soft(M,At+V(0,0,Z*.5+.6),{8,37,Z+1},Ribbon,FRotator(0,I*17,0),1);GiantBow(M,At+V(0,0,Z),.2,I*17,Ribbon);}
    LitterBin(M,S.Floor(-216,-Y*190,5),0,Teal);if(N>1)TableSet(M,S.Floor(-60,Y*150,5),40,White,Coral,2);
    if(N>2){Totem(S,S.Floor(-214,-Y*140,4),216,Coral,Teal,Coral,4);StringLights(S,V(X0-12,Cy-Y*W,H+10),V(20,Y*220,176),22,12);}
    for(int I=0;I<9;++I)S.Blink(V(X0-14,Cy+(I-4)*26,H-22),4,I%2?0xffe2a0:0xffb0a0,I*.111);
    S.Lamp(V(X0-60,Cy,120),0xffe0c0,1.3);if(N>1)S.Lamp(V(-20,Y*150,100),LampWarm,.7);
}

void GrillStand(FSite& S)
{
    // A black container with its side flipped up, a long charcoal grill, and a skewer the size of a car.
    Batch& M=S.M;const FLook& L=S.Look;const double Y=S.Side;constexpr C Coal=0x39424a;static constexpr C Brands[]={0xff6a2b,0xffb02e,0xe8443a};const C Fire=Brands[S.Brand(3)];
    const int N=S.Level;const double X0=56,X1=206,Y0=FMath::Min(-Y*176,Y*(N>2?170:70)),Y1=FMath::Max(-Y*176,Y*(N>2?170:70)),F=8,H=184,Up=N>2?116:0;S.Reach(H+Up);
    Pad(S,-243,243,-243,243,0x7c868c,ESurf::Asphalt);if(N>1)Deck(S,V(-236,-232,0),V(-8,232,10),Shade(Decking,.92),true);
    if(N==1&&S.Done()){const V Bay[4]={V(-228,-228,0),V(-30,-228,0),V(-30,228,0),V(-228,228,0)};for(int I=0;I<4;++I)Marks(S,Bay[I],Bay[(I+1)%4],7,LineYellow);}
    const double G=N>1?10:5;Footing(S,V(X0,Y0,F),V(X1,Y1,F),5,Steel);
    const bool Dark0=S.Style==0||S.Style==1;FMass Q(V(X0,Y0,F),V(X1,Y1,H),Dark0?EWall::Sheet:L.Skin,Dark0?Coal:L.Wall,Ink);Q.Holes[Front].Add({-Y*60,58,180,84,EHole::Open});if(N>2)Q.Holes[Front].Add({Y*112,58,84,84,EHole::Open});
    Q.Holes[Y>0?Right:Left].Add({X0+80,0,70,146,EHole::Door,Fire});Q.Holes[Back].Add({-Y*60,80,110,44});Raise(S,Q);Parapet(S,V(X0,Y0,0),V(X1,Y1,H),12,Dark0?Coal:L.Wall,Fire,0x8b959a,3);
    if(!S.Done())return;
    const V In(X0+3,Y0+6,F+48),Out(X1-30,Y1-6,160);
    Room(S,In,Out,0xffdcae,0x9aa3a6,[&]
    {
        const FFace B=InnerWall(In,Out,Back);WallShelf(M,B,10,Y1-Y0-22,62,2,30,S.Seed,1.2,Alu);Counter(M,V(X0+22,Y0+12,F+48),V(X0+50,Y1-12,F+56),Alu,Pale);
        for(int I=0;I<7;++I)Lathe(M,V(X0+36,-Y*(130-I*24.),F+56),{{4.5,0,0x3f8f52},{4.5,15,0x3f8f52},{1.8,21,0x3f8f52},{1.8,27,0xf2c14a},{0,27,0xf2c14a}},6);for(int I=0;I<3;++I)Ball(M,V(X0+60,-Y*(124-I*62.),150),V(10,10,8),0xffffff,8,4);
    });
    // Flap held open by struts, with a lit menu under it.
    {const FSkin Shell(M,ESurf::Plastic);const double A=-Y*60;Soft(M,V(X0-42,A,162),{92,186,6},Dark0?Fire:L.Frame,FRotator(-9,0,0),2);{const FSpot Lid(M,V(X0-42,A,162),FRotator(-9,0,0));const C Edge=Shade(Dark0?Fire:L.Frame,.86);for(int I=0;I<5;++I)Lap(M,V(-42,-74+I*37.,3),V(42,-74+I*37.,3),5,1.4,Edge);for(double E:{-1.,1.}){Soft(M,V(0,E*91.4,0),{94,5,9},Edge,FRotator::ZeroRotator,1.2);Soft(M,V(E*45,0,0),{5,188,9},Edge,FRotator::ZeroRotator,1.2);}for(double E:{-60.,60.})Rod(M,V(46,E-8,1),V(46,E+8,1),3,Steel,8);}for(double E:{-84.,84.})Rod(M,V(X0-2,A+E,108),V(X0-72,A+E,158),2.4,Alu,5);RoundBox(M,V(X0-26,A-94,F+50),V(X0+4,A+94,F+57),6,2,Panel,Shade(Panel,1.05));}
    const FFace Fr=SideOf(V(X0,Y0,F),V(X1,Y1,H),Front);LightBox(S,Fr,Fr.Map(-Y*150),24,40,34,Fire,Ink,5);LightBox(S,Fr,Fr.Map(-Y*30),26,120,28,0xf2b13a,Ink,0);for(int I=0;I<4;++I)SignIcon(M,Fr,Fr.Map(-Y*30)-42+I*28,26,16.4,20,I%2?3:5,Ink);
    // Grill, smoke, a hood on legs.
    const V Fire0=S.Floor(-6,-Y*70,G);Use(M,Fire0+V(4,Y*120,0),-90*Y,0,EUse::Stove);Grill(M,Fire0,0,176,S.Seed);S.Vent(Fire0+V(0,-Y*30,86),GrillSmoke,1.2);S.Vent(Fire0+V(0,Y*44,86),GrillSmoke,1);
    // The skewer.
    const double Top=H+(N>2?10:0),Size=N==1?.98:N==2?1.12:1.34;{const V A(116,-Y*(N>2?110:130),Top-10),B(116,Y*(N>2?70:36),Top-10);SignPosts(M,A,B,N>2?118:96,Ink);}
    {const FSpot Lean(M,V(108,-Y*(N>2?20:50),Top+118*Size*.86),FRotator(0,0,Y*24));GiantSkewer(M,V::ZeroVector,Size,0);}
    for(int I=0;I<8;++I)S.Blink(V(X0-6,FMath::Lerp(Y0+8.,Y1-8.,I/7.),H+2),4.2,I%2?0xffb347:0xff7a3c,I*.125);
    RoofGear(S,V(X0+84,Y0+10,H-11),V(X1-8,Y0+88,H-11),2,1);
    // Low tables, cool box, crates of empties, lights overhead.
    const P Spots[]={{-168,-160},{-112,24},{-168,108},{-84,172},{-168,-42}};
    for(int I=0;I<(N==1?3:N==2?4:5);++I)
    {
        const V At=S.Floor(Spots[I].X,Y*Spots[I].Y,G);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,At+V(-30,-30,44),At+V(30,30,51),6,2,I%2?Coral:Yellow,I%2?Coral:Yellow);for(double A:{-22.,22.})for(double B:{-22.,22.})Rod(M,At+V(A,B,0),At+V(A,B,45),2.8,Alu,4);}
        {const FSkin Drink(M,ESurf::Glow);for(int J=0;J<3;++J)Lathe(M,At+V(-12+J*13.,8-J*12.,51),{{0,0,0x3f8f52},{4,0,0x3f8f52},{4,13,0x3f8f52},{1.7,18,0x3f8f52},{1.7,23,0xf2c14a},{0,23,0xf2c14a}},6);}{const FSkin Tray(M,ESurf::Metal);Soft(M,At+V(8,12,53),{28,18,3},Alu,FRotator(0,20,0),1);}for(int J=0;J<3;++J)Soft(M,At+V(6,8+J*5.,56),{30,3.4,3.4},J%2?0xb9552f:0x9b4126,FRotator(0,20,0),1);
        for(int J=0;J<4;++J)PlasticStool(M,At+Rad(J*PI*.5+.3+I*.4,54),I%2?Azure:Coral);
    }
    for(int I=0;I<3;++I)PlasticCrate(M,S.Floor(N>2?X0+62:X0-24,Y*(N>2?204:112),(N>2?5.:G)+I*27),90,I%2?Yellow:0x3f8f52,0,S.Seed+I);PlasticCrate(M,S.Floor(N>2?X0+108:X0-26,Y*(N>2?206:164),N>2?5.:G),86,Yellow,0,S.Seed+4);GasBottle(M,S.Floor(X1-20,-Y*206,5),Coral);
    IceFreezer(M,S.Floor(N>2?20:104,Y*(N>2?206:180),N>2?G:5.),N>2?0:0,Fire);LitterBin(M,S.Floor(-60,-Y*214,G),0,Ink);
    for(double E:{-1.,1.}){Rod(M,S.Floor(-230,E*226,0),V(-230,E*226,196),3.6,Ink,5);StringLights(S,V(-230,E*226,194),V(X0,E>0==(Y>0)?Y1*.0+Y*(N>2?160:60):-Y*170,H),22,11,0xffc777);}StringLights(S,V(-230,-226,194),V(-230,226,194),30,15,0xffc777);
    if(N>1)ShadeSail(M,V(-226,Y>0?-40:-222,176),V(-40,Y>0?-40:-222,190),V(-40,Y>0?222:40,168),V(-226,Y>0?222:40,186),18,N>2?Fire:0xf6e7cf);
    if(N>2)Totem(S,S.Floor(-214,-Y*208,G),232,Fire,Yellow,Fire,5);if(S.Odds(8,.5))Cat(M,S.Floor(-60,-Y*150,G),40,0xd98a45,false);
    S.Lamp(V(X0-50,-Y*60,130),0xffb465,1.3);S.Lamp(V(-140,Y*20,150),LampWarm,1.1);S.Lamp(Fire0+V(0,0,90),Fire,.8);
}
}
