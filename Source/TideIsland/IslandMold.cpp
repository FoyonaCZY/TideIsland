#include "IslandMold.h"

namespace Tide::Folk
{
namespace
{
// A hoop as six numbers, so centre and radii share one spline.
struct FSix
{
    double N[6];
    explicit FSix(const FHoop& H):N{H.At.X,H.At.Y,H.At.Z,H.Front,H.Back,H.Side}{}
    FSix():N{}{}
};
double Gap(const FHoop& A,const FHoop& B)
{
    const double R=FMath::Max3(FMath::Abs(A.Front-B.Front),FMath::Abs(A.Back-B.Back),FMath::Abs(A.Side-B.Side));
    return FMath::Max(.01,FMath::Sqrt(V::DistSquared(A.At,B.At)+R*R));
}
struct FSpline
{
    TConstArrayView<FHoop> H;
    TArray<double,TInlineAllocator<16>> Long;
    explicit FSpline(TConstArrayView<FHoop> In):H(In){for(int I=0;I+1<H.Num();++I)Long.Add(Gap(H[I],H[I+1]));}
    // Slope at hoop I seen from the span that starts (After) or ends there.
    FSix Slope(int I,bool After)const
    {
        const bool Broken=H[I].Hard||I==0||I+1==H.Num();
        FSix S;const FSix Here(H[I]);
        if(Broken)
        {
            const int J=After?I+1:I-1;
            const FSix There(H[J]);const double D=Long[After?I:J]*(After?1.:-1.);
            for(int K=0;K<6;++K)S.N[K]=(There.N[K]-Here.N[K])/D;
            return S;
        }
        const FSix Low(H[I-1]),High(H[I+1]);const double A=Long[I-1],B=Long[I];
        for(int K=0;K<6;++K)S.N[K]=((Here.N[K]-Low.N[K])/A*B+(High.N[K]-Here.N[K])/B*A)/(A+B);
        return S;
    }
    FHoop At(int I,double T)const
    {
        const FHoop &A=H[I],&B=H[I+1];
        const FSix P0(A),P1(B),M0=Slope(I,true),M1=Slope(I+1,false);
        const double T2=T*T,T3=T2*T,D=Long[I];
        FSix R;
        for(int K=0;K<6;++K)R.N[K]=P0.N[K]*(2*T3-3*T2+1)+M0.N[K]*D*(T3-2*T2+T)+P1.N[K]*(3*T2-2*T3)+M1.N[K]*D*(T3-T2);
        FHoop Out;
        Out.At=V(R.N[0],R.N[1],R.N[2]);Out.Front=FMath::Max(0.,R.N[3]);Out.Back=FMath::Max(0.,R.N[4]);Out.Side=FMath::Max(0.,R.N[5]);
        Out.Pow=FMath::Lerp(A.Pow,B.Pow,T);Out.Ink=FMath::Lerp(A.Ink,B.Ink,T);Out.Open=FMath::Lerp(A.Open,B.Open,T);
        if(!A.Ahead.IsZero()||!B.Ahead.IsZero())Out.Ahead=FMath::Lerp(A.Ahead.IsZero()?B.Ahead:A.Ahead,B.Ahead.IsZero()?A.Ahead:B.Ahead,T);
        return Out;
    }
};
struct FRow {FHoop H;V U,W;bool First=false;}; // First: starts after a crease, not joined to the row before it
void Rows(TConstArrayView<FHoop> H,int Most,V Ahead,TArray<FRow,TInlineAllocator<64>>& Out)
{
    if(H.Num()<2)return;
    const FSpline S(H);
    double Longest=0;for(double D:S.Long)Longest=FMath::Max(Longest,D);
    bool Fresh=true;
    for(int I=0;I+1<H.Num();++I)
    {
        const int M=FMath::Clamp(FMath::CeilToInt(Most*S.Long[I]/Longest-.05),1,Most);
        const bool Stop=I+2==H.Num()||H[I+1].Hard;
        for(int K=0;K<M+int(Stop);++K){FRow R;R.H=S.At(I,double(K)/M);R.First=Fresh&&K==0;Out.Add(R);if(K==0)Fresh=false;}
        if(Stop)Fresh=true;
    }
    V Axis=(H.Last().At-H[0].At).GetSafeNormal(UE_SMALL_NUMBER,V::UpVector),Across=V::ZeroVector;
    for(int I=0;I<Out.Num();++I)
    {
        const bool Up=I+1<Out.Num()&&!Out[I+1].First,Down=I>0&&!Out[I].First;
        const V T=((Up?Out[I+1]:Out[I]).H.At-(Down?Out[I-1]:Out[I]).H.At);
        if(T.SizeSquared()>1e-6)Axis=T.GetSafeNormal();
        const V Want=Out[I].H.Ahead.IsZero()?Ahead:Out[I].H.Ahead;
        V U=Want-Axis*V::DotProduct(Want,Axis);
        if(U.SizeSquared()<1e-3)U=(FMath::Abs(Axis.Z)<.9?V::UpVector:V::ForwardVector)-Axis*(FMath::Abs(Axis.Z)<.9?Axis.Z:Axis.X);
        U.Normalize();V W=V::CrossProduct(Axis,U);
        if(Across.IsZero()?W.Y<-.2:V::DotProduct(W,Across)<0)W=-W;
        Across=W;Out[I].U=U;Out[I].W=W;
    }
}
V Rim(const FRow& R,double A,double Lift=0)
{
    const double Cs=FMath::Cos(A),Sn=FMath::Sin(A),E=2./R.H.Pow;
    const double X=FMath::Pow(FMath::Abs(Cs),E)*FMath::Max(0.,(Cs>=0?R.H.Front:R.H.Back)+Lift)*(Cs>=0?1:-1);
    const double Y=FMath::Pow(FMath::Abs(Sn),E)*FMath::Max(0.,R.H.Side+Lift)*(Sn>=0?1:-1);
    return R.H.At+R.U*X+R.W*Y;
}
}

FHoop HoopAt(TConstArrayView<FHoop> H,double Z)
{
    const FSpline S(H);
    const bool Up=H.Last().At.Z>H[0].At.Z;
    for(int I=0;I+1<H.Num();++I)
    {
        const double A=H[I].At.Z,B=H[I+1].At.Z;
        if(FMath::Abs(A-B)<.01||(Up?Z<A||Z>B:Z>A||Z<B))continue;
        double Lo=0,Hi=1;
        for(int K=0;K<18;++K){const double T=(Lo+Hi)*.5;((S.At(I,T).At.Z<Z)==(B>A)?Lo:Hi)=T;}
        return S.At(I,(Lo+Hi)*.5);
    }
    return (Up?Z<H[0].At.Z:Z>H[0].At.Z)?H[0]:H.Last();
}
V OnHoop(const FHoop& H,double Angle,double Lift)
{
    FRow R;R.H=H;R.U=V::ForwardVector;R.W=V::RightVector;
    return Rim(R,FMath::DegreesToRadians(Angle),Lift);
}
FHoops Dome(FHoops H,double High,bool AtEnd)
{
    const int N=H.Num();if(N<2)return H;
    const FHoop E=AtEnd?H[N-1]:H[0];
    const V Out=(E.At-(AtEnd?H[N-2]:H[1]).At).GetSafeNormal(UE_SMALL_NUMBER,V::UpVector);
    static const double Angles[3]={32.,62.,90.};
    for(double A:Angles)
    {
        const double Cs=FMath::Cos(FMath::DegreesToRadians(A)),Sn=FMath::Sin(FMath::DegreesToRadians(A));
        FHoop Q=E;Q.Hard=false;Q.At=E.At+Out*High*Sn;Q.Front*=Cs;Q.Back*=Cs;Q.Side*=Cs;
        if(AtEnd)H.Add(Q);else H.Insert(Q,0);
    }
    return H;
}

int FMold::Add(const V& At,double Light,double Clear)
{
    FPoint Q;
    V W=Frame.TransformPosition(At);if(Squeeze)W=Squeeze(W);
    Q.At=FVector3f(W);
    const FLinearColor K=Clay::RGB(Ink);
    Q.Ink=FVector3f(K.R,K.G,K.B)*float(Light);
    Q.Open=float(FMath::Clamp(Open*Clear,0.,1.));Q.Sway=float(Sway);Q.Slot=uint8(Slot);Q.Surf=uint8(Surf);
    if(Rig)Q.Rig=Rig(W);else {Q.Rig.A=Q.Rig.B=Q.Rig.D=Skull;}
    return Out.Points.Add(Q);
}
void FMold::Finish(int Point,int Corner)
{
    // Outwards is whichever way makes the volume positive.
    FVector3f Mid=FVector3f::ZeroVector;for(int I=Point;I<Out.Points.Num();++I)Mid+=Out.Points[I].At;
    Mid/=float(FMath::Max(1,Out.Points.Num()-Point));
    double Volume=0;
    for(int I=Corner;I<Out.Faces.Num();I+=3)
    {
        const FVector3f A=Out.Points[Out.Faces[I]].At,B=Out.Points[Out.Faces[I+1]].At,D=Out.Points[Out.Faces[I+2]].At;
        Volume+=FVector3f::DotProduct(A-Mid,FVector3f::CrossProduct(B-A,D-A));
    }
    if(Volume<0)for(int I=Corner;I<Out.Faces.Num();I+=3)Swap(Out.Faces[I+1],Out.Faces[I+2]);
    TArray<FVector3f> Sum;Sum.SetNumZeroed(Out.Points.Num()-Point);
    for(int I=Corner;I<Out.Faces.Num();I+=3)
    {
        const int A=Out.Faces[I],B=Out.Faces[I+1],D=Out.Faces[I+2];
        const FVector3f N=FVector3f::CrossProduct(Out.Points[B].At-Out.Points[A].At,Out.Points[D].At-Out.Points[A].At);
        Sum[A-Point]+=N;Sum[B-Point]+=N;Sum[D-Point]+=N;
    }
    for(int I=0;I<Sum.Num();++I)Out.Points[Point+I].Out=Sum[I].GetSafeNormal(1e-12f,FVector3f::UpVector);
}
void FMold::Press(FMark From,TFunctionRef<double(const V&)> Push)
{
    if(From.Point>=Out.Points.Num())return;
    for(int I=From.Point;I<Out.Points.Num();++I){auto& Q=Out.Points[I];const double K=Push(V(Q.At));if(K==0)continue;Q.At+=Q.Out*float(K);Q.Ink*=float(FMath::Clamp(1.+K*.13,.80,1.06));}
    Finish(From.Point,From.Corner);
}
void FMold::Loft(TConstArrayView<FHoop> H,int Sides,int Most,V Ahead)
{
    TArray<FRow,TInlineAllocator<64>> R;Rows(H,Along(Most),Ahead,R);
    if(R.Num()<2)return;
    const int P0=Out.Points.Num(),F0=Out.Faces.Num(),N=Around(Sides);
    TArray<TPair<int,bool>,TInlineAllocator<64>> Start; // first point, single
    auto Pole=[](const FHoop& Q){return FMath::Max3(Q.Front,Q.Back,Q.Side)<.08;};
    for(const auto& Q:R)
    {
        const bool Single=Pole(Q.H);
        Start.Add({Out.Points.Num(),Single});
        if(Single)Add(Q.H.At,Q.H.Ink,Q.H.Open);
        else for(int K=0;K<N;++K)Add(Rim(Q,2*PI*K/N),Q.H.Ink,Q.H.Open);
    }
    for(int I=0;I+1<R.Num();++I)if(!R[I+1].First)
    {
        const auto A=Start[I],B=Start[I+1];
        for(int K=0;K<N;++K)
        {
            const int L=(K+1)%N;
            if(A.Value&&B.Value)break;
            if(A.Value)Face(A.Key,B.Key+K,B.Key+L);
            else if(B.Value)Face(A.Key+L,A.Key+K,B.Key);
            else {Face(A.Key+K,B.Key+K,B.Key+L);Face(A.Key+K,B.Key+L,A.Key+L);}
        }
    }
    for(int End:{0,R.Num()-1})if(!Start[End].Value)
    {
        const int Middle=Add(R[End].H.At,R[End].H.Ink,R[End].H.Open*.8);
        for(int K=0;K<N;++K){const int A=Start[End].Key+K,B=Start[End].Key+(K+1)%N;if(End)Face(B,A,Middle);else Face(Middle,A,B);}
    }
    Finish(P0,F0);
}
void FMold::Grid(TConstArrayView<V> Points,TConstArrayView<double> Light,TConstArrayView<double> Clear,int Tall,int Wide,bool Closed)
{
    // One point more than the grid needs: it comes first and closes the sheet at the top.
    const bool Pole=Points.Num()==Tall*Wide+1;
    const int P0=Out.Points.Num(),F0=Out.Faces.Num(),G0=P0+int(Pole);
    for(int I=0;I<Points.Num();++I)Add(Points[I],Light.IsValidIndex(I)?Light[I]:1.,Clear.IsValidIndex(I)?Clear[I]:1.);
    if(Pole)for(int K=0;K<(Closed?Wide:Wide-1);++K)Face(P0,G0+K,G0+(K+1)%Wide);
    for(int I=0;I+1<Tall;++I)for(int K=0;K<(Closed?Wide:Wide-1);++K)
    {
        const int L=(K+1)%Wide,A=G0+I*Wide;
        Face(A+K,A+Wide+K,A+Wide+L);Face(A+K,A+Wide+L,A+L);
    }
    Finish(P0,F0);
}
void FMold::Shell(TConstArrayView<FHoop> H,double From,double To,double Thick,int Sides,int Most,V Ahead)
{
    TArray<FRow,TInlineAllocator<64>> R;Rows(H,Along(Most),Ahead,R);
    if(R.Num()<2)return;
    const int N=Lod==0?Sides:Lod==1?FMath::Max(3,Sides*6/10):FMath::Max(2,Sides*3/10);
    From=FMath::DegreesToRadians(From);To=FMath::DegreesToRadians(To);
    TArray<V> Points;TArray<double> Light,Clear;int Tall=0;
    auto Line=[&](const FRow& Q,bool Tuck)
    {
        for(int K=-1;K<=N+1;++K)
        {
            const double A=FMath::Lerp(From,To,FMath::Clamp(double(K)/N,0.,1.));
            Points.Add(Rim(Q,A,Tuck||K<0||K>N?-Thick:0));Light.Add(Q.H.Ink);Clear.Add(Q.H.Open);
        }
        ++Tall;
    };
    Line(R[0],true);
    for(const auto& Q:R)if(!Q.First||&Q==&R[0])Line(Q,false);
    Line(R.Last(),true);
    Grid(Points,Light,Clear,Tall,N+3,false);
}
void FMold::Patch(TConstArrayView<FHoop> Body,double From,double To,double Low,double High,double Lift,int Sides)
{
    FHoops H;const int N=High-Low>9?3:2;
    for(int I=0;I<=N;++I){FHoop Q=HoopAt(Body,FMath::Lerp(Low,High,double(I)/N));Q.Front+=Lift;Q.Back+=Lift;Q.Side+=Lift;Q.Hard=false;Q.Ink=Q.Open=1;H.Add(Q);}
    Shell(H,From,To,Lift+.8,Sides,1);
}
void FMold::Ball(V At,V R,int Sides,int Rings,FRotator Turn)
{
    const int P0=Out.Points.Num(),F0=Out.Faces.Num(),N=Around(Sides),M=Lod==0?Rings:Lod==1?FMath::Max(3,Rings*6/10):FMath::Max(2,Rings*4/10);
    const FQuat Q=Turn.Quaternion();
    const int Low=Add(At+Q.RotateVector(V(0,0,-R.Z)),1,1);
    for(int J=1;J<M;++J)
    {
        const double L=-PI*.5+PI*J/M;
        for(int K=0;K<N;++K){const double A=2*PI*K/N;Add(At+Q.RotateVector(V(R.X*FMath::Cos(L)*FMath::Cos(A),R.Y*FMath::Cos(L)*FMath::Sin(A),R.Z*FMath::Sin(L))),1,1);}
    }
    const int Top=Add(At+Q.RotateVector(V(0,0,R.Z)),1,1);
    for(int K=0;K<N;++K)
    {
        const int L=(K+1)%N;
        Face(Low,Low+1+L,Low+1+K);
        for(int J=0;J+2<M;++J){const int A=Low+1+J*N;Face(A+K,A+L,A+N+L);Face(A+K,A+N+L,A+N+K);}
        Face(Low+1+(M-2)*N+K,Low+1+(M-2)*N+L,Top);
    }
    Finish(P0,F0);
}
void FMold::Cord(TConstArrayView<V> Path,double R0,double R1,int Sides,int Most)
{
    if(Path.Num()<2)return;
    if(R1<0)R1=R0;
    // Lay the hoops across the plane the cord runs in, so loops never twist.
    V Plane=V::ZeroVector;for(int I=1;I+1<Path.Num();++I)Plane+=V::CrossProduct(Path[I]-Path[I-1],Path[I+1]-Path[I]);
    if(Plane.SizeSquared()<1e-4)
    {
        const V D=(Path.Last()-Path[0]).GetSafeNormal();
        Plane=FMath::Abs(D.X)<.6?V::ForwardVector:FMath::Abs(D.Z)<.6?V::UpVector:V::RightVector;
    }
    FHoops H;
    for(int I=0;I<Path.Num();++I)H.Add(Disc(Path[I],FMath::Lerp(R0,R1,double(I)/(Path.Num()-1))));
    const bool Loop=Path.Num()>3&&Path[0].Equals(Path.Last(),.01);
    if(!Loop&&Lod<2){H=Dome(MoveTemp(H),R1,true);H=Dome(MoveTemp(H),R0,false);}
    Loft(H,Sides,Most,Plane.GetSafeNormal());
}
void FMold::Lock(TConstArrayView<V> Path,double Wide,double Thick,double Tip,V Middle,int Sides,int Most,double Root)
{
    FHoops H;const int N=Path.Num()-1;
    for(int I=0;I<=N;++I)
    {
        const double T=double(I)/N;
        const double W=T<.4?FMath::Lerp(Root,1.,FMath::SmoothStep(0.,.4,T)):FMath::Lerp(1.,Tip,FMath::Pow((T-.4)/.6,1.5));
        FHoop Q=Hoop(Path[I],Thick*W,Thick*.45*W,Wide*W,2,FMath::Lerp(.93,1.06,T),FMath::Lerp(.82,1.,FMath::Min(1.,T*2.2)));
        Q.Ahead=(Path[I]-Middle).GetSafeNormal(UE_SMALL_NUMBER,V::ForwardVector);H.Add(Q);
    }
    if(Tip<.3){FHoop Q=H.Last();Q.At+=(H.Last().At-H[H.Num()-2].At).GetSafeNormal()*Wide*Tip*1.6;Q.Front=Q.Back=Q.Side=0;H.Add(Q);}
    Loft(H,Sides,Most);
}
void FMold::Block(V At,V Size,double Bevel,FRotator Turn)
{
    const int P0=Out.Points.Num(),F0=Out.Faces.Num();
    const FQuat Q=Turn.Quaternion();const V H=Size*.5;
    Bevel=FMath::Min(Bevel,FMath::Min3(H.X,H.Y,H.Z)*.9);
    // Three points at every corner, one per side.
    int Id[2][2][2][3];
    for(int X=0;X<2;++X)for(int Y=0;Y<2;++Y)for(int Z=0;Z<2;++Z)for(int A=0;A<3;++A)
    {
        const V Side(X?1:-1,Y?1:-1,Z?1:-1);
        V Point=Side*(H-V(Bevel));Point[A]=Side[A]*H[A];
        Id[X][Y][Z][A]=Add(At+Q.RotateVector(Point),1,1);
    }
    auto Quad=[&](int A,int B,int D,int E){Face(A,B,D);Face(A,D,E);};
    for(int S=0;S<2;++S)
    {
        // Wind each pair of opposite sides the same way round when seen from outside.
        auto Side=[&](int A,int B,int D,int E){if(S)Quad(A,B,D,E);else Quad(E,D,B,A);};
        Side(Id[S][0][0][0],Id[S][1][0][0],Id[S][1][1][0],Id[S][0][1][0]);
        Side(Id[1][S][0][1],Id[0][S][0][1],Id[0][S][1][1],Id[1][S][1][1]);
        Side(Id[0][0][S][2],Id[1][0][S][2],Id[1][1][S][2],Id[0][1][S][2]);
    }
    for(int S=0;S<2;++S)for(int T=0;T<2;++T)
    {
        auto Edge=[&](int A,int B,int D,int E){if(S==T)Quad(A,B,D,E);else Quad(E,D,B,A);};
        Edge(Id[S][T][0][0],Id[S][T][0][1],Id[S][T][1][1],Id[S][T][1][0]);
        Edge(Id[0][S][T][1],Id[0][S][T][2],Id[1][S][T][2],Id[1][S][T][1]);
        Edge(Id[S][0][T][2],Id[S][0][T][0],Id[S][1][T][0],Id[S][1][T][2]);
    }
    for(int X=0;X<2;++X)for(int Y=0;Y<2;++Y)for(int Z=0;Z<2;++Z)
    {
        const int* I=Id[X][Y][Z];
        if((X+Y+Z)%2)Face(I[0],I[1],I[2]);else Face(I[0],I[2],I[1]);
    }
    Finish(P0,F0);
}

// ---------------------------------------------------------------- rigging
static FRig Two(int A,int B,double T){FRig R;R.A=uint8(A);R.B=uint8(B);R.D=uint8(B);R.WA=float(1.-FMath::SmoothStep(0.,1.,T));R.WB=1.f-R.WA;return R;}
static double Part(double X,double A,double B){return FMath::Clamp((X-A)/(B-A),0.,1.);}
FRig TorsoRig(const V& A)
{
    if(A.Z<79)return Two(Pelvis,Waist,Part(A.Z,71,79));
    return Two(Waist,Chest,Part(A.Z,83,93));
}
FRig NeckRig(const V& A)
{
    if(A.Z<117.5)return Two(Chest,Neck,Part(A.Z,111,117.5));
    return Two(Neck,Skull,Part(A.Z,119,125));
}
FRigger ArmRig(int Side)
{
    return [Side](const V& A)->FRig
    {
        const V S=Rest::Shoulder(Side),E=Rest::Elbow(Side),W=Rest::Wrist(Side);
        const int Half=Side<0?ShoulderL:ShoulderR,Upper=Half+1,Bend=Half+2,Lower=Half+3,Hand=Half+4;
        const V Up=(E-S).GetSafeNormal(),Down=(W-E).GetSafeNormal();
        const double T=V::DotProduct(A-S,Up),Q=V::DotProduct(A-E,Down),L=V::Dist(S,E),M=V::Dist(E,W);
        if(V::DotProduct(A-E,Up)<0)
        {
            if(T<1)return Two(Chest,Half,Part(T,-6,1));
            if(T<L*.62)return Two(Half,Upper,Part(T,1,7.5));
            return Two(Upper,Bend,Part(T,L-5.5,L));
        }
        if(Q<M*.6)return Two(Bend,Lower,Part(Q,0,5.5));
        return Two(Lower,Hand,Part(Q,M-3.5,M+2));
    };
}
FRigger LegRig(int Side)
{
    return [Side](const V& A)->FRig
    {
        const int Upper=Side<0?ThighL:ThighR,Bend=Upper+1,Lower=Upper+2,Foot=Upper+3;
        const double K=Rest::Knee(Side).Z;
        if(A.Z>K+9)return Two(Upper,Pelvis,Part(A.Z,55,67));
        if(A.Z>K)return Two(Bend,Upper,Part(A.Z,K,K+6));
        if(A.Z>16)return Two(Lower,Bend,Part(A.Z,K-6,K));
        return Two(Foot,Lower,Part(A.Z,5.5,11));
    };
}
FRig SkirtRig(const V& A)
{
    // The hem follows whichever thigh is behind it, the waistband bends with the shirt over it.
    if(A.Z>70)return TorsoRig(A);
    const double Down=FMath::SmoothStep(0.,1.,Part(-A.Z,-62,-44))*.92,Side=Part(A.Y,-13,13);
    FRig R;R.A=ThighL;R.B=ThighR;R.D=Pelvis;
    R.WA=float(Down*(1-Side));R.WB=float(Down*Side);
    return R;
}
}
