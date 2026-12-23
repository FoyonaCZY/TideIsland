#include "IslandSim.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace Tide
{
const FMedal Badges[]={
 {TEXT("第一把麦穗"),TEXT("收获一份庄稼"),1},{TEXT("春种秋收"),TEXT("收获 100 份农作物"),100},
 {TEXT("海的赠礼"),TEXT("成功起竿 20 次"),20},{TEXT("一路畅通"),TEXT("铺设 30 格道路"),30},
 {TEXT("邻里之间"),TEXT("与 4 人成为好友"),4},{TEXT("百家灯火"),TEXT("常住人口达到 100"),100},
 {TEXT("海峡两岸"),TEXT("运达 50 份跨岛货物"),50},{TEXT("常明灯"),TEXT("主岛建成灯塔且声望达 80"),1},
 {TEXT("六色菜园"),TEXT("种过 6 种作物"),6},{TEXT("好日子"),TEXT("累计 14 天幸福 70 以上"),14},
 {TEXT("烤箱里的云"),TEXT("做出 100 个面包"),100},{TEXT("回头客"),TEXT("接待 200 位旅客"),200},
 {TEXT("蓝色海岸"),TEXT("清理 10 处垃圾"),10},{TEXT("老字号"),TEXT("完成 15 次建筑升级"),15},
 {TEXT("四季来信"),TEXT("在岛上度过完整一年"),56},{TEXT("靠岸"),TEXT("达成 8 个故事目标"),8}
};
const int BadgeCount=UE_ARRAY_COUNT(Badges);

static bool UpgradeSession(FTISession& State)
{
    if(State.Version==4)
    {
        State.Commissions.Reset();State.CommissionCycle=0;
        State.CommissionRefreshDay=0;State.TotalCommissions=0;
        State.Version=5;
    }
    if(State.Version==5)
    {
        for(auto& Land:State.Lands)for(auto& Person:Land.People)
        {
            Person.StoryArc=-1;Person.StoryStage=0;Person.ActiveStoryId=0;
            if(Land.Id==0)for(int Arc=0;Arc<6;++Arc)if(Person.Name==Names[Arc]){Person.StoryArc=Arc;break;}
        }
        State.Version=Version;
    }
    return State.Version==Version;
}

void FSim::StartGame(int Difficulty,int Seed,int Background)
{
    S=FTISession();
    FishingPending=false;FishingIsland=-1;
    S.Difficulty=FMath::Clamp(Difficulty,0,2);
    S.Background=FMath::Clamp(Background,0,2);
    S.Seed=Seed;
    S.WeatherSeed=Seed; // initial seed kept separately from the sequence for forecasts
    S.Wallet=S.Difficulty==0?3800:S.Difficulty==1?1800:950;
    S.Pack.Init(0,CountItems);
    S.Pack[GrainSeed]=10;S.Pack[CarrotSeed]=6;S.Pack[Bait]=8;
    S.Pack[Timber]=3;S.Pack[Rock]=2;S.Pack[Bread]=2;
    if(S.Background==1){S.Rod=1;S.Pack[Bait]+=10;}
    else if(S.Background==2){S.Lot=1;S.Pack[Timber]+=10;}
    else {S.Hoe=1;S.Pack[TomatoSeed]=6;}
    S.Medals.Init(0,BadgeCount);S.Outcome.Init(0,12);
    S.Discoveries.Init(0,CountItems);
    S.Lands.SetNum(Islands);
    for(int i=0;i<Islands;++i) S.Lands[i].Id=i;
    S.Today.Flow.Init(0,CountLedger);S.Today.Day=1;S.Today.Open=S.Wallet;
    Setup(0);
    S.Player=FVector2D(-.09,-.32);
    S.Discoveries[Grain]=1;
    S.Discoveries[Carrot]=1;
    NewDay=false;NewEvent=false;Finale=false;
    RefreshOrders();Tours(Here());
    Log(TEXT("班船靠岸。小满把家门口的六块菜畦交给了你。"),true);
    Report(TEXT("黄灿灿的小麦熟了。走近按 E，或直接点一下麦田。"));
    ++SceneRevision;++Revision;
}
bool FSim::Valid(const FTISession& V)
{
    if(V.Version!=Version||V.Lands.Num()!=Islands||!V.Lands.IsValidIndex(V.Local)||!V.Lands[V.Local].Owned||!V.Lands[0].Owned)return false;
    if(V.Day<1||V.Day>1000000||V.Minute<DayStart||V.Minute>=Dusk||V.Weather<0||V.Weather>4||V.Difficulty<0||V.Difficulty>2)return false;
    if(V.Pack.Num()!=CountItems||V.Discoveries.Num()!=CountItems||V.Medals.Num()!=BadgeCount||V.Outcome.Num()!=12||V.Today.Flow.Num()!=CountLedger)return false;
    if(V.Event<-1||V.Event>=EventCount||V.Chapter<0||V.Chapter>StoryCount||V.SelectedSeed<0||V.SelectedSeed>=6||V.Player.ContainsNaN()||V.Next<1||V.Level<1||V.Level>20)return false;
    if(!FMap::Inside(Cell(V.Player))||V.Debt<0||V.Debt>10000000||FMath::Abs(double(V.Wallet))>1.e9||V.History.Num()>32||!FMath::IsFinite(V.Zoom)||!FMath::IsFinite(V.Camera))return false;
    if(V.Fame<0||V.Fame>100||V.Energy<0||V.Energy>V.Vigour()||V.XP<0||V.XP>999999||V.Grace<0||V.Grace>4||V.Restructure<0||V.Restructure>1||V.Insolvent<0||V.Insolvent>1)return false;
    for(int Tool:{V.Rod,V.Hoe,V.Boots,V.Lot,V.Equipment,V.Machine})if(Tool<0||Tool>3)return false;
    for(auto x:V.Pack)if(x<0||x>10000000)return false;
    auto Balanced=[](const FTIDay& Day,int Close)
    {
        if(Day.Flow.Num()!=CountLedger)return false;
        int64 Net=0;for(int Amount:Day.Flow)Net+=Amount;
        return int64(Day.Open)+Net==Close;
    };
    for(auto& D:V.History)if(!Balanced(D,D.Close))return false;
    if(!Balanced(V.Today,V.Wallet))return false;
    for(auto& O:V.Orders)if(O.Good<0||O.Good>=GrainSeed||O.Qty<1||O.Qty>1000)return false;
    if(V.Commissions.Num()>3||V.CommissionCycle<0||V.CommissionCycle>V.Day||V.CommissionRefreshDay<0||V.CommissionRefreshDay>V.Day+7||V.TotalCommissions<0||V.TotalCommissions>V.Day*3)return false;
    if(!V.Commissions.IsEmpty()&&(!V.CommissionCycle||!V.CommissionRefreshDay))return false;
    TSet<int> Ids,StoryArcs;
    for(int i=0;i<Islands;i++)
    {
        auto& L=V.Lands[i]; if(L.Id!=i)return false;
        if(!L.Owned)continue;
        if(L.Stocks.Num()!=CountItems||L.Pressure.Num()!=CountItems||L.Prices.Num()!=CountItems||L.Reserve.Num()!=CountItems)return false;
        if(L.People.Num()>400||L.Places.Num()>FMap::Size||L.Nodes.Num()>FMap::Size||L.ShipItem<0||L.ShipItem>=GrainSeed||L.ShipTo<-1||L.ShipTo>=Islands||L.ShipBatch<0||L.ShipBatch>120||L.AutoSell<-1||L.AutoSell>=GrainSeed||L.Policy<0||L.Policy>3)return false;
        for(auto n:L.Stocks)if(n<0||n>10000000)return false;
        for(auto n:L.Reserve)if(n<0||n>10000000)return false;
        for(auto n:L.Prices)if(n<1||n>10000)return false;
        TSet<FIntPoint> Occupied;
        for(auto& B:L.Places)
        {
            if(B.Kind<0||B.Kind>=CountKinds||!FMap::Inside(B.Cell)||B.Level<1||B.Level>3||B.Crop < -1||B.Crop>5||B.Style<0||B.Style>=CountStyles||B.Turn<0||B.Turn>3)return false;
            if(B.Hours<0||B.Hours>1000000||B.Jobs<0||B.Jobs>10||B.TargetJobs<0||B.TargetJobs>9||B.Priority<0||B.Priority>2)return false;
            if(B.Id<=0||B.Id>=V.Next||Ids.Contains(B.Id)||Occupied.Contains(B.Cell))return false;
            Ids.Add(B.Id);Occupied.Add(B.Cell);
        }
        for(auto& N:L.Nodes)if(!FMap::Inside(N.Cell)||N.Kind<0||N.Kind>Wildflower)return false;
        for(auto& Z:L.Zones)if(!FMap::Inside(Z.Cell)||Z.Kind<1||Z.Kind>Resort||Z.Style<0||Z.Style>=CountStyles)return false;
        for(auto& R:L.People)
        {
            if(R.Name.IsEmpty()||R.Id<=0||R.Id>=V.Next||Ids.Contains(R.Id)||R.Trait<0||R.Trait>=6||R.Wish<0||R.Wish>=GrainSeed||R.Mode<0||R.Mode>Visiting||R.Position.ContainsNaN())return false;
            Ids.Add(R.Id);
            if(!FMap::Inside(Cell(R.Position))||!L.ById(R.Home)||!IsHome(L.ById(R.Home)->Kind)||R.Balance<0||R.Mood<0||R.Mood>100||R.Hunger<0||R.Hunger>100||R.Skill<1||R.Skill>10)return false;
            if(R.StoryArc<-1||R.StoryArc>=6||R.StoryStage<0||R.StoryStage>3||R.Affinity<0||R.Affinity>100)return false;
            if(R.StoryArc<0){if(R.StoryStage||R.ActiveStoryId)return false;}
            else
            {
                if(StoryArcs.Contains(R.StoryArc))return false;
                StoryArcs.Add(R.StoryArc);
                const auto* Story=PersonalStoryFor(R);
                if(R.ActiveStoryId&&(!Story||R.ActiveStoryId!=Story->Id||R.Affinity<Story->Affinity))return false;
            }
            for(auto P:R.Path)if(!FMap::Inside(P))return false;
        }
    }
    for(auto& C:V.Cargo)
        if(!V.Lands.IsValidIndex(C.To)||!V.Lands.IsValidIndex(C.From)||!V.Lands[C.To].Owned||!V.Lands[C.From].Owned||C.Item<0||C.Item>=GrainSeed||C.Qty<=0||C.Tick<=0||C.MaxTicks<=0||C.Tick>C.MaxTicks)return false;
    TSet<ETICommissionKind> Kinds;
    for(const auto& C:V.Commissions)
    {
        if(uint8(C.Kind)>=uint8(ETICommissionKind::Count)||C.Id<=0||C.Id>=V.Next||Ids.Contains(C.Id)||Kinds.Contains(C.Kind))return false;
        if(C.StartDay<1||C.StartDay>V.Day||C.DueDay!=C.StartDay+6||C.Target<1||C.Target>1000000||C.Progress<0||C.Progress>C.Target)return false;
        if(C.Reward<1||C.Reward>750||C.Fame<0||C.Fame>3||C.Threshold<0||C.Threshold>10000000||C.LastDay<0||C.LastDay>V.Day||(C.LastDay&&C.LastDay<C.StartDay))return false;
        if(C.ClaimedDay<0||C.ClaimedDay>V.Day||(C.ClaimedDay&&(C.ClaimedDay<C.StartDay||C.Progress<C.Target)))return false;
        if(C.Kind==ETICommissionKind::OperatingProfit){if(C.Island!=-1)return false;}
        else if(!V.Lands.IsValidIndex(C.Island)||!V.Lands[C.Island].Owned)return false;
        if(C.Kind==ETICommissionKind::SeasonalHarvest){if(C.Item<0||C.Item>5)return false;}
        else if(C.Item!=-1)return false;
        Ids.Add(C.Id);Kinds.Add(C.Kind);
    }
    return true;
}
bool FSim::Restore(const FTISession& State)
{
    FTISession Upgraded=State;
    if(!UpgradeSession(Upgraded)||!Valid(Upgraded))return Fail(TEXT("存档版本或内容异常，当前岛屿保持原样"));
    S=MoveTemp(Upgraded);
    FishingPending=false;FishingIsland=-1;
    for(auto& L:S.Lands)if(L.Owned)Rebuild(L,true);
    if(!Map().Stand(S.Player))S.Player=Pt(Map().Approach(Cell(S.Player),{0,0}));
    S.Zoom=FMath::Clamp(S.Zoom,2400.,15000.);
    NewDay=NewEvent=Finale=false;
    RefreshCommissions();
    RefreshPersonalStories();
    ++SceneRevision;
    Report(FString::Printf(TEXT("欢迎回来  ·  %s  ·  第 %d 天"),Isle[S.Local],S.Day));
    return true;
}
// Validate the envelope before deserializing. Backups are made only from valid previous writes.
static bool ReadSession(const FString& Slot,FTISession& State,FString& Stamp)
{
    TArray<uint8> Bytes;
    if(!UGameplayStatics::DoesSaveGameExist(Slot,0)||!UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0)||Bytes.Num()<20||Bytes.Num()>67108864)return false;
    uint32 Check=0;
    FMemory::Memcpy(&Check,Bytes.GetData()+Bytes.Num()-4,4);
    Bytes.SetNum(Bytes.Num()-4);
    if(Check!=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()))return false;
    auto* Obj=::Cast<UIslandSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!Obj||!UpgradeSession(Obj->State)||!FSim::Valid(Obj->State))return false;
    State=Obj->State;Stamp=Obj->Stamp;return true;
}
bool FSim::Save(const FString& Slot)
{
    if(Slot.IsEmpty()||!Valid(S))return Fail(TEXT("存档检查未通过，旧进度已保留"));
    auto* Obj=NewObject<UIslandSave>();
    Obj->State=S;Obj->Stamp=FDateTime::Now().ToString(TEXT("%m/%d %H:%M"));
    TArray<uint8> Data,Old;
    if(!UGameplayStatics::SaveGameToMemory(Obj,Data))return Fail(TEXT("无法编码存档"));
    uint32 Crc=FCrc::MemCrc32(Data.GetData(),Data.Num());
    Data.Append(reinterpret_cast<const uint8*>(&Crc),4);
    FTISession Prev;
    FString Stamp;
    if(ReadSession(Slot,Prev,Stamp)&&UGameplayStatics::LoadDataFromSlot(Old,Slot,0)&&!UGameplayStatics::SaveDataToSlot(Old,Slot+TEXT("_bak"),0))
        return Fail(TEXT("写入备份失败，未覆盖进度"));
    if(!UGameplayStatics::SaveDataToSlot(Data,Slot,0)||!ReadSession(Slot,Prev,Stamp))return Fail(TEXT("写入存档失败，可尝试其他存档位"));
    Report(TEXT("进度已保存  ·  ")+Obj->Stamp);
    return true;
}
bool FSim::Load(const FString& Slot)
{
    FTISession V;
    FString Stamp;
    if(ReadSession(Slot,V,Stamp))return Restore(V);
    if(ReadSession(Slot+TEXT("_bak"),V,Stamp)&&Restore(V)){Report(TEXT("使用上一份备份恢复  ·  ")+Stamp);return true;}
    return Fail(TEXT("没有可读取的进度"));
}
FString FSim::Summary(const FString& Slot)
{
    FTISession V;
    FString Stamp;
    bool Bak=!ReadSession(Slot,V,Stamp);
    if(Bak&&!ReadSession(Slot+TEXT("_bak"),V,Stamp))return {};
    return FString::Printf(TEXT("%s  ·  第 %d 天  ·  %d 人  ·  %s%s"),Isle[V.Local],V.Day,V.Population(),*Stamp,Bak?TEXT("  备份"):TEXT(""));
}
void FSim::Progress(int Minutes)
{
    // A single step cannot accidentally settle two days or skip a choice.
    int N=FMath::Min(Minutes,Dusk-S.Minute);
    if(S.Insolvent||N<=0)return;
    while(N>0)
    {
        int Step=FMath::Min(N,60-S.Minute%60);
        for(auto& L:S.Lands)if(L.Owned)MovePeople(L,Step*.30);
        S.Minute+=Step;N-=Step;
        if(S.Minute%60==0) Hour();
    }
    ++Updates;
}
void FSim::Hour()
{
    int H=S.Minute/60;
    ProcessCargo();
    for(auto& L:S.Lands) if(L.Owned)
    {
        if(H<=20)StartWork(L);
        if(H==8||H==12||H==14||H==17||H==19||H==21) Schedule(L);
        Produce(L,H);
        if(H==18)Retail(L);
        if(H==9&&L.ShipTo>=0&&L.ShipBatch>0&&L.Stocks[L.ShipItem]>=L.ShipBatch+L.Reserve[L.ShipItem])
            Dispatch(L.Id,L.ShipTo,L.ShipItem,L.ShipBatch);
    }
    if(S.Minute>=Dusk)Sunset();
}
void FSim::Sunset()
{
    for(auto& L:S.Lands)if(L.Owned)
    {
        CostsToday(L);Life(L);Development(L);PriceEffects(L);
    }
    if(S.Debt>0&&S.Grace==0)Change(Interest,-InterestDue());
    for(auto& Land:S.Lands)if(Land.Owned)Utilities(Land);
    SettleCommissions();
    if(S.Grace>0)--S.Grace;
    if(S.Resilience>0)--S.Resilience;
    S.Today.Close=S.Wallet;S.Today.Population=S.Population();S.Today.Reputation=S.Fame;
    S.History.Insert(S.Today,0); if(S.History.Num()>30)S.History.SetNum(30);
    if(S.Wallet<0)++S.Negative;else S.Negative=0;
    if(S.Negative>=(S.Difficulty==0?7:S.Difficulty==1?4:3)||S.Wallet<-3500) S.Insolvent=1;
    if(S.Lands[0].Happy()>=70)++S.Outcome[6];
    int Net=S.Today.Net();
    Log(FString::Printf(TEXT("日结  %s%d 元  /  %d 位常住居民  /  %d 人次来访"),Net>=0?TEXT("+"):TEXT(""),Net,S.Population(),S.Today.Tourists));
    NextMorning();CheckBadges();
}
void FSim::NextMorning()
{
    S.Minute=DayStart;++S.Day;
    S.Energy=S.Vigour();
    S.Today=FTIDay();S.Today.Day=S.Day;S.Today.Open=S.Wallet;S.Today.Flow.Init(0,CountLedger);
    S.Weather=Forecast(S.Day);
    for(auto& L:S.Lands)if(L.Owned)
    {
        Rebuild(L);
        UpdateOccupations(L);
        Assign(L);
        RefreshPrices(L);
        Utilities(L);
        Tours(L);
        Utilities(L);
        Schedule(L);
    }
    RefreshOrders();
    RefreshCommissions();
    RefreshPersonalStories();
    if(S.Event<0&&S.Day-S.LastEvent>=2&&(Forecast(S.Day+1)==Gale||S.Day%3==0))
    {
        S.Event=Forecast(S.Day+1)==Gale?0:1+Roll(EventCount-1);
        S.LastEvent=S.Day;NewEvent=true;
    }
    Report(FString::Printf(TEXT("早安  ·  %s  ·  %s"),*DateText(S.Day),Sky[S.Weather]));
    ++Revision;
    NewDay=true;
}
int FSim::Forecast(int Day)const
{
    if(Day<=2)return Day==1?Sunny:Cloudy;
    FRandomStream R(int32(uint32(S.WeatherSeed)+uint32(Day)*2917u));
    int N=R.RandRange(0,99), SeasonId=((Day-1)/SeasonDays)%4;
    return N<46?Sunny:N<64?Cloudy:N<86?Showers:N<94?(SeasonId==1?Heat:Cloudy):Gale;
}
bool FSim::Low()const {int T=(S.Minute+(S.Day-1)*49)%720;return T>=420&&T<630;}
FString FSim::TimeText()const {return FString::Printf(TEXT("%02d:%02d"),S.Minute/60,S.Minute%60);}
int FSim::Roll(int Max)
{
    S.Seed=int32(uint32(S.Seed)*1664525u+1013904223u);
    return Max>0?int((uint32(S.Seed)>>8)%uint32(Max)):0;
}
void FSim::Report(const FString& Message,bool Success){Notice=Message;GoodNews=Success;++AlertId;}
void FSim::Log(const FString& Msg,bool Important)
{
    FString Line=FString::Printf(TEXT("%d日  %s"),S.Day,*Msg);
    S.Chronicle.Insert(Line,0);if(S.Chronicle.Num()>96)S.Chronicle.SetNum(96);
    if(Important){S.Letters.Insert(Line,0);if(S.Letters.Num()>50)S.Letters.SetNum(50);}
}
int FSim::SkillNext()const{return 90+S.Level*42;}
void FSim::Award(int Delta,int Fame)
{
    S.XP=FMath::Clamp(S.XP+Delta,0,999999);
    S.Fame=FMath::Clamp(S.Fame+Fame,0,100);
    while(S.XP>=SkillNext()&&S.Level<20)
    {
        S.XP-=SkillNext();++S.Level;S.Energy=S.Vigour();
        Log(FString::Printf(TEXT("岛主等级提升至 %d 级，体力上限增加，今日体力已恢复。"),S.Level),true);
    }
}
}




