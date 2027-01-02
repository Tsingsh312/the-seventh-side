#include "FloorRoute.h"

namespace DiceTable
{
    void FFloorRoute::MakeMap(int32 Seed)
    {
        Map.Reset();
        Trail.Reset();
        Destinations.Reset();
        Reachable.Reset();
        Current=INDEX_NONE;
        FRandomStream Layout(Seed);
        TArray<int32> Unseen;
        if(bOldRoads) OldRoads(Layout);
        else LayRoads(Layout,Unseen);
        CastRooms(Layout);
        // Last, so every earlier draw falls where it always did.
        if(!bOldTales) PlaceTales(Unseen);
    }

    // The map every run had before the roads were drawn afresh. A run already
    // under way walks it to the end of its layer.
    void FFloorRoute::OldRoads(FRandomStream& Layout)
    {
        auto Flip=[&](){return Layout.RandRange(0,1)!=0;};
        auto Node=[&](int32 Rank,int32 Row,ERoom Type){
            const int32 Rival=Type==ERoom::Boss?4:Type==ERoom::Elite?3:INDEX_NONE;
            return Map.Add(FMapNode{Rank,Row,Rank<4?0:Rank<10?1:2,Type,Rival,{}});
        };
        auto Link=[&](int32 A,int32 B){Map[A].Next.Add(B);};

        // An encounter has a fixed identity, even if the player never sees it.
        // Empty lanes require an undefeated rival, guaranteed only in the foyer.
        TArray<ERoom> Pool;
        auto Events=[&](int32 Zone){
            Pool={ERoom::Aid,ERoom::Locker,ERoom::Lost,ERoom::Workshop,ERoom::Copier,ERoom::Diving};
            if(Zone==0) Pool.Add(ERoom::Lane);
        };
        auto Mystery=[&](){
            const int32 Index=Layout.RandRange(0,Pool.Num()-1);
            const auto Kind=Pool[Index];
            Pool.RemoveAtSwap(Index);
            return Kind;
        };

        // One watchman guards the foyer. The first real choice comes after
        // his reward: guaranteed supplies, a mystery, or trimming the bag.
        Events(0);
        Entrance=Node(0,3,ERoom::Fight);
        const bool UpperCache=Flip();
        const int32 First=Node(1,1,UpperCache?ERoom::Cache:ERoom::Recycle);
        Node(1,3,Mystery());
        Node(1,5,UpperCache?ERoom::Recycle:ERoom::Cache);
        for(int32 I=0;I<3;++I) Link(Entrance,First+I);
        const int32 Hall=Node(2,1,ERoom::Fight);
        Node(2,3,ERoom::Fight);
        Node(2,5,ERoom::Fight);
        Link(First,Hall);
        for(int32 I=0;I<3;++I) Link(First+1,Hall+I);
        Link(First+2,Hall+2);

        const bool Offset=Flip();
        const int32 Exit=Node(3,0,Mystery());
        Node(3,2,Offset?ERoom::Recycle:ERoom::Rest);
        Node(3,4,Offset?ERoom::Rest:ERoom::Recycle);
        Node(3,6,Mystery());
        for(int32 I=0;I<3;++I){
            Link(Hall+I,Exit+I);
            Link(Hall+I,Exit+I+1);
        }
        int32 Previous=Exit;
        for(int32 Zone=1;Zone<=2;++Zone){
            Events(Zone);
            const int32 X=Zone==1?4:10;
            const int32 Gate=Node(X,1,ERoom::Fight);
            Node(X,3,ERoom::Fight);
            Node(X,5,ERoom::Fight);
            if(Zone==1){
                Link(Previous,Gate);
                Link(Previous+1,Gate); Link(Previous+1,Gate+1);
                Link(Previous+2,Gate+1); Link(Previous+2,Gate+2);
                Link(Previous+3,Gate+2);
            }else{
                // At the pool boundary each lane continues, plus two bridges.
                for(int32 I=0;I<3;++I) Link(Previous+I,Gate+I);
                for(int32 I=0;I<2;++I){
                    const int32 Side=Flip()?0:1;
                    Link(Previous+I+Side,Gate+I+1-Side);
                }
            }

            const bool UpperMill=Flip();
            const int32 Fork=Node(X+1,0,UpperMill?ERoom::Recycle:Mystery());
            Node(X+1,2,Mystery());
            Node(X+1,4,Zone==1?ERoom::Recycle:Mystery());
            Node(X+1,6,UpperMill?Mystery():ERoom::Recycle);
            for(int32 I=0;I<3;++I){
                Link(Gate+I,Fork+I);
                Link(Gate+I,Fork+I+1);
            }

            // The outer lanes bypass two real rooms. The inside lanes trade
            // another battle for a chance at exclusive gear or an encounter.
            const bool Join=Flip();
            const int32 Upper=Node(X+2,Join?3:2,ERoom::Fight);
            const int32 Lower=Join?Upper:Node(X+2,4,ERoom::Fight);
            Link(Fork+1,Upper);
            Link(Fork+2,Lower);
            const bool BonusAbove=Flip();
            const int32 Top=Node(X+3,2,BonusAbove?ERoom::Cache:Mystery());
            const int32 Bottom=Node(X+3,4,BonusAbove?Mystery():ERoom::Cache);
            Link(Upper,Top);
            Link(Lower,Bottom);
            if(!Join){
                if(Flip()) Link(Upper,Bottom);
                else Link(Lower,Top);
            }
            const bool OuterElite=Flip(), InnerElite=Flip();
            const int32 Arena=Node(X+4,0,OuterElite?ERoom::Elite:ERoom::Fight);
            Node(X+4,2,InnerElite?ERoom::Elite:ERoom::Fight);
            Node(X+4,4,InnerElite?ERoom::Fight:ERoom::Elite);
            Node(X+4,6,OuterElite?ERoom::Fight:ERoom::Elite);
            Link(Fork,Arena); Link(Fork+3,Arena+3);
            Link(Top,Arena+1); Link(Bottom,Arena+2);
            // One exit on each detour also joins a short lane before the fight.
            if(Flip()) Link(Top,Arena);
            else Link(Bottom,Arena+3);

            Previous=Node(X+5,1,ERoom::Rest);
            Node(X+5,3,Zone==1?Mystery():ERoom::Cache);
            Node(X+5,5,ERoom::Rest);
            Link(Arena,Previous);
            Link(Arena+1,Previous); Link(Arena+1,Previous+1);
            Link(Arena+2,Previous+1); Link(Arena+2,Previous+2);
            Link(Arena+3,Previous+2);
        }
        const int32 Boss=Node(16,3,ERoom::Boss);
        for(int32 I=0;I<3;++I) Link(Previous+I,Boss);
    }

    void FFloorRoute::CastRooms(FRandomStream& Layout)
    {
        // Put the rare clock behind an existing question mark. It changes
        // neither the visible room count nor the connections on that seed.
        if(Layout.RandRange(1,100)<=2){
            TArray<int32> Candidates;
            for(int32 Id=0;Id<Map.Num();++Id){
                const auto& N=Map[Id];
                if(N.Zone==2 && N.Type>=ERoom::Aid && N.Type<=ERoom::Lane) Candidates.Add(Id);
            }
            if(Candidates.Num()) Map[Candidates[Layout.RandRange(0,Candidates.Num()-1)]].Type=ERoom::Clock;
        }

        // Assign each opponent once, avoiding a rematch on incoming paths.
        TArray<int32> LastRivals;
        LastRivals.Init(0,Map.Num());
        for(int32 Id=0;Id<Map.Num();++Id){
            auto& N=Map[Id];
            N.Next.Sort([this](int32 A,int32 B){return Map[A].Row<Map[B].Row;});
            if(N.Type==ERoom::Fight){
                TArray<int32> Rivals;
                for(int32 I=0;I<3;++I) if(!(LastRivals[Id]&(1<<I))) Rivals.Add(I);
                if(Rivals.IsEmpty()) Rivals={0,1,2};
                N.Rival=N.Rank==0?0:Rivals[Layout.RandRange(0,Rivals.Num()-1)];
                LastRivals[Id]=1<<N.Rival;
            }
            for(int32 To:N.Next) LastRivals[To]|=LastRivals[Id];
        }
        // Later opponents step in for some of the first ones. A stream of its
        // own keeps rooms, roads and shops of every seed exactly where they were.
        if(!bLegacyMap && !bOldCast){
            FRandomStream Casting(int32(uint32(RunSeed)*0x9e3779b1u^uint32(Layer)*0x51ed270bu));
            const int32 Pair=FirstLate+2*(Layer-1);
            TArray<int32> Before;
            Before.Init(0,Map.Num());
            for(int32 Id=0;Id<Map.Num();++Id){
                auto& N=Map[Id];
                const int32 Draw=Casting.RandRange(0,99);
                if(N.Type==ERoom::Elite && Draw<55) N.Rival=FirstLateElite+Layer-1;
                else if(N.Type==ERoom::Fight && N.Rank>0 && Draw<60){
                    const int32 Pick=Pair+(Draw&1), Other=Pair+1-(Draw&1);
                    if(!(Before[Id]&(1<<Pick))) N.Rival=Pick;
                    else if(!(Before[Id]&(1<<Other))) N.Rival=Other;
                }
                if(N.Rival!=INDEX_NONE) Before[Id]=1<<N.Rival;
                for(int32 To:N.Next) Before[To]|=Before[Id];
            }
        }
        // Preserve the old generator's complete sequence for existing runs.
        // Shops replace only mysteries, never the unique clock, a visible cache
        // or a guaranteed removal opportunity. Most lanes pass at least one.
        if(bOldRoads && !bLegacyMap){
            auto ReplaceMystery=[&](int32 Rank,ERoom Room){
                TArray<int32> ChoicesAtRank;
                for(int32 Id=0;Id<Map.Num();++Id){
                    const auto& N=Map[Id];
                    if((Rank<0 ? N.Rank>1 : N.Rank==Rank) && N.Type>=ERoom::Aid && N.Type<ERoom::Clock)
                        ChoicesAtRank.Add(Id);
                }
                if(ChoicesAtRank.Num())
                    Map[ChoicesAtRank[Layout.RandRange(0,ChoicesAtRank.Num()-1)]].Type=Room;
            };
            ReplaceMystery(5,ERoom::Shop);
            ReplaceMystery(11,ERoom::Shop);
            if(!bFewShops) for(int32 Rank:{3,9}) ReplaceMystery(Rank,ERoom::Shop);
            ReplaceMystery(-1,ERoom::Artisan);
        }

        // Cache the downstream sets so missed branches can be dimmed without
        // hiding a later merge that remains reachable.
        Reachable.SetNum(Map.Num());
        for(int32 Id=Map.Num()-1;Id>=0;--Id){
            auto& Set=Reachable[Id];
            Set.Init(false,Map.Num());
            Set[Id]=true;
            for(int32 To:Map[Id].Next) Set.CombineWithBitwiseOR(Reachable[To],EBitwiseOperatorFlags::MaxSize);
        }
    }

    bool FFloorRoute::CanReach(int32 From,int32 To) const
    {
        return Map.IsValidIndex(To) && (From==INDEX_NONE ||
            (Reachable.IsValidIndex(From) && Reachable[From][To]));
    }

    FFloorRoute::ERoom FFloorRoute::VisibleRoom(int32 Id) const
    {
        const auto Type=Map[Id].Type;
        const bool Hidden=(Type>=ERoom::Aid && Type<=ERoom::Clock) || Type==ERoom::Artisan || Type==ERoom::Tale;
        return Hidden && !Trail.Contains(Id) ? ERoom::Unknown : Type;
    }
}
