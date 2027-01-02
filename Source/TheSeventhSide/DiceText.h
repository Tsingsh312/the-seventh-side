#pragma once

#include "CoreMinimal.h"

class FCanvas;
class UCanvas;

// Construct on the stack inside DrawHUD. All coordinates and em sizes are viewport pixels.
class FDiceText
{
public:
    explicit FDiceText(UCanvas* Canvas);
    void Draw(const FString& Text, float X, float Y, float PixelHeight,
              FLinearColor Color, float Align=0.5f) const;
    void Display(const FString& Text,float X,float Y,float PixelHeight,FLinearColor Color,
                 float Align=0.f,int32 Tracking=0,bool Italic=false) const;
    float DisplayWidth(const FString& Text,float PixelHeight,int32 Tracking=0,bool Italic=false) const;
    float Width(const FString& Text, float PixelHeight) const;
    // Chinese serif for names and headings. The packaged subset covers the
    // characters used in this source folder.
    void Title(const FString& Text,float X,float Y,float PixelHeight,FLinearColor Color,
               float Align=0.f,int32 Tracking=0) const;
    float TitleWidth(const FString& Text,float PixelHeight) const;

private:
    FCanvas* Target;
};
