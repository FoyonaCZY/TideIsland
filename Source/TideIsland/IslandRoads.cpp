#include "IslandRoads.h"
#include "IslandCost.h"
#include "CoastalScene.h"
#include "IslandBuildProps.h"
#include "IslandClimate.h"
#include "IslandSim.h"
#include "TideIsland.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"

// The street network. Every tile knows its shape from its neighbours; the drawing below happens in a canonical
// position (End opens to +X, Bend joins +X and +Y, Tee lacks -Y) and is turned into place by quarter turns.
namespace Tide::Clay::Roads
{
// ---------------------------------------------------------------- terrain

double FRelief::At(P Tile)const
{
    const double X=FMath::Clamp((Tile.X+32.)*Fine,0.,Side-1.001),Y=FMath::Clamp((Tile.Y+32.)*Fine,0.,Side-1.001);
    const int I=int(X),J=int(Y);const double U=X-I,W=Y-J;
    return FMath::Lerp(FMath::Lerp(double(Z[I*Side+J]),double(Z[(I+1)*Side+J]),U),FMath::Lerp(double(Z[I*Side+J+1]),double(Z[(I+1)*Side+J+1]),U),W);
}
V FRelief::Up(P Tile)const
{
    constexpr double E=.16;
    return V(At(Tile-P(E,0))-At(Tile+P(E,0)),At(Tile-P(0,E))-At(Tile+P(0,E)),2*E*Unit).GetSafeNormal();
}
const FRelief& Relief(int Island)
{
    static FRelief Lands[Islands];static uint32 Shaped[Islands]={};const int Of=FMath::Clamp(Island,0,Islands-1);auto& L=Lands[Of];
    if(L.Z.IsEmpty()||Shaped[Of]!=LandStamp(Of))
    {
        Shaped[Of]=LandStamp(Of);
        L.Z.SetNumUninitialized(FRelief::Side*FRelief::Side);
        ParallelFor(FRelief::Side,[&](int I){for(int J=0;J<FRelief::Side;++J)L.Z[I*FRelief::Side+J]=float(WalkHeight(Island,P(double(I)/FRelief::Fine-32.,double(J)/FRelief::Fine-32.)));});
    }
    return L;
}

// ---------------------------------------------------------------- shape of a tile

static bool Opens(int K)       // shops, services and sights get a paved forecourt up to their lot
{
    switch(K)
    {
    case Apt:case Market:case Warehouse:case School:case Clinic:case Well:case Recycle:case Fishery:case Mill:case Bakery:case Creamery:case JuiceBar:case Loom:case Workshop:case Kitchen:case Cannery:
    case Bazaar:case Mall:case BankHouse:case GasStation:case Offices:case DiveShop:case Casino:case College:case Hospital:case Police:case FireHouse:case PostOffice:case TvStation:case Stadium:case NationalMuseum:
    case Assembly:case Capitol:case CentralBank:case Embassy:case Patrol:case CargoPort:case CruisePier:case Airport:case HighRise:case Social:
    case SugarMill:case OilMill:case FishCannery:case Bottler:case Shipyard:case CementWorks:case BoxYard:case Diesel:case Desal:case Sewage:case CableStation:case DataCentre:case LaunchPad:
    case Inn:case Cafe:case Museum:case Station:case Hall:case Fountain:case ParcelStation:case EbikeDock:case Barbecue:case SurfShop:case Hotel:case Toilet:case Vending:case PhotoSign:case Cinema:case Ferris:case GiftShop:return true;
    default:return false;
    }
}
static bool Gated(int K){return K==Villa||K==ControlTower||K==Phosphate||K==VanillaFarm||K==CaneField||K==Statue||K==Home||K==Farm||K==Coop||K==Ranch||K==Orchard||K==Hive||K==Greenhouse||K==Camp||K==Park||K==Court||K==Beacon||K==Beach;} // a path from the pavement to the gate

FForm FormOf(int Mask)
{
    Mask&=15;const int N=FMath::CountBits64(uint64(Mask));
    if(N==0)return {EForm::Plaza,0};
    if(N==4)return {EForm::Cross,0};
    if(N==1)return {EForm::End,int(FMath::FloorLog2(uint32(Mask)))};
    if(N==3){int Gap=0;while(Mask>>Gap&1)++Gap;return {EForm::Tee,(Gap+1)&3};}
    if(Mask==5)return {EForm::Straight,0};
    if(Mask==10)return {EForm::Straight,1};
    for(int I=0;I<4;++I)if((Mask>>I&1)&&(Mask>>((I+1)&3)&1))return {EForm::Bend,I};
    return {};
}
static P Spin(P A,int Turn){switch(Turn&3){case 0:return A;case 1:return P(-A.Y,A.X);case 2:return P(-A.X,-A.Y);default:return P(A.Y,-A.X);}}
// The free side a shelter or a lamp prefers: closed, and no door behind it.
static int Kerbside(const FTile& T)
{
    const FForm F=FormOf(T.Mask);int Best=-1,Score=-1;
    for(int I=0;I<4;++I)
    {
        if(T.Mask>>I&1)continue;
        const int Worth=(T.Door>>I&1?0:4)+(T.Front>>I&1?1:0)+(F.Kind==EForm::End&&I==((F.Turn+2)&3)?-1:1);
        if(Worth>Score){Score=Worth;Best=I;}
    }
    return Best;
}
FTile Look(FFinder At,FIntPoint Cell)
{
    static const FIntPoint Fronts[4]={{-1,0},{0,-1},{1,0},{0,1}};
    FTile T;
    for(int I=0;I<4;++I)
    {
        const auto* B=At(Cell+Cardinal[I]);if(!B)continue;
        if(IsRoad(B->Kind)){T.Mask|=1<<I;continue;}
        const FIntPoint Seen=QuarterTurn(Cell-B->Cell,4-(B->Turn&3));const int Wide=B->Kind<CountKinds?Plans[B->Kind].Wide:1; // from its front row
        const bool Faces=Seen.X==-1&&Seen.Y>=-((Wide-1)/2)&&Seen.Y<=Wide/2;
        if(Seen==FIntPoint(-1,0)&&(Opens(B->Kind)||Gated(B->Kind)))T.Door|=1<<I;
        if((Faces&&Opens(B->Kind))||B->Kind==Hall||B->Kind==Fountain||B->Kind==Station)T.Front|=1<<I;
    }
    const auto* Own=At(Cell);
    if(Own&&Own->Kind==Stop)if(const int I=Kerbside(T);I>=0)T.Front|=1<<I;
    for(int I=0;I<4;++I)
    {
        const int J=(I+1)&3;if(!(T.Mask>>I&1)||!(T.Mask>>J&1))continue;
        const FIntPoint A=Cell+Cardinal[I],Z=Cell+Cardinal[J],D=A+Cardinal[J];const auto* B=At(D);if(!B)continue;
        const FIntPoint Gate=B->Cell+Fronts[B->Turn&3];
        if(IsRoad(B->Kind)||(Opens(B->Kind)&&(Gate==A||Gate==Z))||B->Kind==Hall||B->Kind==Fountain||B->Kind==Station)T.Corner|=1<<I;
    }
    return T;
}
FPost PostAt(const FTile& T,int PlaceKind)
{
    const FForm F=FormOf(T.Mask);const bool Shelter=PlaceKind==Stop;
    auto Facing=[](P At,P Out){return FPost{At,FMath::RadiansToDegrees(FMath::Atan2(Out.Y,Out.X))};};
    switch(F.Kind)
    {
    case EForm::Plaza:return Shelter?FPost{P(96,0),0}:FPost{P(0,0),0};
    case EForm::Cross:return Facing(P(Strip,Strip)*.96,P(1,1));
    case EForm::Bend:{const P O=Spin(P(-1,-1).GetSafeNormal(),F.Turn);return Facing(Spin(P(Lot,Lot),F.Turn)+O*(Lot+Strip),O);}
    case EForm::End:if(!Shelter){const P O=Spin(P(-1,0),F.Turn);return Facing(O*(Bay-BayX+44),O);}[[fallthrough]];
    default:{const P O=Pt(Cardinal[FMath::Max(0,Kerbside(T))]);return Facing(O*(Shelter?Strip-2:Strip),O);}
    }
}
void Cover(const FTile& T,TFunctionRef<void(P,P,double)> Add)
{
    const FForm F=FormOf(T.Mask);
    auto Box=[&](P C0,P H){const P A=Spin(C0,F.Turn),B=F.Turn&1?P(H.Y,H.X):H;Add(A,B,0);};
    auto Disc=[&](P C0,double R){Add(Spin(C0,F.Turn),P::ZeroVector,R);};
    switch(F.Kind)
    {
    case EForm::Plaza:Add(P::ZeroVector,P(Walk-46,Walk-46),46);break;
    case EForm::End:Box(P((Lot+20)*.5,0),P((Lot-20)*.5,Walk));Disc(P(BayX,0),Bay+Walk-Lane);break;
    case EForm::Straight:Box(P::ZeroVector,P(Lot,Walk));break;
    case EForm::Bend:for(int I=0;I<=6;++I)Disc(P(Lot,Lot)+P(FMath::Cos(PI+I*PI/12),FMath::Sin(PI+I*PI/12))*Lot,Walk);Box(P(210,210),P(40,40));break;
    case EForm::Tee:Box(P::ZeroVector,P(Lot,Walk));Box(P(0,(Lot-Walk)*.5),P(Walk,(Lot+Walk)*.5));break;
    default:Box(P::ZeroVector,P(Lot,Walk));Box(P::ZeroVector,P(Walk,Lot));break;
    }
    for(int I=0;I<4;++I)if(T.Corner>>I&1&&F.Kind>=EForm::Tee)Add((Pt(Cardinal[I])+Pt(Cardinal[(I+1)&3]))*(Walk+Lot)*.5,P(Lot-Walk,Lot-Walk)*.5,0);
    for(int I=0;I<4;++I)
    {
        const P D=Pt(Cardinal[I]),Across(FMath::Abs(D.Y),FMath::Abs(D.X));
        if(T.Front>>I&1)Add(D*(Lot-60),P(FMath::Abs(D.X),FMath::Abs(D.Y))*62+Across*Lot,0);
        else if(T.Door>>I&1)Add(D*(Lot-60),P(FMath::Abs(D.X),FMath::Abs(D.Y))*62+Across*50,0);
    }
}

void Treads(const FTILand& L,FFinder At,TArray<FTread>& Out)
{
    static const FIntPoint Fronts[4]={{-1,0},{0,-1},{1,0},{0,1}};
    Out.Reset();
    TArray<bool> Shut;Shut.Init(false,FMap::Size);for(const auto& N:L.Nodes)if(FMap::Inside(N.Cell)&&(N.Kind==Tree||N.Kind==Boulder||N.Kind==Fruit||N.Kind==Pool||N.Kind==TidePool))Shut[FMap::Id(N.Cell)]=true;
    auto Free=[&](FIntPoint T){return FMap::Inside(T)&&!Shut[FMap::Id(T)]&&!At(T)&&Coast(L.Id,Pt(T))>.42;};
    // Out from all streets at once, so every tile knows the way to its nearest one and paths join.
    TArray<int> From,Far,Queue;From.Init(-1,FMap::Size);Far.Init(-1,FMap::Size);
    for(const auto& B:L.Places)if(IsRoad(B.Kind)&&FMap::Inside(B.Cell)){Far[FMap::Id(B.Cell)]=0;Queue.Add(FMap::Id(B.Cell));}
    for(int Q=0;Q<Queue.Num();++Q)
    {
        const int I=Queue[Q];if(Far[I]>=5)continue;const FIntPoint T=FMap::Coords(I);
        auto Step=[&](FIntPoint N)
        {
            if(!Free(N))return;
            const int K=FMap::Id(N);if(Far[K]<0){Far[K]=Far[I]+1;From[K]=I;Queue.Add(K);return;}
            // The same number of tiles straight ahead beats a slanted way.
            if(Far[K]==Far[I]+1&&Range(N,T)==1&&From[K]>=0&&Range(N,FMap::Coords(From[K]))>1)From[K]=I;
        };
        if(Far[I]>0)for(int J=0;J<4;++J){const FIntPoint A=Cardinal[J],B=Cardinal[(J+1)&3];if(Free(T+A)&&Free(T+B))Step(T+A+B);}
        for(int J=0;J<4;++J)Step(T+Cardinal[J]);
    }
    TArray<int> Used;Used.Init(0,FMap::Size);TArray<TArray<P>> Ways;
    // Nothing but open lawn between two points, with a little room on both sides.
    auto Clear=[&](const P& A,const P& B,const FIntPoint& Own)
    {
        const P D=B-A,Q=P(-D.Y,D.X).GetSafeNormal()*.16;const int N=FMath::Max(1,FMath::CeilToInt(D.Size()/.12));
        for(int I=0;I<=N;++I)for(double Side:{-1.,1.}){const FIntPoint T=Cell(FMath::Lerp(A,B,double(I)/N)+Q*Side);if(T!=Own&&!Free(T)&&!(FMap::Inside(T)&&!Far[FMap::Id(T)]))return false;}
        return true;
    };
    for(const auto& B:L.Places)
    {
        if((B.Hours>0&&!B.Upgrade)||!(Opens(B.Kind)||Gated(B.Kind)))continue;
        bool Kerbed=false;for(const auto& Step:Cardinal){const auto* Next=At(B.Cell+Step);Kerbed|=Next&&IsRoad(Next->Kind);}if(Kerbed)continue;   // already on a street
        const FIntPoint Way=Fronts[B.Turn&3],Door=B.Cell+Way;if(!FMap::Inside(Door)||At(Door)||Far[FMap::Id(Door)]<1)continue;
        const P Gate=Pt(B.Cell)+Pt(Way)*.47;TArray<P> Line;Line.Add(Gate);double Long=0;
        for(FIntPoint T=Door;;)
        {
            const int I=FMap::Id(T);
            if(!Far[I]){const P D=Line.Last()-Pt(T);const bool X=FMath::Abs(D.X)>FMath::Abs(D.Y);Line.Add(Pt(T)+(X?P(FMath::Sign(D.X)*Walk/Unit,D.Y*.5):P(D.X*.5,FMath::Sign(D.Y)*Walk/Unit)));break;}
            Line.Add(Pt(T));T=FMap::Coords(From[I]);
        }
        // Cut every corner that can be cut, then see whether this is still the short way.
        for(int I=0;I+2<Line.Num();){int J=Line.Num()-1;while(J>I+1&&!Clear(Line[I],Line[J],B.Cell))--J;if(J>I+1)Line.RemoveAt(I+1,J-I-1);++I;}
        for(int I=0;I+1<Line.Num();++I)Long+=P::Distance(Line[I],Line[I+1]);
        if(Long>3.6||Long>P::Distance(Line[0],Line.Last())*1.3+.25)continue;
        TSet<int> Over;for(int I=0;I+1<Line.Num();++I)for(double T=0;T<1;T+=.1){const FIntPoint Q=Cell(FMath::Lerp(Line[I],Line[I+1],T));if(FMap::Inside(Q))Over.Add(FMap::Id(Q));}for(int I:Over)++Used[I];
        // Nobody walks along a ruler either.
        for(int I=Line.Num()-1;I>0;--I)if(P::Distance(Line[I-1],Line[I])>1.1){const P D=Line[I]-Line[I-1];Line.Insert((Line[I-1]+Line[I])*.5+P(-D.Y,D.X).GetSafeNormal()*(Noise(B.Cell.X+I,B.Cell.Y,31)-.5)*.26,I);}
        Ways.Add(MoveTemp(Line));
    }
    for(const auto& Line:Ways)for(int I=0;I+1<Line.Num();++I)
    {
        const P A=Line[FMath::Max(0,I-1)],B=Line[I],C0=Line[I+1],D=Line[FMath::Min(Line.Num()-1,I+2)];const int Steps=FMath::Max(2,FMath::CeilToInt(P::Distance(B,C0)/.07));
        for(int J=0;J<Steps;++J)
        {
            const double T=double(J)/Steps;const P Q=.5*((2*B)+(C0-A)*T+(2*A-5*B+4*C0-D)*T*T+(3*B-A-3*C0+D)*T*T*T);const FIntPoint Tile=Cell(Q);if(!FMap::Inside(Tile))continue;
            Out.Add({Tile,(Q-Pt(Tile))*Unit,float(23+4*FMath::Clamp(Used[FMap::Id(Tile)]-1,0,4)+4*FMath::PerlinNoise2D(Q*2.3))});
        }
    }
}

// ---------------------------------------------------------------- letters

const TArray<FStroke>& Glyph(TCHAR Letter)
{
    struct FWord {TCHAR Letter;const char* Path;};
    static const FWord Book[]={
        {TEXT('潮'),"10,92 18,82;4,64 13,55;5,6 12,20 18,38;27,89 55,89;41,99 41,76;29,75 53,75 53,45 29,45 29,75;29,60 53,60;24,30 58,30;41,45 41,2;66,93 66,40 58,3;66,93 94,93 94,9 84,5;66,66 94,66;66,40 94,40"},
        {TEXT('汐'),"10,92 22,80;4,62 16,52;6,6 14,20 24,40;56,98 46,72 30,48;51,82 90,82 82,52 62,20 34,2;50,60 68,42"},
        {TEXT('岛'),"52,99 44,86;22,86 22,46;22,86 78,86 78,62 68,57;44,77 54,66;22,46 91,46 88,14 82,5 70,8;25,32 25,9 66,9 66,30;46,40 46,9"},
        {TEXT('公'),"40,94 28,70 8,50;60,94 74,70 94,50;50,54 36,30 18,13 78,15;62,36 82,6"},
        {TEXT('交'),"50,99 50,85;8,80 92,80;34,70 14,52;64,70 88,52;70,55 46,22 10,2;30,52 56,20 92,2"},
        {TEXT('慢'),"16,98 16,2;5,76 8,54;27,78 31,62;44,95 84,95 84,68 44,68 44,95;44,81 84,81;37,60 93,60 93,41 37,41 37,60;55,60 55,41;74,60 74,41;42,31 84,31 66,12 36,0;50,25 70,9 95,0"},
        {TEXT('码'),"6,88 44,88;26,88 18,60 4,40;14,52 14,10 38,10 38,50 14,50;54,90 86,90 80,54;60,74 56,52 92,52 90,20 84,6 72,8;50,28 78,28"},
        {TEXT('头'),"30,92 40,80;18,72 30,62;8,42 92,42;54,96 54,50 44,24 12,2;58,28 88,4"},
        {TEXT('3'),"24,82 40,94 62,94 74,80 72,64 54,54 40,54;54,54 74,44 78,26 66,8 42,4 22,16"},
        {TEXT('0'),"50,95 30,86 22,62 22,36 30,12 50,4 70,12 78,36 78,62 70,86 50,95"}};
    static TMap<TCHAR,TArray<FStroke>> Known;
    if(Known.IsEmpty())for(const auto& W:Book)
    {
        TArray<FStroke> Out;FStroke Now;double X=0,Value=0;bool Digit=false;
        for(const char* C0=W.Path;;++C0)
        {
            if(*C0>='0'&&*C0<='9'){Value=Value*10+(*C0-'0');Digit=true;continue;}
            if(Digit){if(*C0==',')X=Value;else Now.Add(P(X,Value));Value=0;Digit=false;}
            if(*C0==';'||!*C0){Out.Add(Now);Now.Reset();if(!*C0)break;}
        }
        Known.Add(W.Letter,Out);
    }
    static const TArray<FStroke> None;const auto* Found=Known.Find(Letter);return Found?*Found:None;
}

// ---------------------------------------------------------------- drawing one tile

struct FPlan
{
    FTile Tile;FForm Form;
    int Zebra=0,Stop=0;       // world bits: crossing on that arm of a junction; stop line at that end of a street
    int Ahead[2]={0,0};       // where a driver may go after the stop line at the +X and at the -X end, world bits
    bool Middle=false;        // crossing in front of a shop
    bool Works=false,Any=false;
    int Kind=Road,Level=1;
    FIntPoint Cell=FIntPoint::ZeroValue;
    double Rnd(int I)const{return Noise(Cell.X*3+I*7,Cell.Y*5+I*13,I+211);}
    uint32 Key()const{return Any?HashCombine(uint32(Tile.Corner),HashCombine(uint32(Tile.Mask|Tile.Front<<4|Tile.Door<<8|Zebra<<12|Stop<<16|Ahead[0]<<20|Ahead[1]<<24|int(Middle)<<28|int(Works)<<29),uint32(Kind*8+Level))):0u;}
};
struct FBulb {P At;double Reach,Power;};         // a lamp over the street, world cm
struct FEdge {P At,Out;double U=0;};
using FEdges=TArray<FEdge,TInlineAllocator<64>>;

// The lens and the grade deepen dark tones: this comes out as the #4A5159 of the art sheet.
static constexpr C Tar=0x606a73,Granite=0xe2e4e3,Setts=0xb3b9b9,Slab=0xd3d2cc,White=Kit::LineWhite,Yellow=Kit::LineYellow,Iron=0x3a4248;

struct FPen
{
    Batch& B;TArray<P>& Way;const FRelief& Land;const FPlan& Q;P Mid;int Turn;
    FPen(Batch& M,TArray<P>& Uv,const FRelief& L,const FPlan& Plan):B(M),Way(Uv),Land(L),Q(Plan),Mid(Pt(Plan.Cell)),Turn(Plan.Form.Turn){}
    P Tile(P A)const{return Mid+Spin(A,Turn)/Unit;}
    bool Side(int Bits,int Local)const{return Bits>>((Local+Turn)&3)&1;}
    V Out3(P D,double Z=0)const{const P R=Spin(D,Turn);return V(R.X,R.Y,Z).GetSafeNormal();}
    double Lanes=0;                               // how much wheel tracks and dust show on the asphalt being laid. Read by M_Street from UV0.y
    int Put(P A,double H,C K,P Uv,double Open=1,V N=V::ZeroVector)
    {
        const P T=Tile(A);const int I=B.Vertex(Land.World(T,H),N.IsZero()?Land.Up(T):N,K);
        Way.Add(Uv);B.UV[I].Y=Lanes;B.Col[I].A=uint8(FMath::Clamp(Open,0.,1.)*255.);return I;
    }
    void Weave(int A,int D,int N){for(int I=0;I+1<N;++I){B.TriangleIndex(A+I,A+I+1,D+I+1);B.TriangleIndex(A+I,D+I+1,D+I);}}
    template<typename F> void Grid(int NX,int NY,double H,C K,F&& Where,TFunctionRef<bool(int,int)> Hole=[](int,int){return false;})
    {
        const int Base=B.Pos.Num();
        for(int I=0;I<=NX;++I)for(int J=0;J<=NY;++J){P A,Uv;Lanes=1;Where(I,J,A,Uv);Put(A,H,K,Uv);}
        Lanes=0;
        for(int I=0;I<NX;++I)for(int J=0;J<NY;++J){if(Hole(I,J))continue;const int A=Base+I*(NY+1)+J;B.TriangleIndex(A,A+NY+1,A+NY+2);B.TriangleIndex(A,A+NY+2,A+1);}
    }
    static double Band(double X,double A,double Z,double R){return FMath::Clamp(FMath::Min((X-A+R)/R,(Z+R-X)/R),0.,1.);}
    // 1 where the kerb is lowered for a crossing.
    double Drop(P A)const
    {
        double Most=0;
        for(int I=0;I<4;++I)if(Side(Q.Zebra,I))Most=FMath::Max(Most,Band(A|Pt(Cardinal[I]),ZebraFrom+4,ZebraTo-4,20));
        if(Q.Middle)Most=FMath::Max(Most,Band(A.X,-26,26,30));
        return FMath::SmoothStep(0.,1.,Most);
    }
    double Top(double Lowered)const{return Low+Rise-Lowered*(Rise-1.4);}
    // Pavement height D cm behind the kerb line. It falls a little towards the shops, to meet their forecourt.
    double Deck(double D,double Lowered)const
    {
        const double Full=Low+Rise-FMath::Clamp((D-(Walk-Lane))/(Lot-Walk),0.,1.)*3.6;
        return FMath::Lerp(Top(Lowered),Full,FMath::SmoothStep(KerbWide+2.,60.,D));
    }

    // Kerb stones along a path (pavement on its left) and the pavement behind them, out to Rim(I).
    void Kerbs(const FEdges& E,bool Paved,int Rows,TFunctionRef<P(int)> Rim,TFunctionRef<P(int,P)> Uv,TFunctionRef<double(P)> Depth,bool Skirt=true,bool Level=false)
    {
        const int N=E.Num();TArray<double,TInlineAllocator<64>> Sunk;for(const auto& X:E)Sunk.Add(Drop(X.At));
        // Channel in front of the kerb: a dished row of small stones.
        if(!Q.Works)
        {
            B.Surf=ESurf::Concrete;const int G=B.Pos.Num();constexpr double Off[]={-Gutter,-Gutter+1,-Gutter*.45,0},Up[]={.45,.75,.62,.5},Lean[]={-.5,.16,0,-.2},Tone0[]={.72,1.02,.93,.80};
            for(int J=0;J<4;++J)for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*Off[J],Low+Up[J],Shade(Setts,Tone0[J]),P(E[I].U,13+Off[J]),J==3?.72:1,Out3(E[I].Out*Lean[J],1));
            for(int J=0;J<3;++J)Weave(G+J*N,G+(J+1)*N,N);
        }
        B.Surf=ESurf::Stone;
        const int A=B.Pos.Num();
        for(int I=0;I<N;++I)Put(E[I].At,Low-4,Shade(Granite,.76),P(E[I].U,0),.6,Out3(-E[I].Out));
        for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*.3,Top(Sunk[I])-2.4,Shade(Granite,.92),P(E[I].U,1),.96,Out3(-E[I].Out,.2));
        for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*1.1,Top(Sunk[I])-.7,Shade(Granite,1.02),P(E[I].U,1.6),1,Out3(-E[I].Out,.9));
        for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*3,Top(Sunk[I]),Shade(Granite,1.04),P(E[I].U,3),1,Out3(-E[I].Out,3));
        for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*(KerbWide-.9),Top(Sunk[I]),Granite,P(E[I].U,KerbWide));
        for(int I=0;I<N;++I)Put(E[I].At+E[I].Out*KerbWide,Top(Sunk[I])-.6,Shade(Granite,.62),P(E[I].U,KerbWide),.8,Out3(E[I].Out,1));
        for(int R=0;R<5;++R)Weave(A+R*N,A+(R+1)*N,N);
        if(B.SeasonId==3&&Paved)
        {
            // What the plough left: a low bank over the kerb, open at crossings.
            B.Surf=ESurf::Straw;constexpr double Off[]={-25,-14,-2,11,25},Rise0[]={-1.5,6.5,9.5,7.5,-1.5};const int F0=B.Pos.Num();
            for(int J=0;J<5;++J)for(int I=0;I<N;++I)
            {
                const P X=E[I].At+E[I].Out*Off[J],W=Tile(X)*Unit;const double Much=(1-FMath::SmoothStep(.05,.5,Sunk[I]))*FMath::Clamp(.72+.75*FMath::PerlinNoise2D(W*.0061)+.3*FMath::PerlinNoise2D(W*.031),0.,1.25);
                const double Floor=Off[J]<0?Low:Top(Sunk[I]);Put(X,Floor-2+(Rise0[J]+2)*Much,J==0?0xdbe6ee:0xf1f7fa,W,J==0||J==4?.86:1,Out3(E[I].Out*(J-2)*.42,1));
            }
            for(int J=0;J<4;++J)Weave(F0+J*N,F0+(J+1)*N,N);
        }
        if(!Paved)return;
        B.Surf=ESurf::Concrete;
        const C Tone=Q.Level>1?0xd8cfc0:Slab;constexpr double Course=24;
        // A dark course of pavers follows the kerb, then the light field.
        const int K=B.Pos.Num();
        for(int J=0;J<3;++J)for(int I=0;I<N;++I){const double D=KerbWide+(J==2)*Course;Put(E[I].At+E[I].Out*(J?D:D-.5),(Level?Low+Rise:Deck(D,Sunk[I]))-(J?0.:2.),Shade(Q.Level>1?0x46a89f:0x98a3a8,J?1.:.55),P(E[I].U,D-KerbWide),J?1:.8,J?V(0,0,1):Out3(-E[I].Out,1));}
        for(int J=0;J<2;++J)Weave(K+J*N,K+(J+1)*N,N);
        // Where the lawn begins, a flat edging stone holds the slabs.
        const bool Edged=Skirt&&!Level&&N>1&&Depth(Rim(N/2))<Walk-Lane+30;constexpr double Stone0=7;auto Away=[&](int I){return (Rim(I)-E[I].At).GetSafeNormal();};
        const int F=B.Pos.Num();
        for(int J=0;J<=Rows;++J)for(int I=0;I<N;++I)
        {
            const P X=FMath::Lerp(E[I].At+E[I].Out*(KerbWide+Course),Rim(I)-(Edged?Away(I)*Stone0:P::ZeroVector),double(J)/Rows);
            Put(X,Level?Low+Rise:Deck(Depth(X),Sunk[I]),Tone,Uv(I,X),Edged&&J==Rows?.86:1);
        }
        for(int J=0;J<Rows;++J)Weave(F+J*N,F+(J+1)*N,N);
        if(!Skirt)return;
        if(Edged)
        {
            B.Surf=ESurf::Stone;constexpr double In[]={Stone0,Stone0-.6,.9,0},Up[]={-.2,.7,.7,-.4},Lean[]={-1.2,-.1,.1,1.2},Tone0[]={.7,.96,.96,.84};const int R=B.Pos.Num();
            for(int J=0;J<4;++J)for(int I=0;I<N;++I){const P O=Away(I),X=Rim(I)-O*In[J];Put(X,Deck(Depth(X),Sunk[I])+Up[J],Shade(Setts,Tone0[J]*1.06),P(E[I].U+31,J*2),J?1:.8,Out3(O*Lean[J],1));}
            for(int J=0;J<3;++J)Weave(R+J*N,R+(J+1)*N,N);
            // Bare earth where the mower never comes, with a ragged edge.
            B.Surf=ESurf::Soil;const int D=B.Pos.Num();const C Earth=B.SeasonId==3?0x9aa39b:0x7a6547,Green0=B.SeasonId==3?0xa9b7a4:B.SeasonId==2?0xa79c50:0x86a34c;
            for(int J=0;J<3;++J)for(int I=0;I<N;++I)
            {
                const P O=Away(I);const P W=Tile(Rim(I))*Unit;const double Wide=(J*.5)*(9+9*FMath::PerlinNoise2D(W*.019)+6*FMath::PerlinNoise2D(W*.083));
                Put(Rim(I)+O*(Wide-(J?0.:.5)),J==0?3.4:J==1?1.5:.25,J==0?Shade(Earth,.8):J==1?Earth:Mix(Earth,Green0,.72),W,J?1:.62,Out3(O*(J==1?.35:.1),1));
            }
            for(int J=0;J<2;++J)Weave(D+J*N,D+(J+1)*N,N);B.Surf=ESurf::Concrete;
        }
        const int S=B.Pos.Num();
        for(int J=0;J<2;++J)for(int I=0;I<N;++I){const P X=Rim(I);const P O=(X-E[I].At).GetSafeNormal();Put(X,J?-14.:(Level?Low+Rise:Deck(Depth(X),Sunk[I])),Shade(Tone,J?.7:.9),Uv(I,X),J?.6:1,Out3(O.IsZero()?E[I].Out:O));}
        Weave(S,S+N,N);
    }
    // Closes the cut end of a wide pavement where the next tile has a narrow one.
    void Cap(P A,P Z,P Facing,double DA,double DZ)
    {
        B.Surf=ESurf::Concrete;const V N=Out3(Facing);const C K=Shade(Slab,.88);
        const int I=Put(A,Deck(DA,0),K,A,1,N);Put(Z,Deck(DZ,0),K,Z,1,N);Put(Z,-14,Shade(K,.8),Z,.6,N);Put(A,-14,Shade(K,.8),A,.6,N);
        const V Out=V::CrossProduct(B.Pos[I+1]-B.Pos[I],B.Pos[I+2]-B.Pos[I]);
        if((Out|N)>0){B.TriangleIndex(I,I+1,I+2);B.TriangleIndex(I,I+2,I+3);}else {B.TriangleIndex(I,I+2,I+1);B.TriangleIndex(I,I+3,I+2);}
    }
    // Follows the outward direction to the lot when that side is paved, else stops at the usual width.
    P Beyond(P A,P O)const
    {
        double Best=1.e9,Speed=1;int Hit=-1;
        for(int I=0;I<4;++I){const double S=O|Pt(Cardinal[I]);if(S<.05)continue;const double T=(Lot-(A|Pt(Cardinal[I])))/S;if(T<Best){Best=T;Hit=I;Speed=S;}}
        return Hit>=0&&Side(Q.Tile.Front,Hit)?A+O*(Best+20./FMath::Max(.4,Speed)):A+O*(Walk-Lane);
    }

    // ---- paint on the asphalt ----
    void Line(P A,P Z,double Wide,C K,double H=.5,ESurf Skin=ESurf::Asphalt)
    {
        B.Surf=Skin;const P D=(Z-A).GetSafeNormal(),O(-D.Y,D.X);const int N=FMath::Max(1,FMath::CeilToInt((Z-A).Size()/64));
        const int Base=B.Pos.Num();
        for(int I=0;I<=N;++I){const P X=FMath::Lerp(A,Z,double(I)/N);Put(X-O*Wide*.5,Low+H,K,X-O*Wide*.5);Put(X+O*Wide*.5,Low+H,K,X+O*Wide*.5);}
        for(int I=0;I<N;++I){const int S=Base+I*2;B.TriangleIndex(S,S+2,S+3);B.TriangleIndex(S,S+3,S+1);}
    }
    // The same along a circle, in one piece.
    void Bow(P Mid0,double R,double A,double Z,double Wide,C K,double H=.5)
    {
        B.Surf=ESurf::Asphalt;const int N=FMath::Max(4,FMath::CeilToInt(FMath::Abs(Z-A)*R/9)),Base=B.Pos.Num();
        for(int I=0;I<=N;++I){const V D=Rad(FMath::Lerp(A,Z,double(I)/N));for(double E:{-.5,.5}){const P X=Mid0+P(D.X,D.Y)*(R-E*Wide*FMath::Sign(Z-A));Put(X,Low+H,K,X);}}
        for(int I=0;I<N;++I){const int S=Base+I*2;B.TriangleIndex(S,S+2,S+3);B.TriangleIndex(S,S+3,S+1);}
    }
    void Poly(std::initializer_list<P> Points,C K,double H=.5,ESurf Skin=ESurf::Asphalt)
    {
        B.Surf=Skin;const int I=B.Pos.Num(),N=int(Points.size());double Area=0;const P* X=Points.begin();
        for(int J=0;J<N;++J){Area+=X[J].X*X[(J+1)%N].Y-X[J].Y*X[(J+1)%N].X;Put(X[J],Low+H,K,X[J]);}
        for(int J=1;J+1<N;++J)if(Area>0)B.TriangleIndex(I,I+J,I+J+1);else B.TriangleIndex(I,I+J+1,I+J);
    }
    void Disc(P A,double R,C K,double H,ESurf Skin,int Seg=28)
    {
        B.Surf=Skin;const int I=Put(A,Low+H,K,P(0,0));
        for(int J=0;J<Seg;++J){const V D=Rad(J*2*PI/Seg);Put(A+P(D.X,D.Y)*R,Low+H,K,P(D.X,D.Y)*R);}
        for(int J=0;J<Seg;++J)B.TriangleIndex(I,I+1+J,I+1+(J+1)%Seg);
    }
    // Text faces the driver who comes from behind Dir.
    void Word(TCHAR Letter,P At,double Size,P Dir,C K)
    {
        const P Right(-Dir.Y,Dir.X);
        for(const auto& S:Glyph(Letter))for(int I=0;I+1<S.Num();++I)
        {
            auto On=[&](P G){return At+Dir*((G.Y-50)*Size*.0115)+Right*((G.X-50)*Size*.0092);};
            const P A=On(S[I]),Z=On(S[I+1]),D=(Z-A).GetSafeNormal()*Size*.034;Line(A-D,Z+D,Size*.095,K,.55);
        }
    }
    void Arrow(P At,P Dir,int Ways)              // 1 straight on, 2 left, 4 right
    {
        // Three ways at once would read as a star, so a full junction only shows straight on.
        const P R(-Dir.Y,Dir.X);auto On=[&](double F,double S){return At+Dir*F+R*S;};if(Ways==7)Ways=1;
        Line(On(-62,0),On(Ways&1?20:4,0),6.5,White);
        if(Ways&1)Poly({On(18,-11),On(58,0),On(18,11)},White);
        for(double E:{-1.,1.})if(Ways&(E<0?2:4)){const double F=Ways&1?-26.:0.;Line(On(F-4,E*2),On(F+9,E*16),6.5,White);Poly({On(F-3,E*15),On(F+21,E*15),On(F+9,E*37)},White);}
    }
    static constexpr double Clear=Lane-Gutter-2;                // paint ends where the channel begins
    void Zebra(int Arm)
    {
        const P D=Pt(Cardinal[Arm]),O(-D.Y,D.X);constexpr double Step=2*Clear/7.;
        for(int I=0;I<7;++I){const double S=-Clear+(I+.5)*Step;Line(D*ZebraFrom+O*S,D*ZebraTo+O*S,16.5,White);}
        for(double E:{-1.,1.})Pads(D*(ZebraFrom+ZebraTo)*.5+O*E*Lane,O*E,D);
    }
    // Yellow warning studs where a crossing begins, set in a frame of stone.
    void Pads(P At,P Out,P Along)
    {
        const bool Flip=(Along.X*Out.Y-Along.Y*Out.X)<0;
        auto Sheet=[&](double D0,double D1,double Half,double Up,C K,ESurf Skin)
        {
            B.Surf=Skin;const int I=B.Pos.Num();for(int J=0;J<=2;++J)for(double E:{-Half,Half}){const double D=FMath::Lerp(D0,D1,J*.5);const P X=At+Out*D+Along*E;Put(X,Deck(D,1)+Up,K,P(E,D));}
            for(int J=0;J<2;++J){const int S=I+J*2;if(Flip){B.TriangleIndex(S,S+3,S+1);B.TriangleIndex(S,S+2,S+3);}else {B.TriangleIndex(S,S+1,S+3);B.TriangleIndex(S,S+3,S+2);}}
        };
        Sheet(KerbWide+.6,44,29.5,.45,Shade(Granite,.78),ESurf::Stone);Sheet(KerbWide+3.4,41.4,26.6,.8,0xf0bd4a,ESurf::Tile);
    }
    // Something laid by hand is never quite straight: a closed shape with rounded, ragged edges.
    void Blob(P At,P Along,double Long,double Wide,double Ragged,C K,double H,int Salt)
    {
        const P O(-Along.Y,Along.X);constexpr int N=40;B.Surf=ESurf::Asphalt;const double F0=Noise(Salt,Q.Cell.X,51)*6.3,F1=Noise(Salt,Q.Cell.Y,52)*6.3,F2=Noise(Salt,Q.Cell.X+Q.Cell.Y,53)*6.3;const int I=Put(At,Low+H,K,At);
        for(int J=0;J<N;++J)
        {
            const double A=J*2*PI/N,X=FMath::Cos(A),Y=FMath::Sin(A),R=1./FMath::Pow(FMath::Pow(FMath::Abs(X),7.)+FMath::Pow(FMath::Abs(Y),7.),1./7.),W=(FMath::Sin(A*2+F0)*.5+FMath::Sin(A*5+F1)*.34+FMath::Sin(A*9+F2)*.22)*Ragged;
            const P X0=At+Along*(X*R*Long*.5+X*W)+O*(Y*R*Wide*.5+Y*W);Put(X0,Low+H,K,X0);
        }
        for(int J=0;J<N;++J)B.TriangleIndex(I,I+1+J,I+1+(J+1)%N);
    }
    void Patch(P At,P Along,double Long,double Wide)
    {
        const int Salt=int(Q.Rnd(22)*97);Blob(At,Along,Long+5,Wide+5,2.4,0x444d54,.22,Salt);Blob(At,Along,Long,Wide,2.4,0x555e66,.36,Salt);
        if(Q.Rnd(23)<.55){const P O(-Along.Y,Along.X),Own=At+Along*(Long*.36)+O*((Q.Rnd(24)-.5)*Wide*.5);Blob(Own,Along,Long*.42+4,Wide*.62+4,2.,0x444d54,.42,Salt+3);Blob(Own,Along,Long*.42,Wide*.62,2.,0x505960,.5,Salt+3);}
    }
    // A crack that was filled with tar.
    void Tarred(P A,P Z,int Salt,double Wide=2.6)
    {
        B.Surf=ESurf::Asphalt;const P D=(Z-A).GetSafeNormal(),O(-D.Y,D.X);const int N=FMath::Max(3,FMath::CeilToInt((Z-A).Size()/7));const int Base=B.Pos.Num();const double Seed0=Salt*13.7+Q.Cell.X*3.1+Q.Cell.Y*7.7;
        for(int I=0;I<=N;++I){const double S=I*7.,Ends=FMath::Min(1.,FMath::Min(I,N-I)*.3+.1),W=FMath::PerlinNoise1D(S*.011+Seed0)*20+FMath::PerlinNoise1D(S*.047+Seed0)*5,T=Wide*(.8+.45*FMath::PerlinNoise1D(S*.06+Seed0+40))*Ends;const P X=FMath::Lerp(A,Z,double(I)/N)+O*W;Put(X-O*T*.5,Low+.3,0x434c53,X);Put(X+O*T*.5,Low+.3,0x434c53,X);}
        for(int I=0;I<N;++I){const int S=Base+I*2;B.TriangleIndex(S,S+2,S+3);B.TriangleIndex(S,S+3,S+1);}
    }
    // Pipes were laid across the street here.
    void Trench(double X,double Wide)
    {
        for(int Side0=0;Side0<1;++Side0){Line(P(X-Wide*.5-1.6,-Clear),P(X-Wide*.5-1.6,Clear),2.4,0x444d54,.30);Line(P(X+Wide*.5+1.6,-Clear),P(X+Wide*.5+1.6,Clear),2.4,0x444d54,.30);Line(P(X,-Clear),P(X,Clear),Wide,0x59626a,.28);}
    }
    void Manhole(P At)
    {
        // Collar of fresh asphalt, ring, a gap, the lid with its lifting holes and a plate in the middle.
        Disc(At,25,0x464f56,.24,ESurf::Asphalt,32);Disc(At,19.6,0x8b969d,.5,ESurf::Metal,32);Disc(At,17,0x23292e,.62,ESurf::Metal,32);Disc(At,16.2,Iron,.86,ESurf::Metal,32);Disc(At,5.6,0x5d6a73,1,ESurf::Metal,20);for(double E:{-1.,1.})Disc(At+P(E*11.6,0),1.5,0x12171a,1.02,ESurf::Metal,10);
    }
    void Valve(P At){Blob(At,P(1,0),21,21,.6,0x464f56,.24,17);Disc(At,7,0x7e8a91,.5,ESurf::Metal,18);Disc(At,5.4,Iron,.7,ESurf::Metal,18);}
    void Drain(P At,P Along)
    {
        // Lies in the channel, the frame stands a little over it.
        const P O(-Along.Y,Along.X);Line(At-Along*26,At+Along*26,17,0x79858c,.95,ESurf::Metal);Line(At-Along*23.4,At+Along*23.4,12.4,0x101417,1.1,ESurf::Metal);
        for(int I=-3;I<=3;++I)Line(At+Along*(I*6.6)-O*6,At+Along*(I*6.6)+O*6,2.9,0x66727a,1.3,ESurf::Metal);Line(At-Along*23,At+Along*23,1.8,0x66727a,1.32,ESurf::Metal);
    }

    // ---- the six shapes ----
    void Straight()
    {
        const bool Middle=Q.Middle;
        const TArray<double> X=Middle?TArray<double>{-250,-187.5,-125,-56,-26,0,26,56,125,187.5,250}:TArray<double>{-250,-187.5,-125,-62.5,0,62.5,125,187.5,250};
        Road_([&]{Grid(8,4,Low,Tar,[&](int I,int J,P& A,P& Uv){A=Uv=P(-250+I*62.5,(J-2)*62.);});});
        for(double S:{1.,-1.})
        {
            FEdges E;const int N=X.Num();for(int I=0;I<N;++I){const double W=S>0?X[I]:X[N-1-I];E.Add({P(W,S*Lane),P(0,S),W});}
            const bool Wide=Side(Q.Tile.Front,S>0?1:3);
            Kerbs(E,!Q.Works,Wide?3:2,[&](int I){return P(E[I].At.X,S*(Wide?Lot+20:Walk));},[&](int,P A){return P(A.X,FMath::Abs(A.Y)-Lane-KerbWide);},[&](P A){return FMath::Abs(A.Y)-Lane;});
            if(Wide&&!Q.Works)for(double Z:{-1.,1.})Cap(P(Z*250,S*Walk),P(Z*250,S*(Lot+20)),P(Z,0),Walk-Lane,Lot+20-Lane);
        }
        if(Q.Works)return;
        if(Middle)
        {
            for(int I=0;I<7;++I){const double Y=-Clear+(I+.5)*2*Clear/7.;Line(P(-29,Y),P(29,Y),16.5,White);}
            for(double S:{-1.,1.})Pads(P(0,S*Lane),P(0,S),P(1,0));
        }
        for(int Z=0;Z<2;++Z)
        {
            const double F=Z?-1.:1.;const bool Halt=Side(Q.Stop,Z?2:0);
            if(Halt)
            {
                Line(P(F*128,0),P(F*234,0),7.5,White);Line(P(F*241,F*7),P(F*241,F*Clear),11,White);
                if(Q.Rnd(Z+2)<.62)
                {
                    const int Head=(Z?2:0)+Turn;int Ways=0;
                    if(Q.Ahead[Z]>>(Head&3)&1)Ways|=1;if(Q.Ahead[Z]>>((Head+3)&3)&1)Ways|=2;if(Q.Ahead[Z]>>((Head+1)&3)&1)Ways|=4;
                    Arrow(P(F*(Middle?150.:120.),F*Lane*.5),P(F,0),Ways);
                }
            }
            for(int I=0;I<2;++I){if(Halt&&I)continue;const double A=F*(62.5+I*125.);Line(P(A-31,0),P(A+31,0),7.5,White);}
        }
        if(Q.Kind==Stop)
        {
            const int K=Kerbside(Q.Tile),Local=(K-Turn+4)&3;const double S=Local==1?1.:-1.;
            const double Near=S*(Clear-3),Far=S*24;for(double Y:{Near,Far})for(int I=0;I<6;++I)Line(P(-142+I*52.,Y),P(-142+I*52.+30,Y),5,Yellow);
            for(double E:{-146.,146.})Line(P(E,Near),P(E,Far),5,Yellow);
            Word(TEXT('公'),P(-S*34,S*Lane*.55),66,P(S,0),Yellow);Word(TEXT('交'),P(S*34,S*Lane*.55),66,P(S,0),Yellow);
        }
        else if(Q.Rnd(9)<.10&&!Middle&&!Q.Stop){const double S=Q.Rnd(10)<.5?-1.:1.;Word(TEXT('慢'),P(0,S*Lane*.52),86,P(S,0),White);}
        // Covers, drains and repairs, never on a line.
        if(Q.Rnd(11)<.42)Manhole(P(Q.Rnd(12)*250-125,(Q.Rnd(13)<.5?-1:1)*Lane*.5));
        if(Q.Rnd(14)<.36){const double S=Q.Rnd(15)<.5?-1.:1.;Drain(P(-156+312*(Q.Rnd(16)<.5),S*(Lane-9.4)),P(1,0));}
        const bool Mended=Q.Rnd(17)<.20&&!Middle&&Q.Kind!=Stop;if(Mended)Patch(P(Q.Rnd(18)*180-90,(Q.Rnd(19)<.5?-1:1)*(Lane*.50)),P(1,0),64+Q.Rnd(20)*56,48);
        if(!Mended&&!Middle&&Q.Kind!=Stop&&!Q.Stop&&Q.Rnd(25)<.10)Trench(Q.Rnd(26)*240-120,30);
        if(Q.Rnd(27)<.34){const double S=Q.Rnd(28)<.5?-1.:1.,Y=S*(20+Q.Rnd(29)*70),From=Q.Rnd(30)*160-200;Tarred(P(From,Y),P(From+130+Q.Rnd(31)*110,Y+(Q.Rnd(32)-.5)*36),5);}
        if(Q.Rnd(37)<.22){const double At0=Q.Rnd(38)*300-150;Tarred(P(At0,-Clear),P(At0+(Q.Rnd(39)-.5)*46,(Q.Rnd(50)<.5?.2:.98)*Clear),9);}
        if(Q.Rnd(51)<.24)Valve(P(Q.Rnd(52)*360-180,(Q.Rnd(53)<.5?-1:1)*(Clear-22)));
    }
    void Bend()
    {
        const P O(250,250);constexpr int N=10;auto Dir=[](double A){return P(FMath::Cos(A),FMath::Sin(A));};
        Road_([&]{Grid(N,4,Low,Tar,[&](int I,int J,P& A,P& Uv){const double T=PI*1.5-I*PI*.5/N,R=250+(J-2)*62.;A=O+Dir(T)*R;Uv=P(I*40.,R-250);});});
        {
            FEdges E;for(int I=0;I<=N;++I){const double T=PI+I*PI*.5/N;E.Add({O+Dir(T)*(250-Lane),-Dir(T),I*40.});}
            Kerbs(E,!Q.Works,3,[&](int I){return O-E[I].Out*2.;},[&](int,P A){return A;},[&](P A){return 250-Lane-(A-O).Size();},false);
            if(!Q.Works){Cap(P(250,Walk),P(250,250),P(1,0),Walk-Lane,Lot-Lane);Cap(P(Walk,250),P(250,250),P(0,1),Walk-Lane,Lot-Lane);}
        }
        for(int Half=0;Half<2;++Half)
        {
            // Outer side in two halves, because either neighbour may be a shop.
            FEdges E;for(int I=0;I<=N/2;++I){const double T=PI*1.5-(I+Half*N/2)*PI*.5/N;E.Add({O+Dir(T)*(250+Lane),Dir(T),(I+Half*N/2)*50.});}
            const int Local=Half?2:3;const bool Wide=Side(Q.Tile.Front,Local);
            Kerbs(E,!Q.Works,Wide?4:2,[&](int I)
            {
                const auto& X=E[I];if(!Wide)return X.At+X.Out*(Walk-Lane);
                return X.At+X.Out*((Lot+20+(Half?X.At.X:X.At.Y))/-(Half?X.Out.X:X.Out.Y));
            },[&](int I,P A){return P(E[I].U,(A-O).Size()-250-Lane-KerbWide);},[&](P A){return (A-O).Size()-250-Lane;});
            if(Wide&&!Q.Works)Cap(Half?P(-Walk,250):P(250,-Walk),Half?P(-Lot-20,250):P(250,-Lot-20),Half?P(0,1):P(1,0),Walk-Lane,Lot+20-Lane);
        }
        if(Q.Works)return;
        for(int I=0;I<3;++I){const double T0=PI+(I+.25)*PI/6,T1=T0+PI/12;Bow(O,250,T0,T1,7.5,White);}
        if(Q.Rnd(11)<.5)Manhole(O+Dir(PI*(1.12+.26*Q.Rnd(12)))*(250+(Q.Rnd(13)<.5?-1:1)*Lane*.5));
        if(Q.Rnd(14)<.5){const double T=PI*1.25;Drain(O+Dir(T)*(250-Lane+9.4),P(-FMath::Sin(T),FMath::Cos(T)));}
    }
    void Corner(int K)                            // the paved corner between arms K and K+1
    {
        const int Keep=Turn;Turn+=K;const bool Full=Q.Tile.Corner>>(Turn&3)&1;
        FEdges E;double U=0;
        auto Add=[&](P A,P O){if(E.Num())U+=(A-E.Last().At).Size();E.Add({A,O,U});};
        for(double Y:{250.,232.,204.,Lane+Fillet})Add(P(Lane,Y),P(1,0));
        for(int I=1;I<=9;++I){const V D=Rad(PI+I*PI/20.);Add(P(Lane+Fillet+D.X*Fillet,Lane+Fillet+D.Y*Fillet),P(-D.X,-D.Y));}
        for(double X:{Lane+Fillet,204.,232.,250.})Add(P(X,Lane),P(0,1));
        const int N=E.Num();const double In=Lane+KerbWide;
        Kerbs(E,!Q.Works,4,[&](int I){if(!Full)return I<=3||I>=N-4?E[I].At+E[I].Out*(Walk-Lane):P(Lane+Fillet,Lane+Fillet)+E[I].Out*(Walk-Lane-Fillet);const double S=double(I)/(N-1);return S<.5?P(FMath::Lerp(In,250.,S*2),250):P(250,FMath::Lerp(250.,In,S*2-1));},
            [&](int,P A){return P(A.X-In,A.Y-In);},[&](P A){const P F(Lane+Fillet,Lane+Fillet);return A.X<F.X&&A.Y<F.Y?Fillet-(A-F).Size():FMath::Min(A.X,A.Y)-Lane;},!Full);
        if(!Q.Works&&Full){Cap(P(250,Walk),P(250,250),P(1,0),Walk-Lane,Lot-Lane);Cap(P(Walk,250),P(250,250),P(0,1),Walk-Lane,Lot-Lane);}
        Turn=Keep;
    }
    void Joint(bool Tee)
    {
        // The asphalt is a plus, so the lawn can reach the corners.
        const int Skip=Tee?2:0;const double Y0=-124.;
        Road_([&]{Grid(8,8-Skip,Low,Tar,[&](int I,int J,P& A,P& Uv){A=P(-250+I*62.5,Tee&&!J?Y0:-250+(J+Skip)*62.5);Uv=FMath::Abs(A.X)>=FMath::Abs(A.Y)?A:P(A.Y,A.X);Lanes=FMath::Max(FMath::Abs(A.X),FMath::Abs(A.Y))>240?1:0;},
            [&](int I,int J){J+=Skip;const bool X0=I<2||I>5,X1=J<2||J>5;return X0&&X1&&(I==0||I==7||J==0||J==7);});});
        for(int K=0;K<(Tee?2:4);++K)Corner(K);
        if(Tee)
        {
            FEdges E;for(double X:{250.,232.,204.,172.,140.,70.,0.,-70.,-140.,-172.,-204.,-232.,-250.})E.Add({P(X,-Lane),P(0,-1),X});
            const bool Wide=Side(Q.Tile.Front,3);
            Kerbs(E,!Q.Works,Wide?3:2,[&](int I){return P(E[I].At.X,-(Wide?Lot+20:Walk));},[&](int,P A){return P(A.X,-A.Y-Lane-KerbWide);},[&](P A){return -A.Y-Lane;});
            if(Wide&&!Q.Works)for(double Z:{-1.,1.})Cap(P(Z*250,-Walk),P(Z*250,-Lot-20),P(Z,0),Walk-Lane,Lot+20-Lane);
        }
        if(Q.Works)return;
        for(int I=0;I<4;++I)if(Side(Q.Zebra,I))Zebra(I);
        if(Q.Rnd(11)<.6)Manhole(P(Q.Rnd(12)*120-60,Q.Rnd(13)*120-60));
        if(Q.Rnd(14)<.4)Patch(P(Q.Rnd(18)*80-40,Q.Rnd(19)*80-40),P(1,0),66,58);else if(Q.Rnd(27)<.6)Tarred(P(-150,Q.Rnd(28)*120-60),P(110,Q.Rnd(29)*120-60),5);
        if(Q.Rnd(51)<.4)Valve(P(Q.Rnd(52)*160-80,Q.Rnd(53)*160-80));
    }
    void End()
    {
        // The street runs out into a round end a little wider than itself, without a neck.
        constexpr double R0=170;const P O(BayX,0);const double XF=FMath::Sqrt(FMath::Square(Bay+R0)-FMath::Square(Lane+R0)),A0=FMath::Atan2(Lane+R0,XF),Fork=BayX+XF;constexpr int Ease=5,Round=36;
        FEdges E;double U=0;auto Add=[&](P A,P Out){if(E.Num())U+=(A-E.Last().At).Size();E.Add({A,Out,U});};
        for(double X:{250.,178.,110.,Fork})Add(P(X,-Lane),P(0,-1));
        for(int I=1;I<=Ease;++I){const double T=FMath::Lerp(PI*.5,PI-A0,double(I)/Ease);const V D=Rad(T);Add(P(Fork+D.X*R0,-(Lane+R0)+D.Y*R0),P(-D.X,-D.Y));}
        for(int I=1;I<=Round;++I){const double T=FMath::Lerp(-A0,A0-2*PI,double(I)/Round);const V D=Rad(T);Add(O+P(D.X,D.Y)*Bay,P(D.X,D.Y));}
        for(int I=1;I<=Ease;++I){const double T=FMath::Lerp(A0-PI,-PI*.5,double(I)/Ease);const V D=Rad(T);Add(P(Fork+D.X*R0,Lane+R0+D.Y*R0),P(-D.X,-D.Y));}
        for(double X:{110.,178.,250.})Add(P(X,Lane),P(0,1));
        const int N=E.Num(),Tip=4+Ease+Round/2-1;
        // Asphalt: rows across the bay, from its far end to the open side.
        Road_([&]{Grid(N-1-Tip,4,Low,Tar,[&](int I,int J,P& A,P& Uv){const auto& X=E[Tip+I];const P Q0=X.At+X.Out*6;A=P(Q0.X,Q0.Y*(J-2)*.5);Uv=A;Lanes=FMath::Clamp((A.X-40)/120,0.,1.);});});
        auto Round_=[&](P A){return A.X<Fork-20;};
        Kerbs(E,!Q.Works,3,[&](int I){return Beyond(E[I].At,E[I].Out);},[&](int I,P A){const double D=(A-E[I].At).Size()-KerbWide;return Round_(E[I].At)?P(E[I].U,D):P(A.X,D);},
            [&](P A){return A.X>Fork-20?FMath::Abs(A.Y)-Lane:(A-O).Size()-Bay;});
        for(double S:{-1.,1.})if(Side(Q.Tile.Front,S>0?1:3)&&!Q.Works)Cap(P(250,S*Walk),P(250,S*(Lot+20)),P(1,0),Walk-Lane,Lot+20-Lane);
        if(Q.Works)return;
        Line(P(156,0),P(218,0),7.5,White);
        if(Q.Rnd(14)<.7)Drain(O+P(-Bay+9.4,0),P(0,1));if(Q.Rnd(11)<.4)Manhole(P(-20+Q.Rnd(12)*90,Q.Rnd(13)<.5?-50:50));if(Q.Rnd(27)<.5)Tarred(P(-120,30-Q.Rnd(28)*60),P(120,40-Q.Rnd(29)*80),5);
    }
    void Plaza()
    {
        FEdges E;constexpr double H=Walk,R0=48;double U=0;
        for(int K=0;K<4;++K)for(int I=0;I<=4;++I)
        {
            const V D=Rad(K*PI*.5+I*PI/8);const P M=Spin(P(H-R0,H-R0),K);const P A=M+P(D.X,D.Y)*R0;
            if(E.Num())U+=(A-E.Last().At).Size();E.Add({A,P(-D.X,-D.Y),U});
        }
        const FEdge First=E[0];E.Add({First.At,First.Out,U+2*(H-R0)});
        Kerbs(E,true,4,[&](int I){return E[I].At*.02;},[&](int,P A){return A;},[&](P){return 0.;},false,true);
        // The kerb looks outwards here, so carry it down into the grass.
        B.Surf=ESurf::Stone;const int N=E.Num(),S=B.Pos.Num();for(int J=0;J<2;++J)for(int I=0;I<N;++I)Put(E[I].At,J?Low-3.:-14.,Shade(Granite,J?.85:.7),P(E[I].U,0),J?.9:.6,Out3(-E[I].Out));
        Weave(S,S+N,N);
    }
    void Links()                                  // short paths across the verge to the gates of homes and farms
    {
        for(int I=0;I<4;++I)
        {
            if(!Side(Q.Tile.Door,I)||Side(Q.Tile.Front,I)||Side(Q.Tile.Mask,I))continue;
            const P D=Pt(Cardinal[I]),O(-D.Y,D.X);double From=Walk;
            if(Q.Form.Kind==EForm::Bend)From=104;else if(Q.Form.Kind==EForm::End)From=I==2?-BayX+Bay+Walk-Lane-6:178;
            B.Surf=ESurf::Concrete;const int Base=B.Pos.Num();constexpr double Half=48;const C K=Shade(Slab,.98);
            const double To=Lot+16,Steps[]={From-6,FMath::Lerp(From,To,.5),To};
            for(double X:Steps){const double H=FMath::GetMappedRangeValueClamped(P(From,To),P(Low+Rise-.2,5.2),X);for(double E:{-Half,Half})Put(D*X+O*E,H,K,P(X,E+Half));}
            for(int J=0;J<2;++J){const int S=Base+J*2;B.TriangleIndex(S,S+2,S+3);B.TriangleIndex(S,S+3,S+1);}
            for(double E:{-1.,1.})
            {
                const int S=B.Pos.Num();for(double X:Steps){const double H=FMath::GetMappedRangeValueClamped(P(From,To),P(Low+Rise-.2,5.2),X);Put(D*X+O*E*Half,H,Shade(K,.9),P(X,0),1,Out3(O*E));Put(D*X+O*E*Half,-14,Shade(K,.7),P(X,0),.6,Out3(O*E));}
                for(int J=0;J<2;++J){const int F=S+J*2;if(E<0){B.TriangleIndex(F,F+1,F+3);B.TriangleIndex(F,F+3,F+2);}else {B.TriangleIndex(F,F+3,F+1);B.TriangleIndex(F,F+2,F+3);}}
            }
        }
    }
    template<typename F> void Road_(F&& Draw){B.Surf=Q.Works?ESurf::Soil:ESurf::Asphalt;const int From=B.Pos.Num();Draw();if(Q.Works)for(int I=From;I<B.Pos.Num();++I)B.Col[I]=[&]{FColor K=RGB(Shade(0x9b948a,.92+.16*Noise(I,Q.Cell.X,5))).ToFColor(false);K.A=B.Col[I].A;return K;}();}
    void Draw()
    {
        switch(Q.Form.Kind)
        {
        case EForm::Plaza:Plaza();break;
        case EForm::End:End();break;
        case EForm::Straight:Straight();break;
        case EForm::Bend:Bend();break;
        case EForm::Tee:Joint(true);break;
        default:Joint(false);break;
        }
        if(!Q.Works)Links();
    }
};

// ---------------------------------------------------------------- furniture

struct FFurnish
{
    const FPlan& Q;const FRelief& Land;TFunctionRef<void(EGear,const FTransform&)> Add;
    void Put(EGear G,P Local,P Out,double High,double Twist=0,double Size=1)const
    {
        const P W=Spin(Local,Q.Form.Turn),O=Spin(Out,Q.Form.Turn);
        Add(G,FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(O.Y,O.X))+Twist,0),Land.World(Pt(Q.Cell)+W/Unit,High),V(Size)));
    }
    bool Side(int Bits,int Local)const{return Bits>>((Local+Q.Form.Turn)&3)&1;}
    double Floor(int Local)const{return Side(Q.Tile.Front,Local)?Low+Rise-1.6:.5;}   // paved strip or grass verge
    void Run(TFunctionRef<bool(FIntPoint)> IsStreet)const
    {
        const auto Kind=Q.Form.Kind;
        if(Q.Works)
        {
            const double S=Q.Rnd(3)<.5?-1.:1.;
            if(Kind==EForm::Plaza){Put(EGear::Cone,P(-90,70),P(1,0),Low+Rise);Put(EGear::Cone,P(80,-90),P(1,0),Low+Rise);return;}
            Put(EGear::Roller,P(-30,S*48),P(1,0),Low,S>0?0:180);Put(EGear::Heap,P(96,-S*70),P(1,0),Low,Q.Rnd(4)*300);
            for(int I=0;I<4;++I)Put(EGear::Cone,P(-190+I*118,-S*(12+Q.Rnd(I+5)*14)),P(1,0),Low,I*40);
            Put(EGear::Barrier,P(212,S*52),P(1,0),Low);Put(EGear::Barrier,P(-212,-S*52),P(1,0),Low,180);
            return;
        }
        int Taken=-1;                              // local side used by a lamp or shelter
        if(Q.Kind==Stop||Q.Kind==Lamp)
        {
            const FPost Post=PostAt(Q.Tile,Q.Kind);const P W=Spin(Post.At,(4-Q.Form.Turn)&3);
            const bool Paved=Kind==EForm::Cross||Kind==EForm::Plaza||[&]{for(int I=0;I<4;++I)if((W|Pt(Cardinal[I]))>170)return Side(Q.Tile.Front,I);return false;}();
            const EGear G=Q.Kind==Lamp?(Kind==EForm::Plaza?EGear::Twin:EGear::Lamp):Kind==EForm::Cross||Kind==EForm::End||Kind==EForm::Bend?EGear::Pole:EGear::Shelter;
            Add(G,FTransform(FRotator(0,Post.Yaw,0),Land.World(Pt(Q.Cell)+Post.At/Unit,Paved||Kind==EForm::End?Low+Rise-1.2:.5)));
            for(int I=0;I<4;++I)if((W|Pt(Cardinal[I]))>170)Taken=I;
        }
        switch(Kind)
        {
        case EForm::Straight:for(int Local:{1,3})
        {
            if(Local==Taken||Side(Q.Tile.Door,Local))continue;
            const double S=Local==1?1.:-1.,Dice=Q.Rnd(Local+30),H=Floor(Local);const P O(0,S);
            if(Dice<.09){Put(EGear::Seat,P(-26,S*Strip),O,H);Put(EGear::Bins,P(72,S*Strip),O,H);}
            else if(Dice<.12)Put(EGear::Bikes,P(0,S*(Strip+4)),O,H);
            else if(Dice<.155)Put(EGear::Rack,P(0,S*Strip),O,H);
            else if(Dice<.195)Put(EGear::Cabinet,P(30,S*(Strip+12)),O,H);
            else if(Dice<.23)Put(EGear::Hydrant,P(-40,S*(Strip-10)),O,H);
            else if(Dice<.255)Put(EGear::PostBox,P(20,S*(Strip+6)),O,H);
        }
            for(int Local:{1,3})if(!Side(Q.Tile.Front,Local))for(int I=0;I<5;++I){const double S=Local==1?1.:-1.,X=-206+I*103+(Q.Rnd(60+I+Local*7)-.5)*70;if(Side(Q.Tile.Door,Local)&&FMath::Abs(X)<74)continue;Put(EGear::Tuft,P(X,S*(Walk+5+Q.Rnd(75+I+Local*7)*7)),P(0,S),.2,Q.Rnd(90+I+Local*7)*360,.7+.6*Q.Rnd(105+I+Local*7));}
            if(Q.Middle)for(double S:{-1.,1.})for(double E:{-1.,1.})Put(EGear::Bollard,P(E*47,S*(Lane+22)),P(0,S),Low+Rise-1);
            break;
        case EForm::Tee:case EForm::Cross:
            for(int K=0;K<(Kind==EForm::Tee?2:4);++K)
            {
                const P Heart=Spin(P(1,1),K).GetSafeNormal();
                const FIntPoint Arm=Cardinal[(K+Q.Form.Turn)&3]+Cardinal[(K+1+Q.Form.Turn)&3];
                // Four street tiles around one corner make a little roundabout with a planted island.
                if(IsStreet(Q.Cell+Arm)){if(Arm.X>0&&Arm.Y>0)Put(EGear::Bed,Spin(P(250,250),K),Heart,Low+Rise-1);continue;}
                if(Q.Rnd(K+40)<.55)for(int I=-1;I<=1;++I){const V D=Rad(PI*1.25+I*.52);Put(EGear::Bollard,Spin(P(Lane+Fillet+D.X*34,Lane+Fillet+D.Y*34),K),Heart,Low+Rise-.6);}
                if(Q.Rnd(K+44)<.34)Put(Q.Rnd(K+48)<.55?EGear::Crossing:EGear::Finger,Spin(P(216,216),K),Heart,Low+Rise-1.6,K%2?45:-45);
            }
            break;
        case EForm::Bend:
        {
            const FIntPoint Arm=Cardinal[Q.Form.Turn&3]+Cardinal[(1+Q.Form.Turn)&3];
            if(IsStreet(Q.Cell+Arm)&&Arm.X>0&&Arm.Y>0)Put(EGear::Bed,P(250,250),P(1,1).GetSafeNormal(),Low+Rise-1);
            if(Taken<0&&Q.Kind==Road&&Q.Rnd(33)<.3)Put(EGear::Seat,P(250,250)-P(1,1).GetSafeNormal()*(250+Walk+26),P(-1,-1).GetSafeNormal(),.5);
            break;
        }
        case EForm::End:
            if(Q.Kind!=Lamp&&!Side(Q.Tile.Door|Q.Tile.Front,2))Put(EGear::Trough,P(BayX-Bay-44,0),P(-1,0),Low+Rise-1);
            if(Q.Rnd(35)<.22)Put(EGear::Bikes,P(180,(Q.Rnd(36)<.5?-1:1)*(Strip+4)),P(0,Q.Rnd(36)<.5?-1:1),.5);
            break;
        default:if(Q.Kind==Road){Put(EGear::Bed,P(118,118),P(1,1),Low+Rise-1,0,.72);Put(EGear::Seat,P(-150,30),P(-1,0),Low+Rise-1);}break;
        }
    }
};

static void PlanTown(TFunctionRef<const FTIPlace*(FIntPoint)> At,TArray<FPlan>& Layout,TArrayView<const FTIPlace> Places)
{
    Layout.Reset();Layout.SetNum(FMap::Size);
    for(const auto& B:Places)if(IsRoad(B.Kind)&&FMap::Inside(B.Cell))
    {
        auto& Q=Layout[FMap::Id(B.Cell)];Q.Any=true;Q.Cell=B.Cell;Q.Kind=B.Kind;Q.Level=B.Level;Q.Works=B.Hours>0&&!B.Upgrade;Q.Tile=Look(At,B.Cell);Q.Form=FormOf(Q.Tile.Mask);
    }
    auto Get=[&](FIntPoint T)->const FPlan*{return FMap::Inside(T)&&Layout[FMap::Id(T)].Any?&Layout[FMap::Id(T)]:nullptr;};
    for(auto& Q:Layout)if(Q.Any&&!Q.Works&&Junction(Q.Tile.Mask))for(int I=0;I<4;++I)
    {
        const auto* N=Q.Tile.Mask>>I&1?Get(Q.Cell+Cardinal[I]):nullptr;
        // Two junctions side by side share one crossing, and nobody needs one at a turning bay.
        // Four street tiles around an island: its short ring needs no crossings of its own.
        const FIntPoint Aside=Cardinal[(I+1)&3],To=Q.Cell+Cardinal[I];bool Ring=false;for(int S:{-1,1})Ring|=Get(Q.Cell+Aside*S)&&Get(To+Aside*S);
        if(N&&!Ring&&N->Form.Kind!=EForm::End&&(!Junction(N->Tile.Mask)||FMap::Id(Q.Cell)<FMap::Id(N->Cell)))Q.Zebra|=1<<I;
    }
    for(auto& Q:Layout)if(Q.Any&&!Q.Works&&Q.Form.Kind==EForm::Straight)
    {
        for(int I=0;I<4;++I)if(Q.Tile.Mask>>I&1)if(const auto* N=Get(Q.Cell+Cardinal[I]);N&&N->Zebra>>((I+2)&3)&1){Q.Stop|=1<<I;Q.Ahead[((I-Q.Form.Turn+4)&3)/2]=N->Tile.Mask&~(1<<((I+2)&3));}
        const int Along=Q.Form.Turn?Q.Cell.Y:Q.Cell.X,Doors=Q.Tile.Door&Q.Tile.Front;
        Q.Middle=Doors&&!Q.Stop&&Q.Kind==Road&&((Along&1)==0||FMath::CountBits64(uint64(Doors))>1);
    }
}

void Single(Batch& M,const FTIPlace& Place,int Island,int Mask)
{
    FPlan Q;Q.Any=true;Q.Cell=Place.Cell;Q.Kind=Place.Kind;Q.Level=Place.Level;Q.Works=Place.Hours>0&&!Place.Upgrade;
    Q.Tile.Mask=Place.Kind==Road&&Mask?Mask&15:5;if(Place.Kind==Stop)Q.Tile.Front=2;
    Q.Form=FormOf(Q.Tile.Mask);if(Junction(Q.Tile.Mask))Q.Zebra=Q.Tile.Mask;
    const FTransform Old=M.Frame;const ESurf Skin=M.Surf;const double Wind=M.Sway;TArray<P> Way;const FRelief& Land=Relief(Island);
    M.Frame=FTransform::Identity;M.Sway=0;
    const int From=M.Pos.Num();FPen Pen(M,Way,Land,Q);Pen.Draw();for(int I=From;I<M.UV.Num();++I)M.UV[I].Y=0;
    auto Stand=[&](EGear G,const FTransform& At){M.Frame=At;Model(M,G);M.Frame=FTransform::Identity;};
    FFurnish{Q,Land,Stand}.Run([](FIntPoint){return false;});
    M.Frame=Old;M.Surf=Skin;M.Sway=Wind;
}
}

// ---------------------------------------------------------------- the town

using namespace Tide;
using namespace Tide::Clay;

UIslandStreets* UIslandStreets::Start(ACoastalScene& Scene)
{
    auto* S=NewObject<UIslandStreets>(&Scene);
    auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Street.M_Street"));
    if(!M)UE_LOG(LogTideIsland,Error,TEXT("Missing material M_Street"));
    S->Paint=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),S);
    S->Districts.SetNum(64);
    if(auto* Beam=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Beam.M_Beam")))
    {
        // A faint cone under every lamp, three upright blades so it reads from any side, and a halo around the head.
        S->Haze=UMaterialInstanceDynamic::Create(Beam,S);S->Haze->SetScalarParameterValue(TEXT("Amount"),0.f);
        Batch Cone;Cone.RawUV=true;Cone.Set(V::ZeroVector);constexpr C Dim=0x8a7452,Bright=0xffd9a0;
        for(int I=0;I<3;++I)
        {
            const V D=Rad(I*PI/3.);const int A=Cone.Vertex(-D*12.,V::UpVector,Dim,{0,-1});
            Cone.Vertex(D*12.,V::UpVector,Dim,{0,1});Cone.Vertex(D*168.-V(0,0,318),V::UpVector,Dim,{.94,1});Cone.Vertex(-D*168.-V(0,0,318),V::UpVector,Dim,{.94,-1});
            Cone.TriangleIndex(A,A+1,A+2);Cone.TriangleIndex(A,A+2,A+3);
        }
        const int Mid=Cone.Vertex(V(0,0,16),V::UpVector,Bright,{.03,0});
        for(int I=0;I<20;++I)Cone.Vertex(Rad(I*PI/10.,96,16),V::UpVector,Bright,{1,0});for(int I=0;I<20;++I)Cone.TriangleIndex(Mid,Mid+1+I,Mid+1+(I+1)%20);
        auto* Part=NewObject<UInstancedStaticMeshComponent>(&Scene);
        Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene.GetRootComponent());Part->SetStaticMesh(MakeStaticMesh(S,Cone,S->Haze));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);Part->SetCastShadow(false);
        Part->RegisterComponent();Part->SetVisibility(false);S->Cones=Part;
    }
    return S;
}
const Roads::FTile* UIslandStreets::TileAt(FIntPoint T)const{return FMap::Inside(T)&&Streets.IsValidIndex(FMap::Id(T))&&Streets[FMap::Id(T)]?&Tiles[FMap::Id(T)]:nullptr;}
P UIslandStreets::OnFoot(P Where,P Heading,int Salt,bool Queue)const
{
    using namespace Roads;
    const FIntPoint T=Cell(Where);const FTile* Tile=TileAt(T);if(!Tile)return Where;
    const FForm F=FormOf(Tile->Mask);if(F.Kind==EForm::Plaza)return Where;
    const P Q=(Where-Pt(T))*Unit;
    if(Queue)
    {
        // Rows of a queue stand 100 apart in the simulation. On the pavement they close up and stagger.
        const P O=Heading.GetSafeNormal(),Along(-O.Y,O.X);const double Row=(150.-(O|Q))/100.;
        return Pt(T)+(O*(228.-Row*40.)+Along*((Along|Q)*.72+(FMath::RoundToInt(Row)&1?34.:0.)))/Unit;
    }
    if(F.Kind==EForm::Bend)
    {
        const P C0=Spin(P(Lot,Lot),F.Turn),D=(Q-C0).GetSafeNormal();const double R=(Q-C0).Size();
        return Pt(T)+(C0+D*(R>Lot?Lot+Stroll:Lot-Stroll+20))/Unit;
    }
    const bool AlongX=F.Kind==EForm::Straight||F.Kind==EForm::End||Heading.IsNearlyZero()?(F.Turn&1)==0:FMath::Abs(Heading.X)>=FMath::Abs(Heading.Y);
    const double Track=AlongX?Q.X:Q.Y,Off=AlongX?Q.Y:Q.X;
    const double S=FMath::Abs(Off)>8.?FMath::Sign(Off):Salt&1?1.:-1.,Loose=FMath::Min(1.,FMath::Abs(Off)/150.)*22.-8.;
    // Next to a side street the way leads over its crossing, which lies a little further out.
    const int Local=AlongX?(S>0?1:3):(S>0?0:2);double Aside=Stroll;
    if(Junction(Tile->Mask)&&Tile->Mask>>Local&1)Aside=FMath::Lerp(204.,Stroll,FMath::SmoothStep(130.,236.,FMath::Abs(Track)));
    const double W=S*(Aside+Loose);return Pt(T)+(AlongX?P(Track,W):P(W,Track))/Unit;
}
void UIslandStreets::Glow(float Night)
{
    if(FMath::Abs(Night-Shining)<.004f)return;
    Shining=Night;Paint->SetScalarParameterValue(TEXT("Lamps"),Night);
    if(!Cones)return;
    Cones->SetVisibility(Night>.02f);Haze->SetScalarParameterValue(TEXT("Amount"),Night*.55f);
}
void UIslandStreets::Clear()
{
    for(auto& D:Districts){D.Key=0;D.Things.Reset();}
    for(auto& G:Ground)if(G)G->ClearAllMeshSections();
    for(auto& G:Gear)if(G.Value)G.Value->ClearInstances();
    if(Cones)Cones->ClearInstances();
}
void UIslandStreets::Refresh(const FSim& Sim)
{
    const Cost::FScope Watch(Cost::StreetWork);
    using namespace Roads;
    const auto& L=Sim.Here();auto* Scene=CastChecked<ACoastalScene>(GetOuter());
    if(Sim.S.Local!=Island||Sim.S.Season()!=Season){Clear();Island=Sim.S.Local;Season=Sim.S.Season();Paint->SetScalarParameterValue(TEXT("Snow"),SnowLies(Season)?1.f:0.f);}
    TArray<int16> Index;Index.Init(-1,FMap::Size);for(int I=0;I<L.Places.Num();++I)ForCells(L.Places[I],[&](FIntPoint Q){if(FMap::Inside(Q))Index[FMap::Id(Q)]=int16(I);});
    auto At=[&](FIntPoint T)->const FTIPlace*{if(!FMap::Inside(T))return nullptr;const int I=Index[FMap::Id(T)];return I<0?nullptr:&L.Places[I];};
    TArray<FPlan> Layout;PlanTown(At,Layout,L.Places);
    auto IsStreet=[&](FIntPoint T){return FMap::Inside(T)&&Layout[FMap::Id(T)].Any;};
    Tiles.SetNum(FMap::Size);Streets.SetNum(FMap::Size);for(int I=0;I<FMap::Size;++I){Tiles[I]=Layout[I].Tile;Streets[I]=Layout[I].Any;}
    const FRelief& Land=Relief(Island);
    TArray<FBulb> Bulbs;
    for(const auto& B:L.Places)if((B.Kind==Lamp||B.Kind==Stop)&&B.Ready())
    {
        const auto& Q=Layout[FMap::Id(B.Cell)];const FPost Post=PostAt(Q.Tile,B.Kind);const P Foot=Pt(B.Cell)*Unit+Post.At;const V Ahead=FRotator(0,Post.Yaw,0).RotateVector(V(-128,0,0));
        if(B.Kind==Stop)Bulbs.Add({Foot+P(Ahead.X,Ahead.Y)*.3,290,.8});
        else {Bulbs.Add({Foot+P(Ahead.X,Ahead.Y),460,1});if(Q.Form.Kind==EForm::Plaza)Bulbs.Add({Foot-P(Ahead.X,Ahead.Y),460,1});}
    }
    struct FJob {int District;Batch Mesh;TArray<P> Way,Lit;TArray<FThing> Things;TArray<FBulb> Bulbs;};
    TArray<FJob> Work;
    for(int D=0;D<64;++D)
    {
        uint32 Key=uint32(Season+1);bool Any=false;
        for(int X=0;X<8;++X)for(int Y=0;Y<8;++Y)
        {
            const FIntPoint T(D/8*8+X-32,D%8*8+Y-32);const auto& Q=Layout[FMap::Id(T)];if(!Q.Any)continue;
            Any=true;Key=HashCombine(HashCombine(Key,uint32(X*8+Y)),Q.Key());for(int I=0;I<4;++I)Key=HashCombine(Key,uint32(IsStreet(T+Cardinal[I]+Cardinal[(I+1)&3])));
        }
        TArray<FBulb> Near;const FBox2D Area(P(D/8*8-32.5,D%8*8-32.5)*Unit,P(D/8*8-24.5,D%8*8-24.5)*Unit);
        for(const auto& X:Bulbs)if(Any&&Area.ExpandBy(X.Reach).IsInside(X.At)){Near.Add(X);Key=HashCombine(HashCombine(Key,uint32(FMath::RoundToInt(X.At.X)+90000)),uint32(FMath::RoundToInt(X.At.Y)+90000));}
        if(!Any)Key=0;
        if(Districts[D].Key==Key)continue;
        Districts[D].Key=Key;auto& Job=Work.AddDefaulted_GetRef();Job.District=D;Job.Bulbs=MoveTemp(Near);
    }
    if(Work.IsEmpty())return;
    ParallelFor(Work.Num(),[&](int J)
    {
        auto& Job=Work[J];const int D=Job.District;Job.Mesh.Reserve(16000);Job.Mesh.SeasonId=Season;
        auto Stand=[&](EGear G,const FTransform& Where){Job.Things.Add({G,Where});};
        for(int X=0;X<8;++X)for(int Y=0;Y<8;++Y)
        {
            const auto& Q=Layout[FMap::Id(FIntPoint(D/8*8+X-32,D%8*8+Y-32))];if(!Q.Any)continue;
            FPen(Job.Mesh,Job.Way,Land,Q).Draw();
            FFurnish{Q,Land,Stand}.Run(IsStreet);
        }
        // Lamplight on the street itself. The lighting code adds the same pool on lawns and walls.
        Job.Lit.Init(P::ZeroVector,Job.Mesh.Pos.Num());
        for(int I=0;I<Job.Lit.Num();++I)for(const auto& X:Job.Bulbs)Job.Lit[I].X+=X.Power*FMath::Square(1.-FMath::Min(1.,P::DistSquared(P(Job.Mesh.Pos[I].X,Job.Mesh.Pos[I].Y),X.At)/FMath::Square(X.Reach)));
    });
    if(Ground.Num()<64)Ground.SetNum(64);
    const TArray<FVector2D> None;
    for(auto& Job:Work)
    {
        auto& Layer=Ground[Job.District];Districts[Job.District].Things=MoveTemp(Job.Things);
        if(Job.Mesh.Pos.IsEmpty()){if(Layer)Layer->ClearAllMeshSections();continue;}
        if(!Layer){Layer=Scene->MakeLayer();Layer->SetCastShadow(false);}
        Layer->CreateMeshSection(0,Job.Mesh.Pos,Job.Mesh.Ind,Job.Mesh.Nrm,Job.Mesh.UV,Job.Way,Job.Lit,None,Job.Mesh.Col,Job.Mesh.Tangents,false);
        Layer->SetMaterial(0,Paint);
    }
    TArray<TArray<FTransform>> Rows;Rows.SetNum(int(EGear::Count));
    for(const auto& D:Districts)for(const auto& T:D.Things)Rows[int(T.Gear)].Add(T.At);
    for(int G=0;G<Rows.Num();++G)
    {
        auto* Part=Gear.FindRef(G).Get();
        if(!Part)
        {
            if(Rows[G].IsEmpty())continue;
            auto& Shape=Models.FindOrAdd(G);
            if(!Shape){Batch M;M.SeasonId=0;Model(M,EGear(G));M.Occlude(.7,-2.);Shape=MakeStaticMesh(this,M,Scene->Base);}
            Part=NewObject<UInstancedStaticMeshComponent>(Scene);
            Part->SetMobility(EComponentMobility::Movable);Part->SetupAttachment(Scene->GetRootComponent());Part->SetStaticMesh(Shape);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
            Part->RegisterComponent();Gear.Add(G,Part);
        }
        Part->ClearInstances();if(Rows[G].Num())Part->AddInstances(Rows[G],false,true);
    }
    if(Cones){Cones->ClearInstances();TArray<FTransform> Under;for(const auto& X:Rows[int(EGear::Lamp)])Under.Add(FTransform(X.GetRotation(),X.TransformPosition(V(-130,0,326))));
        for(const auto& X:Rows[int(EGear::Twin)])for(double E:{-130.,130.})Under.Add(FTransform(X.GetRotation(),X.TransformPosition(V(E,0,326))));if(Under.Num())Cones->AddInstances(Under,false,true);}
    // Lamps and shelters tell the lighting where they shine, the way buildings do.
    for(const auto& B:L.Places)if(B.Kind==Lamp||B.Kind==Stop)
    {
        const FPost Post=PostAt(Layout[FMap::Id(B.Cell)].Tile,B.Kind);const auto Form=Layout[FMap::Id(B.Cell)].Form.Kind;
        Batch Frame;Frame.Set(WorldAt(Island,Pt(B.Cell),2),B.Turn*90.);Kit::FSite Site(Frame,B,Island,B.Kind);
        Frame.Set(Land.World(Pt(B.Cell)+Post.At/Unit,8),Post.Yaw);
        if(B.Kind==Lamp){Site.Lamp(V(-128,0,318),0xffd69a,1.4);if(Form==EForm::Plaza)Site.Lamp(V(128,0,318),0xffd69a,1.2);}
        else Site.Lamp(V(-30,0,190),0xeaf6ff,.95);
        Kit::KeepLife(Site);
    }
}
