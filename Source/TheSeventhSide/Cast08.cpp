// 8 抄命人. Washed-out cotton gloves, over-sleeves, ink worked into the fingers
// of the writing hand; an inkwell and quill at the left. Writes a line, shakes
// out a cramped wrist, fans the page dry.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Copyist
{
using namespace Curls;

constexpr double PenX=20.4, PenY=20.6, PageX=20.2, PageY=13.4;

void Things(FSet& S,const FHandKit&)
{
    // The page being copied onto, ruled with what is already there.
    S.On(TEXT("SetPaper")).Box({PageX,-PageY,-.96},{6.4,7.6,.06},FRotator(0,-7,0),.01);
    S.On(TEXT("CastInk"));
    for(int32 I=0;I<5;++I)
        S.Box({PageX+2.-I*.9,-PageY-.3+.2*FMath::Sin(I*2.2),-.925},{.11,4.6-(I==4?2.4:.3*(I%2)),.012},FRotator(0,-7,0),0);
}

void Pen(FSet& S,FSet&)
{
    S.On(TEXT("SetOldOak")).Box({0,0,0},{4.6,.3,.3},FRotator::ZeroRotator,.1);
    S.On(TEXT("Brass")).Box({2.6,0,0},{.7,.24,.22},FRotator::ZeroRotator,.06);
    S.On(TEXT("CastInk")).Box({3.15,0,0},{.5,.12,.08},FRotator::ZeroRotator,.01);
}

FGesture Sign(int32 Which,int32 Variant,const FHandKit& Kit)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    const FVector Rest_(PenX,PenY,Kit.Token[1].At.Z);
    switch(Which){
    case 0:{
        // 蘸墨写字: dips, writes a few strokes, lays the pen back.
        G.Side=0;
        M={{.55f,A::Pinch,Rest_+FVector(0,0,2.4),16,-22,20,Pinch,.3f,1.4f},{.8f,A::Pinch,Rest_,16,-26,20,Pinch,.3f},
           {1.3f,A::Prop,{1.4,-1.4,9.4},20,-24,26,Pinch,.3f,2.f},{1.5f,A::Prop,{1.2,-1.,8.},20,-28,26,Pinch,.3f},
           {1.7f,A::Prop,{1.4,-1.4,9.6},20,-22,26,Pinch,.3f}};
        const FVector2D Stroke[]={{1.2,2.},{.6,.8},{1.3,0},{.5,-1.},{1.,-1.9},{.2,-2.4}};
        M.Add({2.2f,A::Pinch,{PageX+1.2,PageY+2.4,1.4},18,-24,22,Pinch,.3f,1.4f});
        for(int32 K=0;K<6;++K)
            M.Add({2.4f+K*.18f,A::Pinch,{PageX+Stroke[K].X-.6,PageY+Stroke[K].Y,K%2?.5:.2},18,-26,22,Pinch,.3f});
        M.Add({3.75f,A::Pinch,Rest_+FVector(0,0,2.),16,-22,20,Pinch,.3f,1.4f});
        M.Add({3.95f,A::Pinch,Rest_,16,-26,20,Pinch,.3f});
        M.Add({4.15f,A::Pinch,Rest_+FVector(0,0,2.4),18,-16,20,Soft,.3f});
        M.Add(Home(4.9f));
        O={Home(1.f,{-1.,0,0},8,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.8f,{-1.,0,0},8,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(4.6f)};
        G.Holds={{1,0,.8f,3.95f}};
        G.Length=5.f; G.Lag=.5f; G.Stiff=1.4f;
        break;
    }
    case 1:{
        // 甩手腕: the writing arm held up and shaken loose.
        G.Side=0;
        const FVector Up(20.4,17.,7.4);
        M={{.6f,A::Table,Up,24,10,30,Soft,.6f,1.2f}};
        for(int32 K=0;K<6;++K)
            M.Add({.8f+K*.17f,A::Table,Up+FVector(0,0,K%2?.5:-.5),K%2?36.f:12.f,K%2?20.f:-2.f,K%2?52.f:12.f,
                K%2?Easy:Curls::Half,.7f});
        M.Add({2.05f,A::Table,Up,24,10,34,Open,.8f});
        M.Add({2.4f,A::Table,Up+FVector(0,0,-1.),24,4,34,Fist,.3f});
        M.Add(Home(3.2f));
        O={Home(.9f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.6f)};
        G.Length=3.3f; G.Lag=1.2f; G.Stiff=1.8f;
        break;
    }
    case 2:{
        // 扇干纸面: a flat hand beats the air over the page.
        G.Side=0;
        M={{.6f,A::Table,{PageX+1.,PageY+4.4,5.4},14,8,30,Flat,.7f,1.4f}};
        for(int32 K=0;K<7;++K)
            M.Add({.82f+K*.19f,A::Table,{PageX+1.,PageY+4.4,K%2?6.4:4.8},14,K%2?24.f:-10.f,30,Flat,.7f});
        M.Add({2.4f,A::Table,{PageX+1.,PageY+4.4,5.2},14,6,28,Soft,.5f});
        M.Add(Home(3.2f));
        O={Home(.9f,{-.8,0,0},6,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.6f)};
        G.Length=3.3f; G.Lag=.5f; G.Stiff=1.8f;
        break;
    }
    default:
        G.Side=0;
        if(!Variant){
            // 照抄: the same stroke, twice over.
            M={{.18f,A::Pinch,Rest_+FVector(0,-2.,2.4),16,-22,20,Pinch,.3f}};
            for(int32 K=0;K<2;++K){
                M.Add({.34f+K*.26f,A::Pinch,{PageX+.9-K*1.1,PageY+2.6,.4},18,-26,22,Pinch,.3f,1.2f});
                M.Add({.48f+K*.26f,A::Pinch,{PageX+.9-K*1.1,PageY-1.4,.4},18,-26,22,Pinch,.3f});
            }
            M.Add(Home(1.5f));
            G.Length=1.6f; G.Stiff=2.6f;
        }else{
            // 笔尖断了: the stroke stops dead and the hand is shaken out.
            M={{.18f,A::Pinch,{PageX+.6,PageY+2.4,1.6},18,-24,22,Pinch,.3f},{.32f,A::Pinch,{PageX+.6,PageY+1.2,.1},18,-30,22,Pinch,.2f},
               {.44f,A::Table,{20.4,15.,7.8},6,18,8,Open,1.f},{.56f,A::Table,{20.4,15.4,6.4},34,-2,50,Curls::Half,.6f},
               {.68f,A::Table,{20.4,14.8,7.8},8,18,8,Open,1.f},{.8f,A::Table,{20.4,15.4,6.6},32,0,46,Curls::Half,.6f},Home(1.5f)};
            O={Home(.5f,{0,0,0},-6,4,0,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),Home(1.3f)};
            G.Nudges={{1,.34f,1.5f,{PageX-1.4,-(PageY-1.),-.8},FRotator::ZeroRotator,0,true}};
            G.Taps={.32f};
            G.Length=1.6f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit08()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss08_body"); K.Arm=TEXT("SK_Boss08_arm"); K.Hand=TEXT("SK_Boss08_hand");
    K.Scale=.88f; K.Tempo=1.f; K.Girth=1.f;
    K.Snap=1.f; K.Calm=1.05f; K.GapLo=.3f; K.GapHi=1.2f; K.Flick=1.1f; K.Restless=4;
    // A greyed unbleached cotton: paler than any skin would be at this table.
    Cast(K,TEXT("WornCotton"),TEXT("Cloth"),0xa9ad9e,30,40,TEXT("Weave"),.9f,.92f,0,.5f);
    Cast(K,TEXT("Ink"),TEXT("Cloth"),0x232d48,30,40,TEXT("Weave"),.8f,.7f,0,.2f);
    Cast(K,TEXT("Oversleeve"),TEXT("Cloth"),0x364346,.4f,.4f,TEXT("Weave"),1,.85f);
    Cast(K,TEXT("WriterCloth"),TEXT("Cloth"),0x575e56,.3f,.3f,TEXT("Wool"),1,.95f);
    Hard(K,TEXT("InkBottle"),0x24404c,.2f);
    Cast(K,TEXT("Flax"),TEXT("Cloth"),0xbd9a68,2,2);
    Cast(K,TEXT("Quill"),TEXT("Cloth"),0xd6c7a4,1,1,TEXT("Weave"),.6f,.8f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.48f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.4f);
    // Only the writing hand is stained.
    K.Other=K.Ink;
    for(auto& Dye:K.Other) if(FCString::Strcmp(Dye.Slot,TEXT("Ink"))==0) Dye.Tint=DiceTable::Ink(0xa9ad9e);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("蘸墨写字"); K.Names[1]=TEXT("甩手腕"); K.Names[2]=TEXT("扇干纸面"); K.Names[3]=TEXT("照抄");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,3); Often(EFidget::Count,3); Often(EFidget::Drum,2); Often(EFidget::Trace,2); Often(EFidget::Lean,1);
    K.Rest[0]={{20.8,19,0},9,7,13,{.32f,.32f,.18f,.10f,-.06f},.40f};
    K.Rest[1]={{20.8,21.8,0},1,4,24,{.38f,.36f,.26f,.16f,-.06f},.40f};
    Model(K,TEXT("SM_Boss08_inkwell"),{16.64,-25.4,-1.01});
    auto& P=K.Token[1];
    P.Build=Copyist::Pen;
    P.At={Copyist::PenX,-Copyist::PenY,-.86};
    P.Lie=FRotator(0,-68,0);
    P.bUpright=true;
    P.Held=FRotator(-48,-40,0);
    P.Grip={0,.6,0};
    P.Jitter=0;
    K.Still=Copyist::Things;
    K.Sign=Copyist::Sign;
    return K;
}
}
