#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "FloorHeroes.h"
#include "FloorGear.h"

void AAfterHoursHUD::DrawReference(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using Rules=FFloorHeroes;
    using V=FVector2D;
    using C=FLinearColor;
    using I=ECombatIcon;
    FCombatPaint B(Canvas);
    auto& F=G.Floor;
    const float HalfScreen=B.L.X/B.L.S;
    const float Width=FMath::Clamp(float(ReferenceSize(HalfScreen).X),158.f,198.f);
    const float Scale=Width/198.f;
    const float Step=Width<187.f?33.f:36.f;
    const float Top=87.f;
    const float Left=HalfScreen-Width-FMath::Clamp(HalfScreen*.032f,16.f,44.f);
    const auto Scatter=F.Hand.ComboReward(F.Route.Bag,F.Hero,0,F.Route.Gear);
    const int32 First=FFloorGear::FirstCombo(Scatter);
    // List what this many dice can actually make, weakest first.
    const int32 InHand=F.Route.bCombat && !F.Hand.Slots.IsEmpty()?F.Hand.Slots.Num():FMath::Min(F.Route.HandSize(),F.Route.Bag.Num());
    TArray<int32,TInlineAllocator<Rules::ComboCount>> Rows;
    for(int32 Row:Rules::Ranking) if(Row>=First && Rules::Needs(Row)<=InHand) Rows.Add(Row);
    const float Height=Rows.Num()*Step;
    const V Center(Left+Width*.5f,Top+Height*.5f);
    const bool Ready=F.Route.bCombat && !G.bRivalRack && !G.bRolling && !G.bHold;
    const int32 Current=Ready?F.Result.ComboRow:INDEX_NONE;
    const bool PlayingCue=F.Cue()!=nullptr;
    if(F.Route.bCombat && !F.bSelecting && F.View.Slot<0 && !PlayingCue)
        F.Hits.Add({B.Pt(Center),V(Width,Height)*(.5*B.L.S),EFloorAction::Reference,0});

    // Feather only the corner of the table behind the lettering. The rest of
    // the combat field, including the dice, stays at the scene's exposure.
    for(int32 K:{-1,1})
        B.Mark(I::Halo,Center+V(9,K*Height*.26f),Width*1.95f,C(.001f,.004f,.006f,.64f));

    int32 ExampleRow=INDEX_NONE;
    for(int32 Line=0;Line<Rows.Num();++Line){
        const int32 J=Rows[Line];
        const auto Reward=J==0?Scatter:F.Hand.ComboReward(F.Route.Bag,F.Hero,J,F.Route.Gear);
        const float Y=Top+Step*(Line+.5f);
        const V Point=B.Pt({Center.X,Y});
        const bool Hover=!PlayingCue && !F.Lesson.Active() && B.L.Contains(G.Pointer,Point.X,Point.Y,Width,Step);
        if(Hover) ExampleRow=Line;
        const bool Lit=J==Current || (!J && Current>=0 && F.Result.bScatter);
        const float Pulse=Lit?(.84f+.16f*FMath::Sin(G.Time*3.5f)):0.f;
        const float Glow=Lit?1.6f*Pulse:Hover?.45f:0.f;
        const float X=Left+(Hover?1:7)*Scale;
        const float Size=(Lit?22.f:Hover?21.f:19.f)*Scale;
        const C Cream(1.f,.95f,.77f);
        const C Tint=Lit?Cream:Hover?B.Paper:C(.82f,.84f,.75f,.9f);
        B.FloatingLabel(Reward.Name,{X,Y},Size,Tint,48*Scale,0,Glow);

        // Put the reward right next to its name. Only mixed combos need
        // two symbols and zero never occupies a separate column.
        float Cursor=X+68*Scale;
        auto Value=[&](int32 Amount,I Icon,C Color){
            if(!Amount) return;
            B.FloatingMark(Icon,{Cursor,Y},(Lit?24:22)*Scale,Color);
            const C Number=Lit?Cream:Color;
            B.FloatingLabel(FString::Printf(TEXT("+%d"),Amount),{Cursor+14*Scale,Y},
                            Size,Number,38*Scale,0,Glow);
            Cursor+=67*Scale;
        };
        Value(Reward.Attack,I::Sword,Lit||Hover?B.Gold:C(.90f,.64f,.35f));
        Value(Reward.Block,I::Shield,Lit||Hover?B.Ice:C(.36f,.62f,.90f));
    }
    if(G.bExamples && ExampleRow!=INDEX_NONE){
        const auto Example=Rules::Example(Rows[ExampleRow]);
        const float Y=Top+Step*(ExampleRow+.5f);
        for(int32 J=0;J<Example.Num();++J){
            const V At(Left-201+J*34,Y);
            B.Mark(I::Halo,At,78,B.Ink);
            B.Face(Example[J],At,32,B.Paper);
        }
    }
}
