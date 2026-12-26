#include "HarborManual.h"
#include "HarborTerms.h"
#include "HarborIsle.h"
#include "HarborKit.h"
#include "IslandCaptain.h"

using namespace Harbor;

namespace
{
constexpr double Wide=1200,Tall=704,Inner=1148;
struct FOpen {int Tab=-1;double Page=-1,Since=0;} Open_;

// One key of the keyboard. Down 0..1 presses it.
void Cap(AHarborHUD& UI,double X,double Y,double W,double H,const FString& Key,double Down=0,bool Lit=false)
{
    UI.Round(X-1.2,Y-1.2,W+2.4,H+4.8,H*.30,Lit?0x0a7c72:0xbccad2);UI.Round(X,Y+Down*2.2,W,H-1,H*.27,Lit?Sea:Fresh);
    UI.Txt(Key,X+W*.5,Y+H*.47+Down*2.2,H*.52,Lit?White:Ink,1,W-6,1,true);
}
double CapWide(const AHarborHUD& UI,const FString& Key,double H){return FMath::Max(H,UI.Len(Key,H*.52,0,true)+H*.55);}
// Running text in which [B] stands as a key.
void Keyed(AHarborHUD& UI,const FString& Text,double X,double CY,double Size,double Wrap,double Step,int Limit)
{
    const auto Rows=UI.Wrapped(Text,Size,Wrap-16,Limit);const double High=Size*1.42;
    for(int R=0;R<Rows.Num();++R)
    {
        const FString& Row=Rows[R];const double Y=CY+R*Step;double A=X;
        for(int I=0;I<Row.Len();)
        {
            int End=I;
            if(Row[I]==TEXT('['))
            {
                while(End<Row.Len()&&Row[End]!=TEXT(']'))++End;
                const FString Key=Row.Mid(I+1,End-I-1);const double W=CapWide(UI,Key,High);Cap(UI,A+2,Y-High*.52,W,High,Key);A+=W+5;I=End+1;continue;
            }
            while(End<Row.Len()&&Row[End]!=TEXT('['))++End;
            A+=UI.Txt(Row.Mid(I,End-I),A,Y,Size,Muted);I=End;
        }
    }
}
// A picture of a cause and what comes of it: up to three things with dots between them.
struct FThing {int Kind=-1,Icon=-1,Good=-1;};
struct FNote {const TCHAR* Name;const TCHAR* Text;TArray<FThing> Things;};
const TArray<FNote>& Notes()
{
    using namespace Tide;auto Lot=[](int K){FThing T;T.Kind=K;return T;};auto Sign_=[](int K){FThing T;T.Icon=K;return T;};auto Ware=[](int K){FThing T;T.Good=K;return T;};
    static const TArray<FNote> All={
    {TEXT("国民"),TEXT("有空房、有岗位、生活安稳，就会有新国民迁入。"),{Lot(Home),Sign_(Hammer),Sign_(Friends)}},
    {TEXT("双币财政"),TEXT("工资与基建用贝元结算；进口燃油、药品与设备需付美元。"),{Sign_(Coin),Sign_(Arrows),Sign_(Dollar)}},
    {TEXT("出口"),TEXT("向海外出售物资赚取外汇；开启自动出口可每日装船。"),{Ware(Coconuts),Lot(CargoPort),Sign_(Dollar)}},
    {TEXT("税收"),TEXT("调高税率能充实国库，也会拉低支持率。"),{Sign_(Receipt),Sign_(Coin),Sign_(Angry)}},
    {TEXT("基建"),TEXT("十项公共服务在运力超过需求时升级；削减预算会降低效率。"),{Lot(School),Lot(Hospital),Lot(Police)}},
    {TEXT("土地分区"),TEXT("划定分区，或在建造栏选“民营”划地，国民会出资建房开店；利润不足则无人投资。"),{Sign_(Foldout),Lot(Mall),Sign_(Receipt)}},
    {TEXT("过境"),TEXT("途经海峡与领空的船只航班均可收费；费率过高会导致绕航。"),{Sign_(Ship),Sign_(Dollar),Sign_(Plane)}},
    {TEXT("渔权"),TEXT("出售捕鱼权可快速创汇，但会消耗鱼群并引起渔民不满。"),{Ware(Tide::Fish),Sign_(Dollar),Sign_(Angry)}},
    {TEXT("大选"),TEXT("每 56 天举行大选，得票过半方可连任；竞选承诺须按期兑现。"),{Sign_(Megaphone),Sign_(Harbor::Vote),Sign_(Trophy)}},
    {TEXT("外交"),TEXT("五国使节会登门提议条约，签署后须履行附带条件。"),{Sign_(EmbassyIcon),Sign_(Handshake),Sign_(Dollar)}},
    {TEXT("大潮"),TEXT("每 14 天迎来一次天文大潮，低洼地带需靠海堤与红树林防护。"),{Sign_(Harbor::Wave),Lot(SeaWall),Lot(Mangrove)}},
    {TEXT("印钞"),TEXT("增发货币可解燃眉之急，随后数周将推高全岛物价。"),{Lot(CentralBank),Sign_(Coin),Sign_(Trend)}}};
    return All;
}
void Strip(AHarborHUD& UI,const FNote& Note,double X,double Y,double W,double H)
{
    auto& P=*UI.Captain;const double Cy=Y+H*.5;UI.Round(X,Y,W,H,16,Ice);const int Many=Note.Things.Num();
    for(int I=0;I<Many;++I)
    {
        const auto& One=Note.Things[I];const double C=X+W*(I+.5)/Many,Hop=P.Subtle?0.:4.*FMath::Max(0.,FMath::Sin(P.T*2.2-I*1.1));
        if(One.Kind>=0)UI.Drawing(One.Kind,C,Cy-Hop,H*.86);else if(One.Good>=0)UI.Good(One.Good,C,Cy-Hop,H*.66);else UI.Icon(One.Icon,C,Cy-Hop,H*.62);
        if(I)for(int K=0;K<3;++K)UI.Dot(X+W*I/Many-9+K*9,Cy,2.8,Sea,P.Subtle?.7:.3+.7*FMath::Max(0.,FMath::Sin(P.T*4-K*.9)));
    }
}
// The mouse with one of its parts in colour: 0 left, 1 wheel, 2 right.
void Mouse(AHarborHUD& UI,double X,double Y,int Part)
{
    UI.Round(X,Y+2,34,46,16,0xc3ced5);UI.Round(X,Y,34,46,16,Fresh);UI.Round(X+1.5,Y+1.5,31,43,15,0xf7f9fb);
    if(Part==0){UI.Round(X+1.5,Y+1.5,15,20,8,Sea);UI.Rect(X+9,Y+10,7.5,11.5,Sea);UI.Rect(X+1.5,Y+14,10,7.5,Sea);}
    if(Part==2){UI.Round(X+17.5,Y+1.5,15,20,8,Sea);UI.Rect(X+17.5,Y+10,7.5,11.5,Sea);UI.Rect(X+22.5,Y+14,10,7.5,Sea);}
    UI.Rect(X+16.4,Y+2,1.2,20,0xc3ced5);UI.Rect(X+2,Y+21.5,30,1.2,0xc3ced5);UI.Round(X+14,Y+7,6,11,3,Part==1?Sea:0x9fb0ba);
}
void Keyboard(AHarborHUD& UI,double X,double Y,double Since)
{
    auto& P=*UI.Captain;const double T=P.T;
    auto Title=[&](double A,double U,const TCHAR* Name){UI.Txt(Name,A+20,U+28,19,Ink,0,0,1,true);};
    auto Line=[&](double A,double U,std::initializer_list<const TCHAR*> Keys,const TCHAR* Text,double Far)
    {
        double At=A;for(const TCHAR* Key:Keys){const double W=CapWide(UI,Key,30);Cap(UI,At,U-16,W,30,Key);At+=W+5;}UI.Txt(Text,A+Far,U,16,Ink);
    };
    {
        // Feet and eyes
        FArrive In(UI,0,Since);const double A=X,W=356;UI.Card(A,Y,W,584,20);Title(A,Y,TEXT("视角"));
        const int Beat=P.Subtle?-1:int(T*1.6)%4;const double K=46,Bx=A+30,By=Y+62;
        Cap(UI,Bx+K+6,By,K,K-2,TEXT("W"),Beat==0,Beat==0);Cap(UI,Bx,By+K+6,K,K-2,TEXT("A"),Beat==1,Beat==1);Cap(UI,Bx+K+6,By+K+6,K,K-2,TEXT("S"),Beat==2,Beat==2);Cap(UI,Bx+K*2+12,By+K+6,K,K-2,TEXT("D"),Beat==3,Beat==3);
        const TCHAR* What[]={TEXT("选中 / 查看"),TEXT("缩放，按住旋转"),TEXT("按住平移")};const int Part[]={0,1,2};
        for(int I=0;I<3;++I){const double U=Y+186+I*62;Mouse(UI,A+34,U,Part[I]);UI.Txt(What[I],A+92,U+23,16.5,Ink);}
        UI.Rect(A+20,Y+384,W-40,1,Rule);
        Line(A+30,Y+416,{TEXT("Q"),TEXT("E")},TEXT("旋转镜头"),104);Line(A+30,Y+458,{TEXT("Home")},TEXT("重置镜头"),104);Line(A+30,Y+500,{TEXT("F12")},TEXT("拍照"),104);Line(A+30,Y+542,{TEXT("Esc")},TEXT("菜单"),104);
    }
    {
        // Every page has a key. In a running game a click opens it.
        FArrive In(UI,1,Since);const double A=X+372,W=404;UI.Card(A,Y,W,584,20);Title(A,Y,TEXT("页面"));
        struct FDoor{const TCHAR* Key;const TCHAR* Name;EPage Page;int Icon;};
        static const FDoor Doors[]={{TEXT("B"),TEXT("建造"),EPage::Build,Tools},{TEXT("N"),TEXT("国情"),EPage::Nation,Layers},{TEXT("K"),TEXT("财政"),EPage::Treasury,Harbor::Bank},{TEXT("U"),TEXT("贸易"),EPage::Trade,Container},{TEXT("T"),TEXT("过境"),EPage::Transit,Ship},{TEXT("G"),TEXT("旅游"),EPage::Tourism,Plane},
            {TEXT("P"),TEXT("政治"),EPage::Politics,Harbor::Vote},{TEXT("O"),TEXT("外交"),EPage::Abroad,EmbassyIcon},{TEXT("I"),TEXT("新闻"),EPage::News,Newspaper},{TEXT("Tab"),TEXT("手机"),EPage::Phone,Phone},{TEXT("J"),TEXT("目标"),EPage::Journal,Trophy},{TEXT("M"),TEXT("地图"),EPage::Map,Foldout},{TEXT("C"),TEXT("店铺"),EPage::Stores,Shopfront},{TEXT("Z"),TEXT("日历"),EPage::Calendar,Calendar}};
        const double Cw=(W-44)*.5;
        for(int I=0;I<int(UE_ARRAY_COUNT(Doors));++I)
        {
            const auto& D=Doors[I];const double Q=A+18+(I%2)*(Cw+8),U=Y+56+(I/2)*74;const double Over=P.IsPlaying?UI.Hover(Q,U,Cw,66,TEXT("Page"),int(D.Page)):0.;const double Lift=Over*2;
            if(Over>.02)UI.Shade(Q,U-Lift,Cw,66,16,.14*Over);UI.Round(Q,U-Lift,Cw,66,16,Over>.02?Leaf:Soft,.85);
            const double Kw=CapWide(UI,D.Key,34);Cap(UI,Q+12,U+15-Lift,Kw,34,D.Key);UI.Txt(D.Name,Q+20+FMath::Max(Kw,34.),U+33-Lift,17.5,Ink,0,0,1,true);UI.Icon(D.Icon,Q+Cw-32,U+33-Lift,40);
        }
    }
    {
        FArrive In(UI,2,Since);const double A=X+792,W=356;UI.Card(A,Y,W,284,20);Title(A,Y,TEXT("建造"));
        Line(A+24,Y+72,{TEXT("R")},TEXT("旋转"),110);Line(A+24,Y+112,{TEXT("V")},TEXT("外观"),110);Line(A+24,Y+152,{TEXT("F")},TEXT("吸取"),110);Line(A+24,Y+192,{TEXT("X")},TEXT("拆除"),110);Line(A+24,Y+232,{TEXT("Ctrl"),TEXT("Z")},TEXT("撤销"),110);
    }
    {
        FArrive In(UI,3,Since);const double A=X+792,U=Y+300,W=356;UI.Card(A,U,W,284,20);Title(A,U,TEXT("时间"));
        Line(A+24,U+72,{TEXT("空格")},TEXT("暂停"),130);Line(A+24,U+112,{TEXT("1"),TEXT("2"),TEXT("3")},TEXT("倍速"),130);Line(A+24,U+152,{TEXT("F5"),TEXT("F9")},TEXT("快速存档 / 读取"),130);
    }
}
void ManualScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("帮助"),Question);
    UI.Tabs(X+248,Y+25,800,{TEXT("入门"),TEXT("按键"),TEXT("政务"),TEXT("危机"),TEXT("名词")});P.Tab=FMath::Clamp(P.Tab,0,4);
    if(Open_.Page!=UI.PageSince||Open_.Tab!=P.Tab){Open_.Since=Open_.Page!=UI.PageSince?UI.PageSince:P.T;Open_.Page=UI.PageSince;Open_.Tab=P.Tab;}
    const double Left=X+26,Top=Y+100;if(P.Tab==1){Keyboard(UI,Left,Top,Open_.Since);return;}if(P.Tab==4){Harbor::TermScreen(UI,Left,Top,Inner,584);return;}
    const double Cw=(Inner-16)*.5,Ch=284;const int First=P.Tab?(P.Tab-1)*4:0;
    for(int I=0;I<4;++I)
    {
        FArrive In(UI,I,Open_.Since);const double A=Left+(I%2)*(Cw+16),U=Top+(I/2)*(Ch+16);const auto& Note=Notes()[First+I];
        UI.Card(A,U,Cw,Ch,20);Strip(UI,Note,A+14,U+14,Cw-28,142);UI.Txt(Note.Name,A+22,U+183,21,Ink,0,0,1,true);Keyed(UI,Note.Text,A+22,U+217,17,Cw-44,28,2);
    }
}
}
namespace Harbor
{
bool ManualPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::Help)return false;
    ManualScreen(UI);return true;
}
}
