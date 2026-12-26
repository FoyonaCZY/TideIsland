#include "HarborTalk.h"
#include "IslandClimate.h"
#include "IslandShops.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandVisitors.h"

using namespace Tide;

namespace
{
using FSay=std::initializer_list<const TCHAR*>;
// The people everybody knows have their own way of talking. Everybody else shares the common lines.
enum EVoice:int {Guixiang,Shuisheng,Wumin,Zhou,Maomao,Dapeng,Xiaohu,Fang=11,Anybody=-1};
int VoiceOf(const FTIPerson& R)
{
    for(int I:{int(Guixiang),int(Shuisheng),int(Wumin),int(Zhou),int(Maomao),int(Dapeng),int(Xiaohu),int(Fang)})if(R.Name==Names[I])return I;
    return Anybody;
}
FString One(const FSim& G,const FTIPerson& R,FSay List,int Extra=0){return FString(*(List.begin()+(R.Id*5+G.S.Day+Extra)%int(List.size())));}
FString With(const TCHAR* Text,const FString& A){return FString(Text).Replace(TEXT("{A}"),*A);}
FString With(const TCHAR* Text,const FString& A,const FString& B){return FString(Text).Replace(TEXT("{A}"),*A).Replace(TEXT("{B}"),*B);}
}
namespace Harbor
{
FString TalkHello(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    if(R.Notice)return One(G,R,{TEXT("总统，正好您来了。我想走了，船票都看好了。"),TEXT("有个事我憋了两天了。我不想干了。")});
    // A household shares its worries. The one about having a baby is not for the children in it.
    if(!R.Thought.IsEmpty()&&(R.Adult()||!R.Thought.Contains(TEXT("添个孩子"))))return R.Thought;
    const bool Wet=G.Forecast(G.S.Day+1)==Showers&&Falls(G.S.Day+1,Showers)==EFall::Rain;
    switch(VoiceOf(R))
    {
    case Guixiang:return One(G,R,{TEXT("来来来，吃了没？没吃坐下，吃了也坐下。"),TEXT("哎总统您评评理，水生又把鱼桶搁我切菜的台子上。"),TEXT("我跟你说，今天的鱿鱼新鲜，晚了可就没了。")});
    case Shuisheng:return One(G,R,{TEXT("嗯。"),TEXT("今天浪不大。"),TEXT("那条鱼，昨晚又看见了。一米三。")});
    case Wumin:return One(G,R,{TEXT("总统好。昨天的预报准了，我先汇报一声。"),TEXT("您今天走了多少步？我手环好像不准，想找个人对一下。"),TEXT("气象专栏阅读量破百了，一百零四。")});
    case Zhou:return One(G,R,{TEXT("站那儿别动，鞋上有灰，我刚拖的地。"),TEXT("你看这墙角，这也叫直？"),TEXT("有事说事，没事别挡光。")});
    case Maomao:return One(G,R,{TEXT("总统，复盘一下，今天一共糊了两炉。"),TEXT("跟您对齐个事：明天的面包，大概，可能，有。"),TEXT("新品跑通了！您先别问是什么味儿。")});
    case Dapeng:return One(G,R,{TEXT("总统！这个角度绝了，您往左站点，再左，出画了。"),TEXT("我粉丝 315 了。多的那三个是我姑、我舅、我妈。"),TEXT("哎总统，码头往哪边走来着？")});
    case Xiaohu:return One(G,R,{TEXT("哦，总统。"),TEXT("等我打完这把。……行了，输了，您说吧。"),TEXT("我作业写完了。您别跟我妈说我在这儿。")});
    case Fang:return Wet?FString(TEXT("膝盖疼了一早上，明天准下雨，您等着看。")):One(G,R,{TEXT("早上好！昨晚转您那篇养生文章看了没有？"),TEXT("总统，广场舞缺个领队的，您来不来？"),TEXT("我膝盖今天没事，您放心晒被子。")});
    default:return FString(ResidentLines[(R.Color+G.S.Day)%12]);
    }
}
FComplaint WorstOf(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);FComplaint Worst;
    for(const auto& Part:Parts)if(Part.Value<Worst.Value){Worst.Label=Part.Label;Worst.Why=Part.Why;Worst.Value=Part.Value;}
    const FString& T=Worst.Label;
    if(T==Reason::Homeless||T==Reason::NoHouse)Worst.Kind=G.Locked(Apt)?int(Home):int(Apt);
    else if(T==Reason::PoorHome)Worst.Kind=Park;
    else if(T==Reason::Dirty)Worst.Kind=Recycle;
    else if(T==Reason::NoWater)Worst.Kind=Well;
    else if(T==Reason::NoPower)Worst.Kind=Wind;
    else if(T==Reason::NoFood)Worst.Kind=L.Built(Market)?int(Kitchen):int(Market);
    else if(T==Reason::FarWork)Worst.Kind=Stop;
    if(Worst.Kind>=0&&G.Locked(Worst.Kind))Worst.Kind=-1;
    return Worst;
}
FString TalkHow(const FSim& G,const FTILand& L,const FTIPerson& R,FComplaint& Worst)
{
    Worst=WorstOf(G,L,R);const int Voice=VoiceOf(R);const FString& T=Worst.Label;
    if(Worst.Value<=-3)
    {
        if(Voice==Shuisheng)return T==Reason::NoWater?TEXT("停水了。三回。"):T==Reason::NoPower?TEXT("跳闸。"):T==Reason::Dirty?TEXT("脏。"):Worst.Why==WhyPay?TEXT("钱少。"):Worst.Why==WhyTired?TEXT("困。"):Worst.Why==WhyFar?TEXT("远。"):Worst.Why==WhyFood?TEXT("饿。"):TEXT("屋里吵。睡不着。");
        if(T==Reason::Homeless)return One(G,R,{TEXT("我现在还借睡别人家沙发呢。总统，有空房给我留一间呗。"),TEXT("行李到现在都没拆，没地方拆。")});
        if(T==Reason::PoorHome)return One(G,R,{TEXT("窗户一开就吵，关上又闷。你去我那屋住一晚就知道了。"),TEXT("楼下黑灯瞎火的，我回家得开手电。")});
        if(T==Reason::Dirty)return One(G,R,{TEXT("你看看街上那垃圾，海鸥都开始挑食了。"),TEXT("昨天踩了块香蕉皮，没摔着，丢人。")});
        if(T==Reason::NoWater)return One(G,R,{TEXT("洗头洗到一半停水，我顶着一头沫子下楼买的矿泉水。"),TEXT("冲个马桶都得看日子，你说这叫什么事。")});
        if(T==Reason::NoPower)return One(G,R,{TEXT("空调和冰箱我只能开一个，你说我选哪个？"),TEXT("昨晚跳闸，冰棍全化了，我一口气吃了六根。")});
        if(T==Reason::NoFood)return One(G,R,{TEXT("下了班一家开门的都没有。我泡面三个口味都轮了四遍了。"),TEXT("昨天绕岛走了一圈找饭吃，最后啃了包饼干。")});
        if(T==Reason::Broke)return One(G,R,{TEXT("这月才过一半，卡里剩两位数了。"),TEXT("信用卡最低还款我都凑不出来，别问我请不请客。")});
        if(T==Reason::HighRent)return One(G,R,{TEXT("我给你打工，挣的钱又当房租交给你，合着我白干。"),TEXT("房租能不能降点？我同学在市区租得都比我便宜。")});
        if(T==Reason::NoHouse)return TEXT("想换个房子，全岛一间空的都没有。我钱都准备好了，花不出去。");
        if(T==Reason::Jobless)return One(G,R,{TEXT("我都歇出毛病来了。哪儿缺人你喊我一声。"),TEXT("天天在家待着，手机充电器都比我忙。")});
        if(T==Reason::FarWork)return One(G,R,{TEXT("上班路上一个小时，在一个岛上。说出去都没人信。"),TEXT("等我走到店里，人已经没电了。")});
        if(T==Reason::LowPay)return One(G,R,{TEXT("隔壁金沙国一天多给八十。我没别的意思，就是跟您提一句。"),TEXT("我妈问我一个月挣多少，我说信号不好，给挂了。")});
        if(T==Reason::AllDay)return One(G,R,{TEXT("从开门站到关门，我鞋都大了一码。"),TEXT("全天班上得我，昨天跟自己家门说欢迎光临。")});
        if(T==Reason::NoOff)return One(G,R,{TEXT("别人过周末，我看别人过周末。"),TEXT("今天周几？我真不知道，反正都上班。")});
        if(T.StartsWith(Reason::Streak))return With(TEXT("我{A}了。昨天给客人找钱，把自己公交卡找出去了。"),T);
        if(T==Reason::News)return TEXT("岛上最近这些事闹的，我都没睡好。");
    }
    switch(Voice)
    {
    case Guixiang:return One(G,R,{TEXT("好着呢，就是水生又跟客人吹他那条鱼，我耳朵都起茧了。"),TEXT("忙是忙，账上有进项就行。你脸色不行啊，晚上过来喝碗汤。")});
    case Shuisheng:return One(G,R,{TEXT("还行。"),TEXT("网破了个洞。补好了。")});
    case Wumin:return One(G,R,{TEXT("总的来说不错，数据我可以发你一份。"),TEXT("这次班上平均分涨了 1.5，我算了两遍。")});
    case Zhou:return One(G,R,{TEXT("有活干就行，问那么多。"),TEXT("腰疼。没事，干上活就不疼了。")});
    case Maomao:return One(G,R,{TEXT("这周就糊了一炉，环比大幅改善。"),TEXT("挺好。辞职的事我妈终于知道了，骂了我四十分钟。")});
    case Dapeng:return One(G,R,{TEXT("美得很！就是昨天又走错门，拿钥匙捅了人家半天。"),TEXT("昨天那条视频播放过千了，底下全在问我身后那只海鸥。")});
    case Xiaohu:return One(G,R,{TEXT("还行吧，网再快点就好了。"),TEXT("没什么事。……老师找你了？没有就好。")});
    case Fang:return One(G,R,{TEXT("好得很！今天一万两千步，你多少？"),TEXT("昨天教她们新动作，全队就我一个跳对的。")});
    default:break;
    }
    TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);const FMoodPart* Best=nullptr;for(const auto& Part:Parts)if(Part.Value>0&&(!Best||Part.Value>Best->Value))Best=&Part;
    const FString Good=Best?Best->Label:FString();
    if(Good==Reason::GoodHome)return One(G,R,{TEXT("住得挺好，窗户一开就是海，就是海鸥起得比我早。"),TEXT("我那屋朝南，被子一晒一个准。")});
    if(Good==Reason::Tidy)return TEXT("街上扫得真干净，我都不好意思随手扔瓜子壳了。");
    if(Good==Reason::Services)return L.Built(Clinic)?TEXT("上回扭了脚，两步就到诊所，方便。"):L.Built(Park)?TEXT("下班去公园坐会儿，遛狗的比狗还多。"):TEXT("孩子上学走五分钟，我能多睡半小时。");
    if(Good==Reason::Handy)return L.Built(ParcelStation)?TEXT("快递能送到岛上了，我这钱包就遭殃了。"):TEXT("下了班打场球，一场没赢过，开心。");
    if(Good==Reason::Fond)return TEXT("挺好，跟你我还能装？");
    if(Good==Reason::Couple)return TEXT("好着呢，昨天对象给我做饭，盐放了两遍。");
    if(Good==Reason::GoodPay)return TEXT("钱按时到账，没什么可抱怨的。非要说的话，再多点也行。");
    if(Good==Reason::Raised)return TEXT("上回加的那笔，我换了个床垫，腰不疼了。");
    if(Good==Reason::TwoOff)return TEXT("一周歇两天，我都不敢跟以前的同事说。");
    if(Good==Reason::News)return TEXT("最近岛上挺热闹，我手机都存满了。");
    return TEXT("还行，没什么大事。");
}
FString TalkWish(const FSim& G,const FTIPerson& R)
{
    const int Voice=VoiceOf(R);const FString Name=Goods[FMath::Clamp(R.Wish,0,int(CountItems)-1)].Label;
    if(R.GiftDay==G.S.Day)return One(G,R,{TEXT("你今天刚给过我，再要我成什么人了。"),TEXT("不缺，今天那个还没吃完呢。")});
    if(Voice==Shuisheng)return Name+TEXT("。");
    if(Voice==Xiaohu)return With(TEXT("{A}吧。随便，都行。"),Name);
    if(Voice==Maomao)return With(TEXT("有个小需求：{A}，一个就行。优先级不高，但是挺急的。"),Name);
    switch(R.Wish)
    {
    case Berry:return One(G,R,{TEXT("都说蓝莓对眼睛好。就我这手机看的，得吃两筐。"),TEXT("想吃蓝莓，就一小盒，超市那种太酸了。")});
    case Tomato:return One(G,R,{TEXT("想做番茄炒蛋，蛋有了，缺番茄。"),TEXT("番茄有没有？我就想切开撒点糖吃。")});
    case Fish:return One(G,R,{TEXT("家里来亲戚，点名要吃海鱼，我总不能说岛上没有吧。"),TEXT("想蒸条海鱼。住海边吃不上鱼，说出去丢人。")});
    case Juice:return One(G,R,{TEXT("想喝果茶，少冰。别跟我说多喝热水。"),TEXT("路过奶茶店三回了，队太长，没排。")});
    case Carrot:return One(G,R,{TEXT("有胡萝卜没？我家兔子两天没理我了。"),TEXT("炖牛腩就差根胡萝卜，火都开了。")});
    case Shell:return One(G,R,{TEXT("侄子手工课要交贝壳，得是整个的，我捡的全是碎的。"),TEXT("想要个贝壳放窗台上，好看的那种，别拿吃剩的糊弄我。")});
    case Bread:return One(G,R,{TEXT("早上起不来，你给我带个面包就行。"),TEXT("冰箱里就剩半瓶果酱了，缺个面包。")});
    case Cheese:return One(G,R,{TEXT("想烤个比萨，就差芝士了。其实还差个烤箱。"),TEXT("想吃芝士，拉丝的那种。减肥的事明天再说。")});
    case Honey:return One(G,R,{TEXT("嗓子哑三天了，想冲点蜂蜜水。"),TEXT("有蜂蜜没？我妈非说睡前喝这个管用。")});
    case Melon:return One(G,R,{TEXT("馋哈密瓜了。买一整个又吃不完，你说气不气。"),TEXT("天热，就想抱半个哈密瓜拿勺挖。")});
    case Stew:return Voice==Guixiang?FString(TEXT("想吃口别人做的烤鱼。我自己做的，闻都闻饱了。")):One(G,R,{TEXT("桂香家的烤鱼我闻了一礼拜了，一口没吃上。"),TEXT("想吃烤鱼，多放辣。今天谁劝都没用。")});
    case Pie:return One(G,R,{TEXT("想吃南瓜派，就一块，不用热。"),TEXT("上回那个南瓜派谁做的？还有没有？")});
    default:return With(TEXT("想要{A}，没有也没事。"),Name);
    }
}
FString TalkNews(const FSim& G,const FTILand& L,const FTIPerson& R,int Round)
{
    TArray<FString> Out;const auto& S=G.S;
    // Tomorrow, from the same forecast the phone shows
    switch(G.Forecast(S.Day+1))
    {
    case Showers:if(Falls(S.Day+1,Showers)==EFall::Rain)Out.Add(TEXT("明天有雨，晒外头的东西记得收。来玩的人也少。"));break;
    case Gale:Out.Add(TEXT("明天刮大风，船开不开都两说，你少备点货。"));break;
    case Heat:Out.Add(TEXT("明天热得要命，卖冷饮的要忙疯了，你多备点料。"));break;
    case Sunny:Out.Add(TEXT("明天大晴天，码头那边肯定一堆人。"));break;
    default:break;
    }
    // Somebody is about to leave
    for(const auto& Other:L.People)if(Other.Notice&&Other.Id!=R.Id){Out.Add(With(TEXT("{A}这两天在看船票。你去聊聊，别说是我说的。"),Other.Name));break;}
    // What fetches a good price today
    int Best=-1;double Most=1.12;for(int I=0;I<GrainSeed;++I)if(const double Share=double(L.Prices[I])/FMath::Max(1,Goods[I].Price);Share>Most){Most=Share;Best=I;}
    if(Best>=0){const int Have=L.Stocks[Best]+S.Pack[Best];Out.Add(Have>2?With(TEXT("今天{A}收得贵，你不是还有 {B} 份吗？赶紧的。"),Goods[Best].Label,Cash(Have)):With(TEXT("今天{A}收得贵，一份 {B}。可惜你没有。"),Goods[Best].Label,Yuan(G.Price(Best))));}
    // The busiest shop of yesterday, and one that ran out
    const FTIShop* Busy=nullptr;const FTIShop* Empty=nullptr;
    for(const auto& Shop:S.Market.Shops)if(Shop.Island==S.Local&&Shop.Past.Num()&&L.ById(Shop.Place))
    {
        if(!Busy||Shop.Past[0].Served>Busy->Past[0].Served)Busy=&Shop;
        if(Shop.Past[0].Lost.IsValidIndex(LossStock)&&Shop.Past[0].Lost[LossStock]>3&&(!Empty||Shop.Past[0].Lost[LossStock]>Empty->Past[0].Lost[LossStock]))Empty=&Shop;
    }
    if(Busy&&Busy->Past[0].Served>8)Out.Add(With(TEXT("昨天就数{A}人多，{B} 个，我坐对面数的。"),Plans[L.ById(Busy->Place)->Kind].Label,Cash(Busy->Past[0].Served)));
    if(Empty)Out.Add(With(TEXT("昨天{A}又卖断货了，后头排队的 {B} 个人扭头就走。"),Plans[L.ById(Empty->Place)->Kind].Label,Cash(Empty->Past[0].Lost[LossStock])));
    // What guests grumble about
    for(const auto& Gripe:Gripes(S,3))
    {
        const TCHAR* Text=nullptr;
        switch(Gripe.Moment)
        {
        case BadToilet:Text=TEXT("有个客人问了我三遍厕所在哪儿。我说您忍忍，我也想知道。");break;
        case BadSignal:Text=TEXT("客人举着手机满街找信号，胳膊都举酸了。");break;
        case BadPrice:Text=TEXT("昨天听见两个客人算账，算完说这顿够他们在家吃一礼拜。");break;
        case BadDirt:Text=TEXT("客人拍照先挑地方，挑半天，说哪儿都有垃圾袋。");break;
        case BadNoise:Text=TEXT("住店的客人一早退房，说隔壁响到半夜两点。");break;
        case BadRoom:Text=TEXT("昨天有一家子拖着箱子转了一圈，没床，坐船回去了。");break;
        case BadQueue:Text=TEXT("昨天那队排的，前头的人都聊成老熟人了。");break;
        case BadUnmet:Text=TEXT("昨天有个客人转了一圈跟我说，这岛上怎么什么都没有。");break;
        default:break;
        }
        if(Text){Out.Add(Text);break;}
    }
    // Couples and long faces
    for(const auto& Other:L.People)if(Other.Partner>Other.Id&&Other.Id!=R.Id&&Other.Partner!=R.Id)if(const auto* Match=L.Person(Other.Partner);Match&&!L.People.ContainsByPredicate([&](const auto& Kid){return Kid.Parent&&(Kid.Parent==Other.Id||Kid.Parent==Match->Id);})){Out.Add(With(TEXT("{A}跟{B}好上了，全岛就剩那两个人以为没人知道。"),Other.Name,Match->Name));break;}
    const FTIPerson* Sour=nullptr;for(const auto& Other:L.People)if(Other.Id!=R.Id&&!Other.Notice&&Other.Mood<48&&(!Sour||Other.Mood<Sour->Mood))Sour=&Other;
    if(Sour)
    {
        static const TCHAR* Whys[CountWhy]={TEXT("嫌钱少"),TEXT("累的"),TEXT("住得不顺心"),TEXT("家里老停水停电"),TEXT("嫌上班远"),TEXT("天天吃不上热饭"),TEXT("问了也不说")};
        Out.Add(With(TEXT("{A}最近脸拉得老长，{B}。"),Sour->Name,Whys[FMath::Clamp(WhyUnhappy(G,L,*Sour),0,int(CountWhy)-1)]));
    }
    for(const auto& B:L.Places)if(B.Kind==Field&&B.Ripe()){Out.Add(With(TEXT("你地里{A}熟了，再不收鸟就替你收了。"),Goods[B.Crop].Label));break;}
    if(Out.Num()<4)Out.Add(TEXT("老范昨晚又发语音了，五十九秒，四十秒是海边的风。"));
    if(Out.Num()<4)Out.Add(TEXT("有人拿老范的保温杯种葱了。我没说是谁。"));
    return Out[((R.Id*7+S.Day*3)%Out.Num()+Round)%Out.Num()];
}
FString TalkThanks(const FSim& G,const FTIPerson& R)
{
    switch(VoiceOf(R))
    {
    case Guixiang:return One(G,R,{TEXT("哎你看你，来就来还带东西。坐着别动，我给你盛碗汤。"),TEXT("哟，真拿来了！我早上还念叨呢。")});
    case Shuisheng:return One(G,R,{TEXT("行。……谢了。"),TEXT("放那儿吧。鱼给你留一条。")});
    case Wumin:return One(G,R,{TEXT("谢谢总统。我记到表格里了，回头还您。"),TEXT("您怎么知道我要这个？我没跟别人说过啊。")});
    case Zhou:return One(G,R,{TEXT("谁让你买的。……放桌上。"),TEXT("这成色也就一般。行了，我收着。")});
    case Maomao:return One(G,R,{TEXT("收到！响应速度很快，给您打五星。"),TEXT("感动，我要写进周报。没人看我也写。")});
    case Dapeng:return One(G,R,{TEXT("哇先别动，我拍一张。……好了，可以给我了。"),TEXT("够意思！下条视频片尾感谢您，字小点别介意。")});
    case Xiaohu:return One(G,R,{TEXT("哦。谢谢。"),TEXT("放那儿就行，我打完这把。")});
    case Fang:return One(G,R,{TEXT("哎呀破费了破费了，我转您一篇文章，讲这个怎么吃。"),TEXT("总统人真好！晚上我在街坊群里夸您，记得来看。")});
    default:return One(G,R,{TEXT("真给我啊？那我不客气了。"),TEXT("我随口一说，您还真记住了。"),TEXT("哎哟，正好正好。下回我请您。"),TEXT("谢了啊，多少钱？……不要钱？那下回我还说。"),TEXT("总统大气，我这就跟街坊们显摆去。")},R.Wish);
    }
}
FString TalkRaise(const FSim& G,const FTIPerson& R)
{
    return VoiceOf(R)==Shuisheng?FString(TEXT("行。……真的？")):One(G,R,{TEXT("真的？那我今天桌子多擦两遍。"),TEXT("总统您早说嘛，我简历都改一半了。"),TEXT("谢谢总统！先别告诉我妈，她非让我存起来。")});
}
FString TalkRest(const FSim& G,const FTIPerson& R)
{
    return VoiceOf(R)==Shuisheng?FString(TEXT("好。去钓鱼。")):One(G,R,{TEXT("明天？那我把闹钟全删了。"),TEXT("太好了，我要睡到中午，谁也别敲门。"),TEXT("行，那我去街口理个发。")});
}
FString TalkHeard(const FSim& G,const FTIPerson& R,bool Wanted,bool Stays)
{
    if(Wanted&&Stays)return One(G,R,{TEXT("行，那我再干干看。船票我退了，扣了二十块手续费。"),TEXT("您都这么说了，我再走就不像话了。")});
    if(Wanted)return One(G,R,{TEXT("让我再想两天吧。船票先不退。"),TEXT("我知道您为难。可我也难啊。")});
    return One(G,R,{TEXT("没事，说出来舒服多了。"),TEXT("哎，也没什么大事，就是想找个人念叨两句。说完了。"),TEXT("您还真听啊？以前老范在的时候，我一开口他就看表。")});
}
const TCHAR* TalkPromise(int Kind)
{
    switch(Kind)
    {
    case Home:return TEXT("我去建栋小楼");
    case Apt:return TEXT("我去建栋公寓楼");
    case Park:return TEXT("我在楼下建座公园");
    case Recycle:return TEXT("我去建座环卫站");
    case Well:return TEXT("我去加座净水站");
    case Wind:return TEXT("我去加台发电机");
    case Market:return TEXT("我去开家便利店");
    case Kitchen:return TEXT("我去开家大排档");
    case Stop:return TEXT("我去建个公交站");
    default:return TEXT("我想想办法");
    }
}
}
