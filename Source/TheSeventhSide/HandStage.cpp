#include "RivalHandKit.h"
#include "AfterHoursMode.h"
#include "RivalDice.h"
#include "Scenery.h"
#include "TableSound.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UnrealClient.h"
#include "RHI.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#endif

using namespace DiceTable;

struct FHandShow
{
    const FHandKit* Kit=nullptr;
    FGloveRig Rig;
    FHandMind Mind;
    FHandPuppet Puppet;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UPoseableMeshComponent> Body[2], Arm[2], Glove[2], Trim[2];
    TWeakObjectPtr<UPrimitiveComponent> Token[HandTokens];
    TWeakObjectPtr<UProceduralMeshComponent> Hinge[HandTokens], Shade[2];
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Cords;
    TWeakObjectPtr<UPointLightComponent> Wick, Flame[HandTokens];
    TWeakObjectPtr<UMaterialInstanceDynamic> Ink[2];
    // What was on the table last frame, to tell when something happens.
    int32 Fight=INDEX_NONE, Rolls=0, Keeps=0, Luck=0, Taps=0, Sounds=0;
    bool bThrowing=false, bCollecting=false, bOpening=false, bShown=false, bOwnsCamera=false;
    EHandBeat Beat=EHandBeat::Think;
    float BeatAge=0, Glance=0, Landed=-10, Released=-1, HudAt=-10, ShadeAt=-10;
    float SoundAt[2]={-100,-100};
    FTransform ReleasedFrom;
    // Half health: the hands stop, tighten and go on, once, when they are next seen.
    float Brace=-1;
    FHandGoal Braced;
    // How this rival sits down, and what it sets out when it does.
    FSeatPlan Sitting;
    // The throw the hand is going through, kept after the dice have left it so
    // that it can follow through. Cover: how far it has come over the rack.
    FPour Poured;
    float Swing=0, Cover=0, SwingPower=0, SwingAim=0;
    bool bSwinging=false;
    // Cocked dice it is flicking, or a drawn one it is putting down.
    TArray<FToss> Tossing;
    float TossAge=0;
    int32 Batch=0;
    TWeakObjectPtr<UProceduralMeshComponent> Things;
    TWeakObjectPtr<UStaticMeshComponent> Modelled;
};

template<class T>
static T* Asset(const FString& Path)
{
    if(!FPackageName::DoesPackageExist(Path)) return nullptr;
    return LoadObject<T>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)),nullptr,LOAD_NoWarn|LOAD_Quiet);
}

static UMaterialInterface* Finish(const FString& Name)
{
    if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Rivals/M_")+Name)) return Mat;
    return Asset<UMaterialInterface>(TEXT("/Game/Dream/M_")+Name);
}

static void Mount(AActor* Actor,UPrimitiveComponent* Mesh)
{
    Mesh->SetupAttachment(Actor->GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->RegisterComponent();
}

static UProceduralMeshComponent* Prop(AActor* Actor,const FSet& Set)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
    Mount(Actor,Mesh);
    Mesh->SetLightingChannels(true,false,true);
    int32 Section=0;
    for(const auto& It:Set.Parts[0].Skin){
        const auto& S=It.Value;
        Mesh->CreateMeshSection_LinearColor(Section,S.V,S.Triangles,S.N,S.UV,TArray<FLinearColor>(),S.Tangents,false);
        Mesh->SetMaterial(Section++,Finish(It.Key));
    }
    return Mesh;
}

// A soft patch of shade on the wood, since the hands carry their own light
// and the room's lamps cannot shadow them.
static UProceduralMeshComponent* Blot(AActor* Actor,TWeakObjectPtr<UMaterialInstanceDynamic>& Ink)
{
    auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Rivals/M_HandShade"));
    if(!Mat) return nullptr;
    auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
    Mount(Actor,Mesh);
    Mesh->SetCastShadow(false);
    const TArray<FVector> V={{-1,-1,0},{-1,1,0},{1,1,0},{1,-1,0}};
    const TArray<FVector2D> UV={{0,0},{0,1},{1,1},{1,0}};
    const TArray<FVector> N={FVector::UpVector,FVector::UpVector,FVector::UpVector,FVector::UpVector};
    Mesh->CreateMeshSection_LinearColor(0,V,{0,1,2,0,2,3},N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
    auto* Live=UMaterialInstanceDynamic::Create(Mat,Mesh);
    Mesh->SetMaterial(0,Live);
    Ink=Live;
    return Mesh;
}

// A cast master in this rival's colour and weave.
UMaterialInterface* Dyed(UObject* Owner,const FHandInk& Ink)
{
    auto* Base=Asset<UMaterialInterface>(FString(TEXT("/Game/Rivals/M_Cast"))+Ink.Master);
    if(!Base) return nullptr;
    auto* Live=UMaterialInstanceDynamic::Create(Base,Owner);
    const bool Sleeve=FCString::Strcmp(Ink.Master,TEXT("Sleeve"))==0;
    const FString Map=Ink.Map;
    auto Picture=[&](const TCHAR* Param,const FString& Name){
        auto* T=Asset<UTexture>(TEXT("/Game/Rivals/T_")+Name);
        if(T) Live->SetTextureParameterValue(Param,T);
    };
    if(Sleeve){
        Picture(TEXT("Folds"),Map+TEXT("_N"));
        Picture(TEXT("Tone"),TEXT("Weave_T"));
    }else{
        Picture(TEXT("Normal"),Map+TEXT("_N"));
        Picture(TEXT("Tone"),Map+TEXT("_T"));
    }
    Live->SetVectorParameterValue(TEXT("Tint"),Ink.Tint);
    Live->SetScalarParameterValue(TEXT("TileU"),Ink.TileU);
    Live->SetScalarParameterValue(TEXT("TileV"),Ink.TileV);
    Live->SetScalarParameterValue(TEXT("Relief"),Ink.Relief);
    Live->SetScalarParameterValue(TEXT("Rough"),Ink.Rough);
    Live->SetScalarParameterValue(TEXT("Metal"),Ink.Metal);
    Live->SetScalarParameterValue(TEXT("Sheen"),Ink.Sheen);
    return Live;
}

// -FloorCheck -RivalBright puts the old light back, for before-and-after pictures.
bool ShownBright()
{
    static const bool Bright=FParse::Param(FCommandLine::Get(),TEXT("FloorCheck")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RivalBright"));
    return Bright;
}

static bool Dress(UWorld* World,FHandShow& H,const FHandKit& Kit)
{
    auto Get=[](const TCHAR* Name){
        return Name?Asset<USkeletalMesh>(FString(TEXT("/Game/Rivals/"))+Name):nullptr;
    };
    USkeletalMesh* Body=Get(Kit.Body), *Arm=Get(Kit.Arm), *Hand=Get(Kit.Glove(0)), *Other=Get(Kit.Glove(1));
    USkeletalMesh* Trim=Get(Kit.Trim);
    if((Kit.Body && !Body) || (Kit.Arm && !Arm) || !Hand || !Other || (Kit.Trim && !Trim) || !H.Rig.Init(Hand,Kit.Girth))
        return false;
    auto* Actor=World->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Actor);
    Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    H.Actor=Actor;
    // A slot is filled from the kit's inks or finishes. A_ L_ R_ pieces of a
    // trim belong to both hands, the left or the right; a cast mesh shows only
    // what its kit gives a colour.
    auto Wear=[&](USkeletalMesh* Mesh,int32 Side){
        auto* Piece=NewObject<UPoseableMeshComponent>(Actor);
        Piece->SetSkinnedAssetAndUpdate(Mesh);
        Piece->SetCastShadow(false);
        const auto& Slots=Mesh->GetMaterials();
        const auto& Inks=Side==1 && Kit.Other.Num()?Kit.Other:Kit.Ink;
        for(int32 I=0;I<Slots.Num();++I){
            FString Slot=Slots[I].MaterialSlotName.ToString();
            bool Worn=true;
            if(Slot.Len()>2 && Slot[1]=='_'){
                Worn=Slot[0]=='A' || (Slot[0]=='L')==(Side==0);
                Slot.RightChopInline(2);
            }
            bool Filled=false;
            for(const auto& F:Kit.Finish) if(F.Slot && Slot==F.Slot){
                Piece->SetMaterial(I,Finish(F.Material)); Filled=true;
            }
            for(const auto& Dye:Inks) if(Slot==Dye.Slot){
                Piece->SetMaterial(I,Dyed(Piece,Dye)); Filled=true;
            }
            if(!Worn || (!Filled && Kit.Ink.Num())) Piece->ShowMaterialSection(I,I,false,0);
        }
        Mount(Actor,Piece);
        // Their own light keeps both sleeves one colour in every room.
        Piece->SetLightingChannels(false,false,true);
        return Piece;
    };
    const bool Two=Kit.Form==EHandForm::TwoPeople;
    for(int32 S=0;S<2;++S){
        H.Body[S]=nullptr;
        if(!Body || (S && !Two)) continue;
        H.Body[S]=Wear(Body,S);
        if(Two) H.Body[S]->SetRelativeScale3D(FVector(1,.64,1));
    }
    for(int32 S=0;S<2;++S){
        H.Arm[S]=H.Glove[S]=H.Trim[S]=nullptr;
        H.Shade[S]=nullptr;
        if(!Kit.Has(S)) continue;
        if(Arm) H.Arm[S]=Wear(Arm,S);
        H.Glove[S]=Wear(S?Other:Hand,S);
        if(Trim) H.Trim[S]=Wear(Trim,S);
        // The gloves reach over the tray, so they have lamps of their own and
        // are left out of the shade over the far side; see ShadeFar.
        for(UPoseableMeshComponent* Piece:{H.Glove[S].Get(),H.Trim[S].Get()}) if(Piece){
            Piece->SetLightingChannels(false,true,false);
            Piece->SetRenderCustomDepth(true);
        }
        const int32 Patch=H.Glove[S]->GetMaterialIndex(TEXT("HandDarn"));
        if(S!=Kit.DarnHand && Patch!=INDEX_NONE) H.Glove[S]->ShowMaterialSection(Patch,Patch,false,0);
        H.Shade[S]=Blot(Actor,H.Ink[S]);
    }
    H.Things=nullptr;
    if(Kit.Still){
        FSet Things;
        Kit.Still(Things,Kit);
        H.Things=Prop(Actor,Things);
    }
    H.Modelled=nullptr;
    if(auto* Thing=Kit.StillMesh?Asset<UStaticMesh>(FString(TEXT("/Game/Rivals/"))+Kit.StillMesh):nullptr){
        auto* Piece=NewObject<UStaticMeshComponent>(Actor);
        Piece->SetStaticMesh(Thing);
        Piece->SetRelativeLocation(Kit.StillAt);
        Mount(Actor,Piece);
        Piece->SetLightingChannels(true,false,true);
        const auto& Slots=Thing->GetStaticMaterials();
        for(int32 I=0;I<Slots.Num();++I) for(const auto& Dye:Kit.Ink)
            if(Slots[I].MaterialSlotName==Dye.Slot) Piece->SetMaterial(I,Dyed(Piece,Dye));
        H.Modelled=Piece;
    }
    for(int32 T=0;T<HandTokens;++T){
        H.Token[T]=nullptr;
        H.Hinge[T]=nullptr;
        if(const TCHAR* Name=Kit.Token[T].Mesh){
            // A modelled thing, dressed slot by slot like the gloves.
            auto* Thing=Asset<UStaticMesh>(FString(TEXT("/Game/Rivals/"))+Name);
            if(!Thing) continue;
            auto* Piece=NewObject<UStaticMeshComponent>(Actor);
            Piece->SetStaticMesh(Thing);
            Mount(Actor,Piece);
            Piece->SetLightingChannels(true,false,true);
            const auto& Slots=Thing->GetStaticMaterials();
            for(int32 I=0;I<Slots.Num();++I) for(const auto& Dye:Kit.Ink)
                if(Slots[I].MaterialSlotName==Dye.Slot) Piece->SetMaterial(I,Dyed(Piece,Dye));
            H.Token[T]=Piece;
            continue;
        }
        if(!Kit.Token[T].Build) continue;
        FSet Main, Hinge;
        Kit.Token[T].Build(Main,Hinge);
        auto* Piece=Prop(Actor,Main);
        // A slot the room has no finish for takes the rival's own colour.
        int32 Section=0;
        for(const auto& It:Main.Parts[0].Skin){
            if(!Finish(It.Key)) for(const auto& Dye:Kit.Ink)
                if(It.Key==Dye.Slot) Piece->SetMaterial(Section,Dyed(Piece,Dye));
            ++Section;
        }
        H.Token[T]=Piece;
        bool Opens=false;
        for(const auto& It:Hinge.Parts[0].Skin) Opens|=It.Value.Triangles.Num()>0;
        if(Opens) H.Hinge[T]=Prop(Actor,Hinge);
    }
    H.Cords.Reset();
    for(const auto& Cord:Kit.Cords){
        auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
        Mount(Actor,Mesh);
        Mesh->SetLightingChannels(true,false,true);
        Mesh->SetCastShadow(false);
        Mesh->SetMaterial(0,Finish(Cord.Material));
        H.Cords.Add(Mesh);
    }
    bool Gloves=true, Rest=true;   // which of the two a lamp is for
    auto Light=[&](FVector At,FLinearColor Color,float Candela,float Radius){
        auto* L=NewObject<UPointLightComponent>(Actor);
        L->SetupAttachment(Root);
        L->SetRelativeLocation(At);
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetLightColor(Color);
        L->SetIntensity(Candela);
        L->SetAttenuationRadius(Radius);
        L->SetSourceRadius(6);
        L->SetSpecularScale(.3f);
        L->SetVolumetricScatteringIntensity(0);
        L->SetCastShadows(false);
        L->SetLightingChannels(false,Gloves,Rest);
        L->RegisterComponent();
        return L;
    };
    // Whoever sits opposite stays in the dark: a warm side light and a pale
    // fill at under a fifth, and two low ones behind that only draw the edges,
    // one cold and one the colour of a candle.
    // Empty gloves lie flat and pale, face up to every lamp, so they get less.
    if(ShownBright()){
        Light({12,-30,20},FLinearColor(1,.80f,.58f),.62f,90);
        Light({-14,14,40},FLinearColor(.86f,.92f,1),.78f,110);
        Light({36,12,24},FLinearColor(.70f,.82f,1),.55f,60);
    }else{
        // The sleeves, the coat and what lies on the table.
        Gloves=false;
        const float Dim=Kit.Flat()?.08f:.18f, Edge=Kit.Flat()?.25f:1.f;
        Light({12,-30,20},FLinearColor(1,.80f,.58f),.62f*Dim,90);
        Light({-14,14,40},FLinearColor(.86f,.92f,1),.78f*Dim,110);
        Light({48,6,19},FLinearColor(.62f,.76f,1),.75f*Edge,70);
        Light({29,-42,10},FLinearColor(1,.62f,.30f),.35f*Edge,52);
        // The gloves: each lamp stands twelve times further off than it seems
        // to, with its strength raised to match. Reaching out over the tray
        // barely changes the distance, so a hand is no brighter there than
        // where it rests.
        Gloves=true; Rest=false;
        auto Far=[&](FVector At,FLinearColor Color,float Candela,float Radius){
            const FVector Resting(24,0,3), Way=At-Resting;
            const float Reach=FMath::Square(FMath::Max(0.f,1.f-FMath::Pow(float(Way.Size())/Radius,4.f)));
            Light(Resting+Way*12,Color,Candela*Reach*144,float(Way.Size())*48);
        };
        // A paw is broad and high, and takes more of the same light.
        const bool Paw=Kit.Form==EHandForm::Paw;
        const float Lit=Kit.Flat()?.05f:Paw?.065f:.08f, Rim=Kit.Flat()?.15f:Paw?.36f:.42f;
        Far({12,-30,20},FLinearColor(1,.80f,.58f),.62f*Lit,90);
        Far({-14,14,40},FLinearColor(.86f,.92f,1),.78f*Lit,110);
        Far({48,6,19},FLinearColor(.62f,.76f,1),.75f*Rim,70);
        Far({29,-42,10},FLinearColor(1,.62f,.30f),.35f*Rim,52);
        Rest=true;
    }
    H.Wick=Kit.bLamp?Light(Kit.PropAt+FVector(0,0,2.8),FLinearColor(1,.66f,.30f),.05f,16):nullptr;
    for(int32 T=0;T<HandTokens;++T) H.Flame[T]=Kit.Token[T].Glow>0?
        Light(Kit.Token[T].At+Kit.Token[T].Flame,Kit.Token[T].Shine,Kit.Token[T].Glow,18):nullptr;
    return true;
}

bool AAfterHoursMode::HandsOn() const
{
    static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("NoRivalHands"));
    static const bool Tour=FParse::Param(FCommandLine::Get(),TEXT("SceneShots"));
    return bFloor && !Off && !Tour && !Floor.bSelecting && Floor.Route.bCombat && HandsOf(Floor.Route.Rival())!=nullptr;
}

// Each fight is sat down to once, as it begins; a loaded game finds the rival
// already there. Checks skip the wait unless they ask for it with -Seating.
void AAfterHoursMode::BeginSeat()
{
    static const bool Asked=FParse::Param(FCommandLine::Get(),TEXT("Seating"));
    Chair=FSeat();
    if((!bFloorCheck || Asked) && HandsOn()) Chair.Begin();
}

float AAfterHoursMode::HudFade() const
{
    if(!Hands.IsValid() || !HandsOn()) return 1.f;
    // The figures arrive with the first hand laid on the table, or once the
    // opening shot has settled for a rival who is already seated.
    if(Seating()) return Hands->Kit?SeatFigures(Hands->Sitting,Chair.T,*Hands->Kit):0.f;
    return FMath::SmoothStep(0.f,.5f,Time-Hands->HudAt);
}

// Darkest at the top of the picture and gone by the tray's far rail, so that the
// tray, its dice and the figures are as bright as before. The gloves across the
// table are left out of it.
void AAfterHoursMode::ShadeFar()
{
    if(!FarShade){
        auto* Shade=Asset<UMaterialInterface>(TEXT("/Game/Rivals/M_FarShade"));
        if(!Shade) return;
        FarShade=UMaterialInstanceDynamic::Create(Shade,this);
    }
    const auto* PC=GetWorld()->GetFirstPlayerController();
    int32 W=0,H=0;
    if(PC) PC->GetViewportSize(W,H);
    float Strength=0;
    FVector2D Rail;
    if(bFloor && Floor.Route.bCombat && !Floor.bSelecting && !Floor.bBag && !ShownBright() && !StoryView.Busy() &&
       Opening<0 && H>0 && PC->ProjectWorldLocationToScreen({14.8,0,1.6},Rail) && Rail.Y>1){
        Strength=.72f*(Hands.IsValid() && HandsOn()?FMath::SmoothStep(0.f,.5f,Time-Hands->ShadeAt):1.f);
        FarShade->SetScalarParameterValue(TEXT("Edge"),float(Rail.Y/H));
    }
    FarShade->SetScalarParameterValue(TEXT("Strength"),Strength);
    Cam->GetCameraComponent()->PostProcessSettings.AddBlendable(FarShade.Get(),Strength>0?1.f:0.f);
}

// Whether the present view reaches up to where the coat ends and no head begins.
bool AAfterHoursMode::SeesCollar(float Raised) const
{
    int32 W=0,H=0;
    if(const auto* PC=GetWorld()->GetFirstPlayerController()) PC->GetViewportSize(W,H);
    const double Aspect=H?double(W)/H:16./9;
    const double Slope=FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5))/Aspect;
    const FTransform View=Cam->GetActorTransform();
    for(double Y:{-19.,19.}){
        const FVector At=View.InverseTransformPosition({36+Raised*.16,Y,30+Raised});
        if(At.X>1 && At.Z<At.X*Slope) return true;
    }
    return false;
}

static bool HandShotLook();
static bool HandShotLaw(float& Since,bool& Answered);

static void Pose3(UPoseableMeshComponent* Piece,TArray<FTransform>&& Local)
{
    Piece->BoneSpaceTransforms=MoveTemp(Local);
    Piece->MarkRefreshTransformDirty();
}

// The throwing hand goes with the dice: over the rack before they are gathered,
// round them while they are held, on after they leave, and then back.
void AAfterHoursMode::FollowThrow(FHandShow& H,float Dt,bool bReady,FHandPose* Drawn)
{
    const FHandKit& Kit=*H.Kit;
    const bool Npc=NpcThrows();
    if(Npc && Pour.Mask){
        H.Poured=Pour; H.Swing=Charge; H.bSwinging=true;
        H.SwingPower=Pour.Let<0?Power:Pour.Force; H.SwingAim=Pour.Let<0?Aim:Pour.Bias;
    }else if(H.bSwinging) H.Swing+=Dt;
    if(!Npc && bHold){H.bSwinging=false; H.Cover=0;}
    H.Cover=FMath::Clamp(H.Cover+(bReady && bRivalRack?Dt/.3f:-Dt/.2f),0.f,1.f);
    const bool Two=Kit.Form==EHandForm::TwoPeople;
    // The dice still to be thrown, split as StartPour splits them.
    TArray<int32> In;
    if(H.Cover>0 && !H.bSwinging && bRivalRack)
        for(int32 I=0;I<TableCount();++I) if(!Keeps.Contains(I)) In.Add(I);
    In.Sort([&](int32 A,int32 B){return Dice[A]->GetComponentLocation().Y<Dice[B]->GetComponentLocation().Y;});
    const int32 Split=Two?(In.Num()+1)/2:In.Num();
    bool Busy=false;
    for(int32 S=0;S<2;++S){
        if(!Kit.Has(S) || (S && !Two)) continue;
        const int32 Begin=S?Split:0, End=S?In.Num():Split;
        if(H.Cover>0 && End>Begin){
            FVector From=FVector::ZeroVector;
            for(int32 K=Begin;K<End;++K) From+=Dice[In[K]]->GetComponentLocation()/double(End-Begin);
            const EThrowStyle Style=Kit.Form==EHandForm::Paw?EThrowStyle::Rake:EThrowStyle::Cup;
            const FThrowPose Over=ThrowPose(true,End-Begin,0,.52f,0,-1,Style,From,Two?(S?4.5f:-4.5f):0);
            Drawn[S]=BlendHands(Drawn[S],ThrowHand(Kit,S,Over,0,Style),FMath::SmoothStep(0.f,1.f,H.Cover));
        }
        const int32 Count=H.Poured.Count[S];
        if(!H.bSwinging || !Count) continue;
        const float Last=H.Poured.Let<0?H.Swing:ThrowOut(Count-1,Count,H.Poured.Let);
        const float Weight=1.f-FMath::SmoothStep(.1f,.42f,H.Swing-Last);
        if(Weight<=0) continue;
        Busy=true;
        const FThrowPose Pose=H.Poured.Pose(true,S,H.Swing,H.SwingPower,H.SwingAim);
        Drawn[S]=BlendHands(Drawn[S],ThrowHand(Kit,S,Pose,FMath::SmoothStep(0.f,ThrowTime::Scoop,H.Swing),H.Poured.Style),Weight);
        // It goes home over the dice it has just let go.
        Drawn[S].Wrist.AddToTranslation({0,0,4.*FMath::Sin(UE_PI*(1.f-Weight))});
    }
    if(H.bSwinging && !Busy) H.bSwinging=false;

    // A cocked die of its own is flicked, a drawn one put down.
    if(Npc && TossBatch!=H.Batch && !Tosses.IsEmpty()){H.Batch=TossBatch; H.Tossing=Tosses; H.TossAge=TossAge;}
    // The dice are moved after the hands in a tick.
    else if(!H.Tossing.IsEmpty()) H.TossAge=Npc && TossBatch==H.Batch && !Tosses.IsEmpty()?TossAge+Dt:H.TossAge+Dt;
    if(H.Tossing.IsEmpty()) return;
    const float Away=TossAway(H.Tossing,H.TossAge);
    if(Away>=1 && H.TossAge>H.Tossing.Last().At){H.Tossing.Reset(); return;}
    // Whichever of two sits nearer sees to it.
    const int32 S=Two && H.Tossing[0].To.Y>0?1:0;
    Drawn[S]=BlendHands(Drawn[S],TossHand(Kit,S,H.Rig,H.Tossing,H.TossAge,-1),1.f-Away);
}

void AAfterHoursMode::TickHands(float Dt)
{
    using K=EHandBeat;
    const bool Wanted=HandsOn();
    if(!Wanted && !Hands.IsValid()) return;
    if(!Hands.IsValid()) Hands=MakeShared<FHandShow>();
    FHandShow& H=*Hands;
    const auto& R=Floor.Route;
    if(Wanted){
        const FHandKit* Kit=HandsOf(R.Rival());
        if(H.Kit!=Kit || !H.Actor.IsValid()){
            if(H.Actor.IsValid()) H.Actor->Destroy();
            H.Kit=Kit;
            H.bShown=true;
            if(!Dress(GetWorld(),H,*Kit)){H.Kit=nullptr; Chair.Skip(); return;}
            UE_LOG(LogTemp,Display,TEXT("HANDS: rival %d seated"),R.Rival());
            H.Fight=INDEX_NONE;
#if WITH_EDITOR
            if(bFloorCheck){
                FAssetCompilingManager::Get().FinishAllCompilation();
                if(GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
            }
#endif
        }
        if(H.Fight!=R.Fights){
            H.Fight=R.Fights;
            // Its own stream. FMath's belongs to the dice.
            H.Mind.Begin(HashCombine(GetTypeHash(Floor.Seed),GetTypeHash(R.Fights*131+R.Nodes)),*H.Kit);
            H.Puppet.Reset(*H.Kit);
            H.Beat=K::Think; H.Rolls=Duel.Rolls; H.Keeps=0; H.Taps=0;
            H.Brace=-1;
            H.Glance=Duel.Step==EStep::Player?0.f:1.f;
            H.Released=-1;
        }
        const int32 Rank=R.Enemy==FFloorRoute::BossClass?2:FFloorRoute::IsElite(R.Enemy)?1:0;
        H.Sitting=SeatPlan(R.Rival(),Rank,*H.Kit);
    }

    const bool Boss=R.Enemy==FFloorRoute::BossClass;
    if(Boss && Wanted && StoryView.Shot.On() && StoryView.Shot.Kind==EShot::Half){H.Brace=0; H.Braced=H.Mind.Goal();}

    const bool Opened=Opening>=0;
    if(H.bOpening && !Opened) H.HudAt=H.ShadeAt=Time;
    // Whoever is sitting down has its own time for the figures; see HudFade.
    if(Chair.Sitting()) H.HudAt=-10;
    H.bOpening=Opened;

    const bool Away=!Wanted || !H.Actor.IsValid() || StoryView.Busy() || StoryView.bCard || Floor.bBag ||
        Duel.Step==EStep::End || R.bEnded || Floor.Screen()!=EDesk::None;
    // Coming into a fight the camera passes the seat first; see PoseCamera.
    const bool Approach=Opened && StoryView.bApproach && Opening<.42f;
    const float OpenT=Opened?FMath::Clamp((Opening-OpeningHold)/(OpeningSpan-OpeningHold),0.f,1.f):1.f;
    // The rival leans in the last few centimetres, never far enough for the hem
    // to leave the table's edge. Until the camera has come down past the collar
    // there is nobody to see.
    const float Lean=Opened?9.f*(1.f-FMath::SmoothStep(.34f,.62f,OpenT)):0.f;
    // With the seat still empty, nothing of it is drawn until the camera rests.
    const bool Shown=!Away && !(Opened && (Approach || OpenT<.30f || SeesCollar(Lean))) && !Chair.Hidden(CameraMoving());
    if(Shown && !H.bShown && Chair.Sitting())
        UE_LOG(LogTemp,Display,TEXT("SEAT: rival %d shown at %.3f opening=%.2f into=%.3f"),R.Rival(),Time,Opening,Chair.T);
    if(H.Actor.IsValid() && H.bShown!=Shown){
        H.Actor->SetActorHiddenInGame(!Shown);
        H.bShown=Shown;
    }

    if(Away){
        // Turn the head back to the usual view. Rooms and cards own it after.
        if(H.bOwnsCamera){
            if(H.Released<0){H.Released=Time; H.ReleasedFrom=Cam->GetActorTransform();}
            if(Opened || StoryView.Busy() || RoomView.bInside || !bFloor) H.bOwnsCamera=false;
            else{
                const float U=FMath::SmoothStep(0.f,.45f,Time-H.Released);
                const FVector Home(-17.4,0,57.68);
                Cam->SetActorLocationAndRotation(FMath::Lerp(H.ReleasedFrom.GetLocation(),Home,double(U)),
                    FQuat::Slerp(H.ReleasedFrom.GetRotation(),FRotator(-74,0,0).Quaternion(),U));
                if(U>=1) H.bOwnsCamera=false;
            }
        }
        HandCapture();
        return;
    }
    H.Released=-1;

    const bool Frozen=Floor.bPaused || Floor.Lesson.Active() || bHelp || Floor.bGear || R.PendingGear>=0 || Floor.View.Slot>=0;
    if(Frozen) Dt=0;

    // Sitting down runs only while it can be seen and the camera is at rest.
    const float Sat=Chair.T;
    const bool Sitting=Chair.Sitting();
    Chair.Advance(Dt,CameraMoving(),H.Sitting);
    if(Sitting && !Chair.Sitting()){
        UE_LOG(LogTemp,Display,TEXT("SEAT: rival %d seated at %.3f"),R.Rival(),Time);
    }else if(Sitting && Sat==0 && Chair.T>0){
        UE_LOG(LogTemp,Display,TEXT("SEAT: rival %d coming at %.3f"),R.Rival(),Time);
    }
    const FSeatFrame Arriving=SeatAt(H.Sitting,Chair.T,*H.Kit);
    // A soft knock as each hand, or the lamp, meets the wood.
    if(Sitting && !CameraMoving()){
        const float Now=Chair.Sitting()?Chair.T:H.Sitting.Length();
        auto Met=[&](float Part){
            const float When=FSeatPlan::Settle+Part*H.Sitting.Sit;
            return Sat<When && Now>=When;
        };
        for(int32 S=0;S<2;++S) if(H.Kit->Has(S) && !H.Sitting.bSlide && S!=H.Sitting.LampHand && Met(H.Sitting.Hand[S].Y))
            PlayClip(Sound::KnockFelt+(H.Sounds++)%Sound::Takes,.04f,.94f+.05f*S);
        if(H.Sitting.LampHand!=INDEX_NONE && Met(H.Sitting.Things.Y))
            PlayClip(Sound::KnockFelt+(H.Sounds++)%Sound::Takes,.05f,1.12f);
    }

    // Which part of the turn this is.
    const float Left=NextStep-Time;
    const bool Theirs=Duel.Step==EStep::Opening || Duel.Step==EStep::Npc || Duel.Step==EStep::Decide;
    FHandClock Clock;
    Clock.Count=R.EnemyDice();
    float Age=0;
    if(!Opened){
        if(bCollectNpc){
            if(Left>FCombatTiming::Collect){Clock.Beat=K::Shown; Clock.T=FCombatTiming::Intent-Left;}
            else{Clock.Beat=K::Collect; Clock.T=1.f-Left/FCombatTiming::Collect;}
        }else if(Duel.Step==EStep::Opening){
            if(Left<=.34f) Clock.Beat=K::Ready;
        }else if(Theirs){
            if(bHold){Clock.Beat=K::Push; Clock.T=Charge/ThrowTime::Raise;}
            else if(bRolling){Clock.Beat=K::Follow; Clock.T=Elapsed;}
            else if(Duel.Step==EStep::Decide){Clock.Beat=K::Tap; Clock.T=FCombatTiming::RivalAgain-Left;}
            else Clock.Beat=K::Ready;
        }else if(Duel.Step==EStep::Reveal){
            Clock.Beat=K::Watch;
        }else if(Duel.Step==EStep::Score){
            Age=Floor.ScoreSpan()-Left;
            const auto Weight=Sound::WeightOf(Floor.Hit,R.MaxEnemyHP,R.EnemyHP);
            const bool Guarded=Weight==Sound::EWeight::None && Floor.Strike.Absorbed>0;
            if(!R.EnemyHP){Clock.Beat=K::LetGo; Clock.T=Age;}
            else if(Age<.35f){
                Clock.Beat=Guarded || Weight!=Sound::EWeight::None?K::Hit:K::Watch;
                Clock.T=Age; Clock.Weight=int32(Weight); Clock.bGuarded=Guarded;
            }else if(Floor.Strike.bAnswered && Age>=.4f && Age<.66f){Clock.Beat=K::Answer; Clock.T=Age;}
        }
    }

    // The chase gives no cue while it holds, so its sign is the reply itself:
    // the paw comes up as the player's blow ends and lands with the sound at
    // .54 s. Broken, the cue below plays the miss instead.
    if(Floor.Law()==ERivalLaw::Chase && Floor.Result.bLaw && !Floor.Result.bAnswered && Floor.Strike.bAnswered &&
        !Opened && R.EnemyHP>0 && H.Kit->Sign && Age>=.35f && Age<.8f){
        Clock.Beat=K::Law; Clock.T=Age-.2f; Clock.bAnswered=false;
    }

    // Its rule is being shown: answer with its own sign for the length of the cue.
    if(const auto* Cue=Floor.Cue(); Cue && !Opened && Cue->Kind==FProcCue::Law && H.Kit->Sign && R.EnemyHP>0){
        Clock.Beat=K::Law;
        Clock.T=FMath::Max(0.f,Time-Floor.CueStart-Floor.CueTime(Floor.CueIndex));
        Clock.bAnswered=Floor.Result.bAnswered;
    }
    if(float At=0; bFloorCheck && HandShotLaw(At,Clock.bAnswered)){Clock.Beat=K::Law; Clock.T=Time-At;}

    // The rival's own roll, as soon as it is known.
    if(bCollectNpc && !H.bCollecting && Duel.NpcHand.Num()){
        int32 Pips=0;
        for(int32 V:Duel.NpcHand) Pips+=V;
        const float Mean=float(Pips)/Duel.NpcHand.Num();
        H.Luck=Mean>=4.1f?1:Mean<=2.8f?-1:0;
    }
    H.bCollecting=bCollectNpc;
    Clock.Luck=H.Luck;

    // What the player has just done.
    const bool Mine=Duel.Step==EStep::Player && !bCollectNpc;
    const bool Throwing=Mine && (bHold || bRolling);
    int32 Mask=0;
    for(int32 I:Keeps) Mask|=1<<I;
    if(Mine && Clock.Beat==K::Think){
        if(Throwing && !H.bThrowing) H.Mind.Notice({Duel.Rolls?FTableEvent::Rerolled:FTableEvent::Threw,0},*H.Kit);
        else if(!Throwing && !bDrawing && Sum && Duel.Rolls>H.Rolls){
            int32 Same[16]={}, Best=0;
            for(int32 V:Values) if(V>0 && V<16) Best=FMath::Max(Best,++Same[V]);
            H.Mind.Notice({FTableEvent::Landed,Best},*H.Kit);
            H.Landed=Time;
        }else if(!Throwing && Sum && Mask!=H.Keeps) H.Mind.Notice({FTableEvent::Kept,0},*H.Kit);
    }
    H.bThrowing=Throwing;
    if(!Mine) H.Rolls=0;
    else if(!Throwing && !bDrawing && Sum) H.Rolls=Duel.Rolls;
    H.Keeps=Mask;

    if(Clock.Beat!=H.Beat){
        if(H.Beat==K::Think) H.Mind.Drop();
        H.Beat=Clock.Beat;
        H.BeatAge=0;
    }
    const float Before=H.BeatAge;
    H.BeatAge+=Dt;

    FHandGoal Goal;
    int32 Taps=H.Taps;
    H.Mind.bStirred=Boss && R.EnemyHP*2<=R.MaxEnemyHP;
    // Half health: held still, then drawn tight. The rival may already be
    // throwing when the scene hands back, so the throw keeps its own path and
    // only the grip tightens over it.
    const bool Bracing=H.Brace>=0, Held=Bracing && Clock.Beat==K::Think;
    if(Held){
        Goal=H.Braced;
        Goal.Stiff=1.8f;
        Taps=H.Mind.Goal().Taps;
    }else if(Clock.Beat==K::Think){
        FTableView View;
        View.bBusy=bDragPending || bHold || Floor.DiePress.Slot>=0 || (Mine && Hover!=INDEX_NONE);
        View.bQuiet=Time-H.Landed<.8f || Duel.Step==EStep::Score;
        View.RivalHP=float(R.EnemyHP)/FMath::Max(1,R.MaxEnemyHP);
        View.PlayerHP=float(R.HP)/90.f;
        if(!Opened && !Chair.Sitting()) H.Mind.Tick(Dt,*H.Kit,View,H.Rig);
        Goal=H.Mind.Goal();
        Taps=Goal.Taps;
    }else{
        Goal=HandsAt(Clock,*H.Kit,H.Rig);
        if(Goal.Taps && Before<.12f && H.BeatAge>=.12f) ++Taps;
        else Taps=H.Mind.Goal().Taps;
    }
    if(Bracing){
        H.Brace+=Dt;
        const float Tight=FMath::SmoothStep(.35f,.6f,H.Brace)*(1.f-FMath::SmoothStep(1.05f,1.35f,H.Brace));
        for(auto& Hand:Goal.Hand){
            if(H.Kit->Flat()) Hand.At.X+=.8*Tight;
            else{
                for(float& V:Hand.Curl) V=FMath::Min(1.f,V+.45f*Tight);
                Hand.At.Z+=.5*Tight;
            }
        }
        if(H.Brace>=1.35f){H.Brace=-1; H.Mind.Drop();}
    }
    if(!Opened && !bCollectNpc && (Duel.Step==EStep::Player || Duel.Step==EStep::Reveal || Duel.Step==EStep::Score))
        Goal.Eye=HandCamera(FMath::SmoothStep(0.f,1.f,H.Glance)).GetLocation();
    const FHandFrame& Frame=H.Puppet.Step(Dt,Goal,*H.Kit,H.Rig);

    // A soft sound for a tap or a set-down, twice in ten seconds at most.
    if(Taps>H.Taps && Time-H.SoundAt[H.Sounds%2]>10.f){
        H.SoundAt[H.Sounds%2]=Time;
        PlayClip(Sound::KnockFelt+H.Sounds%Sound::Takes,.035f,1.06f);
        ++H.Sounds;
    }
    H.Taps=Taps;

    // One look up per round: it rises with the blows and comes back while the
    // rival gathers its dice.
    const bool Follow=R.EnemyHP>0 && (Floor.Gate>=0 || (Floor.bDebt && !Floor.bSecond));
    float Want=H.Glance;
    if(Theirs || bCollectNpc) Want=1;
    else if(Duel.Step==EStep::Player || Duel.Step==EStep::Reveal) Want=0;
    else if(Duel.Step==EStep::Score && !Follow && Floor.Grown.IsEmpty() && Floor.Copied<0) Want=1;
    H.Glance=FMath::FInterpConstantTo(H.Glance,Want,Dt,1.f/.34f);
    float Glance=FMath::SmoothStep(0.f,1.f,H.Glance);
    if(bCollectNpc && Left<.5f){
        Glance=FMath::SmoothStep(0.f,.5f,Left);
        H.Glance=Glance;
    }
    if(Mine){Glance=0; H.Glance=0;}
    if(bFloorCheck && HandShotLook()) Glance=1;
    if(!Opened){
        Cam->SetActorTransform(HandCamera(Glance));
        H.bOwnsCamera=true;
    }else H.bOwnsCamera=false;

    // Sitting down, and drawing back from the table when beaten. Coming in, the
    // hands land first, by the time the camera lingers at the seat, and the
    // coat settles behind them with its hem below the table all the way.
    float Lift=0, Coat=Lean;
    if(Opened) Lift=14.f*(1.f-FMath::SmoothStep(.30f,.56f,OpenT));
    // Hands and coat leave together, back into the dark behind the table.
    const float Gone=Clock.Beat==K::LetGo?FMath::SmoothStep(.5f,1.45f,Age):0.f;
    const FVector Back(30.f*Gone,0,9.f*Gone), Up=FVector(0,0,Lift)+Back;

    const bool Two=H.Kit->Form==EHandForm::TwoPeople;
    for(int32 S=0;S<2;++S) if(H.Body[S].IsValid())
        H.Body[S]->SetRelativeLocation(Frame.Body+Back+Arriving.Body[S]+FVector(Coat*.16f,Two?(S?11.f:-11.f):0.f,Coat));
    // Where each piece is drawn: where the puppet has it, less what is still on
    // its way to the table.
    FHandPose Drawn[2]={SeatPose(Frame.Hand[0],Arriving,0),SeatPose(Frame.Hand[1],Arriving,1)};
    const bool Reaching=Clock.Beat==K::Ready || (Clock.Beat==K::Tap && Left<.2f);
    FollowThrow(H,Dt,Reaching && !Opened && !Chair.Sitting(),Drawn);
    FTransform Lying[HandTokens];
    for(int32 T=0;T<HandTokens;++T){
        Lying[T]=Frame.Token[T];
        Lying[T].AddToTranslation(Arriving.Token[T]);
    }
    if(H.Things.IsValid()) H.Things->SetRelativeLocation(Arriving.Things);
    if(H.Modelled.IsValid()) H.Modelled->SetRelativeLocation(H.Kit->StillAt+Arriving.Things);
    for(int32 S=0;S<2;++S){
        if(!H.Glove[S].IsValid()) continue;
        const FHandPose& Pose=Drawn[S];
        TArray<FTransform> Local;
        if(H.Arm[S].IsValid()){
            if(FitSleeve(Cast<USkeletalMesh>(H.Arm[S]->GetSkinnedAsset()),WatchArm(Pose,S,Frame.Body+Arriving.Body[S]),Local,H.Kit->SleeveRest))
                Pose3(H.Arm[S].Get(),MoveTemp(Local));
            H.Arm[S]->SetRelativeLocation(Up);
        }
        FTransform Place=Pose.Wrist;
        Place.MultiplyScale3D({1,-1,1});
        Place.AddToTranslation(Up);
        H.Glove[S]->SetRelativeTransform(Place);
        if(H.Trim[S].IsValid()) H.Trim[S]->SetRelativeTransform(Place);
        if(H.Rig.Fit(Pose,Local)){
            if(H.Trim[S].IsValid()){
                TArray<FTransform> Same=Local;
                Pose3(H.Trim[S].Get(),MoveTemp(Same));
            }
            Pose3(H.Glove[S].Get(),MoveTemp(Local));
        }
        if(H.Shade[S].IsValid() && H.Ink[S].IsValid()){
            const FVector Wrist=Pose.Wrist.GetLocation(), Middle=Pose.Wrist.TransformPosition({0,11,0});
            const FVector Centre=FMath::Lerp(Wrist,Middle,.46);
            const double Length=FVector::Dist2D(Wrist,Middle);
            const float Near=1.f-FMath::SmoothStep(1.5f,11.f,float(Centre.Z));
            H.Shade[S]->SetRelativeLocation({Centre.X,Centre.Y,-.985});
            H.Shade[S]->SetRelativeRotation(FRotator(0,(Middle-Wrist).Rotation().Yaw,0));
            H.Shade[S]->SetRelativeScale3D({Length*.72+4.,6.4,1});
            H.Ink[S]->SetScalarParameterValue(TEXT("Strength"),.74f*Near*(1.f-FMath::Min(1.f,Lift/6.f+2.f*Gone)));
        }
    }
    for(int32 T=0;T<HandTokens;++T){
        const FHandToken& Token=H.Kit->Token[T];
        if(H.Token[T].IsValid()) H.Token[T]->SetRelativeTransform(FTransform(-Token.Middle)*Lying[T]);
        if(H.Hinge[T].IsValid()) H.Hinge[T]->SetRelativeTransform(FTransform(FRotator(0,Frame.Open[T],0))*Lying[T]);
        if(H.Flame[T].IsValid()){
            H.Flame[T]->SetRelativeLocation(Lying[T].TransformPosition(Token.Flame));
            H.Flame[T]->SetIntensity(Token.Glow*(1.f+.16f*FMath::Sin(Time*13.f+T)));
        }
    }
    // Cords hang between what they join.
    for(int32 C=0;C<H.Cords.Num() && C<H.Kit->Cords.Num();++C){
        const FHandCord& Cord=H.Kit->Cords[C];
        auto End=[&](int32 Code,const FVector& Fixed){
            if(Code==1 || Code==2){
                const FHandPose& P=Drawn[Code-1];
                return P.Wrist.TransformPosition(H.Rig.Pinch(P.Curl,P.Spread))+Up;
            }
            if(Code==3 || Code==4) return Drawn[Code-3].Wrist.GetLocation()+Up;
            if(Code==5 || Code==6) return Lying[Code-5].GetLocation();
            return Fixed+Arriving.Things;
        };
        const FVector A=End(Cord.A,Cord.PointA), B=End(Cord.B,Cord.PointB);
        constexpr int32 Steps=16, Sides=5;
        TArray<FVector> V,N;
        TArray<int32> Tri;
        for(int32 I=0;I<=Steps;++I){
            const double T=double(I)/Steps;
            FVector P=FMath::Lerp(A,B,T);
            P.Z=FMath::Max(P.Z-Cord.Sag*4*T*(1-T),-1.01+Cord.Radius);
            const FVector D=(B-A).GetSafeNormal(), X=D.Cross(FVector::UpVector).GetSafeNormal(), Y=D.Cross(X);
            for(int32 K=0;K<Sides;++K){
                const double At=UE_DOUBLE_PI*2*K/Sides;
                const FVector Out=X*FMath::Cos(At)+Y*FMath::Sin(At);
                V.Add(P+Out*Cord.Radius);
                N.Add(Out);
                if(I<Steps){
                    const int32 Here=I*Sides+K, Next=I*Sides+(K+1)%Sides;
                    Tri.Append({Here,Next,Here+Sides,Next,Next+Sides,Here+Sides});
                }
            }
        }
        auto* Mesh=H.Cords[C].Get();
        if(!Mesh) continue;
        if(Mesh->GetNumSections()==0) Mesh->CreateMeshSection_LinearColor(0,V,Tri,N,TArray<FVector2D>(),
            TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
        else Mesh->UpdateMeshSection_LinearColor(0,V,N,TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>());
    }
    if(H.Wick.IsValid()){
        H.Wick->SetRelativeLocation(H.Kit->PropAt+FVector(0,0,2.8)+Arriving.Things);
        H.Wick->SetIntensity(.05f+.1f*Frame.Wick+.008f*FMath::Sin(Time*11.f));
    }
    HandCapture();
}

// -FloorCheck -HandShots=idle|round|poses|perf|cast|seat|throw|mine drives a fight
// and photographs it into Saved/Screenshots/HandLive. -HandRival=N sits down with
// another opponent than the watchman. seat wants -Seating beside it. mine is the
// player's own throw as -HandHero=N, then with -HandDo=flick or draw one die
// flicked or put down.
namespace
{
    struct FHandTake
    {
        FString Mode;
        int32 Step=0, Frame=0, Tick=0, Gesture=1, Shot=0, Rival=0;
        int32 Law=0;            // 1 the rule takes, 2 the player breaks it
        float LawAt=0;
        int32 Round=0;
        double At=0, Ended=0;
        bool bFilming=false, bLook=false, bSat=false;
        TArray<float> Gpu[2], Wall[2];
        double Last=0;
    } Take;
}

static bool HandShotLook(){return Take.bLook;}
// -HandShots=skip -StoryCheck -StoryManual only sits down; the keys are then
// the player's, handled as in the game.
bool HandShotHandsOff(){return Take.Mode==TEXT("skip") && Take.bSat;}

static bool HandShotLaw(float& Since,bool& Answered)
{
    if(!Take.Law) return false;
    Since=Take.LawAt;
    Answered=Take.Law==2;
    return true;
}

static void Photograph(const FString& Name)
{
    const FString Folder=Take.Rival?Take.Mode+FString::Printf(TEXT("%02d"),Take.Rival):Take.Mode;
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/HandLive")/Folder/(Name+TEXT(".png")),false,false);
}

void AAfterHoursMode::HandCapture()
{
    if(!Take.bFilming || !Hands.IsValid()) return;
    // Every other step of a fixed 30 Hz clock: fifteen pictures a second.
    // A throw is over too quickly for that and keeps every frame.
    if(Take.Tick++%2 && Take.Mode!=TEXT("throw") && Take.Mode!=TEXT("mine")) return;
    const FHandShow& H=*Hands;
    static const TCHAR* Beats[]={TEXT("想事"),TEXT("备推"),TEXT("推骰"),TEXT("随势"),TEXT("叩框"),TEXT("看点数"),TEXT("收骰"),
        TEXT("盯骰"),TEXT("挨打"),TEXT("还手"),TEXT("松手"),TEXT("规则手势")};
    const FString Doing=!H.bShown?TEXT("未入座"):H.Beat==EHandBeat::Think?FString(FidgetName(H.Mind.Now(),H.Kit)):FString(Beats[int32(H.Beat)]);
    const FString Name=FString::Printf(TEXT("f%04d"),Take.Frame++);
    UE_LOG(LogTemp,Display,TEXT("FRAME: %s %.3f step=%d round=%d opening=%.2f glance=%.2f charge=%.3f let=%.3f held=%d |%s"),*Name,Time,
        int32(Duel.Step),Duel.Round,Opening,H.Glance,Pour.Mask?Charge:-1.f,Pour.Let,int32(FMath::CountBits(uint64(Pour.Mask))),*Doing);
    Photograph(Name);
}

void AAfterHoursMode::HandShots()
{
    auto Quit=[](){
        UE_LOG(LogTemp,Display,TEXT("HandShots: complete %d"),Take.Frame);
        FPlatformMisc::RequestExit(false);
    };
    if(Take.Mode.IsEmpty() && !FParse::Value(FCommandLine::Get(),TEXT("HandShots="),Take.Mode)) Take.Mode=TEXT("idle");
    FParse::Value(FCommandLine::Get(),TEXT("HandRival="),Take.Rival);
    if(Floor.Lesson.Active()){DismissLesson(true); return;}
    if(Time<1.f || FScreenshotRequest::IsScreenshotRequested()) return;
    if((Take.Rival || Take.Mode==TEXT("seat") || Take.Mode==TEXT("throw") || Take.Mode==TEXT("skip") ||
        Take.Mode==TEXT("mine")) && !Take.bSat){
        // Sit down across from it as the rival check does. Nothing is saved.
        auto& R=Floor.Route;
        const bool Boss=Take.Rival>=FRivalDie::FirstBoss && Take.Rival<FRivalDie::FirstLate;
        const int32 Layer=Boss?1+(Take.Rival-FRivalDie::FirstBoss)/3:
            Take.Rival<19?FMath::Max(1,1+(Take.Rival-13)/2):Take.Rival-18;
        Floor.Hero=0;
        FParse::Value(FCommandLine::Get(),TEXT("HandHero="),Floor.Hero);
        Floor.bSelecting=false;
        Floor.Menu=FFloorPlay::EMenu::Home;
        R.Start(471+Take.Rival,0,0,Layer);
        R.Fights=2; R.Wins=1;
        R.Enemy=Boss?FFloorRoute::BossClass:Take.Rival<4?Take.Rival:Take.Rival-8;
        if(Boss) R.BossId=Take.Rival-FRivalDie::FirstBoss;
        R.Turn=0;
        R.HP=90;
        R.EnemyHP=R.MaxEnemyHP=400;
        EnterFight();
        // -HandHP=N leaves it hurt, -HandRound=N starts on a later round.
        FParse::Value(FCommandLine::Get(),TEXT("HandHP="),R.EnemyHP);
        FParse::Value(FCommandLine::Get(),TEXT("HandRound="),Duel.Round);
        Floor.bLesson=false;
        Take.bSat=true;
        return;
    }
    // A filmed round that ends the fight runs on while the hands leave.
    if(Take.bFilming && !Floor.Route.bCombat){
        if(!Take.Ended) Take.Ended=Time;
        if(Time-Take.Ended>3.f) Quit();
        return;
    }
    if(Floor.Route.Rival()!=Take.Rival || !Floor.Route.bCombat){Quit(); return;}
    const bool Mine=Duel.Step==EStep::Player && !bCollectNpc && !bRolling && !bHold && !bDrawing;
    auto Next=[&](){++Take.Step; Take.At=Time;};
    if(Take.Mode==TEXT("mine")){
        // The player's own throw, held half a second, then what is asked for.
        static FString Do;
        FParse::Value(FCommandLine::Get(),TEXT("HandDo="),Do);
        const float Dt=GetWorld()->GetDeltaSeconds();
        const FVector2D Centre(800,450);
        if(bHold){MoveHand(Dt,Centre,Time-Take.At>.55f); return;}
        switch(Take.Step){
        case 0: if(Opening<0 && Mine && Time>4.f) Next(); break;
        case 1: if(Time-Take.At>.5f){Take.bFilming=Do.IsEmpty(); Gather(Centre,false); Next();} break;
        case 2: if(!bRolling && !Pour.Mask && Time-Take.At>1.f) Next(); break;
        case 3: if(Time-Take.At>.6f){
                if(Do.IsEmpty()){Quit(); break;}
                // The die nearest the middle stands in for a cocked or a drawn one.
                int32 Slot=0;
                for(int32 I=1;I<TableCount();++I)
                    if(Dice[I]->GetComponentLocation().Size2D()<Dice[Slot]->GetComponentLocation().Size2D()) Slot=I;
                Take.bFilming=true;
                QueueToss(Slot,Do==TEXT("draw"));
                Values[Slot]=0; bRolling=true; Elapsed=Still=0;
                Next();
            } break;
        case 4: if(!bRolling && Time-Take.At>.8f) Quit(); break;
        }
        if(Time-Take.At>20.f) Quit();
        return;
    }
    if(Take.Mode==TEXT("seat")){
        // The whole way in: the camera, the sitting down and the first throw.
        if(Take.Step==0){Opening=0; PoseCamera(); Take.bFilming=true; Next();}
        else if(Take.Step==1 && Mine && Sum) Next();
        else if((Take.Step==2 && Time-Take.At>1.f) || Time-Take.At>30.f) Quit();
        return;
    }
    if(Take.Mode==TEXT("round")){
        // The opening shot, the rival's turn, one of the player's and the blows.
        switch(Take.Step){
        case 0: Take.Round=Duel.Round; Opening=0; PoseCamera(); Take.bFilming=true; Next(); break;
        case 1: if(Mine && Time-Take.At>1.f) Next(); break;
        case 2: if(Time-Take.At>2.5f){FloorAction(EFloorAction::Toss); Next();} break;
        case 3: if(Mine && Sum && Time-Take.At>3.4f){Toggle(0); Next();} break;
        case 4: if(Time-Take.At>.7f){Toggle(1); Next();} break;
        case 5: if(Time-Take.At>1.4f){FloorAction(EFloorAction::Toss); Next();} break;
        case 6: if(Mine && Sum && Time-Take.At>3.f){FloorCast(); Next();} break;
        case 7: if(Mine && Duel.Round>Take.Round && Time-Take.At>2.f) Quit(); break;
        }
        if(Time-Take.At>25.f) Quit();
        return;
    }
    if(Opening>=0) return;
    if(Take.Mode==TEXT("throw")){
        // The rival's own throw, from before the gathering until the dice lie still.
        if(Take.Step==0){Take.bFilming=true; Next();}
        else if(Take.Step==1 && Pour.Mask) Next();
        else if(Take.Step==2 && !bRolling && !bHold && !Pour.Mask) Next();
        else if((Take.Step==3 && Time-Take.At>.5f) || Time-Take.At>20.f) Quit();
        return;
    }
    if(Take.Step==0){
        if(Mine && Time>4.f) Next();
        return;
    }
    if(Take.Mode==TEXT("idle")){
        if(Take.Step==1 && Time-Take.At>1.5f){Take.bFilming=true; Next();}
        else if(Take.Step==2 && Time-Take.At>20.f) Quit();
        return;
    }
    if(!Hands.IsValid() || !Hands->Actor.IsValid()) return;
    if(Take.Mode==TEXT("cast")){
        // One picture from the usual view, one with the head raised, then eight
        // moments of its own three gestures, head still raised.
        FHandShow& H=*Hands;
        static const EFidget Which[]={EFidget::OwnA,EFidget::OwnA,EFidget::OwnA,EFidget::OwnB,EFidget::OwnB,
            EFidget::OwnB,EFidget::OwnC,EFidget::OwnC};
        static const float Moment[]={.24f,.46f,.72f,.26f,.5f,.74f,.34f,.66f};
        if(Take.Step==1){H.Mind.Begin(5,*H.Kit); H.Mind.bSteady=true; H.Puppet.Reset(*H.Kit); Next();}
        else if(Take.Step==2 && Time-Take.At>4.f){Photograph(TEXT("play")); Take.bLook=true; Next();}
        else if(Take.Step==3 && Time-Take.At>1.5f){Photograph(TEXT("look")); Take.Shot=0; Next();}
        else if(Take.Step==4){
            if(!Take.Shot || Which[Take.Shot]!=Which[Take.Shot-1]){
                H.Mind.Begin(23+Take.Shot,*H.Kit);
                H.Mind.bSteady=true;
                H.Puppet.Reset(*H.Kit);
                H.Mind.Play(Which[Take.Shot],*H.Kit);
                Take.At=Time;
            }
            Next(); Take.At=Time-(Take.Shot && Which[Take.Shot]==Which[Take.Shot-1]?
                FidgetLength(Which[Take.Shot],*H.Kit)*Moment[Take.Shot-1]:0);
        }else if(Take.Step==5 && Time-Take.At>=FidgetLength(Which[Take.Shot],*H.Kit)*Moment[Take.Shot]){
            Photograph(FString::Printf(TEXT("s%d"),Take.Shot));
            UE_LOG(LogTemp,Display,TEXT("POSE: rival %d s%d |%s"),Take.Rival,Take.Shot,FidgetName(Which[Take.Shot],H.Kit));
            if(++Take.Shot==8) Next(); else Take.Step=4;
        }else if(Take.Step==6 && Time-Take.At>.3f){
            // A boss also shows its rule taking hold, and the rule broken.
            if(Take.Rival<FRivalDie::FirstBoss || Take.Rival>=FRivalDie::FirstLate){Quit(); return;}
            H.Mind.Begin(5,*H.Kit); H.Puppet.Reset(*H.Kit); Next();
        }else if(Take.Step==7 && Time-Take.At>.3f){
            Take.Law=1; Take.LawAt=Time; Next();
        }else if(Take.Step==8 && Time-Take.At>=.55f){
            Photograph(TEXT("law")); Take.Law=0; Next();
        }else if(Take.Step==9 && Time-Take.At>1.5f){
            Take.Law=2; Take.LawAt=Time; Next();
        }else if(Take.Step==10 && Time-Take.At>=.6f){
            Photograph(TEXT("broken")); Take.Law=0; Next();
        }else if(Take.Step==11 && Time-Take.At>.3f) Quit();
        return;
    }
    if(Take.Mode==TEXT("poses")){
        // Each gesture of the library at three moments, for the eye.
        FHandShow& H=*Hands;
        const float Moments[]={.27f,.5f,.72f};
        if(Take.Gesture>=int32(EFidget::Max)){Quit(); return;}
        if(Take.Step==1){
            H.Mind.Begin(11+Take.Gesture,*H.Kit);
            H.Mind.bSteady=true;
            H.Puppet.Reset(*H.Kit);
            H.Mind.Play(EFidget(Take.Gesture),*H.Kit);
            Take.Shot=0;
            Next();
        }else if(Time-Take.At>=FidgetLength(EFidget(Take.Gesture),*H.Kit)*Moments[Take.Shot]){
            Photograph(FString::Printf(TEXT("g%02d_%d"),Take.Gesture,Take.Shot));
            UE_LOG(LogTemp,Display,TEXT("POSE: g%02d_%d |%s"),Take.Gesture,Take.Shot,FidgetName(EFidget(Take.Gesture)));
            if(++Take.Shot==3){++Take.Gesture; Take.Step=1; Take.Shot=0;}
        }
        return;
    }
    if(Take.Mode==TEXT("perf")){
        // The same view with and without the hands, in alternating blocks.
        static IConsoleVariable* Cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
        if(Cap) Cap->Set(0.f,ECVF_SetByConsole);
        const int32 Block=(Take.Step-1)%2;
        const float Since=Time-Take.At;
        Hands->Actor->SetActorHiddenInGame(Block==1);
        // Wall time also carries the posing and the render thread.
        const double Stamp=FPlatformTime::Seconds();
        if(Since>.4f){
            Take.Gpu[Block].Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
            if(Take.Last>0) Take.Wall[Block].Add(float((Stamp-Take.Last)*1000));
        }
        Take.Last=Stamp;
        if(Since>1.2f){
            Next();
            if(Take.Step==17){
                for(auto& Set:Take.Gpu) Set.Sort();
                for(auto& Set:Take.Wall) Set.Sort();
                UE_LOG(LogTemp,Display,TEXT("PERF: hands frame=%.3f without=%.3f"),Take.Wall[0][Take.Wall[0].Num()/2],
                    Take.Wall[1][Take.Wall[1].Num()/2]);
                UE_LOG(LogTemp,Display,TEXT("PERF: hands gpu=%.3f without=%.3f n=%d/%d"),Take.Gpu[0][Take.Gpu[0].Num()/2],
                    Take.Gpu[1][Take.Gpu[1].Num()/2],Take.Gpu[0].Num(),Take.Gpu[1].Num());
                Hands->Actor->SetActorHiddenInGame(false);
                double Spent=0;
                for(int32 I=0;I<600;++I){
                    const double Began=FPlatformTime::Seconds();
                    TickHands(1.f/60);
                    Spent+=FPlatformTime::Seconds()-Began;
                }
                UE_LOG(LogTemp,Display,TEXT("PERF: hands game thread %.3f ms per step"),Spent*1000/600);
                Quit();
            }
        }
        return;
    }
    Quit();
}
