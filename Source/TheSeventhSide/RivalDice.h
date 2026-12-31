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

        // Rival 0..3 are the first ordinary opponents and the first elite,
        // 4..12 the nine bosses, 13..18 later opponents, 19..21 later elites.
        static constexpr int32 FirstLook=200, FirstBoss=4, FirstLate=13, Rivals=22, Most=9;
        static int32 LookOf(int32 Rival,bool bGuard){return FirstLook+2*Rival+int32(bGuard);}
        static bool Is(int32 Kind){return Kind>=FirstLook && Kind<FirstLook+2*Rivals;}
        // Stage is the map zone 0..2 within the layer, below zero for the very
        // first fight. Mild keeps the numbers of a run begun before the first
        // two layers were raised. Old also keeps the bosses of a run begun before the late cast.
        static int32 CountFor(int32 Rival,int32 Layer,bool bOld=false,bool bMild=false);
        static FRivalDie Get(int32 Rival,int32 Layer,int32 Stage,int32 Slot,int32 Round=1,bool bOld=false,bool bMild=false);
        // Zero where the layer's usual life applies.
        static int32 LifeOf(int32 Rival,bool bMild=false);
        // The one line a player needs when the numbers change between rounds.
        static const TCHAR* Habit(int32 Rival);
    };

    // Same contract as DressDie. Numbers past six are engraved as figures.
    const TCHAR* RivalBody(int32 Look);
    bool DressRival(UProceduralMeshComponent* Mesh,const FString& Numbers,int32 Look,const FString& PreviousNumbers);
}
