#include "IslandData.h"
#include "IslandHomes.h"

namespace Tide
{
// What a works may order from abroad when the store has none.
bool Fetched(int I){return I==Timber||I==Cotton||I==SteelSheet||I==MachineParts||I==Fuel;}
const Good Goods[CountItems]={
 {TEXT("小麦"),14,0xeabc45,TEXT("")},
 {TEXT("胡萝卜"),19,0xf48b37,TEXT("")},
 {TEXT("番茄"),25,0xe75242,TEXT("")},
 {TEXT("棉花"),30,0xf9edda,TEXT("")},
 {TEXT("南瓜"),37,0xe89328,TEXT("")},
 {TEXT("哈密瓜"),45,0x9abe58,TEXT("")},
 {TEXT("海鱼"),29,0x56adc2,TEXT("")},
 {TEXT("螃蟹"),51,0xe06548,TEXT("")},
 {TEXT("贝壳"),18,0xf6af9b,TEXT("")},
 {TEXT("木材"),11,0xa8663b,TEXT("")},
 {TEXT("石料"),14,0x82909b,TEXT("")},
 {TEXT("蓝莓"),16,0xc94757,TEXT("")},
 {TEXT("牛奶"),26,0xfff6d9,TEXT("")},
 {TEXT("鸡蛋"),17,0xffddaa,TEXT("")},
 {TEXT("面粉"),32,0xf2dbac,TEXT("")},
 {TEXT("面包"),42,0xdb8b3d,TEXT("")},
 {TEXT("果茶"),53,0xef7b57,TEXT("")},
 {TEXT("芝士"),69,0xffc750,TEXT("")},
 {TEXT("T 恤"),78,0x619cb9,TEXT("")},
 {TEXT("露营椅"),105,0x9a633a,TEXT("")},
 {TEXT("烤鱼"),80,0xdb6b4b,TEXT("")},
 {TEXT("南瓜派"),103,0xe59241,TEXT("")},
 {TEXT("三明治"),116,0x87ac4f,TEXT("")},
 {TEXT("海鲜酱"),124,0x4f97a6,TEXT("")},
 {TEXT("珍珠"),165,0xddd7f1,TEXT("")},
 {TEXT("蜂蜜"),48,0xffb225,TEXT("")},
 {TEXT("小麦种子"),4,0xdba53b,TEXT("")},
 {TEXT("胡萝卜种子"),5,0xde7437,TEXT("")},
 {TEXT("番茄种子"),8,0xe64c3e,TEXT("")},
 {TEXT("棉花种子"),9,0xece3ca,TEXT("")},
 {TEXT("南瓜种子"),12,0xd48533,TEXT("")},
 {TEXT("哈密瓜种子"),16,0xb6c865,TEXT("")},
 {TEXT("鱼饵"),4,0xc0887a,TEXT("")},
 {TEXT("椰子"),12,0x9b6b3f,TEXT("")},
 {TEXT("椰油"),44,0xf3e2a2,TEXT("")},
 {TEXT("甘蔗"),9,0xa8c45a,TEXT("")},
 {TEXT("糖"),38,0xffffff,TEXT("")},
 {TEXT("香草"),120,0x5a3a28,TEXT("")},
 {TEXT("鱼罐头"),48,0xc9ced2,TEXT("")},
 {TEXT("瓶装水"),16,0x9fdcf5,TEXT("")},
 {TEXT("磷矿石"),34,0xd9c9a0,TEXT("")},
 {TEXT("水泥"),30,0xb5b5b0,TEXT("")},
 {TEXT("燃油"),22,0x3a3a40,TEXT("")},
 {TEXT("钢材"),48,0x8f9aa3,TEXT("")},
 {TEXT("零件"),90,0x6f7c88,TEXT("")},
 {TEXT("药品"),110,0xe86a6a,TEXT("")}
};
const Blueprint Plans[CountKinds]={
 {TEXT("马路"),16,0,0,1,0,0xcfb691,TEXT("移动与运输提速")},
 {TEXT("花坛"),55,1,0,1,0,0xec8e8d,TEXT("周边房租 +")},
 {TEXT("小楼"),260,3,0,3,1,0xe6794c,TEXT("住房 +3")},
 {TEXT("公寓楼"),690,8,0,7,1,0x758faf,TEXT("住房 +8")},
 {TEXT("便利店"),450,10,2,4,1,0xe9914e,TEXT("零食、日用品")},
 {TEXT("仓库"),270,5,1,4,0,0x98735c,TEXT("库容 +200")},
 {TEXT("口袋公园"),195,4,0,3,1,0x589c69,TEXT("国民心情 +2")},
 {TEXT("学校"),540,10,2,6,1,0xd99755,TEXT("培训速度 +100%")},
 {TEXT("诊所"),490,11,2,5,1,0x67b0ab,TEXT("国民心情 +3")},
 {TEXT("净水站"),300,5,0,4,0,0x73afce,TEXT("供水 +24")},
 {TEXT("环卫站"),290,7,1,4,0,0x639d76,TEXT("垃圾 −14，有异味")},
 {TEXT("风力发电机"),355,4,0,5,0,0x81c7c7,TEXT("供电 +24")},
 {TEXT("公交站"),240,4,0,3,0,0x428b9b,TEXT("运输 +30%，通勤 −50%")},
 {TEXT("防风林"),80,0,0,2,0,0x3e956b,TEXT("环境 +4，减少台风损坏")},
 {TEXT("栏杆"),20,0,0,1,0,0xa96c45,TEXT("装饰")},
 {TEXT("菜地"),48,0,0,1,2,0xa87945,TEXT("手动种植")},
 {TEXT("农场"),335,6,1,4,2,0xc6b458,TEXT("自动种植")},
 {TEXT("养鸡场"),270,4,1,3,2,0xd38c55,TEXT("小麦 → 鸡蛋")},
 {TEXT("奶牛场"),430,7,1,5,2,0xc8664b,TEXT("小麦 → 牛奶")},
 {TEXT("蓝莓园"),290,5,1,4,2,0x76af4e,TEXT("产出蓝莓")},
 {TEXT("养蜂场"),235,3,1,3,2,0xf2b941,TEXT("产出蜂蜜，邻近花坛增产")},
 {TEXT("渔船码头"),340,7,1,4,2,0x4e9ca6,TEXT("产出海鱼，需靠海")},
 {TEXT("面粉厂"),530,6,1,5,3,0xd58b52,TEXT("小麦 → 面粉")},
 {TEXT("面包店"),600,14,2,5,3,0xc45a41,TEXT("面包、蛋糕")},
 {TEXT("芝士工坊"),670,8,1,5,3,0xe5b95d,TEXT("牛奶 → 芝士")},
 {TEXT("奶茶店"),450,10,2,4,3,0xef8b54,TEXT("饮品、冰淇淋")},
 {TEXT("服装工作室"),710,9,1,6,3,0x668ac2,TEXT("棉花 → T 恤")},
 {TEXT("木工工作室"),660,9,1,5,3,0x9f6f4c,TEXT("木材 → 露营椅，有噪音")},
 {TEXT("海鲜大排档"),900,18,4,5,3,0x2d919a,TEXT("海鲜餐饮，夜间客流 +")},
 {TEXT("海鲜加工厂"),1070,12,2,8,3,0x748e9b,TEXT("螃蟹、番茄 → 海鲜酱")},
 {TEXT("民宿"),1000,30,3,6,4,0x408dab,TEXT("床位 +6")},
 {TEXT("咖啡馆"),700,14,3,5,4,0x317e70,TEXT("咖啡、简餐")},
 {TEXT("观海栈道"),130,3,0,3,4,0xb77950,TEXT("景点，可垂钓，需靠海")},
 {TEXT("海洋馆"),1290,18,4,9,4,0x598caa,TEXT("室内娱乐，雨天客流 +")},
 {TEXT("海滨浴场"),570,10,2,4,4,0x38b6ba,TEXT("海滩娱乐，需靠海")},
 {TEXT("露营地"),360,12,0,4,4,0xdf9755,TEXT("床位 +6，无需员工")},
 {TEXT("灯塔"),1100,11,0,8,4,0xd7583e,TEXT("大风正常通航，需靠海")},
 {TEXT("轮渡码头"),950,12,2,8,4,0x338da6,TEXT("运力 60，连接外岛")},
 {TEXT("政府"),0,0,3,0,1,0x65808e,TEXT("")},
 {TEXT("音乐喷泉"),270,3,0,4,1,0x48b5c8,TEXT("景点，周边房租 +")},
 {TEXT("路灯"),42,1,0,1,0,0xd0a447,TEXT("夜间照明")},
 {TEXT("智能温室"),680,11,1,6,2,0x64bca8,TEXT("四季可种，需供电")},
 {TEXT("光伏板"),310,2,0,3,0,0x2f6fb0,TEXT("晴天供电 +16")},
 {TEXT("快递驿站"),420,8,2,4,1,0xf59e42,TEXT("开通网店配送")},
 {TEXT("共享电动车"),160,3,0,2,0,0x2fb7a6,TEXT("扩大步行范围")},
 {TEXT("烧烤摊"),420,8,2,3,4,0xe8603c,TEXT("夜宵，有噪音")},
 {TEXT("冲浪店"),730,12,2,5,4,0x2aa7d8,TEXT("水上娱乐，需靠海")},
 {TEXT("海景酒店"),4200,120,8,14,4,0x5c8fd6,TEXT("床位 +20，需靠海")},
 {TEXT("公共厕所"),120,3,0,2,0,0x7fc6c0,TEXT("减少卫生差评")},
 {TEXT("自动售货机"),90,1,0,1,1,0xf0504a,TEXT("饮品，无需员工")},
 {TEXT("打卡牌"),110,1,0,1,4,0xf2598a,TEXT("景点")},
 {TEXT("充气大黄鸭"),460,6,0,3,4,0xffcf3a,TEXT("海上景点，需靠海")},
 {TEXT("露天电影"),810,14,2,5,4,0x7a6cd0,TEXT("夜间娱乐")},
 {TEXT("篮球场"),180,2,0,2,1,0xe08a4e,TEXT("国民心情 +2")},
 {TEXT("通信基站"),340,4,0,4,0,0x9aa7b4,TEXT("吸引远程办公，网店 +25%")},
 {TEXT("摩天轮"),6000,60,2,24,4,0xf26d8f,TEXT("娱乐，全岛地标")},
 {TEXT("礼品店"),500,10,2,4,4,0xf7a8b8,TEXT("纪念品")},
 {TEXT("高层公寓"),2600,30,0,16,1,0x8fb3d9,TEXT("住房 +40"),2,2},
 {TEXT("廉租楼"),420,9,0,6,1,0xd8b48a,TEXT("住房 +10，低房租")},
 {TEXT("别墅"),980,10,0,7,1,0xf0e2c8,TEXT("住房 +2，高收入住户")},
 {TEXT("菜市场"),600,14,5,4,1,0xe8a04a,TEXT("国民生鲜采购")},
 {TEXT("商场"),3600,60,9,16,1,0xe27fa6,TEXT("国民与游客购物"),2,2},
 {TEXT("银行"),900,10,2,7,1,0x3f7fae,TEXT("民间投资 +"),1,1,OnLand,1},
 {TEXT("加油站"),460,6,1,4,0,0xe5533d,TEXT("道路通行 +60")},
 {TEXT("写字楼"),1400,20,9,9,1,0x6f9fc4,TEXT("创汇，需网络覆盖"),1,1,OnLand,1},
 {TEXT("水上屋"),900,40,2,6,4,0xc98f5a,TEXT("床位 +4，建于浅海"),1,1,OnWater},
 {TEXT("潜水中心"),900,16,3,5,4,0x2f9fd0,TEXT("潜水娱乐，依赖珊瑚度"),1,1,OnShore,1},
 {TEXT("赌场"),2400,40,6,10,4,0xb8323f,TEXT("创汇，治安 −")},
 {TEXT("椰林"),180,2,1,3,2,0x4fa05a,TEXT("产出椰子")},
 {TEXT("香草园"),460,6,1,5,2,0x7aa85c,TEXT("产出香草")},
 {TEXT("珍珠养殖场"),720,8,1,6,2,0xbfb8e0,TEXT("产出珍珠，需清洁海域"),1,1,OnWater},
 {TEXT("甘蔗田"),220,3,1,3,2,0x9fbf4a,TEXT("产出甘蔗")},
 {TEXT("制糖厂"),820,10,2,7,3,0xd7c7a0,TEXT("甘蔗 → 糖")},
 {TEXT("椰油厂"),760,9,2,6,3,0xcf9a5a,TEXT("椰子 → 椰油")},
 {TEXT("鱼罐头厂"),1500,16,4,9,3,0x4f8fa8,TEXT("海鱼、钢材 → 鱼罐头"),2,1},
 {TEXT("瓶装水厂"),900,10,2,7,3,0x6fc3e6,TEXT("产出瓶装水，用水 12")},
 {TEXT("造船厂"),4200,44,8,20,3,0x5a7488,TEXT("钢材、零件 → 船舶"),3,2,OnQuay,1},
 {TEXT("水泥厂"),2600,30,5,14,3,0xa9a49a,TEXT("燃油 → 水泥，有粉尘"),2,2},
 {TEXT("磷矿"),2200,24,6,10,3,0xc9b48a,TEXT("产出磷矿石，采空后荒废"),2,2},
 {TEXT("集装箱堆场"),1100,10,2,6,0,0xd9663a,TEXT("装卸 +40，库容 +600"),2,2},
 {TEXT("大学"),3600,42,6,18,1,0x9a5f45,TEXT("培养高等教育人才"),2,2,OnLand,2},
 {TEXT("医院"),3800,46,8,18,1,0x5fb8b0,TEXT("医疗 +260"),2,2,OnLand,2},
 {TEXT("警察局"),620,12,3,6,1,0x2f5fa8,TEXT("治安覆盖 9 格"),1,1,OnLand,1},
 {TEXT("消防站"),580,11,2,6,1,0xd8402f,TEXT("消防覆盖 8 格")},
 {TEXT("邮局"),340,6,1,4,1,0x2f9e5b,TEXT("发行邮票")},
 {TEXT("电视台"),1200,16,3,9,1,0x7a4fb0,TEXT("舆论引导，影响支持率"),1,1,OnLand,1},
 {TEXT("体育场"),5200,48,4,24,1,0x55a868,TEXT("国家队主场"),3,3},
 {TEXT("博物馆"),900,10,2,8,1,0xb98a5a,TEXT("景点"),1,1,OnLand,1},
 {TEXT("会堂"),480,6,0,5,1,0xc7905a,TEXT("市政议事，长老好感 +")},
 {TEXT("政府大楼"),4600,40,6,20,1,0xf0ece0,TEXT("法令名额 +1"),2,2,OnLand,1},
 {TEXT("央行"),1600,18,3,10,1,0xc9a54a,TEXT("解锁货币与汇率政策"),1,1,OnLand,2},
 {TEXT("使馆"),700,8,0,6,1,0xdfe4ea,TEXT("外交关系 +")},
 {TEXT("巡逻站"),980,14,3,8,1,0x4a5f78,TEXT("查缉越境渔船"),1,1,OnShore,1},
 {TEXT("货运港"),3600,36,6,18,0,0x3f6f9f,TEXT("外贸装卸 +160"),3,2,OnQuay},
 {TEXT("邮轮码头"),2800,24,2,14,0,0x2fa7b8,TEXT("接待国际邮轮"),1,3,OnQuay},
 {TEXT("机场"),12000,120,10,36,0,0x8fa3b0,TEXT("开通国际航线"),10,3,OnAny,1},
 {TEXT("航管塔"),900,12,2,8,0,0xd05a3a,TEXT("征收过境飞越费"),1,1,OnLand,2},
 {TEXT("柴油电厂"),1200,14,2,9,0,0x7f7a70,TEXT("供电 +160，消耗燃油"),2,2},
 {TEXT("海水淡化厂"),1500,18,1,9,0,0x58b7d0,TEXT("供水 +120，用电 24"),2,1,OnShore,1},
 {TEXT("污水处理厂"),1300,16,2,9,0,0x6f9a7a,TEXT("环卫 +360，保护珊瑚"),2,1},
 {TEXT("海底电缆站"),1700,14,1,10,0,0x46708f,TEXT("网络 +420，收取过境费"),1,1,OnShore,2},
 {TEXT("海堤"),140,1,0,3,0,0xa8adb0,TEXT("抵御大潮侵袭"),1,1,OnShore},
 {TEXT("红树林"),60,0,0,2,0,0x4a8f5f,TEXT("减缓进水，鱼群 +"),1,1,OnWater},
 {TEXT("填海"),260,0,0,4,0,0xe0cfa0,TEXT("围海造陆，珊瑚 −"),1,1,OnWater},
 {TEXT("雕像"),480,2,0,4,4,0xb0a898,TEXT("景点")},
 {TEXT("旗杆"),60,1,0,1,0,0xe0e4e8,TEXT("装饰")},
 {TEXT("发射场"),16000,160,12,40,3,0x9098a0,TEXT("承接商业航天发射"),4,4,OnLand,2},
 {TEXT("数据中心"),4200,40,3,16,3,0x3f5a70,TEXT("创汇，用电 60"),2,2,OnLand,2}
};
const Formula Recipes[]={
 {Mill,Grain,3,-1,0,Flour,2},{Bakery,Flour,2,-1,0,Bread,4},{Coop,Grain,1,-1,0,Egg,4},
 {Ranch,Grain,2,-1,0,Milk,4},{Creamery,Milk,3,-1,0,Cheese,2},{JuiceBar,Berry,4,-1,0,Juice,3},
 {Loom,Cotton,3,-1,0,Cloth,2},{Workshop,Timber,4,-1,0,Chair,1},{Kitchen,Fish,2,Carrot,1,Stew,2},
 {Cannery,Crab,1,Tomato,2,Preserve,2},{Cafe,Bread,2,Cheese,1,Sandwich,2},{Bakery,Pumpkin,1,Flour,1,Pie,2},
 {SugarMill,Cane,4,-1,0,Sugar,2},{OilMill,Coconuts,4,-1,0,CoconutOil,2},{FishCannery,Fish,4,SteelSheet,1,CannedFish,5},{CementWorks,Fuel,2,-1,0,Cement,4},
 {Kitchen,Melon,1,-1,0,Juice,2},{Kitchen,Grain,2,-1,0,Flour,1},{Kitchen,Flour,2,-1,0,Bread,3}
};
const int RecipeCount=UE_ARRAY_COUNT(Recipes);
const Story Chapters[]={
 {TEXT("立国"),TEXT("先把住房和水电拉通，人心就稳了。"),200},
 {TEXT("创汇"),TEXT("燃油和药品都得花美元，早点把出口做起来。"),300},
 {TEXT("迎客"),TEXT("把码头和客房收拾好，游客来了国库就活了。"),400},
 {TEXT("民生"),TEXT("学校、诊所、警察局，一个国家该有的都得补齐。"),600},
 {TEXT("过境"),TEXT("家门口就是国际航道，过路费不收白不收。"),900},
 {TEXT("通航"),TEXT("修起国际机场，咱们才算真正连上世界。"),1500},
 {TEXT("大选"),TEXT("大选快到了，答应选民的事可别忘了兑现。"),1800},
 {TEXT("群岛"),TEXT("三座岛各有所长，把航线和产业都盘活。"),2600},
 {TEXT("强国"),TEXT("排行榜前头就剩那几个老牌富国了，加把劲。"),4000},
 {TEXT("登顶"),TEXT("前面只剩金沙国了。听说老乔最近天天看咱们报纸。"),8000}
};
const int StoryCount=UE_ARRAY_COUNT(Chapters);
const TCHAR* Names[]={TEXT("李桂香"),TEXT("陈水生"),TEXT("吴敏"),TEXT("周师傅"),TEXT("毛毛"),TEXT("林大鹏"),TEXT("陈小虎"),TEXT("钟建国"),TEXT("叶丽"),TEXT("白晓东"),TEXT("何军"),TEXT("方阿姨"),TEXT("朱强"),TEXT("马丽娟"),TEXT("唐磊"),TEXT("老陆"),TEXT("谢婷"),TEXT("汪斌"),TEXT("梁静"),TEXT("潘伟"),TEXT("卢芳"),TEXT("小秦"),TEXT("沈涛"),TEXT("林珊珊"),TEXT("严浩"),TEXT("余秀英"),TEXT("辛大爷"),TEXT("邱桐"),TEXT("黄小兵"),TEXT("肖红"),TEXT("高健"),TEXT("程亮")};
const TCHAR* Isle[Islands]={TEXT("潮汐岛"),TEXT("橘子岛"),TEXT("螃蟹岛")};
const TCHAR* IslandIntro[Islands]={TEXT("主岛"),TEXT("作物产量高"),TEXT("盛产螃蟹和珍珠")};
const TCHAR* Styles[]={TEXT("白墙"),TEXT("彩墙"),TEXT("水泥"),TEXT("原木"),TEXT("红砖")};
const TCHAR* Sky[]={TEXT("晴"),TEXT("多云"),TEXT("下雨"),TEXT("高温"),TEXT("大风")};
const TCHAR* Season[]={TEXT("旱季"),TEXT("旱季"),TEXT("雨季"),TEXT("雨季")};
const TCHAR* Jobs[]={TEXT("在家"),TEXT("路上"),TEXT("工作中"),TEXT("购物"),TEXT("散步"),TEXT("就诊"),TEXT("施工"),TEXT("上学"),TEXT("退休"),TEXT("看店"),TEXT("拍照"),TEXT("休息")};
const TCHAR* Accounts[]={TEXT("国民消费"),TEXT("房租"),TEXT("旅游"),TEXT("出口"),TEXT("奖金"),TEXT("借款"),TEXT("进货"),TEXT("工资"),TEXT("维护费"),TEXT("利息"),TEXT("建造"),TEXT("运费"),TEXT("还款"),TEXT("其他"),TEXT("特许费"),TEXT("网店"),TEXT("税收"),TEXT("公共支出"),TEXT("过境"),TEXT("援助"),TEXT("兑换"),TEXT("农渔收购")};
const TCHAR* Zones[]={TEXT("取消分区"),TEXT("住宅区"),TEXT("农业区"),TEXT("商业区"),TEXT("旅游区")};
const TCHAR* Traits[]={TEXT("手巧"),TEXT("园艺"),TEXT("外向"),TEXT("热闹"),TEXT("顾家"),TEXT("精明")};
const TCHAR* ResidentLines[]={
 TEXT("吃了没？"),TEXT("你家那块地该浇了，我路过看见的。"),TEXT("昨晚谁家车一直响，响了一宿。"),
 TEXT("我刚想跟您说个事……算了，想起来再说。"),TEXT("水生又说他钓过一米二的鱼，您信吗？"),TEXT("今天这天，晒被子正好。"),
 TEXT("总统，您走路怎么没声音，吓我一跳。"),TEXT("我就下楼取个快递，聊到现在。"),TEXT("方阿姨说膝盖疼，我把衣服收了。"),
 TEXT("毛毛又烤糊了，整条街都闻得见。"),TEXT("您别看我闲着，我这是在替国家操心。"),TEXT("帮我看看，这张照片要不要加滤镜？")};
const int GrowHours[6]={6,4,10,12,16,18};
const int Yields[6]={4,3,4,4,3,3};
const int FavoredSeason[6]={0,3,1,1,2,1};
const FIntPoint Cardinal[4]={{1,0},{0,1},{-1,0},{0,-1}};

static double BareCoast(int I,FVector2D P)
{
    const double x=(P.X-(I==0 ? 8.0 : 5.0))/(I==0?15.5:11.8);
    const double y=(P.Y+(I==1?1.5:0.))/(I==2?14.5:18.5);
    const double a=FMath::Atan2(y,x);
    return (1.0-FMath::Sqrt(x*x+y*y)+.047*FMath::Sin(a*5.+I)+.026*FMath::Sin(8.*a-1.2)+.014*FMath::Sin(13.*a+I))*15.;
}
// ---- ground works. Kept as fields on a fine grid, so that asking for a height stays cheap.
namespace
{
struct FEarthField
{
    static constexpr int Fine=8,Side=64*Fine+1;
    TArray<FEarthwork> Works;uint32 Stamp=1;
    TArray<float> Fill,Weight,High,Deck; // empty: nothing of the kind
    static double Read(const TArray<float>& F,FVector2D P)
    {
        const double X=FMath::Clamp((P.X+32.)*Fine,0.,Side-1.001),Y=FMath::Clamp((P.Y+32.)*Fine,0.,Side-1.001);
        const int I=int(X),J=int(Y);const double U=X-I,W=Y-J;
        return FMath::Lerp(FMath::Lerp(double(F[I*Side+J]),double(F[(I+1)*Side+J]),U),FMath::Lerp(double(F[I*Side+J+1]),double(F[(I+1)*Side+J+1]),U),W);
    }
    static FVector2D Spot(int I,int J){return FVector2D(double(I)/Fine-32.,double(J)/Fine-32.);}
    static double Away(const FEarthwork& Q,FVector2D P){return FVector2D(FMath::Max3(0.,Q.Lo.X-P.X,P.X-Q.Hi.X),FMath::Max3(0.,Q.Lo.Y-P.Y,P.Y-Q.Hi.Y)).Size();}
    template<class FDo> static void Around(const FEarthwork& Q,double Reach,FDo&& Do)
    {
        const int I0=FMath::Max(0,int((Q.Lo.X-Reach+32)*Fine)),I1=FMath::Min(Side-1,int((Q.Hi.X+Reach+32)*Fine)+1),J0=FMath::Max(0,int((Q.Lo.Y-Reach+32)*Fine)),J1=FMath::Min(Side-1,int((Q.Hi.Y+Reach+32)*Fine)+1);
        for(int I=I0;I<=I1;++I)for(int J=J0;J<=J1;++J){const FVector2D P=Spot(I,J);const double D=Away(Q,P);if(D<=Reach)Do(I*Side+J,P,D);}
    }
    // Distances to the nearest cell of a mask, in cells, by two sweeps.
    static void Sweep(TArray<float>& D)
    {
        constexpr float A=1.f/Fine,B=1.4142f/Fine;
        auto Pull=[&](int I,int J,int X,int Y,float Cost){if(X>=0&&Y>=0&&X<Side&&Y<Side)D[I*Side+J]=FMath::Min(D[I*Side+J],D[X*Side+Y]+Cost);};
        for(int I=0;I<Side;++I)for(int J=0;J<Side;++J){Pull(I,J,I-1,J,A);Pull(I,J,I,J-1,A);Pull(I,J,I-1,J-1,B);Pull(I,J,I-1,J+1,B);}
        for(int I=Side-1;I>=0;--I)for(int J=Side-1;J>=0;--J){Pull(I,J,I+1,J,A);Pull(I,J,I,J+1,A);Pull(I,J,I+1,J+1,B);Pull(I,J,I+1,J-1,B);}
    }
    void Lay(int Island)
    {
        Fill.Reset();Weight.Reset();High.Reset();Deck.Reset();constexpr int Size=Side*Side;
        for(const auto& Q:Works)if(Q.What==EWork::Fill)
        {
            if(Fill.IsEmpty())Fill.Init(99.f,Size);
            Around(Q,3.,[&](int Id,FVector2D,double D){Fill[Id]=FMath::Min(Fill[Id],float(D));});
        }
        if(Fill.Num())
        {
            // New land and the old shore next to it make one body with one soft edge.
            TArray<float> In,Out;In.Init(9.f,Size);Out.Init(9.f,Size);
            for(int I=0;I<Side;++I)for(int J=0;J<Side;++J){const int Id=I*Side+J;const bool Land=Fill[Id]<=0.f||(Fill[Id]<3.f&&BareCoast(Island,Spot(I,J))>1.25);(Land?Out:In)[Id]=0.f;}
            Sweep(In);Sweep(Out);
            for(int Id=0;Id<Size;++Id)
            {
                const double Near=Fill[Id];if(Near>=3.){Fill[Id]=-99.f;continue;}
                Fill[Id]=float((Out[Id]<=0?1.34+FMath::Min(1.6,In[Id]*1.3):1.34-Out[Id]*2.4)-4.*FMath::Max(0.,Near-.9));
            }
        }
        for(const auto& Q:Works)if(Q.What==EWork::Level)
        {
            if(Weight.IsEmpty()){Weight.Init(0.f,Size);High.Init(0.f,Size);Deck.Init(0.f,Size);}   // Deck lends its room for the sum of weights
            Around(Q,1.1,[&](int Id,FVector2D,double D){const double W=1.-FMath::SmoothStep(.10,1.05,D);if(W<=0)return;Weight[Id]=FMath::Max(Weight[Id],float(W));High[Id]+=float(W*W*Q.High);Deck[Id]+=float(W*W);});
        }
        if(Weight.Num())for(int Id=0;Id<Size;++Id)if(Deck[Id]>0)High[Id]/=Deck[Id];
        Deck.Reset();
        for(const auto& Q:Works)if(Q.What==EWork::Deck)
        {
            if(Deck.IsEmpty())Deck.Init(-1.e5f,Size);
            Around(Q,.07,[&](int Id,FVector2D,double){Deck[Id]=FMath::Max(Deck[Id],float(Q.High));});
        }
    }
} EarthFields[Islands];
}
void ShapeLand(int Island,TArray<FEarthwork> Works)
{
    if(Island<0||Island>=Islands)return;
    auto& Q=EarthFields[Island];bool Same=Q.Works.Num()==Works.Num();
    for(int I=0;Same&&I<Works.Num();++I){const auto& A=Q.Works[I];const auto& B=Works[I];Same=A.What==B.What&&A.Lo.Equals(B.Lo,1.e-6)&&A.Hi.Equals(B.Hi,1.e-6)&&FMath::IsNearlyEqual(A.High,B.High,.01);}
    if(Same)return;
    Q.Works=MoveTemp(Works);Q.Lay(Island);++Q.Stamp;
}
uint32 LandStamp(int Island){return Island>=0&&Island<Islands?EarthFields[Island].Stamp:0;}
double Coast(int I,FVector2D P)
{
    const double D=BareCoast(I,P);if(I<0||I>=Islands||EarthFields[I].Fill.IsEmpty())return D;
    // Old shore and new land grow together with a round cove, not with a crack
    constexpr double Soft=3.;const double E=FEarthField::Read(EarthFields[I].Fill,P),H=FMath::Max(0.,1.-FMath::Abs(D-E)/Soft);return FMath::Max(D,E)+H*H*Soft*.25;
}
double Ground(int I,FVector2D P)
{
    const double d=Coast(I,P);double Z;
    if(d<0)Z=FMath::Max(-160.,d*68.);
    else
    {
        const double v=FMath::SmoothStep(0.,2.15,d)*64.+FMath::Min(15.,d*14.),h=FMath::SmoothStep(10.,19.,P.X);
        Z=v+h*FMath::SmoothStep(1.,4.,d)*(100.+90.*FMath::Sin(P.Y*0.34+I))+FMath::SmoothStep(1.5,5.,d)*FMath::Sin(P.Y*.57)*4.;
    }
    if(I<0||I>=Islands||EarthFields[I].Weight.IsEmpty())return Z;
    const double W=FEarthField::Read(EarthFields[I].Weight,P)*FMath::SmoothStep(.05,.9,d);
    return W>0?FMath::Lerp(Z,FEarthField::Read(EarthFields[I].High,P),W):Z;
}
double WalkHeight(int I,FVector2D P)
{
    const double Z=Ground(I,P);if(I<0||I>=Islands||EarthFields[I].Deck.IsEmpty())return Z;
    return FMath::Max(Z,FEarthField::Read(EarthFields[I].Deck,P));
}
// ---- lots of more than one cell
FIntPoint QuarterTurn(FIntPoint P,int Turn){switch(Turn&3){case 0:return P;case 1:return {-P.Y,P.X};case 2:return {-P.X,-P.Y};default:return {P.Y,-P.X};}}
void CellsOf(int K,FIntPoint At,int Turn,FCells& Out)
{
    Out.Reset();const int W=K>=0&&K<CountKinds?Plans[K].Wide:1,D=K>=0&&K<CountKinds?Plans[K].Deep:1;
    for(int X=0;X<D;++X)for(int Y=0;Y<W;++Y)Out.Add(At+QuarterTurn({X,Y-(W-1)/2},Turn));
}
FVector2D MiddleOf(int K,FIntPoint At,int Turn)
{
    if(!Large(K))return Pt(At);
    const int W=Plans[K].Wide,D=Plans[K].Deep;return (Pt(At+QuarterTurn({0,-(W-1)/2},Turn))+Pt(At+QuarterTurn({D-1,W/2},Turn)))*.5;
}
FVector2D HalfOf(int K){return K>=0&&K<CountKinds?FVector2D(Plans[K].Deep,Plans[K].Wide)*.5:FVector2D(.5,.5);}
bool Covering(const FTIPlace& B,FIntPoint P)
{
    if(B.Cell==P)return true;
    if(!Large(B.Kind))return false;
    const FIntPoint D=QuarterTurn(P-B.Cell,4-(B.Turn&3));const auto& Q=Plans[B.Kind];
    return D.X>=0&&D.X<Q.Deep&&D.Y>=-((Q.Wide-1)/2)&&D.Y<=Q.Wide/2;
}
FTransform LotRoot(int Island,const FTIPlace& B)
{
    const FVector2D M=MiddleOf(B);const int Site=B.Kind>=0&&B.Kind<CountKinds?Plans[B.Kind].Site:int(OnLand);
    const bool Over=Site==OnWater||Site==OnQuay||(B.Kind==Pier&&Coast(Island,M)<.6);
    return FTransform(FRotator(0,B.Turn*90.,0),FVector(M.X*Unit,M.Y*Unit,Over?DeckZ:Ground(Island,M)+2.));
}
FVector WorldAt(int I,FVector2D P,double H){return {P.X*Unit,P.Y*Unit,Ground(I,P)+H};}
FString DateText(int Days)
{
    return FString::Printf(TEXT("第 %d 年  %s %02d 日"),(Days-1)/(4*SeasonDays)+1,Season[(Days-1)/SeasonDays%4],(Days-1)%(SeasonDays*2)+1);
}
FString Cash(int Money)
{
    FString S=FString::FromInt(FMath::Abs(Money));
    for(int i=S.Len()-3;i>0;i-=3) S.InsertAt(i,TEXT(","));
    return Money<0?TEXT("-")+S:S;
}
FString Yuan(int Money){return Cash(Money*10)+TEXT(" 元");}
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
int FTIPlace::Capacity() const {return Ready()?(Kind==Home?3:Kind==Apt?8:Kind==HighRise?40:Kind==Social?10:Kind==Villa?2:Kind==Inn?6:Kind==Camp?6:Kind==Hotel?20:Kind==Overwater?4:0)*Level:0;}
int FTIPlace::JobSlots() const {return Ready()?FMath::Min(TargetJobs,Plans[Kind].Jobs+(Plans[Kind].Jobs?Level-1:0)):0;}
int FTIPlace::CostPerDay() const{return Ready()&&!Owner? Plans[Kind].Upkeep*Level:0;}
bool FTIPlace::Ripe() const{return Crop>=0 && Crop<6 && Growth>=GrowHours[Crop]*2;}
FTIPlace* FTILand::At(FIntPoint P){return Places.FindByPredicate([P](const auto& B){return Covering(B,P);});}
const FTIPlace* FTILand::At(FIntPoint P)const{return Places.FindByPredicate([P](const auto& B){return Covering(B,P);});}
FTIPlace* FTILand::ById(int N){return Places.FindByPredicate([N](const auto& B){return B.Id==N;});}
const FTIPlace* FTILand::ById(int N)const{return Places.FindByPredicate([N](const auto& B){return B.Id==N;});}
FTIPerson* FTILand::Person(int N){return People.FindByPredicate([N](const auto& R){return R.Id==N;});}
const FTIPerson* FTILand::Person(int N)const{return People.FindByPredicate([N](const auto& R){return R.Id==N;});}
FTINode* FTILand::Node(FIntPoint P){return Nodes.FindByPredicate([P](const auto& N){return N.Cell==P;});}
const FTINode* FTILand::Node(FIntPoint P)const{return Nodes.FindByPredicate([P](const auto& N){return N.Cell==P;});}
int FTILand::Built(int K)const {int N=0;for(auto& B:Places) if(B.Ready()&&B.Kind==K) ++N;return N;}
int FTILand::Total(int K)const {int N=0;for(auto& B:Places) if(B.Ready()&&B.Kind==K) N+=B.Level;return N;}
int FTILand::Housing()const {int N=0;for(const auto& B:Places)if(IsHome(B.Kind))N+=B.Capacity();return N;}
int FTILand::Jobs()const {int N=0; for(auto& B:Places) N+=B.JobSlots(); return N;}
int FTILand::Happy()const {int N=0; for(auto& R:People) N+=R.Mood; return People.Num()?N/People.Num():50;}
int FTILand::StockTotal()const {int N=0; for(auto n:Stocks) N+=n; return N;}
int FTILand::PileCap()const{return 90+Total(Warehouse)*30+Total(BoxYard)*120+Total(CargoPort)*60;}
int FTILand::StockCap()const{return 200+Total(Warehouse)*StoreRoom+Total(BoxYard)*600+Total(CargoPort)*300+ProjectStorageBonus;}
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
    for(const auto& Building:Places)if(IsHome(Building.Kind)&&Building.Ready()&&!Tide::OwnHome(*this,Building))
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
    for(int Category:{Sales,Lease,Guests,Export,Online,Costs,Payroll,Upkeep,Interest,Freight,Events,Royalty,Taxes,PublicSpend,Transit,Aid,Grants,Purchases})
        if(Flow.IsValidIndex(Category))N+=Flow[Category];
    return static_cast<int>(FMath::Clamp<int64>(N,MIN_int32,MAX_int32));
}
int FTISession::Population()const {int N=0;for(auto& L:Lands)if(L.Owned)N+=L.People.Num();return N;}
int FTISession::Owned()const {int N=0;for(auto& L:Lands)if(L.Owned)++N;return N;}
int FTISession::BagSize()const{int N=0;for(int i=0;i<Pack.Num();i++)if(Storable(i)||(i>=0&&i<GrainSeed))N+=Pack[i];return N;}


