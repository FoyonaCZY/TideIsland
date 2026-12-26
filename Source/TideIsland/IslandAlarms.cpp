#include "IslandAlarms.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandServices.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
int CrimeGoal(const FSim& G)
{
    int Adults=0,Idle=0,Poor=0,Guests=0,Casinos=0;
    for(const auto& L:G.S.Lands)if(L.Owned){Guests+=L.Visitors;Casinos+=L.Built(Casino);for(const auto& R:L.People)if(R.Adult()){++Adults;Idle+=!R.Work;Poor+=R.Balance<30;}}
    const double Heads=FMath::Max(1,Adults),Safe=FMath::Min(1.2,Covered(G,ServSafety)*BudgetOf(G,BudgetSafety)*.01);
    const double C=6.+70.*Idle/Heads+38.*Poor/Heads+Guests*.04+Casinos*9.+(1.2-Safe)*20.;
    return FMath::Clamp(FMath::RoundToInt32(C*(LawOn(G,LawCurfew)?.5:1.)*FMath::Clamp(Heads/60.,.25,1.)),0,100);
}
bool Burning(const FSim& G,const FTIPlace& B){return G.S.Alarms.Fires.ContainsByPredicate([&](const auto& F){return F.Place==B.Id;});}
const FTIPlace* EngineFor(const FSim& G,int Island,FIntPoint At)
{
    const FTIPlace* Best=nullptr;int Near=MAX_int32;
    for(const auto& B:G.S.Lands[Island].Places)if(B.Kind==FireHouse&&B.Ready()&&B.Jobs>0)if(const int D=Range(B.Cell,At);D<Near&&D<=8+2*(B.Level-1)){Near=D;Best=&B;}
    return Best;
}
bool Spray(FSim& G)
{
    auto& Q=G.S.Alarms;if(!Q.Fever||Q.Sprayed)return false;
    if(!SpendDollars(G,DollarGoods,SprayCost))return false;
    Q.Sprayed=true;Q.Fever=FMath::Max(1,Q.Fever-4);G.Report(TEXT("已开展消杀"));++G.Revision;return true;
}
static bool CanBurn(const FTIPlace& B)
{
    switch(B.Kind){case Park:case Garden:case Court:case Fountain:case Grove:case Fence:case Lamp:case SeaWall:case Mangrove:case Landfill:case FlagPole:case Statue:case Solar:case Wind:case Well:case Pier:case PhotoSign:case Duck:case Toilet:case Field:case CaneField:case FireHouse:case Hall:case Overwater:case PearlFarm:case Airport:case CruisePier:return false;default:return !IsRoad(B.Kind)&&B.Hours==0;}
}
static void Ignite(FSim& G,FTILand& L,FTIPlace& B)
{
    FTIFire F;F.Island=L.Id;F.Place=B.Id;G.S.Alarms.Fires.Add(F);B.Status=TEXT("起火");
    G.Emit(EHappen::FireStarted,B.Kind,0,B.Id,B.Cell,L.Id);G.Log(FString(Plans[B.Kind].Label)+TEXT("发生火情"),true);++G.Revision;
}
struct FAlarmModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Alarms");}
    void Begin(FSim& G)override{auto& Q=G.S.Alarms;if(!Q.Started)Q.Started=FMath::Max(1,G.S.Day);}
    void Hour(FSim& G,int)override
    {
        auto& S=G.S;auto& Q=S.Alarms;bool Changed=false;
        for(int I=Q.Fires.Num()-1;I>=0;--I)
        {
            auto& F=Q.Fires[I];auto& L=S.Lands[F.Island];auto* B=L.ById(F.Place);if(!B){Q.Fires.RemoveAt(I);continue;}
            ++F.Hours;const bool Help=EngineFor(G,F.Island,B->Cell)!=nullptr||S.Weather==Showers;const FString Name=Plans[B->Kind].Label;const int Kind=B->Kind,Id=B->Id;const FIntPoint At=B->Cell;
            if(Help&&!F.Engine){F.Engine=true;++G.Revision;}
            if(Help&&F.Hours>=2)
            {
                // Black walls, wet carpets, nobody hurt.
                B->Repair=B->Upgrade=true;B->Hours=3+B->Level;B->Status=TEXT("维修中");G.Change(Events,-FMath::Clamp(Plans[Kind].Cost/14,4,120));Q.Fires.RemoveAt(I);Changed=true;
                G.Emit(EHappen::FireOut,Kind,1,Id,At,L.Id);G.Log(Name+TEXT("火情已扑灭"),true);continue;
            }
            if(!Help&&F.Hours>=4)
            {
                B->Hours=FMath::Max(4,Plans[Kind].Hours*2/3);B->Upgrade=false;B->Repair=false;B->Level=1;B->Status=TEXT("重建中");G.Change(Events,-Plans[Kind].Cost*2/5);++Q.Burnt;Q.Fires.RemoveAt(I);Changed=true;
                for(auto& R:L.People)if(R.Home==Id)R.Mood=FMath::Max(5,R.Mood-22);Sway(G,Workers,-3);Sway(G,Elders,-3);
                G.Emit(EHappen::FireOut,Kind,0,Id,At,L.Id);G.Log(Name+TEXT("焚毁，正在重建"),true);continue;
            }
            if(!Help&&G.Roll(100)<13)for(auto& Next:L.Places)if(Next.Id!=Id&&CanBurn(Next)&&Range(Next.Cell,At)==1&&!Burning(G,Next)){Ignite(G,L,Next);break;}
        }
        if(Changed)for(auto& L:S.Lands)if(L.Owned){G.Rebuild(L);G.Assign(L);G.Utilities(L);}
        const int H=S.Minute/60;
        // Thieves work at noon and after dark.
        if((H==13||H==20)&&S.Day>7&&G.Roll(1000)<Q.Crime*5*FMath::Min(1.3,S.Population()/90.))Theft(G);
        if(H==11||H==16||H==19)for(auto& L:S.Lands)if(L.Owned&&S.Day>9&&Q.Fires.Num()<2)
        {
            int N=0;for(const auto& B:L.Places)N+=CanBurn(B);
            if(G.Roll(100000)<N*(S.Weather==Heat?46:S.Weather==Showers?5:21)){int Pick=G.Roll(FMath::Max(1,N));for(auto& B:L.Places)if(CanBurn(B)&&Pick--==0){Ignite(G,L,B);break;}}
        }
    }
    static void Theft(FSim& G)
    {
        auto& S=G.S;auto& Q=S.Alarms;++Q.Crimes;auto& L=S.Lands[0];
        TArray<int> Shops;for(const auto& B:L.Places)if(B.Ready()&&B.Jobs>0&&Plans[B.Kind].Cost>=300)Shops.Add(B.Id);if(Shops.IsEmpty())return;
        const auto* B=L.ById(Shops[G.Roll(Shops.Num())]);const int Sum=8+G.Roll(12+S.Population()/6);const bool Got=G.Roll(100)<int(70*CoveredAt(G,L,ServSafety,B->Cell));
        if(Got){++Q.Caught;Q.Crime=FMath::Max(0,Q.Crime-3);}else {G.Change(Events,-Sum);G.Award(0,-1);}
        for(auto& R:L.People)if(R.Work==B->Id)R.Mood=FMath::Max(5,R.Mood-(Got?2:7));
        G.Emit(EHappen::CrimeDone,Got?1:0,Sum,B->Id,B->Cell,0);G.Log(FString(Plans[B->Kind].Label)+(Got?TEXT("窃贼已抓获"):TEXT("失窃  −")+Yuan(Sum)),true);
    }
    void Evening(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Alarms;Q.Crime+=(CrimeGoal(G)-Q.Crime)/4+FMath::Sign(CrimeGoal(G)-Q.Crime);
        int People=S.Population(),Dirt=0;for(const auto& L:S.Lands)if(L.Owned)Dirt=FMath::Max(Dirt,L.Waste);
        if(Q.Fever>0)
        {
            const int Per=Q.Sprayed?2:6;for(auto& L:S.Lands)if(L.Owned)for(auto& R:L.People)if(!R.Sick&&G.Roll(100)<Per){R.Sick=3+G.Roll(3);R.Mood=FMath::Max(5,R.Mood-9);++Q.FeverHit;}
            if(--Q.Fever<=0){Q.Fever=0;Sway(G,Workers,Q.FeverHit*4>People?-6:2);G.Emit(EHappen::OutbreakOver,-1,Q.FeverHit);G.Log(FString::Printf(TEXT("登革热疫情结束，累计患病 %d 人"),Q.FeverHit),true);}
        }
        else if(S.Term()>=2&&S.Day>24&&People>35&&G.Roll(1000)<4+Dirt/2)
        {
            Q.Fever=FMath::RoundToInt32(10.-5.*FMath::Min(1.,Covered(G,ServHealth)));Q.FeverHit=0;Q.Sprayed=false;
            G.Emit(EHappen::Outbreak,-1,0);G.Log(TEXT("爆发登革热疫情"),true);
        }
    }
    double Bonus(const FSim& G,EBonus Kind,int,int)const override
    {
        const auto& Q=G.S.Alarms;if(Kind==EBonus::Demand)return (Q.Fever?-.3:0.)-FMath::Max(0,Q.Crime-35)*.006;
        return 0.;
    }
    bool Valid(const FTISession& S)const override
    {
        const auto& Q=S.Alarms;if(Q.Crime<0||Q.Crime>100||Q.Fever<0||Q.Fires.Num()>64)return false;
        for(const auto& F:Q.Fires)if(!S.Lands.IsValidIndex(F.Island))return false;
        return true;
    }
};
FModule& AlarmModule(){static FAlarmModule Module;return Module;}
}
