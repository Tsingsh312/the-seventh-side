#include "RivalHandKit.h"
#include "AfterHoursMode.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Misc/PackageName.h"

using namespace DiceTable;

// The player's right hand. It is only there while it has dice to deal with:
// it comes up from below, throws, flicks or puts one down, and goes.
namespace DiceTable
{
    const FHandKit& HeroHands(int32 Hero)
    {
        static const TArray<FHandKit> Kits=[]{
            // Held close under the room's own lamps: brighter than a rival's,
            // never than the dice. The priest's linen is pale and is toned
            // down; the other two are dark and are lifted so the cloth reads.
            float Light=.55f;
            auto Tint=[&Light](uint8 R,uint8 G,uint8 B){return (FLinearColor::FromSRGBColor(FColor(R,G,B))*Light).GetClamped();};
            TArray<FHandKit> Out;
            Out.SetNum(3);
            for(FHandKit& K:Out){
                K.Form=EHandForm::Pair;
                K.Body=K.Arm=K.Hand=nullptr;
                K.Scale=.86f;
                K.Tempo=1;
            }
            // Colours as the models were made, from Tools/modeling/heroes.json.
            Out[0].Hand=TEXT("SK_Hero00_hand");
            Out[0].Arm=TEXT("SK_Hero00_arm");
            Out[0].Ink={
                {TEXT("OldLinen"),TEXT("Cloth"),Tint(0x78,0x7D,0x79),5,5,TEXT("Weave"),1,.91f},
                {TEXT("FlaxWrap"),TEXT("Cloth"),Tint(0xA9,0x9F,0x89),7,1.4f,TEXT("Weave"),1,.93f},
                {TEXT("SmokedEdge"),TEXT("Cloth"),Tint(0x52,0x4A,0x41),5,5,TEXT("Weave"),1,.96f},
                {TEXT("Madder"),TEXT("Cloth"),Tint(0x49,0x17,0x24),4,4,TEXT("Wool"),.7f,.89f},
                {TEXT("DullGold"),TEXT("Hide"),Tint(0x84,0x64,0x3A),3,3,TEXT("Grain"),1,.61f,.6f}};
            Light=3.2f;
            Out[1].Hand=TEXT("SK_Hero01_hand");
            Out[1].Arm=TEXT("SK_Hero01_arm");
            Out[1].Ink={
                // Old hide, dull and nearly black-blue, with its own grain,
                // stitching and rubbed knuckles (captain_leather.py).
                {TEXT("BlueHide"),TEXT("Hide"),Tint(0x39,0x43,0x52),1,1,TEXT("Hero01"),1,.9f},
                {TEXT("OldCopper"),TEXT("Hide"),Tint(0xB7,0x7A,0x4B),3,3,TEXT("Grain"),1,.53f,.7f},
                {TEXT("BlueWelt"),TEXT("Hide"),Tint(0x36,0x3F,0x4B),4,4,TEXT("Grain"),.6f,.9f},
                {TEXT("Peacoat"),TEXT("Cloth"),Tint(0x18,0x23,0x38),4,4,TEXT("Wool"),1,.92f}};
            Light=3.5f;
            Out[2].Hand=TEXT("SK_Hero02_hand");
            Out[2].Arm=TEXT("SK_Hero02_arm");
            Out[2].Ink={
                // The cotton's own map is all but flat and reads as rubber in this
                // light, so it takes the room's weave.
                {TEXT("DarkCotton"),TEXT("Cloth"),Tint(0x29,0x2B,0x32),5,5,TEXT("Weave"),1.4f,.93f},
                {TEXT("InkBinding"),TEXT("Cloth"),Tint(0x30,0x31,0x38),7,1.4f,TEXT("Weave"),1,.94f},
                {TEXT("DarkroomGray"),TEXT("Cloth"),Tint(0x55,0x53,0x59),4,4,TEXT("Wool"),1,.91f}};
            return Out;
        }();
        return Kits[FMath::Clamp(Hero,0,2)];
    }
}

struct FHeroShow
{
    int32 Who=INDEX_NONE;
    FGloveRig Rig;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UPoseableMeshComponent> Glove, Arm;
    // The throw it is going through, kept after the dice have left it.
    FPour Poured;
    float Swing=0, Power=0, Aim=0, Dropped=0;
    bool bSwinging=false;
    TArray<FToss> Tossing;
    float TossAge=0;
    double TossYaw=0;
    int32 Batch=0;
};

static bool Put(UWorld* World,FHeroShow& H,const FHandKit& Kit)
{
    auto Get=[](const TCHAR* Name){
        const FString Path=FString(TEXT("/Game/Rivals/"))+Name;
        return FPackageName::DoesPackageExist(Path)?LoadObject<USkeletalMesh>(nullptr,*(Path+TEXT(".")+Name)):nullptr;
    };
    USkeletalMesh* Hand=Get(Kit.Hand), *Arm=Get(Kit.Arm);
    if(!Hand || !Arm || !H.Rig.Init(Hand,Kit.Girth)) return false;
    auto* Actor=World->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Actor);
    Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    H.Actor=Actor;
    auto Wear=[&](USkeletalMesh* Mesh){
        auto* Piece=NewObject<UPoseableMeshComponent>(Actor);
        Piece->SetSkinnedAssetAndUpdate(Mesh);
        Piece->SetCastShadow(false);
        const auto& Slots=Mesh->GetMaterials();
        for(int32 I=0;I<Slots.Num();++I) for(const auto& Dye:Kit.Ink)
            if(Slots[I].MaterialSlotName==Dye.Slot) Piece->SetMaterial(I,Dyed(Piece,Dye));
        Piece->SetupAttachment(Root);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->RegisterComponent();
        return Piece;
    };
    H.Arm=Wear(Arm);
    H.Glove=Wear(Hand);
    return true;
}

// Shoulder below the picture and to the right, so that the sleeve comes in
// clear of the buttons and the health on the left. The sleeve is of a fixed
// length, so the shoulder gives way when the hand goes further than it reaches:
// otherwise the open end of the cuff shows.
FArmLine DiceTable::HeroArm(const FHandPose& Hand,bool bReaching)
{
    constexpr double Upper=33, Lower=23;
    const FVector Rest(-56,22,30), Wrist=Hand.Wrist.GetLocation();
    const FVector Forward=Hand.Wrist.TransformVector(FVector::RightVector).GetSafeNormal();
    if(bReaching){
        // Out over the tray the forearm follows straight on from the hand.
        // The upper arm leaves downward from the elbow, never up toward the
        // eye: its open end would be in the picture.
        const FVector Elbow=Wrist-Forward*Lower, Back(Elbow.X-40,Rest.Y,FMath::Min(Elbow.Z,Rest.Z));
        return {Elbow+(Back-Elbow).GetSafeNormal()*Upper,Elbow,Wrist};
    }
    const FVector Shoulder=FVector::Distance(Rest,Wrist)<Upper+Lower-.05?Rest:Wrist+(Rest-Wrist).GetSafeNormal()*(Upper+Lower-.05);
    const FVector Axis=(Wrist-Shoulder).GetSafeNormal();
    const double D=FMath::Min(FVector::Distance(Wrist,Shoulder),Upper+Lower-.05);
    const double Along=(D*D+Upper*Upper-Lower*Lower)/(2*D);
    const FVector Center=Shoulder+Axis*Along;
    FVector Behind=Wrist-Forward*24;
    Behind.Z=FMath::Max(Behind.Z,6.);
    const FVector Pole=FMath::Lerp(FVector(-32,38,4),Behind,.65);
    const FVector Out=FVector::VectorPlaneProject(Pole-Center,Axis).GetSafeNormal();
    return {Shoulder,Center+Out*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along)),Wrist};
}

void AAfterHoursMode::TickHero(float Dt)
{
    static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("NoRivalHands")) ||
        FParse::Param(FCommandLine::Get(),TEXT("SceneShots"));
    const bool Wanted=bFloor && !Off && !Floor.bSelecting && Floor.Route.bCombat;
    if(!Wanted && !Hero.IsValid()) return;
    if(!Hero.IsValid()) Hero=MakeShared<FHeroShow>();
    FHeroShow& H=*Hero;
    const bool Away=!Wanted || StoryView.Busy() || StoryView.bCard || Floor.bBag || Floor.bSelecting ||
        Duel.Step==DiceTable::EStep::End || Floor.Route.bEnded || Floor.Screen()!=DiceTable::EDesk::None;
    if(Wanted && (H.Who!=Floor.Hero || !H.Actor.IsValid())){
        if(H.Actor.IsValid()) H.Actor->Destroy();
        H.Who=Floor.Hero;
        H.bSwinging=false;
        H.Tossing.Reset();
        if(!Put(GetWorld(),H,HeroHands(Floor.Hero))) return;
    }
    if(!H.Actor.IsValid()) return;
    const FHandKit& Kit=HeroHands(H.Who);
    const bool Frozen=Floor.bPaused || bHelp || Floor.bGear;
    if(Frozen) Dt=0;

    const bool Mine=!NpcThrows();
    if(Mine && Pour.Mask){
        H.Poured=Pour; H.Swing=Charge; H.bSwinging=true; H.Dropped=0;
        H.Power=Pour.Let<0?Power:Pour.Force; H.Aim=Pour.Let<0?Aim:Pour.Bias;
    }else if(H.bSwinging){
        H.Swing+=Dt;
        // Called off before it let go: the hand opens and leaves them.
        if(H.Poured.Let<0) H.Dropped+=Dt;
    }
    if(Mine && TossBatch!=H.Batch && !Tosses.IsEmpty()){
        H.Batch=TossBatch; H.Tossing=Tosses; H.TossAge=TossAge;
        // Come in from below or the right, never over the health and the buttons,
        // by whichever way crosses the fewest dice already lying.
        int32 Fewest=MAX_int32;
        for(const double Yaw:{-20.,0.,-40.,-60.}){
            const FVector Back=-FVector(1,0,0).RotateAngleAxis(Yaw,FVector::UpVector);
            int32 Crossed=0;
            for(int32 I=0;I<TableCount();++I){
                if(Dice[I]->bHiddenInGame || Tosses.ContainsByPredicate([I](const FToss& T){return T.Slot==I;})) continue;
                const FVector At=Dice[I]->GetComponentLocation();
                for(const FToss& T:Tosses)
                    if(FMath::PointDistToSegment(FVector(At.X,At.Y,0),FVector(T.To.X,T.To.Y,0)+Back*1.5,FVector(T.To.X,T.To.Y,0)+Back*24)<4.5){++Crossed; break;}
            }
            if(Crossed<Fewest){Fewest=Crossed; H.TossYaw=Yaw;}
        }
    }
    else if(!H.Tossing.IsEmpty()){
        // The dice are moved after the hands in a tick: while one is still in
        // the fingers, be where it is about to be.
        H.TossAge=Mine && TossBatch==H.Batch && !Tosses.IsEmpty()?TossAge+Dt:H.TossAge+Dt;
    }

    // Where it goes when it has nothing to do: down and off to the right.
    const FVector Home(-22,6,2);
    FHandPose Pose;
    float Gone=1;
    bool bReaching=false;
    if(H.bSwinging && H.Poured.Count[0]){
        const int32 Count=H.Poured.Count[0];
        const float Let=H.Poured.Let;
        const float Last=Let<0?H.Swing:ThrowOut(Count-1,Count,Let);
        Gone=FMath::Max(1.f-FMath::SmoothStep(0.f,.09f,H.Swing),
            Let<0?FMath::SmoothStep(0.f,.25f,H.Dropped):FMath::SmoothStep(Last+.06f,Last+.3f,H.Swing));
        const FThrowPose Throwing=H.Poured.Pose(false,0,H.Swing,H.Power,H.Aim);
        Pose=ThrowHand(Kit,HeroSide,Throwing,FMath::SmoothStep(0.f,ThrowTime::Scoop,H.Swing),H.Poured.Style);
        if(H.Dropped>0) for(float& V:Pose.Curl) V=FMath::Lerp(V,0.f,FMath::SmoothStep(0.f,.1f,H.Dropped));
        if(Gone>=1 && H.Swing>Last) H.bSwinging=false;
    }else if(!H.Tossing.IsEmpty()){
        Gone=TossAway(H.Tossing,H.TossAge);
        Pose=TossHand(Kit,HeroSide,H.Rig,H.Tossing,H.TossAge,1,H.TossYaw);
        bReaching=true;
        if(Gone>=1 && H.TossAge>H.Tossing.Last().At) H.Tossing.Reset();
    }
    const bool Shown=!Away && Gone<1;
    H.Actor->SetActorHiddenInGame(!Shown);
    if(!Shown) return;
    Pose.Wrist.AddToTranslation(Home*Gone);

    TArray<FTransform> Local;
    if(FitSleeve(Cast<USkeletalMesh>(H.Arm->GetSkinnedAsset()),HeroArm(Pose,bReaching),Local,Kit.SleeveRest)){
        // Posed at once: left to the component's own tick, the arm would be a
        // frame behind the glove, and missing on the first frame it is shown.
        H.Arm->BoneSpaceTransforms=MoveTemp(Local);
        H.Arm->RefreshBoneTransforms();
    }
    FTransform Place=Pose.Wrist;
    Place.MultiplyScale3D({1,-1,1});
    H.Glove->SetRelativeTransform(Place);
    if(H.Rig.Fit(Pose,Local)){
        H.Glove->BoneSpaceTransforms=MoveTemp(Local);
        H.Glove->RefreshBoneTransforms();
    }
}
