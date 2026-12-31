#pragma once
#include "CoreMinimal.h"

namespace DiceTable
{
    struct FHand
    {
        int32 Sum=0, Most=0, Second=0;
        bool bStraight=false;

        explicit FHand(TConstArrayView<int32> Values)
        {
            // Any number of dice. Engraved faces may climb past six.
            constexpr int32 Highest=60;
            int32 Counts[Highest]={}, Low=Highest, High=0;
            for(int32 N:Values){
                check(N>=1 && N<=Highest);
                Sum+=N;
                ++Counts[N-1];
                Low=FMath::Min(Low,N);
                High=FMath::Max(High,N);
            }
            for(int32 Count:Counts){
                if(Count>Most){Second=Most; Most=Count;}
                else if(Count>Second) Second=Count;
            }
            bStraight=Values.Num()==5 && Most==1 && High-Low==4;
        }
        int32 Bonus() const
        {
            switch(Most){
            case 5: return 30;
            case 4: return 24;
            case 3: return Second==2?16:12;
            case 2: return Second==2?8:2;
            default:return bStraight?20:0;
            }
        }
        int32 Damage() const {return Sum+Bonus();}
        const TCHAR* Name() const
        {
            switch(Most){
            case 5:return TEXT("五条");
            case 4:return TEXT("四条");
            case 3:return Second==2?TEXT("葫芦"):TEXT("三条");
            case 2:return Second==2?TEXT("两对"):TEXT("对子");
            default:return bStraight?TEXT("顺子"):TEXT("散点");
            }
        }
    };

    enum class EOutcome : uint8 { Playing, Passed, Missed };
    struct FTrial
    {
        // Stage zero is the original unlimited practice table.
        int32 Stage=0, Rolls=0;
        EOutcome Outcome=EOutcome::Playing;
        static constexpr int32 Limit=3, Last=3;

        const TCHAR* Goal() const
        {
            switch(Stage){
            case 1:return TEXT("至少三颗同点");
            case 2:return TEXT("合计达到 22 点");
            case 3:return TEXT("葫芦、四条或五条");
            default:return TEXT("自由试掷");
            }
        }
        void Reset(int32 NewStage)
        {
            Stage=NewStage;
            Rolls=0;
            Outcome=EOutcome::Playing;
        }
        void Continue()
        {
            if(Outcome==EOutcome::Passed) Reset(Stage==Last?1:Stage+1);
            else if(Outcome==EOutcome::Missed) Reset(Stage);
        }
        void Settle(const FHand& Hand)
        {
            if(!Stage || Outcome!=EOutcome::Playing) return;
            ++Rolls;
            const bool Won=Stage==1?Hand.Most>=3:Stage==2?Hand.Sum>=22:
                Hand.Most>=4 || (Hand.Most==3 && Hand.Second==2);
            if(Won) Outcome=EOutcome::Passed;
            else if(Rolls>=Limit) Outcome=EOutcome::Missed;
        }
    };

    struct FLayout
    {
        float X,Y,S,Foot,Top;
        FLayout(float W,float H):X(W*.5f),Y(H*.5f),S(FMath::Min(W/1200.f,H/900.f)),Foot(H-34*S),Top(33*S){}
        float CastX() const {return X+384*S;}
        float RollX() const {return X+217*S;}
        bool Contains(FVector2D P,float CX,float CY,float Width,float Height) const
        {
            return FMath::Abs(P.X-CX)<=Width*.5*S && FMath::Abs(P.Y-CY)<=Height*.5*S;
        }
    };
}
