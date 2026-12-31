#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;

namespace DiceTable
{
    // Dice of the opponents. They never enter a bag or a save, so their looks
    // are numbered past every real die. Only numbers differ: no traits.
    struct FRivalDie
    {
        FString Faces;
        bool bGuard=false;
        int32 Look=0;

        // Rival 0..3 are the ordinary opponents, 4..12 the nine bosses.
        static constexpr int32 FirstLook=200, Rivals=13, Most=9;
        static int32 LookOf(int32 Rival,bool bGuard){return FirstLook+2*Rival+int32(bGuard);}
        static bool Is(int32 Kind){return Kind>=FirstLook && Kind<FirstLook+2*Rivals;}
        static int32 CountFor(int32 Layer){return 3+2*FMath::Clamp(Layer,1,3);}
        // Stage is the map zone 0..2 within the layer.
        static FRivalDie Get(int32 Rival,int32 Layer,int32 Stage,int32 Slot);
    };

    // Same contract as DressDie. Numbers past six are engraved as figures.
    bool DressRival(UProceduralMeshComponent* Mesh,const FString& Numbers,int32 Look,const FString& PreviousNumbers);
}
