#pragma once
#include "CombatPaint.h"

namespace DiceTable
{
    // What a life bar is showing right now. Everything eases toward the real
    // numbers, so a hit reads as a drain and a shield as something raised.
    struct FGaugeState
    {
        float Life=-1, Trail=0, Shield=0, Scale=0, Swell=0;
        int32 Last=0;
    };

    // Life first, then the shield laid on right behind it in blue, then the
    // shield itself with its number. Left is the start of the bar's centre line.
    struct FLifeGauge
    {
        static constexpr float Width=300, Height=15, Lean=6;
        static FVector2D Crest(FVector2D Left){return Left+FVector2D(Width+31,-5);}
        static void Draw(FCombatPaint& B,FVector2D Left,const FString& Name,int32 HP,int32 Max,int32 Shield,
                         FGaugeState& State,float Dt);
        // A leaning strip with feathered edges, shaded from top to bottom.
        static void Strip(const FCombatPaint& B,FVector2D Left,float Span,float Tall,FLinearColor High,FLinearColor Low);
        static void Plate(const FCombatPaint& B,FVector2D Center,float Size,float Alpha);
    };
}
