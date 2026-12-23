#include "IslandData.h"

namespace Tide
{
const Good Goods[CountItems]={
 {TEXT("小麦"),14,0xeabc45,TEXT("磨成面粉，或留作饲料")},
 {TEXT("胡萝卜"),19,0xf48b37,TEXT("生长快，适合熬汤")},
 {TEXT("番茄"),25,0xe75242,TEXT("夏天丰产，做三明治或罐头")},
 {TEXT("棉花"),30,0xf9edda,TEXT("可织成棉布，供给民宿")},
 {TEXT("南瓜"),37,0xe89328,TEXT("秋收时烤成派")},
 {TEXT("网纹瓜"),45,0x9abe58,TEXT("精品水果，也可榨汁")},
 {TEXT("海鱼"),29,0x56adc2,TEXT("清晨在钓点容易上钩")},
 {TEXT("青蟹"),51,0xe06548,TEXT("抓准时机起竿，或退潮赶海")},
 {TEXT("贝壳"),18,0xf6af9b,TEXT("低潮时沙滩上的礼物")},
 {TEXT("木料"),11,0xa8663b,TEXT("家具工坊、木屋和道路所需")},
 {TEXT("石料"),14,0x82909b,TEXT("铺路和建筑升级能省下运费")},
 {TEXT("山莓"),16,0xc94757,TEXT("林间采摘，可直接食用")},
 {TEXT("鲜奶"),26,0xfff6d9,TEXT("牧场出产，可制成奶酪")},
 {TEXT("鸡蛋"),17,0xffddaa,TEXT("鸡舍出产，也是旅客喜欢的早餐")},
 {TEXT("面粉"),32,0xf2dbac,TEXT("小麦经磨坊加工制成")},
 {TEXT("面包"),42,0xdb8b3d,TEXT("居民每天购买的主食")},
 {TEXT("果汁"),53,0xef7b57,TEXT("夏天在海边很受欢迎")},
 {TEXT("奶酪"),69,0xffc750,TEXT("适合做三明治和高级礼品")},
 {TEXT("棉布"),78,0x619cb9,TEXT("民宿会定期采购床单")},
 {TEXT("橡木椅"),105,0x9a633a,TEXT("新居民置办家具时的首选")},
 {TEXT("海鲜汤"),80,0xdb6b4b,TEXT("渔民的家常菜，恢复大量体力")},
 {TEXT("南瓜派"),103,0xe59241,TEXT("秋天最值得分享的点心")},
 {TEXT("三明治"),116,0x87ac4f,TEXT("咖啡馆的招牌午餐")},
 {TEXT("海味罐头"),124,0x4f97a6,TEXT("耐储存，适合跨岛贸易")},
 {TEXT("珍珠"),165,0xddd7f1,TEXT("在白礁岛和潮池偶有发现")},
 {TEXT("蜂蜜"),48,0xffb225,TEXT("花园与果林让蜂箱增产")},
 {TEXT("麦种"),4,0xdba53b,TEXT("春季丰收，发芽很快")},
 {TEXT("萝卜种"),5,0xde7437,TEXT("一个白天就能吃到的蔬菜")},
 {TEXT("番茄种"),8,0xe64c3e,TEXT("夏日的红色果实")},
 {TEXT("棉籽"),9,0xece3ca,TEXT("夏种秋织，棉布销路好")},
 {TEXT("南瓜种"),12,0xd48533,TEXT("适宜秋季栽培")},
 {TEXT("瓜种"),16,0xb6c865,TEXT("在岬角的梯田品质最佳")},
 {TEXT("鱼饵"),4,0xc0887a,TEXT("一次垂钓消耗一份")}
};
const Blueprint Plans[CountKinds]={
 {TEXT("石板路"),16,0,0,1,0,0xcfb691,TEXT("连接街区，通勤和运货更快。可按住左键铺设")},
 {TEXT("花圃"),55,1,0,1,0,0xec8e8d,TEXT("蜜蜂的食堂，吸引游客，提升邻近地价")},
 {TEXT("海风小屋"),260,4,0,3,1,0xe6794c,TEXT("容纳 3 人，每日收租。有空缺时吸引新住户")},
 {TEXT("公寓"),690,11,0,7,1,0x758faf,TEXT("容纳 8 人，附近的公园能缓解拥挤")},
 {TEXT("杂货铺"),325,6,1,4,1,0xe9914e,TEXT("居民购买口粮，扩大每日零售规模")},
 {TEXT("仓库"),270,5,1,4,0,0x98735c,TEXT("增加 120 存储，缩短工坊到货距离")},
 {TEXT("林荫公园"),195,4,0,3,1,0x589c69,TEXT("提供散步和约会地点，减轻周围污染")},
 {TEXT("学校"),540,10,2,6,1,0xd99755,TEXT("孩子上学，职工技能成长更快")},
 {TEXT("诊所"),490,11,2,5,1,0x67b0ab,TEXT("改善健康、延长寿命，增加居民的安心感")},
 {TEXT("公共水井"),300,5,0,4,0,0x73afce,TEXT("每天供应 24 份井水。扩建住区或迎接热浪前，先确认淡水够用")},
 {TEXT("回收站"),290,7,1,4,0,0x639d76,TEXT("每天清运 14 份垃圾。尽量远离住宅")},
 {TEXT("风力机"),355,4,0,5,0,0x81c7c7,TEXT("提供 24 单位供电，让工厂恢复满负荷")},
 {TEXT("车站"),240,4,0,3,0,0x428b9b,TEXT("路网节点，开通班车，降低通勤负担")},
 {TEXT("防风林"),80,0,0,2,0,0x3e956b,TEXT("改善生态，抵御风灾。每个林地每天净化环境")},
 {TEXT("木篱笆"),20,0,0,1,0,0xa96c45,TEXT("分隔地块，形成漂亮的庭院")},
 {TEXT("菜畦"),48,0,0,1,2,0xa87945,TEXT("亲手播种、浇水、收割。每一格可单独种植")},
 {TEXT("合作农场"),335,6,1,4,2,0xc6b458,TEXT("雇工种植所选作物，自动购买种子并送仓")},
 {TEXT("鸡舍"),270,4,1,3,2,0xd38c55,TEXT("每日消耗 1 小麦，产出 4 鸡蛋")},
 {TEXT("牧场"),430,7,1,5,2,0xc8664b,TEXT("每日消耗 2 小麦，产出 4 鲜奶")},
 {TEXT("果园"),290,5,1,4,2,0x76af4e,TEXT("不消耗种子，每日采摘山莓。秋季产量更高")},
 {TEXT("蜂场"),235,3,1,3,2,0xf2b941,TEXT("每日采蜜，附近有果园或花圃时增加产量")},
 {TEXT("海钓屋"),340,7,1,4,2,0x4e9ca6,TEXT("建在岸边，清晨出船。白礁岛渔获更丰厚")},
 {TEXT("风车磨坊"),380,6,1,5,3,0xd58b52,TEXT("每天将 3 小麦磨成 2 面粉。也可亲自开机")},
 {TEXT("面包房"),425,8,1,5,3,0xc45a41,TEXT("将 2 面粉烤成 4 面包，能直接供应住户")},
 {TEXT("奶酪坊"),480,8,1,5,3,0xe5b95d,TEXT("3 鲜奶压出 2 奶酪")},
 {TEXT("果汁屋"),320,6,1,4,3,0xef8b54,TEXT("4 山莓榨成 3 杯果汁")},
 {TEXT("纺织社"),510,9,1,6,3,0x668ac2,TEXT("3 棉花纺成 2 匹棉布")},
 {TEXT("家具工坊"),470,9,1,5,3,0x9f6f4c,TEXT("4 木料制成 1 张椅子。留意对邻舍的噪音")},
 {TEXT("海鲜食堂"),465,8,1,5,3,0x2d919a,TEXT("2 海鱼与 1 胡萝卜煮成 2 份汤。可手作料理")},
 {TEXT("罐头厂"),765,12,2,8,3,0x748e9b,TEXT("加工青蟹和番茄，制作耐储存的海味罐头")},
 {TEXT("观海民宿"),610,12,2,6,4,0x408dab,TEXT("每晚接待 6 位旅客。提供棉布可以增收")},
 {TEXT("咖啡馆"),390,9,1,5,4,0x317e70,TEXT("用面包与奶酪做三明治，提高游客消费")},
 {TEXT("栈桥"),130,3,0,3,4,0xb77950,TEXT("岸边的散步栈道，增加旅客和垂钓点")},
 {TEXT("航海馆"),920,14,2,9,4,0x598caa,TEXT("吸引文化访客，收藏越丰富收益越高")},
 {TEXT("海水浴场"),410,6,1,4,4,0x38b6ba,TEXT("岸边休闲地，夏季客流翻倍")},
 {TEXT("露营地"),255,5,1,4,4,0xdf9755,TEXT("接待 3 位背包客。林地旁的游客更多")},
 {TEXT("灯塔"),1100,11,0,8,4,0xd7583e,TEXT("岸边航标，吸引旅人，守护风暴中的货船")},
 {TEXT("渡轮站"),950,12,2,8,4,0x338da6,TEXT("开通远洋贸易与客轮，增加旅客接待量")},
 {TEXT("村公所"),0,0,0,0,1,0x65808e,TEXT("议事与财务中心。工班从这里领取施工单")},
 {TEXT("喷泉广场"),270,3,0,4,1,0x48b5c8,TEXT("提升居住品质和街区人气")},
 {TEXT("街灯"),42,1,0,1,0,0xd0a447,TEXT("照亮道路，可作为道路连接使用")},
 {TEXT("玻璃温室"),680,11,1,6,2,0x64bca8,TEXT("自动种植，不受季节影响，需电力供应")}
};
const Formula Recipes[]={
 {Mill,Grain,3,-1,0,Flour,2},{Bakery,Flour,2,-1,0,Bread,4},{Coop,Grain,1,-1,0,Egg,4},
 {Ranch,Grain,2,-1,0,Milk,4},{Creamery,Milk,3,-1,0,Cheese,2},{JuiceBar,Berry,4,-1,0,Juice,3},
 {Loom,Cotton,3,-1,0,Cloth,2},{Workshop,Timber,4,-1,0,Chair,1},{Kitchen,Fish,2,Carrot,1,Stew,2},
 {Cannery,Crab,1,Tomato,2,Preserve,2},{Cafe,Bread,2,Cheese,1,Sandwich,2},{Bakery,Pumpkin,1,Flour,1,Pie,2},
 {Kitchen,Melon,1,-1,0,Juice,2},{Kitchen,Grain,2,-1,0,Flour,1},{Kitchen,Flour,2,-1,0,Bread,3}
};
const int RecipeCount=UE_ARRAY_COUNT(Recipes);
const Story Chapters[]={
 {TEXT("一小块地"),TEXT("小满把一把麦种放上窗台。刚到岛上，先和邻居打声招呼，再看看田埂那边。"),TEXT("收一次庄稼，和 1 位居民聊天"),120},
 {TEXT("开市的铜铃"),TEXT("市场今天重开。木匠正收木料，海生想要一筐小麦。先做成第一笔交易。"),TEXT("卖出至少 50 元商品，铺设 2 格路"),160},
 {TEXT("风吹麦浪"),TEXT("当年的磨坊停了很久。现在有了麦子，也该让风叶重新转起来。"),TEXT("建成磨坊和面包房，制作 4 个面包"),340},
 {TEXT("窗户里有光"),TEXT("两户人家问起岛上的空房。修好小屋，给新邻居一个住下来的理由。"),TEXT("常住居民达到 16 人，完成 2 笔订单"),450},
 {TEXT("第一批旅客"),TEXT("报纸刊登了港湾的照片，来信都在问能不能留下来看日出。"),TEXT("建成民宿或营地，累计接待 20 位游客"),580},
 {TEXT("同一片海"),TEXT("旧码头旁又系着远航船。去认识南边的农人，或者白礁的渔民。"),TEXT("建成渡轮站，再开辟 1 座岛"),720},
 {TEXT("远航日记"),TEXT("不管住多远，早晨都能吃到自家岛上烤的面包。"),TEXT("拥有 3 岛，累计送达 20 件跨岛货物"),1120},
 {TEXT("万家灯火"),TEXT("海生说，灯塔点亮那天，全岛都该来吃顿饭。"),TEXT("主岛有灯塔，人口 40、声望 70、主岛幸福 70"),2000}
};
const int StoryCount=UE_ARRAY_COUNT(Chapters);
const Dilemma EventsList[]={
 {TEXT("大风前夜"),TEXT("港务员来电。明天的阵风可能损坏屋顶，工班今晚能帮全岛加固。"),TEXT("加固屋顶，防护两天"),TEXT("留钱周转，承担维修费"),85},
 {TEXT("周末赶集"),TEXT("远道来的果贩想和居民办一次周末集市，摊位要占用广场的一角。"),TEXT("合办集市，三天引流"),TEXT("保留广场，居民更开心"),65},
 {TEXT("雨水花园"),TEXT("学校希望把拐角改成雨水花园。孩子们愿意帮忙维护。"),TEXT("清除垃圾，改善环境"),TEXT("只收集雨水，补充体力"),55},
 {TEXT("新店合伙人"),TEXT("老木匠打算把经验教给学徒。如果能借到启动金，他们会尝试自营店。"),TEXT("提供创业金，积累民间资本"),TEXT("收下木匠送的 3 份木料"),95},
 {TEXT("海峡货单"),TEXT("隔壁岛急需救灾口粮。你可以代购一批，也可以派人送信联络商会。"),TEXT("代购救灾粮，声望 +6"),TEXT("联络商会，声望 +1"),110},
 {TEXT("丰收宴"),TEXT("岛民想请建设队来家里吃饭。广场上已经支起了长桌。"),TEXT("宴请全村，幸福 +8"),TEXT("给工班留便当，面包 +2"),80},
 {TEXT("候鸟停靠"),TEXT("观鸟人发现一群迁徙的燕鸥。沙滩能开放给游客，也能留给小鸟。"),TEXT("留出安静海湾，声望 +4"),TEXT("开设观鸟团，增加垃圾和客流"),25},
 {TEXT("烘焙夜校"),TEXT("小满想在关店后教大家做面包，需要一笔钱修烤炉。"),TEXT("全岛工人技能提高"),TEXT("开放讲座，声望 +2"),140}
};
const int EventCount=UE_ARRAY_COUNT(EventsList);
const TCHAR* Names[]={TEXT("林小满"),TEXT("陈海生"),TEXT("苏雨晴"),TEXT("周木匠"),TEXT("阿宁"),TEXT("夏舟"),TEXT("池小雨"),TEXT("钟竹"),TEXT("叶青禾"),TEXT("白露"),TEXT("何川"),TEXT("方阿姨"),TEXT("朱小鱼"),TEXT("麦穗"),TEXT("唐安"),TEXT("陆羽"),TEXT("谢芸"),TEXT("汪松"),TEXT("梁实"),TEXT("潘一帆"),TEXT("陆芽"),TEXT("云喜"),TEXT("沈照"),TEXT("林珊"),TEXT("严好"),TEXT("越溪"),TEXT("辛阿婆"),TEXT("秋桐"),TEXT("黄石"),TEXT("肖岛"),TEXT("高北"),TEXT("程舒")};
const TCHAR* Isle[Islands]={TEXT("潮汐岛"),TEXT("青柑屿"),TEXT("白礁岛")};
const TCHAR* IslandIntro[Islands]={TEXT("老渔村和红瓦小屋，适合工坊与混合产业。"),TEXT("梯田与蜜林。自动农场和果园额外丰收。"),TEXT("浅滩与礁岩。更多螃蟹、珍珠和观光客。")};
const TCHAR* Styles[]={TEXT("蓝湾"),TEXT("原木"),TEXT("茶乡"),TEXT("港城"),TEXT("田园")};
const TCHAR* Sky[]={TEXT("晴朗"),TEXT("多云"),TEXT("阵雨"),TEXT("热浪"),TEXT("大风")};
const TCHAR* Season[]={TEXT("春"),TEXT("夏"),TEXT("秋"),TEXT("冬")};
const TCHAR* Jobs[]={TEXT("在家"),TEXT("赶路"),TEXT("工作"),TEXT("逛市场"),TEXT("散步"),TEXT("看诊"),TEXT("施工"),TEXT("上学"),TEXT("退休"),TEXT("看店"),TEXT("观光"),TEXT("休息")};
const TCHAR* Accounts[]={TEXT("商品销售"),TEXT("房租与税"),TEXT("观光收入"),TEXT("订单出口"),TEXT("委托奖励"),TEXT("借款"),TEXT("采购原料"),TEXT("员工工资"),TEXT("日常维护"),TEXT("利息"),TEXT("工程投资"),TEXT("运输开销"),TEXT("偿还本金"),TEXT("活动支出")};
const TCHAR* Zones[]={TEXT("取消划区"),TEXT("住宅用地"),TEXT("农牧用地"),TEXT("商业用地"),TEXT("度假用地")};
const TCHAR* Traits[]={TEXT("手艺人"),TEXT("园艺迷"),TEXT("旅行家"),TEXT("爱热闹"),TEXT("重家庭"),TEXT("会理财")};
const TCHAR* ResidentLines[]={
 TEXT("等烤箱热了，码头那边也闻得到面包香。"),TEXT("退潮后去沙滩看看，石缝里常有青蟹。"),TEXT("给菜畦浇点水吧。下场雨就更好了。"),
 TEXT("我喜欢听锯木头的声音，邻居们可不一定。"),TEXT("我在记每天第一班船靠岸的时间。"),TEXT("小时候一抬头，总能看见那座灯塔。"),
 TEXT("给果园种几丛花，来年就会有新蜂群。"),TEXT("天气好的傍晚，海水会变成果酱的颜色。"),TEXT("今天街口的摊位换了新的蓝花布。"),
 TEXT("我给窗边的花盆起了名字，你可别笑。"),TEXT("听说白礁岛的海鱼比咱们这里肥。"),TEXT("有空来家里坐坐，我刚泡好一壶茶。")};
const int GrowHours[6]={6,4,10,12,16,18};
const int Yields[6]={4,3,4,4,3,3};
const int FavoredSeason[6]={0,3,1,1,2,1};
const FIntPoint Cardinal[4]={{1,0},{0,1},{-1,0},{0,-1}};

double Coast(int I,FVector2D P)
{
    const double x=(P.X-(I==0 ? 8.0 : 5.0))/(I==0?15.5:11.8);
    const double y=(P.Y+(I==1?1.5:0.))/(I==2?14.5:18.5);
    const double a=FMath::Atan2(y,x);
    return (1.0-FMath::Sqrt(x*x+y*y)+.047*FMath::Sin(a*5.+I)+.026*FMath::Sin(8.*a-1.2)+.014*FMath::Sin(13.*a+I))*15.;
}
double Ground(int I,FVector2D P)
{
    double d=Coast(I,P);
    if(d<0)return FMath::Max(-160.,d*68.);
    double v=FMath::SmoothStep(0.,2.15,d)*64.+FMath::Min(15.,d*14.);
    double h=FMath::SmoothStep(10.,19.,P.X);
    return v+h*FMath::SmoothStep(1.,4.,d)*(100.+90.*FMath::Sin(P.Y*0.34+I))+FMath::SmoothStep(1.5,5.,d)*FMath::Sin(P.Y*.57)*4.;
}
FVector WorldAt(int I,FVector2D P,double H){return {P.X*Unit,P.Y*Unit,Ground(I,P)+H};}
FString DateText(int Days)
{
    return FString::Printf(TEXT("第 %d 年  %s %02d 日"),(Days-1)/(4*SeasonDays)+1,Season[(Days-1)/SeasonDays%4],(Days-1)%SeasonDays+1);
}
FString Cash(int Money)
{
    FString S=FString::FromInt(FMath::Abs(Money));
    for(int i=S.Len()-3;i>0;i-=3) S.InsertAt(i,TEXT(","));
    return Money<0?TEXT("-")+S:S;
}
FString FormulaText(int Index)
{
    if(Index<0||Index>=RecipeCount)return FString();
    const auto& R=Recipes[Index];
    FString In=FString::Printf(TEXT("%s ×%d"),Goods[R.A].Label,R.NA);
    if(R.B>=0)In+=FString::Printf(TEXT(" + %s ×%d"),Goods[R.B].Label,R.NB);
    return In+FString::Printf(TEXT("  →  %s ×%d"),Goods[R.Out].Label,R.Qty);
}
}
using namespace Tide;
int FTIPlace::Capacity() const {return Ready()?(Kind==Home?3:Kind==Apt?8:Kind==Inn?6:Kind==Camp?3:0)*Level:0;}
int FTIPlace::JobSlots() const {return Ready()?FMath::Min(TargetJobs,Plans[Kind].Jobs+(Plans[Kind].Jobs?Level-1:0)):0;}
int FTIPlace::CostPerDay() const{return Ready()&&!Owner? Plans[Kind].Upkeep*Level:0;}
bool FTIPlace::Ripe() const{return Crop>=0 && Crop<6 && Growth>=GrowHours[Crop]*2;}
FTIPlace* FTILand::At(FIntPoint P){return Places.FindByPredicate([P](const auto& B){return B.Cell==P;});}
const FTIPlace* FTILand::At(FIntPoint P)const{return Places.FindByPredicate([P](const auto& B){return B.Cell==P;});}
FTIPlace* FTILand::ById(int N){return Places.FindByPredicate([N](const auto& B){return B.Id==N;});}
const FTIPlace* FTILand::ById(int N)const{return Places.FindByPredicate([N](const auto& B){return B.Id==N;});}
FTIPerson* FTILand::Person(int N){return People.FindByPredicate([N](const auto& R){return R.Id==N;});}
const FTIPerson* FTILand::Person(int N)const{return People.FindByPredicate([N](const auto& R){return R.Id==N;});}
FTINode* FTILand::Node(FIntPoint P){return Nodes.FindByPredicate([P](const auto& N){return N.Cell==P;});}
const FTINode* FTILand::Node(FIntPoint P)const{return Nodes.FindByPredicate([P](const auto& N){return N.Cell==P;});}
int FTILand::Built(int K)const {int N=0;for(auto& B:Places) if(B.Ready()&&B.Kind==K) ++N;return N;}
int FTILand::Total(int K)const {int N=0;for(auto& B:Places) if(B.Ready()&&B.Kind==K) N+=B.Level;return N;}
int FTILand::Housing()const {return 3*Total(Home)+8*Total(Apt);}
int FTILand::Jobs()const {int N=0; for(auto& B:Places) N+=B.JobSlots(); return N;}
int FTILand::Happy()const {int N=0; for(auto& R:People) N+=R.Mood; return People.Num()?N/People.Num():50;}
int FTILand::StockTotal()const {int N=0; for(auto n:Stocks) N+=n; return N;}
int FTILand::StockCap()const{return 120+Total(Warehouse)*120;}
int FTILand::Nearest(int K,FIntPoint P)const {int V=INT_MAX,N=0; for(auto& B:Places)if(B.Kind==K&&B.Ready()&&Range(P,B.Cell)<V){N=B.Id;V=Range(P,B.Cell);} return N;}
int FTILand::Occupants(int House)const {int N=0;for(auto& R:People) N+=R.Home==House;return N;}
int FTILand::FamilyReservations(int House)const
{
    int Reserved=0;
    for(const auto& Building:Places)
    {
        if(!IsHome(Building.Kind)||!Building.Ready()||(House&&House!=Building.Id)||Building.Capacity()<=Occupants(Building.Id))continue;
        bool YoungCouple=false;
        for(const auto& Person:People)if(Person.Home==Building.Id&&Person.Partner>Person.Id&&Person.Age>=23&&Person.Age<=42)
        {
            const auto* Partner=People.FindByPredicate([&](const auto& Other){return Other.Id==Person.Partner;});
            if(Partner&&Partner->Partner==Person.Id&&Partner->Home==Person.Home&&Partner->Age>=23&&Partner->Age<=42){YoungCouple=true;break;}
        }
        Reserved+=YoungCouple;
    }
    return Reserved;
}
int FTILand::ImmigrantVacancy()const
{
    int Vacancies=0;
    for(const auto& Building:Places)if(IsHome(Building.Kind)&&Building.Ready()&&!Building.Owner)
        Vacancies+=FMath::Max(0,Building.Capacity()-Occupants(Building.Id)-FamilyReservations(Building.Id));
    return Vacancies;
}
int FTILand::Zone(FIntPoint P)const {for(auto& Z:Zones) if(Z.Cell==P)return Z.Kind;return 0;}
int FTILand::Value(FIntPoint P)const
{
    int V=80+Clean/3+(Coast(Id,Pt(P))<4.?30:0);
    for(auto& B:Places)
    {
        if(!B.Ready()||Range(P,B.Cell)>3) continue;
        switch(B.Kind)
        {
        case Park:case Clinic:case School:case Fountain:V+=16;break;
        case Recycle:case Workshop:case Cannery:V-=28;break;
        case Garden:case Lamp:case Grove:V+=5;break;
        case Market:case Stop:V+=9;break;
        default:break;
        }
    }
    return FMath::Clamp(V,30,205);
}
int FTILand::AveragePrice(FIntPoint P)const {return Value(P)*4+People.Num()*2;}
int FTIDay::Net()const {int64 N=0;for(auto n:Flow)N+=n;return static_cast<int>(FMath::Clamp<int64>(N,MIN_int32,MAX_int32));}
int FTIDay::OperatingNet()const
{
    int64 N=0;
    for(int Category:{Sales,Lease,Guests,Export,Costs,Payroll,Upkeep,Interest,Freight,Events})
        if(Flow.IsValidIndex(Category))N+=Flow[Category];
    return static_cast<int>(FMath::Clamp<int64>(N,MIN_int32,MAX_int32));
}
int FTISession::Population()const {int N=0;for(auto& L:Lands)if(L.Owned)N+=L.People.Num();return N;}
int FTISession::Owned()const {int N=0;for(auto& L:Lands)if(L.Owned)++N;return N;}
int FTISession::BagSize()const{int N=0; for(int i=0;i<FMath::Min(Pack.Num(),(int)GrainSeed);i++)N+=Pack[i];return N;}


