#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "DiceGeometry.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

using namespace DiceTable;

// A finished run, then one chapter told in the rooms that already exist, then
// the dice it brings, laid on the table until they are taken.
namespace
{
// Where one sentence is seen from. Push walks toward the room's own sight line,
// Pan and Rise move off it. Sky -1 stays in the room, 0..3 looks up at the die
// with that many cracks.
struct FFrame { ESite Site; int32 Layer; float Push, Pan, Rise; int32 Sky; };

FFrame Frame(int32 Chapter,int32 Line)
{
    using E=ESite;
    static const FFrame Role[9][5]={
        // Priest
        {{E::Lounge,1,0,0,0,-1},{E::Lounge,1,.22f,-9,-5,-1},{E::Sweeper,1,.10f,8,-3,-1},{E::Pool,1,0,0,0,0},{E::Sweeper,1,.26f,-10,-6,-1}},
        {{E::Shop,1,0,0,0,-1},{E::Shop,1,.22f,10,-4,-1},{E::Sweeper,1,.05f,0,0,-1},{E::Bench,1,.18f,-8,-6,-1},{E::Sweeper,1,.26f,9,-6,-1}},
        {{E::Bench,1,.20f,6,-7,-1},{E::Bench,1,.28f,-6,-7,-1},{E::Pool,1,0,0,0,1},{E::Pool,1,0,0,0,1}},
        // Captain
        {{E::Mooring,1,0,0,0,-1},{E::Mooring,1,.22f,-11,-5,-1},{E::Netter,1,.14f,9,-4,-1},{E::Pool,1,0,0,0,0}},
        {{E::Hourglass,2,.08f,0,0,-1},{E::Hourglass,2,.24f,-10,-6,-1},{E::Mooring,1,.12f,12,-3,-1},{E::Hourglass,2,.20f,10,-5,-1},{E::Mooring,1,.26f,-6,-7,-1}},
        {{E::Pool,1,0,0,0,1},{E::Pool,1,0,0,0,1},{E::Mooring,1,.16f,8,-5,-1},{E::Pool,1,0,0,0,1}},
        // Witch
        {{E::Proofroom,3,0,0,0,-1},{E::Proofroom,3,.24f,-9,-6,-1},{E::Proofroom,3,.16f,11,-2,-1},{E::Bench,1,.18f,0,-7,-1}},
        {{E::Proofroom,3,.18f,8,-5,-1},{E::Empty,3,0,0,0,-1},{E::Empty,3,.22f,-10,-5,-1},{E::Proofroom,3,.26f,-7,-6,-1}},
        {{E::Proofroom,3,.22f,0,-6,-1},{E::Pool,1,0,0,0,1},{E::Proofroom,3,.28f,10,-7,-1},{E::Pool,1,0,0,0,1}}};
    if(Chapter>=1 && Chapter<=FChapters::Role) return Role[Chapter-1][FMath::Clamp(Line,0,4)];
    // A boss is remembered at the place it stood: wide, closer, then aside.
    const int32 Boss=FMath::Clamp(Chapter-FChapters::Role-1,0,8);
    static const float Shots[3][3]={{0,0,0},{.20f,-11,-5},{.14f,12,-3}};
    const auto& S=Shots[FMath::Clamp(Line,0,2)];
    return {ESite(int32(ESite::Bell)+Boss),1+Boss/3,S[0],S[1],S[2],-1};
}

constexpr float DipSpan=.35f;
}

bool AAfterHoursMode::BeginChapter()
{
    if(!StoryEnabled() && ChapterShots.IsEmpty()) return false;
    const int32 Id=Floor.Chapters.Next(Floor.Hero);
    if(!Id) return false;
    StoryLights(1.f,false);
    StoryView=FStoryStage{};
    StoryView.Chapter=Id;
    const auto First=Frame(Id,0);
    TravelStory({First.Site,First.Layer},EShot::Chapter);
    UE_LOG(LogTemp,Display,TEXT("CHAPTER: %d begins"),Id);
    return true;
}

void AAfterHoursMode::ReplayChapter(int32 Id)
{
    if(Id<1 || Id>FChapters::Count || !(Floor.Chapters.Shown&FChapters::Bit(Id)) || StoryView.Busy()) return;
    StoryView=FStoryStage{};
    StoryView.Chapter=Id;
    StoryView.bReplay=true;
    const auto First=Frame(Id,0);
    TravelStory({First.Site,First.Layer},EShot::Chapter);
}

void AAfterHoursMode::PoseChapter()
{
    auto& V=StoryView;
    const auto& Shot=V.Shot;
    if(!Shot.Lines.Num()) return;
    const int32 Line=FMath::Min(Shot.Line,Shot.Lines.Num()-1);
    const auto F=Frame(V.Chapter,Line);
    if(!(FSceneKey{F.Site,F.Layer}==Scene)) SetScene({F.Site,F.Layer});
    if(V.Sky!=F.Sky){
        V.Sky=F.Sky;
        SetSkyDie(F.Sky>=0,FMath::Max(0,F.Sky));
    }
    const float Age=Shot.Line<Shot.Lines.Num()?Shot.LineAge:Story::Seconds(Shot.Lines[Line]);
    if(F.Sky>=0){PoseSky(3.6f+Age*.6f);return;}
    const double U=FMath::Clamp(Age/Story::Seconds(Shot.Lines[Line]),0.f,1.f);
    const FVector Along=SceneLook-SceneEye;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Along).GetSafeNormal();
    const FVector Eye=SceneEye+Along*(F.Push+.05*U)+Side*F.Pan;
    const FVector At=SceneLook+Side*(F.Pan*1.6f)+FVector::UpVector*F.Rise;
    Cam->SetActorLocationAndRotation(Eye,(At-Eye).Rotation());
}

// Black between two places. Two sentences in one room glide instead.
float AAfterHoursMode::ChapterDip() const
{
    const auto& V=StoryView;
    const auto& Shot=V.Shot;
    const int32 N=Shot.Lines.Num();
    if(!N) return 0;
    if(Shot.Line>=N) return Shot.Out<0?0.f:FMath::Clamp((Shot.Age-Shot.Out)/Shot.Tail,0.f,1.f);
    auto Moves=[&](int32 A,int32 B){
        const auto X=Frame(V.Chapter,A), Y=Frame(V.Chapter,B);
        return X.Site!=Y.Site || X.Sky!=Y.Sky;
    };
    float Dip=0;
    if(Shot.Line>0 && Moves(Shot.Line-1,Shot.Line)) Dip=1-FMath::Clamp(Shot.LineAge/DipSpan,0.f,1.f);
    if(Shot.Line+1<N && Moves(Shot.Line,Shot.Line+1))
        Dip=FMath::Max(Dip,FMath::Clamp((Shot.LineAge-Story::Seconds(Shot.Lines[Shot.Line])+DipSpan)/DipSpan,0.f,1.f));
    return Dip;
}

// Marked as shown before the page appears, so leaving here neither repeats the
// chapter nor loses the dice. The atlas keeps their dots.
void AAfterHoursMode::OpenReveal()
{
    auto& V=StoryView;
    V.Shot={};
    V.Sky=INDEX_NONE;
    SetSkyDie(false);
    StopMusicBeat();
    Floor.Chapters.Show(V.Chapter);
    SaveChapters();
    SetScene({ESite::Pool,1});
    PoseCamera();
    for(auto& Mesh:Dice) Mesh->SetHiddenInGame(true);
    for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    // Dressed here, under the black the page fades in from. A slot made now is
    // born visible as a plain enamel die, so hidden cannot mean undressed.
    const auto Kinds=FChapters::Dice(V.Chapter);
    for(int32 I=0;I<Kinds.Num();++I){
        auto* Mesh=DisplayDie(I);
        DressDeskDie(Mesh,FFloorDie(Kinds[I]));
        Mesh->SetHiddenInGame(true);
    }
    V.bReveal=true;
    V.RevealAge=V.PickAt=0;
    V.Pick=0;
    Floor.Hits.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHAPTER: %d shown"),V.Chapter);
}

void AAfterHoursMode::TickReveal(APlayerController* PC,float Dt)
{
    auto& V=StoryView;
    const auto Kinds=FChapters::Dice(V.Chapter);
    V.RevealAge+=Dt;
    int32 W,H;
    PC->GetViewportSize(W,H);
    if(!W || !H) return;
    const FLayout L(W,H);
    const FVector Eye=Cam->GetActorLocation(), Axis=Cam->GetActorForwardVector();
    constexpr double Depth=42.;
    const double Unit=2.*Depth*FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5))/W*L.S;
    for(int32 I=0;I<Kinds.Num();++I){
        auto* Mesh=DisplayDie(I);
        const bool Picked=I==V.Pick;
        const double X=(I-(Kinds.Num()-1)*.5)*400.;
        const double Size=Picked?158.:120.;
        // A slow turn for all of them, one whole turn more for the chosen die.
        const double Spin=.35*V.RevealAge+(Picked?2.*UE_DOUBLE_PI*FMath::SmoothStep(0.f,.9f,V.RevealAge-V.PickAt):0.);
        const FQuat Pose=Cam->GetActorQuat()*FQuat(FVector::RightVector,-.57)*FQuat(FVector::UpVector,-.72+Spin);
        const FVector At=Eye+Axis*Depth+Unit*(Cam->GetActorRightVector()*X+Cam->GetActorUpVector()*(450.-285.));
        Mesh->SetWorldTransform(FTransform(Pose,At,FVector(Size*Unit/(DiceTable::Half*2))));
        Mesh->SetHiddenInGame(false);
    }
    // A press meant for the last sentence must not take the dice.
    if(V.RevealAge<.8f) return;
    auto Down=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    auto Select=[&](int32 I){
        if(I==V.Pick || !Kinds.IsValidIndex(I)) return;
        V.Pick=I;
        V.PickAt=V.RevealAge;
        Chime(440.f,.03f);
    };
    if(Down(EKeys::LeftMouseButton)){
        for(const auto Hit:Floor.Hits) if(Hit.Contains(Pointer)){
            if(Hit.Action==EFloorAction::DeskPick){Select(Hit.Arg);return;}
            if(Hit.Action==EFloorAction::DeskConfirm){KeepNewDice();return;}
        }
    }
    if(Down(EKeys::Left)) Select(V.Pick-1);
    else if(Down(EKeys::Right)) Select(V.Pick+1);
    else if(Down(EKeys::Enter)) KeepNewDice();
}

void AAfterHoursMode::KeepNewDice()
{
    for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    Chime(523.25f,.09f);
    StartFloor();
    StoryView.Guard=.18f;
}

void AAfterHoursHUD::DrawReveal(AAfterHoursMode& G)
{
    using P=FVector2D;
    using C=FLinearColor;
    using A=EFloorAction;
    FCombatPaint B(Canvas);
    auto& F=G.Floor;
    const auto& V=G.StoryView;
    const auto Kinds=FChapters::Dice(V.Chapter);
    static constexpr Story::FLine Heading={TEXT("加入骰池"),TEXT("Added to the pool")};
    static constexpr Story::FLine Attack={TEXT("攻击"),TEXT("Attack")}, Guard={TEXT("防御"),TEXT("Defense")};
    static constexpr Story::FLine Take={TEXT("收下"),TEXT("Keep")};
    auto Hit=[&](P At,float W,float H,A Action,int32 Arg){
        const FFloorHit Item{B.Pt(At),P(W,H)*(.5*B.L.S),Action,Arg};
        F.Hits.Add(Item);
        return Item.Contains(G.Pointer);
    };
    B.FloatingLabel(Story::Say(Heading),{0,62},34,B.Paper,600);
    // Names and rules are broken to the column, never shrunk into one line.
    auto Wrapped=[&](const FString& Text,double X,double Y,C Tint){
        const float Px=FMath::Max(11.f,20*B.L.S), Limit=350*B.L.S;
        const FString Closing=TEXT("，。；：、）,.;:)");
        FString Row;
        int32 Break=INDEX_NONE, At;
        auto Put=[&](const FString& Line){B.Label(Line,{X,Y},20,Tint,356);Y+=29;};
        for(TCHAR Ch:Text){
            Row.AppendChar(Ch);
            if(B.Pen.Width(Row,Px)>Limit && !Closing.FindChar(Ch,At) && Row.Len()>1){
                const int32 Cut=Break>Row.Len()/2?Break:Row.Len()-1;
                Put(Row.Left(Cut));
                Row=Row.Mid(Cut);
                Break=INDEX_NONE;
            }
            if(Closing.FindChar(Ch,At)) Break=Row.Len();
        }
        if(!Row.IsEmpty()) Put(Row);
    };
    for(int32 I=0;I<Kinds.Num();++I){
        const FFloorDie Die(Kinds[I]);
        const double X=(I-(Kinds.Num()-1)*.5)*400.;
        const bool Over=Hit({X,470},380,590,A::DeskPick,I);
        const bool Picked=I==V.Pick;
        B.Bar({X,598},380,340,C(.002f,.006f,.009f,Picked || Over?.86f:.72f),16);
        B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),{X,458},Picked?34:29,340);
        const bool Guards=FFloorDie::Guards(Die.Kind);
        const C Hue=Guards?B.Ice:B.Gold;
        B.Mark(Guards?ECombatIcon::Shield:ECombatIcon::Sword,{X-34,514},24,Hue);
        B.Label(Story::Say(Guards?Guard:Attack),{X+14,514},20,Hue,120);
        for(int32 Face=0;Face<6;++Face) B.Face(Die.Faces[Face]-'0',{X+(Face-2.5)*46.,566},36,B.Paper);
        Wrapped(Die.Info(),X,622,B.Paper);
    }
    const P Action(0,824);
    const bool Hot=Hit(Action,240,60,A::DeskConfirm,0);
    B.Bar(Action,240,56,C(.002f,.006f,.009f,.86f),14);
    B.FloatingLabel(Story::Say(Take),Action-P(0,Hot?3:0),28,Hot?B.Gold:B.Paper,200);
    // Arriving out of the dark the story ended in.
    if(V.RevealAge<.45f) DrawRect(C(0,0,0,1-V.RevealAge/.45f),0,0,Canvas->SizeX,Canvas->SizeY);
}

void AAfterHoursMode::ChapterCheck()
{
    auto& V=StoryView;
    if(Time<1.f || FScreenshotRequest::IsScreenshotRequested()) return;
    if(ChapterShot>=ChapterShots.Num()){
        if(Time>PhaseAt){
            UE_LOG(LogTemp,Display,TEXT("CHAPTER: check complete %d"),ChapterShots.Num());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const bool Replay=ChapterShots[ChapterShot]<0;
    const int32 Id=FMath::Abs(ChapterShots[ChapterShot]);
    auto Shoot=[&](const FString& Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,true,false);
    };
    const TCHAR* Tongue=bEnglish?TEXT("en"):TEXT("zh");
    if(Replay){
        auto& S=Floor.Atlas;
        if(V.Busy()){
            if(V.Shot.Kind==EShot::Chapter && V.Fade<0 && V.Shot.Speaking() && V.Shot.LineAge>.5f)
                V.Shot.Advance(0,true,false);
        }else if(ChapterShotLast==INDEX_NONE){
            if(Opening>=0 || bRolling || bDrawing || bHold || bDragPending || Time<PhaseAt) return;
            StowRack();
            Floor.bSelecting=true;
            Floor.Menu=FFloorPlay::EMenu::Home;
            Floor.Chapters=FChapters{};
            Floor.Chapters.Show(Id);
            FloorAction(EFloorAction::Atlas);
            const int32 Kind=FChapters::Dice(Id)[0];
            for(int32 I=0;I<S.Capacity;++I) if(S.KindAt(I)==Kind){FloorAction(EFloorAction::AtlasPick,I);break;}
            // Picking it moved the cursor off another die, not off this one.
            ChapterShotLast=0;
            PhaseAt=Time+1.f;
        }else if(Time>=PhaseAt && ChapterShotLast<3){
            if(ChapterShotLast==0) Shoot(FString::Printf(TEXT("Atlas_new%02d_%s.png"),Id,Tongue));
            else if(ChapterShotLast==1) FloorAction(EFloorAction::ReplayWorld,Id);
            else Shoot(FString::Printf(TEXT("Atlas_back%02d_%s.png"),Id,Tongue));
            ++ChapterShotLast;
            PhaseAt=Time+1.f;
        }else if(Time>=PhaseAt){
            UE_LOG(LogTemp,Display,TEXT("CHAPTER: %d replayed, menu=%d"),Id,int(Floor.Menu));
            ++ChapterShot;
            ChapterShotLast=INDEX_NONE;
            // Back to a run for whatever is checked next.
            StartFloor();
            PhaseAt=Time+1.5f;
        }
        return;
    }
    if(!V.Busy()){
        // Wait out the opening of the run the last hand-over started.
        if(Opening>=0 || Floor.Act.On() || bRolling || bDrawing || bHold || bDragPending || Time<PhaseAt) return;
        auto& R=Floor.Route;
        R.bCombat=false;
        R.bEnded=true;
        R.bWon=false;
        R.HP=0;
        Floor.Hero=Id<=FChapters::Role?(Id-1)/3:0;
        Floor.Chapters=FChapters{};
        Floor.Chapters.Reached=FChapters::Bit(Id);
        V.bCard=true;
        V.CardAge=1.f;
        ChapterShotLast=INDEX_NONE;
        FloorAction(EFloorAction::Restart);
        if(!V.Busy()){
            UE_LOG(LogTemp,Error,TEXT("CHAPTER: %d did not start: select=%d roll=%d draw=%d hold=%d drag=%d lesson=%d next=%d opening=%.2f"),Id,
                int(Floor.bSelecting),int(bRolling),int(bDrawing),int(bHold),int(bDragPending),int(Floor.Lesson.Active()),
                Floor.Chapters.Next(Floor.Hero),Opening);
            ++ChapterShot;
        }
        return;
    }
    if(V.Shot.Kind==EShot::Chapter && V.Fade<0){
        if(V.Shot.Line<V.Shot.Lines.Num() && V.Shot.LineAge>=1.f && V.Shot.Line!=ChapterShotLast){
            ChapterShotLast=V.Shot.Line;
            Shoot(FString::Printf(TEXT("Chapter%02d_%d_%s.png"),Id,V.Shot.Line,Tongue));
        }else if(V.Shot.Line==ChapterShotLast && V.Shot.Speaking()) V.Shot.Advance(0,true,false);
    }else if(V.bReveal){
        if(V.RevealAge>=1.9f && ChapterShotLast!=99){
            ChapterShotLast=99;
            Shoot(FString::Printf(TEXT("Chapter%02d_dice_%s.png"),Id,Tongue));
        }else if(V.RevealAge>=2.3f){
            ++ChapterShot;
            KeepNewDice();
            PhaseAt=Time+1.5f;
        }
    }
}
