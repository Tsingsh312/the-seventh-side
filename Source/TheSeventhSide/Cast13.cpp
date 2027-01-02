// 13 扫灰人. Charcoal canvas work gloves, a sack apron. Patient:
// brushes the ash at the table's edge into a heap, dusts off a sleeve, takes a
// pinch and looks at it.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Sweeper
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A tin pan.
    S.On(TEXT("SetIronWork")).Box({20.9,-9.8,-.9},{3.2,3.6,.16},FRotator(0,16,0));
    S.Box({22.4,-9.4,-.45},{.2,3.6,.9},FRotator(0,16,0));
}

void Broom(FSet& S,FSet&)
{
    // Origin where it is held; the straw trails back along +X.
    S.On(TEXT("SetOldOak")).Tube(TArray<FVector>{{-1.6,0,0},{3.4,0,0}},.34,10);
    S.On(TEXT("SetRope")).Disk({3.2,0,0},.62,.8,14,FRotator(-90,0,0));
    for(int32 I=0;I<17;++I){
        const double A=(I-8)/8.;
        S.Tube(TArray<FVector>{{3.6,A*.4,.05*(I%3-1)},{5.,A*.95,.08*(I%5-2)},{6.6,A*1.7,.1*(I%3-1)}},.12,5);
    }
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:{
        // 扫成一堆: three short strokes toward the middle, the other hand cupped to stop it.
        G.Side=1;
        M={{.6f,A::Die,{0,0,2.},18,-14,48,Grip,.3f,1.f},{.85f,A::Die,{0,0,0},18,-18,48,Fist,.3f}};
        for(int32 K=0;K<3;++K){
            const float T=1.35f+K*.75f;
            M.Add({T,A::Pinch,{18.8,8.6-K*.7,2.6},34,-18,40,Fist,.3f,.8f});
            M.Add({T+.4f,A::Pinch,{18.0,4.4-K*.5,1.5},8,-24,36,Fist,.3f,0,{.35,-.25}});
        }
        M.Add({3.9f,A::Next,{0,0,0},18,-18,48,Fist,.3f,1.4f});
        M.Add({4.15f,A::Next,{0,.4,2.},18,-12,46,Soft,.3f});
        M.Add(Home(4.8f));
        O={{1.f,A::Table,{19.4,13.4,.6},10,-8,72,{{.2f,.3f,.3f,.3f,.3f}},.1f,1.f},
           {3.4f,A::Table,{19.4,13.2,.6},10,-8,72,{{.2f,.3f,.3f,.3f,.3f}},.1f},Home(4.5f)};
        G.Holds={{0,0,.85f,3.9f}};
        G.Length=4.9f; G.Lag=.7f; G.Stiff=1.f;
        break;
    }
    case 1:
        // 掸袖子: one forearm comes in, the other hand flicks the ash off it.
        G.Side=1;
        M={{.65f,A::Table,{20.2,6.,2.6},62,4,30,Soft,.3f,1.4f},{2.5f,A::Table,{20.2,5.8,2.7},64,4,34,Soft,.3f},Home(3.4f)};
        O={{.7f,A::Pinch,{25.,-7.2,15.2},14,-16,60,Open,.3f,1.6f}};
        for(int32 K=0;K<3;++K){
            O.Add({.95f+K*.45f,A::Pinch,{24.6,-6.6,14.2},10,-26,56,Flat,.3f});
            O.Add({1.17f+K*.45f,A::Pinch,{26.2,-8.4,15.8},30,-4,64,Open,.3f,.5f});
        }
        O.Add({2.55f,A::Pinch,{26.2,-6.,15.4},24,-8,60,Open,.3f});
        O.Add(Home(3.5f));
        G.Taps={1.f,1.45f,1.9f};
        G.Length=3.7f; G.Lag=.6f; G.Stiff=1.3f;
        break;
    default:{
        // 捻灰看看: a pinch off the heap, rubbed close to the eye, let fall.
        G.Side=0;
        const FCurls Rubbed={{.62f,.5f,.72f,.84f,.94f}};
        M={{.6f,A::Pinch,{17.8,1.,2.},24,-20,40,Open,.3f,1.f},{.85f,A::Pinch,{17.6,.9,-.2},24,-26,40,Pinch,.3f},
           {1.75f,A::Pinch,{19.4,5.,6.2},30,8,66,Pinch,.3f,.8f,{.5,.5}}};
        for(int32 K=0;K<4;++K)
            M.Add({1.97f+K*.24f,A::Pinch,{19.4,5.,6.2},30,8,66,K%2?Pinch:Rubbed,.3f,0,{.5,.5}});
        M.Add({3.3f,A::Pinch,{18.4,3.,3.},22,-6,50,Pinch,.3f});
        M.Add({3.55f,A::Pinch,{18.2,2.6,2.4},22,-8,46,Open,.3f});
        M.Add(Home(4.3f));
        O={Home(1.4f,{-.4,-1.2,.2},6,0,0,Easy,0,{.4,.2}),Home(3.1f,{-.4,-1.2,.2},6,0,0,Easy,0,{.4,.2}),Home(4.f)};
        G.Length=4.4f; G.Lag=.9f; G.Stiff=1.f;
        break;
    }
    }
    return G;
}
}

FHandKit Kit13()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_apron"); K.Arm=TEXT("SK_Arm_shirt"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast13_trim");
    K.Scale=.89f; K.Tempo=1.12f; K.Girth=1.1f;
    K.Snap=.88f; K.Calm=1.25f; K.GapLo=.45f; K.GapHi=1.3f; K.Flick=.7f; K.Restless=3;
    // Colours and weave from Tools/modeling/out/sweeper/sweeper.json.
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0x464e56,4,4,TEXT("Canvas13"),1,.93f,0,.22f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x373f47,.5f,1.4f,TEXT("Weave"),1,1);
    Cast(K,TEXT("Roll"),TEXT("Cloth"),0x4c5459,1,4,TEXT("Weave"),1,1);
    Cast(K,TEXT("Seam"),TEXT("Cloth"),0x464e56,1,1,TEXT("Weave"),0);
    // Darker than sweeper.json's #777575: under the room's lamp that was the
    // brightest thing on the table.
    Cast(K,TEXT("Dust"),TEXT("Cloth"),0x42413f,2,2,TEXT("Grain"),.25f,1,0,0);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0x6f6a5c,.36f,.36f,TEXT("Shirt"));
    Cast(K,TEXT("Shirt"),TEXT("Cloth"),0x6f6a5c,.36f,.36f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x5e594d,.5f,.5f);
    Cast(K,TEXT("Apron"),TEXT("Cloth"),0x7d6a4c,.22f,.22f,TEXT("Weave"),1,1);
    Cast(K,TEXT("Pocket"),TEXT("Cloth"),0x6c5b41,.22f,.22f,TEXT("Weave"),1,1);
    Cast(K,TEXT("Strap"),TEXT("Cloth"),0x4c3f2d,.3f,.3f,TEXT("Weave"),1,1);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("扫灰成堆"); K.Names[1]=TEXT("掸袖子"); K.Names[2]=TEXT("捻灰看看");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,6);
    Often(EFidget::Settle,3); Often(EFidget::Sweep,3); Often(EFidget::Rub,1); Often(EFidget::Lean,2); Often(EFidget::Scratch,1);
    K.SmallOwn=4;
    K.Rest[0]={{21,17.2,0},6,5,6,{-.04f,.20f,.12f,.06f,0},.45f};
    K.Rest[1]={{21.5,17.2,0},14,6,18,{.38f,.36f,.22f,.10f,-.16f},.35f};
    K.PropAt={17.6,-.6,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Sweeper::Things;
    // The heap so far: one low drift of soft ash.
    K.StillMesh=TEXT("SM_Cast13_ash");
    K.StillAt={17.6,-.6,-1.01};
    K.Sign=Sweeper::Sign;
    auto& T=K.Token[0];
    T.Build=Sweeper::Broom;
    T.At={15.8,9.6,-.5};
    T.Lie=FRotator(0,8,0);
    T.Held=FRotator(0,150,0);
    T.Grip={0,.6,0};
    T.Jitter=.5f;
    return K;
}
}
