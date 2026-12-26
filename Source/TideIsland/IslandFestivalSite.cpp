#include "IslandFestivalSite.h"
#include "IslandCaptain.h"
#include "IslandCommunityArt.h"
#include "IslandErrand.h"
#include "IslandFestival.h"
#include "IslandFlora.h"
#include "IslandRoads.h"
#include "IslandSim.h"
#include "IslandStorm.h"
#include "TideIsland.h"
#include "EngineUtils.h"

namespace Tide::Fest
{
namespace Port=Clay::Harbour;
FWhen When(int Day,int Minute)
{
    FWhen Out;auto Fill=[&](int Festival,int Phase){const auto& F=Festivals[Festival];Out.Festival=Festival;Out.Phase=Phase;Out.Days=F.Until-F.From+1;Out.Nth=FMath::Clamp((Day-1)%(SeasonDays*4)+2-F.From,1,Out.Days);};
    if(const int Now=FestivalOn(Day);Now!=NoFestival){Fill(Now,Open);return Out;}
    if(const int Next=FestivalOn(Day+1);Next!=NoFestival&&Minute>=SetUpFrom){Fill(Next,SetUp);Out.Nth=0;return Out;}
    if(const int Gone=Day>1?FestivalOn(Day-1):NoFestival;Gone!=NoFestival&&Minute<OverUntil){Fill(Gone,Over);Out.Nth=Out.Days+1;}
    return Out;
}

// ---------------------------------------------------------------- what is in the way
struct FSurvey
{
    const FSim* Of=nullptr;int Revision=-1,Day=-1,Things=-1;uint32 Key=0;
    TArray<FVector2D> Lots,Streets,Knots,Crowns;TArray<double> Thick;FVector2D Town=FVector2D(2,1);TArray<FVector2D> Trod;Port::FLayout Plan;TArray<uint8> Grid;   // Grid: 1 lot, 2 street, 3 tree or rock, 4 sand or sea, 5 worn path
    TMap<int,FSea> Seas;TMap<int,FLawn> Lawns;TMap<int,TArray<FVector2D>> Places;
    TArray<FVector2D> Race;bool Raced=false;                        // the course of the island run
};
static FSurvey Known;int Surveys=0;
// Sure: look at every lot again instead of trusting the revision. The simulation asks that way, so that nothing in it hangs on what somebody else looked at before.
static const FSurvey& Look(const FSim& G,bool Sure=false)
{
    auto& W=Known;const auto& S=G.S;const auto& L=S.Lands[0];const int Things=L.Places.Num()*4096+L.Nodes.Num();
    if(!Sure&&W.Of==&G&&W.Revision==G.Revision&&W.Day==S.Day&&W.Things==Things)return W;
    uint32 Key=uint32(1+int(S.Local==0));      // never S.Seed: that is the state of the dice and changes with every roll
    for(const auto& B:L.Places)Key=HashCombine(Key,uint32((FMap::Id(B.Cell)*256+B.Kind*2+int(B.Hours>0&&!B.Upgrade))*4+B.Turn));Key=HashCombine(Key,LandStamp(0));
    for(const auto& N:L.Nodes)if(N.Kind!=Litter)Key=HashCombine(Key,uint32(FMap::Id(N.Cell)*32+N.Kind*2+int(N.RestUntil>S.Day)));
    W.Of=&G;W.Revision=G.Revision;W.Day=S.Day;W.Things=Things;if(W.Key==Key)return W;
    ++Surveys;W.Key=Key;W.Seas.Reset();W.Lawns.Reset();W.Places.Reset();W.Raced=false;W.Lots.Reset();W.Streets.Reset();W.Knots.Reset();W.Thick.Reset();W.Trod.Reset();W.Crowns.Reset();W.Grid.Init(0,FMap::Size);
    for(int I=0;I<FMap::Size;++I)if(!FMap::Inside(FMap::Coords(I))||Coast(0,Pt(FMap::Coords(I)))<1.9)W.Grid[I]=4;
    for(const auto& B:L.Places)ForCells(B,[&](FIntPoint Q){(IsRoad(B.Kind)?W.Streets:W.Lots).Add(Pt(Q));if(FMap::Inside(Q))W.Grid[FMap::Id(Q)]=IsRoad(B.Kind)?2:1;});
    for(const auto& B:Clay::Landmarks(G,0)){W.Lots.Add(Pt(B.Cell));if(FMap::Inside(B.Cell))W.Grid[FMap::Id(B.Cell)]=1;}
    if(W.Streets.Num()){W.Town=FVector2D::ZeroVector;for(const auto& B:W.Streets)W.Town+=B/W.Streets.Num();}
    for(const auto& N:L.Nodes)if(N.Kind!=Litter)
    {
        W.Knots.Add(Pt(N.Cell));W.Thick.Add(N.Kind==Wildflower?.08:N.Kind==Tree?.16:N.Kind==Boulder?.24:.18);if(N.Kind!=Wildflower&&FMap::Inside(N.Cell)&&!W.Grid[FMap::Id(N.Cell)])W.Grid[FMap::Id(N.Cell)]=3;
    }
    TArray<Clay::Roads::FTread> Dabs;Clay::Roads::Treads(L,[&](FIntPoint Q){return L.At(Q);},Dabs);
    for(const auto& D:Dabs){W.Trod.Add(Pt(D.Cell)+D.At/Unit);const int Id=FMap::Id(Cell(W.Trod.Last()));if(FMap::Inside(Cell(W.Trod.Last()))&&!W.Grid[Id])W.Grid[Id]=5;}
    if(S.Local==0)Flora::Crowns(G,W.Crowns);W.Plan=Port::Layout(L,0);return W;
}
uint32 Around(const FSim& G,FVector2D Q,double R)
{
    const auto& W=Look(G);uint32 Key=1;for(const auto* Row:{&W.Lots,&W.Streets,&W.Knots})for(const FVector2D& B:*Row)if(FMath::Abs(B.X-Q.X)<R&&FMath::Abs(B.Y-Q.Y)<R)Key=HashCombine(Key,uint32(FMap::Id(Cell(B))));
    return Key;
}
bool Clear(const FSim& G,FVector2D Q,double R,bool Paths)
{
    const auto& W=Look(G);
    for(const auto* Row:{&W.Lots,&W.Streets})for(const FVector2D& B:*Row)if(FMath::Abs(Q.X-B.X)<.5+R&&FMath::Abs(Q.Y-B.Y)<.5+R)return false;
    for(int I=0;I<W.Knots.Num();++I)if(FVector2D::DistSquared(Q,W.Knots[I])<FMath::Square(W.Thick[I]+R))return false;
    if(Paths)for(const FVector2D& B:W.Trod)if(FVector2D::DistSquared(Q,B)<FMath::Square(.12+R))return false;
    return true;
}

// ---------------------------------------------------------------- the beach
static double Rate(const FSim& G,const FSurvey& W,int Festival,FVector2D Near,const Port::FShore& S)
{
    const auto& L=G.S.Lands[0];for(double X:{0.,-1100.,-2000.})for(double Y:{-650.,0.,650.})if(Port::Occupied(W.Plan,S.Tile(X,Y)))return -1e9;
    double Score=0;const FTransform Frame=S.Frame();
    auto Block=[&](FVector2D Tile,double Radius,double Weight)
    {
        const FVector Q=Frame.InverseTransformPosition(FVector(Tile.X*Unit,Tile.Y*Unit,0));if(Q.X<-300||Q.X>2250)return;
        Score-=Weight*FMath::Clamp((760+Radius-FMath::Abs(Q.Y))/700,0.,1.2);
    };
    for(const auto& B:L.Places)if(!IsRoad(B.Kind))ForCells(B,[&](FIntPoint T){Block(Pt(T),250,OpenTile(B.Kind)?.8:3.);});   // an airport takes thirty cells of the beach
    for(const auto& Tree:W.Crowns)Block(Tree,170,1.5);
    for(int I=0;I<W.Knots.Num();++I)if(W.Thick[I]>.1){const FVector Q=Frame.InverseTransformPosition(FVector(W.Knots[I].X*Unit,W.Knots[I].Y*Unit,0));if(Q.X>0&&Q.X<1050&&FMath::Abs(Q.Y)<620)Score-=.9;}   // fishing signs, rock pools
    const double View=S.Yaw+180,Bend=FMath::Abs(FMath::FindDeltaAngleDegrees(Port::Shore(0,Near,1.4).Yaw,Port::Shore(0,Near,-1.4).Yaw));Score-=Bend/28.;
    const FVector2D Quay=W.Plan.Quay.At-S.At;const double Letters=FMath::Abs(FMath::FindDeltaAngleDegrees(View,FMath::RadiansToDegrees(FMath::Atan2(Quay.Y,Quay.X))));if(Quay.Size()<26)Score-=2.4*FMath::Clamp((46-Letters)/30,0.,1.);
    if(Festival==NewYear)return Score+2.6*FMath::Clamp(1.4-FMath::Abs(FMath::FindDeltaAngleDegrees(View,141.))/18.,0.,1.)-.015*FVector2D::Distance(S.At,FVector2D(2,1));
    if(Festival==CanoeRace)
    {
        // Six canoes side by side on the sand, the sea towards the usual camera, or at least beside it, and no harbour next door.
        for(double Y=-1100;Y<=1100;Y+=275)for(double X:{120.,430.})if(!Clear(G,S.Tile(X,Y),.24))Score-=.55;
        for(const auto& Dock:{W.Plan.Quay.At,W.Plan.Berth.At})Score-=3.*FMath::Clamp((13-FVector2D::Distance(S.At,Dock))/6,0.,1.);
        for(const auto& B:L.Places)if(B.Kind==Beach&&B.Ready()){Score+=1.2*FMath::Clamp(1.4-FVector2D::Distance(S.At,Pt(B.Cell))/7.,0.,1.);break;}
        return Score+2.6*(1.-FMath::SmoothStep(50.,125.,FMath::Abs(FMath::FindDeltaAngleDegrees(View,206.))))-.12*FVector2D::Distance(S.At,W.Town);
    }
    // The usual camera looks along 26 degrees. From there a stage is seen from the front or from the side, never from behind. And people should still walk there.
    Score+=3.6*(1.-FMath::SmoothStep(76.,120.,FMath::Abs(FMath::FindDeltaAngleDegrees(View,26.))))-.24*FVector2D::Distance(S.At,W.Town);
    if(Festival==SurfCup)for(int Kind:{SurfShop,Beach})for(const auto& B:L.Places)if(B.Kind==Kind&&B.Ready()){Score+=1.8*FMath::Clamp(1.4-FVector2D::Distance(S.At,Pt(B.Cell))/7.,0.,1.);break;}   // where people go for the water anyway
    return Score;
}
const FSea& Waterside(const FSim& G,int Festival)
{
    auto& W=const_cast<FSurvey&>(Look(G));if(const auto* Found=W.Seas.Find(Festival))return *Found;
    FSea Out;double Best=-1e10;
    for(int I=0;I<90;++I){const double A=I*4*PI/180;const FVector2D Near(8+15*FMath::Cos(A),18*FMath::Sin(A));const auto S=Port::Shore(0,Near);const double Score=Rate(G,W,Festival,Near,S);if(Score>Best){Best=Score;Out.Shore=S;}}
    return W.Seas.Add(Festival,Out);
}

// ---------------------------------------------------------------- the lawn
const FLawn& Lawn(const FSim& G,int Festival)
{
    auto& W=const_cast<FSurvey&>(Look(G));if(const auto* Found=W.Lawns.Find(Festival))return *Found;
    const FVector2D Home=Pt(FestivalGround(G));FLawn Out;double Best=-1e9;
    auto At=[&](int X,int Y){const FIntPoint T(X,Y);return FMap::Inside(T)?W.Grid[FMap::Id(T)]:uint8(4);};
    static constexpr int Shapes[][2]={{4,3},{3,3},{3,2},{2,2},{2,1},{1,1}};              // wide, deep
    for(const auto& Shape:Shapes)for(int Turn:{0,3,1})
    {
        // Turn 0 opens to -X, towards the usual camera. 1 opens to -Y, 3 to +Y.
        const int NX=Turn?Shape[0]:Shape[1],NY=Turn?Shape[1]:Shape[0];
        for(int X=int(Home.X)-16;X<=int(Home.X)+16;++X)for(int Y=int(Home.Y)-16;Y<=int(Home.Y)+16;++Y)
        {
            bool Room=true;for(int I=0;I<NX&&Room;++I)for(int J=0;J<NY&&Room;++J)Room=At(X+I,Y+J)==0;if(!Room)continue;
            const FVector2D Mid(X+(NX-1)*.5,Y+(NY-1)*.5);double Low=1e9,High=-1e9;for(int I=-1;I<=1;I+=2)for(int J=-1;J<=1;J+=2){const double Z=Ground(0,Mid+FVector2D(I*NX*.45,J*NY*.45));Low=FMath::Min(Low,Z);High=FMath::Max(High,Z);}
            if(High-Low>46)continue;
            // Streets close to the front bring people in. Houses right in front of it hide it.
            double Score=Shape[0]*Shape[1]*.62-FVector2D::Distance(Mid,Home)*.55-(Turn?.8:0.)-(High-Low)*.02;
            for(int J=0;J<Shape[0];++J)for(int Out0=1;Out0<=3;++Out0)
            {
                const FIntPoint Q=Turn==0?FIntPoint(X-Out0,Y+J):Turn==1?FIntPoint(X+J,Y-Out0):FIntPoint(X+J,Y+NY-1+Out0);const uint8 What=At(Q.X,Q.Y);
                if(What==2)Score+=.55/Out0;else if(What==1)Score-=.42/Out0;
            }
            for(int I=0;I<NX;++I)for(int J=1;J<=2;++J)if(At(X-J,Y+I%NY)==1)Score-=.16/J;                 // whatever stands towards the camera
            if(Score>Best){Best=Score;Out={Mid,Turn,Shape[0],Shape[1]};}
        }
    }
    return W.Lawns.Add(Festival,Out);
}

const TArray<FVector2D>& Track(const FSim& G){auto& W=const_cast<FSurvey&>(Look(G));if(!W.Raced){auto Course=RaceCourse(G);W.Race=MoveTemp(Course);W.Raced=true;}return W.Race;}

// ---------------------------------------------------------------- the meadow keeps short where the festival is

void Mown(const FSim& G,TArray<Clay::Roads::FTread>& Out)
{
    const auto& S=G.S;if(S.Local!=0)return;const FWhen Now=When(S.Day,S.Minute);if(!Now.Phase)return;
    auto Dab=[&](const FVector2D& T,double R){const FIntPoint C=Cell(T);if(FMap::Inside(C))Out.Add({C,(T-Pt(C))*Unit,float(R)});};
    if(OnBeach(Now.Festival)){const auto& Sea=Waterside(G,Now.Festival);for(double X=420;X<=1900;X+=185)for(double Y=-1000;Y<=1000;Y+=185)if(X<1350||FMath::Abs(Y)<760)Dab(Sea.Shore.Tile(X,Y),140);for(const auto& T:Trail(G,Now.Festival))Dab(T,96);}
    if(OnLawn(Now.Festival)){const auto& Q=Lawn(G,Now.Festival);const double X=Q.Deep*250.+70,Y=Q.Wide*250.+70;for(double A=-X;A<=X;A+=180)for(double B=-Y;B<=Y;B+=180)Dab(Q.Tile(A,B),140);}
}
bool OnBeach(int Festival){return Festival==MusicFest||Festival==SurfCup||Festival==CanoeRace||Festival==NewYear;}
bool OnLawn(int Festival){return Festival==BeerFest||Festival==IslandRun||Festival==MayDay||Festival==NationalDay;}
// From the way in back to the next street, a point every half tile.
TArray<FVector2D> Trail(const FSim& G,int Festival)
{
    TArray<FVector2D> Out;const auto& W=Look(G);const FVector2D Gate=Waterside(G,Festival).Shore.Tile(1000,0);FVector2D Street=Gate;double Least=1e9;
    for(const auto& B:W.Streets)if(const double D=FVector2D::Distance(B,Gate)+.15*FVector2D::Distance(B,W.Town);D<Least){Least=D;Street=B;}
    if(Least>40)return Out;const FVector2D Way=Street-Gate,Side=FVector2D(-Way.Y,Way.X).GetSafeNormal();const double Long=Way.Size();const int N=int(Long/.5);
    for(int I=0;I<N;++I)
    {
        // A soft bend, and round whatever stands there.
        const double T=(I+.5)/N;FVector2D Q=Gate+Way*T+Side*(FMath::Sin(T*PI*2)*FMath::Min(1.1,Long*.06));bool Good=false;
        for(double Off:{0.,.3,-.3,.6,-.6,.95,-.95})if(Clear(G,Q+Side*Off,.16,false)){Q+=Side*Off;Good=true;break;}
        if(Good)Out.Add(Q);
    }
    return Out;
}

// ---------------------------------------------------------------- guests who only want to look

static bool Showing(const FSim& G,int& Festival)
{
    const auto& S=G.S;const FWhen Now=When(S.Day,S.Minute);Festival=Now.Festival;if(Now.Phase!=Open||S.Weather==Gale||StormIndoors(S))return false;
    switch(Now.Festival)
    {
    case MusicFest:return S.Minute>=16*60&&S.Minute<21*60+30;
    case BeerFest:return S.Minute>=11*60&&S.Minute<22*60;
    case SurfCup:case CanoeRace:return S.Minute>=9*60&&S.Minute<22*60;
    case IslandRun:return S.Minute>=9*60&&S.Minute<21*60;
    case NewYear:return S.Minute>=18*60&&S.Minute<21*60+50;
    case NationalDay:return S.Minute>=18*60+30&&S.Minute<21*60+20&&S.Weather!=Showers;   // the lights over the sea
    default:return false;
    }
}
static void Gather(const FSim& G,int Festival,TArray<FVector2D>& Out)
{
    // Room for a small circle of friends, clear of tables and tents.
    if(Festival==MusicFest){const auto& Sea=Waterside(G,Festival);for(double X:{430.,565.})for(int I=-4;I<=4;++I)if(FMath::Abs(I)>1)Out.Add(Sea.Shore.Tile(X+(I%2?30:0),I*150));for(double Y:{-560.,560.})Out.Add(Sea.Shore.Tile(250,Y));}
    if(Festival==NationalDay){const auto& Sea=Waterside(G,Festival);const double F=FMath::FindDeltaAngleDegrees(Sea.Shore.Yaw,206.)<=0?1:-1;for(double X:{390.,480.})for(int I=-2;I<=6;++I)Out.Add(Sea.Shore.Tile(X+(I%2?28:0),F*I*118));}
    if(Festival==SurfCup){const auto& Sea=Waterside(G,Festival);for(double X:{170.,265.})for(int I=-3;I<=5;++I)if(I<-1||I>0)Out.Add(Sea.Shore.Tile(X+(I%2?26:0),I*145));for(double Y:{-150.,60.,180.})Out.Add(Sea.Shore.Tile(520,Y));}
    if(Festival==NewYear){const auto& Sea=Waterside(G,Festival);for(double X:{470.,580.})for(int I=-4;I<=4;++I)Out.Add(Sea.Shore.Tile(X+(I%2?30:0),I*150));for(double Y:{-760.,-880.,760.,880.})Out.Add(Sea.Shore.Tile(230,Y));}
    if(Festival==CanoeRace){const auto& Sea=Waterside(G,Festival);for(double X:{185.,280.})for(int I=0;I<4;++I)for(double Y:{860.+I*150,-1290.-I*110})Out.Add(Sea.Shore.Tile(X+(I%2?26:0),Y));}
    if(Festival==IslandRun)
    {
        // Beside the road where they start, and on the lawn.
        const auto& Course=Track(G);if(Course.Num()>6){const FVector2D D=(Course[1]-Course[0]).GetSafeNormal(),R(-D.Y,D.X);for(double S:{-.9,-.5,.5,.9,1.3})for(double E:{-.36,.36})Out.Add(Course[0]+D*S+R*E);}
        const auto& Q=Lawn(G,Festival);if(Q.Wide)for(double B:{-240.,0.,240.})if(FMath::Abs(B)<Q.Wide*250.)Out.Add(Q.Tile(-Q.Deep*250.+60,B));
    }
    if(Festival==BeerFest)
    {
        const auto& Q=Lawn(G,Festival);if(!Q.Wide)return;const double X=Q.Deep*250.,Y=Q.Wide*250.;
        for(double B:{-420.,-210.,40.,230.,440.})if(FMath::Abs(B)<Y)Out.Add(Q.Tile(-X-120,B));for(double B:{-150.,160.})Out.Add(Q.Tile(-X-280,B));if(Q.Deep>2)for(double A:{-X+190.,-40.})Out.Add(Q.Tile(A,0));
    }
}
bool Strolling=true;static constexpr int Late=40;   // minutes somebody may be late for the next thing they want. Tide.FestPair over 192 pairs: served +0.05% (error 0.17), mood +0.03 (0.05). Without a limit the shops serve 0.9% less
static bool Wander(const FSim& G,int Who,FIntPoint From,int Spare,FVector2D& Spot,bool Turns,bool Stays)
{
    int Festival=0;if(!Strolling||!Showing(G,Festival)||!FMap::Inside(From))return false;
    auto& W=const_cast<FSurvey&>(Look(G,true));auto* Row=W.Places.Find(Festival);const auto& M=G.Maps[0];
    if(!Row)
    {
        // The first one is the next street, where the way back to town ends.
        TArray<FVector2D> All;Gather(G,Festival,All);FVector2D Street=FVector2D::ZeroVector;double Near=1e9;
        if(All.Num())for(const auto& Q:W.Streets)if(const double D=FVector2D::DistSquared(Q,All[0]);D<Near){Near=D;Street=Q;}
        Row=&W.Places.Add(Festival);Row->Add(Street);for(const auto& Q:All)if(M.Walk(Cell(Q))&&Clear(G,Q,.10,false))Row->Add(Q);
    }
    if(Row->Num()<2||M.Components.Num()!=FMap::Size)return false;
    const FVector2D Jitter=FVector2D(Who%5-2,Who/5%5-2)*.03,There=(*Row)[1+(uint32(Who)*2654435761u>>9)%uint32(Row->Num()-1)]+Jitter,Home=(*Row)[0]+Jitter;
    const FIntPoint To=Cell(There),Street=Cell(Home);if(!M.Walk(To)||!M.Walk(Street)||M.Components[FMap::Id(To)]!=M.Components[FMap::Id(From)]||M.Components[FMap::Id(Street)]!=M.Components[FMap::Id(From)])return false;
    // They go when they are back on the street before the next thing they want, and they turn round in time.
    auto Minutes=[&](FIntPoint A,FIntPoint B){const uint16 Steps=M.Flow(B)[FMap::Id(A)];return Steps==MAX_uint16?1000:int(Steps*.17)+2;};
    const int Back=Stays?0:Minutes(To,Street);if(Spare>0&&Spare+Late>=Minutes(From,To)+Back+10){Spot=There;return true;}
    if(Turns&&FVector2D::Distance(Pt(From),There)<3.&&FVector2D::Distance(Pt(From),Home)>2.){Spot=Home;return true;}
    return false;
}
bool Stroll(const FSim& G,int Who,FIntPoint From,int Spare,FVector2D& Spot){return Wander(G,Who,From,Spare,Spot,true,false);}
bool Visit(const FSim& G,int Who,FIntPoint From,int Spare,FVector2D& Spot,bool Stays){return Wander(G,Who,From,Spare,Spot,false,Stays);}
bool Watches(const FSim& G,FVector2D At,FVector2D& Eye)
{
    int Festival=0;if(!Showing(G,Festival))return false;
    if(OnBeach(Festival)||Festival==NationalDay){const auto& Sea=Waterside(G,Festival);const FVector Q=Sea.Shore.Frame().InverseTransformPosition(FVector(At.X*Unit,At.Y*Unit,0));const FVector E=Sea.Stage(FVector2D::ZeroVector);Eye=FVector2D(E.X,E.Y)/Unit;const double Wide=Festival==SurfCup?1150:Festival==CanoeRace?1750:900;return Q.X>0&&Q.X<Wide&&FMath::Abs(Q.Y)<Wide;}
    if(Festival==IslandRun)if(const auto& Course=Track(G);Course.Num()>6&&FVector2D::Distance(Course[0],At)<2.4){Eye=Course[0];return true;}
    const auto& Green=Lawn(G,Festival);if(!Green.Wide)return false;const FVector Q=Green.Frame().InverseTransformPosition(FVector(At.X*Unit,At.Y*Unit,0));Eye=Green.Tile(Green.Deep*250.-150,0);return FMath::Abs(Q.X)<Green.Deep*250.+420&&FMath::Abs(Q.Y)<Green.Wide*250.+120;
}

#if TIDE_TOOLS
// Tide.FestPair: the same festival days twice, with and without the walk over there. It must not show in the books.
static FAutoConsoleCommand GPair(TEXT("Tide.FestPair"),TEXT("Plays the festival days of every town with and without guests who walk over. Number of seeds."),FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
{
    struct FSum {double Spent=0,Served=0,Stars=0,Posts=0,Mood=0,Heads=0,Unmet=0,There=0,Came=0;};
    const int Seeds=Args.Num()?FMath::Clamp(FCString::Atoi(*Args[0]),1,40):3;const double Start=FPlatformTime::Seconds();TArray<double> Diff[5];
    for(const TCHAR* Town:{TEXT("Town6"),TEXT("Town13"),TEXT("Town27"),TEXT("Town48")})for(int F:{int(MusicFest),int(SurfCup),int(BeerFest),int(IslandRun),int(NationalDay)})
    {
        FSum Whole[2];
        for(int Seed=0;Seed<Seeds;++Seed)
        {
            FSum Sums[2];
            for(int On=0;On<2;++On)
            {
                Strolling=On==1;FSim G;G.StartGame(1,1,0);if(!G.Load(FString(TEXT("TideReview_"))+Town))continue;
                G.S.Seed+=Seed*104729;G.S.Day=Festivals[F].From-1;G.S.Today.Day=G.S.Day;G.Progress(24*60);auto& Sum=Sums[On];
                for(int Day=Festivals[F].From;Day<=Festivals[F].Until&&!G.S.Insolvent;++Day)
                {
                    for(int Hour:{11,14,17,19,21})
                    {
                        if(G.S.Minute<Hour*60)G.Progress(Hour*60-G.S.Minute);
                        for(const auto& Q:G.S.VisitorBook.Guests)if(Q.Island==0){Sum.Mood+=Q.Mood*Q.Size;Sum.Heads+=Q.Size;FVector2D Eye;Sum.There+=Watches(G,Q.Position,Eye)?Q.Size:0;}
                    }
                    G.Progress(24*60);const auto& Books=G.S.Market.Last[0];Sum.Spent+=Books.Spent;Sum.Came+=Books.Arrived+Books.Stayed;for(int N:Books.Unmet)Sum.Unmet+=N;
                    for(const auto& Shop:G.S.Market.Shops)if(Shop.Island==0&&Shop.Past.Num()&&Shop.Past[0].Day==Day)Sum.Served+=Shop.Past[0].Served;
                    for(const auto& Post:G.S.VisitorBook.Posts)if(Post.Day==Day&&Post.Island==0){Sum.Stars+=Post.Stars;++Sum.Posts;}
                }
            }
            const auto& A=Sums[0];const auto& B=Sums[1];if(A.Spent<=0||B.Spent<=0)continue;
            Diff[0].Add((B.Spent/A.Spent-1)*100);Diff[1].Add((B.Served/FMath::Max(1.,A.Served)-1)*100);Diff[2].Add(B.Mood/FMath::Max(1.,B.Heads)-A.Mood/FMath::Max(1.,A.Heads));Diff[3].Add(B.Stars/FMath::Max(1.,B.Posts)-A.Stars/FMath::Max(1.,A.Posts));Diff[4].Add((B.Unmet/FMath::Max(1.,B.Came)-A.Unmet/FMath::Max(1.,A.Came))*100);
            for(int On=0;On<2;++On){auto& T=Whole[On];const auto& Q=Sums[On];T.Spent+=Q.Spent;T.Served+=Q.Served;T.Stars+=Q.Stars;T.Posts+=Q.Posts;T.Mood+=Q.Mood;T.Heads+=Q.Heads;T.Unmet+=Q.Unmet;T.There+=Q.There;T.Came+=Q.Came;}
        }
        for(int On=0;On<2;++On){const auto& Q=Whole[On];UE_LOG(LogTideIsland,Display,TEXT("PAIR %s festival %d %s: spent %.0f, served %.0f, came %.0f, unmet %.0f, mood %.2f, stars %.2f (%d), at the festival %.1f%% of the time"),Town,F,On?TEXT("with"):TEXT("without"),Q.Spent/Seeds,Q.Served/Seeds,Q.Came/Seeds,Q.Unmet/Seeds,Q.Mood/FMath::Max(1.,Q.Heads),Q.Stars/FMath::Max(1.,Q.Posts),int(Q.Posts),100*Q.There/FMath::Max(1.,Q.Heads));}
    }
    static const TCHAR* Names_[]={TEXT("spent %"),TEXT("served %"),TEXT("mood"),TEXT("stars"),TEXT("unmet per 100")};
    for(int I=0;I<5;++I){double Mean=0,Var=0;const int N=Diff[I].Num();for(double X:Diff[I])Mean+=X/N;for(double X:Diff[I])Var+=FMath::Square(X-Mean)/FMath::Max(1,N-1);UE_LOG(LogTideIsland,Display,TEXT("PAIR difference in %s: %+.2f, standard error %.2f, %d pairs"),Names_[I],Mean,FMath::Sqrt(Var/FMath::Max(1,N)),N);}
    Strolling=true;UE_LOG(LogTideIsland,Display,TEXT("PAIR done in %.1f s"),FPlatformTime::Seconds()-Start);
}));
// Tide.Fest: the town as a map in the log, with the places every festival would take.
static FAutoConsoleCommandWithWorld GFest(TEXT("Tide.Fest"),TEXT("Prints the town and the ground of every festival into the log."),FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
{
    for(TActorIterator<AIslandCaptain> It(World);It;++It)
    {
        const auto& G=It->Game;const auto& W=Look(G);
        for(int F=0;F<CountFestivals;++F)
        {
            const auto& Sea=Waterside(G,F);const auto& Green=Lawn(G,F);
            UE_LOG(LogTideIsland,Display,TEXT("FEST %s: beach at %.1f,%.1f facing %.0f, lawn at %.1f,%.1f turn %d, %d x %d"),Festivals[F].Name,Sea.Shore.At.X,Sea.Shore.At.Y,FRotator::ClampAxis(Sea.Shore.Yaw+180),Green.Mid.X,Green.Mid.Y,Green.Turn,Green.Wide,Green.Deep);
        }
        const auto& Green=Lawn(G,BeerFest);const FIntPoint Home=FestivalGround(G);
        struct FRow {double Score;Port::FShore S;};TArray<FRow> Rows;for(int I=0;I<90;++I){const double A=I*4*PI/180;const FVector2D Near(8+15*FMath::Cos(A),18*FMath::Sin(A));const auto S=Port::Shore(0,Near);Rows.Add({Rate(G,W,MusicFest,Near,S),S});}
        Rows.Sort([](const FRow& A,const FRow& B){return A.Score>B.Score;});for(int I=0;I<8;++I)UE_LOG(LogTideIsland,Display,TEXT("FEST beach %d: %.2f at %.1f,%.1f facing %.0f"),I,Rows[I].Score,Rows[I].S.At.X,Rows[I].S.At.Y,FRotator::ClampAxis(Rows[I].S.Yaw+180));
        for(int X=24;X>=-12;--X)
        {
            FString Row;for(int Y=-20;Y<=20;++Y)
            {
                const FIntPoint T(X,Y);const double Sea=Coast(0,Pt(T));const uint8 What=FMap::Inside(T)?W.Grid[FMap::Id(T)]:uint8(4);
                const double DX=FMath::Abs(X-Green.Mid.X),DY=FMath::Abs(Y-Green.Mid.Y);const bool In=DX<(Green.Turn?Green.Wide:Green.Deep)*.5&&DY<(Green.Turn?Green.Deep:Green.Wide)*.5;
                Row+=T==Home?TEXT("H"):Sea<0?TEXT("~"):What==1?TEXT("#"):What==2?TEXT("="):What==3?TEXT("t"):What==5?TEXT(","):In?TEXT("B"):Sea<1.9?TEXT("."):TEXT(" ");
            }
            UE_LOG(LogTideIsland,Display,TEXT("FEST %3d |%s|"),X,*Row);
        }
    }
}));
#endif
}
