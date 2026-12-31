#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "UnrealClient.h"

// -FloorCheck -HeroCheck -SaveCheck uses the isolated QA slot. Return false
// to let the ordinary floor bot continue its existing step on the same frame.
bool AAfterHoursMode::RunSaveCheck()
{
    using namespace DiceTable;
    using A=EFloorAction;
    if(!bFloorCheck) return false;
    auto& R=Floor.Route;
    auto Fail=[](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("FLOOR: check failed: save %s"),What);
        FPlatformMisc::RequestExit(false);
        return true;
    };
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,true,false);
    };
    auto PhysicalHand=[&](){
        if(bRivalRack || bCollectNpc || bRolling || bHold || Duel.Step!=EStep::Player ||
           bDrawing || Values.Num()!=TableCount() || Dice.Num()!=RackSize || Floor.Hand.Slots.Num()!=TableCount()) return false;
        for(int32 I=0;I<TableCount();I++){
            const int32 Slot=Floor.Hand.Slots[I];
            const auto* Die=Dice[I].Get();
            if(!R.Bag.IsValidIndex(Slot) || Prints[I]!=R.Bag[Slot].Faces || Prints[I].Len()!=6 ||
               Die->bHiddenInGame || !Die->IsCollisionEnabled() || Die->IsSimulatingPhysics()) return false;
            double Dot;
            const int32 Face=Up(Die->GetComponentQuat(),Dot)-1;
            if(Dot<.995 || Prints[I][Face]-'0'!=Values[I]) return false;
        }
        return true;
    };
    // Optional second process: load the last saved hand from the title menu
    // before the normal bot can start a new game or write to the QA slot.
    if(FParse::Param(FCommandLine::Get(),TEXT("ReloadCheck"))){
        if(Time<.6 || Time<PhaseAt) return true;
        if(TestPhase==0){
            if(!Floor.bSelecting || !HasSavedRun()) return Fail(TEXT("missing cold-start slot"));
            FloorAction(A::LoadRun);
            if(Floor.bSelecting || Floor.bPaused || !R.bCombat || R.Fights!=2 || R.Wins!=1 ||
               Duel.Round!=1 || Duel.Rolls!=1 || !PhysicalHand()) return Fail(TEXT("cold load"));
            TestPhase=52;PhaseAt=Time+.5;return true;
        }
        if(TestPhase==52){
            if(!PhysicalHand()) return Fail(TEXT("cold hand moved"));
            Shot(TEXT("FloorReload.png"));TestPhase=53;PhaseAt=Time+.25;return true;
        }
        UE_LOG(LogTemp,Display,TEXT("SAVE CHECK: cold load passed hero=%d hp=%d sum=%d"),Floor.Hero,R.HP,Sum);
        FPlatformMisc::RequestExit(false);
        return true;
    }
    if(bRolling || bHold || bDrawing || Floor.Lesson.Active() || bCollectNpc){
        if(CanSaveRun()) return Fail(TEXT("enabled during transition"));
        return false;
    }
    if(TestPhase==55) Hover=1;
    if(Time<PhaseAt) return TestPhase>=52 && TestPhase<=55;
    if(TestPhase==42){
        if(!Keeps.Contains(0) || !Keeps.Contains(3) || !CanSaveRun()) return Fail(TEXT("cannot pause first hand"));
        FloorAction(A::Pause);
        if(!Floor.bPaused || Floor.Menu!=FFloorPlay::EMenu::Pause) return Fail(TEXT("pause action"));
        TestPhase=52;PhaseAt=Time+.35;return true;
    }
    if(TestPhase==52){
        FloorAction(A::SaveRun);
        if(!Floor.bPaused || !HasSavedRun()) return Fail(TEXT("pause save"));
        TestPhase=53;PhaseAt=Time+.25;return true;
    }
    if(TestPhase==53){
        Shot(TEXT("FloorPause.png"));TestPhase=54;PhaseAt=Time+.2;return true;
    }
    if(TestPhase==55){
        if(KeepGlows[0]->bHiddenInGame || KeepGlows[3]->bHiddenInGame) return Fail(TEXT("restored glow"));
        TestPhase=42;
        return false;
    }
    const bool PauseSave=TestPhase==54;
    const bool Gear=TestPhase==33 && R.Wins==1 && R.Nodes==1 && R.PendingGear>=0;
    const bool Reward=TestPhase==0 && R.Wins==1 && R.Nodes==1 && Floor.Offering();
    const bool Chart=TestPhase==0 && R.Nodes==1 && R.IsMap() && R.PendingGear<0;
    const bool NextHand=TestPhase==0 && R.bCombat && R.Fights==2 && Duel.Round==1 &&
        Duel.Step==EStep::Player && Duel.Rolls==1 && Sum && Floor.View.Slot<0;
    if(!PauseSave && !Gear && !Reward && !Chart && !NextHand) return false;
    if(!PauseSave && (!CanSaveRun() || !SaveRun() || !HasSavedRun())) return Fail(TEXT("slot write"));

    const auto Before=Floor;
    const auto& Room=Before.Route;
    const auto Round=Duel;
    const auto SavedPips=Values;
    const auto Held=Keeps;
    const int32 Total=Sum;
    FTransform Pose[RackSize];
    // Deliberately change in-memory state. A load that returns success without
    // restoring the saved game must fail, even on an otherwise identical hand.
    Floor.Hero=(Before.Hero+1)%3;
    R.HP=R.HP==1?2:R.HP-1;
    R.Random.GetUnsignedInt();
    R.Gear.Reset();
    ++R.Gold;
    ++Floor.Energy;
    R.Copies.Reset();
    R.Bag[0].Liquid=1;
    R.Bag[0].bCursedLocked=!R.Bag[0].bCursedLocked;
    R.Bag[0].bArtisanModified=!R.Bag[0].bArtisanModified;
    if(Chart) Swap(R.Destinations[0],R.Destinations.Last());
    if(Gear) R.PendingGear=INDEX_NONE;
    if(Reward) R.Options.Reset();
    if(Room.bCombat){
        if(!PhysicalHand()) return Fail(TEXT("invalid original hand"));
        ++Floor.EnemyShield;
        ++Floor.RivalGuard;
        Floor.RivalKeep^=1;
        ++Floor.Rerolls;
        Floor.Cable=Before.Cable==0?INDEX_NONE:0;
        for(int32 I=0;I<TableCount();I++) Pose[I]=Dice[I]->GetComponentTransform();
        Keeps.Reset();
        Values[0]=Values[0]%6+1;
        Dice[0]->SetWorldLocation(Pose[0].GetLocation()+FVector(0,0,2),false,nullptr,ETeleportType::TeleportPhysics);
    }
    if(PauseSave) FloorAction(A::LoadRun);
    else if(!LoadRun()) return Fail(TEXT("slot read"));
    if(Floor.bSelecting || Floor.bPaused || Floor.Hero!=Before.Hero || Floor.Seed!=Before.Seed ||
       Floor.bLesson!=Before.bLesson || R.HP!=Room.HP || R.Hero!=Room.Hero || R.Gear!=Room.Gear ||
       R.Random.GetCurrentSeed()!=Room.Random.GetCurrentSeed() || R.Bag.Num()!=Room.Bag.Num() ||
       R.Trail!=Room.Trail || R.Current!=Room.Current || R.Destinations!=Room.Destinations ||
       R.Map.Num()!=Room.Map.Num() || R.bCombat!=Room.bCombat || R.PendingGear!=Room.PendingGear ||
       R.Options!=Room.Options || R.Fights!=Room.Fights || R.Wins!=Room.Wins || R.Title!=Room.Title)
        return Fail(TEXT("route or inventory changed"));
    if(R.Copies!=Room.Copies) return Fail(TEXT("copies_acquired_in_run"));
    if(R.Gold!=Room.Gold) return Fail(TEXT("Gold"));
    if(Floor.Energy!=Before.Energy) return Fail(TEXT("Energy"));
    for(int32 I=0;I<R.Bag.Num();I++){
        if(R.Bag[I].Kind!=Room.Bag[I].Kind || R.Bag[I].Faces!=Room.Bag[I].Faces) return Fail(TEXT("bag order"));
        if(R.Bag[I].Liquid!=Room.Bag[I].Liquid) return Fail(TEXT("Liquid"));
        if(R.Bag[I].bCursedLocked!=Room.Bag[I].bCursedLocked) return Fail(TEXT("is_cursed_locked"));
        if(R.Bag[I].bArtisanModified!=Room.Bag[I].bArtisanModified) return Fail(TEXT("artisan_modified"));
    }
    for(int32 I=0;I<R.Map.Num();I++){
        const auto& B=Room.Map[I];
        const auto& Now=R.Map[I];
        if(B.Rank!=Now.Rank || B.Row!=Now.Row || B.Type!=Now.Type || B.Next!=Now.Next ||
           B.Rival!=Now.Rival || R.CanReach(R.Current,I)!=Room.CanReach(Room.Current,I))
            return Fail(TEXT("map changed"));
    }
    if(Room.bCombat){
        if(Floor.EnemyShield!=Before.EnemyShield) return Fail(TEXT("EnemyShield"));
        if(Floor.Rerolls!=Before.Rerolls) return Fail(TEXT("Rerolls"));
        if(Floor.Cable!=Before.Cable) return Fail(TEXT("Cable"));
        if(!PhysicalHand() || Values!=SavedPips || Sum!=Total || Keeps.Num()!=Held.Num() ||
           Duel.Round!=Round.Round || Duel.Rolls!=Round.Rolls || Duel.NpcHand!=Round.NpcHand ||
           R.EnemyHP!=Room.EnemyHP || Floor.Incoming!=Before.Incoming || Floor.RivalGuard!=Before.RivalGuard ||
           Floor.RivalFirst!=Before.RivalFirst || Floor.RivalKeep!=Before.RivalKeep ||
           Floor.Hand.Slots!=Before.Hand.Slots || Floor.Hand.Bench!=Before.Hand.Bench ||
           Floor.Result.Values!=Before.Result.Values || Floor.Result.Attack!=Before.Result.Attack ||
           Floor.Result.Block!=Before.Result.Block) return Fail(TEXT("turn changed"));
        for(int32 I=0;I<TableCount();I++)
            if(Keeps.Contains(I)!=Held.Contains(I) || !Dice[I]->GetComponentTransform().Equals(Pose[I],.0001))
                return Fail(TEXT("pose or keep changed"));
    }else if(Reward && (!Floor.Offering() || Floor.VisibleDice()!=3)){
        return Fail(TEXT("missing reward choices"));
    }
    const TCHAR* Section=PauseSave?TEXT("paused hand"):Gear?TEXT("gear"):Reward?TEXT("reward"):
                         Chart?TEXT("first fork"):TEXT("second fight");
    UE_LOG(LogTemp,Display,TEXT("SAVE CHECK: %s passed hero=%d hp=%d sum=%d"),Section,Floor.Hero,R.HP,Sum);
    if(PauseSave){TestPhase=55;PhaseAt=Time+.3;return true;}
    return false;
}
