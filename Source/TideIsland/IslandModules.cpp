#include "IslandModules.h"
#include "IslandSim.h"
#include "IslandCaptain.h"

namespace Tide
{
// One accessor per feature file. Order only affects drawing and tie-breaking.
FModule& FishingModule();
FModule& MuseumModule();
FModule& FestivalModule();
FModule& TownModule();
FModule& VisitorModule();
FModule& PerkModule();
FModule& HappeningModule();
FModule& GroupModule();
FModule& PetModule();
FModule& ShopModule();
FModule& CompanyModule();
FModule& SupplyModule();
FModule& ShiftModule();
FModule& StaffModule();
FModule& StormModule();
FModule& ErrandModule();
FModule& PhotoModule();
FModule& PartyModule();
FModule& GuideModule();
FModule& PageModule();
FModule& RegularModule();
FModule& FilmModule();
FModule& InsideModule();
FModule& NationModule();
FModule& TreasuryModule();FModule& EconomyModule();
FModule& ServiceModule();
FModule& TradeModule();
FModule& TransitModule();
FModule& AviationModule();
FModule& PoliticsModule();
FModule& AbroadModule();
FModule& SeaModule();
FModule& AlarmModule();
FModule& PressModule();
FModule& AffairModule();
FModule& WorldModule();
FModule& TeamModule();
FModule& StampModule();

const TArray<FModule*>& Modules()
{
    static const TArray<FModule*> List={
        &FestivalModule(),&TownModule(),&VisitorModule(),&ShopModule(),&SupplyModule(),&StaffModule(),&StormModule(),&PhotoModule(),&GuideModule(),&InsideModule(),&TransitModule(),&AviationModule(),&TradeModule(),&PoliticsModule(),&AbroadModule(),&SeaModule(),&AlarmModule(),&ServiceModule(),&TreasuryModule(),&EconomyModule(),&NationModule(),&CompanyModule(),&WorldModule(),&AffairModule(),&TeamModule(),&StampModule(),&PressModule(),&GroupModule(),&PageModule(),&FilmModule()};
    return List;
}
FModule* ModuleById(const FString& Id)
{
    for(auto* Module:Modules())if(Id==Module->Id())return Module;
    return nullptr;
}
int ModuleIndex(const FModule* Module)
{
    return Modules().IndexOfByKey(Module);
}
void OfferThing(const FModule& Module,int Thing,FVector2D At,FVector2D Where,FActionTile& Best,double& BestDistance)
{
    const double Distance=FVector2D::Distance(At,Where);
    if(Distance>=BestDistance)return;
    BestDistance=Distance;
    Best=FActionTile();Best.P=Cell(At);Best.Module=ModuleIndex(&Module);Best.Thing=Thing;
}
double FSim::Bonus(EBonus Kind,int A,int Island)const
{
    double Total=0;
    for(const auto* Module:Modules())Total+=Module->Bonus(*this,Kind,A,Island<0?S.Local:Island);
    return Total;
}
int FSim::BagRoom()const{return S.StockMax()+int(Bonus(EBonus::BagRoom));}
void FSim::Emit(EHappen Kind,int A,int B,int Id,FIntPoint At,int Island)
{
    FTideEvent E;
    E.Kind=Kind;E.A=A;E.B=B;E.Id=Id;E.At=At;E.Island=Island<0?S.Local:Island;
    E.Day=S.Day;E.Minute=S.Minute;E.Serial=++EventSerial;
    Recent.Add(E);
    if(Recent.Num()>96)Recent.RemoveAt(0,Recent.Num()-96,EAllowShrinking::No);
    // Reactions may emit follow-up events, but a loop between modules must not hang the day.
    if(EmitDepth>=4)return;
    ++EmitDepth;
    for(auto* Module:Modules())Module->React(*this,E);
    --EmitDepth;
}
}
