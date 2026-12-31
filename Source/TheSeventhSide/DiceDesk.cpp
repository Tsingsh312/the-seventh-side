#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "DiveWater.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace DiceTable
{
int32 FFloorPlay::StageCount() const
{
    switch(Screen()){
    case EDesk::Offer: return AtCounter()?0:VisibleDice();
    case EDesk::Pile: return Route.Bag.IsValidIndex(PickedBag())?1:0;
    case EDesk::Carve: return 1;
    case EDesk::Swap: return 2;
    case EDesk::Bag: return 1+FMath::Clamp(Route.Bag.Num()-Page*BagPage,0,BagPage);
    default: return 0;
    }
}

FStageDie FFloorPlay::Stage(int32 Index) const
{
    const auto& R=Route;
    switch(Screen()){
    case EDesk::Offer: return {LootDie(Index),{ColumnX(Index,VisibleDice()),302},158};
    case EDesk::Pile: return {R.Bag[PickedBag()],{324,318},190};
    case EDesk::Carve:
    case EDesk::Swap:{
        const bool Pair=Screen()==EDesk::Swap;
        FFloorDie Die=R.Bag[Index?R.Partner():R.Subject()];
        if(Desk.Physical[Index]>=0 && ReadyOption()>=0){
            Die.Faces[Desk.Physical[Index]]=Pair?R.Bag[Index?R.Subject():R.Partner()].Faces[Index?Desk.Face:Desk.Want]:
                TCHAR('0'+Desk.Want);
        }
        return {Die,{Pair?(Index?245.:-245.):-248.,Pair?322.:410.},Pair?188.f:238.f};
    }
    case EDesk::Bag:
        if(!Index) return {R.Bag[FMath::Clamp(BagLook,0,R.Bag.Num()-1)],{310,292},188};
        return {R.Bag[Page*BagPage+Index-1],BagCell(Index-1),47};
    default: return {FFloorDie(),{0,0},1};
    }
}

int32 FFloorPlay::ReadyOption() const
{
    using E=FFloorRoute::EAction;
    int32 Option=INDEX_NONE;
    switch(Screen()){
    case EDesk::Offer:
        if(Desk.Pick<Route.ShownCount() || (AtCounter() && Desk.Pick==Route.FindOption(E::BuyGear))) Option=Desk.Pick;
        break;
    case EDesk::Pile: Option=Route.OptionForBag(PickedBag()); break;
    case EDesk::Carve: Option=Route.OptionFor(E::Tune,Desk.Face,Desk.Want); break;
    case EDesk::Swap: Option=Route.OptionFor(E::Exchange,Desk.Face,Desk.Want); break;
    case EDesk::Trial:
        Option=Route.FindOption(E::Retry);
        if(Option<0) Option=Route.FindOption(E::Take);
        break;
    default: break;
    }
    return Option>=0 && Route.OptionPrice(Option)<=Route.Gold?Option:INDEX_NONE;
}
}

using namespace DiceTable;

// Bring one face round to the camera, slightly off axis so the die keeps its depth.
void AAfterHoursMode::TurnDisplay(int32 Index,int32 Face)
{
    auto& V=Floor.View;
    if(Index<0 || Index>=FDieDisplay::Max || Face<0 || Face>5) return;
    const FQuat Now=V.Rotation[Index];
    V.Goal[Index]=(FQuat(Cam->GetActorRightVector(),.30)*FQuat(Cam->GetActorUpVector(),.34)*
        FQuat::FindBetweenNormals(Now.RotateVector(Faces[Face]),-Cam->GetActorForwardVector())*Now).GetNormalized();
    V.bTurning[Index]=true;
}

bool AAfterHoursMode::DeskAction(EFloorAction Action,int32 Arg)
{
    using A=EFloorAction;
    using E=FFloorRoute::EAction;
    auto& R=Floor.Route;
    auto& Desk=Floor.Desk;
    const EDesk Screen=Floor.Screen();
    if(Action<A::DeskPick || Action>A::DeskConfirm) return false;
    if(TrialThrow.Mask) return true;
    if(Action==A::DeskPick){
        if(Screen==EDesk::Offer){
            if(Arg<0 || (Arg>=Floor.LootCount() && !(Floor.AtCounter() && Arg==R.FindOption(E::BuyGear)))) return true;
            if(Desk.Pick!=Arg) Chime(440.f,.05f);
            Desk.Pick=Arg;
        }else if(Screen==EDesk::Bag){
            if(!R.Bag.IsValidIndex(Arg) || Floor.BagLook==Arg) return true;
            Floor.BagLook=Arg;
            Chime(392.f,.04f);
        }else if(Screen==EDesk::Pile && Arg==INDEX_NONE){
            // Put the die back without leaving the room.
            if(Desk.Pick<0) return true;
            Desk.Pick=INDEX_NONE;
            Floor.View=FDieDisplay{};
            DeskCleared=Time;
            Chime(293.66f,.05f);
        }else if(Screen==EDesk::Pile && R.Bag.IsValidIndex(Arg)){
            if(R.Bag[Arg].bArtisanModified && (R.FindOption(E::PickDie)>=0 || R.FindOption(E::TradeWith)>=0)) return true;
            const int32 Before=Floor.PickedBag();
            if(R.PendingRemoval()>=0 && Arg!=R.PendingRemoval()){
                // A checkpoint may resume after the old confirmation prompt.
                R.Choose(R.FindOption(E::Back));
            }
            Desk.Pick=Arg;
            if(Before!=Arg){
                Floor.View=FDieDisplay{};
                Chime(440.f,.05f);
            }
        }
        return true;
    }
    if(Action==A::DeskConfirm){
        if(!Floor.CanConfirm()) return true;
        if(Floor.Trophy()){
            FloorAction(A::Remember,Floor.LootKind(Desk.Pick)==20?2:1);
            return true;
        }
        const int32 Option=Floor.ReadyOption();
        UE_LOG(LogTemp,Display,TEXT("DESK: confirm screen=%d option=%d pick=%d"),int(Screen),Option,Desk.Pick);
        FloorAction(A::Choose,Option);
        return true;
    }
    if(Screen==EDesk::Carve && Action==A::DeskWant){
        if(Desk.Face>=0 && R.OptionFor(E::Tune,Desk.Face,Arg)>=0){
            Floor.View.Spin[0]=FVector2D::ZeroVector;
            Desk.Want=Arg;
            Chime(440.f,.05f);
        }
    }else if(Screen==EDesk::Carve || Screen==EDesk::Swap){
        MagnetFace(Action==A::DeskFace?0:1,Arg,true);
    }
    return true;
}

// Resolve a press before FloorAction clears the hit rectangles.
void AAfterHoursMode::DeskPress()
{
    using A=EFloorAction;
    auto& V=Floor.View;
    V.Focus=INDEX_NONE;
    V.Last=Pointer;
    const EDesk Screen=Floor.Screen();
    for(const FFloorHit Hit:Floor.Hits){
        if(!Hit.Contains(Pointer)) continue;
        // The way out sits where cancel was. A double click must not walk out.
        if(Hit.Action==A::Choose && DeskCleared>=0 && Time<DeskCleared+.4f) return;
        const int32 Drag=Screen==EDesk::Offer && Hit.Action==A::DeskPick?DisplayUnderPointer():INDEX_NONE;
        FloorAction(Hit.Action,Hit.Arg);
        // Anywhere in the column selects. Keep holding to turn that same die.
        if(Drag>=0) V.Drag=Drag;
        V.Last=Pointer;
        return;
    }
    V.Drag=DisplayUnderPointer();
    if(V.Drag>=0){
        V.bTurning[V.Drag]=false;
        if(Screen==EDesk::Carve || Screen==EDesk::Swap){
            V.Active=V.Drag;
            V.Spin[V.Drag]=FVector2D::ZeroVector;
        }
        return;
    }
    if(Screen==EDesk::Trial){
        ToggleTrial(PointedDie(FTrialThrow::Count));
        return;
    }
    if(Screen==EDesk::Pile){
        const int32 Index=HeapUnderPointer();
        if(Index>=0){
            FloorAction(A::DeskPick,Index);
            V.Last=Pointer;
            V.Drag=0;
        }
    }
}

int32 AAfterHoursMode::PointedDie(int32 Count) const
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    FVector Origin,Ray;
    if(!PC || !PC->DeprojectScreenPositionToWorld(Pointer.X,Pointer.Y,Origin,Ray)) return INDEX_NONE;
    // Settled dice are small. A little slack makes them easy to hit.
    const FBox Box(FVector(-Half*1.12),FVector(Half*1.12));
    float Nearest=1.f;
    int32 Found=INDEX_NONE;
    for(int32 I=0;I<Count && I<Heap.Num();++I){
        if(Heap[I]->bHiddenInGame) continue;
        const FTransform& Pose=Heap[I]->GetComponentTransform();
        const FVector Local=Pose.InverseTransformPosition(Origin);
        FVector Hit,Normal;
        float Entry;
        if(FMath::LineExtentBoxIntersection(Box,Local,Local+Pose.InverseTransformVector(Ray)*180,
           FVector::ZeroVector,Hit,Normal,Entry) && Entry<Nearest){
            Found=I;
            Nearest=Entry;
        }
    }
    return Found;
}

void AAfterHoursMode::DropHeapDie(int32 Index)
{
    auto* Die=Heap[Index].Get();
    const double A=FMath::FRand()*2*PI,B=FMath::FRand()*2*PI,U=FMath::FRand();
    const FQuat Q(FMath::Sqrt(U)*FMath::Cos(A),FMath::Sqrt(U)*FMath::Sin(A),
                  FMath::Sqrt(1-U)*FMath::Cos(B),FMath::Sqrt(1-U)*FMath::Sin(B));
    const FVector From(6.5+FMath::FRandRange(-1.4f,1.4f),-3.+FMath::FRandRange(-1.6f,1.6f),FMath::FRandRange(7.f,9.5f));
    Die->SetWorldLocationAndRotation(From,Q,false,nullptr,ETeleportType::TeleportPhysics);
    Die->SetHiddenInGame(false);
    Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Die->SetSimulatePhysics(true);
    Die->WakeAllRigidBodies();
    Die->SetPhysicsLinearVelocity(FVector(FMath::FRandRange(-92.f,-12.f),FMath::FRandRange(-88.f,22.f),FMath::FRandRange(-60.f,-20.f)));
    Die->SetPhysicsAngularVelocityInRadians(FMath::VRand()*FMath::FRandRange(14.f,34.f));
}

// The whole bag is poured onto the felt with the same bodies as a throw. The
// upturned faces mean nothing here. Leaving and returning keeps the pile as it lies.
void AAfterHoursMode::SyncHeap()
{
    const auto& R=Floor.Route;
    const bool Table=!RoomView.bInside || (RoomView.Stop==1 && RoomView.Remaining<.49f);
    const EDesk Page=R.Desk();
    const bool Bench=Page==EDesk::Carve || Page==EDesk::Swap;
    const bool Show=bFloor && !Floor.bSelecting && !Floor.bBag && Table && (Page==EDesk::Pile || Bench);
    // Keep the pile in world space until the table has gone out of view.
    if(!Show && bHeapShown && RoomView.bInside && RoomView.Stop==0 &&
       RoomView.Remaining>.20f && !Floor.bBag && !R.IsMap()){
        HeapHover=INDEX_NONE;
        return;
    }
    auto Park=[](UProceduralMeshComponent* Die){
        Die->SetSimulatePhysics(false);
        Die->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Die->SetHiddenInGame(true);
    };
    if(!Show){
        HeapHover=INDEX_NONE;
        if(bHeapShown){
            for(auto& Die:Heap) Park(Die);
            HeapFence->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            bHeapShown=false;
            SyncHeapGlows();
        }
        return;
    }
    const int32 Count=R.Bag.Num();
    const FIntVector Key(Floor.Seed,R.TotalNodes(),Count);
    if(!HeapFence){
        // Keeps the pour clear of the inspected die on the right.
        auto* Actor=GetWorld()->SpawnActor<AActor>();
        HeapFence=NewObject<UBoxComponent>(Actor);
        Actor->SetRootComponent(HeapFence);
        HeapFence->SetMobility(EComponentMobility::Movable);
        HeapFence->SetBoxExtent(FVector(16,.5,14));
        HeapFence->SetCollisionProfileName(TEXT("BlockAll"));
        HeapFence->SetCanEverAffectNavigation(false);
        HeapFence->RegisterComponent();
        HeapFence->SetWorldLocation(FVector(0,5.4,10));
    }
    HeapFence->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    if(Key!=HeapKey){
        HeapKey=Key;
        for(auto& Die:Heap) Park(Die);
        HeapStart=Time;
        HeapOut=0;
        bHeapStill=false;
        UE_LOG(LogTemp,Display,TEXT("DESK: pour %d dice"),Count);
    }else if(!bHeapShown){
        for(int32 I=0;I<HeapOut;++I){
            Heap[I]->SetHiddenInGame(false);
            Heap[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Heap[I]->SetSimulatePhysics(!bHeapStill);
        }
    }
    bHeapShown=true;
    // Prepare just ahead of the pour. Avoid cooking the entire bag in the
    // middle of a turn, especially on the first visit to a room.
    const int32 Prepared=FMath::Min(Count,HeapOut+2);
    while(Heap.Num()<Prepared){
        auto* Die=MakeDie();
        Park(Die);
        Heap.Add(Die);
        HeapPrints.Add(TEXT("123456"));
    }
    for(int32 I=0;I<Prepared;++I){
        if(!R.Bag[I].Kind && R.Bag[I].Faces[5]>'6'){
            if(HeapPrints[I]!=R.Bag[I].Faces) DressDeskDie(Heap[I],R.Bag[I]);
            HeapPrints[I]=R.Bag[I].Faces;
        }else if(DressDie(Heap[I],R.Bag[I].Faces,R.Bag[I].Kind,EDieGlaze::Neutral,HeapPrints[I])) HeapPrints[I]=R.Bag[I].Faces;
        for(int32 Section:{1,2}) if(Heap[I]->GetProcMeshSection(Section)) Heap[I]->SetMeshSectionVisible(Section,!R.Bag[I].bCursedLocked);
        if(R.Bag[I].Kind==101) UDiveWater::SetVariant(Heap[I],R.Bag[I].Liquid);
    }
    while(HeapOut<Prepared && Time>=HeapStart+.04f*HeapOut) DropHeapDie(HeapOut++);
    if(!bHeapStill && HeapOut==Count){
        const float Age=Time-HeapStart-.04f*Count;
        bool Moving=Age<.45f;
        for(int32 I=0;I<Count;++I){
            const FVector At=Heap[I]->GetComponentLocation();
            if(FMath::Abs(At.X)>13. || At.Y<-19.2 || At.Y>5.4 || At.Z<.2 || At.Z>40.){
                DropHeapDie(I);
                Moving=true;
            }else Moving|=Heap[I]->GetPhysicsLinearVelocity().Size()>.6 || Heap[I]->GetPhysicsAngularVelocityInRadians().Size()>.6;
        }
        if(!Moving || Age>6.f){
            for(auto& Die:Heap) Die->SetSimulatePhysics(false);
            bHeapStill=true;
            UE_LOG(LogTemp,Display,TEXT("DESK: pile settled after %.2f"),Time-HeapStart);
        }
    }
    // The die being traded is already in hand.
    const int32 Hand=Bench || R.FindOption(FFloorRoute::EAction::TradeWith)>=0?R.Subject():INDEX_NONE;
    for(int32 I=0;I<HeapOut;++I){
        const bool Held=I==Hand || (Page==EDesk::Swap && I==R.Partner());
        if(Heap[I]->bHiddenInGame!=Held) Heap[I]->SetHiddenInGame(Held);
    }
    HeapHover=Bench || Floor.View.Drag>=0 || bHelp || Floor.bGear || R.PendingGear>=0?INDEX_NONE:HeapUnderPointer();
    SyncHeapGlows();
}

// The bag page borrows the table as its backdrop. Hide exactly the dice that
// were lying there and bring the same ones back.
void AAfterHoursMode::VeilRack(bool Hide)
{
    for(int32 I=0;I<Dice.Num();++I){
        if(Hide && !Dice[I]->bHiddenInGame){
            RackVeil|=1<<I;
            Dice[I]->SetHiddenInGame(true);
        }else if(!Hide && (RackVeil&(1<<I))) Dice[I]->SetHiddenInGame(false);
    }
    if(!Hide) RackVeil=0;
}
