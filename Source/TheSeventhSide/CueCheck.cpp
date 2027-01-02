#include "AfterHoursMode.h"
#include "FloorGear.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// -FloorCheck -CueCheck stages fixed bags, then plays them through the real
// controller, thrown dice, queue and clocks. Nothing here writes a save slot.
bool AAfterHoursMode::RunCueCheck()
{
    using namespace DiceTable;
    using A=EFloorAction;
    auto& R=Floor.Route;
    auto& T=CueTest;
    auto Fail=[&](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("CUE CHECK: check failed: case=%d step=%d %s"),T.Case,T.Step,What);
        FPlatformMisc::RequestExit(false);
        return true;
    };
    auto Shot=[&](const FString& Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Cue%d_%s.png"),T.Case,*Name),true,false);
    };
    struct FSetup
    {
        const TCHAR* Name;
        int32 Hero, Boss, EnemyHP, Shield, Kinds[5];
        const TCHAR* Faces[5];
        TArray<int32> Gear;
        bool bMod, bDebt, bCable;
        // A sixth die on the table, then the rest of the bag to draw from.
        TArray<FFloorDie> More;
        // Throw the first three again and watch them change their own faces.
        bool bRecut=false;
    };
    auto Made=[](int32 Kind,const TCHAR* Faces){FFloorDie Die(Kind); Die.Faces=Faces; return Die;};
    // One odd face gives an edit somewhere legal to go. If it lands uppermost
    // the condition is missed, and the case is simply thrown again.
    static const FSetup Cases[]={
        {TEXT("chain and broken shield"),0,0,110,5,{46,52,27,22,28},
            {TEXT("111111"),TEXT("111111"),TEXT("222222"),TEXT("333333"),TEXT("333333")},{},false,false,false},
        {TEXT("automatic crown"),0,0,110,0,{114,114,61,115,115},
            {TEXT("111112"),TEXT("333333"),TEXT("666666"),TEXT("222222"),TEXT("222222")},{},true,false,false},
        {TEXT("automatic moon and a kill"),1,0,6,3,{116,116,77,117,117},
            {TEXT("222221"),TEXT("555556"),TEXT("666666"),TEXT("333333"),TEXT("333333")},{},true,false,false},
        {TEXT("stone gate and debt"),1,0,110,2,{14,108,100,117,117},
            {TEXT("666666"),TEXT("555555"),TEXT("333333"),TEXT("111111"),TEXT("111111")},{12,13},false,true,false},
        {TEXT("snared cable"),1,3,110,2,{116,107,116,117,116},
            {TEXT("111111"),TEXT("444444"),TEXT("333333"),TEXT("222222"),TEXT("666666")},{},false,false,true},
        {TEXT("dice that fetch dice"),0,0,170,0,{114,124,100,115,123},
            {TEXT("333333"),TEXT("222222"),TEXT("======"),TEXT("444444"),TEXT("555555")},{},false,false,false,
            {Made(115,TEXT("444444")),Made(120,TEXT("111111")),Made(122,TEXT("222222")),Made(114,TEXT("333333")),
             Made(115,TEXT("333333")),Made(121,TEXT("222222"))}},
        {TEXT("dice that change themselves"),0,0,170,0,{101,109,100,115,115},
            {TEXT("123456"),TEXT("232323"),TEXT("999999"),TEXT("444444"),TEXT("444444")},{},false,false,false,{},true},
        {TEXT("orbit then crown on one die"),0,0,110,0,{39,61,114,115,115},
            {TEXT("222234"),TEXT("666666"),TEXT("666666"),TEXT("444444"),TEXT("444444")},{},true,false,false},
        {TEXT("carbon paper"),2,0,170,0,{118,129,97,119,119},
            {TEXT("111111"),TEXT("555555"),TEXT("444444"),TEXT("222222"),TEXT("333333")},{},false,false,false},
        // From here on the opponent's own rule is in force.
        {TEXT("a pip struck out"),0,6,170,0,{114,114,114,115,115},
            {TEXT("666666"),TEXT("666666"),TEXT("333333"),TEXT("444444"),TEXT("111111")},{},false,false,false},
        {TEXT("lone dice feed the strike"),0,8,170,0,{114,114,114,115,115},
            {TEXT("666666"),TEXT("666666"),TEXT("333333"),TEXT("444444"),TEXT("111111")},{},false,false,false}
    };
    constexpr int32 FirstLaw=9;
    // -CueFrom=N -CueTo=N lets separate processes share the list.
    int32 To=UE_ARRAY_COUNT(Cases);
    FParse::Value(FCommandLine::Get(),TEXT("CueTo="),To);
    if(!T.Case && !T.Step) FParse::Value(FCommandLine::Get(),TEXT("CueFrom="),T.Case);
    if(T.Case>=FMath::Min(To,int32(UE_ARRAY_COUNT(Cases)))){
        UE_LOG(LogTemp,Display,TEXT("CUE CHECK: passed cases=%d cues=%d"),T.Case,T.Total);
        FPlatformMisc::RequestExit(false);
        return true;
    }
    const auto& C=Cases[T.Case];
    static int32 ExpectedGuard=0;
    if(T.Step==0){
        if(Time<1.2f || bRolling || bHold) return true;
        Floor.Hero=C.Hero;
        Floor.bSelecting=false;
        Floor.Menu=FFloorPlay::EMenu::Home;
        R.Start(471+T.Case,C.Hero);
        R.Fights=2; R.Wins=1; R.Enemy=4; R.BossId=C.Boss; R.Cap=16; R.HP=74;
        R.EnemyHP=R.MaxEnemyHP=C.EnemyHP;
        R.bOldRoads=T.Case<FirstLaw;
        R.Gear=C.Gear;
        R.Bag.Reset();
        for(int32 I=0;I<5;++I){
            FFloorDie Die(C.Kinds[I]);
            Die.Faces=C.Faces[I];
            R.Bag.Add(Die);
        }
        R.Bag.Append(C.More);
        EnterFight();
        Floor.Hand.Slots={0,1,2,3,4};
        if(C.More.Num()) Floor.Hand.Slots.Add(5);
        Floor.EnemyShield=C.Shield;
        Floor.Cable=C.bCable?1:INDEX_NONE;
        Floor.Counter=C.bCable?FFloorPlay::CableHit:0;
        Floor.bLesson=false;
        T.Step=1; T.Started=Time; T.Strikes=0; T.Seen=0; T.LastCue=INDEX_NONE; T.LastStart=-1;
        T.bCopied=false; T.Grown=0; T.bTurned=T.bTossed=false;
        return true;
    }
    if(Time-T.Started>45.f){
        UE_LOG(LogTemp,Error,TEXT("CUE CHECK: step=%d rolls=%d sum=%d hold=%d rolling=%d drawing=%d collect=%d keeps=%d table=%d menu=%d lesson=%d wait=%.1f"),
            int32(Duel.Step),Duel.Rolls,Sum,bHold,bRolling,bDrawing,bCollectNpc,Keeps.Num(),TableCount(),Floor.bSelecting,Floor.Lesson.Active(),PhaseAt-Time);
        return Fail(TEXT("stuck"));
    }

    // Capture every individual cue at the middle of its own interval.
    if(const auto* Cue=Floor.Cue()){
        const bool Fresh=T.LastStart!=Floor.CueStart || T.LastCue!=Floor.CueIndex;
        const float Age=Time-Floor.CueStart-Floor.CueTime(Floor.CueIndex);
        if(Fresh && Age>Cue->Span()*.62f){
            const bool Law=Cue->Kind==FProcCue::Law;
            if(Law!=(T.Case>=FirstLaw)) return Fail(TEXT("rule cue"));
            if((!Law && Cue->After.IsEmpty() && (Cue->Gear<0)!=(Cue->Slot>=0)) || (Cue->Targets&~Floor.Hand.All()))
                return Fail(TEXT("cue without an origin"));
            if(!Cue->After.IsEmpty() && Values!=Cue->After) return Fail(TEXT("intermediate face mismatch"));
            if(T.LastStart==Floor.CueStart && Floor.CueIndex!=T.LastCue+1) return Fail(TEXT("cue skipped"));
            if(Floor.CueIndex>0){
                const auto& Prior=Floor.Queue[Floor.CueIndex-1];
                if((Prior.Gear>=0 && Cue->Gear<0 && !Law) || (Cue->Gear<0 && Cue->Slot>=0 &&
                    Cue->After.IsEmpty()==Prior.After.IsEmpty() && Cue->Slot<Prior.Slot)) return Fail(TEXT("cue order"));
            }
            T.LastStart=Floor.CueStart; T.LastCue=Floor.CueIndex;
            ++T.Seen; ++T.Total;
            Shot(FString::Printf(TEXT("Proc%d"),T.Seen));
        }
    }
    const float Left=NextStep-Time;
    if(!T.bTurned) for(const auto& Turn:Turns) if(Turn.bOn && Turn.bDone){
        T.bTurned=true;
        Shot(TEXT("Turn"));
        break;
    }
    if(Duel.Step==EStep::Reveal && !Floor.Cue() && T.Step==2){
        if(Values!=Duel.PlayerHand) return Fail(TEXT("final faces differ from strike"));
        if(Left<FCombatTiming::Strike-.42f){Shot(FString::Printf(TEXT("Strike%d"),T.Strikes+1));T.Step=3;}
        return true;
    }
    if(Duel.Step==EStep::Score){
        const auto& S=Floor.Strike;
        const float Age=Floor.ScoreSpan()-Left;
        float Growth=0;
        const int32 Grow=Floor.Growing(Left,Growth);
        if(Grow!=INDEX_NONE && Growth>.42f && T.Grown==Grow){
            const auto& Rise=Floor.Grown[Grow];
            if(Prints[Rise.Slot]!=R.Bag[Floor.Hand.Slots[Rise.Slot]].Faces){
                // On a long frame this runs before the face is cut later in the same tick.
                if(Growth<.75f) return true;
                return Fail(TEXT("raised face not on the die"));
            }
            ++T.Grown;
            Shot(FString::Printf(TEXT("Grow%d"),T.Grown));
        }
        if(const float Copy=Floor.Copying(Left);Copy>.62f && !T.bCopied){
            if(!Twin || Twin->bHiddenInGame || !Floor.CopyInAir(Left)) return Fail(TEXT("copy not in the air"));
            T.bCopied=true;
            Shot(TEXT("Copy"));
        }
        if(T.Step==3){
            ++T.Strikes;
            const bool Follow=R.EnemyHP>0 && (Floor.Gate>=0 || (Floor.bDebt && !Floor.bSecond));
            if(S.Absorbed+S.ShieldLeft!=S.ShieldBefore || S.bAnswered!=(R.EnemyHP>0 && !Follow) ||
               (!S.bAnswered && (S.HpLoss || S.ShieldGrant)) ||
               (S.bAnswered && (S.ShieldGrant!=Floor.EnemyShield || S.ShieldGrant!=Floor.Foe().Y)))
                return Fail(TEXT("strike receipt"));
            ExpectedGuard=S.ShieldGrant;
            T.Step=4;
        }
        if(T.Step==4 && Age>.30f){Shot(FString::Printf(TEXT("Impact%d"),T.Strikes));T.Step=5;}
        else if(T.Step==5 && Age>.78f){Shot(FString::Printf(TEXT("Answer%d"),T.Strikes));T.Step=6;}
        else if(T.Step==6 && (S.bAnswered || !R.EnemyHP)){
            const int32 Strikes=C.bDebt?3:1;
            if(T.Strikes!=Strikes) return Fail(TEXT("wrong number of strikes"));
            // Dice that only add to the total have nothing to act out.
            const bool Quiet=T.Case==0 || C.bCable;
            if(Quiet!=(T.Seen==0)) return Fail(TEXT("wrong dice acted"));
            if((C.bMod || T.Case==8) && T.Seen!=(T.Case==7?2:1)) return Fail(TEXT("missing automatic cue"));
            if(C.EnemyHP<20 && R.EnemyHP) return Fail(TEXT("lethal strike missed"));
            if(C.More.Num() && (Floor.Hand.Drawn<3 || Floor.Hand.BankAttack+Floor.Hand.BankBlock<5 || Floor.LevelUp!=FIntPoint(13,16)))
                return Fail(TEXT("draws, bank or level"));
            if(T.Case==9 && (Floor.Result.Dock!=12 || Floor.Result.LawMask!=3)) return Fail(TEXT("struck pips"));
            if(T.Case==10 && Floor.Result.Threat!=8) return Fail(TEXT("fed strike"));
            if(C.bCable && S.Pierce!=FFloorPlay::CableHit) return Fail(TEXT("counter pierce"));
            T.Step=7;
        }
        return true;
    }
    if(T.Step==7){
        if(T.Case==8 && (R.Bag.Num()!=6 || !R.Bag.Last().bCopy || R.Bag.Last().Kind!=97 || !T.bCopied || !Twin->bHiddenInGame)) return Fail(TEXT("copy missing"));
        if((C.More.Num() || C.bRecut) && T.Grown!=1) return Fail(TEXT("growth not shown"));
        // The next beat must arrive on its own: a new round, or a won fight.
        if(!R.bCombat || (Duel.Step==EStep::Opening && Duel.Round==2)){
            if(R.bCombat && Floor.EnemyShield!=ExpectedGuard) return Fail(TEXT("shield lost between rounds"));
            UE_LOG(LogTemp,Display,TEXT("CUE CHECK: case %d %s passed strikes=%d cues=%d tries=%d"),T.Case,C.Name,T.Strikes,T.Seen,T.Tries+1);
            ++T.Case; T.Step=0; T.Tries=0;
        }
        return true;
    }
    if(Duel.Step!=EStep::Player || bCollectNpc || bRolling || bHold || Time<PhaseAt) return true;
    // The first forced strike returns through a throw. FloorLand asks for a cast.
    if(!Sum){
        if(!Duel.Rolls) FloorAction(A::Toss);
        PhaseAt=Time+.4;
        return true;
    }
    if(T.Step==1){
        if(C.bMod && (Floor.Chain.Steps.IsEmpty() || (T.Case==7 && Values[0]!=2))){
            if(++T.Tries>8) return Fail(TEXT("automatic edit never triggered"));
            T.Step=0;
            return true;
        }
        if((T.Case==1 && Floor.Result.Values[0]!=2) ||
           (T.Case==2 && (Floor.Result.Values[0]!=1 || Floor.Result.Values[1]!=6)) ||
           (T.Case==7 && (Floor.Chain.Steps.Num()!=2 || Floor.Chain.Steps[0].Values[0]!=3 || Floor.Result.Values[0]!=4)))
            return Fail(TEXT("automatic preview"));
        if(C.bRecut){
            // Both number changes on the felt need luck: the watch must land
            // on the face it already showed.
            if(!T.bTossed){
                T.bTossed=true;
                Keeps={2,3,4};
                SyncRetained();
                FloorAction(A::Toss);
                if(!bHold) return Fail(TEXT("reroll refused"));
                return true;
            }
            if(!T.Seen) return Fail(TEXT("flask did not act"));
            for(const auto& Turn:Turns) if(Turn.bOn && !Turn.bDone) return true;
            if(!T.bTurned || Prints[0]!=R.Bag[Floor.Hand.Slots[0]].Faces){
                if(!T.bTurned && ++T.Tries<=8){T.Step=0;return true;}
                return Fail(TEXT("watch or flask face"));
            }
        }
        Shot(TEXT("Ready"));
        if(C.bCable && Floor.Cable!=1) return Fail(TEXT("cable missing"));
        T.Step=C.More.Num() || T.Case>=FirstLaw?12:10; PhaseAt=Time+.3; return true;
    }
    if(T.Step>=12){
        // The rules page over a full table, once.
        if(T.Step==12) bHelp=true;
        else if(T.Step==13) Shot(TEXT("Rules"));
        else bHelp=false;
        T.Step=T.Step<14?T.Step+1:10; PhaseAt=Time+.3; return true;
    }
    if(T.Step==10){
        if(C.bCable){
            Toggle(1);
            if(!Keeps.Contains(1) || Floor.Result.Pierce!=FFloorPlay::CableHit || Floor.Rerolls) return Fail(TEXT("snare"));
        }
        if(C.bDebt!=Floor.Halved()) return Fail(TEXT("debt not in force"));
        Shot(TEXT("Choice"));
        T.Step=11; PhaseAt=Time+.3; return true;
    }
    if(T.Step==11 || T.Step==6 || T.Step==5 || T.Step==4){
        const int32 Expected=FMath::Min(R.EnemyHP,Floor.NetDamage());
        T.Step=2;
        FloorAction(A::Cast);
        if(Duel.Step!=EStep::Reveal) return Fail(TEXT("cast rejected"));
        if(Floor.Gate<0 && FMath::Min(R.EnemyHP,Floor.NetDamage())!=Expected) return Fail(TEXT("preview changed on cast"));
        return true;
    }
    return Fail(TEXT("unexpected turn"));
}
