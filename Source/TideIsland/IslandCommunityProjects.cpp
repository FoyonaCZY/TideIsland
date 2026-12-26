#include "IslandSim.h"

namespace Tide
{
static const FCommunityProjectDefinition CommunityProjects[]={
    {0,0,0,TEXT("候船大厅"),TEXT(""),TEXT("潮汐岛乘船 −10 分钟"),6,ECommunityUse::GuestNights,{
        {TEXT("屋顶"),TEXT(""),500,Timber,12,Rock,8,6,2,Pier,1,-1},
        {TEXT("座椅"),TEXT(""),1100,Cloth,6,Chair,2,12,3,Cafe,2,-1},
        {TEXT("电子屏"),TEXT(""),1800,Timber,20,Cloth,10,18,4,Station,3,-1}
    }},
    {1,0,2,TEXT("社区活动中心"),TEXT(""),TEXT("潮汐岛供水 +6"),5,ECommunityUse::SharedMeals,{
        {TEXT("地面"),TEXT(""),500,Rock,12,Carrot,8,6,2,Park,4,-1},
        {TEXT("长桌"),TEXT(""),1100,Chair,3,Bread,12,12,3,School,6,-1},
        {TEXT("直饮水"),TEXT(""),1800,Rock,24,Cloth,10,18,4,Clinic,8,-1}
    }},
    {2,1,0,TEXT("共享厨房"),TEXT(""),TEXT("橘子岛运输 −1 小时"),6,ECommunityUse::FactoryDelivery,{
        {TEXT("屋顶"),TEXT(""),500,Timber,12,Grain,16,6,2,Mill,2,Flour},
        {TEXT("烤箱"),TEXT(""),1100,Rock,16,Flour,12,12,3,Bakery,4,Bread},
        {TEXT("桌椅"),TEXT(""),1800,Chair,4,Cheese,10,18,4,Kitchen,2,Stew}
    }},
    {3,1,1,TEXT("智能灌溉"),TEXT(""),TEXT("橘子岛高温天收获 +25%"),5,ECommunityUse::Ecology,{
        {TEXT("水渠"),TEXT(""),500,Rock,16,Cloth,4,6,2,Well,85,-1},
        {TEXT("植树"),TEXT(""),1100,Timber,18,Cotton,16,12,3,Grove,90,-1},
        {TEXT("控制箱"),TEXT(""),1800,Rock,24,Cloth,12,18,4,Wind,90,-1}
    }},
    {4,2,0,TEXT("冷链仓"),TEXT(""),TEXT("螃蟹岛运费 −20%，库容 +40"),8,ECommunityUse::SeaArrival,{
        {TEXT("货架"),TEXT(""),500,Timber,16,Rock,12,6,2,Station,5,-1},
        {TEXT("冷库"),TEXT(""),1100,Cloth,8,Bread,12,12,3,Warehouse,8,-1},
        {TEXT("餐饮"),TEXT(""),1800,Timber,24,Preserve,10,18,4,Beacon,12,-1}
    }},
    {5,2,2,TEXT("海岸木栈道"),TEXT(""),TEXT("螃蟹岛赶海体力 −2，退潮 +60 分钟"),6,ECommunityUse::CoastalCare,{
        {TEXT("规划"),TEXT(""),500,Timber,16,Rock,8,6,2,Beach,2,-1},
        {TEXT("垃圾桶"),TEXT(""),1100,Timber,18,Cloth,8,12,3,Recycle,4,-1},
        {TEXT("座椅"),TEXT(""),1800,Chair,4,Honey,12,18,4,Grove,6,-1}
    }}
};

const FCommunityProjectDefinition* CommunityProjectDefinition(int Id)
{
    return Id>=0&&Id<CommunityProjectCount?&CommunityProjects[Id]:nullptr;
}
const FCommunityPhaseDefinition* CommunityProjectPhase(const FTICommunityProject& Project)
{
    const auto* Definition=CommunityProjectDefinition(Project.Id);
    return Definition&&Project.Stage>=0&&Project.Stage<3?&Definition->Phases[Project.Stage]:nullptr;
}
bool FSim::HasCommunityProject(int Id)const
{
    const auto* Definition=CommunityProjectDefinition(Id);
    return Definition&&S.CommunityProjects.IsValidIndex(Id)&&S.CommunityProjects[Id].Stage==3&&S.Lands.IsValidIndex(Definition->Island)&&S.Lands[Definition->Island].Owned;
}
int FSim::CommunityStorage(int Island)const{return Island==2&&HasCommunityProject(4)?40:0;}
void FSim::RefreshCommunityEffects()
{
    for(auto& Land:S.Lands)Land.ProjectStorageBonus=CommunityStorage(Land.Id);
}
int FSim::PassengerTripMinutes(int Source)const{return Source==0&&HasCommunityProject(0)?20:TripMinutes;}

bool FSim::CommunityProjectSite(int Id,FIntPoint& OutCell)const
{
    const auto* Definition=CommunityProjectDefinition(Id);
    if(!Definition||!S.Lands.IsValidIndex(Definition->Island)||!S.Lands[Definition->Island].Owned)return false;
    const auto* Node=S.Lands[Definition->Island].Nodes.FindByPredicate([&](const auto& Entry){return Entry.Kind==Vista&&Entry.Variant==Definition->VistaVariant;});
    if(!Node)return false;
    OutCell=Node->Cell;return true;
}

ECommunityProjectState FSim::CommunityProjectState(int Id)const
{
    const auto* Definition=CommunityProjectDefinition(Id);
    if(!Definition||!S.CommunityProjects.IsValidIndex(Id))return ECommunityProjectState::Locked;
    const auto& Project=S.CommunityProjects[Id];
    if(Project.Stage==3)return ECommunityProjectState::Complete;
    FIntPoint Site;
    if(S.Chapter<OpeningCount||!CommunityProjectSite(Id,Site))return ECommunityProjectState::Locked;
    const auto* Node=S.Lands[Definition->Island].Node(Site);
    if(!Node||!Node->Found)return ECommunityProjectState::Locked;
    if(!Project.Funded)return ECommunityProjectState::Supplies;
    return Project.HoursRemaining>0?ECommunityProjectState::Building:ECommunityProjectState::InUse;
}

static FString CommunityUseText(const FCommunityProjectDefinition& Definition,const FCommunityPhaseDefinition& Phase)
{
    const FString Facility=FString(Plans[Phase.Facility].Label)+TEXT("营业");
    switch(Definition.Use)
    {
    case ECommunityUse::GuestNights:return FString::Printf(TEXT("过夜游客 %d   心情 65   环境 75   %s"),Phase.MinimumUse,*Facility);
    case ECommunityUse::SharedMeals:return FString::Printf(TEXT("国民用餐 %d   心情 65   环境 80   %s"),Phase.MinimumUse,*Facility);
    case ECommunityUse::FactoryDelivery:return FString::Printf(TEXT("%s入库 %d   环境 70   %s"),Goods[Phase.UseItem].Label,Phase.MinimumUse,*Facility);
    case ECommunityUse::Ecology:return FString::Printf(TEXT("环境 %d   心情 65   %s"),Phase.MinimumUse,*Facility);
    case ECommunityUse::SeaArrival:return FString::Printf(TEXT("船运到货 %d   环境 75   %s"),Phase.MinimumUse,*Facility);
    case ECommunityUse::CoastalCare:return FString::Printf(TEXT("游客 %d   环境 90   垃圾 10 以下   %s"),Phase.MinimumUse,*Facility);
    default:return {};
    }
}

FString FSim::CommunityProjectRequirement(int Id)const
{
    const auto* Definition=CommunityProjectDefinition(Id);
    if(!Definition||!S.CommunityProjects.IsValidIndex(Id))return TEXT("项目不存在");
    const auto& Project=S.CommunityProjects[Id];
    if(Project.Stage==3)return FString::Printf(TEXT("%s"),Definition->Effect);
    TArray<FString> Lines;
    if(S.Chapter<OpeningCount)Lines.Add(TEXT("目标 8 解锁"));
    FIntPoint Site;
    if(!CommunityProjectSite(Id,Site))Lines.Add(FString::Printf(TEXT("需开发%s"),Isle[Definition->Island]));
    else if(const auto* Node=S.Lands[Definition->Island].Node(Site);!Node||!Node->Found)
        Lines.Add(FString(TEXT("需先勘察地点")));
    const auto& Phase=Definition->Phases[Project.Stage];
    if(!Project.Funded&&S.Lands.IsValidIndex(Definition->Island)&&S.Lands[Definition->Island].Owned)
    {
        const auto& Land=S.Lands[Definition->Island];
        for(const auto Pair:{TPair<int,int>(Phase.ItemA,Phase.QuantityA),TPair<int,int>(Phase.ItemB,Phase.QuantityB)})
        {
            const int Available=FMath::Max(0,Land.Stocks[Pair.Key]-Land.Reserve[Pair.Key]);
            if(Available<Pair.Value)Lines.Add(FString::Printf(TEXT("%s仓库缺%s ×%d"),Isle[Definition->Island],Goods[Pair.Key].Label,Pair.Value-Available));
        }
        if(S.Wallet<Phase.Cash)Lines.Add(FString::Printf(TEXT("还差 %s"),*Tide::Yuan(Phase.Cash-S.Wallet)));
        if(S.Insolvent)Lines.Add(TEXT("资金不足"));
    }
    if(Project.Funded&&Project.HoursRemaining>0)Lines.Add(FString::Printf(TEXT("剩余 %d 小时"),Project.HoursRemaining));
    Lines.Add(CommunityUseText(*Definition,Phase));
    return FString::Join(Lines,TEXT("\n"));
}

FString FSim::CommunityProjectProgressText(int Id)const
{
    if(!S.CommunityProjects.IsValidIndex(Id))return {};
    const auto& Project=S.CommunityProjects[Id];
    if(Project.Stage==3)return TEXT("已完成");
    const auto* Phase=CommunityProjectPhase(Project);if(!Phase)return {};
    if(!Project.Funded)return FString::Printf(TEXT("第 %d 步  筹备中"),Project.Stage+1);
    if(Project.HoursRemaining>0)return FString::Printf(TEXT("第 %d 步  剩余 %d 小时"),Project.Stage+1,Project.HoursRemaining);
    return FString::Printf(TEXT("第 %d 步  试运行 %d / %d 天"),Project.Stage+1,Project.QualifiedDays,Phase->Days);
}

bool FSim::CanFundCommunityProject(int Id)const
{
    if(CommunityProjectState(Id)!=ECommunityProjectState::Supplies||S.Insolvent)return false;
    const auto* Definition=CommunityProjectDefinition(Id);const auto& Phase=Definition->Phases[S.CommunityProjects[Id].Stage];
    const auto& Land=S.Lands[Definition->Island];
    return S.Wallet>=Phase.Cash&&Land.Stocks[Phase.ItemA]-Land.Reserve[Phase.ItemA]>=Phase.QuantityA&&Land.Stocks[Phase.ItemB]-Land.Reserve[Phase.ItemB]>=Phase.QuantityB;
}

bool FSim::FundCommunityProject(int Id)
{
    if(!CanFundCommunityProject(Id))return Fail(CommunityProjectRequirement(Id));
    const auto* Definition=CommunityProjectDefinition(Id);auto& Project=S.CommunityProjects[Id];const auto& Phase=Definition->Phases[Project.Stage];
    auto& Land=S.Lands[Definition->Island];
    Land.Stocks[Phase.ItemA]-=Phase.QuantityA;Land.Stocks[Phase.ItemB]-=Phase.QuantityB;
    Change(Construction,-Phase.Cash);
    Project.Funded=true;Project.HoursRemaining=Phase.Hours;Project.QualifiedDays=0;Project.UseToday=0;Project.LastDay=0;
    Log(FString::Printf(TEXT("%s开工  %s"),Definition->Title,Phase.Title),true);
    Report(FString::Printf(TEXT("%s  %d 小时后完工"),Definition->Title,Phase.Hours));
    ++Revision;++SceneRevision;return true;
}

int FSim::AdvanceCommunityWorks(FTILand& Land,int CrewBudget)
{
    if(CrewBudget<=0)return 0;
    for(auto& Project:S.CommunityProjects)
    {
        const auto* Definition=CommunityProjectDefinition(Project.Id);
        if(!Definition||Definition->Island!=Land.Id||!Project.Funded||Project.HoursRemaining<=0)continue;
        const int Used=FMath::Min(CrewBudget,Project.HoursRemaining);
        Project.HoursRemaining-=Used;++Revision;
        if(!Project.HoursRemaining)
        {
            Log(FString::Printf(TEXT("%s开始试运行"),Definition->Title),true);
            if(S.Local==Land.Id)Report(FString(Definition->Title)+TEXT("开始试运行"));
            ++SceneRevision;
        }
        return Used;
    }
    return 0;
}

void FSim::RecordCommunityUse(ECommunityUse Use,int Island,int Quantity,int Item)
{
    if(Quantity<=0)return;
    for(auto& Project:S.CommunityProjects)
    {
        const auto* Definition=CommunityProjectDefinition(Project.Id);const auto* Phase=CommunityProjectPhase(Project);
        if(!Definition||!Phase||Definition->Island!=Island||Definition->Use!=Use||!Project.Funded||Project.HoursRemaining||Project.LastDay==S.Day)continue;
        if(Phase->UseItem>=0&&Phase->UseItem!=Item)continue;
        Project.UseToday=static_cast<int>(FMath::Min<int64>(1000000,int64(Project.UseToday)+Quantity));
    }
}

void FSim::SettleCommunityProjects()
{
    for(auto& Project:S.CommunityProjects)
    {
        const auto* Definition=CommunityProjectDefinition(Project.Id);const auto* Phase=CommunityProjectPhase(Project);
        if(!Definition||!Phase||!Project.Funded||Project.HoursRemaining||Project.LastDay==S.Day)continue;
        auto& Land=S.Lands[Definition->Island];
        const bool Supplied=Land.Thirst==0&&Land.Demand<=Land.Power;
        const bool Staffed=Land.Places.ContainsByPredicate([&](const auto& Place){return Place.Kind==Phase->Facility&&Place.Ready()&&(Place.Jobs>0||Plans[Place.Kind].Jobs==0);});
        bool Quality=false;
        switch(Definition->Use)
        {
        case ECommunityUse::GuestNights:Quality=Project.UseToday>=Phase->MinimumUse&&Land.Happy()>=65&&Land.Clean>=75;break;
        case ECommunityUse::SharedMeals:Quality=Project.UseToday>=Phase->MinimumUse&&Land.Happy()>=65&&Land.Clean>=80;break;
        case ECommunityUse::FactoryDelivery:Quality=Project.UseToday>=Phase->MinimumUse&&Land.Clean>=70;break;
        case ECommunityUse::Ecology:Quality=Land.Clean>=Phase->MinimumUse&&Land.Happy()>=65;break;
        case ECommunityUse::SeaArrival:Quality=Project.UseToday>=Phase->MinimumUse&&Land.Clean>=75;break;
        case ECommunityUse::CoastalCare:Quality=Land.Visitors>=Phase->MinimumUse&&Land.Clean>=90&&Land.Waste<=10;break;
        default:break;
        }
        Project.LastDay=S.Day;Project.UseToday=0;
        if(Quality&&Supplied&&Staffed)++Project.QualifiedDays;
        if(Project.QualifiedDays<Phase->Days)continue;
        Emit(EHappen::CommunityDone,Project.Id,Project.Stage+1);
        ++Project.Stage;Project.Funded=false;Project.HoursRemaining=0;Project.QualifiedDays=0;
        RefreshCommunityEffects();Utilities(Land);
        Log(FString::Printf(TEXT("%s  %d / 3 完成"),Definition->Title,Project.Stage),true);
        if(S.Local==Land.Id)Report(FString(Definition->Title)+(Project.Stage==3?TEXT("已完成"):TEXT("本阶段完成")));
        Award(25,1);++Revision;++SceneRevision;
    }
}
}
