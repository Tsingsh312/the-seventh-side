#include "AfterHoursMode.h"
#include "StoryText.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace DiceTable;

// -FloorCheck -TalkCheck [-StoryEnglish]: four steps at the lost and found,
// then the choice page of every other talk. No save file and no combat.
void AAfterHoursMode::TalkCheck(APlayerController* PC)
{
    using Room=FFloorRoute::ERoom;
    if(!bFloorCheck || Time<PhaseAt || Time<1.2f || FScreenshotRequest::IsScreenshotRequested()) return;
    static const bool Soak=FParse::Param(FCommandLine::Get(),TEXT("TalkSoak"));
    if(Soak){TalkSoak();return;}
    struct FShot { const TCHAR* Name; Room Type; };
    static const FShot Shots[]={
        {TEXT("Lost1"),Room::Lost},{TEXT("Lost2"),Room::Lost},{TEXT("Lost3"),Room::Lost},{TEXT("Lost4"),Room::Lost},
        {TEXT("Watchman"),Room::Fight},{TEXT("Aid"),Room::Aid},{TEXT("Locker"),Room::Locker},
        {TEXT("Workshop"),Room::Workshop},{TEXT("Artisan"),Room::Artisan},{TEXT("Copier"),Room::Copier},
        {TEXT("Rest"),Room::Rest},{TEXT("Clock"),Room::Clock},{TEXT("Diving"),Room::Diving},
        {TEXT("Lane"),Room::Lane},{TEXT("Recycle"),Room::Recycle},{TEXT("Shop"),Room::Shop},
        // A button under the pointer.
        {TEXT("Hover"),Room::Lost},
        // The same lost and found once its talk is answered with the first button.
        {TEXT("Room"),Room::Lost}};
    constexpr int32 Count=UE_ARRAY_COUNT(Shots);
    if(TestPhase==2*Count){
        // The two ways out of a talk, through the real buttons.
        auto& Run=Floor.Route;
        CloseTalk();
        Run.Talked=0;
        Run.Rehearse(Room::Lost);
        UE_LOG(LogTemp,Display,TEXT("TALK: table hold=%d rolling=%d drawing=%d drag=%d"),int(bHold),int(bRolling),int(bDrawing),int(bDragPending));
        const bool Open=TalkOn();
        FloorAction(EFloorAction::TalkAsk);
        const bool Asked=Floor.bTalkAsked && TalkOn();
        FloorAction(EFloorAction::TalkLeave);
        UE_LOG(LogTemp,Display,TEXT("TALK: buttons open=%d asked=%d closed=%d"),int(Open),int(Asked),int(!Run.Talking));
        ++TestPhase;
        PhaseAt=Time+3.f;
        return;
    }
    if(TestPhase>2*Count){
        UE_LOG(LogTemp,Display,TEXT("TALK: left for the map=%d"),int(Floor.Route.IsMap()));
        UE_LOG(LogTemp,Display,TEXT("TALK: shots complete"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int32 Step=TestPhase/2;
    const auto& Shot=Shots[Step];
    auto& F=Floor;
    auto& R=F.Route;
    int32 W,H;
    PC->GetViewportSize(W,H);
    if(TestPhase%2){
        if(FCString::Strcmp(Shot.Name,TEXT("Hover"))==0 && F.Hits.Num()) Pointer=F.Hits[0].Center;
        const bool English=FParse::Param(FCommandLine::Get(),TEXT("StoryEnglish"));
        UE_LOG(LogTemp,Display,TEXT("TALK: shot %s talking=%d lines=%d"),Shot.Name,R.Talking,R.TalkLines().Num());
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Talk_%s_%s_%dx%d.png"),English?TEXT("en"):TEXT("zh"),Shot.Name,W,H),true,false);
        ++TestPhase;
        PhaseAt=Time+.2f;
        return;
    }
    Pointer=FVector2D::ZeroVector;
    F.bSelecting=false;
    F.bLesson=false;
    if(Step==1){
        F.TalkShown=99;
    }else if(Step==2){
        F.bTalkAsked=true;
    }else{
        CloseTalk();
        StowRack();
        R.Start(74,0);
        if(Step==3) R.Talked=1<<int32(Room::Lost);
        R.Choose(0);
        R.EnemyHP=0;
        R.FinishCombat();
        R.PendingGear=INDEX_NONE;
        if(Shot.Type!=Room::Fight){
            R.Gold=120;
            R.HP=60;
            R.Rehearse(Shot.Type);
        }
        F.TalkShown=Step==0?1:99;
        SyncScene();
        PoseCamera();
        if(Step==Count-1) FloorAction(EFloorAction::TalkDo);
    }
    ++TestPhase;
    PhaseAt=Time+1.6f;
}

// Thirty visits, each pressing the drawn buttons as a mouse would. Every
// other press lands while the table still counts its dice as moving.
void AAfterHoursMode::TalkSoak()
{
    using Room=FFloorRoute::ERoom;
    using A=EFloorAction;
    static const Room Doors[]={Room::Lost,Room::Aid,Room::Locker,Room::Workshop,Room::Artisan,Room::Copier,
        Room::Rest,Room::Clock,Room::Diving,Room::Lane,Room::Recycle,Room::Shop};
    static int32 Cycle=0, Stage=0, Failed=0;
    static float Since=0;
    constexpr int32 Cycles=30;
    auto& F=Floor;
    auto& R=F.Route;
    if(Cycle==Cycles){
        UE_LOG(LogTemp,Display,TEXT("TALK: soak %d of %d failed"),Failed,Cycles);
        FPlatformMisc::RequestExit(false);
        return;
    }
    // A press on the drawn button, with the dice reading as busy every other time.
    auto Press=[&](A Action){
        for(const auto& Hit:F.Hits) if(Hit.Action==Action){
            Pointer=Hit.Center;
            const bool Busy=(Cycle%2)!=0;
            const bool Was[]={bHold,bRolling,bDrawing,bDragPending};
            if(Busy) bHold=bRolling=bDrawing=bDragPending=true;
            TalkInput(GetWorld()->GetFirstPlayerController(),true,false);
            bHold=Was[0];bRolling=Was[1];bDrawing=Was[2];bDragPending=Was[3];
            return true;
        }
        return false;
    };
    auto Next=[&](bool Pass){
        if(!Pass){++Failed;UE_LOG(LogTemp,Error,TEXT("TALK: soak visit %d stuck at stage %d"),Cycle,Stage);}
        ++Cycle;
        Stage=0;
    };
    if(Stage==0){
        // A fresh run each time, so leaving for the map costs the next visit nothing.
        CloseTalk();
        StowRack();
        R.Start(74,0);
        R.Choose(0);
        R.EnemyHP=0;
        R.FinishCombat();
        R.PendingGear=INDEX_NONE;
        F.bSelecting=false;
        F.bLesson=false;
        CloseTalk();
        F.TalkDrop=-1;
        R.Talked=0;
        R.Gold=120;
        R.HP=60;
        R.Rehearse(Doors[Cycle%UE_ARRAY_COUNT(Doors)]);
        SyncScene();
        Since=Time;
        Stage=1;
        return;
    }
    if(Time-Since>6.f){Next(false);return;}
    if(Stage==1){
        if(F.TalkShown<R.TalkLines().Num()) TalkInput(GetWorld()->GetFirstPlayerController(),true,false);
        else if(Press(A::TalkAsk)){
            if(!F.bTalkAsked){Next(false);return;}
            Stage=2;
        }
    }else if(Stage==2){
        // Every third visit leaves instead, and must end up on the map.
        const bool Leave=Cycle%3==2 && F.Hits.ContainsByPredicate([](const FFloorHit& Hit){return Hit.Action==A::TalkLeave;});
        if(Press(Leave?A::TalkLeave:A::TalkDo)){
            if(R.Talking || (Leave && !R.IsMap())){Next(false);return;}
            Stage=3;
        }
    }else if(F.TalkDrop<0) Next(true);
}

// A walk from the map into a room, through its talk and down to the table.
// Run with -benchmark -fps=30: every second frame is kept.
void AAfterHoursMode::TalkFilm()
{
    using Room=FFloorRoute::ERoom;
    using A=EFloorAction;
    static int32 Stage=0, Ticks=0, Frame=0, Door=INDEX_NONE;
    static float Since=0;
    if(!bFloorCheck || Time<2.f) return;
    auto& F=Floor;
    auto& R=F.Route;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(Time>90.f){
        UE_LOG(LogTemp,Error,TEXT("TALK: film stuck at stage %d"),Stage);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(Stage==0){
        // The first launch would open on the prologue.
        StoryView=FStoryStage{};
        SetSkyDie(false);
        Opening=-1;
        CloseTalk();
        StowRack();
        // Walk runs, winning fights, until a map offers a room with its own view.
        for(int32 Seed=74;Seed<300 && Door==INDEX_NONE;++Seed){
            R.Start(Seed,0);
            F.bSelecting=false;
            for(int32 Step=0;Step<30 && Door==INDEX_NONE && !R.bEnded;++Step){
                if(R.bCombat){
                    R.EnemyHP=0;
                    R.FinishCombat();
                    R.PendingGear=INDEX_NONE;
                    continue;
                }
                for(int32 I=0;I<R.Destinations.Num() && Step>1;++I){
                    const Room Type=R.Map[R.Destinations[I]].Type;
                    if(Type==Room::Lost || Type==Room::Clock || Type==Room::Locker){Door=I;break;}
                }
                if(Door!=INDEX_NONE) break;
                const int32 Out=R.IsMap()?0:R.FindOption(FFloorRoute::EAction::Skip);
                R.Choose(Out>=0?Out:0);
            }
        }
        R.Talked=0;
        if(Door==INDEX_NONE){
            UE_LOG(LogTemp,Error,TEXT("TALK: film found no room"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        F.bLesson=false;
        F.TalkDrop=-1;
        SyncScene();
        PoseCamera();
        Since=Time;
        Stage=1;
        return;
    }
    if(++Ticks%2==0){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Film_%04d.png"),Frame++),true,false);
    }
    const float Held=Time-Since;
    auto Go=[&](int32 To){Stage=To;Since=Time;};
    if(Stage==1 && Held>1.6f && !StoryView.Busy()){
        FloorAction(A::Choose,Door);
        Go(2);
    }else if(Stage==2 && Held>1.3f && TalkReady()){
        if(F.TalkShown<R.TalkLines().Num()){TalkInput(PC,true,false);Go(2);}
        else if(F.Hits.Num()) Go(3);
    }else if(Stage==3 && Held>1.f && F.Hits.Num()){
        Pointer=F.Hits[0].Center;
        if(Held>1.8f){TalkInput(PC,true,false);Pointer=FVector2D::ZeroVector;Go(4);}
    }else if(Stage==4 && Held>2.6f){
        UE_LOG(LogTemp,Display,TEXT("TALK: film %d frames, talk closed=%d"),Frame,int(!R.Talking));
        FPlatformMisc::RequestExit(false);
        Stage=5;
    }
}
