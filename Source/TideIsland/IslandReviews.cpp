#include "IslandVisitors.h"
#include "IslandClimate.h"
#include "IslandRegulars.h"
#include "IslandShops.h"
#include "IslandSim.h"

// Everything guests write after they leave. {S} the place, {P} what they bought, {N} minutes or a number.
namespace Tide
{
FString GuestName(int Type,int Look)
{
    // Half of the nicknames give away who is writing.
    static const TCHAR* Own[CountGuestTypes][6]={
        {TEXT("他非要来的"),TEXT("一周年快乐"),TEXT("阿哲和小鹿"),TEXT("对象在拍照"),TEXT("异地第三年"),TEXT("今天没吵架")},
        {TEXT("豆豆妈"),TEXT("二胎爸爸"),TEXT("带娃真累"),TEXT("一打二"),TEXT("孩子睡了才敢写"),TEXT("乐乐爸")},
        {TEXT("生活费还剩八十"),TEXT("论文没写完"),TEXT("六人寝室长"),TEXT("明早八点有课"),TEXT("学生证还能用"),TEXT("暑假最后一天")},
        {TEXT("周末不加班"),TEXT("甲方请回复"),TEXT("年假只剩两天"),TEXT("搬砖的小李"),TEXT("已读不回"),TEXT("会议室好冷")},
        {TEXT("旅游团的王姐"),TEXT("退休老刘"),TEXT("李阿姨爱旅游"),TEXT("老年大学摄影班"),TEXT("张大爷"),TEXT("广场舞二队")},
        {TEXT("老张钓鱼"),TEXT("空军一号"),TEXT("今天一定上鱼"),TEXT("打窝仙人"),TEXT("老婆以为我在加班"),TEXT("路亚小王")},
        {TEXT("冲浪选手阿凯"),TEXT("晒脱皮了"),TEXT("浪太小"),TEXT("喝了三口海水"),TEXT("板子比我高"),TEXT("等一个好浪")},
        {TEXT("出片大师"),TEXT("探店的小北"),TEXT("五点看日出的人"),TEXT("存储卡满了"),TEXT("粉丝三千八"),TEXT("相机没电了")},
        {TEXT("写代码的"),TEXT("摄像头已关闭"),TEXT("在线会议中"),TEXT("交稿日明天"),TEXT("时差党"),TEXT("充电宝没还")}};
    if((uint32(Look)/61)%2==0)return Own[FMath::Clamp(Type,0,CountGuestTypes-1)][uint32(Look)%6];
    static const TCHAR* Names0[]={
        TEXT("不吃香菜"),TEXT("海边捡到鱼"),TEXT("爱吃辣的小陈"),TEXT("今天也没早起"),TEXT("柠檬不酸"),TEXT("用户38271"),
        TEXT("社恐出门了"),TEXT("一口气爬六楼"),TEXT("可乐加冰"),TEXT("班主任请假中"),TEXT("小周同学"),TEXT("西瓜中间那口"),
        TEXT("半糖去冰"),TEXT("一个人旅行"),TEXT("键盘没电了"),
        TEXT("番茄炒蛋要放糖"),TEXT("番茄炒蛋不放糖"),TEXT("电量百分之二"),TEXT("路人甲"),TEXT("熬夜冠军"),TEXT("体重是秘密"),TEXT("楼上说得对"),TEXT("外卖别敲门"),
        TEXT("红烧还是清蒸"),TEXT("猫说不可以"),TEXT("全糖谢谢"),TEXT("我先看差评"),TEXT("空调二十六度"),TEXT("迟到的阿明"),
        TEXT("防晒没涂匀"),TEXT("就爱吃蟹"),TEXT("导航说向右"),TEXT("阿泽"),
        TEXT("木木"),TEXT("困困"),TEXT("快乐小狗"),TEXT("三楼的邻居"),TEXT("店长的表妹"),TEXT("鱼骨头"),TEXT("行李箱掉轮子"),
        TEXT("晕船本人"),TEXT("下次一定"),TEXT("打包带走"),TEXT("多放葱花")};
    return Names0[uint32(Look)%UE_ARRAY_COUNT(Names0)];
}
using FLines=TArrayView<const TCHAR* const>;
static const TCHAR* const QueueLines[]={
    TEXT("{S}排了 {N} 分钟，轮到我的时候孩子都睡着了。"),
    TEXT("{S}就一个人在忙，前面一长串，我站了 {N} 分钟。多请个人行不行？"),
    TEXT("等了 {N} 分钟。东西什么味道已经忘了，只记得站着。"),
    TEXT("{S}排队 {N} 分钟，太阳晒得手机自动降亮度了。"),
    TEXT("建议{S}门口放几把椅子，因为真的要等 {N} 分钟。"),
    TEXT("{N} 分钟！我从市区坐船过来也就四十分钟！"),
    TEXT("{S}排队的人比沙滩上的人多。等了 {N} 分钟，走了。"),
    TEXT("叫号叫到我后面那个，说是系统卡了。前后等了 {N} 分钟。")};
static const TCHAR* const PriceLines[]={
    TEXT("{S}的{P}卖这个价，是认真的吗。"),
    TEXT("{S}的{P}比城里贵一大截，拍完照没舍得买第二份。"),
    TEXT("看了一眼{S}的价目表，把手机揣回去了。"),
    TEXT("岛是好岛，{S}的价格也是真敢写。"),
    TEXT("{P}我付完钱才看清价格。大意了。"),
    TEXT("建议大家来{S}之前先吃饱。")};
static const TCHAR* const DearLines[]={
    TEXT("能买的都买不起，喝了一天自己带的水。"),
    TEXT("物价对学生不太友好，午饭是船上剩的半包饼干。"),
    TEXT("每家都看了一眼，每家都没进去。"),
    TEXT("什么都挺好，就是钱包先撑不住了。")};
static const TCHAR* const DearBedLines[]={
    TEXT("房价超预算了，当天就坐船回去了。"),
    TEXT("本来想住一晚，问了价格，觉得家里的床也挺好。"),
    TEXT("住宿有点贵，再便宜一点我就留下了。")};
static const TCHAR* const StockLines[]={
    TEXT("{S}什么都卖完了，店员说明天早点来。明天我上班。"),
    TEXT("一路走到{S}，人家说料没了。没了你开什么门。"),
    TEXT("{S}菜单上六样东西，五样没有。"),
    TEXT("到{S}的时候只剩灯还亮着，别的都卖没了。"),
    TEXT("{S}缺货缺成这样，是不是忘了进货？")};
static const TCHAR* const ClosedLines[]={
    TEXT("大白天的{S}没开门，门口也不写几点开。"),
    TEXT("走到{S}发现关着，地图上还说营业中。"),
    TEXT("排着排着，{S}说到点下班了。我就站在门口。"),
    TEXT("{S}关门关得比我们公司还准时。")};
static const TCHAR* const DarkLines[]={
    TEXT("晚上想吃点东西，{S}黑着灯，我对着招牌咽了口水。"),
    TEXT("{S}天一黑就关了，晚上全靠路灯陪我。"),
    TEXT("七点多走到{S}，卷帘门已经拉下来了。")};
static const TCHAR* const DarkFun[]={
    TEXT("晚上想找点事干，{S}关门了，回去数了会儿羊。"),
    TEXT("{S}一到晚上就没人了，我们几个在门口打了两把扑克。")};
static const TCHAR* const NoonLines[]={
    TEXT("正饿着呢，{S}没开门，门口也不写几点开。"),
    TEXT("大中午的{S}关着门，几十号人站门口互相看。"),
    TEXT("走到{S}发现关着，地图上还说营业中。")};
static const TCHAR* const NoFood[]={
    TEXT("整个岛找不到一口热饭，吃了两包自己带的饼干。"),
    TEXT("饿着肚子看海，海越看越像一锅汤。"),
    TEXT("中午十二点，找了一圈没吃上饭。你们国民自己平时吃什么？"),
    TEXT("想正经吃顿饭，没地方。")};
static const TCHAR* const NoDrink[]={
    TEXT("想喝杯东西，绕了一圈愣是没有。三十度啊。"),
    TEXT("开个奶茶店吧，求你了。"),
    TEXT("渴了一路，最后在办公室门口接了杯直饮水。")};
static const TCHAR* const NoFun[]={
    TEXT("拍完照就不知道干嘛了，跟我对象大眼瞪小眼到下午五点。"),
    TEXT("除了走路没别的项目。两万三千步。"),
    TEXT("孩子问我什么时候能玩，我说这就是玩。他哭了。"),
    TEXT("能干的事半天就干完了，剩下半天在等船。")};
static const TCHAR* const NoSight[]={
    TEXT("没什么好看的，就是海。海我家门口也有。"),
    TEXT("连个能打卡拍照的牌子都没有，相册里全是海。")};
static const TCHAR* const NoGift[]={
    TEXT("想给同事带点东西，没地方买，最后捡了两个贝壳。"),
    TEXT("钱都准备好了，没地方花。")};
static const TCHAR* const FarLines[]={
    TEXT("想去的地方都在岛那头，走到一半就回来了。"),
    TEXT("导航说八分钟，走了半小时，鞋里全是沙。"),
    TEXT("店倒是有，不是太远就是人太多。"),
    TEXT("要是能租个车就好了，腿不是自己的了。")};
static const TCHAR* const NoRoomLines[]={
    TEXT("没订到房，本来想住一晚的，只好赶末班船。"),
    TEXT("住的地方全满了，前台让我下次早点订。一共也没几间房。"),
    TEXT("带着牙刷来的，原样带回去了。没房。")};
static const TCHAR* const DirtLines[]={
    TEXT("沙滩上塑料袋比海鸥多。"),
    TEXT("垃圾桶满出来了，没人管。"),
    TEXT("风景九分，垃圾扣三分。"),
    TEXT("路上踩到半个包子，不知道是谁的。")};
static const TCHAR* const ToiletLines[]={
    TEXT("找厕所找了二十分钟，别问最后怎么解决的。"),
    TEXT("带老人来的注意，岛上没有公共厕所。"),
    TEXT("孩子说要上厕所，我抱着他跑了半个岛。"),
    TEXT("修个厕所吧总统，真的。")};
static const TCHAR* const NightLines[]={
    TEXT("晚上七点以后跟停电了一样，想吃个夜宵都没有。"),
    TEXT("天一黑店全关了，我在房间里看了一晚上手机。"),
    TEXT("晚上饿了，出门转了一圈，又饿着回来了。")};
static const TCHAR* const NoiseLines[]={
    TEXT("{S}对面就是厂子，一早准时开工，比闹钟好使。"),
    TEXT("{S}窗户一开就听见机器响，关上又热。"),
    TEXT("想睡个懒觉，{S}旁边的机器声吵得根本睡不着。")};
static const TCHAR* const SignalLines[]={
    TEXT("开会开到一半掉线了，我领导以为我在摸鱼。"),
    TEXT("信号只有一格，还是站在椅子上的时候。"),
    TEXT("传个文件传了一下午，进度条比船还慢。")};
static const TCHAR* const RainLines[]={
    TEXT("下雨天没地方去，在便利店门口站了一下午。"),
    TEXT("赶上下雨，室内的项目一个都没有，回房间睡了三觉。")};
static const TCHAR* const StormLines[]={
    TEXT("碰上台风，船停了也没房，在办公室打的地铺。"),
    TEXT("台风天困了一晚上，跟十几个陌生人挤一个屋，认识了三个打呼噜的。")};
static const TCHAR* const ShelterLines[]={
    TEXT("台风天困在岛上，总统挨个发泡面，还问我吃不吃辣。这辈子记得。"),
    TEXT("外面十二级风，里面二十几个人打牌。输的去看窗户漏没漏。五星。"),
    TEXT("停电那几个小时最好玩，房东阿姨讲了三个鬼故事，第三个是真的。"),
    TEXT("台风走的那天早上，全岛人一起扫街，我也扫了。回去都没人信。"),
    TEXT("本来骂骂咧咧的，后来船来了我还不太想走。")};
static const TCHAR* const TastyLines[]={
    TEXT("{S}的{P}可以，吃完又打包了一份，船还没开就吃没了。"),
    TEXT("冲着{P}来的，没白来。"),
    TEXT("本来只想垫一口，结果把{P}吃光了，晚饭没吃。"),
    TEXT("{P}好吃。我对象说我吃相难看，我没空理。"),
    TEXT("{S}的{P}，建议点两份，一份会打起来。"),
    TEXT("我妈平时什么都嫌，{P}她吃完了，还问人家怎么做的。")};
static const TCHAR* const DrinkLines[]={
    TEXT("{P}杯子大，料也足，喝到最后一口还有东西。"),
    TEXT("{S}那杯{P}，大热天喝下去，人活过来了。"),
    TEXT("一天喝了三杯{P}，晚上没睡着，怪我。"),
    TEXT("{S}的{P}比我公司楼下那家强。")};
static const TCHAR* const GiftLines[]={
    TEXT("在{S}买了{P}，回来同事都问哪买的。"),
    TEXT("{P}本来想送人的，到家拆开自己留下了。"),
    TEXT("{S}东西挺有意思，{P}买了两份。")};
static const TCHAR* const ViewLines[]={
    TEXT("{S}那儿随便拍都出片，手机内存满了。"),
    TEXT("在{S}坐了一个钟头，腿麻了，值。"),
    TEXT("{S}那边下午五点去最好，光线正，人也少。"),
    TEXT("在{S}拍了四十张，发了九张，剩下三十一张在挑。"),
    TEXT("{S}前面有人求婚，我蹭了一段视频。")};
static const TCHAR* const CheapLines[]={
    TEXT("{S}价格很实在，{P}才这么点钱，我还以为标错了。"),
    TEXT("{S}良心，花的钱还没有船票多。"),
    TEXT("{P}这个价，城里连杯子都买不到。")};
static const TCHAR* const BedLines[]={
    TEXT("{S}一开窗就是海，早上让海鸥吵醒的，没生气。"),
    TEXT("{S}干净，热水足，枕头软。改签了，再住一晚。"),
    TEXT("在{S}睡了十一个小时，好久没这么睡过了。"),
    TEXT("{S}店长还帮忙搬了行李，两个箱子，三楼。")};
static const TCHAR* const PlayLines[]={
    TEXT("{P}玩了两回，孩子不肯走，是扛上船的。"),
    TEXT("{P}比想的好玩，朋友已经在约下一次了。"),
    TEXT("冲着{P}来的，玩到人家下班。"),
    TEXT("{P}必须试，记得多带一套衣服。")};
static const TCHAR* const CleanLines[]={
    TEXT("路上真干净，瓜子壳我都揣兜里带回去的。"),
    TEXT("全岛没看见一张废纸，是不是有人在盯着我？")};
static const TCHAR* const PlainFive[]={TEXT("挺好，没什么毛病，下次还来。"),TEXT("满意。船要是再稳一点就更好了。"),TEXT("五星，剩下的一分怕他骄傲。")};
static const TCHAR* const PlainFour[]={TEXT("还行，就是船有点晃。"),TEXT("不错，周末来的话早点买票。"),TEXT("比照片上好看，照片拍得不行。")};
static const TCHAR* const PlainThree[]={TEXT("岛挺好看的，就是啥也没有。"),TEXT("一般般吧，说不上来哪儿不好。"),TEXT("适合发呆，不适合干别的。")};
static const TCHAR* const PlainLow[]={TEXT("来之前期待有点高，怪我。"),TEXT("不想说了，船票当捐款。"),TEXT("我朋友问我好玩吗，我说你自己去看看。")};

static const TCHAR* Take(FLines Lines,uint32 Seed){return Lines[(Seed*5+Seed/Lines.Num())%Lines.Num()];} // walks through all wordings before repeating
FString ReviewText(const FSim& G,const FTIReview& Review)
{
    (void)G;
    if(Review.Regular>0&&Review.Regular<=CountRegulars&&Review.Stars>=4)return RegularPost(Review.Regular-1,Review.Id); // what went wrong is said like everybody says it
    const uint32 Seed=uint32(Review.Line),Mix=uint32(Review.Id)*2654435761u>>7;
    const bool HasProduct=Review.Info>=0&&Review.Info<ProductCount;
    const TCHAR* Line=nullptr;
    switch(Review.Moment)
    {
    case BadQueue:Line=Take(QueueLines,Seed);break;
    case BadPrice:Line=Review.Place&&HasProduct?Take(PriceLines,Seed):Review.Info==NeedSleep?Take(DearBedLines,Seed):Take(DearLines,Seed);break;
    case BadStock:Line=Review.Place?Take(StockLines,Seed):Take(NoFood,Seed);break;
    case BadClosed:
    {
        const bool Late=Review.Info>=ClosedLate;const int Need=Review.Info%ClosedLate;
        Line=!Review.Place?Take(NightLines,Seed):Late?(Need==NeedEat||Need==NeedDrink?Take(DarkLines,Seed):Take(DarkFun,Seed)):Need==NeedEat&&Review.Info>=0?Take(NoonLines,Seed):Take(ClosedLines,Seed);break;
    }
    case BadUnmet:
        Line=Review.Info==NeedEat?Take(NoFood,Seed):Review.Info==NeedDrink?Take(NoDrink,Seed):Review.Info==NeedPlay?Take(NoFun,Seed):Review.Info==NeedBuy?Take(NoGift,Seed):Take(NoSight,Seed);break;
    case BadFar:Line=Take(FarLines,Seed);break;
    case BadRoom:Line=Take(NoRoomLines,Seed);break;
    case BadDirt:Line=Take(DirtLines,Seed);break;
    case BadToilet:Line=Take(ToiletLines,Seed);break;
    case BadNight:Line=Take(NightLines,Seed);break;
    case BadNoise:Line=Take(NoiseLines,Seed);break;
    case BadSignal:Line=Take(SignalLines,Seed);break;
    case BadRain:Line=Take(RainLines,Seed);break;
    case BadStorm:Line=Take(StormLines,Seed);break;
    case GoodProduct:Line=!HasProduct?nullptr:Products[Review.Info].Need==NeedEat?Take(TastyLines,Seed):Products[Review.Info].Need==NeedDrink?Take(DrinkLines,Seed):Take(GiftLines,Seed);break;
    case GoodView:Line=Take(ViewLines,Seed);break;
    case GoodCheap:Line=HasProduct?Take(CheapLines,Seed):nullptr;break;
    case GoodRoom:Line=Take(BedLines,Seed);break;
    case GoodPlay:Line=HasProduct?Take(PlayLines,Seed):nullptr;break;
    case GoodClean:Line=Take(CleanLines,Seed);break;
    case GoodStorm:Line=Take(ShelterLines,Seed);break;
    default:break;
    }
    if(!Line)Line=Review.Stars>=5?Take(PlainFive,Seed):Review.Stars==4?Take(PlainFour,Seed):Review.Stars==3?Take(PlainThree,Seed):Take(PlainLow,Seed);
    FString Text=Line;if(Review.Moment==BadRain&&Falls(Review.Day,Showers)==EFall::Snow)Text.ReplaceInline(TEXT("下雨"),TEXT("下雪"));
    Text.ReplaceInline(TEXT("{S}"),Review.Kind>=0&&Review.Kind<CountKinds?Plans[Review.Kind].Label:TEXT("那边"));
    Text.ReplaceInline(TEXT("{P}"),HasProduct?Products[Review.Info].Label:TEXT("东西"));
    Text.ReplaceInline(TEXT("{N}"),*FString::FromInt(FMath::Max(5,Review.Info)));
    if(Mix%100<34)
    {
        static const TCHAR* Openings[CountGuestTypes]={
            TEXT("跟对象来的。"),TEXT("带孩子来的。"),TEXT("穷学生一个。"),TEXT("请了一天年假。"),TEXT("我们老同事一车人。"),TEXT("专门来钓鱼的。"),TEXT("冲着浪来的。"),TEXT("先说结论。"),TEXT("边上班边住了几天。")};
        Text=Openings[FMath::Clamp(Review.Type,0,CountGuestTypes-1)]+Text;
    }
    return Text;
}
}
