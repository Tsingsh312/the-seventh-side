// 5 逐日兽. One great padded paw in ash-grey fur, and a heat-cracked copper rein
// ring. An animal with nothing to do: bats the ring about, pins it down,
// stretches itself out along the table.
#include "RivalHandKit.h"

namespace DiceTable
{
namespace Beast
{
using namespace Curls;

// Toes: the paw's five short chains.
constexpr FCurls Splay={{-.4f,-.6f,-.6f,-.6f,-.6f}}, Knead={{.3f,.55f,.6f,.6f,.55f}};

FGesture Sign(int32 Which,int32 Variant,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    G.Side=0;
    switch(Which){
    case 0:
        // 拨铜环: two soft bats, like a cat with something that moved.
        M={{.75f,A::PropTip,{0,.8,5.2},2,-8,4,Soft,.5f,1.6f},{1.f,A::PropTip,{0,.6,2.6},2,-12,4,Easy,.5f},
           {1.22f,A::PropTip,{.6,-1.8,3.6},6,-2,14,Knead,.6f},{1.48f,A::PropTip,{0,1.2,3.8},-2,-4,0,Easy,.5f},
           {1.68f,A::PropTip,{.5,-2.2,2.6},8,-12,16,Knead,.6f},{2.1f,A::PropTip,{.2,.6,4.8},0,-6,4,Soft,.5f},Home(3.1f)};
        G.Nudges={{0,1.16f,1.6f,{.5,1.5,0},FRotator(0,30,0)},{0,1.64f,2.3f,{.8,2.2,0},FRotator(0,55,0)}};
        G.Length=3.2f; G.Stiff=1.4f;
        break;
    case 1:
        // 按住不放: the paw comes down on it and stays, toes working.
        M={{.75f,A::PropTip,{0,.4,5.4},2,-10,2,Splay,.8f,1.4f},{1.05f,A::PropTip,{0,0,2.4},2,-13,2,Splay,.8f},
           {1.6f,A::PropTip,{0,0,2.3},2,-13,2,Knead,.5f},{2.1f,A::PropTip,{0,0,2.4},3,-13,6,Splay,.8f},
           {2.6f,A::PropTip,{0,0,2.3},2,-13,2,Knead,.5f},{3.05f,A::PropTip,{.3,0,4.6},0,-8,2,Soft,.5f},Home(4.f)};
        G.Nudges={{0,1.05f,2.9f,{0,0,-.12},FRotator(0,8,0)}};
        G.Length=4.1f; G.Stiff=1.f;
        break;
    case 2:
        // 伸懒腰: chest down, the foreleg run out, claws working.
        M={{.9f,A::Table,{19.5,9.4,2.6},-9,-1,-2,Soft,.5f,1.f,{-2.1,-1.8}},{1.8f,A::Table,{18.9,2.5,1.8},-12,-5,-2,Splay,1.f,0,{-3.6,-3.}},
           {2.4f,A::Table,{18.9,2.8,2.},-12,-5,-2,Knead,.6f,0,{-3.6,-3.}},{2.85f,A::Table,{19.2,4.9,2.2},-6,-1,-2,Splay,1.f,0,{-2.4,-1.8}},
           Home(4.f)};
        G.Length=4.1f; G.Stiff=.7f;
        break;
    default:
        if(!Variant){
            // 拍下: one flat slap of the pad.
            M={{.2f,A::Table,{20.4,12.,6.4},6,14,6,Soft,.5f},{.34f,A::Table,{20.4,12.,1.4},6,-6,4,Splay,1.f},
               {.86f,A::Table,{20.4,12.,1.4},6,-6,4,Knead,.5f},Home(1.4f)};
            G.Taps={.34f};
            G.Length=1.5f; G.Stiff=2.6f;
        }else{
            // 扑空: lands short of the ring, then gathers it in and holds on.
            M={{.18f,A::Table,{20.4,6.,7.4},2,16,4,Splay,1.f},{.34f,A::Table,{20.2,-1.,1.8},2,-8,0,Splay,1.f},
               {.62f,A::PropTip,{.3,0,3.2},2,-10,2,Knead,.5f},{.92f,A::PropTip,{1.2,1.4,2.3},6,-13,8,Fist,.3f},Home(1.6f)};
            G.Nudges={{0,.34f,.6f,{.9,1.,0},FRotator(0,40,0)},{0,.62f,1.2f,{1.,-1.2,0}}};
            G.Length=1.7f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit05()
{
    FHandKit K={};
    K.Form=EHandForm::Paw;
    K.Body=TEXT("SK_Boss05_body"); K.Arm=TEXT("SK_Boss05_arm"); K.Hand=TEXT("SK_Boss05_hand");
    K.Scale=.86f; K.Tempo=.98f; K.Girth=.92f;
    K.Sink=1.3f;
    K.Snap=1.f; K.Calm=1.f; K.GapLo=.35f; K.GapHi=1.1f; K.Flick=1.1f; K.Restless=4;
    // Ash rather than soot, with a long sheen so its edge shows in the dark.
    Cast(K,TEXT("Charcoal"),TEXT("Cloth"),0x6b6970,2.4f,3.6f,TEXT("Boss05_Fur"),1,.9f,0,1.f);
    Cast(K,TEXT("Undercoat"),TEXT("Cloth"),0x9a928a,2.4f,3.6f,TEXT("Boss05_Fur"),1,.9f,0,1.f);
    Cast(K,TEXT("SoftPad"),TEXT("Hide"),0x50403e,6,9,TEXT("Grain"),1,.7f);
    Metal(K,TEXT("HeatCopper"),0xc47643,.45f);
    Metal(K,TEXT("Bronze"),0x8a5a34,.48f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.4f);
    Hard(K,TEXT("Ebony"),0x312529,.5f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("拨铜环"); K.Names[1]=TEXT("按住铜环"); K.Names[2]=TEXT("伸懒腰"); K.Names[3]=TEXT("拍下");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,3); Often(EFidget::Drum,3); Often(EFidget::Lean,2); Often(EFidget::Count,2); Often(EFidget::Sweep,1);
    K.Rest[0]={{21.,14.2,0},5,1,3,{.1f,.2f,.2f,.2f,.2f},.4f};
    K.Rest[1]=K.Rest[0];
    Model(K,TEXT("SM_Boss05_rein"),{19.25,8.1,-1.01});
    K.Sign=Beast::Sign;
    return K;
}
}
