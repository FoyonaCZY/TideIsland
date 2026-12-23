#include "HarborHUD.h"
#include "GameFramework/PlayerController.h"
using namespace Harbor;

void AHarborHUD::BuildScreen()
{
    auto& P=*Captain;auto& G=P.Game;
    double X,Y;
    Frame(X,Y,1146,675,TEXT("建造图册"),Tools,TEXT("可用资金   ")+Money(G.S.Wallet));
    Tabs(X+34,Y+108,1078,{TEXT("基础设施"),TEXT("社区"),TEXT("农牧"),TEXT("工坊"),TEXT("观光"),TEXT("划区")});
    if(P.Tab==5)
    {
        const uint32 Tints[]={Soft,0xc6dece,0xe0e8b5,0xc9e4e4,0xffdfb0};
        const TCHAR* Lines0[]={TEXT("恢复为普通地块"),TEXT("鼓励居民投资住宅"),TEXT("吸引私人合作农场"),TEXT("留给创业的店主"),TEXT("鼓励居民经营营地")};
        for(int i=0;i<5;i++)
        {
            double A=X+36+i*217;
            double Up=Hover(A,Y+193,204,215,TEXT("Zone"),i);
            Round(A,Y+193-Up*4,204,215,19,Tints[i]);
            Icon(i==0?Foldout:i==1?Cottage:i==2?Shoot:i==3?Basket:Boat,A+102,Y+256-5*Up,78,1.,Up*5);
            Txt(Tide::Zones[i],A+102,Y+331,24,Ink,1,183,1,true);
            Txt(Lines0[i],A+102,Y+373,17.5,Muted,1,179);
        }
        Txt(TEXT("选择区域类型后，在空地上拖动鼠标标记范围。"),X+572,Y+464,23,Ink,1);
        Txt(TEXT("接入路网后，储蓄足够的居民会自行投资。亲自投资符合分区的项目，工程费减少 15%。"),X+572,Y+510,18,Muted,1,1000);
    }
    else
    {
        TArray<int> Plans;
        for(int i=0;i<Tide::CountKinds;++i)if(i!=Tide::Hall&&Tide::Plans[i].Group==P.Tab)Plans.Add(i);
        const int Count=Plans.Num();
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Count-1)/9));
        int Current=Plans.Contains(P.Plan)?P.Plan:Plans[0];
        if(P.Pick>=0&&Plans.Contains(P.Pick))Current=P.Pick;
        for(int k=0;k<9&&k+P.Scroll*9<Count;++k)
        {
            int i=Plans[k+P.Scroll*9];
            const auto& B=Tide::Plans[i];
            double L=X+34+(k%3)*244,U=Y+172+(k/3)*130;
            double A=Hover(L,U,231,119,TEXT("Blueprint"),i);
            const bool On=Current==i;
            if(A>.5)Current=i;
            Round(L,U+2-A*3,231,119,16,On?Sea:Rule);
            Round(L+1.8,U+1.5-A*3,227.4,115,14,On?0xd3ead2:Fresh);
            Drawing(i,L+54,U+57-A*4,104+A*6);
            Txt(B.Label,L+110,U+38-A*3,20.5,Ink,0,109,1,true);
            Icon(Coin,L+122,U+70-A*3,24);
            Txt(N(B.Cost),L+140,U+70-A*3,19,G.S.Wallet<B.Cost?Red:Amber,0,74,1,true);
            Txt(N(B.Hours)+TEXT(" 工时"),L+111,U+95-A*3,15,Muted);
        }
        auto& B=Tide::Plans[Current];
        Round(X+774,Y+172,338,382,18,Dark);
        Mask(7,X+786,Y+180,314,174,0xa6dbab,.35);
        Drawing(Current,X+943,Y+255,166);
        Txt(B.Label,X+943,Y+348,26,Wheat,1,295,1,true);
        Lines(B.Info,X+800,Y+388,18,285,Fresh,1.43,3);
        Txt(TEXT("岗位  ")+N(B.Jobs)+TEXT("     日维护  ")+Money(B.Upkeep),X+800,Y+472,17,Mint,0,285);
        Button(X+791,Y+493,304,46,TEXT("选择地块"),TEXT("Plan"),Current,0,Special,Hammer);
        Paging(X+36,Y+578,294,Count,9);
        if(Count<=9)Txt(TEXT("选一张图纸，再到岛上决定位置。"),X+36,Y+603,18,Muted);
    }
    Rect(X+34,Y+566,1078,1,Rule);
    Stepper(X+447,Y+594,248,Tide::Styles[P.Style],TEXT("Style"),0);
    Txt(TEXT("街区风格"),X+430,Y+611,17,Muted,2);
    Button(X+779,Y+586,153,49,TEXT("拆除回收"),TEXT("Remove"),0,0,OnLight);
    Button(X+949,Y+586,159,49,TEXT("铺设道路"),TEXT("Plan"),Tide::Road,0,Primary,Hammer);
}
void AHarborHUD::PlanScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;
    const bool Zone=P.Zone>=0&&!P.Remove;
    const auto& Data=Tide::Plans[P.Plan];
    FIntPoint Cell=Tide::Cell(P.Point);
    auto Quote=G.Quote(P.Plan,Cell);
    const auto* Existing=G.Here().At(Cell);
    double X=23,Y=22;
    Box(X,Y,342,100,23);
    Hit(X,Y,342,100,NAME_None);
    if(Zone||P.Remove)Icon(Zone?Foldout:Hammer,X+48,Y+49,68);
    else Drawing(P.Plan,X+54,Y+49,93);
    Txt(P.Remove?TEXT("拆除回收"):Zone?Tide::Zones[P.Zone]:Data.Label,X+106,Y+33,24,Ink,0,221,1,true);
    Txt(P.Remove?TEXT("点击自有设施进行确认"):Zone?TEXT("按住左键连续划区"):FString(Tide::Styles[P.Style])+TEXT("  ·  ")+N(Data.Hours)+TEXT(" 工时"),X+106,Y+69,18,Muted);
    Box(W-240,25,215,55,24,Dark);
    Icon(Coin,W-211,52,46);Txt(Money(S.Wallet),W-47,52,22,Light,2,132,1,true);
    Button(W-220,95,195,48,TEXT("完成规划"),TEXT("Page"),int(EPage::Play),0,Special);
    double XX=W*.5-382,YY=H-88;
    Box(XX,YY,764,68,20,Deep,.96);
    Hit(XX,YY,764,68,NAME_None);
    Button(XX+11,YY+10,143,47,TEXT("换图纸  B"),TEXT("BuildMenu"),0,0,Special,Book);
    Button(XX+166,YY+10,116,47,TEXT("旋转  C"),TEXT("Rotate"),1,0,OnDark,-1,!Zone&&!P.Remove);
    Button(XX+295,YY+10,133,47,FString(Tide::Styles[P.Style])+TEXT("  V"),TEXT("Style"),0,1,OnDark);
    Button(XX+441,YY+10,116,47,TEXT("拆除"),TEXT("Remove"),0,0,P.Remove?Danger:OnDark);
    Button(XX+569,YY+10,182,47,TEXT("切换区域"),TEXT("Page"),int(EPage::Build),5,OnDark,Foldout);
    Txt(TEXT("WASD 平移    滚轮缩放    左键施工    右键退出"),W*.5,H-116,18,Light,1);
    if(P.MouseOK&&!Over())
    {
        bool Valid=Zone?Tide::FMap::Inside(Cell)&&Tide::Coast(S.Local,Tide::Pt(Cell))>=.7&&(!Existing||!P.Zone):
            P.Remove?Existing&&G.Refund(*Existing)>0:Quote.Valid();
        FString Info=P.Remove?(Valid?TEXT("回收 ")+Money(G.Refund(*Existing)):FString(TEXT("请选择可回收的自有设施"))):
            Zone?(Valid?FString(Tide::Zones[P.Zone]):FString(TEXT("这块地不能划区"))):Valid?TEXT("投资 ")+Money(Quote.Price)+
            (Quote.Link==1?TEXT("  ·  连接道路"):TEXT("  ·  步行运输")):Quote.Issue;
        double DD=FMath::Min(455.,Len(Info,18)+43.),Left=FMath::Clamp(Mx-DD*.5,16.,W-DD-16.),Top=FMath::Clamp(My+53.,143.,H-214.);
        Round(Left,Top,DD,40,18,Valid?Deep:0x923e31,.96);
        Txt(Info,Left+DD*.5,Top+20,18,Fresh,1,DD-18);
        if(Valid&&!P.Remove&&!Zone&&(Quote.Wood||Quote.Stone))
        {
            Round(Left,Top+41,DD,31,15,Paper);
            Txt(TEXT("使用木料 ")+N(Quote.Wood)+TEXT(" 和石料 ")+N(Quote.Stone)+TEXT(" 抵价"),Left+DD*.5,Top+56,15,Ink,1,DD-15);
        }
    }
}

