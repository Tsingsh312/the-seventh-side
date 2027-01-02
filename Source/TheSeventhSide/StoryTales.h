#pragma once

#include "SceneKey.h"
#include "StoryText.h"

namespace DiceTable
{
    enum class EPage : uint8 { Prose, Letter, Ledger, Log };
    enum class EGain : uint8 { None, Dice, OwnDice, Gear, Remove, Item };

    struct FTaleChoice
    {
        Story::FLine Act;
        int32 HP, Gold;
        EGain Gain;
        Story::FLine After;
        // The piece EGain::Item promises.
        int32 Piece=-1;
    };

    struct FTale
    {
        Story::FLine Title;
        EPage Page;
        ESite Site;
        TArray<Story::FLine> Lines;
        TArray<FTaleChoice> Choices;
    };

    // Stable Pages.txt bit positions. Ruins 2*side+page, heroes 12+3*hero+chapter,
    // then three pages on the road for each layer.
    constexpr int32 RoadFirst=21, TaleCount=30;
    constexpr int32 TaleMask=(1<<TaleCount)-1;
    const FTale& Tale(int32 Id);
    // The archive tab a page sits under: six ruins, three heroes, the road.
    constexpr int32 TaleGroups=10;
    constexpr int32 TaleGroup(int32 Id){return Id<12?Id/2:Id<RoadFirst?6+(Id-12)/3:9;}
    FString ChoiceRule(const FTaleChoice& Choice);
    FString TaleDelta(int32 HP,int32 Gold);
    const TCHAR* Reconcile(int32 Side,int32 Records,int32 Pages);

    namespace TaleBook
    {
        int32 Read(const FString& Path);
        bool Merge(const FString& Path,int32 Pages);
        FString Path(bool FloorCheck);
    }
}
