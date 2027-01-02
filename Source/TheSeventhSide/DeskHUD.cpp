#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "DiceGeometry.h"
#include "FloorGear.h"
#include "FloorHeroes.h"
#include "ProceduralMeshComponent.h"

namespace DiceTable::GearArt {void DrawItem(FCombatPaint& B,FVector2D At,float Size,int32 Id);}

// Rewards, shops, the poured bag and the workbench all follow one layout:
// models on the felt, rules beside them, leave and confirm at bottom centre.
void AAfterHoursHUD::DrawDesk(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using A=EFloorAction;
    using E=FFloorRoute::EAction;
    using I=ECombatIcon;
    using C=FLinearColor;
    using P=FVector2D;
    auto& F=G.Floor;
    const auto& R=F.Route;
    const auto& V=F.View;
    const auto& Desk=F.Desk;
    const EDesk Screen=F.Screen();
    FCombatPaint B(Canvas);
    const C Paper=B.Paper,Gold=B.Gold,Mist=B.Mist,Jade=B.Ice;
    const C Shadow(.001f,.005f,.012f,.72f);
    const C Faint=Mist.CopyWithNewOpacity(.42f);
    const auto& Act=F.Act;
    const auto& Room=G.RoomView;
    // The goods point of the fourth stand sits on the far rim of its tray.
    const P OnFelt(0,54);
    using Kind=FFloorPlay::FRoomAct::EKind;
    auto Anchor=[&](int32 J){return B.Local(P(Project(Room.Goods[J])));};
    if(Act.On()){
        if(Act.Kind==Kind::Rest){
            const float Closed=FMath::SmoothStep(.76f,1.72f,Act.Age);
            const double H=Canvas->SizeY/B.L.S,W=Canvas->SizeX/B.L.S;
            B.Box({0,450},W,H,C(.002f,.003f,.006f,.74f*Closed));
            const double Cover=.5*H*Closed;
            for(double Sign:{-1.,1.}) B.Box({0,450+Sign*(H-Cover)*.5},W,Cover,C(0,0,0,.94f));
            if(Act.bDone){
                const float T=Act.Age-Act.Commit();
                const float Alpha=FMath::SmoothStep(0.f,.18f,T)*(1.f-FMath::SmoothStep(.48f,.72f,T));
                B.FloatingLabel(FString::Printf(TEXT("+%d"),Act.Heal),{0,470-48.*T},46,Paper.CopyWithNewOpacity(Alpha));
            }
        }else if(Act.Kind==Kind::Veil && Room.Goods.IsValidIndex(3) && G.StockOption(3)>=0){
            const float Uncovered=1.f-FMath::SmoothStep(.40f,.56f,Act.Age)+FMath::SmoothStep(1.16f,1.34f,Act.Age);
            if(Uncovered>.01f) GearArt::DrawItem(B,Anchor(3)+OnFelt,120*Uncovered,R.ShopGear);
        }else if(Act.Kind==Kind::Cut){
            for(int32 J=0;J<Act.Count;++J){
                const float T=(Act.Age-J*Act.CutSpan-1.23f)/.29f;
                if(T>0 && T<1 && G.DisplayDice.IsValidIndex(J)){
                    const auto& Piece=Act.Pieces[J];
                    const auto& Pose=G.DisplayDice[J]->GetComponentTransform();
                    const P At=B.Local(P(Project(Pose.TransformPosition(Faces[Piece.Side]*DiceTable::Half))));
                    B.Mark(I::Halo,At,276,Gold.CopyWithNewOpacity(.31f*FMath::Sin(PI*T)));
                }
            }
        }else if(Act.Kind==Kind::Copy){
            const bool Landed=Act.Age>=Act.MirrorLand;
            if(Act.Age>=Act.MirrorAt){
                B.Burst({0,405},Paper,(Act.Age-Act.MirrorAt)/.42f,150);
                const float T=Act.Age-Act.MirrorAt;
                const auto& Die=Act.Pieces[0].Die;
                B.FloatingLabel(Die.Name()+TEXT("  +1"),{0,640},30,B.Tier(FFloorDie::TierOf(Die.Kind)).CopyWithNewOpacity(
                    FMath::SmoothStep(.10f,.34f,T)*(1.f-FMath::SmoothStep(1.16f,1.38f,T))),500);
            }
            B.FloatingMark(I::Die,{349,45},Landed?28:25,Landed?Gold:Paper);
            B.FloatingLabel(FString::FromInt(R.Bag.Num()-int32(Act.bDone && !Landed)),{369,45},20,Landed?Gold:Paper,40,0);
            if(Landed) B.Burst({349,45},Gold,(Act.Age-Act.MirrorLand)/.32f,58);
        }else if(Act.Kind==Kind::Toss && Room.Bin.IsNearlyZero() && !G.DisplayDice.IsEmpty()){
            const P At=B.Local(P(Project(G.DisplayDice[0]->GetComponentLocation())));
            B.Mark(I::Halo,At,380,Shadow.CopyWithNewOpacity(FMath::Sin(PI*FMath::SmoothStep(.4f,1.1f,Act.Age))));
        }
        return;
    }
    const float Fade=Room.bInside && !F.bBag?Room.Labels:1.f;
    auto NameColor=[&](const FFloorDie& Die,float Opacity=1.f){
        return B.Tier(FFloorDie::TierOf(Die.Kind)).CopyWithNewOpacity(Opacity);
    };
    auto Named=[&](const FFloorDie& Die,P At,float Size,float Max,float Opacity=1.f,float Glow=0.f){
        if(Die.bCursedLocked) B.FloatingLabel(Die.Name(),At,Size,B.Red.CopyWithNewOpacity(Opacity),Max,.5f,Glow);
        else B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),At,Size,Max,Opacity);
        if(F.Chapters.Unseen.Contains(Die.Kind)){
            B.Bar(At-P(0,Size*1.05f),9,9,Gold.CopyWithNewOpacity(Opacity),4.5f);
            F.Glimpsed.AddUnique(Die.Kind);
        }
    };
    auto Hit=[&](P At,float W,float H,A Command,int32 Arg=0){
        const FFloorHit Item{B.Pt(At),P(W,H)*(.5*B.L.S),Command,Arg};
        F.Hits.Add(Item);
        return V.Drag<0 && Item.Contains(G.Pointer);
    };
    auto Say=[&](const FString& Text,P At,float Width,float Size,A Command,int32 Arg,bool On,bool Lit=false){
        const bool Over=On && Fade>.6f && Hit(At,Width,54,Command,Arg);
        C Ink=!On?Faint:Over || Lit?Gold:Paper;
        Ink.A*=Fade;
        B.FloatingLabel(Text,At-P(0,Over?3:0),Size,Ink,Width-12,.5f,Fade*(Over?1.f:Lit?.45f:0.f));
        return Over;
    };
    auto Origin=[&](const FFloorDie& Die,P At){
        const int32 HeroIndex=FFloorDie::OwnerOf(Die.Kind);
        const FString Text=HeroIndex<0?FString():FString(FFloorHeroes::Name(HeroIndex));
        const bool Guard=FFloorDie::Guards(Die.Kind);
        const double Span=.5*FMath::Min(214.,B.Pen.Width(Text,16*B.L.S)/B.L.S);
        if(!Die.bCursedLocked) B.FloatingMark(Guard?I::Shield:I::Sword,At-P(HeroIndex<0?0.:Span+7.,0),21,
            (Guard?Jade:Gold).CopyWithNewOpacity(Fade));
        if(HeroIndex>=0) B.FloatingLabel(Text,At+P(9,0),16,Paper.CopyWithNewOpacity(Fade),214);
    };
    auto Row=[&](const FString& Print,P At,float Size,C Tint){
        for(int32 J=0;J<Print.Len();++J) B.Face(Print[J]-'0',At+P((J-2.5)*(Size+6),0),Size,Tint);
    };
    auto State=[&](const FFloorDie& Die,P At){
        if(Die.bCursedLocked) B.FloatingLabel(TEXT("空白诅咒骰"),At,17,B.Red,260);
        else if(Die.bArtisanModified) B.FloatingLabel(TEXT("已重刻"),At,17,Mist,260);
    };

    const bool Bag=Screen==EDesk::Bag;
    const bool Shop=Screen==EDesk::Offer && F.AtCounter();
    const bool Lounge=Screen==EDesk::Lounge;
    const bool Carve=Screen==EDesk::Carve;
    B.Mark(I::Halo,{0,Screen==EDesk::Trial?62.:48.},Screen==EDesk::Trial?700:560,Shadow.CopyWithNewOpacity(.72f*Fade));
    const FString Title=Bag?FString::Printf(TEXT("骰袋    %d 颗"),R.Bag.Num()):Carve?FString(TEXT("重刻")):R.Title;
    const FString Note=Bag || Lounge?FString():F.Trophy()?FString(TEXT("纪念骰 · 下局第二战可选")):
        Screen==EDesk::Trial?(G.TrialThrow.Mask?FString(TEXT("满 30 分过关")):FString()):R.Note;
    // A page's dice offer keeps what the choice did in R.Note for the receipt.
    const FString ShownNote=!Bag && R.Tale>=0 && Screen==EDesk::Offer?FString::Printf(TEXT("%d 选 1，可跳过"),R.OfferCount()):Note;
    B.FloatingLabel(Title,{0,ShownNote.IsEmpty() && Screen!=EDesk::Trial?50.:38.},33,Paper.CopyWithNewOpacity(Fade),476);
    if(!ShownNote.IsEmpty()) B.FloatingLabel(ShownNote,{0,77},18,Gold.CopyWithNewOpacity(Fade),560);
    B.FloatingMark(I::Heart,{-490,45},24,B.Red);
    B.FloatingLabel(FString::Printf(TEXT("%d / 90"),R.HP),{-468,45},19,Paper,96,0);
    B.Coins({432,45},22,Gold);
    B.FloatingLabel(FString::FromInt(R.Gold),{454,45},20,Gold,85,0);
    const bool BagHot=Hit({362,45},72,50,A::Bag);
    const float BagY=BagHot?43.f:45.f;
    B.FloatingMark(Bag?I::Back:I::Die,{Bag?362.:349.,BagY},BagHot?28:25,BagHot?Gold:Paper);
    if(!Bag) B.FloatingLabel(FString::FromInt(R.Bag.Num()),{369,BagY},20,BagHot?Gold:Paper,40,0);

    if(!Bag && Room.bInside && Room.Remaining>.48f){
        if(Room.Stop==1 && Room.Goods.Num()>=4 && Fade>.01f){
            for(int32 J=0;J<4;++J){
                if(R.ShopSold&(1<<J)) continue;
                const P At=Anchor(J);
                if(J==3 && R.ShopGear>=0) GearArt::DrawItem(B,At+OnFelt,120*Fade,R.ShopGear);
                if(J<3 && R.ShopDice.IsValidIndex(J)){
                    const FFloorDie Die(R.ShopDice[J]);
                    B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),At+P(0,110),24,222,Fade);
                    if(F.Chapters.Unseen.Contains(Die.Kind)){
                        B.Bar(At+P(0,84),9,9,Gold.CopyWithNewOpacity(Fade),4.5f);
                        F.Glimpsed.AddUnique(Die.Kind);
                    }
                }
            }
        }
        return;
    }
    if(Lounge){
        for(int32 J=0;J<2;++J){
            const int32 Option=R.FindOption(J?E::Upgrade:E::Rest);
            if(Option<0) continue;
            const P At=Room.Goods.IsValidIndex(J)?Anchor(J):P(J?260:-260,350);
            const bool Over=Fade>.7f && Hit(At+P(0,72),375,328,A::Choose,Option);
            B.Mark(I::Halo,At,434,Shadow.CopyWithNewOpacity(.72f*Fade));
            B.FloatingLabel(R.Options[Option],At-P(0,Over?4:0),28,(Over?Gold:Paper).CopyWithNewOpacity(Fade),348,.5f,Over?Fade:0.f);
        }
        const int32 Skip=R.FindOption(E::Skip);
        if(Skip>=0) Say(R.Options[Skip],{0,832},222,24,A::Choose,Skip,true);
        return;
    }
    if(Shop){
        for(int32 J=0;J<4;++J){
            const int32 Option=G.StockOption(J);
            if(Option<0 || !Room.Goods.IsValidIndex(J) || Fade<.005f) continue;
            const P At=Anchor(J);
            const bool Lit=Desk.Pick==Option;
            const double Width=FMath::Clamp(FMath::Abs(Anchor(J?J-1:1).X-At.X)-12.,150.,318.);
            const bool Over=Fade>.70f && Hit(At+P(0,78),Width,410,A::DeskPick,Option);
            const float Alpha=Fade*(Lit || Over || Desk.Pick<0?1.f:.62f);
            if(Lit) B.Mark(I::Halo,At-P(0,34),278,Gold.CopyWithNewOpacity(.14f*Fade));
            B.Mark(I::Halo,At+P(0,168),402,Shadow.CopyWithNewOpacity(.74f*Fade));
            const int32 Price=R.OptionPrice(Option);
            if(J==3){
                if(Fade>.01f) GearArt::DrawItem(B,At+OnFelt-P(0,28*Room.GearLift),(120+14*Room.GearLift)*Fade,R.OptionGear(Option));
                B.FloatingLabel(FFloorGear::Name(R.ShopGear),At+P(0,130),25,Paper.CopyWithNewOpacity(Alpha),Width);
            }else{
                const FFloorDie Die=R.ShownDie(Option);
                Origin(Die,At+P(0,72));
                Named(Die,At+P(0,110),Lit?27:24,Width,Alpha,Lit?Fade:0.f);
                Row(Die.Faces,At+P(0,146),FMath::Min(26.f,float(Width/6-6)),Paper.CopyWithNewOpacity(Alpha));
            }
            B.Description(R.OptionInfo(Option),At+P(0,J==3?167:199),17,Paper.CopyWithNewOpacity(Alpha),Width-6);
            B.FloatingLabel(FString::Printf(TEXT("%d 金币"),Price),At+P(0,248),19,(Price>R.Gold?B.Red:Gold).CopyWithNewOpacity(Alpha));
        }
        if(Fade>.04f){
            int32 J=0;
            for(auto Command:{E::PayRemove,E::RerollShop,E::Skip}){
                const P At(-390.+J++*255,828);
                const int32 Option=R.FindOption(Command);
                if(Option<0) continue;
                const int32 Price=R.OptionPrice(Option);
                FString Label=Command==E::RerollShop?FString(TEXT("换货")):R.Options[Option];
                if(Price) Label+=FString::Printf(TEXT("    %d 金币"),Price);
                Say(Label,At,245,21,A::Choose,Option,Price<=R.Gold);
            }
            Say(TEXT("购买"),{385,828},222,28,A::DeskConfirm,0,F.CanConfirm(),F.CanConfirm());
        }
        return;
    }
    if(Bag){
        const FFloorDie Die=F.Stage(0).Die;
        B.Mark(I::Halo,{310,520},738,Shadow);
        Origin(Die,{310,450});
        Named(Die,{310,499},36,435);
        if(!Die.bCursedLocked) Row(Die.Faces,{310,560},40,Paper);
        B.Description(Die.Info(),{310,637},22,Die.bCursedLocked?B.Red:Paper,440);
        if(!Die.bCursedLocked) State(Die,{310,712});
        for(int32 Cell=0;Cell<F.StageCount()-1;++Cell){
            const int32 Index=F.Page*FFloorPlay::BagPage+Cell;
            const P At=FFloorPlay::BagCell(Cell);
            const bool Over=Hit(At+P(0,15),98,137,A::DeskPick,Index);
            const auto& Small=R.Bag[Index];
            const bool Chosen=Index==F.BagLook;
            if(Chosen) B.Mark(I::Halo,At,133,Gold.CopyWithNewOpacity(.18f));
            B.DieName(Small.Name(),FFloorDie::TierOf(Small.Kind),At+P(0,60),15,98,Chosen || Over?1.f:.75f);
        }
        if(F.PageCount()>1){
            for(int32 D:{-1,1}){
                if(F.Page+D<0 || F.Page+D>=F.PageCount()) continue;
                const P At(D*96,826);
                const bool Over=Hit(At,74,54,A::Page,D);
                B.FloatingMark(I::Back,At,Over?28:24,Over?Gold:Paper,D<0?0:180);
            }
            B.FloatingLabel(FString::Printf(TEXT("%d / %d"),F.Page+1,F.PageCount()),{0,826},19,Paper);
        }
        return;
    }

    const int32 Ready=F.ReadyOption();
    FString Confirm(TEXT("确定"));
    if(Screen==EDesk::Offer){
        const int32 Count=F.VisibleDice(),Base=3*F.Page;
        const int32 Local=Desk.Pick-Base;
        for(int32 J=0;J<Count;++J){
            const double U=FFloorPlay::ColumnX(J,Count);
            const FFloorDie Die=F.LootDie(J);
            const bool Over=Hit({U,412},316,548,A::DeskPick,Base+J) || V.Hover==J;
            const bool Lit=Local==J,Dim=Local>=0 && Local<Count && !Lit && !Over;
            const float Alpha=Dim?.46f:1.f;
            if(Dim) B.Mark(I::Halo,{U,318},400,C(.001f,.004f,.008f,.66f));
            if(Lit) B.Mark(I::Halo,{U,318},470,Gold.CopyWithNewOpacity(.075f));
            B.Mark(I::Halo,{U,560},620,Shadow);
            Origin(Die,{U,436});
            if(R.FindOption(E::Trial)>=0) B.FloatingLabel(R.TrialRival(Base+J),{U,140},21,Paper.CopyWithNewOpacity(Alpha),250);
            const float Shown=G.Time-V.Built[J];
            if(FFloorDie::TierOf(Die.Kind)>1) B.Burst({U,318},NameColor(Die),(Shown-.12f)/.8f,FFloorDie::TierOf(Die.Kind)==3?205:160);
            Named(Die,{U,476},Lit?31:29,292,Alpha,Lit?1.f:Over?.5f:0.f);
            Row(Die.Faces,{U,524},31,Paper.CopyWithNewOpacity(Alpha));
            B.Description(Die.Info(),{U,585},19,Paper.CopyWithNewOpacity(Alpha),296);
        }
        if(R.FindOption(E::Trial)>=0){
            Confirm=TEXT("试掷");
        }
        else if(F.Trophy()) Confirm=TEXT("收下");
        if(F.PageCount()>1){
            for(int32 D:{-1,1}){
                if(F.Page+D<0 || F.Page+D>=F.PageCount()) continue;
                const P At(D*540,412);
                const bool Over=Hit(At,60,90,A::Page,D);
                B.FloatingMark(I::Back,At,Over?31:27,Over?Gold:Paper,D<0?0:180);
            }
        }
    }else if(Screen==EDesk::Pile){
        const int32 Index=F.PickedBag();
        constexpr double U=324;
        const bool Removing=R.FindOption(E::Remove)>=0 || R.PendingRemoval()>=0;
        const bool Copying=R.FindOption(E::Copy)>=0;
        if(Removing) Confirm=TEXT("丢掉");
        else if(Copying) Confirm=TEXT("复制");
        if(R.Bag.IsValidIndex(Index)){
            B.Mark(I::Halo,{U,588},590,Shadow);
            const auto& Die=R.Bag[Index];
            Origin(Die,{U,462});
            Named(Die,{U,502},31,310);
            if(!Die.bCursedLocked) Row(Die.Faces,{U,554},33,Paper);
            B.Description(Die.Info(),{U,618},20,Die.bCursedLocked?B.Red:Paper,296);
            if(Ready<0 && !Die.bCursedLocked)
                B.FloatingLabel(Die.bArtisanModified && !Copying?TEXT("已重刻，不能再改"):
                    Copying?TEXT("已达持有上限"):R.FindOption(E::TradeWith)>=0?TEXT("没有可以互换的面"):TEXT("金币不足"),{U,672},17,B.Red,300);
            else if(!Die.bCursedLocked) State(Die,{U,672});
        }
        if(G.HeapHover>=0 && G.HeapHover!=Index && R.Bag.IsValidIndex(G.HeapHover)){
            const auto& Die=R.Bag[G.HeapHover];
            const P At=B.Local(P(Project(G.Heap[G.HeapHover]->GetComponentLocation())))-P(0,44);
            B.Mark(I::Halo,At,150,Shadow);
            if(Die.bCursedLocked) B.FloatingLabel(Die.Name(),At,20,B.Red,200);
            else B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),At,19,200);
        }
    }else if(Carve){
        Confirm=TEXT("重刻");
        const auto& Die=R.Bag[R.Subject()];
        constexpr double U=236;
        B.Mark(I::Halo,{U,430},850,Shadow);
        Origin(Die,{U,246});
        Named(Die,{U,294},31,440);
        B.Description(Die.Info(),{U,360},20,Paper,440);
        TArray<int32,TInlineAllocator<6>> Legal;
        for(int32 Pip=1;Pip<=6;++Pip)
            if(R.OptionFor(E::Tune,Desk.Face,Pip)>=0) Legal.Add(Pip);
        for(int32 J=0;J<Legal.Num();++J){
            const int32 Pip=Legal[J];
            const P At(U+(J-.5*(Legal.Num()-1))*72.,502);
            const bool Lit=Desk.Want==Pip,Hot=Hit(At,70,76,A::DeskWant,Pip);
            B.Face(Pip,At-P(0,Lit?5:0),Lit?61:Hot?57:51,Lit?Gold:Paper);
        }
        const int32 Trade=R.FindOption(E::Trade);
        if(Trade>=0) Say(TEXT("与另一颗互换骰面"),{U,652},260,20,A::Choose,Trade,true);
    }else if(Screen==EDesk::Swap){
        Confirm=TEXT("交换");
        for(int32 Side=0;Side<2;++Side){
            const auto& Die=R.Bag[Side?R.Partner():R.Subject()];
            const double U=F.Stage(Side).At.X;
            B.Mark(I::Halo,{U,560},645,Shadow);
            Origin(Die,{U,474});
            Named(Die,{U,518},29,340);
            B.Description(Die.Info(),{U,587},19,Paper,366);
            if(Desk.Physical[Side]>=0) B.Face(Die.Faces[Desk.Physical[Side]]-'0',{U,679},48,Ready>=0?Gold:Paper);
        }
        B.FloatingMark(I::Reroll,{0,679},32,Ready>=0?Gold:Faint);
    }else if(Screen==EDesk::Trial){
        if(G.TrialThrow.Mask) return; // Watch the dice.
        const int32 Prize=R.FindOption(E::Take);
        const FHand Hand(R.TrialValues());
        const bool Passed=Hand.Damage()>=30,Left=R.FindOption(E::Retry)>=0;
        Confirm=Prize>=0?FString(TEXT("收下")):FString::Printf(TEXT("重掷  %d"),
            AAfterHoursMode::FTrialThrow::Count-int32(FMath::CountBits(uint64(R.HeldMask()))));
        // The dice lie on the felt, so the score stays on the rail above them.
        // Pips first, then the combination, then the verdict.
        const float Age=G.Time-G.TrialThrow.Scored;
        auto Rise=[&](float From){return FMath::SmoothStep(From,From+.22f,Age);};
        B.FloatingLabel(FString::Printf(TEXT("点数 %d"),Hand.Sum),{-170,84},23,Paper.CopyWithNewOpacity(Rise(.10f)),170);
        B.FloatingLabel(FString::Printf(TEXT("+  %s %d"),Hand.Name(),Hand.Bonus()),{0,84},23,Paper.CopyWithNewOpacity(Rise(.40f)),170);
        B.FloatingLabel(FString::Printf(TEXT("=  %d / 30"),Hand.Damage()),{170,84},26,(Passed?Gold:Paper).CopyWithNewOpacity(Rise(.70f)),170);
        for(int32 J=0;J<AAfterHoursMode::FTrialThrow::Count && J<G.Heap.Num();++J){
            const FFloorDie Die=R.TrialDie(J);
            if(!Die.Kind || G.Heap[J]->bHiddenInGame) continue;
            const P At=B.Local(P(Project(G.Heap[J]->GetComponentLocation())));
            const P Tag=At+P(0,At.Y>700?-52:52);
            B.Mark(I::Halo,Tag,96,Shadow);
            B.FloatingLabel(Die.Name(),Tag,16,NameColor(Die),110);
        }
        const float Told=Rise(.95f);
        if(Passed){
            const FFloorDie Won=R.TrialDie(4);
            B.Mark(I::Halo,{0,680},1000,Shadow.CopyWithNewOpacity(.9f*Told));
            B.FloatingLabel(TEXT("过关"),{0,630},36,Gold.CopyWithNewOpacity(Told),300,.5f,Told);
            if(Prize>=0){
                B.FloatingLabel(TEXT("获得  ")+Won.Name(),{0,682},26,NameColor(Won,Told),400);
                B.Description(Won.Info(),{0,728},18,Paper.CopyWithNewOpacity(Told),620);
            }else B.FloatingLabel(Won.Name()+TEXT("已到持有上限，不能再拿。"),{0,682},20,Paper.CopyWithNewOpacity(Told),600);
        }else if(!Left && G.TrialThrow.bFinal){
            B.Mark(I::Halo,{0,740},420,Shadow.CopyWithNewOpacity(.8f*Told));
            B.FloatingLabel(TEXT("没过关"),{0,740},28,Paper.CopyWithNewOpacity(Told),300);
        }
    }

    // Everything besides the dice, the way out and confirm.
    int32 Exit=INDEX_NONE;
    for(auto Action:{E::Skip,E::FinishTrial,E::Back}) if(Exit<0) Exit=R.FindOption(Action);
    if(Screen!=EDesk::Trial) B.Mark(I::Halo,{0,830},620,Shadow);
    TArray<int32,TInlineAllocator<4>> More;
    if(!F.Trophy()) for(auto Action:{E::Open,E::Upgrade,E::Discover})
        if(const int32 Index=R.FindOption(Action);Index>=0) More.Add(Index);
    for(int32 J=0;J<More.Num();++J){
        const int32 Index=More[J],Price=R.OptionPrice(Index);
        const float Width=FMath::Min(330.f,1010.f/More.Num());
        const P At(Screen==EDesk::Pile?324.:(J-.5*(More.Num()-1))*Width,Screen==EDesk::Pile?738:716);
        FString Text=R.Options[Index];
        if(Price) Text+=FString::Printf(TEXT("    %d 金币"),Price);
        const bool Over=Say(Text,At,Width-10,19,A::Choose,Index,Price<=R.Gold);
        const FString Info=R.OptionInfo(Index);
        if(Over){
            if(!Info.IsEmpty()) B.FloatingLabel(Info,{0,766},18,Mist,900);
        }
    }
    const bool Can=F.CanConfirm();
    const bool Alone=Exit<0 || (Screen==EDesk::Trial && R.FindOption(E::Retry)<0 && R.FindOption(E::Take)<0);
    const bool Undo=Screen==EDesk::Pile && Desk.Pick>=0;
    if(Screen==EDesk::Pile && R.InShopRoom() && Confirm==TEXT("丢掉"))
        Confirm+=FString::Printf(TEXT("    %d 金币"),R.RemovalPrice());
    if(Exit>=0){
        const FString Leave=Screen==EDesk::Trial && R.FindOption(E::Take)>=0?FString(TEXT("不要")):
            Carve?FString(TEXT("换一颗")):
            R.FindOption(E::Back)==Exit && R.PendingRemoval()<0?FString(TEXT("返回")):R.Options[Exit];
        // With a die in hand this button only puts it back. The next press leaves.
        if(Undo) Say(TEXT("取消"),{-126,832},214,25,A::DeskPick,INDEX_NONE,true);
        else Say(Leave,{Alone?0.:-126.,832},214,25,A::Choose,Exit,true);
    }
    if(Exit<0 || !Alone) Say(Confirm,{Exit<0?0.:126.,832},224,27,A::DeskConfirm,0,Can,Can);
}
