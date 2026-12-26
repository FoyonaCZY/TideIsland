#include "IslandCoach.h"

namespace Tide::Clay::Kit
{
// 1 at the tip of a rounded end, 0 where the rounding has run out.
static double Tip(double T){T=FMath::Clamp(T,0.,1.);return 1.-FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(1.-T)));}
static double Untip(double In){In=FMath::Clamp(In,0.,1.);return 1.-FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(1.-In)));}

double FCoach::Low(double X) const
{
    double L=Sill;for(double A:Axles){const double D=FMath::Abs(X-A);if(D<Arch)L=FMath::Max(L,Hub+FMath::Sqrt(Arch*Arch-D*D));}
    return FMath::Min(L,Waist-2.4);
}
V FCoach::Rib(double X,int Row) const
{
    const double In=FMath::Max(Tip((X-X0)/Nose),Tip((X1-X)/Tail)),W=Half-Corner*In;double T=Top-Edge*In;
    if(Droop>0&&X<Bonnet)T-=Droop*FMath::Square((Bonnet-X)/(Bonnet-X0));
    V Q(X,0,T+Crown*(1.-In));
    switch(Row)
    {
    case 0:Q.Y=W-1.6;Q.Z=Low(X);break;case 1:Q.Y=W;Q.Z=Waist-1.1;break;case 2:Q.Y=W;Q.Z=Waist+1.1;break;
    case 3:Q.Y=W-Lean;Q.Z=T-Edge;break;case 4:Q.Y=W-Lean-Edge*.29;Q.Z=T-Edge*.29;break;case 5:Q.Y=W-Lean-Edge;Q.Z=T;break;default:break;
    }
    const double Up=FMath::Clamp((Q.Z-Waist-1.1)/FMath::Max(1.,Top-Waist-1.1),0.,1.);
    if(Rake>0)Q.X+=Rake*Up*FMath::Clamp(1.-(X-X0)/FMath::Max(Nose,Rake*1.7),0.,1.);
    if(Back>0)Q.X-=Back*Up*FMath::Clamp(1.-(X1-X)/FMath::Max(Tail,Back*1.7),0.,1.);
    return Q;
}
double FCoach::Station(double X,double Z) const
{
    const double Up=FMath::Clamp((Z-Waist-1.1)/FMath::Max(1.,Top-Waist-1.1),0.,1.);
    if(Rake>0){const double L=FMath::Max(Nose,Rake*1.7),K0=Rake*Up;if(X<X0+L)X=(X-K0*(1.+X0/L))/(1.-K0/L);}
    if(Back>0){const double L=FMath::Max(Tail,Back*1.7),K0=Back*Up;if(X>X1-L)X=(X+K0*(1.-X1/L))/(1.-K0/L);}
    return FMath::Clamp(X,X0,X1);
}
V FCoach::On(double X,double Z,double E,double Out) const
{
    const double S=Station(X,Z);V Last=Rib(S,0);double Y=Last.Y;
    if(Z>Last.Z)for(int Row=1;Row<6;++Row){const V Q=Rib(S,Row);Y=Q.Y;if(Z<=Q.Z){Y=FMath::Lerp(Last.Y,Q.Y,(Z-Last.Z)/FMath::Max(.01,Q.Z-Last.Z));break;}Last=Q;}
    return V(X,E*(Y+Out),Z);
}
V FCoach::Ahead(double Y,double Z,double Out) const
{
    const double Up=FMath::Clamp((Z-Waist-1.1)/FMath::Max(1.,Top-Waist-1.1),0.,1.),Wide=Half-(Z>Waist?Lean*Up:0.),In=(Wide-FMath::Abs(Y))/Corner;
    const double S=In>=1?0.:Nose*Untip(In);return V(X0+S+Rake*Up*FMath::Clamp(1.-S/FMath::Max(Nose,Rake*1.7),0.,1.)-Out,Y,Z);
}
V FCoach::Behind(double Y,double Z,double Out) const
{
    const double Up=FMath::Clamp((Z-Waist-1.1)/FMath::Max(1.,Top-Waist-1.1),0.,1.),Wide=Half-(Z>Waist?Lean*Up:0.),In=(Wide-FMath::Abs(Y))/Corner;
    const double S=In>=1?0.:Tail*Untip(In);return V(X1-S-Back*Up*FMath::Clamp(1.-S/FMath::Max(Tail,Back*1.7),0.,1.)+Out,Y,Z);
}
V FCoach::Above(double X,double Y,double Out) const
{
    const V Rim=Rib(X,5),Mid=Rib(X,6);return V(X,Y,FMath::Lerp(Mid.Z,Rim.Z,FMath::Clamp(FMath::Abs(Y)/FMath::Max(1.,Rim.Y),0.,1.))+Out);
}
TArray<double> FCoach::Stations() const
{
    TArray<double> Xs;for(double T:{0.,.035,.13,.32,.6,1.}){Xs.Add(X0+Nose*T);Xs.Add(X1-Tail*T);}
    for(double A:Axles){for(int I=0;I<=14;++I)Xs.Add(A-Arch*FMath::Cos(PI*I/14.));Xs.Add(A-Arch-.4);Xs.Add(A+Arch+.4);}
    Xs.RemoveAll([&](double X){return X<X0||X>X1;});Xs.Sort();
    for(int I=Xs.Num()-1;I>0;--I)if(Xs[I]-Xs[I-1]<.12&&I<Xs.Num()-1)Xs.RemoveAt(I);
    return Xs;
}
void FCoach::Body(Batch& M) const
{
    const FSkin Coat(M,ESurf::Plastic);const auto Xs=Stations();const int N=Xs.Num();constexpr int Rows=7;
    for(double E:{-1.,1.})
    {
        const int Base=M.Pos.Num();
        for(int I=0;I<N;++I)
        {
            V Q[Rows],Along[Rows];for(int R=0;R<Rows;++R){Q[R]=Rib(Xs[I],R);Along[R]=(Rib(Xs[FMath::Min(N-1,I+1)],R)-Rib(Xs[FMath::Max(0,I-1)],R)).GetSafeNormal();}
            Along[0]=Along[1];
            auto Face0=[&](int A,int R){V Up=Q[A+1]-Q[A];if(A==0&&Up.Z<4)Up=V(0,.1,1);V X=V::CrossProduct(Up,Along[R]).GetSafeNormal();if(X.Y+X.Z<0)X=-X;return X;};
            for(int R=0;R<Rows;++R)
            {
                V Nn=R==4?(Face0(2,3)+Face0(5,5)).GetSafeNormal():Face0(R<2?0:R<4?2:5,R);if(R==6)Nn.Y=0;
                Nn.Y*=E;M.Vertex(V(Q[R].X,Q[R].Y*E,Q[R].Z),Nn.GetSafeNormal(),R==0?Shade(Skirt,.94):R==1?Skirt:R<5?Side:Lid);
            }
        }
        for(int I=0;I+1<N;++I)for(int R=0;R+1<Rows;++R){const int A=Base+I*Rows+R;Sew(M,A,A+1,A+1+Rows,A+Rows);}
    }
    for(int End:{0,N-1})for(int R=0;R<5;++R){const V A=Rib(Xs[End],R),B=Rib(Xs[End],R+1);const V Out(End?1:-1,0,0);const C K0=R==0?Shade(Skirt,.94):R==1?Skirt:Side,K1=R+1<2?Skirt:Side;const V P0(A.X,-A.Y,A.Z),P1=A,P2=B,P3(B.X,-B.Y,B.Z);const V Nn=(V::CrossProduct(P1-P0,P2-P0)|Out)>0?V::CrossProduct(P1-P0,P2-P0).GetSafeNormal():-V::CrossProduct(P1-P0,P2-P0).GetSafeNormal();const int I=M.Vertex(P0,Nn,K0);M.Vertex(P1,Nn,K0);M.Vertex(P2,Nn,K1);M.Vertex(P3,Nn,K1);Sew(M,I,I+1,I+2,I+3);}
    // Openings for the wheels: a rim that stands out, a dark tunnel, a dark wall behind the wheel.
    constexpr int Arcs=14;
    for(double A:Axles)for(double E:{-1.,1.})
    {
        const double From=FMath::Asin(FMath::Clamp((Sill-3-Hub)/Arch,-.6,.9));
        auto Turn=[&](int I){return FMath::Lerp(From,PI-From,double(I)/Arcs);};
        auto At=[&](int I,double R,double Out){const double T=Turn(I);const double X=A-FMath::Cos(T)*R,Z=Hub+FMath::Sin(T)*R;V Q=On(FMath::Clamp(X,X0,X1),FMath::Max(Z,Sill),E,Out);Q.X=X;Q.Z=Z;return Q;};
        auto Strip=[&](double R0,double O0,double R1,double O1,int Look,C K0,C K1)
        {
            const int Base=M.Pos.Num();for(int I=0;I<=Arcs;++I){const double T=Turn(I);const V Er(-FMath::Cos(T),0,FMath::Sin(T)),Nn=Look==0?V(0,E,0):Look==1?Er:-Er;M.Vertex(At(I,R0,O0),Nn,K0);M.Vertex(At(I,R1,O1),Nn,K1);}
            for(int I=0;I<Arcs;++I){const int Q=Base+I*2;Sew(M,Q,Q+1,Q+3,Q+2);}
        };
        const double Rim=FMath::Max(2.6,Arch*.13);Strip(Arch-.7,-5,Arch-.7,1.4,2,Shade(Lip,.7),Lip);Strip(Arch-.7,1.4,Arch+Rim,1.4,0,Lip,Shade(Lip,1.12));Strip(Arch+Rim,1.4,Arch+Rim+.9,-.4,1,Shade(Lip,1.12),Lip);
        Strip(Arch-.8,-5,Arch-.8,-26,2,Shadow0,Shadow0);
        const int Mid=M.Vertex(At(Arcs/2,0,-26),V(0,E,0),Shadow0);for(int I=0;I<=Arcs;++I)M.Vertex(At(I,Arch,-26),V(0,E,0),Shadow0);for(int I=0;I<Arcs;++I)Sew(M,Mid,Mid+1+I,Mid+2+I,Mid+2+I);
    }
    // Floor, and a dark sill between the wheels.
    RoundBox(M,V(X0+7,-Half+25,Sill-6),V(X1-7,Half-25,Sill+12),5,2,Shadow0,Shadow0,2);
    for(int I=0;I+1<Axles.Num();++I){const double A=Axles[I]+Arch+2,B=Axles[I+1]-Arch-2;if(B-A>12)for(double E:{-1.,1.})Soft(M,V((A+B)*.5,E*(Half-3.6),Sill-.6),{B-A,7,5.4},Rubber0,FRotator::ZeroRotator,1.4);}
}
void FCoach::Wheels(Batch& M,double R,double W,C Hub0) const {for(double A:Axles)for(double E:{-1.,1.})Wheel(M,V(A,E*(Half-.6-W*.5),R),R,W,Hub0);}
void FCoach::Cut(Batch& M,double E,std::initializer_list<P> Path,double Wide,C K,double Up) const
{
    const FSkin Gap(M,ESurf::Plastic);TArray<V,TInlineAllocator<16>> Line;P Last=P::ZeroVector;bool First=true;
    for(const P& Q:Path)
    {
        // The crease needs its own points.
        if(!First&&(Last.Y-Waist)*(Q.Y-Waist)<0){const double A=(Waist-1.1-Last.Y)/(Q.Y-Last.Y),B=(Waist+1.1-Last.Y)/(Q.Y-Last.Y);for(double T:{FMath::Min(A,B),FMath::Max(A,B)})if(T>0&&T<1)Line.Add(On(FMath::Lerp(Last.X,Q.X,T),FMath::Lerp(Last.Y,Q.Y,T),E,Up));}
        Line.Add(On(Q.X,Q.Y,E,Up));Last=Q;First=false;
    }
    Seam(M,Line,V(0,E,.04),Wide,K);
}
void FCoach::Panel(Batch& M,double E,double A0,double A1,double Z0,double Z1,double Round,double Up,C K) const
{
    Plaque(M,On(A0,Z0,E),On(A1,Z0,E),On(A1,Z1,E),On(A0,Z1,E),Round,0,-.6,Up,FMath::Min(1.2,FMath::Abs(Up)+.2),K,nullptr,V(0,E,0));
}
void FCoach::Handle(Batch& M,double E,double X,double Z,C K) const
{
    // A dished recess and the bar across it.
    const FSkin Shell(M,ESurf::Plastic);Panel(M,E,X-5.4,X+5.4,Z-2.4,Z+2.6,2.2,.35,Shade(Side,.72));Soft(M,On(X,Z+.5,E,1.6),{10,1.6,2},K,FRotator::ZeroRotator,.7);
}
void FCoach::Glass(Batch& M,double E,double A0,double A1,double Z0,double Z1,double Slope0,double Slope1,int Seats) const
{
    Windscreen(M,On(A0,Z0,E),On(A1,Z0,E),On(A1-Slope1,Z1,E),On(A0+Slope0,Z1,E),V(0,E,.1),Seats,false,4.5);
}
void FCoach::Stripe(Batch& M,double Z0,double Z1,C K,double Up) const
{
    const FSkin Coat(M,ESurf::Plastic);const auto Xs=Stations();const int N=Xs.Num();TArray<double,TInlineAllocator<4>> Zs;Zs.Add(Z0);if(Z0<Waist-1.2&&Z1>Waist+1.2){Zs.Add(Waist-1.1);Zs.Add(Waist+1.1);}Zs.Add(Z1);const int R=Zs.Num();
    for(double E:{-1.,1.})
    {
        const int Base=M.Pos.Num();for(int I=0;I<N;++I)
        {
            const double In=FMath::Max(Tip((Xs[I]-X0)/Nose),Tip((X1-Xs[I])/Tail)),Way=Xs[I]<(X0+X1)*.5?-1.:1.;const V Nn=V(Way*FMath::Sqrt(FMath::Max(0.,1-FMath::Square(1-In))),E*(1-In),0).GetSafeNormal();
            for(double Z:Zs){const double S=Xs[I];V Q=On(S,FMath::Max(Z,Low(S)),E);const double Lift=FMath::Clamp((Z-Waist-1.1)/FMath::Max(1.,Top-Waist-1.1),0.,1.);if(Way<0&&Rake>0)Q.X+=Rake*Lift*FMath::Clamp(1.-(S-X0)/FMath::Max(Nose,Rake*1.7),0.,1.);if(Way>0&&Back>0)Q.X-=Back*Lift*FMath::Clamp(1.-(X1-S)/FMath::Max(Tail,Back*1.7),0.,1.);M.Vertex(Q+Nn*Up,Nn,K);}
        }
        for(int I=0;I+1<N;++I)for(int J=0;J+1<R;++J){const int A=Base+I*R+J;Sew(M,A,A+1,A+1+R,A+R);}
    }
    for(int End:{0,1}){const V Out(End?1:-1,0,0);const double Wide=Half-Corner;const int Base=M.Pos.Num();for(double Z:Zs)for(double E:{-1.,1.}){V Q=End?Behind(E*Wide,Z,Up):Ahead(E*Wide,Z,Up);M.Vertex(Q,Out,K);}for(int J=0;J+1<R;++J){const int A=Base+J*2;Sew(M,A,A+1,A+3,A+2);}}
}
void FCabin::Draw(Batch& M,std::initializer_list<double> Posts) const
{
    {
        const FSkin Coat(M,ESurf::Plastic);
        Stack(M,{{F0-.8,B0+.8,-W0-.8,W0+.8,Round+.6,Z0-3,Rubber0},{F0-.8,B0+.8,-W0-.8,W0+.8,Round+.6,Z0+1,Rubber0},{F0,B0,-W0,W0,Round,Z0+1.3,Rubber0}});
        Stack(M,{{F0,B0,-W0,W0,Round,Z0-2,Shade(Paint,.94)},{F1,B1,-W1,W1,Round,Z1,Paint},{F1,B1,-W1,W1,Round,Z1,Shade(Paint,.7)},{F1-1.8,B1+1.8,-W1-1.6,W1+1.6,Round+1.4,Z1+.2,Shade(Paint,.8)},{F1-1.8,B1+1.8,-W1-1.6,W1+1.6,Round+1.4,Z1+.2,Roof},{F1-1.8,B1+1.8,-W1-1.6,W1+1.6,Round+1.4,Z1+2.4,Roof},
            {F1-.4,B1+.4,-W1-.4,W1+.4,Round+.6,Z1+4.4,Roof},{F1+4,B1-4,-W1+3.6,W1-3.6,Round-1,Z1+6.4,Shade(Roof,1.02)},{F1+15,B1-15,-W1+13,W1-13,Round-4,Z1+7.6,Shade(Roof,1.03)}});
    }
    const double Long=B0-F0,U0=Round*.62/Long,Gap=2.6/Long;TArray<double,TInlineAllocator<6>> U;U.Add(U0);for(double Q:Posts){U.Add(Q-Gap);U.Add(Q+Gap);}U.Add(1.-U0);
    for(double E:{-1.,1.})for(int I=0;I+1<U.Num();I+=2)Windscreen(M,Flank(U[I],.07,E),Flank(U[I+1],.07,E),Flank(U[I+1],.92,E),Flank(U[I],.92,E),V(0,E,.2),1,false,4);
    const double S=1.-Round*.5/W0;Windscreen(M,Fore(-S,.05),Fore(S,.05),Fore(S*.985,.93),Fore(-S*.985,.93),V(-1,0,.6),2,true,6);Windscreen(M,Aft(-S,.12),Aft(S,.12),Aft(S*.985,.93),Aft(-S*.985,.93),V(1,0,.4),2,false,6);
}

// ---------------------------------------------------------------- fittings

void Windscreen(Batch& M,V A,V B,V D,V E,V Out,int Seats,bool Wheel0,double Round)
{
    const V Nn=[&]{const V X=V::CrossProduct(B-A,D-A).GetSafeNormal();return (X|Out)<0?-X:X;}();
    // Glass on wheels mirrors the sky and never shows a room: the normals look up far enough for M_Clay to take it for a flat pane.
    const V Flat=V(Nn.X,Nn.Y,0).GetSafeNormal(),Shine=(Flat*.545+V(0,0,.84)).GetSafeNormal();auto At=[&](double U,double T,double Up){return FMath::Lerp(FMath::Lerp(A,B,U),FMath::Lerp(E,D,U),T)+Nn*Up;};
    const double Long=(B-A).Size(),High=(E-A).Size();
    {const FSkin Frame0(M,ESurf::Plastic);Plaque(M,A,B,D,E,Round,0,-.5,.6,.5,Rubber0,nullptr,Out);}
    const FSkin Clear(M,ESurf::Glass);Plaque(M,A,B,D,E,FMath::Max(1.,Round-1.),1.7,.5,.9,.3,Smoked,&Shine,Out);
    if(!M.Detail)return;
    auto Shape=[&](double U0,double U1,double T0,double T1,double R,C K,double Up){Plaque(M,At(U0,T0,0),At(U1,T0,0),At(U1,T1,0),At(U0,T1,0),R,0,Up-.05,Up,.1,K,&Shine,Out);};
    const double Rim=2.4/Long,Low=2.4/High;constexpr C Inside=0x35505e;
    // Dashboard or door sill, backs of the seats with their head rests, the wheel, two glints.
    Shape(Rim,1-Rim,Low,Low+.13,1,0x2f4753,1.);
    for(int I=0;I<Seats;++I){const double Mid=(I+.5)/Seats+(Seats==1?.10:I?-.03:.03),W=FMath::Min(.17,8.6/Long);Shape(Mid-W,Mid+W,Low+.1,.52,2,Inside,1.02);Shape(Mid-W*.6,Mid+W*.6,.56,.76,1.6,Inside,1.02);}
    if(Wheel0){TArray<V,TInlineAllocator<12>> Ring;const double R=7.4;for(int I=0;I<=9;++I){const double T=PI*(.02+.96*I/9.);Ring.Add(At(.5+(FMath::Cos(T)*R+Long*.225)/Long,Low+(FMath::Sin(T)*R*1.15+2)/High,1.15));}const int I0=M.Pos.Num();Seam(M,Ring,Nn,1.7,0x1d2d36);for(int I=I0;I<M.Pos.Num();++I)M.Nrm[I]=M.Frame.TransformVectorNoScale(Shine);}
    const double Run=High*.55/Long;for(int I=0;I<2;++I){const double U0=.14+I*(8./Long+.03),W=(I?2.2:5.4)/Long;if(U0+W+Run>1-Rim*2)break;const int I0=M.Pos.Num();const V Q[4]={At(U0,Low,1.22),At(U0+W,Low,1.22),At(U0+W+Run,1-Low,1.22),At(U0+Run,1-Low,1.22)};for(const V& P0:Q)M.Vertex(P0,Shine,0xd7f1fb);Sew(M,I0,I0+1,I0+2,I0+3);}
}
static void Corners(V Mid,V Out,double Wide,double High,V Q[4])
{
    const V Across=V::CrossProduct(V::UpVector,Out).GetSafeNormal()*Wide*.5,Up=V::CrossProduct(Out.GetSafeNormal(),Across.GetSafeNormal())*High*.5;Q[0]=Mid-Across-Up;Q[1]=Mid+Across-Up;Q[2]=Mid+Across+Up;Q[3]=Mid-Across+Up;
}
void HeadLamp(Batch& M,V Mid,V Out,double Wide,double High,C Lens)
{
    // Housing, mirror, lens, bulb.
    V Q[4];Corners(Mid,Out,Wide,High,Q);const double R=FMath::Min(Wide,High)*.42;{const FSkin Shell(M,ESurf::Plastic);Plaque(M,Q[0],Q[1],Q[2],Q[3],R,0,-3,1.1,.7,Rubber0,nullptr,Out);Plaque(M,Q[0],Q[1],Q[2],Q[3],R,1.1,1,1.7,.4,Chrome,nullptr,Out);}
    const FSkin Shine(M,ESurf::Glow);Plaque(M,Q[0],Q[1],Q[2],Q[3],R,1.9,1.6,2.5,.9,Lens,nullptr,Out);const V Nn=Out.GetSafeNormal();const double B=FMath::Min(Wide,High)*.2;V P0[4];Corners(Mid+Nn*2.3,Out,B*2,B*2,P0);Plaque(M,P0[0],P0[1],P0[2],P0[3],B,0,0,.7,.5,0xffffff,nullptr,Out);
}
void TailLamp(Batch& M,V Mid,V Out,double Wide,double High)
{
    // Three fields in one housing: indicator, brake, reverse.
    V Q[4];Corners(Mid,Out,Wide,High,Q);{const FSkin Shell(M,ESurf::Plastic);Plaque(M,Q[0],Q[1],Q[2],Q[3],2.4,0,-3,1,.6,Rubber0,nullptr,Out);}
    const FSkin Shine(M,ESurf::Glow);const bool Tall=High>Wide;auto Part=[&](double A,double B,C K){V E[4];for(int I=0;I<4;++I){const double S=(I==1||I==2)?1:0,T=I>1?1:0,U=Tall?S:FMath::Lerp(A,B,S),W=Tall?FMath::Lerp(A,B,T):T;E[I]=FMath::Lerp(FMath::Lerp(Q[0],Q[1],U),FMath::Lerp(Q[3],Q[2],U),W);}Plaque(M,E[0],E[1],E[2],E[3],1.6,.9,.9,1.9,.6,K,nullptr,Out);};
    Part(.03,.28,0xf4f1ea);Part(.28,.74,LampRed);Part(.74,.97,Amber);
}
void NumberPlate(Batch& M,V Mid,V Out,double Wide)
{
    const FSkin Shell(M,ESurf::Plastic);V Q[4];Corners(Mid,Out,Wide,Wide*.34,Q);Plaque(M,Q[0],Q[1],Q[2],Q[3],1.4,0,-1,.7,.4,Ink,nullptr,Out);Plaque(M,Q[0],Q[1],Q[2],Q[3],1,.8,.6,.95,.2,White,nullptr,Out);
    V E[4];for(int I=0;I<4;++I)E[I]=FMath::Lerp(Q[I],Mid,.42);const V Nn=Out.GetSafeNormal()*.35;Plaque(M,E[0]+Nn,E[1]+Nn,E[2]+Nn,E[3]+Nn,.6,0,.6,.75,.1,0x3f7fb0,nullptr,Out);
}
void Grille(Batch& M,V Mid,V Out,double Wide,double High,int Bars,C Bar)
{
    const FSkin Shell(M,ESurf::Plastic);V Q[4];Corners(Mid,Out,Wide,High,Q);Plaque(M,Q[0],Q[1],Q[2],Q[3],High*.4,0,-1.6,.8,.6,Rubber0,nullptr,Out);Plaque(M,Q[0],Q[1],Q[2],Q[3],High*.36,1.2,.7,.85,.1,0x0f1417,nullptr,Out);
    const V Nn=Out.GetSafeNormal();for(int I=0;I<Bars;++I){const double T=(I+1.)/(Bars+1.);const V A=FMath::Lerp(Q[0],Q[3],T)+Nn*1.2,B=FMath::Lerp(Q[1],Q[2],T)+Nn*1.2;Rod(M,FMath::Lerp(A,B,.035),FMath::Lerp(A,B,.965),FMath::Min(.8,High*.09),Bar,5);}
}
void WingMirror(Batch& M,V Foot,double E,C K,double Size)
{
    const FSpot Spot(M,Foot,0,Size);const FSkin Shell(M,ESurf::Plastic);Rod(M,V(0,-E*2,0),V(-1.5,E*4.4,2.4),1.3,Rubber0,5);
    const V O(-1.6,E*8.4,4.6);Stack(M,{{O.X-2.4,O.X+2.6,O.Y-4,O.Y+4,2,O.Z-4,Rubber0},{O.X-3.2,O.X+3,O.Y-5,O.Y+5,2.6,O.Z-2.6,Rubber0},{O.X-3.2,O.X+3,O.Y-5,O.Y+5,2.6,O.Z-2.6,K},{O.X-3.2,O.X+3,O.Y-5,O.Y+5,2.6,O.Z+2.6,K},{O.X-2,O.X+2.4,O.Y-3.8,O.Y+3.8,2,O.Z+4,K}},true);
    const FSkin Clear(M,ESurf::Glass);const V Shine(.5,0,.86);Plaque(M,V(O.X+3,O.Y-3.8,O.Z-2.6),V(O.X+3,O.Y+3.8,O.Z-2.6),V(O.X+3,O.Y+3.8,O.Z+2.8),V(O.X+3,O.Y-3.8,O.Z+2.8),1.6,0,-.2,.4,.3,0xcfe6ee,&Shine,V(1,0,0));
}
void MudFlap(Batch& M,V Top,double Wide,double High){const FSkin Shell(M,ESurf::Plastic);Soft(M,Top-V(0,0,High*.5),{1.6,Wide,High},Rubber0,FRotator(-4,0,0),.6);Soft(M,Top+V(1,0,-High*.62),{.8,Wide*.5,High*.2},Steel,FRotator(-4,0,0),.3);}
void SpinLight(Batch& M,V At,C K,double R)
{
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{R*1.2,-1,Rubber0},{R*1.2,1.6,Rubber0},{R*.96,2.6,Rubber0}},10);}
    {const FSkin Shine(M,ESurf::Glow);Lathe(M,At,{{R*.86,2,K},{R*.86,R*.9,K},{R*.6,R*1.3,Shade(K,1.15)},{0,R*1.42,Shade(K,1.15)}},10);}
    const FSkin Wire(M,ESurf::Metal);for(int I=0;I<2;++I){const V D=Rad(I*PI*.5+.4,R*1.02);Pipe(M,{At-D+V(0,0,2),At-D*.96+V(0,0,R*.95),At+V(0,0,R*1.6),At+D*.96+V(0,0,R*.95),At+D+V(0,0,2)},.55,Steel,3);}
}
}
