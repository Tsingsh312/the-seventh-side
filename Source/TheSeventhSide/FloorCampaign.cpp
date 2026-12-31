#include "FloorRoute.h"
#include "RivalDice.h"
#include "FloorGear.h"

namespace DiceTable
{
namespace Campaign
{
    struct FBoss
    {
        const TCHAR* Name;
        const TCHAR* Witness;
    };
    static constexpr FBoss Bosses[]={
        {TEXT("鸣钟人"),TEXT("钟锤绑了布条，敲起来闷。")},
        {TEXT("逐日兽"),TEXT("牙缝里卡着半块焦壳。")},
        {TEXT("天秤双生"),TEXT("秤杆锈死在一边，两边各自往盘子里塞石头。")},
        {TEXT("收税官"),TEXT("算盘少一档珠子，拿纽扣顶着。")},
        {TEXT("抄命人"),TEXT("手边压着复写纸，背面全是黑印。")},
        {TEXT("借时者"),TEXT("桌角摆着三只漏斗，沙子粗细不一。")},
        {TEXT("无字神"),TEXT("橡皮屑扫进抽屉，桌面光得反光。")},
        {TEXT("倒悬天"),TEXT("骰子从地板缝撬出来，底面粘着灰。")},
        {TEXT("空席之王"),TEXT("你扔掉的废骰子滚到哪儿，它影子就挪到哪儿。")},
    };
}

void FFloorRoute::Start(int32 Seed,int32 ChosenHero,int32 Level,int32 StartLayer,bool Legacy,bool FewShops,bool OldCast,bool OldRoads)
{
    *this=FFloorRoute{};
    RunSeed=Seed;
    Hero=FMath::Clamp(ChosenHero,0,FFloorHeroes::HeroCount-1);
    Difficulty=FMath::Clamp(Level,0,3);
    Layer=FMath::Clamp(StartLayer,1,3);
    bLegacyMap=Legacy;
    bFewShops=FewShops;
    bOldCast=OldCast;
    bOldRoads=OldRoads || Legacy || FewShops || OldCast;
    Loot.Initialize(Seed ^ 0x536fbd19);
    GearRoll.Initialize(Seed ^ 0x285d4c16);
    Random.Initialize(Seed);
    Copies.Init(0,FFloorDie::Count);
    // Two attack, two defense. Everything after this is a choice of the player.
    for(int32 I=0;I<4;++I) GainDie(FFloorDie(FFloorDie::FirstStarter+2*Hero+I/2));
    if(Difficulty>=1){
        // The curse is one more die to carry. The opening four stay whole.
        GainDie(FFloorDie(FFloorDie::FirstStarter+2*Hero+1));
        Bag.Last().bCursedLocked=true;
    }
    BeginLayer();
}

void FFloorRoute::BeginLayer(bool Preview)
{
    // This hash only partitions seeds. No reward, combat or map draw advances a boss pool.
    uint32 Salt=uint32(RunSeed)+0x9e3779b9u*uint32(Layer);
    Salt=(Salt^(Salt>>16))*0x7feb352du;
    Salt=(Salt^(Salt>>15))*0x846ca68bu;
    BossId=3*(Layer-1)+int32((Salt^(Salt>>16))%3u);
    PriorFights=Fights;
    Defeated=EventCount=Removed=WorkLeft=HoldMask=0;
    bEventGear=false;
    ShopDice.Reset();
    ShopSold=0;
    ShopGear=INDEX_NONE;
    bShopRolled=false;
    TrialDice.Reset();
    MakeMap(int32(uint32(RunSeed)^0x32a4b967u^(uint32(Layer-1)*0x9e3779b9u)));
    bRoomPaid=false;
    RoomChoices.Reset();
    RoomOptions.Reset();
    if(!Preview){Enter(Entrance);return;}
    Current=Entrance;
    Trail.Add(Current);
    Nodes=1;
    Stage=Map[Current].Zone;
    bCombat=false;
    Menu(LayerName(),TEXT("选择入口开始战斗"));
    Destinations={Entrance};
    Add(RoomLabel(Entrance),EAction::Next,Entrance);
}

const TCHAR* FFloorRoute::LayerName() const
{
    static const TCHAR* const Names[]={TEXT("第一层 · 挽留"),TEXT("第二层 · 交易"),TEXT("第三层 · 改写")};
    return Names[Layer-1];
}

const TCHAR* FFloorRoute::BossName() const {return Campaign::Bosses[BossId].Name;}

const TCHAR* FFloorRoute::Flavor() const
{
    if(!Map.IsValidIndex(Current) || IsMap() || bCombat) return TEXT("");
    switch(Map[Current].Type){
    case ERoom::Recycle:return TEXT("盖板合上后，底舱响了两下。");
    case ERoom::Locker:return TEXT("第一格锁簧断了，后面几格要拿血对账。");
    case ERoom::Workshop:return TEXT("锉痕很浅，指甲刮得动。");
    case ERoom::Artisan:return TEXT("锉刀握把上缠着两层旧布。");
    case ERoom::Copier:return TEXT("玻璃擦得太亮，摸过去少了一块。");
    case ERoom::Rest:return TEXT("门栓插不严，得用木楔顶着。");
    case ERoom::Clock:return TEXT("发条盒焊死了，表蒙底下压着张车票。");
    case ERoom::Diving:return TEXT("少两根横木，鞋底容易打滑。");
    case ERoom::Boss:return Campaign::Bosses[BossId].Witness;
    default:return TEXT("");
    }
}

static FRivalDie RivalAt(const FFloorRoute& Route,int32 Slot)
{
    const bool Opening=Route.Layer==1 && Route.Fights==1 && Route.Enemy==0;
    return FRivalDie::Get(Route.Rival(),Route.Layer,Opening?-1:Route.Stage,Slot,Route.Turn,Route.bOldCast,Route.bOldRoads);
}

int32 FFloorRoute::EnemyDice() const {return FRivalDie::CountFor(Rival(),Layer,bOldCast,bOldRoads);}
bool FFloorRoute::EnemyGuard(int32 Slot) const {return RivalAt(*this,Slot).bGuard;}
int32 FFloorRoute::EnemyLook(int32 Slot) const {return RivalAt(*this,Slot).Look;}

int32 FFloorRoute::VictoryGold() const
{
    static constexpr int32 Payout[3][3]={{18,35,60},{26,48,85},{36,65,120}};
    return Payout[Layer-1][Enemy==4?2:IsElite(Enemy)?1:0]+(Gear.Contains(FFloorGear::Ticket)?6:0);
}

FString FFloorRoute::EnemyFaces(int32 Slot) const {return RivalAt(*this,Slot).Faces;}

int32 FFloorRoute::CopyLimit(int32 Kind)
{
    switch(Kind){
    case 14: case 79: case 97: case 100: case 101: case 105: case 113:return 1;
    case 20: case 35: case 70: case 102:return 2;
    default:return MAX_int32;
    }
}

int32 FFloorRoute::WeightPercent(int32 Kind)
{
    switch(Kind){
    case 100:return 75;
    case 101:return 65;
    case 93: case 97: case 110: case 113:return 130;
    case 14: case 79: case 105:return 70;
    case 102: case 70:return 95;
    case 20: case 35:return 110;
    case 49: case 65: case 82:return 120;
    case 22: case 64: case 84:return 115;
    default:return 100;
    }
}

int32 FFloorRoute::Awaiting() const
{
    int32 Count=0;
    for(int32 K=1;K<FFloorDie::Count;++K) if(AcceptsKind(K) && FFloorDie::Active(K)){
        const int32 Need=FFloorDie::StageOf(K);
        Count+=Need<=Layer && Need>(FFloorDie::OwnerOf(K)<0?Shared:Opened);
    }
    return Count;
}

bool FFloorRoute::CanAcquire(int32 Kind) const
{
    return AcceptsKind(Kind) && FFloorDie::Active(Kind) && Copies.IsValidIndex(Kind) &&
        Copies[Kind]<CopyLimit(Kind) &&
        FFloorDie::StageOf(Kind)<=(FFloorDie::OwnerOf(Kind)<0?Shared:Opened);
}

void FFloorRoute::GainDie(const FFloorDie& Die)
{
    const FFloorDie Copy=Die;
    Bag.Add(Copy);
    ++Copies[Copy.Kind];
}

void FFloorRoute::RecordCraft()
{
    for(int32 Id:Gear) if(Id==14) ++Marks;
}

int32 FFloorRoute::RemovalPrice() const
{
    return PaidRemovals==0?40:PaidRemovals==1?70:105;
}

int32 FFloorRoute::ShopPrice(int32 Slot) const
{
    if(Slot==3) return 90+4*(ShopGear%16);
    if(!ShopDice.IsValidIndex(Slot)) return 0;
    const int32 Kind=ShopDice[Slot];
    const int32 Tier=FFloorDie::TierOf(Kind);
    const int32 PriorCopies=Copies[Kind]-int32((ShopSold&(1<<Slot))!=0);
    if(Tier>=2 || (CopyLimit(Kind)==2 && PriorCopies>0))
        return Tier==3?110:75+5*(Kind%6);
    return 35+5*(Kind%3+2*Tier);
}

int32 FFloorRoute::OptionPrice(int32 Index) const
{
    if(!Choices.IsValidIndex(Index)) return 0;
    const auto& Choice=Choices[Index];
    switch(Choice.Action){
    case EAction::BuyDie:return ShopPrice(Choice.A);
    case EAction::BuyGear:return ShopPrice(3);
    case EAction::PayRemove:return RemovalPrice();
    case EAction::RerollShop:return RefreshPrice();
    default:return 0;
    }
}

int32 FFloorRoute::OptionGear(int32 Index) const
{
    if(!Choices.IsValidIndex(Index)) return INDEX_NONE;
    const auto& Choice=Choices[Index];
    return Choice.Action==EAction::BuyGear?ShopGear:Choice.Action==EAction::Advance && Choice.A==1?Choice.B:INDEX_NONE;
}

FString FFloorRoute::OptionInfo(int32 Index) const
{
    if(!Choices.IsValidIndex(Index)) return {};
    const auto& Choice=Choices[Index];
    if(Choice.Action==EAction::BuyDie && ShopDice.IsValidIndex(Choice.A)) return FFloorDie(ShopDice[Choice.A]).Info();
    if(Choice.Action==EAction::BuyGear) return FFloorGear::Info(ShopGear);
    if(Choice.Action==EAction::Advance && Choice.A==1) return FFloorGear::Info(Choice.B);
    return {};
}

void FFloorRoute::Shop()
{
    Menu(TEXT("商店"),TEXT("可多次购买，每件限购一次。"));
    for(int32 I=0;I<ShopDice.Num();++I){
        if(!(ShopSold&(1<<I)) && CanAcquire(ShopDice[I]))
            Add(FFloorDie(ShopDice[I]).Label(),EAction::BuyDie,I);
    }
    if(!(ShopSold&8) && !Gear.Contains(ShopGear)) Add(FString(TEXT("装备    "))+FFloorGear::Name(ShopGear),EAction::BuyGear);
    if(Bag.Num()>MinBag) Add(TEXT("移除 1 颗骰子"),EAction::PayRemove);
    if(!bShopRolled) Add(TEXT("更换全部商品"),EAction::RerollShop);
    Add(TEXT("离开"),EAction::Skip);
}

}
