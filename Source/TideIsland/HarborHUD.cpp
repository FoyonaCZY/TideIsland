#include "HarborHUD.h"
#include "IslandCaptain.h"
#include "TideIsland.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"


using namespace Tide;
void AHarborHUD::BeginPlay()
{
    Super::BeginPlay();
    if(auto* PC=GetWorld()->GetFirstPlayerController())OwnerPawn=Cast<AIslandCaptain>(PC->GetPawn());
}
void AHarborHUD::Panel(float X,float Y,float WW,float HH,FLinearColor C,float Border)
{
    if(!Canvas)return;
    FCanvasTileItem Tile(FVector2D(X,Y),FVector2D(WW,HH),C);Tile.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Tile);
    if(Border>0)
    {
        Line(X,Y,X+WW,Y,C,Border);Line(X,Y+HH,X+WW,Y+HH,C,Border);
        Line(X,Y,X,Y+HH,C,Border);Line(X+WW,Y,X+WW,Y+HH,C,Border);
    }
}
void AHarborHUD::Text(FString S,float X,float Y,float Size,FLinearColor C,bool)
{
    if(!Canvas||!GEngine)return;
    FCanvasTextItem I(FVector2D(X,Y),FText::FromString(S),GEngine->GetMediumFont(),C);
    I.Scale=FVector2D(Size/22.,Size/22.);I.EnableShadow(FLinearColor(0,.02,.03,.20));Canvas->DrawItem(I);
}
void AHarborHUD::Line(float X,float Y,float X2,float Y2,FLinearColor C,float Thickness)
{
    if(Canvas)Canvas->K2_DrawLine(FVector2D(X,Y),FVector2D(X2,Y2),Thickness,C);
}
void AHarborHUD::Button(float X,float Y,float WW,float HH,FString Label,FName Action,int A,int B,bool Primary,bool Enabled)
{
    FLinearColor Color=Enabled?(Primary?Teal:Paper):FLinearColor(.78,.76,.69,.62);
    Panel(X,Y,WW,HH,Color,1);
    if(Primary)Panel(X,Y,4,HH,Gold);
    Text(Label,X+16,Y+HH*.30,17,Enabled?(Primary?Paper:Ink):Muted);
    if(Action!=NAME_None)Hits.Add({X,Y,WW,HH,Action,A,B});
}
void AHarborHUD::Card(float X,float Y,float WW,float HH,FString Title,FString Body,FLinearColor Accent)
{
    Panel(X,Y,WW,HH,Paper,1);
    if(Accent!=FLinearColor::Transparent)Panel(X,Y,4,HH,Accent);
    Text(Title,X+18,Y+16,17,Ink);
    Text(Body,X+18,Y+48,14,Muted);
}
bool AHarborHUD::Over()const
{
    if(!OwnerPawn||!Canvas)return false;
    FVector2D P=OwnerPawn->Cursor;
    if(OwnerPawn->Page!=EPage::Play)return true;
    return P.X>W-286||P.Y<88||P.Y>H-100;
}
bool AHarborHUD::Click()
{
    if(!OwnerPawn)return false;
    AIslandCaptain& P=*OwnerPawn;FVector2D C=P.Cursor;
    for(int i=Hits.Num()-1;i>=0;--i)if(Hits[i].Inside(C.X,C.Y)){const auto Hit=Hits[i];P.Command(Hit.Id,Hit.A,Hit.B);return true;}
    if(P.Page==EPage::Play)
    {
        if(C.X>W-300&&C.Y>H-280)return true;
        return P.ClickGame(C.X,C.Y);
    }
    if(P.Page==EPage::Build)return P.ClickGame(C.X,C.Y);
    return false;
}
void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();Hits.Reset();
    if(!Canvas)return;
    W=Canvas->SizeX;H=Canvas->SizeY;
    if(!OwnerPawn)OwnerPawn=Cast<AIslandCaptain>(GetOwningPawn());
    if(!OwnerPawn)return;
    Scale=FMath::Clamp(OwnerPawn->HudScale/100.f,.8f,1.3f);
    if(!OwnerPawn->IsPlaying||OwnerPawn->Page==EPage::Title){TitleScreen();return;}
    if(OwnerPawn->Page==EPage::NewGame){NewGameScreen();return;}
    if(OwnerPawn->Page==EPage::Play){GameScreen();return;}
    if(OwnerPawn->Page==EPage::Build){BuildScreen();return;}
    if(OwnerPawn->Page==EPage::Project){ProjectScreen();return;}
    if(OwnerPawn->Page==EPage::Person||OwnerPawn->Page==EPage::Chat){CitizenScreen();return;}
    if(OwnerPawn->Page==EPage::Map){MapScreen();return;}
    if(OwnerPawn->Page==EPage::Freight||OwnerPawn->Page==EPage::Shop){OrderScreen();return;}
    if(OwnerPawn->Page==EPage::Finance){FinanceScreen();return;}
    if(OwnerPawn->Page==EPage::Stocks||OwnerPawn->Page==EPage::Pantry){StockScreen();return;}
    if(OwnerPawn->Page==EPage::Journal){JournalScreen();return;}
    if(OwnerPawn->Page==EPage::Event){EventScreen();return;}
    ModalScreen();
}
void AHarborHUD::GameScreen()
{
    AIslandCaptain& P=*OwnerPawn;auto& G=P.Game;auto& L=G.Here();
    auto* PC=GetWorld()->GetFirstPlayerController();
    const int Hour=G.S.Minute/60;
    const double DayPart=double(G.S.Minute-Tide::DayStart)/(Tide::Dusk-Tide::DayStart);
    const FString Clock=FString::Printf(TEXT("%02d:%02d"),Hour,G.S.Minute%60);
    const float Left=24,Top=22;
    Panel(Left,Top,450,80,Ink);
    Text(TEXT("潮汐岛   /   TIDE ISLAND"),Left+20,Top+13,18,Paper,true);
    Text(FString::Printf(TEXT("%s    %s"),*Tide::DateText(G.S.Day),*Clock),Left+21,Top+43,15,FLinearColor(.78,.84,.80));
    Panel(492,Top,180,80,Ink);Text(TEXT("岛屿资金"),511,Top+11,12,Muted);
    Text(FString::Printf(TEXT("%s 元"),*Tide::Cash(G.S.Wallet)),510,Top+37,22,G.S.Wallet<0?Orange:Paper);
    Panel(684,Top,212,80,Ink);Text(TEXT("岛民"),703,Top+11,12,Muted);
    Text(FString::Printf(TEXT("%d 人   ·   幸福 %d"),G.S.Population(),L.Happy()),702,Top+37,17,Paper);
    Panel(908,Top,224,80,Ink);Text(TEXT("海岛状态"),928,Top+11,12,Muted);
    Text(FString::Printf(TEXT("%s   %s   体力 %d"),Tide::Sky[FMath::Clamp(G.S.Weather,0,4)],Tide::Season[G.S.Season()],G.S.Energy),927,Top+37,16,Paper);
    const float BarX=24,BarY=116,BarW=1108;
    Panel(BarX,BarY,BarW,5,FLinearColor(.08,.15,.16));
    Panel(BarX,BarY,BarW*FMath::Clamp(DayPart,0.,1.),5,Gold);
    Button(W-282,22,258,52,FString::Printf(TEXT("%s  ▾"),Tide::Isle[G.S.Local]),TEXT("Map"),0,0,true);
    Button(W-282,82,124,44,TEXT("建造  B"),TEXT("Page"),int(EPage::Build));
    Button(W-150,82,126,44,TEXT("航海图  M"),TEXT("Page"),int(EPage::Map));
    const float CardW=248,CardX=W-272;
    Panel(CardX,143,248,254,Ink);
    Text(TEXT("今日建议"),CardX+18,160,17,Gold);
    Text(G.Tips(),CardX+18,192,15,Paper);
    int Objective=G.Objective();
    if(G.S.Chapter<StoryCount)
    {
        Text(Chapters[G.S.Chapter].Name,CardX+18,260,17,Gold);
        Text(Chapters[G.S.Chapter].Goal,CardX+18,292,14,Paper);
        Panel(CardX+18,352,212,8,FLinearColor(.23,.30,.30));
        Panel(CardX+18,352,212*FMath::Clamp(G.Objective()/100.,0.,1.),8,Green);
        if(G.Objective()>=100)Button(CardX+18,368,212,24,TEXT("领取本章建设金"),TEXT("Chapter"));
    }
    else Text(TEXT("岛屿已进入自由发展"),CardX+18,277,15,Paper);
    Text(FString::Printf(TEXT("%d  常住居民"),L.People.Num()),CardX+18,419,14,Muted);
    Panel(24,H-134,1108,42,Ink);
    int IDs[]={Timber,Rock,Grain,Carrot,Bread,Fish,GrainSeed};
    FString Items=TEXT("岛主背包   ");
    for(int I:IDs)Items+=FString::Printf(TEXT("%s  %d     "),Goods[I].Label,G.S.Pack.IsValidIndex(I)?G.S.Pack[I]:0);
    Text(Items,42,H-122,14,Paper);
    Button(24,H-79,132,46,TEXT("市场  M"),TEXT("Page"),int(EPage::Shop));
    Button(166,H-79,132,46,TEXT("货单  O"),TEXT("Page"),int(EPage::Freight));
    Button(308,H-79,132,46,TEXT("岛仓  I"),TEXT("Page"),int(EPage::Stocks));
    Button(450,H-79,132,46,TEXT("银行  K"),TEXT("Page"),int(EPage::Finance));
    Button(592,H-79,132,46,TEXT("航海记  J"),TEXT("Page"),int(EPage::Journal));
    Button(734,H-79,148,46,TEXT("暂停  Space"),TEXT("Pause"));
    Button(892,H-79,110,46,TEXT("存档"),TEXT("Save"),0);
    Button(1012,H-79,120,46,TEXT("下一时辰 T"),TEXT("Page"),int(EPage::Closing));
    if(OwnerPawn->MouseOK)
    {
        FActionTile Hover=OwnerPawn->Nearest(OwnerPawn->Point,true);
        if(Hover.Person||Hover.Place||Hover.Node>=0)
        {
            FString Label=OwnerPawn->Prompt(Hover);float X=FMath::Min(W-280.f,OwnerPawn->Cursor.X+18),Y=FMath::Min(H-106.f,OwnerPawn->Cursor.Y+17);
            Panel(X,Y,260,38,Ink);Text(Label,X+11,Y+9,14,Paper);
        }
    }
    Panel(24,H-184,1108,34,FLinearColor(.97,.91,.76,.90));
    Text(G.Notice,40,H-175,15,G.GoodNews?Teal:Orange);
}
void AHarborHUD::ModalScreen()
{
    AIslandCaptain& P=*OwnerPawn;
    Panel(0,0,W,H,FLinearColor(.08,.17,.18,.48));
    float X=FMath::Max(50.,W*.5-354),Y=FMath::Max(50.,H*.5-260);
    Panel(X,Y,708,520,Ink);
    Text(TEXT("潮汐岛"),X+30,Y+24,29,Paper);
    Text(TEXT("从容经营一座会呼吸的海岛"),X+32,Y+62,15,Muted);
    Text(P.Page==EPage::Pause?TEXT("稍作停留"):P.Page==EPage::Closing?TEXT("日落结算"):P.Page==EPage::Failure?TEXT("需要一次新的经营安排"):TEXT("海岛日志"),X+35,Y+132,25,Gold);
    if(P.Page==EPage::Pause)
    {
        Button(X+36,Y+200,300,50,TEXT("继续岛屿日常"),TEXT("Page"),int(EPage::Play),0,true);
        Button(X+36,Y+260,300,50,TEXT("新开一座海岛"),TEXT("Page"),int(EPage::Title));
        Button(X+36,Y+320,300,50,TEXT("保存进度"),TEXT("Save"),0);
        Button(X+36,Y+380,300,50,TEXT("载入进度"),TEXT("Page"),int(EPage::Saves));
    }
    else if(P.Page==EPage::Closing)
    {
        Text(FString::Printf(TEXT("新一天开始   ·   第 %d 天"),P.Game.S.Day),X+36,Y+175,19,Paper);
        Text(P.Game.Notice,X+36,Y+220,16,Muted);
        Button(X+36,Y+385,300,55,TEXT("回到村庄"),TEXT("Page"),int(EPage::Play),0,true);
    }
    else if(P.Page==EPage::Failure)
    {
        Text(TEXT("库存仍然保留。出售货物、停掉亏损设施、重组贷款，或开始新的经营。"),X+38,Y+190,16,Paper);
        Button(X+36,Y+300,306,58,TEXT("调整预算继续"),TEXT("Page"),int(EPage::Finance),0,true);
        Button(X+366,Y+300,306,58,TEXT("银行债务重组"),TEXT("Bank"),2);
        Button(X+36,Y+376,306,58,TEXT("保存当前进度"),TEXT("Save"),0);
        Button(X+366,Y+376,306,58,TEXT("重新开岛"),TEXT("Page"),int(EPage::Title));
    }
    else
    {
        Text(P.Game.Notice,X+36,Y+182,16,Paper);
        Button(X+36,Y+365,300,58,TEXT("返回继续"),TEXT("Page"),int(EPage::Play),0,true);
        Button(X+366,Y+365,300,58,TEXT("返回主菜单"),TEXT("Return"));
    }
    Button(X+36,Y+445,160,38,TEXT("返回"),TEXT("Page"),int(EPage::Play));
    Text(TEXT("WASD 移动   ·   右键前往   ·   T 推进   ·   Escape 返回"),X+35,Y+493,13,Muted);
}
void AHarborHUD::TitleScreen()
{
    AIslandCaptain& P=*OwnerPawn;
    Panel(0,0,W,H,FLinearColor(.05,.11,.14,.28));
    Panel(31,30,260,46,FLinearColor(.08,.17,.19,.83));
    Text(TEXT("     TIDE   /   ISLAND"),50,43,15,Paper);
    Panel(W-299,26,270,58,FLinearColor(.08,.17,.19,.82));
    Text(TEXT("独立游戏项目   ·   第 01 章"),W-280,43,13,Paper);
    float X=45,Y=H*.24;
    Text(TEXT("潮汐岛"),X,Y,58,Paper,true);
    Text(TEXT("海水每天涨落，岛屿每天都在改变。"),X+4,Y+80,22,Paper);
    Text(TEXT("种下第一片麦田，听见岛上生活慢慢苏醒。"),X+5,Y+119,17,FLinearColor(.80,.85,.79));
    Button(X,Y+196,270,57,TEXT("开始新生活     →"),TEXT("Page"),int(EPage::NewGame),0,true);
    Button(X,Y+265,270,46,TEXT("继续上一次经营"),TEXT("Load"),0);
    Button(X,Y+323,132,42,TEXT("保存档案"),TEXT("Page"),int(EPage::Saves));
    Button(X+140,Y+323,130,42,TEXT("设置"),TEXT("Page"),int(EPage::Settings));
    Text(TEXT("慢慢发展  ·  尊重自然  ·  邻里相互照看"),X+3,Y+405,15,Paper);
    Text(TEXT("TIDE ISLAND     /     PC SINGLE PLAYER"),X+3,Y+H*.53,11,FLinearColor(.67,.76,.72));
}
void AHarborHUD::NewGameScreen()
{
    AIslandCaptain& P=*OwnerPawn;
    Panel(0,0,W,H,FLinearColor(.05,.11,.14,.43));float X=W*.5-350,Y=H*.5-278;
    Panel(X,Y,700,556,Ink);
    Text(TEXT("新的海岛生活"),X+30,Y+25,29,Paper);Text(TEXT("选择经营节奏与最初的随身物品。"),X+32,Y+72,16,Muted);
    Text(TEXT("经营难度"),X+32,Y+125,16,Gold);
    Button(X+32,Y+165,198,70,TEXT("宽裕   /   轻松"),TEXT("Difficulty"),0,P.Difficulty==0,P.Difficulty==0);
    Button(X+251,Y+165,198,70,TEXT("平衡   /   标准"),TEXT("Difficulty"),1,P.Difficulty==1,P.Difficulty==1);
    Button(X+470,Y+165,198,70,TEXT("紧凑   /   挑战"),TEXT("Difficulty"),2,P.Difficulty==2,P.Difficulty==2);
    Text(TEXT("初始经历"),X+32,Y+265,16,Gold);
    Button(X+32,Y+303,198,72,TEXT("新晋农场主"),TEXT("Heritage"),0,P.Heritage==0);
    Button(X+251,Y+303,198,72,TEXT("岛边钓手"),TEXT("Heritage"),1,P.Heritage==1);
    Button(X+470,Y+303,198,72,TEXT("木作匠人"),TEXT("Heritage"),2,P.Heritage==2);
    Text(P.Heritage==0?TEXT("一把锄头和季节作物种子。"):P.Heritage==1?TEXT("一支海竹竿，多一些鱼饵。"):TEXT("更多木料，仓库可以早点升级。"),X+34,Y+396,14,Muted);
    Button(X+32,Y+453,230,62,TEXT("返回"),TEXT("Page"),int(EPage::Title));
    Button(X+438,Y+453,230,62,TEXT("抵达潮汐岛  →"),TEXT("DayStart"),0,0,true);
}














