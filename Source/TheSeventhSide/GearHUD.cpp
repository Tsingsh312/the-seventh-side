#include "AfterHoursMode.h"
#include "CombatPaint.h"
#include "FloorGear.h"

namespace DiceTable::GearArt
{
    // One position per distinct item, in pickup order. Both the icon and
    // the origin of a proc trail use the same compacted rail.
    struct FRail
    {
        int32 Copies[FFloorGear::Count]={};
        TArray<int32,TInlineAllocator<FFloorGear::Count>> Ids;
        static constexpr float Top=300.f, Pitch=60.f, Icon=56.f;
        // A full column ends in one slot that stands for the rest.
        static constexpr int32 Most=8;
        float X;
        FRail(const FCombatPaint& B,const FFloorRoute& R)
        {
            for(int32 Id:R.Gear)
                if(Id>=0 && Id<FFloorGear::Count && ++Copies[Id]==1) Ids.Add(Id);
            X=FMath::Max(-747.f,40.f-B.L.X/B.L.S);
        }
        int32 Shown() const {return Ids.Num()>Most?Most-1:Ids.Num();}
        int32 Rows() const {return FMath::Min(Most,Ids.Num());}
        FVector2D At(int32 Row) const {return {X,Top+(Row+.5f)*Pitch};}
    };

    bool FindCueIcon(const FCombatPaint& B,const FFloorRoute& R,int32 Id,FVector2D& Out)
    {
        const FRail Rail(B,R);
        const int32 Row=Rail.Ids.IndexOfByKey(Id);
        if(Row==INDEX_NONE) return false;
        Out=Rail.At(FMath::Min(Row,Rail.Shown()));
        return true;
    }

    // Painted icons, loaded the first time one is shown and then kept.
    static UTexture2D* Picture(int32 Id)
    {
        static TWeakObjectPtr<UTexture2D> Loaded[FFloorGear::Count];
        if(Id<0 || Id>=FFloorGear::Count) return nullptr;
        if(!Loaded[Id].IsValid()){
            auto* Made=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Dream/Relics/T_Relic%02d.T_Relic%02d"),Id,Id));
            if(Made) Made->AddToRoot();
            Loaded[Id]=Made;
        }
        return Loaded[Id].Get();
    }

    void DrawItem(FCombatPaint& B,FVector2D At,float Size,int32 Id)
    {
        if(auto* Texture=Picture(Id))
            B.C->K2_DrawTexture(Texture,B.Pt(At-FVector2D(Size,Size)*.5),FVector2D(Size,Size)*B.L.S,
                                FVector2D::ZeroVector,FVector2D(1,1),FLinearColor(1,1,1,HudOpacity));
    }
}

// The overlay has its own hit list. The small in-play rail shares the underlying screen's hits.
void AAfterHoursHUD::DrawGear(AAfterHoursMode& G)
{
    using namespace DiceTable;
    using A=EFloorAction;
    using I=ECombatIcon;
    using P=FVector2D;
    using C=FLinearColor;
    using Kit=FFloorGear;

    auto& F=G.Floor;
    const auto& R=F.Route;
    FCombatPaint B(Canvas);
    if(B.L.S<=0) return;
    const C Veil(.002f,.009f,.017f,.83f),Pearl(.72f,.805f,.772f),Copper(1.f,.49f,.30f);
    auto Hit=[&](P Center,float W,float H,A Act,int32 Arg=0){
        const FFloorHit Ht{B.Pt(Center),P(W,H)*(.5*B.L.S),Act,Arg};
        F.Hits.Add(Ht);
        return Ht.Contains(G.Pointer);
    };
    auto Sheet=[&](){
        F.Hits.Reset();
        DrawRect(Veil,0,0,Canvas->SizeX,Canvas->SizeY);
    };
    // Keep mouse targets fixed when the lettering moves into focus.
    auto ActionRow=[&](P At,A Action,const TCHAR* Text,bool Primary=false){
        const bool Hot=Hit(At,188,54,Action);
        const C Tint=Hot?C::White:Primary?B.Gold:Pearl;
        B.FloatingLabel(Text,At+P(Hot?6:0,0),Primary?25:22,Tint,162);
    };
    auto CountText=[](int32 N){return FString::Printf(TEXT("×%d"),N);};
    const GearArt::FRail Rail(B,R);
    const auto& Ids=Rail.Ids;
    const auto& Copies=Rail.Copies;
    const auto* Cue=R.bCombat?F.Cue():nullptr;
    const bool Landed=R.bCombat && G.Duel.Step==EStep::Player && !G.bRivalRack && !G.bRolling && !G.bHold && !G.bDrawing && !F.Result.Values.IsEmpty();
    auto Active=[&](int32 Id){return Cue?Cue->Gear==Id:Landed && F.Result.ActiveGear.Contains(Id);};

    if(R.PendingGear>=0){
        Sheet();
        const int32 Id=R.PendingGear;
        B.FloatingLabel(TEXT("发现装备"),{0,178},20,Pearl);
        GearArt::DrawItem(B,{0,316},173,Id);
        B.FloatingLabel(Kit::Name(Id),{0,459},41,B.Paper,319);
        B.FloatingLabel(Kit::Info(Id),{0,522},23,Kit::Risk(Id)?Copper:B.Paper,670);
        if(Id<Kit::Count && Copies[Id])
            B.FloatingLabel(FString::Printf(TEXT("已有 %d 件"),Copies[Id]),{0,561},17,B.Mist);
        ActionRow({0,638},A::GearTake,TEXT("收下"),true);
        ActionRow({0,699},A::GearSkip,TEXT("跳过"));
        return;
    }

    if(F.bGear){
        Sheet();
        const int32 Pages=F.GearPages();
        const int32 Page=FMath::Clamp(F.GearPage,0,FMath::Max(0,Pages-1));
        const int32 Rows=FMath::Clamp((Ids.Num()+1)/2,1,3);
        const float Inset=(3-Rows)*58.f;
        const float Edge=Ids.Num()<2?244.f:455.f;
        const float Heading=164.f+Inset;
        B.FloatingLabel(TEXT("随身装备"),{0,Heading},34,B.Paper);
        B.FloatingLabel(FString::Printf(TEXT("%d 件"),R.Gear.Num()),{-Edge,Heading},19,Pearl,104,0);
        const P Close(Edge-12.,Heading);
        const bool CloseHot=Hit(Close,55,49,A::Gear);
        B.FloatingMark(I::Close,Close,23,CloseHot?C::White:Pearl);
        if(Ids.IsEmpty()) B.FloatingLabel(TEXT("暂无装备"),{0,450},21,B.Mist);
        for(int32 J=0;J<6 && Ids.IsValidIndex(Page*6+J);++J){
            const int32 Id=Ids[Page*6+J];
            const P At(Ids.Num()==1?0.:J%2?245.:-245.,300.+Inset+J/2*149.);
            const bool On=Active(Id);
            const P Icon=At-P(166,0);
            const P Name=At+P(-95,-23);
            GearArt::DrawItem(B,Icon,83,Id);
            B.FloatingLabel(Kit::Name(Id),Name,25,On?B.Ice:B.Paper,210,0);
            if(Copies[Id]>1)
                B.FloatingLabel(CountText(Copies[Id]),Name+P(292,0),19,B.Gold,72,1);
            B.Description(Kit::Info(Id),At+P(-95,21),19,Kit::Risk(Id)?Copper:Pearl,304,0);
        }
        if(Pages>1){
            for(int D:{-1,1}){
                if(Page+D<0 || Page+D>=Pages) continue;
                const P Pos(96*D,718);
                const bool Hot=Hit(Pos,63,46,A::GearPage,D);
                B.FloatingMark(I::Back,Pos,22,Hot?C::White:B.Gold,D<0?0:180);
            }
            B.FloatingLabel(FString::Printf(TEXT("%d / %d"),Page+1,Pages),{0,718},19,Pearl);
        }
        ActionRow({0,Pages>1?780.:728.-Inset},A::Gear,TEXT("返回"));
        return;
    }

    if(G.bHelp || F.bBag || F.View.Slot>=0 || F.bSelecting || R.bEnded || Ids.IsEmpty()) return;
    // Leave clear space around the flame on the left. Each stacked item owns
    // one hover target; all of them open the same inventory.
    const float X=Rail.X,Pitch=Rail.Pitch,Top=Rail.Top;
    const float Height=Rail.Rows()*Pitch;
    const bool Hover=!Cue && Hit({X,Top+Height*.5f},60,Height,A::Gear);
    const int32 Focus=Hover?FMath::Clamp(FMath::FloorToInt((B.Local(G.Pointer).Y-Top)/Pitch),0,Rail.Rows()-1):INDEX_NONE;
    // A soft dark strip sets the column apart from the things on the table.
    const P Middle(X,Top+Height*.5f);
    B.Bar(Middle,80,Height+22,C(.003f,.006f,.010f,.24f),40);
    B.Bar(Middle,68,Height+10,C(.003f,.006f,.010f,.52f),34);
    for(int32 J=0;J<Rail.Shown();++J){
        const int32 Id=Ids[J];
        const P At=Rail.At(J);
        const bool On=Active(Id);
        if(Cue && On) B.Mark(I::Halo,At,Pitch*2.2f,B.Gold.CopyWithNewOpacity(.85f));
        GearArt::DrawItem(B,At,On?Rail.Icon+6:Rail.Icon,Id);
        if(Copies[Id]>1)
            B.FloatingLabel(CountText(Copies[Id]),At+P(27,11),15,On?B.Ice:B.Paper,42,0);
        if(J!=Focus) continue;
        const float LabelX=X+(Copies[Id]>1?86:56);
        B.FloatingLabel(Kit::Name(Id),{LabelX,At.Y-16},21,On?B.Ice:B.Paper,250,0);
        B.FloatingLabel(Kit::Info(Id),{LabelX,At.Y+15},18,Kit::Risk(Id)?Copper:B.Gold,390,0);
    }
    const int32 Rest=Ids.Num()-Rail.Shown();
    if(!Rest) return;
    const P At=Rail.At(Rail.Shown());
    // A piece from further down shows itself here while it acts.
    int32 Acting=INDEX_NONE;
    for(int32 J=Rail.Shown();J<Ids.Num() && Acting<0;++J) if(Active(Ids[J])) Acting=Ids[J];
    if(Acting>=0){
        if(Cue) B.Mark(I::Halo,At,Pitch*2.2f,B.Gold.CopyWithNewOpacity(.85f));
        GearArt::DrawItem(B,At,Rail.Icon+6,Acting);
        B.FloatingLabel(FString::Printf(TEXT("+%d"),Rest-1),At+P(27,11),15,Pearl,42,0);
    }else B.FloatingLabel(FString::Printf(TEXT("+%d"),Rest),At,21,Pearl,48);
    if(Focus==Rail.Shown())
        B.FloatingLabel(Acting>=0?FString(Kit::Name(Acting)):FString::Printf(TEXT("还有 %d 件"),Rest),{X+56,At.Y},21,B.Paper,250,0);
}
