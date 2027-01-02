#include "AfterHoursMode.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace DiceTable;

// -FloorCheck -BoonCheck [-StoryEnglish]: pages that between them show every
// boon, each second page, then a save, a load and the way into the fight.
void AAfterHoursMode::BoonCheck(APlayerController* PC)
{
    if(!bFloorCheck || Time<PhaseAt || Time<1.2f || FScreenshotRequest::IsScreenshotRequested()) return;
    auto& F=Floor;
    auto& R=F.Route;
    auto Open=[&](int32 Seed){
        R.Start(Seed,F.Hero);
        R.Chapters=F.Chapters.Shown;
        R.bBoonOpen=true;
        F.BoonPick=F.BoonDie=F.BoonSide=INDEX_NONE;
        F.bSelecting=false;
    };
    // The first seeds that together cover all nine.
    TArray<int32> Seeds;
    TSet<int32> Seen;
    for(int32 Seed=1;Seed<400 && Seen.Num()<FFloorRoute::Boons;++Seed){
        FFloorRoute Probe;
        Probe.Start(Seed,F.Hero);
        Probe.Chapters=F.Chapters.Shown;
        for(int32 Id:Probe.BoonOffer()) if(!Seen.Contains(Id)){
            for(int32 Other:Probe.BoonOffer()) Seen.Add(Other);
            Seeds.Add(Seed);
            break;
        }
    }
    struct FShot { FString Name; int32 Seed, Pick, Die, Side; };
    TArray<FShot> Shots;
    for(int32 Seed:Seeds) Shots.Add({FString::Printf(TEXT("Offer%d"),Shots.Num()+1),Seed,INDEX_NONE,INDEX_NONE,INDEX_NONE});
    Shots.Add({TEXT("Extra"),1,FFloorRoute::BoonExtra,INDEX_NONE,INDEX_NONE});
    Shots.Add({TEXT("Wager"),1,FFloorRoute::BoonWager,INDEX_NONE,INDEX_NONE});
    Shots.Add({TEXT("Trade"),1,FFloorRoute::BoonTrade,INDEX_NONE,INDEX_NONE});
    Shots.Add({TEXT("KnifeDie"),1,FFloorRoute::BoonKnife,INDEX_NONE,INDEX_NONE});
    Shots.Add({TEXT("KnifeFace"),1,FFloorRoute::BoonKnife,0,INDEX_NONE});
    Shots.Add({TEXT("KnifePip"),1,FFloorRoute::BoonKnife,0,0});
    const int32 Count=Shots.Num();
    const bool English=FParse::Param(FCommandLine::Get(),TEXT("StoryEnglish"));
    int32 W,H;
    PC->GetViewportSize(W,H);
    auto Photograph=[&](const FString& Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Boon_%s_%s_%dx%d.png"),English?TEXT("en"):TEXT("zh"),*Name,W,H),true,false);
    };
    if(TestPhase<2*Count){
        const auto& Shot=Shots[TestPhase/2];
        if(TestPhase%2){
            const auto Offer=R.BoonOffer();
            UE_LOG(LogTemp,Display,TEXT("BOON: shot %s offer=%d,%d,%d"),*Shot.Name,Offer[0],Offer[1],Offer[2]);
            Photograph(Shot.Name);
            PhaseAt=Time+.2f;
        }else{
            Pointer=FVector2D::ZeroVector;
            StowRack();
            Open(Shot.Seed);
            F.BoonPick=Shot.Pick;
            F.BoonDie=Shot.Die;
            F.BoonSide=Shot.Side;
            PhaseAt=Time+1.f;
        }
    }else if(TestPhase==2*Count){
        // A save made on the page comes back to the page and the same three.
        bRolling=false;
        Open(7);
        F.Seed=7;
        const auto Before=R.BoonOffer();
        Duel=FDuel{};
        Duel.Step=EStep::Player;
        const bool Saved=SaveRun();
        R.bBoonOpen=false;
        const bool Loaded=Saved && LoadRun();
        UE_LOG(LogTemp,Display,TEXT("BOON: saved=%d loaded=%d open=%d same=%d"),int(Saved),int(Loaded),
            int(Floor.Route.bBoonOpen),int(Floor.Route.BoonOffer()==Before));
        PhaseAt=Time+.5f;
    }else if(TestPhase==2*Count+1){
        FloorAction(EFloorAction::BoonSkip);
        UE_LOG(LogTemp,Display,TEXT("BOON: skipped open=%d hand=%d"),int(R.bBoonOpen),F.Hand.Slots.Num());
        PhaseAt=Time+6.f;
    }else if(TestPhase==2*Count+2){
        Photograph(TEXT("After"));
        PhaseAt=Time+1.f;
    }else{
        UE_LOG(LogTemp,Display,TEXT("BOON: shots complete"));
        FPlatformMisc::RequestExit(false);
    }
    ++TestPhase;
}
