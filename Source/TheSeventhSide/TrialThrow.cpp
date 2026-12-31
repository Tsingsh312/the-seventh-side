#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "Engine/World.h"

using namespace DiceTable;

// The practice room throws real dice. The route has already drawn a fallback
// result for headless play. The settled dice replace it before anything shows.
void AAfterHoursMode::BeginTrial(int32 Mask,const TArray<int32>& Before,bool Final)
{
    auto& T=TrialThrow;
    T.Mask=T.Loose=Mask;
    T.Fresh=0;
    T.bFinal=Final;
    T.Before=Before;
    T.Start=Time;
    T.Calm=0;
    HeapKey=FIntVector(-1,-1,-1);
    for(int32 I=0;I<FTrialThrow::Count;++I){
        while(Heap.Num()<=I){
            Heap.Add(MakeDie());
            HeapPrints.Add(TEXT("123456"));
        }
        auto* Die=Heap[I].Get();
        Die->SetSimulatePhysics(false);
        Die->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Die->SetHiddenInGame(true);
        if(!(Mask&(1<<I))) continue;
        const FFloorDie Print=Floor.Route.TrialDie(I);
        DressDie(Die,Print.Faces,Print.Kind,EDieGlaze::Neutral,FString());
        HeapPrints[I].Reset(); // The next pile dresses this body again.
        T.Side[I]=INDEX_NONE;
    }
}

void AAfterHoursMode::TickTrial()
{
    auto& T=TrialThrow;
    if(!T.Mask) return;
    auto& R=Floor.Route;
    auto Park=[&](){
        for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
            Heap[I]->SetSimulatePhysics(false);
            Heap[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Heap[I]->SetHiddenInGame(true);
        }
    };
    if(R.Desk()!=EDesk::Trial){
        Park();
        T=FTrialThrow{};
        return;
    }
    for(int32 I=0,Turn=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
        if((T.Loose&(1<<I)) && Time>=T.Start+.08f*Turn){
            DropHeapDie(I);
            T.Loose&=~(1<<I);
        }
        ++Turn;
    }
    const float Age=Time-T.Start;
    if(T.Loose || Age<.8f) return;
    bool Moving=false,Again=false;
    int32 Tops[FTrialThrow::Count]={};
    for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
        const FVector At=Heap[I]->GetComponentLocation();
        const bool Out=FMath::Abs(At.X)>13. || FMath::Abs(At.Y)>19.2 || At.Z<.2 || At.Z>40.;
        const bool Rested=Heap[I]->GetPhysicsLinearVelocity().Size()<.6 && Heap[I]->GetPhysicsAngularVelocityInRadians().Size()<.6;
        double Flat=0;
        Tops[I]=Up(Heap[I]->GetComponentQuat(),Flat)-1;
        if(Out || (Rested && Flat<.96 && Age<8.f)){
            DropHeapDie(I);
            Again=true;
        }else Moving|=!Rested;
    }
    // A die thrown again still has to come down, however late it is.
    if(Again){T.Calm=0;T.Start=FMath::Max(T.Start,Time-7.f);return;}
    if(Moving && Age<10.f){T.Calm=0;return;}
    if(!T.Calm){T.Calm=Time;return;}
    if(Time<T.Calm+.38f) return;
    auto Rolled=T.Before;
    for(int32 I=0;I<FTrialThrow::Count;++I) if(T.Mask&(1<<I)){
        const FFloorDie Die=R.TrialDie(I);
        const int32 Raw=Die.Faces[Tops[I]]-'0';
        Rolled[I]=T.bFinal?Die.RerollValue(T.Before[I],Raw):Raw;
        T.Side[I]=Rolled[I]==Raw?Tops[I]:INDEX_NONE;
    }
    Park();
    R.LandTrial(Rolled,T.bFinal);
    T.Fresh=T.Mask;
    T.Mask=0;
    T.Scored=Time;
    Floor.View=FDieDisplay{};
    Floor.Hits.Reset();
    const FHand Hand(Rolled);
    UE_LOG(LogTemp,Display,TEXT("TRIAL: landed %d%d%d%d%d score=%d final=%d after %.2f"),
        Rolled[0],Rolled[1],Rolled[2],Rolled[3],Rolled[4],Hand.Damage(),int32(T.bFinal),Age);
}
