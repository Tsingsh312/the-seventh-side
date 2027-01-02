#include "ThrowFair.h"
#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include <cmath>
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"

// Chance of a chi-square this large with five degrees of freedom.
static double FiveTail(double X)
{
    return std::erfc(std::sqrt(X/2))+std::sqrt(2*X/UE_DOUBLE_PI)*std::exp(-X/2)*(1+X/3);
}

static FString Spread(TArray<float>& Values)
{
    if(Values.IsEmpty()) return TEXT("-");
    double Sum=0, Squares=0;
    for(float V:Values){Sum+=V; Squares+=double(V)*V;}
    const double Mean=Sum/Values.Num();
    Values.Sort();
    return FString::Printf(TEXT("mean %.1f sd %.1f p5 %.1f p95 %.1f"),Mean,FMath::Sqrt(FMath::Max(0.,Squares/Values.Num()-Mean*Mean)),
        Values[Values.Num()*5/100],Values[Values.Num()*95/100]);
}

bool AAfterHoursMode::FairTick(float Dt)
{
    static FString Mode;
    static const bool Asked=FParse::Value(FCommandLine::Get(),TEXT("ThrowFair="),Mode);
    if(!Asked) return false;
    if(Time<1.5f) return true;
    if(!Fair){
        Fair=MakeShared<FThrowFair>();
        Fair->Left=500;
        FParse::Value(FCommandLine::Get(),TEXT("ThrowCount="),Fair->Left);
        FairDice=6;
        FParse::Value(FCommandLine::Get(),TEXT("ThrowDice="),FairDice);
        FairDice=FMath::Clamp(FairDice,1,Dice.Num());
        bFairNpc=Mode.StartsWith(TEXT("rival"));
        FMath::RandInit(20270101);
        for(int32 I=0;I<Dice.Num();++I){
            Prints[I]=TEXT("123456");
            Paint(I,TEXT("123456"));
            Dice[I]->SetSimulatePhysics(false);
            Dice[I]->SetHiddenInGame(I>=FairDice);
            Dice[I]->SetCollisionEnabled(I<FairDice?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        }
    }
    if(bRolling){Check(Dt); return true;}
    if(bHold){MoveHand(Dt,FVector2D::ZeroVector,true); return true;}
    if(Fair->Left<=0){
        int32 Total=0;
        for(int32 N:Fair->Faces) Total+=N;
        double Chi=0;
        for(int32 N:Fair->Faces) Chi+=FMath::Square(N-Total/6.)/(Total/6.);
        UE_LOG(LogTemp,Display,TEXT("FAIR: %s dice %d landed %d faces %d %d %d %d %d %d chi2 %.2f p %.3f cocked %d (%.2f%%)"),
            *Mode,FairDice,Total,Fair->Faces[0],Fair->Faces[1],Fair->Faces[2],Fair->Faces[3],Fair->Faces[4],Fair->Faces[5],
            Chi,FiveTail(Chi),Fair->Cocked,100.*Fair->Cocked/FMath::Max(1,Total+Fair->Cocked));
        UE_LOG(LogTemp,Display,TEXT("FAIR: speed %s"),*Spread(Fair->Speed));
        UE_LOG(LogTemp,Display,TEXT("FAIR: forward %s"),*Spread(Fair->Forward));
        UE_LOG(LogTemp,Display,TEXT("FAIR: lateral %s"),*Spread(Fair->Lateral));
        UE_LOG(LogTemp,Display,TEXT("FAIR: spin %s"),*Spread(Fair->Spin));
        FPlatformMisc::RequestExit(false);
        Fair->Left=1;   // say it once
        bRolling=false;
        return true;
    }
    --Fair->Left;
    // The rack as it is laid out before a throw.
    const double Side=bFairNpc?1.:-1.;
    const double Pitch=FMath::Min(4.65,30./FMath::Max(1,FairDice-1));
    Keeps.Reset();
    Values.Init(0,FairDice);
    for(int32 I=0;I<FairDice;++I){
        auto* Die=Dice[I].Get();
        Die->SetSimulatePhysics(false);
        const FQuat Pose(FVector::UpVector,.06*FMath::Sin(I*2.7));
        Die->SetWorldLocationAndRotation(FVector(Side*9.15,(I-.5*(FairDice-1))*Pitch,DiceTable::Half+.006),Pose,false,nullptr,ETeleportType::TeleportPhysics);
        Rest[I]=Die->GetComponentTransform();
        Grip[I]=FQuat(FMath::VRand(),FMath::FRandRange(1.2f,3.f))*Rest[I].GetRotation();
    }
    // A tap for the rival; for the player anything from a tap to a full pull.
    bHold=bRelease=true;
    Charge=0;
    Power=bFairNpc?.52f:FMath::FRandRange(.12f,1.f);
    Aim=bFairNpc?0.f:FMath::FRandRange(-1.f,1.f);
    StartPour();
    return true;
}
