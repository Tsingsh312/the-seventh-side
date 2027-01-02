#include "FloorRoute.h"
#include "FloorGear.h"

// The one boon offered at the start of a run. Everything here comes from its
// own streams off the run seed, so drops and roads are the same with or without.
namespace DiceTable
{
namespace BoonRules
{
    static FRandomStream Stream(int32 Seed,int32 Salt)
    {
        uint32 H=uint32(Seed)+0x3c6ef372u+0x9e3779b9u*uint32(Salt);
        H=(H^(H>>16))*0x7feb352du;
        H=(H^(H>>15))*0x846ca68bu;
        return FRandomStream(int32(H^(H>>16)));
    }

    static int32 Take(TArray<int32>& Pool,FRandomStream& Pick)
    {
        const int32 I=Pick.RandRange(0,Pool.Num()-1);
        const int32 Out=Pool[I];
        Pool.RemoveAt(I);
        return Out;
    }

    static TArray<int32> LooseGear(const TArray<int32>& Held)
    {
        TArray<int32> Out;
        for(int32 Id=0;Id<FFloorGear::Count;++Id) if(!Held.Contains(Id)) Out.Add(Id);
        return Out;
    }
}

bool FFloorRoute::BoonCarvable(int32 BagIndex) const
{
    return Bag.IsValidIndex(BagIndex) && !Bag[BagIndex].bCursedLocked && !Bag[BagIndex].bArtisanModified;
}

bool FFloorRoute::BoonTradeable(int32 BagIndex) const
{
    return Bag.IsValidIndex(BagIndex) && !Bag[BagIndex].bCursedLocked && FFloorDie::Starter(Bag[BagIndex].Kind);
}

TArray<int32> FFloorRoute::BoonDice(int32 Id) const
{
    const int32 Tier=Id==BoonExtra?0:Id==BoonWager?2:Id==BoonTrade?1:INDEX_NONE;
    const int32 Count=Id==BoonTrade?1:3;
    TArray<int32> Out,Pool;
    if(Tier<0) return Out;
    // Dice that draw more need a reserve the opening bag does not have.
    for(int32 K=1;K<FFloorDie::Count;++K)
        if(!FFloorDie::Starter(K) && !(K>=FFloorDie::FirstDrawer && K<=127) && FFloorDie::TierOf(K)==Tier && CanAcquire(K)) Pool.Add(K);
    if(Pool.Num()<Count) return Out;
    auto Pick=BoonRules::Stream(RunSeed,1+Id);
    while(Out.Num()<Count) Out.Add(BoonRules::Take(Pool,Pick));
    return Out;
}

bool FFloorRoute::BoonReady(int32 Id) const
{
    switch(Id){
    case BoonCoins: case BoonArmor: case BoonBlank: return true;
    case BoonLuggage: return BoonRules::LooseGear(Gear).Num()>=1;
    case BoonExtra: return !BoonDice(Id).IsEmpty();
    case BoonKnife:
        for(int32 I=0;I<Bag.Num();++I) if(BoonCarvable(I)) return true;
        return false;
    case BoonYears: return HP>BoonYearsCost && BoonRules::LooseGear(Gear).Num()>=2;
    case BoonWager: return HP>BoonWagerCost && !BoonDice(Id).IsEmpty();
    case BoonTrade:
        if(HP<=BoonTradeCost || BoonDice(Id).IsEmpty()) return false;
        for(int32 I=0;I<Bag.Num();++I) if(BoonTradeable(I)) return true;
        return false;
    default: return false;
    }
}

TArray<int32> FFloorRoute::BoonOffer() const
{
    TArray<int32> Small,Bet,Out;
    for(int32 Id=0;Id<Boons;++Id) if(BoonReady(Id)) (Id<BoonYears?Small:Bet).Add(Id);
    auto Pick=BoonRules::Stream(RunSeed,0);
    while(Out.Num()<2 && Small.Num()) Out.Add(BoonRules::Take(Small,Pick));
    if(Bet.Num()) Out.Add(BoonRules::Take(Bet,Pick));
    return Out;
}

bool FFloorRoute::TakeBoon(int32 Id,int32 A,int32 Side,int32 Pip)
{
    if(!BoonReady(Id)) return false;
    const TArray<int32> Dice=BoonDice(Id);
    auto GiveGear=[&](int32 Count){
        auto Pool=BoonRules::LooseGear(Gear);
        auto Pick=BoonRules::Stream(RunSeed,1+Id);
        while(Count-->0 && Pool.Num()) Gear.Add(BoonRules::Take(Pool,Pick));
    };
    switch(Id){
    case BoonCoins: Gold+=BoonCoinsGold; break;
    case BoonLuggage: GiveGear(1); break;
    case BoonExtra:
        if(!Dice.IsValidIndex(A)) return false;
        GainDie(FFloorDie(Dice[A]));
        break;
    case BoonKnife:{
        if(!BoonCarvable(A) || Side<0 || Side>5 || Pip<1 || Pip>6) return false;
        const FString Faces=Recut(Bag[A].Faces,Side,Pip);
        if(Faces.IsEmpty()) return false;
        Bag[A].Faces=Faces;
        Bag[A].bArtisanModified=true;
        RecordCraft();
        break;
    }
    case BoonArmor: BoonLeft=BoonArmorFights; break;
    case BoonYears: HP-=BoonYearsCost; GiveGear(2); break;
    case BoonWager:
        if(!Dice.IsValidIndex(A)) return false;
        HP-=BoonWagerCost;
        GainDie(FFloorDie(Dice[A]));
        break;
    case BoonBlank:
        GainDie(FFloorDie(FFloorDie::FirstStarter+2*Hero+1));
        Bag.Last().bCursedLocked=true;
        Gold+=BoonBlankGold;
        BoonLeft=BoonBlankFights;
        break;
    case BoonTrade:
        // A swap in place. The lifetime counts only ever go up.
        if(!BoonTradeable(A)) return false;
        HP-=BoonTradeCost;
        Bag[A]=FFloorDie(Dice[0]);
        ++Copies[Dice[0]];
        break;
    default: return false;
    }
    Boon=Id;
    bBoonOpen=false;
    return true;
}
}
