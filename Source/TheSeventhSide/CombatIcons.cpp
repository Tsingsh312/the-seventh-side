#include "CombatIcons.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace DiceTable
{
namespace Ink
{
    // Alpha masks, independent of the installed font. The last ten tiles are
    // six pip faces and four versions of a bevel-free circular corner.
    constexpr int32 Side=160, Cols=8, Rows=4, FirstFace=int32(ECombatIcon::Count);
    constexpr int32 FirstCorner=FirstFace+6;
    constexpr float CornerScale[]={4,9,16,70};
    static_assert(FirstCorner+UE_ARRAY_COUNT(CornerScale)==Cols*Rows);
    static TWeakObjectPtr<UTexture2D> Sheet;
    // A breaking wave. Rasterized once at atlas creation.
    static bool Crest(float X,float Y){
        static constexpr float Shape[][2]={
            {.9f,17.8f},{3.4f,16},{5.6f,13.1f},{8.2f,7.8f},{10.2f,5.35f},{12.2f,4.05f},
            {14.8f,3.35f},{17.2f,3.6f},{19.6f,4.9f},{21.1f,6.4f},{22.2f,8.45f},
            {22.35f,10.6f},{20.45f,8.75f},{19.1f,8.15f},{19.3f,10.2f},{17.3f,9.35f},
            {15.6f,9.5f},{14.4f,10.5f},{13.8f,12.15f},{14.2f,13.8f},{15.8f,15.5f},
            {18,16.6f},{22.9f,17.6f},{20.4f,18.35f},{17.95f,18.55f},{14.9f,18.2f},
            {12.2f,17.1f},{10.75f,16.15f},{9.4f,14.4f},{8.6f,15.65f},{7.25f,16.8f},
            {4.9f,17.9f},{2.2f,18.2f}
        };
        bool Filled=false;
        const float* Prev=Shape[UE_ARRAY_COUNT(Shape)-1];
        for(const auto& P:Shape){
            if((Y>P[1])!=(Y>Prev[1]) && X<P[0]+(Y-P[1])*(Prev[0]-P[0])/(Prev[1]-P[1]))
                Filled=!Filled;
            Prev=P;
        }
        return Filled;
    }
    float Coverage(int32 Tile,float X,float Y){
        using I=ECombatIcon;
        const auto Icon=I(Tile);
        const float U=X-12, V=Y-12, A=FMath::Abs(U), B=FMath::Abs(V);
        if(Tile>=FirstCorner){
            const float Distance=9.f-FMath::Sqrt(U*U+V*V);
            return FMath::Clamp(.5f+Distance*CornerScale[Tile-FirstCorner]/9.f,0.f,1.f);
        }
        auto Disk=[&](float C,float D,float R){return (X-C)*(X-C)+(Y-D)*(Y-D)<=R*R;};
        auto Box=[&](float L,float T,float R,float D){return L<=X && X<=R && T<=Y && Y<=D;};
        auto Edge=[&](float L,float T,float R,float D,float W){
            const float DX=R-L,DY=D-T;
            const float K=FMath::Clamp(((X-L)*DX+(Y-T)*DY)/(DX*DX+DY*DY),0.f,1.f);
            return Disk(L+K*DX,T+K*DY,W*.5f);
        };
        const bool Plate=A<10.9f && B<10.9f && (A<8 || B<8 || Disk(U<0?4:20,V<0?4:20,2.9f));
        if(Tile>=FirstFace || Icon==I::Die){
            const int32 N=Tile>=FirstFace?Tile-FirstFace+1:5;
            if(!Plate) return 0;
            const bool Dot=((N&1) && Disk(12,12,N==1?3.3f:2.1f)) ||
                (N>=2 && (Disk(6.2f,6.2f,2.1f)||Disk(17.8f,17.8f,2.1f))) ||
                (N>=4 && (Disk(17.8f,6.2f,2.1f)||Disk(6.2f,17.8f,2.1f))) ||
                (N==6 && (Disk(6.2f,12,2.1f)||Disk(17.8f,12,2.1f)));
            return !Dot;
        }
        switch(Icon){
        case I::Beacon:{
            // Lantern, roof, balcony and striped masonry. The two beams fade outward.
            if(A>4.3f && A<11 && FMath::Abs(Y-7.25f)<.45f+.22f*(A-3))
                return 1.f-.058f*(A-4);
            if(Disk(12,1.85f,.83f) || (A<4.85f && Y>=2+.67f*A && Y<5.25f) ||
               Box(8.35f,5,9.8f,9.65f) || Box(14.2f,5,15.65f,9.65f) ||
               Disk(12,7.25f,1.3f) || Box(7,9.35f,17,10.85f)) return 1;
            if(Y>=10.8f && Y<=20.1f && A<=3.2f+.21f*(Y-10.8f)){
                const float Stripe=Y+U*.52f;
                if(Stripe>12.85f && Stripe<15.1f) return 0;
                if(Disk(12,18.85f,1.22f) || Box(10.78f,18.85f,13.22f,21)) return 0;
                return U<1.65f?1.f:.67f;
            }
            return Edge(5.4f,21.6f,18.6f,21.6f,1.9f);
        }
        case I::Wave:{
            if(Disk(5.4f,5.1f,1.05f) || Disk(8.35f,2.9f,.75f) || Disk(3.1f,9.3f,.77f) ||
               Disk(19.25f,13.15f,1.08f)) return 1;
            if(Crest(X,Y)){
                if(X<15.8f && Y<12 && Disk(16,12,6) && !Disk(16,12,4.85f)) return 0;
                return X<12.8f && Y>12?.77f:1.f;
            }
            // The lower curl flows under the crest.
            if(X>2 && X<21.8f){
                const float T=FMath::Abs(X-9.7f);
                const float WaveY=17.2f+FMath::Min(3.6f,.53f*T);
                if(Y>WaveY && Y<WaveY+2.9f-.20f*T) return .86f;
            }
            return 0;
        }
        case I::Plate: return Plate;
        case I::Sword:{
            // Diagonal, double-edged blade with a split fuller, guard and pommel.
            const float T=(X-Y)*.7071f, W=FMath::Abs((X+Y-24)*.7071f);
            const bool Blade=T> -4.5f && W<2.8f && T+W*1.85f<15;
            if(Blade && X+Y>24.25f) return .64f;
            return Blade || Edge(4.4f,11.1f,12.9f,19.6f,2.7f) ||
                Edge(3.4f,20.6f,8.7f,15.3f,2.9f) || Disk(3.3f,20.7f,2.08f);
        }
        case I::Shield:{
            if(Y<1.4f+A*.32f || A>9.5f || Y>22.8f-.55f*A-.066f*A*A) return 0;
            if(Y<4.5f+A*.32f || A>6.5f || Y>19.2f-.62f*A-.075f*A*A) return 1;
            return U<0?.68f:.2f;
        }
        case I::Heart:
            return (Disk(7.25f,8.5f,6.02f) || Disk(16.75f,8.5f,6.02f) ||
                (Y>=9 && A<10.5f && A+Y<22.2f)) && !Edge(4.6f,8,6.6f,5.9f,1.6f);
        case I::Hold:
        case I::Release:{
            const bool Open=Icon==I::Release;
            const float H=Open?6.8f:8;
            const bool Loop=(Y<=H && Disk(12,H,6.65f) && !Disk(12,H,3.8f)) ||
                Box(5.35f,H,8.2f,12) || (!Open && Box(15.8f,H,18.65f,12));
            return Loop || (Box(3.6f,10.4f,20.4f,21.7f) && !Disk(12,15,2.05f) && !Box(10.9f,15,13.1f,19));
        }
        case I::Back:return Edge(3,12,21,12,2.9f)||Edge(3,12,11,4,3)||Edge(3,12,11,20,3);
        case I::Reroll:case I::Rotate:{
            const bool Rim=Disk(12,12,10.1f) && !Disk(12,12,7.2f) && (A<7.2f || (V<0?U<0:U>0));
            return Rim || (Y>2 && Y<10 && X<22 && X>12+10-Y) ||
                (Y<22 && Y>14 && X>2 && X<12-(Y-14)) || (Icon==I::Reroll && Disk(12,12,2.3f));
        }
        case I::Bag:
            return (Y>1.9f && Y<6 && A<8-Y*.55f) || (A<5 && Y>=7 && Y<=9) ||
                ((Disk(12,16.2f,9.4f) || (A<Y-5 && Y>9)) && Y<21.8f && Y>10 && A<9.4f && A+Y<29 && !Disk(12,16,2.05f));
        case I::Close:return Edge(5,5,19,19,3)||Edge(5,19,19,5,3);
        case I::Check:return Edge(3,12,9.5f,18.3f,3.7f)||Edge(9.5f,18.3f,21,5.7f,3.7f);
        case I::MouseLeft:case I::MouseRight:{
            const bool In=Box(4,9,20,15)||Disk(12,9,8)||Disk(12,15,8);
            const bool Cut=Box(6,9,18,15)||Disk(12,9,6)||Disk(12,15,6);
            return In && (!Cut || (Y<10.8f && (Icon==I::MouseLeft ? U<-.7f:U>.7f)));
        }
        case I::Spark: return A+B+1.06f*A*B<11.9f;
        case I::Skull:
            return (Disk(12,10,9.5f)||Box(6.6f,13,17.4f,21)) && !Disk(8,11,2.5f) && !Disk(16,11,2.5f) &&
                !(Y>18 && A>1 && A<2.7f);
        case I::Lens:return (Disk(10,10,8)&&!Disk(10,10,5.5f))||Edge(15.6f,15.6f,21,21,3.2f);
        case I::Flame:return Y>1 && Y<23 && A<FMath::Min(.38f*Y,(23-Y)*1.2f);
        case I::Halo:{
            const float K=FMath::Max(0.f,1-(A*A+B*B)/144.f);
            return K*K*K;
        }
        default:return 0;
        }
    }
    void Draw(UCanvas* C,int32 Id,float X,float Y,float Size,FLinearColor Color,float Angle){
        Color.A*=HudOpacity;
        if(Color.A<=.001f || Size<.5f) return;
        C->K2_DrawTexture(CombatIcons(),{X-Size*.5f,Y-Size*.5f},{Size,Size},
            {double(Id%Cols)/Cols,double(Id/Cols)/Rows},{1./Cols,1./Rows},Color,BLEND_Translucent,Angle);
    }
}
UTexture2D* CombatIcons(){
    using namespace Ink;
    if(auto* SheetTexture=Sheet.Get()) return SheetTexture;
    constexpr int W=Cols*Side,H=Rows*Side;
    TArray64<uint8> Data;
    Data.Init(255,W*H*4);
    for(int32 Y=0;Y<H;Y++) for(int32 X=0;X<W;X++){
        float Opacity=0;
        const int32 Tile=X/Side+Cols*(Y/Side);
        for(float J:{.25f,.75f})for(float K:{.25f,.75f})
            Opacity+=Coverage(Tile,24*(X%Side+J)/Side,24*(Y%Side+K)/Side);
        Data[(X+Y*W)*4+3]=uint8(Opacity*63.75f+.5f);
    }
    auto* Atlas=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Data);
    Atlas->Filter=TF_Bilinear;
    Atlas->UpdateResource();
    Sheet=Atlas;
    return Atlas;
}
void CombatIcon(UCanvas* C,ECombatIcon Icon,float X,float Y,float Size,FLinearColor Tint,float Angle){
    Ink::Draw(C,int32(Icon),X,Y,Size,Tint,Angle);
}
void FaceIcon(UCanvas* C,int32 Value,float X,float Y,float Size,FLinearColor Tint){
    if(Value>=1 && Value<=6) Ink::Draw(C,Ink::FirstFace+Value-1,X,Y,Size,Tint,0);
}
void SoftRect(UCanvas* Canvas,FVector2D Center,float Width,float Height,float Radius,FLinearColor Color){
    using namespace Ink;
    Color.A*=HudOpacity;
    if(!Canvas || Width<=0 || Height<=0 || Color.A<=0) return;
    const FVector2D Half(Width*.5,Height*.5);
    const float R=FMath::Min(Radius,.5f*FMath::Min(Width,Height));
    if(R<.75f){
        Canvas->K2_DrawTexture(nullptr,Center-Half,{Width,Height},{0,0},{1,1},Color);
        return;
    }
    // Match the distance-field fringe to screen size. Each tile has a
    // radius of 3/8 of a tile with transparent padding beyond the contour.
    const int32 Tile=FirstCorner+(R<6?0:R<12?1:R<30?2:3);
    constexpr double Extent=30./64;
    const double U=Tile%Cols+.5,V=Tile/Cols+.5;
    const double Pad=.25*R;
    const FVector2D LT=Center-Half, RB=Center+Half;
    const double X[]={LT.X-Pad,LT.X+R,RB.X-R,RB.X+Pad};
    const double Y[]={LT.Y-Pad,LT.Y+R,RB.Y-R,RB.Y+Pad};
    const double S[]={U-Extent,U,U,U+Extent},T[]={V-Extent,V,V,V+Extent};
    UTexture2D* Atlas=CombatIcons();
    // Adjacent quads share exact edges, so translucent fills never overlap.
    for(int32 J=0;J<3;J++)for(int32 I=0;I<3;I++){
        if(X[I+1]<=X[I] || Y[J+1]<=Y[J]) continue;
        Canvas->K2_DrawTexture(Atlas,{X[I],Y[J]},{X[I+1]-X[I],Y[J+1]-Y[J]},
            {S[I]/Cols,T[J]/Rows},{(S[I+1]-S[I])/Cols,(T[J+1]-T[J])/Rows},Color);
    }
}
}
