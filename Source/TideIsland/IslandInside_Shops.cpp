#include "IslandInsideKit.h"
#include "IslandFishModels.h"

// The shops from the inside. One function per kind: colours, floor and walls first, then the furniture from the back to the front,
// then where the staff work, where guests look and where they sit. Brands follow the ones outside, see IslandBuildings_Shops.cpp.
namespace Tide::Inside
{
namespace
{
constexpr double FaceStreet=180,FaceBack=0,FaceFar=90,FaceNear=-90;
constexpr int BitFront=1<<ESide::Front,BitBack=1<<ESide::Back,BitNear=1<<ESide::Left,BitFar=1<<ESide::Right;

// A thing from the menu that stands in the room and shows its face to the street.
void Put(FRoom& R,int Product,double X,double W,double Z,double Size=1,double Degrees=0){Ware(R.M(),Product,R.At(X,W,Z),Size,R.Yaw(Degrees));}
// A row on a shelf: what the shop really sells first, other packs in between. A gap means sold out.
void ShelfRow(FRoom& R,const FFace& F,double A0,double A1,double Z,double D,TArrayView<const int> Own,int Seed,double Size=1.15)
{
    Batch& M=R.M();const double Look0=FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X));double A=A0;int I=0;
    while(A<A1-9)
    {
        const bool Real=Own.Num()&&(I+Seed)%2==0;const int Product=Real?Own[(I/2+Seed)%Own.Num()]:-1;const int Count=2+int(Noise(I,Seed,41)*2.4);
        if(Real)
        {
            const double Wide=WareWide(Product)*Size+1.2;for(int J=0;J<Count&&A+Wide<=A1;++J,A+=Wide)if(!R.Menu.Contains(Product)||R.Has(Product))Ware(M,Product,F.At(A+Wide*.5,Z,D),Size,Look0);A+=2;
        }
        else {const double Long=FMath::Min(A1-A,(13+Noise(I,Seed,43)*9)*Count*.8);Kit::Goods(M,F,A,A+Long,Z,D+5,Seed*13+I,1.1);A+=Long+1;}
        ++I;
    }
}
// A shelf in the middle of a shop, stocked from both sides, low enough to look across.
void Rack(FRoom& R,double X,double W,double Long,bool AlongW,int Rows,TArrayView<const int> Own,int Seed)
{
    Batch& M=R.M();const double Deep=16,Step=27,High=12+Rows*Step,XA=AlongW?X-Deep:X-Long*.5,XB=AlongW?X+Deep:X+Long*.5,WA=AlongW?W-Long*.5:W-Deep,WB=AlongW?W+Long*.5:W+Deep;
    {const FSkin Shell0(M,ESurf::Plastic);R.Slab(XA,XB,WA,WB,0,8,Ink,1);R.Slab(AlongW?X-1.6:XA,AlongW?X+1.6:XB,AlongW?WA:W-1.6,AlongW?WB:W+1.6,4,High,0xeef1f2,1);
    for(double E:{-1.,1.}){if(AlongW)R.Slab(XA,XB,W+E*(Long*.5-1.5)-1.6,W+E*(Long*.5-1.5)+1.6,0,High+4,R.Main,1.4);else R.Slab(X+E*(Long*.5-1.5)-1.6,X+E*(Long*.5-1.5)+1.6,WA,WB,0,High+4,R.Main,1.4);}}
    for(int Dir:{AlongW?ESide::Front:ESide::Left,AlongW?ESide::Back:ESide::Right})
    {
        const FFace F=Plane(R,AlongW?X-1.6:XA,AlongW?X+1.6:XB,AlongW?WA:W-1.6,AlongW?WB:W+1.6,0,High,Dir);
        for(int I=0;I<Rows;++I){const double Z=10+I*Step;{const FSkin Shell0(M,ESurf::Plastic);Pillow(M,F,3.4,Long-3.4,Z-2,Z,0,Deep-1.8,.8,White,.05);Pillow(M,F,3.4,Long-3.4,Z-3.4,Z+1.2,Deep-2.2,Deep-1,.6,I%2?R.Second:R.Main,.1);}ShelfRow(R,F,5,Long-5,Z,8.4,Own,Seed+I*3+Dir*7);}
    }
    // On top: what is new this week.
    {const FSkin Shell0(M,ESurf::Plastic);R.Slab(XA,XB,WA+(AlongW?3:0),WB-(AlongW?3:0),High-1,High+1.4,White,1);}
    if(Own.Num()){const int Product=R.Special>=0&&R.Menu.IsValidIndex(R.Special)&&Own.Contains(R.Menu[R.Special])?R.Menu[R.Special]:Own[Seed%Own.Num()];if(!R.Menu.Contains(Product)||R.Has(Product))for(int I=0;I<3;++I)Put(R,Product,AlongW?X:X+(I-1)*22,AlongW?W+(I-1)*22:W,High+1.4,1.5);}
    R.Mark(XA,XB,WA,WB);
}
// A warm glass box on a counter with something golden in it.
void HotBox(FRoom& R,double X,double W,double Z,int Product,bool Full)
{
    Batch& M=R.M();constexpr double A=17,B=21,H=34;{const FSkin Metal0(M,ESurf::Metal);R.Slab(X-A,X+A,W-B,W+B,Z,Z+4,Steel,1);}{const FSkin Shell0(M,ESurf::Plastic);R.Slab(X-A,X+A,W-B,W+B,Z+H-5,Z+H,R.Main,1.6);for(double E:{-1.,1.})for(double D:{-1.,1.})R.Slab(X+E*(A-1)-1,X+E*(A-1)+1,W+D*(B-1)-1,W+D*(B-1)+1,Z+4,Z+H-4,Alu,.6);}
    {const FSkin Shine(M,ESurf::Glow);R.Slab(X-A+3,X+A-3,W-B+3,W+B-3,Z+4,Z+5,0xffb45c,.4);R.Slab(X-A+3,X+A-3,W-B+3,W+B-3,Z+H-6,Z+H-5,0xffe0a0,.4);}
    if(Full&&Product>=0)for(int I=0;I<4;++I)Put(R,Product,X-6+(I/2)*13,W-9+(I%2)*18,Z+5,.98);
    R.Light(X-22,W,Z+24,0xffb45c,.35);
}
void Till(FRoom& R,double X,double W,double Z,double Degrees){Screen(R.M(),R.At(X,W,Z),R.Yaw(Degrees),R.Main);R.Till=R.At(X,W,Z+16);}
TArray<int> OnShelves(const FRoom& R,std::initializer_list<int> Which){TArray<int> Q;for(int P0:Which)if(R.Sells(P0))Q.Add(P0);return Q;}
// A steel urn with a tap.
void Urn(FRoom& R,double X,double W,double Z,C Tag,double High=36)
{
    Batch& M=R.M();{const FSkin Metal0(M,ESurf::Metal);Lathe(M,R.At(X,W,Z),{{0,0,Ink},{9,0,Ink},{9,3,Ink},{11,3,0xe3e8ea},{11.4,High*.8,0xf2f5f6},{10,High*.88,0xf2f5f6},{4,High*.94,0xd6dddf},{2,High*.96,Ink},{2.4,High,Ink},{0,High+.4,Ink}},14);Rod(M,R.At(X-11,W,Z+9),R.At(X-16,W,Z+8.4),1.4,Alu,5);Rod(M,R.At(X-15.4,W,Z+11),R.At(X-15.4,W,Z+4.6),1.2,Alu,5);}
    const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(X,W,Z+High*.36),{{11.6,0,Tag},{11.8,1,Tag},{11.8,9,Tag},{11.6,10,Tag}},14);
}
// Clear tanks with something colourful going round in them.
void JuiceBox(FRoom& R,double X,double W,double Z,TArrayView<const C> Dyes)
{
    Batch& M=R.M();const int N=Dyes.Num();const double L=N*17+4;{const FSkin Shell0(M,ESurf::Plastic);R.Block(X-13,X+13,W-L*.5,W+L*.5,Z,Z+15,3,White,White,1.4);}
    for(int I=0;I<N;++I)
    {
        const double A=W+(I-(N-1)*.5)*17;{const FSkin Shine(M,ESurf::Glow);R.Block(X-8,X+9,A-7,A+7,Z+15,Z+33,2.4,Shade(Dyes[I],.92),Shade(Dyes[I],1.1),1);}{const FSkin Shell0(M,ESurf::Plastic);R.Block(X-9,X+10,A-8,A+8,Z+33,Z+37,3,White,White,1.4);R.Slab(X-15.4,X-13,A-2.4,A+2.4,Z+7,Z+12,Ink,.8);}
        R.Go(EGo::Juice,X,A,Z+34,0,1,Dyes[I]);
    }
    const FSkin Metal0(M,ESurf::Metal);R.Slab(X-22,X-13,W-L*.5+2,W+L*.5-2,Z,Z+1.4,Steel,.4);
}
// Half a fruit, or a whole one, on a board.
void FruitBoard(FRoom& R,double X,double W,double Z)
{
    Batch& M=R.M();{const FSkin Wood0(M,ESurf::Wood);R.Block(X-13,X+13,W-17,W+17,Z,Z+2,3,Panel,Shade(Panel,1.06),.8);}const FSkin Shell0(M,ESurf::Plastic);
    for(int I=0;I<3;++I)Lathe(M,R.At(X-6,W-11+I*9,Z+2),{{4.4,0,0xffc21f},{4.4,1.2,0xffc21f},{3.6,1.4,0xfff0a8},{0,1.5,0xffe15c}},10);Ball(M,R.At(X+5,W-9,Z+6.4),V(4.6,5.2,4.6),0xffc21f,8,5);Ball(M,R.At(X+4,W+3,Z+6),V(4.4),0xff9a3a,8,5);for(int I=0;I<7;++I)Ball(M,R.At(X+3+I%3*3,W+9+I/3*3,Z+3.4),V(1.7),0x4a5fc4,6,4);
    const FSkin Metal0(M,ESurf::Metal);R.Slab(X-1,X+1,W+3,W+16,Z+2,Z+2.8,0xe8eef0,.3);
}

// ---------------------------------------------------------------- 奶茶店
void TeaRoom(FRoom& R)
{
    static constexpr C Mains[]={0xff9ebb,0x58cdb0,0xff9660},Seconds[]={0xa98be6,0xffc94a,0x8a5a44};const int N=R.Level,Brand=R.Brand(3);R.Main=Mains[Brand];R.Second=Seconds[Brand];
    R.X0=-24;R.X1=186;R.W0=-128;R.W1=N>1?206:128;R.F=6;R.High=184;R.Round=30;R.Wall=Mix(R.Main,0xfffaf4,.80);R.Band=Mix(R.Main,White,.34);R.Dado=72;R.Lower=EDado::Tiles;R.Skin=Mix(R.Second,White,.84);
    Batch& M=R.M();constexpr double Split=46;const double Far=R.Far();const C Bright=0xfffdf8,Soft0=Mix(R.Second,White,.35);
    Floors(R,R.In0(),R.In1(),R.Near(),Split,EFloor::Checker,0xf6f1ee,0xe9e2e2,24);Floors(R,R.In0(),R.In1(),Split,Far,EFloor::Diamond,0xfffaf5,Mix(R.Main,White,.45),30);
    if(N>1)R.Ports.Add({true,152,62,56,84,White});if(N>1)R.Ports.Add({false,96,66,N>2?92.:70.,78,White});
    if(N>1)Shell(R,{{86,52}});else Shell(R,{{76,42}});

    // The kitchen: a wall of machines, one step, and the counter the street orders at.
    constexpr double Low=70;Cabinet(R,136,R.In1(),-104,Split-4,Low,Bright,0xe6ecee,6,ESide::Front);
    ShelfIn(R,true,-50,Split-6,106,17,Panel);{const FFace B=R.Back();const P Q=R.Along(B,-48,Split-8);Jars(R,B,Q.X,Q.X+(Q.Y-Q.X)*.52,106,9,R.Place.Id);Cups(M,B.At(Q.X+(Q.Y-Q.X)*.76,106,9),3,R.Main,22);}
    MenuBoard(R,true,-54,Split-4,132,176,Mix(R.Second,Ink,.12),0xfff8ee);
    Urn(R,156,-88,Low,R.Main,32);Urn(R,156,-64,Low,R.Second);
    {const FSkin Metal0(M,ESurf::Metal);Lathe(M,R.At(154,-36,Low),{{0,0,Ink},{11,0,Ink},{11,3,Ink},{12,3,Alu},{12.6,17,0xe9eef0},{13.4,17.4,0xe9eef0},{11.6,17.4,Steel},{11.4,13,0x3a2620},{0,13,0x3a2620}},16);for(double E:{-1.,1.})R.Slab(152,156,-36+E*14-2,-36+E*14+2,Low+10,Low+13,Ink,.8);}
    R.Go(EGo::Pearls,154,-36,Low+13);R.Steam(154,-36,Low+22,.34);
    if(R.Sells(10)||R.Sells(11)||R.Sells(45)){TArray<C,TInlineAllocator<4>> Dyes;if(R.Sells(11))Dyes.Add(0xffb52e);if(R.Sells(10))Dyes.Add(0x8f62e0);if(R.Sells(45))Dyes.Add(0xf7a56e);if(Dyes.Num()<2)Dyes.Add(0x7fd4a8);JuiceBox(R,156,2,Low,Dyes);}
    else {const FSkin Metal0(M,ESurf::Metal);CoffeeMachine(M,R.At(156,2,Low),0);}
    // The counter. From the near end: the till, lids and straws, the sealer, what is just ready, and today's best in large.
    const double CA=-9,CB=26,Top=72;CounterIn(R,CA,CB,-104,Split-6,Top,R.Main,Bright,BitFront,BitFront);
    {
        const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(10,-49,Top),{{0,0,White},{5.4,0,White},{5.8,13,White},{5,13,Pale},{0,12,Pale}},10);for(int I=0;I<8;++I){static constexpr C Straws[]={0x12b5a6,0xff6b5b,0xffc53d,0x8b6fe0};Rod(M,R.At(10,-49,Top+4),R.At(10+FMath::Cos(I*2.4)*5,-49+FMath::Sin(I*2.4)*5,Top+24+I%3*2),.9,Straws[I%4],4);}
        // The sealer: a little press, see EGo::Seal.
        R.Block(-4,20,-36,-12,Top,Top+7,3,White,Pale,1.2);R.Slab(12,20,-34,-14,Top+7,Top+42,R.Second,2);R.Block(-3,20,-35,-13,Top+36,Top+47,4,R.Second,Shade(R.Second,1.06),2);const FSkin Shine(M,ESurf::Glow);R.Slab(-3.8,-2.6,-32,-20,Top+39,Top+44,0x9be8ff,.5);R.Slab(-3.8,-2.6,-18,-16,Top+40,Top+43,Coral,.5);
    }
    R.Go(EGo::Seal,5,-24,Top+7);
    {
        const FSkin Tray0(M,ESurf::Plastic);R.Block(-6,18,-8,18,Top,Top+1.8,4,R.Second,Shade(R.Second,1.08),.8);int Shown=0;for(int I=0;I<R.Menu.Num()&&Shown<2;++I)if(R.Stocked[I]){Put(R,R.Menu[I],9,-2+Shown*13,Top+1.8,.92);++Shown;}
    }
    Till(R,10,-76,Top,FaceStreet);R.Over=R.At(0,4,Top+6);R.Gives=1;R.Take=P(-54,4);R.TakeYaw=R.Queue=FaceBack;R.Line={P(-54,-72),P(-70,-80),P(-104,-76),P(-114,-50),P(-114,20),P(-120,58),P(-160,66)};
    if(const int Best=R.Menu.IsValidIndex(R.Special)?R.Special:0;R.Stocked.IsValidIndex(Best)&&R.Stocked[Best]){Lathe(M,R.At(6,30,Top),{{0,0,White},{10,0,White},{10,4,White},{8.6,5,R.Main},{0,5,R.Main}},16);Put(R,R.Menu[Best],6,30,Top+5,1.5);}
    R.Stand(60,-76,FaceStreet,{EAct::Type,EAct::Type,EAct::Serve});R.Stand(62,8,FaceStreet,{EAct::Shake,EAct::Shake,EAct::Serve});R.Stand(104,-40,FaceBack,{EAct::Check,EAct::Wipe});R.Stand(104,8,FaceBack,{EAct::Wipe,EAct::Check});
    // Between kitchen and guests: a low wall with a gap for the staff.
    Partition(R,64,136,Split-5,Split+1,82,R.Second);{const FSkin Shell0(M,ESurf::Plastic);R.Block(72,130,Split-9,Split+5,82.6,93,4,White,White,1.4);}for(int I=0;I<3;++I)Plant(M,R.At(82+I*18,Split-2,91),.34,I==1?Bloom:Shrub,R.Place.Id+I,R.Main);

    // The room.
    if(N==1)
    {
        WallBench(R,false,52,R.In1()-24,Mix(R.Second,White,.12),R.Main,Panel);TableIn(R,34,Far-15,13,White,1);NeonIcon(R,false,116,124,40,1,R.Main);if(!R.Extra(AddScan))PotIn(R,160,64,.72,White,Blades);
        R.Look(150,88,FaceStreet,{EAct::Phone});R.Look(42,66,FaceStreet,{EAct::Wait,EAct::Phone});
    }
    else
    {
        WallBench(R,false,56,R.In1()-22,Mix(R.Second,White,.12),R.Main,Panel);const C Seat0=N>2?Mix(R.Main,White,.12):R.Main;
        for(int I=0;I<2;++I){const double X=84+I*62;TableIn(R,X,142,19,White,I+(N>2?2:0));ChairIn(R,X-6,104,I?70:105,Seat0,N>2?3:0);}
        HangingPlant(M,R.At(R.In1()-28,118,146),1.,R.Place.Id);Hang(R,true,118,170,28,Ink);NeonIcon(R,true,88,132,N>2?46:38,N>2?11:1,R.Main);Picture(R,true,R.W1-42,132,30,38,Panel,Mix(R.Second,White,.5),1,White);
        if(N>2){Rug(R,112,142,56,Mix(R.Main,White,.6),Mix(R.Second,White,.45));for(double X:{74.,130.}){Lantern(M,R.At(X,Far-34,142),1.1,R.Second);Hang(R,false,X,159,34,Ink);R.Light(X,Far-34,130,0xffd9b0,.5);}}
        PotIn(R,14,Far-16,.72,White,Blades);if(N<3){Lantern(M,R.At(R.In1()-34,64,140),1,R.Second);Hang(R,true,64,157,34,Ink);}
        R.Look(40,70,FaceStreet,{EAct::Phone,EAct::Wait});R.Look(34,130,FaceFar,{EAct::Photo});
    }
    Mat(R,14,N>1?86:76,24,N>1?48:38,Mix(R.Second,Ink,.25),R.Second);
    R.Light(70,-30,150,0xffe2c4,1.1);R.Light(80,Split+(Far-Split)*.55,140,0xffdcc0,1.);R.Light(-40,-30,96,0xffd0c0,.6);
    R.Out={P(40,N>1?86:76),P(-40,N>1?86:76)};
    if(R.Extra(AddCooling))Cooling(R,false,N>1?R.In0()+72:R.In1()-52,N>1?168:164);
    if(R.Extra(AddScan)){Kiosk(M,R.At(R.In1()-20,66),0,R.Main,R.Menu);R.Mark(R.In1()-36,R.In1(),46,88);R.Look(R.In1()-70,66,FaceBack,{EAct::Browse});}
    if(R.Extra(AddMember)){MemberBoard(M,R.At(-54,N>1?128:112,-R.F+5),0,R.Second);}
}

// ---------------------------------------------------------------- 便利店
void StoreRoom(FRoom& R)
{
    static constexpr C Mains[]={0x1fa66a,0x2f74d8,0xe84d4d},Seconds[]={0xff8a3d,0xffc53d,0x17b3a2};const int N=R.Level,Brand=R.Brand(3);R.Main=Mains[Brand];R.Second=Seconds[Brand];
    R.X0=-58;R.X1=N>1?214:200;R.W0=-196;R.W1=196;R.F=6;R.High=196;R.Round=14;R.Wall=0xfbf8f1;R.Band=Mix(R.Main,White,.8);R.Dado=0;R.Skin=0xf4f3ee;
    Batch& M=R.M();const double B=R.In1(),Far=R.Far();const TArray<int> Dry=OnShelves(R,{1,2,4,5}),Cold=OnShelves(R,{0,3});
    Floors(R,R.In0(),B,R.Near(),Far,EFloor::Slabs,0xf3f1ea,0xe3e0d6);
    {const FSkin Glaze(M,ESurf::Tile);auto Lane=[&](double XA,double XB,double WA,double WB,C K){const V Q0=R.At(XA,WA,1.1),Q2=R.At(XB,WB,1.1);const V Lo=Q0.ComponentMin(Q2),Hi=Q0.ComponentMax(Q2);M.Quad(V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,Lo.Z),V(Lo.X,Hi.Y,Lo.Z),K);};Lane(20,24,-20,84,R.Main);Lane(24,28,-20,84,R.Second);}
    Shell(R,{{-40,100}},{{66-58,94}});
    // The colours of the chain run round the room under the ceiling.
    for(int I=0;I<2;++I){const FFace F=I?R.Side():R.Back();const P Q=I?R.Along(F,R.X0+66,B):R.Along(F,R.W0+66,Far);const FSkin Lacquer(M,ESurf::Plastic);Pillow(M,F,Q.X,Q.Y,176,185,0,1.6,.8,R.Main,.05);Pillow(M,F,Q.X,Q.Y,168,174,0,1.6,.8,R.Second,.05);}
    // Cold along the back.
    Cooler(R,true,-134,30,128,R.Main,Cold);DoorIn(R,true,70,48,Mix(R.Main,White,.25),140);R.Light(B-60,-60,96,0xdff2ff,.8);
    // Behind the till: shelves for small things, the pictures of the hot food above.
    const double CA=-12,CB=98,WA=96,WB=126,Top=70;
    for(int I=0;I<2;++I){ShelfIn(R,false,CA+18,CB+44,82+I*30,16,White);const FFace F=R.Side();const P Q=R.Along(F,CA+20,CB+42);ShelfRow(R,F,Q.X,Q.Y,82+I*30,8,Dry,R.Place.Id+I*5,1.05);}
    MenuBoard(R,false,CA+34,CB+34,136,166,R.Main,0xfffaf0);
    CounterIn(R,CA,CB,WA,WB,Top,0xffffff,0xf1efe8,BitNear|BitFront,0);{const FSkin Lacquer(M,ESurf::Plastic);const FFace F=Plane(R,CA,CB,WA,WB,0,Top,ESide::Left);Pillow(M,F,3,CB-CA-3,18,34,-.2,1.6,1.2,R.Main,.06);Pillow(M,F,3,CB-CA-3,35.4,41,-.2,1.6,1.2,R.Second,.06);const FFace F0=Plane(R,CA,CB,WA,WB,0,Top,ESide::Front);Pillow(M,F0,3,WB-WA-3,18,34,-.2,1.6,1.2,R.Main,.06);Pillow(M,F0,3,WB-WA-3,35.4,41,-.2,1.6,1.2,R.Second,.06);}
    Till(R,40,113,Top,FaceNear);HotBox(R,78,111,Top,47,R.Has(47)||(!R.Sells(47)&&!R.Shut));
    {
        // Lollipops, and the pot that smells through the whole shop.
        const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(8,103,Top),{{0,0,R.Second},{6,0,R.Second},{6.6,9,R.Second},{0,10,White}},10);for(int I=0;I<9;++I){static constexpr C Sweet[]={0xff6b8a,0xffc53d,0x8b6fe0,0x4fc3f0,0x7cd06a};const V Foot=R.At(8+FMath::Cos(I*2.4)*3.6,103+FMath::Sin(I*2.4)*3.6,Top+8),Tip=R.At(8+FMath::Cos(I*2.4)*7,103+FMath::Sin(I*2.4)*7,Top+18+I%3*3);Rod(M,Foot,Tip,.5,White,4);Ball(M,Tip,V(2.7),Sweet[I%5],7,4);}
        const FSkin Metal0(M,ESurf::Metal);R.Block(-8,16,109,125,Top,Top+11,3,Alu,Steel,1);const FSkin Broth(M,ESurf::Glow);R.Slab(-5,13,111,123,Top+10.4,Top+11.6,0xc98a45,.4);const FSkin Food(M,ESurf::Skin);static constexpr C Bits[]={0xf2e2b8,0xc9793f,0xf6f1e6,0x9a6a3a};for(int I=0;I<8;++I)Ball(M,R.At(-2+(I%4)*4.4,114+(I/4)*5.4,Top+12.4),V(2.1,2.1,1.7),Bits[I%4],6,4);
    }
    R.Steam(4,117,Top+18,.3);R.Over=R.At(64,101,Top+6);R.Take=P(76,64);R.TakeYaw=FaceFar;
    R.Stand(34,154,FaceNear,{EAct::Serve,EAct::Type});R.Stand(82,154,FaceNear,{EAct::Serve});R.Stand(124,-40,FaceBack,{EAct::Stack,EAct::Check});R.Stand(38,-96,FaceBack,{EAct::Stack,EAct::Check});
    // The shelf in the middle.
    Rack(R,82,-66,N>1?142:126,true,3,Dry,R.Place.Id);
    // Noodles at the window, with a view.
    {
        const double WA0=-178,WB0=-100;const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));R.Slab(-43,-19,WA0,WB0,66,70,Panel,1.6);const FSkin Metal0(M,ESurf::Plastic);for(double W:{WA0+5,WB0-5})R.Slab(-33,-29,W-2,W+2,0,66,Ink,1);R.Mark(-46,-20,WA0,WB0);
        const int Seats0=2;for(int I=0;I<Seats0;++I)ChairIn(R,4,-160+I*42,FaceStreet,I%2?R.Second:R.Main,2);
        if(R.Has(2)||!R.Sells(2)){Put(R,2,-30,-139,70,1.);}{const FSkin Shell0(M,ESurf::Plastic);Lathe(M,R.At(-34,-108,70),{{0,0,White},{4.6,0,White},{5,9,White},{4.4,9,Pale},{0,8,Pale}},9);for(int I=0;I<5;++I)Rod(M,R.At(-34,-108,74),R.At(-34+FMath::Cos(I*2.4)*3.4,-108+FMath::Sin(I*2.4)*3.4,88),.6,0xd9b27a,4);}
    }
    // Ice cream at the near wall, open to look into.
    {
        const double XA=66,XB=138,WA0=R.Near()+3,WB0=WA0+34;const FSkin Shell0(M,ESurf::Plastic);R.Slab(XA+3,XB-3,WA0+3,WB0-3,0,6,Ink,1);R.Block(XA,XB,WA0,WB0,5,48,6,White,Pale,2);const V A=R.At(XA,WA0,46),D=R.At(XB,WB0,52);Loop(M,A.ComponentMin(D),A.ComponentMax(D),6,1.4,3,R.Second,R.Second);
        const FFace F=Plane(R,XA,XB,WA0,WB0,0,48,ESide::Front);SignIcon(M,F,17,27,.5,19,13,R.Main);{const FSkin Shine(M,ESurf::Glow);R.Slab(XA+4,XB-4,WA0+4,WB0-4,47,48.8,0xd7f0fb,.4);}
        static constexpr C Treats[]={0xf0708f,0xf2c14a,0x7a4a35,0x70c9a6,0xf6efe0,0xef8347};for(int I=0;I<15;++I)Soft(M,R.At(XA+11+(I%5)*12.4,WA0+9+(I/5)*8.4,50.6),V(9,6.4,3),Treats[(I%5+(I/5)*2)%6],FRotator(0,(I*37)%30-15.,0),1.2);R.Mark(XA,XB,WA0,WB0);
    }
    // Baskets and umbrellas at the door.
    {
        const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<5;++I){const V A=R.At(-42,26,2+I*5),D=R.At(-18,58,14+I*5);Loop(M,A.ComponentMin(D),A.ComponentMax(D),4,0,1.8,I%2?R.Main:Shade(R.Main,.92),R.Main);}for(double E:{-1.,1.})Pipe(M,{R.At(-30+E*3,30,34),R.At(-30+E*9,34,43),R.At(-30+E*9,50,43),R.At(-30+E*3,54,34)},1.1,Ink,4);R.Mark(-44,-18,24,60);
        if(R.Has(5)||!R.Sells(5)){Lathe(M,R.At(-31,76,0),{{0,0,Ink},{9,0,Ink},{9.4,22,Ink},{8.4,22,Shade(Ink,1.2)},{8,3,Shade(Ink,.8)},{0,3,Ink}},10);for(int I=0;I<4;++I)Ware(M,5,R.At(-31+FMath::Cos(I*1.6)*3.6,76+FMath::Sin(I*1.6)*3.6,3),1.15,I*90.);R.Mark(-41,-21,66,86);}
    }
    Mat(R,-28,-40,28,84,Mix(Ink,R.Main,.25),Ink);
    if(N>1)
    {
        // Coffee to go in the corner behind the till, more shelves on the way to the store room.
        Cabinet(R,B-38,B,116,Far,62,0xffffff,0xe6ecee,3,ESide::Front);CoffeeMachine(M,R.At(B-20,142,62),0);Cups(M,R.At(B-22,172,62),1,R.Main,24);ShelfIn(R,true,108,Far-6,112,16,Panel);{const FFace F=R.Back();const P Q=R.Along(F,112,Far-8);Jars(R,F,Q.X,Q.Y,112,8,R.Place.Id+2);}
        R.Light(B-30,150,130,LampWarm,.4);
    }
    else {ShelfIn(R,true,108,Far-6,66,20,White);ShelfIn(R,true,108,Far-6,102,20,White);const FFace F=R.Back();const P Q=R.Along(F,111,Far-9);ShelfRow(R,F,Q.X,Q.Y,66,10,Dry,R.Place.Id+3,1.15);ShelfRow(R,F,Q.X,Q.Y,102,10,Cold,R.Place.Id+4,1.15);for(int I=0;I<2;++I)Carton(M,R.At(B-22,124+I*30,I?0:0),V(28,26,22),R.Yaw(4-I*9),0xcf9f66);Carton(M,R.At(B-22,126,22),V(24,24,18),R.Yaw(-7));R.Mark(B-38,B,108,170);}
    if(N>2)NeonIcon(R,true,146,150,30,1,R.Main);
    if(R.Extra(AddScan)){Kiosk(M,R.At(-28,156),R.Yaw(FaceFar),R.Main,R.Menu);R.Mark(-46,-14,138,176);R.Look(-26,110,FaceFar,{EAct::Browse});}
    if(R.Extra(AddMember)){MemberBoard(M,R.At(-30,-82),0,R.Second);R.Mark(-42,-20,-96,-70);}
    R.Look(118,-108,FaceBack);R.Look(120,-52,FaceBack);R.Look(118,4,FaceBack);R.Look(38,-104,FaceBack);R.Look(40,-60,FaceBack);R.Look(100,-146,FaceNear);
    R.Queue=FaceFar;R.Line={P(36,66),P(34,14),P(2,-26),P(-48,-40),P(-104,-50),P(-168,-60)};R.Out={P(34,-32),P(-46,-40),P(-86,-40)};
    R.Light(30,30,150,0xfff0dc,1.2);R.Light(60,-120,150,0xfff0dc,1.);R.Light(-90,-40,90,0xfff0dc,.7);
    if(R.Extra(AddCooling))Cooling(R,true,146,N>1?150:158);
}

// ---------------------------------------------------------------- 礼品店
void ClawMachine(FRoom& R,double X,double W,C K,int Seed)
{
    static constexpr C Fuzz[]={0xd9a066,0xf3e3c8,0xffb6c8,0x9fc8f5,0xc9e6b0,0xffd27a};Batch& M=R.M();{const FSpot Box0(M,R.At(X,W));{const FSkin Shell0(M,ESurf::Plastic);RoundBox(M,V(-22,-22,0),V(22,22,46),5,2.4,K,Shade(K,1.06));RoundBox(M,V(-23,-23,98),V(23,23,116),5,2.4,K,Shade(K,1.08));for(double A:{-1.,1.})for(double B:{-1.,1.})Soft(M,V(A*20,B*20,72),{3.4,3.4,56},Alu,FRotator::ZeroRotator,1);RoundBox(M,V(-31,-20,38),V(-20,20,47),3,2,White,White);
            Rod(M,V(-26,-9,46),V(-27,-9,54),1.2,Ink,5);Ball(M,V(-27.2,-9,56),V(3),Coral,8,5);Ball(M,V(-26,8,47.4),V(3.4,3.4,1.8),Yellow,8,4);Soft(M,V(-22.4,8,20),{2,14,16},Ink,FRotator::ZeroRotator,1);}
        const FFace F=SideOf(V(-23,-23,98),V(23,23,116),ESide::Front);const FSkin Shine(M,ESurf::Glow);Pillow(M,F,3,43,3,15,0,1.4,2,White,.05);SignIcon(M,F,23,9,1.8,12,10,Coral);M.Quad(V(-19,-19,46.6),V(19,-19,46.6),V(19,19,46.6),V(-19,19,46.6),0xfff2d8);Soft(M,V(0,0,96),{34,34,2},0xfff2d0,FRotator::ZeroRotator,.6);}
    for(int I=0;I<7;++I){const double T=I*2.4;Plush(M,R.At(X+(I?FMath::Cos(T)*11:2),W+(I?FMath::Sin(T)*11:0),I>4?55:47),T*57,.32,Fuzz[(I+Seed)%6]);}
    R.Runs.Add({EGo::Claw,R.At(X,W,48),0,1,Fuzz[(Seed+3)%6],Seed});R.Mark(X-26,X+22,W-22,W+22);R.Light(X-30,W,80,0xfff0d0,.45);
}
// The second present next door: whoever does not want to buy a bear can try to win one. Nobody is sent in, the table outside stands before its door.
void Arcade(FRoom& R)
{
    const FBox& H=R.Halls[1];FRoom Q=R;Q.X0=H.Min.X;Q.X1=H.Max.X;Q.W0=FMath::Min(R.Y*H.Min.Y,R.Y*H.Max.Y);Q.W1=FMath::Max(R.Y*H.Min.Y,R.Y*H.Max.Y);Q.F=H.Min.Z;Q.High=H.Max.Z-H.Min.Z;Q.Ports.Reset();Q.Round=12;Q.Slope=30;Q.Dado=0;Q.Wall=0xdff0ff;Q.Band=0xdff0ff;Q.Skin=0x9fc8f5;Q.Trim=White;Q.Main=Yellow;
    const double B=Q.In1(),A=Q.In0(),Far=Q.Far(),Near0=Q.Near(),Mid=(Q.W0+Q.W1)*.5;Batch& M=Q.M();Floors(Q,A,B,Near0,Far,EFloor::Diamond,0xfffaf0,0xffd97a,26);Shell(Q,{{Mid,84}});ClawMachine(Q,B-24,Near0+28,Coral,R.Place.Id);ClawMachine(Q,B-24,Near0+82,Teal,R.Place.Id+1);
    {const FFace F=Q.Side();const P E=Q.Along(F,A+26,B-54);for(int I=0;I<2;++I){ShelfIn(Q,false,A+26,B-54,48+I*36,18,White);static constexpr C Fuzz[]={0xffb6c8,0x9fc8f5,0xd9a066};for(int J=0;J<3;++J)Plush(M,F.At(FMath::Lerp(E.X+11,E.Y-11,J*.5),48+I*36,9),FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X)),.46,Fuzz[(I+J)%3]);}}
    NeonIcon(Q,true,Mid,Q.High-20,26,10,Coral);Mat(Q,A+4,Mid,20,66,Yellow,0xe0a53a);Q.Light(110,Mid,110,0xffe8cc,.8);
    // Back to the measures of the shop itself, keeping what was added.
    Q.X0=R.X0;Q.X1=R.X1;Q.W0=R.W0;Q.W1=R.W1;Q.F=R.F;Q.High=R.High;Q.Round=R.Round;Q.Slope=R.Slope;Q.Dado=R.Dado;Q.Wall=R.Wall;Q.Band=R.Band;Q.Skin=R.Skin;Q.Trim=R.Trim;Q.Main=R.Main;R=MoveTemp(Q);
}
void GiftRoom(FRoom& R)
{
    static constexpr C Ribbons[]={Coral,Teal,0x8a74e0};const int N=R.Level;R.Main=Ribbons[R.Brand(3)];R.Second=Yellow;R.Wall=0xfff5ec;R.Band=Mix(R.Main,White,.62);R.Dado=60;R.Lower=EDado::Plain;R.Trim=White;R.Skin=0xfff8f2;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),A=R.In0(),Far=R.Far(),Near0=R.Near(),Mid=(R.W0+R.W1)*.5;Floors(R,A,B,Near0,Far,EFloor::Diamond,0xfffaf2,Mix(R.Main,White,.42),30);R.Ports.Add({false,A+64,74,70,64,White});Shell(R,{{Mid+28,92}},{{R.X0+70,76}});
    // Shelves up to the light at the back: jars, cards, shells, whatever is on sale.
    const TArray<int> Small=OnShelves(R,{28,29,30,26});for(int I=0;I<3;++I){ShelfIn(R,true,Near0+50,Far-52,40+I*36,20,White);const FFace F=R.Back();const P Q=R.Along(F,Near0+52,Far-54);ShelfRow(R,F,Q.X,Q.Y,40+I*36,10,Small,R.Place.Id+I*3,I==0?1.25:1.15);}
    {const FFace F=R.Back();const P Q=R.Along(F,Near0+50,Far-52);const FSkin Shine(M,ESurf::Glow);for(int I=1;I<3;++I)Pillow(M,F,Q.X+3,Q.Y-3,36+I*36,36.9+I*36,15,18,.4,0xffe6bd,.1);R.Mark(B-22,B,Near0+48,Far-50);}
    NeonIcon(R,true,Mid-4,156,34,4,R.Main);
    // T-shirts on a rail, chimes that hang in the window, the toy table.
    {
        const double W0=Far-22;{const FSkin Metal0(M,ESurf::Metal);Pipe(M,{R.At(A+62,W0,0),R.At(A+62,W0,118),R.At(A+138,W0,118),R.At(A+138,W0,0)},1.7,Alu,6);for(double X:{A+62,A+138})R.Slab(X-2,X+2,W0-12,W0+12,0,3,Alu,1);}if(!R.Sells(24)||R.Has(24))for(int I=0;I<6;++I){static constexpr C Dyes[]={0x3a8ff0,Coral,Yellow,White,Teal,0x8a74e0};Garment(M,R.At(A+68+I*12.5,W0,116),0,Dyes[(I+R.Place.Id)%6],R.Yaw(90),1.4);}R.Mark(A+58,A+142,W0-14,Far);
    }
    if(!R.Sells(26)||R.Has(26)){const FSkin Metal0(M,ESurf::Metal);Pipe(M,{R.At(A+20,Far,150),R.At(A+20,Far-52,154)},1.4,Ink,5);for(int I=0;I<2;++I)Ware(M,26,R.At(A+20,Far-20-I*28,112),1.05,0);}
    {
        const double X=A+60,W0=Mid-34;{const FSkin Wood0(M,ESurf::Wood);Lathe(M,R.At(X,W0,0),{{26,0,White},{26,3,White},{5,6,White},{5,32,White},{36,35,Panel},{36,39,Shade(Panel,1.08)},{16,39,White},{16,54,White},{18,55,Panel},{18,58,Shade(Panel,1.08)},{0,58,Shade(Panel,1.08)}},22);}static constexpr C Fuzz[]={0xd9a066,0xf3e3c8,0xffb6c8,0x9fc8f5,0xc9e6b0};for(int I=0;I<6;++I){const double T=I*PI/3+.3;Plush(M,R.At(X+FMath::Cos(T)*26,W0+FMath::Sin(T)*26,39),FMath::RadiansToDegrees(T*R.Y)+180,.48,Fuzz[I%5]);}Plush(M,R.At(X,W0,58),R.Yaw(8),.78,Fuzz[R.Place.Id%5]);R.Mark(X-30,X+30,W0-30,W0+30);
    }
    // Pearls under glass, cards by the door, the chair one may try.
    {
        const double X=A+118,W0=Near0+44;{const FSkin Shell0(M,ESurf::Plastic);R.Block(X-14,X+14,W0-18,W0+18,0,54,4,0x2f4fae,0x2f4fae,1.4);for(double E:{-1.,1.})for(double S0:{-1.,1.})R.Slab(X+E*12.6-.8,X+E*12.6+.8,W0+S0*16.6-.8,W0+S0*16.6+.8,54,88,0xffd98a,.4);R.Slab(X-14,X+14,W0-18,W0+18,87,90,0xffd98a,1);}{const FSkin Shine(M,ESurf::Glow);R.Slab(X-11,X+11,W0-15,W0+15,54,54.8,0xffeccb,.3);}if(!R.Sells(27)||R.Has(27))Ware(M,27,R.At(X,W0,55),1.2,0);R.Light(X-16,W0,84,0xfff0cf,.4);R.Mark(X-14,X+14,W0-18,W0+18);
    }
    CardRack(M,R.At(A+18,Near0+20),R.Yaw(-12),R.Place.Id);R.Mark(A+8,A+28,Near0+8,Near0+32);if(!R.Sells(25)||R.Has(25)){CampChair(M,R.At(A+104,Near0+92),R.Yaw(-20),0xff8a3d);R.Mark(A+88,A+120,Near0+76,Near0+108);}
    // The desk where things are wrapped.
    const double WA=Far-74,WB=Far-34;(void)WB;CounterIn(R,A+146,A+172,WA-22,Far-26,70,R.Main,White,BitFront,BitFront);Screen(M,R.At(A+160,WA-6,70),R.Yaw(FaceStreet),R.Main);R.Till=R.At(A+160,WA-6,88);R.Over=R.At(A+152,WA+18,76);{const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<3;++I){const FSpot Roll(M,R.At(A+164,Far-36+I*0,74+I*0),FRotator(90,R.Yaw(20),0));(void)Roll;}Soft(M,R.At(A+158,WA+20,77),V(16,18,13),Mix(R.Main,White,.5),FRotator(0,8,0),1.4);Soft(M,R.At(A+158,WA+20,77),V(16.6,3.6,13.6),R.Second,FRotator(0,8,0),.6);for(double E:{-1.,1.})M.Oval(R.At(A+158,WA+20+E*4,85.4),V(2.4,4.6,2.4),R.Second,7,4);}
    R.Stand(B-28,WA-4,FaceStreet,{EAct::Type,EAct::Serve});R.Stand(B-60,Mid-30,FaceBack,{EAct::Stack,EAct::Check});R.Gives=0;R.Queue=R.TakeYaw=FaceBack;R.Take=P(A+116,WA+18);R.Line={P(A+116,WA-8),P(A+76,Mid+28),P(A+20,Mid+28),P(A-40,Mid+28),P(A-90,Mid+30)};
    R.Look(B-52,Mid-62,FaceBack);R.Look(B-52,Mid-14,FaceBack);R.Look(A+14,Mid-28,FaceBack,{EAct::Browse,EAct::Admire});R.Look(A+100,Far-52,FaceFar);R.Look(A+50,Near0+30,FaceNear,{EAct::Browse,EAct::Photo});
    if(R.Halls.Num()>1)Arcade(R);Mat(R,A+6,Mid+28,24,78,Mix(R.Main,White,.3),R.Main);R.Out={P(A+40,Mid+28),P(A-14,Mid+28),P(A-54,Mid+28)};R.Light(60,Mid,140,0xffe8cc,1.1);R.Light(130,Mid+20,140,0xffe8cc,.9);if(N>1)WallLights(R,0xffd9a0);
    if(R.Extra(AddCooling))Cooling(R,false,B-34,160);if(R.Extra(AddScan))Kiosk(M,R.At(A+16,Far-24),0,R.Main,R.Menu);if(R.Extra(AddMember))MemberBoard(M,R.At(R.X0-28,Mid+92,0),0,R.Main);
}
}

bool Known(int Kind){switch(Kind){case JuiceBar:case Market:case Bakery:case Cafe:case Kitchen:case Barbecue:case GiftShop:case SurfShop:case ParcelStation:case Inn:case Hotel:case Museum:return true;default:return false;}}
void Furnish(FRoom& R)
{
    switch(R.Kind)
    {
    case JuiceBar:TeaRoom(R);break;
    case Market:StoreRoom(R);break;
    case GiftShop:GiftRoom(R);break;
    case Bakery:Bakery0(R);break;
    case Cafe:Cafe0(R);break;
    case Kitchen:Diner0(R);break;
    case Barbecue:Grill0(R);break;
    case SurfShop:Surf0(R);break;
    case ParcelStation:Parcel0(R);break;
    case Inn:Inn0(R);break;
    case Hotel:Hotel0(R);break;
    case Museum:Aquarium0(R);break;
    default:break;
    }
    if(R.Extra(AddSeats))ExtraSeats(R);if(R.Extra(AddLights))WallLights(R);
}
void Running(Batch& M,const FRoom& R,double T)
{
    const FTransform Old=M.Frame;
    for(const auto& G:R.Runs)
    {
        M.Frame=Old;M.Local(G.At,FRotator(0,G.Yaw,0),G.Size);const double S=T+G.Seed*1.7;
        switch(G.What)
        {
        case EGo::Seal:
        {
            // A cup slides in, the press comes down, the light turns green.
            const double Q=FMath::Fmod(S,2.6)/2.6,Down=FMath::Clamp(FMath::Min((Q-.30)/.12,(.62-Q)/.14),0.,1.),In=FMath::Clamp(Q<.5?Q/.2:(1-Q)/.2,0.,1.);
            {const FSkin Shell0(M,ESurf::Plastic);Lathe(M,V(-9+9*In,0,0),{{0,0,0xc99566},{4,0,0xc99566},{4.8,6,0xd8a878},{5.4,14,0xd8a878},{5.6,14,Q>.46?R.Main:White},{5.6,14.8,Q>.46?R.Main:White},{0,15,Q>.46?R.Main:White}},9);}
            {const FSkin Metal0(M,ESurf::Metal);Lathe(M,V(0,0,29-13.4*Down),{{0,0,Alu},{6.6,0,Alu},{6.6,3,Alu},{2,4,Alu},{2,14,Alu},{0,14,Alu}},9);}
            const FSkin Shine(M,ESurf::Glow);Spark(M,V(-8.6,8.6,37),1.4,Q>.46&&Q<.8?0x7cff9a:0xffc53d);break;
        }
        case EGo::Pearls:
        {
            const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<9;++I){const double A=I*2.4+S*.5,U=FMath::Max(0.,FMath::Sin(S*3.4+I*1.9));Ball(M,Rad(A,2.4+I*.85,.6+U*1.6),V(1.5),0x3a2620,5,3);}
            const FSkin Metal0(M,ESurf::Metal);const V Foot=Rad(S*1.5,5,0);Rod(M,Foot,Foot*.4+V(-7,0,22),.8,Alu,5);break;
        }
        case EGo::Juice:
        {
            const FSkin Shell0(M,ESurf::Plastic);const double A=S*2.2;Rod(M,V(0,0,3),V(0,0,-14),.7,White,4);for(int I=0;I<2;++I)Soft(M,V(-8.7,0,-10)+V(0,FMath::Sin(A+I*PI)*4.4,FMath::Cos(A+I*PI)*2.6+2),{.6,2.6,1.6},Mix(G.Paint,0xffffff,.55),FRotator::ZeroRotator,.2);break;
        }
        case EGo::Stir:
        {
            // The hook goes round, the dough goes with it.
            const double A=S*5.2;const FSkin Skin0(M,ESurf::Skin);M.Oval(Rad(A,3.4,-1+FMath::Sin(S*6)*.8),V(8.6,7.8,4.4),0xf6e3c0,8,4);const FSkin Metal0(M,ESurf::Metal);Pipe(M,{V(0,0,30),V(0,0,14),Rad(A,4.6,8),Rad(A+.9,5.4,1)},1.3,Alu,5);break;
        }
        case EGo::Flame:
        {
            const FSkin Fire(M,ESurf::Glow);const double Flare=FMath::Max(0.,FMath::Sin(S*.9))>.93?1.:0.;for(int I=0;I<8;++I){const double A=I*PI*.25,H=7+5*FMath::Abs(FMath::Sin(S*9+I*2.1))+3*FMath::Sin(S*17+I)+Flare*9;Lathe(M,Rad(A,14+Flare*3),{{3.6,0,0xffc04a},{2.6,H*.45,0xff8a2b},{0,H,0xff5226}},5);}
            break;
        }
        case EGo::Wok:
        {
            // Up in the air and down again, and the ladle that sends it there.
            const double Q=FMath::Frac(S*.62),Up=FMath::Sin(PI*FMath::Clamp((Q-.35)/.6,0.,1.));static constexpr C Food[]={0xe8623c,0x7fb04a,0xf2c04c,0xf6e3c4,0xf2914c,0xd8452e};const FSkin Food0(M,ESurf::Skin);
            for(int I=0;I<9;++I){const double A=I*2.4+FMath::FloorToDouble(S*.62)*1.3,Far0=4+I*1.2,High=(4+I*5%8)*Up;Soft(M,Rad(A,Far0*(1-.12*Up),2+High),{6,5,3},Food[I%6],FRotator(High*16,I*47,High*9),1.2);}
            const FSkin Metal0(M,ESurf::Metal);const V Tip=Rad(S*3.9,7,3);Rod(M,Tip,Tip+V(26,5,22),.9,Alu,5);Ball(M,Tip,V(4,3.4,1.4),Alu,8,4);break;
        }
        case EGo::Oven:
        {
            // Pale and flat at first, then round and brown. Local -X is the way out of the oven.
            const FSkin Crust(M,ESurf::Skin);const double L=46;for(int I=0;I<4;++I){const double Q=FMath::Fmod(S/11.+I*.02,1.),Rise0=FMath::Lerp(.55,1.,FMath::SmoothStep(0.,.7,Q));M.Oval(V(-1,(I-1.5)*L/4.4,3.4*Rise0+.4),V(1.6,4.7*(.9+.1*Rise0),3.8*Rise0),Mix(0xf4dcae,0xb96a26,FMath::SmoothStep(.15,.95,Q)),8,4);}
            const FSkin Shine(M,ESurf::Glow);Soft(M,V(-.4,0,-.6+.3*FMath::Sin(S*5)),{.6,L,1.4},0xffd070,FRotator::ZeroRotator,.2);break;
        }
        case EGo::Pour:
        {
            const double Q=FMath::Fmod(S,6.)/6.;const FSkin Shell0(M,ESurf::Plastic);const double Fill=FMath::Clamp(Q/.62,0.,1.);if(Q<.9){Lathe(M,V(0,0,-10),{{0,0,White},{3.4,0,White},{4.4,6.4,White},{3.8,6.4,0x6a4028},{0,1.4+4.6*Fill,0x7a4a30}},9);if(Q>.05&&Q<.62)for(double E:{-1.1,1.1})Rod(M,V(0,E,5),V(0,E,-6+4*Fill),.55,0x5a3420,4);}
            break;
        }
        case EGo::Belt:
        {
            // Local +X is where they go. They ride in from the store room and are taken off at the desk.
            const double Long=G.Size*100;M.Frame=Old;M.Local(G.At,FRotator(0,G.Yaw,0),1);const int Count=FMath::Max(2,int(Long/44));static constexpr C Cards[]={0xcf9f66,0xe6bf8a,0xf2ead8,0xd9ab72};
            for(int I=0;I<Count;++I){const double X=FMath::Fmod(S*22+I*Long/Count,Long);const int K=FMath::FloorToInt((S*22+I*Long/Count)/Long)*5+I*3;const double Pop=FMath::Min(1.,FMath::Min(X/9,(Long-X)/9));if(Pop<.05)continue;Carton(M,V(X,(K%3-1)*2.,0),V(18+K%3*4,20+K%4*2,(12+K%4*4)*Pop),K*13%18-9.,Cards[K&3]);}
            break;
        }
        case EGo::Bubbles:
        {
            const FSkin Shine(M,ESurf::Glow);const double High=G.Size*100;M.Frame=Old;M.Local(G.At,FRotator::ZeroRotator,1);for(int I=0;I<9;++I){const double Q=FMath::Frac(S*.24+I/9.);Spark(M,V(FMath::Sin(S*2+I*1.9)*3,FMath::Cos(S*1.7+I*2.3)*5+I%3*4-4,Q*High),1.1+I%3*.55,0xe6fafd);}break;
        }
        case EGo::Disc:
        {
            // A ray that glides round the pool.
            const double Far0=G.Size;M.Frame=Old;M.Local(G.At,FRotator::ZeroRotator,1);const double A=S*.6;const FSpot Ray(M,Rad(A,Far0*1.05,1.2),FMath::RadiansToDegrees(A)+90);const FSkin Shell0(M,ESurf::Plastic);const double Flap0=FMath::Sin(S*3.1)*3;
            for(double E:{-1.,1.}){M.Tri(V(9,0,1.4),V(-6,E*13,1.4+Flap0),V(-8,0,1.4),G.Paint);M.Tri(V(9,0,1.4),V(-8,0,1.4),V(-6,E*13,1.4+Flap0),G.Paint);}M.Oval(V(0,0,1.6),V(8.6,5,2),Shade(G.Paint,1.08),9,4);Rod(M,V(-8,0,1.4),V(-22,FMath::Sin(S*2)*3,1),.9,Shade(G.Paint,.85),4,.2);for(double E:{-1.,1.})Spark(M,V(5.4,E*2.4,3.2),.9,Ink);break;
        }
        case EGo::Press:
        {
            // Jellyfish: a bell that closes and opens, threads that follow.
            for(int I=0;I<4;++I)
            {
                const double Q=S*.5+I*1.7,Beat0=FMath::Sin(Q*3.2),Z=12+I*22+6*FMath::Sin(Q*.8),A=I*2.1+Q*.2;const V At=Rad(A,6.6,Z);const FSkin Shine(M,ESurf::Glow);const double R0=5.4+Beat0*.7,H=4.6-Beat0*.6;const C K=I%2?C(0xffd3f2):G.Paint;Lathe(M,At,{{0,H,White},{R0*.6,H*.86,K},{R0,H*.3,K},{R0*.94,-.6,Shade(K,.92)},{0,.4,Shade(K,.9)}},9);
                for(int J=0;J<4;++J){const double Round=J*PI*.5+Q*.3;Worm(M,{{At+Rad(Round,2.6),.5,K},{At+Rad(Round,2.8+Beat0*.6,-5),.45,K},{At+Rad(Round,2.2-Beat0*.8,-10),.1,K}},3);}
            }
            break;
        }
        case EGo::Fish:
        {
            // Size is half the length of the tank, Seed its height. Everybody in it has a lane of their own.
            const double Half=G.Size,High=G.Seed;M.Frame=Old;M.Local(G.At,FRotator(0,G.Yaw,0),1);static const FIntPoint Usual[]={{20,520},{5,240},{9,300},{12,260},{24,320},{5,210}};const FIntPoint* Who=R.Fish.Num()?R.Fish.GetData():Usual;const int Count=R.Fish.Num()?R.Fish.Num():6,Shown=FMath::Min(Count,9);const double T0=T;
            for(int I=0;I<Shown;++I)
            {
                const int K=(I+FMath::FloorToInt(T0/38.)*(Count>9?3:0))%Count;const FIntPoint Q=Who[K];const double Size=36+FMath::Min(40.,Q.Y*.034),Pace=.16+.05*Noise(I,1,17),Ph=T0*Pace+I*1.9,X=FMath::Sin(Ph)*(Half-Size*.62-6),Way=FMath::Cos(Ph)>=0?0:180,Turn0=FMath::Clamp(FMath::Abs(FMath::Cos(Ph))/.32,0.,1.),Z=-High*.5+High*(.24+.62*(I+.5)/Shown)+3*FMath::Sin(T0*.7+I*2);
                FFishPose Pose;Pose.Fine=false;Pose.Swim=T0*(5+I%3)+I*2;Pose.Fins=T0*3+I;Pose.Curl=(1-Turn0)*.7;const double Yaw=Way==0?FMath::Lerp(90.,0.,Turn0)*(FMath::Sin(Ph)<0?1:-1)*-1:180+FMath::Lerp(90.,0.,Turn0)*(FMath::Sin(Ph)<0?1:-1);
                DrawFish(M,Q.X,FTransform(FRotator(FMath::Cos(T0*.7+I*2)*5,Yaw,LiesFlat(Q.X)?-58:0),V(X,(I%3-1)*13.,Z)),Size,Pose);
            }
            break;
        }
        case EGo::Claw:
        {
            // Over there, down, a grip, up again, back to the corner, and it slips. As usual.
            const double Q=FMath::Fmod(S*.105+G.Seed*.37,1.),Turn0=FMath::FloorToDouble(S*.105+G.Seed*.37);const double A=Noise(int(Turn0),G.Seed,5)*2*PI;const V Home(-9,-10,0),Aim=Rad(A,7);auto Ease=[](double T0){T0=FMath::Clamp(T0,0.,1.);return T0*T0*(3-2*T0);};
            const double Go=Ease(Q/.22)-Ease((Q-.62)/.2),Down0=Ease((Q-.26)/.14)-Ease((Q-.46)/.14),Grip=Ease((Q-.40)/.05)-Ease((Q-.72)/.04);V At=FMath::Lerp(Home,Aim,Go);const double Z=36-19*Down0;
            const FSkin Metal0(M,ESurf::Metal);Rod(M,V(At.X,At.Y,46),V(At.X,At.Y,Z+4),.6,Steel,4);Lathe(M,V(At.X,At.Y,Z),{{0,0,Alu},{3.4,1,Alu},{3.4,4,Alu},{1,6,Steel}},8);for(int J=0;J<3;++J){const double T1=J*2.094+.5,Out=FMath::Lerp(7.,3.6,Grip);Pipe(M,{V(At.X,At.Y,Z+1)+Rad(T1,2.4),V(At.X,At.Y,Z-3)+Rad(T1,Out),V(At.X,At.Y,Z-8)+Rad(T1,Out*.55)},.8,Alu,4);}
            if(Grip>.5&&Q>.44)Plush(M,V(At.X,At.Y,Z-15),0,.3,G.Paint);break;
        }
        default:break;
        }
    }
    M.Frame=Old;
}
}
