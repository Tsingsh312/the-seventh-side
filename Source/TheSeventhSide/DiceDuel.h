#pragma once
#include "DiceRound.h"

namespace DiceTable
{
    enum class EStep : uint8 { Opening, Npc, Decide, Player, Reveal, Score, End };

    // Used by the automatic test player. Evaluate exactly one fair-die reroll, using only this hand. All 32 subsets
    // share a denominator of 6^5. The all-held subset means stand.
    inline int32 BestKeepMask(TConstArrayView<int32> Values)
    {
        check(Values.Num()==5);
        int32 Faces[5];
        for(int32 I=0;I<5;++I) Faces[I]=Values[I];
        auto Evaluate=[&](auto&& Self,int32 I,int32 Mask)->int32 {
            if(I==5) return FHand(Faces).Damage();
            if(Mask & (1<<I)){
                Faces[I]=Values[I];
                return 6*Self(Self,I+1,Mask);
            }
            int32 Total=0;
            for(int32 N=1;N<=6;++N){
                Faces[I]=N;
                Total+=Self(Self,I+1,Mask);
            }
            return Total;
        };
        int32 Best=-1, Pick=31;
        for(int32 Mask=31;Mask>=0;--Mask){
            int32 Score=Evaluate(Evaluate,0,Mask);
            if(Score>Best){Best=Score;Pick=Mask;}
        }
        return Pick;
    }

    // The first opponent has a readable habit: keep sets and high dice.
    // It commits before the player rolls and never inspects the player's hand.
    inline int32 NightWatchKeep(TConstArrayView<int32> Values)
    {
        const FHand Hand(Values);
        if(Hand.bStraight || Hand.Most>=4 || (Hand.Most==3 && Hand.Second==2)) return 31;
        int Counts[7]={}, Mask=0;
        for(int N:Values) ++Counts[N];
        for(int i=0;i<5;i++)
            if(Values[i]>=5 || Counts[Values[i]]>1) Mask|=1<<i;
        return Mask;
    }

    struct FDuel
    {
        static constexpr int32 Life=90, MaxRolls=2;
        EStep Step=EStep::Opening;
        int32 Round=1, Rolls=0, PlayerTotal=0, NpcTotal=0;
        TArray<int32> PlayerHand, NpcHand;
        int32 PlayerHp() const {return FMath::Max(0,Life-NpcTotal);}
        int32 NpcHp() const {return FMath::Max(0,Life-PlayerTotal);}
        bool Over() const {return PlayerHp()==0 || NpcHp()==0;}
        bool CanThrow() const {return (Step==EStep::Player || Step==EStep::Npc) && Rolls<MaxRolls;}
        bool NpcSide() const {return Step==EStep::Npc || Step==EStep::Decide;}
        void StartNpc(){
            if(Step==EStep::Opening || Step==EStep::Decide) Step=EStep::Npc;
        }
        bool LockNpc(const TArray<int32>& Values){
            const int32 Count=Values.Num();
            if(Step!=EStep::Npc || Rolls<1 || (Count!=5 && Count!=7 && Count!=9) || Values.Contains(0)) return false;
            NpcHand=Values; Rolls=0; Step=EStep::Player; return true;
        }
        // The player must finish the opponent AND exceed its total after this exchange.
        int32 Target() const {
            check(Step==EStep::Player && NpcHand.Num()==5);
            return FMath::Max(Life,NpcTotal+FHand(NpcHand).Damage()+1)-PlayerTotal;
        }
        bool LockPlayer(const TArray<int32>& Values){
            if(Step!=EStep::Player || Rolls<1 || Values.IsEmpty() || Values.Contains(0)) return false;
            PlayerHand=Values; Step=EStep::Reveal; return true;
        }
        void Resolve(){
            if(Step!=EStep::Reveal) return;
            PlayerTotal+=FHand(PlayerHand).Damage();
            NpcTotal+=FHand(NpcHand).Damage();
            Step=EStep::Score;
        }
        void Advance(){
            if(Step!=EStep::Score) return;
            if(Over()){Step=EStep::End;return;}
            ++Round; Rolls=0;
            PlayerHand.Reset(); NpcHand.Reset(); Step=EStep::Opening;
        }
    };
}
