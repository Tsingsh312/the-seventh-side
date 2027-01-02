#include "AfterHoursMode.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "FloorGear.h"
#include "DiceGeometry.h"
#include "ProceduralMeshComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace DiceTable;

// Walk every dice table with the same presses a mouse makes: find the drawn
// target, aim the pointer at it and resolve one press.
void AAfterHoursMode::DeskCheck(APlayerController* PC)
{
    using A=EFloorAction;
    using E=FFloorRoute::EAction;
    using Room=FFloorRoute::ERoom;
    auto& R=Floor.Route;
    auto& V=Floor.View;
    auto Fail=[](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("DESK: check failed: %s"),What);
        FPlatformMisc::RequestExit(false);
    };
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Desk"))+Name+TEXT(".png")),true,false);
    };
    auto Next=[&](float Wait){++TestPhase;PhaseAt=Time+Wait;};
    auto Seek=[&](A Action,int32 Arg,FVector2D Off=FVector2D::ZeroVector){
        for(const auto& Hit:Floor.Hits) if(Hit.Action==Action && Hit.Arg==Arg){Pointer=Hit.Center+Off*Hit.HalfSize;return true;}
        return false;
    };
    auto Press=[&](A Action,int32 Arg=0,FVector2D Off=FVector2D::ZeroVector){
        if(!Seek(Action,Arg,Off)) return false;
        DeskPress();
        return true;
    };
    auto PickHeap=[&](int32 Index){
        FVector2D Pt;
        PC->ProjectWorldLocationToScreen(Heap[Index]->GetComponentLocation(),Pt);
        Pointer=Pt;
        const int32 Seen=HeapUnderPointer();
        if(Seen<0) return false;
        DeskPress();
        // A die resting on another may cover its center. The visible one wins.
        return Floor.PickedBag()==Seen && V.Drag==0;
    };
    auto Open=[&](Room Type){
        V=FDieDisplay{};
        Floor.Desk=FDeskPick{};
        Floor.Page=0;
        Floor.Hits.Reset();
        R.Rehearse(Type);
        Pointer=FVector2D(4,4);
    };
    if(Time>155){Fail(TEXT("timeout"));return;}
    auto& D=DeskTest;
    using K=FFloorPlay::FRoomAct::EKind;
    const auto& Act=Floor.Act;
    if(RoomView.bInside && !R.IsMap()){
        const FVector Eye=Cam->GetActorLocation();
        const FQuat Pose=Cam->GetActorQuat();
        if(D.bTracking){
            D.Move=FMath::Max(D.Move,FVector::Dist(D.Eye,Eye));
            D.Degrees=FMath::Max(D.Degrees,FMath::RadiansToDegrees(D.Rotation.AngularDistance(Pose)));
            if(D.Move>24 || D.Degrees>14 || FMath::Abs(Cam->GetActorRotation().Roll)>.02){
                UE_LOG(LogTemp,Error,TEXT("DESK: max step %.3f cm %.3f deg"),D.Move,D.Degrees);
                Fail(TEXT("camera cut or roll"));return;
            }
        }
        D.Eye=Eye;
        D.Rotation=Pose;
        D.bTracking=true;
        if(!D.bTurn && RoomView.Stop==1 && RoomView.Remaining<.62f && RoomView.Remaining>.35f){
            if(RoomView.Remaining>.50f && bHeapShown){Fail(TEXT("early pour"));return;}
            Shot(TEXT("Turn"));D.bTurn=true;
        }
    }else D.bTracking=false;
    if(Act.On()){
        if(Act.Kind==K::Veil && !D.bVeil && Act.Age>.705f){
            if(!Curtain || Curtain->bHiddenInGame){Fail(TEXT("missing cloth"));return;}
            Shot(TEXT("Veil"));D.bVeil=true;
        }
        if(Act.Kind==K::Cut && !D.bCut && Act.Age>.54f){
            if(!CarvingTools.Num() || CarvingTools[0]->bHiddenInGame){Fail(TEXT("missing blade"));return;}
            Shot(TEXT("Knife"));D.bCut=true;
        }
        if(Act.Kind==K::Copy && !D.bMirror && Act.Age>.74f){
            if(!Twin || Twin->bHiddenInGame || !TwinFrame || TwinFrame->bHiddenInGame){Fail(TEXT("missing reflection"));return;}
            Shot(TEXT("Mirror"));D.bMirror=true;
        }
        if(Act.Kind==K::Copy && !D.bTwin && Act.Age>1.44f){
            if(Twin->bHiddenInGame || DisplayDice[0]->bHiddenInGame){Fail(TEXT("two dice expected"));return;}
            Shot(TEXT("Twin"));D.bTwin=true;
        }
        if((Act.Age>=Act.Commit())!=Act.bDone || D.Commits!=D.Expected-int32(!Act.bDone)){
            Fail(TEXT("wrong commit frame"));return;
        }
        FloorAction(A::Pause);
        FloorAction(A::Bag);
        FloorAction(A::Choose,Act.Option);
        if(CanSaveRun() || Floor.bPaused || Floor.bBag || R.IsMap() || R.PendingGear>=0){
            Fail(TEXT("act leaked input, save or next page"));return;
        }
        return;
    }
    if(D.Commits!=D.Expected){Fail(TEXT("missing or duplicate commit"));return;}
    if(Time<PhaseAt) return;
    auto Jump=[&](int32 Phase,float Wait=.22f){TestPhase=Phase;PhaseAt=Time+Wait;};
    auto Expect=[&](K What,int32 Phase){
        if(Act.Kind!=What || Act.bDone){Fail(TEXT("act not started"));return;}
        ++D.Expected;
        Jump(Phase);
    };
    auto Choice=[&](E Command){return Press(A::Choose,R.FindOption(Command));};
    auto PickFresh=[&](){
        const int32 Index=R.Bag.IndexOfByPredicate([](const FFloorDie& Die){
            return !Die.bCursedLocked && !Die.bArtisanModified && Die.Faces==TEXT("123456");
        });
        if(Index<0) return false;
        FloorAction(A::DeskPick,Index);
        return Floor.CanConfirm();
    };
    auto Sorted=[](const FString& Print){
        FString Out=Print;
        for(int32 J=1;J<Out.Len();++J)
            for(int32 I=J;I>0 && Out[I]<Out[I-1];--I) Swap(Out[I],Out[I-1]);
        return Out;
    };
    if(RoomView.bInside && RoomView.Labels<.8f && TestPhase!=97) return;
    V.Drag=INDEX_NONE;
    switch(TestPhase){
    case 0:
        if(Time<1.2f) return;
        if(Floor.bSelecting) StartRun(false);
        if(!R.bCombat){Fail(TEXT("no opening fight"));return;}
        Arrange();
        StowRack();
        bCollectNpc=false;
        for(int32 Kind:{27,28,3,17,34,46,64,82,101,100,30,16,43,12,4,5,6,7,8,9,10}) R.Bag.Add(FFloorDie(Kind));
        R.Bag[1].bCursedLocked=true;
        R.Bag[2].Faces=TEXT("123466");
        R.Bag[2].bArtisanModified=true;
        R.Gold=400;
        // -DeskPart=1 stops before the mirror room and 2 starts there, so two
        // processes can share the walk.
        FParse::Value(FCommandLine::Get(),TEXT("DeskPart="),D.Part);
        if(D.Part==2){
            D.One=2;
            Open(Room::Copier);Jump(27,.5f);break;
        }
        Open(Room::Recycle);
        Next(.55f);
        break;
    case 1: Shot(TEXT("Pour")); Next(.3f); break;
    case 2:
        if(!bHeapStill) return;
        if(HeapOut!=R.Bag.Num()){Fail(TEXT("dice missing from pile"));return;}
        Shot(TEXT("Pile")); Next(.3f); break;
    case 3:{
        const int32 Before=R.Bag.Num();
        if(!PickHeap(1) && !PickHeap(0)){Fail(TEXT("pile pick"));return;}
        const FQuat Pose=V.Rotation[0];
        RotateDisplay(0,{60,-35});
        if(V.Rotation[0].Equals(Pose) || R.Bag.Num()!=Before){Fail(TEXT("inspect while picking"));return;}
        Floor.Desk.Pick=1;
        if(Floor.CanConfirm()){Fail(TEXT("cursed die can be thrown away"));return;}
        FloorAction(A::DeskConfirm);
        if(R.Bag.Num()!=Before){Fail(TEXT("cursed die left the bag"));return;}
        if(!PickHeap(11)){Fail(TEXT("second pick"));return;}
        FloorAction(A::DeskPick,11);
        Next(.7f); break;
    }
    case 4: Shot(TEXT("PilePick")); Next(.3f); break;
    case 5: FloorAction(A::Bag); if(!Floor.bBag || Floor.Screen()!=EDesk::Bag){Fail(TEXT("bag"));return;} Next(.4f); break;
    case 6:
        if(bHeapShown || Floor.PageCount()!=2 || Floor.StageCount()!=25 || !Press(A::DeskPick,23) || Floor.BagLook!=23){
            Fail(TEXT("bag grid"));return;
        }
        Next(.4f); break;
    case 7: Shot(TEXT("Bag")); Jump(88,.3f); break;
    case 88:
        if(!Press(A::Page,1) || Floor.StageCount()!=2){Fail(TEXT("bag overflow"));return;}
        Jump(8);break;
    case 8:
        FloorAction(A::Bag);
        if(Floor.PickedBag()<0){Fail(TEXT("bag lost the pick"));return;}
        Next(.3f); break;
    case 9:
        D.Count=R.Bag.Num();
        D.Kind=R.Bag[Floor.PickedBag()].Kind;
        for(const auto& Die:R.Bag) D.Had+=Die.Kind==D.Kind;
        if(!bHeapStill || !Press(A::DeskConfirm) || R.Bag.Num()!=D.Count){Fail(TEXT("early toss"));return;}
        Expect(K::Toss,90);break;
    case 90:{
        int32 Has=0;
        for(const auto& Die:R.Bag) Has+=Die.Kind==D.Kind;
        if(R.Bag.Num()!=D.Count-1 || Has!=D.Had-1 || !R.IsMap()){Fail(TEXT("wrong die removed"));return;}
        Open(Room::Shop);Jump(10,.55f);break;
    }
    case 10:{
        const auto Drawn=Floor.Hits;
        if(bHeapShown || StockDice.Num()!=3 || !Press(A::DeskPick,1,{-.93,-.93}) ||
           Floor.Desk.Pick!=1 || V.Drag!=1){Fail(TEXT("column corner"));return;}
        RotateDisplay(1,{52,21});
        V.Drag=INDEX_NONE;
        Floor.Hits=Drawn;
        if(!Press(A::DeskPick,0,{.93,.93}) || Floor.Desk.Pick!=0){Fail(TEXT("column foot"));return;}
        Next(.5f);break;
    }
    case 11: Shot(TEXT("Shop")); Next(.3f);break;
    case 12:{
        const int32 Kind=R.ShownDie(0).Kind,Gold=R.Gold,Price=R.OptionPrice(0);
        if(!Press(A::DeskConfirm) || R.Bag.Last().Kind!=Kind || R.Gold!=Gold-Price || Floor.Desk.Pick>=0){
            Fail(TEXT("purchase"));return;
        }
        Jump(91,.34f);break;
    }
    case 91:
        if(!StockDice[0]->bHiddenInGame || StockOption(1)!=0 || !Press(A::DeskPick,StockOption(3))){
            Fail(TEXT("sold slot or gear pick"));return;
        }
        D.Kind=R.ShopGear;
        D.Gold=R.Gold-R.OptionPrice(StockOption(3));
        Jump(92);break;
    case 92:
        if(!Press(A::DeskConfirm) || R.Gold!=D.Gold || !R.Gear.Contains(D.Kind)){Fail(TEXT("buy gear"));return;}
        Jump(93);break;
    case 93:
        D.Gold=R.Gold-R.RefreshPrice();
        if(!Choice(E::RerollShop) || R.bShopRolled){Fail(TEXT("early refresh"));return;}
        Expect(K::Veil,94);break;
    case 94:
        if(!R.bShopRolled || R.ShopSold || R.Gold!=D.Gold || R.FindOption(E::RerollShop)>=0 ||
           StockDice[0]->bHiddenInGame || !Choice(E::PayRemove)){Fail(TEXT("refresh or turn"));return;}
        Jump(13);break;
    case 13:
        if(!bHeapShown || !bHeapStill) return;
        D.Gold=R.Gold-R.RemovalPrice();
        D.Paid=R.PaidRemovals+1;
        D.Count=R.Bag.Num();
        if(!PickHeap(HeapOut-1)){Fail(TEXT("shop pile"));return;}
        FloorAction(A::DeskPick,HeapOut-1);
        Jump(95,.35f);break;
    case 95:
        if(!Press(A::DeskConfirm) || D.Count!=R.Bag.Num()){Fail(TEXT("shop toss"));return;}
        Expect(K::Toss,96);break;
    case 96:
        if(RoomView.Stop!=0 || R.Bag.Num()!=D.Count-1 || R.Gold!=D.Gold || R.PaidRemovals!=D.Paid){
            Fail(TEXT("removal price or return"));return;
        }
        D.bTracking=false;
        R.HP=57;
        Open(Room::Rest);Jump(98,.6f);break;
    case 98:
        if(Floor.Screen()!=EDesk::Lounge || !Choice(E::Upgrade)){Fail(TEXT("lounge desk"));return;}
        Jump(97,.08f);break;
    case 97:
        if(RoomView.Remaining>.77f) return;
        if(RoomView.Remaining<.20f){Fail(TEXT("missed mid-turn"));return;}
        FloorAction(A::Choose,R.FindOption(E::Back));
        if(Floor.Screen()!=EDesk::Lounge){Fail(TEXT("lounge back"));return;}
        Jump(99);break;
    case 99:
        D.HP=R.HP;
        if(!Choice(E::Rest) || R.HP!=D.HP){Fail(TEXT("early rest"));return;}
        Expect(K::Rest,100);break;
    case 100:
        if(R.HP!=D.HP+14 || !R.IsMap()){Fail(TEXT("rest result"));return;}
        D.bTracking=false;
        Open(Room::Rest);Jump(101,.6f);break;
    case 101:
        if(!Choice(E::Upgrade)){Fail(TEXT("polish entry"));return;}
        Jump(102);break;
    case 102:
        if(!bHeapShown || !bHeapStill) return;
        if(!PickFresh()){Fail(TEXT("polish pick"));return;}
        Jump(103,.35f);break;
    case 103:
        if(!Press(A::DeskConfirm) || Floor.Screen()!=EDesk::Carve){Fail(TEXT("polish bench"));return;}
        D.One=R.Subject();
        Jump(104,.6f);break;
    case 104:
        if(Floor.Desk.Face<0){Fail(TEXT("no initial magnet"));return;}
        RotateDisplay(0,{87,15});
        MagnetFace(0,INDEX_NONE,true);
        StepFace(0,1,0);
        Jump(105,.65f);break;
    case 105:{
        const int32 Side=Floor.Desk.Physical[0];
        const FVector Sight=(Cam->GetActorLocation()-DisplayDice[0]->GetComponentLocation()).GetSafeNormal();
        if(Side<0 || V.Rotation[0].RotateVector(Faces[Side]).Dot(Sight)<.995){
            Fail(TEXT("face did not settle"));return;
        }
        const int32 Old=R.Bag[D.One].Faces[Side]-'0';
        if(!Press(A::DeskWant,Old==6?5:Old+1)){Fail(TEXT("polish pip"));return;}
        D.First=Sorted(Floor.Stage(0).Die.Faces);
        Jump(106);break;
    }
    case 106:
        if(!Press(A::DeskConfirm)){Fail(TEXT("polish"));return;}
        Expect(K::Cut,107);break;
    case 107:
        if(!R.IsMap() || R.Bag[D.One].Faces!=D.First || !R.Bag[D.One].bArtisanModified){Fail(TEXT("polish result"));return;}
        Open(Room::Workshop);Jump(14,.45f);break;
    case 14:
        if(!bHeapShown || !bHeapStill) return;
        if(!PickFresh()){Fail(TEXT("workshop pick"));return;}
        FloorAction(A::DeskConfirm);
        if(Floor.Screen()!=EDesk::Carve){Fail(TEXT("carving bench"));return;}
        Next(.4f);break;
    case 15:
        if(Floor.CanConfirm() || Floor.Desk.Face<0){Fail(TEXT("carve magnet"));return;}
        FloorAction(A::DeskFace,2);
        Next(.5f);break;
    case 16:
        if(!Press(A::DeskWant,4) || !Floor.CanConfirm() || Floor.Stage(0).Die.Faces!=TEXT("124456")){Fail(TEXT("carve preview"));return;}
        Next(.7f);break;
    case 17: Shot(TEXT("Carve"));Next(.3f);break;
    case 18:
        if(!Choice(E::Trade)){Fail(TEXT("trade entry"));return;}
        Next(.4f);break;
    case 19:{
        if(!bHeapShown || !Heap[R.Subject()]->bHiddenInGame){Fail(TEXT("die in hand still on table"));return;}
        const int32 Index=R.Bag.IndexOfByPredicate([](const FFloorDie& Die){return Die.Kind==3 && !Die.bArtisanModified;});
        FloorAction(A::DeskPick,Index);
        FloorAction(A::DeskConfirm);
        if(Floor.Screen()!=EDesk::Swap){Fail(TEXT("swap bench"));return;}
        Next(.4f);break;
    }
    case 20:
        FloorAction(A::DeskFace,4);
        Next(.2f);break;
    case 21:
        FloorAction(A::DeskWant,0);
        if(!Floor.CanConfirm()){Fail(TEXT("swap pair"));return;}
        Next(.7f);break;
    case 22: Shot(TEXT("Swap"));Next(.3f);break;
    case 23:
        D.First=Sorted(Floor.Stage(0).Die.Faces);
        D.Second=Sorted(Floor.Stage(1).Die.Faces);
        D.One=R.Subject();D.Two=R.Partner();
        if(!Press(A::DeskConfirm) || Act.Count!=2){Fail(TEXT("swap act"));return;}
        Expect(K::Cut,108);break;
    case 108:
        if(R.Bag[D.One].Faces!=D.First || R.Bag[D.Two].Faces!=D.Second || !R.IsMap()){Fail(TEXT("swap preview"));return;}
        R.Bag.Add(FFloorDie(3));
        R.Bag.Last().Faces=TEXT("112367");
        Open(Room::Artisan);Jump(24,.4f);break;
    case 24:{
        if(!bHeapShown || !bHeapStill) return;
        const int32 Index=R.Bag.IndexOfByPredicate([](const FFloorDie& Die){return Die.bArtisanModified;});
        FloorAction(A::DeskPick,Index);
        if(Floor.CanConfirm()){Fail(TEXT("second carving allowed"));return;}
        Next(.4f);break;
    }
    case 25: Shot(TEXT("Used"));Next(.3f);break;
    case 26:
        // Cancel stands in for the way out, and a double click does not leave.
        FloorAction(A::DeskPick,R.Bag.Num()-1);
        Jump(120,.3f);break;
    case 120:
        Shot(TEXT("Cancel"));
        Jump(121,.3f);break;
    case 121:{
        if(!Seek(A::DeskPick,INDEX_NONE) || R.FindOption(E::Skip)<0){Fail(TEXT("cancel missing"));return;}
        for(const auto& Item:Floor.Hits) if(Item.Action==A::Choose && Item.Arg==R.FindOption(E::Skip)){
            Fail(TEXT("leave offered with a die in hand"));return;
        }
        DeskPress();
        if(Floor.Desk.Pick>=0 || Floor.Screen()!=EDesk::Pile){Fail(TEXT("cancel"));return;}
        Jump(122,.08f);break;
    }
    case 122:
        if(!Seek(A::Choose,R.FindOption(E::Skip))){Fail(TEXT("leave missing"));return;}
        DeskPress();
        if(R.IsMap() || Floor.Screen()!=EDesk::Pile){Fail(TEXT("double click left the room"));return;}
        Pointer=FVector2D(4,4);
        Jump(123,.5f);break;
    case 123:
        FloorAction(A::DeskPick,R.Bag.Num()-1);
        FloorAction(A::DeskConfirm);
        if(Floor.Screen()!=EDesk::Carve){Fail(TEXT("artisan entry"));return;}
        D.One=R.Subject();
        Jump(109,.55f);break;
    case 109:
        FloorAction(A::DeskFace,1);
        Jump(110,.6f);break;
    case 110:
        if(Floor.Desk.Face!=0 || Floor.Desk.Physical[0]!=1 || !Press(A::DeskWant,6) ||
           Floor.Stage(0).Die.Faces!=TEXT("162367") || R.Bag[D.One].Faces!=TEXT("112367")){
            Fail(TEXT("physical face alias"));return;
        }
        Jump(111);break;
    case 111:
        if(!Press(A::DeskConfirm)){Fail(TEXT("artisan confirm"));return;}
        Expect(K::Cut,112);break;
    case 112:
        if(!R.IsMap() || R.Bag[D.One].Faces!=TEXT("123667") || !R.Bag[D.One].bArtisanModified){
            Fail(TEXT("artisan sorted result"));return;
        }
        if(D.Part==1){Jump(47);break;}
        Open(Room::Copier);Jump(27,.5f);break;
    case 27:
        if(!bHeapShown || !bHeapStill) return;
        D.Count=R.Bag.Num();
        FloorAction(A::DeskPick,D.One);
        Jump(126,.6f);break;
    case 126:
        if(!Press(A::DeskConfirm) || R.Bag.Num()!=D.Count){Fail(TEXT("early copy"));return;}
        Expect(K::Copy,127);break;
    case 127:{
        if(!Twin->bHiddenInGame || !TwinFrame->bHiddenInGame){Fail(TEXT("mirror left behind"));return;}
        if(!R.IsMap() || R.Bag.Num()!=D.Count+1 || R.Bag.Last().Faces!=R.Bag[D.One].Faces || !R.Bag.Last().bArtisanModified){
            Fail(TEXT("copied die"));return;
        }
        // The bridge starts a second, independent cut before returning to the map.
        for(int32 Kind:{5,6}){
            R.Bag.Add(FFloorDie(Kind));
            R.Bag.Last().Faces=TEXT("123456");
        }
        for(int32 Try=0;Try<32;++Try){
            R.HP=80;
            Open(Room::Diving);
            FloorAction(A::Choose,R.FindOption(E::Dive));
            if(Floor.Screen()==EDesk::Pile) break;
        }
        if(Floor.Screen()!=EDesk::Pile){Fail(TEXT("bridge setup"));return;}
        D.Two=INDEX_NONE;
        Jump(113,.5f);break;
    }
    case 113:
        if(!bHeapShown || !bHeapStill) return;
        FloorAction(A::DeskPick,R.Bag.Num()-(D.Two<0?2:1));
        FloorAction(A::DeskConfirm);
        if(Floor.Screen()!=EDesk::Carve || R.Subject()==D.Two){Fail(TEXT("bridge subject"));return;}
        D.One=R.Subject();
        Jump(114,.48f);break;
    case 114:
        FloorAction(A::DeskFace,2);
        Jump(115,.5f);break;
    case 115:
        if(!Press(A::DeskWant,4)){Fail(TEXT("bridge pip"));return;}
        Jump(116);break;
    case 116:
        if(!Press(A::DeskConfirm)){Fail(TEXT("bridge confirm"));return;}
        Expect(K::Cut,117);break;
    case 117:{
        if(!R.Bag[D.One].bArtisanModified || R.Bag[D.One].Faces!=TEXT("124456")){
            Fail(TEXT("bridge cut result"));return;
        }
        if(D.Two<0){
            if(Floor.Screen()!=EDesk::Pile){Fail(TEXT("bridge second offer"));return;}
            D.Two=D.One;
            Jump(113,.36f);break;
        }
        if(!R.IsMap()){Fail(TEXT("bridge exit"));return;}
        Open(Room::Lane);Jump(28,.4f);break;
    }
    case 28:
        if(!Press(A::DeskPick,0)){Fail(TEXT("rival die"));return;}
        Next(.4f); break;
    case 29: Shot(TEXT("Lane")); Next(.3f); break;
    case 30:
        if(!Press(A::DeskConfirm) || TrialThrow.Mask!=31 || CanSaveRun()){Fail(TEXT("start trial"));return;}
        Jump(124,.55f); break;
    case 124:
        Shot(TEXT("TrialRoll"));
        Jump(31,.1f); break;
    case 31:
        if(TrialThrow.Mask || Time<TrialThrow.Scored+1.9f) return;
        if(Floor.Screen()!=EDesk::Trial){Fail(TEXT("trial result skipped"));return;}
        if(R.FindOption(E::Retry)>=0){
            // Click the die on the felt: keep, let go, keep again.
            for(int32 I=0;I<3;++I){
                FVector2D Pt;
                PC->ProjectWorldLocationToScreen(Heap[1]->GetComponentLocation(),Pt);
                Pointer=Pt;
                if(PointedDie(5)!=1){Fail(TEXT("trial die not under the pointer"));return;}
                DeskPress();
                if(R.TrialHeld(1)!=(I!=1)){Fail(TEXT("hold trial die"));return;}
            }
            Pointer=FVector2D(4,4);
            D.Eye=Heap[1]->GetComponentLocation();
        }
        Next(.4f); break;
    case 32: Shot(TEXT("Trial")); Next(.3f); break;
    case 33:
        D.Had=R.TrialValues()[1];
        D.Count=R.Bag.Num();
        if(R.FindOption(E::Retry)>=0 && (!Press(A::DeskConfirm) || (TrialThrow.Mask&2))){Fail(TEXT("trial reroll"));return;}
        Next(.4f); break;
    case 34:
        if(TrialThrow.Mask || Time<TrialThrow.Scored+1.9f) return;
        if(R.TrialHeld(1) && !Heap[1]->GetComponentLocation().Equals(D.Eye,.001)){Fail(TEXT("kept die moved"));return;}
        for(int32 I=0;I<5;++I){
            // What lies on the felt is what scores.
            double Flat=0;
            const int32 Side=Up(Heap[I]->GetComponentQuat(),Flat)-1;
            if(Heap[I]->bHiddenInGame || Flat<.99 || R.TrialDie(I).Faces[Side]-'0'!=R.TrialValues()[I]){Fail(TEXT("trial die shows another value"));return;}
        }
        if(Floor.Screen()!=EDesk::Trial || R.TrialValues()[1]!=D.Had || R.FindOption(E::Retry)>=0){Fail(TEXT("trial landing"));return;}
        Shot(TEXT("TrialEnd")); Jump(128,.3f); break;
    case 128:
        TrialThrow.Laid.Reset(); // What a resumed run finds: a score and no dice.
        Jump(129,.2f); break;
    case 129:
        for(int32 I=0;I<5;++I){
            double Flat=0;
            const int32 Side=Up(Heap[I]->GetComponentQuat(),Flat)-1;
            if(Heap[I]->bHiddenInGame || Flat<.99 || R.TrialDie(I).Faces[Side]-'0'!=R.TrialValues()[I]){Fail(TEXT("resumed trial dice"));return;}
        }
        Jump(125,.1f); break;
    case 125:
        if(R.FindOption(E::Take)>=0 && (!Press(A::DeskConfirm) || R.Bag.Num()!=D.Count+1)){Fail(TEXT("trial prize"));return;}
        Jump(35,.2f); break;
    case 35: Open(Room::Locker); Next(.5f); break;
    case 36: Shot(TEXT("Locker")); Next(.3f); break;
    case 37:
        R.Gear.Reset();
        for(int32 Id=0;Id<FFloorGear::Count;++Id) R.Gear.Add(Id);
        FloorAction(A::Gear);
        if(!Floor.bGear || Floor.GearPages()!=(FFloorGear::Count+5)/6){Fail(TEXT("gear pages"));return;}
        Next(.4f); break;
    case 38:
        Shot(*FString::Printf(TEXT("Gear%d"),Floor.GearPage)); Jump(Floor.GearPage+1<Floor.GearPages()?39:47,.3f); break;
    case 39:
        FloorAction(A::GearPage,1); Jump(38,.3f); break;
    case 47:
        UE_LOG(LogTemp,Display,TEXT("DESK: max step %.3f cm %.3f deg; commits=%d"),D.Move,D.Degrees,D.Commits);
        if((D.Part!=2 && (!D.bTurn || !D.bVeil)) || !D.bCut || (D.Part!=1 && (!D.bMirror || !D.bTwin)) || D.Commits!=(D.Part==1?7:D.Part==2?3:10)){Fail(TEXT("incomplete room coverage"));return;}
        UE_LOG(LogTemp,Display,TEXT("DESK: check passed bag=%d"),R.Bag.Num());
        FPlatformMisc::RequestExit(false);
        Next(9.f);
        break;
    default: break;
    }
}
