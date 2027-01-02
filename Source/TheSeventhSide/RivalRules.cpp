#include "RivalRules.h"
#include "FloorPlay.h"
#include "FloorHeroes.h"
#include "RivalDice.h"

namespace DiceTable
{
namespace
{
constexpr int32 TetherStep=2, ConvoyMost=12, WeighSlack=15, WeighEven=10, TaxFrom=5, TaxStep=7, BorrowGift=16, FallHit=6;

// What it does, how a hand answers it, and how it tightens past half life.
constexpr FRivalLaw Laws[]={
    {TEXT(""),TEXT("")},
    {TEXT("双生"),TEXT("你凑出两组同点，它这轮攻击减半")},
    {TEXT("系绳"),TEXT("你这轮每重掷 1 颗骰子，它的攻击 +2")},
    {TEXT("押送"),TEXT("没打掉的护盾留到下轮，最多留 12")},
    {TEXT("剪影"),TEXT("你点数最高的攻击骰只算 1 点")},
    {TEXT("敲钟"),TEXT("每逢第三轮，它攻击翻倍"),TEXT("那轮凑成三条，它攻击减半"),TEXT("半血后每逢第二轮敲钟")},
    {TEXT("追日"),TEXT("你的最高点在攻击骰上，它攻击翻倍"),TEXT("最高点在防御骰上，它攻击减半"),TEXT("半血后攻击再 +50%，不再举盾")},
    {TEXT("称重"),TEXT("攻击比格挡多 15 以上，超出的一半打回你身上"),TEXT("攻防相差不超过 10，它没有新护盾"),TEXT("半血后 15 降到 10")},
    {TEXT("抽税"),TEXT("你每颗 5 点以上的骰子，让它新护盾 +7"),TEXT("一颗都没有，它没有新护盾"),TEXT("半血后 4 点也要交税")},
    {TEXT("抄写"),TEXT("组合和上轮相同，你攻击减半，它攻击翻倍"),TEXT("组合比上轮高，它新护盾减半"),TEXT("半血后抄中时，你攻击只剩四分之一")},
    {TEXT("借时"),TEXT("它的攻击骰每轮 +1 点"),TEXT("你整轮不重掷，它攻击 −16"),TEXT("半血后，你重掷过，它攻击 +16")},
    {TEXT("抹字"),TEXT("每轮抹掉一个点数，从 6 往下，翻倍变成它的护盾"),TEXT("场上没有这个点数，它新护盾减半"),TEXT("半血后每轮抹掉两个点数")},
    {TEXT("倒悬"),TEXT("双数轮按 7 减点数计，5 点以上各让它攻击 +6"),TEXT("那轮点数平均不超过 2.5，它攻击减半"),TEXT("半血后每轮都倒悬")},
    {TEXT("空席"),TEXT("落单骰的点数加到它攻击上，合计最多 24"),TEXT("没有落单骰，它攻击减半"),TEXT("半血后合计最多 36")}
};
static_assert(UE_ARRAY_COUNT(Laws)==int32(ERivalLaw::Count));

int32 ErasedPip(int32 Round){return 6-(FMath::Max(1,Round)-1)%6;}

// Combination rows by strength, in the order the hand itself is read.
constexpr int32 Strength[]={0,1,2,4,5,6,7,10,3,8,9,11};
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
    return bLawless || Route.bOldRoads || Route.bLegacyRound?ERivalLaw::None:LawOf(Route.Rival());
}

void FFloorPlay::Twist(FFloorResult& Out) const
{
    using L=ERivalLaw;
    const L Rule=Law();
    if(Rule==L::None) return;
    const auto& V=Out.Values;
    const int32 Half=Incoming/2;
    const bool Late=Route.EnemyHP*2<=Route.MaxEnemyHP;
    const bool Tolls=Rule==L::Toll && CombatRound%(Late?2:3)==0;
    const bool Hunts=Rule==L::Chase && Late;
    if(Hunts){
        Out.Threat+=Half;
        Out.Ward-=RivalGuard;
    }
    if(V.IsEmpty()){
        // The bell is coming whatever is thrown, so it shows at once.
        if(Tolls) Out.Threat+=Incoming;
        Out.bLaw=Hunts;
        return;
    }
    int32 Counts[FFloorDie::MaxFace+1]={}, Most=0, Sets=0, Live=0, Top=0;
    for(int32 I=0;I<V.Num();++I) if(!(Out.DisabledMask&(1<<I))){
        ++Counts[V[I]];
        ++Live;
        Top=FMath::Max(Top,V[I]);
    }
    for(int32 Pip=1;Pip<=FFloorDie::MaxFace;++Pip){
        Most=FMath::Max(Most,Counts[Pip]);
        Sets+=Counts[Pip]>=2;
    }
    // Some hands turn their whole block into attack. The pips went with it.
    const bool Turned=Out.TriggerKinds.Contains(105);
    const auto Pips=[&](int32 I,int32 Delta){
        if(!Delta) return;
        ((Out.GuardMask&(1<<I)) && !Turned?Out.Shed:Out.Dock)-=Delta;
        Out.LawMask|=1<<I;
    };
    const auto Each=[&](auto&& Do){for(int32 I=0;I<V.Num();++I) if(!(Out.DisabledMask&(1<<I)) && V[I]>0) Do(I);};
    // A hand with nothing live in it answers no rule.
    const auto Answer=[&](bool Met,int32 Threat,int32 Ward){
        if(!Met || !Live) return;
        Out.Threat-=Threat;
        Out.Ward-=Ward;
        Out.bAnswered=true;
    };
    switch(Rule){
    case L::Twins:
        Answer(Sets>=2,Half,0);
        break;
    case L::Tether:
        Out.Threat+=TetherStep*Hand.Thrown();
        break;
    case L::Shade:{
        int32 High=INDEX_NONE;
        Each([&](int32 I){if(!(Out.GuardMask&(1<<I)) && (High<0 || V[I]>V[High])) High=I;});
        if(High>=0) Pips(High,1-V[High]);
        break;
    }
    case L::Toll:
        if(Tolls && Most<3) Out.Threat+=Incoming;
        Answer(Tolls && Most>=3,Half,0);
        break;
    case L::Chase:{
        int32 Bait=0;
        Each([&](int32 I){if(V[I]==Top && (Out.GuardMask&(1<<I))) Bait|=1<<I;});
        if(!Bait && Live) Out.Threat+=Incoming;
        Answer(Bait!=0,Half,0);
        Out.LawMask|=Bait;
        break;
    }
    case L::Weigh:
        Answer(FMath::Abs(Out.Attack-Out.Block)<=WeighEven,0,RivalGuard);
        if(const int32 Over=Out.Attack-Out.Block-(Late?WeighSlack-5:WeighSlack);Over>0) Out.Threat+=Out.Dock=(Over+1)/2;
        break;
    case L::Tax:{
        const int32 From=Late?TaxFrom-1:TaxFrom;
        int32 Payers=0;
        Each([&](int32 I){if(V[I]>=From){++Payers;Out.Ward+=TaxStep;Out.LawMask|=1<<I;}});
        Answer(!Payers,0,RivalGuard);
        break;
    }
    case L::Copyist:
        if(const int32 Last=Hand.LastRow(Route.Bag);Last>=0 && Out.ComboRow>=0){
            if(Out.ComboRow==Last){
                Out.Dock=Late?Out.Attack-Out.Attack/4:(Out.Attack+1)/2;
                Out.Threat+=Incoming;
            }
            Answer(Strength[Out.ComboRow]>Strength[Last],0,RivalGuard/2);
        }
        break;
    case L::Borrow:
        Answer(!Hand.Thrown(),FMath::Min(Incoming,BorrowGift),0);
        if(Late && Hand.Thrown()) Out.Threat+=BorrowGift;
        break;
    case L::Erase:{
        const int32 First=ErasedPip(CombatRound), Second=Late?ErasedPip(CombatRound+1):First;
        bool Found=false;
        Each([&](int32 I){if(V[I]==First || V[I]==Second){Out.Ward+=2*V[I];Pips(I,-V[I]);Found=true;}});
        Answer(!Found,0,RivalGuard/2);
        break;
    }
    case L::Invert:
        // A blank face stays blank.
        if(Late || CombatRound%2==0){
            int32 Sum=0;
            Each([&](int32 I){Sum+=V[I];if(V[I]>=5) Out.Threat+=FallHit;Pips(I,FMath::Max(0,7-V[I])-V[I]);});
            Answer(Sum>0 && 2*Sum<=5*Live,Half,0);
        }
        break;
    case L::Vacant:{
        int32 Sum=0;
        Each([&](int32 I){if(Out.IsolatedMask&(1<<I)){
            Sum+=FMath::Min(Late?8:6,V[I]);
            Out.LawMask|=1<<I;
        }});
        Out.Threat+=FMath::Min(Late?36:24,Sum);
        Answer(!Sum,Half,0);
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
    if(!Result.bLaw || (Law()==ERivalLaw::Chase && !Result.bAnswered)) return {};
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
