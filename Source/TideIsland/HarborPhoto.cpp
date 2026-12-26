#include "HarborPhoto.h"
#include "CoastalScene.h"
#include "HarborChat.h"
#include "HarborHUD.h"
#include "IslandCrowd.h"
#include "IslandModules.h"
#include "IslandPhoto.h"
#include "IslandShops.h"
#include "IslandVisitors.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace Harbor;
using Tide::FShot;

namespace Harbor {FFinder Finder;}
namespace
{
// The picture is exactly what the frame shows, sixteen to nine.
struct FFrameBox {double X=0,Y=0,W=0,H=0;};
FFrameBox FrameBox(double W,double H){const double Wide=FMath::Min(W-64,(H-176)*16./9);return {(W-Wide)*.5,30,Wide,Wide*9./16};}
struct FCameraView
{
    FShot Live;double Looked=-9,Flash=0,Born=0;int State=0; // 0 finder, 1 waiting for the picture, 2 print
    int Print=0;double Wait=0;FVector2D Mark=FVector2D::ZeroVector;double MarkSize=0;
    int Feed=0;double FeedSince=0;FFrameBox Box;double Across=1440;
} Lens_;
FDelegateHandle Taking;TArray<FColor> Taken;FIntPoint TakenSize=FIntPoint::ZeroValue;

FString PhotoDir(){return FPaths::ProjectSavedDir()/TEXT("Photos");}
double Roof(int Kind){return Tide::OpenTile(Kind)||Kind==Tide::Beacon||Kind==Tide::Ferris?0:Kind==Tide::Apt||Kind==Tide::Hotel?560:Kind==Tide::Inn||Kind==Tide::School?330:230;}
// Everything the lens can see, with its place in the frame.
FShot Look(const AIslandCaptain& P,double W,double H)
{
    FShot Shot;const auto& G=P.Game;const auto& L=G.Here();const auto Box=FrameBox(W,H);
    const FTransform Cam=P.Lens->GetComponentTransform();const double Half=FMath::Tan(FMath::DegreesToRadians(P.Lens->FieldOfView*.5)),Wide=W/Box.W,Aspect=W/H;
    auto Into=[&](const FVector& World,double& U,double& V,double& Depth)
    {
        const FVector Q=Cam.InverseTransformPositionNoScale(World);Depth=Q.X;if(Q.X<50)return false;
        U=(W*.5*(1+Q.Y/Q.X/Half)-Box.X)/Box.W*2-1;V=(H*.5-W*.5*Q.Z/Q.X/Half-Box.Y)/Box.H*2-1;return FMath::Abs(U)<1.&&FMath::Abs(V)<1.;
    };
    // Somebody behind a house is not in the picture.
    auto Hidden=[&](const FVector& Head)
    {
        const FVector To=(Cam.GetLocation()-Head).GetSafeNormal();const FIntPoint Own=Tide::Cell(FVector2D(Head.X,Head.Y)/Tide::Unit);
        for(int I=1;I<=14;++I)
        {
            const FVector At=Head+To*(I*65.);if(At.Z>560)break;const FVector2D Tile(At.X/Tide::Unit,At.Y/Tide::Unit);const FIntPoint C=Tide::Cell(Tile);
            if(C==Own)continue;const FVector2D Off=Tile-Tide::Pt(C);if(FMath::Max(FMath::Abs(Off.X),FMath::Abs(Off.Y))>.40)continue;
            if(const auto* B=L.At(C);B&&!B->Hours&&Roof(B->Kind)>At.Z)return true;
        }
        return false;
    };
    double U,V,Depth;
    for(const auto& B:L.Places)
    {
        int Subject=Tide::SubStreet;const int Worth=Tide::InterestOf(B.Kind,Subject);if(!Worth||B.Hours)continue;
        const double Tall=B.Kind==Tide::Beacon||B.Kind==Tide::Ferris?420:Tide::OpenTile(B.Kind)?40:170;
        if(!Into(Tide::WorldAt(L.Id,Tide::Pt(B.Cell),Tall),U,V,Depth))continue;
        Tide::FShotItem One;One.Subject=Subject;One.Info=B.Kind;One.U=U;One.V=V;One.Big=(B.Kind==Tide::Ferris?640.:430.)/(Depth*Half*2.)*Wide;One.Worth=Worth+B.Level*3;One.Name=Tide::Plans[B.Kind].Label;Shot.Items.Add(One);
    }
    // People: whoever is drawn, large enough to make out and not behind a wall
    double Su=0,Sv=0,Suu=0;TMap<int64,FVector> Seen;
    if(P.Scene&&P.Scene->Crowd)P.Scene->Crowd->Everybody([&](int64 Key,const FVector& Feet)
    {
        const FVector Head=Feet+FVector(0,0,115);if(Key==UIslandCrowd::Boss()||!Into(Head,U,V,Depth)||150.*Wide/(Depth*Half*2.)<.014||Hidden(Head))return;
        ++Shot.People;Su+=U;Sv+=V;Suu+=U*U;Seen.Add(Key,Head);
    });
    if(Shot.People){Shot.CrowdU=Su/Shot.People;Shot.CrowdV=Sv/Shot.People;Shot.CrowdWide=FMath::Clamp(FMath::Sqrt(FMath::Max(0.,Suu/Shot.People-Shot.CrowdU*Shot.CrowdU))*1.25,.12,1.);}
    for(const auto& R:L.People)if(const auto* Head=Seen.Find(UIslandCrowd::Resident(R.Id)))
    {
        if(!Into(*Head,U,V,Depth))continue;const double Big=150.*Wide/(Depth*Half*2.);if(Big<.045)continue;
        Tide::FShotItem One;One.Subject=Tide::SubPerson;One.Info=R.Id;One.U=U;One.V=V;One.Big=Big*2.6;One.Worth=88+R.Affinity*.1;One.Name=R.Name;Shot.Items.Add(One);
    }
    if(G.S.Happenings.Cat&&L.Id==0)for(const auto& B:L.Places)if(B.Kind==Tide::Kitchen&&!B.Hours)
    {
        const FVector Front=FRotator(0,B.Turn*90.,0).RotateVector(FVector(-232,-168,30));
        if(Into(Tide::WorldAt(0,Tide::Pt(B.Cell),2)+Front,U,V,Depth)&&40.*Wide/(Depth*Half*2.)>.02){Tide::FShotItem One;One.Subject=Tide::SubCat;One.U=U;One.V=V;One.Big=110.*Wide/(Depth*Half*2.);One.Worth=120;One.Name=TEXT("猫");Shot.Items.Add(One);}
        break;
    }
    // Is there water in the picture?
    for(double X:{-.7,0.,.7})for(double Y:{-.7,.1,.7})
    {
        const FVector Dir=Cam.TransformVectorNoScale(FVector(1,X*Half,-Y*Half/Aspect));if(Dir.Z>=-.01)continue;
        const FVector Hit=Cam.GetLocation()+Dir*(-Cam.GetLocation().Z/Dir.Z);Shot.Sea|=Tide::Coast(L.Id,FVector2D(Hit.X,Hit.Y)/Tide::Unit)<-.6;
    }
    return Shot;
}
void Finder_(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& V=Lens_;UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;
    if(P.T-V.Looked>.12){V.Looked=P.T;V.Live=Look(P,UI.W,UI.H);Tide::Judge(P.Game,V.Live);}
    const auto Box=FrameBox(UI.W,UI.H);const double Side=Box.X,Top=Box.Y,W=Box.W,H=Box.H;
    UI.Rect(0,0,UI.W,Top,0x0a1218,.66);UI.Rect(0,Top+H,UI.W,UI.H-Top-H,0x0a1218,.66);UI.Rect(0,Top,Side,H,0x0a1218,.66);UI.Rect(Side+W,Top,UI.W-Side-W,H,0x0a1218,.66);
    for(int I=1;I<3;++I){UI.Rect(Side+W*I/3.,Top,1.4,H,White,.20);UI.Rect(Side,Top+H*I/3.,W,1.4,White,.20);}
    for(double A:{0.,1.})for(double B:{0.,1.}){const double X=Side+W*A,Y=Top+H*B,Sx=A?-1:1,Sy=B?-1:1;UI.Stroke(X,Y,X+Sx*42,Y,4,White,.95);UI.Stroke(X,Y,X,Y+Sy*42,4,White,.95);}
    // What it thinks the picture is about
    if(V.Live.Items.IsValidIndex(V.Live.Main)&&V.Live.Focus>5)
    {
        const auto& One=V.Live.Items[V.Live.Main];const FVector2D To(Box.X+Box.W*(.5+One.U*.5),Box.Y+Box.H*(.5+One.V*.5));const double Size=FMath::Clamp(One.Big*Box.W*.62,70.,420.);
        const double K=P.Subtle||V.MarkSize<=0?1.:1.-FMath::Exp(-UI.Dt*12.);V.Mark=FMath::Lerp(V.Mark,To,K);V.MarkSize=FMath::Lerp(V.MarkSize,Size,K);
        const double R=V.MarkSize*.5;V.Mark.X=FMath::Clamp(V.Mark.X,Box.X+R+8,Box.X+Box.W-R-8);V.Mark.Y=FMath::Clamp(V.Mark.Y,Box.Y+R*.8+8,Box.Y+Box.H-R*.8-46);const uint32 Tint=V.Live.Score>=68?0xffd23f:White;
        for(double A:{-1.,1.})for(double B:{-1.,1.}){const double X=V.Mark.X+A*R,Y=V.Mark.Y+B*R*.8;UI.Stroke(X,Y,X-A*20,Y,3.4,Tint);UI.Stroke(X,Y,X,Y-B*20,3.4,Tint);}
        const FString Name=One.Subject==Tide::SubCrowd?N(V.Live.People)+TEXT(" 人"):One.Subject==Tide::SubSea&&One.Name.IsEmpty()?FString(TEXT("海")):One.Name;
        if(!Name.IsEmpty()){const double Wide=UI.Len(Name,15,0,true)+22;UI.Round(V.Mark.X-Wide*.5,V.Mark.Y+R*.8+10,Wide,27,12,Deep,.72);UI.Txt(Name,V.Mark.X,V.Mark.Y+R*.8+24,15,White,1,0,1,true);}
    }
    else V.MarkSize=0;
    // Hints: the topic, the light, how full it is, how promising
    auto Pill=[&](double X,double Y,int Picture,const FString& Text,bool Good){const double Wide=UI.Len(Text,15.5,0,true)+50;UI.Round(X,Y,Wide,36,16,Good?Gold:Deep,Good?1.:.66);UI.Icon(Picture,X+21,Y+18,24);UI.Txt(Text,X+37,Y+18.5,15.5,Good?0x4a3200:White,0,0,1,true);return Wide+10;};
    double X=Side+16;const double Y=Top+16;
    X+=Pill(X,Y,Harbor::Flame,FString(TEXT("话题 "))+Tide::ThemeText(V.Live.Theme),V.Live.OnTheme);
    X+=Pill(X,Y,V.Live.Mood==Tide::LightNight?int(Lantern):V.Live.Mood>=Tide::LightRain&&V.Live.Mood<=Tide::LightStorm?int(Rain):int(Sun),Tide::LightNames[V.Live.Mood],V.Live.Light>=16);
    if(V.Live.People)X+=Pill(X,Y,Friends,N(V.Live.People),V.Live.People>=5);
    if(V.Live.Stale)Pill(X,Y,Warn,TEXT("重复角度"),false);
    // Shutter
    const double Cx=UI.W*.5,Cy=UI.H-(UI.H-Top-H)*.5,A=UI.Hover(Cx-42,Cy-42,84,84,TEXT("Shutter"),0);
    UI.Dot(Cx,Cy,42,White,.95);UI.Dot(Cx,Cy,36,0x0f171d);UI.Dot(Cx,Cy,31-A*2,Coral);UI.Icon(Harbor::Camera,Cx,Cy,34);
    UI.Txt(TEXT("空格"),Cx+60,Cy-9,17,White,0,0,1,true);UI.Txt(TEXT("WASD 移动  QE 旋转  RF 俯仰  滚轮 缩放"),Cx+60,Cy+15,14,0xc9d5dc);
    UI.PageButton(Side,Cy-22,118,44,TEXT("动态"),EPage::Album,-1,OnDark);
    UI.Button(Side+128,Cy-22,92,44,TEXT("退出"),TEXT("Back"),0,0,OnDark);
    const double Bar=190,Bx=UI.W-Side-Bar;UI.Txt(TEXT("评分"),Bx,Cy-14,14,0xc9d5dc);UI.Txt(N(V.Live.Score),Bx+Bar,Cy-14,17,V.Live.Score>=68?0xffd23f:White,2,0,1,true);UI.Meter(Bx,Cy+4,Bar,8,V.Live.Score*.01,V.Live.Score>=68?Gold:V.Live.Score>=48?Jade:Ghost,Petrol);
}
void DrawPhoto(AHarborHUD& UI,const FTIPhoto& Photo,double X,double Y,double W,double H)
{
    UI.Round(X,Y,W,H,10,0x2b3d49);
    if(auto* Tex=UI.FromFile(PhotoDir()/Photo.File))UI.Blit(Tex,X,Y,W,H,0,0,Tex->GetSizeX(),Tex->GetSizeY());
    else {UI.Icon(Picture,X+W*.5,Y+H*.42,H*.42);}
}
void PrintScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& V=Lens_;const auto& G=P.Game;
    const auto* Photo=G.S.Album.Photos.FindByPredicate([&](const auto& One){return One.Id==V.Print;});if(!Photo){V.State=0;return;}
    UI.Opacity=1;UI.ShiftX=UI.ShiftY=0;UI.Rect(0,0,UI.W,UI.H,0x0f2029,.55);UI.Hits.Add({0,0,UI.W,UI.H,NAME_None,0,0});
    const double Age=P.T-V.Born,In=P.Subtle?1.:1.-FMath::Pow(1.-FMath::Clamp(Age*2.6,0.,1.),3.);
    const double W=720,H=W*9/16,X=(UI.W-W)*.5-150,Y=(UI.H-H)*.5-46+(1.-In)*-340;
    // The print
    UI.Shade(X-18,Y-18,W+36,H+104,14,.45);UI.Round(X-18,Y-18,W+36,H+104,10,0xfdfcf8);
    DrawPhoto(UI,*Photo,X,Y,W,H);if(Age<1.1&&!P.Subtle)UI.Rect(X,Y,W,H,0xf4f1e6,FMath::Clamp(1.05-Age,0.,1.)); // it develops
    UI.Txt(UI.Cut(Tide::PhotoCaption(*Photo),20,W-150),X+4,Y+H+34,20,Ink,0,W-140);UI.Txt(TEXT("第 ")+N(Photo->Day)+TEXT(" 天"),X+W-4,Y+H+34,15,Muted,2);
    // What it is worth
    const double Px=X+W+44,Pw=300;UI.Shade(Px,Y-18,Pw,H+104,24,.4);UI.Round(Px,Y-18,Pw,H+104,24,Fresh);
    const double Show=P.Subtle?1.:FMath::Clamp((Age-.5)*1.4,0.,1.);
    UI.Txt(N(FMath::RoundToInt(Photo->Score*Show)),Px+Pw*.5-12,Y+44,64,Photo->Score>=68?Amber:Ink,1,0,1,true);UI.Txt(TEXT(""),Px+Pw*.5+42,Y+56,18,Muted);
    UI.Rating(Px+Pw*.5-64,Y+92,25,Photo->Score*.05*Show);
    const auto& Shot=V.Live;const TCHAR* Names[]={TEXT("主体"),TEXT("构图"),TEXT("光线"),TEXT("人气"),TEXT("话题")};const int Got[]={Shot.Focus,Shot.Frame,Shot.Light,Shot.Life,Shot.Bonus},Most[]={40,25,20,10,15};
    for(int I=0;I<5;++I){const double U=Y+136+I*37;UI.Txt(Names[I],Px+24,U,15,Muted);UI.Meter(Px+116,U-4,116,8,Got[I]/double(Most[I])*Show,Got[I]*2>=Most[I]?Jade:Gold,Rule);UI.Txt(N(Got[I]),Px+Pw-22,U,16,Ink,2,0,1,true);}
    if(Shot.Stale)UI.Txt(TEXT("重复角度 −25"),Px+24,Y+322,14,Red);
    UI.Button(Px+22,Y+H-56,Pw-44,48,TEXT("发布"),TEXT("PhotoPost"),Photo->Id,0,Primary,Megaphone);
    UI.Button(Px+22,Y+H,124,42,TEXT("保存"),TEXT("PhotoAgain"),0,0,OnLight);UI.Button(Px+Pw-146,Y+H,124,42,TEXT("重拍"),TEXT("PhotoDrop"),Photo->Id,0,OnLight);
}
void FeedScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& Book=G.S.Album;auto& V=Lens_;
    const auto S=PhoneApp(UI,0xf6f8f9);
    TArray<const FTIPhoto*> Posts;for(const auto& One:Book.Photos)Posts.Add(&One);
    P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,Posts.Num()-1));
    if(Posts.IsEmpty())
    {
        UI.Icon(Harbor::Camera,S.X+S.W*.5,S.Y+S.H*.40,120);
    }
    else
    {
        const auto& Photo=*Posts[P.Scroll];if(V.Feed!=Photo.Id){V.Feed=Photo.Id;V.FeedSince=P.T;}
        const double Age=P.Subtle?99.:P.T-V.FeedSince;double Y=S.Y+104;const double X=S.X+18,W=S.W-36;
        UI.Dot(X+21,Y+21,21,Sea);UI.Txt(G.S.Nation.Name.IsEmpty()?FString(TEXT("潮")):G.S.Nation.Name.Left(1),X+21,Y+21.5,20,White,1,0,1,true);UI.Txt(G.S.Nation.Name.IsEmpty()?FString(TEXT("潮汐国")):G.S.Nation.Name,X+52,Y+13,17,Ink,0,0,1,true);
        UI.Txt(TEXT("第 ")+N(Photo.Day)+TEXT(" 天  ")+FString::Printf(TEXT("%d:%02d"),Photo.Minute/60,Photo.Minute%60)+(Photo.Posted?TEXT(""):TEXT("  草稿")),X+52,Y+32,13,Muted);Y+=52;
        const auto Text=UI.Wrapped(Tide::PhotoCaption(Photo),16.5,W,2);for(const auto& Line:Text){UI.Txt(Line,X+2,Y+11,16.5,Ink);Y+=24;}Y+=6;
        const double Ph=W*9/16;DrawPhoto(UI,Photo,X,Y,W,Ph);Y+=Ph+12;
        if(Photo.Posted)
        {
            const double Count=FMath::Clamp(Age*1.1,0.,1.);const int Likes=FMath::RoundToInt(Photo.Likes*(1.-FMath::Pow(1.-Count,3.)));
            UI.Icon(Heart,X+13,Y+13,25+(Count<1?3*FMath::Sin(P.T*16):0));UI.Txt(N(Likes),X+31,Y+13.5,17,Ink,0,0,1,true);
            if(Photo.Fame)UI.Chip(X+W-84,Y,84,TEXT("人气 +")+N(Photo.Fame),Butter,0x8a5a00,27);Y+=36;
            const auto Said=Tide::Remarks(G,Photo);
            for(int I=0;I<Said.Num();++I)
            {
                const double In=FMath::Clamp((Age-.9-I*.75)*4.,0.,1.);if(In<=0)break;
                const auto Lines=UI.Wrapped(Said[I].Text,15,W-56,2);const double Tall=26+Lines.Num()*20.;if(Y+Tall>S.Y+S.H-84)break;
                const double U=Y+(1.-In)*10;UI.Dot(X+16,U+17,15,0xdceff2,In);UI.Face(Said[I].Face,X+16,U+17,31,In);
                UI.Txt(Said[I].Name,X+42,U+9,13,Muted,0,0,In,true);for(int K=0;K<Lines.Num();++K)UI.Txt(Lines[K],X+42,U+28+K*20,15,Ink,0,0,In);Y+=Tall+5;
            }
        }
        else {UI.Button(X,Y+4,W*.62,42,TEXT("发布"),TEXT("PhotoPost"),Photo.Id,0,Primary,Megaphone);UI.Button(X+W*.62+10,Y+4,W*.38-10,42,TEXT("删除"),TEXT("PhotoDrop"),Photo.Id,0,OnLight);}
        UI.Button(X,S.Y+S.H-66,84,40,TEXT("上一张"),TEXT("Scroll"),-1,0,OnLight,-1,P.Scroll>0);UI.Button(X+W-84,S.Y+S.H-66,84,40,TEXT("下一张"),TEXT("Scroll"),1,0,OnLight,-1,P.Scroll<Posts.Num()-1);
    }
    {
        const double Cx=S.X+S.W*.5,Cy=S.Y+S.H-46,A=UI.Hover(Cx-29,Cy-29,58,58,TEXT("Page"),int(EPage::Postcard),0,TEXT("拍照   F2"));
        UI.Shade(Cx-28,Cy-28,56,56,28,.24);UI.Dot(Cx,Cy,28+A*2,Coral);UI.Icon(Harbor::Camera,Cx,Cy,36);
    }
    PhoneHeader(UI,S,FString(TEXT("动态")),0xf6f8f9);
}
void Develop(AIslandCaptain& P)
{
    // Shrinks the frame to something an album can hold, saves it and shows the print.
    auto& V=Lens_;const FIntPoint Size=TakenSize;TArray<FColor> Small;const int W=960,H=540;Small.SetNumUninitialized(W*H);
    const double K=Size.X/FMath::Max(1.,V.Across);const int Ox=FMath::Clamp(int(V.Box.X*K),0,Size.X-2),Oy=FMath::Clamp(int(V.Box.Y*K),0,Size.Y-2),Cw=FMath::Clamp(int(V.Box.W*K),1,Size.X-Ox),Ch=FMath::Clamp(int(V.Box.H*K),1,Size.Y-Oy);
    for(int Y=0;Y<H;++Y)for(int X=0;X<W;++X)
    {
        const int X0=Ox+X*Cw/W,X1=FMath::Max(X0+1,Ox+(X+1)*Cw/W),Y0=Oy+Y*Ch/H,Y1=FMath::Max(Y0+1,Oy+(Y+1)*Ch/H);int R=0,G=0,B=0,Sum=0;
        for(int J=Y0;J<Y1&&J<Size.Y;++J)for(int I=X0;I<X1&&I<Size.X;++I){const FColor& C=Taken[J*Size.X+I];R+=C.R;G+=C.G;B+=C.B;++Sum;}
        Sum=FMath::Max(1,Sum);Small[Y*W+X]=FColor(uint8(R/Sum),uint8(G/Sum),uint8(B/Sum),255);
    }
    IFileManager::Get().MakeDirectory(*PhotoDir(),true);
    const FString File=FString::Printf(TEXT("%s-%03d.jpg"),*FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")),P.Game.S.Album.Next);
    FImageUtils::SaveImageByExtension(*(PhotoDir()/File),FImageView(Small.GetData(),W,H));
    V.Print=Tide::KeepPhoto(P.Game,V.Live,File).Id;V.State=2;V.Born=P.T;Taken.Reset();
}
}
namespace Harbor
{
void PhotoFile(AHarborHUD& UI,const FString& File,double X,double Y,double W,double H,bool Upside)
{
    UI.Rect(X,Y,W,H,0x2b3d49);auto* Tex=UI.FromFile(PhotoDir()/File);if(!Tex){UI.Icon(Picture,X+W*.5,Y+H*.5,H*.5);return;}
    // The middle of the picture in the shape that is asked for
    const double Tw=Tex->GetSizeX(),Th=Tex->GetSizeY(),K=FMath::Min(Tw/W,Th/H);UI.Blit(Tex,X,Y,W,H,(Tw-W*K)*.5,(Th-H*K)*.5,W*K,H*K,0xffffff,1,Upside?180:0);
}
FString KeepPhotoFile(const FString& File,const FString& As)
{
    return IFileManager::Get().Copy(*(PhotoDir()/As),*(PhotoDir()/File))==COPY_OK?As:File;
}
bool PhotoPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Postcard)
    {
        if(Finder.Hide)return true;
        if(Lens_.State==2)PrintScreen(UI);else Finder_(UI);
        if(Lens_.Flash>0)UI.Rect(0,0,UI.W,UI.H,White,FMath::Min(1.,Lens_.Flash));
        return true;
    }
    if(Page==EPage::Album){FeedScreen(UI);return true;}
    return false;
}
bool PhotoCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;auto& G=P.Game;auto& V=Lens_;
    if(Id==TEXT("Snap")||Id==TEXT("Shutter"))
    {
        if(P.Page!=EPage::Postcard||V.State)return true;
        auto* UI=P.GetWorld()->GetFirstPlayerController()?Cast<AHarborHUD>(P.GetWorld()->GetFirstPlayerController()->GetHUD()):nullptr;
        V.Live=Look(P,UI?UI->W:1440.,UI?UI->H:810.);Tide::Judge(G,V.Live);V.Box=FrameBox(UI?UI->W:1440.,UI?UI->H:810.);V.Across=UI?UI->W:1440.;
        // One frame without the interface, then the shutter closes.
        Finder.Hide=true;V.State=1;V.Wait=0;Taken.Reset();
        if(auto* Client=P.GetWorld()->GetGameViewport())
        {
            Client->OnScreenshotCaptured().Remove(Taking);
            Taking=Client->OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Colors){if(!Finder.Hide)return;TakenSize={W,H};Taken=Colors;});
            FScreenshotRequest::RequestScreenshot(false);
        }
        P.Sfx(1);return true;
    }
    if(Id==TEXT("PhotoAgain")){V.State=0;return true;}
    if(Id==TEXT("PhotoDrop"))
    {
        if(const auto* Old=G.S.Album.Photos.FindByPredicate([&](const auto& One){return One.Id==A;});Old&&!Old->File.IsEmpty())IFileManager::Get().Delete(*(PhotoDir()/Old->File),false,false,true);
        Tide::DropPhoto(G,A);V.State=0;return true;
    }
    if(Id==TEXT("PhotoPost")){if(Tide::PostPhoto(G,A)){P.Sfx(8);V.State=0;V.Feed=0;P.Show(EPage::Album);P.Scroll=FMath::Max(0,G.S.Album.Photos.IndexOfByPredicate([&](const auto& One){return One.Id==A;}));}return true;}
    return false;
}
void PhotoTick(AIslandCaptain& P,float Dt)
{
    auto& V=Lens_;static EPage Before=EPage::Title;
    if(P.Page==EPage::Postcard&&Before!=EPage::Postcard)
    {
        V=FCameraView();Finder.Hide=false;Finder.At=P.Game.S.Player;Finder.Yaw=P.Game.S.Camera;Finder.Pitch=-31;Finder.Zoom=FMath::Clamp(P.Game.S.Zoom*.72,1500.,5200.);
    }
    if(P.Page!=EPage::Postcard&&Before==EPage::Postcard)
    {
        Finder.Hide=false;if(auto* Client=P.GetWorld()->GetGameViewport())Client->OnScreenshotCaptured().Remove(Taking);
    }
    Before=P.Page;V.Flash=FMath::Max(0.,V.Flash-Dt*3.2);
    if(P.Page!=EPage::Postcard||V.State!=1)return;
    V.Wait+=Dt;
    if(Taken.Num()&&TakenSize.X>0&&Taken.Num()>=TakenSize.X*TakenSize.Y)
    {
        Finder.Hide=false;if(auto* Client=P.GetWorld()->GetGameViewport())Client->OnScreenshotCaptured().Remove(Taking);
        V.Flash=P.Subtle?.5:1.25;Develop(P);P.Sfx(SfxShutter);
    }
    else if(V.Wait>1.5){Finder.Hide=false;V.State=0;P.Game.Fail(TEXT("拍照失败"));}
}
bool PhotoLauncher(const Tide::FSim&,Tide::FLauncher& Out)
{
    Out.Icon=Harbor::Camera;Out.Label=TEXT("动态");Out.Page=EPage::Album;Out.Tab=0;Out.Badge=0;return true;
}
}
