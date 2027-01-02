#include "AfterHoursMode.h"
#include "Scenery.h"
#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

using namespace DiceTable;

namespace DiceTable::RoomMotion
{
    using ActType=FFloorPlay::FRoomAct::EKind;
    constexpr double Rate=8.6; // 99.6% of the way in 0.9 seconds
    constexpr float FrameLimit=1.f/30.f;
    constexpr double StockSide=4.9;
    constexpr int32 Columns=48, Rows=20;

    // Exact critically damped step. Retargeting preserves velocity. Only trim
    // velocity if it would carry us past a newly chosen, nearer destination.
    static double Approach(double Now,double Goal,double& Velocity,double Dt)
    {
        const double Delta=Now-Goal;
        if(Velocity*Delta<0 && FMath::Abs(Velocity)>Rate*FMath::Abs(Delta)) Velocity=-Rate*Delta;
        const double Drift=(Velocity+Rate*Delta)*Dt;
        const double Decay=FMath::Exp(-Rate*Dt);
        Velocity=(Velocity-Rate*Drift)*Decay;
        return Goal+(Delta+Drift)*Decay;
    }

    static float Ease(float A,float B,float T){return FMath::SmoothStep(A,B,T);}

    constexpr int32 ScrapeRate=32000;
    static TArray<int16> Scrape()
    {
        constexpr int32 Samples=4000;
        TArray<int16> Noise;
        Noise.SetNumUninitialized(Samples);
        FRandomStream Grain(907);
        float Low=0;
        for(int32 I=0;I<Samples;++I){
            const float T=float(I)/Samples;
            const float Sample=Grain.FRandRange(-1.f,1.f);
            Low+=.38f*(Sample-Low);
            Noise[I]=int16(23500*(Sample-Low)*FMath::Sin(PI*T)*(.68f+.3f*FMath::Sin(63*T+21*T*T)));
        }
        return Noise;
    }
}

UProceduralMeshComponent* AAfterHoursMode::RoomMesh()
{
    auto* Actor=GetWorld()->SpawnActor<AActor>();
    auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
    Actor->SetRootComponent(Mesh);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetHiddenInGame(true);
    Mesh->RegisterComponent();
    SceneActors.Add(Actor);
    return Mesh;
}

void AAfterHoursMode::UpdateRoom(float Dt)
{
    using namespace RoomMotion;
    const auto& R=Floor.Route;
    auto& View=RoomView;
    // An input can enter a room in this very tick. Resolve it before the
    // first pour, even when two consecutive visits share the same scenery.
    if(!Floor.Act.On() && !R.bCombat) SyncScene();
    if(Opening>=0) return;
    const bool Inside=!Floor.bSelecting && !R.bCombat && !R.IsMap() && !R.bEnded &&
        View.Eyes.Num() && R.Map.IsValidIndex(R.Current) &&
        ((Scene.Site==ESite::Shop && R.InShopRoom()) ||
         (Scene.Site==ESite::Lounge && R.Map[R.Current].Type==FFloorRoute::ERoom::Rest));
    if(!Inside){
        if(View.bInside){
            PoseCamera();
            View.bInside=false;
            View.Stop=INDEX_NONE;
            for(auto& Mesh:StockDice) Mesh->SetHiddenInGame(true);
        }
        View.Labels=1;
        View.Remaining=0;
        return;
    }
    const float Step=FMath::Min(Dt,FrameLimit);
    if(!View.bInside){
        View.bInside=true;
        View.Speed=FRotator::ZeroRotator;
        View.Velocity=FVector::ZeroVector;
        View.Labels=0;
        Cam->SetActorLocationAndRotation(View.Eyes[0]-View.Angles[0].Vector()*1.15,View.Angles[0]);
    }
    const auto& Act=Floor.Act;
    const EDesk Page=Act.On()?Act.Page:R.Desk();
    const int32 Target=Act.Kind==ActType::Rest?2:
        Page==EDesk::Pile || Page==EDesk::Carve || Page==EDesk::Swap?1:0;
    GlideRoom(Target,Step);
    const float Show=View.Remaining<.026f && !Act.On()?1.f:0.f;
    View.Labels+=(Show-View.Labels)*(1.f-FMath::Exp(-(Show>0?9.f:20.f)*Step));
    if(Scene.Site==ESite::Shop) UpdateCounter(Step);
}

void AAfterHoursMode::GlideRoom(int32 Target,float Dt)
{
    using namespace RoomMotion;
    auto& View=RoomView;
    const auto& Act=Floor.Act;
    const float Step=FMath::Min(Dt,FrameLimit);
    View.Stop=View.Eyes.IsValidIndex(Target)?Target:0;
    FVector Goal=View.Eyes[View.Stop];
    if(Act.Kind==ActType::Rest) Goal.Z-=2.1*Ease(.50f,.91f,Act.Age)-.55*Ease(.95f,1.35f,Act.Age);
    const FRotator Turn=View.Angles[View.Stop];
    FVector At=Cam->GetActorLocation();
    FRotator Facing=Cam->GetActorRotation();
    for(int32 J=0;J<3;++J) At[J]=Approach(At[J],Goal[J],View.Velocity[J],Step);
    Facing.Pitch=Approach(Facing.Pitch,Turn.Pitch,View.Speed.Pitch,Step);
    Facing.Yaw=Approach(Facing.Yaw,Facing.Yaw+FMath::FindDeltaAngleDegrees(Facing.Yaw,Turn.Yaw),View.Speed.Yaw,Step);
    Facing.Roll=0;
    Cam->SetActorLocationAndRotation(At,Facing);
    const auto Distance=[](FVector A,FRotator B,FVector C,FRotator D){
        return FVector::Dist(A,C)+(B-D).GetNormalized().GetManhattanDistance(FRotator::ZeroRotator);
    };
    const double Span=View.Eyes.Num()>1?Distance(View.Eyes[0],View.Angles[0],View.Eyes[1],View.Angles[1]):1.;
    View.Remaining=float(Distance(At,Facing,Goal,Turn)/FMath::Max(1.,Span));
}

int32 AAfterHoursMode::StockOption(int32 Slot) const
{
    using E=FFloorRoute::EAction;
    return Slot==3?Floor.Route.FindOption(E::BuyGear):Floor.Route.OptionFor(E::BuyDie,Slot,0);
}

void AAfterHoursMode::UpdateCounter(float Dt)
{
    using namespace RoomMotion;
    auto& V=Floor.View;
    auto& View=RoomView;
    const auto& R=Floor.Route;
    const bool Browsing=Floor.AtCounter() && !Floor.Act.On() && !Floor.bBag && !Floor.bGear && !bHelp;
    if(Browsing) V.Hover=INDEX_NONE;
    if(Browsing) for(const auto& Hit:Floor.Hits){
        if(Hit.Action==EFloorAction::DeskPick && Hit.Contains(Pointer)){V.Hover=Hit.Arg;break;}
    }
    const int32 Gear=StockOption(3);
    const float GearGoal=Browsing && Gear>=0?(Floor.Desk.Pick==Gear?1.f:V.Hover==Gear?.32f:0.f):0.f;
    View.GearLift+=(GearGoal-View.GearLift)*(1.f-FMath::Exp(-12.f*Dt));
    for(int32 J=0;J<3 && View.Goods.IsValidIndex(J);++J){
        auto& Item=View.Stock[J];
        if(!StockDice.IsValidIndex(J)){
            auto* Mesh=RoomMesh();
            Model(Mesh);
            StockDice.Add(Mesh);
        }
        auto* Mesh=StockDice[J].Get();
        if(!R.ShopDice.IsValidIndex(J) || (R.ShopSold&(1<<J))){
            if(Item.Kind>=0 && Item.SoldAge<.21f){
                if(!Item.SoldAge) Item.SoldFrom=Mesh->GetComponentTransform();
                Item.SoldAge+=Dt;
                const double Take=Ease(0,.21f,Item.SoldAge);
                FTransform Pose=Item.SoldFrom;
                Pose.AddToTranslation((View.Eyes[0]-View.Goods[J]).GetSafeNormal()*(Take*6.)+FVector(0,0,Take*2.));
                Pose.SetScale3D(Pose.GetScale3D()*(1.-Take));
                Mesh->SetWorldTransform(Pose);
                continue;
            }
            Mesh->SetHiddenInGame(true);
            Item=FRoomView::FStock{};
            continue;
        }
        const int32 Kind=R.ShopDice[J];
        const FQuat Base=FRotator(0,View.Angles[0].Yaw+18.-J*12.,0).Quaternion();
        if(Kind!=Item.Kind){
            DressDie(Mesh,FFloorDie(Kind).Faces,Kind,EDieGlaze::Neutral,FString());
            Item.Kind=Kind;
            Item.Pose=Base;
            Item.Lift=0;
            Item.bHeld=false;
        }
        const int32 Option=StockOption(J);
        const bool Selected=Browsing && Option>=0 && Floor.Desk.Pick==Option;
        const float Lift=Selected?1.f:Browsing && Option>=0 && V.Hover==Option?.24f:0.f;
        Item.Lift+=(Lift-Item.Lift)*(1.f-FMath::Exp(-12.f*Dt));
        if(!Selected) Item.bHeld=false;
        if(Selected && V.Drag==J && Item.bHeld) Item.Pose=V.Rotation[J];
        else if(!Item.bHeld){
            const FVector ToEye=(View.Eyes[0]-View.Goods[J]).GetSafeNormal();
            const FQuat Goal=Selected?FQuat::Slerp(Base,FQuat::FindBetweenNormals(Base.RotateVector(-FVector::ForwardVector),ToEye)*Base,.78):Base;
            Item.Pose=FQuat::Slerp(Item.Pose,Goal,1.-FMath::Exp(-10.*Dt)).GetNormalized();
        }
        if(Browsing) V.Rotation[J]=Item.Pose;
        // Support the low corner even while the player spins the lifted die.
        const FVector UpLocal=Item.Pose.UnrotateVector(FVector::UpVector).GetAbs();
        const double Raise=FMath::Max(2.65*Item.Lift,(UpLocal.X+UpLocal.Y+UpLocal.Z-1.)*StockSide*.5);
        Mesh->SetWorldTransform(FTransform(Item.Pose,View.Goods[J]+FVector(0,0,Raise),FVector(StockSide/(2*Half))));
        Mesh->SetHiddenInGame(false);
    }
    // The bag, gear and rules pages are laid over the shelf. Its goods come back when they are shut.
    if(Floor.bBag || Floor.bGear || bHelp) for(auto& Mesh:StockDice) Mesh->SetHiddenInGame(true);
}

// Drape in the counter's local plane. A flat crown clears each die, with
// softened shoulders falling to the lining and a hanging lip at the front.
void AAfterHoursMode::Drape(float Age)
{
    using namespace RoomMotion;
    const auto& Goods=RoomView.Goods;
    if(Goods.Num()<4 || RoomView.Angles.IsEmpty()) return;
    const bool First=!Curtain;
    if(First) Curtain=RoomMesh();
    const FVector Right=(Goods[3]-Goods[0]).GetSafeNormal2D();
    const FVector Away=Right.Cross(FVector::UpVector);
    const FVector Mid=(Goods[0]+Goods[3])*.5;
    const double Width=FVector::Dist2D(Goods[0],Goods[3])+18.;
    constexpr int32 Stride=Columns+1;
    Surface Sheet;
    Sheet.V.SetNumUninitialized(Stride*(Rows+1));
    for(int32 Y=0;Y<=Rows;++Y) for(int32 X=0;X<=Columns;++X){
        const double U=double(X)/Columns,V=double(Y)/Rows;
        const float Lag=float(.095*U+.064*V+.025*FMath::Sin(7*U+2*V));
        const double Fall=1.-Ease(.02f+Lag,.51f+Lag,Age);
        const double Lift=Ease(.80f+.31f*U+Lag*.32f,1.14f+.30f*U+Lag*.32f,Age);
        const double Air=Fall+Lift;
        const double Wave=FMath::Sin(48*U+2*V+Age*5)+.45*FMath::Sin(81*U-4*V-Age*7);
        const double Across=(U-.5)*Width;
        const double Deep=(V-.5)*16;
        const FVector Flat=Mid+Right*Across+Away*Deep;
        double Height=-2.05;
        for(int32 J=0;J<4;++J){
            const FVector Delta=Flat-Goods[J];
            const double Edge=FMath::Max(FMath::Abs(Delta.Dot(Right)),FMath::Abs(Delta.Dot(Away)));
            const double Crown=J==3?2.65:3.75;
            Height=FMath::Max(Height,Goods[J].Z-Mid.Z+Crown-
                (Crown+2.05)*FMath::SmoothStep(J==3?5.6:4.35,7.9,Edge));
        }
        // Keep the footprint fixed until raised clear of all four stands.
        const double Drift=FMath::SmoothStep(.22,.95,Air);
        Sheet.V[Y*Stride+X]=Flat+FVector::UpVector*(Height+Air*43+Wave*(.135+.86*Air)+
            .25*FMath::Sin(12*V+6*U+Age*4))+Drift*(Away*(4.*V-8.)-Right*(Lift*13.+Wave));
    }
    for(int32 Y=0;Y<=Rows;++Y) for(int32 X=0;X<=Columns;++X){
        const int32 K=Y*Stride+X;
        const FVector DX=(Sheet.V[K+(X<Columns)]-Sheet.V[K-(X>0)]).GetSafeNormal();
        const FVector DY=Sheet.V[K+(Y<Rows?Stride:0)]-Sheet.V[K-(Y>0?Stride:0)];
        Sheet.N.Add(DY.Cross(DX).GetSafeNormal());
        Sheet.Tangents.Emplace(DX,false);
        Sheet.UV.Emplace(double(X)/Columns,double(Y)/Rows);
        if(First && X && Y){
            Sheet.Tri(K-Stride-1,K-1,K);
            Sheet.Tri(K-Stride-1,K,K-Stride);
            Sheet.Tri(K-Stride-1,K,K-1);
            Sheet.Tri(K-Stride-1,K-Stride,K);
        }
    }
    if(First){
        Curtain->CreateMeshSection_LinearColor(0,Sheet.V,Sheet.Triangles,Sheet.N,Sheet.UV,{},Sheet.Tangents,false);
        Curtain->SetMaterial(0,DieFinish(TEXT("SetBlackCloth"),false));
    }else Curtain->UpdateMeshSection_LinearColor(0,Sheet.V,Sheet.N,Sheet.UV,{},Sheet.Tangents);
    Curtain->SetHiddenInGame(false);
}

bool AAfterHoursMode::BeginRoomAct(int32 Option)
{
    using E=FFloorRoute::EAction;
    using namespace RoomMotion;
    const auto& R=Floor.Route;
    if(R.bCombat || R.IsMap() || R.bEnded || !R.Options.IsValidIndex(Option)) return false;
    if(R.OptionPrice(Option)>R.Gold) return true;
    auto& A=Floor.Act;
    auto& Picked=Floor.Desk;
    const EDesk Page=Floor.Screen();
    if(Page==EDesk::Lounge && R.FindOption(E::Rest)==Option) A.Kind=ActType::Rest;
    else if(Floor.AtCounter() && R.FindOption(E::RerollShop)==Option) A.Kind=ActType::Veil;
    else if(Page==EDesk::Pile && R.FindOption(E::Copy)>=0){
        int32 Which=Floor.PickedBag();
        if(R.OptionForBag(Which)!=Option){
            Which=INDEX_NONE;
            for(int32 J=0;J<R.Bag.Num();++J) if(R.OptionForBag(J)==Option){Which=J;break;}
        }
        if(Which<0) return false; // Another way out of the room.
        Picked.Pick=Which;
        A.Subject=Which;
        A.Count=1;
        A.Pieces[0].Die=R.Bag[Which];
        A.Kind=ActType::Copy;
    }else if(Page==EDesk::Pile && (R.FindOption(E::Remove)>=0 || R.PendingRemoval()>=0)){
        // FloorCheck also uses Choose directly, without first clicking a model.
        int32 Which=Floor.PickedBag();
        if(R.OptionForBag(Which)!=Option){
            Which=INDEX_NONE;
            for(int32 J=0;J<R.Bag.Num();++J) if(R.OptionForBag(J)==Option){Which=J;break;}
        }
        if(Which<0) return false;
        if(R.InShopRoom() && R.RemovalPrice()>R.Gold) return true;
        Picked.Pick=Which;
        A.Subject=Which;
        A.Count=1;
        A.Kind=ActType::Toss;
    }else if(Page==EDesk::Carve || Page==EDesk::Swap){
        const bool Pair=Page==EDesk::Swap;
        const E Command=Pair?E::Exchange:E::Tune;
        if(Floor.ReadyOption()!=Option){
            int32 Side=INDEX_NONE,Other=INDEX_NONE;
            for(int32 J=0;J<6;++J) for(int32 K=Pair?0:1;K<(Pair?6:7);++K)
                if(R.OptionFor(Command,J,K)==Option){Side=J;Other=K;}
            if(Side<0) return false;
            Picked.Physical[0]=Picked.Face=Side;
            Picked.Want=Other;
            if(Pair) Picked.Physical[1]=Other;
        }
        A.Subject=R.Subject();
        A.Count=Pair?2:1;
        for(int32 J=0;J<A.Count;++J){
            auto& Piece=A.Pieces[J];
            Piece.Die=R.Bag[J?R.Partner():R.Subject()];
            Piece.Side=Picked.Physical[J]>=0?Picked.Physical[J]:J?Picked.Want:Picked.Face;
            Piece.Pip=Pair?R.Bag[J?R.Subject():R.Partner()].Faces[J?Picked.Face:Picked.Want]-'0':Picked.Want;
        }
        A.Kind=ActType::Cut;
    }else return false;
    A.Page=Page;
    A.Option=Option;
    Floor.View.Drag=INDEX_NONE;
    ResetHeld=0;
    return true;
}

void AAfterHoursMode::TickRoomAct(APlayerController* PC,float Dt)
{
    using namespace RoomMotion;
    auto& A=Floor.Act;
    auto& R=Floor.Route;
    const float Step=FMath::Min(Dt,FrameLimit);
    const float Before=A.Age;
    // Sample the previous rendered frame, just as the non-act tick does.
    if(bFloorCheck && FParse::Param(FCommandLine::Get(),TEXT("DeskCheck"))) DeskCheck(PC);
    A.Age+=Step;
    TickScene(Dt);
    UpdateRoom(Step);
    if(!Before){
        for(int32 J=0;J<A.Count;++J){
            if(!DisplayDice.IsValidIndex(J)){
                UE_LOG(LogTemp,Error,TEXT("DESK: missing display at act start"));
                A=FFloorPlay::FRoomAct{};
                return;
            }
            A.Pieces[J].From=DisplayDice[J]->GetComponentTransform();
        }
        if(A.Kind==ActType::Toss || A.Kind==ActType::Copy){
            if(Heap.IsValidIndex(A.Subject)) Heap[A.Subject]->SetHiddenInGame(true);
            for(auto& Glow:HeapGlows) Glow->SetHiddenInGame(true);
        }
    }
    if(A.Kind==ActType::Toss){
        const float T=A.Age;
        const double Lid=Ease(.08f,.44f,T)-Ease(.95f,1.20f,T);
        for(const auto& Part:SceneParts) if(Part.Name==TEXT("Lid")){
            const FVector Radius=RoomView.Bin-Part.Mesh->GetComponentLocation();
            const double Sign=Part.Axis.Cross(Radius).Z<0?-1.:1.;
            Part.Mesh->SetWorldRotation(FQuat(Part.Axis,Sign*Lid*1.83));
        }
        const auto& From=A.Pieces[0].From;
        const double Lift=Ease(0,.26f,T);
        const double Fly=Ease(.23f,.86f,T);
        const double Drop=Ease(.77f,1.01f,T);
        const bool Missing=RoomView.Bin.IsNearlyZero();
        const FVector Raised=From.GetLocation()+FVector::UpVector*(Lift*3.4);
        FVector At=Missing?Raised-FVector::UpVector*(Fly*10.):
            FMath::Lerp(Raised,RoomView.Bin,Fly)+FVector::UpVector*(27.*Fly*(1.-Fly)+4.*Fly-Drop*9.);
        const FQuat Spin=FQuat(FVector(.55,.75,.37).GetSafeNormal(),.21*Lift+7.2*Fly+2.3*Drop);
        const FVector Size=FMath::Lerp(From.GetScale3D(),FVector(1),double(Ease(.14f,.66f,T)))*
            (1.-Ease(Missing?.42f:.93f,1.01f,T));
        DisplayDice[0]->SetWorldTransform(FTransform(Spin*From.GetRotation(),At,Size));
        DisplayDice[0]->SetHiddenInGame(T>=1.01f);
        if(Before<1.17f && T>=1.17f) Chime(116,.19f);
        if(Before<1.32f && T>=1.32f) Chime(86,.15f);
    }else if(A.Kind==ActType::Veil) Drape(A.Age);
    else if(A.Kind==ActType::Copy) Reflect(Before,A.Age);
    else if(A.Kind==ActType::Cut){
        for(int32 J=0;J<A.Count;++J){
            const float Offset=J*A.CutSpan;
            if(A.Age>=Offset && Before<Offset+A.CutSpan) Engrave(J,Before-Offset,A.Age-Offset);
        }
    }else if(A.Kind==ActType::Rest){
        const float Light=1.f-.94f*Ease(.64f,1.63f,A.Age);
        for(const auto& Lamp:SceneLamps) Lamp.Light->SetIntensity(Lamp.Candela*Light);
    }

    if(!A.bDone && A.Age>=A.Commit()){
        A.bDone=true;
        const int32 HP=R.HP;
        // The menu chime would otherwise play twice inside the bin.
        const bool WasQuiet=bQuiet;
        bQuiet=true;
        A.bCommitting=true;
        FloorAction(EFloorAction::Choose,A.Option);
        if(A.Kind==ActType::Toss && R.PendingRemoval()>=0)
            FloorAction(EFloorAction::Choose,R.FindOption(FFloorRoute::EAction::ConfirmRemove));
        A.bCommitting=false;
        bQuiet=WasQuiet;
        A.Heal=R.HP-HP;
        // Keep map/gear overlays out of the HUD until the tail has played.
        // The bag, hp, shop and currency already contain the committed result.
        A.Exits=MoveTemp(R.Destinations);
        A.Pending=R.PendingGear;
        R.PendingGear=INDEX_NONE;
        if(A.Kind==ActType::Veil) UpdateCounter(0);
        if(bFloorCheck) ++DeskTest.Commits;
        UE_LOG(LogTemp,Display,TEXT("DESK: act=%d committed at %.3f choice=%d"),int32(A.Kind),A.Age,A.Option);
    }
    if(A.Age<A.Duration()) return;
    if(Curtain) Curtain->SetHiddenInGame(true);
    for(auto& Tool:CarvingTools) Tool->SetHiddenInGame(true);
    if(Twin) Twin->SetHiddenInGame(true);
    if(TwinFrame) TwinFrame->SetHiddenInGame(true);
    if(A.Kind!=ActType::Cut || !A.Exits.IsEmpty()) for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    if(A.Kind==ActType::Rest) for(const auto& Lamp:SceneLamps) Lamp.Light->SetIntensity(Lamp.Candela);
    R.Destinations=MoveTemp(A.Exits);
    R.PendingGear=A.Pending;
    A=FFloorPlay::FRoomAct{};
    Floor.Hits.Reset();
    UpdateRoom(0);
    SyncHeap();
}

UProceduralMeshComponent* AAfterHoursMode::RoomTool(const FSet& Set)
{
    auto* Mesh=RoomMesh();
    int32 Section=0;
    for(const auto& Entry:Set.Parts[0].Skin){
        const auto& Skin=Entry.Value;
        Mesh->CreateMeshSection_LinearColor(Section,Skin.V,Skin.Triangles,Skin.N,Skin.UV,{},Skin.Tangents,false);
        Mesh->SetMaterial(Section++,DieFinish(*Entry.Key,false));
    }
    return Mesh;
}

// Tools are built in die-local centimetres. X runs along the edge, Y down
// the face and Z out of the cut. Both dice use this same set, sequentially.
void AAfterHoursMode::Engrave(int32 Index,float Before,float Age)
{
    using namespace RoomMotion;
    if(CarvingTools.IsEmpty()){
        auto AddTool=[&](const FSet& Set){CarvingTools.Add(RoomTool(Set));};
        FSet Knife,Brush;
        Knife.On(TEXT("SetSteel")).Taper(TArray<FVector>{{0,0,.02},{.23,0,.07},{.94,0,.20}},.014,.092);
        Knife.On(TEXT("SetBronze")).Box({.95,0,.20},{.19,.28,.29},FRotator(10,0,0));
        Knife.On(TEXT("SetOldOak")).Ball({1.65,0,.33},{.81,.19,.19},FRotator(10,0,0));
        Knife.On(TEXT("SetEbony")).Box({1.17,0,.24},{.09,.29,.29},FRotator(10,0,0));
        AddTool(Knife);
        Brush.On(TEXT("SetOldOak")).Box({.04,0,.39},{2.38,2.38,.34},FRotator::ZeroRotator,.11);
        Brush.On(TEXT("SetBronze")).Box({.03,0,.25},{2.32,2.34,.11});
        Brush.On(TEXT("SetEbony")).Ball({1.94,0,.46},{1.26,.27,.20});
        for(int32 J=0;J<36;++J){
            const double Y=(J-17.5)*.064;
            Brush.On(J%5?TEXT("SetRope"):TEXT("SetLinen")).Box(
                {-.05+.038*FMath::Sin(7.*J),Y,.122},{2.24,.066,.21},FRotator::ZeroRotator,.018);
        }
        AddTool(Brush);
        for(int32 J=0;J<12;++J){
            FSet Chip;
            Chip.On(J%3?TEXT("SetLinen"):TEXT("SetGilt")).Box({0,0,0},{.064,.024,.018},FRotator::ZeroRotator,.004);
            AddTool(Chip);
        }
    }
    auto& Piece=Floor.Act.Pieces[Index];
    auto* Die=DisplayDice[Index].Get();
    const auto& From=Piece.From;
    const FVector Toward=(Cam->GetActorLocation()-From.GetLocation()).GetSafeNormal();
    const FVector Right=Cam->GetActorUpVector().Cross(-Toward).GetSafeNormal();
    const FVector Down=Toward.Cross(Right);
    const FQuat Lean=FQuat(Right,.46)*FQuat(Down,.53);
    const FVector N=Faces[Piece.Side];
    const FVector U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
    FQuat Flat=FRotationMatrix::MakeFromXZ(Toward,-Down).ToQuat()*FRotationMatrix::MakeFromXZ(N,U).ToQuat().Inverse();
    if(Piece.Die.Faces[Piece.Side]<='6' && Piece.Pip<=6){
        // Keep the nearest square orientation instead of untwisting a full half turn.
        const FQuat Aligned=Flat;
        for(int32 J=1;J<4;++J){
            const FQuat Other=FQuat(Toward,J*UE_DOUBLE_PI*.5)*Aligned;
            if(Other.AngularDistance(From.GetRotation())<Flat.AngularDistance(From.GetRotation())) Flat=Other;
        }
    }
    const double Out=Ease(0,.36f,Age),Back=Ease(1.25f,1.6f,Age);
    const FQuat Pose=FQuat::Slerp(FQuat::Slerp(From.GetRotation(),Lean*Flat,Out),Flat,Back).GetNormalized();
    const double Scale=From.GetScale3D().X;
    const FVector Center=From.GetLocation()+(Toward*.54-Down*.34)*(Out-Back);
    Die->SetWorldTransform(FTransform(Pose,Center,From.GetScale3D()));
    const FQuat Basis=Lean*FRotationMatrix::MakeFromXY(Right,Down).ToQuat();
    const FVector Point=Center+Basis.RotateVector(FVector(0,0,Half*Scale));
    auto Place=[&](int32 Tool,FVector Offset,FRotator Angle,double Size){
        auto* Mesh=CarvingTools[Tool].Get();
        Mesh->SetHiddenInGame(Size<=.001);
        if(Size>.001) Mesh->SetWorldTransform(FTransform(Basis*Angle.Quaternion(),
            Point+Basis.RotateVector(Offset*Scale),FVector(Scale*Size)));
    };
    const double Stroke=FMath::Clamp((Age-.355)/.17,0.,3.);
    const double Saw=FMath::Sin(Stroke*UE_DOUBLE_PI);
    const double Reach=Ease(.16f,.37f,Age)-Ease(.83f,1.04f,Age);
    const double Z=.012+.09*(1.-FMath::Cos(Stroke*UE_DOUBLE_PI));
    Place(0,{(1.-Reach)*4.6-.33*Saw,.27*(Stroke-1.5),Z+(1.-Reach)*.57},
        FRotator(6,-17.+Saw*4.,0),Ease(.16f,.29f,Age)-Ease(.88f,1.04f,Age));
    for(int32 J=0;J<3;++J){
        const float On=.36f+.17f*J;
        if(Before<On && Age>=On) PlayPCM(Scrape(),ScrapeRate,.085f);
    }
    const double Sweep=Ease(.84f,1.02f,Age)-Ease(1.075f,1.32f,Age);
    Place(1,{(1.-Sweep)*5.2,.3*(1.-Sweep),.034+.44*(1.-Sweep)},
        FRotator(0,5.-5.*Sweep,0),Ease(.84f,.96f,Age)-Ease(1.17f,1.32f,Age));
    for(int32 J=0;J<12;++J){
        const double T=FMath::Clamp((Age-.38-.17*(J/4)-.019*(J%4))/.28,0.,1.);
        const double Dust=Ease(.96f,1.08f,Age);
        Place(2+J,{-.12-T*(.26+.045*(J%5))-.6*Dust,.24*(J/4-1)+.32*T*FMath::Sin(J*7.),
            .046+.93*T*(1.-T)},FRotator(0,71.*J+229.*T,40.*T),T>0?1.-Dust:0.);
    }
    // Remove the gold preview first. Only the brush may change the print.
    if(Before<=0){
        if(Die->GetNumSections()>5) Die->ClearMeshSection(5);
        DressDeskDie(Die,Piece.Die);
    }
    if(!Piece.bCut && Age>=Floor.Act.CutAt){
        Piece.bCut=true;
        Piece.Die.Faces[Piece.Side]=TCHAR('0'+Piece.Pip);
        DressDeskDie(Die,Piece.Die);
        MarkFace(Index,Piece.Side,true);
    }
    if(Before<1.29f && Age>=1.29f) Chime(660,.056f);
    if(Before<1.47f && Age>=1.47f) Die->ClearMeshSection(5);
}
