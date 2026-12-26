#include "IslandSim.h"

namespace Tide
{
static const FPersonalStoryDefinition PersonalStories[]={
    {101,0,0,16,Carrot,3,Field,GrainSeed,6,35,
        TEXT("胡萝卜"),
        TEXT("“总统，地里胡萝卜匀我三根呗。客人点了烤鱼，我掀开锅才发现没配菜。总不能端一条光鱼上去吧。”\n\n“带泥的就行，我自己洗。”"),
        TEXT("桂香当场给你切了一块鱼，烫得你直吸气。\n\n“这包麦种拿着，上回网购凑单买多了。盘子吃完搁水池里。”")},
    {102,0,1,40,Bread,2,Garden,TomatoSeed,4,70,
        TEXT("瓜子壳"),
        TEXT("“我店门口花坛上天天坐一帮人嗑瓜子，壳扔一地，客人还以为我家不卫生。我说她们，她们说我管得宽。”\n\n“你给我拿两个面包来，我请她们吃。嘴占住了，总不嗑了吧？”"),
        TEXT("面包吃完，瓜子接着嗑。桂香坐那儿跟她们聊了一下午，自己也嗑上了。\n\n“番茄种子，她们给的。我哪有空种，你拿去。”")},
    {103,0,2,72,Preserve,2,Greenhouse,MelonSeed,5,130,
        TEXT("夜班饭"),
        TEXT("“钟建国老婆回娘家了，他一个人在温室值夜班，顿顿泡面。我看不下去。”\n\n“你弄两瓶海鲜酱来，我拌好面给他送去，就说是总统府发的夜班补贴。说是我给的，他不好意思要。”"),
        TEXT("第二天，钟建国拎着一袋哈密瓜种子来谢总统府。桂香接过来，转手就塞给你。\n\n“谢总统府，那不就是谢你。哎，面是我拌的啊，你跟他说一声。”")},
    {201,1,0,16,Timber,4,Pier,Bait,8,35,
        TEXT("栈道木板"),
        TEXT("“板松了。”\n\n水生拿脚踢了踢，那块木板掉海里了。\n\n“现在没了。四块木头，我修。”"),
        TEXT("修好了。水生在上头跳了两下，没断。\n\n“行。”\n\n他从桶里抓了把鱼饵给你，手也没擦。")},
    {202,1,1,40,Shell,6,Beach,Crab,2,75,
        TEXT("贝壳"),
        TEXT("“浴场一开，小孩都来找我要贝壳。我说海里有，自己捞。”\n\n“哭了。家长录像呢。”\n\n“六个，给我。”"),
        TEXT("水生一人发一个。发到最后，那小孩说要大的。\n\n水生站了半天，把自己钥匙扣上那个拆下来了。\n\n“螃蟹，你拿两只走。”")},
    {203,1,2,72,Fish,5,Beacon,Pearl,1,140,
        TEXT("大鱼"),
        TEXT("“灯塔一亮，晚上看得见海面。”\n\n“我看见它了。一米二那条。”\n\n“要五条鱼做饵。别告诉桂香。”"),
        TEXT("水生天亮才回来，裤子湿到腰，手里什么都没有。手机也掉海里了，所以没有照片。\n\n“它吃了四条，走了。”他伸手比了比，这回比一米五还长。\n\n“网里就剩这个。”是颗珍珠。")},
    {301,2,0,16,Berry,4,Park,CarrotSeed,6,35,
        TEXT("蓝莓实验"),
        TEXT("“我在公园做一个对照实验：下过雨的蓝莓会不会更甜。原来有七颗样本。”\n\n“现在没有了。我中午没吃饭。”\n\n“请再给我四颗，这次我保证不吃。”"),
        TEXT("吴敏把四颗蓝莓排成一排，编了号，拍了照，在表格里填上“3 号偏酸”，然后把 1、2、4 号吃了。\n\n“实验结束。”\n\n胡萝卜种子是对照组剩下的，归你。")},
    {302,2,1,40,Cloth,2,Grove,Juice,2,75,
        TEXT("风向标"),
        TEXT("“我说昨天刮东风，方阿姨说她膝盖不疼，不刮。结果真没刮。气象专栏底下全是笑我的。”\n\n“给我两件 T 恤，挂在防风林里当风向标。以后用数据说话。”"),
        TEXT("T 恤挂上了。吴敏站底下看了一下午，拍了四十张照片。\n\n方阿姨从旁边过：“哟，谁家衣服没收？”\n\n吴敏请你喝了两杯果茶，自己一口没动。")},
    {303,2,2,72,Honey,3,Museum,Preserve,2,130,
        TEXT("天气展位"),
        TEXT("“我记天气记了四年，一千四百多条，全导出来打印了，海洋馆同意摆一个展位。可是没人看。”\n\n“我想在旁边放蜂蜜水，来喝的人总会看一眼吧。三份蜂蜜，够泡一壶。”"),
        TEXT("头一天来了九个人，喝了九杯，翻资料的只有一个，是方阿姨。\n\n她从头翻到尾，指着一行说：“这天我膝盖疼。你看，对上了。”\n\n吴敏脸红到耳朵根，塞给你两瓶海鲜酱就走了。")},
    {401,3,0,16,Timber,5,Warehouse,Rock,4,40,
        TEXT("货架"),
        TEXT("“仓库那排货架谁装的？螺丝朝外，扎人。我拆了重做。”\n\n“五块木头。受潮的别拿来，受潮的我不要。”"),
        TEXT("周师傅翻来覆去看你带来的木头，挑出一块扔到边上：“这也叫木头。”\n\n最后那块也用上了。\n\n几块压料的石头他嫌占地方，叫你搬走。")},
    {402,3,1,40,Chair,1,Workshop,Timber,8,85,
        TEXT("露营椅"),
        TEXT("“徒弟说他做的露营椅跟我做的一样。一样？”\n\n“你随便拿一把来，谁做的都行。我当着他的面坐，坐给他看。”"),
        TEXT("周师傅一屁股坐下去，椅子没响。他又使劲晃了两下，还是没响。徒弟在旁边举着手机憋着笑。\n\n“……木头好。”\n\n他塞给你八块木头：“不是他手艺好。”")},
    {403,3,2,72,Cloth,3,Inn,Chair,2,140,
        TEXT("天台座椅"),
        TEXT("“民宿找我要十二把椅子放天台，靠背要套旧 T 恤，说客人喜欢，好拍照。我不懂这个。”\n\n“三件拿来，徒弟他对象会弄。”"),
        TEXT("椅子送过去，店长问是谁做的。周师傅说：“我徒弟。”说完就走，走得比平时快。\n\n晚上徒弟扛了两把椅子放你门口，说是师傅让送的，不许问为什么。")},
    {501,4,0,16,Grain,4,Mill,Flour,3,40,
        TEXT("面粉"),
        TEXT("“总统救命！我辞职回岛开面包店，开业预告都发了，结果第一步就卡住了。面粉是从哪来的啊？是不是得先有麦子？”\n\n“给我四份呗，我跑通一下流程。别跟人说我问过这个。”"),
        TEXT("磨出来了！毛毛捧着面粉拍了十七张照片，打了个喷嚏，又拍了第十八张。\n\n“这三份给你，封口费。”")},
    {502,4,1,40,Berry,5,Bakery,Bread,4,80,
        TEXT("蓝莓面包"),
        TEXT("“前三炉糊了，第四炉没糊，没熟。我复盘了一下，问题出在原味太素，糊一点就看得出来。”\n\n“放蓝莓！深色的，糊了谁知道。来五份！”"),
        TEXT("真没糊。毛毛愣了半天，问你是不是烤箱坏了。\n\n“四个给你！剩下的我寄给以前同事。哦，快递三天才到。算了，咱俩吃。”")},
    {503,4,2,72,Cheese,3,Cafe,Sandwich,3,135,
        TEXT("三明治"),
        TEXT("“咖啡馆让我供早餐，早上六点送！六点！我以前这个点刚下班。”\n\n“菜单我想好了，就叫‘没睡醒三明治’。差三份芝士，求求了。”"),
        TEXT("头一天卖了十一份，其中一份是她自己买的，说是冲销量。\n\n“有人给好评了！方阿姨，她说软，省牙。”\n\n给你留了三个，标签贴反了。")},
    {601,5,0,16,Rock,4,Pier,Shell,4,35,
        TEXT("路标"),
        TEXT("“总统，问一下，我住哪来着？不是，我知道我住哪，就是导航一到栈道那边就飘。”\n\n“给我四块石头，我摆个箭头，省得老问你。”"),
        TEXT("箭头摆好了，指着海。你帮他转了过来。\n\n“我说怎么越走越湿。”\n\n他兜里全是贝壳，抓了一把给你。")},
    {602,5,1,40,Juice,3,Station,Honey,2,85,
        TEXT("迷路的粉丝"),
        TEXT("“码头老有人找我问路，可能是我背着相机，看着像懂行的。”\n\n“我就给指了。现在有三个粉丝不知道在哪，还是我唯一的三个铁粉。给我三杯果茶，我去找，找着了赔个不是。”"),
        TEXT("找着两个。第三个是自己走回来的，顺便把大鹏也带回来了。\n\n“他说我指的那条道出片。”\n\n蜂蜜是人家谢他的，分你两份。")},
    {603,5,2,72,Bread,4,Camp,CottonSeed,6,130,
        TEXT("露营地晚餐"),
        TEXT("“我那张返程票，上个月就过期了。走不走的，再说吧。”\n\n“今晚露营地来了四个人，跟我那会儿一样，什么都没带。四个面包有吗？我不是要留下来啊，我就是，嗯，面包。”"),
        TEXT("那四个人吃完问码头怎么走。大鹏打开地图给他们标，哪段路晚上没灯也标了。你看了一眼，全对。\n\n“棉花种子你拿着，直播抽奖中的。地？我又没地，先种你那儿。”")}
};

const FPersonalStoryDefinition* PersonalStoryDefinition(int Id)
{
    for(const auto& Definition:PersonalStories)if(Definition.Id==Id)return &Definition;
    return nullptr;
}

const FPersonalStoryDefinition* PersonalStoryFor(const FTIPerson& Person)
{
    if(Person.StoryArc<0||Person.StoryArc>=6||Person.StoryStage<0||Person.StoryStage>=3)return nullptr;
    return &PersonalStories[Person.StoryArc*3+Person.StoryStage];
}

FString StoryTitle(const FTIPerson& Person)
{
    if(const auto* Definition=PersonalStoryFor(Person))return Definition->Title;
    return Person.StoryArc>=0&&Person.StoryArc<6&&Person.StoryStage==3?TEXT("后续"):TEXT("");
}

FString StoryText(const FTIPerson& Person)
{
    if(const auto* Definition=PersonalStoryFor(Person))return Definition->Request;
    if(Person.StoryArc<0||Person.StoryArc>=6||Person.StoryStage!=3)return {};
    static const TCHAR* Epilogues[]={
        TEXT("桂香的店现在要排队。你从门口过，她头都不抬：“后厨有你的，自己盛。”"),
        TEXT("水生还在等那条鱼。昨天他说，有一米七了。"),
        TEXT("吴敏的预报号涨到两千粉了。这个月她跟方阿姨的膝盖打平，各对了十一天。"),
        TEXT("徒弟自己接活了。周师傅每天绕远路从他店门口过，说是凑步数。"),
        TEXT("毛毛在店门口贴了张纸：糊的半价。半价的总是先卖完。"),
        TEXT("大鹏现在给人指路，回回都对。就是自己回住处，偶尔还会走到码头去。")
    };
    return Epilogues[Person.StoryArc];
}

void FSim::RefreshPersonalStories()
{
    if(S.Day>0)return;
    for(auto& Land:S.Lands)if(Land.Owned)for(auto& Person:Land.People)
    {
        const auto* Definition=PersonalStoryFor(Person);
        if(!Definition||Person.ActiveStoryId||Person.Affinity<Definition->Affinity)continue;
        Person.ActiveStoryId=Definition->Id;
        Log(FString::Printf(TEXT("%s有新的请求：%s"),*Person.Name,Definition->Title),true);
        ++Revision;
    }
}

static const FTILand* ResidentIsland(const FTISession& State,int PersonId)
{
    for(const auto& Land:State.Lands)if(Land.Owned&&Land.Person(PersonId))return &Land;
    return nullptr;
}

static bool StoryRewardFits(const FTISession& State,int Room,const FPersonalStoryDefinition& Definition)
{
    const int Reward=Definition.RewardItem;
    if(Reward<0||Definition.RewardQuantity<=0)return true;
    const int ProjectedItem=State.Pack[Reward]+Definition.RewardQuantity-(Reward==Definition.Item?Definition.Quantity:0);
    if(Reward>=GrainSeed)return ProjectedItem<=999;
    const int Removed=Definition.Item<GrainSeed?Definition.Quantity:0;
    return State.BagSize()-Removed+Definition.RewardQuantity<=Room;
}

FString FSim::StoryRequirement(const FTIPerson& Person)const
{
    const auto* Definition=PersonalStoryFor(Person);
    if(!Definition)return Person.StoryArc>=0&&Person.StoryStage==3?TEXT("暂无其他请求"):FString();
    const auto* Land=ResidentIsland(S,Person.Id);
    if(!Land)return TEXT("不在当前岛屿");
    TArray<FString> Missing;
    if(Person.Affinity<Definition->Affinity)
        Missing.Add(FString::Printf(TEXT("好感还差 %d（需 %d）"),Definition->Affinity-Person.Affinity,Definition->Affinity));
    else if(Person.ActiveStoryId!=Definition->Id)Missing.Add(TEXT("需先上前交谈"));
    if(!Land->Built(Definition->Facility))
        Missing.Add(FString::Printf(TEXT("需先建成%s"),Plans[Definition->Facility].Label));
    const int Held=S.Pack[Definition->Item];
    if(Held<Definition->Quantity)
        Missing.Add(FString::Printf(TEXT("%s还差 %d（背包 %d/%d）"),Goods[Definition->Item].Label,Definition->Quantity-Held,Held,Definition->Quantity));
    if(Land->Id!=S.Local)Missing.Add(FString::Printf(TEXT("需前往%s"),Isle[Land->Id]));
    else if(FVector2D::Distance(Person.Position,S.Player)>1.9)Missing.Add(TEXT("需靠近交付"));
    if(!StoryRewardFits(S,BagRoom(),*Definition))Missing.Add(TEXT("背包空间不足"));
    return Missing.IsEmpty()?TEXT("可交付"):FString::Join(Missing,TEXT("\n"));
}

bool FSim::CanCompletePersonalStory(int PersonId)const
{
    const auto* Person=Here().Person(PersonId);
    if(!Person)return false;
    const auto* Definition=PersonalStoryFor(*Person);
    return Definition&&Person->ActiveStoryId==Definition->Id&&Person->Affinity>=Definition->Affinity&&
        Here().Built(Definition->Facility)>0&&Has(Definition->Item,Definition->Quantity)&&
        FVector2D::Distance(Person->Position,S.Player)<=1.9&&StoryRewardFits(S,BagRoom(),*Definition);
}

bool FSim::CompletePersonalStory(int PersonId)
{
    auto* Person=Here().Person(PersonId);
    if(!Person)return Fail(TEXT("不在当前岛屿"));
    if(!CanCompletePersonalStory(PersonId))
    {
        const FString Requirement=StoryRequirement(*Person);
        return Fail(Requirement.IsEmpty()?FString(TEXT("暂无请求")):Requirement);
    }
    const auto Definition=*PersonalStoryFor(*Person);
    // All requirements and the resulting bag occupancy are checked before mutation.
    S.Pack[Definition.Item]-=Definition.Quantity;
    if(Definition.RewardItem>=0)
    {
        S.Pack[Definition.RewardItem]+=Definition.RewardQuantity;
        S.Discoveries[Definition.RewardItem]=1;
    }
    Change(Grants,Definition.Cash);
    if(S.Wallet>=0)S.Insolvent=S.Negative=0;
    Emit(EHappen::StoryDone,Definition.Id,Person->StoryStage+1,Person->Id,Cell(Person->Position));
    ++Person->StoryStage;Person->ActiveStoryId=0;Person->Mood=FMath::Min(100,Person->Mood+4);
    Award(18+Definition.Stage*6,1);
    Log(FString::Printf(TEXT("完成%s的请求：%s"),*Person->Name,Definition.Title),true);
    Report(FString::Printf(TEXT("%s\n\n%s ×%d，+%s，人气 +1"),Definition.Thanks,Goods[Definition.RewardItem].Label,Definition.RewardQuantity,*Tide::Yuan(Definition.Cash)));
    RefreshPersonalStories();
    ++Revision;
    return true;
}
}
