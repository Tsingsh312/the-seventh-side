#include "RivalRules.h"
#include "FloorPlay.h"
#include "FloorHeroes.h"
#include "RivalDice.h"

namespace DiceTable
{
namespace
{
constexpr int32 TetherStep=2, ConvoyMost=12, WeighSlack=15, TaxFrom=5, TaxStep=3, BorrowGift=8, VacantEach=6, VacantMost=12;

constexpr FRivalLaw Laws[]={
    {TEXT(""),TEXT("")},
    {TEXT("双生"),TEXT("你凑出两组同点，它这轮攻击减半")},
    {TEXT("系绳"),TEXT("你这轮每重掷 1 颗骰子，它的攻击 +2")},
    {TEXT("押送"),TEXT("没打掉的护盾留到下轮，最多留 12")},
    {TEXT("剪影"),TEXT("你点数最高的攻击骰只算 1 点")},
    {TEXT("敲钟"),TEXT("每逢第三轮攻击 +50%。那轮你有三颗同点就不加")},
    {TEXT("追日"),TEXT("血量降到一半后，攻击 +50%，不再举盾")},
    {TEXT("称重"),TEXT("你的攻击比格挡多出 15 点以上，超出的部分减半")},
    {TEXT("抽税"),TEXT("你每颗 5 点以上的骰子，让它新护盾 +3")},
    {TEXT("抄写"),TEXT("组合和上轮相同，你的攻击减半")},
    {TEXT("借时"),TEXT("它的攻击骰每轮 +1 点。你整轮不重掷，它攻击 −8")},
    {TEXT("抹字"),TEXT("每轮抹掉一个点数，这个点数的骰子不计点")},
    {TEXT("倒悬"),TEXT("它单数轮点数高。双数轮你的骰子按 7 减点数计，最低 0")},
    {TEXT("空席"),TEXT("落单的骰子把点数加到它的攻击上，每颗最多 6，合计最多 12")}
};
static_assert(UE_ARRAY_COUNT(Laws)==int32(ERivalLaw::Count));

int32 ErasedPip(int32 Round){return 6-(FMath::Max(1,Round)-1)%6;}
}

const FRivalLaw& RivalLaw(ERivalLaw Law) {return Laws[int32(Law)];}

ERivalLaw LawOf(int32 Rival)
{
    using L=ERivalLaw;
    static constexpr L Bosses[]={L::Toll,L::Chase,L::Weigh,L::Tax,L::Copyist,L::Borrow,L::Erase,L::Invert,L::Vacant};
    static constexpr L Late[]={L::Tether,L::Convoy,L::Shade};
    constexpr int32 FirstElite=FRivalDie::Rivals-int32(UE_ARRAY_COUNT(Late));
    static_assert(UE_ARRAY_COUNT(Bosses)==FRivalDie::FirstLate-FRivalDie::FirstBoss);
    if(Rival==3) return L::Twins;
    if(Rival>=FRivalDie::FirstBoss && Rival<FRivalDie::FirstLate) return Bosses[Rival-FRivalDie::FirstBoss];
    return Rival>=FirstElite && Rival<FRivalDie::Rivals?Late[Rival-FirstElite]:L::None;
}

// A layer begun before the rules existed is finished without them.
ERivalLaw FFloorPlay::Law() const
{
    return Route.bOldRoads || Route.bLegacyRound?ERivalLaw::None:LawOf(Route.Rival());
}

void FFloorPlay::Twist(FFloorResult& Out) const
{
    using L=ERivalLaw;
    const L Rule=Law();
    if(Rule==L::None) return;
    if(Rule==L::Chase){
        if(Route.EnemyHP*2<=Route.MaxEnemyHP){
            Out.Threat+=Incoming/2;
            Out.Ward-=RivalGuard;
            Out.bLaw=true;
        }
        return;
    }
    const auto& V=Out.Values;
    const bool Tolls=Rule==L::Toll && CombatRound%3==0;
    if(V.IsEmpty()){
        // The bell is coming whatever is thrown, so it shows at once.
        if(Tolls) Out.Threat+=Incoming/2;
        return;
    }
    int32 Counts[FFloorDie::MaxFace+1]={}, Most=0, Sets=0;
    for(int32 I=0;I<V.Num();++I) if(!(Out.DisabledMask&(1<<I))) ++Counts[V[I]];
    for(int32 Pip=1;Pip<=FFloorDie::MaxFace;++Pip){
        Most=FMath::Max(Most,Counts[Pip]);
        Sets+=Counts[Pip]>=2;
    }
    const auto Live=[&](int32 I){return !(Out.DisabledMask&(1<<I));};
    // Some hands turn their whole block into attack. The pips went with it.
    const bool Turned=Out.TriggerKinds.Contains(105);
    const auto Pips=[&](int32 I,int32 Delta){
        if(!Delta) return;
        ((Out.GuardMask&(1<<I)) && !Turned?Out.Shed:Out.Dock)-=Delta;
        Out.LawMask|=1<<I;
    };
    switch(Rule){
    case L::Twins:
        if(Sets>=2) Out.Threat-=Incoming/2;
        break;
    case L::Tether:
        Out.Threat+=TetherStep*Hand.Thrown();
        break;
    case L::Shade:{
        int32 Top=INDEX_NONE;
        for(int32 I=0;I<V.Num();++I)
            if(Live(I) && !(Out.GuardMask&(1<<I)) && (Top<0 || V[I]>V[Top])) Top=I;
        if(Top>=0 && V[Top]>1) Pips(Top,1-V[Top]);
        break;
    }
    case L::Toll:
        if(Tolls && Most<3) Out.Threat+=Incoming/2;
        break;
    case L::Weigh:
        if(const int32 Over=Out.Attack-Out.Block-WeighSlack;Over>0) Out.Dock=(Over+1)/2;
        break;
    case L::Tax:
        for(int32 I=0;I<V.Num();++I) if(Live(I) && V[I]>=TaxFrom){
            Out.Ward+=TaxStep;
            Out.LawMask|=1<<I;
        }
        break;
    case L::Copyist:
        if(Out.ComboRow>=0 && Out.ComboRow==Hand.LastRow(Route.Bag)) Out.Dock=(Out.Attack+1)/2;
        break;
    case L::Borrow:
        if(!Hand.Thrown()) Out.Threat-=FMath::Min(Incoming,BorrowGift);
        break;
    case L::Erase:
        for(int32 I=0;I<V.Num();++I) if(Live(I) && V[I]==ErasedPip(CombatRound)) Pips(I,-V[I]);
        break;
    case L::Invert:
        // A blank face stays blank.
        if(CombatRound%2==0) for(int32 I=0;I<V.Num();++I)
            if(Live(I) && V[I]>0) Pips(I,FMath::Max(0,7-V[I])-V[I]);
        break;
    case L::Vacant:{
        int32 Sum=0;
        for(int32 I=0;I<V.Num();++I) if(Live(I) && V[I]>0 && (Out.IsolatedMask&(1<<I))){
            Sum+=FMath::Min(VacantEach,V[I]);
            Out.LawMask|=1<<I;
        }
        Out.Threat+=FMath::Min(VacantMost,Sum);
        break;
    }
    default:break;
    }
    // Neither sum can drop below zero, and the notice names the real loss.
    Out.Dock=FMath::Min(Out.Dock,Out.Attack);
    Out.Shed=FMath::Min(Out.Shed,Out.Block);
    Out.Attack-=Out.Dock;
    Out.Block-=Out.Shed;
    Out.bLaw=Out.Threat || Out.Ward || Out.Dock || Out.Shed;
}

// Needs the final attack, after halving, to know what is left standing.
void FFloorPlay::Escort(FFloorResult& Out) const
{
    if(Law()!=ERivalLaw::Convoy || Out.Values.IsEmpty()) return;
    const int32 Left=FMath::Clamp(EnemyShield-Out.Attack,0,ConvoyMost);
    Out.Ward+=Left;
    Out.bLaw|=Left>0;
}

// What the cue before the strike is about, for the log. Never drawn on screen. A rule that is simply on, like the
// sun chaser's, shows in the numbers and needs no cue every round.
FString FFloorPlay::LawLine() const
{
    if(!Result.bLaw || Law()==ERivalLaw::Chase) return {};
    FString Line;
    auto Say=[&](const TCHAR* What,int32 N){
        if(!N) return;
        if(!Line.IsEmpty()) Line+=TEXT("  ");
        Line+=FString::Printf(TEXT("%s %s%d"),What,N>0?TEXT("+"):TEXT("−"),FMath::Abs(N));
    };
    Say(TEXT("你的攻击"),-Result.Dock);
    Say(TEXT("你的格挡"),-Result.Shed);
    // The enemy answers only the last strike of a round, and only if it lives.
    if(NetDamage()<Route.EnemyHP && !(Halved() && !bSecond)){
        Say(TEXT("敌方攻击"),Result.Threat);
        Say(TEXT("敌方护盾"),Result.Ward);
    }
    return Line;
}
}
