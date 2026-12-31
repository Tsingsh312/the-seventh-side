#include "AfterHoursMode.h"
#include "DiceGeometry.h"
#include "CombatPaint.h"
#include "FloorHeroes.h"

void AAfterHoursHUD::DrawDisplay(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using A=EFloorAction;
    using I=ECombatIcon;
    using C=FLinearColor;
    using P=FVector2D;
    auto& F=G.Floor;
    const auto& R=F.Route;
    const auto& V=F.View;
    FCombatPaint B(Canvas);
    const auto Paper=B.Paper, Gold=B.Gold, Jade=B.Ice;
    const C Shadow(.001f,.005f,.012f,.68f);
    auto Hit=[&](P At,float W,float H,A Act,int32 Arg=0){
        const FFloorHit Item{B.Pt(At),P(W,H)*(.5*B.L.S),Act,Arg};
        F.Hits.Add(Item);
        return V.Drag<0 && Item.Contains(G.Pointer);
    };
    auto Key=[&](I Mark,const FString& Name,P At,float Width,A Action,C Color,bool On=false){
        const bool Over=Hit(At,Width,50,Action);
        const auto Pos=At-P(0,Over?3:0);
        B.FloatingMark(Mark,Pos-P(Width*.28,0),Over?26:23,Over?Paper:Color);
        B.FloatingLabel(Name,Pos+P(15,0),20,Over||On?Gold:Paper,Width-55,.5f,Over?1.f:0.f);
    };
    auto FacesRow=[&](const FFloorDie& Die,P At,float Size,int32 Top=INDEX_NONE){
        for(int32 J=0;J<6;J++){
            const P Point=At+P((J-2.5f)*(Size+5),0);
            B.Face(Die.Faces[J]-'0',Point,Size,J==Top?Gold:Paper);
        }
    };
    if(V.Slot<0) return;
    {
        const auto& Die=R.Bag[F.Hand.Slots[V.Slot]];
        const bool Defense=F.Hand.Guard(R.Bag,V.Slot);
        const C Accent=Defense?Jade:Gold;
        const bool Rolled=G.Sum>0,CanKeep=G.Duel.Rolls==1 && Rolled && F.Cable!=V.Slot;
        const bool Held=G.Keeps.Contains(V.Slot);
        // Identify the actual face even when the die has duplicate prints.
        double Confidence=0.;
        const int32 Top=Rolled?Up(G.Dice[V.Slot]->GetComponentQuat(),Confidence)-1:INDEX_NONE;
        constexpr float U=258;
        B.Mark(I::Halo,{U,433},832,Shadow);
        B.FloatingMark(Defense?I::Shield:I::Sword,{U,241},37,Accent);
        const int32 Only=FFloorDie::OwnerOf(Die.Kind);
        if(Only>=0) B.FloatingLabel(FFloorHeroes::Name(Only),{U,279},17,B.Mist,300);
        if(Die.bCursedLocked) B.FloatingLabel(Die.Name(),{U,317},33,B.Red,370);
        else B.DieName(Die.Name(),FFloorDie::TierOf(Die.Kind),{U,317},33,370);
        if(!Die.bCursedLocked) FacesRow(Die,{U,388},44,Top);
        const bool Spent=Die.Kind==101 && Die.Liquid<0;
        const FString Rule=Die.bCursedLocked?Die.Info():
            Spent?FString(TEXT("储液罐变面停用 · 重掷保留当前六面")):Die.Info();
        B.Description(Rule,{U,Die.bArtisanModified?451.:466.},21,Die.bCursedLocked?B.Red:Paper,385);
        if(Die.bArtisanModified) B.FloatingLabel(TEXT("已重刻 · 不可再次重刻"),{U,504},17,Jade,385);
        if(CanKeep) Key(Held?I::Release:I::Hold,Held?TEXT("放开"):TEXT("留住"),{U-84,552},154,A::KeepDie,Gold,Held);
        Key(I::Back,TEXT("放回"),{U+(CanKeep?84:0),552},154,A::PutBack,Paper);
        if(V.Hover==0){
            B.FloatingMark(I::Rotate,{-230,685},27,Paper);
        }
    }
}
