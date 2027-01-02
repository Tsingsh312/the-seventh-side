#include "FloorPlay.h"
#include "FloorGear.h"

using namespace DiceTable;

int32 FFloorPlay::SlotOf(int32 Kind) const
{
    return Hand.Slots.IndexOfByPredicate([&](int32 Id){
        return !Route.Bag[Id].bCursedLocked && Route.Bag[Id].Kind==Kind;
    });
}

int32 FFloorPlay::FreeRolls() const
{
    return FMath::Max(0,(SlotOf(109)>=0?2:1)-GearN(9));
}

void FFloorPlay::AddCue(int32 Slot,FString Line,int32 Targets)
{
    if(!Hand.Slots.IsValidIndex(Slot)) return;
    const int32 Kind=Route.Bag[Hand.Slots[Slot]].Kind;
    if(auto* Old=Queue.FindByPredicate([&](const FProcCue& C){return C.After.IsEmpty() && C.Slot==Slot && C.Kind==Kind;})){
        Old->Targets|=Targets;
        if(!Line.IsEmpty()) Old->Line=MoveTemp(Line);
        return;
    }
    Queue.Add({Slot,Kind,Targets,MoveTemp(Line)});
}

void FFloorPlay::AddGearCue(int32 Id,FString Line,int32 Targets)
{
    if(auto* Old=Queue.FindByPredicate([&](const FProcCue& C){return C.Gear==Id;})){
        Old->Targets|=Targets;
        if(!Line.IsEmpty()) Old->Line=MoveTemp(Line);
        return;
    }
    Queue.Add({INDEX_NONE,INDEX_NONE,Targets,MoveTemp(Line),Id});
}

void FFloorPlay::SortCues()
{
    // Edits already have causal order. A gate triggered by them must follow.
    // The opponent's rule has the last word.
    Queue.StableSort([](const FProcCue& A,const FProcCue& B){
        if((A.Kind==FProcCue::Law)!=(B.Kind==FProcCue::Law)) return B.Kind==FProcCue::Law;
        if(!A.After.IsEmpty() || !B.After.IsEmpty()) return !A.After.IsEmpty() && B.After.IsEmpty();
        if((A.Gear<0)!=(B.Gear<0)) return A.Gear<0;
        if(A.Gear>=0) return A.Gear<B.Gear;
        if(A.Slot!=B.Slot) return A.Slot<B.Slot;
        const auto TA=FFloorDie::TierOf(A.Kind), TB=FFloorDie::TierOf(B.Kind);
        return TA!=TB?TA>TB:A.Kind<B.Kind;
    });
    CueIndex=INDEX_NONE;
}

// A retained die returns to the same slot. Its number is rolled afresh.
// The other slots come from a single shuffled bag.
void FFloorPlay::DrawNext()
{
    const auto Prev=Hand.Slots;
    const int32 Held=Hand.Kept;
    Hand.bPlateSpent=false;
    Hand.Draw(Route.Bag,Route.Random,Route.Fights==1,Route.HandSize());
    auto Insert=[&](int32 Slot,int32 Id){
        const int32 Found=Hand.Slots.IndexOfByKey(Id);
        if(Found>=0) Hand.Slots.Swap(Slot,Found);
        else Hand.Slots[Slot]=Id;
    };
    // A die held beyond the opening hand moves down to a free slot.
    int32 Filled=0;
    TArray<int32,TInlineAllocator<FFloorHand::Table>> Late;
    const int32 Count=Hand.Slots.Num();
    for(int32 I=0;I<Prev.Num();++I) if(Held&(1<<I)){
        if(I<Count){Insert(I,Prev[I]);Filled|=1<<I;}
        else Late.Add(Prev[I]);
    }
    for(int32 I=0;I<Count && !Late.IsEmpty();++I) if(!(Filled&(1<<I))){
        Insert(I,Late[0]);
        Late.RemoveAt(0);
        Filled|=1<<I;
    }
    Draws.Reset();
    DrawSource=INDEX_NONE;
    Hand.Carry=CarryNext;
    Hand.HP=Route.HP;
    Hand.Marks=Route.Marks;
    Rerolls=AnchorHit=Counter=DebtShield=0;
    Cable=Gate=CueIndex=INDEX_NONE;
    bGateUsed=bSecond=bDebt=bForceRoll=bPrimed=false;
    Queue.Reset();
    BeforeRoll.Reset();
    Snare();
}

// An elite or a boss snares the cable for the round, whether it was dealt or
// drawn later. It cannot be thrown again, and it pulls back on the next strike
// by itself. A snared die counts as kept.
void FFloorPlay::Snare()
{
    if(Cable<0 && (Route.Enemy==4 || FFloorRoute::IsElite(Route.Enemy))){
        Cable=SlotOf(107);
        if(Cable>=0) Counter+=CableHit;
    }
    if(Cable>=0) Hand.Kept|=1<<Cable;
}

// The second half of a halved round is a throw of its own.
void FFloorPlay::BeginSecond()
{
    bSecond=true;
    Rerolls=0;
    Hand.Renew();
    if(Cable>=0) Hand.Kept=1<<Cable;
}

void FFloorPlay::QueueDraws(int32 Landed)
{
    const auto V=Hand.Landed();
    for(int32 I=0;I<V.Num();++I) if(Landed&(1<<I)){
        const auto& Die=Route.Bag[Hand.Slots[I]];
        if(Die.bCursedLocked) continue;
        int32 Count=0;
        switch(Die.Kind){
        case 120: Count=V[I]<=2; break;
        case 121: Count=V[I]%2==0; break;
        case 122: Count=1; break;
        case 124: Count=V[I]>=3; break;
        case 123: if(V[I]>=4) Draws.Add({I,1,true}); break;
        case 125: Count=V[I]>=5?2:0; break;
        case 126:
            Count=2;
            for(int32 J=0;J<V.Num();++J) if(J!=I && V[J]==V[I]) Count=0;
            break;
        default:break;
        }
        if(Count) Draws.Add({I,Count,false});
    }
}

// Whatever is left in the bag.
TArray<int32> FFloorPlay::DrawPool() const
{
    TArray<int32> Pool;
    for(int32 Id=0;Id<Route.Bag.Num();++Id)
        if(!Hand.Slots.Contains(Id)) Pool.Add(Id);
    return Pool;
}

bool FFloorPlay::NextDraw(FDraw& Out)
{
    while(!Draws.IsEmpty()){
        Out=Draws[0];
        if(--Draws[0].Count<=0) Draws.RemoveAt(0);
        if(Hand.Drawn<DrawLimit && (Out.bReturn || Hand.Slots.Num()<FFloorHand::Table) && !DrawPool().IsEmpty()) return true;
    }
    DrawSource=INDEX_NONE;
    return false;
}

int32 FFloorPlay::Deal(const FDraw& Draw)
{
    const auto Pool=DrawPool();
    if(Pool.IsEmpty() || !Hand.Slots.IsValidIndex(Draw.Source)) return INDEX_NONE;
    const int32 Id=Pool[Route.Random.RandRange(0,Pool.Num()-1)];
    DrawSource=Route.Bag[Hand.Slots[Draw.Source]].Kind;
    if(!Draw.bReturn) return Hand.Extend(Id);
    Hand.Return(Route.Bag,Draw.Source,Id);
    return Draw.Source;
}

void FFloorPlay::LandDrawn(int32 Slot,int32 Value)
{
    Hand.LandDrawn(Slot,Value);
    const auto& Die=Route.Bag[Hand.Slots[Slot]];
    if(DrawSource==124 && !Die.bCursedLocked && !FFloorDie::Guards(Die.Kind)) Hand.BankAttack+=4;
    Snare();
    QueueDraws(1<<Slot);
}

// Only after the throw is released. A cancelled drag consumes no RNG.
void FFloorPlay::BeginReroll(int32 Mask)
{
    if(Mask<=0 || Mask>Hand.All() || bPrimed || Hand.bMoreRerolls || BeforeRoll.IsEmpty() ||
       BeforeRoll.Num()!=Hand.Slots.Num() || !CanReroll()) return;
    if(!bForceRoll && Rerolls++>=FreeRolls()) Energy=FMath::Max(0,Energy-1);
    Hand.AllowReroll();
    if(!bForceRoll) Hand.Kept=(~Mask)&Hand.All();
    Queue.Reset();
    if(GearN(13)) for(int32 I=0;I<Hand.Slots.Num();++I) if(BeforeRoll[I]==6 && !Route.Bag[Hand.Slots[I]].bCursedLocked){
        AnchorHit+=GearN(13);
        AddGearCue(FFloorGear::Chain,FString::Printf(TEXT("穿透 +%d"),GearN(13)),1<<I);
        break;
    }
    for(int32 I=0;I<Hand.Slots.Num();++I){
        auto& Die=Route.Bag[Hand.Slots[I]];
        if(!(Mask&(1<<I)) || Die.Kind!=101 || Die.bCursedLocked || Die.Liquid<0) continue;
        const FString Before=Die.Faces;
        if(Route.Random.RandRange(1,100)==1){
            Die.Faces=TEXT("666666");
            Die.Liquid=-1;
            AddCue(I,TEXT("六面全为 6，停止变面"));
        }else{
            int32 Indices[]={0,1,2,3,4,5};
            for(int32 N=0;N<3;++N){
                Swap(Indices[N],Indices[Route.Random.RandRange(N,5)]);
                TCHAR& Pip=Die.Faces[Indices[N]];
                Pip=TCHAR('1'+(Pip-'1'+Route.Random.RandRange(1,5))%6);
            }
            Die.Liquid=(Die.Liquid+Route.Random.RandRange(1,3))%4;
            AddCue(I,TEXT("重刻 3 面"));
        }
        auto& Cue=Queue.Last();
        Cue.Faces=Before;
        for(int32 J=0;J<6;++J) if(Before[J]!=Die.Faces[J]) Cue.Shifts.Add({J,Before[J]-'0',Die.Faces[J]-'0'});
        Route.Marks+=GearN(FFloorGear::Developer);
    }
    // A forced throw can move the cable physically, but cannot unlock it.
    bForceRoll=false;
    SortCues();
}

int32 FFloorPlay::CopyFrom(int32& Sheet) const
{
    Sheet=INDEX_NONE;
    // Once a round, with its last strike, and only if the fight goes on.
    if(Gate>=0 || (Halved() && !bSecond) || Route.Bag.Num()>=FullBag || Result.Values.Num()!=Hand.Slots.Num()) return INDEX_NONE;
    const auto Live=[&](int32 I){return !(Result.DisabledMask&(1<<I)) && !Route.Bag[Hand.Slots[I]].bCursedLocked;};
    for(int32 I=0;I<Hand.Slots.Num() && Sheet<0;++I)
        if(Route.Bag[Hand.Slots[I]].Kind==FFloorDie::Carbon && Live(I) && Result.Values[I]>=5) Sheet=I;
    if(Sheet<0) return INDEX_NONE;
    int32 Best=INDEX_NONE, Worth=INDEX_NONE;
    for(int32 I=0;I<Hand.Slots.Num();++I){
        const int32 Kind=Route.Bag[Hand.Slots[I]].Kind;
        if(Kind==FFloorDie::Carbon || !Live(I)) continue;
        const int32 Value=FFloorDie::TierOf(Kind)*100+Result.Values[I];
        if(Value>Worth){Worth=Value;Best=I;}
    }
    return Best;
}

void FFloorPlay::PrepareCast()
{
    Queue.Reset();
    CueIndex=Gate=INDEX_NONE;
    if(BeforeRoll.IsEmpty()) BeforeRoll=Hand.Preview(Route.Bag,INDEX_NONE,Hero,Route.Gear).Values;
    if(BeforeRoll.IsEmpty() || BeforeRoll.Contains(0) || Hand.Slots.Num()!=BeforeRoll.Num()){
        Result={};
        return;
    }
    if(Halved()) bDebt=true;
    Refresh();
    if(Result.Values.IsEmpty()) return;
    const TArray<int32>* Previous=&BeforeRoll;
    for(const auto& Change:Chain.Steps){
        int32 Changed=0;
        for(int32 J=0;J<Hand.Slots.Num();++J) if(Change.Values[J]!=(*Previous)[J]) Changed|=1<<J;
        Queue.Add({Change.SourceSlot,Change.Kind,Changed,Change.Label});
        Queue.Last().After=Change.Values;
        Previous=&Change.Values;
    }
    if(Result.Shadow>0) AddCue(SlotOf(110),FString::Printf(TEXT("虚影攻击 +%d"),Result.Shadow));
    const int32 Stone=SlotOf(14);
    if(!bGateUsed && Stone>=0 && (Result.IsolatedMask&(1<<Stone)) && Result.Values[Stone]==6){
        int32 Mask=0;
        for(int32 I=0;I<Hand.Slots.Num();++I) if(I!=Stone && Route.Bag[Hand.Slots[I]].Kind!=108) Mask|=1<<I;
        if(Mask){
            Gate=Stone;
            // Keep the actual edit that made the gate an isolated six.
            auto Edited=MoveTemp(Result.Values);
            const int32 Threat=Result.Threat, Ward=Result.Ward;
            Result={};
            Result.Threat=Threat;
            Result.Ward=Ward;
            Result.Values=MoveTemp(Edited);
            Result.Attack=bDebt?15:30;
            Result.Pierce=AnchorHit+Counter;
            Result.DisabledMask=Hand.All()^(1<<Stone);
            Result.GuardMask=0;
            AddCue(Stone,FString::Printf(TEXT("攻击 %d  ·  重掷 %d 颗"),Result.Attack,int32(FMath::CountBits64(uint64(Mask)))));
            if(bDebt) AddGearCue(FFloorGear::Debt,TEXT("石之门减半"));
            SortCues();
            return;
        }
    }
    // Dice that only add to the total stay out of the queue. The score already
    // shows them, and a raised face plays after the strike that earned it.
    int32 Sheet;
    if(const int32 From=CopyFrom(Sheet);From>=0 && NetDamage()<Route.EnemyHP)
        AddCue(Sheet,TEXT("复制 ")+Route.Bag[Hand.Slots[From]].Name(),1<<From);
    if(const FString Line=LawLine();!Line.IsEmpty()) Queue.Add({INDEX_NONE,FProcCue::Law,Result.LawMask,Line});
    if(bDebt) AddGearCue(FFloorGear::Debt,bSecond?TEXT("次击减半"):TEXT("首击减半"));
    SortCues();
}

void FFloorPlay::ApplyStrike()
{
    // A release supplies one physical snapshot. Consume it once even if a
    // reveal is replayed, including a gate or a fully absorbed first hit.
    if(BeforeRoll.IsEmpty() || Result.Values.Num()!=BeforeRoll.Num() || Route.EnemyHP<=0) return;
    BeforeRoll.Reset();
    Grown.Reset();
    LevelUp=FIntPoint::ZeroValue;
    Taken=HpLoss=0;
    Hit=FMath::Min(Route.EnemyHP,NetDamage());
    Strike=FStrikeReceipt{};
    Strike.ShieldBefore=EnemyShield;
    Strike.Absorbed=FMath::Min(EnemyShield,Result.Attack);
    Strike.Pierce=Result.Pierce;
    Strike.Hit=Hit;
    EnemyShield=FMath::Max(0,EnemyShield-Result.Attack);
    Strike.ShieldLeft=EnemyShield;
    Route.EnemyHP-=Hit;
    Damage+=Hit;
    AnchorHit=Counter=0;
    Copied=INDEX_NONE;
    if(Gate>=0){bGateUsed=true; return;}
    // Grow only after a committed hit, never during a preview or gate opener.
    if(Result.TriggerKinds.Contains(100)) for(int32 I=0;I<Hand.Slots.Num();++I){
        auto& Die=Route.Bag[Hand.Slots[I]];
        if(Die.Kind!=100 || Die.bCursedLocked || !(Result.IsolatedMask&(1<<I))) continue;
        int32 Faces[6], Count=0;
        for(int32 J=0;J<6;++J) if(Die.Faces[J]-'0'<FFloorDie::MaxFace) Faces[Count++]=J;
        if(Count){
            const int32 Side=Faces[Route.Random.RandRange(0,Count-1)];
            const FString Before=Die.Faces;
            TCHAR& Pip=Die.Faces[Side];
            const int32 Was=Pip-'0';
            const int32 Now=FMath::Min(FFloorDie::MaxFace,Was+(Route.EnemyHP<=0?8:3));
            Pip=TCHAR('0'+Now);
            LevelUp={Was,Now};
            LevelSlot=I;
            Grown.Add({I,{Side,Was,Now},Before});
            Route.Marks+=GearN(FFloorGear::Developer);
        }
    }
    if(!bLedger && GearN(15) && Result.IsolatedMask){
        ++Energy;
        bLedger=true;
    }
    Energy+=Result.Energy;
    Route.Marks=FMath::Max(0,Route.Marks-Result.SpentMarks);
    Hand.Noise=FMath::Max(0,Hand.Noise-Result.Cleansed);
    if(Result.TriggerKinds.Contains(113)) Hand.bPlateSpent=true;
    if(bDebt && !bSecond){
        Hand.Carry=CarryNext=0;
        // Written-down pips pay out with the first strike.
        Hand.BankAttack=Hand.BankBlock=0;
        if(Route.EnemyHP) DebtShield=Result.Block;
        return;
    }
    const FIntPoint Answer=Foe();
    Taken=Route.EnemyHP?FMath::Max(0,Answer.X-Result.Block):0;
    HpLoss=FMath::Min(Taken,Route.HP);
    bHurt=HpLoss>0;
    Route.HP-=HpLoss;
    Lost+=HpLoss;
    Strike.HpLoss=HpLoss;
    if(Route.EnemyHP){
        Strike.bAnswered=true;
        Strike.Blocked=Answer.X-Taken;
        Guarded+=Answer.X-Taken;
        // Unused enemy shield expires here. Only the new grant crosses turns,
        // and the escort's grant already counts what was left standing.
        EnemyShield=Answer.Y;
        Strike.ShieldGrant=EnemyShield;
        if(Route.Layer>=2 && Taken>0) Hand.Noise=FMath::Min(3,Hand.Noise+1);
    }
    bool Ember=false;
    for(int32 I=0;I<Hand.Slots.Num();++I) if((Hand.Kept&(1<<I)) && Route.Bag[Hand.Slots[I]].Kind==102 && !(Result.DisabledMask&(1<<I))) Ember=true;
    CarryNext=FMath::Max(0,Result.Block-Answer.X)/(Ember?1:2);
    // Joins the end of the bag, so every index in play stays where it was.
    int32 Sheet;
    if(const int32 From=CopyFrom(Sheet);From>=0 && Route.EnemyHP>0 && Route.HP>0){
        FFloorDie Copy=Route.Bag[Hand.Slots[From]];
        Copy.bCopy=true;
        Copied=Copy.Kind;
        CopySlot=From;
        Route.Bag.Add(MoveTemp(Copy));
    }
}
