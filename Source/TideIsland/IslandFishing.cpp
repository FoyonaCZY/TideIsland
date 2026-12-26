#include "IslandFishing.h"
#include "IslandFishModels.h"
#include "HarborFishing.h"
#include "HarborHUD.h"
#include "IslandGroup.h"
#include "IslandHarbour.h"
#include "IslandModules.h"
#include "IslandSim.h"

namespace Tide
{
// Seasons: 1 spring 2 summer 4 autumn 8 winter. Skies: 1 sunny 2 cloudy 4 rain 8 heat 16 gale. Isles: 1 2 4.
static const FFishInfo Species[]={
    {TEXT("鲻鱼"),15,6,22,31,7,FromShore|FromPier|FromSchool,250,550,150,0,EFight::Steady,0x6d7f86,0xdfe5de,TEXT("到处都是它。")},
    {TEXT("青占鱼"),7,6,18,31,7,FromPier|FromSchool|FromDeep,220,420,160,0,EFight::Darting,0x2f6f7d,0xe6ebe3,TEXT("赶紧吃，这鱼过半天就不新鲜了。")},
    {TEXT("沙丁鱼"),6,6,22,31,7,FromSchool,120,230,100,0,EFight::Darting,0x4a7f99,0xe9eee8,TEXT("小归小，炸一盘下酒正好。")},
    {TEXT("海鲶鱼"),15,18,22,31,7,FromShore,250,600,140,0,EFight::Bulldog,0x5d5a52,0xd8d2c0,TEXT("小心刺，扎一下肿三天。")},
    {TEXT("剥皮鱼"),12,6,22,31,7,FromPier|FromSchool,150,320,170,0,EFight::Steady,0x8c8560,0xd7cfa4,TEXT("皮一撕就掉，省事。")},
    {TEXT("小黄鱼"),9,6,22,31,7,FromPier|FromSchool,130,260,260,1,EFight::Steady,0xb99a45,0xf2d774,TEXT("干煎，少放盐。")},
    {TEXT("鲈鱼"),13,6,12,31,7,FromShore|FromPier,350,900,400,1,EFight::Jumper,0x6a7a70,0xe4e6d8,TEXT("这条够两家人吃。")},
    {TEXT("黑鲷"),11,6,22,31,7,FromShore,220,480,420,1,EFight::Bulldog,0x3f474b,0xaab0ab,TEXT("劲儿真大，差点把竿子拽走。")},
    {TEXT("带鱼"),14,17,22,31,7,FromDeep|FromSchool,600,1400,360,1,EFight::Diving,0xaebcc4,0xeef2f2,TEXT("看着像条皮带。")},
    {TEXT("鲳鱼"),3,6,22,31,7,FromPier|FromSchool|FromDeep,180,380,380,1,EFight::Steady,0x9fb0b8,0xf0f3f0,TEXT("没什么刺，给小孩吃正好。")},
    {TEXT("比目鱼"),9,6,22,31,7,FromShore,250,600,370,1,EFight::DeadWeight,0x8a7450,0xece2c8,TEXT("两只眼长一边，看着就不老实。")},
    {TEXT("鳗鱼"),6,18,22,31,7,FromShore|FromPier,400,1000,520,2,EFight::Diving,0x4d4a3c,0xcfc79f,TEXT("滑得抓不住，拿毛巾裹。")},
    {TEXT("河豚"),1,6,22,31,7,FromShore|FromPier,150,350,220,1,EFight::DeadWeight,0x6b6a3f,0xf6efd2,TEXT("有毒！别吃！听见没有！")},
    {TEXT("鱿鱼"),6,18,22,31,7,FromDeep|FromPier,200,500,350,1,EFight::Darting,0xc98a86,0xf3ddd2,TEXT("喷了我一脸墨。")},
    {TEXT("墨鱼"),3,6,22,31,7,FromShore|FromSchool,180,400,330,1,EFight::DeadWeight,0x8d6f55,0xe9d9bf,TEXT("打丸子用，一条能打一盆。")},
    {TEXT("章鱼"),15,17,22,31,5,FromShore,300,900,500,2,EFight::Bulldog,0xa3523f,0xdfa287,TEXT("它刚才在拧桶盖。")},
    {TEXT("皮皮虾"),3,6,22,31,7,FromShore,100,200,280,1,EFight::Darting,0x9a8d6b,0xd9cba0,TEXT("挑母的，有籽。")},
    {TEXT("梭子蟹"),4,6,22,31,7,FromShore|FromPier,120,220,560,2,EFight::Bulldog,0x5b7a72,0xe7dcc4,TEXT("绳子绑紧，我手上这道就是它夹的。")},
    {TEXT("马鲛鱼"),1,6,14,31,7,FromDeep|FromSchool,450,1100,680,2,EFight::Darting,0x35606f,0xe3e8e4,TEXT("送老丈人的鱼，懂吧。")},
    {TEXT("石斑鱼"),6,6,22,31,5,FromDeep|FromShore,300,850,370,1,EFight::Diving,0x7b4a35,0xd8a77f,TEXT("饭店一条卖三百八。")},
    {TEXT("真鲷"),9,6,22,31,7,FromDeep,300,750,640,2,EFight::Jumper,0xc9605a,0xf4c9ba,TEXT("谁家办喜事？这条我留着。")},
    {TEXT("老板鱼"),12,6,22,31,7,FromDeep,400,900,480,2,EFight::DeadWeight,0x74664f,0xe6dcc2,TEXT("学名孔鳐，摊平了像把大蒲扇。")},
    {TEXT("大黄鱼"),9,6,22,31,7,FromDeep,350,700,1900,3,EFight::Steady,0xc58f28,0xffd95c,TEXT("野生的！这一条顶别人一桶！")},
    {TEXT("龙虾"),2,6,22,31,4,FromShore,220,450,1500,3,EFight::Bulldog,0x8f2f2a,0xd9785a,TEXT("须子别碰断，断了卖不上价。")},
    {TEXT("飞鱼"),2,6,18,9,6,FromDeep,200,380,540,2,EFight::Jumper,0x2c5f93,0xdfe9ee,TEXT("它自己蹦上来的，不算你钓的。")},
    {TEXT("金枪鱼"),6,6,14,31,6,FromDeep,700,1800,3800,3,EFight::Darting,0x22405c,0xd5dde0,TEXT("我出海都没钓着过，你站岸上钓的？")},
    {TEXT("翻车鱼"),2,8,17,9,7,FromDeep,800,1700,1600,3,EFight::DeadWeight,0x7c8890,0xc9d0d0,TEXT("它后半截呢？")},
    {TEXT("一米二的鱼"),15,18,22,4,1,FromDeep,1200,1200,8800,4,EFight::Bulldog,0x2b3f52,0xe9d08a,TEXT("我就说有吧。")},
    {TEXT("拖鞋"),15,6,22,31,7,AnyWater,240,270,10,5,EFight::DeadWeight,0x3d7fc4,0xe9e3d0,TEXT("左脚的。")},
    {TEXT("破渔网"),15,6,22,31,7,AnyWater,400,900,20,5,EFight::DeadWeight,0x3e8f6b,0x8fc4a8,TEXT("谁扔的？")},
    {TEXT("半截钓竿"),15,6,22,31,7,AnyWater,500,900,30,5,EFight::DeadWeight,0x9b6f3f,0xd8b483,TEXT("看来有人在这儿钓得不太顺。")},
    {TEXT("塑料桶"),15,6,22,31,7,AnyWater,280,320,40,5,EFight::DeadWeight,0xd8453b,0xf0a090,TEXT("没破，拿回去装水。")}
};
int FishKinds(){return UE_ARRAY_COUNT(Species);}
const FFishInfo& FishInfo(int Index){return Species[FMath::Clamp(Index,0,int(UE_ARRAY_COUNT(Species))-1)];}

// Each time a little longer than the last, and always about the same fish.
const int BigHintAt[BigHints]={0,24,44,64,82};
const TCHAR* BigHint[BigHints]={
    TEXT("一米二。真有。"),
    TEXT("就在咱岛边上，我见过两回。橘子岛、螃蟹岛没有，别白跑。"),
    TEXT("两回都下着雨。天一晴它就不露头，我不信邪，大太阳底下蹲了四天，晒脱一层皮。"),
    TEXT("都是晚上六点以后，灯刚亮那会儿。它不靠岸，你站沙滩上够不着，得上栈道。白天去的都空着手回来，包括我。"),
    TEXT("站栈道上，抛到最远，水颜色深的那块。头一竿不来就再抛，三四竿准有。它劲大，一犟犟半天，线别绷死。我断过三根，钩还在它嘴上呢，这事桂香不知道。")
};

// ---- the sea
FVector2D Seaward(int Island,FVector2D P)
{
    constexpr double E=.35; // wide enough to look past small bays
    const FVector2D D(Coast(Island,P-FVector2D(E,0))-Coast(Island,P+FVector2D(E,0)),Coast(Island,P-FVector2D(0,E))-Coast(Island,P+FVector2D(0,E)));
    const double Long=D.Size();return Long>1e-6?D/Long:FVector2D(-1,0);
}
// Concrete and boards that the harbour has put into the water, see QuayWorks and Pontoon in IslandHarbour.cpp.
static bool Decked(const FTILand& L,FVector2D At)
{
    static Clay::Harbour::FLayout Ports[Islands];static uint32 Keys[Islands]={};const int I=FMath::Clamp(L.Id,0,Islands-1);
    uint32 Key=HashCombineFast(uint32(L.Dock.X+500),uint32(L.Dock.Y+900));for(const auto& B:L.Places)Key=HashCombineFast(Key,uint32((B.Cell.X+200)*2000+B.Cell.Y+500)*128u+uint32(B.Kind)*2u+uint32(B.Ready()));
    if(Key!=Keys[I]){Keys[I]=Key;Ports[I]=Clay::Harbour::Layout(L,I);}
    const auto& Plan=Ports[I];const FVector Q(At.X*Unit,At.Y*Unit,0),A=Plan.Berth.Frame().InverseTransformPosition(Q);FVector B=Plan.Quay.Frame().InverseTransformPosition(Q);B.Y*=Plan.Side;
    auto In=[](const FVector& P,double X0,double X1,double Y0,double Y1){return P.X>X0-16&&P.X<X1+16&&P.Y>Y0-16&&P.Y<Y1+16;};
    return In(A,-672,-330,-466,466)||In(A,-345,Plan.Gate,-74,74)||In(B,-975,60,-375,715)||In(B,30,255,30,310)||In(B,-1980,-925,-575,-315)||In(B,-2140,-1700,-2130,-315);
}
bool Wet(const FTILand& L,FVector2D At)
{
    if(Coast(L.Id,At)>-.10||Decked(L,At))return false;
    if(const auto* B=L.At(Cell(At));B&&B->Ready()&&!IsRoad(B->Kind))return false;
    return true;
}
double WaterEdge(const FTILand& L,FVector2D From,double Angle,double Start,double Most,bool Ends,double Off)
{
    const FVector2D Way(FMath::Cos(Angle),FMath::Sin(Angle));
    for(double D=Start;D<=Most;D+=.05){const FVector2D Q=From+Way*D;if((Wet(L,Q)&&Coast(L.Id,Q)<-Off)!=Ends)return D;}
    return Ends?Most:-1;
}
FVector2D SchoolAt(const FTILand& L,const FTINode& Pool,double Time)
{
    // Straight out from the sign, or as close to that as the harbour leaves room for.
    struct FHaunt {uint32 Key=0;FVector2D At=FVector2D::ZeroVector,Side=FVector2D::ZeroVector;};static TMap<int,FHaunt> Known;
    const int Id=L.Id*100000+(Pool.Cell.X+150)*300+Pool.Cell.Y+150;const uint32 Key=uint32(L.Places.Num()*7+L.Dock.X)+1;auto& H=Known.FindOrAdd(Id);
    if(H.Key!=Key)
    {
        H.Key=Key;const FVector2D Base=Pt(Pool.Cell),Out=Seaward(L.Id,Base);double Best=-1e9;H.At=Base+Out*2.;
        for(int I=-8;I<=8;++I)for(double D=.8;D<3.6;D+=.2)
        {
            const double A=I*.14;const FVector2D Way(Out.X*FMath::Cos(A)-Out.Y*FMath::Sin(A),Out.X*FMath::Sin(A)+Out.Y*FMath::Cos(A)),Q=Base+Way*D;const double Depth=Coast(L.Id,Q);if(Depth>-.75||Depth<-1.9)continue;
            int Free=0;for(int K=0;K<8;++K)Free+=Wet(L,Q+FVector2D(FMath::Cos(K*PI*.25),FMath::Sin(K*PI*.25))*.5);
            const double Score=Free*1.5-FMath::Abs(Depth+1.25)*3-FMath::Abs(A)*2.2-D*.5;if(Score>Best){Best=Score;H.At=Q;}
        }
        const FVector2D W=Seaward(L.Id,H.At);H.Side=FVector2D(-W.Y,W.X);
    }
    const double Turn=Time*.11+Pool.Variant*1.7+Pool.Cell.X;return H.At+H.Side*(.24*FMath::Sin(Turn))+FVector2D(H.Side.Y,-H.Side.X)*(.09*FMath::Sin(Turn*1.7));
}
bool OnPier(const FTILand& L,FVector2D Stand)
{
    for(const auto& B:L.Places)if(B.Ready()&&(B.Kind==Pier||B.Kind==Fishery||B.Kind==Station))
    {
        const FVector2D D=Stand-Pt(B.Cell);
        if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<(B.Kind==Pier?.62:.85))return true;
    }
    return false;
}
uint8 WaterAt(const FTILand& L,FVector2D Stand,FVector2D Landing,double Time)
{
    if(!Wet(L,Landing))return 0;
    for(const auto& N:L.Nodes)if(N.Kind==Pool&&(SchoolAt(L,N,Time)-Landing).SizeSquared()<.45*.45)return FromSchool;
    if(Coast(L.Id,Landing)<-2.05)return FromDeep;
    return OnPier(L,Stand)?FromPier:FromShore;
}
const TCHAR* WaterName(uint8 Water)
{
    return Water&FromSchool?TEXT("鱼群"):Water&FromDeep?TEXT("深水"):Water&FromPier?TEXT("栈道边"):Water&FromShore?TEXT("岸边"):TEXT("沙滩");
}

// ---- what bites
bool Bites(const FSim& G,int Index,uint8 Water,bool Pier)
{
    const auto& F=FishInfo(Index);const int Hour=G.S.Minute/60;
    if(Index==BigOne&&!Pier)return false;
    return (F.Water&Water)!=0&&(F.Seasons&1<<G.S.Crops())&&(F.Skies&1<<FMath::Clamp(G.S.Weather,0,4))&&(F.Isles&1<<G.S.Local)&&Hour>=F.From&&Hour<F.Until;
}
static double Fortune(const FSim& G)
{
    return G.S.Rod*.7+FMath::Min(4,G.S.Fishing.Freed)*.8+(G.S.Local==2?.8:0.)+G.Bonus(EBonus::FishLuck);
}
FHooked PickFish(FSim& G,uint8 Water,bool Pier)
{
    auto& F=G.S.Fishing;const double Luck=Fortune(G)+(Water==FromSchool?.8:0.);FHooked Out;
    // The fish of 1.2 metres does not need many tries once somebody has understood where, when and in what weather.
    if(Bites(G,BigOne,Water,Pier))
    {
        const bool Known=F.Caught.IsValidIndex(BigOne)&&F.Caught[BigOne]>0;
        if(int(G.Roll(100))<(Known?6:F.Near>=3?100:24+F.Near*14)){F.Near=0;Out.Species=BigOne;Out.Length=FishInfo(BigOne).Large;return Out;}
        ++F.Near;
    }
    static const double Share[]={100,46,19,5.5,0,0};
    const bool Beginner=F.Fights<2; // something easy to learn on
    double Weights[UE_ARRAY_COUNT(Species)]={},Total=0;
    for(int I=0;I<RealFish;++I)if(I!=BigOne&&Bites(G,I,Water,Pier))
    {
        const auto& X=Species[I];
        double W=Share[X.Rarity]*(1.+Luck*.11*X.Rarity);
        if(F.Caught.IsValidIndex(I)&&!F.Caught[I])W*=1.6; // the log should fill up
        if(Beginner&&(X.Rarity>1||X.Fight!=EFight::Steady))W*=.02;
        Weights[I]=W;Total+=W;
    }
    if(!Beginner)
    {
        const double Junk=FMath::Max(1.,Total*(.055-.005*FMath::Min(6.,Luck)))/(FishKinds()-RealFish);
        for(int I=RealFish;I<FishKinds();++I){Weights[I]=Junk;Total+=Junk;}
    }
    else if(Total<=0){Weights[0]=Total=1;}
    double Dice=G.Roll(100000)*Total/100000.;
    for(int I=0;I<FishKinds();++I)if(Weights[I]>0){Out.Species=I;Dice-=Weights[I];if(Dice<0)break;}
    // Most are of ordinary size. Luck pushes a little, and a really big one stays rare.
    const auto& X=Species[Out.Species];
    double T=(G.Roll(1000)+G.Roll(1000))/2000.;
    if(Beginner)T=.35+T*.3;
    T=FMath::Pow(T,1./(1.+.05*Luck));
    Out.Length=FMath::RoundToInt((X.Small+(X.Large-X.Small)*T)/10.)*10;
    return Out;
}
double Averaged(int Index,int Length){const auto& F=FishInfo(Index);return Length*2./FMath::Max(1,F.Small+F.Large);}
int FishYuan(int Index,int Length)
{
    const auto& F=FishInfo(Index);if(IsRubbish(Index))return F.Price;
    return FMath::Max(1,FMath::RoundToInt(F.Price*FMath::Clamp(FMath::Pow(Averaged(Index,Length),2.1),.4,2.6)/10.))*10;
}
int FishYuanNow(const FSim& G,int Index,int Length,int Day,int Before)
{
    const auto& F=G.S.Fishing;const int Same=Before+(F.Sold.IsValidIndex(Index)?F.Sold[Index]:0);
    const double Fresh=1.-.15*FMath::Clamp(G.S.Day-Day,0,3),Rare=1.-.08*FMath::Min(5,Same);
    return FMath::Max(1,FMath::RoundToInt(FishYuan(Index,Length)*(IsRubbish(Index)?1.:Fresh*Rare)/10.))*10;
}
int FishGoods(int Index,int Length,int& Item)
{
    Item=Fish;
    if(IsRubbish(Index)||Index==12){Item=-1;return 0;} // nobody cooks a puffer
    if(Index==16||Index==17||Index==23){Item=Crab;return Index==16?1:Index==17?1+int(Length>=170):2+int(Length>=340);}
    // Long thin ones have less on the bones.
    const double Meat=Length*(Index==8||Index==11?.55:Index==25||Index==26?1.25:1.);
    return 1+int(Meat>=420)+int(Meat>=700)+int(Meat>=1000)+int(Meat>=1500);
}
FString FishSize(int Length)
{
    if(Length>=1000)return FString::Printf(TEXT("%d.%02d 米"),Length/1000,(Length%1000)/10);
    return FString::Printf(TEXT("%d 厘米"),FMath::RoundToInt32(Length*.1));
}

// ---- after landing
FLanded LandFish(FSim& G,FHooked Hooked,int Rating,FIntPoint Spot)
{
    FLanded Out;auto& S=G.S;auto& F=S.Fishing;auto& L=G.Here();
    G.FishingPending=false;G.FishingIsland=-1;
    if(Hooked.Species<0||Hooked.Species>=FishKinds()||!F.Best.IsValidIndex(Hooked.Species))return Out;
    const int I=Hooked.Species;const auto& X=FishInfo(I);
    Out.Species=I;Out.Length=FMath::Clamp(Hooked.Length,X.Small,X.Large);Out.Yuan=FishYuan(I,Out.Length);
    Out.Before=F.Best[I];Out.Goods=FishGoods(I,Out.Length,Out.Item);
    Out.First=F.Caught[I]==0;Out.Record=!Out.First&&!IsRubbish(I)&&I!=BigOne&&Out.Length>Out.Before;
    F.Best[I]=FMath::Max(F.Best[I],Out.Length);++F.Caught[I];if(Out.First)F.Since[I]=S.Day;
    ++S.TotalFish;++L.Angling;
    if(IsRubbish(I)){L.Waste=FMath::Max(0,L.Waste-2);L.Clean=FMath::Min(100,L.Clean+1);++S.TotalClean;}
    G.Award(10+Rating*4+(Out.First?6+X.Rarity*4:0),Out.First&&X.Rarity>=3&&X.Rarity<5?1:0);
    // Now and then something has swallowed a pearl. A net has gathered all sorts.
    const bool School=L.Node(Spot)&&L.Node(Spot)->Kind==Pool;
    const int Shine=G.Roll(100)+Rating*8+(School?5:0)+S.Rod*2+(S.Local==2?6:0)+(I==29?70:0);
    if(Shine>119&&I!=28&&G.CanHold(Pearl,1)){G.Give(Pearl,1);Out.Pearl=true;}
    if(Out.First&&!IsRubbish(I))G.Log(FString::Printf(TEXT("首次钓到%s"),X.Name),X.Rarity>=3);
    if(I==BigOne&&Out.First)Talk(G,TopicFish,0);
    else if(I==12&&Out.First)Talk(G,TopicFish,7);
    else if(X.Rarity==3&&Out.First)Talk(G,TopicFish,1,X.Name,FishSize(Out.Length));
    else if(I==RealFish&&F.Caught[I]==3)Talk(G,TopicFish,5);
    G.Emit(EHappen::FishCaught,Out.Item,Out.Goods,Rating,Spot);
    return Out;
}
bool KeepFish(FSim& G,const FLanded& Fish)
{
    auto& F=G.S.Fishing;if(Fish.Species<0)return false;
    if(IsRubbish(Fish.Species))
    {
        const int Units=FMath::Max(1,Fish.Yuan/10);G.Change(Sales,Units);G.S.TotalSold+=Units;
        G.Report(FString::Printf(TEXT("+%s"),*Yuan(Units)));return true;
    }
    if(F.Creel.Num()>=CreelRoom)return G.Fail(TEXT("冰桶已满"));
    auto& New=F.Creel.AddDefaulted_GetRef();New.Species=Fish.Species;New.Length=Fish.Length;New.Day=G.S.Day;
    G.Report(FString::Printf(TEXT("冰桶 %d / %d"),F.Creel.Num(),int(CreelRoom)));return true;
}
void FreeFish(FSim& G,const FLanded& Fish)
{
    auto& F=G.S.Fishing;if(Fish.Species<0)return;
    if(IsRubbish(Fish.Species)){G.Report(FString(TEXT("已丢弃")));return;}
    ++F.Freed;G.Award(4);
    G.Report(F.Freed<=4?TEXT("已放生，稀有鱼概率 +"):TEXT("已放生"));
}
int CreelYuan(const FSim& G,int Index)
{
    const auto& Creel=G.S.Fishing.Creel;
    if(Index>=0)return Creel.IsValidIndex(Index)?FishYuanNow(G,Creel[Index].Species,Creel[Index].Length,Creel[Index].Day):0;
    TArray<int> Before;Before.SetNumZeroed(FishKinds());int Sum=0;
    TArray<int> Order;for(int I=0;I<Creel.Num();++I)Order.Add(I);
    Order.StableSort([&](int A,int B){return FishYuan(Creel[A].Species,Creel[A].Length)>FishYuan(Creel[B].Species,Creel[B].Length);});
    for(int I:Order)Sum+=FishYuanNow(G,Creel[I].Species,Creel[I].Length,Creel[I].Day,Before[Creel[I].Species]++);
    return Sum;
}
bool SellFish(FSim& G,int Index)
{
    auto& F=G.S.Fishing;const int Yuan_=CreelYuan(G,Index);
    if(Yuan_<=0)return G.Fail(TEXT("冰桶为空"));
    const int Count=Index<0?F.Creel.Num():1;const FString What=Index<0?FString::Printf(TEXT("鱼 ×%d"),Count):FString(FishInfo(F.Creel[Index].Species).Name);
    if(Index<0){for(const auto& One:F.Creel)++F.Sold[One.Species];F.Creel.Reset();}else {++F.Sold[F.Creel[Index].Species];F.Creel.RemoveAt(Index);}
    G.Change(Sales,Yuan_/10);G.S.TotalSold+=Yuan_/10;F.Earned+=Yuan_;
    G.Award(FMath::Min(12,Count*2));G.Emit(EHappen::Sold,Fish,Count);
    if(G.S.Wallet>=0)G.S.Insolvent=0;
    G.Report(FString::Printf(TEXT("%s  +%s"),*What,*Yuan(Yuan_/10)));++G.Revision;return true;
}
bool ChopFish(FSim& G,int Index)
{
    auto& F=G.S.Fishing;auto& L=G.Here();int Made[2]={0,0},Kept=0;
    TArray<FTIFish> Left;
    for(int I=0;I<F.Creel.Num();++I)
    {
        int Item=-1;const int Count=FishGoods(F.Creel[I].Species,F.Creel[I].Length,Item);
        if((Index>=0&&I!=Index)||!Count){Kept+=Index<0||I==Index;Left.Add(F.Creel[I]);continue;}
        Made[Item==Crab]+=Count;
    }
    if(!Made[0]&&!Made[1])return G.Fail(Index>=0?TEXT("不可食用"):TEXT("无可加工鱼获"));
    if(L.StockTotal()+Made[0]+Made[1]>L.StockCap())return G.Fail(TEXT("仓库已满"));
    F.Creel=MoveTemp(Left);FString Text;
    for(int I=0;I<2;++I)if(Made[I])
    {
        const int Item=I?Crab:Fish;L.Stocks[Item]+=Made[I];G.S.Discoveries[Item]=1;
        Text+=(Text.IsEmpty()?TEXT(""):TEXT("、"))+FString::Printf(TEXT("%s ×%d"),Goods[Item].Label,Made[I]);
    }
    G.Report(TEXT("已入库  ")+Text);++G.Revision;(void)Kept;return true;
}

// ---- the log
int SpeciesCaught(const FSim& G){int N=0;for(int I=0;I<RealFish&&I<G.S.Fishing.Caught.Num();++I)N+=G.S.Fishing.Caught[I]>0;return N;}
static FString HourWord(int H){return H<12?FString::Printf(TEXT("早上 %d 点"),H):H==12?FString(TEXT("中午 12 点")):H<18?FString::Printf(TEXT("下午 %d 点"),H-12):FString::Printf(TEXT("晚上 %d 点"),H-12);}
FString WhereFound(int Index)
{
    const auto& F=FishInfo(Index);
    if(IsRubbish(Index))return TEXT("任何水域");
    if(Index==BigOne)return TEXT("未知");
    FString Text,Part;
    const TCHAR* Waters[]={TEXT("岸边"),TEXT("栈道"),TEXT("鱼群"),TEXT("深水")};
    for(int I=0;I<4;++I)if(F.Water&1<<I)Text+=(Text.IsEmpty()?TEXT(""):TEXT("、"))+FString(Waters[I]);
    if(F.Seasons!=15)for(int I=0;I<4;++I)if(F.Seasons&1<<I)Part+=(Part.IsEmpty()?TEXT(""):TEXT("、"))+FString(Season[I])+TEXT("天");
    Text+=TEXT("，")+(Part.IsEmpty()?FString(TEXT("全年")):Part);
    if(F.From>6&&F.Until<22)Text+=TEXT("，")+HourWord(F.From)+TEXT("到")+HourWord(F.Until);
    else if(F.From>6)Text+=TEXT("，")+HourWord(F.From)+TEXT("以后");
    else if(F.Until<22)Text+=TEXT("，")+HourWord(F.Until)+TEXT("以前");
    if(F.Skies==9)Text+=TEXT("，要大晴天");
    if(F.Isles!=7){Part.Reset();for(int I=0;I<Islands;++I)if(F.Isles&1<<I)Part+=(Part.IsEmpty()?TEXT(""):TEXT("、"))+FString(Isle[I]);Text+=TEXT("。只在")+Part;}
    return Text+TEXT("。");
}
int HintsHeard(const FSim& G){return FMath::Clamp(G.S.Fishing.Told,0,BigHints);}

struct FFishingModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Fishing");}
    void Begin(FSim& G)override
    {
        auto& F=G.S.Fishing;const int N=FishKinds();
        for(auto* List:{&F.Best,&F.Caught,&F.Since,&F.Sold})if(List->Num()<N)List->SetNumZeroed(N);
        if(!F.Started)F.Started=G.S.Day;
    }
    void Evening(FSim& G)override
    {
        // What is ordinary and still in the bucket at closing time goes to the kitchens. Good ones stay on ice.
        auto& F=G.S.Fishing;auto& L=G.Here();int Taken=0,Made=0;
        for(int I=F.Creel.Num()-1;I>=0;--I)
        {
            int Item=-1;const int Count=FishGoods(F.Creel[I].Species,F.Creel[I].Length,Item);
            if(!Count||FishInfo(F.Creel[I].Species).Rarity>1||L.StockTotal()+Count>L.StockCap())continue;
            L.Stocks[Item]+=Count;G.S.Discoveries[Item]=1;Made+=Count;++Taken;F.Creel.RemoveAt(I);
        }
        if(Taken)G.Log(FString::Printf(TEXT("冰桶 %d 条鱼已加工入库"),Taken));
    }
    void Morning(FSim& G)override
    {
        auto& F=G.S.Fishing;F.Freed=0;for(int& N:F.Sold)N=0;
        if(F.Caught.IsValidIndex(BigOne)&&F.Caught[BigOne]==1&&F.Since[BigOne]==G.S.Day-1)Talk(G,TopicFish,8);
    }
    void React(FSim& G,const FTideEvent& E)override
    {
        // Every time he knows the boss a bit better, Shuisheng says one more thing about that fish.
        auto& F=G.S.Fishing;
        if(E.Kind!=EHappen::Talked||!E.Id||E.Id!=MainVillager(G,1))return;
        for(auto& L:G.S.Lands)if(auto* Him=L.Person(E.Id))
        {
            if(F.Caught.IsValidIndex(BigOne)&&F.Caught[BigOne]>0){if(G.S.Day-F.Since[BigOne]<4||G.S.Day%5==0)Him->Thought=G.S.Day%2?TEXT("一米二。我说对了，就这个数。"):TEXT("我那三根钩子，你给我留着没？");return;}
            if(F.Told<BigHints&&Him->Affinity>=BigHintAt[F.Told])
            {
                // The bubble shows what he says, the log keeps it.
                Him->Thought=BigHint[F.Told++];const TCHAR* Noted=TEXT("图鉴有新线索");
                if(F.Told>1){G.Report(Noted);G.Log(Noted);}else G.Report(Him->Name+TEXT("：")+Him->Thought);
            }
        }
    }
    bool Command(AIslandCaptain& P,FName Id,int A,int B)override{return Harbor::FishingCommand(P,Id,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::FishingPages(UI,Page);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::FishingTick(P,Dt);}
    void Cast(AIslandCaptain& P,double Time)override{Harbor::FishingCast(P,Time);}
    void Animate(AIslandCaptain& P,Clay::Batch& Mesh,double Time)override{(void)Mesh;(void)Time;Harbor::FishingLamp(P);}
    bool Launcher(const FSim& G,FLauncher& Out)const override{Out.Icon=Harbor::Fish;Out.Label=TEXT("图鉴");Out.Page=EPage::FishBook;(void)G;return true;}
    int Sprites()const override{return FishKinds();}
    void Sprite(int Index,Clay::Batch& Mesh)const override
    {
        // Side on, nose to the left and turned a little towards the viewer. Flat ones show their back.
        // The baker looks along yaw 43 and 26 degrees down, so the picture plane is X to the left, Y away from the viewer, Z up.
        const bool Long=Index==8||Index==11,Flat=Clay::LiesFlat(Index);
        Clay::FFishPose Pose;Pose.Swim=Long?.9:Flat?1.:2.2;Pose.Wave=Long?1.15:Flat?.7:.8;Pose.Fins=.9;Pose.Curl=Long?0:.12;Pose.Arch=Index==11?-.5:0;
        const FQuat Look=FRotator(-26,43,0).Quaternion();
        const FQuat Card(FMatrix(-Look.GetRightVector(),Look.GetForwardVector(),Look.GetUpVector(),FVector::ZeroVector));
        auto Turn=[](FVector Axis,double Degrees){return FQuat(Axis,FMath::DegreesToRadians(Degrees));};
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        FQuat Pose3=Turn(Z,-20)*Turn(Y,-4)*Turn(X,8);
        if(Long)Pose3=Turn(Z,-12)*Turn(Y,-6)*Turn(X,Index==11?46:34);
        else if(Flat)Pose3=Turn(Y,Index==17?0:-24)*Turn(X,Index==15?34:56)*Turn(Z,Index==17?-90:Index==15?-24:-10);
        else if(Index==RealFish+3){Clay::DrawFish(Mesh,Index,FTransform(FRotator(0,20,0)),100,Pose);return;}
        else if(IsRubbish(Index))Pose3=Turn(Z,-14)*Turn(Y,-18);
        Clay::DrawFish(Mesh,Index,FTransform(Card*Pose3),100,Pose);
    }
    bool Valid(const FTISession& S)const override
    {
        const auto& F=S.Fishing;const int N=FishKinds();
        for(const auto* List:{&F.Best,&F.Caught,&F.Since,&F.Sold})
        {
            if(List->Num()>N)return false;
            for(int V:*List)if(V<0||V>1000000)return false;
        }
        if(F.Creel.Num()>CreelRoom||F.Casts<0||F.Fights<0||F.Lost<0||F.Freed<0||F.Told<0||F.Told>BigHints||F.Near<0||F.Earned<0)return false;
        for(const auto& One:F.Creel)if(One.Species<0||One.Species>=N||One.Length<1||One.Length>5000||One.Day<0||One.Day>S.Day)return false;
        return true;
    }
};
FModule& FishingModule()
{
    static FFishingModule Module;
    return Module;
}
}
