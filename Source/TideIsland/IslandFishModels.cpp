#include "IslandFishModels.h"
#include "IslandBuildKit.h"
#include "IslandFishing.h"

namespace Tide::Clay
{
namespace
{
using Kit::FKnot;
// Something that moves by itself: a fin, a leg, an arm.
struct FFishLimb {V Root=V::ZeroVector,Axis=V::UpVector;double Swing=.3,Lag=0,Phase=0,Rate=1;};
struct FFishMold
{
    Batch M;TArray<uint8> Limb;TArray<float> Share;TArray<FFishLimb> Limbs;
    double Stiff=.26,Swing=.60,Turns=.62;   // front part that stays straight, radians at the tail, waves on the body
    bool Level=false,Ready=false;           // Level: swings up and down
    FBox Bulk=FBox(ForceInit);
};
struct FStation {double X,Up,Down,Wide,Lift=0,Shift=0;};
double FishHermite(double A,double B,double D,double E,double T,double First,double Last)
{
    auto Slope=[](double P0,double P1,double P2){const double L=P1-P0,R=P2-P1;return L*R<=0?0.:FMath::Clamp((P2-P0)*.5,-3*FMath::Min(FMath::Abs(L),FMath::Abs(R)),3*FMath::Min(FMath::Abs(L),FMath::Abs(R)));};
    const double M1=First>-9?First*(D-B):Slope(A,B,D),M2=Last>-9?Last*(D-B):Slope(B,D,E),T2=T*T,T3=T2*T;
    return (2*T3-3*T2+1)*B+(T3-2*T2+T)*M1+(3*T2-2*T3)*D+(T3-T2)*M2;
}
struct FFishShaper
{
    FFishMold& F;Batch& M;const bool Fine;TArray<FStation> S;C Back=0,Side=0,Belly=0,Web=0,Rim=0;
    FFishShaper(FFishMold& Mold,bool bFine):F(Mold),M(Mold.M),Fine(bFine){}
    // ---- the skin of the body: U from nose to tail, A round it, 0 is the back, PI/2 the left side
    FStation Mid(double U)const
    {
        const int N=S.Num();const double Q=FMath::Clamp(U,0.,1.)*(N-1);const int I=FMath::Min(int(Q),N-2);const double T=Q-I;
        const auto& A=S[FMath::Max(0,I-1)];const auto& B=S[I];const auto& D=S[I+1];const auto& E=S[FMath::Min(N-1,I+2)];
        const double F0=I==0?2.2:-99,L0=I==N-2?1.:-99;
        return {FishHermite(A.X,B.X,D.X,E.X,T,I==0?.15:-99,L0),FMath::Max(0.,FishHermite(A.Up,B.Up,D.Up,E.Up,T,F0,L0)),FMath::Max(0.,FishHermite(A.Down,B.Down,D.Down,E.Down,T,F0,L0)),
            FMath::Max(0.,FishHermite(A.Wide,B.Wide,D.Wide,E.Wide,T,F0,L0)),FMath::Lerp(B.Lift,D.Lift,T),FMath::Lerp(B.Shift,D.Shift,T)};
    }
    double U(double X)const{double A=0,B=1;for(int I=0;I<18;++I){const double T=(A+B)*.5;(Mid(T).X>X?A:B)=T;}return (A+B)*.5;}
    V Raw(double Un,double A)const{const auto Q=Mid(Un);const double Z=FMath::Cos(A);return V(Q.X,Q.Shift+Q.Wide*FMath::Sin(A),Q.Lift+(Z>0?Q.Up:Q.Down)*Z);}
    V Norm(double Un,double A)const
    {
        const double E=.004;const V N=V::CrossProduct(Raw(Un-E,A)-Raw(Un+E,A),Raw(Un,A+.03)-Raw(Un,A-.03)).GetSafeNormal();
        if(N.IsNearlyZero())return V(Un<.5?1:-1,0,0);
        const auto Q=Mid(Un);return V::DotProduct(N,Raw(Un,A)-V(Q.X,Q.Shift,Q.Lift))<0?-N:N;
    }
    V On(double X,double A,double Out=0)const{const double Q=U(X);return Raw(Q,A)+Norm(Q,A)*Out;}
    void Face(int A,int B,int D)
    {
        const V N=V::CrossProduct(M.Pos[B]-M.Pos[A],M.Pos[D]-M.Pos[A]);
        if(V::DotProduct(N,M.Nrm[A]+M.Nrm[B]+M.Nrm[D])<0)M.TriangleIndex(A,D,B);else M.TriangleIndex(A,B,D);
    }
    void Skin(int Rings,int Segments,TFunctionRef<C(double X,double A,const V& P)> Paint)
    {
        const int NR=Fine?Rings:FMath::Max(9,Rings/2),NS=Fine?Segments:FMath::Max(8,Segments*3/5),Base=M.Pos.Num();
        for(int I=0;I<=NR;++I)for(int J=0;J<NS;++J)
        {
            const double Q=double(I)/NR,A=J*2*PI/NS;const V P=Raw(Q,A);
            M.Vertex(P,Norm(Q,A),Paint(P.X,A>PI?2*PI-A:A,P));
        }
        for(int I=0;I<NR;++I)for(int J=0;J<NS;++J)
        {
            const int K=(J+1)%NS,A=Base+I*NS+J,B=Base+I*NS+K,D=A+NS,E=B+NS;Face(A,D,E);Face(A,E,B);
        }
    }
    // Dark back, bright flank, pale belly.
    void Body(int Rings=30,int Segments=20,double Edge=.36,double Soft=.16)
    {
        Skin(Rings,Segments,[&](double X,double A,const V& P)
        {
            const double T=.5-.5*FMath::Cos(A);
            const C K=T<Edge?Mix(Back,Side,FMath::SmoothStep(Edge-Soft,Edge+Soft*.4,T)):Mix(Side,Belly,FMath::SmoothStep(Edge,Edge+.42,T));
            return Shade(K,.98+.05*Noise(int(X*1.3),int(A*7),3));
        });
    }
    // ---- drawn on the skin
    void Dab(double X,double A,double RX,double RA,C K,double Turn=0,double Out=.24)
    {
        const double Q=U(X);const auto W=Mid(Q);const double R=FMath::Max(1.2,FMath::Lerp(W.Wide,FMath::Max(W.Up,W.Down),FMath::Square(FMath::Sin(A))));
        const int N=Fine?FMath::Max(RX,RA)>2.4?12:8:6;const V Up=Norm(Q,A);const int I=M.Vertex(Raw(Q,A)+Up*(Out+.12),Up,K);
        for(int J=0;J<N;++J)
        {
            const double T=J*2*PI/N,DX=RX*FMath::Cos(T),DA=RA*FMath::Sin(T),Xx=DX*FMath::Cos(Turn)-DA*FMath::Sin(Turn),Aa=DX*FMath::Sin(Turn)+DA*FMath::Cos(Turn);
            const double Qq=U(FMath::Clamp(X+Xx,S.Last().X,S[0].X));const V Nn=Norm(Qq,A+Aa/R);M.Vertex(Raw(Qq,A+Aa/R)+Nn*Out,Nn,K);
        }
        for(int J=0;J<N;++J)Face(I,I+1+J,I+1+(J+1)%N);
    }
    void Dabs(double X,double A,double RX,double RA,C K,double Turn=0){Dab(X,A,RX,RA,K,Turn);Dab(X,-A,RX,RA,K,-Turn);}
    void Line(std::initializer_list<P> Path,double Wide,C K,double Out=.26,bool Both=true) // points are (X,A)
    {
        const P* T=Path.begin();const int N=int(Path.size()),Steps=Fine?4:2;
        for(int Hand0=0;Hand0<(Both?2:1);++Hand0)
        {
            TArray<V> At,Up;
            for(int I=0;I+1<N;++I)for(int J=0;J<(I+2==N?Steps+1:Steps);++J)
            {
                const double Q=double(J)/Steps;const P A=T[FMath::Max(0,I-1)],B=T[I],D=T[I+1],E=T[FMath::Min(N-1,I+2)];
                const P R=.5*((2*B)+(D-A)*Q+(2*A-5*B+4*D-E)*Q*Q+(3*B-A-3*D+E)*Q*Q*Q);const double Un=U(R.X),An=Hand0?-R.Y:R.Y;
                Up.Add(Norm(Un,An));At.Add(Raw(Un,An)+Up.Last()*Out);
            }
            const int Base=M.Pos.Num();
            for(int I=0;I<At.Num();++I)
            {
                const V Along=(At[FMath::Min(I+1,At.Num()-1)]-At[FMath::Max(0,I-1)]).GetSafeNormal(),Across=V::CrossProduct(Up[I],Along)*Wide*.5*(I==0||I+1==At.Num()?.35:1.);
                M.Vertex(At[I]+Across,Up[I],K);M.Vertex(At[I]-Across,Up[I],K);
            }
            for(int I=0;I+1<At.Num();++I){const int A=Base+I*2;Face(A,A+1,A+3);Face(A,A+3,A+2);}
        }
    }
    void Gill(double X,double A0=.62,double A1=2.35,double Bow=3.4,double Wide=.7){const double Mid0=(A0+A1)*.5;Line({P(X,A0),P(X-Bow*.8,FMath::Lerp(A0,Mid0,.55)),P(X-Bow,Mid0+.1),P(X-Bow*.5,FMath::Lerp(Mid0,A1,.6)),P(X+Bow*.6,A1)},Wide,Shade(Mix(Back,Side,.4),.86));}
    void Mouth(double X0,double X1,double A0,double A1,double Wide=.8,C K=0x5a3f3c){Line({P(X0,A0),P(FMath::Lerp(X0,X1,.5),FMath::Lerp(A0,A1,.42)),P(X1,A1)},Wide,K);}
    void Eyes(double X,double A,double R,C Iris=0xfffaf0,bool Both=true)
    {
        for(int Hand0=0;Hand0<(Both?2:1);++Hand0)
        {
            const double An=Hand0?-A:A,Q=U(X);const V N=Norm(Q,An),At=Raw(Q,An),Ahead=(V::ForwardVector-N*N.X).GetSafeNormal(),Up=(V::UpVector-N*N.Z).GetSafeNormal();
            {Kit::FSpot Spot(M,At+N*R*.10,FRotationMatrix::MakeFromYZ(N,V::UpVector).Rotator());Kit::Ball(M,V::ZeroVector,V(R,R*.55,R),Iris,Fine?12:7,Fine?6:4);Kit::Ball(M,V(0,R*.30,0),V(R*.70,R*.36,R*.70),0x161b20,Fine?10:6,Fine?5:3);}
            if(Fine)Kit::Ball(M,At+N*R*.72+Up*R*.30+Ahead*R*.26,V(R*.20),0xffffff,6,4);
        }
    }
    // ---- fins: a root line and a tip line, thick at the root
    void Web2(TArrayView<const V> Root,TArrayView<const V> Tip,V Out,double Thick,C K0,C K1,int Rows=2,double Rays=.10)
    {
        const int N=Root.Num();if(!Fine)Rows=1;
        for(int Hand0:{1,-1})
        {
            const int Base=M.Pos.Num();
            for(int I=0;I<N;++I)for(int R=0;R<=Rows;++R)
            {
                const double T=double(R)/Rows;const V At=FMath::Lerp(Root[I],Tip[I],T);
                M.Vertex(At+Out*Hand0*Thick*.5*(1.-.86*T),(Out*Hand0+(Tip[I]-Root[I]).GetSafeNormal()*.22*T).GetSafeNormal(),Shade(Mix(K0,K1,T),I%2?1.-Rays:1.));
            }
            for(int I=0;I+1<N;++I)for(int R=0;R<Rows;++R){const int A=Base+I*(Rows+1)+R,B=A+1,D=A+Rows+1,E=D+1;Face(A,B,E);Face(A,E,D);}
        }
    }
    // On the back or under the belly. High(T) runs from the front of the fin to its end.
    void Crest(bool Top,double X0,double X1,TFunctionRef<double(double)> High,double Sweep,int Columns,double Spikes=0,double Thick=1.5,C K0=0,C K1=0)
    {
        TArray<V> Root,Tip;if(!Fine&&Columns>6)Columns=6;const double A=Top?0:PI;
        for(int I=0;I<Columns;++I)
        {
            const double T=double(I)/(Columns-1),X=FMath::Lerp(X0,X1,T),H=High(T)*(Spikes>0&&I%2?1.-Spikes:1.);
            Root.Add(On(X,A,-.7));Tip.Add(On(X,A)+V(-Sweep*H,0,Top?H:-H));
        }
        Web2(Root,Tip,V::RightVector,Thick,K0?K0:Web,K1?K1:Rim);
    }
    void Crest(bool Top,double X0,double X1,double High,double Sweep,int Columns,double Spikes=0){Crest(Top,X0,X1,[&](double T){return High*(1.-.52*T*T)*(T<.12?.72:1.);},Sweep,Columns,Spikes);}
    void Fork(double X,double Half,double TipX,double TipZ,double NotchX,double Lower=1,int Columns=11,double Bow=1.5,C K0=0,C K1=0)
    {
        TArray<V> Root,Tip;if(!Fine)Columns=7;
        for(int I=0;I<Columns;++I)
        {
            const double T=1.-2.*I/(Columns-1),A=FMath::Abs(T);
            Root.Add(V(X+1.5,0,T*Half));Tip.Add(V(FMath::Lerp(NotchX,TipX,FMath::Pow(A,Bow)),0,FMath::Sign(T)*TipZ*FMath::Pow(A,.92)*(T<0?Lower:1.)));
        }
        Web2(Root,Tip,V::RightVector,2.2,K0?K0:Web,K1?K1:Rim);
    }
    // A pair at the sides: Along is where the left one points, Across the line of its root.
    void Pair(double X,double A,V Along,V Across,double Long,double Root0,double Wide,double Swing=.35,double Rate=1,C K0=0,C K1=0,double Phase=0)
    {
        const int Columns=Fine?7:4;
        for(int Hand0:{1,-1})
        {
            auto Flip=[&](V Q){Q.Y*=Hand0;return Q;};
            const V At=On(X,A*Hand0,-.5),Dir=Flip(Along.GetSafeNormal()),Line0=Flip(Across.GetSafeNormal()),Out=V::CrossProduct(Dir,Line0).GetSafeNormal();TArray<V> Root,Tip;
            for(int I=0;I<Columns;++I){const double T=2.*I/(Columns-1)-1.;Root.Add(At+Line0*T*Root0*.5);Tip.Add(At+Dir*Long*(1.-.24*T*T-.10*T)+Line0*T*Wide*.5);}
            const int From=M.Pos.Num();Web2(Root,Tip,Out,1.1,K0?K0:Web,K1?K1:Rim);
            Limb(From,{At,Line0,Swing*Hand0,.5,Phase,Rate},[&](const V& Q){return V::DotProduct(Q-At,Dir)/Long;});
        }
    }
    void Finlets(double X0,double X1,int N,double Size,C K)
    {
        for(int I=0;I<N;++I)for(int Top=0;Top<2;++Top){const double X=FMath::Lerp(X0,X1,double(I)/(N-1));const V R[2]={On(X+Size*.6,Top?0:PI,-.3),On(X-Size*.4,Top?0:PI,-.3)},T[2]={R[0]+V(-Size,0,Top?Size*.8:-Size*.8),R[1]+V(-Size*.8,0,Top?Size*.5:-Size*.5)};Web2(MakeArrayView(R,2),MakeArrayView(T,2),V::RightVector,.9,K,K,1,0);}
    }
    void Limb(int From,const FFishLimb& Move,TFunctionRef<double(const V&)> Share)
    {
        const int Id=F.Limbs.Add(Move)+1;const int N=M.Pos.Num();F.Limb.SetNumZeroed(N);F.Share.SetNumZeroed(N);
        for(int I=From;I<N;++I){F.Limb[I]=uint8(Id);F.Share[I]=float(FMath::Clamp(Share(M.Pos[I]),0.,1.));}
    }
    // An arm, a leg, a feeler: a worm that hangs on its first knot.
    void Arm(std::initializer_list<FKnot> Knots,V Axis,double Swing,double Lag=0,double Phase=0,double Rate=1,int Between=2,int Seg=7)
    {
        const int From=M.Pos.Num();const auto Path=Kit::Curve(Knots,Fine?Between:FMath::Min(Between,1));const V Root=Path[0].At;Kit::Worm(M,Path,Fine?Seg:5);
        double Long=1;for(const auto& Q:Path)Long=FMath::Max(Long,(Q.At-Root).Size());
        Limb(From,{Root,Axis.GetSafeNormal(),Swing,Lag,Phase,Rate},[&](const V& Q){return (Q-Root).Size()/Long;});
    }
};

void ShapeFish(FFishShaper& H,int Id)
{
    const auto& Info=FishInfo(Id);auto& M=H.M;auto& F=H.F;const bool Fine=H.Fine;
    H.Back=Info.Back;H.Belly=Info.Belly;H.Side=Mix(Info.Back,Info.Belly,.62);H.Web=Mix(Info.Back,Info.Belly,.30);H.Rim=Mix(Info.Back,Info.Belly,.12);
    M.Surf=ESurf::Plastic;
    auto Slim=[&](double K,double W=1){for(auto& Q:H.S){Q.Up*=K;Q.Down*=K;Q.Wide*=K*W;}};
    switch(Id)
    {
    case 0: // mullet: blunt torpedo, broad head, fine stripes
        H.S={{50,0,0,0},{49,2.8,2.4,3.6},{46,5.2,4.8,6.2},{39,7.6,7.4,8},{28,9.8,10,8.8},{13,11.2,11.8,8.6},{-2,10.6,11.4,7.6},{-16,8.2,8.8,5.4},{-27,5.4,5.6,3.2},{-37,4.2,4.2,1.6}};
        H.Side=0xc4d0d2;H.Body();
        for(double A:{.62,.88,1.14,1.40,1.66})H.Line({P(27,A),P(8,A),P(-14,A),P(-33,A)},.75,Mix(H.Back,H.Side,.42));
        H.Eyes(40.5,1.22,3.1);H.Gill(31);H.Mouth(49.3,45.6,1.75,1.72);
        H.Crest(true,9,-3,10.5,.42,7,.34);H.Crest(true,-13,-21,8.5,.55,5);H.Crest(false,-13,-21,8,.55,5);
        H.Pair(27,1.36,V(-.88,.46,.10),V(.10,0,1),14,3.4,7.5,.4);H.Pair(10,2.55,V(-.8,.28,-.5),V(1,0,0),10,3.4,6.4,.2);
        H.Fork(-36.5,4,-50,14,-42.5);break;
    case 1:case 18: // mackerel and its big cousin
    {
        const bool Big=Id==18;
        H.S={{50,0,0,0},{48.4,1.8,1.9,1.7},{43,4.4,4.6,3.8},{33,7,7.4,5.8},{17,8.8,9.6,6.8},{1,8.6,9.4,6.4},{-14,6.4,7,4.6},{-26,3.6,3.7,2.5},{-34,1.8,1.8,1.4},{-39,1.5,1.5,1.1}};
        if(Big)Slim(.92);
        H.Side=0xcfdcde;H.Body(32,20,.38,.10);
        if(!Big)for(int I=0;I<(Fine?13:7);++I)
        {
            const double X=33-I*(Fine?5.1:10.);H.Line({P(X,.12),P(X-2.4,.42),P(X+.9,.72),P(X-1.7,1.02),P(X-.6,1.20)},1.7*(1-.35*I/13.),Shade(H.Back,.52));
        }
        else for(int R=0;R<3;++R)for(int I=0;I<(Fine?12:6);++I)H.Dabs(30-I*(Fine?5.2:10.4)-R*1.9,1.02+R*.30,1.35-I*.05,1.25-I*.05,Shade(H.Back,.66));
        H.Eyes(41,1.28,Big?2.5:3.1,0xfff2cf);H.Gill(32);H.Mouth(49.6,Big?41:44,1.68,Big?1.98:1.88,.7);
        H.Crest(true,18,3,Big?7.5:9,.5,Big?11:8,.28);H.Crest(true,-9,-17,Big?9:6.5,.9,5);H.Crest(false,-9,-17,Big?9:6.5,.9,5);
        H.Finlets(-19.5,-35.5,Fine?6:3,2.6,H.Rim);
        H.Pair(30,1.42,V(-.9,.42,.05),V(.1,0,1),10.5,3,5,.4);H.Pair(18,2.6,V(-.85,.2,-.5),V(1,0,0),7,2.6,4,.2);
        H.Fork(-38,1.7,-50,Big?18:14,-41.4,1,13,1.9);F.Turns=.7;break;
    }
    case 2: // sardine: slim, a row of dots
        H.S={{50,0,0,0},{48.6,2,2.3,1.8},{44,4.6,5.4,3.8},{34,7.4,8.6,5.4},{18,8.8,10.6,6},{2,8.4,10.2,5.6},{-13,6.4,7.6,4},{-25,4,4.4,2.4},{-36,2.6,2.6,1.2}};
        H.Side=0xd6e2e6;H.Body(28,18,.34,.09);
        for(int I=0;I<(Fine?8:5);++I)H.Dabs(27-I*(Fine?6.6:10.4),1.20,1.75-I*.10,1.7-I*.10,Shade(H.Back,.58));
        H.Eyes(41,1.34,4,0xfff5dc);H.Gill(31.5);H.Mouth(49.6,44.4,1.45,1.95);
        H.Crest(true,6,-7,9.5,.4,6);H.Crest(false,-17,-29,4.5,.4,5);
        H.Pair(29,2.1,V(-.9,.38,-.2),V(.2,0,1),11,2.8,5,.4);H.Pair(-1,2.75,V(-.85,.2,-.4),V(1,0,0),6.5,2.4,4,.2);
        H.Fork(-35.5,2.6,-50,14,-40.5);break;
    case 3: // sea catfish: flat broad head and whiskers
        H.S={{50,0,0,0},{49,2.8,2.4,6},{45,5.6,4.2,9.8},{38,8,6.2,11},{28,9.8,8.2,10.2},{14,9.4,9.4,8.4},{0,8,8.4,6.4},{-14,6.2,6.4,4.6},{-28,4.2,4.2,2.7},{-37,3.3,3.3,1.5}};
        H.Body(30,20,.42,.16);H.Eyes(41,.98,2.6,0xf2e3b4);H.Gill(28,.7,2.3);H.Line({P(48.6,1.42),P(45.8,1.36),P(41.5,1.62)},1.1,0x4a3432);
        H.Crest(true,17,9,14,.45,5,.30);H.Crest(true,-17,-25,5,.8,4);H.Crest(false,-8,-22,8,.5,6);
        H.Pair(27,1.95,V(-.72,.68,-.10),V(.75,.1,.35),13,3.4,8,.35);H.Pair(-2,2.6,V(-.85,.3,-.4),V(1,0,0),8,3,6,.2);
        for(int Hd:{1,-1})
        {
            H.Arm({{V(46.5,Hd*8.6,1),1.15,H.Back},{V(50,Hd*17,4),.95,H.Back},{V(45,Hd*26,2),.7,H.Back},{V(36,Hd*31,-3),.35,H.Side}},V::UpVector,.28*Hd,1.1,Hd*.4,.7,3,6);
            H.Arm({{V(46,Hd*5.5,-3.5),.9,H.Side},{V(47,Hd*9.5,-10),.7,H.Side},{V(42,Hd*11,-15),.35,H.Side}},V::ForwardVector,.3*Hd,.9,Hd*1.1,.8,2,6);
            H.Arm({{V(43,Hd*3,-5),.8,H.Side},{V(43,Hd*4.5,-11),.6,H.Side},{V(38,Hd*5,-15.5),.3,H.Side}},V::ForwardVector,.3*Hd,.9,Hd*2.1,.8,2,6);
        }
        H.Fork(-36.5,3.3,-50,14,-42.5);F.Swing=.7;break;
    case 4: // filefish: a tall lozenge with one horn
        H.S={{50,0,0,0,-2},{49,1.8,2,1.6,-2},{45,4.6,4.4,3.2,-1.4},{37,11,9.6,5,-.6},{27,17,15.6,6.2},{13,19.4,19.4,6.8},{-2,17.4,18.4,6},{-15,12.6,13.4,4.4},{-25,7.2,7.4,2.8},{-34,4.6,4.6,1.7}};
        M.Surf=ESurf::Cloth;H.Side=Mix(H.Back,H.Belly,.45);
        H.Skin(28,18,[&](double X,double A,const V& P0){return Shade(Mix(H.Back,H.Belly,FMath::Clamp(.12+.62*(.5-.5*FMath::Cos(A))+.5*(Noise(int(X/6),int(P0.Z/6),9)-.5),0.,1.)),1.);});
        for(int I=0;I<(Fine?9:4);++I)H.Dabs(24-Noise(I,1,4)*42,.7+Noise(I,2,4)*1.6,2.8,1.8,Shade(H.Back,.8),.5);
        M.Surf=ESurf::Plastic;
        H.Eyes(31,.98,3.4,0xffe9a8);H.Mouth(50,47.8,1.5,1.7,1.2);H.Line({P(29,1.45),P(26.5,1.62)},1.2,Shade(H.Back,.6));
        {const int Id0=M.Pos.Num();Kit::Worm(M,Kit::Curve({{H.On(28,0,-1),1.7,H.Back},{V(25.5,0,27),1.3,H.Back},{V(21,0,36),.45,H.Belly}},2),6);(void)Id0;}
        H.Crest(true,0,-24,9,.35,8);H.Crest(false,1,-24,9,.35,8);H.Pair(24,1.6,V(-.72,.66,.1),V(.1,0,1),8.5,3.2,7.5,.5,1.6);
        H.Fork(-33,4.6,-46,10.5,-50,1,9,2.);F.Swing=.42;break;
    case 5:case 22: // small and large yellow croaker
    {
        const bool Big=Id==22;
        H.S={{50,0,0,0},{48.7,3.4,3.4,3},{44.5,7,6.8,5.4},{36,10.8,10.2,7.2},{24,13.4,13.2,8.2},{9,13.6,14,7.8},{-5,11.4,12.4,6.2},{-18,7.2,8,4},{-29,Big?3.2:4.2,Big?3.2:4.2,2.2},{-39,Big?2.6:3.4,Big?2.6:3.4,1.3}};
        if(Big)Slim(.96);
        H.Side=Big?0xefc24a:0xe3bf5a;H.Rim=Mix(H.Back,0xd8742c,.45);H.Web=Mix(H.Belly,0xe89a35,.55);H.Body(30,20,.30,.14);
        for(int R=0;R<(Big?3:2);++R)for(int I=0;I<(Fine?10:5);++I)H.Dabs(26-I*(Fine?5.6:11.)-R*2.6,2.04+R*.24,1.2,.95,Big?0xfff3a6:0xfff0b8); // rows of golden lights
        H.Eyes(41,1.16,Big?3.1:3.8,0xfff6da);H.Gill(31.5);H.Line({P(49.6,1.60),P(46.6,1.76),P(43.6,2.0)},1.5,Big?0xe25430:0xe07a45);
        H.Crest(true,21,3,Big?9.5:9,.36,9,.36);H.Crest(true,1,-27,7,.35,9);H.Crest(false,-10,-18,7.5,.5,5);
        H.Pair(28,1.62,V(-.88,.46,.02),V(.1,0,1),14.5,3.2,7,.4);H.Pair(21,2.6,V(-.72,.24,-.6),V(1,0,0),10,3.2,5.6,.2);
        H.Fork(-38,3.1,-46,9,-50,1,9,1.6);break;
    }
    case 6: // sea bass: big mouth, small dark spots, two spiny fins
        H.S={{50,0,0,0},{48.8,3,3.2,2.9},{44,6.2,6.8,5},{35,9.8,9.8,6.8},{20,12,12,7.8},{4,11.6,12,7.2},{-10,9.2,9.8,5.6},{-22,6,6.2,3.6},{-32,4.5,4.5,2.2},{-39,4.2,4.2,1.5}};
        H.Side=0xc7d1cb;H.Body();
        for(int I=0;I<(Fine?17:7);++I)H.Dabs(27-Noise(I,3,6)*52,.50+Noise(I,5,6)*.72,.95,.9,Shade(H.Back,.5));
        H.Line({P(29,1.16),P(8,1.26),P(-14,1.42),P(-35,1.55)},.6,Shade(H.Back,.75));
        H.Eyes(39.5,1.10,3);H.Gill(29);H.Mouth(49.9,39.6,1.58,2.06,1.25,0x7a4a44);
        H.Crest(true,16,0,12,.34,10,.40);H.Crest(true,-6,-20,9,.45,6);H.Crest(false,-9,-19,8,.5,6,.2);
        H.Pair(26,1.66,V(-.86,.46,-.05),V(.1,0,1),12,3.4,8,.4);H.Pair(18,2.6,V(-.78,.24,-.55),V(1,0,0),11,3.4,6,.2);
        H.Fork(-38,4.1,-50,14,-45);break;
    case 7:case 20: // sea breams: deep, spiny, black or red
    {
        const bool Red=Id==20;
        H.S={{50,0,0,0,-3},{48.4,4.2,3.8,3.6,-3},{43.5,11,7.4,6,-2.4},{35,17.4,11.4,7.8,-1.4},{22,21.4,15.2,8.6},{6,20.2,16.4,8.2},{-9,14.8,13.2,6.2},{-22,8.2,8,3.9},{-31,4.9,4.9,2.3},{-38,4.4,4.4,1.5}};
        H.Side=Red?0xe88a7a:0x8d989a;if(Red){H.Web=0xe06a58;H.Rim=0xb93f3c;}H.Body(30,20,.34,.2);
        if(Red)for(int I=0;I<(Fine?18:8);++I)H.Dabs(26-Noise(I,2,8)*46,.30+Noise(I,7,8)*.85,.95,.9,0x7fd4ec);
        else for(int I=0;I<6;++I)H.Line({P(26-I*8.8,.10),P(25-I*8.8,.7),P(25.5-I*8.6,1.4)},2.3-I*.2,Shade(H.Back,.74));
        H.Line({P(28,.86),P(8,.80),P(-14,1.02),P(-34,1.5)},.6,Shade(H.Back,.72));
        H.Eyes(37.5,1.02,3.9,Red?0xfff0dc:0xffe9b0);H.Gill(28.5);H.Mouth(50,44.8,1.6,1.98,1.1,Red?0x9b3a36:0x4b3a36);
        H.Crest(true,24,-24,Red?10.5:11.5,.42,15,.38);H.Crest(false,-7,-23,8.5,.45,7,.22);
        H.Pair(26,1.75,V(-.90,.40,-.16),V(.18,0,1),Red?21:16,3.4,7,.4);H.Pair(16,2.66,V(-.74,.24,-.62),V(1,0,0),12,3.6,6.4,.2);
        H.Fork(-37,4.3,-50,16.5,-43);break;
    }
    case 8: // hairtail: a silver belt with teeth and no tail
        H.S={{50,0,0,0},{47,1.1,1.3,.9},{42.5,2.7,2.9,1.7},{35,4.1,4.1,2.2},{20,4.9,4.9,2.4},{0,4.7,4.7,2.2},{-20,3.6,3.6,1.6},{-36,1.9,1.9,.9},{-50,.35,.35,.25}};
        H.Side=0xe4ebef;H.Belly=0xf4f7f8;H.Body(44,12,.26,.12);H.Web=0xcbd6dc;H.Rim=0xe6edf0;
        H.Line({P(35,1.3),P(10,1.5),P(-18,1.55),P(-42,1.55)},.5,0x9fb0ba);
        H.Eyes(39.5,1.18,2.2,0xf3f0dc);H.Line({P(49.4,1.55),P(45,1.62),P(40.5,1.86)},.8,0x54606a);
        if(Fine)for(int Hd:{1,-1})for(double X:{47.4,45.4,43.4}){const V At=H.On(X,1.62*Hd,.05);Kit::Worm(M,{{At,.42,0xffffff},{At+V(.2,0,-2),.05,0xffffff}},5);}
        H.Crest(true,35,-40,[&](double T){return 4.2*(1.-.55*T)*FMath::Min(1.,T*9.+.25);},.3,Fine?26:8,.18,.9);
        H.Pair(34,1.75,V(-.86,.45,-.1),V(.1,0,1),5.5,1.8,3,.4);F.Stiff=.10;F.Swing=.75;F.Turns=1.25;break;
    case 9: // pomfret: a round silver plate with sickle fins
        H.S={{49,0,0,0},{47.2,4.4,4.2,2.8},{42,12,11.4,5},{33,20,19.2,6.8},{19,25,24.4,7.6},{4,23,22.8,7},{-10,15.8,15.6,5},{-21,7.6,7.6,3},{-29,3.7,3.7,1.8},{-33,3.3,3.3,1.4}};
        H.Side=0xd9e2e5;H.Body(30,20,.24,.2);H.Web=0xb4c3ca;H.Rim=0x7e929c;
        H.Eyes(40,1.20,3.5);H.Gill(32.5,.9,2.2,2.4);H.Mouth(49.2,46.3,1.7,1.86,.9);H.Line({P(29,.80),P(8,.84),P(-12,1.08),P(-28,1.5)},.55,0x9fb1b9);
        H.Crest(true,15,-27,[](double T){return 3.+20.*FMath::Pow(1.-T,3.2)*(T<.02?.96:1.);},1.05,12,0,1.4);
        H.Crest(false,15,-27,[](double T){return 3.+22.*FMath::Pow(1.-T,3.2);},1.05,12,0,1.4);
        H.Pair(29,1.5,V(-.86,.44,.26),V(.1,0,1),17,3,6.4,.4);
        H.Fork(-32,3.2,-50,18,-38.5,1.2,13,2.1);F.Swing=.5;break;
    case 10: // flounder: lies flat, both eyes on top
        H.S={{50,0,0,0},{48.6,1.8,1.1,5},{43,4,1.8,12.5},{32,5.8,2.4,21},{15,6.6,2.8,26},{-2,6,2.6,24},{-16,4.4,2.2,17},{-27,3,1.8,8.4},{-35,2.4,1.5,5}};
        H.Skin(28,24,[&](double X,double A,const V& P0){const double T=.5-.5*FMath::Cos(A);return T>.56?H.Belly:Shade(Mix(H.Back,H.Belly,.10+.26*Noise(int(P0.X/5),int(P0.Y/5),21)),1.02);});
        for(int I=0;I<(Fine?16:7);++I){const double X=34-Noise(I,1,12)*58,A=(Noise(I,2,12)-.5)*2.1;H.Dab(X,A,2.5,2.5,Mix(H.Back,H.Belly,.62));H.Dab(X,A,1.35,1.35,Shade(H.Back,.62),0,.36);}
        for(int Hd:{1,-1})
        {
            TArray<V> Root,Tip;const int N=Fine?17:8;for(int I=0;I<N;++I){const double T=double(I)/(N-1),X=FMath::Lerp(41.,-29.,T);const V R=H.On(X,Hd*1.62,-.6);Root.Add(R);Tip.Add(R+V(-3,Hd*(3.4+5.4*FMath::Sin(PI*FMath::Pow(T,.9))),0));}
            const int From=M.Pos.Num();H.Web2(Root,Tip,V::UpVector,1.5,Shade(H.Back,.95),Mix(H.Back,H.Belly,.4),2,.2);
            H.Limb(From,{V(0,Hd*22.,0),V::ForwardVector,.24*Hd,0,0,1.6},[&](const V& Q){return FMath::Clamp((FMath::Abs(Q.Y)-15.)/18.,0.,1.);});
        }
        for(P Q:{P(40.5,-.34),P(35.5,.66)}){const V N=H.Norm(H.U(Q.X),Q.Y),At=H.On(Q.X,Q.Y);Kit::Ball(M,At+N*.7,V(3.1,3.1,2.7),Mix(H.Back,H.Belly,.4),Fine?10:6,Fine?6:4);Kit::Ball(M,At+N*2.,V(2.4,2.4,1.9),0xffefb8,Fine?10:6,5);Kit::Ball(M,At+N*3.1,V(1.6,1.6,1.1),0x161b20,Fine?8:6,4);if(Fine)Kit::Ball(M,At+N*4.1+V(.5,0,0),V(.5),0xffffff,5,3);}
        H.Line({P(49.6,-.9),P(46.5,-1.05),P(43.5,-1.32)},1.2,0x6a4038,.3,false);
        {
            TArray<V> Root,Tip;for(int I=0;I<9;++I){const double T=1.-I*.25;Root.Add(V(-33.5,T*4.6,0));Tip.Add(V(-50.+3.5*T*T,T*10.5,0));}H.Web2(Root,Tip,V::UpVector,2,Shade(H.Back,.95),Mix(H.Back,H.Belly,.35),2,.18);
        }
        F.Level=true;F.Stiff=.12;F.Swing=.55;F.Turns=.9;break;
    case 11: // eel
        H.S={{50,0,0,0},{48.6,1.9,1.9,2},{44,3.7,3.6,3.6},{36,4.7,4.6,4.5},{15,5,5,4.7},{-10,4.5,4.5,3.9},{-30,3.1,3.1,2.3},{-44,1.7,1.7,1},{-50,.6,.6,.3}};
        H.Side=Mix(H.Back,H.Belly,.4);H.Body(46,14,.46,.14);H.Eyes(44,1.02,1.7,0xf6e7a8);H.Mouth(50,43.6,1.62,1.8,.7);
        H.Crest(true,14,-50,[](double T){return 3.4*FMath::Min(1.,T*5.+.1);},.25,Fine?24:9,0,1.1,Shade(H.Back,.9),H.Back);
        H.Crest(false,-2,-50,[](double T){return 3.2*FMath::Min(1.,T*5.+.1);},.25,Fine?20:8,0,1.1,H.Side,H.Belly);
        H.Pair(37,1.6,V(-.8,.6,0),V(.1,0,1),5,2,4,.5);F.Stiff=.05;F.Swing=.85;F.Turns=1.35;break;
    case 12: // puffer
        H.S={{50,0,0,0},{48.8,3.8,3.6,4.2},{45,9.4,8.4,9.8},{37,16,15.4,16},{23,19.6,21,19.8},{7,18.6,21.4,19.2},{-8,13.6,16,14},{-20,7.8,8.8,7.6},{-30,4.4,4.6,3.8},{-37,3.6,3.6,2.4}};
        H.Side=Mix(H.Back,H.Belly,.75);H.Body(28,24,.42,.05);
        for(int I=0;I<(Fine?15:8);++I)H.Dab(38-Noise(I,3,2)*56,(Noise(I,8,2)-.5)*2.3,2.5,2.5,Shade(H.Back,.5));
        H.Dabs(14,1.28,5,5,Shade(H.Back,.45));H.Dabs(14,1.28,3.4,3.4,0x24282a);
        H.Eyes(34,.98,5,0xffe37a);
        for(int Z:{1,-1})for(int Hd:{1,-1})Kit::Ball(M,V(49.6,Hd*1.7,Z*1.5),V(2.4,1.9,1.7),0xfffaec,Fine?8:5,4);
        for(int I=0;I<(Fine?34:12);++I){const double X=34-Noise(I,4,5)*46,A=(1.75+Noise(I,6,5)*1.35)*(I%2?1:-1);const V N=H.Norm(H.U(X),A),At=H.On(X,A,-.2);Kit::Worm(M,{{At,.75,H.Belly},{At+N*2.6+V(-.6,0,0),.06,0xffffff}},4);}
        H.Web=0xe7c25a;H.Rim=0xf3da86;H.Crest(true,-16,-24,9,.7,5);H.Crest(false,-17,-24,8,.7,5);H.Pair(16,1.5,V(-.5,.86,.05),V(.15,0,1),9,5,10,.75,2.4);
        H.Fork(-36,3.6,-50,8.5,-50,1,9,2.);F.Stiff=.45;F.Swing=.55;break;
    case 13: // squid: arms first, fins at the far end
    {
        H.S={{16,0,0,0},{15.4,6.6,6.6,7.2},{8,8.2,8.2,8.8},{-8,8.8,8.8,9.4},{-24,7.2,7.2,7.6},{-38,4.2,4.2,4.4},{-50,.3,.3,.3}};
        H.Skin(26,18,[&](double X,double A,const V& P0){return Shade(Mix(H.Back,H.Belly,.10+.75*FMath::SmoothStep(.30,.85,.5-.5*FMath::Cos(A))),.95+.12*Noise(int(P0.X/3),int(A*5),4));});
        if(Fine)for(int I=0;I<34;++I)H.Dab(12-Noise(I,3,14)*56,(Noise(I,4,14)-.5)*3.6,.8+Noise(I,5,14)*.6,.8+Noise(I,5,14)*.6,Shade(H.Back,.72));
        for(int Hd:{1,-1}){TArray<V> Root,Tip;const int N=Fine?11:6;for(int I=0;I<N;++I){const double T=double(I)/(N-1),X=FMath::Lerp(-17.,-49.,T);Root.Add(V(X,Hd*H.Mid(H.U(X)).Wide*.7,1.));Tip.Add(V(X-2,Hd*(2.+20.*FMath::Pow(FMath::Max(0.,FMath::Sin(PI*FMath::Pow(T,.72))),.9)),1.));}
            const int From=M.Pos.Num();H.Web2(Root,Tip,V::UpVector,1.8,Mix(H.Back,H.Belly,.3),Mix(H.Back,H.Belly,.15),2,.05);H.Limb(From,{V(-33,Hd*3.,1),V::ForwardVector,.5*Hd,.5,0,1.2},[&](const V& Q){return FMath::Clamp((FMath::Abs(Q.Y)-3.)/18.,0.,1.);});}
        Kit::Ball(M,V(18,0,-.5),V(7,6.6,6),Mix(H.Back,H.Belly,.35),Fine?14:8,Fine?8:5);
        for(int Hd:{1,-1}){Kit::Ball(M,V(18.5,Hd*5.6,1.2),V(3.8,2.6,3.8),0xfdf7e8,Fine?12:7,6);Kit::Ball(M,V(18.8,Hd*7.2,1.2),V(2.5,1.5,2.7),0x161b20,Fine?10:6,5);if(Fine)Kit::Ball(M,V(19.8,Hd*8.5,2.4),V(.7),0xffffff,5,3);}
        for(int I=0;I<8;++I)
        {
            const double A=(I+.5)*PI/4,R=4.2;const V O(23,FMath::Sin(A)*R,FMath::Cos(A)*R-.5),Way(0,FMath::Sin(A),FMath::Cos(A));
            H.Arm({{O,2.1,Mix(H.Back,H.Belly,.3)},{O+V(8,0,0)+Way*3.2,1.7,Mix(H.Back,H.Belly,.45)},{O+V(16,0,0)+Way*4.6,1.05,H.Back},{O+V(21,0,0)+Way*2.2,.35,H.Belly}},V::CrossProduct(V::ForwardVector,Way),.26,1.2,I*.8,.9,2,6);
        }
        for(int Hd:{1,-1})H.Arm({{V(22,Hd*2.5,-3),1.2,H.Side},{V(34,Hd*8,-6),.9,H.Side},{V(46,Hd*7,-3),.9,H.Side},{V(50,Hd*6,-1),2.3,H.Back},{V(56,Hd*5,1),1.5,H.Back},{V(59,Hd*4.6,1),.3,H.Back}},V::UpVector,.2*Hd,1.3,Hd*.6,.8,2,7);
        F.Stiff=.55;F.Swing=.16;break;
    }
    case 14: // cuttlefish: a zebra cushion with a frill
    {
        H.S={{14,0,0,0},{13,6.6,5,10.4},{4,10.4,6.6,15.6},{-10,11.4,7.2,17.6},{-26,9.6,6.4,15},{-40,5.4,4,8.6},{-48,1.6,1.4,2.8},{-50,0,0,0}};
        H.Skin(26,22,[&](double X,double A,const V& P0){return Mix(H.Back,H.Belly,.12+.8*FMath::SmoothStep(.42,.75,.5-.5*FMath::Cos(A)));});
        for(int I=0;I<(Fine?9:5);++I){const double X=9-I*(Fine?6.:10.5);H.Line({P(X,-1.12),P(X-2.2,-.55),P(X+.6,0),P(X-1.8,.55),P(X,1.12)},2.4-I*.12,I%2?0xf4e7cf:Shade(H.Back,.6),.3,false);}
        for(int Hd:{1,-1})
        {
            TArray<V> Root,Tip;const int N=Fine?19:8;for(int I=0;I<N;++I){const double T=double(I)/(N-1),X=FMath::Lerp(11.,-49.,T);const V R=H.On(X,Hd*1.72,-.8);Root.Add(R);Tip.Add(R+V(0,Hd*(2.+4.6*FMath::Sin(PI*FMath::Clamp(T+.04,0.,1.))),(I%2?1.3:-1.3)));}
            const int From=M.Pos.Num();H.Web2(Root,Tip,V::UpVector,1.3,H.Belly,0xfffaf0,2,.04);
            const int LimbFrom=From;H.Limb(LimbFrom,{V(0,Hd*13.,0),V::ForwardVector,.30*Hd,0,0,2.2},[&](const V& Q){return FMath::Clamp((FMath::Abs(Q.Y)-10.)/14.,0.,1.);});
        }
        Kit::Ball(M,V(19,0,-.5),V(8.6,9.6,7),Mix(H.Back,H.Belly,.3),Fine?14:8,Fine?8:5);
        for(int Hd:{1,-1}){Kit::Ball(M,V(20,Hd*8.2,1.6),V(4.2,3,4.2),0xfff4d8,Fine?12:7,6);Kit::Ball(M,V(20.2,Hd*10.2,1.2),V(3,1.3,1.1),0x161b20,Fine?10:6,4);Kit::Ball(M,V(20.2,Hd*10,2.4),V(1.1,1.1,1.6),0x161b20,6,4);}
        for(int I=0;I<8;++I)
        {
            const double A=(I+.5)*PI/4;const V Way(0,FMath::Sin(A),FMath::Cos(A)),O=V(24,0,-1)+Way*5.;
            H.Arm({{O,2.8,Mix(H.Back,H.Belly,.25)},{O+V(9,0,-1)+Way*1.6,2.3,Mix(H.Back,H.Belly,.45)},{O+V(18,0,-3)+Way*.8,1.2,H.Belly},{O+V(24,0,-5),.4,H.Belly}},V::CrossProduct(V::ForwardVector,Way),.20,1.,I*.8,.8,2,7);
        }
        F.Stiff=.6;F.Swing=.12;F.Level=true;break;
    }
    case 15: // octopus
    {
        const C Skin0=H.Back,Pale=H.Belly;
        Kit::Ball(M,V(-24,0,9),V(20,16.5,16),Skin0,Fine?20:10,Fine?12:7);Kit::Ball(M,V(-6,0,1),V(13,13,9),Skin0,Fine?16:8,Fine?9:5);
        if(Fine)for(int I=0;I<20;++I){const double A=Noise(I,1,3)*6.28,B=.15+Noise(I,2,3)*1.1;const V N(FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A)*FMath::Sin(B),FMath::Cos(B));const V At=V(-24,0,9)+N*V(20,16.5,16);Kit::Ball(M,At,V(1.8,1.8,1.2),Mix(Skin0,Pale,.35),6,4);}
        for(int Hd:{1,-1}){Kit::Ball(M,V(-3,Hd*8.4,11),V(5.2,5,5.4),Mix(Skin0,Pale,.2),Fine?12:7,7);Kit::Ball(M,V(.6,Hd*10.2,12.4),V(3.2,3.2,3.6),0xffe9b4,Fine?12:7,6);Kit::Ball(M,V(2.5,Hd*11.4,12.6),V(1.9,1.9,1.1),0x161b20,Fine?10:6,5);}
        Kit::Ball(M,V(2,0,2.2),V(3.2,3.6,2.6),Shade(Skin0,.8),8,5); // siphon
        for(int I=0;I<8;++I)
        {
            const double A=(I-3.5)*.72,Long=I==3||I==4?50.:I==2||I==5?46.:40.,Dip=-5-2*FMath::Sin(I*2.1);const V Way(FMath::Cos(A),FMath::Sin(A),0),Off(-Way.Y,Way.X,0);const V O=V(-6,0,-1)+Way*8.;const double T=(I<4?-1.:1.);
            H.Arm({{O,5.2,Skin0},{O+Way*Long*.34+V(0,0,Dip),4.2,Skin0},{O+Way*Long*.68+Off*T*6+V(0,0,Dip+1.),2.7,Mix(Skin0,Pale,.2)},{O+Way*Long*.92+Off*T*2+V(0,0,Dip+5),1.6,Mix(Skin0,Pale,.35)},{O+Way*Long*.90-Off*T*6.5+V(0,0,Dip+8),.9,Pale},{O+Way*Long*.76-Off*T*5+V(0,0,Dip+8),.4,Pale}},V::UpVector,.30,1.9,I*1.1,.7,3,8);
            if(Fine)for(int J=0;J<5;++J){const V At=O+Way*Long*(.18+J*.13)+Off*T*(J>3?5.:J*1.2)+V(0,0,Dip-3.4+J*.7);const int From=M.Pos.Num();Kit::Ball(M,At,V(1.5-.16*J,1.5-.16*J,.9),Pale,6,4);const auto Same=F.Limbs.Last();H.Limb(From,Same,[&](const V& Q){return (Q-Same.Root).Size()/(Long*1.02);});}
        }
        F.Stiff=1.;F.Swing=0;break;
    }
    case 16: // mantis shrimp
    {
        auto Plate=[&](double X,double L,double W,double T,C K){Kit::Ball(M,V(X,0,0),V(L,W,T),K,Fine?14:8,Fine?7:5);};
        for(int I=0;I<9;++I){const double T=I/8.,X=16-I*6.;Plate(X,4.6,FMath::Lerp(7.6,11.4,T),FMath::Lerp(5.6,5.,T),I%2?Mix(H.Back,H.Belly,.18):Mix(H.Back,H.Belly,.42));}
        Plate(23,7,7.4,5.8,H.Back);Plate(31,4.4,5,4,Mix(H.Back,H.Belly,.4));
        for(int Hd:{1,-1})
        {
            Kit::Worm(M,{{V(33,Hd*2,2),1.1,H.Belly},{V(38,Hd*4,4),1.,H.Belly}},6);Kit::Ball(M,V(39.4,Hd*4.6,4.6),V(2.4,2.6,2.1),0x3aa58a,Fine?10:6,6);Kit::Ball(M,V(41,Hd*5.1,4.8),V(.9,1.2,1.5),0x14181c,6,4);
            H.Arm({{V(28,Hd*6,-2),2.2,H.Belly},{V(36,Hd*12,-4),2.5,H.Belly},{V(42,Hd*10,-3),2.7,0xb9c98a},{V(33,Hd*7.5,-6),1.7,0xf0c98a},{V(27,Hd*7.5,-7),.4,0xf6e4c0}},V::UpVector,.14*Hd,0,Hd*.5,.8,2,7);
            H.Arm({{V(36,Hd*1.6,2),.6,H.Belly},{V(45,Hd*6,5),.45,H.Back},{V(50,Hd*13,6),.2,H.Back}},V::UpVector,.35*Hd,1,Hd*.8,1.2,2,5);
            for(int I=0;I<(Fine?6:3);++I){const double X=17-I*(Fine?6.:12.);H.Arm({{V(X,Hd*7.5,-3),.95,H.Belly},{V(X-1,Hd*13,-5),.75,H.Belly},{V(X-3,Hd*15,-10),.25,H.Back}},V::ForwardVector,.35*Hd,0,I*1.1,2.,1,5);}
            for(int I=0;I<2;++I){TArray<V> Root,Tip;for(int J=0;J<5;++J){const double T=J*.5-1.;const V Dir=V(-1,Hd*(.42+.62*I),0).GetSafeNormal(),Off(-Dir.Y,Dir.X,0);Root.Add(V(-35,Hd*(4.+I*3.4),0)+Off*T*1.6);Tip.Add(V(-35,Hd*(4.+I*3.4),0)+Dir*(14.-3.*T*T)+Off*T*3.8);}H.Web2(Root,Tip,V::UpVector,2.2,H.Back,I?0xe7a23c:0x5e7fb0,2,.06);}
        }
        Plate(-39,8,8.4,3.6,Mix(H.Back,0x7a5a3a,.3));Kit::Ball(M,V(-39,4,3.1),V(2,1.6,.8),0x3b2a28,8,4);Kit::Ball(M,V(-39,-4,3.1),V(2,1.6,.8),0x3b2a28,8,4);
        F.Level=true;F.Stiff=.3;F.Swing=.5;F.Turns=.3;break;
    }
    case 17: // swimming crab, 100 from spine to spine
    {
        H.S={{24,0,0,16},{22.6,3.8,2.6,22},{17,7.8,4.4,30},{9,10.2,5.4,35},{0,10.4,5.8,33},{-9,8.6,5.4,25},{-16,5.4,3.8,16},{-19.2,2.4,2,11},{-20,0,0,9}};
        H.Skin(24,26,[&](double X,double A,const V& P0){return Mix(H.Back,H.Belly,A>1.62?.95:.06+.22*Noise(int(P0.X/5),int(P0.Y/5),6));});
        for(int I=0;I<(Fine?16:7);++I)H.Dab(19-Noise(I,1,9)*32,(Noise(I,2,9)-.5)*2.4,1.7+Noise(I,3,9),1.5+Noise(I,4,9),0xdfe9d4);
        H.Line({P(2,-.62),P(6,-.3),P(4,0),P(6,.3),P(2,.62)},1.1,Shade(H.Back,.68),.3,false);
        for(int Hd:{1,-1})
        {
            Kit::Worm(M,{{V(8,Hd*32,2),2.6,H.Back},{V(9,Hd*42,3),1.5,0xe9dfc8},{V(10,Hd*50,3.6),.2,0xffffff}},6);
            for(int I=0;I<6;++I){const double T=I/5.;const V At(FMath::Lerp(24.,12.5,T*T),Hd*FMath::Lerp(11.,31.,T),1.5);Kit::Worm(M,{{At,1.5,H.Back},{At+V(3.6*(1-T*.5),Hd*(1.+2.6*T),.6),.1,0xf5efdc}},5);}
            Kit::Worm(M,{{V(23,Hd*6,3),1.3,H.Belly},{V(27,Hd*7,6.4),1.2,H.Belly}},6);Kit::Ball(M,V(27.8,Hd*7.2,8),V(2.4,2.3,2.7),0x1a1f24,Fine?10:6,6);if(Fine)Kit::Ball(M,V(29.6,Hd*7.6,9.4),V(.7),0xffffff,5,3);
            const int From=M.Pos.Num();const C Arm0=0x6f8fb4,Tip0=0xb7566e;
            Kit::Worm(M,Kit::Curve({{V(18,Hd*24,0),3.2,H.Back},{V(28,Hd*38,1.6),4,Arm0},{V(36,Hd*40,3),4,Arm0},{V(44,Hd*33,4),5.6,Arm0},{V(50,Hd*27,4.4),4.8,Arm0}},Fine?2:1),Fine?9:6);
            Kit::Worm(M,Kit::Curve({{V(48,Hd*29,5.6),3.2,Arm0},{V(56,Hd*23,7),2.2,Tip0},{V(60,Hd*14,6),.5,0xf6e6dc}},2),7);Kit::Worm(M,Kit::Curve({{V(47,Hd*25,2.6),2.8,Arm0},{V(53,Hd*17,2.4),1.9,Tip0},{V(55,Hd*11,3.6),.45,0xf6e6dc}},2),7);
            H.Limb(From,{V(18,Hd*24,0),V::UpVector,.16*Hd,0,Hd*.8,.7},[&](const V& Q){return (Q-V(18,Hd*24,0)).Size()/40.;});
            for(int I=0;I<3;++I){const double X=6-I*7.;H.Arm({{V(X,Hd*(29-I*3.),-1),2.2,Mix(H.Back,H.Belly,.3)},{V(X-3-I*3.,Hd*(45-I*3.),6),1.9,Arm0},{V(X-7-I*5.,Hd*(55-I*3.),-2),1.2,Tip0},{V(X-9-I*6.,Hd*(58-I*3.),-9),.3,0xf6e6dc}},V::UpVector,.22*Hd,0,I*2.1,1.5,2,6);}
            {const int Leg=M.Pos.Num();Kit::Worm(M,Kit::Curve({{V(-14,Hd*15,0),2.2,Mix(H.Back,H.Belly,.3)},{V(-22,Hd*27,5),2,Arm0},{V(-29,Hd*34,5),1.9,Arm0}},2),6);{Kit::FSpot Oar(M,V(-37,Hd*40,5),FRotator(0,Hd*-42,0));Kit::Ball(M,V::ZeroVector,V(11,5.4,1.3),0x86a6c4,Fine?14:7,5);Kit::Ball(M,V(-7,0,.4),V(4,3.4,1.),0xb7566e,Fine?10:6,4);}H.Limb(Leg,{V(-14,Hd*15,0),V(.5,Hd*-.5,.7),.34*Hd,.4,Hd*.3,2.},[&](const V& Q){return (Q-V(-14,Hd*15,0)).Size()/34.;});}
        }
        F.Stiff=1.;F.Swing=0;F.Level=true;break;
    }
    case 19: // grouper: a heavy head, a heavy lip, a round tail
        H.S={{50,0,0,0},{48.9,3.6,5,4.2},{44,8.4,10,8.2},{35,13.2,14,11},{20,16.4,16,12},{4,16,15.6,10.8},{-10,12.6,12.8,8.4},{-22,8.6,8.8,5.6},{-31,6.4,6.4,3.6},{-37,5.8,5.8,2.6}};
        H.Side=Mix(H.Back,H.Belly,.34);H.Body(30,22,.46,.3);
        for(int I=0;I<5;++I)H.Line({P(23-I*12.4,.06),P(22-I*12.2,.75),P(20.5-I*11.8,1.5)},5.4-I*.5,Shade(H.Back,.80),.2);
        for(int I=0;I<(Fine?26:10);++I)H.Dabs(38-Noise(I,4,17)*68,.4+Noise(I,9,17)*1.9,1.15,1.1,Mix(H.Belly,0xffd9a0,.5));
        H.Eyes(39,.92,3.6,0xffd27c);H.Gill(26,.6,2.3,4.2,.9);H.Line({P(49.4,1.72),P(44.6,1.86),P(38.6,2.12)},2.6,Mix(H.Belly,0xc86a50,.5));H.Line({P(49.6,1.60),P(44.6,1.74),P(38,1.98)},.8,0x4a2622,.55);
        H.Crest(true,20,-3,10.5,.34,11,.42);H.Crest(true,-5,-24,10,.45,8);H.Crest(false,-9,-22,9.5,.45,7);
        H.Pair(24,1.85,V(-.80,.58,-.12),V(.15,0,1),15,4.4,13,.4);H.Pair(17,2.62,V(-.75,.26,-.58),V(1,0,0),11,4,7,.2);
        H.Fork(-36,5.8,-46,11,-50,1,11,2.);F.Swing=.5;break;
    case 21: // skate: a kite with a string
    {
        H.S={{50,0,0,.4},{45,1.8,1.1,4.6},{37,4.4,1.8,12.5},{24,6.8,2.4,25},{12,7.4,2.6,35},{4,6.6,2.4,37},{-5,5.2,2.2,27},{-12,4,2,13.5},{-17,3,1.7,5.6},{-22,2.4,1.5,2.7},{-38,1.6,1.1,1.6},{-50,.4,.4,.4}};
        const int From=M.Pos.Num();
        H.Skin(36,30,[&](double X,double A,const V& P0){const double T=.5-.5*FMath::Cos(A);return T>.53?H.Belly:Shade(Mix(H.Back,H.Belly,.06+.24*Noise(int(P0.X/6),int(P0.Y/6),2)),1.);});
        for(int Hd:{1,-1}){H.Dab(12,Hd*.92,4.2,4.2,Mix(H.Back,H.Belly,.75));H.Dab(12,Hd*.92,2.8,2.8,Shade(H.Back,.52),0,.4);H.Dab(12,Hd*.92,1.3,1.3,0xe8b75a,0,.52);}
        for(int I=0;I<(Fine?22:8);++I)H.Dab(34-Noise(I,1,23)*42,(Noise(I,2,23)-.5)*2.5,1.4,1.4,Mix(H.Back,H.Belly,.55));
        H.Limb(From,{V(8,0,0),V::ForwardVector,1.,.9,0,1.},[&](const V& Q){return FMath::Square(FMath::Clamp((FMath::Abs(Q.Y)-3.)/34.,0.,1.));});
        for(int Hd:{1,-1}){Kit::Ball(M,V(30,Hd*5.4,6),V(3.4,2.8,2.8),Mix(H.Back,H.Belly,.25),Fine?10:6,6);Kit::Ball(M,V(31.4,Hd*6.5,7),V(1.9,1.6,1.9),0xffe7ac,Fine?10:6,5);Kit::Ball(M,V(32.3,Hd*7.2,7.2),V(1.2,1.1,1.4),0x161b20,6,5);}
        for(int I=0;I<(Fine?7:3);++I){const V At=H.On(8-I*(Fine?6.4:14.),0,-.2);Kit::Worm(M,{{At,.9,H.Belly},{At+V(-1.6,0,2.6),.1,0xffffff}},5);}
        for(double X:{-36.,-43.})H.Crest(true,X,X-5,3.6,.7,4);
        F.Level=true;F.Stiff=.62;F.Swing=.5;F.Turns=.4;break;
    }
    case 23: // spiny lobster
    {
        H.S={{38,0,0,0},{36.5,4.4,4,5.4},{30,8.4,7,8.6},{18,10.6,8.4,10.4},{6,10,8,10},{0,8.6,7.4,8.8},{-1.5,0,0,0}};
        H.Skin(20,20,[&](double X,double A,const V& P0){return Mix(H.Back,H.Belly,A>1.9?.8:.05+.25*Noise(int(P0.X/3),int(A*6),8));});
        for(int I=0;I<6;++I){const double T=I/5.;const C K=I%2?H.Back:Mix(H.Back,0xb84a38,.6);Kit::Ball(M,V(-4-I*5.6,0,0),V(4.9,FMath::Lerp(9.2,7.2,T),FMath::Lerp(8.4,5.8,T)),K,Fine?16:9,Fine?9:6);if(Fine)for(int Hd:{1,-1})Kit::Ball(M,V(-4-I*5.6,Hd*FMath::Lerp(7.,5.6,T),FMath::Lerp(4.4,3.,T)),V(1.5,1.2,1.2),0xffe6b8,6,4);}
        for(int I=0;I<(Fine?22:8);++I){const double X=33-Noise(I,1,31)*28,A=(Noise(I,2,31)-.5)*2.6;const V N=H.Norm(H.U(X),A),At=H.On(X,A,-.2);Kit::Worm(M,{{At,1.05,H.Belly},{At+N*2.2+V(1.6,0,0),.1,0xffeecb}},5);}
        for(int Hd:{1,-1})
        {
            Kit::Worm(M,{{V(35,Hd*3,6),1.7,H.Back},{V(42,Hd*4.4,11),.2,0xffe6b8}},6);Kit::Ball(M,V(36.5,Hd*6.4,4.6),V(2.5,2.3,2.5),0x161b20,Fine?10:6,6);if(Fine)Kit::Ball(M,V(38.2,Hd*7.2,6),V(.7),0xffffff,5,3);
            H.Arm({{V(37,Hd*4.4,1),2.7,H.Back},{V(47,Hd*10,3),2.2,0xb84a38},{V(50,Hd*20,8),1.5,H.Back},{V(36,Hd*34,13),1.1,H.Belly},{V(8,Hd*41,12),.8,H.Back},{V(-24,Hd*40,6),.35,H.Belly}},V::UpVector,.14*Hd,1.2,Hd*.5,.6,4,7);
            for(int I=0;I<5;++I){const double X=27-I*5.4;H.Arm({{V(X,Hd*7,-4),1.6,H.Belly},{V(X+3-I*1.2,Hd*17,1),1.35,H.Back},{V(X+4-I*3.,Hd*24,-6),1.,0xe9a36a},{V(X+3-I*3.6,Hd*26,-12),.3,H.Back}},V::UpVector,.2*Hd,0,I*1.7,1.4,2,6);}
        }
        for(int I=0;I<5;++I){const double A=(I-2)*.46;const V Dir(-FMath::Cos(A),FMath::Sin(A),-.10),Off(Dir.Y,-Dir.X,0),O=V(-34,FMath::Sin(A)*5.,0);TArray<V> Root,Tip;for(int J=0;J<5;++J){const double T=J*.5-1.;Root.Add(O+Off*T*2.2);Tip.Add(O+Dir*(16.-3.4*T*T)+Off*T*4.8);}H.Web2(Root,Tip,V::UpVector,2.2,H.Back,0xe2955c,2,.12);}
        F.Level=true;F.Stiff=.46;F.Swing=.5;F.Turns=.2;break;
    }
    case 24: // flying fish
        H.S={{50,0,0,0},{48.6,2.4,2.6,2.4},{44,5,5.4,4.6},{34,7,7.4,6.4},{16,7.6,8,7},{0,7,7.4,6.2},{-14,5.4,5.6,4.4},{-26,3.6,3.7,2.6},{-37,2.5,2.5,1.4}};
        H.Side=0xc3dbea;H.Body(30,18,.38,.08);H.Eyes(41,1.2,4.2,0xfff7e2);H.Gill(32);H.Mouth(49.6,46,1.5,1.75);
        H.Web=0x3f7fbe;H.Rim=0x9fd6ee;H.Pair(27,1.05,V(-.52,.84,.16),V(1,.42,0),44,6,30,.50,1.3,0x2f6fae,0xa9def2);H.Pair(-6,2.0,V(-.6,.78,-.12),V(1,.4,0),15,3.6,11,.35,1.3,0,0,.5);
        H.Crest(true,-13,-26,6,.6,6);H.Crest(false,-16,-26,4,.6,5);H.Fork(-36,2.5,-48,12,-41,1.65,12,1.6);break;
    case 25: // tuna
        H.S={{50,0,0,0},{48.4,3,3.2,2.8},{43,7.8,8,6.2},{33,12.6,13,9.6},{18,15.8,16.4,11.6},{2,15.4,16,11},{-14,10.8,11.4,7.6},{-26,5.4,5.6,3.8},{-34,2.2,2.2,2.6},{-41,1.5,1.5,1.8}};
        H.Side=0x8fb0c4;H.Body(32,22,.40,.12);H.Eyes(40.5,1.30,2.9);H.Gill(29,.6,2.4,4.);H.Mouth(49.8,42.6,1.62,1.96,.9);
        H.Line({P(27,1.04),P(6,1.10),P(-16,1.30),P(-34,1.5)},.9,0x5f8bb0);
        {const C Gold=0xffc83a;H.Crest(true,19,5,11,.5,9,.24);H.Crest(true,1,-9,[](double T){return 5.+13.*FMath::Pow(1.-T,2.4);},.85,8,0,1.6,Gold,0xffe07a);H.Crest(false,-1,-11,[](double T){return 5.+13.*FMath::Pow(1.-T,2.4);},.85,8,0,1.6,Gold,0xffe07a);H.Finlets(-13.5,-35,Fine?8:4,3,Gold);}
        H.Pair(27,1.46,V(-.92,.36,.04),V(.12,0,1),20,3.6,6,.3);H.Pair(17,2.62,V(-.84,.24,-.5),V(1,0,0),9,3,5,.2);
        for(int Hd:{1,-1})Kit::Ball(M,V(-37,Hd*2,0),V(5,1.6,.9),0x3a5a74,8,4);
        H.Fork(-40,2,-50,23,-42.4,1,15,2.6,H.Back,Mix(H.Back,H.Side,.4));F.Stiff=.42;F.Swing=.62;F.Turns=.5;break;
    case 26: // sunfish: a head with fins
    {
        H.S={{50,0,0,0},{48.6,4.6,4.6,3.4},{43,14.6,13.6,6.8},{32,25,23.6,9.6},{15,30.6,30,10.8},{-3,29.6,29.4,9.6},{-17,25.6,25.4,6.8},{-27,21.6,21.6,3.8},{-33,19,19,1.8}};
        H.Side=Mix(H.Back,H.Belly,.5);H.Body(30,22,.36,.3);
        for(int I=0;I<(Fine?20:8);++I)H.Dabs(34-Noise(I,3,26)*58,.35+Noise(I,4,26)*2.2,2.+Noise(I,5,26)*1.8,2.+Noise(I,6,26)*1.6,Mix(H.Belly,0xffffff,.35));
        H.Eyes(38,1.18,4.2);H.Line({P(26,1.35),P(25,1.7)},2,Shade(H.Back,.55));
        Kit::Ball(M,V(49,0,0),V(3,3.4,3.8),Mix(H.Back,H.Belly,.4),Fine?12:7,7);Kit::Ball(M,V(51,0,-.4),V(1.4,2.2,1.6),0x54444a,8,5);
        for(int Top=1;Top>=0;--Top)
        {
            const int From=M.Pos.Num();H.Crest(Top!=0,-8,-25,[](double T){return 37.*(1.-.62*FMath::Pow(T,1.25))*(T<.02?.94:1.);},.30,Fine?9:5,0,4.2,Shade(H.Back,1.),Shade(H.Back,.78));
            H.Limb(From,{V(-16,0,Top?26.:-26.),V::ForwardVector,.42,.5,0,1.},[&](const V& Q){return (FMath::Abs(Q.Z)-24.)/40.;});
        }
        {TArray<V> Root,Tip;const int N=Fine?13:7;for(int I=0;I<N;++I){const double T=1.-2.*I/(N-1);Root.Add(V(-31.5,0,T*19.));Tip.Add(V(-42.-1.8*FMath::Cos(I*PI*.66)+6.*T*T,0,T*21.));}H.Web2(Root,Tip,V::RightVector,2.8,H.Back,Shade(H.Back,.8),2,.08);}
        H.Pair(20,1.56,V(-.62,.72,.30),V(.12,0,1),10,5,9,.6,1.6);F.Stiff=.74;F.Swing=.34;break;
    }
    case 27: // the fish of 1.2 metres: old, blue, gold underneath, and three hooks in its lip
    {
        H.S={{50,0,0,0},{48.8,5,6,5},{44,12,11,8.8},{36,19.6,14.4,11.6},{24,22,16.8,12.8},{8,19.4,17.4,12},{-8,14.8,15,9.6},{-21,9.6,9.8,6.2},{-31,6.4,6.4,3.8},{-38,5.8,5.8,2.6}};
        H.Side=Mix(H.Back,0x4f86a8,.55);H.Web=0x35617e;H.Rim=0xf0c65a;H.Body(34,24,.52,.26);
        for(int R=0;R<5;++R)for(int I=0;I<(Fine?11:5);++I){const double X=24-I*(Fine?5.4:11.)-(R%2)*2.7,A=.62+R*.30;H.Dabs(X,A,1.9*(1-I*.03),1.5,Mix(Mix(H.Side,H.Belly,.18+R*.15),0xffffff,.08));}
        H.Eyes(38.5,.98,3.3,0xffd35e);H.Line({P(42.5,.62),P(39,.52),P(34.5,.70)},1.9,0xf3e2ae,.5); // eyebrows
        H.Gill(27,.55,2.35,4.4,1.1);H.Line({P(49.5,1.66),P(45,1.82),P(39.8,2.10)},3.2,0xe8b24c);H.Line({P(49.7,1.55),P(45,1.70),P(39,1.96)},.9,0x3a2a2a,.6);
        H.Line({P(22,.98),P(14,1.24),P(9,1.18)},1.1,0xe7d3c0,.34,false);H.Line({P(19,1.36),P(12,.92)},1.,0xe7d3c0,.36,false); // a scar on one side
        for(int Hd:{1,-1})H.Arm({{V(45,Hd*4.6,-9.4),1.7,0xe8b24c},{V(45.5,Hd*7,-16),1.3,0xe8b24c},{V(40,Hd*8,-22),.4,0xf6dd9a}},V::ForwardVector,.3*Hd,1.,Hd*.6,.8,2,7);
        const double Hooks[3][2]={{47.8,1.72},{45.2,-1.86},{42.2,1.98}};const C Lines[3]={0xf4f8fa,0xff7a5c,0x8fe0c0};
        for(int I=0;I<3;++I)
        {
            const V At=H.On(Hooks[I][0],Hooks[I][1],.4);const double Hd=Hooks[I][1]>0?1:-1;
            {Kit::FSkin Steel(M,ESurf::Metal);Kit::Worm(M,Kit::Curve({{At,.42,0xc9d2d6},{At+V(1.6,Hd*2.2,-2.2),.42,0xc9d2d6},{At+V(.6,Hd*3.8,-.4),.42,0xc9d2d6},{At+V(-.4,Hd*4,3.4),.5,0xc9d2d6}},2),5);}
            H.Arm({{At+V(-.4,Hd*4,3.4),.28,Lines[I]},{At+V(-6,Hd*6,2.4+I),.28,Lines[I]},{At+V(-13,Hd*6.5,-3-I),.28,Lines[I]},{At+V(-17,Hd*5,-9),.18,Lines[I]}},V::UpVector,.4*Hd,1.4,I*1.3,1.1,3,4);
        }
        H.Crest(true,24,-1,13.5,.40,13,.40);H.Crest(true,-3,-25,11,.5,9);H.Crest(false,-8,-23,10.5,.5,8);
        H.Pair(25,1.80,V(-.80,.58,-.14),V(.15,0,1),17,5,14,.4);H.Pair(17,2.62,V(-.72,.28,-.62),V(1,0,0),12.5,4.4,8,.2);
        H.Fork(-37,5.8,-50,17,-45.5,1,13,1.7);F.Swing=.55;break;
    }
    case 28: // a left slipper
    {
        M.Surf=ESurf::Plastic;
        H.S={{50,0,0,4,0,4},{48.4,3,3,11,0,4},{41,3.4,3.4,17.5,0,3},{25,3.4,3.4,19.5,0,1},{6,3.4,3.4,16,0,-1.5},{-13,3.4,3.4,13.4,0,-1},{-32,3.4,3.4,14.6,0,0},{-45,3.4,3.4,11.6,0,0},{-50,0,0,5,0,0}};
        H.Skin(28,20,[&](double X,double A,const V& P0){return A<1.05?H.Belly:Shade(H.Back,A>2.1?.72:1.);});
        for(int I=0;I<(Fine?12:5);++I)H.Dab(38-I*(Fine?7.:16.),(I%2?.28:-.30),2.2,1.6,Mix(H.Back,H.Belly,.45));
        for(int Hd:{1,-1})Kit::Worm(M,Kit::Curve({{V(31,5,3),2.4,0xffc53d},{V(26,5+Hd*6,12),3,0xffc53d},{V(12,Hd*14.5,11),3.4,0xffc53d},{V(0,Hd*16,1),3,0xffc53d}},Fine?4:2),Fine?9:6,V(1,1,1));
        Kit::Ball(M,V(30,5,11.4),V(3.6,3.6,2.4),0xff6b5b,10,6);
        for(int I=0;I<4;++I)Kit::Lathe(M,V(-37+I*3.6,14.2-FMath::Abs(I-1.5)*.9,1.+I%2),{{2.4,-1,0xd9d2c0},{1.5,3,0xf0eadb},{.8,3,0x5a5048},{.0,2,0x3a3430}},7);
        {Kit::FSkin Weed(M,ESurf::Leaf);H.Arm({{V(-44,-8,3),1.6,0x4f8a4a},{V(-54,-12,-3),1.9,0x5d9a50},{V(-57,-15,-15),1.6,0x4f8a4a},{V(-54,-14,-25),.4,0x79b45e}},V::RightVector,.3,1.,0,.8,3,5);}
        F.Stiff=1;F.Swing=0;break;
    }
    case 29: // a torn net with corks
    {
        M.Surf=ESurf::Cloth;FRandomStream Q(71);
        auto Bag=[](double A,double B){const double W=1.+.16*FMath::Sin(A*3.+B*5.)+.1*FMath::Sin(A*5.-B*2.);return V(FMath::Cos(B)*46.*W-3.,FMath::Sin(B)*FMath::Cos(A)*21.*W,FMath::Sin(B)*FMath::Sin(A)*17.*W-3.);};
        const int Rounds=Fine?9:6,Lines=Fine?12:7;
        for(int I=0;I<Lines;++I){TArray<FKnot> Path;const double A=I*2*PI/Lines;for(int J=0;J<=(Fine?14:8);++J){const double B=.16+J*(PI-.3)/(Fine?14:8);Path.Add({Bag(A+.35*FMath::Sin(B*2.),B),1.05,J%2?H.Back:Mix(H.Back,H.Belly,.4)});}Kit::Worm(M,Path,Fine?5:4);}
        for(int I=1;I<Rounds;++I){TArray<FKnot> Path;const double B=.16+I*(PI-.3)/Rounds;for(int J=0;J<=(Fine?18:9);++J){const double A=J*2*PI/(Fine?18:9);Path.Add({Bag(A,B+.12*FMath::Sin(A*2.+I)),1.05,Mix(H.Back,H.Belly,I%2?.15:.45)});}Kit::Worm(M,Path,Fine?5:4);}
        {Kit::FSkin Dark0(M,ESurf::Leaf);Kit::Ball(M,V(-6,0,-6),V(30,12,9),0x2f6a4e,Fine?12:7,7);}
        M.Surf=ESurf::Plastic;
        for(int I=0;I<3;++I){const V At=V(34-I*31.,I==1?-15:14,13-I*2.5);Kit::FSpot Spot(M,At,FRotator(18,40+I*55.,70));Kit::Lathe(M,V(0,0,-7),{{0,0,0xff8a3d},{5.4,0,0xff8a3d},{7,3,0xff8a3d},{7,6,0xfff1dc},{7,9,0xfff1dc},{7,11,0xff8a3d},{5.4,14,0xff8a3d},{0,14,0xff8a3d}},Fine?12:8);}
        for(int I=0;I<4;++I){const double X=30-I*19.;H.Arm({{V(X,(I%2?8:-9),-16),1.,H.Back},{V(X-3,(I%2?10:-11),-26),.9,H.Belly},{V(X-7,(I%2?7:-8),-35),.4,H.Back}},V::RightVector,.25,1.,I*1.3,.7,2,4);}
        Kit::Ball(M,V(14,-18,4),V(3.6),0xffc53d,8,5);Kit::Worm(M,{{V(14,-20,5),1.,0xffe08a},{V(20,-23,8),.2,0xffe08a}},5); // somebody lives in it: a small star
        F.Stiff=1;F.Swing=0;break;
    }
    case 30: // half a rod with its reel
    {
        M.Surf=ESurf::Straw;Kit::Worm(M,{{V(-50,0,0),2.6,0xd9b17c},{V(-49,0,0),3.4,0xd9b17c},{V(-34,0,0),3,0xcfa36c},{V(-22,0,0),3.3,0xd9b17c},{V(-21,0,0),2.4,0xd9b17c}},Fine?12:7);
        M.Surf=ESurf::Plastic;Kit::Worm(M,{{V(-51,0,0),3.4,0x2f3b45},{V(-48.6,0,0),3.6,0x2f3b45}},Fine?12:7);
        Kit::Worm(M,{{V(-21,0,0),2.2,0x2f3b45},{V(-8,0,0),2.2,0x2f3b45},{V(-7,0,0),1.9,H.Back},{V(20,0,0),1.6,H.Back},{V(43,0,0),1.3,H.Back}},Fine?10:6);
        for(double X:{-4.,19.,20.8,40.})Kit::Worm(M,{{V(X,0,0),2.3,0xc8483c},{V(X+1.2,0,0),2.3,0xc8483c}},8);
        for(int I=0;I<5;++I){const double A=I*1.26;Kit::Worm(M,{{V(42,FMath::Cos(A)*.8,FMath::Sin(A)*.8),.75,0xe7c894},{V(48+3*Noise(I,1,1),FMath::Cos(A)*2.6,FMath::Sin(A)*2.6),.1,0xfff0cf}},4);}
        {Kit::FSkin Steel(M,ESurf::Metal);Kit::Worm(M,{{V(-14,0,-2),1.2,0x9aa6ac},{V(-14,0,-8),1.2,0x9aa6ac}},7);Kit::FSpot Spot(M,V(-14,0,-11.5),FRotator(0,0,90));Kit::Lathe(M,V(0,0,-4.4),{{0,0,0xb8c3c8},{6,0,0xb8c3c8},{6,1.4,0xb8c3c8},{4,1.6,0x5fb8d8},{4,7,0x5fb8d8},{6,7.2,0xb8c3c8},{6,8.8,0xb8c3c8},{0,8.8,0xb8c3c8}},Fine?14:8);}
        Kit::Worm(M,Kit::Curve({{V(-14,-5,-11.5),.8,0x39424a},{V(-14,-9,-11.5),.8,0x39424a},{V(-10,-9.6,-15),.8,0x39424a}},1),6);Kit::Ball(M,V(-9.4,-9.8,-15.8),V(1.9,1.6,1.9),0x2f3b45,8,5);
        for(double X:{8.,31.}){Kit::Pipe(M,{V(X-2,0,-1.2),V(X,0,-4.4),V(X+2,0,-1.2)},.45,0xc3ccd0,5);}
        H.Arm({{V(31,0,-4.4),.3,0xeaf6fa},{V(36,3,-12),.3,0xeaf6fa},{V(29,5,-19),.3,0xeaf6fa},{V(33,1,-26),.3,0xeaf6fa},{V(38,-2,-23),.3,0xeaf6fa},{V(34,0,-34),.2,0xeaf6fa}},V::RightVector,.2,1.,0,.8,4,4);
        F.Stiff=1;F.Swing=0;break;
    }
    default: // a red bucket
    {
        const C In=Shade(H.Back,.62);
        Kit::Lathe(M,V(0,0,-42),{{0,0,Shade(H.Back,.8)},{31,0,Shade(H.Back,.8)},{33,2,H.Back},{41,70,H.Back},{41,70,H.Back},{45,71,H.Belly},{45,78,H.Belly},{45,78,H.Belly},{41,79,H.Belly},{41,79,In},{38.5,70,In},{31,6,In},{0,6,Shade(In,.8)}},Fine?26:12);
        for(double Z:{14.,20.}){Kit::Lathe(M,V(0,0,Z-42),{{34.6+Z*.11,0,H.Belly},{36+Z*.11,1.2,H.Belly},{34.8+Z*.11,2.6,H.Belly}},Fine?26:12);}
        {Kit::FSkin Steel(M,ESurf::Metal);TArray<V> Path;for(int I=0;I<=14;++I){const double A=I*PI/14;Path.Add(V(FMath::Sin(A)*22.,FMath::Cos(A)*45.,31+FMath::Sin(A)*38.));}Kit::Pipe(M,Path,1.3,0xc3ccd0,6);}
        Kit::Worm(M,{{V(20.2,-13,65.6),2.8,0xfff4e2},{V(22.2,0,69.4),2.9,0xfff4e2},{V(20.2,13,65.6),2.8,0xfff4e2}},8);
        for(int Hd:{1,-1})Kit::Ball(M,V(0,Hd*45,31),V(4,2.4,4),H.Belly,10,6);
        {Kit::FSkin Weed(M,ESurf::Leaf);H.Arm({{V(39,14,30),2.2,0x4f8a4a},{V(46,16,24),2.6,0x5d9a50},{V(46,17,8),2.4,0x4f8a4a},{V(43,18,-8),.6,0x79b45e}},V::RightVector,.12,1.,0,.8,3,5);}
        F.Stiff=1;F.Swing=0;break;
    }
    }
}
FFishMold& FishMoldOf(int Species,bool Fine)
{
    static FFishMold Molds[2][32];auto& F=Molds[Fine][FMath::Clamp(Species,0,31)];
    if(!F.Ready)
    {
        F.Ready=true;F.M.Set(V::ZeroVector);FFishShaper H(F,Fine);ShapeFish(H,FMath::Clamp(Species,0,31));
        F.Limb.SetNumZeroed(F.M.Pos.Num());F.Share.SetNumZeroed(F.M.Pos.Num());
        F.M.Occlude(Fine?.42:.30);
        F.Bulk=FBox(F.M.Pos.GetData(),F.M.Pos.Num());
    }
    return F;
}
}

TArray<FIntPoint>& FishExhibit(){static TArray<FIntPoint> Here;return Here;}
void WarmFish(int Species){FishMoldOf(Species,true);FishMoldOf(Species,false);}
FBox FishBulk(int Species){return FishMoldOf(Species,true).Bulk;}
bool LiesFlat(int Species){return Species==10||Species==14||Species==15||Species==16||Species==17||Species==21||Species==23||Species==28;}
void DrawFish(Batch& M,int Species,const FTransform& At,double Size,const FFishPose& Q)
{
    const auto& F=FishMoldOf(Species,Q.Fine);const int N=F.M.Pos.Num(),Base=M.Pos.Num();
    // The spine, once from the side and once from above.
    constexpr int J=26;V Spot[J+1];double Cs[J+1],Sn[J+1],Cv[J+1],Sv[J+1];
    auto Lay=[&](bool Upright,double* CO,double* SO)
    {
        const bool Swims=Upright==F.Level;const double Bow=Upright?-Q.Arch:Q.Curl;double Ang[J+1];
        for(int I=0;I<=J;++I)
        {
            const double S=double(I)/J,E=.10+(S>F.Stiff?FMath::Pow((S-F.Stiff)/FMath::Max(.01,1.-F.Stiff),1.35):0.);
            Ang[I]=(Swims?Q.Wave*F.Swing*E*FMath::Sin(Q.Swim-2*PI*F.Turns*S):0.)+Bow*(S-.38);CO[I]=FMath::Cos(Ang[I]);SO[I]=FMath::Sin(Ang[I]);
        }
        constexpr int Hub=int(J*.38);const double Step=100./J;TArray<P,TInlineAllocator<J+1>> At2;At2.SetNum(J+1);At2[Hub]=P(50.-Hub*Step,0);
        for(int I=Hub+1;I<=J;++I){const double A=(Ang[I]+Ang[I-1])*.5;At2[I]=At2[I-1]-P(FMath::Cos(A),FMath::Sin(A))*Step;}
        for(int I=Hub-1;I>=0;--I){const double A=(Ang[I]+Ang[I+1])*.5;At2[I]=At2[I+1]+P(FMath::Cos(A),FMath::Sin(A))*Step;}
        return At2;
    };
    const auto Over=Lay(false,Cs,Sn),Edge=Lay(true,Cv,Sv);
    for(int I=0;I<=J;++I)Spot[I]=V(Over[I].X+Edge[I].X-(50.-I*100./J),Over[I].Y,Edge[I].Y);
    TArray<FQuat,TInlineAllocator<32>> Turns;(void)Turns;
    const FTransform Placed=FTransform(At.GetRotation(),At.GetLocation(),At.GetScale3D()*Size*.01)*M.Frame;
    M.Pos.Reserve(Base+N);M.Nrm.Reserve(Base+N);M.Ind.Reserve(M.Ind.Num()+F.M.Ind.Num());
    for(int I=0;I<N;++I)
    {
        V A=F.M.Pos[I],Nn=F.M.Nrm[I];
        if(const int L=F.Limb[I])
        {
            const auto& W=F.Limbs[L-1];const double S=F.Share[I],Way=W.Swing*S*FMath::Sin(Q.Fins*W.Rate+W.Phase-W.Lag*S);
            const double Co=FMath::Cos(Way),Si=FMath::Sin(Way);const V R=A-W.Root;
            A=W.Root+R*Co+V::CrossProduct(W.Axis,R)*Si+W.Axis*V::DotProduct(W.Axis,R)*(1-Co);
            Nn=Nn*Co+V::CrossProduct(W.Axis,Nn)*Si+W.Axis*V::DotProduct(W.Axis,Nn)*(1-Co);
        }
        else if(Q.Puff>0&&Species==12){const double B=FMath::Max(0.,1.-FMath::Square((A.X-14.)/34.));A.Y*=1.+.30*Q.Puff*B;A.Z*=1.+.34*Q.Puff*B;}
        const double S=FMath::Clamp((50.-A.X)*.01,0.,1.)*J;const int K=FMath::Min(int(S),J-1);const double T=S-K;
        const double C0=FMath::Lerp(Cs[K],Cs[K+1],T),S0=FMath::Lerp(Sn[K],Sn[K+1],T),C1=FMath::Lerp(Cv[K],Cv[K+1],T),S1=FMath::Lerp(Sv[K],Sv[K+1],T),Rest=A.X-(50.-S*100./J);
        const V Fore(C0*C1,S0*C1,S1),Left(-S0,C0,0),Up(-S1*C0,-S1*S0,C1);
        M.Pos.Add(Placed.TransformPosition(FMath::Lerp(Spot[K],Spot[K+1],T)+Fore*Rest+Left*A.Y+Up*A.Z));
        M.Nrm.Add(Placed.TransformVectorNoScale(Fore*Nn.X+Left*Nn.Y+Up*Nn.Z));
    }
    M.UV.Append(F.M.UV);M.Col.Append(F.M.Col);
    if(!M.Deform)for(int I=0;I<N;++I)M.Tangents.Add(FProcMeshTangent(V::ForwardVector,false));
    for(int I:F.M.Ind)M.Ind.Add(Base+I);
}
}
