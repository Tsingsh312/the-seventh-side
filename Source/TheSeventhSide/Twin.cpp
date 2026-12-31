#include "AfterHoursMode.h"
#include "DiveWater.h"
#include "Scenery.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace DiceTable;

// Two ways to make a die out of another. In the mirror room its reflection
// steps out of the frame. In a fight carbon paper lifts a copy off the die.
namespace
{
    float Ease(float A,float B,float T){return FMath::SmoothStep(A,B,T);}
    using Clock=FCombatTiming;
}

// A point on the 1200 x 900 layout, Depth centimetres in front of the camera.
FVector AAfterHoursMode::OnScreen(double X,double Y,double Depth) const
{
    int32 W=0,H=0;
    if(const auto* PC=GetWorld()->GetFirstPlayerController()) PC->GetViewportSize(W,H);
    if(!W || !H) return Cam->GetActorLocation()+Cam->GetActorForwardVector()*Depth;
    const double Unit=2.*Depth*FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5))/W*FLayout(W,H).S;
    return Cam->GetActorLocation()+Cam->GetActorForwardVector()*Depth+
        Unit*(Cam->GetActorRightVector()*X+Cam->GetActorUpVector()*(450.-Y));
}

void AAfterHoursMode::TickTwin()
{
    const float Before=TwinAge;
    TwinAge=Floor.Route.bCombat && !Floor.bSelecting && Duel.Step==EStep::Score?Floor.Copying(NextStep-Time):-1.f;
    if(TwinAge<0){
        if(Before>=0) Twin->SetHiddenInGame(true);
        return;
    }
    const int32 From=Floor.CopySlot;
    if(!Dice.IsValidIndex(From) || !Floor.Hand.Slots.IsValidIndex(From)) return;
    if(!Twin){
        Twin=MakeDie();
        Twin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    const FFloorDie& Die=Floor.Route.Bag[Floor.Hand.Slots[From]];
    if(Before<0){
        DressDie(Twin,Die.Faces,Die.Kind,Floor.Hand.Guard(Floor.Route.Bag,From)?EDieGlaze::Defense:EDieGlaze::Attack,FString());
        if(Die.Kind==101) UDiveWater::SetVariant(Twin,Die.Liquid);
        Chime(440.f,.07f);
    }
    // Lift off the original, hang beside it, then drop into the bag.
    const float T=TwinAge;
    const FTransform& Base=Dice[From]->GetComponentTransform();
    const double Lift=Ease(0,.34f,T),Fly=Ease(.52f,Clock::CopyLand,T);
    const FVector Aside=Base.GetLocation()+Cam->GetActorRightVector()*(2.7*Lift)-Cam->GetActorForwardVector()*(5.*Lift);
    const FVector At=FMath::Lerp(Aside,OnScreen(474,40,34),Fly)+Cam->GetActorRightVector()*(5.*Fly*(1.-Fly));
    const FQuat Turn=FQuat(Cam->GetActorUpVector(),.35*Lift+3.6*Fly)*Base.GetRotation();
    Twin->SetWorldTransform(FTransform(Turn,At,FVector((1.+.22*Lift)*(1.-.72*Fly))));
    Twin->SetHiddenInGame(T>=Clock::CopyLand);
    if(Before<Clock::CopyLand && T>=Clock::CopyLand) Chime(784.f,.09f);
}

void AAfterHoursMode::Reflect(float Before,float Age)
{
    const auto& Act=Floor.Act;
    const auto& From=Act.Pieces[0].From;
    auto* Die=DisplayDice[0].Get();
    if(!Twin){
        Twin=MakeDie();
        Twin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if(!TwinFrame){
        // Unit frame, X through the glass. Open, so both dice stay in view.
        FSet S;
        for(double Side:{-1.,1.}){
            S.On(TEXT("SetEbony")).Box({0,Side*1.10,0},{.16,.17,2.62});
            S.On(TEXT("SetEbony")).Box({0,0,Side*1.24},{.16,2.36,.17});
            S.On(TEXT("SetSteel")).Box({0,Side*.995,0},{.19,.04,2.30});
            S.On(TEXT("SetSteel")).Box({0,0,Side*1.135},{.19,2.03,.04});
            for(double End:{-1.,1.}) S.On(TEXT("SetLead")).Ball({0,Side*1.10,End*1.24},{.125,.125,.125},FRotator::ZeroRotator,14);
        }
        TwinFrame=RoomTool(S);
    }
    if(Before<=0) DressDeskDie(Twin,Act.Pieces[0].Die);

    const double Edge=2.*Half*From.GetScale3D().X;
    const FVector Up=Cam->GetActorUpVector(),Toward=-Cam->GetActorForwardVector();
    auto Side=[&](double Angle){return Cam->GetActorRightVector()*FMath::Cos(Angle)-Toward*FMath::Sin(Angle);};
    const FVector Glass=Side(.46);
    const FVector Center=OnScreen(0,405,46);
    // To the glass, through it, then apart as two separate dice.
    const float T=Age;
    const double In=Ease(0,.42f,T),Press=Ease(.46f,Act.MirrorAt,T),Part=Ease(Act.MirrorAt+.04f,1.38f,T);
    const double Gap=Edge*(1.75-1.02*Press+.55*Part);
    // Once both are real they swing level, so neither looks the larger.
    const FVector Normal=Side(.46*(1.-Part));
    const double Go=Ease(1.52f,Act.MirrorLand,T);
    const bool Real=T>=Act.MirrorAt;
    const FQuat Turn=FQuat(Up,.55*Press-.55*Part)*From.GetRotation();
    const FVector Here=FMath::Lerp(From.GetLocation(),Center-Normal*Gap,In);
    FTransform Original(Turn,Here,From.GetScale3D());
    if(Go>0 && Heap.IsValidIndex(Act.Subject)){
        const FTransform Home=Heap[Act.Subject]->GetComponentTransform();
        Original.Blend(FTransform(Turn,Here,From.GetScale3D()),Home,Go);
    }
    Die->SetWorldTransform(Original);
    Die->SetHiddenInGame(false);

    const double Grow=Ease(.26f,.50f,T);
    if(!Real){
        // A true reflection: mirror every axis in the glass, then turn one
        // local axis back so the rotation stays proper and the scale carries it.
        const FVector Mirrored=Center+Normal*Gap;
        auto Flip=[&](const FVector& V){return V-Normal*(2.*V.Dot(Normal));};
        const FMatrix Axes(-Flip(Turn.GetAxisX()),Flip(Turn.GetAxisY()),Flip(Turn.GetAxisZ()),FVector::ZeroVector);
        const FVector Size=From.GetScale3D()*Grow;
        Twin->SetWorldTransform(FTransform(Axes.ToQuat(),Mirrored,FVector(-Size.X,Size.Y,Size.Z)));
    }else{
        const FVector Stand=Center+Normal*Gap;
        const FVector At=FMath::Lerp(Stand,OnScreen(349,48,38),Go)+Up*(6.*Go*(1.-Go));
        Twin->SetWorldTransform(FTransform(FQuat(Up,3.4*Go)*Turn,At,From.GetScale3D()*(1.-.86*Go)));
    }
    Twin->SetHiddenInGame(Grow<=.01 || T>=Act.MirrorLand);

    const double Raise=Ease(.10f,.40f,T)-Ease(1.16f,1.46f,T);
    TwinFrame->SetHiddenInGame(Raise<=.01);
    if(Raise>.01) TwinFrame->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Glass,Up).ToQuat(),
        Center-Up*((1.-Raise)*Edge*2.2),FVector(Edge*FMath::Max(.02,Raise))));
    if(Before<Act.MirrorAt && T>=Act.MirrorAt) Chime(880.f,.08f);
    if(Before<Act.MirrorLand && T>=Act.MirrorLand) Chime(587.33f,.09f);
}
