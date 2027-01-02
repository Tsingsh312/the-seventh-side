#pragma once

#include "CoreMinimal.h"
#include "FloorHeroes.h"

namespace DiceTable
{
    struct FFloorDie
    {
        // IDs are permanent save keys. The atlas sorts them independently.
        static constexpr int32 Count=130;
        static constexpr int32 ActiveCount=109;
        // Two plain dice per hero open every run and never appear as loot.
        static constexpr int32 FirstStarter=114, FirstDrawer=120, Carbon=129;
        // A pip is stored as '0' plus its value, so it stays printable up to here.
        static constexpr int32 MaxFace=60;
        static bool Starter(int32 Kind){return Kind>=FirstStarter && Kind<FirstDrawer;}
        // Attack or defense belongs to the die, wherever it lands.
        static bool Guards(int32 Kind);
        static bool Active(int32 Kind);
        static int32 OwnerOf(int32 Kind);
        static int32 TierOf(int32 Kind);
        // The story chapter that brings this die, 0 for one open from the start.
        static int32 ChapterOf(int32 Kind);
        // The old layered pool, kept for runs and saves begun under it: zero
        // from the start, 1..3 once that layer had been cleared.
        static int32 LayerOf(int32 Kind);
        FFloorDie(int32 InKind=0);
        int32 Kind;
        FString Faces;
        bool bCursedLocked=false, bArtisanModified=false;
        bool bCopy=false; // Made during a fight and gone when it ends.
        int32 Liquid=0;
        FString Name() const;
        FString Info() const;
        int32 RerollValue(int32 First, int32 Raw) const;
        static FString FaceList(const FString& Numbers);
        FString Label() const;
        bool HasFace(int32 Value) const;
    };

    struct FFloorMod
    {
        FString Label;
        int32 Kind=0;
        TArray<int32> Values;
        int32 SpecialSlot=INDEX_NONE;
        int32 SourceSlot=INDEX_NONE; // The die acting, not necessarily its first target.
    };

    struct FFloorResult
    {
        TArray<int32> Values;
        int32 Attack=0, Block=0, Pass=0;
        FString Extra;
        TArray<int32> ActiveGear;
        TArray<int32> TriggerKinds;
        int32 ComboRow=INDEX_NONE, IsolatedMask=0, DisabledMask=0;
        int32 Pierce=0, Shadow=0, Energy=0, Cleansed=0, SpentMarks=0;
        int32 GuardMask=24; // Slots whose pips count as block.
        bool bScatter=false; // Five different pips. Pays next to a pair.
        // What the opponent's own rule did to this hand. Threat and Ward move
        // the enemy's strike and next shield, Dock and Shed were taken off the
        // player's sums already. LawMask names the dice it touched.
        int32 Threat=0, Ward=0, Dock=0, Shed=0, LawMask=0;
        bool bLaw=false;
        bool bAnswered=false; // The hand met the rule's own answer.
        int64 Rank(int32 EnemyHP,int32 Shield,int32 Incoming) const;
    };

    struct FFloorChain
    {
        TArray<FFloorMod> Steps;
        FFloorResult Final; // Hand score before fight-specific gear and debt.
    };

    // Bag indices are stable entity IDs for the duration of a fight.
    // Each fight starts with a fresh hand. bTimeUsed is read for save compatibility.
    struct FFloorHand
    {
        // Every deal is Full dice. Draw effects may reach Table.
        static constexpr int32 Full=6, Table=10;
        TArray<int32> Slots;
        // Rounds dealt before dice had roles used slots 3 and 4 for defense.
        bool bRoles=false;
        // Pips written down by dice that went back into the bag this round.
        int32 BankAttack=0, BankBlock=0, Drawn=0;
        bool bTimeUsed=false;
        int32 Relay=0;
        int32 HP=90, Carry=0, Marks=0, Kept=0, Noise=0;
        bool bPlateSpent=false;
        TArray<int32> PriorRoll;
        int32 LastMask=0;
        bool bMoreRerolls=false;

        void Draw(const TArray<FFloorDie>& Bag, FRandomStream& Random, bool bFirstFight,int32 Opening=Full);
        int32 All() const {return (1<<Slots.Num())-1;}
        bool Guard(const TArray<FFloorDie>& Bag,int32 Slot) const {
            return bRoles?Slots.IsValidIndex(Slot) && FFloorDie::Guards(Bag[Slots[Slot]].Kind):Slot==3 || Slot==4;
        }
        int32 GuardsOf(const TArray<FFloorDie>& Bag,TConstArrayView<int32> Ids) const;
        // One more die joins the landed hand, or takes the place of a returned one.
        TConstArrayView<int32> Landed() const {return Current;}
        // On the table now, not last round. Nobody is new in the first round.
        bool Fresh(int32 Slot) const {return !PrevSlots.IsEmpty() && !PrevSlots.Contains(Slots[Slot]);}
        // Different dice thrown again this round, and last round's combination.
        int32 Thrown() const {return FMath::CountBits(uint32(Rerolled));}
        int32 LastRow(const TArray<FFloorDie>& Bag) const;
        int32 Extend(int32 Id);
        void Return(const TArray<FFloorDie>& Bag,int32 Slot,int32 Id);
        void LandDrawn(int32 Slot,int32 Value);
        void AllowReroll();
        void Renew();
        int32 RolledValue(const TArray<FFloorDie>& Bag, int32 Slot, int32 Raw) const;
        void Land(const TArray<int32>& Values, int32 RerollMask);
        TArray<FFloorMod> Mods(const TArray<FFloorDie>& Bag) const;
        FFloorChain AutoMods(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<int32> Gear,
                             TFunctionRef<int64(const FFloorResult&)> Rank) const;
        void Commit(const FFloorChain& Chain);
        FFloorHeroes::FReward ComboReward(const TArray<FFloorDie>& Bag, int32 Hero, int32 Row,
                                          TConstArrayView<int32> Gear={}) const;
        FFloorResult Preview(const TArray<FFloorDie>& Bag, int32 ModIndex, int32 Hero,
                             TConstArrayView<int32> Gear={}) const;
        void Commit(const TArray<FFloorDie>& Bag, int32 ModIndex, int32 Hero,
                    TConstArrayView<int32> Gear={});

    private:
        friend struct FRunSnapshot;
        TArray<FFloorMod> CollectMods(const TArray<FFloorDie>& Bag,int32 Source,int32 Sacrificed) const;
        void SignatureMods(const TArray<FFloorDie>& Bag,int32 Source,int32 Sacrificed,
                           TFunctionRef<void(int32,int32,int32,int32,int32)> Add) const;
        FFloorResult Score(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<int32> Gear,
                           TConstArrayView<FFloorMod> Steps) const;
        FFloorHeroes::FReward SignatureCombo(const TArray<FFloorDie>& Bag,int32 Hero,int32 Row) const;
        void DrawScore(const TArray<FFloorDie>& Bag,FFloorResult& Out,TFunctionRef<void(int32)> Note) const;
        void SignatureScore(const TArray<FFloorDie>& Bag,int32 Hero,FFloorResult& Out,TFunctionRef<void(int32)> Note) const;
        void ScoreRelics(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<FFloorMod> Steps,FFloorResult& Out,TFunctionRef<void(int32)> Note) const;
        bool bOpeningFight=false, bEvenUsed=false, bCommitted=false;
        int32 Rerolled=0;
        TArray<int32> First, Current, PrevSlots, PrevValues;
        FFloorResult Settled;
    };
}
