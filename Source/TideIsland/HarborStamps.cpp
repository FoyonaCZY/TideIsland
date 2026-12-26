#include "HarborStamps.h"
#include "HarborPhoto.h"
#include "HarborState.h"
#include "IslandCaptain.h"
#include "IslandFlag.h"
#include "IslandPhoto.h"
#include "IslandStamps.h"

using namespace Tide;
namespace Harbor
{
namespace
{
int Pick=0;                                                  // photo on the press
// Paper with teeth, the picture, the flag and what it costs to send.
void DrawStamp(AHarborHUD& UI,double X,double Y,double W,const FString& File,int Kind,int Value,uint32 Ground)
{
    const auto& G=UI.Captain->Game;const double H=W*.74,E=W*.055,Step=W/16.;UI.Shade(X+6,Y+6,W-12,H-9,3,.16);UI.Rect(X,Y,W,H,0xfdfcf6);
    for(double A=Step*.5;A<W;A+=Step){UI.Dot(X+A,Y,Step*.29,Ground);UI.Dot(X+A,Y+H,Step*.29,Ground);}
    const int Down=FMath::RoundToInt(H/Step);for(int I=0;I<Down;++I){const double A=(I+.5)*H/Down;UI.Dot(X,Y+A,Step*.29,Ground);UI.Dot(X+W,Y+A,Step*.29,Ground);}
    const double Pw=W-E*2,Ph=H-E*2-W*.095;PhotoFile(UI,File,X+E,Y+E,Pw,Ph,Kind==IssueUpside);
    const double Cy=Y+H-E*.72-W*.045;UI.Txt(G.S.Nation.Name,X+E+1,Cy,W*.066,0x23303a,0,W*.5,1,true);UI.Txt(N(Value),X+W-E-1,Cy,W*.078,0x23303a,2,0,1,true);
    if(Kind==IssueRare)UI.Round(X+E,Y+E,Pw,3,1,0xe0b13a);DrawFlag(UI,X+W-E-W*.15,Y+E+W*.03,W*.12,W*.08,G.S.Nation,0);
}
const FTIPhoto* Chosen(const FSim& G)
{
    const auto& All=G.S.Album.Photos;auto Free=[&](const FTIPhoto& Q){return !G.S.Stamps.Issued.ContainsByPredicate([&](const auto& One){return One.Photo==Q.Id;});};
    if(const auto* Q=All.FindByPredicate([&](const auto& One){return One.Id==Pick;});Q&&Free(*Q))return Q;
    for(const auto& Q:All)if(Free(Q)){Pick=Q.Id;return &Q;}
    return nullptr;
}
void StampScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;const auto& S=G.S.Stamps;double X,Y;UI.Frame(X,Y,1216,708,TEXT("邮票"),Harbor::Stamp);if(S.Earned)UI.Chip(X+190,Y+30,150,TEXT("收入  ")+Dollars(S.Earned),Leaf,Pine,32);
    // The album: a row for every theme, four stamps make a set
    const double A=X+24,U=Y+106;constexpr uint32 Page=0x2d4452;UI.Round(A,U,730,578,20,Page);
    for(int T=0;T<CountThemes;++T)
    {
        const double V=U+16+T*139;TArray<const FTIStamp*> Mine;for(int I=S.Issued.Num()-1;I>=0;--I)if(ThemeOf(S.Issued[I].Subject)==T)Mine.Add(&S.Issued[I]);
        if(T)UI.Rect(A+20,V-8,690,1,White,.12);UI.Txt(ThemeNames[T],A+24,V+42,19,White,0,0,1,true);UI.Txt(Ratio(FMath::Min(SetSize,Mine.Num()),SetSize),A+24,V+70,15,S.Sets&1<<T?0xffd97a:0xb8cad5,0,0,1,true);if(S.Sets&1<<T)UI.Icon(Trophy,A+40,V+100,30);
        for(int I=0;I<SetSize;++I)
        {
            const double L=A+100+I*154,W=142;const int At=FMath::Max(0,Mine.Num()-SetSize)+I;
            if(!Mine.IsValidIndex(At)){UI.Round(L,V+6,W,W*.74,6,White,.07);continue;}
            const auto& Q=*Mine[At];FArrive In(UI,T*2+I,UI.PageSince);DrawStamp(UI,L,V+6,W,Q.File,Q.Kind,Q.Kind==IssueRare?20:5,Page);UI.Hit(L,V+6,W,W*.74,NAME_None,0,0,TEXT("第 ")+N(Q.Day)+TEXT(" 天  ")+IssueNames[Q.Kind]+TEXT("  ")+Dollars(Q.Sold)+TEXT(" / ")+Dollars(Q.Worth));
        }
    }
    // The press
    const double R=X+768,W=424;UI.Card(R,U,W,578,20);const auto* Q=Chosen(G);
    if(!Q){UI.Icon(Harbor::Camera,R+W*.5,U+220,130);UI.Button(R+92,U+330,W-184,60,TEXT("拍照"),TEXT("Page"),int(EPage::Postcard),0,Primary,Harbor::Camera);return;}
    DrawStamp(UI,R+62,U+26,300,Q->File,P.Tab==IssueUpside?int(IssueUpside):IssuePlain,P.Tab==IssueRare?20:5,Fresh);
    if(G.S.Album.Photos.Num()>1)for(int Way:{-1,1}){const double C=R+(Way<0?32:W-32),O=UI.Hover(C-22,U+116,44,44,TEXT("StampPhoto"),Way);UI.Dot(C,U+138,21,Soft,.7+.3*O);Arrow(UI,C,U+138,7,3,O>.3?Sea:Ink,Way);}
    UI.Txt(PhotoCaption(*Q),R+W*.5,U+272,16.5,Ink,1,W-50,1,true);UI.Rating(R+W*.5-56,U+300,22,Q->Score*.05);
    P.Tab=FMath::Clamp(P.Tab,0,int(CountIssues)-1);static const TCHAR* Odd[CountIssues]={TEXT(""),TEXT("相片 70 分以上溢价"),TEXT("信誉 −4")};
    for(int I=0;I<CountIssues;++I)
    {
        const double V=U+326+I*56;const bool On=P.Tab==I;const double O=UI.Hover(R+20,V,W-40,50,TEXT("Tab"),I);UI.Round(R+20,V,W-40,50,16,On?Ink:Soft,On?1.:.7+.3*O);UI.Txt(IssueNames[I],R+40,V+25.5,17.5,On?White:Ink,0,0,1,true);UI.Txt(Odd[I],R+126,V+25.5,14,On?0xb8cad5:Muted);UI.Txt(TEXT("约 ")+Dollars(StampWorth(G,Q->Id,I)),R+W-38,V+25.5,17,On?0xffd97a:Pine,2,0,1,true);
    }
    const auto Why=StampIssue(G,Q->Id,P.Tab);UI.Button(R+20,U+506,W-130,54,TEXT("发行"),TEXT("StampIssue"),Q->Id,P.Tab,Primary,Harbor::Stamp,Why.IsEmpty(),Why);UI.Button(R+W-100,U+506,80,54,FString(),TEXT("Page"),int(EPage::Postcard),0,OnLight,Harbor::Camera);
}
}
bool StampPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Stamps)return false;
    StampScreen(UI);return true;
}
bool StampCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;
    if(Id==TEXT("StampPhoto"))
    {
        const auto& All=G.S.Album.Photos;if(All.IsEmpty())return true;int At=FMath::Max(0,All.IndexOfByPredicate([&](const auto& One){return One.Id==Pick;}));
        for(int I=0;I<All.Num();++I){At=(At+(A<0?-1:1)+All.Num())%All.Num();if(!G.S.Stamps.Issued.ContainsByPredicate([&](const auto& One){return One.Photo==All[At].Id;}))break;}
        Pick=All[At].Id;return true;
    }
    if(Id==TEXT("StampIssue"))
    {
        if(auto* One=IssueStamp(G,A,B)){One->File=KeepPhotoFile(One->File,TEXT("stamp_")+FString::FromInt(G.S.Stamps.Started*1000+One->Id)+TEXT("_")+One->File);P.Sfx(SfxReward);P.Tab=0;}return true;
    }
    return false;
}
}
