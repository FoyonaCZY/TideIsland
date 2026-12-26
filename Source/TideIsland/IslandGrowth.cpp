#include "IslandSim.h"
#include "IslandHomes.h"
#include "IslandOutlook.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandStaff.h"
#include "IslandTreasury.h"
#include "IslandEconomics.h"

namespace Tide
{
static int OpenPosts(const FTILand& L){int N=0;for(const auto& B:L.Places)N+=FMath::Max(0,B.JobSlots()-B.Jobs);return N;}
// People get off with their suitcases and walk to the homes that are waiting for them.
int Settle(FSim& G,FTILand& L,int Count)
{
    auto& S=G.S;int Came=0;const FVector2D Pierhead=Pt(L.Dock);
    for(int I=0;I<L.Places.Num()&&Came<Count;++I)
    {
        const int House=L.Places[I].Id;if(!IsHome(L.Places[I].Kind)||!L.Places[I].Ready()||OwnHome(L,L.Places[I]))continue;
        int Beds=L.Places[I].Capacity()-L.Occupants(House)-L.FamilyReservations(House),Head=0;
        while(Beds-->0&&Came<Count&&L.People.Num()<MostPeople)
        {
            const bool Child=Head&&G.Roll(100)<28;G.AddImmigrant(L,House,Child?2+G.Roll(14):-1,Child?Head:0);auto& New=L.People.Last();if(!Child)Head=New.Id;
            New.Position=Pierhead+FVector2D((Came%3-1)*.35,(Came/3)*.4);New.Path.Reset();
            G.Emit(EHappen::MovedIn,-1,New.Age,New.Id,L.Dock,L.Id);++Came;
        }
    }
    if(Came){G.Assign(L);G.Schedule(L);++G.Revision;}
    return Came;
}
void FSim::Development(FTILand& L)
{
    const bool HouseholdsMoved=SettleHouseholds(L);
    if(HouseholdsMoved){Assign(L);Schedule(L);}
    // Rubbish and dirty water, measured in people. What the services cannot take piles up and drifts into the lagoon.
    int Smoke=0;const auto Dirt=RubbishToday(*this,L);
    for(const auto& B:L.Places)if(B.Ready())
    {
        Smoke+=B.Kind==Cannery||B.Kind==FishCannery?2:B.Kind==Workshop?1:B.Kind==CementWorks||B.Kind==Phosphate?6:B.Kind==Diesel?4:B.Kind==SugarMill?1:0;
    }
    L.Waste=FMath::Clamp(L.Waste+Dirt.Piles()-(L.Policy==Green?3:0),0,100);
    L.Clean=FMath::Clamp(98-L.Waste+FMath::Min(16,L.Total(Grove)*3+L.Total(Park)+L.Total(Mangrove))-Smoke,0,100);
    L.Peak=FMath::Max(L.Peak,L.People.Num());
    // People come for a home and a job. Word gets around when life here is good, and when it is not.
    const int Room=L.ImmigrantVacancy(),Open=OpenPosts(L);int Idle=0;for(const auto& R:L.People)Idle+=R.Adult()&&!R.Work&&!R.Sick;
    if(L.Happy()>50&&L.Clean>30&&L.Thirst<10&&L.People.Num()<MostPeople&&S.Day>=L.NextMigrant&&Room>0&&!LawOn(*this,LawClosed))
    {
        const double Pull=(1.2+Room*.10+FMath::Max(0,Open-Idle)*.35-FMath::Max(0,Idle-Open)*.07)*FMath::Clamp(.4+(L.Happy()-50)*.03,.3,1.6);
        int Count=FMath::Clamp(int(Pull)+int(Roll(1000)<int((Pull-int(Pull))*1000)),0,FMath::Min(14,Room));
        L.NextMigrant=S.Day+1;
        for(auto& B:L.Places)if(IsHome(B.Kind)&&!OwnHome(L,B)&&Count>0)
        {
            int Beds=B.Capacity()-L.Occupants(B.Id)-L.FamilyReservations(B.Id);int Head=0;
            while(Beds-->0&&Count>0&&L.People.Num()<MostPeople)
            {
                const bool Child=Head&&Roll(100)<28;AddImmigrant(L,B.Id,Child?2+Roll(14):-1,Child?Head:0);auto& New=L.People.Last();if(!Child)Head=New.Id;
                if(LawOn(*this,LawSkilled)&&!Child)New.Learning=Roll(100)<70?1:2;
                Emit(EHappen::MovedIn,-1,New.Age,New.Id,B.Cell,L.Id);--Count;
            }
        }
    }
    Enterprise(*this,L);
}
// ---- who owns what
int FSim::PrivatePrice(const FTIPlace& B)const{return FMath::RoundToInt32(Plans[B.Kind].Cost*(1.+.5*(B.Level-1))*(B.Owner==Vacant?.35:B.Private()?1.25:.85));}
bool Business(const FTIPlace& B){return Leasable(B.Kind)&&!IsHome(B.Kind);}
bool FSim::Privatise(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);if(!B||B->Private()||!Leasable(B->Kind)||!B->Ready())return Fail(TEXT("无法出售"));
    const int Pay=PrivatePrice(*B);Found(*this,L,*B,-1,30,FMath::Min(Pay/2,LendRoom(*this)));Change(Construction,Pay);Sway(*this,Merchants,3);Sway(*this,Workers,-2);
    Assign(L);++Revision;Report(FString::Printf(TEXT("%s已出售  +%s"),Plans[B->Kind].Label,*Yuan(Pay)));return true;
}
bool FSim::Nationalise(int Id)
{
    auto& L=Here();auto* B=L.ById(Id);if(!B||!B->Private())return Fail(TEXT("无法收购"));
    const int Pay=PrivatePrice(*B);if(!CanPay(Pay))return false;
    if(auto* R=L.Person(B->Owner)){R->Balance+=Pay;R->Business=0;}
    for(auto& R:L.People)if(R.Home==Id)R.Owner=false;
    S.Economy.Firms.RemoveAll([Id](const auto& F){return F.Place==Id;});B->Owner=0;B->Online=true;Change(Construction,-Pay);Sway(*this,Merchants,-6);Sway(*this,Workers,2);
    Assign(L);++Revision;Report(FString::Printf(TEXT("%s收归国有  −%s"),Plans[B->Kind].Label,*Yuan(Pay)));return true;
}
bool FSim::SetBudgetOf(int Id,int Step)
{
    auto& L=Here();auto* B=L.ById(Id);if(!B||B->Private()||Plans[B->Kind].Jobs==0)return Fail(TEXT("无法调整"));
    B->Budget=FMath::Clamp(Step,0,2);for(auto& R:L.People)if(R.Work==Id)R.Wage=PayOf(L,R);
    ++Revision;return true;
}
}
