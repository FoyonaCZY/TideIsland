#include "IslandClay.h"
namespace Tide::Clay
{
void Batch::TreeModel(V O,double Size,int Type,int Var)
{
    auto F=Frame;
    Local(O,FRotator(0,Var*41.,0),Size);
    C Bark=Var%2?0x875334:0x704738;
    C Leaf=Type==1?0x29755d:Type==2?0x7da938:Type==3?0x449b72:Type==4?0x99b938:0x64af49;
    if(SeasonId==2&&Type!=1)Leaf=Var%3==0?0xd76c35:Var%3==1?0xe2ab37:0xb86e3e;
    if(SeasonId==3)Leaf=Mix(Leaf,0x93ada8,.42);
    if(SeasonId==0&&Var%7==4&&Type!=1)Leaf=0xf6a9a5;
    FRandomStream R(Var*223+33);
    V Stem(0,0,-11),Joint(-9,3,126),Tip(18,6,249);
    Tube(Stem,Joint,24,16,Bark,7);Tube(Joint,Tip,17,8,Shade(Bark,1.03),6);
    for(int i=0;i<4;i++)Tube(V(0,0,29),Rad(i*PI*.5,43,2),12,4,Bark,5);
    if(Type==1)
    {
        for(int i=0;i<4;i++)
        {
            V Offset=V(0,0,100+i*70.);
            double Ra=120.-i*21.;
            Drum(Offset,Ra,Ra*.12,135.,Shade(Leaf,.88+i*.07),9);
            if(SeasonId==3)Drum(Offset+V(0,0,52),Ra*.72,3,100.,0xe3f3ef,9);
        }
    }
    else if(Type==5)
    {
        Tube(Tip,V(22,8,305),10,8,Bark,6);
        for(int i=0;i<10;i++)
        {
            double A=2*PI*i/10;
            V Top(22,8,305),B=Top+Rad(A,84,35+i%3*10),E=Top+Rad(A,168,-45+i%4*18),Side=Rad(A+PI/2,37,0);
            C Paint=i%2?0x67aa53:0x3d9468;
            Tri(Top,B-Side,B,Paint);Tri(Top,B,B+Side,Shade(Paint,.9));
            Tri(B-Side,E,B,Paint);Tri(B,E,B+Side,Shade(Paint,.9));
        }
        for(int i=0;i<3;i++)Oval(Tip+Rad(2.*i,24,32),V(18),0x9f7840,6,3);
    }
    else
    {
        for(int i=0;i<5;i++)
        {
            V Q=Rad(2.*PI*i/5,78,202.+R.FRandRange(-18,22));
            Tube(Joint,Q,11,5,Bark,6);
            C ShadeLeaf=Shade(Leaf,R.FRandRange(.84,1.04));
            Oval(Q,V(91,83,87),ShadeLeaf,8,4,.32);
            if(SeasonId==3)Oval(Q+V(0,0,50),V(84,77,54),0xeaf2e5,7,4,.22);
            if(Type==2)
            {
                for(int k=0;k<3;k++)Oval(Q+Rad(i*2*PI/5+k*.8-.8,77,18.+(k%2)*26),V(14),k==2?0xffac33:0xe45235,6,3);
            }
        }
        Oval(Tip+V(-14,0,24),V(125,124,121),Shade(Leaf,1.075),9,5,.3);
        if(SeasonId==3)Oval(Tip+V(-14,0,94),V(115,113,61),0xf0f6ea,9,4,.24);
        if(Detail)for(int i=0;i<10;i++)
        {
            double A=i*PI*.2;
            Oval(Tip+Rad(A,111,68.+R.FRandRange(-35,34)),V(35,32,39),Shade(Leaf,1.04+R.FRand()*.11),6,3,.18);
        }
    }
    Frame=F;
}
void Batch::Grass(V O,double Size,int Var)
{
    C K=SeasonId==2?0xc09e4f:SeasonId==3?0x8ba396:Var%2?0x78af51:0x51934e;
    for(int i=-1;i<2;i++)
    {
        double A=(Var+i*1.9)*1.37;
        auto B=O+Rad(A,6*Size,0);
        auto D=Rad(A+PI/2,4.3*Size);
        auto Peak=B+Rad(A,10*Size,(16+((i+Var+8)%3)*6)*Size);
        Tri(B-D,B+D,Peak,K);Tri(B+D,B-D,Peak,Shade(K,1.1));
    }
}
void Batch::Flowers(V O,double Size,C K,int Var)
{
    Grass(O,Size*1.2,Var);
    for(int j=0;j<3;j++)
    {
        double A=2.0944*j+Var;
        V Q=O+Rad(A,16*Size,(26.+7*(j%3))*Size);
        Tube(O,Q,1.7*Size,1.1*Size,0x3a8657,4);
        Oval(Q,V(10,10,6)*Size,K,5,2);
        Disk(Q+V(0,0,5.2*Size),4.*Size,0xf6ab25,6);
    }
}
void Batch::Stone(V O,double Size,int Var)
{
    C K=Var%2?0x82949e:0x9a9e9a;
    Oval(O+V(0,0,23)*Size,V(99,77,82)*Size,K,7,4,.48);
    Oval(O+V(-56,62,13)*Size,V(59,53,62)*Size,Shade(K,1.13),6,3,.4);
    Oval(O+V(68,49,8)*Size,V(37,38,29)*Size,Shade(K,.81),6,3,.4);
    if(SeasonId==3)Oval(O+V(0,0,83)*Size,V(85,60,40)*Size,0xe1ebe9,7,3,.40);
}
void Batch::FenceModel(V A,V B,int Count,C Paint)
{
    for(int i=0;i<=Count;i++)
    {
        V Q=FMath::Lerp(A,B,double(i)/Count);
        Box(Q+V(0,0,38),V(14,14,78),Shade(Paint,.86));
        Box(Q+V(0,0,77),V(17,17,6),Paint);
    }
    for(double h:{23.,55.})Beam(A+V(0,0,h),B+V(0,0,h),8.,13.,Paint);
}
void Batch::Lantern(V O,double Size)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},19,15,29,Dark,8);
    Drum({0,0,25},7,5,174,0x394d56,8);
    Drum({0,0,190},24,26,8,Dark,6);
    Drum({0,0,198},17,23,42,0xffcf64,6);
    for(int i=0;i<6;i++) Tube(Rad(i*PI/3,17,198),Rad(i*PI/3,23,240),2,2,Dark,4);
    Drum({0,0,238},33,6,21,0x395260,6);
    Oval({0,0,261},{5,5,8},0xf7ba5c,6,3);
    Frame=F;
}
void Batch::Barrel(V O,double Size)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},25,32,39,Wood,10);Drum({0,0,39},32,25,39,0xb67945,10);
    for(double h:{13.,59.})Drum({0,0,h},30,30,7,0x516168,10);
    Drum({0,0,77},27,27,5,Board);
    Frame=F;
}
void Batch::Crate(V O,double Size,C FruitColor)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Box({0,0,20},{58,77,42},TimberBrown);
    for(int i=0;i<3;i++)
    {
        double z=8.+15*i;
        for(double side:{-1.,1.})
        {
            Box({31*side,0,z},{6,78,11},Board);
            Box({0,40*side,z},{64,6,11},Wood);
        }
    }
    if(FruitColor)
    {
        for(int i=0;i<3;i++)for(int j=0;j<3;j++)
            Oval({(i-1)*17.,(j-1)*22.,43.+(i+j)%3*3},V(11),Shade(FruitColor,.94+(i+j)%3*.06),6,3);
    }
    else for(int i=0;i<4;i++)Box({0,(i-1.5)*19,42},{56,17,4},Board);
    Frame=F;
}
void Batch::Bench(V O,double S)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,S);
    for(double x:{-22.,22.})for(double y:{-60.,60.})Box({x,y,21},{7,9,43},Dark);
    for(int i=-1;i<=1;i++)Box({i*20.,0,45},{18,159,7},Board);
    for(double y:{-60.,60.})Box({23,y,66},{7,8,65},Dark);
    for(double z:{71.,91.})Box({21,0,z},{7,162,15},Wood);
    Frame=F;
}
void Batch::Arch(V O,double W,double H,C Paint)
{
    for(double side:{-1.,1.})
    {
        V Base=O+V(0,side*W*.46,0);
        Box(Base+V(0,0,H*.5),{16,16,H},Paint);
        Box(Base+V(0,0,23),{25,25,46},Chalk);
        Beam(Base+V(0,0,H*.70),Base+V(0,-side*W*.19,H),12,11,Paint);
    }
    Box(O+V(0,0,H),{23,W*1.18,17},Paint);
    Box(O+V(0,0,H+12),{42,W*1.22,11},TimberBrown);
}
void Batch::Umbrella(V O,double Size,C K)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},4,4,162,TimberBrown,6);
    for(int i=0;i<12;i++)
    {
        double a=i*PI/6;
        auto A=Rad(a,107,146),B=Rad(a+PI/6,107,146);
        C Paint=i%2?Sail:K;
        Tri(V(0,0,195),A,B,Paint);Tri(B,A,V(0,0,195),Paint);
        Quad(A-V(0,0,16),B-V(0,0,16),B,A,Paint);
    }
    Oval({0,0,193},V(9),Saffron,5,3);
    Frame=F;
}
void Batch::Boat(V O,double Size,C K,bool HasSail)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    Oval({0,0,23},{234,82,68},K,12,5,.045);
    Oval({0,0,53},{238,85,37},Chalk,12,4);
    Oval({0,0,68},{213,73,25},TimberBrown,12,4);
    Box({-10,0,88},{303,104,9},Board);
    for(int i=-1;i<=1;i++)Box({-12.+i*114,0,98},{27,134,9},Wood);
    for(double x:{-90.,90.})for(double y:{-83.,83.})Oval({x,y,50},{17,9,19},Dark,7,3);
    if(HasSail)
    {
        Drum({12,0,77},7,4,414,TimberBrown,7);
        auto Sheet=[&](V A,V B,V D,C Paint){Tri(A,B,D,Paint);Tri(D,B,A,Paint);};
        V A(12,0,472),B(-179,0,132),D(6,0,132),T(-71,43,228);
        Sheet(A,B,T,Sail);Sheet(A,T,D,Sail);Sheet(T,B,D,Chalk);
        Sheet(V(27,0,415),V(28,0,152),V(188,0,154),K);
        Sheet(V(14,0,492),V(14,0,453),V(-91,3,470),TileRed);
    }
    else
    {
        Box({-56,0,128},{149,118,97},Chalk);
        Box({-56,0,158},{152,121,45},Glass);
        Box({-56,0,188},{175,136,20},K);
        for(double y:{-61.,61.})for(double x:{-117.,-60.,2.})Box({x,y,155},{8,6,49},Sail);
        Drum({-83,0,195},9,9,58,Dark,7);Drum({-83,0,238},11,11,14,TileRed,7);
        Barrel({61,27,103},.67);Crate({106,-30,103},.75,Saffron);
    }
    Frame=F;
}
void Batch::Crop(V O,int Type,double Phase,int Seed)
{
    auto F=Frame;Local(O,FRotator(0,Seed*37.,0),.50+.55*Phase);
    bool Mature=Phase>=.99;
    C Leaf=Mature?0x7fb137:0x75ad4b;
    if(Type==0)
    {
        C Straw=Mature?0xe6ac39:0x87ae39;
        for(int i=0;i<5;i++)
        {
            double A=2*PI*i/5;
            V Stalk=Rad(A,12,58.+(i%2)*14);
            Tube(V(0,0,0),Stalk,2.5,1.6,Straw,4);
            V Z=Stalk+Rad(A,7.,23);
            Tube(Stalk,Z,6,2,Mature?0xffcf46:0x94be49,5);
            V Mid=Stalk*.63;
            auto Left=Mid+Rad(A+PI/2,4,0);auto Tip=Mid+Rad(A,20,18);
            Tri(Mid,Left,Tip,Straw);Tri(Tip,Left,Mid,Straw);
        }
    }
    else
    {
        Grass({0,0,0},1.35,Seed%7);
        for(int i=0;i<5;i++)Oval(Rad(i*1.25,15,15),V(15,13,17),Shade(Leaf,.78+i*.05),5,3);
        if(Phase>.46)
        {
            if(Type==2||Type==3)
            {
                for(int i=0;i<4;i++)Oval(Rad(i*1.57,18,26.+i*5),V(12),Goods[Type].Shade,6,3);
            }
            else
            {
                Oval({0,0,23},V(Type==1?16:25,Type==1?16:24,21),Goods[Type].Shade,8,4,.14);
                Tube({0,0,42},{4,0,53},4,2,0x648833,4);
            }
        }
    }
    Frame=F;
}
void Batch::Object(const FTINode& N,int I,int Day,bool Low)
{
    V Q=WorldAt(I,Pt(N.Cell),-3);
    int k=N.Variant;
    TileSeed=I*83+N.Cell.X*24+N.Cell.Y;
    Set(Q,k*79.);
    if(N.RestUntil>Day)
    {
        if(N.Kind==Tree){Drum({0,0,0},27,23,39,TimberBrown,8);Drum({0,0,39},22,22,2,Board,8);}
        if(N.Kind==Fruit)Oval({0,0,26},{83,76,48},Green,7,3,.32);
        return;
    }
    switch(N.Kind)
    {
        case Tree:TreeModel({0,0,0},.96+k*.063,I==2&&k%2==0?5:k%5,k);break;
        case Boulder:Stone({0,0,0},1.18,k);break;
        case Fruit:
            for(int j=0;j<4;j++)
            {
                V P0=Rad(j*PI*.5,42,44);
                Oval(P0,V(69,63,59),j%2?0x549553:0x718f39,8,4,.31);
                for(int n=0;n<5;n++)Oval(P0+Rad(n*1.256,48,39),V(10),0xd83b57,5,3);
            }
            break;
        case Litter:
            Box({6,3,15},{44,28,26},0xad8155,FRotator(0,32,0));
            Tube({-23,44,13},{9,43,16},12,12,0x448b7a,7);
            Box({-40,-24,12},{23,43,6},Sail,FRotator(0,-40,0));break;
        case Wildflower:
            for(int i=0;i<8;i++)Flowers(Rad(i*.8,48,0),1.12,i%3?Saffron:Chalk,i);break;
        case Pool:
            Set(Q);Tube({0,0,0},{0,0,100},6,6,TimberBrown,7);Box({0,0,90},{12,63,42},Blue);
            for(double x:{-8.,8.}){Oval({x,0,90},{5,18,10},Sail,6,3);Oval({x,18,90},{5,7,12},Sail,6,3);}
            break;
        case TidePool:
            for(int i=0;i<5;i++)Oval(Rad(i*1.256,53,9),V(22,16,12),i%2?0xdb9988:0xf8e7c8,6,3);
            if(Low)Animal({0,0,13},0,3,0);
            break;
        case Vista:
            Set(Q);
            for(double x:{-50.,50.})Tube({x,0,0},{0,0,115},6,6,Wood,6);
            Tube({0,0,115},{0,0,0},7,6,TimberBrown,6);
            Tube({-70,0,92},{64,0,151},19,26,N.Found?Blue:Saffron,10);
            Tube({-78,0,89},{-65,0,94},14,14,Dark,10);Tube({65,0,151},{72,0,155},28,28,Dark,10);break;
        default:break;
    }
}
}



