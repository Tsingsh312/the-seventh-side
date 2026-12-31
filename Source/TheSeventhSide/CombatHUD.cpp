#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "CombatGauge.h"
#include "Misc/App.h"
#include "FloorHeroes.h"
#include "FloorGear.h"
#include "DiceGeometry.h"
#include "ProceduralMeshComponent.h"

namespace DiceTable::GearArt
{
    bool FindCueIcon(const FCombatPaint& B,const FFloorRoute& R,int32 Id,FVector2D& Out);
}

namespace DiceTable
{
    // Keep the full path and terminal arrow visible throughout the cue.
    // Only the tapered highlight moves, following FCombatPaint::Trail.
    static void ProcTrail(const FCombatPaint& B,FVector2D From,FVector2D To,float Phase,bool Animate,
                          TArray<FBox2D>& Occupied)
    {
        using V=FVector2D;
        const V Delta=To-From;
        const double Length=Delta.Size();
        const V Dir=Delta.GetSafeNormal();
        const double Inset=FMath::Min(22.,Length*.26);
        V Bend=V(Dir.Y,-Dir.X)*FMath::Min(38.,Length*.23);
        if(Length<1.){
            // A die may change its own face.
            From+=V(-19,-16);
            To+=V(19,-16);
            Bend=V(0,-32);
        }else{
            From+=Dir*Inset;
            To-=Dir*Inset;
        }
        auto At=[&](double T){return From+(To-From)*T+Bend*(4*T*(1-T));};
        const float Head=Phase*Phase*(2.f-Phase);
        FBox2D Span(From,From);
        for(int K=1;K<=20;++K){
            const float T=K/20.f;
            const V A=At(T-.05f),Z=At(T);
            Span+=Z;
            if(K%4==0){
                Occupied.Add(Span.ExpandBy(6.));
                Span=FBox2D(Z,Z);
            }
            B.Line(A,Z,B.Gold,1.4f);
            const float Power=1.f-4.f*(Head-T);
            if(Animate && Power>0 && Power<=1) B.Line(A,Z,B.Paper,1.5f+3.f*Power);
        }
        const V End=(To-At(.94)).GetSafeNormal();
        const V Wing(-End.Y,End.X);
        for(int Side:{-1,1}) B.Line(To-End*10.+Wing*(5.*Side),To,B.Gold,2.8f);
    }
}

void AAfterHoursHUD::DrawCombat(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using E=ECombatIcon;
    using A=EFloorAction;
    using V=FVector2D;
    using C=FLinearColor;
    using Clock=FCombatTiming;
    auto& F=G.Floor;
    const auto& R=F.Route;
    const auto& D=G.Duel;
    const auto& P=F.Result;
    const auto& Strike=F.Strike;
    FCombatPaint B(Canvas);
    const auto Ink=B.Ink,Paper=B.Paper,Gold=B.Gold,Ice=B.Ice,Red=B.Red,Mist=B.Mist;
    const bool Busy=G.bHold || G.bRolling || G.bDrawing;
    const int32 Total=G.TableCount();
    const bool Player=D.Step==EStep::Player && !G.bCollectNpc;
    const bool Ready=Player && !Busy && G.Sum && !P.Values.IsEmpty();
    const bool Cast=D.Step==EStep::Reveal, Score=D.Step==EStep::Score;
    const auto* Cue=(Cast || (G.bDrawing && !G.bRolling) || (G.bHold && F.bPrimed))?F.Cue():nullptr;
    const bool ShowHand=(Ready||Cast||Score) && !P.Values.IsEmpty();
    const bool Threat=!D.NpcHand.IsEmpty();
    const float Left=G.NextStep-G.Time;
    const float IntentAge=G.bCollectNpc?Clock::Intent-Left:10.f;
    const float StrikeAge=Cast?Clock::Strike-Left:10.f;
    const float Duration=R.HP && R.EnemyHP?Clock::Impact:Clock::Finish;
    const float ImpactAge=Score?F.ScoreSpan()-Left:0.f;
    constexpr float CounterStart=.18f,CounterHit=.54f,RaiseShield=.84f;
    // Both life bars start on the same line. The hand and its totals follow.
    const V FoeBar(-541,46), SelfBar(-541,874), Foe(-391,46), Self(-391,874);
    const V FoeCrest=FLifeGauge::Crest(FoeBar), Defense=FLifeGauge::Crest(SelfBar), Incoming(120,36);
    // The ends of the felt already have a dark falloff. Extend that shade
    // over the brighter strips of wood without introducing a hard UI edge.
    const C Shade(.001f,.003f,.005f,.78f);
    for(int K=-5;K<=5;++K){
        B.Mark(E::Halo,{K*111.,15},310,Shade);
        B.Mark(E::Halo,{K*111.,886},315,Shade);
    }
    auto Over=[&](V Center,float Width,float Height,A Action,int32 Arg=0){
        if(Cue) return false;
        FFloorHit Hit{B.Pt(Center),V(Width,Height)*(.5*B.L.S),Action,Arg};
        F.Hits.Add(Hit);
        return !F.Lesson.Active() && Hit.Contains(G.Pointer);
    };
    auto Button=[&](V Pos,float Width,A Action,int32 Arg,E Mark,const FString& Text,bool Hot=false,float Height=50.f){
        const bool Hover=Over(Pos,Width,Height,Action,Arg);
        const C Tint=Hover?(Hot?C(1,.97f,.81f):Gold):Hot?Gold:Paper;
        // Move the artwork, never the hit target or tutorial spotlight.
        const V At=Pos-V(0,Hover?2:0);
        const float Size=(Hot?22.f:19.f)+(Hover?2.f:0.f);
        const float IconSize=Height*(Hover?.63f:.56f);
        const float Max=Width-IconSize-18.f;
        const float Span=FMath::Min(Max,B.Pen.Width(Text,Size*B.L.S)/B.L.S);
        if(Mark!=E::Count) B.FloatingMark(Mark,At-V(Text.IsEmpty()?0:(Span+9.f)*.5f,0),IconSize,Tint);
        if(!Text.IsEmpty()) B.FloatingLabel(Text,At+V(Mark==E::Count?0:(IconSize+9.f)*.5f,0),Size,Tint,Max,.5f,Hover?.9f:Hot?.28f:0.f);
        return Hover;
    };
    // The bars only ever show what has already happened. Nothing announces a
    // coming loss: the drain itself is the message.
    if(GaugeFight!=R.Fights){
        GaugeFight=R.Fights;
        for(auto& State:Gauges) State=FGaugeState{};
    }
    const float Dt=FApp::GetDeltaTime();
    const bool Struck=Score && Strike.bAnswered && ImpactAge>=CounterHit;
    const bool Raised=Score && Strike.bAnswered && ImpactAge>=RaiseShield;
    const int32 FoeShield=Raised?Strike.ShieldGrant:Score?Strike.ShieldLeft:F.EnemyShield;
    // Our own shield counts from the moment the dice lie still.
    const int32 Cover=ShowHand?P.Block:F.Hand.Carry+F.DebtShield;
    FLifeGauge::Draw(B,FoeBar,R.EnemyName(),R.EnemyHP,R.MaxEnemyHP,FoeShield,Gauges[0],Dt);
    FLifeGauge::Draw(B,SelfBar,FFloorHeroes::Name(F.Hero),
        Score && Strike.bAnswered && !Struck?FMath::Min(90,R.HP+Strike.HpLoss):R.HP,90,
        Struck?FMath::Max(0,Cover-Strike.Blocked):Cover,Gauges[1],Dt);

    // The enemy hand is a snapshot. It remains legible after the five bodies leave.
    auto SlotAt=[](int32 Index,float Y,int32 Count){
        return V(-150+Index*FMath::Min(34.,214./FMath::Max(1,Count-1)),Y);
    };
    const C Threatening(1,.44f,.25f);
    // Dice whose pips the opponent's rule has struck out go grey in the row.
    const auto Law=F.Law();
    const int32 Muted=ShowHand && F.Gate<0 && (Law==ERivalLaw::Erase || Law==ERivalLaw::Shade)?P.LawMask:0;
    const FIntPoint Answer=F.Foe();
    auto Ribbon=[&](bool Enemy,const TArray<int32>& Values){
        const float Y=Enemy?36:864;
        const bool Complete=Enemy?Threat:ShowHand;
        const bool Flare=Enemy && IntentAge>.46f && IntentAge<1.08f;
        const int32 Count=Enemy?FMath::Max(Values.Num(),R.EnemyDice()):FMath::Max(1,Total);
        const float Room=float(SlotAt(1,Y,Count).X-SlotAt(0,Y,Count).X), Pip=FMath::Min(32.f,Room-1.5f);
        for(int32 I=0;I<Count;I++){
            const V Tile=SlotAt(I,Y,Count);
            const int32 N=Values.IsValidIndex(I)?Values[I]:0;
            const bool Locked=!Complete && G.Keeps.Contains(I);
            const bool Disabled=!Enemy && ((P.DisabledMask|Muted)&(1<<I));
            const bool Dimmed=!Enemy && Cue && Cue->Slot!=I && !(Cue->Targets&(1<<I));
            const bool InSet=!Enemy && Complete && !Disabled && P.ComboRow>0 && !(P.IsolatedMask&(1<<I));
            const bool Guard=Enemy?R.EnemyGuard(I):ShowHand && F.Gate<0 && F.Hand.Guard(R.Bag,I);
            const float Age=IntentAge-.05f*I;
            const float Pulse=Enemy?FMath::Max(0.f,1-FMath::Abs(Age-.51f)*7.f):0;
            if((Complete||Locked||(Enemy && D.Step==EStep::Decide)) && N>0){
                const C Tint=Disabled||Dimmed?Mist.CopyWithNewOpacity(.36f):Guard?Ice:Enemy?Threatening:Gold;
                B.Mark(E::Halo,Tile,64,Shade);
                if(!Enemy && InSet && !Cue) B.Mark(E::Halo,Tile,48,(Guard?Ice:Gold).CopyWithNewOpacity(.35f));
                if(Enemy || !F.Hand.Slots.IsValidIndex(I) || !R.Bag[F.Hand.Slots[I]].bCursedLocked) B.Face(N,Tile,Pip+Pulse*6,Tint);
                if(!Disabled && !Dimmed && (Locked||(!Enemy && Ready && G.Keeps.Contains(I))))
                    B.Bar(Tile+V(0,Pip*.5f+4.5f),Pip*.66f,3,Guard?Ice:Gold,1.5f);
            }else B.Mark(E::Plate,Tile,Pip-3,B.Mist.CopyWithNewOpacity(.32f));
        }
        const double Tail=SlotAt(Count-1,Y,Count).X;
        if(!Complete){
            B.FloatingMark(E::Reroll,{Tail+44,Y},25,Mist,Busy?G.Time*135.f:0.f);
            return;
        }
        if(Enemy){
            // Two sums, nothing else to read: what strikes and what goes up.
            const float Size=Flare?35.f:30.f;
            B.FloatingMark(E::Sword,Incoming,Size,Threatening);
            const C Blow=Answer.X<F.Incoming?Ice:Answer.X>F.Incoming?Red:Threatening;
            B.FloatingLabel(FString::FromInt(Answer.X),Incoming+V(33,0),Flare?30:26,Blow,46);
            if(F.RivalGuard || Answer.Y){
                B.FloatingMark(E::Shield,Incoming+V(82,0),Size-2,Ice);
                B.FloatingLabel(FString::FromInt(Answer.Y),Incoming+V(114,0),Flare?30:26,Ice,46);
            }
            return;
        }
        if(P.ComboRow!=INDEX_NONE) B.FloatingLabel(FFloorHeroes::Label(P.bScatter && FFloorHeroes::Attack(F.Hero,0)?0:P.ComboRow),{Tail+50,Y},21,P.ComboRow?Gold:Paper,58);
        if(Score) return;
        B.FloatingMark(E::Sword,{160,Y},31,Gold);
        B.FloatingLabel(FString::FromInt(P.Attack),{194,Y},27,Gold,48);
    };
    Ribbon(true,Threat?D.NpcHand:G.Values);
    // Automatic edits land one after another, and the row follows them.
    if(ShowHand) Ribbon(false,Cue && !Cue->After.IsEmpty()?Cue->After:P.Values);
    else if(Player && Busy && D.Rolls>0) Ribbon(false,G.Values);
    else if(Player && !Busy) Button({-9,864},156,A::Toss,0,E::Die,TEXT("投掷"),true);
    B.FloatingLabel(FString::Printf(TEXT("第 %d 轮"),D.Round),{324,36},18,Mist);
    B.Coins({396,36},20,Gold);
    B.FloatingLabel(FString::FromInt(R.Gold),{416,36},20,Gold,52,0);
    Button({486,36},76,A::Bag,0,E::Die,FString::FromInt(R.Bag.Num()-int32(Score && F.CopyInAir(Left))));
    const bool Help=Over({541,36},50,50,A::Help);
    B.FloatingLabel(TEXT("?"),{541,Help?34.:36.},Help?27:24,Help?Gold:Paper,46,.5f,Help?1.f:0.f);

    if(Ready){
        if(D.CanThrow() && F.CanReroll() && G.Keeps.Num()<Total)
            Button({311,864},160,A::Toss,0,E::Reroll,FString::Printf(TEXT("重掷  %d"),Total-G.Keeps.Num()));
        Button({484,864},154,A::Cast,0,E::Sword,TEXT("出手"),true);
    }
    if(G.bHold && !G.bRelease){
        B.Box({-8,810},252,3,B.Rim);
        B.Box({-134+126*G.Power,810},252*G.Power,4,Gold);
        B.Box({-8+126*G.Aim,810},4,15,Paper);
    }
    // Physical tags stay outside the printed faces, even for two touching dice.
    V Centers[FFloorHand::Table];
    TArray<FBox2D> Occupied;
    for(int I=0;I<Total;I++){
        const V Pos=B.Local(V(Project(G.Dice[I]->GetComponentLocation())));
        Centers[I]=Pos;
        // Reserve the projected corners as well as the die's center. A die
        // resting diagonally can otherwise lose the bottom of its white rim.
        const auto& Pose=G.Dice[I]->GetComponentTransform();
        FBox2D Bounds(Pos,Pos);
        for(int X:{-1,1}) for(int Y:{-1,1}) for(int Z:{-1,1})
            Bounds+=B.Local(V(Project(Pose.TransformPosition(FVector(X,Y,Z)*Half))));
        Occupied.Add(Bounds.ExpandBy(4.));
    }
    // Dice that have just rolled over to another of their faces. The die shows
    // its own new number, so the flash carries no text.
    auto TurnMarks=[&]{
        using FTurn=AAfterHoursMode::FTurnOver;
        for(int I=0;I<Total;++I){
            const auto& T=G.Turns[I];
            if(T.bOn && !G.Dice[I]->bHiddenInGame) B.Burst(Centers[I],Ice,(T.Age-T.Delay-FTurn::Span)/.45f,66);
        }
    };
    const bool Choosing=D.Step==EStep::Decide;
    const bool Acting=G.bCollectNpc || Cast;
    if(Cue){
        const float CueAge=G.Time-F.CueStart-F.CueTime(F.CueIndex);
        const float Phase=FMath::Clamp(CueAge/Cue->Span(),0.f,1.f);
        const bool Gear=Cue->Gear>=0;
        const bool Die=!Gear && Cue->Slot>=0 && Cue->Slot<Total && F.Hand.Slots.IsValidIndex(Cue->Slot);
        // A relay or pigeon acts from inside the bag, so it enters from there.
        const bool Relay=!Gear && !Die && !Cue->After.IsEmpty();
        const V BagIcon(472,36);
        V Source;
        if(Die) Source=Centers[Cue->Slot];
        else if(Relay) Source=BagIcon;
        else if(Cue->Kind==FProcCue::Law){
            // The opponent's rule is never spelled out. Whichever number it
            // moved flares, and lines run to the dice it touched.
            const V Blade=Incoming+V(16,0), Ward=Incoming+V(98,0), Own(178,864);
            const bool Mine=P.Dock || P.Shed;
            Source=Mine || P.Threat || !P.Ward?Blade:Ward;
            const float Beat=FMath::Sin(PI*Phase);
            const auto Flare=[&](V At,C Tint){
                B.Mark(E::Halo,At,150,Tint.CopyWithNewOpacity(.55f*Beat));
                B.Burst(At,Tint,Phase*1.4f,62);
            };
            if(P.Threat) Flare(Blade,P.Threat>0?Red:Ice);
            if(P.Ward) Flare(Ward,Ice);
            if(P.Dock) Flare(Own,P.Dock>0?Red:Gold);
            if(P.Shed) Flare(Defense,P.Shed>0?Red:Ice);
        }
        else if(!Gear || !GearArt::FindCueIcon(B,R,Cue->Gear,Source)) return;
        for(int I=0;I<Total;++I){
            if(G.Dice[I]->bHiddenInGame) continue;
            const bool Origin=Die && Cue->Slot==I;
            const bool Target=(Cue->Targets&(1<<I))!=0;
            const V Size=Occupied[I].GetSize();
            const float Span=float(FMath::Max(Size.X,Size.Y));
            if(Origin || Target){
                B.Mark(E::Halo,Centers[I],Span*1.8f,(Origin?Gold:Ice).CopyWithNewOpacity(Origin?.26f:.14f));
            }else{
                B.Mark(E::Halo,Centers[I],Span*2.f,Ink.CopyWithNewOpacity(.87f));
            }
        }
        if(Relay) B.Mark(E::Halo,Source,86,Gold.CopyWithNewOpacity(.3f));
        for(int I=0;I<Total;++I) if(Cue->Targets&(1<<I))
            ProcTrail(B,Source,Centers[I],Phase,G.bTrails,Occupied);

        if(Cue->Kind==FProcCue::Law){TurnMarks();return;}
        // A die that recuts itself needs no caption: every new face is held up.
        if(Die && Cue->Shifts.Num()){
            const float Cut=AAfterHoursMode::FFaceShow::CutTime(Cue->Step());
            for(int I=0;I<Cue->Shifts.Num();++I)
                B.Burst(Source,Ice,(CueAge-I*Cue->Step()-Cut)/.34f,float(Occupied[Cue->Slot].GetExtent().GetMax())+48.f);
            return;
        }
        FString Text=Cue->Line;
        if(Text.IsEmpty()){
            if(Gear) Text=FFloorGear::Name(Cue->Gear);
            else if(Cue->Kind>=0 && Cue->Kind<FFloorDie::Count) Text=FFloorDie(Cue->Kind).Name();
        }
        const double HalfText=FMath::Min(137.,B.Pen.Width(Text,20*B.L.S)*.5/B.L.S+8.);
        const V Extent(HalfText,17);
        // The caption sits by the acting die, or by the first die a relay touches.
        int32 Captioned=Die?Cue->Slot:INDEX_NONE;
        if(Relay) for(int32 I=0;I<Total && Captioned<0;++I) if(Cue->Targets&(1<<I)) Captioned=I;
        const V Anchor=Captioned>=0?Centers[Captioned]:Source;
        const double X=Gear?Source.X+82+HalfText:FMath::Clamp(Anchor.X,-506.+HalfText,560.-HalfText);
        const double Gap=Captioned>=0?Occupied[Captioned].GetExtent().Y+25.:35.;
        V Label(0,811);
        for(double Offset:{Gap,-Gap,Gap+39.,-Gap-39.}){
            const V At(X,Anchor.Y+Offset);
            if(At.Y<110 || At.Y>772 || (At.Y<394 && At.X+HalfText>410)) continue;
            const FBox2D Area(At-Extent,At+Extent);
            if(Occupied.ContainsByPredicate([&](const FBox2D& Box){return Area.Intersect(Box);})) continue;
            Label=At;
            break;
        }
        B.Mark(E::Halo,Label,104,Shade);
        B.FloatingLabel(Text,Label,20,Paper,2*HalfText,.5f,.6f);
        TurnMarks();
        return;
    }
    TurnMarks();
    for(int I=0;I<Total;I++){
        const bool Kept=G.Keeps.Contains(I);
        const bool Assigned=Player && !Busy;
        const bool Disabled=ShowHand && (P.DisabledMask&(1<<I));
        const bool Guard=(Assigned||ShowHand) && F.Gate<0 && F.Hand.Guard(R.Bag,I);
        if((Busy && !Kept) || G.Dice[I]->bHiddenInGame) continue;
        const auto Pos=Centers[I];
        const bool Parry=G.bCollectNpc?R.EnemyGuard(I):Guard;
        const auto Color=Disabled?Mist:Parry?Ice:G.bCollectNpc?Threatening:Gold;
        if(Disabled) B.Mark(E::Halo,Pos,float(Occupied[I].GetSize().Size()),Shade);
        if(Score) continue;
        const bool Launch=Cast && !Disabled && (F.Gate<0 || I==F.Gate);
        if(Launch || (G.bCollectNpc && IntentAge<1.03f)){
            const float Age=Cast?StrikeAge:IntentAge;
            const float Flight=(Age-.045f*I-.065f)/.455f;
            const V Target=Cast?(Guard?Defense:Foe):SlotAt(I,36,Total);
            B.Burst(Pos,Color,(Age-.045f*I)/.39f,52);
            if(G.bTrails) B.Trail(Pos,Target,Flight,(I-.5f*(Total-1))*31,Parry?E::Shield:E::Sword,Color);
            B.Burst(Target,Color,(Flight-.96f)*1.55f,32);
        }
        if(Acting || (!Assigned && !(Choosing && !Kept))) continue;
        const bool Named=Assigned && R.Bag[F.Hand.Slots[I]].Kind>0;
        const FString Name=Named?R.Bag[F.Hand.Slots[I]].Name():FString();
        const bool Snared=Assigned && F.Cable==I;
        const int32 Marks=1+int32(Snared);
        const double Tag=Named?FMath::Min(86.,B.Pen.Width(Name,15*B.L.S)/B.L.S+13.):0.;
        const double Width=Tag+23*Marks+14;
        const V Extent(Width*.5,15);
        const V Below(0,Occupied[I].Max.Y-Pos.Y+17);
        const V Above(0,Occupied[I].Min.Y-Pos.Y-17);
        const V Right(Occupied[I].Max.X-Pos.X+2+Extent.X,0);
        const V LeftSide(Occupied[I].Min.X-Pos.X-2-Extent.X,0);
        V Badge=Pos+(Pos.Y+Below.Y>778?Above:Below);
        for(auto Offset:{Below,Above,Right,LeftSide,Below+V(0,33),Above-V(0,33)}){
            const V Candidate=Pos+Offset;
            const FBox2D Area(Candidate-Extent,Candidate+Extent);
            if(Candidate.Y<86 || Candidate.Y>778 || FMath::Abs(Candidate.X)+Extent.X>595 ||
                Occupied.ContainsByPredicate([&](const FBox2D& Box){return Area.Intersect(Box);})) continue;
            Badge=Candidate;Occupied.Add(Area);break;
        }
        BadgeCenters[I]=Badge;
        B.Mark(E::Halo,Badge,62,Ink.CopyWithNewOpacity(.74f));
        V Point=Badge-V(Width*.5-18.5,0);
        if(Snared){B.FloatingMark(E::Hold,Point,23,Red);Point.X+=23;}
        if(Assigned){B.FloatingMark(Disabled?E::Close:Guard?E::Shield:E::Sword,Point,22,Color);Point.X+=23;}
        if(Choosing&&!Kept){B.FloatingMark(E::Reroll,Point,21,Mist);Point.X+=23;}
        if(Named) B.FloatingLabel(Name,Point+V(Tag*.5-9,0),16,B.Tier(FFloorDie::TierOf(R.Bag[F.Hand.Slots[I]].Kind)),Tag);
    }
    if(Player && G.GlowHover>=0 && F.DiePress.Slot<0){
        const auto& Die=R.Bag[F.Hand.Slots[G.GlowHover]];
        const auto Center=Centers[G.GlowHover];
        const double U=FMath::Clamp(Center.X,-373.,373.);
        const V Tip(U,Center.Y<480?Center.Y+118:Center.Y-118);
        if(Die.Kind || Die.Faces!=TEXT("123456")){
            const int32 Tier=FFloorDie::TierOf(Die.Kind);
            B.Bar(Tip,420,82,Ink);
            const int32 Only=FFloorDie::OwnerOf(Die.Kind);
            if(Die.bCursedLocked) B.Label(Die.Name(),Tip-V(0,25),17,Red,400);
            else B.Label(Die.Name(),Tip-V(0,25),19,B.Tier(Tier),300);
            if(Only>=0) B.Label(FFloorHeroes::Name(Only),Tip+V(196,-26),14,Mist,96,1.f);
            B.Description(Die.Kind==14 && F.Hand.bTimeUsed?TEXT("本局已用"):Die.Info(),Tip+V(0,11),17,Paper,400);
        }
    }
    if(Score){
        auto Impact=[&](V Anchor,int Amount,int Side,C Tint,E ImpactIcon,float Delay){
            if(!Amount || ImpactAge<Delay) return;
            const float T=FMath::Clamp((ImpactAge-Delay)/(Duration-Delay),0.f,1.f);
            const float Fade=1-FMath::SmoothStep(.64f,1.f,T);
            const V O=Anchor+V(0,Side*(83+FMath::SmoothStep(0.f,.8f,T)*32));
            B.Burst(Anchor,Tint,(ImpactAge-Delay)/.32f,72);
            B.Mark(E::Halo,O,147,Ink.CopyWithNewOpacity(.96f*Fade));
            B.Mark(ImpactIcon,O-V(34,0),36,Tint.CopyWithNewOpacity(Fade));
            const auto Num=ImpactIcon==E::Shield?FString::FromInt(Amount):FString::Printf(TEXT("−%d"),Amount);
            B.Label(Num,O+V(16,0),33,Tint.CopyWithNewOpacity(Fade));
        };
        Impact(Foe,Strike.Hit,1,Gold,E::Sword,0.f);
        if(!Strike.Hit && Strike.Absorbed) B.Burst(Foe,Ice,ImpactAge/.32f,62);
        if(Strike.bAnswered){
            const float Flight=(ImpactAge-CounterStart)/(CounterHit-CounterStart);
            if(G.bTrails) B.Trail(Incoming,Strike.Blocked?Defense:Self,Flight,80,E::Sword,Red);
            Impact(Defense,Strike.Blocked,-1,Ice,E::Shield,CounterHit);
            Impact(Self,Strike.HpLoss,-1,Red,E::Heart,CounterHit);
            if(Strike.ShieldGrant) B.Burst(FoeCrest,Ice,(ImpactAge-RaiseShield)/.42f,58);
        }
        if(const float Copy=F.Copying(Left);Copy>=0 && F.CopySlot<Total){
            B.Burst(Centers[F.CopySlot],Gold,Copy/.42f,float(Occupied[F.CopySlot].GetExtent().GetMax())+30.f);
            B.Burst({474,36},Gold,(Copy-Clock::CopyLand)/.22f,58);
        }
        // A growing die is held up on its own while the raised face is recut.
        float Age=0;
        const int32 Grow=F.Growing(Left,Age);
        if(Grow!=INDEX_NONE && F.Grown[Grow].Slot<Total){
            const auto& Rise=F.Grown[Grow];
            const float Cut=AAfterHoursMode::FFaceShow::CutTime(Clock::Growth);
            const C Blue(.30f,.80f,1.f);
            const float Open=FMath::SmoothStep(.04f,.20f,Age);
            const float Fade=1-FMath::SmoothStep(Clock::Growth-.18f,Clock::Growth,Age);
            const V Die=Centers[Rise.Slot];
            const double Reach=Occupied[Rise.Slot].GetExtent().GetMax();
            for(int I=0;I<Total;++I) if(I!=Rise.Slot && !G.Dice[I]->bHiddenInGame)
                B.Mark(E::Halo,Centers[I],float(Occupied[I].GetSize().GetMax())*2.f,Ink.CopyWithNewOpacity(.80f*Open*Fade));
            B.Mark(E::Halo,Die,float(Reach)*4.2f,Blue.CopyWithNewOpacity(.09f*Open*Fade));
            B.Burst(Die,Blue,(Age-Cut)/.42f,float(Reach)+58.f);
        }
    }
}
