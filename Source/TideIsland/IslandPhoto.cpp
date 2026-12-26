#include "IslandPhoto.h"
#include "HarborPhoto.h"
#include "IslandAvatar.h"
#include "IslandClimate.h"
#include "IslandFestival.h"
#include "IslandGroup.h"
#include "IslandModules.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStorm.h"

namespace Tide
{
const TCHAR* LightNames[CountLights]={TEXT("普通"),TEXT("晨光"),TEXT("夕阳"),TEXT("夜景"),TEXT("雨天"),TEXT("雪天"),TEXT("台风"),TEXT("烟花")};
int LightNow(const FSim& G)
{
    const auto& S=G.S;
    if(StormIndoors(S))return LightStorm;
    if(FestivalOn(S.Day)==NewYear&&S.Minute>=20*60+20)return LightFireworks;
    if(S.Minute>=19*60)return LightNight;
    if(S.Weather==Showers||S.Weather==Gale)return Snowing(S)?LightSnow:LightRain;
    if(S.Minute>=16*60+45)return LightGolden;
    return S.Minute<8*60+15?LightDawn:LightPlain;
}
static const TCHAR* const ThemeTexts[]={TEXT("傍晚"),TEXT("美食"),TEXT("海边"),TEXT("夜景"),TEXT("人群"),TEXT("花"),TEXT("人物"),TEXT("地标"),TEXT("早晨")};
const TCHAR* ThemeText(int Theme){return ThemeTexts[FMath::Clamp(Theme,0,int(UE_ARRAY_COUNT(ThemeTexts))-1)];}
int PhotoTheme(const FSim& G){return int((uint32(G.S.Day)*2654435761u>>16)%UE_ARRAY_COUNT(ThemeTexts));}
static bool Fits(int Theme,const FShot& Shot)
{
    const int Main=Shot.Items.IsValidIndex(Shot.Main)?Shot.Items[Shot.Main].Subject:SubNothing;
    switch(Theme)
    {
    case 0:return Shot.Mood==LightGolden;case 1:return Main==SubFood;case 2:return Main==SubSea||Shot.Sea;case 3:return Shot.Mood==LightNight||Shot.Mood==LightFireworks;
    case 4:return Shot.People>=8;case 5:return Main==SubFlowers;case 6:return Main==SubPerson;case 7:return Main==SubLandmark;case 8:return Shot.Mood==LightDawn;default:return false;
    }
}
int InterestOf(int Kind,int& Subject)
{
    switch(Kind)
    {
    case Beacon:case Ferris:case Duck:case Fountain:Subject=SubLandmark;return 100;
    case PhotoSign:case Cinema:case Museum:case Pier:Subject=SubLandmark;return 86;
    case Kitchen:case Barbecue:case Bakery:case Cafe:Subject=SubFood;return 84;
    case JuiceBar:Subject=SubFood;return 80;
    case Garden:Subject=SubFlowers;return 74;
    case Beach:case SurfShop:case Camp:case Fishery:Subject=SubSea;return 82;
    case Market:case GiftShop:case Inn:case Hotel:case Vending:case Station:Subject=SubShop;return 72;
    case Home:case Apt:case School:case Clinic:case Hall:Subject=SubHome;return 52;
    case Field:case Farm:case Orchard:case Greenhouse:case Ranch:case Coop:case Hive:Subject=SubFarm;return 64;
    case Park:case Grove:case Court:Subject=SubFlowers;return 60;
    default:Subject=SubStreet;return IsRoad(Kind)||Kind==Lamp||Kind==Fence?0:40;
    }
}
void Judge(const FSim& G,FShot& Shot)
{
    Shot.Mood=LightNow(G);Shot.Theme=PhotoTheme(G);Shot.Main=-1;
    double Best=0;
    for(int I=0;I<Shot.Items.Num();++I)
    {
        auto& One=Shot.Items[I];
        // Neither a speck nor a wall: a third of the frame is about right. The further from the middle, the less it counts.
        const double Size=One.Big<.30?FMath::SmoothStep(.02,.30,One.Big):1.-FMath::SmoothStep(.62,1.25,One.Big)*.8,Off=FMath::Sqrt(One.U*One.U+One.V*One.V);
        const double V=One.Worth*Size*(1.-FMath::Clamp(Off-.35,0.,1.)*.75);
        if(V>Best){Best=V;Shot.Main=I;}
    }
    if(Shot.People>=9&&Best<70&&Shot.CrowdWide<.62){FShotItem Crowd;Crowd.Subject=SubCrowd;Crowd.Info=Shot.People;Crowd.U=Shot.CrowdU;Crowd.V=Shot.CrowdV;Crowd.Big=Shot.CrowdWide;Crowd.Worth=80;Shot.Main=Shot.Items.Add(Crowd);Best=FMath::Min(82.,50.+Shot.People*1.6);}
    if(Best<14&&Shot.Sea){FShotItem Water;Water.Subject=SubSea;Water.Big=.5;Water.V=.33;Water.Worth=58;Shot.Main=Shot.Items.Add(Water);Best=46;}
    Shot.Focus=FMath::RoundToInt(FMath::Clamp(Best*.42,0.,40.));
    // In the middle, or a third of the way in. Anything cut off by the edge spoils it.
    Shot.Frame=0;
    if(Shot.Items.IsValidIndex(Shot.Main))
    {
        const auto& One=Shot.Items[Shot.Main];
        const double X=FMath::Min(FMath::Abs(One.U),FMath::Abs(FMath::Abs(One.U)-.34)),Y=FMath::Min(FMath::Abs(One.V-.05),FMath::Abs(FMath::Abs(One.V)-.34));
        const double Cut=FMath::Max(0.,FMath::Abs(One.U)+One.Big*.5-1.02);
        Shot.Frame=FMath::RoundToInt(25.*FMath::Clamp(1.-X*2.4-Y*1.5-Cut*1.6,0.,1.));
    }
    static const int Lights[CountLights]={6,13,20,17,10,16,19,20};
    Shot.Light=Lights[Shot.Mood];Shot.Life=FMath::Min(10,Shot.People*2);
    Shot.OnTheme=Fits(Shot.Theme,Shot);Shot.Bonus=Shot.OnTheme?15:0;
    Shot.Stale=false;
    if(Shot.Items.IsValidIndex(Shot.Main))for(int I=0;I<FMath::Min(5,G.S.Album.Photos.Num());++I)
    {
        const auto& Old=G.S.Album.Photos[I];Shot.Stale|=Old.Posted&&Old.Subject==Shot.Items[Shot.Main].Subject&&Old.Info==Shot.Items[Shot.Main].Info&&Old.Mood==Shot.Mood;
    }
    Shot.Score=FMath::Clamp(Shot.Focus+Shot.Frame+Shot.Light+Shot.Life+Shot.Bonus-(Shot.Stale?25:0),1,100);
}
FTIPhoto& KeepPhoto(FSim& G,const FShot& Shot,const FString& File)
{
    auto& Book=G.S.Album;const auto* Main=Shot.Items.IsValidIndex(Shot.Main)?&Shot.Items[Shot.Main]:nullptr;
    FTIPhoto New;New.Id=Book.Next++;New.Day=G.S.Day;New.Minute=G.S.Minute;New.Mood=Shot.Mood;New.People=Shot.People;New.Score=Shot.Score;New.File=File;
    New.Subject=Main?Main->Subject:SubNothing;New.Info=Main?Main->Info:0;New.Name=Main?Main->Name:FString();New.Line=New.Id*3+G.S.Day;
    Book.Photos.Insert(New,0);
    // The album is full: the oldest one nobody has seen goes first.
    while(Book.Photos.Num()>AlbumSize){int Old=Book.Photos.Num()-1;for(int I=Old;I>0;--I)if(!Book.Photos[I].Posted){Old=I;break;}Book.Photos.RemoveAt(Old);}
    return Book.Photos[0];
}
bool DropPhoto(FSim& G,int Id){return G.S.Album.Photos.RemoveAll([&](const auto& P){return P.Id==Id;})>0;}
bool PostPhoto(FSim& G,int Id)
{
    auto& S=G.S;auto& Book=S.Album;auto* Photo=Book.Photos.FindByPredicate([&](const auto& P){return P.Id==Id;});
    if(!Photo)return G.Fail(TEXT("照片已失效"));
    if(Photo->Posted)return G.Fail(TEXT("已发布"));
    if(Book.PostDay!=S.Day){Book.PostDay=S.Day;Book.PostedToday=0;}
    const bool Counts=Book.PostedToday<PostsADay;++Book.PostedToday;++Book.Posted;
    const double Good=Photo->Score/62.;const uint32 Mix=uint32(Photo->Id)*2654435761u;
    Photo->Posted=true;Photo->Likes=FMath::Max(1,FMath::RoundToInt((18.+S.Fame*7.)*Good*Good*(.85+(Mix>>9)%31*.01)));
    Photo->Fame=!Counts?0:Photo->Score>=85?3:Photo->Score>=68?2:Photo->Score>=48?1:0;
    G.Award(Counts?3+Photo->Score/12:1,Photo->Fame);Book.BestLikes=FMath::Max(Book.BestLikes,Photo->Likes);
    if(Photo->Subject==SubPerson)if(auto* P=G.Here().Person(Photo->Info)){P->Mood=FMath::Min(100,P->Mood+3);P->Affinity=FMath::Min(100,P->Affinity+2);}
    G.Emit(EHappen::PhotoPosted,Photo->Subject,Photo->Score,Photo->Id);
    G.Report(Counts?(Photo->Fame?FString::Printf(TEXT("已发布，人气 +%d"),Photo->Fame):FString(TEXT("已发布"))):FString(TEXT("已发布")));++G.Revision;
    return true;
}
FString PhotoCaption(const FTIPhoto& P)
{
    static const TCHAR* When[CountLights]={TEXT(""),TEXT("早上的"),TEXT("傍晚的"),TEXT("晚上的"),TEXT("下雨天的"),TEXT("下雪天的"),TEXT("台风天的"),TEXT("")};
    const TCHAR* At=When[FMath::Clamp(P.Mood,0,CountLights-1)];
    if(P.Mood==LightFireworks)return TEXT("新年快乐！");
    switch(P.Subject)
    {
    case SubPerson:return P.Name+(P.Mood==LightPlain?TEXT("，路过，拍了一张。"):FString(TEXT("，"))+FString(At).LeftChop(1)+TEXT("碰见的。"));
    case SubCrowd:return FString::Printf(TEXT("今天人真多，%d 个，有没有你？"),P.People);
    case SubSea:return FString(At)+TEXT("海。没加滤镜。");
    case SubCat:return TEXT("它不让拍，拍了三回才拍到。");
    case SubNothing:return TEXT("按错了，算了，发了吧。");
    default:break;
    }
    const FString Name=P.Info>=0&&P.Info<CountKinds?FString(Plans[P.Info].Label):FString(TEXT("路边"));
    switch(P.Line%4)
    {
    case 0:return FString(At)+Name+TEXT("。");case 1:return FString(At)+Name+(P.People>4?TEXT("，人挺多。"):TEXT("，正好没人。"));
    case 2:return TEXT("路过")+Name+TEXT("，停下来拍了一张。");default:return FString(At)+Name+TEXT("，想来的快来。");
    }
}
struct FSaid {int Subject,Light;int Who;const TCHAR* Text;}; // -1 any. Who as in the group chat: 0 桂香, 1 水生, 2 吴敏, 3 周师傅, 4 毛毛 ... 9 老范, 10 whoever is in the picture
static const FSaid Sayings[]={
 {SubFood,-1,0,TEXT("这个角度，把我那锅拍小了。")},{SubFood,-1,1,TEXT("鱼是我钓的。")},{SubFood,-1,9,TEXT("我天天吃海鲜，没这个香。")},{SubFood,-1,8,TEXT("看饿了，这就下楼。")},{SubFood,-1,4,TEXT("招牌再拍大一点，广告费另算。")},
 {SubSea,-1,1,TEXT("这片水底下有鱼。")},{SubSea,-1,5,TEXT("我也拍了这张！我那张里有我手指头。")},{SubSea,-1,2,TEXT("今天能见度十二公里，拍得准。")},{SubSea,-1,9,TEXT("还是咱们的海好看，金沙国的差远了。")},
 {SubPerson,-1,10,TEXT("拍我怎么不说一声，头发都没梳。")},{SubPerson,-1,7,TEXT("真精神！[玫瑰]")},{SubPerson,-1,0,TEXT("拍得好，比护照照片强。")},{SubPerson,-1,10,TEXT("能不能重拍一张？我闭眼了。")},
 {SubCrowd,-1,2,TEXT("数了一下，一共 {N} 个人，有三个没看镜头。")},{SubCrowd,-1,0,TEXT("都吃了没有？没吃往里走。")},{SubCrowd,-1,8,TEXT("我在左边第二排，只露了个头。")},
 {SubCat,-1,0,TEXT("它早上刚偷了我一条鱼，别夸它。")},{SubCat,-1,6,TEXT("它叫什么？")},{SubCat,-1,1,TEXT("叫它还钱。")},
 {SubFlowers,-1,7,TEXT("花开得真好！我明天也去拍一张。")},{SubFlowers,-1,5,TEXT("这是什么花？")},{SubFlowers,-1,2,TEXT("牌子上写着呢。")},
 {SubLandmark,-1,9,TEXT("这个好！我当年图纸都画了，没钱盖。")},{SubLandmark,-1,3,TEXT("底座是我打的，特别直，你们可以拿水平尺量。")},{SubLandmark,-1,8,TEXT("我在这儿拍过照，排了二十分钟。")},
 {SubShop,-1,4,TEXT("这张能当传单用。")},{SubShop,-1,3,TEXT("门头那颗螺丝歪了，明天我去拧。")},{SubShop,-1,8,TEXT("他家今天有优惠吗？")},
 {SubHome,-1,8,TEXT("总统，那是我家阳台，内衣还晾着呢！")},{SubHome,-1,3,TEXT("这墙我刷的，两遍。")},{SubHome,-1,7,TEXT("谁家窗台上那盆葱长得真好。")},
 {SubFarm,-1,0,TEXT("那几个番茄再过两天就能摘了，都别动。")},{SubFarm,-1,6,TEXT("像游戏里的地。")},{SubFarm,-1,1,TEXT("没有鱼好看。")},
 {SubStreet,-1,3,TEXT("路面平不平？我压了四遍。")},{SubStreet,-1,2,TEXT("井盖拍得很清楚。")},{SubNothing,-1,8,TEXT("总统，您是不是按错了？")},{SubNothing,-1,5,TEXT("有一种说不出来的感觉。")},{SubNothing,-1,2,TEXT("说不出来就别说了。")},
 {-1,LightGolden,5,TEXT("这个光！我跑过去的时候已经没了。")},{-1,LightGolden,7,TEXT("太阳下山，跳舞上班。")},{-1,LightNight,3,TEXT("左边那盏灯是我装的。")},{-1,LightNight,4,TEXT("这就叫夜经济。")},
 {-1,LightRain,2,TEXT("地滑，拍照看路。")},{-1,LightRain,1,TEXT("下雨鱼好钓。")},{-1,LightSnow,6,TEXT("下雪了！明天是不是不用上课？")},{-1,LightSnow,2,TEXT("上。")},
 {-1,LightStorm,2,TEXT("你现在马上给我回屋里去！")},{-1,LightStorm,0,TEXT("总统您疯啦！")},{-1,LightDawn,7,TEXT("起这么早！年轻人就要这样。")},{-1,LightDawn,8,TEXT("这个点我还没睡。")},{-1,LightFireworks,9,TEXT("新年好！我在后院都听见响了！")},{-1,LightFireworks,0,TEXT("新年好新年好！锅里还有饺子，都来！")}
};
TArray<FRemark> Remarks(const FSim& G,const FTIPhoto& P)
{
    TArray<FRemark> Out;const auto& People=G.S.Lands[0].People;const uint32 Mix=uint32(P.Id)*2654435761u;
    TArray<const FSaid*> Pool;for(const auto& One:Sayings)if((One.Subject==P.Subject&&One.Light<0)||(One.Light==P.Mood&&One.Subject<0))Pool.Add(&One);
    const int Want=P.Score>=75?4:P.Score>=45?3:2;TSet<int> Spoke;
    for(int K=0;K<Pool.Num()&&Out.Num()<Want;++K)
    {
        const auto& One=*Pool[(K+Mix/7)%Pool.Num()];if(Spoke.Contains(One.Who)||(One.Who==10&&P.Subject!=SubPerson))continue;
        FRemark R;R.Text=One.Text;R.Text.ReplaceInline(TEXT("{N}"),*FString::FromInt(P.People));
        const FTIPerson* Who=nullptr;
        if(One.Who<6){const int Id=MainVillager(G,One.Who);for(const auto& X:People)if(X.Id==Id)Who=&X;}
        else if(One.Who==9){R.Name=TEXT("老范");R.Face=101;}
        else if(One.Who==10){for(const auto& X:People)if(X.Id==P.Info)Who=&X;}
        else if(One.Who==6||One.Who==7){for(const auto& X:People)if(X.Name==Names[One.Who==6?6:11])Who=&X;}
        else if(People.Num())for(int Try=0;Try<9&&!Who;++Try){const auto& X=People[(Mix/11+K*7+Try*13)%People.Num()];if(X.StoryArc<0&&X.Adult()&&X.Name!=Names[11])Who=&X;}
        // The neighbours these lines were written for do not live in every country. Then somebody else says it, each person once.
        if(!Who&&One.Who<9)for(int Try=0;Try<People.Num()&&!Who;++Try)
        {
            const auto& X=People[(Mix/11+K*7+Try)%People.Num()];
            if(X.Adult()==(One.Who!=6)&&!(P.Subject==SubPerson&&X.Id==P.Info)&&!Out.ContainsByPredicate([&](const auto& Said){return Said.Person==X.Id;}))Who=&X;
        }
        if(Who){R.Person=Who->Id;R.Name=Who->Name;R.Face=PortraitIndex(*Who);}
        if(R.Name.IsEmpty())continue;
        Spoke.Add(One.Who);Out.Add(R);
    }
    return Out;
}
struct FPhotoModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Photo");}
    void Begin(FSim& G)override{if(!G.S.Album.Started)G.S.Album.Started=FMath::Max(1,G.S.Day);}
    bool Valid(const FTISession& S)const override
    {
        if(S.Album.Photos.Num()>AlbumSize+1||S.Album.Next<1)return false;
        for(const auto& P:S.Album.Photos)if(P.Subject<0||P.Subject>=CountSubjects||P.Mood<0||P.Mood>=CountLights||P.Score<0||P.Score>100||P.File.Contains(TEXT(".."))||P.File.Contains(TEXT("/"))||P.File.Contains(TEXT("\\"))||P.File.Contains(TEXT(":")))return false;
        return true;
    }
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::PhotoCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::PhotoPages(UI,Page);}
    void Tick(AIslandCaptain& P,float Dt)override{Harbor::PhotoTick(P,Dt);}
    bool Launcher(const FSim& G,FLauncher& Out)const override{return Harbor::PhotoLauncher(G,Out);}
};
FModule& PhotoModule()
{
    static FPhotoModule Module;
    return Module;
}
}
