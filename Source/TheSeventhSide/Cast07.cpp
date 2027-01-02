// 7 收税官. Black kid gloves with rust piping and wide velvet cuffs, abacus
// beads for links, a stack of coin at the far left. Never idle with money:
// walks a coin over the knuckles, squares the stack, rubs finger and thumb.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Collector
{
using namespace Curls;

void Coin(FSet& S,FSet&)
{
    S.On(TEXT("OldBrass")).Disk({0,0,0},1.05,.2,24);
    S.On(TEXT("Bronze")).Disk({0,0,.11},.62,.05,6);
    S.Disk({0,0,-.11},.62,.05,6);
}

FGesture Sign(int32 Which,int32 Variant,const FHandKit& Kit)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    const FVector Stray(Kit.Token[1].At.X,-Kit.Token[1].At.Y,Kit.Token[1].At.Z);
    switch(Which){
    case 0:{
        // 硬币过指节: a coin tumbles along the backs of the fingers and back.
        G.Side=1;
        M={{.65f,A::Table,{19.6,14.5,5.4},26,6,10,{{.2f,.25f,.2f,.25f,.3f}},.6f,1.4f}};
        for(int32 K=0;K<7;++K){
            FCurls Wave={{.25f,.2f,.2f,.2f,.2f}};
            Wave.C[1+(K<4?K%4:6-K)]=.62f;
            M.Add({.95f+K*.36f,A::Table,{19.6,14.5,5.4},26,6,10,Wave,.6f});
        }
        M.Add({3.5f,A::Table,{19.6,14.5,5.2},26,4,14,Curls::Half,.5f});
        M.Add(Home(4.3f));
        O={Home(1.f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.6f)};
        G.Holds={{2,0,.7f,3.5f,1440}};
        G.Length=4.4f; G.Lag=.6f; G.Stiff=1.1f;
        break;
    }
    case 1:
        // 摞齐: pats the sides of the stack and taps the top down.
        G.Side=0;
        M={{.7f,A::Die,{0,0,6.},18,-22,40,Open,.5f,1.6f},{.98f,A::Die,{0,.3,2.4},18,-28,48,Grip,.2f},
           {1.3f,A::Die,{0,-.5,2.4},12,-28,48,Pinch,.2f},{1.6f,A::Die,{0,.4,2.4},22,-28,48,Grip,.2f},
           {1.95f,A::Die,{0,0,5.6},18,-22,40,Finger,.3f},{2.15f,A::Die,{0,0,3.8},18,-26,40,Finger,.3f},
           {2.35f,A::Die,{0,0,5.4},18,-22,40,Finger,.3f},{2.55f,A::Die,{0,0,3.8},18,-26,40,Finger,.3f},
           {2.85f,A::Die,{0,0,6.},18,-18,34,Soft,.4f},Home(3.8f)};
        O={Home(1.f,{-.3,-.3,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.4f)};
        G.Nudges={{0,1.f,1.5f,{0,.25,0},FRotator(0,16,0)},{0,1.5f,2.f,{0,-.2,0},FRotator(0,-8,0)}};
        G.Taps={2.15f,2.55f};
        G.Length=3.9f; G.Lag=.6f; G.Stiff=1.3f;
        break;
    case 2:{
        // 捻手指: finger and thumb working, waiting to be paid.
        G.Side=1;
        const FVector Up(19.8,17.,6.4);
        M={{.6f,A::Table,Up,26,10,70,{{.55f,.5f,.35f,.4f,.45f}},.4f,1.2f}};
        for(int32 K=0;K<7;++K)
            M.Add({.82f+K*.2f,A::Table,Up,26,10,70,K%2?FCurls{{.75f,.62f,.4f,.45f,.5f}}:FCurls{{.35f,.42f,.35f,.4f,.45f}},.4f});
        M.Add({2.55f,A::Table,Up,26,10,66,Open,.6f});
        M.Add(Home(3.3f));
        O={Home(.9f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.8f)};
        G.Length=3.4f; G.Lag=.4f; G.Stiff=1.4f;
        break;
    }
    default:
        G.Side=0;
        if(!Variant){
            // 抽税: one coin drawn back to its own side of the table.
            M={{.2f,A::Tip,{Stray.X-.2,Stray.Y,Stray.Z+1.4},48,-22,20,Finger,.3f,1.2f},
               {.32f,A::Tip,{Stray.X-.4,Stray.Y,Stray.Z+.5},48,-24,20,Finger,.3f},
               {.74f,A::Tip,{Stray.X+3.6,Stray.Y,Stray.Z+.5},48,-24,20,Finger,.3f},
               {.92f,A::Tip,{Stray.X+3.6,Stray.Y,Stray.Z+2.4},44,-14,24,Soft,.3f},Home(1.5f)};
            G.Nudges={{1,.32f,2.f,{Kit.Token[1].At.X+4.,Kit.Token[1].At.Y,Kit.Token[1].At.Z},FRotator::ZeroRotator,0,true}};
            G.Taps={.74f};
            G.Length=1.6f; G.Stiff=2.2f;
        }else{
            // 撒了: the side of the hand catches the stack.
            M={{.18f,A::Die,{.6,-.6,4.4},12,-18,60,Curls::Half,.5f},{.34f,A::Die,{-.4,.8,3.4},22,-22,64,Curls::Half,.5f},
               {.5f,A::Die,{1.8,-3.2,7.6},-4,12,40,Open,1.f},{.9f,A::Die,{1.9,-3.4,7.8},-6,14,42,Open,1.f},Home(1.6f)};
            O={Home(.35f,{0,0,1.6},-8,8,30,{{-.4f,-.5f,-.5f,-.5f,-.5f}}),Home(.9f,{0,0,1.4},-8,8,30,{{-.3f,-.4f,-.4f,-.4f,-.4f}}),Home(1.5f)};
            G.Nudges={{0,.32f,1.4f,{.5,-.8,.2},FRotator(0,20,17)},{1,.34f,1.4f,{3.4,2.6,0},FRotator(0,140,0)}};
            G.Length=1.7f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit07()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss07_body"); K.Arm=TEXT("SK_Boss07_arm"); K.Hand=TEXT("SK_Boss07_hand");
    K.Scale=.88f; K.Tempo=.96f; K.Girth=.96f;
    K.Clear=11.f;
    K.Snap=1.05f; K.Calm=1.f; K.GapLo=.3f; K.GapHi=1.15f; K.Flick=1.2f; K.Restless=4;
    // Glossed black with a pale welt along every seam: the outline carries it.
    Cast(K,TEXT("TaxKid"),TEXT("Hide"),0x332f3c,13,20,TEXT("Grain"),.8f,.36f);
    Cast(K,TEXT("TaxKidWear"),TEXT("Hide"),0x4a4452,13,20,TEXT("Grain"),.6f,.28f);
    Cast(K,TEXT("TaxWelt"),TEXT("Hide"),0xa87e62,4,8,TEXT("Grain"),.6f,.5f);
    Cast(K,TEXT("TaxVelvet"),TEXT("Cloth"),0x7a4254,.5f,.5f,TEXT("Wool"),.7f,.9f,0,1.f);
    Cast(K,TEXT("TaxSerge"),TEXT("Cloth"),0x392d3b,.3f,.3f,TEXT("Weave"),1,.9f);
    Hard(K,TEXT("Abacus"),0xa8522f,.35f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.45f);
    Metal(K,TEXT("OldBrass"),0xc89c54,.55f,.6f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("硬币过指节"); K.Names[1]=TEXT("把硬币摞齐"); K.Names[2]=TEXT("捻手指"); K.Names[3]=TEXT("拨走一枚");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,2); Often(EFidget::Drum,3); Often(EFidget::Count,3); Often(EFidget::Lean,1);
    K.Rest[0]={{21.4,20.2,0},10,3,27,{.38f,.36f,.16f,.02f,-.16f},.40f};
    K.Rest[1]={{20.8,22.4,0},2,10,5,{.26f,.36f,.24f,.18f,.18f},.40f};
    Model(K,TEXT("SM_Boss07_coins"),{16.2,-24.8,-1.01});
    const FVector Coins[]={{17.4,-20.4,-.9},{18.4,19.6,-.9}};
    for(int32 I=0;I<2;++I){
        auto& T=K.Token[1+I];
        T.Build=Collector::Coin;
        T.At=Coins[I];
        T.bUpright=true;
        T.Jitter=0;
    }
    K.Token[2].bKnuckle=true;
    K.Sign=Collector::Sign;
    return K;
}
}
