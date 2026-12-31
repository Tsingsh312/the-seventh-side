#include "DiceGeometry.h"
#include "RivalDice.h"
#include "DieJewelry.h"
#include "DieRelics.h"
#include "SystemDigits.h"
#include "DiveWater.h"
#include "FloorDice.h"
#include "Misc/PackageName.h"

namespace DiceTable
{
namespace DieCraft
{
    struct FInlay
    {
        bool bLight;
        const TCHAR* Collar;
        int32 Sides=28;
    };
    // Full-body finishes carry identity. The inlays are the actual printed
    // values, so a rerolled, upgraded or borrowed face stays legible.
    constexpr FInlay Settings[]={
        {false,nullptr}, // original ordinary dice
        {false,TEXT("Brass")}, {true,TEXT("CastInk")}, {false,TEXT("CastFoam")},
        {true,nullptr}, {true,TEXT("Brass")}, {false,nullptr},
        {true,TEXT("CastInk")}, {true,nullptr}, {true,TEXT("Iron"),8},
        {false,nullptr,8}, {true,TEXT("CastInk")}, {false,TEXT("Brass"),6},
        {true,nullptr}, {true,TEXT("Brass")}, {false,TEXT("Brass")},
        {true,TEXT("CastInk"),8}, {true,nullptr}, {true,TEXT("Iron")},
        {true,nullptr}, {true,nullptr}, {false,TEXT("Brass")},
        {true,TEXT("Brass"),8}, {false,nullptr}, {true,nullptr},
        {true,TEXT("Iron")}, {true,TEXT("CastInk"),8}
    };
    static_assert(UE_ARRAY_COUNT(Settings)==Jewelry::First);
    static_assert(Jewelry::First+UE_ARRAY_COUNT(Jewelry::Looks)==100);
    static_assert(100+UE_ARRAY_COUNT(Relics::Recipes)-2==FFloorDie::Count);

    const Jewelry::FLook* LookFor(int32 Kind)
    {
        return Kind>=Jewelry::First && Kind<100?&Jewelry::Looks[Kind-Jewelry::First]:nullptr;
    }

    FInlay Seat(int32 Kind)
    {
        if(const auto* Relic=Relics::Find(Kind)) return {Relic->bLight,Relic->Seat,Relic->Sides};
        const auto* Look=LookFor(Kind);
        if(!Look) return Settings[Kind];
        // Dark stone seats isolate ivory pips from bright veins or reflections.
        const bool Ink=Look->bIvory && (Look->Glass() || Look->Form==Jewelry::EForm::Halo ||
            Look->Form==Jewelry::EForm::Orbit || Look->Form==Jewelry::EForm::Prism ||
            Look->Form==Jewelry::EForm::Crescent || Kind==30 || Kind==32 || Kind==54);
        return {Look->bIvory,Ink?TEXT("CastInk"):Look->Metal,Look->Sides};
    }

    const TCHAR* Glaze(EDieGlaze Role)
    {
        return Role==EDieGlaze::Attack?TEXT("DieHoney"):
               Role==EDieGlaze::Defense?TEXT("DieMint"):TEXT("Enamel");
    }

    void Inlay(Surface& Pips,Surface& Rim,const FString& Numbers,int32 Kind)
    {
        const FInlay S=Seat(Kind);
        const auto* Relic=Relics::Find(Kind);
        const auto* Look=LookFor(Kind);
        const bool Cut=Look && Look->Form!=Jewelry::EForm::Plain;
        const double Pitch=Relic?Relic->Pitch:!Cut?.446:Look->Dial()?.354:.390;
        Engrave(Pips,S.Collar?&Rim:nullptr,Numbers,Pitch,Pitch<.34?.115:(Cut || Relic)?.131:.139,S.Sides);
    }

    void Engrave(Surface& Pips,Surface* Rim,const FString& Numbers,double Pitch,double Radius,int32 Sides)
    {
        for(int32 Face=0;Face<6;Face++){
            const auto N=Faces[Face],U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector,V=N.Cross(U);
            const int32 Count=Numbers[Face]-'0';
            if(Count>6){
                // V points right and U up for whoever faces this side.
                // Same finish as the pips it stands in for.
                SystemDigits::Number(Count,Count>9?.60:.74,[&](FVector2D A,FVector2D B){
                    constexpr double Width=.074;
                    const FVector2D Cap=(B-A).GetSafeNormal()*(.42*Width);
                    A-=Cap; B+=Cap;
                    Relics::FModel::Bar(Pips,N,N*(Half+.014)+A.X*V-A.Y*U,N*(Half+.014)+B.X*V-B.Y*U,Width,.020);
                });
                continue;
            }
            for(int32 I=0;I<Count;I++){
                const int32 Cell=PipLayout[Count-1][I];
                const auto Center=N*Half+Pitch*((Cell%3-1)*U+(Cell/3-1)*V);
                const double Size=Count==1?.183:Radius;
                // A shallow polished seat with a raised lip and a domed center.
                if(Rim) Rim->Band(Center,U,V,Size-.007,Size+.027,.010,Sides);
                Pips.Bowl(Center,U,V,Size,.013,Sides);
            }
        }
    }
}

FString DieBody(int32 Kind)
{
    if(FRivalDie::Is(Kind)) return RivalBody(Kind);
    if(const auto* Relic=Relics::Find(Kind)) return Relic->Case;
    if(const auto* Look=DieCraft::LookFor(Kind)) return Look->Body;
    return Kind>0 && Kind<Jewelry::First?FString::Printf(TEXT("Cast%02d"),Kind):FString(TEXT("Enamel"));
}

bool DressDie(UProceduralMeshComponent* Mesh,const FString& Numbers,int32 Kind,
              EDieGlaze Role,const FString& PreviousNumbers)
{
    using namespace DieCraft;
    if(FRivalDie::Is(Kind)) return DressRival(Mesh,Numbers,Kind,PreviousNumbers);
    if(Kind<0 || Kind>=FFloorDie::Count) Kind=0;
    const FName Finish(TEXT("DreamDieFinish"),1+Kind*3+(Kind?0:int32(Role)));
    auto& Tags=Mesh->ComponentTags;
    const int32 Tag=Tags.IndexOfByPredicate([&](FName T){return Finish.IsEqual(T,ENameCase::IgnoreCase,false);});
    const bool Changed=Tag==INDEX_NONE || Tags[Tag]!=Finish;
    if(!Changed && PreviousNumbers==Numbers) return false;
    if(Changed){
        if(Tag==INDEX_NONE) Tags.Add(Finish);
        else Tags[Tag]=Finish;
        const auto* Look=LookFor(Kind);
        if(const auto* Relic=Relics::Find(Kind)){
            Relics::FModel ModelData;
            ModelData.Sculpt(Kind);
            ModelData.Body.Build(Mesh,0,Relic->Case);
            ModelData.Hardware.Build(Mesh,3,Relic->Fitting,true);
            ModelData.Detail.Build(Mesh,4,Relic->Detail,true);
        }else if(Look && Look->Form!=Jewelry::EForm::Plain){
            Jewelry::FCarving Cut(*Look,FFloorDie::TierOf(Kind));
            Cut.Sculpt();
            Cut.Body.Build(Mesh,0,Look->Body);
            Cut.Metal.Build(Mesh,3,Look->Metal,true);
            Cut.Stone.Build(Mesh,4,Look->Stone,true);
        }else{
            const FString Body=Look?FString(Look->Body):Kind==0?FString(Glaze(Role)):
                FString::Printf(TEXT("Cast%02d"),Kind);
            const auto* Old=Mesh->GetProcMeshSection(3);
            if(Old && !Old->ProcIndexBuffer.IsEmpty()){
                Mesh->ClearMeshSection(3);
                Mesh->ClearMeshSection(4);
                Surface Plain;
                RoundedBody(Plain);
                Plain.Build(Mesh,0,*Body);
            }else{
                Mesh->SetMaterial(0,DieFinish(*Body,true));
            }
        }
        UDiveWater::SetVariant(Mesh,Kind==101 && Numbers!=TEXT("666666")?0:INDEX_NONE);
    }
    const FInlay S=Seat(Kind);
    const auto* Collar=Mesh->GetProcMeshSection(2);
    if(!S.Collar && Collar && !Collar->ProcIndexBuffer.IsEmpty()) Mesh->ClearMeshSection(2);
    if(!Kind){
        PaintPips(Mesh,Numbers);
        return true;
    }
    Surface Pips,Rim;
    Inlay(Pips,Rim,Numbers,Kind);
    Pips.Build(Mesh,1,S.bLight?TEXT("CastIvory"):TEXT("CastInk"));
    if(S.Collar) Rim.Build(Mesh,2,S.Collar,true);
    return true;
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFloorDieReliefTest,"TheSeventhSide.Floor.DieRelief",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFloorRelicTest,"TheSeventhSide.Floor.RelicModels",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFloorRelicTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    TestEqual(TEXT("Two reworks, fourteen relics, six starters, nine drawers and one copier"),int32(UE_ARRAY_COUNT(Relics::Recipes)),32);
    TSet<FString> Models;
    for(const auto& Recipe:Relics::Recipes){
        const int32 Id=Recipe.Id;
        TestTrue(TEXT("Registered relic"),Relics::Find(Id)==&Recipe && FFloorDie::Active(Id));
        for(const auto* Material:{Recipe.Case,Recipe.Fitting,Recipe.Detail,Recipe.Seat}){
            // The starters exist only as worn die finishes.
            const FString Path=FString::Printf(TEXT("/Game/Dream/M_%s%s"),FCString::Strncmp(Material,TEXT("Kit"),3)?TEXT(""):TEXT("Worn"),Material);
            TestTrue(*Path,FPackageName::DoesPackageExist(Path));
        }
        Relics::FModel Piece;
        Piece.Sculpt(Id);
        // Different construction, not just a different material on the same body.
        const FString Signature=FString::Printf(TEXT("%d/%d/%d"),Piece.Body.Triangles.Num(),
            Piece.Hardware.Triangles.Num(),Piece.Detail.Triangles.Num());
        TestFalse(*FString::Printf(TEXT("Distinct geometry for %d"),Id),Models.Contains(Signature));
        Models.Add(Signature);
        for(const auto* Part:{&Piece.Body,&Piece.Hardware,&Piece.Detail}){
            if(Part->Triangles.IsEmpty() || Part->Triangles.Num()%3 || Part->V.Num()!=Part->N.Num()){
                AddError(FString::Printf(TEXT("Invalid relic section %d"),Id));
                return false;
            }
            for(int32 Index:Part->Triangles){
                if(!Part->V.IsValidIndex(Index) || Part->V[Index].ContainsNaN() ||
                   !Part->N[Index].IsNormalized() || Part->V[Index].GetAbsMax()>Half+.021){
                    AddError(FString::Printf(TEXT("Invalid vertex %d in relic %d"),Index,Id));
                    return false;
                }
            }
        }
        // Re-engraving can change all six positions. The printed dots still
        // need their own full set of front-facing triangles on every side.
        for(int32 Value=1;Value<=6;Value++){
            Surface Ink,Collar;
            DieCraft::Inlay(Ink,Collar,FString::ChrN(6,TCHAR('0'+Value)),Id);
            TestEqual(TEXT("All pip discs after alteration"),Ink.Triangles.Num(),6*Value*Recipe.Sides*3);
        }
        if(Id==100) for(const auto& Point:Piece.Detail.V)
            TestTrue(TEXT("The flash occupies only one face"),Point.Z>.875);
    }
    // Beyond six the pips give way to a raised number on that face alone.
    for(int32 Value=7;Value<=FFloorDie::MaxFace;Value++){
        Surface Ink,Collar;
        const FString Print=FString(TEXT("11111"))+TCHAR('0'+Value);
        DieCraft::Inlay(Ink,Collar,Print,100);
        // Five single pips first, then the strokes in the same surface.
        constexpr int32 Dots=5*2*25;
        bool Fits=Ink.V.Num()>Dots && Ink.Triangles.Num()>5*24*3;
        for(int32 I=Dots;I<Ink.V.Num();++I){
            const auto& Point=Ink.V[I];
            Fits&=Point.Z<-.87 && FMath::Max(FMath::Abs(Point.X),FMath::Abs(Point.Y))<.60;
        }
        if(!TestTrue(*FString::Printf(TEXT("Readable %d"),Value),Fits)) return false;
    }
    for(const auto* Path:{TEXT("/Game/Dream/M_RelicFlood"),TEXT("/Game/Dream/M_RelicMeniscus"),TEXT("/Game/Dream/M_RelicSystem")})
        TestTrue(Path,FPackageName::DoesPackageExist(Path));
    return true;
}

bool FFloorDieReliefTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    using namespace DiceTable::DieCraft;
    TestEqual(TEXT("Artwork including legacy save keys"),FFloorDie::Count,130);
    for(int32 Kind=1;Kind<FFloorDie::Count;Kind++){
        Surface Pips,Rim;
        const auto Die=FFloorDie(Kind);
        Inlay(Pips,Rim,Die.Faces,Kind);
        int32 Count=0;
        for(TCHAR Face:Die.Faces) Count+=Face-'0';
        TestEqual(TEXT("Every pip has a center"),Pips.Triangles.Num(),Count*Seat(Kind).Sides*3);
        if(const auto* Relic=Relics::Find(Kind)){
            TestEqual(TEXT("Workshop recipe matches saved ID"),Relic->Id,Kind);
        }else if(const auto* Look=LookFor(Kind)){
            for(auto* Material:{Look->Body,Look->Metal,Look->Stone}){
                const FString Path=FString::Printf(TEXT("/Game/Dream/M_%s"),Material);
                TestTrue(*Path,FPackageName::DoesPackageExist(Path));
            }
            const int32 Tier=FFloorDie::TierOf(Kind);
            TestEqual(TEXT("Every new advanced die has a sculpt"),Look->Form!=Jewelry::EForm::Plain,Tier>0);
            if(Tier>0){
                Jewelry::FCarving Cut(*Look,Tier);
                Cut.Sculpt();
                for(auto* Part:{&Cut.Body,&Cut.Metal,&Cut.Stone}){
                    TestFalse(TEXT("Complete carving"),Part->Triangles.IsEmpty());
                    for(const auto& Point:Part->V)
                        if(Point.ContainsNaN() || Point.GetAbsMax()>Half+.01001){
                            AddError(FString::Printf(TEXT("Invalid die relief on %d"),Kind));
                            return false;
                        }
                }
            }
        }else{
            const auto Path=FString::Printf(TEXT("/Game/Dream/M_Cast%02d"),Kind);
            TestTrue(*Path,FPackageName::DoesPackageExist(Path));
        }
        for(auto* Section:{&Pips,&Rim}){
            for(const FVector& P:Section->V)
                if(P.ContainsNaN() || P.GetAbsMax()>Half+.02001 || P.GetAbsMax()<Half)
                    return false;
        }
    }
    return true;
}
#endif
