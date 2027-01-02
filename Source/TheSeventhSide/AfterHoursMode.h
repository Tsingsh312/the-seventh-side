#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "DiceRound.h"
#include "DiceDuel.h"
#include "FloorPlay.h"
#include "SceneKey.h"
#include "CombatGauge.h"
#include "TableMusic.h"
#include "StoryText.h"
#include "RivalSeat.h"
#include "ThrowPose.h"
#include "OpeningStage.h"
#include "AfterHoursMode.generated.h"

class ACameraActor;
// True only for check runs that ask to see the rival in its old light.
bool ShownBright();
class UProceduralMeshComponent;
class UAudioComponent;
class USoundWaveProcedural;
namespace DiceTable { struct FSet; }
struct FHandShow;
namespace DiceTable {struct FHandPose;}

UCLASS()
class THESEVENTHSIDE_API AAfterHoursMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAfterHoursMode();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void MusicBeat(DiceTable::Sound::EBeat Beat);
    void StopMusicBeat();
private:
    DiceTable::FTrial Trial;
    FString Status;
    TArray<int32> Values;
    TSet<int32> Keeps;
    bool bRolling=false;
    int32 Attempts=0;
    float Power=0; bool bHide=false;
    friend class AAfterHoursHUD;
    friend struct FRackProbe; // TableRackTests.cpp
    UPROPERTY() TObjectPtr<ACameraActor> Cam;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Dice;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> OtherDice;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> DisplayDice;
    // Outlines belong to the physical dice, even when the two racks trade places.
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> KeepGlows;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RivalGlows;
    // The player may lay out more dice than the rival. Spares stay hidden.
    static constexpr int32 RackSize=DiceTable::FFloorHand::Table;
    uint8 GlowModes[2*RackSize]={};
    int32 GlowHover=INDEX_NONE;
    bool CanGlowHover() const;
    void CreateKeepGlows();
    void SyncKeepGlows();
    FString OtherPrints[RackSize];
    int32 TableCount() const;
    bool bDrawing=false;
    bool StepDraw();
    void ThrowDrawn(int32 Slot);
    void FinishLanding();
    bool bRivalRack=false,bCollectNpc=false;
    void SetRack(bool Rival);
    void StowRack();
    void PrepareRack();
    void SetRackLift(float Alpha);
    void UpdateDisplay(APlayerController* PC,float Dt);
    void AtlasInput(APlayerController* PC,bool HasMouse);
    void AtlasCheck();
    void OpenDie(int32 Slot);
    void CloseDie();
    void RotateDisplay(int32 Index,FVector2D Motion);
    void DisplayInput(APlayerController* PC,bool HasMouse);
    // Reward, shop, bag and workshop screens share the table and its models.
    bool DeskAction(DiceTable::EFloorAction Action,int32 Arg);
    void DeskPress();
    void DeskCheck(APlayerController* PC);
    void TurnDisplay(int32 Index,int32 Face);
    void MagnetFace(int32 Index,int32 Side,bool SnapToFace);
    void StepFace(int32 Index,int32 Horizontal,int32 Vertical);
    void MarkFace(int32 Index,int32 Side,bool Preview);
    void DressDeskDie(UProceduralMeshComponent* Mesh,const DiceTable::FFloorDie& Die);
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Heap;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> HeapGlows;
    UPROPERTY() TObjectPtr<class UBoxComponent> HeapFence;
    TArray<FString> HeapPrints;
    FIntVector HeapKey=FIntVector(-1,-1,-1);
    FTransform HeapGlowPose[2];
    int32 HeapGlowOf[2]={INDEX_NONE,INDEX_NONE};
    int32 HeapOut=0, HeapHover=INDEX_NONE, RackVeil=0;
    struct FReturningDie {
        int32 BagIndex=INDEX_NONE;
        FTransform From=FTransform::Identity;
        float Age=0;
    };
    FReturningDie Returning[2];
    int32 HeldDisplay[2]={INDEX_NONE,INDEX_NONE};
    float HeapStart=0;
    bool bHeapShown=false,bHeapStill=false;
    UProceduralMeshComponent* MakeDie();
    void SyncHeap();
    void SyncHeapGlows();
    void DropHeapDie(int32 Index);
    // Five dice thrown for real in the practice room. Input waits for them.
    struct FTrialThrow {
        static constexpr int32 Count=5;
        // Mask is being thrown, Loose has yet to come to rest. The five then
        // stay on the felt, showing the values in Laid.
        int32 Mask=0, Loose=0, Hover=INDEX_NONE;
        int32 Side[Count]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
        TArray<int32> Before, Laid;
        FTransform Rest[Count];
        FQuat Turn[Count];
        float TurnAt[Count]={-1,-1,-1,-1,-1};
        bool bFinal=false, bHand=false;
        float Start=0, Calm=0, Scored=-100;
    };
    FTrialThrow TrialThrow;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> TrialGlows;
    uint8 TrialGlowModes[FTrialThrow::Count]={};
    void BeginTrial(int32 Mask,const TArray<int32>& Before,bool Final);
    void TickTrial();
    void DressTrial(int32 Index);
    void LayTrial();
    void TossTrial(int32 Index,bool FromHand);
    void ToggleTrial(int32 Index);
    int32 TrialFromLeft(APlayerController* PC,int32 Index) const;
    void SyncTrialGlows();
    // A second die made from the first, in the mirror room or by carbon paper.
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Twin;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TwinFrame;
    float TwinAge=-1;
    void TickTwin();
    void Reflect(float Before,float Age);
    FVector OnScreen(double X,double Y,double Depth) const;
    float DeskCleared=-1;
    int32 PointedDie(int32 Count) const;
    int32 HeapUnderPointer() const {return bHeapShown?PointedDie(HeapOut):INDEX_NONE;}
    void VeilRack(bool Hide);
    int32 DisplayUnderPointer() const;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Fire;
    float Still=0, Elapsed=0, Time=0, Charge=0;
    bool bHold=false,bAuto=false,bRelease=false,bTableCheck=false;
    int32 Hover=INDEX_NONE, Sum=0;
    float Aim=0;
    FTransform Rest[RackSize];
    FQuat Grip[RackSize];
    FVector2D Pointer=FVector2D::ZeroVector;
    void Toggle(int32 Slot);
    int32 SlotFromLeft(APlayerController* PC,int32 Index) const;
    bool bDragPending=false;
    float DragAt=0;
    void DragReroll(bool Held,FVector2D Cursor);
    int32 Pick(APlayerController* PC,FVector2D Cursor,bool bForHover=false) const;
    void Press(APlayerController* PC,FVector2D Cursor);
    void Gather(FVector2D Cursor,bool Quick);
    // -ThrowFair, see ThrowFair.h.
    TSharedPtr<struct FThrowFair> Fair;
    int32 FairDice=0;
    bool bFairNpc=false;
    bool FairTick(float Dt);
    bool NpcThrows() const {return FairDice?bFairNpc:bDuel && Duel.NpcSide();}
    void MoveHand(float Dt,FVector2D Cursor,bool Released);
    // The dice in the throwing hand; see ThrowPose.h.
    DiceTable::FPour Pour;
    // Cocked dice waiting to be flicked, or drawn ones to be put down.
    TArray<DiceTable::FToss> Tosses;
    float TossAge=0;
    int32 TossBatch=0;
    void QueueToss(int32 Slot,bool bDraw);
    void TickTosses(float Dt);
    DiceTable::EThrowStyle ThrowStyleNow() const;
    void StartPour();
    // Keeps held dice where the palm is and lets go of those whose time has come.
    void TickPour();
    void Cancel();
    void TableCheck(APlayerController* PC);
    void ChangeStage(int32 Stage);
    DiceTable::FDuel Duel;
    bool bDuel=true,bHelp=false,bDuelCheck=false;
    float NextStep=0, ResetHeld=0;
    void Chime(float PitchHz,float Gain=.14f);
    void StartDuel();
    void Stand();
    void UpdateDuel(float Dt);
    void DuelCheck(APlayerController* PC);
    void HandleKeys(APlayerController* PC,bool HasMouse,float Dt);
    bool bFloor=false,bFloorCheck=false;
    DiceTable::FFloorPlay Floor;
    FString Prints[RackSize];
    bool bExamples=true,bTrails=true;
    void LoadPreferences();
    void SavePreferences() const;
    bool CanSaveRun() const;
    bool HasSavedRun() const;
    bool SaveRun();
    bool LoadRun();
    bool bRunUsedBackup=false;
    void StartFloor();
    void StartRun(bool Tutorial);
    void EnterFight();
    void FloorLand();
    void ShowLesson(DiceTable::FFloorLesson::ECue Cue);
    void DismissLesson(bool Skip);
    void FloorCast();
    void TickCues();
    // The setting around the table, built from code. See Scenery.h.
    DiceTable::FSceneKey Scene;
    struct FScenePart {
        UProceduralMeshComponent* Mesh;
        FVector Axis;
        float Degrees, Period, Phase;
        bool bSpin;
        FName Name=NAME_None;
        FVector RestAt=FVector::ZeroVector;
    };
    struct FSceneLamp { class UPointLightComponent* Light; float Candela, Flicker; };
    TArray<FScenePart> SceneParts;
    TArray<FSceneLamp> SceneLamps;
    UPROPERTY() TArray<TObjectPtr<AActor>> SceneActors;
    UPROPERTY() TArray<TObjectPtr<AActor>> PoolActors;
    UPROPERTY() TObjectPtr<class USkyLightComponent> SkyFill;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Mist;
    FVector SceneEye=FVector::ZeroVector, SceneLook=FVector::ForwardVector;
    // The dark of the current scene, laid behind words set on it.
    FLinearColor SceneShade=FLinearColor(.007f,.012f,.017f);
    double SceneClock=0;
    bool bSceneReady=false;
    struct FRoomView {
        TArray<FVector> Eyes, Goods;
        TArray<FRotator> Angles;
        FVector Bin=FVector::ZeroVector, Velocity=FVector::ZeroVector;
        FRotator Speed=FRotator::ZeroRotator;
        int32 Stop=INDEX_NONE;
        float Labels=0, Remaining=0, GearLift=0;
        bool bInside=false;
        struct FStock {
            FQuat Pose=FQuat::Identity;
            int32 Kind=INDEX_NONE;
            float Lift=0, SoldAge=0;
            FTransform SoldFrom=FTransform::Identity;
            bool bHeld=false;
        };
        FStock Stock[3];
    } RoomView;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> StockDice;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> CarvingTools;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Curtain;
    UProceduralMeshComponent* RoomMesh();
    UProceduralMeshComponent* RoomTool(const DiceTable::FSet& Set);
    bool BeginRoomAct(int32 Option);
    void TickRoomAct(APlayerController* PC,float Dt);
    void UpdateRoom(float Dt);
    void GlideRoom(int32 Target,float Dt);
    void UpdateCounter(float Dt);
    void Drape(float Age);
    void Engrave(int32 Index,float Before,float Age);
    int32 StockOption(int32 Slot) const;
    struct FDeskTest {
        int32 Gold=0, Count=0, Paid=0, HP=0, Commits=0, Expected=0;
        int32 One=INDEX_NONE, Two=INDEX_NONE, Kind=INDEX_NONE, Had=0;
        FString First, Second;
        FVector Eye=FVector::ZeroVector;
        FQuat Rotation=FQuat::Identity;
        double Move=0, Degrees=0;
        bool bTracking=false, bTurn=false, bVeil=false, bCut=false, bMirror=false, bTwin=false;
        int32 Part=0;
    } DeskTest;
    // Seconds into the opening shot, or negative in play.
    float Opening=-1, SceneAt=0;
    bool bOpeningRush=false;
    int32 SceneStop=INDEX_NONE, SceneStep=0;
    static constexpr float OpeningHold=.85f;
    static constexpr float OpeningSpan=2.15f;
    DiceTable::FStoryStage StoryView;
    int32 FolioBits=0;
    struct FStoryLamp {
        TWeakObjectPtr<class ULightComponent> Light;
        float Base;
        bool bShared;
    };
    TArray<FStoryLamp> StoryPool;
    bool bStoryCheck=false, bStoryGallery=false, bStoryManual=false;
    int32 StoryIndex=0, StoryLast=INDEX_NONE;
    float StoryWait=-1;
    void SaveFolio() const;
    bool StoryEnabled() const;
    void StoryFight();
    void TravelStory(DiceTable::FSceneKey To,DiceTable::EShot Next,bool Room=false);
    void BeginStory(DiceTable::EShot Kind);
    void StoryResult();
    void StoryLights(float Value,bool Loss);
    void PoseStory();
    bool TickStory(APlayerController* PC,float Dt);
    bool StoryCardInput(APlayerController* PC,bool HasMouse);
    void CaptureStory();
    // The story after a run and the page with the dice it brings.
    bool BeginChapter();
    // The same story again from the atlas, with nothing to take at the end.
    void ReplayChapter(int32 Id);
    void PoseChapter();
    float ChapterDip() const;
    void OpenReveal();
    void TickReveal(APlayerController* PC,float Dt);
    void KeepNewDice();
    // -ChapterShot=1,10 photographs those chapters through the real hand-over.
    TArray<int32> ChapterShots;
    int32 ChapterShot=0, ChapterShotLast=INDEX_NONE;
    void ChapterCheck();
    UProceduralMeshComponent* DisplayDie(int32 Index);
    void StoryGallery(APlayerController* PC,float Dt);
    FOpeningStage SkyStage;
    FOpeningFlow Flow;
    // The camera is still on its way down; the table waits.
    bool OpeningBusy() const { return Flow.Busy() || Opening>=0; }
    bool OpeningShown() const;
    void HoldOpening();
    void ReleaseOpening();
    void DropOpening();
    void PoseOpening();
    void PoseDive(float Down);
    void LandOpening();
    void SetTable();
    void TickOpening(APlayerController* PC,float Dt);
    // True while the check has posed this frame itself.
    bool FlowCheck(APlayerController* PC,float Dt);
    void SkyProof(APlayerController* PC);
    void SetSkyDie(bool Show,int32 Cracks=0);
    void PoseSky(float Age);
    // Language of the story text alone. Kept with the other settings.
    bool bEnglish=false;
    void ReplayWorld();
    void FindPool();
    void SetScene(const DiceTable::FSceneKey& Key);
    void SyncScene();
    void TickScene(float Dt);
    void OpenScene();
    void PoseCamera();
    int32 CheckPages=0; // QA only, survives StartFloor within this process
    void TravelTale();
    void GlideTale(float Fade);
    void PoseTale(float Dt);
    void TaleInput(APlayerController* PC,bool Left,bool Right);
    void TaleCheck(APlayerController* PC);
    // The opening boon. BoonDone is the hand-over to the opening shot.
    void BoonAction(DiceTable::EFloorAction Action,int32 Arg);
    void BoonInput(APlayerController* PC,bool Left,bool Right);
    void BoonDone();
    void RecordRunEnd();
    void BoonCheck(APlayerController* PC);
    // Room talk. Check modes skip it unless -TalkCheck asks for it.
    bool TalkOn() const;
    bool TalkReady() const;
    void TalkInput(APlayerController* PC,bool Left,bool Right);
    void CloseTalk();
    void TalkCheck(APlayerController* PC);
    void PoseTalk(float Dt);
    bool bTalkCheck=false;
    // -TalkSoak presses the buttons over and over; -TalkFilm records one visit.
    void TalkSoak();
    void TalkFilm();
    bool bTalkFilm=false;
    // -FloorCheck -FlowCheck -FlowFilm records a run from the desk to the tray.
    bool bFlowFilm=false;
    void SceneShots();
    // The rival's hands, for those who have been modelled. Presentation only.
    TSharedPtr<FHandShow> Hands;
    bool HandsOn() const;
    void TickHands(float Dt);
    // Takes the throwing hand out of its own rhythm and puts it round the dice.
    void FollowThrow(FHandShow& H,float Dt,bool bReady,DiceTable::FHandPose* Drawn);
    // The player's own right hand, there only while it has dice to deal with.
    TSharedPtr<struct FHeroShow> Hero;
    void TickHero(float Dt);
    float HudFade() const;
    // The rival taking its seat as a fight begins; see RivalSeat.h.
    DiceTable::FSeat Chair;
    // False while a menu or a card has the table; the sitting waits with it.
    // The shade over the far side of the table, laid on by the camera.
    void ShadeFar();
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> FarShade;
    bool Seating() const {return Chair.Sitting() && HandsOn() && !StoryView.bCard && !Floor.bBag && !Floor.bGear &&
        !Floor.bPaused && !bHelp && Floor.Route.PendingGear<0 && Floor.View.Slot<0 && Floor.Screen()==DiceTable::EDesk::None;}
    void BeginSeat();
    // The one answer to "has the camera come to rest?" for the sitting: nobody is
    // drawn, nothing advances and no press skips it until this is false.
    bool CameraMoving() const {return OpeningBusy();}
    bool SeesCollar(float Raised) const;
    void HandShots();
    void HandCapture();
    bool PerfCheck();
    void LoadFinishes();
    void TunePicture();
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Finishes;
    FVector2D PictureSize=FVector2D::ZeroVector;
    FIntVector PicturePace=FIntVector::ZeroValue;
    float PictureAt=0;
    // A resting die rolling over to another of its faces.
    struct FTurnOver {
        FQuat From, To;
        FVector At;
        float Age=0, Delay=0;
        int32 Was=0, Now=0;
        bool bOn=false, bDone=false;
        static constexpr float Span=.34f, Hold=.62f;
    };
    FTurnOver Turns[RackSize];
    void TurnOver(int32 Slot,int32 Side,int32 Was,int32 Now,float Delay);
    void TickTurns(float Dt);
    void SettleTurns();
    // A die held up to the camera while its faces are recut one by one.
    struct FFaceShow {
        int32 Slot=INDEX_NONE, Key=INDEX_NONE, Cut=0;
        FTransform Base;
        static float TurnTime(float Step){return FMath::Min(.22f,Step*.45f);}
        static float CutTime(float Step){return TurnTime(Step)+.05f;}
    };
    FFaceShow FaceShow;
    void ShowFaces(int32 Key,int32 Slot,const FString& Before,TConstArrayView<DiceTable::FFaceShift> Shifts,
                   float Age,float Step,float Back=0,float Rise=0);
    void ReadRecords();
    void SaveChapters() const;
    void RecordVictory();
    void SyncRetained();
    void FloorTick(float Dt);
    void ResolveDiePress(float Dt,int32 Target,bool Held,bool Released);
    void FloorInput(APlayerController* PC,bool HasMouse,float Dt);
    void FloorAction(DiceTable::EFloorAction Action,int32 Arg=0);
    bool RunSaveCheck();
    struct FCueTest {
        int32 Case=0, Step=0, Strikes=0, Seen=0, Total=0, Tries=0, LastCue=INDEX_NONE;
        float Started=0, LastStart=-1;
        int32 Grown=0;
        bool bCopied=false;
        bool bTurned=false, bTossed=false;
    } CueTest;
    bool RunCueCheck();
    bool RunRivalCheck();
    bool RunMenuAction(DiceTable::EFloorAction Action,int32 Arg);
    void FloorCheck(APlayerController* PC,float Dt);
    void Paint(int32 Slot,const FString& Numbers);
    FVector2D Start=FVector2D::ZeroVector;
    UFUNCTION()
    void Collide(UPrimitiveComponent* HitComponent,AActor* OtherActor,UPrimitiveComponent* OtherComp,FVector Impulse,const FHitResult& Hit);
    double LastContact=-1;
    bool bQuiet=false;

    // Sound and impact. None of this feeds back into the rules.
    bool bShake=true, bAnswerHeard=true, bSwung=true;
    int32 Volume=4, Ambience=4;
    int32 ClimbStep=0, RankHeard=0, BedLayer=0;
    float JoltSize=0, JoltAge=0, HitStop=0, BedGain=0;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> BedVoice;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> BedWave;
    int32 Music=4;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicVoice;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> MusicWave;
    TSharedPtr<DiceTable::Sound::FMusicStream,ESPMode::ThreadSafe> MusicStream;
    void TickMusic();
#if WITH_DEV_AUTOMATION_TESTS
    void RunMusicCheck();
#endif
    float Loudness() const;
    void PlayPCM(TConstArrayView<int16> PCM,int32 Hz,float Gain,float Pitch=1.f);
    void PlayClip(int32 Clip,float Gain,float Pitch=1.f);
    void Knock(const UPrimitiveComponent* Die,bool Felt,float Gain);
    void SoundCue(const DiceTable::FProcCue& Cue);
    void SoundRow();
    void SoundBlow();
    void SoundAnswer(float Age);
    void Jolt(float Size,float Pause);
    void TickJolt(float Dt);
    void TickBed();
    int32 TestPhase=0;
    double PhaseAt=0;
    void Arrange();
    void SetupDice();
    void Launch(int32 Slot,float Force,float Bias,bool FromHand=false,float Toward=0);
    void Throw(float Force,float Bias);
    void Check(float Dt);
};
UCLASS()
class THESEVENTHSIDE_API AAfterHoursHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> IconSheet;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTexture2D>> Posters;
    float PortraitFocus[3]={};
    float RowFocus[8]={};
    FVector2D HomeLean=FVector2D::ZeroVector;
    int32 LastMenu=INDEX_NONE;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> FocusMask;
    FIntPoint FocusSize=FIntPoint::ZeroValue;
    DiceTable::FFloorLesson::ECue MaskCue=DiceTable::FFloorLesson::ECue::None;
    FVector2D FocusCaption=FVector2D::ZeroVector;
    // The opponent above, the player below.
    DiceTable::FGaugeState Gauges[2];
    int32 GaugeFight=INDEX_NONE;
    FVector2D BadgeCenters[DiceTable::FFloorHand::Table]={};
    void DrawLesson(AAfterHoursMode& G);
    void DrawRoomMap(AAfterHoursMode& G);
    void DrawGear(AAfterHoursMode& G);
    void DrawHeroes(AAfterHoursMode& Mode);
    void DrawTale(AAfterHoursMode& Mode);
    void DrawRoomTalk(AAfterHoursMode& Mode);
    void DrawBoon(AAfterHoursMode& Mode);
    // Stands in for the painted sky until the opening shot lands.
    void DrawArchives(AAfterHoursMode& Mode);
    void DrawAtlas(AAfterHoursMode& Mode);
    void DrawReference(AAfterHoursMode& Mode);
    void DrawCombat(AAfterHoursMode& Mode);
    void DrawFloor(AAfterHoursMode& Mode);
    void DrawDisplay(AAfterHoursMode& Mode);
    void DrawDesk(AAfterHoursMode& Mode);
    void DrawStory(AAfterHoursMode& G);
    void DrawStoryCard(AAfterHoursMode& G);
    void DrawReveal(AAfterHoursMode& G);
};
