// 6 天秤双生. One coat, a grey glove and a tobacco one, and a pocket balance
// between them. A stone into each pan, the weight of two things in two palms,
// one hand putting a stop to the other.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Twin
{
using namespace Curls;

void Pebble(FSet& S,FSet&)
{
    S.On(TEXT("SetSteel")).Ball({0,0,0},{.62,.5,.4},FRotator(0,25,0),12);
}
void Other(FSet& S,FSet&)
{
    S.On(TEXT("SetBone")).Ball({0,0,0},{.55,.55,.44},FRotator(0,-40,0),12);
}

FGesture Sign(int32 Which,int32 Variant,const FHandKit& Kit)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    // The two pans, on top.
    const double Pan=3.74, Rim=.62;
    switch(Which){
    case 0:{
        // 两边各添一颗: the right hand of the screen first, then the other,
        // and both taken back.
        G.Side=1;
        for(int32 H=0;H<2;++H){
            const float L=H*.55f;
            const int32 Token=1+H;
            const FVector Home_(Kit.Token[Token].At.X,8.2,Kit.Token[Token].At.Z);
            const FVector Dish(18.55,Pan,Rim);
            G.Track[H]={{.55f+L,A::Pinch,Home_+FVector(0,0,2.2),16,-22,30,Pinch,.3f,1.4f},
                {.8f+L,A::Pinch,Home_,16,-26,30,Pinch,.3f},{1.35f+L,A::Pinch,Dish+FVector(0,.3,2.6),14,-22,30,Pinch,.3f,1.2f},
                {1.6f+L,A::Pinch,Dish,14,-24,30,Pinch,.3f},{1.9f+L,A::Pinch,Dish+FVector(.8,3.4,3.2),18,-12,36,Open,.5f},
                {2.9f+L*.4f,A::Pinch,Dish+FVector(.8,3.4,3.),18,-12,36,Soft,.4f},
                {3.35f+L*.4f,A::Pinch,Dish,14,-24,30,Pinch,.3f},{3.9f+L*.4f,A::Pinch,Home_,16,-26,30,Pinch,.3f,1.4f},
                {4.15f+L*.4f,A::Pinch,Home_+FVector(0,0,2.4),18,-16,28,Soft,.3f},Home(4.9f+L*.4f)};
            const double Way=H?-1.:1.;
            G.Holds.Add({Token,H,.8f+L,1.65f+L});
            G.Nudges.Add({Token,1.65f+L,3.35f+L*.4f,{18.55,Way*Pan,Rim},FRotator::ZeroRotator,0,true});
            G.Holds.Add({Token,H,3.35f+L*.4f,3.9f+L*.4f});
        }
        G.Nudges.Add({0,1.6f,2.3f,FVector::ZeroVector,FRotator(0,0,5)});
        G.Nudges.Add({0,3.4f,4.3f,FVector::ZeroVector,FRotator(0,0,-3)});
        G.Length=5.3f; G.Lag=.6f; G.Stiff=1.2f;
        break;
    }
    case 1:
        // 掂一掂: both palms up, one up as the other goes down.
        G.Side=0;
        for(int32 H=0;H<2;++H){
            const float L=H*.06f;
            const double A0=H?4.4:8.2, B=H?8.2:4.4;
            G.Track[H]={{.7f+L,A::Table,{20.2,13.5,6.4},20,6,150,Curls::Half,.3f,1.f},
                {1.1f+L,A::Table,{20.2,13.5,A0},20,8,158,Curls::Half,.3f},{1.55f+L,A::Table,{20.2,13.5,B},20,4,158,Curls::Half,.3f},
                {2.f+L,A::Table,{20.2,13.5,A0},20,8,158,Curls::Half,.3f},{2.45f+L,A::Table,{20.2,13.5,B},20,4,158,Curls::Half,.3f},
                {2.9f+L,A::Table,{20.2,13.5,6.6},20,6,154,Curls::Half,.3f},Home(3.9f+L)};
        }
        G.Length=4.05f; G.Lag=.5f; G.Stiff=1.2f;
        break;
    case 2:
        // 按住另一只: one hand rises to start something and the other covers it.
        G.Side=0;
        M={{.6f,A::Table,{22.6,8.,3.4},34,6,20,Open,.5f,1.4f},{1.3f,A::Table,{22.6,6.,4.4},40,14,30,Soft,.4f},
           {1.75f,A::Table,{22.8,7.4,1.6},38,0,10,Curls::Half,.3f},{2.9f,A::Table,{22.8,7.4,1.6},38,0,10,Curls::Half,.3f},Home(3.9f)};
        O={{.9f,A::Table,{23.8,-2.,12.},62,4,16,Open,.5f,2.f},{1.35f,A::Table,{23.8,-4.4,11.4},66,-6,10,Soft,.4f},
           {1.8f,A::Table,{23.6,-5.,8.8},66,-10,8,Curls::Half,.3f},{2.75f,A::Table,{23.6,-5.,8.8},66,-10,8,Curls::Half,.3f},
           {3.3f,A::Table,{23.8,0,11.},52,2,16,Soft,.4f},Home(4.2f)};
        G.Length=4.35f; G.Lag=.6f; G.Stiff=1.2f;
        break;
    default:
        G.Side=1;
        if(!Variant){
            // 称重: a hand leans on one pan.
            M={{.28f,A::Pinch,{18.55,Pan+.4,Rim+3.},16,-18,24,Curls::Down,.3f,1.2f},{.46f,A::Pinch,{18.55,Pan,Rim+.9},14,-22,24,Curls::Down,.3f},
               {.86f,A::Pinch,{18.55,Pan,Rim+.5},14,-22,24,Curls::Down,.3f},Home(1.5f)};
            O={Home(.4f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(1.3f)};
            G.Nudges={{0,.44f,1.5f,FVector::ZeroVector,FRotator(0,0,11)}};
            G.Length=1.6f; G.Stiff=2.2f;
        }else{
            // 两手一摊: nothing to choose between them.
            for(int32 H=0;H<2;++H){
                const float L=H*.07f;
                G.Track[H]={Home(.28f+L,{-.4,-.8,4.2},-12,14,120,{{-.6f,-.8f,-.7f,-.6f,-.5f}}),
                    Home(.9f+L,{-.4,-.8,4.},-12,12,124,{{-.4f,-.5f,-.4f,-.3f,-.2f}}),Home(1.6f+L)};
            }
            G.Nudges={{0,.2f,.9f,FVector::ZeroVector,FRotator(0,6,0)}};
            G.Length=1.75f; G.Stiff=2.2f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit06()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss06_body"); K.Arm=TEXT("SK_Boss06_arm"); K.Hand=TEXT("SK_Boss06_hand");
    K.Scale=.88f; K.Tempo=1.f; K.Girth=1.f;
    K.Snap=.95f; K.Calm=1.05f; K.GapLo=.35f; K.GapHi=1.2f; K.Flick=.9f; K.Restless=4;
    K.Clear=8.6f;
    Cast(K,TEXT("BalanceBrown"),TEXT("Hide"),0x54401c,13,20,TEXT("Grain"),1,.62f);
    Cast(K,TEXT("BalanceCloth"),TEXT("Cloth"),0x344a4b,.3f,.3f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("BalanceFacing"),TEXT("Cloth"),0x526762,.4f,.4f,TEXT("Weave"),1,.9f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.48f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.38f);
    Metal(K,TEXT("Iron"),0x58626c,.45f);
    Hard(K,TEXT("Ebony"),0x312529,.5f);
    // 左灰右褐, as the rival wears them: its left is the right of the screen.
    K.Other=K.Ink;
    for(auto& Dye:K.Other) if(FCString::Strcmp(Dye.Slot,TEXT("BalanceBrown"))==0) Dye.Tint=DiceTable::Ink(0x83888c);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("两边添石子"); K.Names[1]=TEXT("两手掂量"); K.Names[2]=TEXT("按住另一只"); K.Names[3]=TEXT("称重");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,5); Often(EFidget::OwnB,7); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,3); Often(EFidget::Drum,2); Often(EFidget::Count,2); Often(EFidget::Lean,1); Often(EFidget::Shrug,1);
    K.Rest[0]={{21.5,21,0},11,7,18,{.38f,.38f,.22f,.12f,-.10f},.50f};
    K.Rest[1]={{20.8,21.4,0},3,7,16,{.38f,.36f,.30f,.18f,.04f},.50f};
    Model(K,TEXT("SM_Boss06_balance"),{18.55,0,-1.01});
    const FVector Stones[]={{17.2,8.2,-.6},{17.2,-8.2,-.6}};
    for(int32 I=0;I<2;++I){
        auto& T=K.Token[1+I];
        T.Build=I?Twin::Other:Twin::Pebble;
        T.At=Stones[I];
        T.bUpright=true;
        T.Grip={0,.5,0};
        T.Jitter=0;
    }
    K.Sign=Twin::Sign;
    return K;
}
}
