#pragma once
#include "CoreMinimal.h"

namespace DiceTable
{
    // One rule for each elite and boss. Every one of them can be answered with
    // what the player already does: keeping, rerolling or changing the hand.
    enum class ERivalLaw : uint8
    {
        None,
        Twins,   // Two sets of equal pips halve its strike.
        Tether,  // Each die thrown again adds to its strike.
        Convoy,  // Shield left standing stays under the new one.
        Shade,   // The highest attack die counts as one pip.
        Toll,    // Every third round strikes twice as hard, unless three of a kind answers it.
        Chase,   // Leaps at the highest die. A guard die there halves it.
        Weigh,   // An attack far above the block loses half of the excess.
        Tax,     // High dice pay into its next shield.
        Copyist, // Repeating last round's combination halves the attack.
        Borrow,  // A round without a reroll weakens its strike.
        Erase,   // One pip is worth nothing this round.
        Invert,  // Even rounds read every die as seven minus its pips.
        Vacant,  // Lone dice add their pips to its strike.
        Count
    };

    // Break is the answer that turns it, Late how it tightens past half life.
    // Only bosses have both.
    struct FRivalLaw { const TCHAR* Name; const TCHAR* Rule; const TCHAR* Break=TEXT(""); const TCHAR* Late=TEXT(""); };
    const FRivalLaw& RivalLaw(ERivalLaw Law);
    // Numbered like FRivalDie: elites 3 and 19..21, bosses 4..12.
    ERivalLaw LawOf(int32 Rival);
}
