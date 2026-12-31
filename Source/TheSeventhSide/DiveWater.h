#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DiveWater.generated.h"

// Render-only vessel contents. Chaos simulates the die, never the water mesh.
UCLASS()
class UDiveWater final : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    UDiveWater(const FObjectInitializer& Initializer);
    // Only a reservoir has liquid. A spent, all-six reservoir has clear glass.
    static void SetVariant(UProceduralMeshComponent* Body,int32 Variant);
    virtual void TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
private:
    void Fill(const FVector& Up);
    FVector LastCenter=FVector::ZeroVector,LastVelocity=FVector::ZeroVector;
    FVector Tilt=FVector::ZeroVector,Speed=FVector::ZeroVector;
    FQuat LastPose=FQuat::Identity;
    int32 Liquid=INDEX_NONE;
    float Clock=0;
    bool bReset=true;
};
