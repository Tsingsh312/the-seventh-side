#include "AfterHoursMode.h"
#include "TableMusic.h"
#include "Scenery.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraActor.h"
#include "Components/LightComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

using namespace DiceTable;

void AAfterHoursMode::ReplayWorld()
{
    if(!Floor.bSelecting || StoryView.Busy()) return;
    StoryView=FStoryStage{};
    TravelStory({ESite::Pool,1},EShot::World);
}

bool AAfterHoursMode::StoryEnabled() const
{
    return !bFloorCheck || bStoryCheck || bTalkFilm || bFlowFilm;
}

// FloorPlay owns the encounter. Never infer a new fight from the loaded HP.
void AAfterHoursMode::StoryFight()
{
    SetSkyDie(false);
    StoryView=FStoryStage{};
    const auto& R=Floor.Route;
    if(!StoryEnabled()){SyncScene();OpenScene();return;}
    FSceneKey Key;
    if(R.Fights==1 && R.Layer==1){
        if(Story::WorldDue(FolioBits)) TravelStory({ESite::Pool,1},EShot::World);
        else TravelStory(Story::Origin(Floor.Hero),EShot::Prologue);
    }
    else if(SceneFor(R,Key)) TravelStory(Key,R.Enemy==FFloorRoute::BossClass?EShot::Entrance:EShot::None);
}

void AAfterHoursMode::TravelStory(FSceneKey To,EShot Next,bool Room)
{
    auto& V=StoryView;
    if(bSceneReady && To==Scene && Next==EShot::None && !Room){
        V.bApproach=true;
        OpenScene();
        return;
    }
    V.Target=To;
    V.Next=Next;
    V.bRoom=Room;
    V.Fade=0;
    V.bSkipNext=V.bRushNext=false;
    Opening=-1;
    bOpeningRush=false;
    Floor.Hits.Reset();
    Floor.DiePress.Cancel();
    for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    if(!Room) for(auto& Mesh:Dice) Mesh->SetHiddenInGame(true);
}

void AAfterHoursMode::BeginStory(EShot Kind)
{
    Opening=-1;
    bOpeningRush=false;
    Floor.Hits.Reset();
    Floor.DiePress.Cancel();
    ResetHeld=0;
    StoryView.Shot=FStageShot::Make(Kind,Kind==EShot::Chapter?Story::Chapter(StoryView.Chapter):
        Story::Words(Kind,Floor.Hero,Floor.Route.BossId));
    switch(Kind){
    case EShot::World:
        SetSkyDie(true);
        MusicBeat(Sound::EBeat::Prologue);
        break;
    case EShot::Prologue:case EShot::Chapter:MusicBeat(Sound::EBeat::Prologue);break;
    case EShot::Half:
        for(auto& Mesh:Dice) Mesh->SetHiddenInGame(true);
        MusicBeat(Sound::EBeat::BossHalf);
        break;
    case EShot::Fall:MusicBeat(Sound::EBeat::BossFall);break;
    case EShot::Ending:
        StoryView.CardAge=0;
        {
            // One seam for each hero who has beaten the third layer.
            int32 Cracks=0;
            for(int32 Depth:Floor.Depth) Cracks+=Depth>=3;
            SetSkyDie(true,FMath::Clamp(Cracks,1,3));
        }
        MusicBeat(Sound::EBeat::Ending);
        break;
    default:break;
    }
    PoseStory();
}

void AAfterHoursMode::StoryResult()
{
    auto& V=StoryView;
    const auto& R=Floor.Route;
    V.Half={};
    if(!StoryEnabled()){
        V.bCard=R.bEnded && !Floor.Trophy();
        V.CardAge=1.f;
        return;
    }
    if(!R.HP){
        V.bLost=true;
        V.LossAge=0;
        MusicBeat(Sound::EBeat::Defeat);
    }else if(R.Enemy==FFloorRoute::BossClass) BeginStory(EShot::Fall);
    else StoryLights(1.f,false);
}

// The current scene remains alive through the first half of a dissolve.
// Switch at a fully black frame, even if a long frame crosses both edges.
bool AAfterHoursMode::TickStory(APlayerController* PC,float Dt)
{
    auto& V=StoryView;
    if(!V.Busy()) return false;
    NextStep+=Dt;
    ResetHeld=0;
    if(PC->IsInputKeyDown(EKeys::R)) Floor.bWaitForResetRelease=true;
    if(V.bReveal){
        TickScene(Dt);
        TickReveal(PC,Dt);
        return true;
    }
    const bool Esc=PC->WasInputKeyJustPressed(EKeys::Escape);
    const bool Key=Esc || PC->WasInputKeyJustPressed(EKeys::AnyKey);
    if(V.Fade<0 || V.Fade>=.25f) TickScene(Dt);
    if(V.Fade>=0){
        if(Key){
            V.bRushNext=true;
            V.bSkipNext|=Esc || (FolioBits&Story::SeenBit(V.Next,Floor.Hero))!=0;
        }
        const float Old=V.Fade;
        V.Fade+=Dt;
        if(Old<.25f && V.Fade>=.25f){
            V.Fade=.25f;
            V.Shot={};
            SetSkyDie(false);
            SetScene(V.Target);
            if(V.Next==EShot::Entrance)
                for(int32 I=0;I<TableCount();++I) Dice[I]->SetHiddenInGame(false);
            if(V.Next!=EShot::None) BeginStory(V.Next);
            else if(!V.bRoom){
                if(Floor.bPaintNext){
                    // The black lifts on the painting, not on the table.
                    Floor.bPaintNext=false;
                    HoldOpening();
                }else{
                    for(int32 I=0;I<TableCount();++I) Dice[I]->SetHiddenInGame(false);
                    OpenScene();
                }
            }else if(Floor.Route.ReadingTale()){
                StowRack();
                PoseTale(0);
            }else{
                // Leaving a page for a room keeps no paper camera behind.
                if(Floor.Route.Map.IsValidIndex(Floor.Route.Current) &&
                   Floor.Route.Map[Floor.Route.Current].Type==FFloorRoute::ERoom::Tale) PoseCamera();
                UpdateRoom(0);
            }
        }
        if(V.bRoom) GlideTale(V.Fade);
        // The new room is already level when the black lifts.
        if(V.bRoom && V.Fade>=.25f) PoseTalk(0);
        if(V.Fade>=.25f && V.bRushNext){
            if(Opening>=0){
                if(V.bSkipNext){Opening=-1;bOpeningRush=false;PoseCamera();}
                else bOpeningRush=true;
            }else if(V.Shot.On() && V.bSkipNext){
                V.Shot.Advance(0,true,true);
                PoseStory();
            }
        }
        if(V.Fade>=.5f){
            V.Fade=-1;
            V.Guard=.18f;
        }
        return true;
    }
    if(V.bLost){
        V.LossAge=Esc?1.4f:FMath::Min(1.4f,V.LossAge+Dt*(Key || V.Shot.bHurry?5.f:1.f));
        V.Shot.bHurry|=Key;
        StoryLights(V.LossAge/1.4f,true);
        if(V.LossAge<1.4f) return true;
        if(V.Shot.bHurry) StopMusicBeat();
        V.bLost=false;
        V.bCard=true;
    }else{
        auto& Shot=V.Shot;
        const bool Finale=Shot.Kind==EShot::Ending;
        const int32 Bit=Story::SeenBit(Shot.Kind,Floor.Hero);
        const bool Seen=(FolioBits&Bit)!=0;
        if(!Shot.Done()) Shot.Advance(Dt,Key && !Esc,Esc || (Key && Seen));
        PoseStory();
        if(bStoryCheck) CaptureStory();
        if(!Shot.Done()) return true;
        if(Shot.Kind==EShot::Chapter){
            if(V.bReplay){
                SetSkyDie(false);
                StopMusicBeat();
                SetScene({ESite::Pool,1});
                PoseCamera();
                V=FStoryStage{};
                V.Guard=.18f;
                Floor.Hits.Reset();
            }else OpenReveal();
            return true;
        }
        // Keep the last view alive through the card fade. Detach the sky
        // pass on the first fully covered frame.
        if(Finale){
            V.CardAge=Shot.bPressed?.48f:FMath::Min(.48f,V.CardAge+Dt);
            if(V.CardAge<.48f) return true;
            SetSkyDie(false);
        }
        if(Bit && !(FolioBits&Bit)){
            FolioBits|=Bit;
            SaveFolio();
        }
        const auto Kind=Shot.Kind;
        const bool Pressed=Shot.bPressed;
        if(Pressed && Kind!=EShot::Entrance) StopMusicBeat();
        if(Kind==EShot::Half)
            for(int32 I=0;I<TableCount();++I) Dice[I]->SetHiddenInGame(false);
        Shot={};
        if(Kind==EShot::World && !Floor.bSelecting){
            // Nothing is recorded here: quitting before the prologue ends
            // plays the introduction again.
            TravelStory(Story::Origin(Floor.Hero),EShot::Prologue);
        }else if(Kind==EShot::World){
            SetSkyDie(false);
            StopMusicBeat();
            PoseCamera();
        }else if(Kind==EShot::Prologue){
            TravelStory({ESite::Pool,1},EShot::None);
        }else if(Kind==EShot::Fall && Floor.Route.bWon){
            TravelStory({ESite::Pool,1},EShot::Ending);
        }else if(Finale){
            V.bCard=true;
            V.CardAge=Pressed?.48f:V.CardAge;
        }else{
            PoseCamera();
            StoryLights(1.f,false);
        }
    }
    Floor.Hits.Reset();
    if(V.bCard && V.Shot.bHurry) V.CardAge=.48f;
    V.Guard=.18f;
    return true;
}

// Called after ordinary Swing/Flicker. Never integrate an offset into the next pose.
void AAfterHoursMode::StoryLights(float Value,bool Loss)
{
    const bool Pool=Scene.Site==ESite::Pool;
    int32 Count=SceneLamps.Num();
    for(const auto& L:StoryPool) if(L.Light.IsValid() && (Pool || L.bShared)) ++Count;
    int32 Index=0;
    auto Set=[&](ULightComponent* Light,float Base){
        float Gain=Value;
        if(Loss){
            const float T=Value*FMath::Max(1,Count-1);
            Gain=Index==0?1.f:1.f-FMath::SmoothStep(float(Index-1),float(Index),T);
        }
        ++Index;
        Light->SetIntensity(Base*Gain);
    };
    for(const auto& L:SceneLamps) Set(L.Light,L.Candela);
    for(const auto& L:StoryPool) if(L.Light.IsValid() && (Pool || L.bShared)) Set(L.Light.Get(),L.Base);
}

void AAfterHoursMode::PoseStory()
{
    const auto& Shot=StoryView.Shot;
    if(!Shot.On()) return;
    const float T=Shot.Age;
    const double U=FMath::Clamp(double(T/Shot.Planned()),0.,1.);
    if(Shot.Kind==EShot::Chapter){PoseChapter();return;}
    if(Shot.Kind==EShot::World || Shot.Kind==EShot::Ending){
        PoseSky(T);
        return;
    }
    if(Shot.Kind==EShot::Prologue){
        const FVector From=SceneEye+(SceneLook-SceneEye)*(.105*U);
        Cam->SetActorLocationAndRotation(From,(SceneLook-From).Rotation());
        return;
    }
    const bool bHalf=Shot.Kind==EShot::Half, bFall=Shot.Kind==EShot::Fall;
    const auto Ease=[T](float A,float B){return FMath::SmoothStep(A,B,T);};
    // Nothing leaves the room until the last sentence is over.
    const float Back=Shot.Out<0?0.f:Ease(Shot.Out,Shot.Out+Shot.Tail);
    float Lift=1.f-Back;
    if(bHalf) Lift=Ease(0,.53f)*(1-Ease(1.04f,1.6f));
    if(bFall) Lift=Ease(.18f,.90f)*(Floor.Route.bWon?1.f:1.f-Back);
    const FVector Home(-17.4,0,57.68);
    const FVector Eye=SceneEye+(SceneLook-SceneEye).GetSafeNormal()*(4.*U);
    FVector At=FMath::Lerp(Home,Eye,double(Lift));
    At.Z+=9.*FMath::Sin(Lift*UE_DOUBLE_PI);
    const FQuat Down=FRotator(-74,0,0).Quaternion();
    Cam->SetActorLocationAndRotation(At,FQuat::Slerp(Down,(SceneLook-Eye).ToOrientationQuat(),double(Lift)));
    const float Drop=bFall?Ease(.86f,2.14f):0.f;
    const float Pulse=bHalf?Ease(.32f,.68f)*(1-Ease(.87f,1.49f)):
        bFall?0.f:Ease(.2f,.94f)*(1-Ease(1.06f,1.96f))*.34f;
    if(bFall) StoryLights(1.f-.89f*Ease(1.30f,2.48f),false);
    if(Scene.Site==ESite::SunBeast && bHalf){
        for(const auto& L:SceneLamps) L.Light->SetIntensity(L.Candela*(1.f-.9f*Pulse));
    }
    for(const auto& Part:SceneParts){
        const FName N=Part.Name;
        if(N.IsNone()) continue;
        const double Idle=Part.Degrees*FMath::Sin(2*UE_DOUBLE_PI*(SceneClock/Part.Period+Part.Phase));
        double Angle=Idle*(1.-Drop);
        FVector Offset=FVector::ZeroVector, Scale=FVector::OneVector;
        const double Wave=Pulse*FMath::Sin((T-.38)*8.);
        if(N==TEXT("Bell") || N==TEXT("Linen")){
            Angle+=10.*Wave;
            if(N==TEXT("Linen")) Offset.Z=-29.*Drop*Drop;
            const FQuat Rock(FVector::ForwardVector,FMath::DegreesToRadians(13.*Wave));
            Part.Mesh->SetWorldTransform(FTransform(Rock*FQuat(Part.Axis,FMath::DegreesToRadians(Angle)),Part.RestAt+Offset));
            continue;
        }else if(N==TEXT("Ash")){
            Angle+=12.*Pulse;
            Offset.Z=24.*Pulse;
        }else if(N==TEXT("Rind")){
            Offset=FVector(-70,-6,-24)*Drop+FVector(0,0,13.*FMath::Sin(UE_DOUBLE_PI*Drop));
            Angle=58.*Drop;
        }else if(N==TEXT("Arm") || N==TEXT("Pan")){
            const double Lean=14.*Pulse-10.*Drop;
            if(N==TEXT("Arm")) Angle=Lean;
            else{
                const FVector Pivot(235,0,110);
                const FVector Arm=Part.RestAt-Pivot;
                Offset=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Lean)).RotateVector(Arm)-Arm;
            }
        }else if(N==TEXT("Purse")) Angle+=22.*Wave;
        else if(N==TEXT("Penny")){
            const double A=bHalf?Ease(.53f,1.04f):0.;
            if(bHalf && T>.40f && T<1.25f){
                Offset=FVector(114,-59,34.-19.8*A*A)-Part.RestAt;
                Angle=360.*A;
                // A 2.6 cm coin two metres off is a speck, so it grows as it drops.
                Scale=FVector(4.5*Ease(.40f,.5f)*(1.-Ease(1.13f,1.25f)));
            }
        }else if(N==TEXT("Beads")) Offset.Z=6.95*Drop;
        else if(N==TEXT("Button")){Offset=FVector(-9,0,-7.25)*Drop;Angle=89.*Drop;}
        else if(N==TEXT("Sheet") || N==TEXT("LoosePage")){
            const float Delay=float((Part.RestAt.Y+150.)*.00095);
            Angle+=bHalf?36.*Ease(.24f+Delay,.52f+Delay)*(1.-Ease(.78f+Delay,1.28f+Delay)):16.*Pulse;
            if(N==TEXT("LoosePage")){
                Offset=FVector(-21.,-38.,-55.*Drop)*Drop;
                Angle+=71.*Drop;
            }
        }else if(N==TEXT("Glass") || N==TEXT("Grain")){
            if(N==TEXT("Glass") || Part.RestAt.Y==0){
                // Turns facing the lens, clear of the two neighbouring glasses.
                const double Flip=bHalf?Ease(.29f,1.29f):0.;
                if(N==TEXT("Grain")){
                    const FQuat Grain=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(180.*Flip+8.*Pulse*(bHalf?0.:1.)))*
                        FQuat(Part.Axis,FMath::DegreesToRadians(Angle));
                    Part.Mesh->SetWorldLocationAndRotation(Part.RestAt+FVector(0,0,11.*FMath::Sin(Flip*UE_DOUBLE_PI)),Grain);
                    continue;
                }
                Angle+=180.*Flip+8.*Pulse*(bHalf?0.:1.);
                Offset.Z=11.*FMath::Sin(Flip*UE_DOUBLE_PI);
            }
        }else if(N==TEXT("Curls")){
            Offset=FVector(-18,48,30)*Pulse;
            Scale=FVector(1.+.9*Pulse);
            Angle+=32.*Wave;
        }else if(N==TEXT("Drawer")) Offset.X=-34.*Drop;
        else if(N==TEXT("LooseDie")) Angle+=31.*Wave;
        else if(N==TEXT("Furniture")){
            // Feet finish at the star plane. Turn around each object's centre
            // while descending so the backs never go through the parquet.
            const FVector Centre(0,0,-36);
            Offset=Centre-FQuat(Part.Axis,UE_DOUBLE_PI*Drop).RotateVector(Centre);
            Offset.Z-=90.*Drop;
            Angle=180.*Drop;
        }else if(N==TEXT("Shadow")){
            Angle+=21.*Pulse;
            Scale=FVector(1.-.94*Drop,1.-.98*Drop,1.);
        }else continue;
        Part.Mesh->SetWorldTransform(FTransform(FQuat(Part.Axis,FMath::DegreesToRadians(Angle)),Part.RestAt+Offset,Scale));
    }
}

void AAfterHoursMode::CaptureStory()
{
    const auto& Shot=StoryView.Shot;
    const int32 Key=1000*Floor.Route.Fights+10*int32(Shot.Kind)+Shot.Line;
    const bool Ready=Shot.Lines.IsValidIndex(Shot.Line)?Shot.LineAge>=1.f:
        Shot.Kind==EShot::Half && Shot.Age>=.58f;
    if(!Ready || Key==StoryLast || FScreenshotRequest::IsScreenshotRequested()) return;
    StoryLast=Key;
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
        FString::Printf(TEXT("StoryRun_%d_%d_%d.png"),Floor.Hero,Floor.Route.BossId,Key),true,false);
}

// The card precedes Trophy(). Restore the normal table under a fully opaque
// card before handing input, drag and confirmation back to the existing desk.
bool AAfterHoursMode::StoryCardInput(APlayerController* PC,bool HasMouse)
{
    auto& V=StoryView;
    if(!V.bCard || !Floor.Route.bEnded) return false;
    if(V.CardAge<.48f || PC->IsInputKeyDown(EKeys::R)) return true;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(HasMouse && Down(EKeys::LeftMouseButton)){
        for(const auto Hit:Floor.Hits) if(Hit.Contains(Pointer)){
            FloorAction(Hit.Action,Hit.Arg);
            return true;
        }
    }
    if(Down(EKeys::Left) || Down(EKeys::MouseScrollUp)) FloorAction(EFloorAction::Page,-1);
    else if(Down(EKeys::Right) || Down(EKeys::MouseScrollDown)) FloorAction(EFloorAction::Page,1);
    else if(Down(EKeys::Enter) || Down(EKeys::SpaceBar)) FloorAction(EFloorAction::Restart);
    return true;
}
