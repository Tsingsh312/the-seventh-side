#pragma once
#include "DiceRound.h"

namespace DiceTable
{
    // Player rules only. Enemies and the free-roll table still use FHand's own score.
    struct FFloorHeroes
    {
        static constexpr int32 HeroCount=3, ComboCount=12;
        static const TCHAR* Name(int32 Hero){
            return Hero==2?TEXT("留影巫"):Hero==1?TEXT("渡鸦船长"):TEXT("殉火祭司");
        }
        static const TCHAR* Story(int32 Hero){
            static const TCHAR* const Lines[]={
                TEXT("提灯油槽漏过，焊补的锡块歪了一道。\n女儿那句问话他没接住，只记得那天风很大，火苗往回倒灌。"),
                TEXT("船舱墙上钉着三封回信，笔迹越往后越嫩。\n她每次靠岸先查吃水线，再翻舱底那袋没拆封的旧衣裳。"),
                TEXT("暗房夹子锈了，第七张片子挂在角落晾干。\n背面铅笔字很轻，像是怕吵醒谁。")
            };
            static_assert(UE_ARRAY_COUNT(Lines)==HeroCount);
            return Lines[Hero];
        }
        static int32 Combo(const FHand& Hand)
        {
            switch(Hand.Most){
            case 5:return 7;
            case 4:return 6;
            case 3:return Hand.Second==2?5:3;
            case 2:return Hand.Second==2?2:1;
            default:return Hand.bStraight?4:0;
            }
        }
        static int32 Combo(TConstArrayView<int32> Values)
        {
            return Values.Num()==5?Combo(FHand(Values)):INDEX_NONE;
        }

        struct FReward {const TCHAR* Name; int32 Attack, Block;};
        static FReward Reward(int32 Hero,int32 Row)
        {
            static constexpr FReward Table[]={
                {TEXT("散点"),0,0}, {TEXT("对子"),0,2}, {TEXT("两对"),0,6}, {TEXT("三条"),12,0},
                {TEXT("顺子"),20,0}, {TEXT("葫芦"),12,6}, {TEXT("四条"),36,0}, {TEXT("五条"),60,10},
                // Six dice open four more. New rows go last, saves and tables refer to the index.
                {TEXT("三对"),6,10}, {TEXT("双三条"),30,10}, {TEXT("六连"),50,10}, {TEXT("六条"),100,20}
            };
            static_assert(UE_ARRAY_COUNT(Table)==ComboCount);
            if(Row<0 || Row>=ComboCount) return {TEXT(""),0,0};
            if(Hero==1 && Row==1) return {Table[Row].Name,4,0};
            if(Hero==2 && Row==0) return {Table[Row].Name,8,0};
            if(Hero==2 && Row==2) return {Table[Row].Name,0,5};
            return Table[Row];
        }
        // Reference tables list rows from weak to strong. Index is not strength.
        static constexpr int32 Ranking[ComboCount]={0,1,2,8,3,4,5,6,9,10,7,11};
        // Fewest dice that can show the row. A small bag hides the others.
        static int32 Needs(int32 Row){
            static constexpr int32 Dice[ComboCount]={2,2,4,3,5,5,4,5,6,6,6,6};
            return Row>=0 && Row<ComboCount?Dice[Row]:MAX_int32;
        }
        static TConstArrayView<int32> Example(int32 Row){
            static constexpr int32 Shown[ComboCount][6]={
                {1,2,3,5,6,6},{2,2,1,3,4,6},{2,2,5,5,1,3},{3,3,3,1,4,6},{1,2,3,4,5,5},{2,2,2,5,5,6},
                {4,4,4,4,1,6},{6,6,6,6,6,2},{1,1,3,3,6,6},{2,2,2,6,6,6},{1,2,3,4,5,6},{6,6,6,6,6,6}};
            return MakeArrayView(Shown[Row],6);
        }
        static const TCHAR* Label(int32 Row){return Reward(0,Row).Name;}
        static int32 Attack(int32 Hero,int32 Row){return Reward(Hero,Row).Attack;}
        static int32 Block(int32 Hero,int32 Row){return Reward(Hero,Row).Block;}
    };
}
