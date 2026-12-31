#include "DiveWater.h"
#include "DiceGeometry.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    using namespace DiceTable;
    const FLinearColor Dyes[]={
        {.015f,.53f,.96f}, // initial blue
        {1.f,.435f,.012f}, // amber
        {.96f,.026f,.186f}, // ruby
        {.014f,.71f,.208f} // green
    };

    // A hand, a specimen in the atlas and an offered die can all be present
    // at once. Each vessel owns its two instances through its material slots.
    void Recolour(UDiveWater* Water,int32 Dye)
    {
        if(Dye<0 || !Water->GetProcMeshSection(1)) return;
        for(int32 Slot:{0,1}){
            auto* MID=Cast<UMaterialInstanceDynamic>(Water->GetMaterial(Slot));
            if(!MID) MID=Water->CreateDynamicMaterialInstance(Slot);
            if(MID) MID->SetVectorParameterValue(TEXT("Dye"),Dyes[Dye]);
        }
    }
    // Fixed topology per section lets us stream just the vertices when the
    // water line cuts another edge. No body recreation or collision cooking.
    void Upload(UDiveWater* Water,Surface& Part,int32 Index,int32 MaxTris,const TCHAR* Finish)
    {
        while(Part.V.Num()<MaxTris*3)
            Part.Add(FVector::ZeroVector,FVector::UpVector,FVector::ForwardVector,FVector2D::ZeroVector);
        if(!Water->GetProcMeshSection(Index)){
            for(int32 I=0;I<Part.V.Num();I+=3) Part.Tri(I,I+1,I+2);
            Part.Build(Water,Index,Finish);
        }else{
            Water->UpdateMeshSection_LinearColor(Index,Part.V,Part.N,Part.UV,{},Part.Tangents);
        }
    }

    // Half a cube remains exactly half full at every orientation because the
    // plane passes through its center. Return the ordered waterline polygon.
    TArray<FVector> ClipTank(const FVector& Up,Surface& Volume)
    {
        constexpr double Radius=.804;
        TArray<FVector> Rim;
        for(const FVector& N:Faces){
            const FVector U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
            const FVector V=N.Cross(U);
            const FVector Box[]={(N-U-V)*Radius,(N+U-V)*Radius,(N+U+V)*Radius,(N-U+V)*Radius};
            TArray<FVector,TInlineAllocator<6>> Cut;
            for(int32 I=0;I<4;I++){
                const FVector A=Box[I],B=Box[(I+1)%4];
                const double DA=Up.Dot(A),DB=Up.Dot(B);
                if(DA<=0.) Cut.Add(A);
                if((DA>0.)==(DB>0.)) continue;
                const FVector Hit=A+(B-A)*(DA/(DA-DB));
                Cut.Add(Hit);
                if(!Rim.ContainsByPredicate([&](const FVector& Point){return Hit.Equals(Point,1.e-5);}))
                    Rim.Add(Hit);
            }
            for(int32 I=2;I<Cut.Num();I++)
                for(const auto& P:{Cut[0],Cut[I-1],Cut[I]})
                    Volume.Add(P,N,U,{-Up.Dot(P),P.Dot(U)});
        }
        FVector X,Y;
        Up.FindBestAxisVectors(X,Y);
        Y=Up.Cross(X);
        Rim.Sort([&](const FVector& A,const FVector& B){
            return FMath::Atan2(A.Dot(Y),A.Dot(X))<FMath::Atan2(B.Dot(Y),B.Dot(X));
        });
        return Rim;
    }
}

UDiveWater::UDiveWater(const FObjectInitializer& Initializer):Super(Initializer)
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
    SetVisibleInRayTracing(false);
    SetTranslucentSortPriority(-1);
}

void UDiveWater::SetVariant(UProceduralMeshComponent* Body,int32 Variant)
{
    if(!Body || !Body->GetOwner()) return;
    const bool Filled=Variant>=0 && Variant<int32(UE_ARRAY_COUNT(Dyes));
    auto* Water=Body->GetOwner()->FindComponentByClass<UDiveWater>();
    if(!Water && Filled){
        Water=NewObject<UDiveWater>(Body->GetOwner());
        Water->SetupAttachment(Body);
        Water->RegisterComponent();
    }
    if(!Water || Water->Liquid==Variant) return;
    Water->Liquid=Filled?Variant:INDEX_NONE;
    Water->SetComponentTickEnabled(Filled);
    Water->SetHiddenInGame(!Filled || Body->bHiddenInGame);
    Water->bReset=true;
    if(Filled) Recolour(Water,Water->Liquid);
}

void UDiveWater::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(Dt,TickType,TickFunction);
    const auto* Body=GetAttachParent();
    const bool Hide=Liquid<0 || !Body || Body->bHiddenInGame;
    if(Hide!=bool(bHiddenInGame)) SetHiddenInGame(Hide);
    if(Hide || Dt<=0.f){bReset=true;return;}

    const FVector Center=GetComponentLocation();
    const FQuat Pose=GetComponentQuat();
    const double Step=FMath::Clamp(double(Dt),.002,.066);
    const FVector Velocity=(Center-LastCenter)/Step;
    // The magnified dice are in a separate presentation space, as if
    // raised to eye level. Blend its gravity in over the pickup animation.
    const double Lift=FMath::SmoothStep(1.,1.72,GetComponentScale().X);
    const FVector Vertical=FMath::Lerp(FVector::UpVector,FVector(.81,0.,.586),Lift).GetSafeNormal();
    if(bReset || FVector::DistSquared(Center,LastCenter)>64.){
        Tilt=Speed=LastVelocity=FVector::ZeroVector;
        bReset=false;
    }else{
        // A damped free-surface mode, driven by lateral acceleration and
        // angular impulses from throws, collisions and dragging in inspection.
        const FVector Accel=((Velocity-LastVelocity)/(Step*980.)).GetClampedToMaxSize(.8);
        const FVector Spin=(Pose*LastPose.Inverse()).GetNormalized().RotateVector(Vertical);
        Speed+=FVector::VectorPlaneProject(Spin,Vertical)*4.4;
        const FVector Target=FVector::VectorPlaneProject(Accel,Vertical);
        for(int32 I=0;I<4;I++){
            const double H=Step*.25;
            Speed+=((Target-Tilt)*177.-Speed*7.8)*H;
            Tilt=(Tilt+Speed*H).GetClampedToMaxSize(.56);
        }
        LastVelocity=Velocity;
    }
    LastCenter=Center;
    LastPose=Pose;
    Clock+=Step;
    Fill(Pose.UnrotateVector((Vertical+Tilt).GetSafeNormal()));
}

void UDiveWater::Fill(const FVector& Up)
{
    using namespace DiceTable;
    Surface Water,Top,Foam;
    const auto Rim=ClipTank(Up,Water);
    FVector X,Y;
    Up.FindBestAxisVectors(X,Y);
    Y=Up.Cross(X);
    auto Add=[&](Surface& Part,FVector P){
        Part.Add(P,Up,X,{P.Dot(X)*.5+.5,P.Dot(Y)*.5+.5});
    };
    for(int32 I=0;I<Rim.Num();I++){
        const FVector A=Rim[I],B=Rim[(I+1)%Rim.Num()];
        for(auto P:{FVector::ZeroVector,A,B}) Add(Top,P);
        // A thin, bright meniscus around the cut plane.
        for(auto P:{.978*A,A,B,.978*A,B,.978*B}) Add(Foam,P+.006*Up);
    }
    // Small bubbles rise underneath the surface and break through its edge.
    for(int32 I=0;I<7;I++){
        const double Q=FMath::Frac(.372*I+Clock*(.19+.029*I));
        const double Phase=2.4*I+.14*FMath::Sin(Clock+I);
        const FVector At=(.34+.094*(I%4))*(X*FMath::Cos(Phase)+Y*FMath::Sin(Phase))+Up*(.52*Q-.494);
        const double R=(.029+.011*(I%3))*FMath::Sin(PI*Q);
        for(int32 J=0;J<8;J++){
            const auto D=[&](int32 K){return X*FMath::Cos(K*PI/4)+Y*FMath::Sin(K*PI/4);};
            for(auto N:{Up,D(J),D(J+1),-Up,D(J+1),D(J)})
                Foam.Add(At+N*R,N,(FMath::Abs(N.Dot(Up))>.9?X:Up),FVector2D::ZeroVector);
        }
    }
    const bool bFirst=!GetProcMeshSection(1);
    Upload(this,Water,0,18,TEXT("RelicFlood"));
    Upload(this,Top,1,6,TEXT("RelicMeniscus"));
    Upload(this,Foam,2,124,TEXT("CastFoam"));
    if(bFirst) Recolour(this,Liquid);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiveVolumeTest,"TheSeventhSide.Floor.DiveWater",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDiveVolumeTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Default and three rolled liquids"),int32(UE_ARRAY_COUNT(Dyes)),4);
    for(int32 I=0;I<4;I++)
        for(int32 J=0;J<I;J++) TestFalse(TEXT("Liquid tint is distinct"),Dyes[I].Equals(Dyes[J],.15f));
    FRandomStream Random(8612);
    for(int32 I=0;I<256;I++){
        const FVector N=I<6?DiceTable::Faces[I]:Random.VRand();
        DiceTable::Surface Volume;
        const auto Rim=ClipTank(N,Volume);
        if(Rim.Num()<3 || Rim.Num()>6 || Volume.V.Num()>54) return false;
        for(auto P:Rim) if(FMath::Abs(P.Dot(N))>1.e-5) return false;
        double CubicCm=0;
        for(int32 J=0;J<Volume.V.Num();J+=3)
            CubicCm+=Volume.V[J].Dot(Volume.V[J+1].Cross(Volume.V[J+2]))/6.;
        if(!FMath::IsNearlyEqual(CubicCm,4.*.804*.804*.804,1.e-5)){
            AddError(TEXT("Water volume changed under rotation"));return false;
        }
    }
    return true;
}
#endif
