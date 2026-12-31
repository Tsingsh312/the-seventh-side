#include "FloorPlay.h"
#include "FloorHeroes.h"
#include "FloorGear.h"
#include "Kismet/KismetSystemLibrary.h"
#include "AfterHoursMode.h"
#include "TableSound.h"
#include "DiceGeometry.h"
#include "GameFramework/PlayerController.h"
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

void AAfterHoursMode::ReadRecords(){
    FString Text;
    if(!bFloorCheck && FFileHelper::LoadFileToString(Text,*FolioFile())){
        const int32 Bits=FCString::Atoi(*Text);
        Floor.Unlocked=(Bits>>15)&3;
        Floor.Records=Bits&32767;
        // Two bits a hero. Folios from before the pools opened step by step
        // only know the bosses, so every hero starts from the deepest one.
        const int32 Beaten=Floor.Records>>6;
        const int32 Before=Beaten&0700?3:Beaten&070?2:Beaten&7?1:0;
        for(int32 I=0;I<FFloorHeroes::HeroCount;++I)
            Floor.Depth[I]=Bits&(1<<23)?(Bits>>(17+2*I))&3:Before;
    }
    if(bFloorCheck){
        int32 Open=3;
        FParse::Value(FCommandLine::Get(),TEXT("PoolDepth="),Open);
        for(int32& D:Floor.Depth) D=FMath::Clamp(Open,0,3);
    }
}

void AAfterHoursMode::RecordVictory(){
    const auto& R=Floor.Route;
    Floor.Records|=1<<(6+R.BossId);
    const int32 Side=2*(R.Layer-1)+int32((uint32(Floor.Seed)>>R.Layer)&1u);
    Floor.Records|=1<<Side;
    if(R.Layer==3) Floor.Unlocked=FMath::Max(Floor.Unlocked,FMath::Min(3,R.Difficulty+1));
    Floor.Depth[Floor.Hero]=FMath::Max(Floor.Depth[Floor.Hero],R.Layer);
    int32 Bits=(1<<23)|(Floor.Unlocked<<15)|Floor.Records;
    for(int32 I=0;I<FFloorHeroes::HeroCount;++I) Bits|=Floor.Depth[I]<<(17+2*I);
    if(!bFloorCheck && !FFileHelper::SaveStringToFile(FString::FromInt(Bits),*FolioFile()))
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
    }
}
void AAfterHoursMode::SavePreferences() const {
    if(!bFloorCheck){
        const Sound::FPreferences P{!bQuiet,bTrails,bExamples,bShake,Volume,Ambience};
        if(!FFileHelper::SaveStringToFile(P.Print(),*PreferenceFile()))
            UE_LOG(LogTemp,Warning,TEXT("Cannot save pool preferences"));
    }
}

void AAfterHoursMode::StartFloor()
{
    bFloor=bDuel=true;
    bHide=bHelp=false;
    ResetHeld=0;
    const int32 LastHero=Floor.Hero;
    Floor=FFloorPlay{};
    Floor.Hero=LastHero;
    ReadRecords();
    Floor.bSelecting=true;
    Floor.MenuPointer=Pointer;
    Floor.bHasSave=HasSavedRun();
    bCollectNpc=bDragPending=bRolling=bHold=bRelease=bDrawing=false;
    Duel=FDuel{};
    Keeps.Reset(); Sum=0; Values.Init(0,5);
    StowRack();
    if(bFloorCheck && (!FParse::Param(FCommandLine::Get(),TEXT("HeroCheck")) || TestPhase==9)){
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
    Floor.Route.Opened=Floor.Depth[Floor.Hero];
    Floor.Route.Shared=Floor.Deepest();
    FString Unlocked;
    if(!bFloorCheck && FPaths::FileExists(MementoFile()) && FFileHelper::LoadFileToString(Unlocked,*MementoFile()))
        Floor.Route.Mementos=FCString::Atoi(*Unlocked)&3;
    UE_LOG(LogTemp,Display,TEXT("FLOOR: start seed %d"),Floor.Seed);
    UE_LOG(LogTemp,Display,TEXT("CHART: from=-1 to=%d rank=0 choice=1/1 auto"),Floor.Route.Current);
    Floor.Hits.Reset();
    EnterFight();
}

void AAfterHoursMode::EnterFight()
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
    Floor.NewRound();
    PrepareRack();
    NextStep=Time+.72f;
    SyncScene();
    OpenScene();
    const auto& R=Floor.Route;
    UE_LOG(LogTemp,Display,TEXT("FLOOR: fight %d node %d enemy %d hp %d vs %d bag %d"),
        R.Fights,R.Nodes,R.Enemy,R.HP,R.EnemyHP,R.Bag.Num());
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
            NextStep=Time+.54f;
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
    Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Launch(Slot,.42f,FMath::FRandRange(-.12f,.12f));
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
        Floor.ApplyStrike();
        if(Floor.Copied>=0) UE_LOG(LogTemp,Display,TEXT("COPY: kind=%d bag=%d"),Floor.Copied,R.Bag.Num());
        FaceShow=FFaceShow{};
        UE_LOG(LogTemp,Display,TEXT("SHIELD: round=%d foe=%d next=%d carry=%d pierce=%d"),Duel.Round,Floor.EnemyShield,Floor.Strike.ShieldGrant,Floor.CarryNext,Floor.Result.Pierce);
        UE_LOG(LogTemp,Display,TEXT("FLOOR: round %d hit %d block %d incoming %d lost %d hp %d foe %d"),
            Duel.Round,Floor.Result.Attack,Floor.Result.Block,Floor.Foe().X,Floor.Taken,R.HP,R.EnemyHP);
        SoundBlow();
        Duel.Step=EStep::Score;
        NextStep=Time+Floor.ScoreSpan();
        break;
    case EStep::Score:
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
            if(R.HP && R.Enemy==4) RecordVictory();
            R.FinishCombat();
            // Copies have left the bag. The last hand may still point at them.
            for(int32& Id:Floor.Hand.Slots) if(!R.Bag.IsValidIndex(Id)) Id=0;
            Floor.Page=0;
            Floor.Hits.Reset();
            if(R.bEnded) Chime(R.bWon?659.26f:146.83f);
            UE_LOG(LogTemp,Display,TEXT("FLOOR: result %d wins %d hp %d end %d won %d"),
                R.Fights,R.Wins,R.HP,int(R.bEnded),int(R.bWon));
        }else{
            const int32 Round=Duel.Round+1;
            Duel=FDuel{};
            Duel.Round=Round;
            Sum=0;
            Values.Init(0,R.EnemyDice());
            Floor.NewRound();
            SetRack(true);
            PrepareRack();
            NextStep=Time+.36f;
        }
        break;
    default:break;
    }
}

void AAfterHoursMode::FloorAction(EFloorAction Action,int32 Arg)
{
    using A=EFloorAction;
    auto& R=Floor.Route;
    if(Floor.Act.On() && !(Floor.Act.bCommitting && Action==A::Choose)) return;
    Floor.DiePress.Cancel();
    if(Floor.Lesson.Active()) return;
    if(Action==A::SkipLesson && Floor.bLesson){
        Floor.bLesson=false;
        Floor.Hits.Reset();
        Chime(523.f,.09f);return;
    }
    if(bHold || bRolling || bDrawing || bDragPending) return;
    Floor.Hits.Reset();
    if(Action==A::Choose && !Floor.Act.On() && !Floor.bPaused && !Floor.bSelecting &&
       !Floor.bBag && !Floor.bGear && !bHelp && R.PendingGear<0 && BeginRoomAct(Arg)) return;
    if(RunMenuAction(Action,Arg)) return;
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
    if(R.PendingGear>=0){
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
        Floor.View=FDieDisplay{};
        Floor.Page=FMath::Clamp(Floor.Page+Arg,0,Floor.PageCount()-1);
        if(Floor.bBag) Floor.BagLook=Floor.Page*FFloorPlay::BagPage;
        else Floor.Desk=FDeskPick{};
        return;
    case A::Restart:
        if(R.bEnded && (!R.bWon || Floor.Claimed || R.Mementos==3)) StartFloor();
        return;
    case A::Remember:
        if(R.bWon && !Floor.Claimed && (Arg==1 || Arg==2) && !(R.Mementos&Arg)){
            Floor.Claimed=Arg;
            R.Mementos|=Arg;
            if(!bFloorCheck) Floor.bSaveFailed=!FFileHelper::SaveStringToFile(FString::FromInt(R.Mementos),*MementoFile());
            Chime(659.26f,.11f);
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
        R.Choose(Arg);
        if(R.Desk()==EDesk::Trial && (First || Again)) BeginTrial(Thrown,First?R.TrialValues():Before,Again);
        Floor.RoomHover.Reset();
        Floor.View=FDieDisplay{};
        Floor.Desk=FDeskPick{};
        Floor.Page=0;
        if(R.Desk()==EDesk::Trial && !TrialThrow.Mask) Chime((R.HeldMask()&~Kept)?392.f:261.63f,.095f);
        else Chime(392.f,.08f);
        if(R.bCombat) EnterFight();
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

void AAfterHoursMode::FloorInput(APlayerController* PC,bool HasMouse,float Dt)
{
    if(Floor.Act.On() || TrialThrow.Mask) return;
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
    if(!bRolling && !bHold && !bDrawing && !bDragPending && !Floor.bBag && !Floor.bGear && !bHelp &&
       Floor.View.Slot<0 && Floor.View.Drag<0 && Pressed.Slot<0){
        if(Down(EKeys::Escape) && !Floor.bLesson){
            FloorAction(A::Pause);return;
        }
        if(Down(EKeys::F5)){FloorAction(A::SaveRun);return;}
        if(Down(EKeys::F9) && Floor.bHasSave){FloorAction(A::LoadRun);return;}
    }
    if(R.PendingGear>=0){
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
