#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "Misc/ScopeExit.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/KismetSystemLibrary.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,TheSeventhSide,"TheSeventhSide");

AAfterHoursMode::AAfterHoursMode(){
    DefaultPawnClass=nullptr;
    HUDClass=AAfterHoursHUD::StaticClass();
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}
void AAfterHoursMode::BeginPlay(){
    Super::BeginPlay();
    bAuto=FParse::Param(FCommandLine::Get(),TEXT("DiceCheck"));
    bTableCheck=!bAuto && FParse::Param(FCommandLine::Get(),TEXT("TableCheck"));
    bDuelCheck=FParse::Param(FCommandLine::Get(),TEXT("DuelCheck"));
    bDuel=!bAuto && !bTableCheck && !FParse::Param(FCommandLine::Get(),TEXT("Practice"));
    Cam=GetWorld()->SpawnActor<ACameraActor>(FVector(-17.4,0,57.68),FRotator(-74,0,0));
    auto* Camera=Cam->GetCameraComponent();
    Camera->bConstrainAspectRatio=false;
    Camera->bOverrideAspectRatioAxisConstraint=true;
    Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    Camera->SetFieldOfView(54);
    auto& PP=Camera->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-.65f;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.52f;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.31f;
    PP.bOverride_AmbientOcclusionIntensity=true;PP.AmbientOcclusionIntensity=1.1f;
    PP.bOverride_DepthOfFieldEnabled=true;PP.DepthOfFieldEnabled=false;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(PC){
        PC->bAutoManageActiveCameraTarget=false;
        PC->SetViewTarget(Cam); PC->bShowMouseCursor=true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    }
    for(TActorIterator<APointLight> It(GetWorld());It;++It)
        if(It->GetActorLocation().Equals(FVector(6.64,-24.5,7.51),.2))
            Fire=It->FindComponentByClass<UPointLightComponent>();
    bFloorCheck=FParse::Param(FCommandLine::Get(),TEXT("FloorCheck"));
    bFloor=bDuel && !bDuelCheck && !FParse::Param(FCommandLine::Get(),TEXT("Duel"));
    LoadFinishes();
    SetupDice();
    if(bFloor){LoadPreferences();StartFloor();}
    else if(bDuel) StartDuel(); else Arrange();
    UE_LOG(LogTemp,Display,TEXT("DREAM: ready. %d physical dice, 18 mm, 380 x 260 mm playable area."),Dice.Num()+OtherDice.Num());
}
UProceduralMeshComponent* AAfterHoursMode::MakeDie(){
    auto* Actor=GetWorld()->SpawnActor<AActor>();
    auto* D=NewObject<UProceduralMeshComponent>(Actor);
    Actor->SetRootComponent(D);
    D->SetMobility(EComponentMobility::Movable);
    D->SetCollisionProfileName(TEXT("PhysicsActor"));
    D->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    D->SetCollisionResponseToAllChannels(ECR_Block);
    D->SetCanEverAffectNavigation(false);
    D->RegisterComponent();
    DiceTable::Model(D);
    auto* Surface=NewObject<UPhysicalMaterial>(D);
    Surface->Friction=.46f;Surface->Restitution=.55f;
    D->SetPhysMaterialOverride(Surface);
    D->SetMassOverrideInKg(NAME_None,.008f,true);
    D->SetNotifyRigidBodyCollision(true);
    D->OnComponentHit.AddDynamic(this,&AAfterHoursMode::Collide);
    D->SetUseCCD(true);D->SetLinearDamping(.19f);D->SetAngularDamping(.81f);
    D->SetPhysicsMaxAngularVelocityInRadians(100.f);
    return D;
}
void AAfterHoursMode::SetupDice(){
    for(int i=0;i<(bFloor?RackSize:5);i++){
        Dice.Add(MakeDie());
        Prints[i]=TEXT("123456");
        if(bFloor){
            OtherDice.Add(MakeDie());
            OtherPrints[i]=TEXT("123456");
        }
    }
    CreateKeepGlows();
    if(bFloor) StowRack();
}
void AAfterHoursMode::Collide(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* Obstacle,FVector Impulse,const FHitResult& Hit){
    const double Impact=Impulse.Size();
    if(!(bRolling||(bHeapShown&&!bHeapStill))||bQuiet||Impact<.061||Time-LastContact<.021||!GetWorld()->AllowAudioPlayback())return;
    LastContact=Time;
    // Decaying inharmonic partials plus a short contact transient. Impulse sets loudness.
    const float Hz=Obstacle&&Obstacle->IsA<UProceduralMeshComponent>()?1450.f:637.f;
    constexpr int Rate=44100, Count=Rate/10;
    TArray<int16> PCM;PCM.Reserve(Count);
    const double F=Hz*FMath::FRandRange(.81f,1.15f)*2.*PI;
    for(int j=0;j<Count;j++){
        const double T=double(j)/Rate;
        double Sample=.49*FMath::Sin(T*F)*FMath::Exp(-86*T)+.26*FMath::Sin(T*F*2.37)*FMath::Exp(-112*T);
        Sample+=FMath::FRandRange(-.36f,.36f)*FMath::Exp(-403*T);
        PCM.Add(int16(FMath::Clamp(Sample,-1.,1.)*26500));
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate); Wave->NumChannels=1;Wave->Duration=.1f;
    Wave->QueueAudio(reinterpret_cast<uint8*>(PCM.GetData()),Count*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,FMath::Clamp(float(Impact*.48),.06f,.54f)))
        Audio->StopDelayed(.12f);
}
int32 AAfterHoursMode::TableCount() const {
    if(bFloor && bRivalRack) return Floor.Route.EnemyDice();
    return bFloor && !Floor.Hand.Slots.IsEmpty()?Floor.Hand.Slots.Num():5;
}
// Evenly spaced across the tray, closer together once the hand grows.
static double Spread(int32 Slot,int32 Count,double Pitch,double Width){
    return (Slot-.5*(Count-1))*FMath::Min(Pitch,Width/FMath::Max(1,Count-1));
}
void AAfterHoursMode::Arrange(){
    Keeps.Reset(); Values.Init(0,TableCount());bRolling=bHold=bRelease=bDragPending=false;
    Power=Charge=Aim=0; Sum=0; Hover=INDEX_NONE;
    // PrepareRack positions the floor's two variable-size racks.
    if(bFloor){Status.Reset();return;}
    const int Top[]={4,3,6,2,5};
    for(int i=0;i<5;i++){
        auto* D=Dice[i].Get();
        D->SetSimulatePhysics(false);
        Paint(i,TEXT("123456"));
        FQuat Pose=FQuat(FVector::UpVector,.19*FMath::Sin(i*3.56+.7))*
                   FQuat::FindBetweenNormals(DiceTable::Faces[Top[i]-1],FVector::UpVector);
        D->SetWorldLocationAndRotation(FVector(-3+1.1*FMath::Sin(i*4.),(i-2)*5.05,.906),Pose,false,nullptr,ETeleportType::TeleportPhysics);
    }
    Status.Reset();
}
void AAfterHoursMode::Launch(int32 Slot,float Force,float Bias,bool FromHand){
    UProceduralMeshComponent* D=Dice[Slot].Get();
    const float Direction=bDuel && Duel.NpcSide()?-1.f:1.f;
    Turns[Slot].bOn=false;
    if(!FromHand){
        // Automatic retries have no hand pose. Use a uniform unit quaternion.
        double A=FMath::FRand()*2*PI,B=FMath::FRand()*2*PI,U=FMath::FRand();
        FQuat Q(FMath::Sqrt(U)*FMath::Cos(A),FMath::Sqrt(U)*FMath::Sin(A),
                FMath::Sqrt(1-U)*FMath::Cos(B),FMath::Sqrt(1-U)*FMath::Sin(B));
        FVector From(-9*Direction+FMath::FRandRange(-.8f,.8f),Spread(Slot,TableCount(),3.6,20.)+FMath::FRandRange(-.14f,.14f),FMath::FRandRange(5.f,8.f));
        D->SetWorldLocationAndRotation(From,Q,false,nullptr,ETeleportType::TeleportPhysics);
    }
    D->SetSimulatePhysics(true);
    D->WakeAllRigidBodies();
    D->SetPhysicsLinearVelocity(FVector(Direction*(31+Force*66+FMath::FRandRange(-12.f,12.f)),Bias*49+FMath::FRandRange(-22.f,22.f),FMath::FRandRange(3.f,21.f)));
    D->SetPhysicsAngularVelocityInRadians(FMath::VRand()*FMath::FRandRange(17.f+9*Force,35.f+15*Force));
}
void AAfterHoursMode::Throw(float Force,float Bias){
    if(bRolling||Keeps.Num()==TableCount()||Trial.Outcome!=DiceTable::EOutcome::Playing)return;
    if(bFloor && !Duel.NpcSide() && Duel.Rolls==1 && !Floor.bPrimed){
        int32 Mask=Floor.Hand.All();
        for(int32 I:Keeps) Mask&=~(1<<I);
        Floor.BeforeRoll=Values;
        Floor.BeginReroll(Mask);
        Floor.bPrimed=true;
        FaceShow=FFaceShow{};
        if(!Floor.Queue.IsEmpty()){
            Floor.CueStart=Time;
            NextStep=Time+Floor.CueTime(Floor.Queue.Num());
            TickCues();
            return;
        }
    }
    for(int i=0;i<TableCount();i++)if(!Keeps.Contains(i)){
        if(bFloor) Paint(i,Duel.NpcSide()?Floor.Route.EnemyFaces(i):Floor.Route.Bag[Floor.Hand.Slots[i]].Faces);
        Launch(i,Force,Bias,bHold);Values[i]=0;
    }
    if(bFloor && !Duel.NpcSide()) Floor.ClearChoices();
    bHold=bRelease=false; Hover=INDEX_NONE; Sum=0;
    Elapsed=Still=Power=0; bRolling=true;Attempts++;
    Status=TEXT("投掷中");
    UE_LOG(LogTemp,Display,TEXT("DREAM: throw #%d   force %.2f   retained %d   aim %.2f"),Attempts,Force,Keeps.Num(),Bias);
}
void AAfterHoursMode::Check(float Dt){
    Elapsed+=Dt;bool Quiet=true;
    for(int i=0;i<TableCount();i++)if(!Keeps.Contains(i)){
        auto* D=Dice[i].Get();
        if(D->GetPhysicsLinearVelocity().Size()>.94 || D->GetPhysicsAngularVelocityInRadians().Size()>.65)Quiet=false;
    }
    Still=Quiet?Still+Dt:0;
    if((Still<.18||Elapsed<.36)&&Elapsed<3.0)return;
    bool Retry=false;
    for(int i=0;i<TableCount();i++)if(!Keeps.Contains(i)&&Values[i]==0){
        auto* D=Dice[i].Get();double Up;
        const int Result=DiceTable::Up(D->GetComponentQuat(),Up);
        FVector P=D->GetComponentLocation();
        if(Up<.995||P.Z>1.07||P.Z<.70||FMath::Abs(P.X)>12.8||FMath::Abs(P.Y)>18.9||
           D->GetPhysicsLinearVelocity().Size()>1.6||D->GetPhysicsAngularVelocityInRadians().Size()>.85){
            UE_LOG(LogTemp,Display,TEXT("DREAM: rethrow cocked die #%d height %.3f cos %.3f"),i,P.Z,Up);
            Launch(i,.23f,.03f);Retry=true;
        }else{
            Values[i]=Prints[i][Result-1]-'0';
            D->SetSimulatePhysics(false);
            if(bFloor && !bRivalRack && !bDrawing && Duel.Rolls==1){
                // A dive reroll may force a face. Turn the same physical die
                // before scoring, so inspection, the table and the log agree.
                int32 Value=Floor.Hand.RolledValue(Floor.Route.Bag,i,Values[i]);
                int32 Side=0;
                const auto& Rolled=Floor.Route.Bag[Floor.Hand.Slots[i]];
                if(Rolled.Kind==109 && !Rolled.bCursedLocked && Floor.BeforeRoll.IsValidIndex(i) && Floor.BeforeRoll[i]==Value){
                    Side=Result%6;
                    Value=Prints[i][Side]-'0';
                }
                if(Value!=Values[i] && Prints[i].FindChar(TCHAR('0'+Value),Side)){
                    TurnOver(i,Side,Values[i],Value,.10f);
                    UE_LOG(LogTemp,Display,TEXT("DIVE: slot %d raw %d -> %d"),i,Values[i],Value);
                    Values[i]=Value;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("DREAM: landed #%d = %d   position %s   cos %.4f"),i,Values[i],*P.ToString(),Up);
        }
    }
    Elapsed=Still=0;
    if(Retry){Status=TEXT("斜骰或越界  ·  自动补掷");return;}
    bRolling=false;
    const DiceTable::FHand Hand(Values);
    if(bDuel) Duel.Rolls+=int32(!bDrawing); else Trial.Settle(Hand);
    Sum=Hand.Sum;
    Status=Hand.Name();
    FString Roll;
    for(int32 V:Values) Roll+=FString::Printf(TEXT("%d   "),V);
    UE_LOG(LogTemp,Display,TEXT("DREAM: settled #%d: %s   /      %s   ·   合计 %d"),Attempts,*Roll,*Status,Sum);
    if(bFloor){FloorLand();return;}
    if(bDuel){
        UE_LOG(LogTemp,Display,TEXT("DUEL: round %d side %d roll %d damage %d"),Duel.Round,int(Duel.NpcSide()),Duel.Rolls,Hand.Damage());
        if(Duel.Step==DiceTable::EStep::Npc){
            int Mask=Duel.Rolls==1?DiceTable::NightWatchKeep(Values):31;
            UE_LOG(LogTemp,Display,TEXT("DUEL: npc mask %d"),Mask);
            Keeps.Reset();
            if(Mask==31){
                Duel.LockNpc(Values);
                // The same five dice remain on the felt until the player picks them up.
                // Only the NPC snapshot scores; these faces cannot be held by the player.
                Sum=0; Values.Init(0,5);
                Chime(329.63f,.095f);
                UE_LOG(LogTemp,Display,TEXT("DUEL: target %d"),Duel.Target());
            }
            else{
                for(int i=0;i<5;i++) if(Mask & (1<<i)) Keeps.Add(i);
                Duel.Step=DiceTable::EStep::Decide;
                NextStep=Time+.73f;
                if(bDuelCheck) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/NpcKeep.png"),true,false);
            }
        }
    }
    if(Trial.Stage) UE_LOG(LogTemp,Display,TEXT("DREAM: stage %d roll %d outcome %d"),Trial.Stage,Trial.Rolls,int(Trial.Outcome));
}
void AAfterHoursMode::ChangeStage(int32 Stage){
    Trial.Reset(Stage);
    Arrange();

    UE_LOG(LogTemp,Display,TEXT("DREAM: start stage %d"),Stage);
}
void AAfterHoursMode::Toggle(int32 Slot){
    if(bRolling || bHold || !Values.IsValidIndex(Slot) || !Values[Slot] ||
       Trial.Outcome!=DiceTable::EOutcome::Playing) return;
    if(bDuel && (Duel.Step!=DiceTable::EStep::Player || Duel.Rolls>=Duel.MaxRolls)) return;
    if(bFloor && Slot==Floor.Cable && Keeps.Contains(Slot)) return;
    if(Keeps.Contains(Slot)) Keeps.Remove(Slot);
    else Keeps.Add(Slot);
    if(bFloor) SyncRetained();
    Chime(Keeps.Contains(Slot)?392.f:261.63f,.095f);
    UE_LOG(LogTemp,Display,TEXT("DREAM: toggle #%d kept %d"),Slot,Keeps.Num());
}
int32 AAfterHoursMode::SlotFromLeft(APlayerController* PC,int32 Index) const{
    FVector2D At[RackSize];
    TArray<int32> Order;
    for(int32 I=0;I<TableCount();++I) Order.Add(I);
    if(!Order.IsValidIndex(Index)) return INDEX_NONE;
    for(int32 I:Order)
        if(!PC->ProjectWorldLocationToScreen(Dice[I]->GetComponentLocation(),At[I])) return INDEX_NONE;
    Order.Sort([&](int32 A,int32 B){
        return At[A].X==At[B].X?At[A].Y<At[B].Y:At[A].X<At[B].X;
    });
    return Order[Index];
}
int32 AAfterHoursMode::Pick(APlayerController* PC,FVector2D Cursor,bool bForHover) const{
    if(bRolling || bHold || bDrawing || Trial.Outcome!=DiceTable::EOutcome::Playing) return INDEX_NONE;
    if(bFloor){
        if(!Floor.Route.bCombat || (!bForHover && (bRivalRack || Duel.Step!=DiceTable::EStep::Player))) return INDEX_NONE;
    }else if(!bForHover && (!Sum || (bDuel && (Duel.Step!=DiceTable::EStep::Player || Duel.Rolls>=Duel.MaxRolls)))) return INDEX_NONE;
    FVector Origin,Ray;
    if(!PC->DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Origin,Ray)) return INDEX_NONE;
    // Pick in die-local space, independent of scene visibility collision or
    // Chaos sleep state. Closest entry wins when silhouettes overlap.
    const FBox Box(FVector(-DiceTable::Half),FVector(DiceTable::Half));
    float Nearest=1.f;
    int32 Found=INDEX_NONE;
    for(int i=0;i<TableCount();i++){
        if(bFloor && (Dice[i]->bHiddenInGame || Dice[i]->GetCollisionEnabled()==ECollisionEnabled::NoCollision)) continue;
        const FTransform& Pose=Dice[i]->GetComponentTransform();
        const FVector Local=Pose.InverseTransformPosition(Origin);
        const FVector End=Local+Pose.InverseTransformVector(Ray)*180;
        FVector Hit,Normal;
        float Entry;
        if(FMath::LineExtentBoxIntersection(Box,Local,End,FVector::ZeroVector,Hit,Normal,Entry) && Entry<Nearest){
            Found=i;
            Nearest=Entry;
        }
    }
    return Found;
}
void AAfterHoursMode::Press(APlayerController* PC,FVector2D Cursor){
    if(bRolling || bHold || Trial.Outcome!=DiceTable::EOutcome::Playing) return;
    const int Slot=Pick(PC,Cursor);
    if(Sum && Slot!=INDEX_NONE){Toggle(Slot);return;}
    int W,H; PC->GetViewportSize(W,H);
    if(!bHide && (Cursor.Y<65*H/900.f || Cursor.Y>H-65*H/900.f)) return;
    // Missing a die by a few pixels must not spend the only reroll.
    if(bDuel && Sum){
        if(Duel.CanThrow() && Keeps.Num()<TableCount()){
            bDragPending=true; Start=Cursor; DragAt=Time;
        }
        return;
    }
    Gather(Cursor,false);
}
void AAfterHoursMode::DragReroll(bool Held,FVector2D Cursor){
    if(!bDragPending) return;
    if(!Held){bDragPending=false;return;}
    if((Cursor-Start).Size()<10 && Time-DragAt<.20f) return;
    bDragPending=false;
    Gather(Start,false);
}
void AAfterHoursMode::Gather(FVector2D Cursor,bool Quick){
    if(bRolling || bHold || bDrawing || Keeps.Num()==TableCount() || Trial.Outcome!=DiceTable::EOutcome::Playing) return;
    if(bDuel && !Duel.CanThrow()) return;
    if(bFloor && !Duel.NpcSide() && Duel.Rolls && !Floor.CanReroll()) return;
    SettleTurns();
    Start=Cursor;
    bHold=true; bRelease=Quick;
    Charge=Aim=0;
    Power=Quick?.52f:.12f;
    Hover=INDEX_NONE;
    for(int i=0;i<TableCount();i++) if(!Keeps.Contains(i)){
        Rest[i]=Dice[i]->GetComponentTransform();
        Grip[i]=FQuat(FMath::VRand(),FMath::FRandRange(1.2f,3.f))*Rest[i].GetRotation();
    }
}
void AAfterHoursMode::Cancel(){
    if(!bHold) return;
    for(int i=0;i<TableCount();i++) if(!Keeps.Contains(i))
        Dice[i]->SetWorldTransform(Rest[i],false,nullptr,ETeleportType::TeleportPhysics);
    bHold=bRelease=false;
    Charge=Power=Aim=0;
    UE_LOG(LogTemp,Display,TEXT("DREAM: cancelled gather"));
}
void AAfterHoursMode::MoveHand(float Dt,FVector2D Cursor,bool Released){
    Charge+=Dt;
    if(!bRelease){
        int W,H; GetWorld()->GetFirstPlayerController()->GetViewportSize(W,H);
        const FVector2D Motion=Cursor-Start;
        Power=FMath::Clamp(float(.12+Charge*.63+Motion.Size()/FMath::Max(250.,H*.78)),.12f,1.f);
        Aim=FMath::Clamp(float(Motion.X/FMath::Max(180.,W*.24)),-1.f,1.f);
        bRelease=Released;
    }
    // Lift first so the returning dice pass over stationary ones. A short tap
    // queues release at the end of the same motion, even on a slow frame.
    constexpr float Lift=.145f;
    const float T=FMath::Min(Charge/Lift,1.f);
    const float Ease=T*T*(3-2*T);
    for(int i=0;i<TableCount();i++) if(!Keeps.Contains(i)){
        const float Drift=FMath::Sin(Charge*5.f+i*1.8f);
        const FVector Hand((bDuel && Duel.NpcSide()?-1:1)*(-9.+Power*.65),Spread(i,TableCount(),3.6,20.)+Aim*2.,5.+Power*2.3+.26*Drift);
        FVector Pos=FMath::Lerp(Rest[i].GetLocation(),Hand,Ease);
        Pos.Z+=1.65*FMath::Sin(T*PI);
        FQuat Pose=FQuat(FVector(1,.4,.7).GetSafeNormal(),Charge*(1.6+.19*i))*Grip[i];
        Dice[i]->SetWorldLocationAndRotation(Pos,FQuat::Slerp(Rest[i].GetRotation(),Pose,Ease),false,nullptr,ETeleportType::TeleportPhysics);
    }
    if(bRelease && T>=1) Throw(Power,Aim);
}



void AAfterHoursMode::Tick(float Dt){
    Super::Tick(Dt);
    if(!Cam||Dice.Num()<5)return;
    auto* PC=GetWorld()->GetFirstPlayerController(); if(!PC)return;
    // Input, rack swaps and physics can all change the selection this frame.
    ON_SCOPE_EXIT {
        SyncKeepGlows();
        // -NoShots: saving a picture stalls the frame it is taken in.
        static const bool Skip=FParse::Param(FCommandLine::Get(),TEXT("NoShots"));
        if(Skip) FScreenshotRequest::Reset();
    };
    Time+=Dt;
    TunePicture();
    if(Fire)Fire->SetIntensity(.282+.032*FMath::Sin(Time*8.3)+.016*FMath::Sin(Time*16.5));
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(bFloor && Floor.Lesson.Active()){
        NextStep+=Dt;
        Floor.Lesson.Tick(Dt);
        if(!Floor.Lesson.Active()) return;
        if(bFloorCheck) FloorCheck(PC,Dt);
        else if(Down(EKeys::AnyKey) || Down(EKeys::Escape)){
            Floor.bWaitForResetRelease=PC->IsInputKeyDown(EKeys::R);
            DismissLesson(Down(EKeys::Escape));
        }
        return;
    }
    if(Down(EKeys::Escape) && !bFloor)
        UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);

    if(bFloor && Floor.Act.On()){TickRoomAct(PC,Dt);return;}
    if(Down(EKeys::M)){bQuiet=!bQuiet;if(bFloor) SavePreferences();}
    if(Down(EKeys::H) && !bHelp && !Floor.bGear && !Floor.bPaused && (!bFloor || (Floor.Route.bCombat && !Floor.bLesson && !Floor.bBag && Floor.View.Slot<0)))bHide=!bHide;
    float X=0,Y=0;
    const bool HasMouse=PC->GetMousePosition(X,Y);
    if(HasMouse) Pointer={X,Y};
    int W,H; PC->GetViewportSize(W,H);
    if(W && H){
        // Reserve a gutter for the combination reference on narrow displays.
        // In the atlas the felt is the backdrop for a fixed-height strip.
        // Keep its brass rail clear of the names on narrower windows.
        const bool InAtlas=bFloor && Floor.bSelecting && Floor.Menu==DiceTable::FFloorPlay::EMenu::Atlas;
        const float Width=FMath::Max(InAtlas?34.f*4/3:bFloor?58.f:45.f,34.f*W/H);
        Cam->GetCameraComponent()->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(Width/120.f)));
    }
    if(bFloor){
        static const bool Tour=FParse::Param(FCommandLine::Get(),TEXT("SceneShots"));
        if(!Tour) SyncScene();
        TickScene(Dt);
        if(Tour){if(!PerfCheck()) SceneShots();return;}
        if(Opening>=0){
            // Any press hurries the shot along. It never acts on the table.
            if(Down(EKeys::AnyKey)) bOpeningRush=true;
            // -OpeningCheck photographs the shot and the hand-over to play.
            static const bool Watch=FParse::Param(FCommandLine::Get(),TEXT("OpeningCheck"));
            const float Before=Opening;
            Opening+=Dt*(bOpeningRush?5:1);
            NextStep+=Dt;
            if(Watch) for(float Mark:{.55f,1.35f,1.65f,1.95f}) if(Before<Mark && Opening>=Mark){
                UE_LOG(LogTemp,Display,TEXT("SCENE: opening %.2f wait=%.2f"),Opening,NextStep-Time);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                    FString::Printf(TEXT("Opening%d_%03.0f.png"),Floor.Route.Fights,Mark*100),true,false);
            }
            if(Opening>=OpeningSpan){Opening=-1;bOpeningRush=false;}
            PoseCamera();
            return;
        }
    }
    Hover=HasMouse && !bHelp && !Floor.bPaused?Pick(PC,Pointer,true):INDEX_NONE;
    if(bFloor){
        if(bFloorCheck && FParse::Param(FCommandLine::Get(),TEXT("AtlasCheck"))) AtlasCheck();
        else if(bFloorCheck && FParse::Param(FCommandLine::Get(),TEXT("DeskCheck"))) DeskCheck(PC);
        else if(bFloorCheck) FloorCheck(PC,Dt);
        else if(!bCollectNpc || Floor.bLesson || Floor.bPaused || Down(EKeys::Escape)) FloorInput(PC,HasMouse,Dt);
        if(!bFloor) return;
        if(Floor.bPaused){NextStep+=Dt;Floor.CueStart+=Dt;return;}
        if(!bHelp && !Floor.bBag && !Floor.bGear && Floor.Route.PendingGear<0 && Floor.View.Slot<0) FloorTick(Dt);
        else{NextStep+=Dt;Floor.CueStart+=Dt;}
        if(bRolling) Check(Dt);
        UpdateRoom(Dt);
        SyncHeap();
        UpdateDisplay(PC,Dt);
        return;
    }
    if(bTableCheck) TableCheck(PC);
    else if(bDuelCheck) DuelCheck(PC);
    else if(!bAuto) HandleKeys(PC,HasMouse,Dt);
    if(bDuel){
        if(!bHelp) UpdateDuel(Dt);
        else if(NextStep>Time-Dt) NextStep+=Dt;
    }
    if(bRolling) Check(Dt);
    if(bAuto){
        auto Toss=[this](float Force,float Bias){
            Gather(FVector2D::ZeroVector,true);
            Power=Force; Aim=Bias;
        };
        if(bHold){
            MoveHand(Dt,FVector2D::ZeroVector,true);
            if(!bHold) PhaseAt=Time;
            return;
        }
        auto Shot=[](const FString& Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),true,false);};
        if(Time>3&&TestPhase==0){Shot(TEXT("Room"));TestPhase++;PhaseAt=Time;}
        else if(TestPhase==1&&Time-PhaseAt>1){Toss(.49f,.04f);TestPhase++;PhaseAt=Time;}
        else if(TestPhase==2&&Time-PhaseAt>.10){Shot(TEXT("Throw"));TestPhase++;}
        else if(TestPhase==3&&!bRolling){TestPhase++;PhaseAt=Time;}
        else if(TestPhase==4&&Time-PhaseAt>1.7){Shot(TEXT("Tray"));Keeps.Add(0);TestPhase++;PhaseAt=Time;}
        else if(TestPhase==5&&Time-PhaseAt>.48){Toss(.68f,-.13f);TestPhase++;}
        else if(TestPhase==6&&!bRolling){
            if(Attempts<7)Toss(FMath::FRandRange(.15f,.93f),FMath::FRandRange(-.53f,.53f));
            else{TestPhase++;PhaseAt=Time;Shot(TEXT("Kept"));}
        }else if((TestPhase==7&&Time-PhaseAt>.7)||Time>41){
            UE_LOG(LogTemp,Display,TEXT("DREAM: test completed at %d, phase %d"),Attempts,TestPhase);
            FPlatformMisc::RequestExit(false);
        }
    }
}

// Short felt-muted glass notes for selection and scoring.
void AAfterHoursMode::Chime(float PitchHz,float Gain){
    if(bQuiet || !GetWorld()->AllowAudioPlayback()) return;
    constexpr int Rate=32000, Count=Rate/4;
    TArray<int16> Samples; Samples.SetNumUninitialized(Count);
    for(int i=0;i<Count;i++){
        const double T=double(i)/Rate, Phase=T*PitchHz*2.*PI;
        const double Tone=.58*FMath::Sin(Phase)+.22*FMath::Sin(Phase*2.01)+.12*FMath::Sin(Phase*3.96);
        Samples[i]=int16(28000*Tone*FMath::Min(1.,T*400)*FMath::Exp(-24*T));
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate); Wave->NumChannels=1;Wave->Duration=.25f;
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Count*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,Gain)) Audio->StopDelayed(.27f);
}
void AAfterHoursMode::StartDuel(){
    bDuel=true; bHelp=false; bHide=false; ResetHeld=0; NextStep=Time+.65f;
    Trial.Reset(0); Duel=DiceTable::FDuel{};
    Arrange();
    UE_LOG(LogTemp,Display,TEXT("DUEL: begin hp %d"),Duel.Life);
}
void AAfterHoursMode::Stand(){
    if(!bDuel || bRolling || bHold || !Sum || !Duel.LockPlayer(Values)) return;
    Keeps.Reset(); Hover=INDEX_NONE;
    Chime(293.66f);
    NextStep=Time+.32f;
    UE_LOG(LogTemp,Display,TEXT("DUEL: stand round %d damage %d"),Duel.Round,DiceTable::FHand(Values).Damage());
}
void AAfterHoursMode::UpdateDuel(float Dt){
    using namespace DiceTable;
    if(bRolling || Duel.Step==EStep::Player || Duel.Step==EStep::End) return;
    if(bHold){MoveHand(Dt,Pointer,true);return;}
    if(Time<NextStep) return;
    switch(Duel.Step){
    case EStep::Opening:
    case EStep::Decide:
        Duel.StartNpc();
        Gather(Pointer,true);
        break;
    case EStep::Reveal:
        Duel.Resolve();
        Chime(196.f,.19f);
        NextStep=Time+1.55f;
        UE_LOG(LogTemp,Display,TEXT("DUEL: score round %d totals %d %d hp %d %d"),Duel.Round,Duel.PlayerTotal,Duel.NpcTotal,Duel.PlayerHp(),Duel.NpcHp());
        break;
    case EStep::Score:
        Duel.Advance();
        if(Duel.Step==EStep::Opening){Sum=0;Values.Init(0,5); NextStep=Time+.1f;}
        else{
            Chime(Duel.PlayerTotal>Duel.NpcTotal?523.25f:220.f);
            UE_LOG(LogTemp,Display,TEXT("DUEL: end totals %d %d"),Duel.PlayerTotal,Duel.NpcTotal);
        }
        break;
    default:break;
    }
}
void AAfterHoursMode::HandleKeys(APlayerController* PC,bool HasMouse,float Dt){
    using namespace DiceTable;
    auto Down=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Left=HasMouse && Down(EKeys::LeftMouseButton);
    const bool Right=Down(EKeys::RightMouseButton);
    const bool Space=Down(EKeys::SpaceBar), Enter=Down(EKeys::Enter);
    int W,H; PC->GetViewportSize(W,H);
    FLayout L(W,H);
    if(Down(EKeys::F1) || (Left && !bHide && L.Contains(Pointer,W-35*L.S,L.Top,46,46))){
        if(!bDuel || Duel.Step==EStep::Player) Cancel();
        bDragPending=false; ResetHeld=0;
        bHide=false; bHelp=!bHelp;return;
    }
    if(bHelp){
        if(Left || Right || Space || Enter) bHelp=false;
        return;
    }
    if(bDuel && Duel.Step!=EStep::Player && Duel.Step!=EStep::End) return;
    if(bDragPending){
        DragReroll(HasMouse && !Right && PC->IsInputKeyDown(EKeys::LeftMouseButton),Pointer);
        return;
    }
    if(bHold){
        if(Right || (!HasMouse && !bRelease)) Cancel();
        else MoveHand(Dt,Pointer,!PC->IsInputKeyDown(EKeys::LeftMouseButton));
        return;
    }
    if(bRolling) return;
    if(Down(EKeys::T)){
        ResetHeld=0;
        if(bDuel){bDuel=false;ChangeStage(0);}
        else if(!Trial.Stage) ChangeStage(1);
        else StartDuel();
        return;
    }
    if(!bDuel && Down(EKeys::R)){ChangeStage(Trial.Stage);return;}
    if(bDuel && PC->IsInputKeyDown(EKeys::R)){
        ResetHeld+=Dt;
        if(ResetHeld>.85f && ResetHeld<10.f){StartDuel();ResetHeld=11;}
        return;
    }
    ResetHeld=0;
    if(bDuel && Duel.Step==EStep::End){
        if(Space || Enter || (Left && !bHide && L.Contains(Pointer,L.X,L.Y+90*L.S,230,52))) StartDuel();
        return;
    }
    if(!bDuel && Trial.Outcome!=EOutcome::Playing){
        if(Space || Enter || (Left && !bHide && L.Contains(Pointer,L.X,L.Foot,180,48))){Trial.Continue();ChangeStage(Trial.Stage);}
        return;
    }
    if(Right){Keeps.Reset();return;}
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    for(int i=0;i<5;i++) if(Down(Keys[i]) && Sum) Toggle(SlotFromLeft(PC,i));
    if(bDuel && Sum && (Enter || (Left && !bHide && L.Contains(Pointer,L.CastX(),L.Foot,150,48)))){
        Stand();return;
    }
    const float RollX=bDuel?(Sum?L.RollX():L.X-64*L.S):L.X;
    const float RollW=bDuel && !Sum?353:155;
    if(Space || (Left && !bHide && (bDuel || !Sum) && L.Contains(Pointer,RollX,L.Foot,RollW,48))) Gather(Pointer,true);
    else if(Left && !PC->IsInputKeyDown(EKeys::RightMouseButton)) Press(PC,Pointer);
}
void AAfterHoursMode::TableCheck(APlayerController* PC){
    auto Advance=[this](){++TestPhase; PhaseAt=Time;};
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),true,false);
    };
    int W,H; PC->GetViewportSize(W,H);
    const FVector2D Empty(W*.5f,H*.105f);
    const float Since=Time-PhaseAt;
    if(Time>55){
        UE_LOG(LogTemp,Error,TEXT("DREAM: table check timeout phase %d"),TestPhase);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(bRolling) return;
    if(bHold && bRelease){MoveHand(GetWorld()->GetDeltaSeconds(),Pointer,true);return;}
    switch(TestPhase){
    case 0:
        if(Time>2){Gather(Empty,true);Advance();}
        break;
    case 1:
        Advance(); break;
    case 2:
        if(Since>1.1){
            FVector2D Center;
            for(int i=0;i<5;i++){
                PC->ProjectWorldLocationToScreen(Dice[i]->GetComponentLocation(),Center);
                const int Chosen=Pick(PC,Center);
                if(Chosen!=i) UE_LOG(LogTemp,Error,TEXT("DREAM: expected #%d got #%d at %s"),i,Chosen,*Center.ToString());
            }
            PC->ProjectWorldLocationToScreen(Dice[0]->GetComponentLocation(),Center);
            Press(PC,Center);
            if(!Keeps.Contains(0)){UE_LOG(LogTemp,Error,TEXT("DREAM: 3D pick failed")); Cancel();}
            PC->ProjectWorldLocationToScreen(Dice[2]->GetComponentLocation(),Center);
            Press(PC,Center);
            Shot(TEXT("Selected"));
            Advance();
        }
        break;
    case 3:
        if(Since>.5f){Press(PC,Empty);Advance();}
        break;
    case 4:
        MoveHand(GetWorld()->GetDeltaSeconds(),Empty+FVector2D(W*.14,0),false);
        if(Since>.55){Shot(TEXT("Charge")); Advance();}
        break;
    case 5:
        if(Since>.35){
            Cancel();
            for(int i=0;i<5;i++) if(!Keeps.Contains(i) && !Rest[i].Equals(Dice[i]->GetComponentTransform()))
                UE_LOG(LogTemp,Error,TEXT("DREAM: cancel pose mismatch"));
            for(int i:{1,3,4}) Toggle(i);
            Gather(Empty,true);
            if(bHold || Keeps.Num()!=5) UE_LOG(LogTemp,Error,TEXT("DREAM: all kept failed"));
            for(int i:{1,3,4}) Toggle(i);
            Press(PC,Empty); Advance();
        }
        break;
    case 6:
        MoveHand(GetWorld()->GetDeltaSeconds(),Empty-FVector2D(W*.12,0),Since>.34);
        if(bRolling) Advance();
        break;
    case 7:
        Shot(TEXT("Held")); Advance(); break;
    case 8:
        if(Since>.5){ChangeStage(1);Gather(Empty,true);Advance();}
        break;
    case 9:
        if(Since<.5) break;
        if(Trial.Outcome==DiceTable::EOutcome::Playing){
            if(Trial.Rolls==1) Shot(TEXT("Trial"));
            int Best=Values[0];
            int Counts[7]={};
            for(int N:Values) if(++Counts[N]>Counts[Best]) Best=N;
            for(int i=0;i<5;i++) if(Keeps.Contains(i)!=(Values[i]==Best)) Toggle(i);
            Gather(Empty,true);
            PhaseAt=Time;
        }else{
            Shot(TEXT("Verdict"));
            Gather(Empty,true);
            if(bHold) UE_LOG(LogTemp,Error,TEXT("DREAM: input after verdict"));
            Advance();
        }
        break;
    case 10:
        if(Since>.75){
            Trial.Continue();ChangeStage(Trial.Stage);
            if(Sum || Keeps.Num() || Trial.Rolls || bRolling || bHold) UE_LOG(LogTemp,Error,TEXT("DREAM: dirty replay"));
            UE_LOG(LogTemp,Display,TEXT("DREAM: table check completed"));
            FPlatformMisc::RequestExit(false);
            Advance();
        }
        break;
    }
}


// Full physics match, including one stand without a reroll and an input-driven hold.
void AAfterHoursMode::DuelCheck(APlayerController* PC){
    using namespace DiceTable;
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),true,false);
    };
    if(Time>155){
        UE_LOG(LogTemp,Error,TEXT("DUEL: timeout")); FPlatformMisc::RequestExit(false);return;
    }
    if(Time<PhaseAt || bRolling) return;
    if(Duel.Step==EStep::Decide) return;
    if(Duel.Step==EStep::Score && TestPhase!=8){
        Shot(TEXT("Exchange")); TestPhase=8;return;
    }
    if(Duel.Step==EStep::Player && TestPhase==0){
        Shot(TEXT("Opening")); TestPhase=1;PhaseAt=Time+.45;return;
    }
    if(TestPhase==1){
        bHelp=true; Shot(TEXT("HowTo")); TestPhase=2;PhaseAt=Time+.35;return;
    }
    if(TestPhase==2) {bHelp=false;TestPhase=3;}
    if(Duel.Step==EStep::End){
        if(TestPhase!=9){Shot(TEXT("Result")); TestPhase=9;PhaseAt=Time+.65;return;}
        StartDuel();
        if(Duel.PlayerHp()!=Duel.Life || Duel.NpcHp()!=Duel.Life || Duel.Round!=1 || Sum || !Keeps.IsEmpty())
            UE_LOG(LogTemp,Error,TEXT("DUEL: invalid reset"));
        UE_LOG(LogTemp,Display,TEXT("DUEL: check completed"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(Duel.Step!=EStep::Player) return;
    if(bHold){MoveHand(GetWorld()->GetDeltaSeconds(),Pointer,true);return;}
    if(!Sum){
        if(Duel.Rolls!=0 || !Keeps.IsEmpty() || Values.ContainsByPredicate([](int V){return V!=0;}))
            UE_LOG(LogTemp,Error,TEXT("DUEL: inherited opposite hand"));
        Gather(Pointer,true); TestPhase=3;return;
    }
    if(TestPhase==4){
        if(Duel.Round==1){
            int W,H; PC->GetViewportSize(W,H);
            const FVector2D Empty(W*.5f,H*.105f);
            Press(PC,Empty);
            if(!bDragPending) UE_LOG(LogTemp,Error,TEXT("DUEL: missed drag start"));
            DragReroll(false,Empty);
            if(bHold || bDragPending || Keeps.Num()!=2) UE_LOG(LogTemp,Error,TEXT("DUEL: spent reroll on tap"));
            Press(PC,Empty); DragReroll(true,Empty+FVector2D(24,0));
            if(!bHold) UE_LOG(LogTemp,Error,TEXT("DUEL: drag failed"));
            Cancel();
            UE_LOG(LogTemp,Display,TEXT("DUEL: tap and drag checked"));
        }
        Gather(Pointer,true);TestPhase=5;return;
    }
    if(Duel.Rolls==1 && Duel.Round!=2){
        if(Duel.Round>1) Shot(TEXT("Response"));
        int Mask=Duel.Round==1?5:BestKeepMask(Values);
        if(Mask!=31){
            for(int i=0;i<5;i++) if(Mask & (1<<i)){
                FVector2D P;
                PC->ProjectWorldLocationToScreen(Dice[i]->GetComponentLocation(),P);
                Press(PC,P);
                if(!Keeps.Contains(i)) UE_LOG(LogTemp,Error,TEXT("DUEL: pick failed %d"),i);
            }
            if(Duel.Round==1) Shot(TEXT("KeptDice"));
            TestPhase=4; PhaseAt=Time+.5;return;
        }
    }
    if(TestPhase!=6){
        Shot(TEXT("Ready"));
        if(Duel.Rolls==Duel.MaxRolls){
            Gather(Pointer,true);
            if(bHold) UE_LOG(LogTemp,Error,TEXT("DUEL: exceeded roll limit"));
        }
        TestPhase=6;PhaseAt=Time+.4;return;
    }
    Stand();
}
