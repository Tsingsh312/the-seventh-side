// 21 剪影师. Thin plum-grey gloves in wide sleeves and a dark cape. Slow and
// exact: snips a bird out of black paper, stands it up to look, and measures
// the player's dice between two fingers.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Cutter
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A slotted stand with two finished pieces: a boat and a key.
    S.On(TEXT("SetOldOak")).Box({21.6,-1.,-.72},{1.5,8.4,.58});
    S.On(TEXT("SetEbony"));
    const FVector B(21.6,-3.2,-.4);
    S.Box(B+FVector(0,0,.6),{.08,3.2,.7});
    S.Box(B+FVector(0,.9,.35),{.08,1.4,.6},FRotator(0,0,35));
    S.Box(B+FVector(0,-.9,.35),{.08,1.4,.6},FRotator(0,0,-35));
    S.Box(B+FVector(0,0,2.2),{.08,.16,2.6});
    S.Box(B+FVector(0,.62,2.3),{.08,1.1,.9},FRotator(0,0,30));
    const FVector K(21.6,1.4,-.4);
    TArray<FVector> Bow;
    for(int32 I=0;I<=16;++I){
        const double A=UE_DOUBLE_PI*2*I/16;
        Bow.Add(K+FVector(0,.8*FMath::Cos(A),2.6+.8*FMath::Sin(A)));
    }
    S.Tube(Bow,.2,8);
    S.Box(K+FVector(0,0,1.),{.1,.36,1.9});
    S.Box(K+FVector(0,.4,.4),{.1,.6,.3});
    S.Box(K+FVector(0,.34,1.),{.1,.5,.26});
    // Offcuts on the wood.
    for(int32 I=0;I<6;++I)
        S.Box({17.4+1.1*FMath::Sin(I*2.7),.4+2.6*FMath::Cos(I*1.9),-.985},{.7,.16+.05*I,.03},FRotator(0,I*61,0),0);
}

void Scissors(FSet& Main,FSet& Hinge)
{
    // Pivot at the origin, points along +X. Each half is one blade and one bow.
    auto Half=[](FSet& S,double Way){
        S.On(TEXT("SetSteel"));
        const FVector2D Blade[]={{0,0},{2.9,.04*Way},{2.6,.24*Way},{.1,.36*Way}};
        S.Slab({0,0,-.06+.07*Way},Blade,.12);
        S.Box({-.6,-.3*Way,.07*Way},{1.3,.2,.12},FRotator(0,26*Way,0));
        TArray<FVector> Bow;
        for(int32 I=0;I<=14;++I){
            const double A=UE_DOUBLE_PI*2*I/14;
            Bow.Add({-1.7+.62*FMath::Cos(A),-.72*Way+.46*FMath::Sin(A),.07*Way});
        }
        S.On(TEXT("SetBronze")).Tube(Bow,.13,8,true);
    };
    Half(Main,1);
    Half(Hinge,-1);
    Main.On(TEXT("Brass")).Disk({0,0,-.18},.16,.36,10);
}

void Bird(FSet& S,FSet&)
{
    // x is up when it stands.
    const FVector2D Outline[]={{.1,-2.1},{.7,-1.5},{.9,-.6},{2.1,.1},{2.7,1.1},{1.2,.7},{1.35,1.5},{1.9,2.0},
        {1.5,2.25},{1.55,2.9},{1.05,2.25},{.35,1.7},{-.15,.6},{-.9,.5},{-.9,.25},{-.2,.15},{-.25,-.6}};
    S.On(TEXT("SetEbony")).Slab({0,0,-.04},Outline,.08);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 剪纸影: the left turns the paper while the right snips round it.
        G.Side=1;
        O={{.55f,A::Two,{0,0,1.4},14,-22,14,Pinch,.5f,1.2f},{.78f,A::Two,{0,0,0},14,-24,14,Pinch,.5f},
           {1.4f,A::Pinch,{18.6,2.6,4.},22,-4,44,Pinch,.5f,.8f},{2.3f,A::Pinch,{18.6,2.2,4.6},28,-2,62,Pinch,.5f},
           {3.3f,A::Pinch,{18.6,2.8,3.8},18,-6,34,Pinch,.5f},{4.1f,A::TwoNext,{0,0,0},14,-24,14,Pinch,.5f,1.f},
           {4.3f,A::TwoNext,{0,0,1.6},14,-18,14,Soft,.5f},Home(4.9f)};
        M={{.7f,A::Die,{0,0,1.6},24,-16,18,Grip,.5f,1.4f},{.92f,A::Die,{0,0,0},24,-20,18,Pinch,.5f},
           {1.55f,A::Pinch,{18.8,2.2,4.},22,-10,34,Pinch,.5f,1.f},{2.05f,A::Pinch,{18.2,1.8,5.},26,-8,40,Pinch,.5f},
           {2.6f,A::Pinch,{19.6,1.6,4.},20,-10,26,Pinch,.5f},{3.15f,A::Pinch,{18.6,2.6,3.2},24,-12,18,Pinch,.5f},
           {3.65f,A::Next,{0,0,0},24,-20,18,Pinch,.5f,1.f},{3.85f,A::Next,{0,.4,1.8},24,-14,18,Soft,.5f},Home(4.6f)};
        G.Holds={{1,1,.78f,4.1f},{0,0,.92f,3.65f,0,0,7}};
        G.Length=5.f; G.Stiff=.9f;
        break;
    case 1:
        // 立起来看: lifts the bird upright, turns it this way and that, lays it back.
        G.Side=0;
        M={{.55f,A::Two,{0,0,1.4},14,-22,14,Pinch,.5f,1.2f},{.8f,A::Two,{0,0,0},14,-24,14,Pinch,.5f},
           {1.6f,A::Pinch,{18.2,3.,6.4},30,10,66,Pinch,.5f,1.f},{2.3f,A::Pinch,{17.8,.4,7.2},36,12,48,Pinch,.5f},
           {3.1f,A::Pinch,{18.,4.6,6.4},22,8,80,Pinch,.5f},{3.9f,A::TwoNext,{0,0,0},14,-24,14,Pinch,.5f,1.2f},
           {4.15f,A::TwoNext,{0,0,1.6},14,-18,14,Soft,.5f},Home(4.8f)};
        O={Home(1.2f,{0,0,0},0,0,0,Easy,0,{1.4,.3}),Home(3.4f,{-.3,-.4,0},4,0,0,{{0,.2f,.2f,.2f,.2f}},0,{1.4,.3}),Home(4.4f)};
        G.Holds={{1,0,.8f,3.9f}};
        G.Length=4.9f; G.Stiff=.85f;
        break;
    case 2:{
        // 两指比划: scissoring the air along the player's dice.
        G.Side=1;
        M={{.55f,A::Tip,{16.2,6.6,5.6},30,-12,44,Two,4.5f,1.4f}};
        for(int32 K=0;K<6;++K)
            M.Add({.78f+K*.24f,A::Tip,{16.-.08*K,5.8-K*.95,K%2?5.9:5.4},30,-12,44,Two,K%2?4.5f:-.6f});
        M.Add({2.35f,A::Tip,{16.,3.4,5.8},28,-10,40,Two,3.f});
        M.Add(Home(3.1f));
        O={Home(.9f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.7f)};
        G.Length=3.2f; G.Stiff=1.2f;
        break;
    }
    default:
        // 两指一合: one sharp close.
        G.Side=1;
        M={{.24f,A::Tip,{15.8,4.6,6.4},30,-6,44,Two,5.f,1.f},{.38f,A::Tip,{15.8,4.6,6.4},30,-6,44,Two,5.f},
           {.46f,A::Tip,{15.6,4.4,5.6},30,-8,44,Two,-1.f},{1.05f,A::Tip,{15.6,4.4,5.6},30,-8,44,Two,-1.f},Home(1.6f)};
        G.Taps={.46f};
        G.Length=1.7f; G.Stiff=2.4f;
        break;
    }
    return G;
}
}

FHandKit Kit21()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_cape"); K.Arm=TEXT("SK_Arm_robe"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast21_trim");
    K.Scale=.84f; K.Tempo=1.12f; K.Girth=.96f; K.SleeveRest=5.6f;
    K.Snap=.72f; K.Calm=1.3f; K.GapLo=.45f; K.GapHi=1.4f; K.Flick=.7f; K.Restless=4;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0x6f6779,40,40,TEXT("Weave"),.45f,.8f,0,.45f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x574e62,.5f,.5f);
    Cast(K,TEXT("Piping"),TEXT("Cloth"),0x352c3c,1,3);
    Cast(K,TEXT("Stitch"),TEXT("Cloth"),0xaaa0b2,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0x584a6c,.4f,.4f,TEXT("Robe"));
    Cast(K,TEXT("Trim"),TEXT("Sleeve"),0x2f2739,.6f,.6f,TEXT("Robe"));
    Cast(K,TEXT("Cape"),TEXT("Cloth"),0x3d3550,.3f,.3f,TEXT("Weave"),1,.9f,0,.5f);
    Cast(K,TEXT("Capelet"),TEXT("Cloth"),0x4c4162,.35f,.35f,TEXT("Weave"),1,.9f,0,.5f);
    Cast(K,TEXT("Edge"),TEXT("Cloth"),0x70608a,.5f,.5f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x2c2636,.5f,.5f);
    Cast(K,TEXT("Clasp"),TEXT("Hide"),0xc9a05a,.6f,.6f,TEXT("Grain"),.2f,.3f,1);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("剪纸影"); K.Names[1]=TEXT("立起纸影看"); K.Names[2]=TEXT("两指比划"); K.Names[3]=TEXT("两指一合");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,6);
    Often(EFidget::Settle,3); Often(EFidget::Trace,3); Often(EFidget::Lean,2); Often(EFidget::ChinRest,1); Often(EFidget::Count,2);
    K.Rest[0]={{20.8,18,0},2,3,13,{.16f,.18f,.08f,0,-.24f},.75f};
    K.Rest[1]={{20.8,16,0},-6,8,-1,{.10f,.22f,.16f,.14f,.16f},.80f};
    K.PropAt={21.6,-1.,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Cutter::Things;
    K.Sign=Cutter::Sign;
    auto& T=K.Token[0];
    T.Build=Cutter::Scissors;
    T.At={16.,7.8,-.86};
    T.Lie=FRotator(0,200,0);
    T.Held=FRotator(0,88,0);
    T.Grip={0,.8,0};
    auto& P=K.Token[1];
    P.Build=Cutter::Bird;
    P.At={16.,-7.2,-.94};
    P.Lie=FRotator(0,-10,0);
    P.Held=FRotator(90,0,0);
    P.bUpright=true;
    P.Grip={0,.4,0};
    return K;
}
}
