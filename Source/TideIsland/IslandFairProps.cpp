#include "IslandFairArt.h"

// More of what a town puts up: arches, letters to be photographed with, flowers, kites. Same rules as in IslandFairArt.cpp.
namespace Tide::Clay::Fair
{
// Many small round flowers. Six by three is enough, nobody comes closer than two metres.
static void Bloom(Batch& M,V At,double R,C K){M.Oval(At,V(R,R,R*.78),K,6,3);}

// ---------------------------------------------------------------- arches and letters

void Arch(Batch& M,V At,double Yaw,double Wide,double High,const TCHAR* Text,C K,C K2)
{
    // Blown up: fat rings along a tube, sandbags at the feet, ropes to all sides. The name stands on top like on the truss gate.
    const FSpot Spot(M,At,Yaw);const double W=Wide*.5;constexpr double R=33,Turn=86;TArray<V> Line;
    Line.Add(V(0,-W,0));Line.Add(V(0,-W,High-Turn));for(int I=1;I<=5;++I){const double A=PI*.5*I/5;Line.Add(V(0,-W+Turn*(1-FMath::Cos(A)),High-Turn+Turn*FMath::Sin(A)));}
    for(int I=5;I>=1;--I){const double A=PI*.5*I/5;Line.Add(V(0,W-Turn*(1-FMath::Cos(A)),High-Turn+Turn*FMath::Sin(A)));}Line.Add(V(0,W,High-Turn));Line.Add(V(0,W,0));
    double Long=0;for(int I=1;I<Line.Num();++I)Long+=V::Dist(Line[I-1],Line[I]);const int N=int(Long/27)*2;TArray<FKnot> Knots;
    for(int I=0;I<=N;++I)
    {
        double S=Long*I/N;V Q=Line.Last();for(int J=1;J<Line.Num();++J){const double D=V::Dist(Line[J-1],Line[J]);if(S<=D){Q=FMath::Lerp(Line[J-1],Line[J],S/D);break;}S-=D;}
        const int Ring=FMath::Min(I,N-I)/2;Knots.Add({Q,I%2?R:R*.89,(Ring/3)%2?K2:K});
    }
    {const FSkin Skin0(M,ESurf::Plastic,.012);Worm(M,Knots,10);}
    {
        const FSkin Bag(M,ESurf::Cloth);for(double S:{-1.,1.}){for(double E:{-1.,1.})Soft(M,V(E*50,S*W,9),{34,52,20},0x55626c,FRotator::ZeroRotator,7);}
        const FSkin Rope(M,ESurf::Plastic);for(double S:{-1.,1.})for(double E:{-1.,1.})Rod(M,V(E*18,S*(W+8),High*.72),V(E*150,S*(W+96),2),.9,White,3);
    }
    const double Size=FMath::Min(150.,(Wide-10)/FMath::Max(1.,TextWide(Text,1.)));Letters(M,V(-8,0,High+R-7),Text,Size,20,White,K);{const FSpot Back0(M,V(10,0,High+R-7),180);Letters(M,V::ZeroVector,Text,Size,12,White,K);}
}
void Welcome(Batch& M,V At,double Yaw,const TCHAR* Text,double Size)
{
    static constexpr C Faces[]={Coral,Yellow,Teal,Azure,0xff8fb8};const FSpot Spot(M,At,Yaw);const int N=FCString::Strlen(Text);const double W=N*Size*.53;
    // High enough that the people in front of it hide nothing, seen from above.
    constexpr double Top=74;{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-44,-W-22,-18),V(44,W+22,Top),8,3,White,White,2);for(int I=0;I<N;++I)Soft(M,V(-45,(I-(N-1)*.5)*Size*1.06,Top-9),{3,Size*.94,8},Faces[I%5],FRotator::ZeroRotator,1.4);}
    // Leaning back a little, so that they can be read from above as well.
    for(int I=0;I<N;++I){const TCHAR One[2]={Text[I],0};const C K=Faces[I%5];const FSpot Lean(M,V(4,(I-(N-1)*.5)*Size*1.06,Top-2),FRotator(-9,0,0));Letters(M,V::ZeroVector,One,Size,40,K,Shade(K,.80));}
    {const FSkin Leaves(M,ESurf::Leaf,.2);for(int I=0;I<N*7;++I){const double Y=FMath::Lerp(-W-10.,W+10.,(I+.5)/(N*7));M.Oval(V(-60+6*Noise(I,2,3),Y,8),V(17,17,14),I%2?Fern:Leafy,6,4);}}
    const FSkin Petals(M,ESurf::Leaf,.24);for(int I=0;I<N*13;++I){const double Y=FMath::Lerp(-W-14.,W+14.,(I+.5)/(N*13));Bloom(M,V(-62+15*(Noise(I,1,7)-.5),Y,20+5*Noise(I,4,7)),7,Party[(I*5+I/4)%6]);}
}
void HelpTent(Batch& M,V At,double Yaw)
{
    // Whoever is lost gets a map here, whoever is thirsty a cup of water.
    const FSpot Spot(M,At,Yaw);Marquee(M,V::ZeroVector,0,V(220,300,212),0xe8443a,White);
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-66,0,72),{52,236,5},White,FRotator::ZeroRotator,1.6);for(double S:{-1.,1.})for(double X:{-86.,-46.})Rod(M,V(X,S*106,0),V(X,S*106,70),2,Alu,4);const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-91,0,40),{2.4,232,60},0xe8443a,FRotator::ZeroRotator,.8);}
    for(int E=0;E<2;++E){const FSpot Name(M,V::ZeroVector,E*180.);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-122,0,234),{7,222,66},0xe8443a,FRotator::ZeroRotator,2);}Print(M,V(-126.2,0,208),TEXT("问路喝水"),52,White,ESurf::Glow);}
    // Two water bottles upside down, cups, maps.
    for(int I=0;I<2;++I){const V Q(-62,58+I*34,75);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Q+V(-11,-11,0),Q+V(11,11,30),3,2,White,White,2);}const FSkin Clear(M,ESurf::Glass);Lathe(M,Q+V(0,0,30),{{5,0,0x7ec4ea},{11,7,0x7ec4ea},{11,32,0x9ad4f2},{0,34,0xb7e2f6}},10);}
    {const FSkin Shell(M,ESurf::Plastic);for(int I=0;I<8;++I)Lathe(M,V(-78+(I%2)*9,10+(I/2)*9,75),{{2.6,0,White},{3.6,9,White},{3,9,0xbfe3f4},{0,8,0xbfe3f4}},7);const FSkin Paper0(M,ESurf::Paint);for(int I=0;I<5;++I)Soft(M,V(-66+I%2*8,-92+I*20,76+I%2),{26,17,1.6},I%2?0xbfe6da:0xfff1c4,FRotator(0,I*13.-20,0),.4);}
    {const FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.}){Soft(M,V(66,S*66,42),{36,36,5},Azure,FRotator::ZeroRotator,2);for(int I=0;I<4;++I)Rod(M,V(66+(I%2?14:-14),S*66+(I<2?14:-14),0),V(66+(I%2?12:-12),S*66+(I<2?12:-12),41),1.6,Alu,4);}}
}
void PickUp(Batch& M,V At,double Yaw,const TCHAR* Text,C K)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,0,Ink},{20,0,Ink},{18,7,Ink},{3,9,Alu},{3,206,Alu},{0,207,Alu}},9);}
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-1,0,236),{8,132,72},K,FRotator::ZeroRotator,5);}for(int E=0;E<2;++E){const FSpot Side0(M,V(-1,0,0),E*180.);Print(M,V(-5,0,212),Text,FMath::Min(54.,118./FMath::Max(1.,TextWide(Text,1.))),White,ESurf::Glow);}
}

// ---------------------------------------------------------------- flowers

void Trough(Batch& M,C K,C Flower,C Flower2)
{
    {const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-17,-48,-4),V(17,48,30),6,2.5,K,Shade(K,1.05),2);}{const FSkin Soil0(M,ESurf::Soil);Soft(M,V(0,0,28.6),{27,88,4},0x5a4334,FRotator::ZeroRotator,1);}
    {const FSkin Leaves(M,ESurf::Leaf,.25);for(int I=0;I<7;++I)M.Oval(V((I%2-.5)*11,-39+I*13,37),V(12,12,10),I%2?Fern:Leafy,6,4);}
    const FSkin Petals(M,ESurf::Leaf,.32);for(int I=0;I<21;++I)Bloom(M,V((Noise(I,1,9)-.5)*30,-43+I*4.3,45+8*Noise(I,2,9)),6.6,I%3==0?Flower2:I%7==1?C(White):Flower);
}
// ---------------------------------------------------------------- in the air. Drawn afresh all the time, so they are small

void Kite(Batch& M,V At,FRotator Turn,int Seed,double T)
{
    const FSpot Spot(M,At,Turn,1.6);const FSkin Cloth0(M,ESurf::Cloth);const C A=Party[Seed%6],B=Party[(Seed+2)%6];const V Nose(0,0,66),Keel(-6,0,-46);
    for(double S:{-1.,1.})
    {
        const V Tip(-20,S*84,-18),Half=FMath::Lerp(Nose,Tip,.56),Low=FMath::Lerp(Keel,Tip,.56);
        for(double F:{-1.,1.}){auto Leaf0=[&](const V& P0,const V& P1,const V& P2,C K){const bool Way=(S*F)>0;if(Way)M.Tri(P0,P1,P2,K);else M.Tri(P0,P2,P1,K);};Leaf0(Nose,Half,Keel,A);Leaf0(Half,Low,Keel,Shade(A,.93));Leaf0(Half,Tip,Low,B);}
    }
    {const FSkin Stick(M,ESurf::Plastic);Rod(M,Nose,Keel,1.6,White,4);}
    for(double S:{-1.,1.})for(int I=0;I<6;++I)
    {
        // Two ribbons snake behind it.
        auto Q=[&](int J){return Keel+V(-6-J*4+7*FMath::Sin(T*5.2-J*.9+S),S*(8+J*3)+9*FMath::Sin(T*4.1-J*.8),-J*22.);};const V X0=Q(I),X1=Q(I+1),W0(0,5.5,0);const C K=I%2?B:C(White);M.Quad(X0-W0,X0+W0,X1+W0,X1-W0,K);M.Quad(X1-W0,X1+W0,X0+W0,X0-W0,K);
    }
}
void BeachBall(Batch& M,V At,double R,FRotator Turn,int Seed)
{
    const FSpot Spot(M,At,Turn);const FSkin Shell(M,ESurf::Plastic);const C Dye[]={Party[Seed%6],White,Party[(Seed+3)%6],White,Party[(Seed+1)%6],White};
    for(int I=0;I<6;++I)
    {
        const int A=M.Pos.Num();for(int J=0;J<=5;++J)for(int K=0;K<=2;++K){const double U=PI*J/5,W=2*PI*(I+K*.5)/6;const V N(FMath::Sin(U)*FMath::Cos(W),FMath::Sin(U)*FMath::Sin(W),FMath::Cos(U));M.Vertex(N*R,N,Dye[I]);}
        for(int J=0;J<5;++J)for(int K=0;K<2;++K){const int Q=A+J*3+K;M.TriangleIndex(Q,Q+4,Q+1);M.TriangleIndex(Q,Q+3,Q+4);}
    }
}void Horn(Batch& M,V At,FRotator Turn,double Size)
{
    // A megaphone, held at the grip. The mouth of whoever speaks is at local -X.
    const FSpot Spot(M,At,Turn,Size);const FSkin Shell(M,ESurf::Plastic);Rod(M,V(-1,0,-9),V(-1,0,4),1.9,Ink,6);const FSpot Lie(M,V(-9,0,7),FRotator(-90,0,0));Lathe(M,V::ZeroVector,{{0,0,Ink},{3.6,.4,White},{4.4,11,White},{6.8,20,White},{11.4,31,White},{12.6,33,Coral},{10.8,32,Coral},{4.6,18,0xd9584a},{0,17,0xd9584a}},12);
}
}
