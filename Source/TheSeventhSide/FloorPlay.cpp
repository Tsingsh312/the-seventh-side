#include "FloorPlay.h"
#include "FloorHeroes.h"
#include "FloorGear.h"
#include "Kismet/KismetSystemLibrary.h"
#include "AfterHoursMode.h"
#include "StoryTales.h"
#include "TableSound.h"
#include "DiceGeometry.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"

using namespace DiceTable;

static FString MementoFile(){
    return FPaths::ProjectSavedDir()/TEXT("FirstFloorSouvenirs.txt");
}

static FString PreferenceFile(){
    return FPaths::ProjectSavedDir()/TEXT("PoolPreferences.txt");
}

static FString FolioFile(){return FPaths::ProjectSavedDir()/TEXT("Folio.txt");}
static FString ChapterFile(){return FPaths::ProjectSavedDir()/TEXT("Chapters.txt");}
static FString RunsFile(){return FPaths::ProjectSavedDir()/TEXT("Runs.txt");}

void AAfterHoursMode::ReadRecords(){
    Floor.Pages=bFloorCheck?CheckPages:TaleBook::Read(TaleBook::Path(false));
    StoryLights(1.f,false);
    StoryView={};
    if(!bStoryManual) FolioBits=0;
    else Story::ReadFolio(FolioBits,Floor);
    StoryLast=INDEX_NONE;
    bOpeningRush=false;
    FString Text;
    if(!bFloorCheck && FFileHelper::LoadFileToString(Text,*FolioFile())){
        FolioBits=FCString::Atoi(*Text);
        Story::ReadFolio(FolioBits,Floor);
    }
    if(bFloorCheck){
        int32 Open=3;
        FParse::Value(FCommandLine::Get(),TEXT("PoolDepth="),Open);
        for(int32& D:Floor.Depth) D=FMath::Clamp(Open,0,3);
        Floor.Chapters=FChapters{};
        Floor.Chapters.Reached=Floor.Chapters.Shown=FChapters::Upto(Open);
    }else{
        FString Line;
        Floor.Chapters=FChapters{};
        if(!FFileHelper::LoadFileToString(Line,*ChapterFile()) || !Floor.Chapters.Read(Line)){
            // The first start with chapters: take over what the folio already holds.
            Floor.Chapters=FChapters::Inherit(Floor.Records,Floor.Depth);
            SaveChapters();
        }
    }
    // Saves from before the marker count once they hold any trace of a finished run.
    // -FirstRun lets a check watch the opening with nothing to choose.
    // A check has no history of its own, whatever depth it was given.
    Floor.bPlayedBefore=bFloorCheck ? !FParse::Param(FCommandLine::Get(),TEXT("FirstRun"))
        : FPaths::FileExists(RunsFile()) || Floor.Records || Floor.Deepest() || Floor.Chapters.Reached;
}

void AAfterHoursMode::RecordRunEnd()
{
    Floor.bPlayedBefore=true;
    if(!bFloorCheck && !FFileHelper::SaveStringToFile(TEXT("1"),*RunsFile()))
        UE_LOG(LogTemp,Warning,TEXT("Cannot save run count"));
}

// A boon taken or passed up both end here: the page is put away and the first
// fight begins: through the painting if it is up, straight there if not.
void AAfterHoursMode::BoonDone()
{
    Floor.BoonPick=Floor.BoonDie=Floor.BoonSide=INDEX_NONE;
    Floor.Hits.Reset();
    StoryView.Guard=.18f;
    Floor.bBoonSeen=true;
    if(Flow.Busy()) ReleaseOpening();
    else EnterFight();
}

void AAfterHoursMode::BoonAction(EFloorAction Action,int32 Arg)
{
    using A=EFloorAction;
    auto& F=Floor;
    auto& R=F.Route;
    const int32 Id=F.BoonPick;
    // Only the three cards slide away; a sub-page just closes.
    auto Stow=[&](){
        Flow.Cards.Reset();
        if(F.BoonPick<0) for(const int32 Shown:R.BoonOffer()) Flow.Cards.Add(Shown);
    };
    auto Take=[&](int32 Boon,int32 Die=INDEX_NONE,int32 Side=INDEX_NONE,int32 Pip=0){
        Stow();
        if(!R.TakeBoon(Boon,Die,Side,Pip)) return;
        UE_LOG(LogTemp,Display,TEXT("BOON: take %d"),Boon);
        Chime(659.f,.11f);
        BoonDone();
    };
    if(Action==A::BoonSkip && Id<0){
        Stow();
        R.bBoonOpen=false;
        UE_LOG(LogTemp,Display,TEXT("BOON: nothing"));
        Chime(294.f,.11f);
        BoonDone();
    }else if(Action==A::BoonCard && Id<0 && R.BoonOffer().Contains(Arg)){
        if(Arg==R.BoonExtra || Arg==R.BoonKnife || Arg==R.BoonWager || Arg==R.BoonTrade){
            F.BoonPick=Arg;
            F.Hits.Reset();
            Chime(392.f,.08f);
        }else Take(Arg);
    }else if(Action==A::BoonBack && Id>=0){
        if(F.BoonSide>=0) F.BoonSide=INDEX_NONE;
        else if(F.BoonDie>=0) F.BoonDie=INDEX_NONE;
        else F.BoonPick=INDEX_NONE;
        F.Hits.Reset();
        Chime(294.f,.08f);
    }else if(Action==A::BoonSub && Id>=0){
        if(Id!=R.BoonKnife){Take(Id,Arg);return;}
        if(F.BoonDie<0){if(R.BoonCarvable(Arg)) F.BoonDie=Arg;}
        else if(F.BoonSide<0){if(Arg>=0 && Arg<6) F.BoonSide=Arg;}
        else{Take(Id,F.BoonDie,F.BoonSide,Arg);return;}
        F.Hits.Reset();
        Chime(392.f,.08f);
    }
}

void AAfterHoursMode::BoonInput(APlayerController* PC,bool Left,bool Right)
{
    using A=EFloorAction;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Sub=Floor.BoonPick>=0;
    if(Down(EKeys::Escape)){FloorAction(Sub?A::BoonBack:A::Pause);return;}
    if(Down(EKeys::F5)){FloorAction(A::SaveRun);return;}
    if(Down(EKeys::F9) && Floor.bHasSave){FloorAction(A::LoadRun);return;}
    if(Right && Sub){FloorAction(A::BoonBack);return;}
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    for(int32 I=0;I<6;++I) if(Down(Keys[I])){
        // The number keys follow the order on the page.
        int32 Seen=0;
        for(const auto Hit:Floor.Hits)
            if((Hit.Action==A::BoonCard || Hit.Action==A::BoonSub) && Seen++==I){FloorAction(Hit.Action,Hit.Arg);return;}
        return;
    }
    if(!Left) return;
    for(const auto Hit:Floor.Hits) if(Hit.Contains(Pointer)){FloorAction(Hit.Action,Hit.Arg);return;}
}

void AAfterHoursMode::SaveChapters() const
{
    if(!bFloorCheck && !FFileHelper::SaveStringToFile(Floor.Chapters.Print(),*ChapterFile()))
        UE_LOG(LogTemp,Warning,TEXT("Cannot save chapters"));
}

void AAfterHoursMode::RecordVictory(){
    const auto& R=Floor.Route;
    Floor.Records|=1<<(6+R.BossId);
    const int32 Side=2*(R.Layer-1)+int32((uint32(Floor.Seed)>>R.Layer)&1u);
    Floor.Records|=1<<Side;
    if(R.Layer==3) Floor.Unlocked=FMath::Max(Floor.Unlocked,FMath::Min(3,R.Difficulty+1));
    Floor.Depth[Floor.Hero]=FMath::Max(Floor.Depth[Floor.Hero],R.Layer);
    FolioBits=Story::VictoryFolio(FolioBits,Floor);
    SaveFolio();
    Floor.Chapters.Reach(Floor.Hero,R.Layer,R.BossId);
    SaveChapters();
}

void AAfterHoursMode::SaveFolio() const
{
    if(!bFloorCheck && !FFileHelper::SaveStringToFile(FString::FromInt(FolioBits),*FolioFile()))
        UE_LOG(LogTemp,Warning,TEXT("Cannot save records"));
}

void AAfterHoursMode::LoadPreferences(){
    FString Line;
    Sound::FPreferences P;
    if(!bFloorCheck && FFileHelper::LoadFileToString(Line,*PreferenceFile()) && P.Read(Line)){
        bQuiet=!P.bSound;
        bTrails=P.bTrails;
        bExamples=P.bExamples;
        bShake=P.bShake;
        Volume=P.Volume;
        Ambience=P.Ambience;
        Music=P.Music;
        bEnglish=P.bEnglish;
    }
    if(bFloorCheck) bEnglish=FParse::Param(FCommandLine::Get(),TEXT("StoryEnglish"));
    Story::SetEnglish(bEnglish);
}
void AAfterHoursMode::SavePreferences() const {
    if(!bFloorCheck){
        const Sound::FPreferences P{!bQuiet,bTrails,bExamples,bShake,Volume,Ambience,Music,bEnglish};
        if(!FFileHelper::SaveStringToFile(P.Print(),*PreferenceFile()))
            UE_LOG(LogTemp,Warning,TEXT("Cannot save pool preferences"));
    }
}

void AAfterHoursMode::StartFloor()
{
    bFloor=bDuel=true;
    bHide=bHelp=false;
    ResetHeld=0;
    DropOpening();
    const int32 LastHero=Floor.Hero;
    Floor=FFloorPlay{};
    Floor.Hero=LastHero;
    ReadRecords();
    Opening=-1;
    Chair=DiceTable::FSeat();
    PoseCamera();
    Floor.bSelecting=true;
    Floor.MenuPointer=Pointer;
    Floor.bHasSave=HasSavedRun();
    bCollectNpc=bDragPending=bRolling=bHold=bRelease=bDrawing=false;
    Duel=FDuel{};
    Keeps.Reset(); Sum=0; Values.Init(0,5);
    StowRack();
    if(bFloorCheck && !bStoryManual && !bFlowFilm && (!FParse::Param(FCommandLine::Get(),TEXT("HeroCheck")) || TestPhase==9)){
        int32 Selected=LastHero;
        FParse::Value(FCommandLine::Get(),TEXT("Hero="),Selected);
        Floor.Hero=FMath::Clamp(Selected,0,FFloorHeroes::HeroCount-1);
        StartRun(false);
    }
}

void AAfterHoursMode::StartRun(bool Tutorial)
{
    if(!Floor.bSelecting) return;
    Floor.bSelecting=false;
    Floor.bLesson=Tutorial;
    UE_LOG(LogTemp,Display,TEXT("HERO: selected %d tutorial=%d"),Floor.Hero,int(Tutorial));
    Floor.Seed=int32(FPlatformTime::Cycles() & 0x7fffffff);
    if(bFloorCheck) Floor.Seed=471;
    FParse::Value(FCommandLine::Get(),TEXT("FloorSeed="),Floor.Seed);
    if(bFloorCheck) FParse::Value(FCommandLine::Get(),TEXT("Difficulty="),Floor.Level);
    // The live check can open on a later layer to see its larger racks.
    int32 Entry=1;
    if(bFloorCheck) FParse::Value(FCommandLine::Get(),TEXT("FloorLayer="),Entry);
    Floor.Route.Start(Floor.Seed,Floor.Hero,Tutorial?0:FMath::Clamp(Floor.Level,0,3),FMath::Clamp(Entry,1,3));
    Floor.Route.Shelf=Floor.Pages;
    Floor.Route.Opened=Floor.Depth[Floor.Hero];
    Floor.Route.Shared=Floor.Deepest();
    Floor.Route.Chapters=Floor.Chapters.Shown;
    Floor.Route.Kept=Floor.Chapters.Kept;
    FString Unlocked;
    if(!bFloorCheck && FPaths::FileExists(MementoFile()) && FFileHelper::LoadFileToString(Unlocked,*MementoFile()))
        Floor.Route.Mementos=FCString::Atoi(*Unlocked)&3;
    UE_LOG(LogTemp,Display,TEXT("FLOOR: start seed %d"),Floor.Seed);
    UE_LOG(LogTemp,Display,TEXT("CHART: from=-1 to=%d rank=0 choice=1/1 auto"),Floor.Route.Current);
    Floor.Hits.Reset();
    if(Entry!=1 || !OpeningShown()){EnterFight();return;}
    // A run opens on the prologue, then the painting. From the second run on,
    // three things fall out of the clouds before the painting wakes.
    Duel=FDuel{};
    if(!Tutorial && Floor.bPlayedBefore){
        Floor.Route.bBoonOpen=true;
        Floor.BoonPick=Floor.BoonDie=Floor.BoonSide=INDEX_NONE;
        Duel.Step=EStep::Player;
        UE_LOG(LogTemp,Display,TEXT("BOON: open"));
    }
    if(!StoryEnabled()){HoldOpening();return;}
    StoryView=FStoryStage{};
    Floor.bPaintNext=true;
    // A pass is skipped until the card has built it. Put both up now, showing
    // nothing, so the painting is whole on the frame the prologue lets go.
    SetSkyDie(true);
    SkyStage.Pose(0,0,false);
    SkyStage.Canvas(0,1,0);
    if(Story::WorldDue(FolioBits)) TravelStory({ESite::Pool,1},EShot::World);
    else TravelStory(Story::Origin(Floor.Hero),EShot::Prologue);
}

void AAfterHoursMode::EnterFight()
{
    SetTable();
    StoryFight();
    const auto& R=Floor.Route;
    UE_LOG(LogTemp,Display,TEXT("FLOOR: fight %d node %d enemy %d hp %d vs %d bag %d"),
        R.Fights,R.Nodes,R.Enemy,R.HP,R.EnemyHP,R.Bag.Num());
}

// The hand drawn and laid in the tray. The opening does this before the camera
// looks down, so nothing appears in front of it.
void AAfterHoursMode::SetTable()
{
    Trial.Reset(0);
    Duel=FDuel{};
    bCollectNpc=false;
    SetRack(true);
    Arrange();
    const bool Used=Floor.Hand.bTimeUsed;
    Floor.Hand=FFloorHand{};
    Floor.Hand.bTimeUsed=Used;
    Floor.EnemyShield=Floor.CarryNext=0;
    Floor.bHurt=false;
    Floor.NewRound();
    PrepareRack();
    NextStep=Time+FCombatTiming::RivalStart;
    BeginSeat();
}

void AAfterHoursMode::ShowLesson(FFloorLesson::ECue Cue)
{
    if(!Floor.bLesson) return;
    Floor.DiePress.Cancel();
    Floor.Hits.Reset();
    Hover=INDEX_NONE;
    ResetHeld=0;
    Floor.Lesson.Show(Cue);
    UE_LOG(LogTemp,Display,TEXT("LESSON: show %d"),int(Cue));
}

void AAfterHoursMode::DismissLesson(bool Skip)
{
    if(!Floor.Lesson.Active() || Floor.Lesson.FadeOut>=0) return;
    using Cue=FFloorLesson::ECue;
    const bool Last=Floor.Lesson.Cue==Cue::Resolve;
    UE_LOG(LogTemp,Display,TEXT("LESSON: dismiss %d skip=%d rolls=%d locks=%d"),int(Floor.Lesson.Cue),int(Skip),Duel.Rolls,Keeps.Num());
    if(Skip || Last) Floor.bLesson=false;
    Floor.Lesson.Dismiss();
    Floor.Hits.Reset();
    Floor.DiePress.Cancel();
    Chime(493.88f,.045f);
}

void AAfterHoursMode::FloorLand()
{
    auto& R=Floor.Route;
    if(Duel.Step==EStep::Npc){
        const int32 All=(1<<R.EnemyDice())-1;
        const int32 Mask=Duel.Rolls==1?R.EnemyKeep(Values):All;
        if(Duel.Rolls==1){
            Floor.RivalFirst=Values;
            Floor.RivalKeep=Mask;
        }
        Keeps.Reset();
        if(Mask!=All){
            for(int32 I=0;I<R.EnemyDice();I++) if(Mask & (1<<I)) Keeps.Add(I);
            Duel.Step=EStep::Decide;
            NextStep=Time+FCombatTiming::RivalAgain;
            return;
        }
        Duel.LockNpc(Values);
        Floor.LockIncoming(Values,Duel.Round);
        bCollectNpc=true;
        NextStep=Time+FCombatTiming::Intent;
        UE_LOG(LogTemp,Display,TEXT("COMBAT: intent hit=%d guard=%d dice=%d"),Floor.Incoming,Floor.RivalGuard,Duel.NpcHand.Num());
        Sum=0;
        Values.Init(0,R.EnemyDice());
        Chime(329.63f,.095f);
        return;
    }
    if(bDrawing){
        for(int32 I=0;I<Values.Num();++I) if(!Keeps.Contains(I)) Floor.LandDrawn(I,Values[I]);
        if(!StepDraw()) FinishLanding();
        return;
    }
    int32 Mask=0;
    if(Duel.Rolls==2)
        for(int32 I=0;I<Values.Num();I++) if(!Keeps.Contains(I)) Mask|=1<<I;
    Floor.bPrimed=false;
    ClimbStep=0;
    Floor.Hand.Land(Values,Mask);
    Floor.QueueDraws(Mask?Mask:Floor.Hand.All());
    if(!StepDraw()) FinishLanding();
}

// Highlight the die that draws, then deal and throw exactly one more.
bool AAfterHoursMode::StepDraw()
{
    FFloorPlay::FDraw Next;
    Floor.Queue.Reset();
    Floor.CueIndex=INDEX_NONE;
    if(!Floor.NextDraw(Next)){
        bDrawing=false;
        return false;
    }
    bDrawing=true;
    Sum=0;
    Floor.Draws.Insert(FFloorPlay::FDraw{Next.Source,1,Next.bReturn},0);
    const int32 Value=Floor.Hand.Landed()[Next.Source];
    Floor.AddCue(Next.Source,Next.bReturn?FString::Printf(TEXT("记下 %d，回袋换 1 颗"),Value):TEXT("再摸 1 颗"));
    Floor.CueStart=Time;
    NextStep=Time+Floor.CueTime(1);
    TickCues();
    return true;
}

void AAfterHoursMode::ThrowDrawn(int32 Slot)
{
    Values.SetNumZeroed(Floor.Hand.Slots.Num());
    Keeps.Reset();
    for(int32 I=0;I<Values.Num();++I) if(I!=Slot) Keeps.Add(I);
    Values[Slot]=0;
    auto* Die=Dice[Slot].Get();
    Paint(Slot,Floor.Route.Bag[Floor.Hand.Slots[Slot]].Faces);
    QueueToss(Slot,true);
    Die->SetHiddenInGame(false);
    Elapsed=Still=0;
    bRolling=true;
    UE_LOG(LogTemp,Display,TEXT("DRAW: source=%d slot=%d id=%d kind=%d total=%d bank=%d/%d"),Floor.DrawSource,Slot,
        Floor.Hand.Slots[Slot],Floor.Route.Bag[Floor.Hand.Slots[Slot]].Kind,Floor.Hand.Drawn,Floor.Hand.BankAttack,Floor.Hand.BankBlock);
}

void AAfterHoursMode::FinishLanding()
{
    Keeps.Reset();
    if(Duel.Rolls==1 && Floor.Cable>=0) Keeps.Add(Floor.Cable);
    Sum=FHand(Values).Sum;
    Floor.Refresh();
    if(Duel.Rolls==2){
        Keeps.Reset();
        if(Floor.CanReroll()){
            Duel.Rolls=1;
            for(int32 I=0;I<Values.Num();++I) if((Floor.Hand.Kept&(1<<I)) || Floor.Cable==I) Keeps.Add(I);
        }
    }
    SoundRow();
    ShowLesson(Duel.Rolls==1?FFloorLesson::ECue::Keep:FFloorLesson::ECue::Resolve);
    UE_LOG(LogTemp,Display,TEXT("FLOOR: roll %d incoming %d mods %d"),
        Duel.Rolls,Floor.Incoming,Floor.Chain.Steps.Num());
}

void AAfterHoursMode::SyncRetained()
{
    Floor.Hand.Kept=0;
    for(int32 I:Keeps) Floor.Hand.Kept|=1<<I;
    if(Sum) Floor.Refresh();
}

void AAfterHoursMode::FloorCast()
{
    if(!Sum || bHold || bRolling || Duel.Step!=EStep::Player ||
        bDrawing || !Duel.Rolls || Floor.Result.Values.IsEmpty()) return;
    Floor.BeforeRoll=Values;
    Floor.PrepareCast();
    if(!Duel.LockPlayer(Floor.Result.Values)) return;
    Floor.bLesson=false;
    Floor.Hand.Commit(Floor.Chain);
    Keeps.Reset();
    Hover=INDEX_NONE;
    ClimbStep=0;
    bSwung=false;
    Floor.CueStart=Time;
    NextStep=Time+Floor.CueTime(Floor.Queue.Num())+FCombatTiming::Strike;
    TickCues();
    Chime(293.66f);
}

void AAfterHoursMode::TickCues()
{
    const int32 Index=Floor.CueAt(Time-Floor.CueStart);
    const bool Cast=Duel.Step==EStep::Reveal;
    while(Floor.CueIndex<Index){
        ++Floor.CueIndex;
        const auto* Cue=Floor.Cue();
        if(Cue){
            UE_LOG(LogTemp,Display,TEXT("PROC: slot=%d id=%d gear=%d targets=%d %s"),Cue->Slot,Cue->Kind,Cue->Gear,Cue->Targets,*Cue->Line);
            SoundCue(*Cue);
        }
        if(!Cast) continue;
        for(int32 I=0;I<Values.Num();I++){
            if(Cue && !(Cue->Targets&(1<<I))) continue;
            const int32 Value=Cue && Cue->After.IsValidIndex(I)?Cue->After[I]:Duel.PlayerHand[I];
            if(Values[I]==Value) continue;
            int32 Side=0;
            // The trail reaches the die first, then the die rolls over.
            if(Prints[I].FindChar(TCHAR('0'+Value),Side)) TurnOver(I,Side,Values[I],Value,Cue?.20f:0.f);
            Values[I]=Value;
        }
    }
    if(const auto* Cue=Floor.Cue()) if(!Cue->Shifts.IsEmpty())
        ShowFaces(Floor.CueIndex,Cue->Slot,Cue->Faces,Cue->Shifts,Time-Floor.CueStart-Floor.CueTime(Floor.CueIndex),Cue->Step());
    if(Cast) Sum=FHand(Values).Sum;
}

void AAfterHoursMode::FloorTick(float Dt)
{
    auto& R=Floor.Route;
    if(!R.bCombat) return;
    TickTurns(Dt);
    TickTwin();
    if(bRolling) return;
    if(bCollectNpc){
        const float T=1.f-(NextStep-Time)/FCombatTiming::Collect;
        if(T>=0) SetRackLift(T);
        if(T>=1){
            SetRack(false);
            Values.Init(0,TableCount());
            PrepareRack();
            RankHeard=0;
            bCollectNpc=false;
            ShowLesson(FFloorLesson::ECue::Throw);
        }
        return;
    }
    if(bDrawing){
        TickCues();
        if(Floor.Cue()) return;
        FFloorPlay::FDraw Next;
        const int32 Slot=Floor.NextDraw(Next)?Floor.Deal(Next):INDEX_NONE;
        if(Slot!=INDEX_NONE) ThrowDrawn(Slot);
        else{bDrawing=false;FinishLanding();}
        return;
    }
    if(Duel.Step==EStep::Reveal || (bHold && Floor.bPrimed)){
        TickCues();
        if(Floor.Cue()) return;
        if(!bSwung && Duel.Step==EStep::Reveal){
            bSwung=true;
            if(Floor.Result.Attack+Floor.Result.Pierce>0) PlayClip(Sound::Swing,.13f);
        }
    }
    if(Duel.Step==EStep::Score) SoundAnswer(Floor.ScoreSpan()-(NextStep-Time));
    if(StoryEnabled() && Duel.Step==EStep::Score && R.HP>0 && !R.EnemyHP && R.Enemy!=FFloorRoute::BossClass){
        const float Age=Floor.ScoreSpan()-(NextStep-Time);
        StoryLights(1.f-.6f*FMath::SmoothStep(0.f,FCombatTiming::Finish,Age),false);
    }
    if(bHold){
        if(bRelease) MoveHand(Dt,Pointer,true);
        return;
    }
    const bool Follow=R.EnemyHP>0 && (Floor.Gate>=0 || (Floor.bDebt && !Floor.bSecond));
    if(Duel.Step==EStep::Score && !Floor.Grown.IsEmpty()){
        float Age=0;
        const int32 I=Floor.Growing(NextStep-Time,Age);
        // Put the last die back exactly where it lay, wearing its new face.
        if(FaceShow.Slot!=INDEX_NONE && FaceShow.Key!=100+I){
            Dice[FaceShow.Slot]->SetWorldTransform(FaceShow.Base,false,nullptr,ETeleportType::TeleportPhysics);
            Paint(FaceShow.Slot,R.Bag[Floor.Hand.Slots[FaceShow.Slot]].Faces);
            FaceShow=FFaceShow{};
        }
        if(I!=INDEX_NONE){
            const auto& Rise=Floor.Grown[I];
            ShowFaces(100+I,Rise.Slot,Rise.Faces,MakeArrayView(&Rise.Shift,1),Age,FCombatTiming::Growth,FCombatTiming::Growth,2.4f);
        }
    }
    if(!Follow && Duel.Step==EStep::Score && NextStep-Time<=FCombatTiming::Collect) SetRackLift(1.f-(NextStep-Time)/FCombatTiming::Collect);
    if(Time<NextStep) return;
    switch(Duel.Step){
    case EStep::Opening:
    case EStep::Decide:
        Duel.StartNpc();
        Gather(Pointer,true);
        break;
    case EStep::Reveal:
    {
        const int32 BeforeHP=R.EnemyHP;
        Floor.ApplyStrike();
        if(StoryEnabled() && R.Enemy==FFloorRoute::BossClass)
            StoryView.Half.Observe(BeforeHP,R.EnemyHP,R.MaxEnemyHP);
        if(Floor.Copied>=0) UE_LOG(LogTemp,Display,TEXT("COPY: kind=%d bag=%d"),Floor.Copied,R.Bag.Num());
        FaceShow=FFaceShow{};
        UE_LOG(LogTemp,Display,TEXT("SHIELD: round=%d foe=%d next=%d carry=%d pierce=%d"),Duel.Round,Floor.EnemyShield,Floor.Strike.ShieldGrant,Floor.CarryNext,Floor.Result.Pierce);
        UE_LOG(LogTemp,Display,TEXT("FLOOR: round %d hit %d block %d incoming %d lost %d hp %d foe %d"),
            Duel.Round,Floor.Result.Attack,Floor.Result.Block,Floor.Foe().X,Floor.Taken,R.HP,R.EnemyHP);
        SoundBlow();
        Duel.Step=EStep::Score;
        NextStep=Time+Floor.ScoreSpan();
        break;
    }
    case EStep::Score:{
        const bool HalfDue=StoryView.Half.Take(Follow,R.HP>0 && R.EnemyHP>0);
        if(Follow){
            const int32 Source=Floor.Gate;
            if(Source<0) Floor.BeginSecond();
            else Floor.bForceRoll=true;
            Floor.Gate=INDEX_NONE;
            Floor.Queue.Reset();
            Floor.CueIndex=INDEX_NONE;
            for(int32 I=0;I<Floor.Hand.Slots.Num();++I){
                const auto& Die=R.Bag[Floor.Hand.Slots[I]];
                if(Source>=0 && (I==Source || Die.Kind==108)) Keeps.Add(I);
                Paint(I,Die.Faces);
            }
            Duel.Step=EStep::Player;
            RankHeard=0;
            Duel.Rolls=Source<0?0:1;
            Gather(Pointer,true);
            break;
        }
        if(!R.HP || !R.EnemyHP){
            Duel.Step=EStep::End;
            StowRack();
            bHide=false;
            const int32 Previous=Floor.Records;
            if(R.HP && R.Enemy==FFloorRoute::BossClass && R.Layer==3 && Floor.Depth[Floor.Hero]<3)
                StoryView.Fresh=R.Awaiting();
            if(R.HP && R.Enemy==4) RecordVictory();
            R.FinishCombat();
            if(R.bEnded) RecordRunEnd();
            StoryView.Side=Story::NewSide(Previous,Floor.Records);
            // Copies have left the bag. The last hand may still point at them.
            for(int32& Id:Floor.Hand.Slots) if(!R.Bag.IsValidIndex(Id)) Id=0;
            Floor.Page=0;
            Floor.Hits.Reset();
            if(R.bEnded) Chime(R.bWon?659.26f:146.83f);
            UE_LOG(LogTemp,Display,TEXT("FLOOR: result %d wins %d hp %d end %d won %d"),
                R.Fights,R.Wins,R.HP,int(R.bEnded),int(R.bWon));
            StoryResult();
            // The watchman's gate arrives through black, never as a cut.
            FSceneKey Gate;
            if(StoryEnabled() && R.Talking && R.TalkRoom()==FFloorRoute::ERoom::Fight &&
               SceneFor(R,Gate) && !(Gate==Scene)) TravelStory(Gate,EShot::None,true);
        }else{
            const int32 Round=Duel.Round+1;
            Duel=FDuel{};
            Duel.Round=Round;
            Sum=0;
            Values.Init(0,R.EnemyDice());
            Floor.NewRound();
            SetRack(true);
            PrepareRack();
            NextStep=Time+FCombatTiming::RivalNext;
            if(HalfDue) BeginStory(EShot::Half);
        }
        break;
    }
    default:break;
    }
}

void AAfterHoursMode::FloorAction(EFloorAction Action,int32 Arg)
{
    using A=EFloorAction;
    auto& R=Floor.Route;
    if(StoryView.Busy() || Opening>=0) return;
    if(Floor.Act.On() && !(Floor.Act.bCommitting && Action==A::Choose)) return;
    Floor.DiePress.Cancel();
    if(Floor.Lesson.Active()) return;
    if((Action==A::Choose || Action==A::DeskConfirm) && Floor.Glimpsed.Num()){
        // A new die loses its dot once its first offer has been decided.
        for(int32 Kind:Floor.Glimpsed) Floor.Chapters.Unseen.Remove(Kind);
        Floor.Glimpsed.Reset();
        SaveChapters();
    }
    if(Action==A::SkipLesson && Floor.bLesson){
        Floor.bLesson=false;
        Floor.Hits.Reset();
        Chime(523.f,.09f);return;
    }
    // Talk is not a move at the table: dice still settling must not swallow it.
    if(Action==A::TalkAsk || Action==A::TalkDo || Action==A::TalkLeave){
        if(!TalkOn()) return;
        Floor.Hits.Reset();
        if(Action==A::TalkAsk){
            Floor.bTalkAsked=true;
            Chime(349.f,.05f);
            return;
        }
        CloseTalk();
        Chime(392.f,.08f);
        // Leaving is the room's own way out.
        const int32 Out=R.FindOption(FFloorRoute::EAction::Skip);
        if(Action==A::TalkLeave && Out>=0){
            // Past the same settling dice as the press that asked for it.
            TGuardValue<bool> Hold(bHold,false), Rolling(bRolling,false), Drawing(bDrawing,false), Drag(bDragPending,false);
            FloorAction(A::Choose,Out);
        }
        return;
    }
    if(bHold || bRolling || bDrawing || bDragPending) return;
    Floor.Hits.Reset();
    if(Action==A::Choose && !Floor.Act.On() && !Floor.bPaused && !Floor.bSelecting &&
       !Floor.bBag && !Floor.bGear && !bHelp && R.PendingGear<0 && BeginRoomAct(Arg)) return;
    if(RunMenuAction(Action,Arg)) return;
    if(R.bBoonOpen && !Floor.bSelecting){
        if(!Floor.bPaused) BoonAction(Action,Arg);
        return;
    }
    if(Floor.bSelecting){
        if(Action==A::Difficulty){
            Floor.Level=(Floor.Level+Floor.Unlocked+1+Arg)%(Floor.Unlocked+1);
            Chime(392.f,.065f);
        }else if(Action==A::SelectHero && Arg>=0 && Arg<FFloorHeroes::HeroCount){
            Floor.Hero=Arg;
            Chime(Arg?440.f:329.63f,.08f);
        }else if(Action==A::StartRun || Action==A::Teach) StartRun(Action==A::Teach);
        return;
    }
    if(R.PendingGear>=0 && !R.ReadingTale()){
        if(Action==A::GearTake || Action==A::GearSkip){
            const int32 Id=R.PendingGear;
            if(Action==A::GearTake) R.Gear.AddUnique(Id);
            UE_LOG(LogTemp,Display,TEXT("GEAR: %s id=%d node=%d held=%d"),Action==A::GearTake?TEXT("take"):TEXT("pass"),Id,R.Nodes,R.Gear.Num());
            R.PendingGear=INDEX_NONE;
            Chime(Action==A::GearTake?659.f:294.f,.11f);
        }
        return;
    }
    if(Action==A::Gear && Floor.View.Slot<0 && !bHelp && !Floor.bBag && !R.bEnded){
        Floor.bGear=!Floor.bGear;
        Floor.GearPage=0;
        Floor.View=FDieDisplay{};
        bHide=false;
        UE_LOG(LogTemp,Display,TEXT("GEAR: open=%d"),int(Floor.bGear));
        return;
    }
    if(Floor.bGear){
        if(Action==A::GearPage) Floor.GearPage=FMath::Clamp(Floor.GearPage+Arg,0,Floor.GearPages()-1);
        return;
    }
    if(Floor.View.Slot>=0){
        const int32 Slot=Floor.View.Slot;
        CloseDie();
        if(Action==A::KeepDie) Toggle(Slot);
        return;
    }
    if(DeskAction(Action,Arg)) return;
    switch(Action){
    case A::Bag:
    case A::Help:
    case A::Back:{
        Floor.View=FDieDisplay{};
        const bool ShowBag=Action==A::Bag && !Floor.bBag;
        const bool ShowHelp=Action==A::Help && !bHelp;
        if(ShowBag!=Floor.bBag) VeilRack(ShowBag);
        Floor.bBag=ShowBag;
        if(ShowBag) Floor.BagLook=0;
        bHelp=ShowHelp;
        bHide=false;
        Floor.Page=0;
        return;
    }
    case A::Page:
        if(StoryView.bCard){
            const int32 Last=FMath::Max(0,(R.Bag.Num()+R.Gear.Num()-1)/14);
            StoryView.Page=FMath::Clamp(StoryView.Page+Arg,0,Last);
            return;
        }
        Floor.View=FDieDisplay{};
        Floor.Page=FMath::Clamp(Floor.Page+Arg,0,Floor.PageCount()-1);
        if(Floor.bBag) Floor.BagLook=Floor.Page*FFloorPlay::BagPage;
        else Floor.Desk=FDeskPick{};
        return;
    case A::Restart:
        if(StoryView.bCard && Floor.Trophy()){
            StoryView.bCard=false;
            Floor.Desk={};
            Floor.View={};
            Floor.Page=0;
            PoseCamera();
            StoryView.Guard=.18f;
            return;
        }
        // One chapter at most stands between a finished run and the harbour.
        if(R.bEnded && (!R.bWon || Floor.Claimed || R.Mementos==3) && !BeginChapter()) StartFloor();
        return;
    case A::Remember:
        if(R.bWon && !Floor.Claimed && (Arg==1 || Arg==2) && !(R.Mementos&Arg)){
            Floor.Claimed=Arg;
            R.Mementos|=Arg;
            if(!bFloorCheck) Floor.bSaveFailed=!FFileHelper::SaveStringToFile(FString::FromInt(R.Mementos),*MementoFile());
            Chime(659.26f,.11f);
            StoryView.bCard=true;
            StoryView.CardAge=1.f;
            StoryView.Guard=.18f;
        }
        return;
    case A::Choose:{
        if(R.bEnded || R.bCombat || TrialThrow.Mask || !R.Options.IsValidIndex(Arg)) return;
        UE_LOG(LogTemp,Display,TEXT("FLOOR: menu %s -> %s"),*R.Title,*R.Options[Arg]);
        if(R.Destinations.IsValidIndex(Arg)){
            const int32 Id=R.Destinations[Arg];
            UE_LOG(LogTemp,Display,TEXT("CHART: from=%d to=%d rank=%d choice=%d/%d"),R.Current,Id,R.Map[Id].Rank,Arg+1,R.Destinations.Num());
        }
        const bool First=R.FindOption(FFloorRoute::EAction::Trial)>=0;
        const bool Again=R.FindOption(FFloorRoute::EAction::Retry)==Arg;
        const auto Before=R.TrialValues();
        const int32 Kept=R.HeldMask();
        int32 Thrown=0;
        for(int32 I=0;I<FTrialThrow::Count;++I) if(First || !R.TrialHeld(I)) Thrown|=1<<I;
        const bool WasReading=R.ReadingTale();
        const bool WasBody=WasReading && R.TaleStep==0;
        if(WasBody && !R.CanTurn(Arg)) return;
        R.Choose(Arg);
        if(WasBody && R.TaleStep==1){
            Floor.TaleGuard=Time+.20;
            Floor.Pages|=R.Shelf;
            if(bFloorCheck) CheckPages|=Floor.Pages;
            else if(!TaleBook::Merge(TaleBook::Path(false),Floor.Pages)){
                Floor.Notice=TEXT("无法写入残页记录");
                Floor.NoticeUntil=Time+2.f;
                UE_LOG(LogTemp,Warning,TEXT("TALE: failed to save pages"));
            }
        }
        if(WasReading!=R.ReadingTale()) TravelTale();
        if(R.Desk()==EDesk::Trial && (First || Again)) BeginTrial(Thrown,First?R.TrialValues():Before,Again);
        Floor.RoomHover.Reset();
        Floor.View=FDieDisplay{};
        Floor.Desk=FDeskPick{};
        Floor.Page=0;
        if(R.Desk()==EDesk::Trial && !TrialThrow.Mask) Chime((R.HeldMask()&~Kept)?392.f:261.63f,.095f);
        else Chime(392.f,.08f);
        if(R.bCombat) EnterFight();
        else if(!WasReading && !R.ReadingTale() && StoryEnabled() && !Floor.Act.On()){
            FSceneKey Target;
            if(SceneFor(R,Target) && !(Target==Scene)) TravelStory(Target,EShot::None,true);
        }
        return;
    }
    default:break;
    }
    if(!R.bCombat || Duel.Step!=EStep::Player) return;
    if(Action==A::Toss){
        Gather(Pointer,true);
        return;
    }
    if(Sum && Action==A::Cast) FloorCast();
}

bool AAfterHoursMode::TalkOn() const
{
    const auto& R=Floor.Route;
    return R.Talking && (!bFloorCheck || bTalkCheck) && !R.bCombat && !R.bEnded && !R.IsMap() &&
        R.PendingGear<0 && !Floor.bSelecting && !Floor.bPaused && !Floor.bBag && !Floor.bGear &&
        !bHelp && !Floor.Act.On();
}

bool AAfterHoursMode::TalkReady() const
{
    // A button is only drawn once a press on it will be taken.
    const bool Guarded=(!bFloorCheck || bStoryManual) && StoryView.Guard>0;
    return Floor.TalkDrop==0 && Floor.TalkRise>=.7f && !StoryView.Busy() && !Guarded;
}

void AAfterHoursMode::CloseTalk()
{
    if(Floor.TalkDrop==0){
        Floor.PartLines=Floor.Route.TalkLines();
        Floor.bPartFirst=Floor.Route.Talking==1;
        Floor.bPartAsked=Floor.bTalkAsked;
        Floor.PartShown=Floor.TalkShown;
    }
    Floor.Route.Talking=0;
    Floor.TalkShown=1;
    Floor.bTalkAsked=false;
    Floor.Hits.Reset();
}

void AAfterHoursMode::TalkInput(APlayerController* PC,bool Left,bool Right)
{
    using A=EFloorAction;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Down(EKeys::F5)){FloorAction(A::SaveRun);return;}
    if(Down(EKeys::F9) && Floor.bHasSave){FloorAction(A::LoadRun);return;}
    const bool Esc=Down(EKeys::Escape);
    const bool Next=Left || Down(EKeys::Enter) || Down(EKeys::SpaceBar);
    const int32 Count=Floor.Route.TalkLines().Num();
    // A second visit is one sentence; any press goes on into the room.
    if(Floor.Route.Talking==2){
        if(Esc || Next || Right){CloseTalk();Chime(392.f,.06f);}
        return;
    }
    if(Floor.TalkShown<Count){
        if(Esc || Right) Floor.TalkShown=Count;
        else if(Next) ++Floor.TalkShown;
        Floor.Hits.Reset();
        return;
    }
    if(Esc){FloorAction(A::Pause);return;}
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
    for(int32 I=0;I<3;++I) if(Down(Keys[I]) && Floor.Hits.IsValidIndex(I)){
        const auto Hit=Floor.Hits[I];
        FloorAction(Hit.Action,Hit.Arg);
        return;
    }
    if(!Left){
        if(Next && TalkReady()) FloorAction(A::TalkDo);
        return;
    }
    for(const auto Hit:Floor.Hits) if(Hit.Contains(Pointer)){FloorAction(Hit.Action,Hit.Arg);return;}
}

void AAfterHoursMode::FloorInput(APlayerController* PC,bool HasMouse,float Dt)
{
    // Nothing is chosen while the head is still coming down.
    if(Floor.Act.On() || TrialThrow.Mask || Floor.TalkDrop>0) return;
    using A=EFloorAction;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    int32 W,H;
    PC->GetViewportSize(W,H);
    HasMouse=HasMouse && Pointer.X>=0 && Pointer.Y>=0 && Pointer.X<W && Pointer.Y<H && FApp::HasFocus();
    const bool Left=HasMouse && Down(EKeys::LeftMouseButton), Right=HasMouse && Down(EKeys::RightMouseButton);
    const bool Space=Down(EKeys::SpaceBar), Enter=Down(EKeys::Enter);
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    auto& R=Floor.Route;
    auto& Pressed=Floor.DiePress;
    const auto Click=[&](){
        if(Left && !bHide) for(const FFloorHit Hit:Floor.Hits){
            if(Hit.Contains(Pointer)){FloorAction(Hit.Action,Hit.Arg);return true;}
        }
        return false;
    };
    if(Floor.bSelecting || Floor.bPaused){
        using Menu=FFloorPlay::EMenu;
        if(Floor.Menu==Menu::Atlas){AtlasInput(PC,HasMouse);return;}
        if(Click()) return;
        if(Down(EKeys::Escape) || Right){
            if(Floor.Menu==Menu::Pause) FloorAction(A::Resume);
            else if(Floor.Menu!=Menu::Home) FloorAction(A::Home);
            return;
        }
        if(Floor.Menu!=Menu::Heroes){
            if(HasMouse && !Floor.MenuPointer.Equals(Pointer,1.)){
                Floor.MenuPointer=Pointer;
                Floor.MenuIndex=INDEX_NONE;
            }
            const int32 Rows=Floor.Hits.Num();
            if(!Rows) return;
            if(Down(EKeys::Up) || Down(EKeys::Down)){
                const int32 N=Floor.MenuIndex;
                const bool Up=Down(EKeys::Up);
                Floor.MenuIndex=N<0?(Up?Rows-1:0):(N+(Up?Rows-1:1))%Rows;
                Chime(349.f,.029f);
                return;
            }
            if(Floor.Menu==Menu::Home && Down(EKeys::S)){FloorAction(A::Settings);return;}
            int32 PickIndex=INDEX_NONE;
            if(Enter || Space){
                PickIndex=Floor.MenuIndex;
                if(PickIndex<0)
                    PickIndex=Floor.Hits.IndexOfByPredicate([&](const FFloorHit& Hit){return Hit.Contains(Pointer);});
                if(PickIndex<0) PickIndex=0;
            }
            if(Floor.Menu==Menu::Settings || Floor.Menu==Menu::Home){
                for(int32 I=0;I<Rows && I<3;I++) if(Down(Keys[I])) PickIndex=I;
            }
            if(Floor.Hits.IsValidIndex(PickIndex)){
                const auto Hit=Floor.Hits[PickIndex];
                FloorAction(Hit.Action,Hit.Arg);
            }
            return;
        }
        constexpr int32 Count=FFloorHeroes::HeroCount;
        for(int32 I=0;I<Count;I++) if(Down(Keys[I])){FloorAction(A::SelectHero,I);return;}
        if(Down(EKeys::Up) || Down(EKeys::Down)) FloorAction(A::Difficulty,Down(EKeys::Up)?1:-1);
        else if(Down(EKeys::Left)) FloorAction(A::SelectHero,(Floor.Hero+Count-1)%Count);
        else if(Down(EKeys::Right)) FloorAction(A::SelectHero,(Floor.Hero+1)%Count);
        else if(Down(EKeys::T)) FloorAction(A::Teach);
        else if(Enter || Space) FloorAction(A::StartRun);
        return;
    }
    if(R.ReadingTale()){
        TaleInput(PC,Left,Right);
        return;
    }
    if(R.bBoonOpen){
        BoonInput(PC,Left,Right);
        return;
    }
    if(TalkOn()){
        TalkInput(PC,Left,Right);
        return;
    }
    if(!bRolling && !bHold && !bDrawing && !bDragPending && !Floor.bBag && !Floor.bGear && !bHelp &&
       Floor.View.Slot<0 && Floor.View.Drag<0 && Pressed.Slot<0){
        if(Down(EKeys::Escape) && !Floor.bLesson){
            FloorAction(A::Pause);return;
        }
        if(Down(EKeys::F5)){FloorAction(A::SaveRun);return;}
        if(Down(EKeys::F9) && Floor.bHasSave){FloorAction(A::LoadRun);return;}
    }
    if(StoryCardInput(PC,HasMouse)) return;
    if(R.PendingGear>=0 && !R.ReadingTale()){
        if(Click()) return;
        if(Enter || Space || Down(EKeys::One)) FloorAction(A::GearTake);
        else if(Down(EKeys::Two) || Down(EKeys::Escape)) FloorAction(A::GearSkip);
        return;
    }
    if(Floor.bGear){
        if(Click()) return;
        if(Down(EKeys::G) || Down(EKeys::Escape) || Right || Enter || Space) FloorAction(A::Gear);
        else if(Down(EKeys::Right)||Down(EKeys::MouseScrollDown)) FloorAction(A::GearPage,1);
        else if(Down(EKeys::Left)||Down(EKeys::MouseScrollUp)) FloorAction(A::GearPage,-1);
        return;
    }
    if(Floor.bLesson && Floor.View.Slot<0 && !bHelp && !Floor.bBag && Pressed.Slot<0){
        if(Down(EKeys::Escape)){FloorAction(A::SkipLesson);return;}
        if(bCollectNpc) return;
    }
    if(!HasMouse || !R.bCombat || Duel.Step!=EStep::Player || bRolling || bHold || bDragPending ||
       bHelp || Floor.bBag || Floor.View.Slot>=0 || PC->IsInputKeyDown(EKeys::R))
        Pressed.Cancel();
    if(bRolling || bDrawing || (bHold && bRelease)) return;
    if(bHold){
        if(Right || !HasMouse) Cancel();
        else MoveHand(Dt,Pointer,!PC->IsInputKeyDown(EKeys::LeftMouseButton));
        return;
    }
    if(bDragPending){
        DragReroll(HasMouse && !Right && PC->IsInputKeyDown(EKeys::LeftMouseButton),Pointer);
        return;
    }
    if(Down(EKeys::G) && Floor.View.Slot<0 && Floor.View.Drag<0 && !Floor.bBag && !bHelp && !R.bEnded){
        FloorAction(A::Gear);return;
    }
    if(Floor.View.Slot>=0 || (!bHelp && Floor.Screen()!=EDesk::None)){
        DisplayInput(PC,HasMouse);
        return;
    }
    if(Down(EKeys::F1)){FloorAction(A::Help);return;}
    if(Down(EKeys::B) || Down(EKeys::Tab)){FloorAction(A::Bag);return;}
    if(Click()) return;
    if(bHelp || Floor.bBag){
        if(Right || Enter || Space || Down(EKeys::Escape) || (bHelp && Left)) FloorAction(A::Back);
        if(Down(EKeys::Right) || Down(EKeys::MouseScrollDown)) FloorAction(A::Page,1);
        if(Down(EKeys::Left) || Down(EKeys::MouseScrollUp)) FloorAction(A::Page,-1);
        return;
    }
    if(Floor.bWaitForResetRelease && !PC->IsInputKeyDown(EKeys::R)) Floor.bWaitForResetRelease=false;
    if(!Floor.bWaitForResetRelease && PC->IsInputKeyDown(EKeys::R)){
        ResetHeld+=Dt;
        if(ResetHeld>=1.f && ResetHeld<10.f){StartFloor();ResetHeld=11;}
        return;
    }
    ResetHeld=0;
    if(R.bEnded){
        if(Down(EKeys::One)) FloorAction(A::Remember,1);
        if(Down(EKeys::Two)) FloorAction(A::Remember,2);
        if(Enter || Space) FloorAction(A::Restart);
        return;
    }
    if(!R.bCombat){
        if(Down(EKeys::Right) || Down(EKeys::MouseScrollDown)) FloorAction(A::Page,1);
        else if(Down(EKeys::Left) || Down(EKeys::MouseScrollUp)) FloorAction(A::Page,-1);
        else if((Enter || Space) && (R.Options.Num()==1 || R.Destinations.Num()==1)) FloorAction(A::Choose,0);
        else for(int32 I=0;I<FFloorPlay::PageSize;I++) if(Down(Keys[I])){
            FloorAction(A::Choose,I+Floor.Page*FFloorPlay::PageSize);
            break;
        }
        return;
    }
    if(Duel.Step!=EStep::Player) return;
    if(Pressed.Slot>=0 && (Right || Down(EKeys::Escape))){
        Pressed.Cancel();
        return;
    }
    if(Right){
        Keeps.Reset();
        if(Floor.Cable>=0 && Sum) Keeps.Add(Floor.Cable);
        SyncRetained();
        return;
    }
    int32 Slot=INDEX_NONE;
    for(int32 I=0;I<Values.Num();I++) if(Down(Keys[I]) && Sum) Slot=SlotFromLeft(PC,I);
    if(Slot!=INDEX_NONE){
        Pressed.Cancel();
        if(Duel.Rolls==1) Toggle(Slot);
        return;
    }
    if(Left && Hover>=0 && !PC->IsInputKeyDown(EKeys::RightMouseButton)) Pressed.Begin(Hover);
    if(Pressed.Slot>=0){
        ResolveDiePress(Left?0.f:Dt,Hover,PC->IsInputKeyDown(EKeys::LeftMouseButton),
            PC->WasInputKeyJustReleased(EKeys::LeftMouseButton));
        return;
    }
    if(Enter) FloorAction(A::Cast);
    else if(Space) FloorAction(A::Toss);
    else if(Left && !PC->IsInputKeyDown(EKeys::RightMouseButton)) Press(PC,Pointer);
}

void AAfterHoursMode::ResolveDiePress(float Dt,int32 Target,bool Held,bool Released)
{
    const int32 Slot=Floor.DiePress.Slot;
    const auto Intent=Floor.DiePress.Update(Dt,Target,Held,Released,Duel.Rolls==1);
    if(Intent==FDiePress::EIntent::Keep) Toggle(Slot);
    else if(Intent==FDiePress::EIntent::Inspect){
        OpenDie(Slot);
        if(Held && Floor.View.Slot==Slot){
            Floor.View.Drag=0;
            Floor.View.Last=Pointer;
        }
    }
}
