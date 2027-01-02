#include "FloorDice.h"
#include "DiceRound.h"
#include "FloorGear.h"

namespace DiceTable
{
namespace FloorDice
{
    // These IDs are shared with rewards, room choices and the design catalogue.
    enum EKind : int32
    {
        White, Middle, Ends, Dive, Split, Submerge, Buoy, Merge, Breath, Camera,
        Number, Baton, Key, Logbook, Timeleap, Stands, Scoreboard, Odd, Even,
        DoubleLane, SwapLane, Wick, Lampshade, Crest, Tide, Darkroom, Shutter,
        Flint, Chalk, Magnet, Copper, Salt, Amethyst, Scales, Ruler, Twins, Pigeon,
        Bell, Echo, Orbit, Prism, Weight, Etching, Crescent, Gate, Firmament, FirstSignature,
        LoneLevel=100, Flask, EmberCore, Solder, Backdraft, Throne,
        Draught, Cable, Ballast, Compass, ShadowBox, Cutter, PrintClip, SeventhPlate,
        // Starters: one attack and one defense die for each hero, in hero order.
        Shears, LampNiche, Harpoon, HullPlank, Magnesium, DarkCloth,
        Creel, Drawer, Fuse, ReturnBox, EmberBox, TowRope, BurstCamera, Knocker, EmptyBag, CarbonPaper
    };
    struct FEntry
    {
        const TCHAR *Name, *Faces, *Info;
    };
    // Share the same sentence across rewards, the table and the bag.
    constexpr FEntry Catalogue[]={
        {TEXT("普通骰"), TEXT("123456"), TEXT("无额外修正。")},
        {TEXT("中段"), TEXT("233445"), TEXT("与另一颗骰子同为 3 或同为 4 时，这颗骰子的 3 和 4 互换。")},
        {TEXT("两端"), TEXT("112566"), TEXT("本轮没重掷过时，翻面得分更高就翻，1 和 6、2 和 5 互换。")},
        {TEXT("跳水"), TEXT("111666"), TEXT("首掷出 1 时，重掷这颗骰子必出 6。")},
        {TEXT("分水"), TEXT("112233"), TEXT("两颗骰子都有对应骰面时，这颗减 1，另一颗加 1。")},
        {TEXT("潜水"), TEXT("112356"), TEXT("作为防御骰时，格挡等于 7 减去它的点数。")},
        {TEXT("浮标"), TEXT("123345"), TEXT("凑成顺子时，若最高或最低点在防御骰上，格挡 +2。")},
        {TEXT("合流"), TEXT("123456"), TEXT("与另一颗相差 2 点时，两颗都变成中间的点数。")},
        {TEXT("憋气"), TEXT("111225"), TEXT("这颗攻击骰掷出 1 或 2，且凑成三条时，它的攻击按 6 算。")},
        {TEXT("水下相机"), TEXT("122334"), TEXT("不重掷且点数平均不超过 2.5 时，再得一次组合奖励，最多 12 点。")},
        {TEXT("号码"), TEXT("223455"), TEXT("连续上场且这颗骰子没重掷时，沿用它上轮的点数。")},
        {TEXT("接力棒"), TEXT("123456"), TEXT("这颗骰子用于防御时，下轮一颗新上场的骰子沿用它的点数。")},
        {TEXT("柜钥匙"), TEXT("123556"), TEXT("只重掷这颗骰子时，下轮一颗新上场的骰子沿用它的首掷点数。")},
        {TEXT("值班簿"), TEXT("133446"), TEXT("两对或四条中这颗骰子落单时，下轮一颗新上场的骰子沿用它的点数。")},
        {TEXT("石之门"), TEXT("123456"), TEXT("掷出 6 且没参与组合时，先打 30 点伤害，再重掷其余骰子。")},
        {TEXT("看台"), TEXT("112233"), TEXT("这颗骰子整轮没上场时，若有防御骰不超过 3 点，格挡 +5。")},
        {TEXT("记分牌"), TEXT("123345"), TEXT("这颗骰子整轮没上场时，凑出散点可获得 10 点攻击。")},
        {TEXT("奇数"), TEXT("113355"), TEXT("这颗防御骰与其他骰子都不同点时，每有一对，格挡 +2。")},
        {TEXT("偶数"), TEXT("224466"), TEXT("这颗骰子配成一对且另有对子时，这一对改成另一对的点数。每战限一次。")},
        {TEXT("双道"), TEXT("222555"), TEXT("用它凑出两组各 7 点的骰子，剩下那颗的点数加到格挡上。")},
        {TEXT("换道"), TEXT("113466"), TEXT("两颗骰子都有对方的骰面时，互换点数，取总分最高的一组。")},
        {TEXT("灯芯"), TEXT("112345"), TEXT("它以 1 或 2 配对时，攻击 +2，再加上组合提供的格挡。")},
        {TEXT("灯罩"), TEXT("223344"), TEXT("两颗防御骰同点或相差 1 时，格挡 +1，再加上较小的点数。")},
        {TEXT("浪尖"), TEXT("123566"), TEXT("它与另一颗同为 6 时，攻击 +14。")},
        {TEXT("潮汐"), TEXT("112566"), TEXT("它与另一颗合计 7 点时，攻击 +14，格挡 +1。")},
        {TEXT("暗箱"), TEXT("123456"), TEXT("凑成散点或顺子时，攻击 +14，格挡 +8。")},
        {TEXT("快门"), TEXT("123345"), TEXT("只重掷一颗且组合改变时，攻击 +12，格挡 +10。")},
        {TEXT("燧石"), TEXT("112346"), TEXT("这颗攻击骰为 1 或 2 时，攻击 +3。")},
        {TEXT("白垩"), TEXT("123345"), TEXT("两颗防御骰都为奇数或都为偶数时，格挡 +2。")},
        {TEXT("磁砂"), TEXT("122455"), TEXT("用它凑出一攻一防同点时，攻击和格挡各 +1。")},
        {TEXT("赤铜"), TEXT("133456"), TEXT("这颗骰子落单时，攻击加上全场最高的点数。")},
        {TEXT("青盐"), TEXT("112446"), TEXT("这颗骰子为偶数且没重掷过时，格挡 +2。")},
        {TEXT("紫英"), TEXT("123556"), TEXT("场上恰好有三颗奇数时，攻击 +3。")},
        {TEXT("天平"), TEXT("123456"), TEXT("两颗防御骰相差偶数时，都变成平均点数。")},
        {TEXT("刻尺"), TEXT("122345"), TEXT("它的前后两个点数都在场时，攻击 +4。")},
        {TEXT("双子星"), TEXT("112566"), TEXT("和任意一颗骰子凑成一对时，两颗一起翻面，1、6 互换，2、5 互换。")},
        {TEXT("信鸽"), TEXT("123456"), TEXT("它没上场时，场上点数最低的一颗翻到上轮出现过的最高点数。")},
        {TEXT("驿铃"), TEXT("123356"), TEXT("上轮没上场、这轮上场时，攻击和格挡各 +6。")},
        {TEXT("回声"), TEXT("122556"), TEXT("连续两轮上场且点数相同时，攻击再加它的点数。")},
        {TEXT("移星"), TEXT("123456"), TEXT("这颗骰子没重掷过时，点数加 1 或减 1，取得分较高的一边。")},
        {TEXT("棱光"), TEXT("123456"), TEXT("凑成散点时，攻击 +10，格挡 +6。")},
        {TEXT("砝码"), TEXT("112255"), TEXT("骰袋至多 7 颗时，每颗 1 点骰提供 2 点攻击和 1 点格挡。")},
        {TEXT("蚀刻"), TEXT("123446"), TEXT("从第二轮起，每颗上轮没出场的骰子提供 8 点攻击。")},
        {TEXT("缺月"), TEXT("123456"), TEXT("凑成散点时，一颗骰子翻到场上缺少的 2、3、4 或 5。")},
        {TEXT("星门"), TEXT("123456"), TEXT("它在场且这轮只重掷一颗骰子时，那颗翻到得分最高的一面。")},
        {TEXT("天穹"), TEXT("123456"), TEXT("顺子或五条额外获得 16 点格挡。")},
        #include "SignatureDice.inl"
        {TEXT("我独自升级"), TEXT("112234"), TEXT("落单计分时，随机一面永久 +3。这一击打死敌人则 +8。最高 60。")},
        {TEXT("储液罐"), TEXT("123456"), TEXT("重掷前随机改变三面和液色。1% 概率六面全变 6，之后不再变化。")},
        {TEXT("余烬芯"), TEXT("122345"), TEXT("计分时格挡 +4，达到 4 点清除 1 层减益。保留它可留下全部余盾。")},
        {TEXT("焊锡块"), TEXT("223346"), TEXT("顺子或对子把最低点补到均值。与另一颗火骰同场时，两颗的点数之和再攻击一次。")},
        {TEXT("倒灌风门"), TEXT("113455"), TEXT("出 1 时不计分，能量 +1。献祭能提高总分时，移除这颗的计分，火骰基础攻击 +30%。")},
        {TEXT("余烬王座残片"), TEXT("114566"), TEXT("半血以下，基础攻防各 +1。出手时把全部格挡按 1.25 倍转成攻击。")},
        {TEXT("吃水标"), TEXT("123456"), TEXT("这轮总点数比上轮低时，每低 1 点，攻击 +3，最多 +18。")},
        {TEXT("逆缆扣"), TEXT("233445"), TEXT("精英战和首领战里，它每轮只能掷一次，出手时额外造成 20 点穿透伤害。")},
        {TEXT("压舱石"), TEXT("112566"), TEXT("常规重掷不会降低它的点数。石之门重掷时留在原处。")},
        {TEXT("无潮港罗盘"), TEXT("133456"), TEXT("这轮最多重掷两次。重掷后点数没变时，顺时针翻到下一面。")},
        {TEXT("暗箱格"), TEXT("123346"), TEXT("有同点骰子时，取其中最高的点数，按同点骰子的颗数生成虚影攻击。")},
        {TEXT("裁片刀"), TEXT("233446"), TEXT("达到 4 点时，攻击 +6，并让一半攻击无视敌人护盾。暗箱格同时生效时，+6 改为 +12。")},
        {TEXT("显影夹"), TEXT("224455"), TEXT("连续两轮打出同一组合，再得一次基础组合奖励。清除 1 层噪点，攻击 +2。")},
        {TEXT("第七张底片"), TEXT("111566"), TEXT("这颗骰子落单计分时，伤害翻倍。每轮限一次。")},
        {TEXT("火剪"), TEXT("123456"), TEXT("点数计入攻击。")}, // 114
        {TEXT("灯龛"), TEXT("123456"), TEXT("点数计入格挡。")},
        {TEXT("鱼叉"), TEXT("123456"), TEXT("点数计入攻击。")},
        {TEXT("船板"), TEXT("123456"), TEXT("点数计入格挡。")},
        {TEXT("镁条"), TEXT("123456"), TEXT("点数计入攻击。")},
        {TEXT("遮光布"), TEXT("123456"), TEXT("点数计入格挡。")},
        {TEXT("鱼篓"), TEXT("112345"), TEXT("掷出 1 或 2 时，从骰袋再摸 1 颗掷上桌。")}, // 120
        {TEXT("抽屉"), TEXT("123456"), TEXT("掷出偶数时，从骰袋再摸 1 颗掷上桌。")},
        {TEXT("引线"), TEXT("112233"), TEXT("每次落桌，都从骰袋再摸 1 颗掷上桌。")},
        {TEXT("归还箱"), TEXT("134456"), TEXT("掷出 4 点以上时，先记下点数，再回骰袋，换 1 颗掷上桌。")},
        {TEXT("火种匣"), TEXT("122334"), TEXT("掷出 3 点以上时，再摸 1 颗掷上桌。摸到攻击骰时，攻击 +4。")},
        {TEXT("拖缆"), TEXT("123556"), TEXT("掷出 5 或 6 时，从骰袋再摸 2 颗掷上桌。")},
        {TEXT("连拍机"), TEXT("123456"), TEXT("掷出场上没有的点数时，从骰袋再摸 2 颗掷上桌。")},
        {TEXT("门环"), TEXT("122346"), TEXT("本轮每摸过 1 颗骰子，攻击 +3。")},
        {TEXT("空袋子"), TEXT("112345"), TEXT("骰袋里的骰子全部上桌时，格挡 +8。")},
        {TEXT("复写纸"), TEXT("223556"), TEXT("掷出 5 点以上时，复制场上品级最高的另一颗骰子，放进骰袋，打完这场消失。每轮一次。")},
    };
    static_assert(FirstSignature==46 && Shears==FFloorDie::FirstStarter && Creel==FFloorDie::FirstDrawer);
    static_assert(CarbonPaper==FFloorDie::Carbon && CarbonPaper+1==FFloorDie::Count && UE_ARRAY_COUNT(Catalogue)==FFloorDie::Count);

    // Never change a physical face to zero. A separate mask is applied while
    // ranking the hand, and is also used by every trigger that looks at pips.
    int32 Unscored(const TArray<FFloorDie>& Bag,TConstArrayView<int32> Slots,TConstArrayView<int32> Values)
    {
        int32 Mask=0;
        if(Slots.Num()==Values.Num()) for(int32 I=0;I<Slots.Num();++I){
            const auto& Die=Bag[Slots[I]];
            if(Die.bCursedLocked || (Die.Kind==Backdraft && Values[I]==1)) Mask|=1<<I;
        }
        return Mask;
    }

    struct FScoredHand
    {
        int32 Sum=0, Most=0, Row=INDEX_NONE, Isolated=0, Counts[FFloorDie::MaxFace+1]={};
        bool bStraight=false, bScatter=false;
        explicit FScoredHand(TConstArrayView<int32> V,int32 Disabled)
        {
            if(V.IsEmpty()) return;
            int32 Live=0;
            for(int32 I=0;I<V.Num();++I) if(!(Disabled&(1<<I))){
                ++Counts[V[I]];
                Sum+=V[I];
                ++Live;
            }
            int32 Second=0, Pairs=0, Triples=0, Kinds=0, Run=0, Longest=0;
            for(int32 Count:Counts){
                if(Count>Most){Second=Most;Most=Count;}
                else Second=FMath::Max(Second,Count);
                Pairs+=Count==2;
                Triples+=Count>=3;
                Kinds+=Count>0;
                Run=Count?Run+1:0;
                Longest=FMath::Max(Longest,Run);
            }
            // A straight is any five in a row. A scatter shows five different
            // pips, or no repeat at all on a shorter hand. Neither survives a
            // disabled die. Of several readings the strongest one counts, but
            // six dice with one pair hold a scatter too and both of them pay.
            bStraight=!Disabled && Longest>=5;
            if(Most>=6) Row=11;
            else if(Most==5) Row=7;
            else if(!Disabled && Longest>=6) Row=10;
            else if(Triples>=2) Row=9;
            else if(Most==4) Row=6;
            else if(bStraight) Row=4;
            else if(Most==3) Row=Second>=2?5:3;
            else if(Pairs>=3) Row=8;
            else if(Pairs==2) Row=2;
            else if(Pairs==1) Row=1;
            else if(!Disabled && Live) Row=0;
            bScatter=!Row || (Row==1 && !Disabled && Kinds>=5);
            bStraight=Row==4 || Row==10;
            if(!bStraight) for(int32 I=0;I<V.Num();++I)
                if(!(Disabled&(1<<I)) && Counts[V[I]]==1) Isolated|=1<<I;
        }
    };

    FFloorHeroes::FReward RowReward(int32 Hero,int32 Row,bool Scatter)
    {
        auto Out=FFloorHeroes::Reward(Hero,Row);
        if(Scatter && Row){
            const auto More=FFloorHeroes::Reward(Hero,0);
            Out.Attack+=More.Attack;
            Out.Block+=More.Block;
        }
        return Out;
    }

    int32 LiveRow(const TArray<FFloorDie>& Bag,TConstArrayView<int32> Slots,TConstArrayView<int32> Values)
    {
        return FScoredHand(Values,Unscored(Bag,Slots,Values)).Row;
    }

    // With the line-up fixed, these effects depend only on the hand category.
    // Use the same calculation in the reference, live preview and settlement.
    struct FDistinctBonus
    {
        bool ScoreboardActive=false, DarkroomActive=false;
        bool PrismActive=false, FirmamentActive=false;
        int32 Attack=0, Block=0;
    };
    FDistinctBonus DistinctBonus(const TArray<FFloorDie>& Bag,TConstArrayView<int32> Slots,
                                 int32 Hero,int32 Row,bool Scatter)
    {
        FDistinctBonus Out;
        const bool Distinct=Scatter || Row==4 || Row==10;
        if((!Distinct && Row!=7 && Row!=11) || Slots.IsEmpty()) return Out;
        for(int32 Id=0;Id<Bag.Num();++Id){
            if(Bag[Id].bCursedLocked) continue;
            if(Bag[Id].Kind==Scoreboard && Scatter && !Slots.Contains(Id))
                Out.ScoreboardActive=true;
            if(Distinct && Bag[Id].Kind==Darkroom && Slots.Contains(Id)) Out.DarkroomActive=true;
            if(Scatter && Bag[Id].Kind==Prism && Slots.Contains(Id)) Out.PrismActive=true;
            if(Row>1 && Bag[Id].Kind==Firmament && Slots.Contains(Id)) Out.FirmamentActive=true;
        }
        if(Out.ScoreboardActive) Out.Attack+=10;
        if(Out.DarkroomActive){ Out.Block+=8; if(Hero==2) Out.Attack+=14; }
        if(Out.PrismActive){ Out.Attack+=10; Out.Block+=6; }
        if(Out.FirmamentActive) Out.Block+=16;
        return Out;
    }

    int32 LaneBlock(const TArray<int32>& Values, int32 Lane)
    {
        // Try every partner and both possible orders of the other pair.
        int32 Best=0;
        if(Values.Num()!=5) return Best;
        for(int32 Partner=0; Partner<5; ++Partner){
            if(Partner==Lane || Values[Lane]+Values[Partner]!=7) continue;
            for(int32 A=0; A<5; ++A){
                if(A==Lane || A==Partner) continue;
                for(int32 B=A+1; B<5; ++B){
                    if(B==Lane || B==Partner || Values[A]+Values[B]!=7) continue;
                    const int32 Left=10-Lane-Partner-A-B; // 0+1+2+3+4
                    Best=FMath::Max(Best,Values[Left]);
                }
            }
        }
        return Best;
    }
}

bool FFloorDie::Active(int32 Kind)
{
    if(Kind<0 || Kind>=Count) return false;
    switch(Kind){
    case 1: case 2: case 4: case 7: case 13: case 18: case 19: case 33: case 41:
    case 57: case 60: case 62: case 63:
    case 69: case 75: case 78: case 80:
    case 91: case 94: case 96: case 98: return false;
    default:return true;
    }
}

bool FFloorDie::Guards(int32 Kind)
{
    // Every active die is one or the other. Effects that need a defensive die
    // are defensive themselves, so a bag can be built around either side.
    switch(Kind){
    case 1: case 4: case 5: case 6: case 10: case 11: case 12: case 15: case 17: case 19:
    case 22: case 25: case 28: case 31: case 33: case 36: case 37: case 40: case 45:
    case 47: case 49: case 51: case 53: case 55: case 56: case 57: case 59: case 60: case 63:
    case 65: case 67: case 75: case 79: case 82: case 85: case 86: case 89: case 90: case 91:
    case 92: case 94: case 95: case 102: case 103: case 105: case 107: case 108: case 112:
    case 115: case 117: case 119: case 120: case 124: case 126: case 128: return true;
    default:return false;
    }
}

int32 FFloorDie::OwnerOf(int32 Kind)
{
    if(Starter(Kind)) return (Kind-FirstStarter)/2;
    if(Kind>=FirstDrawer) return Kind>=124 && Kind<=126 ? Kind-124 : INDEX_NONE;
    if(Kind>=100) return Kind>=102 ? (Kind-102)/4 : INDEX_NONE;
    if(Kind>=21 && Kind<=26) return (Kind-21)/2;
    return Kind>=FloorDice::FirstSignature && Kind<Count ? (Kind-FloorDice::FirstSignature)/18 : INDEX_NONE;
}

int32 FFloorDie::TierOf(int32 Kind)
{
    if(Kind<0 || Kind>=Count) return 0;
    if(Kind>=100){
        static constexpr int32 Tiers[]={3,2,1,1,2,3,1,1,2,2,1,1,2,3,
            0,0,0,0,0,0, 0,1,2,1,2,2,2,2,1,2};
        static_assert(100+UE_ARRAY_COUNT(Tiers)==Count);
        return Tiers[Kind-100];
    }
    if(Kind>=FloorDice::FirstSignature){
        const int32 I=(Kind-FloorDice::FirstSignature)%18;
        return I<4?0:I<10?1:I<15?2:3;
    }
    if(Kind>=27) return Kind<33?0:Kind<39?1:Kind<43?2:3;
    if(Kind==14) return 3;
    if(Kind==9 || Kind==16 || (Kind>=18 && Kind<=20)) return 2;
    return Kind<=2 || Kind==10 ? 0 : 1;
}

// A chapter brings at most three dice. Everything not listed is there from the
// first run. Heroes' chapters are 1..9, bosses' 10..18.
int32 FFloorDie::ChapterOf(int32 Kind)
{
    static constexpr int32 Table[18][3]={
        {54,58,102},{50,103,105},{56,104,124},
        {73,106,107},{76,79,108},{77,109,125},
        {87,110,111},{93,97,113},{95,112,126},
        {120,121,128},{11,29,45},{12,35,0},{122,123,127},{36,100,129},{20,42,101},
        {9,0,0},{44,0,0},{15,16,0}};
    if(Kind>0) for(int32 Chapter=0;Chapter<18;++Chapter)
        for(int32 K:Table[Chapter]) if(K==Kind) return Chapter+1;
    return 0;
}

// Which layer had to be cleared before a die joined the layered pool.
int32 FFloorDie::LayerOf(int32 Kind)
{
    switch(Kind){
    // 摸空骰袋, and one of: 换岗轮转 / 凑七锚定 / 重投微调
    case 11: case 12: case 29: case 45: case 120: case 121: case 122: case 123: case 127: case 128:
    case 51: case 53: case 54: case 59: case 103:
    case 71: case 73: case 77: case 79: case 81:
    case 87: case 89: case 93: case 95: case 99: return 1;
    // 留白控场, 重投海啸, 跨职改写, and one of: 残火护盾 / 吃水抗锁 / 虚影收割
    case 15: case 20: case 35: case 36: case 42: case 101:
    case 102: case 104: case 105:
    case 106: case 107: case 108:
    case 110: case 111: case 112: case 113: return 2;
    // The awkward ones, for someone who already knows the rest.
    case 9: case 44: case 129: case 56: case 124: case 109: case 125: case 126: return 3;
    default: return 0;
    }
}

FFloorDie::FFloorDie(int32 InKind)
    : Kind(InKind>=0 && InKind<Count ? InKind : 0),
      Faces(FloorDice::Catalogue[Kind].Faces)
{}

FString FFloorDie::Name() const { if(bCursedLocked) return TEXT("诅咒骰"); return FString(FloorDice::Catalogue[Kind].Name)+(bCopy?TEXT(" 复制"):TEXT("")); }
FString FFloorDie::Info() const
{
    if(bCursedLocked) return TEXT("六面空白，可重掷。不计分，不能改面或移除。");
    if(Kind==FloorDice::Flask && Liquid<0) return Faces==TEXT("666666")?TEXT("六面全为 6。底液变清，不再跳动。"):TEXT("重掷不再变面。底液变清，不再跳动。");
    return FloorDice::Catalogue[Kind].Info;
}

int32 FFloorDie::RerollValue(int32 First, int32 Raw) const
{
    return Kind==FloorDice::Dive && First==1 && HasFace(6) ? 6 : Raw;
}
FString FFloorDie::FaceList(const FString& Numbers)
{
    FString Out;
    Out.Reserve(Numbers.Len()*2);
    for(TCHAR Number:Numbers){
        if(!Out.IsEmpty()) Out.AppendChar(TEXT(' '));
        Out.AppendInt(Number-'0');
    }
    return Out;
}
FString FFloorDie::Label() const { if(bCursedLocked) return Name(); return Name()+TEXT("  ")+FaceList(Faces); }
bool FFloorDie::HasFace(int32 Value) const
{
    int32 Index;
    return Value>=1 && Value<=MaxFace && Faces.FindChar(TCHAR('0'+Value),Index);
}

void FFloorHand::Draw(const TArray<FFloorDie>& Bag, FRandomStream& Random, bool bFirstFight,int32 Opening)
{
    if(bCommitted){
        PrevSlots=Slots;
        PrevValues=Settled.Values;
        Relay=Settled.Pass;
    }
    bOpeningFight=bFirstFight;
    bCommitted=false;
    Settled={};
    Rerolled=LastMask=Kept=BankAttack=BankBlock=Drawn=0;
    bRoles=true;
    bMoreRerolls=false;
    PriorRoll.Reset();
    First.Reset();
    Current.Reset();
    Slots.Reset();
    if(!ensure(!Bag.IsEmpty())) return;

    TArray<int32> Order;
    Order.Reserve(Bag.Num());
    for(int32 I=0; I<Bag.Num(); ++I) Order.Add(I);
    for(int32 I=Order.Num()-1; I>0; --I) Order.Swap(I,Random.RandRange(0,I));
    const int32 Hand=FMath::Min(FMath::Clamp(Opening,1,Table),Order.Num());
    Slots.Append(Order.GetData(),Hand);
}

int32 FFloorHand::GuardsOf(const TArray<FFloorDie>& Bag,TConstArrayView<int32> Ids) const
{
    if(!bRoles) return 24;
    int32 Mask=0;
    for(int32 I=0;I<Ids.Num();++I) if(FFloorDie::Guards(Bag[Ids[I]].Kind)) Mask|=1<<I;
    return Mask;
}

int32 FFloorHand::LastRow(const TArray<FFloorDie>& Bag) const
{
    if(PrevSlots.IsEmpty() || PrevSlots.Num()!=PrevValues.Num()) return INDEX_NONE;
    for(int32 Id:PrevSlots) if(!Bag.IsValidIndex(Id)) return INDEX_NONE;
    return FloorDice::LiveRow(Bag,PrevSlots,PrevValues);
}

int32 FFloorHand::Extend(int32 Id)
{
    if(bCommitted || Slots.Num()>=Table || Slots.Contains(Id) || Current.Num()!=Slots.Num()) return INDEX_NONE;
    ++Drawn;
    return Slots.Add(Id);
}

void FFloorHand::Return(const TArray<FFloorDie>& Bag,int32 Slot,int32 Id)
{
    if(bCommitted || !Current.IsValidIndex(Slot) || Slots.Contains(Id)) return;
    (Guard(Bag,Slot)?BankBlock:BankAttack)+=Current[Slot];
    ++Drawn;
    Slots[Slot]=Id;
}

// A drawn die has no earlier throw this round, so first and current agree.
void FFloorHand::LandDrawn(int32 Slot,int32 Value)
{
    if(!Slots.IsValidIndex(Slot)) return;
    for(auto* List:{&First,&Current}){
        if(List->Num()<Slots.Num()) List->SetNumZeroed(Slots.Num());
        (*List)[Slot]=Value;
    }
    if(!PriorRoll.IsEmpty()){
        PriorRoll.SetNumZeroed(Slots.Num());
        PriorRoll[Slot]=Value;
    }
}

void FFloorHand::AllowReroll()
{
    if(Current.IsEmpty() || Current.Num()!=Slots.Num() || First.Num()!=Slots.Num()) return;
    if(bCommitted){
        Current=Settled.Values;
        bCommitted=false;
    }
    bMoreRerolls=true;
}

// Same dice, thrown again as if for the first time.
void FFloorHand::Renew()
{
    bCommitted=bMoreRerolls=false;
    Rerolled=LastMask=Kept=0;
    First.Reset();
    Current.Reset();
    PriorRoll.Reset();
}

// Called for loose dice only, as each lands.
int32 FFloorHand::RolledValue(const TArray<FFloorDie>& Bag, int32 Slot, int32 Raw) const
{
    if(bOpeningFight || bCommitted || (Rerolled && !bMoreRerolls) || !First.IsValidIndex(Slot) ||
       !Slots.IsValidIndex(Slot) || !Bag.IsValidIndex(Slots[Slot])) return Raw;
    const auto& Die=Bag[Slots[Slot]];
    if(Die.bCursedLocked) return Raw;
    if(Die.Kind==FloorDice::Ballast && Current.IsValidIndex(Slot) && Die.HasFace(Current[Slot]))
        return FMath::Max(Raw,Current[Slot]);
    if(Rerolled&(1<<Slot)) return Raw;
    return Die.RerollValue(First[Slot],Raw);
}

void FFloorHand::Land(const TArray<int32>& Values, int32 RerollMask)
{
    if(bCommitted || (Rerolled && !bMoreRerolls) || Slots.IsEmpty() || Values.Num()!=Slots.Num()) return;
    for(int32 V:Values) if(V<1 || V>FFloorDie::MaxFace) return;
    if(First.IsEmpty()){
        if(RerollMask!=0) return;
        First=Values;
    }else{
        if(RerollMask<=0 || RerollMask>All()) return;
        PriorRoll=Current.IsEmpty()?First:Current;
        LastMask=RerollMask;
        Rerolled|=RerollMask;
        bMoreRerolls=false;
    }
    Current=Values;
}

#include "SignatureRules.inl"

TArray<FFloorMod> FFloorHand::Mods(const TArray<FFloorDie>& Bag) const
{
    return CollectMods(Bag,INDEX_NONE,0);
}

TArray<FFloorMod> FFloorHand::CollectMods(const TArray<FFloorDie>& Bag,int32 Source,int32 Sacrificed) const
{
    using namespace FloorDice;
    TArray<FFloorMod> Options;
    if(bOpeningFight || bCommitted || Current.IsEmpty() || Current.Num()!=Slots.Num()) return Options;

    const int32 Total=Slots.Num(), Guards=GuardsOf(Bag,Slots);
    int32 Counts[FFloorDie::MaxFace+1]={};
    auto Available=[&](int32 I){return !(Sacrificed&(1<<I)) && !Bag[Slots[I]].bCursedLocked;};
    for(int32 I=0;I<Total;++I) if(Available(I)) ++Counts[Current[I]];
    // Relay can also come from a key or a retired logbook. Highlight only
    // the defensive baton that actually passed this value last round.
    int32 BatonSource=INDEX_NONE;
    const int32 PrevGuards=GuardsOf(Bag,PrevSlots);
    if(Relay) for(int32 J=0;J<PrevSlots.Num();++J) if(PrevGuards&(1<<J)){
        const int32 Id=PrevSlots[J];
        if(Bag[Id].Kind==Baton && !Bag[Id].bCursedLocked && PrevValues[J]==Relay){
            BatonSource=Slots.IndexOfByKey(Id);
            break;
        }
    }
    auto Add=[&](int32 Kind, int32 A, int32 X, int32 B=INDEX_NONE, int32 Y=0)
    {
        if(Current[A]==X || !Available(A) || !Bag[Slots[A]].HasFace(X)) return;
        if(B!=INDEX_NONE && (A==B || !Available(B) || !Bag[Slots[B]].HasFace(Y))) return;

        TArray<int32> Changed=Current;
        Changed[A]=X;
        if(B!=INDEX_NONE) Changed[B]=Y;
        for(const auto& Option:Options)
            if(Option.Kind==Kind && Option.Values==Changed) return;

        FFloorMod& Option=Options.AddDefaulted_GetRef();
        Option.Kind=Kind;
        Option.SpecialSlot=Kind==Baton?BatonSource:A;
        Option.SourceSlot=Slots.IsValidIndex(Source)?Source:INDEX_NONE;
        Option.Values=MoveTemp(Changed);
        const TCHAR* Title=Kind==Baton ? TEXT("接棒") : Catalogue[Kind].Name;
        Option.Label=FString::Printf(TEXT("%s  %d→%d"),Title,Current[A],X);
        if(B!=INDEX_NONE)
            Option.Label+=FString::Printf(TEXT("  %d→%d"),Current[B],Y);
    };

    bool bSwap=false;
    for(int32 I=0; I<Slots.Num(); ++I){
        if(!Available(I) || (Source>=0 && I!=Source)) continue;
        const int32 V=Current[I];
        const int32 Prev=PrevSlots.IndexOfByKey(Slots[I]);
        const int32 Kind=Bag[Slots[I]].Kind;
        switch(Kind){
        case Middle:
            if((V==3 || V==4) && Counts[V]>=2) Add(Kind,I,7-V);
            break;
        case Ends:
            if(!Rerolled) Add(Kind,I,7-V);
            break;
        case Split:
            for(int32 J=0; J<Slots.Num(); ++J) Add(Kind,I,V-1,J,Current[J]+1);
            break;
        case Merge:
            for(int32 J=0; J<Slots.Num(); ++J){
                if(FMath::Abs(V-Current[J])!=2) continue;
                const int32 Mid=(V+Current[J])/2;
                Add(Kind,I,Mid,J,Mid);
            }
            break;
        case Number:
            if(Prev!=INDEX_NONE && !(Rerolled & (1<<I))) Add(Kind,I,PrevValues[Prev]);
            break;
        case Backdraft: case Cutter:{
            if(Kind==Cutter && V<4) break;
            FFloorMod& Option=Options.AddDefaulted_GetRef();
            Option.Kind=Kind;
            Option.SpecialSlot=I;
            Option.SourceSlot=I;
            Option.Values=Current;
            Option.Label=FString::Printf(TEXT("%s · 第 %d 颗"),Kind==Backdraft?TEXT("献祭倒灌风门"):TEXT("裁片刀拆分"),I+1);
            break;
        }
        case Even:
            if(!bEvenUsed && Counts[V]==2){
                for(int32 Target=1; Target<=6; ++Target){
                    if(Target==V || Counts[Target]!=2) continue;
                    for(int32 J=0; J<Slots.Num(); ++J)
                        if(Current[J]==V) Add(Kind,I,Target,J,Target);
                }
            }
            break;
        case SwapLane:
            bSwap=true;
            break;
        case Scales:
            for(int32 A=0;A<Total;++A) for(int32 B=A+1;B<Total;++B){
                if(!(Guards&(1<<A)) || !(Guards&(1<<B)) || Current[A]==Current[B] || (Current[A]+Current[B])%2) continue;
                const int32 Mid=(Current[A]+Current[B])/2;
                Add(Kind,A,Mid,B,Mid);
            }
            break;
        case Twins:
            if(Counts[V]==2 && (V<=2 || V>=5)){
                for(int32 J=0;J<Slots.Num();J++)
                    if(I!=J && Current[J]==V) Add(Kind,I,7-V,J,7-V);
            }
            break;
        case Orbit:
            if(!(Rerolled & (1<<I))){ Add(Kind,I,V-1); Add(Kind,I,V+1); }
            break;
        case Crescent:
            if(FScoredHand(Current,Unscored(Bag,Slots,Current)|Sacrificed).bScatter){
                for(int32 Missing=2;Missing<=5;++Missing) if(!Counts[Missing])
                    for(int32 J=0;J<Slots.Num();J++) Add(Kind,J,Missing);
            }
            break;
        case Gate:
            if(const int32 Solo=SignatureRules::SingleThrow(Rerolled);Solo!=INDEX_NONE)
                for(int32 N=1;N<=FFloorDie::MaxFace;++N) Add(Kind,Solo,N);
            break;
        default: break;
        }
        if(Source<0 && Relay && Prev==INDEX_NONE) Add(Baton,I,Relay); // Legacy single-step order.
    }
    // After the seated dice, resolve a passed value with no seated source,
    // then the pigeon. Each gets one best target, never one edit per target.
    if(Relay && Source==(BatonSource<0?Total:BatonSource))
        for(int32 I=0;I<Total;++I) if(!PrevSlots.Contains(Slots[I])) Add(Baton,I,Relay);
    if(bSwap){
        for(int32 I=0; I<Slots.Num(); ++I)
            for(int32 J=I+1; J<Slots.Num(); ++J)
                Add(SwapLane,I,Current[J],J,Current[I]);
    }
    if((Source<0 || Source==Total+1) && !PrevValues.IsEmpty()){
        for(int32 Id=0;Id<Bag.Num();++Id){
            if(Bag[Id].Kind!=Pigeon || Bag[Id].bCursedLocked || Slots.Contains(Id)) continue;
            int32 Highest=0, Lowest=FFloorDie::MaxFace;
            for(int32 I=0;I<PrevSlots.Num();++I) if(!Bag[PrevSlots[I]].bCursedLocked) Highest=FMath::Max(Highest,PrevValues[I]);
            for(int32 I=0;I<Total;++I) if(Available(I)) Lowest=FMath::Min(Lowest,Current[I]);
            if(Highest>Lowest) for(int32 I=0;I<Total;++I) if(Current[I]==Lowest) Add(Pigeon,I,Highest);
            break;
        }
    }
    if(Source<0 || (Slots.IsValidIndex(Source) && Bag[Slots[Source]].Kind>=FirstSignature && Bag[Slots[Source]].Kind<LoneLevel))
        SignatureMods(Bag,Source,Sacrificed,Add);
    return Options;
}

FFloorHeroes::FReward FFloorHand::ComboReward(const TArray<FFloorDie>& Bag,int32 Hero,int32 Row,
                                             TConstArrayView<int32> Gear) const
{
    if(bOpeningFight) return FFloorHeroes::Reward(Hero,Row);
    auto Total=FFloorGear::ComboReward(Hero,Row,Gear);
    const auto Extra=FloorDice::DistinctBonus(Bag,Slots,Hero,Row,!Row);
    const auto Signature=SignatureCombo(Bag,Hero,Row);
    Total.Attack+=Extra.Attack+Signature.Attack;
    Total.Block+=Extra.Block+Signature.Block;
    return Total;
}

FFloorResult FFloorHand::Preview(const TArray<FFloorDie>& Bag, int32 ModIndex, int32 Hero,
                                TConstArrayView<int32> Gear) const
{
    if(ModIndex!=INDEX_NONE){
        const auto Options=Mods(Bag);
        if(Options.IsValidIndex(ModIndex)) return Score(Bag,Hero,Gear,MakeArrayView(&Options[ModIndex],1));
    }
    return Score(Bag,Hero,Gear,{});
}

int64 FFloorResult::Rank(int32 EnemyHP,int32 Shield,int32 Incoming) const
{
    const int32 Net=FMath::Max(0,Attack-Shield)+Pierce;
    const bool Lethal=EnemyHP>0 && Net>=EnemyHP;
    // Damage kept off the player, less whatever shield the hand hands the enemy.
    const int32 Useful=Lethal?EnemyHP:Net+Incoming-FMath::Max(0,FMath::Max(0,Incoming+Threat)-Block)-Ward;
    // One useful point beats all surplus pips, and a kill precludes retaliation.
    return (Lethal?(int64(1)<<60):0)+int64(Useful)*(int64(1)<<30)+Attack+Pierce+Block;
}

FFloorChain FFloorHand::AutoMods(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<int32> Gear,
                                TFunctionRef<int64(const FFloorResult&)> Rank) const
{
    FFloorChain Chain;
    Chain.Final=Score(Bag,Hero,Gear,{});
    if(bOpeningFight || bCommitted || Chain.Final.Values.IsEmpty()) return Chain;
    // Only candidate generation sees edited faces. Physical triggers in Score
    // always read the original landing. Never branch into future slots.
    FFloorHand Working=*this;
    int32 Sacrificed=0;
    int64 Best=Rank(Chain.Final);
    for(int32 I=0;I<Slots.Num()+2;++I){
        if((I==Slots.Num() && !Relay) || (I==Slots.Num()+1 && PrevSlots.IsEmpty())) continue;
        auto Options=Working.CollectMods(Bag,I,Sacrificed);
        if(Options.IsEmpty()) continue;
        FFloorMod& Step=Chain.Steps.AddDefaulted_GetRef();
        FFloorMod Winner;
        for(auto& Option:Options){
            Step=MoveTemp(Option);
            auto Candidate=Score(Bag,Hero,Gear,Chain.Steps);
            const int64 Value=Rank(Candidate);
            if(Value<=Best) continue;
            Best=Value;
            Winner=MoveTemp(Step);
            Chain.Final=MoveTemp(Candidate);
        }
        if(Winner.Values.IsEmpty()){
            Chain.Steps.Pop(EAllowShrinking::No);
            continue;
        }
        Step=MoveTemp(Winner);
        Working.Current=Step.Values;
        if(Step.Kind==FloorDice::Backdraft) Sacrificed|=1<<Step.SpecialSlot;
        if(Step.Kind==FloorDice::Even) Working.bEvenUsed=true;
    }
    return Chain;
}

FFloorResult FFloorHand::Score(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<int32> Gear,
                              TConstArrayView<FFloorMod> Steps) const
{
    using namespace FloorDice;
    if(bCommitted) return Settled;
    FFloorResult Out;
    if(Current.IsEmpty() || Current.Num()!=Slots.Num()) return Out;
    const int32 Total=Slots.Num();
    const int32 Guards=Out.GuardMask=GuardsOf(Bag,Slots);
    auto Guard=[Guards](int32 I){return (Guards&(1<<I))!=0;};
    Out.Values=Steps.IsEmpty()?Current:Steps.Last().Values;
    Out.DisabledMask=Unscored(Bag,Slots,Out.Values);
    for(const auto& Step:Steps) if(Step.Kind==Backdraft) Out.DisabledMask|=1<<Step.SpecialSlot;
    const FScoredHand Hand(Out.Values,Out.DisabledMask);
    const int32 Row=Out.ComboRow=Hand.Row;
    Out.IsolatedMask=Hand.Isolated;
    Out.bScatter=Hand.bScatter;
    TArray<int32> Filtered;
    if(Out.DisabledMask){
        Filtered=Out.Values;
        for(int32 I=0;I<Slots.Num();++I) if(Out.DisabledMask&(1<<I)) Filtered[I]=0;
    }
    const auto& V=Out.DisabledMask?Filtered:Out.Values;
    const auto Bonus=RowReward(Hero,Row,Out.bScatter);
    Out.Attack=Bonus.Attack+BankAttack;
    Out.Block=Bonus.Block+Carry+BankBlock;
    for(int32 I=0;I<Total;++I) (Guard(I)?Out.Block:Out.Attack)+=V[I];
    if(bOpeningFight) return Out;

    const auto& Counts=Hand.Counts;
    int32 Pairs=0;
    for(int32 N:Counts) if(N==2) ++Pairs;
    auto Note=[&](int32 Kind){
        if(Out.TriggerKinds.Contains(Kind)) return;
        Out.TriggerKinds.Add(Kind);
        if(!Out.Extra.IsEmpty()) Out.Extra+=TEXT(" · ");
        Out.Extra+=Catalogue[Kind].Name;
    };
    for(const auto& Step:Steps){
        Note(Step.Kind);
        if(Step.Kind==SignatureRules::SparkStone && Guard(Step.SpecialSlot)) Out.Block-=V[Step.SpecialSlot];
    }
    // Each defensive die replaces only its own contribution. All conditional
    // bonuses are per effect, even if both defensive dice meet the trigger.
    int32 BatonPass=0;
    bool bDiveBlock=false, bOddBlock=false;
    for(int32 I=0; I<Total; ++I){
        if(!V[I] || !Guard(I)) continue;
        const int32 Kind=Bag[Slots[I]].Kind;
        if(Kind==Submerge){
            Out.Block+=FMath::Max(0,7-V[I])-V[I];
            bDiveBlock=true;
        }
        if(Kind==Odd && Counts[V[I]]==1 && Pairs>0) bOddBlock=true;
        if(Kind==Baton) BatonPass=FMath::Max(BatonPass,V[I]);
    }
    if(bDiveBlock) Note(Submerge);
    if(bOddBlock){Out.Block+=2*Pairs;Note(Odd);}

    bool bHasStands=false;
    for(int32 ID=0; ID<Bag.Num(); ++ID){
        if(Slots.Contains(ID) || Bag[ID].bCursedLocked) continue;
        bHasStands|=Bag[ID].Kind==Stands;
    }
    bool bLowGuard=false;
    int32 Lowest=0, Highest=0, Shade=INDEX_NONE;
    bool bEvenGuards=false;
    for(int32 I=0;I<Total;++I) if(V[I]){
        Lowest=Lowest?FMath::Min(Lowest,V[I]):V[I];
        Highest=FMath::Max(Highest,V[I]);
        if(!Guard(I)) continue;
        bLowGuard|=V[I]<=3;
        for(int32 J=I+1;J<Total;++J) if(V[J] && Guard(J)){
            if(FMath::Abs(V[I]-V[J])<=1) Shade=FMath::Max(Shade,FMath::Min(V[I],V[J]));
            bEvenGuards|=(V[I]+V[J])%2==0;
        }
    }
    if(bHasStands && bLowGuard){
        Out.Block+=5;
        Note(Stands);
    }
    const auto Distinct=DistinctBonus(Bag,Slots,Hero,Row,Out.bScatter);
    Out.Attack+=Distinct.Attack;
    Out.Block+=Distinct.Block;
    if(Distinct.ScoreboardActive) Note(Scoreboard);
    if(Distinct.PrismActive) Note(Prism);
    if(Distinct.FirmamentActive) Note(Firmament);

    // Physical triggers use the landed values, not the previewed modifications.
    bool bJump=false, bPhoto=false, bFloat=false;
    bool bWick=false, bShade=false, bCrest=false, bTide=false, bShutter=false;
    int32 BreathBonus=0, LaneBonus=0, KeyPass=0, BookPass=0;
    for(int32 I=0; I<Slots.Num(); ++I){
        if(!V[I]) continue;
        switch(Bag[Slots[I]].Kind){
        case Dive:
            if((Rerolled & (1<<I)) && First[I]==1 && Current[I]==6) bJump=true;
            break;
        case Buoy:
            if(Hand.bStraight){
                for(int32 J=0;J<Total;++J) bFloat|=Guard(J) && (V[J]==Lowest || V[J]==Highest);
            }
            break;
        case Breath:
            if(!Guard(I) && V[I]<=2 && Counts[V[I]]>=3) BreathBonus=6-V[I];
            break;
        case Camera:
            bPhoto=!Rerolled && Hand.Sum<=5*Total/2 && (Bonus.Attack || Bonus.Block);
            break;
        case Key:
            if(Rerolled==(1<<I)) KeyPass=First[I];
            break;
        case Logbook:
            if((Pairs==2 || Hand.Most==4) && Counts[V[I]]==1) BookPass=V[I];
            break;
        case DoubleLane:
            if(!Out.DisabledMask && Total==5) LaneBonus=FMath::Max(LaneBonus,LaneBlock(V,I));
            break;
        case Wick:
            bWick|=V[I]<=2 && Counts[V[I]]>=2;
            break;
        case Lampshade:
            bShade=Shade>0;
            break;
        case Crest:
            bCrest|=V[I]==6 && Counts[6]>=2;
            break;
        case Tide:
            bTide|=V[I]<7 && Counts[7-V[I]]>0;
            break;
        case Shutter:
            bShutter=Rerolled>0 && FMath::IsPowerOfTwo(uint32(Rerolled)) &&
                LiveRow(Bag,Slots,First)!=LiveRow(Bag,Slots,Current);
            break;
        default: break;
        }
    }
    if(bJump) Note(Dive);
    if(bFloat){ Out.Block+=2; Note(Buoy); }
    if(BreathBonus){ Out.Attack+=BreathBonus; Note(Breath); }
    if(bPhoto){
        const int32 ExtraAttack=FMath::Min(12,Bonus.Attack);
        Out.Attack+=ExtraAttack;
        Out.Block+=FMath::Min(12-ExtraAttack,Bonus.Block);
        Note(Camera);
    }
    if(LaneBonus){ Out.Block+=LaneBonus; Note(DoubleLane); }
    // Multiple copies increase draw consistency. Each signature fires once per hand.
    if(bWick){ Out.Attack+=2+(Hero==0?Bonus.Block:0); Note(Wick); }
    if(bShade){ Out.Block+=1+(Hero==0?Shade:0); Note(Lampshade); }
    if(bCrest){ Out.Attack+=Hero==1?14:3; Note(Crest); }
    if(bTide){ ++Out.Block; if(Hero==1) Out.Attack+=14; Note(Tide); }
    if(Distinct.DarkroomActive) Note(Darkroom);
    if(bShutter){ Out.Attack+=12; if(Hero==2) Out.Block+=10; Note(Shutter); }
    // Two copies improve draw odds. Resolve the best qualifying copy once,
    // including when a lower-scoring copy comes first in the hand.
    int32 Best[FirstSignature-Flint]={};
    for(int32 I=0;I<Slots.Num();++I){
        const int32 K=Bag[Slots[I]].Kind;
        if(K<Flint || K>=FirstSignature || !V[I]) continue;
        const int32 Pip=V[I];
        int32& Magnitude=Best[K-Flint];
        switch(K){
        case Flint: if(!Guard(I) && Pip<=2) Magnitude=3; break;
        case Chalk: if(bEvenGuards) Magnitude=2; break;
        case Magnet:
            for(int32 J=0;J<Slots.Num();++J) if(Guard(I)!=Guard(J) && V[J]==Pip) Magnitude=1;
            break;
        case Copper:
            if(Out.IsolatedMask&(1<<I)) Magnitude=FMath::Max(V);
            break;
        case Salt: if(Pip%2==0 && !(Rerolled & (1<<I))) Magnitude=2; break;
        case Amethyst: if(Counts[1]+Counts[3]+Counts[5]==3) Magnitude=3; break;
        case Ruler: if(Pip>1 && Pip<FFloorDie::MaxFace && Counts[Pip-1] && Counts[Pip+1]) Magnitude=4; break;
        case Bell: if(Fresh(I)) Magnitude=6; break;
        case Echo:{
            const int32 Prev=PrevSlots.IndexOfByKey(Slots[I]);
            if(PrevValues.IsValidIndex(Prev) && PrevValues[Prev]==Pip) Magnitude=FMath::Max(Magnitude,Pip);
            break;
        }
        case Weight: if(Bag.Num()<=7) Magnitude=Counts[1]; break;
        case Etching:
            if(!PrevSlots.IsEmpty()){
                int32 Fresh=0;
                for(int32 J=0;J<Slots.Num();++J) if(V[J] && !PrevSlots.Contains(Slots[J])) ++Fresh;
                Magnitude=Fresh*8;
            }
            break;
        default:break;
        }
    }
    for(int32 K=Flint;K<FirstSignature;++K){
        const int32 N=Best[K-Flint];
        if(!N) continue;
        if(K==Weight){Out.Attack+=2*N;Out.Block+=N;}
        else if(K==Magnet || K==Bell){Out.Attack+=N;Out.Block+=N;}
        else if(K==Salt || K==Chalk) Out.Block+=N;
        else Out.Attack+=N;
        Note(K);
    }
    SignatureScore(Bag,Hero,Out,Note);
    DrawScore(Bag,Out,Note);
    if(Marks>0 && Gear.Contains(FFloorGear::Developer)){
        Out.SpentMarks=1;
        Out.Attack+=2;
        Out.ActiveGear.AddUnique(FFloorGear::Developer);
    }
    if(!Gear.IsEmpty()) {
        int32 Newcomers=0;
        for(int32 I=0;I<Total;++I) Newcomers+=Fresh(I);
        FFloorGear::FRound Round;
        Round.Drawn=Drawn;
        Round.bAllOut=Slots.Num()==Bag.Num();
        for(int32 I=0;I<Total;++I) Round.Edited+=Out.Values[I]!=Current[I];
        if(Rerolled && PriorRoll.Num()==Total){
            int32 Before=0, After=0;
            for(int32 I=0;I<Total;++I){Before+=PriorRoll[I]; After+=Current[I];}
            Round.bRaised=After>Before;
        }
        FFloorGear::Apply(Gear,Out,Bag.Num(),Rerolled,Newcomers,Kept,Round);
    }
    ScoreRelics(Bag,Hero,Steps,Out,Note);
    // The higher defensive baton wins, then a solo reroll, then a passive pass.
    if(BatonPass || KeyPass || BookPass)
        Out.Pass=BatonPass ? BatonPass : (KeyPass ? KeyPass : BookPass);
    return Out;
}

// Payoffs for laying out more of the bag. The draws themselves happen on the
// table, one die at a time, before the hand is scored.
void FFloorHand::DrawScore(const TArray<FFloorDie>& Bag,FFloorResult& Out,TFunctionRef<void(int32)> Note) const
{
    using namespace FloorDice;
    for(int32 I=0;I<Slots.Num();++I){
        if(Out.DisabledMask&(1<<I)) continue;
        const int32 Kind=Bag[Slots[I]].Kind;
        if(Out.TriggerKinds.Contains(Kind)) continue;
        if(Kind==Knocker && Drawn){Out.Attack+=3*Drawn; Note(Kind);}
        if(Kind==EmptyBag && Slots.Num()==Bag.Num()){Out.Block+=8; Note(Kind);}
    }
}

void FFloorHand::ScoreRelics(const TArray<FFloorDie>& Bag,int32 Hero,TConstArrayView<FFloorMod> Steps,
                             FFloorResult& Out,TFunctionRef<void(int32)> Note) const
{
    using namespace FloorDice;
    const auto& V=Out.Values;
    auto Live=[&](int32 I){return !(Out.DisabledMask & (1<<I));};
    auto Kind=[&](int32 I){return Bag[Slots[I]].Kind;};
    auto Guard=[&](int32 I){return (Out.GuardMask&(1<<I))!=0;};
    int32 Counts[FFloorDie::MaxFace+1]={}, Sum=0, Lowest=INDEX_NONE, LiveCount=0, FireAttack=0;
    bool HasThrone=false, HasPlate=false, HasBox=false, HasClip=false, HasMark=false;
    int32 SolderPartner=0, Cores=0;
    for(int32 I=0;I<Slots.Num();++I){
        if(!Live(I)){
            if(Kind(I)==Backdraft && V[I]==1 && !Bag[Slots[I]].bCursedLocked && Hero==0){
                ++Out.Energy;
                Note(Backdraft);
            }
            continue;
        }
        ++Counts[V[I]];
        ++LiveCount;
        Sum+=V[I];
        if(Lowest==INDEX_NONE || V[I]<V[Lowest]) Lowest=I;
        const int32 Id=Kind(I);
        if(Id==LoneLevel && (Out.IsolatedMask&(1<<I))){

            // A die with every face at the top neither grows nor lights up.
            for(const TCHAR Face:Bag[Slots[I]].Faces) if(Face-'0'<FFloorDie::MaxFace){Note(Id);break;}
        }
        if(FFloorDie::OwnerOf(Id)!=Hero) continue;
        if(Hero==0 && !Guard(I)) FireAttack+=V[I];
        switch(Id){
        case EmberCore: ++Cores; break;
        case Solder:
            for(int32 J=0;J<Slots.Num();++J) if(I!=J && Live(J) && FFloorDie::OwnerOf(Kind(J))==0)
                SolderPartner=FMath::Max(SolderPartner,V[I]+V[J]);
            break;
        case Throne: HasThrone=true; break;
        case Draught: HasMark=true; break;
        case Ballast:
            if(LastMask&(1<<I) && PriorRoll.IsValidIndex(I) && Current[I]==PriorRoll[I]) Note(Id);
            break;
        case ShadowBox: HasBox=true; break;
        case PrintClip: HasClip=true; break;
        case SeventhPlate: HasPlate|=(Out.IsolatedMask&(1<<I))!=0; break;
        default: break;
        }
    }
    if(Hero==0){
        if(Cores){
            Out.Block+=4*Cores;
            if(Out.Block>=4 && Noise>0) ++Out.Cleansed;
            Note(EmberCore);
        }
        if((Out.ComboRow==1 || Out.ComboRow==4) && Lowest!=INDEX_NONE){
            for(int32 I=0;I<Slots.Num();++I) if(Live(I) && Kind(I)==Solder){
                // Only replace the lowest pip's contribution. The physical
                // layout still determines the one and only combo this turn.
                const int32 TopUp=(Sum+LiveCount-1)/LiveCount-V[Lowest];
                if(!Guard(Lowest)) Out.Attack+=TopUp;
                else Out.Block+=TopUp;
                Note(Solder);
                break;
            }
        }
        if(SolderPartner){Out.Attack+=SolderPartner; Note(Solder);}
        for(const auto& Step:Steps) if(Step.Kind==Backdraft) Out.Attack+=(3*FireAttack+9)/10;
        if(HasThrone){
            if(HP<=45){++Out.Attack; ++Out.Block;}
            Out.Attack+=5*Out.Block/4;
            Out.Block=0;
            Note(Throne);
        }
    }else if(Hero==1){
        if(HasMark && !PrevValues.IsEmpty()){
            int32 Before=0;
            const int32 Dead=Unscored(Bag,PrevSlots,PrevValues);
            for(int32 I=0;I<PrevValues.Num();++I) if(!(Dead&(1<<I))) Before+=PrevValues[I];
            // Climbing dice can leave a mark far above any later throw.
            if(Before>Sum){Out.Attack+=FMath::Min(18,3*(Before-Sum)); Note(Draught);}
        }
    }else if(Hero==2){
        if(HasBox){
            for(int32 Face=FFloorDie::MaxFace;Face>=1;--Face) if(Counts[Face]>=2){
                Out.Shadow=Face*Counts[Face];
                Out.Attack+=Out.Shadow;
                Note(ShadowBox);
                break;
            }
        }
        for(const auto& Step:Steps) if(Step.Kind==Cutter){
            const int32 SpecialSlot=Step.SpecialSlot;
            Out.Attack+=Out.Shadow?12:6;
            Out.Shadow=0;
            const int32 Converted=Out.Attack/2;
            Out.Pierce+=Converted;
            Out.Attack-=Converted;
        }
        if(HasClip){
            if(Out.ComboRow>=0 && LiveRow(Bag,PrevSlots,PrevValues)==Out.ComboRow){
                const auto PriorBonus=RowReward(Hero,Out.ComboRow,Out.bScatter);
                Out.Attack+=PriorBonus.Attack;
                Out.Block+=PriorBonus.Block;
                Note(PrintClip);
            }
            if(Noise>0){++Out.Cleansed; Out.Attack+=2; Note(PrintClip);}
        }
        if(HasPlate && !bPlateSpent){
            Out.Attack*=2;
            Out.Pierce*=2;
            Note(SeventhPlate);
        }
    }
}

void FFloorHand::Commit(const TArray<FFloorDie>& Bag, int32 ModIndex, int32 Hero,TConstArrayView<int32> Gear)
{
    Commit(FFloorChain{{},Preview(Bag,ModIndex,Hero,Gear)});
}

void FFloorHand::Commit(const FFloorChain& Chain)
{
    if(bCommitted || Current.IsEmpty() || Current.Num()!=Slots.Num() || Chain.Final.Values.Num()!=Slots.Num()) return;
    Settled=Chain.Final;
    bEvenUsed|=Settled.TriggerKinds.Contains(FloorDice::Even);
    bCommitted=true;
}
}
