#include "CoastalScene.h"
#include "HarborIntro.h"
#include "HarborNight.h"
#include "IslandCaptain.h"
#include "IslandClay.h"
#include "IslandClimate.h"
#include "IslandFx.h"
#include "IslandInside.h"
#include "IslandMood.h"
#include "IslandStorm.h"
#if __has_include("IslandBuildKit.h")
#include "IslandBuildKit.h" // kit buildings say themselves where they shine
#include "IslandCommunityArt.h"
#define TIDE_KIT_LAMPS 1
#else
#define TIDE_KIT_LAMPS 0
#endif
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

// Sun, sky, clouds, lamps and the time-of-day mood. The colours themselves live in IslandMood.cpp.
using namespace Tide;
using namespace Tide::Clay;

namespace
{
constexpr int LampCount=18,ShadowLamps=4; // the first few lamps cast shadows
constexpr double CloudScale=.00014;
// Where a finished building shines after dark, in its own frame (fronts face -X).
struct FShine{int Kind;V At;C Tint;float Power,Range,Pool;};
const FShine Shines[]=
{
    {Lamp,{-165,135,164},0xfff1da,.8f,1000,470},
    {Market,{-226,20,128},0xe6f6ff,1.f,760,350},{Bakery,{-215,30,120},0xffc477,.8f,680,300},{Cafe,{-215,-20,120},0xffb464,.9f,700,310},
    {JuiceBar,{-215,0,132},0xff74b8,.9f,700,310},{Creamery,{-215,0,126},0x8fe4ff,.7f,660,280},{Kitchen,{-215,0,132},0xff7d4a,1.f,740,330},
    {Fishery,{-215,0,126},0xcfeaff,.7f,680,280},{Home,{-205,40,112},0xffc27c,.55f,560,230},{Apt,{-215,0,118},0xffd9a2,.7f,640,270},
    {Inn,{-215,0,126},0xffae6e,.85f,700,300},{Hall,{-215,0,132},0xfff0d2,.7f,680,280},{School,{-215,0,120},0xe2f0ff,.45f,600,230},
    {Clinic,{-215,0,124},0xd6fbf0,.7f,660,270},{Museum,{-215,0,130},0xa9c8ff,.7f,680,280},{Station,{-200,0,132},0xd6ecff,.9f,760,330},
    {Stop,{-150,120,170},0xe2f2ff,.7f,680,300},{Pier,{-150,130,130},0xffd49a,.6f,620,260},{Camp,{-60,0,60},0xff9446,.9f,620,280},
    {Fountain,{0,0,80},0x66dcff,.6f,560,260},{Beach,{0,0,120},0xffcf8a,.5f,560,240},{Park,{-120,120,130},0xffe2b0,.5f,600,250},
    {Beacon,{-150,0,110},0xfff0cc,.6f,640,260},{Warehouse,{-215,0,140},0xe8f2ff,.4f,560,210},{Workshop,{-215,0,130},0xffdca8,.4f,560,210},
};
// Bulbs are nearly white, neon keeps its hue. The luminance stays, so no tint is brighter than another.
FLinearColor LampTint(C Tint)
{
    const auto Paint=RGB(Tint);const float Y=Paint.GetLuminance();
    const FLinearColor White(Y,Y,Y);
    return White+(Paint-White)*(Paint.R>=Paint.G&&Paint.G>=Paint.B?.50f:.80f);
}
struct FSpot{int Id=0,Kind=-1;V At=V::ZeroVector,Foot=V::ZeroVector;C Tint=0;float Power=0,Range=0,Pool=0;};
void ListSpots(const FSim& Sim,int Island,TArray<FSpot>& Out)
{
    Out.Reset();
    auto All=Sim.Here().Places;All.Append(Landmarks(Sim,Island)); // joint projects shine like buildings
    for(const auto& B:All)if(B.Ready()&&B.Online)
    {
        const FRotator Turn(0,B.Turn*90.,0);
        const V Base=B.Kind<CountKinds?LotRoot(Island,B).GetLocation():WorldAt(Island,Pt(B.Cell),2);
#if TIDE_KIT_LAMPS
        if(const auto* Life=Kit::LifeOf(B);Life&&!Life->Lamps.IsEmpty())
        {
            int Index=0;
            for(const auto& Bulb:Life->Lamps)
            {
                // The light stands a step in front of its fixture, so that it washes the facade as well as the pavement.
                const V Out0=V(Bulb.At.X,Bulb.At.Y,0).GetSafeNormal()*45.;
                const float Power=float(FMath::Clamp(Bulb.Power,.2,1.4));
                Out.Add({B.Id*16+FMath::Min(Index++,15),B.Kind,Base+Turn.RotateVector(Bulb.At+Out0*2.2),Base+Turn.RotateVector(V(Bulb.At.X,Bulb.At.Y,0)+Out0),Bulb.Paint,Power,560.f+Power*300.f,190.f+Power*170.f});
            }
            continue;
        }
#endif
        for(const auto& Look:Shines)if(Look.Kind==B.Kind)
        {
            const V Reach=B.Kind==Lamp||B.Kind==Fountain||B.Kind==Camp?V::ZeroVector:V(-45,0,0);
            Out.Add({B.Id*16,B.Kind,Base+Turn.RotateVector(Look.At+Reach*2.2),Base+Turn.RotateVector(V(Look.At.X,Look.At.Y,0)+Reach),Look.Tint,Look.Power,Look.Range,Look.Pool});
            break;
        }
    }
}
// A soft round patch that brightens the ground under a lamp, draped over the terrain.
void LightPool(Batch& B,int Island,const V& At,double Radius,C Tint,double Strength)
{
    const auto Paint=LampTint(Tint);
    auto Add=[&](double R,double A)
    {
        const P Q=P(At.X+FMath::Cos(A)*R*Radius,At.Y+FMath::Sin(A)*R*Radius)/Unit;
        const int I=B.Vertex(WorldAt(Island,Q,13),V::UpVector,0xffffff,P(FMath::Cos(A)*R,FMath::Sin(A)*R));
        B.Col[I]=Paint.ToFColor(false);B.Col[I].A=uint8(FMath::Clamp(Strength,0.,1.)*255.);
        return I;
    };
    constexpr int Around=18;const double Rings[]={.36,.7,1.};
    const int Mid=Add(0,0);int Before=0;
    for(int Ring=0;Ring<3;++Ring)
    {
        const int First=B.Pos.Num();
        for(int I=0;I<Around;++I)Add(Rings[Ring],I*2.*PI/Around);
        for(int I=0;I<Around;++I)
        {
            const int J=(I+1)%Around;
            if(!Ring)B.TriangleIndex(Mid,First+I,First+J);
            else{B.TriangleIndex(Before+I,First+I,First+J);B.TriangleIndex(Before+I,First+J,Before+J);}
        }
        Before=First;
    }
}
}
struct FIslandLight
{
    struct FSlot{int Id=0;float Level=0;FSpot Spot;};
    FMood Now=MoodAt(10,0,Sunny);
    TArray<FSlot> Slots;
    TArray<FSpot> Spots,Guests;
    FVector2D Cloud=FVector2D(3100,-1700);
    double Gust=0,Blur=0;
    float Range=0,Soft=0;
    int Splits=0;
    uint32 PoolKey=MAX_uint32;
    int Tower=0;
    bool Menu=false,Fresh=true,Bright=false;     // Bright: daylight for the drawing board
    float Turning=0;                             // seconds left of the quick change to or from it
};

void ACoastalScene::SetupLight()
{
    LightState=MakeShared<FIslandLight>();
    auto Material=[&](const TCHAR* Name)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/%s.%s"),Name,Name));
        return UMaterialInstanceDynamic::Create(M?M:UMaterial::GetDefaultMaterial(MD_Surface),this);
    };
    AirPass=Material(TEXT("M_Air"));FinishPass=Material(TEXT("M_Finish"));
    SkyMaterial=Material(TEXT("M_Sky"));BeamMaterial=Material(TEXT("M_Beam"));PoolMaterial=Material(TEXT("M_Pool"));
    PaneMaterial=Material(TEXT("M_Lantern"));
    MoodValues=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Materials/MPC_Mood.MPC_Mood"));
    Glass->SetScalarParameterValue(TEXT("Opacity"),.39f);

    PaintedSky=NewObject<UIslandSky>(this,TEXT("PaintedSky"));
    PaintedSky->SetupAttachment(RootComponent);PaintedSky->Prepare();PaintedSky->RegisterComponent();

    Sun=GetWorld()->SpawnActor<ADirectionalLight>(V::ZeroVector,FRotator(-44,-19,0));
    auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Key->SetMobility(EComponentMobility::Movable);
    Key->SetCastShadows(true);
    Key->SetDynamicShadowCascades(1);
    Key->SetLightSourceAngle(1.1f);
    Key->ShadowBias=.42f;Key->ShadowSlopeBias=.6f;
    Key->ContactShadowLength=.022f;
    Key->ForwardShadingPriority=1;
    for(int I=0;I<LampCount;++I)
    {
        auto* Bulb=NewObject<UPointLightComponent>(this);
        Bulb->SetupAttachment(RootComponent);
        Bulb->SetVisibility(false);Bulb->SetCastShadows(I<ShadowLamps);Bulb->ShadowResolutionScale=.6f;Bulb->ContactShadowLength=I<ShadowLamps?0.f:.05f;
        // A soft falloff of its own: inverse square burns the wall behind the fixture and leaves the street dark.
        Bulb->IntensityUnits=ELightUnits::Unitless;Bulb->bUseInverseSquaredFalloff=false;Bulb->LightFalloffExponent=3.f;
        Bulb->SourceRadius=9;Bulb->SoftSourceRadius=26;
        Bulb->SetAttenuationRadius(800.f);Bulb->RegisterComponent();
        Lamps.Add(Bulb);
    }
    LightState->Slots.SetNum(LampCount);
    Candle=NewObject<UPointLightComponent>(this,TEXT("Candle"));
    Candle->SetupAttachment(RootComponent);Candle->SetVisibility(false);Candle->SetCastShadows(false);
    Candle->IntensityUnits=ELightUnits::Candelas;Candle->SourceRadius=60;Candle->SoftSourceRadius=90;Candle->SpecularScale=.15f;
    Candle->SetLightColor(FLinearColor(1.f,.84f,.66f));Candle->SetAttenuationRadius(980.f);Candle->RegisterComponent();

    // The dome follows the camera and only draws when the lens can see above the horizon.
    DomeLayer=MakeLayer(TEXT("SkyDome"));
    Batch Dome;Dome.Set(V::ZeroVector);Dome.Oval(V::ZeroVector,V(300000),0xffffff,40,24);
    Dome.Bake(DomeLayer,SkyMaterial,0,false);DomeLayer->SetVisibility(false);
    PoolLayer=MakeLayer(TEXT("LampPools"));GuestPools=MakeLayer(TEXT("GuestPools"));
    BeamLayer=MakeLayer(TEXT("Beam"));
    Batch Beam;Beam.RawUV=true;Beam.Set(V::ZeroVector);
    for(int Way:{-1,1})for(int Blade=0;Blade<3;++Blade)
    {
        const FQuat Roll(V::ForwardVector,Blade*PI/3.);const V Flip(Way,Way,1);
        int Last=0;
        for(int Step=0;Step<=12;++Step) // short pieces with a middle row, one long trapezoid would shear the glow
        {
            const double Along=Step/12.,Half=FMath::Lerp(30.,620.,Along);
            const int First=Beam.Pos.Num();
            for(int Row=-1;Row<=1;++Row)Beam.Vertex(Roll.RotateVector(V(Along*5600.,Row*Half,0))*Flip,V::UpVector,0xfff2cf,{Along,double(Row)});
            if(Step)for(int Row=0;Row<2;++Row){Beam.TriangleIndex(Last+Row,Last+Row+1,First+Row+1);Beam.TriangleIndex(Last+Row,First+Row+1,First+Row);}
            Last=First;
        }
    }
    Beam.Bake(BeamLayer,BeamMaterial,0,false);BeamLayer->SetVisibility(false);
}
// The typhoon has skies of its own. The weather in the simulation only knows wind and showers.
static int SkyNow(const FTISession& S)
{
    if(S.Local==0&&StormEye(S))return EyeSky;
    if(S.Local==0&&StormIndoors(S)&&S.Weather==Gale)return StormSky;
    if(S.Local==0&&S.Storm.Phase==StormWatch&&S.Day==S.Storm.Lands-1&&S.Weather==Cloudy&&S.Minute>=16*60)return EveSky;
    return S.Weather;
}
// The light of this hour. A shower of the wet season shuts the sky for as long as it pours and leaves everything washed and shining.
static FMood MoodNow(const FTISession& S,double Hour)
{
    const int Sky0=SkyNow(S);if(Sky0!=Showers)return MoodAt(Hour,S.Season(),Sky0);
    const auto Q=ShowerAt(S,Hour*60.);const FMood Grey=MoodAt(Hour,S.Season(),Showers);if(S.Term()<2)return Grey;
    FMood M=Blend(MoodAt(Hour,S.Season(),Sunny),Grey,float(Q.Cloud));M.Wet=float(Q.Wet);M.Rain=float(Q.Rain);
    M.Gain.A+=float(.05*Q.Wet*(1.-Q.Cloud));M.Sea.A+=float(.25*Q.Wet*(1.-Q.Cloud));M.Mist=FMath::Max(M.Mist,float(.10*Q.Steam));return M;
}
void ACoastalScene::Light(const Tide::FSim& Sim,float Dt,bool Menu,bool Plan)
{
    auto& State=*LightState;
    const auto& S=Sim.S;
    LightTick+=Dt;
    if(const double Hour=Harbor::FilmHour();Hour>=0&&!Menu)      // the opening film turns the clock itself
    {
        State.Now=MoodNow(S,Hour);Harbor::FilmGrade(State.Now);State.Fresh=State.Menu;State.Menu=false;LastMinute=S.Minute;LightTick=0;ApplyMood(State.Now);return;
    }
    if(const double Turn=Harbor::NightTurn();Turn>=0&&!Menu)     // the seconds between two days: dark, and then the first light
    {
        State.Now=Blend(MoodAt(21.9,S.Season(),SkyNow(S)),MoodAt(FMath::Lerp(4.6,6.,Turn),S.Season(),SkyNow(S)),float(FMath::SmoothStep(.4,1.,Turn)));
        State.Fresh=State.Menu;State.Menu=false;LastMinute=S.Minute;LightTick=0;ApplyMood(State.Now);return;
    }
    const int Minute=Menu?16*60+12:S.Minute;
    // A new island, a loaded town or a skipped evening changes the light at once. Everything else drifts.
    const bool Jump=LastMinute<0||FMath::Abs(Minute-LastMinute)>25||Menu!=State.Menu;
    if(!Jump&&LightTick<(State.Turning>0||(Plan&&!State.Bright)?.03f:.09f))return;
    // Whoever plans a house after dark or in the rain gets a drawing board in daylight, and the evening back when they are done.
    FMood Goal=Menu?MoodAt(Minute/60.,S.Season(),Sunny):MoodNow(S,Minute/60.);
    const bool Bright=Plan&&!Menu&&(Goal.Night>.12f||Goal.Rain>.05f||SkyNow(S)!=S.Weather);if(Bright)Goal=MoodAt(14.4,S.Season(),Sunny);
    if(Bright!=State.Bright){State.Bright=Bright;State.Turning=1.6f;}State.Turning=FMath::Max(0.f,State.Turning-float(LightTick));
    State.Now=Jump?Goal:Blend(State.Now,Goal,1.f-FMath::Exp(-float(LightTick)*(State.Turning>0?6.5f:1.7f)));
    if(Jump)State.Fresh=true;
    State.Menu=Menu;LastMinute=Minute;LightTick=0;
    ApplyMood(State.Now);
}
void ACoastalScene::ApplyMood(const Tide::FMood& M)
{
    auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    const float Peak=FMath::Max3(M.Key.R,M.Key.G,FMath::Max(M.Key.B,1e-4f));
    Sun->SetActorRotation((-M.Toward).Rotation());
    Key->SetIntensity(Peak*float(PI));Key->SetLightColor(M.Key/Peak);
    if(FMath::Abs(M.Soft-LightState->Soft)>.25f){LightState->Soft=M.Soft;Key->SetLightSourceAngle(M.Soft);}
    PaintedSky->Paint(M);
    FinishPass->SetScalarParameterValue(TEXT("Streaks"),M.Rain>.01f?M.Rain*.55f:0.f);FinishPass->SetScalarParameterValue(TEXT("Slant"),FMath::Clamp((M.Wind-1.2f)/1.4f,0.f,1.f));
    if(auto* Values=MoodValues?GetWorld()->GetParameterCollectionInstance(MoodValues):nullptr)
    {
        auto Put=[&](const TCHAR* Name,FLinearColor Value,float Alpha){Value.A=Alpha;Values->SetVectorParameterValue(Name,Value);};
        Put(TEXT("KeyDir"),FLinearColor(M.Toward),float(M.Toward.Z));
        Put(TEXT("Key"),M.Key,M.Sun);Put(TEXT("Top"),M.Top,M.Night);Put(TEXT("Side"),M.Side,M.Wet);Put(TEXT("Under"),M.Under,Fx?Fx->Flood:0.f);
        Put(TEXT("Haze"),M.Haze,M.Haze.A);Put(TEXT("Glare"),M.Glare,M.Glare.A);Put(TEXT("Zenith"),M.Zenith,M.Zenith.A);
        Put(TEXT("CloudShade"),M.Shade,M.Shade.A);Put(TEXT("Sea"),M.Sea,M.Sea.A);
    }
    FinishPass->SetVectorParameterValue(TEXT("Gain"),M.Gain);FinishPass->SetVectorParameterValue(TEXT("Lift"),M.Lift);
    FinishPass->SetScalarParameterValue(TEXT("Night"),M.Night);FinishPass->SetScalarParameterValue(TEXT("Punch"),M.Punch);
    Base->SetScalarParameterValue(TEXT("Wind"),M.Wind);
    Sea->SetScalarParameterValue(TEXT("Sun"),1.f);
    Sea->SetVectorParameterValue(TEXT("Mood"),M.Sea);
    Glow->SetScalarParameterValue(TEXT("Ambient"),FMath::Lerp(1.12f,1.3f,M.Night));
    Glass->SetScalarParameterValue(TEXT("Ambient"),FMath::Lerp(1.2f,.55f,M.Night));
    PaneMaterial->SetScalarParameterValue(TEXT("Ambient"),FMath::Lerp(1.1f,1.9f,M.Night));
    PoolMaterial->SetScalarParameterValue(TEXT("Amount"),M.Lamps*FMath::Lerp(.35f,1.f,M.Night)*(Fx?Fx->Grid:1.f));
}
// Follows the camera every frame: shadow range, haze distance, clouds, sky and the finishing passes.
void ACoastalScene::DressLens(AIslandCaptain& Captain,float Dt)
{
    auto& State=*LightState;const auto& M=State.Now;
    auto* Lens=Captain.Lens.Get();
    if(Lens->PostProcessSettings.WeightedBlendables.Array.IsEmpty())
    {
        Lens->PostProcessSettings.AddBlendable(AirPass,1.f);Lens->PostProcessSettings.AddBlendable(FinishPass,1.f);
    }
    const FVector2D Blow=Fx?Fx->Way():FVector2D(.9,.436);FinishPass->SetScalarParameterValue(TEXT("Vignette"),.09f+(Fx?float(Fx->Gloom()):0.f));const float Blowing=Fx?float(Fx->Gusting()):1.f;
    if(Blowing!=1.f)Base->SetScalarParameterValue(TEXT("Wind"),M.Wind*Blowing);
    State.Gust+=Dt*(260.+M.Wind*420.);State.Cloud+=Blow*double(Dt)*(60.+M.Wind*200.);
    if(auto* Values=MoodValues?GetWorld()->GetParameterCollectionInstance(MoodValues):nullptr)
    {
        const double Clock=State.Menu?LastMinute:Captain.Game.S.Minute+Captain.ClockDelta;
        Values->SetVectorParameterValue(TEXT("Focus"),FLinearColor(float(Captain.LookAt.X),float(Captain.LookAt.Y),float(Captain.LookAt.Z),float(Captain.LensReach)));
        Values->SetVectorParameterValue(TEXT("Wind"),FLinearColor(float(Blow.X),float(Blow.Y),M.Wind*Blowing,float(FMath::Fmod(State.Gust,1.e6))));
        Values->SetVectorParameterValue(TEXT("Cloud"),FLinearColor(float(State.Cloud.X),float(State.Cloud.Y),float(CloudScale),M.Cover));
        Values->SetVectorParameterValue(TEXT("Air"),FLinearColor(M.Mist,Captain.Subtle?0.f:M.Heat,M.Rain,float(Clock-DayStart)));
    }
    const FVector Eye=Lens->GetComponentLocation();
    const double Tall=FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView*.5))*9./16.));
    const double Lowest=-Lens->GetComponentRotation().Pitch-Tall; // how far the top edge of the picture looks below the horizon
    double Far=Lowest>2.?FMath::Max(Eye.Z,60.)/FMath::Sin(FMath::DegreesToRadians(Lowest))+400.:Captain.LensReach*3.2;
    Far=FMath::Clamp(Far,1500.,Captain.LensReach*3.2);if(const double Shade=Harbor::FilmShade();Shade>0)Far=Shade;
    const float Range=float(FMath::Pow(1.09,FMath::CeilToDouble(FMath::LogX(1.09,Far))));
    const int Splits=Lowest>15.?1:2;
    if(Range!=State.Range||Splits!=State.Splits)
    {
        auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        State.Range=Range;State.Splits=Splits;
        Key->SetDynamicShadowDistanceMovableLight(Range);Key->SetDynamicShadowCascades(Splits);
    }
    // Conversations and the title get a shallow focus. Play stays sharp from edge to edge.
    const bool Portrait=Captain.Page==EPage::Chat||Captain.Page==EPage::Regular||Captain.Page==EPage::Person||Captain.Page==EPage::StoryReward;
    const double Wanted=Portrait?17.:State.Menu?20.:0.;
    State.Blur=FMath::Abs(State.Blur-Wanted)<.05?Wanted:FMath::Lerp(State.Blur,Wanted,1.-FMath::Exp(-Dt*5.));
    auto& Picture=Lens->PostProcessSettings;
    Picture.bOverride_DepthOfFieldFocalDistance=Picture.bOverride_DepthOfFieldFstop=Picture.bOverride_DepthOfFieldSensorWidth=true;
    Picture.DepthOfFieldFocalDistance=State.Blur>.4?float(Captain.LensReach):0.f;
    Picture.DepthOfFieldFstop=1.4f;
    // Wet ground and dark glass mirror the lights of the street.
    const float Polish=FMath::Clamp(FMath::Max(M.Wet,(M.Night-.3f)*1.2f),0.f,1.f);
    Picture.bOverride_ReflectionMethod=Picture.bOverride_ScreenSpaceReflectionIntensity=Picture.bOverride_ScreenSpaceReflectionQuality=Picture.bOverride_ScreenSpaceReflectionMaxRoughness=true;
    Picture.ReflectionMethod=Polish>.02f?EReflectionMethod::ScreenSpace:EReflectionMethod::None;
    Picture.ScreenSpaceReflectionIntensity=100.f*Polish;Picture.ScreenSpaceReflectionQuality=60.f;Picture.ScreenSpaceReflectionMaxRoughness=.55f;
    // A low warm fill from beside the lens keeps faces readable when somebody talks after dark.
    const float Near=float(1.-FMath::SmoothStep(2600.,5200.,Captain.LensReach))*(Portrait?1.f:.55f);
    const float Dim=FMath::Clamp(M.Night*1.05f+(M.Wet>.5f?.15f:0.f),0.f,1.f);
    Candle->SetVisibility(Near*Dim>.02f&&!State.Menu);
    if(Candle->IsVisible())
    {
        const FVector Back=(Eye-Captain.LookAt).GetSafeNormal(),Aside=Lens->GetRightVector();
        Candle->SetWorldLocation(Captain.LookAt+Back*430.+Aside*170.+FVector(0,0,90));
        Candle->SetIntensity(4.6f*Near*Dim);
    }
    const double Slope=FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView*.5));
    Picture.DepthOfFieldSensorWidth=float(FMath::Clamp(State.Blur*4.*Slope*Slope*1.4*Captain.LensReach*10./1600.,1.,4000.));
    DomeLayer->SetVisibility(Lowest<9.);
    DomeLayer->SetWorldLocation(FVector(Eye.X,Eye.Y,0));
    // Real clouds only when the player looks down from high above them.
    const double High=FMath::SmoothStep(14500.,23000.,Captain.LensReach)*FMath::SmoothStep(20.,32.,Lowest)*(Captain.Page==EPage::Map?0.:1.);
    CloudLayer->SetVisibility(High>.01);
    CloudMaterial->SetScalarParameterValue(TEXT("Opacity"),float(High*(.55+.4*M.Cover)));
}
// Plain bright light for portraits, thumbnails and item sprites.
void ACoastalScene::Studio(bool On,float Range)
{
    auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Key->SetDynamicShadowDistanceMovableLight(On?Range:LightState->Range);Key->SetDynamicShadowCascades(On?1:LightState->Splits);Key->SetShadowAmount(1.f);
    Base->SetScalarParameterValue(TEXT("Grit"),On?.25f:1.f);
    AirPass->SetScalarParameterValue(TEXT("Studio"),On?1.f:0.f);FinishPass->SetScalarParameterValue(TEXT("Studio"),On?1.f:0.f);
    ApplyMood(On?StudioMood():LightState->Now);
}
// Review board: one panel, one floor slab and one ball for every ESurf. Reel stage "surfaces".
void ACoastalScene::ShowSurfaces(bool On)
{
    if(!SampleLayer)
    {
        if(!On)return;
        SampleLayer=MakeLayer(TEXT("Surfaces"));
        const C Tints[]={0xf4f2ec,0xb07a48,0xa9a49a,0xe0483a,0xb9c2c8,0x6fa54a,0x8a6a4c,0xf0c49a,0x3f7f9c,0xb5543c,0xd9b766,0x4a352c,0xe8dcc8,0xff4f9a,0x3c7f96,0x4a4e54,0x14305c,0xf0b13a,0xc4c6c4,0x2e78c7};
        Batch Samples;
        for(int I=0;I<int(ESurf::Count);++I)
        {
            const int Row=I/7,Column=I%7;
            Samples.Set(WorldAt(Island,P(6.+Row*1.15,(Column-3)*.62),2));
            Samples.Surf=ESurf(I);const C Tint=Tints[I%UE_ARRAY_COUNT(Tints)];
            Samples.Box({60,0,150},{34,272,290},Tint);
            Samples.Box({-70,0,8},{210,272,16},Tint);
            Samples.Oval({-80,64,72},{52,52,52},Tint,28,16);
            Samples.Tube({-60,-76,16},{-60,-76,150},30,30,Tint,20);
        }
        // A piece of street with painted lines and two lit signs, to judge wet nights.
        Samples.Set(WorldAt(Island,P(4.9,0),2));Samples.Surf=ESurf::Asphalt;
        Samples.Box({0,0,5},{430,2300,10},0x4a4e54);
        for(int I=-5;I<=5;++I)Samples.Box({0,I*200.,10.6},{9,96,1},0xf4f2ec);
        for(int I=-4;I<=4;++I)Samples.Box({I*46.,-620,10.7},{25,210,1},0xf4f2ec);
        Samples.Surf=ESurf::Metal;for(int Side:{-1,1})Samples.Tube({255,Side*520.,0},{255,Side*520.,210},7,7,0x8b949a,10);
        Samples.Surf=ESurf::Glow;Samples.Box({244,-520,215},{14,190,64},0xff3f86);Samples.Box({244,520,215},{14,190,64},0x35e0ff);
        Samples.Surf=ESurf::Plastic;Samples.Box({140,40,40},{70,70,70},0xf4f2ec);
        Samples.Occlude(.6);
        Samples.Bake(SampleLayer,Base,0,true);
    }
    SampleLayer->SetVisibility(On);
}
void ACoastalScene::BuildClouds()
{
    Batch Clouds;Clouds.Set(V::ZeroVector);Clouds.Reserve(16000);
    // Heaped clouds in a loose ring around the island, so they frame a high view and never cover the town.
    for(int I=0;I<9;++I)
    {
        const double A=I*2.*PI/9.+Noise(I,1,77)*.5,R=19.+Noise(I,2,77)*9.;
        const V At=WorldAt(Island,P(6.+FMath::Cos(A)*R,FMath::Sin(A)*R),2100.+Noise(I,3,77)*800.);
        const double Size=.8+Noise(I,4,77)*.7,Turn=Noise(I,5,77)*PI;
        for(int J=0;J<13;++J)
        {
            const double Along=(J-6.)/6.,Fat=1.-Along*Along*.72;
            const V Offset(FMath::Cos(Turn)*Along*820.+(Noise(I,J,31)-.5)*260.,FMath::Sin(Turn)*Along*820.+(Noise(I,J,32)-.5)*260.,Noise(I,J,33)*170.*Fat);
            const double Puff=(230.+Noise(I,J,34)*150.)*(.45+.55*Fat);
            Clouds.Oval(At+Offset*Size,V(Puff*1.15,Puff*1.1,Puff*.62)*Size,0xffffff,14,8,.05);
        }
    }
    Clouds.Bake(CloudLayer,CloudMaterial,0,false);
}

void ACoastalScene::AnimateLamps(AIslandCaptain& Captain)
{
    auto& G=Captain.Game;
    LightTown(Captain);
    // Windows and signs need nothing here: ESurf::Glass and ESurf::Glow light themselves after dark.
    Batch LampsGlow;LampsGlow.Deform=true;LampsGlow.Reserve(2000);
    const bool Night=Captain.IsPlaying&&LightState->Now.Lamps>.02f;
    if(Night)for(auto& B:G.Here().Places)if(B.Ready()&&B.Online&&!Tide::Inside::Bare(B.Id))
    {
        LampsGlow.Set(LotRoot(Island,B).GetLocation(),B.Turn*90.);
#if TIDE_KIT_LAMPS
        if(Kit::LifeOf(B)){if(!Fx||Fx->Grid>.1f)Kit::DrawBlinks(LampsGlow,B,WorldTime);continue;}
#endif
        if(B.Kind==Lamp)LampsGlow.Oval({-165,135,197},{9,9,12},0xfff0d2,8,5);
        if(B.Kind==Beacon)
        {
            LampsGlow.Drum({0,0,589},63,63,72,0xfff0c4,12);
            continue;
        }
    }
    if(Night)for(const auto& B:Landmarks(G,Island))if(B.Ready()){LampsGlow.Set(WorldAt(Island,Pt(B.Cell),2));Kit::DrawBlinks(LampsGlow,B,WorldTime);}
    LampsGlow.Bake(LightsLayer,PaneMaterial,0,false);
}
// A light owned by somebody else: a food cart, a boat lantern, headlights, a string of festival bulbs.
// Call it every time the owner animates. Id must be stable and above one million, Pool 0 leaves the ground alone.
void ACoastalScene::Shine(int Id,const FVector& At,uint32 Tint,float Power,float Range,float Pool)
{
    LightState->Guests.Add({Id,-1,At,At,Tint,Power,Range,Pool});
}
// Pools of light under every lamp, real lights for the best ones in view, and the lighthouse beam.
void ACoastalScene::LightTown(AIslandCaptain& Captain)
{
    auto& State=*LightState;const auto& M=State.Now;
    const bool On=Captain.IsPlaying&&M.Lamps>.02f;
    const uint32 Key=HashCombine(uint32(Island*977+Revision),uint32(SceneRevision));
    if(Key!=State.PoolKey)
    {
        State.PoolKey=Key;ListSpots(Captain.Game,Island,State.Spots);
        Batch Pools;Pools.RawUV=true;Pools.Set(V::ZeroVector);
        for(const auto& Spot:State.Spots)LightPool(Pools,Island,Spot.Foot,Spot.Pool,Spot.Tint,.34+.42*Spot.Power);
        Pools.Bake(PoolLayer,PoolMaterial,0,false);
        State.Tower=0;for(const auto& B:Captain.Game.Here().Places)if(B.Kind==Beacon&&B.Ready()&&B.Online)State.Tower=B.Id;
    }
    PoolLayer->SetVisibility(On);
    const bool Company=On&&!State.Guests.IsEmpty();
    GuestPools->SetVisibility(Company);
    if(Company)
    {
        Batch Pools;Pools.RawUV=true;Pools.Deform=true;Pools.Set(V::ZeroVector);
        for(const auto& Spot:State.Guests)if(Spot.Pool>1)LightPool(Pools,Island,Spot.Foot,Spot.Pool,Spot.Tint,.34+.42*Spot.Power);
        Pools.Bake(GuestPools,PoolMaterial,0,false);
    }
    if(SampleLayer&&SampleLayer->IsVisible())
    {
        Shine(2000001,WorldAt(Island,P(5.32,-1.04),190),0xff5a96,1.f,820);Shine(2000002,WorldAt(Island,P(5.32,1.04),190),0x59e2ff,1.f,820);
        Shine(2000003,WorldAt(Island,P(5.1,0),300),0xfff1da,1.2f,900);
    }
    TArray<FSpot> All;if(!Fx||Fx->Grid>.1f)All=State.Spots;All.Append(State.Guests);State.Guests.Reset();   // without power only what brings its own light
    const auto* Tower=State.Tower?Captain.Game.Here().ById(State.Tower):nullptr;
    BeamLayer->SetVisibility(On&&Tower!=nullptr);
    if(On&&Tower)
    {
        V Lantern(0,0,625);
#if TIDE_KIT_LAMPS
        if(const auto* Life=Kit::LifeOf(*Tower))for(const auto& Bulb:Life->Lamps)if(Bulb.At.Z>400)Lantern=Bulb.At;
#endif
        BeamLayer->SetWorldLocationAndRotation(WorldAt(Island,Pt(Tower->Cell),2)+FRotator(0,Tower->Turn*90.,0).RotateVector(Lantern),FRotator(-3.2,FMath::Fmod(WorldTime*(Captain.Subtle?7.:15.),360.),0));
        BeamMaterial->SetScalarParameterValue(TEXT("Amount"),M.Lamps*FMath::Lerp(.05f,.26f,M.Night));
    }
    // Pick the lamps nearest to where the player looks. A lamp fades out before its light moves elsewhere.
    TArray<TPair<double,int>> Best;
    if(On)for(int I=0;I<All.Num();++I)
    {
        const auto& Spot=All[I];
        const double Away=FVector::Dist2D(Spot.At,Captain.LookAt)/FMath::Max(1.,Captain.LensReach);
        if(Away<1.1)Best.Add({Away-Spot.Power*.16,I});
    }
    Best.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
    if(Best.Num()>LampCount)Best.SetNum(LampCount);
    TArray<int> Wanted;for(const auto& Row:Best)Wanted.Add(Row.Value);
    if(State.Fresh)for(auto& Slot:State.Slots){Slot.Id=0;Slot.Level=0;}
    for(auto& Slot:State.Slots)
    {
        const int Found=Wanted.IndexOfByPredicate([&](int I){return All[I].Id==Slot.Id;});
        const bool Keep=Slot.Id&&Found!=INDEX_NONE;
        if(Keep){Slot.Spot=All[Wanted[Found]];Wanted.RemoveAt(Found);}
        Slot.Level=FMath::Clamp(Slot.Level+(Keep?.09f:-.12f),0.f,1.f);
        if(!Keep&&Slot.Level<=0)Slot.Id=0;
    }
    for(int I=0;I<LampCount;++I)
    {
        auto& Slot=State.Slots[I];auto* Bulb=Lamps[I].Get();
        if(!Slot.Id&&!Wanted.IsEmpty()){Slot.Spot=All[Wanted[0]];Slot.Id=Slot.Spot.Id;Slot.Level=State.Fresh?1.f:.05f;Wanted.RemoveAt(0);}
        const bool Shine=On&&Slot.Id&&Slot.Level>0;
        Bulb->SetVisibility(Shine);
        if(!Shine)continue;
        const auto& Look=Slot.Spot;
        const double Fire=Look.Kind==Camp?.82+.18*FMath::Sin(WorldTime*9.+FMath::Sin(WorldTime*23.)):1.;
        Bulb->SetWorldLocation(Slot.Spot.At);
        Bulb->SetLightColor(LampTint(Look.Tint));Bulb->SetAttenuationRadius(Look.Range);
        Bulb->SetIntensity(float(PI*1.15*Look.Power*Slot.Level*M.Lamps*FMath::Lerp(.35f,1.f,M.Night)*Fire*(Fx&&Slot.Id<1000000?Fx->Grid:1.f)));
    }
    State.Fresh=false;
}
