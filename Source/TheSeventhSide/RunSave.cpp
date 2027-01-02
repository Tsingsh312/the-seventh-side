#include "AfterHoursMode.h"
#include "RunSnapshot.h"
#include "DiceGeometry.h"
#include "FloorGear.h"
#include "TableSound.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace DiceTable
{
namespace RunFile
{
    constexpr int32 Version=4;
    constexpr int32 MaxBytes=256*1024;

    FString Path(bool Test)
    {
        return FPaths::ProjectSavedDir()/(Test?TEXT("QA/Run.json"):TEXT("Run.json"));
    }

    bool Replace(const FString& Temp,const FString& Target)
    {
        IFileManager& Files=IFileManager::Get();
#if PLATFORM_WINDOWS
        // Both paths live in the same folder. Never unlink the old slot first.
        const auto From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        const auto To=Files.ConvertToAbsolutePathForExternalAppForWrite(*Target);
        return ::MoveFileExW(*From,*To,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        return Files.Move(*Target,*Temp,true);
#endif
    }

    // Use the same field list for writing and reading. A missing or mistyped
    // field fails the entire snapshot, never half-applies a partial document.
    struct FFields
    {
        TSharedPtr<FJsonObject> Root=MakeShared<FJsonObject>();
        bool Reading=false, Good=true;

        // UE's TryGet* also converts numeric strings, bools and rounded fractions.
        template<typename T>
        static bool ReadValue(const TSharedPtr<FJsonValue>& Item,T& Value){
            if(!Item.IsValid()) return false;
            if constexpr(std::is_same_v<T,FString>) return Item->Type==EJson::String && Item->TryGetString(Value);
            else if constexpr(std::is_same_v<T,bool>) return Item->Type==EJson::Boolean && Item->TryGetBool(Value);
            else{
                double Number;
                if(Item->Type!=EJson::Number || !Item->TryGetNumber(Number) || !FMath::IsFinite(Number)) return false;
                if constexpr(std::is_same_v<T,int32>){
                    if(Number<MIN_int32 || Number>MAX_int32 || Number!=double(int32(Number))) return false;
                }
                Value=T(Number);
                return true;
            }
        }
        void Field(FStringView Key,int32& V){
            if(Reading) Good&=ReadValue(Root->TryGetField(Key),V);
            else Root->SetNumberField(Key,V);
        }
        void Field(FStringView Key,bool& V){
            if(Reading) Good&=ReadValue(Root->TryGetField(Key),V);
            else Root->SetBoolField(Key,V);
        }
        void Field(FStringView Key,FString& V){
            if(Reading) Good&=ReadValue(Root->TryGetField(Key),V);
            else Root->SetStringField(Key,V);
        }
        void Field(FStringView Key,FRandomStream& Stream){
            int32 Seed=Stream.GetCurrentSeed();
            Field(Key,Seed);
            if(Reading) Stream.Initialize(Seed);
        }
        template<typename T>
        void Field(FStringView Key,TArray<T>& Values){
            if(Reading){
                const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
                if(!Root->TryGetArrayField(Key,Items) || Items->Num()>512){Good=false;return;}
                Values.Reset();
                for(const auto& Item:*Items){
                    T Value{};
                    if(!ReadValue(Item,Value)){Good=false;return;}
                    Values.Add(MoveTemp(Value));
                }
            }else{
                TArray<TSharedPtr<FJsonValue>> Items;
                for(const auto& Value:Values){
                    if constexpr(std::is_same_v<T,FString>) Items.Add(MakeShared<FJsonValueString>(Value));
                    else if constexpr(std::is_same_v<T,bool>) Items.Add(MakeShared<FJsonValueBoolean>(Value));
                    else Items.Add(MakeShared<FJsonValueNumber>(Value));
                }
                Root->SetArrayField(Key,MoveTemp(Items));
            }
        }
    };

    bool Pips(const TArray<int32>& Values,int32 Count=5,int32 Highest=6){
        return Values.Num()==Count && !Values.ContainsByPredicate([=](int32 V){return V<1 || V>Highest;});
    }
}

    bool FRunSnapshot::Transfer(RunFile::FFields& IO)
    {
        auto& R=F.Route;
        auto& H=F.Hand;
        // A resumed old throw can be saved again before either side rerolls.
        // Keep its five-die format until NewRound deals the new layer sizes.
        Schema=R.bCombat && R.bLegacyRound?3:RunFile::Version;
#define RUN_FIELD(V) IO.Field(TEXT(#V),V)
        RUN_FIELD(Schema); RUN_FIELD(F.Seed); RUN_FIELD(F.Hero);
        if(!IO.Good || Schema<1 || Schema>RunFile::Version || F.Hero<0 || F.Hero>=FFloorHeroes::HeroCount) return false;
        if(IO.Reading) bSchemaOne=Schema==1;
        int32 Layer=R.Layer, Difficulty=R.Difficulty;
        bool Legacy=Schema==1 || R.bLegacyMap;
        if(Schema>=2){RUN_FIELD(Layer);RUN_FIELD(Difficulty);RUN_FIELD(Legacy);}
        // Maps are rebuilt from the seed. A run begun with two shops a layer
        // keeps them until it leaves that layer. Its save has no such field.
        bool FewShops=IO.Reading || R.bFewShops;
        bOldCable=IO.Reading && !IO.Root->HasField(TEXT("FewShops"));
        if(!IO.Reading || IO.Root->HasField(TEXT("FewShops"))) RUN_FIELD(FewShops);
        // Opponents are part of the map too. Older saves meet the first four
        // and the old boss prints until the layer ends.
        bool OldCast=IO.Reading || R.bOldCast;
        if(!IO.Reading || IO.Root->HasField(TEXT("OldCast"))) RUN_FIELD(OldCast);
        bool OldRoads=IO.Reading || R.bOldRoads;
        if(!IO.Reading || IO.Root->HasField(TEXT("OldRoads"))) RUN_FIELD(OldRoads);
        bool OldTales=IO.Reading || R.bOldTales;
        if(!IO.Reading || IO.Root->HasField(TEXT("OldTales"))) RUN_FIELD(OldTales);
        if(!IO.Good || !FMath::IsWithinInclusive(Layer,1,3) || !FMath::IsWithinInclusive(Difficulty,0,3)) return false;
        if(IO.Reading) R.Start(F.Seed,F.Hero,Difficulty,Layer,Legacy,FewShops,OldCast,OldRoads,OldTales);
        // Saves without these are read with no page open.
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Tale"))) RUN_FIELD(R.Tale);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.TaleStep"))) RUN_FIELD(R.TaleStep);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.TalePick"))) RUN_FIELD(R.TalePick);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Heard"))) RUN_FIELD(R.Heard);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Shelf"))) RUN_FIELD(R.Shelf);
        // Saves without these have heard nothing and have no talk open.
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Talked"))) RUN_FIELD(R.Talked);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Talking"))) RUN_FIELD(R.Talking);
        // Saves without these never had a boon.
        if(!IO.Reading || IO.Root->HasField(TEXT("R.Boon"))) RUN_FIELD(R.Boon);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.BoonLeft"))) RUN_FIELD(R.BoonLeft);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.bBoonOpen"))) RUN_FIELD(R.bBoonOpen);
        if(!IO.Good || R.Boon<INDEX_NONE || R.Boon>=FFloorRoute::Boons ||
           R.BoonLeft<0 || R.BoonLeft>FFloorRoute::BoonArmorFights) return false;
        if(!IO.Good) return false;
        // Runs begun with every die in the pool keep it.
        for(int32* Depth:{&R.Opened,&R.Shared}){
            const TCHAR* Key=Depth==&R.Opened?TEXT("R.Opened"):TEXT("R.Shared");
            if(!IO.Reading || IO.Root->HasField(Key)) IO.Field(Key,*Depth);
            if(!IO.Good || !FMath::IsWithinInclusive(*Depth,0,3)) return false;
        }
        // The chapters shown when the run began. A save without them keeps the
        // layered pool above until its run ends.
        const bool Snapshot=IO.Reading?IO.Root->HasField(TEXT("R.Chapters")):R.Chapters>=0;
        if(Snapshot){
            RUN_FIELD(R.Chapters); RUN_FIELD(R.Kept);
            if(!IO.Good || R.Chapters<0 || !FChapters::Valid(R.Chapters) || R.Kept.Num()>=FFloorDie::Count ||
               R.Kept.ContainsByPredicate([](int32 K){return K<1 || K>=FFloorDie::Count;})) return false;
        }
        if(Schema>=2){
            RUN_FIELD(R.Gold); RUN_FIELD(R.PaidRemovals); RUN_FIELD(R.PriorFights); RUN_FIELD(R.Marks);
            RUN_FIELD(R.ShopDice); RUN_FIELD(R.ShopGear); RUN_FIELD(R.ShopSold); RUN_FIELD(R.bShopRolled);
            // Even a manually assembled bag must account for its current instances.
            // Never lower the lifetime count when a die has been discarded.
            if(IO.Reading) IO.Field(TEXT("copies_acquired_in_run"),R.Copies);
            else{
                TArray<int32> Counts;
                Counts.Init(0,R.Copies.Num());
                for(const auto& Die:R.Bag) if(!Die.bCopy && Counts.IsValidIndex(Die.Kind)) ++Counts[Die.Kind];
                for(int32 I=0;I<Counts.Num();++I) Counts[I]=FMath::Max(Counts[I],R.Copies[I]);
                IO.Field(TEXT("copies_acquired_in_run"),Counts);
            }
            // Later dice have never been acquired by an older run.
            if(IO.Reading && ((Schema<3 && R.Copies.Num()==114) || R.Copies.Num()==FFloorDie::Carbon)) R.Copies.SetNumZeroed(FFloorDie::Count);
            RUN_FIELD(F.Energy); RUN_FIELD(F.bLedger);
            // Runs saved before the rivets existed have nothing to remember.
            if(!IO.Reading || IO.Root->HasField(TEXT("F.bHurt"))) RUN_FIELD(F.bHurt);
            if(!IO.Good || R.Gold<0 || R.Gold>1000000 || R.PaidRemovals<0 || R.PaidRemovals>512 || R.PriorFights<0 ||
               R.PriorFights>100 || R.Marks<0 || R.Marks>10000 || F.Energy<0 || F.Energy>10000 ||
               R.Copies.Num()!=FFloorDie::Count || R.Copies.ContainsByPredicate([](int32 N){return N<0 || N>512;}) ||
               R.ShopDice.Num()>3 || R.ShopGear<INDEX_NONE || R.ShopGear>=FFloorGear::Count || (R.ShopSold&~15)) return false;
            if(R.ShopGear==INDEX_NONE && (R.ShopDice.Num() || R.ShopSold || R.bShopRolled)) return false;
            if((R.ShopSold&7)>=(1<<R.ShopDice.Num())) return false;
            for(int32 I=0;I<R.ShopDice.Num();++I){
                const int32 Kind=R.ShopDice[I];
                if(!R.AcceptsKind(Kind) || !FFloorDie::Active(Kind) || R.ShopDice.IndexOfByKey(Kind)!=I ||
                   ((R.ShopSold&(1<<I)) && !R.Copies[Kind])) return false;
            }
        }

        RUN_FIELD(F.Page); RUN_FIELD(F.Damage); RUN_FIELD(F.Guarded); RUN_FIELD(F.Lost);
        // Reserve dice are gone. Their keys stay, so either build reads the file.
        int32 Unused=0;
        IO.Field(TEXT("F.Swaps"),Unused);
        RUN_FIELD(H.bTimeUsed); RUN_FIELD(F.bLesson);
        RUN_FIELD(R.Random); RUN_FIELD(R.Loot); RUN_FIELD(R.GearRoll);
        RUN_FIELD(R.HP); RUN_FIELD(R.EnemyHP); RUN_FIELD(R.MaxEnemyHP); RUN_FIELD(R.Enemy); RUN_FIELD(R.Cap);
        RUN_FIELD(R.Fights); RUN_FIELD(R.Wins); RUN_FIELD(R.Bandages); RUN_FIELD(R.Mementos);
        RUN_FIELD(R.Gear); RUN_FIELD(R.PendingGear); RUN_FIELD(R.bCombat);
        RUN_FIELD(R.Trail); RUN_FIELD(R.Destinations); RUN_FIELD(R.EventCount);
        RUN_FIELD(R.bEventGear); RUN_FIELD(R.Defeated); RUN_FIELD(R.Removed);
        RUN_FIELD(R.WorkLeft); RUN_FIELD(R.Selected); RUN_FIELD(R.TradeIndex); RUN_FIELD(R.LockerKind);
        RUN_FIELD(R.TrialDice); RUN_FIELD(R.TrialKind); RUN_FIELD(R.HoldMask);
        if(!IO.Reading || IO.Root->HasField(TEXT("R.bRoomPaid"))) RUN_FIELD(R.bRoomPaid);
        // The map can be rebuilt. Persist the actual choices left at the table.
        const bool StoreRoom=!IO.Reading && R.CanReturn();
        if(StoreRoom) R.SwapRoom();
        RUN_FIELD(R.Title); RUN_FIELD(R.Note); RUN_FIELD(R.Options);
        int32 WorkType=int32(R.Work);
        TArray<int32> Kinds,Actions;
        TArray<FString> Prints;
        TArray<bool> Cursed, Crafted, Copied;
        TArray<int32> Liquid;
        if(!IO.Reading){
            for(const auto& Die:R.Bag){Kinds.Add(Die.Kind); Prints.Add(Die.Faces);
                Cursed.Add(Die.bCursedLocked);Crafted.Add(Die.bArtisanModified);Liquid.Add(Die.Liquid);Copied.Add(Die.bCopy);}
            for(const auto& C:R.Choices) Actions.Append({int32(C.Action),C.A,C.B});
        }
        const int32 Listed=R.Options.Num();
        if(StoreRoom) R.SwapRoom();
        RUN_FIELD(WorkType); RUN_FIELD(Kinds); RUN_FIELD(Prints); RUN_FIELD(Actions);
        if(Schema>=2){
            IO.Field(TEXT("is_cursed_locked"),Cursed);
            IO.Field(TEXT("artisan_modified"),Crafted);
            RUN_FIELD(Liquid);
            // Only a fight has copies. Runs without the field have none.
            if(!IO.Reading || IO.Root->HasField(TEXT("Copied"))) RUN_FIELD(Copied);
            else Copied.Init(false,Kinds.Num());
            if(Copied.Num()!=Kinds.Num() || (!R.bCombat && Copied.Contains(true))) return false;
            if(Cursed.Num()!=Kinds.Num() || Crafted.Num()!=Kinds.Num() || Liquid.Num()!=Kinds.Num()) return false;
        }
        if(!IO.Good || WorkType<0 || WorkType>int32(FFloorRoute::EWork::Artisan) ||
           Prints.Num()!=Kinds.Num() || Kinds.Num()<FFloorRoute::MinBag || Kinds.Num()>64 ||
           Actions.Num()!=3*Listed) return false;
        if(IO.Reading){
            R.Work=FFloorRoute::EWork(WorkType);
            R.Bag.Reset();
            TArray<int32> Owned;
            Owned.Init(0,FFloorDie::Count);
            if(Schema==1) R.Copies.Init(0,FFloorDie::Count);
            for(int32 I=0;I<Kinds.Num();I++){
                if(!R.AcceptsKind(Kinds[I]) || Prints[I].Len()!=6) return false;
                // Only the levelling die may climb past six.
                const TCHAR Highest=Kinds[I]==100?TCHAR('0'+FFloorDie::MaxFace):TCHAR('6');
                for(const TCHAR Face:Prints[I]) if(Face<'1' || Face>Highest) return false;
                auto& Die=R.Bag.Emplace_GetRef(Kinds[I]);
                Die.Faces=Prints[I];
                if(Schema==1) ++R.Copies[Die.Kind];
                else{
                    Die.bCopy=Copied[I];
                    if(!Die.bCopy && ++Owned[Die.Kind]>R.Copies[Die.Kind]) return false;
                    Die.bCursedLocked=Cursed[I];
                    Die.bArtisanModified=Crafted[I];
                    Die.Liquid=Liquid[I];
                    if(Die.Liquid< -1 || Die.Liquid>3 || (Die.Liquid && Die.Kind!=101)) return false;
                    // A stopped flask can still receive its one permanent workshop edit.
                    if(Die.Liquid<0 && Die.Faces!=TEXT("666666") &&
                       (!Die.bArtisanModified || !Die.Faces.EndsWith(TEXT("66666")))) return false;
                }
            }
            R.Choices.Reset();
            for(int32 I=0;I<Actions.Num();I+=3){
                if(Actions[I]<0 || Actions[I]>int32(FFloorRoute::EAction::Close)) return false;
                R.Choices.Add({FFloorRoute::EAction(Actions[I]),Actions[I+1],Actions[I+2]});
            }
            // Plain dice took on the hero's own names. Alternate the two sides,
            // so an old bag keeps an even split. Faces and curses stay.
            if(Schema<3){
                int32 Side=0;
                for(auto& Die:R.Bag) if(Die.Kind==0){
                    Die.Kind=FFloorDie::FirstStarter+2*F.Hero+(Side++&1);
                    ++R.Copies[Die.Kind];
                }
                R.Copies[0]=0;
                for(auto& C:R.Choices)
                    if(C.Action==FFloorRoute::EAction::Copy && C.A==0 && R.Bag.IsValidIndex(C.B-1)) C.A=R.Bag[C.B-1].Kind;
            }
        }
        // Nothing is dealt while the boons are still on offer.
        if(R.bCombat && !R.bBoonOpen){
            RUN_FIELD(D.Round); RUN_FIELD(D.Rolls); RUN_FIELD(D.NpcHand);
            RUN_FIELD(F.RivalFirst); RUN_FIELD(F.RivalKeep);
            int32 LegacyMod=INDEX_NONE;
            IO.Field(TEXT("F.Mod"),LegacyMod);
            if(LegacyMod<INDEX_NONE) return false;
            int32 Reserve=INDEX_NONE, SubSlot=INDEX_NONE, SentOff=INDEX_NONE;
            TArray<int32> Bench;
            IO.Field(TEXT("F.Reserve"),Reserve);
            IO.Field(TEXT("H.Bench"),Bench); IO.Field(TEXT("H.SubSlot"),SubSlot); IO.Field(TEXT("H.SentOff"),SentOff);
            RUN_FIELD(H.Slots); RUN_FIELD(H.Relay); RUN_FIELD(H.bEvenUsed);
            RUN_FIELD(H.Rerolled);
            RUN_FIELD(H.First); RUN_FIELD(H.Current); RUN_FIELD(H.PrevSlots); RUN_FIELD(H.PrevValues);
            // A reserve brought on by an older build had no first throw of its own.
            if(IO.Reading && H.First.IsValidIndex(SubSlot) && H.Current.IsValidIndex(SubSlot)) H.First[SubSlot]=H.Current[SubSlot];
            RUN_FIELD(Held);
            if(Schema>=3){
                RUN_FIELD(H.bRoles); RUN_FIELD(H.BankAttack); RUN_FIELD(H.BankBlock); RUN_FIELD(H.Drawn);
            }
            const int32 Laid=H.Slots.Num(), Outside=~H.All();
            if(Laid<1 || Laid>FFloorHand::Table || (Schema<3 && Laid!=5)) return false;
            if(Schema>=2){
                RUN_FIELD(H.Carry); RUN_FIELD(H.Kept); RUN_FIELD(H.Noise); RUN_FIELD(H.bPlateSpent);
                RUN_FIELD(H.PriorRoll); RUN_FIELD(H.LastMask); RUN_FIELD(H.bMoreRerolls);
                RUN_FIELD(F.EnemyShield); RUN_FIELD(F.Rerolls); RUN_FIELD(F.AnchorHit);
                bool Forecast=false;
                IO.Field(TEXT("F.PriorSum"),Unused); IO.Field(TEXT("F.bForecast"),Forecast);
                RUN_FIELD(F.Counter); RUN_FIELD(F.DebtShield); RUN_FIELD(F.Cable); RUN_FIELD(F.bGateUsed);
                RUN_FIELD(F.bDebt); RUN_FIELD(F.bSecond);
                if((H.Kept&Outside) || (H.LastMask&Outside) ||
                   (H.PriorRoll.Num() && !RunFile::Pips(H.PriorRoll,Laid,FFloorDie::MaxFace)) ||
                   H.Noise<0 || H.Noise>3 || H.Carry<0 || H.Carry>100000 || F.Rerolls<0 || F.Rerolls>10000 ||
                   F.Counter<0 || F.Counter>100000 || F.AnchorHit<0 || F.AnchorHit>100000 ||
                   F.DebtShield<0 || F.DebtShield>100000 || (!F.bSecond && F.DebtShield) ||
                   F.Cable<INDEX_NONE || F.Cable>=Laid || F.EnemyShield<0 || F.EnemyShield>1000 || (F.bSecond && !F.bDebt)) return false;
            }else{
                if((H.Rerolled!=0)!=(D.Rolls==2)) return false;
                H.Kept=Held;H.LastMask=H.Rerolled;F.Rerolls=int32(D.Rolls==2);
                if(H.Rerolled) H.PriorRoll=H.First;
            }
            TArray<double> DicePose;
            if(!IO.Reading) for(const auto& P:MakeArrayView(Pose,Laid)){
                const auto L=P.GetLocation();
                const auto Q=P.GetRotation();
                DicePose.Append({L.X,L.Y,L.Z,Q.X,Q.Y,Q.Z,Q.W});
            }
            RUN_FIELD(DicePose);
            if(!IO.Good || DicePose.Num()!=7*Laid) return false;
            if(IO.Reading) for(int32 I=0;I<Laid;I++){
                const auto* A=DicePose.GetData()+7*I;
                const FVector L(A[0],A[1],A[2]);
                const FQuat Q(A[3],A[4],A[5],A[6]);
                if(L.ContainsNaN() || Q.ContainsNaN() || !Q.IsNormalized() ||
                    FMath::Abs(L.X)>13. || FMath::Abs(L.Y)>19. || L.Z<.69 || L.Z>1.08) return false;
                Pose[I]=FTransform(Q,L);
            }
        }
#undef RUN_FIELD
        return IO.Good;
    }

    bool FRunSnapshot::Restore()
    {
        using RunFile::Pips;
        auto& R=F.Route;
        auto& H=F.Hand;
        for(int32 Total:{F.Damage,F.Guarded,F.Lost})
            if(Total<0 || Total>1000000) return false;
        if(R.HP<1 || R.HP>90 || R.Enemy<0 || R.Enemy>=FFloorRoute::Cast || R.EnemyHP<0 || R.EnemyHP>R.MaxEnemyHP ||
           R.MaxEnemyHP<1 || R.MaxEnemyHP>300 || R.Cap<1 || R.Cap>100 || R.Bandages<0 || R.Bandages>1 ||
           R.Wins<0 || R.Wins>512 || R.Fights!=R.Wins+int32(R.bCombat) ||
           R.EventCount<0 || R.EventCount>512 || R.Removed<0 || R.Removed>512 || (R.Defeated&~0x7E7) ||
           R.WorkLeft<0 || R.WorkLeft>2 || (R.HoldMask&~31) || (R.TrialDice.Num() && !Pips(R.TrialDice)) ||
           R.Selected<0 || R.Selected>=64 || R.TradeIndex<0 || R.TradeIndex>=64 ||
           R.PendingGear<INDEX_NONE || R.PendingGear>=FFloorGear::Count || (R.Mementos&~3) ||
           !R.AcceptsKind(R.LockerKind) || !R.AcceptsKind(R.TrialKind) ||
           R.Gear.ContainsByPredicate([](int32 Id){return Id<0 || Id>=FFloorGear::Count;})) return false;
        // Older runs could stack one piece. Keep the first of each.
        TArray<int32> Worn;
        for(int32 Id:R.Gear) Worn.AddUnique(Id);
        R.Gear=MoveTemp(Worn);
        if(R.Trail.IsEmpty() || R.Trail[0]!=R.Entrance) return false;
        int32 Fights=R.PriorFights;
        for(int32 I=0;I<R.Trail.Num();I++){
            if(!R.Map.IsValidIndex(R.Trail[I]) || (I && !R.Map[R.Trail[I-1]].Next.Contains(R.Trail[I]))) return false;
            Fights+=R.Map[R.Trail[I]].Rival!=INDEX_NONE;
        }
        const bool Arrival=R.Layer>1 && R.Trail.Num()==1 && R.Destinations.Num()==1 && R.Destinations[0]==R.Entrance;
        if(Arrival) --Fights;
        if(Fights!=R.Fights) return false;
        R.Nodes=R.Trail.Num();
        R.Current=R.Trail.Last();
        const auto& Node=R.Map[R.Current];
        R.Stage=Node.Zone;
        const bool Revisit=R.IsMap() && R.FindOption(FFloorRoute::EAction::Next)<0;
        const auto& Expected=Node.Next;

        if((R.IsMap() && (R.bCombat || (!Arrival && R.Destinations!=Expected))) || R.bCombat!=R.Choices.IsEmpty()) return false;
        if(Node.Type==FFloorRoute::ERoom::Shop && R.ShopGear<0) return false;
        if(!R.ValidTaleState(Arrival,Revisit)) return false;
        // Talk is decoration: one that does not fit the room is simply over.
        if(R.Talking<0 || R.Talking>2 || R.TalkRoom()==FFloorRoute::ERoom::Unknown) R.Talking=0;
        using A=FFloorRoute::EAction;
        for(const auto& Choice:R.Choices){
            const int32 I=Choice.A,J=Choice.B;
            switch(Choice.Action){
                case A::Turn:
                    if(!R.ReadingTale() || R.TaleStep!=0 || I<0 || I>=R.Choices.Num() || J!=0) return false;
                    break;
                case A::Close:
                    if(!R.ReadingTale() || R.TaleStep!=1 || I!=0 || J!=0) return false;
                    break;
                case A::Next: if(!R.Destinations.Contains(I)) return false; break;
                case A::Copy:
                    // Schema 1 offered a kind only. New mirrors reference a 1-based instance.
                    if(!(R.bLegacyMap && J==0) && (J<1 || J>R.Bag.Num() ||
                       R.Bag[J-1].Kind!=I || R.Bag[J-1].bCursedLocked)) return false;
                    [[fallthrough]];
                case A::Take: if(!R.AcceptsKind(I)) return false; break;
                case A::BuyDie:
                    if(!R.InShop() || !R.ShopDice.IsValidIndex(I) || (R.ShopSold&(1<<I)) ||
                       !R.CanAcquire(R.ShopDice[I])) return false;
                    break;
                case A::BuyGear: if(!R.InShop() || R.ShopGear<0 || (R.ShopSold&8)) return false; break;
                case A::RerollShop: if(!R.InShop() || R.bShopRolled) return false; break;
                case A::PayRemove: if(!R.InShop() || R.Keepable()<=FFloorRoute::MinBag) return false; break;
                case A::Advance:
                    if(R.Layer>=3 || Node.Rival!=4 || I<0 || I>1 || J<0 || J>=FFloorGear::Count) return false;
                    break;
                case A::Rest: if(I!=8 && I!=14) return false; break;
                case A::Back:
                    if(I<0 || I>3 || (I==2 && !R.InShop()) ||
                       (I==3 && (Node.Type!=FFloorRoute::ERoom::Rest || (R.Work!=FFloorRoute::EWork::Rest && R.Work!=FFloorRoute::EWork::Artisan)))) return false;
                    break;
                case A::Upgrade: if(I<0 || I>int32(FFloorRoute::EWork::Artisan)) return false; break;
                case A::PickDie: case A::Remove: case A::ConfirmRemove:
                    if(!R.Bag.IsValidIndex(I)) return false;
                    break;
                case A::TradeWith: if(!R.Bag.IsValidIndex(I)) return false; [[fallthrough]];
                case A::Trade: if(!R.Bag.IsValidIndex(R.Selected)) return false; break;
                case A::Exchange:
                    if(!R.Bag.IsValidIndex(R.TradeIndex) || !R.Bag.IsValidIndex(R.Selected) ||
                        I<0 || I>5 || J<0 || J>5) return false;
                    break;
                case A::Tune:
                    if(!R.Bag.IsValidIndex(R.Selected) || I<0 || I>5 || J<1 || J>6) return false;
                    break;
                case A::Trial: if(I<0 || I>2) return false; break;
                case A::Keep: if(I<0 || I>4) return false; [[fallthrough]];
                case A::Retry: if(!Pips(R.TrialDice) || (R.HoldMask&~31)) return false; break;
                default: break;
            }
        }
        if(Revisit){
            if(!R.bRoomPaid || Node.Type==FFloorRoute::ERoom::Boss ||
               (R.FindOption(A::Skip)<0 && R.FindOption(A::FinishTrial)<0) || R.FindOption(A::Next)>=0) return false;
            R.SwapRoom();
            R.ShowMap(TEXT(""));
        }
        if(F.Page<0) return false;
        // Older checkpoints paged long text lists that now fit on one table.
        F.Page=FMath::Min(F.Page,F.PageCount()-1);
        F.Level=R.Difficulty;
        Values.Init(0,R.bCombat?H.Slots.Num():5);
        // Only replace the old factory print. Preserve player-edited faces.
        auto MigrateGate=[&](){
            if(!bSchemaOne) return;
            for(int32 Id=0;Id<R.Bag.Num();++Id){
                auto& Die=R.Bag[Id];
                if(Die.Kind!=14) continue;
                const int32 Slot=H.Slots.IndexOfByKey(Id);
                if(Die.Faces!=TEXT("112344")) continue;
                Die.Faces=FFloorDie(14).Faces;
                if(Slot>=0 && D.Rolls){
                    const FQuat Q=Pose[Slot].GetRotation();
                    const FVector Top=Q.RotateVector(Faces[Values[Slot]-1]);
                    Pose[Slot].SetRotation(FQuat::FindBetweenNormals(Top,FVector::UpVector)*Q);
                }
            }
        };
        if(!R.bCombat){
            MigrateGate();
            D.Step=EStep::End;
            return true;
        }
        if(R.bBoonOpen){
            if(R.Fights!=1 || R.Wins || R.Nodes!=1 || R.Boon>=0 || !H.Slots.IsEmpty()) return false;
            D.Step=EStep::Player;
            return true;
        }
        const int32 Laid=H.Slots.Num(), Outside=~H.All();
        R.bLegacyRound=Schema<4;
        // The prints on the table depend on the round being played.
        R.Turn=FMath::Clamp(D.Round,1,10000);
        const int32 Opening=H.bRoles?FMath::Min(R.bLegacyRound?6:R.HandSize(),R.Bag.Num()):5;
        const int32 Count=R.bLegacyRound?5:R.EnemyDice();
        const int32 Highest=R.bLegacyRound?6:9;
        auto Rolled=[](const TArray<int32>& List,int32 Size){return Pips(List,Size,FFloorDie::MaxFace);};
        if(Laid<Opening || Laid>FFloorHand::Table || H.Drawn<Laid-Opening || H.Drawn>FFloorPlay::DrawLimit ||
           H.BankAttack<0 || H.BankAttack>100000 || H.BankBlock<0 || H.BankBlock>100000 ||
           (!H.bRoles && (!R.bLegacyRound || H.Drawn || H.BankAttack || H.BankBlock))) return false;
        if(Node.Rival!=R.Enemy || R.EnemyHP==0 || R.PendingGear!=INDEX_NONE ||
           D.Round<1 || D.Round>10000 || D.Rolls<0 || D.Rolls>2 ||
           !Pips(D.NpcHand,Count,Highest) || !Pips(F.RivalFirst,Count,Highest) ||
           (F.RivalKeep&~((1<<Count)-1)) || (Held&Outside) || (Held && !D.Rolls) || (H.Rerolled&Outside) ||
           (H.Rerolled!=0 && !D.Rolls) || (!H.Rerolled && D.Rolls==2) ||
           !Rolled(H.First,D.Rolls?Laid:0) || !Rolled(H.Current,D.Rolls?Laid:0) ||
           (H.PrevSlots.IsEmpty()!=(D.Round==1)) || H.PrevSlots.Num()>FFloorHand::Table ||
           !Rolled(H.PrevValues,H.PrevSlots.Num()) ||
           H.Relay<0 || H.Relay>FFloorDie::MaxFace) return false;
        if(!R.bLegacyRound){
            if(!D.Rolls && (Laid!=Opening || H.Drawn)) return false;
            if(F.RivalKeep!=R.EnemyKeep(F.RivalFirst)) return false;
            for(int32 I=0;I<Count;++I){
                const FString Print=R.EnemyFaces(I);
                int32 Side=0;
                if(!Print.FindChar(TCHAR('0'+F.RivalFirst[I]),Side) || !Print.FindChar(TCHAR('0'+D.NpcHand[I]),Side) ||
                   ((F.RivalKeep&(1<<I)) && F.RivalFirst[I]!=D.NpcHand[I])) return false;
            }
        }
        if(H.bMoreRerolls ||
           (H.LastMask&~H.Rerolled) || (H.Rerolled!=0)!=(H.LastMask!=0) ||
           (H.Rerolled!=0)!=(!H.PriorRoll.IsEmpty()) || (!H.Rerolled && H.Current!=H.First) ||
           (!D.Rolls && (F.Rerolls || F.bGateUsed || F.bDebt)) ||
           (H.Rerolled && !F.Rerolls && !F.bGateUsed && !F.bSecond)) return false;
        TSet<int32> InPlay;
        for(int32 Id:H.Slots){
            if(!R.Bag.IsValidIndex(Id) || InPlay.Contains(Id)) return false;
            InPlay.Add(Id);
        }
        TSet<int32> Previous;
        for(int32 Id:H.PrevSlots){
            if(!R.Bag.IsValidIndex(Id) || Previous.Contains(Id)) return false;
            Previous.Add(Id);
        }
        if(F.Cable>=0){
            const auto& Locked=R.Bag[H.Slots[F.Cable]];
            if(Locked.Kind!=107 || Locked.bCursedLocked) return false;
        }
        // Right-click clears the selection but retains a locked cable, even
        // after the last reroll. No other physical keeps are possible then.
        if(D.Rolls==2 && Held && (F.Cable<0 || Held!=(1<<F.Cable))) return false;
        D.Step=EStep::Player;
        H.bOpeningFight=R.Fights==1;
        H.HP=R.HP; H.Marks=R.Marks;
        // DrawNext copies CarryNext into Carry. Debt clears both together.
        F.CarryNext=H.Carry;
        F.LockIncoming(D.NpcHand,D.Round);
        if(D.Rolls){
            Values=H.Current;
            for(int32 I=0;I<Laid;I++){
                double Upness;
                const int32 Face=Up(Pose[I].GetRotation(),Upness)-1;
                if(Upness<.9949 || R.Bag[H.Slots[I]].Faces[Face]-'0'!=Values[I]) return false;
            }
        }
        MigrateGate();
        // The cable used to pull back only when asked. Older rounds hold it
        // without the pull that now comes with it.
        if(bOldCable && F.Cable>=0 && !F.Counter && !F.bGateUsed && !F.bSecond) F.Counter=FFloorPlay::CableHit;
        if(D.Rolls){
            F.Refresh();
        }
        return true;
    }

    TSharedPtr<FJsonObject> FRunSnapshot::ToJson()
    {
        RunFile::FFields IO;
        if(!Transfer(IO)) return nullptr;
        return IO.Root;
    }

    bool FRunSnapshot::FromJson(const TSharedPtr<FJsonObject>& Root)
    {
        if(!Root.IsValid()) return false;
        RunFile::FFields IO;
        IO.Root=Root;
        IO.Reading=true;
        FRunSnapshot Candidate;
        if(!Candidate.Transfer(IO) || !Candidate.Restore()) return false;
        *this=MoveTemp(Candidate);
        return true;
    }

    bool FRunSnapshot::WriteTemp(const FString& Path)
    {
        const auto Root=ToJson();
        if(!Root) return false;
        FString Text;
        auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
        if(!FJsonSerializer::Serialize(Root.ToSharedRef(),Writer) || !Text.EndsWith(TEXT("}"))) return false;
        Text.LeftChopInline(1);
        Text+=FString::Printf(TEXT(",\"crc\":\"%08X\"}"),FCrc::StrCrc32(*Text));
        return FFileHelper::SaveStringToFile(Text,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }

    bool FRunSnapshot::Read(const FString& Path)
    {
        const int64 Size=IFileManager::Get().FileSize(*Path);
        if(Size<=0 || Size>RunFile::MaxBytes) return false;
        FString Text;
        if(!FFileHelper::LoadFileToString(Text,*Path)) return false;
        const int32 Check=Text.Find(TEXT(",\"crc\":\""),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
        if(Check<0 || Text.Mid(Check)!=FString::Printf(TEXT(",\"crc\":\"%08X\"}"),FCrc::StrCrc32(*Text.Left(Check)))) return false;
        TSharedPtr<FJsonObject> Root;
        auto Reader=TJsonReaderFactory<>::Create(Text);
        return FJsonSerializer::Deserialize(Reader,Root) && FromJson(Root);
    }

    bool FRunSnapshot::ReadWithBackup(const FString& Path,bool& UsedBackup)
    {
        UsedBackup=!Read(Path);
        return !UsedBackup || Read(Path+TEXT(".bak"));
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFloorCatalogueSaveTest,"TheSeventhSide.Floor.CatalogueSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFloorCatalogueSaveTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    // Exercise the live serialization and validation path without touching the player's slot.
    for(int32 Hero=0;Hero<FFloorHeroes::HeroCount;++Hero){
        FRunSnapshot Source;
        auto& R=Source.F.Route;
        Source.F.Seed=314;
        Source.F.Hero=Hero;
        R.Start(Source.F.Seed,Hero);
        R.EnemyHP=0;
        R.FinishCombat();
        R.PendingGear=INDEX_NONE;
        for(int32 Kind=0;Kind<FFloorDie::Count;++Kind){
            R.Bag.Last()=FFloorDie(Kind);
            RunFile::FFields IO;
            if(!Source.Transfer(IO)) return false;
            IO.Reading=true;
            FRunSnapshot Loaded;
            const bool Accepted=Loaded.Transfer(IO) && Loaded.Restore();
            const int32 Owner=FFloorDie::OwnerOf(Kind);
            if(Accepted!=(Owner==INDEX_NONE || Owner==Hero) ||
               (Accepted && (Loaded.F.Route.Bag.Last().Kind!=Kind ||
                Loaded.F.Route.Bag.Last().Faces!=R.Bag.Last().Faces))){
                AddError(FString::Printf(TEXT("Bag ID did not round-trip: hero=%d kind=%d"),Hero,Kind));
                return false;
            }
        }
        R.Bag.Last()=FFloorDie();
        RunFile::FFields IO;
        if(!Source.Transfer(IO)) return false;
        TArray<int32> Actions;
        IO.Reading=true;
        IO.Field(TEXT("Actions"),Actions);
        if(!IO.Good || Actions.Num()<3) return false;
        for(int32 Kind=-1;Kind<=FFloorDie::Count;++Kind){
            Actions[1]=Kind;
            IO.Reading=false;
            IO.Field(TEXT("Actions"),Actions);
            IO.Reading=true;
            FRunSnapshot Loaded;
            const bool Accepted=Loaded.Transfer(IO) && Loaded.Restore();
            if(Accepted!=R.AcceptsKind(Kind) || (Accepted && Loaded.F.Route.OfferedKind(0)!=Kind)){
                AddError(FString::Printf(TEXT("Reward ID did not round-trip: hero=%d kind=%d"),Hero,Kind));
                return false;
            }
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterRunTest,"TheSeventhSide.Story.Chapters.Run",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FChapterRunTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    FRunSnapshot Source;
    auto& R=Source.F.Route;
    Source.F.Seed=314;
    R.Start(314,0);
    R.Chapters=FChapters::Bit(1);
    R.Kept={103};
    R.EnemyHP=0;
    R.FinishCombat();
    R.PendingGear=INDEX_NONE;
    TestTrue(TEXT("Shown chapter"),R.CanAcquire(54));
    TestTrue(TEXT("Kept from the old save"),R.CanAcquire(103));
    TestTrue(TEXT("Open from the start"),R.CanAcquire(51));
    TestFalse(TEXT("Not shown yet"),R.CanAcquire(50));
    TestEqual(TEXT("Nothing announced during the run"),R.Awaiting(),0);
    RunFile::FFields IO;
    if(!TestTrue(TEXT("Written"),Source.Transfer(IO))) return false;
    IO.Reading=true;
    {
        FRunSnapshot Loaded;
        TestTrue(TEXT("Read"),Loaded.Transfer(IO) && Loaded.Restore());
        TestEqual(TEXT("Snapshot"),Loaded.F.Route.Chapters,R.Chapters);
        TestTrue(TEXT("Kept dice"),Loaded.F.Route.Kept==R.Kept);
    }
    // A run saved before there were chapters keeps its layered pool.
    IO.Root->RemoveField(TEXT("R.Chapters"));
    IO.Root->RemoveField(TEXT("R.Kept"));
    IO.Good=true;
    FRunSnapshot Old;
    TestTrue(TEXT("Old save reads"),Old.Transfer(IO) && Old.Restore());
    TestEqual(TEXT("No snapshot"),Old.F.Route.Chapters,-1);
    TestTrue(TEXT("Layered pool"),Old.F.Route.CanAcquire(50));
    Old.F.Route.Opened=Old.F.Route.Shared=0;
    TestFalse(TEXT("Still by layer"),Old.F.Route.Unlocked(103));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRelicSaveTest,"TheSeventhSide.Floor.Gear.OldSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRelicSaveTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    FRunSnapshot Source;
    auto& R=Source.F.Route;
    Source.F.Seed=314;
    R.Start(314,0);
    R.EnemyHP=0;
    R.FinishCombat();
    R.PendingGear=INDEX_NONE;
    R.Gear={0,12,29,FFloorGear::Splinter};
    Source.F.bHurt=true;
    RunFile::FFields IO;
    if(!TestTrue(TEXT("Written"),Source.Transfer(IO))) return false;
    IO.Reading=true;
    {
        FRunSnapshot Loaded;
        TestTrue(TEXT("Read"),Loaded.Transfer(IO) && Loaded.Restore());
        TestTrue(TEXT("Same pieces"),Loaded.F.Route.Gear==R.Gear);
        TestTrue(TEXT("Last round remembered"),Loaded.F.bHurt);
    }
    IO.Root->RemoveField(TEXT("F.bHurt"));
    IO.Good=true;
    FRunSnapshot Old;
    TestTrue(TEXT("Save without the field reads"),Old.Transfer(IO) && Old.Restore());
    TestFalse(TEXT("Nothing to remember"),Old.F.bHurt);
    TestTrue(TEXT("Old numbers keep their pieces"),Old.F.Route.Gear==R.Gear);
    return true;
}
#endif

bool AAfterHoursMode::CanSaveRun() const
{
    const auto& R=Floor.Route;
    // A die still rolling over to its new face has no pose worth keeping.
    for(const auto& Turn:Turns) if(Turn.bOn && !Turn.bDone) return false;
    return bFloor && Opening<0 && (!Flow.Busy() || R.bBoonOpen) && !StoryView.Busy() && !Floor.bSelecting && !R.bEnded && !R.Trail.IsEmpty() &&
        !Floor.Act.On() && !TrialThrow.Mask && !Floor.Lesson.Active() && !bRolling && !bDrawing && !bHold && !bDragPending && !bCollectNpc &&
        Floor.View.Slot<0 && Floor.View.Drag<0 && Floor.DiePress.Slot<0 &&
        // BeforeRoll is captured anew at release/cast. Never checkpoint a
        // partially consumed forced throw, queued cue or committed strike.
        (!R.bCombat || (!bRivalRack && Duel.Step==DiceTable::EStep::Player &&
            !Floor.bForceRoll && !Floor.bPrimed && !Floor.Cue() && Floor.Gate==INDEX_NONE));
}

bool AAfterHoursMode::HasSavedRun() const
{
    const auto Path=DiceTable::RunFile::Path(bFloorCheck);
    return FPaths::FileExists(Path) || FPaths::FileExists(Path+TEXT(".bak"));
}

bool AAfterHoursMode::SaveRun()
{
    using namespace DiceTable;
    if(!CanSaveRun()) return false;
    const auto Path=RunFile::Path(bFloorCheck);
    const auto Temp=Path+TEXT(".tmp"),Backup=Path+TEXT(".bak");
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    FRunSnapshot Data;
    Data.F=Floor;
    if(Floor.bBag || Floor.bGear || bHelp) Data.F.Page=0;
    Data.D=Duel;
    for(int32 I=0;I<TableCount();I++){
        if(Keeps.Contains(I)) Data.Held|=1<<I;
        Data.Pose[I]=Dice[I]->GetComponentTransform();
    }
    if(!Data.WriteTemp(Temp) || !FRunSnapshot().Read(Temp)) return false;
    // Never replace a good backup with a corrupt primary.
    if(FRunSnapshot().Read(Path)){
        const auto Staged=Backup+TEXT(".tmp");
        if(Files.Copy(*Staged,*Path)!=COPY_OK || !RunFile::Replace(Staged,Backup)) return false;
    }
    if(!RunFile::Replace(Temp,Path)) return false;
    UE_LOG(LogTemp,Display,TEXT("RUN: saved node=%d rolls=%d held=%d"),Floor.Route.Nodes,Duel.Rolls,Data.Held);
    return true;
}

bool AAfterHoursMode::LoadRun()
{
    using namespace DiceTable;
    if(!bFloor || bRolling || bDrawing || bHold || bDragPending) return false;
    const auto Path=RunFile::Path(bFloorCheck);
    FRunSnapshot Data;
    bool Backup=false;
    if(!Data.ReadWithBackup(Path,Backup)) return false;
    // Collection unlocks are permanent even if an older run is loaded.
    FString Unlocked;
    if(!bFloorCheck && FFileHelper::LoadFileToString(Unlocked,*(FPaths::ProjectSavedDir()/TEXT("FirstFloorSouvenirs.txt"))))
        Data.F.Route.Mementos|=FCString::Atoi(*Unlocked)&3;
    bRunUsedBackup=Backup;
    SetRack(false);
    for(auto& Mesh:DisplayDice) Mesh->SetHiddenInGame(true);
    Floor=MoveTemp(Data.F);
    // A talk left open comes back at its buttons, not sentence by sentence.
    if(Floor.Route.Talking) Floor.TalkShown=99;
    ReadRecords();
    Duel=MoveTemp(Data.D);
    Values=MoveTemp(Data.Values);
    bDuel=true;
    DropOpening();
    bCollectNpc=bHide=bHelp=bRelease=false;
    ResetHeld=Charge=Power=Aim=Elapsed=Still=0;
    Trial.Reset(0);
    NextStep=Time;
    Opening=-1;
    if(Floor.Route.ReadingTale()) TravelTale();
    else PoseCamera();
    Sum=0;
    Status.Reset();
    Hover=INDEX_NONE;
    Keeps.Reset();
    if(Floor.Route.bCombat && !Floor.Route.bBoonOpen){
        for(int32 I=TableCount();I<Dice.Num();I++) Dice[I]->SetHiddenInGame(true);
        for(int32 I=0;I<TableCount();I++){
            auto* Die=Dice[I].Get();
            Paint(I,Floor.Route.Bag[Floor.Hand.Slots[I]].Faces);
            Die->SetWorldTransform(Data.Pose[I],false,nullptr,ETeleportType::TeleportPhysics);
            Die->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Die->SetHiddenInGame(false);
            if(Data.Held&(1<<I)) Keeps.Add(I);
        }
        if(Duel.Rolls){
            const FHand Hand(Values);
            Sum=Hand.Sum;
            Status=Hand.Name();
        }
    }
    FMemory::Memzero(GlowModes);
    for(auto& Glow:KeepGlows) Glow->SetHiddenInGame(true);
    for(auto& Glow:RivalGlows) Glow->SetHiddenInGame(true);
    SyncKeepGlows();
    ClimbStep=0;
    RankHeard=Floor.Route.bCombat && Duel.Rolls?Sound::RankOf(Floor.Result.ComboRow):0;
    UE_LOG(LogTemp,Display,TEXT("RUN: loaded node=%d rolls=%d held=%d backup=%d"),
        Floor.Route.Nodes,Duel.Rolls,Data.Held,int32(Backup));
    return true;
}
