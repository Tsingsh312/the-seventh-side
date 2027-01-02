// 4 鸣钟人. Thick wine-red hide with pale saddle stitching, flannel wound round
// the palms, a coil of bell rope at the left. Heavy and in no hurry: beats time
// on the wood, winds a strip tighter, gives the rope two hauls.
#include "RivalHandKit.h"

namespace DiceTable
{
namespace Ringer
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
        // 打拍子: the right fist keeps a slow count, four to the bar.
        G.Side=1;
        M={{.55f,A::Table,{19.6,16.,4.6},30,-4,32,Fist,.3f,1.2f}};
        for(int32 K=0;K<4;++K){
            const float T=.86f+K*.46f;
            M.Add({T,A::Table,{19.6,16.,1.5},30,-15,32,Fist,.3f});
            M.Add({T+.24f,A::Table,{19.7,16.,K==3?4.9:3.9},30,-5,32,Fist,.3f});
            G.Taps.Add(T);
        }
        M.Add(Home(3.35f));
        O={Home(1.f,{-.3,0,0},3,0,0,{{.1f,.2f,.2f,.2f,.2f}}),Home(2.9f,{-.3,0,0},3,0,0,{{.1f,.2f,.2f,.2f,.2f}}),Home(3.4f)};
        G.Length=3.5f; G.Lag=.6f; G.Stiff=1.5f;
        break;
    }
    case 1:{
        // 重缠布条: the left wrist is held up while the right winds the strip on.
        G.Side=1;
        O={{.75f,A::Table,{20.4,11.,3.2},74,4,30,Curls::Half,.2f,1.2f},{3.25f,A::Table,{20.4,11.,3.2},74,4,30,Curls::Half,.2f},Home(4.4f)};
        M={{.6f,A::Pinch,{22.,4.,9.},24,-10,42,Pinch,.3f,1.4f}};
        const FVector Ring[]={{25.8,-2.4,11.8},{26.,-7.,16.6},{26.2,-13.,16.4},{26.2,-16.,11.8},{26.2,-9.4,18.2},{25.8,-2.,13.}};
        for(int32 K=0;K<6;++K) M.Add({1.15f+K*.33f,A::Pinch,Ring[K],30,-8,50,Fist,.3f,.4f});
        M.Add({3.35f,A::Pinch,{22.4,4.,13.},26,-10,40,Fist,.3f});
        M.Add(Home(4.3f));
        G.Length=4.45f; G.Lag=.8f; G.Stiff=1.1f;
        break;
    }
    case 2:
        // 拽绳子: takes an end of the coil and tries it twice.
        G.Side=0;
        M={{.7f,A::Die,{0,0,4.4},18,-20,30,Open,.4f,1.6f},{.98f,A::Die,{0,0,2.},18,-24,30,Pinch,.3f},
           {1.32f,A::Die,{.9,-2.2,3.4},12,-16,40,Fist,.3f},{1.64f,A::Die,{0,0,2.2},18,-24,30,Grip,.3f},
           {1.98f,A::Die,{1.1,-2.8,3.8},10,-14,42,Fist,.3f},{2.3f,A::Die,{0,0,2.2},18,-24,30,Grip,.3f},
           {2.55f,A::Die,{0,0,4.6},18,-18,30,Soft,.4f},Home(3.45f)};
        O={Home(1.f,{-.4,-.4,0},4,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.6f,{-.4,-.4,0},4,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.4f)};
        G.Nudges={{0,1.1f,1.75f,{.7,1.6,.4}},{0,1.75f,2.4f,{.9,2.,.5}}};
        G.Length=3.55f; G.Lag=.6f; G.Stiff=1.3f;
        break;
    default:
        G.Side=Variant?0:1;
        if(!Variant){
            // 叩三下: the bell, on the wood.
            M={{.12f,A::Table,{19.6,17.,6.},30,0,32,Fist,.3f}};
            for(int32 K=0;K<3;++K){
                M.Add({.2f+K*.22f,A::Table,{19.6,17.,1.3},30,-18,32,Fist,.3f});
                M.Add({.31f+K*.22f,A::Table,{19.6,17.,5.7},30,0,32,Fist,.3f});
                G.Taps.Add(.2f+K*.22f);
            }
            M.Add(Home(1.4f));
            G.Length=1.5f; G.Stiff=2.6f;
        }else{
            // 绳子滑脱: takes the rope, hauls, and it runs out of the fingers.
            M={{.18f,A::Die,{0,0,2.2},18,-22,30,Pinch,.3f},{.34f,A::Die,{.8,-1.4,3.},14,-16,38,Fist,.3f},
               {.5f,A::Die,{3.,-4.6,7.8},-6,12,52,Open,1.f},{.86f,A::Die,{3.2,-4.8,8.2},-8,14,56,Open,1.f},Home(1.5f)};
            O={Home(.4f,{-.3,0,0},0,0,0,{{.1f,.2f,.2f,.2f,.2f}}),Home(1.3f)};
            G.Nudges={{0,.2f,.5f,{1.,2.2,.7}},{0,.48f,1.1f,{-.6,-1.4,0},FRotator(0,-24,0)}};
            G.Length=1.6f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit04()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss04_body"); K.Arm=TEXT("SK_Boss04_arm"); K.Hand=TEXT("SK_Boss04_hand");
    K.Scale=.9f; K.Tempo=1.12f; K.Girth=1.1f;
    K.Snap=.8f; K.Calm=1.25f; K.GapLo=.6f; K.GapHi=1.6f; K.Flick=.5f; K.Restless=2;
    // The glove in oiled wine-red, its stitching picked out pale, so that it
    // cannot be read as a bare hand.
    Cast(K,TEXT("BellHide"),TEXT("Hide"),0x5a1824,13,20,TEXT("Grain"),1,.55f);
    Cast(K,TEXT("BellEdge"),TEXT("Hide"),0xc59a72,6,8,TEXT("Grain"),.7f,.6f);
    Cast(K,TEXT("Flannel"),TEXT("Cloth"),0xd2c7ac,12,16,TEXT("Weave"),.8f,.9f);
    Cast(K,TEXT("BellDuffel"),TEXT("Cloth"),0x3f3336,.3f,.3f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Flax"),TEXT("Cloth"),0xbd9a68,2,2,TEXT("Weave"),1,.9f);
    Cast(K,TEXT("BellRope"),TEXT("Cloth"),0x96613a,2,2,TEXT("Weave"),1,.92f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.48f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.4f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("打拍子"); K.Names[1]=TEXT("重缠布条"); K.Names[2]=TEXT("拽绳子"); K.Names[3]=TEXT("叩三下");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,4); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,4); Often(EFidget::Drum,2); Often(EFidget::Lean,2); Often(EFidget::Clasp,1); Often(EFidget::Clench,1);
    K.Rest[0]={{20.8,20.2,0},9,4,20,{.38f,.32f,.16f,.06f,-.18f},.40f};
    K.Rest[1]={{20.8,21.6,0},2,3,24,{.38f,.36f,.24f,.12f,-.08f},.40f};
    Model(K,TEXT("SM_Boss04_rope"),{16.9,-23.6,-1.01});
    K.Sign=Ringer::Sign;
    return K;
}
}
