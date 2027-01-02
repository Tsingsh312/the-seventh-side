#include "FloorGear.h"
#include "FloorDice.h"

namespace DiceTable
{
namespace GearRules
{
    enum class EWhen : uint8
    {
        Pair, TwoPairs, Triple, Different, LowShields, SmallBag, Newcomers, OneReroll,
        FirstThrow, Always, HighTotal, Retained, External,
        TwinShields, LowSwords, NoSix, KeptTwo, SwordSix, SameParity, BigBag, WideReroll,
        Drawn, AllOut, Edited, Straight, Ones, Raised, Scatter, NoLone
    };
    bool MatchesCombo(EWhen When,int32 Row)
    {
        switch(When){
        case EWhen::Pair: return Row==1;
        case EWhen::TwoPairs: return Row==2 || Row==8;
        case EWhen::Triple: return Row==3 || Row==9;
        case EWhen::Different: return Row==0 || Row==4 || Row==10; // Scatters and both straights.
        case EWhen::Straight: return Row==4 || Row==10;
        case EWhen::Scatter: return Row==0;
        default: return false;
        }
    }
    struct FItem
    {
        EWhen When;
        const TCHAR *Name, *Info;
        int32 Attack, Block;
    };
    constexpr FItem Items[]={
        {EWhen::Pair,       TEXT("迟响铃"),   TEXT("掷出对子时，攻击 +2。"),                         2, 0},
        {EWhen::TwoPairs,   TEXT("军服双扣"),   TEXT("掷出两对或三对时，攻击 +1，格挡 +1。"),               1, 1},
        {EWhen::Triple,     TEXT("空盔护腕"),   TEXT("掷出三条或双三条时，格挡 +3。"),                         0, 3},
        {EWhen::Different,  TEXT("塔镜碎片"),   TEXT("凑成散点或顺子时，攻击 +4。"),             4, 0},
        {EWhen::LowShields, TEXT("倒流浮圈"), TEXT("至少两颗防御骰，且平均不超过 2 点时，格挡 +2。"),        0, 2},
        {EWhen::SmallBag,   TEXT("红头绳"),   TEXT("骰袋里不超过 7 颗骰子时，攻击 +1。"),            1, 0},
        {EWhen::Newcomers,  TEXT("守更哨"), TEXT("至少三颗骰子上轮没上场时，攻击 +3，格挡 +1。"),              3, 1},
        {EWhen::OneReroll,  TEXT("没洗的胶卷"),   TEXT("只重掷一颗骰子时，攻击 +2。"),                  2, 0},
        {EWhen::FirstThrow, TEXT("和约纪念章"), TEXT("本轮没有重掷时，攻击 +2，格挡 +1。"),            2, 1},
        {EWhen::Retained,   TEXT("碑上铅字"),   TEXT("每颗保留骰提供 2 点格挡，每轮重掷次数 −1。"),    0, 2},
        {EWhen::Always,     TEXT("船员油布衣"), TEXT("每轮格挡 +2，攻击 −3。"),                      -3, 2},
        {EWhen::HighTotal,  TEXT("爆过的灯泡"), TEXT("总点数达到 24 时，攻击 +5，格挡 −3。"),          5,-3},
        {EWhen::External,   TEXT("寿命欠条"),   TEXT("每轮自动掷两次、打两次，攻击和格挡减半。"),       0, 0},
        {EWhen::External,   TEXT("断锚环"), TEXT("重掷时场上有 6，额外造成 1 点穿透伤害。"),     0, 0},
        {EWhen::External,   TEXT("显影药水"), TEXT("复制或重刻一颗骰子时获得 1 层标记，每次出手消耗 1 层，攻击 +2。"), 0, 0},
        {EWhen::External,   TEXT("名册残页"), TEXT("本局首次有骰子落单计分时，存下 1 次额外重掷。"),       0, 0},
        {EWhen::TwinShields,TEXT("豁口圣碗"), TEXT("两颗防御骰点数相同时，格挡 +4。"),               0, 4},
        {EWhen::LowSwords,  TEXT("双生秤砣"),   TEXT("至少两颗攻击骰，且平均不超过 2 点时，攻击 +5。"),        5, 0},
        {EWhen::NoSix,      TEXT("没拆的军令"), TEXT("场上没有 6 时，攻击 +2，格挡 +2。"),       2, 2},
        {EWhen::KeptTwo,    TEXT("刺客的手套"), TEXT("恰好保留两颗骰子时，攻击 +3。"),                 3, 0},
        {EWhen::SwordSix,   TEXT("系船铁钩"),   TEXT("攻击骰里有 6 时，攻击 +2。"),                    2, 0},
        {EWhen::SameParity, TEXT("天落盐"),   TEXT("至少五颗骰子，且全为奇数或全为偶数时，攻击 +6。"),       6, 0},
        {EWhen::External,   TEXT("灰港船票"),   TEXT("每次战斗胜利，金币 +6。"),                       0, 0},
        {EWhen::External,   TEXT("守墓人药酒"),   TEXT("每次战斗胜利，生命 +3。"),                       0, 0},
        {EWhen::External,   TEXT("王庭门闩"),   TEXT("每场战斗第一轮，格挡 +5。"),                     0, 5},
        {EWhen::External,   TEXT("停走的怀表"), TEXT("每场战斗从第四轮起，攻击 +4。"),                 4, 0},
        {EWhen::External,   TEXT("黑面包"), TEXT("生命不超过 30 时，攻击 +3，格挡 +3。"),          3, 3},
        {EWhen::BigBag,     TEXT("捞骰网"),   TEXT("骰袋里不少于 12 颗骰子时，攻击 +2。"),           2, 0},
        {EWhen::Always,     TEXT("战鼓残面"),   TEXT("每轮攻击 +4，格挡 −4。"),                        4,-4},
        {EWhen::WideReroll, TEXT("裁判骰盅"),   TEXT("一次重掷至少三颗骰子时，攻击 +3。"),             3, 0},
        {EWhen::Drawn, TEXT("收骰人的背篓"), TEXT("本轮每从骰袋摸 1 颗骰子，格挡 +2。"), 0, 2},
        {EWhen::AllOut, TEXT("掏空的骰袋"), TEXT("骰袋里的骰子全部上桌时，攻击 +6。"), 6, 0},
        {EWhen::Edited, TEXT("改过的赌约"), TEXT("每有一颗骰子被改点，攻击 +2，最多 +6。"), 2, 0},
        {EWhen::Straight, TEXT("巨弩断弦"), TEXT("凑成顺子或六连时，攻击 +8。"), 8, 0},
        {EWhen::External, TEXT("影子押票"), TEXT("每场战斗第一轮，攻击 +8，格挡 −4。"), 8, -4},
        {EWhen::External, TEXT("盔甲铆钉"), TEXT("上一轮没有掉血时，攻击 +3。"), 3, 0},
        {EWhen::Ones, TEXT("圣火烛头"), TEXT("场上每颗 1 点，攻击 +2。"), 2, 0},
        {EWhen::Raised, TEXT("倒流水瓶"), TEXT("重掷后总点数变高时，攻击 +3。"), 3, 0},
        {EWhen::Scatter, TEXT("空相框"), TEXT("凑成散点时，格挡 +5。"), 0, 5},
        {EWhen::External, TEXT("船长悬赏令"), TEXT("打败精英时，金币 +20。"), 0, 0},
        {EWhen::NoLone, TEXT("神殿椅脚"), TEXT("没有骰子落单时，攻击 +3，格挡 +3。"), 3, 3},
        {EWhen::External, TEXT("旧赌桌木片"), TEXT("精英战和首领战里，每轮攻击 +3。"), 3, 0}
    };
    static_assert(UE_ARRAY_COUNT(Items)==FFloorGear::Count);
    const FItem& Get(int32 Id)
    {
        static constexpr FItem Empty{EWhen::Always,TEXT(""),TEXT(""),0,0};
        return Id>=0 && Id<FFloorGear::Count?Items[Id]:Empty;
    }
}

const TCHAR* FFloorGear::Name(int32 Id){return GearRules::Get(Id).Name;}
const TCHAR* FFloorGear::Info(int32 Id){return GearRules::Get(Id).Info;}
bool FFloorGear::Risk(int32 Id){
    const auto& Item=GearRules::Get(Id);
    return Item.Attack<0 || Item.Block<0 || Id==Lead || Id==Debt;
}

FFloorHeroes::FReward FFloorGear::ComboReward(int32 Hero,int32 Row,TConstArrayView<int32> Gear)
{
    auto Total=FFloorHeroes::Reward(Hero,Row);
    for(int32 Id:Gear){
        const auto& Item=GearRules::Get(Id);
        if(!GearRules::MatchesCombo(Item.When,Row)) continue;
        Total.Attack+=Item.Attack;
        Total.Block+=Item.Block;
    }
    return Total;
}

void FFloorGear::Apply(TConstArrayView<int32> Gear,FFloorResult& Out,int32 BagSize,
                       int32 RerollMask,int32 Newcomers,int32 Kept,const FRound& Round)
{
    if(Out.Values.IsEmpty()) return;
    const int32 Total=Out.Values.Num(), All=(1<<Total)-1;
    const int32 Live=All&~Out.DisabledMask, Shields=Out.GuardMask&All, Swords=~Out.GuardMask&All;
    const int32 Row=Out.ComboRow;
    int32 Sum=0;
    int32 Ones=0;
    for(int32 I=0;I<Total;++I) if(Live&(1<<I)){Sum+=Out.Values[I]; Ones+=Out.Values[I]==1;}
    const int32 Held=int32(FMath::CountBits64(uint64(Kept & Live)));
    auto Showing=[&](int32 Pip,int32 Slots){
        for(int32 I=0;I<Total;++I) if((Slots&Live&(1<<I)) && Out.Values[I]==Pip) return true;
        return false;
    };
    // Low rolls on one side of the hand. A dead die spoils the set.
    auto Low=[&](int32 Slots){
        int32 N=0, Pips=0;
        for(int32 I=0;I<Total;++I) if(Slots&(1<<I)){++N; Pips+=Out.Values[I];}
        return N>=2 && !(Slots&~Live) && Pips<=2*N;
    };
    auto Active=[&](GearRules::EWhen When){
        using W=GearRules::EWhen;
        switch(When){
        case W::Pair: case W::TwoPairs: case W::Triple: case W::Different:
            return GearRules::MatchesCombo(When,Row) || (When==W::Different && Out.bScatter);
        case W::LowShields: return Low(Shields);
        case W::SmallBag: return BagSize<=7;
        case W::Newcomers: return Newcomers>=3;
        case W::OneReroll:
            return RerollMask>0 && FMath::IsPowerOfTwo(uint32(RerollMask));
        case W::FirstThrow: return RerollMask==0;
        case W::HighTotal: return Sum>=24;
        case W::Retained: return Held>0;
        case W::External: return false;
        case W::Always: return true;
        case W::TwinShields:
            for(int32 I=0;I<Total;++I) for(int32 J=I+1;J<Total;++J)
                if((Shields&Live&(1<<I)) && (Shields&Live&(1<<J)) && Out.Values[I]==Out.Values[J]) return true;
            return false;
        case W::LowSwords: return Low(Swords);
        case W::NoSix: return !Showing(6,All);
        case W::SwordSix: return Showing(6,Swords);
        case W::KeptTwo: return Held==2;
        case W::SameParity:
            if(Total<5) return false;
            for(int32 I=0;I<Total;++I) if((Out.DisabledMask&(1<<I)) || (Out.Values[I]^Out.Values[0])&1) return false;
            return true;
        case W::BigBag: return BagSize>=12;
        case W::WideReroll: return FMath::CountBits64(uint64(RerollMask&All))>=3;
        case W::Drawn: return Round.Drawn>0;
        case W::AllOut: return Round.bAllOut;
        case W::Edited: return Round.Edited>0;
        case W::Straight: return GearRules::MatchesCombo(When,Row);
        case W::Ones: return Ones>0;
        case W::Raised: return Round.bRaised;
        case W::Scatter: return Out.bScatter;
        case W::NoLone: return FMath::CountBits64(uint64(Live))>=2 && !Out.IsolatedMask;
        }
        return false;
    };
    // Some pieces pay once for every time their condition happened.
    auto Times=[&](GearRules::EWhen When){
        using W=GearRules::EWhen;
        return When==W::Drawn?Round.Drawn:When==W::Edited?FMath::Min(Round.Edited,3):When==W::Ones?Ones:1;
    };

    // A run hands out one of each. The sum itself stays additive. Clamp only after all trades, so picking the same
    // pieces in a different order can never change the outcome.
    for(int32 Id:Gear){
        if(Id<0 || Id>=Count) continue;
        const auto& Item=GearRules::Items[Id];
        if(!Active(Item.When)) continue;
        const int32 N=Times(Item.When);
        Out.Attack+=Item.Attack*N;
        Out.Block+=Item.Block*(Id==Lead?Held:N);
        Out.ActiveGear.AddUnique(Id);
    }
    Out.Attack=FMath::Max(0,Out.Attack);
    Out.Block=FMath::Max(0,Out.Block);
}
}
