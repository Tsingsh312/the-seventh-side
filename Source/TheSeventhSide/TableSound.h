#pragma once
#include "CoreMinimal.h"

// Every sound in the game is computed. Nothing here touches the audio device,
// so the clips can be rendered and measured without a window.
namespace DiceTable::Sound
{
    enum class EMatter:uint8 {Ceramic, Wood, Metal, Glass, Stone, Count};
    EMatter MatterOf(const FString& Body);

    constexpr int32 Rate=44100, BedRate=32000;
    constexpr int32 Matters=int32(EMatter::Count);
    constexpr int32 Steps=15, Takes=3, Ranks=6;

    // Families of clips sit side by side in one list.
    enum EClip:int32
    {
        Climb=0,                        // One note per step of a chain.
        KnockDie=Climb+Steps,           // Die on die, by matter and take.
        KnockFelt=KnockDie+Matters*Takes,
        Combo=KnockFelt+Matters*Takes,  // By rank, weakest first.
        GateOpen=Combo+Ranks,
        Bubble, Chirp, Slide, Stamp, Cog, Swing,
        Light, Solid, Heavy, Finish, Hurt, Guarded,
        ClipCount
    };

    TArray<int16> Render(int32 Clip);
    // Playback gains the level tests share with the table.
    constexpr float BedMix=.12f;
    // Three dB over the first cut, so a chain stays above the music.
    constexpr float ClimbGain(int32 Step) {return (.075f+.006f*Step)*1.4125375f;}
    // Two channels, interleaved. The end runs into the start without a seam.
    TArray<int16> RenderBed(int32 Layer);

    // Clips are prepared away from the game thread. Asking early renders one
    // on the spot. A bed that is not ready yet comes back as null.
    void Warm();
    const TArray<int16>& Get(int32 Clip);
    const TArray<int16>* GetBed(int32 Layer);

    // 0 for nothing worth hearing, up to six for six of a kind.
    int32 RankOf(int32 ComboRow);

    enum class EWeight:uint8 {None, Light, Solid, Heavy, Finish};
    EWeight WeightOf(int32 Hit,int32 MaxHP,int32 Left);

    // The settings line on disk. The first three marks are the old format.
    struct FPreferences
    {
        static constexpr int32 Full=4;
        bool bSound=true, bTrails=true, bExamples=true, bShake=true;
        int32 Volume=Full, Ambience=Full, Music=Full;
        // Story text language. An eighth digit, written only when it is English.
        bool bEnglish=false;
        bool Read(const FString& Line);
        FString Print() const;
        static float Gain(int32 Level);
    };
}
