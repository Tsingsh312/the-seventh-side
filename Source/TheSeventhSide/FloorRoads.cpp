#include "FloorRoute.h"

namespace DiceTable
{
    // Every layer draws its own silhouette: two or three rooms abreast, now and
    // then a single door, lanes that split and meet in different places. Only
    // the pacing is fixed. Fights and rooms alternate, the boss is thirteenth.
    void FFloorRoute::LayRoads(FRandomStream& Layout,TArray<int32>& Unseen)
    {
        constexpr int32 Last=12;
        auto Chance=[&](int32 Percent){return Layout.RandRange(1,100)<=Percent;};

        // Which columns promise something to every lane that enters them.
        const int32 Inn=Chance(50)?5:7;
        TArray<int32> Stalls={3,5,7};
        Stalls.Remove(Inn);
        const int32 Market=Stalls[Layout.RandRange(0,1)];
        const int32 Door=Chance(55)?(Chance(50)?4:8):INDEX_NONE;

        TArray<int32> Column[Last+1];
        int32 Cover[Last+1]={};
        auto Place=[&](int32 Rank,int32 Row){
            const ERoom Type=Rank==Last?ERoom::Boss:Rank%2?ERoom::Unknown:ERoom::Fight;
            Column[Rank].Add(Map.Add(FMapNode{Rank,Row,Rank<4?0:Rank<8?1:2,Type,Type==ERoom::Boss?4:INDEX_NONE,{}}));
        };
        bool bStraight=false;
        for(int32 Rank=0;Rank<=Last;++Rank){
            if(Rank==0 || Rank==Last) Place(Rank,3);
            else if(Rank==Door) Place(Rank,Layout.RandRange(2,4));
            else if(Chance(50)){
                Place(Rank,Layout.RandRange(0,2));
                Place(Rank,Layout.RandRange(4,6));
            }else{
                const int32 Top=Layout.RandRange(0,1), Mid=Layout.RandRange(Top+2,4);
                Place(Rank,Top);
                Place(Rank,Mid);
                Place(Rank,Layout.RandRange(Mid+2,6));
            }
            if(!Rank) continue;

            // Walk down both columns at once. Lanes built this way never cross.
            const auto& From=Column[Rank-1];
            const auto& To=Column[Rank];
            const int32 A=From.Num(), Z=To.Num();
            const bool bPromise=Rank==Inn || Rank==Market || Rank==Last-1;
            // Two fights look alike on the map, so most forks lead into rooms.
            const int32 Ahead=Rank%2?40:75;
            TArray<int32,TInlineAllocator<3>> Reach;
            for(;;){
                Reach.Init(0,A);
                int32 I=0, J=0, Links=1;
                Reach[0]=1;
                while(I<A-1 || J<Z-1){
                    const bool Both=I<A-1 && J<Z-1;
                    const int32 Draw=Both?Layout.RandRange(1,100):0;
                    if(!Both){if(I<A-1) ++I; else ++J;}
                    else if(Draw<=Ahead){++I;++J;}
                    else if(Draw&1) ++I;
                    else ++J;
                    Reach[I]|=1<<J;
                    ++Links;
                }
                const bool Plain=A==Z && A>1 && Links==A;
                if(Plain && bStraight) continue;
                if(A>1 && Reach.ContainsByPredicate([](int32 Set){return Set==7;})) continue;
                // The fewest doors that serve every lane. One must stay free,
                // or the whole column would be the same room.
                Cover[Rank]=0;
                if(bPromise){
                    TArray<int32,TInlineAllocator<7>> Best;
                    int32 Least=Z;
                    for(int32 Set=1;Set<(1<<Z)-1;++Set){
                        const int32 Size=FMath::CountBits(uint64(Set));
                        if(Size>Least || Reach.ContainsByPredicate([&](int32 Lane){return !(Lane&Set);})) continue;
                        if(Size<Least) Best.Reset();
                        Least=Size;
                        Best.Add(Set);
                    }
                    if(Best.IsEmpty()) continue;
                    Cover[Rank]=Best[Layout.RandRange(0,Best.Num()-1)];
                }
                bStraight=Plain;
                break;
            }
            for(int32 I=0;I<A;++I) for(int32 J=0;J<Z;++J) if(Reach[I]&(1<<J)) Map[From[I]].Next.Add(To[J]);
        }

        // One coach in each of the last two halls, sometimes two of three.
        for(int32 Rank:{6,10}){
            const auto& Hall=Column[Rank];
            const int32 First=Layout.RandRange(0,Hall.Num()-1);
            Map[Hall[First]].Type=ERoom::Elite;
            if(Hall.Num()==3 && Chance(35)) Map[Hall[(First+Layout.RandRange(1,2))%3]].Type=ERoom::Elite;
            for(int32 Id:Hall) if(Map[Id].Type==ERoom::Elite) Map[Id].Rival=3;
        }

        for(int32 Rank:{Inn,Market,Last-1})
            for(int32 J=0;J<Column[Rank].Num();++J)
                if(Cover[Rank]&(1<<J)) Map[Column[Rank][J]].Type=Rank==Market?ERoom::Shop:ERoom::Rest;

        // Encounters are drawn without repeats until the layer has seen them all.
        // None of them carves dice, that is the lounge's business. Empty lanes
        // need an undefeated rival, certain only at first.
        TArray<ERoom> Pool={ERoom::Aid,ERoom::Locker,ERoom::Lost,ERoom::Copier,ERoom::Lane};
        auto Mystery=[&](int32 Id){
            if(Map[Id].Zone) Pool.Remove(ERoom::Lane);
            if(Pool.IsEmpty()) Pool={ERoom::Aid,ERoom::Locker,ERoom::Lost,ERoom::Copier};
            const int32 Index=Layout.RandRange(0,Pool.Num()-1);
            Map[Id].Type=Pool[Index];
            Pool.RemoveAtSwap(Index);
        };
        auto Shuffle=[&](auto& List){
            for(int32 I=List.Num()-1;I>0;--I) List.Swap(I,Layout.RandRange(0,I));
        };

        // The first choice comes after the watchman's gift. No shop yet, the
        // purse is all but empty.
        TArray<ERoom> Opening={ERoom::Cache,ERoom::Recycle,ERoom::Unknown};
        Shuffle(Opening);
        TArray<int32> Blank;
        for(int32 J=0;J<Column[1].Num();++J)
            if(Opening[J]==ERoom::Unknown) Unseen.Add(Column[1][J]);
            else Map[Column[1][J]].Type=Opening[J];
        // One question mark is kept late, where the clock may hide.
        Unseen.Add(Column[9][Layout.RandRange(0,Column[9].Num()-1)]);
        for(int32 Rank=3;Rank<Last;Rank+=2)
            for(int32 Id:Column[Rank]) if(Map[Id].Type==ERoom::Unknown && !Unseen.Contains(Id)) Blank.Add(Id);
        Shuffle(Blank);

        TArray<ERoom> Rooms={ERoom::Recycle,ERoom::Cache,ERoom::Shop};
        if(Blank.Num()>=7) Rooms.Add(Chance(50)?ERoom::Recycle:ERoom::Cache);
        if(Blank.Num()>=9) Rooms.Add(Rooms.Last()==ERoom::Cache?ERoom::Recycle:ERoom::Cache);
        for(const ERoom Room:Rooms){
            // Keep equal rooms out of one column, and out of neighbours if possible.
            int32 Pick=0, Least=MAX_int32;
            for(int32 I=0;I<Blank.Num();++I){
                int32 Crowd=0;
                for(int32 Step:{-2,0,2}) if(const int32 Near=Map[Blank[I]].Rank+Step; Near>0 && Near<Last)
                    for(int32 Id:Column[Near]) Crowd+=Map[Id].Type==Room?(Step?1:4):0;
                if(Crowd<Least){Least=Crowd;Pick=I;}
            }
            Map[Blank[Pick]].Type=Room;
            Blank.RemoveAt(Pick);
        }
        Unseen.Append(Blank);
        Unseen.Sort();
        for(int32 Id:Unseen) Mystery(Id);
        Entrance=0;
    }
}
