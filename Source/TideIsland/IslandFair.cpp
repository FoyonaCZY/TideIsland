#include "IslandFair.h"
#include "CoastalScene.h"
#include "IslandCaptain.h"
#include "IslandFairPlot.h"
#include "IslandFestival.h"
#include "IslandFlag.h"
#include "IslandFx.h"
#include "IslandShops.h"
#include "TideIsland.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Algo/BinarySearch.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace Tide;
using namespace Tide::Fest;
using Clay::ESurf;

int32 GTideFair=1;
static FAutoConsoleVariableRef CFair(TEXT("Tide.Fair"),GTideFair,TEXT("Festival scenery and its people. 0 takes them away, for measuring."));
static constexpr C Inks[]={0xff5b6e,0x2f9bff,0xffc53d,0xb06bff};   // the colours of the lamp game, see HarborParty.cpp

void Tide::Fest::Pools(Batch& M,const TArray<FPool>& All)
{
    M.RawUV=true;const auto& Land=Clay::Roads::Relief(0);
    for(const auto& X:All)
    {
        const FColor K=Clay::RGB(X.Tint).ToFColor(false);constexpr int N=14;const int A=M.Pos.Num();
        auto Add=[&](double R,double T){const P Q=X.At+P(FMath::Cos(T),FMath::Sin(T))*R*X.R/Unit;const int I=M.Vertex(V(Q.X*Unit,Q.Y*Unit,Land.At(Q)+17),V::UpVector,0xffffff,P(FMath::Cos(T)*R,FMath::Sin(T)*R));M.Col[I]=FColor(K.R,K.G,K.B,uint8(FMath::Clamp(X.Power,0.,1.)*255));};
        Add(0,0);for(double R:{.5,1.})for(int I=0;I<N;++I)Add(R,I*2*PI/N);
        for(int I=0;I<N;++I){const int J=(I+1)%N;M.TriangleIndex(A,A+1+I,A+1+J);M.TriangleIndex(A+1+I,A+1+N+I,A+1+N+J);M.TriangleIndex(A+1+I,A+1+N+J,A+1+J);}
    }
    M.RawUV=false;
}
FVector Tide::Fest::FRoute::At(double S,FVector& Along)const
{
    if(Way.Num()<2){Along=FVector::ForwardVector;return Way.Num()?Way[0]:FVector::ZeroVector;}
    S=FMath::Clamp(S,0.,Long());const int A=FMath::Clamp(int(Algo::UpperBound(Far,S))-1,0,Way.Num()-2);const double T=(S-Far[A])/FMath::Max(1.e-3,Far[A+1]-Far[A]);
    Along=(Way[FMath::Min(A+2,Way.Num()-1)]-Way[FMath::Max(0,A-1)]).GetSafeNormal2D();return FMath::Lerp(Way[A],Way[A+1],T);
}
// Eleven seconds: kicked over the kid's head, it runs after the ball, throws it back and walks back to its place.
FPlay Tide::Fest::Play(const FToy& X,double Time)
{
    constexpr double Lap=11.5,Near0=165;const double A=Time+X.Seed*3.7;const int Round=FMath::FloorToInt(A/Lap);const double T=A-Round*Lap,Big=26*X.Size;FPlay Q;
    const FRotator Way(0,X.Yaw,0);auto On=[&](double F,double S,double Up=0){V P0=X.At+Way.RotateVector(V(F,S,0));P0.Z=Clay::Roads::Relief(0).At(P(P0.X,P0.Y)/Unit)+Up;return P0;};
    auto Phase=[&](double From,double To){return FMath::Clamp((T-From)/(To-From),0.,1.);};auto Ease=[](double S){return S*S*(3-2*S);};
    const double Side=(Clay::Noise(Round,X.Seed,41)-.5)*220,Far=505+Clay::Noise(Round,X.Seed,42)*90;const V Foot=On(38,10,Big),Up1=On(Far*.62,Side*.55,Big),Up2=On(Far*.82,Side*.8,Big),End=On(Far,Side,Big);
    Q.Kick=FMath::Sin(PI*Phase(.15,1.));
    if(T<.62)Q.Ball=Foot;else if(T<1.75){const double S=Phase(.62,1.75);Q.Ball=FMath::Lerp(Foot,Up1,S)+V(0,0,4*285*S*(1-S));}else if(T<2.35){const double S=Phase(1.75,2.35);Q.Ball=FMath::Lerp(Up1,Up2,S)+V(0,0,4*74*S*(1-S));}
    else if(T<4.5){const double S=1-FMath::Square(1-Phase(2.35,4.1));Q.Ball=FMath::Lerp(Up2,End,S)+V(0,0,16*FMath::Abs(FMath::Sin(S*9))*(1-S));}
    Q.Roll=V::Dist2D(Foot,Q.Ball.IsZero()?End:Q.Ball)/Big;
    // The kid: turns round, runs, picks it up, throws, strolls back.
    const V Home=On(Near0,0),Stop=On(Far-34,Side);const double Run=Ease(Phase(.95,4.35)),Back=Ease(Phase(6.3,9.4));Q.Kid=T<6.3?FMath::Lerp(Home,Stop,Run):FMath::Lerp(Stop,Home,Back);
    const double Long=V::Dist2D(Home,Stop),YawOut=FMath::RadiansToDegrees(FMath::Atan2(Stop.Y-Home.Y,Stop.X-Home.X));auto Speed=[&](double From,double To){const double S=Phase(From,To);return S>0&&S<1?Long/(To-From)*6*S*(1-S):0.;};
    Q.KidPace=T<6.3?Speed(.95,4.35):Speed(6.3,9.4);Q.Gone=T<6.3?Run*Long:Long+Back*Long;const double Out=Ease(Phase(.6,1.05)),In=Ease(Phase(4.9,5.3));Q.KidYaw=YawOut+180*(1-Out)+(T>4.5?180*In:0);
    Q.Low=FMath::SmoothStep(4.3,4.6,T)*(1-FMath::SmoothStep(4.7,5.05,T));Q.Hold=FMath::SmoothStep(4.45,4.7,T)*(1-FMath::SmoothStep(5.75,5.9,T));
    const double Tall=X.Size>0?62.:62.;auto Hands0=[&](double Lift){return Q.Kid+FRotator(0,Q.KidYaw,0).RotateVector(V(24,0,0))+V(0,0,FMath::Lerp(Big,Tall+Lift,FMath::SmoothStep(4.6,5.05,T)));};
    const V Mine=On(26,0,112);
    if(T>=4.5&&T<5.8)Q.Ball=Hands0(66*FMath::SmoothStep(5.2,5.6,T));else if(T>=5.8&&T<7.){const double S=Phase(5.8,7.);Q.Ball=FMath::Lerp(Hands0(66),Mine,S)+V(0,0,4*170*S*(1-S));}else if(T>=7.){const double S=Ease(Phase(7.6,8.5));Q.Ball=FMath::Lerp(Mine,Foot,S);}
    Q.Catch=FMath::SmoothStep(6.4,6.9,T)*(1-FMath::SmoothStep(7.9,8.6,T));return Q;
}
// Goes up from somebody's hand, stands in the wind for a while and comes down again.
FSail Tide::Fest::Sail(const FToy& X,double Time)
{
    constexpr double Lap=27;const double A=Time+X.Seed*7.3,T=FMath::Fmod(A,Lap);FSail Q;Q.Up=FMath::SmoothStep(.8,6.6,T)*(1-FMath::SmoothStep(22.6,26.4,T));
    const double Way=X.Yaw+15*FMath::Sin(A*.31)+6*FMath::Sin(A*.93),Out=150+310*Q.Up+26*FMath::Sin(A*.5),High=96+X.Size*(560+52*FMath::Sin(A*.37)+20*FMath::Sin(A*1.5))*Q.Up;
    Q.At=X.At+FRotator(0,Way,0).RotateVector(V(Out,0,0))+V(0,0,High);Q.Turn=FRotator(-26+7*FMath::Sin(A*1.1),Way+180,20*FMath::Sin(A*.83)+6*FMath::Sin(A*2.1));return Q;
}
ACoastalScene* UIslandFair::Scene()const{return CastChecked<ACoastalScene>(GetOuter());}
UIslandFair* UIslandFair::Of(ACoastalScene& S)
{
    if(S.Fair)return S.Fair;
    S.Fair=NewObject<UIslandFair>(&S);auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Beam.M_Beam"));
    S.Fair->Beam=UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),S.Fair);S.Fair->Rays=S.MakeLayer(TEXT("StageRays"));S.Fair->Rays->SetVisibility(false);
    return S.Fair;
}
void UIslandFair::Clear()
{
    for(auto& X:Pieces)if(X)X->DestroyComponent();Pieces.Reset();for(auto& X:Rows)if(X.Value)X.Value->ClearInstances();
    Chunks.Reset();Parts.Reset();Hosted.Reset();Asked.Reset();Glows.Reset();Plumes.Reset();Sparks.Reset();Routes.Reset();Toys.Reset();Stock.Reset();Marks.Reset();Pops.Reset();News.Reset();for(auto& X:Coming)if(X)X->DestroyComponent();Coming.Reset();Next=0;Key=0;LampKey=0;Grown=0;Shown=-1;Now=FWhen();Action=FAction();Props.Reset();Boats.Reset();RaceNo=CourseAt=-1;RaceT=-1.e4;if(Rays)Rays->SetVisibility(false);if(Swell)Swell->SetVisibility(false);if(Halo)Halo->SetVisibility(false);Rose=Fell=-1;
}
void UIslandFair::Refresh(AIslandCaptain& Captain)
{
    const auto& G=Captain.Game;const auto& S=G.S;const FWhen When=S.Local==0&&GTideFair?Fest::When(S.Day,S.Minute):FWhen();
    if(!When.Phase){if(Key)Clear();return;}
    const bool Same=When.Festival==Now.Festival&&When.Phase==Now.Phase&&Epoch==Captain.Epoch;if(Same&&FMath::Abs(Last-Checked)<.5&&Key)return;
    Checked=Last;const auto& Beach=Waterside(G,When.Festival);const auto& Lot=Lawn(G,When.Festival);
    uint32 Code=HashCombine(uint32(When.Festival*8+When.Phase+1),uint32(Captain.Epoch+S.Season()*1000));for(int I=0;I<3;++I)Code=HashCombine(Code,uint32(FestivalReady(G,When.Festival,I)));
    Code=HashCombine(Code,uint32(FMath::RoundToInt(Beach.Shore.At.X*40)*977+FMath::RoundToInt(Beach.Shore.At.Y*40)));Code=HashCombine(Code,uint32(int(Lot.Mid.X*2)*131+int(Lot.Mid.Y*2)*7+Lot.Turn*3+Lot.Wide*1000));
    Code=HashCombine(Code,HashCombine(Around(G,Beach.Shore.Tile(900,0),4.6),Around(G,Lot.Mid,2.6)));const bool Tied=S.Weather==Gale;if(Tied)Code=HashCombine(Code,77u);
    if(When.Festival==IslandRun)for(const auto& Q:Track(G))Code=HashCombine(Code,uint32(int(Q.X*4)*977+int(Q.Y*4)));
    if(When.Festival==NationalDay)for(const auto& B:S.Lands[0].Places)if(Sells(B.Kind)||B.Kind==Inn||B.Kind==Hotel)Code=HashCombine(Code,uint32(FMap::Id(B.Cell)*2+int(B.Ready())));
    if(When.Festival==CanoeRace){Code=HashCombine(Code,Clay::Kit::FlagStamp());for(const auto& B:S.Lands[0].Places)if(Coast(0,Pt(B.Cell))<1.6)Code=HashCombine(Code,uint32(FMap::Id(B.Cell)*8+B.Turn));}   // the way round the island
    Now=When;if(Code==Key)return;
    // A new sheet of paper. What stands there stays until the new pieces are ready, then they change places.
    const bool Quick=Epoch!=Captain.Epoch||!Captain.IsPlaying;Key=Code;Epoch=Captain.Epoch;Sea=Beach;Green=Lot;Laced=Tied;Next=0;Grown=Quick?-1:0;Chunks.Reset();Parts.Reset();Hosted.Reset();Asked.Reset();Glows.Reset();Plumes.Reset();Sparks.Reset();Routes.Reset();Toys.Reset();Stock.Reset();Marks.Reset();Pops.Reset();Props.Reset();Boats.Reset();RaceNo=CourseAt=-1;Action=FAction();Scene()->Revision=-1;for(auto& X:Coming)if(X)X->DestroyComponent();Coming.Reset();
    {
        FPlot Paper(*this,G,When);
        switch(When.Festival)
        {
        case MusicFest:PlanMusic(Paper,Sea);break;
        case SurfCup:PlanSurf(Paper,Sea);break;
        case IslandRun:PlanRun(Paper,Green);break;
        case BeerFest:PlanBeer(Paper,Green);break;
        case NationalDay:PlanNational(Paper,Sea,Green);break;
        case MayDay:PlanMay(Paper,Green);break;
        case CanoeRace:PlanCanoe(Paper,Sea);break;
        case NewYear:PlanYear(Paper,Sea);break;
        default:break;
        }
        Paper.Finish();
    }
    // The same thing many times: one mesh, many places. And what is no longer needed goes.
    for(auto& X:Rows)if(X.Key!=TEXT("PostFlags")&&!Stock.Contains(X.Key)&&X.Value)X.Value->ClearInstances();for(const auto& X:Stock)Row(X.Key,[&](Clay::Batch& M){X.Value.Draw(M);},X.Value.At);
    for(const auto& A:Parts)if(!Marks.ContainsByPredicate([&](const V& Q){return V::DistSquared2D(Q,A.At)<500*500;}))Marks.Add(A.At);for(const auto& R:Routes)for(int I=0;I<R.Way.Num();I+=12)Marks.Add(R.Way[I]);
    // Nothing to put up on these days: then what stood there goes at once. There is no next set that could take its place.
    if(Chunks.IsEmpty()){for(auto& X:Pieces)if(X)X->DestroyComponent();Pieces.Reset();}
    Wardrobe(Captain);Snap=Quick;if(Quick)while(Next<Chunks.Num())Build(Next);
}
void UIslandFair::Build(int Piece)
{
    const auto& Q=Chunks[Piece];Clay::Batch M;M.SeasonId=Scene()->Season;M.TileSeed=Piece*37+11;M.Furled=Laced;M.Frame=FTransform(-Q.Anchor);Q.Draw(M);Next=Piece+1;
    if(M.Pos.IsEmpty()){Coming.Add(nullptr);return;}
    if(Q.Soft>0)M.Occlude(Q.Soft,-1.e5);Corners+=M.Pos.Num();
    auto* X=NewObject<UStaticMeshComponent>(Scene());X->SetMobility(EComponentMobility::Movable);X->SetupAttachment(Scene()->GetRootComponent());X->SetCollisionEnabled(ECollisionEnabled::NoCollision);X->SetCanEverAffectNavigation(false);X->SetGenerateOverlapEvents(false);
    X->SetCastShadow(Q.Shadow);X->SetStaticMesh(Clay::MakeStaticMesh(this,M,Scene()->Base));if(Q.Pool)X->SetMaterial(0,Scene()->PoolMaterial);X->SetWorldLocation(Q.Anchor);X->SetVisibility(false);X->RegisterComponent();Coming.Add(X);
}
UInstancedStaticMeshComponent* UIslandFair::Row(FName Name,TFunctionRef<void(Clay::Batch&)> Draw,const TArray<FTransform>& At,bool Shadow)
{
    auto& Slot=Rows.FindOrAdd(Name);
    if(!Slot)
    {
        if(At.IsEmpty())return nullptr;
        Slot=NewObject<UInstancedStaticMeshComponent>(Scene());Slot->SetMobility(EComponentMobility::Movable);Slot->SetupAttachment(Scene()->GetRootComponent());
        Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);Slot->SetCanEverAffectNavigation(false);Slot->SetGenerateOverlapEvents(false);Slot->SetCastShadow(Shadow);Slot->RegisterComponent();
    }
    Slot->ClearInstances();if(At.IsEmpty())return Slot;
    Clay::Batch M;Draw(M);Slot->SetStaticMesh(Clay::MakeStaticMesh(this,M,Scene()->Base));Slot->AddInstances(At,false,true);return Slot;
}
// Every lamp post in town carries the colours of the festival, from the evening before until the morning after.
void UIslandFair::Dress(AIslandCaptain& Captain)
{
    if(!Key||!Scene()->Streets)return;
    static constexpr C Dyes[CountFestivals][2]={{0x8b6fe0,0xff8fb8},{0xff6b5b,0xffc53d},{0x3d8bff,0xf7f8f6},{0xf4a51f,0xfffdf6},{0x12b5a6,0xffc53d},{0xe0352b,0xffc53d},{0xff7a2f,0xffe2b0},{0x3d5be0,0xffd36a}};
    const auto& L=Captain.Game.Here();uint32 Code=HashCombine(uint32(Now.Festival+1),uint32(Epoch));for(const auto& B:L.Places)if(B.Kind==Lamp&&B.Ready())Code=HashCombine(Code,uint32(FMap::Id(B.Cell)));
    if(Code==LampKey)return;LampKey=Code;TArray<FTransform> Posts;
    // The cloth looks at the usual camera, whichever way the street runs.
    for(const auto& B:L.Places)if(B.Kind==Lamp&&B.Ready())if(const auto* Tile0=Scene()->Streets->TileAt(B.Cell))Posts.Add(FTransform(Clay::Roads::Relief(0).World(Pt(B.Cell)+Clay::Roads::PostAt(*Tile0,Lamp).At/Unit,0)));
    const int F=Now.Festival;Row(TEXT("PostFlags"),[F](Clay::Batch& M){Clay::Fair::PostFlags(M,296,Dyes[F][0],Dyes[F][1]);},Posts);
}

// ---------------------------------------------------------------- the programme

void UIslandFair::Direct(AIslandCaptain& Captain,double Dt)
{
    const auto& S=Captain.Game.S;const auto& R=Captain.Party;const double T=Last;const bool Game=Captain.Page==EPage::Festival&&R.Stage>0&&R.Game==GameLights;auto& X=Show;const FVector2D Was=X.Singer;
    X.Lit=Now.Festival==MusicFest&&Now.Phase==Open&&S.Weather!=Gale;X.ByHand=Game;{const double Q=FMath::Frac(T/Phrase);X.Chorus=FMath::SmoothStep(.56,.62,Q)*(1-FMath::SmoothStep(.92,.99,Q));}
    if(Game){X.Band=X.Playing=true;X.Drive=.35+.65*R.Lights.Cheer;X.Paint=Inks[R.Lights.Paint&3];X.Singer=R.Lights.Singer;}
    else
    {
        // Sound check in the afternoon, a few bars at a time. The concert goes from six to half past nine, verse and chorus.
        const int M=S.Minute;const bool Check=M>=14*60&&M<17*60;X.Band=X.Lit&&M>=14*60&&M<21*60+34;X.Playing=X.Band&&(M>=18*60||(Check&&FMath::Frac(T/34.)<.55));
        const double Want=!X.Playing?0.:M<18*60?.34:.60+.40*X.Chorus;X.Drive+=(Want-X.Drive)*(1.-FMath::Exp(-Dt*2.2));
        X.Paint=Inks[FMath::FloorToInt(T/Phrase)&3];
        const int Leg=FMath::FloorToInt(T/Phrase);const FVector2D Aim=M<18*60?FVector2D(.12,-.22):FVector2D(-.62+1.24*Clay::Noise(Leg,3,71),-.36+.26*Clay::Noise(Leg,5,71));const FVector2D Way=(Aim-X.Singer)*FVector2D(StageWide,StageDeep*2.);const double Long=Way.Size();if(Long>1)X.Singer+=(Aim-X.Singer)*FMath::Min(1.,128.*Dt/Long);
    }
    // Half turned towards where they are going, never with the back to the audience.
    const FVector2D Go=X.Singer-Was;const double Pace=Dt>0?FVector2D(Go.X*StageWide,Go.Y*StageDeep*2).Size()/Dt:0;X.Pace+=(FMath::Min(Pace,420.)-X.Pace)*(1.-FMath::Exp(-Dt*9.));
    const double Side=X.Pace>70&&Go.SizeSquared()>1e-9?FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-Go.X*StageWide,-Go.Y*StageDeep*2)),-62.,62.):0;X.Turned+=(Side-X.Turned)*(1.-FMath::Exp(-Dt*6.));
}
// The picture on the screen, made of light: bars, a sun over waves, rings. In front of local +X, foot of the picture at At.
static void Screen(Clay::Batch& M,const V& At,double W,double H,double T,const FShow& S,bool Calm)
{
    const Clay::Kit::FSkin Shine(M,ESurf::Glow);const double Slow=Calm?.35:1.,Beat=T*2.1*Slow;auto Q=[&](double Y,double Z,double X=0){return At+V(X,Y*W*.5,Z*H);};
    const C A=S.Playing?S.Paint:0x5a4fd0,B=S.Playing?Inks[(FMath::FloorToInt(T/Phrase)+1)&3]:0xff8fb8;const C Low=Clay::Mix(A,0x120f2c,.62),High=Clay::Mix(B,0x120f2c,.74);
    for(int I=0;I<6;++I){const double Y0=-1+I/3.,Y1=-1+(I+1)/3.;auto K=[&](double Y,bool Up){return Clay::Mix(Up?High:Low,Up?A:B,.20+.16*FMath::Sin(Y*2.4+T*.6*Slow+Up));};Clay::Kit::Face(M,Q(Y0,0),Q(Y1,0),Q(Y1,1),Q(Y0,1),K(Y0,false),K(Y1,false),K(Y1,true),K(Y0,true));}
    if(!S.Playing)
    {
        // Nothing on: the name of the festival over a slow wave.
        for(int R=0;R<2;++R)for(int I=0;I<20;++I){auto Z=[&](int J){return .20-R*.09+.045*FMath::Sin(J*.62+T*(.7+R*.3)*Slow+R*1.7);};const double Y0=-1+I*.1,Y1=Y0+.1;Clay::Kit::Face(M,Q(Y0,0,1+R),Q(Y1,0,1+R),Q(Y1,Z(I+1),1+R),Q(Y0,Z(I),1+R),R?0x3d8bff:0x8b6fe0,R?0x3d8bff:0x8b6fe0,R?0x7fd4ff:0xff8fb8,R?0x7fd4ff:0xff8fb8);}
        const Clay::Kit::FSpot Turn(M,Q(0,.40,4),180);Clay::Fair::Print(M,V::ZeroVector,TEXT("潮汐音乐节"),FMath::Min(W/5.9,H*.44),0xfffaf0,ESurf::Glow);return;
    }
    const int Act=FMath::FloorToInt(T/Phrase/2.)%3;const double D=S.Drive;
    if(Act==0)
    {
        for(int I=0;I<21;++I){const double Far=FMath::Abs(I-10)/10.,Jump=.06+D*(.80-.34*Far)*FMath::Abs(FMath::Sin(Beat*(1.55+.23*(I*7%5))+I*1.3)),Y=(I-10)*.092;const C K=Inks[(I/3+FMath::FloorToInt(T*.8*Slow))&3];Clay::Kit::Face(M,Q(Y-.034,.07,2),Q(Y+.034,.07,2),Q(Y+.034,.07+Jump,2),Q(Y-.034,.07+Jump,2),K,K,Clay::Mix(K,0xffffff,.35),Clay::Mix(K,0xffffff,.35));Clay::Kit::Face(M,Q(Y-.034,.09+Jump,2),Q(Y+.034,.09+Jump,2),Q(Y+.034,.115+Jump,2),Q(Y-.034,.115+Jump,2),0xffffff);}
    }
    else if(Act==1)
    {
        const V Mid=Q(0,.26,2);const double R=H*(.36+.05*D*FMath::Abs(FMath::Sin(Beat*PI*.5)));const double Wide=.17;
        for(int I=0;I<14;++I){const double An=PI*(I+.5)/14.+.12*FMath::Sin(T*.5*Slow),L=R*(1.30+.5*D*FMath::Abs(FMath::Sin(Beat*1.6+I)));auto P0=[&](double X,double F){return Mid+V(0,FMath::Cos(X)*F,FMath::Sin(X)*F);};Clay::Kit::Face(M,P0(An+Wide*.32,R*1.10),P0(An-Wide*.32,R*1.10),P0(An-Wide*.18,L),P0(An+Wide*.18,L),0xffd98a);}
        for(int I=0;I<16;++I){const double A0=PI*I/16.,A1=PI*(I+1)/16.;const int J=M.Pos.Num();for(const V& X:{Mid+V(1,0,0),Mid+V(1,FMath::Cos(A0)*R,FMath::Sin(A0)*R),Mid+V(1,FMath::Cos(A1)*R,FMath::Sin(A1)*R)})M.Vertex(X,V::ForwardVector,X.Z>Mid.Z+R*.5?0xffc53d:0xff7a5c);M.TriangleIndex(J,J+1,J+2);}
        for(int W0=0;W0<3;++W0)for(int I=0;I<18;++I){auto Z=[&](int J){return .32-W0*.10+(.025+.03*D)*FMath::Sin(J*.7+T*(1.6+W0*.5)*Slow+W0*2.1);};const double Y0=-1+I/9.,Y1=Y0+1/9.;static constexpr C Wave[]={0x2f9bff,0x37c8e0,0x8df0e4};Clay::Kit::Face(M,Q(Y0,0,4+W0),Q(Y1,0,4+W0),Q(Y1,Z(I+1),4+W0),Q(Y0,Z(I),4+W0),Clay::Shade(Wave[W0],.8),Clay::Shade(Wave[W0],.8),Wave[W0],Wave[W0]);}
    }
    else for(int R=0;R<5;++R)
    {
        // Rings run out from the middle with the beat.
        const double X=FMath::Frac(Beat*.25+R*.2),Rad0=X*.98,Rad1=Rad0+.05*(1-X)+.012;const C K=Clay::Mix(Inks[(R+FMath::FloorToInt(Beat*.25+R*.2))&3],Low,FMath::Pow(X,2.4));
        for(int I=0;I<30;++I){const double A0=2*PI*I/30.,A1=2*PI*(I+1)/30.;auto P0=[&](double An,double F){return P(FMath::Clamp(FMath::Cos(An)*F*H*1.1/(W*.5),-1.,1.),FMath::Clamp(.5+FMath::Sin(An)*F*1.1,0.,1.));};const P E0=P0(A0,Rad0),E1=P0(A0,Rad1),E2=P0(A1,Rad1),E3=P0(A1,Rad0);Clay::Kit::Face(M,Q(E0.X,E0.Y,2+R*.4),Q(E1.X,E1.Y,2+R*.4),Q(E2.X,E2.Y,2+R*.4),Q(E3.X,E3.Y,2+R*.4),K);}
    }
}
void UIslandFair::Stage(Clay::Batch& M,double T)
{
    const double W=StageWide+90,D=StageDeep+70,High=520,Yaw=Sea.Shore.Yaw;const V Mid=Sea.Stage(P(0,.18),-StageUp);M.Set(Mid,Yaw);const double Slow=Calm?.3:1.;
    Screen(M,V(-D+52.5,0,StageUp+48),W*1.50,276,T,Show,Calm);
    {
        // Two narrow screens beside it repeat the colours.
        const Clay::Kit::FSkin Shine(M,ESurf::Glow);for(double S:{-1.,1.})for(int I=0;I<6;++I){const double On=Show.Playing?.25+.75*FMath::Abs(FMath::Sin(T*3.*Slow+I*.8)):.3;const C K=Clay::Mix(0x1a1638,Inks[(I+FMath::FloorToInt(T*1.3*Slow))&3],On);const V O(-D+52.5,S*(W-62),StageUp+46+I*46.6);Clay::Kit::Face(M,O+V(0,-36,0),O+V(0,36,0),O+V(0,36,42),O+V(0,-36,42),K);}
        // Edge of the boards, and the lamps on the beams.
        const C Edge=Show.Playing?Show.Paint:0x8b6fe0;Clay::Kit::Soft(M,V(D+1.5,0,StageUp-12),{4,W*2-6,8},Edge,FRotator::ZeroRotator,1);
        if(Show.Playing)for(int I=0;I<8;++I){const double Beat=.5+.5*FMath::Sin(T*6*Slow+I*1.7);M.Oval(V(D-62,(I-3.5)*W*.23,High-61),V(14,14,7),Beat>.45||Calm?Inks[(I+FMath::FloorToInt(T*2*Slow))&3]:0x59485a,8,4);}
    }
    if(Show.Playing)
    {
        // Loudspeakers breathe.
        const Clay::Kit::FSkin Shell(M,ESurf::Plastic);for(double S:{-1.,1.})for(int I=0;I<2;++I){const double Push=Calm?1:4*FMath::Abs(FMath::Sin(T*1.05*PI+I*.2))*Show.Drive;const Clay::Kit::FSpot Cone(M,V(D-28+Push,S*(W-74),StageUp+40+I*82),FRotator(-90,0,0));Clay::Kit::Lathe(M,V::ZeroVector,{{20,0,0x59656f},{8,3,0x9fb0bb},{0,5,0x9fb0bb}},12);}
    }
}
void UIslandFair::Lights(AIslandCaptain& Captain,double T)
{
    auto& S=*Scene();const float Night=Captain.IsPlaying?S.Nightfall():0.f;const bool Beams=Night>.05f&&Show.Lit&&Show.Playing&&Near;if(Rays->IsVisible()!=Beams)Rays->SetVisibility(Beams);
    if(Next>=Chunks.Num())for(int I=0;I<Pieces.Num()&&I<Chunks.Num();++I)if(Pieces[I]&&(Chunks[I].Pool||Chunks[I].Shy))if(const bool Want=Chunks[I].Pool?Night>.02f:!Show.ByHand;Pieces[I]->IsVisible()!=Want)Pieces[I]->SetVisibility(Want);
    if(Night<=.02f)return;const double Slow=Calm?0.:1.;
    for(int I=0;I<Glows.Num();++I)
    {
        auto X=Glows[I];if(FVector::Dist2D(X.At,Captain.LookAt)>Captain.LensReach*1.15)continue;
        if(X.Beat<0){if(Captain.Game.S.Minute<18*60+30||Captain.Game.S.Weather==Showers||Captain.Game.S.Weather==Gale)continue;X.Power*=float(Calm?1.:.86+.14*FMath::Sin(T*9.+FMath::Sin(T*23.)));}   // a fire
        if(X.Beat>0){if(!Show.Playing)continue;X.Tint=Inks[(X.Beat+FMath::FloorToInt(T/3.8*(Calm?.5:1.)))&3];X.Power*=float((.45+.55*Show.Drive)*(Calm?.8:.72+.28*FMath::Pow(FMath::Abs(FMath::Sin(T*1.05*PI+X.Beat)),2.)));}
        S.Shine(1860000+I,X.At,X.Tint,X.Power,X.Range,X.Pool);
    }
    if(!Beams)return;
    // Beams in the haze: from the front of the roof down over the audience, from the back up into the sky.
    Clay::Batch M;M.RawUV=true;M.Deform=true;const double W=StageWide+90,D=StageDeep+70,Yaw=Sea.Shore.Yaw;const V Mid=Sea.Stage(P(0,.18),-StageUp);const FRotator Way(0,Yaw,0);const V Look=Captain.Lens?Captain.Lens->GetForwardVector():V(.6,.3,-.74);
    auto Shaft=[&](const V& From,const V& To,double Thin,double Thick,C K,double Power)
    {
        const V Dir=(To-From).GetSafeNormal();V Side=V::CrossProduct(Dir,Look).GetSafeNormal();if(Side.IsNearlyZero())Side=V::RightVector;int Before=0;const C Tint=Clay::Mix(0x000000,K,Power);
        for(int I=0;I<=6;++I){const double A=I/6.;const int First=M.Pos.Num();for(int R=-1;R<=1;++R)M.Vertex(FMath::Lerp(From,To,A)+Side*R*FMath::Lerp(Thin,Thick,A),V::UpVector,Tint,P(.02+A*.90,R));if(I)for(int R=0;R<2;++R){M.TriangleIndex(Before+R,Before+R+1,First+R+1);M.TriangleIndex(Before+R,First+R+1,First+R);}Before=First;}
    };
    for(int I=0;I<6;++I)
    {
        if(Show.ByHand&&I%2)continue;                                    // the boss has the lamp: only the sky behind the stage is lit
        const double S0=(I-2.5)/2.5,Swing=Slow*FMath::Sin(T*.72+I*1.05),Nod=Slow*FMath::Sin(T*.53+I*.8);const V From=Mid+Way.RotateVector(V(D-60,S0*W*.80,470)),To=Mid+Way.RotateVector(V(D+700+Nod*260,S0*560+Swing*320,235));if(!Show.ByHand)Shaft(From,To,11,112,Inks[(I+FMath::FloorToInt(T/3.8*(Calm?.5:1.)))&3],FMath::Min(1.,.50+.40*Show.Drive));
        if(I%2==0||Show.Drive>.8){const V Foot=Mid+Way.RotateVector(V(-D+70,S0*W*.92,StageUp+20)),High0=Mid+Way.RotateVector(V(-D-260+Nod*220,S0*W*1.5+Swing*560,1750));Shaft(Foot,High0,10,140,Inks[(I+2+FMath::FloorToInt(T/3.8*(Calm?.5:1.)))&3],FMath::Min(1.,.45+.45*Show.Drive));}
    }
    M.Bake(Rays,Beam,0,false);Beam->SetScalarParameterValue(TEXT("Amount"),Night*(Calm?1.6f:2.3f));
}

// ---------------------------------------------------------------- 30 times a second

void UIslandFair::Move(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    const double Began=FPlatformTime::Seconds(),Dt=FMath::Clamp(Time-Last,0.,.1);Last=Time;Calm=Captain.Subtle;Refresh(Captain);
    if(!Key)return;
    if(Next<Chunks.Num())Build(Next);
    AirMesh.Pos.Reset();AirMesh.Nrm.Reset();AirMesh.Ind.Reset();AirMesh.UV.Reset();AirMesh.Col.Reset();AirMesh.Tangents.Reset();AirMesh.RawUV=AirMesh.Deform=true;if(Captain.Lens){Sight=Captain.Lens->GetForwardVector();Beside=V::CrossProduct(V::UpVector,Sight).GetSafeNormal();Above=V::CrossProduct(Sight,Beside).GetSafeNormal();}
    if(Next>=Chunks.Num()&&Coming.Num())
    {
        // All of it is ready: out with the old, the new pieces pop up one after the other.
        // What stood there before stays as it is, only what is new jumps up.
        TArray<V> Stood;if(Shown==Now.Festival*8+Now.Phase)for(auto& X:Pieces)if(X)Stood.Add(X->GetComponentLocation());Shown=Now.Festival*8+Now.Phase;
        for(auto& X:Pieces)if(X)X->DestroyComponent();Pieces=MoveTemp(Coming);Coming.Reset();Born=Time;for(auto& X:Pieces)if(X){X->SetVisibility(true);if(Stood.ContainsByPredicate([&](const V& Q){return V::DistSquared2D(Q,X->GetComponentLocation())<36;}))X->ComponentTags.Add(TEXT("Stood"));else if(Grown>=0)X->SetWorldScale3D(V(1,1,.02));}
        FString Where;for(const V& Q:Action.Spots)Where+=FString::Printf(TEXT(" (%.1f,%.1f)"),Q.X/Unit,Q.Y/Unit);
        UE_LOG(LogTideIsland,Display,TEXT("FAIR %s phase %d: %d pieces, %d corners, %d people, %d lamps%s%s"),Festivals[Now.Festival].Name,Now.Phase,Pieces.Num(),Corners,Parts.Num(),Glows.Num(),Where.IsEmpty()?TEXT(""):TEXT(", spots"),*Where);Corners=0;
    }
    if(Grown>=0&&Pieces.Num()&&Next>=Chunks.Num())
    {
        bool Done=true;for(int I=0;I<Pieces.Num();++I)if(auto* X=Pieces[I].Get();X&&!X->ComponentTags.Contains(TEXT("Stood"))){const double T=FMath::Clamp((Time-Born-I*.035)/.42,0.,1.);if(T<1)Done=false;const double B=T-1,Z=1+2.1*B*B*B+1.1*B*B;X->SetWorldScale3D(V(FMath::Lerp(.8,1.,FMath::Min(1.,T*1.6)),FMath::Lerp(.8,1.,FMath::Min(1.,T*1.6)),FMath::Max(.02,Calm?FMath::SmoothStep(0.,1.,T):Z)));}
        if(Done)Grown=-1;
    }
    Dress(Captain);Direct(Captain,Dt);Direct2(Captain,Time,Dt);
    Near=Show.ByHand||(Now.Festival==MusicFest&&FVector::Dist2D(Sea.Stage(FVector2D::ZeroVector),Captain.LookAt)<Captain.LensReach*1.25+900);if(!Near)for(const V& Q:Marks)if(FVector::Dist2D(Q,Captain.LookAt)<Captain.LensReach*1.25+300){Near=true;break;}
    if(Near&&Show.Lit&&Pieces.Num())Stage(Live,Time);
    if(Near&&Scene()->Nightfall()>.05f)
    {
        const Clay::Kit::FSkin Shine(Live,ESurf::Glow);Live.Set(V::ZeroVector);const double Night=Scene()->Nightfall();for(const auto& X:Sticks){const bool Runs=X.Floor>-1.e8;Glimmer(X.At+X.Up*20,Runs?62:38,X.Tint,(Runs?.9:.62)*Night);if(Runs)Glimmer(V(X.At.X,X.At.Y,X.Floor+4),V(135,0,0),V(0,135,0),X.Tint,.52*Night);Clay::Kit::Rod(Live,X.At,X.At+X.Up*38,3.2,X.Tint,5);Clay::Kit::Rod(Live,X.At+X.Up*4,X.At+X.Up*35,3.6,Clay::Mix(X.Tint,0xffffff,.55),5);}
    }
    Live2(Captain,Live,Time);if(Near&&Toys.Num())Toy(Captain,Live,Time);if(Near){Live.Set(V::ZeroVector);for(const auto& X:Horns)Clay::Fair::Horn(Live,X.At,X.Up.Rotation(),X.Tint*.01);}
    Lights(Captain,Time);DrawAir();
    Took+=((FPlatformTime::Seconds()-Began)*1000.*.5-Took)*.05;
}
// ---------------------------------------------------------------- light in the air
void UIslandFair::Glimmer(const FVector& At,const FVector& A,const FVector& B,uint32 K,double Power)
{
    // Bright in the middle, gone at the rim: M_Beam fades from UV.x .03 to 1.
    if(Power<=.01||!Near)return;const C Tint=Clay::Mix(0x000000,K,FMath::Min(1.,Power));constexpr int N=8;const int J=AirMesh.Pos.Num();AirMesh.Vertex(At,V::UpVector,Tint,P(.03,0));
    for(int I=0;I<N;++I){const double T=I*2*PI/N;AirMesh.Vertex(At+A*FMath::Cos(T)+B*FMath::Sin(T),V::UpVector,Tint,P(1,0));}for(int I=0;I<N;++I)AirMesh.TriangleIndex(J,J+1+I,J+1+(I+1)%N);
}
void UIslandFair::Glimmer(const FVector& At,double R,uint32 K,double Power){Glimmer(At-Sight*12,Beside*R,Above*R,K,Power);}
void UIslandFair::Shaft(const FVector& From,const FVector& To,double Thin,double Thick,uint32 K,double Power)
{
    if(Power<=.01||!Near)return;const V Dir=(To-From).GetSafeNormal();V Side=V::CrossProduct(Dir,Sight).GetSafeNormal();if(Side.IsNearlyZero())Side=V::RightVector;int Was=0;const C Tint=Clay::Mix(0x000000,K,FMath::Min(1.,Power));
    for(int I=0;I<=6;++I){const double A=I/6.;const int First=AirMesh.Pos.Num();for(int R=-1;R<=1;++R)AirMesh.Vertex(FMath::Lerp(From,To,A)+Side*R*FMath::Lerp(Thin,Thick,A),V::UpVector,Tint,P(.02+A*.90,R));if(I)for(int R=0;R<2;++R){AirMesh.TriangleIndex(Was+R,Was+R+1,First+R+1);AirMesh.TriangleIndex(Was+R,First+R+1,First+R);}Was=First;}
}
void UIslandFair::DrawAir()
{
    const bool Lit=AirMesh.Pos.Num()>0;if(Lit&&!Halo){Halo=Scene()->MakeLayer(TEXT("FairLight"));Halo->SetCastShadow(false);Halo->SetTranslucentSortPriority(3);HaloPaint=UMaterialInstanceDynamic::Create(Beam->Parent?Beam->Parent.Get():Beam.Get(),this);}
    if(Lit){AirMesh.Bake(Halo,HaloPaint,0,false);HaloPaint->SetScalarParameterValue(TEXT("Amount"),Calm?1.5f:2.f);}if(Halo&&Halo->IsVisible()!=Lit)Halo->SetVisibility(Lit);
}
void UIslandFair::Toy(AIslandCaptain& Captain,Clay::Batch& Live,double Time)
{
    const auto& S=Captain.Game.S;const bool Out=S.Minute>=9*60&&S.Minute<20*60+30&&S.Weather!=Showers&&S.Weather!=Gale;
    for(const auto& X:Toys)
    {
        if(FVector::Dist2D(X.At,Captain.LookAt)>Captain.LensReach*1.2+500)continue;Live.Set(V::ZeroVector);
        if(X.Kind==ToyBall){if(!Out)continue;const auto Q=Play(X,Time);Clay::Fair::BeachBall(Live,Q.Ball,26*X.Size,FRotator(FMath::RadiansToDegrees(-Q.Roll),X.Yaw,14),X.Seed);}
        else if(X.Kind==ToyKite)
        {
            if(!Out||S.Minute>=19*60)continue;const auto Q=Sail(X,Time);const V Hand=X.At+FRotator(0,X.Yaw,0).RotateVector(V(22,0,0))+V(0,0,112);
            {const Clay::Kit::FSkin Line(Live,ESurf::Plastic);Clay::Kit::Cord(Live,Hand,Q.At,26*Q.Up,.55,0xf4f6f6,6);}Clay::Fair::Kite(Live,Q.At,Q.Turn,X.Seed,Time);
        }
        else if(Show.Playing&&!Show.ByHand&&Show.Drive>.3)
        {
            // Somebody has brought a big ball. It hops from hand to hand over the heads of the audience.
            constexpr double Hop=1.55;const int N=FMath::FloorToInt(Time/Hop);const double T=Time/Hop-N;auto Spot=[&](int I){const P Q=Sea.Shore.Tile(190+Clay::Noise(I,X.Seed,61)*230,(Clay::Noise(I,X.Seed,62)-.5)*860);return V(Q.X*Unit,Q.Y*Unit,Clay::Roads::Relief(0).At(Q)+226);};
            Clay::Fair::BeachBall(Live,FMath::Lerp(Spot(N),Spot(N+1),T)+V(0,0,4*(130+90*Clay::Noise(N,X.Seed,63))*T*(1-T)),34,FRotator(Time*150,Time*70,0),X.Seed);
        }
    }
}
void UIslandFair::Report()const
{
    UE_LOG(LogTideIsland,Display,TEXT("FAIR COST %.3f ms per frame scenery, %.3f people. Festival %d phase %d, %d pieces, %d of %d people drawn"),Took,Acting,Now.Festival,Now.Phase,Pieces.Num(),Drawn,Parts.Num());
}
#if TIDE_TOOLS
static FAutoConsoleCommandWithWorld GFairCost(TEXT("Tide.FairCost"),TEXT("What the festival costs, into the log."),FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){for(TActorIterator<ACoastalScene> It(World);It;++It)if(It->Fair)It->Fair->Report();}));
#endif
