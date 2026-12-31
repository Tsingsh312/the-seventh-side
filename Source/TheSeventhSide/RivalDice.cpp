#include "RivalDice.h"

namespace DiceTable
{
FRivalDie FRivalDie::Get(int32 Rival,int32 Layer,int32 Stage,int32 Slot)
{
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
    static constexpr FPair Bosses[Rivals-4]={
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
    check(Rival>=0 && Rival<Rivals);
    const int32 Zone=3*(FMath::Clamp(Layer,1,3)-1)+FMath::Clamp(Stage,0,2);
    const FPair& Pair=Rival>=4?Bosses[Rival-4]:Stage<0?Opening:Regular[Rival][Zone];
    const bool Guard=Slot>=Pair.Attacks;
    return {FString(Guard?Pair.Block:Pair.Strike),Guard,LookOf(Rival,Guard)};
}
}
