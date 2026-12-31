// Included inside DiceTable in FloorDice.cpp. These values are saved die IDs.
namespace SignatureRules
{
    enum ESignature : int32
    {
        Tinder=46, CandleWax, OnWatch, HearthAsh, SparkStone, Vent, Kindling, Afterheat, Relief,
        Torchbearer, MirrorGuard, Vigil, TwinCandles, SunForge, WatchOath, CinderCrown, TwinSuns, FirstLight,
        SeaSpray=64, Reef, FishHook, Tidemark, Rudder, Undertow, DropAnchor, Tailwind, Pilot,
        Ferry, StormEye, Sail, Breaker, MoonPull, DeepCurrent, TidalMoon, Trident, SeaOfTime,
        Film=82, Viewfinder, Vignette, FlashPowder, FocusRing, LensFilter, Transfer, Develop, FreezeFrame,
        ReloadFilm, WideAngle, DoubleExposure, StarMap, Reflector, LightTrail, Astrolabe, Eclipse, SleeplessStars
    };
    static_assert(int32(Tinder)==int32(FloorDice::FirstSignature) && SleeplessStars+1==int32(FloorDice::LoneLevel));

    // "Two defensive dice" means any two of them, however many are out.
    template<typename T> void EachPair(int32 Mask,const TArray<int32>& V,T Visit)
    {
        for(int32 I=0;I<V.Num();++I) for(int32 J=I+1;J<V.Num();++J)
            if((Mask&(1<<I)) && (Mask&(1<<J)) && V[I] && V[J]) Visit(I,J);
    }

    int32 SingleThrow(int32 Mask)
    {
        return Mask && FMath::IsPowerOfTwo(uint32(Mask)) ?
            int32(FMath::CountTrailingZeros(uint32(Mask))) : INDEX_NONE;
    }

    // Fixed bonuses have one source of truth for the reference, previews and commit.
    FFloorHeroes::FReward Fixed(const TArray<FFloorDie>& Bag,const TArray<int32>& Slots,
                              int32 SentOff,int32 Hero,int32 Row,TFunctionRef<void(int32)> Note)
    {
        FFloorHeroes::FReward Out{TEXT(""),0,0};
        if(Slots.IsEmpty()) return Out;
        const int32 Kind=Hero==0 && (Row==2 || Row==8) ? OnWatch : Hero==1 && Row==1 ? FishHook :
                         Hero==2 && Row==0 ? Film : Hero==2 && (Row==4 || Row==10) ? StarMap : INDEX_NONE;
        if(Kind==INDEX_NONE) return Out;
        for(int32 Id=0;Id<Bag.Num();++Id){
            if(Bag[Id].Kind!=Kind || Bag[Id].bCursedLocked || Id==SentOff || Slots.Contains(Id)!=(Kind!=StarMap)) continue;
            if(Kind==OnWatch) Out.Attack=4;
            if(Kind==FishHook) Out.Attack=2;
            if(Kind==Film) Out.Block=12;
            if(Kind==StarMap) Out.Block=5;
            Note(Kind);
            break;
        }
        return Out;
    }
}

FFloorHeroes::FReward FFloorHand::SignatureCombo(const TArray<FFloorDie>& Bag,int32 Hero,int32 Row) const
{
    return SignatureRules::Fixed(Bag,Slots,SentOff,Hero,Row,[](int32){});
}

void FFloorHand::SignatureMods(const TArray<FFloorDie>& Bag,int32 Source,int32 Sacrificed,
                              TFunctionRef<void(int32,int32,int32,int32,int32)> Add) const
{
    using namespace SignatureRules;
    const int32 Disabled=FloorDice::Unscored(Bag,Slots,Current)|Sacrificed;
    TArray<int32> Filtered;
    if(Disabled){
        Filtered=Current;
        for(int32 I=0;I<Slots.Num();++I) if(Disabled&(1<<I)) Filtered[I]=0;
    }
    const auto& V=Disabled?Filtered:Current;
    const int32 Thrown=SubSlot==INDEX_NONE ? Rerolled : 0;
    const int32 Solo=SingleThrow(Thrown);
    const int32 Guards=GuardsOf(Bag,Slots);
    const auto Guard=[Guards](int32 J){return (Guards&(1<<J))!=0;};
    const auto GuardPairs=[&](TFunctionRef<void(int32,int32)> Visit){
        EachPair(Guards,V,[&](int32 A,int32 B){ if(V[A]<V[B]) Visit(A,B); else Visit(B,A); });
    };
    for(int32 I=0;I<Slots.Num();++I){
        if(Source>=0 && Source!=I) continue;
        const int32 Kind=Bag[Slots[I]].Kind;
        if(Kind<Tinder || Kind>SleeplessStars || !V[I]) continue;
        const auto Change=[&](int32 Slot,int32 Face){ Add(Kind,Slot,Face,INDEX_NONE,0); };
        // Add validates both target faces against the actual (possibly tuned) dice.
        switch(Kind){
        case SparkStone:
            if(V.Contains(1)) Change(I,1);
            break;
        case Vent:
            GuardPairs([&](int32 Low,int32 High){ if(V[High]-V[Low]==1) Change(Low,V[High]); });
            break;
        case MirrorGuard:
            GuardPairs([&](int32 Low,int32 High){
                if(V[High]-V[Low]!=2) return;
                if(V[Low]==2) Change(High,2);
                else Add(Kind,High,2,Low,2);
            });
            break;
        case CinderCrown:
            GuardPairs([&](int32 A,int32 B){
                if(V[A]==V[B]) for(int32 J=0;J<V.Num();++J) if(!Guard(J)) Change(J,V[A]);
            });
            break;
        case FirstLight:
            GuardPairs([&](int32 A,int32 B){ if(V[B]<4) Add(Kind,FMath::Min(A,B),4,FMath::Max(A,B),4); });
            break;
        case Rudder:
            if((Thrown&(1<<I)) && (V[I]==3 || V[I]==4)) Change(I,6);
            break;
        case Undertow:
            for(int32 J=0;J<Slots.Num();++J)
                if(J!=I && V[J]==V[I]){Change(I,7-V[I]); break;}
            break;
        case Pilot:
            if(SubSlot!=INDEX_NONE) Change(SubSlot,6);
            break;
        case StormEye:
            if(Solo==I && V[I]<6) Change(I,FMath::Min(6,V[I]+2));
            break;
        case Sail:
            GuardPairs([&](int32 A,int32 B){ if(V[A]+V[B]==7) Change(I,6); });
            break;
        case MoonPull:
            for(int32 A=0;A<Slots.Num();++A) if(V[A]==2)
                for(int32 B=0;B<Slots.Num();++B) if(V[B]==5) Add(Kind,A,1,B,6);
            break;
        case Trident:{
            int32 MinSword=7, Swords=0;
            for(int32 J=0;J<V.Num();++J) if(!Guard(J)){MinSword=FMath::Min(MinSword,V[J]);++Swords;}
            if(MinSword>=4 && Swords>=3)
                for(int32 J=0;J<V.Num();++J) if(!Guard(J) && V[J]==MinSword) Change(J,6);
            break;
        }
        case SeaOfTime:
            for(int32 J=0;J<Slots.Num();++J) if(V[I]+V[J]==7){
                Change(V[I]<V[J]?I:J,FMath::Max(V[I],V[J]));
                Change(V[I]>V[J]?I:J,FMath::Min(V[I],V[J]));
            }
            break;
        case FocusRing:{
            if(Disabled) break;
            TArray<int32> Trial=V;
            for(int32 J=0;J<Slots.Num();++J){
                for(int32 Step:{-1,1}){
                    Trial[J]=V[J]+Step;
                    if(Trial[J]>=1 && Trial[J]<=6 && FloorDice::FScoredHand(Trial,0).bStraight)
                        Change(J,Trial[J]);
                }
                Trial[J]=V[J];
            }
            break;
        }
        case LensFilter:
            if(Solo!=INDEX_NONE)
                for(int32 Step:{-1,1}) if(!V.Contains(V[Solo]+Step)) Change(Solo,V[Solo]+Step);
            break;
        case Transfer:
            if(FloorDice::FScoredHand(Current,Disabled).Row==1)
                for(int32 J=0;J<Slots.Num();++J) if(J!=I && V[J]==V[I]){
                    if(!V.Contains(1)) Change(I,1);
                    if(!V.Contains(6)) Change(I,6);
                }
            break;
        case FreezeFrame:
            if(PrevSlots.Contains(Slots[I]) && FloorDice::FScoredHand(PrevValues,FloorDice::Unscored(Bag,PrevSlots,PrevValues)).bScatter)
                for(int32 N=2;N<=5;++N) if(!PrevValues.Contains(N)) Change(I,N);
            break;
        case Reflector:
            if(Solo!=INDEX_NONE && Guard(Solo))
                for(int32 J=0;J<V.Num();++J) if(J!=Solo && Guard(J)) Change(J,V[Solo]);
            break;
        case LightTrail:
            if(!Disabled && FloorDice::FScoredHand(V,0).Row==1){
                int32 Missing[2]={},Found=0;
                for(int32 N=1;N<=6 && Found<2;++N) if(!V.Contains(N)) Missing[Found++]=N;
                for(int32 A=0;A<Slots.Num();++A) for(int32 B=A+1;B<Slots.Num();++B) if(V[A]==V[B]){
                    Add(Kind,A,Missing[0],B,Missing[1]);
                    Add(Kind,A,Missing[1],B,Missing[0]);
                }
            }
            break;
        case SleeplessStars:
            if(Solo!=INDEX_NONE) for(int32 N=1;N<=6;++N) if(!First.Contains(N)) Change(Solo,N);
            break;
        default:break;
        }
    }
}

void FFloorHand::SignatureScore(const TArray<FFloorDie>& Bag,int32 Hero,
                               FFloorResult& Out,TFunctionRef<void(int32)> Note) const
{
    using namespace SignatureRules;
    TArray<int32> Filtered;
    if(Out.DisabledMask){
        Filtered=Out.Values;
        for(int32 I=0;I<Slots.Num();++I) if(Out.DisabledMask&(1<<I)) Filtered[I]=0;
    }
    const auto& V=Out.DisabledMask?Filtered:Out.Values;
    const int32 Row=Out.ComboRow;
    const auto Guaranteed=Fixed(Bag,Slots,SentOff,Hero,Row,Note);
    Out.Attack+=Guaranteed.Attack;
    Out.Block+=Guaranteed.Block;
    if(Out.bScatter && Row){
        const auto Beside=Fixed(Bag,Slots,SentOff,Hero,0,Note);
        Out.Attack+=Beside.Attack;
        Out.Block+=Beside.Block;
    }
    // Index by kind within this hero's pool. A copied die increases draw odds,
    // but only the strongest qualifying instance of a trait awards points.
    if(Hero<0 || Hero>=FFloorHeroes::HeroCount) return;
    constexpr int32 PerHero=18;
    const int32 Start=Tinder+PerHero*Hero;
    int32 Attack[PerHero]={},Block[PerHero]={},Counts[FFloorDie::MaxFace+1]={},Sum=0;
    for(int32 N:V){ ++Counts[N]; Sum+=N; }
    const int32 Guards=Out.GuardMask;
    const auto Guard=[Guards](int32 J){return (Guards&(1<<J))!=0;};
    const bool Distinct=Out.bScatter || Row==4 || Row==10;
    int32 Missing=0;
    for(int32 N=1;N<=6 && !Missing;++N) if(!Counts[N]) Missing=N;
    int32 Twin=0, Widest=0;
    bool Seven=false;
    EachPair(Guards,V,[&](int32 A,int32 B){
        if(V[A]==V[B]) Twin=FMath::Max(Twin,V[A]);
        Widest=FMath::Max(Widest,FMath::Abs(V[A]-V[B]));
        Seven|=V[A]+V[B]==7;
    });
    // Reroll traits use physical landings, before applying any face edits.
    const int32 Thrown=SubSlot==INDEX_NONE ? Rerolled & ~Out.DisabledMask : 0;
    const int32 Solo=SingleThrow(Thrown);
    for(int32 Id=0;Id<Bag.Num();++Id){
        const int32 Kind=Bag[Id].Kind;
        if(Kind<Start || Kind>=Start+PerHero || Bag[Id].bCursedLocked) continue;
        const int32 I=Slots.IndexOfByKey(Id);
        int32 A=0,B=0;
        if(Kind==Relief && SubSlot!=INDEX_NONE && (I==SubSlot || Id==SentOff)) A=18;
        if(I==INDEX_NONE && Id!=SentOff){
            if(Kind==Vigil && Twin) B=4;
            if(Kind==DeepCurrent)
                for(int32 J=0;J<Slots.Num();++J) if((Thrown&(1<<J)) && Current[J]==6) A+=3;
        }
        if(I!=INDEX_NONE && V[I]) switch(Kind){
        case Tinder: if(V[I]==1) A=12; break;
        case CandleWax: if(Widest>=3) B=2; break;
        case HearthAsh: if(PrevSlots.Contains(Id)) B=5; break;
        case Kindling: for(int32 J=0;J<V.Num();++J) if(V[J]==1) A+=8; break;
        case Afterheat:
            EachPair(GuardsOf(Bag,PrevSlots)&~FloorDice::Unscored(Bag,PrevSlots,PrevValues),PrevValues,
                [&](int32 X,int32 Y){ if(PrevValues[X]==PrevValues[Y]) A=12; });
            break;
        case Torchbearer: if(Row>0 && Out.IsolatedMask==(1<<I)) B=V[I]; break;
        case TwinCandles:
            if(Row==2 || Row==8) for(int32 N=1;N<=FFloorDie::MaxFace;++N) if(Counts[N]==2){ A=6*N; break; }
            break;
        case SunForge: A=2*Twin; break;
        case WatchOath: if(Counts[1]>=3 || Counts[2]>=3) B=6; break;
        case TwinSuns: A=(Counts[1]/2)*6; B=(Counts[1]/2)*3; break;
        case SeaSpray: if((Thrown&(1<<I)) && Current[I]>=5) A=14; break;
        case Reef: if(Seven) B=12; break;
        case Tidemark: if(!Out.DisabledMask && (Sum==14 || Sum==21)) B=4; break;
        case DropAnchor:
            if(Thrown) for(int32 J=0;J<Slots.Num();++J) if(!(Rerolled&(1<<J)) && V[J]==6 && First[J]==6) A+=9;
            break;
        case Tailwind: if(V[I]<7 && Counts[7-V[I]]) A=2*(7-V[I]); break;
        case Ferry:
            EachPair(~Guards,V,[&](int32 X,int32 Y){
                if(V[X]+V[Y]!=7) return;
                for(int32 J=0;J<V.Num();++J) if(J!=X && J!=Y && !Guard(J)) A=FMath::Max(A,V[J]);
            });
            break;
        case Breaker:
            if(FMath::CountBits64(uint64(Thrown))>=3){
                for(int32 J=0;J<Slots.Num();++J) if(V[J]) A+=Current[J]-First[J];
                A=FMath::Clamp(A,0,24);
            }
            break;
        case TidalMoon:{
            int32 Pairs=0;
            for(int32 N=1;N<=3;++N) Pairs+=FMath::Min(Counts[N],Counts[7-N]);
            B=4*Pairs;
            A=Pairs>=3?30:Pairs==2?14:0;
            break;
        }
        case Viewfinder: if(Solo>=0 && !Guard(Solo)) A=12; break;
        case Vignette: if(Out.bScatter && (!Counts[3] || !Counts[4])) A=20; break;
        case FlashPowder: if(Solo!=INDEX_NONE && Current[Solo]==First[Solo]) B=4; break;
        case Develop: if(Solo!=INDEX_NONE) B=FMath::Abs(Current[Solo]-First[Solo]); break;
        case ReloadFilm:
            if(SubSlot!=INDEX_NONE && !First.Contains(Current[SubSlot])) B=Current[SubSlot];
            break;
        case WideAngle: if(Out.bScatter) A=B=2*Missing; break;
        case DoubleExposure:
            if(Solo!=INDEX_NONE){
                const FloorDice::FScoredHand Was(First,FloorDice::Unscored(Bag,Slots,First));
                const auto Bonus=FloorDice::RowReward(Hero,Was.Row,Was.bScatter);
                A=Bonus.Attack;
                B=Bonus.Block;
            }
            break;
        case Astrolabe:
            if(Distinct){
                for(int32 J=0;J<V.Num();++J) if(!Guard(J)) A+=V[J];
                A=A*(20-Missing)/10;
            }
            break;
        case Eclipse:
            if(Distinct) for(int32 J=0;J<Slots.Num();++J) if(V[J]==1 || V[J]==6){
                if(Guard(J)) B+=V[J];
                else A+=V[J];
            }
            break;
        default:break;
        }
        Attack[Kind-Start]=FMath::Max(Attack[Kind-Start],A);
        Block[Kind-Start]=FMath::Max(Block[Kind-Start],B);
    }
    for(int32 I=0;I<PerHero;++I) if(Attack[I] || Block[I]){
        Out.Attack+=Attack[I];
        Out.Block+=Block[I];
        Note(Start+I);
    }
}
