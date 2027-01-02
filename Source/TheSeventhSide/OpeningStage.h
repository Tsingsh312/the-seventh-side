#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UCameraComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

// Camera-owned blendables. Detaching a pass also releases its strong reference.
struct FOpeningStage
{
    void Sky(UCameraComponent& Camera, bool Show, int32 Count);
    void Pose(float Tilt, float Shift, bool AwaitLast);
    // The opening only: layers waking, the head going down, the light breathing.
    void Wake(float Alive, float Dive, float Breath);
    // The hand painting laid over the layers, opened up to Reveal. Frame picks
    // one of its two drawings. False when there is no painting to show.
    bool Canvas(float Reveal, float Warm, int32 Frame);

    TWeakObjectPtr<UMaterialInstanceDynamic> Layers;
    int32 Cracks=0;
    TStrongObjectPtr<UTexture2D> Art[2], Order, Edge;
    bool bLooked=false, bArt=false, bTold=false;
};

// The run opens on the painting and ends looking at the empty seat, in one take.
// Only time lives here, so a skipped run lands exactly where a watched one does.
struct FOpeningFlow
{
    enum class EPhase : uint8 { Off, Painting, Moving };
    // Lead is the still picture shown when there is nothing to choose first.
    static constexpr float Lead=.35f, Waking=1.6f, DiveFrom=1.1f, End=3.2f, Stow=.2f, SkipAfter=.18f;
    // By now the reveal has crossed every visible edge of the die, so the
    // layers can move without pulling it away from its painting.
    static constexpr float Clear=.8f;

    EPhase Phase=EPhase::Off;
    float Age=0, Still=0, Moved=0;
    // What lay on the page when it was chosen, so it can be put away.
    TArray<int32> Cards;

    bool Busy() const { return Phase!=EPhase::Off; }
    bool Moving() const { return Phase==EPhase::Moving; }
    void Hold() { *this=FOpeningFlow{}; Phase=EPhase::Painting; }
    void Release(float Wait)
    {
        if(Phase!=EPhase::Painting) return;
        Phase=EPhase::Moving;
        Age=-Wait;
        Moved=0;
    }
    bool Skip()
    {
        if(!Moving() || Moved<SkipAfter) return false;
        Age=End;
        return true;
    }
    // True once, on the step that lands.
    bool Advance(float Dt)
    {
        if(Phase==EPhase::Painting) Still+=Dt;
        if(Phase!=EPhase::Moving) return false;
        Moved+=Dt;
        Age=FMath::Min(End,Age+Dt);
        if(Age<End) return false;
        Phase=EPhase::Off;
        return true;
    }
    float Alive() const { return Phase!=EPhase::Painting ? FMath::Clamp((Age-Clear)/(Waking-Clear),0.f,1.f) : 0.f; }
    float DiveRun() const { return Phase!=EPhase::Painting ? FMath::Clamp((Age-DiveFrom)/(End-DiveFrom),0.f,1.f) : 0.f; }
    float Dive() const { return FMath::SmoothStep(0.f,1.f,DiveRun()); }
    // How far the painting has opened into the place it shows. The cards are
    // put away first.
    float Reveal() const { return Phase!=EPhase::Painting ? FMath::Clamp((Age-Stow)/(Waking-Stow),0.f,1.f) : 0.f; }
    // The opened sky keeps the painting's warmth, and has lost it by the clouds.
    float Warmth() const { return 1.f-FMath::SmoothStep(.9f,1.7f,Phase!=EPhase::Painting ? Age : 0.f); }
    float Breath() const { return FMath::Sin(Still*1.4f)*(1.f-Alive()); }
};
