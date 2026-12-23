#include "HarborHUD.h"
#include "TideIsland.h"
#include "CoastalScene.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
using namespace Harbor;

void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas)return;
    if(!Captain)Captain=Cast<AIslandCaptain>(GetOwningPawn());
    if(!Captain||Captain->Game.S.Lands.Num()!=Tide::Islands)return;
    auto& P=*Captain;
    Sc=FMath::Max(.1,FMath::Min3(Canvas->SizeX/1440.*P.HudScale*.01,Canvas->SizeY/810.*P.HudScale*.01,FMath::Min(Canvas->SizeX/1250.,Canvas->SizeY/752.)));
    W=Canvas->SizeX/Sc;H=Canvas->SizeY/Sc;
    Mx=P.MouseOK?P.Cursor.X/Sc:-100;My=P.MouseOK?P.Cursor.Y/Sc:-100;
    Hits.Reset();Tip.Empty();
    Dt=FMath::Clamp(P.T-LastT,0.,.1);LastT=P.T;
    if(DrawnPage!=P.Page||VisualTab!=P.Tab){Motion.Empty();DrawnPage=P.Page;VisualTab=P.Tab;Anim=0;}
    Anim=P.Subtle?1.:FMath::Min(1.,Anim+Dt*4.7);
    Fade=1.-FMath::Pow(1.-Anim,3.);
    Opacity=1;ShiftY=ShiftX=0;
    const bool Floating=P.Page==EPage::Plan||P.Page==EPage::Play||P.Page==EPage::Fishing||P.Page==EPage::Chat||P.Page==EPage::Person||P.Page==EPage::Project||P.Page==EPage::Title||P.Page==EPage::Postcard||P.Page==EPage::Map;
    if(!Floating)Rect(0,0,W,H,0x102e36,.57*Fade);
    if(P.Page!=EPage::Play&&P.Page!=EPage::Title)
    {
        ShiftY=(1.-Fade)*25.-FMath::Sin(PI*Anim)*3.;
        Opacity=Fade;
    }
    switch(P.Page)
    {
        case EPage::Title:TitleScreen();break;
        case EPage::NewGame:NewGameScreen();break;
        case EPage::Play:GameScreen();break;
        case EPage::Build:BuildScreen();break;
        case EPage::Plan:PlanScreen();break;
        case EPage::Shop:case EPage::Stocks:case EPage::Pantry:TradeScreen();break;
        case EPage::Workshop:WorkshopScreen();break;
        case EPage::Finance:FinanceScreen();break;
        case EPage::Journal:JournalScreen();break;
        case EPage::Project:ProjectScreen();break;
        case EPage::Map:AtlasScreen();break;
        case EPage::Citizens:case EPage::Person:case EPage::Chat:SocialScreen();break;
        case EPage::Customs:case EPage::Freight:CustomsScreen();break;
        case EPage::Postcard:if(P.Hint>0)Txt(TEXT("F12 拍照    Esc 返回"),W*.5,H-50,20,Paper,1);break;
        default:SystemScreen();break;
    }
    ShiftX=ShiftY=0;Opacity=1;
    Feedback();
}
void AHarborHUD::TitleScreen()
{
    auto& P=*Captain;
    const double Center=FMath::Clamp(W*.255,320.,W*.31),Top=H*.49;
    const double Float=P.Subtle?0:FMath::Sin(P.Ambient*1.42)*4.;
    Mask(4,0,0,W*.72,H,0x062e3b,.66);
    Mask(5,0,H*.73,W,H*.27,0x192938,.42);
    Mask(10,Center-430,Top-412,860,806,0x0d343a,.64);
    double Logo=FMath::Min(565.,W*.416);
    Blit(Cover,Center-Logo/2,Top-327+Float,Logo,Logo*830./1490,0,0,1490,830,White,1,0);
    int Which=-1;
    for(int i:{3,4,0,1,2})if(P.SaveLabels.IsValidIndex(i)&&!P.SaveLabels[i].IsEmpty()){Which=i;break;}
    auto Choice=[&](double y,const FString& Name,const TCHAR* Key,int I,int Arg,int j,bool Main)
    {
        double progress=FMath::Clamp((P.T-.15-j*.072)*3.4,0.,1.);
        double Lift=P.Subtle?0:FMath::Pow(1.-progress,3.)*25;
        double Width=308,Height=60,X=Center-Width/2;
        double A=Hover(X,y,Width,Height,Key,Arg);
        double Y=y-3*A+Lift;
        Shade(X,Y,Width,Height,29,.42);
        Round(X-1,Y+4,Width+2,Height,30,0x153d40,.96);
        Round(X,Y+3,Width,Height,30,Main?0xbc6d2e:0xcfb68b);
        Round(X,Y,Width,Height,30,Main?Gold:Paper);
        Round(X+4,Y+4,Width-8,Height-8,26,Main?0xffd673:Fresh,.76);
        Round(X+6,Y+6,Width-12,Height-12,24,White,A*.34);
        Icon(I,X+40,Y+30,43+2*A,1.,-7.*A);
        Txt(Name,Center+7,Y+30,24,Ink,1,Width-94,1,true,2);
        Stroke(X+272+A*4,Y+23,X+280+A*4,Y+30,3,Main?Amber:Muted);
        Stroke(X+280+A*4,Y+30,X+272+A*4,Y+37,3,Main?Amber:Muted);
    };
    Choice(Top+17,Which>=0?TEXT("继续旅程"):TEXT("启程上岛"),Which>=0?TEXT("Load"):TEXT("Page"),Boat,Which>=0?Which:int(EPage::NewGame),0,true);
    if(Which>=0)
    {
        Choice(Top+91,TEXT("新建岛屿"),TEXT("Page"),Shoot,int(EPage::NewGame),1,false);
        Choice(Top+165,TEXT("读取存档"),TEXT("Page"),Book,int(EPage::Saves),2,false);
    }
    else
    {
        Choice(Top+91,TEXT("游玩指南"),TEXT("Page"),Book,int(EPage::Help),1,false);
        Choice(Top+165,TEXT("偏好设置"),TEXT("Page"),Gear,int(EPage::Settings),2,false);
    }
    int j=0;
    for(int n: Which>=0?TArray<int>{0,1,2}:TArray<int>{2})
    {
        double x=Center+(Which>=0?(j++-1)*106:0);
        int Pg=n==0?int(EPage::Help):n==1?int(EPage::Settings):5;
        FName Cmd=n==2?TEXT("Confirm"):TEXT("Page");
        double HoverA=Hover(x-46,Top+246,92,39,Cmd,Pg);
        Round(x-46,Top+246,92,39,18,Deep,.54+.28*HoverA);
        Txt(n==0?TEXT("指南"):n==1?TEXT("设置"):TEXT("退出游戏"),x,Top+265,17.5,Light,1,83,1,true);
    }
    Txt(TEXT("TIDE ISLAND     /     0.6"),29,H-27,15,Fresh,0,0,.84,true,1.);
}
void AHarborHUD::NewGameScreen()
{
    auto& P=*Captain;
    double X,Y;Frame(X,Y,1240,708,TEXT("第一班渡轮"),Boat,TEXT("带上一份行李，去过海边的日子"));
    Txt(TEXT("出发前，你会带上什么？"),X+35,Y+126,24,Ink,0,820,1,true);
    const int Art[]={Shoot,Fish,Hammer};
    const TCHAR* Kits[]={TEXT("园丁的种子盒"),TEXT("渔夫的帆布包"),TEXT("木匠的工具箱")};
    const TCHAR* Info[]={TEXT("改良锄头与 6 包番茄种子"),TEXT("升级钓竿和 10 份额外鱼饵"),TEXT("扩容背包与 10 份额外木料")};
    for(int I=0;I<3;I++)
    {
        double L=X+34+I*280.,A=Hover(L,Y+158,266,166,TEXT("Heritage"),I),U=Y+158-A*3;
        bool Sel=I==P.Heritage;
        Round(L,U,266,166,19,Sel?Sea:Rule);
        Round(L+2,U+2,262,162,17,Sel?0xe1efd2:Fresh);
        Icon(Art[I],L+133,U+48,76+A*4,1,-5+A*8);
        if(Sel){Dot(L+240,U+26,13,Sea);Txt(TEXT("✓"),L+240,U+26,18,White,1);}
        Txt(Kits[I],L+133,U+105,23,Ink,1,244,1,true);
        Txt(Info[I],L+133,U+140,16.5,Muted,1,247);
    }
    Round(X+34,Y+343,826,102,18,Soft);
    Txt(TEXT("经营难度"),X+54,Y+372,21,Ink,0,129,1,true);
    const TCHAR* DifficultyNames[]={TEXT("悠闲"),TEXT("标准"),TEXT("挑战")};
    for(int I=0;I<3;I++)Button(X+193+I*120,Y+351,109,42,DifficultyNames[I],TEXT("Difficulty"),I,0,I==P.Difficulty?Primary:OnLight);
    const TCHAR* DifficultyInfo[]={TEXT("3,800 元启程，连续 7 天赤字会停业"),TEXT("1,800 元启程，连续 4 天赤字会停业"),TEXT("950 元启程，连续 3 天赤字会停业")};
    Txt(DifficultyInfo[P.Difficulty],X+55,Y+420,18,Muted,0,785);
    Txt(TEXT("岛主打扮"),X+35,Y+482,22,Ink,0,155,1,true);
    const TCHAR* Hats[]={TEXT("不戴帽子"),TEXT("草帽"),TEXT("水手帽"),TEXT("针织帽")};
    const TCHAR* Hairs[]={TEXT("深棕发"),TEXT("栗棕发"),TEXT("蜂蜜色"),TEXT("乌黑发")};
    Stepper(X+173,Y+462,292,Hats[P.Hat],TEXT("Outfit"),1);
    Stepper(X+526,Y+462,292,Hairs[P.Hair],TEXT("Outfit"),2);
    Txt(TEXT("外套颜色"),X+36,Y+541,18,Muted);
    const uint32 Colors[]={0xe95738,0x1c7c91,0xeab543,0x729d56,0x8267a6,0xd76580};
    for(int I=0;I<6;I++)
    {
        double Center=X+204+I*106.;
        double A=Hover(Center-34,Y+511,68,56,TEXT("Coat"),I);
        Dot(Center,Y+538-A*2,25,P.Coat==I?Sea:Rule);Dot(Center,Y+538-A*2,22,Fresh);Dot(Center,Y+538-A*2,18,Colors[I]);
        if(P.Coat==I)Txt(TEXT("✓"),Center,Y+538-A*2,23,Fresh,1,0,1,true);
    }
    Round(X+886,Y+112,320,469,22,Dark);
    Mask(7,X+888,Y+114,316,293,0x69b99c,.42);
    Dot(X+1046,Y+292,113,0x52897a,.72);
    const int Outfit=P.Coat*16+P.Hair*4+P.Hat;
    Blit(Wardrobe,X+903,Y+142,286,286,Outfit%8*256,Outfit/8*256,256,256);
    Txt(TEXT("海风正好，出发吧"),X+1046,Y+445,25,Wheat,1,281,1,true);
    Lines(TEXT("从一把种子、一间小屋开始，慢慢把这里过成喜欢的样子。"),X+914,Y+489,19,264,Paper,1.55,3);
    Round(X+34,Y+591,826,50,15,Soft);
    Icon(Mail,X+63,Y+616,35);
    Txt(TEXT("小满捎来一封信。码头旁第一茬小麦已经熟了。"),X+90,Y+616,19,Muted,0,749);
    Button(X+35,Y+657,154,38,TEXT("返回"),TEXT("Back"));
    Txt(TEXT("所有外观都可以自由选择"),X+449,Y+675,16,Muted,1,466);
    Button(X+887,Y+611,319,63,TEXT("登上渡轮"),TEXT("Start"),0,0,Special,Boat);
}
void AHarborHUD::GameScreen()
{
    auto& B=*Captain;auto& G=B.Game;auto& S=G.S;auto& L=G.Here();
    Mask(6,0,0,W,140,0x132e39,.28);
    Mask(5,0,H-152,W,152,0x173240,.33);
    WorldSigns();
    Box(22,22,259,86,25);
    Hit(22,22,259,86,TEXT("Page"),int(EPage::Map),0,TEXT("查看海岛全图   Tab"));
    Dot(70,65,34,0xffda89);
    Dot(70,65,31,0x91d9cc);
    Icon(S.Weather,70,64,58,1.,S.Weather==0&&!B.Subtle?FMath::Sin(B.T*.81)*8.:0.);
    Txt(FString(Tide::Season[S.Season()])+TEXT("  ")+N((S.Day-1)%Tide::SeasonDays+1)+TEXT(" 日"),115,46,22,Ink,0,98,1,true);
    Txt(G.TimeText(),263,47,23,Sea,2,79,1,true);
    Txt(FString(Tide::Sky[S.Weather])+TEXT("   ·   ")+(G.Low()?TEXT("低潮"):TEXT("涨潮")),115,78,18,Muted,0,148);
    Meter(114,93,145,5,double(S.Minute-Tide::DayStart)/(Tide::Dusk-Tide::DayStart),Gold,Rule);
    double X=297;
    Box(X,25,206,45,22,Dark,.95);
    if(Hit(X,25,206,45,TEXT("Page"),int(EPage::Finance)))Tip.Empty();
    Icon(Coin,X+22,46,46);
    Txt(N(S.Wallet),X+55,47,24,S.Wallet<0?0xff9371:Light,0,137,1,true);
    Txt(TEXT("元"),X+187,47,17,Wheat,1);
    Box(X,82,178,31,16,Deep,.93);
    Hit(X,82,178,31,TEXT("Page"),int(EPage::Stocks),0,TEXT("打开背包，吃东西恢复体力"));
    Icon(Heart,X+18,97,36);
    Meter(X+42,92,80,11,double(S.Energy)/S.Vigour(),0xff9e72,Petrol);
    Txt(N(S.Energy),X+162,97,16,Paper,2,33,1,true);
    if(LastBalance!=S.Wallet){if(LastBalance&&B.T>.5){FloatChange=S.Wallet-LastBalance;MoneyAnim=1.;}LastBalance=S.Wallet;}
    if(MoneyAnim>0)
    {
        MoneyAnim=FMath::Max(0.,MoneyAnim-Dt*.71);
        Txt(Sign(FloatChange),X+230,38+27*MoneyAnim,24,FloatChange>0?Wheat:0xffb399,0,0,FMath::Min(1.,MoneyAnim*3),true);
    }
    double Right=W-22;
    Box(Right-205,24,205,49,24,Dark,.94);
    Hit(Right-205,24,205,49,TEXT("Page"),int(EPage::Citizens));
    Icon(Friends,Right-178,49,45);Txt(N(L.People.Num()),Right-135,49,22,Paper,1,51,1,true);
    Rect(Right-104,36,1,25,0x54817b);
    Icon(Star,Right-79,49,38);Txt(N(S.Fame),Right-38,49,21,Wheat,1,49,1,true);
    for(int j=0;j<2;++j)
    {
        double LX=Right-272-j*60.,A=Hover(LX,24,50,50,TEXT("Page"),int(j?EPage::Help:EPage::Pause));
        Shade(LX,25,50,50,25,.30);Dot(LX+25,50,25,Paper);
        if(j)Txt(TEXT("?"),LX+25,50-A*2,29,Dark,1,0,1,true);
        else Icon(Gear,LX+25,50,37+A*2,1,A*24);
    }
    if(B.ShowGuide&&S.Chapter<Tide::StoryCount)
    {
        const auto& R=Tide::Chapters[S.Chapter];double LX=Right-282,LY=94;
        double A=Hover(LX,LY,282,127,TEXT("Page"),int(EPage::Journal));
        Shade(LX,LY,282,127,19,.25);
        Round(LX,LY-2*A,282,127,19,Deep,.91);
        Icon(Book,LX+28,LY+29,38);
        Txt(R.Name,LX+54,LY+28,21,Wheat,0,161,1,true);
        Txt(N(G.Objective())+TEXT("%"),LX+260,LY+29,17,Mint,2);
        Lines(G.Objective()==100?TEXT("任务完成，点击领取建设金。"):FString(R.Goal),LX+20,LY+63,18,246,Light,1.42,2);
        Meter(LX+19,LY+107,244,6,G.Objective()/100.,Mint,Petrol);
    }
    if(S.Event>=0)Button(Right-201,B.ShowGuide&&S.Chapter<Tide::StoryCount?236:96,201,46,TEXT("待议提案"),TEXT("Page"),int(EPage::Event),0,Special,Mail);
    double CX=W*.5;
    const int Ico[]={Tools,Basket,Pack,Pot,Friends,Purse,Boat,Book,Foldout};
    const TCHAR* Names[]={TEXT("建造"),TEXT("市场"),TEXT("背包"),TEXT("制作"),TEXT("居民"),TEXT("财务"),TEXT("航运"),TEXT("手记"),TEXT("地图")};
    const TCHAR* Shortcuts[]={TEXT("B"),TEXT("M"),TEXT("I"),TEXT("G"),TEXT("L"),TEXT("K"),TEXT("Y"),TEXT("J"),TEXT("Tab")};
    EPage Pages[]={EPage::Build,EPage::Shop,EPage::Stocks,EPage::Workshop,EPage::Citizens,EPage::Finance,EPage::Customs,EPage::Journal,EPage::Map};
    double X0=CX-357,Bottom=H-98;
    Box(X0,Bottom,714,82,25,Dark,.96);
    for(int i=0;i<9;i++)
    {
        double CL=CX+(i-4)*77;
        double A=Hover(CL-37,Bottom+3,74,76,TEXT("Page"),int(Pages[i]),0,FString(Names[i])+TEXT("   ")+Shortcuts[i]);
        if(A>.01)Round(CL-34,Bottom+5-A*6,68,72,18,0x48897e,A);
        Icon(Ico[i],CL,Bottom+28-A*7,50+6*A,1,-4*A);
        Txt(Names[i],CL,Bottom+62-A*2,17.5,Fresh,1,66,1,true);
        if(i==7&&G.Objective()>=100&&S.Chapter<Tide::StoryCount)Dot(CL+19,Bottom+11,6,Coral);
    }
    const int Seed=S.SelectedSeed+Tide::GrainSeed;
    Box(22,H-86,205,66,23);
    Hit(22,H-86,205,66,TEXT("SeedNext"),1,0,TEXT("轮换种子    Q / R"));
    Good(Seed,54,H-54,55);
    Txt(Tide::Goods[Seed].Label,88,H-65,19,Ink,0,96,1,true);
    Txt(TEXT("× ")+N(S.Pack[Seed]),88,H-40,17,Muted);
    Hotkey(155,H-54,25,TEXT("Q"),true);Hotkey(186,H-54,25,TEXT("R"),true);
    Box(Right-230,H-85,230,65,23);
    for(int i=0;i<4;i++)
    {
        int Rate=i==3?4:i;
        double LX=Right-223+46*i,A=Hover(LX,H-76,42,46,TEXT("Speed"),Rate,0,Rate?TEXT("时间倍率"):TEXT("暂停   空格"));
        bool On=Rate==B.Speed;
        if(On||A>0)Round(LX,H-75,42,45,15,On?Sea:Wheat);
        if(i==0)for(double X1:{15.,24.})Round(LX+X1,H-62,5,19,2,On?Paper:Dark);
        else Txt(N(Rate)+TEXT("×"),LX+21,H-53,18,On?White:Dark,1,38,1,true);
    }
    double SLP=Hover(Right-42,H-76,42,48,TEXT("Confirm"),4,0,TEXT("结束今天    N"));
    Icon(Lantern,Right-24,H-54-SLP*2.,41.);
    FString Prompt=B.Prompt(B.Nearby);
    if(!Prompt.IsEmpty()&&B.Hint<=0&&!B.Moving)
    {
        double L0=FMath::Min(485.,Len(Prompt,19)+73);
        Round(CX-L0*.5,H-159,L0,42,21,Deep,.89);
        Hotkey(CX-L0*.5+10,H-149,28,TEXT("E"));
        Txt(Prompt,CX+13,H-138,19,Light,1,L0-50,1,true);
    }
    if(!B.Speed){Chip(CX-78,24,156,TEXT("时间已暂停"),Gold,Ink,38);}
}
void AHarborHUD::WorldSigns()
{
    auto& P=*Captain;
    auto* PC=GetOwningPlayerController();if(!PC)return;
    auto& L=P.Game.Here();
    auto Project=[&](FVector2D At,int Height,FVector2D& Out)
    {
        if(!PC->ProjectWorldLocationToScreen(Tide::WorldAt(L.Id,At,Height),Out))return false;
        Out/=Sc;
        return Out.X>58&&Out.X<W-58&&Out.Y>96&&Out.Y<H-143;
    };
    for(auto& B:L.Places)
    {
        FVector2D V;
        if(!Project(Tide::Pt(B.Cell),B.Hours?270:149,V))continue;
        if(B.Hours)
        {
            Round(V.X-42,V.Y-16,84,32,13,Deep,.84);
            Icon(Hammer,V.X-22,V.Y,28);
            Txt(N(B.Hours)+TEXT("h"),V.X+10,V.Y,17,Fresh,1);
        }
        if(B.Kind==Tide::Field&&B.Ripe()&&P.LiveZoom<=9400.)
        {
            double Y=V.Y+(P.Subtle?0:3.*FMath::Sin(P.T*2.35+B.Id));
            Dot(V.X,Y,18,Deep,.33);Dot(V.X,Y-2,17,Paper);
            Good(B.Crop,V.X,Y-2,28.);
        }
    }
    if(P.Labels&&P.LiveZoom<9000.)
    {
        TArray<const FTIPerson*> Neighbors;
        for(const auto& R:L.People)if(FVector2D::Distance(R.Position,P.Game.S.Player)<8.||P.Hover.Person==R.Id)Neighbors.Add(&R);
        Neighbors.Sort([&](const FTIPerson& A,const FTIPerson& B)
        {
            if((A.Id==P.Hover.Person)!=(B.Id==P.Hover.Person))return A.Id==P.Hover.Person;
            return FVector2D::DistSquared(A.Position,P.Game.S.Player)<FVector2D::DistSquared(B.Position,P.Game.S.Player);
        });
        TArray<FBox2D> Taken;
        int Count=0;
        for(const auto* R:Neighbors)
        {
            if(Count>=7)break;
            FVector2D At=R->Position;
            if(P.Scene)if(const auto* Smoothed=P.Scene->RenderPos.Find(R->Id))At=*Smoothed;
            FVector2D V;if(!Project(At,R->Age<18?190:230,V))continue;
            const FVector2D Anchor=V;
            const double Width=FMath::Clamp(Len(R->Name,15.5)+23.,64.,104.);
            FBox2D Bounds;
            bool Clear=false;
            for(int Lift=0;Lift<4;Lift++)
            {
                V=Anchor+FVector2D(0,-Lift*28.);
                Bounds=FBox2D(V-FVector2D(Width*.5+3,14),V+FVector2D(Width*.5+3,14));
                Clear=V.Y>111;
                for(const auto& Existing:Taken)if(Bounds.Intersect(Existing)){Clear=false;break;}
                if(Clear)break;
            }
            if(!Clear)continue;
            Taken.Add(Bounds);++Count;
            const bool Close=R->Id==P.Hover.Person||FVector2D::Distance(At,P.Game.S.Player)<2.4;
            if(V.Y<Anchor.Y-4)Stroke(V.X,V.Y+12,Anchor.X,Anchor.Y+7,1,Paper,.54);
            Round(V.X-Width*.5,V.Y-12,Width,24,12,Deep,Close?.9:.72);
            Txt(R->Name,V.X,V.Y,15.5,Fresh,1,Width-12,Close?1.:.85);
        }
    }
}
void AHarborHUD::Feedback()
{
    auto& B=*Captain;
    if(B.Hint>0&&B.IsPlaying&&!B.Game.Notice.IsEmpty()&&B.Page!=EPage::Postcard&&B.Page!=EPage::NewGame&&B.Page!=EPage::Title&&B.Page!=EPage::StoryReward)
    {
        double Width=FMath::Clamp(Len(B.Game.Notice,19)+79,186.,780.);
        double Y=B.Page==EPage::Play?H-160:H-52;
        if(B.Page==EPage::Plan)Y=93;
        if(B.Page==EPage::Closing||B.Page==EPage::Failure)Y=H-52;
        Opacity=FMath::Clamp(B.Hint*3.,0.,1.);
        Round(W*.5-Width*.5,Y,Width,42,21,B.Game.GoodNews?Deep:0x813c35,.94);
        Icon(B.Game.GoodNews?Leaflet:Lantern,W*.5-Width*.5+27,Y+21,30);
        Txt(B.Game.Notice,W*.5+13,Y+21,19,Fresh,1,Width-62,1,true);
        Opacity=1;
    }
    if(B.BurstLife>0&&B.BurstItem>=0&&B.BurstQty!=0&&B.Page==EPage::Play)
    {
        FVector2D Pixel;
        if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Tide::WorldAt(B.Game.S.Local,Tide::Pt(B.BurstAt),230+(1.25-B.BurstLife)*95),Pixel))
        {
            Pixel/=Sc;double Alpha=FMath::Clamp(B.BurstLife*2.4,0.,1.);
            Round(Pixel.X-44,Pixel.Y-19,88,38,18,Deep,.86*Alpha);
            Good(B.BurstItem,Pixel.X-23,Pixel.Y,31,Alpha);Txt(Sign(B.BurstQty),Pixel.X+15,Pixel.Y,22,Wheat,1,51,Alpha,true);
        }
    }
    if(!Tip.IsEmpty()&&B.MouseOK)
    {
        double Width=FMath::Clamp(Len(Tip.Replace(TEXT("\n"),TEXT(" ")),17)+34,120.,500.);
        int Rows=1;FString Line;
        for(int I=0;I<Tip.Len();I++)
        {
            if(Tip[I]=='\n'||Len(Line+FString::Chr(Tip[I]),17)>Width-32){Rows++;Line.Empty();}
            if(Tip[I]!='\n'&&Tip[I]!='\r')Line.AppendChar(Tip[I]);
        }
        const double Height=FMath::Min(6,Rows)*24.65+20;
        double X=FMath::Clamp(TipX-Width*.5,10.,W-Width-10.);
        double Y=FMath::Clamp(TipY-Height-5,10.,H-Height-10.);
        if(TipY<Height+12)Y=FMath::Min(H-Height-10.,TipY+80);
        Round(X,Y,Width,Height,12,Deep,.96);
        Lines(Tip,X+16,Y+22,17,Width-32,Fresh,1.45,6);
    }
}
