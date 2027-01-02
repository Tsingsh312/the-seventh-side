#include "AfterHoursMode.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "CombatPaint.h"
#include "StoryText.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

using namespace DiceTable;

int32 FDiceAtlas::KindAt(int32 Index)
{
    static const TArray<int32> Order=[]{
        TArray<int32> Ids;
        Ids.Reserve(FFloorDie::Count);
        for(int32 Owner=INDEX_NONE;Owner<FFloorHeroes::HeroCount;++Owner)
            for(int32 Tier=0;Tier<4;++Tier)
                // The nameless plain die only lives in old saves and rival hands.
                for(int32 Id=1;Id<FFloorDie::Count;++Id)
                    if(FFloorDie::Active(Id) && FFloorDie::OwnerOf(Id)==Owner && FFloorDie::TierOf(Id)==Tier) Ids.Add(Id);
        return Ids;
    }();
    // Every group opens on its own page, so its last page may have empty cells.
    if(Index<0 || Index>=Capacity) return INDEX_NONE;
    const int32 Group=Index<GroupStart(1)?0:1+(Index-GroupStart(1))/(GroupStart(2)-GroupStart(1));
    int32 Skip=0;
    while(Skip<Order.Num() && FFloorDie::OwnerOf(Order[Skip])<Group-1) ++Skip;
    Skip+=Index-GroupStart(Group);
    return Order.IsValidIndex(Skip) && FFloorDie::OwnerOf(Order[Skip])==Group-1?Order[Skip]:INDEX_NONE;
}

void AAfterHoursMode::AtlasInput(APlayerController* PC,bool HasMouse)
{
    using A=EFloorAction;
    auto& S=Floor.Atlas;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Down(EKeys::Escape) || (HasMouse && Down(EKeys::RightMouseButton))){
        FloorAction(A::Home);
        return;
    }
    int32 W,H;
    PC->GetViewportSize(W,H);
    if(W<=0 || H<=0) return;
    const FLayout L(W,H);
    if(S.bTurning){
        if(!HasMouse || !PC->IsInputKeyDown(EKeys::LeftMouseButton)) S.bTurning=false;
        else{
            RotateDisplay(0,(Pointer-S.Last)/L.S);
            S.Last=Pointer;
        }
        return;
    }
    S.Hover=INDEX_NONE;
    const bool Click=HasMouse && Down(EKeys::LeftMouseButton);
    if(HasMouse){
        for(const auto Hit:Floor.Hits){
            if(!Hit.Contains(Pointer)) continue;
            if(Hit.Action==A::AtlasPick) S.Hover=Hit.Arg%S.PerPage;
            if(Click){FloorAction(Hit.Action,Hit.Arg);return;}
        }
        if(Click && L.Contains(Pointer,L.X-229*L.S,L.Y-60*L.S,434,402)){
            S.bTurning=true;
            S.Last=Pointer;
            return;
        }
    }
    const FKey Groups[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    for(int32 K=0;K<4;++K)
        if(Down(Groups[K])){FloorAction(A::AtlasGroup,K);return;}
    if(Down(EKeys::PageUp) || Down(EKeys::MouseScrollUp)) FloorAction(A::AtlasPage,-1);
    else if(Down(EKeys::PageDown) || Down(EKeys::MouseScrollDown)) FloorAction(A::AtlasPage,1);
    else if(Down(EKeys::Right) || Down(EKeys::Left)){
        int32 Next=S.Cursor;
        do {Next=(Next+S.Capacity+(Down(EKeys::Right)?1:-1))%S.Capacity;} while(S.KindAt(Next)<0);
        FloorAction(A::AtlasPick,Next);
    }
}

void AAfterHoursHUD::DrawAtlas(AAfterHoursMode& G)
{
    using A=EFloorAction;
    using I=ECombatIcon;
    using P=FVector2D;
    using C=FLinearColor;
    FCombatPaint B(Canvas);
    auto& F=G.Floor;
    const auto& S=F.Atlas;
    const FFloorDie Die(S.KindAt(S.Cursor));
    const int32 Group=FFloorDie::OwnerOf(Die.Kind)+1;
    auto Hit=[&](P At,float W,float H,A Act,int32 Arg=0){
        const FFloorHit Item{B.Pt(At),P(W,H)*(.5*B.L.S),Act,Arg};
        F.Hits.Add(Item);
        return !S.bTurning && Item.Contains(G.Pointer);
    };
    const bool Back=Hit({-486,50},120,54,A::Home);
    auto Display=[&](const FString& Label,P At,float Size,C Tint,bool Slant){
        const auto XY=B.Pt(At);
        B.Pen.Display(Label,XY.X,XY.Y,Size*B.L.S,Tint,.5f,-12,Slant);
    };
    Display(TEXT("Back"),{-486.,Back?47.:50.},25,Back?B.Gold:B.Paper,true);
    Display(TEXT("Dice Atlas"),{0,50},37,B.Paper,false);
    for(int32 K=0;K<4;++K){
        const P At((K-1.5)*153.,166);
        const bool Hot=Hit(At,132,52,A::AtlasGroup,K);
        const bool Active=Group==K;
        B.FloatingLabel(K==0?TEXT("通用"):FFloorHeroes::Name(K-1),At-P(0,Hot?3:0),
            Active?24:21,Active?B.Gold:Hot?B.Paper:B.Mist,130,.5f,Hot?.85f:0.f);
        if(F.Chapters.Unseen.ContainsByPredicate([K](int32 Id){return FFloorDie::OwnerOf(Id)==K-1;}))
            B.Bar(At+P(62,-18),9,9,B.Gold,4.5f);
    }

    // Keep the material visible against the real table. Only shade the text.
    B.Mark(I::Halo,{250,382},877,C(.001f,.004f,.007f,.79f));
    if(Group>0) B.FloatingLabel(FFloorHeroes::Name(Group-1),{242,263},19,B.Mist);
    const bool Known=F.Known(Die.Kind);
    if(Known && F.Chapters.Unseen.Contains(Die.Kind)) B.Bar({242,292},11,11,B.Gold,5.5f);
    if(Known) B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),{242,328},37,452);
    else{
        // Not in play yet. The silhouette stays, the rest has to be earned.
        B.Mark(I::Halo,{-229,390},560,C(.001f,.002f,.004f,.97f));
        B.Mark(I::Halo,{-229,390},430,C(.001f,.002f,.004f,.97f));
        B.Ring({-229,372},21,1.f,B.Mist,6);
        B.Bar({-229,404},62,46,B.Mist,7);
        B.Bar({-229,404},8,18,C(.004f,.010f,.012f),4);
        B.FloatingLabel(TEXT("尚未解锁"),{242,328},37,B.Mist,452);
        B.FloatingLabel(Story::Condition(FFloorDie::ChapterOf(Die.Kind)),{242,406},23,B.Paper,452);
    }
    if(Known) for(int32 Face=0;Face<6;++Face)
        B.Face(Die.Faces[Face]-'0',{242+(Face-2.5)*51.,406},42,B.Paper);
    if(Known) B.Description(Die.Info(),{242,494},23,B.Paper,471);
    if(const int32 Id=FFloorDie::ChapterOf(Die.Kind);Id && (F.Chapters.Shown&FChapters::Bit(Id))){
        const bool Hot=Hit({242,568},180,40,A::ReplayWorld,Id);
        static constexpr Story::FLine Again={TEXT("重看这段剧情"),TEXT("Watch its story")};
        B.FloatingLabel(Story::Say(Again),{242,568},19,Hot?B.Gold:B.Mist,220);
    }
    if(S.bTurning || (B.Local(G.Pointer)-P(-229,390)).SizeSquared()<175.*175.)
        B.FloatingMark(I::Rotate,{-229,581},25,B.Paper);

    for(int32 Cell=0;Cell<S.PerPage;Cell++){
        const int32 Index=S.Page()*S.PerPage+Cell;
        if(S.KindAt(Index)<0) continue;
        const double X=S.StripX(Cell);
        const bool Hot=Hit({X,679},110,150,A::AtlasPick,Index);
        const bool Current=Index==S.Cursor;
        const FFloorDie Small(S.KindAt(Index));
        const P Under(X,733.-S.Focus[Cell]*6.);
        if(F.Chapters.Unseen.Contains(Small.Kind)) B.Bar({X+38,Under.Y-116},9,9,B.Gold,4.5f);
        if(F.Known(Small.Kind)) B.DieName(Small.Name(),FFloorDie::TierOf(Small.Kind),Under,16,105,Current || Hot?1.f:.74f);
        else{
            B.Mark(I::Halo,{X,653},118,C(.001f,.002f,.004f,.95f));
            B.Bar({X,658},21,16,B.Mist.CopyWithNewOpacity(.8f),3);
            B.Ring({X,647},7,1.f,B.Mist.CopyWithNewOpacity(.8f),3);
        }
    }
    for(int32 D:{-1,1}){
        const P At(D*109,834);
        const bool Hot=Hit(At,83,55,A::AtlasPage,D);
        B.FloatingMark(I::Back,At,Hot?29:24,Hot?B.Gold:B.Paper,D<0?0:180);
    }
    Display(FString::Printf(TEXT("%02d / %02d"),S.Page()+1,S.Pages),{0,835},21,B.Paper,true);
}

// Exercise the real menu, actor pool and material switches in a packaged build.
void AAfterHoursMode::AtlasCheck()
{
    using A=EFloorAction;
    if(Time<.45 || Time<PhaseAt) return;
    auto Fail=[](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("ATLAS: failed %s"),Why);
        FPlatformMisc::RequestExit(false);
    };
    auto& S=Floor.Atlas;
    if(TestPhase==0){
        if(!Floor.Hits.ContainsByPredicate([](const FFloorHit& Hit){return Hit.Action==A::Atlas;})){
            Fail(TEXT("missing home entry"));return;
        }
        FloorAction(A::Atlas);
        TestPhase=1;
        PhaseAt=Time+.7;
        return;
    }
    if(TestPhase==2){
        if(Floor.Menu!=FFloorPlay::EMenu::Home){Fail(TEXT("back"));return;}
        for(const auto& Mesh:DisplayDice) if(!Mesh->bHiddenInGame){Fail(TEXT("leaked model"));return;}
        UE_LOG(LogTemp,Display,TEXT("ATLAS: checked %d models and %d pages"),FFloorDie::ActiveCount-1,S.Pages);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(DisplayDice.Num()!=S.PerPage+1){Fail(TEXT("pool size"));return;}
    for(int32 I=0;I<DisplayDice.Num();++I){
        auto* Mesh=DisplayDice[I].Get();
        const int32 Id=S.KindAt(I==0?S.Cursor:S.Page()*S.PerPage+I-1);
        if(Id<0){if(!Mesh->bHiddenInGame) Fail(TEXT("ghost cell"));continue;}
        const bool Sculpted=Id==3 || Id==14 || Id>=100 || (Id>=27 && FFloorDie::TierOf(Id)>0);
        for(int32 Part:{3,4}){
            const auto* Surface=Mesh->GetProcMeshSection(Part);
            if(Sculpted!=(Surface && !Surface->ProcIndexBuffer.IsEmpty()) || (Sculpted && !Mesh->GetMaterial(Part))){
                Fail(TEXT("wrong sculpt or residual inset"));return;
            }
        }
        if(Mesh->bHiddenInGame || S.Rendered[I]!=Id+1 || !Mesh->GetMaterial(0) || !Mesh->GetMaterial(1) ||
           !Mesh->GetProcMeshSection(0) || !Mesh->GetProcMeshSection(1) || Mesh->IsCollisionEnabled()){
            Fail(TEXT("preview geometry"));return;
        }
    }
    const int32 Kind=S.KindAt(S.Cursor);
    if(TestPhase!=3 && (S.Cursor%10==0 || FFloorDie::TierOf(Kind)==3 || Kind==3 || Kind==14 || Kind>=100 || Kind==39 || Kind==76 || Kind==94)){
        const FString File=FString::Printf(TEXT("Atlas%02d.png"),Kind);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,true,false);
        TestPhase=3;
        PhaseAt=Time+.16;
        return;
    }
    TestPhase=1;
    int32 Next=S.Cursor+1;
    while(Next<S.Capacity && S.KindAt(Next)<0) ++Next;
    if(Next==S.Capacity){
        const auto Before=S.Pose;
        RotateDisplay(0,{43,106});
        if(Before.Equals(S.Pose) || !S.Pose.IsNormalized()){Fail(TEXT("rotation"));return;}
        for(int32 Group=3;Group>=0;--Group){
            FloorAction(A::AtlasGroup,Group);
            if(FFloorDie::OwnerOf(S.KindAt(S.Cursor))+1!=Group){Fail(TEXT("group"));return;}
        }
        FloorAction(A::Home);
        TestPhase=2;
    }else if(S.Cursor%10==9 || S.KindAt(S.Cursor+1)<0) FloorAction(A::AtlasPage,1);
    else FloorAction(A::AtlasPick,S.Cursor+1);
    PhaseAt=Time+.22;
}
