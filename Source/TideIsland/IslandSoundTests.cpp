#include "IslandSound.h"
#include "IslandSoundBank.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Audio.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace TideSoundTests
{
using namespace Tide::Sound;
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter;
static FString Folder(){return FPaths::ProjectContentDir()/TEXT("Audio");}
static TSharedPtr<FJsonObject> Read(const FString& Name)
{
    FString Text;TSharedPtr<FJsonObject> Out;
    if(FFileHelper::LoadFileToString(Text,*(Folder()/Name)))FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Out);
    return Out;
}
static double Db(double V){return 20.*FMath::LogX(10.,FMath::Max(1e-9,V));}
// Two seconds of full scale: a sine that is easy to follow, and a loop that ends where it starts.
static TArray<FPcm> Tones()
{
    TArray<FPcm> Bank;Bank.SetNum(3);
    for(int I=0;I<3;++I)
    {
        auto& C=Bank[I];C.Channels=I==0?2:1;C.Frames=Rate;C.Samples.SetNum(C.Frames*C.Channels);
        for(int K=0;K<C.Frames;++K)for(int S=0;S<C.Channels;++S)C.Samples[K*C.Channels+S]=int16(32000.*FMath::Sin(2.*PI*(I==0?220.:I==1?440.:90.)*K/Rate+(S?1.1:0.)));
    }
    return Bank;
}
struct FTake {TArray<float> Out;double Peak=0,Rms=0,Jump=0;};
static FTake Listen(FDesk& Desk,double Seconds,double Skip=0)
{
    FTake T;const int N=int(Seconds*Rate);T.Out.SetNumZeroed(N*2);
    for(int I=0;I<N;I+=512)Desk.Render(T.Out.GetData()+I*2,FMath::Min(512,N-I));
    double Sum=0;const int From=int(Skip*Rate);
    for(int I=From;I<N;++I)for(int C=0;C<2;++C){const double V=T.Out[I*2+C];T.Peak=FMath::Max(T.Peak,FMath::Abs(V));Sum+=V*V;if(I>From)T.Jump=FMath::Max(T.Jump,FMath::Abs(V-T.Out[I*2-2+C]));}
    T.Rms=FMath::Sqrt(Sum/FMath::Max(1,(N-From)*2));return T;
}
}

// Every clip is there, sounds like what the table says, and has its proof.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideSoundBankTest,"TideIsland.Simulation.SoundBank",TideSoundTests::Flags)
bool FTideSoundBankTest::RunTest(const FString&)
{
    using namespace TideSoundTests;
    TArray<FString> Broken;const auto Bank=UIslandSound::ReadBank(&Broken);
    for(const auto& Name:Broken)AddError(Name+TEXT(" cannot be read as 44.1 kHz PCM16"));
    TArray<FString> Files;IFileManager::Get().FindFiles(Files,*(Folder()/TEXT("*.wav")),true,false);
    TestEqual(TEXT("as many files as names"),Files.Num(),int(Clips::Count));
    const auto Proof=Read(TEXT("Provenance.json")),Listed=Read(TEXT("Licenses/FSD50K_clips.json"));
    if(!TestTrue(TEXT("provenance can be read"),Proof.IsValid()&&Listed.IsValid()))return false;
    TMap<FString,TSharedPtr<FJsonObject>> Rows,Sources;
    for(const auto& V:Proof->GetArrayField(TEXT("runtime_files")))Rows.Add(V->AsObject()->GetStringField(TEXT("file")),V->AsObject());
    for(const auto& V:Proof->GetArrayField(TEXT("sources")))Sources.Add(V->AsObject()->GetStringField(TEXT("id")),V->AsObject());
    const auto Entries=Listed->GetObjectField(TEXT("clips"));int64 Total=0;FString Page;FFileHelper::LoadFileToString(Page,*(Folder()/TEXT("README.md")));
    for(int I=0;I<Clips::Count;++I)
    {
        const FString Name=Clips::Names[I],File=Name+TEXT(".wav");const auto& C=Bank[I];const bool Loop=I<Clips::Loops;if(!C.Frames)continue;
        double Peak=0,Sum=0,Mean[2]={0,0};TArray<float> Steps;Steps.Reserve(C.Frames/16);
        for(int K=0;K<C.Frames;++K)for(int S=0;S<C.Channels;++S)
        {
            const double V=C.Samples[K*C.Channels+S]/32768.;Peak=FMath::Max(Peak,FMath::Abs(V));Sum+=V*V;Mean[S]+=V;
            if(Loop&&K&&K%16==0&&S==0)Steps.Add(float(FMath::Abs(V-C.Samples[(K-1)*C.Channels]/32768.)));
        }
        const double Rms=FMath::Sqrt(Sum/(double(C.Frames)*C.Channels));
        if(Peak>.9||Peak<.12)AddError(FString::Printf(TEXT("%s peaks at %.2f"),*Name,Peak));
        if(Db(Rms)<-46.)AddError(FString::Printf(TEXT("%s is almost silent, %.1f dB"),*Name,Db(Rms)));
        for(int S=0;S<C.Channels;++S)if(FMath::Abs(Mean[S]/C.Frames)>.001)AddError(FString::Printf(TEXT("%s has a DC offset of %.4f"),*Name,Mean[S]/C.Frames));
        if(Loop)
        {
            // The step from the last sample to the first is a step like any other.
            Steps.Sort();const double Usual=Steps[int(Steps.Num()*.995)],Seam=FMath::Abs(C.Samples[0]-C.Samples[(C.Frames-1)*C.Channels])/32768.;
            if(Seam>Usual*1.3)AddError(FString::Printf(TEXT("%s jumps %.4f at the seam, usual is up to %.4f"),*Name,Seam,Usual));
            if(C.Seconds()<5.)AddError(Name+TEXT(" is too short to go round unnoticed"));
        }
        else
        {
            for(int S=0;S<C.Channels;++S)if(FMath::Abs(C.Samples[S])>330||FMath::Abs(C.Samples[(C.Frames-1)*C.Channels+S])>330)AddError(Name+TEXT(" starts or ends with a click"));
            if(C.Seconds()>13.)AddError(Name+TEXT(" is too long for a single sound"));
        }
        TestTrue(*(File+TEXT(" is listed in the README")),Page.Contains(TEXT("| ")+File+TEXT(" |")));
        // Proof: this very file, cut from a recording whose own entry says CC0 1.0.
        TArray<uint8> Bytes;FFileHelper::LoadFileToArray(Bytes,*(Folder()/File));Total+=Bytes.Num();
        const auto* Row=Rows.Find(File);if(!Row){AddError(File+TEXT(" is not in Provenance.json"));continue;}
        TestEqual(*(File+TEXT(" is the file the importer wrote")),FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().ToLower(),(*Row)->GetStringField(TEXT("sha1")));
        TestEqual(*(File+TEXT(" loops as listed")),(*Row)->GetBoolField(TEXT("loop")),Loop);
        const FString From=(*Row)->GetStringField(TEXT("source"));const auto* Source=Sources.Find(From);
        if(!Source){AddError(File+TEXT(" has no source"));continue;}
        TestEqual(*(From+TEXT(" is CC0")),(*Source)->GetStringField(TEXT("license")),FString(TEXT("CC0-1.0")));
        if(FString Id;From.Split(TEXT(":"),nullptr,&Id))
        {
            const TSharedPtr<FJsonObject>* Pin=nullptr;if(!Entries->TryGetObjectField(Id,Pin)){AddError(From+TEXT(" is not in FSD50K_clips.json"));continue;}
            TestEqual(*(From+TEXT(" licence in its own entry")),(*Pin)->GetObjectField(TEXT("entry"))->GetStringField(TEXT("license")),FString(TEXT("http://creativecommons.org/publicdomain/zero/1.0/")));
            TestTrue(*(From+TEXT(" names its uploader")),!(*Pin)->GetObjectField(TEXT("entry"))->GetStringField(TEXT("uploader")).IsEmpty());
        }
        else TestTrue(*(From+TEXT(" keeps its evidence")),FPaths::FileExists(Folder()/(*Source)->GetStringField(TEXT("evidence"))));
    }
    TestTrue(FString::Printf(TEXT("the bank stays under 60 MB, it has %.1f"),Total/1048576.),Total<60ll*1024*1024);
    AddInfo(FString::Printf(TEXT("%d loops, %d one-shots, %.1f MB"),int(Clips::Loops),Clips::Count-Clips::Loops,Total/1048576.));
    return true;
}

// The desk: levels, sides, timing, the seam, the wall behind a page, the limiter.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTideSoundDeskTest,"TideIsland.Simulation.SoundDesk",TideSoundTests::Flags)
bool FTideSoundDeskTest::RunTest(const FString&)
{
    using namespace TideSoundTests;
    auto Fresh=[]{auto D=MakeUnique<FDesk>(Tones(),1);D->Faders(1,1,1,0);TideSoundTests::Listen(*D,.5);return D;};
    {
        auto D=Fresh();TestTrue(TEXT("an idle desk is silent"),TideSoundTests::Listen(*D,.2).Peak==0.);
        D->Shoot({1,EBus::Hand,.5f});auto T=TideSoundTests::Listen(*D,.5,.02);
        TestTrue(FString::Printf(TEXT("a sound in the middle keeps its level, %.3f"),T.Peak),FMath::IsNearlyEqual(T.Peak,.5*32000./32768.,.01));
        TestEqual(TEXT("one voice"),D->Voices.load(),1);TideSoundTests::Listen(*D,.7);TestEqual(TEXT("and none when it is over"),D->Voices.load(),0);
        FShot Left{1,EBus::Hand,.5f};Left.Pan=Left.To=-1;D->Shoot(Left);T=TideSoundTests::Listen(*D,.4);double L=0,R=0;for(int I=2000;I<T.Out.Num()/2;++I){L=FMath::Max(L,double(FMath::Abs(T.Out[I*2])));R=FMath::Max(R,double(FMath::Abs(T.Out[I*2+1])));}
        TestTrue(TEXT("hard left is left"),L>.6&&R<.001);
    }
    {
        auto D=Fresh();FShot Late{1,EBus::Hand,.5f};Late.Delay=.25f;D->Shoot(Late);const auto T=TideSoundTests::Listen(*D,.5);
        int First=0;while(First<T.Out.Num()/2&&FMath::Abs(T.Out[First*2])<.02f)++First;
        TestTrue(FString::Printf(TEXT("a quarter of a second is a quarter of a second, heard at %.4f"),First/double(Rate)),FMath::IsNearlyEqual(First/double(Rate),.255,.002)); // 5 ms are the limiter looking ahead
    }
    {
        // A sine of 220 Hz at 0.5 moves by 0.0157 at most from sample to sample, also where the loop begins again and while it fades.
        auto D=Fresh();D->Loop(0,{.5f,0,1,0,.3f});const auto T=TideSoundTests::Listen(*D,3.4,.05);
        TestTrue(FString::Printf(TEXT("no click in a loop, largest step %.4f"),T.Jump),T.Jump<.0165&&T.Peak>.45);
        D->Loop(0,{0,0,1,0,.3f});const auto Out=TideSoundTests::Listen(*D,3.);TestTrue(TEXT("no click while it goes"),Out.Jump<.0165);TestEqual(TEXT("a loop nobody hears is not worked on"),D->Running.load(),0);
    }
    {
        auto D=Fresh();D->Shoot({1,EBus::Town,.5f});const double Clear=TideSoundTests::Listen(*D,.6,.1).Rms;
        D->Faders(1,1,1,1);TideSoundTests::Listen(*D,.7);D->Shoot({1,EBus::Town,.5f});const double Wall=TideSoundTests::Listen(*D,.6,.1).Rms;TideSoundTests::Listen(*D,.6);
        D->Shoot({1,EBus::Hand,.5f});const double Hand=TideSoundTests::Listen(*D,.6,.1).Rms;
        TestTrue(FString::Printf(TEXT("behind a page the town is duller (%.3f, %.3f) and the hand is not (%.3f)"),Clear,Wall,Hand),Wall<Clear*.9&&FMath::IsNearlyEqual(Hand,Clear,.01));
        D->Faders(0,0,0,0);TideSoundTests::Listen(*D,1.2);D->Loop(0,{1});D->Shoot({1,EBus::Hand,1});D->Shoot({2,EBus::Town,1});TestTrue(TEXT("volume zero is silence"),TideSoundTests::Listen(*D,.5).Peak<1e-4);
    }
    {
        // Far too much of everything. The limiter holds, no sample is ever above the ceiling, and it lets go again.
        auto D=Fresh();D->Loop(0,{1.f});for(int I=0;I<60;++I){FShot S{1+I%2,I%5==0?EBus::Hand:EBus::Town,1.4f};S.Delay=I*.021f;S.Pan=S.To=float(I%7)/3.f-1.f;S.Pitch=.8f+I*.01f;D->Shoot(S);}
        const auto T=TideSoundTests::Listen(*D,2.6);bool Real=true;for(float V:T.Out)Real&=FMath::IsFinite(V);
        TestTrue(TEXT("only numbers"),Real);TestTrue(FString::Printf(TEXT("never above the ceiling, peak %.4f"),T.Peak),T.Peak<=FDesk::Ceiling+1e-4);
        TestTrue(FString::Printf(TEXT("%d voices at the most"),D->Most.load()),D->Most.load()<=VoiceSlots&&D->Most.load()>=4);TestTrue(TEXT("it was pushed"),D->Squeezed.load()<.8f);
        D->Loop(0,{0.f});TideSoundTests::Listen(*D,3.);D->Shoot({1,EBus::Hand,.5f});TestTrue(TEXT("and is back at full level"),FMath::IsNearlyEqual(TideSoundTests::Listen(*D,.4,.05).Peak,.488,.01));
    }
    {
        // The last night of the year with the real recordings and both sliders at 100: a shell every fifth of a second, everybody on the square, buttons on top.
        auto D=MakeUnique<FDesk>(UIslandSound::ReadBank(),int(Clips::Loops));const float Full=1.7f;D->Faders(Full,Full,Full,0);FRandomStream Dice(56);
        for(const int I:{int(Clips::sea_beach),int(Clips::sea_far),int(Clips::murmur),int(Clips::crowd),int(Clips::sizzle),int(Clips::fire),int(Clips::wind_high),int(Clips::cloth)})D->Loop(I,{.2f,0,1,0,.3f});
        double Peak=0,Power=0;int Samples=0;TArray<float> Out;Out.SetNumZeroed(Rate/30*2);
        for(int Frame=0;Frame<30*16;++Frame)
        {
            if(Frame%6==0&&Frame<30*12)
            {
                const float Side=Dice.FRandRange(-.85f,.85f);auto Send=[&](int Clip,float Gain,float Delay){FShot S{Clip,EBus::Town,Gain};S.Pan=S.To=Side;S.Delay=Delay;S.Pitch=Dice.FRandRange(.9f,1.1f);D->Shoot(S);};
                Send(Clips::burst_0+Dice.RandRange(0,3),.88f,.95f);if(Frame%12==0){Send(Clips::lift,.16f,0);Send(Clips::rise_0,.08f,.05f);Send(Clips::crackle,.12f,1.9f);}if(Frame%30==0)Send(Clips::salute_0,.44f,1.2f);
                if(Frame%120==0){Send(Clips::ooh_0,.2f,1.3f);Send(Clips::cheer_0,.2f,1.6f);}if(Frame%60==0)D->Shoot({Clips::ui_press_0,EBus::Hand,.3f});
            }
            FMemory::Memzero(Out.GetData(),Out.Num()*sizeof(float));D->Render(Out.GetData(),Rate/30);for(float V:Out){Peak=FMath::Max(Peak,double(FMath::Abs(V)));Power+=V*V;++Samples;}
        }
        const double Loud=Db(FMath::Sqrt(Power/Samples));AddInfo(FString::Printf(TEXT("finale at 100: peak %.1f dBFS, rms %.1f, %d voices, limiter down to %.2f, %d shots dropped"),Db(Peak),Loud,D->Most.load(),D->Squeezed.load(),D->Dropped.load()));
        TestTrue(FString::Printf(TEXT("the finale stays below full scale, %.1f dBFS"),Db(Peak)),Peak<=FDesk::Ceiling+1e-4);TestTrue(FString::Printf(TEXT("and is loud all the same, %.1f"),Loud),Loud>-34&&Loud<-12);
        TestTrue(FString::Printf(TEXT("without being squashed, %.2f"),D->Squeezed.load()),D->Squeezed.load()>.35f);
    }
    return true;
}
#endif
