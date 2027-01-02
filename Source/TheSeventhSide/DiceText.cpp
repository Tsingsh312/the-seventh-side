#include "DiceText.h"
#include "CombatIcons.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/CompositeFont.h"

namespace
{
    // Use Canvas's own Slate measurement so Chinese fallback and Latin text
    // have identical metrics in layout and rendering.
    struct FDiceLabel final : FCanvasTextStringViewItem
    {
        using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
        using FCanvasTextStringViewItem::GetTextSize;
    };

    // The Windows build uses the installed typeface without redistributing it.
    // Use UE's packaged Roman and italic fonts on stripped-down Windows images.
    enum class EFace : uint8 {Roman,Italic,Chinese};
    UFont* MenuFace(EFace Style)
    {
        // FCanvasSimpleTextItem requires a UFont even when the typeface is
        // specified by a composite font. Recreate if the transient font is GC'd.
        static TWeakObjectPtr<UFont> Fonts[3];
        auto& Cached=Fonts[int32(Style)];
        if(auto* Existing=Cached.Get()) return Existing;
        const bool Slanted=Style==EFace::Italic;
        {
            const FString Dir=FPlatformMisc::GetEnvironmentVariable(TEXT("WINDIR"))/TEXT("Fonts");
            FString File=Dir/(Slanted?TEXT("constani.ttf"):TEXT("constan.ttf"));
            if(!FPaths::FileExists(File)) File=Dir/(Slanted?TEXT("georgiai.ttf"):TEXT("georgia.ttf"));
            if(!FPaths::FileExists(File))
                File=FPaths::EngineContentDir()/TEXT("Slate/Fonts")/(Slanted?TEXT("Roboto-Italic.ttf"):TEXT("Roboto-Light.ttf"));
            if(Style==EFace::Chinese){
                File=FPaths::ProjectContentDir()/TEXT("Fonts/NotoSerifSC-Subset.ttf");
                if(!FPaths::FileExists(File)){
                    UE_LOG(LogTemp,Error,TEXT("Font not found %s"),*File);
                    File=FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf");
                }
            }
            auto* Face=NewObject<UFont>(GetTransientPackage());
            Face->FontCacheType=EFontCacheType::Runtime;
            Face->GetMutableInternalCompositeFont()=FCompositeFont(FName(TEXT("Book")),File,EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
            Cached=Face;
            return Face;
        }
    }

    FSlateFontInfo DisplayFont(float Px,float Dpi,int32 Tracking,EFace Style)
    {
        FSlateFontInfo Info(MenuFace(Style),FMath::Max(1.f,FMath::RoundToFloat(Px)*72.f/(FontConstants::RenderDPI*Dpi)));
        Info.LetterSpacing=Tracking;
        return Info;
    }

    FSlateFontInfo DiceFont(const UFont& Font, float PixelHeight, float Dpi)
    {
        FSlateFontInfo Info=Font.GetLegacySlateFontInfo();
        // Rasterize at the final size. Scaling a previously cached 10 pt glyph
        // with FCanvasTextItemBase::Scale stretches its texture.
        Info.Size=FMath::Max(1.f, FMath::RoundToFloat(PixelHeight)*72.f/(FontConstants::RenderDPI*Dpi));
        return Info;
    }
}

FDiceText::FDiceText(UCanvas* Canvas) : Target(Canvas ? Canvas->Canvas : nullptr) {}

void FDiceText::Draw(const FString& Text, float X, float Y, float PixelHeight,
                     FLinearColor Color, float Align) const
{
    const UFont* Font=GEngine ? UEngine::GetMediumFont() : nullptr;
    Color.A*=DiceTable::HudOpacity;
    if(!Target || !Font || Text.IsEmpty() || PixelHeight<=0 || Color.A<=0) return;
    const float Dpi=Target->GetDPIScale();
    FDiceLabel Item(FVector2D::ZeroVector, FStringView(Text), DiceFont(*Font,PixelHeight,Dpi), Color);
    const FVector2D Size=Item.GetTextSize(Dpi);
    // Canvas applies Dpi to the origin internally. Snap in physical pixels first.
    Item.Position=FVector2D(FMath::RoundToDouble(X-Align*Size.X), FMath::RoundToDouble(Y-.5*Size.Y))/Dpi;
    Target->DrawItem(Item);
}

float FDiceText::Width(const FString& Text, float PixelHeight) const
{
    const UFont* Font=GEngine ? UEngine::GetMediumFont() : nullptr;
    if(!Target || !Font || Text.IsEmpty() || PixelHeight<=0) return 0.f;
    const float Dpi=Target->GetDPIScale();
    const FDiceLabel Item(FVector2D::ZeroVector, FStringView(Text), DiceFont(*Font,PixelHeight,Dpi), FLinearColor::White);
    return static_cast<float>(Item.GetTextSize(Dpi).X);
}

void FDiceText::Display(const FString& Text,float X,float Y,float PixelHeight,FLinearColor Color,
                        float Align,int32 Tracking,bool Italic) const
{
    Color.A*=DiceTable::HudOpacity;
    if(!Target || Text.IsEmpty() || Color.A<=0) return;
    const float Dpi=Target->GetDPIScale();
    FDiceLabel Item(FVector2D::ZeroVector,FStringView(Text),DisplayFont(PixelHeight,Dpi,Tracking,Italic?EFace::Italic:EFace::Roman),Color);
    const FVector2D Size=Item.GetTextSize(Dpi);
    Item.Position=FVector2D(FMath::RoundToDouble(X-Align*Size.X),FMath::RoundToDouble(Y-.5*Size.Y))/Dpi;
    Target->DrawItem(Item);
}

void FDiceText::Title(const FString& Text,float X,float Y,float PixelHeight,FLinearColor Color,
                      float Align,int32 Tracking) const
{
    Color.A*=DiceTable::HudOpacity;
    if(!Target || Text.IsEmpty() || Color.A<=0) return;
    const float Dpi=Target->GetDPIScale();
    FDiceLabel Item(FVector2D::ZeroVector,FStringView(Text),DisplayFont(PixelHeight,Dpi,Tracking,EFace::Chinese),Color);
    const FVector2D Size=Item.GetTextSize(Dpi);
    Item.Position=FVector2D(FMath::RoundToDouble(X-Align*Size.X),FMath::RoundToDouble(Y-.5*Size.Y))/Dpi;
    Target->DrawItem(Item);
}

float FDiceText::TitleWidth(const FString& Text,float PixelHeight) const
{
    if(!Target || Text.IsEmpty()) return 0;
    const float Dpi=Target->GetDPIScale();
    const FDiceLabel Item(FVector2D::ZeroVector,FStringView(Text),DisplayFont(PixelHeight,Dpi,0,EFace::Chinese),FLinearColor::White);
    return Item.GetTextSize(Dpi).X;
}

float FDiceText::DisplayWidth(const FString& Text,float PixelHeight,int32 Tracking,bool Italic) const
{
    if(!Target || Text.IsEmpty()) return 0;
    const float Dpi=Target->GetDPIScale();
    const FDiceLabel Item(FVector2D::ZeroVector,FStringView(Text),DisplayFont(PixelHeight,Dpi,Tracking,Italic?EFace::Italic:EFace::Roman),FLinearColor::White);
    return Item.GetTextSize(Dpi).X;
}
