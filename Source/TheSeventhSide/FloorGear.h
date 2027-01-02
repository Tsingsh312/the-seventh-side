#pragma once

#include "CoreMinimal.h"
#include "FloorHeroes.h"

namespace DiceTable
{
    struct FFloorResult;

    struct FFloorGear
    {
        static constexpr int32 Count=42;
        static constexpr int32 Lead=9, Debt=12, Chain=13, Developer=14, Ledger=15;
        static constexpr int32 Ticket=22, Tincture=23, Latch=24, Watch=25, Bread=26;
        static constexpr int32 Basket=30, TurnedBag=31, Wager=32, Bowstring=33, Pawn=34, Rivets=35;
        static constexpr int32 Candle=36, Bottle=37, Frame=38, Bounty=39, ChairLeg=40, Splinter=41;
        // What the table did this round, which the scored values alone cannot tell.
        struct FRound
        {
            int32 Drawn=0, Edited=0;
            bool bAllOut=false, bRaised=false;
        };
        static const TCHAR* Name(int32 Id);
        static const TCHAR* Info(int32 Id);
        static bool Risk(int32 Id);
        // The reference lists only bonuses guaranteed by a particular combination.
        static FFloorHeroes::FReward ComboReward(int32 Hero, int32 Row, TConstArrayView<int32> Gear);
        static int32 FirstCombo(const FFloorHeroes::FReward& Scatter){
            return Scatter.Attack || Scatter.Block ? 0 : 1;
        }
        static void Apply(TConstArrayView<int32> Gear, FFloorResult& Out, int32 BagSize,
                          int32 RerollMask, int32 Newcomers, int32 Kept=0, const FRound& Round={});
    };
}
