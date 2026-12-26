#include "IslandClay.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Async/ParallelFor.h"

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
    if(Tangents.Num()!=Pos.Num())Tangents.Reset();
    auto* Existing=Target->GetProcMeshSection(Section);
    // Same counts are not enough: two people who change places keep the counts and need other triangles.
    if(Deform&&Existing&&Existing->ProcVertexBuffer.Num()==Pos.Num()&&Existing->ProcIndexBuffer.Num()==Ind.Num()&&!FMemory::Memcmp(Existing->ProcIndexBuffer.GetData(),Ind.GetData(),Ind.Num()*sizeof(int32)))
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
    UV.Add(RawUV?Tex:P(double(uint8(Surf)),Sway));
    if(!Deform)
    {
        const V Level=FMath::Abs(N.Z)<.95?V(-N.Y,N.X,0):V::ForwardVector;
        Tangents.Add(FProcMeshTangent(Frame.TransformVectorNoScale(Grain.IsZero()?Level:Grain).GetSafeNormal(),false));
    }
    return Pos.Add(Frame.TransformPosition(A));
}
void Batch::Append(const Batch& Other,const FTransform& At)
{
    const int Base=Pos.Num();
    const FTransform Placed=At*Frame;
    Pos.Reserve(Base+Other.Pos.Num());Nrm.Reserve(Base+Other.Pos.Num());Ind.Reserve(Ind.Num()+Other.Ind.Num());
    for(const V& A:Other.Pos)Pos.Add(Placed.TransformPosition(A));
    for(const V& A:Other.Nrm)Nrm.Add(Placed.TransformVectorNoScale(A));
    UV.Append(Other.UV);Col.Append(Other.Col);
    for(const auto& T:Other.Tangents)Tangents.Add(FProcMeshTangent(Placed.TransformVectorNoScale(T.TangentX),false));
    for(int I:Other.Ind)Ind.Add(Base+I);
}
void Batch::Occlude(double Strength,double GroundZ,int From)
{
    if(Pos.Num()<=From||Strength<=0)return;
    FBox Bounds(ForceInit);for(int I=From;I<Pos.Num();++I)Bounds+=Pos[I];
    constexpr int Most=44;
    const double Size=FMath::Max(3.,Bounds.GetSize().GetMax()/Most);
    const V Low=Bounds.Min-V(Size*1.5);
    const FIntVector Dim(int(Bounds.GetSize().X/Size)+4,int(Bounds.GetSize().Y/Size)+4,int(Bounds.GetSize().Z/Size)+4);
    TArray<uint8> Solid;Solid.SetNumZeroed(Dim.X*Dim.Y*Dim.Z);
    auto At=[&](int X,int Y,int Z){return X+Dim.X*(Y+Dim.Y*Z);};
    auto Mark=[&](const V& Point)
    {
        const V C0=(Point-Low)/Size;
        const int X=int(C0.X),Y=int(C0.Y),Z=int(C0.Z);
        if(X>=0&&Y>=0&&Z>=0&&X<Dim.X&&Y<Dim.Y&&Z<Dim.Z)Solid[At(X,Y,Z)]=1;
    };
    for(int T=0;T+2<Ind.Num();T+=3)
    {
        if(Ind[T]<From)continue;
        const V A=Pos[Ind[T]],E=Pos[Ind[T+1]]-A,F=Pos[Ind[T+2]]-A;
        const int Steps=FMath::Clamp(int(FMath::Max(E.Size(),FMath::Max(F.Size(),(E-F).Size()))/(Size*.7))+1,1,96);
        for(int I=0;I<=Steps;++I)for(int J=0;J<=Steps-I;++J)Mark(A+E*(double(I)/Steps)+F*(double(J)/Steps));
    }
    // Fixed cosine-weighted directions, rotated into each vertex normal.
    static const TArray<V> Rays=[]{TArray<V> R;for(int I=0;I<14;++I){const double U=(I+.5)/14.,A=I*2.399963;const double S0=FMath::Sqrt(U);R.Add(V(S0*FMath::Cos(A),S0*FMath::Sin(A),FMath::Sqrt(1.-U)));}return R;}();
    constexpr int Reach=9;
    ParallelFor(Pos.Num()-From,[&](int K)
    {
        const int I=K+From;
        const V N=Nrm[I].GetSafeNormal();
        const V Side=(FMath::Abs(N.Z)<.95?V::CrossProduct(V::UpVector,N):V::CrossProduct(V::RightVector,N)).GetSafeNormal(),Up=V::CrossProduct(N,Side);
        const V Start=Pos[I]+N*Size*1.75;
        double Shadow=0;
        for(const V& Ray:Rays)
        {
            const V Dir=Side*Ray.X+Up*Ray.Y+N*Ray.Z;
            for(int Step=0;Step<Reach;++Step)
            {
                const V Q=Start+Dir*Size*Step;
                bool Hit=Q.Z<GroundZ;
                if(!Hit)
                {
                    const V C0=(Q-Low)/Size;const int X=int(C0.X),Y=int(C0.Y),Z=int(C0.Z);
                    if(!(C0.X>=0&&C0.Y>=0&&C0.Z>=0)||X>=Dim.X||Y>=Dim.Y||Z>=Dim.Z)break;   // written so that an invalid number leaves too
                    Hit=Solid[At(X,Y,Z)]!=0;
                }
                if(Hit){Shadow+=1.-double(Step)/Reach*.8;break;}
            }
        }
        const double Open=FMath::Clamp(1.-Strength*Shadow/Rays.Num(),0.,1.);
        Col[I].A=uint8(FMath::Clamp(int(Open*255.),0,255));
    },Pos.Num()-From<1500?EParallelForFlags::ForceSingleThread:EParallelForFlags::None);
}
UStaticMesh* MakeStaticMesh(UObject* Outer,const Batch& Source,UMaterialInterface* Material)
{
    if(Source.Pos.IsEmpty()||Source.Ind.IsEmpty())return nullptr;
    FMeshDescription Shape;
    FStaticMeshAttributes Attributes(Shape);Attributes.Register();
    auto Points=Attributes.GetVertexPositions();
    auto Normals=Attributes.GetVertexInstanceNormals();
    auto Grains=Attributes.GetVertexInstanceTangents();
    auto Signs=Attributes.GetVertexInstanceBinormalSigns();
    const bool Grained=Source.Tangents.Num()==Source.Pos.Num();
    auto Colors=Attributes.GetVertexInstanceColors();
    auto Coordinates=Attributes.GetVertexInstanceUVs();
    Coordinates.SetNumChannels(1);
    const FPolygonGroupID Group=Shape.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Clay");
    Shape.ReserveNewVertices(Source.Pos.Num());Shape.ReserveNewVertexInstances(Source.Pos.Num());Shape.ReserveNewTriangles(Source.Ind.Num()/3);
    TArray<FVertexInstanceID> Corners;Corners.Reserve(Source.Pos.Num());
    for(int I=0;I<Source.Pos.Num();++I)
    {
        const FVertexID Point=Shape.CreateVertex();
        Points[Point]=FVector3f(Source.Pos[I]);
        const FVertexInstanceID Corner=Shape.CreateVertexInstance(Point);
        Normals[Corner]=FVector3f(Source.Nrm[I].GetSafeNormal());
        if(Grained){Grains[Corner]=FVector3f(Source.Tangents[I].TangentX);Signs[Corner]=1.f;}
        // The builder converts to sRGB, so hand it the inverse and keep our bytes untouched.
        Colors[Corner]=FVector4f(FLinearColor::FromSRGBColor(Source.Col[I]));
        Coordinates.Set(Corner,0,FVector2f(Source.UV[I]));
        Corners.Add(Corner);
    }
    for(int I=0;I+2<Source.Ind.Num();I+=3)
    {
        const int A=Source.Ind[I],B=Source.Ind[I+1],D=Source.Ind[I+2];
        if(A==B||B==D||A==D)continue;
        const FVertexInstanceID Face[3]={Corners[A],Corners[B],Corners[D]};
        Shape.CreateTriangle(Group,MakeArrayView(Face,3));
    }
    auto* Mesh=NewObject<UStaticMesh>(Outer);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Clay")));Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f); // the stand-alone game asks for it
    Mesh->NeverStream=true;
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bBuildSimpleCollision=false;Params.bFastBuild=true;Params.bMarkPackageDirty=false;Params.bCommitMeshDescription=false;Params.bAllowCpuAccess=false;
    Mesh->BuildFromMeshDescriptions({&Shape},Params);
    return Mesh;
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
    const V Half=Size.GetAbs()*.5;
    const V Long=Half.X>=Half.Y&&Half.X>=Half.Z?V::ForwardVector:Half.Y>=Half.Z?V::RightVector:V::UpVector;
    const TGuardValue<V> Along(Grain,Grain.IsZero()?Rot.RotateVector(Long):Grain);
    const double Shortest=FMath::Min3(Half.X,Half.Y,Half.Z);
    if(Shortest>=7.5&&Detail>0)
    {
        const double Radius=FMath::Min(2.5,Shortest*.21);
        const FQuat Q=Rot.Quaternion();
        auto Point=[&](V A){return Center+Q.RotateVector(A);};
        auto Surface=[&](V A,V B,V D,V E,V Out,C Color)
        {
            if(V::DotProduct(V::CrossProduct(B-A,D-A),Out)<0)Swap(B,E);
            Quad(Point(A),Point(B),Point(D),Point(E),Color);
        };
        for(int Axis=0;Axis<3;Axis++)for(int Side:{-1,1})
        {
            const int J=(Axis+1)%3,K0=(Axis+2)%3;
            V A=V::ZeroVector,B=V::ZeroVector,D=V::ZeroVector,E=V::ZeroVector,Out=V::ZeroVector;
            A[Axis]=B[Axis]=D[Axis]=E[Axis]=Side*Half[Axis];Out[Axis]=Side;
            A[J]=E[J]=-Half[J]+Radius;B[J]=D[J]=Half[J]-Radius;
            A[K0]=B[K0]=-Half[K0]+Radius;D[K0]=E[K0]=Half[K0]-Radius;
            Surface(A,B,D,E,Out,Axis==2?(Side<0?Shade(K,.84):K):Axis==1?Shade(K,.95):K);
        }
        for(int Axis=0;Axis<3;Axis++)for(int Side:{-1,1})for(int Other:{-1,1})
        {
            const int J=(Axis+1)%3,K0=(Axis+2)%3;
            V A=V::ZeroVector,B=V::ZeroVector,D=V::ZeroVector,E=V::ZeroVector,Out=V::ZeroVector;
            A[Axis]=E[Axis]=Side*Half[Axis];B[Axis]=D[Axis]=Side*(Half[Axis]-Radius);
            A[J]=E[J]=Other*(Half[J]-Radius);B[J]=D[J]=Other*Half[J];
            A[K0]=B[K0]=-Half[K0]+Radius;D[K0]=E[K0]=Half[K0]-Radius;
            Out[Axis]=Side;Out[J]=Other;
            Surface(A,B,D,E,Out,Shade(K,.98));
        }
        for(int SX:{-1,1})for(int SY:{-1,1})for(int SZ:{-1,1})
        {
            const V Inner=V(SX,SY,SZ)*(Half-V(Radius));
            V A=Inner+V(SX*Radius,0,0),B=Inner+V(0,SY*Radius,0),D=Inner+V(0,0,SZ*Radius);
            if(V::DotProduct(V::CrossProduct(B-A,D-A),V(SX,SY,SZ))<0)Swap(B,D);
            Tri(Point(A),Point(B),Point(D),Shade(K,.98));
        }
        return;
    }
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
    const TGuardValue<V> Along(Grain,Grain.IsZero()?Axis:Grain);
    V Right=V::CrossProduct(FMath::Abs(Axis.Z)>.95?V::RightVector:V::UpVector,Axis).GetSafeNormal();
    V Across=V::CrossProduct(Axis,Right);
    V U=Right;Steps=Rounded(*this,FMath::Max(R0,R1),Steps);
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
    if(Jitter<=0){const int Fine=Rounded(*this,FMath::Max3(Radius.X,Radius.Y,Radius.Z),Steps);if(Fine>Steps){Rings=FMath::Max(Rings,FMath::CeilToInt(Fine*.5));Steps=Fine;}}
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
    Seg=Rounded(*this,Radius,Seg);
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
