#pragma once
#include "SystemDigits.h"
#include "CombatIcons.h"
#include "DiceRound.h"
#include "DiceText.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace DiceTable
{
    // All anchors use the table's centred 1200 x 900 safe zone.
    struct FCombatPaint
    {
        using Icon=ECombatIcon;
        using Vec=FVector2D;
        using Col=FLinearColor;
        UCanvas* C;
        FLayout L;
        FDiceText Pen;
        FCombatPaint(UCanvas* In):C(In),L(In->SizeX,In->SizeY),Pen(In){}
        const Col Ink{.007f,.024f,.023f,.965f},Rim{.195f,.30f,.253f},Paper{1,.93f,.765f},
            Gold{1,.69f,.29f},Mist{.55f,.68f,.595f},Red{1,.241f,.154f},Ice{.33f,.70f,1};
        // In a fight a die's rarity only colours its name.
        static Col Tier(int32 N){
            static const Col Hues[]={{1,.93f,.765f},{.25f,.60f,1},{.70f,.38f,1},{1,.55f,.06f}};
            return Hues[FMath::Clamp(N,0,3)];
        }
        Vec Pt(Vec A) const {return {L.X+A.X*L.S,L.Y+(A.Y-450)*L.S};}
        Vec Local(Vec A) const {return {(A.X-L.X)/L.S,(A.Y-L.Y)/L.S+450};}
        void Mark(Icon I,Vec At,float Size,Col Tint,float Angle=0) const {
            const auto Q=Pt(At);
            CombatIcon(C,I,Q.X,Q.Y,Size*L.S,Tint,Angle);
        }
        void Face(int N,Vec At,float Size,Col Tint) const {
            const auto Q=Pt(At);
            if(N<=6){FaceIcon(C,N,Q.X,Q.Y,Size*L.S,Tint);return;}
            // Past six the same tile carries a number, cut in the colour of the pips.
            Bar(At,Size*.90f,Size*.90f,Tint,Size*.13f);
            const Col Cut(.006f,.010f,.012f,Tint.A);
            SystemDigits::Number(N,Size*(N>9?.44:.54),[&](Vec A,Vec B){Line(At+A,At+B,Cut,Size*.095f);});
        }
        // Three coins stacked a little out of line.
        void Coins(Vec At,float Size,Col Tint) const {
            const float U=Size/24.f;
            for(int K=0;K<3;++K){
                const Vec Coin=At+Vec((K==1?2.:-1.)*U,(1-K)*6.*U);
                Bar(Coin+Vec(0,1.4*U),19.6f*U,8.2f*U,Col(.002f,.004f,.005f,.86f*Tint.A),4*U);
                Bar(Coin,19*U,7*U,Tint,3.5f*U);
                Box(Coin+Vec(0,2*U),13*U,1.5f*U,Col(.004f,.019f,.025f,.8f*Tint.A));
            }
        }
        void Box(Vec At,float W,float H,Col Tint) const {
            Tint.A*=HudOpacity;
            if(W<=0 || H<=0 || Tint.A<=0) return;
            C->K2_DrawTexture(nullptr,Pt(At-Vec(W,H)*.5),Vec(W,H)*L.S,Vec::ZeroVector,Vec(1,1),Tint);
        }
        void Bar(Vec At,float Width,float Height,Col Tint,float Radius=14) const {
            SoftRect(C,Pt(At),Width*L.S,Height*L.S,Radius*L.S,Tint);
        }
        void Line(Vec A,Vec B,Col Tint,float W=2) const {
            Tint.A*=HudOpacity;
            C->K2_DrawLine(Pt(A),Pt(B),FMath::Max(.9f,W*L.S),Tint);
        }
        void Label(FString Text,Vec At,float Size,Col Tint,float Max=200,float Align=.5f) {
            const auto Where=Pt(At);
            float Px=FMath::Max(11.f,Size*L.S);
            Px*=FMath::Min(1.f,Max*L.S/FMath::Max(1.f,Pen.Width(Text,Px)));
            Pen.Draw(Text,Where.X,Where.Y,Px,Tint,Align);
        }
        // A small contact shadow keeps the strokes readable on the wood and
        // brass. Rasterize the core once at final size, even during a glow.
        void FloatingLabel(const FString& Text,Vec At,float Size,Col Tint,float Max=200,
                           float Align=.5f,float Glow=0.f) {
            const auto Where=Pt(At);
            float Px=FMath::Max(11.f,Size*L.S);
            Px*=FMath::Min(1.f,Max*L.S/FMath::Max(1.f,Pen.Width(Text,Px)));
            const float Shift=FMath::Max(1.f,1.6f*L.S);
            Pen.Draw(Text,Where.X,Where.Y+Shift,Px,Col(.002f,.004f,.005f,Tint.A*.93f),Align);
            if(Glow>0.f){
                const Col Bloom=Tint.CopyWithNewOpacity(.115f*Glow);
                for(const auto Offset:{Vec(-1,0),Vec(1,0),Vec(0,-1),Vec(0,1)}){
                    const Vec Q=Where+Offset*Shift;
                    Pen.Draw(Text,Q.X,Q.Y,Px,Bloom,Align);
                }
            }
            Pen.Draw(Text,Where.X,Where.Y,Px,Tint,Align);
        }
        void FloatingMark(Icon I,Vec At,float Size,Col Tint,float Angle=0) const {
            Mark(I,At+Vec(0,1.6),Size+1,Col(.002f,.004f,.005f,Tint.A*.86f),Angle);
            Mark(I,At,Size,Tint,Angle);
        }
        // A compact effect reads as one sentence. In a narrow panel, split
        // at a natural pause and keep both lines the same size.
        void Description(const FString& Text,Vec At,float Size,Col Tint,float Max,float Align=.5f) {
            const float Px=FMath::Max(11.f,Size*L.S);
            const float Limit=Max*L.S;
            float Widest=Pen.Width(Text,Px);
            int32 Cut=INDEX_NONE;
            if(Widest>Limit){
                for(int32 J=1;J<Text.Len()-1;++J){
                    if(Text[J]!=TEXT('，') && Text[J]!=TEXT('。')) continue;
                    const float Width=FMath::Max(Pen.Width(Text.Left(J+1),Px),Pen.Width(Text.Mid(J+1),Px));
                    if(Width<Widest){Widest=Width;Cut=J+1;}
                }
            }
            if(Cut==INDEX_NONE){Label(Text,At,Size,Tint,Max,Align);return;}
            const float Fit=Size*FMath::Min(1.f,Limit/FMath::Max(1.f,Widest));
            const Vec Gap(0,Fit*.72f);
            Label(Text.Left(Cut),At-Gap,Fit,Tint,Max,Align);
            Label(Text.Mid(Cut),At+Gap,Fit,Tint,Max,Align);
        }
        // A name wears its rarity: one hue, a mark on both sides, a line
        // under it. Used where dice are weighed up, never during a fight.
        struct FPlate { Col Hue; int32 Sides; };
        static const FPlate& PlateOf(int32 N){
            static const FPlate Plates[]={
                {Col::FromSRGBColor(FColor(0xff,0xf7,0xe2)),3},
                {Col::FromSRGBColor(FColor(0x89,0xcb,0xff)),4},
                {Col::FromSRGBColor(FColor(0xda,0xa6,0xff)),5},
                {Col::FromSRGBColor(FColor(0xff,0xc4,0x45)),6}};
            return Plates[FMath::Clamp(N,0,3)];
        }
        // Triangle, die face of one, five-point star, six-point star. Baked at
        // the exact pixel height so the small ones keep their points.
        static UTexture2D* RarityMark(int32 Sides,float High){
            static TMap<int32,TWeakObjectPtr<UTexture2D>> Baked;
            const int32 Quarter=FMath::Max(4,FMath::RoundToInt(High*4));
            auto& Cached=Baked.FindOrAdd(Quarter*8+Sides);
            if(auto* Found=Cached.Get()) return Found;
            const float H=Quarter*.25f,S=H*.92f;
            const int32 Side=FMath::CeilToInt(H*1.4f)+2;
            TArray<Vec,TInlineAllocator<12>> Shape;
            if(Sides!=4){
                const bool Star=Sides>4;
                const int32 Points=Star?2*Sides:Sides;
                const float Outer=Star?S*.68f:
                    S*.91f*FMath::Sqrt(1.f/(Sides*.5f*FMath::Sin(2.f*UE_PI/Sides)));
                const float Inner=Star?Outer*(Sides==5?.42f:.56f):Outer;
                double Top=0,Bottom=0;
                for(int32 K=0;K<Points;++K){
                    const double Angle=2.*UE_DOUBLE_PI*K/Points, R=K%2 && Star?Inner:Outer;
                    const Vec Q(R*FMath::Sin(Angle),-R*FMath::Cos(Angle));
                    Shape.Add(Q);Top=FMath::Min(Top,Q.Y);Bottom=FMath::Max(Bottom,Q.Y);
                }
                for(auto& Q:Shape) Q.Y-=(Top+Bottom)*.5;
            }
            auto Inside=[&](double X,double Y){
                if(Sides==4){
                    const double Half=S*.5,R=S*.22,Hole=S*.17;
                    const double DX=FMath::Max(0.,FMath::Abs(X)-(Half-R)),DY=FMath::Max(0.,FMath::Abs(Y)-(Half-R));
                    return FMath::Abs(X)<=Half && FMath::Abs(Y)<=Half && DX*DX+DY*DY<=R*R && X*X+Y*Y>Hole*Hole;
                }
                bool Filled=false;
                Vec Last=Shape.Last();
                for(const Vec& Q:Shape){
                    if((Y>Q.Y)!=(Y>Last.Y) && X<Q.X+(Y-Q.Y)*(Last.X-Q.X)/(Last.Y-Q.Y)) Filled=!Filled;
                    Last=Q;
                }
                return Filled;
            };
            TArray64<uint8> Data;
            Data.Init(255,int64(Side)*Side*4);
            for(int32 Y=0;Y<Side;++Y) for(int32 X=0;X<Side;++X){
                int32 Hits=0;
                for(int32 J=0;J<4;++J) for(int32 K=0;K<4;++K)
                    Hits+=Inside(X+(J+.5)/4.-Side*.5,Y+(K+.5)/4.-Side*.5);
                Data[(int64(Y)*Side+X)*4+3]=uint8(Hits*255/16);
            }
            auto* Made=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Data);
            Made->Filter=TF_Bilinear;
            Made->AddressX=Made->AddressY=TA_Clamp;
            Made->UpdateResource();
            Cached=Made;
            return Made;
        }
        static Col Faded(Col Tint,float Alpha){Tint.A*=Alpha;return Tint;}
        void DieName(const FString& Name,int32 N,Vec At,float Size,float Max,float Alpha=1.f) {
            if(Alpha<=0.f || Name.IsEmpty()) return;
            const auto& Look=PlateOf(N);
            auto High=[](float S){return FMath::Max(S*.42f,9.5f*FMath::Min(1.f,S/15.f));};
            auto Wide=[&](float S){return float(Pen.Width(Name,S*L.S)/L.S);};
            const float Span=Wide(Size)+2*(High(Size)*1.1f+Size*.36f);
            Size*=FMath::Min(1.f,Max/FMath::Max(1.f,Span));
            // Everything below is in whole viewport pixels.
            const float Px=Size*L.S, Width=Pen.Width(Name,Px);
            const Vec Centre=Pt(At);
            const double Reach=Width*.5+(Size*.36f+High(Size)*.55f)*L.S;
            UTexture2D* Badge=RarityMark(Look.Sides,High(Size)*L.S);
            const double Tile=Badge->GetSizeX();
            const Vec Rule(FMath::RoundToDouble(Centre.X-Width*.5),FMath::RoundToDouble(Centre.Y+Size*.66f*L.S));
            const Vec RuleSize(FMath::RoundToDouble(Width),
                FMath::Max(1.,FMath::RoundToDouble(FMath::Max(1.2f,Size*.07f)*L.S)));
            auto Paint=[&](Vec Shift,Col Tint){
                Pen.Draw(Name,Centre.X+Shift.X,Centre.Y+Shift.Y,Px,Tint);
                for(const double Way:{-1.,1.}){
                    const Vec Corner(FMath::RoundToDouble(Centre.X+Way*Reach-Tile*.5+Shift.X),
                                     FMath::RoundToDouble(Centre.Y-Tile*.5+Shift.Y));
                    C->K2_DrawTexture(Badge,Corner,{Tile,Tile},{0,0},{1,1},Tint);
                }
                C->K2_DrawTexture(nullptr,Rule+Vec(FMath::RoundToDouble(Shift.X),FMath::RoundToDouble(Shift.Y)),
                                  RuleSize,{0,0},{1,1},Tint);
            };
            // No plate and no outline: a soft dark spread, then a contact shadow.
            const double Near=FMath::Max(1.f,FMath::Max(1.6f,Size*.07f)*L.S);
            const double Far=FMath::Max(2.f,FMath::Max(4.f,Size*.2f)*L.S*.7f);
            const Col Dark(.001f,.002f,.003f,Alpha);
            for(int32 K=0;K<8;++K){
                const double A=K*UE_DOUBLE_PI/4.;
                const Vec Way(FMath::Cos(A),FMath::Sin(A));
                Paint(Way*Far,Faded(Dark,.11f));
                Paint(Way*Near,Faded(Dark,.24f));
            }
            Paint({0,FMath::Max(1.f,L.S)},Faded(Dark,.9f));
            Paint({0,0},Faded(Look.Hue,Alpha));
        }
        void Number(int32 N,Vec P,float Size,Col Tint) {Label(FString::FromInt(N),P,Size,Tint);}
        void Ring(Vec At,float Radius,float Fraction,Col Tint,float Width=2) const {
            Vec Point=At-Vec(0,Radius);
            const float F=FMath::Clamp(Fraction,0.f,1.f);
            for(int K=1;K<=36*F;K++){
                const double A=K*UE_DOUBLE_PI/18.;
                const Vec Next=At+Vec(FMath::Sin(A),-FMath::Cos(A))*Radius;
                Line(Point,Next,Tint,Width);Point=Next;
            }
        }
        // Staggered, tapered paths carry an icon from each physical die to its result.
        void Trail(Vec From,Vec To,float Phase,float Bend,Icon Role,Col Tint) const {
            if(Phase<0 || Phase>1.12f) return;
            auto At=[&](float T){
                T=FMath::Clamp(T,0.f,1.f);
                return From+(To-From)*double(T)+Vec(Bend,-36)*double(4*T*(1-T));
            };
            const float Head=Phase*Phase*(2.f-Phase);
            for(int K=1;K<=14;K++){
                const float A=Head-.017f*(15-K), B=A+.017f;
                if(B<0 || A>=1) continue;
                const float Power=K/14.f;
                Line(At(A),At(B),Tint.CopyWithNewOpacity(.08f+.80f*Power),.7f+3.6f*Power);
                if(K%3==1) Mark(Icon::Spark,At(A)+Vec((K%2?1:-1)*6,0),3+6*Power,Paper);
            }
            const Vec Tip=At(Head);
            const float Alpha=1.f-FMath::Clamp((Phase-.98f)/.14f,0.f,1.f);
            Mark(Icon::Halo,Tip,85,Tint.CopyWithNewOpacity(.53f*Alpha));
            Mark(Role,Tip+Vec(1,2),33,Ink.CopyWithNewOpacity(Alpha));
            Mark(Role,Tip,31,Tint.CopyWithNewOpacity(Alpha));
            Mark(Icon::Spark,Tip+Vec(10,-11),17,Paper.CopyWithNewOpacity(Alpha));
        }
        void Burst(Vec O,Col Tone,float T,float Radius) const {
            if(T<0 || T>=1) return;
            const float R=Radius*(1-(1-T)*(1-T)),Fade=1-T;
            Mark(Icon::Halo,O,Radius*2.4f,Tone.CopyWithNewOpacity(.57f*Fade));
            for(int I=0;I<10;I++){
                const double Angle=(2.*I+.3)*UE_DOUBLE_PI/10;
                const Vec D(FMath::Cos(Angle),FMath::Sin(Angle));
                const Vec End=O+D*R*(I%2?.8:1.);
                Line(End-D*12*Fade,End,Tone.CopyWithNewOpacity(Fade),1.6f*Fade);
                Mark(Icon::Spark,End,12*Fade,Paper.CopyWithNewOpacity(Fade));
            }
        }
    };
}
