#pragma once
#include "CoreMinimal.h"

// Where the throwing palm is and where each die lies in it. Everything that
// moves a die before it leaves the hand, and the hand drawn round it, reads
// this; a hand follows the dice and never the other way round. Pure: no
// models, no random stream and no rules, so a throw is the same whether or not
// anybody's hand is drawn.
namespace DiceTable
{
    // Cup: gathered into an upturned palm, and rolled out along it. Rake: laid
    // out on the felt against a paw's toes and pushed.
    enum class EThrowStyle : uint8 { Cup, Rake };

    // A full rival rack, or the player's after draws.
    inline constexpr int32 ThrowMost=10;

    namespace ThrowTime
    {
        inline constexpr float Cover=.04f;     // the hand is over the dice
        inline constexpr float Scoop=.11f;     // they are in the palm
        inline constexpr float Raise=.17f;     // the palm is up; no throw sooner
        inline constexpr float Push=.1f;       // from letting go to the first die
        inline constexpr float Stagger=.015f;  // between one die and the next
        inline constexpr float Window=.045f;   // from the first die to the last, at most
        inline constexpr float Brake=.04f;     // how quickly the hand stops after
    }

    // A cocked die flicked again from where it lies, or a drawn one put down at
    // the edge. A hand does it, and the die is still rolled.
    struct FToss {
        int32 Slot=0;
        float At=0;                  // seconds in, when it is let go
        bool bDraw=false;
        FVector From=FVector::ZeroVector, To=FVector::ZeroVector;
        FQuat Lie=FQuat::Identity;   // how it lies until then, for the hand to meet
    };
    namespace TossTime
    {
        inline constexpr float Flick=.07f;   // for the finger to get there
        inline constexpr float Next=.015f;   // between one flick and the next
        inline constexpr float Most=.1f;     // and never longer than this
        inline constexpr float Place=.1f;    // from beyond the edge to letting go
    }
    // Where a die waiting to be let go is, Age seconds in.
    FVector TossWay(const FToss& Toss,float Age);

    struct FThrowPose {
        FTransform Palm;          // the hand goes round this: X toward the throw, Z up
        FTransform Carry;         // the frame of the dice it still has: Palm until
                                  // it lets go, then their own way along it
        FVector Seat[ThrowMost];  // of each die, carry space, in the order they leave
        FQuat Lie[ThrowMost];     // how each rests there, never quite square
        float Close=0;            // fingers: 0 open, 1 round the dice
        float Flat=0;             // and bent back past open, below zero
        float Roll=0;             // radians the dice have tumbled along the hand
        float Spread=0;           // and how far they have drawn apart doing it
        FVector Place(int32 K) const
        {
            return Carry.TransformPosition(Seat[K]*(1+Spread));
        }
        FQuat Turn(int32 K,const FQuat& Square) const
        {
            return Carry.GetRotation()*FQuat(FVector::RightVector,Roll)*Lie[K]*Square;
        }
    };

    // Npc throws toward -X. Count: dice in this palm. Charge: seconds since the
    // press. Let: the Charge at which the hand was let go, below zero while it is
    // held. From: the middle of the dice as they lie. Across: this palm's offset
    // when two share a throw.
    FThrowPose ThrowPose(bool Npc,int32 Count,float Charge,float Power,float Aim,float Let=-1,
        EThrowStyle Style=EThrowStyle::Cup,FVector From=FVector::ZeroVector,float Across=0);
    // When die Order of Count leaves a hand let go at Let.
    float ThrowOut(int32 Order,int32 Count,float Let);
    // How fast the dice go as they leave: the mean of the throw itself.
    FVector ThrowVelocity(bool Npc,float Power,float Aim);
    // A die on its way from the table to its place, At seconds in: over in an
    // arc into a palm, or slid along the felt to a paw.
    FVector ThrowGather(const FVector& Rest,const FVector& Seat,float At,EThrowStyle Style=EThrowStyle::Cup);
    // A die's attitude in the palm: Held, brought square with it.
    FQuat ThrowSquare(const FQuat& Palm,const FQuat& Held);

    // A throw under way: which dice are still in the hand and where each sits.
    struct FPour {
        int32 Mask=0;                    // dice not yet gone
        int32 Seat[ThrowMost]={};        // of each die, within its hand
        int32 Hand[ThrowMost]={};        // 0 or 1
        int32 Count[2]={};               // dice in each hand
        float Across[2]={};
        FVector From[2]={FVector::ZeroVector,FVector::ZeroVector};
        float Let=-1, Force=0, Bias=0;
        EThrowStyle Style=EThrowStyle::Cup;
        FQuat Square[ThrowMost];         // attitude of each die, palm space

        FThrowPose Pose(bool Npc,int32 H,float Charge,float Power,float Aim) const
        {
            return ThrowPose(Npc,Count[H],Charge,Power,Aim,Let,Style,From[H],Across[H]);
        }
    };
}
