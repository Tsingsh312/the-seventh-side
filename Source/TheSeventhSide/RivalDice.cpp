#include "RivalDice.h"

namespace DiceTable
{
namespace
{
// What changes from round to round. Only attack dice move, and the dice on the
// table always show the numbers they are about to be thrown with.
enum class EBeat:uint8
{
    Steady,
    Toll,  // Every third round the attack dice wear the loud print.
    Rise,  // One higher each round, up to nine.
    Swing  // The loud print on odd rounds, the quiet one on even rounds.
};

// Opponents with a single print per role. Life of zero means the layer's own.
struct FKit
{
    int32 Attacks, Count, Life;
    const TCHAR *Strike, *Block;
    EBeat Beat=EBeat::Steady;
    const TCHAR* Loud=nullptr;
};

constexpr FKit Bosses[]={
    {3,5, 78,TEXT("333445"),TEXT("223344"),EBeat::Toll,TEXT("667777")}, // 鸣钟人
    {2,3, 92,TEXT("111999"),TEXT("111666")}, // 逐日兽
    {3,6, 60,TEXT("444455"),TEXT("444455")}, // 天秤双生
    {5,8,142,TEXT("556677"),TEXT("888888")}, // 收税官
    {4,7,142,TEXT("777888"),TEXT("888888")}, // 抄命人
    {4,7,134,TEXT("345678"),TEXT("888888"),EBeat::Rise}, // 借时者
    {4,9,92,TEXT("888888"),TEXT("888888")}, // 无字神
    {4,9,92,TEXT("444555"),TEXT("777999"),EBeat::Swing,TEXT("999999")}, // 倒悬天
    {5,9,96,TEXT("123899"),TEXT("567899")} // 空席之王
};
static_assert(UE_ARRAY_COUNT(Bosses)==FRivalDie::FirstLate-FRivalDie::FirstBoss);

// Two ordinary opponents belong to each layer, one row per map zone.
constexpr FKit Late[][3]={
    {{4,5,0,TEXT("112223"),TEXT("112222")},{4,5,0,TEXT("122233"),TEXT("122333")},{4,5,0,TEXT("222334"),TEXT("222333")}}, // 扫灰人
    {{2,5,0,TEXT("223344"),TEXT("112233")},{2,5,0,TEXT("333445"),TEXT("122334")},{2,5,0,TEXT("344455"),TEXT("223344")}}, // 补网人
    {{3,7,0,TEXT("556677"),TEXT("334444")},{3,7,0,TEXT("667777"),TEXT("444455")},{3,7,0,TEXT("777888"),TEXT("555566")}}, // 当铺伙计
    {{4,7,0,TEXT("444445"),TEXT("555556")},{4,7,0,TEXT("555555"),TEXT("666666")},{4,7,0,TEXT("555666"),TEXT("777777")}}, // 验票员
    {{6,9,0,TEXT("444455"),TEXT("667777")},{6,9,0,TEXT("444556"),TEXT("777788")},{6,9,0,TEXT("445566"),TEXT("888888")}}, // 校对员
    {{3,9,0,TEXT("778888"),TEXT("445566")},{3,9,0,TEXT("888899"),TEXT("455566")},{3,9,0,TEXT("999999"),TEXT("555666")}}  // 糊墙匠
};
constexpr FKit Elites[]={
    {2,5, 58,TEXT("455666"),TEXT("223344")}, // 拴船人
    {6,9, 90,TEXT("223345"),TEXT("777777")}, // 押运队
    {3,8, 72,TEXT("888899"),TEXT("566677")}  // 剪影师
};
constexpr int32 FirstElite=FRivalDie::FirstLate+UE_ARRAY_COUNT(Late);
static_assert(FirstElite+UE_ARRAY_COUNT(Elites)==FRivalDie::Rivals);

// The first two layers as they stand now. A bag picked at random should run
// dry on them. The rows above serve runs saved before that.
constexpr FKit FirmBosses[]={
    {3,5,164,TEXT("777888"),TEXT("888888"),EBeat::Toll,TEXT("999999")}, // 鸣钟人
    {3,5,176,TEXT("777888"),TEXT("666777")}, // 逐日兽
    {4,6,130,TEXT("777788"),TEXT("667777")}, // 天秤双生
    {5,8,122,TEXT("556666"),TEXT("667777")}, // 收税官
    {4,7,126,TEXT("777788"),TEXT("888888")}, // 抄命人
    {4,7,136,TEXT("445678"),TEXT("888888"),EBeat::Rise} // 借时者
};
constexpr FKit FirmLate[][3]={
    {{4,5,0,TEXT("233333"),TEXT("112222")},{4,5,0,TEXT("334444"),TEXT("122333")},{4,5,0,TEXT("444555"),TEXT("222333")}}, // 扫灰人
    {{2,5,0,TEXT("555566"),TEXT("112233")},{2,5,0,TEXT("777777"),TEXT("122334")},{2,5,0,TEXT("888888"),TEXT("223344")}}  // 补网人
};
constexpr FKit FirmElite={2,5,86,TEXT("777888"),TEXT("223344")}; // 拴船人

const FKit* FirmKit(int32 Rival,int32 Stage)
{
    if(Rival==FirstElite) return &FirmElite;
    if(Rival>=FRivalDie::FirstLate && Rival<FRivalDie::FirstLate+int32(UE_ARRAY_COUNT(FirmLate)))
        return &FirmLate[Rival-FRivalDie::FirstLate][FMath::Clamp(Stage,0,2)];
    return Rival>=FRivalDie::FirstBoss && Rival<FRivalDie::FirstBoss+int32(UE_ARRAY_COUNT(FirmBosses))?
        &FirmBosses[Rival-FRivalDie::FirstBoss]:nullptr;
}

const FKit* KitOf(int32 Rival,int32 Stage,bool bOld,bool bMild)
{
    if(!bOld && !bMild) if(const FKit* Kit=FirmKit(Rival,Stage)) return Kit;
    if(Rival>=FirstElite) return &Elites[Rival-FirstElite];
    if(Rival>=FRivalDie::FirstLate) return &Late[Rival-FRivalDie::FirstLate][FMath::Clamp(Stage,0,2)];
    return Rival>=FRivalDie::FirstBoss && !bOld?&Bosses[Rival-FRivalDie::FirstBoss]:nullptr;
}

FString StrikeAt(const FKit& Kit,int32 Round)
{
    Round=FMath::Max(1,Round);
    if((Kit.Beat==EBeat::Toll && Round%3==0) || (Kit.Beat==EBeat::Swing && Round%2)) return Kit.Loud;
    FString Out=Kit.Strike;
    if(Kit.Beat==EBeat::Rise) for(TCHAR& Pip:Out) Pip=TCHAR('0'+FMath::Min(Pip-'0'+Round-1,FRivalDie::Most));
    return Out;
}
}

int32 FRivalDie::CountFor(int32 Rival,int32 Layer,bool bOld,bool bMild)
{
    const FKit* Kit=KitOf(Rival,0,bOld,bMild);
    return Kit?Kit->Count:3+2*FMath::Clamp(Layer,1,3);
}

int32 FRivalDie::LifeOf(int32 Rival,bool bMild)
{
    const FKit* Kit=KitOf(Rival,0,false,bMild);
    return Kit?Kit->Life:0;
}

const TCHAR* FRivalDie::Habit(int32 Rival)
{
    const FKit* Kit=KitOf(Rival,0,false,true);
    switch(Kit?Kit->Beat:EBeat::Steady){
    case EBeat::Toll: return TEXT("每逢第三轮，攻击点数大涨");
    case EBeat::Rise: return TEXT("攻击点数每轮 +1");
    case EBeat::Swing: return TEXT("攻击点数单数轮高，双数轮低");
    default: return TEXT("");
    }
}

FRivalDie FRivalDie::Get(int32 Rival,int32 Layer,int32 Stage,int32 Slot,int32 Round,bool bOld,bool bMild)
{
    check(Rival>=0 && Rival<Rivals);
    if(const FKit* Kit=KitOf(Rival,Stage,bOld,bMild)){
        const bool Guard=Slot>=Kit->Attacks;
        return {Guard?FString(Kit->Block):StrikeAt(*Kit,Round),Guard,LookOf(Rival,Guard)};
    }
    struct FPair { int32 Attacks; const TCHAR* Strike; const TCHAR* Block; };
    // Rows follow the route's rival IDs. Columns advance through the three
    // zones of each layer. Balance includes one reroll below the die's mean.
    // From the second layer on the guard dice are the test: a bag of unrelated
    // dice barely gets through them, a finished build hits well past.
    static constexpr FPair Opening={3,TEXT("112233"),TEXT("111122")};
    static constexpr FPair Regular[4][9]={
        { // 值夜人
            {3,TEXT("222334"),TEXT("112222")},{3,TEXT("223344"),TEXT("122233")},{3,TEXT("333445"),TEXT("222334")},
            {4,TEXT("344455"),TEXT("455566")},{4,TEXT("444556"),TEXT("555667")},{4,TEXT("455566"),TEXT("777888")},
            {5,TEXT("445566"),TEXT("667777")},{5,TEXT("455667"),TEXT("677788")},{5,TEXT("556677"),TEXT("778888")}
        },
        { // 潜星者
            {3,TEXT("111444"),TEXT("111133")},{3,TEXT("111445"),TEXT("111333")},{3,TEXT("111555"),TEXT("111334")},
            {4,TEXT("111777"),TEXT("222777")},{4,TEXT("222777"),TEXT("333777")},{4,TEXT("222888"),TEXT("555999")},
            {5,TEXT("222777"),TEXT("333999")},{5,TEXT("222888"),TEXT("444999")},{5,TEXT("222999"),TEXT("555999")}
        },
        { // 司历官
            {3,TEXT("122334"),TEXT("111223")},{3,TEXT("223344"),TEXT("112233")},{3,TEXT("233445"),TEXT("122334")},
            {4,TEXT("234567"),TEXT("445566")},{4,TEXT("334567"),TEXT("455667")},{4,TEXT("345678"),TEXT("677889")},
            {5,TEXT("345678"),TEXT("567788")},{5,TEXT("345678"),TEXT("667788")},{5,TEXT("456789"),TEXT("678899")}
        },
        { // 暮光双子
            {3,TEXT("222446"),TEXT("111333")},{3,TEXT("224446"),TEXT("113333")},{3,TEXT("224466"),TEXT("113335")},
            {4,TEXT("444666"),TEXT("577777")},{4,TEXT("446666"),TEXT("777777")},{4,TEXT("466668"),TEXT("777779")},
            {4,TEXT("668888"),TEXT("577779")},{4,TEXT("888888"),TEXT("777777")},{4,TEXT("888888"),TEXT("777779")}
        }
    };
    // First layer only, for the four opponents that walk every layer.
    static constexpr FPair Firm[4][3]={
        {{3,TEXT("333444"),TEXT("112222")},{3,TEXT("566666"),TEXT("122233")},{3,TEXT("777777"),TEXT("222334")}},
        {{3,TEXT("111666"),TEXT("111133")},{3,TEXT("555777"),TEXT("111333")},{3,TEXT("666777"),TEXT("111334")}},
        {{3,TEXT("233445"),TEXT("111223")},{3,TEXT("556677"),TEXT("112233")},{3,TEXT("667778"),TEXT("122334")}},
        {{3,TEXT("334466"),TEXT("111333")},{3,TEXT("556677"),TEXT("113333")},{3,TEXT("777777"),TEXT("113335")}}
    };
    static constexpr FPair OldBosses[FirstLate-FirstBoss]={
        {3,TEXT("344556"),TEXT("223344")}, // 鸣钟人
        {3,TEXT("111666"),TEXT("111455")}, // 逐日兽
        {3,TEXT("244466"),TEXT("113355")}, // 天秤双生
        {4,TEXT("556677"),TEXT("999999")}, // 收税官
        {4,TEXT("557799"),TEXT("999999")}, // 抄命人
        {4,TEXT("456789"),TEXT("889999")}, // 借时者
        {4,TEXT("777788"),TEXT("888888")}, // 无字神
        {4,TEXT("333999"),TEXT("777999")}, // 倒悬天
        {4,TEXT("567899"),TEXT("567899")} // 空席之王
    };
    const int32 Zone=3*(FMath::Clamp(Layer,1,3)-1)+FMath::Clamp(Stage,0,2);
    const FPair& Pair=Rival>=FirstBoss?OldBosses[Rival-FirstBoss]:Stage<0?Opening:
        Zone<3 && !bOld && !bMild?Firm[Rival][Zone]:Regular[Rival][Zone];
    const bool Guard=Slot>=Pair.Attacks;
    return {FString(Guard?Pair.Block:Pair.Strike),Guard,LookOf(Rival,Guard)};
}
}
