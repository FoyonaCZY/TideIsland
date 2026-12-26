#include "HarborHUD.h"
#include "HarborGuide.h"
#include "HarborTerms.h"
#include "TideIsland.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "RenderUtils.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "EngineFontServices.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace Harbor;
static FLinearColor HarborColor(uint32 Value,double Alpha)
{
    FLinearColor Col=FLinearColor::FromSRGBColor(FColor(uint8(Value>>16),uint8(Value>>8),uint8(Value),255));
    Col.A=float(FMath::Clamp(Alpha,0.,1.));return Col;
}
// Interface art is drawn at many sizes, so it carries a full mip chain. Colour is weighted by coverage to keep edges clean.
static UTexture2D* LoadSheet(const FString& File)
{
    if(!FPaths::FileExists(File))return nullptr;
    FImage Image;
    if(!FImageUtils::LoadImage(*File,Image))return nullptr;
    Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    int X=Image.SizeX,Y=Image.SizeY;
    UTexture2D* Tex=UTexture2D::CreateTransient(X,Y,PF_B8G8R8A8);
    if(!Tex)return nullptr;
    TArray<FColor> Level;Level.Append(reinterpret_cast<const FColor*>(Image.RawData.GetData()),X*Y);
    auto* Data=Tex->GetPlatformData();
    for(int Index=0;Index<5;++Index)
    {
        if(Index)
        {
            const int NX=FMath::Max(1,X/2),NY=FMath::Max(1,Y/2);
            TArray<FColor> Small;Small.SetNumUninitialized(NX*NY);
            for(int j=0;j<NY;++j)for(int i=0;i<NX;++i)
            {
                int R=0,G=0,B=0,A=0;
                for(int k=0;k<4;++k)
                {
                    const FColor& C=Level[FMath::Min(Y-1,j*2+k/2)*X+FMath::Min(X-1,i*2+k%2)];
                    R+=C.R*C.A;G+=C.G*C.A;B+=C.B*C.A;A+=C.A;
                }
                const FColor& First=Level[FMath::Min(Y-1,j*2)*X+FMath::Min(X-1,i*2)];
                Small[j*NX+i]=A?FColor(uint8(R/A),uint8(G/A),uint8(B/A),uint8(A/4)):FColor(First.R,First.G,First.B,0);
            }
            Level=MoveTemp(Small);X=NX;Y=NY;
            Data->Mips.Add(new FTexture2DMipMap(X,Y,1));
        }
        auto& Mip=Data->Mips[Index];
        Mip.BulkData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Mip.BulkData.Realloc(Level.Num()*sizeof(FColor)),Level.GetData(),Level.Num()*sizeof(FColor));
        Mip.BulkData.Unlock();
        if(X<8||Y<8)break;
    }
    Tex->NeverStream=true;Tex->SRGB=true;Tex->Filter=TF_Trilinear;Tex->AddressX=TA_Clamp;Tex->AddressY=TA_Clamp;Tex->UpdateResource();
    return Tex;
}
void AHarborHUD::BeginPlay()
{
    Super::BeginPlay();
    FString Path=FPaths::ProjectContentDir()/TEXT("Island");
    auto Load=[&](const FString& Stem){return LoadSheet(Path/(Stem+TEXT(".png")));};
    Masks=Load(TEXT("Masks"));Icons=Load(TEXT("Icons"));Cover=Load(TEXT("Title"));
    GoodsSheet=Load(TEXT("Goods"));Blueprints=Load(TEXT("Buildings"));Portraits=Load(TEXT("Portraits"));Wardrobe=Load(TEXT("Wardrobe"));CommunitySheet=Load(TEXT("Community"));
    const FString Fonts=FPaths::ProjectContentDir()/TEXT("Fonts");
    const auto Family=MakeShared<FStandaloneCompositeFont>();
    for(const TCHAR* Weight:{TEXT("Medium"),TEXT("Bold")})
        Family->DefaultTypeface.AppendFont(Weight,Fonts/FString::Printf(TEXT("ResourceHanRoundedCN-%s.ttf"),Weight),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    Typeface=Family;
    UE_LOG(LogTideIsland,Display,TEXT("Interface art: masks=%d logo=%d icons=%d goods=%d buildings=%d portraits=%d"),Masks?1:0,Cover?1:0,Icons?1:0,GoodsSheet?1:0,Blueprints?1:0,Portraits?1:0);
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
    // The straight parts take no more of the mask than the corners do at this size, so small pills do not pick a blurry mip and show seams.
    const double Texels=54./R,Su=FMath::Clamp((Width-2*R)*Texels,2.,140.)*.5,Sv=FMath::Clamp((Height-2*R)*Texels,2.,140.)*.5;
    const double U[]={4.,128.-Su,198.},Du[]={54.,Su*2,54.},V[]={4.,128.-Sv,198.},Dv[]={54.,Sv*2,54.};
    for(int x=0;x<3;++x)for(int y=0;y<3;++y)
        Blit(Masks,A[x],B[y],A[x+1]-A[x],B[y+1]-B[y],U[x],V[y],Du[x],Dv[y],Tint,Alpha);
}
void AHarborHUD::Shade(double X,double Y,double Width,double Height,double Radius,double Alpha)
{
    double R=FMath::Min3(Width*.49,Height*.49,Radius+5);
    double A[]={X-18,X+R,X+Width-R,X+Width+18};
    double B[]={Y-10,Y+R+5,Y+Height-R+5,Y+Height+26};
    double U[]={1.,94.,162.,255.};
    for(int x=0;x<3;x++)for(int y=0;y<3;y++)
        Blit(Masks,A[x],B[y],A[x+1]-A[x],B[y+1]-B[y],256+U[x],U[y],U[x+1]-U[x],U[y+1]-U[y],0x0d2230,Alpha);
}
void AHarborHUD::Box(double X,double Y,double Width,double Height,double Radius,uint32 Tint,double Alpha)
{
    Shade(X,Y,Width,Height,Radius,.26*Alpha);
    Round(X,Y,Width,Height,Radius,Tint,Alpha);
}
void AHarborHUD::Dot(double X,double Y,double R,uint32 Tint,double Alpha){Blit(Masks,X-R,Y-R,2*R,2*R,516,4,248,248,Tint,Alpha);}
void AHarborHUD::Stroke(double X,double Y,double XX,double YY,double Thick,uint32 Tint,double Alpha)
{
    // The engine's own canvas lines neither blend nor soften their edges, so a line is a strip with a feather of one pixel.
    const double Px=1./Sc;FVector2D A(X,Y),B(XX,YY);const double Long=FVector2D::Distance(A,B);
    const FVector2D Way=Long>1.e-6?(B-A)/Long:FVector2D(1,0),Side(-Way.Y,Way.X);
    double Show=Alpha;if(Thick<Px){Show*=FMath::Max(.25,Thick/Px);Thick=Px;} // hairlines fade instead of breaking up
    const double In=FMath::Max(0.,Thick*.5-Px*.5),Out=Thick*.5+Px*.5;const bool Solid=Show*Opacity>=.97,Caps=Solid&&Thick*Sc>=3.2&&Long>Thick*.9;
    if(Solid&&!Caps){A-=Way*Px*.35;B+=Way*Px*.35;}                           // pieces of a curve close up
    TArray<FVector2D,TInlineAllocator<192>> P;TArray<double,TInlineAllocator<192>> S;
    auto Tri=[&](const FVector2D& U,double Su,const FVector2D& V,double Sv,const FVector2D& W0,double Sw){P.Add(U);P.Add(V);P.Add(W0);S.Add(Su);S.Add(Sv);S.Add(Sw);};
    auto Strip=[&](const FVector2D& U,const FVector2D& V,double Near,const FVector2D& V1,const FVector2D& U1,double Far_){Tri(U,Near,V,Near,V1,Far_);Tri(U,Near,V1,Far_,U1,Far_);};
    if(In>0)Strip(A+Side*In,B+Side*In,Show,B-Side*In,A-Side*In,Show);
    for(double K:{-1.,1.})Strip(A+Side*In*K,B+Side*In*K,Show,B+Side*Out*K,A+Side*Out*K,0);
    if(Caps)for(int End=0;End<2;++End)
    {
        const FVector2D C=End?B:A,Ahead=End?Way:-Way;constexpr int Many=7;
        for(int I=0;I<Many;++I)
        {
            const double A0=(double(I)/Many-.5)*PI,A1=(double(I+1)/Many-.5)*PI;const FVector2D U=Ahead*FMath::Cos(A0)+Side*FMath::Sin(A0),V=Ahead*FMath::Cos(A1)+Side*FMath::Sin(A1);
            Tri(C,Show,C+U*In,Show,C+V*In,Show);Strip(C+U*In,C+V*In,Show,C+V*Out,C+U*Out,0);
        }
    }
    Fan(P,S,Tint);
}
void AHarborHUD::Fan(TConstArrayView<FVector2D> Points,TConstArrayView<double> Shares,uint32 Tint)
{
    TArray<FCanvasUVTri> List;List.SetNum(Points.Num()/3);
    for(int I=0;I<List.Num();++I)
    {
        auto& T=List[I];
        auto Put=[&](int K,FVector2D& At,FLinearColor& Paint){const auto& Q=Points[I*3+K];At=FVector2D((Q.X+ShiftX)*Sc,(Q.Y+ShiftY)*Sc);Paint=HarborColor(Tint,Shares[I*3+K]*Opacity);};
        Put(0,T.V0_Pos,T.V0_Color);Put(1,T.V1_Pos,T.V1_Color);Put(2,T.V2_Pos,T.V2_Color);
    }
    if(List.IsEmpty())return;
    FCanvasTriangleItem Item(List,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Item);
}
void AHarborHUD::Icon(int Id,double X,double Y,double Size,double Alpha,double Rot)
{
    if(Id>=0)Blit(Icons,X-Size*.5,Y-Size*.5,Size,Size,Id%8*192,Id/8*192,192,192,White,Alpha,Rot);
}
void AHarborHUD::Good(int Id,double X,double Y,double Size,double Alpha)
{
    if(Id>=0)Blit(GoodsSheet,X-Size*.5,Y-Size*.5,Size,Size,Id%8*192,Id/8*192,192,192,White,Alpha);
}
void AHarborHUD::Product(int Id,double X,double Y,double Size,double Alpha){Sprite(TEXT("Products"),Id,X,Y,Size,Alpha);}
double AHarborHUD::Rating(double X,double CY,double Size,double Stars,bool LightMode)
{
    // The empty star is drawn first, then the filled part is cut to the exact fraction.
    const double Step=Size*1.02;
    for(int I=0;I<5;++I)
    {
        const double L=X+I*Step,Fill=FMath::Clamp(Stars-I,0.,1.);
        Sprite(TEXT("Marks"),LightMode?1:0,L+Size*.5,CY,Size);
        if(Fill>.02)Blit(Icons,L,CY-Size*.5,Size*Fill,Size,Star%8*192,Star/8*192,192*Fill,192,White,1);
    }
    return Step*5;
}
void AHarborHUD::Card(double X,double Y,double Width,double Height,double Radius,double Lift,bool Chosen)
{
    Y-=Lift*2.5;
    if(Lift>0)Shade(X+4,Y+2,Width-8,Height-4,Radius,.16*Lift);
    Round(X-(Chosen?2.:1.),Y-(Chosen?2.:1.),Width+(Chosen?4.:2.),Height+(Chosen?4.:2.),Radius+(Chosen?2.:1.),Chosen?Sea:Rule);
    Round(X,Y,Width,Height,Radius,Fresh);
}
void AHarborHUD::Segments(double X,double Y,double Width,double Height,const TArray<FString>& Names,int Chosen,FName Id,int A,const TArray<FString>& Help)
{
    const int Count=Names.Num();if(!Count)return;
    const double Cell=(Width-6)/Count,R=FMath::Min(12.,Height*.36);
    Round(X,Y,Width,Height,R+2,0xe4eaee);
    if(Chosen>=0&&Chosen<Count)
    {
        double& Slide=Motion.FindOrAdd(HashCombine(GetTypeHash(Id),uint32(A)*31u+uint32(Count)),double(Chosen));
        Slide=Captain->Subtle||FMath::Abs(Slide-Chosen)>Count?double(Chosen):FMath::FInterpTo(Slide,double(Chosen),Dt,16.);
        Shade(X+7+Slide*Cell,Y+5,Cell-8,Height-10,R,.15);
        Round(X+3+Slide*Cell,Y+3,Cell,Height-6,R,Fresh);
    }
    for(int I=0;I<Count;++I)
    {
        const double Left=X+3+I*Cell,Over=Hover(Left,Y+1,Cell,Height-2,Id,A,I,Help.IsValidIndex(I)?Help[I]:FString());
        if(I!=Chosen&&Over>0)Round(Left+2,Y+5,Cell-4,Height-10,R-1,White,Over*.45);
        Txt(Names[I],Left+Cell*.5,Y+Height*.5,Height<38?16.:17.5,I==Chosen?0x0b7d73:Muted,1,Cell-10,1,true);
    }
}
void AHarborHUD::Switch(double X,double Y,bool On,FName Id,int A,int B,FString Help)
{
    const double Over=Hover(X-6,Y-6,62,40,Id,A,B,Help);
    double& Slide=Motion.FindOrAdd(HashCombine(GetTypeHash(Id),uint32(A)*77u+5u),On?1.:0.);
    Slide=Captain->Subtle?(On?1.:0.):FMath::FInterpTo(Slide,On?1.:0.,Dt,18.);
    Round(X,Y,50,28,14,0xc9d3d9);Round(X,Y,50,28,14,Sea,Slide);
    Dot(X+14+22*Slide,Y+14,11+Over*.8,Fresh);
}
void AHarborHUD::Drawing(int Id,double X,double Y,double Size,double Alpha,int Level)
{
    auto* Tex=Level>=3?Sheet(TEXT("Buildings3")):Level==2?Sheet(TEXT("Buildings2")):nullptr;
    if(!Tex)Tex=Blueprints;
    if(Tex)Blit(Tex,X-Size*.5,Y-Size*.5,Size,Size,Id%7*256,Id/7*256,256,256,White,Alpha);
    else Icon(Cottage,X,Y,Size,Alpha);
}
UTexture2D* AHarborHUD::FromFile(const FString& File)
{
    const FString Key=TEXT("file:")+File;
    if(const auto* Known=Sheets.Find(Key))return Known->Get();
    if(Sheets.Num()>90)for(auto It=Sheets.CreateIterator();It;++It)if(It.Key().StartsWith(TEXT("file:")))It.RemoveCurrent();
    auto* Tex=LoadSheet(File);if(Tex)Sheets.Add(Key,Tex);return Tex;
}
UTexture2D* AHarborHUD::Sheet(const FString& Stem)
{
    if(const auto* Known=Sheets.Find(Stem))return Known->Get();
    UTexture2D* Tex=LoadSheet(FPaths::ProjectContentDir()/TEXT("Island")/(Stem+TEXT(".png")));
    Sheets.Add(Stem,Tex);
    return Tex;
}
void AHarborHUD::Sprite(const FString& Stem,int Index,double X,double Y,double Size,double Alpha,double Rot,uint32 Tint)
{
    if(Index>=0)if(auto* Tex=Sheet(Stem))Blit(Tex,X-Size*.5,Y-Size*.5,Size,Size,Index%8*192,Index/8*192,192,192,Tint,Alpha,Rot);
}
void AHarborHUD::LandmarkDrawing(int Id,int Stage,double X,double Y,double Size)
{
    const int Index=FMath::Clamp(Id,0,5)*4+FMath::Clamp(Stage,0,3);
    if(CommunitySheet)Blit(CommunitySheet,X-Size*.5,Y-Size*.5,Size,Size,Index%6*256,Index/6*256,256,256);
}
void AHarborHUD::Face(int Id,double X,double Y,double Size,double Alpha)
{
    Id=FMath::Clamp(Id,0,Tide::PortraitVariants-1);
    if(Portraits)Blit(Portraits,X-Size*.5,Y-Size*.5,Size,Size,Id%8*192,Id/8*192,192,192,White,Alpha);
    else Icon(Resident,X,Y,Size,Alpha);
}
static FSlateFontInfo TideFont(const TSharedPtr<const FCompositeFont>& Family,double Pixels,bool Bold,int Spacing=0)
{
    FSlateFontInfo Info(Family,float(Pixels*.75),Bold?FName(TEXT("Bold")):FName(TEXT("Medium"))); // points at 96 dpi
    Info.LetterSpacing=Spacing;
    return Info;
}
double AHarborHUD::Advance(TCHAR Letter,bool Bold)const
{
    if(Letter>=0x3000&&Letter<=0xffe6&&Letter!=TEXT('￥'))return 1.;
    const uint32 Key=uint32(Letter)|(Bold?0x10000:0);
    if(const float* Known=Advances.Find(Key))return *Known;
    double Value=Letter<128?.57:1.;
    if(Typeface.IsValid()&&FEngineFontServices::IsInitialized())
        if(const auto Measure=FEngineFontServices::Get().GetFontMeasure();Measure.IsValid())
        {
            const FString One(1,&Letter);
            Value=Measure->Measure(One,TideFont(Typeface,100,Bold)).X/100.;
            Advances.Add(Key,float(Value));
        }
    return Value;
}
double AHarborHUD::Real(double Size)const
{
    // Fonts only come in whole pixels. Without this, a line at 14.5 could be three percent longer than its pill thinks.
    const double Want=FMath::Max(4.,Size*Sc);if(Sc<=0||Want>=44)return Size;
    const double Asked=FMath::RoundToInt(Want*4)*.25;return Want/Asked*FMath::RoundToInt(Asked)/Sc;
}
double AHarborHUD::Len(const FString& Text,double Size,double Spacing,bool Bold)const
{
    double Ems=0;
    for(const TCHAR Letter:Text)Ems+=Advance(Letter,Bold);
    return FMath::Max(0.,Ems*Real(Size)+Spacing*(Text.Len()-1));
}
double AHarborHUD::Txt(const FString& Text,double X,double CY,double Size,uint32 Tint,int Align,double MaxWidth,double Alpha,bool Bold,double Spacing)
{
    if(Text.IsEmpty())return 0;
    if(Text.Contains(TEXT("\n"))||Text.Contains(TEXT("\r")))
    {
        const FString Clean=Text.Replace(TEXT("\r"),TEXT("")).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\t"),TEXT("  "));
        return Txt(Clean,X,CY,Size,Tint,Align,MaxWidth,Alpha,Bold,Spacing);
    }
    double Actual=Len(Text,Size,Spacing,Bold);
    if(MaxWidth>0&&Actual>MaxWidth)
    {
        // Down to the next whole pixel, so that it really fits.
        const double Fit=FMath::FloorToDouble(Size*Sc*MaxWidth/Actual),To=Fit>=9&&Fit<44?Fit/Sc:Size*MaxWidth/Actual;
        Spacing*=To/Size;Size=To;Actual=FMath::Min(MaxWidth,Len(Text,Size,Spacing,Bold));
    }
    if(Opacity*Alpha>.3)
    {
        Harbor::NoteLabel(*this,Text,X,CY,Actual,Size,Tint,Align);
        int Signs=0;for(const TCHAR Letter:Text)Signs+=Letter>=0x4e00&&Letter<0xa000;
        Written+=Signs;if(Signs&&Captain&&Captain->Demo)Wrote.Add(Text);
    }
    if(Opacity*Alpha<.004||!Typeface.IsValid()||!FEngineFontServices::IsInitialized())return Actual;
    const auto Cache=FEngineFontServices::Get().GetFontCache();
    if(!Cache.IsValid())return Actual;
    for(const TCHAR Letter:Text)if(Letter>127&&!Checked.Contains(Letter))
    {
        Checked.Add(Letter);
        if(!Cache->CanLoadCodepoint(Typeface->DefaultTypeface.Fonts[0].Font,Letter)){Missing.Add(Letter);UE_LOG(LogTideIsland,Warning,TEXT("Missing glyph %04x"),int(Letter));}
    }
    // Shape at the exact pixel size, so letters stay crisp at every resolution. Large animated text reuses whole-pixel sizes.
    const double Want=FMath::Max(4.,Size*Sc);
    const int Pixels=Want<44?FMath::RoundToInt(Want*4):FMath::RoundToInt(Want*.5)*8;
    const double Scale=Want/(Pixels*.25);
    const FTideRunKey Key{Text,Pixels,FMath::RoundToInt(Spacing/Size*1000),Bold};
    auto& Run=Runs.FindOrAdd(Key);
    if(!Run.Glyphs.IsValid()||Run.Glyphs->IsDirty())
        Run.Glyphs=Cache->ShapeBidirectionalText(Text,TideFont(Typeface,Pixels*.25,Bold,Key.Spacing),1.f,TextBiDi::ETextDirection::LeftToRight,ETextShapingMethod::KerningOnly);
    Run.Frame=GFrameCounter;
    Actual=Run.Glyphs->GetMeasuredWidth()*Scale/Sc; // what is really drawn, so the middle is the middle and the right edge the right edge
    const double Left=(X-Actual*Align*.5+ShiftX)*Sc,Base=(CY+ShiftY)*Sc+.375*Want;
    const FVector2D At(FMath::RoundToDouble(Left),FMath::RoundToDouble(Base-(Run.Glyphs->GetMaxTextHeight()+Run.Glyphs->GetTextBaseline())*Scale));
    FCanvasShapedTextItem Item(At,Run.Glyphs.ToSharedRef(),HarborColor(Tint,Opacity*Alpha));
    Item.Scale=FVector2D(Scale,Scale);
    Canvas->DrawItem(Item);
    if(Runs.Num()>3000)for(auto It=Runs.CreateIterator();It;++It)if(It->Value.Frame+240<GFrameCounter)It.RemoveCurrent();
    return Actual;
}
FString AHarborHUD::Cut(const FString& Text,double Size,double Width,bool Bold)const
{
    if(Len(Text,Size,0,Bold)<=Width)return Text;
    double Room=Width/Real(Size)-1.;int Keep=0;
    for(;Keep<Text.Len();++Keep){Room-=Advance(Text[Keep],Bold);if(Room<0)break;}
    return Text.Left(Keep)+TEXT("…");
}
TArray<FString> AHarborHUD::Wrapped(const FString& Text,double Size,double Wrap,int Limit,bool Bold)const
{
    // Break between characters, but never inside a number or a Latin word, never before closing or after opening punctuation.
    auto Latin=[](TCHAR C){return C>32&&C<127||C==TEXT('−')||C==TEXT('￥');};
    auto NoStart=[](TCHAR C){return FCString::Strchr(TEXT("，。！？、；：”’」』）》〉…%·,.!?;:)~～"),C)!=nullptr;};
    auto NoEnd=[](TCHAR C){return FCString::Strchr(TEXT("“‘「『（《〈(￥+"),C)!=nullptr;};
    TArray<FString> Rows;
    FString Row;double Width=0;
    const double Room=Wrap/Real(Size);
    for(int I=0;I<Text.Len();)
    {
        if(Text[I]==TEXT('\r')){++I;continue;}
        if(Text[I]==TEXT('\n')){Rows.Add(Row);Row.Empty();Width=0;++I;continue;}
        int End=I+1;
        if(Latin(Text[I]))while(End<Text.Len()&&Latin(Text[End]))++End;
        while(End<Text.Len()&&Text[End]!=TEXT('\n')&&(NoStart(Text[End])||NoEnd(Text[End-1])))++End;
        double Piece=0;for(int K=I;K<End;++K)Piece+=Advance(Text[K],Bold);
        if(Piece>Room&&End>I+1){End=I+1;Piece=Advance(Text[I],Bold);}
        if(Row.Len()&&Width+Piece>Room){Rows.Add(Row);Row.Empty();Width=0;if(Text[I]==TEXT(' ')){++I;continue;}}
        if(Row.Len()||Text[I]!=TEXT(' ')){Row.Append(*Text+I,End-I);Width+=Piece;}
        I=End;
    }
    if(Row.Len()||Rows.IsEmpty())Rows.Add(Row);
    if(Limit>0&&Rows.Num()>Limit)
    {
        Rows.SetNum(Limit);FString& Last=Rows.Last();
        while(Last.Len()&&Len(Last,Size,0,Bold)+Size>Wrap)Last.LeftChopInline(1);
        Last+=TEXT("…");
    }
    return Rows;
}
double AHarborHUD::Lines(const FString& Text,double X,double CY,double Size,double Wrap,uint32 Tint,double Gap,int Limit,int Align,bool Bold)
{
    const auto Rows=Wrapped(Text,Size,Wrap,Limit,Bold);
    for(int Row=0;Row<Rows.Num();++Row)Txt(Rows[Row],X,CY+Size*Row*Gap,Size,Tint,Align,Wrap,1,Bold);
    return Size*Rows.Num()*Gap;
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
    return !Captain->Designing()&&Captain->Page!=EPage::Play;
}
bool AHarborHUD::Click()
{
    if(!Captain||Captain->Page!=DrawnPage)return false;
    for(int i=Hits.Num()-1;i>=0;--i)if(Hits[i].Inside(Captain->Cursor.X/Sc,Captain->Cursor.Y/Sc))
    {
        const auto V=Hits[i];Pushed=V.Id;PushedA=V.A;PushedB=V.B;PushedAt=Captain->T;
        if(V.Id!=NAME_None)Captain->Command(V.Id,V.A,V.B);return true;
    }
    if(Captain->Page==EPage::Play||Captain->Designing())return Captain->ClickGame(Captain->Cursor.X,Captain->Cursor.Y);
    return true;
}
double AHarborHUD::Push(FName Id,int A,int B)const
{
    if(Id.IsNone()||Pushed!=Id||PushedA!=A||PushedB!=B||Captain->Subtle)return 0;
    const double Age=Captain->T-PushedAt;return Age<0?0.:FMath::Square(FMath::Clamp(1.-Age/.18,0.,1.));
}
void AHarborHUD::Button(double X,double Y,double Width,double Height,const FString& Label,FName Id,int A,int B,int Style,int IconId,bool Active,FString Help)
{
    if(!Active)Id=NAME_None;
    const double Hovered=Active?Hover(X,Y,Width,Height,Id,A,B,Help):double(Hit(X,Y,Width,Height,Id,A,B,Help))*.05;
    const double Down=Push(Id,A,B);X+=1.6*Down;Width-=3.2*Down;Height-=2.*Down;
    const double Top=Y-1.5*Hovered+3.4*Down,Mid=Top+Height*.5,R=FMath::Min(Height*.36,14.);
    uint32 Bg=Style==Primary?Sea:Style==Danger?Red:Style==Special?Gold:Style==OnDark?Petrol:Style==Selected?Leaf:Style==SoftDark?Deep:Style==OnLight?Soft:Fresh;
    uint32 Fg=Style==Primary||Style==Danger||Style==OnDark||Style==SoftDark?White:Style==Selected?0x0b7d73:Style==Special?0x4a3200:Ink;
    if(!Active){Bg=Style==OnDark||Style==SoftDark?Petrol:Soft;Fg=Style==OnDark||Style==SoftDark?0x7f929e:Ghost;}
    if(Style!=Quiet)
    {
        if(Active&&(Style==Primary||Style==Special||Style==Danger))Shade(X+6,Top+2,Width-12,Height-6,R,(.10+.10*Hovered));
        if(Style==Neutral)Round(X-1,Top-1,Width+2,Height+2,R+1,Rule);
        Round(X,Top,Width,Height,R,Bg,Style==SoftDark?.90:1.);
    }
    if(Hovered>0)Round(X,Top,Width,Height,R,Style==Primary||Style==Danger||Style==OnDark||Style==SoftDark?White:Sea,Hovered*(Style==Special?.0:.12));
    if(Hovered>0&&Style==Special)Round(X,Top,Width,Height,R,White,Hovered*.28);
    const double Size=Height<39?16.:Height<50?18.:20.;
    if(IconId>=0)
    {
        const double Glyph=Height*.62,Gap=Height*.16,Room=Width-Glyph-Gap-20;
        const double Text=FMath::Min(Room,Len(Label,Size,0,true)),Left=X+(Width-Text-Glyph-Gap)*.5;
        Icon(IconId,Left+Glyph*.5,Mid,Glyph+Hovered*2.,Active?1.:.5);
        Txt(Label,Left+Glyph+Gap,Mid,Size,Fg,0,Room,1,true);
    }
    else Txt(Label,X+Width*.5,Mid,Size,Fg,1,Width-14,1,Style!=Quiet);
}
void AHarborHUD::PageButton(double X,double Y,double Wid,double High,const FString& Text,EPage Page,int IconId,int Style,int Tab)
{Button(X,Y,Wid,High,Text,TEXT("Page"),int(Page),Tab,Style,IconId);}
void AHarborHUD::Chip(double X,double Y,double Width,const FString& Name,uint32 Tint,uint32 FG,double Height)
{
    Round(X,Y,Width,Height,Height*.5,Tint);Txt(Name,X+Width*.5,Y+Height*.5,Height*.58,FG,1,Width-12,1,true);
}
void AHarborHUD::Hotkey(double X,double Y,double Width,const FString& Key,bool LightMode)
{
    Round(X,Y,Width,22,6,LightMode?Rule:0x3d515e);
    Round(X+1,Y+1,Width-2,19,5,LightMode?Fresh:0x2b3d49);
    Txt(Key,X+Width*.5,Y+10.5,13.5,LightMode?Muted:0xd7e2e8,1,Width-4,1,true);
}
void AHarborHUD::Tabs(double X,double Y,double Width,const TArray<FString>& Labels)
{
    // Segmented control. The white pill slides to the chosen tab.
    const int Count=Labels.Num();if(!Count)return;
    const double Cell=(Width-8)/Count;
    Round(X,Y,Width,43,14,0xe4eaee);
    const double Goal=FMath::Clamp(Captain->Tab,0,Count-1);
    double& Slide=Motion.FindOrAdd(HashCombine(GetTypeHash(int(Captain->Page)),0x7ab5u+uint32(Count)),Goal);
    Slide=Captain->Subtle||FMath::Abs(Slide-Goal)>Count?Goal:FMath::FInterpTo(Slide,Goal,Dt,16.);
    Shade(X+8+Slide*Cell,Y+5,Cell-8,31,11,.16);
    Round(X+4+Slide*Cell,Y+4,Cell,35,11,Fresh);
    for(int I=0;I<Count;I++)
    {
        const double Left=X+4+I*Cell,Hovered=Hover(Left,Y+2,Cell,39,TEXT("Tab"),I);
        const bool On=I==Captain->Tab;
        if(!On&&Hovered>0)Round(Left+2,Y+6,Cell-4,31,10,White,Hovered*.45);
        Txt(Labels[I],Left+Cell*.5,Y+21.5,17.5,On?0x0b7d73:Muted,1,Cell-12,1,true);
    }
}
void AHarborHUD::Stepper(double X,double Y,double Width,const FString& Label,FName Id,int A,int B)
{
    Round(X,Y,Width,36,12,0xe4eaee);
    Button(X+3,Y+3,34,30,TEXT("−"),Id,A,-B,Neutral);
    Txt(Label,X+Width*.5,Y+18,18,Ink,1,Width-84,1,true);
    Button(X+Width-37,Y+3,34,30,TEXT("+"),Id,A,B,Neutral);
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
    Box(X,Y,Width,Height,26,Fresh);
    Round(X,Y+60,Width,Height-60,26,Paper);Rect(X+1.5,Y+58,Width-3,33,Fresh);Rect(X+1.5,Y+91,Width-3,40,Paper);
    Rect(X+1.5,Y+91,Width-3,1.2,Rule);
    Icon(IconId,X+54,Y+46,50.);
    Txt(Title,X+90,Y+46,29,Ink,0,Width-215,1,true);
    Harbor::TourButton(*this,X+112+Len(Title,29,0,true),Y+47);
    if(!Meta.IsEmpty())Txt(Meta,X+Width-(Close?92:35),Y+47,18,Muted,2,Width*.55);
    if(Close)
    {
        const double Hovered=Hover(X+Width-70,Y+25,43,43,TEXT("Back"),0,0,TEXT("关闭   Esc"));
        Dot(X+Width-48,Y+46,21,Hovered>0?Rule:Soft);
        const double A=6.5+Hovered;
        Stroke(X+Width-48-A,Y+46-A,X+Width-48+A,Y+46+A,2.6,Muted);Stroke(X+Width-48-A,Y+46+A,X+Width-48+A,Y+46-A,2.6,Muted);
    }
}
