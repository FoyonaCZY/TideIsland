#include "IslandSim.h"

namespace Tide
{
ECommissionState CommissionState(const FTICommission& Commission,int Day)
{
    if(Commission.ClaimedDay)return ECommissionState::Claimed;
    if(Commission.Progress>=Commission.Target)return ECommissionState::Ready;
    return Day>Commission.DueDay?ECommissionState::Expired:ECommissionState::Active;
}

FString CommissionTitle(const FTICommission& Commission)
{
    switch(Commission.Kind)
    {
    case ETICommissionKind::OperatingProfit:return TEXT("盈利");
    case ETICommissionKind::Ecology:return TEXT("环境");
    case ETICommissionKind::SeaLogistics:return TEXT("货运");
    case ETICommissionKind::FactoryDelivery:return TEXT("生产");
    case ETICommissionKind::SeasonalHarvest:return TEXT("收获");
    case ETICommissionKind::Hospitality:return TEXT("住宿");
    case ETICommissionKind::Friendships:return TEXT("好友");
    case ETICommissionKind::Community:return TEXT("人口");
    default:return TEXT("委托");
    }
}

FString CommissionDetail(const FTICommission& Commission)
{
    const FString Island=Commission.Island>=0&&Commission.Island<Islands?FString(Isle[Commission.Island]):FString(TEXT("全部岛屿"));
    switch(Commission.Kind)
    {
    case ETICommissionKind::OperatingProfit:
        return FString::Printf(TEXT("连续 %d 天，日利润 %s 以上"),Commission.Target,*Tide::Cash(Commission.Threshold*10));
    case ETICommissionKind::Ecology:
        return FString::Printf(TEXT("%s环境 90，水电充足，%d 天"),*Island,Commission.Target);
    case ETICommissionKind::SeaLogistics:
        return FString::Printf(TEXT("船运到%s，%d 件"),*Island,Commission.Target);
    case ETICommissionKind::FactoryDelivery:
        return FString::Printf(TEXT("%s工厂产出 %d 件"),*Island,Commission.Target);
    case ETICommissionKind::SeasonalHarvest:
        return FString::Printf(TEXT("%s收获%s ×%d"),*Island,Goods[FMath::Clamp(Commission.Item,0,5)].Label,Commission.Target);
    case ETICommissionKind::Hospitality:
        return FString::Printf(TEXT("%s过夜游客 %d 人，心情 65，环境 75"),*Island,Commission.Target);
    case ETICommissionKind::Friendships:
        return FString::Printf(TEXT("%s新增 %d 名熟人（好感 40）"),*Island,Commission.Target);
    case ETICommissionKind::Community:
        return FString::Printf(TEXT("%s连续 %d 天，国民 %d 人以上，有空房，心情 68，环境 80，水电充足，学校和诊所营业"),*Island,Commission.Target,Commission.Threshold);
    default:return TEXT("");
    }
}

FString CommissionStatusText(const FTICommission& Commission,int Day)
{
    switch(CommissionState(Commission,Day))
    {
    case ECommissionState::Ready:return TEXT("可领取");
    case ECommissionState::Claimed:return TEXT("已领取");
    case ECommissionState::Expired:return TEXT("已过期");
    default:return FString::Printf(TEXT("剩余 %d 天"),FMath::Max(0,Commission.DueDay-Day+1));
    }
}

static int FactoryCapacity(const FTILand& Land,int Machines)
{
    int Capacity=0;
    for(const auto& Place:Land.Places)
    {
        if(!Place.Ready()||!Place.Jobs||(Plans[Place.Kind].Group!=3&&Place.Kind!=Cafe))continue;
        int Batches=FMath::Min(Place.Level,Place.Jobs)+Machines/2;
        if(Place.Route<0)Batches=FMath::Max(1,Batches/2);
        if(Machines==3&&Place.Route>=0)++Batches;
        for(int Index=0;Index<RecipeCount;++Index)if(Recipes[Index].Kind==Place.Kind){Capacity+=Batches*(Recipes[Index].Qty+int(Machines>0));break;}
    }
    return Capacity;
}

static int CommissionIsland(const FTISession& State,ETICommissionKind Kind,int Salt)
{
    TArray<int> Candidates;
    for(const auto& Land:State.Lands)if(Land.Owned)
    {
        bool Eligible=true;
        if(Kind==ETICommissionKind::FactoryDelivery)Eligible=FactoryCapacity(Land,State.Machine)>0;
        else if(Kind==ETICommissionKind::SeasonalHarvest)Eligible=Land.Built(Field)+Land.Built(Farm)+Land.Built(Greenhouse)>0;
        else if(Kind==ETICommissionKind::Hospitality)Eligible=Land.Built(Inn)+Land.Built(Camp)>0&&Land.VisitorLimit>0;
        else if(Kind==ETICommissionKind::Friendships)
        {
            Eligible=false;
            for(const auto& Person:Land.People)if(Person.Affinity<40){Eligible=true;break;}
        }
        else if(Kind==ETICommissionKind::Community)
            Eligible=Land.People.Num()>=6&&(Land.Built(School)+Land.Built(Clinic)>0||State.Wallet>=1200);
        if(Eligible)Candidates.Add(Land.Id);
    }
    if(Candidates.IsEmpty())return -1;
    if(Kind==ETICommissionKind::SeasonalHarvest&&Candidates.Contains(1))return 1;
    return Candidates[FMath::Abs(Salt)%Candidates.Num()];
}

void FSim::RefreshCommissions()
{
    S.Commissions.Reset();if(S.Day>0)return; // the people ask for things themselves now, see IslandPolitics.cpp
    if(S.Chapter<OpeningCount&&S.Day<15)return;
    if(S.CommissionRefreshDay&&S.Day<S.CommissionRefreshDay)return;
    int Expired=0;
    S.Commissions.RemoveAll([&](const FTICommission& Commission)
    {
        const auto State=CommissionState(Commission,S.Day);
        if(State==ECommissionState::Expired)++Expired;
        return State!=ECommissionState::Ready;
    });
    if(Expired)Log(FString::Printf(TEXT("%d 个委托已过期"),Expired));
    S.CommissionRefreshDay=S.Day+7;
    ++S.CommissionCycle;
    const int Tier=FMath::Clamp(1+(S.Day-15)/28,1,5);
    TArray<ETICommissionKind> Available;
    for(int KindIndex=0;KindIndex<int(ETICommissionKind::Count);++KindIndex)
    {
        const auto Kind=static_cast<ETICommissionKind>(KindIndex);
        if(S.Commissions.ContainsByPredicate([&](const auto& Commission){return Commission.Kind==Kind;}))continue;
        if(Kind==ETICommissionKind::SeaLogistics)
        {
            bool HasPort=false;for(const auto& Land:S.Lands)HasPort|=Land.Owned&&Land.Built(Station)>0;
            if(S.Owned()<2||!HasPort)continue;
        }
        if(Kind!=ETICommissionKind::OperatingProfit&&CommissionIsland(S,Kind,S.CommissionCycle)<0)continue;
        Available.Add(Kind);
    }
    while(S.Commissions.Num()<3&&!Available.IsEmpty())
    {
        // Board rotation does not consume the resident random sequence.
        const int Choice=(S.CommissionCycle*3+S.Commissions.Num()*5+S.WeatherSeed%97)%Available.Num();
        const auto Kind=Available[FMath::Abs(Choice)];Available.RemoveAt(FMath::Abs(Choice));
        FTICommission Commission;
        Commission.Id=S.Next++;Commission.Kind=Kind;
        Commission.Island=Kind==ETICommissionKind::OperatingProfit?-1:CommissionIsland(S,Kind,S.CommissionCycle+int(Kind));
        Commission.StartDay=S.Day;Commission.DueDay=S.Day+6;
        Commission.Reward=FMath::Min(750,150+Tier*55+int(Kind)*16);
        Commission.Fame=FMath::Min(3,2+Tier/3);
        switch(Kind)
        {
        case ETICommissionKind::OperatingProfit:
            Commission.Target=FMath::Min(5,3+Tier/3);Commission.Threshold=50+S.Owned()*25+Tier*15;break;
        case ETICommissionKind::Ecology:Commission.Target=FMath::Min(5,3+Tier/2);break;
        case ETICommissionKind::SeaLogistics:Commission.Target=FMath::Min(100,25+Tier*10+S.Owned()*5);break;
        case ETICommissionKind::FactoryDelivery:
        {
            const int Capacity=FactoryCapacity(S.Lands[Commission.Island],S.Machine);
            Commission.Target=FMath::Clamp(Capacity*3+Tier*2,1,FMath::Min(100,Capacity*6));break;
        }
        case ETICommissionKind::SeasonalHarvest:
        {
            static const int Crops[]={Grain,Tomato,Pumpkin,Carrot};
            Commission.Item=Crops[S.Crops()];Commission.Target=FMath::Min(80,20+Tier*8);break;
        }
        case ETICommissionKind::Hospitality:
        {
            const auto& Land=S.Lands[Commission.Island];
            const int Capacity=FMath::Min(Land.Total(Inn)*6+Land.Total(Camp)*3,Land.VisitorLimit);
            Commission.Target=FMath::Clamp(Capacity*4+Tier*3,1,FMath::Min(54,Capacity*6));break;
        }
        case ETICommissionKind::Friendships:
        {
            int Neighbours=0;for(const auto& Person:S.Lands[Commission.Island].People)Neighbours+=Person.Affinity<40;
            Commission.Target=FMath::Min(Neighbours,1+Tier/3);break;
        }
        case ETICommissionKind::Community:
            Commission.Target=3;Commission.Threshold=FMath::Min(240,S.Lands[Commission.Island].People.Num()+2);break;
        default:break;
        }
        S.Commissions.Add(Commission);
    }
    Log(TEXT("委托已更新"),true);
    ++Revision;
}

bool FSim::ClaimCommission(int Id)
{
    auto* Commission=S.Commissions.FindByPredicate([&](const auto& Entry){return Entry.Id==Id;});
    if(!Commission||CommissionState(*Commission,S.Day)!=ECommissionState::Ready)return Fail(TEXT("未完成"));
    Commission->ClaimedDay=S.Day;
    const int Reward=Commission->Reward,Fame=Commission->Fame;
    const FString Title=CommissionTitle(*Commission);
    Change(Grants,Reward);Award(25+Reward/20,Fame);++S.TotalCommissions;
    Emit(EHappen::CommissionDone,int(Commission->Kind),Reward);
    Log(FString::Printf(TEXT("委托%s完成  +%s"),*Title,*Tide::Yuan(Reward)),true);
    Report(FString::Printf(TEXT("+%s  人气 +%d"),*Tide::Yuan(Reward),Fame));
    ++Revision;return true;
}

void FSim::CommissionProgress(ETICommissionKind Kind,int Island,int Quantity,int Item)
{
    if(Quantity<=0)return;
    for(auto& Commission:S.Commissions)
    {
        if(Commission.Kind!=Kind||Commission.Island!=Island||CommissionState(Commission,S.Day)!=ECommissionState::Active)continue;
        if(Kind==ETICommissionKind::SeasonalHarvest&&Commission.Item!=Item)continue;
        const int Before=Commission.Progress;
        Commission.Progress=static_cast<int32>(FMath::Min<int64>(Commission.Target,int64(Commission.Progress)+Quantity));
        if(Before<Commission.Target&&Commission.Progress>=Commission.Target)
            Log(FString::Printf(TEXT("委托%s可领取"),*CommissionTitle(Commission)),true);
        ++Revision;
    }
}

void FSim::SettleCommissions()
{
    const int Profit=S.Today.OperatingNet();
    for(auto& Commission:S.Commissions)
    {
        if(CommissionState(Commission,S.Day)!=ECommissionState::Active)continue;
        const bool Daily=Commission.Kind==ETICommissionKind::OperatingProfit||Commission.Kind==ETICommissionKind::Ecology||Commission.Kind==ETICommissionKind::Hospitality||Commission.Kind==ETICommissionKind::Community;
        if(!Daily||Commission.LastDay==S.Day)continue;
        Commission.LastDay=S.Day;
        if(Commission.Kind==ETICommissionKind::OperatingProfit)
        {
            if(Profit>=Commission.Threshold)CommissionProgress(Commission.Kind,-1,1);
            else Commission.Progress=0;
            continue;
        }
        if(!S.Lands.IsValidIndex(Commission.Island)||!S.Lands[Commission.Island].Owned)continue;
        const auto& Land=S.Lands[Commission.Island];
        const bool Supplied=Land.Thirst==0&&Land.Demand<=Land.Power;
        if(Commission.Kind==ETICommissionKind::Ecology&&Land.Clean>=90&&Supplied)
            CommissionProgress(Commission.Kind,Land.Id,1);
        else if(Commission.Kind==ETICommissionKind::Hospitality&&Land.Happy()>=65&&Land.Clean>=75)
            CommissionProgress(Commission.Kind,Land.Id,Land.Booking);
        else if(Commission.Kind==ETICommissionKind::Community)
        {
            int Adults=0,Working=0,Hunger=0;
            for(const auto& Person:Land.People){Adults+=Person.Adult();Working+=Person.Adult()&&Person.Work!=0;Hunger+=Person.Hunger;}
            const bool Fed=Land.People.Num()>0&&Hunger/Land.People.Num()>=60;
            const bool SchoolStaffed=Land.Places.ContainsByPredicate([](const auto& Place){return Place.Kind==School&&Place.Ready()&&Place.Jobs>0;});
            const bool ClinicStaffed=Land.Places.ContainsByPredicate([](const auto& Place){return Place.Kind==Clinic&&Place.Ready()&&Place.Jobs>0;});
            if(Supplied&&Fed&&Land.Happy()>=68&&Land.Clean>=80&&Land.People.Num()>=Commission.Threshold&&Land.Housing()>Land.People.Num()&&SchoolStaffed&&ClinicStaffed&&Working*2>=Adults)
                CommissionProgress(Commission.Kind,Land.Id,1);
            else Commission.Progress=0;
        }
    }
}
}
