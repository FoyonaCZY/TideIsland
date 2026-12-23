#include "IslandClay.h"
#if !UE_BUILD_SHIPPING
#include "HAL/IConsoleManager.h"
#endif
namespace Tide::Clay
{
static void LeafCluster(Batch& M,V At,V Radius,C Paint,int Seed)
{
    const int Steps=M.Detail?9:7;
    const int Start=M.Pos.Num();
    constexpr double Width[]={.26,1.,.79,.16};
    constexpr double Height[]={-.31,0.,.61,1.};
    for(int Row=0;Row<4;++Row)for(int I=0;I<Steps;++I)
    {
        const double Angle=I*2*PI/Steps+Seed*.37;
        const double Wave=1.+(Noise(I,Row,Seed)-.5)*.19;
        const V RingDirection(FMath::Cos(Angle),FMath::Sin(Angle),Height[Row]);
        const V Point=At+V(RingDirection.X*Radius.X*Width[Row]*Wave,RingDirection.Y*Radius.Y*Width[Row]*Wave,Radius.Z*(Height[Row]+(Noise(I,3,Seed)-.5)*.07));
        const V VertexNormal=V(RingDirection.X/Radius.X,RingDirection.Y/Radius.Y,(Height[Row]+.16)*1.4/Radius.Z).GetSafeNormal();
        M.Vertex(Point,VertexNormal,Shade(Paint,.89+Row*.058+(Noise(I,0,Seed)-.5)*.08));
        if(Row>0)
        {
            const int A=Start+(Row-1)*Steps+I,B=Start+(Row-1)*Steps+(I+1)%Steps;
            M.TriangleIndex(A,B,B+Steps);M.TriangleIndex(A,B+Steps,A+Steps);
        }
    }
    const int Bottom=M.Vertex(At+V(0,0,-Radius.Z*.34),-V::UpVector,Shade(Paint,.77));
    const int Top=M.Vertex(At+V(0,0,Radius.Z*1.02),V::UpVector,Shade(Paint,1.08));
    for(int I=0;I<Steps;++I)
    {
        M.TriangleIndex(Bottom,Start+(I+1)%Steps,Start+I);
        M.TriangleIndex(Top,Start+Steps*3+I,Start+Steps*3+(I+1)%Steps);
    }
}

static void PointedLeaf(Batch& M,V Start,V End,double Width,C Paint)
{
    const V Along=End-Start;
    const V Side=V::CrossProduct(Along,V::UpVector).GetSafeNormal()*Width;
    const V Middle=Start+Along*.49+V(0,0,Width*.23);
    M.Tri(Start,Middle-Side,End,Paint);M.Tri(Start,End,Middle+Side,Shade(Paint,1.08));
    M.Tri(Start,End,Middle-Side,Shade(Paint,.84));M.Tri(Start,Middle+Side,End,Shade(Paint,.89));
}

static void Blossom(Batch& M,V At,double Size,C Paint,int Seed)
{
    for(int I=0;I<5;++I)
    {
        const double Angle=I*2*PI/5.+Seed*.43;
        M.Oval(At+Rad(Angle,12*Size,2.+(I%2)*Size),V(12,9,4)*Size,Shade(Paint,.95+I*.023),5,2);
    }
    M.Oval(At+V(0,0,5*Size),V(7,7,4)*Size,0xe9bf57,6,2);
}

static void RoundedStone(Batch& M,V At,V Radius,C Paint,int Seed)
{
    constexpr double Width[]={.61,.96,1.,.73,.18};
    constexpr double Height[]={-.6,-.18,.25,.76,.96};
    const int Steps=M.Detail?11:8,Start=M.Pos.Num();
    for(int Row=0;Row<5;++Row)for(int I=0;I<Steps;++I)
    {
        const double A=2*PI*I/Steps+Seed*.37;
        const double Ripple=1.+(Noise(I,Row,Seed)-.5)*.17;
        const V U(FMath::Cos(A),FMath::Sin(A),Height[Row]);
        const V N=V(U.X/Radius.X,U.Y/Radius.Y,(Height[Row]+.08)/Radius.Z).GetSafeNormal();
        M.Vertex(At+V(U.X*Radius.X*Width[Row]*Ripple,U.Y*Radius.Y*Width[Row]*Ripple,Radius.Z*(Height[Row]+(Noise(I,1,Seed)-.5)*.09)),N,Shade(Paint,.88+Row*.051+Noise(I,3,Seed)*.035));
        if(Row>0)
        {
            const int A0=Start+(Row-1)*Steps+I,B0=Start+(Row-1)*Steps+(I+1)%Steps;
            M.TriangleIndex(A0,B0,B0+Steps);M.TriangleIndex(A0,B0+Steps,A0+Steps);
        }
    }
    const int Top=M.Vertex(At+V(0,0,Radius.Z),V::UpVector,Shade(Paint,1.12));
    for(int I=0;I<Steps;++I)M.TriangleIndex(Top,Start+Steps*4+I,Start+Steps*4+(I+1)%Steps);
}

static void PineSpray(Batch& M,V At,double Radius,double Height,C Paint,int Seed)
{
    const int Steps=M.Detail?12:9,Start=M.Pos.Num();
    constexpr double Width[]={.27,.79,1.,.79,.42,.09};
    constexpr double Z[]={-.52,-.19,.08,.42,.81,1.14};
    for(int Row=0;Row<6;++Row)for(int I=0;I<Steps;++I)
    {
        const double Angle=I*2*PI/Steps+Seed*.48;
        const double Lobes=.93+.075*FMath::Sin(Angle*3.+Seed*.7)+.035*FMath::Sin(Angle*5.+.8);
        const double Ripple=1.+(Noise(I,Row,Seed)-.5)*.07;
        const V Offset(FMath::Cos(Angle)*Radius*Width[Row]*Lobes*Ripple+Row*1.2,FMath::Sin(Angle)*Radius*Width[Row]*.85*Lobes*Ripple,Height*(Z[Row]+.035*FMath::Sin(Angle*3.+Seed)));
        const V VertexNormal=V(FMath::Cos(Angle)/Radius,FMath::Sin(Angle)/(Radius*.85),(Z[Row]+.04)/Height).GetSafeNormal();
        M.Vertex(At+Offset,VertexNormal,Shade(Paint,.86+Row*.037+Noise(I,0,Seed)*.055));
        if(Row>0)
        {
            const int A=Start+(Row-1)*Steps+I,B=Start+(Row-1)*Steps+(I+1)%Steps;
            M.TriangleIndex(A,B,B+Steps);M.TriangleIndex(A,B+Steps,A+Steps);
        }
    }
    const int Bottom=M.Vertex(At+V(0,0,-Height*.55),-V::UpVector,Shade(Paint,.77));
    const int Top=M.Vertex(At+V(5,1,Height*1.18),V::UpVector,Shade(Paint,1.08));
    for(int I=0;I<Steps;++I)
    {
        M.TriangleIndex(Bottom,Start+(I+1)%Steps,Start+I);
        M.TriangleIndex(Top,Start+Steps*5+I,Start+Steps*5+(I+1)%Steps);
    }
}

static void PineCrown(Batch& M,V At,double Radius,double Height,C Paint,int Seed)
{
    const int Steps=M.Detail?16:12,Start=M.Pos.Num();
    constexpr double Width[]={.25,.68,.96,1.,.79,.86,.66,.68,.46,.43,.22,.11,.015};
    constexpr double Z[]={0.,.04,.105,.19,.28,.36,.47,.58,.68,.79,.88,.955,1.};
    for(int Row=0;Row<UE_ARRAY_COUNT(Width);++Row)for(int I=0;I<Steps;++I)
    {
        const double Angle=I*2*PI/Steps+Seed*.29;
        const double Sweep=FMath::Sin(Angle*3.+Row*.73+Seed*.6)*.066+FMath::Sin(Angle*5.+Row*.39)*.026;
        const double Directional=1.+.075*FMath::Cos(Angle-.6)+Sweep;
        const double X=FMath::Cos(Angle)*Radius*Width[Row]*Directional+7*Z[Row],Y=FMath::Sin(Angle)*Radius*Width[Row]*.88*Directional+4*FMath::Sin(Z[Row]*2.5);
        const double HeightWave=(Row>0&&Row<12?FMath::Sin(Angle*3.+Seed*.4+Row*.6)*4.2:0);
        const double Previous=Width[FMath::Max(0,Row-1)],Next=Width[FMath::Min(12,Row+1)];
        const double Slope=(Previous-Next)*Radius/(Height*.17);
        const V VertexNormal=V(FMath::Cos(Angle),FMath::Sin(Angle)/.88,Slope).GetSafeNormal();
        M.Vertex(At+V(X,Y,Z[Row]*Height+HeightWave),VertexNormal,Shade(Paint,.88+Z[Row]*.18+Noise(I,1,Seed)*.035));
        if(Row>0)
        {
            const int A=Start+(Row-1)*Steps+I,B=Start+(Row-1)*Steps+(I+1)%Steps;
            M.TriangleIndex(A,B,B+Steps);M.TriangleIndex(A,B+Steps,A+Steps);
        }
    }
    const int Bottom=M.Vertex(At-V(0,0,2),-V::UpVector,Shade(Paint,.76));
    for(int I=0;I<Steps;++I)M.TriangleIndex(Bottom,Start+(I+1)%Steps,Start+I);
}

void Batch::TreeModel(V O,double Size,int Type,int Var)
{
    const auto Saved=Frame;
    Local(O,FRotator(0,Var*41.,0),Size);
    Type=FMath::Clamp(Type,0,5);
    const C Bark=Type==3?0xc7c8af:Type==5?0xa08454:Var%2?0x8b6243:0x74513d;
    C Leaf=Type==1?0x356f58:Type==2?0x729c41:Type==3?0x78a768:Type==4?0x7eab61:0x5a975c;
    if(SeasonId==2&&Type!=1&&Type!=2&&Type!=5)Leaf=Var%3==0?0xc87a3d:Var%3==1?0xc4a247:0xad873f;
    if(SeasonId==3)Leaf=Mix(Leaf,0x8ba291,.24);
    const bool Winter=SeasonId==3&&(Type==0||Type==3||Type==4);
    const bool Bloom=SeasonId==0&&(Type==4||(Type==0&&Var%7==4));
    for(int I=0;I<4;++I)
        Tube({0,0,20},Rad(I*PI*.5+.31,38+(I%2)*9.,1),Type==3?8:12,2.8,Bark,5,false);
    auto Crown=[&](V At,V Radius,int Seed)
    {
        LeafCluster(*this,At,Radius,Shade(Leaf,.92+Noise(Seed,Var,21)*.15),Seed+Var*7);
        if(SeasonId==3)LeafCluster(*this,At+V(0,0,Radius.Z*.69),V(Radius.X*.77,Radius.Y*.75,Radius.Z*.20),0xe7eee0,Seed+3);
    };
    if(Type==1)
    {
        Tube({0,0,-4},{8,-4,193},20,12,Bark,7,false);
        Tube({8,-4,193},{6,2,378},12,3,Bark,6,false);
        PineCrown(*this,{7,-3,112},85,282,Leaf,Var+31);
        const int Branches=5;
        for(int Index=0;Index<Branches;++Index)
        {
            const double Progress=Index/double(Branches-1),Angle=Index*2.399+Var*.18;
            const double Reach=78.-Progress*38.,Radius=44.-Progress*20.;
            const V Joint(7,-3,142+Progress*185.),End=Joint+Rad(Angle,Reach,7.+Noise(Index,1,Var)*7.);
            Tube(Joint,End,7-Progress*3.8,2.1,Bark,5,false);
            PineSpray(*this,End,Radius,16.-Progress*4.,Shade(Leaf,.96+Noise(Index,2,Var)*.09),Var*13+Index);
            if(SeasonId==3)LeafCluster(*this,End+V(1,0,10),V(Radius*.70,Radius*.55,5),0xe7eee0,Index+7);
            if(Detail)PointedLeaf(*this,End+Rad(Angle,Radius*.58,6),End+Rad(Angle,Radius*1.04,8),6,Shade(Leaf,1.05));
        }
        if(SeasonId==3)PineSpray(*this,{12,-1,368},15,19,0xe7eee0,Var+71);
    }
    else if(Type==5)
    {
        const V Trunk[]={V(0,0,-5),V(8,0,100),V(23,5,210),V(28,8,307)};
        for(int I=0;I<3;++I)Tube(Trunk[I],Trunk[I+1],18-I*3.,15-I*3.,Bark,7,false);
        if(Detail)for(int I=0;I<8;++I)Drum({3+I*3.,I*.7,29.+I*33.},17-I*.8,17-I*.8,4,Shade(Bark,.82),8);
        const int Count=Detail?8:7;
        for(int I=0;I<Count;++I)
        {
            const double Angle=2*PI*I/Count;
            const V Base(28,8,307),Middle=Base+Rad(Angle,75,36+(I%2)*9.),End=Base+Rad(Angle,151,-40+(I%3)*9.);
            const C Paint=I%2?0x69a15a:0x458d64;
            Tube(Base,Middle,4,2.5,Shade(Paint,.8),4,false);Tube(Middle,End,2.5,.8,Shade(Paint,.8),4,false);
            const int Blades=Detail?5:4;
            for(int J=0;J<Blades;++J)
            {
                const double T=(J+1.)/(Blades+1);
                const V Along=T<.5?FMath::Lerp(Base,Middle,T*2):FMath::Lerp(Middle,End,(T-.5)*2);
                for(double Side:{-1.,1.})
                    PointedLeaf(*this,Along,Along+Rad(Angle+Side*.77,48*(1.-T*.52),-13-T*17),7.8-T*3,Shade(Paint,.93+J*.035));
            }
            PointedLeaf(*this,Middle,End+Rad(Angle,7),10,Paint);
        }
        for(int I=0;I<3;++I)Oval(V(28,8,292)+Rad(I*2.094,17,0),{13,12,16},0x99784b,7,4);
    }
    else if(Type==2)
    {
        Tube({0,0,-5},{5,0,79},20,14,Bark,7,false);Tube({5,0,79},{0,3,165},14,5,Bark,6,false);
        for(int I=0;I<3;++I)
        {
            const double A=I*2.0944+.4;
            const V Fork=Rad(A,54,136+I*12.);
            Tube({5,0,75},Fork,11,5,Bark,6,false);
            for(int Side:{-1,1})
            {
                const V End=Fork+Rad(A+Side*.68,33,29+Side*6.);
                Tube(Fork,End,5,2.3,Bark,5,false);Crown(End,{53,47,37},I*3+Side+8);
                Oval(End+Rad(A,37,-1),{12,12,13},(I+Side)%2?0xe8ad38:0xd96c3f,7,4);
                if(Detail)PointedLeaf(*this,End+Rad(A,30,28),End+Rad(A,66,33),10,Shade(Leaf,1.1));
            }
        }
        Crown({0,3,207},{60,55,42},31);
    }
    else if(Type==3)
    {
        for(int Stem=0;Stem<2;++Stem)
        {
            const V Base(Stem*32.-14,Stem*9.-3,0),Joint=Base+V(Stem?7:-4,1,161),Tip=Base+V(Stem?20:-6,3,Stem?312.:351.);
            Tube(Base,Joint,13-Stem*2.,9-Stem,Bark,6,false);Tube(Joint,Tip,9-Stem,2.5,Bark,6,false);
            for(int I=0;I<3;++I)
            {
                const V End=FMath::Lerp(Joint,Tip,.12+I*.28)+Rad(I*2.5+Stem*2.,31-I*5.,8);
                Tube(FMath::Lerp(Joint,Tip,I*.27),End,5,1.4,0x8b8a6e,5,false);
                if(!Winter||I%2==0)Crown(End,V(42-I*4.,39-I*3.,48),I+Stem*7);
            }
            if(!Winter)
            {
                Crown(FMath::Lerp(Joint,Tip,.43)+V(4,0,0),{37,33,61},19+Stem*5);
                Crown(FMath::Lerp(Joint,Tip,.78)+V(0,0,2),{30,28,49},20+Stem*5);
            }
            if(Detail)for(int I=0;I<7;++I)Box(Base+V(-10+I*.6,0,30+I*39.),{4,10+I%2*5.,3},0x747a64,FRotator(0,0,I%2?13:-8));
        }
    }
    else
    {
        const bool Spreading=Type==4;
        Tube({0,0,-5},{-9,3,Spreading?94.:115.},23,16,Bark,7,false);
        Tube({-9,3,Spreading?94.:115.},{11,-4,Spreading?161.:236.},16,5,Bark,6,false);
        const int Count=5;
        for(int I=0;I<Count;++I)
        {
            const double A=I*2.399+Var*.18;
            const V Joint(-7,2,(Spreading?94:119)+I*8.);
            const V Fork=Rad(A,Spreading?65.+I%2*12.:68.+I%2*14.,(Spreading?157:194)+I%3*24.);
            const V End=Fork+Rad(A+.19,Spreading?21.:10.,Spreading?28.:16.);
            Tube(Joint,Fork,11-I*.8,5,Bark,6,false);Tube(Fork,End,5,2.3,Bark,5,false);
            if(!Winter||I%2==0)
            {
                if(Bloom&&Spreading)
                {
                    Crown(Fork+V(0,0,12),{47,41,31},I);
                    Blossom(*this,End+V(0,0,19),.88,I%2?0xefbdba:0xf1d6c7,I);
                    Blossom(*this,End+Rad(A+.87,23,9),.70,0xf1d3c4,I+5);
                    Blossom(*this,End+Rad(A-.93,20,13),.66,0xe9b3b3,I+11);
                    if(Detail)Blossom(*this,Fork+Rad(A+1.8,22,33),.55,0xf4d5cc,I+19);
                }
                else
                {
                    Crown(End,V(Spreading?58.:66.,Spreading?50.:59.,Spreading?40.:39.),I);
                    if(Bloom&&I%2==0)Blossom(*this,End+Rad(A,29,28),.92,0xf0c7c0,I);
                }
            }
            if(Detail&&!Winter)PointedLeaf(*this,End+Rad(A,31,18),End+Rad(A,72,26),12,Shade(Leaf,1.08));
        }
        if(!Spreading&&!Winter)Crown({9,-3,279},{69,61,43},19);
        if(Spreading&&!Winter)Crown({9,-3,174},Bloom?V(42,38,27):V(57,50,34),42);
    }
    if(Detail)
    {
        for(int I=0;I<3;++I)
        {
            const V At=Rad(I*2.2+Var*.6,36+I*7.,2);
            PointedLeaf(*this,At,At+Rad(I*1.7,19,1),5,SeasonId==2?0xad7a3f:0x88965d);
        }
    }
    Frame=Saved;
}
void Batch::Grass(V O,double Size,int Var)
{
    const C Paint=SeasonId==2?0xb59a55:SeasonId==3?0x8e9d88:Var%2?0x7b9f57:0x619351;
    for(int I=0;I<3;++I)
    {
        const double Angle=Var*1.37+I*2.31;
        const double Height=(18.+((I+Var+9)%3)*6)*Size;
        const V Base=O+Rad(Angle,3.5*Size,0),Tip=Base+Rad(Angle,9*Size,Height);
        const V Side=Rad(Angle+PI*.5,(I==1?3.1:2.3)*Size),Middle=Base+Rad(Angle,3.1*Size,Height*.59);
        const C Leaf=Shade(Paint,.92+I*.065);
        if(I==1||Detail==0)
        {
            Tri(Base-Side,Base+Side,Tip,Leaf);Tri(Tip,Base+Side,Base-Side,Shade(Leaf,.88));
        }
        else
        {
            Tri(Base,Middle-Side,Tip,Leaf);Tri(Base,Tip,Middle+Side,Shade(Leaf,1.08));
            Tri(Base,Tip,Middle-Side,Shade(Leaf,.83));Tri(Base,Middle+Side,Tip,Shade(Leaf,.89));
        }
    }
}
void Batch::Flowers(V O,double Size,C K,int Var)
{
    Grass(O,Size*.86,Var);
    const int Count=Detail?3:2;
    for(int I=0;I<Count;++I)
    {
        const double A=I*2.399+Var*.91;
        const V Base=O+Rad(A,4*Size,0),Joint=Base+Rad(A,5*Size,(17+I*3.)*Size),Tip=Base+Rad(A,13*Size,(31+I*6.)*Size);
        Tube(Base,Joint,1.4*Size,1.1*Size,0x507a43,4,false);
        Tube(Joint,Tip,1.1*Size,.6*Size,0x618b48,4,false);
        PointedLeaf(*this,Joint,Joint+Rad(A+1.2,13*Size,4*Size),3.4*Size,0x75a05b);
        for(int Petal=0;Petal<5;++Petal)
        {
            const double Angle=Petal*2*PI/5.+A;
            const V Edge=Tip+Rad(Angle,9*Size,2*Size),Side=Rad(Angle+PI*.5,3.8*Size);
            const V Heart=Tip+Rad(Angle,4.5*Size,3.5*Size);
            Tri(Tip,Heart-Side,Edge,K);Tri(Tip,Edge,Heart+Side,Shade(K,1.08));
            Tri(Tip,Edge,Heart-Side,Shade(K,.9));Tri(Tip,Heart+Side,Edge,K);
        }
        Oval(Tip+V(0,0,3.8*Size),V(3.4,3.4,2.7)*Size,0xe0af3f,6,2);
    }
}
void Batch::Stone(V O,double Size,int Var)
{
    const auto Saved=Frame;
    Local(O,FRotator(0,Var*23.,0),Size);
    const C Paint=Var%3==0?0x879c9c:Var%3==1?0x9da69b:0xa7a697;
    RoundedStone(*this,{0,0,36},{89,68,76},Paint,Var+7);
    RoundedStone(*this,{-57,43,19},{48,42,44},Shade(Paint,.96),Var+2);
    RoundedStone(*this,{65,42,8},{30,29,26},Shade(Paint,.88),Var+9);
    if(Detail)
    {
        RoundedStone(*this,{-79,-44,3},{17,15,12},Shade(Paint,1.02),Var+11);
        LeafCluster(*this,{-29,-24,72},{31,25,5},0x829466,Var);
        Tube({-42,-38,69},{-3,-44,77},1.4,1.2,0xb8beb0,4,false);
        Tube({-3,-44,77},{27,-32,75},1.2,.7,0xb8beb0,4,false);
    }
    if(SeasonId==3)LeafCluster(*this,{0,0,98},{63,49,13},0xe7eee2,Var+3);
    Frame=Saved;
}
void Batch::FenceModel(V A,V B,int Count,C Paint)
{
    Count=FMath::Max(1,Count);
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
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,Size);
    Drum({0,0,0},25,31,39,TimberBrown,12);Drum({0,0,39},31,25,39,TimberBrown,12);
    for(int I=0;I<12;++I)
    {
        const double A=I*PI/6.+.018,B=(I+1)*PI/6.-.018;
        const C Paint=Shade(I%2?Wood:0xb9834e,.94+Noise(I,3,TileSeed)*.12);
        Quad(Rad(A,25,2),Rad(B,25,2),Rad(B,32,39),Rad(A,32,39),Paint);
        Quad(Rad(A,32,39),Rad(B,32,39),Rad(B,25,77),Rad(A,25,77),Shade(Paint,1.04));
    }
    for(int I=0;I<2;++I)
    {
        const double Z=I?59.:13.,Radius=I?30.7:29.2;
        Tube({0,0,Z},{0,0,Z+7},Radius,Radius,0x54696b,12,false);
        if(Detail)for(int J=0;J<4;++J)Oval(Rad(J*PI*.5+.4,Radius+.3,Z+3.5),V(1.8),0xb7bba5,5,2);
    }
    Drum({0,0,77},26,26,3,TimberBrown,12);
    for(int I=0;I<4;++I)
    {
        const double Y=-18.+I*12.,Length=2*FMath::Sqrt(26.*26.-Y*Y)-1;
        Box({0,Y,81},{Length,10.4,4},I%2?Board:0xd6a46e);
    }
    if(Detail){Drum({8,8,83},4.5,4.5,2.5,TimberBrown,7);Box({8,8,86},{5,1,1},0xb3976d);}
    Frame=Saved;
}
void Batch::Crate(V O,double Size,C FruitColor)
{
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,Size);
    Box({0,0,4},{59,77,7},TimberBrown);
    for(double X:{-29.,29.})for(double Y:{-37.,37.})Box({X,Y,24},{8,8,47},0xb27d49);
    for(int i=0;i<3;i++)
    {
        double z=8.+15*i;
        for(double side:{-1.,1.})
        {
            Box({31*side,0,z},{6,78,11},Board);
            Box({0,40*side,z},{64,6,11},Wood);
        }
    }
    if(Detail)for(double X:{-34.5,34.5})for(double Y:{-32.,32.})for(double Z:{10.,37.})
        Oval({X,Y,Z},{1.4,2,2},0x62655a,5,2);
    if(FruitColor)
    {
        for(int i=0;i<3;i++)for(int j=0;j<3;j++)
        {
            Oval({(i-1)*17.,(j-1)*22.,43.+(i+j)%3*3},V(11),Shade(FruitColor,.94+(i+j)%3*.06),6,3);
            if(Detail&&(i+j)%2==0)Tube({(i-1)*17.,(j-1)*22.,52.+(i+j)%3*3},{(i-1)*17.+2,(j-1)*22.,57.+(i+j)%3*3},1.3,.6,TimberBrown,4,false);
        }
    }
    else for(int i=0;i<4;i++)Box({0,(i-1.5)*19,42},{56,17,4},Board);
    Frame=Saved;
}
void Batch::Bench(V O,double S)
{
    const auto Saved=Frame;Local(O,FRotator::ZeroRotator,S);
    for(double Y:{-60.,60.})
    {
        Beam({-24,Y,1},{-18,Y,43},8,10,0x496461);
        Beam({25,Y,1},{19,Y,43},8,10,0x496461);
        Beam({-23,Y,17},{24,Y,17},7,8,TimberBrown);
        Beam({19,Y,43},{30,Y,101},7,8,0x496461);
        Beam({-18,Y,19},{19,Y,40},6,7,TimberBrown);
    }
    for(int I=-1;I<=1;++I)Box({I*20.,0,46},{18,159,7},I%2?Board:0xd1a06d);
    for(int I=0;I<2;++I)Box({25+I*4.,0,73.+I*20.},{8,162,15},Wood,FRotator(-10,0,0));
    for(double Y:{-76.,76.})
    {
        Beam({-20,Y,48},{-20,Y,66},6,7,0x496461);
        Beam({-23,Y,67},{29,Y,76},9,8,Board);
    }
    if(Detail)for(double Y:{-61.,61.})for(double Z:{73.,93.})Oval({20+(Z-73)*.2,Y,Z},{1.7,2,2},0x6c705a,5,2);
    Frame=Saved;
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
        const V MiddleA=Rad(a,58,181),MiddleB=Rad(a+PI/6,58,181);
        C Paint=i%2?Sail:K;
        Tri(V(0,0,195),MiddleA,MiddleB,Paint);Tri(MiddleB,MiddleA,V(0,0,195),Paint);
        Quad(MiddleA,A,B,MiddleB,Paint);Quad(MiddleB,B,A,MiddleA,Shade(Paint,.92));
        Quad(A-V(0,0,16),B-V(0,0,16),B,A,Paint);
        if(Detail&&i%3==0)
        {
            Tube({0,0,191},MiddleA-V(0,0,3),1.6,1.2,Board,4,false);
            Tube(MiddleA-V(0,0,3),A-V(0,0,3),1.2,1,Board,4,false);
        }
    }
    Oval({0,0,193},V(9),Saffron,5,3);
    Frame=F;
}
void Batch::Boat(V O,double Size,C K,bool HasSail)
{
    auto F=Frame;Local(O,FRotator::ZeroRotator,Size);
    constexpr double Stations[]={-225.,-179.,-100.,20.,132.,207.,238.};
    constexpr double Widths[]={34.,67.,81.,82.,62.,31.,0.};
    constexpr double Keels[]={2.,-19.,-34.,-36.,-26.,-4.,36.};
    constexpr double Rims[]={71.,73.,75.,77.,80.,85.,88.};
    auto Section=[&](int Index,int Side)
    {
        const double Across=Side==0?-1.:Side==1?-.72:Side==2?0.:Side==3?.72:1.;
        const double Height=Side==0||Side==4?Rims[Index]:Side==2?Keels[Index]:(Rims[Index]+Keels[Index])*.40;
        return V(Stations[Index],Widths[Index]*Across,Height);
    };
    for(int I=0;I<6;++I)
    {
        for(int Side=0;Side<4;++Side)
            Quad(Section(I,Side),Section(I+1,Side),Section(I+1,Side+1),Section(I,Side+1),Shade(K,Side==1||Side==2?.88:1.));
        for(int Side:{0,4})
        {
            const V A=Section(I,Side),B=Section(I+1,Side);
            Tube(A,B,6,6,Chalk,6,false);
            Quad(A+V(0,(Side==0?1:-1)*5.,-7),B+V(0,(Side==0?1:-1)*5.,-7),V(B.X,B.Y*.80,54),V(A.X,A.Y*.80,54),TimberBrown);
        }
        Quad({Stations[I],-Widths[I]*.80,54},{Stations[I+1],-Widths[I+1]*.80,54},{Stations[I+1],Widths[I+1]*.80,54},{Stations[I],Widths[I]*.80,54},0xa97a4d);
    }
    for(int Side=0;Side<4;++Side)Tri({-225,0,38},Section(0,Side+1),Section(0,Side),Shade(K,.94));
    Tube({238,0,35},{238,0,93},6,5,Chalk,7);
    Box({-224,0,9},{13,7,54},TimberBrown);
    for(int I=-2;I<=2;++I)Box({-10,I*21.,87},{303,19,8},I%2?Board:0xd2a373);
    for(int i=-1;i<=1;i++)Box({-12.+i*114,0,98},{27,134,9},Wood);
    for(double x:{-90.,90.})for(double y:{-83.,83.})
    {
        Oval({x,y,50},{17,9,19},Dark,7,3);
        Tube({x,y*.92,76},{x,y,62},1.5,1.3,0xc1b38e,4,false);
    }
    if(HasSail)
    {
        Drum({12,0,77},7,4,414,TimberBrown,7);
        Tube({12,0,132},{-179,0,132},4,3,Wood,6);
        Tube({12,0,477},{226,0,90},1.7,1.4,0xbdac83,4,false);
        Tube({12,0,477},{-218,0,79},1.7,1.4,0xbdac83,4,false);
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
        Barrel({61,27,91},.67);Crate({106,-30,103},.75,Saffron);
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
static void BerryBush(Batch& M,bool Ripe,int Seed)
{
    for(int I=0;I<3;++I)
    {
        const double A=I*2.094+Seed*.4;
        const V Tip=Rad(A,33,39+I*6.);
        M.Tube({0,0,-2},Tip,5,2,TimberBrown,5,false);
        LeafCluster(M,Tip,{43,37,29},I%2?0x689554:0x7c9d56,Seed+I);
        if(Ripe)for(int J=0;J<3;++J)
        {
            const V At=Tip+Rad(A+(J-1)*.68,35,4.+J%2*4.);
            M.Oval(At,V(6.5),J%2?0xc75f65:0x964f67,6,3);
            if(M.Detail)M.Oval(At+V(-2,-2,5),V(1.2),0xf4cfaa,5,2);
        }
    }
}

static void ShoreCrab(Batch& M)
{
    const C ShellPaint=0xd67f5d;
    M.Oval({0,0,11},{21,16,9},ShellPaint,10,5,.035);
    M.Oval({0,-1,17},{15,11,4},0xe6a17c,8,4);
    for(double Side:{-1.,1.})
    {
        for(int I=0;I<4;++I)
        {
            const V Joint(Side*29,-14+I*10.,9),Foot(Side*(36-I*2.),-23+I*14.,2);
            M.Tube({Side*15,-10+I*7.,10},Joint,2.3,1.7,ShellPaint,4,false);
            M.Tube(Joint,Foot,1.7,.7,ShellPaint,4,false);
        }
        M.Tube({Side*15,-12,12},{Side*25,-28,17},3.5,3,ShellPaint,5,false);
        M.Oval({Side*25,-32,18},{8,10,6},ShellPaint,7,4);
        M.Tube({Side*29,-35,19},{Side*28,-44,22},3,1,0xf0c2a1,5);
        M.Tube({Side*21,-35,18},{Side*22,-42,21},2.4,.8,0xf0c2a1,5);
        M.Tube({Side*8,-11,19},{Side*9,-14,24},1.5,1.1,ShellPaint,4,false);
        M.Oval({Side*9,-14,25},V(2.1),Dark,6,3);
    }
}

static void TideShells(Batch& M,int Seed,bool Empty)
{
    const int Count=Empty?3:5;
    for(int I=0;I<Count;++I)
    {
        const V At=Rad(I*2*PI/Count+Seed*.13,Empty?41.:54.,4);
        M.Oval(At,{17,12,6},I%2?0xe1b69b:0xf3ddbe,8,3);
        if(M.Detail)for(int J=-1;J<=1;++J)
            M.Tube(At+V(-11,J*2.,3),At+V(9,J*6.,4),.9,.7,0xf9ead0,4,false);
    }
    const auto Saved=M.Frame;
    M.Local({37,-24,0},FRotator(0,Seed*17.,0));
    for(int I=0;I<5;++I)
    {
        const auto BranchFrame=M.Frame;M.Local(V::ZeroVector,FRotator(0,I*72.,0));
        M.Oval({11,0,3},{13,4,3},0xcf9676,6,3);M.Frame=BranchFrame;
    }
    M.Oval({0,0,3},{7,7,3.5},0xd6a584,7,3);
    M.Frame=Saved;
}

void Batch::Object(const FTINode& N,int I,int Day,bool Low)
{
    V Q=WorldAt(I,Pt(N.Cell),-3);
    int k=N.Variant;
    TileSeed=I*83+N.Cell.X*24+N.Cell.Y;
    Set(Q,k*79.);
    if(N.RestUntil>Day)
    {
        if(N.Kind==Tree)
        {
            Drum({0,0,0},27,23,38,TimberBrown,9);Drum({0,0,38},23,22,3,Board,9);
            Ring({0,0,41.5},16,1.3,0xa5794c,12);Ring({0,0,41.6},8,1.2,0xa5794c,10);
            for(int J=0;J<4;++J)Tube({0,0,17},Rad(J*PI*.5+.23,42,0),9,2,TimberBrown,5,false);
            if(Detail)for(int J=0;J<3;++J)Box(Rad(J*2.3,33,2),{12,5,3},Board,FRotator(0,J*41.,0));
        }
        else if(N.Kind==Boulder)
        {
            Disk({0,0,1},46,0x9a987d,12);
            RoundedStone(*this,{-23,7,3},{22,18,13},0x99a192,k);
            RoundedStone(*this,{17,-12,2},{17,21,11},0xa4aa9d,k+1);
        }
        else if(N.Kind==Fruit)BerryBush(*this,false,k);
        else if(N.Kind==Wildflower)Grass({0,0,0},1.05,k);
        else if(N.Kind==TidePool)TideShells(*this,k,true);
        return;
    }
    switch(N.Kind)
    {
        case Tree:TreeModel({0,0,0},.96+FMath::Clamp(k,0,5)*.052,I==2&&k%2==0?5:k%5,k);break;
        case Boulder:Stone({0,0,0},1.18,k);break;
        case Fruit:BerryBush(*this,true,k);break;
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
        case TidePool:TideShells(*this,k,false);if(Low)ShoreCrab(*this);break;
        case Vista:
            Set(Q);
            for(int J=0;J<3;++J)
            {
                const V Foot=Rad(J*2.094+.3,49,0);
                Tube(Foot,{0,0,103},5,4,Wood,6);Drum(Foot,8,8,4,TimberBrown,6);
            }
            Drum({0,0,99},11,11,20,0x657a78,8);
            Tube({-70,0,92},{64,0,151},19,26,N.Found?Blue:Saffron,10);
            Tube({-78,0,89},{-65,0,94},14,14,Dark,10);Tube({65,0,151},{72,0,155},28,28,Dark,10);break;
        default:break;
    }
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand GPropsGeometryProbe(
    TEXT("Tide.ProbeProps"),
    TEXT("Report plant and prop mesh budgets and bounds without changing the simulation."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        for(int DetailIndex=0;DetailIndex<=1;++DetailIndex)for(int TypeIndex=0;TypeIndex<6;++TypeIndex)
        {
            double MaxRadius=0,MaxHalfXY=0,MaxHeight=0;
            int MinVertices=INT_MAX,MaxVertices=0,MaxTriangles=0;
            for(int SeasonIndex=0;SeasonIndex<4;++SeasonIndex)for(int Variant=0;Variant<7;++Variant)
            {
                Batch Mesh;Mesh.Detail=DetailIndex;Mesh.SeasonId=SeasonIndex;Mesh.TileSeed=Variant+41;
                Mesh.TreeModel(V::ZeroVector,1.,TypeIndex,Variant);
                FBox Bounds(ForceInit);
                for(const V& Point:Mesh.Pos)
                {
                    Bounds+=Point;
                    MaxRadius=FMath::Max(MaxRadius,Point.Size2D());
                    MaxHalfXY=FMath::Max(MaxHalfXY,FMath::Max(FMath::Abs(Point.X),FMath::Abs(Point.Y)));
                }
                MaxHeight=FMath::Max(MaxHeight,Bounds.GetSize().Z);
                MinVertices=FMath::Min(MinVertices,Mesh.Pos.Num());MaxVertices=FMath::Max(MaxVertices,Mesh.Pos.Num());
                MaxTriangles=FMath::Max(MaxTriangles,Mesh.Ind.Num()/3);
            }
            UE_LOG(LogTemp,Display,TEXT("PropsProbe tree type=%d detail=%d radius=%.1f halfXY=%.1f height=%.1f vertices=%d..%d triangles=%d"),TypeIndex,DetailIndex,MaxRadius,MaxHalfXY,MaxHeight,MinVertices,MaxVertices,MaxTriangles);
        }
        int NodeCases=0,NodeFailures=0;
        for(int NodeKind=0;NodeKind<=int(Wildflower);++NodeKind)
        {
            double MaxHalfXY=0;
            int PeakVertices=0;
            for(int SeasonIndex=0;SeasonIndex<4;++SeasonIndex)for(int IslandIndex=0;IslandIndex<Islands;++IslandIndex)
            for(int Variant=0;Variant<7;++Variant)for(int Rest=0;Rest<2;++Rest)
            {
                Batch Mesh;Mesh.Detail=0;Mesh.SeasonId=SeasonIndex;
                FTINode Node;Node.Kind=NodeKind;Node.Variant=Variant;Node.RestUntil=Rest?2:0;
                Mesh.Object(Node,IslandIndex,1,true);
                double HalfXY=0;
                const V Origin=WorldAt(IslandIndex,Pt(Node.Cell),-3);
                for(const V& Point:Mesh.Pos)
                {
                    const V Delta=Point-Origin;
                    HalfXY=FMath::Max(HalfXY,FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y)));
                }
                MaxHalfXY=FMath::Max(MaxHalfXY,HalfXY);PeakVertices=FMath::Max(PeakVertices,Mesh.Pos.Num());++NodeCases;
                if(HalfXY>250.05||(NodeKind==Tree&&Mesh.Pos.Num()>3000))
                {
                    ++NodeFailures;
                    UE_LOG(LogTemp,Warning,TEXT("PropsProbe nodeOverflow kind=%d island=%d season=%d variant=%d rest=%d halfXY=%.2f vertices=%d"),NodeKind,IslandIndex,SeasonIndex,Variant,Rest,HalfXY,Mesh.Pos.Num());
                }
            }
            UE_LOG(LogTemp,Display,TEXT("PropsProbe node kind=%d halfXY=%.2f vertices=%d"),NodeKind,MaxHalfXY,PeakVertices);
        }
        UE_LOG(LogTemp,Display,TEXT("PropsProbe nodeSummary cases=%d failures=%d footprintLimit=250.05 treeVertexLimit=3000"),NodeCases,NodeFailures);
        const TCHAR* Labels[]={TEXT("barrel"),TEXT("crate"),TEXT("fruit-crate"),TEXT("bench"),TEXT("motorboat"),TEXT("sailboat"),TEXT("stone"),TEXT("flowers"),TEXT("grass"),TEXT("tidepool"),TEXT("stump")};
        for(int DetailIndex=0;DetailIndex<=1;++DetailIndex)for(int Prop=0;Prop<UE_ARRAY_COUNT(Labels);++Prop)
        {
            Batch Mesh;Mesh.Detail=DetailIndex;Mesh.TileSeed=41;
            switch(Prop)
            {
            case 0:Mesh.Barrel(V::ZeroVector);break;
            case 1:Mesh.Crate(V::ZeroVector);break;
            case 2:Mesh.Crate(V::ZeroVector,1.,TileRed);break;
            case 3:Mesh.Bench(V::ZeroVector);break;
            case 4:Mesh.Boat(V::ZeroVector,1.,Blue,false);break;
            case 5:Mesh.Boat(V::ZeroVector,1.,Blue,true);break;
            case 6:Mesh.Stone(V::ZeroVector,1.,3);break;
            case 7:Mesh.Flowers(V::ZeroVector,1.,Saffron,3);break;
            case 8:Mesh.Grass(V::ZeroVector,1.,3);break;
            default:
            {
                FTINode Node;Node.Kind=Prop==9?TidePool:Tree;Node.RestUntil=Prop==10?2:0;Node.Variant=3;
                Mesh.Object(Node,0,1,true);break;
            }
            }
            FBox Bounds(ForceInit);for(const V& Point:Mesh.Pos)Bounds+=Point;
            const V Extent=Bounds.GetSize();
            UE_LOG(LogTemp,Display,TEXT("PropsProbe prop=%s detail=%d size=%.1f,%.1f,%.1f vertices=%d triangles=%d"),Labels[Prop],DetailIndex,Extent.X,Extent.Y,Extent.Z,Mesh.Pos.Num(),Mesh.Ind.Num()/3);
        }
    }));
#endif
}



