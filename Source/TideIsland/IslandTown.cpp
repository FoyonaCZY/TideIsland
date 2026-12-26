#include "IslandTown.h"
#include "HarborBuild.h"
#include "IslandModules.h"
#include "IslandSim.h"

namespace Tide
{
const FCombo Combos[CountCombos]={
    {TEXT("下午茶街"),TEXT("咖啡馆、面包店、花坛"),TEXT("客流 +")},
    {TEXT("夜宵街"),TEXT("海鲜大排档、烧烤摊、路灯"),TEXT("夜间客流 +")},
    {TEXT("沙滩街"),TEXT("海滨浴场、冲浪店、奶茶店"),TEXT("客流 +")},
    {TEXT("亲子区"),TEXT("海洋馆、口袋公园、公共厕所"),TEXT("家庭满意度 +")},
    {TEXT("静谧区"),TEXT("住宿、公园、防风林，无噪音"),TEXT("住宿满意度 +")},
    {TEXT("产地直供"),TEXT("渔船码头、海鲜大排档"),TEXT("大排档满意度 +")},
    {TEXT("生活圈"),TEXT("公寓楼、便利店、学校或诊所"),TEXT("周边心情 +")},
    {TEXT("打卡路线"),TEXT("任意三种景点"),TEXT("每日人气 +")}
};
static bool In(int Kind,std::initializer_list<int> Kinds){for(int K:Kinds)if(K==Kind)return true;return false;}
bool Noisy(int Kind){return In(Kind,{Mill,Wind,Barbecue,Kitchen,Recycle,Workshop,Cannery,Cinema});}
// Every group has to be found within reach of the centre. Under construction does not count.
static bool Around(const FTILand& L,FIntPoint At,int Reach,std::initializer_list<int> Kinds,int Extra,FIntPoint ExtraAt)
{
    if(In(Extra,Kinds)&&Range(ExtraAt,At)<=Reach)return true;
    for(const auto& B:L.Places)if(B.Ready()&&In(B.Kind,Kinds)&&Range(B.Cell,At)<=Reach)return true;
    return false;
}
static bool Holds(const FTILand& L,int Combo,FIntPoint At,int Extra,FIntPoint ExtraAt)
{
    auto Has=[&](int Reach,std::initializer_list<int> Kinds){return Around(L,At,Reach,Kinds,Extra,ExtraAt);};
    switch(Combo)
    {
    case TeaStreet:return Has(5,{Cafe})&&Has(5,{Bakery})&&Has(5,{Garden});
    case NightStreet:return Has(5,{Kitchen})&&Has(5,{Barbecue})&&Has(5,{Lamp});
    case BeachSet:return Has(5,{Beach})&&Has(5,{SurfShop})&&Has(5,{JuiceBar});
    case KidsCorner:return Has(5,{Museum})&&Has(5,{Park})&&Has(5,{Toilet});
    case QuietCorner:
        if(!Has(1,{Inn,Camp,Hotel})||!Has(4,{Park})||!Has(4,{Grove}))return false;
        for(const auto& B:L.Places)if(Noisy(B.Kind)&&Range(B.Cell,At)<=4)return false;
        return !(Noisy(Extra)&&Range(ExtraAt,At)<=4);
    case FreshCatch:return Has(8,{Fishery})&&Has(0,{Kitchen});
    case LifeCircle:return Has(5,{Apt,Home})&&Has(5,{Market})&&Has(5,{School,Clinic});
    case PhotoRoute:return int(Has(6,{PhotoSign}))+int(Has(6,{Duck}))+int(Has(6,{Fountain}))+int(Has(6,{Beacon}))+int(Has(6,{Pier}))>=3;
    default:return false;
    }
}
static int Members(int Combo,int Kind)
{
    switch(Combo)
    {
    case TeaStreet:return In(Kind,{Cafe,Bakery,Garden});
    case NightStreet:return In(Kind,{Kitchen,Barbecue,Lamp});
    case BeachSet:return In(Kind,{Beach,SurfShop,JuiceBar});
    case KidsCorner:return In(Kind,{Museum,Park,Toilet});
    case QuietCorner:return In(Kind,{Inn,Camp,Hotel});
    case FreshCatch:return In(Kind,{Kitchen});
    case LifeCircle:return In(Kind,{Apt,Home,Market,School,Clinic});
    case PhotoRoute:return In(Kind,{PhotoSign,Duck,Fountain,Beacon,Pier});
    default:return 0;
    }
}
int CombosAt(const FTILand& L,int Kind,FIntPoint At)
{
    int Mask=0;
    for(int Combo=0;Combo<CountCombos;++Combo)
    {
        if(Members(Combo,Kind)){if(Holds(L,Combo,At,Kind,At))Mask|=1<<Combo;continue;}
        // Trees and a park can complete a quiet corner for somebody else.
        if(Combo==QuietCorner&&In(Kind,{Park,Grove}))for(const auto& B:L.Places)
            if(In(B.Kind,{Inn,Camp,Hotel})&&B.Ready()&&!(B.Combo&1<<Combo)&&Range(B.Cell,At)<=4&&Holds(L,Combo,B.Cell,Kind,At)){Mask|=1<<Combo;break;}
        if(Combo==FreshCatch&&Kind==Fishery)for(const auto& B:L.Places)
            if(B.Kind==Kitchen&&B.Ready()&&!(B.Combo&1<<Combo)&&Range(B.Cell,At)<=8){Mask|=1<<Combo;break;}
    }
    return Mask;
}
// One list of alternatives per thing a combo needs.
static TArray<TArray<int>> Parts(int Combo)
{
    switch(Combo)
    {
    case TeaStreet:return {{Cafe},{Bakery},{Garden}};
    case NightStreet:return {{Kitchen},{Barbecue},{Lamp}};
    case BeachSet:return {{Beach},{SurfShop},{JuiceBar}};
    case KidsCorner:return {{Museum},{Park},{Toilet}};
    case QuietCorner:return {{Inn,Camp,Hotel},{Park},{Grove}};
    case FreshCatch:return {{Fishery},{Kitchen}};
    case LifeCircle:return {{Apt,Home},{Market},{School,Clinic}};
    default:return {};
    }
}
int ComboLacks(const FTILand& L,int Combo,int Kind,FIntPoint At,TArray<int>& Kinds)
{
    Kinds.Reset();
    const auto Needs=Parts(Combo);bool Part=false;
    for(const auto& Need:Needs)Part|=Need.Contains(Kind);
    if(!Part)return -1;
    const int Reach=Combo==FreshCatch?8:Combo==QuietCorner?4:5;
    for(const auto& Need:Needs)
    {
        bool Found=Need.Contains(Kind);
        for(const auto& B:L.Places)if(Found)break;else Found=B.Hours==0&&Need.Contains(B.Kind)&&Range(B.Cell,At)<=Reach;
        if(!Found)Kinds.Add(Need[0]);
    }
    return Kinds.Num();
}
TArray<int> Disturbed(const FTILand& L,int Kind,FIntPoint At)
{
    TArray<int> Out;
    const bool Loud=Noisy(Kind),Quiet=In(Kind,{Inn,Camp,Hotel,Home,Apt});
    if(Loud||Quiet)for(const auto& B:L.Places)
        if(Range(B.Cell,At)<=4&&B.Cell!=At&&((Loud&&In(B.Kind,{Inn,Camp,Hotel}))||(Quiet&&Noisy(B.Kind)&&In(Kind,{Inn,Camp,Hotel}))))Out.Add(B.Id);
    return Out;
}
int Footfall(const FSim& G,const FTILand& L,FIntPoint At)
{
    if(!FMap::Inside(At))return 0;
    const int Id=FMap::Id(At),Usual=L.Traffic.IsValidIndex(Id)?(L.Traffic[Id]+5)/10:0,Now=L.Steps.IsValidIndex(Id)?L.Steps[Id]:0;
    // Early in the day yesterday says more, late in the day today does.
    const double Gone=FMath::Clamp((G.S.Minute-9*60)/600.,0.,1.);
    return FMath::Max(Now,FMath::RoundToInt(FMath::Lerp(double(Usual),FMath::Max(double(Now),Usual*(1.-Gone)+Now),Gone)));
}
int Passers(const FSim& G,const FTILand& L,FIntPoint At)
{
    int Most=Footfall(G,L,At);
    for(const auto& Step:Cardinal)Most=FMath::Max(Most,Footfall(G,L,At+Step));
    return Most;
}
int CombosIn(const FTILand& L){int Mask=0;for(const auto& B:L.Places)Mask|=B.Combo;return Mask;}
struct FTownModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Town");}
    static void Survey(FSim& G,FTILand& L,bool Quiet)
    {
        const int Before=CombosIn(L);
        for(auto& B:L.Places)
        {
            B.Combo=0;if(!B.Ready())continue;
            for(int Combo=0;Combo<CountCombos;++Combo)if(Members(Combo,B.Kind)&&Holds(L,Combo,B.Cell,-1,B.Cell))B.Combo|=1<<Combo;
        }
        const int Fresh=CombosIn(L)&~Before;
        if(Quiet||!Fresh)return;
        for(int Combo=0;Combo<CountCombos;++Combo)if(Fresh&1<<Combo)
        {
            G.Log(FString::Printf(TEXT("形成%s  %s"),Combos[Combo].Name,Combos[Combo].Gain),true);
            if(!(G.S.Town.Known&1<<Combo)){G.S.Town.Known|=1<<Combo;G.Award(20,2);}
            G.Emit(EHappen::ComboMade,Combo,0,0,L.Dock,L.Id);
        }
    }
    void Begin(FSim& G)override{for(auto& L:G.S.Lands)if(L.Owned)Survey(G,L,true);}
    void React(FSim& G,const FTideEvent& E)override
    {
        if((E.Kind==EHappen::BuildDone||E.Kind==EHappen::Demolished||E.Kind==EHappen::Upgraded)&&G.S.Lands.IsValidIndex(E.Island)&&G.S.Lands[E.Island].Owned)Survey(G,G.S.Lands[E.Island],false);
    }
    void Evening(FSim& G)override
    {
        // A slow average, so one rainy day does not empty the picture.
        for(auto& L:G.S.Lands)if(L.Owned&&L.Steps.Num()==FMap::Size)
        {
            const bool First=L.Traffic.Num()!=FMap::Size;L.Traffic.SetNumZeroed(FMap::Size);
            for(int I=0;I<FMap::Size;++I){L.Traffic[I]=First?L.Steps[I]*10:(L.Traffic[I]*3+L.Steps[I]*20+2)/5;L.Steps[I]=0;}
        }
    }
    void Morning(FSim& G)override
    {
        for(auto& L:G.S.Lands)if(L.Owned)
        {
            Survey(G,L,false);
            if(L.Id==0&&(CombosIn(L)&1<<PhotoRoute)&&G.Roll(100)<60)G.Award(0,1);
        }
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::BuildCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::BuildPages(UI,Page);}
    double Bonus(const FSim& G,EBonus Kind,int,int Island)const override
    {
        if(!G.S.Lands.IsValidIndex(Island))return 0;
        if(Kind==EBonus::MoodGoal)return CombosIn(G.S.Lands[Island])&1<<LifeCircle?3.:0.;
        if(Kind==EBonus::VisitorPull){int Mask=CombosIn(G.S.Lands[Island]);double Pull=0;for(;Mask;Mask&=Mask-1)Pull+=1.5;return Pull;}
        return 0;
    }
};
FModule& TownModule()
{
    static FTownModule Module;
    return Module;
}
}
