#include "HarborHUD.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

using namespace Harbor;

namespace
{
FString HarborResidentWork(const FTILand& Land,const FTIPerson& Resident)
{
    if(const auto* Place=Land.ById(Resident.Work))return FString(Place->Owner==Resident.Id?TEXT("经营 · "):TEXT("就职 · "))+Tide::Plans[Place->Kind].Label;
    if(Resident.Age<18)return TEXT("在校学习");
    if(Resident.Age>=67)return TEXT("退休生活");
    return TEXT("正在寻找工作");
}
FString HarborFriendship(int Affinity)
{
    return Affinity>=80?TEXT("亲密好友"):Affinity>=40?TEXT("朋友"):Affinity>0?TEXT("渐渐熟悉"):TEXT("初次见面");
}
int HarborIncoming(const FTISession& State,int Island)
{
    int Count=0;
    for(const auto& Cargo:State.Cargo)if(Cargo.To==Island)Count+=Cargo.Qty;
    return Count;
}
bool HarborShipWaiting(const FTISession& State,const FTICargo& Cargo)
{
    return Cargo.From!=Cargo.To&&State.Weather==Tide::Gale&&State.Lands[Cargo.From].Built(Tide::Beacon)==0&&State.Resilience==0;
}
FVector2D HarborIslandCenter(int Island)
{
    return FVector2D(Island==0?8.:5.,Island==1?-1.5:0.);
}
void HarborPaperCoast(AHarborHUD& Hud,UCanvas* Surface,int Island,FVector2D Center,double Scale)
{
    if(!Surface)return;
    constexpr int Samples=192,Layers=5;
    static TArray<FVector2D> Contours[Tide::Islands][Layers];
    const double Levels[Layers]={-.55,.05,.86,1.68,5.6};
    const uint32 Tints[Layers]={0x97c6ba,0xe2ca96,0xf1dda7,0xbacf95,0xb0c68c};
    const auto Origin=HarborIslandCenter(Island);
    if(Contours[Island][0].IsEmpty())for(int Layer=0;Layer<Layers;Layer++)
    {
        auto& Points=Contours[Island][Layer];Points.Reserve(Samples);
        for(int Index=0;Index<Samples;Index++)
        {
            const double Angle=2.*PI*Index/Samples;
            const FVector2D Direction(FMath::Cos(Angle),FMath::Sin(Angle));
            double Inner=0,Outer=27;
            for(int Iteration=0;Iteration<13;Iteration++)
            {
                const double Middle=(Inner+Outer)*.5;
                if(Tide::Coast(Island,Origin+Direction*Middle)>Levels[Layer])Inner=Middle;else Outer=Middle;
            }
            const auto At=Direction*((Inner+Outer)*.5);Points.Add(FVector2D(At.X,-At.Y));
        }
    }
    const auto Pixel=[&](FVector2D At){return (At+FVector2D(Hud.ShiftX,Hud.ShiftY))*Hud.Sc;};
    for(int Layer=0;Layer<Layers;Layer++)
    {
        FLinearColor Color=FLinearColor::FromSRGBColor(FColor(uint8(Tints[Layer]>>16),uint8(Tints[Layer]>>8),uint8(Tints[Layer]),255));
        Color.A=float(Hud.Opacity*(Layer==0?.38:1.));
        TArray<FCanvasUVTri> Triangles;Triangles.Reserve(Samples);
        for(int Index=0;Index<Samples;Index++)
        {
            FCanvasUVTri Triangle;
            Triangle.V0_Pos=Pixel(Center);
            Triangle.V1_Pos=Pixel(Center+Contours[Island][Layer][Index]*Scale);
            Triangle.V2_Pos=Pixel(Center+Contours[Island][Layer][(Index+1)%Samples]*Scale);
            Triangle.V0_UV=Triangle.V1_UV=Triangle.V2_UV=FVector2D::ZeroVector;
            Triangle.V0_Color=Triangle.V1_Color=Triangle.V2_Color=Color;
            Triangles.Add(Triangle);
        }
        FCanvasTriangleItem Item(Triangles,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;Surface->DrawItem(Item);
    }
}
}

void AHarborHUD::AtlasScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;
    Frame(X,Y,1260,708,TEXT("群岛航海图"),Foldout,FString(Tide::Isle[S.Local])+TEXT(" · ")+G.TimeText());
    Tabs(X+34,Y+108,1192,{TEXT("本岛导览"),TEXT("群岛航图")});
    const double MapX=X+34,MapY=Y+169,MapW=802,MapH=459;
    Round(MapX,MapY,MapW,MapH,21,0x9fcec6);
    Round(MapX+5,MapY+5,MapW-10,MapH-10,17,0xbddbd0);
    for(int i=0;i<11;i++)
    {
        const double WaveY=MapY+30+i*41;
        for(int j=0;j<5;j++)
        {
            const double WaveX=MapX+24+j*163+(i%2)*22;
            Stroke(WaveX,WaveY,WaveX+25,WaveY,1.1,0x70aaa6,.24);
            Stroke(WaveX+35,WaveY,WaveX+41,WaveY,1.1,0x70aaa6,.24);
        }
    }
    Hit(MapX,MapY,MapW,MapH,NAME_None);
    const double SideX=X+855,SideW=371;
    if(P.Tab==0)
    {
        auto Point=[&](FVector2D At){return FVector2D(MapX+MapW*.51+(At.X-7.)*10.3,MapY+MapH*.5-At.Y*10.3);};
        HarborPaperCoast(*this,Canvas.Get(),S.Local,Point(HarborIslandCenter(S.Local)),10.3);
        for(const auto& Zone:L.Zones)
        {
            const auto At=Point(Tide::Pt(Zone.Cell));
            const uint32 Tints[]={0xbacf95,0x6daf9b,0xd7b85f,0x659eaa,0xe8a972};
            Rect(At.X-4.5,At.Y-4.5,9,9,Tints[FMath::Clamp(Zone.Kind,0,4)],.4);
        }
        for(const auto& Place:L.Places)if(Tide::IsRoad(Place.Kind))
        {
            const auto At=Point(Tide::Pt(Place.Cell));
            Round(At.X-4.7,At.Y-4.7,9.4,9.4,2,0xf6edd0);
            for(const auto& Offset:Tide::Cardinal)if(const auto* Other=L.At(Place.Cell+Offset))if(Tide::IsRoad(Other->Kind))
            {
                const auto End=Point(Tide::Pt(Other->Cell));Stroke(At.X,At.Y,End.X,End.Y,4.8,0xf6edd0);
            }
        }
        for(int i=0;i<L.Nodes.Num();i++)
        {
            const auto& Node=L.Nodes[i];const auto At=Point(Tide::Pt(Node.Cell));
            if(Node.Kind==Tide::Tree){Dot(At.X,At.Y,3.6,0x6c9670,.8);Dot(At.X-1.5,At.Y-2.3,2.8,0x79a075);}
            else if(Node.Kind==Tide::Boulder)Round(At.X-3,At.Y-2.5,6,5,2,0x9da393);
            else if(Node.Kind==Tide::Pool||Node.Kind==Tide::TidePool)
            {
                Dot(At.X,At.Y,6,0x609f9d);Dot(At.X,At.Y,3.8,0x93cec5);
                Hit(At.X-9,At.Y-9,18,18,TEXT("GoTo"),i,2,Node.Kind==Tide::Pool?TEXT("前往钓点"):TEXT("前往潮池赶海"));
            }
            else if(Node.Kind==Tide::Vista)
            {
                Dot(At.X,At.Y,6,Gold);Icon(Camera,At.X,At.Y,12);
                Hit(At.X-9,At.Y-9,18,18,TEXT("GoTo"),i,2,TEXT("前往海边观景点"));
            }
        }
        for(const auto& Place:L.Places)if(!Tide::IsRoad(Place.Kind))
        {
            const auto At=Point(Tide::Pt(Place.Cell));
            const uint32 Tint=Place.Hours?Amber:Tide::IsHome(Place.Kind)?0xd57c5b:Place.Kind==Tide::Field||Place.Kind==Tide::Garden?0x829e54:Tide::Plans[Place.Kind].Group==3?0x6e8e99:Sea;
            Round(At.X-5.4,At.Y-5.4,10.8,10.8,2.5,Fresh);
            Round(At.X-4.4,At.Y-4.4,8.8,8.8,2,Tint);
            const double A=Hover(At.X-7,At.Y-7,14,14,TEXT("Inspect"),Place.Id,0,FString(Tide::Plans[Place.Kind].Label)+(Place.Hours?TEXT(" · 施工中"):TEXT(" · 查看设施")));
            if(A>.01){Dot(At.X,At.Y,10,Fresh,A*.7);Dot(At.X,At.Y,6,Tint);}
        }
        for(const auto& Resident:L.People)
        {
            const auto At=Point(Resident.Position);Dot(At.X,At.Y,2.9,Deep);Dot(At.X,At.Y-1,1.8,Fresh);
            Hit(At.X-5,At.Y-5,10,10,TEXT("Resident"),Resident.Id,0,Resident.Name+TEXT(" · ")+Tide::Jobs[FMath::Clamp(Resident.Mode,0,11)]);
        }
        const auto DockAt=Point(Tide::Pt(L.Dock));
        Dot(DockAt.X,DockAt.Y,13,Paper);Icon(Boat,DockAt.X,DockAt.Y,24);
        const auto PlayerAt=Point(S.Player);
        Dot(PlayerAt.X,PlayerAt.Y,10,Fresh);Dot(PlayerAt.X,PlayerAt.Y,6.5,Gold);Dot(PlayerAt.X,PlayerAt.Y,2.5,Deep);
        Round(MapX+18,MapY+17,175,34,17,Deep,.88);
        Icon(Helm,MapX+38,MapY+34,25);Txt(TEXT("你在这里"),MapX+59,MapY+34,17,Fresh,0,109,1,true);
        Txt(TEXT("北"),MapX+MapW-35,MapY+25,17,Sea,1,30,1,true);
        Stroke(MapX+MapW-35,MapY+43,MapX+MapW-35,MapY+76,2,Sea);
        Stroke(MapX+MapW-35,MapY+43,MapX+MapW-41,MapY+54,2,Sea);
        Stroke(MapX+MapW-35,MapY+43,MapX+MapW-29,MapY+54,2,Sea);
        Round(SideX,MapY,SideW,459,20,Soft);
        Txt(Tide::Isle[S.Local],SideX+25,MapY+35,28,Ink,0,320,1,true);
        Lines(Tide::IslandIntro[S.Local],SideX+25,MapY+77,19,320,Muted,1.5,2);
        Rect(SideX+24,MapY+135,323,1,Rule);
        const TCHAR* Labels[]={TEXT("居民与住房"),TEXT("幸福感"),TEXT("仓库占用"),TEXT("游客到访")};
        const FString Values[]={Ratio(L.People.Num(),L.Housing()),N(L.Happy())+TEXT(" / 100"),Ratio(L.StockTotal(),L.StockCap()),N(L.Visitors)+TEXT(" 人")};
        for(int i=0;i<4;i++)
        {
            Txt(Labels[i],SideX+26,MapY+169+i*40,18,Muted);
            Txt(Values[i],SideX+344,MapY+169+i*40,20,Ink,2,192,1,true);
        }
        Txt(TEXT("选个地方，沿着小路走过去"),SideX+25,MapY+342,18,Muted,0,320);
        const int Kinds[]={Tide::Hall,Tide::Market,Tide::Station};
        const TCHAR* Names0[]={TEXT("村公所"),TEXT("市场"),TEXT("码头")};
        for(int i=0;i<3;i++)
        {
            const int Id=L.Nearest(Kinds[i],Tide::Cell(S.Player));
            Button(SideX+23+i*110,MapY+369,104,55,Names0[i],TEXT("GoTo"),Id,0,OnLight,-1,Id>0,Id?TEXT("前往并互动"):TEXT("本岛尚未建成"));
        }
        const uint32 Colors[]={Gold,0xd57c5b,Sea,0x829e54};
        const TCHAR* Legends[]={TEXT("岛主"),TEXT("住宅"),TEXT("设施"),TEXT("田园")};
        for(int i=0;i<4;i++){Dot(X+53+i*119,Y+658,5,Colors[i]);Txt(Legends[i],X+66+i*119,Y+658,17,Muted);}
        Txt(TEXT("点击设施查看详情，点击居民认识邻居。"),X+1221,Y+658,18,Muted,2,660);
        return;
    }
    int Selected=FMath::Clamp(P.To,0,Tide::Islands-1);
    const FVector2D Centers[]={FVector2D(MapX+168,MapY+254),FVector2D(MapX+437,MapY+145),FVector2D(MapX+647,MapY+314)};
    for(int i=0;i<Tide::Islands;i++)for(int j=i+1;j<Tide::Islands;j++)
    {
        const FVector2D Start=Centers[i],End=Centers[j];
        for(int k=0;k<22;k+=2)
        {
            const auto A=FMath::Lerp(Start,End,k/22.);const auto B=FMath::Lerp(Start,End,(k+1)/22.);
            Stroke(A.X,A.Y,B.X,B.Y,2.4,Sea,S.Lands[i].Owned&&S.Lands[j].Owned?.42:.17);
        }
    }
    for(const auto& Cargo:S.Cargo)if(Cargo.From!=Cargo.To)
    {
        double Progress=1.-double(Cargo.Tick)/FMath::Max(1,Cargo.MaxTicks);
        const auto At=FMath::Lerp(Centers[Cargo.From],Centers[Cargo.To],FMath::Clamp(Progress,.15,.85));
        Dot(At.X,At.Y,13,Fresh);Icon(Boat,At.X,At.Y,23);
    }
    for(int i=0;i<Tide::Islands;i++)
    {
        const auto Center=Centers[i];
        Dot(Center.X,Center.Y,82,Fresh,i==Selected?.6:.2);
        HarborPaperCoast(*this,Canvas.Get(),i,Center,3.2);
        Icon(i==0?Cottage:i==1?Shoot:Lighthouse,Center.X,Center.Y-8,57);
        if(i==S.Local)Chip(Center.X-42,Center.Y-91,84,TEXT("所在地"),Gold,Ink,26);
        const double A=Hover(Center.X-108,Center.Y-92,216,217,TEXT("Dest"),i,0,TEXT("选择岛屿，查看港口与航线"));
        Round(Center.X-100,Center.Y+78,200,43,19,i==Selected?Sea:Paper);
        Txt(Tide::Isle[i],Center.X,Center.Y+99,22,i==Selected?Fresh:Ink,1,177,1,true);
        if(A>.01)Dot(Center.X+84,Center.Y+99,4,Gold,A);
    }
    auto& Target=S.Lands[Selected];
    Round(SideX,MapY,SideW,459,20,Soft);
    Chip(SideX+24,MapY+23,120,Target.Owned?TEXT("港口已开通"):TEXT("等待首航"),Target.Owned?Leaf:Wheat,Target.Owned?Sea:Amber);
    Txt(Tide::Isle[Selected],SideX+25,MapY+84,31,Ink,0,320,1,true);
    Lines(Tide::IslandIntro[Selected],SideX+25,MapY+129,20,319,Muted,1.5,2);
    Rect(SideX+24,MapY+197,323,1,Rule);
    if(Target.Owned)
    {
        Txt(TEXT("岛上居民"),SideX+25,MapY+230,19,Muted);Txt(N(Target.People.Num())+TEXT(" 人"),SideX+344,MapY+230,21,Ink,2,180,1,true);
        Txt(TEXT("仓库 / 在途"),SideX+25,MapY+272,19,Muted);Txt(N(Target.StockTotal())+TEXT(" / ")+N(HarborIncoming(S,Selected)),SideX+344,MapY+272,21,Ink,2,183,1,true);
        Txt(TEXT("港口设施"),SideX+25,MapY+314,19,Muted);Txt(Target.Built(Tide::Station)?TEXT("可发货"):TEXT("可到访"),SideX+344,MapY+314,20,Sea,2,180,1,true);
    }
    else
    {
        Txt(TEXT("首航开通费用"),SideX+25,MapY+231,19,Muted);Txt(Money(G.Permit(Selected)),SideX+344,MapY+231,25,Amber,2,200,1,true);
        Lines(TEXT("在主岛海岸建成渡轮站后，即可开通新岛屿。每座岛拥有独立的居民和库存。"),SideX+25,MapY+275,18.5,320,Muted,1.45,3);
    }
    bool CanTravel=!S.Insolvent&&S.Minute+Tide::TripMinutes<=Tide::Dusk&&Selected!=S.Local&&(Target.Owned||(S.Lands[0].Built(Tide::Station)&&S.Wallet>=G.Permit(Selected)));
    Button(SideX+24,MapY+377,323,54,Selected==S.Local?TEXT("此刻就在岛上"):Target.Owned?TEXT("乘渡轮前往"):TEXT("开通这座岛"),TEXT("Travel"),Selected,0,Target.Owned?Primary:Special,Boat,CanTravel);
    Txt(TEXT("渡轮单程 30 分钟。群岛共享资金，各自保留岛仓。"),X+38,Y+658,18,Muted);
    PageButton(X+1000,Y+640,223,44,TEXT("前往港务所"),EPage::Customs,Boat,OnLight);
}

void AHarborHUD::SocialScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;
    if(P.Page==EPage::Citizens)
    {
        Frame(X,Y,1240,708,TEXT("岛民会客簿"),Friends,FString(Tide::Isle[S.Local])+TEXT(" · ")+N(L.People.Num())+TEXT(" 位邻居"));
        Tabs(X+34,Y+108,861,{TEXT("所有邻居"),TEXT("我的朋友"),TEXT("需要关心"),TEXT("邻里关系")});
        int FriendsCount=0,Concern=0,ChildCount=0,Elders=0,Working=0;
        for(const auto& R:L.People)
        {
            FriendsCount+=R.Affinity>=40;Concern+=R.Mood<50||R.Hunger<45||R.Unhappy>0;
            ChildCount+=R.Age<18;Elders+=R.Age>=67;Working+=R.Work>0;
        }
        TArray<const FTIPerson*> Residents;
        for(const auto& R:L.People)if(P.Tab==0||P.Tab==3||(P.Tab==1&&R.Affinity>=40)||(P.Tab==2&&(R.Mood<50||R.Hunger<45||R.Unhappy>0)))Residents.Add(&R);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Residents.Num()-1)/8));
        for(int k=0;k<8&&P.Scroll*8+k<Residents.Num();k++)
        {
            const auto& R=*Residents[P.Scroll*8+k];
            const double Left=X+34+(k%2)*439,Top=Y+169+(k/2)*107;
            const double A=Hover(Left,Top,422,96,TEXT("Resident"),R.Id,0,TEXT("查看岛民档案"));
            Round(Left,Top-A*2,422,96,17,Rule);
            Round(Left+1.5,Top+1.5-A*2,419,93,15.5,A>.01?0xfffae8:Fresh);
            Dot(Left+48,Top+47-A*2,34,R.Mood<50?Wheat:Leaf);Face(Tide::PortraitIndex(R),Left+48,Top+47-A*2,67);
            if(R.ActiveStoryId>0)
            {
                Dot(Left+73,Top+19-A*2,11,Gold);Icon(Mail,Left+73,Top+19-A*2,19);
            }
            Txt(R.Name,Left+94,Top+26-A*2,22,Ink,0,152,1,true);
            Txt(N(R.Age)+TEXT(" 岁 · ")+Tide::Traits[FMath::Clamp(R.Trait,0,5)],Left+94,Top+54-A*2,16.5,Muted,0,204);
            Txt(P.Tab==3?Tide::Jobs[FMath::Clamp(R.Mode,0,11)]:HarborResidentWork(L,R),Left+94,Top+77-A*2,15.5,Muted,0,211);
            if(P.Tab==3)
            {
                const auto* Other=L.Person(R.Partner?R.Partner:R.FriendId);
                Txt(Other?(R.Partner?TEXT("伴侣"):TEXT("好友")):TEXT("结识新邻居"),Left+402,Top+27,15,Muted,2,120);
                Txt(Other?Other->Name:TEXT("—"),Left+402,Top+53,20,Sea,2,112,1,true);
                if(Other)Meter(Left+317,Top+74,85,5,R.Relationship/100.,Sea,Rule);
            }
            else
            {
                Txt(TEXT("好感 ")+N(R.Affinity),Left+402,Top+27,16,Sea,2,106,1,true);
                Meter(Left+315,Top+47,87,5,R.Affinity/100.,Sea,Rule);
                Txt(TEXT("心情 ")+N(R.Mood),Left+402,Top+74,16,R.Mood<50?Red:Muted,2,103);
            }
        }
        if(Residents.IsEmpty())
        {
            Icon(P.Tab==1?Heart:Leaflet,X+465,Y+327,92);
            Txt(P.Tab==1?TEXT("从一句问候开始"):TEXT("邻居们今天过得不错"),X+465,Y+414,27,Ink,1,765,1,true);
            Txt(P.Tab==1?TEXT("走到邻居身旁聊天，好感达到 40 就会成为朋友。"):TEXT("心情、饱腹感和连续不满都会显示在这里。"),X+465,Y+463,19,Muted,1,779);
        }
        const double Right=X+916;
        Round(Right,Y+108,290,503,20,Dark);
        Icon(Friends,Right+38,Y+146,45);Txt(TEXT("本岛的日常"),Right+76,Y+146,23,Paper,0,187,1,true);
        Txt(N(L.Happy()),Right+145,Y+210,51,Wheat,1,230,1,true);
        Txt(TEXT("平均幸福感"),Right+145,Y+250,18,Mint,1);
        Meter(Right+24,Y+275,242,8,L.Happy()/100.,Mint,Petrol);
        const TCHAR* Stats[]={TEXT("已成为朋友"),TEXT("需要关心"),TEXT("正在就业")};
        int Values[]={FriendsCount,Concern,Working};
        for(int i=0;i<3;i++)
        {
            Txt(Stats[i],Right+25,Y+316+i*39,18,Light);
            Txt(N(Values[i])+TEXT(" 人"),Right+264,Y+316+i*39,21,i==1&&Concern?0xffb18a:Wheat,2,113,1,true);
        }
        Rect(Right+24,Y+430,242,1,Petrol);
        Txt(TEXT("年龄分布"),Right+25,Y+459,18,Mint);
        const int Adults=L.People.Num()-ChildCount-Elders;
        const int Counts[]={ChildCount,Adults,Elders};const uint32 Colors[]={Gold,Mint,0x77a9ad};
        double Offset=0;
        for(int i=0;i<3;i++)
        {
            const double Width=242.*Counts[i]/FMath::Max(1,L.People.Num());
            if(Width>0)Rect(Right+24+Offset,Y+484,Width,12,Colors[i]);Offset+=Width;
        }
        const TCHAR* Ages[]={TEXT("儿童"),TEXT("成年"),TEXT("长者")};
        for(int i=0;i<3;i++){Dot(Right+30+i*82,Y+527,4,Colors[i]);Txt(FString(Ages[i])+TEXT(" ")+N(Counts[i]),Right+40+i*82,Y+527,15,Paper,0,70);}
        Lines(TEXT("留意一位邻居的心情，也是在照顾整座岛。"),Right+25,Y+563,17,240,Mint,1.4,2);
        Paging(X+35,Y+630,405,Residents.Num(),8);
        Txt(TEXT("每日聊天 +8 好感 · 心愿礼物 +18 好感"),X+1199,Y+652,18,Muted,2,719);
        return;
    }
    auto* Resident=L.Person(P.Focus);
    if(!Resident)Resident=L.Person(P.Pick);
    if(!Resident)
    {
        Frame(X,Y,640,326,TEXT("邻居的消息"),Mail);
        Txt(TEXT("这位邻居已不在本岛。"),X+320,Y+159,24,Muted,1,562);
        PageButton(X+174,Y+228,292,50,TEXT("回到岛民名册"),EPage::Citizens,Friends,Primary);
        return;
    }
    const auto& R=*Resident;
    const bool Near=FVector2D::Distance(R.Position,S.Player)<=1.9;
    const int Wish=FMath::Clamp(R.Wish,0,int(Tide::CountItems)-1);
    const bool GiftReady=Near&&R.GiftDay!=S.Day&&G.Has(Wish,1);
    const auto* Story=Tide::PersonalStoryFor(R);
    if(P.Tab==1)
    {
        Frame(X,Y,1260,708,TEXT("邻居心事"),Mail,FString(Tide::Isle[S.Local])+TEXT(" · ")+R.Name);
        Tabs(X+421,Y+28,431,{P.Page==EPage::Chat?TEXT("日常闲聊"):TEXT("生活档案"),TEXT("海风心事")});
        Round(X+34,Y+110,274,495,21,Dark);
        Dot(X+171,Y+221,83,0x3e7972);Face(Tide::PortraitIndex(R),X+171,Y+221,172);
        Txt(R.Name,X+171,Y+335,31,Paper,1,242,1,true);
        Txt(N(R.Age)+TEXT(" 岁 · ")+Tide::Traits[FMath::Clamp(R.Trait,0,5)],X+171,Y+378,18,Mint,1,242);
        Chip(X+92,Y+413,158,HarborFriendship(R.Affinity),Gold,Ink,31);
        Txt(TEXT("与你的好感"),X+57,Y+476,17,Mint);Txt(N(R.Affinity)+TEXT(" / 100"),X+284,Y+476,20,Wheat,2,115,1,true);
        Meter(X+57,Y+501,227,8,R.Affinity/100.,Mint,Petrol);
        Lines(TEXT("心事慢慢说，日子慢慢熟。\n每天的问候与礼物，仍然都在。"),X+57,Y+544,17,227,Paper,1.5,2);
        const int Completed=FMath::Clamp(R.StoryStage,0,3);
        const int Gates[]={16,40,72};
        for(int Index=0;Index<3;Index++)
        {
            const double Left=X+332+Index*302;
            const bool Done=R.StoryArc>=0&&Completed>Index,Current=R.StoryArc>=0&&Completed==Index;
            const bool Open=Current&&Story&&R.ActiveStoryId==Story->Id;
            Round(Left,Y+110,290,43,14,Done?Sea:Current?Leaf:Soft);
            Dot(Left+24,Y+131,11,Done?Mint:Current?Sea:Rule);
            Txt(Done?TEXT("✓"):N(Index+1),Left+24,Y+131,15,Done?Dark:Fresh,1,17,1,true);
            Txt(TEXT("第 ")+N(Index+1)+TEXT(" 段"),Left+45,Y+131,18,Done?Fresh:Ink,0,88,1,true);
            Txt(Done?TEXT("已写进回忆"):Open?TEXT("有件小事"):TEXT("好感 ")+N(Gates[Index])+TEXT(" 时倾听"),Left+274,Y+131,16,Done?Paper:Muted,2,164);
        }
        Round(X+332,Y+169,550,419,20,Fresh);
        const bool Finished=R.StoryArc>=0&&Completed==3;
        const FString Title=Tide::StoryTitle(R);
        Txt(Title.IsEmpty()?TEXT("每个邻居都有自己的日常"):Title,X+356,Y+207,27,Sea,0,501,1,true);
        Rect(X+356,Y+236,502,1,Rule);
        FString Narrative=Tide::StoryText(R);
        if(Narrative.IsEmpty())Narrative=TEXT("有的人把牵挂说成一个心愿，也有人把它藏在每天的问候里。\n\n和邻居聊聊近况，记住喜欢的东西。有空走到身旁，平常的一天也会慢慢变成熟悉的回忆。");
        Lines(Narrative,X+357,Y+271,19,500,Ink,1.43,11);
        Round(X+900,Y+169,326,419,20,Soft);
        if(Story)
        {
            const bool Active=R.ActiveStoryId==Story->Id;
            const bool Ready=G.CanCompletePersonalStory(R.Id);
            const int Held=S.Pack.IsValidIndex(Story->Item)?S.Pack[Story->Item]:0;
            const bool FacilityReady=L.Built(Story->Facility)>0;
            Txt(TEXT("亲手带来的心意"),X+922,Y+203,21,Ink,0,280,1,true);
            Good(Story->Item,X+938,Y+251,48);
            Txt(FString(Tide::Goods[Story->Item].Label)+TEXT(" × ")+N(Story->Quantity),X+976,Y+238,22,Sea,0,225,1,true);
            Txt(TEXT("背包 ")+Ratio(Held,Story->Quantity),X+976,Y+269,17,Held>=Story->Quantity?Sea:Amber,0,225);
            Rect(X+922,Y+299,282,1,Rule);
            const TCHAR* Labels[]={TEXT("岛上设施"),TEXT("彼此熟悉"),TEXT("亲手交付")};
            const FString Values[]={Tide::Plans[Story->Facility].Label,TEXT("好感 ")+Ratio(R.Affinity,Story->Affinity),Near?TEXT("已经在身旁"):TEXT("走到身旁再交付")};
            const bool Checks[]={FacilityReady,R.Affinity>=Story->Affinity&&Active,Near};
            for(int Index=0;Index<3;Index++)
            {
                const double Row=Y+325+Index*38;
                Dot(X+929,Row,8,Checks[Index]?Sea:Rule);Txt(Checks[Index]?TEXT("✓"):TEXT("·"),X+929,Row,12,Checks[Index]?Fresh:Muted,1,13,1,true);
                Txt(Labels[Index],X+945,Row,16,Muted,0,86);
                Txt(Values[Index],X+1204,Row,17,Checks[Index]?Sea:Amber,2,174,1,true);
            }
            Rect(X+922,Y+427,282,1,Rule);
            Txt(TEXT("一份小小的谢意"),X+922,Y+452,17,Muted,0,280);
            if(Story->RewardItem>=0&&Story->RewardQuantity>0)
            {
                Good(Story->RewardItem,X+939,Y+489,43);
                Txt(FString(Tide::Goods[Story->RewardItem].Label)+TEXT(" × ")+N(Story->RewardQuantity),X+976,Y+478,21,Ink,0,226,1,true);
                Txt(Money(Story->Cash)+TEXT("  ·  声望 +1"),X+976,Y+508,17,Amber,0,226);
            }
            else Txt(Money(Story->Cash)+TEXT("  ·  声望 +1"),X+923,Y+488,21,Amber,0,279,1,true);
            const FString Requirement=G.StoryRequirement(R);
            const bool RewardRoom=Requirement.Contains(TEXT("背包空间"));
            Txt(RewardRoom?TEXT("先为酬谢腾出背包空间"):TEXT("不会占用今天的送礼次数"),X+1063,Y+555,16,RewardRoom?Red:Muted,1,281);
            FString Guidance;
            if(!Active)Guidance=R.Affinity<Story->Affinity?TEXT("再熟悉一些。好感达到 ")+N(Story->Affinity)+TEXT(" 后，聊聊这件心事。"):TEXT("走近聊聊天，听听对方的新心愿。");
            else if(Ready)Guidance=TEXT("物品已经带齐。把这份心意亲手交给对方吧。");
            else
            {
                TArray<FString> MissingLines;Requirement.ParseIntoArrayLines(MissingLines,false);
                Guidance=MissingLines.IsEmpty()?Requirement:MissingLines[0];
                if(MissingLines.Num()>1)Guidance+=TEXT("\n")+MissingLines[1];
            }
            Round(X+332,Y+605,550,62,15,Leaf);
            Lines(Guidance,X+350,Y+625,17.5,514,Sea,1.4,2);
            Button(X+900,Y+610,326,52,TEXT("亲手交付这份心愿"),TEXT("Story"),R.Id,0,Ready?Special:OnLight,Heart,Ready,Requirement);
        }
        else
        {
            Icon(Finished?Book:Friends,X+1063,Y+286,92);
            Txt(Finished?TEXT("三段心愿，都成了回忆"):TEXT("先从一声问候开始"),X+1063,Y+376,23,Sea,1,284,1,true);
            Lines(Finished?TEXT("心愿告一段落，生活还在继续。\n有空再来，坐着慢慢聊。 "):TEXT("走近聊聊近况，记住邻居喜欢的东西。熟悉彼此，也是一件值得慢慢做的小事。"),X+923,Y+430,19,280,Muted,1.5,4);
            Round(X+332,Y+605,550,62,15,Leaf);
            Lines(Finished?TEXT("回忆会一直留在这里，平常的问候和每日礼物照常。 "):TEXT("每位邻居的年龄、家庭、工作和日常心愿，都能在生活档案里找到。"),X+350,Y+625,17.5,514,Sea,1.4,2);
            Button(X+900,Y+610,326,52,Finished?TEXT("回到平常的聊天"):TEXT("看看生活档案"),TEXT("Tab"),0,0,Primary,Friends);
        }
        Button(X+34,Y+621,274,43,TEXT("前往身边"),TEXT("GoTo"),R.Id,1,Primary,Friends);
        Txt(TEXT("海风心事与每日礼物分别记录，所需物品只从随身背包交付。"),X+630,Y+687,16.5,Muted,1,1187);
        return;
    }
    if(P.Page==EPage::Chat)
    {
        const double Left=FMath::RoundToDouble((W-1020)*.5),Top=H-344;
        Box(Left,Top,1020,291,25,Paper);
        Round(Left+16,Top+16,198,259,20,Leaf);
        Face(Tide::PortraitIndex(R),Left+115,Top+135,203);
        Chip(Left+34,Top+224,162,HarborFriendship(R.Affinity),Sea,Fresh,31);
        Txt(R.Name,Left+246,Top+43,31,Ink,0,382,1,true);
        Txt(Tide::Traits[FMath::Clamp(R.Trait,0,5)],Left+963,Top+43,19,Muted,2,220);
        Rect(Left+246,Top+74,727,1,Rule);
        const FString Words=R.Thought.IsEmpty()?FString(Tide::ResidentLines[(R.Color+S.Day)%12]):R.Thought;
        Lines(FString(TEXT("“"))+Words+TEXT("”"),Left+249,Top+114,24,708,Ink,1.58,3);
        Good(Wish,Left+268,Top+207,37);
        Txt(TEXT("心愿 · ")+FString(Tide::Goods[Wish].Label),Left+297,Top+208,18,Muted,0,299);
        Button(Left+247,Top+236,168,39,R.GiftDay==S.Day?TEXT("今日已送礼"):TEXT("送心愿礼物"),TEXT("Gift"),R.Id,0,Special,Heart,GiftReady,Near?G.Has(Wish,1)?TEXT("送出背包中的 1 份心愿礼物"):TEXT("请先把心愿物品放入背包"):TEXT("需要先走到对方身旁"));
        Button(Left+430,Top+236,168,39,TEXT("邻居档案"),TEXT("Resident"),R.Id,0,OnLight,Friends);
        Button(Left+613,Top+236,168,39,R.ActiveStoryId>0?TEXT("听听心事"):TEXT("海风心事"),TEXT("Tab"),1,0,R.ActiveStoryId>0?Selected:OnLight,Mail);
        Button(Left+796,Top+234,179,43,TEXT("一会儿见"),TEXT("Back"),0,0,Primary);
        Txt(TEXT("好感 ")+N(R.Affinity)+TEXT(" / 100"),Left+965,Top+204,17,Sea,2,232,1,true);
        return;
    }
    Frame(X,Y,1100,684,TEXT("邻居档案"),Friends,FString(Tide::Isle[S.Local])+TEXT(" · ")+Tide::Jobs[FMath::Clamp(R.Mode,0,11)]);
    Tabs(X+380,Y+28,444,{TEXT("生活档案"),R.ActiveStoryId>0?TEXT("海风心事 · 新"):TEXT("海风心事")});
    Round(X+34,Y+110,301,486,21,Dark);
    Dot(X+184,Y+222,84,0x3e7972);Face(Tide::PortraitIndex(R),X+184,Y+221,173);
    Txt(R.Name,X+184,Y+337,33,Paper,1,270,1,true);
    Txt(N(R.Age)+TEXT(" 岁   ·   ")+Tide::Traits[FMath::Clamp(R.Trait,0,5)],X+184,Y+382,19,Mint,1,269);
    Chip(X+105,Y+416,158,HarborFriendship(R.Affinity),Gold,Ink,31);
    Txt(TEXT("与你的好感"),X+59,Y+478,18,Mint);Txt(N(R.Affinity)+TEXT(" / 100"),X+309,Y+478,20,Wheat,2,123,1,true);
    Meter(X+59,Y+503,250,8,R.Affinity/100.,Mint,Petrol);
    Txt(R.TalkDay==S.Day?TEXT("今天已经聊过天了"):TEXT("今天还没打过招呼"),X+184,Y+553,18,Paper,1,263);
    const double Right=X+361;
    const TCHAR* Stats[]={TEXT("心情"),TEXT("饱腹"),TEXT("工作技能")};
    const int Values[]={R.Mood,R.Hunger,R.Skill};
    const int Maxima[]={100,100,10};
    for(int i=0;i<3;i++)
    {
        const double Left=Right+i*239;
        Round(Left,Y+111,225,104,16,Soft);
        Txt(Stats[i],Left+18,Y+137,17,Muted);
        Txt(N(Values[i])+(i==2?TEXT(" 级"):TEXT(" / 100")),Left+207,Y+169,24,Ink,2,187,1,true);
        Meter(Left+18,Y+194,189,5,double(Values[i])/Maxima[i],i==0&&R.Mood<50?Coral:Sea,Rule);
    }
    const auto* Work=L.ById(R.Work);const auto* Home=L.ById(R.Home);
    Txt(TEXT("岛上的生活"),Right,Y+253,23,Ink,0,690,1,true);
    Txt(HarborResidentWork(L,R),Right,Y+293,20,Muted,0,479);
    if(Work)Button(X+943,Y+276,122,36,TEXT("查看工作地"),TEXT("Inspect"),Work->Id,0,OnLight);
    Txt(Home?FString(Tide::Plans[Home->Kind].Label)+TEXT(" · ")+N(L.Occupants(Home->Id))+TEXT(" 位同住邻居"):TEXT("尚未安顿住所"),Right,Y+332,20,Muted,0,484);
    if(Home)Button(X+943,Y+315,122,36,TEXT("查看住所"),TEXT("Inspect"),Home->Id,0,OnLight);
    Txt(TEXT("储蓄 ")+Money(R.Balance)+TEXT("    日薪 ")+Money(R.Wage),Right,Y+374,19,Muted,0,695);
    Rect(Right,Y+402,704,1,Rule);
    Txt(TEXT("牵挂的人"),Right,Y+435,22,Ink,0,697,1,true);
    const int PeopleIds[]={R.Partner,R.FriendId,R.Parent};
    const TCHAR* Labels[]={TEXT("伴侣"),TEXT("好友"),TEXT("家长")};
    for(int i=0;i<3;i++)
    {
        const double Left=Right+i*239;const auto* Other=L.Person(PeopleIds[i]);
        Round(Left,Y+461,225,61,14,Soft);
        Txt(Labels[i],Left+15,Y+480,15,Muted);
        if(Other)
        {
            Face(Tide::PortraitIndex(*Other),Left+195,Y+493,46);
            Txt(Other->Name,Left+15,Y+505,20,Sea,0,148,1,true);
            Hit(Left,Y+461,225,61,TEXT("Resident"),Other->Id,0,TEXT("查看这位邻居"));
        }
        else Txt(TEXT("暂无记录"),Left+15,Y+505,18,Muted,0,172);
    }
    Good(Wish,Right+24,Y+563,41);
    Txt(TEXT("想收到 ")+FString(Tide::Goods[Wish].Label),Right+55,Y+552,20,Ink,0,338,1,true);
    Txt(TEXT("背包现有 ")+N(S.Pack.IsValidIndex(Wish)?S.Pack[Wish]:0)+TEXT(" 份"),Right+55,Y+579,17,Muted,0,345);
    Button(X+873,Y+546,192,47,R.GiftDay==S.Day?TEXT("今日已送礼"):TEXT("送心愿礼物"),TEXT("Gift"),R.Id,0,Special,Heart,GiftReady,Near?TEXT("消耗背包中的 1 份心愿物品"):TEXT("先点前往，走到邻居身旁"));
    Button(X+34,Y+620,301,43,TEXT("前往身边"),TEXT("GoTo"),R.Id,1,Primary,Friends);
    Button(Right,Y+620,225,43,TEXT("聊一会儿"),TEXT("Chat"),R.Id,0,OnLight,Mail,Near,Near?TEXT("每天首次聊天增加 8 点好感"):TEXT("需要先走到对方身旁"));
    PageButton(X+842,Y+620,223,43,TEXT("回到岛民名册"),EPage::Citizens,Book,OnLight);
}

void AHarborHUD::CustomsScreen()
{
    auto& P=*Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    double X,Y;
    const bool FreightPage=P.Page==EPage::Freight;
    Frame(X,Y,1260,708,FreightPage?TEXT("安排岛际货运"):TEXT("潮汐港务所"),Boat,FString(Tide::Isle[S.Local])+TEXT(" · 岛仓 ")+Ratio(L.StockTotal(),L.StockCap()));
    if(P.To<0||P.To>=Tide::Islands||P.To==S.Local)
    {
        P.To=(S.Local+1)%Tide::Islands;
        for(int i=0;i<Tide::Islands;i++)if(i!=S.Local&&S.Lands[i].Owned){P.To=i;break;}
    }
    const int Destination=P.To;auto& Target=S.Lands[Destination];
    const bool Station=L.Built(Tide::Station)>0;
    if(FreightPage)
    {
        Txt(TEXT("起运港"),X+36,Y+132,18,Muted);Txt(Tide::Isle[S.Local],X+108,Y+132,23,Sea,0,182,1,true);
        Txt(TEXT("送往"),X+318,Y+132,18,Muted);
        int Slot=0;
        for(int i=0;i<Tide::Islands;i++)if(i!=S.Local)
        {
            Button(X+377+Slot++*177,Y+111,164,42,FString(Tide::Isle[i])+(S.Lands[i].Owned?TEXT(""):TEXT(" · 未通")),TEXT("Dest"),i,0,i==Destination?Primary:OnLight);
        }
        const int Item=FMath::Clamp(P.Pick,0,int(Tide::GrainSeed)-1);
        P.Scroll=FMath::Clamp(P.Scroll,0,(int(Tide::GrainSeed)-1)/12);
        for(int k=0;k<12&&P.Scroll*12+k<int(Tide::GrainSeed);k++)
        {
            int Id=P.Scroll*12+k;
            const double Left=X+34+(k%4)*180,Top=Y+177+(k/4)*114;
            const bool Selected=Id==Item;const int Stock=L.Stocks[Id];
            const double A=Hover(Left,Top,167,102,TEXT("Select"),Id,0,TEXT("选择岛仓中待发的商品"));
            Round(Left,Top-A*2,167,102,16,Selected?Sea:Rule);
            Round(Left+1.5,Top+1.5-A*2,164,99,14.5,Selected?0xe1ecd3:Fresh);
            Good(Id,Left+35,Top+35-A*2,54);
            Txt(Tide::Goods[Id].Label,Left+67,Top+29-A*2,19,Ink,0,90,1,true);
            Txt(TEXT("岛仓 ")+N(Stock),Left+67,Top+56-A*2,16,Stock?Sea:Muted,0,91,1,Stock>0);
            Txt(TEXT("安全库存 ")+N(L.Reserve[Id]),Left+15,Top+83-A*2,15,Muted,0,143);
            if(Selected)Dot(Left+146,Top+15-A*2,5,Sea);
        }
        Paging(X+35,Y+537,706,int(Tide::GrainSeed),12);
        Round(X+34,Y+595,707,69,17,Soft);
        Txt(TEXT("本商品安全库存"),X+53,Y+616,17,Muted);
        Txt(TEXT("定期发船会为本岛保留这些库存"),X+53,Y+643,16,Muted,0,335);
        Stepper(X+451,Y+611,268,N(L.Reserve[Item])+TEXT(" 份"),TEXT("Reserve"),Item,1);
        const double Right=X+762;
        Round(Right,Y+177,464,487,21,Dark);
        Good(Item,Right+61,Y+226,78);
        Txt(Tide::Goods[Item].Label,Right+116,Y+211,28,Paper,0,315,1,true);
        Txt(FString(Tide::Isle[S.Local])+TEXT("  →  ")+Tide::Isle[Destination],Right+116,Y+248,19,Mint,0,317);
        Txt(TEXT("每班数量"),Right+25,Y+304,18,Mint);
        Round(Right+178,Y+280,261,43,14,Paper);
        Stepper(Right+184,Y+284,249,N(P.Qty)+TEXT(" 份"),TEXT("Quantity"),0,1);
        const int Fee=G.FreightFee(P.Qty),Hours=4+FMath::Abs(S.Local-Destination)+P.Qty/18;
        const int Inbound=HarborIncoming(S,Destination);
        const int Free=FMath::Max(0,Target.StockCap()-Target.StockTotal()-Inbound);
        const TCHAR* Labels[]={TEXT("运费"),TEXT("标准航程"),TEXT("目的港可用仓位")};
        const FString Values[]={Money(Fee),N(Hours)+TEXT(" 小时"),Target.Owned?N(Free)+TEXT(" 份"):TEXT("港口尚未开通")};
        for(int i=0;i<3;i++)
        {
            Txt(Labels[i],Right+26,Y+354+i*39,18,Mint);
            Txt(Values[i],Right+438,Y+354+i*39,21,i==2&&Free<P.Qty?0xffb18a:Wheat,2,226,1,true);
        }
        FString Issue;
        if(!Target.Owned)Issue=TEXT("请先开通目的岛港口");
        else if(!Station)Issue=TEXT("本岛需要建成渡轮站");
        else if(L.Stocks[Item]<P.Qty)Issue=TEXT("起运岛仓的商品数量不足");
        else if(Free<P.Qty)Issue=TEXT("目的岛仓位不足，已计入在途商品");
        else if(S.Wallet<Fee)Issue=TEXT("账户余额不足以支付本次运费");
        else if(S.Weather==Tide::Gale&&!L.Built(Tide::Beacon)&&!S.Resilience)Issue=TEXT("当前大风，出港后将等待风浪平息");
        else Issue=TEXT("商品离港即扣除，抵达后存入目的岛仓");
        Lines(Issue,Right+26,Y+476,18,410,Issue.Contains(TEXT("不足"))||!Target.Owned||!Station?0xffb18a:Mint,1.42,2);
        const bool CanSend=Target.Owned&&Station&&L.Stocks[Item]>=P.Qty&&Free>=P.Qty&&S.Wallet>=Fee;
        Button(Right+24,Y+544,416,51,TEXT("立即发船  ·  ")+Money(Fee),TEXT("Dispatch"),Item,P.Qty,Special,Boat,CanSend);
        Button(Right+24,Y+609,416,39,TEXT("预约每天 09:00 发船"),TEXT("AutoShip"),Item,P.Qty,OnDark,Book,Target.Owned&&Station,TEXT("每个起运岛可预约一条每日航线，保留安全库存后发货"));
        PageButton(X+995,Y+111,231,42,TEXT("回到港务所"),EPage::Customs,Boat,OnLight);
        return;
    }
    Tabs(X+34,Y+108,1192,{TEXT("港口与渡轮"),TEXT("在途货单"),TEXT("每日航线")});
    if(P.Tab==0)
    {
        for(int i=0;i<Tide::Islands;i++)
        {
            const double Left=X+34+i*402;auto& Island=S.Lands[i];
            Round(Left,Y+170,388,275,20,P.To==i?0xc9dfc7:Soft);
            Round(Left+10,Y+180,368,86,15,i==1?0xdde6b4:0xb9d9d0);
            Icon(i==0?Cottage:i==1?Shoot:Lighthouse,Left+57,Y+223,72);
            Txt(Tide::Isle[i],Left+107,Y+208,27,Ink,0,249,1,true);
            Txt(i==S.Local?TEXT("当前所在地"):Island.Owned?TEXT("渡轮已通航"):TEXT("等待首次靠岸"),Left+107,Y+243,17,Muted,0,249);
            Lines(Tide::IslandIntro[i],Left+21,Y+289,18.5,344,Muted,1.42,2);
            Txt(Island.Owned?N(Island.People.Num())+TEXT(" 位居民  ·  岛仓 ")+Ratio(Island.StockTotal(),Island.StockCap()):TEXT("开通费用 ")+Money(G.Permit(i)),Left+21,Y+355,18,Island.Owned?Sea:Amber,0,345,1,true);
            const bool CanTravel=!S.Insolvent&&S.Minute+Tide::TripMinutes<=Tide::Dusk&&i!=S.Local&&(Island.Owned||(S.Lands[0].Built(Tide::Station)&&S.Wallet>=G.Permit(i)));
            Button(Left+19,Y+389,171,39,i==S.Local?TEXT("已在此岛"):Island.Owned?TEXT("乘渡轮前往"):TEXT("开通新港"),TEXT("Travel"),i,0,Island.Owned?Primary:Special,Boat,CanTravel);
            Button(Left+203,Y+389,166,39,P.To==i?TEXT("货运目的地"):TEXT("设为目的地"),TEXT("Dest"),i,0,P.To==i?Selected:OnLight,-1,i!=S.Local);
        }
        Round(X+34,Y+466,1192,94,18,Dark);
        int SeaCount=0,SeaQty=0,LocalCount=0;
        for(const auto& C:S.Cargo){SeaCount+=C.From!=C.To;SeaQty+=C.From!=C.To?C.Qty:0;LocalCount+=C.From==C.To;}
        const int Numbers[]={S.Owned(),SeaCount,SeaQty,LocalCount};
        const TCHAR* Labels[]={TEXT("已通航岛屿"),TEXT("在途货轮"),TEXT("海运商品"),TEXT("岛内货车")};
        for(int i=0;i<4;i++)
        {
            const double Left=X+34+i*298;
            if(i)Rect(Left,Y+486,1,53,Petrol);
            Txt(Labels[i],Left+24,Y+491,17,Mint);
            Txt(N(Numbers[i])+(i==0?TEXT(" / 3"):i==2?TEXT(" 份"):TEXT(" 班")),Left+267,Y+525,29,Wheat,2,240,1,true);
        }
        Icon(Station?Boat:Hammer,X+63,Y+610,45);
        Lines(Station?FString(TEXT("起运港已就绪。为"))+Tide::Isle[Destination]+TEXT("安排下一班货轮。"):TEXT("在本岛建成渡轮站，就可以从岛仓向其他已开通岛屿发货。"),X+99,Y+597,19,688,Muted,1.43,2);
        PageButton(X+830,Y+590,396,58,TEXT("安排一班货轮"),EPage::Freight,Boat,Primary);
        Txt(TEXT("货运使用起运岛仓库存，随身背包里的商品需要先存入岛仓。"),X+38,Y+674,17,Muted,0,1180);
        return;
    }
    if(P.Tab==1)
    {
        TArray<const FTICargo*> Cargo;
        for(const auto& C:S.Cargo)if(C.From==S.Local||C.To==S.Local)Cargo.Add(&C);
        P.Scroll=FMath::Clamp(P.Scroll,0,FMath::Max(0,(Cargo.Num()-1)/5));
        Round(X+34,Y+170,1192,42,12,Soft);
        Txt(TEXT("货物"),X+56,Y+191,18,Muted);Txt(TEXT("线路"),X+360,Y+191,18,Muted);
        Txt(TEXT("航程进度"),X+748,Y+191,18,Muted);Txt(TEXT("预计抵达"),X+1199,Y+191,18,Muted,2);
        for(int k=0;k<5&&P.Scroll*5+k<Cargo.Num();k++)
        {
            const auto& C=*Cargo[P.Scroll*5+k];const double Top=Y+224+k*72;
            Round(X+34,Top,1192,62,14,Fresh);
            Good(C.Item,X+67,Top+31,48);
            Txt(FString(Tide::Goods[C.Item].Label)+TEXT(" × ")+N(C.Qty),X+104,Top+23,22,Ink,0,236,1,true);
            Txt(C.From==C.To?TEXT("岛内生产配送"):C.To==S.Local?TEXT("入港货轮"):TEXT("出港货轮"),X+104,Top+47,15.5,Muted,0,236);
            Txt(C.From==C.To?FString(Tide::Isle[C.From])+TEXT(" · 工坊 → 岛仓"):FString(Tide::Isle[C.From])+TEXT(" → ")+Tide::Isle[C.To],X+360,Top+31,20,Sea,0,351,1,true);
            const bool Waiting=HarborShipWaiting(S,C);
            Meter(X+748,Top+25,201,8,1.-double(C.Tick)/FMath::Max(1,C.MaxTicks),Waiting?Coral:Sea,Rule);
            Txt(N(FMath::Clamp(FMath::RoundToInt32(100.*(1.-double(C.Tick)/FMath::Max(1,C.MaxTicks))),0,100))+TEXT("%"),X+974,Top+30,17,Muted,0,65);
            const bool Full=S.Lands[C.To].StockTotal()+C.Qty>S.Lands[C.To].StockCap();
            Txt(Waiting?TEXT("大风候航"):Full&&C.Tick<=1?TEXT("等待仓位"):N(C.Tick)+TEXT(" 小时"),X+1204,Top+31,20,Waiting||Full?Amber:Ink,2,171,1,true);
        }
        if(Cargo.IsEmpty())
        {
            Icon(Boat,X+630,Y+324,104);Txt(TEXT("海面暂时很安静"),X+630,Y+419,29,Ink,1,1010,1,true);
            Txt(TEXT("本岛相关的货轮和生产货车会在这里显示。"),X+630,Y+468,20,Muted,1,1100);
        }
        Paging(X+35,Y+618,420,Cargo.Num(),5);
        PageButton(X+954,Y+613,272,48,TEXT("安排新的货运"),EPage::Freight,Boat,Primary);
        Txt(TEXT("大风可能暂停海运。灯塔或防灾工程可以保障航程，满仓的货物会在港外等候。"),X+38,Y+676,17,Muted,0,1180);
        return;
    }
    Txt(TEXT("每天清晨备货，09:00 自动发船"),X+39,Y+187,25,Ink,0,1179,1,true);
    int Row=0;
    for(const auto& Island:S.Lands)if(Island.Owned)
    {
        const double Top=Y+228+Row++*106;
        const bool Active=Island.ShipTo>=0&&Island.ShipTo<Tide::Islands&&Island.ShipBatch>0;
        Round(X+34,Top,1192,93,18,Island.Id==S.Local?0xe1e8cd:Soft);
        Dot(X+81,Top+46,29,Island.Id==S.Local?Sea:0xa6c6b1);Icon(Boat,X+81,Top+46,44);
        Txt(Tide::Isle[Island.Id],X+129,Top+29,24,Ink,0,190,1,true);
        Txt(Island.Id==S.Local?TEXT("本岛起运港"):TEXT("外岛起运港"),X+129,Top+63,16.5,Muted);
        if(Active)
        {
            Good(Island.ShipItem,X+361,Top+45,54);
            Txt(FString(Tide::Goods[Island.ShipItem].Label)+TEXT(" × ")+N(Island.ShipBatch)+TEXT("  →  ")+Tide::Isle[Island.ShipTo],X+405,Top+31,23,Sea,0,483,1,true);
            Txt(TEXT("保留 ")+N(Island.Reserve[Island.ShipItem])+TEXT(" 份 · 每班运费 ")+Money(G.FreightFee(Island.ShipBatch)),X+405,Top+64,17,Muted,0,490);
            if(Island.Id==S.Local)Button(X+1030,Top+25,174,43,TEXT("取消这条航线"),TEXT("Confirm"),9,0,OnLight);
            else Txt(TEXT("前往该岛调整"),X+1203,Top+46,18,Muted,2,224);
        }
        else
        {
            Txt(TEXT("尚未预约每日货轮"),X+348,Top+35,22,Muted,0,574);
            Txt(TEXT("为岛仓挑一件商品，固定数量每日送达。"),X+348,Top+66,17.5,Muted,0,574);
            if(Island.Id==S.Local)PageButton(X+1030,Top+25,174,43,TEXT("建立每日航线"),EPage::Freight,Boat,Primary);
        }
    }
    Round(X+34,Y+572,1192,91,17,Dark);
    Icon(Book,X+73,Y+617,49);
    Lines(TEXT("每座岛可预约一条起运航线。每日 09:00，商品数量达到「每班数量 + 安全库存」时自动发货。运费、目的岛仓位和渡轮站仍需满足要求。"),X+117,Y+599,19,1070,Paper,1.5,2);
}
