#include "HarborHUD.h"
using namespace Harbor;
void AHarborHUD::SystemScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;
    double X,Y;
    if(P.Page==EPage::StoryReward)
    {
        const auto* Resident=G.Here().Person(P.Focus);
        const auto* Story=Resident&&Resident->StoryStage>0?Tide::PersonalStoryDefinition((Resident->StoryArc+1)*100+Resident->StoryStage):nullptr;
        Frame(X,Y,960,625,TEXT("心事有了回音"),Mail,Tide::DateText(S.Day),false);
        Round(X+34,Y+116,219,390,20,Deep);
        Dot(X+144,Y+221,82,0x3e7972);
        if(Resident)Face(Tide::PortraitIndex(*Resident),X+144,Y+222,174);
        Txt(Resident?Resident->Name:TEXT("岛上的邻居"),X+144,Y+341,27,Wheat,1,185,1,true);
        Txt(TEXT("又多了一段共同的回忆"),X+144,Y+386,17,Paper,1,193);
        Txt(Resident?Ratio(Resident->StoryStage,3)+TEXT(" 段心事已完成"):FString(),X+144,Y+457,18,Mint,1,190);
        Txt(Story?Story->Title:TEXT("谢谢你，愿意听我说"),X+286,Y+143,29,Sea,0,605,1,true);
        Rect(X+285,Y+179,639,1.4,Rule);
        Lines(Story?FString(Story->Thanks):FString(TEXT("平常的一天，也有值得记住的小事。")),X+286,Y+220,22,612,Ink,1.65,6);
        Round(X+285,Y+420,640,85,17,Soft);
        if(Story)
        {
            Good(Story->RewardItem,X+328,Y+462,57);
            Txt(FString(Tide::Goods[Story->RewardItem].Label)+TEXT(" ×")+N(Story->RewardQuantity),X+370,Y+447,22,Ink,0,252,1,true);
            Txt(TEXT("已放进随身背包"),X+370,Y+479,16,Muted,0,252);
            Txt(Money(Story->Cash)+TEXT("   ·   声望 +1"),X+899,Y+462,22,Amber,2,268,1,true);
        }
        Txt(TEXT("每天的问候与送礼，照常继续。"),X+35,Y+559,18,Muted,0,510);
        Button(X+627,Y+538,298,55,TEXT("再聊一会儿"),TEXT("Back"),0,0,Primary,Friends);
        return;
    }
    if(P.Page==EPage::Pause)
    {
        Frame(X,Y,508,592,TEXT("靠岸休息"),Helm);
        Txt(FString(Tide::Isle[S.Local])+TEXT("    ")+Tide::DateText(S.Day)+TEXT("    ")+G.TimeText(),X+254,Y+130,19,Muted,1,435);
        Button(X+52,Y+166,404,56,TEXT("回到岛上"),TEXT("Back"),0,0,Primary,Boat);
        PageButton(X+52,Y+238,404,52,TEXT("保存与读取"),EPage::Saves,Book);
        PageButton(X+52,Y+304,404,52,TEXT("游玩指南"),EPage::Help,Foldout);
        PageButton(X+52,Y+370,404,52,TEXT("偏好设置"),EPage::Settings,Gear);
        Button(X+52,Y+436,404,52,TEXT("保存并回到标题"),TEXT("Confirm"),6,0,OnLight,Cottage);
        Button(X+52,Y+508,404,48,TEXT("保存并退出"),TEXT("Confirm"),5,0,Quiet);
        return;
    }
    if(P.Page==EPage::Confirm)
    {
        const TCHAR* Titles[]={TEXT("新岛屿"),TEXT("覆盖存档"),TEXT("读取存档"),TEXT("回收建筑"),TEXT("结束今天"),TEXT("退出游戏"),TEXT("回到标题"),TEXT("乘船出发"),TEXT("重新开岛"),TEXT("删除航线")};
        Frame(X,Y,595,352,Titles[FMath::Clamp(P.Confirm,0,9)],P.Confirm==4?Lantern:Helm,TEXT(""),false);
        auto* B=G.Here().ById(P.Focus);
        FString Info;
        switch(P.Confirm)
        {
        case 1:Info=TEXT("确认将当前岛屿写入这个位置？原存档会保留一份备份。");break;
        case 2:Info=TEXT("读取后，尚未保存的进度会丢失。确定继续吗？");break;
        case 3:Info=B?FString::Printf(TEXT("回收%s可收回 %d 元。已入住的房屋、私人产业和村产不能回收。"),Tide::Plans[B->Kind].Label,G.Refund(*B)):TEXT("这块地已经空了。");break;
        case 4:Info=TEXT("让工班和居民忙完今天的事，结算收入与开销。明早体力会全部恢复。");break;
        case 5:case 6:Info=P.IsPlaying?TEXT("当前进度会写入自动存档。下次可以从码头继续这段生活。"):TEXT("要离开潮汐岛吗？");break;
        case 7:Info=FString::Printf(TEXT("花费 %d 元开通到%s的航线。岛上有独立的库存与居民，两岛的收支将合并结算。"),G.Permit(P.Choice),Tide::Isle[P.Choice]);break;
        case 8:Info=TEXT("本轮经营将结束，未另存的进度可能被覆盖。确定重新选择开局吗？");break;
        case 9:Info=TEXT("以后不再自动发船，已经离港的货物会继续运输。");break;
        default:Info=TEXT("选择另一种起步方式，开启新的海岛生活。");break;
        }
        Lines(Info,X+46,Y+139,22,502,Ink,1.56,3);
        Button(X+43,Y+256,234,55,TEXT("取消"),TEXT("Back"),0,0,Neutral);
        Button(X+316,Y+256,234,55,TEXT("确认"),TEXT("Yes"),0,0,P.Confirm==3||P.Confirm==8?Danger:Primary);
        return;
    }
    if(P.Page==EPage::Saves)
    {
        Frame(X,Y,870,608,TEXT("岛屿档案"),Book,P.IsPlaying?TEXT("每个位置各保留一份上次的进度"):TEXT("选择一份航海日记"));
        const TCHAR* Label[]={TEXT("手记  A"),TEXT("手记  B"),TEXT("手记  C"),TEXT("自动存档"),TEXT("快速存档")};
        for(int i=0;i<5;i++)
        {
            double U=Y+114+86*i;
            bool Has=P.SaveLabels.IsValidIndex(i)&&!P.SaveLabels[i].IsEmpty();
            Round(X+33,U,804,73,16,Has?Fresh:Soft);
            Icon(i==3?Lantern:i==4?Helm:Mail,X+73,U+37,41);
            Txt(Label[i],X+112,U+37,21,Ink,0,128,1,true);
            Txt(Has?P.SaveLabels[i]:FString(TEXT("尚无记录")),X+233,U+37,18,Muted,0,318);
            if(P.IsPlaying&&i<3)Button(X+578,U+16,105,41,TEXT("写入"),TEXT("SaveAs"),i,0,OnLight);
            Button(X+695,U+16,118,41,TEXT("读取"),TEXT("Read"),i,0,Primary,-1,Has);
        }
        Txt(TEXT("F5 快速保存     F9 快速读取     每日清晨自动保存"),X+435,Y+566,18,Muted,1);
        return;
    }
    if(P.Page==EPage::Settings)
    {
        Frame(X,Y,815,651,TEXT("偏好设置"),Gear,TEXT("调整后自动保存"));
        const TCHAR* Labels[]={TEXT("背景音乐"),TEXT("环境音与音效"),TEXT("画面品质"),TEXT("界面大小"),TEXT("每小时用时"),TEXT("显示岛民姓名"),TEXT("显示新手提示"),TEXT("减少动态效果")};
        const TCHAR* Names[]={TEXT("省电"),TEXT("轻盈"),TEXT("精致"),TEXT("细腻")};
        const FString Values[]={N(P.Music)+TEXT("%"),N(P.Volume)+TEXT("%"),Names[P.Quality],N(P.HudScale)+TEXT("%"),N(P.Duration)+TEXT(" 秒"),P.Labels?TEXT("开"):TEXT("关"),P.ShowGuide?TEXT("开"):TEXT("关"),P.Subtle?TEXT("开"):TEXT("关")};
        for(int i=0;i<8;i++)
        {
            double Y0=Y+108+60*i;
            if(i%2==0)Round(X+32,Y0,751,54,14,Soft,.7);
            Txt(Labels[i],X+57,Y0+27,21,Ink,0,298,1,true);
            Stepper(X+461,Y0+9,300,Values[i],TEXT("Pref"),i,i<2?10:i==3||i==4?5:1);
        }
        Txt(TEXT("单日约 ")+N(P.Duration*16/60)+TEXT(" 分钟。进入经营面板时，岛上时间会暂停。"),X+406,Y+610,17,Muted,1);
        return;
    }
    if(P.Page==EPage::Help)
    {
        Frame(X,Y,989,654,TEXT("海岛生活指南"),Book,TEXT("随时按 H 再看一次"));
        Tabs(X+36,Y+108,917,{TEXT("初来乍到"),TEXT("日常操作"),TEXT("建造与经营"),TEXT("群岛与居民")});
        struct Note {int I;const TCHAR* Heading;const TCHAR* Detail;};
        const Note Guide[]={
            {Grain,TEXT("收下第一把麦穗"),TEXT("点击金黄色的麦田，岛主会走过去收割。再点一次播种，再点一次浇水。Q / R 切换种子。")},
            {Friends,TEXT("认识一位邻居"),TEXT("点击在街上散步的居民，或按 L 选择「前往」。先聊一次天，再打开手记领取建设金。")},
            {Mail,TEXT("试试商会订单"),TEXT("按 O 查看今天的货单。订单优先从背包取货，缺少的部分会从本岛仓库补齐。")},
            {Hammer,TEXT("铺两格石板路"),TEXT("按 B 选路，点击空地委托施工。退出规划，按 T 推进一小时，观察工班完工和目标进度。")},
            {Helm,TEXT("走动与视角"),TEXT("W A S D 移动，Shift 快跑。左键前往并互动，右键只走路。滚轮缩放，左右方向键旋转，Home 复位。")},
            {Fish,TEXT("赶海与钓鱼"),TEXT("按 F 自动前往钓点。在浮标划过绿色区时点鼠标或按 E 收竿。退潮时靠近潮池，能找到贝壳与螃蟹。")},
            {Pot,TEXT("体力与手作"),TEXT("I 打开背包，点熟食可补体力。G 查看配方。随身物品与岛仓分开存放，工坊只消耗岛仓库存。")},
            {Lantern,TEXT("时间与存档"),TEXT("空格暂停，1 / 2 / 3 切换速度，T 快进一小时，N 休息到明天。F5 / F9 快速存取。F2 取景，F12 拍照。")},
            {Tools,TEXT("把图纸交给工班"),TEXT("规划中用 WASD 平移视角，Z / C 旋转，V 切换风格，按住左键铺路或划区，右键退出。")},
            {Crate,TEXT("把原料送到工坊"),TEXT("农场 9 点发麦子，磨坊 12 点磨粉，面包房 15 点烘焙。货车实际到达后才能使用货物。")},
            {Purse,TEXT("账上留点周转金"),TEXT("K 查看收支与政策。日结要发工资、交维护费和利息。连续赤字会停业，每局可申请一次债务重组。")},
            {Cottage,TEXT("让邻居自主投资"),TEXT("在路边划定用途，有存款的居民可自费创业。住宅旁多种花，把工坊和回收站放得远些。")},
            {Boat,TEXT("远航与分工"),TEXT("在主岛岸边建造渡轮站后按 Y，开通青柑屿与白礁岛。单程 30 分钟，外岛会继续经营并合并日结。")},
            {Basket,TEXT("预约每日货轮"),TEXT("将商品存入起运岛仓。9 点自动发船，仓库可设置保留量。没有灯塔时，大风会使航运暂停。")},
            {Sun,TEXT("水、电与环境"),TEXT("夏天游客增加，注意水井供水与回收能力。按 K 查资源余量。风暴来临前，考虑加固房屋。")},
            {Book,TEXT("写下几代人的生活"),TEXT("每季 14 天。岛民会求职、买房、组成家庭、退休。按 J 查年鉴与勋章，完成八章后还能继续建设。")}
        };
        for(int i=0;i<4;i++)
        {
            const auto& Entry=Guide[4*FMath::Clamp(P.Tab,0,3)+i];
            double U=Y+179+i*114;
            Dot(X+82,U+39,36,Soft);Icon(Entry.I,X+82,U+39,54);
            Txt(Entry.Heading,X+143,U+7,22,Ink,0,710,1,true);
            Lines(Entry.Detail,X+143,U+43,18.8,760,Muted,1.5,2);
            if(i<3)Rect(X+132,U+92,795,1,Rule);
        }
        return;
    }
    if(P.Page==EPage::Closing)
    {
        Frame(X,Y,895,612,TEXT("昨日账簿"),Lantern,Tide::DateText(S.Day-1),false);
        if(S.History.IsEmpty()){Button(X+311,Y+490,270,51,TEXT("开始新一天"),TEXT("Back"));return;}
        auto& D=S.History[0];
        Round(X+36,Y+108,823,112,19,Dark);
        const TCHAR* Titles[]={TEXT("开盘余额"),TEXT("昨日净变化"),TEXT("结余")};
        int Items[]={D.Open,D.Net(),D.Close};
        for(int i=0;i<3;i++)
        {
            Txt(Titles[i],X+173+i*274,Y+141,17,Mint,1);
            Txt(i==1?Sign(Items[i]):N(Items[i]),X+173+i*274,Y+183,30,Items[i]<0?0xffac88:Wheat,1,245,1,true);
        }
        for(int i=0;i<Tide::CountLedger;i++)
        {
            int Index=i<6?i:i==6?Tide::Events:i-1;
            double L=X+(i<7?52:476),U=Y+254+i%7*34;
            Txt(Tide::Accounts[Index],L,U,18,Muted);
            Txt(Sign(D.Flow[Index]),L+360,U,18,D.Flow[Index]<0?Red:Ink,2,201,1,true);
        }
        Rect(X+440,Y+246,1,215,Rule);
        Txt(FString::Printf(TEXT("昨日接待 %d 人次，今日%s。%s"),D.Tourists,Tide::Sky[S.Weather],S.Negative?TEXT("资金已出现赤字，请尽快处理。"):TEXT("岛屿进度已自动记录。")),X+50,Y+498,18,S.Negative?Red:Muted);
        Button(X+591,Y+536,264,50,S.Event>=0?TEXT("阅读社区提案"):TEXT("开始新的一天"),TEXT("Back"),0,0,Primary,Sun);
        Txt(TEXT("清晨 06:00    ")+Tide::DateText(S.Day),X+52,Y+559,19,Sea,0,499,1,true);
        return;
    }
    if(P.Page==EPage::Failure||P.Page==EPage::Ending)
    {
        bool GoodEnd=P.Page==EPage::Ending;
        Frame(X,Y,760,517,GoodEnd?TEXT("灯塔之夜"):TEXT("岛屿停业听证会"),GoodEnd?Lighthouse:Purse,FString(),false);
        Lines(GoodEnd?TEXT("傍晚，最后一船面包也到了白礁岛。小满说她终于能腾出一天来，和你一起去看对岸的灯火。"):TEXT("现金流已经无法维持运营。你可以尝试从岛仓出售商品、申请周转贷款、重组债务，或读回此前的存档。"),X+51,Y+145,22,654,Ink,1.56,3);
        Round(X+47,Y+262,666,74,14,Soft);
        Txt(FString::Printf(TEXT("第 %d 天    ·    居民 %d 人    ·    游客 %d 人次    ·    余额 %s"),S.Day,S.Population(),S.TotalVisitors,*Money(S.Wallet)),X+380,Y+297,19,Ink,1,630);
        if(GoodEnd)Button(X+208,Y+395,344,58,TEXT("继续自由建设"),TEXT("Back"),0,0,Primary,Cottage);
        else
        {
            Button(X+45,Y+359,206,50,TEXT("应急贷款"),TEXT("Bank"),0,0,Primary,Purse,S.Debt<G.Limit());
            Button(X+275,Y+359,206,50,TEXT("重组债务"),TEXT("Bank"),2,0,Special,Coin,!S.Restructure);
            PageButton(X+505,Y+359,206,50,TEXT("出售货物"),EPage::Shop,Basket);
            PageButton(X+45,Y+426,320,47,TEXT("读取存档"),EPage::Saves,Book);
            Button(X+390,Y+426,321,47,TEXT("重新开岛"),TEXT("Confirm"),8,0,Danger);
        }
        return;
    }
    if(P.Page==EPage::Event&&S.Event>=0)
    {
        auto& Event=Tide::EventsList[S.Event];
        Frame(X,Y,816,483,TEXT("岛民来信"),Mail,Money(S.Wallet));
        Txt(Event.Title,X+49,Y+147,31,Sea,0,712,1,true);
        Lines(Event.Letter,X+49,Y+208,22,704,Muted,1.65,3);
        Txt(TEXT("第一项需支出 ")+Money(Event.Cost),X+49,Y+334,18,Amber);
        Button(X+44,Y+371,355,61,Event.Option1,TEXT("Respond"),0,0,Primary,-1,S.Wallet>=Event.Cost);
        Button(X+418,Y+371,355,61,Event.Option2,TEXT("Respond"),1,0,Neutral);
        return;
    }
    if(P.Page==EPage::Fishing)
    {
        double V=W*.5-294,U=H-192;
        Box(V,U,588,155,25,Deep);
        Icon(Fish,V+43,U+38,44);
        Txt(TEXT("浮标进入青绿色区域时收竿"),V+81,U+39,21,Paper,0,381,1,true);
        Txt(N(FMath::Max(0,FMath::CeilToInt32(P.Deadline-P.T)))+TEXT(" 秒"),V+552,U+39,18,Wheat,2);
        Round(V+35,U+75,518,17,9,Petrol);
        Round(V+35+518*(P.TargetFish-P.FishWidth),U+75,1036*P.FishWidth,17,9,0x62c8ab);
        Round(V+35+518*(P.TargetFish-.4*P.FishWidth),U+75,414*P.FishWidth,17,9,Gold);
        double Pos=V+35+518*P.Bobber();
        Dot(Pos,U+83,13,Fresh);Dot(Pos,U+83,8,Coral);
        Txt(TEXT("E / 鼠标左键收竿    金色为最佳时机    Esc 收线"),V+294,U+123,17,Mint,1);
        return;
    }
    Frame(X,Y,560,260,TEXT("岛屿手记"),Book);
    Button(X+80,Y+144,400,49,TEXT("返回岛屿"),TEXT("Back"),0,0,Primary);
}
