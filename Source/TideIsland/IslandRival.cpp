#include "IslandRival.h"
#include "CoastalScene.h"
#include "IslandBuildKit.h"
#include "IslandCaptain.h"
#include "IslandFx.h"
#include "IslandHarbour.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"

// Keeps the resort across the water in the scene and lets it turn, sail, swing and blink. What it looks like: IslandRivalArt.cpp.
using namespace Tide;
using namespace Tide::Clay;
using namespace Tide::Clay::GoldBay;

#if TIDE_TOOLS
static FAutoConsoleCommandWithWorldAndArgs GRival(TEXT("Tide.Rival"),TEXT("Tide.Rival [party]: the beach of the resort for close-ups, everything at once. Party 0..1: how much is going on, -1 as the hour wants it."),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* World)
{
    for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Harbour&&It->Harbour->Rival){auto& R=*It->Harbour->Rival;while(!R.Close())R.Approach();if(A.Num())R.Party=FCString::Atod(*A[0]);}
}));
#endif

ACoastalScene* UIslandRival::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandRival* UIslandRival::Start(ACoastalScene& Stage)
{
    auto* R=NewObject<UIslandRival>(&Stage);
    auto Material=[&](const TCHAR* Name){auto* M=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/%s.%s"),Name,Name));if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material %s"),Name);return UMaterialInstanceDynamic::Create(M?M:Stage.Base->GetMaterial(),R);};
    R->Paint=Material(TEXT("M_Rival"));R->Foam=Material(TEXT("M_RivalWash"));R->Light=Material(TEXT("M_Beam"));return R;
}

// ---------------------------------------------------------------- meshes

// Straight into the buffers. Going through a mesh description takes five times as long, and there is a lot of this place.
UStaticMesh* UIslandRival::Press(const Batch& B,UMaterialInterface* Material)
{
    const int N=B.Pos.Num();if(!N||B.Ind.Num()<3)return nullptr;
    auto* Mesh=NewObject<UStaticMesh>(this);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Rival")));Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f); // the stand-alone game asks for it
    Mesh->NeverStream=true;Mesh->bDoFastBuild=true;Mesh->bSupportRayTracing=false;Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();Data->AllocateLODResources(1);auto& Out=Data->LODResources[0];
    TArray<FStaticMeshBuildVertex> Points;Points.SetNumZeroed(N);FBox Box(ForceInit);
    for(int I=0;I<N;++I)
    {
        auto& X=Points[I];const FVector3f Normal(B.Nrm[I].GetSafeNormal(UE_SMALL_NUMBER,V::UpVector));
        FVector3f Grain=B.Tangents.IsValidIndex(I)?FVector3f(B.Tangents[I].TangentX):FVector3f::ZeroVector;Grain-=Normal*(Grain|Normal);if(Grain.SizeSquared()<.05f)Grain=FVector3f::CrossProduct(FMath::Abs(Normal.Z)>.9f?FVector3f::RightVector:FVector3f::UpVector,Normal);Grain=Grain.GetSafeNormal();
        X.Position=FVector3f(B.Pos[I]);X.Color=B.Col[I];X.TangentX=Grain;X.TangentY=FVector3f::CrossProduct(Normal,Grain);X.TangentZ=Normal;X.UVs[0]=FVector2f(B.UV[I]);Box+=B.Pos[I];
    }
    TArray<uint32> Index;Index.Reserve(B.Ind.Num());for(int I:B.Ind)Index.Add(uint32(I));
    auto& Buffers=Out.VertexBuffers;Buffers.PositionVertexBuffer.Init(Points,true);Buffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);Buffers.StaticMeshVertexBuffer.Init(Points,1,true);Buffers.ColorVertexBuffer.Init(Points,true);Out.bHasColorVertexData=true;
    auto& Section=Out.Sections.AddDefaulted_GetRef();Section.FirstIndex=0;Section.NumTriangles=Index.Num()/3;Section.MinVertexIndex=0;Section.MaxVertexIndex=N-1;Section.MaterialIndex=0;Section.bEnableCollision=false;Section.bCastShadow=true;
    const auto Stride=N>65535?EIndexBufferStride::Force32Bit:EIndexBufferStride::Force16Bit;Out.IndexBuffer.SetIndices(Index,Stride);Out.DepthOnlyIndexBuffer.SetIndices(Index,Stride);Out.bHasDepthOnlyIndices=true;Out.DepthOnlyNumTriangles=Index.Num()/3;
    Mesh->InitResources();Data->Bounds=FBoxSphereBounds(Box.ExpandBy(20));Mesh->CalculateExtendedBounds();Data->ScreenSize[0].Default=1.f;Mesh->CreateBodySetup();
    return Mesh;
}
static void Fit(UPrimitiveComponent* X,USceneComponent* Root,bool Shadow)
{
    X->SetMobility(EComponentMobility::Movable);X->SetupAttachment(Root);X->SetCollisionEnabled(ECollisionEnabled::NoCollision);X->SetCanEverAffectNavigation(false);X->SetGenerateOverlapEvents(false);X->bReceivesDecals=false;X->SetCastShadow(Shadow);
}
UStaticMeshComponent* UIslandRival::Part(FName Name,const Batch& Shape,UMaterialInterface* Material,bool Shadow)
{
    auto& Slot=Parts.FindOrAdd(Name);const bool New=!Slot;if(New){Slot=NewObject<UStaticMeshComponent>(Scene());Fit(Slot,Scene()->GetRootComponent(),Shadow);}
    Slot->SetStaticMesh(Press(Shape,Material));if(New)Slot->RegisterComponent();Slot->SetWorldTransform(GoldBay::Frame());return Slot;
}
UInstancedStaticMeshComponent* UIslandRival::Row(FName Name,const Batch& Shape,UMaterialInterface* Material,const TArray<FTransform>& At,bool Shadow)
{
    auto& Slot=Rows.FindOrAdd(Name);const bool New=!Slot;if(New){Slot=NewObject<UInstancedStaticMeshComponent>(Scene());Fit(Slot,Scene()->GetRootComponent(),Shadow);}
    Slot->SetStaticMesh(Press(Shape,Material));if(New)Slot->RegisterComponent();Slot->SetWorldTransform(GoldBay::Frame());Slot->ClearInstances();if(At.Num())Slot->AddInstances(At,false,false);return Slot;
}
void UIslandRival::Show(FName Name,bool On)
{
    USceneComponent* X=Parts.FindRef(Name).Get();if(!X)X=Rows.FindRef(Name).Get();if(X&&X->IsVisible()!=On)X->SetVisibility(On);
}

// ---------------------------------------------------------------- building it

static FName Named(const TCHAR* Stem,int I){return FName(*FString::Printf(TEXT("%s%d"),Stem,I));}
constexpr C CabinDyes[]={Kit::Coral,Kit::Yellow,Kit::Teal,Kit::Azure},Rays[]={0xff8fd0,0x8fd8ff,0xffe2a0};
constexpr int Trains=2,Chutes=2,Lights=9;
void UIslandRival::Refresh(int Now)
{
    if(Term==Now)return;
    const double Began=FPlatformTime::Seconds();const bool First=Term<0;Term=Now;int64 Faces=0;
    auto Make=[&](FName Name,TFunctionRef<void(Batch&)> Draw,double Soft=0,UMaterialInterface* Material=nullptr,bool Shadow=true){Batch M;M.Plain=true;M.SeasonId=Now;Draw(M);if(Soft>0)M.Occlude(Soft,-1.e5);Faces+=M.Ind.Num()/3;return Part(Name,M,Material?Material:Paint.Get(),Shadow);};
    auto Many=[&](FName Name,TFunctionRef<void(Batch&)> Draw,const TArray<FTransform>& At,double Soft=.6,UMaterialInterface* Material=nullptr,bool Shadow=true){Batch M;M.Plain=true;M.SeasonId=Now;Draw(M);if(Soft>0)M.Occlude(Soft,-1.e5);Faces+=int64(M.Ind.Num()/3)*At.Num();return Row(Name,M,Material?Material:Paint.Get(),At,Shadow);};
    const auto& All=Spread();
    Make(TEXT("Land"),[&](Batch& M){Land(M,Now);});
    for(int I=0;I<Trees;++I)Many(Named(TEXT("Tree"),I),[I](Batch& M){GoldBay::Tree(M,I);},All.Trees[I]);
    if(First)
    {
        Make(TEXT("City"),&City);Make(TEXT("Hotels"),&Hotels);Make(TEXT("Sights"),&Sights);Make(TEXT("Shades"),&Shades);Make(TEXT("Rim"),&Rim);
        Make(TEXT("Bay"),&Bay,0,Scene()->Sea,false);
        for(int I=0;I<Palms;++I)Many(Named(TEXT("Palm"),I),[I](Batch& M){GoldBay::Palm(M,I);},All.Palms[I]);
        TArray<FTransform> None;auto Blank=[&](int Count)->const TArray<FTransform>&{None.Init(FTransform(V(0,0,-9000)),Count);return None;};
        for(int I=0;I<4;++I){Many(Named(TEXT("Gondola"),I),[I](Batch& M){Gondola(M,CabinDyes[I]);},Blank((Gondolas+3-I)/4));Many(Named(TEXT("Cabin"),I),[I](Batch& M){Cabin(M,CabinDyes[I]);},Blank(Cabins/4));}
        Many(TEXT("Engine"),[](Batch& M){Car(M,true);},Blank(Trains));Many(TEXT("Cars"),[](Batch& M){Car(M,false);},Blank(Trains*(Cars-1)));
        const auto Fleet=Rounds();TMap<int,int> Kinds;for(const auto& X:Fleet)++Kinds.FindOrAdd(X.Kind*10+X.Paint);for(const auto& X:Kinds)Many(Named(TEXT("Boat"),X.Key),[&X](Batch& M){Boat(M,X.Key/10,X.Key%10);},Blank(X.Value));
        static constexpr double Long[]={1900,1100,1700,700,5200},Wide[]={105,58,90,55,560},Power[]={1,1,.8,.35,.9};
        for(int K=0;K<Boats;++K){int Count=0;for(const auto& X:Fleet)Count+=X.Kind==K;Many(Named(TEXT("Wash"),K),[K](Batch& M){Wash(M,Long[K],Wide[K],Power[K]);},Blank(Count),0,Foam,false);}
        for(int I=0;I<3;++I)Make(Named(TEXT("Balloon"),I),[I](Batch& M){Balloon(M,I);},.5);Make(TEXT("Blimp"),&Blimp,.5);
        for(int I=0;I<Chutes;++I)Make(Named(TEXT("Chute"),I),[I](Batch& M){Chute(M,I?Kit::Azure:Kit::Coral);});
        for(int I=0;I<3;++I)Many(Named(TEXT("Ray"),I),[I](Batch& M){Shaft(M,Rays[I]);},Blank(Lights/3),0,Light,false);
    }
    Fresh=true;UE_LOG(LogTideIsland,Log,TEXT("TIDE_RIVAL %lld triangles, %.0f ms"),Faces,(FPlatformTime::Seconds()-Began)*1000.);
}
void UIslandRival::Approach()
{
    if(Close()||Term<0)return;
    const int I=NearAt++;const auto& All=Spread();Batch M;M.Plain=true;M.SeasonId=Term;
    if(I<Beds){Bed(M,I);M.Occlude(.55,-1.e5);Row(Named(TEXT("Bed"),I),M,Paint,All.Beds[I],false);}   // they lie in the shade of their parasol anyway
    else if(I<Beds+Bathers){const int J=I-Beds;Bather(M,J);Row(Named(TEXT("Bather"),J),M,Paint,All.Bathers[J]);}
    else {const int J=I-Beds-Bathers;Swimmer(M,J);Row(Named(TEXT("Swimmer"),J),M,Paint,All.Swimmers[J],false);}
}

// ---------------------------------------------------------------- every frame

// Coasting: slow over the hills, fast through the valleys. Gives the way made after so many seconds.
static double Coasting(double Time)
{
    static TArray<double> Clock;const auto& T=Coaster();
    if(Clock.IsEmpty()){double Top=0,Sum=0;for(const V& Q:T.At)Top=FMath::Max(Top,Q.Z);Clock.Add(0);for(int I=1;I<T.At.Num();++I){const double Fall=FMath::Max(0.,Top-(T.At[I].Z+T.At[I-1].Z)*.5);Sum+=(T.Far[I]-T.Far[I-1])/FMath::Sqrt(520.*520.+2.*620.*Fall);Clock.Add(Sum);}}
    const double Now=FMath::Fmod(Time,Clock.Last());int A=0,B=Clock.Num()-1;while(B-A>1){const int Mid=(A+B)/2;(Clock[Mid]<=Now?A:B)=Mid;}
    return FMath::Lerp(T.Far[A],T.Far[B],(Now-Clock[A])/FMath::Max(1.e-6,Clock[B]-Clock[A]));
}
static void Place(UInstancedStaticMeshComponent* X,const TArray<FTransform>& At){if(X&&X->GetInstanceCount()==At.Num()&&At.Num())X->BatchUpdateInstancesTransforms(0,At,false,true);}
void UIslandRival::Move(AIslandCaptain& Captain,double Time)
{
    const double Dt=FMath::Clamp(Time-Last,0.,.1);Last=Time;
    if(Term<0||!Captain.Lens)return;
    const FTransform Home=GoldBay::Frame();const V Eye=Captain.Lens->GetComponentLocation(),Way=Captain.Lens->GetForwardVector();
    // Out of the picture nothing moves. That is most of the time, because the usual camera looks down on the island.
    const V Off=Home.TransformPosition(V(3000,0,2500))-Eye;const double Far=Off.Size(),Half=Captain.Lens->FieldOfView*.62+FMath::RadiansToDegrees(FMath::Atan2(24000.,FMath::Max(1.,Far)));
    const bool Near=Far<34000,In=Near||(Way|(Off/Far))>FMath::Cos(FMath::DegreesToRadians(FMath::Min(178.,Half)));
    for(int I=0;I<Beds;++I)Show(Named(TEXT("Bed"),I),Near);for(int I=0;I<Bathers;++I)Show(Named(TEXT("Bather"),I),Near);for(int I=0;I<Swimmers;++I)Show(Named(TEXT("Swimmer"),I),Near);
    if(!In&&!Fresh){Seen=false;return;}
    Seen=true;Fresh=false;
    const auto& S=Captain.Game.S;const auto& Stage=*Scene();const bool Calm=Captain.Subtle,Closed=Party<0&&Harbour::Shut(S),Winter=Party<0&&Term==3;
    const double Night=Stage.Nightfall(),Sea=Stage.WaterHeight,T=Clock>=0?Clock:Calm?Time*.35:Time;Shown=FMath::FInterpTo(Shown,Party>=0?Party:Closed?0.:Night,Dt,1.4);
    Show(TEXT("Shades"),!Closed&&!Winter);
    // The wheel, and the gondolas that hang from it.
    const double Angle=T*.135;if(auto* X=Parts.FindRef(TEXT("Rim")).Get())X->SetWorldTransform(FTransform(FQuat(V::ForwardVector,Angle),V(WheelX(),WheelY,WheelZ))*Home);
    TArray<FTransform> At[4];for(int I=0;I<Gondolas;++I){const double A=Angle+I*2*PI/Gondolas;At[I%4].Add(FTransform(FRotator(0,0,FMath::Sin(T*.8+I)*3),V(WheelX(),WheelY+FMath::Cos(A)*WheelR,WheelZ+FMath::Sin(A)*WheelR)));}
    for(int I=0;I<4;++I){Place(Rows.FindRef(Named(TEXT("Gondola"),I)).Get(),At[I]);At[I].Reset();}
    const auto& Rope=Ropeway();for(int I=0;I<Cabins;++I){V Q,Ahead,Up;Rope.Place(I*Rope.Long/Cabins+T*230,Q,Ahead,Up);At[I%4].Add(FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y,Ahead.X)),FMath::Sin(T*.9+I*2)*2),Q));}
    for(int I=0;I<4;++I){Place(Rows.FindRef(Named(TEXT("Cabin"),I)).Get(),At[I]);At[I].Reset();}
    const auto& Rail=Coaster();TArray<FTransform> Heads,Tails;for(int I=0;I<Trains;++I){const double Front=Coasting(T+I*11.);for(int J=0;J<Cars;++J){V Q,Ahead,Up;Rail.Place(Front-J*226,Q,Ahead,Up);(J?Tails:Heads).Add(FTransform(FRotationMatrix::MakeFromXZ(Ahead,Up).ToQuat(),Q));}}
    Place(Rows.FindRef(TEXT("Engine")).Get(),Heads);Place(Rows.FindRef(TEXT("Cars")).Get(),Tails);
    // Boats go their rounds, two of them tow somebody who hangs from a parachute.
    TMap<int,TArray<FTransform>> Hulls;TArray<FTransform> Foams[Boats];int Tow=0;const bool Out=Party>=0||!Harbour::Rough(S);
    for(const auto& X:Rounds())
    {
        const double A=X.Phase+X.Pace*T,Turn=FMath::Sign(X.Pace);const V Q(FMath::Cos(A)*X.A,FMath::Sin(A)*X.B,0),D=V(-FMath::Sin(A)*X.A,FMath::Cos(A)*X.B,0)*Turn;const FRotator Lie(0,X.Yaw,0);const V Ahead=Lie.RotateVector(D.GetSafeNormal());
        const double Bend=X.A*X.B/FMath::Max(1.,FMath::Pow(D.Size(),3))*1000,Swell=FMath::Sin(T*1.3+X.Phase*7),Quick=X.Kind<=Raft?1:0;
        FTransform Hull(FRotator(Quick*(2.2+Swell*1.4)+Swell*.5,FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y,Ahead.X))+180,X.Kind==Yacht?7+Swell*2:Quick*Turn*FMath::Min(16.,Bend*9)),X.Mid+Lie.RotateVector(Q)+V(0,0,Sea+(Out?0:-900)+Swell*(X.Kind==Cat?3:6)),V(X.Size));
        Hulls.FindOrAdd(X.Kind*10+X.Paint).Add(Hull);static constexpr double Stern[]={96,70,130,190,1300};
        const FTransform Trail(FRotator(0,Hull.Rotator().Yaw,0),V(Hull.GetLocation().X,Hull.GetLocation().Y,Sea+13+(Out?0:-900))+FRotator(0,Hull.Rotator().Yaw,0).RotateVector(V(Stern[X.Kind]*X.Size*.4,0,0)),V(X.Size));Foams[X.Kind].Add(Trail);
        if(X.Kind==Racer&&Tow<Chutes)if(auto* W=Parts.FindRef(Named(TEXT("Chute"),Tow)).Get()){W->SetWorldTransform(FTransform(FRotator(0,Hull.Rotator().Yaw+FMath::Sin(T*.5+Tow)*9,FMath::Sin(T*.7+Tow*2)*5),Hull.GetLocation()+V(0,0,50),V(1.25))*Home);++Tow;}
    }
    for(const auto& X:Hulls)Place(Rows.FindRef(Named(TEXT("Boat"),X.Key)).Get(),X.Value);for(int K=0;K<Boats;++K)Place(Rows.FindRef(Named(TEXT("Wash"),K)).Get(),Foams[K]);
    // In the air.
    static const V Floats[]={V(8200,-9400,6900),V(11500,4200,8600),V(9800,11800,7300)};for(int I=0;I<3;++I)if(auto* X=Parts.FindRef(Named(TEXT("Balloon"),I)).Get())X->SetWorldTransform(FTransform(FRotator(0,T*2+I*90,0),Floats[I]+V(FMath::Sin(T*.021+I)*900,FMath::Sin(T*.017+I*2)*1300,FMath::Sin(T*.09+I*3)*180),V(1.35))*Home);
    if(auto* X=Parts.FindRef(TEXT("Blimp")).Get()){const double A=T*.022+2.2;X->SetWorldTransform(FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(A)*9500,-FMath::Sin(A)*2600))+180,0),V(2300+FMath::Cos(A)*2600,FMath::Sin(A)*9500,7700))*Home);}
    // Searchlights, from the stage and from the roofs.
    const double Beams=Closed?0:FMath::Max(Night,FMath::Max(0.,Party)*.8);const bool Lit=Beams>.04;static const V Feet[Lights]={V(2600,-2300,260),V(2600,-100,260),V(6700,-3300,6900),V(9200,-1900,8900),V(6900,1300,3000),V(6200,7000,6900),V(5600,-10900,7100),V(5300,10900,7700),V(2600,-1200,1500)};
    TArray<FTransform> Aim[3];if(Lit)for(int I=0;I<Lights;++I){const double A=T*(.23+.05*(I%4))*(I%2?1:-1)+I*1.7,Lean=I<2||I==8?.42+.20*FMath::Sin(T*.41+I):.34+.22*FMath::Sin(T*.19+I*2);Aim[I%3].Add(FTransform(FRotationMatrix::MakeFromX(V(FMath::Cos(A)*Lean-.18,FMath::Sin(A)*Lean,1).GetSafeNormal()).ToQuat(),Feet[I],V(I<2||I==8?.62:1.)));}
    for(int I=0;I<3;++I){Show(Named(TEXT("Ray"),I),Lit);if(Lit)Place(Rows.FindRef(Named(TEXT("Ray"),I)).Get(),Aim[I]);}
    Light->SetScalarParameterValue(TEXT("Amount"),float(Beams*(Near?.34:.55)));
    Fires(Captain,Dt);
}
// Small fireworks every few seconds between half past seven and half past ten. From our island they are silent flowers.
void UIslandRival::Fires(AIslandCaptain& Captain,double Dt)
{
    const auto& S=Captain.Game.S;auto* Fx=Scene()->Fx.Get();if(!Fx||Captain.Subtle||!Captain.IsPlaying)return;
    const bool Hour=Party>=0?Party>.5:S.Minute>=19*60+30&&S.Minute<22*60+30&&S.Weather!=Showers&&S.Weather!=Gale&&!Harbour::Shut(S);if(!Hour){Next=FMath::Min(Next,3.);return;}
    if(Party>.5)Next=FMath::Min(Next,.4);Next-=Dt;if(Next>0)return;
    const int I=Shots++;const double Dice=Noise(I,S.Day,7),Size=(Party>=0?1.15:.85)+Noise(I,S.Day,8)*.6;Next=Party>=0?.16+Dice*.26:Shots%5?.7+Dice*1.4:9+Dice*13;
    constexpr C Dyes[]={0xff6a7a,0xffd05a,0x66e0ff,0x8dff9a,0xd08bff,0xffffff};const C A=Dyes[int(Noise(I,S.Day,9)*5.99)],B=Dyes[int(Noise(I,S.Day,10)*5.99)];
    const FTransform Home=GoldBay::Frame();const V At=Home.TransformPosition(V(9500+Dice*4500,-7500+Noise(I,S.Day,11)*17000,5600+Noise(I,S.Day,12)*3400)),Foot(At.X,At.Y,60);
    auto Fire=[&](const V& Q,double Later,const V& Speed,double Drag,double Weight,double Life,double R,C K,C End,int Look,double Power,double Tail){Fx::FMote M;M.Look=float(Look+(Tail>0?Fx::Along:Fx::Loose));M.Life=float(Life);M.Tint=float(K);M.Tint2=float(End);M.Speed=FVector3f(Speed);M.Drag=float(Drag);M.Weight=float(Weight);M.From=float(R);M.To=float(R*.5);M.Power=float(Power);if(Tail>0)M.Aspect=float(Tail);Fx->Throw(M,Q,Later);};
    Fire(Foot,0,V(0,0,(At.Z-Foot.Z)*1.45),.75,60,.95,46*Size,0xffe6b0,0xff9a4a,Fx::Spark,1.5,5);
    const bool Gold=I%4==3;const int Count=Gold?46:34+I%3*8;for(int J=0;J<Count;++J){const double Z0=1.-2.*(J+.5)/Count,Q=J*2.399963,R=FMath::Sqrt(1.-Z0*Z0);const V D(FMath::Cos(Q)*R,FMath::Sin(Q)*R,Z0);const C K=Gold?C(0xffc65a):J%3?A:B;Fire(At,.95,D*(Gold?2100:J%3?2700:1500)*Size,Gold?1.25:1.9,Gold?420:190,Gold?2.6:1.7+Noise(J,I,5)*.5,(Gold?34:46)*Size,K,Gold?C(0xff6a22):Mix(K,0x5a2a7a,.35),J%2?Fx::Spark:Fx::Dab,1.5,J%2?4.:0.);}
    Fire(At,.95,V::ZeroVector,0,0,.45,1500*Size,A,A,Fx::Glow,.55,0);
}
