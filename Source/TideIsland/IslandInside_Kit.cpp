#include "IslandInsideKit.h"

// Walls, floors and furniture of the open shops. All positions are X,W,Z of the room, see IslandInsideKit.h.
namespace Tide::Inside
{
// ---------------------------------------------------------------- the room and its frame

namespace
{
template<typename F> void YardCells(V A,V B,F&& Do)
{
    const V Lo=A.ComponentMin(B),Hi=A.ComponentMax(B);const int X0=FMath::Clamp(int((Lo.X+257)/25),0,19),X1=FMath::Clamp(int((Hi.X+243)/25),0,19),Y0=FMath::Clamp(int((Lo.Y+257)/25),0,19),Y1=FMath::Clamp(int((Hi.Y+243)/25),0,19);
    for(int X=X0;X<=X1;++X)for(int Y=Y0;Y<=Y1;++Y)Do(X*FYard::N+Y);
}
// A flat piece with normals of its own, whichever way round its corners come.
void Sheet(Batch& M,const V (&Q)[4],const V (&N)[4],const C (&K)[4])
{
    const V Turn=V::CrossProduct(Q[1]-Q[0],Q[2]-Q[0])+V::CrossProduct(Q[2]-Q[0],Q[3]-Q[0]);if(Turn.SizeSquared()<1e-6)return;
    int I[4];for(int J=0;J<4;++J)I[J]=M.Vertex(Q[J],N[J],K[J]);
    if(V::DotProduct(Turn,N[0]+N[1]+N[2]+N[3])>0){M.TriangleIndex(I[0],I[1],I[2]);M.TriangleIndex(I[0],I[2],I[3]);}else {M.TriangleIndex(I[0],I[2],I[1]);M.TriangleIndex(I[0],I[3],I[2]);}
}
void Sheet(Batch& M,V A,V B,V D,V E,V N,C KA,C KB,C KD,C KE){const V Q[4]={A,B,D,E},T[4]={N,N,N,N};const C K[4]={KA,KB,KD,KE};Sheet(M,Q,T,K);}
void Sheet(Batch& M,V A,V B,V D,V E,V N,C K){Sheet(M,A,B,D,E,N,K,K,K,K);}
// One step along the ring of walls: the inner face of the wall, which way the room is, and how high it still stands here.
struct FRing {P At,In;double Top;bool Drawn;};                    // Drawn: its faces come from somewhere else, only the cut is missing
double Smooth01(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}
constexpr double Sill=13;
}

void FRoom::Slab(double XA,double XB,double WA,double WB,double ZA,double ZB,C K,double Bevel)const
{
    const V A=At(XA,WA,ZA),B=At(XB,WB,ZB);Soft(M(),(A+B)*.5,(B-A).GetAbs(),K,FRotator::ZeroRotator,Bevel);
}
void FRoom::Block(double XA,double XB,double WA,double WB,double ZA,double ZB,double Rounding,C Side0,C Top,double Bevel)const
{
    const V A=At(XA,WA,ZA),B=At(XB,WB,ZB);RoundBox(M(),A.ComponentMin(B),A.ComponentMax(B),Rounding,Bevel,Side0,Top);
}
void FRoom::Mark(double XA,double XB,double WA,double WB){YardCells(At(XA,WA),At(XB,WB),[&](int I){Yard.Full[I]=1;});}
void FRoom::Clear(double XA,double XB,double WA,double WB){YardCells(At(XA,WA),At(XB,WB),[&](int I){Yard.Full[I]=2;});}
FFace FRoom::Back(double In)const
{
    const V A=At(In0(),Near()),B=At(In1()-In,Far(),High);return InnerWall(A.ComponentMin(B),A.ComponentMax(B),ESide::Back);
}
FFace FRoom::Side(double In)const
{
    const V A=At(In0(),Near()),B=At(In1(),Far()-In,High);return InnerWall(A.ComponentMin(B),A.ComponentMax(B),Y>0?ESide::Right:ESide::Left);
}
P FRoom::Along(const FFace& Q,double A,double B)const{const double S0=Along(Q,A),T=Along(Q,B);return P(FMath::Min(S0,T),FMath::Max(S0,T));}
FFace Plane(const FRoom& R,double XA,double XB,double WA,double WB,double ZA,double ZB,int Dir)
{
    const V A=R.At(XA,WA,ZA),B=R.At(XB,WB,ZB);if(R.Y<0&&Dir>1)Dir=5-Dir;return SideOf(A.ComponentMin(B),A.ComponentMax(B),Dir);
}
static FFace WallOf(const FRoom& R,bool OnBack,double In=0){return OnBack?R.Back(In):R.Side(In);}
// Things from the goods list stand on local -X, so this is the way they look when they stand in front of a wall.
static double FaceYaw(const FFace& Q){return FMath::RadiansToDegrees(FMath::Atan2(-Q.N.Y,-Q.N.X));}

// ---------------------------------------------------------------- floors

void Floors(FRoom& R,double XA,double XB,double WA,double WB,EFloor How,C K,C K2,double Tile)
{
    Batch& M=R.M();const double DX=XB-XA,DW=WB-WA;if(DX<2||DW<2)return;const V Up=V::UpVector;
    auto Flat=[&](double A,double B,double E,double F0,double Z,C Paint){Sheet(M,R.At(A,E,Z),R.At(B,E,Z),R.At(B,F0,Z),R.At(A,F0,Z),Up,Paint);};
    if(How==EFloor::Boards)
    {
        {const FSkin Gap(M,ESurf::Wood);Flat(XA,XB,WA,WB,.2,Shade(K,.6));}
        const FSkin Wood0(M,ESurf::Wood,0,V(0,1,0));const int Rows=FMath::Max(1,FMath::RoundToInt(DX/19.));const double Deep=DX/Rows;
        for(int I=0;I<Rows;++I)
        {
            double W=WA;int J=0;while(W<WB-.5){double Next=W+62+Noise(I,J,R.Place.Id)*70;if(WB-Next<34)Next=WB;Flat(XA+I*Deep+.5,XA+(I+1)*Deep-.5,W+.5,Next-.5,.9,Vary(K,I,J,17,.09));W=Next;++J;}
        }
        return;
    }
    if(How==EFloor::Terrazzo||How==EFloor::Slabs)
    {
        const bool Chips=How==EFloor::Terrazzo;const double T=Chips?58:74;const int NX=FMath::Max(1,FMath::RoundToInt(DX/T)),NW=FMath::Max(1,FMath::RoundToInt(DW/T));
        {const FSkin Joint(M,ESurf::Tile);Flat(XA,XB,WA,WB,.2,Shade(K,.84));}
        const FSkin Stone0(M,ESurf::Tile);
        for(int I=0;I<NX;++I)for(int J=0;J<NW;++J)
        {
            // Each slab in four, so the shade under tables and counters has somewhere to fall.
            const double A=XA+DX*I/NX+.4,B=XA+DX*(I+1)/NX-.4,E=WA+DW*J/NW+.4,F0=WA+DW*(J+1)/NW-.4;const C P0=Vary(K,I,J,23,.02);
            for(int Q=0;Q<4;++Q){const double X0=Q&1?(A+B)*.5:A,X1=Q&1?B:(A+B)*.5,W0=Q&2?(E+F0)*.5:E,W1=Q&2?F0:(E+F0)*.5;Flat(X0,X1,W0,W1,.7,P0);}
        }
        if(Chips)
        {
            const C Dots[]={K2,Shade(K,.8),Mix(R.Second,K,.35),Mix(R.Main,K,.3),Shade(K2,.86)};const int N=int(DX*DW/210);
            for(int I=0;I<N;++I)
            {
                const double X=XA+4+(DX-8)*Noise(I,1,61),W=WA+4+(DW-8)*Noise(I,2,61),Size=1.3+2.5*Noise(I,3,61),Turn=Noise(I,4,61)*PI;V Q[4];
                for(int J=0;J<4;++J)Q[J]=R.At(X+FMath::Cos(Turn+J*PI*.5)*Size*(.7+.5*Noise(I,J+5,61)),W+FMath::Sin(Turn+J*PI*.5)*Size,.9);
                Sheet(M,Q[0],Q[1],Q[2],Q[3],Up,Dots[I%5]);
            }
        }
        return;
    }
    if(How==EFloor::Diamond)
    {
        {const FSkin Ground0(M,ESurf::Tile);const int NX=FMath::Max(1,int(DX/40)),NW=FMath::Max(1,int(DW/40));for(int I=0;I<NX;++I)for(int J=0;J<NW;++J)Flat(XA+DX*I/NX,XA+DX*(I+1)/NX,WA+DW*J/NW,WA+DW*(J+1)/NW,.4,Vary(K,I,J,5,.015));}
        const FSkin Dark0(M,ESurf::Tile);const int NX=FMath::Max(1,FMath::RoundToInt((DX-14)/Tile)),NW=FMath::Max(1,FMath::RoundToInt((DW-14)/Tile));const double TX=(DX-14)/NX,TW=(DW-14)/NW;
        for(int I=0;I<NX;++I)for(int J=0;J<NW;++J){const double X=XA+7+(I+.5)*TX,W=WA+7+(J+.5)*TW;Sheet(M,R.At(X-TX*.5,W,.8),R.At(X,W+TW*.5,.8),R.At(X+TX*.5,W,.8),R.At(X,W-TW*.5,.8),Up,Vary(K2,I,J,9,.03));}
        for(double W:{WA+3.,WB-3.})Flat(XA+2,XB-2,W-1.2,W+1.2,.8,K2);for(double X:{XA+3.,XB-3.})Flat(X-1.2,X+1.2,WA+2,WB-2,.8,K2);
        return;
    }
    const FSkin Glaze(M,ESurf::Tile);const int NX=FMath::Max(1,FMath::RoundToInt(DX/Tile)),NW=FMath::Max(1,FMath::RoundToInt(DW/Tile));Flat(XA,XB,WA,WB,.2,Shade(Mix(K,K2,.5),.8));
    for(int I=0;I<NX;++I)for(int J=0;J<NW;++J)Flat(XA+DX*I/NX+.45,XA+DX*(I+1)/NX-.45,WA+DW*J/NW+.45,WA+DW*(J+1)/NW-.45,.8,Vary(How==EFloor::Checker&&(I+J)%2?K2:K,I,J,11,.03));
}

// ---------------------------------------------------------------- walls

namespace
{
// The two walls that stay are drawn in columns, so they can come down in a curve and leave holes for the windows.
void FarWall(FRoom& R,bool OnBack,double Free,double Shut,TFunctionRef<double(double)> Top)     // Free: the end that is cut open, Shut: the corner
{
    Batch& M=R.M();const V Q0=OnBack?R.At(R.In1(),0):R.At(0,R.Far()),N=OnBack?V(-1,0,0):V(0,-R.Y,0);
    auto Spot=[&](double A,double Z,double D){return (OnBack?R.At(R.In1(),A,Z):R.At(A,R.Far(),Z))+N*D;};(void)Q0;
    TArray<double> As,Zs;const double Dir=Shut>Free?1:-1,Long=FMath::Abs(Shut-Free);
    for(int I=0;I<=8;++I)As.Add(FMath::Min(Long,R.Slope*I/8.));for(double A=R.Slope+30;A<Long-12;A+=34)As.Add(A);As.Add(Long);
    Zs={0.,R.Dado,R.High};for(double Z=R.Dado+38;Z<R.High-14;Z+=40)Zs.Add(Z);if(R.Dado>50)Zs.Add(R.Dado*.45);
    for(const auto& H:R.Ports)if(H.Back==OnBack){for(double E:{-.5,.5})As.Add(FMath::Clamp((H.At+E*H.Wide-Free)*Dir,0.,Long));Zs.Add(H.Z);Zs.Add(H.Z+H.High);}
    As.Sort();Zs.Sort();
    for(int I=0;I+1<As.Num();++I)
    {
        const double A=Free+As[I]*Dir,B=Free+As[I+1]*Dir;if(As[I+1]-As[I]<.05)continue;const double TA=Top(As[I]),TB=Top(As[I+1]);
        for(int J=0;J+1<Zs.Num();++J)
        {
            const double Z0=Zs[J],Z1=Zs[J+1];if(Z1-Z0<.05||Z0>=FMath::Max(TA,TB))continue;const double Mid=(A+B)*.5;
            bool Hole=false;for(const auto& H:R.Ports)Hole|=H.Back==OnBack&&FMath::Abs(Mid-H.At)<H.Wide*.5&&Z0>=H.Z-.1&&Z1<=H.Z+H.High+.1;if(Hole)continue;
            const C K=Z1<=R.Dado+.1?R.Band:R.Wall,Low=Z0<1?Shade(K,.95):K,Up=Z1>R.High-1?Shade(K,.98):K;
            {const FSkin Coat(M,ESurf::Paint);Sheet(M,Spot(A,FMath::Min(Z0,TA),0),Spot(B,FMath::Min(Z0,TB),0),Spot(B,FMath::Min(Z1,TB),0),Spot(A,FMath::Min(Z1,TA),0),N,Low,Low,Up,Up);
            Sheet(M,Spot(A,FMath::Min(Z0,TA),-Thick),Spot(B,FMath::Min(Z0,TB),-Thick),Spot(B,FMath::Min(Z1,TB),-Thick),Spot(A,FMath::Min(Z1,TA),-Thick),-N,R.Skin);}
        }
    }
    const FFace F=WallOf(R,OnBack);
    // What the lower half is made of. It ends where the wall has come down to it.
    double Clear=0;while(Clear<R.Slope&&Top(Clear)<R.Dado+5)Clear+=1;
    const P Whole=R.Along(F,Free,Shut),Rail=R.Along(F,Free+Dir*Clear,Shut);
    if(R.Lower==EDado::Boards)
    {
        const FSkin Wood0(M,ESurf::Wood,0,V::UpVector);const int N0=FMath::Max(1,FMath::RoundToInt(Long/13));
        for(int I=0;I<N0;++I){const double A=Long*I/N0,B=Long*(I+1)/N0,High=FMath::Min(R.Dado,FMath::Min(Top(A),Top(B))-1.5);if(High<12)continue;const P Q=R.Along(F,Free+A*Dir,Free+B*Dir);Pillow(M,F,Q.X+.4,Q.Y-.4,3,High,-.2,1.6,1.1,Vary(R.Band,I,OnBack,7,.05),.1);}
    }
    else if(R.Lower!=EDado::Plain)
    {
        const bool Sub=R.Lower==EDado::Subway;const FSkin Glaze(M,ESurf::Tile);const double TW=Sub?21:14.5,TH=Sub?10:14.5;const int Rows=FMath::Max(1,int((R.Dado-8)/TH));
        for(int Z=0;Z<Rows;++Z)for(double A=Sub&&Z%2?-TW*.5:0;A<Long-1;A+=TW)
        {
            const double A0=FMath::Max(A,0.),A1=FMath::Min(A+TW,Long),Z0=8+Z*TH,Z1=Z0+TH;if(A1-A0<3||Z1>FMath::Min(Top(A0),Top(A1))-1.5)continue;
            const P Q=R.Along(F,Free+A0*Dir,Free+A1*Dir);bool Hole=false;for(const auto& H:R.Ports)Hole|=H.Back==OnBack&&FMath::Abs(Free+(A0+A1)*.5*Dir-H.At)<H.Wide*.5+TW*.5&&Z1>H.Z;if(Hole)continue;
            Pillow(M,F,Q.X+.35,Q.Y-.35,Z0+.35,Z1-.35,-.2,.9,.8,Vary(R.Band,int(A/TW),Z,31,.05),.12);
        }
    }
    const FSkin Lacquer(M,ESurf::Plastic);Pillow(M,F,Whole.X,Whole.Y,0,8,0,2,1,R.Trim,.1);
    if(R.Dado>20&&R.Dado<R.High-20)
    {
        TArray<P> Parts;Parts.Add(Rail);for(const auto& H:R.Ports)if(H.Back==OnBack&&H.Z<R.Dado+4){const P Gap=R.Along(F,H.At-H.Wide*.5-4,H.At+H.Wide*.5+4);TArray<P> Next;for(const P& Q:Parts){if(Gap.X>Q.X)Next.Add(P(Q.X,FMath::Min(Q.Y,Gap.X)));if(Gap.Y<Q.Y)Next.Add(P(FMath::Max(Q.X,Gap.Y),Q.Y));}Parts=Next;}
        for(const P& Q:Parts)if(Q.Y-Q.X>3)Pillow(M,F,Q.X,Q.Y,R.Dado-1.6,R.Dado+2.4,0,3,1,R.Trim,.1);
    }
    for(const auto& H:R.Ports)if(H.Back==OnBack)
    {
        // A real hole: what stands behind the shop is seen through it, by day and by night.
        const P Q=R.Along(F,H.At-H.Wide*.5,H.At+H.Wide*.5);const double Z0=H.Z,Z1=H.Z+H.High,D=-Thick;{const FSkin Coat(M,ESurf::Paint);
        Sheet(M,F.At(Q.X,Z0),F.At(Q.X,Z0,D),F.At(Q.X,Z1,D),F.At(Q.X,Z1),F.U,R.Trim);Sheet(M,F.At(Q.Y,Z0),F.At(Q.Y,Z0,D),F.At(Q.Y,Z1,D),F.At(Q.Y,Z1),-F.U,R.Trim);Sheet(M,F.At(Q.X,Z1),F.At(Q.Y,Z1),F.At(Q.Y,Z1,D),F.At(Q.X,Z1,D),-V::UpVector,Shade(R.Trim,.85));Sheet(M,F.At(Q.X,Z0),F.At(Q.Y,Z0),F.At(Q.Y,Z0,D),F.At(Q.X,Z0,D),V::UpVector,R.Trim);}
        auto Bar=[&](double A0,double A1,double B0,double B1,double D0,double D1){Pillow(M,F,A0,A1,B0,B1,D0,D1,1,H.Frame,.1);};
        Bar(Q.X-4,Q.X+1,Z0-4,Z1+4,-1,2.6);Bar(Q.Y-1,Q.Y+4,Z0-4,Z1+4,-1,2.6);Bar(Q.X-4,Q.Y+4,Z1-1,Z1+4,-1,2.8);Bar(Q.X-6,Q.Y+6,Z0-4,Z0+1.4,-1,7);
        const double Half=(Q.X+Q.Y)*.5;Soft(M,F.At(Half,(Z0+Z1)*.5,-6),OnBack?V(3,3.2,H.High):V(3.2,3,H.High),H.Frame,FRotator::ZeroRotator,1);if(H.High>62)Soft(M,F.At(Half,Z0+H.High*.66,-6),OnBack?V(3,H.Wide,3.2):V(H.Wide,3,3.2),H.Frame,FRotator::ZeroRotator,1);
        const FSkin Clear0(M,ESurf::Glass);for(double E:{.12,.62}){const double A0=FMath::Lerp(Q.X,Q.Y,E);Sheet(M,F.At(A0,Z0+H.High*.5,-5),F.At(A0+H.Wide*.07,Z0+H.High*.5,-5),F.At(A0+H.Wide*.2,Z1-5,-5),F.At(A0+H.Wide*.13,Z1-5,-5),F.N,0xd6ecf4);}
    }
}
void CutLine(FRoom& R,TArrayView<const FRing> Q)                  // the smooth white edge that says: here somebody took the wall away
{
    Batch& M=R.M();const double T=Thick;const C Low=R.Skin;
    auto Spot=[&](const FRing& A,double D,double Z){return R.At(A.At.X-A.In.X*D,A.At.Y-A.In.Y*D,Z);};auto Way=[&](const FRing& A,double S,double Up){return (V(A.In.X,R.Y*A.In.Y,0)*S+V(0,0,Up)).GetSafeNormal();};
    for(int I=0;I+1<Q.Num();++I)
    {
        const FRing &A=Q[I],&B=Q[I+1];if((A.At-B.At).SizeSquared()<.01&&FMath::Abs(A.Top-B.Top)<.01&&A.In.Equals(B.In,.01))continue;
        if(!A.Drawn||!B.Drawn)
        {
            const FSkin Coat(M,ESurf::Paint);
            for(int Part=0;Part<3;++Part)
            {
                // Outside, the lower half inside, the upper half inside.
                const bool Out=Part==0;const double D=Out?T:0,S0=Out?-1:1,Low0=Part==2?R.Dado:0,Up=Part==1?R.Dado:1e6;if(Low0>=FMath::Max(A.Top,B.Top)-1)continue;const C K=Out?Low:Part==1?R.Band:R.Wall,K0[4]={K,K,K,K};
                const V P0[4]={Spot(A,D,Low0),Spot(B,D,Low0),Spot(B,D,FMath::Min(B.Top-1,Up)),Spot(A,D,FMath::Min(A.Top-1,Up))},N0[4]={Way(A,S0,0),Way(B,S0,0),Way(B,S0,0),Way(A,S0,0)};Sheet(M,P0,N0,K0);
            }
        }
        const FSkin Edge0(M,ESurf::Plastic);constexpr double Over=.7,Bend=2;const double Ds[4]={-Over,Bend,T-Bend,T+Over},Zs[4]={-1.6,.6,.6,-1.6},Ns[4]={.9,.12,-.12,-.9};const C K0[4]={R.Cap,R.Cap,R.Cap,R.Cap};
        for(int J=0;J<3;++J){const V P0[4]={Spot(A,Ds[J],A.Top+Zs[J]),Spot(B,Ds[J],B.Top+Zs[J]),Spot(B,Ds[J+1],B.Top+Zs[J+1]),Spot(A,Ds[J+1],A.Top+Zs[J+1])},N0[4]={Way(A,Ns[J],1),Way(B,Ns[J],1),Way(B,Ns[J+1],1),Way(A,Ns[J+1],1)};Sheet(M,P0,N0,K0);}
    }
    for(int End=0;End<2;++End)
    {
        const FRing &A=End?Q.Last():Q[0],&B=End?Q[Q.Num()-2]:Q[1];const V N=(Spot(A,0,0)-Spot(B,0,0)).GetSafeNormal();const FSkin Edge0(M,ESurf::Plastic);
        Sheet(M,Spot(A,-.7,0),Spot(A,T+.7,0),Spot(A,T+.7,A.Top+.2),Spot(A,-.7,A.Top+.2),N,R.Cap);
    }
}
}
void Shell(FRoom& R,std::initializer_list<FGap> Front,std::initializer_list<FGap> SideGaps)
{
    Batch& M=R.M();const double T=Thick,E=FMath::Max(T+2,R.Round),In=E-T;auto Fall=[&](double Free){return FMath::Lerp(Sill,R.High,Smooth01(Free/R.Slope));};
    FarWall(R,true,R.W0+E,R.W1-E,Fall);FarWall(R,false,R.X0+E,R.X1-E,Fall);
    // Under the furniture there is a slab, so nobody sees the lawn through a joint. The walls stand on it.
    {const FSkin Slab0(M,ESurf::Concrete);const V A=R.At(R.X0+1,R.W0+1,-9),B=R.At(R.X1-1,R.W1-1,.12);RoundBox(M,A.ComponentMin(B),A.ComponentMax(B),R.Round,.2,Shade(R.Skin,.8),Shade(R.Band,.8));}
    TArray<FRing> Q;auto Flush=[&]{if(Q.Num()>1)CutLine(R,Q);Q.Reset();};
    auto Bend=[&](double X,double W,double A0,double A1,double Top,bool High){for(int I=0;I<=5;++I){const double A=FMath::Lerp(A0,A1,I/5.);const P Out(FMath::Cos(A),FMath::Sin(A));Q.Add({P(X,W)+Out*In,-Out,Top,false});}(void)High;};
    auto Straight=[&](bool OnBack,double From,double To,bool Down){const double Long=FMath::Abs(To-From);TArray<double> S;for(int I=0;I<=8;++I)S.Add(FMath::Min(R.Slope*I/8.,Long));for(double A=R.Slope+40;A<Long-20;A+=60)S.Add(A);S.Add(Long);const int N=S.Num();for(int I=0;I<N;++I){const double A=Down?S[N-1-I]:S[I],Where=Down?To+(From>To?A:-A):From+(To>From?A:-A);Q.Add({OnBack?P(R.In1(),Where):P(Where,R.Far()),OnBack?P(-1,0):P(0,-1),Fall(A),true});}};
    // Round the room once: up the back wall, along the side, down again, and low past the two walls that are gone.
    Bend(R.X1-E,R.W0+E,-PI*.5,0,Sill,false);Straight(true,R.W0+E,R.W1-E,false);Bend(R.X1-E,R.W1-E,0,PI*.5,R.High,true);Straight(false,R.X1-E,R.X0+E,true);Bend(R.X0+E,R.W1-E,PI*.5,PI,Sill,false);
    auto Low=[&](bool IsFront,double From,double To,std::initializer_list<FGap> Gaps)
    {
        TArray<P> Holes;for(const auto& G:Gaps)Holes.Add(P(G.At-G.Wide*.5,G.At+G.Wide*.5));const double Dir=To>From?1:-1;Holes.Sort([&](const P& A,const P& B){return (A.X-B.X)*Dir<0;});
        auto Add=[&](double A){Q.Add({IsFront?P(R.In0(),A):P(A,R.Near()),IsFront?P(1,0):P(0,1),Sill,false});};
        Add(From);for(const P& H:Holes){const double A=Dir>0?H.X:H.Y,B=Dir>0?H.Y:H.X;Add(A);Flush();Add(B);}Add(To);
    };
    Low(true,R.W1-E,R.W0+E,Front);Bend(R.X0+E,R.W0+E,PI,PI*1.5,Sill,false);Low(false,R.X0+E,R.X1-E,SideGaps);Flush();
    // Thresholds.
    const FSkin Metal0(M,ESurf::Metal);for(const auto& G:Front)R.Slab(R.X0-2,R.In0()+2,G.At-G.Wide*.5,G.At+G.Wide*.5,-3,1.6,Alu,.8);for(const auto& G:SideGaps)R.Slab(G.At-G.Wide*.5,G.At+G.Wide*.5,R.W0-2,R.Near()+2,-3,1.6,Alu,.8);
    // Nobody walks through walls.
    YardCells(V(R.X0,FMath::Min(R.Y*R.W0,R.Y*R.W1),0),V(R.X1,FMath::Max(R.Y*R.W0,R.Y*R.W1),0),[&](int I){R.Yard.Full[I]=2;});
    R.Mark(R.X0,R.X0+20,R.W0,R.W1);R.Mark(R.X1-20,R.X1,R.W0,R.W1);R.Mark(R.X0,R.X1,R.W0,R.W0+20);R.Mark(R.X0,R.X1,R.W1-20,R.W1);
    for(const auto& G:Front)R.Clear(R.X0-6,R.X0+24,G.At-G.Wide*.5+6,G.At+G.Wide*.5-6);for(const auto& G:SideGaps)R.Clear(G.At-G.Wide*.5+6,G.At+G.Wide*.5-6,R.W0-6,R.W0+24);
}
void Partition(FRoom& R,double XA,double XB,double WA,double WB,double High,C K)
{
    Batch& M=R.M();{const FSkin Coat(M,ESurf::Paint);R.Slab(XA,XB,WA,WB,0,High-1,K,1);}const FSkin Edge0(M,ESurf::Plastic);R.Slab(XA-.7,XB+.7,WA-.7,WB+.7,High-2,High+.6,R.Cap,1.2);R.Mark(XA,XB,WA,WB);
}
void DoorIn(FRoom& R,bool OnBack,double At,double Wide,C K,double High)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double A=R.Along(F,At),W=Wide*.5;const FSkin Coat(M,ESurf::Plastic);
    Pillow(M,F,A-W-6,A+W+6,0,High+6,0,3.4,1.4,R.Trim,.06);Pillow(M,F,A-W,A+W,1,High,3,4.6,1.4,K,.05);Pillow(M,F,A-W+7,A+W-7,High*.52,High-9,4.4,5.6,1.6,Shade(K,1.08),.12);Pillow(M,F,A-W+7,A+W-7,9,High*.44,4.4,5.6,1.6,Shade(K,1.08),.12);
    const FSkin Metal0(M,ESurf::Metal);const double E=A+(W-9);Rod(M,F.At(E,High*.42,8),F.At(E,High*.56,8),1.8,Alu,5);for(double Z:{High*.43,High*.55})Rod(M,F.At(E,Z,4),F.At(E,Z,8),1.2,Alu,4);
}

// ---------------------------------------------------------------- counters

void CounterIn(FRoom& R,double XA,double XB,double WA,double WB,double High,C FrontPaint,C Top,int Lit,int Slats)
{
    Batch& M=R.M();{const FSkin Kick(M,ESurf::Plastic);R.Slab(XA+3,XB-3,WA+3,WB-3,0,8,Ink,1);}
    {const FSkin Body(M,ESurf::Paint);R.Block(XA,XB,WA,WB,6,High-5,5,FrontPaint,FrontPaint,1);}
    {const FSkin Slab0(M,ESurf::Tile);R.Block(XA-4,XB+4,WA-4,WB+4,High-6,High,7,Top,Shade(Top,1.03),2);}
    R.Mark(XA,XB,WA,WB);if(!Lit&&!Slats)return;
    for(int Dir:{ESide::Front,ESide::Back,ESide::Left,ESide::Right})
    {
        const FFace F=Plane(R,XA,XB,WA,WB,0,High,Dir);const double Long=Dir<2?FMath::Abs(WB-WA):FMath::Abs(XB-XA);
        if(Lit>>Dir&1){const FSkin Shine(M,ESurf::Glow);Pillow(M,F,4,Long-4,High-10,High-7,-.2,1.6,.8,Mix(FrontPaint,LampWarm,.75),.1);}
        if(Slats>>Dir&1){const FSkin Wood0(M,ESurf::Paint);const int N=FMath::Max(2,int((Long-10)/8.4));for(int I=0;I<N;++I){const double A=5+(Long-10)*I/N,B=5+(Long-10)*(I+1)/N;Pillow(M,F,A+.5,B-.5,9,High-12,-.4,2.2,2.2,Shade(FrontPaint,1.04),.6);}}
    }
}
void Cabinet(FRoom& R,double XA,double XB,double WA,double WB,double High,C K,C Top,int Doors,int Open)
{
    Batch& M=R.M();{const FSkin Kick(M,ESurf::Plastic);R.Slab(XA+2,XB-2,WA+2,WB-2,0,8,Ink,1);}{const FSkin Body(M,ESurf::Paint);R.Block(XA,XB,WA,WB,6,High-4,3,K,K,1);}
    {const FSkin Slab0(M,ESurf::Tile);R.Block(XA-3,XB+1,WA-1,WB+1,High-5,High,3,Top,Shade(Top,1.03),1.6);}R.Mark(XA,XB,WA,WB);
    const FFace F=Plane(R,XA,XB,WA,WB,0,High,Open);const double Long=Open<2?FMath::Abs(WB-WA):FMath::Abs(XB-XA);const FSkin Coat(M,ESurf::Plastic);
    for(int I=0;I<Doors;++I)
    {
        const double A=2+(Long-4)*I/Doors,B=2+(Long-4)*(I+1)/Doors;const bool Drawers=(I+R.Kind)%3==1;
        if(Drawers)for(int J=0;J<3;++J){const double Z0=9+(High-17)*J/3,Z1=9+(High-17)*(J+1)/3;Pillow(M,F,A+.8,B-.8,Z0+.6,Z1-.6,-.2,1.8,1.2,Shade(K,1.05),.12);Pillow(M,F,(A+B)*.5-6,(A+B)*.5+6,Z1-5.4,Z1-3.6,1.6,3.6,.6,Alu,.3);}
        else {Pillow(M,F,A+.8,B-.8,9.6,High-8.6,-.2,1.8,1.4,Shade(K,1.05),.1);const double H=I%2?A+4.4:B-4.4;Pillow(M,F,H-.9,H+.9,High*.5,High*.5+14,1.6,3.6,.6,Alu,.3);}
    }
}

// ---------------------------------------------------------------- on the walls

// A sold out thing loses its colour.
static void Fade0(Batch& M,int From){for(int I=From;I<M.Pos.Num();++I){auto& K=M.Col[I];const int G=(K.R*3+K.G*6+K.B)/10;K.R=uint8((K.R+G*4)/7*.86);K.G=uint8((K.G+G*4)/7*.88);K.B=uint8((K.B+G*4)/7*.9);}}
void MenuBoard(FRoom& R,bool OnBack,double A,double B,double ZA,double ZB,C Ground0,C Card)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const P Q=R.Along(F,A,B);const int N=FMath::Max(1,R.Menu.Num());const double Long=Q.Y-Q.X-6,Tall=ZB-ZA;
    int Rows=1;double Best=0;for(int T:{1,2}){const double Cell=FMath::Min(Long/FMath::DivideAndRoundUp(N,T),(Tall-(T>1?0:6))/T);if(Cell>Best*1.04){Best=Cell;Rows=T;}}const int Cols=FMath::DivideAndRoundUp(N,Rows);const double Wide=Long/Cols,High=Tall/Rows;
    {const FSkin Shell0(M,ESurf::Plastic);Pillow(M,F,Q.X-3,Q.Y+3,ZA-3,ZB+3,0,6,2,Ground0,.05);}
    for(int I=0;I<Cols*Rows;++I)
    {
        const double A0=Q.X+3+I%Cols*Wide+1.4,A1=Q.X+3+(I%Cols+1)*Wide-1.4,Z0=ZB-(I/Cols+1)*High+1.4,Z1=ZB-I/Cols*High-1.4,Mid=(A0+A1)*.5;const int Product=R.Menu.IsValidIndex(I)?R.Menu[I]:-1;const bool There=Product>=0&&R.Stocked.IsValidIndex(I)&&R.Stocked[I],Star=I==R.Special&&There;
        {const FSkin Shine(M,ESurf::Glow);Pillow(M,F,A0,A1,Z0,Z1,5,6.6,1.6,There?Star?Mix(Card,Yellow,.55):Card:Mix(Card,Ground0,.55),.04);}
        if(Product<0)continue;const int From=M.Pos.Num();
        {
            // Flattened, or it would throw a shadow across its neighbour. Then as large as the card allows.
            const FSpot Flat(M,F.At(Mid,Z0,8.4),FaceYaw(F),1);const FTransform Old=M.Frame;M.Frame=FTransform(FQuat::Identity,V::ZeroVector,V(.32,1,1))*Old;Ware(M,Product,V::ZeroVector,1);M.Frame=Old;
        }
        double U0=1e9,U1=-1e9,Low=1e9,Top=-1e9;const V Zero=F.At(0,0,8.4);for(int J=From;J<M.Pos.Num();++J){const V D=M.Pos[J]-Zero;const double U=D|F.U;U0=FMath::Min(U0,U);U1=FMath::Max(U1,U);Low=FMath::Min(Low,D.Z);Top=FMath::Max(Top,D.Z);}
        const double Floor0=Z0+(High>26?9:6),Size=FMath::Min(FMath::Min((A1-A0-5)/FMath::Max(1.,U1-U0),(Z1-3-Floor0)/FMath::Max(1.,Top-Low)),2.6);const V From0=F.At((U0+U1)*.5,(Low+Top)*.5,8.4),To=F.At(Mid,(Floor0+Z1-3)*.5,8.4);for(int J=From;J<M.Pos.Num();++J)M.Pos[J]=To+(M.Pos[J]-From0)*Size;
        if(!There)Fade0(M,From);
        // What it costs, as a row of dots: more dots, more money.
        const int Dots=FMath::Clamp(1+int(FMath::Loge(double(FMath::Max(1,Products[Product].Price)))/.9),1,6);const double Step=FMath::Min(4.4,(A1-A0-4)/Dots);const FSkin Ink0(M,ESurf::Plastic);
        for(int D=0;D<Dots;++D){const double X=Mid+(D-(Dots-1)*.5)*Step;Pillow(M,F,X-1.2,X+1.2,Z0+2.6,Z0+5,6.4,7.4,1,There?Star?Coral:Mix(R.Main,Ink,.35):C(0xa9b0b4),.5);}
    }
}
void ShelfIn(FRoom& R,bool OnBack,double A,double B,double Z,double Deep,C K)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const P Q=R.Along(F,A,B);{const FSkin Wood0(M,K==Panel?ESurf::Wood:ESurf::Plastic,0,F.U);Pillow(M,F,Q.X,Q.Y,Z-3.2,Z,0,Deep,1.2,K,.05);}
    const FSkin Metal0(M,ESurf::Plastic);const int N=FMath::Max(2,int((Q.Y-Q.X)/56)+1);for(int I=0;I<N;++I){const double X=FMath::Lerp(Q.X+5,Q.Y-5,double(I)/(N-1));Pillow(M,F,X-1,X+1,Z-11,Z-3,0,2,.5,Ink,.1);Rod(M,F.At(X,Z-10,1.4),F.At(X,Z-3.4,Deep*.72),.9,Ink,4);}
}
void Cooler(FRoom& R,bool OnBack,double A,double B,double High,C Head,TArrayView<const int> Shown)
{
    Batch& M=R.M();constexpr double Deep=38;const FFace F=WallOf(R,OnBack);const P Q=R.Along(F,A,B);const double L=Q.Y-Q.X;const int Doors=FMath::Max(1,FMath::RoundToInt(L/52));const FRotator Turn(0,F.Yaw(),0);
    auto Mass=[&](double A0,double A1,double Z0,double Z1,double D0,double D1,C K,double Bevel=1.6){Soft(M,F.At((A0+A1)*.5,(Z0+Z1)*.5,(D0+D1)*.5),V(A1-A0,D1-D0,Z1-Z0),K,Turn,Bevel);};
    {const FSkin Shell0(M,ESurf::Plastic);Mass(Q.X,Q.Y,0,9,0,Deep-2,Ink);Mass(Q.X-4,Q.X,0,High+17,0,Deep,Head,2);Mass(Q.Y,Q.Y+4,0,High+17,0,Deep,Head,2);Mass(Q.X-4,Q.Y+4,High,High+17,0,Deep+2,Head,3);}
    {
        const FSkin Shine(M,ESurf::Glow);Sheet(M,F.At(Q.X,9,1.4),F.At(Q.Y,9,1.4),F.At(Q.Y,High,1.4),F.At(Q.X,High,1.4),F.N,0xd4eefa,0xd4eefa,0xf0fbff,0xf0fbff);Sheet(M,F.At(Q.X,9.4,1.4),F.At(Q.Y,9.4,1.4),F.At(Q.Y,9.4,Deep-3),F.At(Q.X,9.4,Deep-3),V::UpVector,0xcfe9f4);
        for(int I=0;I<=Doors;++I)if(I<Doors)Pillow(M,F,Q.X+L*I/Doors+4,Q.X+L*(I+1)/Doors-4,High-3.4,High-.6,Deep-9,Deep-5,.8,0xffffff,.2);Pillow(M,F,Q.X+6,Q.Y-6,High+5,High+12.6,Deep+1.8,Deep+3.2,1.4,Mix(Head,White,.72),.1);
        for(int I=0;I<3;++I)SignIcon(M,F,FMath::Lerp(Q.X+18,Q.Y-18,I/2.),High+8.8,Deep+3.8,7.6,I==1?18:15,Head);
    }
    const FSkin Goods0(M,ESurf::Plastic);constexpr int Rows=4;const double Step=(High-14)/Rows;static constexpr C Dyes[]={0x3d8bff,0x49b96a,0xff8a3d,0xd9483b,0xffc53d,0x8b6fe0,0x14b8c4,0xf06a9a};
    for(int I=0;I<Doors;++I)
    {
        const double A0=Q.X+L*I/Doors+3,A1=Q.X+L*(I+1)/Doors-3;
        for(int Z=0;Z<Rows;++Z)
        {
            const double Low=11+Z*Step;Pillow(M,F,A0-1,A1+1,Low-1.6,Low,1,Deep-7,.6,0xf4f8fa,.05);Pillow(M,F,A0-1,A1+1,Low-2.4,Low+1.6,Deep-7.4,Deep-6,.5,Mix(Head,White,.4),.1);
            const int Product=Shown.Num()&&(I+Z*3)%4<2?Shown[(I+Z)%Shown.Num()]:-1;if(Product>=0&&R.Menu.Contains(Product)&&!R.Has(Product))continue;
            if(Product>=0){const double Wide=WareWide(Product)*1.06+1.4;const int N=FMath::Max(1,int((A1-A0)/Wide));for(int J=0;J<N;++J)Ware(M,Product,F.At(A0+(A1-A0)*(J+.5)/N,Low,Deep-15),1.06,FaceYaw(F));continue;}
            // Cans and bottles of brands that only exist here, two of a kind side by side.
            const int N=int((A1-A0)/9.4);for(int J=0;J<N;++J){const int Kind=int(Noise(J/2+I*7,Z,R.Place.Id+3)*7.99);const C K=Dyes[Kind];const V At=F.At(A0+(A1-A0)*(J+.5)/N,Low,Deep-13);if(Z%2)Lathe(M,At,{{3.6,0,Shade(K,.8)},{3.9,1,K},{3.9,8,K},{3.9,8,White},{3.9,11,White},{3.9,11,K},{3.7,14.4,K},{3.2,15.4,Alu},{0,15.4,Alu}},7);else Lathe(M,At,{{3.5,0,K},{3.9,1.4,K},{3.9,6,K},{4,6,White},{4,11,White},{3.9,11,K},{3.4,15,K},{1.4,18.6,K},{1.6,18.6,Shade(K,.7)},{1.6,20.6,Shade(K,.7)},{0,20.8,Shade(K,.7)}},7);}
        }
    }
    // Doors: slim frames, long handles and two glints. A pane would only hide the goods.
    for(int I=0;I<Doors;++I)
    {
        const double A0=Q.X+L*I/Doors,A1=Q.X+L*(I+1)/Doors;for(double E:{A0,A1-2.6})Pillow(M,F,E,E+2.6,9,High,Deep-4,Deep-1,.7,0xe9eef0,.1);Pillow(M,F,A0,A1,9,12.4,Deep-4,Deep-1,.7,0xe9eef0,.1);Pillow(M,F,A0,A1,High-3,High,Deep-4,Deep-1,.7,0xe9eef0,.1);
        const double H=I%2?A0+6:A1-6;const FSkin Metal0(M,ESurf::Metal);Rod(M,F.At(H,High*.42,Deep+2.4),F.At(H,High*.72,Deep+2.4),1.3,Alu,5);for(double Z:{High*.44,High*.7})Rod(M,F.At(H,Z,Deep-1.4),F.At(H,Z,Deep+2.4),1,Alu,4);
    }
    if(OnBack)R.Mark(R.In1()-Deep,R.In1(),A,B);else R.Mark(A,B,R.Far()-Deep,R.Far());
}
void Picture(FRoom& R,bool OnBack,double At,double Z,double Wide,double High,C Frame,C Ground0,int Icon,C K)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double A=R.Along(F,At);{const FSkin Shell0(M,Frame==Panel?ESurf::Wood:ESurf::Plastic);Pillow(M,F,A-Wide*.5,A+Wide*.5,Z-High*.5,Z+High*.5,0,2.6,1,Frame,.05);}
    const FSkin Paper(M,ESurf::Paint);PlateOn(M,F,A-Wide*.5+3,A+Wide*.5-3,Z-High*.5+3,Z+High*.5-3,2.9,Ground0);if(Icon)SignIcon(M,F,A,Z,3.3,FMath::Min(Wide,High)*.62,Icon,K);
}
void NeonIcon(FRoom& R,bool OnBack,double At,double Z,double Size,int Icon,C K)
{
    // A disc of light behind, a ring of tube around, the sign on short spacers.
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double A=R.Along(F,At);TArray<V,TInlineAllocator<24>> Q;for(int I=0;I<=20;++I){const double T=I*PI*.1;Q.Add(F.At(A+FMath::Cos(T)*Size*.62,Z+FMath::Sin(T)*Size*.62,3.4));}
    Neon(M,Q,1.5,K);const FSkin Shine(M,ESurf::Glow);SignIcon(M,F,A,Z,3.4,Size*.86,Icon,K);SignIcon(M,F,A,Z,2.2,Size*.94,Icon,Mix(K,R.Wall,.6));
}
void Clock(FRoom& R,bool OnBack,double At,double Z,double Size,C K)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double A=R.Along(F,At);{const FSkin Shell0(M,ESurf::Plastic);Soft(M,F.At(A,Z,1.8),OnBack?V(3.6,Size,Size):V(Size,3.6,Size),K,FRotator::ZeroRotator,Size*.3);}
    const FSkin Paper(M,ESurf::Paint);SignIcon(M,F,A,Z+Size*.04,3.9,Size*1.46,23,White);const FSkin Hand(M,ESurf::Plastic);for(int I=0;I<4;++I){const double T=I*PI*.5;Spark(M,F.At(A+FMath::Cos(T)*Size*.33,Z+FMath::Sin(T)*Size*.33,4.4),.9,Ink);}
}
void Mat(FRoom& R,double X,double W,double Deep,double Wide,C K,C Rim)
{
    Batch& M=R.M();const FSkin Cloth0(M,ESurf::Cloth);R.Block(X-Deep*.5,X+Deep*.5,W-Wide*.5,W+Wide*.5,.6,2.2,5,Rim,Rim,.6);R.Block(X-Deep*.5+3,X+Deep*.5-3,W-Wide*.5+3,W+Wide*.5-3,1,2.6,3,K,K,.4);
}
void Rug(FRoom& R,double X,double W,double Size,C K,C K2)
{
    Batch& M=R.M();const FSkin Cloth0(M,ESurf::Cloth);Lathe(M,R.At(X,W,.8),{{Size,0,Shade(K2,.9)},{Size,1.4,K2},{Size*.82,1.6,K2},{Size*.82,1.6,K},{Size*.4,1.8,K},{Size*.4,1.8,K2},{Size*.3,1.8,K2},{Size*.3,1.8,K},{0,1.9,K}},22);
}

// ---------------------------------------------------------------- machines and small things

void Screen(Batch& M,V At,double Yaw,C K)                          // the staff stand at local -X, the guest at +X
{
    const FSpot Spot(M,At,Yaw);const FSkin Shell0(M,ESurf::Plastic);Soft(M,V(0,0,2),{17,22,4},White,FRotator::ZeroRotator,1.4);Soft(M,V(1,0,9),{4,6,12},Alu,FRotator::ZeroRotator,1);
    {const FSpot Lean(M,V(-1,0,20),FRotator(16,0,0));Soft(M,V::ZeroVector,{3.4,28,20},White,FRotator::ZeroRotator,1.5);const FSkin Shine(M,ESurf::Glow);const FFace F{V(-1.8,12.4,-8.4),V(0,-1,0),V(-1,0,0)};PlateOn(M,F,0,24.8,0,16.8,.1,0xdff4fb);PlateOn(M,F,1.4,15,2,14.6,.2,White);PlateOn(M,F,17,23,9,14.6,.2,K);PlateOn(M,F,17,23,2,7,.2,0xffd76a);}
    {const FSpot Lean(M,V(5.4,0,17),FRotator(-14,0,0));Soft(M,V::ZeroVector,{2.4,17,11},White,FRotator::ZeroRotator,1.2);const FSkin Shine(M,ESurf::Glow);const FFace F{V(1.3,-7.4,-4.4),V(0,1,0),V(1,0,0)};PlateOn(M,F,0,14.8,0,8.8,.1,K);PlateOn(M,F,2,9,3.4,5.4,.2,White);}
    Soft(M,V(9,15,3.4),{12,8,3.4},Ink,FRotator(10,0,0),1.2);const FSkin Shine(M,ESurf::Glow);Soft(M,V(8,15,5.4),{4,6,.8},0x9be8c4,FRotator(10,0,0),.2);
}
void Kiosk(Batch& M,V At,double Yaw,C K,TArrayView<const int> Menu)
{
    // Somebody standing at local -X orders here with a finger. Pictures of the real menu, nothing to read.
    const FSpot Spot(M,At,Yaw);{const FSkin Shell0(M,ESurf::Plastic);RoundBox(M,V(-15,-19,0),V(15,19,5),6,1.6,White,Pale);Soft(M,V(2,0,34),{8,20,62},White,FRotator::ZeroRotator,2.6);}
    const FSpot Lean(M,V(0,0,104),FRotator(6,0,0));{const FSkin Shell0(M,ESurf::Plastic);Soft(M,V::ZeroVector,{8,50,84},K,FRotator::ZeroRotator,4);Soft(M,V(-8,0,-48),{12,16,9},Ink,FRotator::ZeroRotator,2);}
    const FFace F{V(-4.1,22,-38.5),V(0,-1,0),V(-1,0,0)};{const FSkin Shine(M,ESurf::Glow);Pillow(M,F,0,44,0,77,0,.8,1.6,0xf4fbff,.02);Pillow(M,F,3,41,64,74,.6,1.4,1.6,K,.05);Pillow(M,F,10,34,3,11,.6,1.6,2,Coral,.1);}
    for(int I=0;I<4;++I)
    {
        const double A=11.6+(I%2)*20.8,Z=40-(I/2)*24.;{const FSkin Shine(M,ESurf::Glow);Pillow(M,F,A-9.4,A+9.4,Z-10,Z+12,.6,1.4,1.6,I==1?0xffe6a8:0xe3f3f8,.05);}
        if(Menu.Num()){const int Product=Menu[I%Menu.Num()];const FTransform Old=M.Frame;M.Frame=FTransform(FQuat::Identity,F.At(A,Z-8,2.4),V(.24,1,1))*Old;Ware(M,Product,V::ZeroVector,FMath::Min(14./WareWide(Product),.95));M.Frame=Old;}
    }
}
void MemberBoard(Batch& M,V At,double Yaw,C K)
{
    const FSpot Spot(M,At,Yaw);{const FSkin Metal0(M,ESurf::Plastic);RoundBox(M,V(-13,-17,0),V(13,17,3.4),6,1.2,Ink,Ink);Rod(M,V(3,0,3),V(3,0,44),1.8,Ink,6);}
    const FSpot Lean(M,V(0,0,74),FRotator(5,0,0));const FSkin Shell0(M,ESurf::Plastic);Soft(M,V::ZeroVector,{4.4,42,62},K,FRotator::ZeroRotator,2);const FFace F{V(-2.3,21,-31),V(0,-1,0),V(-1,0,0)};
    Pillow(M,F,3,39,3,59,0,.8,2,White,.03);const FSkin Shine(M,ESurf::Glow);Pillow(M,F,7,35,28,50,.6,2.4,2.4,Yellow,.2);SignIcon(M,F,21,39.4,2.9,17,20,White);for(int I=0;I<3;++I)SignIcon(M,F,11+I*10,15,1.2,9,I==1?11:20,I==1?Coral:K);
}
void Cooling(FRoom& R,bool OnBack,double At,double Z)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double A=R.Along(F,At);const FRotator Turn(0,F.Yaw(),0);{const FSkin Shell0(M,ESurf::Plastic);Soft(M,F.At(A,Z,8),V(66,16,21),0xfdfefe,Turn,4);Soft(M,F.At(A,Z-10.4,10),V(56,9,2),0xb9cdd6,FRotator(0,F.Yaw(),14),.8);Pillow(M,F,A-28,A+28,Z-7,Z-6,15.8,16.6,.4,0xc7d3d8,.1);}
    const FSkin Shine(M,ESurf::Glow);Pillow(M,F,A+17,A+27,Z+1,Z+4.4,15.8,16.8,.8,0x7fe0ff,.1);
}
void Cups(Batch& M,V At,int Stacks,C K,double High)
{
    const FSkin Shell0(M,ESurf::Plastic);for(int I=0;I<Stacks;++I){const double H=High*(.72+.28*Noise(I,int(At.X),5));const V Q=At+V((I%2)*3.,(I-(Stacks-1)*.5)*12.4,0);Lathe(M,Q,{{0,0,K},{4.4,0,K},{5.4,7,K},{5.4,H-3,K},{5.9,H-3,Shade(K,1.05)},{5.9,H,White},{5,H,White},{4.4,H-5,Shade(K,.8)}},9);for(double Z=9;Z<H-4;Z+=3.4)Loop(M,Q+V(-5.6,-5.6,Z),Q+V(5.6,5.6,Z+.7),5.6,.2,.5,Shade(K,.88),K);}
}
void Bottles(FRoom& R,const FFace& Q,double A0,double A1,double Z,double D,int Seed)
{
    Batch& M=R.M();const FSkin Shell0(M,ESurf::Plastic);static constexpr C Dyes[]={0xf6a723,0xe85d6a,0x7a4a30,0x59b85a,0xb98cf0,0xffd24a,0x3f8f52,0xff9ebb};const int N=FMath::Max(1,int((A1-A0)/9.6));
    for(int I=0;I<N;++I){const C K=Dyes[int(Noise(I,Seed,71)*7.99)];const V At=Q.At(A0+(A1-A0)*(I+.5)/N,Z,D);Lathe(M,At,{{0,0,K},{3.6,0,K},{3.9,1,K},{3.9,5,K},{4,5,White},{4,11,White},{3.9,11,K},{3.6,14.6,K},{1.3,18,K},{1.3,21,K},{1.7,21,Ink},{1.7,23,Ink},{0,23.2,Ink}},7);if(I%3==0)Rod(M,At+V(0,0,23)+Q.N*0,At+V(0,0,25)+Q.N*5,.7,Ink,4);}
}
void Jars(FRoom& R,const FFace& Q,double A0,double A1,double Z,double D,int Seed)
{
    Batch& M=R.M();const FSkin Shell0(M,ESurf::Plastic);static constexpr C Dyes[]={0x3a2620,0xf6c65a,0xd9483b,0x7a4a30,0xf4e2c0,0x8fbf57,0xf49ab8,0xe8913a};const int N=FMath::Max(1,int((A1-A0)/14.));
    for(int I=0;I<N;++I){const C K=Dyes[int(Noise(I,Seed,73)*7.99)];const double Up=9+6*Noise(I,Seed,75);const V At=Q.At(A0+(A1-A0)*(I+.5)/N,Z,D);Lathe(M,At,{{0,0,K},{5.4,0,K},{6,1.2,K},{6,Up,Shade(K,1.08)},{6,Up,0xe6f3f8},{6,17,0xeef8fb},{5.4,17.6,0xeef8fb},{5.8,17.6,I%2?R.Main:C(Panel)},{5.8,20.4,I%2?R.Main:C(Panel)},{0,20.8,I%2?R.Main:C(Panel)}},9);}
}

// ---------------------------------------------------------------- furniture

void Sofa(FRoom& R,double X,double W,double Degrees,double Long,C K,C Cushion)
{
    // Looks to local +X, so Degrees is where the people on it look.
    Batch& M=R.M();const FSpot Spot(M,R.At(X,W),R.Yaw(Degrees)+180);const double Y=Long*.5;{const FSkin Legs(M,ESurf::Wood);for(double A:{-1.,1.})for(double B:{-1.,1.})Rod(M,V(A*15,B*(Y-6),0),V(A*14,B*(Y-7),10),2.2,Panel,5);}
    const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(0,0,20),V(44,Long,20),K,FRotator::ZeroRotator,5);Soft(M,V(17,0,46),V(13,Long,44),K,FRotator(6,0,0),5.5);for(double E:{-1.,1.})Soft(M,V(-1,E*(Y-4.5),35),V(42,9,20),Shade(K,1.04),FRotator::ZeroRotator,4.2);
    const int N=FMath::Max(1,FMath::RoundToInt((Long-16)/52));for(int I=0;I<N;++I){const double A=((I+.5)/N-.5)*(Long-18);Soft(M,V(-5,A,33),V(33,(Long-20)/N,9),Shade(K,1.08),FRotator::ZeroRotator,3.8);if((I+R.Kind)%2==0)Soft(M,V(7,A+(I%2?-9:9),46),V(8,20,20),Cushion,FRotator(16,0,(I%2?-1:1)*8),4);}
    const double T=FMath::DegreesToRadians(Degrees);for(int I=0;I<N;++I){const double A=((I+.5)/N-.5)*(Long-18);R.Seat(X-FMath::Sin(T)*A+FMath::Cos(T)*4,W+FMath::Cos(T)*A+FMath::Sin(T)*4,Degrees,37,EUse::Bench);}
    const bool Across=FMath::Abs(FMath::Cos(T))>.7;R.Mark(X-(Across?18:Y-4),X+(Across?18:Y-4),W-(Across?Y-4:18),W+(Across?Y-4:18));
}
void TableIn(FRoom& R,double X,double W,double Size,C Top,int What)
{
    Batch& M=R.M();const FSpot Spot(M,R.At(X,W));{const FSkin Metal0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{Size*.55,0,Ink},{Size*.55,1.6,Ink},{3.6,4,Ink},{2.6,8,Ink},{2.6,60,Ink},{6,64,Ink}},12);}
    {const FSkin Wood0(M,What>1?ESurf::Tile:ESurf::Wood);Lathe(M,V(0,0,63.6),{{0,0,Shade(Top,.7)},{Size-2,0,Shade(Top,.8)},{Size,1.6,Top},{Size,4,Top},{Size-1.4,5.2,Shade(Top,1.04)},{0,5.2,Shade(Top,1.04)}},20);}
    {const FSkin Shell0(M,ESurf::Plastic);const V Q(4,2,68.8);if(What%2)Lathe(M,Q,{{0,0,White},{3.4,0,White},{4,6,White},{3.6,6,Pale},{0,5.6,Pale}},8);Plant(M,Q+V(0,0,What%2?4:0),.16,Bloom,R.Place.Id+int(X),R.Main);}
    R.Mark(X-Size*.6,X+Size*.6,W-Size*.6,W+Size*.6);
}
void LowTable(FRoom& R,double X,double W,double Size,C Top)
{
    Batch& M=R.M();const FSpot Spot(M,R.At(X,W));{const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<3;++I)Rod(M,Rad(I*2.094+.4,Size*.72),Rad(I*2.094+.4,Size*.5,30),1.8,Shade(Top,.8),5);Lathe(M,V(0,0,29),{{0,0,Shade(Top,.7)},{Size-2,0,Shade(Top,.8)},{Size,1.6,Top},{Size,4,Top},{Size-1.4,5.2,Shade(Top,1.04)},{0,5.2,Shade(Top,1.04)}},20);}
    {const FSkin Paper(M,ESurf::Paint);Soft(M,V(-Size*.3,Size*.2,35),{11,15,1.2},Coral,FRotator(0,24,0),.3);Soft(M,V(-Size*.26,Size*.24,36.2),{11,15,1.2},Azure,FRotator(0,8,0),.3);}Plant(M,V(Size*.34,-Size*.2,34),.2,Bloom,R.Place.Id+int(X),R.Main);R.Mark(X-Size*.6,X+Size*.6,W-Size*.6,W+Size*.6);
}
void ChairIn(FRoom& R,double X,double W,double Degrees,C K,int Type)
{
    Batch& M=R.M();const V At=R.At(X,W);
    if(Type==1){BarStool(M,At,K);R.Seat(X,W,Degrees,70,EUse::HighStool);}
    else if(Type==2)
    {
        // A low round stool with a cushion.
        {const FSkin Wood0(M,ESurf::Wood);for(int I=0;I<4;++I)Rod(M,At+Rad(I*PI*.5+.78,14),At+Rad(I*PI*.5+.78,10,36),2.2,Panel,5);}const FSkin Cloth0(M,ESurf::Cloth);Lathe(M,At+V(0,0,35),{{0,0,Shade(K,.8)},{15,0,Shade(K,.86)},{17,3,K},{16.4,7,K},{13,9,Shade(K,1.05)},{0,9.6,Shade(K,1.05)}},14);R.Seat(X,W,Degrees,44.5,EUse::Stool);
    }
    else if(Type==3)
    {
        // A tub chair one sinks into.
        const FSpot Spot(M,At,R.Yaw(Degrees)+180);{const FSkin Wood0(M,ESurf::Wood);for(double A:{-1.,1.})for(double B:{-1.,1.})Rod(M,V(A*15,B*15,0),V(A*12,B*12,14),2,Panel,5);}
        const FSkin Cloth0(M,ESurf::Cloth);Soft(M,V(-1,0,24),{42,40,20},K,FRotator::ZeroRotator,6);Soft(M,V(-4,0,37),{34,32,8},Shade(K,1.08),FRotator::ZeroRotator,3.6);TArray<V,TInlineAllocator<10>> Q;for(int I=0;I<=8;++I){const double A=-1.9+I*3.8/8;Q.Add(V(FMath::Cos(A)*20-1,FMath::Sin(A)*21,44+7*FMath::Cos(A)));}Pipe(M,Q,6.4,Shade(K,1.03),7);for(int I=0;I<7;++I){const double A=-1.5+I*.5;Soft(M,V(FMath::Cos(A)*19-1,FMath::Sin(A)*20,34),{8,12,24},K,FRotator(0,FMath::RadiansToDegrees(A),0),3);}
        R.Seat(X,W,Degrees,41,EUse::Chair);
    }
    else {CafeChair(M,At,R.Yaw(Degrees)+180,K);R.Seat(X,W,Degrees,43.5,EUse::Chair);}
}
void WallBench(FRoom& R,bool OnBack,double A,double B,C K,C Cushion,C Base)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const P Q=R.Along(F,A,B);const double L=Q.Y-Q.X;const FRotator Turn(0,F.Yaw(),0);const int N=FMath::Max(1,FMath::RoundToInt(L/54));
    {const FSkin Body(M,ESurf::Wood,0,F.U);Soft(M,F.At((Q.X+Q.Y)*.5,17,17),V(L,30,34),Base,Turn,2);}const FSkin Cloth0(M,ESurf::Cloth);
    for(int I=0;I<N;++I)
    {
        const double A0=Q.X+L*I/N,A1=Q.X+L*(I+1)/N,Mid=(A0+A1)*.5;Soft(M,F.At(Mid,38,18),V(A1-A0-.8,34,9),K,Turn,3.6);Soft(M,F.At(Mid,62,5),V(A1-A0-.8,9,36),Shade(K,1.05),Turn,4);
        if((I+R.Kind)%2)Soft(M,F.At(Mid+(I%4==1?13:-13),53,13),V(20,8,20),Cushion,FRotator(I%4==1?9:-9,F.Yaw(),12),4);
        const V At=F.At(Mid,0,20);R.Seat(At.X,At.Y*R.Y,FMath::RadiansToDegrees(FMath::Atan2(F.N.Y*R.Y,F.N.X)),42,EUse::Bench);
    }
    if(OnBack)R.Mark(R.In1()-28,R.In1(),A,B);else R.Mark(A,B,R.Far()-28,R.Far());
}
void Hang(FRoom& R,bool OnBack,double A,double Z,double Out,C K)
{
    Batch& M=R.M();const FFace F=WallOf(R,OnBack);const double X=R.Along(F,A);const FSkin Metal0(M,ESurf::Plastic);Soft(M,F.At(X,Z-6,1.4),OnBack?V(2.8,6,18):V(6,2.8,18),K,FRotator::ZeroRotator,1.2);
    Pipe(M,{F.At(X,Z-12,2),F.At(X,Z-4,Out*.42),F.At(X,Z,Out*.8),F.At(X,Z,Out)},1.1,K,5);
}
void HangingPlant(Batch& M,V At,double Size,int Seed)
{
    const FSpot Spot(M,At,Seed*37%360,Size);{const FSkin Shell0(M,ESurf::Concrete);Lathe(M,V(0,0,-9),{{0,0,White},{6,0,White},{9.4,7,White},{9.6,10,White},{8.4,10,0x5d4a3c},{0,9,0x5d4a3c}},10);}
    for(int I=0;I<3;++I)Rod(M,Rad(I*2.09,8.8,0),V(0,0,24),.4,Panel,3);const FSkin Leaf0(M,ESurf::Leaf,.18);
    for(int I=0;I<11;++I){const double A=I*2.4,Drop=10+22*Noise(I,Seed,7);const C K=Vary(I%3?C(Leafy):C(0x8fc45e),I,1,Seed,.1);V Last=Rad(A,5,2);for(int J=1;J<=4;++J){const V Next=Rad(A+J*.16,5+J*3.6-J*J*.34,4-Drop*FMath::Square(J/4.));Soft(M,(Last+Next)*.5+V(0,0,.6),{6.4,5,1.6},K,FRotator(-(J-1)*17.,FMath::RadiansToDegrees(A),0),.6);Last=Next;}}
}
void Lantern(Batch& M,V At,double Size,C K)
{
    const FSpot Spot(M,At,0,Size);{const FSkin Shell0(M,ESurf::Plastic);Lathe(M,V::ZeroVector,{{12,0,K},{11.6,2,K},{8,9,K},{2.4,12.6,K},{2,16,Ink},{0,16.4,Ink}},14);}const FSkin Shine(M,ESurf::Glow);Lathe(M,V(0,0,-3.4),{{0,0,0xfff1cf},{4.4,.8,0xffe6b4},{5.4,4,0xffe6b4},{11.4,3.8,0xffdca0}},12);
}
void Curtain(FRoom& R,double XA,double XB,double W,double ZA,double ZB,C K)
{
    Batch& M=R.M();{const FSkin Wood0(M,ESurf::Wood);Rod(M,R.At(XA-4,W,ZB+1),R.At(XB+4,W,ZB+1),1.6,Panel,6);}const int N=FMath::Max(2,FMath::RoundToInt((XB-XA)/24));const FSkin Cloth0(M,ESurf::Cloth,.25);
    for(int I=0;I<N;++I){const double A=XA+(XB-XA)*I/N+.7,B=XA+(XB-XA)*(I+1)/N-.7;Flap(M,R.At(A,W,ZB),R.At(B,W,ZB),R.At(B,W,ZA),R.At(A,W,ZA),I%2?Shade(K,1.06):K,.02,.18);}
}
void PotIn(FRoom& R,double X,double W,double Size,C Pot,int Kind){PotPlant(R.M(),R.At(X,W),Size,Pot,Kind,R.Place.Id+int(W));R.Mark(X-9,X+9,W-9,W+9);}
void ExtraSeats(FRoom& R)
{
    // Five by five squares nobody uses, near the door but not in the way to it.
    constexpr int N=FYard::N;const auto& Q=R.Yard;double Least=1e9;P Best=P::ZeroVector;double Ground=0;
    for(int X=0;X+5<=N;++X)for(int J=0;J+5<=N;++J)
    {
        int Low=255,Top=0;bool Free=true;for(int A=0;A<5&&Free;++A)for(int B=0;B<5;++B){const int K=(X+A)*N+J+B;if(Q.Full[K]){Free=false;break;}Low=FMath::Min<int>(Low,Q.Floor[K]);Top=FMath::Max<int>(Top,Q.Floor[K]);}
        if(!Free||Top-Low>3)continue;const P Mid(-250+(X+2.5)*25,R.Y*(-250+(J+2.5)*25));double Away=1e9;
        for(const TArray<P>* Way:{&R.Line,&R.Out})for(int I=0;I+1<Way->Num();++I){const V S=FMath::ClosestPointOnSegment(V(Mid.X,Mid.Y,0),V((*Way)[I].X,(*Way)[I].Y,0),V((*Way)[I+1].X,(*Way)[I+1].Y,0));Away=FMath::Min(Away,(S-V(Mid.X,Mid.Y,0)).Size());}
        if(Away<78||Mid.X>R.X0-46)continue;const double Cost=FMath::Abs(Mid.X-(R.X0-110))+.4*FMath::Abs(Mid.Y);if(Cost<Least){Least=Cost;Best=Mid;Ground=Top;}
    }
    if(Least>1e8)return;Batch& M=R.M();const V At(Best.X,R.Y*Best.Y,Ground+.5);CafeTable(M,At,White,2);
    for(int I=0;I<3;++I){const double Deg=60+I*120;const V D=Rad(FMath::DegreesToRadians(R.Y*Deg),46);CafeChair(M,At+D,R.Y*Deg,I%2?R.Second:R.Main);R.Seats.Add({P(At.X+D.X,R.Y*(At.Y+D.Y)),Deg+180,44,EUse::Chair,Ground+.5});}
}
void WallLights(FRoom& R,C K)
{
    // Hooks in the two walls that stay, a slack wire and a bulb every hand or two.
    Batch& M=R.M();for(int Wall0=0;Wall0<2;++Wall0)
    {
        const bool OnBack=Wall0==0;const FFace F=WallOf(R,OnBack);const P Q=OnBack?R.Along(F,R.W0+R.Slope+22,R.Far()-6):R.Along(F,R.X0+R.Slope+22,R.In1()-6);const int N=FMath::Max(1,FMath::RoundToInt((Q.Y-Q.X)/66));const double Z=R.High-9;
        for(int I=0;I<N;++I)
        {
            const V A=F.At(FMath::Lerp(Q.X,Q.Y,double(I)/N),Z,5),B=F.At(FMath::Lerp(Q.X,Q.Y,double(I+1)/N),Z,5);{const FSkin Wire(M,ESurf::Plastic);Cord(M,A,B,9,.7,Ink,6);Rod(M,A-F.N*5,A,1,Ink,4);if(I==N-1)Rod(M,B-F.N*5,B,1,Ink,4);}
            for(int J=0;J<4;++J){const double T=(J+.5)/4;const V At=FMath::Lerp(A,B,T)-V(0,0,36*T*(1-T)+3.4);{const FSkin Cap0(M,ESurf::Plastic);Rod(M,At+V(0,0,1.4),At+V(0,0,3.6),1.1,Ink,5);}const FSkin Shine(M,ESurf::Glow);Ball(M,At,V(2.5,2.5,3),K,6,4);}
        }
    }
}
}
