#pragma once
#include "CoreMinimal.h"

// Taking a seat, once, as a fight begins. The camera has already stopped; the
// body comes forward and down out of the dark above the table, the hands are
// laid on the wood one after the other and the rival's own things are set out.
// Only where the pieces are drawn: nothing here touches a die, a rule, a save
// or a random stream.
namespace DiceTable
{
    struct FHandKit;
    struct FHandPose;
    inline constexpr int32 SeatTokens=3;

    struct FSeatPlan {
        static constexpr float Settle=.2f;  // the camera rests before anyone comes
        static constexpr float After=.59f;  // hands down to dice taken up: .25 s still, .34 s reaching
        float Sit=1.3f;                     // ordinary 1.3, elite 1.5, boss 2.0
        // When each part sets out and arrives, as fractions of Sit.
        FVector2f Body[2]={{0,.6f},{0,.6f}}, Hand[2]={{.3f,.68f},{.5f,.88f}}, Things={.5f,.88f};
        int32 LampHand=INDEX_NONE;          // sets the lamp down before anyone sits
        bool bSlide=false;                  // empty gloves come along the wood
        float Length() const {return Settle+Sit;}
    };
    // Rank: 0 ordinary, 1 elite, 2 boss.
    FSeatPlan SeatPlan(int32 Rival,int32 Rank,const FHandKit& Kit);

    // How far each piece still is from its place. All zero once seated.
    struct FSeatFrame {
        FVector Body[2]={FVector::ZeroVector,FVector::ZeroVector};
        FVector Hand[2]={FVector::ZeroVector,FVector::ZeroVector};
        FVector Things=FVector::ZeroVector;
        FVector Token[SeatTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        // Fingers hang and open until the palm is down. Yaw turns a hand that
        // is busy carrying something.
        float Pitch[2]={0,0}, Yaw[2]={0,0}, Curl[2][5]={};
    };
    FSeatFrame SeatAt(const FSeatPlan& Plan,float T,const FHandKit& Kit);
    // How far the health bars and figures have come in: none until a hand is
    // on the table, all of them once seated.
    float SeatFigures(const FSeatPlan& Plan,float T,const FHandKit& Kit);
    // A hand as it is drawn on its way in: where the puppet has it, less what
    // is still to come.
    FHandPose SeatPose(const FHandPose& Pose,const FSeatFrame& Frame,int32 Side);

    // Where the sitting stands.
    struct FSeat {
        float T=-1;   // seconds since the camera came to rest, -1 when nobody is sitting down
        void Begin() {T=0;}
        // Straight to sitting still. The first throw is still to come.
        void Skip() {T=-1;}
        bool Sitting() const {return T>=0;}
        // Nothing of the rival is drawn until the camera has been still a moment.
        bool Hidden(bool bCameraMoving) const {return T>=0 && (bCameraMoving || T<FSeatPlan::Settle);}
        void Advance(float Dt,bool bCameraMoving,const FSeatPlan& Plan)
        {
            if(T<0 || bCameraMoving) return;
            T+=Dt;
            if(T>=Plan.Length()) T=-1;
        }
    };
}
