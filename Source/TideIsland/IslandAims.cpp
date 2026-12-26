#include "IslandAims.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTransit.h"

namespace Tide
{
TArray<FAim> AimsOf(const FSim& G,int Goal)
{
    const auto& S=G.S;const int People=S.Population(),Rank=S.Company.Rank;
    auto Supply=[&](int Service){return FAim{AimSupply,FMath::Min(100,FMath::FloorToInt32(Covered(G,Service)*100.)),Service==ServPower||Service==ServWater?100:80,Service};};
    switch(Goal)
    {
    case 0:return {{AimPeople,People,30},Supply(ServPower),Supply(ServWater)};
    case 1:return {{AimDollars,S.Trade.Earned,500}};
    case 2:return {{AimVisitors,S.TotalVisitors,50}};
    // What people get counts, not which building it comes from
    case 3:return {Supply(ServSchool),Supply(ServHealth),Supply(ServSafety)};
    case 4:return {{AimTransit,TransitIncome(G),25}};
    case 5:return {{AimRoutes,S.Aviation.Routes.Num(),2}};
    case 6:return {{AimPeople,People,150},{AimTerm,S.Politics.Terms,1}};
    case 7:return {{AimIslands,S.Owned(),3},{AimServices,FMath::FloorToInt32(ServiceMean(G)*10.),30}};
    case 8:return {{AimPeople,People,300},{AimRank,Rank,5}};
    case 9:return {{AimRank,Rank,1}};
    default:return {};
    }
}
}
