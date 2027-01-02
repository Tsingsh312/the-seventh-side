#include "DiveWater.h"
#include "Camera/CameraActor.h"
#include "AfterHoursMode.h"
#include "TableSound.h"
#include "DiceGeometry.h"

void AAfterHoursMode::Paint(int32 Slot,const FString& Numbers)
{
    using namespace DiceTable;
    EDieGlaze Glaze=EDieGlaze::Neutral;
    int32 Kind=0;
    if(bFloor && !bRivalRack && Floor.Hand.Slots.IsValidIndex(Slot)){
        Glaze=Floor.Hand.Guard(Floor.Route.Bag,Slot)?EDieGlaze::Defense:EDieGlaze::Attack;
        Kind=Floor.Route.Bag[Floor.Hand.Slots[Slot]].Kind;
    }else if(bFloor && bRivalRack){
        Kind=Floor.Route.EnemyLook(Slot);
    }
    if(DressDie(Dice[Slot],Numbers,Kind,Glaze,Prints[Slot])) Prints[Slot]=Numbers;
    // Keep the physics face index for rethrows and old saves, hide only the inlay.
    const bool Blank=bFloor && !bRivalRack && Floor.Hand.Slots.IsValidIndex(Slot) &&
        Floor.Route.Bag[Floor.Hand.Slots[Slot]].bCursedLocked;
    for(int32 Section:{1,2}) if(Dice[Slot]->GetProcMeshSection(Section)) Dice[Slot]->SetMeshSectionVisible(Section,!Blank);
    if(Kind==101) UDiveWater::SetVariant(Dice[Slot],Floor.Route.Bag[Floor.Hand.Slots[Slot]].Liquid);
}

void AAfterHoursMode::TurnOver(int32 Slot,int32 Side,int32 Was,int32 Now,float Delay)
{
    auto& T=Turns[Slot];
    if(T.bOn && !T.bDone) Dice[Slot]->SetWorldLocationAndRotation(T.At,T.To,false,nullptr,ETeleportType::TeleportPhysics);
    T=FTurnOver{};
    T.From=Dice[Slot]->GetComponentQuat();
    T.To=(FQuat::FindBetweenNormals(T.From.RotateVector(DiceTable::Faces[Side]),FVector::UpVector)*T.From).GetNormalized();
    T.At=Dice[Slot]->GetComponentLocation();
    T.Delay=Delay;
    T.Was=Was; T.Now=Now;
    T.bOn=true;
}

void AAfterHoursMode::TickTurns(float Dt)
{
    for(int32 I=0;I<RackSize;++I){
        auto& T=Turns[I];
        if(!T.bOn) continue;
        T.Age+=Dt;
        if(!T.bDone){
            const float A=FMath::Clamp((T.Age-T.Delay)/FTurnOver::Span,0.f,1.f);
            // High enough for a corner to pass over the felt.
            Dice[I]->SetWorldLocationAndRotation(T.At+FVector(0,0,1.25*FMath::Sin(A*PI)),
                FQuat::Slerp(T.From,T.To,FMath::SmoothStep(0.f,1.f,A)).GetNormalized(),false,nullptr,ETeleportType::TeleportPhysics);
            if(A>=1.f){T.bDone=true; Knock(Dice[I],true,.24f);}
        }
        if(T.Age>T.Delay+FTurnOver::Span+FTurnOver::Hold) T.bOn=false;
    }
}

// Anything about to pick up or move the dice needs their final pose first.
void AAfterHoursMode::SettleTurns()
{
    for(int32 I=0;I<RackSize;++I){
        auto& T=Turns[I];
        if(T.bOn && !T.bDone) Dice[I]->SetWorldLocationAndRotation(T.At,T.To,false,nullptr,ETeleportType::TeleportPhysics);
        T.bOn=false;
    }
}

void AAfterHoursMode::ShowFaces(int32 Key,int32 Slot,const FString& Before,TConstArrayView<DiceTable::FFaceShift> Shifts,
                               float Age,float Step,float Back,float Rise)
{
    if(Shifts.IsEmpty() || !Dice.IsValidIndex(Slot)) return;
    auto* Die=Dice[Slot].Get();
    if(FaceShow.Key!=Key || FaceShow.Slot!=Slot){
        FaceShow.Key=Key; FaceShow.Slot=Slot; FaceShow.Cut=0;
        FaceShow.Base=Die->GetComponentTransform();
    }
    // Square to the camera with the numeral upright, then a slight lean so the
    // die still reads as a solid.
    const FVector Eye=-Cam->GetActorForwardVector(), Up=Cam->GetActorUpVector();
    const FQuat Lean=FQuat(Cam->GetActorRightVector(),.20)*FQuat(Up,.24);
    auto Facing=[&](int32 Side){
        const FVector N=DiceTable::Faces[Side], U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
        return (Lean*FRotationMatrix::MakeFromXZ(Eye,Up).ToQuat()*FRotationMatrix::MakeFromXZ(N,U).ToQuat().Inverse()).GetNormalized();
    };
    const int32 K=FMath::Clamp(int32(Age/Step),0,Shifts.Num()-1);
    const float Local=Age-K*Step;
    const FQuat From=K?Facing(Shifts[K-1].Side):FaceShow.Base.GetRotation();
    FQuat Pose=FQuat::Slerp(From,Facing(Shifts[K].Side),FMath::SmoothStep(0.f,FFaceShow::TurnTime(Step),Local));
    float Lift=FMath::SmoothStep(0.f,.24f,Age);
    if(Back>0){
        const float Home=FMath::SmoothStep(Back-.24f,Back,Age);
        Pose=FQuat::Slerp(Pose,FaceShow.Base.GetRotation(),Home);
        Lift*=1-Home;
    }
    Die->SetWorldLocationAndRotation(FaceShow.Base.GetLocation()+FVector(0,0,Rise*Lift),Pose.GetNormalized(),
        false,nullptr,ETeleportType::TeleportPhysics);
    const int32 Cut=K+int32(Local>=FFaceShow::CutTime(Step));
    if(Cut<=FaceShow.Cut) return;
    FaceShow.Cut=Cut;
    FString Print=Before;
    for(int32 I=0;I<Cut;++I) Print[Shifts[I].Side]=TCHAR('0'+Shifts[I].Now);
    Paint(Slot,Print);
    // A levelling die reads its new number out. Liquid only bubbles.
    if(Key>=100) PlayClip(DiceTable::Sound::Chirp,.15f,FMath::Pow(2.f,FMath::Min(Shifts[Cut-1].Now,18)/24.f));
    else PlayClip(DiceTable::Sound::Bubble,.17f,1.f+.11f*(Cut-1));
    UE_LOG(LogTemp,Display,TEXT("FACE: slot=%d side=%d %d -> %d"),Slot,Shifts[Cut-1].Side,Shifts[Cut-1].Was,Shifts[Cut-1].Now);
}

void AAfterHoursMode::StowRack()
{
    for(auto& T:Turns) T.bOn=false;
    Tosses.Reset();
    FaceShow=FFaceShow{};
    auto Hide=[](const TArray<TObjectPtr<UProceduralMeshComponent>>& Rack){
        for(const auto& Die:Rack){
            Die->SetSimulatePhysics(false);
            Die->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Die->SetHiddenInGame(true);
        }
    };
    Hide(Dice);
    Hide(OtherDice);
    Hover=INDEX_NONE;
}

void AAfterHoursMode::SetRack(bool Rival)
{
    check(bFloor && Dice.Num()==RackSize && OtherDice.Num()==RackSize);
    StowRack();
    if(bRivalRack!=Rival){
        // Keep the face cache with the mesh it describes, including modified dice.
        Swap(Dice,OtherDice);
        for(int32 I=0;I<RackSize;++I) Swap(Prints[I],OtherPrints[I]);
        bRivalRack=Rival;
    }
}

void AAfterHoursMode::PrepareRack()
{
    check(bFloor && !bRolling && !bHold);
    check(bRivalRack || !Floor.Hand.Slots.IsEmpty());
    const auto& Route=Floor.Route;
    const double Side=bRivalRack?1.:-1.;
    // The poses only display the upcoming dice. The throw still determines every result.
    static constexpr int32 Tops[]={2,4,0,5,3};
    const int32 Count=TableCount();
    const double Pitch=FMath::Min(4.65,30./FMath::Max(1,Count-1));
    for(int32 I=0;I<Count;++I){
        auto* Die=Dice[I].Get();
        Paint(I,bRivalRack?Route.EnemyFaces(I):Route.Bag[Floor.Hand.Slots[I]].Faces);
        const FQuat Pose=FQuat(FVector::UpVector,.06*FMath::Sin(I*2.7))*
            FQuat::FindBetweenNormals(DiceTable::Faces[Tops[I%UE_ARRAY_COUNT(Tops)]],FVector::UpVector);
        const FTransform Ready(Pose,FVector(Side*9.15,(I-.5*(Count-1))*Pitch,DiceTable::Half+.006));
        Die->SetWorldTransform(Ready,false,nullptr,ETeleportType::TeleportPhysics);
        Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Die->SetHiddenInGame(false);
    }
    UE_LOG(LogTemp,Display,TEXT("RACK: %s ready first=%s"),
        bRivalRack?TEXT("rival"):TEXT("player"),*Dice[0]->GetOwner()->GetName());
}

void AAfterHoursMode::SetRackLift(float Alpha)
{
    const double T=FMath::Clamp(double(Alpha),0.,1.);
    const double Side=bRivalRack?1.:-1.;
    // First lift clear of the lip. Then move the whole hand out toward its owner.
    // One common translation preserves separation, even for touching or crossed slots.
    const double Lift=FMath::SmoothStep(0.,.44,T);
    const double Slide=FMath::Clamp((T-.20)/.80,0.,1.);
    const FVector Delta(Side*36.*Slide*Slide,0.,4.6*Lift+1.2*Slide);
    SettleTurns();
    Hover=INDEX_NONE;
    for(int32 I=0;I<TableCount();++I){
        auto* Die=Dice[I].Get();
        // Rest is unused between the final landing and the next gather. Snapshot
        // even when a slow frame skips alpha zero. Never integrate frame deltas.
        if(Die->GetCollisionEnabled()!=ECollisionEnabled::NoCollision){
            Rest[I]=Die->GetComponentTransform();
            Die->SetSimulatePhysics(false);
            Die->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        Die->SetWorldLocation(Rest[I].GetLocation()+Delta,false,nullptr,ETeleportType::TeleportPhysics);
        if(T>=1.) Die->SetHiddenInGame(true);
    }
}
