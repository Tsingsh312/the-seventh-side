#pragma once
#include "DiceRound.h"
#include "FloorRoute.h"
#include "FloorGear.h"
#include "FloorDice.h"
#include "RivalRules.h"

namespace DiceTable
{
    enum class EFloorAction : uint8 {
        Help, Bag, Back, Page, Choose, Restart, Cast, Toss, Modify, Remember,
        PutBack, KeepDie, SelectHero, StartRun, Teach, SkipLesson, Heroes, Settings, Home, SetOption, Quit, Gear, GearTake, GearSkip, GearPage, Reference,
        Pause, Resume, SaveRun, LoadRun, LeaveRun, ConfirmLeave, SaveAndLeave,
        Atlas, AtlasGroup, AtlasPage, AtlasPick, Difficulty, Archives,
        DeskPick, DeskFace, DeskWant, DeskConfirm,
        ReplayWorld, TalkDo, TalkAsk, TalkLeave, BoonCard, BoonSub, BoonBack, BoonSkip
    };

    inline FVector2D ReferenceSize(float Half){
        const float Width=FMath::Clamp(Half*.27f,158.f,220.f);
        return {Width,FFloorHeroes::ComboCount*(Width<187?33:36)+105.};
    }

    // HUD and mouse share the same rectangles even at non-16:9 resolutions.
    struct FFloorHit {
        FVector2D Center, HalfSize;
        EFloorAction Action;
        int32 Arg;
        bool Contains(FVector2D P) const {
            return FMath::Abs(Center.X-P.X)<=HalfSize.X && FMath::Abs(Center.Y-P.Y)<=HalfSize.Y;
        }
    };

    struct FDieDisplay {
        int32 Slot=INDEX_NONE, Hover=INDEX_NONE, Drag=INDEX_NONE, Focus=INDEX_NONE;
        FVector2D Last=FVector2D::ZeroVector;
        static constexpr int32 Max=25;
        FVector2D Spin[2]={FVector2D::ZeroVector,FVector2D::ZeroVector};
        FVector Sight[2]={FVector::ZeroVector,FVector::ZeroVector};
        int32 Marked[2]={INDEX_NONE,INDEX_NONE}, Active=0;
        bool bPreview[2]={};
        float Built[Max]={};
        FTransform Arrival[5]={};
        bool bArriving[5]={};
        FQuat Rotation[Max]={}, Goal[Max]={};
        bool bTurning[Max]={};
        float Glow[Max]={}, Opened=0;
        FString Faces[Max];
        int32 Kinds[Max]={};
        bool bShown=false;
        FDieDisplay(){for(int32 I=0;I<Max;++I) Rotation[I]=Goal[I]=FQuat::Identity;}
    };

    using EDesk=FFloorRoute::EDesk;
    // One model on a table screen, in the HUD's 1200 x 900 units.
    struct FStageDie {
        FFloorDie Die;
        FVector2D At;
        float Size;
    };
    // What the player has pointed out so far. Nothing is spent before confirm.
    // Pick is an option on an offer and a bag index on the pile. Want is the
    // new pip when carving and the partner's face when swapping.
    struct FDeskPick {
        int32 Pick=INDEX_NONE, Face=INDEX_NONE, Want=INDEX_NONE;
        // Choices fold equal numbers together. The engraving stays on this physical side.
        int32 Physical[2]={INDEX_NONE,INDEX_NONE};
    };

    // Display copies use the same finish and pip geometry as the live rack.
    // The selected model and the strip have separate poses.
    struct FDiceAtlas {
        static constexpr int32 PerPage=10, Pages=13, Capacity=Pages*PerPage;
        int32 Cursor=0, Hover=INDEX_NONE;
        bool bTurning=false;
        FVector2D Last=FVector2D::ZeroVector;
        FQuat Pose=FQuat::Identity;
        float Focus[PerPage]={};
        int32 Rendered[PerPage+1]={};
        int32 Page() const {return Cursor/PerPage;}
        static int32 KindAt(int32 Index);
        static int32 At(int32 Index){return KindAt(Index);}
        static int32 GroupStart(int32 Group){return Group==0?0:40+(Group-1)*30;}
        static double StripX(int32 Cell){return (Cell-4.5)*111.;}
    };

    // A press belongs to one stationary die. It resolves once, on release or
    // when the hold threshold is crossed, whichever comes first.
    struct FDiePress {
        enum class EIntent : uint8 { None, Keep, Inspect };
        static constexpr float HoldSeconds=.32f;
        int32 Slot=INDEX_NONE;
        float Elapsed=0;
        void Begin(int32 Index){Slot=Index; Elapsed=0;}
        void Cancel(){Slot=INDEX_NONE; Elapsed=0;}
        EIntent Update(float Dt,int32 UnderPointer,bool Held,bool Released,bool CanKeep){
            if(Slot<0 || UnderPointer!=Slot || (!Held && !Released)){
                Cancel();
                return EIntent::None;
            }
            Elapsed+=Dt;
            const bool Inspect=Elapsed>=HoldSeconds;
            if(!Inspect && Held) return EIntent::None;
            Cancel();
            return Inspect?EIntent::Inspect:CanKeep?EIntent::Keep:EIntent::None;
        }
    };

    // The HUD and simulation sample the same phase deadlines, including pauses.
    struct FCombatTiming {
        static constexpr float Collect=.44f;
        // The gathering of a throw takes .16 s longer than the old flick did.
        // The rival's own two waits give that back, and the showing of its
        // roll a little more, for the player's two.
        static constexpr float Intent=.78f+Collect;
        static constexpr float RivalStart=.56f, RivalNext=.32f, RivalAgain=.38f;
        static constexpr float Strike=.94f;
        static constexpr float Impact=1.16f;
        static constexpr float Finish=1.48f;
        // One die raising one of its own faces, after the blows have landed.
        static constexpr float Growth=.98f;
        // A copied die lifting off its original and landing in the bag.
        static constexpr float Copy=1.24f, CopyLand=1.02f;
    };

    // One face of a die taking a new number. Side indexes the printed faces.
    struct FFaceShift { int32 Side, Was, Now; };

    // Only stable player decision points may request a focus. Dismissing a
    // focus consumes a press, never the action shown underneath it.
    struct FFloorLesson
    {
        enum class ECue : uint8 { None, Throw, Keep, Resolve };
        ECue Cue=ECue::None;
        float Age=0, FadeOut=-1;
        bool Active() const {return Cue!=ECue::None;}
        float Opacity() const {
            const float In=FMath::SmoothStep(.0f,.22f,Age);
            return In*(1-FMath::SmoothStep(.0f,.14f,FadeOut));
        }
        void Show(ECue Next){Cue=Next; Age=0; FadeOut=-1;}
        void Dismiss(){
            if(Active() && FadeOut<0) FadeOut=0;
        }
        void Tick(float Dt){
            if(!Active()) return;
            if(FadeOut<0) Age+=Dt;
            else if((FadeOut+=Dt)>=.14f) Show(ECue::None);
        }
    };

    // Equipment has no slot or kind. An off-table edit has a kind but no slot.
    struct FProcCue {
        int32 Slot, Kind, Targets;
        FString Line;
        int32 Gear=INDEX_NONE;
        // A die that recuts itself turns each changed face to the camera.
        // Faces is the full print before the first of them.
        TArray<FFaceShift> Shifts={};
        FString Faces=FString();
        TArray<int32> After={}; // Full table after just this edit, including off-table relays.
        static constexpr int32 Law=-2; // Kind of the opponent's rule. No slot, no gear.
        static constexpr float Duration=.42f;
        float Step() const {return Shifts.Num()>3?.22f:.38f;}
        float Span() const {
            return Kind==Law?.86f:Shifts.Num()?Step()*Shifts.Num()+.10f:Gear<0 && Targets?.68f:Duration;
        }
    };

    // A face raised for good by the strike. Slots grow one after another.
    struct FGrowth {
        int32 Slot;
        FFaceShift Shift;
        FString Faces;
    };

    // What one strike actually did. Written once by ApplyStrike, read by the HUD.
    // Never recompute it from Result: shields and pierce have moved on by then.
    struct FStrikeReceipt {
        int32 ShieldBefore=0, Absorbed=0, ShieldLeft=0, ShieldGrant=0;
        int32 Pierce=0, Hit=0, Blocked=0, HpLoss=0;
        bool bAnswered=false; // The enemy struck back and raised its next shield.
    };

    struct FFloorPlay {
        FStrikeReceipt Strike;
        FFloorLesson Lesson;
        bool bWaitForResetRelease=false;
        FDieDisplay View;
        FDiePress DiePress;
        FFloorRoute Route;
        FFloorHand Hand;
        FFloorChain Chain;
        FFloorResult Result;
        TArray<int32> RivalFirst;
        int32 RivalKeep=0, Hit=0, HpLoss=0;
        // Sum of the rival's guard dice this round. It goes up after the
        // player's strike and lasts until the next one replaces it.
        int32 RivalGuard=0;
        int32 Hero=0;
        enum class EMenu:uint8 {Home, Settings, Heroes, Pause, Leave, Atlas, Archives};
        FDiceAtlas Atlas;
        EMenu Menu=EMenu::Home;
        bool bPaused=false, bHasSave=false;
        int32 MenuIndex=0;
        FVector2D MenuPointer=FVector2D::ZeroVector;
        FString Notice;
        float NoticeUntil=0;
        bool bSelecting=false, bLesson=false, bGear=false;
        int32 GearPage=0;
        int32 GearPages() const {
            TSet<int32> Kinds;
            for(int32 Id:Route.Gear) Kinds.Add(Id);
            return FMath::Max(1,(Kinds.Num()+5)/6);
        }
        int32 Incoming=0, Taken=0, Page=0, Damage=0, Lost=0, Guarded=0;
        int32 Seed=0;
        int32 Level=0, Unlocked=0, Records=0;
        // Pages ever read, and where the archive and the open page stand.
        int32 Pages=0, ArchiveSide=0, ArchiveId=INDEX_NONE;
        int32 TaleLines=1;
        float TaleAge=0;
        double TaleGuard=0;
        // Where the boon page stands. Not saved: a load comes back to the three.
        int32 BoonPick=INDEX_NONE, BoonDie=INDEX_NONE, BoonSide=INDEX_NONE;
        // A run has ended before on this save. The first one has no boon.
        bool bPlayedBefore=false;
    // A boon was just taken or passed up, so the opening needs no still lead.
    bool bBoonSeen=false;
    // The prologue is playing and the painting comes after it.
    bool bPaintNext=false;
        // Sentences of the room talk on the page, and whether it was asked back.
        int32 TalkShown=1;
        bool bTalkAsked=false;
        // The talk page's paper, easing from one height to the next.
        // Lines on a scene fade up; those before InkFrom are already there.
        int32 InkKey=INDEX_NONE, InkFrom=0, InkTo=0;
        double InkAt=0;
        // 0 while a talk is level, then seconds since it ended; -1 when at rest.
        float TalkDrop=-1;
        // Seconds since the head began to lift into a talk, and from where.
        float TalkRise=0;
        FTransform TalkFrom=FTransform::Identity;
        // What was on screen when the talk ended, so it can fade away.
        TArray<const TCHAR*> PartLines;
        bool bPartAsked=false, bPartFirst=false;
        int32 PartShown=1;
        bool bTaleGlide=false;
        FTransform TaleFrom=FTransform::Identity;
        // Deepest layer each hero has cleared. It decides which dice turn up.
        int32 Depth[FFloorHeroes::HeroCount]={};
        int32 Deepest() const {
            int32 Best=0;
            for(int32 D:Depth) Best=FMath::Max(Best,D);
            return Best;
        }
        // Story chapters reached and shown. Dice follow the shown ones.
        FChapters Chapters;
        // New dice that were on an offer just now. The next choice clears them.
        TArray<int32> Glimpsed;
        bool Known(int32 Kind) const {return Chapters.Has(Kind);}
        // Dice in play for one hero, and how many there are in all.
        FIntPoint PoolOf(int32 Who) const {
            FIntPoint Out(0,0);
            for(int32 K=1;K<FFloorDie::Count;++K){
                const int32 Owner=FFloorDie::OwnerOf(K);
                if(!FFloorDie::Active(K) || FFloorDie::Starter(K) || (Owner>=0 && Owner!=Who)) continue;
                ++Out.Y;
                Out.X+=Known(K);
            }
            return Out;
        }
        int32 CombatRound=1, EnemyShield=0, CarryNext=0, Energy=0, Rerolls=0, AnchorHit=0;
        static constexpr int32 CableHit=20;
        int32 Counter=0, DebtShield=0, Cable=INDEX_NONE, Gate=INDEX_NONE;
        bool bLedger=false, bGateUsed=false, bDebt=false, bSecond=false;
        bool bHurt=false; // The last full round cost life.
        bool bForceRoll=false, bPrimed=false;
        // Draw effects wait here and play out one at a time.
        struct FDraw { int32 Source, Count; bool bReturn; };
        static constexpr int32 DrawLimit=12;
        TArray<FDraw> Draws;
        int32 DrawSource=INDEX_NONE;
        // The last face a levelling die raised, for the notice after a strike.
        FIntPoint LevelUp=FIntPoint::ZeroValue;
        int32 LevelSlot=INDEX_NONE;
        TArray<FGrowth> Grown;
        float ScoreSpan() const {
            return (Route.HP && Route.EnemyHP?FCombatTiming::Impact:FCombatTiming::Finish)+Grown.Num()*FCombatTiming::Growth+
                (Copied>=0?FCombatTiming::Copy:0.f);
        }
        // Age of the copy's flight, before any growth. Negative when it is not due.
        float Copying(float Left) const {
            const float Rest=Left-FCombatTiming::Collect-Grown.Num()*FCombatTiming::Growth;
            return Copied<0 || Rest<=0 || Rest>FCombatTiming::Copy?-1.f:FCombatTiming::Copy-Rest;
        }
        // The copy is already in the bag. The counter waits for it to land.
        bool CopyInAir(float Left) const {
            return Copied>=0 && Left-FCombatTiming::Collect-Grown.Num()*FCombatTiming::Growth>FCombatTiming::Copy-FCombatTiming::CopyLand;
        }
        // Growth plays between the blows and the collection of the dice.
        int32 Growing(float Left,float& Age) const {
            const float Rest=Left-FCombatTiming::Collect;
            if(Rest<=0 || Rest>Grown.Num()*FCombatTiming::Growth) return INDEX_NONE;
            const float Past=Grown.Num()*FCombatTiming::Growth-Rest;
            const int32 I=FMath::Min(Grown.Num()-1,int32(Past/FCombatTiming::Growth));
            Age=Past-I*FCombatTiming::Growth;
            return I;
        }
        void QueueDraws(int32 Landed);
        TArray<int32> DrawPool() const;
        // Takes the next legal draw off the queue and names it, or clears it.
        bool NextDraw(FDraw& Out);
        int32 Deal(const FDraw& Draw);
        void LandDrawn(int32 Slot,int32 Value);
        void Snare();
        TArray<FProcCue> Queue;
        int32 CueIndex=INDEX_NONE;
        float CueStart=0;
        TArray<int32> BeforeRoll;
        // Seconds from the first cue to the start of cue N.
        float CueTime(int32 N) const {
            float Sum=0;
            for(int32 I=0;I<FMath::Min(N,Queue.Num());++I) Sum+=Queue[I].Span();
            return Sum;
        }
        int32 CueAt(float Age) const {
            int32 I=0;
            while(I<Queue.Num() && Age>=CueTime(I+1)) ++I;
            return I;
        }
        const FProcCue* Cue() const {return Queue.IsValidIndex(CueIndex)?&Queue[CueIndex]:nullptr;}
        int32 GearN(int32 Kind) const {int32 N=0; for(int32 Id:Route.Gear) N+=Id==Kind; return N;}
        int32 SlotOf(int32 Kind) const;
        int32 FreeRolls() const;
        bool CanReroll() const {return bForceRoll || Rerolls<FreeRolls() || Energy>0;}
        // The note is always in force: two throws and two half strikes a round.
        bool Halved() const {return bDebt || GearN(12)>0;}
        void BeginSecond();
        // The die a sheet of carbon paper takes this cast, and the sheet's slot.
        int32 CopyFrom(int32& Sheet) const;
        static constexpr int32 FullBag=60; // Copies stop here. A save holds 64.
        int32 Copied=INDEX_NONE; // Kind taken by the last strike.
        int32 CopySlot=INDEX_NONE; // The die it was taken from.
        void BeginReroll(int32 Mask);
        void PrepareCast();
        void ApplyStrike();
        void DrawNext();
        int32 NetDamage() const {return FMath::Max(0,Result.Attack-EnemyShield)+Result.Pierce;}
        void AddCue(int32 Slot,FString Line,int32 Targets=0);
        void AddGearCue(int32 Id,FString Line,int32 Targets=0);
        void SortCues();
        int32 Claimed=0;
        bool bSaveFailed=false;
        bool bBag=false;
        TArray<FFloorHit> Hits;
        TArray<float> RoomHover;
        static constexpr int32 PageSize=8;

        int32 Lane=0;
        void LockIncoming(TConstArrayView<int32> Values,int32 Round){
            CombatRound=Round;
            Lane=Incoming=RivalGuard=0;
            for(int32 I=0;I<Values.Num();++I)
                (Route.EnemyGuard(I)?RivalGuard:Incoming)+=Values[I];
            if(Route.Difficulty>=3) ++Incoming;
            if(Route.Difficulty>=2 && RivalGuard>0) ++RivalGuard;
        }
        FFloorResult ForCombat(FFloorResult Out) const {
            if(!Out.Values.IsEmpty()){
                auto Worn=[&](int32 Id,bool On,int32 Attack,int32 Block){
                    if(!On || !Route.Gear.Contains(Id)) return;
                    Out.Attack+=Attack;
                    (Out.TriggerKinds.Contains(105)?Out.Attack:Out.Block)+=Block;
                    Out.ActiveGear.AddUnique(Id);
                };
                if(Route.Boon==FFloorRoute::BoonArmor && Route.BoonLeft>0 && CombatRound==1)
                    (Out.TriggerKinds.Contains(105)?Out.Attack:Out.Block)+=FFloorRoute::BoonArmorBlock;
                Worn(24,CombatRound==1,0,5);
                Worn(25,CombatRound>=4,4,0);
                Worn(26,Route.HP<=30,3,3);
                Worn(FFloorGear::Pawn,CombatRound==1,8,-4);
                Worn(FFloorGear::Rivets,CombatRound>1 && !bHurt,3,0);
                Worn(FFloorGear::Splinter,Route.Enemy==4 || FFloorRoute::IsElite(Route.Enemy),3,0);
                Out.Attack=FMath::Max(0,Out.Attack);
                Out.Block=FMath::Max(0,Out.Block);
            }
            Twist(Out);
            if(Halved()){Out.Attack/=2; Out.Block/=2; Out.Pierce/=2;}
            // Fixed hits from the chain and the cable are not part of the score.
            Out.Pierce+=AnchorHit+Counter;
            Out.Block+=DebtShield;
            Escort(Out);
            return Out;
        }
        // The opponent's rule. Preview, automatic edits and the strike all
        // pass through ForCombat, so they always agree on what it does.
        ERivalLaw Law() const;
        bool bLawless=false; // The simulator measures what a rule is worth.
        void Twist(FFloorResult& Out) const;
        void Escort(FFloorResult& Out) const;
        FString LawLine() const;
        // Enemy strike and next shield with the rule applied. Before the first
        // throw only the part that does not depend on the hand is known.
        // Two hands that only block would never finish. The enemy tires first.
        static constexpr int32 Weary=12;
        FIntPoint Foe() const {
            const FFloorResult Now=Result.Values.IsEmpty()?ForCombat({}):Result;
            return {FMath::Max(0,Incoming+Now.Threat),CombatRound>=Weary?0:FMath::Max(0,RivalGuard+Now.Ward)};
        }
        FFloorChain AutoChain() const {
            return Hand.AutoMods(Route.Bag,Hero,Route.Gear,[this](const FFloorResult& Candidate){
                return ForCombat(Candidate).Rank(Route.EnemyHP,EnemyShield,Incoming);
            });
        }
        FFloorResult Evaluate(int32 Change) const {
            return ForCombat(Change<0?AutoChain().Final:Hand.Preview(Route.Bag,Change,Hero,Route.Gear));
        }
        void Refresh(){
            Hand.HP=Route.HP;
            Hand.Marks=Route.Marks;
            Chain=AutoChain();
            Result=ForCombat(Chain.Final);
        }
        void ClearChoices(){
            Chain={};
        }
        void NewRound(){
            ClearChoices();
            Result=FFloorResult{};
            Strike=FStrikeReceipt{};
            LevelUp=FIntPoint::ZeroValue;
            Grown.Reset();
            Incoming=RivalGuard=Taken=Lane=Hit=HpLoss=0;
            Route.bLegacyRound=false;
            ++Route.Turn;
            RivalKeep=(1<<Route.EnemyDice())-1;
            RivalFirst.Reset();
            DrawNext();
        }
        bool Trophy() const {
            return Route.bWon && !Claimed && Route.Mementos!=3;
        }
        int32 LootCount() const {
            return Trophy()?(Route.Mementos?1:2):Route.ShownCount();
        }
        int32 LootKind(int32 Local) const {
            return Trophy()?(Route.Mementos==1 || Local==1?20:35):Route.ShownDie(3*Page+Local).Kind;
        }
        FFloorDie LootDie(int32 Local) const {
            return Trophy()?FFloorDie(LootKind(Local)):Route.ShownDie(3*Page+Local);
        }
        bool Offering() const {
            return Screen()==EDesk::Offer;
        }
        FDeskPick Desk;
        // A short scene inside a room. Input waits. The rule behind it is
        // committed exactly once, at Commit() seconds, never earlier.
        struct FRoomAct {
            enum class EKind : uint8 { None, Toss, Veil, Cut, Rest, Copy };
            EKind Kind=EKind::None;
            float Age=0;
            int32 Option=INDEX_NONE;    // the choice to commit
            int32 Subject=INDEX_NONE;   // bag index of the die concerned
            int32 Side=INDEX_NONE, Was=0, Now=0;
            EDesk Page=EDesk::None;
            bool bDone=false, bCommitting=false;
            int32 Count=0, Heal=0, Pending=INDEX_NONE;
            TArray<int32> Exits;
            struct FPiece {
                FFloorDie Die;
                FTransform From=FTransform::Identity;
                int32 Side=INDEX_NONE, Pip=0;
                bool bCut=false;
            };
            FPiece Pieces[2];
            static constexpr float CutSpan=1.60f, CutAt=1.04f;
            // The reflection turns solid, then reaches the bag.
            static constexpr float MirrorAt=.96f, MirrorLand=2.02f;
            float Commit() const {
                return Kind==EKind::Cut?(Count-1)*CutSpan+CutAt:
                    Kind==EKind::Veil?.73f:Kind==EKind::Rest?1.46f:Kind==EKind::Copy?MirrorAt:.91f;
            }
            float Duration() const {
                return Kind==EKind::Cut?Count*CutSpan:Kind==EKind::Veil?1.5f:Kind==EKind::Rest?2.2f:Kind==EKind::Copy?2.38f:1.4f;
            }
            bool On() const {return Kind!=EKind::None;}
        };
        FRoomAct Act;
        int32 BagLook=0;
        static constexpr int32 BagPage=FDieDisplay::Max-1;
        bool AtCounter() const {
            return Route.InShopRoom() && !Route.IsMap() && Route.FindOption(FFloorRoute::EAction::Skip)>=0;
        }
        EDesk Screen() const {
            if(Act.On()) return Act.Page;
            if(bSelecting || bGear || Route.PendingGear>=0) return EDesk::None;
            if(bBag) return EDesk::Bag;
            if(Route.bCombat) return EDesk::None;
            return Trophy() || AtCounter()?EDesk::Offer:Route.Desk();
        }
        int32 StageCount() const;
        FStageDie Stage(int32 Index) const;
        static double ColumnX(int32 Index,int32 Count){return (Index-.5*(Count-1))*326.;}
        static FVector2D BagCell(int32 Cell){return {-490.+(Cell%6)*100,178.+(Cell/6)*158};}
        int32 PickedBag() const {return Desk.Pick>=0?Desk.Pick:Route.PendingRemoval();}
        // The choice that confirm would commit now, or INDEX_NONE.
        int32 ReadyOption() const;
        bool CanConfirm() const {return Trophy()?Desk.Pick>=0 && Desk.Pick<LootCount():ReadyOption()>=0;}
        int32 VisibleDice() const {
            return FMath::Clamp(LootCount()-Page*3,0,3);
        }
        int32 ChoiceAt(int32 Local) const {
            if(!Offering()) return Local+Page*PageSize;
            return Local<VisibleDice()?Local+Page*3:Route.ShownCount()+Local-VisibleDice();
        }
        int32 PageCount() const {
            if(Offering()) return FMath::Max(1,(LootCount()+2)/3);
            if(bBag) return FMath::Max(1,(Route.Bag.Num()+BagPage-1)/BagPage);
            if(Screen()!=EDesk::None) return 1;
            const int32 Count=Route.Options.Num();
            return FMath::Max(1,(Count+PageSize-1)/PageSize);
        }
        int32 Loss() const {
            return (NetDamage()>=Route.EnemyHP || Gate>=0 || (Halved() && !bSecond)) ? 0 : FMath::Max(0,Foe().X-Result.Block);
        }
    };
}
