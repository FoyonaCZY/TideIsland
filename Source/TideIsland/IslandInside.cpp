#include "IslandInside.h"
#include "IslandInsideStage.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandClimate.h"
#include "IslandFishModels.h"
#include "IslandFlora.h"
#include "IslandFx.h"
#include "IslandModules.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandSound.h"
#include "IslandVisitors.h"
#include "TideIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// Opening a house. The mesh that stands in the town is built once more and sorted into what stays (pavement, furniture outside), what
// lifts off (roof, upper floors, signs) and what goes into the ground (the two walls towards the camera). The room itself is drawn from
// scratch. Everything lives in lot space, so moving a part is moving a component. Two are kept, nothing runs while all of them are shut.
namespace Tide::Inside
{
namespace
{
constexpr double OpenFor=.62,ShutFor=.52;                         // seconds
constexpr double Turned=25,Tilt=-44,Lens0=36;                     // how far the lens stands round the corner, how steep it looks, how long it is
enum EPart : uint8 {PKeep,PLid,PNear,PCount,PDrop,PNone=255};
struct FOpen
{
    int Place=0,Island=-1;uint32 ShellKey=0,RoomKey=0;double T=0,Used=0,Deep=230,Drawn=0;bool Up=false,Shown=false,Heard=false;   // Heard: the roof made its sound for the way it is going
    FRoom Room;FTransform Root;TWeakObjectPtr<UProceduralMeshComponent> Parts[PCount],Inner,Town;TWeakObjectPtr<UMaterialInstanceDynamic> Lid,Near,Air;double Lit=0;   // Town: the closed house, out of sight meanwhile. Lit: how far the lamps in the room are on
};
struct FThin {int Place=0;P Cell=P::ZeroVector;TWeakObjectPtr<UMaterialInstanceDynamic> Coat;};  // a neighbour that stands in the view
struct FDucked {TWeakObjectPtr<UInstancedStaticMeshComponent> Bed;int Index=0;FTransform At;bool Plant=false;};
struct FState
{
    TWeakObjectPtr<ACoastalScene> Scene;TArray<TUniquePtr<FOpen>> Kept;int Wanted=0,Island=-1,Epoch=-1;double Now=0,Looked=-9;
    TArray<FThin> Thin;TArray<FDucked> Ducked;int Cleared=0;      // Cleared: for which place the view was cleared
};
FState State;

double Smooth(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}
FOpen* Find(int Place){for(auto& X:State.Kept)if(X->Place==Place)return X.Get();return nullptr;}
int IndexOf(const FTILand& L,int Place){return L.Places.IndexOfByPredicate([&](const FTIPlace& B){return B.Id==Place;});}
FTransform RootOf(const FTIPlace& B,int Island){return LotRoot(Island,B);}
double SideOfLot(const FTIPlace& B){return (B.Cell.X+B.Cell.Y)&1?1:-1;}      // the same as FSite::Side

// ---------------------------------------------------------------- what the room has to know

uint32 KeyOfShell(const FTIPlace& B,int Term,bool Folded){return HashCombine(HashCombine(uint32(B.Id)*7919u,uint32(B.Kind*64+B.Level*8+B.Turn)),HashCombine(uint32(B.Style*64+(B.Hours>0)*2+int(B.Online)+Term*1024+Folded*8192),uint32(FMap::Id(B.Cell))));}
void Ask(const FSim& G,const FTIPlace& B,FRoom& R)
{
    const auto& L=G.Here();const auto* Shop=ShopOf(G.S,B);R=FRoom();R.Place=B;R.Kind=B.Kind;R.Level=FMath::Clamp(B.Level,1,3);R.Style=B.Style;R.Island=G.S.Local;R.Y=SideOfLot(B);
    if(Shop){R.Menu=Shop->Menu;R.AddOns=Shop->AddOns;R.Special=Shop->Menu.Find(Shop->Special);for(int Product:R.Menu)R.Stocked.Add(CanServe(L,*Shop,Product));}
    else if(Sells(B.Kind))for(int I=0;I<FMath::Min(4,R.Level+2);++I)if(const int Product=ShopKindProducts(B.Kind,I);Product>=0){R.Menu.Add(Product);R.Stocked.Add(true);}
    if(B.Kind==Museum)R.Fish=Clay::FishExhibit();
}
uint32 KeyOfRoom(const FRoom& R)
{
    uint32 K=HashCombine(uint32(R.AddOns+R.Special*64),uint32(R.Menu.Num()));for(int I=0;I<R.Menu.Num();++I)K=HashCombine(K,uint32(R.Menu[I]*2+R.Stocked[I]));for(const auto& F:R.Fish)K=HashCombine(K,uint32(F.X*4099+F.Y));return K;
}

// ---------------------------------------------------------------- taking the house apart

// Which way the lens looks, in lot space.
V LensWay(double Y){const double A=FMath::DegreesToRadians(Turned*Y);return V(FMath::Cos(A),FMath::Sin(A),0);}
// Would something upright with this top hide a part of the room or of the way to its door? At is in lot space.
bool Hides(const FRoom& R,const V& At,double Top,double Wide,double Path=90)    // Path: how much of the way in front of the door counts
{
    const V Way=LensWay(R.Y);const double Flat=1./FMath::Tan(FMath::DegreesToRadians(-Tilt));
    for(double H=20;H<=Top+1;H+=20){const V Q=At+Way*(H*Flat);if(Q.X>R.X0-Wide-Path&&Q.X<R.X1+Wide-10&&R.Y*Q.Y>R.W0-Wide-6&&R.Y*Q.Y<R.W1+Wide+6)return true;}
    return false;
}
struct FSorter
{
    const Batch& M;const FRoom& R;TArray<V> At;TArray<uint8> Part;TArray<int> Boss;
    FSorter(const Batch& B,const FRoom& Room,const FTransform& Root):M(B),R(Room)
    {
        const int N=B.Pos.Num();At.SetNumUninitialized(N);for(int I=0;I<N;++I)At[I]=Root.InverseTransformPosition(B.Pos[I]);Part.Init(PNone,N);Boss.SetNumUninitialized(N);for(int I=0;I<N;++I)Boss[I]=I;
        for(int I=0;I+2<B.Ind.Num();I+=3){Join(B.Ind[I],B.Ind[I+1]);Join(B.Ind[I],B.Ind[I+2]);}
    }
    int Head(int I){while(Boss[I]!=I){Boss[I]=Boss[Boss[I]];I=Boss[I];}return I;}
    void Join(int A,int B){A=Head(A);B=Head(B);if(A!=B)Boss[FMath::Max(A,B)]=FMath::Min(A,B);}
    void Give(int From,int To,uint8 P0){for(int I=From;I<To;++I)Part[I]=P0;}
    uint8 Judge(const FBox& Q)const
    {
        const V Mid=Q.GetCenter(),Size=Q.GetSize();const double Top=R.F+R.High;
        if(Q.Min.Z>Top-30)return PLid;
        bool In=false,Touch=false,Flank=false;for(const FBox& H:R.Halls){In|=Q.Min.X>H.Min.X+1&&Q.Max.X<H.Max.X-1&&Q.Min.Y>H.Min.Y+1&&Q.Max.Y<H.Max.Y-1&&Q.Max.Z>R.F+.5;Touch|=Q.Min.X<H.Max.X+5&&Q.Max.X>H.Min.X-5&&Q.Min.Y<H.Max.Y+5&&Q.Max.Y>H.Min.Y-5;Flank|=Q.Min.X<H.Max.X+16&&Q.Max.X>H.Min.X-16&&Q.Min.Y<H.Max.Y+16&&Q.Max.Y>H.Min.Y-16;}
        if(In)return PDrop;
        if(Flank&&Q.Max.Z>40)
        {
            if(Q.Min.Z<30&&Q.Max.Z>Top-50&&(Size.X>60||Size.Y>60))return PNear;                               // stairs to a roof that is not there any more
            for(const FBox& H:R.Halls)
            {
                const double A=FMath::Min(R.Y*H.Min.Y,R.Y*H.Max.Y),B=FMath::Max(R.Y*H.Min.Y,R.Y*H.Max.Y),W=R.Y*Mid.Y;const bool Along0=W>A&&W<B,Deep0=Mid.X>H.Min.X&&Mid.X<H.Max.X;
                if(Along0&&Q.Min.X<H.Min.X-20&&Q.Max.X>H.Min.X+2)return PNear;                       // goes in through the front
                if(Q.Max.Z<58)continue;                                                               // what hangs flat on the outside of a wall goes with the wall
                if(Along0&&Size.X<26&&FMath::Abs(Mid.X-H.Max.X)<22||Deep0&&Size.Y<26&&FMath::Abs(W-B)<22)return PDrop;
                if(Along0&&Size.X<26&&FMath::Abs(Mid.X-H.Min.X)<22||Deep0&&Size.Y<26&&FMath::Abs(W-A)<22)return PNear;
            }
        }
        if(Touch&&Q.Max.Z>40)
        {
            // Rounded corners, trims and downpipes: the one at the far end belongs to the walls that stay.
            bool Corner=false;for(const FBox& H:R.Halls)for(double X:{H.Min.X,H.Max.X})for(double Z:{H.Min.Y,H.Max.Y})Corner|=FMath::Abs(Mid.X-X)<20&&FMath::Abs(Mid.Y-Z)<20;
            const bool Upright=Q.Min.Z<60&&Size.X<48&&Size.Y<48&&(Corner||Q.Min.Z<30&&Q.Max.Z>Top-34),Deep=Mid.X>(R.X0+R.X1)*.5,Far=R.Y*Mid.Y>(R.W0+R.W1)*.5;
            if(Upright)return Deep&&Far?PDrop:PNear;
            if(Q.Min.Z>30)
            {
                const bool Behind=(Mid.X>R.X1-8&&Size.X<90)||(R.Y*Mid.Y>R.W1-8&&Size.Y<90&&Mid.X>R.X0+20);if(Behind)return PDrop;
                return Mid.Z<112?PNear:PLid;
            }
        }
        if(Q.Min.Z>R.F+58&&Q.Max.X>R.X0-130&&Q.Min.X<R.X0+10)return PLid;                                  // the edge of an awning, a lamp on a bracket: nothing hangs in the air without a house
        if(Size.X<34&&Size.Y<34&&Size.Z>88&&Q.Min.Z<30&&Q.Max.X>R.X0-130&&Q.Min.X<R.X0)return PNear;         // the posts of a canopy that has just left
        if(Q.Max.Z>132&&Hides(R,V(Mid.X,Mid.Y,0),Q.Max.Z,0,30))return PNear;
        for(const FBox& H:R.Halls)if(Q.Max.Z>R.F+2&&Q.Min.X>H.Min.X-4&&Q.Max.X<H.Max.X+4&&Q.Min.Y>H.Min.Y-4&&Q.Max.Y<H.Max.Y+4)return Mid.X<(H.Min.X+H.Max.X)*.5||R.Y*Mid.Y<R.Y*H.GetCenter().Y?PNear:PDrop;   // what is left of the walls themselves
        return PKeep;
    }
    void Sort(const FNotes& Marks)
    {
        for(const auto& W:Marks.Walls)Give(W.X,W.Y,W.Z==ESide::Front?PNear:W.Z==ESide::Back?PDrop:(W.Z==ESide::Left)==(R.Y>0)?PNear:PDrop);
        for(const auto& Q:Marks.Rooms)Give(Q.X,Q.Y,PDrop);
        for(const auto& Q:Marks.Aloft)Give(Q.X,Q.Y,PLid);
        for(const auto& Q:Marks.Strings)Give(Q.X,Q.Y,PLid);                                             // the lights in the yard hang from the eaves, so they go up with the roof
        auto Pole=[&](const FBox& B)
        {
            const V Size=B.GetSize();if(Size.X>16||Size.Y>16||Size.Z<90)return false;const V Tip(B.GetCenter().X,B.GetCenter().Y,B.Max.Z);
            for(const auto& Q:Marks.Strings)for(int I=Q.X;I<Q.Y;I+=3)if((At[I]-Tip).SizeSquared()<400)return true;return false;
        };
        // Whole things first: a parasol is pole and cloth, and both go the same way.
        TArray<FIntPoint> Whole=Marks.Things;Whole.Sort([](const FIntPoint& A,const FIntPoint& B){return A.Y-A.X>B.Y-B.X;});
        for(const auto& Q:Whole)
        {
            if(Q.Y-Q.X<3||Part[Q.X]!=PNone||Part[Q.Y-1]!=PNone)continue;FBox Room(ForceInit);for(int I=Q.X;I<Q.Y;++I)Room+=At[I];const V Size=Room.GetSize();
            if((Size.X>300||Size.Y>300)&&Room.Min.Z<R.F+R.High-30)continue;Give(Q.X,Q.Y,Judge(Room));
        }
        TMap<int,FBox> Boxes;for(int I=0;I<At.Num();++I)if(Part[I]==PNone)Boxes.FindOrAdd(Head(I),FBox(ForceInit))+=At[I];
        TMap<int,uint8> Says;for(const auto& Q:Boxes)Says.Add(Q.Key,Pole(Q.Value)?PNear:Judge(Q.Value));for(int I=0;I<At.Num();++I)if(Part[I]==PNone)Part[I]=Says.FindRef(Head(I));
    }
    void Pull(uint8 Which,const FTransform& Root,Batch& Out)const
    {
        TArray<int> New;New.Init(-1,At.Num());const bool Grained=M.Tangents.Num()==M.Pos.Num();
        for(int I=0;I+2<M.Ind.Num();I+=3)
        {
            if(Part[M.Ind[I]]!=Which)continue;
            for(int J=0;J<3;++J)
            {
                const int A=M.Ind[I+J];if(New[A]<0){New[A]=Out.Pos.Add(At[A]);Out.Nrm.Add(Root.InverseTransformVectorNoScale(M.Nrm[A]));Out.UV.Add(M.UV[A]);Out.Col.Add(M.Col[A]);if(Grained)Out.Tangents.Add(FProcMeshTangent(Root.InverseTransformVectorNoScale(M.Tangents[A].TangentX),M.Tangents[A].bFlipTangentY));}
                Out.Ind.Add(New[A]);
            }
        }
    }
};
UProceduralMeshComponent* Layer(ACoastalScene& S,TWeakObjectPtr<UProceduralMeshComponent>& Slot){if(!Slot.IsValid()){Slot=S.MakeLayer();Slot->SetVisibility(false);}return Slot.Get();}
UMaterialInstanceDynamic* Coated(ACoastalScene& S,TWeakObjectPtr<UMaterialInstanceDynamic>& Slot,const TCHAR* Name=TEXT("/Game/Materials/M_Cutaway.M_Cutaway"))
{
    if(!Slot.IsValid()){auto* M=LoadObject<UMaterialInterface>(nullptr,Name);Slot=UMaterialInstanceDynamic::Create(M?M:static_cast<UMaterialInterface*>(S.Base.Get()),&S);}
    return Slot.Get();
}
void Follow(ACoastalScene& S,UMaterialInstanceDynamic* M,double Fade)   // the grid is the one thing that changes the town's own paint while it stands there
{
    if(!M)return;float Power=1;if(S.Base)S.Base->GetScalarParameterValue(TEXT("Power"),Power);M->SetScalarParameterValue(TEXT("Power"),Power);M->SetScalarParameterValue(TEXT("Fade"),float(Fade));
}
void BuildShell(ACoastalScene& S,const FTIPlace& B,FOpen& X,bool Folded)     // Folded: wind is coming, the shades are down
{
    Batch Plot;Plot.Furled=Folded;Plot.SeasonId=S.Season;Plot.TileSeed=B.Id;Plot.Instanced=true;FNotes Marks;Notes=&Marks;Plot.Build(B,X.Island,0);Notes=nullptr;
    if(LifeOf(B))Plot.Occlude(.75,WorldAt(X.Island,Pt(B.Cell)).Z);
    FSorter Sorter(Plot,X.Room,X.Root);Sorter.Sort(Marks);X.Deep=X.Room.F+X.Room.High+24;
    for(int I=0;I<Sorter.At.Num();++I)if(Sorter.Part[I]==PNear)X.Deep=FMath::Max(X.Deep,Sorter.At[I].Z+20);
    // A seat whose chair went away with a wall is no seat any more.
    X.Room.Lost.Reset();if(const auto* Life=LifeOf(B))
    {
        TArray<uint8> Solid;Solid.Init(0,2500);auto Cell0=[](double A){return FMath::Clamp(int((A+250)/10),0,49);};for(int I=0;I<Sorter.At.Num();++I)if(const V& Q=Sorter.At[I];Sorter.Part[I]==PKeep&&Q.Z>20&&Q.Z<130)Solid[Cell0(Q.X)*50+Cell0(Q.Y)]=1;
        for(const auto& U:Life->Uses){const V& Q=U.At;bool Stands=false;for(int A=-2;A<=2;++A)for(int C0=-2;C0<=2;++C0)Stands|=Solid[Cell0(Q.X+A*10)*50+Cell0(Q.Y+C0*10)]!=0;if(!Stands)X.Room.Lost.Add(P(Q.X,Q.Y));}
    }
    for(int K=0;K<PCount;++K)
    {
        Batch Part;Sorter.Pull(uint8(K),X.Root,Part);auto* To=Layer(S,X.Parts[K]);UMaterialInterface* Paint=K==PLid?Coated(S,X.Lid):K==PNear?Coated(S,X.Near):static_cast<UMaterialInterface*>(S.Base.Get());
        Part.Bake(To,Paint,0,true);To->SetWorldTransform(X.Root);
    }
}
void BuildRoom(ACoastalScene& S,FOpen& X)
{
    Batch Room;Room.SeasonId=S.Season;Room.TileSeed=X.Place;Room.Instanced=true;Room.Frame=FTransform::Identity;Room.Reserve(60000);
    X.Room.Mesh=&Room;Furnish(X.Room);X.Room.Mesh=nullptr;Room.Occlude(.72,-12);
    auto* To=Layer(S,X.Inner);Room.Bake(To,Coated(S,X.Air,TEXT("/Game/Materials/M_Indoor.M_Indoor")),0,true);To->SetWorldTransform(X.Root);
}
// Between walls it never gets as dark as outside, and after dark the lamps are on as long as somebody works there.
void Illuminate(ACoastalScene& S,const FSim& G,const FTIPlace& B,FOpen& X,double Dt)
{
    const bool Works=B.Online&&(Sells(B.Kind)?Trading(G,G.Here(),B,G.S.Minute)||Lodging(B.Kind):B.Jobs>0);const bool Late=Lodging(B.Kind)&&(G.S.Minute>=1380||G.S.Minute<360);X.Lit+=((Late?.42:Works?1.:.16)-X.Lit)*(1.-FMath::Exp(-Dt*4));if(!X.Air.IsValid())return;
    float Power=1;S.Base->GetScalarParameterValue(TEXT("Power"),Power);const double Night=S.Nightfall(),On=Night*X.Lit*Power;const FLinearColor Noon(.20f,.195f,.185f),Dusk0(.035f,.045f,.075f),Warm(.42f,.31f,.20f);
    X.Air->SetScalarParameterValue(TEXT("Power"),Power);X.Air->SetVectorParameterValue(TEXT("Fill"),FMath::Lerp(Noon,Dusk0,float(Night))+Warm*float(On));
}

// ---------------------------------------------------------------- clearing the view

void Restore(ACoastalScene& S)
{
    for(const auto& Q:State.Ducked)if(auto* Bed=Q.Bed.Get();Bed&&Q.Index<Bed->GetInstanceCount())
    {
        if(Q.Plant){Bed->SetCustomDataValue(Q.Index,4,float(S.GetWorld()->GetTimeSeconds()));Bed->SetCustomDataValue(Q.Index,5,.05f);}
        else {FTransform Is;Bed->GetInstanceTransform(Q.Index,Is,true);if(Is.GetScale3D().X<.01)Bed->UpdateInstanceTransform(Q.Index,Q.At,true,false,true);}
        Bed->MarkRenderInstancesDirty();
    }
    State.Ducked.Reset();State.Thin.Reset();State.Cleared=0;
}
void ClearView(AIslandCaptain& P0,ACoastalScene& S,FOpen& X)
{
    const auto& L=P0.Game.Here();const auto& R=X.Room;
    if(State.Cleared!=X.Place)
    {
        Restore(S);State.Cleared=X.Place;State.Looked=-9;
        const auto* Own=L.ById(X.Place);if(!Own)return;
        for(const auto& B:L.Places)
        {
            if(B.Id==X.Place||IsRoad(B.Kind)||(Pt(B.Cell)-Pt(Own->Cell)).Size()>5.2)continue;const auto* Life=LifeOf(B);const FTransform Root=RootOf(B,X.Island);bool Way=false;
            const double High=Life?Life->High:S.Fx?S.Fx->Tall(B):250.;TArray<FBox,TInlineAllocator<4>> Boxes;if(Life)for(const FBox& H:Life->Halls)Boxes.Add(H);if(Boxes.IsEmpty())Boxes.Add(FBox(V(-190,-190,0),V(190,190,High)));
            for(const FBox& H:Boxes)for(int I=0;I<=4&&!Way;++I)for(int J=0;J<=4&&!Way;++J){const V At=X.Root.InverseTransformPosition(Root.TransformPosition(V(FMath::Lerp(H.Min.X,H.Max.X,I/4.),FMath::Lerp(H.Min.Y,H.Max.Y,J/4.),0)));Way=Hides(R,V(At.X,At.Y,0),High+At.Z,14);}
            if(!Way)continue;FThin T;T.Place=B.Id;T.Cell=Pt(B.Cell);Coated(S,T.Coat)->SetScalarParameterValue(TEXT("Low"),float(Root.GetTranslation().Z+14));State.Thin.Add(T);
        }
    }
    // Trees and street furniture are planted afresh now and then, so look again.
    if(State.Now-State.Looked<.8)return;State.Looked=State.Now;const float Clock0=float(S.GetWorld()->GetTimeSeconds());
    auto Known0=[&](const UInstancedStaticMeshComponent* Bed,int I){return State.Ducked.ContainsByPredicate([&](const FDucked& Q){return Q.Bed.Get()==Bed&&Q.Index==I;});};
    auto Sweep0=[&](UInstancedStaticMeshComponent* Bed,double High,double Wide,bool Plant0)
    {
        if(!Bed)return;bool Any=false;
        for(int I=0;I<Bed->GetInstanceCount();++I)
        {
            FTransform At;Bed->GetInstanceTransform(I,At,true);const double Size=At.GetScale3D().Z;if(Size<.01||(At.GetTranslation()-X.Root.GetTranslation()).SizeSquared2D()>FMath::Square(2300.))continue;
            const V Q=X.Root.InverseTransformPosition(At.GetTranslation());if(!Hides(R,V(Q.X,Q.Y,0),High*Size+Q.Z,Wide*Size))continue;
            if(!Known0(Bed,I))State.Ducked.Add({Bed,I,At,Plant0});else if(Plant0)continue;
            if(Plant0)Bed->SetCustomDataValue(I,4,-FMath::Max(.01f,Clock0));else Bed->UpdateInstanceTransform(I,FTransform(At.GetRotation(),At.GetTranslation()-V(0,0,400),V(.001)),true,false,true);Any=true;
        }
        if(Any)Bed->MarkRenderInstancesDirty();
    };
    if(S.Flora)for(const auto& Q:S.Flora->Beds)if(Flora::KindOf(Q.Key)==Flora::EPlant::Tree)Sweep0(Q.Value,430,110,true);
    if(S.Streets)for(const auto& Q:S.Streets->Gear){using Clay::Roads::EGear;const auto G=EGear(Q.Key);const double High=G==EGear::Lamp||G==EGear::Twin||G==EGear::Pole?360:G==EGear::Shelter||G==EGear::Crossing||G==EGear::Finger?230:0;if(High>0)Sweep0(Q.Value,High,G==EGear::Shelter?70:10,false);}
}

// ---------------------------------------------------------------- the movement

void Pose0(ACoastalScene& S,FOpen& X,bool Calm)
{
    const double T=X.T;double Rise=0,Lean=0,Fade=0,Sink=0,Breath=1;
    if(Calm)Fade=Smooth(T);
    else if(X.Up)
    {
        // It gathers itself, comes off, and is gone before it stops. The front follows a moment later, the room takes a breath.
        const double Dip=FMath::Clamp(T/.20,0.,1.),U=FMath::Clamp((T-.16)/.84,0.,1.),W=FMath::Clamp((T-.20)/.52,0.,1.),Q=FMath::Clamp((T-.36)/.64,0.,1.);
        Rise=-7*FMath::Sin(PI*Dip)+250*FMath::Pow(U,1.9);Lean=9*U*U;Fade=Smooth((U-.34)/.58);Sink=X.Deep*FMath::Min(1.,W*W*(1.35-.35*W));Breath=1-.10*(1-Q)*FMath::Cos(Q*PI*1.5);
    }
    else
    {
        // Down again: the front first, then the roof falls the last bit, lands and settles.
        const double Q=1-T,W=FMath::Clamp(Q/.55,0.,1.),D=FMath::Clamp((Q-.10)/.66,0.,1.),After=FMath::Clamp((Q-.76)/.24,0.,1.);
        Sink=X.Deep*(1-FMath::Sin(W*PI*.5));Rise=230*(1-D*D)+(After>0?9*FMath::Sin(PI*After)*(1-After):0);Lean=7*(1-D);Fade=1-Smooth(D/.6);
    }
    const V Hinge(X.Room.X1,0,X.Room.F+X.Room.High);
    if(auto* Lid=X.Parts[PLid].Get()){Lid->SetWorldTransform(FTransform(-Hinge)*FTransform(FRotator(Lean,0,0))*FTransform(Hinge+V(0,0,Rise))*X.Root);Lid->SetVisibility(Fade<.995);Follow(S,X.Lid.Get(),Fade);}
    if(auto* Near=X.Parts[PNear].Get()){Near->SetWorldTransform(FTransform(V(0,0,-Sink))*X.Root);Near->SetVisibility(Calm?Fade<.995:Sink<X.Deep-.5);Follow(S,X.Near.Get(),Calm?Fade:0);}
    if(auto* Keep=X.Parts[PKeep].Get())Keep->SetVisibility(true);
    if(auto* Inner=X.Inner.Get()){Inner->SetWorldTransform(FTransform(FQuat::Identity,V(0,0,X.Room.F*(1-Breath)),V(1,1,Breath))*X.Root);Inner->SetVisibility(true);}
}
void Back(FOpen& X){if(auto* Was=X.Town.Get())Was->SetVisibility(true);X.Town=nullptr;}
void HideAll(FOpen& X){Back(X);for(auto& Q:X.Parts)if(auto* M=Q.Get())M->SetVisibility(false);if(auto* M=X.Inner.Get())M->SetVisibility(false);X.Shown=false;}
void Discard(FOpen& X){Back(X);for(auto& Q:X.Parts)if(auto* M=Q.Get())M->DestroyComponent();if(auto* M=X.Inner.Get())M->DestroyComponent();}
}

const FRoom* RoomOf(int Place){const auto* X=Find(Place);return X&&X->Shown?&X->Room:nullptr;}
uint32 Stamp(int Place){const auto* X=Find(Place);return X&&X->Shown?HashCombine(X->ShellKey,X->RoomKey)|1u:0u;}
double Openness(int Place){const auto* X=Find(Place);return X&&X->Shown?Smooth(X->T):0.;}
int Watched(){return State.Wanted;}
double Shrink(const FVector2D& Tile)
{
    double Least=1;for(const auto& X:State.Kept)if(X->Shown)Least=FMath::Min(Least,1-.17*Smooth(X->T)*(1-FMath::SmoothStep(560.,1080.,FVector2D::Distance(Tile*Unit,FVector2D(X->Root.GetTranslation())))));return Least;
}
bool Roofed(const FVector2D& Tile)
{
    for(const auto& X:State.Kept)if(X->Shown)
    {
        const V Q=X->Root.InverseTransformPosition(V(Tile.X*Unit,Tile.Y*Unit,0));for(const FBox& H:X->Room.Halls)if(Q.X>H.Min.X&&Q.X<H.Max.X&&Q.Y>H.Min.Y&&Q.Y<H.Max.Y)return true;
    }
    return false;
}
bool Bare(int Place)
{
    if(State.Kept.IsEmpty())return false;if(const auto* X=Find(Place);X&&X->Shown)return true;return State.Thin.ContainsByPredicate([&](const FThin& T){return T.Place==Place;});
}
UMaterialInterface* Coat(int Place){for(const auto& T:State.Thin)if(T.Place==Place)return T.Coat.Get();return nullptr;}
bool Veiled(const FVector2D& Tile){for(const auto& T:State.Thin)if(FMath::Abs(Tile.X-T.Cell.X)<.5&&FMath::Abs(Tile.Y-T.Cell.Y)<.5)return true;return false;}

static void Advance(AIslandCaptain& P0,double Dt)
{
    State.Now+=Dt;
    if(State.Epoch!=P0.Epoch){State.Epoch=P0.Epoch;if(P0.Page!=EPage::Stores)State.Wanted=0;}      // another game was started or loaded
    for(auto& X:State.Kept)
    {
        X->Up=X->Place==State.Wanted;if(X->Up)X->Used=State.Now;
        if(X->Shown)X->T=FMath::Clamp(X->T+(X->Up?Dt/OpenFor:-Dt/ShutFor)*(P0.Subtle?1.6:1.),0.,1.);
    }
}
static void Present(AIslandCaptain& P0)
{
    auto* S=P0.Scene.Get();if(!S)return;const auto& G=P0.Game;const auto& L=G.Here();
    if(State.Scene.Get()!=S||State.Island!=G.S.Local)
    {
        if(State.Scene.Get()==S)for(auto& X:State.Kept)Discard(*X);State.Kept.Reset();State.Thin.Reset();State.Ducked.Reset();State.Cleared=0;State.Scene=S;State.Island=G.S.Local;
    }
    const auto* Want=State.Wanted?L.ById(State.Wanted):nullptr;if(Want&&(Want->Hours||!Known(Want->Kind)))Want=nullptr;          // one that is shut for the day can be looked into as well, it is dark in there
    if(!Want&&State.Kept.IsEmpty())return;
    if(Want&&!Find(Want->Id))
    {
        // Keep two: the one that is open and the one before.
        if(State.Kept.Num()>=2)
        {
            int Old=0;for(int I=1;I<State.Kept.Num();++I)if(State.Kept[I]->Used<State.Kept[Old]->Used)Old=I;
            Discard(*State.Kept[Old]);State.Kept.RemoveAt(Old);
        }
        State.Kept.Add(MakeUnique<FOpen>());auto& X=*State.Kept.Last();X.Place=Want->Id;X.Island=G.S.Local;X.Up=true;X.Used=State.Now;
    }
    FOpen* Open=nullptr;
    for(auto& Slot:State.Kept)
    {
        auto& X=*Slot;const int Index=IndexOf(L,X.Place);const auto* B=Index>=0?&L.Places[Index]:nullptr;auto* House=S->Houses.IsValidIndex(Index)?S->Houses[Index].Get():nullptr;
        if(!B||B->Hours||!House){HideAll(X);X.T=0;continue;}
        if(X.T<=0&&!X.Up){if(X.Shown)HideAll(X);continue;}
        const bool Folded=Furled(G,X.Island,uint32(B->Id));const uint32 Shell0=KeyOfShell(*B,S->Season,Folded);FRoom Now;Ask(G,*B,Now);const uint32 Room0=KeyOfRoom(Now);
        if(Shell0!=X.ShellKey||Room0!=X.RoomKey)
        {
            const double Began=FPlatformTime::Seconds();const bool Whole=Shell0!=X.ShellKey;X.ShellKey=Shell0;X.RoomKey=Room0;X.Root=RootOf(*B,X.Island);
            if(const auto* Life=LifeOf(*B);Life&&Life->Halls.Num())
            {
                Now.Halls=Life->Halls;const FBox& H=Now.Halls[0];Now.X0=H.Min.X;Now.X1=H.Max.X;Now.W0=FMath::Min(Now.Y*H.Min.Y,Now.Y*H.Max.Y);Now.W1=FMath::Max(Now.Y*H.Min.Y,Now.Y*H.Max.Y);Now.F=H.Min.Z;Now.High=H.Max.Z-H.Min.Z;Now.Yard=Life->Yard;
            }
            X.Room=MoveTemp(Now);BuildRoom(*S,X);if(Whole)BuildShell(*S,*B,X,Folded);
            UE_LOG(LogTideIsland,Display,TEXT("Inside: place %d kind %d level %d, %s in %.1f ms"),X.Place,B->Kind,B->Level,Whole?TEXT("house and room"):TEXT("room"),(FPlatformTime::Seconds()-Began)*1000.);
            if(State.Cleared==X.Place)State.Cleared=0;
        }
        if(!X.Shown||X.Heard!=X.Up){if(!X.Shown||X.T<1||!X.Up)Whoosh(*S,X.Root.GetTranslation()+V(0,0,120),X.Up);X.Heard=X.Up;}
        if(X.Town.Get()!=House){Back(X);X.Town=House;}X.Shown=true;House->SetVisibility(false);Pose0(*S,X,P0.Subtle);Illuminate(*S,G,*B,X,1./60);if(!Open||X.Up)Open=&X;
    }
    if(!Open){if(State.Cleared)Restore(*S);return;}
    if(Open->Up)ClearView(P0,*S,*Open);
    else if(State.Ducked.Num()&&Open->T<.5){const auto Thin=State.Thin;const int Was=State.Cleared;Restore(*S);State.Thin=Thin;State.Cleared=Was;}
    for(auto& T:State.Thin)Follow(*S,T.Coat.Get(),Smooth(Open->T));
}
static void Enliven(AIslandCaptain& P0,Batch& M,double Time)
{
    auto* S=P0.Scene.Get();if(!S)return;
    for(auto& Slot:State.Kept)
    {
        auto& X=*Slot;if(!X.Shown)continue;const double Open=Smooth(X.T);M.Frame=X.Root;
        if(X.T>.35)
        {
            Running(M,X.Room,P0.Subtle?Time*.5:Time);M.Frame=X.Root;HandsBusy(M,X.Room,Time);M.Frame=X.Root;Tuck(P0,M,X.Room,Time);M.Frame=X.Root;
            if(X.Lit>.6&&X.T>.9&&Time>X.Drawn&&Time-X.Drawn<.3)Breathe(*S,X.Room,X.Root,Time,Time-X.Drawn);
        }
        X.Drawn=Time;
        if(S->Nightfall()>.02f)for(int I=0;I<X.Room.Lamps.Num();++I){const auto& Q=X.Room.Lamps[I];S->Shine(3000000+X.Place*32+I,X.Root.TransformPosition(Q.At),Q.Paint,float(Q.Power*Open*X.Lit*.7),float(300+130*Q.Power),0);}
        M.Frame=FTransform::Identity;
    }
}
}

namespace Harbor
{
bool HasInside(int Kind){return Tide::Inside::Known(Kind);}
void LookInside(AIslandCaptain&,int Place){Tide::Inside::State.Wanted=Place;}
double Opened(int Place){return Tide::Inside::Openness(Place);}
bool InsideView(const AIslandCaptain& P,int Place,double Cover,FVector2D& Look,double& Yaw,double& Pitch,double& Zoom,double& Lift,double& Fov)
{
    using namespace Tide::Inside;const auto* B=P.Game.Here().ById(Place);if(!B)return false;
    const bool In=Known(B->Kind)&&!B->Hours;Cover=FMath::Clamp(Cover,0.,.7);const double Y=SideOfLot(*B);
    Yaw=B->Turn*90.+Turned*(In?Y:1.);Pitch=In?Tilt:-31.;Zoom=In?FMath::Max(1190.,735./(1.-Cover)):1750.;Lift=In?62.:120.;Fov=Lens0;
    const double Side=Zoom*FMath::Tan(FMath::DegreesToRadians(27.5))*Cover/Tide::Unit,A=FMath::DegreesToRadians(Yaw);   // half of what the panel hides
    Look=Tide::Pt(B->Cell)+FVector2D(-FMath::Sin(A),FMath::Cos(A))*Side;
    if(In){const FVector Mid=FRotator(0,B->Turn*90.,0).RotateVector(FVector(8,Y*4,0));Look+=FVector2D(Mid.X,Mid.Y)/Tide::Unit;}
    return true;
}
}
namespace Tide
{
struct FInsideModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Inside");}
    void Tick(AIslandCaptain& P,float Dt)override{Inside::Listen(P);Inside::Advance(P,Dt);}
    void Cast(AIslandCaptain& P,double)override{Inside::Present(P);}
    void Animate(AIslandCaptain& P,Clay::Batch& M,double Time)override{Inside::Enliven(P,M,Time);}
    // For reviews: Inside <kind, -1 shuts> <hundredths of the screen under a panel>, InsideShop <level> <extras>. The rest is in IslandInside_People.cpp
    bool Command(AIslandCaptain& P,FName Id,int A,int B)override
    {
#if TIDE_TOOLS
        auto& L=P.Game.Here();
        if(Id==TEXT("Inside"))
        {
            const int Place=A<0?0:L.Nearest(A,Cell(P.Lensing.Camera?P.Lensing.Look:P.Game.S.Player));Harbor::LookInside(P,Place);
            if(Place)if(double Yaw=0,Pitch=0,Zoom=0,Lift=0,Fov=0;Harbor::InsideView(P,Place,B*.01,P.Lensing.Look,Yaw,Pitch,Zoom,Lift,Fov)){auto& Q=P.Lensing;Q.Camera=true;Q.Yaw=Yaw;Q.Pitch=Pitch;Q.Zoom=Zoom;Q.Lift=Lift;Q.Fov=Fov;}
            return true;
        }
        if(Id==TEXT("InsideShop"))
        {
            if(auto* Place=L.ById(Inside::Watched());Place){if(A>0)Place->Level=A;if(auto* Shop=ShopAt(P.Game.S,Place->Id);Shop&&B>=0)Shop->AddOns=B;++P.Game.Revision;}return true;
        }
        return Inside::Stagehand(P,Id,A,B);
#else
        (void)P;(void)Id;(void)A;(void)B;return false;
#endif
    }
};
FModule& InsideModule()
{
    static FInsideModule Module;
    return Module;
}
}
