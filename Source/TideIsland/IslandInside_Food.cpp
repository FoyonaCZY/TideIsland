#include "IslandInsideKit.h"

// Where it smells good: bakery, cafe, seafood diner, grill. Same order as in IslandInside_Shops.cpp: colours, floor, walls, furniture
// from the back to the front, then the people.
namespace Tide::Inside
{
namespace
{
constexpr double ToStreet=180,ToBack=0,ToFar=90,ToNear=-90;
constexpr int SideFront=1<<ESide::Front,SideNear=1<<ESide::Left;

// Glass on a cabinet, two lit shelves with what is on sale. Open to the street.
void CakeCase(FRoom& R,double XA,double XB,double WA,double WB,double High,C Body,TArrayView<const int> Own)
{
    Batch& M=R.M();constexpr double Base=34;const double Mid=(WA+WB)*.5;(void)Mid;CounterIn(R,XA,XB,WA,WB,Base,Body,Shade(Body,1.1),0,SideFront);
    {const FSkin Shell0(M,ESurf::Plastic);R.Slab(XA-1,XB+1,WA-1,WB+1,High-3.4,High,White,1.4);R.Slab(XA+3,XB-1,WA+2,WB-2,Base+21,Base+22.4,0xeaf4f6,.4);for(double X:{XA+1.,XB-1.})for(double W:{WA+1.,WB-1.})R.Slab(X-1,X+1,W-1,W+1,Base,High-3,Alu,.6);R.Slab(XB-2,XB,WA+1,WB-1,Base,High-3,0xe6eef0,.4);}
    {const FSkin Shine(M,ESurf::Glow);R.Slab(XA+3,XB-3,WA+3,WB-3,Base,Base+.8,0xffe6bd,.3);R.Slab(XA+2,XA+4,WA+3,WB-3,High-5,High-3.6,0xfff0cf,.4);}
    for(int Z=0;Z<2;++Z)
    {
        const double Low=Base+(Z?22.6:1);const int N=FMath::Max(1,int((WB-WA-8)/15));for(int I=0;I<N;++I){if(!Own.Num())break;const int Product=Own[(I/2+Z)%Own.Num()];if(R.Sells(Product)&&!R.Has(Product))continue;Ware(M,Product,R.At((XA+XB)*.5-2,WA+5+(WB-WA-10)*(I+.5)/N,Low),FMath::Min(1.,13.5/WareWide(Product)),0);}
    }
    const FSkin Clear0(M,ESurf::Glass);const FFace F=Plane(R,XA,XB,WA,WB,Base,High,ESide::Front);const double L=WB-WA;for(double E:{.10,.62}){const V A=F.At(L*E,1,-.5),B=F.At(L*E+5,1,-.5),D=F.At(L*E+15,High-Base-5,-.5),E0=F.At(L*E+10,High-Base-5,-.5);M.Quad(A,B,D,E0,0xdcf0f6);}
    R.Light((XA+XB)*.5-20,(WA+WB)*.5,High-8,0xffdfae,.35);
}
// A deck oven against the back wall. What is in it can be seen rising.
void DeckOven(FRoom& R,double WA,double WB,double High,int Decks)
{
    Batch& M=R.M();const double XB=R.In1(),XA=XB-46;{const FSkin Metal0(M,ESurf::Metal);R.Slab(XA+4,XB,WA+3,WB-3,0,12,Ink,1);R.Block(XA,XB,WA,WB,10,High,4,0xd9dfe2,0xe6ebed,2);}
    const FFace F=Plane(R,XA,XB,WA,WB,10,High,ESide::Front);const double L=WB-WA,Step=(High-14)/Decks;
    for(int I=0;I<Decks;++I)
    {
        const double Z=3+I*Step;{const FSkin Shell0(M,ESurf::Plastic);Pillow(M,F,3,L-3,Z,Z+Step-3,-.2,2,1.4,0x3a444b,.05);Pillow(M,F,L-13,L-5,Z+3,Z+Step-6,1.8,3,.8,0x59656d,.05);for(int J=0;J<2;++J)Spark(M,F.At(L-9,Z+7+J*8,3.4),1.7,J?Coral:Yellow);}
        {const FSkin Shine(M,ESurf::Glow);Pillow(M,F,8,L-17,Z+4,Z+Step-8,1.6,2.4,1,0xff9a3c,.04);}{const FSkin Metal0(M,ESurf::Metal);Rod(M,F.At(8,Z+Step-5,6),F.At(L-17,Z+Step-5,6),1.3,Alu,5);}
        const V At=F.At((L-9)*.5,Z+5,2.8);R.Runs.Add({EGo::Oven,At,FMath::RadiansToDegrees(FMath::Atan2(-F.N.Y,-F.N.X)),(L-26)/46.,0xe0a04c,R.Runs.Num()});
    }
    R.Mark(XA,XB,WA,WB);R.Light(XA-26,(WA+WB)*.5,High*.6,0xff9a4a,.55);
}
// Dough, a rolling pin and a cloud of flour on a wooden table.
void DoughTable(FRoom& R,double XA,double XB,double WA,double WB,double High)
{
    Batch& M=R.M();{const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));R.Block(XA,XB,WA,WB,High-6,High,4,Panel,Shade(Panel,1.08),1.4);R.Slab(XA+4,XB-4,WA+4,WB-4,22,26,Shade(Panel,.9),1);for(double X:{XA+5,XB-5})for(double W:{WA+5,WB-5})R.Slab(X-2.6,X+2.6,W-2.6,W+2.6,0,High-5,Shade(Panel,.92),1);}
    {const FSkin Flour0(M,ESurf::Paint);R.Block(XA+6,XB-9,WA+10,WB-14,High,High+.7,9,0xfffaf0,0xfffaf0,.3);}const double Mid=(WA+WB)*.5,X=(XA+XB)*.5;
    {const FSkin Dough0(M,ESurf::Skin);M.Oval(R.At(X-6,Mid-9,High+4),V(8,9,5),0xf6e3c0,9,5);for(int I=0;I<4;++I)M.Oval(R.At(X-7+I/2*10,Mid+10+I%2*10,High+3),V(4.4,4.4,3.2),0xf4ddb4,7,4);}
    {const FSkin Wood0(M,ESurf::Wood);Lathe(M,V::ZeroVector,{{0,0,Panel}},3);const FSpot Pin(M,R.At(X+9,Mid-8,High+3),FRotator(90,R.Yaw(78),0));Lathe(M,V(0,0,-15),{{0,0,0x9a6b42},{1.4,.4,0x9a6b42},{1.4,5,0x9a6b42},{3,5.4,0xd9a56e},{3,24.6,0xd9a56e},{1.4,25,0x9a6b42},{1.4,29.6,0x9a6b42},{0,30,0x9a6b42}},9);}
    {const FSkin Cloth0(M,ESurf::Cloth);Sack(M,R.At(XB-9,WB-9,26),20,.42,R.Main);}R.Mark(XA,XB,WA,WB);
}
void Mixer(FRoom& R,double X,double W,C K)
{
    Batch& M=R.M();{const FSkin Shell0(M,ESurf::Plastic);R.Block(X-15,X+17,W-15,W+15,0,9,5,K,Shade(K,1.05),1.6);R.Slab(X+6,X+17,W-9,W+9,8,66,K,3);R.Block(X-15,X+17,W-10,W+10,60,79,6,K,Shade(K,1.06),3);const FSkin Metal0(M,ESurf::Metal);Lathe(M,R.At(X-5,W,16),{{0,0,Steel},{7,0,Alu},{12,7,0xe6ebed},{13.4,18,0xe6ebed},{14.4,18.6,0xf2f5f6},{12.6,18.6,Steel},{11.4,12,0xf3dfb8},{0,13,0xf6e6c4}},16);}
    R.Go(EGo::Stir,X-5,W,32);R.Mark(X-16,X+18,W-16,W+16);
}

// ---------------------------------------------------------------- 面包店
void BakeryRoom(FRoom& R)
{
    static constexpr C Stripes0[]={Yellow,Coral,Teal};constexpr C Butter=0xffd76a;const int N=R.Level;R.Main=Stripes0[R.Brand(3)];R.Second=Butter;R.Wall=0xfff6e2;R.Band=Mix(R.Main,White,.42);R.Dado=74;R.Lower=EDado::Subway;R.Skin=0xfff7e6;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),Far=R.Far(),Near0=R.Near();TArray<int> Bakes;for(int Product:{6,46,8,7})if(R.Sells(Product))Bakes.Add(Product);if(Bakes.IsEmpty())Bakes={6,46};
    Floors(R,R.In0(),B,Near0,Far,EFloor::Checker,0xfff3da,0xf3d6a2,28);R.Ports.Add({false,24,72,66,66,White});Shell(R,{{44,96}},{{R.X0+70,88}});
    // The bakery behind the counter: oven, table, mixer, flour.
    DeckOven(R,104,Far-2,N>1?128:104,N>1?3:2);DoughTable(R,B-44,B,28,96,70);Mixer(R,B-22,0,R.Main);
    {const FSkin Cloth0(M,ESurf::Cloth);for(int I=0;I<2;++I)Sack(M,R.At(B-64,Far-14-I*2,I*16),R.Yaw(8-I*20),.8,I?Teal:R.Main);}R.Mark(B-80,B-48,Far-30,Far);
    // A wall of bread.
    {
        const FFace F=R.Back();const double WA=-122,WB=-30;const P Q=R.Along(F,WA,WB);{const FSkin Wood0(M,ESurf::Wood,0,F.U);for(double E:{Q.X-2,Q.Y-1})Pillow(M,F,E,E+3,0,132,0,30,1,Panel,.05);Pillow(M,F,Q.X-3,Q.Y+3,130,134,0,31,1,Shade(Panel,1.05),.05);for(int I=0;I<4;++I)Pillow(M,F,Q.X,Q.Y,14+I*30,17+I*30,0,28,1,Panel,.05);}
        for(int I=0;I<4;++I){const V At=F.At((Q.X+Q.Y)*.5,17+I*30,15);{const FSkin Basket0(M,ESurf::Straw);for(int J=0;J<2;++J){const double A0=FMath::Lerp(Q.X,Q.Y,J*.5)+3,A1=FMath::Lerp(Q.X,Q.Y,J*.5+.5)-3;Pillow(M,F,A0,A1,17+I*30,25+I*30,4,27,2,0xd2a463,.1);}}Loaves(M,At+V(0,0,7),R.Yaw(0),WB-WA-12,I%2?6:8,I==1?1:I%3,R.Place.Id+I);}
        const FSkin Shine(M,ESurf::Glow);Pillow(M,F,Q.X+2,Q.Y-2,127,129.6,20,24,.8,0xffe6bd,.1);R.Mark(B-32,B,WA,WB);R.Light(B-60,(WA+WB)*.5,110,0xffdca4,.5);
    }
    MenuBoard(R,true,22,96,122,170,0x5a4030,0xfff6e0);
    // Help yourself: three steps of trays right behind the window.
    {
        const double WA=-152,WB=-44;{const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));for(int I=0;I<3;++I){R.Slab(22+I*22,44+I*22,WA,WB,0,26+I*17,Shade(Panel,I==1?.94:1),1.4);R.Block(20+I*22,45+I*22,WA-2,WB+2,26+I*17,30+I*17,3,Shade(Panel,1.08),Shade(Panel,1.12),1);}}
        for(int I=0;I<3;++I){const int Product=Bakes[I%Bakes.Num()];const int Count=6;{const FSkin Paper(M,ESurf::Paint);R.Slab(24+I*22,42+I*22,WA+3,WB-3,30+I*17,30.9+I*17,0xfffaf0,.3);}if(!R.Sells(Product)||R.Has(Product))for(int J=0;J<Count;++J)Ware(M,Product,R.At(33+I*22,WA+9+(WB-WA-18)*(J+.5)/Count,31+I*17),FMath::Min(1.1,17./WareWide(Product)),0);}
        R.Mark(22,88,WA,WB);
        const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<3;++I)R.Block(-24,-2,-150,-122,54+I*2,55.6+I*2,4,I%2?R.Main:C(White),I%2?Shade(R.Main,1.05):C(White),.5);R.Slab(-22,-4,-148,-124,0,54,Panel,1.4);R.Mark(-24,-2,-150,-122);
    }
    // Till, and a case with the good things.
    CounterIn(R,64,94,34,74,72,Butter,White,SideFront,SideFront);CakeCase(R,64,94,80,Far-16,92,R.Main,Bakes);{const FSkin Shell0(M,ESurf::Plastic);R.Slab(66,92,74,80,0,70,Butter,1);}Screen(M,R.At(82,48,72),R.Yaw(ToStreet),R.Main);R.Till=R.At(82,48,90);{const FSkin Paper(M,ESurf::Paint);for(int I=0;I<3;++I)R.Slab(68,84,61+I*2.4,63+I*2.4,72,90+I,0xcfa06c,.6);}
    R.Over=R.At(74,66,80);R.Take=P(32,86);R.TakeYaw=ToBack;R.Queue=ToBack;R.Line={P(32,46),P(-8,44),P(-54,44),P(-104,34)};R.Gives=0;
    R.Stand(122,52,ToStreet,{EAct::Type,EAct::Serve});R.Stand(118,62,ToBack,{EAct::Knead});R.Stand(118,126,ToBack,{EAct::Check,EAct::Stack});R.Stand(126,0,ToBack,{EAct::Check});
    if(N>1)
    {
        // Coffee at the window, for two.
        {const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));R.Slab(-32,-10,108,Far-4,66,70,Panel,1.6);const FSkin Metal0(M,ESurf::Plastic);R.Slab(-24,-20,Far-12,Far-8,0,66,Ink,1);R.Slab(-24,-20,112,116,0,66,Ink,1);}R.Mark(-32,-10,108,Far-4);for(int I=0;I<2;++I)ChairIn(R,12,122+I*34,ToStreet,I?R.Main:Butter,2);PotIn(R,20,Far-10,.6,White,Blades);
    }
    else PotIn(R,-14,Far-16,.72,White,Blades);
    if(N>2){for(double W:{60.,130.}){Lantern(M,R.At(B-52,W,150),1.05,R.Main);Hang(R,true,W,167,52,Ink);R.Light(B-52,W,136,LampWarm,.4);}NeonIcon(R,false,96,140,40,2,0xffb84a);}else Picture(R,false,96,138,38,38,Panel,Mix(R.Main,White,.6),2,White);
    Mat(R,-16,44,26,80,0xb98a5c,0x8a6440);R.Light(20,-70,150,0xffe6bd,1.);R.Light(40,60,150,0xffe6bd,1.);R.Steam(B-24,140,N>1?150:126,.4);
    R.Look(118,-104,ToBack);R.Look(118,-56,ToBack);R.Look(6,-116,ToBack);R.Look(4,-70,ToBack);R.Look(60,-18,ToNear);
    R.Out={P(30,20),P(-34,44),P(-76,44)};if(R.Extra(AddCooling))Cooling(R,false,R.X0+76,164);if(R.Extra(AddScan)){Kiosk(M,R.At(-18,104),R.Yaw(ToFar),R.Main,R.Menu);R.Mark(-34,-4,90,118);}if(R.Extra(AddMember)){MemberBoard(M,R.At(-18,-30),0,R.Main);R.Mark(-30,-8,-44,-16);}
}

// ---------------------------------------------------------------- 咖啡馆
void CafeRoom(FRoom& R)
{
    static constexpr C Brands[]={0x1f6b57,0x8a5236,0x2c4f86};const int N=R.Level;R.Main=Brands[R.Brand(3)];R.Second=Panel;R.Wall=0xfbf1df;R.Band=R.Main;R.Dado=78;R.Lower=EDado::Boards;R.Trim=Shade(R.Main,1.12);R.Skin=0xfffaf0;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),Far=R.Far(),Near0=R.Near();TArray<int> Sweet;for(int Product:{16,15})if(R.Sells(Product))Sweet.Add(Product);if(Sweet.IsEmpty())Sweet={16};
    Floors(R,R.In0(),B,-4,Far,EFloor::Boards,0xc99763,0);Floors(R,R.In0(),B,Near0,-4,EFloor::Terrazzo,0xf2ebdf,R.Main);R.Ports.Add({true,86,74,74,70,R.Trim});R.Ports.Add({false,56,84,84,66,R.Trim});if(N>1)R.Ports.Add({false,150,84,50,66,R.Trim});Shell(R,{{46,100}},{{R.X0+72,96}});
    // The bar. Everything that hisses stands at the wall, the guests look at it over the counter.
    const double WA=Near0+30;Cabinet(R,B-38,B,WA,-8,72,0xfaf4e8,0xe9e2d6,5,ESide::Front);CoffeeMachine(M,R.At(B-20,-58,72),0);{const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<2;++I){R.Block(B-28,B-10,-106+I*17,-92+I*17,72,92,3,Ink,Ink,1.4);Lathe(M,R.At(B-19,-99+I*17,92),{{3,0,0x6a4a30},{7,11,0x5a3a26},{7.4,12,0xe6f0f4},{0,12.6,Ink}},10);}Lathe(M,R.At(B-20,-22,72),{{0,0,Alu},{8,0,Alu},{8.6,14,0xe9eef0},{7,16,0xe9eef0},{0,17,Ink}},12);}
    R.Go(EGo::Pour,B-26,-71,86);R.Steam(B-24,-58,126,.34);
    ShelfIn(R,true,WA+22,-10,120,18,Panel);{const FFace F=R.Back();const P Q=R.Along(F,WA+24,-12);const double Mid=(Q.X+Q.Y)*.5;Jars(R,F,Q.X,Mid,120,9,R.Place.Id);Bottles(R,F,Mid+3,Q.Y,120,9,R.Place.Id+3);Pillow(M,F,Q.X,Q.Y,144,146.6,0,17,1,Panel,.05);Cups(M,F.At((Q.X+Mid)*.5,146.6,9),3,White,18);}
    const double CA=74,CB=104,Top=74;CounterIn(R,CA,CB,-76,2,Top,R.Main,0xf4e7d2,SideFront,SideFront);CakeCase(R,CA,CB,WA+2,-82,94,R.Main,Sweet);Screen(M,R.At(92,-14,Top),R.Yaw(ToStreet),R.Main);R.Till=R.At(92,-14,Top+18);
    for(int I=0;I<R.Menu.Num()&&I<2;++I)if(R.Stocked[I])Ware(M,R.Menu[I],R.At(84,-58+I*15,Top),1.05,0);
    MenuBoard(R,true,-70,-12,146,184,0x3b352f,0xfff3dc);
    R.Over=R.At(84,-40,Top+6);R.Take=P(40,-50);R.TakeYaw=ToBack;R.Queue=ToBack;R.Line={P(40,-8),P(26,30),P(-16,46),P(-62,46),P(-108,52)};R.Gives=1;
    R.Stand(130,-14,ToStreet,{EAct::Type,EAct::Serve});R.Stand(130,-60,ToStreet,{EAct::Serve,EAct::Wipe});R.Stand(120,-58,ToBack,{EAct::Check,EAct::Wipe});R.Stand(120,-104,ToBack,{EAct::Check});
    // Tables along the wall, one corner for those who stay all day.
    WallBench(R,false,20,N>1?124:132,Mix(R.Main,White,.14),0xe8b67a,Panel);const C Seat0=N>1?0xe8b67a:R.Main;const int Tables=2;
    R.Serve.Add({P(74,Far-84),ToFar});for(int I=0;I<Tables;++I){const double X=46+I*56;TableIn(R,X,Far-52,18,Panel,I);ChairIn(R,X,Far-92,ToFar,Seat0,N>2?3:0);}
    {const FFace F=R.Back();const P Q=R.Along(F,Far-48,Far-4);{const FSkin Wood0(M,ESurf::Wood,0,F.U);for(double E:{Q.X,Q.Y-3})Pillow(M,F,E,E+3,0,126,0,20,1,Panel,.05);for(int I=0;I<5;++I)Pillow(M,F,Q.X,Q.Y,4+I*30,7+I*30,0,19,1,Panel,.05);}
        const FSkin Paper(M,ESurf::Paint);static constexpr C Spines[]={0xd9573f,0x2f6f8f,0xf2b84a,0x4f9468,0x8a74e0,0xf3e7d0,0x2c4f86};for(int Z=0;Z<4;++Z){double A=Q.X+5;for(int I=0;A<Q.Y-9;++I){const double Wide=3+Noise(I,Z,7)*3,High=15+Noise(I,Z,9)*8;if(Noise(I,Z,13)>.12)Pillow(M,F,A,A+Wide,7+Z*30,7+Z*30+High,2,15,.6,Spines[int(Noise(I,Z,11)*6.99)],.08);A+=Wide+.5;}}R.Mark(B-22,B,Far-48,Far-4);}
    if(N>1){ChairIn(R,B-44,96,ToStreet+30,0xd98a4e,3);HangingPlant(M,R.At(B-26,54,150),1.1,R.Place.Id);Hang(R,true,54,174,26,Ink);}else PotIn(R,B-20,64,.8,White,Blades);
    if(N>2){Rug(R,84,Far-66,58,Mix(R.Main,White,.3),0xe8c79a);NeonIcon(R,true,Far-26,158,26,1,0xffc46a);}
    for(int I=0;I<(N>1?3:2);++I){const double X=30+I*52;Lantern(M,R.At(X,Far-46,146),1.15,R.Main);Hang(R,false,X,164,46,Ink);R.Light(X,Far-46,132,LampWarm,.45);}
    PotIn(R,-4,Far-16,1.15,0xd9795a,Blades);Mat(R,-8,46,24,84,0x6a5140,0x4a382c);R.Light(30,-40,150,0xffe2b8,1.);R.Light(90,60,150,0xffd9a8,1.);
    R.Look(10,-60,ToBack,{EAct::Wait,EAct::Phone});R.Look(6,-112,ToBack,{EAct::Phone,EAct::Sip});R.Look(B-46,30,ToStreet+20,{EAct::Sip,EAct::Read});
    R.Out={P(30,40),P(-24,46),P(-64,46)};if(R.Extra(AddCooling))Cooling(R,true,B>0?-60:0,170);if(R.Extra(AddScan)){Kiosk(M,R.At(4,-20),0,R.Main,R.Menu);R.Mark(-10,20,-40,0);}if(R.Extra(AddMember)){MemberBoard(M,R.At(-46,112,0),0,R.Main);}
}

// ---------------------------------------------------------------- 海鲜大排档
void DinerRoom(FRoom& R)
{
    static constexpr C Brands[]={0xf0483e,0x2f74d8,0xff8a2e};constexpr C Sea0=0x2b8fd0;const int N=R.Level;R.Main=Brands[R.Brand(3)];R.Second=Sea0;R.Wall=0xf2f7f7;R.Band=0xf8fbfb;R.Dado=112;R.Lower=EDado::Tiles;R.Trim=R.Main;R.Skin=0xeef2f2;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),Far=R.Far(),Near0=R.Near(),A=R.In0();Floors(R,A,B,Near0,Far,EFloor::Checker,0xdfe6e8,0xb9c6cb,26);R.Ports.Add({false,B-38,78,52,54,White});Shell(R,{{0,388}});
    // The back wall: cold store, plates, sinks, and what the sea gave today in pictures.
    TArray<int> Cold0;Cooler(R,true,Near0+44,-88,126,Sea0,Cold0);Cabinet(R,B-40,B,-78,96,70,Alu,0xe9eef0,7,ESide::Front);DoorIn(R,true,124,46,R.Main,138);
    {const FFace F=R.Back();const P Q=R.Along(F,-72,92);{const FSkin Metal0(M,ESurf::Metal);Pillow(M,F,Q.X,Q.Y,108,111,0,20,1,Alu,.05);}const FSkin Glaze(M,ESurf::Tile);for(int I=0;I<7;++I){const V At=F.At(Q.X+14+I*22,111,10);const int High=3+int(Noise(I,R.Place.Id,3)*5);for(int J=0;J<High;++J)Lathe(M,At+V(0,0,J*2.2),{{0,0,White},{5.4,0,White},{8.6,2.2,I%2?R.Main:Sea0},{7.6,2.4,White},{0,1.4,White}},11);}}
    MenuBoard(R,true,-66,86,140,190,R.Main,0xfff6e4);
    {const FSkin Metal0(M,ESurf::Metal);R.Block(B-34,B-6,60,90,62,71,3,Steel,Shade(Steel,.8),1);Pipe(M,{R.At(B-8,75,70),R.At(B-8,75,92),R.At(B-20,75,94),R.At(B-20,75,88)},1.4,Alu,6);const FSkin Wood0(M,ESurf::Wood);R.Block(B-34,B-6,-20,16,70,73,4,Panel,Shade(Panel,1.06),1);}
    Ware(M,18,R.At(B-20,-2,73),1.3,0);for(int I=0;I<3;++I){const FSkin Straw0(M,ESurf::Straw);Lathe(M,R.At(B-20,-52,70+I*10),{{0,0,0xd9a860},{13,0,0xd9a860},{13.6,4,0xe6bd7c},{13.6,8.6,0xe6bd7c},{12,9.4,0xf0d9a8},{0,9.6,0xf0d9a8}},16);}R.Steam(B-20,-52,106,.5);
    // The fire line, with the cooks behind it and their faces to the guests.
    const double FA=A+26,FB=A+66;const int Woks=N>1?3:2;const double WA=Near0+18,Step=56;
    {const FSkin Metal0(M,ESurf::Metal);R.Slab(FA+3,FB-3,WA+3,WA+Woks*Step-3,0,9,Ink,1);R.Block(FA,FB,WA,WA+Woks*Step,8,56,4,Alu,0xdfe5e7,1.6);R.Slab(FA-1,FA+2,WA,WA+Woks*Step,54,72,Alu,.8);R.Mark(FA,FB,WA,WA+Woks*Step);}
    for(int I=0;I<Woks;++I)
    {
        const double W=WA+Step*(I+.5),X=(FA+FB)*.5+3;{const FSkin Metal0(M,ESurf::Metal);Lathe(M,R.At(X,W,55),{{15,0,Ink},{16,5,Ink},{12,6,Ink},{11,1,0x20262a},{0,1,0x20262a}},14);Lathe(M,R.At(X,W,61),{{4,0,0x353d43},{17,8,0x353d43},{20,13,0x4c565d},{18,12.4,0x2b3237},{8,5,0x2b3237},{0,4.4,0x2b3237}},16);Rod(M,R.At(X+18,W,73),R.At(X+34,W,78),2,Panel,6);}
        R.Go(EGo::Flame,X,W,57);R.Go(EGo::Wok,X,W,67);R.Steam(X,W,92,.55);const FFace F=Plane(R,FA,FB,WA+Step*I,WA+Step*(I+1),0,56,ESide::Front);const FSkin Shell0(M,ESurf::Plastic);for(int J=0;J<2;++J)Ball(M,F.At(Step*.5+(J?9:-9),42,1.4),V(3.4),Coral,7,4);
        R.Light(X-20,W,86,0xff9a4a,.5);
    }
    // Today's catch on ice, tilted towards the street.
    {
        const double WC=WA+Woks*Step+12,WD=Far-60,Mid=(WC+WD)*.5,L=WD-WC;{const FSkin Shell0(M,ESurf::Plastic);R.Slab(FA+4,FB,WC,WD,0,30,Sea0,2);}const FSpot Ice(M,R.At((FA+FB)*.5,Mid,44),FRotator(-24,0,0));{const FSkin Shell0(M,ESurf::Plastic);Soft(M,V(0,0,-12),V(52,L+4,22),Sea0,FRotator::ZeroRotator,3);Soft(M,V(0,0,1),V(47,L-1,6),0xf4fbff,FRotator::ZeroRotator,2.5);}
        const int Count=int(L/11);for(int I=0;I<Count;++I)
        {
            const V At(I%2?12:-11,-L*.5+9+I*(L-18)/FMath::Max(1,Count-1),6);const C K=I%5==0?0xff7a52:I%5==1?0xb9c7cf:I%5==2?0xf0564a:I%5==3?0x8fb3c4:0xffa23f;const FSpot Catch(M,At,I*41%50-25.);
            if(I%5==2){M.Oval(V::ZeroVector,V(8,10,5),K,8,4);for(double E:{-1.,1.})Worm(M,{{V(-3,E*8,1),2.6,K},{V(-11,E*13,3),2.4,K},{V(-16,E*9,3),.2,K}},6);}
            else {Worm(M,{{V(-15,0,1),.2,K},{V(-9,0,1),4.6,K},{V(2,0,1),5.4,K},{V(11,0,1),1.8,K}},7,V(1,1,.7));M.Tri(V(9,0,2),V(18,6,2),V(18,-6,2),Shade(K,.85));Spark(M,V(-10,0,4.4),1.4,Ink);}
        }
        R.Mark(FA,FB,WC,WD);R.Take=P(A-46,Far-30);
    }
    // Where one orders and pays.
    CounterIn(R,FA+4,FB,Far-54,Far-6,72,R.Main,White,SideFront,SideFront);Screen(M,R.At(FB-14,Far-24,72),R.Yaw(ToStreet),R.Main);R.Till=R.At(FB-14,Far-24,90);Plush(M,R.At(FA+16,Far-45,72),R.Yaw(8),.42,0xffc53d);R.Over=R.At(FA+18,Far-38,78);
    R.Queue=ToBack;R.TakeYaw=ToBack;R.Take=P(A-34,Far-56);R.Line={P(A-34,Far-22),P(A-70,Far-18),P(A-130,Far-4)};R.Gives=0;
    R.Stand(FB+34,Far-28,ToStreet,{EAct::Type,EAct::Serve});R.Stand(FB+26,WA+Step*.5,ToStreet,{EAct::Wok});R.Stand(FB+26,WA+Step*1.5,ToStreet,{EAct::Wok});R.Stand(B-64,-6,ToBack,{EAct::Check,EAct::Wipe});
    R.Light(130,-80,150,0xfff0d8,1.);R.Light(120,90,150,0xfff0d8,1.);R.Out={P(A+10,20),P(A-60,20)};if(N>2)NeonIcon(R,true,Far-26,160,34,3,Sea0);
    if(R.Extra(AddCooling))Cooling(R,false,A+48,170);if(R.Extra(AddScan)){Kiosk(M,R.At(A+4,Far-84),0,R.Main,R.Menu);}if(R.Extra(AddMember))MemberBoard(M,R.At(A+2,Near0+8),0,R.Main);
}

// ---------------------------------------------------------------- 烧烤摊
void GrillRoom(FRoom& R)
{
    static constexpr C Brands[]={0xff6a2b,0xffb02e,0xe8443a};const int N=R.Level;R.Main=Brands[R.Brand(3)];R.Second=Yellow;R.Wall=0xf6e6cf;R.Band=0x9a5a3c;R.Dado=80;R.Lower=EDado::Boards;R.Trim=0x5a3a2a;R.Skin=0x4a4f55;R.Round=14;
    Batch& M=R.M();const double B=R.In1(),Far=R.Far(),Near0=R.Near(),A=R.In0(),Mid=-70;Floors(R,A,B,Near0,Far,EFloor::Slabs,0xb9b2a8,0x9a948c);Shell(R,{{Mid,150}});
    // Beer, skewers waiting in trays, spices, and charcoal in sacks.
    const int Beer[]={23};Cooler(R,true,Near0+40,Near0+96,112,R.Main,MakeArrayView(Beer,1));Cabinet(R,B-38,B,Near0+102,Far-4,70,0x7a4a34,0xd9c3a0,3,ESide::Front);MenuBoard(R,true,Near0+96,Far-6,120,164,0x3b2c26,0xffe9c2);
    for(int I=0;I<3;++I){const double W=Near0+122+I*FMath::Min(34.,(Far-Near0-140)/3);const int Product=I==1?22:21;if(!R.Sells(Product)||R.Has(Product))Ware(M,Product,R.At(B-20,W,70),1.2,R.Yaw(8*I-8));}
    {const FFace F=R.Side();const P Q=R.Along(F,A+36,B-10);ShelfIn(R,false,A+34,B-8,100,16,0x9a5a3c);Jars(R,F,Q.X,Q.Y,100,8,R.Place.Id);}
    {const FSkin Cloth0(M,ESurf::Cloth);for(int I=0;I<2;++I)Sack(M,R.At(A+22,Far-16,I*17),R.Yaw(I*24-6),.84,Ink);R.Mark(A+6,A+38,Far-32,Far);}
    // Paper lanterns, because it opens when it gets dark.
    for(int I=0;I<(N>1?3:2);++I){const double W=Near0+110+I*40;if(W>Far-14)break;const FSkin Shine(M,ESurf::Glow);const V At=R.At(B-44,W,I%2?96:104);Lathe(M,At+V(0,0,-2),{{4,0,Ink},{4,2,Ink},{10,6,0xff6a3a},{13,14,0xff5a30},{10,22,0xff6a3a},{4,26,Ink},{4,28,Ink}},14);}
    R.Stand(A-34,Mid,ToStreet,{EAct::Grill});R.Stand(A+46,Mid+64,ToStreet,{EAct::Serve,EAct::Type});R.Stand(B-62,Mid,ToBack,{EAct::Check,EAct::Wipe});R.Gives=1;
    R.Light(A+30,Mid,130,0xffb870,1.1);R.Light(-30,Mid,96,0xff9a4a,.8);
    if(R.Extra(AddCooling))Cooling(R,false,A+60,152);if(R.Extra(AddScan))Kiosk(M,R.At(A-6,Far-14,0),0,R.Main,R.Menu);if(R.Extra(AddMember))MemberBoard(M,R.At(A-30,Far+18,-R.F+5),0,R.Main);
}
}
void Bakery0(FRoom& R){BakeryRoom(R);}
void Cafe0(FRoom& R){CafeRoom(R);}
void Diner0(FRoom& R){DinerRoom(R);}
void Grill0(FRoom& R){GrillRoom(R);}
}
