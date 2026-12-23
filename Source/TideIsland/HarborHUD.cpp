#include "HarborHUD.h"
#include "TideIsland.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace Harbor;
static FLinearColor HarborColor(uint32 Value,double Alpha)
{
    FLinearColor Col=FLinearColor::FromSRGBColor(FColor(uint8(Value>>16),uint8(Value>>8),uint8(Value),255));
    Col.A=float(FMath::Clamp(Alpha,0.,1.));return Col;
}
void AHarborHUD::BeginPlay()
{
    Super::BeginPlay();
    FString Path=FPaths::ProjectContentDir()/TEXT("Island");
    auto Load=[&](const FString& Stem)
    {
        const FString File=Path/(Stem+TEXT(".png"));
        if(!FPaths::FileExists(File))return static_cast<UTexture2D*>(nullptr);
        auto* Tex=FImageUtils::ImportFileAsTexture2D(File);
        if(Tex){Tex->NeverStream=true;Tex->Filter=TF_Bilinear;Tex->AddressX=TA_Clamp;Tex->AddressY=TA_Clamp;Tex->UpdateResource();}
        return Tex;
    };
    Masks=Load(TEXT("Masks"));Icons=Load(TEXT("Icons"));Cover=Load(TEXT("Title"));
    GoodsSheet=Load(TEXT("Goods"));Blueprints=Load(TEXT("Buildings"));Portraits=Load(TEXT("Portraits"));Wardrobe=Load(TEXT("Wardrobe"));
    TArray<FString> Map;
    FFileHelper::LoadFileToStringArray(Map,*(Path/TEXT("Text.map")));
    for(auto& Line:Map)
    {
        TArray<FString> Values;Line.ParseIntoArrayWS(Values);
        if(Values.Num()!=9)continue;
        int D[9];for(int k=0;k<9;k++)D[k]=FCString::Atoi(*Values[k]);
        Letters.Add(D[0],{D[1],D[2],D[3],D[4],D[5],D[6],D[7],D[8]});
        while(FontPages.Num()<=D[1])FontPages.Add(Load(FString::Printf(TEXT("Text%d"),FontPages.Num())));
    }
    UE_LOG(LogTideIsland,Display,TEXT("Harbor typography: %d glyphs / %d sheets | logo=%d icons=%d goods=%d buildings=%d portraits=%d"),Letters.Num(),FontPages.Num(),Cover?1:0,Icons?1:0,GoodsSheet?1:0,Blueprints?1:0,Portraits?1:0);
}
void AHarborHUD::Blit(UTexture2D* Tex,double X,double Y,double Width,double Height,double U,double V,double UW,double VH,uint32 Tint,double Alpha,double Rot)
{
    if(!Tex||!Tex->GetResource()||Width<=0||Height<=0||Opacity*Alpha<.004)return;
    const double Tx=Tex->GetSizeX(),Ty=Tex->GetSizeY();
    FCanvasTileItem Item({(X+ShiftX)*Sc,(Y+ShiftY)*Sc},Tex->GetResource(),{Width*Sc,Height*Sc},{U/Tx,V/Ty},{(U+UW)/Tx,(V+VH)/Ty},HarborColor(Tint,Opacity*Alpha));
    Item.BlendMode=SE_BLEND_Translucent;
    if(Rot!=0){Item.Rotation=FRotator(0,Rot,0);Item.PivotPoint=FVector2D(.5,.5);}
    Canvas->DrawItem(Item);
}
void AHarborHUD::Rect(double X,double Y,double Width,double Height,uint32 Tint,double Alpha)
{
    if(Width<=0||Height<=0||Opacity*Alpha<.004)return;
    FCanvasTileItem Item({(X+ShiftX)*Sc,(Y+ShiftY)*Sc},{Width*Sc,Height*Sc},HarborColor(Tint,Alpha*Opacity));
    Item.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Item);
}
void AHarborHUD::Mask(int I,double X,double Y,double Width,double Height,uint32 Tint,double Alpha)
{
    Blit(Masks,X,Y,Width,Height,I%4*256+1,I/4*256+1,254,254,Tint,Alpha);
}
void AHarborHUD::Round(double X,double Y,double Width,double Height,double Radius,uint32 Tint,double Alpha)
{
    if(!Masks||Radius<=1.){Rect(X,Y,Width,Height,Tint,Alpha);return;}
    if(Width<=0||Height<=0)return;
    double R=FMath::Min3(Width*.5,Height*.5,Radius);
    double A[]={X,X+R,X+Width-R,X+Width};
    double B[]={Y,Y+R,Y+Height-R,Y+Height};
    double U[]={4.,58.,198.,252.};
    for(int x=0;x<3;++x)for(int y=0;y<3;++y)
        Blit(Masks,A[x],B[y],A[x+1]-A[x],B[y+1]-B[y],U[x],U[y],U[x+1]-U[x],U[y+1]-U[y],Tint,Alpha);
}
void AHarborHUD::Shade(double X,double Y,double Width,double Height,double Radius,double Alpha)
{
    double R=FMath::Min3(Width*.49,Height*.49,Radius+5);
    double A[]={X-16,X+R,X+Width-R,X+Width+16};
    double B[]={Y-11,Y+R+5,Y+Height-R+5,Y+Height+21};
    double U[]={1.,94.,162.,255.};
    for(int x=0;x<3;x++)for(int y=0;y<3;y++)
        Blit(Masks,A[x],B[y],A[x+1]-A[x],B[y+1]-B[y],256+U[x],U[y],U[x+1]-U[x],U[y+1]-U[y],0x132d32,Alpha);
}
void AHarborHUD::Box(double X,double Y,double Width,double Height,double Radius,uint32 Tint,double Alpha)
{
    Shade(X,Y,Width,Height,Radius,.32*Alpha);
    Round(X,Y+3,Width,Height,Radius,Tint==Paper?0xd1ab72:Deep,Alpha);
    Round(X,Y,Width,Height,Radius,Tint,Alpha);
}
void AHarborHUD::Dot(double X,double Y,double R,uint32 Tint,double Alpha){Blit(Masks,X-R,Y-R,2*R,2*R,516,4,248,248,Tint,Alpha);}
void AHarborHUD::Stroke(double X,double Y,double XX,double YY,double Thick,uint32 Tint,double Alpha)
{
    Canvas->K2_DrawLine({(X+ShiftX)*Sc,(Y+ShiftY)*Sc},{(XX+ShiftX)*Sc,(YY+ShiftY)*Sc},float(Thick*Sc),HarborColor(Tint,Alpha*Opacity));
}
void AHarborHUD::Icon(int Id,double X,double Y,double Size,double Alpha,double Rot)
{
    if(Id>=0)Blit(Icons,X-Size*.5,Y-Size*.5,Size,Size,Id%12*144,Id/12*144,144,144,White,Alpha,Rot);
}
void AHarborHUD::Good(int Id,double X,double Y,double Size,double Alpha)
{
    if(Id>=0)Blit(GoodsSheet,X-Size*.5,Y-Size*.5,Size,Size,Id%12*144,Id/12*144,144,144,White,Alpha);
}
void AHarborHUD::Drawing(int Id,double X,double Y,double Size,double Alpha)
{
    if(Blueprints){Blit(Blueprints,X-Size*.5,Y-Size*.5,Size,Size,Id%7*256,Id/7*256,256,256,White,Alpha);return;}
    int IconId=Hammer;
    if(Id==Tide::Road||Id==Tide::Stop||Id==Tide::Lamp)IconId=Helm;
    else if(Id==Tide::Garden||Id==Tide::Grove||Id==Tide::Park)IconId=Leaflet;
    else if(Id==Tide::Home||Id==Tide::Apt)IconId=Cottage;
    else if(Id==Tide::Market||Id==Tide::Cafe||Id==Tide::Bakery)IconId=Basket;
    else if(Id==Tide::Warehouse||Id==Tide::Recycle)IconId=Pack;
    else if(Id==Tide::Farm||Id==Tide::Field||Id==Tide::Coop||Id==Tide::Ranch||Id==Tide::Orchard||Id==Tide::Hive)IconId=Grain;
    else if(Id==Tide::Fishery||Id==Tide::Pier||Id==Tide::Station)IconId=Boat;
    else if(Id==Tide::Well||Id==Tide::Fountain||Id==Tide::Clinic)IconId=Pot;
    else if(Id==Tide::Inn||Id==Tide::Camp||Id==Tide::Beach)IconId=Sun;
    Icon(IconId,X,Y,Size,Alpha);
}
void AHarborHUD::Face(int Id,double X,double Y,double Size,double Alpha)
{
    Id=FMath::Clamp(Id,0,Tide::PortraitVariants-1);
    if(Portraits)Blit(Portraits,X-Size*.5,Y-Size*.5,Size,Size,Id%8*192,Id/8*192,192,192,White,Alpha);
    else Icon(Resident,X,Y,Size,Alpha);
}
double AHarborHUD::Len(const FString& Text,double Size,double Spacing)const
{
    double X=0;
    for(int i=0;i<Text.Len();i++)
    {
        const auto* G=Letters.Find(int(Text[i]));
        X+=Size*((G?G->Advance:Text[i]==' '?17:56)/56.)+Spacing;
    }
    return FMath::Max(0.,X-Spacing);
}
double AHarborHUD::Txt(const FString& Text,double X,double CY,double Size,uint32 Tint,int Align,double MaxWidth,double Alpha,bool Bold,double Spacing)
{
    if(Text.IsEmpty())return 0;
    if(Text.Contains(TEXT("\n"))||Text.Contains(TEXT("\r")))
    {
        const FString Clean=Text.Replace(TEXT("\r"),TEXT("")).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\t"),TEXT("  "));
        return Txt(Clean,X,CY,Size,Tint,Align,MaxWidth,Alpha,Bold,Spacing);
    }
    double Actual=Len(Text,Size,Spacing);
    if(MaxWidth>0&&Actual>MaxWidth){Size*=MaxWidth/Actual;Spacing*=MaxWidth/Actual;Actual=MaxWidth;}
    double CursorX=X-Actual*Align*.5;
    if(FontPages.IsEmpty()||!FontPages[0]||Letters.IsEmpty())
    {
        if(GEngine)
        {
            FCanvasTextItem Fallback({(CursorX+ShiftX)*Sc,(CY+ShiftY-Size*.5)*Sc},FText::FromString(Text),GEngine->GetMediumFont(),HarborColor(Tint,Opacity*Alpha));
            Fallback.Scale=FVector2D(Size*Sc/13.,Size*Sc/13.);Canvas->DrawItem(Fallback);
        }
        return Actual;
    }
    double A=Size/56.;
    for(int k=0;k<Text.Len();k++)
    {
        int Code=Text[k];
        if(Code==32||Code==0x3000){CursorX+=(Code==32?17:56)*A+Spacing;continue;}
        const auto* G=Letters.Find(Code);
        if(!G)
        {
            if(!Missing.Contains(Code)){Missing.Add(Code);UE_LOG(LogTideIsland,Warning,TEXT("Missing glyph %04x"),Code);}
            G=Letters.Find(63);
        }
        if(!G)continue;
        auto* Texture=FontPages[G->Page].Get();
        double L=CursorX+(G->DX-1)*A,Top=CY+(G->DY-1)*A;
        double WW=(G->W+2)*A,HH=(G->H+2)*A;
        Blit(Texture,L,Top,WW,HH,G->X-1,G->Y-1,G->W+2,G->H+2,Tint,Alpha);
        if(Bold)Blit(Texture,L+.57,Top,WW,HH,G->X-1,G->Y-1,G->W+2,G->H+2,Tint,Alpha*.78);
        CursorX+=G->Advance*A+Spacing;
    }
    return Actual;
}
double AHarborHUD::Lines(const FString& Text,double X,double CY,double Size,double Wrap,uint32 Tint,double Gap,int Limit,int Align)
{
    FString Buf;
    int Row=0;
    for(int i=0;i<Text.Len();i++)
    {
        if(Text[i]=='\n'||(Len(Buf+FString::Chr(Text[i]),Size)>Wrap&&Buf.Len()&&FCString::Strchr(TEXT("，。！？、；”」）"),Text[i])==nullptr))
        {
            if(Row==Limit-1){Buf+=TEXT("…");break;}
            Txt(Buf,X,CY+Size*Row++*Gap,Size,Tint,Align,Wrap);
            Buf.Empty();
        }
        if(Text[i]!='\n'&&(Buf.Len()||Text[i]!=' '))Buf.AppendChar(Text[i]);
    }
    if(Buf.Len())Txt(Buf,X,CY+Size*Row++*Gap,Size,Tint,Align,Wrap);
    return Size*Row*Gap;
}
void AHarborHUD::Meter(double X,double Y,double Width,double Height,double Fill,uint32 Fore,uint32 Back)
{
    Round(X,Y,Width,Height,Height*.5,Back);
    if(Fill>0)Round(X,Y,Width*FMath::Min(1.,Fill),Height,Height*.5,Fore);
}
bool AHarborHUD::Hit(double X,double Y,double Width,double Height,FName Id,int A,int B,FString Help)
{
    FTideHit V={X+ShiftX,Y+ShiftY,Width,Height,Id,A,B};Hits.Add(V);
    bool Active=V.Inside(Mx,My);
    if(Active&&!Help.IsEmpty()){Tip=Help;TipX=V.X+V.W*.5;TipY=V.Y-12;}
    return Active;
}
double AHarborHUD::Hover(double X,double Y,double Width,double Height,FName Id,int A,int B,FString Help)
{
    bool Active=Hit(X,Y,Width,Height,Id,A,B,Help);
    auto K=HashCombine(GetTypeHash(Id),GetTypeHash(A*12347+B*2741+int(Captain->Page)*413));
    double& V=Motion.FindOrAdd(K);
    V=FMath::FInterpConstantTo(V,Active?1.:0.,Dt,10.);
    return Captain->Subtle?double(Active):V;
}
bool AHarborHUD::Find(FName Id,int Param,FVector2D& Pixel)const
{
    for(auto& V:Hits)if(V.Id==Id&&V.A==Param){Pixel={(V.X+V.W*.5)*Sc,(V.Y+V.H*.5)*Sc};return true;}
    return false;
}
bool AHarborHUD::Over()const
{
    if(!Captain)return false;
    for(int i=Hits.Num()-1;i>=0;--i)if(Hits[i].Inside(Captain->Cursor.X/Sc,Captain->Cursor.Y/Sc))return true;
    return !Captain->Planning()&&Captain->Page!=EPage::Play;
}
bool AHarborHUD::Click()
{
    if(!Captain||Captain->Page!=DrawnPage)return false;
    for(int i=Hits.Num()-1;i>=0;--i)if(Hits[i].Inside(Captain->Cursor.X/Sc,Captain->Cursor.Y/Sc))
    {
        const auto V=Hits[i];if(V.Id!=NAME_None)Captain->Command(V.Id,V.A,V.B);return true;
    }
    if(Captain->Page==EPage::Play||Captain->Planning())return Captain->ClickGame(Captain->Cursor.X,Captain->Cursor.Y);
    return true;
}
void AHarborHUD::Button(double X,double Y,double Width,double Height,const FString& Label,FName Id,int A,int B,int Style,int IconId,bool Active,FString Help)
{
    if(!Active)Id=NAME_None;
    double Hovered=Active?Hover(X,Y,Width,Height,Id,A,B,Help):double(Hit(X,Y,Width,Height,Id,A,B,Help))*.05;
    double Top=Y-2*Hovered,Mid=Top+Height*.5,R=FMath::Min(Height*.43,16.);
    uint32 Bg=Style==Primary?Sea:Style==Danger?Red:Style==Special?Gold:Style==OnDark?Petrol:Style==Selected?0xc3e1cb:Style==SoftDark?Deep:Style==OnLight?Soft:Fresh;
    uint32 Fg=Style==Primary||Style==Danger||Style==OnDark||Style==SoftDark?Fresh:Style==Selected?0x10594e:Ink;
    if(!Active){Bg=Style==OnDark?Petrol:0xebe2ce;Fg=Style==OnDark?0x89a6a1:0x978f78;}
    if(Style!=Quiet)
    {
        if(Style!=OnLight&&Style!=Selected)Round(X,Top+3.,Width,Height,R,Style==Primary||Style==OnDark||Style==Danger||Style==SoftDark?Deep:Style==Special?0xca832b:0xb09b73,.85);
        Round(X,Top,Width,Height,R,Bg,Style==SoftDark?.90:1.);
    }
    if(Hovered>0)Round(X,Top,Width,Height,R,Style==Quiet?Sea:Style==Neutral||Style==OnLight?Gold:White,Hovered*(Style==Quiet?.15:.20));
    double Size=Height<39?17.:Height<50?19.:22.;
    if(IconId>=0)
    {
        Icon(IconId,X+Height*.57,Mid,Height*.72+Hovered*2.,Active?1.:.67,Hovered*-4.);
        Txt(Label,X+Width*.5+Height*.30,Mid,Size,Fg,1,Width-Height*1.21,1,true);
    }
    else Txt(Label,X+Width*.5,Mid,Size,Fg,1,Width-14,1,Style!=Quiet);
}
void AHarborHUD::PageButton(double X,double Y,double Wid,double High,const FString& Text,EPage Page,int IconId,int Style,int Tab)
{Button(X,Y,Wid,High,Text,TEXT("Page"),int(Page),Tab,Style,IconId);}
void AHarborHUD::Chip(double X,double Y,double Width,const FString& Name,uint32 Tint,uint32 FG,double Height)
{
    Round(X,Y,Width,Height,Height*.5,Tint);Txt(Name,X+Width*.5,Y+Height*.5,16.5,FG,1,Width-10,1,true);
}
void AHarborHUD::Hotkey(double X,double Y,double Width,const FString& Key,bool LightMode)
{
    Round(X,Y+1.5,Width,23,6,LightMode?Muted:0x0c272e,.8);
    Round(X,Y,Width,22,6,LightMode?0xfff9e5:0x395e5e);
    Txt(Key,X+Width*.5,Y+11,15,LightMode?Ink:Paper,1,Width-4,1,true);
}
void AHarborHUD::Tabs(double X,double Y,double Width,const TArray<FString>& Labels)
{
    int n=Labels.Num();
    double BW=(Width+8)/n;
    for(int i=0;i<n;i++)Button(X+i*BW,Y,BW-8,43,Labels[i],TEXT("Tab"),i,0,i==Captain->Tab?Primary:OnLight);
}
void AHarborHUD::Stepper(double X,double Y,double Width,const FString& Label,FName Id,int A,int B)
{
    Button(X,Y,38,36,TEXT("−"),Id,A,-B,Neutral);
    Txt(Label,X+Width*.5,Y+18,19,Ink,1,Width-84,1,true);
    Button(X+Width-38,Y,38,36,TEXT("+"),Id,A,B,Neutral);
}
void AHarborHUD::Paging(double X,double Y,double Width,int Total,int Per)
{
    auto& P=*Captain;
    int Count=FMath::Max(1,FMath::DivideAndRoundUp(Total,Per));
    P.Scroll=FMath::Clamp(P.Scroll,0,Count-1);
    if(Count<2)return;
    Button(X,Y,89,38,TEXT("上一页"),TEXT("Scroll"),-1,0,Neutral,-1,P.Scroll>0);
    Txt(Ratio(P.Scroll+1,Count),X+Width*.5,Y+20,18,Muted,1);
    Button(X+Width-89,Y,89,38,TEXT("下一页"),TEXT("Scroll"),1,0,Neutral,-1,P.Scroll<Count-1);
}
void AHarborHUD::Frame(double& X,double& Y,double Width,double Height,const FString& Title,int IconId,const FString& Meta,bool Close)
{
    X=FMath::RoundToDouble((W-Width)*.5);
    Y=FMath::RoundToDouble((H-Height)*.5);
    Box(X,Y,Width,Height,27,Paper);
    Round(X+6,Y+6,Width-12,Height-12,22,Fresh,.42);
    Mask(8,X+18,Y+18,Width-36,Height-36,0x9b6336,.038);
    Icon(IconId,X+56,Y+49,58.,1,-4);
    Txt(Title,X+98,Y+49,34,Ink,0,Width-215,1,true);
    if(!Meta.IsEmpty())Txt(Meta,X+Width-(Close?96:35),Y+50,19,Muted,2,Width*.55);
    if(Close)Button(X+Width-70,Y+26,43,43,TEXT("×"),TEXT("Back"),0,0,OnLight,-1,true,TEXT("返回   Esc"));
    Rect(X+33,Y+91,Width-66,1.4,Rule);
}
