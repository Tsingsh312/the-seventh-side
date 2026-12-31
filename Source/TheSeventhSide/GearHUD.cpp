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
        static constexpr float Top=300.f;
        float X,Pitch;
        FRail(const FCombatPaint& B,const FFloorRoute& R)
        {
            for(int32 Id:R.Gear)
                if(Id>=0 && Id<FFloorGear::Count && ++Copies[Id]==1) Ids.Add(Id);
            X=FMath::Max(-747.f,40.f-B.L.X/B.L.S);
            Pitch=FMath::Min(54.f,476.f/FMath::Max(1,Ids.Num()));
        }
        FVector2D At(int32 Row) const {return {X,Top+(Row+.5f)*Pitch};}
    };

    bool FindCueIcon(const FCombatPaint& B,const FFloorRoute& R,int32 Id,FVector2D& Out)
    {
        const FRail Rail(B,R);
        const int32 Row=Rail.Ids.IndexOfByKey(Id);
        if(Row==INDEX_NONE) return false;
        Out=Rail.At(Row);
        return true;
    }

    // The same little enamel objects are used on the rail and at pickup size.
    void DrawItem(FCombatPaint& B,FVector2D At,float Size,int32 Id)
    {
        using V=FVector2D;
        using C=FLinearColor;
        const float K=Size/80.f;
        const C Dark(.009f,.036f,.046f),Brass(.65f,.26f,.063f),Cyan(.019f,.39f,.44f),
            Sky(.42f,.75f,.94f),Blue(.025f,.124f,.19f),Cherry(.63f,.074f,.042f),
            Ivory=B.Paper,Gold=B.Gold,Mint=B.Ice,Coral=B.Red;
        auto P=[&](double X,double Y){return At+V(X,Y)*K;};
        auto Bar=[&](float X,float Y,float W,float H,C Color,float Radius){
            B.Bar(P(X,Y),W*K,H*K,Color,Radius*K);
        };
        auto Dot=[&](float X,float Y,float Diameter,C Color){
            Bar(X,Y,Diameter,Diameter,Color,.5f*Diameter);
        };
        auto Line=[&](float X,float Y,float X2,float Y2,C Color,float Width){
            B.Line(P(X,Y),P(X2,Y2),Color,Width*K);
        };
        auto Tri=[&](V A,V D,V E,C Color){
            FCanvasUVTri T;
            T.V0_Pos=B.Pt(At+A*K);
            T.V1_Pos=B.Pt(At+D*K);
            T.V2_Pos=B.Pt(At+E*K);
            T.V0_Color=T.V1_Color=T.V2_Color=Color;
            B.C->K2_DrawTriangle(nullptr,{T});
        };
        // Part of an ellipse, angles in degrees, clockwise from the right.
        auto Fan=[&](float X,float Y,float RX,float RY,float From,float To,C Color){
            constexpr int32 Steps=24;
            auto Rim=[&](int32 I){
                const float T=FMath::DegreesToRadians(FMath::Lerp(From,To,float(I)/Steps));
                return V(X+RX*FMath::Cos(T),Y+RY*FMath::Sin(T));
            };
            for(int32 I=0;I<Steps;++I) Tri({X,Y},Rim(I),Rim(I+1),Color);
        };
        switch(Id){
        case 0: // Bell
            Dot(0,-27,16,Brass); Dot(0,-27,8,Dark);
            Dot(0,24,16,Gold);
            Bar(0,0,45,51,Brass,22);
            Bar(-3,-1,39,47,Gold,19);
            Tri({-28,17},{-17,-9},{22,17},Gold);
            Tri({12,17},{19,-9},{28,17},Brass);
            Bar(0,18,60,10,Brass,5);
            Bar(-3,16,53,6,Gold,3);
            Bar(-11,-6,6,17,Ivory,3);
            break;
        case 1: // Paired buckles
            for(int Side:{-1,1}){
                Bar(17*Side,0,36,46,Side<0?Gold:Mint,10);
                Bar(17*Side,0,22,30,Dark,5);
                Bar(23*Side,-20,11,4,Ivory,2);
            }
            Bar(0,0,39,9,Brass,4);
            Bar(0,-2,34,5,Ivory,2);
            break;
        case 2: // Wristband
            Bar(0,0,51,59,Cyan,12);
            Bar(-5,0,41,59,Mint,10);
            Bar(0,-21,51,6,Blue,2);
            Bar(0,21,51,6,Blue,2);
            Bar(0,0,27,27,Ivory,10);
            Bar(0,0,19,7,Cherry,2); Bar(0,0,7,19,Cherry,2);
            break;
        case 3: // Glass prism
            Tri({0,-34},{-34,25},{34,25},Sky);
            Tri({0,-34},{-34,25},{-3,15},Ivory);
            Tri({0,-34},{-3,15},{34,25},Cyan);
            Tri({-34,25},{-3,15},{34,25},Mint);
            Line(-2,14,0,-32,Sky,3);
            break;
        case 4: // Lifebuoy
            Dot(0,0,67,Cherry); Dot(0,-2,62,Coral);
            for(int D:{-1,1}){
                Bar(0,22*D,14,18,Ivory,2);
                Bar(22*D,0,18,14,Ivory,2);
            }
            Dot(0,0,34,Cherry); Dot(0,1,30,Dark);
            break;
        case 5: // Two rubber bands
            Dot(-7,6,54,Cherry); Dot(-7,6,38,Dark);
            Dot(7,-6,54,Gold); Dot(7,-6,38,Dark);
            B.Ring(P(-7,6),23*K,.31f,Coral,7*K);
            Bar(-22,12,17,11,Ivory,4);
            break;
        case 6: // Referee whistle
            Dot(-26,17,19,Gold); Dot(-26,17,9,Dark);
            Dot(-9,4,46,Cyan);
            Bar(6,-8,58,22,Cyan,3);
            Bar(7,-14,56,10,Mint,2);
            Bar(12,-15,7,10,Dark,1);
            Dot(-9,4,35,Mint); Dot(-9,4,21,Blue); Dot(-9,4,11,Gold);
            Line(19,-27,21,-37,Ivory,4);Line(28,-26,35,-33,Gold,4);
            break;
        case 7: // Film canister with a perforated tail
            Bar(14,0,39,38,Gold,3);
            Bar(19,0,31,22,Blue,2);
            for(int X:{14,25}) for(int Y:{-15,15}) Bar(X,Y,6,5,Dark,1);
            Bar(-12,-29,15,11,Gold,3);
            Bar(-12,0,37,58,Brass,7);
            Bar(-16,0,28,52,Gold,4);
            Bar(-12,0,38,30,Cherry,2);
            Bar(-15,0,16,6,Ivory,3);
            break;
        case 8: // Ribbon medal
            for(int D:{-1,1}){
                Tri({double(26*D),-32},{double(4*D),-32},{0,8},D>0?Sky:Coral);
            }
            Dot(0,12,45,Brass);
            Dot(0,9,44,Gold); Dot(0,9,32,Brass);
            break;
        case 9: // Lead sinker
            Dot(0,-22,23,Sky); Dot(0,-22,12,Dark);
            Tri({0,-25},{-25,5},{25,5},Sky);
            Dot(0,7,51,Blue); Dot(-3,5,45,Sky);
            Bar(0,-11,28,8,Coral,3);
            Tri({0,21},{-12,6},{12,6},Blue);
            Bar(0,4,9,13,Blue,2);
            break;
        case 10: // Waterproof housing
            Bar(-14,-25,19,12,Coral,4);
            Bar(0,2,68,50,Cyan,10);
            Bar(0,2,58,40,Mint,7);
            Bar(0,2,51,33,Blue,6);
            Dot(0,1,28,Dark); Dot(0,1,20,Cyan); Dot(-4,-3,8,Ivory);
            Bar(31,0,10,19,Gold,3); Bar(-31,0,10,19,Gold,3);
            break;
        case 11: // Flash gun
            Bar(0,25,22,16,Coral,2);Bar(0,17,32,17,Blue,4);
            Bar(0,-5,59,38,Brass,8);Bar(0,-7,57,34,Gold,8);
            Bar(0,-7,45,21,Ivory,5);
            for(int X:{-11,0,11}) Bar(X,-7,5,21,Gold,1);
            break;
        case FFloorGear::Debt: // Folded note with a red wax seal
            Bar(0,0,48,62,Brass,5);
            Bar(-2,-2,44,58,Ivory,4);
            Tri({6,-31},{20,-31},{20,-17},Dark);
            Tri({6,-31},{6,-17},{20,-17},Gold);
            Bar(-7,-10,22,5,Brass,2);
            Bar(-3,1,30,5,Brass,2);
            Dot(14,18,29,Cherry); Dot(12,16,21,Coral);
            Line(8,20,17,11,Ivory,4);
            break;
        case FFloorGear::Chain: // Snapped link, with two exposed ends
            Bar(-10,-10,43,49,Sky,20); Bar(-10,-10,23,29,Dark,11);
            Bar(10,12,43,45,Gold,20); Bar(10,12,23,25,Dark,11);
            Line(-9,3,3,-8,Ivory,8);
            Tri({12,13},{36,-16},{36,24},Dark);
            Line(25,-10,30,-22,Coral,5);
            Line(30,-4,38,-8,Coral,4);
            break;
        case FFloorGear::Developer: // Stoppered flask with a bright meniscus
            Bar(0,-28,23,14,Brass,3); Bar(0,-33,25,6,Gold,2);
            Bar(0,-13,24,24,Sky,4); Bar(0,-21,32,7,Ivory,3);
            Dot(0,9,54,Sky); Dot(0,9,44,Blue);
            Dot(0,10,40,Cyan); Bar(0,0,36,14,Blue,6);
            Bar(0,6,41,6,Mint,3); Dot(-9,16,7,Ivory);
            Line(-19,-1,-12,-8,Ivory,5);
            break;
        case FFloorGear::Ledger: // Torn blue ledger page and ruled columns
            Bar(0,-3,56,54,Mint,3);
            for(int X:{-18,0,18}) Tri({X-10.,21},{X+10.,21},{double(X),34},Mint);
            Bar(-23,-3,10,54,Blue,2);
            for(int Y:{-20,-4,12}) Dot(-23,Y,6,Ivory);
            Bar(6,-19,34,7,Blue,2);
            Bar(8,3,5,30,Cherry,1);
            for(int Y:{-5,8}) Bar(6,Y,34,4,Blue,1);
            break;
        case 16: // Bowl with a bite out of the rim
            Bar(0,24,30,9,Brass,3);
            Fan(0,-10,31,33,0,180,Brass); Fan(0,-10,28,29,0,180,Ivory);
            Bar(-12,-10,40,8,Gold,3); Bar(26,-10,12,8,Gold,3);
            Tri({8,-14},{20,-14},{14,4},Dark);
            Bar(-14,4,7,15,Mint,3);
            break;
        case 17: // Cracked balance weight
            Bar(0,-24,21,19,Brass,9); Bar(0,-24,10,8,Dark,4);
            Bar(0,9,53,48,Blue,8); Bar(-3,6,46,42,Sky,7);
            Bar(-6,9,24,6,Blue,2); Bar(-10,18,16,5,Blue,2);
            Line(18,-14,10,-6,Blue,4); Line(10,-6,16,2,Blue,3);
            break;
        case 18: // Letter under black wax
            Bar(0,3,64,45,Brass,4); Bar(0,1,60,41,Ivory,3);
            Line(-28,-17,0,6,Brass,3); Line(28,-17,0,6,Brass,3);
            Dot(0,9,25,Cherry); Dot(-2,7,17,Coral); Bar(-2,7,8,3,Ivory,1);
            break;
        case 19: // One glove, cuff up
            Bar(2,-22,37,16,Gold,4);
            Bar(2,2,35,38,Cyan,8);
            for(int Tip=0;Tip<4;++Tip) Bar(-11+Tip*9,25,8,24-(Tip==0?6:0),Cyan,4);
            Bar(-20,4,10,25,Cyan,5);
            Bar(2,-22,30,4,Brass,2); Bar(0,1,21,5,Mint,2);
            break;
        case 20:{ // Iron hook
            Dot(6,-26,19,Sky); Dot(6,-26,9,Dark);
            Line(6,-17,6,10,Sky,8);
            V Last(6,10);
            for(int32 I=1;I<=12;++I){
                const float T=PI*I/12;
                const V Now(-9+15*FMath::Cos(T),10+15*FMath::Sin(T));
                Line(Last.X,Last.Y,Now.X,Now.Y,Sky,8);
                Dot(Now.X,Now.Y,8,Sky);
                Last=Now;
            }
            Tri({-32,10},{-14,10},{-24,-10},Ivory);
            break;
        }
        case 21: // Tied salt sack
            Dot(0,11,59,Brass); Dot(-2,9,54,Ivory);
            Bar(0,-20,23,21,Ivory,5); Bar(0,-14,27,7,Cherry,3);
            Dot(-10,15,6,Mint); Dot(3,22,5,Mint); Dot(9,9,6,Mint);
            break;
        case 22: // Punched ferry ticket
            Bar(0,0,67,40,Gold,4); Bar(0,0,61,34,Ivory,3);
            for(int X:{-34,34}) Dot(X,0,14,Dark);
            Line(13,-17,13,17,Brass,2);
            Bar(-9,-7,26,5,Blue,2); Bar(-9,3,26,4,Mint,2); Dot(21,0,9,Dark);
            break;
        case 23: // Corked tincture
            Bar(0,-29,13,12,Brass,2); Bar(0,-18,17,14,Sky,3);
            Bar(0,11,39,47,Cyan,8); Bar(0,17,33,31,Cherry,6);
            Bar(0,13,30,17,Ivory,2); Bar(0,13,14,4,Cherry,1); Bar(0,13,4,12,Cherry,1);
            Bar(-14,-3,4,12,Ivory,2);
            break;
        case 24: // Door latch
            Bar(0,0,25,66,Brass,4); Bar(-2,-1,20,61,Gold,3);
            Bar(5,0,64,15,Blue,4); Bar(5,-2,61,10,Sky,3);
            Dot(-2,-23,7,Dark); Dot(-2,23,7,Dark); Dot(27,-2,12,Ivory);
            break;
        case 25: // Cracked pocket watch
            Bar(0,-31,11,11,Brass,3);
            Dot(0,5,59,Brass); Dot(0,5,51,Gold); Dot(0,5,43,Ivory);
            Line(0,5,0,-9,Dark,4); Line(0,5,10,11,Dark,4);
            Line(-19,-4,-5,3,Blue,2); Line(-5,3,-9,20,Blue,2); Line(-5,3,17,-11,Blue,2);
            break;
        case 26: // Heel of black bread
            Bar(0,4,66,39,Brass,17); Bar(-3,1,57,32,Cherry,14);
            for(int X:{-17,-2,13}) Line(X-4,-8,X+5,6,Gold,4);
            Bar(25,5,13,31,Gold,6);
            break;
        case 27: // Drag net
            Bar(0,-28,63,8,Brass,3);
            for(int X:{-24,-12,0,12,24}) Line(X,-24,X*.45f,31,Mint,2.4f);
            for(int Y:{-11,3,17}) Line(-26+(Y+11)*.45f,Y,26-(Y+11)*.45f,Y,Mint,2.4f);
            Dot(-27,-28,11,Coral); Dot(27,-28,11,Coral);
            Bar(-3,13,14,14,Ivory,3); Bar(8,3,12,12,Gold,3);
            break;
        case 28: // Split drum
            Fan(0,24,30,9,0,360,Brass);
            Bar(0,5,60,38,Cherry,0);
            for(int X:{-22,-4,14}){Line(X,-6,X+9,28,Gold,3);}
            Fan(0,-14,31,14,0,360,Brass); Fan(0,-15,27,11,0,360,Ivory);
            Line(-10,-23,1,-15,Dark,4); Line(1,-15,-5,-6,Dark,3); Line(1,-15,17,-12,Dark,3);
            break;
        case 29: // Dice cup with one die on its way out
            Tri({-29,-24},{29,-24},{19,30},Brass); Tri({-29,-24},{19,30},{-19,30},Brass);
            Bar(0,-25,65,10,Gold,4); Bar(0,2,45,6,Gold,2); Bar(0,26,37,7,Gold,2);
            Bar(12,-32,18,18,Ivory,4); Dot(12,-32,5,Dark);
            break;
        default: break;
        }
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
    const float Height=Ids.Num()*Pitch;
    const bool Hover=!Cue && Hit({X,Top+Height*.5f},60,Height,A::Gear);
    const int32 Focus=Hover?FMath::Clamp(FMath::FloorToInt((B.Local(G.Pointer).Y-Top)/Pitch),0,Ids.Num()-1):INDEX_NONE;
    for(int32 J=0;J<Ids.Num();++J){
        const int32 Id=Ids[J];
        const P At=Rail.At(J);
        const bool On=Active(Id);
        if(Cue && On) B.Mark(I::Halo,At,Pitch*2.2f,B.Gold.CopyWithNewOpacity(.85f));
        GearArt::DrawItem(B,At,FMath::Min(Pitch,On?47.f:37.f),Id);
        if(Copies[Id]>1)
            B.FloatingLabel(CountText(Copies[Id]),At+P(24,9),15,On?B.Ice:B.Paper,42,0);
        if(J!=Focus) continue;
        const float LabelX=X+(Copies[Id]>1?82:50);
        B.FloatingLabel(Kit::Name(Id),{LabelX,At.Y-16},21,On?B.Ice:B.Paper,250,0);
        B.FloatingLabel(Kit::Info(Id),{LabelX,At.Y+15},18,Kit::Risk(Id)?Copper:B.Gold,390,0);
    }
}
