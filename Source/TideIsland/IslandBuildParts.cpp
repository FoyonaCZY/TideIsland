#include "IslandBuildProps.h"

// Small joinery that every model needs: panels with rounded corners, seams, flanges, screws, turned boxes.
namespace Tide::Clay::Kit
{
void Sew(Batch& M,int A,int B,int D,int E)
{
    const V N=M.Nrm[A]+M.Nrm[B]+M.Nrm[D]+M.Nrm[E];
    auto One=[&](int I,int J,int L){const V X=V::CrossProduct(M.Pos[J]-M.Pos[I],M.Pos[L]-M.Pos[I]);if(X.SizeSquared()<1e-7)return;if((X|N)>=0)M.TriangleIndex(I,J,L);else M.TriangleIndex(I,L,J);};
    One(A,B,D);One(A,D,E);
}
// Points of a quad whose corners are cut to curves. Round is measured along the edges.
static int CutCorners(const V Q[4],int Steps,double Round,double In,V* Out)
{
    int N=0;
    for(int I=0;I<4;++I)
    {
        const V& Mid=Q[I];const V A=Q[(I+3)&3]-Mid,B=Q[(I+1)&3]-Mid;const double LA=A.Size(),LB=B.Size();const V UA=A/FMath::Max(LA,.01),UB=B/FMath::Max(LB,.01);
        const double Sharp=FMath::Max(.35,V::CrossProduct(UA,UB).Size());const V Corner=Mid+(UA+UB)*(In/Sharp);
        const double R=FMath::Min(Round,FMath::Min(LA,LB)*.46-In);
        if(R<.05){for(int J=0;J<Steps;++J)Out[N++]=Corner;continue;}if(Steps==1){Out[N++]=Corner;continue;}
        for(int J=0;J<Steps;++J){const double T=double(J)/(Steps-1);Out[N++]=Corner+UA*R*FMath::Square(1-T)+UB*R*FMath::Square(T);}
    }
    return N;
}
void Plaque(Batch& M,V A,V B,V D,V E,double Round,double In,double From,double Up,double Bevel,C K,const V* Shine,V Out)
{
    V Q[4]={A,B,D,E};V N=(V::CrossProduct(B-A,D-A)+V::CrossProduct(D-A,E-A)).GetSafeNormal();if(N.IsNearlyZero())return;
    if(!Out.IsZero()&&(N|Out)<0){Swap(Q[1],Q[3]);N=-N;}
    {const double Small=FMath::Min((Q[1]-Q[0]).Size()+(Q[2]-Q[3]).Size(),(Q[3]-Q[0]).Size()+(Q[2]-Q[1]).Size())*.5;Bevel=FMath::Min(Bevel,FMath::Max(.02,Small*.5-In)*.6);Round=FMath::Min(Round,Small*.46);}   // a tiny plate must not turn itself inside out
    V Low[24],High[24];const int Steps=Round<.6||!M.Detail?1:Round<1.5?2:Round<3.4?3:Round<7?4:5,Many=CutCorners(Q,Steps,Round,In,Low);CutCorners(Q,Steps,FMath::Max(.3,Round-Bevel*.4),In+Bevel,High);
    const int I=M.Pos.Num();const V Mid=(A+B+D+E)*.25;
    for(int J=0;J<Many;++J){const V Away=(Low[J]-Mid).GetSafeNormal();M.Vertex(Low[J]+N*From,(Away+N*.35).GetSafeNormal(),Shade(K,.9));}
    for(int J=0;J<Many;++J)M.Vertex(High[J]+N*Up,Shine?*Shine:N,K);
    for(int J=0;J<Many;++J){const int P0=I+J,P1=I+(J+1)%Many;M.TriangleIndex(P0,P1,P1+Many);M.TriangleIndex(P0,P1+Many,P0+Many);}
    for(int J=1;J+1<Many;++J)M.TriangleIndex(I+Many,I+Many+J,I+Many+J+1);
}
void Plaque(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double Round,double From,double Up,double Bevel,C K)
{
    Plaque(M,F.At(A0,Z0),F.At(A1,Z0),F.At(A1,Z1),F.At(A0,Z1),Round,0,From,Up,Bevel,K,nullptr,F.N);
}
void Seam(Batch& M,TArrayView<const V> Path,V Out,double Wide,C K)
{
    const int N=Path.Num();if(N<2)return;const int I=M.Pos.Num();const V Face0=Out.GetSafeNormal();
    for(int J=0;J<N;++J)
    {
        const V D=(Path[FMath::Min(N-1,J+1)]-Path[FMath::Max(0,J-1)]).GetSafeNormal(),S=V::CrossProduct(D,Face0).GetSafeNormal()*Wide*.5;
        M.Vertex(Path[J]-S,Face0,K);M.Vertex(Path[J]+S,Face0,K);
    }
    for(int J=0;J+1<N;++J)Sew(M,I+J*2,I+J*2+1,I+J*2+3,I+J*2+2);
}
void Stack(Batch& M,TArrayView<const FTier> T,bool Floor,int Least)
{
    const int N=T.Num();if(N<2)return;double Widest=0;for(const auto& Q:T)Widest=FMath::Max(Widest,Q.Round);
    const int Arc=!M.Detail||M.Deform?Least:FMath::Clamp(FMath::CeilToInt(FMath::Sqrt(FMath::Max(0.,Widest*M.Frame.GetScale3D().X))*.95),Least,8),Many=4*(Arc+1);
    auto At=[&](int I,int J,V& Dir)
    {
        const FTier& Q=T[I];const int Side=J/(Arc+1);Dir=Rad((Side+double(J%(Arc+1))/Arc)*PI*.5);
        const double R=FMath::Max(.2,FMath::Min3(Q.Round,(Q.X1-Q.X0)*.5,(Q.Y1-Q.Y0)*.5));
        return V(Side==0||Side==3?Q.X1-R:Q.X0+R,Side<2?Q.Y1-R:Q.Y0+R,Q.Z)+Dir*R;
    };
    auto Same=[&](int I){return I>=0&&I+1<N&&FMath::Abs(T[I].Z-T[I+1].Z)<.01&&FMath::Abs(T[I].X0-T[I+1].X0)+FMath::Abs(T[I].X1-T[I+1].X1)+FMath::Abs(T[I].Y0-T[I+1].Y0)+FMath::Abs(T[I].Y1-T[I+1].Y1)<.02;};
    int Before=-1;
    for(int I=0;I<N;++I)
    {
        const int Ring=M.Pos.Num();
        for(int J=0;J<Many;++J)
        {
            V Dir;const V Here=At(I,J,Dir);V Normal=V::ZeroVector;
            auto Lean=[&](int A){V D0;const V P0=At(A,J,D0),P1=At(A+1,J,D0);return (D0*(P1.Z-P0.Z)+V(0,0,(P0-P1)|D0)).GetSafeNormal();};
            if(I+1<N&&!Same(I))Normal+=Lean(I);if(I>0&&!Same(I-1))Normal+=Lean(I-1);
            M.Vertex(Here,Normal.IsNearlyZero()?Dir:Normal.GetSafeNormal(),T[I].K);
        }
        if(Before>=0&&!Same(I-1))for(int J=0;J<Many;++J){const int A=Before+J,B=Before+(J+1)%Many;M.TriangleIndex(A,B,B+Ring-Before);M.TriangleIndex(A,B+Ring-Before,A+Ring-Before);}
        Before=Ring;
    }
    auto Close=[&](int I,double Up,C K)
    {
        const auto& Q=T[I];const V N0(0,0,Up);const int Mid=M.Vertex(V((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,Q.Z),N0,K);for(int J=0;J<Many;++J){V Dir;M.Vertex(At(I,J,Dir),N0,K);}
        for(int J=0;J<Many;++J)if(Up>0)M.TriangleIndex(Mid,Mid+1+J,Mid+1+(J+1)%Many);else M.TriangleIndex(Mid,Mid+1+(J+1)%Many,Mid+1+J);
    };
    Close(N-1,1,T[N-1].K);if(Floor)Close(0,-1,Shade(T[0].K,.7));
}
void Flange(Batch& M,V At,double R,double Pole,C K,int Bolts)
{
    // The plate a post stands on, with a collar and its nuts.
    Lathe(M,At,{{R,-10,Shade(K,.8)},{R,1.6,Shade(K,.95)},{R-1,2.6,K},{Pole+3.4,2.8,K},{Pole+1.6,4,K},{Pole+1.2,9,K},{Pole+.2,10,K}},10);
    for(int I=0;I<Bolts;++I){const V Q=At+Rad((I+.5)*2*PI/Bolts,(R+Pole+2)*.5,2.6);Lathe(M,Q,{{1.9,0,Steel},{1.9,2,Steel},{1,2.2,Alu},{1,3.4,Alu},{0,3.6,Alu}},6);}
}
void Screws(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,double D,double R,C K)
{
    for(double A:{A0,A1})for(double Z:{Z0,Z1}){const int I=M.Vertex(F.At(A,Z,D+R*.45),F.N,Shade(K,1.06));for(int J=0;J<6;++J){const V S=Rad(J*PI/3);M.Vertex(F.At(A+S.X*R,Z+S.Y*R,D),(F.N+F.U*S.X*.7+V(0,0,S.Y*.7)).GetSafeNormal(),K);}for(int J=0;J<6;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%6);}
}
void Louvres(Batch& M,const FFace& F,double A0,double A1,double Z0,double Z1,int Count,C K,C Dark0)
{
    // A frame with slanting blades and the dark behind them.
    Plaque(M,F,A0,A1,Z0,Z1,2,0,1.4,.8,K);Plaque(M,F,A0+2,A1-2,Z0+2,Z1-2,1.4,1.4,1.7,.2,Dark0);const double Step=(Z1-Z0-4)/Count;
    for(int I=0;I<Count;++I){const double Z=Z0+2+I*Step;const int Q=M.Pos.Num();const V N=(F.N+V(0,0,.8)).GetSafeNormal();M.Vertex(F.At(A0+2.4,Z+Step*.1,3.4),N,K);M.Vertex(F.At(A1-2.4,Z+Step*.1,3.4),N,K);M.Vertex(F.At(A1-2.4,Z+Step*.74,1.7),N,Shade(K,.88));M.Vertex(F.At(A0+2.4,Z+Step*.74,1.7),N,Shade(K,.88));Sew(M,Q,Q+1,Q+2,Q+3);}
}
void Sheet(Batch& M,int Rows,int Cuts,TFunctionRef<V(double,double)> On,TFunctionRef<C(double,double)> Dye,V Out,double Thick,double SwayTop,double SwayLow)
{
    if(!M.Detail){Rows=FMath::Max(1,Rows/2);Cuts=FMath::Max(1,Cuts/2);}
    // Where a stripe begins between two rows the row is laid twice, so that its edge stays crisp.
    TArray<TPair<double,double>,TInlineAllocator<24>> Lines;for(int R=0;R<=Rows;++R){const double S=double(R)/Rows;bool Cut=false;if(R>0&&R<Rows)for(double U:{.3,.5,.8}){const FLinearColor D=RGB(Dye(S-.01,U))-RGB(Dye(S+.01,U));Cut|=FMath::Abs(D.R)+FMath::Abs(D.G)+FMath::Abs(D.B)>.12;}if(Cut){Lines.Add({S,S-.01});Lines.Add({S,S+.01});}else Lines.Add({S,R==0?.01:R==Rows?.99:S});}Rows=Lines.Num()-1;
    const double Old=M.Sway;const int Base=M.Pos.Num(),Row=Cuts+1,Side=(Rows+1)*Row;
    for(int Turn=0;Turn<2;++Turn)for(int R=0;R<=Rows;++R)for(int Q=0;Q<=Cuts;++Q)
    {
        const double S=Lines[R].Key,U=double(Q)/Cuts,E=.04;const V Ds=On(FMath::Min(1.,S+E),U)-On(FMath::Max(0.,S-E),U),Du=On(S,FMath::Min(1.,U+E))-On(S,FMath::Max(0.,U-E));
        V N=V::CrossProduct(Ds,Du).GetSafeNormal();if((N|Out)<0)N=-N;if(N.IsNearlyZero())N=Out;
        M.Sway=Old+FMath::Lerp(SwayTop,SwayLow,S);const C K=Dye(Lines[R].Value,U);M.Vertex(On(S,U)-N*(Turn?Thick:0.),Turn?-N:N,Turn?Shade(K,.82):K);
    }
    for(int Turn=0;Turn<2;++Turn)for(int R=0;R<Rows;++R)for(int Q=0;Q<Cuts;++Q){const int A=Base+Turn*Side+R*Row+Q;Sew(M,A,A+1,A+Row+1,A+Row);}
    if(M.Detail&&Thick>.5)
    {
        // The edge all around, so that nothing is as thin as paper.
        auto Rim=[&](int A,int B,const V& Away){if(Away.IsNearlyZero())return;const int I=M.Pos.Num();for(int J:{A,B,B+Side,A+Side}){const V At=M.Pos[J];const FColor K=M.Col[J];const FVector2D W=M.UV[J];M.Pos.Add(At);M.Nrm.Add(Away);M.Col.Add(K);M.UV.Add(W);}Sew(M,I,I+1,I+2,I+3);};
        auto Way=[&](int A,int B){return (M.Pos[A]-M.Pos[B]).GetSafeNormal();};
        for(int Q=0;Q<Cuts;++Q){const int A=Base+Q,B=Base+Rows*Row+Q;Rim(A,A+1,Way(A,A+Row));Rim(B,B+1,Way(B,B-Row));}for(int R=0;R<Rows;++R){const int A=Base+R*Row,B=A+Cuts;Rim(A,A+Row,Way(A,A+1));Rim(B,B+Row,Way(B,B-1));}
    }
    M.Sway=Old;
}
void Hinge(Batch& M,V At,double High,C K){Rod(M,At-V(0,0,High*.5),At+V(0,0,High*.5),1.3,K,6);for(double E:{-.5,0.,.5})Spark(M,At+V(0,0,High*E),1.7,Shade(K,1.1));}
void Padlock(Batch& M,const FFace& F,double A,double Z,double D){Plaque(M,F,A-2.6,A+2.6,Z-5,Z,1,D,D+2.4,.6,0xd9b25a);Pipe(M,{F.At(A-1.6,Z,D+1.4),F.At(A-1.6,Z+3,D+1.4),F.At(A+1.6,Z+3,D+1.4),F.At(A+1.6,Z,D+1.4)},.6,Steel,5);}
}
