#include "IslandAffairs.h"
#include "HarborAffairs.h"
#include "HarborHUD.h"
#include "IslandAbroad.h"
#include "IslandModules.h"
#include "IslandPolitics.h"
#include "IslandPress.h"
#include "IslandSim.h"
#include "IslandTreasury.h"

namespace Tide
{
const TArray<FAffair>& Affairs()
{
    using namespace Harbor;
    static const TArray<FAffair> List={
    {TEXT("海盗剧组"),TEXT("副导演小顾"),46,Harbor::Camera,TEXT("总统您好，我们想在贵国拍一部海盗片，拍两周。有一场戏要炸一条船，放心，是我们自己的船。"),
      {{TEXT("批准拍摄"),{{GainDollars,220},{GainFame,5},{GainReef,-3}},100,{},TEXT("船炸了三次才沉，导演说第一次最好。")},{TEXT("限外海拍"),{{GainDollars,120},{GainFame,3}},100,{},TEXT("主角晕船，海盗戏拍成了医生戏。")},{TEXT("拒绝入境"),{{GainFaction,3,Greens}},100,{},TEXT("他们去了金沙国，听说把码头炸了。")}},2},
    {TEXT("王室蜜月"),TEXT("诺尔侍从官"),117,Harbor::Crown,TEXT("王子殿下想来度蜜月。请勿声张，请勿围观，另外殿下对菠萝过敏。"),
      {{TEXT("清场三天"),{{GainDollars,260},{GainFaction,-4,Merchants},{GainFame,3}},100,{},TEXT("他们走的时候带了四十斤椰子。")},{TEXT("照常营业"),{{GainFame,8},{GainMood,3}},70,{{GainFame,-3},{GainBond,-6,Norland}},TEXT("王妃在大排档划拳赢了三桌人。"),TEXT("有人端了一盘菠萝。")},{TEXT("婉言回绝"),{},100,{},TEXT("他们改去爬山了，王子崴了脚。")}},3,Hotel},
    {TEXT("蟹群普查"),TEXT("学者鲁本"),49,Harbor::Eye,TEXT("我来数椰子蟹。上一次有人数是 1974 年，他数到一半睡着了。我需要一间屋子、一盏头灯，和两个不怕夹的人。"),
      {{TEXT("派人协助"),{{GainYuan,-60},{GainFaction,5,Greens},{GainFame,3}},100,{},TEXT("一共 6,214 只。他说有一只可能数了两遍。")},{TEXT("婉拒协助"),{{GainFame,1}},100,{},TEXT("他数到 900 只的时候被夹了，重新开始。")}},1},
    {TEXT("流星雨"),TEXT("米娜"),2,Star,TEXT("今晚有流星雨，十年最大的一次。全国把灯关两个小时，肉眼就能看见银河。就是店铺也得黑着。"),
      {{TEXT("全国熄灯"),{{GainMood,8},{GainFame,6},{GainYuan,-120}},80,{{GainMood,2},{GainYuan,-120}},TEXT("全国躺在沙滩上，没人说话，除了方姨。"),TEXT("多云。大家摸黑回家，周师傅摔了一跤。")},{TEXT("照常亮灯"),{{GainMood,-2}},100,{},TEXT("小贝说他看见一颗，其实是飞机。")}},1},
    {TEXT("变更时区"),TEXT("萨米"),40,Harbor::Clock,TEXT("我研究了一下，把日期变更线往东挪一点，我们就是全世界第一个过新年的国家。代价是今年少一个星期四。"),
      {{TEXT("东移时区"),{{GainFame,9},{GainFaction,-3,Workers},{GainYuan,-80}},100,{},TEXT("第一个新年来了八家电视台，都问我们在哪。")},{TEXT("维持现状"),{{GainFaction,2,Elders}},100,{},TEXT("星期四保住了，没有人注意到。")}},3},
    {TEXT("漂流钢琴"),TEXT("托诺"),1,Harbor::Music,TEXT("海上漂来一架钢琴。能响。"),
      {{TEXT("摆在码头"),{{GainMood,5},{GainFame,2}},100,{},TEXT("现在每天早上六点都有人弹，只会弹半首。")},{TEXT("公开出售"),{{GainYuan,180}},100,{},TEXT("买家拆开一看，里面有一窝螃蟹。")},{TEXT("捐给学校"),{{GainFaction,5,Youth},{GainMood,2}},100,{},TEXT("校歌终于有伴奏了，比原来更难听。")}},0},
    {TEXT("外礁沉船"),TEXT("潜水员阿德"),108,Harbor::Boat,TEXT("我在外礁底下看见一条沉船，三百年往上，里面有箱子。捞上来得租船，也可能箱子里装的是石头。"),
      {{TEXT("出资打捞"),{{GainDollars,420},{GainFame,5}},55,{{GainDollars,-90}},TEXT("两箱银币，一箱纽扣。纽扣也挺好看。"),TEXT("一箱石头，一箱更大的石头。")},{TEXT("开放潜点"),{{GainFame,6},{GainReef,-2}},100,{},TEXT("每个潜下去的人都说箱子动了一下。")},{TEXT("原址保护"),{{GainFaction,4,Elders},{GainReef,1}},100,{},TEXT("方姨说本来就该这样，人家睡着呢。")}},2},
    {TEXT("迷航邮轮"),TEXT("邮轮船长"),134,Ship,TEXT("不好意思，这里是金沙国吗？不是？可是我船上三千人已经换好泳衣了。"),
      {{TEXT("将错就错"),{{GainDollars,300},{GainBond,-12,Jinsha},{GainFame,3}},100,{},TEXT("晚上才有人发现，已经买了四百件 T 恤。")},{TEXT("指明航向"),{{GainBond,10,Jinsha},{GainTrust,3}},100,{},TEXT("老乔打电话来道谢，语气很不习惯。")},{TEXT("靠岸半天"),{{GainDollars,140},{GainFame,2}},100,{},TEXT("半天够他们把冰棍买光。")}},1},
    {TEXT("跑道海龟"),TEXT("巡逻员"),21,CoralIcon,TEXT("海龟爬上跑道下蛋了，一百多枚。孵出来要五十天。今天有两班飞机。"),
      {{TEXT("航班改道"),{{GainFaction,7,Greens},{GainFame,5},{GainDollars,-60}},100,{},TEXT("五十天后，全国停下来看它们过马路。")},{TEXT("转移龟卵"),{{GainFaction,-3,Greens}},60,{{GainFaction,-8,Greens},{GainFame,-3}},TEXT("搬了三个小时，海龟妈妈全程监督。"),TEXT("搬的时候有人拍了视频，配了很悲的音乐。")}},5,Airport},
    {TEXT("联合罢工"),TEXT("工会代表老葛"),79,Harbor::Megaphone,TEXT("码头、环卫、电厂都停了。也没别的，物价涨了，工资没动。我们在门口坐着，不吵，有带凳子。"),
      {{TEXT("发放补贴"),{{GainYuan,-400},{GainFaction,8,Workers}},100,{},TEXT("他们走的时候把凳子摆齐了。")},{TEXT("劳资谈判"),{{GainFaction,4,Workers},{GainYuan,-120}},65,{{GainFaction,-6,Workers},{GainMood,-3}},TEXT("谈到半夜，谈成了，还顺便修好了会议室的灯。"),TEXT("谈崩了，灯也没修好。")},{TEXT("不予理会"),{{GainFaction,-9,Workers},{GainFaction,3,Merchants}},100,{},TEXT("第三天他们自己散了，凳子留在门口。")}},3},
    {TEXT("邻国求援"),TEXT("莫鲁总统"),37,Dollar,TEXT("邻居，说来不好意思，我们国库只剩一把锁了。能不能借两千美元？用海龟担保。"),
      {{TEXT("批准借款"),{{GainDollars,-200},{GainBond,20,Moru},{GainTrust,4}},100,{},TEXT("他真的牵来一只海龟，我们没收。")},{TEXT("援助海鱼"),{{GainBond,9,Moru},{GainGoods,-20,Tide::Fish}},100,{},TEXT("他们回了一张贺卡，全国签名，九十一个。")},{TEXT("婉拒借款"),{{GainBond,-8,Moru}},100,{},TEXT("他说理解，走之前帮我们扶了一下旗杆。")}},2},
    {TEXT("海上难民"),TEXT("巡逻船长"),132,Harbor::Friends,TEXT("外海漂来一条船，十二个人，家里那座岛淹了。他们说会种地，会补网，有一个会修收音机。"),
      {{TEXT("接收安置"),{{GainPeople,12},{GainFaction,5,Youth},{GainFaction,-3,Workers},{GainTrust,5}},100,{},TEXT("会修收音机的那位，第二天就把全国的收音机修好了，三台。")},{TEXT("补给送离"),{{GainTrust,-3},{GainFaction,-2,Elders}},100,{},TEXT("他们朝北去了，方姨站在码头看了很久。")}},2},
    {TEXT("离岸总部"),TEXT("加密富豪"),30,Harbor::Bolt,TEXT("我要把全球总部搬来你们国家。条件很简单：不收税，不问问题，每天供四十度电。"),
      {{TEXT("批准入驻"),{{GainDollars,380},{GainTrust,-8},{GainFaction,-4,Greens}},60,{{GainTrust,-10},{GainFame,-3}},TEXT("他每天只来海里游泳，总部是一把躺椅。"),TEXT("三天后他不见了，留下四十台很烫的机器。")},{TEXT("照章纳税"),{{GainTrust,3},{GainFaction,3,Workers}},100,{},TEXT("他问什么叫照章。")}},4},
    {TEXT("冠名赞助"),TEXT("汽水商代表"),22,Harbor::Percent,TEXT("我们想买贵国的命名权，一年。不改全名，就在后面加个小小的括号。"),
      {{TEXT("签署合约"),{{GainDollars,500},{GainFaction,-7,Elders},{GainFame,-2}},100,{},TEXT("护照上多了一行小字，还挺清爽。")},{TEXT("改冠黄鸭"),{{GainDollars,160}},100,{},TEXT("海边那只鸭子现在戴着汽水帽。")},{TEXT("拒绝冠名"),{{GainFaction,6,Elders},{GainMood,3}},100,{},TEXT("方姨当天晚上跳了三个小时。")}},4,Duck},
    {TEXT("征集国歌"),TEXT("米娜"),2,Harbor::Music,TEXT("我们到现在没有国歌。上次颁奖，人家放了一首《生日快乐》。征集来三首，您定。"),
      {{TEXT("方姨曲目"),{{GainFaction,6,Elders},{GainMood,3}},100,{},TEXT("适合跳，不适合站着唱。")},{TEXT("小贝曲目"),{{GainFaction,7,Youth},{GainFaction,-3,Elders}},100,{},TEXT("前奏有一分半，运动员领完奖都下来了。")},{TEXT("沿用旧曲"),{{GainFame,5}},100,{},TEXT("每次升旗，都有人以为自己过生日。")}},1},
    {TEXT("奥运名额"),TEXT("体育专员"),57,Harbor::Swim,TEXT("奥运会给了我们一个名额，五十米自由泳。我们国家最快的是托诺部长，他说他不游，他只划船。"),
      {{TEXT("派小贝去"),{{GainFame,7},{GainFaction,5,Youth},{GainDollars,-50}},100,{},TEXT("他最后一个到，全场起立鼓掌。他说水很凉快。")},{TEXT("办选拔赛"),{{GainMood,5},{GainFame,4},{GainYuan,-90}},100,{},TEXT("冠军是便利店的收银员，她说平时赶船练的。")},{TEXT("放弃名额"),{{GainFaction,-4,Youth}},100,{},TEXT("电视里五十米只有七个人，第八道空着，解说念了我们的名字。")}},2},
    {TEXT("鲨鱼惊魂"),TEXT("大鹏"),5,Harbor::Wave,TEXT("有个游客拍到鳍了！视频三百万播放！评论全在问还能不能下水！"),
      {{TEXT("封滩三天"),{{GainFame,-3},{GainMood,-1},{GainTrust,3}},100,{},TEXT("第三天查清了，是一块冲浪板。")},{TEXT("办鲨鱼节"),{{GainFame,8},{GainYuan,260}},75,{{GainFame,-5}},TEXT("鲨鱼帽卖断货，真鲨鱼没来。"),TEXT("真鲨鱼来了。没人受伤，摊子全跑光了。")},{TEXT("澄清误传"),{{GainFame,3}},50,{{GainFame,-4},{GainTrust,-4}},TEXT("没人深究。"),TEXT("海豚专家连夜发了长文。")}},2,Beach},
    {TEXT("漂流货柜"),TEXT("海关关长"),67,Container,TEXT("沙滩上冲来一个集装箱，里面是一万两千只橡皮鸭。没有寄件人。"),
      {{TEXT("分发国民"),{{GainMood,6}},100,{},TEXT("平均每人二十多只，浴缸已经坐不下人了。")},{TEXT("充作特产"),{{GainYuan,240},{GainFame,2}},100,{},TEXT("游客以为是特产。")},{TEXT("联系失主"),{{GainTrust,5}},100,{},TEXT("找到了，对方说送我们了，求我们别寄回去。")}},1},
    {TEXT("大使丢鞋"),TEXT("诺尔大使"),117,Harbor::Question,TEXT("昨晚有一只椰子蟹拿走了我的左脚皮鞋。我认为这不是外交事件，但我需要一只左脚的鞋。"),
      {{TEXT("全岛搜寻"),{{GainBond,9,Norland},{GainYuan,-40}},100,{},TEXT("在一个洞里找到了，还有十六只别的左脚的鞋。")},{TEXT("赔双拖鞋"),{{GainBond,4,Norland}},100,{},TEXT("他穿着去开了国际大会，有人问在哪买的。")},{TEXT("婉拒搜寻"),{{GainBond,-8,Norland},{GainMood,2}},100,{},TEXT("他亲自去找了，还跟螃蟹对视了一会儿。")}},5},
    {TEXT("沙滩巡演"),TEXT("巡演经纪人"),46,Harbor::Star,TEXT("我们家艺人的世界巡演，中间空一天，想在你们沙滩唱。保密，别问是谁。他需要一台钢琴和一吨冰。"),
      {{TEXT("批准举办"),{{GainFame,10},{GainYuan,320},{GainMood,4}},80,{{GainYuan,-160},{GainFame,2}},TEXT("唱到一半停电，他清唱，全场拿手机照着他。"),TEXT("冰先到了，人没到。全国吃了三天刨冰。")},{TEXT("婉拒申请"),{{GainFaction,3,Elders},{GainFaction,-4,Youth}},100,{},TEXT("他去金沙国唱了，风把声音吹过来，听得还挺清楚。")}},3},
    {TEXT("课本错印"),TEXT("米娜"),2,SchoolCap,TEXT("新课本印好了，地图上我们的国家印在装订线里，翻开正好看不见。重印要六千。"),
      {{TEXT("出资重印"),{{GainYuan,-600},{GainFaction,5,Youth},{GainFaction,3,Elders}},100,{},TEXT("新版我们印大了三倍，邻国有意见。")},{TEXT("手绘补齐"),{{GainMood,3},{GainFaction,2,Youth}},100,{},TEXT("画出来四十六个形状，没有一个重样。")}},3,School},
    {TEXT("野猪闯院"),TEXT("周师傅"),3,Harbor::Warn,TEXT("山上那头野猪又下来了，拱了我刚铺的草皮。它现在躺在总统府门口，叫不醒。"),
      {{TEXT("驱赶上山"),{{GainYuan,-20}},100,{},TEXT("赶了半天，它自己散步回去的。")},{TEXT("封为国宝"),{{GainFame,6},{GainFaction,4,Greens},{GainMood,2}},100,{},TEXT("它不知道自己是国宝，草皮照拱。")},{TEXT("充作加餐"),{{GainMood,4},{GainFaction,-8,Greens},{GainFame,-2}},100,{},TEXT("全国吃了一顿，环保派那天没来。")}},1},
    {TEXT("后台漏洞"),TEXT("少年黑客"),104,Wifi,TEXT("您好，我昨天不小心进了你们国库的后台，密码是 123456。我什么也没动，就把字体改好看了一点。"),
      {{TEXT("聘为顾问"),{{GainFaction,6,Youth},{GainTrust,3},{GainYuan,-60}},100,{},TEXT("新密码很安全，孟行长已经被锁在外面两次。")},{TEXT("通知家长"),{{GainMood,2}},100,{},TEXT("他妈妈也觉得字体好看。")},{TEXT("移交警局"),{{GainFaction,-6,Youth},{GainFaction,2,Elders}},100,{},TEXT("警察到了以后，请他顺便看了下打印机。")}},3},
    {TEXT("灯塔交接"),TEXT("守塔人老秦"),130,Lighthouse,TEXT("我守了三十一年灯塔，今年退休。没人愿意接，年轻人说上面没信号。您看是装个自动的，还是再找找？"),
      {{TEXT("改自动灯"),{{GainYuan,-180},{GainTrust,2}},100,{},TEXT("他每天晚上还是上去看一眼，说机器没有他准。")},{TEXT("留任带徒"),{{GainFaction,6,Elders},{GainFaction,3,Fishers}},65,{{GainTrust,-3},{GainFaction,-3,Fishers}},TEXT("徒弟是毛毛的表弟，第一天就把早饭烤糊了，灯倒是亮着。"),TEXT("徒弟睡着了，灯灭了一晚，有条船绕着我们转了三圈。")}},2,Beacon},
    {TEXT("地下换汇"),TEXT("孟行长"),4,Harbor::Bank,TEXT("码头边那家杂货铺，买一包盐能顺便换两千美元，汇率比央行牌价高一截。店主说他只是找零找错了。"),
      {{TEXT("查封没收"),{{GainDollars,180},{GainFaction,-5,Merchants},{GainTrust,2}},100,{},TEXT("搜出三本账，记在烟盒背面，字还挺工整。")},{TEXT("招安设点"),{{GainYuan,-90},{GainTrust,4},{GainFaction,3,Merchants}},100,{},TEXT("杂货铺挂上了特许代兑牌，盐反而卖断货了。")},{TEXT("睁一只眼"),{{GainFaction,4,Merchants},{GainMood,2}},100,{},TEXT("孟行长每天路过都咳嗽一声，店主就给他递根冰棍。")}},3},
    {TEXT("夜半快艇"),TEXT("海关关长"),67,Harbor::Boat,TEXT("昨晚截住一条没开灯的快艇，一船免税洋酒和罐头。船老大说是给表舅祝寿的，表舅今年过第四次八十大寿了。"),
      {{TEXT("补税放行"),{{GainYuan,260},{GainFaction,-3,Merchants}},100,{},TEXT("他刷卡付的税，积分还换了一把伞。")},{TEXT("扣货充公"),{{GainGoods,18,Tide::CannedFish},{GainTrust,4},{GainFaction,-6,Merchants}},100,{},TEXT("食堂连吃两周罐头，海关的猫胖了一圈。")},{TEXT("严查海岸"),{{GainYuan,-140},{GainTrust,6},{GainFaction,3,Workers}},100,{},TEXT("装了三盏探照灯，夜钓的大爷以为开了夜市。")}},3},
    {TEXT("炒椰子热"),TEXT("大鹏"),5,Harbor::Flame,TEXT("不知谁传出去的，说咱们的双黄椰子能招财。现在一颗炒到八百块，好几个工人请假去爬树了，连认购券都印出来了。"),
      {{TEXT("挂牌征税"),{{GainYuan,280},{GainFaction,-4,Merchants}},75,{{GainMood,-3},{GainTrust,-3}},TEXT("收上来一笔印花税，热度三天就退了。"),TEXT("泡沫当天就破了，树底下堆满没人要的椰子。")},{TEXT("平价投放"),{{GainYuan,-150},{GainTrust,4},{GainMood,3}},100,{},TEXT("菜市场摆满十块钱一颗的椰子，黄牛连夜改卖贝壳。")},{TEXT("顺其自然"),{{GainDollars,140},{GainFaction,-3,Workers}},65,{{GainMood,-4},{GainFaction,-4,Elders}},TEXT("外地客商买走两船，真付了美元。"),TEXT("最后接盘的是大鹏，他现在顿顿喝椰子水。")}},2}
    };
    return List;
}
const FAffair* AffairNow(const FSim& G){const auto& All=Affairs();return All.IsValidIndex(G.S.Event)?&All[G.S.Event]:nullptr;}
FString GainText(const FAffairGain& Q)
{
    const FString Sum=(Q.N>0?TEXT("+"):TEXT("−"))+FString::FormatAsNumber(FMath::Abs(Q.N));
    switch(Q.What)
    {
    case GainYuan:return (Q.N>0?TEXT("+"):TEXT("−"))+FString::FormatAsNumber(FMath::Abs(Q.N)*10);
    case GainDollars:return (Q.N>0?TEXT("+$"):TEXT("−$"))+FString::FormatAsNumber(FMath::Abs(Q.N)*10);
    case GainMood:return TEXT("心情 ")+Sum;case GainFame:return TEXT("人气 ")+Sum;case GainFaction:return FString(FactionNames[Q.A])+TEXT(" ")+Sum;case GainBond:return FString(CountryNames[Q.A])+TEXT(" ")+Sum;
    case GainTrust:return TEXT("信誉 ")+Sum;case GainReef:return TEXT("珊瑚 ")+Sum;case GainFish:return TEXT("鱼群 ")+Sum;case GainPeople:return TEXT("人口 ")+Sum;default:return FString(Goods[Q.A].Label)+TEXT(" ")+Sum;
    }
}
int GainIcon(const FAffairGain& Q)
{
    using namespace Harbor;static const int Icons_[CountGains]={Coin,Dollar,Happy,Flame,Megaphone,Handshake,Medal,CoralIcon,Harbor::Fish,Friends,Crate};return Icons_[FMath::Clamp(Q.What,0,int(CountGains)-1)];
}
bool GainGood(const FAffairGain& Q){return Q.N>0;}
FString AffairIssue(const FSim& G,int Answer)
{
    const auto* Q=AffairNow(G);if(!Q||!Q->Answers.IsValidIndex(Answer))return TEXT("事件已结束");
    for(const auto& One:Q->Answers[Answer].Gains)
    {
        if(One.What==GainYuan&&G.S.Wallet<-One.N)return TEXT("国库不足");if(One.What==GainDollars&&G.S.Treasury.Reserves<-One.N)return TEXT("外汇不足");
        if(One.What==GainGoods&&G.S.Lands[0].Stocks[One.A]<-One.N)return FString(Goods[One.A].Label)+TEXT("不足");if(One.What==GainPeople&&G.S.Lands[0].ImmigrantVacancy()<One.N/2)return TEXT("空房不足");
    }
    return FString();
}
static void Take(FSim& G,const TArray<FAffairGain>& Gains)
{
    auto& S=G.S;
    for(const auto& Q:Gains)switch(Q.What)
    {
    case GainYuan:G.Change(Events,Q.N);break;
    case GainDollars:MoveDollars(G,DollarAid,Q.N);break;
    case GainMood:for(auto& L:S.Lands)if(L.Owned)for(auto& R:L.People)R.Mood=FMath::Clamp(R.Mood+Q.N,0,100);break;
    case GainFame:S.Fame=FMath::Clamp(S.Fame+Q.N,0,100);break;
    case GainFaction:Sway(G,Q.A,Q.N);break;
    case GainBond:Warm(G,Q.A,Q.N);break;
    case GainTrust:S.Abroad.Trust=FMath::Clamp(S.Abroad.Trust+Q.N,0,100);break;
    case GainReef:S.Sea.Reef=FMath::Clamp(S.Sea.Reef+Q.N,0,100);break;
    case GainFish:S.Transit.Stock=FMath::Clamp(S.Transit.Stock+Q.N,0,100);break;
    case GainPeople:Settle(G,S.Lands[0],Q.N);break;
    default:if(S.Lands[0].Stocks.IsValidIndex(Q.A))S.Lands[0].Stocks[Q.A]=FMath::Max(0,S.Lands[0].Stocks[Q.A]+Q.N);break;
    }
}
bool Decide(FSim& G,int Answer)
{
    auto& Q=G.S.Affairs;const auto* Now=AffairNow(G);if(!Now||Q.Answered>=0||!Now->Answers.IsValidIndex(Answer))return false;
    if(const auto Why=AffairIssue(G,Answer);!Why.IsEmpty())return G.Fail(Why);
    const auto& A=Now->Answers[Answer];Q.Lucky=G.Roll(100)<A.Odds;Take(G,Q.Lucky?A.Gains:A.Otherwise);Q.Answered=Answer;++Q.Settled;
    if(const TCHAR* Text=Q.Lucky?A.Well:A.Badly)Print(G,Now->Picture,46,Text,Q.Lucky);
    G.Emit(EHappen::Decided,G.S.Event,Answer);++G.Revision;return true;
}
struct FAffairModule final:FModule
{
    const TCHAR* Id()const override{return TEXT("Affairs");}
    void Begin(FSim& G)override{auto& Q=G.S.Affairs;if(Q.Started)return;Q=FTIAffairs();Q.Started=FMath::Max(1,G.S.Day);Q.Next=G.S.Day+7;Q.Seen.Init(0,Affairs().Num());G.S.Event=-1;}
    void Morning(FSim& G)override
    {
        auto& S=G.S;auto& Q=S.Affairs;const auto& All=Affairs();Q.Seen.SetNumZeroed(All.Num());
        if(S.Event>=0){if(Q.Answered>=0||S.Day>=Q.Until){S.Event=-1;Q.Answered=-1;++G.Revision;}return;}   // nobody waits for ever
        if(S.Day<Q.Next||S.Guide.Led||S.Politics.Offers.Num()||S.Storm.Phase>0)return;
        TArray<int> May;int Oldest=MAX_int32;
        for(int I=0;I<All.Num();++I)
        {
            const auto& One=All[I];if(S.Chapter<One.From||One.Needs>=0&&!S.Lands[0].Built(One.Needs)||Q.Seen[I]&&S.Day-Q.Seen[I]<90)continue;
            if(Q.Seen[I]<Oldest){Oldest=Q.Seen[I];May.Reset();}if(Q.Seen[I]==Oldest)May.Add(I);
        }
        Q.Next=S.Day+4+G.Roll(3);if(May.IsEmpty())return;
        S.Event=May[G.Roll(May.Num())];Q.Seen[S.Event]=S.Day;Q.Until=S.Day+2;Q.Answered=-1;++G.Revision;G.Emit(EHappen::DealOpened,S.Event);
    }
    bool Valid(const FTISession& S)const override{return S.Affairs.Seen.Num()<=64&&S.Event<Affairs().Num()&&S.Affairs.Answered<4;}
    bool Command(AIslandCaptain& P,FName Command,int A,int B)override{return Harbor::AffairCommand(P,Command,A,B);}
    bool Screen(AHarborHUD& UI,EPage Page)override{return Harbor::AffairPages(UI,Page);}
};
FModule& AffairModule(){static FAffairModule Module;return Module;}
}
