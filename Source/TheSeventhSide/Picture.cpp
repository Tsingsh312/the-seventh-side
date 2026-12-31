#include "AfterHoursMode.h"
#include "Engine/ObjectLibrary.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Widgets/SWindow.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

// Every finish is resident before the first menu, so none is read from disk in
// the middle of a throw.
void AAfterHoursMode::LoadFinishes()
{
    const double Began=FPlatformTime::Seconds();
    auto* Library=UObjectLibrary::CreateLibrary(UMaterialInterface::StaticClass(),false,GIsEditor);
    Library->LoadAssetDataFromPath(TEXT("/Game/Dream"));
    Library->LoadAssetsFromAssetData();
    TArray<UMaterialInterface*> Found;
    Library->GetObjects(Found);
    for(auto* Finish:Found) Finishes.Add(Finish);
    UE_LOG(LogTemp,Display,TEXT("PICTURE: finishes=%d ms=%.0f"),Finishes.Num(),1000*(FPlatformTime::Seconds()-Began));
}

static int32 RefreshRate(void* Window)
{
#if PLATFORM_WINDOWS
    MONITORINFOEXW Info;
    Info.cbSize=sizeof(Info);
    DEVMODEW Mode;
    FMemory::Memzero(Mode);
    Mode.dmSize=sizeof(Mode);
    if(GetMonitorInfoW(MonitorFromWindow(static_cast<HWND>(Window),MONITOR_DEFAULTTONEAREST),&Info) &&
        EnumDisplaySettingsW(Info.szDevice,ENUM_CURRENT_SETTINGS,&Mode) && Mode.dmDisplayFrequency>1) return Mode.dmDisplayFrequency;
#endif
    return 60;
}

// Traces about 1080 lines whatever the window, and shows every frame for the
// same whole number of refreshes. -NoPacing leaves the rate free for timing.
void AAfterHoursMode::TunePicture()
{
    static const bool Free=FParse::Param(FCommandLine::Get(),TEXT("NoPacing")) || FString(FCommandLine::Get()).Contains(TEXT("PerfSets="));
    auto Put=[](const TCHAR* Name,float Value){
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(Value,ECVF_SetByCode);
    };
    if(Time<PictureAt || !GEngine || !GEngine->GameViewport) return;
    PictureAt=Time+.5f;
    FVector2D Size;
    GEngine->GameViewport->GetViewportSize(Size);
    if(Size.Y>1 && !Size.Equals(PictureSize)){
        PictureSize=Size;
        Put(TEXT("r.ScreenPercentage"),FMath::Clamp(FMath::CeilToFloat(108000.f/float(Size.Y)),50.f,100.f));
    }
    if(Free) return;
    const auto Window=GEngine->GameViewport->GetWindow();
    void* Handle=Window && Window->GetNativeWindow()?Window->GetNativeWindow()->GetOSWindowHandle():nullptr;
    const int32 Rate=RefreshRate(Handle);
    const int32 Each=FMath::DivideAndRoundUp(Rate,150);
    // Someone working in another window should get their graphics card back.
    const bool Away=!bFloorCheck && !FApp::HasFocus();
    const FIntVector Pace(Rate,Each,Away);
    if(Pace==PicturePace){
        static bool bTold=false;
        if(!bTold && Time>4){
            bTold=true;
            auto Read=[](const TCHAR* Name){auto* Var=IConsoleManager::Get().FindConsoleVariable(Name); return Var?Var->GetFloat():-1.f;};
            UE_LOG(LogTemp,Display,TEXT("PICTURE: vsync=%.0f interval=%.0f cap=%.0f scale=%.0f frame=%.2f"),
                Read(TEXT("r.VSync")),Read(TEXT("rhi.SyncInterval")),Read(TEXT("t.MaxFPS")),Read(TEXT("r.ScreenPercentage")),1000*FApp::GetDeltaTime());
        }
        return;
    }
    PicturePace=Pace;
    Put(TEXT("r.VSync"),1);
    Put(TEXT("rhi.SyncInterval"),Each);
    Put(TEXT("t.MaxFPS"),Away?30.f:float(Rate)/Each);
    UE_LOG(LogTemp,Display,TEXT("PICTURE: refresh=%d interval=%d away=%d size=%dx%d"),Rate,Each,int32(Away),int32(Size.X),int32(Size.Y));
}
