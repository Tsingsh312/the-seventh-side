#include "AfterHoursMode.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "RenderTimer.h"
#include "RenderCore.h"
#include "Engine/Engine.h"

// -FloorCheck -SceneShots -PerfSets=file times each setting under several
// console variable sets. One set per line: name|r.This 1,r.That 0. Every set
// starts from the values of the first line's session, so they do not add up.
bool AAfterHoursMode::PerfCheck()
{
    using namespace DiceTable;
    struct FTrial { FString Name; TArray<TPair<FString,FString>> Vars; };
    static TArray<FTrial> Sets;
    static TMap<FString,FString> Before;
    static TArray<FIntPoint> Stops;
    static int32 Stop=0,Set=-1,View=0;
    static double At=0;
    static TArray<float> Gpu,Frame;
    static FString File;
    static const bool On=FParse::Value(FCommandLine::Get(),TEXT("PerfSets="),File);
    if(!On) return false;
    if(Time<2) return true;
    auto Run=[](const FString& Name,const FString& Value){
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(*Name)) Var->Set(*Value,ECVF_SetByConsole);
        else UE_LOG(LogTemp,Error,TEXT("PERF: no variable %s"),*Name);
    };
    if(Sets.IsEmpty()){
        TArray<FString> Lines;
        FFileHelper::LoadFileToStringArray(Lines,*File);
        for(const auto& Line:Lines){
            FTrial Next;
            FString Tail;
            if(!Line.Split(TEXT("|"),&Next.Name,&Tail)) continue;
            TArray<FString> Vars;
            Tail.ParseIntoArray(Vars,TEXT(","));
            for(const auto& Var:Vars){
                FString Key,Value;
                if(!Var.TrimStartAndEnd().Split(TEXT(" "),&Key,&Value)) continue;
                Next.Vars.Add({Key,Value});
                if(auto* Known=IConsoleManager::Get().FindConsoleVariable(*Key)) if(!Before.Contains(Key)) Before.Add(Key,Known->GetString());
            }
            Sets.Add(MoveTemp(Next));
        }
        FString Sites=TEXT("0.1");
        FParse::Value(FCommandLine::Get(),TEXT("PerfSites="),Sites);
        TArray<FString> Each;
        Sites.ParseIntoArray(Each,TEXT("+"));
        for(const auto& One:Each){
            FString Site,Layer;
            if(One.Split(TEXT("."),&Site,&Layer)) Stops.Add({FCString::Atoi(*Site),FCString::Atoi(*Layer)});
        }
        Run(TEXT("t.MaxFPS"),TEXT("0"));
        if(Sets.IsEmpty() || Stops.IsEmpty()){FPlatformMisc::RequestExit(false);return true;}
    }
    if(Set>=0 && Time-At>.45f){
        Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        Frame.Add(1000*FApp::GetDeltaTime());
    }
    if(Set>=0 && Time-At<1.25f) return true;
    if(Set>=0){
        Gpu.Sort(); Frame.Sort();
        UE_LOG(LogTemp,Display,TEXT("PERF: site=%d.%d %s %-22s gpu=%.2f frame=%.2f worst=%.1f n=%d"),Stops[Stop].X,Stops[Stop].Y,
            View?TEXT("play"):TEXT("open"),*Sets[Set].Name,Gpu[Gpu.Num()/2],Frame[Frame.Num()/2],Frame.Last(),Frame.Num());
        Gpu.Reset(); Frame.Reset();
        for(const auto& Var:Sets[Set].Vars) if(const auto* Old=Before.Find(Var.Key)) Run(Var.Key,*Old);
        if(++Set==Sets.Num()){Set=0; if(++View==2){View=0; ++Stop;}}
        if(Stop==Stops.Num()){
            UE_LOG(LogTemp,Display,TEXT("PERF: passed"));
            FPlatformMisc::RequestExit(false);
            Stop=0; Set=-1; return true;
        }
    }else Set=0;
    SetScene({ESite(Stops[Stop].X),Stops[Stop].Y});
    Opening=View?-1:OpeningHold*.6f;
    PoseCamera();
    for(const auto& Var:Sets[Set].Vars) Run(Var.Key,Var.Value);
    if(FParse::Param(FCommandLine::Get(),TEXT("PerfDump")) && GEngine) GEngine->Exec(GetWorld(),TEXT("ProfileGPU"));
    At=Time;
    return true;
}
