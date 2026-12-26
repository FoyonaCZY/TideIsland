#include "IslandSim.h"

namespace Tide
{
int FSim::EnergyCost(int Action)const
{
    static const int Values[]={3,4,5,8,11,6,3,1};
    return FMath::Max(1,Values[FMath::Clamp(Action,0,7)]-S.Level/5-(Action<=1?S.Hoe:0)-int(Bonus(EBonus::EnergySave,Action)));
}
bool FSim::Food(int I)
{
    if(!Has(I,1))return Fail(TEXT("背包无此物品"));
    int Gain=I==Stew?55:I==Pie||I==Sandwich?48:I==Juice||I==Bread||I==Cheese?30:
        I==Carrot||I==Tomato||I==Berry||I==Melon||I==Milk||I==Honey||I==Preserve?16:0;
    if(!Gain)return Fail(TEXT("不可食用"));
    Gain=FMath::Min(S.Vigour()-S.Energy,Gain);
    if(Gain<=0)return Fail(TEXT("体力已满"));
    Use(I,1);S.Energy+=Gain;
    Emit(EHappen::Ate,I,Gain);
    Report(FString::Printf(TEXT("体力 +%d"),Gain));return true;
}
bool FSim::Harvest(FTIPlace& B,bool WaterOnly)
{
    if(B.Kind!=Field||!B.Ready())return Fail(TEXT("距离太远"));
    int Effort=EnergyCost(B.Crop<0?1:0);
    if(S.Energy<Effort)return Fail(TEXT("体力不足"));
    if(B.Crop<0)
    {
        if(WaterOnly)return Fail(TEXT("尚未播种"));
        int Seed=GrainSeed+S.SelectedSeed;
        if(!Use(Seed,1))return Fail(FString::Printf(TEXT("缺少%s"),Goods[Seed].Label));
        B.Crop=S.SelectedSeed;B.Growth=S.Hoe>1?2:0;B.WaterDay=-1;
        S.Outcome[B.Crop]=1;++S.TotalPlanted;
        Award(4);
        Emit(EHappen::Planted,B.Crop,1,B.Id,B.Cell);
        Report(FString::Printf(TEXT("%s  %d 小时后成熟"),Goods[B.Crop].Label,GrowHours[B.Crop]));
    }
    else if(B.Ripe())
    {
        const int Crop=B.Crop;
        int Qty=Yields[B.Crop]+int(S.Season()==FavoredSeason[B.Crop])+int(B.WaterDay!=-1)+int(B.Level>1)+int(S.Hoe==3)+int(Bonus(EBonus::HarvestExtra,B.Crop));
        if(!Give(B.Crop,Qty))return false;
        Report(FString::Printf(TEXT("%s ×%d"),Goods[B.Crop].Label,Qty));
        B.Crop=-1;B.Growth=0;B.WaterDay=-1;
        S.TotalHarvest+=Qty;Award(9+Qty);
        CommissionProgress(ETICommissionKind::SeasonalHarvest,S.Local,Qty,Crop);
        Emit(EHappen::Harvested,Crop,Qty,B.Id,B.Cell);
    }
    else
    {
        if(B.WaterDay==S.Day||S.Weather==Showers)return Fail(TEXT("已浇水"));
        B.WaterDay=S.Day;B.Growth+=FMath::RoundToInt((3+B.Level)*(1.+Bonus(EBonus::GrowthExtra,B.Crop)));
        Emit(EHappen::Watered,B.Crop,1,B.Id,B.Cell);
        Report(TEXT("已浇水  收获 +1"));
    }
    S.Energy-=Effort;
    ++Revision;return true;
}
bool FSim::Gather(FTINode& N)
{
    if(N.RestUntil>S.Day)return Fail(TEXT("尚未恢复"));
    if(N.Kind==Vista)
    {
        if(!N.Found)
        {
            N.Found=true;Award(30,3);
            ++S.Outcome[7];
            FString Msg=FString::Printf(TEXT("发现%s%s"),Isle[S.Local],N.Variant==0?TEXT("观景台"):N.Variant==1?TEXT("礁石崖"):TEXT("旧航标"));
            Report(Msg);Log(Msg,true);++Revision;
            Emit(EHappen::Discovered,N.Variant,0,0,N.Cell);
            return true;
        }
        Report(TEXT("观景台"));return true;
    }
    if(N.Kind==Pool)return Fail(TEXT("按 F 钓鱼"));
    if(N.Kind==TidePool&&!Low())return Fail(TEXT("等待退潮"));
    int Cost=EnergyCost(N.Kind==Tree||N.Kind==Boulder?3:1);
    if(N.Kind==TidePool&&S.Local==2&&HasCommunityProject(5))Cost=FMath::Max(1,Cost-2);
    if(S.Energy<Cost)return Fail(TEXT("体力不足"));
    int I=Timber,Qty=1,Days=2;
    switch(N.Kind)
    {
    case Tree:I=Timber;Qty=4+S.Level/5+S.Equipment;Days=4;break;
    case Boulder:I=Rock;Qty=4+S.Level/6+S.Equipment;Days=5;break;
    case Fruit:I=Berry;Qty=4;break;
    case TidePool:I=Roll(100)<(S.Local==2?18:5)?Pearl:Roll(3)?Shell:Crab;Qty=I==Shell?4:I==Crab?2:1;Days=1;break;
    case Wildflower:I=Honey;Qty=2;Days=3;break;
    case Litter:
        N.RestUntil=S.Day+9;Here().Waste=FMath::Max(0,Here().Waste-5);Here().Clean=FMath::Min(100,Here().Clean+3);
        ++S.TotalClean;S.Energy-=Cost;Award(7,1);Change(Grants,15);
        Emit(EHappen::Cleaned,-1,1,0,N.Cell);
        Report(TEXT("废品 +15"));++Revision;return true;
    default:return false;
    }
    Qty+=int(Bonus(EBonus::GatherExtra,I));
    if(!Give(I,Qty))return false;
    S.Energy-=Cost;N.RestUntil=S.Day+Days;++N.Visits;++S.TotalGather;
    Award(3+Qty);Rebuild(Here());
    Emit(EHappen::Gathered,I,Qty,0,N.Cell);
    Report(FString::Printf(TEXT("%s ×%d"),Goods[I].Label,Qty));return true;
}
bool FSim::CanCast(FIntPoint P)
{
    if(S.Insolvent)return Fail(TEXT("资金不足"));
    if(!FMap::Inside(P))return Fail(TEXT("非水域"));
    if(FVector2D::Distance(S.Player,Pt(P))>1.9)return Fail(TEXT("距离太远"));
    const auto* N=Here().Node(P);
    auto* B=Here().At(P);
    const bool Dock=B&&B->Ready()&&(B->Kind==Pier||B->Kind==Fishery||B->Kind==Station);
    const double Shore=Coast(S.Local,Pt(P));
    if(!Dock&&(!N||N->Kind!=Pool)&&(Shore>1.75||Shore<-.60))return Fail(TEXT("距离水边太远"));
    if(S.Energy<EnergyCost(2))return Fail(TEXT("体力不足"));
    if(S.Fishing.Creel.Num()>=CreelRoom)return Fail(TEXT("冰桶已满"));
    return Has(Bait,1)||Fail(TEXT("缺少鱼饵"));
}
bool FSim::Cast(FIntPoint P)
{
    if(!CanCast(P))return false;
    Use(Bait,1);S.Energy-=EnergyCost(2);++S.Fishing.Casts;
    FishingPending=true;FishingIsland=S.Local;FishingCell=P;
    Emit(EHappen::FishCast,-1,0,0,P);
    return true;
}
// A whole cast in one call, straight into the backpack. By hand it goes through IslandAngling and the ice bucket instead.
bool FSim::Catch(FIntPoint P,int Rating)
{
    if(Rating<0||Rating>2)return Fail(TEXT("请重试"));
    if(!FishingPending||FishingIsland!=S.Local||FishingCell!=P)return Fail(TEXT("请重试"));
    FishingPending=false;FishingIsland=-1;
    if(Rating<=0){++S.Fishing.Lost;Emit(EHappen::FishLost,-1,0,0,P);return Fail(TEXT("脱钩了"));}
    const auto* N=Here().Node(P);const bool Dock=OnPier(Here(),Pt(P));
    const auto Got=LandFish(*this,PickFish(*this,N&&N->Kind==Pool?FromSchool:Dock?FromPier:FromShore,Dock),Rating,P);
    if(Got.Species<0)return false;
    if(Got.Goods)Pickup(Got.Item,Got.Goods,Here());
    Report(FString::Printf(TEXT("%s  %s"),FishInfo(Got.Species).Name,*FishSize(Got.Length)));return true;
}
bool FSim::Cook(int Index)
{
    if(Index<0||Index>=RecipeCount)return false;
    if(S.Insolvent)return Fail(TEXT("资金不足"));
    if(S.Minute+20>Dusk)return Fail(TEXT("今日时间不足"));
    auto& R=Recipes[Index];
    if(!Here().Built(R.Kind)&&!(R.Kind==Kitchen&&Index>=12))return Fail(FString::Printf(TEXT("需建成%s"),Plans[R.Kind].Label));
    if(S.Energy<EnergyCost(5))return Fail(TEXT("体力不足"));
    if(!Has(R.A,R.NA)||(R.B>=0&&!Has(R.B,R.NB)))return Fail(TEXT("材料不足"));
    if(S.BagSize()-R.NA-R.NB+R.Qty>BagRoom())return Fail(TEXT("背包已满"));
    Use(R.A,R.NA);if(R.B>=0)Use(R.B,R.NB);
    Give(R.Out,R.Qty);S.Energy-=EnergyCost(5);
    ++S.TotalMeals;if(R.Out==Bread)S.TotalBaked+=R.Qty;
    Award(8+R.Qty);
    Report(FString::Printf(TEXT("%s ×%d"),Goods[R.Out].Label,R.Qty));
    Emit(EHappen::Cooked,R.Out,R.Qty);
    Progress(20);
    return true;
}
bool FSim::Chat(FTIPerson& R,bool Gift)
{
    if(FVector2D::Distance(R.Position,S.Player)>1.9)return Fail(TEXT("距离太远"));
    int Before=R.Affinity;
    if(Gift)
    {
        if(R.GiftDay==S.Day)return Fail(TEXT("今日已赠礼"));
        if(!Use(R.Wish,1))return Fail(FString::Printf(TEXT("缺少%s"),Goods[R.Wish].Label));
        R.GiftDay=S.Day;R.Affinity=FMath::Min(100,R.Affinity+18+int(Bonus(EBonus::AffinityGain)));R.Mood=FMath::Min(100,R.Mood+7);
        Award(15,1);
        Report(FString::Printf(TEXT("%s  好感 %d"),*R.Name,R.Affinity));
    }
    else
    {
        if(R.TalkDay!=S.Day){R.TalkDay=S.Day;R.Affinity=FMath::Min(100,R.Affinity+8+int(Bonus(EBonus::AffinityGain)));++S.TotalTalk;Award(5);}
        Report(R.Name+TEXT("：")+(R.Thought.IsEmpty()?FString(ResidentLines[(R.Color+S.Day)%12]):R.Thought));
    }
    if(Before<40&&R.Affinity>=40)
    {
        ++S.TotalFriends;Award(20,2);
        CommissionProgress(ETICommissionKind::Friendships,S.Local,1);
        Log(R.Name+TEXT("成为熟人，送来种子 ×4"),true);
        Pickup(GrainSeed+(S.Day%6),4,Here());
        Emit(EHappen::Befriended,-1,R.Affinity,R.Id,Cell(R.Position));
    }
    Emit(Gift?EHappen::Gifted:EHappen::Talked,Gift?R.Wish:-1,R.Affinity,R.Id,Cell(R.Position));
    RefreshPersonalStories();
    return true;
}
}


