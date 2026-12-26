#include "CoastalScene.h"
#include "IslandBreaker.h"
#include "IslandCaptain.h"
#include "IslandCrowd.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandRiders.h"
#include "IslandSoundBank.h"
#include "IslandTraffic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// The surfing contest. The art, the layout on the beach, and the contest itself: a horn, four of them run into the water, one after the
// other gets a real wave, a score goes up on the board, and everybody on the beach has an opinion about it.
namespace Tide::Clay::Fair
{
static FRotator LayBoard(const V& Nose,const V& Deck){return FRotationMatrix::MakeFromZX(Nose,-Deck).Rotator();}   // Kit::SurfBoard stands up straight with its deck to -X
// ---------------------------------------------------------------- scaffolding
void Stand(Batch& M,V At,double Yaw,double Wide,int Rows,double Share,C K,C K2)
{
    const FSpot Spot(M,At,Yaw);const double W=Wide*.5;const int Bays=FMath::Max(2,FMath::RoundToInt(Wide/165)),Done=FMath::Clamp(FMath::RoundToInt(Rows*Share),0,Rows);const bool All=Done==Rows;
    auto Floor=[](int R){return TierLow+R*TierUp;};
    {
        const FSkin Metal0(M,ESurf::Metal);
        for(int B=0;B<=Bays;++B)
        {
            const double Y=-W+Wide*B/Bays;
            for(int R=0;R<Rows;++R)
            {
                const double X=(R+1)*TierDeep-4;Rod(M,V(X,Y,-14),V(X,Y,Floor(R)-4),2.6,Alu,5);Soft(M,V(X,Y,1),{15,15,3},Steel,FRotator::ZeroRotator,.8);if(R==0)Rod(M,V(5,Y,-10),V(5,Y,Floor(0)-4),2.6,Alu,5);
                Rod(M,V(R*TierDeep+4,Y,Floor(R)-7),V(X,Y,Floor(R)-7),2.2,Alu,4);if(R&&(B+R)%2==0)Rod(M,V(X-TierDeep,Y,8),V(X,Y,Floor(R)-14),1.7,Steel,4);
            }
            if(B<Bays)for(int R=1;R<Rows;R+=2){const double X=(R+1)*TierDeep-4,Y1=-W+Wide*(B+1)/Bays;Rod(M,V(X,(B+R/2)%2?Y:Y1,10),V(X,(B+R/2)%2?Y1:Y,Floor(R)-14),1.7,Steel,4);}
        }
        for(int R=0;R<Rows;++R)Rod(M,V((R+1)*TierDeep-4,-W-4,Floor(R)-9),V((R+1)*TierDeep-4,W+4,Floor(R)-9),2.2,Alu,4);
    }
    for(int R=0;R<Done;++R)
    {
        const double X=R*TierDeep,Z=Floor(R);{const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<2;++I)Soft(M,V(X+16+I*31,0,Z-2.5),{29,Wide+6,5},Vary(Decking,R,I,3),FRotator::ZeroRotator,1.2);}
        const FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.}){const double Long=W-TierGap*.5;Soft(M,V(X+TierSeat,S*(TierGap*.5+Long*.5),Z+TierHigh-3),{27,Long-6,7},R%2?K2:K,FRotator::ZeroRotator,2.4);for(int I=0;I<3;++I)Rod(M,V(X+TierSeat,S*(TierGap*.5+Long*(I+.5)/3),Z),V(X+TierSeat,S*(TierGap*.5+Long*(I+.5)/3),Z+TierHigh-6),2,Alu,4);}
        {const FSkin Shine(M,ESurf::Glow);Soft(M,V(X+1,0,Z-3),{2,Wide+2,3},R%2?0xbfe0ff:LampWarm,FRotator::ZeroRotator,.4);}
        if(R)for(int I=0;I<2;++I){Soft(M,V(X-(I?TierDeep*.5:4)+4,0,Z-TierUp*(I?.5:0)-2.4),{30,TierGap-16,5.5},White,FRotator::ZeroRotator,1.2);Soft(M,V(X-(I?TierDeep*.5:4)-10,0,Z-TierUp*(I?.5:0)+.6),{4,TierGap-16,1.6},Yellow,FRotator::ZeroRotator,.5);}
    }
    // Rails up the sides, cloth in the colours of the day behind the last row, flags on it.
    const double Back=Rows*TierDeep+2,Top=Floor(Rows-1)+104;
    if(Share>.55)
    {
        const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.}){TArray<V> Line;for(int R=0;R<Rows;++R)Line.Add(V(R*TierDeep+8,S*(W+3),Floor(R)+92));Line.Add(V(Back,S*(W+3),Top));Pipe(M,Line,2.3,Alu,5);for(auto& Q:Line)Rod(M,Q-V(0,0,96),Q,2,Alu,4);for(auto& Q:Line)Q.Z-=42;Pipe(M,Line,1.7,Alu,4);}
        for(double Z:{Top,Top-54})Rod(M,V(Back,-W-3,Z),V(Back,W+3,Z),2.2,Alu,4);for(int B=0;B<=Bays;++B)Rod(M,V(Back,-W+Wide*B/Bays,-12),V(Back,-W+Wide*B/Bays,Top),2.5,Alu,5);
    }
    if(!All)return;
    {const FSkin Cloth0(M,ESurf::Cloth);constexpr double High=92;Soft(M,V(Back+3,0,Top-High*.5-3),{2.6,Wide-4,High},K,FRotator::ZeroRotator,.6);for(double Side:{-1.,1.})for(int I=0;I<2;++I)Soft(M,V(Back+3+Side*1.6,0,Top-26-I*46),{1.2,Wide-4,I?20.:9.},I?C(White):C(Yellow),FRotator::ZeroRotator,.3);}
    if(!M.Furled)for(int I=0;I<4;++I)
    {
        const V Foot(Back+6,-W+22+(Wide-44)*I/3.,Top-40);{const FSkin Metal0(M,ESurf::Metal);Rod(M,Foot,Foot+V(0,0,196),2,White,5);}Ball(M,Foot+V(0,0,198),V(4.4),Yellow,6,4);
        const FSkin Cloth0(M,ESurf::Cloth);constexpr C Dye[]={Azure,Coral,Yellow,Teal};Flap(M,Foot+V(0,0,192),Foot+V(74,18,186),Foot+V(74,18,138),Foot+V(0,0,140),Dye[I],.05,.55);
    }
}
// The judges sit high up and look at the sea, which is at local -X. Side is where most people come from, +-1 along Y: there hangs the board.
void JudgeTower(Batch& M,V At,double Yaw,double Share,double Side,C K)
{
    const FSpot Spot(M,At,Yaw);constexpr double X=108,Y=132,Eave=TowerUp+204;const bool All=Share>=1;const double High=All?Eave:FMath::Lerp(TowerUp*.6,Eave,Share);
    {
        const FSkin Metal0(M,ESurf::Metal);
        for(double A:{-1.,1.})for(double B:{-1.,0.,1.}){Rod(M,V(A*X,B*Y,-16),V(A*X,B*Y,B==0?FMath::Min(High,TowerUp):High),3.2,Alu,6);Soft(M,V(A*X,B*Y,2),{24,24,4},Steel,FRotator::ZeroRotator,1);}
        for(double Z:{52.,146.,TowerUp-8.}){if(Z>High)break;for(double A:{-1.,1.}){Rod(M,V(A*X,-Y,Z),V(A*X,Y,Z),2.4,Alu,4);Rod(M,V(-X,A*Y,Z),V(X,A*Y,Z),2.4,Alu,4);}}
        for(double A:{-1.,1.}){Rod(M,V(-X,A*Y,10),V(X,A*Y,TowerUp-20),1.9,Steel,4);Rod(M,V(X,A*Y,10),V(-X,A*Y,TowerUp-20),1.9,Steel,4);Rod(M,V(A*X,-Y,10),V(A*X,0,TowerUp-20),1.9,Steel,4);Rod(M,V(A*X,Y,10),V(A*X,0,TowerUp-20),1.9,Steel,4);}
        // The way up, at the back.
        const V L0(X+96,-34,0),L1(X+6,-34,TowerUp+4);for(double S:{0.,46.})Rod(M,L0+V(0,S,0),L1+V(0,S,0),2.6,Yellow,5);for(int I=1;I<10;++I)Rod(M,FMath::Lerp(L0,L1,I/10.),FMath::Lerp(L0,L1,I/10.)+V(0,46,0),2,Alu,4);
    }
    if(Share<.5)return;
    {const FSkin Wood0(M,ESurf::Wood,0,V::RightVector);for(int I=0;I<7;++I)Soft(M,V(-X+(I+.5)*2*X/7,0,TowerUp),{2*X/7-1.4,2*Y+18,8},Vary(Decking,I,2,5),FRotator::ZeroRotator,1.6);}
    if(!All)return;
    {
        // Railing with printed cloth: the word stands on the side one comes from and towards the sea.
        const FSkin Metal0(M,ESurf::Metal);for(double A:{-1.,1.})Rod(M,V(-X,A*Y,TowerUp+94),V(X,A*Y,TowerUp+94),2.4,Alu,4);Rod(M,V(-X,-Y,TowerUp+94),V(-X,Y,TowerUp+94),2.4,Alu,4);
    }
    for(int I=0;I<3;++I)
    {
        const double Turn=I==0?0:I==1?90:-90,Out=I?Y:X,Half=I?X:Y;const FSpot Wall(M,V(I?0:-Out-2,I==1?-Out-2:I==2?Out+2:0,TowerUp+8),Turn);
        {const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(0,0,42),{2.4,2*Half-8,80},K,FRotator::ZeroRotator,.6);Soft(M,V(-1.4,0,7),{1.4,2*Half-8,9},White,FRotator::ZeroRotator,.4);}Print(M,V(-2.6,0,17),TEXT("裁判"),58,White,ESurf::Glow);
    }
    {
        // Desk, three screens, papers, chairs. A lamp above it.
        const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-X+42,0,TowerUp+76),{46,2*Y-34,5},White,FRotator::ZeroRotator,1.6);for(double B:{-1.,1.})for(double A:{24.,60.})Rod(M,V(-X+A,B*(Y-26),TowerUp+4),V(-X+A,B*(Y-26),TowerUp+74),2,Alu,4);
        for(int I=0;I<3;++I){const double B=(I-1)*74.;Soft(M,V(-X+34,B+16,TowerUp+92),{3,34,23},Ink,FRotator(-14,0,0),1);Soft(M,V(-X+50,B+16,TowerUp+79.4),{19,33,1.8},Ink,FRotator::ZeroRotator,.6);Soft(M,V(-X+48,B-18,TowerUp+79.6),{21,15,1.4},0xfff6d8,FRotator(0,I*14.-10,0),.4);Lathe(M,V(-X+30,B-20,TowerUp+78.5),{{3,0,Coral},{3.4,9,Coral},{0,9,0x6a4632}},7);Soft(M,V(-X+92,B,TowerUp+46),{36,36,5},Teal,FRotator::ZeroRotator,2);Soft(M,V(-X+110,B,TowerUp+72),{5,36,42},Teal,FRotator(-6,0,0),2);for(double U:{-13.,13.})for(double W0:{-13.,13.})Rod(M,V(-X+92+U,B+W0,TowerUp+4),V(-X+92+U,B+W0,TowerUp+44),1.4,Alu,4);}
        const FSkin Shine(M,ESurf::Glow);Soft(M,V(-20,0,Eave-8),{8,170,5},0xfff0cf,FRotator::ZeroRotator,1.4);
    }
    // The board: a row for each colour. Numbers are drawn afresh all the time.
    {const FSpot Board0(M,V(0,Side*(Y+12),0),Side<0?90:-90);{const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,BoardMid),{13,2*X+26,BoardHigh+16},White,FRotator::ZeroRotator,3);Soft(M,V(-4.4,0,BoardMid),{7,2*X+14,BoardHigh+4},0x141c24,FRotator::ZeroRotator,1.6);}}
    // Loudspeakers and a siren on the corners.
    for(double B:{-1.,1.}){const FSkin Shell(M,ESurf::Plastic);Soft(M,V(-X-12,B*(Y-6),Eave-34),{26,30,46},Ink,FRotator(-12,B*24.,0),3);const FSpot Cone(M,V(-X-26,B*(Y-10),Eave-36),FRotator(-90+12,B*24.,0));Lathe(M,V::ZeroVector,{{11,0,0x59656f},{4,2,0x9fb0bb},{0,3,0x9fb0bb}},10);}
    if(M.Furled)return;
    // Striped roof: only its cloth, the legs are there already.
    const FSkin Cloth0(M,ESurf::Cloth,.02);const V Peak(0,0,Eave+58);const V Rim[4]={V(-X-24,-Y-20,Eave),V(X+20,-Y-20,Eave),V(X+20,Y+20,Eave),V(-X-24,Y+20,Eave)};
    for(int I=0;I<4;++I)
    {
        const V A=Rim[I],B=Rim[(I+1)%4];const int N=5;const V Low(0,0,24),Out=V::CrossProduct(B-A,V::UpVector).GetSafeNormal();
        for(int J=0;J<N;++J)
        {
            const V P0=FMath::Lerp(A,B,double(J)/N),P1=FMath::Lerp(A,B,double(J+1)/N);const C T=J%2?C(White):K;M.Gradient(P0,P1,Peak,Shade(T,.98),Shade(T,.98),Shade(T,1.05));M.Gradient(P1-V(0,0,1.5),P0-V(0,0,1.5),Peak-V(0,0,1.5),Shade(T,.74),Shade(T,.74),Shade(T,.8));
            M.Quad(P0-Low,P1-Low,P1,P0,Shade(T,.95));M.Quad(P1-Low-Out,P0-Low-Out,P0-Out,P1-Out,Shade(T,.8));
        }
    }
    {const FSkin Metal0(M,ESurf::Metal);Rod(M,Peak-V(0,0,8),Peak+V(0,0,120),2.2,White,5);}Flap(M,Peak+V(0,0,116),Peak+V(82,14,108),Peak+V(82,14,58),Peak+V(0,0,62),Coral,.05,.55);
}
// What the board shows: four colours, their numbers, what they got. Score below 0: nothing yet. Now: who is in the water with a wave.
void Scores(Batch& M,V At,double Yaw,double Side,const C (&Dye)[4],const int (&No)[4],const double (&Score)[4],int Now0,double Time)
{
    const FSpot Spot(M,At,Yaw);const FSpot Board0(M,V(0,Side*144.,0),Side<0?90:-90);
    for(int I=0;I<4;++I)
    {
        const double Z=BoardMid+BoardHigh*(.5-(I+.5)/4.);const bool On=I==Now0;{const FSkin Shine(M,ESurf::Glow);Soft(M,V(-8.6,-88,Z),{1.6,22,21},Dye[I],FRotator::ZeroRotator,.5);if(On)Soft(M,V(-8.3,0,Z),{1.,222,29},Shade(Dye[I],.42),FRotator::ZeroRotator,.3);}
        Print(M,V(-10.4,-38,Z-10.5),*FString::FromInt(No[I]),24,0xffffff,ESurf::Glow);
        // The point is a dot, there is none in the letters.
        if(Score[I]>=0){const int Tenth=FMath::RoundToInt(Score[I]*10);Print(M,V(-10.4,42,Z-10.5),*FString::FromInt(Tenth/10),25,0xffd65a,ESurf::Glow);Print(M,V(-10.4,76,Z-10.5),*FString::FromInt(Tenth%10),25,0xffd65a,ESurf::Glow);const FSkin Shine(M,ESurf::Glow);Soft(M,V(-10.4,59,Z-8),{1.4,4,4},0xffd65a,FRotator::ZeroRotator,.4);}
        else if(On&&FMath::Frac(Time*1.4)<.6){const FSkin Shine(M,ESurf::Glow);for(int J=0;J<3;++J)Soft(M,V(-10.4,46+J*13,Z),{1.4,6,6},0x8fa2ae,FRotator::ZeroRotator,.5);}
        else {const FSkin Shine(M,ESurf::Glow);Soft(M,V(-10.4,59,Z),{1.4,26,3.4},0x51626e,FRotator::ZeroRotator,.5);}
    }
}
// ---------------------------------------------------------------- boards
static constexpr C BoardDyes[][2]={{0xffc53d,0xff6b5b},{0x3d8bff,0xffffff},{0xff6b5b,0xffd65a},{0x12b5a6,0xffffff},{0xf7f8f6,0xff8fb0},{0x8b6fe0,0xffc53d},{0xf7f8f6,0x3d8bff},{0xff8fb8,0xffffff}};
void BoardRack(Batch& M,V At,double Yaw,int Count,int Seed)
{
    // Two frames with pegs, a board in every gap. The flat sides look to local -X.
    const FSpot Spot(M,At,Yaw);const double Step=52,W=Count*Step*.5+14;const FSkin Wood0(M,ESurf::Wood);
    for(double S:{-1.,1.}){Rod(M,V(-34,S*W,0),V(16,S*W,128),4,Decking,5);Rod(M,V(52,S*W,0),V(16,S*W,128),4,Shade(Decking,.9),5);Rod(M,V(-24,S*W,26),V(43,S*W,26),3,Decking,4);}
    Rod(M,V(16,-W-8,126),V(16,W+8,126),4,Decking,5);Soft(M,V(-10,0,22),{30,2*W+8,5},Decking,FRotator::ZeroRotator,1.5);for(int I=0;I<=Count;++I)Rod(M,V(16,-W+14+(I)*Step-Step*0.,124),V(-14,-W+14+I*Step,130),2.2,Shade(Decking,1.1),4);
    for(int I=0;I<Count;++I){const auto& D=BoardDyes[(I*3+Seed)%8];SurfBoard(M,V(-14,-W+14+(I+.5)*Step,25),188+14*Noise(I,Seed,3),FRotator(-9,0,(Noise(I,Seed,4)-.5)*3),D[0],D[1]);}
}
void WaxTent(Batch& M,V At,double Yaw,int Seed)
{
    // Two trestles with a board on them, everything one needs on the table behind, finished ones against the side.
    const FSpot Spot(M,At,Yaw);Marquee(M,V::ZeroVector,0,V(250,340,218),Teal,White);
    {
        const FSpot Bench0(M,V(-34,-46,0));{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,1.})for(double A:{-1.,1.}){Rod(M,V(A*24,S*58,0),V(A*8,S*58,84),2.4,Coral,5);Rod(M,V(-17,S*58,30),V(17,S*58,30),1.8,Coral,4);}for(double S:{-1.,1.})Soft(M,V(0,S*58,85),{40,9,6},Ink,FRotator::ZeroRotator,2);}
        SurfBoard(M,V(0,-100,92),204,LayBoard(V(0,1,0),V(0,0,1)),0xf7f8f6,Coral);
    }
    {const FSkin Wood0(M,ESurf::Wood);Soft(M,V(74,20,74),{58,230,6},Decking,FRotator::ZeroRotator,2);for(double S:{-1.,1.})for(double A:{52.,96.})Rod(M,V(A,20+S*102,0),V(A,20+S*102,72),2.6,Shade(Decking,.85),4);}
    const FSkin Shell(M,ESurf::Plastic);constexpr C Pot[]={0xff8fb8,0xffd65a,0x9fe0d6,0x8ccbf2,0xf7f8f6};
    for(int I=0;I<9;++I){const V Q(66+(I%3)*13,-70+I/3*21,78);Soft(M,Q,{11,14,6},Pot[(I+Seed)%5],FRotator(0,I*17.,0),2);}for(int I=0;I<4;++I)Lathe(M,V(72,22+I*25,77),{{8,0,Pot[I]},{8.6,17,Pot[I]},{8.6,18,White},{0,18.5,White}},9);
    {const FSkin Metal0(M,ESurf::Metal);Lathe(M,V(80,126,77),{{12,0,Steel},{13,16,Steel},{11,16,Ink},{0,14,Ink}},10);for(int I=0;I<3;++I)Rod(M,V(80+(I-1)*4,126,84),V(80+(I-1)*9,122+I*6,110),1.4,I%2?Coral:Yellow,4);}
    for(int I=0;I<3;++I){const auto& D=BoardDyes[(I*2+Seed)%8];SurfBoard(M,V(8+I*46,-182+I*3,2),196-I*8,LayBoard(V(0,.16,1),V(0,-1,.16)),D[0],D[1]);}
    // Its sign hangs from the edge of the roof: a small board.
    for(double S:{-1.,1.})Rod(M,V(-134,S*44,216),V(-134,S*40,194),.8,White,3);SurfBoard(M,V(-134,-76,176),152,LayBoard(V(0,1,0),V(-1,0,0)),Coral,White);
}
void Podium(Batch& M,V At,double Yaw,double Share,C K)
{
    const FSpot Spot(M,At,Yaw);static constexpr double Highs[]={42,72,28};static constexpr C Dye[]={0xc9d3d8,0xffc53d,0xe0955a};static const TCHAR* No[]={TEXT("2"),TEXT("1"),TEXT("3")};
    for(int I=0;I<3;++I)
    {
        const double Y=(I-1)*PodiumStep;{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-46,Y-PodiumStep*.5+1,-6),V(46,Y+PodiumStep*.5-1,Highs[I]),4,2.4,White,Shade(White,.97),2);Soft(M,V(-46.6,Y,Highs[I]-5),{3,PodiumStep-6,8},Dye[I],FRotator::ZeroRotator,1);}
        Print(M,V(-47.4,Y,Highs[I]*.5-(I==1?25:16)),No[I],I==1?52:Highs[I]*.72,Shade(Dye[I],.9),ESurf::Plastic);
    }
    if(Share<1)return;
    // A wall to be photographed in front of: waves in three blues, the sun, the name on top.
    constexpr double W=205,H=236,B=78;{const FSkin Metal0(M,ESurf::Metal);for(double S:{-1.,0.,1.}){Rod(M,V(B+4,S*(W-14),0),V(B+4,S*(W-14),H-6),3,Alu,5);Rod(M,V(B+60,S*(W-14),0),V(B+5,S*(W-14),H*.7),2.4,Alu,4);Soft(M,V(B+58,S*(W-14),7),{26,38,14},0x55626c,FRotator::ZeroRotator,5);}}
    {const FSkin Shell(M,ESurf::Plastic);Soft(M,V(B,0,H*.5+10),{5,2*W,H-14},0xdff4ff,FRotator::ZeroRotator,1.6);}
    const FSkin Paint0(M,ESurf::Paint);{const V Mid(B-3,84,150);const int A=M.Vertex(Mid,V(-1,0,0),0xffd65a);for(int I=0;I<=18;++I){const double T=I*2*PI/18;M.Vertex(Mid+V(0,-FMath::Cos(T)*44,FMath::Sin(T)*44),V(-1,0,0),0xffb02e);if(I)M.TriangleIndex(A,A+I,A+I+1);}}
    static constexpr C Sea[]={0x7fd4f6,0x3d9cf0,0x1f6fd0};
    for(int R=0;R<3;++R)for(int I=0;I<20;++I){auto Z=[&](int J){return 128-R*36.+17*FMath::Sin(J*.95+R*1.9)*(1-.15*R);};const double Y0=-W+4+I*(2*W-8)/20,Y1=Y0+(2*W-8)/20;Face(M,V(B-3.4-R*.6,Y1,18),V(B-3.4-R*.6,Y0,18),V(B-3.4-R*.6,Y0,Z(I)),V(B-3.4-R*.6,Y1,Z(I+1)),Sea[R],Sea[R],Shade(Sea[R],1.06),Shade(Sea[R],1.06));Face(M,V(B-3.8-R*.6,Y1,Z(I+1)-7),V(B-3.8-R*.6,Y0,Z(I)-7),V(B-3.8-R*.6,Y0,Z(I)),V(B-3.8-R*.6,Y1,Z(I+1)),White);}
    const FSkin Shell(M,ESurf::Plastic);Soft(M,V(B,0,H+6),{14,2*W+10,13},K,FRotator::ZeroRotator,3);
}
// A camera with a very long lens on three legs. Looks along Yaw, the eye of whoever uses it is 30 behind the middle.
void LongLens(Batch& M,V At,double Yaw,double Pitch)
{
    const FSpot Spot(M,At,Yaw);constexpr double H=126;{const FSkin Metal0(M,ESurf::Metal);for(int I=0;I<3;++I){const double A=I*2*PI/3+.5;Rod(M,V(FMath::Cos(A)*44,FMath::Sin(A)*44,0),V(0,0,H-12),2.2,Ink,4);}Lathe(M,V(0,0,H-16),{{4.4,0,Ink},{5.4,8,Steel},{0,12,Steel}},7);}
    const FSpot Head(M,V(0,0,H),FRotator(Pitch,0,0));const FSkin Shell(M,ESurf::Plastic);Soft(M,V(2,0,3),{17,19,15},Ink,FRotator::ZeroRotator,3);Soft(M,V(3,0,12),{9,8,6},Ink,FRotator::ZeroRotator,2);
    const FSpot Barrel(M,V(-5,0,3),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{6,0,Ink},{6.6,8,White},{7.4,30,White},{7.4,31,Coral},{7.6,33,White},{10.6,44,White},{11,62,White},{12.4,63,Ink},{12.8,80,Ink},{11,79,0x1b2228},{0,70,0x3a5f7a}},11);
}
// Can and trumpet. Held up, it points where the arm points.
void AirHorn(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);Lathe(M,V(0,0,-9),{{0,0,White},{4.4,0,White},{4.4,15,White},{4.4,15.5,Coral},{2,18,Coral},{0,18,Coral}},8);const FSpot Bell(M,V(-1,0,11),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{0,0,Coral},{2,0,Coral},{2.6,9,Coral},{8.4,20,Coral},{7,19,0xb53a2e},{0,8,0xb53a2e}},9);
}
void Trophy(Batch& M,V At,double Size,C K)
{
    const FSpot Spot(M,At,0,Size);const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{0,0,Ink},{9,0,Ink},{9,6,Ink},{3,8,K},{2.4,15,K},{6,18,K},{12,27,K},{13.4,38,K},{11.4,37,Shade(K,.8)},{0,28,Shade(K,.8)}},12);for(double S:{-1.,1.})Pipe(M,{V(0,S*11,35),V(0,S*20,32),V(0,S*19,24),V(0,S*9,22)},1.5,K,5);
}
// ---------------------------------------------------------------- the evening on the beach
void LogFire(Batch& M,V At)
{
    const FSpot Spot(M,At);{const FSkin Rock0(M,ESurf::Stone);for(int I=0;I<13;++I){const double A=I*2*PI/13;M.Oval(V(FMath::Cos(A)*62,FMath::Sin(A)*62,5),V(15,12,10),Vary(0x9aa3a6,I,1,4),7,4);}}
    const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);for(int I=0;I<7;++I){const double A=I*2*PI/7;Rod(M,V(FMath::Cos(A)*38,FMath::Sin(A)*38,2),V(FMath::Cos(A+.35)*5,FMath::Sin(A+.35)*5,84),6.4,Vary(0x8a5a3a,I,2,6),6);}for(int I=0;I<4;++I){const double A=I*PI*.5+.3;Rod(M,V(FMath::Cos(A)*30,FMath::Sin(A)*30,8),V(-FMath::Cos(A)*30,-FMath::Sin(A)*30,11),6,0x74482e,6);}
}
void Flames(Batch& M,V At,double Time,double Size,bool Calm)
{
    const FSpot Spot(M,At,0,Size);const FSkin Shine(M,ESurf::Glow);const double T=Time*(Calm?.35:1.);
    for(int I=0;I<7;++I)
    {
        const double A=I*2.4,Off=I?20:0,H=(I?66.:112.)*(1+.22*FMath::Sin(T*7.3+I*2.1)+.12*FMath::Sin(T*12.1+I*1.3)),X=FMath::Sin(T*4.1+I*1.9)*9;const V Foot(FMath::Cos(A)*Off,FMath::Sin(A)*Off,14);
        Worm(M,{{Foot,I?11.:15.,0xff5a22},{Foot+V(X*.3,X*.2,H*.36),I?10.:15.,0xff8a2a},{Foot+V(X*.8,-X*.4,H*.72),I?5.:8.,0xffb83e},{Foot+V(X*1.5,-X*.8,H),.3,0xffe79a}},6);
    }
}
// The start arch without air in it, and the fan that blows it up.
void FlatArch(Batch& M,V At,double Yaw,double Wide,C K,C K2)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Shell(M,ESurf::Plastic);TArray<FKnot> Line;for(int I=0;I<=26;++I){const double T=I/26.;Line.Add({V(26*FMath::Sin(T*9)+14*FMath::Sin(T*23),FMath::Lerp(-Wide*.55,Wide*.55,T),7+4*FMath::Sin(T*31)),(I%2?25.:20.),(I/3)%2?K2:K});}Worm(M,Line,8,V(1,1,.34));}
    const FSpot Fan(M,V(74,-Wide*.42,0),30);const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-22,-26,0),V(22,26,46),8,3,Yellow,Yellow,2);{const FSpot Face0(M,V(-23,0,24),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{17,0,Ink},{17,2,Ink},{4,3,Steel},{0,4,Steel}},12);}Pipe(M,{V(10,26,10),V(26,60,4),V(60,96,2)},1.6,Ink,4);
}
}

namespace Tide::Fest
{
using namespace Clay::Fair;
using Folk::EAct;using Folk::EHold;using Folk::FPose;using Folk::FLook;
// ---------------------------------------------------------------- the rules of the day
enum ESurfSpot : int {SurfGate,SurfDoor,SurfPodium,SurfStand,SurfFire,SurfTower,SurfSpots};
static constexpr C Lycra[4]={0xe8443a,0x2f7fe0,0x12a594,0xf08a2c};
static constexpr double GateTurn=44;                            // the arch stands at an angle, so that its name can be read by the usual camera
static constexpr int ContestFrom=8*60+20,ContestUntil=17*60+30,PrizeFrom=17*60+50,PrizeUntil=19*60+20,FireFrom=18*60+40;
// A heat: the horn, four of them into the water, a wave for each, two short blasts, and up the beach again.
static constexpr double HeatLong=68,FirstWave=15.5,WaveGap=11.5,WaveIn=2.6,WaveOut=8.9,RideEnd=7.6,WaveSize=.56;
struct FSetWave {int Nth=-1;double U=-99;};                      // which wave, and seconds since somebody stood up on it
static FSetWave SetAt(double T){for(int K=0;K<4;++K)if(const double U=T-FirstWave-K*WaveGap;U>=-WaveIn&&U<WaveOut)return {K,U};return {};}
static int RiderOf(int Round,int Nth){return (Nth*3+Round)&3;}
static int NthOf(int Round,int Who){for(int K=0;K<4;++K)if(RiderOf(Round,K)==Who)return K;return 0;}
enum EEnding : int {EndAir,EndFall,EndStyle};
static int Ending(int Round,int Who){const double X=Luck(Round*4+Who,771);return X<.40?EndAir:X<.62?EndFall:EndStyle;}
static double ScoreOf(int Round,int Who){const double X=Luck(Round*4+Who,772);const int E=Ending(Round,Who);return E==EndAir?7.6+2.3*X:E==EndFall?1.9+2.4*X:5.2+3.2*X;}
static int NumberOf(int Round,int Who){return 1+(Round*37+Who*23+11)%97;}
// The crest in the frame of the shore. It comes in at a slant and turns its face to the usual camera, the ride goes towards the camera as well.
struct FCrest {P At,Fore,Down;double Along=0,Pace=0;};
static FCrest CrestAt(double U,double Side)
{
    constexpr double A=14*PI/180,Fast=265,Lag=.35;FCrest C0;C0.Fore=P(FMath::Cos(A),-Side*FMath::Sin(A));C0.Down=P(-FMath::Sin(A),-Side*FMath::Cos(A));const double T=FMath::Clamp(U,0.,RideEnd+1.);
    C0.Along=Fast*(T+Lag*(FMath::Exp(-T/Lag)-1));C0.Pace=U>0&&U<RideEnd+1.?Fast*(1-FMath::Exp(-T/Lag)):0;C0.At=P(-1380,Side*960)+C0.Fore*(150*U)+C0.Down*C0.Along;return C0;
}
static void Shape(Clay::FBreaker& W,double U,double Side,double Time)
{
    W.Side=-Side;W.Swell=Gently(-WaveIn,-.7,U)*(1-Gently(RideEnd-.5,WaveOut,U));W.Grow=Gently(-2.4,.2,U);W.Breaks=Gently(-.5,.7,U);W.Shown=Gently(-WaveIn,-1.8,U)*(1-Gently(WaveOut-1.1,WaveOut,U));
    W.Foam=FMath::Lerp(FMath::Lerp(1.8,-3.7,Gently(-.2,1.8,U)),1.5,Gently(6.7,8.3,U));W.Along=CrestAt(U,Side).Along/(100*WaveSize);W.Time=Time;W.Above=1;W.Tubes.Reset();W.Ramps.Reset();W.Steeps.Reset();
}
// How high on the face, 0..1: down to pick up speed, up to the lip, round and down again.
static double FaceAt(double U){const double S=.47+.30*FMath::Sin((U-.6)*2*PI/2.36-PI*.5);return FMath::Lerp(FMath::Lerp(.86,S,Gently(.05,.75,U)),.92,Gently(5.9,6.45,U)*(1-Gently(6.45,7.2,U)));}

// ---------------------------------------------------------------- the beach
void PlanSurf(FPlot& Q,const FSea& Sea)
{
    const bool Full=Q.Now.Phase==Open,Before=Q.Now.Phase==SetUp;const double Turn=Sea.Shore.Yaw;Q.Frame=Sea.Shore.Frame();
    // Drawn for a camera that looks along the beach from -Y, and mirrored where it stands on the other side.
    const double F=FMath::Abs(FMath::FindDeltaAngleDegrees(206.,Turn-90))<=90?1:-1;auto At=[&](double X,double Y,double Up=0){return Q.At(X,F*Y,Up);};auto Room=[&](double X,double Y,double R,bool Shade=false){return Q.Room(X,F*Y,R,Shade);};
    auto& Day=Q.Fair.Action;Day=FAction();Day.Side=F;Day.Spots.Init(V::ZeroVector,SurfSpots);
    const double GateYaw=Turn+F*GateTurn,StandYaw=Turn+F*35,FrontYaw=Seen(Turn+F*90,30);constexpr double Wide=640;constexpr int Rows=5;constexpr C Blue=0x2f7fe0;
    auto In=[&](const V& O,double Yaw,double X,double Y,double Up=0){return O+FRotator(0,Yaw,0).RotateVector(V(X,Y,Up));};
    auto Ground0=[&](V O,double Up=0){O.Z=Clay::Roads::Relief(0).At(P(O.X,O.Y)/Unit)+Up;return O;};
    auto Wet=[&](double X,double Y){return P(X+Q.Edge(F*Y),Y);};        // counted from the water, wherever the shore bends

    // ---- what stands there from the evening before
    const P Gate0=Wet(300,-185),Tower0=Wet(262,935),Fire0(350,300);const V Gate=At(Gate0.X,Gate0.Y),Tower=At(Tower0.X,Tower0.Y),Tiers=At(620,335),Prize=At(800,-265),Door=At(960,-590),Fire=At(Fire0.X,Fire0.Y);
    Day.Spots[SurfGate]=Gate;Day.Spots[SurfDoor]=Door;Day.Spots[SurfPodium]=Prize;Day.Spots[SurfStand]=Tiers;Day.Spots[SurfFire]=Fire;Day.Spots[SurfTower]=Tower;
    for(double X:{0.,150.,300.})for(double Y:{-230.,0.,230.}){const V O=In(Tiers,StandYaw,X+40,Y);const P T=P(O.X,O.Y)/Unit;Q.Used.Add({T,.24});}
    for(double E:{-1.,1.}){const V O=In(Gate,GateYaw,0,E*250);Q.Used.Add({P(O.X,O.Y)/Unit,.11});}Room(Tower0.X,Tower0.Y,170);Room(800,-265,170);Room(Fire0.X,Fire0.Y,190);
    const double Up=Full?1:Before?.62:.42;const bool Board0=true;
    Q.Add(Tiers,[=](Batch& M){Stand(M,Tiers,StandYaw,Wide,Rows,Up,Blue,White);});
    Q.Add(Tower,[=](Batch& M){JudgeTower(M,Tower,Turn,Full?1:Before?.72:.5,-F,Blue);});
    if(!Full)
    {
        Q.Add(Gate,[=](Batch& M){FlatArch(M,Gate,GateYaw,500,Blue,White);});
        const V Pile=At(330,40);Q.Add(Pile,[=](Batch& M){for(int I=0;I<5;++I){const Clay::Kit::FSkin Wood0(M,Clay::ESurf::Wood);Soft(M,Pile+V(0,0,5+I*6),{38+FMath::Sin(I*2.)*4,300,5},Vary(Decking,I,3,2),FRotator(0,StandYaw+I*3-6,0),1.4);}for(int I=0;I<6;++I)Truss(M,Pile+FRotator(0,StandYaw,0).RotateVector(V(70+I%3*24,-150,12+I/3*22)),Pile+FRotator(0,StandYaw,0).RotateVector(V(70+I%3*24,150,12+I/3*22)),18);});
        Q.Add(Prize,[=](Batch& M){Podium(M,Prize,FrontYaw,.5,Blue);});
        for(const P& B:{P(1010,-620),P(1060,-820),P(900,-1000),P(1250,-300)})if(Q.Room(B.X,F*B.Y,150,false,false)){Crew(Q,B.X,F*B.Y,Ground0(In(Tiers,StandYaw,-70,-150)),StandYaw,Before);break;}
        {auto& A=Q.Someone(EDuty::Drill,In(Tower,Turn,-150,60),Turn);A.Kind=-2;A.From=Before?SetUpFrom:6*60+30;A.Until=Before?21*60:OverUntil;}
        if(!Before){Sweepers(Q,250,-F*420,520,3);const V S=At(420,-380);Q.Add(S,[=](Batch& M){Bags(M,S,5,7);});}
        Q.Lamp(In(Tiers,StandYaw,-120,0,260),0xfff0d8,1.f,820,420);return;
    }
    (void)Board0;Entrance(Q,TEXT("冲浪赛"),Blue,0xffc53d,0xd6ecff,0xbfe0ff);
    Q.Add(Gate,[=](Batch& M){Arch(M,Gate,GateYaw,500,285,TEXT("冲浪赛"),Blue,0xf7f8f6);});Q.Lamp(In(Gate,GateYaw,-150,0,230),0xdcecff,1.1f,720,360);

    // ---- people on the stand, along the water and on the sand
    {
        struct FSeat {V At;double Far;int Row;double Off;};TArray<FSeat> Seats;constexpr double W=Wide*.5;
        for(int R=0;R<Rows;++R)for(double S:{-1.,1.})for(int I=0;I<4;++I){const double Y=S*(TierGap*.5+40+I*65);Seats.Add({In(Tiers,StandYaw,R*TierDeep+TierSeat,Y,TierLow+R*TierUp),R*46+FMath::Abs(Y)*.35+Q.Dice.FRandRange(0.f,190.f),R*2+(S>0),(F*Y+W)/Wide});}
        Seats.Sort([](const FSeat& A,const FSeat& B){return A.Far<B.Far;});
        for(int I=0;I<Seats.Num();++I){auto& A=Q.Visitor(EDuty::Tier,Seats[I].At,StandYaw+180,1+I*26/Seats.Num(),8*60+I*3%50,Seats[I].Row<4?23*60:19*60+30+I*7%50);A.High=TierHigh;A.Group=Seats[I].Row;A.Off=Seats[I].Off;}
    }
    for(int I=0;I<11;++I){const double Y=70+I*58+Q.Dice.FRandRange(-10.f,10.f);const P W0=Wet(132+(I%3)*18,Y);if(!Room(W0.X,W0.Y,10,true))continue;auto& A=Q.Visitor(EDuty::Tier,At(W0.X,W0.Y),Turn+180+F*Q.Dice.FRandRange(4.f,22.f),2+I*3,8*60+30+I*4,18*60+20);A.Group=90;A.Off=I/11.;}
    if(Q.Ready[1])
    {
        // A beach with attendants on the island: sunshades and blankets in front of everybody else.
        const P Mats[]={Wet(250,640),Wet(300,-690),Wet(330,-900)};for(int N=0;N<3;++N)if(Room(Mats[N].X,Mats[N].Y,80))
        {
            const V T=At(Mats[N].X,Mats[N].Y,1);const double A=Turn+Q.Dice.FRandRange(-16.f,16.f);const C K=Clay::Fair::Party[(N*2+1)%6];const int Seed=N;Q.Add(T,[=](Batch& M){Mat(M,T,A,K,0xfffdf6,Seed);const V O=T+FRotator(0,A,0).RotateVector(V(66,-70,0));Clay::Kit::Parasol(M,O,96,214,K,White,.12);});
            for(int I=0;I<2;++I){auto& B=Q.Visitor(EDuty::Tier,T+FRotator(0,A,0).RotateVector(V(6+I*5,-40+I*62,3)),A+180+(I?-9:9),3+N*6+I,8*60+30,18*60+10);B.High=7;B.Group=40+N;B.Off=.5;}
        }
        {const P W0=Wet(165,-1120),W1=Wet(235,-1000);const V T=At(W0.X,W0.Y);const double A=Turn+F*62;if(Room(W0.X,W0.Y,60)){Q.Add(T,[=](Batch& M){const Clay::Kit::FSpot Spot(M,T-V(0,0,4),A);Clay::Fleet::Model(M,Clay::Fleet::EModel::JetSkiA);});auto& B=Q.Someone(EDuty::Lens,At(W1.X,W1.Y),Turn+180);B.Kind=int(Beach);B.Thing=EHold::Binoculars;B.From=8*60;B.Until=18*60+30;}}
    }
    // ---- those who work here
    for(int I=0;I<3;++I){auto& A=Q.Someone(EDuty::Judge,Tower,Turn,V(-16,(I-1)*74.,TowerUp+4),180);A.High=46;A.Kind=-6;A.Group=I;A.From=8*60;A.Until=17*60+45;}
    {auto& A=Q.Someone(EDuty::Starter,Gate,GateYaw,V(-86,F*196,0),180);A.At=Ground0(A.At);A.Kind=-4;A.From=8*60;A.Until=17*60+30;}
    {auto& A=Q.Someone(EDuty::Helper,In(Tiers,StandYaw,-86,F*-262),StandYaw-F*20);A.At=Ground0(A.At);A.Kind=-4;A.From=8*60+20;A.Until=19*60+20;}
    for(const P& B:{Wet(148,-470),Wet(140,-590),Wet(152,-735)})if(Room(B.X,B.Y,34,true)){auto& A=Q.Someone(EDuty::Lens,At(B.X,B.Y),Turn+180);A.Kind=-5;A.From=8*60+20;A.Until=17*60+40;}
    // ---- where the competitors are: boards in a row, somebody waxes one, the next ones warm up
    V Shop=At(1050,-760);const bool Ready0=Q.Ready[0];bool Tent0=false;for(const P& B:{P(1050,-760),P(1000,-900),P(1180,-700),P(900,-860),P(1100,-1050)})if(!Tent0&&Room(B.X,B.Y,165)){Shop=At(B.X,B.Y);Tent0=true;}
    if(Tent0){Q.Add(Shop,[=](Batch& M){WaxTent(M,Shop,FrontYaw,3);});Q.Lamp(In(Shop,FrontYaw,-60,0,190),0xfff0d8,.8f,560,260);for(int I=0;I<(Ready0?2:1);++I){auto& A=Q.Someone(EDuty::Wax,Shop,FrontYaw,I?V(28,-104,0):V(22,-24,0),180);A.Kind=int(SurfShop);A.Group=I;A.From=8*60;A.Until=18*60+30;}}
    int Racks=0;for(const P& B:{P(690,-620),P(600,-1010),P(760,-1160),P(900,-560),P(560,-1190)}){const int N=Racks;const double X=B.X,Y=B.Y;if(N<(Ready0?2:1)&&Q.Room(X-80,F*Y,60,false,false)&&Q.Room(X+80,F*Y,60,false,false)){++Racks;Room(X-80,Y,60);Room(X+80,Y,60);const V T=At(X,Y);Q.Add(T,[=](Batch& M){BoardRack(M,T,FrontYaw,N?5:6,N*5+1);});}}
    static constexpr double Bends[][2]={{480,-470},{360,-560},{500,-700},{420,-820},{560,-1000},{440,-1040}};int N0=0;for(const auto& B:Bends)if(N0<6&&Room(B[0],B[1],26,true)){auto& A=Q.Someone(EDuty::Warm,At(B[0],B[1]),FrontYaw+180+(N0*37)%70-35);A.Group=N0++;A.From=8*60;A.Until=17*60+10;}
    for(int I=0;I<8;++I){auto& A=Q.Someone(EDuty::Rider,Gate,GateYaw);A.Group=I;A.From=ContestFrom;A.Until=ContestUntil;}
    for(int I=0;I<4;++I){const C K=Lycra[I],K2=I==3?0xfff3d6:0xffffff;for(int J=0;J<2;++J)Q.Put(FName(TEXT("HeatBoard"),I+1),[=](Batch& M){Clay::Kit::SurfBoard(M,V(0,0,-104),208,FRotator::ZeroRotator,K2,K);},FTransform(FQuat::Identity,Gate,V::ZeroVector));}
    // ---- the prizes
    Q.Add(Prize,[=](Batch& M){Podium(M,Prize,FrontYaw,1,Blue);});Q.Lamp(In(Prize,FrontYaw,-170,0,250),0xfff2d6,1.2f,620,330);
    for(int I=0;I<3;++I){auto& A=Q.Someone(EDuty::Winner,Prize,FrontYaw,V(-4,(I-1)*PodiumStep,I==1?72:I?28:42),180);A.Group=I;A.From=PrizeFrom;A.Until=PrizeUntil;}
    {auto& A=Q.Visitor(EDuty::Pose,In(Prize,FrontYaw,-4,0,72),FrontYaw+180,4,9*60,17*60+40);A.Type=Student;A.Seed=23;auto& B=Q.Visitor(EDuty::Watch,Ground0(In(Prize,FrontYaw,-270,-20)),FrontYaw,5,9*60,19*60+15);B.Type=Student;B.Seed=23;B.Member=1;B.Group=61;}
    for(int I=0;I<8;++I){const double A=(I-3.5)*17;const V O=Ground0(In(Prize,FrontYaw,-250-(I%2)*62,FMath::Sin(FMath::DegreesToRadians(A))*330));auto& B=Q.Visitor(EDuty::Tier,O,FrontYaw+A*.25,2+I*3,PrizeFrom-14+I*2,PrizeUntil+I*2);B.Group=92;B.Off=I/8.;}
    // ---- something to drink
    if(Q.Ready[2])for(const P& B:{P(1230,-400),P(1330,-520),P(1330,420),P(1480,-420)})if(Room(B.X,B.Y,150)){const V S=At(B.X,B.Y);Q.Trade(S,Turn+F*52,SellTea,3,3);Q.Add(S+V(0,0,268),[=,Yaw=Turn+F*52](Batch& M){Clay::Kit::GiantTea(M,S+V(0,0,262),.62,Yaw,Coral,Yellow);});break;}
    for(const P& B:{P(1230,330),P(1330,560),P(560,900),P(1330,200)})if(Room(B.X,B.Y,150)){Q.Trade(At(B.X,B.Y),Turn+F*40,SellIce,2,7);break;}
    // ---- the evening: a fire on the sand in front of the stand, somebody has a guitar, whoever wants to dances
    Q.Add(Fire,[=](Batch& M){LogFire(M,Fire);const Clay::Kit::FSkin Wood0(M,Clay::ESurf::Wood);for(int I=0;I<3;++I){const double A=StandYaw+90+I*90.;const V O=Ground0(Fire+FRotator(0,A,0).RotateVector(V(158,0,0)),14);const V D=FRotator(0,A+90,0).RotateVector(V(84,0,0));Clay::Kit::Rod(M,O-D,O+D,16,Vary(0xb98552,I,1,2),9);}});
    for(int I=0;I<9;++I){const double A=StandYaw+90+(I/3)*90.,E=(I%3-1)*54.;const V O=Ground0(Fire+FRotator(0,A,0).RotateVector(V(158,E,0)));auto& B=Q.Visitor(EDuty::Fire,O,A+180,I?1+I*2:0,FireFrom+I*3,23*60);B.High=31;B.Group=I;}
    for(int I=0;I<9;++I){const double A=I*40+12;const V O=Ground0(Fire+FRotator(0,A,0).RotateVector(V(238+(I%3)*34,0,0)));if(!Q.Free(O,12,true))continue;auto& B=Q.Visitor(EDuty::Fire,O,A+180+Q.Dice.FRandRange(-20.f,20.f),2+I*3,FireFrom+20+I*4,22*60+50);B.Group=20+I;}
    Q.Lamp(Fire+V(0,0,72),0xffa24a,2.3f,980,620,-1);Q.Smoke(Fire+V(0,0,120),.8,Clay::Kit::Smoke,FireFrom,24*60);
    // ---- light and cloth
    Q.Lamp(In(Tiers,StandYaw,60,-170,330),0xfff1dc,1.1f,820,360);Q.Lamp(In(Tiers,StandYaw,60,170,330),0xfff1dc,1.1f,820,360);Q.Lamp(In(Tower,Turn,-60,0,TowerUp+150),0xfff1dc,.9f,520,0);Q.Lamp(In(Tower,Turn,0,-F*190,BoardMid),0x9fd8ff,.7f,480,230);
    {
        const V Mast=Tower+V(0,0,TowerUp+240),Edge=In(Tiers,StandYaw,Rows*TierDeep+8,F*316,TierLow+(Rows-1)*TierUp+250);Q.Add((Mast+Edge)*.5,[=](Batch& M){Pennants(M,Mast,Edge,46,int(V::Dist(Mast,Edge)/42),1);},0,false);
        const V Low=In(Tiers,StandYaw,Rows*TierDeep+8,-F*316,TierLow+(Rows-1)*TierUp+250),Top0=In(Gate,GateYaw,0,F*180,300);Q.Add((Low+Top0)*.5,[=](Batch& M){Pennants(M,Low,Top0,58,int(V::Dist(Low,Top0)/42),4);},0,false);
        // Bulbs along the same lines, and one from the tower to the arch: they meet over the fire.
        const V Dip(0,0,16);Q.String(Mast-Dip,Edge-Dip,50,48,.4f);Q.String(Low-Dip,Top0-Dip,62,48,.5f);Q.String(Mast-Dip,Top0-Dip,70,48,.5f);
    }
    {
        TArray<V> Row0;for(const P& X:{Wet(150,760),Wet(150,-380),Wet(150,-860),Wet(150,1190),P(480,760),P(1080,-300),P(620,-1120),Wet(150,-1330)})if(Room(X.X,X.Y,20,true))Row0.Add(At(X.X,X.Y));
        if(Row0.Num())Q.Add(Row0[0],[=](Batch& M){static constexpr C Dye[][2]={{0x2f7fe0,0xffc53d},{0xff6b5b,0xf7f8f6},{0xffc53d,0x2f7fe0},{0x12b5a6,0xf7f8f6}};for(int I=0;I<Row0.Num();++I)Feather(M,Row0[I],FrontYaw+(I%2?-9:8),395,Dye[I%4][0],Dye[I%4][1],I==1||I==5?TEXT("冲浪赛"):nullptr);});
    }
    Q.Fair.Pops.Add(Prize+V(0,0,210));for(double Y:{-900.,0.,900.})Q.Mark(At(-1100,Y));
}
}

using namespace Tide;
using namespace Tide::Fest;
// ---------------------------------------------------------------- what happens
void UIslandFair::SurfDirect(AIslandCaptain& Captain,double Time)
{
    auto& X=Action;if(X.Spots.Num()<SurfSpots){X.On=false;return;}const auto& S=Captain.Game.S;const int M=S.Minute;
    // While the boss is out there on the board nobody holds a second contest next to it.
    const bool Own=Captain.Page==EPage::Festival&&Captain.Party.Stage>0&&Captain.Party.Game==GameSurf;Beats(Time,HeatLong);
    X.On=M>=ContestFrom&&M<ContestUntil&&S.Weather!=Gale&&!Own;const FTransform Frame=Sea.Shore.Frame();const double Water=Scene()->WaterHeight;X.Eye=Frame.TransformPosition(V(-1300,0,0));X.Eye.Z=Water+60;
    if(X.On)
    {
        const V Gate=X.Spots[SurfGate];X.Cheer=.8*Gently(.1,.5,X.T)*(1-Gently(2.2,3.4,X.T));
        if(X.T<1.5&&Tick(0)){Sound(Sound::Clips::horn_long,Gate,.42f,1.75f);Tell(Gate+V(0,0,200),NewsPuff);}
        X.Ola=X.T>5.4&&X.T<9.?X.T-5.4:X.T>9.6&&X.T<13.2?X.T-9.6:-9;   // twice through the rows while they paddle out
        if(X.T>60.4&&Tick(1)){Sound(Sound::Clips::horn_long,Gate,.32f,2.f);Sound(Sound::Clips::horn_long,Gate,.32f,2.f,.75f);}
        for(int K=0;K<4;++K)
        {
            const double U=X.T-FirstWave-K*WaveGap;if(U<-WaveIn||U>12)continue;const int Who=RiderOf(X.Round,K),End=Ending(X.Round,Who);const auto C0=CrestAt(U,X.Side);const V At0=Frame.TransformPosition(V(C0.At.X,C0.At.Y,0))+V(0,0,Water);
            if(U<9.5)X.Eye=At0+V(0,0,70);X.Cheer=FMath::Max(X.Cheer,.40*Gently(.6,1.8,U)*(1-Gently(5.6,6.4,U)));
            if(End==EndFall){X.Gasp=FMath::Max(X.Gasp,Gently(6.35,6.6,U)*(1-Gently(7.8,8.5,U)));X.Cheer=FMath::Max(X.Cheer,.5*Gently(8.4,9.,U)*(1-Gently(10.4,11.4,U)));}
            else X.Cheer=FMath::Max(X.Cheer,(End==EndAir?1.:.82)*Gently(6.4,7.1,U)*(1-Gently(9.8,11.4,U)));
            if(U>.5&&Tick(3+K))Sound(Sound::Clips::clap_few,X.Spots[SurfStand],.16f);
            if(U>6.5&&Tick(7+K)){if(End==EndFall){Sound(K%2?Sound::Clips::ooh_0:Sound::Clips::ooh_1,X.Spots[SurfStand],.34f);Sound(Sound::Clips::splash_1,At0,.30f);Tell(At0+V(0,0,40),NewsSplash);}else Sound(K%2?Sound::Clips::cheer_0:Sound::Clips::cheer_1,X.Spots[SurfStand],End==EndAir?.42f:.30f);}
            if(End==EndAir&&U>7.35&&Tick(11+K)){Tell(At0+V(0,0,20),NewsSplash);Sound(Sound::Clips::splash_0,At0,.24f);}
        }
        // Spray where the wave comes down.
        if(const auto Q=SetAt(X.T);Near&&Q.Nth>=0&&Q.U>.1&&Q.U<8.2&&FMath::Frac(Time*9.)<.5){const auto C0=CrestAt(Q.U,X.Side);const double Back=(3.9+Luck(int(Time*9),5)*7.)*100*WaveSize;const P At0=C0.At-C0.Down*Back+C0.Fore*(30+60*Luck(int(Time*9),6));Tell(Frame.TransformPosition(V(At0.X,At0.Y,0))+V(0,0,Water+45),NewsPuff);}
    }
    else if(M>=PrizeUntil&&S.Weather!=Gale)
    {
        // Whoever stayed on the stand looks at the fire. After every song they clap.
        X.Eye=X.Spots[SurfFire]+V(0,0,90);const double T=FMath::Frac(Time/24.)*24.;X.Cheer=.62*Gently(.2,.9,T)*(1-Gently(3.2,4.4,T));if(const int Nth=FMath::FloorToInt(Time/24.);Nth!=X.Told){X.Told=Nth;Sound(Sound::Clips::clap_few,X.Spots[SurfFire],.22f);}
    }
    else if(M>=PrizeFrom&&M<PrizeUntil&&S.Weather!=Gale)
    {
        // Three on the steps. Every nine seconds they hold it up once more.
        const double T=FMath::Frac(Time/9.)*9.;X.Cheer=.95*Gently(.2,.8,T)*(1-Gently(3.4,4.6,T));X.Eye=X.Spots[SurfPodium]+V(0,0,170);const int Nth=FMath::FloorToInt(Time/9.);
        if(Nth!=X.Told){X.Told=Nth;if(Near){Tell(X.Spots[SurfPodium]+V(0,0,60),NewsPaper);Sound(Nth%2?Sound::Clips::cheer_0:Sound::Clips::clap_many,X.Spots[SurfPodium],.30f);}}
    }
}
void UIslandFair::SurfWave()
{
    const auto Q=Action.On?SetAt(Action.T):FSetWave();if(Q.Nth<0||!Swell)return;const auto C0=CrestAt(Q.U,Action.Side);const FTransform Frame=Sea.Shore.Frame();
    Swell->SetWorldTransform(FTransform(Frame.TransformVectorNoScale(V(C0.Fore.X,C0.Fore.Y,0)).Rotation(),Frame.TransformPosition(V(C0.At.X,C0.At.Y,0))+V(0,0,Scene()->WaterHeight+2),V(WaveSize)));
}
void UIslandFair::SurfLive(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    auto& X=Action;if(X.Spots.Num()<SurfSpots)return;const auto Q=X.On?SetAt(X.T):FSetWave();
    // The wave. Same water as in the game of the day, only smaller, and seen from the beach.
    if(Q.Nth>=0&&Near)
    {
        if(!Swell){Swell=Scene()->MakeLayer(TEXT("ContestWave"));Swell->SetCastShadow(false);if(auto* Made=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Breaker.M_Breaker")))SwellPaint=UMaterialInstanceDynamic::Create(Made,this);}
        if(SwellPaint){Clay::FBreaker W;Shape(W,Q.U,X.Side,Time);SurfWave();SwellPaint->SetScalarParameterValue(TEXT("Falls"),float(W.Breaks));W.Draw(Swell,SwellPaint);Swell->SetVisibility(true);}
    }
    else if(Swell&&Swell->IsVisible())Swell->SetVisibility(false);
    if(!Near||Now.Phase!=Open)return;Live.Set(V::ZeroVector);
    const int M=Captain.Game.S.Minute;if(M>=ContestFrom-40&&M<PrizeUntil)
    {
        const int Round=X.On?X.Round:0;int No[4];double Score[4];for(int I=0;I<4;++I){No[I]=NumberOf(Round,I);const double U=X.T-FirstWave-NthOf(Round,I)*WaveGap;Score[I]=!X.On?(M<ContestFrom?-1:ScoreOf(Round,I)):U>9.2?ScoreOf(Round,I):-1;}
        Scores(Live,X.Spots[SurfTower],Sea.Shore.Yaw,-X.Side,Lycra,No,Score,Q.Nth>=0?RiderOf(Round,Q.Nth):-1,Time);
    }
    if(M>=FireFrom&&Scene()->Nightfall()>.03f&&Captain.Game.S.Weather!=Gale&&Captain.Game.S.Weather!=Showers)Flames(Live,X.Spots[SurfFire],Time,1.05,Calm);
}
// Where a competitor is in the course of a heat, from ten seconds before the horn until they have walked up the beach. In the frame of the shore.
namespace
{
enum EWater : int {GoneSurfing,WalksDown,Waits,Runs,Paddles,Floats0,Rides,PaddlesIn,WalksUp};
struct FSwim {int Does=GoneSurfing;P At=P::ZeroVector,Way=P(1,0);double Pace=0,Since=0,U=-99;};
FSwim SwimAt(double T,int Round,int Who,double Side,const P& Door,const P& Start,const P& GateWay)
{
    FSwim Q;const int Nth=NthOf(Round,Who);const double W=FirstWave+Nth*WaveGap;const P In=Start+GateWay*(P::DotProduct(P(-95,0)-Start,P(1,0))/FMath::Min(-.3,GateWay.X)),Line(-1520-(Who&1)*120,Side*(1240-Nth*185)),Off=CrestAt(-.2,Side).At-CrestAt(0,Side).Fore*40,End=CrestAt(RideEnd+1.,Side).At,Shore0(-62,Side*-640),Up0(330,Side*-470);
    auto Go=[&](const P& A,const P& B,double From,double To){const double S=FMath::Clamp((T-From)/FMath::Max(.01,To-From),0.,1.);Q.At=FMath::Lerp(A,B,S);Q.Way=(B-A).GetSafeNormal();Q.Pace=P::Distance(A,B)/FMath::Max(.01,To-From);Q.Since=T-From;};
    const double Down0=P::Distance(Door,Start)/130,Run0=P::Distance(Start,In)/390,Swim0=12.7-Run0,Ready=W-5.6,Home=W+RideEnd+1.,Land=Home+P::Distance(End,Shore0)/215,Bend=Land+P::Distance(Shore0,Up0)/130,Top=Bend+P::Distance(Up0,Door)/130;
    if(T<-3-Down0||T>=Top)return Q;
    if(T<-3){Q.Does=WalksDown;Go(Door,Start,-3-Down0,-3);}
    else if(T<.25){Q.Does=Waits;Q.At=Start;Q.Way=GateWay;Q.Since=T+3;}
    else if(T<.25+Run0){Q.Does=Runs;Go(Start,In,.25,.25+Run0);}
    else if(T<Swim0+Run0){Q.Does=Paddles;Go(In,Line,.25+Run0,Swim0+Run0);}
    else if(T<Ready){Q.Does=Floats0;Q.At=Line;Q.Way=P(-1,0);Q.Since=T-Swim0-Run0;}
    else if(T<W-1.5){Q.Does=Floats0;const P Before=Off-CrestAt(0,Side).Fore*120;Go(Line,Before,Ready,W-1.5);Q.Way=P(-1,0);}
    else if(T<W){Q.Does=Paddles;Go(Off-CrestAt(0,Side).Fore*120,CrestAt(0,Side).At,W-1.5,W);}
    else if(T<Home){Q.Does=Rides;Q.U=T-W;Q.At=CrestAt(Q.U,Side).At;Q.Way=CrestAt(Q.U,Side).Down;Q.Since=Q.U;}
    else if(T<Land){Q.Does=PaddlesIn;Go(End,Shore0,Home,Land);}
    else if(T<Bend){Q.Does=WalksUp;Go(Shore0,Up0,Land,Bend);}
    else {Q.Does=WalksUp;Go(Up0,Door,Bend,Top);}
    return Q;
}
}
bool UIslandFair::SurfTurn(AIslandCaptain& Captain,Fest::FPart& A,int I,Fest::FTurn& X,double Time)
{
    auto& Q=X.Q;const auto& Day=Action;const int M=Captain.Game.S.Minute;const double K=X.L->Tall;using namespace Folk;if(Day.Spots.Num()<SurfSpots)return false;
    switch(A.Duty)
    {
    case EDuty::Judge:
    {
        // Through the glasses while somebody is on a wave, then a number, then a word with the neighbour.
        const auto Set=SetAt(Day.T);const bool Looks=Day.On&&Set.Nth>=0&&Set.U>-1.&&Set.U<7.6+A.Group*.3;const EAct Does=Looks?EAct::Sit:Pick({EAct::SitWrite,EAct::SitWrite,EAct::SitChat,EAct::SitSip},I,Time,4.2);Q=Act(Does,Time,I);Perch(Q,*X.L,A.High,Does);
        if(Looks){Follow(X,Day,1);Glasses(Q,*X.L);}else if(Does==EAct::SitChat)Q[HeadYaw]+=A.Group==0?34.f:A.Group==2?-34.f:0.f;break;
    }
    case EDuty::Starter:
    {
        // Arm up, everybody looks at it, and then it is loud enough for the whole bay.
        const double T=Day.On?(Day.T>HeatLong-2.6?Day.T-HeatLong:Day.T):99,Lift=Gently(-2.6,-1.9,T)*(1-Gently(1.6,2.4,T))+Gently(59.6,60.2,T)*(1-Gently(62.2,63.,T));const EAct Does=Day.On&&Day.T<58?EAct::LookAround:EAct::Check;Q=Act(Lift>.02?EAct::Idle:Does,Time,I);Follow(X,Day,.7);
        if(Lift>.02){const V Hand0=FMath::Lerp(V(6,33,76),V(9,24,196),Lift)*K;Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(4,-31,72),V(10,-15,150),Lift)*K,Hand0);Q[HeadPitch]=float(-8*Lift);Q[EyesClosed]=T>-.1&&T<1.5?.8f:0.f;Prop(PropHorn,X.Feet+FRotator(0,X.Yaw,0).RotateVector(Hand0+V(2,0,9)),FRotator(0,X.Yaw,0),1.25);}break;
    }
    case EDuty::Lens:
    {
        // The long lens follows whoever rides. Without anybody to follow it wanders over the water.
        const FRotator Way=(Day.Eye-(A.At+V(0,0,130))).Rotation();const double Want=Day.On?Way.Yaw:A.Yaw+FMath::Sin(Time*.21+I)*20;A.Back+=FMath::Clamp(FMath::FindDeltaAngleDegrees(A.Yaw+A.Back,Want),-70.,70.)*FMath::Min(1.,.12);A.Back=FMath::Clamp(A.Back,-68.,68.);X.Yaw=A.Yaw+A.Back;
        Q=Act(EAct::Photo,.35*4.6+.4*FMath::Sin(Time*.7+I)*.2,I);Q[EyesClosed]=.35f;
        if(A.Thing==EHold::Binoculars){Q=Act(EAct::Idle,Time,I);if(Day.On){Glasses(Q,*X.L);Q[HeadPitch]=2;}break;}
        const V Mid=A.At+FRotator(0,X.Yaw,0).RotateVector(V(46,0,0));Q.Left=Q.Right=EHold::None;Clay::Fleet::Hands(Q,*X.L,V(56,-9,126),V(28,12,132));Q[RibPitch]+=6;Q[KneesOut]=10;Prop(PropLens,V(Mid.X,Mid.Y,A.At.Z),FRotator(FMath::Clamp(Way.Pitch,-9.,4.),X.Yaw+180,0),1);
        if(Day.On&&Day.Cheer>.5&&FMath::Frac(Time*1.7+I*.31)<.04)Tell(Mid+V(0,0,140),NewsFlash);break;
    }
    case EDuty::Wax:
    {
        // Small circles along the board, a step back to look, more circles.
        const double T=FMath::Frac(Time/11.+A.Group*.5)*11.,Looks=Gently(8.4,9.,T)*(1-Gently(10.4,10.9,T));Q=Act(EAct::Idle,Time,I);const double Run=52*FMath::Sin(Time*.55);const V R0(34+7*FMath::Cos(Time*7),18+Run*.42+7*FMath::Sin(Time*7),101);
        Clay::Fleet::Hands(Q,*X.L,FMath::Lerp(V(30,-20,100),V(6,-22,92),Looks)*K,FMath::Lerp(R0,V(8,20,140),Looks)*K);Q[RibPitch]=float(17*(1-Looks));Q[HeadPitch]=float(16-10*Looks);Q[HipY]=float(8*FMath::Sin(Time*.55)*(1-Looks));break;
    }
    case EDuty::Warm:
    {
        X.Own=Clay::Fleet::Cast(Surfer,A.Group*5+31,A.Group);auto& L=X.Own;Compete(L,Lycra[(A.Group+1)&3],100+NumberOf(77,A.Group));X.L=&X.Own;Limber(Q,A.Group+int(Time/9.),Time+A.Group*1.7);break;
    }
    case EDuty::Winner:
    {
        const int Who=A.Group==1?1:A.Group==0?3:0;X.Own=Clay::Fleet::Cast(Surfer,401+A.Group*9,A.Group);Compete(X.Own,Lycra[Who],100+NumberOf(1,Who));X.L=&X.Own;const double L0=X.Own.Tall,Up=Gently(.1,.6,Day.Cheer);
        Q=Act(Up>.5?EAct::Cheer:EAct::Wave,Time,I);const V Low0(26,0,104),High(10,0,196+4*FMath::Abs(FMath::Sin(Time*5)));const V At0=FMath::Lerp(Low0,High,Up)*L0;Clay::Fleet::Hands(Q,*X.L,At0+V(0,-11,0),At0+V(0,11,0));Q[Mirth]=1;Q[EyesHappy]=Up>.4?1.f:0.f;Q[Talking]=float(.7*Up);
        Prop(PropTrophy,X.Feet+FRotator(0,X.Yaw,0).RotateVector(At0+V(6,0,-6)),FRotator(0,X.Yaw,0),A.Group==1?1.15:.85,A.Group==1?0xffc53d:A.Group==0?0xd5dde1:0xdd9560);break;
    }
    case EDuty::Fire:
    {
        // One plays, the others sing along, clap, or just look into the fire.
        if(A.Group>=20)
        {
            const EAct Does=Pick({EAct::Dance,EAct::Clap,EAct::Sip,EAct::Dance,EAct::Laugh},I,Time,8.2);Q=Act(Does,Time,I);if(Does!=EAct::Sip){const double S0=FMath::Sin(Time*2.1*PI*.5);Q[HipY]+=float(3*S0);Q[HeadRoll]+=float(4*S0);}break;
        }
        const EAct Does=A.Group==0?EAct::Sit:Pick({EAct::SitChat,EAct::SitSip,EAct::Sit,EAct::SitChat},I,Time,7.5);Q=Act(Does,Time,I);Perch(Q,*X.L,A.High,Does);
        if(A.Group==0){CopyArms(Q,Act(EAct::Strum,Time,1));Q[Talking]=float(.35+.35*FMath::Sin(Time*3.1));Q[RibRoll]=float(4*FMath::Sin(Time*2.1*PI*.5));}
        else if(Pick({EAct::Clap,EAct::Idle,EAct::Clap,EAct::Idle,EAct::Idle},I*7+3,Time,9)==EAct::Clap){CopyArms(Q,Act(EAct::Clap,Time,I));Q[Mirth]=1;}
        Q[HipRoll]+=float(2.4*FMath::Sin(Time*2.1*PI*.25+A.Group));break;
    }
    case EDuty::Rider:
    {
        // Eight of them, four and four in turn. Colours belong to the place in the heat, the person changes every time.
        int Round=Day.Round;double T=Day.T;if((Round&1)!=(A.Group>>2)){if(T>HeatLong-12){++Round;T-=HeatLong;}else {--Round;T+=HeatLong;}}
        const int Who=A.Group&3;const FTransform Frame=Sea.Shore.Frame();auto Flat=[&](const V& W){const V L=Frame.InverseTransformPosition(V(W.X,W.Y,0));return P(L.X,L.Y);};const double GateYaw=Sea.Shore.Yaw+Day.Side*GateTurn;
        const V Gate=Day.Spots[SurfGate];const V Start0=Gate+FRotator(0,GateYaw,0).RotateVector(V(78,(Who-1.5)*96,0)),Way0=Frame.InverseTransformVectorNoScale(FRotator(0,GateYaw,0).RotateVector(V(-1,0,0)));
        const FSwim S0=SwimAt(T,Round,Who,Day.Side,Flat(Day.Spots[SurfDoor]),Flat(Start0),P(Way0.X,Way0.Y));auto* Boards=Rows.FindRef(FName(TEXT("HeatBoard"),Who+1)).Get();auto Lay=[&](const FTransform& B){if(Boards&&Boards->GetInstanceCount()>(A.Group>>2))Boards->UpdateInstanceTransform(A.Group>>2,B,true,true,true);};const FTransform NoBoard(FQuat::Identity,Gate,V::ZeroVector);
        if(S0.Does==GoneSurfing||!Day.On){Lay(NoBoard);return false;}
        X.Own=Clay::Fleet::Cast(Surfer,Round*4+Who+60,Who);Compete(X.Own,Lycra[Who],100+NumberOf(Round,Who));X.L=&X.Own;const double Tall=X.Own.Tall;X.Own[ESlot::Thing]=Lycra[Who];
        const double Water=Scene()->WaterHeight;const V Way=Frame.TransformVectorNoScale(V(S0.Way.X,S0.Way.Y,0)).GetSafeNormal2D();V Spot=Frame.TransformPosition(V(S0.At.X,S0.At.Y,0));X.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X));
        const double Soil=Clay::Roads::Relief(0).At(P(Spot.X,Spot.Y)/Unit);
        if(S0.Does==WalksDown||S0.Does==WalksUp||S0.Does==Runs||S0.Does==Waits)
        {
            Spot.Z=FMath::Max(Soil,Water-38);X.Feet=Spot;const double Pace=S0.Pace/Tall;if(S0.Does==Waits){Q=Act(S0.Since<1.6?EAct::Stretch:EAct::Idle,Time,I);if(S0.Since>1.6){Q[HipZ]=-9;Q[RibPitch]=17;Q[HipPitch]=6;FootAt(Q,-1,11,2);FootAt(Q,1,-13,3,6,22);Q[HeadPitch]=-12;}}else Q=Walk(S0.Since*S0.Pace/Tall/StrideAt(Pace,X.L->Legs).Length+Who*.21,Pace,S0.Does==Runs?.3:0);
            if(S0.Does==WalksDown)X.Whole=Gently(0,.5,S0.Since);
            CarryBoard(Q);if(S0.Does==WalksUp&&Ending(Round,Who)!=EndFall&&S0.Since<3.4&&S0.At.X<200){HandAt(Q,-1,V(6,-30,146+4*FMath::Sin(Time*9)),20);Q[Mirth]=1;Q[Talking]=.7f;}
            Lay(NoBoard);if(S0.Does==Runs&&Soil<Water&&FMath::Frac(Time*5)<.3)Tell(Spot+V(0,0,30),NewsPuff);break;
        }
        // On the water: the board first, then whoever is on it.
        const double Bob=FMath::Sin(Time*1.4+Who*1.9);V Deck=V(Spot.X,Spot.Y,Water+7+Bob*3),Nose=Way,Belly=V::UpVector;const auto Set=SetAt(Day.T);
        if(S0.Does==Rides)
        {
            const double U=S0.U;const int End=Ending(Round,Who);Clay::FBreaker W;Shape(W,FMath::Min(U,WaveOut),Day.Side,Time);const auto C0=CrestAt(U,Day.Side);const V Fore=Frame.TransformVectorNoScale(V(C0.Fore.X,C0.Fore.Y,0));const FTransform Sheet(Fore.Rotation(),V(Spot.X,Spot.Y,Water+2),V(WaveSize));
            const double H0=FaceAt(U),Climb=(FaceAt(U+.05)-FaceAt(U-.05))/.1;V Out,Rise;const V Mid=W.Face(0,H0,&Out,&Rise);const V Up0=Sheet.TransformVectorNoScale(W.Local(Rise)*.01),Out0=Sheet.TransformVectorNoScale(W.Local(Out)*.01).GetSafeNormal();
            Deck=Sheet.TransformPosition(W.Local(Mid))+Out0*5;const V Speed=Way*C0.Pace+Fore*70+Up0*Climb*W.Tall*100*WaveSize*1.3;Nose=Speed.GetSafeNormal();Belly=FMath::Lerp(Out0,V::UpVector,.35).GetSafeNormal();
            const int Lead=Day.Side>0?-1:1;const double Fold=FMath::Clamp(.35+.5*(1-H0)-.2*Climb,.1,1.);double Air=0,Spin=0;
            if(End==EndAir&&U>6.4&&U<7.5){const double J=(U-6.4)/1.1;Air=175*4*J*(1-J)*.9;Spin=360*Gently(.05,.95,J);}
            Deck.Z+=Air;Nose=FRotator(0,Spin*Day.Side,0).RotateVector(FMath::Lerp(Nose,Way,Air>0?.7:0.)).GetSafeNormal();if(Air>0)Belly=V::UpVector;
            if(End==EndFall&&U>6.45)
            {
                // Over the handlebars: the board shoots up, a hand, a head, a wave to the beach.
                const double J=U-6.45;const V Down0=V(Deck.X,Deck.Y,Water)+Fore*60*J;const FQuat Tumble=FQuat(V::CrossProduct(V::UpVector,Way),J*4.6);const double Fly=150*FMath::Sin(PI*FMath::Clamp(J/1.15,0.,1.));
                Lay(FTransform(FRotationMatrix::MakeFromZX(Tumble.RotateVector(Way),-Tumble.RotateVector(V::UpVector)).ToQuat(),Down0+Way*60+V(0,0,Fly+6)));Q=Act(EAct::Cheer,Time*1.6,I);Q[Mirth]=-.4f;Q[Talking]=.8f;Q[BrowUp]=1;for(int S:{-1,1}){Q.J[S<0?FootLX:FootRX]=float(22*FMath::Sin(J*17+S));Q.J[S<0?FootLZ:FootRZ]=16;}
                if(J<.9){const FQuat Over=FQuat(V::CrossProduct(V::UpVector,Fore),J*4.4)*FRotator(0,X.Yaw,0).Quaternion();X.Root=FTransform(Over,Down0+Fore*70*J+V(0,0,40+110*FMath::Sin(PI*FMath::Min(1.,J/.8))-190*J*J));}
                else X.Root=FTransform(FRotator(0,X.Yaw,0),Down0+Fore*70+V(0,0,-128*Tall*FMath::Lerp(1.5,1.,Gently(.9,1.3,J))));X.Lies=true;break;
            }
            Q=SurfStance(Lead,Fold,Time);if(U<.55){const double Push=1-Gently(.12,.55,U);Q[RibPitch]+=float(30*Push);Q[HipZ]-=float(12*Push);for(int S:{-1,1})HandAt(Q,S,FMath::Lerp(V(6,S*56,100),V(34,S*17,40),Push),12);}
            if(Air>0){HandAt(Q,-Lead,V(30,-Lead*10,44),16);HandAt(Q,Lead,V(-2,Lead*50,146),20);Q[RibPitch]+=12;}
            if((End==EndStyle&&U>6.8)||(End==EndAir&&U>7.6)){for(int S:{-1,1})HandAt(Q,S,V(6,S*32,146+4*FMath::Sin(Time*9)),22);Q[Mirth]=1;Q[EyesHappy]=1;Q[Talking]=.8f;}
            const V Axis=Nose*Lead;V Head=FMath::Lerp(Belly,V::UpVector,.5);Head=(Head-Axis*V::DotProduct(Head,Axis)).GetSafeNormal();X.Root=FTransform(FRotationMatrix::MakeFromYZ(Axis,Head).ToQuat(),Deck+Belly*4);X.Lies=true;
        }
        else
        {
            // A wave that passes underneath lifts them.
            if(Set.Nth>=0&&Day.Round==Round)
            {
                Clay::FBreaker W;Shape(W,Set.U,Day.Side,Time);const auto C0=CrestAt(Set.U,Day.Side);const P D=S0.At-C0.At;const double L=P::DotProduct(D,C0.Down)*.01/WaveSize,T0=P::DotProduct(D,C0.Fore)*.01/WaveSize;
                if(L>-28&&L<46&&T0>-9&&T0<10){V N;const double Z=W.Water(L,T0,&N);Deck.Z+=Z*100*WaveSize;const FTransform Sheet(Frame.TransformVectorNoScale(V(C0.Fore.X,C0.Fore.Y,0)).Rotation(),V::ZeroVector);Belly=FMath::Lerp(Sheet.TransformVectorNoScale(W.Local(N)*.01).GetSafeNormal(),V::UpVector,.35).GetSafeNormal();}
            }
            Nose=(Nose-Belly*V::DotProduct(Nose,Belly)).GetSafeNormal();
            if(S0.Does==Floats0)
            {
                Q=Act(EAct::Sit,Time,I);Perch(Q,*X.L,44,EAct::Sit);Q[KneesOut]=34;FootAt(Q,-1,12,16,0,20,10);FootAt(Q,1,12,16,0,20,10);for(int S:{-1,1})HandAt(Q,S,V(22,S*17,76),12);Q[HeadYaw]=float(50*FMath::Sin(Time*.5+Who));
                if(Day.Cheer>.7){for(int S:{-1,1})HandAt(Q,S,V(8,S*30,140+4*FMath::Sin(Time*8+I)),22);Q[Mirth]=1;}X.Root=FTransform(FRotationMatrix::MakeFromXZ(Nose,Belly).ToQuat(),Deck-Belly*42-Nose*20);
            }
            else {PaddlePose(Q,Time+Who,S0.Does==PaddlesIn?.6:1.);X.Root=FTransform(FRotationMatrix::MakeFromZX(Nose,-Belly).ToQuat(),Deck+Belly*16-Nose*92*Tall);if(FMath::Frac(Time*1.02+Who*.3)<.02)Tell(Deck+Nose*60,NewsPuff);}
            X.Lies=true;
        }
        Lay(FTransform(FRotationMatrix::MakeFromZX(Nose,-Belly).ToQuat(),Deck));X.Feet=X.Root.GetLocation();break;
    }
    default:return false;
    }
    return true;
}
