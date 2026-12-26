#include "IslandSea.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandSim.h"

namespace Tide
{
bool KingTide(int Day){return Day>0&&Day%TideDays==0;}
int NextKingTide(int Day){return FMath::DivideAndRoundUp(FMath::Max(1,Day),TideDays)*TideDays;}
// Flat land lies about eighty centimetres above the sea. In the third year the water gets there.
double FloodLevel(const FSim& G,int Day){return KingTide(Day)?FMath::Min(76.,27.+(G.S.Sea.Rise+3*FMath::Max(0,Day-G.S.Day))*.1):0.;}
bool Floods(const FSim&,const FTILand& L,FIntPoint At,double Level)
{
    if(Level<=0||Coast(L.Id,Pt(At))<.65)return false;
    const double High=Ground(L.Id,Pt(At));if(High>=Level)return false;
    double Trees=0;
    for(const auto& B:L.Places)
    {
        if(B.Kind==SeaWall&&B.Ready()&&Range(B.Cell,At)<=2)return false;
        if(B.Kind==Mangrove&&B.Ready()&&Range(B.Cell,At)<=4)Trees+=5.;
    }
    return High<Level-FMath::Min(20.,Trees);
}
static bool CanSoak(const FTIPlace& B){return B.Kind!=SeaWall&&B.Kind!=Mangrove&&B.Kind!=Pier&&Plans[B.Kind].Site!=OnWater&&Plans[B.Kind].Site!=OnQuay;}
int WetSoon(const FSim& G)
{
    static int Key=-1,Day=-1,Kept=0;if(Key==G.Revision&&Day==G.S.Day)return Kept;Key=G.Revision;Day=G.S.Day;Kept=0;const double Level=FloodLevel(G,NextKingTide(G.S.Day));
    for(const auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(CanSoak(B)&&!IsRoad(B.Kind)){bool Wet=false;ForCells(B,[&](FIntPoint P){Wet|=Floods(G,L,P,Level);});Kept+=Wet;}
    return Kept;
}
int ReefGoal(const FSim& G)
{
    double Goal=88;
    for(const auto& L:G.S.Lands)if(L.Owned)
    {
        const double Heads=L.People.Num()+L.Visitors*.7,Cleaned=L.Total(Sewage)*220.;
        Goal-=L.Waste*.28+FMath::Max(0.,Heads-Cleaned)*.09+L.Total(CementWorks)*5.+L.Total(Phosphate)*6.+L.Total(FishCannery)*2.;Goal+=FMath::Min(9.,L.Total(Mangrove)*.6);
    }
    if(LawOn(G,LawReserve))Goal+=9;
    return FMath::Clamp(FMath::RoundToInt32(Goal),5,98);
}
struct FSeaModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Sea");}
    void Begin(FSim& G)override{auto& Q=G.S.Sea;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);}
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Sea;bool Was=false;
        for(auto& L:S.Lands)for(auto& B:L.Places){Was|=B.Soaked;B.Soaked=false;}
        if(Was)++G.Revision;
        if(S.Day==NextKingTide(S.Day)-1)G.Log(TEXT("明日天文大潮，低洼海岸注意防潮"),true);
        if(!KingTide(S.Day))return;
        const double Level=FloodLevel(G,S.Day);Q.Wet=Q.WetPlaces=0;Q.WetDay=S.Day;int Bill=0;
        for(auto& L:S.Lands)if(L.Owned)
        {
            for(int I=0;I<FMap::Size;++I)Q.Wet+=Floods(G,L,FMap::Coords(I),Level);
            for(auto& B:L.Places)
            {
                if(!CanSoak(B))continue;
                bool Wet=false;ForCells(B,[&](FIntPoint P){Wet|=Floods(G,L,P,Level);});if(!Wet)continue;
                B.Soaked=true;if(IsRoad(B.Kind))continue;
                ++Q.WetPlaces;Bill+=FMath::Clamp(Plans[B.Kind].Cost/40,1,60);
            }
        }
        if(Bill)G.Change(Events,-Bill);
        G.Emit(EHappen::Flooded,-1,Q.Wet);if(Q.WetPlaces)G.Log(FString::Printf(TEXT("大潮漫岸，%d 处建筑受淹  −%s"),Q.WetPlaces,*Yuan(Bill)),true);++G.Revision;
    }
    void Evening(FSim& G)override
    {
        auto& Q=G.S.Sea;Q.Rise+=3;const int Was=Q.Reef;
        Q.ReefDust+=(ReefGoal(G)-Q.Reef)*4;const int Whole=Q.ReefDust/100;Q.ReefDust-=Whole*100;Q.Reef=FMath::Clamp(Q.Reef+Whole,0,100);
        for(int Mark:{70,50,30})if(Was>=Mark&&Q.Reef<Mark){G.Emit(EHappen::ReefChanged,-1,Q.Reef-Was);G.Log(FString::Printf(TEXT("珊瑚出现白化，健康度降至 %d%%"),Q.Reef),true);}
    }
    bool Valid(const FTISession& S)const override{return S.Sea.Reef>=0&&S.Sea.Reef<=100&&S.Sea.Rise>=0;}
};
FModule& SeaModule(){static FSeaModule Module;return Module;}
}
