#pragma once

#include "CoreMinimal.h"
#include "FloorHeroes.h"

namespace DiceTable
{
    struct FFloorResult;

    struct FFloorGear
    {
        static constexpr int32 Count=30;
        static constexpr int32 Lead=9, Debt=12, Chain=13, Developer=14, Ledger=15;
        static constexpr int32 Ticket=22, Tincture=23, Latch=24, Watch=25, Bread=26;
        static const TCHAR* Name(int32 Id);
        static const TCHAR* Info(int32 Id);
        static bool Risk(int32 Id);
        // The reference lists only bonuses guaranteed by a particular combination.
        static FFloorHeroes::FReward ComboReward(int32 Hero, int32 Row, TConstArrayView<int32> Gear);
        static int32 FirstCombo(const FFloorHeroes::FReward& Scatter){
            return Scatter.Attack || Scatter.Block ? 0 : 1;
        }
        static void Apply(TConstArrayView<int32> Gear, FFloorResult& Out, int32 BagSize,
                          int32 RerollMask, bool bSubstitution, int32 Kept=0);
    };
}
