#include "IslandGuide.h"
#include "HarborGuide.h"
#include "HarborHUD.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandTown.h"

namespace Tide
{
FIntPoint GoodSpot(const FSim& G,int Kind)
{
    FIntPoint Best(-99,-99);int Most=-1;const auto& L=G.Here();
    for(const auto& Street:L.Places)if(IsRoad(Street.Kind))for(const auto& Step:Cardinal)
    {
        const FIntPoint P=Street.Cell+Step;const auto Quote=G.Quote(Kind,P,true);
        if(!Quote.Valid()||Quote.Link<1)continue;
        if(const int People=Passers(G,L,P)*20-Range(P,Cell(G.S.Player))*3;People>Most||Best.X==-99){Most=People;Best=P;}
    }
    return Best;
}
// A boat with people who mean to stay, as many as there are beds for
static void Call(FSim& G,int Minute)
{
    const int Room=FMath::Min(FirstSettlers,G.S.Lands[0].ImmigrantVacancy());if(Room<1||G.S.VisitorBook.Boats.ContainsByPredicate([](const auto& Boat){return Boat.Stay;}))return;
    auto& Boat=G.S.VisitorBook.Boats.AddDefaulted_GetRef();Boat.Island=0;Boat.Minute=Minute;Boat.People=Room;Boat.Stay=true;
}
struct FGuideModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Guide");}
    double Bonus(const FSim& G,EBonus Kind,int,int)const override{return Kind==EBonus::BuildDiscount&&G.S.Background==2?.1:0.;}
    void Begin(FSim& G)override
    {
        auto& Book=G.S.Guide;
        if(Book.Started)return;
        Book.Started=FMath::Max(1,G.S.Day);Book.Led=G.Guided&&G.S.Day==1;
        if(!Book.Led)return;
        // The first boat of the first day brings people who stay, tourists come later
        G.S.VisitorBook.Boats.RemoveAll([](const auto& Boat){return Boat.Island==0;});Call(G,11*60);
    }
    void Morning(FSim& G)override{if(G.S.Day>GuidedDays)G.S.Guide.Led=false;}
    bool Valid(const FTISession& S)const override{return S.Guide.Toured>=0;}
    void React(FSim& G,const FTideEvent& E)override
    {
        // On the first day small things are up within two hours, so that there is something to see for the first money spent
        if(!G.S.Guide.Led||G.S.Day!=1||E.Island!=0)return;
        if(E.Kind==EHappen::BuildStarted)if(auto* B=G.S.Lands[0].ById(E.Id);B&&B->Hours<=16){B->Hours=FMath::Min(B->Hours,2);B->Priority=2;}
        if(E.Kind==EHappen::BuildDone&&IsHome(E.A)&&G.S.Population()<24+FirstSettlers)Call(G,(G.S.Minute/5)*5+35);
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::GuideCommand(P,Command,A,B);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::GuideTick(P,Dt);}
    void Overlay(AHarborHUD& UI)override{Harbor::GuideOverlay(UI);}
};
FModule& GuideModule()
{
    static FGuideModule Module;
    return Module;
}
}
