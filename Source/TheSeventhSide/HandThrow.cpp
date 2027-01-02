#include "RivalHands.h"
#include "ThrowPose.h"
#include "DiceGeometry.h"

// The hand round a throw. It is placed from the palm the dice are in, so the
// dice never move against it while it has them.
namespace DiceTable
{
namespace
{
    // A glove with its fingers along Fingers and the back of the hand toward
    // Back. Side 1 is the same hand in a mirror.
    FQuat Held(FVector Fingers,FVector Back,int32 Side)
    {
        return FRotationMatrix::MakeFromYZ(Side?-Fingers:Fingers,Back).ToQuat();
    }
}

FVector ThrowSeatInHand(const FHandKit& Kit,EThrowStyle Style)
{
    // Where the middle of the dice lies, in the wrist's own space. Fingers run
    // along +Y and the palm faces -Z. A die is the same size in any hand.
    const double S=Kit.Scale;
    if(Kit.Flat()) return {0,-1.5,2.75};
    // A paw does not hold them. This is the front of its toes, which rides on
    // the line the dice are laid against.
    if(Style==EThrowStyle::Rake) return {0,14.9-.37/S,-3.35/S};
    return {0,5.8,-(1.38+1.85*Kit.Girth+.9/S)};
}

FHandPose ThrowHand(const FHandKit& Kit,int32 Side,const FThrowPose& Pose,float Cupped,EThrowStyle Style)
{
    const FQuat Palm=Pose.Palm.GetRotation();
    const FVector Fwd=Palm.GetForwardVector(), Up=Palm.GetUpVector();
    const FVector Scale=FVector(1,Side?-1:1,1)*Kit.Scale;
    FVector Target=Pose.Palm.GetLocation();
    FVector In=ThrowSeatInHand(Kit,Style);
    FQuat Turn;
    FHandPose Out;
    if(Kit.Flat()){
        // Empty cloth stays flat, mouth forward, and the dice slide out of it.
        Turn=Held(-Fwd,Up,Side);
        Target.Z=FMath::Max(Target.Z,In.Z*Kit.Scale+.3);
    }else if(Style==EThrowStyle::Rake){
        // Reaching down over the rim: toes low, the wrist well above it.
        Turn=FQuat(Palm.GetRightVector(),FMath::DegreesToRadians(25.))*Held(Fwd,Up,Side);
        for(float& V:Out.Curl) V=.3f+.25f*Pose.Close;
        Out.Spread=.7f;
    }else{
        // Over the dice palm down, then round under them palm up.
        const FVector Over(0,7.5,-4.2);
        In=FMath::Lerp(Over,In,double(Cupped));
        // The long thumb goes over the top, and the wrist rises through the turn.
        Target.Z+=-3.2*(1.f-Cupped)+2.5*FMath::Sin(UE_PI*Cupped);
        Turn=FQuat(Fwd,(Side?1:-1)*UE_DOUBLE_PI*Cupped)*Held(Fwd,Up,Side);
        const float Open[5]={-.2f,-.3f,-.25f,-.2f,-.1f}, Cup[5]={.3f,.4f,.45f,.5f,.55f};
        // Palm up, an open hand stays flat: bent back, its tips would reach the felt.
        for(int32 I=0;I<5;++I) Out.Curl[I]=FMath::Lerp(FMath::Lerp(Open[I],.04f,Cupped),Cup[I],Pose.Close)+Pose.Flat;
        Out.Spread=.25f+.5f*(1.f-Pose.Close);
    }
    Out.Wrist=FTransform(Turn,Target-Turn.RotateVector(In*Scale),Scale);
    return Out;
}

float TossAway(const TArray<FToss>& Tosses,float Age)
{
    float Last=0;
    for(const FToss& T:Tosses) Last=FMath::Max(Last,T.At);
    const float Gone=FMath::SmoothStep(Last+.08f,Last+.3f,Age);
    // A drawn die is in the fingers from the first frame, so they are there too.
    return Tosses[0].bDraw?Gone:FMath::Max(1.f-FMath::SmoothStep(0.f,Tosses[0].At*.9f,Age),Gone);
}

FHandPose TossHand(const FHandKit& Kit,int32 Side,const FGloveRig& Rig,const TArray<FToss>& Tosses,float Age,double Dir,double Yaw)
{
    // The next die to be let go, or the last one that was.
    const FToss* Next=&Tosses.Last();
    for(const FToss& T:Tosses) if(T.At+.02f>=Age){Next=&T; break;}
    const FVector Up=FVector::UpVector, Scale=FVector(1,Side?-1:1,1)*Kit.Scale;
    const float Since=Age-Next->At;
    FHandPose Out;
    FQuat Turn;
    FVector Point, Target;
    if(Next->bDraw){
        // Picked up between thumb and fore finger, the back of the hand up and
        // level with it on the right: both tips show and the die's top is clear.
        const float Holding[5]={.5f,.45f,.45f,.5f,.55f}, Open[5]={.2f,.2f,.4f,.45f,.5f};
        const float Let=FMath::SmoothStep(0.f,.025f,Since);
        for(int32 I=0;I<5;++I) Out.Curl[I]=FMath::Lerp(Holding[I],Open[I],Let);
        const FVector Between=((Rig.Tip(Holding,.5f,1)-Rig.Tip(Holding,.5f,0))*Scale).GetSafeNormal();
        const FVector Along=FVector::VectorPlaneProject(FVector::RightVector,Between).GetSafeNormal().RotateAngleAxis(30,Between);
        const FQuat Own=FRotationMatrix::MakeFromYZ(Between,Along).ToQuat();
        // Square to the die, which is turned to keep the hand behind it from the
        // camera wherever along the tray it is put.
        const FQuat There=FQuat(Up,FMath::DegreesToRadians(Next->Lie.Rotator().Yaw-90.))*
            FRotationMatrix::MakeFromYZ(FVector::RightVector,FVector::ForwardVector).ToQuat();
        Turn=There*Own.Inverse();
        Out.Spread=.5f;
        Point=Rig.Pinch(Holding,.5f);
        // Carried to the edge, let go, and back the way it came.
        Target=TossWay(*Next,FMath::Min(Age,Next->At));
        Target=FMath::Lerp(Target,Next->From,double(FMath::SmoothStep(.04f,.2f,Since)));
        Target.Z+=2.5*FMath::SmoothStep(0.f,.05f,Since);
    }else{
        // The fore finger cocked behind the thumb, then straightened through it,
        // on the side of the die a moment before it leaves, so that it is seen to.
        const FVector Fwd=FVector(Dir,0,0).RotateAngleAxis(Yaw,Up);
        // Nose down, reaching for it.
        Turn=FQuat(Up^Fwd,FMath::DegreesToRadians(Dir>0?25.:35.))*Held(Fwd,Up,Side);
        const float Struck[5]={.4f,.1f,.6f,.7f,.75f};
        for(int32 I=0;I<5;++I) Out.Curl[I]=Struck[I];
        Out.Curl[1]=Since<0?FMath::Lerp(.85f,Struck[1],FMath::SmoothStep(-.04f,-.018f,Since)):
            FMath::Lerp(Struck[1],-.15f,FMath::SmoothStep(.02f,.07f,Since));
        Out.Spread=.2f;
        double Reach=1.3;
        if(Kit.Flat()) Point={0,12,0};
        else{
            TArray<FGloveRig::FDot> Dots;
            Rig.Dots(Struck,.2f,Dots);
            Point=Dots.IsValidIndex(16)?Dots[16].At:FVector::ZeroVector;
            // How far back from the die's middle the ball of the finger rests on it.
            const double Ball=Dots.IsValidIndex(16)?Dots[16].Radius*Kit.Scale*.94:.4;
            double Near=0, Far=4;
            for(int32 I=0;I<16;++I){
                const double Mid=(Near+Far)*.5;
                const FVector P=Next->Lie.UnrotateVector(-Fwd*Mid);
                const FVector Outside(FMath::Max(FMath::Abs(P.X)-Half,0.),FMath::Max(FMath::Abs(P.Y)-Half,0.),FMath::Max(FMath::Abs(P.Z)-Half,0.));
                (Outside.Size()<Ball?Near:Far)=Mid;
            }
            Reach=Far;
        }
        // One brought back over the rail is followed in.
        Target=TossWay(*Next,FMath::Min(Age,Next->At));
        Target-=Fwd*(Reach+1.5*FMath::SmoothStep(0.f,.03f,Since));
    }
    Out.Wrist=FTransform(Turn,Target-Turn.RotateVector(Point*Scale),Scale);
    return Out;
}

FHandPose BlendHands(const FHandPose& A,const FHandPose& B,float Weight)
{
    FHandPose Out=A;
    Out.Wrist.SetLocation(FMath::Lerp(A.Wrist.GetLocation(),B.Wrist.GetLocation(),double(Weight)));
    Out.Wrist.SetRotation(FQuat::Slerp(A.Wrist.GetRotation(),B.Wrist.GetRotation(),Weight));
    for(int32 I=0;I<5;++I) Out.Curl[I]=FMath::Lerp(A.Curl[I],B.Curl[I],Weight);
    Out.Spread=FMath::Lerp(A.Spread,B.Spread,Weight);
    return Out;
}
}
