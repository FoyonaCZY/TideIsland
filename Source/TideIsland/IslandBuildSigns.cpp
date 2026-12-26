#include "IslandBuildProps.h"

// Giant 3D shop signs. They carry the whole read of a shop from the normal camera, so shapes are simple, fat and saturated.
// Their skin is ESurf::Glow: painted by day, a lit figure after dark.
namespace Tide::Clay::Kit
{
void SignPosts(Batch& M,V A,V B,double High,C K)
{
    const FSkin Metal0(M,ESurf::Metal);const V Up(0,0,High),Back(26,0,0);
    for(const V& Q:{A,B}){Rod(M,Q,Q+Up,3.6,K,5);Rod(M,Q+Back,Q+Up*.94,2.6,K,4);}
    Rod(M,A+Up*.96,B+Up*.96,3,K,4);Rod(M,A+Up*.12,B+Up*.86,2.2,K,4);
}
static void Smile(Batch& M,V At,double Size)                    // eyes, cheeks and a mouth on something facing -X
{
    const FSpot Spot(M,At,0,Size);const FSkin Shell(M,ESurf::Plastic);
    for(double E:{-1.,1.}){Ball(M,V(-1,E*14,4),V(3,4.6,6),Ink,7,4);Ball(M,V(-3.4,E*14-1.4,6.6),V(1,1.7,2),White,8,5);Ball(M,V(-3.2,E*14+1.6,1.6),V(.7,.9,1),White,7,4);Ball(M,V(1,E*24,-5),V(2.4,5.4,3.6),0xff9aa8,10,5);}
    Pipe(M,{V(-1.4,-7,-3),V(-2.2,-5.6,-5.6),V(-2.7,-3.2,-7.4),V(-3,0,-8.2),V(-2.7,3.2,-7.4),V(-2.2,5.6,-5.6),V(-1.4,7,-3)},1.6,Ink,6);
}
void GiantTea(Batch& M,V At,double Size,double Yaw,C Lid,C Straw)
{
    const FSpot Spot(M,At,Yaw,Size);constexpr C Tea=0xe7b98a,Deep=0xc98f62,Cream=0xfff1df;
    {
        const FSkin Shine(M,ESurf::Glow);
        Lathe(M,V::ZeroVector,{{0,0,Deep},{43,0,Deep},{47,5,Deep},{52,44,Tea},{60,108,Tea},{60,108,Cream},{63,132,Cream},{63,132,White},{70,133,White},{71,140,White},{66,144,White},{66,144,Lid},{60,164,Lid},{40,181,Lid},{12,187,Lid},{0,187,Lid}},16);
        // Pearls press against the bottom of the cup.
        for(int Row=0;Row<3;++Row)for(int I=0;I<11-Row*2;++I){const double A=(I+Row*.5)*2*PI/(11-Row*2)+Noise(I,Row,3)*.3,Z=10+Row*14+Noise(Row,I,4)*5;Ball(M,Rad(A,46.5+Z*.115,Z),V(8.2),0x4a2f26,6,4);}
        // Straw in two colours.
        const V Foot(10,-4,150),Tip(34,-30,262),Along=(Tip-Foot);
        for(int I=0;I<5;++I){const V P0=Foot+Along*(I/5.),P1=Foot+Along*((I+1)/5.);Pipe(M,{P0,P1},9,I%2?White:Straw,8);}
        Ball(M,Tip,V(9,9,3),Shade(Straw,.6),8,3);
    }
    Smile(M,V(-57,0,82),1.25);
}
void GiantCroissant(Batch& M,V At,double Size,double Yaw)
{
    // A fat crescent standing on its two tips.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);TArray<FKnot,TInlineAllocator<48>> Path;constexpr int Lobes=7,Per=8;
    for(int I=0;I<=Lobes*Per;++I)
    {
        // Rolled layers: each lobe starts under the last one with a dark baked edge and swells to a golden middle.
        const double T=double(I)/(Lobes*Per),A=FMath::Lerp(-2.45,2.45,T),Lobe=FMath::Frac(T*Lobes),Out=FMath::Abs(2*T-1);
        const double Body=FMath::Pow(FMath::Max(0.,FMath::Sin(T*PI)),.72);constexpr double Swell[Per]={.735,.84,.925,.98,1.,.995,.965,.91};constexpr C Bake[Per]={0x8a4f22,0xb87330,0xdb9a42,0xf1b152,0xf5b95e,0xf0ab4e,0xdd943f,0xc07a32};
        (void)Lobe;Path.Add({V(-14*Body-26*Out*Out*Out,FMath::Sin(A)*96,60+FMath::Cos(A)*62),I==0||I==Lobes*Per?.2:FMath::Max(3.,49*Body*Swell[I%Per]),Mix(Bake[I%Per],0xa9642b,Out*.45)});
    }
    Worm(M,Path,12,V(.95,1,1));
}
void GiantCoffee(Batch& M,V At,double Size,double Yaw,C Cup0,C Band)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    Lathe(M,V::ZeroVector,{{0,0,Shade(Cup0,.9)},{52,0,Shade(Cup0,.9)},{92,12,Cup0},{96,17,Cup0},{90,18,Cup0},{54,9,Shade(Cup0,.94)},{0,9,Shade(Cup0,.94)}},20);
    Lathe(M,V::ZeroVector,{{34,9,Cup0},{36,16,Cup0},{56,34,Cup0},{65,60,Cup0},{65,60,Band},{67,78,Band},{67,78,Cup0},{68,100,Cup0},{66,104,Cup0},{61,102,Shade(Cup0,.9)},{59,92,0x7a4a2c},{40,93,0x8d5835},{0,93,0x8d5835}},20);
    // Latte art: a heart in rings.
    auto Heart=[&](double R,double Up,C K){constexpr int N=30;const int I=M.Vertex(V(0,0,93.2+Up),V::UpVector,K);for(int J=0;J<N;++J){const double A=J*2*PI/N,X=.8125*FMath::Cos(A)-.3125*FMath::Cos(2*A)-.125*FMath::Cos(3*A)-.0625*FMath::Cos(4*A),W=FMath::Pow(FMath::Sin(A),3.);M.Vertex(V(-X*R*1.02,W*R,93.2+Up),V::UpVector,K);}for(int J=0;J<N;++J)M.TriangleIndex(I,I+1+(J+1)%N,I+1+J);};
    Heart(37,.5,0xc99667);Heart(31,.9,0xffeed6);Heart(21,1.3,0xa66a42);Heart(14.5,1.7,0xffeed6);
    Worm(M,Curve({{V(0,56,86),11,Cup0},{V(0,76,92),10,Cup0},{V(0,98,82),10,Cup0},{V(0,103,62),10,Cup0},{V(0,90,44),10,Cup0},{V(0,68,37),9.6,Cup0},{V(0,50,36),9,Cup0}},4),12);
    // Steam that curls the same way twice, a spoon and two biscuits in the saucer.
    for(int I=0;I<3;++I)
    {
        const double Y=(I-1)*27.,Tall=I==1?1.15:.8;TArray<FKnot,TInlineAllocator<24>> Path;constexpr int N=20;
        for(int J=0;J<=N;++J){const double T=double(J)/N;Path.Add({V(FMath::Sin(T*4.4+I)*3,Y+FMath::Sin(T*5.6+I*.8)*12,112+T*84*Tall),FMath::Max(.2,8.6*FMath::Sqrt(FMath::Sin(FMath::Clamp(T*.96+.02,0.,1.)*PI))),0xffffff});}Worm(M,Path,10);
    }
    {const FSpot Rest(M,V(-52,-50,16),FRotator(4,38,0));const FSkin Metal0(M,ESurf::Metal);Worm(M,Curve({{V(-14,0,4),.3,Alu},{V(-8,0,3),8,Alu},{V(4,0,3),9,Alu},{V(15,0,5),4,Alu},{V(30,0,8),2.6,Alu},{V(62,0,12),4,Alu},{V(66,0,12.4),.3,Alu}},2),10,V(1,1,.3));}
    for(int I=0;I<2;++I){const FSpot Cookie(M,V(-66+I*8,34+I*13,19+I*3),FRotator(0,20+I*30,0));Soft(M,V::ZeroVector,{17,30,6},0xd99a52,FRotator::ZeroRotator,2.4);for(int J=0;J<3;++J)Soft(M,V(0,-9+J*9.,3),{9,2,1.4},0xa8672c,FRotator::ZeroRotator,.6);}
}
void GiantCrab(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const C Dark0=Shade(K,.86),Light=Mix(K,0xffd9b0,.35);const FSkin Shine(M,ESurf::Glow);
    M.Oval(V(0,0,70),V(56,84,46),K,16,8);M.Oval(V(-6,0,52),V(50,74,30),Mix(K,0xffe6c4,.6),14,6);
    for(int I=0;I<5;++I){const double A=-1.+I*.5;Ball(M,V(10-FMath::Abs(A)*8,FMath::Sin(A)*52,107-FMath::Abs(A)*15),V(9,10,6),Light,7,3);}
    for(double E:{-1.,1.})
    {
        // Eyes on stalks.
        Worm(M,{{V(-34,E*24,94),7,K},{V(-42,E*27,118),6,K}},7);Ball(M,V(-44,E*27,130),V(16),White,10,6);Ball(M,V(-56,E*25,132),V(6,8,9),Ink,8,5);Ball(M,V(-61.4,E*22.6,135.6),V(1.6,2.6,3),White,9,5);
        // Arms up, claws open.
        Worm(M,Curve({{V(-14,E*72,70),13,K},{V(-26,E*108,80),12,K},{V(-30,E*126,108),13,K},{V(-32,E*125,136),16,K}},2),9);
        const V Fist(-34,E*122,156);M.Oval(Fist,V(21,30,29),K,11,6);
        Worm(M,{{Fist+V(0,E*14,18),15,K},{Fist+V(-3,E*23,42),14,K},{Fist+V(-5,E*17,58),10.5,K},{Fist+V(-7,E*4,71),6,Dark0},{Fist+V(-8,-E*6,76),.2,Dark0}},8);
        Worm(M,{{Fist+V(0,-E*17,14),10,K},{Fist+V(-3,-E*27,34),9,K},{Fist+V(-6,-E*21,52),6,Dark0},{Fist+V(-8,-E*12,58),.2,Dark0}},8);
        for(int I=0;I<3;++I){const double X=-6+I*24.;Worm(M,{{V(X,E*66,58),9,K},{V(X+4,E*(98-I*3),64-I*4),8,K},{V(X+8,E*(112-I*4),30),6,Dark0},{V(X+9,E*(116-I*4),2),1.6,Dark0}},7);}
    }
    const FSkin Mouth(M,ESurf::Plastic);Pipe(M,{V(-49,-24,69),V(-52.6,-17,64),V(-55.4,-9,60.6),V(-56.6,0,59.4),V(-55.4,9,60.6),V(-52.6,17,64),V(-49,24,69)},2.6,Ink,7);
}
void GiantFish(Batch& M,V At,double Size,double Yaw,C K,C Belly)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    Worm(M,{{V(0,-112,72),.2,K},{V(0,-106,72),17,K},{V(0,-82,73),41,K},{V(0,-40,76),58,K},{V(0,8,76),55,K},{V(0,52,74),34,K},{V(0,80,73),17,K},{V(0,92,73),12,K}},14,V(.52,1,1));
    Worm(M,{{V(-3,-98,60),6,Belly},{V(-9,-50,46),32,Belly},{V(-8,10,46),30,Belly},{V(-3,58,60),9,Belly}},10,V(.6,1,.7));
    auto Fin=[&](std::initializer_list<P> Q,C Tint){const P* T=Q.begin();const int N=int(Q.size());for(int Turn=0;Turn<2;++Turn){const double X=Turn?6:-6;const int I=M.Pos.Num();for(int J=0;J<N;++J)M.Vertex(V(X*(J?.4:1.),T[J].X,T[J].Y),V(Turn?1:-1,0,0),Shade(Tint,J?1.05:.9));for(int J=1;J+1<N;++J)if(Turn)M.TriangleIndex(I,I+J,I+J+1);else M.TriangleIndex(I,I+J+1,I+J);}};
    Fin({{84,73},{132,30},{122,72},{134,118}},Shade(K,.88));Fin({{-8,122},{-40,128},{-4,160},{40,142},{30,112}},Shade(K,.88));
    Ball(M,V(-26,-78,86),V(8,13,13),White,10,6);Ball(M,V(-32,-80,86),V(5,7,8),Ink,8,5);Ball(M,V(-36,-83,89.6),V(1.4,2.4,2.8),White,8,5);
    for(int I=0;I<6;++I)Ball(M,V(-28+I%2*2.,-34+(I/2)*30.+(I%2)*13,84+(I%2)*17-I*1.5),V(3,8,7),Shade(K,1.18),7,3);
    const FSkin Mouth(M,ESurf::Plastic);Pipe(M,{V(-17,-104,62),V(-22,-94,56),V(-25,-84,57)},2.6,Ink,4);
}
void GiantBow(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    for(double E:{-1.,1.})
    {
        Worm(M,Curve({{V(0,E*6,16),8,Shade(K,.74)},{V(0,E*32,42),15,K},{V(0,E*64,56),20,Shade(K,1.04)},{V(0,E*86,40),19,K},{V(0,E*72,16),15,Shade(K,.94)},{V(0,E*36,8),11,Shade(K,.86)},{V(0,E*6,14),7,Shade(K,.74)}},3),9,V(1.5,.72,.72));
        Worm(M,Curve({{V(-8,E*8,14),8,Shade(K,.82)},{V(-32,E*27,8),12,K},{V(-58,E*42,4),15,K},{V(-76,E*52,3),16,Shade(K,.95)}},2),8,V(1,1.2,.34));
    }
    M.Oval(V(-4,0,19),V(20,19,18),Shade(K,1.06),10,6);
}
void GiantSkewer(Batch& M,V At,double Size,double Yaw)
{
    // Runs along Y, tilted by the caller. Meat, pepper, prawn, pepper, meat.
    const FSpot Spot(M,At,Yaw,Size);{const FSkin Metal0(M,ESurf::Metal);Rod(M,V(0,-172,0),V(0,150,0),5.5,0xe2e7e8,6);Lathe(M,V(0,150,0),{{0,0,Alu}},4);}
    const FSkin Shine(M,ESurf::Glow);constexpr C Meat=0xc0522f,Seared=0x8c3520;
    auto Chunk=[&](double Y,double R0,C K,double Turn){const FSpot Q(M,V(0,Y,0),FRotator(Turn*.4,0,Turn));Soft(M,V::ZeroVector,V(R0*1.9,46,R0*1.8),K,FRotator::ZeroRotator,9);for(int I=0;I<9;++I)Ball(M,V(-R0*.93+(I%3)*R0*.3,-17+I*31%35,R0*(I%2?.78:-.5)+(I%4)*3),V(3.4,4.6,2.8),I%2?Shade(Seared,.8):Shade(K,1.12),8,5);for(int I=-1;I<=1;++I)Soft(M,V(-R0*.96,I*13.,0),V(2.4,5,R0*1.35),Seared,FRotator(0,0,14),1);for(int I=-1;I<=1;++I)Soft(M,V(0,I*13.,R0*.91),V(R0*1.35,5,2.4),Seared,FRotator(0,14,0),1);};
    auto Slice=[&](double Y,C K,double R0){const FSpot Q(M,V(0,Y,0),FRotator(0,0,90));TArray<P> Ring;constexpr int Seg=24;for(int I=0;I<Seg;++I){const double A=I*2*PI/Seg,R=(R0+3)*(1+.09*FMath::Cos(A*4));Ring.Add(P(FMath::Cos(A)*R,FMath::Sin(A)*R));}const FSpot Lie(M,V::ZeroVector,FRotator(90,0,0));const FFace F{V::ZeroVector,V(0,-1,0),V(-1,0,0)};Cushion(M,F,Ring,-8,8,5,Shade(K,.94),Mix(K,White,.22),true);
        for(double E:{-1.,1.})for(int I=0;I<4;++I){const double A=PI*.25+I*PI*.5;M.Oval(F.At(FMath::Cos(A)*R0*.52,FMath::Sin(A)*R0*.52,E*7.4),V(1.6,R0*.24,R0*.24),Shade(K,.72),10,5);}};
    Chunk(-104,33,Meat,8);Slice(-70,0x5fb552,29);Chunk(-36,35,Meat,-9);Slice(-2,0xffc53d,30);Chunk(32,34,Meat,12);Slice(66,0xe8483a,29);Chunk(100,31,Meat,-6);
}
void GiantBasket(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);
    {
        // A shopping basket: tapered walls with slots, a fat rim, two handles folded up.
        const FSkin Shell(M,ESurf::Glow);const V Low[4]={V(-44,-68,0),V(44,-68,0),V(44,68,0),V(-44,68,0)},High[4]={V(-56,-86,66),V(56,-86,66),V(56,86,66),V(-56,86,66)};
        for(int I=0;I<4;++I)
        {
            const int J=(I+1)%4;Face(M,Low[I],Low[J],High[J],High[I],Shade(K,.86),Shade(K,.86),K,K);Face(M,Low[J]*.95+V(0,0,3),Low[I]*.95+V(0,0,3),High[I]*.95,High[J]*.95,Shade(K,.6),Shade(K,.6),Shade(K,.75),Shade(K,.75));
            const int N=I%2?7:5;const V Out=V::CrossProduct(Low[J]-Low[I],High[I]-Low[I]).GetSafeNormal();auto On=[&](double T,double Z,double D){return FMath::Lerp(FMath::Lerp(Low[I],Low[J],T),FMath::Lerp(High[I],High[J],T),Z)+Out*D;};
            for(int Q=0;Q<N;++Q)
            {
                // Slots with a rounded lip, ribs between them that run down to the foot.
                const double T0=(Q+.24)/N,T1=(Q+.76)/N;Face(M,On(T0,.24,.5),On(T1,.24,.5),On(T1,.70,.5),On(T0,.70,.5),Shade(K,.42),Shade(K,.42),Shade(K,.54),Shade(K,.54));Pipe(M,{On(T0,.22,.6),On(T1,.22,.6),On(T1,.72,.6),On(T0,.72,.6),On(T0,.22,.6)},1.7,Shade(K,1.07),5);
                if(Q)Rod(M,On(double(Q)/N,.04,.4),On(double(Q)/N,.9,.4),2,Shade(K,.98),6);
            }
            Rod(M,On(0,.09,.4),On(1,.09,.4),2.2,Shade(K,.95),6);Rod(M,Low[I],High[I],3.4,K,8);
        }
        Loop(M,V(-56,-86,62),V(56,86,72),12,4,6,Shade(K,1.02),Shade(K,1.08));Band(M,V(-56,-86,70),V(56,86,0),12,{P(-7,0),P(-6.4,3.4),P(-3,5),P(2,5),P(5,3.6),P(6.4,.6),P(6.4,-3),P(4,-5)},Shade(K,1.1));
        for(double E:{-1.,1.}){Pipe(M,{V(E*52,-60,72),V(E*34,-56,104),V(E*26,-34,120),V(E*24,0,124),V(E*26,34,120),V(E*34,56,104),V(E*52,60,72)},5.4,0xeef2f3,8);Rod(M,V(E*24.4,-22,123.4),V(E*24.4,22,123.4),8,Shade(K,1.04),12);for(double F:{-1.,1.})Ball(M,V(E*53,F*60,73),V(9,9,7),0xdfe5e7,10,6);}
    }
    const FSkin Shine(M,ESurf::Glow);
    // A bottle, a rice ball, crisps and a lolly stick out of it.
    Lathe(M,V(6,-50,20),{{0,0,0x35b87a},{23,0,0x35b87a},{24,3,0x35b87a},{24,70,0x35b87a},{24.6,70,Coral},{24.6,73,Coral},{24.6,73,White},{24.6,89,White},{24.6,89,Coral},{24.6,92,Coral},{24,92,0x35b87a},{23,100,0x35b87a},{19,111,0x3cc084},{13,120,0x3cc084},{9.6,126,0x3cc084},{9.4,130,0x3cc084},{11.6,130,0x2f9f69},{11.6,132,0x2f9f69},{10.6,132,Coral},{11.4,133,Coral},{11.4,142,Coral},{10.4,143.4,Shade(Coral,1.08)},{0,144,Shade(Coral,1.08)}},18);
    for(int I=0;I<16;++I)Rod(M,V(6,-50,154)+Rad(I*PI/8,11.4),V(6,-50,161.4)+Rad(I*PI/8,11.4),.8,Shade(Coral,.86),3);Pipe(M,{V(-12.4,-59,96),V(-13.6,-59,100),V(-12.4,-59,118),V(-8.4,-57,128)},1.6,0xbff0d6,5);
    {
        const FSpot Rice(M,V(-18,8,60),FRotator(-10,6,0));const FFace F{V::ZeroVector,V(0,-1,0),V(-1,0,0)};const auto Ball0=Rounded2({P(-56,-16),P(56,-16),P(0,86)},30,7);Cushion(M,F,Ball0,-20,20,14,0xf3efe2,0xfffdf6,true);
        const auto Weed=Rounded2({P(-22,-19),P(22,-19),P(20,24),P(-20,24)},4,3);Cushion(M,F,Weed,-22,22,3,0x22312d,0x2d413b,true);
        // Grains, a few of them in the light.
        for(int I=0;I<16;++I){const double A=I*2.4,R=12+I*2.2;const P Q(FMath::Cos(A)*R*.8,20+FMath::Sin(A)*R*.9);if(Q.Y<27||FMath::Abs(Q.X)>40-(Q.Y-20)*.5)continue;Ball(M,F.At(Q.X,Q.Y,20),V(1.4,3.6,2.2),0xffffff,7,4);}
    }
    {
        const FSpot Bag(M,V(8,56,62),FRotator(-6,-12,8));const FFace F{V(0,27,-6),V(0,-1,0),V(-1,0,0)};const auto Body=Rounded2({P(1,2),P(53,2),P(51,68),P(3,68)},5,4);Cushion(M,F,Body,-13,13,11,Shade(Yellow,.92),Yellow,true);for(double Z:{0.,68.}){Soft(M,V(0,0,Z-4),{5,55,9},Shade(Yellow,.9),FRotator::ZeroRotator,1);for(int I=0;I<11;++I)Soft(M,V(-2.6,-25+I*5.,Z-4),{1,1.2,8.6},Shade(Yellow,.72),FRotator::ZeroRotator,.3);}
        const auto Seal=Rounded2({P(9,15),P(45,15),P(45,49),P(9,49)},15,5);Cushion(M,F,Seal,11,14.4,1.6,Shade(Coral,.9),Coral);for(int I=0;I<3;++I)M.Oval(F.At(20+I*7.,27+I%2*8,15.4),V(1.8,7,5.6),I%2?0xffe08a:0xffd15e,12,6);
    }
}
void GiantKey(Batch& M,V At,double Size,double Yaw,C K,C Tag)
{
    // Hangs from its ring like a room key, teeth down, with a fob.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);TArray<V,TInlineAllocator<18>> Bow;for(int I=0;I<=16;++I){const double A=I*PI/8;Bow.Add(V(0,FMath::Sin(A)*34,150+FMath::Cos(A)*34));}
    Pipe(M,Bow,11,K,8);Rod(M,V(0,0,118),V(0,0,8),10,K,8);Ball(M,V(0,0,114),V(14,17,9),Shade(K,1.06),8,5);for(int I=0;I<2;++I)Soft(M,V(0,20,20+I*27.),{15,34,15},K,FRotator::ZeroRotator,4);Ball(M,V(0,0,6),V(11),K,8,5);
    const FSpot Fob(M,V(-9,-46,112),FRotator(0,0,-14));RoundBox(M,V(-6,-24,-66),V(6,24,14),9,3,Tag,Tag);SignIcon(M,SideOf(V(-6,-24,-66),V(6,24,14),Front),24,38,1.2,34,11,White);
}
void GiantStar(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    auto Corner=[](int J){const double R=J%2?15.:34.,A=J*PI*.2;return V(0,FMath::Sin(A)*R,FMath::Cos(A)*R);};
    for(int Turn=0;Turn<2;++Turn){const V Mid(Turn?11:-11,0,0);for(int I=0;I<10;++I){const V A=Corner(I),B=Corner(I+1);if(Turn)M.Tri(Mid,B,A,I%2?K:Shade(K,.9));else M.Tri(Mid,A,B,I%2?K:Shade(K,.9));}}
}
void GiantWhale(Batch& M,V At,double Size,double Yaw,C K)
{
    // Leaps to the left, tail up, a splash of water on its head.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);const C Belly=0xf2fafb;
    Worm(M,Curve({{V(0,-128,54),.2,K},{V(0,-118,52),30,K},{V(0,-84,56),52,K},{V(0,-34,62),60,K},{V(0,22,66),50,K},{V(0,72,82),29,K},{V(0,108,114),14,K},{V(0,122,142),9,K}},4),26,V(.86,1,1));
    Worm(M,Curve({{V(-4,-122,42),6,Belly},{V(-8,-84,38),42,Belly},{V(-8,-34,40),48,Belly},{V(-6,18,48),36,Belly},{V(-2,54,66),10,Belly}},4),22,V(.86,1,.86));
    for(double E:{-1.,1.})
    {
        Worm(M,Curve({{V(0,120,138),9,K},{V(E*20,131,152),14,K},{V(E*44,126,166),12.5,K},{V(E*62,108,172),6,Shade(K,.94)},{V(E*68,96,172),.2,Shade(K,.9)}},4),14,V(1,1,.42));
        Worm(M,Curve({{V(E*42,-50,40),13,Shade(K,.95)},{V(E*68,-36,22),15,Shade(K,.92)},{V(E*86,-14,9),10,Shade(K,.9)},{V(E*95,4,4),.2,Shade(K,.88)}},4),14,V(1,1,.36));
        Ball(M,V(E*47,-86,66),V(6,9,9),White,16,9);Ball(M,V(E*50.2,-88,66),V(4,6,6),Ink,14,8);Ball(M,V(E*53.4,-90,68.4),V(1.4,2,2.2),White,8,5);Worm(M,Curve({{V(E*46,-76,77),1.6,Shade(K,.8)},{V(E*48,-86,80),2.4,Shade(K,.8)},{V(E*46,-96,76),1.6,Shade(K,.8)}},2),6);
    }
    for(int I=-2;I<=2;++I)Worm(M,{{V(I*13-4,-104+FMath::Abs(I)*5,13+FMath::Abs(I)*4),1.8,0xbfd6de},{V(I*14-4,-60,2+FMath::Abs(I)*4),2.6,0xbfd6de},{V(I*13-4,-10,6+FMath::Abs(I)*4),1.8,0xbfd6de}},5);
    for(int I=0;I<5;++I){const double A=I*2*PI/5;Worm(M,Curve({{V(0,-56,120),5,0xaee6f5},{V(FMath::Cos(A)*10,-56+FMath::Sin(A)*10,152),6,0xaee6f5},{V(FMath::Cos(A)*32,-56+FMath::Sin(A)*32,168),7,0xd6f4fb},{V(FMath::Cos(A)*44,-56+FMath::Sin(A)*44,150),.2,0xd6f4fb}},5),12);Ball(M,V(FMath::Cos(A+.6)*50,-56+FMath::Sin(A+.6)*50,142+I%2*14),V(3.4,3.4,4.2),0xd6f4fb,10,6);}
    {const FSkin Mouth(M,ESurf::Plastic);for(double E:{-1.,1.}){const auto Smile=Curve({{V(E*2,-129.4,47),2,Shade(K,.5)},{V(E*17,-125.6,43),2.2,Shade(K,.5)},{V(E*33,-115,42),2.2,Shade(K,.5)},{V(E*44,-100,47),1.6,Shade(K,.5)},{V(E*46,-94,53),.3,Shade(K,.5)}},4);Worm(M,Smile,8);}}
}
void GiantWave(Batch& M,V At,double Size,double Yaw,C K,C Deep)
{
    // A curling breaker. The closed cross-section shrinks towards both ends.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    static constexpr double Px0[]={70,66,52,26,-12,-46,-66,-68,-54,-42,-46,-32,-10,2,-2,-22,-52},Pz0[]={0,34,72,104,122,118,98,76,62,70,84,96,90,66,36,12,0};constexpr int N0=UE_ARRAY_COUNT(Px0),Fine=3,N=(N0-1)*Fine+1,Along=29;const int Base=M.Pos.Num();
    // The section is drawn through its corners as a curve, and the water has long folds in it that run up to the lip.
    double Px[N],Pz[N];for(int I=0;I<N;++I){const int A=FMath::Min(I/Fine,N0-2);const double T=double(I)/Fine-A;auto Get=[&](const double* Q){const double Q0=Q[FMath::Max(0,A-1)],Q1=Q[A],Q2=Q[A+1],Q3=Q[FMath::Min(N0-1,A+2)];return .5*(2*Q1+(Q2-Q0)*T+(2*Q0-5*Q1+4*Q2-Q3)*T*T+(3*Q1-Q0-3*Q2+Q3)*T*T*T);};Px[I]=Get(Px0);Pz[I]=FMath::Max(0.,Get(Pz0));}
    auto Point=[&](int I,int J){const double T=double(J)/(Along-1),S0=.34+.66*FMath::Pow(FMath::Sin(PI*(.08+.84*T)),.8),U=double(I)/(N-1),Fold=1+.018*FMath::Sin(J*1.9+U*5)*FMath::Sin(U*PI);return V(Px[I]*S0*Fold,(T-.5)*250,Pz[I]*S0*Fold);};
    for(int J=0;J<Along;++J)for(int I=0;I<N;++I)
    {
        const V U=Point(FMath::Min(N-1,I+1),J)-Point(FMath::Max(0,I-1),J),W=Point(I,FMath::Min(Along-1,J+1))-Point(I,FMath::Max(0,J-1));const double Q=double(I)/Fine;
        const C Tint=Q<2?Mix(Deep,K,Q*.3):Q<4?Mix(Deep,K,.6+(Q-2)*.2):Q<9?Mix(K,0xeafcfb,(Q-4)*.17):Mix(K,Deep,FMath::Clamp((Q-9)*.2,0.,1.));M.Vertex(Point(I,J),V::CrossProduct(W,U).GetSafeNormal(),J%2?Shade(Tint,1.05):Tint);
    }
    for(int J=0;J+1<Along;++J)for(int I=0;I+1<N;++I){const int A=Base+J*N+I;M.TriangleIndex(A,A+N+1,A+1);M.TriangleIndex(A,A+N,A+N+1);}
    for(int End:{0,Along-1})for(int I=0;I<N/2;++I){const V A=Point(I,End),B=Point(I+1,End),D=Point(N-2-I,End),E=Point(N-1-I,End);if(End)Face(M,E,D,B,A,Mix(Deep,K,.3));else Face(M,A,B,D,E,Mix(Deep,K,.3));}
    // White water: big rounds along the lip, small ones that fly off.
    for(int J=1;J+1<Along;++J)for(int I=0;I<3;++I){const V Q=Point(int(6.4*Fine)+I*2,J)+V(-3-I*2,(Noise(J,I,5)-.5)*10,(Noise(J,I,6)-.5)*9);const double R=(I==1?7.4:5)+Noise(J,I,7)*4.4;Ball(M,Q,V(R,R*1.12,R*.92),I==2?C(0xeaf8fa):C(0xffffff),9,6);}
    for(int J=2;J+2<Along;J+=2)for(int I=0;I<2;++I){const V Q=Point(int(6.4*Fine),J)+V(-14-Noise(J,I,8)*16,(Noise(J,I,9)-.5)*16,6+Noise(J,I,4)*20);Ball(M,Q,V(2+Noise(I,J,3)*2),0xffffff,7,5);}
}
void GiantPopcorn(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr int N=16;
    auto Q=[](double T,double R,double Z){return V(FMath::Clamp(FMath::Cos(T)*1.32,-1.,1.)*R,FMath::Clamp(FMath::Sin(T)*1.32,-1.,1.)*R,Z);};
    for(int I=0;I<N;++I){const double A=I*2*PI/N,B=(I+1)*2*PI/N;const C K=I%2?White:0xee4335;Face(M,Q(A,40,0),Q(B,40,0),Q(B,56,104),Q(A,56,104),Shade(K,.9),Shade(K,.9),K,K);Face(M,Q(B,52,96),Q(A,52,96),Q(A,56,104),Q(B,56,104),K);}
    // Rolled rim, a fold down every corner, and kernels that burst into three or four lumps with a brown skin in the middle.
    for(double Z:{0.,103.}){TArray<V,TInlineAllocator<34>> Rim;const double R=Z>1?56.4:40.4;for(int I=0;I<=32;++I)Rim.Add(Q(I*PI/16,R,Z));Pipe(M,Rim,Z>1?2.6:1.8,Z>1?C(White):C(0xc93328),6);}
    for(int I=0;I<34;++I)
    {
        const double A=I*2.39996,R=FMath::Sqrt(I/34.)*50;const V P0(FMath::Cos(A)*R,FMath::Sin(A)*R,125-R*R*.011+Noise(I,1,9)*9);const C K=I%4?0xfff3cf:0xffdb82;const double S0=.8+.3*Noise(I,2,9);
        for(int J=0;J<4;++J){const double B=J*2.1+I;const V D(FMath::Cos(B)*7.4,FMath::Sin(B)*7.4,J==3?6.5:J*1.6);const double T=8.2-J*.7;Ball(M,P0+D*S0,V(T,T*1.05,T*.88)*S0,J%2?Shade(K,1.03):K,9,6);}if(I%3==0)Ball(M,P0+V(1,-2,10)*S0,V(3.2,2.6,2),0xb97a35,7,4);
    }
}
void WheatEar(Batch& M,V Foot,V Top,double Size,C K)
{
    const V D=(Top-Foot).GetSafeNormal(),Out=V::CrossProduct(D,V::ForwardVector).GetSafeNormal();Worm(M,{{Foot,2.6*Size,Shade(K,.85)},{FMath::Lerp(Foot,Top,.5),2.3*Size,Shade(K,.9)},{Top,1.2*Size,K}},5);
    for(int I=0;I<5;++I)for(double E:{-1.,1.}){const V Q=FMath::Lerp(Foot,Top,.42+I*.12)+Out*E*7*Size;Worm(M,{{Q-(D*8-Out*E*2)*Size,.3,K},{Q,5.4*Size,K},{Q+(D*10+Out*E*5)*Size,.3,Shade(K,1.08)}},6);}
    Worm(M,{{Top-D*5*Size,3*Size,K},{Top+D*4*Size,5*Size,K},{Top+D*17*Size,.3,Shade(K,1.08)}},6);
}
void GiantFlour(Batch& M,V At,double Size,double Yaw)
{
    // A stuffed flour bag, stitched shut, wheat on the label.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Bag=0xfff4dc,Navy=0x2f80d8;const V Lo(-46,-64,0),Hi(46,64,142);
    RoundBox(M,Lo,Hi,32,26,Bag,Bag,4);Loop(M,V(-46,-64,16),V(46,64,32),32,1.4,1,Navy,Navy);Loop(M,V(-46,-64,38),V(46,64,42),32,1.2,1,Navy,Navy);
    Soft(M,V(0,0,150),{30,100,26},Bag,FRotator::ZeroRotator,7);Soft(M,V(0,0,166),{20,122,18},Shade(Bag,1.02),FRotator::ZeroRotator,5);Soft(M,V(0,0,157),{33,104,5},Coral,FRotator::ZeroRotator,1.6);
    const FFace F=SideOf(Lo,Hi,Front);Pillow(M,F,24,104,52,124,-1,3.4,4,Navy,.1);for(int I=-1;I<=1;++I)WheatEar(M,V(-52,I*5,57),V(-53,I*24,104-FMath::Abs(I)*7),1.05,0xffd257);
}
void GiantCheese(Batch& M,V At,double Size,double Yaw)
{
    // A thick wedge, cut face to the street.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Paste=0xffcb45,Cap=0xffe08a,Rind=0xf0803a,Pit=0xe08f1a,Deep=0xbf6f10;constexpr double High=98,R=214;constexpr int N=6;const V Tip(-34,-122,0),Up(0,0,High);
    auto Arc=[&](int I){const double A=I*PI*.2/N;return Tip+V(FMath::Sin(A)*R,FMath::Cos(A)*R,0);};
    Face(M,Arc(0),Tip,Tip+Up,Arc(0)+Up,Shade(Paste,.94),Shade(Paste,.94),Paste,Paste);Face(M,Tip,Arc(N),Arc(N)+Up,Tip+Up,Shade(Paste,.8));
    for(int I=0;I<N;++I){Face(M,Arc(I+1),Arc(I),Arc(I)+Up,Arc(I+1)+Up,Rind);M.Gradient(Tip+Up,Arc(I+1)+Up,Arc(I)+Up,Shade(Cap,1.03),Cap,Cap);}
    {const FSpot Lift(M,V::ZeroVector);Pipe(M,{Arc(0)+Up,Tip+Up,Arc(N)+Up},3,Shade(Cap,1.04),5);TArray<V,TInlineAllocator<8>> Rim;for(int I=0;I<=N;++I)Rim.Add(Arc(I)+Up);Pipe(M,Rim,4,Shade(Rind,1.1),5);}
    const FFace F{Arc(0),V(0,-1,0),V(-1,0,0)};auto Disc=[&](double A,double Z,double Q,double D,C K){constexpr int S0=24;const int I=M.Vertex(F.At(A,Z,D),F.N,K);for(int J=0;J<S0;++J)M.Vertex(F.At(A+FMath::Cos(J*2*PI/S0)*Q,Z+FMath::Sin(J*2*PI/S0)*Q*.92,D),F.N,K);for(int J=0;J<S0;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%S0);};
    const double Pits[][3]={{34,62,17},{74,30,21},{112,68,14},{146,36,17},{176,64,9},{40,22,9},{100,12,7},{182,18,8}};for(const auto& Q:Pits){Disc(Q[0],Q[1],Q[2],.8,Pit);Disc(Q[0]-Q[2]*.12,Q[1]+Q[2]*.16,Q[2]*.76,1.4,Deep);}
    for(int I=0;I<4;++I){const double Q=9+I%2*6;const V O=Tip+Up+V(18+I*9+I%2*22,46+I*36,.8);const int J0=M.Vertex(O,V::UpVector,Deep);for(int J=0;J<12;++J)M.Vertex(O+V(FMath::Cos(J*PI/6)*Q,FMath::Sin(J*PI/6)*Q,0),V::UpVector,Pit);for(int J=0;J<12;++J)M.TriangleIndex(J0,J0+1+J,J0+1+(J+1)%12);}
}
void GiantShirt(Batch& M,V At,double Size,double Yaw,C K,C Print)
{
    // On a hanger, sleeves out.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);const V Lo(-19,-50,0),Hi(19,50,126);RoundBox(M,Lo,Hi,15,12,K,Shade(K,1.05),4);
    for(double E:{-1.,1.}){Soft(M,V(0,E*62,98),{35,64,47},K,FRotator(0,0,E*36),11);Soft(M,V(0,E*80.5,84.5),{37,8,48},Shade(K,.86),FRotator(0,0,E*36),3);}
    Loop(M,V(-19,-50,1),V(19,50,9),15,1,1,Shade(K,.86),Shade(K,.86));{const FSpot Neck(M,V(-3,0,124),FRotator(12,0,0));Lathe(M,V::ZeroVector,{{17,-3,White},{21,1,White},{20,5,White},{15,3,White},{14,1,Shade(K,.5)},{0,1,Shade(K,.45)}},14,V(.72,1,1));}
    SignIcon(M,SideOf(Lo,Hi,Front),50,62,1.4,66,6,Print);Pipe(M,{V(0,0,124),V(0,0,146),V(0,9,155),V(0,13,168),V(0,3,179),V(0,-11,174),V(0,-14,165)},3.6,Steel,6);for(double E:{-1.,1.})Rod(M,V(0,0,136),V(0,E*36,124),3,Steel,5);
}
void GiantTin(Batch& M,V At,double Size,double Yaw,C Label)
{
    // Sardine tin tipped towards the street, lid rolled up, three fish inside.
    const FSpot Spot(M,At,FRotator(40,Yaw,0),Size);const FSkin Shine(M,ESurf::Glow);const V Lo(-64,-108,0),Hi(64,108,48);
    RoundBox(M,Lo,Hi,46,2,Label,0xf39a3c,5);Loop(M,V(-64,-108,-2),V(64,108,6),46,3.4,8,0xe4eaec,0xe4eaec);Loop(M,V(-64,-108,42),V(64,108,53),46,3.4,8,0xe4eaec,0xf2f6f7);SignIcon(M,SideOf(Lo,Hi,Front),108,25,2.2,42,3,White);
    for(int I=0;I<3;++I)
    {
        const double X=(I-1)*33.;const C Back0=I%2?0x6f9fc0:0x5b8bb0,Side0=0xdcecf4;Worm(M,Curve({{V(X,-90+I%2*6,55),.3,Side0},{V(X,-80+I%2*6,56),9,Mix(Back0,Side0,.4)},{V(X,-46,58),16,Back0},{V(X,0,58),16,Back0},{V(X,40,56),8,Back0},{V(X,56,55),4,Back0}},2),9,V(1,1,.8));
        Worm(M,Curve({{V(X-9,-74,60),2,Side0},{V(X-10,-40,63),6,Side0},{V(X-9,10,62),5,Side0},{V(X-5,42,58),1,Side0}},1),6,V(1,1,.7));
        for(double E:{-1.,1.})Worm(M,{{V(X,54,55),4,Back0},{V(X+E*9,68,56),6,Back0},{V(X+E*15,76,56),.3,Back0}},6,V(1,1,.4));Ball(M,V(X-6,-72+I%2*6,66),V(4.4,4.4,3),White,8,4);Ball(M,V(X-6,-73+I%2*6,68),V(2.4,2.4,2),Ink,6,3);
    }
    {const FSpot Roll(M,V(0,92,68),FRotator(0,0,0));Rod(M,V(-50,0,0),V(50,0,0),17,0xe9eef0,12);Rod(M,V(-52,0,0),V(52,0,0),8,0xb9c4c9,10);Soft(M,V(0,-9,-11),{96,26,3},0xdde4e7,FRotator(0,0,28),1);}
}
static void Patch(Batch& M,const FFace& F,double A,double Z,double R,C K,int Seed)
{
    constexpr int N=11;const int I=M.Vertex(F.At(A,Z,.9),F.N,K);for(int J=0;J<N;++J){const double Q=R*(.72+.5*Noise(J,Seed,17));M.Vertex(F.At(A+FMath::Cos(J*2*PI/N)*Q*1.15,Z+FMath::Sin(J*2*PI/N)*Q,.9),F.N,K);}for(int J=0;J<N;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%N);
}
void GiantMilk(Batch& M,V At,double Size,double Yaw)
{
    // Milk carton with cow patches and a red cap.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);const V Lo(-44,-44,0),Hi(44,44,118);constexpr C Sky0=0x3f9be8;
    RoundBox(M,Lo,Hi,4,.6,White,White);Loop(M,V(-44,-44,1),V(44,44,26),4,.9,1,Sky0,Sky0);
    // Gable top: two slopes, two folded ends, the crimp.
    const V R0(0,-44,156),R1(0,44,156);Face(M,V(-44,44,118),V(-44,-44,118),R0,R1,Sky0,Sky0,Shade(Sky0,1.1),Shade(Sky0,1.1));Face(M,V(44,-44,118),V(44,44,118),R1,R0,Sky0,Sky0,Shade(Sky0,1.1),Shade(Sky0,1.1));
    M.Tri(V(-44,-44,118),V(44,-44,118),V(0,-22,150),Shade(Sky0,.86));M.Tri(V(44,44,118),V(-44,44,118),V(0,22,150),Shade(Sky0,.86));for(double E:{-1.,1.})for(double X:{-1.,1.}){const V A(X*44,E*44,118),B(0,E*44,156),D(0,E*22,150);if(X*E>0)M.Tri(A,D,B,Shade(Sky0,.94));else M.Tri(A,B,D,Shade(Sky0,.94));}
    Soft(M,V(0,0,163),{7,89,20},White,FRotator::ZeroRotator,2);{const FSpot Cap(M,V(-24,0,138),FRotator(48,0,0));Lathe(M,V::ZeroVector,{{17,-2,Coral},{17,11,Coral},{15,14,Shade(Coral,1.08)},{0,14,Shade(Coral,1.08)}},14);}
    const FFace F=SideOf(Lo,Hi,Front),G=SideOf(Lo,Hi,Left),H=SideOf(Lo,Hi,Right);constexpr C Black0=0x2f3440;Patch(M,F,24,88,17,Black0,1);Patch(M,F,66,54,20,Black0,2);Patch(M,F,20,42,10,Black0,3);Patch(M,F,70,98,9,Black0,4);Patch(M,G,30,72,19,Black0,5);Patch(M,G,68,44,11,Black0,6);Patch(M,G,66,98,12,Black0,7);Patch(M,H,28,52,18,Black0,8);Patch(M,H,62,88,17,Black0,9);
}
void GiantEgg(Batch& M,V At,double Size,double Yaw)
{
    // A chick looks out of a cracked egg.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Shell0=0xfff4e6,Fluff=0xffd23a,Beak=0xff8f2e;constexpr int N=18;
    Lathe(M,V::ZeroVector,{{26,0,Shade(Shell0,.92)},{46,12,Shell0},{59,36,Shell0},{62,62,Shell0}},N);
    auto Crack=[&](double R,double Z,double Tall,double Pinch){for(int I=0;I<N;++I){const double A=I*2*PI/N,B=(I+1)*2*PI/N;const V P0=Rad(A,R,Z),P1=Rad(B,R,Z),Q=Rad((A+B)*.5,R*Pinch,Z+Tall*(.7+.6*Noise(I,3,int(Z))));if(Tall>0)M.Tri(P0,P1,Q,Shell0);else M.Tri(P1,P0,Q,Shell0);if(Tall>0)M.Tri(P1,P0,Q,Shade(Shell0,.8));else M.Tri(P0,P1,Q,Shade(Shell0,.8));}};
    Crack(62,62,15,.98);Ball(M,V(0,0,80),V(50,50,46),Fluff,16,9);
    {const FSpot Hat(M,V(5,0,102),FRotator(-9,0,8));Lathe(M,V::ZeroVector,{{50,6,Shell0},{46,24,Shell0},{33,42,Shell0},{16,51,Shell0},{0,53,Shell0}},N);Crack(50,6,-14,1.02);}
    for(double E:{-1.,1.}){Ball(M,V(-43,E*17,92),V(7,7.4,9),Ink,9,6);Ball(M,V(-48.8,E*15.6,95.6),V(1.4,2.2,2.6),White,8,5);Ball(M,V(-42,E*31,80),V(5,8,5),0xff9d7a,8,4);Worm(M,{{V(-8,E*46,84),11,Fluff},{V(-12,E*62,76),9,Fluff},{V(-14,E*70,64),.3,Shade(Fluff,.92)}},7,V(1,1,.6));}
    Worm(M,{{V(-44,0,82),10,Beak},{V(-55,0,80),7,Beak},{V(-65,0,77),.3,Beak}},7,V(1,1.2,.7));
}
void GiantHoney(Batch& M,V At,double Size,double Yaw)
{
    // Jar of honey, a bee on the lid.
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Amber=0xffab1f,Dark0=0xe07f10;
    Lathe(M,V::ZeroVector,{{46,0,Dark0},{58,7,Dark0},{63,24,Amber},{63,84,0xffc23f},{57,100,0xffd778},{50,106,0xfff0c8},{50,112,0xfff0c8}},20);Lathe(M,V(0,0,110),{{55,0,Coral},{57,3,Coral},{57,20,Coral},{54,24,Shade(Coral,1.08)},{0,25,Shade(Coral,1.08)}},20);
    for(int I=0;I<20;++I){const V A=Rad(I*PI/10,57.6,113),B=Rad(I*PI/10,57.6,131);Rod(M,A,B,1.8,Shade(Coral,.82),3);}
    {const FFace F{V(-63.5,40,18),V(0,-1,0),V(-1,0,0)};Pillow(M,F,6,74,6,62,-10,3.4,6,White,.1);SignIcon(M,F,40,34,4.4,50,16,Amber);}for(double A:{2.6,3.9})Worm(M,{{Rad(A,58,104),6,Amber},{Rad(A,64,84),6.4,Amber},{Rad(A,65,66),7.4,Amber},{Rad(A,65,58),.3,Amber}},6);
    // Bee.
    const FSpot Bee(M,V(-6,8,168),FRotator(14,24,0));constexpr C Gold=0xffcf33;Worm(M,Curve({{V(-34,0,0),.3,Ink},{V(-28,0,1),13,Ink},{V(-15,0,2),19,Gold},{V(-7,0,2),20,Gold},{V(-6.9,0,2),20.6,Ink},{V(2,0,2),20.6,Ink},{V(2.1,0,2),20,Gold},{V(11,0,1),18,Gold},{V(11.1,0,1),18.4,Ink},{V(18,0,0),14,Ink},{V(18.1,0,0),13.6,Gold},{V(30,0,-2),.3,Ink}},0),12);
    for(double E:{-1.,1.}){const FSpot Wing(M,V(-4,E*12,18),FRotator(0,E*-24,E*-38));M.Oval(V(4,E*20,2),V(13,22,2.4),0xe4f5ff,9,4);Ball(M,V(-30,E*7.5,-7),V(3.4),White,6,4);}for(double E:{-1.,1.}){Pipe(M,{V(-27,E*6,11),V(-34,E*9,24),V(-42,E*11,28)},1.5,Ink,4);Ball(M,V(-42,E*11,28),V(3.4),Ink,6,4);}
}
void GiantBerries(Batch& M,V At,double Size,double Yaw)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);
    auto Berry0=[&](V Q,double R,C K,FRotator Lean){const FSpot One(M,Q,Lean);Lathe(M,V::ZeroVector,{{0,-R,Shade(K,.8)},{R*.6,-R*.8,Shade(K,.86)},{R*.96,-R*.28,K},{R*.97,R*.24,Mix(K,White,.08)},{R*.66,R*.75,Mix(K,White,.2)},{R*.36,R*.88,Mix(K,White,.24)},{R*.26,R*.74,Shade(K,.55)},{0,R*.7,Shade(K,.45)}},16);for(int I=0;I<5;++I){const double A=I*2*PI/5;M.Tri(Rad(A-.42,R*.38,R*.86),Rad(A+.42,R*.38,R*.86),Rad(A,R*.62,R*1.08),Mix(K,White,.12));M.Tri(Rad(A+.42,R*.38,R*.86),Rad(A-.42,R*.38,R*.86),Rad(A,R*.62,R*1.08),Shade(K,.7));}};
    Berry0(V(0,-38,44),45,0x4a6fd6,FRotator(24,0,-14));Berry0(V(8,46,38),39,0x5b62cc,FRotator(16,0,18));Berry0(V(-2,2,104),40,0x3f63c8,FRotator(30,0,4));
    const FSkin Leaf(M,ESurf::Glow);for(double E:{-1.,1.}){const V O(16,E*14,140);Worm(M,Curve({{O,.5,0x5fb04a},{O+V(-4,E*22,12),15,0x6fc052},{O+V(-10,E*48,12),13,0x6fc052},{O+V(-16,E*70,2),.3,0x5fb04a}},2),8,V(1,1,.24));}Pipe(M,{V(12,0,128),V(16,2,150),V(26,8,164)},4,0x7a5a38,5);
}
void SawBlade(Batch& M,V At,double R,double Angle)
{
    const FSpot Spot(M,At,FRotator(0,0,Angle));const FSkin Steel0(M,ESurf::Metal);constexpr int N=20;auto Q=[](double X,double A,double D){return V(X,FMath::Sin(A)*D,FMath::Cos(A)*D);};
    for(double X:{-3.,3.})
    {
        const V Nn(X<0?-1:1,0,0);const int I=M.Vertex(V(X,0,0),Nn,0xdfe6e9);for(int J=0;J<N;++J){const double A=J*2*PI/N;M.Vertex(Q(X,A,R*.86),Nn,J%2?0xcfd8dc:0xdde4e7);}
        for(int J=0;J<N;++J){if(X<0)M.TriangleIndex(I,I+1+J,I+1+(J+1)%N);else M.TriangleIndex(I,I+1+(J+1)%N,I+1+J);const double A=J*2*PI/N,B=(J+1)*2*PI/N;const V P0=Q(X,A,R*.86),P1=Q(X,B,R*.86),T=Q(X*.6,A+.06,R*1.02);if(X<0)M.Tri(P0,P1,T,0xf4f7f8);else M.Tri(P1,P0,T,0xf4f7f8);}
        for(int J=0;J<5;++J){const V O=Q(X*1.12,J*2*PI/5,R*.52);const int K0=M.Vertex(O,Nn,Ink);for(int T=0;T<8;++T)M.Vertex(O+V(0,FMath::Sin(T*PI/4)*R*.09,FMath::Cos(T*PI/4)*R*.09),Nn,Ink);for(int T=0;T<8;++T){if(X<0)M.TriangleIndex(K0,K0+1+T,K0+1+(T+1)%8);else M.TriangleIndex(K0,K0+1+(T+1)%8,K0+1+T);}}
    }
    const FSkin Hub(M,ESurf::Plastic);Rod(M,V(-10,0,0),V(10,0,0),R*.17,Coral,10);Rod(M,V(-14,0,0),V(14,0,0),R*.07,Ink,8);
}
void GiantCrop(Batch& M,V At,double Size,double Yaw,int Crop)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);constexpr C Leaf0=0x55b04a,Leaf1=0x7fce5a;
    switch(Crop)
    {
    case 0:for(int I=0;I<7;++I){const double T=(I-3)/3.;WheatEar(M,V(I%2*8-4,T*10,4),V(I%2*18-9,T*58,142-FMath::Abs(T)*26),1.55,I%2?0xffc93f:0xffd868);}Lathe(M,V(0,0,42),{{15,-7,Coral},{17,-4,Coral},{17,4,Coral},{15,7,Coral}},12,V(.8,1.3,1));break;
    case 1:
        Worm(M,Curve({{V(-2,-8,2),2,0xff8428},{V(0,-5,26),13,0xff8428},{V(0,0,62),26,0xff8f2e},{V(0,3,96),36,0xff9636},{V(0,4,114),33,0xff9636},{V(0,4,122),12,0xf07a20}},2),14);for(double Z:{38.,60.,82.,100.})for(int I=0;I<3;++I){const double R=15+(Z-30)*.31;Rod(M,V(0,0,Z)+Rad(I*2.1+Z,R*.94),V(0,0,Z)+Rad(I*2.1+Z+.6,R*.98),1.6,0xe06a14,3);}
        for(int I=0;I<7;++I){const double A=I*.9;Worm(M,Curve({{V(0,4,118),4,Leaf0},{V(FMath::Cos(A)*14,4+FMath::Sin(A)*14,142),7,I%2?Leaf1:Leaf0},{V(FMath::Cos(A)*30,4+FMath::Sin(A)*30,162),8,I%2?Leaf1:Leaf0},{V(FMath::Cos(A)*44,4+FMath::Sin(A)*44,164),.3,Leaf1}},2),6);}break;
    case 2:Lathe(M,V::ZeroVector,{{18,0,0xd93a28},{46,8,0xe5402c},{64,32,0xf04a34},{66,58,0xf4553c},{54,84,0xf4553c},{32,96,0xf05038},{12,92,0xd93a28},{0,90,0xc93020}},18);for(int I=0;I<6;++I){const double A=I*PI/3;Worm(M,Curve({{V(0,0,95),7,Leaf0},{Rad(A,24,103),8,Leaf0},{Rad(A,46,96),5,Leaf1},{Rad(A,58,90),.3,Leaf1}},2),6,V(1,1,.5));}Pipe(M,{V(0,0,94),V(3,0,112),V(10,4,126)},5,0x4a9a40,6);Ball(M,V(-46,-22,66),V(6,12,14),0xffa08c,8,5);break;
    case 3:for(int I=0;I<5;++I){const double A=I*2*PI/5;M.Oval(Rad(A,30,78),V(33,33,31),I%2?0xffffff:0xf6f7f4,10,7,.06);Worm(M,Curve({{V(0,0,34),6,0x9a6a3c},{Rad(A+.6,34,46),10,0xa97646},{Rad(A+.6,60,70),7,0x9a6a3c},{Rad(A+.6,66,92),.3,0x8a5c32}},2),6,V(1,1,.6));}M.Oval(V(0,0,100),V(34,34,28),White,10,7,.06);Rod(M,V(0,0,0),V(0,0,48),7,0x7f9a4a,8);break;
    case 4:for(int I=0;I<10;++I){const double A=I*PI*.2;M.Oval(Rad(A,34,50),V(34,22,50),I%2?0xff8a24:0xf87a18,9,7);if(I==9)break;}for(int I=0;I<10;++I){const double A=I*PI*.2;const FSpot Rib(M,Rad(A,38,50),FMath::RadiansToDegrees(A));M.Oval(V::ZeroVector,V(35,17,51),I%2?0xff9634:0xff8420,8,7);}Worm(M,{{V(0,0,90),13,0x6a8a3a},{V(2,2,108),9,0x7a9a46},{V(10,6,126),8,0x7a9a46},{V(22,8,132),6,0x6a8a3a}},7);break;
    default:
        // Half a melon, cut side to the street.
        Lathe(M,V::ZeroVector,{{6,0,0xc8c86a},{40,10,0xd4d27a},{60,40,0xdcd888},{60,74,0xdcd888},{40,104,0xd4d27a},{6,114,0xc8c86a}},18,V(.9,1,1));
        {const FFace F{V(-46,62,0),V(0,-1,0),V(-1,0,0)};auto Disc=[&](double R,double D,C K){const int I=M.Vertex(F.At(62,57,D),F.N,K);for(int J=0;J<22;++J)M.Vertex(F.At(62+FMath::Cos(J*PI/11)*R,57+FMath::Sin(J*PI/11)*R*.96,D),F.N,K);for(int J=0;J<22;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%22);};Disc(60,12,0xb9cf72);Disc(54,13,0xffc27a);Disc(47,14,0xffa04a);Disc(20,15,0xf08a34);for(int I=0;I<11;++I)M.Oval(F.At(62+FMath::Cos(I*2.4)*(6+I%3*5),57+FMath::Sin(I*2.4)*(6+I%3*5),16),V(2,3,5),0xfff0c4,5,3);}
        for(int I=0;I<4;++I){const double A=-.9+I*.6;TArray<V,TInlineAllocator<8>> Net;for(int J=0;J<7;++J){const double T=J/6.,R=61*FMath::Sin(PI*(.08+.84*T));Net.Add(V(FMath::Cos(A)*R*.92,FMath::Sin(A)*R,4+T*106));}Pipe(M,Net,1.4,0xf2f0c2,3);}Pipe(M,{V(4,0,112),V(8,2,126),V(18,4,132)},4,0x7f9a4a,6);break;
    }
}
void GiantAnchor(Batch& M,V At,double Size,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Shine(M,ESurf::Glow);TArray<V,TInlineAllocator<16>> Ring;for(int I=0;I<=14;++I){const double A=I*PI/7;Ring.Add(V(0,FMath::Sin(A)*17,176+FMath::Cos(A)*17));}Pipe(M,Ring,6.4,K,8);
    Worm(M,{{V(0,0,160),10,K},{V(0,0,120),10,K},{V(0,0,30),13,K},{V(0,0,8),15,K}},10);Rod(M,V(0,-44,132),V(0,44,132),8.4,K,9);for(double E:{-1.,1.})Ball(M,V(0,E*46,132),V(11),K,9,6);
    for(double E:{-1.,1.}){Worm(M,Curve({{V(0,0,14),15,K},{V(0,E*34,18),13,K},{V(0,E*62,44),11,K},{V(0,E*72,74),8,K}},3),10);const V Q(0,E*72,74);for(double X:{-9.,9.}){const V O(X,0,0),A=Q+V(0,E*-27,-8)+O,B=Q+V(0,E*17,-16)+O,D=Q+V(0,E*6,38)+O;if((V::CrossProduct(B-A,D-A).X>0)==(X>0))M.Tri(A,B,D,K);else M.Tri(B,A,D,K);}const V A=Q+V(0,E*-27,-8),B=Q+V(0,E*17,-16),D=Q+V(0,E*6,38),O(9,0,0);const V Edge[3]={A,B,D};for(int I=0;I<3;++I){const V P0=Edge[I],P1=Edge[(I+1)%3];Face(M,P0-O,P1-O,P1+O,P0+O,Shade(K,.9));Face(M,P1-O,P0-O,P0+O,P1+O,Shade(K,.9));}}
}
}
