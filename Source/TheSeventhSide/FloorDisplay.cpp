#include "DiveWater.h"
#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

using namespace DiceTable;

namespace DiceTable::DieCraft {void Inlay(Surface& Pips,Surface& Rim,const FString& Numbers,int32 Kind);}

void AAfterHoursMode::DressDeskDie(UProceduralMeshComponent* Mesh,const FFloorDie& Die)
{
    // Legacy plain dice use PaintPips, whose layout stops at six.
    bool Number=false;
    if(!Die.Kind) for(TCHAR C:Die.Faces) Number|=C>'6';
    if(Number){
        DressDie(Mesh,TEXT("123456"),0,EDieGlaze::Neutral,FString());
        Surface Ink,Rim;
        DieCraft::Inlay(Ink,Rim,Die.Faces,0);
        Ink.Build(Mesh,1,TEXT("Black"));
    }else DressDie(Mesh,Die.Faces,Die.Kind,EDieGlaze::Neutral,FString());
    if(Die.Kind==101) UDiveWater::SetVariant(Mesh,Die.Liquid);
}

// Reuse the actual inlay triangles. This works for both recessed dots and
// engraved numbers and never changes the material of the five other faces.
void AAfterHoursMode::MarkFace(int32 Index,int32 Side,bool Preview)
{
    auto* Mesh=DisplayDice[Index].Get();
    const auto* Ink=Mesh->GetProcMeshSection(1);
    if(!Ink || Side<0 || Side>=6) return;
    FProcMeshSection Lit;
    const FVector N=Faces[Side];
    for(int32 J=0;J+2<Ink->ProcIndexBuffer.Num();J+=3){
        const auto& First=Ink->ProcVertexBuffer[Ink->ProcIndexBuffer[J]];
        if(First.Position.Dot(N)<Half-.03) continue;
        for(int32 K=0;K<3;++K){
            auto Vertex=Ink->ProcVertexBuffer[Ink->ProcIndexBuffer[J+K]];
            Vertex.Position+=N*.006;
            Lit.SectionLocalBox+=Vertex.Position;
            Lit.ProcIndexBuffer.Add(Lit.ProcVertexBuffer.Add(Vertex));
        }
    }
    Mesh->SetProcMeshSection(5,Lit);
    Mesh->SetMaterial(5,DieFinish(Preview?TEXT("SetGilt"):TEXT("SetBronze"),false));
}

void AAfterHoursMode::MagnetFace(int32 Index,int32 Side,bool SnapToFace)
{
    auto& V=Floor.View;
    auto& Desk=Floor.Desk;
    const auto& R=Floor.Route;
    const bool Pair=Floor.Screen()==EDesk::Swap;
    if(Index<0 || Index>int32(Pair)) return;
    const auto& Die=R.Bag[Index?R.Partner():R.Subject()];
    const FQuat Now=V.Rotation[Index];
    const FVector Toward=V.Sight[Index].IsNearlyZero()?-Cam->GetActorForwardVector():V.Sight[Index];
    if(Side<0){
        double Best=-2.;
        for(int32 K=0;K<6;++K){
            const double Dot=Now.RotateVector(Faces[K]).Dot(Toward);
            if(Dot>Best){Best=Dot;Side=K;}
        }
    }
    if(!Die.Faces.IsValidIndex(Side)) return;
    if(Desk.Physical[Index]!=Side){
        if(Desk.Physical[Index]>=0) Chime(392.f+Index*47.f,.038f);
        Desk.Physical[Index]=Side;
        (Index?Desk.Want:Desk.Face)=FFloorRoute::FirstFace(Die.Faces,Side);
        if(!Pair) Desk.Want=INDEX_NONE;
    }
    if(!SnapToFace) return;
    const FVector N=Faces[Side];
    V.Goal[Index]=(FQuat::FindBetweenNormals(Now.RotateVector(N),Toward)*Now).GetNormalized();
    if(Die.Faces[Side]>'6'){
        const FVector U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
        V.Goal[Index]=FRotationMatrix::MakeFromXZ(Toward,Cam->GetActorUpVector()).ToQuat()*
            FRotationMatrix::MakeFromXZ(N,U).ToQuat().Inverse();
    }
    V.bTurning[Index]=true;
}

void AAfterHoursMode::StepFace(int32 Index,int32 Horizontal,int32 Vertical)
{
    auto& V=Floor.View;
    const FQuat Pose=V.bTurning[Index]?V.Goal[Index]:V.Rotation[Index];
    const FVector Axis=Cam->GetActorRightVector()*Horizontal+Cam->GetActorUpVector()*Vertical;
    int32 Side=INDEX_NONE;
    double Best=-2;
    for(int32 J=0;J<6;++J){
        const int32 Old=Floor.Desk.Physical[Index];
        if(Old>=0 && FMath::Abs(Faces[Old].Dot(Faces[J]))>.5) continue;
        const double Score=Axis.Dot(Pose.RotateVector(Faces[J]));
        if(Score>Best){Best=Score;Side=J;}
    }
    V.Spin[Index]=FVector2D::ZeroVector;
    MagnetFace(Index,Side,true);
}

void AAfterHoursMode::OpenDie(int32 Slot)
{
    if(!Floor.Route.bCombat || bRivalRack || bRolling || bHold || Duel.Step!=EStep::Player ||
       !Floor.Hand.Slots.IsValidIndex(Slot)) return;
    bHide=false;
    Floor.Hits.Reset();
    Floor.View=FDieDisplay{};
    Floor.View.Slot=Slot;
    Floor.View.Opened=Time;
    Floor.View.Rotation[0]=Dice[Slot]->GetComponentQuat();
    // Keep the whole rack frozen in place. No other die should show
    // through the face strip or the description during inspection.
    for(auto& Die:Dice) Die->SetHiddenInGame(true);
    Chime(392.f,.06f);
    UE_LOG(LogTemp,Display,TEXT("DISPLAY: inspect slot %d roll %d value %d"),Slot,Duel.Rolls,Values[Slot]);
}

void AAfterHoursMode::CloseDie()
{
    if(!Dice.IsValidIndex(Floor.View.Slot)) return;
    // The rack has more bodies than the hand has dice. The spare ones stay away.
    for(int32 I=0;I<TableCount();++I) Dice[I]->SetHiddenInGame(false);
    Floor.View=FDieDisplay{};
    Floor.Hits.Reset();
    Chime(293.66f,.05f);
}

void AAfterHoursMode::RotateDisplay(int32 Index,FVector2D Motion)
{
    if(Index<0 || Index>=FDieDisplay::Max || Motion.IsNearlyZero()) return;
    auto& Pose=Floor.Menu==FFloorPlay::EMenu::Atlas?Floor.Atlas.Pose:Floor.View.Rotation[Index];
    const FQuat Across(Cam->GetActorUpVector(),-Motion.X*.011);
    const FQuat Down(Cam->GetActorRightVector(),-Motion.Y*.011);
    Pose=(Down*Across*Pose).GetNormalized();
    const auto Screen=Floor.Screen();
    if(Screen==EDesk::Carve || Screen==EDesk::Swap){
        auto& V=Floor.View;
        V.bTurning[Index]=false;
        V.Active=Index;
        MagnetFace(Index,INDEX_NONE,false);
    }else if(Screen==EDesk::Offer && Floor.AtCounter() && Index<3) RoomView.Stock[Index].bHeld=true;
}

int32 AAfterHoursMode::DisplayUnderPointer() const
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    int32 W,H;
    PC->GetViewportSize(W,H);
    const FLayout L(W,H);
    if(Floor.View.Slot>=0)
        return L.Contains(Pointer,L.X-230*L.S,L.Y-20*L.S,500,520)?0:INDEX_NONE;
    const EDesk Screen=Floor.Screen();
    // Trial dice show their result and are only held or released.
    if(Screen==EDesk::Offer && Floor.AtCounter()){
        for(const auto& Hit:Floor.Hits) if(Hit.Action==EFloorAction::DeskPick && Hit.Contains(Pointer))
            for(int32 J=0;J<3;++J) if(StockOption(J)==Hit.Arg) return J;
        return INDEX_NONE;
    }
    if(Screen==EDesk::None || Screen==EDesk::Trial) return INDEX_NONE;
    const int32 Count=Screen==EDesk::Bag?1:Floor.StageCount();
    for(int32 I=0;I<Count;I++){
        const auto S=Floor.Stage(I);
        const bool Column=Screen==EDesk::Offer;
        const float Y=Column?-38:S.At.Y-450;
        if(L.Contains(Pointer,L.X+S.At.X*L.S,L.Y+Y*L.S,Column?316:S.Size*1.6f,Column?548:S.Size*1.6f)) return I;
    }
    return INDEX_NONE;
}

void AAfterHoursMode::UpdateDisplay(APlayerController* PC,float Dt)
{
    auto& V=Floor.View;
    auto& Atlas=Floor.Atlas;
    const bool Browse=Floor.bSelecting && Floor.Menu==FFloorPlay::EMenu::Atlas;
    const bool Inspect=V.Slot>=0;
    const EDesk Screen=Browse || Inspect || bHelp?EDesk::None:Floor.Screen();
    const bool Magnet=Screen==EDesk::Carve || Screen==EDesk::Swap;
    const int32 Count=Browse?Atlas.PerPage+1:Inspect?1:Screen==EDesk::None?0:Floor.StageCount();
    // A release runs back to the physical body. Keep this pose outside
    // Floor.View, which a change of choices intentionally clears.
    for(int32 I=Count;I<DisplayDice.Num();I++){
        auto* Mesh=DisplayDice[I].Get();
        if(I<2){
            auto& Return=Returning[I];
            if(HeldDisplay[I]>=0 && !Mesh->bHiddenInGame){
                Return={HeldDisplay[I],Mesh->GetComponentTransform(),0};
            }
            HeldDisplay[I]=INDEX_NONE;
            if(Return.BagIndex>=0 && Return.BagIndex<HeapOut && bHeapShown &&
               (Screen==EDesk::Pile || (RoomView.bInside && RoomView.Stop==0 && !Floor.Route.IsMap()))){
                auto* Target=Heap[Return.BagIndex].Get();
                Return.Age+=FMath::Min(Dt,1.f/30.f);
                const double T=FMath::SmoothStep(0.f,.25f,Return.Age);
                if(T<1.){
                    const auto& End=Target->GetComponentTransform();
                    FTransform Pose;
                    Pose.Blend(Return.From,End,T);
                    Pose.AddToTranslation(FVector::UpVector*(4.*T*(1.-T)));
                    Mesh->SetWorldTransform(Pose);
                    Target->SetHiddenInGame(true);
                    continue;
                }
            }
            Return.BagIndex=INDEX_NONE;
        }
        Mesh->SetHiddenInGame(true);
    }
    if(!Count) return;
    if(Magnet && RoomView.bInside && RoomView.Remaining>.07f){
        for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
        return;
    }
    int32 W,H;
    PC->GetViewportSize(W,H);
    if(!W || !H) return;
    const FLayout L(W,H);
    // Non-simulating copies share the gameplay mesh and pips. The settled body
    // stays at the original pose, invisible, until the inspection closes.
    const FVector Eye=Cam->GetActorLocation();
    const FVector Axis=Cam->GetActorForwardVector();
    const double Depth=Inspect || Browse?42.:Screen==EDesk::Bag?26.:Magnet?38.:49.;
    const double Pixel=2.*Depth*FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5))/W;
    const double Unit=Pixel*L.S;
    auto ProjectToPlane=[&](double X,double Y){
        return Eye+Axis*Depth+Unit*(Cam->GetActorRightVector()*X+Cam->GetActorUpVector()*(450.-Y));
    };
    if(Magnet) for(int32 I=0;I<Count;++I){
        const FVector2D At=Floor.Stage(I).At;
        const FVector Sight=(Eye-ProjectToPlane(At.X,At.Y)).GetSafeNormal();
        const bool Moved=!V.Sight[I].Equals(Sight,.0002);
        V.Sight[I]=Sight;
        if(V.bShown && Moved && V.Drag!=I) MagnetFace(I,Floor.Desk.Physical[I],true);
    }
    if(!Browse && !V.bShown){
        V.bShown=true;
        V.Opened=Time;
        // Fill every slot. The pile and the bag add models while a screen is open.
        if(!Inspect) for(int32 I=0;I<FDieDisplay::Max;I++){
            V.Rotation[I]=Cam->GetActorQuat()*FQuat(FVector::RightVector,-.61)*
                FQuat(FVector::UpVector,-.72+(Screen==EDesk::Bag?0.:.19*(I-1)));
        }
        if(Magnet || Screen==EDesk::Pile) for(int32 I=0;I<Count;++I){
            const int32 BagIndex=Magnet?(I?Floor.Route.Partner():Floor.Route.Subject()):Floor.PickedBag();
            if(Magnet && I==Count-1 && HeldDisplay[0]>=0 && !DisplayDice.IsEmpty() && !DisplayDice[0]->bHiddenInGame){
                V.Arrival[I]=DisplayDice[0]->GetComponentTransform();
                V.bArriving[I]=true;
            }else if(BagIndex>=0 && BagIndex<HeapOut && bHeapShown){
                V.Arrival[I]=Heap[BagIndex]->GetComponentTransform();
                V.bArriving[I]=true;
            }
            if(V.bArriving[I]) V.Rotation[I]=V.Arrival[I].GetRotation();
            if(Magnet) MagnetFace(I,Floor.Desk.Physical[I],true);
        }
        if(Screen==EDesk::Trial) for(int32 I=0;I<Count;I++){
            const FString Print=Floor.Stage(I).Die.Faces;
            const TCHAR Value=TCHAR('0'+Floor.Route.TrialValues()[I]);
            int32 Side=TrialThrow.Side[I];
            if(!Print.IsValidIndex(Side) || Print[Side]!=Value) Print.FindChar(Value,Side);
            const bool Lifted=(TrialThrow.Fresh&(1<<I)) && Heap.IsValidIndex(I);
            if(Lifted){
                V.Arrival[I]=Heap[I]->GetComponentTransform();
                V.Rotation[I]=V.Arrival[I].GetRotation();
                V.bArriving[I]=true;
            }
            TurnDisplay(I,Side);
            if(!Lifted){
                V.Rotation[I]=V.Goal[I];
                V.bTurning[I]=false;
            }
        }
        if(Screen==EDesk::Trial && !TrialThrow.Mask) TrialThrow.Fresh=0;
    }
    if(!Browse){
        V.Hover=V.Drag>=0?V.Drag:DisplayUnderPointer();
        if(V.Focus>=0) V.Hover=V.Focus;
    }
    int32 Budget=4;
    for(int32 I=0;I<Count;I++){
        if(Screen==EDesk::Bag && V.Faces[I].IsEmpty() && Budget--<=0){
            if(DisplayDice.IsValidIndex(I)) DisplayDice[I]->SetHiddenInGame(true);
            continue;
        }
        if(DisplayDice.Num()<=I){
            auto* A=GetWorld()->SpawnActor<AActor>();
            UProceduralMeshComponent* Mesh=NewObject<UProceduralMeshComponent>(A);
            A->SetRootComponent(Mesh);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->RegisterComponent();
            Model(Mesh);
            DisplayDice.Add(Mesh);
        }
        auto* Mesh=DisplayDice[I].Get();
        if(Screen==EDesk::Trial && (TrialThrow.Mask&(1<<I))){
            Mesh->SetHiddenInGame(true); // Still rolling on the felt.
            continue;
        }
        if(I<2){
            Returning[I].BagIndex=INDEX_NONE;
            HeldDisplay[I]=Magnet?(I?Floor.Route.Partner():Floor.Route.Subject()):
                Screen==EDesk::Pile?Floor.PickedBag():INDEX_NONE;
        }
        if(!Magnet && Mesh->GetNumSections()>5 && !Mesh->GetProcMeshSection(5)->ProcIndexBuffer.IsEmpty())
            Mesh->ClearMeshSection(5);
        if(Browse){
            const int32 Cell=I-1;
            const int32 Idx=I==0?Atlas.Cursor:Atlas.Page()*Atlas.PerPage+Cell;
            const int32 Kind=Atlas.KindAt(Idx);
            if(Kind<0){Mesh->SetHiddenInGame(true);continue;}
            if(Atlas.Rendered[I]!=Kind+1){
                DressDie(Mesh,FFloorDie(Kind).Faces,Kind,EDieGlaze::Neutral,FString());
                Atlas.Rendered[I]=Kind+1;
            }
            FQuat Pose=Atlas.Pose;
            double X=-229.,Y=390.,Size=220.;
            if(I!=0){
                const float AimFocus=Atlas.Hover==Cell?1.f:Idx==Atlas.Cursor?.78f:0.f;
                const float Lift=Atlas.Focus[Cell]=FMath::FInterpTo(Atlas.Focus[Cell],AimFocus,Dt,16.f);
                X=Atlas.StripX(Cell);
                Y=653.-11.*Lift;
                Size=51.+9.*Lift;
                Pose=Cam->GetActorQuat()*FQuat(FVector::RightVector,-.55)*FQuat(FVector::UpVector,-.71+.18*Lift);
            }
            const FVector World=ProjectToPlane(X,Y);
            Mesh->SetWorldTransform(FTransform(Pose,World,FVector(Size*Unit/(Half*2))));
            Mesh->SetHiddenInGame(false);
            continue;
        }
        if(Magnet && !Floor.Act.On() && V.Drag!=I && !V.Spin[I].IsNearlyZero()){
            const double Decay=FMath::Exp(-22.*Dt);
            RotateDisplay(I,V.Spin[I]*((1.-Decay)/22.));
            V.Spin[I]*=Decay;
            if(V.Spin[I].SizeSquared()<225.) V.Spin[I]=FVector2D::ZeroVector;
            MagnetFace(I,INDEX_NONE,true);
        }
        const FStageDie Show=Inspect?FStageDie{Floor.Route.Bag[Floor.Hand.Slots[V.Slot]],{-230,430},227}:Floor.Stage(I);
        const FFloorDie& Die=Show.Die;
        const bool Changed=V.Faces[I]!=Die.Faces || V.Kinds[I]!=Die.Kind;
        if(Changed){
            const EDieGlaze Glaze=!Inspect?EDieGlaze::Neutral:
                Floor.Hand.Guard(Floor.Route.Bag,V.Slot)?EDieGlaze::Defense:EDieGlaze::Attack;
            if(Inspect){
                DressDie(Mesh,Die.Faces,Die.Kind,Glaze,FString());
                if(Die.Kind==101) UDiveWater::SetVariant(Mesh,Die.Liquid);
            }else DressDeskDie(Mesh,Die);
            V.Built[I]=Time;
            V.Faces[I]=Die.Faces;
            V.Kinds[I]=Die.Kind;
            UE_LOG(LogTemp,Display,TEXT("DISPLAY: model %d faces %s kind=%d"),I,*Die.Faces,Die.Kind);
        }
        if(Magnet){
            const bool Preview=Floor.CanConfirm();
            const int32 Side=Floor.Desk.Physical[I];
            if(Changed || V.Marked[I]!=Side || V.bPreview[I]!=Preview){
                MarkFace(I,Side,Preview);
                V.Marked[I]=Side;
                V.bPreview[I]=Preview;
            }
        }
        if(V.bTurning[I] && V.Drag!=I){
            V.Rotation[I]=FQuat::Slerp(V.Rotation[I],V.Goal[I],1.-FMath::Exp(-11.*Dt)).GetNormalized();
            if(V.Rotation[I].AngularDistance(V.Goal[I])<.004) V.bTurning[I]=false;
        }
        float Highlight=V.Hover==I?1.f:0.f;
        if(Screen==EDesk::Offer) Highlight=Floor.Desk.Pick==3*Floor.Page+I?1.f:.4f*Highlight;
        else if(Screen==EDesk::Trial) Highlight=Floor.Route.TrialHeld(I)?1.f:0.f;
        else if(Screen==EDesk::Bag) Highlight=I && Floor.BagLook==Floor.Page*FFloorPlay::BagPage+I-1?1.f:0.f;
        else if(Screen!=EDesk::None) Highlight=0;
        V.Glow[I]+=(Highlight-V.Glow[I])*(1.f-FMath::Exp(-16.f*Dt));
        const float Lift=V.Glow[I];
        const double Rise=Inspect?0.:Screen==EDesk::Trial?46.:.09*Show.Size;
        FVector Position=ProjectToPlane(Show.At.X,Show.At.Y-Rise*Lift);
        double Scale=Show.Size*(1+(Inspect?0:Screen==EDesk::Bag?.24:.13)*Lift)*Unit/(Half*2);
        if(Screen==EDesk::Bag){
            const float RiseIn=FMath::SmoothStep(0.f,.17f,Time-V.Built[I]);
            Position-=Cam->GetActorUpVector()*((1.-RiseIn)*.7);
            Scale*=.75+.25*RiseIn;
        }else if(I<5 && V.bArriving[I] && (!Floor.Act.On() || Time>V.Opened)){
            const double T=FMath::SmoothStep(0.f,Magnet || Screen==EDesk::Trial?.38f:.24f,Time-V.Opened);
            Position=FMath::Lerp(V.Arrival[I].GetLocation(),Position,T)+Cam->GetActorUpVector()*(T*(1.-T)*4.);
            Scale=FMath::Lerp(V.Arrival[I].GetScale3D().X,Scale,T);
            V.bArriving[I]=T<1.;
        }else if(Inspect){
            const float T=FMath::SmoothStep(0.f,.18f,Time-V.Opened);
            Position=FMath::Lerp(Dice[V.Slot]->GetComponentLocation(),Position,double(T));
            Scale=FMath::Lerp(1.,Scale,double(T));
        }
        Mesh->SetWorldTransform(FTransform(V.Rotation[I],Position,FVector(Scale)));
        Mesh->SetHiddenInGame(false);
    }
}

void AAfterHoursMode::DisplayInput(APlayerController* PC,bool HasMouse)
{
    using A=EFloorAction;
    auto& V=Floor.View;
    const bool Inspect=V.Slot>=0;
    const EDesk Screen=Inspect?EDesk::None:Floor.Screen();
    const bool Magnet=Screen==EDesk::Carve || Screen==EDesk::Swap;
    auto Down=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Inspect){
        if((HasMouse && Down(EKeys::RightMouseButton)) || Down(EKeys::Escape) || Down(EKeys::Enter)){
            CloseDie();
            return;
        }
        if(Down(EKeys::SpaceBar) && Duel.Rolls==1){FloorAction(A::KeepDie);return;}
    }
    if(V.Drag>=0){
        if(!HasMouse || !PC->IsInputKeyDown(EKeys::LeftMouseButton) || Down(EKeys::Escape)){
            UE_LOG(LogTemp,Display,TEXT("DISPLAY: drag ended %d"),V.Drag);
            if(Magnet) MagnetFace(V.Drag,INDEX_NONE,true);
            V.Drag=INDEX_NONE;
        }else{
            int32 W,H;
            PC->GetViewportSize(W,H);
            const FVector2D Delta=(Pointer-V.Last)/FMath::Max(.4f,FLayout(W,H).S);
            RotateDisplay(V.Drag,Delta);
            if(Magnet){
                const double Step=FMath::Max(.001,double(GetWorld()->GetDeltaSeconds()));
                auto& Speed=V.Spin[V.Drag];
                Speed+=((Delta/Step).GetClampedToMaxSize(770.)-Speed)*(1.-FMath::Exp(-31.*Step));
            }
            V.Last=Pointer;
        }
        return;
    }
    if(HasMouse && !V.Last.Equals(Pointer,1.)){
        V.Focus=INDEX_NONE;
        V.Last=Pointer;
    }
    if(!Inspect && HasMouse && Down(EKeys::LeftMouseButton)){DeskPress();return;}
    if(HasMouse && Down(EKeys::LeftMouseButton)){
        for(const auto& Hit:Floor.Hits){
            if(Hit.Contains(Pointer)){
                FloorAction(Hit.Action,Hit.Arg);
                return;
            }
        }
        V.Drag=DisplayUnderPointer();
        V.Last=Pointer;
        V.Focus=INDEX_NONE;
        if(V.Drag<0 && Inspect) CloseDie();
        return;
    }
    if(Inspect) return;
    const bool Right=HasMouse && Down(EKeys::RightMouseButton);
    if(Down(EKeys::B) || Down(EKeys::Tab) || (Screen==EDesk::Bag && (Right || Down(EKeys::Escape)))){
        FloorAction(A::Bag);return;
    }
    if(Down(EKeys::F1)){FloorAction(A::Help);return;}
    if(Right){
        if(Screen==EDesk::Pile && Floor.Desk.Pick>=0){FloorAction(A::DeskPick,INDEX_NONE);return;}
        const int32 Back=Floor.Route.FindOption(FFloorRoute::EAction::Back);
        if(Back>=0 && Screen!=EDesk::Offer) FloorAction(A::Choose,Back);
        return;
    }
    if(Down(EKeys::Enter) || Down(EKeys::SpaceBar)){FloorAction(A::DeskConfirm);return;}
    if(Magnet){
        const int32 Side=V.Hover>=0?V.Hover:V.Active;
        const int32 X=Down(EKeys::Right) || Down(EKeys::MouseScrollDown)?1:
            Down(EKeys::Left) || Down(EKeys::MouseScrollUp)?-1:0;
        const int32 Y=Down(EKeys::Up)?1:Down(EKeys::Down)?-1:0;
        if(X || Y){V.Active=Side;StepFace(Side,X,Y);}
        return;
    }
    if(Screen==EDesk::Lounge){
        const auto Choice=Down(EKeys::One)?FFloorRoute::EAction::Rest:FFloorRoute::EAction::Upgrade;
        if(Down(EKeys::One) || Down(EKeys::Two)) FloorAction(A::Choose,Floor.Route.FindOption(Choice));
        return;
    }
    if(Down(EKeys::PageUp) || Down(EKeys::MouseScrollUp)){FloorAction(A::Page,-1);return;}
    if(Down(EKeys::PageDown) || Down(EKeys::MouseScrollDown)){FloorAction(A::Page,1);return;}
    if(Down(EKeys::Right) || Down(EKeys::Left)){
        const int32 Step=Down(EKeys::Right)?1:-1;
        if(Screen==EDesk::Offer){
            const int32 N=Floor.VisibleDice()+int32(Floor.AtCounter() && Floor.Route.FindOption(FFloorRoute::EAction::BuyGear)>=0),Base=3*Floor.Page;
            if(!N) return;
            FloorAction(A::DeskPick,Base+(Floor.Desk.Pick<Base?(Step>0?0:N-1):(Floor.Desk.Pick-Base+N+Step)%N));
        }else if(Screen==EDesk::Pile || Screen==EDesk::Bag){
            const int32 N=Floor.Route.Bag.Num(),Now=Screen==EDesk::Bag?Floor.BagLook:Floor.PickedBag();
            const int32 Next=Now<0?(Step>0?0:N-1):(Now+N+Step)%N;
            FloorAction(A::DeskPick,Next);
            if(Screen==EDesk::Bag) Floor.Page=Next/FFloorPlay::BagPage;
        }
        return;
    }
    if(Screen!=EDesk::Offer){
        // Trial dice answer to the same keys as the hand in a fight.
        if(Screen==EDesk::Trial) for(int32 I=0;I<5;++I){
            const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
            const int32 Option=Floor.Route.OptionFor(FFloorRoute::EAction::Keep,I,0);
            if(Down(Slots[I]) && Option>=0){FloorAction(A::Choose,Option);return;}
        }
        return;
    }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    for(int32 I=0;I<8;I++){
        if(Down(Keys[I])){
            if(I<Floor.VisibleDice() || (Floor.AtCounter() && Floor.Route.FindOption(FFloorRoute::EAction::BuyGear)==I))
                FloorAction(A::DeskPick,3*Floor.Page+I);
            else if(!Floor.Trophy()) FloorAction(A::Choose,Floor.ChoiceAt(I));
            return;
        }
    }
}
