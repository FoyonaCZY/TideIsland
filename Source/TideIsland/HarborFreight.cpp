#include "HarborFreight.h"
#include "HarborIsle.h"
#include "HarborKit.h"
#include "IslandOutlook.h"

using namespace Harbor;
using Tide::FSim;

namespace
{
constexpr double Wide=1200,Tall=704,SeaW=788,SeaH=584,Aside=340;
const FVector2D Spots[Tide::Islands]={{238,316},{586,166},{592,430}}; // on the picture of the sea
const double Sizes[Tide::Islands]={392,306,252};
struct FFreightView {double Page=-1;int Item=-1,To=-1;} View;

struct FMatch {int Item,Spare,Lack,Send;};
const TArray<int>& FreightItems()
{
    static TArray<int> All;
    if(All.IsEmpty())for(int I=0;I<Tide::CountItems;++I)if(Tide::Storable(I))All.Add(I);
    return All;
}
int Incoming(const FSim& G,int Island,int Item=-1){int Sum=0;for(const auto& C:G.S.Cargo)if(C.To==Island&&(Item<0||C.Item==Item))Sum+=C.Qty;return Sum;}
bool Raw(int Item){return Tide::Storable(Item);}
// What is over once everybody on the island has had theirs, and what they are short of.
int Over(const FSim& G,const FTILand& L,int Item){return FMath::Max(0,L.Stocks[Item]-Tide::KeepBack(G,L,Item));}
int Short(const FSim& G,const FTILand& L,int Item)
{
    int Need=0;for(const auto& U:Tide::UsersOf(G,L,Item))if(U.Here&&(U.Who==Tide::EUser::Recipe||U.Who==Tide::EUser::Counter))Need+=U.Qty*3;else if(U.Who==Tide::EUser::Project||U.Who==Tide::EUser::Order)Need+=U.Qty;
    return FMath::Max(0,Need-L.Stocks[Item]-Incoming(G,L.Id,Item));
}
TArray<FMatch> Matches(const FSim& G,const FTILand& A,const FTILand& B)
{
    TArray<FMatch> Out;const int Room=FMath::Max(0,B.StockCap()-B.StockTotal()-Incoming(G,B.Id));
    for(int I:FreightItems()){const int S=Over(G,A,I),L=Short(G,B,I);if(S>0&&L>0)Out.Add({I,S,L,FMath::Clamp(FMath::Min3(S,L,Room),0,120)});}
    Out.StableSort([](const FMatch& X,const FMatch& Y){return X.Send>Y.Send;});
    if(Out.IsEmpty())
    {
        // Nothing is short over there: offer what lies about here.
        for(int I:FreightItems())if(const int S=Over(G,A,I);S>5)Out.Add({I,S,0,FMath::Clamp(FMath::Min3(S,30,Room),0,120)});
        Out.StableSort([](const FMatch& X,const FMatch& Y){return X.Spare>Y.Spare;});
    }
    return Out;
}
// How much of an item it makes sense to send.
int Suggest(const FSim& G,int To,int Item)
{
    const auto& L=G.Here();const auto& T=G.S.Lands[To];const int Room=T.Owned?FMath::Max(0,T.StockCap()-T.StockTotal()-Incoming(G,To)):99,Spare=Over(G,L,Item),Lack=T.Owned?Short(G,T,Item):0,Have=L.Stocks[Item];
    return FMath::Clamp(FMath::Min(Room,Lack?FMath::Min(Lack,Spare?Spare:Have):Spare?FMath::Min(30,Spare):FMath::Min(10,Have)),1,99);
}
int Hours(int From,int To,int Qty){return 4+FMath::Abs(From-To)+Qty/18;}
FVector2D Curve(FVector2D A,FVector2D B,double T){const FVector2D M=(A+B)*.5+FVector2D(-(B-A).Y,(B-A).X)*.13;return FMath::Lerp(FMath::Lerp(A,M,T),FMath::Lerp(M,B,T),T);}
FVector2D Harbour(const FSim& G,int Island,double X,double Y)
{
    // Boats leave from the quay, a little way out
    const FVector2D C(X+Spots[Island].X,Y+Spots[Island].Y),At=IslePoint(Island,Tide::Pt(G.S.Lands[Island].Dock),C.X,C.Y,Sizes[Island]);
    return C+(At-C)*1.12;
}
void ItemTag(AHarborHUD& UI,double CX,double CY,int Item,int Qty,const FString& Extra,uint32 Skin=Fresh)
{
    const FString Text=TEXT("×")+N(Qty)+Extra;const double W=UI.Len(Text,14,0,true)+44;
    UI.Shade(CX-W*.5,CY-14,W,28,14,.22);UI.Round(CX-W*.5,CY-14,W,28,14,Skin,.98);UI.Good(Item,CX-W*.5+18,CY,25);UI.Txt(Text,CX-W*.5+32,CY+.5,14,Ink,0,0,1,true);
}
double Push01(AHarborHUD& UI,int I){return UI.Push(TEXT("Dest"),I);}
void SeaMap(AHarborHUD& UI,double X,double Y,const FSim& G,int Chosen)
{
    auto& P=*UI.Captain;const auto& S=G.S;
    if(auto* Sea_=SeaPicture(UI,int(SeaW*.5),int(SeaH*.5),11))UI.Blit(Sea_,X,Y,SeaW,SeaH,0,0,SeaW*.5,SeaH*.5);
    UI.Hit(X,Y,SeaW,SeaH,NAME_None);
    // Small waves come and go
    for(int I=0;I<26;++I)
    {
        const double Beat=P.Subtle?.5:FMath::Frac(P.T*.13+I*.387),A=FMath::Sin(Beat*PI)*.42,Wx=X+30+FMath::Frac(I*.618)*(SeaW-70)+(P.Subtle?0:Beat*14),Wy=Y+24+FMath::Frac(I*.271+.13)*(SeaH-52);
        bool Ashore=false;for(int K=0;K<Tide::Islands;++K)Ashore|=FVector2D::Distance(FVector2D(Wx+13-X,Wy-Y),Spots[K])<Sizes[K]*.47;if(Ashore)continue;
        for(int K=0;K<2;++K){const double Q=Wx+K*13;UI.Stroke(Q,Wy,Q+4,Wy-3.4,1.8,White,A);UI.Stroke(Q+4,Wy-3.4,Q+9,Wy-3.4,1.8,White,A);UI.Stroke(Q+9,Wy-3.4,Q+13,Wy,1.8,White,A);}
    }
    // Lanes between open islands
    for(int A=0;A<Tide::Islands;++A)for(int B=A+1;B<Tide::Islands;++B)
    {
        const bool Open=S.Lands[A].Owned&&S.Lands[B].Owned,Daily=Open&&((S.Lands[A].ShipTo==B&&S.Lands[A].ShipBatch>0)||(S.Lands[B].ShipTo==A&&S.Lands[B].ShipBatch>0));if(!Open)continue;
        const FVector2D From=Harbour(G,A,X,Y),To=Harbour(G,B,X,Y);const int Dots=30;
        for(int I=1;I<Dots;++I){const double T=double(I)/Dots;const auto V=Curve(From,To,T);const double Run=Daily&&!P.Subtle?FMath::Frac(T*5.-P.T*.55*(S.Lands[A].ShipTo==B?1:-1)):.5;UI.Dot(V.X,V.Y,Daily?2.6+1.2*FMath::Sin(Run*PI):2.,White,Daily?.95:.5);}
    }
    for(int I=0;I<Tide::Islands;++I)
    {
        const FVector2D C(X+Spots[I].X,Y+Spots[I].Y);const bool Owned=S.Lands[I].Owned,On=I==Chosen;const double Half=Sizes[I]*.36;
        const double A=UI.Hover(C.X-Half,C.Y-Half,Half*2,Half*2+30,TEXT("Dest"),I),Down=UI.Push(TEXT("Dest"),I);
        DrawIsle(UI,I,C.X,C.Y-A*3+Down*3,Sizes[I]*(1+.025*A-.02*Down),Owned?1.:.62);
        if(On)
        {
            // A line of floats around the island that is chosen, drifting along the coast
            const auto& Shore=IsleCoast(I);const int Count=Shore.Num();const double Drift=P.Subtle?0.:FMath::Frac(P.T*.22)*3,Grow=1+.05*Push01(UI,I);
            for(int K=0;K<Count;K+=3){const double Q=K+Drift;const auto V=IslePoint(I,FMath::Lerp(Shore[int(Q)%Count],Shore[(int(Q)+1)%Count],FMath::Frac(Q)),C.X,C.Y,Sizes[I]*Grow);UI.Dot(V.X,V.Y+1.4,3.6,0x0d4a5c,.25);UI.Dot(V.X,V.Y,3.2,White);}
        }
        // Name, and what the place is to you
        const FString Name=Tide::Isle[I];const double W=UI.Len(Name,18,0,true)+(I==S.Local?64:Owned?34:58),U=C.Y+Sizes[I]*.40,L=C.X-W*.5;
        UI.Shade(L,U,W,36,18,.24);UI.Round(L,U,W,36,18,On?Sea:Fresh);
        if(I==S.Local)UI.Icon(Harbor::Pin,L+22,U+17-(P.Subtle?0:FMath::Abs(FMath::Sin(P.T*2.6))*4),27);else if(!Owned)UI.Icon(Padlock,L+21,U+18,22);
        UI.Txt(Name,L+W-17,U+18.5,18,On?White:Ink,2,0,1,true);
        if(I==S.Local)UI.Hit(L,U,W,36,TEXT("Dest"),I);
    }
    // The daily runs hang on their lanes
    for(const auto& L:S.Lands)if(L.Owned&&L.ShipTo>=0&&L.ShipTo<Tide::Islands&&L.ShipBatch>0)
    {
        const auto V=Curve(Harbour(G,L.Id,X,Y),Harbour(G,L.ShipTo,X,Y),L.Id<L.ShipTo?.5:.56);ItemTag(UI,V.X,V.Y-20,L.ShipItem,L.ShipBatch,TEXT("  9:00"),0xfff3c9);
        UI.Hit(V.X-70,V.Y-34,140,28,NAME_None,0,0,FString(Tide::Isle[L.Id])+TEXT(" → ")+Tide::Isle[L.ShipTo]);
    }
    // Boats under way
    int Row=0;
    for(const auto& C:S.Cargo)if(C.From!=C.To)
    {
        const bool Held=S.Weather==Tide::Gale&&!S.Lands[C.From].Built(Tide::Beacon)&&!S.Resilience;
        const double T=FMath::Clamp((C.MaxTicks-C.Tick+(Held?0.:(S.Minute%60)/60.))/FMath::Max(1,C.MaxTicks),.06,.95);const auto A=Harbour(G,C.From,X,Y),B=Harbour(G,C.To,X,Y);const auto V=Curve(A,B,T),Next=Curve(A,B,FMath::Min(1.,T+.02));
        const bool Left=Next.X<V.X;const double Bob=P.Subtle?0:FMath::Sin(P.T*2.3+Row)*2.4;
        for(int K=1;K<6;++K){const auto W=Curve(A,B,FMath::Max(0.,T-K*.018));UI.Dot(W.X,W.Y+13,4.6-K*.6,White,.6-K*.1);}
        const double Size=58;UI.Blit(UI.Icons,V.X-Size*.5,V.Y-Size*.5+Bob,Size,Size,(Boat%8+int(Left))*192,Boat/8*192,Left?-192:192,192,White,1,P.Subtle?0:FMath::Sin(P.T*1.9+Row)*3);
        ItemTag(UI,V.X,V.Y-40+Bob,C.Item,C.Qty,Held?TEXT("  停航"):FString::Printf(TEXT("  %d 小时"),C.Tick),Held?Blush:Fresh);
        UI.Hit(V.X-34,V.Y-54,68,84,NAME_None,0,0,FString(Tide::Goods[C.Item].Label)+TEXT(" ×")+N(C.Qty)+TEXT(" → ")+Tide::Isle[C.To]);++Row;
    }
}
void Tally(const FSim& G,const FTILand& L,TArray<TPair<int,int>>& More,TArray<TPair<int,int>>& Less)
{
    for(int I:FreightItems()){if(const int V=Over(G,L,I);V>0)More.Emplace(I,V);if(const int V=Short(G,L,I);V>0)Less.Emplace(I,V);}
    auto Big=[](const auto& A,const auto& B){return A.Value>B.Value;};More.StableSort(Big);Less.StableSort(Big);
}
void Shelf(AHarborHUD& UI,double X,double Y,double W,const TCHAR* Title,const TArray<TPair<int,int>>& Items,uint32 Tint,const FString& None,FName Id=NAME_None,const FString& Help=FString())
{
    UI.Txt(Title,X,Y+10,16,Ink,0,0,1,true);
    if(Items.IsEmpty()){UI.Txt(None,X,Y+42,14.5,Muted,0,W);return;}
    for(int I=0;I<FMath::Min(5,Items.Num());++I)
    {
        const double A=X+I*(W/5),C=A+W/10-3;const double Ov=UI.Hover(A,Y+24,W/5-6,62,Id,Items[I].Key,0,Tide::Goods[Items[I].Key].Label+Help);
        UI.Round(A,Y+24,W/5-6,62,14,Ov>.02&&!Id.IsNone()?Leaf:Soft,.8);UI.Good(Items[I].Key,C,Y+47,40);UI.Txt(N(Items[I].Value),C,Y+75,13.5,Tint,1,0,1,true);
    }
}
double Top(AHarborHUD& UI,double X,double Y,const FSim& G,const FTILand& T)
{
    // Which island this is about, how many live there, how full its warehouse is
    const double W=Aside-36;
    UI.Txt(Tide::Isle[T.Id],X,Y+16,23,Ink,0,0,1,true);
    if(T.Id==G.S.Local)UI.Chip(X+W-58,Y+3,58,TEXT("当前"),Butter,Umber,26);
    if(!T.Owned){UI.Txt(TEXT("未开发"),X+W,Y+17,15,Muted,2,0,1,true);return Y+44;}
    const int Way=Incoming(G,T.Id);
    UI.Icon(Friends,X+11,Y+47,24);UI.Txt(N(T.People.Num()),X+28,Y+48,15.5,Muted,0,0,1,true);{const FString Text=Ratio(T.StockTotal(),T.StockCap());UI.Txt(Text,X+W,Y+48,15.5,T.StockTotal()+Way>=T.StockCap()?Brick:Muted,2,0,1,true);UI.Icon(Crate,X+W-16-UI.Len(Text,15.5,0,true),Y+47,24);}
    const double Cap=FMath::Max(1,T.StockCap());UI.Round(X,Y+62,W,8,4,Rule);
    UI.Round(X,Y+62,FMath::Max(8.,W*FMath::Min(1.,(T.StockTotal()+Way)/Cap)),8,4,Mint);UI.Round(X,Y+62,FMath::Max(8.,W*FMath::Min(1.,T.StockTotal()/Cap)*Roll(UI,uint32(9100+T.Id),1.)),8,4,T.StockTotal()>=T.StockCap()?Coral:Jade);
    return Y+88;
}
void Beside(AHarborHUD& UI,double X,double Y,const FSim& G,int Chosen)
{
    using namespace Tide;
    const auto& S=G.S;const auto& T=S.Lands[Chosen];const double Px=X+18,W=Aside-36;
    UI.Card(X,Y,Aside,SeaH,20);UI.Hit(X,Y,Aside,SeaH,NAME_None);
    double U=Top(UI,Px,Y+16,G,T);const double Foot=Y+SeaH;
    if(!T.Owned)
    {
        const auto Rows=UI.Wrapped(IslandIntro[Chosen],17,W-12,4);for(int I=0;I<Rows.Num();++I)UI.Txt(Rows[I],Px,U+14+I*25,17,Muted);U+=Rows.Num()*25+18;
        const int Fee=G.Permit(Chosen);const bool Rich=S.Wallet>=Fee,First=S.Lands[0].Built(Station)>0;
        auto Need=[&](bool Have,const FString& Text){UI.Dot(Px+13,U+16,12,Have?Jade:Rule);if(Have)CheckMark(UI,Px+13,U+16,5,2.6,White);UI.Txt(Text,Px+34,U+16.5,16,Have?Ink:Brick,0,W-36,1,!Have);U+=36;};
        Need(First,TEXT("轮渡码头"));Need(Rich,Tens(Fee)+(Rich?FString():TEXT("   还差 ")+Tens(Fee-S.Wallet)));
        UI.Button(Px,Foot-72,W,54,TEXT("开发  ")+Tens(Fee),TEXT("Travel"),Chosen,0,Special,Boat,First&&Rich&&!S.Insolvent,!First?FString(TEXT("需要轮渡码头")):Rich?FString():TEXT("还差 ")+Tens(Fee-S.Wallet));return;
    }
    int Idle=0,Grown=0,Lots=0;for(const auto& B:T.Places)Lots+=B.Ready()&&!IsRoad(B.Kind);for(const auto& R:T.People)if(R.Adult()){++Grown;Idle+=!R.Work;}
    const TPair<const TCHAR*,FString> Facts_[]={{TEXT("建筑"),N(Lots)},{TEXT("就业"),Ratio(Grown-Idle,Grown)},{TEXT("心情"),T.People.Num()?N(T.Happy()):FString(TEXT("–"))},{TEXT("环境"),N(FMath::RoundToInt32(double(T.Clean)))}};
    for(int I=0;I<4;++I){const double A=Px+(I%2)*(W*.5+4),V=U+(I/2)*66;UI.Round(A,V,W*.5-4,58,14,Soft,.75);UI.Txt(Facts_[I].Key,A+14,V+18,14,Muted);UI.Txt(Facts_[I].Value,A+14,V+40,19,Ink,0,0,1,true);}U+=146;
    TArray<TPair<int,int>> More,Less;Tally(G,T,More,Less);
    if(Less.Num()){Shelf(UI,Px,U,W,TEXT("短缺"),Less,Brick,TEXT(""));U+=102;}
    if(More.Num()&&U<Foot-190){Shelf(UI,Px,U,W,TEXT("富余"),More,Pine,TEXT(""));U+=102;}
    if(Chosen&&U<Foot-140){const bool Quay=T.Built(Station)&&S.Lands[0].Built(Station);UI.Icon(Boat,Px+16,U+20,32);UI.Txt(Quay?FString(TEXT("每晚自动调货")):FString(TEXT("需两岛均建轮渡码头")),Px+40,U+20.5,15.5,Quay?Pine:Brick,0,W-44,1,true);}
    if(Chosen!=S.Local)UI.Button(Px,Foot-72,W,54,TEXT("前往"),TEXT("Travel"),Chosen,0,Primary,Boat);
}
int Pick(const FSim& G,int Asked)
{
    // Somewhere that is not here: an island that is open, or the next one to open
    if(Asked>=0&&Asked<Tide::Islands&&Asked!=G.S.Local)return Asked;
    for(int I=0;I<Tide::Islands;++I)if(I!=G.S.Local&&G.S.Lands[I].Owned)return I;
    return (G.S.Local+1)%Tide::Islands;
}
void MapScreen(AHarborHUD& UI)
{
    auto& P=*UI.Captain;const auto& G=P.Game;
    if(View.Page!=UI.PageSince){View.Page=UI.PageSince;P.To=Pick(G,P.Previous==EPage::Freight||P.Previous==EPage::Map?P.To:-1);}
    double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("岛屿"),Boat,FString());
    P.To=FMath::Clamp(P.To,0,Tide::Islands-1);
    {FArrive In(UI,0,UI.PageSince);SeaMap(UI,X+26,Y+98,G,P.To);}
    FArrive In(UI,1,UI.PageSince);Beside(UI,X+Wide-26-Aside,Y+98,G,P.To);
}
void PickScreen(AHarborHUD& UI)
{
    // Any item, any amount, to the island chosen on the map
    using namespace Tide;
    auto& P=*UI.Captain;auto& G=P.Game;auto& S=G.S;auto& L=G.Here();
    const auto& All=FreightItems();if(!Storable(P.Pick))P.Pick=All[0];
    P.To=Pick(G,P.To);auto& T=S.Lands[P.To];if(View.Page!=UI.PageSince||View.Item!=P.Pick||View.To!=P.To){View.Page=UI.PageSince;View.Item=P.Pick;View.To=P.To;P.Qty=Suggest(G,P.To,P.Pick);}
    double X,Y;UI.Frame(X,Y,Wide,Tall,TEXT("手动发货"),Crate,FString());
    UI.PageButton(X+Wide-222,Y+24,138,42,TEXT("地图"),EPage::Customs,Foldout);
    const double Left=X+26,Cell=SeaW/7,Row=SeaH/5;const int Item=P.Pick;
    for(int K=0;K<All.Num();++K)
    {
        const int I=All[K];FArrive In(UI,1+K/7,UI.PageSince);
        const double A=Left+(K%7)*Cell,U=Y+98+(K/7)*Row,Cw=Cell-8,Ch=Row-8;const bool On=I==Item;const int Have=L.Stocks[I],More=Over(G,L,I),Less=T.Owned?Short(G,T,I):0;
        const double Ov=UI.Hover(A,U,Cw,Ch,TEXT("Select"),I),Q=U-Ov*2.5+UI.Push(TEXT("Select"),I)*2;
        if(On)UI.Round(A-2.5,Q-2.5,Cw+5,Ch+5,19,Sea);UI.Round(A,Q,Cw,Ch,17,On?Leaf:Ov>.02?Fresh:Soft,On||Ov>.02?1.:Have?.8:.4);
        UI.Good(I,A+Cw*.5,Q+34,54+Ov*3,Have||On?1.:.35);UI.Txt(Goods[I].Label,A+Cw*.5,Q+72,14.5,Have||On?Ink:Ghost,1,Cw-6,1,true);UI.Txt(N(Have),A+Cw*.5,Q+91,13.5,Have?Muted:Ghost,1,0,1,true);
        if(Less||More){const FString Tag=Less?TEXT("短缺"):TEXT("富余");const double B=UI.Len(Tag,12,0,true)+14;UI.Chip(A+Cw-B-6,Q+6,B,Tag,Less?Blush:Leaf,Less?Brick:Pine,18);}
    }
    const double Rx=X+Wide-26-Aside,Px=Rx+18,W=Aside-36,H=SeaH;UI.Card(Rx,Y+98,Aside,H,20);
    // From here to there
    double U=Y+112;DrawIsle(UI,S.Local,Px+52,U+44,112);DrawIsle(UI,P.To,Px+W-52,U+44,112,T.Owned?1.:.6);UI.Txt(Isle[S.Local],Px+52,U+110,15,Ink,1,0,1,true);UI.Txt(Isle[P.To],Px+W-52,U+110,15,Ink,1,0,1,true);
    for(int I=0;I<5;++I)UI.Dot(Px+W*.5-32+I*16,U+52,2.6,I==int(P.T*4)%5&&!P.Subtle?Sea:Rule);UI.Icon(Boat,Px+W*.5,U+32+(P.Subtle?0:FMath::Sin(P.T*2.2)*2),38);
    int Others=0;for(int I=0;I<Islands;++I)Others+=I!=S.Local&&S.Lands[I].Owned;if(Others>1)UI.Button(Px+W*.5-39,U+66,78,30,TEXT("切换"),TEXT("Dest"),3-S.Local-P.To,0,Neutral);
    U+=130;const int Q=FMath::Clamp(P.Qty,1,99),Fee=G.FreightFee(Q),Room=T.Owned?FMath::Max(0,T.StockCap()-T.StockTotal()-Incoming(G,T.Id)):0;const bool Quay=L.Built(Station)>0;
    UI.Round(Px,U,W,62,16,Soft,.8);UI.Good(Item,Px+34,U+31,50);UI.Txt(Goods[Item].Label,Px+66,U+31,18,Ink,0,0,1,true);UI.Txt(N(L.Stocks[Item]),Px+W-18,U+31.5,18,Muted,2,0,1,true);U+=74;
    UI.Button(Px,U,42,42,TEXT("−"),TEXT("Quantity"),0,-1,OnLight,-1,Q>1);UI.Txt(N(Q),Px+72,U+21.5,24,Ink,1,54,1,true);UI.Button(Px+102,U,42,42,TEXT("+"),TEXT("Quantity"),0,1,OnLight,-1,Q<99);
    for(int I=0;I<2;++I)UI.Button(Px+154+I*50,U+2,44,38,N(I?30:10),TEXT("Quantity"),I?30:10,0,Q==(I?30:10)?Selected:Quiet);UI.Button(Px+254,U+2,50,38,TEXT("全部"),TEXT("Quantity"),FMath::Clamp(L.Stocks[Item],1,99),0,Quiet,-1,L.Stocks[Item]>0);U+=56;
    auto Fact=[&](const TCHAR* Name,const FString& Value,bool Bad=false){UI.Txt(Name,Px+2,U+10,15,Muted);UI.Txt(Value,Px+W-2,U+10.5,16,Bad?Red:Ink,2,0,1,true);U+=26;};
    Fact(TEXT("运费"),Tens(Fee),S.Wallet<Fee);Fact(TEXT("航程"),N(Hours(S.Local,P.To,Q))+TEXT(" 小时"));Fact(TEXT("剩余库容"),T.Owned?N(Room):FString(TEXT("未开发")),!T.Owned||Room<Q);
    UI.Txt(TEXT("保留"),Px+2,U+20,15,Muted);UI.Stepper(Px+W-168,U+2,168,N(L.Reserve[Item]),TEXT("Reserve"),Item,1);
    const FString Why=!T.Owned?FString(TEXT("未开发")):!Quay?FString(TEXT("需要轮渡码头")):L.Stocks[Item]<Q?FString(TEXT("库存不足")):Room<Q?FString(TEXT("对方仓库已满")):S.Wallet<Fee?FString(TEXT("余额不足")):FString();
    const double Foot=Y+98+H;UI.Button(Px,Foot-128,W,54,TEXT("发货 ×")+N(Q),TEXT("Dispatch"),Item,Q,Primary,Boat,Why.IsEmpty(),Why);
    const bool Daily=L.ShipTo==P.To&&L.ShipItem==Item&&L.ShipBatch==Q;
    if(Daily)UI.Button(Px,Foot-66,W,44,TEXT("取消每日航线"),TEXT("StopRun"),0,0,Selected);else UI.Button(Px,Foot-66,W,44,TEXT("设为每日航线"),TEXT("AutoShip"),Item,Q,Neutral,Calendar,T.Owned&&Quay,Why);
    if(!Why.IsEmpty())UI.Txt(Why,Px+W*.5,Foot-142,14.5,Brick,1,W);
}
}
namespace Harbor
{
bool FreightPages(AHarborHUD& UI,EPage Page)
{
    if(Page==EPage::Customs){MapScreen(UI);return true;}
    if(Page==EPage::Freight){PickScreen(UI);return true;}
    return false;
}
bool FreightCommand(AIslandCaptain& P,FName Id,int A,int B)
{
    (void)B;
    if(Id==TEXT("SendOne")){P.Show(EPage::Freight,Tide::Storable(A)?A:0);return true;}
    if(Id==TEXT("StopRun")){P.Game.Route(-1,0,0);return true;}
    return false;
}
}
