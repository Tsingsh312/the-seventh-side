#pragma once
#include "CoreMinimal.h"

namespace DiceTable
{
    // One chapter of the story and the dice that arrive with it.
    // 1..9 are the heroes' own, hero*3+layer. 10..18 are the bosses', 10+BossId.
    struct FChapters
    {
        static constexpr int32 Role=9, Count=18;
        // Bit n stands for chapter n.
        int32 Reached=0, Shown=0;
        // Dice an older save had already unlocked outside its chapters.
        TArray<int32> Kept;
        // Joined the pool and not looked at yet.
        TArray<int32> Unseen;

        static constexpr int32 Bit(int32 Id) {return 1<<Id;}
        static constexpr int32 All() {return ((1<<(Count+1))-1)&~1;}
        static bool Valid(int32 Mask) {return !(Mask&~All());}
        // Every chapter of the first `Layer` layers, heroes and bosses.
        static int32 Upto(int32 Layer);
        static TArray<int32> Dice(int32 Id);

        void Reach(int32 Hero,int32 Layer,int32 BossId);
        // The one a run that just ended should play, 0 for none.
        int32 Next(int32 Hero) const;
        void Show(int32 Id);
        bool Has(int32 Kind) const;

        // Older progress: Records and Depth as they stand in the folio.
        static FChapters Inherit(int32 Records,const int32 (&Depth)[3]);
        FString Print() const;
        bool Read(const FString& Line);
    };
}
