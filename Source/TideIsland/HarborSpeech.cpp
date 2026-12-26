#include "HarborSpeech.h"

namespace Harbor
{
FString Bare(const FString& Text)
{
    FString Out=Text;if(Out.StartsWith(TEXT("“"))&&Out.EndsWith(TEXT("”"))&&Out.Find(TEXT("”"))==Out.Len()-1){Out.MidInline(1,Out.Len()-2);}
    return Out;
}
void FSpeech::Say(const AIslandCaptain& P,const FString& Text){Left.Reset();Now=Text;Since=P.T;Told=false;}
void FSpeech::Read(const AIslandCaptain& P,const FString& Text)
{
    Text.ParseIntoArray(Left,TEXT("\n\n"));Now.Reset();
    if(Left.Num()){Now=Left[0];Left.RemoveAt(0);}
    Since=P.T;Told=Bare(Now).Len()==Now.Len();
}
double FSpeech::Typed(const AIslandCaptain& P)const{return P.Subtle?1e6:(P.T-Since-.12)*42.;}
bool FSpeech::Turn(AIslandCaptain& P)
{
    if(P.T-Since<.2)return true;
    if(!P.Subtle&&Typed(P)<Now.Len()){Since=P.T-60;return true;}
    if(Left.IsEmpty())return false;
    Now=Left[0];Left.RemoveAt(0);Since=P.T;Told=Bare(Now).Len()==Now.Len();P.Sfx(9);return true;
}
void Bubble(AHarborHUD& UI,FVector2D Mouth,const FSpeech& S,const FString& Name,int Face)
{
    auto& P=*UI.Captain;const FString Text=Bare(S.Now);
    constexpr double Size=25,Line=39;
    const double Most=FMath::Min(720.,UI.W-160);const auto Rows=UI.Wrapped(Text,Size,Most-88,5);
    double Long=300;for(const auto& Row:Rows)Long=FMath::Max(Long,UI.Len(Row,Size));
    const double Pop=P.Subtle?1.:Ease((P.T-S.Since)/.16),W=Long+88,H=70+Rows.Num()*Line+(S.Left.Num()?10:0);
    const double Low=FMath::Clamp(Mouth.Y-46,110+H,UI.H-300),Y=Low-H+(1-Pop)*14,X=FMath::Clamp(Mouth.X-W*.42,40.,UI.W-W-40);
    FArrive Hold(UI,0,-9,0,0);UI.Opacity*=FMath::Clamp(Pop*1.6,0.,1.);
    UI.Shade(X,Y,W,H,34,.26);
    if(!S.Told)
    {
        // The tail reaches for the speaker's head.
        const double Root=FMath::Clamp(Mouth.X,X+60,X+W-60),Tip=FMath::Clamp(Mouth.X,Root-34,Root+34);
        for(int I=0;I<30;++I){const double T=I/30.,C=FMath::Lerp(Root,Tip,T*T),Half=19*(1-T)+.8;UI.Rect(C-Half,Y+H-2+I,Half*2,1.6,Fresh);}
    }
    UI.Round(X,Y,W,H,32,S.Told?0xfff8e6:Fresh);
    // Name tag on the edge
    const double Tag=UI.Len(Name,18,0,true)+64;
    if(!S.Told){UI.Round(X+24,Y-19,Tag,38,19,Sea);UI.Dot(X+45,Y,16.5,Fresh);UI.Face(Face,X+45,Y,33);UI.Txt(Name,X+68,Y+.5,18,White,0,0,1,true);}
    // Letters come one by one
    double Budget=S.Typed(P);
    for(int I=0;I<Rows.Num();++I){if(Budget<=0)break;const FString Part=Budget>=Rows[I].Len()?Rows[I]:Rows[I].Left(int(Budget));UI.Txt(Part,X+44,Y+(S.Told?46:52)+I*Line,Size,S.Told?Umber:Ink);Budget-=Rows[I].Len();}
    if(S.Left.Num()&&Budget>0){const double B=P.Subtle?0.:FMath::Sin(P.T*6)*2.5;for(int I=0;I<8;++I)UI.Rect(X+W-46+I,Y+H-28+I+B,16-I*2,1.4,Sea);}
}
void Answers(AHarborHUD& UI,const FSpeech& S,const TArray<FAnswer>& List)
{
    auto& P=*UI.Captain;const int Count=List.Num();if(!Count)return;
    const int PerLine=Count>3?FMath::DivideAndRoundUp(Count,2):Count,Lines=FMath::DivideAndRoundUp(Count,PerLine);
    // Long answers get wider plates, up to what the screen has room for.
    double Want=316;for(const auto& One:List)Want=FMath::Max(Want,UI.Len(One.Text,18,0,true)*1.03+(One.Item>=0||One.Product>=0?84.:One.Icon>=0?80.:42.));
    const double Gap=12,Cell=FMath::Min(FMath::Min(Want,520.),(UI.W-120-Gap*(PerLine-1))/PerLine),Tall=62;
    for(int I=0;I<Count;++I)
    {
        const auto& One=List[I];const int Row=I/PerLine,Col=I%PerLine,InRow=Row+1<Lines?PerLine:Count-Row*PerLine;
        const double X=UI.W*.5-(InRow*(Cell+Gap)-Gap)*.5+Col*(Cell+Gap),Y=UI.H-38-(Lines-Row)*(Tall+Gap);
        const double In=P.Subtle?1.:Ease((P.T-S.Since-.10-I*.035)/.16);if(In<=0)continue;
        FArrive Hold(UI,0,-9,0,0);UI.Opacity*=In;
        const double A=One.Able?UI.Hover(X,Y,Cell,Tall,One.Id,One.A,One.B):0.,Down=One.Able?UI.Push(One.Id,One.A,One.B):0.,Q=Y+(1-In)*22-A*3+Down*4,Faint=One.Able?1.:.5;
        if(!One.Able)UI.Hit(X,Y,Cell,Tall,NAME_None);
        UI.Shade(X,Q,Cell,Tall,20,(.18+.08*A)*Faint);UI.Round(X,Q,Cell,Tall,20,One.Hot?Gold:A>.02?0xf1fbf9:Fresh,One.Able?1.:.78);
        if(A>.02&&!One.Hot){UI.Round(X+7,Q+15,5,Tall-30,2.5,Sea,A);}
        double At=X+20;
        if(One.Item>=0){UI.Good(One.Item,X+36,Q+Tall*.5,44+A*4,Faint);At=X+64;}
        else if(One.Product>=0){UI.Product(One.Product,X+36,Q+Tall*.5,44+A*4,Faint);At=X+64;}
        else if(One.Icon>=0){UI.Icon(One.Icon,X+34,Q+Tall*.5,34+A*4,Faint);At=X+60;}
        const uint32 Tint=One.Hot?0x4a3200:Ink;
        if(One.Under.IsEmpty())UI.Txt(One.Text,At,Q+Tall*.5+.5,18,Tint,0,X+Cell-At-12,Faint,true);
        else {UI.Txt(One.Text,At,Q+22,18,Tint,0,X+Cell-At-12,Faint,true);UI.Txt(One.Under,At,Q+44,13.5,One.Hot?Umber:Muted,0,X+Cell-At-12);}
    }
}
// A heart that fills from the bottom like a glass.
void HeartGlass(AHarborHUD& UI,double X,double Y,double Size,double Share,double Alpha)
{
    Share=FMath::Clamp(Share,0.,1.);
    UI.Icon(Heart,X,Y,Size,.16*Alpha);
    // The picture has a margin, the liquid runs from the tip to the top of the heart itself.
    const double Level=.10+.80*Share,V=1.-Level;
    if(Share>.004)UI.Blit(UI.Icons,X-Size*.5,Y-Size*.5+Size*V,Size,Size*Level,Heart%8*192,Heart/8*192+192*V,192,192*Level,White,Alpha);
}
void FHeart::Follow(const AIslandCaptain& P,int Now){if(Now>Value){By=Now-Value;Rose=P.T;}Value=Now;}
void HeartPlate(AHarborHUD& UI,FHeart& H,const FString& Word)
{
    // The glass at the top right: it fills while you watch.
    auto& P=*UI.Captain;const double X=UI.W-222,Y=20,Age=P.T-H.Rose;
    UI.Shade(X,Y,200,78,24,.2);UI.Round(X,Y,200,78,24,Fresh,.97);UI.Hit(X,Y,200,78,NAME_None);
    const double Wait=FMath::Clamp((Age-.25)/.1,0.,1.);
    if(P.Subtle||Age>3)H.Shown=H.Value;else if(Wait>=1)H.Shown=FMath::FInterpTo(H.Shown,double(H.Value),UI.Dt,3.6);
    const double Beat=!P.Subtle&&Age<1.2&&Age>.2?1.+.16*FMath::Abs(FMath::Sin((Age-.2)*8))*(1.2-Age):1.;
    HeartGlass(UI,X+42,Y+39,58*Beat,H.Shown*.01);
    UI.Txt(N(FMath::RoundToInt(H.Shown)),X+82,Y+28,25,Ink,0,0,1,true);UI.Txt(Word,X+82,Y+54,14.5,Muted,0,108);
    if(Age<1.6&&H.By>0){const double T=Age/1.6;UI.Txt(TEXT("+")+N(H.By),X+150,Y+28-T*10,20,0xf0466b,0,0,FMath::Clamp(2.4*(1-T),0.,1.),true);}
}
void HeartsUp(AHarborHUD& UI,FVector2D Mouth,const FHeart& H)
{
    auto& P=*UI.Captain;const double Age=P.T-H.Rose;if(P.Subtle||H.By<=0||Age>=1.7)return;
    for(int I=0;I<6;++I){const double T=Age-.35-I*.09;if(T<=0||T>=1)continue;UI.Icon(Heart,Mouth.X+FMath::Sin(I*2.4+T*3)*(26+I*9),Mouth.Y+30-T*120,18+I%3*7,FMath::Clamp(3*(1-T),0.,1.));}
}
void Dim(AHarborHUD& UI){UI.Mask(5,0,UI.H-330,UI.W,330,0x0d2230,.42);UI.Mask(6,0,0,UI.W,150,0x0d2230,.18);}
FVector2D MouthAt(AHarborHUD& UI,int Island,FVector2D At,double Height)
{
    FVector2D Mouth;if(!ToScreen(UI,Island,At,Height,Mouth))Mouth=FVector2D(UI.W*.5,UI.H*.45);
    return {FMath::Clamp(Mouth.X,120.,UI.W-120),FMath::Clamp(Mouth.Y,300.,UI.H-240)};
}
void SideView(const AIslandCaptain& P,FVector2D Speaker,FVector2D& Target,double& Yaw,double& Pitch,double& Zoom)
{
    // Two people talking are seen from the side, both in the picture.
    const FVector2D B=P.Game.S.Player,Way=Speaker-B;
    Target=(Speaker+B)*.5;Zoom=1480;Pitch=-28;
    double Side=P.Game.S.Camera;
    if(Way.Size()>.12)
    {
        const double Along=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),One=Along+90,Two=Along-90;
        Side=FMath::Abs(FMath::FindDeltaAngleDegrees(One,P.Game.S.Camera))<FMath::Abs(FMath::FindDeltaAngleDegrees(Two,P.Game.S.Camera))?One:Two;
    }
    const FVector2D Both[]={Speaker,B};Yaw=ClearYaw(P,Both,Side,180,Pitch);
}
}
