#pragma once
#include "CoreMinimal.h"

namespace DiceTable::Sound
{
    enum class EBeat : uint8 { Prologue, BossHalf, BossFall, Defeat, Ending };
    struct FMusicScene { int32 Layer=1; bool bCombat=false, bBoss=false, bHalf=false, bMenu=false; };
    struct FStemMix { float Pad=0, Motif=0, Pulse=0, Boss=0, Close=0; };

    constexpr int32 MusicRate=16000;
    constexpr int32 MusicBPM=64;
    constexpr int32 FramesPerBeat=MusicRate*60/MusicBPM;
    constexpr int32 MusicFrames=48*FramesPerBeat;
    constexpr int32 StemCount=5;
    constexpr int32 BeatCount=int32(EBeat::Ending)+1;
    // Ten dB under a chain of effects, down fast and back slowly. Seconds.
    constexpr float DuckGain=.31622777f;
    constexpr float DuckAttack=.15f;
    constexpr float DuckRelease=.6f;

    float SceneTrim(const FMusicScene& Scene);
    FStemMix MixFor(const FMusicScene& Scene);
    FMusicScene MusicScene(int32 Layer,bool Menu,bool Combat,bool Boss,int32 HP,int32 MaxHP);
    TArray<int16> RenderStem(int32 Layer,int32 Stem);
    TArray<int16> RenderBeat(EBeat Beat);

    struct FMusicLayer
    {
        int32 Layer=0;
        TArray<int16> Stem[StemCount];
        void Render(int32 InLayer);
        // Frame, not interleaved sample. Output in signed 16-bit units, before rounding.
        FVector2f Sample(int32 Frame,const FStemMix& Mix,float Menu) const;
    };

    // One mixer per mode. Update and Accent run on the game thread.
    // Fill has exactly one consumer, the procedural audio callback.
    class FMusicStream
    {
    public:
        FMusicStream();
        ~FMusicStream();
        void Update(FMusicScene Scene,float Gain,bool Chain);
        void Accent(EBeat Beat);
        void CancelAccent();
        void Fill(TArray<int16>& PCM,int32 Frames);
    private:
        struct FState;
        TUniquePtr<FState> State;
    };
}
