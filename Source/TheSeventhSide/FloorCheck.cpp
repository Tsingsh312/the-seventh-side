#include "AfterHoursMode.h"
#include "FloorHeroes.h"
#include "FloorGear.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Materials/Material.h"

// Play through the real turn controller, physical dice and room actions. Only the
// player's decisions and room seed are scripted. No change to HP or landed faces.
void AAfterHoursMode::FloorCheck(APlayerController* PC,float Dt)
{
    using namespace DiceTable;
    using A=EFloorAction;
    using Choice=FFloorRoute::EAction;
    auto& R=Floor.Route;
    auto Fail=[](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("FLOOR: check failed: %s"),What);
        FPlatformMisc::RequestExit(false);
    };
    auto Shot=[this](const FString& Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Floor")+Name+TEXT(".png")),true,false);
        PhaseAt=Time+.16;
    };
    if(bFloorCheck && FParse::Param(FCommandLine::Get(),TEXT("TaleCheck"))){
        TaleCheck(PC);
        return;
    }
    if(bFloorCheck && FParse::Param(FCommandLine::Get(),TEXT("BoonCheck"))){
        BoonCheck(PC);
        return;
    }
    if(bFloorCheck && bTalkCheck){
        TalkCheck(PC);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("SaveCheck")) && RunSaveCheck()) return;
    if(Time>1500){Fail(TEXT("timeout"));return;}
    // Check the previous tick's rendered selection, including rack swaps,
    // inspection, gathering and the entire flight of the loose dice.
    if(KeepGlows.Num()!=RackSize || RivalGlows.Num()!=RackSize){Fail(TEXT("missing keep shells"));return;}
    for(int32 I=0;I<RackSize;I++){
        auto* Glow=(bRivalRack?RivalGlows:KeepGlows)[I].Get();
        const auto* Idle=(bRivalRack?KeepGlows:RivalGlows)[I].Get();
        const auto* Die=Dice[I].Get();
        const bool Lit=!Glow->bHiddenInGame;
        const bool Held=bCollectNpc?I<R.EnemyDice() && (Floor.RivalKeep&(1<<I))!=0:!bDrawing && Keeps.Contains(I);
        const bool Visible=R.bCombat && !Die->bHiddenInGame && Die->IsCollisionEnabled();
        if(Lit!=(Visible && (Held || GlowHover==I || (!bRivalRack && Floor.Cue() && Floor.Cue()->Slot==I))) || !Idle->bHiddenInGame ||
           Glow->GetAttachParent()!=Die || Glow->IsCollisionEnabled() ||
           (Lit && (!Glow->GetProcMeshSection(0) || Glow->GetProcMeshSection(0)->ProcIndexBuffer.IsEmpty())) ||
           !Glow->GetMaterial(0) || Glow->GetMaterial(0)->GetMaterial()->GetFName()!=TEXT("M_KeepGlow")){
            Fail(TEXT("keep glow mismatched"));return;
        }
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CueCheck")) && RunCueCheck()) return;
    if(FParse::Param(FCommandLine::Get(),TEXT("RivalCheck")) && RunRivalCheck()) return;
    if(bRolling && TestPhase==2 && R.Fights==1 && Duel.Round==1 && Elapsed>.14f && Keeps.Num()){
        Shot(TEXT("HeldRoll"));TestPhase=44;
    }
    if(TestPhase==42) Hover=1;
    if(bRolling || bHold || bDrawing || Time<PhaseAt) return;
    if(Floor.Lesson.Active()){
        using Cue=FFloorLesson::ECue;
        const auto& Lesson=Floor.Lesson;
        if(Lesson.Age<.36f || Lesson.FadeOut>=0) return;
        const int32 Expected=int32(Lesson.Cue)-1;
        if(!Floor.Hits.IsEmpty() || bRivalRack || Duel.Rolls!=Expected ||
           Duel.Step!=EStep::Player || bCollectNpc || !R.bCombat || !Floor.bLesson){
            Fail(TEXT("invalid tutorial focus"));return;
        }
        if(TestPhase!=39){
            Shot(Lesson.Cue==Cue::Throw?TEXT("LessonThrow"):Lesson.Cue==Cue::Keep?TEXT("LessonKeep"):TEXT("LessonDone"));
            TestPhase=39;return;
        }
        const auto Before=Values;
        const int32 Locks=Keeps.Num();
        FloorAction(A::Cast);
        FloorAction(A::Toss);
        FloorAction(A::Bag);
        DismissLesson(false);
        if(Values!=Before || Keeps.Num()!=Locks || bHold || Floor.bBag || Duel.Step!=EStep::Player ||
            Duel.Rolls!=Expected || Floor.bLesson==(Lesson.Cue==Cue::Resolve)){
            Fail(TEXT("focus changed hand"));return;
        }
        if(!Floor.bLesson) UE_LOG(LogTemp,Display,TEXT("HERO: tutorial passed hero=%d"),Floor.Hero);
        TestPhase=0;return;
    }
    if(Floor.bSelecting){
        if(Time<1.25f) return;
        if(TestPhase==0){
            Shot(TEXT("Home")); TestPhase=30;return;
        }
        if(TestPhase==30 || TestPhase==56 || TestPhase==57){
            const auto* Hit=Floor.Hits.FindByPredicate([](const FFloorHit& H){return H.Action==A::Settings;});
            if(!Hit){Fail(TEXT("missing Settings hit region"));return;}
            Pointer=Hit->Center;
            Floor.MenuIndex=INDEX_NONE;
            if(TestPhase==30){TestPhase=56;PhaseAt=Time+.65f;return;}
            if(TestPhase==56){Shot(TEXT("MenuHover"));TestPhase=57;return;}
            const auto* Under=Floor.Hits.FindByPredicate([&](const FFloorHit& H){return H.Contains(Pointer);});
            if(Under!=Hit){Fail(TEXT("overlapping menu targets"));return;}
            FloorAction(Under->Action);
            Pointer=FVector2D::ZeroVector;
            FloorAction(A::SetOption,1);
            if(bTrails){Fail(TEXT("settings toggle"));return;}
            FloorAction(A::SetOption,1);
            Shot(TEXT("Settings")); TestPhase=31;return;
        }
        if(TestPhase==31){
            FloorAction(A::Home);
            FloorAction(A::Heroes);
            TestPhase=36;PhaseAt=Time+.54;return;
        }
        if(TestPhase==36){Shot(TEXT("Heroes"));TestPhase=23;return;}
        if(TestPhase==23){
            FloorAction(A::SelectHero,1);
            TestPhase=37;PhaseAt=Time+.54;return;
        }
        if(TestPhase==37){Shot(TEXT("Wave"));TestPhase=24;return;}
        if(TestPhase==24){
            FloorAction(A::SelectHero,2);
            TestPhase=38;PhaseAt=Time+.54;return;
        }
        if(TestPhase==38){Shot(TEXT("Camera"));TestPhase=32;return;}
        int32 Chosen=1;
        FParse::Value(FCommandLine::Get(),TEXT("Hero="),Chosen);
        FloorAction(A::SelectHero,Chosen);
        FloorAction(A::Teach);
        if(!Floor.bLesson || !R.bCombat || R.IsMap() || R.Current!=R.Entrance ||
           R.Nodes!=1 || R.Fights!=1 || R.Enemy!=0 || Floor.Hero!=Chosen){
            Fail(TEXT("character entry"));return;
        }
        TestPhase=0;
        return;
    }
    if(R.ReadingTale()){
        const int32 Pick=R.TaleOption();
        if(Pick<0){Fail(TEXT("no legal tale choice"));return;}
        FloorAction(A::Choose,Pick);
        TestPhase=0;
        PhaseAt=Time+.09;
        return;
    }
    if(R.PendingGear>=0){
        if(TestPhase!=33 && TestPhase!=34){
            Shot(R.Wins==1?TEXT("Gear"):TEXT("Loot"));TestPhase=33;return;
        }
        if(TestPhase==33){
            const bool Take=!FFloorGear::Risk(R.PendingGear) || R.Gear.IsEmpty();
            const int32 Before=R.Gear.Num();
            FloorAction(Take?A::GearTake:A::GearSkip);
            if(R.Gear.Num()!=Before+int32(Take) || R.PendingGear>=0){Fail(TEXT("gear reward"));return;}
            FloorAction(A::Gear);
            Shot(TEXT("Equipment"));TestPhase=34;return;
        }
    }
    if(TestPhase==34){
        FloorAction(A::Gear);
        if(Floor.bGear){Fail(TEXT("gear overlay"));return;}
        TestPhase=0;PhaseAt=Time+.24;return;
    }
    if(R.bCombat && R.Fights==1 && Duel.Round==1){
        const float Remaining=NextStep-Time;
        if(bCollectNpc && Remaining<FCombatTiming::Intent-.42f && Remaining>FCombatTiming::Intent-.56f){
            Shot(TEXT("Intent"));return;
        }
        if(Duel.Step==EStep::Reveal && Remaining<FCombatTiming::Strike-.38f && Remaining>FCombatTiming::Strike-.52f){
            Shot(TEXT("Strike"));return;
        }
        if(Duel.Step==EStep::Score && Remaining<.96f && Remaining>.82f){
            Shot(TEXT("Impact"));return;
        }
    }
    if(bCollectNpc){
        if(!bRivalRack || TableCount()!=R.EnemyDice() || Duel.NpcHand.Num()!=TableCount() ||
           Floor.RivalFirst.Num()!=TableCount() || Floor.RivalKeep!=R.EnemyKeep(Floor.RivalFirst)){
            Fail(TEXT("rival rack or holds"));return;
        }
        int32 AttackPips=0,GuardPips=0;
        for(int32 I=0;I<TableCount();++I){
            if(Prints[I]!=R.EnemyFaces(I) || ((Floor.RivalKeep&(1<<I)) && Duel.NpcHand[I]!=Floor.RivalFirst[I])){
                Fail(TEXT("rival print or held pip"));return;
            }
            (R.EnemyGuard(I)?GuardPips:AttackPips)+=Duel.NpcHand[I];
        }
        if(Floor.Incoming!=AttackPips+int32(R.Difficulty>=3) ||
           Floor.RivalGuard!=GuardPips+int32(R.Difficulty>=2 && GuardPips>0)) Fail(TEXT("rival intent sum"));
        return;
    }
    const bool Short=FParse::Param(FCommandLine::Get(),TEXT("InspectCheck"));
    if(Dice.Num()!=RackSize || OtherDice.Num()!=RackSize || Dice[0]==OtherDice[0]){
        Fail(TEXT("shared rack"));return;
    }
    if(R.bCombat){
        for(int32 I=0;I<RackSize;I++){
            if(!OtherDice[I]->bHiddenInGame || OtherDice[I]->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
               OtherDice[I]->IsSimulatingPhysics() || OtherDice.Contains(Dice[I])){
                Fail(TEXT("inactive rack still on table"));return;
            }
        }
        if(R.Fights==1 && Duel.Round==2 && Duel.Step==EStep::Opening && TestPhase==0){
            if(!bRivalRack){Fail(TEXT("wrong opponent rack"));return;}
            Shot(TEXT("RivalReady"));TestPhase=15;return;
        }
        if(TestPhase==15 && Duel.Step==EStep::Player){
            Shot(TEXT("PlayerReady"));TestPhase=0;return;
        }
    }
    if(!R.bCombat && R.Wins==1 && R.Title==TEXT("值夜人的礼物")){
        auto& V=Floor.View;
        if(TestPhase!=7 && TestPhase!=10 && TestPhase!=11 && TestPhase!=12 && TestPhase!=16 && (TestPhase<48 || TestPhase>51)){
            Pointer=FVector2D::ZeroVector;
            Shot(TEXT("Gift"));
            TestPhase=10;
            return;
        }
        if(TestPhase==10){
            if(DisplayDice.Num()!=3 || V.Faces[0]!=FFloorDie(R.OfferedKind(0)).Faces || V.Faces[1]!=FFloorDie(R.OfferedKind(1)).Faces ||
               V.Faces[2]!=FFloorDie(R.OfferedKind(2)).Faces){
                Fail(TEXT("reward mismatch"));return;
            }
            int32 W,H;
            PC->GetViewportSize(W,H);
            const FLayout L(W,H);
            for(int32 I=0;I<3;I++){
                Pointer=FVector2D(L.X+(I-1)*326*L.S,L.Y-122*L.S);
                if(DisplayUnderPointer()!=I){Fail(TEXT("wrong reward under mouse"));return;}
            }
            Pointer=FVector2D::ZeroVector;
            V.Focus=1;
            TestPhase=16;PhaseAt=Time+.25;return;
        }
        if(TestPhase==16){
            Shot(TEXT("GiftDetail"));TestPhase=11;return;
        }
        if(TestPhase==11){
            const FQuat Before=V.Rotation[1], Other=V.Rotation[0];
            RotateDisplay(1,{113,-77});
            if(V.Rotation[1].Equals(Before) || !V.Rotation[0].Equals(Other)){Fail(TEXT("wrong die rotated"));return;}
            Shot(TEXT("GiftTurn")); TestPhase=12;return;
        }
        if(TestPhase==12){
            V.Focus=2;
            TestPhase=48;PhaseAt=Time+.36f;return;
        }
        if(TestPhase==48){
            Shot(TEXT("Glass"));TestPhase=49;return;
        }
        if(TestPhase==49){
            RotateDisplay(2,{101,128});
            TestPhase=50;PhaseAt=Time+.21f;return;
        }
        if(TestPhase==50){
            Shot(TEXT("GlassTurn"));TestPhase=51;return;
        }
        if(TestPhase==51){
            if(R.Bag.Num()!=4+int32(R.Difficulty>=1) || Floor.Hits.Num()<5){Fail(TEXT("drag consumed reward"));return;}
            FloorAction(A::Choose,Short?2:0);
            TestPhase=0;return;
        }
    }
    if(R.bCombat && Duel.Step==EStep::Player && R.Fights==2 && Duel.Round==1 && Sum){
        if(bRivalRack || !OtherDice[0]->bHiddenInGame){Fail(TEXT("rival not stowed"));return;}
        if(TestPhase==0){
            int32 Slot=0;
            for(int32 I=0;I<TableCount();I++) if(!FFloorDie::Starter(R.Bag[Floor.Hand.Slots[I]].Kind)){Slot=I;break;}
            OpenDie(Slot);
            TestPhase=13;PhaseAt=Time+.28;return;
        }
        if(TestPhase==13){
            RotateDisplay(0,{53,-41});
            Shot(TEXT("Inspect"));TestPhase=14;return;
        }
        if(TestPhase==14){
            const int32 Slot=Floor.View.Slot;
            FloorAction(A::KeepDie);
            if(!Keeps.Contains(Slot) || Dice[Slot]->bHiddenInGame || Duel.Rolls!=1 || Values!=TArray<int32>(Floor.Hand.Landed())){
                Fail(TEXT("inspection changed hand"));return;
            }
            Keeps.Reset();
            UE_LOG(LogTemp,Display,TEXT("DISPLAY: check passed"));
            if(Short){FPlatformMisc::RequestExit(false);return;}
            TestPhase=0;
        }
    }
    if(R.bEnded){
        if(TestPhase!=9){
            Shot(TEXT("End")); TestPhase=9;return;
        }
        const bool Won=R.bWon;
        const int32 Wins=R.Wins;
        if(Won) FloorAction(A::Remember,1);
        FloorAction(A::Restart);
        if(!R.bCombat || R.IsMap() || R.Current!=R.Entrance || R.Enemy!=0 || R.Fights!=1 ||
           R.HP!=90 || R.Bag.Num()!=4+int32(R.Difficulty>=1) || R.Nodes!=1 || R.Wins || Floor.Hand.bTimeUsed || Sum || Keeps.Num()){
            Fail(TEXT("dirty reset"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("FLOOR: check complete wins=%d won=%d reset=ok"),Wins,int(Won));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(!R.bCombat){
        const bool Long=FParse::Param(FCommandLine::Get(),TEXT("FloorLong"));
        int32 I=0;
        for(auto Type:{Choice::Rest,Choice::UseBandage,Choice::Draw,Choice::Take,Choice::Bandage,Choice::Next}){
            if(R.FindOption(Type)>=0){I=R.FindOption(Type);break;}
        }
        if(R.FindOption(Choice::BuyGear)>=0 || R.FindOption(Choice::RerollShop)>=0) I=R.FindOption(Choice::Skip);
        if(R.IsMap() && I!=R.FindOption(Choice::UseBandage)){
            using Kind=FFloorRoute::ERoom;
            TArray<int32> Score;
            Score.SetNumZeroed(R.Map.Num());
            for(int32 Id=R.Map.Num()-1;Id>=0;--Id){
                const Kind Room=R.VisibleRoom(Id);
                const int32 Value=Room==Kind::Rest?6:Room==Kind::Cache?4:Room==Kind::Elite?(Long?8:-20):0;
                int32 Best=R.Map[Id].Next.IsEmpty()?0:MIN_int32;
                for(int32 Next:R.Map[Id].Next) Best=FMath::Max(Best,Score[Next]);
                Score[Id]=Best+Value+(Long?40:-40);
            }
            for(int32 J=1;J<R.Destinations.Num();++J)
                if(Score[R.Destinations[J]]>Score[R.Destinations[I]]) I=J;
            if(R.Nodes==1 && FParse::Param(FCommandLine::Get(),TEXT("LowerEntrance"))) I=R.Destinations.Num()-1;
        }
        const bool SignatureReward=R.Tale<0 && R.OfferCount()>=3 && R.FindOption(Choice::Take)==0 &&
            FFloorDie::OwnerOf(R.OfferedKind(2))==Floor.Hero;
        const bool Build=R.Wins==2 && SignatureReward;
        if(SignatureReward){
            I=2;
            Floor.View.Focus=I;
        }
        if(!R.Options.IsValidIndex(I)){Fail(TEXT("dead room"));return;}
        if(R.IsMap()){
            if(!R.Wins || (R.Nodes==1 && R.Layer==1 && (R.Current!=R.Entrance || R.Destinations.Num()<2))){
                Fail(TEXT("map before opening win or missing first fork"));return;
            }
            if(TestPhase!=7 && TestPhase!=35){
                Pointer=FVector2D::ZeroVector;
                Shot(R.Nodes==1?TEXT("Chart"):FString::Printf(TEXT("Map%02d"),R.Nodes));
                TestPhase=35;return;
            }
            if(TestPhase==35){
                TSet<int32> Buttons;
                for(const auto& Hit:Floor.Hits) if(Hit.Action==A::Choose){
                    if(!R.Options.IsValidIndex(Hit.Arg) || Buttons.Contains(Hit.Arg)){
                        Fail(TEXT("wrong map hit target"));return;
                    }
                    Buttons.Add(Hit.Arg);
                    if(Hit.Arg==I) Pointer=Hit.Center;
                }
                if(Buttons.Num()!=R.Options.Num()){Fail(TEXT("map missing buttons"));return;}
                if(R.Destinations.IsValidIndex(I)){
                    if(Floor.RoomHover.Num()!=R.Map.Num()){Fail(TEXT("missing map animation"));return;}
                    if(Floor.RoomHover[R.Destinations[I]]<.99f){
                        if(Time>PhaseAt+2.f) Fail(TEXT("room hover failed"));
                        return;
                    }
                }
                Shot(FString::Printf(TEXT("Preview%02d"),R.Nodes));
                TestPhase=7;return;
            }
            if(R.Nodes==1 && FParse::Param(FCommandLine::Get(),TEXT("ChartCheck"))){
                UE_LOG(LogTemp,Display,TEXT("CHART: first fork passed"));
                FPlatformMisc::RequestExit(false);return;
            }
        }else if(TestPhase!=7){
            Shot(Build?TEXT("Signature"):R.Enemy==4?TEXT("Spoils"):R.Fights==1 && R.FindOption(Choice::Take)>=0?
                TEXT("Reward"):FString::Printf(TEXT("Node%d"),R.Nodes));
            TestPhase=7;return;
        }
        FloorAction(A::Choose,I);
        TestPhase=0;
        PhaseAt=Time+.09;
        return;
    }
    if(Duel.Step!=EStep::Player || bCollectNpc) return;
    if(R.Fights==1 && Duel.Round==1 && !Sum && TestPhase==0 && Floor.RivalKeep!=(1<<R.EnemyDice())-1){
        int32 W,H;
        PC->GetViewportSize(W,H);
        const FLayout L(W,H);
        Pointer={L.X,L.Y-414*L.S};
        Shot(TEXT("History"));TestPhase=17;return;
    }
    if(!Sum){
        if(R.Enemy==4 && Duel.Round==1 && TestPhase!=4){
            Shot(TEXT("Boss"));TestPhase=4;return;
        }
        if(Duel.Rolls || Keeps.Num()){Fail(TEXT("inherited NPC roll"));return;}
        if(TableCount()!=FMath::Min(R.HandSize(),R.Bag.Num())){Fail(TEXT("layer opening hand"));return;}
        FloorAction(A::Toss);
        TestPhase=0;return;
    }
    if(Floor.Result.Values.Num()!=TableCount()){Fail(TEXT("missing roll"));return;}
    for(int32 I=0;I<TableCount();I++){
        if(!R.Bag[Floor.Hand.Slots[I]].HasFace(Values[I])){Fail(TEXT("wrong face"));return;}
    }
    if(R.Fights==1 && Duel.Round==1 && Duel.Rolls==1 && TestPhase==0){
        const int32 Slot=SlotFromLeft(PC,0);
        FVector2D Pt;
        PC->ProjectWorldLocationToScreen(Dice[Slot]->GetComponentLocation(),Pt);
        const auto Tap=[&](){
            Floor.DiePress.Begin(Slot);
            ResolveDiePress(.08f,Pick(PC,Pt),false,true);
        };
        Tap();
        if(!Keeps.Contains(Slot) || Floor.View.Slot>=0){Fail(TEXT("tap failed"));return;}
        Tap();
        Floor.DiePress.Begin(Slot);
        ResolveDiePress(.35f,Pick(PC,Pt),true,false);
        if(Keeps.Num() || Floor.View.Slot!=Slot || Floor.View.Drag!=0){Fail(TEXT("hold failed"));return;}
        Floor.View.Drag=INDEX_NONE;
        TestPhase=18;PhaseAt=Time+.22;return;
    }
    if(TestPhase==18){
        Shot(TEXT("Plain"));TestPhase=19;return;
    }
    if(TestPhase==19){
        const int32 Slot=Floor.View.Slot;
        FloorAction(A::PutBack);
        const int32 Row=Floor.Result.ComboRow;
        int32 Sides[2]={};
        for(int32 I=0;I<TableCount();++I){
            const auto& Die=R.Bag[Floor.Hand.Slots[I]];
            if(!Die.bCursedLocked) Sides[FFloorDie::Guards(Die.Kind)]+=Values[I];
        }
        if(TableCount()!=4+int32(R.Difficulty>=1) || Floor.Result.Block!=Sides[1]+FFloorHeroes::Block(Floor.Hero,Row) ||
            Floor.Result.Attack!=Sides[0]+FFloorHeroes::Attack(Floor.Hero,Row) ||
            Duel.Rolls!=1 || Keeps.Num() || Dice[Slot]->bHiddenInGame){
            Fail(TEXT("bad fixed roles"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("HERO: opening attack and defense dice passed"));
        TestPhase=40;PhaseAt=Time+.36f;return;
    }
    if(TestPhase==40){
        Shot(TEXT("Unheld"));TestPhase=41;return;
    }
    if(TestPhase==41){
        const auto Pt=Dice[1]->GetComponentLocation();
        FVector2D Screen;
        if(!PC->ProjectWorldLocationToScreen(Pt,Screen) || Pick(PC,Screen,true)!=1){
            Fail(TEXT("hover missed die"));return;
        }
        Hover=1;
        Toggle(0);Toggle(3);
        SyncKeepGlows();
        if(KeepGlows[1]->bHiddenInGame || Keeps.Contains(1)){Fail(TEXT("hover changed selection"));return;}
        TestPhase=42;PhaseAt=Time+.35f;return;
    }
    if(TestPhase==42){
        if(KeepGlows[0]->bHiddenInGame || KeepGlows[3]->bHiddenInGame){Fail(TEXT("unlit keep"));return;}
        Hover=1;
        Shot(TEXT("Hold"));TestPhase=43;return;
    }
    if(TestPhase==43){
        OpenDie(0);TestPhase=45;PhaseAt=Time+.25f;return;
    }
    if(TestPhase==45){
        if(Floor.View.Slot!=0 || !Keeps.Contains(0) || !Keeps.Contains(3)){Fail(TEXT("keep inspection"));return;}
        for(int I=0;I<RackSize;I++) if(!Dice[I]->bHiddenInGame || !KeepGlows[I]->bHiddenInGame){
            Fail(TEXT("rack showing behind inspection"));return;
        }
        FloorAction(A::PutBack);
        Toggle(3);TestPhase=46;PhaseAt=Time+.25f;return;
    }
    if(TestPhase==46){
        for(int32 I=0;I<TableCount();++I) if(Dice[I]->bHiddenInGame){Fail(TEXT("rack missing after inspection"));return;}
        for(int32 I=TableCount();I<RackSize;++I) if(!Dice[I]->bHiddenInGame){Fail(TEXT("spare die on the table"));return;}
        if(KeepGlows[0]->bHiddenInGame || (!KeepGlows[3]->bHiddenInGame && GlowHover!=3)){Fail(TEXT("keep restore"));return;}
        Toggle(0);
        UE_LOG(LogTemp,Display,TEXT("DISPLAY: keep glow passed"));
        TestPhase=0;
    }
    if(TestPhase==3){
        FloorAction(A::Cast);
        TestPhase=0;return;
    }
    if(Duel.Rolls==1 && Floor.CanReroll() && !TestPhase && (Floor.bLesson || Floor.NetDamage()<R.EnemyHP)){
        // Any hand size: hold repeats and high pips, throw the rest again.
        const int32 All=Floor.Hand.All();
        int32 Mask=0;
        for(int32 I=0;I<Values.Num();++I) for(int32 J=0;J<Values.Num();++J)
            if(Values[I]>=5 || (I!=J && Values[I]==Values[J])) Mask|=1<<I;
        if(Floor.bLesson && (!Mask || Mask==All)) Mask=3;
        if(Mask!=All){
            for(int32 I=0;I<Values.Num();I++) if(Mask&(1<<I)){
                FVector2D Pt;
                PC->ProjectWorldLocationToScreen(Dice[I]->GetComponentLocation(),Pt);
                if(Pick(PC,Pt)!=I){Fail(TEXT("3D selection"));return;}
                Toggle(I);
            }
            TestPhase=1;
            if(R.Fights==1) Shot(TEXT("First"));
            return;
        }
    }
    if(TestPhase==1){
        FloorAction(A::Toss);
        if(!bHold){Fail(TEXT("reroll rejected"));return;}
        TestPhase=2;return;
    }
    const bool Edited=!Floor.Chain.Steps.IsEmpty();
    TestPhase=3;
    if(R.Fights==1 && Duel.Round==1) Shot(TEXT("OpeningGuard"));
    else if(R.Enemy==4 || Edited || R.Fights==2) Shot(Edited?TEXT("Mod"):R.Enemy==4?TEXT("Final"):TEXT("Guard"));
}
