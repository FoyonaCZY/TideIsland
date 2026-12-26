#include "HarborHUD.h"
#include "TideIsland.h"
using namespace Harbor;
void AHarborHUD::SystemScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;
    double X,Y;
    if(P.Page==EPage::Settings)
    {
        Frame(X,Y,860,610,TEXT("设置"),Gear);
        // Left: how it looks and sounds. Right: how it plays.
        const double L0=X+30,R0=X+440,Wide=390;
        auto Group=[&](double Gx,double Gy,double Tall,const TCHAR* Name){Card(Gx,Gy,Wide,Tall,20);Txt(Name,Gx+20,Gy+27,17.5,Ink,0,0,1,true);};
        auto Row=[&](double Gx,double Gy,int Picture,const TCHAR* Name,const FString& Info)
        {
            Dot(Gx+38,Gy,20,Soft);Icon(Picture,Gx+38,Gy,28);Txt(Name,Gx+68,Info.IsEmpty()?Gy:Gy-10,17,Ink,0,0,1,true);if(!Info.IsEmpty())Txt(Info,Gx+68,Gy+12,13.5,Muted,0,250);
        };
        Group(L0,Y+108,250,TEXT("画面"));
        Row(L0,Y+176,Picture,TEXT("画质"),FString());
        Segments(L0+20,Y+202,Wide-40,38,{TEXT("最低"),TEXT("低"),TEXT("高"),TEXT("最高")},P.Quality,TEXT("PrefTo"),2);
        Row(L0,Y+274,Eye,TEXT("界面缩放"),FString());Stepper(L0+206,Y+256,166,N(P.HudScale)+TEXT("%"),TEXT("Pref"),3,5);
        Row(L0,Y+326,Phone,TEXT("全屏"),FString());Switch(L0+322,Y+312,P.Fullscreen(),TEXT("Pref"),8,1);
        Group(L0,Y+372,144,TEXT("音频"));
        Row(L0,Y+437,Umbrella,TEXT("环境音"),FString());Stepper(L0+206,Y+419,166,N(P.Ambience)+TEXT("%"),TEXT("Pref"),9,10);
        Row(L0,Y+488,Bell,TEXT("音效"),FString());Stepper(L0+206,Y+470,166,N(P.Volume)+TEXT("%"),TEXT("Pref"),1,10);
        Group(R0,Y+108,130,TEXT("时间"));
        Row(R0,Y+184,Clock,TEXT("单日时长"),FString());Stepper(R0+206,Y+166,166,FString::Printf(TEXT("%.0f 分钟"),P.Duration*16/60.),TEXT("Pref"),4,5);
        Group(R0,Y+252,264,TEXT("游戏"));
        Row(R0,Y+322,Arrows,TEXT("边缘滚屏"),FString());Switch(R0+322,Y+308,P.Edges,TEXT("Pref"),10,1);
        Row(R0,Y+387,Book,TEXT("新手引导"),FString());Switch(R0+322,Y+373,P.ShowGuide,TEXT("Pref"),6,1);
        Row(R0,Y+452,Sleepy,TEXT("减弱动效"),FString());Switch(R0+322,Y+438,P.Subtle,TEXT("Pref"),7,1);
        PageButton(X+260,Y+538,164,46,TEXT("帮助"),EPage::Help,Question);
        PageButton(X+436,Y+538,164,46,TEXT("存档"),EPage::Saves,Book);
        return;
    }
    // Nothing to see here (any more): straight back. No button should lead here, the playthrough and the random player listen for this line.
    if(P.Testing)UE_LOG(LogTideIsland,Warning,TEXT("Unknown button: nothing is drawn on page %d"),int(P.Page));
    Captain->Show(Captain->IsPlaying?EPage::Play:EPage::Title);
}
