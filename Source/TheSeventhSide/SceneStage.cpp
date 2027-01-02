#include "AfterHoursMode.h"
#include "RivalHands.h"
#include "StoryTales.h"
#include "Scenery.h"
#include "DieRelics.h"
#include "FloorRoute.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace DiceTable
{
bool SceneFor(const FFloorRoute& R,FSceneKey& Out)
{
    if(R.bCombat){
        Out.Layer=R.Layer;
        // The first duel happens where the game always began.
        Out.Site=R.Fights<=1?ESite::Pool:R.Enemy==4?ESite(int32(ESite::Bell)+R.BossId):
            R.Enemy>=FFloorRoute::FirstLate?ESite(int32(ESite::Sweeper)+R.Enemy-FFloorRoute::FirstLate):
            ESite(int32(ESite::Watch)+R.Enemy);
        return true;
    }
    if(R.IsMap() || !R.Map.IsValidIndex(R.Current)) return false;
    using E=FFloorRoute::ERoom;
    // Rooms with no set of their own borrow one. To give a room its own,
    // change its line. The watchman is met after a fight, at a gate.
    static const struct {E Room; ESite Site;} Borrowed[]={
        {E::Lost,ESite::Netter},{E::Locker,ESite::Pawnshop},{E::Aid,ESite::Lounge},
        {E::Clock,ESite::Turnstile},{E::Diving,ESite::Mooring},{E::Lane,ESite::Watch},
        {E::Fight,ESite::Watch}};
    const E Kind=R.Map[R.Current].Type;
    const bool Watchman=R.TalkRoom()==E::Fight;
    for(const auto& Loan:Borrowed)
        if(Loan.Room==E::Fight?Watchman:Loan.Room==Kind){Out={Loan.Site,R.Layer};return true;}
    switch(Kind){
    case E::Tale:
        if(R.ReadingTale()){Out={DiceTable::Tale(R.Tale).Site,R.Layer};return true;}
        if(R.Desk()==FFloorRoute::EDesk::Pile){Out={ESite::Hatch,R.Layer};return true;}
        return false;
    case E::Recycle: Out={ESite::Hatch,R.Layer}; return true;
    case E::Copier: Out={ESite::Mirror,R.Layer}; return true;
    case E::Workshop: Out={ESite::Bench,R.Layer}; return true;
    case E::Artisan: Out={ESite::Artisan,R.Layer}; return true;
    case E::Shop: Out={ESite::Shop,R.Layer}; return true;
    case E::Rest: Out={ESite::Lounge,R.Layer}; return true;
    default: return false;
    }
}

FSet BuildScene(const FSceneKey& Key)
{
    using FBuild=void(*)(FSet&,int32);
    static constexpr FBuild Builders[]={
        nullptr,
        BuildBell,BuildSunBeast,BuildScales,
        BuildTax,BuildScribe,BuildHourglass,
        BuildWordless,BuildInverted,BuildEmpty,
        BuildWatch,BuildDiver,BuildCalendar,BuildTwins,
        BuildHatch,BuildMirror,BuildBench,BuildArtisan,
        BuildShop,BuildLounge,
        BuildSweeper,BuildNetter,BuildPawnshop,BuildTurnstile,BuildProofroom,BuildPaperer,
        BuildMooring,BuildConvoy,BuildCutout
    };
    static_assert(UE_ARRAY_COUNT(Builders)==int32(ESite::Count));
    FSet Set;
    Set.R.Initialize(231+37*int32(Key.Site)+Key.Layer);
    if(const auto Build=Builders[int32(Key.Site)]) Build(Set,FMath::Clamp(Key.Layer,1,3));
    return Set;
}
}

using namespace DiceTable;

// The saved level is the pool. Its two soft boxes light the inspected dice, so
// they burn in every setting; everything else can be switched off.
void AAfterHoursMode::FindPool()
{
    auto* World=GetWorld();
    for(TActorIterator<AStaticMeshActor> It(World);It;++It) PoolActors.Add(*It);
    for(TActorIterator<ADirectionalLight> It(World);It;++It){
        PoolActors.Add(*It);
        if(auto* L=It->FindComponentByClass<UDirectionalLightComponent>())
            StoryPool.Add({L,L->Intensity,false});
    }
    for(TActorIterator<APointLight> It(World);It;++It){
        const FVector At=It->GetActorLocation();
        const bool Shared=At.Equals(FVector(-19,7,44),.5) || At.Equals(FVector(16,18,30),.5);
        if(!Shared) PoolActors.Add(*It);
        if(auto* L=It->FindComponentByClass<UPointLightComponent>())
            StoryPool.Add({L,L->Intensity,Shared});
    }
    for(TActorIterator<ASkyLight> It(World);It;++It) SkyFill=It->FindComponentByClass<USkyLightComponent>();
    for(TActorIterator<AExponentialHeightFog> It(World);It;++It) Mist=It->FindComponentByClass<UExponentialHeightFogComponent>();
}

void AAfterHoursMode::SetScene(const FSceneKey& Key)
{
    if(bSceneReady && Key==Scene) return;
    if(bSceneReady) StoryLights(1.f,false);
    if(RoomView.bInside && Opening<0) PoseCamera();
    if(!bSceneReady) FindPool();
    bSceneReady=true;
    Scene=Key;
    for(const auto& Actor:SceneActors) if(Actor) Actor->Destroy();
    SceneActors.Reset(); SceneParts.Reset(); SceneLamps.Reset();
    RoomView=FRoomView{};
    HeapKey=FIntVector(-1,-1,-1);
    StockDice.Reset();
    Curtain=nullptr;
    TwinFrame=nullptr;
    CarvingTools.Reset();
    const bool Pool=Key.Site==ESite::Pool;
    const double Began=FPlatformTime::Seconds();
    FSet Set=BuildScene(Key);
    RoomView.Goods=MoveTemp(Set.Goods);
    RoomView.Bin=Set.Bin;
    for(const auto& Stop:Set.Stops){
        RoomView.Eyes.Add(Stop.Eye);
        RoomView.Angles.Add((Stop.Look-Stop.Eye).Rotation());
    }
    if(Pool){
        // Seen from the near end of the table, across to the starting blocks.
        Set.Eye=FVector(-60,-13,21); Set.Look=FVector(120,-14,14);
        Set.Haze=FLinearColor(.117f,.212f,.28f); Set.HazeDensity=.048f;
        Set.Ambient=FLinearColor::White; Set.Sky=.85f;
    }
    for(const auto& Actor:PoolActors) if(Actor){
        // Hidden props keep their collision, so the tray throws alike everywhere.
        const bool Sky=Set.bOutdoor && Actor->GetActorScale3D().X>100;
        Actor->SetActorHiddenInGame(!Pool && !Sky);
        TInlineComponentArray<ULightComponent*> Lights(Actor);
        for(auto* Light:Lights) Light->SetVisibility(Pool);
    }
    if(SkyFill){SkyFill->SetIntensity(Set.Sky);SkyFill->SetLightColor(Set.Ambient);}
    if(Mist){
        Mist->SetFogDensity(Set.HazeDensity);
        Mist->SetFogInscatteringColor(Set.Haze);
        Mist->SetVolumetricFogEmissive(Pool?FLinearColor(.013f,.027f,.034f):Set.Haze*.10f);
    }
    SceneEye=Set.Eye; SceneLook=Set.Look;
    SceneShade=Set.Haze*.04f;
    if(!Pool) for(const auto& Part:Set.Parts){
        auto* Actor=GetWorld()->SpawnActor<AActor>();
        auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
        Actor->SetRootComponent(Mesh);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->RegisterComponent();
        int32 Section=0;
        auto Add=[&](const FString& Finish,const Surface& Skin){
            TArray<FVector> V=Skin.V;
            for(auto& Point:V) Point-=Part.Pivot;
            Mesh->CreateMeshSection_LinearColor(Section,V,Skin.Triangles,Skin.N,Skin.UV,TArray<FLinearColor>(),Skin.Tangents,false);
            auto* Skinned=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Dream/M_%s.M_%s"),*Finish,*Finish));
            if(!Skinned) UE_LOG(LogTemp,Error,TEXT("SCENE: missing finish %s"),*Finish);
            Mesh->SetMaterial(Section++,Skinned);
        };
        for(const auto& It:Part.Skin) Add(It.Key,It.Value);
        if(SceneParts.IsEmpty()){
            // The playing surface lies exactly on the hidden felt.
            Surface Cloth;
            Relics::FModel::Quad(Cloth,{-13,-19,0},{13,-19,0},{13,19,0},{-13,19,0},FVector::UpVector);
            Add(Set.Cloth,Cloth);
        }
        Mesh->SetWorldLocation(Part.Pivot);
        SceneActors.Add(Actor);
        SceneParts.Add({Mesh,Part.Axis,Part.Degrees,Part.Period,Part.Phase,Part.bSpin,Part.Name,Part.Pivot});
    }
    for(const auto& Lamp:Set.Lamps){
        auto* Actor=GetWorld()->SpawnActor<AActor>();
        UPointLightComponent* Light=Lamp.Cone>0?NewObject<USpotLightComponent>(Actor):NewObject<UPointLightComponent>(Actor);
        Actor->SetRootComponent(Light);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(Lamp.Candela);
        Light->SetAttenuationRadius(Lamp.Radius);
        Light->SetLightColor(Lamp.Color);
        Light->SetSourceRadius(Lamp.Size);
        Light->SetCastShadows(Lamp.bShadow);
        Light->SetVolumetricScatteringIntensity(Lamp.Haze);
        // A wide source is only a fill. It must not appear in a mirror.
        if(Lamp.Size>=18 && Lamp.Cone<=0) Light->SetSpecularScale(0.f);
        if(auto* Spot=Cast<USpotLightComponent>(Light)){
            Spot->SetOuterConeAngle(Lamp.Cone);
            Spot->SetInnerConeAngle(Lamp.Cone*.55f);
        }
        Light->RegisterComponent();
        Light->SetWorldLocationAndRotation(Lamp.At,(Lamp.Aim-Lamp.At).Rotation());
        SceneActors.Add(Actor);
        SceneLamps.Add({Light,Lamp.Candela,Lamp.Flicker});
    }
    UE_LOG(LogTemp,Display,TEXT("SCENE: site=%d layer=%d parts=%d lamps=%d vertices=%d ms=%.0f"),
        int32(Key.Site),Key.Layer,SceneParts.Num(),SceneLamps.Num(),Set.Vertices(),1000*(FPlatformTime::Seconds()-Began));
}

// The opening shot starts low, facing the opponent's side, and settles into
// the fixed play view. It delays every combat clock by exactly its length.
void AAfterHoursMode::OpenScene()
{
    static const bool Check=FParse::Param(FCommandLine::Get(),TEXT("FloorCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("SceneShots")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("OpeningCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("FlowCheck"));
    if(Check && !bStoryCheck) return;
    Opening=0;
    PoseCamera();
}

void AAfterHoursMode::PoseCamera()
{
    static const FVector Home(-17.4,0,57.68);
    static const FQuat Down=FRotator(-74,0,0).Quaternion();
    if(Opening<0){
        // Loading another page of this room must not reset the view first.
        FSceneKey Loaded;
        if(RoomView.bInside && SceneFor(Floor.Route,Loaded) && Loaded==Scene) return;
        Cam->SetActorLocationAndRotation(Home,Down);
        return;
    }
    const double T=StoryView.bApproach && Opening<.42f?1.-Opening/.42:
        FMath::Clamp((Opening-OpeningHold)/(OpeningSpan-OpeningHold),0.f,1.f);
    const double E=T*T*T*(T*(T*6-15)+10);
    // A slow push while the shot is held keeps it from reading as a still.
    const FVector From=SceneEye+(SceneLook-SceneEye).GetSafeNormal()*(4.*FMath::Min(1.f,Opening/OpeningSpan));
    // A rival with hands is met at its own height first, then from above.
    if(HandsOn() && !(StoryView.bApproach && Opening<.42f)){
        int32 W=0,H=0;
        if(const auto* PC=GetWorld()->GetFirstPlayerController()) PC->GetViewportSize(W,H);
        const double Aspect=H?double(W)/H:16./9;
        const float Run=FMath::Clamp((Opening-OpeningHold)/(OpeningSpan-OpeningHold),0.f,1.f);
        const auto Seat=WatchView(EWatchView::Seat,Aspect), Look=WatchView(EWatchView::Look,Aspect);
        const bool Rising=Run>=.56f;
        const double U=FMath::Clamp(Rising?(Run-.56)/.44:Run/.56,0.,1.);
        const double S=U*U*U*(U*(U*6-15)+10);
        const FTransform A=Rising?Seat.Eye:FTransform((SceneLook-From).ToOrientationQuat(),From);
        const FTransform& B=Rising?Look.Eye:Seat.Eye;
        Cam->SetActorLocationAndRotation(FMath::Lerp(A.GetLocation(),B.GetLocation(),S),
            FQuat::Slerp(A.GetRotation(),B.GetRotation(),S));
        const double Slope=FMath::Lerp(Rising?Seat.VerticalSlope:Look.VerticalSlope,Rising?Look.VerticalSlope:Seat.VerticalSlope,S);
        Cam->GetCameraComponent()->SetFieldOfView(2*FMath::RadiansToDegrees(FMath::Atan(Aspect*Slope)));
        return;
    }
    FVector At=FMath::Lerp(From,Home,E);
    At.Z+=9.*FMath::Sin(E*UE_DOUBLE_PI);
    Cam->SetActorLocationAndRotation(At,FQuat::Slerp((SceneLook-From).ToOrientationQuat(),Down,E));
}

void AAfterHoursMode::TickScene(float Dt)
{
    SceneClock+=Dt;
    for(const auto& Part:SceneParts) if(Part.Degrees!=0){
        const double Turn=Part.bSpin?360.*FMath::Frac(SceneClock/Part.Period):
            Part.Degrees*FMath::Sin(2*UE_DOUBLE_PI*(SceneClock/Part.Period+Part.Phase));
        Part.Mesh->SetWorldRotation(FQuat(Part.Axis,FMath::DegreesToRadians(Turn)));
    }
    for(const auto& Lamp:SceneLamps) if(Lamp.Flicker>0){
        const float N=.6f*FMath::Sin(SceneClock*8.3f+Lamp.Candela*40)+.4f*FMath::Sin(SceneClock*16.5f);
        Lamp.Light->SetIntensity(Lamp.Candela*(1+Lamp.Flicker*N));
    }
}

void AAfterHoursMode::SyncScene()
{
    if(StoryView.Busy()) return;
    FSceneKey Key;
    if(Floor.bSelecting) SetScene(Key);
    else if(SceneFor(Floor.Route,Key)) SetScene(Key);
}

// -FloorCheck -SceneShots visits every room stop or the two combat views.
// -SceneFrom= and -SceneTo= split the site list.
void AAfterHoursMode::SceneShots()
{
    struct FStop { ESite Site; int32 Layer; };
    static const TArray<FStop> Stops=[]{
        TArray<FStop> Out={{ESite::Pool,1}};
        for(int32 I=int32(ESite::Bell);I<=int32(ESite::Empty);++I) Out.Add({ESite(I),1+(I-int32(ESite::Bell))/3});
        for(int32 I=int32(ESite::Watch);I<=int32(ESite::Twins);++I) for(int32 L=1;L<=3;++L) Out.Add({ESite(I),L});
        for(int32 I=int32(ESite::Hatch);I<=int32(ESite::Lounge);++I) Out.Add({ESite(I),1});
        for(int32 I=0;I<9;++I) Out.Add({ESite(int32(ESite::Sweeper)+I),1+(I<6?I/2:I-6)});
        return Out;
    }();
    auto Shot=[&](const TCHAR* View){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Scene%02d_%d_%s.png"),int32(Stops[SceneStop].Site),Stops[SceneStop].Layer,View),false,false);
    };
    if(SceneStop==INDEX_NONE){
        if(Time<1.f) return;
        SceneStop=0;
        FParse::Value(FCommandLine::Get(),TEXT("SceneFrom="),SceneStop);
        SceneStep=0;
    }
    int32 To=Stops.Num();
    FParse::Value(FCommandLine::Get(),TEXT("SceneTo="),To);
    if(SceneStop>=FMath::Min(To,Stops.Num())){
        UE_LOG(LogTemp,Display,TEXT("SCENE: shots complete"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(SceneStep==0){
        SetScene({Stops[SceneStop].Site,Stops[SceneStop].Layer});
#if WITH_EDITOR
        // A first look in the editor would show the grey stand-in material.
        if(GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
        if(RoomView.Eyes.Num()){
            Opening=0; // hide the normal HUD during the tour
            Cam->SetActorLocationAndRotation(RoomView.Eyes[0],RoomView.Angles[0]);
            SceneAt=Time; SceneStep=10;
            return;
        }
        Opening=OpeningHold*.6f;
        PoseCamera();
        SceneAt=Time; SceneStep=1;
    }else if(SceneStep==1 && Time-SceneAt>.75f){
        Shot(TEXT("Open")); SceneAt=Time; SceneStep=2;
    }else if(SceneStep==2 && Time-SceneAt>.12f){
        Opening=-1; PoseCamera(); SceneAt=Time; SceneStep=3;
    }else if(SceneStep==3 && Time-SceneAt>.75f){
        Shot(TEXT("Play")); SceneAt=Time; SceneStep=4;
    }else if(SceneStep==4 && Time-SceneAt>.12f){
        const int32 Site=int32(Stops[SceneStop].Site), Late=Site-int32(ESite::Sweeper);
        if(Site>=int32(ESite::Bell) && Site<=int32(ESite::Empty)){
            // A boss shows its page, where a changing print is explained.
            Floor.Route.Enemy=FFloorRoute::BossClass;
            Floor.Route.BossId=Site-int32(ESite::Bell);
            Floor.Route.Layer=Stops[SceneStop].Layer;
            bHelp=true;
            SceneAt=Time; SceneStep=7;
            return;
        }
        if(Late<0){++SceneStop; SceneStep=0; return;}
        // Whoever lives here shows the dice they throw.
        Floor.Route.Enemy=FFloorRoute::FirstLate+Late;
        Floor.Route.Layer=Stops[SceneStop].Layer;
        Floor.Route.Stage=2;
        bRivalRack=true;
        PrepareRack();
        Cam->SetActorLocationAndRotation(FVector(-9.5,0,24),FRotator(-52,0,0));
        SceneAt=Time; SceneStep=5;
    }else if(SceneStep==5 && Time-SceneAt>.75f){
        Shot(TEXT("Dice")); SceneAt=Time; SceneStep=6;
    }else if(SceneStep==6 && Time-SceneAt>.12f){
        for(auto& Die:Dice) Die->SetHiddenInGame(true);
        bRivalRack=false;
        ++SceneStop; SceneStep=0;
    }else if(SceneStep==7 && Time-SceneAt>.4f){
        Shot(TEXT("Page")); SceneAt=Time; SceneStep=8;
    }else if(SceneStep==8 && Time-SceneAt>.12f){
        bHelp=false;
        ++SceneStop; SceneStep=0;
    }else if(SceneStep>=10){
        const int32 Index=(SceneStep-10)/2;
        GlideRoom(Index,GetWorld()->GetDeltaSeconds());
        if(!(SceneStep%2) && Time-SceneAt>.75f && RoomView.Remaining<.0005f){
            Shot(*FString::Printf(TEXT("Stop%d"),Index));
            ++SceneStep; SceneAt=Time;
        }else if(SceneStep%2 && Time-SceneAt>.12f){
            if(!RoomView.Eyes.IsValidIndex(Index+1)){++SceneStop;SceneStep=0;return;}
            ++SceneStep; SceneAt=Time;
        }
    }
}
