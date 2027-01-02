#include "FloorRoute.h"
#include "StoryText.h"
#include "StoryTales.h"
#include "DiceDuel.h"
#include "FloorGear.h"
#include "FloorHeroes.h"
#include "RivalDice.h"

namespace DiceTable
{
    namespace FloorRooms
    {
        // By opponent class. The boss is named by the layer instead.
        const TCHAR* const Names[]={TEXT("值夜人"),TEXT("潜星者"),TEXT("司历官"),TEXT("暮光双子"),TEXT(""),
            TEXT("扫灰人"),TEXT("补网人"),TEXT("当铺伙计"),TEXT("验票员"),TEXT("校对员"),TEXT("糊墙匠"),
            TEXT("拴船人"),TEXT("押运队"),TEXT("剪影师")};
        static_assert(UE_ARRAY_COUNT(Names)==FFloorRoute::Cast);
        // Common dice. An elite leaves its odd one first in the reward.
        constexpr int32 Tokens[]={10,3,34,17,0, 28,5,12,37,42,40, 6,11,36};
        static_assert(UE_ARRAY_COUNT(Tokens)==FFloorRoute::Cast);

        bool Untouched(const FFloorDie& Die)
        {
            return !Die.bCursedLocked && !Die.bArtisanModified;
        }

        // Return an empty string for illegal trades. Equal pips are interchangeable.
        FString Changed(FString Faces,int32 Index,TCHAR NewPip)
        {
            if(NewPip<TEXT('1') || NewPip>TEXT('6') || Faces[Index]==NewPip) return {};
            Faces[Index]=NewPip;
            for(int32 I=1;I<6;++I)
                for(int32 J=I;J>0 && Faces[J]<Faces[J-1];--J)
                    Swap(Faces[J],Faces[J-1]);
            return Faces;
        }

        bool CanTrade(const FFloorDie& A,const FFloorDie& B)
        {
            if(&A==&B || !Untouched(A) || !Untouched(B)) return false;
            for(int32 I=0;I<6;++I) for(int32 J=0;J<6;++J)
                if(!Changed(A.Faces,I,B.Faces[J]).IsEmpty() && !Changed(B.Faces,J,A.Faces[I]).IsEmpty()) return true;
            return false;
        }

        // A single deal samples without replacement. The run keeps only the
        // RNG state and actual choices, so a hover or reload never redraws it.
        enum class EPool { Common, Personal, Elite, Boss };
        struct FDeal
        {
            const FFloorRoute& Route;
            FRandomStream& Stream;
            bool Owned[FFloorDie::Count]={}, Dealt[FFloorDie::Count]={};

            FDeal(const FFloorRoute& InRoute,FRandomStream& Loot) : Route(InRoute), Stream(Loot)
            {
                for(const auto& Die:Route.Bag) Owned[Die.Kind]=true;
            }

            int32 Progress() const {return FMath::Min(2,Route.Stage+Route.Layer-1);}

            bool Eligible(int32 K) const
            {
                // The offered die must leave a reserve after the opening draw.
                if(FFloorDie::Starter(K) || (K>=120 && K<=127 && Route.Bag.Num()<Route.HandSize())) return false;
                return !Dealt[K] && Route.CanAcquire(K) &&
                    (Route.Wins>=2 || FFloorDie::OwnerOf(K)==INDEX_NONE) &&
                    FFloorDie::TierOf(K)<=Progress()+1;
            }

            bool CanDiscover() const
            {
                for(int32 K=1;K<FFloorDie::Count;++K) if(!Owned[K] && Eligible(K)) return true;
                return false;
            }

            int32 Draw(EPool Pool,bool NewOnly=false)
            {
                static constexpr int32 Weight[][4]={{4,2,0,0},{3,4,2,0},{2,4,5,3}};
                const bool Personal=Pool==EPool::Personal || Pool==EPool::Elite;
                int32 End[FFloorDie::Count],Kinds[FFloorDie::Count];
                int32 Total=0, Count=0;
                // Rarity and the per-die weight decide the odds. What the player
                // already carries never does.
                for(int32 K=1;K<FFloorDie::Count;++K){
                    if(!Eligible(K) || (NewOnly && Owned[K])) continue;
                    const int32 Tier=FFloorDie::TierOf(K);
                    // A boss gives up a legend, shared or the hero's own.
                    if(Pool==EPool::Boss?Tier<3:(FFloorDie::OwnerOf(K)==Route.Hero)!=Personal) continue;
                    if(Pool==EPool::Elite && Tier<2) continue;
                    Total+=Weight[Progress()][Tier]*FFloorRoute::WeightPercent(K);
                    End[Count]=Total;
                    Kinds[Count++]=K;
                }
                if(!Count) return INDEX_NONE;
                const int32 Roll=Stream.RandRange(1,Total);
                int32 I=0;
                while(Roll>End[I]) ++I;
                Dealt[Kinds[I]]=true;
                return Kinds[I];
            }
        };
    }

    bool FFloorRoute::TaleEligible(int32 Kind,bool Own) const
    {
        if(Kind<=0 || Kind>=FFloorDie::Count || FFloorDie::OwnerOf(Kind)!=(Own?Hero:INDEX_NONE)) return false;
        FRandomStream Probe=Loot;
        return FloorRooms::FDeal(*this,Probe).Eligible(Kind);
    }

    bool FFloorRoute::TalePool(bool Own,bool Draw)
    {
        using namespace FloorRooms;
        FDeal Deal(*this,Loot);
        if(!Draw){
            for(int32 K=1;K<FFloorDie::Count;++K)
                if(FFloorDie::OwnerOf(K)==(Own?Hero:INDEX_NONE) && Deal.Eligible(K)) return true;
            return false;
        }
        for(int32 I=0;I<3;++I){
            const int32 K=Deal.Draw(Own?EPool::Personal:EPool::Common);
            if(K==INDEX_NONE) break;
            Offer(K);
        }
        return OfferCount()>0;
    }

    void FFloorRoute::StockShop()
    {
        using namespace FloorRooms;
        FDeal Deal(*this,Loot);
        if(bShopRolled) for(int32 K:ShopDice) Deal.Dealt[K]=true;
        ShopDice.Reset();
        for(auto Pool:{EPool::Common,EPool::Personal,EPool::Common}){
            const int32 K=Deal.Draw(Pool);
            if(K>=0) ShopDice.Add(K);
        }
        const int32 Old=ShopGear;
        ShopGear=DrawGear(bShopRolled?Old:INDEX_NONE);
        ShopSold=0;
        Shop();
    }

    const TCHAR* FFloorRoute::AreaName(int32 Area)
    {
        static const TCHAR* const Areas[]={TEXT("灰港"),TEXT("落日长阶"),TEXT("余烬王庭")};
        return Areas[Area];
    }

    FString FFloorRoute::Progress() const
    {
        if(Enemy==4) return FString::Printf(TEXT("%s · 首领"),LayerName());
        return FString::Printf(TEXT("%s · 第 %d 站"),AreaName(Stage),Nodes);
    }

    void FFloorRoute::Menu(const FString& Heading,const FString& Message)
    {
        Title=Heading;
        Note=Message;
        Options.Reset();
        Choices.Reset();
        Destinations.Reset();
    }

    void FFloorRoute::Add(const FString& Caption,EAction Action,int32 A,int32 B)
    {
        Options.Add(Caption);
        Choices.Add(FChoice{Action,A,B});
    }

    int32 FFloorRoute::FindOption(EAction Action) const
    {
        return Choices.IndexOfByPredicate([Action](const FChoice& C){return C.Action==Action;});
    }

    int32 FFloorRoute::OfferedKind(int32 OptionIndex) const
    {
        if(!Choices.IsValidIndex(OptionIndex)) return INDEX_NONE;
        const FChoice& C=Choices[OptionIndex];
        return (C.Action==EAction::Take || C.Action==EAction::Copy) ? C.A : INDEX_NONE;
    }

    FFloorDie FFloorRoute::OfferDie(int32 OptionIndex) const
    {
        const int32 Kind=OfferedKind(OptionIndex);
        if(Kind<0) return FFloorDie();
        const auto& C=Choices[OptionIndex];
        if(C.Action==EAction::Copy && C.B>0 && Bag.IsValidIndex(C.B-1) && Bag[C.B-1].Kind==Kind)
            return Bag[C.B-1];
        return FFloorDie(Kind);
    }

    int32 FFloorRoute::OfferCount() const
    {
        int32 Count=0;
        while(OfferedKind(Count)!=INDEX_NONE) ++Count;
        return Count;
    }

    FFloorRoute::EDesk FFloorRoute::Desk() const
    {
        if(bCombat || bEnded || IsMap()) return EDesk::None;
        auto Has=[this](EAction Action){return FindOption(Action)!=INDEX_NONE;};
        if(Has(EAction::Rest) && Map.IsValidIndex(Current) && Map[Current].Type==ERoom::Rest) return EDesk::Lounge;
        if(Has(EAction::Tune) || Has(EAction::Trade)) return EDesk::Carve;
        if(Has(EAction::Exchange)) return EDesk::Swap;
        for(auto Action:{EAction::Remove,EAction::ConfirmRemove,EAction::PickDie,EAction::TradeWith,EAction::Copy})
            if(Has(Action)) return EDesk::Pile;
        // A passed trial claims its die on the same screen as the dice that won it.
        if(Has(EAction::FinishTrial) && TrialDice.Num()==5) return EDesk::Trial;
        return ShownCount()?EDesk::Offer:EDesk::None;
    }

    FFloorDie FFloorRoute::ShownDie(int32 OptionIndex) const
    {
        if(!Choices.IsValidIndex(OptionIndex)) return FFloorDie();
        const FChoice& C=Choices[OptionIndex];
        if(C.Action==EAction::BuyDie && ShopDice.IsValidIndex(C.A)) return FFloorDie(ShopDice[C.A]);
        if(C.Action==EAction::Trial) return FFloorDie(Signature(C.A));
        return OfferDie(OptionIndex);
    }

    int32 FFloorRoute::ShownCount() const
    {
        int32 Count=0;
        while(Choices.IsValidIndex(Count) && (Choices[Count].Action==EAction::Take ||
              Choices[Count].Action==EAction::BuyDie || Choices[Count].Action==EAction::Trial)) ++Count;
        return Count;
    }

    int32 FFloorRoute::PendingRemoval() const
    {
        const int32 Index=FindOption(EAction::ConfirmRemove);
        return Index==INDEX_NONE?INDEX_NONE:Choices[Index].A;
    }

    // The list keeps one entry per group of identical dice. Any die of the
    // group on the table leads to that entry.
    int32 FFloorRoute::OptionForBag(int32 BagIndex) const
    {
        if(!Bag.IsValidIndex(BagIndex) || Bag[BagIndex].bCursedLocked) return INDEX_NONE;
        const auto& Die=Bag[BagIndex];
        int32 Twin=INDEX_NONE;
        for(int32 J=0;J<Choices.Num();++J){
            const FChoice& C=Choices[J];
            int32 From=INDEX_NONE;
            switch(C.Action){
            case EAction::Remove: case EAction::ConfirmRemove: case EAction::PickDie: From=C.A; break;
            case EAction::TradeWith: if(BagIndex!=Selected) From=C.A; break;
            case EAction::Copy: From=C.B-1; break;
            default: break;
            }
            if(From==BagIndex) return J;
            if(!Bag.IsValidIndex(From) || Twin!=INDEX_NONE) continue;
            const auto& Other=Bag[From];
            if(Other.Kind==Die.Kind && Other.Faces==Die.Faces && Other.Liquid==Die.Liquid &&
               Other.bArtisanModified==Die.bArtisanModified) Twin=J;
        }
        return Twin;
    }

    int32 FFloorRoute::OptionFor(EAction Action,int32 A,int32 B) const
    {
        return Choices.IndexOfByPredicate([=](const FChoice& C){return C.Action==Action && C.A==A && C.B==B;});
    }

    int32 FFloorRoute::FirstFace(const FString& Faces,int32 Index)
    {
        while(Index>0 && Index<Faces.Len() && Faces[Index]==Faces[Index-1]) --Index;
        return Index;
    }

    FString FFloorRoute::Recut(FString Faces,int32 Index,int32 Pip)
    {
        return Faces.IsValidIndex(Index)?FloorRooms::Changed(Faces,Index,TCHAR(TEXT('0')+Pip)):FString();
    }

    void FFloorRoute::Rehearse(ERoom Room,int32 PageId)
    {
        if(!Map.IsValidIndex(Current)) return;
        const int32 Here=Current;
        bCombat=false;
        PendingGear=INDEX_NONE;
        Map[Here].Type=Room;
        Map[Here].Rival=INDEX_NONE;
        Trail.Pop();
        Destinations={Here};
        Enter(Here);
        // Automation picks the page; the walk picks its own.
        if(Room==ERoom::Tale && PageId>=0 && PageId<TaleCount) OpenTale(PageId);
    }

    bool FFloorRoute::AcceptsKind(int32 Kind) const
    {
        if(Kind<0 || Kind>=FFloorDie::Count) return false;
        const int32 Owner=FFloorDie::OwnerOf(Kind);
        return Owner==INDEX_NONE || Owner==Hero;
    }

    // Each new pair follows the order of that hero's two original signatures.
    int32 FFloorRoute::SignatureStyle(int32 Kind)
    {
        if(Kind>=21 && Kind<=26) return (Kind-21)%2;
        if(Kind>=102 && Kind<FFloorDie::FirstStarter) return (Kind-102)%2;
        return Kind>=46 && Kind<100 ? (Kind-46)%2 : INDEX_NONE;
    }

    const TCHAR* FFloorRoute::RoomName(ERoom Room)
    {
        switch(Room){
        case ERoom::Fight: return TEXT("对战");
        case ERoom::Elite: return TEXT("精英");
        case ERoom::Rest: return TEXT("休息室");
        case ERoom::Recycle: return TEXT("回收箱");
        case ERoom::Cache: return TEXT("装备柜");
        case ERoom::Boss: return TEXT("首领");
        case ERoom::Shop: return TEXT("商店");
        case ERoom::Tale: return TEXT("残页");
        case ERoom::Artisan: return TEXT("工匠");
        default: return TEXT("偶遇");
        }
    }

    FString FFloorRoute::RoomLabel(int32 Id) const
    {
        const ERoom Visible=VisibleRoom(Id);
        if(Visible==ERoom::Boss) return BossName();
        if(Visible==ERoom::Fight || Visible==ERoom::Elite){
            return FloorRooms::Names[Map[Id].Rival];
        }
        switch(Visible){
        case ERoom::Aid: return TEXT("医务室");
        case ERoom::Locker: return TEXT("封存柜");
        case ERoom::Lost: return TEXT("遗失物招领");
        case ERoom::Workshop: return TEXT("修理台");
        case ERoom::Copier: return TEXT("镜室");
        case ERoom::Diving: return TEXT("断桥");
        case ERoom::Lane: return TEXT("演武场");
        case ERoom::Clock: return TEXT("停摆的钟");
        default: return RoomName(Visible);
        }
    }

    // One of each per run. What is already worn never comes up again.
    int32 FFloorRoute::DrawGear(int32 Exclude)
    {
        TArray<int32,TInlineAllocator<FFloorGear::Count>> Pool;
        for(int32 Id=0;Id<FFloorGear::Count;++Id)
            if(Id!=Exclude && Id!=PendingGear && !Gear.Contains(Id)) Pool.Add(Id);
        // Owning everything leaves only a harmless repeat for the shop shelf.
        return Pool.IsEmpty()?FMath::Max(0,Exclude):Pool[GearRoll.RandRange(0,Pool.Num()-1)];
    }

    // Ordinary fights pay in gold and dice. Equipment comes from one encounter
    // per layer, marked caches, elites, bosses and the opening gift.
    void FFloorRoute::DropGear(bool bEvent,bool Guaranteed)
    {
        if(bEvent) ++EventCount;
        if(Gear.Num()>=FFloorGear::Count || (!Guaranteed && (!bEvent || bEventGear))) return;
        if(!Guaranteed && EventCount<3 && GearRoll.RandRange(1,100)>25) return;
        PendingGear=DrawGear();
        if(bEvent) bEventGear=true;
    }

    void FFloorRoute::Leave(const FString& Result)
    {
        const ERoom Room=Map[Current].Type;
        if(Room==ERoom::Boss){NextLayer();return;}
        if(Room==ERoom::Tale){
            // A page is left once, after it has settled, and drops nothing of its own.
            if(!bRoomPaid || TaleStep!=1 || Tale<0 || Tale>=TaleCount ||
               !DiceTable::Tale(Tale).Choices.IsValidIndex(TalePick)) return;
            const FString Receipt=TaleReceipt(Result);
            RoomChoices.Reset();
            RoomOptions.Reset();
            Tale=TalePick=INDEX_NONE;
            TaleStep=0;
            ShowMap(Receipt);
            return;
        }
        if(!bRoomPaid && Room!=ERoom::Fight && Room!=ERoom::Elite && Room!=ERoom::Recycle && Room!=ERoom::Shop)
            DropGear(true,Room==ERoom::Cache);
        bRoomPaid=true;
        ShowMap(Result);
    }

    void FFloorRoute::ShowMap(const FString& Result)
    {
        Menu(LayerName(),Result);
        Destinations=Map[Current].Next;

        for(int32 Id:Destinations) Add(RoomLabel(Id),EAction::Next,Id);
        if(CanReturn()) Add(TEXT("返回当前节点"),EAction::Back);
        if(Bandages && HP<90) Add(TEXT("使用绷带    生命 +8"),EAction::UseBandage);
    }

    FString FFloorRoute::EnemyName() const { return Enemy==4?BossName():FloorRooms::Names[Enemy]; }
    const TCHAR* FFloorRoute::RivalName(int32 Id) {return FloorRooms::Names[Id];}
    int32 FFloorRoute::Signature(int32 Id) {return FloorRooms::Tokens[Id];}

    FString FFloorRoute::EnemyHint() const
    {
        int32 Guards=0;
        for(int32 I=0;I<EnemyDice();++I) Guards+=int32(EnemyGuard(I));
        return FString::Printf(TEXT("攻 %d  防 %d"),EnemyDice()-Guards,Guards);
    }

    int32 FFloorRoute::EnemyKeep(TConstArrayView<int32> Values) const
    {
        int32 Mask=0;
        for(int32 I=0;I<Values.Num();++I){
            int32 Total=0;
            for(TCHAR Pip:EnemyFaces(I)) Total+=Pip-'0';
            if(6*Values[I]>=Total) Mask|=1<<I;
        }
        return Mask;
    }

    static int32 RivalHealth(const FFloorRoute& Route)
    {
        if(Route.Layer==1 && Route.Fights==1) return 24;
        // Ordinary zones, elite and boss. Shields replace part of the old HP.
        static constexpr int32 Life[3][5]={{34,38,42,54,78},{60,68,76,98,138},{47,51,55,66,105}};
        const int32 Own=Route.bOldCast?0:FRivalDie::LifeOf(Route.Rival(),Route.bOldRoads);
        // The first two layers ask for a hand that fits together. A run saved
        // before that finishes its layer on the old numbers.
        static constexpr int32 Firm[2][5]={{67,82,96,118,170},{60,69,78,100,140}};
        if(!Own && !Route.bOldRoads && Route.Layer<3)
            return Firm[Route.Layer-1][Route.Enemy==4?4:FFloorRoute::IsElite(Route.Enemy)?3:Route.Stage];
        return Own?Own:Life[Route.Layer-1][Route.Enemy==4?4:FFloorRoute::IsElite(Route.Enemy)?3:Route.Stage];
    }

    void FFloorRoute::BeginFight(int32 Opponent)
    {
        Enemy=Opponent;
        Turn=0;
        ++Fights;
        MaxEnemyHP=RivalHealth(*this);
        Cap=(Fights==1?10:Enemy==4?14+2*Layer:IsElite(Enemy)?15+Layer:11+Stage+Layer)+Heat();
        EnemyHP=MaxEnemyHP;
        if(Difficulty>=3) ++Cap;
        bCombat=true;
        Menu(EnemyName(),EnemyHint());
    }

    void FFloorRoute::FinishCombat()
    {
        if(!bCombat || (HP>0 && EnemyHP>0)) return;
        bCombat=false;
        Bag.RemoveAll([](const FFloorDie& Die){return Die.bCopy;});
        if(HP<=0){
            HP=0;
            bEnded=true;
            Menu(TEXT("灰港醒来"),FString::Printf(TEXT("%s    %d 胜    %d 颗骰"),*EnemyName(),Wins,Bag.Num()));
            return;
        }
        ++Wins;
        // One blank goes. The one a harder run starts with looks the same and stays.
        if(BoonLeft>0 && !--BoonLeft && Boon==BoonBlank)
            for(int32 I=Bag.Num()-1;I>=0;--I) if(Bag[I].bCursedLocked){Bag.RemoveAt(I);break;}
        Gold+=VictoryGold();
        const int32 Hurt=HP;
        if(Gear.Contains(FFloorGear::Tincture)) HP=FMath::Min(90,HP+3);
        if(Enemy==4){
            // What this unlocks is already in the pool for the reward below.
            const int32 Fresh=Awaiting();
            Opened=FMath::Max(Opened,Layer);
            Shared=FMath::Max(Shared,Layer);
            Unveiled=Fresh;
            if(Layer==3){
                bWon=bEnded=true;
                Menu(TEXT("三层通关"),FString::Printf(TEXT("%d 站    %d 胜    生命 %d"),TotalNodes(),Wins,HP)+(Fresh?FString::Printf(TEXT("    解锁 %d 种骰子"),Fresh):FString()));
            }else{
                // Rest, one piece of equipment and a legend. Only the die is a choice.
                HP=FMath::Min(90,HP+18);
                DropGear(false,true);
                Reward(HP-Hurt);
            }
            return;
        }
        if(IsOrdinary(Enemy)) Defeated|=1<<Enemy;
        DropGear(false,Wins==1 || IsElite(Enemy));
        Reward();
    }

    void FFloorRoute::NextLayer()
    {
        ++Layer;
        bLegacyMap=bFewShops=bOldCast=bOldRoads=false;
        bOldTales=false;
        BeginLayer(true);
    }

    void FFloorRoute::Offer(int32 Kind)
    {
        if(!CanAcquire(Kind)) return;
        FFloorDie Die(Kind);
        Add(Die.Label()+TEXT("    ")+Die.Info(),EAction::Take,Kind);
    }

    void FFloorRoute::OfferRandom(bool bNewOnly,int32 Exclude)
    {
        using namespace FloorRooms;
        FDeal Deal(*this,Loot);
        if(Exclude>0 && Exclude<FFloorDie::Count) Deal.Dealt[Exclude]=true;
        const int32 Count=Exclude?2:3;
        for(int32 I=0;I<Count;++I){
            const auto Pool=I==1 && Wins>=2?EPool::Personal:EPool::Common;
            int32 Kind=Deal.Draw(Pool,bNewOnly);
            if(Kind==INDEX_NONE) Kind=Deal.Draw(Pool==EPool::Common?EPool::Personal:EPool::Common,bNewOnly);
            if(Kind==INDEX_NONE) break;
            Offer(Kind);
        }
        Add(TEXT("跳过"),EAction::Skip);
    }

    void FFloorRoute::OpenTalk(ERoom Room)
    {
        Talking=0;
        const auto* Talk=Story::RoomTalk(Room);
        if(!Talk) return;
        const int32 Bit=1<<int32(Room);
        if(!(Talked&Bit)) Talking=1;
        else if(Talk->Again.Zh) Talking=2;
        Talked|=Bit;
    }

    FFloorRoute::ERoom FFloorRoute::TalkRoom() const
    {
        if(bCombat || bEnded || IsMap() || !Map.IsValidIndex(Current)) return ERoom::Unknown;
        // The watchman is met after a fight, not through a door.
        if(Title==TEXT("值夜人的礼物")) return ERoom::Fight;
        const ERoom Room=Map[Current].Type;
        return Room!=ERoom::Fight && Story::RoomTalk(Room)?Room:ERoom::Unknown;
    }

    TArray<const TCHAR*> FFloorRoute::TalkLines() const
    {
        TArray<const TCHAR*> Out;
        const ERoom Room=TalkRoom();
        const auto* Talk=Story::RoomTalk(Room);
        if(!Talk || !Talking) return Out;
        if(Talking==2){
            if(Talk->Again.Zh) Out.Add(Story::Say(Talk->Again));
            return Out;
        }
        auto Has=[this](EAction Action){return FindOption(Action)!=INDEX_NONE;};
        for(int32 I=0;I<Talk->First.Num();++I){
            if(Room==ERoom::Aid && I==2 && !(Has(EAction::Rest) && Has(EAction::Bandage))) continue;
            if(Room==ERoom::Locker && I==2 && !Has(EAction::Open)) continue;
            if(Room==ERoom::Rest && I==1 && !Has(EAction::Upgrade)) continue;
            Out.Add(Story::Say(Talk->First[I]));
        }
        return Out;
    }

    void FFloorRoute::Enter(int32 Id)
    {
        if(Current==INDEX_NONE ? Id!=Entrance : !Destinations.Contains(Id)) return;
        bRoomPaid=false;
        RoomChoices.Reset();
        RoomOptions.Reset();
        Current=Id;
        Trail.Add(Id);
        Nodes=Trail.Num();
        const FMapNode& Here=Map[Id];
        Stage=Here.Zone;
        const ERoom Room=Here.Type;
        if(Here.Rival!=INDEX_NONE){
            BeginFight(Here.Rival);
            return;
        }
        OpenTalk(Room);
        const bool bCanTune=Bag.ContainsByPredicate(FloorRooms::Untouched);
        switch(Room){
        case ERoom::Tale:
            OpenTale();
            return;
        case ERoom::Shop:
            bShopRolled=false;
            StockShop();
            return;
        case ERoom::Artisan:
            Workshop(EWork::Artisan);
            return;
        case ERoom::Cache:
            Leave(TEXT("打开装备柜"));
            return;
        case ERoom::Rest:
            Lounge();
            return;
        case ERoom::Recycle:
            Removed=0;
            Recycle();
            return;
        case ERoom::Aid:
            Menu(TEXT("医务室"),TEXT("绷带限带 1 份"));
            if(HP<90) Add(TEXT("治疗    生命 +8"),EAction::Rest,8);
            if(!Bandages) Add(TEXT("带走绷带    站后可用，生命 +8"),EAction::Bandage);
            break;
        case ERoom::Locker:
            Menu(RoomLabel(Current),TEXT("免费取 1 件遗物，继续翻找需扣生命。"));
            LockerKind=FloorRooms::FDeal(*this,Loot).Draw(FloorRooms::EPool::Common);
            Offer(LockerKind);
            if(HP>4) Add(TEXT("另开两柜    生命 -4，换两颗选一"),EAction::Open);
            break;
        case ERoom::Lost:
            Menu(TEXT("遗失物招领"),TEXT("击败过的对手的骰子"));
            for(int32 I=0;I<Cast;++I) if(Defeated&(1<<I)) Offer(Signature(I));
            break;
        case ERoom::Workshop:
            Workshop(EWork::Workshop);
            return;
        case ERoom::Copier:
            Menu(RoomLabel(Current),TEXT("复制 1 颗现有骰子，继承骰面和重刻记录。"));
            {
                TSet<FString> Types;
                for(int32 I=0;I<Bag.Num();++I){
                    const auto& Die=Bag[I];
                    if(!CanAcquire(Die.Kind) || Die.bCursedLocked) continue;
                    const FString Key=Die.Label()+FString::Printf(TEXT("/%d/%d"),int32(Die.bArtisanModified),Die.Liquid);
                    if(Types.Contains(Key)) continue;
                    Types.Add(Key);
                    Add(TEXT("复制    ")+Die.Label(),EAction::Copy,Die.Kind,I+1);
                }
                if(FloorRooms::FDeal(*this,Loot).CanDiscover())
                    Add(TEXT("寻找新品种"),EAction::Discover);
            }
            break;
        case ERoom::Diving:
            Menu(RoomLabel(Current),TEXT("4–6    改造两颗骰        1–3    生命 -5"));
            if(HP>5 && bCanTune) Add(TEXT("跃过断桥    50%"),EAction::Dive);
            break;
        case ERoom::Lane:
            Menu(RoomLabel(Current),TEXT("选一位对手，掷满 30 分就拿走他的骰子"));
            for(int32 I=0;I<3;++I) if(!(Defeated&(1<<I)))
                Add(FString::Printf(TEXT("试掷    %s    %s"),FloorRooms::Names[I],*FFloorDie(Signature(I)).Label()),EAction::Trial,I);
            break;
        case ERoom::Clock:
            Menu(TEXT("停摆的钟"),CanAcquire(14)?TEXT("取走石之门，本局限 1 颗。"):TEXT("石之门已领，改取跳水骰。"));
            Offer(CanAcquire(14)?14:3);
            break;
        default: checkNoEntry(); break;
        }
        Add(TEXT("离开"),EAction::Skip);
    }

    void FFloorRoute::Lounge()
    {
        WorkLeft=0;
        Menu(TEXT("休息室"),TEXT("休息或找工匠，二选一。"));
        Add(FString::Printf(TEXT("休息    生命 +%d"),FMath::Min(14,90-HP)),EAction::Rest,14);
        if(Bag.ContainsByPredicate(FloorRooms::Untouched)) Add(TEXT("工匠    一面改成 1–6 点"),EAction::Upgrade,int32(EWork::Artisan));
    }

    void FFloorRoute::Recycle()
    {
        const bool Paid=InShop();
        Menu(Paid?TEXT("商店 · 移除"):TEXT("旧物回收箱"),
             Keepable()<=MinBag?FString::Printf(TEXT("至少保留 %d 颗。"),MinBag):Paid?
             FString::Printf(TEXT("移除 1 颗    %d 金币"),RemovalPrice()):FString(TEXT("移除 1 颗骰子。")));
        if(Keepable()>MinBag) ListBag(EAction::Remove);
        if(Paid) Add(TEXT("返回商店"),EAction::Back,2);
        else Add(TEXT("离开"),EAction::Skip);
    }

    // Identical dice are interchangeable between fights. Keep one row per
    // combination of kind and faces. Preserve the actual bag index for edits.
    void FFloorRoute::ListBag(EAction Action)
    {
        TSet<FString> Listed;
        for(int32 I=0;I<Bag.Num();++I){
            if(Bag[I].bCursedLocked || (Action!=EAction::Remove && !FloorRooms::Untouched(Bag[I]))) continue;
            if(Action==EAction::TradeWith && !FloorRooms::CanTrade(Bag[Selected],Bag[I])) continue;
            const FString Label=Bag[I].Label()+(Bag[I].bArtisanModified?TEXT("  已重刻"):TEXT(""));
            if(Listed.Contains(Label)) continue;
            Listed.Add(Label);
            int32 Count=0;
            for(int32 J=I;J<Bag.Num();++J)
                if(!(Action==EAction::TradeWith && J==Selected) &&
                    !Bag[J].bCursedLocked && Bag[J].bArtisanModified==Bag[I].bArtisanModified &&
                    Bag[J].Kind==Bag[I].Kind && Bag[J].Faces==Bag[I].Faces) ++Count;
            const FString Prefix=Action==EAction::Remove?TEXT("移除    "):TEXT("");
            const FString Qty=Count>1?FString::Printf(TEXT("  ×%d"),Count):FString();
            Add(Prefix+Label+Qty+TEXT("    ")+Bag[I].Info(),Action,I);
        }
    }

    void FFloorRoute::Workshop(EWork Mode,int32 Count)
    {
        Work=Mode;
        WorkLeft=Count;
        const TCHAR* Head=Work==EWork::Artisan?TEXT("工匠"):Work==EWork::Diving?TEXT("越过断桥"):
            Work==EWork::Prize?TEXT("定向改造"):Work==EWork::Rest?TEXT("打磨"):TEXT("修理台");
        Menu(Head,Work==EWork::Artisan || Work==EWork::Prize?FString(TEXT("任选一面改为 1–6 点，每颗限 1 次。")):
            FString::Printf(TEXT("选 %d 颗骰子，单面 ±1，每颗限 1 次。"),WorkLeft));
        ListBag(EAction::PickDie);
        if(Work==EWork::Rest || Map[Current].Type==ERoom::Rest) Add(TEXT("返回"),EAction::Back,3);
        else Add(TEXT("结束改造"),EAction::Skip);
    }

    void FFloorRoute::PickFace(int32 Index)
    {
        Selected=Index;
        const FString& Faces=Bag[Selected].Faces;
        Menu(Bag[Selected].Name(),Work==EWork::Artisan || Work==EWork::Prize?TEXT("任选一面改为 1–6 点。"):TEXT("选一面，点数 ±1。"));
        for(int32 I=0;I<6;++I){
            if(I && Faces[I]==Faces[I-1]) continue;
            for(int32 N=1;N<=6;++N){
                if(Work!=EWork::Prize && Work!=EWork::Artisan && FMath::Abs(N-(Faces[I]-TEXT('0')))!=1) continue;
                const FString Changed=FloorRooms::Changed(Faces,I,TCHAR(TEXT('0')+N));
                if(!Changed.IsEmpty())
                    Add(FString::Printf(TEXT("%c → %d      %s"),Faces[I],N,*FFloorDie::FaceList(Changed)),EAction::Tune,I,N);
            }
        }
        if(Work==EWork::Workshop && Bag.ContainsByPredicate([&](const FFloorDie& Other){return FloorRooms::CanTrade(Bag[Selected],Other);})) Add(TEXT("交换骰面"),EAction::Trade);
        Add(TEXT("返回"),EAction::Back);
    }

    void FFloorRoute::StartTrial(int32 Kind)
    {
        TrialKind=Signature(Kind);
        HoldMask=0;
        TrialDice.Reset();
        for(int32 I=0;I<5;++I){
            const int32 K=I<3?0:TrialKind;
            TrialDice.Add(FFloorDie(K).Faces[Loot.RandRange(0,5)]-TEXT('0'));
        }
        ShowTrial(false);
    }

    FString FFloorRoute::TrialRival(int32 OptionIndex) const
    {
        return Choices.IsValidIndex(OptionIndex) && Choices[OptionIndex].Action==EAction::Trial?
            FString(FloorRooms::Names[Choices[OptionIndex].A]):FString();
    }

    void FFloorRoute::LandTrial(const TArray<int32>& Values,bool bFinal)
    {
        if(Values.Num()!=5 || FindOption(EAction::FinishTrial)<0) return;
        TrialDice=Values;
        ShowTrial(bFinal);
    }

    void FFloorRoute::ShowTrial(bool bFinal)
    {
        const FHand Hand(TrialDice);
        Menu(TEXT("演武场 · 试掷"),FString::Printf(TEXT("%s    %d / 30 分"),Hand.Name(),Hand.Damage()));
        if(Hand.Damage()>=30) Offer(TrialKind);
        else if(!bFinal){
            if(HoldMask!=31) Add(TEXT("重掷 ×1"),EAction::Retry);
            for(int32 I=0;I<5;++I)
                Add(FString::Printf(TEXT("%s    第 %d 颗    %d 点    %s"),HoldMask&(1<<I)?TEXT("放开"):TEXT("留下"),
                    I+1,TrialDice[I],*FFloorDie(I<3?0:TrialKind).Label()),EAction::Keep,I);
        }
        Add(TEXT("结束试掷"),EAction::FinishTrial);
    }

    void FFloorRoute::Reward(int32 Healed)
    {
        using namespace FloorRooms;
        // A bag already full of an opponent's own die gets another one instead.
        auto Keepsake=[&](){
            const int32 Own=Signature(Enemy);
            if(CanAcquire(Own)) return Own;
            FDeal Spare(*this,Loot);
            return Spare.Draw(EPool::Common);
        };
        if(Enemy==4){
            Menu(EnemyName()+TEXT(" · 战利品"),TEXT(""));
            FDeal Deal(*this,Loot);
            int32 Legend=Deal.Draw(EPool::Boss);
            if(Legend==INDEX_NONE) Legend=Deal.Draw(EPool::Elite);
            Offer(Deal.Draw(EPool::Common));
            Offer(Deal.Draw(EPool::Personal));
            Offer(Legend);
        }else if(IsElite(Enemy)){
            const int32 Odd=Keepsake();
            Menu(Enemy==3?FString(TEXT("双子的赠礼")):EnemyName()+TEXT(" · 战利品"),TEXT(""));
            Offer(Odd);
            FDeal Deal(*this,Loot);
            Deal.Dealt[Odd]=true;
            Offer(Deal.Draw(EPool::Common));
            Offer(Deal.Draw(EPool::Elite));
        }else if(Wins==1){
            Menu(TEXT("值夜人的礼物"),TEXT(""));
            // Three shared dice, different in every run.
            FDeal Deal(*this,Loot);
            for(int32 I=0;I<3;++I) Offer(Deal.Draw(EPool::Common));
            OpenTalk(ERoom::Fight);
        }else{
            Menu(EnemyName()+TEXT(" · 战利品"),TEXT(""));
            if(Wins==2){
                // Present both play styles, one familiar and one new.
                const int32 Style=Loot.RandRange(0,1);
                Offer(Signature(Enemy));
                Offer(21+2*Hero+Style);
                Offer(46+18*Hero+(1-Style)+2*Loot.RandRange(0,1));
            }else{
                FDeal Deal(*this,Loot);
                const int32 First=Loot.RandRange(0,1)?Keepsake():Deal.Draw(EPool::Common);
                Deal.Dealt[First]=true;
                Offer(First);
                Offer(Deal.Draw(EPool::Common));
                Offer(Deal.Draw(EPool::Personal));
            }
            // A souvenir is still a pick instead of another reward, never free starting power.
            if(Wins==2 && Mementos){
                Note=TEXT("含纪念骰");
                if(Mementos&1) Offer(35);
                if(Mementos&2) Offer(20);
            }
        }
        if(Enemy==4) Note=(Unveiled?FString::Printf(TEXT("解锁 %d 种骰子    "),Unveiled):FString())+TEXT("选完进入下一层");
        else Healed=Gear.Contains(FFloorGear::Tincture)?3:0;
        Note=FString::Printf(TEXT("金币 +%d"),VictoryGold())+(Healed?FString::Printf(TEXT("    生命 +%d"),Healed):FString())+(Note.IsEmpty()?FString():TEXT("    ")+Note);
        Add(TEXT("跳过"),EAction::Skip);
    }

    void FFloorRoute::Choose(int32 Index)
    {
        if(bCombat || bEnded || !Choices.IsValidIndex(Index)) return;
        // Copy before rebuilding the menu. Never retain a reference into Choices.
        const FChoice C=Choices[Index];
        // The stored choice list distinguishes the offer from its workshop,
        // including checkpoints made before the two pages were separated.
        const bool Prize=Map[Current].Type==ERoom::Elite && FindOption(EAction::Take)>=0;
        const int32 Price=OptionPrice(Index);
        if(Price>Gold) return;
        Talking=0;
        switch(C.Action){
        case EAction::Advance: // Only in runs saved before bosses paid out everything at once.
            if(Layer>=3 || Enemy!=4 || EnemyHP || Fights!=Wins) return;
            if(C.A==1 && C.B>=0 && C.B<FFloorGear::Count) Gear.AddUnique(C.B);
            else HP=FMath::Min(90,HP+18);
            NextLayer();
            break;
        case EAction::BuyDie:
            if(!InShop() || !ShopDice.IsValidIndex(C.A) || (ShopSold&(1<<C.A)) ||
               !CanAcquire(ShopDice[C.A])) return;
            Gold-=Price;
            ShopSold|=1<<C.A;
            GainDie(FFloorDie(ShopDice[C.A]));
            Shop();
            break;
        case EAction::BuyGear:
            if(!InShop() || (ShopSold&8) || ShopGear<0 || ShopGear>=FFloorGear::Count) return;
            Gold-=Price;
            ShopSold|=8;
            Gear.AddUnique(ShopGear);
            Shop();
            break;
        case EAction::RerollShop:
            if(!InShop() || bShopRolled) return;
            Gold-=Price;
            bShopRolled=true;
            StockShop();
            break;
        case EAction::PayRemove:
            if(InShop() && Keepable()>MinBag) Recycle();
            break;
        case EAction::Next:
            if(AtEntrance() && C.A==Entrance) BeginFight(Map[Entrance].Rival);
            else Enter(C.A);
            break;
        case EAction::Copy:
        case EAction::Take:
            if(!CanAcquire(C.A) && !(bLegacyMap && AcceptsKind(C.A) && !FFloorDie::Active(C.A))) return;
            if(C.Action==EAction::Copy){
                if(C.B>0 && (!Bag.IsValidIndex(C.B-1) || Bag[C.B-1].Kind!=C.A ||
                   Bag[C.B-1].bCursedLocked)) return;
                RecordCraft();
            }
            GainDie(OfferDie(Index));
            if(Prize) Workshop(EWork::Prize);
            else Leave(Bag.Last().Name()+TEXT("  +1"));
            break;
        case EAction::Turn: TurnTale(C.A); break;
        case EAction::Close: CloseTale(); break;
        case EAction::Skip:
            if(Prize){Workshop(EWork::Prize);break;}
            [[fallthrough]];
        case EAction::FinishTrial:
            if(Map[Current].Type!=ERoom::Boss && Map[Current].Type!=ERoom::Tale) SwapRoom();
            Leave(TEXT(""));
            break;
        case EAction::Bandage:
            Bandages=1;
            Leave(TEXT("绷带 +1"));
            break;
        case EAction::UseBandage:
        case EAction::Rest:{
            if(C.Action==EAction::UseBandage) Bandages=0;
            const int32 Heal=FMath::Min(90-HP,C.Action==EAction::UseBandage?8:C.A);
            HP+=Heal;
            const FString Result=FString::Printf(TEXT("生命 +%d"),Heal);
            if(C.Action==EAction::UseBandage) ShowMap(Result);
            else Leave(Result);
            break;
        }
        case EAction::Draw:
            Menu(TEXT("以旧换新"),TEXT(""));
            OfferRandom(false);
            break;
        case EAction::Remove:
            if(Keepable()<=MinBag || Bag[C.A].bCursedLocked) return;
            Menu(TEXT("确认回收"),Bag[C.A].Name());
            Add(InShop()?FString::Printf(TEXT("移除 1 颗    %d 金币"),RemovalPrice()):FString(TEXT("移除 1 颗")),
                EAction::ConfirmRemove,C.A);
            Add(TEXT("重新选择"),EAction::Back,1);
            break;
        case EAction::ConfirmRemove:
            if(Keepable()<=MinBag || Bag[C.A].bCursedLocked) return;
            if(InShop()){
                if(Gold<RemovalPrice()) return;
                Gold-=RemovalPrice();
                ++PaidRemovals;
            }
            Bag.RemoveAt(C.A);
            ++Removed;
            if(InShop()) Shop();
            else Leave(FString::Printf(TEXT("已移除 1 颗，剩 %d 颗"),Bag.Num()));
            break;
        case EAction::Discover:
            Menu(RoomLabel(Current),TEXT("新品种"));
            OfferRandom(true);
            break;
        case EAction::Open:
            HP-=4;
            Menu(TEXT("另两扇柜门"),TEXT("生命 -4"));
            OfferRandom(false,LockerKind);
            break;
        case EAction::Dive:{
            const int32 Pip=Loot.RandRange(1,6);
            if(Pip>=4){
                Workshop(EWork::Diving,2);
                Title=FString::Printf(TEXT("越过断桥 · 掷出 %d"),Pip);
            }else{
                HP-=5;
                Leave(FString::Printf(TEXT("掷出 %d    生命 -5"),Pip));
            }
            break;
        }
        case EAction::Upgrade: Workshop(EWork(C.A)); break;
        case EAction::PickDie:
            if(FloorRooms::Untouched(Bag[C.A])) PickFace(C.A);
            break;
        case EAction::Tune:{
            auto& Die=Bag[Selected];
            if(!FloorRooms::Untouched(Die)) return;
            const FString NewFaces=FloorRooms::Changed(Die.Faces,C.A,TCHAR(TEXT('0')+C.B));
            if(NewFaces.IsEmpty()) return;
            Die.Faces=NewFaces;
            Die.bArtisanModified=true;
            RecordCraft();
            --WorkLeft;
            if(WorkLeft && Bag.ContainsByPredicate(FloorRooms::Untouched)) Workshop(Work,WorkLeft);
            else Leave(TEXT("完成改造    ")+Die.Name());
            break;
        }
        case EAction::Trade:
            Menu(TEXT("交换骰面"),Bag[Selected].Name()+TEXT(" 与另一颗互换一面"));
            ListBag(EAction::TradeWith);
            Add(TEXT("重新选择"),EAction::Back);
            break;
        case EAction::TradeWith:{
            TradeIndex=C.A;
            const FFloorDie& D1=Bag[Selected];
            const FFloorDie& D2=Bag[TradeIndex];
            Menu(TEXT("交换骰面"),TEXT("两边各选一面"));
            for(int32 I=0;I<6;++I){
                if(I && D1.Faces[I]==D1.Faces[I-1]) continue;
                for(int32 J=0;J<6;++J){
                    if(J && D2.Faces[J]==D2.Faces[J-1]) continue;
                    const FString A=FloorRooms::Changed(D1.Faces,I,D2.Faces[J]);
                    const FString B=FloorRooms::Changed(D2.Faces,J,D1.Faces[I]);
                    if(!A.IsEmpty() && !B.IsEmpty())
                        Add(FString::Printf(TEXT("%c 换 %c      %s    %s"),D1.Faces[I],D2.Faces[J],
                            *FFloorDie::FaceList(A),*FFloorDie::FaceList(B)),EAction::Exchange,I,J);
                }
            }
            Add(TEXT("重新选择"),EAction::Back);
            break;
        }
        case EAction::Exchange:{
            if(Selected==TradeIndex || !FloorRooms::Untouched(Bag[Selected]) ||
               !FloorRooms::Untouched(Bag[TradeIndex])) return;
            FString& A=Bag[Selected].Faces;
            FString& B=Bag[TradeIndex].Faces;
            const TCHAR Original=A[C.A];
            const FString NewA=FloorRooms::Changed(A,C.A,B[C.B]);
            const FString NewB=FloorRooms::Changed(B,C.B,Original);
            if(NewA.IsEmpty() || NewB.IsEmpty()) return;
            A=NewA;
            B=NewB;
            Bag[Selected].bArtisanModified=true;
            Bag[TradeIndex].bArtisanModified=true;
            RecordCraft();
            RecordCraft();
            Leave(TEXT("交换完成    ")+Bag[Selected].Name()+TEXT("    ")+Bag[TradeIndex].Name());
            break;
        }
        case EAction::Back:
            if(IsMap() && CanReturn()){
                Menu(TEXT(""),TEXT(""));
                SwapRoom();
            }else if(C.A==3 && Map[Current].Type==ERoom::Rest) Lounge();
            else if(C.A==2 && InShop()) Shop();
            else if(C.A==1) Recycle();
            else Workshop(Work,WorkLeft);
            break;
        case EAction::Trial: StartTrial(C.A); break;
        case EAction::Keep:
            HoldMask^=1<<C.A;
            ShowTrial(false);
            break;
        case EAction::Retry:
            for(int32 I=0;I<5;++I) if(!(HoldMask&(1<<I))){
                const FFloorDie Die(I<3?0:TrialKind);
                TrialDice[I]=Die.RerollValue(TrialDice[I],Die.Faces[Loot.RandRange(0,5)]-TEXT('0'));
            }
            ShowTrial(true);
            break;
        }
    }
}
