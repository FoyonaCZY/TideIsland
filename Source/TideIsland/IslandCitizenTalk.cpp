#include "IslandCitizenTalk.h"
#include "IslandPolitics.h"
#include "IslandSea.h"
#include "IslandSim.h"
#include "IslandStaff.h"
#include "IslandTreasury.h"

namespace Tide
{
// The same person says the same thing for a whole day.
static FString OneOf(const FSim& G,const FTIPerson& R,std::initializer_list<const TCHAR*> Lines)
{
    const uint32 Seed=HashCombine(GetTypeHash(R.Id*7919),GetTypeHash(G.S.Day*31));return Lines.begin()[Seed%uint32(Lines.size())];
}
static FString Trouble(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    TArray<FMoodPart> Parts;MoodGoal(G,L,R,&Parts);const FMoodPart* Worst=nullptr;
    for(const auto& Part:Parts)if(Part.Value<=-4&&(!Worst||Part.Value<Worst->Value))Worst=&Part;
    if(!Worst)return FString();
    const FString& T=Worst->Label;
    if(T==Reason::Homeless||T==Reason::NoHouse)return OneOf(G,R,{TEXT("昨晚又借宿在亲戚家客厅，连放箱子的地方都没有。"),TEXT("房子什么时候盖好？我把行李从下雨天拎到大晴天了。")});
    if(T==Reason::PoorHome)return OneOf(G,R,{TEXT("隔壁机器一开工，我家窗户震得直响。"),TEXT("我那屋没毛病，就是不能开窗，也不能关窗。")});
    if(T==Reason::Dirty)return OneOf(G,R,{TEXT("垃圾堆得比我儿子高了，他今年还长了两公分。"),TEXT("门口那袋垃圾放三天了，路过都得屏住气。")});
    if(T==Reason::NoWater)return OneOf(G,R,{TEXT("又停水。我拿椰子水刷的牙，还挺甜。"),TEXT("水龙头拧到底就滴答两下，连把脸都洗不成。")});
    if(T==Reason::NoPower)return OneOf(G,R,{TEXT("昨晚又停电，我跟邻居聊了一宿，才知道他姓什么。"),TEXT("冰箱化了，我们家昨天吃了一整个冰箱。")});
    if(T==Reason::NoFood)return OneOf(G,R,{TEXT("想在外头吃顿饭，全国转了一圈，回家煮面了。")});
    if(T==Reason::Broke)return OneOf(G,R,{TEXT("发工资那天我是有钱人，第二天就不是了。"),TEXT("钱包很轻，跑步倒是方便。")});
    if(T==Reason::HighRent)return OneOf(G,R,{TEXT("房租交完，剩下的钱刚好够想一想晚饭。")});
    if(T==Reason::Jobless)return OneOf(G,R,{TEXT("我什么都会一点，就是没人要一点。"),TEXT("找了半个月的活。海边那几块石头我都坐熟了。")});
    if(T==Reason::FarWork)return OneOf(G,R,{TEXT("上班走一个钟头。同事以为我住国外。"),TEXT("能不能通个公交？我这双鞋是上个月买的，你看看。")});
    if(T==Reason::LowPay)return OneOf(G,R,{TEXT("工资不多，好在数得快。"),TEXT("隔壁国同样的活多给一半，我就随口一说。")});
    if(T==Reason::NoDoctor)return OneOf(G,R,{TEXT("牙疼三天了，排队排到下礼拜。到时候可能就不疼了，也可能没牙了。"),TEXT("家里老人抓药还得等下一班船，诊所什么时候能配齐？")});
    if(T==Reason::NoSchool)return OneOf(G,R,{TEXT("孩子天天在家，家里能拆的都拆完了。"),TEXT("没座位了，老师让他明年早点来。")});
    if(T==Reason::Unsafe)return OneOf(G,R,{TEXT("自行车又没了，这个月第二辆。锁还在。"),TEXT("晚上那条路黑灯瞎火的，天一黑大家都不敢走。")});
    if(T==Reason::Bored)return OneOf(G,R,{TEXT("下了班没地方去，在家把旧杂志翻了三遍。"),TEXT("周末干什么？看海。上周末呢？也是看海。")});
    if(T==Reason::Dear)return OneOf(G,R,{TEXT("菜价一天一个样，上个月的预算现在买不满一篮子。"),TEXT("上个月的钱是钱，这个月的像优惠券。")});
    if(T==Reason::Ill)return OneOf(G,R,{TEXT("别靠太近，我打喷嚏没准头。")});
    if(T==Reason::NoOff||T==Reason::AllDay)return OneOf(G,R,{TEXT("我有三个礼拜没见过下午了。")});
    return FString();
}
static FString News(const FSim& G,const FTIPerson& R)
{
    const auto& S=G.S;const int Day=S.Day,Side=FactionOf(G,R);
    if(S.Storm.Phase>0)return OneOf(G,R,{TEXT("窗户钉好了，吃的也有。就是牌少一张。"),TEXT("台风来了我不怕，我怕它把我晾的衣服带走。")});
    if(S.Politics.NextVote-Day<=3&&S.Politics.NextVote>=Day)
    {
        if(S.Politics.Support>=60)return OneOf(G,R,{TEXT("投你。你别告诉别人，我们家四票四个样。"),TEXT("票我想好了，袜子还没想好，那天要拍照的。")});
        return OneOf(G,R,{TEXT("我再想想。你现在站在我门口，我说实话也不方便。"),TEXT("上次许的愿我都记在冰箱上了，你要不要进来看看？")});
    }
    if(KingTide(Day)||KingTide(Day+1))return OneOf(G,R,{TEXT("大潮要来，我把沙发垫高了。猫以为是给它的。")});
    if(Day%3==R.Id%3)
    {
        if(TaxOf(G,TaxIncome)>=22)return OneOf(G,R,{TEXT("我替国家算了一下，我上午是给国家干的。"),TEXT("税单比情书长，写得也没感情。")});
        if(S.Treasury.Prices>1120)return OneOf(G,R,{TEXT("我奶奶那时候十块钱能买一头猪。我上个月十块钱还能买一把葱。")});
    }
    if(Day%3==(R.Id+1)%3)switch(Side)
    {
    case Fishers:return S.Transit.Stock<45?OneOf(G,R,{TEXT("早上出去晚上回来，捞了三条，有一条还是鞋。"),TEXT("外海全是外国渔船，把鱼群都捞空了。")}):OneOf(G,R,{TEXT("今天鱼群密得很，一网下去差点拉不上来。"),TEXT("网补好了，天也好，别的不用说。")});
    case Workers:return OneOf(G,R,{TEXT("我们那儿新来个小伙，力气大，就是分不清上下。"),TEXT("机器修好了，多出来两个螺丝。先这么用着。")});
    case Merchants:return OneOf(G,R,{TEXT("生意还行。有个客人试了九顶帽子，买了一瓶水。"),TEXT("我进了两百件雨衣，然后就再没下过雨。")});
    case Greens:return S.Sea.Reef<55?OneOf(G,R,{TEXT("我昨天下去看了，珊瑚白了一片。拍下来给你，你别删。")}):OneOf(G,R,{TEXT("珊瑚长了一公分。我量的，量完请大家喝了汽水。")});
    case Youth:return OneOf(G,R,{TEXT("我在学剪视频，第一条是我爸打呼噜，反响很好。"),TEXT("想出去念书，又怕食堂。")});
    default:return OneOf(G,R,{TEXT("我见过六个总统了，你走路最快。"),TEXT("以前这条路是海。再以前，海也是海。")});
    }
    return FString();
}
FString CitizenSays(const FSim& G,const FTILand& L,const FTIPerson& R)
{
    if(R.Sick>0&&!R.Thought.IsEmpty())return R.Thought;
    if(const FString Said=Trouble(G,L,R);!Said.IsEmpty())return Said;
    if(!R.Thought.IsEmpty())return R.Thought;
    if(R.Age<13)return OneOf(G,R,{TEXT("你真是总统？那你会后空翻吗？"),TEXT("我作业写完了。这句话是我妈教我说的。"),TEXT("我长大也想当总统，或者海龟。")});
    if(R.Age<18)return OneOf(G,R,{TEXT("总统好。你走了以后我再坐下。"),TEXT("学校网速能不能快点？我是说，学习用。"),TEXT("老师说国家的未来看我们，我昨天才考了四十一分。")});
    if(const FString Said=News(G,R);!Said.IsEmpty())return Said;
    if(R.Age>=67)return OneOf(G,R,{TEXT("退休了，每天忙着跟人说我不忙。"),TEXT("膝盖说后天有雨，气象台说没有。你信谁？"),TEXT("我孙子教我用手机，教一次涨五块。")});
    return OneOf(G,R,{TEXT("你来得正好，帮我扶一下这个梯子。"),TEXT("哎，总统！等我把手擦擦。"),TEXT("没什么事，就是没什么事，我才高兴。"),TEXT("昨天梦见国家得了金牌，项目没看清。"),TEXT("我给邻居浇了一礼拜花，他回来说那是塑料的。"),TEXT("我们家狗认识你，电视上看的。"),TEXT("晚上来吃饭？有鱼，还有鱼。")});
}
}
