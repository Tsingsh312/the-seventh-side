#include "AfterHoursMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

using namespace DiceTable;

// Painting, choice, waking, the look down. The camera lands on the pose the
// first fight's own shot starts from, and that shot carries on from there.

bool AAfterHoursMode::OpeningShown() const
{
    static const bool Asked=FParse::Param(FCommandLine::Get(),TEXT("BoonCheck")) ||
        FParse::Param(FCommandLine::Get(),TEXT("FlowCheck"));
    return !bFloorCheck || Asked;
}

void AAfterHoursMode::HoldOpening()
{
    FSceneKey Key;
    if(SceneFor(Floor.Route,Key)) SetScene(Key);
    StowRack();
    for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    Opening=-1;
    bOpeningRush=false;
    Flow.Hold();
    PoseOpening();
}

void AAfterHoursMode::ReleaseOpening()
{
    if(!Flow.Busy() || Flow.Moving()) return;
    SetTable();
    Flow.Release(Floor.Route.Boon<0 && !Floor.bBoonSeen ? FOpeningFlow::Lead : 0.f);
}

void AAfterHoursMode::DropOpening()
{
    if(!Flow.Busy()) return;
    Flow=FOpeningFlow{};
    Opening=-1;
    SetSkyDie(false);
}

void AAfterHoursMode::PoseOpening()
{
    if(!Cam) return;
    SetSkyDie(true);
    SkyStage.Wake(Flow.Alive(),Flow.Dive(),Flow.Breath());
    SkyStage.Canvas(Flow.Reveal(),Flow.Warmth(),int32((Flow.Still+Flow.Moved)*6.f));
    PoseDive(Flow.Dive());
}

// Eyes up in the clouds at 0, at the empty seat at 1.
void AAfterHoursMode::PoseDive(float Down)
{
    Opening=0;
    PoseCamera();
    // While the camera is on its way the shot counts as under way: the seat
    // stays empty and the hands leave the camera alone.
    if(!Flow.Moving()) Opening=-1;
    if(Down>=1) return;
    FRotator Look=Cam->GetActorRotation();
    Look.Pitch+=24.f*(1.f-Down);
    Cam->SetActorLocationAndRotation(Cam->GetActorLocation()+FVector(0,0,9.*(1.f-Down)),Look);
}

void AAfterHoursMode::LandOpening()
{
    PoseDive(1);
    SetSkyDie(false);
    Floor.Hits.Reset();
    // The prologue has already played and the table was set on release; only
    // the fight's own shot is left, with nothing black in between.
    NextStep=Time+FCombatTiming::RivalStart;
    StoryView=FStoryStage{};
    StoryView.Guard=.18f;
    SyncScene();
    OpenScene();
    const auto& R=Floor.Route;
    UE_LOG(LogTemp,Display,TEXT("FLOOR: fight %d node %d enemy %d hp %d vs %d bag %d"),
        R.Fights,R.Nodes,R.Enemy,R.HP,R.EnemyHP,R.Bag.Num());
}

void AAfterHoursMode::TickOpening(APlayerController* PC,float Dt)
{
    if(Flow.Moving()){
        // Any press goes straight to the end; it never acts on the table.
        if(PC->WasInputKeyJustPressed(EKeys::AnyKey) && Flow.Skip()) UE_LOG(LogTemp,Display,TEXT("FLOW: skipped by a press"));
        if(PC->IsInputKeyDown(EKeys::R)) Floor.bWaitForResetRelease=true;
        ResetHeld=0;
    }
    if(Flow.Advance(FMath::Min(Dt,.05f))) LandOpening();
    else PoseOpening();
}
