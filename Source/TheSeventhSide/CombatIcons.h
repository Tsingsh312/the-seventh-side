#pragma once
#include "CoreMinimal.h"

class UCanvas;
class UTexture2D;

namespace DiceTable
{
    // Fades the whole fight HUD in together. One outside DrawHUD.
    inline float HudOpacity=1.f;
    enum class ECombatIcon : uint8 {
        Shield, Sword, Heart, Hold, Release, Back, Rotate, Die, Reroll, Bag, Close,
        Check, MouseLeft, MouseRight, Spark, Skull, Lens, Flame, Halo, Plate, Beacon, Wave, Count
    };
    UTexture2D* CombatIcons();
    void CombatIcon(UCanvas* Canvas,ECombatIcon Icon,float X,float Y,float Size,FLinearColor Tint,float Angle=0.f);
    void FaceIcon(UCanvas* Canvas,int32 Value,float X,float Y,float Size,FLinearColor Tint);
    // Physical pixels, relative to the centre of the rectangle.
    void SoftRect(UCanvas* Canvas,FVector2D Center,float Width,float Height,float Radius,FLinearColor Color);
}
