// 10 无字神. White cotton and a white sleeve, and a short rubber eraser. Moves
// little: rubs at something on the wood nobody else can see, brushes the
// crumbs into one place, sets the rubber straight.
#include "RivalHandKit.h"

namespace DiceTable
{
namespace Blank
{
using namespace Curls;

FGesture Sign(int32 Which,int32 Variant,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:{
        // 擦掉: short strokes on bare wood, then the rubber put back.
        G.Side=1;
        M={{.9f,A::Die,{0,0,3.2},16,-22,30,Pinch,.3f,1.6f},{1.2f,A::Die,{0,0,.9},16,-26,30,Pinch,.3f}};
        for(int32 K=0;K<6;++K)
            M.Add({1.65f+K*.24f,A::Pinch,{18.8+(K%2?-.5:.6),6.2+(K%2?2.2:-1.2),.4},18,-26,30,Pinch,.3f});
        M.Add({3.4f,A::Die,{0,0,.9},16,-26,30,Pinch,.3f,2.f});
        M.Add({3.75f,A::Die,{0,0,3.4},18,-16,26,Soft,.3f});
        M.Add(Home(4.7f));
        O={Home(1.2f,{-.4,0,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.6f,{-.4,0,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(4.5f)};
        G.Holds={{0,0,1.2f,3.4f}};
        G.Length=4.8f; G.Lag=.5f; G.Stiff=1.1f;
        break;
    }
    case 1:
        // 拢碎屑: the edge of the hand draws the crumbs in, twice.
        G.Side=0;
        M={{.8f,A::Table,{20.2,12.,3.4},18,0,72,Flat,.3f,1.4f},{1.1f,A::Table,{20.,12.4,1.6},18,-4,74,Flat,.3f},
           {1.75f,A::Table,{19.6,7.6,1.6},24,-4,70,Soft,.3f},{2.15f,A::Table,{19.8,10.,3.6},20,0,66,Soft,.3f},
           {2.45f,A::Table,{20.,11.6,1.6},18,-4,74,Flat,.3f},{3.f,A::Table,{19.6,7.8,1.6},24,-4,70,Soft,.3f},Home(3.9f)};
        O={Home(1.f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.2f)};
        G.Length=4.f; G.Lag=.5f; G.Stiff=1.f;
        break;
    case 2:
        // 摆正: the rubber lies askew; finger and thumb square it.
        G.Side=1;
        M={{.9f,A::Die,{0,0,3.2},16,-22,30,Pinch,.3f,1.6f},{1.2f,A::Die,{0,0,.9},16,-26,30,Pinch,.3f},
           {1.6f,A::Die,{0,0,2.},28,-24,30,Pinch,.3f},{2.f,A::Die,{0,0,.9},8,-26,30,Pinch,.3f},
           {2.4f,A::Die,{0,0,.9},16,-26,30,Pinch,.3f},{2.75f,A::Die,{0,0,3.6},18,-16,26,Soft,.3f},Home(3.7f)};
        O={Home(1.f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.f)};
        G.Nudges={{0,0,1.5f,FVector::ZeroVector,FRotator(0,22,0)}};
        G.Length=3.8f; G.Lag=.5f; G.Stiff=1.1f;
        break;
    default:
        if(!Variant){
            // 一抹: the side of the hand goes straight across.
            G.Side=0;
            M={{.22f,A::Table,{19.8,14.,2.8},18,0,80,Flat,.2f,1.f},{.52f,A::Table,{19.4,4.,1.4},30,-4,80,Flat,.2f},
               {.86f,A::Table,{19.4,3.8,1.6},30,-4,76,Flat,.2f},Home(1.5f)};
            G.Length=1.6f; G.Stiff=2.6f;
        }else{
            // 橡皮滚走: the fingers close where it was.
            G.Side=1;
            M={{.28f,A::Pinch,{18.,.4,2.4},16,-22,30,Open,.5f,1.4f},{.46f,A::Pinch,{17.8,.3,.8},16,-28,30,Pinch,.3f},
               {.72f,A::Pinch,{18.,.4,3.6},6,-8,36,Open,.8f},{.95f,A::Pinch,{18.4,1.,3.4},10,-10,36,Open,.8f},Home(1.6f)};
            O={Home(.5f,{0,0,1.2},-6,4,0,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),Home(1.4f)};
            G.Nudges={{0,.3f,1.5f,{.6,-5.2,0},FRotator(0,70,180)}};
            G.Length=1.7f; G.Stiff=2.2f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit10()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss10_body"); K.Arm=TEXT("SK_Boss10_arm"); K.Hand=TEXT("SK_Boss10_hand");
    K.Scale=.86f; K.Tempo=1.08f; K.Girth=1.02f;
    K.Snap=.7f; K.Calm=1.4f; K.GapLo=.9f; K.GapHi=1.8f; K.Flick=.35f; K.Restless=1;
    K.Clear=4.6f;
    Cast(K,TEXT("WhiteCotton"),TEXT("Cloth"),0xcfccc2,30,40,TEXT("Weave"),.9f,.95f,0,.45f);
    Cast(K,TEXT("WhiteCottonWear"),TEXT("Cloth"),0xdad7cd,30,40,TEXT("Weave"),.5f,.85f,0,.3f);
    Cast(K,TEXT("RiceSilk"),TEXT("Cloth"),0xbfbdb2,.5f,.5f,TEXT("Weave"),.8f,.8f);
    Cast(K,TEXT("Alabaster"),TEXT("Cloth"),0xa4a39d,.3f,.3f,TEXT("Wool"),1,.92f);
    Cast(K,TEXT("Eraser"),TEXT("Cloth"),0xc8a890,2,2,TEXT("Weave"),.4f,.92f,0,.2f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("擦掉看不见的"); K.Names[1]=TEXT("拢碎屑"); K.Names[2]=TEXT("摆正橡皮"); K.Names[3]=TEXT("一抹");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,5); Often(EFidget::Lean,1); Often(EFidget::Clasp,2);
    K.Rest[0]={{21.6,21.3,0},12,6,21,{.38f,.38f,.22f,.10f,-.28f},.35f};
    K.Rest[1]={{20.8,22.1,0},4,2,30,{.38f,.38f,.16f,.02f,-.22f},.35f};
    Model(K,TEXT("SM_Boss10_eraser"),{17.63,.02,-1.01});
    K.Sign=Blank::Sign;
    return K;
}
}
