#include "AfterHoursMode.h"
#include "StoryTales.h"
#include "TableSound.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"

bool AAfterHoursMode::RunMenuAction(DiceTable::EFloorAction Action,int32 Arg)
{
    using A=DiceTable::EFloorAction;
    using Menu=DiceTable::FFloorPlay::EMenu;
    auto& F=Floor;
    auto Page=[&](Menu Target){
        F.Menu=Target;
        F.MenuIndex=0;
        F.MenuPointer=Pointer;
        F.NoticeUntil=0;
        F.Hits.Reset();
        Chime(392.f,.065f);
        UE_LOG(LogTemp,Display,TEXT("LOBBY: page %d"),int32(Target));
    };
    auto Notice=[&](const TCHAR* Message,bool Success){
        F.Notice=Message;
        F.NoticeUntil=Time+1.8f;
        Chime(Success?587.f:220.f,.075f);
    };
    if(Action==A::Pause && !F.bSelecting && !F.bPaused){
        F.bPaused=true;
        F.bHasSave=HasSavedRun();
        bHide=false;
        ResetHeld=0;
        Hover=INDEX_NONE;
        Page(Menu::Pause);
        return true;
    }
    if(Action==A::SaveRun || Action==A::SaveAndLeave){
        if(F.bSelecting) return true;
        if(Floor.Act.On() || !CanSaveRun()){
            Notice(TEXT("Save unavailable"),false);return true;
        }
        if(!SaveRun()){
            Notice(TEXT("Save failed"),false);return true;
        }
        F.bHasSave=true;
        if(Action==A::SaveAndLeave) StartFloor();
        Notice(TEXT("Game saved"),true);
        return true;
    }
    if(Action==A::LoadRun){
        if(!LoadRun()){
            Notice(TEXT("Load failed"),false);return true;
        }
        StopMusicBeat();
        Chair=DiceTable::FSeat(); // Loaded mid-fight: the rival is already at the table.
        F.bPaused=F.bSelecting=false;
        F.bHasSave=true;
        F.Menu=Menu::Home;
        F.Hits.Reset();
        Notice(bRunUsedBackup?TEXT("Backup loaded"):TEXT("Game loaded"),true);
        return true;
    }
    if(!F.bSelecting && !F.bPaused) return false;
    // Back steps out of an open page before it leaves the archive.
    if(F.bSelecting && F.Menu==Menu::Archives && Action==A::Home && F.ArchiveId>=0){
        F.ArchiveId=INDEX_NONE;
        F.MenuIndex=F.ArchiveSide+1;
        F.Hits.Reset();
        return true;
    }
    // The first TaleGroups pick a tab, the rest open a page.
    if(F.bSelecting && Action==A::Archives){
        if(F.Menu!=Menu::Archives){
            F.ArchiveSide=0;
            F.ArchiveId=INDEX_NONE;
            Page(Menu::Archives);
        }else if(Arg>=0 && Arg<DiceTable::TaleGroups){
            F.ArchiveSide=Arg;
            F.ArchiveId=INDEX_NONE;
            F.MenuIndex=Arg+1;
        }else if(Arg>=DiceTable::TaleGroups && Arg<DiceTable::TaleGroups+DiceTable::TaleCount){
            const int32 Id=Arg-DiceTable::TaleGroups;
            if((F.Pages&(1<<Id)) && DiceTable::TaleGroup(Id)==F.ArchiveSide){
                F.ArchiveId=Id;
                F.MenuIndex=0;
            }
        }
        F.Hits.Reset();
        return true;
    }
    if(F.Menu==Menu::Archives && Action==A::ReplayWorld){ReplayWorld();return true;}
    if(F.Menu==Menu::Atlas && Action==A::ReplayWorld){ReplayChapter(Arg);return true;}
    if(F.bSelecting && Action==A::Atlas){
        Page(Menu::Atlas);
        F.Atlas=DiceTable::FDiceAtlas{};
        F.View=DiceTable::FDieDisplay{};
        F.Atlas.Pose=Cam->GetActorQuat()*FQuat(FVector::RightVector,-.57)*FQuat(FVector::UpVector,-.72);
        return true;
    }
    // A new die loses its dot once the atlas has moved on from it.
    auto Looked=[&](int32 Index){
        if(F.Chapters.Unseen.Remove(F.Atlas.KindAt(Index))) SaveChapters();
    };
    if(F.Menu==Menu::Atlas && Action==A::Home) Looked(F.Atlas.Cursor);
    if(F.Menu==Menu::Atlas && Action!=A::Home){
        auto& Atlas=F.Atlas;
        const int32 Before=Atlas.Cursor;
        if(Action==A::AtlasGroup && Arg>=0 && Arg<=3) Atlas.Cursor=Atlas.GroupStart(Arg);
        if(Action==A::AtlasPage) Atlas.Cursor=(Atlas.Page()+Atlas.Pages+Arg)%Atlas.Pages*Atlas.PerPage;
        if(Action==A::AtlasPick && Atlas.KindAt(Arg)>=0) Atlas.Cursor=Arg;
        if(Atlas.Cursor!=Before){
            Looked(Before);
            Atlas.bTurning=false;
            Atlas.Hover=INDEX_NONE;
            Chime(440.f,.03f);
        }
        return true;
    }
    if(F.bPaused){
        if(Action==A::Resume){
            F.bPaused=false;
            Page(Menu::Home);
            return true;
        }
        if(Action==A::LeaveRun){Page(Menu::Leave);return true;}
        if(Action==A::ConfirmLeave && F.Menu==Menu::Leave){StartFloor();return true;}
    }
    if(Action==A::Home || Action==A::Settings || Action==A::Heroes){
        Page(Action==A::Settings?Menu::Settings:Action==A::Heroes?Menu::Heroes:F.bPaused?Menu::Pause:Menu::Home);
        return true;
    }
    if(Action==A::Quit && F.bSelecting && F.Menu==Menu::Home){
        UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
        return true;
    }
    if(F.Menu==Menu::Settings && Action==A::SetOption){
        // Each press turns it down a quarter, then off, then back to full.
        if(Arg==0){
            if(bQuiet){bQuiet=false;Volume=DiceTable::Sound::FPreferences::Full;}
            else if(Volume>1) --Volume;
            else bQuiet=true;
        }
        if(Arg==1) bTrails=!bTrails;
        if(Arg==2) bExamples=!bExamples;
        if(Arg==3) Ambience=Ambience?Ambience-1:DiceTable::Sound::FPreferences::Full;
        if(Arg==4) bShake=!bShake;
        if(Arg==5) Music=Music?Music-1:DiceTable::Sound::FPreferences::Full;
        if(Arg==6){bEnglish=!bEnglish;DiceTable::Story::SetEnglish(bEnglish);}
        SavePreferences();
        UE_LOG(LogTemp,Display,TEXT("LOBBY: preferences %d%d%d"),int(!bQuiet),int(bTrails),int(bExamples));
        Chime(523.f,.065f);
        return true;
    }
    return F.Menu!=Menu::Heroes;
}
