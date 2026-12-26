#include "IslandBuildProps.h"

namespace Tide::Clay::Kit
{
// ---------------------------------------------------------------- solids

C Vary(C K,int I,int J,int Seed,double Amount){return Shade(K,1.+(Noise(I,J,Seed)-.5)*2.*Amount);}

void Face(Batch& M,V A,V B,V D,V E,C KA,C KB,C KD,C KE)
{
    const V N=(V::CrossProduct(B-A,D-A)+V::CrossProduct(D-A,E-A)).GetSafeNormal();
    if(N.IsNearlyZero())return;
    const int I=M.Vertex(A,N,KA);M.Vertex(B,N,KB);M.Vertex(D,N,KD);M.Vertex(E,N,KE);
    M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);
}

void Soft(Batch& M,V Center,V Size,C K,FRotator Rot,double Bevel)
{
    const V H=Size.GetAbs()*.5;
    // Flat faces, and the turn happens on the bevel alone. Big blocks get a wider one, so that it still shows from afar.
    const double Thin=FMath::Min3(H.X,H.Y,H.Z),R=FMath::Min(Bevel*(1.+FMath::Clamp((Thin-9.)/40.,0.,.8)),Thin*.62);
    const FQuat Q=Rot.Quaternion();const bool Turned=!Rot.IsZero();
    const TGuardValue<V> Along(M.Grain,M.Surf==ESurf::Wood&&M.Grain.IsZero()?Q.RotateVector(H.X>=H.Y&&H.X>=H.Z?V::ForwardVector:H.Y>=H.Z?V::RightVector:V::UpVector):M.Grain);   // boards run along their length
    const int Base=M.Pos.Num();
    static constexpr double Corner[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};
    for(int A=0;A<3;++A)for(int S=0;S<2;++S)for(int I=0;I<4;++I)
    {
        const int J=(A+1)%3,L=(A+2)%3;const double Sign=S?1.:-1.;
        V P0,N;
        P0[A]=Sign*H[A];P0[J]=Corner[I][0]*(H[J]-R);P0[L]=Corner[I][1]*(H[L]-R);
        N[A]=Sign;N[J]=Corner[I][0]*.05;N[L]=Corner[I][1]*.05;
        if(Turned){P0=Q.RotateVector(P0);N=Q.RotateVector(N);}
        M.Vertex(Center+P0,N.GetSafeNormal(),Shade(K,A==2?(S?1.03:.82):A==1?.97:1.));
    }
    // Each corner owns one vertex per face; edges and corners only stitch those together.
    auto At=[&](int A,int S,double SJ,double SL){return Base+(A*2+S)*4+(SL<0?(SJ<0?0:1):(SJ>0?2:3));};
    for(int A=0;A<3;++A)for(int S=0;S<2;++S)
    {
        const int I=Base+(A*2+S)*4;
        if(S){M.TriangleIndex(I,I+1,I+2);M.TriangleIndex(I,I+2,I+3);}
        else {M.TriangleIndex(I,I+2,I+1);M.TriangleIndex(I,I+3,I+2);}
    }
    for(int A=0;A<2;++A)for(int B=A+1;B<3;++B)for(int S=0;S<2;++S)for(int T=0;T<2;++T)
    {
        const double SA=S?1:-1,SB=T?1:-1;
        auto OnA=[&](double E){const int J=(A+1)%3;return At(A,S,J==B?SB:E,J==B?E:SB);};
        auto OnB=[&](double E){const int J=(B+1)%3;return At(B,T,J==A?SA:E,J==A?E:SA);};
        const int P0=OnA(-1),P1=OnA(1),P2=OnB(1),P3=OnB(-1);
        if((B==(A+1)%3)==(S==T)){M.TriangleIndex(P0,P2,P1);M.TriangleIndex(P0,P3,P2);}
        else {M.TriangleIndex(P0,P1,P2);M.TriangleIndex(P0,P2,P3);}
    }
    for(int X=0;X<2;++X)for(int Y=0;Y<2;++Y)for(int Z=0;Z<2;++Z)
    {
        const double SX=X?1:-1,SY=Y?1:-1,SZ=Z?1:-1;
        const int A=At(0,X,SY,SZ),B=At(1,Y,SZ,SX),D=At(2,Z,SX,SY);
        if(SX*SY*SZ>0)M.TriangleIndex(A,B,D);else M.TriangleIndex(A,D,B);
    }
}

// A rounded rectangle as a ring of points: Off grows or shrinks it, corners stay concentric.
struct FRounded
{
    double X,Y,R;V Mid;int Arc;
    FRounded(V Lo,V Hi,double Round,int Steps):X((Hi.X-Lo.X)*.5),Y((Hi.Y-Lo.Y)*.5),R(FMath::Min3(Round,X,Y)),Mid((Lo.X+Hi.X)*.5,(Lo.Y+Hi.Y)*.5,0),Arc(Steps){}
    int Num() const {return 4*(Arc+1);}
    V At(int I,double Off,double Z,V& Dir) const
    {
        const int Q=I/(Arc+1)%4;const double Radius=FMath::Max(R+Off,.4);
        Dir=Rad((Q+double(I%(Arc+1))/Arc)*PI*.5);
        return Mid+V((Q==0||Q==3?1:-1)*(X+Off-Radius),(Q<2?1:-1)*(Y+Off-Radius),Z)+Dir*Radius;
    }
};
// Steps for a quarter circle, so that it leaves the true curve by no more than a third of a centimetre.
static int CornerSteps(const Batch& M,double R,int Least){return M.Deform||M.Plain||!M.Detail?Least:FMath::Clamp(FMath::CeilToInt(FMath::Sqrt(FMath::Max(0.,R*M.Frame.GetScale3D().X))*.82),Least,9);}
void RoundBox(Batch& M,V Lo,V Hi,double Round,double Bevel,C Side,C Top,int Arc)
{
    Arc=CornerSteps(M,FMath::Min3(Round,(Hi.X-Lo.X)*.5,(Hi.Y-Lo.Y)*.5),Arc);
    const FRounded Plan(Lo,Hi,Round,Arc);const int N=Plan.Num(),Base=M.Pos.Num();
    const double B=FMath::Min3(Bevel,(Hi.Z-Lo.Z)*.45,FMath::Min(Plan.X,Plan.Y)*.5);
    // The shoulder is a quarter circle, with as many steps as it is wide.
    const int Steps=CornerSteps(M,B,1),Rings=Steps+2;
    for(int Ring=0;Ring<Rings;++Ring)
    {
        const double A=Ring?(Ring-1)*PI*.5/Steps:0,Out=FMath::Cos(A),Up=FMath::Sin(A);
        for(int I=0;I<N;++I)
        {
            V Dir;const V At=Plan.At(I,Ring?B*(Out-1.):0,Ring?Hi.Z-B+B*Up:Lo.Z,Dir);
            M.Vertex(At,(Dir*Out+V(0,0,Up)).GetSafeNormal(),Ring==0?Shade(Side,.95):Mix(Side,Top,Up*Up));
        }
    }
    const int Crown=Rings-1;
    for(int Ring=0;Ring<Crown;++Ring)for(int I=0;I<N;++I)
    {
        const int A=Base+Ring*N+I,D=Base+Ring*N+(I+1)%N;M.TriangleIndex(A,D,D+N);M.TriangleIndex(A,D+N,A+N);
    }
    const int Mid=M.Vertex(V(Plan.Mid.X,Plan.Mid.Y,Hi.Z),V::UpVector,Top);
    for(int I=0;I<N;++I)M.TriangleIndex(Mid,Base+Crown*N+I,Base+Crown*N+(I+1)%N);
    if(Lo.Z>14)
    {
        // Anything that hangs needs an underside.
        const int Low=M.Vertex(V(Plan.Mid.X,Plan.Mid.Y,Lo.Z),-V::UpVector,Shade(Side,.72));
        for(int I=0;I<N;++I){V Dir;const V At=Plan.At(I,0,Lo.Z,Dir);M.Vertex(At,-V::UpVector,Shade(Side,.74));}
        for(int I=0;I<N;++I)M.TriangleIndex(Low,Low+1+(I+1)%N,Low+1+I);
    }
}
void Skirt(Batch& M,V Lo,V Hi,double Round,C Low,C High,int Arc)
{
    const FRounded Plan(Lo,Hi,Round,CornerSteps(M,FMath::Min3(Round,(Hi.X-Lo.X)*.5,(Hi.Y-Lo.Y)*.5),Arc));const int N=Plan.Num(),Base=M.Pos.Num();
    for(int Ring=0;Ring<2;++Ring)for(int I=0;I<N;++I){V Dir;const V At=Plan.At(I,0,Ring?Hi.Z:Lo.Z,Dir);M.Vertex(At,Dir,Ring?High:Low);}
    for(int I=0;I<N;++I){const int A=Base+I,D=Base+(I+1)%N;M.TriangleIndex(A,D,D+N);M.TriangleIndex(A,D+N,A+N);}
}
void Loop(Batch& M,V Lo,V Hi,double Round,double Out,double In,C Side,C Top)
{
    const FRounded Plan(Lo,Hi,Round,CornerSteps(M,FMath::Min3(Round,(Hi.X-Lo.X)*.5,(Hi.Y-Lo.Y)*.5),3));const int N=Plan.Num();
    const double Off[4]={Out,Out,-In,-In},Z[4]={Lo.Z,Hi.Z,Hi.Z,Lo.Z};
    for(int Part=0;Part<4;++Part)
    {
        const int Base=M.Pos.Num(),Next=(Part+1)%4;const C K=Part==1?Top:Part==3?Shade(Side,.72):Side;
        for(int Ring=0;Ring<2;++Ring)for(int I=0;I<N;++I)
        {
            V Dir;const V At=Plan.At(I,Off[Ring?Next:Part],Z[Ring?Next:Part],Dir);
            M.Vertex(At,Part==0?Dir:Part==1?V::UpVector:Part==2?-Dir:-V::UpVector,K);
        }
        for(int I=0;I<N;++I){const int A=Base+I,D=Base+(I+1)%N;M.TriangleIndex(A,D,D+N);M.TriangleIndex(A,D+N,A+N);}
    }
}

// ---------------------------------------------------------------- profiles
// Sills, drips, plinths, copings and gutters are all one thing: a cross-section pushed along a line. Points are (out, up), from the back
// at the top, outwards and down. Every face stays flat, so an edge is an edge.

static C Lit(C K,double Up){return Shade(K,Up>.4?1.04:Up<-.3?.72:.97);}
void Moulding(Batch& M,const FFace& F,double A0,double A1,TArrayView<const P> T,C K,bool Caps)
{
    const int N=T.Num();if(N<2||A1-A0<.3)return;
    for(int I=0;I+1<N;++I)
    {
        const P D=(T[I+1]-T[I]).GetSafeNormal();if(D.IsNearlyZero())continue;const V Out=F.N*-D.Y+V::UpVector*D.X;const C Tint=Lit(K,D.X);
        const int J=M.Vertex(F.At(A0,T[I+1].Y,T[I+1].X),Out,Tint);M.Vertex(F.At(A1,T[I+1].Y,T[I+1].X),Out,Tint);M.Vertex(F.At(A1,T[I].Y,T[I].X),Out,Tint);M.Vertex(F.At(A0,T[I].Y,T[I].X),Out,Tint);
        M.TriangleIndex(J,J+1,J+2);M.TriangleIndex(J,J+2,J+3);
    }
    if(Caps)for(int End=0;End<2;++End)
    {
        const V Out=End?F.U:-F.U;const int J=M.Pos.Num();for(const P& Q:T)M.Vertex(F.At(End?A1:A0,Q.Y,Q.X),Out,Shade(K,.94));
        for(int I=1;I+1<N;++I)if(End)M.TriangleIndex(J,J+I,J+I+1);else M.TriangleIndex(J,J+I+1,J+I);
    }
}
void Corner(Batch& M,V Mid,double From,double Round,TArrayView<const P> T,C K,int Fan)
{
    // The same profile taken round an upright edge. Mid is the centre of the rounding, From the angle it starts at.
    const double Bit=PI*.5/Fan;
    for(int I=0;I+1<T.Num();++I)
    {
        const P D=(T[I+1]-T[I]).GetSafeNormal();if(D.IsNearlyZero())continue;const int B=M.Pos.Num();const C Tint=Lit(K,D.X);
        for(int Row=0;Row<2;++Row)for(int J=0;J<=Fan;++J){const V Dir=Rad(From+J*Bit);const P& Q=T[Row?I:I+1];M.Vertex(Mid+Dir*(Round+Q.X)+V(0,0,Q.Y),(Dir*-D.Y+V(0,0,D.X)).GetSafeNormal(),Tint);}
        for(int J=0;J<Fan;++J){const int A=B+J,E=B+Fan+1+J;M.TriangleIndex(A,A+1,E+1);M.TriangleIndex(A,E+1,E);}
    }
}
void Band(Batch& M,V Lo,V Hi,double Round,TArrayView<const P> T,C K)
{
    // And all the way round a building. Heights count from Lo.Z, points further in than the wall are negative.
    const FRounded Plan(Lo,Hi,Round,CornerSteps(M,FMath::Min3(Round,(Hi.X-Lo.X)*.5,(Hi.Y-Lo.Y)*.5),2));const int N=Plan.Num();
    for(int I=0;I+1<T.Num();++I)
    {
        const P D=(T[I+1]-T[I]).GetSafeNormal();if(D.IsNearlyZero())continue;const int B=M.Pos.Num();const C Tint=Lit(K,D.X);
        for(int Row=0;Row<2;++Row)for(int J=0;J<N;++J){V Dir;const P& Q=T[Row?I:I+1];const V At=Plan.At(J,Q.X,Lo.Z+Q.Y,Dir);M.Vertex(At,(Dir*-D.Y+V(0,0,D.X)).GetSafeNormal(),Tint);}
        for(int J=0;J<N;++J){const int A=B+J,E=B+(J+1)%N;M.TriangleIndex(A,E,E+N);M.TriangleIndex(A,E+N,A+N);}
    }
}
void Lap(Batch& M,V A,V B,double Wide,double High,C K)
{
    // A flat strip lying on something: the lap of a roofing sheet, a cover strip, a cable duct.
    const V Dir=(B-A).GetSafeNormal2D(),Over(-Dir.Y,Dir.X,0);const int I=M.Pos.Num();const double W[4]={-.5,-.5,.5,.5},In=FMath::Min(Wide*.2,High);
    for(int End=0;End<2;++End)for(int J=0;J<4;++J){const bool Up=J==1||J==2;const V Q=(End?B:A)+Over*(W[J]*Wide+(Up?(J==1?In:-In):0))+V(0,0,Up?High:0);M.Vertex(Q,(V::UpVector+Over*(J<2?-.35:.35)*(Up?.4:1.6)).GetSafeNormal(),Up?K:Shade(K,.8));}
    for(int J=0;J<3;++J){M.TriangleIndex(I+J,I+4+J,I+5+J);M.TriangleIndex(I+J,I+5+J,I+1+J);}
}
void Frame(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Wide,double D0,double D1,double Bevel,C K)
{
    Pillow(M,F,A0,A0+Wide,Z0,Z1,D0,D1,Bevel,K);Pillow(M,F,A1-Wide,A1,Z0,Z1,D0,D1,Bevel,K);
    Pillow(M,F,A0+Wide,A1-Wide,Z1-Wide,Z1,D0,D1,Bevel,Shade(K,1.02));Pillow(M,F,A0+Wide,A1-Wide,Z0,Z0+Wide,D0,D1,Bevel,Shade(K,1.02));
}
void Rosette(Batch& M,const FFace& F,double A,double Z,double D,double R,double High,C K,C Top,int Seg)
{
    // A round thing standing out from a wall: a vent, a lamp plate, a knob.
    Seg=M.Detail?Rounded(M,R,Seg):Seg;const int I=M.Pos.Num();
    for(int Row=0;Row<3;++Row)for(int J=0;J<Seg;++J){const double T=J*2*PI/Seg;const V Dir=F.U*FMath::Cos(T)+V::UpVector*FMath::Sin(T);M.Vertex(F.At(A,Z,D+(Row?High:0))+Dir*(Row==2?R*.9:R),Row==2?F.N:(Dir+F.N*(Row?.4:0)).GetSafeNormal(),Row==2?Top:K);}
    for(int Row=0;Row<2;++Row)for(int J=0;J<Seg;++J){const int A0=I+Row*Seg+J,B0=I+Row*Seg+(J+1)%Seg;M.TriangleIndex(A0,B0,B0+Seg);M.TriangleIndex(A0,B0+Seg,A0+Seg);}
    const int Mid=I+Seg*2;for(int J=1;J+1<Seg;++J)M.TriangleIndex(Mid,Mid+J,Mid+J+1);
}

void Lathe(Batch& M,V At,TArrayView<const FTurn> T,int Seg,V Stretch)
{
    const int N=T.Num();if(N<2)return;double Widest=0;for(const auto& Q:T)Widest=FMath::Max(Widest,Q.R);
    Seg=M.Detail?Rounded(M,Widest*FMath::Max(Stretch.X,Stretch.Y),Seg):FMath::Min(Seg,7);   // Detail 0 is for things on balconies and shelves
    auto Lean=[&](int I){return P(T[I+1].Z-T[I].Z,T[I].R-T[I+1].R).GetSafeNormal();};
    auto Same=[&](int I){return I>=0&&I+1<N&&FMath::Abs(T[I].R-T[I+1].R)<.01&&FMath::Abs(T[I].Z-T[I+1].Z)<.01;};
    int Before=-1;
    for(int I=0;I<N;++I)
    {
        P Dir=P::ZeroVector;
        if(I+1<N&&!Same(I))Dir+=Lean(I);
        if(I>0&&!Same(I-1))Dir+=Lean(I-1);
        Dir=Dir.GetSafeNormal();
        const int Ring=M.Pos.Num();
        for(int J=0;J<Seg;++J)
        {
            const V Out=Rad(J*2*PI/Seg);
            M.Vertex(At+V(Out.X*T[I].R,Out.Y*T[I].R,T[I].Z)*Stretch,(V(Out.X*Dir.X,Out.Y*Dir.X,Dir.Y)/Stretch).GetSafeNormal(),T[I].K);
        }
        if(Before>=0&&!Same(I-1))for(int J=0;J<Seg;++J)
        {
            const int A=Before+J,B=Before+(J+1)%Seg,D=Ring+(J+1)%Seg,E=Ring+J;
            if(T[I-1].R>.01)M.TriangleIndex(A,B,D);
            if(T[I].R>.01)M.TriangleIndex(A,D,E);
        }
        Before=Ring;
    }
}

void Worm(Batch& M,TArrayView<const FKnot> T,int Seg,V Squash)
{
    const int N=T.Num();if(N<2)return;double Widest=0;for(const auto& Q:T)Widest=FMath::Max(Widest,Q.R);Seg=M.Detail?Rounded(M,Widest,Seg):FMath::Min(Seg,6);
    auto Same=[&](int I){return I>=0&&I+1<N&&(T[I+1].At-T[I].At).SizeSquared()<1e-4;};
    V Side=V::ZeroVector,Last=V::ZeroVector;int Before=-1;
    for(int I=0;I<N;++I)
    {
        int Low=I-1,High=I+1;while(Low>=0&&Same(Low))--Low;while(High<N&&Same(High-1))++High;
        const V Fore=High<N?T[High].At-T[I].At:V::ZeroVector,Aft=Low>=0?T[I].At-T[Low].At:V::ZeroVector;
        const V Dir=(Fore.GetSafeNormal()+Aft.GetSafeNormal()).GetSafeNormal();
        if(I==0)Side=V::CrossProduct(FMath::Abs(Dir.Z)>.9?V::RightVector:V::UpVector,Dir).GetSafeNormal();
        else Side=FQuat::FindBetweenNormals(Last,Dir).RotateVector(Side);
        Last=Dir;const V Over=V::CrossProduct(Dir,Side);
        const double Run=Fore.Size()+Aft.Size(),Lean=Run>.01?((High<N?T[High].R:T[I].R)-(Low>=0?T[Low].R:T[I].R))/Run:0;
        const int Ring=M.Pos.Num();
        for(int J=0;J<Seg;++J)
        {
            const double A=(J+.5)*2*PI/Seg;const V Out=Side*FMath::Cos(A)+Over*FMath::Sin(A);
            M.Vertex(T[I].At+Out*T[I].R*Squash,T[I].R<.3?(Lean>0?-Dir:Dir):(Out/Squash-Dir*Lean).GetSafeNormal(),Shade(T[I].K,.94+.09*Out.Z));
        }
        if(Before>=0&&!Same(I-1))for(int J=0;J<Seg;++J)
        {
            const int A=Before+J,B=Before+(J+1)%Seg,D=Ring+(J+1)%Seg,E=Ring+J;
            M.TriangleIndex(A,B,D);M.TriangleIndex(A,D,E);
        }
        Before=Ring;
    }
}

TArray<FKnot> Curve(std::initializer_list<FKnot> Given,int Between)
{
    const FKnot* T=Given.begin();const int N=int(Given.size());TArray<FKnot> Out;Out.Reserve(N*(Between+1));
    for(int I=0;I+1<N;++I)for(int J=0;J<=Between;++J)
    {
        const double U=double(J)/(Between+1);const FKnot& A=T[FMath::Max(0,I-1)],&B=T[I],&D=T[I+1],&E=T[FMath::Min(N-1,I+2)];
        const V Q=.5*((2*B.At)+(D.At-A.At)*U+(2*A.At-5*B.At+4*D.At-E.At)*U*U+(3*B.At-A.At-3*D.At+E.At)*U*U*U);
        Out.Add({Q,FMath::Max(.2,FMath::Lerp(B.R,D.R,FMath::InterpEaseInOut(0.,1.,float(U),1.6f))),Mix(B.K,D.K,U)});
    }
    Out.Add(T[N-1]);return Out;
}

// Bends instead of kinks: every sharp corner of a path gets a small arc of its own, as if the pipe had been bent.
static bool Bent(TArrayView<const V> Path,double R,TArray<V,TInlineAllocator<48>>& Out)
{
    const int N=Path.Num();bool Any=false;Out.Add(Path[0]);
    for(int I=1;I+1<N;++I)
    {
        const V A=Path[I-1]-Path[I],B=Path[I+1]-Path[I];const double La=A.Size(),Lb=B.Size();if(La<.1||Lb<.1){Out.Add(Path[I]);continue;}
        const double Turn=-V::DotProduct(A,B)/(La*Lb);if(Turn>.9||Turn<-.985){Out.Add(Path[I]);continue;}
        const double Back=FMath::Min3(La*.42,Lb*.42,R*(Turn>.5?2.4:3.2));const V P0=Path[I]+A/La*Back,P1=Path[I]+B/Lb*Back;const int Bits=Turn>.5?2:3;
        for(int J=0;J<=Bits;++J){const double T=double(J)/Bits;Out.Add(FMath::Lerp(FMath::Lerp(P0,Path[I],T),FMath::Lerp(Path[I],P1,T),T));}Any=true;
    }
    Out.Add(Path[N-1]);return Any;
}
void Pipe(Batch& M,TArrayView<const V> Path,double R,C K,int Seg,double End)
{
    TArray<V,TInlineAllocator<48>> Smooth0;if(Path.Num()>2&&Seg>3&&M.Detail&&!M.Deform&&Bent(Path,FMath::Max(R,End),Smooth0))Path=MakeArrayView(Smooth0);
    const int N=Path.Num();if(N<2)return;
    if(End<0)End=R;
    if(Seg>3)Seg=Rounded(M,FMath::Max(R,End),FMath::Max(Seg,5));
    V Side=V::ZeroVector,Last=V::ZeroVector;int Before=-1;
    const TGuardValue<V> Along(M.Grain,M.Surf==ESurf::Wood&&M.Grain.IsZero()?(Path[N-1]-Path[0]).GetSafeNormal():M.Grain);
    for(int I=0;I<N;++I)
    {
        const V Dir=((I+1<N?Path[I+1]-Path[I]:V::ZeroVector).GetSafeNormal()+(I>0?Path[I]-Path[I-1]:V::ZeroVector).GetSafeNormal()).GetSafeNormal();
        if(I==0)Side=V::CrossProduct(FMath::Abs(Dir.Z)>.9?V::RightVector:V::UpVector,Dir).GetSafeNormal();
        else Side=FQuat::FindBetweenNormals(Last,Dir).RotateVector(Side);   // projecting instead collapses on U shapes
        Last=Dir;
        const V Over=V::CrossProduct(Dir,Side);
        const double Radius=FMath::Lerp(R,End,double(I)/(N-1));
        const int Ring=M.Pos.Num();
        for(int J=0;J<Seg;++J)
        {
            const double A=(J+.5)*2*PI/Seg;const V Out=Side*FMath::Cos(A)+Over*FMath::Sin(A);
            M.Vertex(Path[I]+Out*Radius,Out,Out.Z<-.5?Shade(K,.88):K);
        }
        if(Before>=0)for(int J=0;J<Seg;++J)
        {
            const int A=Before+J,B=Before+(J+1)%Seg,D=Ring+(J+1)%Seg,E=Ring+J;
            M.TriangleIndex(A,B,D);M.TriangleIndex(A,D,E);
        }
        Before=Ring;
    }
}
void Rod(Batch& M,V A,V B,double R,C K,int Seg,double End){const V Ends[2]={A,B};Pipe(M,MakeArrayView(Ends,2),R,K,Seg,End);}
void Cord(Batch& M,V A,V B,double Drop,double R,C K,int Steps)
{
    TArray<V,TInlineAllocator<12>> Path;
    for(int I=0;I<=Steps;++I){const double T=double(I)/Steps;Path.Add(FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T)));}
    Pipe(M,Path,R,K,3);
}
void Sweep(Batch& M,TArrayView<const V> Path,double Wide,double High,C Side,C Top)
{
    const int N=Path.Num();if(N<2)return;
    const int Base=M.Pos.Num();
    for(int I=0;I<N;++I)
    {
        const V Dir=(Path[FMath::Min(I+1,N-1)]-Path[FMath::Max(I-1,0)]).GetSafeNormal();
        const V Across=V::CrossProduct(V::UpVector,Dir).GetSafeNormal(),Up=V::CrossProduct(Dir,Across)*High;
        const V N0=Up.GetSafeNormal(),L=Path[I]-Across*Wide*.5,R=Path[I]+Across*Wide*.5;
        M.Vertex(L,(-Across-N0*.2).GetSafeNormal(),Shade(Side,.9));M.Vertex(L+Up,(-Across+N0*.35).GetSafeNormal(),Side);
        M.Vertex(L+Up,(N0-Across*.35).GetSafeNormal(),Top);M.Vertex(R+Up,(N0+Across*.35).GetSafeNormal(),Top);
        M.Vertex(R+Up,(Across+N0*.35).GetSafeNormal(),Side);M.Vertex(R,(Across-N0*.2).GetSafeNormal(),Shade(Side,.9));
        M.Vertex(R,-N0,Shade(Side,.72));M.Vertex(L,-N0,Shade(Side,.72));
        if(I)for(int J=0;J<8;J+=2){const int A=Base+(I-1)*8+J,B=Base+I*8+J;M.TriangleIndex(A,B,B+1);M.TriangleIndex(A,B+1,A+1);}
    }
    for(int End:{0,N-1})
    {
        const int I=Base+End*8;const V L=M.Pos[I],LU=M.Pos[I+1],R=M.Pos[I+5],RU=M.Pos[I+4];
        const V Out=M.Frame.InverseTransformVectorNoScale(End?V::CrossProduct(R-L,LU-L):V::CrossProduct(LU-L,R-L)).GetSafeNormal();
        const int J=M.Pos.Num();for(const V& Q:{L,R,RU,LU})M.Vertex(M.Frame.InverseTransformPosition(Q),Out,Shade(Side,.95));
        if(End){M.TriangleIndex(J,J+1,J+2);M.TriangleIndex(J,J+2,J+3);}else {M.TriangleIndex(J,J+2,J+1);M.TriangleIndex(J,J+3,J+2);}
    }
}
void Flap(Batch& M,V A,V B,V D,V E,C K,double SwayTop,double SwayLow)
{
    const V N=V::CrossProduct(B-A,D-A).GetSafeNormal();const double Old=M.Sway;
    for(int Turn=0;Turn<2;++Turn)
    {
        const int I=M.Pos.Num();
        for(int Row=0;Row<3;++Row)
        {
            const double T=Row*.5;M.Sway=FMath::Lerp(SwayTop,SwayLow,T);
            const C Tint=Shade(K,(Turn?.9:1.)*(1.03-T*.07));
            M.Vertex(FMath::Lerp(A,E,T),Turn?-N:N,Tint);M.Vertex(FMath::Lerp(B,D,T),Turn?-N:N,Tint);
        }
        for(int Row=0;Row<2;++Row)
        {
            const int Q=I+Row*2;
            if(Turn){M.TriangleIndex(Q,Q+3,Q+1);M.TriangleIndex(Q,Q+2,Q+3);}
            else {M.TriangleIndex(Q,Q+1,Q+3);M.TriangleIndex(Q,Q+3,Q+2);}
        }
    }
    M.Sway=Old;
}

void Ball(Batch& M,V At,V Radius,C K,int Seg,int Rings){M.Oval(At,Radius,K,Seg,Rings);}
void Spark(Batch& M,V At,double R,C K)
{
    const V Ends[6]={V(1,0,0),V(0,1,0),V(-1,0,0),V(0,-1,0),V(0,0,1),V(0,0,-1)};const int I=M.Pos.Num();
    for(const V& Q:Ends)M.Vertex(At+Q*R,Q,K);
    for(int J=0;J<4;++J){M.TriangleIndex(I+4,I+J,I+(J+1)%4);M.TriangleIndex(I+5,I+(J+1)%4,I+J);}
}

// ---------------------------------------------------------------- site

static FLook LookOf(int Style,int Block)
{
    static constexpr C Blocks[3]={Blush,Lemon,SkyBlue};
    switch(Style)
    {
    case 1:
    {
        const C Accent=Blocks[(Block+1)%3];
        return {EWall::Render,Blocks[Block],EWall::Render,White,White,White,Accent,White};
    }
    case 2:return {EWall::Concrete,Concrete,EWall::Sheet,0x3f4b55,Ink,Ink,0xffb23d,0x36424b};
    case 3:return {EWall::Board,Panel,EWall::Render,White,White,White,0x3f9b8c,White};
    case 4:return {EWall::Brick,Clinker,EWall::Sheet,0x343e47,0x262f37,0x262f37,0x262f37,0x2f3942};
    default:return {EWall::Render,White,EWall::Render,Teal,0x2b5f66,Teal,Teal,White};
    }
}
static TArray<FUse>& UseBook();
FSite::FSite(Batch& B,const FTIPlace& Site,int IslandId,int KindId):M(B),Place(Site),Root(B.Frame),Kind(KindId),Island(IslandId)
{
    // Everything random hangs on the cell, so the placement ghost shows exactly the building one gets.
    Seed=(Site.Cell.X*7919+Site.Cell.Y*104729+KindId*389+17)&0xfffffff;Level=FMath::Clamp(Site.Level,1,3);Style=FMath::Clamp(Site.Style,0,int(CountStyles)-1);
    HX=HalfOf(KindId).X*Unit;HY=HalfOf(KindId).Y*Unit;
    UseBook().Reset();Side=(Site.Cell.X+Site.Cell.Y)&1?1:-1;Look=LookOf(Style,Brand(3));
    if(Site.Hours>0&&!Site.Upgrade)
    {
        const int Total=KindId<CountKinds?Plans[KindId].Hours:FMath::Max(5,Site.Hours);
        Progress(1.-double(Site.Hours)/FMath::Max(1,Total));
    }
}
double FSite::Lift(double X,double Y) const
{
    const V Turned=FRotator(0,Place.Turn*90.,0).RotateVector(V(X,Y,0))/Unit;const P Centre=Kind<CountKinds?MiddleOf(Place):Pt(Place.Cell);
    const int Site0=Kind<CountKinds?Plans[Kind].Site:int(OnLand);if(Site0==OnWater||Site0==OnQuay||(Kind==Pier&&Coast(Island,Centre)<.6))return Ground(Island,Centre+P(Turned.X,Turned.Y))-DeckZ;
    return Ground(Island,Centre+P(Turned.X,Turned.Y))-Ground(Island,Centre)-2.;
}
void FSite::Lamp(V At,C Paint,double Power){if(Done())Life.Lamps.Add({Root.InverseTransformPosition(M.Frame.TransformPosition(At)),Paint,Power});}
void FSite::Blink(V At,double R0,C Paint,double Phase){if(Done())Life.Blinks.Add({Root.InverseTransformPosition(M.Frame.TransformPosition(At)),R0*M.Frame.GetScale3D().X,Paint,Phase});}
void FSite::Vent(V At,int VentKind,double Size){if(Done())Life.Vents.Add({Root.InverseTransformPosition(M.Frame.TransformPosition(At)),Size,VentKind});}
void FSite::Indoors(int From,double Bright)
{
    // Dim by day, bright and warm after dark: the Glow surface does the switching.
    for(int I=From;I<M.Pos.Num();++I)
    {
        auto& K=M.Col[I];const double T=.62*Bright;
        K.R=uint8(FMath::Min(255.,K.R*T*1.06));K.G=uint8(FMath::Min(255.,K.G*T));K.B=uint8(FMath::Min(255.,K.B*T*.92));
        M.UV[I].X=double(uint8(ESurf::Glow));
    }
}

// ---------------------------------------------------------------- signs and light

void Spokes(Batch& M,V Mid,double R0,double R1,double Z,int Count,double Wide,C K,double Drop)
{
    for(int I=0;I<Count;++I)
    {
        const double A=(I+.5)*2*PI/Count;const V D=Rad(A),W=Rad(A+PI*.5,Wide*.5),O=Mid+V(0,0,Z+.3);Face(M,O+D*R0-W,O+D*R1-W,O+D*R1+W,O+D*R0+W,K);
        if(Drop>0){const FFace F{Mid+D*(R1+.3),Rad(A+PI*.5),D};PlateOn(M,F,-Wide*.5,Wide*.5,Z-Drop,Z,0,Shade(K,.9));}
    }
}
void GlassRail(Batch& M,V Lo,V Hi,double Round,C Clear,C Rail,int Skip)
{
    // Panes stand in a shoe, a tube runs along the top, two clips hold every joint, a streak of sky lies on the glass.
    Loop(M,Lo,V(Hi.X,Hi.Y,Hi.Z),Round,0,2,Clear,Mix(Clear,White,.5));Band(M,V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,0),Round,{P(-3,.4),P(-2.4,3),P(-.4,3.8),P(2,3),P(2.6,.4),P(1.4,-1)},Rail);Band(M,V(Lo.X,Lo.Y,Lo.Z),V(Hi.X,Hi.Y,0),Round,{P(.2,4.4),P(1.8,4),P(1.8,-1)},Shade(Rail,.86));
    const double High=Hi.Z-Lo.Z;for(int Dir=0;Dir<4;++Dir)
    {
        if(Skip>>Dir&1)continue;double Len;const FFace F=SideOf(Lo,Hi,Dir,&Len);const double Run=Len-Round*2;if(Run<30)continue;const int N=FMath::Max(1,FMath::RoundToInt(Run/64));
        for(int I=0;I<=N;++I)
        {
            const double A=Round+Run*I/N;PlateOn(M,F,A-.7,A+.7,4,High,.35,Shade(Clear,.62));if(M.Detail)for(double Z:{High*.3,High*.78})PlateOn(M,F,A-3,A+3,Z-2,Z+2,.7,Shade(Rail,.72));
            if(I<N&&(I*7+Dir*3)%4!=1){const double B=A+Run/N*(.16+.2*((I*5+Dir)%3)*.5),W=Run/N*.18;Face(M,F.At(B,5,.3),F.At(B+W,5,.3),F.At(B+W+High*.42,High-1,.3),F.At(B+High*.42,High-1,.3),Mix(Clear,White,.42));}
        }
    }
}
TArray<P> Rounded2(std::initializer_list<P> Corners,double R,int Steps)
{
    // A polygon with its corners taken off by arcs. Corners run counter-clockwise.
    const P* Q=Corners.begin();const int N=int(Corners.size());TArray<P> Out;Out.Reserve(N*(Steps+1));
    for(int I=0;I<N;++I){const P A=(Q[(I+N-1)%N]-Q[I]).GetSafeNormal(),B=(Q[(I+1)%N]-Q[I]).GetSafeNormal();const P P0=Q[I]+A*R,P1=Q[I]+B*R;for(int J=0;J<=Steps;++J){const double T=double(J)/Steps;Out.Add(FMath::Lerp(FMath::Lerp(P0,Q[I],T),FMath::Lerp(Q[I],P1,T),T));}}
    return Out;
}
void Cushion(Batch& M,const FFace& F,TArrayView<const P> T,double D0,double D1,double Edge,C Side,C Top,bool Both)
{
    // An outline with thickness and round shoulders: rice balls, badges, keys. Counter-clockwise, no dents.
    const int N=T.Num();if(N<3)return;P Mid(0,0);for(const P& Q:T)Mid+=Q/N;const int Steps=M.Detail?4:2,Base=M.Pos.Num();int Rings=0;
    auto Ring=[&](double In,double D,double Out,double Up,C K){for(int I=0;I<N;++I){const P Way=T[I]-Mid;const double L=FMath::Max(.1,Way.Size());const P Q=Mid+Way*FMath::Max(0.,1.-In/L);const P E=(T[(I+1)%N]-T[(I+N-1)%N]).GetSafeNormal();const V Nn=(F.U*E.Y-V::UpVector*E.X)*Out+F.N*Up;M.Vertex(F.At(Q.X,Q.Y,D),Nn.GetSafeNormal(),K);}++Rings;};
    if(Both)for(int I=0;I<=Steps;++I){const double A=PI*.5*(1.-double(I)/Steps);Ring(Edge*(1-FMath::Cos(A)),D0+Edge*(1-FMath::Sin(A)),FMath::Cos(A),-FMath::Sin(A),Mix(Side,Top,FMath::Sin(A)));}else Ring(0,D0,1,0,Side);
    for(int I=0;I<=Steps;++I){const double A=PI*.5*I/Steps;Ring(Edge*(1-FMath::Cos(A)),D1-Edge*(1-FMath::Sin(A)),FMath::Cos(A),FMath::Sin(A),Mix(Side,Top,FMath::Sin(A)));}
    for(int R=0;R+1<Rings;++R)for(int I=0;I<N;++I){const int A=Base+R*N+I,B=Base+R*N+(I+1)%N;M.TriangleIndex(A,B,B+N);M.TriangleIndex(A,B+N,A+N);}
    const int Front0=Base+(Rings-1)*N;for(int I=1;I+1<N;++I)M.TriangleIndex(Front0,Front0+I,Front0+I+1);if(Both)for(int I=1;I+1<N;++I)M.TriangleIndex(Base,Base+I+1,Base+I);
}
void SignIcon(Batch& M,const FFace& F,double A,double Z,double D,double Size,int Icon,C K)
{
    const double U=Size*.5,Thick=M.Detail?FMath::Clamp(Size*.045,.5,3.2):0;   // A runs right to left for someone looking at the wall, so X is flipped. The figure is cut from board that thick
    auto Cut=[&](const P* Q,int N,C T,double Up)
    {
        double Area=0;for(int J=0;J<N;++J){const P& R=Q[(J+1)%N];Area-=Q[J].X*R.Y-R.X*Q[J].Y;}
        const int I=M.Pos.Num();for(int J=0;J<N;++J)M.Vertex(F.At(A-Q[J].X*U,Z+Q[J].Y*U,D+Up+Thick),F.N,T);
        for(int J=1;J+1<N;++J)if(Area>0)M.TriangleIndex(I,I+J,I+J+1);else M.TriangleIndex(I,I+J+1,I+J);   // either way round
        if(Thick>0&&Up<=0)for(int J=0;J<N;++J){const P& P0=Q[Area>0?J:(J+1)%N],&P1=Q[Area>0?(J+1)%N:J];Face(M,F.At(A-P0.X*U,Z+P0.Y*U,D),F.At(A-P1.X*U,Z+P1.Y*U,D),F.At(A-P1.X*U,Z+P1.Y*U,D+Thick),F.At(A-P0.X*U,Z+P0.Y*U,D+Thick),Shade(T,.72));}
    };
    auto Rect=[&](double X,double Y,double W,double H,C T){const P Q[4]={{X-W*.5,Y-H*.5},{X+W*.5,Y-H*.5},{X+W*.5,Y+H*.5},{X-W*.5,Y+H*.5}};Cut(Q,4,T,T==K?0:.35);};
    auto Fan=[&](std::initializer_list<P> Points,C T,double Up=0){Cut(Points.begin(),int(Points.size()),T,Up);};
    auto Disc=[&](double X,double Y,double R,C T,double Up=0,double Tall=1)
    {
        P Q[24];const int N=FMath::Clamp(FMath::CeilToInt(3.4*FMath::Sqrt(R*U)),10,24);for(int J=0;J<N;++J)Q[J]=P(X-FMath::Cos(J*2*PI/N)*R,Y+FMath::Sin(J*2*PI/N)*R*Tall);Cut(Q,N,T,Up);
    };
    switch(Icon)
    {
    case 1:Fan({{-.5,.35},{-.34,-.75},{.34,-.75},{.5,.35}},K);Rect(0,.45,1.16,.16,K);Rect(.16,.78,.1,.55,K);break;                                   // drink
    case 2:Disc(-.42,0,.42,K);Disc(0,.1,.5,K);Disc(.42,0,.42,K);Rect(0,-.28,1.5,.42,K);break;                                                       // loaf
    case 3:Disc(-.12,0,.62,K,0,.55);Fan({{.38,0},{.85,-.42},{.85,.42}},K);Disc(-.45,.08,.08,White,.5);break;                                        // fish
    case 4:Rect(0,-.2,1.2,1.,K);Rect(0,-.2,.2,1.02,White);Disc(-.26,.5,.24,K,0,.7);Disc(.26,.5,.24,K,0,.7);break;                                    // gift
    case 5:Fan({{0,.95},{-.55,-.05},{-.5,-.55},{0,-.85},{.5,-.55},{.55,-.05},{.28,.25}},K);Fan({{0,.25},{-.24,-.3},{0,-.66},{.24,-.3}},Yellow,.5);break; // flame
    case 6:Fan({{-.9,-.5},{.9,-.5},{.9,-.2},{.35,-.12},{.1,.2},{.2,.55},{.5,.5},{.1,.85},{-.4,.5},{-.65,0}},K);break;                               // wave
    case 7:Rect(0,0,.44,1.4,K);Rect(0,0,1.4,.44,K);break;                                                                                            // clinic cross
    case 8:Rect(0,0,1.3,1.1,K);Rect(0,0,.22,1.1,Shade(K,.7));break;                                                                                  // parcel
    case 9:Fan({{.12,.95},{-.5,-.12},{-.04,-.12},{-.14,-.95},{.5,.16},{.04,.16}},K);break;                                                          // bolt
    case 10:for(int I=0;I<4;++I)Rect(-.6+I*.4,-.5+I*.18,.24,.5+I*.36,K);break;                                                                       // signal bars
    case 11:Disc(-.32,.25,.38,K);Disc(.32,.25,.38,K);Fan({{-.66,.1},{0,-.8},{.66,.1},{0,.4}},K);break;                                              // heart
    case 12:Rect(-.2,0,1.,.34,K);Fan({{.25,-.6},{.95,0},{.25,.6}},K);break;                                                                          // arrow
    case 13:Rect(0,-.22,.5,1.1,K);Fan({{-.36,.3},{.36,.3},{.2,.86},{-.2,.86}},K);Rect(0,-.8,.1,.4,Panel);break;                                       // ice lolly
    case 14:Disc(-.42,.62,.18,K);Rect(-.42,-.02,.4,.9,K);Disc(.42,.62,.18,K);Fan({{.42,.44},{.1,-.4},{.74,-.4}},K);Rect(.42,-.55,.26,.5,K);break;    // restroom
    case 15:for(int I=0;I<3;++I){const double T=I*PI/3,X=FMath::Cos(T),Q=FMath::Sin(T);Fan({{-X*.9+Q*.08,-Q*.9-X*.08},{X*.9+Q*.08,Q*.9-X*.08},{X*.9-Q*.08,Q*.9+X*.08},{-X*.9-Q*.08,-Q*.9+X*.08}},K);for(double E:{-1.,1.})Disc(X*E*.62,Q*E*.62,.16,K);}break;   // snowflake
    case 16:Fan({{.9,0},{.45,.78},{-.45,.78},{-.9,0},{-.45,-.78},{.45,-.78}},K);Fan({{.6,0},{.3,.52},{-.3,.52},{-.6,0},{-.3,-.52},{.3,-.52}},White,.5);Fan({{.42,0},{.21,.36},{-.21,.36},{-.42,0},{-.21,-.36},{.21,-.36}},K,1.);break; // honeycomb
    case 17:Rect(0,-.14,.86,1.42,K);Fan({{-.36,.58},{-.98,.2},{-.76,-.16},{-.36,.06}},K);Fan({{.36,.06},{.76,-.16},{.98,.2},{.36,.58}},K);Disc(0,.6,.2,White,.5,.7);break;   // T-shirt
    case 18:Fan({{0,.95},{-.36,.3},{-.52,-.2},{-.4,-.6},{0,-.8},{.4,-.6},{.52,-.2},{.36,.3}},K);break;                                               // drop
    case 19:Rect(0,-.42,1.4,.5,K);Fan({{-.5,.02},{.5,.02},{0,.86}},K);break;                                                                         // upload, pick-up
    case 20:for(int I=0;I<5;++I){const double T=PI*.5+I*2*PI/5;auto Q=[](double R,double A){return P(FMath::Cos(A)*R,FMath::Sin(A)*R);};Fan({{0,0},Q(.42,T-PI/5),Q(.98,T),Q(.42,T+PI/5)},K);}break;   // star
    case 21:Disc(-.4,-.55,.3,K,0,.8);Disc(.42,-.4,.3,K,0,.8);Rect(-.17,.12,.13,1.3,K);Rect(.65,.27,.13,1.3,K);Fan({{-.23,.62},{.71,.78},{.71,.98},{-.23,.82}},K);break;             // music
    case 22:Fan({{-.2,.3},{-.08,.42},{.72,-.62},{.52,-.8}},Panel);Fan({{-.86,.3},{-.2,.96},{.16,.62},{-.5,-.06}},K);break;                          // hammer
    case 23:Disc(0,-.08,.56,K,0,1.28);break;                                                                                                         // egg
    case 24:Fan({{-.7,-.7},{-.5,.2},{.1,.7},{.8,.8},{.7,.1},{.2,-.5}},K);Rect(-.02,-.02,.08,.9,White);break;                                         // leaf
    case 26:Fan({{-.95,-.1},{.95,-.1},{.62,-.62},{-.62,-.62}},K);Rect(-.06,.14,.96,.36,K);Rect(.12,.44,.4,.26,K);Rect(-.3,.6,.14,.5,K);Fan({{-1.,-.78},{-.5,-.7},{0,-.78},{.5,-.7},{1.,-.78},{1.,-.9},{-1.,-.9}},K);break;   // ferry
    case 25:Disc(-.36,-.3,.42,K);Disc(.38,-.26,.4,K);Disc(0,.36,.42,Shade(K,1.12),.4);Disc(-.36,-.22,.12,Shade(K,.6),.5);Disc(.38,-.18,.12,Shade(K,.6),.5);Disc(0,.44,.12,Shade(K,.6),.8);break;   // berries
    default:break;
    }
}
void LightBox(FSite& S,const FFace& F,double A,double Z,double W,double H,C K,C Edge,int Icon)
{
    if(!S.Done())return;
    Batch& M=S.M;const FRotator Turn(0,F.Yaw(),0);
    {
        // Case, the lip that holds the lit sheet, a lid on hinges, two brackets that carry it off the wall.
        const FSkin Shell(M,ESurf::Plastic);Soft(M,F.At(A,Z,8),V(W,12,H),Edge,Turn,2.2);Frame(M,F,A-W*.5+1.4,A+W*.5-1.4,Z-H*.5+1.4,Z+H*.5-1.4,2.6,13.6,16.4,.8,Shade(Edge,.93));Pillow(M,F,A-W*.5+6,A+W*.5-6,Z+H*.5-.2,Z+H*.5+1,3,12,.4,Shade(Edge,.86));
        for(double E:{-.32,.32}){Pillow(M,F,A+W*E-3,A+W*E+3,Z-H*.5-7,Z+H*.5+6,-.4,2.4,.6,Steel);Pillow(M,F,A+W*E-2,A+W*E+2,Z-H*.5-2.6,Z-H*.5,0,12,.5,Steel);}
        Pipe(M,{F.At(A+W*.5-5,Z-H*.5,5),F.At(A+W*.5-5,Z-H*.5-6,5),F.At(A+W*.5-5,Z-H*.5-8,-1)},.9,Ink,4);
    }
    {const FSkin Shine(M,ESurf::Glow);Pillow(M,F,A-W*.5+3.8,A+W*.5-3.8,Z-H*.5+3.8,Z+H*.5-3.8,13,14.6,.8,K);if(Icon)SignIcon(M,F,A,Z,14.8,FMath::Min(W,H)*.80,Icon,White);}
}
void Neon(Batch& M,TArrayView<const V> Path,double R,C K){const FSkin Shine(M,ESurf::Glow);Pipe(M,Path,R,K,5);}
void StringLights(FSite& S,V A,V B,double Drop,int Count,C K)
{
    if(!S.Done())return;Batch& M=S.M;const int From=M.Pos.Num();{const FSkin Wire(M,ESurf::Plastic,.15);Cord(M,A,B,Drop,1.3,Rubber,6);}
    const FSkin Shine(M,ESurf::Glow,.15);
    for(int I=0;I<Count;++I){const double T=(I+.5)/Count;Spark(M,FMath::Lerp(A,B,T)-V(0,0,Drop*4*T*(1-T)+5.5),5.2,K);}
    if(Notes)Notes->Strings.Add({From,M.Pos.Num()});
}
void Sconce(FSite& S,const FFace& F,double A,double Z,C K)
{
    if(!S.Done())return;Batch& M=S.M;const FRotator Turn(0,F.Yaw(),0);{const FSkin Shell(M,ESurf::Plastic);Soft(M,F.At(A,Z,5),V(8,9,18),K,Turn,2);}
    const FSkin Shine(M,ESurf::Glow);for(double E:{-1.,1.}){Soft(M,F.At(A,Z+E*10.5,5.5),V(7,8,4),LampWarm,Turn,1);const int I=M.Vertex(F.At(A,Z+E*13,.7),F.N,Mix(LampWarm,K,.15));for(double Q:{-1.,1.})M.Vertex(F.At(A+Q*E*9,Z+E*34,.7),F.N,Mix(LampWarm,0x6d5c48,.45));M.TriangleIndex(I,I+2,I+1);}
}
void Fascia(FSite& S,V Lo,V Hi,double Out,std::initializer_list<C> Bands,double Round)
{
    if(!S.Done()||!Bands.size())return;const double Step=(Hi.Z-Lo.Z)/double(Bands.size());double Z=Lo.Z;
    // The middle band is a light box, the others are painted metal, so the shop glows without burning out.
    // Folded trims keep the bands apart, the lengths meet in joints, a flashing closes it at the top.
    {
        Batch& M=S.M;const FSkin Metal0(M,ESurf::Plastic);const double High=Hi.Z-Lo.Z;int J=0;for(const C& K:Bands){(void)K;if(J++)Band(M,V(Lo.X,Lo.Y,Lo.Z+Step*(J-1)),V(Hi.X,Hi.Y,0),Round,{P(Out-.2,.9),P(Out+1.1,.6),P(Out+1.1,-.6),P(Out-.2,-.9)},Mix(*(Bands.begin()+J-1),White,.35));}
        Band(M,V(Lo.X,Lo.Y,Hi.Z),V(Hi.X,Hi.Y,0),Round,{P(-2,2.6),P(Out+1.2,1.4),P(Out+1.8,.8),P(Out+1.8,-1.8),P(Out-.2,-2.2)},Shade(*(Bands.end()-1),1.06));Band(M,Lo,V(Hi.X,Hi.Y,0),Round,{P(Out-.2,1.8),P(Out+1.2,1.4),P(Out+1.2,-1.4),P(Out-1,-1.4)},Shade(*Bands.begin(),.9));
        const FSkin Dark0(M,ESurf::Paint);for(int Dir=0;Dir<4;++Dir){double Len;const FFace F=SideOf(Lo,Hi,Dir,&Len);const int N=FMath::Max(1,FMath::RoundToInt(Len/118));for(int I0=0;I0<N;++I0){const double A=Len*(I0+.5)/N;int Q=0;for(const C& K:Bands){PlateOn(M,F,A-.6,A+.6,Step*Q+1.4,Step*(Q+1)-1.4,Out+.25,Shade(K,.6));++Q;}for(double Up:{High*.2,High*.8})for(double E:{-3.6,3.6})PlateOn(M,F,A+E-.7,A+E+.7,Up-.7,Up+.7,Out+.3,0x7f8a8e);}}
    }
    int I=0;for(const C& K:Bands){const FSkin Shell(S.M,Bands.size()>2&&I++==int(Bands.size())/2&&S.Place.Online?ESurf::Glow:ESurf::Plastic);Loop(S.M,V(Lo.X,Lo.Y,Z),V(Hi.X,Hi.Y,Z+Step),Round,Out,6,K,Shade(K,1.02));Z+=Step;}
}

// ---------------------------------------------------------------- ground and building work

void Pad(FSite& S,double X0,double X1,double Y0,double Y1,C K,ESurf Surf,double Ragged)
{
    Batch& M=S.M;const FSkin Skin0(M,Surf);const int N=Ragged>0?26:12;const int I=M.Pos.Num();
    const double CX=(X0+X1)*.5,CY=(Y0+Y1)*.5,HX=(X1-X0)*.5,HY=(Y1-Y0)*.5;
    TArray<V,TInlineAllocator<736>> Point;auto Wavy=[&](double A){return FMath::Sin(A*3+S.Seed%7)*.46+FMath::Sin(A*5+S.Seed%11)*.34+FMath::Sin(A*11+S.Seed%5)*.20;};
    for(int X=0;X<=N;++X)for(int Y=0;Y<=N;++Y)
    {
        double U=2.*X/N-1,W=2.*Y/N-1;const double Edge=FMath::Max(FMath::Abs(U),FMath::Abs(W)),Len=FMath::Sqrt(U*U+W*W);
        const double Pull=Len>.01?FMath::Lerp(1.,Edge/Len,(Ragged>0?.42:.09)*Edge*Edge):1.;U*=Pull;W*=Pull;
        // The rim moves with the ring inside it, so the ragged edge never folds over itself.
        const double Wave=Ragged>0?Wavy(FMath::Atan2(W,U))*Ragged*FMath::Pow(FMath::Min(Edge,double(N-2)/N),2.):0;
        const bool Rim=X==0||Y==0||X==N||Y==N;
        // The rim folds straight down, so the pad has a crisp kerb instead of a ramp.
        const double In=Rim?1.:X==1||Y==1||X==N-1||Y==N-1?(Ragged>0?.955:.998)/Edge:1.;
        Point.Add(S.Floor(CX+U*In*(HX-Ragged*.5)+Wave*U,CY+W*In*(HY-Ragged*.5)+Wave*W,Rim?-14:4));
    }
    auto At=[&](int X,int Y){return Point[FMath::Clamp(X,0,N)*(N+1)+FMath::Clamp(Y,0,N)];};
    for(int X=0;X<=N;++X)for(int Y=0;Y<=N;++Y)
    {
        const bool Rim=X==0||Y==0||X==N||Y==N;
        const int Tx=X*6/N,Ty=Y*6/N;C Tint=Vary(K,Tx,Ty,S.Seed+63,.02);if(Rim)Tint=Shade(Tint,.8);
        if(M.SeasonId==3)Tint=Mix(Tint,Snow,Noise(Tx,Ty,S.Seed+65)>.45?.8:.3);
        const V Out((X==0?-1:X==N?1:0),(Y==0?-1:Y==N?1:0),0);
        M.Vertex(At(X,Y),(Out*1.1+V(0,0,1)).GetSafeNormal(),Tint);
    }
    for(int X=0;X<N;++X)for(int Y=0;Y<N;++Y){const int Q=I+X*(N+1)+Y;M.TriangleIndex(Q,Q+N+1,Q+N+2);M.TriangleIndex(Q,Q+N+2,Q+1);}
}
void Lawn(FSite& S,double X0,double X1,double Y0,double Y1,double Ragged)
{
    // A painted green slab looks like a carpet next to real turf. In town (M.Instanced) the ground of the island is the lawn,
    // the meadow keeps its long grass off every lot. Menu pictures have no ground, they get one in the colours of BuildShore.
    if(!S.Done()){Pad(S,X0,X1,Y0,Y1,S.M.SeasonId==3?0xc9c4b8:0xb1926a,ESurf::Soil,FMath::Max(12.,Ragged));return;}
    if(S.M.Instanced)return;
    static constexpr C Greens[]={0x91bf5e,0x7fb953,0xb9b457,0xd8e1d8};Pad(S,X0,X1,Y0,Y1,Greens[FMath::Clamp(S.M.SeasonId,0,3)],ESurf::Soil,Ragged);
}
void Pavement(FSite& S,double X0,double X1,double Y0,double Y1,C K,C K2,int Pattern,double Tile)
{
    Batch& M=S.M;Pad(S,X0,X1,Y0,Y1,Shade(K,.8));if(!S.Done())return;
    const FSkin Slab0(M,ESurf::Concrete);const double In=9;const int NX=FMath::Max(1,FMath::RoundToInt((X1-X0-In*2)/Tile)),NY=FMath::Max(1,FMath::RoundToInt((Y1-Y0-In*2)/Tile));
    const double SX=(X1-X0-In*2)/NX,SY=(Y1-Y0-In*2)/NY;const C Alt=K2?K2:Shade(K,.93);
    for(int I=0;I<NX;++I)for(int J=0;J<NY;++J)
    {
        const bool Rim=I==0||J==0||I==NX-1||J==NY-1;
        C T=K;if(Pattern==1&&Rim)T=Alt;else if(Pattern==2&&(I+J)%2)T=Alt;else if(Pattern==3&&J%3==1)T=Alt;else if(Pattern==4&&I==1)T=Alt;
        T=Vary(T,I,J,S.Seed+31,.022);if(M.SeasonId==3)T=Mix(T,Snow,Noise(I/2,J/2,S.Seed+65)>.45?.85:.35);
        const double A0=X0+In+I*SX+.8,A1=X0+In+(I+1)*SX-.8,B0=Y0+In+J*SY+.8,B1=Y0+In+(J+1)*SY-.8;
        Face(M,S.Floor(A0,B0,5),S.Floor(A1,B0,5),S.Floor(A1,B1,5),S.Floor(A0,B1,5),T);
    }
    // Edging stones hold the slabs together.
    if(M.SeasonId!=3)for(int E=0;E<4;++E)
    {
        const bool Along=E<2;const double L0=Along?X0+1:Y0+1,L1=Along?X1-1:Y1-1,O=E==0?Y0+5.2:E==1?Y1-5.2:E==2?X0+5.2:X1-5.2;const int N=FMath::Max(2,FMath::RoundToInt((L1-L0)/62));
        for(int I=0;I<N;++I){const double A0=FMath::Lerp(L0,L1,double(I)/N)+.6,A1=FMath::Lerp(L0,L1,double(I+1)/N)-.6;Lap(M,Along?S.Floor(A0,O,4.4):S.Floor(O,A0,4.4),Along?S.Floor(A1,O,4.4):S.Floor(O,A1,4.4),8.6,2.2,Vary(Mix(K,0xe4e6e3,.5),I,E,S.Seed+7,.04));}
    }
}
void Marks(FSite& S,V A,V B,double Wide,C K)
{
    const FSkin Paint0(S.M,ESurf::Asphalt);const double Len=(B-A).Size2D();const V Dir=V(B.X-A.X,B.Y-A.Y,0).GetSafeNormal(),Over=V(-Dir.Y,Dir.X,0)*Wide*.5;const int N=FMath::Max(1,int(Len/60));
    for(int I=0;I<N;++I)
    {
        const V P0=FMath::Lerp(A,B,double(I)/N),P1=FMath::Lerp(A,B,double(I+1)/N);auto On=[&](V Q){return S.Floor(Q.X,Q.Y,FMath::Max(5.8,A.Z));};
        Face(S.M,On(P0-Over),On(P1-Over),On(P1+Over),On(P0+Over),K);
    }
}
void Scaffold(FSite& S,V Lo,V Hi)
{
    Batch& M=S.M;const double Out=17,Top=Hi.Z+26;
    const double Ex=S.HX-12,Ey=S.HY-12;
    const V A(FMath::Max(Lo.X-Out,-Ex),FMath::Max(Lo.Y-Out,-Ey),Lo.Z),B(FMath::Min(Hi.X+Out,Ex),FMath::Min(Hi.Y+Out,Ey),Lo.Z);
    const V Ring[4]={V(A.X,A.Y,0),V(B.X,A.Y,0),V(B.X,B.Y,0),V(A.X,B.Y,0)};
    for(int E=0;E<4;++E)
    {
        const V P0=Ring[E],P1=Ring[(E+1)%4];const int N=FMath::Max(2,int((P1-P0).Size()/92));
        {
            const FSkin Metal0(M,ESurf::Metal);
            for(int I=0;I<N;++I){const V Q=FMath::Lerp(P0,P1,double(I)/N);Rod(M,V(Q.X,Q.Y,S.Lift(Q.X,Q.Y)-4),V(Q.X,Q.Y,Top),3.2,Alu,5);}
            for(double Z=Lo.Z+70;Z<Top;Z+=78)Rod(M,P0+V(0,0,Z),P1+V(0,0,Z),2.8,0xe2a93f,4);
        }
        {
            const FSkin Wood0(M,ESurf::Wood);const bool Long=E%2==0;const double Size=(P1-P0).Size()-8;
            for(double Z=Lo.Z+75;Z<Top-40;Z+=78)Soft(M,(P0+P1)*.5+V(0,0,Z),Long?V(Size,22,4):V(22,Size,4),0xc99a5f,FRotator::ZeroRotator,1.2);
        }
        if(E%3==0)continue;                                     // front and one side stay open so you can watch the work
        const FSkin Cloth0(M,ESurf::Cloth);
        for(int I=0;I<N;++I){const V Q0=FMath::Lerp(P0,P1,(I+.03)/N),Q1=FMath::Lerp(P0,P1,(I+.97)/N),High(0,0,Top-4),Low(0,0,Lo.Z+14);Flap(M,Q0+High,Q1+High,Q1+Low,Q0+Low,Vary(0x3fae78,I,E,S.Seed,.05),.05,.25);}
    }
}
// ---- the same work on a lot of several cells
static void Digger(Batch& M,V At,double Yaw,C K){Excavator(M,At,Yaw,24,.3,1.,K);}
static void WideSite(FSite& S)
{
    // Hoarding along the back and the sides, a crane that covers the lot, piles of everything along the street, a digger, a site hut.
    Batch& M=S.M;const double Y=S.Side,HX=S.HX,HY=S.HY;const bool Quay=S.Kind<CountKinds&&Plans[S.Kind].Site==OnQuay;const double Rear=Quay?-HX+476:HX-10,Fr=-HX+16;const bool Fresh=!S.Done();
    auto Free=[&](double X0,double Y0,double Round){return !S.Bulk.IsValid||X0<S.Bulk.Min.X-Round||X0>S.Bulk.Max.X+Round||Y0<S.Bulk.Min.Y-Round||Y0>S.Bulk.Max.Y+Round;};   // nothing is parked inside the walls
    {
        const FSkin Shell(M,ESurf::Plastic);auto Wall=[&](P A,P B){const double Len=(B-A).Size();const int N=FMath::Max(2,FMath::RoundToInt(Len/92));const bool Along=FMath::Abs(B.X-A.X)>FMath::Abs(B.Y-A.Y);for(int I=0;I<N;++I){const P Q=FMath::Lerp(A,B,(I+.5)/N);const V O=S.Floor(Q.X,Q.Y,0);const double L=Len/N-3;Soft(M,O+V(0,0,34),Along?V(L,6,68):V(6,L,68),I%2?Azure:White,FRotator::ZeroRotator,1.6);Soft(M,O+V(0,0,58),Along?V(L,8,8):V(8,L,8),Yellow,FRotator::ZeroRotator,1);}};
        if(!Quay)Wall(P(Rear,-HY+12),P(Rear,HY-12));if(Fresh)for(double E:{-1.,1.})Wall(P(-HX*.3,E*(HY-10)),P(Rear,E*(HY-10)));
        for(int I=0;I<int(HY/110);++I)Lathe(M,S.Floor(Fr,-HY+90+I*220.),{{0,0,Coral},{13,0,Coral},{13,3,Coral},{8,3,Coral},{5,18,Coral},{5,18,White},{3.6,26,White},{3.6,26,Coral},{2,34,Coral},{0,35,Coral}},8);
    }
    // Crane. Long lots get a second one.
    const int Cranes=HY>1200?2:1;const double Big=FMath::Clamp(FMath::Min(HX,HY)/250.,1.3,2.4),Mast=9*Big,Reach=FMath::Clamp(HY*.9,420.,1300.);
    for(int T=0;T<Cranes;++T)
    {
        const double E=T?-Y:Y;const FSkin Metal0(M,ESurf::Plastic);const FSpot Spot(M,S.Floor(FMath::Min(Rear-60,Quay?Rear-60:HX-70),E*(HY-70),0));const double Top=FMath::Max(470.,S.Tall+150)+T*70;const int Bays=int((Top-20)/(41*Big));const double Bay0=(Top-20)/Bays;
        Soft(M,V(0,0,8),{70*Big,70*Big,26},Concrete);for(double X0:{-Mast,Mast})for(double Y0:{-Mast,Mast})Rod(M,V(X0,Y0,10),V(X0,Y0,Top),2.6*Big,Yellow,4);
        for(int I=0;I<Bays;++I){const double Z=16+I*Bay0;for(double X0:{-Mast,Mast})Rod(M,V(X0,-Mast,I%2?Z:Z+Bay0),V(X0,Mast,I%2?Z+Bay0:Z),1.7*Big,Yellow,3);Rod(M,V(-Mast,-Mast,Z+Bay0),V(Mast,-Mast,Z),1.7*Big,Yellow,3);}
        RoundBox(M,V(-Mast-30,-E*18-22,Top-40),V(-Mast+4,-E*18+22,Top+6),6,3,White,White);{const FSkin Clear(M,ESurf::Glass);Loop(M,V(-Mast-30,-E*18-22,Top-28),V(-Mast+4,-E*18+22,Top-8),6,1,1,Pane,Pane);}
        const V Way=V(FMath::Clamp(-HX*.7/Reach,-.8,-.25),-E,0).GetSafeNormal(),Tip=V(0,0,Top+20)+Way*Reach,Tail=V(0,0,Top+14)-Way*FMath::Min(60.,Mast+22),Peak(0,0,Top+64*Big*.8),Over(-Way.Y,Way.X,0);
        Rod(M,V(0,0,Top),Peak,3.4*Big,Yellow,4);for(double Q:{-1.,1.})Rod(M,Tail+Over*Q*Mast*.8,Tip+Over*Q*3,3.2*Big,Yellow,4);Rod(M,Tail+V(0,0,20),Tip+V(0,0,12),2.6*Big,Yellow,4);const int Z0=int(Reach/90);for(int I=0;I<Z0;++I){const V A0=FMath::Lerp(Tail,Tip,double(I)/Z0),B0=FMath::Lerp(Tail,Tip,double(I+1)/Z0);const double Q=(I%2?1:-1)*Mast*.8*(1-double(I)/Z0);Rod(M,A0+Over*Q,B0+V(0,0,FMath::Lerp(20.,12.,double(I)/Z0)),1.5*Big,Yellow,3);}
        for(double Q:{.35,.72})Rod(M,Peak,FMath::Lerp(V(0,0,Top+34),Tip+V(0,0,12),Q),1.7,Steel,3);Rod(M,Peak,Tail,1.7,Steel,3);Soft(M,Tail-V(0,0,24),{34*Big*.7,34*Big*.7,44},Concrete,FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),0),4);
        const V Hook=FMath::Lerp(V(0,0,Top+13),Tip,.56);const double Down=FMath::Min(180.,Top*.32);Rod(M,Hook,Hook-V(0,0,Down),1.8,Ink,3);Soft(M,Hook-V(0,0,Down-8),{16,16,20},Yellow,FRotator::ZeroRotator,4);if(T)Soft(M,Hook-V(0,0,Down+24),{92,60,34},0xc99a67,FRotator(0,20,0));else{for(int I=0;I<4;++I)Rod(M,Hook+V(-70,(I-1.5)*11,-Down-26),Hook+V(70,(I-1.5)*11,-Down-26),5,Steel,6);for(double Q:{-50.,50.})Rod(M,Hook-V(0,0,Down),Hook+V(Q,0,-Down-20),1.2,Ink,3);}
        const FSkin Shine(M,ESurf::Glow);Spark(M,Peak+V(0,0,6),5,0xff5b4a);Spark(M,Tip+V(0,0,18),5,0xff5b4a);
    }
    // Along the street: one group for every two cells.
    const int Groups=FMath::Clamp(int(HY/260),2,Fresh?7:4);
    for(int G=0;G<Groups;++G)
    {
        const double Mid=FMath::Lerp(-HY+130,HY-130,(G+.0)/FMath::Max(1,Groups-1)),X=Fr+(Fresh?84:46);if(FMath::Abs(Mid)<70||!Free(X,Mid,95))continue;const V O=S.Floor(X,Mid,0);
        switch((G+S.Seed)%5)
        {
        case 0:{const FSkin Block0(M,ESurf::Concrete);for(int Q=0;Q<2;++Q){const V At=O+V(Q*-6,-50+Q*100,0);Soft(M,At+V(0,0,5),{74,74,9},0xb98c58);for(int I=0;I<3+Q;++I)for(int J=0;J<2;++J)Soft(M,At+V(J*34.-17,0,18+I*17.),{32,70,16},Vary(0xb9bec0,I,J,S.Seed+Q),FRotator(0,(I+J)%2*2.,0),1.6);}break;}
        case 1:{const FSkin Sand(M,ESurf::Soil);const int Old=M.TileSeed;M.TileSeed=S.Seed+G;M.Oval(O+V(0,-46,2),V(62,60,40),0xe7cf9c,11,4,.16);M.Oval(O+V(6,62,2),V(48,50,30),0xb7b1a6,10,4,.18);M.TileSeed=Old;break;}
        case 2:{const FSkin Metal0(M,ESurf::Plastic);for(int I=0;I<9;++I)Rod(M,O+V(-26+I%5*13+(I/5)*6,-110,10+I/5*11),O+V(-26+I%5*13+(I/5)*6,110,10+I/5*11),6,I%3?C(0x9a5a44):C(Steel),6);for(double E:{-70.,70.})Soft(M,O+V(0,E,3),{84,10,7},0xa8794c);break;}
        case 3:{const FSpot Hut(M,O+V(8,0,0));RoundBox(M,V(-46,-112,6),V(46,112,112),5,3,White,Pale);{const FSkin Shell(M,ESurf::Plastic);RoundBox(M,V(-48,-114,20),V(48,114,34),5,2,Azure,Azure);RoundBox(M,V(-50,-116,108),V(50,116,117),6,3,Azure,White);Soft(M,V(-47,60,56),{4,50,92},Azure,FRotator::ZeroRotator,2);}const FSkin Clear(M,ESurf::Glass);Pillow(M,SideOf(V(-46,-112,6),V(46,112,112),Front),120,206,42,80,.4,2,3,Pane,.1);break;}
        default:PlankStack(M,O+V(0,-10,0),0,170,4,S.Seed+G);PalletStack(M,O+V(0,128,0),6,2,1,S.Seed+G);break;
        }
    }
    if(Fresh&&!(Quay&&HY<251))
    {
        // Diggers where there is room for them, each with its heap in front of the bucket.
        int Put0=0;const P Spots[]={P(-HX*.35,-Y*HY*.42),P(-HX*.1,Y*HY*.5),P(HX*.3,-Y*HY*.62),P(HX*.35,Y*HY*.62),P(-HX*.5,Y*HY*.72),P(HX*.5,0)};const FSkin Earth(M,ESurf::Soil);const int Old=M.TileSeed;M.TileSeed=S.Seed+3;
        for(const P& Q:Spots){if(Put0>=(HY>600?2:1))break;if(!Free(Q.X,Q.Y,150)||(Quay&&Q.X>Rear-200))continue;const FSpot Work(M,S.Floor(Q.X,Q.Y,0),Y*(Put0?-120:40));Digger(M,V(0,0,2),0,Put0?0xf08a3a:Yellow);M.Oval(V(-168,-20,0),V(74,68,46),0x8a6646,11,5,.14);M.Oval(V(-140,66,0),V(54,52,32),0x7f5c3f,11,5,.14);++Put0;}
        M.TileSeed=Old;
    }
}
void BuildSite(FSite& S)
{
    if(S.HX>251||S.HY>251){WideSite(S);return;}
    // Hoarding along the back corner, a small tower crane, mixer and pallets in front.
    Batch& M=S.M;const double Y=S.Side;
    {
        const FSkin Shell(M,ESurf::Plastic);
        for(int I=0;I<5;++I){const V Q=S.Floor(-234,-Y*(228-I*46.),0);Soft(M,Q+V(0,0,34),{6,44,68},I%2?Azure:White,FRotator::ZeroRotator,1.6);Soft(M,Q+V(-3.5,0,58),{3,44,8},Yellow,FRotator::ZeroRotator,1);}
        for(int I=0;I<3;++I)Lathe(M,S.Floor(-228,Y*(50+I*40.)),{{0,0,Coral},{13,0,Coral},{13,3,Coral},{8,3,Coral},{5,18,Coral},{5,18,White},{3.6,26,White},{3.6,26,Coral},{2,34,Coral},{0,35,Coral}},8);
    }
    {
        const FSkin Metal0(M,ESurf::Plastic);const FSpot Spot(M,S.Floor(206,Y*200,0));const double Top=FMath::Max(430.,S.Tall+110);const int Bays=int((Top-20)/41);const double Bay0=(Top-20)/Bays;
        Soft(M,V(0,0,6),{50,50,20},Concrete);
        for(double X0:{-9.,9.})for(double Y0:{-9.,9.})Rod(M,V(X0,Y0,10),V(X0,Y0,Top),2.6,Yellow,4);
        for(int I=0;I<Bays;++I){const double Z=16+I*Bay0;Rod(M,V(-9,-9,Z),V(9,-9,Z+Bay0),1.8,Yellow,3);Rod(M,V(-9,9,Z+Bay0),V(-9,-9,Z),1.8,Yellow,3);}
        Soft(M,V(-14,-Y*14,Top-16),{26,24,30},White,FRotator::ZeroRotator,3);
        const V Tip(-330,-Y*300,Top+16),Tail(24,Y*22,Top+10),Peak(0,0,Top+62);
        Rod(M,V(0,0,Top),Peak,3.4,Yellow,4);Rod(M,Tail,Tip,5,Yellow,4);Rod(M,Tail+V(0,0,-13),FMath::Lerp(V(0,0,Top),Tip,.96),3,Yellow,4);
        Rod(M,Peak,FMath::Lerp(V(0,0,Top+13),Tip,.7),1.5,Steel,3);Rod(M,Peak,Tail,1.5,Steel,3);Soft(M,Tail+V(0,0,-20),{22,22,34},Concrete);
        const V Hook=FMath::Lerp(V(0,0,Top+13),Tip,.58);Rod(M,Hook,Hook-V(0,0,90),1.4,Ink,3);Soft(M,Hook-V(0,0,106),{52,40,24},Panel,FRotator(0,20,0));
    }
    {
        // Mixer, a pallet of blocks and a heap of sand.
        const FSpot Spot(M,S.Floor(-190,Y*196,0),20*Y);const FSkin Metal0(M,ESurf::Plastic);
        for(double E:{-17.,17.}){Rod(M,V(-16,E,0),V(0,E,44),3.2,Steel,4);Rod(M,V(18,E,0),V(0,E,44),3.2,Steel,4);}
        const FSpot Lean(M,V(0,0,52),FRotator(32,0,0));Lathe(M,V(0,0,-22),{{0,0,Yellow},{16,0,Yellow},{26,14,Yellow},{26,29,Yellow},{15,50,Yellow},{15,50,Ink},{12,44,Ink},{0,38,0x8d9294}},10);
    }
    {
        const FSkin Block0(M,ESurf::Concrete);const V At=S.Floor(-186,-Y*24,0);Soft(M,At+V(0,0,5),{74,74,9},0xb98c58);
        for(int I=0;I<3;++I)for(int J=0;J<2;++J)Soft(M,At+V(J*34.-17,0,18+I*17.),{32,70,16},Vary(0xb9bec0,I,J,S.Seed),FRotator(0,(I+J)%2*2.,0),1.6);
        const FSkin Sand(M,ESurf::Soil);const int Old=M.TileSeed;M.TileSeed=S.Seed;M.Oval(S.Floor(-150,Y*120,2),V(46,40,26),0xe7cf9c,10,4,.16);M.TileSeed=Old;
    }
}

// ---------------------------------------------------------------- night

static TMap<int32,FLife>& LifeBook(){static TMap<int32,FLife> Book;return Book;}
int KindOf(const FTIPlace& Place){return Place.Kind;}
const FLife* LifeOf(const FTIPlace& Place){return LifeBook().Find(Place.Id);}
double HidesBehind(const FTIPlace& Place){const auto* Life=LifeOf(Place);return Life?FMath::Clamp(Life->High*.0024,.6,3.8):.96;}
static TArray<FUse>& UseBook(){static TArray<FUse> Book;return Book;}
void Use(Batch& M,V At,double Yaw,double High,EUse What){if(UseBook().Num()<400)UseBook().Add({M.Frame.TransformPosition(At),M.Frame.Rotator().Yaw+Yaw,High*M.Frame.GetScale3D().Z,What});}
void KeepLife(const FSite& S)
{
    if(S.Place.Id<=0)return;
    FLife& L=LifeBook().Add(S.Place.Id,S.Done()&&S.Place.Online?S.Life:FLife());L.Uses=UseBook();L.Halls=S.Life.Halls;
    for(auto& U:L.Uses){U.At=S.Root.InverseTransformPosition(U.At);U.Yaw-=S.Root.Rotator().Yaw;}
}
void DropLife(const FTIPlace& Place){LifeBook().Remove(Place.Id);}
void DrawBlinks(Batch& Glow,const FTIPlace& Place,double Time)
{
    if(const auto* Life=LifeOf(Place))for(const auto& B:Life->Blinks)
    {
        const double Beat=FMath::Frac(Time*.55+B.Phase);Spark(Glow,B.At,B.R*(Beat<.5?1.15:.8),Beat<.5?B.Paint:Shade(B.Paint,.45));
    }
}

}
