#include "AfterHoursMode.h"
#include "Camera/CameraActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/ConvexHull2d.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Build only the rim, so glass dice can show the liquid inside. Hull indices
// identify the vertices on the visible outline of the actual rounded mesh.
void BuildDieRim(UProceduralMeshComponent* Glow,UProceduralMeshComponent* Die,
                 const FVector& Camera,double Width)
{
    const FVector Eye=Die->GetComponentTransform().InverseTransformPosition(Camera);
    const double Distance=Eye.Size();
    const FVector Z=Eye/Distance;
    const FVector X=(FMath::Abs(Z.Z)>.9?FVector::ForwardVector:FVector::UpVector).Cross(Z).GetSafeNormal();
    const FVector Y=Z.Cross(X);
    TArray<FVector2D> Points;
    // The cage, frame and fittings can define the silhouette of a relic.
    // Pips and the sloshing liquid never extend past the outer casing.
    TArray<FVector> Positions;
    for(int32 Part:{0,3,4}){
        const auto* Section=Die->GetProcMeshSection(Part);
        if(!Section || !Section->bSectionVisible) continue;
        for(const auto& Vertex:Section->ProcVertexBuffer){
            Positions.Add(Vertex.Position);
        }
    }
    if(Positions.Num()<3) return;
    Points.Reserve(Positions.Num());
    for(const FVector& P:Positions)
        Points.Add(FVector2D(P.Dot(X),P.Dot(Y))*(Distance/(Distance-P.Dot(Z))));
    TArray<int32> Loop;
    ConvexHull2D::ComputeConvexHull(Points,Loop);
    const int32 Count=Loop.Num();
    auto Outward=[&](int32 I){
        const FVector2D D=Points[Loop[(I+1)%Count]]-Points[Loop[I]];
        return FVector2D(D.Y,-D.X).GetSafeNormal(1.e-18);
    };

    FProcMeshSection Rim;
    Rim.ProcVertexBuffer.Reserve(Count*2);
    Rim.ProcIndexBuffer.Reserve(Count*6);
    for(int32 I=0;I<Count;I++){
        const FVector2D A=Outward((I+Count-1)%Count), B=Outward(I);
        const FVector2D M=(A+B)/FMath::Max(.5,1.+FVector2D::DotProduct(A,B));
        const auto& P=Positions[Loop[I]];
        const FVector Offset=(X*M.X+Y*M.Y)*((Distance-P.Dot(Z))/Distance);
        for(double W:{0.,Width}){
            auto& V=Rim.ProcVertexBuffer.AddDefaulted_GetRef();
            // Preserve the depth of each bevel. A small bias along the ray
            // keeps the rim clear of the felt even at the near edge.
            V.Position=FMath::Lerp(P+Offset*W,Eye,.15/Distance);
            V.Normal=Z;
            V.Tangent=FProcMeshTangent(X,false);
            Rim.SectionLocalBox+=V.Position;
        }
        const uint32 J=2*I,K=2*((I+1)%Count);
        Rim.ProcIndexBuffer.Append({J,K+1,J+1,J,K,K+1});
    }
    Glow->SetProcMeshSection(0,Rim);
}

UProceduralMeshComponent* AttachGlow(UProceduralMeshComponent* Die,UMaterialInterface* Finish)
{
    auto* Glow=NewObject<UProceduralMeshComponent>(Die->GetOwner());
    Glow->SetupAttachment(Die);
    Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Glow->SetGenerateOverlapEvents(false);
    Glow->SetCanEverAffectNavigation(false);
    Glow->SetCastShadow(false);
    Glow->SetAffectDynamicIndirectLighting(false);
    Glow->SetAffectDistanceFieldLighting(false);
    Glow->SetVisibleInRayTracing(false);
    Glow->SetHiddenInGame(true);
    Glow->SetMaterial(0,UMaterialInstanceDynamic::Create(Finish,Glow));
    Glow->RegisterComponent();
    return Glow;
}
}

void AAfterHoursMode::CreateKeepGlows()
{
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Dream/M_KeepGlow.M_KeepGlow"));
    for(auto& Die:Dice) KeepGlows.Add(AttachGlow(Die,Finish));
    for(auto& Die:OtherDice) RivalGlows.Add(AttachGlow(Die,Finish));
}

// The practice dice wear the same rims as the hand in a fight.
void AAfterHoursMode::SyncTrialGlows()
{
    const auto& T=TrialThrow;
    while(TrialGlows.Num()<FTrialThrow::Count && Heap.IsValidIndex(TrialGlows.Num()))
        TrialGlows.Add(AttachGlow(Heap[TrialGlows.Num()],KeepGlows[0]->GetMaterial(0)->GetBaseMaterial()));
    for(int32 I=0;I<TrialGlows.Num();++I){
        const bool Here=!T.Laid.IsEmpty() && !Heap[I]->bHiddenInGame && !(T.Mask&(1<<I)) && T.TurnAt[I]<0;
        const bool Hot=T.Hover==I && !T.Mask, Kept=Floor.Route.TrialHeld(I) && !T.bFinal;
        const uint8 Mode=Here?(Hot?1:0)|(Kept?2:0):0;
        if(TrialGlowModes[I]==Mode) continue;
        TrialGlowModes[I]=Mode;
        TrialGlows[I]->SetHiddenInGame(!Mode);
        if(!Mode) continue;
        CastChecked<UMaterialInstanceDynamic>(TrialGlows[I]->GetMaterial(0))->SetVectorParameterValue(TEXT("Glow"),
            Kept?FLinearColor(36,36,36):FLinearColor(1.8f,2.35f,2.55f));
        BuildDieRim(TrialGlows[I],Heap[I],Cam->GetActorLocation(),Kept?(Hot?.098:.080):.052);
    }
}

// Slot 0 marks the picked die, slot 1 the one under the pointer. The bag has no
// fixed size, so the two outlines move between dice instead of one per die.
void AAfterHoursMode::SyncHeapGlows()
{
    if(HeapGlows.IsEmpty()){
        for(int32 N=0;N<2;++N){
            auto* Glow=NewObject<UProceduralMeshComponent>(Heap[0]->GetOwner());
            Glow->SetupAttachment(Heap[0]);
            Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Glow->SetCanEverAffectNavigation(false);
            Glow->SetCastShadow(false);
            Glow->SetHiddenInGame(true);
            auto* Finish=UMaterialInstanceDynamic::Create(KeepGlows[0]->GetMaterial(0)->GetBaseMaterial(),Glow);
            Finish->SetVectorParameterValue(TEXT("Glow"),N?FLinearColor(1.8f,2.35f,2.55f):FLinearColor(36,30,19));
            Glow->SetMaterial(0,Finish);
            Glow->RegisterComponent();
            HeapGlows.Add(Glow);
        }
    }
    const int32 Pick=bHeapShown?Floor.PickedBag():INDEX_NONE;
    for(int32 N=0;N<2;++N){
        int32 Want=N?(HeapHover==Pick?INDEX_NONE:HeapHover):Pick;
        if(!bHeapShown || Want<0 || Want>=HeapOut || Heap[Want]->bHiddenInGame) Want=INDEX_NONE;
        auto* Glow=HeapGlows[N].Get();
        if(Want<0){
            if(!Glow->bHiddenInGame) Glow->SetHiddenInGame(true);
            HeapGlowOf[N]=INDEX_NONE;
            continue;
        }
        auto* Die=Heap[Want].Get();
        const FTransform& Pose=Die->GetComponentTransform();
        if(HeapGlowOf[N]==Want && HeapGlowPose[N].Equals(Pose,.001)) continue;
        if(HeapGlowOf[N]!=Want) Glow->AttachToComponent(Die,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        HeapGlowOf[N]=Want;
        HeapGlowPose[N]=Pose;
        BuildDieRim(Glow,Die,Cam->GetActorLocation(),N?.055:.095);
        Glow->SetHiddenInGame(false);
    }
}

bool AAfterHoursMode::CanGlowHover() const
{
    if(bRolling || bHold || bDrawing || bDragPending || bHelp) return false;
    if(bFloor && (Floor.bPaused || !Floor.Route.bCombat || Floor.bGear || Floor.bBag || Floor.View.Slot>=0 ||
       Floor.Lesson.Active() || Floor.Route.PendingGear>=0)) return false;
    return !bDuel || Duel.Step==DiceTable::EStep::Opening || Duel.NpcSide() ||
           Duel.Step==DiceTable::EStep::Player;
}

void AAfterHoursMode::SyncKeepGlows()
{
    using namespace DiceTable;
    GlowHover=CanGlowHover()?Hover:INDEX_NONE;
    // Old single duels reuse one rack. The floor swaps the two physical racks.
    const bool Rival=bFloor?bRivalRack:bDuel && (Duel.NpcSide() || Duel.Step==EStep::Opening);
    const auto* Cue=bFloor && !Rival?Floor.Cue():nullptr;
    const bool Active=bFloor?Floor.Route.bCombat:!bDuel || Duel.NpcSide() || Duel.Step==EStep::Player || Duel.Step==EStep::Opening;
    for(int32 N=0;N<KeepGlows.Num()+RivalGlows.Num();N++){
        const int32 I=N%KeepGlows.Num();
        auto* Glow=(N<KeepGlows.Num()?KeepGlows:RivalGlows)[I].Get();
        auto* Die=Dice[I].Get();
        const bool Here=Active && Glow->GetAttachParent()==Die && !Die->bHiddenInGame && Die->IsCollisionEnabled();
        // LockNpc clears Keeps before the last enemy dice are collected.
        const bool Kept=bFloor && bCollectNpc?I<Floor.Route.EnemyDice() && (Floor.RivalKeep&(1<<I))!=0:!bDrawing && Keeps.Contains(I);
        const bool Hot=GlowHover==I;
        const bool Triggering=Cue && Cue->Slot==I;
        const uint8 Mode=Here && (Hot || Kept || Triggering)?(Hot?1:0)|(Kept?2:0)|(Rival?4:0)|(Triggering?8:0):0;
        if(GlowModes[N]==Mode) continue;
        GlowModes[N]=Mode;
        Glow->SetHiddenInGame(!Mode);
        if(!Mode) continue;

        const FLinearColor Held=Rival?FLinearColor(9.f,2.1f,.65f):FLinearColor(36,36,36);
        const FLinearColor Focus=Rival?FLinearColor(1.8f,.92f,.52f):FLinearColor(1.8f,2.35f,2.55f);
        auto* Material=CastChecked<UMaterialInstanceDynamic>(Glow->GetMaterial(0));
        Material->SetVectorParameterValue(TEXT("Glow"),Triggering?FLinearColor(44,44,44):Kept?Held:Focus);
        BuildDieRim(Glow,Die,Cam->GetActorLocation(),Triggering?.115:Kept?(Hot?.098:.080):.052);
    }
}
