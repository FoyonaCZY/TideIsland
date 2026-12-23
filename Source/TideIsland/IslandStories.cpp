#include "IslandSim.h"

namespace Tide
{
static const FPersonalStoryDefinition PersonalStories[]={
    {101,0,0,16,Carrot,3,Field,GrainSeed,6,35,
        TEXT("门口的第一锅汤"),
        TEXT("小满把一只旧陶碗放在窗台上。\n\n“大家刚忙完手里的活，还没认真坐下一起吃过饭。你下次收萝卜时，能留三根给我吗？不用挑最漂亮的，带着一点泥也好。”\n\n她已经把桌子擦好了，只等锅里有一点热气。"),
        TEXT("小满把萝卜一根根洗净，笑着问你要不要留下喝一碗。临走时，她往你手里塞了一包麦种。“下一锅，咱们还能一起种。”")},
    {102,0,1,40,Bread,2,Garden,TomatoSeed,4,70,
        TEXT("窗边多一张凳子"),
        TEXT("花圃边最近常有人停下来聊天。小满从窗里听见笑声，索性把小凳子搬了出去。\n\n“上回的汤，大家都说好。今天想简单一点，掰开面包分着吃。你带两个来，好不好？花开的时候，连等人的工夫都不觉得长。”"),
        TEXT("面包在几双手里掰成小块，有人说起第一天靠岸时的风。小满把番茄种子分给你。“窗台还空着一角，明年也一起种点什么吧。”")},
    {103,0,2,72,Preserve,2,Greenhouse,MelonSeed,5,130,
        TEXT("留给下一位邻居"),
        TEXT("温室里亮起灯以后，小满一直惦记着入口那张空桌。\n\n“我想放个小筐，装上种子和一点能存久的吃食。下一位刚下船、还找不到家门的人，可以先拿走一份。”\n\n她请你带两罐海味罐头来。筐上那句‘慢慢来’，她写了又擦，最后还是留了下来。"),
        TEXT("你们把罐头放在种子旁边。小满没有写捐赠人的名字，只在筐底压了一张小纸条。“刚来那天，你也帮过我。以后让别人也接住这份好意。”")},
    {201,1,0,16,Timber,4,Pier,Bait,8,35,
        TEXT("潮线边的小扶手"),
        TEXT("海生站在栈桥边，比了比一段松动的扶手。\n\n“天一亮，总有人端着杯子过来看海。我想把这儿修牢些，别叫人伸手时扑个空。”\n\n他不急着开工，先把旧钉子一枚枚收好。带四份木料来，就能把这件小事做完。"),
        TEXT("新的木扶手还带着树脂的气味。海生用手掌试了试，放心地点头，把几包鱼饵递给你。“哪天空下来，咱们就靠在这儿，看浮标慢慢漂。”")},
    {202,1,1,40,Shell,6,Beach,Crab,2,75,
        TEXT("退潮后的空盒子"),
        TEXT("海水浴场开放后，海生找出一个边角磨白的小木盒。里面只有一颗不起眼的贝壳。\n\n“以前捡到好看的，总想着以后再装进去，结果盒子一直空着。现在人多了，想请大家各放一颗。”\n\n他想先收六颗，放在岸边供人慢慢看。"),
        TEXT("六颗贝壳排在旧盒里，颜色并不一样，倒像六种不同的天气。海生把盒盖留在一旁。“不盖了，明天也许还有人带新的来。”")},
    {203,1,2,72,Fish,5,Beacon,Pearl,1,140,
        TEXT("灯亮后的晚饭"),
        TEXT("灯塔完工那天，海生绕到海岸的另一头，看了很久才回来。\n\n“原来从那么远的地方，也能认出我们的岛。今晚想留一桌饭，谁收工晚都能来。”\n\n他请你带五条海鱼。灯替远处的人指路，饭桌也该给走近的人留个位置。"),
        TEXT("饭香飘到窗外，远处的灯隔一会儿扫过海面。海生把一颗仔细包好的珍珠交给你。“原先总舍不得送。今天觉得，它该留给一个帮忙把灯点亮的人。”")},
    {301,2,0,16,Berry,4,Park,CarrotSeed,6,35,
        TEXT("雨页的第一行"),
        TEXT("雨晴在公园长椅上摊开一本新本子，第一行只写了‘今天的风’。\n\n“天气预报只记晴雨，我还想记一点别的。比如雨后山莓是什么味道，大家会往哪条小路走。”\n\n她想请你带四份山莓，一边尝，一边把这一天记下来。"),
        TEXT("本子里多了几枚深红的小圆点。雨晴说，连味道也好像有了形状。“这一页送你记着。下回轮到萝卜长起来，我们再看看雨有没有换一种气味。”")},
    {302,2,1,40,Cloth,2,Grove,Juice,2,75,
        TEXT("给风留个记号"),
        TEXT("防风林里的风比码头轻一些，雨晴走过几次，还是说不清差在哪里。\n\n“想缝几条小布带，挂在不会伤到树枝的位置。人一眼就能看见风从哪里转弯。”\n\n她需要两匹棉布。颜色不必统一，远远望过去，能认出是谁选的就很好。"),
        TEXT("布带在林间轻轻抖动，影子落进你们脚边。雨晴给你倒了两杯果汁。“原来把一件小事记下来，得先有人愿意陪你看一会儿。”")},
    {303,2,2,72,Honey,3,Museum,Preserve,2,130,
        TEXT("一本借得走的海岛"),
        TEXT("航海馆里有一张靠窗的小桌，雨晴想把那本天气手记留在那里。\n\n“里面还有好多空页。我一个人写不完，不过来岛上的人，也许各有一场舍不得忘的雨。”\n\n她想备一点蜂蜜水，等大家坐下翻书。请带三份蜂蜜来，第一页留给你写。"),
        TEXT("你写完后，把笔放在下一页旁边。雨晴没有把本子收进柜子，只压上一块小石头。“这才像岛上的东西。谁路过，都能添一点自己的日子。”")},
    {401,3,0,16,Timber,5,Warehouse,Rock,4,40,
        TEXT("修好那只旧木箱"),
        TEXT("周木匠在仓库门口摆着一只缺角的木箱。木头已经旧了，箱底还牢靠。\n\n“扔了可惜。补一块板，拿来装大家暂时用不上的小物件，谁需要就来挑。”\n\n他要五份木料，也说好会把拆下来的钉子收干净，免得扎到路过的人。"),
        TEXT("补上的木板颜色浅一些，周木匠却没涂漆。“看得出修过，才知道有人舍不得它。”他把整理出的石料递给你，箱子里已经有人放下第一只空花盆。")},
    {402,3,1,40,Chair,1,Workshop,Timber,8,85,
        TEXT("坐着也能聊天"),
        TEXT("工坊门口总有人站着说上半天话，周木匠看在眼里，先笑了。\n\n“做那么多事，怎么偏偏忘了坐下？想挑一张结实的椅子，放在门廊下，谁累了都能歇。”\n\n请从随身背包里交给他一张橡木椅。他要亲手试过每一条腿，才肯把它放出去。"),
        TEXT("周木匠在椅子上坐了一会儿，又起身让给下一位邻居。“嗯，能听完一个长故事。”他把留好的木料交给你，说下次也帮你留个座。")},
    {403,3,2,72,Cloth,3,Inn,Chair,2,140,
        TEXT("客房里的一点家常"),
        TEXT("民宿的床铺齐齐整整，周木匠却觉得屋里还少一点有人住过的温度。\n\n“想给椅子做几块软垫。旅客晚上坐着写信，胳膊肘和背都能松快些。”\n\n三匹棉布就够。针脚慢一点没关系，重要的是，远道来的人会觉得这里有人惦记过他。"),
        TEXT("第一位旅客把行李放下，就在软垫上坐了好久。周木匠把另两张椅子留给你。“剩下这些，放哪儿都行。岛这么大，总该有几处让人愿意多坐一会儿。”")},
    {501,4,0,16,Grain,4,Mill,Flour,3,40,
        TEXT("面粉落下的时候"),
        TEXT("阿宁在磨坊旁等着听石磨转动，袖口上已经沾了一点白。\n\n“想试着做一份大家都吃得惯的早餐。先从最普通的小麦开始，做坏了也能知道哪里不对。”\n\n她请你带四份小麦。第一把面粉落下来时，你们可以一起看看它像不像一阵很小的雪。"),
        TEXT("阿宁把面粉轻轻拢进碗里，给你也分了一份。“下次你要是先试成功，记得告诉我。要是没成功，也一起说，省得我再把同一炉烤黑。”")},
    {502,4,1,40,Berry,5,Bakery,Bread,4,80,
        TEXT("今天这一炉分着吃"),
        TEXT("面包房的香味飘过街口，阿宁这回带来了写满修改的小纸条。\n\n“原味的已经像样了。想加一点山莓，不做得太甜，路过的人都掰一小块尝尝。”\n\n她需要五份山莓，还请你到时候诚实一点。‘好吃’可以说，‘再烤一会儿’也可以。"),
        TEXT("有人说酸一点更好，有人偷偷又拿了半块。阿宁把剩下的面包包给你，纸条背面添上一行。“今天这一炉，值得再做一次。”")},
    {503,4,2,72,Cheese,3,Cafe,Sandwich,3,135,
        TEXT("留一份不用赶的早餐"),
        TEXT("咖啡馆开门后，阿宁想留一张不催人起身的小桌。\n\n“有的人早晨忙，有的人一整天都忙。想让他们什么时候坐下，都能吃到一份像样的早餐。”\n\n请带三份奶酪来。她已经把面包切好，窗边最安静的那个位置也给你留着。"),
        TEXT("三明治在盘里摆得有点歪，阿宁看了看，决定不再重摆。“先吃吧，凉了就不好了。”窗外的人来来往往，你们终于把这顿早饭吃得很慢。")},
    {601,5,0,16,Rock,4,Pier,Shell,4,35,
        TEXT("先画一条回来的路"),
        TEXT("夏舟的画纸上有船、有岬角，唯独从码头回住处的那段还是空白。\n\n“刚来时光顾着看海，转个弯就认不出路。想在栈桥边摆几块小石头，让后来的人先知道该往哪儿走。”\n\n四份石料就够。箭头会画得很小，给迷路的人看见就好。"),
        TEXT("石头排好后，夏舟沿着路走了一遍，回头时没再犹豫。她把海边捡来的贝壳交给你。“这次算认得路了。下次我也能去接别人。”")},
    {602,5,1,40,Juice,3,Station,Honey,2,85,
        TEXT("等船的人也算邻居"),
        TEXT("渡轮站的长椅上常坐着还没决定上哪儿去的人。夏舟认出了那种抱着行李的姿势。\n\n“想带几杯果汁过去。也许只是等一班船，也许会多问一句，这里有没有空房。”\n\n她请你准备三杯。要是人少，剩下的就留给最后下工的人。"),
        TEXT("一个旅客接过杯子，问起了岛上的日落。夏舟没有急着介绍风景，先指了指身后的街。“从这条路走，你会遇见几个愿意慢慢回答的人。”")},
    {603,5,2,72,Bread,4,Camp,CottonSeed,6,130,
        TEXT("寄往明天的地址"),
        TEXT("露营地挂起灯后，夏舟重新画了一张岛图。图上多了公园、面包的香味，还有几个没有写名字的小圆点。\n\n“这些地方，总有人会等你。我想请住帐篷的旅客一起吃顿晚饭，再问问他们，今天想把哪一处画进去。”\n\n请带四个面包来。她在纸角写下‘寄给明天到这里的人’，这次没有留空地址。"),
        TEXT("每个人都在地图上添了一笔，夏舟最后画的是你们站着的地方。“以前总记着下一站。现在觉得，知道有人在这儿，也是一种很好的远行。”")}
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
    return Person.StoryArc>=0&&Person.StoryArc<6&&Person.StoryStage==3?TEXT("后来，成了家常"):TEXT("");
}

FString StoryText(const FTIPerson& Person)
{
    if(const auto* Definition=PersonalStoryFor(Person))return Definition->Request;
    if(Person.StoryArc<0||Person.StoryArc>=6||Person.StoryStage!=3)return {};
    static const TCHAR* Epilogues[]={
        TEXT("小满窗台上的小筐时常空了又满。看见你路过，她会把门推开一点，问今天要不要留下一起吃饭。"),
        TEXT("海生偶尔还会去摸一摸栈桥的扶手。远处的灯亮起来时，他总能在街上找到几个可以一起等晚饭的人。"),
        TEXT("雨晴的本子添了许多不同的笔迹。她还会问你今天的风，只是现在，你们已经能接着上一次的话慢慢说。"),
        TEXT("周木匠门廊下的椅子被坐得发亮。你坐下时，他会把手里的活放一放，给一个长故事留出工夫。"),
        TEXT("阿宁仍会烤出边角深一点的面包，不过她已经知道，可以把不那么完美的一炉端给谁。窗边一直有你的位置。"),
        TEXT("夏舟的地图上，回来的路画得最清楚。有人问起岛上有什么，她会先说起几个人的名字，其中也有你。")
    };
    return Epilogues[Person.StoryArc];
}

void FSim::RefreshPersonalStories()
{
    for(auto& Land:S.Lands)if(Land.Owned)for(auto& Person:Land.People)
    {
        const auto* Definition=PersonalStoryFor(Person);
        if(!Definition||Person.ActiveStoryId||Person.Affinity<Definition->Affinity)continue;
        Person.ActiveStoryId=Definition->Id;
        Log(FString::Printf(TEXT("%s有一件小事想请你帮忙。走近聊聊，听听「%s」。"),*Person.Name,Definition->Title),true);
        ++Revision;
    }
}

static const FTILand* ResidentIsland(const FTISession& State,int PersonId)
{
    for(const auto& Land:State.Lands)if(Land.Owned&&Land.Person(PersonId))return &Land;
    return nullptr;
}

static bool StoryRewardFits(const FTISession& State,const FPersonalStoryDefinition& Definition)
{
    const int Reward=Definition.RewardItem;
    if(Reward<0||Definition.RewardQuantity<=0)return true;
    const int ProjectedItem=State.Pack[Reward]+Definition.RewardQuantity-(Reward==Definition.Item?Definition.Quantity:0);
    if(Reward>=GrainSeed)return ProjectedItem<=999;
    const int Removed=Definition.Item<GrainSeed?Definition.Quantity:0;
    return State.BagSize()-Removed+Definition.RewardQuantity<=State.StockMax();
}

FString FSim::StoryRequirement(const FTIPerson& Person)const
{
    const auto* Definition=PersonalStoryFor(Person);
    if(!Definition)return Person.StoryArc>=0&&Person.StoryStage==3?TEXT("三段心愿都已完成，平常也来坐坐吧。"):FString();
    const auto* Land=ResidentIsland(S,Person.Id);
    if(!Land)return TEXT("这位邻居目前不在岛上。");
    TArray<FString> Missing;
    if(Person.Affinity<Definition->Affinity)
        Missing.Add(FString::Printf(TEXT("再熟悉一些，好感还差 %d（需要 %d）"),Definition->Affinity-Person.Affinity,Definition->Affinity));
    else if(Person.ActiveStoryId!=Definition->Id)Missing.Add(TEXT("下次聊天时，听听对方的新心愿"));
    if(!Land->Built(Definition->Facility))
        Missing.Add(FString::Printf(TEXT("让%s完工并开放"),Plans[Definition->Facility].Label));
    const int Held=S.Pack[Definition->Item];
    if(Held<Definition->Quantity)
        Missing.Add(FString::Printf(TEXT("随身再带%s ×%d（需要 %d，背包 %d）"),Goods[Definition->Item].Label,Definition->Quantity-Held,Definition->Quantity,Held));
    if(Land->Id!=S.Local)Missing.Add(FString::Printf(TEXT("先前往%s找到对方"),Isle[Land->Id]));
    else if(FVector2D::Distance(Person.Position,S.Player)>1.9)Missing.Add(TEXT("走到对方身边，亲手交给对方"));
    if(!StoryRewardFits(S,*Definition))Missing.Add(TEXT("给酬谢留出背包空间"));
    return Missing.IsEmpty()?TEXT("物品已带齐，可以亲手交付。不会占用今天的送礼次数。"):FString::Join(Missing,TEXT("\n"));
}

bool FSim::CanCompletePersonalStory(int PersonId)const
{
    const auto* Person=Here().Person(PersonId);
    if(!Person)return false;
    const auto* Definition=PersonalStoryFor(*Person);
    return Definition&&Person->ActiveStoryId==Definition->Id&&Person->Affinity>=Definition->Affinity&&
        Here().Built(Definition->Facility)>0&&Has(Definition->Item,Definition->Quantity)&&
        FVector2D::Distance(Person->Position,S.Player)<=1.9&&StoryRewardFits(S,*Definition);
}

bool FSim::CompletePersonalStory(int PersonId)
{
    auto* Person=Here().Person(PersonId);
    if(!Person)return Fail(TEXT("先走到这位邻居所在的岛上，再亲手交付心愿物品"));
    if(!CanCompletePersonalStory(PersonId))
    {
        const FString Requirement=StoryRequirement(*Person);
        return Fail(Requirement.IsEmpty()?FString(TEXT("这位邻居没有待交付的个人心愿")):Requirement);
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
    ++Person->StoryStage;Person->ActiveStoryId=0;Person->Mood=FMath::Min(100,Person->Mood+4);
    Award(18+Definition.Stage*6,1);
    Log(FString::Printf(TEXT("与%s完成「%s」。%s"),*Person->Name,Definition.Title,Definition.Thanks),true);
    Report(FString::Printf(TEXT("%s\n\n收到%s ×%d，酬谢 %d 元，声望 +1"),Definition.Thanks,Goods[Definition.RewardItem].Label,Definition.RewardQuantity,Definition.Cash));
    RefreshPersonalStories();
    ++Revision;
    return true;
}
}
