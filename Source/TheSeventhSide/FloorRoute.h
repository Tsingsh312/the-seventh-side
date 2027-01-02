#pragma once

#include "FloorDice.h"
#include "Chapters.h"

namespace DiceTable
{
    // The bag stays intact during combat. Its indices only change between encounters.
    struct FFloorRoute
    {
        // The opening bag is also the smallest one a run may shrink to.
        static constexpr int32 MinBag=4;
        FRandomStream Random;
        TArray<FFloorDie> Bag;
        int32 HP=90, EnemyHP=0, MaxEnemyHP=0, Enemy=0, Cap=10;
        int32 Fights=0, Wins=0, Bandages=0, Stage=0, Nodes=0;
        int32 Mementos=0;
        int32 Layer=1, Difficulty=0, Gold=0, PaidRemovals=0, PriorFights=0, Marks=0;
        int32 BossId=0, ShopGear=INDEX_NONE, ShopSold=0;
        TArray<int32> Copies, ShopDice;
        bool bShopRolled=false, bLegacyMap=false, bFewShops=false;
        // Set until the next layer by a save older than the late opponents.
        bool bOldCast=false;
        // Same for one older than the random roads.
        bool bOldRoads=false;
        // Same for one older than the pages.
        bool bOldTales=false;
        // The page being read, -1 for none. Step 0 is the body, 1 what followed.
        int32 Tale=INDEX_NONE, TaleStep=0, TalePick=INDEX_NONE;
        // Pages read in this run, and everything known when it began plus those.
        int32 Heard=0, Shelf=0;
        bool ReadingTale() const;
        bool CanTurn(int32 Pick) const;
        int32 TaleOption() const;
        // The choice as it will settle here: an empty pool is swapped at the door.
        struct FSettled {int32 HP, Gold; uint8 Gain; int32 Piece=-1;};
        FSettled SettledChoice(int32 Pick) const;
        // Layers cleared so far, now or in earlier runs: by this hero for the
        // hero's own dice, by anyone for the shared ones. Three opens them all.
        int32 Opened=3, Shared=3;
        // Chapters shown when this run began, and the dice an older save keeps.
        // -1 is a run begun under the layered pool above, which it keeps.
        int32 Chapters=-1;
        TArray<int32> Kept;
        // Whether a die is in this run's pool.
        bool Unlocked(int32 Kind) const;
        // Dice that would join if this layer were cleared for the first time.
        int32 Awaiting() const;
        // Round of the current fight, one-based. Zero before the first deal.
        int32 Turn=0;
        bool bLegacyRound=false; // Preserve a pre-v4 combat hand until the next deal.
        int32 Hero=0, PendingGear=INDEX_NONE;
        TArray<int32> Gear;
        bool bCombat=false, bEnded=false, bWon=false;
        FString Title, Note;
        TArray<FString> Options;

        // The boon picked before the first fight, -1 for none. BoonLeft counts
        // the fights the old armor still covers, or the wins until the boon's
        // blank die is gone.
        static constexpr int32 Boons=9;
        static constexpr int32 BoonCoins=0, BoonLuggage=1, BoonExtra=2, BoonKnife=3, BoonArmor=4,
            BoonYears=5, BoonWager=6, BoonBlank=7, BoonTrade=8;
        static constexpr int32 BoonCoinsGold=40, BoonArmorBlock=8, BoonArmorFights=3,
            BoonYearsCost=20, BoonWagerCost=15, BoonBlankGold=60, BoonBlankFights=2, BoonTradeCost=10;
        int32 Boon=INDEX_NONE, BoonLeft=0;
        bool bBoonOpen=false;
        // Two small gifts and one wager, fixed by the run seed.
        TArray<int32> BoonOffer() const;
        bool BoonReady(int32 Id) const;
        // The three dice to pick from, or the one a trade gives.
        TArray<int32> BoonDice(int32 Id) const;
        bool BoonCarvable(int32 BagIndex) const;
        bool BoonTradeable(int32 BagIndex) const;
        // Dice that stay. The boon's blank leaves by itself, so removal may not
        // count on it to keep the bag at its smallest.
        int32 Keepable() const {return Bag.Num()-int32(Boon==BoonBlank && BoonLeft>0);}
        // A is the offered die or the bag die, Side and Pip are for the knife.
        bool TakeBoon(int32 Id,int32 A=INDEX_NONE,int32 Side=INDEX_NONE,int32 Pip=0);

        void Start(int32 Seed,int32 ChosenHero=0,int32 Level=0,int32 StartLayer=1,bool Legacy=false,bool FewShops=false,bool OldCast=false,bool OldRoads=false,bool OldTales=false);
        void Choose(int32 Index);
        void FinishCombat();
        static const TCHAR* AreaName(int32 Area);
        const TCHAR* LayerName() const;
        const TCHAR* BossName() const;
        const TCHAR* Flavor() const;
        static constexpr int32 HandSize() {return FFloorHand::Full;}
        int32 VictoryGold() const;
        int32 TotalNodes() const {return Nodes+2*PriorFights-(Layer-1);}
        FString Progress() const;
        // Enemy 0..2 and 5..10 are ordinary, 3 and 11..13 elite, 4 the boss.
        static constexpr int32 BossClass=4, FirstLate=5, FirstLateElite=11, Cast=14;
        static constexpr bool IsElite(int32 Id) {return Id==3 || (Id>=FirstLateElite && Id<Cast);}
        static constexpr bool IsOrdinary(int32 Id) {return (Id>=0 && Id<3) || (Id>=FirstLate && Id<FirstLateElite);}
        // Index into the opponents' dice, looks and settings.
        int32 Rival() const {return Enemy==BossClass?BossClass+BossId:Enemy<BossClass?Enemy:Enemy+8;}
        static const TCHAR* RivalName(int32 Id);
        // The die an ordinary opponent may leave behind.
        static int32 Signature(int32 Id);
        FString EnemyName() const;
        FString EnemyHint() const;
        FString EnemyFaces(int32 Slot) const;
        // Attack and guard belong to the die. Attack dice always come first.
        int32 EnemyDice() const;
        bool EnemyGuard(int32 Slot) const;
        int32 EnemyLook(int32 Slot) const;
        int32 EnemyKeep(TConstArrayView<int32> Values) const;

        enum class EAction : uint8
        {
            Next, Take, Skip, Rest, Bandage, UseBandage,
            Remove, ConfirmRemove, Draw, Upgrade, PickDie, Tune, Trade, TradeWith, Exchange,
            Back, Copy, Discover, Open, Dive, Trial, Keep, Retry, FinishTrial,
            Advance, BuyDie, BuyGear, RerollShop, PayRemove, Turn, Close
        };
        // How far along the run is, counted in map zones from zero to eight.
        int32 Depth() const {return FMath::Clamp(3*(Layer-1)+Stage,0,8);}
        int32 Heat() const {return Fights>1?Depth()/2:0;}
        int32 FindOption(EAction Action) const;
        // Models use the same zero-based option index as Choose. White is kind 0.
        int32 OfferedKind(int32 OptionIndex) const;
        FFloorDie OfferDie(int32 OptionIndex) const;
        int32 OfferCount() const;
        // How a room is laid out on the table. Choices stay the only source of
        // truth: a screen turns a picked die or face back into an option index.
        enum class EDesk : uint8 { None, Offer, Pile, Carve, Swap, Trial, Bag, Lounge };
        EDesk Desk() const;
        int32 ShownCount() const;
        FFloorDie ShownDie(int32 OptionIndex) const;
        int32 OptionForBag(int32 BagIndex) const;
        int32 OptionFor(EAction Action,int32 A,int32 B) const;
        int32 PendingRemoval() const;
        int32 Subject() const {return Selected;}
        int32 Partner() const {return TradeIndex;}
        const TArray<int32>& TrialValues() const {return TrialDice;}
        // The dice on the table decide. Same rules as the drawn result.
        void LandTrial(const TArray<int32>& Values,bool bFinal);
        bool InShopRoom() const {return InShop();}
        int32 HeldMask() const {return HoldMask;}
        bool TrialHeld(int32 Slot) const {return (HoldMask&(1<<Slot))!=0;}
        FString TrialRival(int32 OptionIndex) const;
        FFloorDie TrialDie(int32 Slot) const {return FFloorDie(Slot<3?0:TrialKind);}
        // Equal faces share the first index, as they do in the choice list.
        static int32 FirstFace(const FString& Faces,int32 Index);
        static FString Recut(FString Faces,int32 Index,int32 Pip);
        bool AcceptsKind(int32 Kind) const;
        bool CanAcquire(int32 Kind) const;
        static int32 CopyLimit(int32 Kind);
        static int32 WeightPercent(int32 Kind);
        int32 RemovalPrice() const;
        int32 ShopPrice(int32 Slot) const;
        int32 RefreshPrice() const {return Difficulty>=3?15:10;}
        int32 OptionPrice(int32 Index) const;
        FString OptionInfo(int32 Index) const;
        int32 OptionGear(int32 Index) const;
        static int32 SignatureStyle(int32 Kind);

        enum class ERoom : uint8
        {
            Fight, Elite, Rest, Recycle, Aid, Locker, Lost, Workshop, Copier, Diving, Lane, Clock,
            Cache, Boss, Unknown, Shop, Artisan, Tale
        };
        // Talk on the way into a room. Only shown, never read by the rules:
        // no draw, no option and no number depends on it.
        int32 Talked=0;   // one bit per room kind heard this run
        int32 Talking=0;  // 1 the first meeting is open, 2 the short one
        ERoom TalkRoom() const;
        // What is said now; a sentence about an option that is not there is left out.
        TArray<const TCHAR*> TalkLines() const;
        // IDs are assigned in topological order at run creation. Only the trail
        // and the available buttons change when a room is entered.
        struct FMapNode
        {
            int32 Rank, Row, Zone;
            ERoom Type;
            int32 Rival;
            TArray<int32> Next;
        };
        TArray<FMapNode> Map;
        // Two maps with the same stamp are the same map.
        int32 MapStamp() const {return int32(uint32(RunSeed)*31u+uint32(Layer));}
        TArray<int32> Trail, Destinations;
        int32 Entrance=INDEX_NONE, Current=INDEX_NONE;
        bool AtEntrance() const {return Layer>1 && Current==Entrance && Destinations.Contains(Entrance);}
        bool CanReturn() const {return !RoomChoices.IsEmpty();}
        bool IsMap() const {return !Destinations.IsEmpty();}
        bool CanReach(int32 From,int32 To) const;
        ERoom VisibleRoom(int32 Id) const;
        FString RoomLabel(int32 Id) const;
        static const TCHAR* RoomName(ERoom Room);
        // Automated table checks open a given room at the current stop.
        void Rehearse(ERoom Room,int32 PageId=INDEX_NONE);

    private:
        friend struct FRunSnapshot;
        enum class EWork : uint8 { Rest, Workshop, Prize, Diving, Artisan };
        struct FChoice { EAction Action; int32 A, B; };
        TArray<FChoice> Choices;
        TArray<TBitArray<>> Reachable;
        FRandomStream Loot, GearRoll;
        int32 RunSeed=0, Unveiled=0;
        int32 EventCount=0;
        bool bEventGear=false;
        int32 Defeated=0;
        int32 Removed=0, WorkLeft=0, Selected=0, TradeIndex=0, LockerKind=0;
        EWork Work=EWork::Rest;
        TArray<int32> TrialDice;
        int32 TrialKind=0, HoldMask=0;

        void Menu(const FString& Heading, const FString& Message);
        void OpenTalk(ERoom Room);
        void BeginLayer(bool Preview=false);
        bool bRoomPaid=false;
        FString RoomTitle,RoomNote;
        TArray<FString> RoomOptions;
        TArray<FChoice> RoomChoices;
        void SwapRoom(){
            Swap(Title,RoomTitle); Swap(Note,RoomNote);
            Swap(Options,RoomOptions); Swap(Choices,RoomChoices);
        }
        void StockShop();
        void Shop();
        void GainDie(const FFloorDie& Die);
        void RecordCraft();
        bool InShop() const {return Map.IsValidIndex(Current) && Map[Current].Type==ERoom::Shop;}
        void Add(const FString& Caption, EAction Action, int32 A=0, int32 B=0);
        void Offer(int32 Kind);
        void OfferRandom(bool bNewOnly, int32 Exclude=0);
        void MakeMap(int32 Seed);
        void LayRoads(FRandomStream& Layout,TArray<int32>& Unseen);
        void PlaceTales(const TArray<int32>& Unseen);
        int32 PickTale(bool Road=true) const;
        void OpenTale(int32 PageId=INDEX_NONE);
        void TurnTale(int32 Pick);
        void CloseTale();
        bool TalePool(bool Own,bool Draw);
        bool TaleEligible(int32 Kind,bool Own) const;
        FString TaleReceipt(const FString& Result) const;
        bool ValidTaleState(bool Arrival,bool Revisit) const;
        void OldRoads(FRandomStream& Layout);
        void CastRooms(FRandomStream& Layout);
        void Enter(int32 Id);
        void ShowMap(const FString& Result);
        int32 DrawGear(int32 Exclude=INDEX_NONE);
        void DropGear(bool bEvent,bool Guaranteed);
        void Leave(const FString& Result);
        void BeginFight(int32 Opponent);
        void Reward(int32 Healed=0);
        void NextLayer();
        void Lounge();
        void Recycle();
        void ListBag(EAction Action);
        void Workshop(EWork Mode, int32 Count=1);
        void PickFace(int32 Index);
        void StartTrial(int32 Kind);
        void ShowTrial(bool bFinal);
    };
}
