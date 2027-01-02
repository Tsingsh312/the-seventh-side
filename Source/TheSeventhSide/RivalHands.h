#pragma once
#include "CoreMinimal.h"
class USkeletalMesh;
namespace DiceTable {enum class EThrowStyle : uint8; struct FThrowPose; struct FToss;}

// The rival's hands. Everything here is presentation: it reads the table,
// keeps its own random stream and never writes a rule, a timer or a save.
namespace DiceTable
{
    struct FSet;
    enum class EHandForm : uint8 { Pair, TwoPeople, Paw, EmptyGloves };
    // Small things one rival may keep on the table.
    inline constexpr int32 HandTokens=3;
    // The shared library of things a pair of hands can be doing. A rival's row
    // says which it favours and which three are its own.
    enum class EFidget : uint8 { None, Settle, ChinRest, Scratch, Clasp, Drum, Rub, Count, Trace, Sweep,
        Point, Turn, Lift, Work, Lean, Mend, Peek, Flinch, Knock, Clench, Shrug,
        OwnA, OwnB, OwnC, Law,     // written by the rival's own file; Law marks its rule
        Max };
    enum class EMood : uint8 { Calm, Curious, Tense, Smug, Bored };
    struct FHandKit;
    struct FGesture;
    const TCHAR* FidgetName(EFidget Id,const FHandKit* Kit=nullptr);
    float FidgetLength(EFidget Id,const FHandKit& Kit);

    // One hand, described so that left and right read alike: At.Y is the
    // distance out from the table's centre line. Turn brings the fingers round
    // toward the player, Lift raises them, Bank rolls the thumb upward.
    struct FHandShape {
        FVector At=FVector::ZeroVector;
        float Turn=0, Lift=0, Bank=0;
        float Curl[5]={}; // thumb..little finger: -1 flat, 0 as sewn, 1 fist
        float Spread=.5f;
    };
    struct FHandPose {
        FTransform Wrist;
        float Curl[5]={};
        float Spread=0;
    };
    struct FArmLine { FVector Shoulder, Elbow, Wrist; };
    // Side 0 is the hand on the left of the screen, side 1 its mirror.
    FTransform WristAt(const FHandShape& Shape,int32 Side);

    // A material slot on the rival's meshes: either a finished asset, or one of
    // the three cast masters dressed with a colour and a weave.
    struct FHandInk {
        const TCHAR *Slot, *Master;        // Master: "Cloth", "Sleeve", "Hide"
        FLinearColor Tint;
        float TileU=1, TileV=1;
        const TCHAR *Map=TEXT("Weave");    // Weave, Grain, Wool; Sleeve folds: Sleeve, Shirt, Robe
        float Relief=1, Rough=.9f, Metal=0, Sheen=.6f;
    };
    // Something small a hand can pick up. Hinge is a second part that opens.
    struct FHandToken {
        void (*Build)(FSet& Set,FSet& Hinge)=nullptr;
        FVector At=FVector::ZeroVector;    // where it lies
        FRotator Lie=FRotator::ZeroRotator;
        FVector Grip=FVector::ZeroVector;  // from the pinch, wrist space
        FRotator Held=FRotator::ZeroRotator;
        bool bUpright=false;               // keeps its own heading when held, as a die or a candle
        float Jitter=1;                    // how far off it may be put back
        float Glow=0;                      // candela of a flame it carries, at Flame
        FVector Flame=FVector::ZeroVector;
        FLinearColor Shine=FLinearColor(1,.62f,.26f);
        bool bDial=false;                  // turns where it stands and stays turned
        const TCHAR* Mesh=nullptr;         // a static mesh in /Game/Rivals instead of Build
        FVector Middle=FVector::ZeroVector;// of that mesh, which is what At names
        bool bFlip=false;                  // turned end over end, resting every Detent degrees
        float Detent=360;
        bool bKnuckle=false;               // walks the backs of the fingers while held
        bool bTip=false;                   // balanced on the fore finger while held
    };
    // A thread or rope. Ends: 0 a fixed point, 1 2 the pinch of each hand,
    // 3 4 each wrist, 5 6 each token.
    struct FHandCord {
        int32 A=0, B=0;
        FVector PointA=FVector::ZeroVector, PointB=FVector::ZeroVector;
        float Radius=.08f, Sag=1;
        const TCHAR* Material=TEXT("SetRope");
    };

    // Everything that tells one rival from another.
    struct FHandKit {
        EHandForm Form;
        const TCHAR *Body, *Arm, *Hand;               // asset names in /Game/Rivals; no body or arm for bare gloves
        const TCHAR *Second=nullptr;                  // the other glove, where it is cut differently
        const TCHAR *Reserve=nullptr;                 // a filled glove to fall back on,
        bool bReserve=false;                          // worn when this is set
        float Clear=0;                                // nearest the table's middle a hand waits behind the row
        float Sink=0;                                 // how far the skin lies below the rig's round fingers
        FVector Spot=FVector(3.05,10.9,1.5);          // on the DarnHand: what the other hand fusses with
        EFidget Bored=EFidget::None;                  // tapped more when the player is slow
        const TCHAR *Trim=nullptr;                    // its own pieces, on the glove's bones
        struct FFinish { const TCHAR *Slot, *Material; };
        FFinish Finish[10];                           // mesh material slot, asset without M_
        TArray<FHandInk> Ink, Other;                  // Other: the second person's side
        float Scale, Tempo;                           // Tempo stretches idle gestures
        float Girth=1;                                // thickness of the glove base
        float SleeveRest=4.37f;                       // height a forearm lies at
        // Rhythm: spring stiffness and damping, the pause between gestures and
        // how often a finger flicks.
        float Snap=1, Calm=1, GapLo=.25f, GapHi=1.25f, Flick=1;
        void (*Still)(FSet& Set,const FHandKit& Kit)=nullptr; // its things on the table
        const TCHAR* StillMesh=nullptr;               // one of them modelled, in /Game/Rivals,
        FVector StillAt=FVector::ZeroVector;          // and where it rests
        FHandToken Token[HandTokens];
        TArray<FHandCord> Cords;
        FGesture (*Sign)(int32 Which,int32 Variant,const FHandKit& Kit)=nullptr; // 0..2 own, 3 law
        const TCHAR* Names[4]={};                     // of those four
        bool bLamp=false;                             // the lantern's wick
        float PropR=2, PropH=8;                       // kept clear by the arms
        uint8 SmallOwn=0;                             // own gestures fit for a quiet moment, by bit
        EFidget Own[3];
        uint8 Restless;                               // 1 quiet .. 5 never still
        uint8 Weight[int32(EFidget::Max)];            // how often an idle pick favours each
        FHandShape Rest[2];
        FVector PropAt;                               // on the table, world
        int32 DarnHand=0;                             // which hand wears the repair
        bool Has(int32 Side) const {return Side==0 || Form!=EHandForm::Paw;}
        // Empty cloth lying flat: nothing in it to breathe, curl or lift.
        bool Flat() const {return Form==EHandForm::EmptyGloves && !bReserve;}
        const TCHAR* Glove(int32 Side) const {
            return bReserve && Reserve?Reserve:Side && Second?Second:Hand;
        }
    };
    // Null until that rival has been modelled.
    const FHandKit* HandsOf(int32 Rival);

    // The glove's skeleton posed on the processor, so that a fingertip can
    // find the table, a die or a wick.
    struct FGloveRig {
        struct FDot { FVector At; float Radius; }; // wrist space, fingers +Y, back +Z
        bool Init(USkeletalMesh* Mesh,float Girth=1);
        bool Ready() const {return Parent.Num()>0;}
        // Bone space rotations for the poseable mesh.
        bool Fit(const FHandPose& Pose,TArray<FTransform>& Local) const;
        // Palm, cuff and finger points of the posed glove.
        void Dots(const float Curl[5],float Spread,TArray<FDot>& Out) const;
        // The four points of one finger alone, as Dots lists them.
        void Digit(int32 Finger,float Curl,float Spread,FDot Out[4]) const;
        FVector Tip(const float Curl[5],float Spread,int32 Finger) const;
        // Midway between thumb tip and index tip.
        FVector Pinch(const float Curl[5],float Spread) const;
    private:
        TArray<int32> Parent;
        TArray<FTransform> Rest;  // bone space
        TArray<FTransform> Bind;  // component space
        int32 Bone[5][3];
        FVector End[5];           // tip in the last bone's space
        void Bend(const float Curl[5],float Spread,TArray<FTransform>& Local,TArray<FTransform>& Global) const;
        FQuat Joint(int32 Finger,int32 J,float Curl,float Spread) const;
        float Fat=1;
    };

    // The table as the hands may know it, one frame of it.
    struct FTableView {
        bool bBusy=false;          // the player is dragging, picking or reading
        bool bQuiet=false;         // only small things for now
        float RivalHP=1, PlayerHP=1;
    };
    struct FTableEvent {
        enum EKind:uint8 { Threw, Landed, Kept, Rerolled } Kind;
        int32 Value=0;             // Landed: largest group of equal faces
    };
    // Where the hands mean to be. The puppet gets there with weight.
    struct FHandGoal {
        FHandShape Hand[2];
        FVector Body=FVector::ZeroVector;
        float Stiff=1;             // spring stiffness factor
        bool bTimed=false;         // the fixed timetable, not its own rhythm
        float Wick=0;              // lantern turned up, 0..1
        int32 Holds[HandTokens]={INDEX_NONE,INDEX_NONE,INDEX_NONE}; // hand that has each token
        float Spin[HandTokens]={};  // degrees
        float Open[HandTokens]={};  // of a hinged token, degrees
        float Toss[HandTokens]={};  // height a thrown token stands above the hand
        FVector At[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector}; // where each lies
        // Knocked, rolled or swirled: off where it would otherwise be.
        FVector Push[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        FRotator Tip[HandTokens]={FRotator::ZeroRotator,FRotator::ZeroRotator,FRotator::ZeroRotator};
        int32 Taps=0;              // counts up, one soft sound each
        FVector Eye=FVector::ZeroVector; // set while the player's dice lie on the felt
    };

    struct FHandMind {
        FRandomStream R;
        EMood Mood=EMood::Calm;
        void Begin(int32 Seed,const FHandKit& Kit);
        void Tick(float Dt,const FHandKit& Kit,const FTableView& View,const FGloveRig& Rig);
        void Notice(const FTableEvent& Event,const FHandKit& Kit);
        // The fixed timetable needs the hands: put everything down.
        void Drop();
        bool bStirred=false;                     // past half life: quicker and fussier
        void Play(EFidget Id,const FHandKit& Kit,int32 Side=INDEX_NONE);
        const FHandGoal& Goal() const {return Out;}
        EFidget Now() const {return Doing;}
        int32 ActingSide() const {return Side;}
        int32 Serial() const {return Count;}     // one per gesture started
        bool bSteady=false;                      // no half-finished gestures; for the pose sheet
    private:
        FHandGoal Out;
        FHandShape From[2];
        FVector Lies[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        FVector Next[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        double Clock=0, Waited=0;
        EFidget Doing=EFidget::None, Last[3]={EFidget::None,EFidget::None,EFidget::None};
        int32 Variant=0, Side=0, Count=0, Taps=0;
        float Age=0, Gap=.4f, Pace=1, Cut=-1, Reach=1;
        float NextMicro[2]={1,2}, MicroAge[2]={9,9}, MicroSize[2]={0,0};
        int32 MicroFinger[2]={1,3};
        void PutDown();
        EFidget Pick(const FHandKit& Kit,const FTableView& View);
    };

    // The fixed timetable around the rival's own turn and the blows.
    enum class EHandBeat : uint8 { Think, Ready, Push, Follow, Tap, Shown, Collect, Watch, Hit, Answer, LetGo, Law };
    struct FHandClock {
        EHandBeat Beat=EHandBeat::Think;
        float T=0;             // seconds or progress, per beat
        int32 Count=5;         // rival dice on the tray
        int32 Weight=0;        // blow weight, Sound::EWeight
        int32 Luck=0;          // the rival's own roll: -1 poor, 1 good
        bool bGuarded=false;
        bool bAnswered=false;  // Law: the player has broken its rule
    };
    FHandGoal HandsAt(const FHandClock& Clock,const FHandKit& Kit,const FGloveRig& Rig);

    // The throwing hand, placed from the palm the dice are in (ThrowPose.h).
    // Cupped: 0 over the dice, 1 round under them.
    FHandPose ThrowHand(const FHandKit& Kit,int32 Side,const FThrowPose& Pose,float Cupped,EThrowStyle Style);
    // Where in the wrist's space the middle of the dice lies.
    FVector ThrowSeatInHand(const FHandKit& Kit,EThrowStyle Style);
    FHandPose BlendHands(const FHandPose& A,const FHandPose& B,float Weight);
    // A hand flicking cocked dice, or putting a drawn one down. Dir is the way
    // its owner throws along X.
    FHandPose TossHand(const FHandKit& Kit,int32 Side,const FGloveRig& Rig,const TArray<FToss>& Tosses,float Age,double Dir,double Yaw=0);
    // 0 with the hand at its work, 1 with it not yet come or already gone.
    float TossAway(const TArray<FToss>& Tosses,float Age);
    // The player's own right hand, one for each of the three. Side 0 is the
    // rig's own hand, which is a right one: thumb to the right with the palm up.
    // Side 1 is its mirror, a left one.
    constexpr int32 HeroSide=0;
    const FHandKit& HeroHands(int32 Hero);
    // Shoulder, elbow and wrist of the player's arm. bReaching: out over the
    // tray to flick or set down a die.
    FArmLine HeroArm(const FHandPose& Hand,bool bReaching);

    struct FHandFrame {
        FHandPose Hand[2];
        FVector Body=FVector::ZeroVector;
        FTransform Token[HandTokens];
        float Open[HandTokens]={};
        float Wick=0;
    };
    // Springs between intention and glove: a start, an overshoot, a settle,
    // and fingers that never arrive together.
    struct FHandPuppet {
        void Reset(const FHandKit& Kit);
        const FHandFrame& Step(float Dt,const FHandGoal& Goal,const FHandKit& Kit,const FGloveRig& Rig);
        const FHandFrame& Frame() const {return Out;}
    private:
        static constexpr int32 Channels=12;
        float X[2][Channels]={}, V[2][Channels]={};
        FVector Body=FVector::ZeroVector, BodySpeed=FVector::ZeroVector;
        float Wick=0, Turned[HandTokens]={}, Dial[HandTokens]={}, Back[2]={0,0}, Up[2]={0,0};
        bool bSettled=false;
        double Clock=0;
        FHandFrame Out;
        FVector Lies[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        FVector Push[HandTokens]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
        FRotator Tip[HandTokens]={FRotator::ZeroRotator,FRotator::ZeroRotator,FRotator::ZeroRotator};
        FQuat Kept[HandTokens]={FQuat::Identity,FQuat::Identity,FQuat::Identity}; // attitude before a knock
    };

    FTransform HandCamera(double Glance);
    enum class EWatchView : uint8 { Play, Look, Seat };
    struct FWatchView { FTransform Eye; double VerticalSlope; };
    FWatchView WatchView(EWatchView View,double Aspect);
    FArmLine WatchArm(const FHandPose& Hand,int32 Side,FVector Body=FVector::ZeroVector);
    bool FitSleeve(USkeletalMesh* Mesh,const FArmLine& Arm,TArray<FTransform>& Local,float Rest=4.37f);
    void Lantern(FSet& Set,FVector Base);
    void OwnDie(FSet& Set);   // the watchman's die, around its own origin
}
