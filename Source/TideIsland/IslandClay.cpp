#include "IslandClay.h"
#include "Materials/MaterialInterface.h"

namespace Tide::Clay
{
void Batch::Reserve(int N)
{
    Pos.Reserve(N);Ind.Reserve(N*3/2);Nrm.Reserve(N);UV.Reserve(N);Col.Reserve(N);
}
void Batch::Bake(UProceduralMeshComponent* Target,UMaterialInterface* Mat,int Section,bool Shadows)
{
    Target->SetCastShadow(Shadows);
    if(Pos.IsEmpty()){Target->ClearMeshSection(Section);return;}
    auto* Existing=Target->GetProcMeshSection(Section);
    if(Deform&&Existing&&Existing->ProcVertexBuffer.Num()==Pos.Num()&&Existing->ProcIndexBuffer.Num()==Ind.Num())
        Target->UpdateMeshSection(Section,Pos,Nrm,UV,Col,Tangents);
    else Target->CreateMeshSection(Section,Pos,Ind,Nrm,UV,Col,Tangents,false);
    Target->SetMaterial(Section,Mat);
}
void Batch::Set(V At,double Yaw,double Scale)
{
    Frame=FTransform(FRotator(0,Yaw,0),At,V(Scale));
}
void Batch::Local(V At,FRotator Rot,double Size)
{
    Frame=FTransform(Rot,At,V(Size))*Frame;
}
int Batch::Vertex(V A,V N,C K,P Tex)
{
    Nrm.Add(Frame.TransformVectorNoScale(N));
    Col.Add(RGB(K).ToFColor(false));
    UV.Add(Tex);
    return Pos.Add(Frame.TransformPosition(A));
}
void Batch::TriangleIndex(int A,int B,int D)
{
    Ind.Add(A);Ind.Add(D);Ind.Add(B);
}
void Batch::Tri(V A,V B,V D,C K)
{
    Gradient(A,B,D,K,K,K);
}
void Batch::Gradient(V A,V B,V D,C CA,C CB,C CD,V U)
{
    auto N=V::CrossProduct(B-A,D-A).GetSafeNormal();
    if(N.IsNearlyZero())return;
    int n=Vertex(A,N,CA,{U.X,0});
    Vertex(B,N,CB,{U.Y,0});Vertex(D,N,CD,{U.Z,0});
    TriangleIndex(n,n+1,n+2);
}
void Batch::Quad(V A,V B,V D,V E,C K)
{
    V N=V::CrossProduct(B-A,D-A).GetSafeNormal();
    if(N.IsNearlyZero())return;
    int i=Vertex(A,N,K,{0,0});
    Vertex(B,N,K,{1,0});Vertex(D,N,K,{1,1});Vertex(E,N,K,{0,1});
    TriangleIndex(i,i+1,i+2);TriangleIndex(i,i+2,i+3);
}
void Batch::Box(V Center,V Size,C K,FRotator Rot)
{
    V X(Size.X*.5,0,0),Y(0,Size.Y*.5,0),Z(0,0,Size.Z*.5);
    if(!Rot.IsZero())
    {
        FQuat Q=Rot.Quaternion();X=Q.RotateVector(X);Y=Q.RotateVector(Y);Z=Q.RotateVector(Z);
    }
    V A=Center-X-Y-Z,B=A+X*2,D=B+Y*2,E=A+Y*2,F=A+Z*2,G=B+Z*2,H=D+Z*2,I=E+Z*2;
    Quad(F,G,H,I,K);
    Quad(A,B,G,F,Shade(K,.95));Quad(B,D,H,G,K);
    Quad(D,E,I,H,Shade(K,.95));Quad(E,A,F,I,K);
    Quad(E,D,B,A,Shade(K,.84));
}
void Batch::Beam(V A,V B,double W,double Depth,C K)
{
    FRotator R=(B-A).Rotation();
    Box((A+B)*.5,V((B-A).Size(),W,Depth),K,R);
}
void Batch::Tube(V A,V B,double R0,double R1,C K,int Steps,bool Cap)
{
    V Axis=(B-A).GetSafeNormal();
    if(Axis.IsNearlyZero())return;
    V Right=V::CrossProduct(FMath::Abs(Axis.Z)>.95?V::RightVector:V::UpVector,Axis).GetSafeNormal();
    V Across=V::CrossProduct(Axis,Right);
    V U=Right;
    for(int i=0;i<Steps;i++)
    {
        double L=(i+1)*2*PI/Steps;
        V T=Right*FMath::Cos(L)+Across*FMath::Sin(L);
        V A1=A+R0*U,B1=A+R0*T,A2=B+R1*U,B2=B+R1*T;
        if(R1<=.01) Tri(A1,B1,B,K);
        else if(R0<=.01)Tri(A,B2,A2,K);
        else
        {
            const double Slope=(R0-R1)/(B-A).Size();
            const V N0=(U+Axis*Slope).GetSafeNormal(),N1=(T+Axis*Slope).GetSafeNormal();
            const int Index=Vertex(A1,N0,K,{double(i)/Steps,0});
            Vertex(B1,N1,K,{double(i+1)/Steps,0});Vertex(B2,N1,K,{double(i+1)/Steps,1});Vertex(A2,N0,K,{double(i)/Steps,1});
            TriangleIndex(Index,Index+1,Index+2);TriangleIndex(Index,Index+2,Index+3);
        }
        if(Cap)
        {
            if(R0>.01)Tri(A,B1,A1,Shade(K,.9));
            if(R1>.01)Tri(B,A2,B2,K);
        }
        U=T;
    }
}
void Batch::Drum(V Base,double R0,double R1,double H,C K,int Seg){Tube(Base,Base+V(0,0,H),R0,R1,K,Seg);}
void Batch::Oval(V Center,V Radius,C K,int Steps,int Rings,double Jitter)
{
    int ix=Pos.Num();
    for(int j=0;j<=Rings;j++)
    {
        double L=-PI*.5+PI*j/Rings;
        for(int i=0;i<Steps;i++)
        {
            double A=2*PI*(i+.34*(j%2))/Steps;
            V N=Rad(A,FMath::Cos(L),FMath::Sin(L));
            double Perturb=(j>0&&j<Rings)?Jitter*(Noise(i,j,TileSeed)-.5):0;
            V Loc=Center+Radius*N*(1.+Perturb);
            C Tint=Shade(K,.89+.13*N.Z+Perturb*.70);
            Vertex(Loc,(N/Radius).GetSafeNormal(),Tint);
            if(j>0)
            {
                int a=ix+(j-1)*Steps+i,b=ix+(j-1)*Steps+(i+1)%Steps;
                if(j>1)TriangleIndex(a,b,b+Steps);
                if(j<Rings)TriangleIndex(a,b+Steps,a+Steps);
            }
        }
    }
}
void Batch::Disk(V At,double Radius,C K,int Seg)
{
    for(int i=0;i<Seg;i++)Tri(At,At+Rad(i*2*PI/Seg,Radius),At+Rad((i+1)*2*PI/Seg,Radius),K);
}
void Batch::Ring(V At,double R,double W,C K,int Steps,double StartA,double EndA)
{
    for(int i=0;i<Steps;i++)
    {
        double A=StartA+(EndA-StartA)*i/Steps,B=StartA+(EndA-StartA)*(i+1)/Steps;
        Quad(At+Rad(A,R),At+Rad(B,R),At+Rad(B,R-W),At+Rad(A,R-W),K);
    }
}
}
