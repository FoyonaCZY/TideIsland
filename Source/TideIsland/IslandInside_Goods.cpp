#include "IslandInsideKit.h"

// Everything on a menu as a small thing with a shape of its own. The colours are those of the pictures in the interface,
// so what stands on the shelf is recognised as what is on the list.
namespace Tide::Inside
{
namespace
{
constexpr C Milky=0xfffaf0,Clearish=0xe6f3f8,Bake=0xe0a04c,Bark=0x8a5a3a,Cream=0xfff3df,Kraft=0xc79a66,Straw0=0x12b5a6;
// A round flat thing that faces the viewer: labels, slices, buttons.
void Badge(Batch& M,V At,double R,double Deep,C K,C Rim,int Seg=10)
{
    const FSpot Face0(M,At,FRotator(90,0,0));Lathe(M,V::ZeroVector,{{R,0,Rim},{R,Deep,Rim},{R*.82,Deep,K},{0,Deep*1.05,K}},Seg);
}
void Drink(Batch& M,C Body,C Low,C Lid,C Straw,bool Dome,double Tall=14.5)
{
    const FSkin Shell0(M,ESurf::Plastic);
    Lathe(M,V::ZeroVector,{{0,0,Low},{4.5,0,Low},{5.1,Tall*.3,Low},{5.4,Tall*.42,Body},{6.2,Tall-1.4,Body},{6.2,Tall-1.4,Clearish},{6.3,Tall,Clearish}},11);
    if(Dome)Lathe(M,V(0,0,Tall),{{6.9,0,Milky},{6.9,1.2,Milky},{6.4,1.4,Clearish},{5.5,4.4,Clearish},{3,6.2,White},{0,6.6,White}},11);
    else Lathe(M,V(0,0,Tall),{{6.9,0,Lid},{6.9,1.5,Lid},{6.2,2.1,Lid},{0,2.3,Shade(Lid,1.06)}},11);
    Rod(M,V(0,0,Tall),V(1.6,2.2,Tall+(Dome?13:11)),1.15,Straw,5);
}
void Slice(Batch& M,V At,double R=2.7)
{
    Badge(M,At,R,.7,0xffe15c,0xffc21f,9);
}
void Plate0(Batch& M,double R,C Rim=0x9fc4ea)
{
    const FSkin Glaze(M,ESurf::Tile);Lathe(M,V::ZeroVector,{{R*.55,0,Pale},{R*.95,1.8,White},{R,2.6,Rim},{R*.96,2.9,Rim},{R*.9,2.5,White},{0,1.7,White}},14);
}
void Jar(Batch& M,C Fill,C Label,C Cap)
{
    const FSkin Shell0(M,ESurf::Plastic);
    Lathe(M,V::ZeroVector,{{0,0,Shade(Fill,.8)},{5.2,0,Shade(Fill,.85)},{5.8,1.2,Fill},{5.8,2.8,Fill},{5.95,2.8,White},{5.95,9,White},{5.8,9,Fill},{5.8,11,Shade(Fill,1.1)},{4.9,12.2,Clearish},{4.9,12.2,Cap},{5.6,12.4,Cap},{5.6,15.6,Cap},{5,16.2,Cap},{0,16.4,Shade(Cap,1.06)}},11);
    Badge(M,V(-5.7,0,5.9),2.5,.5,Label,Label,7);
}
void Fries(Batch& M,int Count,double R,double Z,double Long,C K,int Seed)       // short sticks and drumsticks poking out of a bucket
{
    for(int I=0;I<Count;++I){const double A=I*2.4+Seed,Q=R*(.35+.65*Noise(I,1,Seed));const V Foot(FMath::Cos(A)*Q,FMath::Sin(A)*Q,Z);Worm(M,{{Foot,.3,K},{Foot+V(0,0,1),3.2,K},{Foot+Rad(A,Long*.18,Long*.5),3.8,Shade(K,1.06)},{Foot+Rad(A,Long*.3,Long*.9),1.8,K},{Foot+Rad(A,Long*.3,Long*.9),1.2,White},{Foot+Rad(A,Long*.36,Long*1.15),1.5,White},{Foot+Rad(A,Long*.37,Long*1.2),.2,White}},6);}
}
void Crabby(Batch& M,double Z)
{
    constexpr C K=0xe5482f;const FSkin Shell0(M,ESurf::Plastic);M.Oval(V(0,0,Z+3.4),V(5.8,7.6,4.2),K,10,5);
    for(double E:{-1.,1.})
    {
        for(int I=0;I<3;++I)Rod(M,V(I*2.6-1.4,E*6,Z+2.6),V(I*3.4-1.6,E*(11-I),Z+.6),1,Shade(K,.92),4,.5);
        Rod(M,V(-3,E*5.6,Z+3.4),V(-6,E*9.4,Z+6),1.5,K,5);Ball(M,V(-7.4,E*9.6,Z+8),V(2.6,3,3.6),K,7,4);Spark(M,V(-5,E*2.2,Z+7.4),1.3,White);Spark(M,V(-5.8,E*2.2,Z+7.6),.7,Ink);
    }
}
void Berries(Batch& M,int Count,double R,double Z,C K,int Seed,double Size=1.7){for(int I=0;I<Count;++I){const double A=I*2.4+Seed;Ball(M,Rad(A,R*FMath::Sqrt((I+.4)/Count),Z),V(Size),K,6,4);}}
}

double WareWide(int Product)
{
    static constexpr double Wide[]={9,14,13,14,8,10,17,15,16,14,14,14,10,12,14,16,14,24,24,18,19,20,15,14,26,34,16,17,13,13,17,30,18,13,22,11,24,18,16,20,18,34,10,14,8,13,14,17};
    return Wide[FMath::Clamp(Product,0,int(UE_ARRAY_COUNT(Wide))-1)];
}
void Ware(Batch& M,int Product,V Where,double Size,double Yaw)
{
    const FSpot Spot(M,Where,Yaw,Size);const FSkin Shell0(M,ESurf::Plastic);const TGuardValue<int> Seeds(M.TileSeed,Product*7+3);
    switch(Product)
    {
    case 0: // water
        Lathe(M,V::ZeroVector,{{0,0,0x7cc4ee},{3.8,0,0x7cc4ee},{4.2,1.2,0x9ad6f4},{4.2,5,0x9ad6f4},{4.35,5,0x2f80e0},{4.35,10,0x2f80e0},{4.2,10,0xa8def8},{3.7,13.6,0xb8e6fa},{1.7,16.6,0xc9eefc},{1.7,16.6,0x2f6fd0},{2,17,0x2f6fd0},{2,19,0x2f6fd0},{0,19.3,0x4a8ae6}},9);Badge(M,V(-4.2,0,7.5),1.7,.4,White,White,6);break;
    case 1: // crisps
        Soft(M,V(0,0,8.6),{5.4,12,15},0xf8b830,FRotator::ZeroRotator,2.6);Soft(M,V(0,0,14.2),{4.6,12.2,5.4},0xe8463a,FRotator::ZeroRotator,2);Soft(M,V(0,0,17),{1,12.6,1.6},0xe8463a,FRotator::ZeroRotator,.4);Soft(M,V(0,0,.8),{1,12.6,1.6},0xf8b830,FRotator::ZeroRotator,.4);Badge(M,V(-2.5,0,7.2),3.2,.6,0xffe08a,0xf0a020,8);PlateOn(M,FFace{V(-2.6,5,12.6),V(0,-1,0),V(-1,0,0)},1.4,8.6,0,2,.1,White);break;
    case 2: // noodles
        Lathe(M,V::ZeroVector,{{0,0,White},{4.6,0,White},{4.8,1.4,White},{4.8,1.4,0xe03a30},{5.8,7.4,0xe03a30},{5.8,7.4,0xffc53d},{6,8.6,0xffc53d},{6.2,10.6,White},{6.9,10.8,White},{6.9,11.6,White},{0,11.8,0xffd76a}},11);Badge(M,V(-5.1,0,4.6),2.1,.5,White,White,7);break;
    case 3: // fruit
        Lathe(M,V::ZeroVector,{{0,0,Clearish},{4.4,0,Clearish},{5.9,8.6,Clearish},{6.6,8.8,White},{6.6,9.6,White},{5.6,9.6,Clearish},{0,9,0xffd9a8}},11);for(int I=0;I<11;++I){static constexpr C Bits[]={0xf0533f,0xff9a3a,0x3f62c9,0x8ccb4a,0xffd24a};const double A=I*2.4;Ball(M,Rad(A,I<6?3.6:5.1,I<6?9.8+I%2*1.6:3+I%3*2.2),V(1.9),Bits[I%5],6,4);}Rod(M,V(1,1,9),V(3,4,18),.7,0x27a869,4);break;
    case 4: // sun cream
        Soft(M,V(0,0,10.4),{4.4,7.6,14},0xffa62e,FRotator::ZeroRotator,1.8);Soft(M,V(0,0,16.8),{1.4,8,2},0xffc04d,FRotator::ZeroRotator,.5);Lathe(M,V::ZeroVector,{{0,0,White},{2.8,0,White},{3,3.6,White},{0,3.8,White}},9);Badge(M,V(-2.1,0,11),2.2,.5,White,White,8);break;
    case 5: // umbrella, rolled up
        Lathe(M,V(0,0,3),{{.4,0,Alu},{.6,2,Alu},{1.4,3,0x2f7be0},{3.2,20,0x2f7be0},{2.6,24,0x2467c6},{.8,25,0x2467c6},{.8,30,0x2467c6}},8);Loop(M,V(-3.2,-3.2,16),V(3.2,3.2,18),3.2,.2,.6,0xffc53d,0xffc53d);Pipe(M,{V(0,0,32),V(0,0,36),V(0,2,39),V(0,5,39),V(0,6.6,36)},1.1,0xa87345,6);break;
    case 6: // croissant and a bun
    {
        const FSkin Dough0(M,ESurf::Skin);Worm(M,{{V(5,-8,2),.2,0xb9702f},{V(1,-5.4,3.4),2.8,Bake},{V(-2,-1.6,4.4),4.4,Shade(Bake,1.06)},{V(-2,1.6,4.4),4.4,Shade(Bake,1.06)},{V(1,5.4,3.4),2.8,Bake},{V(5,8,2),.2,0xb9702f}},7);for(double E:{-3.4,0.,3.4})Worm(M,{{V(-5.6,E,2.6),.3,Shade(Bake,.8)},{V(-3,E,8),.8,Shade(Bake,.8)},{V(1.4,E,8.2),.3,Shade(Bake,.8)}},4);M.Oval(V(5.4,2,5),V(5,6,4.4),0xd98f3e,9,5);break;
    }
    case 7: // pumpkin pie
    {
        const FSkin Dough0(M,ESurf::Skin);Lathe(M,V::ZeroVector,{{0,0,Bake},{6,0,Bake},{7.6,3.6,Bake},{8,4.6,0xd58f3c},{7,5,0xd58f3c},{6.6,4.4,0xe8791f},{0,4.6,0xf08a2a}},13);Lathe(M,V(0,0,4.6),{{3,0,White},{3.2,1.4,White},{1.8,2.8,White},{2,3.4,White},{0,6,White}},8);break;
    }
    case 8: // blueberry cake
        Lathe(M,V::ZeroVector,{{0,0,Cream},{7.4,0,Cream},{7.4,2.6,Cream},{7.5,2.6,0x8a6fe0},{7.5,3.8,0x8a6fe0},{7.4,3.8,Cream},{7.4,6.4,Cream},{7.7,6.4,0x9a7ff0},{7.4,9,0x9a7ff0},{0,9.3,0xb7a2f8}},13);Berries(M,6,4.6,10.4,0x3f58c0,1);for(int I=0;I<3;++I)Ball(M,Rad(I*2.1+.6,5.4,10.2),V(1.6,1.6,2),White,6,4);break;
    case 9: // pearls
        Drink(M,0xd8a878,0xc99566,0xf49ab8,Straw0,false);for(int I=0;I<9;++I)Ball(M,Rad(I*.7,4.5,1.4+I%2*2.4),V(1.25),0x3a2620,6,3);break;
    case 10: // blueberry tea
        Drink(M,0xa678e8,0x7a55cf,White,0x3d8bff,true);Slice(M,V(-5.4,1.4,8));for(int I=0;I<5;++I)Ball(M,Rad(PI+(I-2)*.55,5.2,3+I%2*2.6),V(1.2),0x3f58c0,6,3);break;
    case 11: // lemon tea
        Drink(M,0xffb52e,0xf08f1c,White,0x27a869,true);Slice(M,V(-5.2,-1.8,5));Slice(M,V(-5.8,1.8,9.6),2.4);break;
    case 12: // soft ice
        Lathe(M,V::ZeroVector,{{0,0,0xd8923f},{.8,.2,0xd8923f},{4,10,0xe8aa58},{4.6,11,0xe8aa58},{4.6,12.4,0xe8aa58},{4,12.6,0xe8aa58}},9);Lathe(M,V(0,0,12.4),{{4.2,0,Milky},{5.6,1.6,White},{4.4,3.2,Milky},{4.7,4.6,White},{3.4,6,Milky},{3.5,7.2,White},{2,8.6,Milky},{0,11.6,White}},10);break;
    case 13: // black coffee
        Lathe(M,V::ZeroVector,{{0,0,White},{4.4,0,White},{4.8,3.6,White},{4.95,3.6,0x7a4a30},{5.5,10,0x7a4a30},{5.3,10,White},{5.7,14,White},{6.3,14,Ink},{6.3,15.4,Ink},{5.4,16.8,Ink},{0,17,Shade(Ink,1.2)}},11);Badge(M,V(-5,0,6.8),1.9,.4,Cream,Cream,7);break;
    case 14: // latte
        Lathe(M,V::ZeroVector,{{0,.6,0x8fc3ee},{5,.6,0x8fc3ee},{8,2.4,0xa8d3f5},{7.6,2.6,0xa8d3f5},{4,1.6,0x9ccbf0}},13);Lathe(M,V(0,0,1.8),{{0,0,White},{3,0,White},{5.6,4,White},{6,7.4,White},{5.5,7.6,White},{5.3,6.6,0xb87a48},{0,6.7,0xc98a55}},13);{const FFace Up{V(2,2,8.6),V(0,-1,0),V(0,0,1)};(void)Up;Ball(M,V(-.6,0,8.5),V(2.6,2.2,.3),Cream,8,3);}Pipe(M,{V(0,5.4,7.6),V(0,8.4,7),V(0,8.4,4.4),V(0,4.8,3.4)},.9,White,5);break;
    case 15: // sandwich
    {
        const V Q[3]={V(-5,-7,0),V(-5,7,0),V(6,0,0)};auto Layer=[&](double Z,double H,double Out,C K){const V Up(0,0,Z),Top(0,0,Z+H);V A[3];for(int I=0;I<3;++I)A[I]=Q[I]*Out;M.Tri(A[0]+Top,A[2]+Top,A[1]+Top,K);for(int I=0;I<3;++I){const V &P0=A[(I+1)%3],&P1=A[I];M.Quad(P0+Up,P1+Up,P1+Top,P0+Top,Shade(K,.96));}};
        Layer(0,3,1,0xf0cf94);Layer(3,1,1.08,0x7cc04a);Layer(4,1.2,1.02,0xf28a8a);Layer(5.2,1,1.05,0xffd24a);Layer(6.2,1.1,1.02,0xe8503c);Layer(7.3,1,1.08,0x7cc04a);Layer(8.3,3,1,0xf4d8a2);Rod(M,V(-1,0,11),V(-1,0,16),.4,0xd9b277,4);Ball(M,V(-1,0,16.4),V(1.5),0x6fae3c,7,4);break;
    }
    case 16: // cheese cake
    {
        const V Q[3]={V(-6,-6,0),V(-6,6,0),V(8,0,0)};auto Layer=[&](double Z,double H,C K){const V Up(0,0,Z),Top(0,0,Z+H);M.Tri(Q[0]+Top,Q[2]+Top,Q[1]+Top,K);for(int I=0;I<3;++I)M.Quad(Q[(I+1)%3]+Up,Q[I]+Up,Q[I]+Top,Q[(I+1)%3]+Top,Shade(K,.97));};
        Layer(0,1.8,0xb8783c);Layer(1.8,6.2,0xfff0c4);Layer(8,1.4,0xe8424c);for(int I=0;I<3;++I)Lathe(M,V(-3+I*1.8,(I-1)*2.6,9.2),{{1.6,0,0xf0404a},{1.8,1.4,0xf0404a},{0,4,0xd8303c}},7);break;
    }
    case 17: // grilled fish
        RoundBox(M,V(-8,-12,0),V(8,12,4),3,1,0x4d5a63,0x3b464e);Soft(M,V(0,0,4),{13,21,1.2},0xc93a22,FRotator::ZeroRotator,.6);{const FSkin Skin0(M,ESurf::Skin);Worm(M,{{V(0,-9.6,5.4),.3,0xd99a4a},{V(0,-6,5.6),2.8,0xd99a4a},{V(0,0,5.8),4,0xe0a552},{V(0,5.4,5.6),1.9,0xc98a3e}},8,V(1.1,1,.7));M.Tri(V(0,5,6),V(4,11,6),V(-4,11,6),0xc07f36);for(double E:{-4.,-1.,2.})Soft(M,V(0,E,8.2),{5,.9,.8},0x8a4f20,FRotator(0,20,0),.3);}for(int I=0;I<7;++I)Spark(M,V((Noise(I,1,3)-.5)*12,(I-3)*3.2,5.4),1.1,I%2?0x5fae3c:0xe8442c);break;
    case 18:Plate0(M,12);Crabby(M,2);break;
    case 19: // seafood noodles
        {const FSkin Glaze(M,ESurf::Tile);Lathe(M,V::ZeroVector,{{0,0,0x2f6fd0},{3.6,0,0x2f6fd0},{4,1.4,0x2f6fd0},{8.4,6.4,0x3f7fe0},{9,7.6,White},{8.4,7.8,White},{7.8,6.6,0xf2c46a},{0,6.8,0xf2c46a}},13);}for(int I=0;I<5;++I)M.Ring(V((Noise(I,2,5)-.5)*5,(Noise(I,3,5)-.5)*6,7.2+I*.12),3.4,1,0xffe09a,12);for(int I=0;I<3;++I)Worm(M,{{V(-3+I*2.4,-4.6,8),.3,0xff8d66},{V(-4+I*2.4,-2.6,9),1.5,0xff9d78},{V(-3+I*2.4,-.6,8.6),1.2,0xff8d66},{V(-1+I*2.4,0,8),.3,0xffb79a}},6);Ball(M,V(1,4.6,8),V(2.6,2.6,1),White,8,3);Ball(M,V(1,4.6,8.7),V(1.2,1.2,.6),0xffab2e,7,3);for(double E:{0.,1.6})Rod(M,V(-3,3+E,8),V(12,9+E,14),.5,0xb5432e,4);break;
    case 20: // tomato and egg
        Plate0(M,9.6);for(int I=0;I<7;++I){const double A=I*2.4;const V Q=Rad(A,I?5.:0.,4);if(I%2)M.Oval(Q,V(3.6,2.4,1.9),0xf04a3a,7,4,.1);else M.Oval(Q+V(0,0,.6),V(3.8,3.4,2.2),0xffc63e,7,4,.25);}for(int I=0;I<4;++I)Spark(M,Rad(I*1.6+.4,4.4,6.6),.8,0x5fae3c);break;
    case 21: // skewers
        {const FSkin Metal0(M,ESurf::Metal);RoundBox(M,V(-8,-10,0),V(8,10,1.6),3,.6,Alu,0xdfe6e8);}for(int I=0;I<4;++I){const double E=(I-1.5)*4.4;Rod(M,V(-11,E,3.2),V(8,E+.6,3.4),.45,0xd9b27a,4);for(int J=0;J<4;++J)Ball(M,V(-5+J*3.7,E+.2,3.6),V(1.9,1.9,1.8),J%4==1?0x67a83e:J%4==3?0xe8a030:0x9a4a2c,6,4);}break;
    case 22: // squid
        {const FSkin Metal0(M,ESurf::Metal);RoundBox(M,V(-7,-9,0),V(7,9,1.6),3,.6,Alu,0xdfe6e8);}for(double E:{-3.6,3.6}){Rod(M,V(-10,E,3),V(8,E,3.4),.45,0xd9b27a,4);Worm(M,{{V(6,E,3.4),.3,0xd9744a},{V(4,E,3.6),2.6,0xe58a5c},{V(-2,E,3.6),2.2,0xe58a5c},{V(-3,E,3.6),1.4,0xd9744a}},7,V(1,1,.7));for(int I=0;I<3;++I)Rod(M,V(-3,E+(I-1),3.4),V(-7.5,E+(I-1)*1.8,2.6),.6,0xd9744a,4,.3);}break;
    case 23: // beer
        Lathe(M,V::ZeroVector,{{0,0,0xf0a92c},{4.8,0,0xf0a92c},{5,1,0xf7b93c},{5,11,0xffc751},{5,11,White},{5.7,12.4,White},{5,14.6,White},{0,15.4,White}},11);Pipe(M,{V(0,4.6,10),V(0,9,9.4),V(0,9,3.8),V(0,4.6,3)},1.1,0xf7d58a,5);break;
    case 24: // T-shirt, folded over a small stand
        Garment(M,V(0,0,30),0,0x3a8ff0,0,1.1);break;
    case 25:CampChair(M,V::ZeroVector,0,0xff8a3d);break;
    case 26: // shell chimes, hanging from 34
    {
        const FSkin Wood0(M,ESurf::Wood);Lathe(M,V(0,0,31),{{0,0,0xd9a066},{7,0,0xd9a066},{7.4,1.4,0xe6b57e},{0,2,0xe6b57e}},11);Rod(M,V(0,0,32),V(0,0,40),.5,0xb0764a,4);const FSkin Shine0(M,ESurf::Plastic);
        for(int I=0;I<7;++I){static constexpr C Dyes[]={0xffa9a0,0xffd27a,0x8fd8ee,0xb8a4f0,0xffc4dc,0x9fe0c4};const double A=I*2*PI/7;const V Top=Rad(A,6,31);const double Long=16+I*5%8;Rod(M,Top,Top-V(0,0,Long),.3,White,3);for(int J=0;J<3;++J)Spark(M,Top-V(0,0,3+J*4.4),1.2,Dyes[(I+J)%6]);Lathe(M,Top-V(0,0,Long+3.4),{{0,0,Dyes[(I+2)%6]},{2.6,2,Dyes[(I+2)%6]},{1.8,4.4,Shade(Dyes[(I+2)%6],1.1)},{0,5,White}},6,V(.5,1,1));}
        break;
    }
    case 27: // pearls on a velvet bust
        {const FSkin Velvet(M,ESurf::Cloth);Lathe(M,V::ZeroVector,{{0,0,0x2f4fae},{6,0,0x2f4fae},{7.6,3,0x3355b8},{7.8,8,0x3a5cc4},{5,12.6,0x3a5cc4},{3,15,0x3a5cc4},{2.7,19,0x3355b8},{0,20,0x3355b8}},11,V(.62,1,1));}for(int I=0;I<11;++I){const double T=(I-5)/5.;Spark(M,V(-4.6-(1-T*T)*1.2,T*5.2,7.6+T*T*8.2),1.3,0xfffaf0);}Ball(M,V(-6.2,0,5.6),V(.9,1.3,1.6),0x12b5a6,6,4);break;
    case 28:Jar(M,0xf7a521,0xffc53d,0xffce3a);Rod(M,V(-3,5.6,1),V(-1,9,15),.8,0xc79a66,5);break;
    case 29:Jar(M,0xe05a38,0xe8463a,0xf0564a);break;
    case 30: // postcards
        for(int I=0;I<3;++I){const FSpot Card(M,V(I*1.6-1,(I-1)*3.4,7+I%2),FRotator(-14,0,(I-1)*13.));Soft(M,V::ZeroVector,{.7,12.6,9.6},White,FRotator::ZeroRotator,.3);const FFace Q{V(-.4,5.4,-3.9),V(0,-1,0),V(-1,0,0)};PlateOn(M,Q,0,10.8,0,3.4,.1,0x2f8fd8);PlateOn(M,Q,0,10.8,3.4,7.8,.1,I==0?0xffb25c:I==1?0x8fd6c4:0xffd98a);}break;
    case 31: // two boards in the sand
        for(int I=0;I<2;++I)SurfBoard(M,V(0,I*14-7,0),54,FRotator(-6,0,I?6:-6),I?0x2fa8dc:0xf0594a,I?0xffd24a:White);break;
    case 32: // the lesson: a whistle and a small board
        SurfBoard(M,V(2,-4,0),38,FRotator(-6,0,-8),Teal,Yellow);{const FSpot Pipe0(M,V(-3,6,4),FRotator(0,0,90));Lathe(M,V(0,0,-2),{{0,0,0xffb02e},{4,0,0xffb02e},{4,4,0xffb02e},{0,4,0xffc45a}},10);}Soft(M,V(-3,2,6.4),{4,9,2.6},0xffb02e,FRotator::ZeroRotator,.8);break;
    case 33: // room key
        {const FSkin Brass0(M,ESurf::Metal);Pipe(M,{V(0,-3,16),V(0,-6,18),V(0,-6,22),V(0,-2,23),V(0,0,20),V(0,-3,16),V(0,-3,4),V(0,-6.4,4)},1,0xffc53d,5);Rod(M,V(0,-3,7),V(0,-6,7),1,0xffc53d,4);}Soft(M,V(0,4,8),{2,8,13},Teal,FRotator(0,0,-8),1.4);break;
    case 34:DomeTent(M,V::ZeroVector,0,11,0xff8a3d,0xfff0d2);break;
    case 35: // key card
        Soft(M,V(0,0,8),{1.4,9.6,15},0x2a5bb8,FRotator(-8,0,0),.6);PlateOn(M,FFace{V(-1.7,4,2),V(0,-1,0),V(-1,-0,.13)},0,8,8,10,.2,0xffc53d);break;
    case 36:Parasol(M,V::ZeroVector,13,24,0xf0594a,White);break;
    case 37: // aquarium
        Badge(M,V(0,0,9),9,3,0x2f8fdc,0x12b5a6,14);Ball(M,V(-3.4,0,9),V(.9,3.4,2.4),0xff8a3d,8,4);M.Tri(V(-3.6,2.8,9),V(-3.6,6,11.4),V(-3.6,6,6.6),0xff8a3d);break;
    case 38: // popcorn
        for(int I=0;I<8;++I){const double A=I*PI/4,B=(I+1)*PI/4;M.Quad(Rad(B,4.6,0),Rad(A,4.6,0),Rad(A,6.4,12),Rad(B,6.4,12),I%2?C(White):C(0xe8463a));}Berries(M,12,5.6,13,Cream,2,2.4);break;
    case 39:M.Ring(V(0,0,12),10,2,0x3d8bff,16);break;
    case 40:M.Oval(V(0,0,7),V(4,8,5),0xff8a4a,9,5);break;
    case 41:EBike(M,V::ZeroVector,90,0xffc53d);break;
    case 42: // cola
        Lathe(M,V::ZeroVector,{{0,0,Alu},{3.4,0,Alu},{4,1.2,0xe03a34},{4,5,0xe03a34},{4,5,White},{4,7,White},{4,7,0xe03a34},{4,12,0xe03a34},{3.3,13.4,Alu},{3,13.4,Alu},{0,12.9,Steel}},10);break;
    case 43: // coconut
        M.Oval(V(0,0,6),V(6.4,6.4,6),0x6fb84a,10,6);Lathe(M,V(0,0,10.6),{{4,0,White},{3.4,1.2,White},{0,1,0xf0f6ec}},9);Rod(M,V(0,1,10),V(2,4,20),1,0xf0533f,5);break;
    case 44: // corn
        {const FSkin Seed0(M,ESurf::Skin);Lathe(M,V(0,0,6),{{0,0,0xf2b52c},{2.6,.6,0xf7bf38},{3.3,5,0xffcb45},{3.1,11,0xffcb45},{1.6,15,0xf7bf38},{0,16,0xf2b52c}},9);for(int I=0;I<4;++I){const double A=I*PI*.5+.4;for(int J=0;J<3;++J)Spark(M,Rad(A+J*.4,3.2,10+J*3),.7,0xffe08a);}}Rod(M,V(0,0,0),V(0,0,7),.8,0xd9b27a,5);{const FSkin Leaf0(M,ESurf::Leaf);for(double E:{-1.,1.})Worm(M,{{V(0,E*1.6,6),.3,0x7cb84a},{V(0,E*3.6,9),1.6,0x7cb84a},{V(0,E*4.6,15),.2,0x9fd06a}},5,V(.5,1,1));}break;
    case 45: // melon smoothie
        Lathe(M,V::ZeroVector,{{0,0,Clearish},{3.6,0,Clearish},{3.4,1,Clearish},{1.4,2.4,Clearish},{2.4,3.6,0xf49a6a},{5,7,0xf7a56e},{4.6,10,0xffc46a},{5.8,14,0xffd98a},{6.2,14.4,White},{4.4,16,White},{4,18,White},{0,20.4,White}},12);Ball(M,V(-1,-2.4,18.6),V(1.8,1.8,2.2),0xf0404a,7,4);Slice(M,V(-2,4.6,15.6),2.8);Rod(M,V(1,1,14),V(3,3.4,25),1,Straw0,5);break;
    case 46: // doughnut
    {
        const FSkin Dough0(M,ESurf::Skin);const FSpot Up(M,V(0,0,2.8));TArray<V,TInlineAllocator<14>> Q;for(int I=0;I<=12;++I)Q.Add(Rad(I*PI/6.,4.5));Pipe(M,Q,2.8,0xe0a552,8);const FSkin Glaze(M,ESurf::Plastic);for(V& X:Q)X.Z+=.7;Pipe(M,Q,2.6,0xf57fb0,8);
        for(int I=0;I<9;++I){static constexpr C Bits[]={0xffd24a,0x4fc3f0,White,0x7cd06a,0xb08cf0};const V X=Rad(I*.72,4.5+(I%3-1)*1.1,3.3);Soft(M,X,{1.9,.7,.6},Bits[I%5],FRotator(0,I*53,0),.2);}break;
    }
    case 47: // fried chicken
        for(int I=0;I<10;++I){const double A=I*PI/5,B=(I+1)*PI/5;M.Quad(Rad(B,5,0),Rad(A,5,0),Rad(A,7,9),Rad(B,7,9),I%2?C(White):C(0xe03a34));}{const FSkin Fried(M,ESurf::Skin);Fries(M,7,5,7.6,9,0xc8752c,3);}Badge(M,V(-5.6,0,4.6),2.2,.5,0xffc53d,0xffc53d,8);break;
    default:Carton(M,V::ZeroVector,V(12,14,12),0);break;
    }
}
}
