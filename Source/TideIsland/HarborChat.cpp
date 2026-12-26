#include "HarborChat.h"
#include "HarborHUD.h"
#include "IslandGroup.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double ChatText=16.5,ChatRow=23.5,ChatFace=38,ChatTop=94,ChatLow=68;
constexpr uint32 ChatMine=0xa9ecd9,ChatBack=0xecf0f3,ChatRed=0xf0603f;
struct FBubble {int Line=-1;double Top=0,Tall=0,Wide=0;TArray<FString> Rows;bool Stamp=false,Head=true,News=false;};
// What the screen remembers between frames. Nothing here is part of a save.
struct FChatView
{
    int Epoch=-1,Count=-1,Open=-1,Fresh=-1;
    double Full=0,At=0,Show=0,Wait=0,Reveal=0;
    bool Typing=false;
    TArray<FBubble> List;
};
FChatView ChatView;
struct FToast {FTIGroupLine Line;double Born=0;};
TArray<FToast> Toasts;
int ToastEpoch=-1,ToastCount=0;

FString ChatStamp(const FSim& G,const FTIGroupLine& Line)
{
    const FString Clock=FString::Printf(TEXT("%d:%02d"),Line.Minute/60,Line.Minute%60);
    const int Ago=G.S.Day-Line.Day;
    return Ago<=0?Clock:Ago==1?TEXT("昨天 ")+Clock:Ago<7?FString(Tide::WeekdayName(Line.Day))+TEXT(" ")+Clock:N(Ago)+TEXT(" 天前");
}
TArray<TPair<FString,FString>> PacketShares(const FString& Text)
{
    TArray<TPair<FString,FString>> Out;TArray<FString> Parts;Text.ParseIntoArray(Parts,TEXT(";"));
    for(const auto& Part:Parts){FString Name,Sum;if(Part.Split(TEXT("="),&Name,&Sum))Out.Emplace(Name,Sum);}
    return Out;
}
void ArrangeChat(AHarborHUD& UI,const FSim& G,double Room)
{
    const auto& Lines=G.S.Group.Lines;
    ChatView.List.Reset();
    double Y=14;
    const int First=G.S.Group.Count-Lines.Num(); // serial of the oldest line kept
    for(int I=0;I<Lines.Num();++I)
    {
        const auto& Line=Lines[I];
        FBubble B;B.Line=I;
        const auto* Last=I?&Lines[I-1]:nullptr;
        B.Stamp=!Last||Last->Day!=Line.Day||Line.Minute-Last->Minute>=50;
        B.News=ChatView.Fresh>=0&&First+I==ChatView.Fresh&&I>0;
        B.Head=!Last||B.Stamp||B.News||Last->Speaker!=Line.Speaker||Last->Kind!=Line.Kind;
        if(B.News)Y+=30;
        if(B.Stamp)Y+=32;
        Y+=B.Head?11:5;
        B.Top=Y;
        if(Line.Kind==1)B.Tall=76+(ChatView.Open==First+I?PacketShares(Line.Text).Num()*25.+10:0);
        else if(Line.Speaker==Tide::SystemLine){B.Rows=UI.Wrapped(Line.Text,13.5,Room-60);B.Tall=B.Rows.Num()*20;}
        else
        {
            B.Rows=UI.Wrapped(Line.Text,ChatText,Room-150);
            for(const auto& Row:B.Rows)B.Wide=FMath::Max(B.Wide,UI.Len(Row,ChatText));
            B.Wide+=26;B.Tall=B.Rows.Num()*ChatRow+16+(B.Head&&Line.Speaker!=Tide::VillageHead?19:0);
        }
        Y+=B.Tall;
        ChatView.List.Add(MoveTemp(B));
    }
    if(ChatView.Typing)Y+=62;
    ChatView.Full=Y+12;
}
void TypingDots(AHarborHUD& UI,double X,double Y,double T)
{
    for(int I=0;I<3;++I)UI.Dot(X+I*13,Y-FMath::Max(0.,FMath::Sin(T*7.-I*.9))*4.,3.6,Ghost);
}
void ChatScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& Group=G.S.Group;
    const FScreen S=PhoneApp(UI,ChatBack);
    const double Top=S.Y+ChatTop,Bottom=S.Y+S.H-ChatLow,Tall=Bottom-Top;
    // Opening the page starts at the newest line. The wheel moves through older ones.
    if(P.Scroll==0||ChatView.Epoch!=P.Epoch)
    {
        ChatView.Epoch=P.Epoch;ChatView.At=ChatView.Show=0;ChatView.Count=-1;ChatView.Open=-1;
        ChatView.Fresh=Group.Unread>0&&Group.Unread<Group.Lines.Num()?Group.Count-Group.Unread:-1;
        P.Scroll=1000;
    }
    const int Moved=P.Scroll-1000;P.Scroll=1000;
    const bool Typing=Group.Soon.Num()>0;
    if(ChatView.Count!=Group.Count||ChatView.Typing!=Typing)
    {
        const double Before=ChatView.Full;const bool Known=ChatView.Count>=0;
        ChatView.Count=Group.Count;ChatView.Typing=Typing;ArrangeChat(UI,G,S.W);
        if(Known&&!P.Subtle&&ChatView.At<30)ChatView.Show+=FMath::Max(0.,ChatView.Full-Before);
    }
    if(Moved)ChatView.At-=Moved*84;
    ChatView.At=FMath::Clamp(ChatView.At,0.,FMath::Max(0.,ChatView.Full-Tall));
    ChatView.Show=P.Subtle?ChatView.At:FMath::FInterpTo(ChatView.Show,ChatView.At,UI.Dt,11.);
    ChatView.Reveal+=UI.Dt;
    const double Base=FMath::Max(0.,Tall-ChatView.Full); // few lines: start at the top
    auto Y0=[&](double V){return Bottom-(ChatView.Full-V)+ChatView.Show-Base;};
    auto Slab=[&](double X,double Y,double W,double H,double R,uint32 Paint)
    {
        const double A=FMath::Max(Y,Top-16),B=FMath::Min(Y+H,Bottom+16);
        if(B-A>4)UI.Round(X,A,W,B-A,FMath::Min(R,(B-A)*.5),Paint);
    };
    auto In=[&](double CY){return CY>Top-10&&CY<Bottom+10;};
    const int First=Group.Count-Group.Lines.Num();
    for(const auto& B:ChatView.List)
    {
        const auto& Line=Group.Lines[B.Line];
        double Y=Y0(B.Top);
        if(Y>Bottom+20||Y+B.Tall<Top-20)continue;
        if(B.Stamp&&In(Y-20))UI.Txt(ChatStamp(G,Line),S.X+S.W*.5,Y-(B.Head?25:19),13,Muted,1);
        if(B.News&&In(Y-46))
        {
            const double U=Y-(B.Stamp?56:26);
            if(In(U)){UI.Rect(S.X+22,U,S.W*.5-76,1,0xcbd5db);UI.Rect(S.X+S.W*.5+54,U,S.W*.5-76,1,0xcbd5db);UI.Txt(TEXT("新消息"),S.X+S.W*.5,U,13,0x0b7d73,1,0,1,true);}
        }
        if(Line.Speaker==Tide::SystemLine){for(int I=0;I<B.Rows.Num();++I)if(In(Y+10+I*20))UI.Txt(B.Rows[I],S.X+S.W*.5,Y+10+I*20,13.5,Muted,1);continue;}
        const bool Own=Line.Speaker==Tide::VillageHead;
        if(Line.Kind==1)
        {
            const double X=S.X+S.W-16-ChatFace-8-236;const bool Wide=B.Tall>80;
            Slab(X,Y,236,76,14,ChatRed);
            if(In(Y+38))
            {
                UI.Icon(RedPacket,X+34,Y+31,44);
                double Sum=0;for(const auto& Share:PacketShares(Line.Text))Sum+=FCString::Atod(*Share.Value);
                UI.Txt(TEXT("总统的红包"),X+64,Y+22,17,White,0,150,1,true);
                UI.Txt(N(FMath::RoundToInt(Sum)),X+64,Y+43,15,0xffe1d6,0,160,1,true);
                UI.Txt(Wide?TEXT("收起"):TEXT("详情"),X+16,Y+66,12.5,0xffe1d6);
                UI.Hits.Add({X,FMath::Max(Y,Top),236,FMath::Min(76.,Bottom-Y),TEXT("ChatPacketOpen"),First+B.Line,0});
            }
            if(Wide)
            {
                const auto List=PacketShares(Line.Text);
                Slab(X,Y+80,236,List.Num()*25.+6,12,White);
                double Most=0;for(const auto& Share:List)Most=FMath::Max(Most,FCString::Atod(*Share.Value));
                for(int I=0;I<List.Num();++I)
                {
                    const double U=Y+96+I*25,Seen=FMath::Clamp((ChatView.Reveal-.18*I)*5.,0.,1.);
                    if(!In(U)||Seen<=0)continue;
                    const bool Best=FCString::Atod(*List[I].Value)>=Most;
                    UI.Txt(List[I].Key,X+14,U,14.5,Ink,0,76,Seen);
                    if(Best)UI.Txt(TEXT("手气最好"),X+94,U,12.5,Amber,0,0,Seen,true);
                    UI.Txt(List[I].Value,X+222,U,14.5,Best?Amber:Muted,2,0,Seen,Best);
                }
            }
            if(In(Y+19))UI.Icon(Crown,S.X+S.W-16-ChatFace*.5,Y+19,34);
            continue;
        }
        if(Own)
        {
            const double X=S.X+S.W-16-ChatFace-8-B.Wide;
            Slab(X,Y,B.Wide,B.Tall,15,ChatMine);
            for(int I=0;I<B.Rows.Num();++I){const double U=Y+8+ChatRow*(I+.5);if(In(U))UI.Txt(B.Rows[I],X+13,U,ChatText,0x0e3b35);}
            if(B.Head&&In(Y+19)){UI.Dot(S.X+S.W-16-ChatFace*.5,Y+19,ChatFace*.5,Gold);UI.Icon(Crown,S.X+S.W-16-ChatFace*.5,Y+18,25);}
            continue;
        }
        const double X=S.X+16+ChatFace+8;
        double U0=Y;
        if(B.Head)
        {
            if(In(Y+20)){UI.Dot(S.X+16+ChatFace*.5,Y+20,ChatFace*.5,0xcfe6ef);UI.Face(Line.Face,S.X+16+ChatFace*.5,Y+20,ChatFace);}
            if(Line.Speaker>0&&In(Y+20))UI.Hits.Add({S.X+16,Y,ChatFace,ChatFace,TEXT("ChatWho"),Line.Speaker,0});
            if(In(Y+7))UI.Txt(Line.Name,X+3,Y+7,13,Muted);
            U0+=19;
        }
        Slab(X,U0,B.Wide,B.Tall-(B.Head?19:0),15,White);
        for(int I=0;I<B.Rows.Num();++I){const double U=U0+8+ChatRow*(I+.5);if(In(U))UI.Txt(B.Rows[I],X+13,U,ChatText,Ink);}
    }
    if(Typing)
    {
        const double Y=Y0(ChatView.Full-12-56);
        if(In(Y+20))
        {
            const auto& Next=Group.Soon[0];
            UI.Dot(S.X+16+ChatFace*.5,Y+20,ChatFace*.5,0xcfe6ef);UI.Face(Next.Face,S.X+16+ChatFace*.5,Y+20,ChatFace);
            UI.Round(S.X+16+ChatFace+8,Y+4,58,34,15,White);TypingDots(UI,S.X+16+ChatFace+24,Y+22,P.T);
        }
    }
    PhoneHeader(UI,S,TEXT("内阁（")+N(int(Tide::CountMembers))+TEXT("）"),0xf7f9fa);
    // Quick replies
    UI.Round(S.X,Bottom,S.W,ChatLow,45,0xf7f9fa);UI.Rect(S.X,Bottom,S.W,ChatLow-45,0xf7f9fa);UI.Rect(S.X,Bottom,S.W,1,Rule);
    double Wide=0;for(const TCHAR* Text:Tide::QuickReplies)Wide+=UI.Len(Text,15,0,true)+20;
    const double Space=(S.W-24-Wide)/3.;double X=S.X+12;
    for(int I=0;I<4;++I)
    {
        const FString Text=Tide::QuickReplies[I];const double W=UI.Len(Text,15,0,true)+20,A=UI.Hover(X,Bottom+11,W,33,TEXT("ChatReply"),I);
        UI.Round(X,Bottom+11,W,33,16,White);UI.Round(X,Bottom+11,W,33,16,Leaf,A);
        UI.Txt(Text,X+W*.5,Bottom+27.5,15,Ink,1,0,1,true);X+=W+FMath::Min(Space,12.);
    }
    UI.Round(S.X+S.W*.5-62,S.Y+S.H-9,124,5,2.5,Ink,.8);
}
}
namespace Harbor
{
FScreen PhoneApp(AHarborHUD& UI,uint32 Paint)
{
    const double PW=404,PH=FMath::Min(772.,UI.H-24),X=FMath::RoundToDouble((UI.W-PW)*.5),Y=FMath::RoundToDouble((UI.H-PH)*.5);
    UI.Hits.Add({0,0,UI.W,UI.H,TEXT("Page"),int(EPage::Phone),0});
    UI.Shade(X,Y,PW,PH,58,.42);
    UI.Round(X,Y,PW,PH,58,0x0f171d);UI.Round(X+3,Y+3,PW-6,PH-6,55,0x27343d);UI.Round(X+7,Y+7,PW-14,PH-14,51,0x0a1014);
    const FScreen S{X+13,Y+13,PW-26,PH-26};
    UI.Round(S.X,S.Y,S.W,S.H,45,Paint);
    UI.Hits.Add({X,Y,PW,PH,NAME_None,0,0});
    return S;
}
void PhoneHeader(AHarborHUD& UI,const FScreen& S,const FString& Title,uint32 Paint)
{
    auto& G=UI.Captain->Game;
    UI.Round(S.X,S.Y,S.W,ChatTop,45,Paint);UI.Rect(S.X,S.Y+45,S.W,ChatTop-45,Paint);UI.Rect(S.X,S.Y+ChatTop-1,S.W,1,Rule);
    UI.Txt(G.TimeText(),S.X+42,S.Y+25,15.5,Ink,1,0,1,true);
    UI.Round(S.X+S.W*.5-52,S.Y+11,104,28,14,0x0a1014);
    UI.Icon(Wifi,S.X+S.W-66,S.Y+24,20);
    UI.Round(S.X+S.W-50,S.Y+18,26,13,4,Ink,.35);UI.Round(S.X+S.W-48.5,S.Y+19.5,23*FMath::Clamp(double(G.S.Energy)/FMath::Max(1,G.S.Vigour()),.08,1.),10,3,Ink);
    const double A=UI.Hover(S.X+8,S.Y+50,40,38,TEXT("Page"),int(EPage::Phone),0);
    if(A>0)UI.Round(S.X+8,S.Y+50,40,38,14,Soft,A);
    UI.Stroke(S.X+31,S.Y+62,S.X+24,S.Y+69,2.6,Ink);UI.Stroke(S.X+24,S.Y+69,S.X+31,S.Y+76,2.6,Ink);
    UI.Txt(Title,S.X+S.W*.5,S.Y+69,17,Ink,1,S.W-110,1,true);
}
bool ChatPages(AHarborHUD& UI,EPage Page)
{
    if(Page!=EPage::GroupChat)return false;
    ChatScreen(UI);return true;
}
bool ChatCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    auto& G=P.Game;(void)B;
    if(Id==TEXT("ChatReply")){ChatView.At=0;Tide::QuickReply(G,A);return true;}
    if(Id==TEXT("ChatPacketOpen")){ChatView.Open=ChatView.Open==A?-1:A;ChatView.Reveal=0;ChatView.Count=-1;return true;}
    if(Id==TEXT("ChatWho"))
    {
        if(G.Here().Person(A)){P.Focus=A;P.Show(EPage::Person,A);}
        else G.Report(TEXT("不在当前岛屿"),false);
        return true;
    }
    return false;
}
void ChatTick(AIslandCaptain& P,float Dt)
{
    if(!P.IsPlaying)return;
    auto& G=P.Game;auto& Group=G.S.Group;
    if(P.Page!=EPage::GroupChat){ChatView.Wait=.7;if(Group.Soon.Num())Tide::FlushChat(G);return;}
    Group.Unread=0;
    if(Group.Soon.IsEmpty()){ChatView.Wait=.7;return;}
    ChatView.Wait-=Dt;
    if(ChatView.Wait>0)return;
    Tide::HurryChat(G);Group.Unread=0;P.Sfx(0);
    if(Group.Soon.Num())ChatView.Wait=FMath::Clamp(.55+Group.Soon[0].Text.Len()*.045,.8,2.4);
}
void ChatBanner(AHarborHUD& UI)
{
    auto& P=*UI.Captain;auto& G=P.Game;auto& Group=G.S.Group;
    if(P.Page!=EPage::Play)return;
    if(ToastEpoch!=P.Epoch||ToastCount>Group.Count){ToastEpoch=P.Epoch;ToastCount=Group.Count;Toasts.Reset();}
    // Lines that came in since the last look. A long sleep only shows the last few.
    for(int Serial=FMath::Max(ToastCount,Group.Count-3);Serial<Group.Count;++Serial)
    {
        const int At=Group.Lines.Num()-(Group.Count-Serial);
        if(!Group.Lines.IsValidIndex(At)||Group.Lines[At].Kind||Group.Lines[At].Speaker==Tide::VillageHead||Group.Lines[At].Speaker==Tide::SystemLine)continue;
        Toasts.Add({Group.Lines[At],P.T});
    }
    ToastCount=Group.Count;
    constexpr double Stay=6.5;
    Toasts.RemoveAll([&](const FToast& Toast){return P.T-Toast.Born>Stay;});
    while(Toasts.Num()>1)Toasts.RemoveAt(0);
    double Y=UI.H-104;
    for(int I=Toasts.Num()-1;I>=0;--I)
    {
        const auto& Toast=Toasts[I];const double Age=P.T-Toast.Born;
        const double In=P.Subtle?1.:1.-FMath::Pow(1.-FMath::Clamp(Age*4.2,0.,1.),3.),Out=FMath::Clamp((Stay-Age)*2.4,0.,1.);
        const auto Rows=UI.Wrapped(Toast.Line.Text,15.5,236,2);
        double Wide=UI.Len(Toast.Line.Name,13);for(const auto& Row:Rows)Wide=FMath::Max(Wide,UI.Len(Row,15.5));
        const double Tall=30+Rows.Num()*21.,X=22-(1.-In)*60;
        Y-=(Tall+7)*In;
        const double A=UI.Hover(X,Y,Wide+66,Tall,TEXT("Page"),int(EPage::GroupChat),0);
        const double Alpha=In*Out;
        UI.Shade(X,Y,Wide+66,Tall,17,.16*Alpha);UI.Round(X,Y,Wide+66,Tall,17,White,(.93+.07*A)*Alpha);
        UI.Dot(X+27,Y+Tall*.5,18,0xcfe6ef,Alpha);UI.Face(Toast.Line.Face,X+27,Y+Tall*.5,36,Alpha);
        UI.Txt(Toast.Line.Name,X+52,Y+15,13,Muted,0,0,Alpha);
        for(int Row=0;Row<Rows.Num();++Row)UI.Txt(Rows[Row],X+52,Y+33+Row*21,15.5,Ink,0,244,Alpha,false);
    }
}
}
