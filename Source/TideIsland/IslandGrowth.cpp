#include "IslandSim.h"
namespace Tide
{
void FSim::Development(FTILand& L)
{
    const bool HouseholdsMoved=SettleHouseholds(L);
    if(HouseholdsMoved){Assign(L);Schedule(L);}
    int Noise=L.Total(Cannery)*3+L.Total(Workshop)*2;
    L.Waste=FMath::Clamp(L.Waste+L.People.Num()/6+L.Visitors/2+Noise-4-L.Total(Recycle)*14-(L.Policy==Green?6:0),0,100);
    L.Clean=FMath::Clamp(98-L.Waste+L.Total(Grove)*4+L.Total(Park)-Noise,0,100);
    L.Peak=FMath::Max(L.Peak,L.People.Num());
    if(L.Happy()>58&&L.Clean>39&&L.Thirst<10&&L.People.Num()<240&&S.Day>=L.NextMigrant)
    {
        int Count=FMath::Clamp(1+L.Jobs()/16,1,4);
        for(auto& B:L.Places)if(IsHome(B.Kind)&&!B.Owner&&Count>0&&B.Capacity()>L.Occupants(B.Id)+L.FamilyReservations(B.Id))
        {
            AddImmigrant(L,B.Id);
            Log(L.People.Last().Name+TEXT("搬到了")+Isle[L.Id]+TEXT("，清晨开始找工作。"),true);
            L.NextMigrant=S.Day+(L.Jobs()>L.People.Num()/2?1:2);
            --Count;
            if(L.People.Num()>=240)break;
        }
    }
    if(S.Day%2==0)
    {
        for(auto& Z:L.Zones)
        {
            if(L.At(Z.Cell)||L.Node(Z.Cell)||!Z.Kind||(L.Id==S.Local&&Cell(S.Player)==Z.Cell))continue;
            bool Connected=false;
            for(auto O:Cardinal)Connected|=Maps[L.Id].Linked(Z.Cell+O);
            if(!Connected)continue;
            int K=Z.Kind==Residential?Home:Z.Kind==District?Market:Z.Kind==Resort?Camp:Farm;
            for(auto& R:L.People)if(R.Adult()&&!R.Business&&R.Balance>Plans[K].Cost+75&&R.Mood>55)
            {
                R.Balance-=Plans[K].Cost;
                auto& B=Add(L,K,Z.Cell,Z.Style);B.Owner=R.Id;B.Hours=Plans[K].Hours;
                if(!IsHome(K))R.Business=B.Id;
                Log(R.Name+TEXT("投资了一处私人")+Plans[K].Label+TEXT("，村社获得土地税。"),true);
                Change(Lease,Plans[K].Cost/10);
                Rebuild(L);return;
            }
        }
    }
}
}


