#include "IslandEconomics.h"
#include "IslandShops.h"
#include "IslandStaff.h"
#include "IslandModules.h"
#include "HarborShops.h"
#include "HarborStore.h"
#include "IslandSim.h"
#include "IslandPolitics.h"
#include "IslandTreasury.h"

namespace Tide
{
// Prices are what a guest pays per portion. One stock unit makes several portions, so home-grown goods earn far more
// over the counter than in bulk, as long as somebody walks in to buy them.
const FProduct Products[ProductCount]={
 {TEXT("矿泉水"),Market,3,-1,0,-1,0,1,NeedDrink,1,5,Tag::Cold},
 {TEXT("薯片"),Market,9,-1,0,-1,0,4,NeedEat,1,8,Tag::Kids},
 {TEXT("泡面"),Market,12,-1,0,-1,0,4,NeedEat,2,15,Tag::Meal|Tag::Night},
 {TEXT("水果杯"),Market,26,Melon,15,-1,0,12,NeedEat,3,10,Tag::Cold|Tag::Kids|Tag::Sweet},
 {TEXT("防晒霜"),Market,59,-1,0,-1,0,28,NeedBuy,2,8,Tag::Sun},
 {TEXT("雨伞"),Market,29,-1,0,-1,0,12,NeedBuy,2,8,Tag::Rain},
 {TEXT("面包"),Bakery,24,Flour,20,-1,0,12,NeedEat,3,15,Tag::Morning},
 {TEXT("南瓜派"),Bakery,38,Pumpkin,20,Flour,20,20,NeedEat,4,20,Tag::Sweet|Tag::Photo},
 {TEXT("蓝莓蛋糕"),Bakery,45,Berry,12,Flour,20,22,NeedEat,4,20,Tag::Sweet|Tag::Photo|Tag::Kids},
 {TEXT("珍珠奶茶"),JuiceBar,22,Milk,20,-1,0,8,NeedDrink,3,12,Tag::Kids},
 {TEXT("蓝莓果茶"),JuiceBar,26,Berry,12,-1,0,11,NeedDrink,4,12,Tag::Cold|Tag::Photo},
 {TEXT("柠檬茶"),JuiceBar,20,-1,0,-1,0,5,NeedDrink,2,12,Tag::Cold},
 {TEXT("冰淇淋"),JuiceBar,20,Milk,20,Egg,40,6,NeedDrink,3,12,Tag::Cold|Tag::Kids|Tag::Sweet|Tag::Photo},
 {TEXT("美式"),Cafe,26,-1,0,-1,0,6,NeedDrink,2,30,Tag::Morning},
 {TEXT("拿铁"),Cafe,32,Milk,20,-1,0,9,NeedDrink,3,30,Tag::Morning|Tag::Photo},
 {TEXT("三明治"),Cafe,45,Flour,20,Cheese,25,24,NeedEat,3,25,Tag::Meal|Tag::Morning},
 {TEXT("芝士蛋糕"),Cafe,42,Cheese,25,Egg,30,18,NeedEat,4,30,Tag::Sweet|Tag::Photo},
 {TEXT("烤鱼"),Kitchen,118,Fish,9,-1,0,58,NeedEat,4,45,Tag::Meal},
 {TEXT("清蒸螃蟹"),Kitchen,168,Crab,5,-1,0,98,NeedEat,5,50,Tag::Meal|Tag::Photo},
 {TEXT("海鲜面"),Kitchen,52,Fish,9,Flour,30,24,NeedEat,3,30,Tag::Meal},
 {TEXT("番茄炒蛋"),Kitchen,32,Tomato,12,Egg,12,13,NeedEat,2,30,Tag::Meal|Tag::Kids},
 {TEXT("烤串"),Barbecue,42,-1,0,-1,0,15,NeedEat,4,35,Tag::Meal|Tag::Night},
 {TEXT("烤鱿鱼"),Barbecue,48,Fish,9,-1,0,24,NeedEat,4,35,Tag::Meal|Tag::Night},
 {TEXT("啤酒"),Barbecue,15,-1,0,-1,0,5,NeedDrink,3,30,Tag::Night|Tag::Cold|Tag::Alcohol},
 {TEXT("T 恤"),GiftShop,138,Cloth,10,-1,0,72,NeedBuy,4,12,Tag::Photo},
 {TEXT("露营椅"),GiftShop,329,Chair,5,-1,0,210,NeedBuy,3,12,0},
 {TEXT("贝壳风铃"),GiftShop,69,Shell,5,-1,0,32,NeedBuy,4,12,Tag::Kids|Tag::Photo},
 {TEXT("珍珠项链"),GiftShop,1280,Pearl,2,-1,0,0,NeedBuy,5,20,0},
 {TEXT("蜂蜜"),GiftShop,88,Honey,8,-1,0,52,NeedBuy,3,10,0},
 {TEXT("海鲜酱"),GiftShop,98,Preserve,20,-1,0,58,NeedBuy,3,10,0},
 {TEXT("明信片"),GiftShop,10,-1,0,-1,0,2,NeedBuy,2,10,Tag::Photo},
 {TEXT("租冲浪板"),SurfShop,120,-1,0,-1,0,4,NeedPlay,4,80,Tag::Sun},
 {TEXT("冲浪课"),SurfShop,320,-1,0,-1,0,8,NeedPlay,5,90,Tag::Photo},
 {TEXT("民宿房间"),Inn,480,-1,0,-1,0,40,NeedSleep,4,0,0},
 {TEXT("帐篷"),Camp,180,-1,0,-1,0,12,NeedSleep,3,0,0},
 {TEXT("海景房"),Hotel,880,-1,0,-1,0,110,NeedSleep,5,0,0},
 {TEXT("浴场门票"),Beach,45,-1,0,-1,0,2,NeedPlay,3,90,Tag::Cold|Tag::Kids|Tag::Sun},
 {TEXT("海洋馆门票"),Museum,90,-1,0,-1,0,4,NeedPlay,4,75,Tag::Kids|Tag::Rain|Tag::Photo},
 {TEXT("电影票"),Cinema,50,-1,0,-1,0,4,NeedPlay,3,100,Tag::Night},
 {TEXT("摩天轮"),Ferris,80,-1,0,-1,0,5,NeedPlay,5,25,Tag::Photo|Tag::Night|Tag::Kids},
 {TEXT("出海钓鱼"),Fishery,380,-1,0,-1,0,40,NeedPlay,4,120,Tag::Sun},
 {TEXT("骑电动车"),EbikeDock,10,-1,0,-1,0,1,NeedPlay,2,20,0},
 {TEXT("可乐"),Vending,6,-1,0,-1,0,2,NeedDrink,2,5,Tag::Cold|Tag::Kids},
 {TEXT("椰子水"),Vending,12,-1,0,-1,0,5,NeedDrink,3,8,Tag::Cold|Tag::Photo},
 {TEXT("烤玉米"),Barbecue,12,-1,0,-1,0,3,NeedEat,2,15,Tag::Kids|Tag::Night},
 {TEXT("哈密瓜冰沙"),JuiceBar,22,Melon,20,-1,0,9,NeedDrink,4,12,Tag::Cold|Tag::Sweet|Tag::Kids},
 {TEXT("甜甜圈"),Bakery,18,Flour,20,-1,0,6,NeedEat,2,12,Tag::Sweet|Tag::Kids},
 {TEXT("炸鸡"),Market,35,-1,0,-1,0,14,NeedEat,3,20,Tag::Meal|Tag::Kids|Tag::Night},
 {TEXT("潜水"),DiveShop,420,-1,0,-1,0,30,NeedPlay,5,110,Tag::Sun|Tag::Photo},
 {TEXT("浮潜"),DiveShop,160,-1,0,-1,0,8,NeedPlay,4,70,Tag::Sun|Tag::Kids},
 {TEXT("水上屋"),Overwater,1680,-1,0,-1,0,160,NeedSleep,5,0,0},
 {TEXT("筹码"),Casino,520,-1,0,-1,0,10,NeedPlay,4,90,Tag::Night},
 {TEXT("博物馆门票"),NationalMuseum,50,-1,0,-1,0,2,NeedPlay,3,60,Tag::Rain},
 {TEXT("衣服"),Mall,168,-1,0,-1,0,88,NeedBuy,3,20,0},
 {TEXT("套餐"),Mall,58,-1,0,-1,0,26,NeedEat,3,30,Tag::Meal|Tag::Kids},
 {TEXT("果汁"),Mall,24,-1,0,-1,0,8,NeedDrink,3,12,Tag::Cold|Tag::Kids},
 {TEXT("鲜椰子"),Bazaar,15,Coconuts,6,-1,0,6,NeedDrink,4,10,Tag::Cold|Tag::Photo},
 {TEXT("编织篮"),Bazaar,78,-1,0,-1,0,20,NeedBuy,4,12,Tag::Photo},
 {TEXT("烤芋头"),Bazaar,16,-1,0,-1,0,5,NeedEat,3,12,Tag::Meal},
 {TEXT("拖鞋"),Mall,49,-1,0,-1,0,18,NeedBuy,3,12,Tag::Sun}
};
const TCHAR* NeedNames[CountNeeds]={TEXT("餐饮"),TEXT("饮品"),TEXT("娱乐"),TEXT("景点"),TEXT("购物"),TEXT("住宿"),TEXT("休息")};
const TCHAR* LossNames[CountLosses]={TEXT("排队过久"),TEXT("定价偏高"),TEXT("商品售罄"),TEXT("店铺打烊"),TEXT("品类不符")};
const TCHAR* ShiftNames[CountShifts]={TEXT("8–18 点"),TEXT("14–22 点"),TEXT("8–22 点")};
const TCHAR* PriceNames[5]={TEXT("-20%"),TEXT("-10%"),TEXT("原价"),TEXT("+15%"),TEXT("+35%")};
const double PriceSteps[5]={.8,.9,1.,1.15,1.35};
const FAddOn AddOns[CountAddOns]={
 {TEXT("扫码点单"),TEXT("效率 +40%"),120},
 {TEXT("空调"),TEXT("高温满意度 +"),90},
 {TEXT("外摆座位"),TEXT("效率 +10%"),80},
 {TEXT("氛围灯"),TEXT("夜间满意度 +"),70},
 {TEXT("会员码"),TEXT("国民光顾 +"),60}
};
const FTalent Talents[CountTalents]={
 {TEXT("揽客"),TEXT("进店客流 +")},
 {TEXT("手快"),TEXT("效率 +20%")},
 {TEXT("厨艺"),TEXT("餐饮满意度 +")},
 {TEXT("砍价"),TEXT("进货 −15%")},
 {TEXT("整洁"),TEXT("环境评分 +")},
 {TEXT("维修"),TEXT("维护费 −30%")},
 {TEXT("外语"),TEXT("商务客满意度 +")},
 {TEXT("摄影"),TEXT("店铺人气 +")},
 {TEXT("夜猫子"),TEXT("晚班效率 +15%")},
 {TEXT("教练"),TEXT("可开冲浪课与海钓")}
};
bool Sells(int Kind)
{
    static TArray<bool> Known;
    if(Known.IsEmpty()){Known.Init(false,CountKinds);for(const auto& P:Products)Known[P.Kind]=true;Known[ParcelStation]=true;}
    return Known.IsValidIndex(Kind)&&Known[Kind];
}
bool Lodging(int Kind){return Kind==Inn||Kind==Camp||Kind==Hotel||Kind==Overwater;}
// What survives two days in a van.
static const int Shippable[]={28,29,24,26,7,6,30,25,27};
bool SellsThis(int Kind,int Product)
{
    if(Product<0||Product>=ProductCount)return false;
    if(Kind!=ParcelStation)return Products[Product].Kind==Kind;
    for(int Id:Shippable)if(Id==Product)return true;
    return false;
}
int ShopKindProducts(int Kind,int Index)
{
    if(Kind==ParcelStation)return Index>=0&&Index<int(UE_ARRAY_COUNT(Shippable))?Shippable[Index]:-1;
    for(int I=0;I<ProductCount;++I)if(Products[I].Kind==Kind&&Index--==0)return I;
    return -1;
}
int MenuSlots(const FTIPlace& Place)
{
    int Count=0;while(ShopKindProducts(Place.Kind,Count)>=0)++Count;
    return FMath::Min(Count,(Place.Kind==ParcelStation?3:2)+Place.Level);
}
int BedsIn(const FTIPlace& Place){return Place.Level*(Place.Kind==Inn?6:Place.Kind==Camp?6:Place.Kind==Hotel?20:Place.Kind==Overwater?4:0);}
int Suggest(const FTILand& L,int Need)
{
    static const TArray<int> Options[CountNeeds]={{Kitchen,Bakery,Barbecue},{JuiceBar,Cafe,Vending},{Beach,SurfShop,DiveShop,Museum,Cinema},{PhotoSign,Garden,Duck,Fountain},{GiftShop,Bazaar},{Camp,Inn,Overwater},{Toilet,Park}};
    int Best=-1,Score=INT_MAX;
    const auto& List=Options[FMath::Clamp(Need,0,CountNeeds-1)];
    for(int I=0;I<List.Num();++I)
    {
        int Have=0;for(const auto& B:L.Places)Have+=B.Kind==List[I];
        if(Have*10+I<Score){Score=Have*10+I;Best=List[I];}
    }
    return Best;
}
int TalentOf(const FTIPerson& Person)
{
    static const int Pioneers[6]={TalentCook,TalentCoach,TalentEnglish,TalentFix,TalentVoice,TalentPhoto};
    if(Person.StoryArc>=0&&Person.StoryArc<6)return Pioneers[Person.StoryArc];
    return int((uint32(Person.Id)*2654435761u>>12)%CountTalents);
}
FTIShop* ShopAt(FTISession& S,int Place){return S.Market.Shops.FindByPredicate([&](const auto& Shop){return Shop.Place==Place;});}
const FTIShop* ShopAt(const FTISession& S,int Place){return S.Market.Shops.FindByPredicate([&](const auto& Shop){return Shop.Place==Place;});}
const FTIShop* ShopOf(const FTISession& S,const FTIPlace& Place)
{
    const auto& Shops=S.Market.Shops;
    if(!Shops.IsValidIndex(Place.ShopSlot)||Shops[Place.ShopSlot].Place!=Place.Id)
        Place.ShopSlot=Shops.IndexOfByPredicate([&](const auto& Shop){return Shop.Place==Place.Id;});
    return Shops.IsValidIndex(Place.ShopSlot)?&Shops[Place.ShopSlot]:nullptr;
}
FTIShop* ShopOf(FTISession& S,const FTIPlace& Place){return const_cast<FTIShop*>(ShopOf(static_cast<const FTISession&>(S),Place));}
static bool NeedsCoach(int Product){return Product>=0&&(FCString::Strcmp(Products[Product].Label,TEXT("冲浪课"))==0||FCString::Strcmp(Products[Product].Label,TEXT("出海钓鱼"))==0);}
static int ManagerTalent(const FTILand& L,const FTIShop& Shop)
{
    const auto* Person=Shop.Manager?L.Person(Shop.Manager):nullptr;
    return Person&&Person->Work==Shop.Place&&!Person->Resting?TalentOf(*Person):-1;
}
FTIShop& OpenShop(FSim& G,int Island,const FTIPlace& Place)
{
    if(auto* Known=ShopOf(G.S,Place))return *Known;
    auto& Shop=G.S.Market.Shops.AddDefaulted_GetRef();
    Shop.Place=Place.Id;Shop.Island=Island;
    Shop.Shift=Place.Kind==Kitchen||Place.Kind==Barbecue||Place.Kind==Cinema||Place.Kind==GiftShop?ShiftEvening:ShiftDay; // people buy presents on the way to the boat
    Shop.Larder.Init(0,CountItems);Shop.Rush.Init(0,16);Shop.Today.Lost.Init(0,CountLosses);Shop.Today.Day=G.S.Day;
    if(Place.Kind==Market)Shop.Menu={0,47,2}; // water, fried chicken, noodles
    for(int Index=0;Shop.Menu.Num()<MenuSlots(Place);++Index)
    {
        const int Product=ShopKindProducts(Place.Kind,Index);
        if(Product<0)break;
        if(!NeedsCoach(Product)||Place.Kind==Fishery)Shop.Menu.AddUnique(Product);
    }
    Shop.Sold.Init(0,Shop.Menu.Num());
    return Shop;
}
static void ShiftHours(int Shift,int& From,int& To){From=Shift==ShiftEvening?14:8;To=Shift==ShiftDay?18:22;}
bool OnShift(const FTISession& S,const FTIPlace& Place,int Hour)
{
    if(const auto* Shop=Sells(Place.Kind)&&!Lodging(Place.Kind)?ShopOf(S,Place):nullptr)
    {
        int From,To;ShiftHours(Shop->Shift,From,To);
        return Hour>=From&&Hour<To;
    }
    return Hour>=8&&Hour<17&&Hour!=12;
}
bool Trading(const FSim& G,const FTILand& L,const FTIPlace& Place,int Minute)
{
    if(!Place.Ready()||!Sells(Place.Kind)||Place.Kind==ParcelStation||(Place.Soaked&&!Lodging(Place.Kind))||Burning(G,Place))return false; // parcels are not sold over the counter
    if(Lodging(Place.Kind))return Place.Jobs>0||!Plans[Place.Kind].Jobs;
    if(LawOn(G,LawSunday)&&(G.S.Day-1)%7==6)return false;
    const auto* Shop=ShopOf(G.S,Place);
    if(!Shop)return false;
    if(Shop->Cover>Minute)return true;
    if(Plans[Place.Kind].Jobs==0)return Minute>=7*60&&Minute<22*60;
    if(Place.Kind==Fishery&&(Minute<9*60||Minute>=16*60||G.S.Weather==Gale))return false;
    return Place.Jobs>0&&OnShift(G.S,Place,Minute/60);
}
double ServiceRate(const FSim& G,const FTILand& L,const FTIPlace& Place)
{
    const auto* Shop=ShopOf(G.S,Place);
    if(!Shop)return 0;
    double Rate=Plans[Place.Kind].Jobs==0?40.:0.;
    for(const auto& Person:L.People)if(Person.Work==Place.Id&&!Person.Resting)Rate+=8.+2.*FMath::Clamp((Person.Skill-1)/2,0,4);
    if(!Place.Owner)Rate*=Drive(G);
    if(Plans[Place.Kind].Jobs>1)Rate/=FMath::Sqrt(double(Plans[Place.Kind].Jobs)); // where many work not everybody stands at the counter
    if(Shop->Cover>G.S.Minute)Rate+=Shop->Help;
    if(Place.Kind==Beach||Place.Kind==Museum||Place.Kind==Ferris||Place.Kind==Cinema)Rate*=4.; // tickets go quickly
    Rate*=1.+.2*(Place.Level-1);
    if(Shop->AddOns&1<<AddScan)Rate*=1.4;
    if(Shop->AddOns&1<<AddSeats)Rate*=1.1;
    const int Talent=ManagerTalent(L,*Shop);
    if(Talent==TalentFast)Rate*=1.2;
    if(Talent==TalentNight&&G.S.Minute>=18*60)Rate*=1.15;
    if(L.Demand>L.Power)Rate*=.7;
    return Rate*FMath::Max(0.,1.+G.Bonus(EBonus::Service,-1,L.Id));
}
int PriceOf(const FTIShop& Shop,int Product)
{
    if(Product<0||Product>=ProductCount)return 0;
    return FMath::Max(1,FMath::RoundToInt((Products[Product].Price+Shop.Extra)*PriceSteps[FMath::Clamp(Shop.Step,0,4)]*(100-Shop.Cut)/100.*Shop.Tag*.001));
}
static int Available(const FTILand& L,const FTIShop& Shop,int Item,int Per)
{
    if(Item<0)return MAX_int32;
    return (Shop.Larder.IsValidIndex(Item)?Shop.Larder[Item]:0)+FMath::Max(0,L.Stocks[Item]-L.Reserve[Item])*Per;
}
int PortionsLeft(const FTILand& L,const FTIShop& Shop,int Product)
{
    const auto& P=Products[Product];
    if(P.ItemA<0)return 0;
    return FMath::Min(Available(L,Shop,P.ItemA,P.PerA),Available(L,Shop,P.ItemB,P.PerB));
}
bool CanServe(const FTILand& L,const FTIShop& Shop,int Product)
{
    if(Product<0||Product>=ProductCount)return false;
    const auto& P=Products[Product];
    if(NeedsCoach(Product)&&P.Kind!=Fishery&&ManagerTalent(L,Shop)!=TalentCoach)return false;
    if(P.ItemA<0)return true;
    return PortionsLeft(L,Shop,Product)>0||(Shop.AutoBuy&&P.BuyIn>0);
}
static void Draw(FSim& G,FTILand& L,FTIShop& Shop,int Item,int Per,int Portions)
{
    if(Item<0)return;
    while(Shop.Larder[Item]<Portions&&L.Stocks[Item]>0){--L.Stocks[Item];Shop.Larder[Item]+=Per;Buyout(G,Item,1);}
    Shop.Larder[Item]=FMath::Max(0,Shop.Larder[Item]-Portions);
}
bool Ingredients(FSim& G,FTILand& L,FTIShop& Shop,int Product,int Portions)
{
    const auto& P=Products[Product];
    if(P.ItemA>=0&&PortionsLeft(L,Shop,Product)>=Portions)
    {
        Draw(G,L,Shop,P.ItemA,P.PerA,Portions);Draw(G,L,Shop,P.ItemB,P.PerB,Portions);
        if(const auto* Place=L.ById(Shop.Place);Place&&Place->Private())
        {
            const int Fee=FMath::RoundToInt32((FarmGate(G,P.ItemA)/FMath::Max(1,P.PerA)+(P.ItemB>=0?FarmGate(G,P.ItemB)/FMath::Max(1,P.PerB):0.))*10.*Portions);Shop.Local+=Fee;Shop.Today.Bought+=Fee;
        }
        return true;
    }
    const double Rate=ManagerTalent(L,Shop)==TalentHaggle?.85:1.;
    const int Cost=FMath::CeilToInt(P.BuyIn*Portions*Rate*FMath::Clamp(1.-G.Bonus(EBonus::BuyDiscount,-1,L.Id),.4,1.)*FMath::Clamp(1.+G.Bonus(EBonus::SupplyCost),.6,4.));
    Shop.Due+=Cost;Shop.Today.Bought+=Cost;
    return false;
}
void Ring(FSim& G,FTILand& L,FTIShop& Shop,int Product,int Portions,int Yuan)
{
    Shop.Till+=Yuan;Shop.Today.Revenue+=Yuan;Shop.Today.Served+=Portions;
    const int Slot=Shop.Menu.Find(Product);
    if(Shop.Sold.IsValidIndex(Slot))Shop.Sold[Slot]+=Portions;
    const int Hour=G.S.Minute/60-6;
    if(Shop.Rush.IsValidIndex(Hour))Shop.Rush[Hour]+=Portions;
    if(auto* Place=L.ById(Shop.Place))Place->Customer+=Portions;
    if(Products[Product].Need==NeedEat)L.FoodSold+=Portions;
}
void Lose(FSim& G,FTILand& L,FTIShop& Shop,int Reason)
{
    (void)G;(void)L;
    if(Shop.Today.Lost.Num()!=CountLosses)Shop.Today.Lost.SetNumZeroed(CountLosses);
    ++Shop.Today.Lost[Reason];
}
void RateShop(FTIShop& Shop,double Stars)
{
    const int Weight=FMath::Min(Shop.Rated,24);
    Shop.Stars=FMath::RoundToInt((double(Shop.Stars)*Weight+FMath::Clamp(Stars,1.,5.)*100.)/(Weight+1));
    ++Shop.Rated;
}
int QueueAt(const FSim& G,int Place)
{
    int People=0;
    for(const auto& Guest:G.S.VisitorBook.Guests)if(Guest.Place==Place&&Guest.State==GuestQueue)People+=Guest.Size;
    return People;
}

// Player decisions
static FTIShop* Own(FSim& G,int Id,FTIPlace*& Place)
{
    Place=G.Here().ById(Id);
    if(!Place||!Sells(Place->Kind)){G.Fail(TEXT("不是店铺"));return nullptr;}
    if(Place->Owner){G.Fail(TEXT("私有店铺"));return nullptr;}
    if(Place->Hours>0&&!Place->Upgrade){G.Fail(TEXT("施工中"));return nullptr;}
    return &OpenShop(G,G.S.Local,*Place);
}
bool SetPrice(FSim& G,int Id,int Step)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(Step>StepCap(G))return G.Fail(TEXT("超出限价"));
    Shop->Step=FMath::Clamp(Step,0,4);
    static const TCHAR* Says[5]={TEXT("价格 −20%"),TEXT("价格 −10%"),TEXT("恢复原价"),TEXT("价格 +15%"),TEXT("价格 +35%")};
    G.Report(Says[Shop->Step]);++G.Revision;return true;
}
bool SetShift(FSim& G,int Id,int Shift)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(Lodging(Place->Kind))return G.Fail(TEXT("全天营业"));
    Shop->Shift=(Shift%CountShifts+CountShifts)%CountShifts;
    G.Report(FString(TEXT("营业时间 "))+ShiftNames[Shop->Shift]);
    ++G.Revision;return true;
}
bool ToggleProduct(FSim& G,int Id,int Product)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(Product<0||Product>=ProductCount||!SellsThis(Place->Kind,Product))return G.Fail(TEXT("无法上架"));
    const int At=Shop->Menu.Find(Product);
    if(At!=INDEX_NONE)
    {
        if(Shop->Menu.Num()==1)return G.Fail(TEXT("至少保留一项"));
        Shop->Menu.RemoveAt(At);if(Shop->Sold.IsValidIndex(At))Shop->Sold.RemoveAt(At);
        if(Shop->Basket.IsValidIndex(At))Shop->Basket.RemoveAt(At);
        if(Shop->Special==Product)Shop->Special=-1;
        G.Report(FString(Products[Product].Label)+TEXT("已下架"));++G.Revision;return true;
    }
    if(Shop->Menu.Num()>=MenuSlots(*Place))return G.Fail(FString::Printf(TEXT("菜单已满 %d"),MenuSlots(*Place)));
    if(NeedsCoach(Product)&&Product!=ShopKindProducts(Fishery,0)&&ManagerTalent(G.Here(),*Shop)!=TalentCoach)return G.Fail(TEXT("需要教练当店长"));
    Shop->Menu.Add(Product);Shop->Sold.SetNumZeroed(Shop->Menu.Num());
    G.Report(FString(Products[Product].Label)+TEXT("已上架"));++G.Revision;return true;
}
bool SetSpecial(FSim& G,int Id,int Product)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(!Shop->Menu.Contains(Product))return G.Fail(TEXT("未上架"));
    Shop->Special=Shop->Special==Product?-1:Product;
    G.Report(Shop->Special<0?FString(TEXT("已取消招牌")):FString(TEXT("招牌  "))+Products[Product].Label);++G.Revision;return true;
}
bool SetManager(FSim& G,int Id,int Person)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(Person!=Shop->Manager)if(auto* Before=G.Here().Person(Shop->Manager);Before&&Before->Post==Id)Before->Post=0;
    if(!Person){Shop->Manager=0;G.Report(TEXT("店长已卸任"));++G.Revision;return true;}
    auto* Who=G.Here().Person(Person);
    if(!Who||!Who->Adult())return G.Fail(TEXT("无法任命"));
    for(auto& Other:G.S.Market.Shops)if(Other.Manager==Person)Other.Manager=0;
    Shop->Manager=Person;
    // The new manager starts working here at once. Whoever is let go looks for something else in the morning.
    if(Who->Work!=Id)
    {
        if(auto* Before=G.Here().ById(Who->Work);Before&&!Who->Resting)Before->Jobs=FMath::Max(0,Before->Jobs-1);
        if(Place->Jobs>=Place->JobSlots())for(auto& Staff:G.Here().People)if(Staff.Work==Id&&Staff.Id!=Person&&!Staff.Resting){Staff.Work=0;Staff.Wage=0;--Place->Jobs;break;}
        Who->Work=Id;Who->Wage=PayOf(G.Here(),*Who);Who->Resting=OnLeave(*Who,G.S.Day);Place->Jobs+=!Who->Resting;
    }
    Who->Post=Id;
    G.Report(TEXT("店长  ")+Who->Name);++G.Revision;return true;
}
bool InstallAddOn(FSim& G,int Id,int AddOn)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    if(AddOn<0||AddOn>=CountAddOns)return false;
    if(Shop->AddOns&1<<AddOn)return G.Fail(TEXT("已安装"));
    if(!G.CanPay(AddOns[AddOn].Cost))return false;
    G.Change(Construction,-AddOns[AddOn].Cost);Shop->AddOns|=1<<AddOn;
    G.Report(FString(AddOns[AddOn].Label)+TEXT("  ")+AddOns[AddOn].Info);++G.Revision;++G.SceneRevision;return true;
}
bool SetAutoBuy(FSim& G,int Id,bool On)
{
    FTIPlace* Place;auto* Shop=Own(G,Id,Place);if(!Shop)return false;
    Shop->AutoBuy=On;G.Report(On?TEXT("自动进货已开启"):TEXT("自动进货已关闭"));++G.Revision;return true;
}

struct FShopModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Shops");}
    void Tick(AIslandCaptain& P,float)override{Harbor::StoreTick(P);}
    static void Sync(FSim& G)
    {
        // Every selling place has a record, and records never outlive their place.
        auto& Shops=G.S.Market.Shops;
        for(auto& L:G.S.Lands)if(L.Owned)for(const auto& B:L.Places)if(Sells(B.Kind))OpenShop(G,L.Id,B);
        Shops.RemoveAll([&](const FTIShop& Shop)
        {
            const auto* Place=G.S.Lands.IsValidIndex(Shop.Island)?G.S.Lands[Shop.Island].ById(Shop.Place):nullptr;
            return !Place||!Sells(Place->Kind);
        });
        for(auto& Shop:Shops)
        {
            Shop.Larder.SetNumZeroed(CountItems);Shop.Rush.SetNumZeroed(16);Shop.Today.Lost.SetNumZeroed(CountLosses);Shop.Sold.SetNumZeroed(Shop.Menu.Num());
            if(Shop.Manager&&!G.S.Lands[Shop.Island].Person(Shop.Manager))Shop.Manager=0;
        }
        for(auto* Days:{&G.S.Market.Today,&G.S.Market.Last})
        {
            Days->SetNum(Islands);
            for(auto& Day:*Days){Day.Unmet.SetNumZeroed(CountNeeds);Day.Causes.SetNumZeroed(CountNeeds*CountCauses);}
        }
    }
    static void Bank(FSim& G)
    {
        for(auto& Shop:G.S.Market.Shops)
        {
            auto& L=G.S.Lands[Shop.Island];
            const auto* Place=L.ById(Shop.Place);if(!Place)continue;
            const int Taken=Shop.Till/10,Owed=Shop.Due/10,Foreign0=FMath::Min(Taken,Shop.Abroad/10);
            Shop.Till-=Taken*10;Shop.Due-=Owed*10;Shop.Abroad=FMath::Max(0,Shop.Abroad-Foreign0*10);
            if(Owed)G.S.Treasury.Consumed+=Owed*7/10;
            if(Place->Private())
            {
                // The books of a private shop are its own. The central bank takes the dollars and hands out our money for them.
                const int Ours=Shop.Local/10;Shop.Local-=Ours*10;Earn(G,Place->Id,Taken);Spend(G,Place->Id,Owed+Ours);if(Ours)G.Change(Sales,Ours);
                if(Foreign0)EarnAbroad(G,DollarGuests,Foreign0);G.S.Today.Made+=Taken;
                if(Owed)Across(G,Costs,-Owed);
                continue;
            }
            if(Foreign0)G.Change(Guests,Foreign0);
            if(Taken>Foreign0){G.Change(Sales,Taken-Foreign0);G.S.TotalSold+=Taken-Foreign0;}
            if(Owed)G.Change(Costs,-Owed);
        }
    }
    void Begin(FSim& G)override{Sync(G);}
    void Hour(FSim& G,int Hour)override
    {
        (void)Hour;Bank(G);
    }
    void Evening(FSim& G)override
    {
        Sync(G);Bank(G);
        for(auto& Shop:G.S.Market.Shops)
        {
            auto& L=G.S.Lands[Shop.Island];const auto* Place=L.ById(Shop.Place);if(!Place)continue;
            const int Talent=ManagerTalent(L,Shop);
            Shop.Today.Wages=0;
            for(const auto& Person:L.People)if(Person.Work==Shop.Place)Shop.Today.Wages+=Person.Wage*(Shop.Shift==ShiftAll&&!Lodging(Place->Kind)?15:10);
            Shop.Today.Upkeep=Place->Ready()?Plans[Place->Kind].Upkeep*Place->Level*G.S.Treasury.Prices/100:0;
            if(Talent==TalentPhoto&&Shop.Today.Served>=25&&G.Roll(100)<45)G.Award(0,1);
        }
    }
    void Morning(FSim& G)override
    {
        Sync(G);
        for(auto& Shop:G.S.Market.Shops)
        {
            Shop.Past.Insert(Shop.Today,0);if(Shop.Past.Num()>14)Shop.Past.SetNum(14);
            Shop.Today=FTIShopDay();Shop.Today.Day=G.S.Day;Shop.Today.Lost.Init(0,CountLosses);
            Shop.Tag=G.S.Treasury.Prices;Shop.Sold.Init(0,Shop.Menu.Num());Shop.Before=Shop.Rush;Shop.Rush.Init(0,16);Shop.Credit=0;Shop.Cover=0;
            if(auto* Place=G.S.Lands[Shop.Island].ById(Shop.Place))Place->Customer=0;
        }
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::ShopCommand(P,Command,A,B);}
    void Signs(AHarborHUD& UI)override{Harbor::ShopSigns(UI);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::ShopPages(UI,Page);}
    void React(FSim& G,const FTideEvent& E)override
    {
        if(E.Kind==EHappen::BuildDone||E.Kind==EHappen::Demolished||E.Kind==EHappen::Travelled)Sync(G);
    }
    bool Valid(const FTISession& S)const override
    {
        TSet<int> Places;
        for(const auto& Shop:S.Market.Shops)
        {
            if(!S.Lands.IsValidIndex(Shop.Island)||Places.Contains(Shop.Place)||Shop.Step<0||Shop.Step>4||Shop.Shift<0||Shop.Shift>=CountShifts)return false;
            if(Shop.Special>=ProductCount||Shop.Till<0||Shop.Due<0||Shop.Stars<0||Shop.Stars>500||Shop.Menu.Num()>8||Shop.Cut<0||Shop.Cut>60||Shop.Extra<0||Shop.Extra>500||Shop.Basket.Num()>8)return false;
            for(int Product:Shop.Menu)if(Product<0||Product>=ProductCount)return false;
            for(int Left:Shop.Larder)if(Left<0||Left>1000)return false;
            Places.Add(Shop.Place);
        }
        return true;
    }
};
FModule& ShopModule()
{
    static FShopModule Module;
    return Module;
}
}
