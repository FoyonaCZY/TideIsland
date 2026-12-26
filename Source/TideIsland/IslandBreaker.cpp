#include "IslandBreaker.h"
#include "Async/ParallelFor.h"
#include "ProceduralMeshComponent.h"

namespace Tide::Clay
{
namespace
{
double Smooth(double A,double B,double X){return FMath::SmoothStep(0.,1.,FMath::Clamp((X-A)/(B-A),0.,1.));} // works in both directions
// The face at four moments of breaking, in heights of the wave: where the trough lies, how flat it runs out, the point that pulls it hollow, where the lip stands.
struct FShape {double Foot,Run,HollowX,HollowZ,LipX;};
FShape ShapeAt(double B)
{
    static constexpr FShape Keys[]={{2.45,1.15,1.05,1.0,0.},{1.75,1.05,.24,.52,0.},{1.50,1.10,-.20,.37,.03},{1.36,1.20,-.60,.30,.13}};static constexpr double Ats[]={0,.35,.6,1.};
    auto One=[](double X){X=FMath::Clamp(X,0.,1.);int I=0;while(I<2&&X>Ats[I+1])++I;const double T=(X-Ats[I])/(Ats[I+1]-Ats[I]);const auto &A=Keys[I],&C=Keys[I+1];return FShape{FMath::Lerp(A.Foot,C.Foot,T),FMath::Lerp(A.Run,C.Run,T),FMath::Lerp(A.HollowX,C.HollowX,T),FMath::Lerp(A.HollowZ,C.HollowZ,T),FMath::Lerp(A.LipX,C.LipX,T)};};
    const FShape A=One(B-.07),C=One(B),D=One(B+.07);             // no crease where one shape hands over to the next
    return {A.Foot*.25+C.Foot*.5+D.Foot*.25,A.Run*.25+C.Run*.5+D.Run*.25,A.HollowX*.25+C.HollowX*.5+D.HollowX*.25,A.HollowZ*.25+C.HollowZ*.5+D.HollowZ*.25,A.LipX*.25+C.LipX*.5+D.LipX*.25};
}
P Cubic(const P& A,const P& B,const P& C,const P& D,double T){const double U=1-T;return A*(U*U*U)+B*(3*U*U*T)+C*(3*U*T*T)+D*(T*T*T);}
const TArray<double>& Rows()
{
    static const TArray<double> All=[]{TArray<double> R={0,.22,.42,.60,.75,.88};for(int I=0;I<20;++I)R.Add(1+I/20.);for(int I=0;I<11;++I)R.Add(2+I/11.);for(int I=0;I<10;++I)R.Add(3+I/10.);for(int I=0;I<=12;++I)R.Add(4+I/12.);return R;}();
    return All;
}
const TArray<double>& Columns()
{
    // Close together around the surfer and the foam, wider and wider towards both ends.
    static const TArray<double> All=[]{TArray<double> Ahead,R;double L=0,Step=.27;while(L<47){Ahead.Add(L);L+=Step;if(L>8)Step*=1.09;}L=-.27;Step=.27;TArray<double> Behind;while(L>-29){Behind.Add(L);L-=Step;if(L<-9)Step*=1.10;}for(int I=Behind.Num()-1;I>=0;--I)R.Add(Behind[I]);R.Append(Ahead);return R;}();
    return All;
}
double Puff(double X,double Y,double Z){return FMath::Min(1.,2.3*FMath::Abs(FMath::PerlinNoise3D(V(X,Y,Z))));}          // round lumps with sharp valleys
}

FBreaker::FCut FBreaker::Cut(double L)const
{
    FCut C;const double X=Along+L,D=L-Foam;
    // ---- how high
    double H=Tall*Swell*FMath::Lerp(.40,1.,Grow)*(1+.030*FMath::Sin(X*.23)+.018*FMath::Sin(X*.53+1.3));
    double Lump=0,Rush=0;for(const auto& R:Ramps)Lump=FMath::Max(Lump,R.Much*FMath::SmoothStep(0.,1.,FMath::Clamp(1-FMath::Abs(L-(R.From+R.To)*.5)/((R.To-R.From)*.5+1.4),0.,1.)));
    for(const auto& R:Steeps)Rush=FMath::Max(Rush,R.Much*Smooth(R.From-2.5,R.From+1,L)*Smooth(R.To+2.5,R.To-1,L));
    H*=(1+.24*Lump+.10*Rush)*FMath::Lerp(1.,.13,Smooth(10.,44.,D));
    H=FMath::Max(H,.004);C.High=H;C.Wide=FMath::Lerp(H,Tall*FMath::Lerp(.75,1.,Grow),.55);
    // ---- how far it has come over
    double Lead=Foam,Hall=0;for(const auto& T:Tubes)if(T.Much>0){const double F=FMath::Lerp(Foam+.6,FMath::Max(Foam+.6,T.To+.9),T.Much);if(F>Lead){Lead=F;Hall=FMath::Clamp((Lead-Foam-.6)/2.5,0.,1.);}}
    const double A=L-Lead,Mouth=FMath::Lerp(1.,.85,Hall);        // inside a tube the lip stays high enough to look in
    double B=A<=0?FMath::Lerp(1.,Mouth,1-FMath::Exp(-FMath::Max(0.,D)/1.1)):(Mouth-.46)*FMath::Exp(-FMath::Square(A/2.3))+.46*FMath::Exp(-A/11.);
    B=FMath::Max(B,Rush*.52);B=FMath::Max(B,Lump*.40);
    C.Break=FMath::Lerp(FMath::Min(B,.30)*Grow,B,Breaks)*FMath::SmoothStep(0.,.75,Swell);
    C.White=Smooth(-.1,-2.5,D)*Breaks;
    C.Crest=FMath::Max(Smooth(.34,.58,C.Break),Lump*.9)*Smooth(.0,.5,Grow);
    const auto S=ShapeAt(C.Break);const P K(C.Wide,H);
    C.Foot=P(S.Foot,0)*K;C.Low=P(S.Foot-S.Run,0)*K;C.Up=P(S.HollowX,S.HollowZ)*K;C.Lip=P(S.LipX,1)*K;
    // ---- what falls: a throw forwards that comes down at the foot
    const double F=FMath::Clamp((C.Break-.52)/.48,0.,1.);
    const double Tongue=1+.34*FMath::PerlinNoise1D(float(X*.47+3.3))+.30*FMath::PerlinNoise1D(float(X*1.21+Time*.25));                       // no two arms of water throw the same way
    C.Throw=P(FMath::Lerp(.30,.64,F)*FMath::Lerp(1.,Tongue,.45),FMath::Lerp(.40,.34,F))*K;C.Fly=1.80*FMath::Pow(F,.85)*FMath::Lerp(1.,Tongue,FMath::Min(1.,F*1.6));C.Thick=H*(.030+.085*FMath::Min(1.,F*2.2));
    if(F<=0)C.Thick*=Smooth(.18,.52,C.Break);
    C.Back1=P(S.LipX-.62,.965)*K;C.Back2=P(-1.75,.04)*K;C.End=P(-3.3,0)*K;
    return C;
}
P FBreaker::FCut::Face(double Q)const
{
    // The rules count the way up in equal steps.
    constexpr int N=14;double Far[N+1];P Last=Foot;Far[0]=0;for(int I=1;I<=N;++I){const P A=Cubic(Foot,Low,Up,Lip,double(I)/N);Far[I]=Far[I-1]+P::Distance(A,Last);Last=A;}
    const double Goal=FMath::Clamp(Q,0.,1.)*Far[N];int I=0;while(I<N-1&&Far[I+1]<Goal)++I;
    return Cubic(Foot,Low,Up,Lip,(I+(Goal-Far[I])/FMath::Max(1e-6,Far[I+1]-Far[I]))/N);
}
P FBreaker::FCut::At(double U)const
{
    P Q;
    if(U<1)Q=FMath::Lerp(P(Front,0),Foot,U);
    else if(U<=2)Q=Cubic(Foot,Low,Up,Lip,U-1);
    else if(U<4)
    {
        const double T=U<3?U-2:4-U,S=T*Fly;Q=Lip+Throw*S-P(0,High*.5*S*S);
        if(U>=3){const P Way=(Throw-P(0,High*S)).GetSafeNormal();Q+=P(-Way.Y,Way.X)*Thick*(1.-.86*FMath::Pow(T,1.4));}
        Q.Y=FMath::Max(Q.Y,.015*High);
    }
    else {const P Way=Throw.GetSafeNormal();const P From=Lip+P(-Way.Y,Way.X)*Thick;Q=Cubic(From,Back1,Back2,End,U-4);}
    if(White<=0)return Q;
    // White water: a steep, round front that rolls, and a long slope behind it.
    const double M=High*.66,Toe=Wide*1.42;P W;
    if(U<1)W=FMath::Lerp(P(Front,0),P(Toe,0),U);
    else if(U<4){const double A=(U-1)/3*PI*.5;W=P(Toe*FMath::Pow(FMath::Cos(A),.72),M*FMath::Pow(FMath::Max(0.,FMath::Sin(A)),.62));}
    else {const double T=U-4;W=P(-3.3*Wide*T,M*(1-T)*(1-T)*(1+2*T));}
    return FMath::Lerp(Q,W,White);
}
V FBreaker::Face(double L,double High,V* Out,V* Up)const
{
    auto Point=[&](double L0,double Q){const P A=Cut(L0).Face(Q);return V(L0,A.X,A.Y);};
    const V At=Point(L,High);
    if(Out||Up)
    {
        const double E=.04,Q0=FMath::Clamp(High-E,0.,1.-2*E);const V Rise=Point(L,Q0+2*E)-Point(L,Q0),Run=Point(L+.12,High)-Point(L-.12,High);
        if(Out)*Out=V::CrossProduct(Rise,Run).GetSafeNormal();if(Up)*Up=Rise.GetSafeNormal();
    }
    return At;
}
double FBreaker::Water(double L,double T,V* Out)const
{
    auto Top=[&](double L0,double T0)
    {
        const FCut C=Cut(L0);double High=0;P Last=C.At(0);for(double U:Rows()){const P Q=C.At(U);if((Q.X-T0)*(Last.X-T0)<=0&&FMath::Abs(Q.X-Last.X)>1e-6)High=FMath::Max(High,FMath::Lerp(Last.Y,Q.Y,(T0-Last.X)/(Q.X-Last.X)));Last=Q;}
        return High;
    };
    if(Out)*Out=V(Top(L-.3,T)-Top(L+.3,T),Top(L,T-.3)-Top(L,T+.3),.6).GetSafeNormal();
    return Top(L,T);
}
void FBreaker::Draw(UProceduralMeshComponent* Target,UMaterialInterface* Paint)const
{
    const auto &Us=Rows(),&Ls=Columns();const int R=Us.Num(),N=Ls.Num();
    static Batch M;static TArray<P> Info,Part;static double Wound=0;      // kept from frame to frame, nothing is allocated twice
    M.Pos.SetNumUninitialized(R*N);M.Nrm.SetNumUninitialized(R*N);M.UV.SetNumUninitialized(R*N);M.Col.SetNumUninitialized(R*N);Info.SetNumUninitialized(R*N);Part.SetNumUninitialized(R*N);
    if(Wound!=Side||M.Ind.Num()!=(R-1)*(N-1)*6)
    {
        Wound=Side;M.Ind.Reset();for(int I=0;I+1<N;++I)for(int J=0;J+1<R;++J){const int A=I*R+J,B=A+R;if(Side<0){M.TriangleIndex(A,A+1,B+1);M.TriangleIndex(A,B+1,B);}else{M.TriangleIndex(A,B+1,A+1);M.TriangleIndex(A,B,B+1);}}
    }
    // Every column by itself: the profile, then the lumps that stand out from it.
    ParallelFor(N,[&](int I)
    {
        const double L=Ls[I],X=Along+L,Fade=Smooth(47.,34.,L)*Smooth(-29.,-20.,L);const FCut C=Cut(L);TArray<P,TInlineAllocator<64>> Q;TArray<double,TInlineAllocator<64>> Way;Q.SetNumUninitialized(R);Way.SetNumUninitialized(R);
        for(int J=0;J<R;++J)
        {
            const double U=Us[J];P A=C.At(U);
            if(const double Tip=U>=2&&U<4&&C.Fly>.05?1-FMath::Abs(U-3):0;Tip>0)                       // a lip that is not cut with a ruler
            {
                const double Tear=Tip*Tip*(1-C.White)*C.High;A+=P(.10,.05)*Tear*FMath::PerlinNoise2D(P(X*1.15,Time*.9))+P(.05,-.03)*Tear*FMath::PerlinNoise2D(P(X*3.1,Time*1.7));
            }
            Q[J]=A;Way[J]=J&&Us[J]>1?Way[J-1]+P::Distance(A,Q[J-1]):0;
        }
        for(int J=0;J<R;++J)
        {
            const double U=Us[J];const int K=I*R+J;P A=Q[J];if(U<1)Way[J]=C.Foot.X-A.X;
            if(C.White>0&&U>.75)
            {
                const P D=(Q[FMath::Min(R-1,J+1)]-Q[FMath::Max(0,J-1)]).GetSafeNormal();const double Roll=Time*1.5,G=C.High*C.White*Smooth(.75,1.25,U)*Smooth(5.,4.2,U);
                A+=P(D.Y,-D.X)*G*(.15*Puff(X*.62,Way[J]*.62+Roll*.8,Time*.4)+.09*Puff(X*1.21+7,Way[J]*1.21+Roll*1.3,Time*.7)-.06);A.Y=FMath::Max(A.Y,0.);
            }
            M.Pos[K]=V(L,A.X,A.Y);
            // What the paint has to know: foam, thin water that lets light through, depth of the hollow, how much is left at the rim of the sheet.
            const double Tip=U>=2&&U<4?1-FMath::Abs(U-3):0,Up=FMath::Clamp(A.Y/FMath::Max(.2,C.High),0.,1.1);
            double White0=C.White*Smooth(.55,1.1,U),Torn=1;
            if(Above>0)
            {
                const double Back=FMath::Max(0.,Foam-L),Lump=FMath::PerlinNoise2D(P(X*.42,Way[J]*.55+3))+.5*FMath::PerlinNoise2D(P(X*1.1+9,Way[J]*1.3));White0*=1-Above*.93*FMath::Max(Smooth(1.5,11.,Back+4.5*Lump),Smooth(4.12,4.55,U+.22*Lump));
                Torn=FMath::Lerp(1.,Smooth(4.95,4.25,U)*Smooth(24.,7.,Back+4*Lump),Above);
            }
            const double Thin=(U<1?0:U<2?FMath::Pow(Up,1.5)*Smooth(.02,.35,C.Break):U<4?1.:Smooth(4.5,4.,U))*FMath::Min(1.,C.High/1.1);
            const double Deep=U>=1&&U<3?Smooth(.55,.95,C.Break)*(1-C.White)*(U<2?Smooth(1.05,1.5,U):1.):0,Rim=Fade*Smooth(0.,.62,U)*Smooth(5.,4.70,U)*Shown*Torn;
            M.Col[K]=FColor(uint8(FMath::Clamp(White0,0.,1.)*255),uint8(FMath::Clamp(Thin,0.,1.)*255),uint8(FMath::Clamp(Deep,0.,1.)*255),uint8(Rim*255));
            M.UV[K]=P(X,Way[J]);Info[K]=P(L-Foam,C.Break);Part[K]=P(Tip*(1-C.White),C.Crest*Smooth(1.66,2.,U)*Smooth(4.45,4.,U));
        }
    });
    // Normals: across the profile from its own curve, along the crest from the neighbours.
    ParallelFor(N,[&](int I)
    {
        const int A=FMath::Max(0,I-1),B=FMath::Min(N-1,I+1);
        for(int J=0;J<R;++J)
        {
            const int K=I*R+J;int J0=FMath::Max(0,J-1),J1=FMath::Min(R-1,J+1);V Rise=M.Pos[I*R+J1]-M.Pos[I*R+J0];
            while(Rise.SizeSquared()<2e-4&&(J0>0||J1<R-1)){J0=FMath::Max(0,J0-1);J1=FMath::Min(R-1,J1+1);Rise=M.Pos[I*R+J1]-M.Pos[I*R+J0];} // nothing is thrown here: the rows of the lip lie on one point
            const V Flat=V(0,Rise.Z,-Rise.Y).GetSafeNormal(1e-9,V::UpVector),Run=(M.Pos[B*R+J]-M.Pos[A*R+J])/FMath::Max(1e-3,Ls[B]-Ls[A]);                          // rows run from the front to the back
            M.Nrm[K]=(Flat-V(V::DotProduct(Run,Flat),0,0)).GetSafeNormal(1e-9,Flat);
        }
    });
    for(int K=0;K<R*N;++K){const V O=M.Nrm[K];M.Pos[K]=Local(M.Pos[K]);M.Nrm[K]=V(O.Y,O.X*Side,O.Z);}
    static const TArray<P> None;static const TArray<FProcMeshTangent> Bare;const auto* Old=Target->GetProcMeshSection(0);
    if(Old&&Old->ProcVertexBuffer.Num()==R*N&&Old->ProcIndexBuffer.Num()==M.Ind.Num()&&int32(Old->ProcIndexBuffer[1])==M.Ind[1])Target->UpdateMeshSection(0,M.Pos,M.Nrm,M.UV,Info,Part,None,M.Col,Bare);
    else Target->CreateMeshSection(0,M.Pos,M.Ind,M.Nrm,M.UV,Info,Part,None,M.Col,Bare,false);
    Target->SetMaterial(0,Paint);
}
}
