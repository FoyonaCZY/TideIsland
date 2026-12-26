#include "HarborRest.h"
#include "IslandClimate.h"
#include "HarborIsle.h"
#include "HarborKit.h"
#include "IslandOutlook.h"
#include "CoastalScene.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Algo/AnyOf.h"

using namespace Harbor;

namespace
{
constexpr int Slots=5,Auto=3,Quick=4,PicW=480,PicH=270,Finer=3;
const TCHAR* SlotNames[Slots]={TEXT("存档 1"),TEXT("存档 2"),TEXT("存档 3"),TEXT("自动存档"),TEXT("快速存档")};
struct FSlotCard {bool Has=false,Backup=false,Read=false;int64 Key=-1;int Island=0,Day=0,People=0,Wallet=0;FString Stamp,Label;int64 When=0;FTISession State;};
struct FShelf {double Looked=-9;FString Folder;FSlotCard Cards[Slots];double Fresh_[Slots]={-9,-9,-9,-9,-9};int Newest=-1;} Shelf;

FString PictureOf(const AIslandCaptain& P,int Slot){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveGames")/(P.SlotName(Slot)+TEXT(".jpg")));}
FString WhenText(const FString& Stamp)
{
    // Saves know month, day and time. Said the way you would say it.
    if(Stamp.Len()<11)return Stamp;
    const int Month=FCString::Atoi(*Stamp.Left(2)),Day=FCString::Atoi(*Stamp.Mid(3,2));const FString Clock_=Stamp.Mid(6);const FDateTime Now=FDateTime::Now(),Last=Now-FTimespan::FromDays(1);
    if(Month==Now.GetMonth()&&Day==Now.GetDay())return TEXT("今天 ")+Clock_;
    if(Month==Last.GetMonth()&&Day==Last.GetDay())return TEXT("昨天 ")+Clock_;
    return FString::Printf(TEXT("%d 月 %d 日 "),Month,Day)+Clock_;
}
int64 Written(const FString& Name){const auto At=IFileManager::Get().GetTimeStamp(*(FPaths::ProjectSavedDir()/TEXT("SaveGames")/Name));return At==FDateTime::MinValue()?0:At.GetTicks();}
void Browse(AHarborHUD& UI)
{
    // Only what has been written since the last look is read again, one file a frame, so the menu opens at once.
    auto& P=*UI.Captain;const FString Folder=P.SlotName(0);if(Shelf.Folder!=Folder){for(auto& C:Shelf.Cards)C=FSlotCard();Shelf.Folder=Folder;Shelf.Looked=-9;}
    const bool Waiting=Algo::AnyOf(Shelf.Cards,[](const FSlotCard& C){return !C.Read;});if(!Waiting&&P.T>=Shelf.Looked&&P.T-Shelf.Looked<.4)return;Shelf.Looked=P.T;
    for(int I=0;I<Slots;++I)
    {
        auto& C=Shelf.Cards[I];const int64 Main=Written(P.SlotName(I)+TEXT(".sav")),Spare=Written(P.SlotName(I)+TEXT("_bak.sav")),Key=Main*3+Spare;if(C.Read&&C.Key==Key)continue;
        C=FSlotCard();C.Read=true;C.Key=Key;C.Has=(Main||Spare)&&Tide::FSim::Peek(P.SlotName(I),C.State,C.Stamp,C.Backup);
        if(C.Has){C.Island=C.State.Local;C.Day=C.State.Day;C.People=C.State.Population();C.Wallet=C.State.Wallet;C.When=C.Backup?Spare:Main;break;}
    }
    Shelf.Newest=-1;for(int I=0;I<Slots;++I)if(Shelf.Cards[I].Has&&(Shelf.Newest<0||Shelf.Cards[I].When>Shelf.Cards[Shelf.Newest].When))Shelf.Newest=I;
}
// ---- the picture
void TownView(const AIslandCaptain& P,FVector2D& Mid,double& Zoom)
{
    FBox2D Town(ForceInit);const auto& L=P.Game.Here();for(const auto& B:L.Places)if(!Tide::IsRoad(B.Kind))Town+=Tide::Pt(B.Cell);
    if(!Town.bIsValid)Town+=P.Game.S.Player;
    Mid=Town.GetCenter();Zoom=FMath::Clamp((Town.GetSize().Size()*.80+3.)*Tide::Unit/1.0411,5000.,14500.);
}
bool Photograph(AIslandCaptain& P,TArray<FColor>& Out)
{
    // From the air, always from the same side, so the slots can be told apart by what has been built.
    if(!FApp::CanEverRender()||!P.Scene||!P.Lens||!P.GetWorld())return false;
    FVector2D Mid;double Zoom;TownView(P,Mid,Zoom);const FRotator R(-37,26,0);const double Reach=Zoom*FMath::Tan(FMath::DegreesToRadians(27.5))/FMath::Tan(FMath::DegreesToRadians(18.));
    FActorSpawnParameters Args;Args.ObjectFlags|=RF_Transient;auto* Eye=P.GetWorld()->SpawnActor<ASceneCapture2D>(FVector::ZeroVector,FRotator::ZeroRotator,Args);if(!Eye)return false;
    auto* Capture=Eye->GetCaptureComponent2D();auto* Film=NewObject<UTextureRenderTarget2D>(Eye);
    Film->ClearColor=FLinearColor::Black;Film->InitCustomFormat(PicW*Finer,PicH*Finer,PF_B8G8R8A8,false);Film->UpdateResourceImmediate(true);
    Capture->TextureTarget=Film;Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->bAlwaysPersistRenderingState=true;Capture->CaptureSource=SCS_FinalColorLDR;
    Capture->FOVAngle=36;Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetAntiAliasing(false);Capture->ShowFlags.SetPostProcessing(true);Capture->PostProcessSettings=P.Lens->PostProcessSettings;Capture->PostProcessBlendWeight=1;
    Eye->SetActorLocationAndRotation(Tide::WorldAt(P.Game.S.Local,Mid,85.)-R.Vector()*Reach,R);
    Capture->CaptureScene();TArray<FColor> Raw;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);
    const bool Read=Film->GameThread_GetRenderTargetResource()->ReadPixels(Raw,Flags)&&Raw.Num()==PicW*PicH*Finer*Finer;Eye->Destroy();if(!Read)return false;
    // The finished picture is written with the gamma of the screen a second time. This takes it off again.
    uint8 Down[256];for(int I=0;I<256;++I)Down[I]=uint8(FMath::RoundToInt(255*FMath::Pow(I/255.,2.2)));
    Out.SetNumUninitialized(PicW*PicH);
    for(int Y=0;Y<PicH;++Y)for(int X=0;X<PicW;++X)
    {
        int Sr=0,Sg=0,Sb=0;for(int J=0;J<Finer;++J)for(int I=0;I<Finer;++I){const FColor& C=Raw[(Y*Finer+J)*PicW*Finer+X*Finer+I];Sr+=C.R;Sg+=C.G;Sb+=C.B;}
        constexpr int N0=Finer*Finer;Out[Y*PicW+X]=FColor(Down[Sr/N0],Down[Sg/N0],Down[Sb/N0],255);
    }
    return true;
}
void Picture_(AHarborHUD& UI,int Slot,double X,double Y,double W,double H)
{
    // The photograph, or for older saves a drawing of the island as it was
    const auto& C=Shelf.Cards[Slot];const FString File=PictureOf(*UI.Captain,Slot);
    bool Coming=false;if(auto* Tex=IFileManager::Get().FileExists(*File)?RoundedPicture(UI,File,18,&Coming):nullptr){UI.Blit(Tex,X,Y,W,H,0,0,PicW,PicH);return;}
    UI.Round(X,Y,W,H,14,Coming?uint32(Soft):0x8fdde0);if(Coming)return;
    if(auto* Tex=IsleThen(UI,C.State,C.State.Local,uint32(C.When/ETimespan::TicksPerSecond)))UI.Blit(Tex,X+(W-H*.98)*.5,Y+H*.01,H*.98,H*.98,0,0,Tex->GetSizeX(),Tex->GetSizeY());
}
void Tag(AHarborHUD& UI,double X,double Y,const FString& Text,uint32 Skin,uint32 Fore,double Alpha=1)
{
    const double W=UI.Len(Text,14,0,true)*1.03+22;UI.Round(X,Y,W,27,13.5,Skin,Alpha);UI.Txt(Text,X+W*.5,Y+13.8,14,Fore,1,0,1,true);
}
void SaveScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;Browse(UI);double X,Y;UI.Frame(X,Y,1200,704,TEXT("存档"),Book,FString());
    constexpr double Gap=16,Inner=1148;const double Cw=(Inner-Gap*2)/3,Ch=348;
    auto Facts=[&](const FSlotCard& C,double A,double U,double W)
    {
        UI.Txt(TEXT("第 ")+N(C.Day)+TEXT(" 天"),A,U,22,Ink,0,0,1,true);UI.Txt(Tens(C.Wallet),A+W,U,18,C.Wallet<0?Red:Amber,2,W*.6,1,true);UI.Icon(Coin,A+W-16-UI.Len(Tens(C.Wallet),18,0,true),U,24);
        UI.Txt(WhenText(C.Stamp),A,U+27,14.5,Muted);UI.Txt(N(C.People),A+W,U+27,14.5,Muted,2);UI.Icon(Friends,A+W-14-UI.Len(N(C.People),14.5),U+26,20,.8);
    };
    for(int I=0;I<Slots;++I)
    {
        FArrive In(UI,1+I,UI.PageSince);const auto& C=Shelf.Cards[I];const bool Wide=I>=3,New=I==Shelf.Newest;
        const double W=Wide?(Inner-Gap)*.5:Cw,H=Wide?220:Ch,A=X+26+(Wide?(I-3)*(W+Gap):I*(Cw+Gap)),U=Y+98+(Wide?Ch+Gap:0);
        const double Pw=Wide?326:Cw-24,Ph=Pw*9/16.;
        const double Over=C.Has?UI.Hover(A+12,U+12,Pw,Ph,TEXT("Read"),I,0,TEXT("读取")):0.,Down=C.Has?UI.Push(TEXT("Read"),I):0.;
        UI.Card(A,U,W,H,20,.5*Over);
        if(C.Has)
        {
            Picture_(UI,I,A+12,U+12-Over*2+Down*2,Pw,Ph);const double Flash=FMath::Clamp(1.-(P.T-Shelf.Fresh_[I])*1.6,0.,1.);if(Flash>0&&P.T>=Shelf.Fresh_[I])UI.Round(A+12,U+12,Pw,Ph,14,White,Flash);
            if(New)Tag(UI,A+W-(Wide?W-Pw:12)-UI.Len(TEXT("最近"),14,0,true)-32,U+22,TEXT("最近"),Gold,0x4a3200);
        }
        else if(!C.Read)UI.Round(A+12,U+12,Pw,Ph,16,Soft);
        else
        {
            UI.Round(A+12,U+12,Pw,Ph,16,Soft);UI.Icon(Wide?int(Clock):int(Picture),A+12+Pw*.5,U+12+Ph*.5,70,.3);
        }
        Tag(UI,A+22,U+22,SlotNames[I],Ink,White,.82);
        if(!Wide)
        {
            const double T=U+12+Ph+26;if(C.Has)Facts(C,A+18,T,W-36);else UI.Txt(TEXT("空"),A+W*.5,T+13,18,Ghost,1,0,1,true);
            const double Half=(W-34)*.5,By=U+H-56;
            if(P.IsPlaying&&C.Has){UI.Button(A+12,By,Half,44,TEXT("保存"),TEXT("SaveAs"),I,0,Neutral);UI.Button(A+22+Half,By,Half,44,TEXT("读取"),TEXT("Read"),I,0,Neutral);}
            else if(P.IsPlaying)UI.Button(A+12,By,W-24,44,TEXT("保存"),TEXT("SaveAs"),I,0,Primary);
            else UI.Button(A+12,By,W-24,44,TEXT("继续"),TEXT("Read"),I,0,New?Primary:Neutral,-1,C.Has);
        }
        else
        {
            const double L=A+Pw+30,Lw=W-Pw-46;
            if(C.Has){UI.Txt(TEXT("第 ")+N(C.Day)+TEXT(" 天"),L,U+34,22,Ink,0,Lw,1,true);UI.Icon(Coin,L+11,U+66,24);UI.Txt(Tens(C.Wallet),L+28,U+66.5,17.5,C.Wallet<0?Red:Amber,0,Lw-28,1,true);UI.Icon(Friends,L+11,U+95,22,.85);UI.Txt(N(C.People),L+28,U+95.5,16,Muted,0,0,1,true);UI.Txt(WhenText(C.Stamp)+(C.Backup?TEXT(" 备份"):TEXT("")),L,U+122,14.5,Muted,0,Lw);}
            else UI.Txt(TEXT("空"),L,U+34,20,Ghost,0,0,1,true);
            const bool Both=I==Quick&&P.IsPlaying;const double Half=(Lw-8)*.5,By=U+H-56;
            if(Both)UI.Button(L,By,Half,44,TEXT("保存"),TEXT("SaveNow"),Quick,0,C.Has?Neutral:Primary);
            UI.Button(Both?L+Half+8:L,By,Both?Half:Lw,44,P.IsPlaying?TEXT("读取"):TEXT("继续"),TEXT("Read"),I,0,!P.IsPlaying&&New?Primary:Neutral,-1,C.Has);
        }
    }
}
// ---- the break
void PauseScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;const auto& S=G.S;Browse(UI);
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;const double In=P.Subtle?1.:Ease((P.T-UI.PageSince)*4.2);
    UI.Mask(4,0,0,UI.W*.62,UI.H,0x0a2430,.46*In);UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Aside"),0,0});
    const double W=400,H=524,X=44-(1-In)*36,Y=(UI.H-H)*.5,Px=X+24,Pw=W-48;UI.Opacity=In;
    UI.Shade(X,Y,W,H,28,.34);UI.Round(X,Y,W,H,28,Fresh,.985);UI.Hit(X,Y,W,H,NAME_None);
    UI.Txt(TEXT("暂停"),Px,Y+48,32,Ink,0,0,1,true);UI.Icon(Tide::SkyIcon(S.Day,S.Weather),X+W-52,Y+48,46);UI.Txt(TEXT("第 ")+N(S.Day)+TEXT(" 天"),X+W-84,Y+49,18,Muted,2,0,1,true);
    int Flow=0;for(int I=0;I<S.Today.Flow.Num();++I)Flow+=S.Today.Flow[I];
    const double Cell=(Pw-20)/3;const FString Values[]={Swing(Flow),N(S.Today.Tourists),S.VisitorBook.Rating?FString::Printf(TEXT("%.1f"),S.VisitorBook.Rating*.1):FString(TEXT("–"))};const int Signs[]={Coin,Friends,Star};const TCHAR* Facts[]={TEXT("今日收支"),TEXT("今日游客"),TEXT("评分")};
    for(int I=0;I<3;++I){const double A=Px+I*(Cell+10);UI.Round(A,Y+88,Cell,76,17,Soft,.85);UI.Icon(Signs[I],A+Cell*.5,Y+112,32);UI.Txt(Values[I],A+Cell*.5,Y+146,18,!I&&Flow<0?Red:Ink,1,Cell-8,1,true);UI.Hit(A,Y+88,Cell,76,NAME_None,0,0,Facts[I]);}
    UI.Button(Px,Y+180,Pw,62,TEXT("继续"),TEXT("Back"),0,0,Primary,PlayOn);
    const auto& Last=Shelf.Newest>=0?Shelf.Cards[Shelf.Newest]:Shelf.Cards[Quick];const bool Just=P.T-Shelf.Fresh_[Quick]<4&&P.T>=Shelf.Fresh_[Quick];
    UI.Round(Px,Y+256,Pw,60,18,Just?Leaf:Soft,Just?1.:.85);UI.Icon(Just?int(Tick):int(Clock),Px+32,Y+286,34);UI.Txt(Last.Has?WhenText(Last.Stamp):FString(TEXT("未保存")),Px+58,Y+286.5,16.5,Just?Pine:Ink,0,Pw-180,1,true);
    UI.Button(Px+Pw-104,Y+265,94,42,TEXT("保存"),TEXT("SaveNow"),Quick,0,Neutral);
    const double Tw=(Pw-30)/4;struct FTile{int Picture;const TCHAR* Name;EPage Page;};const FTile Tiles[]={{Book,TEXT("存档"),EPage::Saves},{Gear,TEXT("设置"),EPage::Settings},{Question,TEXT("帮助"),EPage::Help},{Camera,TEXT("拍照"),EPage::Postcard}};
    for(int I=0;I<4;++I)Tool(UI,Px+I*(Tw+10),Y+330,Tw,80,Tiles[I].Picture,Tiles[I].Name,FString(),TEXT("Page"),int(Tiles[I].Page),0);
    const double Hb=(Pw-10)*.5;UI.Button(Px,Y+428,Hb,50,TEXT("返回标题"),TEXT("Confirm"),6,0,Neutral);UI.Button(Px+Hb+10,Y+428,Hb,50,TEXT("退出游戏"),TEXT("Confirm"),5,0,Neutral);
    UI.Opacity=1;
}
// ---- the end, either one
void Confetti(AHarborHUD& UI,double Age)
{
    if(UI.Captain->Subtle)return;
    static const uint32 Paints[]={0xff7f9d,0xffd24c,0x2fc3b2,0x5fb7f0,0xffffff,0xb48cf0};
    for(int I=0;I<90;++I)
    {
        const double Start=FMath::Frac(I*.618)*2.6,T=Age-Start;if(T<0)continue;const double Fall=FMath::Fmod(T*(84+I%5*22)+I*13.,UI.H+80)-40,X=FMath::Frac(I*.377+.11)*UI.W+FMath::Sin(T*1.7+I)*26;
        const double Turn_=FMath::Abs(FMath::Cos(T*3.1+I)),W=15+I%3*4;UI.Blit(UI.Masks,X-W*.5*Turn_,Fall-5,FMath::Max(1.5,W*Turn_),10,600,90,80,80,Paints[I%6],.95,T*70+I*40);
    }
}
void FinaleScreen(AHarborHUD& UI)
{
    // First place. The town turns slowly behind it, the way it has become.
    using namespace Tide;
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;const double Age=P.T-UI.PageSince,In=P.Subtle?1.:Ease(Age*2.6);
    UI.Mask(4,0,0,UI.W*.66,UI.H,0x0a2430,.5*In);UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});Confetti(UI,Age);
    const double W=470,H=600,X=44-(1-In)*36,Y=(UI.H-H)*.5,Px=X+26,Pw=W-52;UI.Opacity=In;UI.Shade(X,Y,W,H,28,.34);UI.Round(X,Y,W,H,28,Fresh,.985);UI.Hit(X,Y,W,H,NAME_None);
    const double Pop=P.Subtle?1.:Ease((Age-.25)*2.4),Rock=P.Subtle?0.:FMath::Sin(P.T*2.2)*3.;UI.Blit(UI.Icons,X+W*.5-62*Pop,Y+22+62*(1-Pop),124*Pop,124*Pop,Trophy%8*192,Trophy/8*192,192,192,White,1,Rock);
    UI.Txt(TEXT("世界第一"),X+W*.5,Y+174,36,Ink,1,0,1,true);
    UI.Dot(Px+24,Y+240,24,0xcfe6ef);UI.Face(101,Px+24,Y+240,48);const auto Rows=UI.Wrapped(TEXT("排名表我给老乔寄过去了，他没回信。这国家你管得比我强！"),16,Pw-92,5);
    UI.Round(Px+60,Y+208,Pw-60,Rows.Num()*25+22,18,0xe6f4f1);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],Px+76,Y+232+I*25,16,Ink);
    const double Cell=(Pw-12)*.5,U=Y+356;const TCHAR* Facts[]={TEXT("执政天数"),TEXT("累计游客"),TEXT("国民"),TEXT("国库")};const int Values[]={S.Day,S.TotalVisitors,S.Population(),S.Wallet*10};const int Pictures[]={Calendar,Ticket,Friends,Coin};
    for(int I=0;I<4;++I)
    {
        const double A=Px+(I%2)*(Cell+12),V=U+(I/2)*70;UI.Round(A,V,Cell,60,16,Soft,.85);UI.Icon(Pictures[I],A+30,V+30,34);UI.Txt(Facts[I],A+56,V+19,13.5,Muted);UI.Txt(RollCount(UI,uint32(8700+I),Values[I]),A+56,V+41,19,Ink,0,Cell-62,1,true);
    }
    UI.Button(Px,Y+H-84,Pw-132,58,TEXT("继续"),TEXT("Back"),0,0,Primary,PlayOn);UI.PageButton(Px+Pw-120,Y+H-84,120,58,TEXT("拍照"),EPage::Postcard,Camera);UI.Opacity=1;
}
void BrokeScreen(AHarborHUD& UI)
{
    // Out of money: how much is missing, and the ways out with what each of them brings
    using namespace Tide;
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S;const double W=900,H=560;const double X=(UI.W-W)*.5,Y=(UI.H-H)*.5;
    UI.Shade(X,Y,W,H,28,.34);UI.Round(X,Y,W,H,28,Fresh);UI.Hit(X,Y,W,H,NAME_None);
    UI.Icon(Purse,X+74,Y+72,82);UI.Txt(TEXT("财政破产"),X+130,Y+72,34,Ink,0,0,1,true);
    UI.Txt(Tens(S.Wallet),X+W-34,Y+72,36,S.Wallet<0?Red:Ink,2,0,1,true);
    struct FWay {int Picture;const TCHAR* Name;FString Text;const TCHAR* Go;FName Id;int A;bool Able;const TCHAR* Not;};
    const int More=FMath::Max(0,G.Limit()-S.Debt);
    const FWay Ways[]={
        {Harbor::Card,TEXT("贷款"),More?Swing(FMath::Min(600,More)):FString(),TEXT("借款"),TEXT("Bank"),0,More>0,TEXT("已达上限")},
        {Calendar,TEXT("延期"),Swing(FMath::Max(800,500-S.Wallet))+TEXT("  免息 4 天"),TEXT("申请"),TEXT("Bank"),2,!S.Restructure,TEXT("已申请")},
        {Basket,TEXT("出售"),FString(),TEXT("出售物资"),TEXT("Page"),int(EPage::Shop),true,TEXT("")}};
    const double Cell=(W-68-32)/3;
    for(int I=0;I<3;++I)
    {
        FArrive In(UI,1+I,UI.PageSince);const auto& One=Ways[I];const double A=X+34+I*(Cell+16),U=Y+140;UI.Card(A,U,Cell,300,22);UI.Round(A+Cell*.5-58,U+22,116,104,26,One.Able?Ice:Soft);UI.Icon(One.Picture,A+Cell*.5,U+74,80,One.Able?1.:.4);
        UI.Txt(One.Name,A+Cell*.5,U+160,23,One.Able?Ink:Muted,1,0,1,true);UI.Txt(One.Text,A+Cell*.5,U+198,18,Pine,1,Cell-24,1,true);
        UI.Button(A+16,U+238,Cell-32,48,One.Able?FString(One.Go):FString(One.Not),One.Id,One.A,0,One.Able?(I?Neutral:Primary):OnLight,-1,One.Able);
    }
    UI.PageButton(X+34,Y+H-76,(W-84)*.5,50,TEXT("存档"),EPage::Saves,Book);UI.Button(X+50+(W-84)*.5,Y+H-76,(W-84)*.5,50,TEXT("重新开始"),TEXT("Confirm"),8,0,Quiet);
}
// ---- short questions
void AskScreen(AHarborHUD& UI)
{
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;const auto& S=G.S;const int K=FMath::Clamp(P.Confirm,0,9);const auto* B=G.Here().ById(P.Focus);const bool Slot=(K==1||K==2)&&P.Choice>=0&&P.Choice<Slots;
    const TCHAR* Titles[]={TEXT("重新开始"),TEXT("覆盖存档"),TEXT("读取存档"),TEXT("拆除建筑"),TEXT("结束本日"),TEXT("退出游戏"),TEXT("返回标题"),TEXT("开发新岛"),TEXT("重新开始"),TEXT("取消航线")};
    const TCHAR* Go[]={TEXT("确定"),TEXT("覆盖"),TEXT("读取"),TEXT("拆除"),TEXT("结算"),TEXT("退出"),TEXT("返回"),TEXT("开发"),TEXT("确定"),TEXT("取消航线")};
    const int Pictures[]={Turn,Book,Book,Dozer,Lantern,Boat,Cottage,Boat,Turn,Boat};
    FString Info;
    switch(K)
    {
    case 1:break;
    case 2:if(P.IsPlaying)Info=TEXT("未保存进度将会丢失");break;
    case 3:if(B)Info=TEXT("退还 ")+Tens(G.Refund(*B));break;
    case 4:Info=TEXT("预计结余 ")+Swing(Tonight(G).Net());break;
    case 5:case 6:if(P.IsPlaying)Info=TEXT("进度将自动保存");break;
    case 7:Info=FString(Isle[FMath::Clamp(P.Choice,0,int(Islands)-1)])+TEXT("  ")+Swing(-G.Permit(P.Choice));break;
    case 9:break;
    default:Info=TEXT("未保存进度将会丢失");break;
    }
    if(Slot)Browse(UI);
    const bool Shown=Slot&&Shelf.Cards[P.Choice].Has;const double W=Shown?560:480,H=(Shown?486:300)-(Info.IsEmpty()?36:0);double X,Y;X=(UI.W-W)*.5;Y=(UI.H-H)*.5;
    UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Aside"),0,0});UI.Shade(X,Y,W,H,28,.34);UI.Round(X,Y,W,H,28,Fresh);UI.Hit(X,Y,W,H,NAME_None);
    double U=Y+26;
    if(Shown)
    {
        const auto& C=Shelf.Cards[P.Choice];const double Pw=W-52,Ph=214;const FString File=PictureOf(P,P.Choice);
        if(auto* Tex=IFileManager::Get().FileExists(*File)?RoundedPicture(UI,File,18):nullptr)UI.Blit(Tex,X+26,U,Pw,Ph,0,(PicH-PicW*Ph/Pw)*.5,PicW,PicW*Ph/Pw);
        else {UI.Round(X+26,U,Pw,Ph,18,0x8fdde0);if(auto* Drawn=IsleThen(UI,C.State,C.State.Local,uint32(C.When/ETimespan::TicksPerSecond)))UI.Blit(Drawn,X+W*.5-Ph*.5,U,Ph,Ph,0,0,Drawn->GetSizeX(),Drawn->GetSizeY());}
        const FString Line=TEXT("第 ")+N(C.Day)+TEXT(" 天   ")+Tens(C.Wallet)+TEXT("   ")+WhenText(C.Stamp);const double Lw=UI.Len(Line,15,0,true)*1.03+26;UI.Round(X+38,U+Ph-42,Lw,30,15,Ink,.82);UI.Txt(Line,X+38+Lw*.5,U+Ph-26.5,15,White,1,0,1,true);U+=Ph+34;
        UI.Txt(Titles[K],X+W*.5,U,26,Ink,1,W-50,1,true);U+=38;
    }
    else {UI.Icon(Pictures[K],X+W*.5,U+30,72);U+=94;UI.Txt(Titles[K],X+W*.5,U,26,Ink,1,W-50,1,true);U+=38;}
    const auto Rows=UI.Wrapped(Info,16.5,W-90,2);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],X+W*.5,U+I*25,16.5,Muted,1);
    const double Half=(W-64)*.5;UI.Button(X+26,Y+H-78,Half,54,TEXT("取消"),TEXT("Back"),0,0,Neutral);UI.Button(X+38+Half,Y+H-78,Half,54,Go[K],TEXT("Yes"),0,0,K==3||K==8||K==0||K==1?Danger:Primary);
}
}
namespace Harbor
{
void PictureOfTown(AIslandCaptain& P,int Slot)
{
    if(Slot<0||Slot>=Slots)return;
    Shelf.Fresh_[Slot]=P.T;const FString File=PictureOf(P,Slot);TArray<FColor> Small;
    // An old picture next to a new save would be wrong, so without a new one there is none.
    IFileManager::Get().Delete(*File,false,true,true);
    if(Photograph(P,Small))FImageUtils::SaveImageByExtension(*File,FImageView(Small.GetData(),PicW,PicH)); // 12 ms all in all
    if(auto* PC=P.GetWorld()->GetFirstPlayerController())if(auto* UI=Cast<AHarborHUD>(PC->GetHUD()))ForgetPicture(*UI,File);
}
void RestCamera(const AIslandCaptain& P,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    // A slow turn above the roofs, the town in the part the card leaves free.
    static struct {int Epoch=-1;double Since=0,Last=-9;} Turning;if(P.T-Turning.Last>.5||Turning.Epoch!=P.Epoch||P.T<Turning.Last){Turning.Since=P.T;Turning.Epoch=P.Epoch;}Turning.Last=P.T;
    TownView(P,Target,Zoom);Zoom=FMath::Max(6200.,Zoom*1.28);Pitch=-32.;Yaw=P.Game.S.Camera+(P.Subtle?0.:(P.T-Turning.Since)*2.4);
    const double A=FMath::DegreesToRadians(Yaw);Target+=FVector2D(FMath::Sin(A),-FMath::Cos(A))*(Zoom*1.0411/Tide::Unit*.15);
}
bool RestCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;
    if(Id==TEXT("Aside")){P.Back();return true;} // a click next to the card
    if(Id==TEXT("SaveNow")){P.Save(FMath::Clamp(A,0,Slots-1));return true;}
    return false;
}
bool RestPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Pause){PauseScreen(UI);return true;}
    if(Page==EPage::Saves){SaveScreen(UI);return true;}
    if(Page==EPage::Confirm){AskScreen(UI);return true;}
    if(Page==EPage::Ending){FinaleScreen(UI);return true;}
    if(Page==EPage::Failure){BrokeScreen(UI);return true;}
    return false;
}
}
