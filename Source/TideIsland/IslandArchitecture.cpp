#include "IslandClay.h"
#include "IslandFlora.h"
#include "IslandBuildKit.h"
#include "IslandRoads.h"
#if TIDE_TOOLS
#include "HAL/IConsoleManager.h"
#endif
namespace Tide::Clay
{
void Batch::Build(const FTIPlace& B,int Island,int RoadMask)
{
    const int K=Kit::KindOf(B);
    if(K<0||K>=FMath::Max(int(CountKinds),int(Kit::KitKinds)))return;
    if(IsRoad(K)){Roads::Single(*this,B,Island,RoadMask);return;}
    {const FTransform Root=K<CountKinds?LotRoot(Island,B):FTransform(FRotator(0,B.Turn*90.,0),WorldAt(Island,Pt(B.Cell),2));Set(Root.GetLocation(),Root.Rotator().Yaw);}
    {Kit::FSite Site(*this,B,Island,K);if(Kit::Construct(Site)){Kit::KeepLife(Site);if(!Kit::Shared(K)||!Site.Done())return;}else Kit::DropLife(B);}
    if(K>=CountKinds)return;
    if(K==Field||K==Farm||K==Greenhouse)
    {
        Flora::FieldPlot(*this,B); // sheds, glass houses and yards come from the building kit
    }
    else if(K==Garden)Flora::GardenPlot(*this,B);
    else if(K==Grove)Flora::GrovePlot(*this,B);
    else if(K==Orchard)Flora::OrchardPlot(*this,B);
    else if(K==Park)Flora::ParkPlot(*this,B);
    else if(K==CoconutGrove||K==CaneField)Flora::ExportPlot(*this,B);
}

#if TIDE_TOOLS
static FAutoConsoleCommand GBuildingsGeometryProbe(
    TEXT("Tide.ProbeBuildings"),
    TEXT("Measure all building themes, levels and construction states against a 500-unit lot."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        int Cases=0,Failures=0;
        int AllWrong=0,Broken=0;
        for(int KindIndex=0;KindIndex<FMath::Max(int(CountKinds),int(Kit::KitKinds));++KindIndex)
        {
            double LargestHalfXY=0,LargestHeight=0;
            double Slow=0;int PeakVertices=0,WorstStyle=0,WorstLevel=0,WorstState=0,Wrong=0,ByLevel[3]={0,0,0},Turning=0;FString WrongAt;
            for(int StyleIndex=0;StyleIndex<CountStyles;++StyleIndex)for(int LevelIndex=1;LevelIndex<=3;++LevelIndex)
            for(int StateIndex=0;StateIndex<4;++StateIndex)
            {
                FTIPlace Site;Site.Id=73+KindIndex*101+StyleIndex*7+LevelIndex;
                Site.Cell=FIntPoint(StyleIndex,LevelIndex*3-6+StateIndex);   // the cell decides mirroring and brand
                Site.Kind=FMath::Min(KindIndex,int(CountKinds)-1);Site.Style=StyleIndex;Site.Level=LevelIndex;Site.Turn=(StyleIndex+LevelIndex+StateIndex)%4;
                Site.Crop=Grain;Site.Growth=99;Site.WaterDay=1;
                Site.Hours=StateIndex==1||StateIndex==2?1:0;
                Site.Upgrade=StateIndex==2;Site.Online=StateIndex!=3;
                Batch Mesh;Mesh.Detail=1;Mesh.TileSeed=Site.Id;
                const double Begin=FPlatformTime::Seconds();Mesh.Build(Site,0,15);if(StateIndex==0)Slow=FMath::Max(Slow,(FPlatformTime::Seconds()-Begin)*1000.);const int Still=Mesh.Pos.Num();
                // Moving parts at a few moments count as well.
                if(Site.Ready())for(int Moment=0;Moment<5;++Moment){Mesh.Set(WorldAt(0,MiddleOf(Site),2),Site.Turn*90.);Kit::Moving(Mesh,Site,Moment*7.3);Turning=FMath::Max(Turning,(Mesh.Pos.Num()-Still)/(Moment+1));}
                if(StateIndex==0)ByLevel[LevelIndex-1]=FMath::Max(ByLevel[LevelIndex-1],Still);
                // A single invalid number crashes the occlusion pass.
                for(int I=0;I<Mesh.Pos.Num();++I)if(Mesh.Pos[I].ContainsNaN()||Mesh.Nrm[I].ContainsNaN()){++Broken;UE_LOG(LogTemp,Error,TEXT("BuildingsProbe invalid vertex kind=%d style=%d level=%d state=%d turn=%d cell=(%d,%d) vertex=%d of %d position=%d"),KindIndex,StyleIndex,LevelIndex,StateIndex,Site.Turn,Site.Cell.X,Site.Cell.Y,I,Still,Mesh.Pos[I].ContainsNaN());break;}
                // Triangles whose winding disagrees with their normals would be drawn inside out.
                for(int I=0;I+2<Mesh.Ind.Num();I+=3)
                {
                    const int A=Mesh.Ind[I],D=Mesh.Ind[I+1],E=Mesh.Ind[I+2];if(int(Mesh.UV[A].X)==int(ESurf::Leaf))continue;   // leaves of a tree are lit as one crown, not one by one
                    const V Out=V::CrossProduct(Mesh.Pos[E]-Mesh.Pos[A],Mesh.Pos[D]-Mesh.Pos[A]);
                    if(Out.Size()>.6&&V::DotProduct(Out.GetSafeNormal(),(Mesh.Nrm[A]+Mesh.Nrm[D]+Mesh.Nrm[E]).GetSafeNormal())<-.12)
                    {
                        ++Wrong;const V Spot=(Mesh.Pos[A]+Mesh.Pos[D]+Mesh.Pos[E])/3.-WorldAt(0,MiddleOf(Site),2);if(StateIndex==0&&WrongAt.Len()<90)WrongAt+=FString::Printf(TEXT("(%d,%d,%d)"),int(Spot.X),int(Spot.Y),int(Spot.Z));
                    }
                }
                FBox Bounds(ForceInit);for(const V& Point:Mesh.Pos)Bounds+=Point-WorldAt(0,MiddleOf(Site),2);
                const double HalfXY=FMath::Max(FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X)),FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y)));
                if(HalfXY>LargestHalfXY){LargestHalfXY=HalfXY;WorstStyle=StyleIndex;WorstLevel=LevelIndex;WorstState=StateIndex;}
                LargestHeight=FMath::Max(LargestHeight,Bounds.GetSize().Z);PeakVertices=FMath::Max(PeakVertices,Still);
                ++Cases;
                const double Edge=FMath::Max(HalfOf(Site.Kind).X,HalfOf(Site.Kind).Y)*Unit+.05;
                if(HalfXY>Edge)
                {
                    ++Failures;
                    UE_LOG(LogTemp,Warning,TEXT("BuildingsProbe overflow kind=%d style=%d level=%d state=%d halfXY=%.2f min=(%.1f,%.1f) max=(%.1f,%.1f)"),KindIndex,StyleIndex,LevelIndex,StateIndex,HalfXY,Bounds.Min.X,Bounds.Min.Y,Bounds.Max.X,Bounds.Max.Y);
                }
            }
            AllWrong+=Wrong;
            UE_LOG(LogTemp,Display,TEXT("BuildingsProbe kind=%d halfXY=%.2f height=%.1f vertices=%d levels=%d/%d/%d ms=%.1f moving=%d inside-out=%d worstStyle=%d worstLevel=%d worstState=%d %s"),KindIndex,LargestHalfXY,LargestHeight,PeakVertices,ByLevel[0],ByLevel[1],ByLevel[2],Slow,Turning,Wrong,WorstStyle,WorstLevel,WorstState,*WrongAt);
        }
        UE_LOG(LogTemp,Display,TEXT("BuildingsProbe summary cases=%d footprintFailures=%d limit=250.05 invalid=%d inside-out=%d"),Cases,Failures,Broken,AllWrong);
    }));
#endif
}


