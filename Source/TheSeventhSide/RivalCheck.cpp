#include "AfterHoursMode.h"
#include "RivalDice.h"
#include "UnrealClient.h"

// -FloorCheck -RivalCheck sits down with every boss and every later opponent
// and plays two full rounds with thrown dice. A hand of an unusual size, or a
// print that changes between rounds, has to get through the real table.
// -RivalFrom=N -RivalTo=M share the list. Nothing here writes a save slot.
bool AAfterHoursMode::RunRivalCheck()
{
    using namespace DiceTable;
    using A=EFloorAction;
    static int32 Rival=INDEX_NONE,Step=0;
    static float Began=0,Wait=0;
    auto& R=Floor.Route;
    auto Fail=[&](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("RIVAL CHECK: check failed: rival=%d round=%d step=%d dice=%d of %d %s"),
            Rival,Duel.Round,int32(Duel.Step),Duel.NpcHand.Num(),R.EnemyDice(),What);
        FPlatformMisc::RequestExit(false);
        return true;
    };
    if(Rival==INDEX_NONE){
        Rival=FRivalDie::FirstBoss;
        FParse::Value(FCommandLine::Get(),TEXT("RivalFrom="),Rival);
    }
    int32 To=FRivalDie::Rivals;
    FParse::Value(FCommandLine::Get(),TEXT("RivalTo="),To);
    if(Rival>=FMath::Min(To,FRivalDie::Rivals)){
        UE_LOG(LogTemp,Display,TEXT("RIVAL CHECK: passed"));
        FPlatformMisc::RequestExit(false);
        return true;
    }
    if(!Step){
        if(Time<1.2f || bRolling || bHold) return true;
        // Numbers below the bosses are the first floor's own opponents.
        const bool Early=Rival<FRivalDie::FirstBoss;
        const bool Boss=!Early && Rival<FRivalDie::FirstLate;
        const int32 Layer=Early?1:Boss?1+(Rival-FRivalDie::FirstBoss)/3:Rival<19?1+(Rival-FRivalDie::FirstLate)/2:Rival-18;
        Floor.Hero=0;
        Floor.bSelecting=false;
        Floor.Menu=FFloorPlay::EMenu::Home;
        R.Start(471+Rival,0,0,Layer);
        R.Fights=2; R.Wins=1;
        R.Enemy=Boss?4:Early?Rival:Rival-8;
        if(Boss) R.BossId=Rival-FRivalDie::FirstBoss;
        R.Turn=0;
        R.HP=90;
        R.EnemyHP=R.MaxEnemyHP=400;
        EnterFight();
        Floor.bLesson=false;
        Began=Time; Wait=0; Step=1;
        return true;
    }
    if(Time-Began>40.f) return Fail(TEXT("stuck"));
    if(Duel.Step!=EStep::Player || bCollectNpc || bRolling || bDrawing || bHold || Time<Wait) return true;
    if(!Sum){
        if(Duel.Round>=3 || Duel.Rolls) return Fail(TEXT("unexpected turn"));
        if(Duel.NpcHand.Num()!=R.EnemyDice()) return Fail(TEXT("hand size"));
        for(int32 I=0;I<R.EnemyDice();++I){
            const FString Print=FRivalDie::Get(Rival,R.Layer,R.Stage,I,Duel.Round).Faces;
            int32 Side=0;
            if(R.EnemyFaces(I)!=Print || !Print.FindChar(TCHAR('0'+Duel.NpcHand[I]),Side)) return Fail(TEXT("print of the round"));
        }
        if(Duel.Round==2){
            UE_LOG(LogTemp,Display,TEXT("RIVAL CHECK: %d %s dice=%d shield=%d"),Rival,*R.EnemyName(),R.EnemyDice(),Floor.EnemyShield);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Rival%02d.png"),Rival),true,false);
            ++Rival; Step=0;
            // Let the picture be taken before the next room replaces it.
            Began=Time;
            return true;
        }
        FloorAction(A::Toss);
        Wait=Time+.4f;
        return true;
    }
    R.HP=90;
    FloorAction(A::Cast);
    if(Duel.Step!=EStep::Reveal) return Fail(TEXT("cast rejected"));
    return true;
}
