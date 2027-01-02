#include "FloorRoute.h"
#include "StoryTales.h"
#include "FloorGear.h"
#include "StoryText.h"

namespace DiceTable
{
namespace TaleRoads
{
    uint32 Key(int32 Seed,int32 Layer,int32 Node)
    {
        uint32 X=uint32(Seed)^uint32(Layer)*0x9e3779b9u^uint32(Node)*0x85ebca6bu;
        X=(X^(X>>16))*0x7feb352du;
        X=(X^(X>>15))*0x846ca68bu;
        return X^(X>>16);
    }
}

// Run after CastRooms so even a rare clock consumes exactly its original draw.
// Five non-opening event columns, each 2..3 wide. Three promises leave at
// least one spare each. After the normal room placements 4..8 mysteries remain.
void FFloorRoute::PlaceTales(const TArray<int32>& Unseen)
{
    if(bOldTales || Unseen.IsEmpty()) return;
    const int32 Count=Unseen.Num();
    check(Count>=4 && Count<=8);
    const int32 Need=(Count+1)/2;
    int32 Required=0, Excluded=0;
    for(int32 I=0;I<Count;++I){
        const auto& Node=Map[Unseen[I]];
        if(Node.Rank==1) Required|=1<<I;
        if(Node.Type==ERoom::Clock) Excluded|=1<<I;
    }
    // A first column whose question hides the clock, or has none, is left alone.
    Required&=~Excluded;

    // At most 256 subsets. Minimise repeated columns before neighbouring halls.
    int32 Best=0, Cost=MAX_int32;
    uint32 Tie=0;
    for(int32 Set=1;Set<(1<<Count);++Set){
        if((Set&Required)!=Required || (Set&Excluded) || int32(FMath::CountBits(uint64(Set)))!=Need) continue;
        int32 Penalty=0;
        for(int32 I=0;I<Count;++I) if(Set&(1<<I))
            for(int32 J=0;J<I;++J) if(Set&(1<<J)){
                const int32 Gap=Map[Unseen[I]].Rank-Map[Unseen[J]].Rank;
                Penalty+=Gap==0?8:Gap==2?1:0;
            }
        const uint32 Order=TaleRoads::Key(RunSeed,Layer,Set);
        if(Penalty<Cost || (Penalty==Cost && Order>Tie)){
            Best=Set; Cost=Penalty; Tie=Order;
        }
    }
    check(Best);
    for(int32 I=0;I<Count;++I) if(Best&(1<<I)) Map[Unseen[I]].Type=ERoom::Tale;
}

int32 FFloorRoute::PickTale(bool Road) const
{
    // Trail already contains Current. A new layer resets Trail but keeps both masks.
    bool First=true;
    for(int32 Id:Trail) if(Id!=Current && Map[Id].Type==ERoom::Tale){First=false;break;}
    if(First){
        for(int32 Chapter=0;Chapter<3;++Chapter){
            const int32 Id=12+3*Hero+Chapter;
            if(!(Shelf&(1<<Id))) return Id;
        }
    }
    // Four pages from the ruins of this layer and three from its road.
    int32 Best=INDEX_NONE, Score=MAX_int32;
    const int32 Pool=Road?7:4;
    const int32 Start=int32(TaleRoads::Key(RunSeed,Layer,Current)%uint32(Pool));
    for(int32 I=0;I<Pool;++I){
        const int32 Slot=(Start+I)%Pool;
        const int32 Id=Slot<4?4*(Layer-1)+Slot:RoadFirst+3*(Layer-1)+Slot-4;
        // A page on the road where nothing can be paid for is not offered.
        if(Id>=RoadFirst && !DiceTable::Tale(Id).Choices.ContainsByPredicate([&](const FTaleChoice& C){
            return HP+C.HP>=1 && Gold+C.Gold>=0;})) continue;
        const int32 Used=(Heard&(1<<Id))?2:(Shelf&(1<<Id))?1:0;
        if(Used<Score){Best=Id;Score=Used;}
    }
    return Best;
}

void FFloorRoute::OpenTale(int32 PageId)
{
    Tale=PageId==INDEX_NONE?PickTale():PageId;
    const auto& Page=DiceTable::Tale(Tale);
    Menu(Page.Title.Zh,TEXT(""));
    for(int32 I=0;I<Page.Choices.Num();++I){
        const auto S=SettledChoice(I);
        Add(ChoiceRule({{},S.HP,S.Gold,EGain(S.Gain),{},S.Piece}),EAction::Turn,I);
    }
}

FFloorRoute::FSettled FFloorRoute::SettledChoice(int32 Pick) const
{
    const auto& Choice=DiceTable::Tale(Tale).Choices[Pick];
    FSettled Out{Choice.HP,Choice.Gold,uint8(Choice.Gain)};
    // TalePool only probes here, so nothing is drawn.
    FFloorRoute& Probe=const_cast<FFloorRoute&>(*this);
    auto Has=[&](bool Own){return Probe.TalePool(Own,false);};
    if(Choice.Gain==EGain::Dice || Choice.Gain==EGain::OwnDice){
        const bool Own=Choice.Gain==EGain::OwnDice;
        if(!Has(Own)){
            if(Has(!Own)) Out.Gain=uint8(Own?EGain::Dice:EGain::OwnDice);
            else{Out.Gain=uint8(EGain::None);Out.Gold+=20;}
        }
    }else if(Choice.Gain==EGain::Gear && Gear.Num()>=FFloorGear::Count){
        Out.Gain=uint8(EGain::None);
        Out.Gold+=30;
    }else if(Choice.Gain==EGain::Item){
        if(!Gear.Contains(Choice.Piece)) Out.Piece=Choice.Piece;
        else if(Gear.Num()>=FFloorGear::Count){
            Out.Gain=uint8(EGain::None);
            Out.Gold+=30;
        }else{
            // Peek the draw TurnTale will make, so the rule names that piece.
            Out.Gain=uint8(EGain::Gear);
            const FRandomStream Before=GearRoll;
            Out.Piece=Probe.DrawGear();
            Probe.GearRoll=Before;
        }
    }
    return Out;
}

bool FFloorRoute::ReadingTale() const
{
    return Tale>=0 && Tale<TaleCount && !IsMap() && !bCombat && !bEnded &&
        (FindOption(EAction::Turn)>=0 || FindOption(EAction::Close)>=0);
}

bool FFloorRoute::CanTurn(int32 Pick) const
{
    if(!ReadingTale() || bRoomPaid || TaleStep!=0 || TalePick!=INDEX_NONE ||
       !Map.IsValidIndex(Current) || Map[Current].Type!=ERoom::Tale ||
       OptionFor(EAction::Turn,Pick,0)<0) return false;
    const auto& List=DiceTable::Tale(Tale).Choices;
    if(!List.IsValidIndex(Pick)) return false;
    const auto& C=List[Pick];
    if(HP+C.HP<1 || Gold+C.Gold<0) return false;
    return C.Gain!=EGain::Remove || (Keepable()>MinBag &&
        Bag.ContainsByPredicate([](const FFloorDie& D){return !D.bCursedLocked;}));
}

int32 FFloorRoute::TaleOption() const
{
    if(!ReadingTale()) return INDEX_NONE;
    if(TaleStep==1) return FindOption(EAction::Close);
    for(int32 I=0;I<Options.Num();++I) if(CanTurn(I)) return I;
    return INDEX_NONE;
}

void FFloorRoute::TurnTale(int32 Pick)
{
    if(!CanTurn(Pick)) return;
    const auto& Page=DiceTable::Tale(Tale);
    // Settled before anything moves: the rule line on screen is what happens.
    const FSettled Choice=SettledChoice(Pick);
    TaleStep=1;
    TalePick=Pick;
    bRoomPaid=true;
    Heard|=1<<Tale;
    Shelf|=Heard;
    const int32 Before=HP, Purse=Gold;
    HP=FMath::Min(90,HP+Choice.HP);
    Gold+=Choice.Gold;
    if(EGain(Choice.Gain)==EGain::Gear) DropGear(false,true);
    else if(EGain(Choice.Gain)==EGain::Item) PendingGear=Choice.Piece;
    FString Delta=TaleDelta(HP-Before,Gold-Purse);
    if(Choice.HP>0 && HP==Before){
        if(!Delta.IsEmpty()) Delta+=TEXT("，");
        Delta+=TEXT("生命 +0");
    }
    Menu(Page.Title.Zh,Delta);
    Add(TEXT("继续"),EAction::Close);
}

void FFloorRoute::CloseTale()
{
    if(!ReadingTale() || !bRoomPaid || TaleStep!=1 || FindOption(EAction::Close)<0) return;
    const auto& Page=DiceTable::Tale(Tale);
    if(!Page.Choices.IsValidIndex(TalePick)) return;
    const EGain Gain=EGain(SettledChoice(TalePick).Gain);
    if(Gain==EGain::Remove){
        Removed=0;
        Recycle();
        return;
    }
    if(Gain==EGain::Dice || Gain==EGain::OwnDice){
        const FString Delta=Note;
        Menu(Page.Title.Zh,Delta);
        if(TalePool(Gain==EGain::OwnDice,true)){
            Add(TEXT("跳过"),EAction::Skip);
            return;
        }
    }
    Leave(TEXT(""));
}

FString FFloorRoute::TaleReceipt(const FString& Result) const
{
    const auto& Page=DiceTable::Tale(Tale);
    FString Receipt=FString(TEXT("残页入档  "))+Page.Title.Zh;
    if(Page.Choices[TalePick].Gain!=EGain::Remove && !Note.IsEmpty()) Receipt+=TEXT("    ")+Note;
    if(!Result.IsEmpty()) Receipt+=TEXT("    ")+Result;
    return Receipt;
}

// Called after the trail, bag, menu and destination list have all been restored,
// before Revisit can swap a stored room back into the return slot.
bool FFloorRoute::ValidTaleState(bool Arrival,bool Revisit) const
{
    if((Shelf&~TaleMask) || (Heard&~Shelf) || (bOldRoads && !bOldTales)) return false;
    const bool Here=Map[Current].Type==ERoom::Tale;
    const bool Idle=Tale==INDEX_NONE && TalePick==INDEX_NONE && TaleStep==0;
    const bool Paper=FindOption(EAction::Turn)>=0 || FindOption(EAction::Close)>=0;
    if(Arrival){
        return Idle && !Paper && !Revisit && !bRoomPaid && PendingGear<0 && Choices.Num()==1 &&
            OptionFor(EAction::Next,Entrance,0)==0;
    }
    if(!Here) return Idle && !Paper;
    if(bOldTales || bCombat || Revisit || CanReturn()) return false;
    if(IsMap()){
        if(!Idle || !bRoomPaid || Destinations!=Map[Current].Next || !Heard) return false;
        const int32 N=Destinations.Num();
        if(Choices.Num()!=N+int32(Bandages && HP<90)) return false;
        for(int32 I=0;I<N;++I) if(OptionFor(EAction::Next,Destinations[I],0)!=I) return false;
        if(Choices.Num()>N && OptionFor(EAction::UseBandage,0,0)!=N) return false;
        return PendingGear<0 || !Gear.Contains(PendingGear);
    }
    if(Tale<0 || Tale>=TaleCount || (Tale<12?Tale/4!=Layer-1:Tale<RoadFirst?(Tale-12)/3!=Hero:(Tale-RoadFirst)/3!=Layer-1)) return false;
    const auto& Page=DiceTable::Tale(Tale);
    if(TaleStep==0){
        if(bRoomPaid || TalePick!=INDEX_NONE || PendingGear>=0 ||
           (PickTale()!=Tale && PickTale(false)!=Tale) || // a page left open by the last version
           Choices.Num()!=Page.Choices.Num()) return false;
        for(int32 I=0;I<Choices.Num();++I) if(OptionFor(EAction::Turn,I,0)!=I) return false;
        return true;
    }
    if(TaleStep!=1 || !bRoomPaid || !Page.Choices.IsValidIndex(TalePick) || !(Heard&(1<<Tale))) return false;
    const auto Pick=SettledChoice(TalePick);
    const EGain Gain=EGain(Pick.Gain);
    if(Paper){
        if(Choices.Num()!=1 || OptionFor(EAction::Close,0,0)!=0) return false;
        if(Gain==EGain::Remove && (Keepable()<=MinBag ||
            !Bag.ContainsByPredicate([](const FFloorDie& Die){return !Die.bCursedLocked;}))) return false;
        const bool GearDue=Gain==EGain::Gear || Gain==EGain::Item;
        return GearDue?(PendingGear>=0 && !Gear.Contains(PendingGear)):PendingGear==INDEX_NONE;
    }
    if(PendingGear>=0) return false;
    if(Gain==EGain::Remove){
        if(Keepable()<=MinBag || Removed!=0) return false;
        const int32 Index=PendingRemoval();
        if(Index>=0) return Choices.Num()==2 && Bag.IsValidIndex(Index) && !Bag[Index].bCursedLocked &&
            OptionFor(EAction::ConfirmRemove,Index,0)==0 && OptionFor(EAction::Back,1,0)==1;
        // Rebuild the deduplicated removal list on a copy. A hidden Back or Take
        // must never be usable to turn the paid page into a different reward.
        FFloorRoute Check=*this;
        Check.Recycle();
        if(Check.Choices.Num()!=Choices.Num() || Choices.Num()<2) return false;
        for(int32 I=0;I<Choices.Num();++I){
            const auto& C=Check.Choices[I];
            if(OptionFor(C.Action,C.A,C.B)!=I) return false;
        }
        return true;
    }
    if(Gain!=EGain::Dice && Gain!=EGain::OwnDice) return false;
    const int32 Count=OfferCount();
    if(Count<1 || Count>3 || Choices.Num()!=Count+1 || OptionFor(EAction::Skip,0,0)!=Count) return false;
    const bool Own=Gain==EGain::OwnDice;
    for(int32 I=0;I<Count;++I){
        const int32 Kind=OfferedKind(I);
        if(OptionFor(EAction::Take,Kind,0)!=I || !TaleEligible(Kind,Own)) return false;
    }
    return true;
}
}
