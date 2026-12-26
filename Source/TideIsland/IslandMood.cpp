#include "IslandMood.h"
#include "IslandData.h"
#include "Engine/TextureCube.h"
#include "SceneProxies/SkyLightSceneProxy.h"
#include "RenderingThread.h"
#include "HAL/IConsoleManager.h"

// The colour script of the day.
namespace Tide
{
namespace
{
using L=FLinearColor;
struct FHour
{
    double Hour,Height,Yaw;           // key light height in degrees and the direction it travels
    L Key,Top,Side,Under,Glow,Haze,Glare,Zenith,Sea,Lift,Gain;
    float Mist,Lamps,Night;
};
// Light from the right in the morning, over the viewer's shoulder at noon, from the left in the evening.
// The moon stands behind the viewer's right shoulder: fronts are lit and walls get a neutral glow from the town.
const FHour Hours[]=
{
    { 5.9, 7,-76,{1.45f,1.04f, .70f},{ .36f, .43f, .57f},{ .42f, .42f, .51f},{ .24f, .21f, .20f},{ .24f, .14f, .05f},{1.00f, .90f, .80f,.40f},{1.18f, .88f, .58f,.85f},{ .30f, .53f, .86f,0},{ .92f, .92f, .97f,.5f},{.004f,.007f,.016f},{1.10f,1.06f,1.02f,1.08f},.75f,.45f,.05f},
    { 6.7,17,-67,{1.50f,1.12f, .76f},{ .34f, .43f, .58f},{ .41f, .44f, .54f},{ .27f, .24f, .21f},{ .16f, .09f, .02f},{ .96f, .93f, .90f,.24f},{1.12f, .90f, .62f,.75f},{ .22f, .50f, .90f,0},{ .98f, .97f, .98f,.7f},{.003f,.006f,.014f},{1.06f,1.03f,1.01f,1.10f},.32f,.0f,0},
    { 8.0,29,-58,{1.16f, .96f, .74f},{ .36f, .45f, .60f},{ .42f, .47f, .57f},{ .28f, .26f, .22f},{ .07f, .04f, .01f},{ .82f, .92f, .98f,.18f},{1.00f, .93f, .78f,.45f},{ .18f, .47f, .90f,0},{1.f,1.f,1.f,.7f},{.003f,.006f,.012f},{1.03f,1.02f,1.02f,1.08f},.06f,0,0},
    {10.0,47,-47,{1.00f, .90f, .74f},{ .36f, .43f, .55f},{ .42f, .47f, .56f},{ .31f, .30f, .25f},{ .03f, .02f, 0},{ .75f, .89f, .99f,.13f},{ .95f, .95f, .90f,.25f},{ .14f, .43f, .90f,0},{1.f,1.f,1.f,.8f},{.003f,.005f,.010f},{1.02f,1.02f,1.02f,1.10f},0,0,0},
    {12.4,62, 14,{ .90f, .85f, .74f},{ .36f, .42f, .52f},{ .43f, .47f, .55f},{ .34f, .33f, .28f},{0,0,0},{ .74f, .89f, .99f,.12f},{ .95f, .96f, .94f,.2f},{ .13f, .42f, .90f,0},{1.f,1.f,1.f,.9f},{.003f,.005f,.009f},{1.02f,1.02f,1.02f,1.10f},0,0,0},
    {14.5,50, 60,{1.02f, .92f, .75f},{ .36f, .42f, .54f},{ .43f, .47f, .56f},{ .33f, .31f, .26f},{ .02f, .01f, 0},{ .77f, .89f, .98f,.13f},{ .98f, .95f, .86f,.3f},{ .14f, .43f, .89f,0},{1.f,1.f,1.f,.9f},{.003f,.005f,.010f},{1.02f,1.02f,1.02f,1.10f},0,0,0},
    {16.2,32, 71,{1.28f,1.00f, .70f},{ .36f, .41f, .55f},{ .43f, .44f, .54f},{ .33f, .28f, .22f},{ .08f, .04f, 0},{ .90f, .89f, .90f,.16f},{1.10f, .92f, .68f,.55f},{ .17f, .43f, .85f,0},{1.f, .98f, .97f,1.f},{.004f,.005f,.012f},{1.03f,1.01f,1.00f,1.10f},0,0,0},
    {17.4,20, 78,{2.10f,1.36f, .72f},{ .27f, .30f, .47f},{ .35f, .32f, .44f},{ .34f, .24f, .19f},{ .20f, .08f,-.02f},{1.00f, .80f, .62f,.22f},{1.32f, .82f, .44f,.85f},{ .24f, .42f, .80f,0},{1.f, .92f, .93f,1.f},{.005f,.004f,.016f},{1.05f,1.01f,.99f,1.12f},.04f,.12f,0},
    {18.1,10, 83,{2.05f,1.04f, .48f},{ .25f, .25f, .47f},{ .33f, .26f, .41f},{ .26f, .17f, .17f},{ .26f, .08f,-.02f},{1.00f, .64f, .51f,.26f},{1.42f, .70f, .36f,1.f},{ .17f, .27f, .70f,.04f},{ .92f, .74f, .85f,1.f},{.004f,.004f,.017f},{1.08f,1.02f,1.01f,1.12f},.08f,.75f,.15f},
    {18.6, 4, 86,{ .50f, .19f, .13f},{ .19f, .23f, .53f},{ .22f, .19f, .42f},{ .10f, .08f, .14f},{ .22f, .06f, .03f},{ .74f, .45f, .60f,.24f},{1.05f, .50f, .44f,1.f},{ .08f, .16f, .56f,.3f},{ .58f, .56f, .90f,.5f},{.003f,.004f,.018f},{1.09f,1.03f,1.05f,1.14f},.10f,1.f,.45f},
    {19.2,38,-52,{ .06f, .085f, .16f},{ .125f, .195f, .50f},{ .155f, .170f, .34f},{ .078f, .075f, .115f},{ .15f, .06f, .06f},{ .27f, .31f, .66f,.16f},{ .68f, .38f, .50f,.8f},{ .024f, .080f, .42f,.65f},{ .30f, .45f, .95f,.25f},{.001f,.004f,.015f},{1.16f,1.12f,1.10f,1.16f},.04f,1.f,.7f},
    {20.0,44,-52,{ .150f, .205f, .37f},{ .070f, .110f, .285f},{ .105f, .116f, .205f},{ .062f, .058f, .074f},{0,0,0},{ .085f, .16f, .45f,.20f},{ .28f, .40f, .70f,.4f},{ .007f, .026f, .18f,1},{ .17f, .29f, .69f,.35f},{.001f,.004f,.012f},{1.12f,1.10f,1.09f,1.14f},.04f,1.f,1.f},
    {21.0,48,-52,{ .165f, .225f, .39f},{ .060f, .096f, .250f},{ .094f, .104f, .180f},{ .056f, .052f, .066f},{0,0,0},{ .055f, .115f, .35f,.20f},{ .26f, .38f, .70f,.4f},{ .005f, .017f, .125f,1},{ .14f, .25f, .60f,.4f},{.001f,.004f,.012f},{1.14f,1.12f,1.11f,1.15f},.06f,1.f,1.f},
    {22.2,52,-52,{ .165f, .225f, .39f},{ .057f, .092f, .240f},{ .089f, .099f, .172f},{ .053f, .050f, .064f},{0,0,0},{ .052f, .11f, .335f,.20f},{ .26f, .38f, .70f,.4f},{ .005f, .016f, .115f,1},{ .13f, .24f, .58f,.4f},{.001f,.004f,.012f},{1.14f,1.12f,1.11f,1.15f},.10f,1.f,1.f},
};
L Tone(const L& C,double R,double G,double B,double A=1.){return L(float(C.R*R),float(C.G*G),float(C.B*B),float(C.A*A));}
L Mix(const L& A,const L& B,double T){return A+(B-A)*float(T);}
float Lum(const L& C){return C.R*.2126f+C.G*.7152f+C.B*.0722f;}
L Grey(const L& C,double Amount){const float Y=Lum(C);return Mix(C,L(Y*.95f,Y*1.f,Y*1.09f,C.A),Amount);}
FVector Toward(double Height,double Yaw){return -FRotator(-Height,Yaw,0).Vector();}
}
FMood Blend(const FMood& A,const FMood& B,float T)
{
    FMood M;
    M.Toward=FMath::Lerp(A.Toward,B.Toward,double(T)).GetSafeNormal();
    if((A.Sun>.5f)!=(B.Sun>.5f))M.Toward=B.Toward; // sun and moon swap places while neither of them shines
    M.Key=Mix(A.Key,B.Key,T);M.Top=Mix(A.Top,B.Top,T);M.Side=Mix(A.Side,B.Side,T);M.Under=Mix(A.Under,B.Under,T);
    M.Glow=Mix(A.Glow,B.Glow,T);M.Haze=Mix(A.Haze,B.Haze,T);M.Glare=Mix(A.Glare,B.Glare,T);M.Zenith=Mix(A.Zenith,B.Zenith,T);
    M.Sea=Mix(A.Sea,B.Sea,T);M.Lift=Mix(A.Lift,B.Lift,T);M.Gain=Mix(A.Gain,B.Gain,T);M.Shade=Mix(A.Shade,B.Shade,T);
    auto F=[T](float X,float Y){return X+(Y-X)*T;};
    M.Mist=F(A.Mist,B.Mist);M.Heat=F(A.Heat,B.Heat);M.Wet=F(A.Wet,B.Wet);M.Rain=F(A.Rain,B.Rain);M.Lamps=F(A.Lamps,B.Lamps);M.Night=F(A.Night,B.Night);
    M.Sun=B.Sun;M.Cover=F(A.Cover,B.Cover);M.Soft=F(A.Soft,B.Soft);M.Wind=F(A.Wind,B.Wind);M.Punch=F(A.Punch,B.Punch);
    return M;
}
FMood MoodAt(double Hour,int SeasonId,int WeatherId)
{
    constexpr double Swap=18.95; // the sun is gone and the moon is not up yet
    const int Special=WeatherId;if(Special==StormSky)WeatherId=Gale;else if(Special==EyeSky)WeatherId=Sunny;else if(Special==EveSky)WeatherId=Cloudy;
    Hour=FMath::Clamp(Hour,Hours[0].Hour,Hours[UE_ARRAY_COUNT(Hours)-1].Hour);
    int I=0;while(I+2<UE_ARRAY_COUNT(Hours)&&Hours[I+1].Hour<=Hour)++I;
    const FHour& A=Hours[I];const FHour& B=Hours[I+1];
    const double T=(Hour-A.Hour)/(B.Hour-A.Hour);
    const bool Fading=(A.Hour<Swap)!=(B.Hour<Swap),Sun=Hour<Swap;
    const double Low[]={.96,1.,.90,.80};
    const FHour& Hold=Sun?A:B;
    const double Height=(Fading?Hold.Height:FMath::Lerp(A.Height,B.Height,T))*(Sun?Low[FMath::Clamp(SeasonId,0,3)]:1.);
    const double Yaw=Fading?Hold.Yaw:FMath::Lerp(A.Yaw,B.Yaw,T);
    FMood M;
    M.Toward=Toward(Height,Yaw);
    // The last sunlight dies before the moon takes over the shadows.
    M.Key=Fading?(Sun?Mix(A.Key,L::Black,(Hour-A.Hour)/(Swap-A.Hour)):Mix(L::Black,B.Key,(Hour-Swap)/(B.Hour-Swap))):Mix(A.Key,B.Key,T);
    M.Top=Mix(A.Top,B.Top,T);M.Side=Mix(A.Side,B.Side,T);M.Under=Mix(A.Under,B.Under,T);M.Glow=Mix(A.Glow,B.Glow,T);
    M.Haze=Mix(A.Haze,B.Haze,T);M.Glare=Mix(A.Glare,B.Glare,T);M.Zenith=Mix(A.Zenith,B.Zenith,T);M.Sea=Mix(A.Sea,B.Sea,T);
    M.Lift=Mix(A.Lift,B.Lift,T);M.Gain=Mix(A.Gain,B.Gain,T);
    if(Fading)M.Glow=M.Glow*float(FMath::Clamp(FMath::Abs(Hour-Swap)*4.,0.,1.)); // the glow changes sides with the light
    M.Mist=FMath::Lerp(A.Mist,B.Mist,float(T));M.Lamps=FMath::Lerp(A.Lamps,B.Lamps,float(T));M.Night=FMath::Lerp(A.Night,B.Night,float(T));
    M.Sun=Sun?1.f:0.f;
    M.Shade=L(.36f,.46f,.62f,.55f*(1.f-M.Night*.7f));M.Cover=.36f;M.Soft=1.1f;M.Wind=.7f;M.Punch=.22f;
    // Seasons.
    if(SeasonId==1){M.Key=Tone(M.Key,1.03,1.01,.98);M.Gain.A+=.03f;}
    if(SeasonId==2){M.Key=Tone(M.Key,1.05,.98,.88);M.Haze=Tone(M.Haze,1.03,.98,.93);M.Gain=Tone(M.Gain,1.015,1.,.975);}
    if(SeasonId==3){M.Key=Tone(M.Key,.97,.98,1.04);M.Top=Tone(M.Top,.98,1.02,1.06);M.Side=Tone(M.Side,.98,1.01,1.05);M.Haze=Tone(M.Haze,1.,1.01,1.03);M.Gain.A-=.05f;}
    // Weather moves light from the sun into the sky.
    const double Closed=WeatherId==Cloudy?.62:WeatherId==Showers?.86:WeatherId==Gale?.74:0.;
    if(Closed>0)
    {
        const double Sine=FMath::Max(.12,M.Toward.Z);
        const L Lost=M.Key*float(Sine*Closed);
        const L Cool=L(Lum(Lost)*.93f,Lum(Lost)*1.f,Lum(Lost)*1.10f);
        M.Key=M.Key*float(1.-Closed);M.Glow=M.Glow*float(1.-Closed);
        M.Top=Grey(M.Top,Closed*.62)+Cool*.62f;M.Side=Grey(M.Side,Closed*.62)+Cool*.40f;M.Under=Grey(M.Under,Closed*.4)+Cool*.20f;
        const float Pale=Lum(M.Haze);
        M.Haze=Mix(M.Haze,L(Pale*.90f,Pale*.97f,Pale*1.05f,M.Haze.A),Closed*.85);
        M.Zenith=Mix(M.Zenith,L(M.Haze.R*.80f,M.Haze.G*.84f,M.Haze.B*.90f,0),Closed*.92);
        M.Glare.A*=float(1.-Closed);M.Sea.A*=float(1.-Closed*.8);
        M.Soft=FMath::Lerp(1.1f,7.f,float(Closed));
    }
    if(WeatherId==Cloudy){M.Cover=.60f;M.Shade.A*=.5f;M.Haze.A+=.05f;M.Sea=Tone(M.Sea,.92,.95,.97);M.Gain.A-=.02f;}
    if(WeatherId==Showers)
    {
        // Cool, soft and glossy rather than brown.
        M.Top=Tone(M.Top,.76,.91,1.06);M.Side=Tone(M.Side,.72,.86,1.02);M.Under=Tone(M.Under,.70,.80,.86);M.Key=Tone(M.Key,.80,.92,1.08);
        M.Haze=Tone(M.Haze,.74,.84,.94);M.Haze.A+=.20f;M.Zenith=Tone(M.Zenith,.64,.74,.86);M.Sea=Tone(M.Sea,.66,.80,.92);
        M.Gain=Tone(M.Gain,.84,.88,.92);M.Punch=.38f;M.Shade.A=0;M.Wet=1;M.Wind=1.4f;M.Gain.A+=.04f;M.Cover=.8f;M.Mist=FMath::Max(M.Mist,.10f);
    }
    if(WeatherId==Gale)
    {
        // Slate light with cold gleams racing across the ground.
        M.Top=Tone(M.Top,.42,.60,.80);M.Side=Tone(M.Side,.40,.56,.76);M.Under=Tone(M.Under,.40,.50,.60);M.Key=Tone(M.Key,1.55,1.85,2.15);
        M.Haze=Tone(M.Haze,.50,.62,.72);M.Haze.A+=.20f;M.Zenith=Tone(M.Zenith,.38,.48,.58);M.Sea=Tone(M.Sea,.46,.62,.72);
        M.Gain=Tone(M.Gain,.68,.75,.82);M.Punch=.42f;M.Shade=L(.06f,.08f,.12f,.92f);M.Wet=.75f;M.Wind=2.6f;M.Cover=.60f;M.Soft=2.4f;
    }
    if(WeatherId==Heat)
    {
        const float Light=1.f-M.Night;
        M.Key=Tone(M.Key,1.07,1.03,.93);M.Haze=Mix(M.Haze,L(1.f,.95f,.84f,M.Haze.A),.45*Light);M.Haze.A+=.09f;
        M.Gain=Tone(M.Gain,1.025,1.005,.965);M.Heat=Light;M.Cover=.20f;M.Wind=.35f;
    }
    // Contrast at night comes from the lamps. The curve would only push dark walls into black.
    M.Punch*=1.f-.55f*M.Night;
    // Early and late the air by the ground is damp, never in wind.
    if(WeatherId==Gale||WeatherId==Showers)M.Mist*=.4f;
    if(SeasonId==1)M.Mist*=.6f;
    // Dark skies switch the lamps on early.
    if(WeatherId==Showers||WeatherId==Gale)M.Lamps=FMath::Max(M.Lamps,WeatherId==Gale?.55f:.35f);
    M.Rain=M.Wet;
    if(Special==StormSky)
    {
        // Day turns into a slate green dusk. The windows light up, everything else sinks back.
        M.Key=Tone(M.Key,.55,.72,.84);M.Top=Tone(M.Top,.84,.95,.98);M.Side=Tone(M.Side,.82,.93,.96);M.Under=Tone(M.Under,.8,.9,.95);
        M.Haze=Tone(M.Haze,.86,1.,1.02);M.Haze.A+=.14f;M.Zenith=Tone(M.Zenith,.62,.74,.80);M.Sea=Tone(M.Sea,.78,.92,.92);M.Sea.A*=.3f;
        M.Gain=Tone(M.Gain,.90,.96,.98);M.Gain.A-=.22f;M.Shade=L(.10f,.13f,.17f,.70f);M.Cover=.74f;M.Soft=5.f;
        M.Wet=M.Rain=1;M.Wind=3.1f;M.Lamps=FMath::Max(M.Lamps,.95f);M.Night=FMath::Max(M.Night,.50f);M.Punch=.30f;M.Mist=0;
    }
    if(Special==EyeSky)
    {
        // The sun is back at once and everything is wet. Around the island the wall still stands, so the light comes from straight above.
        M.Key=Tone(M.Key,1.42,1.30,1.06);M.Top=Tone(M.Top,.78,.92,1.06);M.Side=Tone(M.Side,.84,.92,1.);M.Haze=L(.60f,.70f,.80f,.24f);M.Glare=L(1.25f,1.08f,.80f,.65f);
        M.Zenith=L(.08f,.32f,.80f,0);M.Sea=Tone(M.Sea,.86,.98,1.02);M.Sea.A=1.3f;M.Gain.A+=.08f;M.Shade=L(.20f,.28f,.42f,.85f);M.Cover=.30f;M.Wet=.9f;M.Rain=0;M.Wind=.34f;M.Punch=.30f;M.Lamps=0;M.Mist=.12f;
    }
    if(Special==EveSky)
    {
        // The evening before a typhoon is far too beautiful.
        const float Late=float(FMath::SmoothStep(16.2,17.6,Hour)*(1.-FMath::SmoothStep(19.,19.8,Hour)));
        M.Key=Mix(M.Key,Tone(M.Key,2.5,1.15,1.05)+L(.42f,.10f,.08f),Late);M.Haze=Mix(M.Haze,L(1.02f,.46f,.44f,M.Haze.A+.06f),Late*.9);M.Glare=Mix(M.Glare,L(1.5f,.56f,.30f,1.f),Late);
        M.Zenith=Mix(M.Zenith,L(.34f,.13f,.46f,0),Late*.95);M.Sea=Mix(M.Sea,L(1.10f,.62f,.74f,1.f),Late*.8);M.Side=Mix(M.Side,Tone(M.Side,1.35,.92,1.05),Late);M.Top=Mix(M.Top,Tone(M.Top,1.20,.86,1.18),Late);
        M.Gain.A+=.06f*Late;M.Wind=.5f;
    }
    return M;
}
FMood StudioMood()
{
    FMood M;
    M.Toward=Toward(44,-19);
    M.Key=L(.96f,.925f,.87f);M.Top=L(.43f,.45f,.49f);M.Side=L(.46f,.47f,.50f);M.Under=L(.40f,.37f,.33f);M.Glow=L(.02f,.01f,0);
    M.Haze=L(.8f,.9f,.97f,0);M.Glare=L(1,1,1,0);M.Zenith=L(.3f,.5f,.8f,0);M.Lift=L(0,0,0);M.Gain=L(1.02f,1.02f,1.02f,1.08f);
    M.Shade=L(1,1,1,0);M.Cover=0;M.Soft=.6f;M.Wind=0;M.Punch=.12f;
    return M;
}
}

UIslandSky::UIslandSky(const FObjectInitializer& Init):Super(Init)
{
    Mobility=EComponentMobility::Movable;
    SourceType=SLS_SpecifiedCubemap;
    CubemapResolution=32;
    bLowerHemisphereIsBlack=false;
    bCloudAmbientOcclusion=false;
    Intensity=1;
}
// A small neutral cube for soft reflections. Its colour follows the light colour.
void UIslandSky::Prepare()
{
    if(auto* Use=IConsoleManager::Get().FindConsoleVariable(TEXT("r.SkyLight.UsePreFiltered")))Use->Set(1,ECVF_SetByGameSetting);
    constexpr int Size=32;
    Mirror=UTextureCube::CreateTransient(Size,Size,PF_FloatRGBA);
    Mirror->SRGB=false;Mirror->NeverStream=true;
    auto* Data=Mirror->GetPlatformData();
    for(int Level=0,Side=Size;Side>0;++Level,Side/=2)
    {
        if(Level>0)
        {
            auto* Next=new FTexture2DMipMap(Side,Side,1);Data->Mips.Add(Next);
            Next->BulkData.Lock(LOCK_READ_WRITE);Next->BulkData.Realloc(int64(6)*Side*Side*sizeof(FFloat16Color));Next->BulkData.Unlock();
        }
        auto* Texel=static_cast<FFloat16Color*>(Data->Mips[Level].BulkData.Lock(LOCK_READ_WRITE));
        const double Blur=Level/5.;
        for(int Face=0;Face<6;++Face)for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X)
        {
            const double U=2.*(X+.5)/Side-1.,V=2.*(Y+.5)/Side-1.;
            const double H=(Face==0?FVector(1,-V,-U):Face==1?FVector(-1,-V,U):Face==2?FVector(U,1,V):Face==3?FVector(U,-1,-V):Face==4?FVector(U,-V,1):FVector(-U,-V,-1)).GetSafeNormal().Z;
            const double Sharp=H>0?FMath::Lerp(1.18,.78,FMath::Sqrt(H)):FMath::Lerp(.95,.42,FMath::Min(1.,-H*3.));
            const float Value=float(FMath::Lerp(Sharp,.72+.22*H,Blur));
            Texel[(Face*Side+Y)*Side+X]=FFloat16Color(FLinearColor(Value,Value,Value,1.f));
        }
        Data->Mips[Level].BulkData.Unlock();
    }
    Mirror->UpdateResource();
    SetPreFilteredSky(Mirror,FSHVectorRGB3(),1.f);
}
void UIslandSky::Paint(const Tide::FMood& M)
{
    // Reflections and ambient share one tint, so the painted light is divided by it here.
    const FLinearColor Tint(FMath::Max(.02f,(M.Haze.R+M.Zenith.R)*.5f),FMath::Max(.02f,(M.Haze.G+M.Zenith.G)*.5f),FMath::Max(.02f,(M.Haze.B+M.Zenith.B)*.5f));
    const float Peak=FMath::Max3(Tint.R,Tint.G,Tint.B);
    SetIntensity(Peak);SetLightColor(Tint/Peak);
    const FLinearColor Used=FLinearColor(LightColor)*Intensity;
    const double Root=FMath::Sqrt(PI),C0=1./(2.*Root),C1=FMath::Sqrt(3.)/(3.*Root),C3=FMath::Sqrt(5.)/(16.*Root);
    const FVector Flat=FVector(M.Toward.X,M.Toward.Y,0).GetSafeNormal();
    FSHVectorRGB3 Light;
    auto Channel=[&](FSHVector3& Out,float Top,float Side,float Under,float Glow,float By)
    {
        // Level light at the horizon, Top straight up, Under straight down, joined by a parabola in height.
        // Glow only adds on the side of the key light: the far side keeps plain Side.
        Side+=Glow*.5f;
        const double Slope=(Top-Under)*.5/By,Bow=((Top+Under)*.5-Side)/By,Lean=Glow*.5/By;
        Out.V[6]=float(Bow/(3.*C3));
        Out.V[0]=float((Side/By+Bow/3.)/C0);
        Out.V[2]=float(Slope/C1);
        Out.V[3]=float(-Lean*Flat.X/C1);
        Out.V[1]=float(-Lean*Flat.Y/C1);
    };
    Channel(Light.R,M.Top.R,M.Side.R,M.Under.R,M.Glow.R,FMath::Max(.001f,Used.R));
    Channel(Light.G,M.Top.G,M.Side.G,M.Under.G,M.Glow.G,FMath::Max(.001f,Used.G));
    Channel(Light.B,M.Top.B,M.Side.B,M.Under.B,M.Glow.B,FMath::Max(.001f,Used.B));
    PreFilteredIrradiance=Light;
    if(auto* Proxy=SceneProxy)
    {
        auto* Self=this;
        ENQUEUE_RENDER_COMMAND(PaintIslandSky)([Self,Proxy,Light](FRHICommandListBase&){Self->IrradianceEnvironmentMap=Light;Proxy->IrradianceEnvironmentMap=Light;});
    }
}
