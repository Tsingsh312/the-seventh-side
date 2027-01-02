#include "TableMusic.h"
#include "Async/Async.h"
#include "Containers/SpscQueue.h"
#include <atomic>

namespace DiceTable::Sound
{
namespace
{
// render.py reads these tables directly. Pitches are semitones from D4.
// Two bars per chord. Inner voices move independently from the bass.
constexpr int32 Chords[][3]={
    {-24,-5,3},{-17,-2,5},{-21,-5,0},{-19,-2,3},{-14,-5,5},{-17,-9,0},
    {-19,-2,0},{-14,-7,7},{-17,-9,5},{-24,-5,10},{-19,-2,7},{-14,-5,0},
    {-17,0,3},{-21,-2,7},{-24,-7,10},{-14,-9,5},{-17,-2,3},{-19,-5,0}
};
// Beat, pitch, touch, pan. The seventh strike (D5) belongs to Ending alone.
constexpr double Phrase[][4]={
    {.75,0,1,-.17},{2.25,7,.68,.20},{3,3,.86,-.06},{6.5,5,.75,.11},
    {8,10,.93,.24},{9.75,7,.62,-.18},{12,12,1.06,.06}
};
// Attack, exponential damping, detuned string ratio and weight,
// two material resonances (ratio, weight), initial pitch excursion in cycles.
constexpr double Voices[][9]={
    {2.2,.028,1.0021,.39,2,.24,3,.09,0},           // warm wood
    {2.6,.018,1.0038,.47,2.006,.13,3.01,.17,0},    // tide and brass
    {1.9,.045,.9984,.32,2,.11,4.008,.12,0},        // darkroom
    {.009,1.48,1.0011,.21,2.002,.27,3.97,.065,.013},
    {.016,1.22,1.0025,.25,2.023,.21,3.18,.14,.019},
    {.006,1.08,.9982,.17,2.01,.16,4.17,.18,.008},
    {.013,4.7,1.004,.14,2,.49,3,.19,.13},          // plucked bass
    {1.04,.039,.996,.44,2,.35,3,.19,0},            // low strings
    {.019,5.9,1.012,.15,1.64,.35,2.28,.18,1.38},   // soft skin
    {.006,8.2,1.01,.08,2.36,.31,3.18,.20,.036}      // narrow ticks
};
// Offsets within eight beats, chord index, velocity.
constexpr double Plucks[][3]={{0,0,1},{1.5,1,.42},{3.5,0,.65},{4.75,1,.47},{6,0,.76},{7.5,1,.38}};
constexpr double Ticks[][3]={{.5,2,.72},{.75,1,.35},{1.75,2,.50},{2.5,1,.67},{3.25,2,.37},
    {4.25,1,.76},{4.5,2,.46},{5.5,2,.55},{6.25,1,.67},{6.75,2,.35},{7.75,1,.46}};
constexpr double Levels[]={.0064,.0165,.016,.0062,.010,.0125};
constexpr double Lengths[]={9.6,1.6,3,1.4,10.8};
// Playback level per layer: home, explore, combat, boss, boss at half.
// Home always plays the first layer. TableMusicTests holds the dBFS targets.
constexpr double Trims[][5]={
    {4.74788,3.59335,2.71331,2.97852,3.26964},
    {4.74788,3.32660,2.55270,2.85430,3.13329},
    {4.74788,3.75837,2.93089,3.09386,3.38844}
};
constexpr double BeatTrims[]={3.66860,4.29536,3.77138,4.51336,3.75837};
// Beat id, seconds, duration, pitch, instrument, level, pan.
constexpr double Accents[][7]={
    {0,0,9.6,-12,0,.010,-.23},{0,.55,8.8,-5,0,.006,.31},
    {1,0,1.6,-24,8,.021,0},{1,.21,1.39,-5,4,.014,-.24},{1,.68,.92,3,4,.010,.25},
    {2,0,3,-17,7,.012,-.1},{2,.04,2.8,7,5,.016,.24},{2,.45,2.5,0,3,.012,-.18},
    {2,.84,2.16,-12,6,.014,0},
    {3,0,1.4,-21,6,.015,0},{3,.14,1.26,3,3,.013,.18},{3,.52,.88,-5,3,.009,-.18},
    {4,0,10.8,-12,0,.008,-.24},{4,.6,9.9,-5,2,.006,.27},{4,6,4.8,3,0,.006,-.17},
    {4,7.2,3.6,0,0,.007,.24}
};

struct FScore
{
    TArray<float> Audio;
    int32 Frames;
    explicit FScore(double Seconds):Frames(FMath::RoundToInt32(Seconds*MusicRate))
    {
        Audio.SetNumZeroed(2*Frames);
    }

    void Play(double At,double Span,int32 Pitch,int32 Voice,double Gain,double Pan)
    {
        const auto& V=Voices[Voice];
        const int32 Start=FMath::RoundToInt32(At*MusicRate), Count=FMath::RoundToInt32(Span*MusicRate);
        const double Hz=293.665*FMath::Pow(2.,Pitch/12.);
        const double Left=FMath::Sqrt(1.-Pan), Right=FMath::Sqrt(1.+Pan);
        const double Release=Voice<3 || Voice==7?FMath::Min(2.65,Span*.45):Span*.23;
        // A note crossing frame zero keeps its phase and envelope on both sides.
        for(int32 I=0;I<Count;++I){
            const double T=double(I)/MusicRate;
            const double Edge=FMath::Min(1.,FMath::Min(T/V[0],(Count-1-I)/(MusicRate*Release)));
            const double Env=Gain*Edge*Edge*(3.-2.*Edge)*FMath::Exp(-T*V[1]);
            const double W=2.*UE_DOUBLE_PI*(Hz*T+V[8]*(1.-FMath::Exp(-32.*T)));
            const double Tone=FMath::Sin(W)+V[3]*FMath::Sin(V[2]*W);
            const double Upper=V[5]*FMath::Sin(V[4]*W)+V[7]*FMath::Sin(V[6]*W);
            const double X=Env*(Tone+Upper*FMath::Exp(-T*V[1]*1.8));
            const int32 J=2*((Start+I)%Frames);
            Audio[J]+=float(Left*X);
            Audio[J+1]+=float(Right*X);
        }
    }

    void Melody(double At,double SecondsPerBeat,int32 Voice,double Gain,bool Complete=false)
    {
        for(int32 I=0;I<(Complete?7:6);++I){
            const auto& N=Phrase[I];
            const double Start=At+N[0]*SecondsPerBeat;
            const double Span=FMath::Min(3.45,Frames/double(MusicRate)-Start-.19);
            Play(Start,Span,int32(N[1]),Voice,Gain*N[2],N[3]);
            Play(Start+.173,Span,int32(N[1]),Voice,Gain*N[2]*.145,-N[3]*2);
        }
    }

    TArray<int16> Print() const
    {
        TArray<int16> Out;
        Out.SetNumUninitialized(Audio.Num());
        for(int32 I=0;I<Audio.Num();++I){
            const int32 X=FMath::RoundToInt32(32767.*Audio[I]);
            check(FMath::Abs(X)<32767);
            Out[I]=int16(FMath::Clamp(X,-32767,32767));
        }
        return Out;
    }
};
}

TArray<int16> RenderStem(int32 Layer,int32 Stem)
{
    if(Layer<1 || Layer>3 || Stem<0 || Stem>=StemCount) return {};
    constexpr double B=60./MusicBPM;
    FScore S(48*B);
    for(int32 I=0;I<6;++I){
        const auto& C=Chords[6*(Layer-1)+I];
        const double At=8*I*B, Side=(I%2?-.32:.32);
        switch(Stem){
        case 0:
            S.Play(At,11*B,C[0],Layer-1,Levels[0],-.08);
            S.Play(At+.32,11*B,C[1],Layer-1,Levels[0]*.67,Side);
            S.Play(At+.85,10.5*B,C[2],Layer-1,Levels[0]*.38,-Side);
            break;
        case 1:
            if(I%2==0) S.Melody(At,B,Layer+2,Levels[1]*(I==2?.74:I==4?.88:1.));
            break;
        case 2:
            for(const auto& P:Plucks){
                if(I%2 && P[0]==7.5) continue;
                const int32 K=int32(P[1]);
                S.Play(At+B*P[0],1.48,C[K]-12*K,6,Levels[2]*P[2],K?Side:0.);
            }
            break;
        case 3:
            S.Play(At,10*B,C[1]-12,7,Levels[3],-Side*.5);
            S.Play(At,1.32,-24,8,Levels[4],0);
            S.Play(At+B*(I%2?5.5:4),1.32,-24,8,Levels[4]*.72,0);
            break;
        case 4:
            for(const auto& P:Ticks){
                if(I%2 && P[0]==.75) continue;
                S.Play(At+B*P[0],.34,C[int32(P[1])]+12,9,Levels[5]*P[2],P[1]==1?Side:-Side);
            }
            break;
        }
    }
    return S.Print();
}

TArray<int16> RenderBeat(EBeat Beat)
{
    const int32 Id=int32(Beat);
    if(Id>=BeatCount) return {};
    FScore S(Lengths[Id]);
    for(const auto& N:Accents) if(int32(N[0])==Id)
        S.Play(N[1],N[2],int32(N[3]),int32(N[4]),N[5],N[6]);
    if(Beat==EBeat::Prologue || Beat==EBeat::Ending)
        S.Melody(0,.64,3,.019,Beat==EBeat::Ending);
    for(float& X:S.Audio) X*=float(BeatTrims[Id]);
    return S.Print();
}

FMusicScene MusicScene(int32 Layer,bool Menu,bool Combat,bool Boss,int32 HP,int32 MaxHP)
{
    const bool Fight=Combat && !Menu;
    return {Menu?1:FMath::Clamp(Layer,1,3),Fight,Fight && Boss,
        Fight && Boss && HP>0 && MaxHP>0 && 2LL*HP<=MaxHP,Menu};
}

float SceneTrim(const FMusicScene& Scene)
{
    const int32 Row=Scene.bMenu?0:FMath::Clamp(Scene.Layer,1,3)-1;
    const int32 Kind=Scene.bMenu?0:!Scene.bCombat?1:!Scene.bBoss?2:Scene.bHalf?4:3;
    return float(Trims[Row][Kind]);
}

FStemMix MixFor(const FMusicScene& Scene)
{
    const float G=SceneTrim(Scene);
    if(Scene.bMenu) return {.84f*G,.78f*G,0,0,0};
    if(!Scene.bCombat) return {G,G,0,0,0};
    return {.88f*G,0,G,Scene.bBoss?G:0.f,Scene.bBoss && Scene.bHalf?G:0.f};
}

void FMusicLayer::Render(int32 InLayer)
{
    Layer=InLayer;
    for(int32 I=0;I<StemCount;++I) Stem[I]=RenderStem(Layer,I);
}

FVector2f FMusicLayer::Sample(int32 Frame,const FStemMix& Mix,float Menu) const
{
    // Only the first of three complete phrases on the home screen.
    // Phrase boundaries are silent on the motif stem.
    const float Motif=Mix.Motif*(Frame<16*FramesPerBeat?1.f:1.f-Menu);
    auto Ear=[&](int32 J){
        return Mix.Pad*Stem[0][J]+Motif*Stem[1][J]+Mix.Pulse*Stem[2][J]+
            Mix.Boss*Stem[3][J]+Mix.Close*Stem[4][J];
    };
    return {Ear(2*Frame),Ear(2*Frame+1)};
}

namespace
{
struct FControl
{
    FMusicScene Scene;
    float Gain=0;
    bool Chain=false;
};

struct FRamp
{
    float Value=0, Target=0, Delta=0;
    int32 Left=0;
    void Aim(float To,float Seconds)
    {
        if(To==Target) return;
        Target=To;
        Left=FMath::Max(1,FMath::RoundToInt32(Seconds*MusicRate));
        Delta=(To-Value)/Left;
    }
    float Step()
    {
        if(Left>0) Value=--Left?Value+Delta:Target;
        return Value;
    }
};
using FBeatPool=TArray<TArray<int16>>;
using FLayerPtr=TUniquePtr<FMusicLayer>;
}

// The game thread owns futures, the audio callback owns the playhead.
// There is one outstanding layer request at most, including a completed
// result in the mailbox. Release old PCM on the game thread before baking.
struct FMusicStream::FState
{
    FControl Last;
    bool Started=false;
    TFuture<FLayerPtr> Work;
    TFuture<FBeatPool> BeatWork;

    TSpscQueue<FControl> Controls;
    TSpscQueue<int32> Events;
    TSpscQueue<FBeatPool> ReadyBeats;
    TSpscQueue<FLayerPtr> Ready, Retired;
    std::atomic<int32> Request{0};

    FControl Now;
    FLayerPtr Current, Next;
    bool Loading=false, Reported=false;
    int32 Frame=0, Playing=INDEX_NONE, Pending=INDEX_NONE, Position=0;
    FBeatPool Beats;
    FRamp Volume, Duck, Menu, LayerFade, Pad, Motif, Pulse, Boss, Close, Tail, Bed;

    void Receive()
    {
        while(Controls.Dequeue(Now)) {}
        if(Beats.IsEmpty()) ReadyBeats.Dequeue(Beats);
        if(!Next && Ready.Dequeue(Next)) Loading=false;
        int32 Event;
        while(Events.Dequeue(Event)){
            Pending=Event;
            Tail.Aim(0,.025f);
        }
        const auto& S=Now.Scene;
        const FStemMix Target=MixFor(S);
        Volume.Aim(Now.Gain,.05f);
        Duck.Aim(Now.Chain?DuckGain:1.f,Now.Chain?DuckAttack:DuckRelease);
        Menu.Aim(S.bMenu?1.f:0.f,.8f);
        Pad.Aim(Target.Pad,.8f);
        Motif.Aim(Target.Motif,.8f);
        Pulse.Aim(Target.Pulse,.8f);
        Boss.Aim(Target.Boss,1.f);
        Close.Aim(Target.Close,.65f);

        const bool Changing=Current && Current->Layer!=S.Layer;
        if(Changing && LayerFade.Value==0) Retired.Enqueue(MoveTemp(Current));
        const int32 Wanted=(!Current || Changing)?S.Layer:(S.Layer<3?S.Layer+1:0);
        if(Next && Next->Layer!=Wanted) Retired.Enqueue(MoveTemp(Next));
        if(!Next && !Loading && Wanted){
            Loading=true;
            Request.store(Wanted);
        }
        if(!Current && Next && Next->Layer==S.Layer){
            Current=MoveTemp(Next);
            UE_LOG(LogTemp,Display,TEXT("MUSIC: ready layer=%d frame=%d"),S.Layer,Frame);
        }
        const bool Live=Current && Current->Layer==S.Layer;
        LayerFade.Aim(Live?1.f:0.f,Live?.5f:.35f);
        const bool Settled=Live && !LayerFade.Left && !Pad.Left && !Motif.Left &&
            !Pulse.Left && !Boss.Left && !Close.Left && !Menu.Left;
        if(Settled && !Reported){
            UE_LOG(LogTemp,Display,TEXT("MUSIC: mix layer=%d frame=%d menu=%.0f pad=%.2f motif=%.2f pulse=%.2f boss=%.2f close=%.2f"),
                S.Layer,Frame,Menu.Value,Pad.Value,Motif.Value,Pulse.Value,Boss.Value,Close.Value);
        }
        Reported=Settled;
    }

    FVector2f Step()
    {
        if(Playing!=INDEX_NONE && Tail.Value==0 && Tail.Target==0) Playing=INDEX_NONE;
        if(Playing==INDEX_NONE && Beats.IsValidIndex(Pending)){
            Playing=Pending;
            Pending=INDEX_NONE;
            Position=0;
            Tail.Aim(1,.005f);
        }
        FVector2f Hit(0,0);
        if(Playing!=INDEX_NONE){
            const auto& PCM=Beats[Playing];
            Hit=FVector2f(PCM[Position],PCM[Position+1])*Tail.Step();
            Position+=2;
            if(Position==PCM.Num()){
                Playing=INDEX_NONE;
                Tail=FRamp{};
            }
        }
        Bed.Aim(Playing==INDEX_NONE?1.f:.46f,Playing==INDEX_NONE?.65f:.12f);
        const float LoopGain=LayerFade.Step()*Bed.Step();
        const FStemMix Mix{Pad.Step(),Motif.Step(),Pulse.Step(),Boss.Step(),Close.Step()};
        const float Sparse=Menu.Step();
        if(Current) Hit+=Current->Sample(Frame,Mix,Sparse)*LoopGain;
        Frame=(Frame+1)%MusicFrames;
        return Hit*(Volume.Step()*Duck.Step());
    }
};

FMusicStream::FMusicStream():State(MakeUnique<FState>()) {}
FMusicStream::~FMusicStream()=default;

void FMusicStream::Update(FMusicScene Scene,float Gain,bool Chain)
{
    auto& S=*State;
    const auto& Prev=S.Last.Scene;
    const bool Changed=!S.Started || Prev.Layer!=Scene.Layer || Prev.bMenu!=Scene.bMenu ||
        Prev.bCombat!=Scene.bCombat || Prev.bBoss!=Scene.bBoss || Prev.bHalf!=Scene.bHalf;
    if(Changed){
        const auto M=MixFor(Scene);
        UE_LOG(LogTemp,Display,TEXT("MUSIC: target layer=%d menu=%d pad=%.2f motif=%.2f pulse=%.2f boss=%.2f close=%.2f"),
            Scene.Layer,int(Scene.bMenu),M.Pad,M.Motif,M.Pulse,M.Boss,M.Close);
        if(Scene.bMenu && !Prev.bMenu) CancelAccent();
    }
    if(Changed || S.Last.Gain!=Gain || S.Last.Chain!=Chain){
        S.Last={Scene,Gain,Chain};
        S.Controls.Enqueue(S.Last);
    }
    if(!S.Started){
        S.Started=true;
        S.BeatWork=Async(EAsyncExecution::ThreadPool,[]{
            FBeatPool Out;
            for(int32 I=0;I<BeatCount;++I) Out.Add(RenderBeat(EBeat(I)));
            return Out;
        });
    }
    if(S.BeatWork.IsValid() && S.BeatWork.IsReady()) S.ReadyBeats.Enqueue(S.BeatWork.Consume());
    if(S.Work.IsValid() && S.Work.IsReady()) S.Ready.Enqueue(S.Work.Consume());
    const int32 Layer=S.Request.exchange(0);
    FLayerPtr Old;
    while(S.Retired.Dequeue(Old)) Old.Reset();
    if(Layer){
        check(!S.Work.IsValid());
        S.Work=Async(EAsyncExecution::ThreadPool,[Layer]{
            auto Result=MakeUnique<FMusicLayer>();
            Result->Render(Layer);
            return Result;
        });
    }
}

void FMusicStream::Accent(EBeat Beat)
{
    if(int32(Beat)<BeatCount) State->Events.Enqueue(int32(Beat));
}

void FMusicStream::CancelAccent()
{
    State->Events.Enqueue(INDEX_NONE);
}

void FMusicStream::Fill(TArray<int16>& PCM,int32 Frames)
{
    State->Receive();
    PCM.SetNumUninitialized(2*Frames,EAllowShrinking::No);
    for(int32 I=0;I<Frames;++I){
        const FVector2f LR=State->Step();
        PCM[2*I]=int16(FMath::Clamp(FMath::RoundToInt32(LR.X),-32767,32767));
        PCM[2*I+1]=int16(FMath::Clamp(FMath::RoundToInt32(LR.Y),-32767,32767));
    }
}
}
