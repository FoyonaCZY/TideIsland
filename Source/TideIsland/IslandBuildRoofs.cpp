#include "IslandBuildProps.h"

namespace Tide::Clay::Kit
{
// ---------------------------------------------------------------- roofs and shade

void Slope(FSite& S,V A,V B,V Rise,C Paint)
{
    Batch& M=S.M;if(S.Stage<2)return;
    const double Len=(B-A).Size(),Run=Rise.Size();const V Dir=(B-A)/Len,Up=Rise.GetSafeNormal(),N=V::CrossProduct(Dir,Up).GetSafeNormal();
    if(S.Stage==2)
    {
        const FSkin Metal0(M,ESurf::Metal);const int Count=FMath::Max(3,int(Len/62));
        for(int I=0;I<=Count;++I){const V Q=A+Dir*(Len*I/Count)-N*9;Rod(M,Q,Q+Rise,4,Steel,4);}
        for(double T:{.15,.5,.85})Rod(M,A+Rise*T-N*4,B+Rise*T-N*4,3,Steel,4);
        return;
    }
    const FSkin Steel0(M,ESurf::Plastic,0,Up);const int Cols=FMath::Max(4,FMath::RoundToInt(Len/24.));const double Step=Len/Cols;
    // Long slopes are two lengths of sheet, the upper one laps over the lower. Now and then a sheet lets the light through.
    const bool Lapped=Run>118;
    for(int Col=0;Col<Cols;++Col)
    {
        const bool Clear0=Cols>14&&Run>100&&!S.Homely&&Noise(Col/2,17,S.Seed)<.13&&Col>1&&Col<Cols-2;const C K=Clear0?C(0xe6f2f4):Vary(Paint,Col/4,1,S.Seed,.025);
        // Sheds have trapezoid sheet, houses standing seams with flat pans between them.
        const double Off[4]={0,S.Homely?.03:.16,S.Homely?.11:.5,S.Homely?.14:.66};constexpr double High[4]={.8,5,5,.8},Turn[4]={-.8,-.35,.35,.8};
        for(int Part=0;Part<(Lapped&&!S.Homely?2:1);++Part)
        {
            const double T0=Part?.5:0,T1=Lapped&&!S.Homely&&!Part?.53:1,Over=Part?1.2:0;const int I=M.Pos.Num();const C Tint=Part?Shade(K,1.015):K;
            for(int Row=0;Row<2;++Row)for(int Q=0;Q<5;++Q)
            {
                const bool Edge=Q==4;const double U=Edge?1:Off[Q];
                M.Vertex(A+Dir*(Col+U)*Step+Rise*(Row?T1:T0)+N*((Edge?.8:High[Q])+Over),(N+Dir*(Edge?0:Turn[Q])).GetSafeNormal(),Shade(Tint,(Q==1||Q==2?1.03:.92)*(Part&&!Row?.9:1.)));
            }
            for(int Q=0;Q<4;++Q){M.TriangleIndex(I+Q,I+Q+1,I+Q+6);M.TriangleIndex(I+Q,I+Q+6,I+Q+5);}
            // A screw with its washer on every rib, above the purlins.
            if(M.Detail&&!S.Homely)for(double T:{Part?.56:.05,Lapped&&!Part?.27:.95}){const V Q=A+Dir*(Col+.34)*Step+Rise*T+N*(5.4+Over);Face(M,Q-Dir*1.3-Up*1.3,Q+Dir*1.3-Up*1.3,Q+Dir*1.3+Up*1.3,Q-Dir*1.3+Up*1.3,Shade(Paint,.6));}
        }
    }
    Face(M,B-N*4,A-N*4,A+Rise-N*4,B+Rise-N*4,0x8b979d,0x8b979d,0x6a757b,0x6a757b);     // underside
    if(M.SeasonId==3)
    {
        const FSkin Cold(M,ESurf::Paint);constexpr int NU=10,NT=4;const int I=M.Pos.Num();
        for(int Row=0;Row<=NT;++Row)for(int Q=0;Q<=NU;++Q)
        {
            const bool Rim=Row==0||Q==0||Q==NU;const double T=FMath::Lerp(.05+.16*Noise(Q,2,S.Seed+11),1.,double(Row)/NT);
            M.Vertex(A+Dir*FMath::Lerp(3.,Len-3.,double(Q)/NU)+Rise*T+N*(Rim?1.5:9.+Noise(Q,Row,S.Seed+13)*3.),Row==0?(N-Up*.7).GetSafeNormal():N,Rim?0xd9e5ec:Snow);
        }
        for(int Row=0;Row<NT;++Row)for(int Q=0;Q<NU;++Q){const int J=I+Row*(NU+1)+Q;M.TriangleIndex(J,J+1,J+NU+2);M.TriangleIndex(J,J+NU+2,J+NU+1);}
    }
}
// An open half-round channel under an eaves line that runs left to right as seen from outside, on brackets.
void Gutter(Batch& M,V A,V B,C K)
{
    const FSkin Metal0(M,ESurf::Plastic);const V U=(B-A).GetSafeNormal();const FFace F{A,U,V::CrossProduct(U,V::UpVector)};const double Len=(B-A).Size();
    Moulding(M,F,0,Len,{P(0,-5.4),P(6.6,-5.4)},Shade(K,.52),false);Moulding(M,F,0,Len,{P(6.4,-5.4),P(7.2,.8),P(9.6,.8),P(9.6,-4.4),P(6.8,-8.4),P(0,-8.4)},K,false);
    for(double E:{0.,Len-1.4})Moulding(M,F,E,E+1.4,{P(0,.2),P(9.8,.2),P(9.8,-4.6),P(6.9,-8.8),P(0,-8.8)},Shade(K,.93));
    const int N=FMath::Max(2,FMath::RoundToInt(Len/62));for(int I=0;I<=N;++I){const double Q=FMath::Lerp(5.,Len-7.,double(I)/N);Moulding(M,F,Q,Q+2,{P(-.4,1.4),P(10.4,1.4),P(10.4,-5),P(7.2,-9.2),P(-.4,-9.2)},Shade(K,.8));}
}
// The onion of blades that the wind turns on the ridge of a shed.
void TurbineVent(Batch& M,V At,double Size)
{
    const FSpot Spot(M,At,0,Size);const FSkin Metal0(M,ESurf::Metal);Lathe(M,V::ZeroVector,{{13,-9,Steel},{9,0,Alu},{9,7,Alu},{11,7,Steel},{11,9,Steel},{6,9,Shade(Steel,.6)}},12);
    M.Oval(V(0,0,18),V(9.4,9.4,8.6),0x6c787f,10,5);for(int I=0;I<10;++I){const double A=I*PI/5;const V D=Rad(A+.34),E=Rad(A);Face(M,E*8.8+V(0,0,10),D*13+V(0,0,15),D*12.6+V(0,0,22),E*6.4+V(0,0,26),Alu);Face(M,E*6.4+V(0,0,26),D*12.6+V(0,0,22),D*13+V(0,0,15),E*8.8+V(0,0,10),Shade(Alu,.7));}
    Lathe(M,V(0,0,25),{{8,0,Alu},{7,2,0xe0e7ea},{0,3.4,0xe0e7ea}},10);
}
void SheetRoof(FSite& S,V At,double Wide,double Deep,double Rise,C Paint,C Edge,double Yaw)
{
    if(S.Stage<2)return;
    Batch& M=S.M;const FSpot Spot(M,At,Yaw);const double X=Deep*.5,Y=Wide*.5;
    Slope(S,V(-X,Y,0),V(-X,-Y,0),V(X,0,Rise),Paint);Slope(S,V(X,-Y,0),V(X,Y,0),V(-X,0,Rise),Paint);
    if(!S.Done())return;
    const double Lean=Rise/FMath::Max(1.,X);
    {
        // Folded cap over the ridge: two flaps with a hem, a rib down the middle, joints where the lengths overlap.
        const FSkin Metal0(M,ESurf::Plastic);const C Cap=Shade(Paint,.94);
        for(double E:{-1.,1.}){const FFace F{V(0,E*Y,Rise+5.6),V(0,-E,0),V(-E,0,0)};Moulding(M,F,0,Wide,{P(0,1.6),P(2.4,1.2),P(3,-.2-Lean*3),P(16,-1-Lean*16),P(17.4,-1.2-Lean*17.4),P(17.4,-4.2-Lean*17.4)},Cap,false);for(double Q=70;Q<Wide-20;Q+=92)Moulding(M,F,Q,Q+5,{P(0,2.4),P(3,1),P(16.4,-.4-Lean*16.4),P(18.2,-1-Lean*18.2),P(18.2,-4.6-Lean*18.2)},Shade(Cap,.88),false);}
        for(double SX:{-1.,1.})for(double SY:{-1.,1.})
        {
            // Barge boards with a drip on top.
            const V Barge[2]={V(SX*(X+1),SY*Y,-5),V(0,SY*Y,Rise-3)};Sweep(M,MakeArrayView(Barge,2),6,14,Edge,Edge);const V Drip[2]={V(SX*(X+1),SY*(Y+.6),8.4),V(0,SY*(Y+.6),Rise+10.6)};Sweep(M,MakeArrayView(Drip,2),10,2.2,Shade(Edge,.9),Shade(Edge,1.05));
        }
    }
    Gutter(M,V(-X-1,Y-2,-1),V(-X-1,-Y+2,-1),Edge);Gutter(M,V(X+1,-Y+2,-1),V(X+1,Y-2,-1),Edge);
    if(At.Z>70){const FSkin Metal0(M,ESurf::Plastic);const double E=S.Side*(Y-14);Lathe(M,V(X+5,E,-12),{{3,-4,Shade(Edge,.9)},{5.6,3,Edge},{5.6,5,Edge}},8);Pipe(M,{V(X+5,E,-12),V(X+5,E,-20),V(X-9,E,-32),V(X-9,E,-At.Z+14),V(X-3,E,-At.Z+6)},3,Edge,6);for(double Q:{.3,.72})Lathe(M,V(X-9,E,-32-(At.Z-46)*Q),{{3,0,Shade(Edge,.8)},{4.3,.6,Shade(Edge,.8)},{4.3,4,Shade(Edge,.8)},{3,4.6,Shade(Edge,.8)}},8);}
    if(Wide>170)for(int I=0;I<(Wide>420?2:1);++I)TurbineVent(M,V(0,S.Side*Wide*(I?.26:-.2),Rise+8),Deep>170?1.15:.95);
}
// ---- flat roofs. The player looks at them more than at anything else.
static void RoofDrain(Batch& M,V At)
{
    {const FSkin Lead(M,ESurf::Paint);Lathe(M,At,{{17,.2,0x9aa3a6},{15,.9,0x848e92},{10,.5,0x5b656a},{0,.4,0x3d464b}},14);}
    const FSkin Iron(M,ESurf::Plastic);Lathe(M,At,{{9,.4,Ink},{9,2,Ink},{7.6,2.2,Ink}},12);for(int I=0;I<6;++I){const V D=Rad(I*PI/3.);Pipe(M,{At+D*8.4+V(0,0,1.4),At+D*7.4+V(0,0,5),At+D*3.6+V(0,0,7.4),At+V(0,0,7.8)},.8,0x56626a,3);}Lathe(M,At+V(0,0,7),{{2.6,0,0x56626a},{0,1.6,0x56626a}},7);
}
void Parapet(FSite& S,V Lo,V Hi,double Rim,C Wall,C Cap,C Floor,double Round)
{
    Batch& M=S.M;if(S.Stage<2)return;const double Z=Hi.Z-Rim,W=Hi.X-Lo.X,D=Hi.Y-Lo.Y;const bool Bare=!S.Done()||FMath::Min(W,D)<70;
    // Three coverings: welded sheet, sheet with gravel along the edge, and gravel all over with a path of slabs. Under a low rim lies a terrace.
    const double Luck=Noise(int(Lo.X*3+Hi.Y),int(Z),S.Seed+41);const int Cover=Bare||Rim<8?0:Luck<.42?1:Luck<.72?2:3;const C Stones=Mix(Floor,0xb6ab98,.60);
    {
        const FSkin Top(M,Cover==3?ESurf::Stone:Rim<8?ESurf::Concrete:ESurf::Paint);const int NX=FMath::Max(2,int(W/95)),NY=FMath::Max(2,int(D/95));
        for(int I=0;I<NX;++I)for(int J=0;J<NY;++J)
        {
            const double X0=FMath::Lerp(Lo.X+3,Hi.X-3,double(I)/NX),X1=FMath::Lerp(Lo.X+3,Hi.X-3,double(I+1)/NX),Y0=FMath::Lerp(Lo.Y+3,Hi.Y-3,double(J)/NY),Y1=FMath::Lerp(Lo.Y+3,Hi.Y-3,double(J+1)/NY);
            Face(M,V(X0,Y0,Z),V(X1,Y0,Z),V(X1,Y1,Z),V(X0,Y1,Z),Vary(Cover==3?Stones:!Bare&&Rim<8?Shade(Floor,.76):Floor,I,J,S.Seed,.02));
        }
    }
    if(!S.Done())return;
    if(!Bare&&Rim<8)                                            // a roof one can walk on: slabs, each with its joint, now and then one of another batch
    {
        const FSkin Slab0(M,ESurf::Concrete);const int NX=FMath::Max(1,int((W-20)/46)),NY=FMath::Max(1,int((D-20)/46));if(NX*NY<220)for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){const double X0=FMath::Lerp(Lo.X+10,Hi.X-10,double(I)/NX),X1=FMath::Lerp(Lo.X+10,Hi.X-10,double(I+1)/NX),Y0=FMath::Lerp(Lo.Y+10,Hi.Y-10,double(J)/NY),Y1=FMath::Lerp(Lo.Y+10,Hi.Y-10,double(J+1)/NY);Face(M,V(X0+.9,Y0+.9,Z+.4),V(X1-.9,Y0+.9,Z+.4),V(X1-.9,Y1-.9,Z+.4),V(X0+.9,Y1-.9,Z+.4),Vary(Shade(Floor,(I*5+J*3)%7==0?1.05:1.1),I,J,S.Seed+3,.035));}
    }
    {const FSkin Coat(M,ESurf::Paint);Loop(M,V(Lo.X,Lo.Y,Z-1),V(Hi.X,Hi.Y,Hi.Z),Round,-3,10,Shade(Wall,.96),Wall);}
    {
        // Coping: folded metal with a fall to the inside, a hem that throws the water clear of the wall, and a cover strip over every joint.
        const FSkin Metal0(M,ESurf::Plastic);Band(M,V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,0),Round,{P(-13.4,-3.5),P(-13.4,2.6),P(-12.4,3.6),P(3.6,5.2),P(4.6,4.2),P(4.6,-2.4),P(3.6,-3.4),P(-1,-3.4)},Cap);
        const C Strap=Shade(Cap,.86);
        for(int Dir=0;Dir<4;++Dir)
        {
            double Len;const FFace F=SideOf(V(Lo.X,Lo.Y,Hi.Z),Hi,Dir,&Len);const int N=FMath::Max(1,FMath::RoundToInt(Len/104.));
            for(int I=0;I<N;++I){const double A=Len*(I+.5)/N;Moulding(M,F,A-2.6,A+2.6,{P(-13.9,-1),P(-13.8,3.),P(-12.4,4.2),P(3.8,5.8),P(5.2,4.4),P(5.2,-2.7)},Strap);}
        }
    }
    if(S.Trace&&S.Place.Online){const FSkin Shine(M,ESurf::Glow);Loop(M,V(Lo.X,Lo.Y,Hi.Z-7),V(Hi.X,Hi.Y,Hi.Z-3.6),Round,2,1,S.Trace,S.Trace);}
    if(Cover)
    {
        const FSkin Sheet0(M,ESurf::Paint);const double X0=Lo.X+10,X1=Hi.X-10,Y0=Lo.Y+10,Y1=Hi.Y-10;
        // The sheet is dressed up the wall over a fillet and held there by a bar.
        Band(M,V(Lo.X,Lo.Y,Z),V(Hi.X,Hi.Y,0),Round,{P(-17,.3),P(-10.4,6.5),P(-10.4,FMath::Max(7.,Rim*.58))},Shade(Floor,.93));
        if(Rim>13){const FSkin Metal0(M,ESurf::Metal);Band(M,V(Lo.X,Lo.Y,Z+Rim*.58),V(Hi.X,Hi.Y,0),Round,{P(-10.2,-1.2),P(-11.4,-1),P(-11.4,.8),P(-10.2,1)},Alu);}
        const bool Along=W>=D;const double L0=(Along?X0:Y0)+7,L1=(Along?X1:Y1)-7,S0=(Along?Y0:X0)+7,S1=(Along?Y1:X1)-7;auto On=[&](double L,double T,double Up=.2){return Along?V(L,T,Z+Up):V(T,L,Z+Up);};
        const double Edge=Cover==2?24:0;
        if(Cover<3)
        {
            const int N=FMath::Clamp(FMath::RoundToInt((S1-S0)/62.),2,14);const C Seam=Shade(Floor,1.045);
            for(int I=1;I<N;++I){const double T=FMath::Lerp(S0+Edge,S1-Edge,double(I)/N);Lap(M,On(L0+Edge,T),On(L1-Edge,T),7,.9,Seam);}
            for(int I=0;I<N;++I){const double T0=FMath::Lerp(S0+Edge,S1-Edge,double(I)/N),T1=FMath::Lerp(S0+Edge,S1-Edge,double(I+1)/N),L=FMath::Lerp(L0+Edge+20,L1-Edge-20,.12+.76*Noise(I,5,S.Seed+int(Z)));Lap(M,On(L,T0),On(L,T1),6,.8,Shade(Seam,.985));}
        }
        if(Cover==2)
        {
            // Gravel margin behind a metal strip.
            const FSkin Loose(M,ESurf::Stone);for(int E:{0,1})
            {
                const double T=E?S1-Edge*.5-3:S0+Edge*.5-3+6;Lap(M,On(L0-2,T),On(L1+2,T),Edge+6,1.6,Stones);const double L=E?L1-Edge*.5+3:L0+Edge*.5-3;Lap(M,On(L,S0+Edge),On(L,S1-Edge),Edge+6,1.5,Shade(Stones,.99));
            }
            const FSkin Metal0(M,ESurf::Metal);for(int E:{0,1}){const double T=E?S1-Edge-3:S0+Edge+3,L=E?L1-Edge-1:L0+Edge+1;Lap(M,On(L0+Edge,T),On(L1-Edge,T),2,3.4,Alu);Lap(M,On(L,S0+Edge+3),On(L,S1-Edge-3),2,3.4,Alu);}
        }
        if(Cover>=2&&M.Detail)
        {
            // A few stones are big enough to be seen one by one.
            const FSkin Loose(M,ESurf::Stone);const int N=FMath::Min(70,int((Cover==3?W*D/900.:(W+D)/9.)));
            for(int I=0;I<N;++I){const double A=Noise(I,1,S.Seed+int(Z)),B=Noise(I,2,S.Seed+int(Z)),E=Edge*B;const V Q=Cover==3?On(FMath::Lerp(L0,L1,A),FMath::Lerp(S0,S1,B),.6):I%4<2?On(FMath::Lerp(L0,L1,A),I%2?S0+E:S1-E,1.8):On(I%2?L0+E:L1-E,FMath::Lerp(S0,S1,A),1.8);Spark(M,Q,1.7+Noise(I,3,S.Seed)*1.5,Vary(Stones,I,4,S.Seed,.26));}
        }
        if(Cover==3)
        {
            const FSkin Slab0(M,ESurf::Concrete);const double T=FMath::Lerp(S0,S1,.5+.18*(Luck>.86?1:-1));const int N=FMath::Clamp(int((L1-L0-14)/37),2,16);
            for(int I=0;I<N;++I)Soft(M,On(L0+7+(L1-L0-14)*(I+.5)/N,T,1.6),V(33,33,4),Vary(Paving,I,2,S.Seed,.035),FRotator::ZeroRotator,1);
        }
        RoofDrain(M,V(Hi.X-32-(Cover==2?10:0),S.Side>0?Lo.Y+34:Hi.Y-34,Z+(Cover==2?0:.4)));
    }
    if(M.SeasonId==3){const FSkin Cold(M,ESurf::Paint);RoundBox(M,V(Lo.X+13,Lo.Y+13,Z-1),V(Hi.X-13,Hi.Y-13,Z+7),12,4,0xdbe6ec,Snow);}
}
void Canopy(FSite& S,V Lo,V Hi,C Edge,C Top,double Round,C Led)
{
    if(!S.Done())return;Batch& M=S.M;const double High=Hi.Z-Lo.Z,W=Hi.X-Lo.X,D=Hi.Y-Lo.Y;
    {const FSkin Coat(M,ESurf::Plastic);RoundBox(M,Lo,Hi,Round,1.6,Edge,Top);}
    if(FMath::Min(W,D)>30&&M.SeasonId!=3)
    {
        // The sheet on top lies in a tray: raised rim, darker field, a joint across, and a spout where the water goes.
        const FSkin Coat(M,ESurf::Plastic);Band(M,V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,0),Round,{P(-6,.2),P(-5.2,2.6),P(-1.2,2.6),P(.7,1.2),P(.7,-FMath::Min(3.,High*.4)),P(-.2,-FMath::Min(3.,High*.4)-.6)},Shade(Top,1.02));
        {const FSkin Sheet0(M,ESurf::Paint);const double In=6+Round*.25;Face(M,V(Lo.X+In,Lo.Y+In,Hi.Z+.35),V(Hi.X-In,Lo.Y+In,Hi.Z+.35),V(Hi.X-In,Hi.Y-In,Hi.Z+.35),V(Lo.X+In,Hi.Y-In,Hi.Z+.35),Shade(Mix(Top,0xaab4b8,.34),.97));const int N=FMath::Max(1,int(FMath::Max(W,D)/78));for(int I=1;I<=N;++I){const double T=double(I)/(N+1);if(D>=W)Lap(M,V(Lo.X+In,FMath::Lerp(Lo.Y,Hi.Y,T),Hi.Z+.3),V(Hi.X-In,FMath::Lerp(Lo.Y,Hi.Y,T),Hi.Z+.3),4.4,.8,Top);else Lap(M,V(FMath::Lerp(Lo.X,Hi.X,T),Lo.Y+In,Hi.Z+.3),V(FMath::Lerp(Lo.X,Hi.X,T),Hi.Y-In,Hi.Z+.3),4.4,.8,Top);}}
        if(High>9)Band(M,V(Lo.X,Lo.Y,Lo.Z+High*.36),V(Hi.X,Hi.Y,0),Round,{P(.3,1.3),P(.3,0)},Shade(Edge,.6));
        const double Q=S.Side>0?Lo.Y+Round+5:Hi.Y-Round-5;Rod(M,V(Lo.X+2,Q,Hi.Z-High*.45),V(Lo.X-5,Q,Hi.Z-High*.45-1.4),1.7,Steel,6);
    }
    if(Led){const FSkin Shine(M,ESurf::Glow);Loop(M,V(Lo.X,Lo.Y,Lo.Z-3),V(Hi.X,Hi.Y,Lo.Z+.5),Round,-4,9,Led,Led);}
    if(M.SeasonId==3){const FSkin Cold(M,ESurf::Paint);RoundBox(M,V(Lo.X+5,Lo.Y+5,Hi.Z-1),V(Hi.X-5,Hi.Y-5,Hi.Z+6),Round,4,0xdbe6ec,Snow);}
}
void FlatTop(FSite& S,V Lo,V Hi,double Round,C Top,int Gear)
{
    Batch& M=S.M;if(!S.Done())return;const double W=Hi.X-Lo.X,D=Hi.Y-Lo.Y,Z=Hi.Z;const bool Big=FMath::Min(W,D)>90;
    {const FSkin Metal0(M,ESurf::Plastic);Band(M,V(Lo.X,Lo.Y,Z),V(Hi.X,Hi.Y,0),Round,{P(-11,.1),P(-9.4,4),P(-1.6,4),P(1,2.4),P(1,-2.6),P(-.2,-3.4)},Shade(Top,1.03));}
    if(M.SeasonId==3){const FSkin Cold(M,ESurf::Paint);RoundBox(M,V(Lo.X+8,Lo.Y+8,Z-1),V(Hi.X-8,Hi.Y-8,Z+6),Round,4,0xdbe6ec,Snow);return;}
    // The covering is a shade darker than its edge and laid in widths, every weld a flat seam.
    const FSkin Sheet0(M,ESurf::Paint);const double In=11+Round*.29;const C Low=Mix(Shade(Top,.94),0xa7b2b6,.36);const bool Along=D>=W;const double L0=(Along?Lo.Y:Lo.X)+In,L1=(Along?Hi.Y:Hi.X)-In,O0=(Along?Lo.X:Lo.Y)+In,O1=(Along?Hi.X:Hi.Y)-In;const int N=FMath::Max(1,FMath::RoundToInt((L1-L0)/88));
    auto At=[&](double L,double O,double Up){return Along?V(O,L,Z+Up):V(L,O,Z+Up);};
    for(int I=0;I<N;++I)
    {
        const double A=FMath::Lerp(L0,L1,double(I)/N),B=FMath::Lerp(L0,L1,double(I+1)/N);const C K=Vary(Low,I,2,S.Seed,.022);if(Along)Face(M,At(A,O0,.35),At(A,O1,.35),At(B,O1,.35),At(B,O0,.35),K);else Face(M,At(A,O0,.35),At(B,O0,.35),At(B,O1,.35),At(A,O1,.35),K);
        if(I)Lap(M,At(A,O0,.3),At(A,O1,.3),6,.9,Shade(Low,1.07));if(Big){const double T=I%2?.36:.64;Lap(M,At(A+3,FMath::Lerp(O0,O1,T),.3),At(B-3,FMath::Lerp(O0,O1,T),.3),5,.8,Shade(Low,1.05));}
    }
    if(!Big)return;RoofDrain(M,V(Hi.X-In-14,S.Side>0?Lo.Y+In+16:Hi.Y-In-16,Z+.4));
    if(Gear>0)VentStack(M,V(Hi.X-In-20,S.Side>0?Hi.Y-In-40:Lo.Y+In+40,Z+.3),2,S.Seed);if(Gear>1)RoofHatch(M,V(Hi.X-In-44,(Lo.Y+Hi.Y)*.5,Z+.3),S.Side>0?0:90);
}
void Awning(FSite& S,V A,V B,double Out,double Drop,C K,C K2,int Stripes)
{
    // A-B is the wall line, left to right from outside.
    if(!S.Done())return;Batch& M=S.M;++M.Shades;
    const V Dir=(B-A).GetSafeNormal(),N=V::CrossProduct(Dir,V::UpVector);const double Len=(B-A).Size();const FSkin Cloth0(M,ESurf::Cloth);const FFace F{A,Dir,N};
    {
        // Cassette on the wall: the cloth comes out of it.
        const FSkin Shell(M,ESurf::Plastic);Moulding(M,F,-3,Len+3,{P(-1,9.4),P(7,8.6),P(9.4,6),P(9.4,2.4),P(7.4,.6),P(-1,-3)},White);for(double E:{-4.6,Len+3.})Moulding(M,F,E,E+1.6,{P(-1,10),P(7.4,9.2),P(10,6.4),P(10,2),P(7.8,-.2),P(-1,-3.6)},Pale);
    }
    if(M.Furled)
    {
        // Wound up under its rail, arms folded, two straps around it.
        const V Low=A+N*13-V(0,0,9);for(int I=0;I<Stripes;++I)Rod(M,Low+Dir*(Len*I/Stripes),Low+Dir*(Len*(I+1)/Stripes),8.4,I%2?K2:K,10);
        for(int I=0;I<Stripes;++I){const V P0=Low+Dir*(Len*I/Stripes)+N*8.2,P1=Low+Dir*(Len*(I+1)/Stripes)+N*8.2;Flap(M,P0,P1,P1-V(0,0,13),P0-V(0,0,13),I%2?K2:K,.02,.1);}
        const FSkin Iron(M,ESurf::Metal);Rod(M,A+N*7+V(0,0,3),B+N*7+V(0,0,3),5.6,Alu,6);
        for(double U:{Len*.04,Len*.96}){Rod(M,Low+Dir*U-N*2,A+Dir*U+N*3-V(0,0,Drop+24),2.2,Steel,4);Rod(M,A+Dir*U+N*3-V(0,0,Drop+24),Low+Dir*(U<Len*.5?U+30:U-30)-V(0,0,6),2.,Steel,4);}
        for(double U:{Len*.2,Len*.8})Rod(M,Low+Dir*(U-2.5),Low+Dir*(U+2.5),9.6,Ink,10);
        return;
    }
    auto At=[&](double U,double T){return A+Dir*U+N*Out*T-V(0,0,Drop*(T*.75+.25*T*T));};const bool Lobes=S.Style!=2&&S.Style!=4;
    for(int I=0;I<Stripes;++I)
    {
        const double U0=Len*I/Stripes,U1=Len*(I+1)/Stripes;const C Tint=I%2?K2:K;const V Low(0,0,2);
        for(int Row=0;Row<2;++Row)
        {
            const V P0=At(U0,Row*.5+.5),P1=At(U1,Row*.5+.5),P2=At(U1,Row*.5),P3=At(U0,Row*.5);const C High=Shade(Tint,Row?.99:.94);
            Face(M,P0,P1,P2,P3,Tint,Tint,High,High);Face(M,P1-Low,P0-Low,P3-Low,P2-Low,Shade(Tint,.7),Shade(Tint,.7),Shade(Tint,.6),Shade(Tint,.6));
        }
        if(I)for(int Row=0;Row<2;++Row){const V Q=At(U0,Row*.5)+V(0,0,.35),E=At(U0,Row*.5+.5)+V(0,0,.35),W0=Dir*.55;Face(M,E-W0,E+W0,Q+W0,Q-W0,Shade(Mix(K,K2,.5),.84));}   // the seam between two widths of cloth
        // The valance: one lobe for every stripe, or a straight hem on the darker looks. Both sides are drawn.
        const V P0=At(U0,1)+N*.6,P1=At(U1,1)+N*.6;constexpr int Bits=5;const double Old=M.Sway;
        for(int Turn=0;Turn<2;++Turn)
        {
            const int J=M.Pos.Num();const V Nn=Turn?-N:N;const C T0=Shade(Tint,Turn?.8:1.);
            for(int Q=0;Q<=Bits;++Q){const double T=double(Q)/Bits;M.Sway=.04;M.Vertex(FMath::Lerp(P0,P1,T),Nn,T0);M.Sway=.22;M.Vertex(FMath::Lerp(P0,P1,T)-V(0,0,Lobes?8.5+8.*FMath::Sin(T*PI):14.),Nn,Shade(T0,.95));}
            for(int Q=0;Q<Bits;++Q){const int E=J+Q*2;if(Turn){M.TriangleIndex(E+1,E,E+2);M.TriangleIndex(E+1,E+2,E+3);}else {M.TriangleIndex(E+1,E+3,E+2);M.TriangleIndex(E+1,E+2,E);}}
        }
        M.Sway=Old;
    }
    const FSkin Iron(M,ESurf::Metal);
    for(double U:{Len*.06,Len*.94})
    {
        // Folding arms: shoulder, elbow, front rail.
        const V Shoulder=A+Dir*U+N*4-V(0,0,8),Hand=At(U,.97)-V(0,0,4),Elbow=(Shoulder+Hand)*.5+Dir*(U<Len*.5?20.:-20.)-V(0,0,5);Rod(M,Shoulder,Elbow,2.1,Steel,5);Rod(M,Elbow,Hand,1.8,Steel,5);Spark(M,Elbow,3.4,Alu);Rod(M,At(U,0)-V(0,0,Drop+10),At(U,.96)-V(0,0,3),1.7,Steel,4);
    }
    Rod(M,At(0,1)-V(0,0,1),At(Len,1)-V(0,0,1),2.6,White,8);for(double U:{0.,Len})Spark(M,At(U,1)-V(0,0,1),3.4,Pale);
}
void ShadeSail(Batch& M,V A,V B,V D,V E,double Sag,C K)
{
    ++M.Shades;
    if(M.Furled)
    {
        // Let down on one side and tied along the other two posts.
        auto Line=[&](double T){return FMath::Lerp(B,D,T)-V(0,0,14*(1-FMath::Square(2*T-1)));};{const FSkin Roll(M,ESurf::Cloth);for(int I=0;I<8;++I){const double T0=.03+.94*I/8,T1=.03+.94*(I+1)/8;Rod(M,Line(T0),Line(T1),I==0||I==7?6.5:8.5,I%2?Shade(K,.95):K,8);}}
        const FSkin Strap(M,ESurf::Plastic);for(double T:{.14,.38,.62,.86})Rod(M,Line(T-.012),Line(T+.012),9.8,Ink,8);for(const V& Q:{A,E})Rod(M,Q,Q-V(0,0,26),1.4,Alu,4);
        return;
    }
    const FSkin Cloth0(M,ESurf::Cloth);constexpr int N=10;const double Old=M.Sway;
    auto At=[&](double U,double T){return FMath::Lerp(FMath::Lerp(A,B,U),FMath::Lerp(E,D,U),T)-V(0,0,Sag*(1-FMath::Square(2*U-1))*(1-FMath::Square(2*T-1)));};
    for(int Turn=0;Turn<2;++Turn)
    {
        const int Base=M.Pos.Num();
        for(int I=0;I<=N;++I)for(int J=0;J<=N;++J)
        {
            const double U=double(I)/N,T=double(J)/N;
            const V Q=V::CrossProduct(At(FMath::Min(1.,U+.05),T)-At(FMath::Max(0.,U-.05),T),At(U,FMath::Min(1.,T+.05))-At(U,FMath::Max(0.,T-.05))).GetSafeNormal();
            M.Sway=.12*FMath::Sin(U*PI);M.Vertex(At(U,T)-(Turn?Q*1.5:V::ZeroVector),Turn?-Q:Q,Shade(K,Turn?.72:(I/5)%2?.965:1.));
        }
        for(int I=0;I<N;++I)for(int J=0;J<N;++J)
        {
            const int Q=Base+I*(N+1)+J;
            if(Turn){M.TriangleIndex(Q,Q+N+2,Q+N+1);M.TriangleIndex(Q,Q+1,Q+N+2);}
            else {M.TriangleIndex(Q,Q+N+1,Q+N+2);M.TriangleIndex(Q,Q+N+2,Q+1);}
        }
    }
    M.Sway=Old;
    // Widths of cloth welded together, a webbing hem all round, a doubled patch and a shackle in every corner.
    auto Tape=[&](double U0,double T0,double U1,double T1,double Half,C Paint){const int Base=M.Pos.Num();const V Run=(At(U1,T1)-At(U0,T0)).GetSafeNormal(),W=V::CrossProduct(V::UpVector,Run).GetSafeNormal()*Half;for(int I=0;I<=N;++I){const double S=double(I)/N,U=FMath::Lerp(U0,U1,S),T=FMath::Lerp(T0,T1,S);M.Sway=.12*FMath::Sin(U*PI);for(double E:{-1.,1.})M.Vertex(At(U,T)+W*E+V(0,0,.7),V::UpVector,Paint);}for(int I=0;I<N;++I){const int Q=Base+I*2;M.TriangleIndex(Q,Q+2,Q+3);M.TriangleIndex(Q,Q+3,Q+1);}};
    for(double T:{.25,.5,.75})Tape(0,T,1,T,1.1,Shade(K,.84));const C Hem=Shade(K,.8);Tape(0,.012,1,.012,2.6,Hem);Tape(0,.988,1,.988,2.6,Hem);Tape(.012,0,.012,1,2.6,Hem);Tape(.988,0,.988,1,2.6,Hem);
    M.Sway=0;const V Mid=(A+B+D+E)*.25;for(int I=0;I<4;++I)
    {
        const double U=I==1||I==2?1:0,T=I>1?1:0,Du=.12*(1-2*U),Dt=.12*(1-2*T);const V Q=At(U,T),In=(Mid-Q).GetSafeNormal2D(),Q1=At(U+Du,T),Q2=At(U,T+Dt),Q3=At(U+Du*.6,T+Dt*.6),Up(0,0,1);const C Dark0=Shade(K,.88);
        if(V::CrossProduct(Q1-Q,Q2-Q).Z>0)Face(M,Q+Up,Q1+Up,Q3+Up,Q2+Up,Dark0);else Face(M,Q+Up,Q2+Up,Q3+Up,Q1+Up,Dark0);
        const FSkin Metal0(M,ESurf::Metal);TArray<V,TInlineAllocator<9>> Ring;for(int J=0;J<=8;++J)Ring.Add(Q-In*1.5+V(0,0,.6)+Rad(J*PI/4,3.2));Pipe(M,Ring,.9,Alu,5);Rod(M,Q-In*4,Q-In*13+V(0,0,1),1,Steel,5);
    }
}
void Deck(FSite& S,V Lo,V Hi,C K,bool Across)
{
    if(S.Stage<2)return;Batch& M=S.M;
    {const FSkin Frame0(M,ESurf::Wood);RoundBox(M,Lo,V(Hi.X,Hi.Y,Hi.Z-3),4,1.5,Shade(K,.60),Shade(K,.36));}
    const double Long=Across?Hi.Y-Lo.Y:Hi.X-Lo.X,Span=Across?Hi.X-Lo.X:Hi.Y-Lo.Y;const int N=FMath::Max(3,FMath::RoundToInt(Span/17.));
    const FSkin Wood0(M,ESurf::Wood,0,Across?V::RightVector:V::ForwardVector);
    auto On=[&](double L,double B,double Up){return Across?V(Lo.X+B,Hi.Y-L,Hi.Z+Up):V(Lo.X+L,Lo.Y+B,Hi.Z+Up);};
    for(int I=0;I<N;++I)
    {
        // Boards seen from above: a flat top with a thin lit edge. Two lengths meet over a joist, never on the same one twice running.
        const double B0=Span*I/N+.9,B1=Span*(I+1)/N-.9,Joint=Long>150?Long*(.24+.52*Noise(I,3,S.Seed+11)):Long;
        for(int Part=0;Part<(Joint<Long?2:1);++Part)
        {
            const double L0=Part?Joint+.8:-.8,L1=Part?Long+.8:Joint<Long?Joint-.8:Long+.8;const C Tint=Vary(K,I,2+Part*5,S.Seed,.09),Side=Shade(Tint,.62);
            Face(M,On(L0,B0,0),On(L1,B0,0),On(L1,B1,0),On(L0,B1,0),Tint,Shade(Tint,.98),Shade(Tint,.98),Tint);
            Face(M,On(L0,B0,-3.4),On(L1,B0,-3.4),On(L1,B0,0),On(L0,B0,0),Side);Face(M,On(L1,B1,-3.4),On(L0,B1,-3.4),On(L0,B1,0),On(L1,B1,0),Side);Face(M,On(L0,B1,-3.4),On(L0,B0,-3.4),On(L0,B0,0),On(L0,B1,0),Shade(Tint,.8));Face(M,On(L1,B0,-3.4),On(L1,B1,-3.4),On(L1,B1,0),On(L1,B0,0),Shade(Tint,.8));
            if(M.Detail)for(double L:{L0+4,L1-4})for(double B:{B0+3.6,B1-3.6})Face(M,On(L-.7,B-.7,.15),On(L+.7,B-.7,.15),On(L+.7,B+.7,.15),On(L-.7,B+.7,.15),Shade(K,.42));
        }
    }
    if(M.SeasonId==3){const FSkin Cold(M,ESurf::Paint);RoundBox(M,V(Lo.X+8,Lo.Y+8,Hi.Z-1),V(Hi.X-8,Hi.Y-8,Hi.Z+3),12,2,0xdbe6ec,Snow);}
}

// ---------------------------------------------------------------- services, access

static void FanDisc(Batch& M,V At,double R,C Rim0,C Hub)        // a fan lying flat behind its wire guard, seen from above
{
    {const FSkin Dark0(M,ESurf::Paint);const int Seg=16,I=M.Vertex(At,V::UpVector,Shade(Rim0,.55));for(int J=0;J<Seg;++J)M.Vertex(At+Rad(J*2*PI/Seg,R,.2),V::UpVector,Shade(Rim0,.8));for(int J=0;J<Seg;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%Seg);}
    for(int J=0;J<5;++J){const double A=J*2*PI/5+.2;const V D=Rad(A),E=Rad(A+.62);Face(M,At+D*R*.2+V(0,0,.5),At+D*R*.86+V(0,0,.5),At+E*R*.9+V(0,0,2.2),At+E*R*.24+V(0,0,1.6),Shade(Hub,.62));}
    for(double Q:{.42,.70,.97}){if(!M.Detail&&Q<.9)continue;TArray<V,TInlineAllocator<20>> Ring;const int N=Q<.5?10:16;for(int J=0;J<=N;++J)Ring.Add(At+Rad(J*2*PI/N,R*Q,3.));Pipe(M,Ring,Q>.9?1.5:.75,Hub,3);}
    for(int J=0;J<3;++J)Rod(M,At+Rad(J*PI/3.+.3,-R,3),At+Rad(J*PI/3.+.3,R,3),.8,Hub,3);
    Lathe(M,At,{{R*.24,1.4,Hub},{R*.22,4,Hub},{0,4.6,Hub}},8);
}
void AirCon(Batch& M,const FFace& F,double A,double Z)
{
    const FSkin Metal0(M,ESurf::Plastic);const FRotator Turn(0,F.Yaw(),0);constexpr C Case=0xf0f1ee;
    for(double E:{-21.,21.}){Pillow(M,F,A+E-2.4,A+E+2.4,Z-20,Z+3,-.3,1.6,.5,Steel);Moulding(M,F,A+E-1.5,A+E+1.5,{P(1,Z-.6),P(30,Z-.6),P(30,Z-2.6),P(5,Z-4),P(1,Z-17)},Steel);}
    Soft(M,F.At(A,Z+22,17),V(62,25,44),Case,Turn,3);PlateOn(M,F,A-30,A+30,Z+38.4,Z+39.2,29.7,0xb9bfbe);
    {
        // Round grille over a dark hole, with the fan behind it.
        const double Mx=A-9,Mz=Z+20.4;constexpr int Seg=18;const int I=M.Vertex(F.At(Mx,Mz,29.9),F.N,0x343d42);
        for(int J=0;J<Seg;++J){const double W=J*2*PI/Seg;M.Vertex(F.At(Mx+FMath::Cos(W)*17,Mz+FMath::Sin(W)*17,29.8),F.N,0x59656a);}for(int J=0;J<Seg;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%Seg);
        auto On=[&](double W,double R,double D){return F.At(Mx+FMath::Cos(W)*R,Mz+FMath::Sin(W)*R,D);};
        for(int J=0;J<3;++J){const double W=J*2.094+.4;Face(M,On(W,4,30.1),On(W-.1,15,30.1),On(W+.85,15.4,30.6),On(W+.6,4,30.5),0x8b979c);}
        for(double R:{8.,12.6,17.4}){TArray<V,TInlineAllocator<20>> Ring;for(int J=0;J<=Seg;++J)Ring.Add(On(J*2*PI/Seg,R,31.2));Pipe(M,Ring,R>17?1.3:.6,0xd8dcd9,3);}
        for(int J=0;J<4;++J)Rod(M,On(J*PI/4,-17,31.3),On(J*PI/4,17,31.3),.6,0xd8dcd9,3);Rosette(M,F,Mx,Mz,30.6,4,1.6,0xd8dcd9,0xe8ebe9,8);
    }
    for(int I=0;I<6;++I)Moulding(M,F,A+13,A+28,{P(29.4,Z+10+I*4.4+3.6),P(31,Z+10+I*4.4+1.2),P(29.4,Z+10+I*4.4+.6)},0xc6cac6,false);
    Pipe(M,{F.At(A+31,Z+14,14),F.At(A+36,Z+14,10),F.At(A+38,Z+17,6),F.At(A+38,Z+56,4),F.At(A+38,Z+61,1.6),F.At(A+38,Z+62,-3)},2.6,0xe4e5e0,6);for(double Q:{26.,46.})Pillow(M,F,A+34.4,A+41.6,Z+Q,Z+Q+2.4,0,7,.4,Steel);
    Pipe(M,{F.At(A+22,Z-1,10),F.At(A+22,Z-8,6),F.At(A+20,Z-34,2.4)},.9,0xd5d2c4,4);
}
void Downpipe(Batch& M,const FFace& F,double A,double Top,C K)
{
    // Hopper under the roof outlet, pipe in lengths with sockets, two clips, a shoe over the ground.
    const FSkin Metal0(M,ESurf::Plastic);Soft(M,F.At(A,Top-3,7),V(16,12,13),K,FRotator(0,F.Yaw(),0),1.6);Pillow(M,F,A-9.4,A+9.4,Top+2.6,Top+5.2,0,14.4,.8,Shade(K,.95));Rod(M,F.At(A,Top-8,7),F.At(A,Top-16,5.6),6,Shade(K,.96),8,4.2);
    Pipe(M,{F.At(A,Top-14,5.6),F.At(A,18,5.6),F.At(A,10,7.4),F.At(A,4.6,13)},4,K,8);for(double T:{.36,.7}){const double Z=Top*T;Rod(M,F.At(A,Z,5.6),F.At(A,Z+6,5.6),4.9,Shade(K,.95),8);}
    for(double T:{.22,.58})Pillow(M,F,A-7,A+7,Top*T,Top*T+3,-.3,10.6,.8,Shade(K,.78));
}
void Steps(FSite& S,const FFace& F,double A,double Wide,int Count,double Rise,double Run,C K)
{
    Batch& M=S.M;const FSkin Stone0(M,ESurf::Concrete);
    // Each step is a full block down into the ground, so slopes never show daylight under it. Its nose stands out over the riser and has a grip strip.
    for(int I=0;I<Count;++I)
    {
        const double Top=-I*Rise,Low=-Count*Rise-30,W=Wide+I*6;Soft(M,F.At(A,(Top-3+Low)*.5,(I+.5)*Run),V(W,Run+1,Top-3-Low),Shade(K,.94-.02*I),FRotator(0,F.Yaw(),0),2);
        Moulding(M,F,A-W*.5-1.4,A+W*.5+1.4,{P(I*Run-1,Top),P((I+1)*Run+1.6,Top),P((I+1)*Run+2.4,Top-1),P((I+1)*Run+2.4,Top-3.4),P(I*Run-1,Top-3.8)},Shade(K,1.02-.02*I));
        const FSkin Grip(M,ESurf::Paint);const V Q0=F.At(A-W*.42,Top+.2,(I+1)*Run-4.6),Q1=F.At(A+W*.42,Top+.2,(I+1)*Run-4.6);Face(M,Q0+F.N*3,Q1+F.N*3,Q1,Q0,Shade(K,.56));
    }
}
void Stairs(Batch& M,V Low,V High,double Wide,C K,C Rail)
{
    const FSpot Whole(M,V::ZeroVector);
    const V Run(High.X-Low.X,High.Y-Low.Y,0);const V Dir=Run.GetSafeNormal(),Over(-Dir.Y,Dir.X,0);const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X));
    const int N=FMath::Max(3,FMath::RoundToInt((High.Z-Low.Z)/18.));const FSkin Metal0(M,ESurf::Plastic);const double Tread=Run.Size()/N;
    for(int I=0;I<N;++I)
    {
        const V Q=FMath::Lerp(Low,High,(I+.5)/N)+V(0,0,(High.Z-Low.Z)*.5/N);Soft(M,Q,V(Tread+3,Wide-6,3.4),K,FRotator(0,Yaw,0),1);const V Nose=Q-Dir*(Tread*.5-.6)+V(0,0,1.9),W=Over*(Wide*.5-5);
        Face(M,Nose-W,Nose+Dir*3-W,Nose+Dir*3+W,Nose+W,Shade(K,.6));
    }
    for(double E:{-.5,.5})
    {
        const V Off=Over*Wide*E;const V String[2]={Low+Off-V(0,0,6),High+Off-V(0,0,6)};Sweep(M,MakeArrayView(String,2),4.4,14,Shade(Rail,.95),Rail);
        const V Hand[4]={Low+Off-Dir*7+V(0,0,56),Low+Off-Dir*2+V(0,0,62),High+Off+V(0,0,62),High+Off+Dir*8+V(0,0,62)};Pipe(M,MakeArrayView(Hand,4),2.6,Rail,8);
        for(double Z:{22.,42.})Rod(M,Low+Off+V(0,0,Z),High+Off+V(0,0,Z),1.2,Rail,5);
        const int Posts=FMath::Max(2,FMath::RoundToInt((High-Low).Size()/62));for(int I=0;I<=Posts;++I){const V Q=FMath::Lerp(Low,High,.03+.94*I/Posts)+Off;Rod(M,Q,Q+V(0,0,62),1.9,Rail,6);Soft(M,Q+V(0,0,8),V(6,6,3),Shade(Rail,.85),FRotator(0,Yaw,0),.8);}
    }
}
void Railing(Batch& M,V A,V B,double High,C K,int Posts,C GlassPaint)
{
    const V Up(0,0,High),Dir=(B-A).GetSafeNormal(),Over(-Dir.Y,Dir.X,0);const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),Len=(B-A).Size();
    {
        // Square posts on bolted plates, a flat handrail with an eased edge.
        const FSkin Metal0(M,ESurf::Metal);
        for(int I=0;I<=Posts;++I){const V Q=FMath::Lerp(A,B,double(I)/Posts);Soft(M,Q+Up*.5,V(4,3.2,High),K,FRotator(0,Yaw,0),.8);if(M.Detail)Soft(M,Q+V(0,0,1),V(10,8,2),Shade(K,.86),FRotator(0,Yaw,0),.7);}
        Soft(M,(A+B)*.5+Up+V(0,0,1),V(Len+5,7.4,3.2),K,FRotator(0,Yaw,0),1.4);
        if(!GlassPaint){for(double T:{.2,.4,.6,.8})Rod(M,A+Up*T,B+Up*T,1.1,K,5);return;}
    }
    // Glass leaves held by clamps. They are clear, so all one sees is the green edge, a haze near the foot and a glint across.
    const double Bay=Len/Posts;
    for(int I=0;I<Posts;++I)
    {
        const V Q=A+Dir*Bay*I;const double A0=5,A1=Bay-5,Z0=High*.12,Z1=High*.88;const C Edge=Shade(Mix(GlassPaint,0x3f9a90,.45),1.02);
        const FSkin Clear(M,ESurf::Plastic);auto At=[&](double U,double Z,double D){return Q+Dir*U+V(0,0,Z)+Over*D;};
        Soft(M,At((A0+A1)*.5,Z1,0),V(A1-A0,1.8,1.4),Mix(Edge,White,.35),FRotator(0,Yaw,0),.4);Soft(M,At((A0+A1)*.5,Z0,0),V(A1-A0,1.8,1.2),Edge,FRotator(0,Yaw,0),.4);for(double U:{A0,A1})Soft(M,At(U,(Z0+Z1)*.5,0),V(1.2,1.8,Z1-Z0),Edge,FRotator(0,Yaw,0),.4);
        for(int Turn=0;Turn<2;++Turn)
        {
            const double D=Turn?-.7:.7;auto Leaf=[&](const V& Q0,const V& Q1,const V& Q2,const V& Q3,C T0,C T1){if(Turn)Face(M,Q0,Q1,Q2,Q3,T0,T0,T1,T1);else Face(M,Q1,Q0,Q3,Q2,T0,T0,T1,T1);};
            Leaf(At(A0+.6,Z0+.6,D),At(A1-.6,Z0+.6,D),At(A1-.6,FMath::Lerp(Z0,Z1,.46),D),At(A0+.6,FMath::Lerp(Z0,Z1,.46),D),Shade(GlassPaint,.97),GlassPaint);                       // frosted to knee height
            const double Mid=FMath::Lerp(Z0,Z1,.46),Slant=(Z1-Mid)*.7;for(int G=0;G<2;++G){const double U0=A0+(A1-A0)*(G?.40:.26),W0=G?1.2:3.;if(U0+W0+Slant<A1-1)Leaf(At(U0,Mid,D),At(U0+W0,Mid,D),At(U0+W0+Slant,Z1-.8,D),At(U0+Slant,Z1-.8,D),0xcfe8f0,0xe6f5f9);}
        }
        if(!M.Detail)continue;const FSkin Metal0(M,ESurf::Metal);for(double U:{3.2,Bay-3.2})for(double Z:{Z0+High*.10,Z1-High*.10})Soft(M,At(U,Z,0),V(5,4.4,4.6),Shade(K,1.1),FRotator(0,Yaw,0),.8);
    }
}
void Condenser(Batch& M,V At,double Yaw,double Size)
{
    // On rubber feet and two slabs, coil behind wire, label, pipes that go into the roof through a collar.
    const FSpot Spot(M,At,Yaw,Size);{const FSkin Slab0(M,ESurf::Concrete);for(double Y:{-19.,19.})Soft(M,V(0,Y,.8),{58,15,3.4},0xbfc4c4,FRotator::ZeroRotator,1);}
    const FSkin Metal0(M,ESurf::Plastic);constexpr C Case=0xe7eae9;if(M.Detail)for(double Y:{-19.,19.})for(double X:{-22.,22.})Soft(M,V(X,Y,4),{8,8,5},Rubber,FRotator::ZeroRotator,1);
    RoundBox(M,V(-28,-28,6),V(28,28,56),5,2.5,Case,0xf2f4f3);Band(M,V(-28,-28,51),V(28,28,0),5,{P(.3,1),P(.3,0)},0x9aa5a9);FanDisc(M,V(0,0,56.4),21,0x56636b,0xdfe4e4);
    for(int Dir=0;Dir<4;++Dir)
    {
        const FFace F=SideOf(V(-28,-28,6),V(28,28,56),Dir);if(Dir==Right){Pillow(M,F,8,48,5,42,0,1,.8,Shade(Case,.97));Pillow(M,F,14,28,26,34,.8,1.4,.4,Azure);PlateOn(M,F,16,26,28.6,29.6,1.6,White);PlateOn(M,F,16,22,30.6,31.6,1.6,White);for(double X:{10.5,45.5})for(double Z:{7.5,39.5})PlateOn(M,F,X-.8,X+.8,Z-.8,Z+.8,1.2,Steel);continue;}
        PlateOn(M,F,6,50,5,42,.3,0x46525a);for(int I=0;I<8;++I)if(M.Detail)Moulding(M,F,6,50,{P(.4,5+I*4.7+3.6),P(1.9,5+I*4.7+1.4),P(.4,5+I*4.7+.8)},0xb7c1c4,false);else PlateOn(M,F,6,50,5+I*4.7+1.4,5+I*4.7+3.8,.7,0xb7c1c4);
    }
    for(double Y:{-6.,2.})Pipe(M,{V(26,Y,16),V(35,Y,16),V(38,Y,13),V(38,Y,0)},Y<0?2.4:1.5,Y<0?C(0x30383d):C(0xb9794a),6);{const FSkin Lead(M,ESurf::Paint);Lathe(M,V(38,-2,0),{{10,0,Steel},{7,3,Steel},{6.4,6,Shade(Steel,.9)},{0,6,Ink}},10);}
}
void Duct(Batch& M,TArrayView<const V> Path,double R,C K)
{
    const FSkin Metal0(M,ESurf::Metal);Pipe(M,Path,R,K,10);
    for(int I=0;I+1<Path.Num();++I)
    {
        // Folded joints every sixty centimetres, a rubber sleeve at the bends, feet under level runs.
        const V D=(Path[I+1]-Path[I]).GetSafeNormal();const double Len=(Path[I+1]-Path[I]).Size();const int N=FMath::Max(2,FMath::RoundToInt(Len/34));
        for(int J=0;J<N;++J){const V Q=FMath::Lerp(Path[I],Path[I+1],(J+.5)/N);Pipe(M,{Q-D*1.3,Q-D*.8,Q+D*.8,Q+D*1.3},R+1.5,Shade(K,.88),10);}
        if(FMath::Abs(D.Z)<.2&&Path[I].Z-R>2&&Len>30){const V Side(-D.Y,D.X,0);for(double T:{.3,.7}){const V Q=FMath::Lerp(Path[I],Path[I+1],T);for(double E:{-1.,1.})Rod(M,Q+Side*E*R*.8-V(0,0,Q.Z-Path[0].Z+R*.4),Q+Side*E*R*.95,1.2,Steel,4);}}
    }
}
void WaterTank(Batch& M,V At,double Size)
{
    const FSpot Spot(M,At,0,Size);const FSkin Metal0(M,ESurf::Metal);{const FSkin Slab0(M,ESurf::Concrete);RoundBox(M,V(-31,-31,-1),V(31,31,5),4,1.4,0xb4b9b9,0xc3c8c8);}
    for(int I=0;I<4;++I){const double A=I*PI*.5+PI*.25;Rod(M,Rad(A,27,4),Rad(A,24,20),2.6,Steel,6);Lathe(M,Rad(A,27,5),{{5,0,Steel},{5,1.6,Steel},{0,1.8,Steel}},7);Rod(M,Rad(A,27,6),Rad(A+PI*.5,24,18),1.2,Steel,4);}
    Lathe(M,V::ZeroVector,{{0,17,Alu},{31,17,Alu},{33,20,Shade(Alu,.94)},{33,34,0xd5dcdf},{33,34,0xaeb9be},{34.4,35,0xaeb9be},{34.4,38,0xaeb9be},{33,39,0xaeb9be},{33,39,0xd5dcdf},{33,56,0xd5dcdf},{33,56,0xaeb9be},{34.4,57,0xaeb9be},{34.4,60,0xaeb9be},{33,61,0xaeb9be},{33,61,0xd5dcdf},{33,72,0xd5dcdf},{27,82,0xe4e9eb},{12,87,0xe4e9eb},{12,87,Steel},{12,90,Steel},{10,91.5,Alu},{0,92.4,Alu}},18);
    Pipe(M,{V(4,0,91),V(4,0,96),V(9,0,98),V(12,0,95)},1.7,Alu,6);Rosette(M,FFace{V(33,0,26),V(0,1,0),V(1,0,0)},0,0,-1,5.6,3,Steel,Steel,10);Pipe(M,{V(33,0,26),V(39,0,26),V(41,0,24),V(41,0,2)},2.4,White,8);Lathe(M,V(41,0,16),{{3.4,0,Coral},{5,.6,Coral},{5,2.4,Coral},{3.4,3,Coral}},8);
    // A ladder of three rungs and a gauge of clear hose.
    for(double E:{-5.,5.})Rod(M,V(-34,E,18),V(-34,E,76),.9,Steel,5);for(int I=0;I<5;++I)Rod(M,V(-34,-5,26+I*11.),V(-34,5,26+I*11.),.8,Steel,4);
}
void SolarPanel(Batch& M,V At,double Wide,double Deep,double Yaw,double Tilt)
{
    // Modules with a gap between them on two rails, triangles of angle bar, ballast blocks, cable down to a box.
    const FSpot Spot(M,At,Yaw);const double R=FMath::DegreesToRadians(Tilt),High=FMath::Sin(R)*Deep;const int N=FMath::Max(1,FMath::RoundToInt(Wide/46));
    {
        const FSkin Metal0(M,ESurf::Metal);for(double Y:{-.36,.36})
        {
            const V F0(-Deep*.40,Y*Wide,3),B0(Deep*.38,Y*Wide,3);Rod(M,F0,F0+V(0,0,5+High*.1),1.7,Alu,5);Rod(M,B0,B0+V(0,0,5+High*.82),1.7,Alu,5);Rod(M,F0,B0,1.5,Alu,5);Rod(M,FMath::Lerp(F0,B0,.35),B0+V(0,0,3+High*.7),1.2,Alu,4);
            const FSkin Slab0(M,ESurf::Concrete);for(const V& Q:{F0,B0})Soft(M,Q-V(0,0,1.4),{17,13,5},0xb7bcbc,FRotator::ZeroRotator,1);
        }
    }
    {
        const FSpot Lean(M,V(0,0,10+High*.5),FRotator(Tilt,0,0));{const FSkin Metal0(M,ESurf::Metal);for(double X:{-Deep*.28,Deep*.28})Soft(M,V(X,0,-2.6),V(4,Wide-3,3),Shade(Alu,.9),FRotator::ZeroRotator,.8);}
        for(int I=0;I<N;++I)
        {
            const double Y0=-Wide*.5+Wide*I/N+.9,Y1=-Wide*.5+Wide*(I+1)/N-.9;{const FSkin Rim0(M,ESurf::Metal);Soft(M,V(0,(Y0+Y1)*.5,0),V(Deep,Y1-Y0,4),0xd4dadd,FRotator::ZeroRotator,.9);}
            {const FSkin Cells(M,ESurf::Solar);Face(M,V(-Deep*.5+2,Y0+2,2.2),V(Deep*.5-2,Y0+2,2.2),V(Deep*.5-2,Y1-2,2.2),V(-Deep*.5+2,Y1-2,2.2),0x1f3f78,0x2b549a,0x2b549a,0x1f3f78);}
            const FSkin Metal0(M,ESurf::Metal);if(I)for(double X:{-Deep*.28,Deep*.28})Soft(M,V(X,Y0-.9,2.2),{5,3,1.6},Alu,FRotator::ZeroRotator,.5);                                                              // clamps
        }
    }
    const FSkin Shell(M,ESurf::Plastic);const V Box0(Deep*.44,Wide*.38,3);Soft(M,Box0+V(0,0,3),{7,11,9},0x59656c,FRotator::ZeroRotator,1);Pipe(M,{Box0+V(-4,0,5),Box0+V(-12,-6,3),Box0+V(-14,-Wide*.3,High*.6)},.9,Ink,4);
}
void Skylight(Batch& M,V Lo,V Hi)
{
    // Insulated kerb with a flashing at its foot, a frame that overhangs it, and a low glass hip.
    {const FSkin Lead(M,ESurf::Paint);Band(M,Lo,V(Hi.X,Hi.Y,0),3,{P(-.5,2.4),P(4,.4),P(4,0)},0x9aa3a6);}
    const FSkin Shell(M,ESurf::Plastic);RoundBox(M,Lo,V(Hi.X,Hi.Y,Hi.Z-3),3,1,Pale,Pale);Band(M,V(Lo.X,Lo.Y,Hi.Z-3.4),V(Hi.X,Hi.Y,0),3,{P(-7,3.4),P(-6,4),P(.8,3),P(1.8,2),P(1.8,-1.6),P(0,-1.6)},White);
    const double X0=Lo.X+6,X1=Hi.X-6,Y0=Lo.Y+6,Y1=Hi.Y-6,Z=Hi.Z-.4,Rise0=FMath::Min(X1-X0,Y1-Y0)*.16;const bool Along=Y1-Y0>=X1-X0;const double Half=FMath::Min(X1-X0,Y1-Y0)*.5;const V R0=Along?V((X0+X1)*.5,Y0+Half*.9,Z+Rise0):V(X0+Half*.9,(Y0+Y1)*.5,Z+Rise0),R1=Along?V((X0+X1)*.5,Y1-Half*.9,Z+Rise0):V(X1-Half*.9,(Y0+Y1)*.5,Z+Rise0);
    const V A(X0,Y0,Z),B(X1,Y0,Z),D(X1,Y1,Z),E(X0,Y1,Z);{const FSkin Clear(M,ESurf::Glass);const C K=Shade(Pane,1.02);if(Along){M.Tri(A,B,R0,K);M.Tri(D,E,R1,Shade(K,.9));M.Quad(B,D,R1,R0,K);M.Quad(E,A,R0,R1,Shade(K,.95));}else {M.Tri(E,A,R0,K);M.Tri(B,D,R1,Shade(K,.9));M.Quad(A,B,R1,R0,K);M.Quad(D,E,R0,R1,Shade(K,.95));}}
    Rod(M,R0,R1,1.2,White,5);for(const V& Q:{A,Along?B:E})Rod(M,Q,R0,1.1,White,5);for(const V& Q:{D,Along?E:B})Rod(M,Q,R1,1.1,White,5);
}
void Dish(Batch& M,V At,double Yaw,double Size)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Metal0(M,ESurf::Plastic);{const FSkin Slab0(M,ESurf::Concrete);Soft(M,V(0,0,.6),{30,30,3},0xb7bcbc,FRotator::ZeroRotator,1);}
    Lathe(M,V::ZeroVector,{{8,2,Steel},{8,3.4,Steel},{2.8,4,Steel},{2.8,26,Steel}},10);for(int I=0;I<3;++I)Rod(M,Rad(I*2.094,11,2),V(0,0,16),1.1,Steel,4);
    const FSpot Lean(M,V(0,0,26),FRotator(48,0,0));Soft(M,V(0,0,-6),{8,12,7},Steel,FRotator::ZeroRotator,1.2);
    Lathe(M,V::ZeroVector,{{0,-5,Pale},{20,1,Pale},{28,8,Pale},{29.6,9,White},{29.6,10,White},{28,9.6,White},{20,3,White},{10,-.6,White},{0,-2,White}},20);
    for(double E:{-.6,0.,.6})Rod(M,V(-26*FMath::Cos(E),26*FMath::Sin(E),7),V(0,0,25),1,Steel,4);Lathe(M,V(0,0,20),{{0,0,White},{3.6,0,White},{4.4,5,White},{3,9,Ink},{0,9,Ink}},8);
}
void RoofHatch(Batch& M,V At,double Yaw)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Lead(M,ESurf::Paint);Band(M,V(-24,-20,0),V(24,20,0),2,{P(-.5,2.4),P(4,.4),P(4,0)},0x9aa3a6);}const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-24,-20,0),V(24,20,15),2,1,Pale,Pale);RoundBox(M,V(-27,-23,15),V(27,23,20),3,1.6,0xc9d1d3,0xdde3e4);
    for(double E:{-11.,11.}){Soft(M,V(26,E,16),{6,7,6},Steel,FRotator::ZeroRotator,1);}Pipe(M,{V(-20,-6,20),V(-20,-6,24),V(-20,6,24),V(-20,6,20)},1,Ink,5);for(double E:{-1.,1.})Lap(M,V(-18,E*9,20),V(20,E*9,20),2,.9,0xeef2f2);
    for(double E:{-1.,1.}){Rod(M,V(-34,E*18,0),V(-34,E*18,30),1.5,Yellow,6);}Rod(M,V(-34,-18,30),V(-34,18,30),1.6,Yellow,6);
}
void VentStack(Batch& M,V At,int Count,int Seed)
{
    // Pipes through the roof, each with its collar: a mushroom, a goose neck, an open one with a cage.
    for(int I=0;I<Count;++I)
    {
        const V Q=At+V((Noise(I,1,Seed)-.5)*12,(I-(Count-1)*.5)*24,0);const double R=3.6+Noise(I,2,Seed)*2.6,High=15+Noise(I,3,Seed)*16;{const FSkin Lead(M,ESurf::Paint);Lathe(M,Q,{{R+7,0,0x9aa3a6},{R+2,3.6,0x8b9598},{R+1.2,6,0x7b868a},{R,6.4,0x7b868a}},10);}
        const FSkin Metal0(M,ESurf::Metal);switch((I+Seed)%3)
        {
        case 0:Lathe(M,Q,{{R,3,Alu},{R,High,Alu},{R*.8,High,Ink}},10);Lathe(M,Q+V(0,0,High+4),{{R*2,-2.4,Shade(Alu,.8)},{R*2.1,-1.4,Alu},{R*1.2,2.4,0xe0e7ea},{0,3.4,0xe0e7ea}},12);for(int J=0;J<3;++J)Rod(M,Q+Rad(J*2.1,R,High-3),Q+Rad(J*2.1,R*1.5,High+3),.7,Steel,3);break;
        case 1:Pipe(M,{Q+V(0,0,3),Q+V(0,0,High),Q+V(-R*.8,0,High+R*1.7),Q+V(-R*2.4,0,High+R*2),Q+V(-R*3.6,0,High+R*.8),Q+V(-R*3.7,0,High-R)},R,White,8);break;
        default:Lathe(M,Q,{{R,3,0xd9d6cc},{R,High,0xd9d6cc},{R+1,High,0xd9d6cc},{R+1,High+2,0xd9d6cc},{R-1,High+2,Ink},{0,High,Ink}},10);break;
        }
    }
}
void CableTray(Batch& M,V A,V B)
{
    const FSkin Metal0(M,ESurf::Metal);const V Dir=(B-A).GetSafeNormal2D(),Over(-Dir.Y,Dir.X,0);const double Len=(B-A).Size();for(double E:{-6.,6.}){const V Rail[2]={A+Over*E+V(0,0,5),B+Over*E+V(0,0,5)};Sweep(M,MakeArrayView(Rail,2),1.2,3,Alu,Alu);}
    const int N=FMath::Max(2,FMath::RoundToInt(Len/16));for(int I=0;I<=N;++I){const V Q=FMath::Lerp(A,B,double(I)/N);if(I%3==0){const FSkin Slab0(M,ESurf::Concrete);Soft(M,Q+V(0,0,1.8),{9,18,5},0xaeb4b4,FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0),1);}else Rod(M,Q-Over*6+V(0,0,5.4),Q+Over*6+V(0,0,5.4),.6,Alu,3);}
    const FSkin Shell(M,ESurf::Plastic);constexpr C Wires[3]={0x2c343a,0x3f6fae,0x8a4a3c};for(int I=0;I<3;++I)Rod(M,A+Over*(I*3.-3)+V(0,0,7),B+Over*(I*3.-3)+V(0,0,7),1.2,Wires[I],4);
}
// Hot water from the sun, on every second roof between Tonga and Palau: a flat collector with the tank lying along its upper edge.
void SunHeater(Batch& M,V At,double Yaw,double Size)
{
    const FSpot Spot(M,At,Yaw,Size);const FSkin Metal0(M,ESurf::Metal);for(double E:{-34.,34.}){Rod(M,V(-34,E,1),V(26,E,34),1.8,Alu,5);Rod(M,V(26,E,1),V(26,E,34),1.8,Alu,5);Rod(M,V(-34,E,1.6),V(26,E,1.6),1.5,Alu,5);}
    {const FSpot Lean(M,V(-5,0,19),FRotator(28.5,0,0));for(double E:{-1.,1.}){Soft(M,V(0,E*21,0),{66,40,6},0xc9d0d3,FRotator::ZeroRotator,1.4);const FSkin Clear(M,ESurf::Solar);Face(M,V(-30,E*21-17,3.2),V(30,E*21-17,3.2),V(30,E*21+17,3.2),V(-30,E*21+17,3.2),0x14202c,0x1d2c3c,0x1d2c3c,0x14202c);}}
    const FSpot Lie(M,V(27,0,45),FRotator(0,0,90));Lathe(M,V(0,0,-46),{{0,0,Pale},{9,.6,Pale},{13,4,White},{13.6,8,White},{13.6,30,White},{14.6,31,Steel},{14.6,34,Steel},{13.6,35,White},{13.6,57,White},{14.6,58,Steel},{14.6,61,Steel},{13.6,62,White},{13.6,84,White},{13,88,White},{9,91.4,Pale},{0,92,Pale}},18);
}
void RoofGear(FSite& S,V Lo,V Hi,int Salt,int Pieces)
{
    if(!S.Done())return;Batch& M=S.M;const double W=Hi.X-Lo.X,D=Hi.Y-Lo.Y;const int NX=FMath::Max(1,int(W/76)),NY=FMath::Max(1,int(D/84)),All=NX*NY;
    // Walk the cells in a seeded order so gear never overlaps. No kind comes twice before every kind was there once.
    const int Start=S.Pick(Salt,All),Step=All>2?(All%2?2:All%3?3:All-1):1,First=S.Pick(Salt+7,7);V Last=V::ZeroVector;
    for(int I=0;I<FMath::Min(Pieces,All);++I)
    {
        const int Cell0=(Start+I*Step)%All;const V Q(Lo.X+(Cell0/NY+.5)*W/NX,Lo.Y+(Cell0%NY+.5)*D/NY,Lo.Z);static constexpr int Order[7]={0,1,2,3,4,5,6};const int Type=Order[(First+I*3)%7];
        switch(Type)
        {
        case 0:Condenser(M,Q,0,.92);break;
        case 1:SolarPanel(M,Q,72,54,0);break;
        case 2:{const V Run[6]={Q+V(-24,0,0),Q+V(-24,0,17),Q+V(-19,0,22),Q+V(16,0,22),Q+V(22,0,17),Q+V(22,0,4)};Duct(M,MakeArrayView(Run,6),8);const FSkin Lead(M,ESurf::Paint);for(double X:{-24.,22.})Lathe(M,Q+V(X,0,0),{{15,0,0x9aa3a6},{10,3,0x8b9598},{8.6,6,0x7b868a}},12);break;}
        case 3:Skylight(M,Q-V(26,30,0),Q+V(26,30,11));break;
        case 4:VentStack(M,Q,3,S.Seed+I);break;
        case 5:RoofHatch(M,Q,S.Side>0?90:-90);break;
        default:Condenser(M,Q,90,.8);break;
        }
        if(I==1&&(Q-Last).Size()>70&&FMath::Abs(Q.X-Last.X)<20)CableTray(M,V(Q.X+30,FMath::Min(Q.Y,Last.Y)-14,Lo.Z),V(Q.X+30,FMath::Max(Q.Y,Last.Y)+14,Lo.Z));Last=Q;
    }
}

// ---------------------------------------------------------------- factory parts

void Vault(FSite& S,V Lo,V Hi,double Rise,C Paint,C End,bool Open)
{
    Batch& M=S.M;if(S.Stage<2)return;constexpr int N=12;const double Cy=(Lo.Y+Hi.Y)*.5,W=(Hi.Y-Lo.Y)*.5,X0=Lo.X-12,X1=Hi.X+8;
    auto At=[&](double X,int I,double Off=0){const double A=I*PI/N;const V Nn=V(0,-FMath::Cos(A)*Rise,FMath::Sin(A)*W).GetSafeNormal();return V(X,Cy-FMath::Cos(A)*W,Lo.Z+FMath::Sin(A)*Rise)+Nn*Off;};
    const int Bays=FMath::Max(3,FMath::RoundToInt((X1-X0)/46));
    if(!S.Done()){const FSkin Metal0(M,ESurf::Metal);for(int B=0;B<=Bays;B+=2){TArray<V,TInlineAllocator<14>> Rib;for(int I=0;I<=N;++I)Rib.Add(At(FMath::Lerp(X0,X1,double(B)/Bays),I));Pipe(M,Rib,4,Steel,4);}for(int I:{2,6,10})Rod(M,At(X0,I),At(X1,I),3,Steel,4);return;}
    {
        const FSkin Sheet0(M,ESurf::Metal);
        for(int B=0;B<Bays;++B)
        {
            const double A0=FMath::Lerp(X0,X1,double(B)/Bays),A1=FMath::Lerp(X0,X1,double(B+1)/Bays);const C K=Vary(Paint,B,3,S.Seed,.035);const int Base=M.Pos.Num();
            for(int I=0;I<=N;++I)for(double X:{A0,A1}){const double A=I*PI/N;M.Vertex(At(X,I),V(0,-FMath::Cos(A)*Rise,FMath::Sin(A)*W).GetSafeNormal(),Shade(K,.9+.14*FMath::Sin(A)));}
            for(int I=0;I<N;++I){const int Q=Base+I*2;M.TriangleIndex(Q,Q+1,Q+3);M.TriangleIndex(Q,Q+3,Q+2);}
            if(B){TArray<V,TInlineAllocator<14>> Seam;for(int I=0;I<=N;++I)Seam.Add(At(A0,I,1));Pipe(M,Seam,1.8,Shade(Paint,1.08),3);}
        }
    }
    const FSkin Wall0(M,ESurf::Plastic);for(int Back0=Open?1:0;Back0<2;++Back0){const double X=Back0?Hi.X:Lo.X;const int Mid=M.Vertex(V(X,Cy,Lo.Z),V(Back0?1:-1,0,0),Shade(End,.95));for(int I=0;I<=N;++I)M.Vertex(V(X,At(X,I).Y,At(X,I).Z),V(Back0?1:-1,0,0),End);for(int I=0;I<N;++I)if(Back0)M.TriangleIndex(Mid,Mid+2+I,Mid+1+I);else M.TriangleIndex(Mid,Mid+1+I,Mid+2+I);}
    for(double X:{X0,X1}){TArray<V,TInlineAllocator<14>> Rim;for(int I=0;I<=N;++I)Rim.Add(At(X,I,-1));Pipe(M,Rim,4.6,Shade(Paint,.82),5);}
    if(S.Trace&&S.Place.Online){const FSkin Shine(M,ESurf::Glow);TArray<V,TInlineAllocator<14>> Led;for(int I=0;I<=N;++I)Led.Add(At(X0-5,I,-6));Pipe(M,Led,1.8,S.Trace,4);}
}
void Sawtooth(FSite& S,V Lo,V Hi,int Teeth,double Rise,C Paint,C Frame)
{
    Batch& M=S.M;if(S.Stage<2)return;const double Run=(Hi.X-Lo.X)/Teeth,Z=Lo.Z;
    for(int I=0;I<Teeth;++I)
    {
        const double X0=Lo.X+I*Run,X1=X0+Run;Slope(S,V(X1,Lo.Y-6,Z),V(X1,Hi.Y+6,Z),V(X0-X1-4,0,Rise),Paint);if(!S.Done())continue;
        {const FSkin Clear(M,ESurf::Glass);const FFace F=SideOf(V(X0,Lo.Y,Z),V(X1,Hi.Y,Z+Rise),Front);const double Len=Hi.Y-Lo.Y;const int N=FMath::Max(3,int(Len/60));for(int J=0;J<N;++J)PlateOn(M,F,J*Len/N,(J+1)*Len/N,0,Rise-3,0,Vary(Pane,I,J,S.Seed,.04));}
        const FSkin Edge(M,ESurf::Plastic);const double Len=Hi.Y-Lo.Y;const int N=FMath::Max(3,int(Len/60));for(int J=0;J<=N;++J)Rod(M,V(X0-1.5,Lo.Y+J*Len/N,Z),V(X0-1.5,Lo.Y+J*Len/N,Z+Rise),2.4,Frame,4);
        const V Top[2]={V(X0-4,Lo.Y-7,Z+Rise+1),V(X0-4,Hi.Y+7,Z+Rise+1)};Sweep(M,MakeArrayView(Top,2),11,7,Frame,Frame);
        for(double E:{Lo.Y-3,Hi.Y+3}){const V A(X0,E,Z),B(X1,E,Z),D(X0,E,Z+Rise);if(E<0)M.Tri(A,B,D,Shade(Paint,.93));else M.Tri(B,A,D,Shade(Paint,.93));}
    }
}
void Silo(Batch& M,V At,double R,double High,C Band)
{
    {const FSkin Base(M,ESurf::Concrete);Lathe(M,At,{{R+9,-14,Concrete},{R+9,6,Shade(Concrete,1.05)},{R-2,8,Concrete}},18);}
    const FSkin Steel0(M,ESurf::Metal);TArray<FTurn,TInlineAllocator<48>> T;const int Rings=FMath::Max(5,int(High/28));
    for(int I=0;I<=Rings;++I){const double Z=7+High*I/Rings,Q=double(I)/Rings;const C K=Q>.64&&Q<.8?Band:I%2?C(0xd3dbde):C(0xc3ccd0);T.Add({R,Z,Shade(K,.93)});if(I<Rings){T.Add({R+2.4,Z+High/Rings*.32,K});T.Add({R+2.4,Z+High/Rings*.68,K});}}
    Lathe(M,At,T,18);Lathe(M,At+V(0,0,7+High),{{R+6,-3,Alu},{R+6,1,Alu},{R*.3,R*.5,0xdde4e6},{R*.3,R*.5+9,Alu},{0,R*.5+13,Alu}},18);
    // Ladder with hoops.
    for(double E:{-8.,8.})Rod(M,At+V(-R-5,E,14),At+V(-R-5,E,High+18),1.7,Yellow,4);for(int I=0;I<High/26;++I)Rod(M,At+V(-R-5,-8,24+I*26),At+V(-R-5,8,24+I*26),1.3,Yellow,3);
    for(double Z=78;Z<High;Z+=62)Pipe(M,{At+V(-R-4,-10,Z),At+V(-R-18,-12,Z),At+V(-R-25,0,Z),At+V(-R-18,12,Z),At+V(-R-4,10,Z)},1.3,Yellow,3);
}
void Chimney(FSite& S,V At,double R,double High,C Band,int Smokes)
{
    Batch& M=S.M;const FSkin Steel0(M,ESurf::Plastic);
    Lathe(M,At,{{R+7,0,Steel},{R+7,8,Steel},{R,12,White},{R*.96,High*.7,White},{R*.96,High*.7,Band},{R*.94,High*.8,Band},{R*.94,High*.8,White},{R*.92,High*.9,White},{R*.92,High*.9,Band},{R*.9,High-5,Band},{R+2.5,High-5,Steel},{R+2.5,High,Steel},{R*.7,High,Ink},{0,High-6,Ink}},14);
    for(double E:{-1.,1.})Rod(M,At+V(0,E*(R+34),0),At+V(0,E*R*.9,High*.5),1.4,Steel,3);if(Smokes)S.Vent(At+V(0,0,High+4),Smoke,1.2);{const FSkin Shine(M,ESurf::Glow);Spark(M,At+V(-R*.6,0,High+3),3.6,0xff5b4a);}
}
void Tank(Batch& M,V A,V B,double R,C K,C Band)
{
    const V D=(B-A).GetSafeNormal();{const FSkin Shell(M,ESurf::Metal);Worm(M,{{A-D*R*.34,.3,Shade(K,.95)},{A-D*R*.26,R*.55,K},{A,R*.96,K},{A+D*4,R,K},{FMath::Lerp(A,B,.42),R,K},{FMath::Lerp(A,B,.42),R+1.2,Band},{FMath::Lerp(A,B,.58),R+1.2,Band},{FMath::Lerp(A,B,.58),R,K},{B-D*4,R,K},{B,R*.96,K},{B+D*R*.26,R*.55,K},{B+D*R*.34,.3,Shade(K,.95)}},16);
    Lathe(M,FMath::Lerp(A,B,.3)+V(0,0,R-3),{{10,0,Steel},{10,9,Alu},{0,11,Alu}},8);}
    const FSkin Foot(M,ESurf::Concrete);const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));for(double T:{.2,.8}){const V Q=FMath::Lerp(A,B,T);Soft(M,V(Q.X,Q.Y,(Q.Z-R*.5)*.5-3),{14,R*1.5,Q.Z-R*.5+6},Concrete,FRotator(0,Yaw,0),2);}
}
void Conveyor(Batch& M,V A,V B,double Wide,C K,double GroundZ)
{
    const FSpot Whole(M,V::ZeroVector);const double Len=(B-A).Size();
    {
        const FSpot Spot(M,A,(B-A).Rotation());{const FSkin Belt(M,ESurf::Cloth);Soft(M,V(Len*.5,0,-4),{Len,Wide-6,8},Rubber,FRotator::ZeroRotator,1.4);}
        const FSkin Metal0(M,ESurf::Plastic);for(double E:{-1.,1.})Soft(M,V(Len*.5,E*Wide*.5,-3),{Len+10,6,15},K,FRotator::ZeroRotator,1.6);for(double X:{0.,Len}){const FSpot Roll(M,V(X,0,-4),FRotator(0,0,90));Lathe(M,V(0,0,-Wide*.5),{{0,0,Steel},{6,0,Steel},{6,Wide,Steel},{0,Wide,Steel}},8);}
    }
    const FSkin Metal0(M,ESurf::Metal);const int Legs=FMath::Max(2,int(Len/95)+1);const V Out=V::CrossProduct((B-A).GetSafeNormal(),V::UpVector).GetSafeNormal()*Wide*.46;for(int I=0;I<Legs;++I){const V Q=FMath::Lerp(A,B,(I+.35)/(Legs-.3))-V(0,0,8);for(double E:{-1.,1.})Rod(M,V(Q.X+Out.X*E,Q.Y+Out.Y*E,GroundZ-6),Q+Out*E,2.4,Steel,4);}
}
void BeltGoods(Batch& M,V A,V B,int Count,double Time,int What)
{
    const FRotator Turn=(B-A).Rotation();const TGuardValue<int> Simple(M.Detail,0);
    for(int I=0;I<Count;++I)
    {
        const double T=FMath::Frac(Time*24./(B-A).Size()+double(I)/Count);const FSpot Spot(M,FMath::Lerp(A,B,T),Turn);const FSkin Shell(M,What==Sacks?ESurf::Cloth:ESurf::Plastic);
        switch(What)
        {
        case Sacks:Soft(M,V(0,0,8),{38,26,16},0xfff3dc,FRotator::ZeroRotator,6);Soft(M,V(0,0,8.6),{9,27,16.6},Azure,FRotator::ZeroRotator,5);break;
        case Tins:Lathe(M,V::ZeroVector,{{9,0,Alu},{9.6,2,Coral},{9.6,16,Coral},{9,18,Alu},{0,18,0xe4eaec}},9);break;
        case Eggs:M.Oval(V(0,0,6.5),V(7.6,6,6.4),I%3==1?0xf0cfa8:0xfff4e4,7,5);break;
        default:Soft(M,V(0,0,11),{26.+I%2*8,24,21},I%2?0xcf9f66:0xe0b27a,FRotator(0,I%3*7,0),1.6);Soft(M,V(0,0,11),{8,24.6,21.6},0xf4e3c4,FRotator(0,I%3*7,0),1);break;
        }
    }
}
}
