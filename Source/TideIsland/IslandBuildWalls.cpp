#include "IslandBuildProps.h"

namespace Tide::Clay::Kit
{
// ---------------------------------------------------------------- planes

FFace SideOf(V Lo,V Hi,int Dir,double* Length)
{
    if(Length)*Length=Dir<2?Hi.Y-Lo.Y:Hi.X-Lo.X;
    switch(Dir)
    {
    case Front:return {V(Lo.X,Hi.Y,Lo.Z),V(0,-1,0),V(-1,0,0)};
    case Back: return {V(Hi.X,Lo.Y,Lo.Z),V(0,1,0),V(1,0,0)};
    case Left: return {V(Lo.X,Lo.Y,Lo.Z),V(1,0,0),V(0,-1,0)};
    default:   return {V(Hi.X,Hi.Y,Lo.Z),V(-1,0,0),V(0,1,0)};
    }
}
void Pillow(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D0,double D1,double Bevel,C K,double Puff)
{
    if(A1-A0<.5||Z1-Z0<.5)return;
    const double B=FMath::Min(Bevel,FMath::Min(A1-A0,Z1-Z0)*.4);
    const V Up=V::UpVector;const int I=M.Pos.Num();
    const double SA[4]={-1,1,1,-1},SZ[4]={-1,-1,1,1};
    for(int J=0;J<4;++J)
        M.Vertex(F.At(SA[J]<0?A0:A1,SZ[J]<0?Z0:Z1,D0),(F.U*SA[J]*.7+Up*SZ[J]*.7+F.N*.72).GetSafeNormal(),Shade(K,SZ[J]<0?.8:.9));
    for(int J=0;J<4;++J)
        M.Vertex(F.At(SA[J]<0?A0+B:A1-B,SZ[J]<0?Z0+B:Z1-B,D1),(F.N+F.U*SA[J]*Puff*.3+Up*SZ[J]*Puff*.3).GetSafeNormal(),Shade(K,SZ[J]<0?.98:1.01));
    M.TriangleIndex(I+4,I+5,I+6);M.TriangleIndex(I+4,I+6,I+7);
    for(int J=0;J<4;++J){const int A=I+J,D=I+(J+1)%4;M.TriangleIndex(A,D,D+4);M.TriangleIndex(A,D+4,A+4);}
}
void PlateOn(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C K){M.Quad(F.At(A0,Z0,D),F.At(A1,Z0,D),F.At(A1,Z1,D),F.At(A0,Z1,D),K);}

// ---------------------------------------------------------------- small things on walls

static void Dot(Batch& M,const FFace& F,double A,double Z,double D,double R,C K)
{
    const int I=M.Pos.Num();for(int J=0;J<6;++J){const double T=J*PI/3;M.Vertex(F.At(A+FMath::Cos(T)*R,Z+FMath::Sin(T)*R,D),F.N,K);}for(int J=1;J<5;++J)M.TriangleIndex(I,I+J,I+J+1);
}
void Score(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C Wall)
{
    // A groove: the dark line and the lower lip that catches the light. A true groove would cut the wall into pieces for the same picture.
    const FSkin Coat(M,ESurf::Paint);const C Deep=Shade(Wall,.58),Lip=Shade(Wall,1.12);
    if(A1-A0>=Z1-Z0){PlateOn(M,F,A0,A1,Z1-1.7,Z1,D,Deep);PlateOn(M,F,A0,A1,Z1-2.7,Z1-1.7,D,Lip);}
    else {PlateOn(M,F,A0,A0+1.7,Z0,Z1,D,Deep);PlateOn(M,F,A0+1.7,A0+2.6,Z0,Z1,D,Lip);}
}
void Louvre(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,C K,double Slat)
{
    const FSkin Metal0(M,ESurf::Plastic);PlateOn(M,F,A0+1,A1-1,Z0+1,Z1-1,D+.3,Shade(K,.42));Frame(M,F,A0,A1,Z0,Z1,2,D-.4,D+2.2,.7,K);
    const int N=FMath::Max(2,FMath::RoundToInt((Z1-Z0-4)/Slat));const double Step=(Z1-Z0-4)/N;
    for(int I=0;I<N;++I){const double Z=Z0+2+I*Step;Moulding(M,F,A0+2,A1-2,{P(D+.4,Z+Step*.95),P(D+1.9,Z+Step*.3),P(D+.4,Z+Step*.2)},K,false);}
}
void Shutters(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Wide,C K)
{
    // Folded back flat against the wall, on hinges, held by a little catch.
    for(int Side0:{-1,1})
    {
        const double B0=Side0<0?A0-Wide-1.2:A1+1.2,B1=B0+Wide,Mid=(Z0+Z1)*.5;const FSkin Wood0(M,ESurf::Plastic);
        Pillow(M,F,B0,B1,Z0,Z1,.6,2.2,.5,Shade(K,.74));Frame(M,F,B0,B1,Z0,Z1,3.2,1.6,4.6,.7,K);Pillow(M,F,B0+3,B1-3,Mid-1.8,Mid+1.8,1.6,4.4,.6,K);
        const int N=FMath::Max(3,FMath::RoundToInt((Z1-Z0-8)/5.4));const double Step=(Z1-Z0-7)/N;
        for(int I=0;I<N;++I){const double Z=Z0+3.5+I*Step;if(FMath::Abs(Z+Step*.5-Mid)<Step*.6)continue;Moulding(M,F,B0+3,B1-3,{P(2.2,Z+Step*.92),P(4.1,Z+Step*.26),P(2.2,Z+Step*.16)},Shade(K,1.02),false);}
        const double Pin=Side0<0?B1:B0;for(double Q:{.16,.84})Pillow(M,F,Pin-1.4,Pin+1.4,FMath::Lerp(Z0,Z1,Q)-2.4,FMath::Lerp(Z0,Z1,Q)+2.4,2,5.6,.5,Ink);
    }
}
void FlowerBox(Batch& M,const FFace& F,double A0,double A1,double Z,C K,int Seed,C Flower)
{
    // Z is the sill it hangs under. A trough on two brackets, soil, a cushion of green that hangs over the front, blossoms.
    const double Len=A1-A0,Mid=(A0+A1)*.5;const FRotator Turn(0,F.Yaw(),0);
    {const FSkin Shell(M,ESurf::Plastic);Moulding(M,F,A0,A1,{P(1.5,Z-1),P(15,Z-1),P(16,Z-2.4),P(16,Z-4),P(14.6,Z-4.4),P(12.6,Z-16),P(1.5,Z-16)},K);for(double Q:{.2,.8})Moulding(M,F,FMath::Lerp(A0,A1,Q)-1,FMath::Lerp(A0,A1,Q)+1,{P(.2,Z-13),P(9,Z-16),P(9,Z-18),P(.2,Z-27)},Ink);}
    const FSkin Leaf(M,ESurf::Leaf,.08);const int Old=M.TileSeed;M.TileSeed=Seed;const int N=FMath::Max(3,FMath::RoundToInt(Len/14));const C Green0=M.SeasonId==3?0x86a08a:Leafy;
    for(int I=0;I<N;++I)
    {
        const double A=A0+5+(Len-10)*(I+.5)/N,R=6.4+Noise(I,1,Seed)*2.6;M.Oval(F.At(A,Z+1.5+Noise(I,2,Seed)*2,8.6),V(R,R,R*.86),Vary(Green0,I,3,Seed,.12),7,4,.2);
        if(Noise(I,7,Seed)>.4)M.Oval(F.At(A+3,Z-6-Noise(I,8,Seed)*4,16),V(4.4,4.4,6.4),Vary(Green0,I,9,Seed,.12),6,4,.2);
        for(int J=0;J<4;++J){const double T=J*2.3+I,U=.4+.5*Noise(I,J+10,Seed);const V Out=F.U*FMath::Cos(T)*U+F.N*(FMath::Sin(T)*U*.8+.3);Spark(M,F.At(A,Z+1.5,8.6)+Out*R*1.05+V(0,0,R*(1.15-U*.55)),2.3,J%4==3?C(White):Flower);}
    }
    M.TileSeed=Old;(void)Mid;(void)Turn;
}
void MeterBox(Batch& M,const FFace& F,double A,double Z,double Top)
{
    const FSkin Shell(M,ESurf::Plastic);const FRotator Turn(0,F.Yaw(),0);constexpr C Case=0xd9dedb;
    Soft(M,F.At(A,Z+18,5),V(24,9,36),Case,Turn,1.6);Pillow(M,F,A-13.2,A+13.2,Z+35,Z+37.4,0,11.6,.8,Shade(Case,.92));                     // cabinet and its little rain cap
    Pillow(M,F,A-9.6,A+9.6,Z+2.6,Z+33,9,10,.6,Shade(Case,1.03));PlateOn(M,F,A-6,A+6,Z+19,Z+29,10.1,0x33424b);Dot(M,F,A,Z+24,10.3,3.4,0xe9efe9);Dot(M,F,A+7,Z+14,10.4,1.1,Ink);
    PlateOn(M,F,A-3.6,A+3.6,Z+6,Z+12,10.1,LineYellow);
    for(double E:{-6.,0.}){Rod(M,F.At(A+E,Z+37,3.4),F.At(A+E,Top,3.4),1.5,0xc9cfcc,5);for(double Q=Z+58;Q<Top-8;Q+=44)Pillow(M,F,A+E-3,A+E+3,Q,Q+2.6,0,5.4,.5,Steel);}
    Rod(M,F.At(A+5,Z,4),F.At(A+5,Z-60,4),2,0xb7bebb,5);
}
void HoseReel(Batch& M,const FFace& F,double A,double Z)
{
    {const FSkin Metal0(M,ESurf::Metal);Pipe(M,{F.At(A-16,Z-34,2.4),F.At(A-16,Z+10,2.4),F.At(A-16,Z+12,6),F.At(A-16,Z+9,9)},1.5,0xb98a4a,5);Rosette(M,F,A-16,Z+15,3,3.4,2.2,Coral,Coral,8);}
    const FSkin Rubber0(M,ESurf::Plastic);Rosette(M,F,A,Z,0,7,11,Steel,Alu);
    for(int Ring=0;Ring<3;++Ring){TArray<V,TInlineAllocator<20>> Way;const double R=11.4-(Ring==1)*1.6;for(int I=0;I<=14;++I){const double T=I*2*PI/14;Way.Add(F.At(A+FMath::Cos(T)*R,Z+FMath::Sin(T)*R*1.06,3+Ring*3.1));}Pipe(M,Way,1.8,Ring==1?C(0x3f9c5a):C(0x47aa65),5);}
    Pipe(M,{F.At(A+11,Z-3,9.5),F.At(A+13,Z-16,8),F.At(A+8,Z-25,6),F.At(A+2,Z-21,8)},1.7,0x47aa65,5);
}
void Glazing(Batch& M,const FFace& F,const FSpan2& Q,const FSpan2& Whole,double D,int Seed)
{
    const FSkin Clear(M,ESurf::Glass);const double W=FMath::Max(1.,Whole.A1-Whole.A0),H=FMath::Max(1.,Whole.Z1-Whole.Z0);const int I=M.Pos.Num();
    M.Quad(F.At(Q.A0,Q.Z0,D),F.At(Q.A1,Q.Z0,D),F.At(Q.A1,Q.Z1,D),F.At(Q.A0,Q.Z1,D),Pane);
    // What the shader wants to know travels in colour and wind weight, neither of which glass needs: red and green say where on the opening
    // this is, blue who lives there, and the weight how big the opening is, in tenths of a metre. See S==14 in clay.py.
    const double Size0=FMath::Clamp(FMath::RoundToInt(W/10),2,63)*32+FMath::Clamp(FMath::RoundToInt(H/10),2,31);const uint8 Who=uint8(uint32(Seed)*2654435761u>>24);
    const double A[4]={Q.A0,Q.A1,Q.A1,Q.A0},Z[4]={Q.Z0,Q.Z0,Q.Z1,Q.Z1};
    for(int J=0;J<4&&I+J<M.Pos.Num();++J){M.Col[I+J]=FColor(uint8(FMath::Clamp(FMath::RoundToInt((A[J]-Whole.A0)/W*255),0,255)),uint8(FMath::Clamp(FMath::RoundToInt((Z[J]-Whole.Z0)/H*255),0,255)),Who,255);M.UV[I+J].Y=Size0;}
}

// ---------------------------------------------------------------- walls

namespace
{
struct FWall
{
    FFace F;double Len=0,High=0,Peak=0,Band=0;C Paint=White,BandPaint=0;EWall Skin=EWall::Render;TArrayView<const FHole> Holes;int Seed=1;
    double Ends(double Z) const {return Peak>0&&Z>High?FMath::Clamp((Z-High)/Peak,0.,1.)*.5*Len:0.;}
    double Roofline(double A) const {return Peak>0?High+Peak*(1.-FMath::Abs(2*A/Len-1.)):High;}
};
using FSpans=TArray<P,TInlineAllocator<10>>;
using FCuts=TArray<double,TInlineAllocator<32>>;
// What is left of the wall between two heights once the openings are taken out.
FSpans Free(const FWall& W,double Z0,double Z1,double Margin=0)
{
    const double E=W.Ends(Z1);FSpans S;S.Add(P(E,W.Len-E));
    for(const auto& H:W.Holes)if(H.Z-Margin<Z1-.05&&H.Z+H.H+Margin>Z0+.05)
    {
        const double A=W.F.Map(H.At),A0=A-H.W*.5-Margin,A1=A+H.W*.5+Margin;FSpans Next;
        for(const P& Q:S)
        {
            if(A1<=Q.X||A0>=Q.Y){Next.Add(Q);continue;}
            if(A0>Q.X+.5)Next.Add(P(Q.X,A0));
            if(A1<Q.Y-.5)Next.Add(P(A1,Q.Y));
        }
        S=MoveTemp(Next);
    }
    return S;
}
// Heights where rows must break: every sill and head, then regular lines that keep clear of them.
FCuts Lines(const FWall& W,double Bottom,double Top,double Row)
{
    FCuts Cuts;Cuts.Add(Bottom);Cuts.Add(Top);
    for(const auto& H:W.Holes)for(double Z:{H.Z,H.Z+H.H})if(Z>Bottom+.1&&Z<Top-.1)Cuts.AddUnique(Z);
    if(W.Peak>0&&W.High>Bottom&&W.High<Top)Cuts.AddUnique(W.High);
    if(W.Band>Bottom&&W.Band<Top)Cuts.AddUnique(W.Band);
    const int Fixed=Cuts.Num();
    for(double Z=Bottom+Row;Z<Top-Row*.4;Z+=Row)
    {
        bool Clear=true;for(int I=0;I<Fixed;++I)Clear&=FMath::Abs(Cuts[I]-Z)>Row*.36;
        if(Clear)Cuts.Add(Z);
    }
    Cuts.Sort();return Cuts;
}
C Grime(C Base,double A,double Z,int Seed)
{
    const C Out=Shade(Base,1.+(Noise(int(A/47.),int(Z/43.),Seed)-.5)*.03);
    return Z<20?Mix(Out,0x8f9296,(1.-Z/20.)*.2):Out;            // splash line near the ground
}
void Backing(Batch& M,const FWall& W,C K,double Top)
{
    const FCuts Cuts=Lines(W,0,Top,66);
    for(int I=0;I+1<Cuts.Num();++I)
    {
        const double Z0=Cuts[I],Z1=Cuts[I+1];if(Z1-Z0<.1)continue;
        const C Base=W.Band>0&&Z1<=W.Band+.1?W.BandPaint:K;
        const double Lean0=W.Ends(Z0),Lean1=W.Ends(Z1);
        for(const P& Q:Free(W,Z0,Z1))
        {
            const int N=FMath::Max(1,FMath::CeilToInt((Q.Y-Q.X)/86.));
            for(int J=0;J<N;++J)
            {
                double A=FMath::Lerp(Q.X,Q.Y,double(J)/N),B=FMath::Lerp(Q.X,Q.Y,double(J+1)/N);const double A1=A,B1=B;
                // Gable rows widen downwards. The top row closes to a point, so place it by share instead of scale.
                if(Lean1>0){A=FMath::Lerp(Lean0,W.Len-Lean0,double(J)/N);B=FMath::Lerp(Lean0,W.Len-Lean0,double(J+1)/N);}
                const C K0=Grime(Base,A,Z0,W.Seed),K1=Grime(Base,B,Z0,W.Seed),K2=Grime(Base,B1,Z1,W.Seed),K3=Grime(Base,A1,Z1,W.Seed);
                if(FMath::Abs(B1-A1)<.5)M.Gradient(W.F.At(A,Z0),W.F.At(B,Z0),W.F.At((A1+B1)*.5,Z1),K0,K1,K2);
                else Face(M,W.F.At(A,Z0),W.F.At(B,Z0),W.F.At(B1,Z1),W.F.At(A1,Z1),K0,K1,K2,K3);
            }
        }
    }
}
void Panels(Batch& M,const FWall& W,double Bottom,double Top,double Row,double Wide,double Proud,ESurf Surf,C K,double Drift)
{
    const FSkin Skin(M,Surf);const FCuts Cuts=Lines(W,Bottom,Top,Row);
    for(int R=0;R+1<Cuts.Num();++R)for(const P& Q:Free(W,Cuts[R],Cuts[R+1]))
    {
        double A=Q.X;
        while(A<Q.Y-1)
        {
            double B=(FMath::FloorToDouble(A/Wide+.02)+1)*Wide;if(B-A<Wide*.3)B+=Wide;if(Q.Y-B<Wide*.3)B=Q.Y;
            const C Tint=W.Band>0&&Cuts[R+1]<=W.Band+.1?W.BandPaint:K;
            const C Tone=Vary(Tint,int(A/Wide),R,W.Seed,Drift);Pillow(M,W.F,A+.7,B-.7,Cuts[R]+.7,Cuts[R+1]-.7,-.3,Proud,1.,Tone,.03);
            if(Surf==ESurf::Concrete&&B-A>54&&Cuts[R+1]-Cuts[R]>40)for(double E:{A+13,B-13})for(double Z:{Cuts[R]+12,Cuts[R+1]-12})Dot(M,W.F,E,Z,Proud+.15,1.7,Shade(Tone,.62));   // where the shuttering was tied together
            A=B;
        }
    }
}
void Bricks(Batch& M,const FWall& W,double From,double Top,double Share)
{
    // A flat brick field with some bricks standing proud. The shader draws the joints on a 29 x 12 bond.
    const FSkin Skin(M,ESurf::Brick);constexpr double High=12,Long=29;
    for(int R=0;From+(R+1)*High<Top;++R)
    {
        const double Z=From+R*High;const auto Open=Free(W,Z,Z+High,3);
        for(int I=0;I*Long<W.Len;++I)
        {
            if(Noise(I,R,W.Seed+21)>Share)continue;
            const double A=I*Long+(R%2)*Long*.5,B=A+Long;bool Fits=false;
            for(const P& Q:Open)Fits|=A>=Q.X&&B<=Q.Y;
            if(Fits)Pillow(M,W.F,A+.8,B-.8,Z+.8,Z+High-.8,-.3,1.5,1.2,Vary(W.Paint,I,R,W.Seed+8,.13),.08);
        }
    }
}
// Vertical strips that stop at openings and follow a gable. Used for cladding boards and ribbed sheet.
template<typename F> void Uprights(const FWall& W,double From,double Top,double Wide,F&& Draw)
{
    const int N=FMath::Max(2,FMath::RoundToInt(W.Len/Wide));const double Step=W.Len/N;
    for(int I=0;I<N;++I)
    {
        const double A=I*Step,Mid=A+Step*.5;TArray<P,TInlineAllocator<5>> Runs;Runs.Add(P(From,FMath::Min(Top,W.Roofline(Mid))));
        for(const auto& H:W.Holes)
        {
            const double Q=W.F.Map(H.At);if(Q+H.W*.5<=A+1||Q-H.W*.5>=A+Step-1)continue;
            for(int J=0;J<Runs.Num();++J)if(H.Z<Runs[J].Y&&H.Z+H.H>Runs[J].X){const P Old=Runs[J];Runs[J].Y=H.Z;Runs.Add(P(H.Z+H.H,Old.Y));break;}
        }
        // Trim the strip to the opening, not to the grid, so windows need not line up with boards.
        double A0=A,A1=A+Step;
        for(int J=0;J<Runs.Num();++J)if(Runs[J].Y-Runs[J].X>3)Draw(I,J,A0,A1,Runs[J].X,Runs[J].Y);
    }
}
void Clad(FSite& S,const FWall& Given)
{
    Batch& M=S.M;FWall W=Given;const double Top=FMath::Min(W.High+W.Peak,S.Cut);if(Top<=1)return;
    if(!S.Done())
    {
        // Bare concrete block while it goes up, with a thick top and an inside you can look into.
        W.Skin=EWall::Concrete;W.Paint=0xb3b8ba;W.Band=0;
        const FSkin Raw(M,ESurf::Concrete);
        for(const P& Q:Free(W,Top-1,Top+.1))Face(M,W.F.At(Q.X,Top),W.F.At(Q.Y,Top),W.F.At(Q.Y,Top,-15),W.F.At(Q.X,Top,-15),0xd2d5d5);
        FWall Inner=W;Inner.F={W.F.At(W.Len,0,-15),-W.F.U,-W.F.N};Backing(M,Inner,0x969b9e,Top);
    }
    const V Up=V::UpVector;
    switch(W.Skin)
    {
    case EWall::Render:{const FSkin Coat(M,ESurf::Paint);Backing(M,W,W.Paint,Top);}break;
    case EWall::Tile:{const FSkin Grout(M,ESurf::Paint);Backing(M,W,Shade(W.Paint,.86),Top);}Panels(M,W,0,Top,22,44,.9,ESurf::Tile,W.Paint,.03);break;
    case EWall::Concrete:{const FSkin Joint(M,ESurf::Concrete);Backing(M,W,Shade(W.Paint,.8),Top);}Panels(M,W,0,Top,S.Done()?76:26,S.Done()?112:48,1.1,ESurf::Concrete,W.Paint,.035);break;
    case EWall::Brick:{const FSkin Clay0(M,ESurf::Brick);Backing(M,W,W.Paint,Top);}Bricks(M,W,FMath::Max(0.,W.Band),Top,.13);break;
    case EWall::Board:
    {
        // Boards on battens: dark air between them, and here and there a joint where two lengths meet.
        const FSkin Wood0(M,ESurf::Wood,0,Up);Backing(M,W,Shade(W.Paint,.40),Top);
        Uprights(W,FMath::Max(3.,W.Band),Top,19,[&](int I,int J,double A0,double A1,double Z0,double Z1)
        {
            const double Cut0=Z1-Z0>92&&Noise(I,J,W.Seed+3)>.35?FMath::Lerp(Z0,Z1,.25+.5*Noise(I,J+5,W.Seed+3)):Z1;
            for(int Part=0;Part<(Cut0<Z1?2:1);++Part)Pillow(M,W.F,A0+.85,A1-.85,Part?Cut0+1.:Z0,Part?Z1:Cut0,-.4,2.6,1.1,Vary(W.Paint,I,J+Part*3,W.Seed+6,.10),.08);
        });
        break;
    }
    case EWall::Sheet:
    {
        const FSkin Steel0(M,ESurf::Plastic,0,Up);Backing(M,W,Shade(W.Paint,.72),Top);
        Uprights(W,FMath::Max(3.,W.Band),Top,17.5,[&](int I,int,double A0,double A1,double Z0,double Z1)
        {
            const C Tint=Vary(W.Paint,I/4,3,W.Seed,.025);const int B=M.Pos.Num();const double Step=A1-A0;
            constexpr double Off[4]={0,.18,.62,.8},Deep[4]={.4,3.8,3.8,.4},Turn[4]={-.8,-.35,.35,.8};
            for(int Row=0;Row<2;++Row)for(int Q=0;Q<4;++Q)M.Vertex(W.F.At(A0+Step*Off[Q],Row?Z1:Z0,Deep[Q]),(W.F.N+W.F.U*Turn[Q]).GetSafeNormal(),Shade(Tint,Q==1||Q==2?1.02:.88));
            for(int Q=0;Q<3;++Q){M.TriangleIndex(B+Q,B+Q+1,B+Q+5);M.TriangleIndex(B+Q,B+Q+5,B+Q+4);}
        });
        break;
    }
    }
}
bool Fits(const FWall& W,double A0,double A1,double Z0,double Z1)
{
    if(A0<3||A1>W.Len-3||Z1>W.High-3)return false;for(const P& Q:Free(W,Z0,Z1,5))if(A0>=Q.X&&A1<=Q.Y)return true;return false;
}
// What a finished wall has at its foot, its joints and the few things somebody has screwed to it.
void Finish(FSite& S,const FWall& W,int Dir,bool Low,double Line,bool Sharp0,bool Sharp1)
{
    Batch& M=S.M;const double Proud=W.Skin==EWall::Sheet?4.8:W.Skin==EWall::Board?3.8:2.6;const C Wall=W.Band>0?W.BandPaint:W.Paint;
    auto Ends=[&](const P& Q,double More){return P(Q.X<.1&&Sharp0?-More:Q.X,Q.Y>W.Len-.1&&Sharp1?W.Len+More:Q.Y);};
    if(Low)
    {
        // Plinth: darker, a little proud, sloped on top so that rain runs off.
        const FSkin Stone0(M,ESurf::Concrete);for(const P& Q:Free(W,0,13)){const P E=Ends(Q,Proud);Moulding(M,W.F,E.X,E.Y,{P(-.4,14.5),P(Proud,12.4),P(Proud,-1)},W.Skin==EWall::Brick||W.Skin==EWall::Sheet||W.Skin==EWall::Board?C(0x9aa1a4):Mix(Wall,0x8b9296,.52));}
    }
    else
    {
        // An upper floor ends in a drip edge.
        const FSkin Coat(M,ESurf::Plastic);for(const P& Q:Free(W,0,8)){const P E=Ends(Q,Proud+.4);Moulding(M,W.F,E.X,E.Y,{P(-.4,8.4),P(Proud+.4,7.4),P(Proud+.4,.6),P(Proud-1,-1.4),P(-.4,-1.4)},W.Skin==EWall::Brick?C(0xaab0b2):Shade(Wall,.84));}
    }
    if(W.Skin==EWall::Render)
    {
        if(Line>0)for(const P& Q:Free(W,Line-3,Line,1))Score(M,W.F,Q.X,Q.Y,Line-3,Line,.5,Line>W.Band?W.Paint:W.BandPaint);
        const double Top=Line>0?Line-3:W.High-6;
        for(const P& Q:Free(W,15,Top,8))if(Q.Y-Q.X>132){const int N=FMath::Max(1,int((Q.Y-Q.X)/118));for(int I=1;I<=N;++I)Score(M,W.F,FMath::Lerp(Q.X,Q.Y,double(I)/(N+1))-1.3,FMath::Lerp(Q.X,Q.Y,double(I)/(N+1))+1.3,Low?14.:8.,Top,.5,W.Paint);}
    }
    if(W.Skin==EWall::Brick&&Line>0){const FSkin Stone0(M,ESurf::Concrete);for(const P& Q:Free(W,W.High-17,W.High-9,2))Moulding(M,W.F,Ends(Q,2).X,Ends(Q,2).Y,{P(-.4,W.High-9),P(2.8,W.High-10),P(2.8,W.High-15),P(-.4,W.High-17)},Shade(W.Paint,.82));}
    if(Dir==Front||W.High<96||W.Len<110)return;
    auto Luck=[&](int I){return Noise(I,Dir*7+int(W.F.O.Z),S.Seed+5);};
    for(int I=0;I<4;++I){const double A=FMath::Lerp(26.,W.Len-26,Luck(I)),Z=W.High-37;if(!Fits(W,A-11,A+11,Z,Z+16))continue;if(Luck(9)<.55)Louvre(M,W.F,A-10,A+10,Z,Z+15,W.Skin==EWall::Sheet?4.:W.Skin==EWall::Board?2.:0,Mix(W.Paint,0xe9eeee,.6));else {const FSkin Shell(M,ESurf::Plastic);Rosette(M,W.F,A,Z+7,W.Skin==EWall::Sheet?3.:0,8,3,0xdde2e2,0xeef1f1);Rosette(M,W.F,A,Z+7,W.Skin==EWall::Sheet?6.:3,5,2.4,Steel,0x59656a,8);}break;}
    if(!Low||S.Side!=(Dir==Left?-1:Dir==Right?1:0))return;
    const double Rear=Dir==Left?W.Len-24:24;if(Fits(W,Rear-15,Rear+15,58,100))MeterBox(M,W.F,Rear,60,W.High-8);
    if(S.Homely&&Luck(12)<.6){const double A=Dir==Left?W.Len*.42:W.Len*.58;if(Fits(W,A-22,A+16,8,56))HoseReel(M,W.F,A,40);}
}
}
void Raise(FSite& S,const FMass& Q)
{
    Batch& M=S.M;const double Whole=S.Cut;S.Cut=Whole-Q.Lo.Z;   // each block measures from its own floor
    S.Bulk+=Q.Lo;S.Bulk+=Q.Hi;
    {const V A=S.Root.InverseTransformPosition(M.Frame.TransformPosition(Q.Lo)),B=S.Root.InverseTransformPosition(M.Frame.TransformPosition(Q.Hi));if(A.Z<40)S.Life.Halls.Add(FBox(A.ComponentMin(B),A.ComponentMax(B)));}
    const bool Flat=Q.Skin==EWall::Render||Q.Skin==EWall::Tile||Q.Skin==EWall::Concrete;
    auto Here=[&](int Dir){return !(Q.Skip>>Dir&1);};
    // Upright edges are rounded where two walls of a flat skin meet.
    const double Round=Flat&&S.Done()&&Q.Gable<=0?FMath::Min3(Q.Round,(Q.Hi.X-Q.Lo.X)*.3,(Q.Hi.Y-Q.Lo.Y)*.3):0;
    auto Soft0=[&](int X,int Y){return Round>.5&&Here(X)&&Here(Y);};
    // One level joint goes all the way round, over the highest opening.
    const double Tall0=Q.Hi.Z-Q.Lo.Z;const bool Low=Q.Lo.Z<40,Trimmed=S.Done()&&Tall0>60;double Line=0;for(const auto& Side0:Q.Holes)for(const auto& H:Side0)Line=FMath::Max(Line,H.Z+H.H+13.);if(Line<60||Line>Tall0-10)Line=0;
    for(int Dir=0;Dir<4;++Dir)if(Here(Dir))
    {
        const int From=M.Pos.Num();
        FWall W;W.F=SideOf(Q.Lo,Q.Hi,Dir,&W.Len);W.High=Q.Hi.Z-Q.Lo.Z;W.Peak=Q.Gable>0&&(Q.Ridge==1?Dir>=2:Dir<2)?Q.Gable:0;
        W.Band=Q.Band;W.BandPaint=Q.BandPaint;W.Paint=Q.Paint;W.Skin=Q.Skin;W.Holes=Q.Holes[Dir];W.Seed=S.Seed*4+Dir+int(Q.Lo.Z);
        static constexpr int Ends[4][2]={{Right,Left},{Left,Right},{Front,Back},{Back,Front}};
        const double A=Dir<2?(Soft0(Dir,Ends[Dir][0])?Round:0):(Soft0(Ends[Dir][0],Dir)?Round:0),B=Dir<2?(Soft0(Dir,Ends[Dir][1])?Round:0):(Soft0(Ends[Dir][1],Dir)?Round:0);
        W.F.O+=W.F.U*A;W.Len-=A+B;
        Clad(S,W);if(Trimmed)Finish(S,W,Dir,Low,Line,A<=0,B<=0);
        for(const auto& H:Q.Holes[Dir])if(H.Z+H.H*.5<S.Cut)Opening(S,W.F,H,Q.Trim,W.Skin,Q.Paint);
        if(Q.Lo.Z<40)for(const auto& H:Q.Holes[Dir])if(H.Z<10?H.Kind>=EHole::Store&&H.W>50&&H.H>95:H.Kind==EHole::Open&&H.Z<80&&H.W>50)
            S.Life.Doors.Add({S.Root.InverseTransformPosition(M.Frame.TransformPosition(W.F.At(W.F.Map(H.Kind==EHole::Store&&H.Door<1e8?H.Door:H.At),0))),S.Root.InverseTransformVectorNoScale(M.Frame.TransformVectorNoScale(W.F.N)),H.W,H.Z>=10,S.Root.InverseTransformPosition(M.Frame.TransformPosition(W.F.At(0,H.Z+H.H))).Z});
        if(Notes&&Q.Lo.Z<40)Notes->Walls.Add({From,M.Pos.Num(),Dir});
    }
    if(Round>.5)for(int X:{Front,Back})for(int Y:{Left,Right})if(Soft0(X,Y))
    {
        const FSkin Edge(M,Q.Skin==EWall::Concrete?ESurf::Concrete:Q.Skin==EWall::Tile?ESurf::Tile:ESurf::Paint);
        const V Mid((X==Front?Q.Lo.X+Round:Q.Hi.X-Round),(Y==Left?Q.Lo.Y+Round:Q.Hi.Y-Round),Q.Lo.Z);
        const double From=X==Front?(Y==Left?PI:PI*.5):(Y==Left?PI*1.5:0),High=FMath::Min(Q.Hi.Z-Q.Lo.Z,S.Cut);
        double Rows[4]={0,20,FMath::Max(21.,Q.Band),High};const int I=M.Pos.Num();constexpr int Fan=6;const double Bit=PI*.5/Fan;
        for(int Row=0;Row<4;++Row)for(int J=0;J<=Fan;++J)
        {
            const V Dir=Rad(From+J*Bit);const double Z=FMath::Min(Rows[Row],High);
            M.Vertex(Mid+Dir*Round+V(0,0,Z),Dir,Grime(Q.Band>0&&Row<3?Q.BandPaint:Q.Paint,J*9,Z,S.Seed));
        }
        // The band ends on a sharp line, so its last row is laid again in the wall colour.
        for(int J=0;J<=Fan;++J)M.Vertex(Mid+Rad(From+J*Bit,Round,FMath::Min(Rows[2],High)),Rad(From+J*Bit),Q.Paint);
        for(int Row=0;Row<3;++Row)for(int J=0;J<Fan;++J){const int A=I+(Row==2?4:Row)*(Fan+1)+J,D=I+(Row+1)*(Fan+1)+J;M.TriangleIndex(A,A+1,D+1);M.TriangleIndex(A,D+1,D);}
        if(!Trimmed)continue;
        const FSkin Stone0(M,Low?ESurf::Concrete:ESurf::Plastic);const C Foot=Q.Band>0?Q.BandPaint:Q.Paint;
        if(Low){const P Shape[3]={P(-.4,14.5),P(2.6,12.4),P(2.6,-1)};Corner(M,Mid,From,Round,MakeArrayView(Shape,3),Mix(Foot,0x8b9296,.52));}
        else {const P Shape[4]={P(-.4,8.4),P(3.,7.4),P(3.,.6),P(1.6,-1.4)};Corner(M,Mid,From,Round,MakeArrayView(Shape,4),Shade(Foot,.84));}
        if(Line>0&&Q.Skin==EWall::Render){const FSkin Coat(M,ESurf::Paint);const C K=Line>Q.Band?Q.Paint:Q.BandPaint;const P Deep0[2]={P(.5,Line),P(.5,Line-1.7)},Lip[2]={P(.5,Line-1.7),P(.5,Line-2.7)};Corner(M,Mid,From,Round,MakeArrayView(Deep0,2),Shade(K,.6));Corner(M,Mid,From,Round,MakeArrayView(Lip,2),Shade(K,1.15));}
    }
    if(S.Done()&&!Flat)
    {
        // Corner trims cover the cut ends of boards, brick and sheet.
        const FSkin Trim(M,Q.Skin==EWall::Board?ESurf::Wood:Q.Skin==EWall::Brick?ESurf::Brick:ESurf::Plastic,0,V::UpVector);
        for(int X:{Front,Back})for(int Y:{Left,Right})if(Here(X)||Here(Y))
            Soft(M,V(X==Front?Q.Lo.X:Q.Hi.X,Y==Left?Q.Lo.Y:Q.Hi.Y,(Q.Lo.Z+Q.Hi.Z)*.5),{Q.Skin==EWall::Brick?5.:10.,Q.Skin==EWall::Brick?5.:10.,Q.Hi.Z-Q.Lo.Z},Shade(Q.Paint,.92),FRotator::ZeroRotator,2);
    }
    S.Cut=Whole;
}
void Footing(FSite& S,V Lo,V Hi,double Out,C K)
{
    const FSkin Slab0(S.M,ESurf::Concrete);
    RoundBox(S.M,V(Lo.X-Out,Lo.Y-Out,-46),V(Hi.X+Out,Hi.Y+Out,Lo.Z),9,2.4,Shade(K,.94),K);
}


// ---------------------------------------------------------------- openings

void Opening(FSite& S,const FFace& F,const FHole& H,C Trim,EWall SkinId,C Wall)
{
    Batch& M=S.M;const double A=F.Map(H.At),A0=A-H.W*.5,A1=A+H.W*.5,Z0=H.Z,Z1=H.Z+H.H,R=H.Kind==EHole::Store?12:H.Kind==EHole::Open?13:15;
    const C Paint=H.Paint?H.Paint:Trim;const bool Sill=H.Kind==EHole::Window||(H.Kind!=EHole::Open&&H.Z>20);const int Seed=S.Seed+int(A0*13)+int(Z0*7)+int((F.O.Z+F.N.X*3+F.N.Y*5)*31);
    auto Luck=[&](int I){return Noise(I,int(A0)*3+int(F.O.Z),S.Seed+int(F.N.X*3+F.N.Y*5)*17);};
    {
        // The four sides of the hole show how thick the wall is, darker towards the pane.
        const FSkin Edge(M,SkinId==EWall::Board?ESurf::Wood:SkinId==EWall::Concrete?ESurf::Concrete:ESurf::Paint);const C Jamb=Shade(SkinId==EWall::Brick||SkinId==EWall::Sheet?Trim:Wall,.97),Deep=Shade(Jamb,.8);
        Face(M,F.At(A0,Z0),F.At(A0,Z0,-R),F.At(A0,Z1,-R),F.At(A0,Z1),Jamb,Deep,Deep,Jamb);
        Face(M,F.At(A1,Z0,-R),F.At(A1,Z0),F.At(A1,Z1),F.At(A1,Z1,-R),Deep,Jamb,Jamb,Deep);
        Face(M,F.At(A0,Z1,-R),F.At(A1,Z1,-R),F.At(A1,Z1),F.At(A0,Z1),Shade(Jamb,.6),Shade(Jamb,.6),Shade(Jamb,.78),Shade(Jamb,.78));
        Face(M,F.At(A0,Z0),F.At(A1,Z0),F.At(A1,Z0,-R),F.At(A0,Z0,-R),Shade(Jamb,1.03),Shade(Jamb,1.03),Deep,Deep);
    }
    if(!S.Done())return;
    const FSkin Coat(M,ESurf::Plastic);
    auto Bar=[&](double B0,double B1,double C0,double C1,double D0,double D1,C K){Pillow(M,F,B0,B1,C0,C1,D0,D1,.9,K);};
    auto Shadow=[&](double B0,double B1,double C0,double C1,double D){const FSkin Flat(M,ESurf::Paint);PlateOn(M,F,B0,B1,C0,C1,D,0x2a3238);};
    const FSpan2 All{A0,A1,Z0,Z1};auto Glaze=[&](double B0,double B1,double C0,double C1,double D){Glazing(M,F,{B0,B1,C0,C1},All,D,Seed);};
    auto Handle=[&](double B,double C0,double C1,double D){const FSkin Metal0(M,ESurf::Metal);Pipe(M,{F.At(B,C0,D-4),F.At(B,C0+1,D),F.At(B,C1-1,D),F.At(B,C1,D-4)},1.5,Alu,5);};
    const bool Fine=M.Detail>0;                                 // Detail 0: no hinges and handles, for the far sides of large blocks
    auto Hinge=[&](double B,double Z,double D){if(Fine)Bar(B-1.1,B+1.1,Z-3.4,Z+3.4,D-3,D+1.4,Shade(Paint,.7));};
    auto Block=[&](double Mid,double Z,double Long,double High,double D0,double D1,C K,double Round=1.6){Soft(M,F.At(Mid,Z,(D0+D1)*.5),V(Long,D1-D0,High),K,FRotator(0,F.Yaw(),0),Round);};

    // ---- how the wall meets the opening
    const double Face0=SkinId==EWall::Sheet?6.2:SkinId==EWall::Board?4.6:SkinId==EWall::Render?1.7:1.5,Wide=SkinId==EWall::Sheet?5.6:SkinId==EWall::Board?6.:SkinId==EWall::Render?5.2:2.2,Foot=Z0<3?0:Z0;
    const C Case=SkinId==EWall::Render?Mix(Wall,0xffffff,.42):SkinId==EWall::Board?Mix(Trim,White,.72):SkinId==EWall::Sheet?Shade(Trim,1.08):Shade(Trim,1.02);
    if(SkinId==EWall::Brick)
    {
        // Bricks on end over the opening carry the ones above it.
        const FSkin Clay0(M,ESurf::Concrete);const int N=FMath::Max(3,FMath::RoundToInt((H.W+10)/7.6));for(int I=0;I<N;++I){const double B=A0-5+(H.W+10)*I/N;Pillow(M,F,B+.5,B+(H.W+10)/N-.5,Z1+.8,Z1+15,-.3,1.9,.8,Vary(Wall,I,int(Z1),S.Seed+int(A0),.12),.06);}
        const FSkin Steel0(M,ESurf::Plastic);Pillow(M,F,A0-5,A1+5,Z1-.6,Z1+.8,-1,2.4,.4,Ink);
    }
    else
    {
        const FSkin Skin0(M,SkinId==EWall::Render?ESurf::Paint:SkinId==EWall::Board?ESurf::Plastic:ESurf::Plastic);
        for(double E:{A0-Wide,A1})Pillow(M,F,E,E+Wide,Foot,Z1+Wide,-.4,Face0,.9,Case,.05);Pillow(M,F,A0,A1,Z1,Z1+Wide,-.4,Face0,.9,Shade(Case,1.02),.05);
    }
    if(H.Kind!=EHole::Open&&(H.Extra==Hooded||SkinId!=EWall::Brick&&Sill))
    {
        // Drip over the head. A hooded one stands out far enough to throw a shadow on the pane.
        const double Out=H.Extra==Hooded?15.:Face0+2.6,Q=Z1+(SkinId==EWall::Brick?15.:Wide);const C K=H.Extra==Hooded?Paint:Shade(Case,.92);
        Moulding(M,F,A0-Wide-1.4,A1+Wide+1.4,{P(-.3,Q+(H.Extra==Hooded?6.:2.4)),P(Out,Q+1.6),P(Out,Q-.8),P(Out-1.4,Q-.8),P(-.3,Q+.2)},K);
        if(H.Extra==Hooded)for(double E:{A0-Wide+2,A1+Wide-2})Moulding(M,F,E-.9,E+.9,{P(.2,Q),P(11,Q),P(.2,Q-12)},Shade(K,.8));
    }
    if(Sill)
    {
        // A sill with a nose, turned up at both ends so that nothing runs down the wall.
        const FSkin Skin0(M,SkinId==EWall::Brick||SkinId==EWall::Concrete?ESurf::Concrete:ESurf::Plastic);const C K=SkinId==EWall::Brick?C(0xd6d2c8):SkinId==EWall::Render?Mix(Paint,White,.12):Shade(Paint,1.04);const double Out=FMath::Max(8.,Face0+4.4),B0=A0-Wide-1.6,B1=A1+Wide+1.6;
        Moulding(M,F,B0,B1,{P(-R+3,Z0+2.6),P(Out-1,Z0-.4),P(Out,Z0-1.4),P(Out,Z0-4.4),P(Out-1.6,Z0-5.6),P(-.4,Z0-4.4)},K);
        if(M.Detail)for(double E:{B0,B1-2.2})Moulding(M,F,E,E+2.2,{P(-.4,Z0+2.4),P(Out-.6,Z0+1.2),P(Out+.5,Z0-.2),P(Out+.5,Z0-4.6),P(-.4,Z0-5.6)},Shade(K,.97));
        if(H.Extra==Flowered||H.Extra==Cosy){static constexpr C Blooms[]={Coral,0xff9ebb,Yellow,0xffffff,0xb68cf0};FlowerBox(M,F,A0-2,A1+2,Z0-6,SkinId==EWall::Render?Mix(Paint,White,.2):Panel,Seed,Blooms[int(Luck(3)*4.99)]);}
    }
    if((H.Extra==Shuttered||H.Extra==Cosy)&&Sill)Shutters(M,F,A0-Wide,A1+Wide,Z0,Z1+2,FMath::Clamp(H.W*.4,16.,27.),Paint==C(White)?C(0x6fa8a0):Paint);

    // ---- what is in it. Frame, a dark gap, sash, glass: four depths instead of one.
    const double Back=-R,Rim=4.2;const C Sash=Shade(Paint,1.05);
    auto Leaf=[&](double B0,double B1,double C0,double C1,double D,double T)
    {
        // One sash with its pane. Bars are deep, so the glass lies in the shade of its frame.
        Bar(B0,B0+T,C0,C1,Back+.6,D,Sash);Bar(B1-T,B1,C0,C1,Back+.6,D,Sash);Bar(B0+T,B1-T,C1-T,C1,Back+.6,D,Sash);Bar(B0+T,B1-T,C0,C0+T*1.15,Back+.6,D,Sash);Glaze(B0+T-.4,B1-T+.4,C0+T*1.15-.4,C1-T+.4,FMath::Max(Back+1.4,D-3.6));
    };
    switch(H.Kind)
    {
    case EHole::Window:
    {
        Shadow(A0,A1,Z0,Z1,Back+.8);Frame(M,F,A0,A1,Z0,Z1,Rim,Back,Back+7.4,1,Paint);
        const double B0=A0+Rim+.9,B1=A1-Rim-.9,C0=Z0+Rim+.9,C1=Z1-Rim-.9,T=FMath::Min(3.6,H.W*.07);const int N=H.W>150?3:H.W>58?2:1;const bool Hung=H.H>84;const double Mid=Hung?C1-(C1-C0)*.27:C1,Low=Hung?Mid-1.4:C1;
        for(int I=0;I<N;++I)
        {
            const double Q0=FMath::Lerp(B0,B1,double(I)/N)+(I?.5:0),Q1=FMath::Lerp(B0,B1,double(I+1)/N)-(I<N-1?.5:0);
            Leaf(Q0,Q1,C0,Low,Back+5.4,T);
            const bool Left0=I<N*.5&&N>1;const double Pin=Left0?Q0-.4:Q1+.4,Grip=Left0?Q1-T*.5:Q0+T*.5;if(N==3&&I==1)continue;
            for(double Q:{.14,.86})Hinge(Pin,FMath::Lerp(C0,Low,Q),Back+6.4);
            if(!Fine)continue;const FSkin Metal0(M,ESurf::Metal);const double G=FMath::Lerp(C0,Low,.44);Bar(Grip-1.1,Grip+1.1,G-3.4,G+3.4,Back+4,Back+6.4,Alu);Bar(Grip-1,Grip+1,G-7,G+1.2,Back+6,Back+8.4,Alu);
        }
        if(Hung){Bar(A0+Rim,A1-Rim,Low-.2,Mid+2.2,Back,Back+7,Paint);const double L0=Mid+2.8;if(N>1&&Luck(5)<.5)for(int I=0;I<N;++I)Leaf(FMath::Lerp(B0,B1,double(I)/N)+.4,FMath::Lerp(B0,B1,double(I+1)/N)-.4,L0,C1,Back+5,T*.8);else Leaf(B0,B1,L0,C1,Back+5,T*.8);}
        break;
    }
    case EHole::Slide:
    {
        // Leaves on two tracks, one in front of the other, with pull bars where they meet.
        Shadow(A0,A1,Z0,Z1,Back+.4);Frame(M,F,A0,A1,Z0,Z1,Rim,Back,Back+9.4,1,Paint);const int N=FMath::Max(2,FMath::RoundToInt(H.W/64.));const double B0=A0+Rim+.4,B1=A1-Rim-.4,Step=(B1-B0)/N;
        for(int I=0;I<N;++I){const bool Fore=I%2==0;const double Q0=B0+Step*I-(I?1.8:0),Q1=B0+Step*(I+1)+(I<N-1?1.8:0);Leaf(Q0,Q1,Z0+Rim,Z1-Rim,Back+(Fore?8.2:5.),3.9);}
        for(int I=0;I+1<N;I+=2){const double Q=B0+Step*(I+1)-.2,G=Z0+H.H*.36;Bar(Q-1.1,Q+1.1,G,G+H.H*.2,Back+7,Back+11.4,Alu);}
        if(!Sill){const FSkin Metal0(M,ESurf::Metal);Moulding(M,F,A0-1,A1+1,{P(Back,Z0+3.2),P(1.6,Z0+2.2),P(4.6,Z0+.8),P(4.6,Z0-1.5)},Alu);}
        break;
    }
    case EHole::Store:
    {
        if(!S.Place.Online)
        {
            for(double Z=Z0;Z<Z1-1;Z+=9){Pillow(M,F,A0+3,A1-3,Z,FMath::Min(Z1,Z+8.7),-8,-4,1.6,Vary(0xb9c3c7,int(Z),2,S.Seed,.02));}
            for(double E:{A0,A1-4.6})Bar(E,E+4.6,Z0,Z1,-10,-1.4,0x8f9a9f);Bar(A0+3,A1-3,Z0,Z0+6,-7,-2.6,0x7b868b);for(double E:{-.2,.2})Bar(A+H.W*E-6,A+H.W*E+6,Z0+7,Z0+9.4,-5,-1.6,Ink);
            break;
        }
        // No pane: a few slanted reflections say glass, and you can see the shelves behind.
        const double Head=H.H>140?Z1-30:Z1-5,Door=H.Door<1.e8?F.Map(H.Door):1.e9,D0=Door-52,D1=Door+52;const bool Leaves=Door<1.e8;
        Frame(M,F,A0,A1,Z0,Z1,5.6,Back,Back+8,1.1,Paint);
        const int N=FMath::Max(1,FMath::RoundToInt(H.W/82.));TArray<double,TInlineAllocator<8>> Posts;Posts.Add(A0+3);for(int I=1;I<N;++I){const double B=A0+H.W*I/N;if(B>D0-14&&B<D1+14)continue;Bar(B-2.4,B+2.4,Z0,Z1,Back,Back+7,Paint);Posts.Add(B);}Posts.Add(A1-3);if(Leaves){Posts.Add(D0-2);Posts.Add(D1+2);}Posts.Sort();
        if(H.H>140){Bar(A0,A1,Head-2.6,Head+2.6,Back,Back+7.4,Paint);}
        // Stall riser under the panes, with a drip rail, interrupted by the door.
        for(int I=0;I+1<Posts.Num();++I)
        {
            const double B0=Posts[I]+2,B1=Posts[I+1]-2;if(B1-B0<8||(Leaves&&B0>D0-4&&B1<D1+4))continue;
            Bar(B0,B1,Z0+4,Z0+17,Back+1,Back+5.4,Shade(Paint,.92));Pillow(M,F,B0+3,B1-3,Z0+7,Z0+14.4,Back+5,Back+6.2,.6,Shade(Paint,1.06));Moulding(M,F,B0,B1,{P(Back,Z0+19),P(Back+7.6,Z0+18),P(Back+7.6,Z0+16.4),P(Back,Z0+16)},Alu,false);
            // Dots on the pane, so that nobody walks into it, and rubber along its edge.
            const int Count=int((B1-B0)/9);for(int J=0;J<Count;++J)PlateOn(M,F,B0+(B1-B0)*(J+.3)/Count,B0+(B1-B0)*(J+.7)/Count,Z0+88,Z0+91,Back+2.4,0xe6f3f4);
        }
        if(Leaves)
        {
            Bar(D0-4.4,D0,Z0,Z1,Back,Back+9,Paint);Bar(D1,D1+4.4,Z0,Z1,Back,Back+9,Paint);Block(Door,Head+6,104,9,Back+1,Back+8.4,Shade(Paint,.94));           // the box that opens them
            {const FSkin Shine(M,ESurf::Glow);PlateOn(M,F,Door-3,Door+3,Head+4.6,Head+7,Back+8.8,0x6ff0a8);}
            for(int E=0;E<2;++E)
            {
                const double B0=E?Door+.9:D0+.8,B1=E?D1-.8:Door-.9;Frame(M,F,B0,B1,Z0+1,Head-3,4.6,Back+1,Back+7,.9,Sash);Bar(B0+4,B1-4,Z0+5,Z0+15,Back+1,Back+6.4,Sash);{const FSkin Metal0(M,ESurf::Metal);Pillow(M,F,B0+3,B1-3,Z0+4,Z0+13,Back+6.4,Back+7.4,.5,Alu);}
                Handle(E?B0+9:B1-9,Z0+52,Z0+100,Back+13);for(int J=0;J<4;++J)PlateOn(M,F,B0+8+J*9.6,B0+12+J*9.6,Z0+88,Z0+91,Back+2.4,0xe6f3f4);
            }
        }
        {const FSkin Metal0(M,ESurf::Metal);Moulding(M,F,A0,A1,{P(Back,Z0+1.6),P(2,Z0+1.4),P(4,Z0+.2),P(4,Z0-1.5)},Shade(Alu,.92));}
        const FSkin Clear(M,ESurf::Glass);
        for(int I=0;I<N;++I)
        {
            // Short glints near the head of each pane. Full height ones look like planks leaning in the shop.
            const double W0=H.W/N,B=A0+W0*(I+.12+.2*Noise(I,int(A),S.Seed)),Low=FMath::Lerp(Z0,Head,.62);
            for(int Q=0;Q<2;++Q){const double Wide0=Q?W0*.035:W0*.09,Off=Q?W0*.14:0;if(Off+Wide0+B+W0*.2>A1-8)continue;M.Quad(F.At(B+Off,Low,Back+1),F.At(B+Off+Wide0,Low,Back+1),F.At(B+Off+Wide0+W0*.14,Head-6,Back+1),F.At(B+Off+W0*.14,Head-6,Back+1),0xa9ccd8);}
        }
        break;
    }
    case EHole::Door:
    {
        // Leaf in a rebate, hung on three hinges. Three makes: glass strip and grooves, half glazed, four panels under a small light.
        Shadow(A0,A1,Z0,Z1,Back+.6);Bar(A0,A0+Rim,Z0,Z1,Back,Back+8,Case);Bar(A1-Rim,A1,Z0,Z1,Back,Back+8,Case);Bar(A0+Rim,A1-Rim,Z1-Rim,Z1,Back,Back+8,Case);
        const double B0=A0+Rim+.9,B1=A1-Rim-.9,C0=Z0+1.6,C1=Z1-Rim-.9,W0=B1-B0,H0=C1-C0,D=Back+4.4;const C Leaf0=Paint,Low=Shade(Paint,.88),Up=Shade(Paint,1.06);
        Pillow(M,F,B0,B1,C0,C1,Back+.6,D,1,Leaf0,.02);const int Make=int(Luck(8)*2.99);
        auto Lite=[&](double L0,double L1,double E0,double E1){Shadow(L0-.6,L1+.6,E0-.6,E1+.6,D+.15);Frame(M,F,L0-2,L1+2,E0-2,E1+2,2,D-.2,D+1.6,.6,Up);Glazing(M,F,{L0,L1,E0,E1},{B0,B1,C0,C1},D+.4,Seed);};
        auto Raised=[&](double L0,double L1,double E0,double E1){Pillow(M,F,L0,L1,E0,E1,D-.1,D+.5,.4,Low);Pillow(M,F,L0+1.6,L1-1.6,E0+1.6,E1-1.6,D+.2,D+1.7,1.6,Up,.05);};
        if(Make==0){const double L=B0+W0*.24;Lite(L-W0*.09,L+W0*.09,C0+H0*.18,C0+H0*.86);for(int I=0;I<5;++I){const double Z=C0+H0*(.14+I*.18);PlateOn(M,F,B0+W0*.42,B1-2,Z,Z+1.1,D+.2,Shade(Paint,.66));PlateOn(M,F,B0+W0*.42,B1-2,Z-.8,Z,D+.2,Up);}}
        else if(Make==1){Lite(B0+W0*.2,B1-W0*.2,C0+H0*.5,C0+H0*.9);const double Mid=(B0+B1)*.5;Raised(B0+W0*.12,Mid-1.6,C0+H0*.1,C0+H0*.4);Raised(Mid+1.6,B1-W0*.12,C0+H0*.1,C0+H0*.4);}
        else {const double Mid=(B0+B1)*.5;for(int I=0;I<2;++I)for(double E:{0.,1.}){const double Q0=E?Mid+1.8:B0+W0*.11,Q1=E?B1-W0*.11:Mid-1.8;Raised(Q0,Q1,C0+H0*(I?.47:.09),C0+H0*(I?.74:.4));}Lite(B0+W0*.14,B1-W0*.14,C0+H0*.82,C0+H0*.92);}
        {
            const FSkin Metal0(M,ESurf::Metal);const double G=B1-7,Z=C0+H0*.44;Bar(G-2.4,G+2.4,Z-10,Z+10,D-.2,D+1.4,Alu);Pipe(M,{F.At(G,Z+3,D+1),F.At(G,Z+3,D+5.6),F.At(G-10,Z+3,D+6)},1.35,Alu,5);Dot(M,F,G,Z-5,D+1.7,1.2,Ink);
            if(Make!=1){Pillow(M,F,(B0+B1)*.5-11,(B0+B1)*.5+4,C0+H0*.425,C0+H0*.425+4.6,D-.1,D+1.8,.7,Alu);PlateOn(M,F,(B0+B1)*.5-9,(B0+B1)*.5+2,C0+H0*.425+1.6,C0+H0*.425+2.8,D+2,Ink);}                    // letter slot
            Pillow(M,F,B0+2,B1-2,C0+1.2,C0+9,D-.1,D+1.1,.5,Shade(Alu,.96));for(double Q:{.12,.5,.88})Hinge(B0-.5,C0+H0*Q,D+.6);
            Moulding(M,F,A0-1,A1+1,{P(Back,Z0+2),P(2.6,Z0+1.4),P(5,Z0-.2),P(5,Z0-1.5)},Shade(Alu,.9));
        }
        if(F.O.Z<40&&H.W>50)
        {
            // House number plate and a bell with a light in it.
            const double P0=A1+Wide+3.5,Out=SkinId==EWall::Sheet?4.4:SkinId==EWall::Board?2.4:0;Pillow(M,F,P0,P0+11,Z0+H.H*.70,Z0+H.H*.70+8.6,Out-.2,Out+1.4,.6,Teal);PlateOn(M,F,P0+2,P0+9,Z0+H.H*.70+3.4,Z0+H.H*.70+5,Out+1.6,White);
            Pillow(M,F,P0+2.4,P0+7.6,Z0+H.H*.47,Z0+H.H*.47+10,Out-.2,Out+1.8,.6,Ink);const FSkin Shine(M,ESurf::Glow);Dot(M,F,P0+5,Z0+H.H*.47+3.6,Out+2.1,1.3,0xbfeaff);
        }
        break;
    }
    case EHole::GlassDoor:
    {
        Shadow(A0,A1,Z0,Z1,Back+.4);Frame(M,F,A0,A1,Z0,Z1,4.8,Back,Back+8.6,1.1,Paint);const bool Light=H.H>150;const double Head=Light?Z1-H.H*.19:Z1-5,B0=A0+5.4,B1=A1-5.4;const int N=H.W>58?2:1;
        if(Light){Bar(A0+4,A1-4,Head-2,Head+2.4,Back,Back+8,Paint);Glaze(A0+4.6,A1-4.6,Head+2,Z1-4.6,Back+2.2);}
        for(int I=0;I<N;++I)
        {
            const double Q0=FMath::Lerp(B0,B1,double(I)/N)+(I?.6:0),Q1=FMath::Lerp(B0,B1,double(I+1)/N)-(I<N-1?.6:0);Leaf(Q0,Q1,Z0+1.4,Head-2.6,Back+6.6,4);{const FSkin Metal0(M,ESurf::Metal);Pillow(M,F,Q0+3,Q1-3,Z0+2.4,Z0+12,Back+6.2,Back+7.4,.5,Alu);}
            Handle(I==0&&N>1?Q1-8:Q0+8,Z0+H.H*.32,Z0+H.H*.62,Back+13);for(double Q:{.1,.9})Hinge(I==0&&N>1?Q0-.3:Q1+.3,FMath::Lerp(Z0,Head,Q),Back+7.4);
        }
        const FSkin Metal0(M,ESurf::Metal);if(!Sill)Moulding(M,F,A0-1,A1+1,{P(Back,Z0+1.8),P(2.4,Z0+1.4),P(4.6,Z0),P(4.6,Z0-1.5)},Shade(Alu,.92));
        break;
    }
    case EHole::Shutter:
    {
        const double Low=Z0+H.H*(S.Place.Online?.84:.02);
        // Without a back you would look right through the building.
        {const FSkin Dim(M,ESurf::Glow);Face(M,F.At(A0,Z0,-R),F.At(A1,Z0,-R),F.At(A1,Z1,-R),F.At(A0,Z1,-R),0x6d6a62,0x6d6a62,0x47464a,0x47464a);}
        for(double Z=Low;Z<Z1-16;Z+=8.6)Pillow(M,F,A0+3,A1-3,Z,FMath::Min(Z1-14,Z+8.3),-10,-6,1.8,Vary(Paint,int(Z),2,S.Seed,.02));
        Bar(A0+3,A1-3,Low-3.4,Low+2,-10,-4.4,Shade(Paint,.72));for(double E:{-.24,.24})Bar(A+H.W*E-6,A+H.W*E+6,Low-1.6,Low+.6,-5,-2.6,Alu);                                           // bottom rail with grips
        for(double E:{A0,A1-5.})Bar(E,E+5,Z0,Z1,-11,-1.6,Shade(Alu,.94));for(double E:{A0+5.,A1-5.6})PlateOn(M,F,E,E+.6,Z0,Z1,-1.4,0x39424a);
        Block(A,Z1-7,H.W+6,17,-R+2,6,Shade(Paint,.95),2.4);Pillow(M,F,A0+4,A1-4,Z1-10.6,Z1-9.4,5.8,6.4,.3,Shade(Paint,.6));for(double E:{A0-1.,A1+1.})Block(E,Z1-7,4,18.6,-R+3,7.2,Shade(Paint,.78),1.2);
        break;
    }
    default:break;
    }
}
void Room(FSite& S,V Lo,V Hi,C Wall,C Floor,TFunctionRef<void()> Furnish)
{
    if(!S.Done())return;
    Batch& M=S.M;const int From=M.Pos.Num();
    {
        const FSkin Coat(M,ESurf::Paint);
        Face(M,V(Hi.X,Hi.Y,Lo.Z),V(Hi.X,Lo.Y,Lo.Z),V(Hi.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,Hi.Z),Wall,Wall,Shade(Wall,.9),Shade(Wall,.9));
        Face(M,V(Hi.X,Lo.Y,Lo.Z),V(Lo.X,Lo.Y,Lo.Z),V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Lo.Y,Hi.Z),Shade(Wall,.92),Wall,Shade(Wall,.92),Shade(Wall,.84));
        Face(M,V(Lo.X,Hi.Y,Lo.Z),V(Hi.X,Hi.Y,Lo.Z),V(Hi.X,Hi.Y,Hi.Z),V(Lo.X,Hi.Y,Hi.Z),Wall,Shade(Wall,.92),Shade(Wall,.84),Shade(Wall,.92));
        Face(M,V(Lo.X,Hi.Y,Hi.Z),V(Hi.X,Hi.Y,Hi.Z),V(Hi.X,Lo.Y,Hi.Z),V(Lo.X,Lo.Y,Hi.Z),Shade(Wall,.86));
        Face(M,V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,Lo.Z),V(Lo.X,Hi.Y,Lo.Z),Floor);
    }
    Furnish();S.Indoors(From);if(Notes)Notes->Rooms.Add({From,M.Pos.Num()});
}
}
