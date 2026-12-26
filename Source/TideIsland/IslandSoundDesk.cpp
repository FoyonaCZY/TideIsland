#include "IslandSoundDesk.h"

namespace Tide::Sound
{
FDesk::FDesk(TArray<FPcm>&& Clips,int Loops):Bank(MoveTemp(Clips)),Aims(new FAim[FMath::Max(1,Loops)]){Turns.SetNum(FMath::Min(Loops,Bank.Num()));}
void FDesk::Shoot(const FShot& Shot){if(Bank.IsValidIndex(Shot.Clip)&&Bank[Shot.Clip].Frames&&Shot.Gain>1.e-4f&&!Posted.Enqueue(Shot))++Dropped;}
void FDesk::Loop(int Clip,const FLevel& Level)
{
    if(!Turns.IsValidIndex(Clip))return;
    auto& A=Aims[Clip];A.Pan=Level.Pan;A.Pitch=Level.Pitch;A.Low=Level.Low;A.Glide=Level.Glide;A.Bus=int(Level.Bus);A.Gain=Level.Gain;
}
void FDesk::Faders(float Air,float Town,float Hand,float Shut){Want[0]=Air;Want[1]=Town;Want[2]=Hand;Want[3]=Shut;}

// Equal power, and 1 on both sides in the middle.
FDesk::FSpot FDesk::Spot(float Gain,float Pan)
{
    Pan=FMath::Clamp(Pan,-1.f,1.f);const float A=(Pan+1.f)*UE_PI*.25f;
    return {Gain*UE_SQRT_2*FMath::Cos(A),Gain*UE_SQRT_2*FMath::Sin(A),Gain*(1.f-FMath::Abs(Pan))};
}
// Adds a piece of a clip to a bus while it glides from one spot to the next. False once a one-shot is over.
bool FDesk::Pull(const FPcm& Clip,double& At,double Step,bool Round,const FSpot& From,const FSpot& To,float Low,float* Z,float* Bus,int N)
{
    const int16* Pcm=Clip.Samples.GetData();const int Frames=Clip.Frames,Wide=Clip.Channels;constexpr float Unit16=1.f/32768.f;
    const float Open=Low>0?1.f-FMath::Exp(-2.f*UE_PI*Low/Rate):1.f,Tick=1.f/N;
    const FSpot D{(To.L-From.L)*Tick,(To.R-From.R)*Tick,(To.Side-From.Side)*Tick};FSpot G=From;
    auto Raw=[&](int I,int C)->float{if(Round)I=I<0?I+Frames:I>=Frames?I-Frames:I;else if(I<0||I>=Frames)return 0.f;return Pcm[I*Wide+C]*Unit16;};
    for(int K=0;K<N;++K)
    {
        const int I=int(At);
        if(I>=Frames){if(!Round)return false;}
        const float F=float(At-I);float S[2]={0,0};
        for(int C=0;C<Wide;++C)
        {
            float V=Raw(I,C);
            if(F>1.e-4f)                          // four points, so that a slightly higher or lower pitch keeps its brightness
            {
                const float A=Raw(I-1,C),B=Raw(I+1,C),E=Raw(I+2,C),C1=.5f*(B-A),C2=A-2.5f*V+2.f*B-.5f*E,C3=.5f*(E-A)+1.5f*(V-B);
                V=((C3*F+C2)*F+C1)*F+V;
            }
            Z[C]+=Open*(V-Z[C]);if(FMath::Abs(Z[C])<1.e-12f)Z[C]=0;S[C]=Z[C];
        }
        if(Wide==1){Bus[K*2]+=S[0]*G.L;Bus[K*2+1]+=S[0]*G.R;}
        else {const float M=(S[0]+S[1])*.5f,W=(S[0]-S[1])*.5f;Bus[K*2]+=M*G.L+W*G.Side;Bus[K*2+1]+=M*G.R-W*G.Side;}
        G.L+=D.L;G.R+=D.R;G.Side+=D.Side;At+=Step;if(Round&&At>=Frames)At-=Frames;
    }
    return Round||At<Frames;
}
void FDesk::Place(const FShot& Shot,int Wait)
{
    int Playing=0,Same=0,Free=-1,Old=-1,Faint=-1;float Least=1.e9f;
    for(int I=0;I<VoiceSlots;++I)
    {
        auto& V=Slots[I];if(V.Clip<0){Free=I;continue;}
        if(V.Going)continue;
        ++Playing;if(V.Clip==Shot.Clip){++Same;if(Old<0||V.Born<Slots[Old].Born)Old=I;}
        const double Rest=1.-V.At/FMath::Max(1,Bank[V.Clip].Frames);const float Weight=V.Gain*float(.15+Rest)*(V.Bus==EBus::Hand?4.f:1.f);
        if(Weight<Least){Least=Weight;Faint=I;}
    }
    if(Same>=4)Slots[Old].Going=true;                 // the fifth of a kind takes the place of the first
    else if(Playing>=VoiceLimit)
    {
        if(Faint<0||Least>=Shot.Gain*1.15f*(Shot.Bus==EBus::Hand?4.f:1.f)){++Dropped;return;}
        Slots[Faint].Going=true;
    }
    if(Free<0){++Dropped;return;}
    auto& V=Slots[Free];V=FVoice();V.Clip=Shot.Clip;V.Bus=Shot.Bus;V.Wait=Wait;
    V.Gain=Shot.Gain;V.Pan=Shot.Pan;V.To=Shot.To;V.Pitch=FMath::Clamp(Shot.Pitch,.25f,4.f);V.Low=Shot.Low;V.Born=++Births;
}
void FDesk::Render(float* Out,int Frames)
{
    FShot Shot;while(Posted.Dequeue(Shot)){if(Queued<Ahead)Waiting[Queued++]={Shot,FMath::Max(0,FMath::RoundToInt(Shot.Delay*Rate))};else ++Dropped;}
    while(Frames>0){const int N=FMath::Min(Frames,Block);Step(Out,N);Out+=N*2;Frames-=N;}
}
void FDesk::Step(float* Out,int N)
{
    float Town[Block*2]={},Hand[Block*2]={};float Was[4];
    const float Ease=1.f-FMath::Exp(-float(N)/(Rate*.045f));
    for(int I=0;I<4;++I){Was[I]=Have[I];Have[I]+=(Want[I].load(std::memory_order_relaxed)-Have[I])*Ease;if(FMath::Abs(Have[I])<1.e-6f)Have[I]=0;}
    // Loops. One that nobody hears costs nothing and waits where it is.
    int On=0;
    for(int I=0;I<Turns.Num();++I)
    {
        auto& T=Turns[I];const auto& A=Aims[I];const float Goal=A.Gain.load(std::memory_order_relaxed);
        if(!Bank[I].Frames||(Goal<1.e-5f&&T.Gain<1.e-4f)){T.Gain=0;continue;}
        if(T.Gain<=0){T.Pan=A.Pan;T.Pitch=A.Pitch;T.Low=A.Low;}
        const float K=1.f-FMath::Exp(-float(N)/(Rate*FMath::Max(.01f,A.Glide.load(std::memory_order_relaxed)*.4f)));
        const int Bus=A.Bus.load(std::memory_order_relaxed);const FSpot From=Spot(T.Gain*Was[Bus],T.Pan);
        T.Gain+=(Goal-T.Gain)*K;T.Pan+=(A.Pan-T.Pan)*K;T.Pitch+=(A.Pitch-T.Pitch)*K;const float Low=A.Low.load(std::memory_order_relaxed);
        T.Low=Low<=0&&T.Low<=0?0.f:FMath::Lerp(T.Low>0?T.Low:18000.f,Low>0?Low:18000.f,K);if(Low<=0&&T.Low>17500.f)T.Low=0;
        Pull(Bank[I],T.At,FMath::Clamp(T.Pitch,.25f,4.f),true,From,Spot(T.Gain*Have[Bus],T.Pan),T.Low,T.Z,Town,N);++On;
    }
    for(int I=0;I<Queued;){auto& W=Waiting[I];if(W.Frames>=N){W.Frames-=N;++I;continue;}Place(W.Shot,W.Frames);W=Waiting[--Queued];} // to the sample
    int Busy=0;
    for(auto& V:Slots)
    {
        if(V.Clip<0)continue;
        const int From=V.Wait,B=int(V.Bus),Rest=N-From;V.Wait=0;const auto& Clip=Bank[V.Clip];++Busy;
        auto Where=[&](double At){return FMath::Lerp(V.Pan,V.To,float(FMath::Clamp(At/Clip.Frames,0.,1.)));};
        const FSpot First=V.Fresh?Spot(V.Gain*Was[B],V.Pan):V.Now;V.Fresh=false;V.Now=Spot(V.Going?0.f:V.Gain*Have[B],Where(V.At+double(Rest)*V.Pitch));
        const bool More=Pull(Clip,V.At,V.Pitch,false,First,V.Now,V.Low,V.Z,(V.Bus==EBus::Hand?Hand:Town)+From*2,Rest);
        if(!More||V.Going)V.Clip=-1;
    }
    Voices=Busy;Running=On;if(Busy>Most.load(std::memory_order_relaxed))Most=Busy;
    // Behind an open page the town goes on, but as if through a wall.
    const float Cut=20000.f*FMath::Pow(850.f/20000.f,FMath::Clamp(Have[3],0.f,1.f)),Open=Have[3]<.002f?1.f:1.f-FMath::Exp(-2.f*UE_PI*Cut/Rate);
    for(int K=0;K<N;++K)for(int C=0;C<2;++C)
    {
        float& S=Town[K*2+C];Wall[C]+=Open*(S-Wall[C]);Wall[C+2]+=Open*(Wall[C]-Wall[C+2]);S=Wall[C+2];
    }
    for(float& Z:Wall)if(FMath::Abs(Z)<1.e-12f)Z=0;
    float Pushed=World.Run(Town,N,Ceiling*.9f);
    for(int K=0;K<N*2;++K)Out[K]=Town[K]+Hand[K];
    Pushed=FMath::Min(Pushed,All.Run(Out,N,Ceiling));
    float Top=0;for(int K=0;K<N*2;++K)Top=FMath::Max(Top,FMath::Abs(Out[K]));
    if(Top>Peak.load(std::memory_order_relaxed))Peak=Top;
    if(Pushed<Squeezed.load(std::memory_order_relaxed))Squeezed=Pushed;
}
// Looks 5 ms ahead. The gain is the average of the smallest gains needed in that time, so it is always down before the peak
// comes and never cuts a corner. Coming back up takes a fifth of a second.
float FDesk::FLimit::Run(float* Frames,int N,float Top)
{
    float Least=1;
    for(int K=0;K<N;++K)
    {
        const float L=Frames[K*2],R=Frames[K*2+1],Loud=FMath::Max(FMath::Abs(L),FMath::Abs(R));
        Need[At]=Loud>Top?Top/Loud:1.f;
        while(Head!=Tail&&Need[Queue[(Tail+Look)%(Look+1)]]>=Need[At])Tail=(Tail+Look)%(Look+1);
        Queue[Tail]=At;Tail=(Tail+1)%(Look+1);
        const float Low=Need[Queue[Head]];
        Env0=Low<Env0?Low:FMath::Min(Low,Env0+(1.f-Env0)*(1.f/(Rate*.07f)));
        Sum+=double(Env0)-Env[At];Env[At]=Env0;
        const int Next=(At+1)%Look;const float G=FMath::Min(1.f,float(Sum/Look));Least=FMath::Min(Least,G);
        Line[At*2]=L;Line[At*2+1]=R;Frames[K*2]=Line[Next*2]*G;Frames[K*2+1]=Line[Next*2+1]*G;
        if(Queue[Head]==Next)Head=(Head+1)%(Look+1); // the oldest one leaves the window
        At=Next;
    }
    if(++Count%4096==0){Sum=0;for(float E:Env)Sum+=E;} // no rounding error piles up
    return Least;
}
}
