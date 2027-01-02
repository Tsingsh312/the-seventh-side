// 11 倒悬天. Deep blue gloves sewn with small stars, and a short pry bar. Holds
// up something that is not there, stands the bar on one finger, lets a stone
// drift upward before it remembers to fall.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Inverted
{
using namespace Curls;

void Stone(FSet& S,FSet&)
{
    S.On(TEXT("SetSteel")).Ball({0,0,0},{.66,.58,.46},FRotator(0,15,0),12);
}

FGesture Sign(int32 Which,int32 Variant,const FHandKit& Kit)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 托着: both palms up under a weight, easing it a little higher.
        G.Side=0;
        for(int32 H=0;H<2;++H){
            const float L=H*.1f;
            G.Track[H]={{.9f+L,A::Table,{20.4,13.,6.},22,8,156,Soft,.5f,1.4f},{1.7f+L,A::Table,{20.4,12.4,8.6},22,12,162,Curls::Half,.4f},
                {2.5f+L,A::Table,{20.4,12.8,7.},22,8,158,Soft,.5f},{3.1f+L,A::Table,{20.4,12.4,8.8},22,12,162,Curls::Half,.4f},Home(4.2f+L)};
        }
        G.Length=4.4f; G.Lag=.8f; G.Stiff=.8f;
        break;
    case 1:{
        // 立撬棍: lifts the bar, stands it on the fore finger and keeps it there.
        G.Side=0;
        const FCurls Perch={{.5f,-.6f,.75f,.85f,.9f}};
        M={{.7f,A::Die,{0,0,3.6},20,-20,30,Open,.5f,1.6f},{.98f,A::Die,{0,0,.6},20,-24,30,Pinch,.3f},
           {1.6f,A::Table,{20.4,15.,7.4},30,18,40,Perch,.3f},{2.05f,A::Table,{20.4,14.2,7.6},30,18,40,Perch,.3f},
           {2.45f,A::Table,{20.4,15.6,7.4},30,18,40,Perch,.3f},{2.85f,A::Table,{20.4,14.6,7.6},30,18,40,Perch,.3f},
           {3.5f,A::Die,{0,0,.6},20,-24,30,Pinch,.3f,2.f},{3.75f,A::Die,{0,0,3.8},20,-16,30,Soft,.4f},Home(4.7f)};
        O={Home(1.2f,{-.5,-.3,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.9f)};
        G.Holds={{0,0,.98f,3.5f}};
        G.Nudges={{0,1.1f,3.4f,{0,0,0},FRotator(0,0,90)}};
        G.Length=4.8f; G.Lag=.4f; G.Stiff=1.2f;
        break;
    }
    case 2:
        // 先飘后落: the palm opens, the stone goes up instead, then comes home.
        G.Side=1;
        M={{.6f,A::Pinch,{Kit.Token[1].At.X,Kit.Token[1].At.Y,1.6},16,-20,30,Pinch,.3f,1.4f},
           {.82f,A::Pinch,{Kit.Token[1].At.X,Kit.Token[1].At.Y,Kit.Token[1].At.Z},16,-24,30,Pinch,.3f},
           {1.45f,A::Table,{20.4,14.,6.6},24,6,158,Soft,.5f},{3.1f,A::Table,{20.4,14.,6.2},24,6,158,Soft,.5f},
           {3.6f,A::Pinch,{Kit.Token[1].At.X,Kit.Token[1].At.Y,Kit.Token[1].At.Z},16,-24,30,Pinch,.3f,1.6f},
           {3.85f,A::Pinch,{Kit.Token[1].At.X,Kit.Token[1].At.Y,2.},18,-16,28,Soft,.3f},Home(4.7f)};
        O={Home(1.2f,{-.4,0,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.6f)};
        G.Holds={{1,0,.82f,3.6f,0,4.4f}};
        G.Length=4.8f; G.Lag=.5f; G.Stiff=1.1f;
        break;
    default:
        if(!Variant){
            // 倒悬: both palms turned to the sky at once.
            G.Side=0;
            for(int32 H=0;H<2;++H){
                const float L=H*.05f;
                G.Track[H]={Home(.4f+L,{-.6,-1.,4.6},24,10,140,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),
                    Home(.86f+L,{-.6,-1.,5.},24,12,146,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),Home(1.5f+L)};
            }
            G.Length=1.65f; G.Stiff=2.2f;
        }else{
            // 撬棍掉下: taken up, and it slips from the fingers.
            G.Side=0;
            M={{.18f,A::Die,{0,0,.8},20,-22,30,Pinch,.3f},{.4f,A::Die,{.8,-1.2,7.6},20,-6,36,Pinch,.3f},
               {.52f,A::Die,{1.,-1.6,8.6},8,8,40,Open,1.f},{.92f,A::Die,{1.,-1.8,8.2},8,8,40,Open,1.f},Home(1.6f)};
            O={Home(.5f,{0,0,0},-6,4,0,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),Home(1.4f)};
            G.Holds={{0,0,.18f,.5f}};
            G.Nudges={{0,.5f,1.5f,{.4,.5,0},FRotator(0,34,0)}};
            G.Taps={.62f};
            G.Length=1.7f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit11()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss11_body"); K.Arm=TEXT("SK_Boss11_arm"); K.Hand=TEXT("SK_Boss11_hand");
    K.Scale=.87f; K.Tempo=1.08f; K.Girth=1.f;
    K.Snap=.75f; K.Calm=1.3f; K.GapLo=.6f; K.GapHi=1.6f; K.Flick=.5f; K.Restless=2;
    K.Finish[0]={TEXT("StarEmbroidery"),TEXT("BossStar")};
    Cast(K,TEXT("MoonSilk"),TEXT("Cloth"),0x5c5f8a,.5f,.5f,TEXT("Weave"),.8f,.75f,0,.8f);
    Cast(K,TEXT("Midnight"),TEXT("Cloth"),0x222b52,.35f,.35f,TEXT("Wool"),.8f,.88f,0,.9f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.38f);
    Metal(K,TEXT("Iron"),0x66717c,.4f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.48f);
    Hard(K,TEXT("Ebony"),0x312529,.5f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("托着"); K.Names[1]=TEXT("立撬棍"); K.Names[2]=TEXT("先飘后落"); K.Names[3]=TEXT("倒悬");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,6); Often(EFidget::OwnB,5); Often(EFidget::OwnC,6);
    Often(EFidget::Settle,4); Often(EFidget::Lean,2); Often(EFidget::Drum,1); Often(EFidget::Trace,2);
    K.Rest[0]={{21.5,20.2,0},11,6,18,{.38f,.34f,.20f,.08f,-.22f},.45f};
    K.Rest[1]={{20.8,21,0},3,5,24,{.38f,.38f,.28f,.14f,-.04f},.45f};
    Model(K,TEXT("SM_Boss11_prybar"),{15.8,-24.2,-1.01},{0,0,.4});
    K.Token[0].bTip=true;
    K.Token[0].Grip={0,0,0};
    auto& S=K.Token[1];
    S.Build=Inverted::Stone;
    S.At={19.4,14.4,-.55};
    S.bUpright=true;
    S.Grip={0,.5,0};
    S.Jitter=0;
    K.Sign=Inverted::Sign;
    return K;
}
}
