#include "OpeningStage.h"
#include "AfterHoursMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
UMaterialInstanceDynamic* Attach(UCameraComponent& Camera, const TCHAR* Asset)
{
    auto* Material=LoadObject<UMaterialInterface>(nullptr,Asset);
    if(!Material) return nullptr;
    auto* Effect=UMaterialInstanceDynamic::Create(Material,&Camera);
    Camera.AddOrUpdateBlendable(Effect);
    return Effect;
}

void Detach(UCameraComponent& Camera, TWeakObjectPtr<UMaterialInstanceDynamic>& Effect)
{
    if(Effect.IsValid()) Camera.RemoveBlendable(Effect.Get());
    Effect.Reset();
}
}

void FOpeningStage::Sky(UCameraComponent& Camera, bool Show, int32 Count)
{
    Cracks=Show ? FMath::Clamp(Count,0,3) : 0;
    if(!Show){
        Detach(Camera,Layers);
        return;
    }
    if(!Layers.IsValid())
        Layers=Attach(Camera,TEXT("/Game/Dream/Opening/M_SkyLayers.M_SkyLayers"));
    Pose(1,0,false);
}

void FOpeningStage::Pose(float Tilt, float Shift, bool AwaitLast)
{
    if(auto* M=Layers.Get()){
        M->SetScalarParameterValue(TEXT("Cracks"),FMath::Max(0,Cracks-int32(AwaitLast)));
        M->SetScalarParameterValue(TEXT("Tilt"),FMath::Clamp(Tilt,0.f,1.f));
        M->SetScalarParameterValue(TEXT("Painted"),0);
        M->SetScalarParameterValue(TEXT("Shift"),FMath::Clamp(Shift,-1.f,1.f));
    }
}

bool FOpeningStage::Canvas(float Reveal, float Warm, int32 Frame)
{
    auto* M=Layers.Get();
    if(!M) return false;
    if(!bLooked){
        bLooked=true;
        auto Find=[](const FString& Name){
            return LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Dream/Opening/Paint/")+Name+TEXT(".")+Name),
                nullptr,LOAD_NoWarn|LOAD_Quiet);
        };
        auto* A=Find(TEXT("T_Paint_0"));
        auto* B=Find(TEXT("T_Paint_1"));
        Art[0].Reset(A ? A : B);
        Art[1].Reset(B ? B : A);
        Order.Reset(Find(TEXT("T_Paint_order")));
        Edge.Reset(Find(TEXT("T_Paint_edge")));
        bArt=Art[0].IsValid() && Order.IsValid();
    }
    if(!bArt) return false;
    // Said once, when the editor has finished building them: what is really on the card.
    if(!bTold && Art[0]->GetSizeX()>32 && Order->GetSizeX()>32){
        bTold=true;
        UE_LOG(LogTemp,Display,TEXT("OPENING: painting %dx%d %s, order %dx%d %s"),
            Art[0]->GetSizeX(),Art[0]->GetSizeY(),GetPixelFormatString(Art[0]->GetPixelFormat()),
            Order->GetSizeX(),Order->GetSizeY(),GetPixelFormatString(Order->GetPixelFormat()));
    }
    M->SetTextureParameterValue(TEXT("PaintArt"),Art[Frame&1].Get());
    M->SetTextureParameterValue(TEXT("Order"),Order.Get());
    if(Edge.IsValid()) M->SetTextureParameterValue(TEXT("EdgeArt"),Edge.Get());
    M->SetScalarParameterValue(TEXT("Edged"),Edge.IsValid() ? 1.f : 0.f);
    M->SetScalarParameterValue(TEXT("Reveal"),FMath::Clamp(Reveal,0.f,1.f));
    M->SetScalarParameterValue(TEXT("Warm"),FMath::Clamp(Warm,0.f,1.f));
    M->SetScalarParameterValue(TEXT("Painted"),1);
    return true;
}

void FOpeningStage::Wake(float Alive, float Dive, float Breath)
{
    if(auto* M=Layers.Get()){
        M->SetScalarParameterValue(TEXT("Alive"),Alive);
        M->SetScalarParameterValue(TEXT("Dive"),Dive);
        M->SetScalarParameterValue(TEXT("Breath"),Breath);
    }
}

void AAfterHoursMode::SetSkyDie(bool Show,int32 Cracks)
{
    if(Cam) SkyStage.Sky(*Cam->GetCameraComponent(),Show,Cracks);
}

void AAfterHoursMode::PoseSky(float Age)
{
    // Preserve the existing World/Ending camera path and the fifth-second cue.
    const double U=FMath::SmoothStep(.6f,6.4f,Age);
    const FVector Eye=FMath::Lerp(FVector(-60,-13,21),FVector(-72,-13,28),U);
    const FQuat Down=(FVector(2,-10,0)-Eye).ToOrientationQuat();
    const FQuat Up=(FVector(1100,-13,290)-Eye).ToOrientationQuat();
    Cam->SetActorLocationAndRotation(Eye,FQuat::Slerp(Down,Up,U));
    const auto Kind=StoryView.Shot.Kind;
    const float Reveal=Kind==DiceTable::EShot::Chapter ? 1.f : FMath::SmoothStep(.17f,.81f,float(U));
    SkyStage.Pose(Reveal,FMath::Sin(Age*.17f),Kind==DiceTable::EShot::Ending && Age<5.f);
}
