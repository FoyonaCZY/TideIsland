#include "IslandCoach.h"
#include "IslandRoads.h"

// What stands around on working lots: poured floors with edges and joints, raised slabs, cabinets, canopies, ladders, containers.
namespace Tide::Clay::Kit
{
// A flat patch that follows the slope of a lot. Ink darkens the middle and fades out at the rim, for oil and damp.
static void Stain(FSite& S,P At,double Long,double Wide,double Turn,C K,double Ink0,int Salt)
{
    Batch& M=S.M;constexpr int N=16;const int I=M.Vertex(S.Floor(At.X,At.Y,4.3),V::UpVector,Shade(K,1-Ink0));
    for(int Ring=0;Ring<2;++Ring)for(int J=0;J<N;++J){const double A=J*2*PI/N,R=(Ring?1.:.62)*(1+.13*FMath::Sin(A*3+Salt)+.08*FMath::Sin(A*5+Salt*2.));const double C0=FMath::Cos(Turn),S0=FMath::Sin(Turn),X=FMath::Cos(A)*Long*.5*R,Y=FMath::Sin(A)*Wide*.5*R;M.Vertex(S.Floor(At.X+X*C0-Y*S0,At.Y+X*S0+Y*C0,4.3),V::UpVector,Ring?K:Shade(K,1-Ink0*.8));}
    for(int J=0;J<N;++J){const int A=I+1+J,B=I+1+(J+1)%N;M.TriangleIndex(I,A,B);M.TriangleIndex(A,A+N,B+N);M.TriangleIndex(A,B+N,B);}
}
void YardFloor(FSite& S,double X0,double X1,double Y0,double Y1,C K,ESurf Surf)
{
    // Poured in bays of about 1.2 m that never came out in quite the same tone, joints cut between them, a flush edge of stones, a gully, a few stains.
    Pad(S,X0,X1,Y0,Y1,K,Surf);if(!S.Done())return;Batch& M=S.M;const bool Tar=Surf==ESurf::Asphalt;
    const double Out=1,In=9;const int NX=FMath::Max(1,FMath::RoundToInt((X1-X0-In*2)/122)),NY=FMath::Max(1,FMath::RoundToInt((Y1-Y0-In*2)/122));const double SX=(X1-X0-In*2)/NX,SY=(Y1-Y0-In*2)/NY;
    auto Line=[&](P A,P B,double Wide,double Z,C Tint){const int N=FMath::Max(1,FMath::CeilToInt((B-A).Size()/52));TArray<V,TInlineAllocator<24>> Path;for(int I=0;I<=N;++I){const P Q=FMath::Lerp(A,B,double(I)/N);Path.Add(S.Floor(Q.X,Q.Y,Z));}Seam(M,Path,V::UpVector,Wide,Tint);};
    if(!Tar)
    {
        const FSkin Bay0(M,Surf);constexpr int Cut=3;for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){const C T=Vary(K,I,J,S.Seed+7,.045);const int B=M.Pos.Num();for(int U=0;U<=Cut;++U)for(int W=0;W<=Cut;++W)M.Vertex(S.Floor(X0+In+(I+double(U)/Cut)*SX,Y0+In+(J+double(W)/Cut)*SY,4.15),V::UpVector,T);for(int U=0;U<Cut;++U)for(int W=0;W<Cut;++W){const int A=B+U*(Cut+1)+W;M.TriangleIndex(A,A+Cut+1,A+Cut+2);M.TriangleIndex(A,A+Cut+2,A+1);}}
        for(int I=1;I<NX;++I)Line({X0+In+I*SX,Y0+In},{X0+In+I*SX,Y1-In},1.5,4.26,Shade(K,.74));for(int J=1;J<NY;++J)Line({X0+In,Y0+In+J*SY},{X1-In,Y0+In+J*SY},1.5,4.26,Shade(K,.74));
    }
    {
        // Edge stones, level with the floor so that a trolley rolls over them.
        const FSkin Stone0(M,ESurf::Stone);constexpr double R=11;TArray<P,TInlineAllocator<96>> Way,Normal;auto Side0=[&](P A,P B,P N){const int C0=FMath::Max(1,FMath::CeilToInt((B-A).Size()/60));for(int I=0;I<=C0;++I){Way.Add(FMath::Lerp(A,B,double(I)/C0));Normal.Add(N);}};auto Turn=[&](P Mid,double A0){for(int I=1;I<4;++I){const double A=A0+I*PI/8;const P D(FMath::Cos(A),FMath::Sin(A));Way.Add(Mid+D*R);Normal.Add(D);}};
        const double L=X0-Out,H=X1+Out,B=Y0-Out,T=Y1+Out;Side0({L+R,B},{H-R,B},{0,-1});Turn({H-R,B+R},-PI*.5);Side0({H,B+R},{H,T-R},{1,0});Turn({H-R,T-R},0);Side0({H-R,T},{L+R,T},{0,1});Turn({L+R,T-R},PI*.5);Side0({L,T-R},{L,B+R},{-1,0});Turn({L+R,B+R},PI);
        const int N=Way.Num(),Base=M.Pos.Num();const C Rock=0xb4bdbf;constexpr double Off[]={0,0,-1.2,-8.6,-9.4},Up[]={-10,4.4,5.3,5.3,4.1},Nz[]={0,.8,4,4,1},Nout[]={1,1,.4,-.2,-1},Tone0[]={.7,.96,1.04,1,.7};
        for(int Row=0;Row<5;++Row)for(int I=0;I<N;++I){const P Q=Way[I]+Normal[I]*Off[Row];M.Vertex(S.Floor(Q.X,Q.Y,Up[Row]),V(Normal[I].X*Nout[Row],Normal[I].Y*Nout[Row],Nz[Row]).GetSafeNormal(),Shade(Rock,Tone0[Row]));}
        for(int Row=0;Row<4;++Row)for(int I=0;I<N;++I)Sew(M,Base+Row*N+I,Base+Row*N+(I+1)%N,Base+(Row+1)*N+(I+1)%N,Base+(Row+1)*N+I);
        for(int I=0;I<N;++I)if((Way[I]-Way[(I+N-1)%N]).Size()>20){const P A=Way[I]+Normal[I]*.2,Z=Way[I]-Normal[I]*9.2;Seam(M,{S.Floor(A.X,A.Y,5.5),S.Floor(Z.X,Z.Y,5.5)},V::UpVector,1.1,Shade(Rock,.7));}
    }
    {
        const FSkin Skin0(M,Surf);auto R=[&](int I){return Noise(I,S.Seed%991,83);};const double Dx=X1-X0-90,Dy=Y1-Y0-90;for(int I=0;I<(NX*NY>9?5:3);++I)Stain(S,{X0+45+R(I*4)*Dx,Y0+45+R(I*4+1)*Dy},38+R(I*4+2)*46,24+R(I*4+3)*26,R(I+40)*3,Tar?Shade(K,.98):K,Tar?.26:.17,I+S.Seed);
        // The gully everything drains to, near the street.
        const V Q=S.Floor(X0+34,Y0+(Y1-Y0)*(.32+.36*R(60)),4.2);const FSkin Metal0(M,ESurf::Metal);auto Rect=[&](double A,double B,double Z,C T){Face(M,Q+V(-A,-B,Z),Q+V(A,-B,Z),Q+V(A,B,Z),Q+V(-A,B,Z),T);};Rect(12,15,.4,0x7d8990);Rect(10,13,.7,0x12181c);for(int I=-2;I<=2;++I)Soft(M,Q+V(0,I*5,1),{20,2.6,1},0x66727a,FRotator::ZeroRotator,.3);
    }
    // Grass finds the joint along the outside.
    if(!M.Instanced)return;for(int I=0;I<10;++I){const double T=Noise(I,S.Seed%997,85);const int D=int(Noise(I,S.Seed%997,86)*3.99);const P Q=D==0?P(X0-3,FMath::Lerp(Y0+20,Y1-20,T)):D==1?P(X1+3,FMath::Lerp(Y0+20,Y1-20,T)):P(FMath::Lerp(X0+20,X1-20,T),D==2?Y0-3:Y1+3);const FSpot Spot(M,S.Floor(Q.X,Q.Y,0),T*360,.62+.4*Noise(I,3,87));Roads::Model(M,Roads::EGear::Tuft);}
}
void Platform(Batch& M,V Lo,V Hi,double Round,C K,double Tile,C Edge)
{
    // Raised slab: a shadow at the ground, marks of the shuttering on its sides, a lip with stones, cut joints on top.
    const FSkin Slab0(M,ESurf::Concrete);const double Wx=Hi.X-Lo.X,Wy=Hi.Y-Lo.Y,Deep=Hi.Z-Lo.Z;const C Rim=Edge?Edge:Shade(K,1.04);
    Stack(M,{{Lo.X+1.4,Hi.X-1.4,Lo.Y+1.4,Hi.Y-1.4,Round,Lo.Z,Shade(K,.66)},{Lo.X+1.4,Hi.X-1.4,Lo.Y+1.4,Hi.Y-1.4,Round,Hi.Z-6,Shade(K,.88)},{Lo.X+1.4,Hi.X-1.4,Lo.Y+1.4,Hi.Y-1.4,Round,Hi.Z-6,Shade(K,.7)},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Hi.Z-5.2,Shade(Rim,.92)},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Hi.Z-1,Rim},{Lo.X+1,Hi.X-1,Lo.Y+1,Hi.Y-1,Round,Hi.Z,Rim},{Lo.X+13,Hi.X-13,Lo.Y+13,Hi.Y-13,FMath::Max(1.,Round-9),Hi.Z,Rim},{Lo.X+13,Hi.X-13,Lo.Y+13,Hi.Y-13,FMath::Max(1.,Round-9),Hi.Z,Shade(K,.7)},{Lo.X+14,Hi.X-14,Lo.Y+14,Hi.Y-14,FMath::Max(1.,Round-9),Hi.Z,Shade(K,.7)},{Lo.X+14,Hi.X-14,Lo.Y+14,Hi.Y-14,FMath::Max(1.,Round-9),Hi.Z,K}},false,3);
    const int NX=FMath::Max(1,FMath::RoundToInt((Wx-28)/Tile)),NY=FMath::Max(1,FMath::RoundToInt((Wy-28)/Tile));const double Sx=(Wx-28)/NX,Sy=(Wy-28)/NY;
    for(int I=1;I<NX;++I)Seam(M,{V(Lo.X+14+I*Sx,Lo.Y+14,Hi.Z+.12),V(Lo.X+14+I*Sx,Hi.Y-14,Hi.Z+.12)},V::UpVector,1.4,Shade(K,.76));for(int I=1;I<NY;++I)Seam(M,{V(Lo.X+14,Lo.Y+14+I*Sy,Hi.Z+.12),V(Hi.X-14,Lo.Y+14+I*Sy,Hi.Z+.12)},V::UpVector,1.4,Shade(K,.76));
    for(double E:{0.,1.}){const int A=FMath::Max(1,int(Wx/64)),B=FMath::Max(1,int(Wy/64));for(int I=1;I<A;++I){const double X=Lo.X+Wx*I/A,Y=E?Hi.Y:Lo.Y,S=E?-1:1;Seam(M,{V(X,Y-S*.15,Hi.Z-5),V(X,Y-S*.15,Hi.Z-1)},V(0,-S,0),1,Shade(Rim,.7));Seam(M,{V(X,Y+S,Hi.Z+.12),V(X,Y+S*13,Hi.Z+.12)},V::UpVector,1,Shade(Rim,.74));}for(int I=1;I<B;++I){const double Y=Lo.Y+Wy*I/B,X=E?Hi.X:Lo.X,S=E?-1:1;Seam(M,{V(X-S*.15,Y,Hi.Z-5),V(X-S*.15,Y,Hi.Z-1)},V(-S,0,0),1,Shade(Rim,.7));Seam(M,{V(X+S,Y,Hi.Z+.12),V(X+S*13,Y,Hi.Z+.12)},V::UpVector,1,Shade(Rim,.74));}}
    if(Deep>22)for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(V(Lo.X+1.4,Lo.Y+1.4,Lo.Z),V(Hi.X-1.4,Hi.Y-1.4,Hi.Z),D,&L);const int N=FMath::Max(1,int(L/96));for(int I=1;I<N;++I)Seam(M,{F.At(L*I/N,FMath::Max(0.,Deep-100),.15),F.At(L*I/N,Deep-6.6,.15)},F.N,1.2,Shade(K,.74));for(int I=0;I<N;++I)for(double T:{.25,.75})Plaque(M,F,L*(I+T)/N-1.8,L*(I+T)/N+1.8,Deep-17,Deep-13.4,1.8,0,.12,.05,Shade(K,.6));}
}
void Cabinet(Batch& M,V Lo,V Hi,int Dir,C K,int Doors,int Icon,C Mark)
{
    // Steel cabinet on a plinth: a cap that sheds rain, doors with hinges, swing handles and lock, louvres low down, a sign.
    double L=0;const FFace F=SideOf(V(Lo.X,Lo.Y,Lo.Z+8),Hi,Dir,&L);const double H=Hi.Z-Lo.Z-8;
    {const FSkin Slab0(M,ESurf::Concrete);Stack(M,{{Lo.X-3,Hi.X+3,Lo.Y-3,Hi.Y+3,3,Lo.Z-8,Shade(Concrete,.8)},{Lo.X-3,Hi.X+3,Lo.Y-3,Hi.Y+3,3,Lo.Z+4,Shade(Concrete,.95)},{Lo.X-2,Hi.X+2,Lo.Y-2,Hi.Y+2,3,Lo.Z+5,Concrete}});}
    const FSkin Shell(M,ESurf::Plastic);Stack(M,{{Lo.X+3,Hi.X-3,Lo.Y+3,Hi.Y-3,2,Lo.Z+4,Shadow0},{Lo.X+3,Hi.X-3,Lo.Y+3,Hi.Y-3,2,Lo.Z+8,Shadow0}});Stack(M,{{Lo.X,Hi.X,Lo.Y,Hi.Y,3,Lo.Z+8,Shade(K,.8)},{Lo.X,Hi.X,Lo.Y,Hi.Y,3,Hi.Z-5,K}},true);
    Stack(M,{{Lo.X,Hi.X,Lo.Y,Hi.Y,3,Hi.Z-5.4,Shade(K,.6)},{Lo.X-2.4,Hi.X+2.4,Lo.Y-2.4,Hi.Y+2.4,4,Hi.Z-4.6,Shade(K,.9)},{Lo.X-2.4,Hi.X+2.4,Lo.Y-2.4,Hi.Y+2.4,4,Hi.Z-2,K},{Lo.X+4,Hi.X-4,Lo.Y+4,Hi.Y-4,4,Hi.Z+1.6,Shade(K,1.04)}});
    for(int I=0;I<Doors;++I)
    {
        const double A=3+(L-6)*I/Doors+.8,B=3+(L-6)*(I+1)/Doors-.8;Plaque(M,F,A,B,3,H-9,2,0,1.3,.7,Shade(K,1.02));const bool Flip=I%2==1;for(double T:{.16,.84})Hinge(M,F.At(Flip?B-.4:A+.4,3+(H-12)*T,1.6),4.4,Shade(K,.72));const double Hx=Flip?A+4:B-4;Plaque(M,F,Hx-1.7,Hx+1.7,H*.42,H*.58,1.2,1.2,2.2,.4,Rubber0);Soft(M,F.At(Hx,H*.5,3),V(1.6)+F.N.GetAbs()*.6+V(0,0,H*.09),Steel,FRotator::ZeroRotator,.5);
        if(B-A>17)Louvres(M,F,A+4,B-4,6,FMath::Min(H*.3,20.),4,Shade(K,.95));if(Icon)SignIcon(M,F,(A+B)*.5,H*.66,1.6,FMath::Min(B-A,H*.4)*.62,Icon,Mark);
    }
    for(int D=0;D<4;++D)if(D!=Dir){double W=0;const FFace G=SideOf(V(Lo.X,Lo.Y,Lo.Z+8),Hi,D,&W);Plaque(M,G,4,W-4,5,H-10,2,0,.6,.5,Shade(K,.98));if(W>26&&(D^1)!=Dir)Louvres(M,G,W*.5-9,W*.5+9,H*.62,H*.62+12,4,Shade(K,.95));}
}
void Canopy(Batch& M,V Lo,V Hi,double Round,C Edge,C Line)
{
    // Steel canopy: seams and a gutter with outlets on top, a coloured fascia in panels, ceiling boards with lamps below.
    const FSkin Shell(M,ESurf::Plastic);const double Wx=Hi.X-Lo.X,Wy=Hi.Y-Lo.Y,Band=FMath::Min(Hi.Z-Lo.Z,14.);
    Stack(M,{{Lo.X+5,Hi.X-5,Lo.Y+5,Hi.Y-5,Round-4,Lo.Z+1,0xdde4e6},{Lo.X+1,Hi.X-1,Lo.Y+1,Hi.Y-1,Round,Lo.Z,Shade(Edge,.8)},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+1.4,Edge},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+Band*.62,Edge},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+Band*.62,Line},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+Band*.84,Line},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+Band*.84,White},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Hi.Z,White},{Lo.X+1.4,Hi.X-1.4,Lo.Y+1.4,Hi.Y-1.4,Round,Hi.Z+1.4,White},{Lo.X+6,Hi.X-6,Lo.Y+6,Hi.Y-6,Round-4,Hi.Z+1.4,Shade(White,.98)},{Lo.X+7,Hi.X-7,Lo.Y+7,Hi.Y-7,Round-4,Hi.Z-1.6,0xb9c3c7},{Lo.X+13,Hi.X-13,Lo.Y+13,Hi.Y-13,Round-8,Hi.Z-1.6,0xb9c3c7},{Lo.X+15,Hi.X-15,Lo.Y+15,Hi.Y-15,Round-8,Hi.Z,0xe3e9ea}},true,4);
    const bool Long=Wy>=Wx;const double Run=(Long?Wy:Wx)-34;const int N=FMath::Max(2,FMath::RoundToInt(Run/34));for(int I=1;I<N;++I){const double T=17+Run*I/N;const V A=Long?V(Lo.X+15,Lo.Y+T,Hi.Z+.9):V(Lo.X+T,Lo.Y+15,Hi.Z+.9),B=Long?V(Hi.X-15,Lo.Y+T,Hi.Z+.9):V(Lo.X+T,Hi.Y-15,Hi.Z+.9);Soft(M,(A+B)*.5,Long?V(Wx-30,1.8,2.2):V(1.8,Wy-30,2.2),0xd3dbdd,FRotator::ZeroRotator,.5);}
    for(double E:{-1.,1.}){const V Q=Long?V((Lo.X+Hi.X)*.5,E<0?Lo.Y+10:Hi.Y-10,Hi.Z-1.5):V(E<0?Lo.X+10:Hi.X-10,(Lo.Y+Hi.Y)*.5,Hi.Z-1.5);Lathe(M,Q,{{3.4,0,Steel},{3,1.6,Steel},{0,2.2,Steel}},8);}
    for(int D=0;D<4;++D){double L=0;const FFace F=SideOf(Lo,Hi,D,&L);const int K=FMath::Max(1,int((L-Round*2)/88));for(int I=0;I<=K;++I){const double A=Round+(L-Round*2)*I/K;Seam(M,{F.At(A,1.6,.16),F.At(A,Hi.Z-Lo.Z-.4,.16)},F.N,.8,Shade(Edge,.72));}}
    const int Nx=FMath::Max(1,int(Wx/110)),Ny=FMath::Max(1,int(Wy/110));for(int I=0;I<Nx;++I)for(int J=0;J<Ny;++J){const V Q(FMath::Lerp(Lo.X+10,Hi.X-10,(I+.5)/Nx),FMath::Lerp(Lo.Y+10,Hi.Y-10,(J+.5)/Ny),Lo.Z+.9);Soft(M,Q,{34,34,1.6},0xc4ced1,FRotator::ZeroRotator,.5);const FSkin Shine(M,ESurf::Glow);Soft(M,Q-V(0,0,.7),{27,27,1.4},0xfff6df,FRotator::ZeroRotator,.4);}
}
void LadderUp(Batch& M,V Foot,V Top,V Out,C K,bool Hoops)
{
    // Two stiles on brackets, round rungs, a cage from head height on.
    const FSkin Metal0(M,ESurf::Metal);const V Up=(Top-Foot).GetSafeNormal(),Side=V::CrossProduct(Up,Out).GetSafeNormal()*5;const double High=(Top-Foot).Size();for(double E:{-1.,1.})Rod(M,Foot+Side*E,Top+Side*E,1,K,5);for(int I=0;I<int(High/9.5);++I)Rod(M,Foot+Up*(5+I*9.5)-Side,Foot+Up*(5+I*9.5)+Side,.65,K,4);
    for(int I=0;I<=int(High/70);++I){const V Q=Foot+Up*FMath::Min(High-3,8+I*70.);for(double E:{-1.,1.})Rod(M,Q+Side*E,Q+Side*E-Out*5,.8,K,4);}
    if(!Hoops||High<110)return;const int N=int((High-62)/34);for(int I=0;I<=N;++I){TArray<V,TInlineAllocator<8>> Ring;for(int J=0;J<=6;++J){const double A=PI*J/6;Ring.Add(Foot+Up*(62+I*34)-Side*1.3*FMath::Cos(A)+Out*FMath::Sin(A)*13);}Pipe(M,Ring,.7,K,4);}for(double A:{.9,1.5708,2.24})Rod(M,Foot+Up*62-Side*1.3*FMath::Cos(A)+Out*FMath::Sin(A)*13,Foot+Up*(62+N*34)-Side*1.3*FMath::Cos(A)+Out*FMath::Sin(A)*13,.6,K,4);
}
void RoofSheet(Batch& M,double X0,double X1,double Y0,double Y1,TFunctionRef<double(double,double)> High,double Thick,C Edge)
{
    // Standing seams from the high side to the gutter, a rolled edge, joints in the fascia, purlins of wood below.
    const int NY=FMath::Max(8,int((Y1-Y0)/34)),Ribs=FMath::Max(4,FMath::RoundToInt((Y1-Y0)/46));const C Rim=Shade(White,.97);TArray<V,TInlineAllocator<48>> Way;auto At=[&](double X,double Y,double Up){return V(X,Y,High(X,Y)+Up);};
    {
        const FSkin Shell(M,ESurf::Plastic);for(int J=1;J<Ribs;++J){const double Y=FMath::Lerp(Y0,Y1,double(J)/Ribs);Way.Reset();for(int I=0;I<=6;++I)Way.Add(At(FMath::Lerp(X0+9,X1-9,I/6.),Y,.5));Pipe(M,Way,1.1,0xd9e0e2,4);}
        for(double X:{X0,X1}){Way.Reset();for(int J=0;J<=NY;++J)Way.Add(At(X,FMath::Lerp(Y0,Y1,double(J)/NY),.6));Pipe(M,Way,2.6,Rim,6);}for(double Y:{Y0,Y1}){Way.Reset();for(int I=0;I<=6;++I)Way.Add(At(FMath::Lerp(X0,X1,I/6.),Y,.6));Pipe(M,Way,2.6,Rim,6);}for(double X:{X0,X1})for(double Y:{Y0,Y1})Ball(M,At(X,Y,.6),V(2.7),Rim,8,6);
        const int Joint=FMath::Max(2,int((Y1-Y0)/120));for(int J=1;J<Joint;++J){const double Y=FMath::Lerp(Y0,Y1,double(J)/Joint);for(double E:{-1.,1.}){const double X=E<0?X0-.3:X1+.3;Seam(M,{At(X,Y,.6-Thick),At(X,Y,-1.6)},V(E,0,0),1,Shade(Edge,.7));}}
    }
    const FSkin Wood0(M,ESurf::Wood);for(int J=0;J<=NY;J+=3){const double Y=FMath::Clamp(FMath::Lerp(Y0,Y1,double(J)/NY),Y0+6,Y1-6);Way.Reset();for(int I=0;I<=4;++I)Way.Add(At(FMath::Lerp(X0+8,X1-8,I/4.),Y,-Thick-2.4));Pipe(M,Way,3,0xb98a55,5);}
}
void Panelled(Batch& M,V Lo,V Hi,double Round,C K,double Step,C Band)
{
    const FSkin Shell(M,ESurf::Plastic);const double H=Hi.Z-Lo.Z;const C Low=Band?Band:K;
    Stack(M,{{Lo.X+2,Hi.X-2,Lo.Y+2,Hi.Y-2,Round,Lo.Z-4,Shade(K,.62)},{Lo.X+2,Hi.X-2,Lo.Y+2,Hi.Y-2,Round,Lo.Z+4,Shade(K,.62)},{Lo.X-1,Hi.X+1,Lo.Y-1,Hi.Y+1,Round,Lo.Z+4,Shade(Low,.9)},{Lo.X-1,Hi.X+1,Lo.Y-1,Hi.Y+1,Round,Lo.Z+16,Low},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+17,Shade(Low,1.04)},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Lo.Z+17,K},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Hi.Z-9,K},{Lo.X,Hi.X,Lo.Y,Hi.Y,Round,Hi.Z-9,Shade(K,.7)},{Lo.X-3,Hi.X+3,Lo.Y-3,Hi.Y+3,Round+2,Hi.Z-8,Shade(Low,.9)},{Lo.X-3,Hi.X+3,Lo.Y-3,Hi.Y+3,Round+2,Hi.Z-2,Low},{Lo.X+1,Hi.X-1,Lo.Y+1,Hi.Y-1,Round,Hi.Z,Shade(Low,1.05)}},true);
    for(int D=0;D<4;++D)
    {
        double L=0;const FFace F=SideOf(Lo,Hi,D,&L);const int N=FMath::Max(1,FMath::RoundToInt(L/Step)),Rows=FMath::Max(1,FMath::RoundToInt((H-26)/Step));
        for(int I=1;I<N;++I)Seam(M,{F.At(L*I/N,17,.2),F.At(L*I/N,H-9,.2)},F.N,1.2,Shade(K,.74));for(int J=1;J<Rows;++J){const double Z=17+(H-26)*J/Rows;Seam(M,{F.At(Round*.6,Z,.2),F.At(L-Round*.6,Z,.2)},F.N,1.2,Shade(K,.74));}
        if(M.Detail)for(int I=0;I<N;++I)for(int J=0;J<=Rows;++J)for(double T:{.14,.86}){const double Z=FMath::Clamp(17+(H-26)*J/Rows,20.,H-12);Soft(M,F.At(L*(I+T)/N,Z+(J<Rows?3.4:0),.5),V(1.7)+F.N.GetAbs()*-.5,Shade(K,.82),FRotator::ZeroRotator,.4);}
    }
}
void RoadGate(Batch& M,V At,double Side0,double Long,bool Open)
{
    // Post with a door, a light and a card reader, a boom with its counterweight, skirt and rest.
    const FSkin Shell(M,ESurf::Plastic);Flange(M,At,15,8,Steel);Stack(M,{{At.X-11,At.X+11,At.Y-11,At.Y+11,4,At.Z+2,Shade(Yellow,.8)},{At.X-12,At.X+12,At.Y-12,At.Y+12,4,At.Z+4,Yellow},{At.X-12,At.X+12,At.Y-12,At.Y+12,4,At.Z+54,Yellow},{At.X-13,At.X+13,At.Y-13,At.Y+13,5,At.Z+55,Ink},{At.X-13,At.X+13,At.Y-13,At.Y+13,5,At.Z+58,Ink},{At.X-9,At.X+9,At.Y-9,At.Y+9,4,At.Z+60.4,Shade(Ink,1.2)}},true);const FFace F=SideOf(At-V(12,12,0),At+V(12,12,58),Back);Plaque(M,F,3,21,6,40,2,0,1,.6,Shade(Yellow,1.04));Plaque(M,F,7,17,44,51,1,0,.8,.3,0x1f262b);SpinLight(M,At+V(0,0,60),Amber,4.6);
    const double A=Open?1.18:.04;const V Dn(0,Side0*FMath::Cos(A),FMath::Sin(A)),O=At+V(-15,0,46);Rod(M,O+V(8,0,0),O-V(3,0,0),6,Steel,12);const int N=FMath::Max(4,int(Long/26));for(int I=0;I<N;++I)Rod(M,O+Dn*(Long*I/N),O+Dn*(Long*(I+1)/N),2.8,I%2?C(White):C(Coral),9);Soft(M,O-Dn*13,{6,15,9},Ink,FRotator(0,0,FMath::RadiansToDegrees(Side0>0?A:-A)),1.6);if(!Open){for(int I=2;I<N;I+=2)Rod(M,O+Dn*(Long*I/N),O+Dn*(Long*I/N)-V(0,0,18),.6,Alu,4);Rod(M,O+Dn*(Long-4)-V(0,0,47),O+Dn*(Long-4)-V(0,0,2),1.8,Steel,7);}
}
void Suitcase(Batch& M,V At,double Yaw,double High,C K)
{
    // Hard shell with ribs, zip, wheels, a handle that is pulled out.
    const FSpot Spot(M,At,Yaw);const FSkin Shell(M,ESurf::Plastic);for(double Y:{-9.,9.})for(double X:{-5.,5.})Lathe(M,V(X,Y,0),{{1.4,0,Rubber0},{2.4,1,Rubber0},{2.4,3,Rubber0},{1,4,Rubber0}},8);
    Stack(M,{{-7,7,-12,12,4,3.6,Shade(K,.7)},{-8,8,-13,13,4.6,5,Shade(K,.95)},{-8,8,-13,13,4.6,High-2,K},{-6.6,6.6,-11.6,11.6,4,High,Shade(K,1.06)}},true);for(double Y:{-8.,-4.,0.,4.,8.})for(double E:{-1.,1.})Seam(M,{V(E*8.1,Y,8),V(E*8.1,Y,High-5)},V(E,0,0),1.2,Shade(K,.84));for(double E:{-1.,1.})Seam(M,{V(0,E*13.1,6),V(0,E*13.1,High-3)},V(0,E,0),1,Shade(K,.5));
    for(double Y:{-5.,5.})Rod(M,V(4,Y,High-1),V(4,Y,High+15),.7,Alu,6);Soft(M,V(4,0,High+15.6),{2.6,13,2.4},Ink,FRotator::ZeroRotator,1);Pipe(M,{V(-2,-3.4,High-.6),V(-2,-3,High+2),V(-2,3,High+2),V(-2,3.4,High-.6)},.8,Ink,5);Plaque(M,V(-8.1,3,High*.62),V(-8.1,8,High*.62),V(-8.1,8,High*.76),V(-8.1,3,High*.76),1,0,0,.4,.2,White,nullptr,-V::ForwardVector);
}
void BoxGear(Batch& M,double Long,double Wide,double High,C K,double End)
{
    // Everything a shipping container has besides its ribs. Doors at End (-1 or 1) of X, stands on Z=0.
    const FSkin Shell(M,ESurf::Plastic);const double X=Long*.5,Y=Wide*.5;const C Edge=Shade(K,.84),Cast=Shade(K,.66);
    for(double A:{-1.,1.})for(double B:{-1.,1.}){Soft(M,V(A*(X-2.6),B*(Y-2.6),High*.5),{5.2,5.2,High-8},Edge,FRotator::ZeroRotator,.8);for(double Z:{3.4,High-3.4}){Soft(M,V(A*(X-4.4),B*(Y-3.6),Z),{9.6,8,7.4},Cast,FRotator::ZeroRotator,.8);const V Q(A*(X-4.4),B*(Y+.45),Z);Plaque(M,Q+V(-2.2,0,-1.3),Q+V(2.2,0,-1.3),Q+V(2.2,0,1.3),Q+V(-2.2,0,1.3),1.2,0,0,.15,.05,Shadow0,nullptr,V(0,B,0));}}
    for(double B:{-1.,1.}){Soft(M,V(0,B*(Y-2),2.8),{Long-18,4.6,5.6},Edge,FRotator::ZeroRotator,.8);Soft(M,V(0,B*(Y-1.6),High-2.4),{Long-18,3.6,4.4},Edge,FRotator::ZeroRotator,.8);for(double A:{-.13,.13}){const V Q(A*Long,B*(Y+.4),2.8);Plaque(M,Q+V(-8,0,-1.8),Q+V(8,0,-1.8),Q+V(8,0,1.8),Q+V(-8,0,1.8),1,0,0,.1,.05,Shadow0,nullptr,V(0,B,0));}}
    for(double A:{-1.,1.}){Soft(M,V(A*(X-2),0,2.8),{4.6,Wide-16,5.6},Edge,FRotator::ZeroRotator,.8);Soft(M,V(A*(X-1.6),0,High-2.4),{3.6,Wide-16,4.4},Edge,FRotator::ZeroRotator,.8);}
    const FFace F=End<0?FFace{V(-X,Y,0),V(0,-1,0),V(-1,0,0)}:FFace{V(X,-Y,0),V(0,1,0),V(1,0,0)};
    for(int I=0;I<2;++I){const double A=I?Wide*.5+.7:5.6,B=I?Wide-5.6:Wide*.5-.7;Plaque(M,F,A,B,6.4,High-6,1,-2,-.4,.6,Shade(K,.96));for(int J=0;J<2;++J){const double Q=FMath::Lerp(A,B,J?.72:.3);Rod(M,F.At(Q,7.4,1.2),F.At(Q,High-7,1.2),.95,Alu,6);for(double Z:{8.,High*.34,High*.66,High-7.6})Soft(M,F.At(Q,Z,.8),{3,3.4,2},Steel,FRotator::ZeroRotator,.4);Soft(M,F.At(Q+(I?-4:4),High*.44,1.8),{1.4,9,1.6},Alu,FRotator::ZeroRotator,.4);}for(double Z:{.16,.4,.64,.88})Soft(M,F.At(I?B+.6:A-.6,High*Z,.4),{2.6,3.6,3.4},Cast,FRotator::ZeroRotator,.5);}
    Plaque(M,F,Wide*.5+5,Wide*.5+15,High*.72,High*.86,.8,-.4,.1,.1,White);for(int I=0;I<3;++I)PlateOn(M,F,Wide*.5+6.4,Wide*.5+13.4-I*1.6,High*(.75+I*.032),High*(.763+I*.032),.2,0x4b5a64);
}
void Patch(FSite& S,V At,double Long,double Wide,C K,int Salt)
{
    Batch& M=S.M;const FSkin Loose(M,ESurf::Soil);constexpr int N=64;const C Edge=Mix(K,0x8a9a52,.45);const int I=M.Vertex(S.Floor(At.X,At.Y,3.2),V::UpVector,K);
    constexpr double Rs[]={.5,.8,.94,1.04},Up[]={3.2,2.9,1.4,-3};for(int R=0;R<4;++R)for(int J=0;J<N;++J){const double A=J*2*PI/N,W=1+(R?.075*FMath::Sin(A*3+Salt)+.045*FMath::Sin(A*7+Salt*1.7)+(R>1?.016*FMath::Sin(A*15+Salt):0):0),X=FMath::Cos(A),Y=FMath::Sin(A),Sq=1./FMath::Pow(FMath::Pow(FMath::Abs(X),2.7)+FMath::Pow(FMath::Abs(Y),2.7),1/2.7);M.Vertex(S.Floor(At.X+X*Sq*Long*.5*Rs[R]*W,At.Y+Y*Sq*Wide*.5*Rs[R]*W,Up[R]),V(X*R*.12,Y*R*.12,1).GetSafeNormal(),R==3?Edge:R==2?Mix(K,Edge,.4):Vary(K,J,R,Salt,.03));}
    for(int J=0;J<N;++J)M.TriangleIndex(I,I+1+J,I+1+(J+1)%N);for(int R=0;R<3;++R)for(int J=0;J<N;++J){const int A=I+1+R*N+J,B=I+1+R*N+(J+1)%N;M.TriangleIndex(A,A+N,B+N);M.TriangleIndex(A,B+N,B);}
    // A few stones and dimples.
    for(int J=0;J<14;++J){const double A=Noise(J,1,Salt)*6.3,Rr=.25+.62*Noise(J,2,Salt);const V Q=S.Floor(At.X+FMath::Cos(A)*Rr*Long*.5,At.Y+FMath::Sin(A)*Rr*Wide*.5,3);const double Sz=1.2+2*Noise(J,3,Salt);M.Oval(Q,V(Sz*1.3,Sz,Sz*.7),J%3?Shade(K,.86):C(0xb9b4a6),6,3);}
}
void Bale(Batch& M,V At,double Yaw,V Size,C K,int Seed)
{
    const FSpot Spot(M,At,Yaw);const V H=Size*.5;const FSkin Shell(M,ESurf::Plastic);Soft(M,V(0,0,H.Z),Size-V(3),Shade(K,.7),FRotator::ZeroRotator,2.4);const C Mixed[]={K,Shade(K,.86),Mix(K,White,.4),Mix(K,0xc9cdd0,.6),Shade(K,1.12),Mix(K,0x59646c,.3)};
    // Crushed things that stick out of every face.
    for(int D=0;D<5;++D){double L=Size.X;FFace F=D<4?SideOf(V(-H.X,-H.Y,0),V(H.X,H.Y,Size.Z),D,&L):FFace{V(-H.X,-H.Y,Size.Z),V(1,0,0),V(0,0,1)};const double Tall=D<4?Size.Z:Size.Y;const int A=FMath::Max(3,int(L/11)),B=FMath::Max(3,int(Tall/11));for(int I=0;I<A;++I)for(int J=0;J<B;++J){const int Id=I*7+J*13+D*31;const double U=L*(I+.5+.5*(Noise(Id,1,Seed)-.5))/A,W=Tall*(J+.5+.5*(Noise(Id,2,Seed)-.5))/B,R=5+2.6*Noise(Id,3,Seed),Deep=-1.4+2.8*Noise(Id,4,Seed);auto Q=[&](double X,double Y){const double C0=FMath::Cos(Noise(Id,5,Seed)*1.6),S0=FMath::Sin(Noise(Id,5,Seed)*1.6),X1=FMath::Clamp(U+X*C0-Y*S0,1.,L-1),Y1=FMath::Clamp(W+X*S0+Y*C0,1.,Tall-1);return D<4?F.At(X1,Y1,Deep):V(-H.X+X1,-H.Y+Y1,Size.Z+Deep-1);};Plaque(M,Q(-R,-R*.7),Q(R,-R*.8),Q(R*.9,R*.7),Q(-R*.8,R*.8),1.2,0,-1,.9,1,Mixed[int(Noise(Id,6,Seed)*5.99)],nullptr,F.N);}}
    {const FSkin Wire(M,ESurf::Metal);for(double E:{-.3,0.,.3}){const double Y=E*Size.Y;Pipe(M,{V(-H.X-.6,Y,1),V(-H.X-.6,Y,Size.Z+.4),V(H.X+.6,Y,Size.Z+.4),V(H.X+.6,Y,1)},.55,Steel,4);}}
}
void Ripples(Batch& M,V Lo,V Hi,int Count,C K,int Seed)
{
    for(int I=0;I<Count;++I){const V Q(FMath::Lerp(Lo.X+14,Hi.X-14,Noise(I,1,Seed)),FMath::Lerp(Lo.Y+14,Hi.Y-14,FMath::Frac(I*.618+Noise(I,2,Seed)*.2)),Hi.Z+.5);const double A0=Noise(I,3,Seed)*6.3,R=6+Noise(I,4,Seed)*9;for(int Ring=0;Ring<2;++Ring){TArray<V,TInlineAllocator<8>> Arc;for(int J=0;J<=6;++J)Arc.Add(Q+Rad(A0+(J-3)*(Ring?.2:.3),R+Ring*4.6));Seam(M,Arc,V::UpVector,Ring?.7:1.1,K);}}
}
void Moored(Batch& M,V At,C K)
{
    {const FSkin Shell(M,ESurf::Plastic);Lathe(M,At,{{10,0,Shade(Steel,.8)},{10,1.4,Steel},{9,2.2,Steel},{6.4,2.4,K},{5.4,5,K},{5,8,K},{5,15,K},{6.4,17.6,K},{8.4,19,K},{8.6,21,K},{7,23,Shade(K,1.06)},{0,24,Shade(K,1.08)}},14);for(int I=0;I<4;++I)Lathe(M,At+Rad(I*PI*.5+.78,8.4,1.8),{{1.2,0,Alu},{1.2,1.2,Alu},{0,1.6,Alu}},6);Lathe(M,At,{{5.7,9,0xe9dcb8},{6.6,10,0xe9dcb8},{5.7,11,0xe9dcb8},{6.6,12,0xe9dcb8},{5.7,13,0xe9dcb8}},12);}
    const FSkin Rope(M,ESurf::Cloth);const V Q=At+V(19,6,0);for(int I=0;I<3;++I)Lathe(M,Q+V(0,0,I*1.7),{{9.6-I*1.4,.2,0xd9c99e},{10.6-I*1.4,1,0xefe3c2},{9.6-I*1.4,1.9,0xefe3c2},{8.4-I*1.4,1,0xd9c99e}},16);Pipe(M,{At+V(6,2,11),At+V(11,4,4),Q+V(-8,-3,2)},.9,0xe9dcb8,5);
}
void Tyre(Batch& M,V At,V Out,double R)
{
    const FSpot Spot(M,At,FRotationMatrix::MakeFromXZ(Out,V::UpVector).Rotator());{const FSkin Shell(M,ESurf::Plastic);const FSpot Flat(M,V(R*.32,0,0),FRotator(90,0,0));Lathe(M,V::ZeroVector,{{R*.56,-R*.26,Shadow0},{R*.8,-R*.32,Rubber0},{R*.97,-R*.2,Rubber0},{R,0,Shade(Rubber0,1.15)},{R*.97,R*.2,Rubber0},{R*.8,R*.32,Shade(Rubber0,1.2)},{R*.56,R*.26,Rubber0},{R*.52,0,Shadow0},{R*.56,-R*.26,Shadow0}},16);}
    const FSkin Metal0(M,ESurf::Metal);for(double E:{-1.,1.})Rod(M,V(R*.3,E*R*.5,R*.72),V(.6,E*R*.62,R*1.7),.7,Steel,4);
}
}
