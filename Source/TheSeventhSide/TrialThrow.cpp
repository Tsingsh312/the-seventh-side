#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace DiceTable;

// The practice room plays by the table's own rules: gather, throw, click a die
// where it lies to keep it. The route has already drawn a fallback result for
// headless play. The settled dice replace it before anything shows.
namespace
{
    constexpr float LiftSpan=.145f, TurnSpan=.34f;
    FVector TrialHand(int32 I){return FVector(-8.6,(I-2)*3.6,6.2);}
}

void AAfterHoursMode::DressTrial(int32 Index)
{
    while(Heap.Num()<=Index){
        Heap.Add(MakeDie());
        HeapPrints.Add(TEXT("123456"));
    }
    const FFloorDie Print=Floor.Route.TrialDie(Index);
    DressDie(Heap[Index],Print.Faces,Print.Kind,EDieGlaze::Neutral,FString());
    HeapPrints[Index].Reset(); // The next pile dresses this body again.
    for(int32 Section:{1,2}) if(Heap[Index]->GetProcMeshSection(Section)) Heap[Index]->SetMeshSectionVisible(Section,true);
}

void AAfterHoursMode::BeginTrial(int32 Mask,const TArray<int32>& Before,bool Final)
{
    auto& T=TrialThrow;
    const bool Laid=T.Laid.Num()==FTrialThrow::Count;
    T.Mask=T.Loose=Mask;
    T.bHand=true;
    T.bFinal=Final;
    T.Before=Before;
    T.Start=Time;
    T.Calm=0;
    T.Hover=INDEX_NONE;
    HeapKey=FIntVector(-1,-1,-1);
    for(int32 I=0;I<FTrialThrow::Count;++I){
        T.TurnAt[I]=-1;
        if(!Laid) DressTrial(I);
        if(!(Mask&(1<<I))) continue; // A kept die stays exactly where it lies.
        auto* Die=Heap[I].Get();
        Die->SetSimulatePhysics(false);
        if(!Laid) Die->SetWorldLocationAndRotation(TrialHand(I)-FVector(5,0,4),FQuat(FMath::VRand(),FMath::FRandRange(0.f,3.f)),
            false,nullptr,ETeleportType::TeleportPhysics);
        T.Rest[I]=Die->GetComponentTransform();
        Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Die->SetHiddenInGame(false);
    }
}

// Same speeds as a tapped throw in a fight.
void AAfterHoursMode::TossTrial(int32 Index,bool FromHand)
{
    auto* Die=Heap[Index].Get();
    const float Force=FromHand?.52f:.23f;
    if(!FromHand){
        const double A=FMath::FRand()*2*PI,B=FMath::FRand()*2*PI,U=FMath::FRand();
        const FQuat Q(FMath::Sqrt(U)*FMath::Cos(A),FMath::Sqrt(U)*FMath::Sin(A),
                      FMath::Sqrt(1-U)*FMath::Cos(B),FMath::Sqrt(1-U)*FMath::Sin(B));
        Die->SetWorldLocationAndRotation(TrialHand(Index)+FMath::VRand()*.4,Q,false,nullptr,ETeleportType::TeleportPhysics);
    }
    Die->SetSimulatePhysics(true);
    Die->WakeAllRigidBodies();
    Die->SetPhysicsLinearVelocity(FVector(31+Force*66+FMath::FRandRange(-12.f,12.f),FMath::FRandRange(-22.f,22.f),FMath::FRandRange(3.f,21.f)));
    Die->SetPhysicsAngularVelocityInRadians(FMath::VRand()*FMath::FRandRange(17.f+9*Force,35.f+15*Force));
}

// A run resumed at this table has a score but no dice. Set them out in a row.
void AAfterHoursMode::LayTrial()
{
    auto& T=TrialThrow;
    T.Laid=Floor.Route.TrialValues();
    HeapKey=FIntVector(-1,-1,-1);
    for(int32 I=0;I<FTrialThrow::Count;++I){
        DressTrial(I);
        T.TurnAt[I]=-1;
        int32 Side=0;
        Floor.Route.TrialDie(I).Faces.FindChar(TCHAR('0'+T.Laid[I]),Side);
        auto* Die=Heap[I].Get();
        Die->SetSimulatePhysics(false);
        const FQuat Pose=FQuat(FVector::UpVector,.19*FMath::Sin(I*3.56+.7))*FQuat::FindBetweenNormals(Faces[FMath::Max(0,Side)],FVector::UpVector);
        Die->SetWorldLocationAndRotation(FVector(1.1*FMath::Sin(I*4.),(I-2)*5.05,.906),Pose,false,nullptr,ETeleportType::TeleportPhysics);
        Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Die->SetHiddenInGame(false);
    }
}

// Lets go or keeps, by the choices the route offers.
void AAfterHoursMode::ToggleTrial(int32 Index)
{
    const int32 Option=Floor.Route.OptionFor(FFloorRoute::EAction::Keep,Index,0);
    if(Option>=0) FloorAction(EFloorAction::Choose,Option);
}

// The number keys count from the left, as they do in a fight.
int32 AAfterHoursMode::TrialFromLeft(APlayerController* PC,int32 Index) const
{
    FVector2D At[FTrialThrow::Count];
    TArray<int32,TInlineAllocator<FTrialThrow::Count>> Order;
    for(int32 I=0;I<FTrialThrow::Count;++I){
        if(!Heap.IsValidIndex(I) || !PC->ProjectWorldLocationToScreen(Heap[I]->GetComponentLocation(),At[I])) return INDEX_NONE;
        Order.Add(I);
    }
    Order.Sort([&](int32 A,int32 B){return At[A].X==At[B].X?At[A].Y<At[B].Y:At[A].X<At[B].X;});
    return Order.IsValidIndex(Index)?Order[Index]:INDEX_NONE;
}

void AAfterHoursMode::TickTrial()
{
    auto& T=TrialThrow;
    auto& R=Floor.Route;
    if(Floor.bSelecting || R.bCombat || R.Desk()!=EDesk::Trial){
        if(T.Mask || !T.Laid.IsEmpty()){
            for(int32 I=0;I<FTrialThrow::Count && I<Heap.Num();++I){
                Heap[I]->SetSimulatePhysics(false);
                Heap[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Heap[I]->SetHiddenInGame(true);
            }
            T=FTrialThrow{};
            HeapKey=FIntVector(-1,-1,-1);
            SyncTrialGlows();
        }
        return;
    }
    if(!T.Mask){
        if(T.Laid!=R.TrialValues()) LayTrial();
        for(int32 I=0;I<FTrialThrow::Count;++I){
            auto* Die=Heap[I].Get();
            // The bag page borrows the table as its backdrop.
            if(Die->bHiddenInGame!=Floor.bBag) Die->SetHiddenInGame(Floor.bBag);
            if(T.TurnAt[I]<0) continue;
            const float A=FMath::Clamp((Time-T.TurnAt[I])/TurnSpan,0.f,1.f);
            Die->SetWorldLocationAndRotation(T.Rest[I].GetLocation()+FVector(0,0,1.25*FMath::Sin(A*PI)),
                FQuat::Slerp(T.Rest[I].GetRotation(),T.Turn[I],FMath::SmoothStep(0.f,1.f,A)).GetNormalized(),false,nullptr,ETeleportType::TeleportPhysics);
            if(A>=1.f){T.TurnAt[I]=-1; Knock(Die,true,.24f);}
        }
        const bool Open=!Floor.bBag && !Floor.bGear && !bHelp && R.PendingGear<0;
        const int32 Over=Open?PointedDie(FTrialThrow::Count):INDEX_NONE;
        T.Hover=Over>=0 && R.OptionFor(FFloorRoute::EAction::Keep,Over,0)>=0?Over:INDEX_NONE;
        SyncTrialGlows();
        return;
    }
    SyncTrialGlows();
    const float Age=Time-T.Start;
    if(T.bHand){
        const double A=FMath::Min(Age/LiftSpan,1.f), Ease=A*A*(3-2*A);
        for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
            FVector At=FMath::Lerp(T.Rest[I].GetLocation(),TrialHand(I),Ease);
            At.Z+=1.65*FMath::Sin(A*PI);
            Heap[I]->SetWorldLocationAndRotation(At,FQuat(FVector(1,.4,.7).GetSafeNormal(),Ease*(1.6+.19*I))*T.Rest[I].GetRotation(),
                false,nullptr,ETeleportType::TeleportPhysics);
        }
        if(A<1.) return;
        for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)) TossTrial(I,true);
        T.bHand=false;
        T.Start=Time;
        T.Calm=0;
        return;
    }
    bool Quiet=true;
    for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Loose&(1<<I))
        Quiet&=Heap[I]->GetPhysicsLinearVelocity().Size()<=.94 && Heap[I]->GetPhysicsAngularVelocityInRadians().Size()<=.65;
    if(!Quiet) T.Calm=0;
    else if(!T.Calm) T.Calm=Time;
    if((!T.Calm || Time-T.Calm<.18f || Age<.36f) && Age<3.f) return;
    for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Loose&(1<<I)){
        auto* Die=Heap[I].Get();
        double Flat=0;
        T.Side[I]=Up(Die->GetComponentQuat(),Flat)-1;
        const FVector At=Die->GetComponentLocation();
        if(Flat<.995 || At.Z>1.07 || At.Z<.70 || FMath::Abs(At.X)>12.8 || FMath::Abs(At.Y)>18.9 ||
           Die->GetPhysicsLinearVelocity().Size()>1.6 || Die->GetPhysicsAngularVelocityInRadians().Size()>.85){
            TossTrial(I,false); // Cocked, stacked or off the table.
            continue;
        }
        Die->SetSimulatePhysics(false);
        T.Loose&=~(1<<I);
    }
    T.Calm=0;
    if(T.Loose){T.Start=Time;return;}
    auto Rolled=T.Before;
    for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
        const FFloorDie Die=R.TrialDie(I);
        const int32 Raw=Die.Faces[T.Side[I]]-'0';
        Rolled[I]=T.bFinal?Die.RerollValue(T.Before[I],Raw):Raw;
        int32 Side=0;
        if(Rolled[I]!=Raw && Die.Faces.FindChar(TCHAR('0'+Rolled[I]),Side)){
            // The rule forces a face. Roll the same die over to it.
            T.Rest[I]=Heap[I]->GetComponentTransform();
            const FQuat Now=T.Rest[I].GetRotation();
            T.Turn[I]=(FQuat::FindBetweenNormals(Now.RotateVector(Faces[Side]),FVector::UpVector)*Now).GetNormalized();
            T.TurnAt[I]=Time+.10f;
        }
    }
    R.LandTrial(Rolled,T.bFinal);
    T.Laid=Rolled;
    T.Mask=0;
    T.Scored=Time;
    Floor.View=FDieDisplay{};
    Floor.Hits.Reset();
    const FHand Hand(Rolled);
    UE_LOG(LogTemp,Display,TEXT("TRIAL: landed %d%d%d%d%d score=%d final=%d after %.2f"),
        Rolled[0],Rolled[1],Rolled[2],Rolled[3],Rolled[4],Hand.Damage(),int32(T.bFinal),Age);
}
