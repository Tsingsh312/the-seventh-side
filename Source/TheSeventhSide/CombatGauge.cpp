#include "CombatGauge.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

namespace DiceTable
{
namespace Gauge
{
    using V=FVector2D;
    using C=FLinearColor;
    void Quad(TArray<FCanvasUVTri>& Out,V A,V B,V D,V E,C Ca,C Cb,C Cd,C Ce)
    {
        auto Add=[&](V P,V Q,V R,C Cp,C Cq,C Cr){
            auto& T=Out.AddDefaulted_GetRef();
            T.V0_Pos=P; T.V1_Pos=Q; T.V2_Pos=R;
            T.V0_Color=Cp; T.V1_Color=Cq; T.V2_Color=Cr;
        };
        Add(A,B,D,Ca,Cb,Cd);
        Add(A,D,E,Ca,Cd,Ce);
    }
    void Flush(UCanvas* Canvas,TArray<FCanvasUVTri>&& List)
    {
        for(auto& T:List){T.V0_Color.A*=HudOpacity; T.V1_Color.A*=HudOpacity; T.V2_Color.A*=HudOpacity;}
        FCanvasTriangleItem Item(V::ZeroVector,V::ZeroVector,V::ZeroVector,GWhiteTexture);
        Item.TriangleList=MoveTemp(List);
        Item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    }
    C Clear(C Tint){return Tint.CopyWithNewOpacity(0);}
}

void FLifeGauge::Strip(const FCombatPaint& B,FVector2D Left,float Span,float Tall,FLinearColor High,FLinearColor Low)
{
    using namespace Gauge;
    if(Span<=.2f) return;
    const double H=Tall*.5, Soft=.7/B.L.S, Slope=Lean/Height;
    // One pixel of falloff on every side keeps the slant clean at 720p.
    const double Y[]={-H-Soft,-H+Soft,H-Soft,H+Soft};
    const double X[]={-Soft,Soft,FMath::Max<double>(Soft,Span-Soft),Span+Soft};
    TArray<FCanvasUVTri> List;
    List.Reserve(18);
    auto At=[&](int32 I,int32 J){return B.Pt(Left+V(X[I]-Y[J]*Slope,Y[J]));};
    auto Tone=[&](int32 I,int32 J){
        const C Base=J<2?High:Low;
        return I==0 || I==3 || J==0 || J==3?Clear(Base):Base;
    };
    for(int32 J=0;J<3;++J) for(int32 I=0;I<3;++I)
        Quad(List,At(I,J),At(I+1,J),At(I+1,J+1),At(I,J+1),Tone(I,J),Tone(I+1,J),Tone(I+1,J+1),Tone(I,J+1));
    Flush(B.C,MoveTemp(List));
}

// A heater shield: bright rim, deep enamel, light falling from the upper left.
void FLifeGauge::Plate(const FCombatPaint& B,FVector2D Center,float Size,float Alpha)
{
    using namespace Gauge;
    static constexpr int32 Steps=48;
    auto Outline=[](int32 K){
        // Right half from the top point down to the tip, then mirrored.
        const int32 Middle=Steps/2;
        const bool Mirror=K>Middle;
        const double T=double(Mirror?Steps-K:K)/Middle;
        V P;
        if(T<.30) P=V(.44*T/.30,-.50+.13*FMath::Square(T/.30));
        else{
            const double U=(T-.30)/.70;
            P=V(.44*FMath::Sqrt(FMath::Max(0.,1-FMath::Pow(U,2.6))),-.37+.89*U);
        }
        if(Mirror) P.X=-P.X;
        return P;
    };
    const double Soft=.8/B.L.S;
    auto Ring=[&](double Scale,C High,C Low){
        TArray<FCanvasUVTri> List;
        List.Reserve(Steps*3);
        auto Tone=[&](V P){return FMath::Lerp(High,Low,FMath::Clamp(P.X*.5+P.Y*.9+.5,0.,1.)).CopyWithNewOpacity(Alpha);};
        for(int32 K=0;K<Steps;++K){
            const V P=Outline(K)*Scale, Q=Outline(K+1)*Scale;
            const V Pn=P.GetSafeNormal()*Soft, Qn=Q.GetSafeNormal()*Soft;
            auto& T=List.AddDefaulted_GetRef();
            T.V0_Pos=B.Pt(Center); T.V1_Pos=B.Pt(Center+P-Pn); T.V2_Pos=B.Pt(Center+Q-Qn);
            T.V0_Color=Tone(V::ZeroVector); T.V1_Color=Tone(P/Size); T.V2_Color=Tone(Q/Size);
            Quad(List,B.Pt(Center+P-Pn),B.Pt(Center+Q-Qn),B.Pt(Center+Q+Qn),B.Pt(Center+P+Pn),
                Tone(P/Size),Tone(Q/Size),Clear(Tone(Q/Size)),Clear(Tone(P/Size)));
        }
        Flush(B.C,MoveTemp(List));
    };
    Ring(Size*1.10,C(.002f,.006f,.014f),C(.002f,.006f,.014f));
    Ring(Size,C(.80f,.93f,1),C(.13f,.36f,.70f));
    Ring(Size*.83,C(.14f,.42f,.86f),C(.018f,.070f,.21f));
}

void FLifeGauge::Draw(FCombatPaint& B,FVector2D Left,const FString& Name,int32 HP,int32 Max,int32 Shield,
                      FGaugeState& S,float Dt)
{
    using C=FLinearColor;
    using Vec=FVector2D;
    Max=FMath::Max(1,Max);
    const float Whole=FMath::Max(Max,HP+Shield);
    if(S.Life<0 || S.Scale<=0){
        S.Life=S.Trail=HP; S.Shield=Shield; S.Scale=Whole; S.Last=Shield;
    }
    if(Shield>S.Last) S.Swell=1;
    S.Last=Shield;
    S.Life=FMath::FInterpTo(S.Life,float(HP),Dt,17.f);
    S.Shield=FMath::FInterpTo(S.Shield,float(Shield),Dt,13.f);
    S.Scale=FMath::FInterpTo(S.Scale,Whole,Dt,11.f);
    S.Trail=S.Trail<S.Life?S.Life:FMath::FInterpConstantTo(S.Trail,S.Life,Dt,FMath::Max(9.f,(S.Trail-S.Life)*2.6f));
    S.Swell=FMath::Max(0.f,S.Swell-Dt*2.6f);

    const float Unit=Width/S.Scale;
    // The word and the number sit above the bar and never on it.
    B.FloatingLabel(Name,Left+Vec(2,-22),20,B.Paper,170,0);
    B.FloatingLabel(FString::Printf(TEXT("%d"),HP),Left+Vec(Width-41,-22),23,B.Paper,60,1);
    B.FloatingLabel(FString::Printf(TEXT("/ %d"),Max),Left+Vec(Width+1,-21),16,B.Mist,44,1);

    Strip(B,Left+Vec(-3,2),Width+6,Height+7,C(0,.002f,.004f,.62f),C(0,.002f,.004f,.62f));
    Strip(B,Left,Width,Height,C(.012f,.017f,.020f,.90f),C(.030f,.040f,.045f,.90f));
    const float Life=S.Life*Unit;
    Strip(B,Left,S.Trail*Unit,Height,C(1,.70f,.42f,.85f),C(.78f,.36f,.15f,.85f));
    Strip(B,Left,Life,Height,C(.93f,.135f,.082f),C(.27f,.014f,.014f));
    // A thin sheen along the upper third.
    Strip(B,Left+Vec(Lean*.34,-Height*.31),Life,Height*.17f,C(1,.62f,.50f,.62f),C(1,.38f,.28f,.10f));
    const float Guard=S.Shield*Unit;
    if(S.Shield>.05f){
        const Vec From=Left+Vec(Life,0);
        if(S.Swell>0) B.Mark(ECombatIcon::Halo,From+Vec(Guard*.5,0),FMath::Max(60.f,Guard*1.5f),C(.24f,.58f,1,.50f*S.Swell));
        Strip(B,From+Vec(1.5,0),Guard-1.5f,Height,C(.33f,.70f,1),C(.030f,.135f,.50f));
        Strip(B,From+Vec(1.5+Lean*.34,-Height*.31),Guard-1.5f,Height*.17f,C(.88f,.97f,1,.75f),C(.5f,.8f,1,.12f));
    }
    // Quarter notches, cut at the same slant as the ends.
    for(int32 K=1;K<4;++K) if(const float X=.25f*K*Max*Unit; X<Width-4)
        Strip(B,Left+Vec(X-.7,0),1.4f,Height,C(0,0,0,.42f),C(0,0,0,.30f));
    const float Shown=FMath::Clamp(S.Shield*2.f,0.f,1.f);
    if(Shown>0){
        const Vec At=Crest(Left);
        const float Size=54*(1+.24f*FMath::Sin(S.Swell*PI));
        B.Mark(ECombatIcon::Halo,At,Size*2.1f,C(.12f,.36f,.92f,(.26f+.40f*S.Swell)*Shown));
        Plate(B,At,Size,Shown);
        const int32 Number=Shield?Shield:FMath::CeilToInt(S.Shield);
        B.FloatingLabel(FString::FromInt(Number),At-Vec(0,2),Number>99?20:26,C(1,1,1,Shown),44);
    }
}
}
