#include "IslandSim.h"

namespace Tide
{
int FSim::EnergyCost(int Action)const
{
    static const int Values[]={3,4,6,8,11,6,3,1};
    return FMath::Max(1,Values[FMath::Clamp(Action,0,7)]-S.Level/5-(Action<=1?S.Hoe:0));
}
bool FSim::Food(int I)
{
    if(!Has(I,1))return Fail(TEXT("背包里没有这种食物"));
    int Gain=I==Stew?55:I==Pie||I==Sandwich?48:I==Juice||I==Bread||I==Cheese?30:
        I==Carrot||I==Tomato||I==Berry||I==Melon||I==Milk||I==Honey||I==Preserve?16:0;
    if(!Gain)return Fail(TEXT("这种物品不能直接食用"));
    Gain=FMath::Min(S.Vigour()-S.Energy,Gain);
    if(Gain<=0)return Fail(TEXT("体力充沛，留到忙过一阵再吃吧"));
    Use(I,1);S.Energy+=Gain;
    Report(FString::Printf(TEXT("享用%s  ·  体力 +%d"),Goods[I].Label,Gain));return true;
}
bool FSim::Harvest(FTIPlace& B,bool WaterOnly)
{
    if(B.Kind!=Field||!B.Ready())return Fail(TEXT("请走到一块已完工的菜畦边"));
    int Effort=EnergyCost(B.Crop<0?1:0);
    if(S.Energy<Effort)return Fail(TEXT("体力不足，用背包里的食物补充体力"));
    if(B.Crop<0)
    {
        if(WaterOnly)return Fail(TEXT("先给菜畦播种"));
        int Seed=GrainSeed+S.SelectedSeed;
        if(!Use(Seed,1))return Fail(FString::Printf(TEXT("缺少%s，按 M 去市场买一包"),Goods[Seed].Label));
        B.Crop=S.SelectedSeed;B.Growth=S.Hoe>1?2:0;B.WaterDay=-1;
        S.Outcome[B.Crop]=1;++S.TotalPlanted;
        Award(4);
        Report(FString::Printf(TEXT("种下%s  ·  约 %d 小时成熟，再按 E 浇水加速"),Goods[B.Crop].Label,GrowHours[B.Crop]));
    }
    else if(B.Ripe())
    {
        const int Crop=B.Crop;
        int Qty=Yields[B.Crop]+int(S.Season()==FavoredSeason[B.Crop])+int(B.WaterDay!=-1)+int(B.Level>1)+int(S.Hoe==3);
        if(!Give(B.Crop,Qty))return false;
        Report(FString::Printf(TEXT("收获%s ×%d  ·  菜畦可再次播种"),Goods[B.Crop].Label,Qty));
        B.Crop=-1;B.Growth=0;B.WaterDay=-1;
        S.TotalHarvest+=Qty;Award(9+Qty);
        CommissionProgress(ETICommissionKind::SeasonalHarvest,S.Local,Qty,Crop);
    }
    else
    {
        if(B.WaterDay==S.Day||S.Weather==Showers)return Fail(TEXT("土壤已经湿润了，等一等就好"));
        B.WaterDay=S.Day;B.Growth+=3+B.Level;
        Report(TEXT("浇水完成，成熟提前，收成增加一份"));
    }
    S.Energy-=Effort;
    ++Revision;return true;
}
bool FSim::Gather(FTINode& N)
{
    if(N.RestUntil>S.Day)return Fail(TEXT("这里需要休养几天"));
    if(N.Kind==Vista)
    {
        if(!N.Found)
        {
            N.Found=true;Award(30,3);
            ++S.Outcome[7];
            FString Msg=FString::Printf(TEXT("发现观景地  ·  %s %s"),Isle[S.Local],N.Variant==0?TEXT("林间哨所"):N.Variant==1?TEXT("白帆岬角"):TEXT("旧航标"));
            Report(Msg);Log(Msg,true);++Revision;return true;
        }
        Report(TEXT("远处的海面上，驶过今天的第二班渡船。"));return true;
    }
    if(N.Kind==Pool)return Fail(TEXT("这里可以抛竿，走近鱼群按 F"));
    if(N.Kind==TidePool&&!Low())return Fail(TEXT("潮水还没退，低潮时再来看看"));
    int Cost=EnergyCost(N.Kind==Tree||N.Kind==Boulder?3:1);
    if(S.Energy<Cost)return Fail(TEXT("体力不足，先吃点东西吧"));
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
        Report(TEXT("海岸整洁了些  ·  获得 15 元环保补贴"));++Revision;return true;
    default:return false;
    }
    if(!Give(I,Qty))return false;
    S.Energy-=Cost;N.RestUntil=S.Day+Days;++N.Visits;++S.TotalGather;
    Award(3+Qty);Rebuild(Here());
    Report(FString::Printf(TEXT("收集%s ×%d  ·  体力 -%d"),Goods[I].Label,Qty,Cost));return true;
}
bool FSim::Cast(FIntPoint P)
{
    if(S.Insolvent)return Fail(TEXT("经营已暂停，先出售存货或办理债务重组"));
    if(!FMap::Inside(P))return Fail(TEXT("请在岛屿海岸附近选择钓点"));
    if(FVector2D::Distance(S.Player,Pt(P))>1.9)return Fail(TEXT("先走到钓点旁边再抛竿"));
    const auto* N=Here().Node(P);
    auto* B=Here().At(P);
    const bool Dock=B&&B->Ready()&&(B->Kind==Pier||B->Kind==Fishery||B->Kind==Station);
    const double Shore=Coast(S.Local,Pt(P));
    if(!Dock&&(!N||N->Kind!=Pool)&&(Shore>1.75||Shore<-.60))return Fail(TEXT("走到岸边、鱼群或栈桥边抛竿"));
    if(S.Energy<EnergyCost(2))return Fail(TEXT("体力不足，先吃点东西吧"));
    if(!CanHold(Fish,3))return Fail(TEXT("给渔获留出 3 格背包空间"));
    if(!Use(Bait,1))return Fail(TEXT("鱼饵用完了，到市场补给吧"));
    S.Energy-=EnergyCost(2);
    FishingPending=true;FishingIsland=S.Local;FishingCell=P;
    return true;
}
bool FSim::Catch(FIntPoint P,int Rating)
{
    if(Rating<0||Rating>2)return Fail(TEXT("收竿结果无效，请重新抛竿"));
    if(!FishingPending||FishingIsland!=S.Local||FishingCell!=P)return Fail(TEXT("这次抛竿已经结束，请重新抛竿"));
    FishingPending=false;FishingIsland=-1;
    if(Rating<=0)return Fail(TEXT("鱼溜走了，等浮标进入绿色区域再收竿"));
    bool School=Here().Node(P)&&Here().Node(P)->Kind==Pool;
    int RollValue=Roll(100)+Rating*8+(School?5:0)+S.Rod*2+(S.Local==2?6:0);
    int I=RollValue>119?Pearl:RollValue>93?Crab:Fish;
    int Qty=I==Pearl?1:I==Crab?1+int(Rating==2):1+int(Rating==2)+int(S.Minute<9*60||S.Minute>=17*60);
    if(!Give(I,Qty))return false;
    ++S.TotalFish;++Here().Angling;Award(10+Rating*4);
    Report(FString::Printf(TEXT("%s  ·  %s ×%d"),Rating==2?TEXT("漂亮的收竿"):TEXT("上钩了"),Goods[I].Label,Qty));return true;
}
bool FSim::Cook(int Index)
{
    if(Index<0||Index>=RecipeCount)return false;
    if(S.Insolvent)return Fail(TEXT("经营已暂停，先出售存货或办理债务重组"));
    if(S.Minute+20>Dusk)return Fail(TEXT("手作需要 20 分钟，今天快打烊了，明早再来吧"));
    auto& R=Recipes[Index];
    if(!Here().Built(R.Kind)&&!(R.Kind==Kitchen&&Index>=12))return Fail(FString::Printf(TEXT("先建造%s"),Plans[R.Kind].Label));
    if(S.Energy<EnergyCost(5))return Fail(TEXT("体力不足，休息一下吧"));
    if(!Has(R.A,R.NA)||(R.B>=0&&!Has(R.B,R.NB)))return Fail(TEXT("背包原料不够，可从岛仓取出或去市场购买"));
    if(S.BagSize()-R.NA-R.NB+R.Qty>S.StockMax())return Fail(TEXT("背包放不下这些成品"));
    Use(R.A,R.NA);if(R.B>=0)Use(R.B,R.NB);
    Give(R.Out,R.Qty);S.Energy-=EnergyCost(5);
    ++S.TotalMeals;if(R.Out==Bread)S.TotalBaked+=R.Qty;
    Award(8+R.Qty);
    Report(FString::Printf(TEXT("亲手做好了%s ×%d  ·  用时 20 分钟"),Goods[R.Out].Label,R.Qty));
    Progress(20);
    return true;
}
bool FSim::Chat(FTIPerson& R,bool Gift)
{
    if(FVector2D::Distance(R.Position,S.Player)>1.9)return Fail(TEXT("先走到对方身边再聊吧"));
    int Before=R.Affinity;
    if(Gift)
    {
        if(R.GiftDay==S.Day)return Fail(TEXT("今天已经送过礼物啦"));
        if(!Use(R.Wish,1))return Fail(FString::Printf(TEXT("背包里缺少%s"),Goods[R.Wish].Label));
        R.GiftDay=S.Day;R.Affinity=FMath::Min(100,R.Affinity+18);R.Mood=FMath::Min(100,R.Mood+7);
        Award(15,1);
        Report(FString::Printf(TEXT("%s收下了%s  ·  好感 %d"),*R.Name,Goods[R.Wish].Label,R.Affinity));
    }
    else
    {
        if(R.TalkDay!=S.Day){R.TalkDay=S.Day;R.Affinity=FMath::Min(100,R.Affinity+8);++S.TotalTalk;Award(5);}
        Report(R.Name+TEXT("  ·  ")+(R.Thought.IsEmpty()?FString(ResidentLines[(R.Color+S.Day)%12]):R.Thought));
    }
    if(Before<40&&R.Affinity>=40)
    {
        ++S.TotalFriends;Award(20,2);
        CommissionProgress(ETICommissionKind::Friendships,S.Local,1);
        Log(R.Name+TEXT("成了你的朋友。送来 4 包当季种子。"),true);
        Pickup(GrainSeed+(S.Day%6),4,Here());
    }
    RefreshPersonalStories();
    return true;
}
}


