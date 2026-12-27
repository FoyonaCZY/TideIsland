#include "IslandSim.h"
#include "TideIsland.h"
#include "IslandClimate.h"
#include "IslandTreasury.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace Tide
{
const FMedal Badges[]={
 {TEXT("百人聚落"),TEXT("人口达 100"),100},
 {TEXT("初具规模"),TEXT("人口达 300"),300},
 {TEXT("海上都会"),TEXT("人口达 500"),500},
 {TEXT("全员就业"),TEXT("80 人以上零失业"),80},
 {TEXT("安居乐业"),TEXT("国民心情达 85"),85},
 {TEXT("桃李满岛"),TEXT("累计 20 人毕业"),20},
 {TEXT("第一桶金"),TEXT("出口创汇 $1,000"),100},
 {TEXT("贸易强国"),TEXT("出口创汇 $500,000"),50000},
 {TEXT("国库充盈"),TEXT("国库达 1,000,000"),100000},
 {TEXT("外汇丰厚"),TEXT("外汇达 $200,000"),20000},
 {TEXT("开动印钞机"),TEXT("单季印钞 100,000"),10000},
 {TEXT("恶性通胀"),TEXT("物价达 150%"),1500},
 {TEXT("国库见底"),TEXT("国库低于 100"),1},
 {TEXT("自给自足"),TEXT("粮食自给率 90%"),90},
 {TEXT("守信重约"),TEXT("完成长单 10 份"),10},
 {TEXT("基建完善"),TEXT("十项服务均达 3 级"),3},
 {TEXT("一流民生"),TEXT("任一服务达 5 级"),5},
 {TEXT("清洁能源"),TEXT("风电与光伏达 10 座"),10},
 {TEXT("移山填海"),TEXT("累计填海 10 格"),10},
 {TEXT("群岛时代"),TEXT("开发全部 3 座岛屿"),3},
 {TEXT("黄金水道"),TEXT("单日过境收入 $1,000"),100},
 {TEXT("海疆卫士"),TEXT("查扣越境渔船 10 艘"),10},
 {TEXT("太空时代"),TEXT("建成商业发射场"),1},
 {TEXT("航空枢纽"),TEXT("同时开通 3 条航线"),3},
 {TEXT("珊瑚花园"),TEXT("珊瑚健康度达 90"),90},
 {TEXT("宾至如归"),TEXT("累计接待游客 500 人"),500},
 {TEXT("摩肩接踵"),TEXT("单日接待游客 100 人"),100},
 {TEXT("有口皆碑"),TEXT("累计五星点评 200 条"),200},
 {TEXT("差评如潮"),TEXT("单日收到差评 10 条"),10},
 {TEXT("岿然不动"),TEXT("台风正面过境零损坏"),1},
 {TEXT("成功连任"),TEXT("赢得 1 次大选"),1},
 {TEXT("三度执政"),TEXT("赢得 3 次大选"),3},
 {TEXT("人心所向"),TEXT("支持率达 90%"),90},
 {TEXT("言而有信"),TEXT("兑现派系诉求 10 项"),10},
 {TEXT("政令齐备"),TEXT("同时生效 6 项法令"),6},
 {TEXT("日理万机"),TEXT("批示政务 20 件"),20},
 {TEXT("睦邻友好"),TEXT("任一国家关系达 80"),80},
 {TEXT("太平洋霸主"),TEXT("国家队夺冠 1 次"),1},
 {TEXT("方寸乾坤"),TEXT("集齐 4 套纪念邮票"),4},
 {TEXT("世界之巅"),TEXT("世界排名升至第 1"),1},
};
const int BadgeCount=UE_ARRAY_COUNT(Badges);

// Names used before version 8, kept only to recognise people in older saves.
static const TCHAR* FormerNames[]={TEXT("林小满"),TEXT("陈海生"),TEXT("苏雨晴"),TEXT("周木匠"),TEXT("阿宁"),TEXT("夏舟"),TEXT("池小雨"),TEXT("钟竹"),TEXT("叶青禾"),TEXT("白露"),TEXT("何川"),TEXT("方阿姨"),TEXT("朱小鱼"),TEXT("麦穗"),TEXT("唐安"),TEXT("陆羽"),TEXT("谢芸"),TEXT("汪松"),TEXT("梁实"),TEXT("潘一帆"),TEXT("陆芽"),TEXT("云喜"),TEXT("沈照"),TEXT("林珊"),TEXT("严好"),TEXT("越溪"),TEXT("辛阿婆"),TEXT("秋桐"),TEXT("黄石"),TEXT("肖岛"),TEXT("高北"),TEXT("程舒")};
static void Rename(FString& Name)
{
    for(int I=0;I<UE_ARRAY_COUNT(FormerNames);++I)if(Name==FormerNames[I]){Name=Names[I];return;}
    if(Name==TEXT("海港食堂"))Name=TEXT("对岸超市");
}
static bool FromVersionTwo=false; // the last file that was read is one that 2.x wrote
static bool UpgradeSession(FTISession& State)
{
    // Up to version 10 the number was the default of its field and never got into the file. What is in the file tells its age:
    // the country brought more goods, version 8 brought other people.
    if(State.Version==0)
    {
        bool Former=false;if(State.Lands.Num())for(const auto& Person:State.Lands[0].People)for(const TCHAR* Name:FormerNames)Former|=Person.Name==Name;
        State.Version=State.Pack.Num()>=46?10:Former?7:8;
    }
    // Older books have fewer columns.
    for(auto& Day:State.History)if(Day.Flow.Num()<CountLedger)Day.Flow.SetNumZeroed(CountLedger);
    if(State.Medals.Num()>=16&&State.Medals.Num()<BadgeCount)State.Medals.SetNumZeroed(BadgeCount); // more achievements than when it was saved
    if(State.Today.Flow.Num()<CountLedger)State.Today.Flow.SetNumZeroed(CountLedger);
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
            if(Land.Id==0)for(int Arc=0;Arc<6;++Arc)if(Person.Name==FormerNames[Arc]){Person.StoryArc=Arc;break;}
        }
        State.Version=6;
    }
    if(State.Version==6)
    {
        State.CommunityProjects.SetNum(CommunityProjectCount);
        for(int Id=0;Id<CommunityProjectCount;++Id){State.CommunityProjects[Id]=FTICommunityProject();State.CommunityProjects[Id].Id=Id;}
        State.Version=7;
    }
    // Version 8 adds self-contained feature records. Their defaults are valid and Begin() fills them in after loading.
    if(State.Version==7)
    {
        for(auto& Land:State.Lands)if(Land.VisitorLimit==20)Land.VisitorLimit=400;
        for(auto& Land:State.Lands)for(auto& Person:Land.People)Rename(Person.Name);
        for(auto& Order:State.Orders){Rename(Order.Who);for(int I=0;I<32;++I)if(Order.Who==Names[I]){Order.Who=TEXT("公司食堂");break;}}
        State.Version=8;
    }
    // Version 9: the boss runs the place from above. Parcels, applicants, guest segments and what the rivals do begin with their defaults.
    if(State.Version==8)
    {
        // Nobody digs any more: fields worked by hand are paid back, and what was in the bag goes into the warehouse.
        int Back=0;for(auto& Land:State.Lands)Back+=Land.Places.RemoveAll([](const auto& B){return B.Kind==Field;})*Plans[Field].Cost;
        State.Wallet+=Back;if(State.Today.Flow.IsValidIndex(Grants))State.Today.Flow[Grants]+=Back;
        if(State.Lands.Num()&&State.Lands[0].Stocks.Num()==CountItems)for(int Item=0;Item<GrainSeed&&Item<State.Pack.Num();++Item){State.Lands[0].Stocks[Item]+=State.Pack[Item];State.Pack[Item]=0;}
        State.Guide.Led=false;
        State.Version=9;
    }
    // Version 10: a country. There are more goods, everything else starts with its defaults.
    if(State.Version==9)
    {
        for(auto& Land:State.Lands)for(auto* List:{&Land.Stocks,&Land.Pressure,&Land.Prices,&Land.Reserve})if(List->Num()&&List->Num()<CountItems)List->SetNumZeroed(CountItems);
        for(auto& Land:State.Lands)for(int I=Bait+1;I<CountItems&&I<Land.Prices.Num();++I)Land.Prices[I]=Goods[I].Price;
        for(auto* List:{&State.Pack,&State.Discoveries})if(List->Num()&&List->Num()<CountItems)List->SetNumZeroed(CountItems);
        if(State.Supply.Floor.Num()==Islands*GrainSeed){TArray<int32> Old=MoveTemp(State.Supply.Floor);State.Supply.Floor.SetNumZeroed(Islands*CountItems);for(int I=0;I<Old.Num();++I)State.Supply.Floor[I/GrainSeed*CountItems+I%GrainSeed]=Old[I];}
        for(auto& Land:State.Lands)for(auto& R:Land.People)R.Learning=R.Skill>=4?2:R.Skill>=2?1:0;
        for(auto& Project:State.CommunityProjects){const int Id=Project.Id;Project=FTICommunityProject();Project.Id=Id;} // the joint projects of the resort are closed
        // Dishes no longer lie in a warehouse, so nobody can order, ship or wish for them.
        State.Event=-1;State.Orders.Reset();State.Cargo.RemoveAll([](const auto& Load){return !Storable(Load.Item);});State.Supply.Coming.RemoveAll([](const auto& Load){return !Storable(Load.Item);});
        for(auto& Land:State.Lands){if(!Storable(Land.ShipItem)){Land.ShipItem=Grain;Land.ShipTo=-1;}for(auto& R:Land.People)if(!Storable(R.Wish))R.Wish=Fish;}
        State.Version=10;
    }
    // Version 11: people run their own businesses. What the state built stays the state's, the interest rate is a number.
    if(State.Version==10)
    {
        FromVersionTwo=true;auto& Rate=State.Treasury.Rate;Rate=Rate==0?2:Rate==2?9:5;
        State.Version=Version;
    }
    return State.Version==Version;
}

void FSim::StartGame(int Difficulty,int Seed,int Background)
{
    S=FTISession();S.Version=Version;
    S.CommunityProjects.SetNum(CommunityProjectCount);
    for(int Id=0;Id<CommunityProjectCount;++Id)S.CommunityProjects[Id].Id=Id;
    FishingPending=false;FishingIsland=-1;
    S.Difficulty=FMath::Clamp(Difficulty,0,2);
    S.Background=FMath::Clamp(Background,0,2);
    S.Seed=Seed;
    S.WeatherSeed=Seed; // initial seed kept separately from the sequence for forecasts
    S.Wallet=S.Difficulty==0?9000:S.Difficulty==1?6000:4000;
    S.Treasury.Reserves=S.Difficulty==0?1900:S.Difficulty==1?1300:900;
    S.Pack.Init(0,CountItems);
    S.Pack[GrainSeed]=10;S.Pack[CarrotSeed]=6;S.Pack[Bait]=8;
    S.Pack[Timber]=3;S.Pack[Rock]=2;S.Pack[Bread]=2;
    if(S.Background==1)                                      // a name abroad, or 2: a good hand with builders, see IslandGuide.cpp
        for(int I=0;I<CountCountries;++I)S.Abroad.Bond.Add(I==Jinsha?0:15);
    S.Medals.Init(0,BadgeCount);S.Outcome.Init(0,12);
    S.Discoveries.Init(0,CountItems);
    S.Lands.SetNum(Islands);
    for(int i=0;i<Islands;++i) S.Lands[i].Id=i;
    S.Today.Flow.Init(0,CountLedger);S.Today.Day=1;S.Today.Open=S.Wallet;
    Setup(0);
    S.Player=FVector2D(.8,1.7);S.Zoom=6000;
    S.Discoveries[Grain]=1;
    S.Discoveries[Carrot]=1;
    NewDay=false;NewEvent=false;Finale=false;
    RefreshOrders();Tours(Here());
    Recent.Reset();
    for(auto* Module:Modules())Module->Begin(*this);
    Log(S.Nation.Name+TEXT("独立"),true);
    ++SceneRevision;++Revision;
}
// Says which rule a damaged save has broken.
static bool Refused(int Line){UE_LOG(LogTideIsland,Display,TEXT("Save refused by IslandClock.cpp:%d"),Line);return false;}
bool FSim::Valid(const FTISession& V)
{
    if(V.Version!=Version||V.Lands.Num()!=Islands||!V.Lands.IsValidIndex(V.Local)||!V.Lands[V.Local].Owned||!V.Lands[0].Owned)return Refused(__LINE__);
    if(V.Day<1||V.Day>1000000||V.Minute<DayStart||V.Minute>=Dusk||V.Weather<0||V.Weather>4||V.Difficulty<0||V.Difficulty>2)return Refused(__LINE__);
    if(V.Pack.Num()!=CountItems||V.Discoveries.Num()!=CountItems||V.Medals.Num()!=BadgeCount||V.Outcome.Num()!=12||V.Today.Flow.Num()!=CountLedger)return Refused(__LINE__);
    if(V.Event<-1||V.Event>=Affairs().Num()||V.Chapter<0||V.Chapter>StoryCount||V.SelectedSeed<0||V.SelectedSeed>=6||V.Player.ContainsNaN()||V.Next<1||V.Level<1||V.Level>20)return Refused(__LINE__);
    if(V.CommunityProjects.Num()!=CommunityProjectCount)return Refused(__LINE__);
    if(!FMap::Inside(Cell(V.Player))||V.Debt<0||V.Debt>10000000||FMath::Abs(double(V.Wallet))>1.e9||V.History.Num()>32||!FMath::IsFinite(V.Zoom)||!FMath::IsFinite(V.Camera))return Refused(__LINE__);
    if(V.Fame<0||V.Fame>100||V.Energy<0||V.Energy>V.Vigour()||V.XP<0||V.XP>999999||V.Grace<0||V.Grace>4||V.Restructure<0||V.Restructure>1||V.Insolvent<0||V.Insolvent>1)return Refused(__LINE__);
    for(int Tool:{V.Rod,V.Hoe,V.Boots,V.Lot,V.Equipment,V.Machine})if(Tool<0||Tool>3)return Refused(__LINE__);
    for(auto x:V.Pack)if(x<0||x>10000000)return Refused(__LINE__);
    auto Balanced=[](const FTIDay& Day,int Close)
    {
        if(Day.Flow.Num()!=CountLedger)return Refused(__LINE__);
        int64 Net=0;for(int Amount:Day.Flow)Net+=Amount;
        return int64(Day.Open)+Net==Close;
    };
    for(auto& D:V.History)if(!Balanced(D,D.Close))return Refused(__LINE__);
    if(!Balanced(V.Today,V.Wallet))return Refused(__LINE__);
    for(auto& O:V.Orders)if(!Storable(O.Good)||O.Qty<1||O.Qty>1000)return Refused(__LINE__);
    if(V.Commissions.Num()>3||V.CommissionCycle<0||V.CommissionCycle>V.Day||V.CommissionRefreshDay<0||V.CommissionRefreshDay>V.Day+7||V.TotalCommissions<0||V.TotalCommissions>V.Day*3)return Refused(__LINE__);
    if(!V.Commissions.IsEmpty()&&(!V.CommissionCycle||!V.CommissionRefreshDay))return Refused(__LINE__);
    TSet<int> Ids,StoryArcs;
    for(int i=0;i<Islands;i++)
    {
        auto& L=V.Lands[i]; if(L.Id!=i)return Refused(__LINE__);
        if(!L.Owned)continue;
        if(L.Stocks.Num()!=CountItems||L.Pressure.Num()!=CountItems||L.Prices.Num()!=CountItems||L.Reserve.Num()!=CountItems)return Refused(__LINE__);
        if(L.People.Num()>MostPeople+60||L.Places.Num()>FMap::Size||L.Nodes.Num()>FMap::Size||!Storable(L.ShipItem)||L.ShipTo<-1||L.ShipTo>=Islands||L.ShipBatch<0||L.ShipBatch>120||L.AutoSell<-1||L.AutoSell>=CountItems||(L.AutoSell>=0&&!Storable(L.AutoSell))||L.Policy<0||L.Policy>3)return Refused(__LINE__);
        for(auto n:L.Stocks)if(n<0||n>10000000)return Refused(__LINE__);
        for(auto n:L.Reserve)if(n<0||n>10000000)return Refused(__LINE__);
        for(auto n:L.Prices)if(n<1||n>10000)return Refused(__LINE__);
        TSet<FIntPoint> Occupied;
        for(auto& B:L.Places)
        {
            if(B.Kind<0||B.Kind>=CountKinds||!FMap::Inside(B.Cell)||B.Level<1||B.Level>3||B.Crop < -1||B.Crop>5||B.Style<0||B.Style>=CountStyles||B.Turn<0||B.Turn>3)return Refused(__LINE__);
            if(B.Hours<0||B.Hours>1000000||B.Jobs<0||B.Jobs>60||B.TargetJobs<0||B.TargetJobs>60||B.Priority<0||B.Priority>2)return Refused(__LINE__);
            if(B.Id<=0||B.Id>=V.Next||Ids.Contains(B.Id)||B.Budget<0||B.Budget>2)return Refused(__LINE__);
            bool Free=true;ForCells(B,[&](FIntPoint P){Free&=FMap::Inside(P)&&!Occupied.Contains(P);Occupied.Add(P);});if(!Free)return Refused(__LINE__);
            Ids.Add(B.Id);
        }
        for(auto& N:L.Nodes)if(!FMap::Inside(N.Cell)||N.Kind<0||N.Kind>Wildflower)return Refused(__LINE__);
        for(auto& Z:L.Zones)if(!FMap::Inside(Z.Cell)||Z.Kind<1||Z.Kind>Resort||Z.Style<0||Z.Style>=CountStyles)return Refused(__LINE__);
        for(auto& R:L.People)
        {
            if(R.Name.IsEmpty()||R.Id<=0||R.Id>=V.Next||Ids.Contains(R.Id)||R.Trait<0||R.Trait>=6||!Storable(R.Wish)||R.Mode<0||R.Mode>Visiting||R.Position.ContainsNaN())return Refused(__LINE__);
            Ids.Add(R.Id);
            if(!FMap::Inside(Cell(R.Position))||!L.ById(R.Home)||!IsHome(L.ById(R.Home)->Kind)||R.Balance<0||R.Mood<0||R.Mood>100||R.Hunger<0||R.Hunger>100||R.Skill<1||R.Skill>10)return Refused(__LINE__);
            if(R.StoryArc<-1||R.StoryArc>=6||R.StoryStage<0||R.StoryStage>3||R.Affinity<0||R.Affinity>100)return Refused(__LINE__);
            if(R.StoryArc<0){if(R.StoryStage||R.ActiveStoryId)return Refused(__LINE__);}
            else
            {
                if(StoryArcs.Contains(R.StoryArc))return Refused(__LINE__);
                StoryArcs.Add(R.StoryArc);
                const auto* Story=PersonalStoryFor(R);
                if(R.ActiveStoryId&&(!Story||R.ActiveStoryId!=Story->Id||R.Affinity<Story->Affinity))return Refused(__LINE__);
            }
            for(auto P:R.Path)if(!FMap::Inside(P))return Refused(__LINE__);
        }
    }
    for(auto& C:V.Cargo)
        if(!V.Lands.IsValidIndex(C.To)||!V.Lands.IsValidIndex(C.From)||!V.Lands[C.To].Owned||!V.Lands[C.From].Owned||!Storable(C.Item)||C.Qty<=0||C.Tick<=0||C.MaxTicks<=0||C.Tick>C.MaxTicks)return Refused(__LINE__);
    TSet<ETICommissionKind> Kinds;
    for(const auto& C:V.Commissions)
    {
        if(uint8(C.Kind)>=uint8(ETICommissionKind::Count)||C.Id<=0||C.Id>=V.Next||Ids.Contains(C.Id)||Kinds.Contains(C.Kind))return Refused(__LINE__);
        if(C.StartDay<1||C.StartDay>V.Day||C.DueDay!=C.StartDay+6||C.Target<1||C.Target>1000000||C.Progress<0||C.Progress>C.Target)return Refused(__LINE__);
        if(C.Reward<1||C.Reward>750||C.Fame<0||C.Fame>3||C.Threshold<0||C.Threshold>10000000||C.LastDay<0||C.LastDay>V.Day||(C.LastDay&&C.LastDay<C.StartDay))return Refused(__LINE__);
        if(C.ClaimedDay<0||C.ClaimedDay>V.Day||(C.ClaimedDay&&(C.ClaimedDay<C.StartDay||C.Progress<C.Target)))return Refused(__LINE__);
        if(C.Kind==ETICommissionKind::OperatingProfit){if(C.Island!=-1)return Refused(__LINE__);}
        else if(!V.Lands.IsValidIndex(C.Island)||!V.Lands[C.Island].Owned)return Refused(__LINE__);
        if(C.Kind==ETICommissionKind::SeasonalHarvest){if(C.Item<0||C.Item>5)return Refused(__LINE__);}
        else if(C.Item!=-1)return Refused(__LINE__);
        Ids.Add(C.Id);Kinds.Add(C.Kind);
    }
    for(int Id=0;Id<CommunityProjectCount;++Id)
    {
        const auto& Project=V.CommunityProjects[Id];const auto* Definition=CommunityProjectDefinition(Id);
        if(Project.Id!=Id||Project.Stage<0||Project.Stage>3||Project.HoursRemaining<0||Project.QualifiedDays<0||Project.UseToday<0||Project.UseToday>1000000||Project.LastDay<0||Project.LastDay>V.Day)return Refused(__LINE__);
        if(Project.Stage==3)
        {
            if(Project.Funded||Project.HoursRemaining||Project.QualifiedDays||Project.UseToday)return Refused(__LINE__);
        }
        else
        {
            const auto& Phase=Definition->Phases[Project.Stage];
            if(Project.HoursRemaining>Phase.Hours||Project.QualifiedDays>=Phase.Days)return Refused(__LINE__);
            if(!Project.Funded&&(Project.HoursRemaining||Project.QualifiedDays||Project.UseToday))return Refused(__LINE__);
            if(Project.HoursRemaining&&(Project.QualifiedDays||Project.UseToday))return Refused(__LINE__);
        }
        if(Project.Stage||Project.Funded)
        {
            if(V.Chapter<OpeningCount||!V.Lands[Definition->Island].Owned)return Refused(__LINE__);
            const auto* Site=V.Lands[Definition->Island].Nodes.FindByPredicate([&](const auto& Node){return Node.Kind==Vista&&Node.Variant==Definition->VistaVariant&&Node.Found;});
            if(!Site)return Refused(__LINE__);
        }
    }
    for(const auto* Module:Modules())if(!Module->Valid(V))return Refused(__LINE__);
    return true;
}
bool FSim::Restore(const FTISession& State)
{
    FTISession Upgraded=State;
    if(!UpgradeSession(Upgraded)||!Valid(Upgraded))return Fail(TEXT("存档无法读取"));
    S=MoveTemp(Upgraded);
    RefreshCommunityEffects();
    FishingPending=false;FishingIsland=-1;
    for(auto& L:S.Lands)if(L.Owned)Rebuild(L,true);
    if(!Map().Stand(S.Player))S.Player=Pt(Map().Approach(Cell(S.Player),{0,0}));
    S.Zoom=FMath::Clamp(S.Zoom,2400.,15000.);
    NewDay=NewEvent=Finale=false;
    RefreshCommissions();
    RefreshPersonalStories();
    Recent.Reset();
    for(auto* Module:Modules())Module->Begin(*this);
    ++SceneRevision;
    Report(FString::Printf(TEXT("第 %d 天"),S.Day));
    return true;
}
// Validate the envelope before deserializing. Backups are made only from valid previous writes.
static bool Decode(TArray<uint8> Bytes,FTISession& State,FString& Stamp)
{
    if(Bytes.Num()<20||Bytes.Num()>67108864)return false;
    uint32 Check=0;
    FMemory::Memcpy(&Check,Bytes.GetData()+Bytes.Num()-4,4);
    Bytes.SetNum(Bytes.Num()-4);
    if(Check!=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()))return false;
    auto* Obj=::Cast<UIslandSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!Obj||!UpgradeSession(Obj->State)||!FSim::Valid(Obj->State))return false;
    State=Obj->State;Stamp=Obj->Stamp;return true;
}
static bool ReadSession(const FString& Slot,FTISession& State,FString& Stamp)
{
    TArray<uint8> Bytes;
    return UGameplayStatics::DoesSaveGameExist(Slot,0)&&UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0)&&Decode(MoveTemp(Bytes),State,Stamp);
}
bool FSim::Showcase()
{
    // A finished resort that ships with the game, only to look at behind the title.
    TArray<uint8> Bytes;FTISession V;FString Stamp;
    return FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Island/Showcase.sav")),FILEREAD_Silent)&&Decode(MoveTemp(Bytes),V,Stamp)&&Restore(V);
}
bool FSim::Save(const FString& Slot)
{
    if(Slot.IsEmpty()||!Valid(S))return Fail(TEXT("保存失败"));
    auto* Obj=NewObject<UIslandSave>();
    Obj->State=S;Obj->Stamp=FDateTime::Now().ToString(TEXT("%m/%d %H:%M"));
    TArray<uint8> Data,Old;
    if(!UGameplayStatics::SaveGameToMemory(Obj,Data))return Fail(TEXT("保存失败"));
    uint32 Crc=FCrc::MemCrc32(Data.GetData(),Data.Num());
    Data.Append(reinterpret_cast<const uint8*>(&Crc),4);
    FTISession Prev;
    FString Stamp;
    // Version 2 cannot read what this one writes, so its own file stays beside it.
    FromVersionTwo=false;if(ReadSession(Slot,Prev,Stamp)&&FromVersionTwo&&!UGameplayStatics::DoesSaveGameExist(Slot+TEXT("_v2"),0)&&UGameplayStatics::LoadDataFromSlot(Old,Slot,0))UGameplayStatics::SaveDataToSlot(Old,Slot+TEXT("_v2"),0);
    if(ReadSession(Slot,Prev,Stamp)&&UGameplayStatics::LoadDataFromSlot(Old,Slot,0)&&!UGameplayStatics::SaveDataToSlot(Old,Slot+TEXT("_bak"),0))
        return Fail(TEXT("保存失败"));
    if(!UGameplayStatics::SaveDataToSlot(Data,Slot,0)||!ReadSession(Slot,Prev,Stamp))return Fail(TEXT("保存失败"));
    Report(TEXT("已保存"));
    return true;
}
bool FSim::Load(const FString& Slot)
{
    FTISession V;
    FString Stamp;
    if(ReadSession(Slot,V,Stamp))return Restore(V);
    if(ReadSession(Slot+TEXT("_bak"),V,Stamp)&&Restore(V)){Report(TEXT("存档损坏，已读取备份"));return true;}
    return Fail(TEXT("没有存档"));
}
bool FSim::Peek(const FString& Slot,FTISession& State,FString& Stamp,bool& Backup)
{
    Backup=!ReadSession(Slot,State,Stamp);
    return !Backup||ReadSession(Slot+TEXT("_bak"),State,Stamp);
}
FString FSim::Summary(const FString& Slot)
{
    FTISession V;
    FString Stamp;
    bool Bak=!ReadSession(Slot,V,Stamp);
    if(Bak&&!ReadSession(Slot+TEXT("_bak"),V,Stamp))return {};
    return FString::Printf(TEXT("%s  第 %d 天  %d 人  %s%s"),Isle[V.Local],V.Day,V.Population(),*Stamp,Bak?TEXT("  备份"):TEXT(""));
}
void FSim::Progress(int Minutes)
{
    // A single step cannot accidentally settle two days or skip a choice.
    int N=FMath::Min(Minutes,Dusk-S.Minute);
    if(S.Insolvent||S.Politics.Lost||N<=0)return;
    while(N>0)
    {
        int Step=FMath::Min(N,5-S.Minute%5);
        for(auto& L:S.Lands)if(L.Owned){MovePeople(L,Step*.30);MoveGuests(*this,L,Step);}
        S.Minute+=Step;N-=Step;
        if(S.Minute%5==0&&S.Minute<Dusk)for(auto& L:S.Lands)if(L.Owned)ThinkGuests(*this,L);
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
        Locals(*this,L,H);
        if(H==9&&L.ShipTo>=0&&L.ShipBatch>0&&L.Stocks[L.ShipItem]>=L.ShipBatch+L.Reserve[L.ShipItem])
            Dispatch(L.Id,L.ShipTo,L.ShipItem,L.ShipBatch);
    }
    for(auto* Module:Modules())Module->Hour(*this,H);
    if(H==18)Emit(EHappen::NightFall);
    if(S.Minute>=Dusk)Sunset();
}
void FSim::Sunset()
{
    for(auto& L:S.Lands)if(L.Owned)SettleGuests(*this,L);
    for(auto* Module:Modules())Module->Evening(*this);
    for(auto& L:S.Lands)if(L.Owned)
    {
        CostsToday(L);Life(L);Development(L);PriceEffects(L);
    }
    if(S.Debt>0&&S.Grace==0)Change(Interest,-InterestDue());
    CloseTreasuryEvening(*this);
    for(auto& Land:S.Lands)if(Land.Owned)
    {
        Utilities(Land);
        int Hungry=0;for(const auto& Person:Land.People)Hungry+=Person.Hunger<38;
        if(Land.Thirst>0)Emit(EHappen::Shortage,0,Land.Thirst,0,FIntPoint(-99,-99),Land.Id);
        if(Land.Demand>Land.Power)Emit(EHappen::Shortage,1,Land.Demand-Land.Power,0,FIntPoint(-99,-99),Land.Id);
        if(Land.Waste>55)Emit(EHappen::Shortage,2,Land.Waste,0,FIntPoint(-99,-99),Land.Id);
        if(Hungry>2)Emit(EHappen::Shortage,3,Hungry,0,FIntPoint(-99,-99),Land.Id);
    }
    SettleCommissions();
    SettleCommunityProjects();
    if(S.Grace>0)--S.Grace;
    if(S.Resilience>0)--S.Resilience;
    S.Today.Close=S.Wallet;S.Today.Reserves=S.Treasury.Reserves;S.Today.Population=S.Population();S.Today.Reputation=S.Fame;
    S.History.Insert(S.Today,0); if(S.History.Num()>30)S.History.SetNum(30);
    if(S.Wallet<0)++S.Negative;else S.Negative=0;
    if(S.Negative>=(S.Difficulty==0?10:S.Difficulty==1?7:5)||S.Wallet<-20000) S.Insolvent=1;
    if(S.Insolvent)Emit(EHappen::WentBroke,-1,S.Wallet);
    if(S.Lands[0].Happy()>=70)++S.Outcome[6];
    int Net=S.Today.Net();
    Log(FString::Printf(TEXT("结余 %s%s，人口 %d，游客 %d"),Net>=0?TEXT("+"):TEXT(""),*Tide::Yuan(Net),S.Population(),S.Today.Tourists));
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
    for(auto* Module:Modules())Module->Morning(*this);
    Emit(EHappen::NewDay,S.Weather,S.Day);
    ++Revision;
    NewDay=true;
}
int FSim::Forecast(int Day)const
{
    if(const int Fixed=StormWeather(S,Day);Fixed>=0)return Fixed;
    if(Day<=2)return Day==1?Sunny:Cloudy;
    FRandomStream R(int32(uint32(S.WeatherSeed)+uint32(Day)*2917u));
    const int N=R.RandRange(0,99),Term=((Day-1)/SeasonDays)%4;
    if(Term<2)return N<58?Sunny:N<76?Cloudy:N<88?Showers:N<97?(Term==1?Heat:Sunny):Gale;
    return N<32?Sunny:N<54?Cloudy:N<92?Showers:Gale;
}
bool FSim::Low()const{return Low(S.Local);}
bool FSim::Low(int Island)const
{
    const int T=(S.Minute+(S.Day-1)*49)%720;
    return T>=420&&T<(Island==2&&HasCommunityProject(5)?690:630);
}
FString FSim::TimeText()const {return FString::Printf(TEXT("%02d:%02d"),S.Minute/60,S.Minute%60);}
int FSim::Roll(int Max)
{
    S.Seed=int32(uint32(S.Seed)*1664525u+1013904223u);
    return Max>0?int((uint32(S.Seed)>>8)%uint32(Max)):0;
}
void FSim::Report(const FString& Message,bool Success){Notice=Message;GoodNews=Success;++AlertId;}
void FSim::Log(const FString& Msg,bool Important)
{
    FString Line=FString::Printf(TEXT("第 %d 天  %s"),S.Day,*Msg);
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
        Emit(EHappen::LevelUp,-1,S.Level);
        Log(FString::Printf(TEXT("升到 %d 级，体力已恢复"),S.Level),true);
    }
}
}




