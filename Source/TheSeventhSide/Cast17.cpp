// 17 校对员. Thin grey gloves, sleeve garters, a red mark along one finger.
// Quick and jumpy: spins the red pencil, strikes a line out along the edge,
// drops the pencil and grabs it back.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Proofreader
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A galley proof with its lines of type, a few already struck through.
    S.On(TEXT("SetPaper")).Box({19.,-2.4,-.96},{5.4,10.6,.08},FRotator(0,4,0),.01);
    for(int32 I=0;I<8;++I){
        const double X=16.9+.6*I, Width=8.4-1.9*FMath::Abs(FMath::Sin(I*2.7));
        S.On(TEXT("CastInk")).Box({X,-2.4-(8.4-Width)*.5,-.905},{.16,Width,.02},FRotator(0,4,0),0);
        if(I==2 || I==5) S.On(TEXT("SetCrimson")).Box({X+.05,-3.4,-.895},{.1,3.8,.02},FRotator(0,7,0),0);
    }
}

void Pencil(FSet& S,FSet&)
{
    // Origin at the middle, point toward +X.
    S.On(TEXT("SetCrimson")).Tube(TArray<FVector>{{-2.8,0,0},{2.2,0,0}},.32,6);
    const FVector2D Point[]={{0,0},{.32,0},{0,1.1}};
    S.On(TEXT("SetPine")).Lathe({2.2,0,0},Point,6,FRotator(-90,0,0));
    S.On(TEXT("SetCrimson")).Ball({3.25,0,0},{.16,.08,.08},FRotator::ZeroRotator,6);
    S.On(TEXT("Brass")).Tube(TArray<FVector>{{-3.4,0,0},{-2.7,0,0}},.34,8);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    G.Side=1;
    const FCurls Writing={{.55f,.45f,.6f,.85f,.95f}};
    switch(Which){
    case 0:
        // 转铅笔: round and round the fingers while the other hand waits.
        M={{.4f,A::Die,{0,0,1.4},18,-14,44,Grip,.3f,.8f},{.55f,A::Die,{0,0,0},18,-18,44,Pinch,.3f},
           {.95f,A::Pinch,{18.4,6.4,4.4},26,-2,62,Writing,.3f,.8f},
           {1.35f,A::Pinch,{18.4,6.4,4.6},22,2,52,{{.3f,.25f,.7f,.85f,.95f}},.3f},
           {1.75f,A::Pinch,{18.4,6.4,4.4},30,-4,70,Writing,.3f},
           {2.15f,A::Pinch,{18.4,6.4,4.6},22,2,52,{{.3f,.25f,.7f,.85f,.95f}},.3f},
           {2.5f,A::Pinch,{18.4,6.4,4.4},26,-2,62,Writing,.3f},
           {3.f,A::Next,{0,0,0},18,-18,44,Pinch,.3f,.8f},Home(3.6f)};
        O={Home(.9f,{-.3,-1.,.2},8,0,0,{{0,.2f,.1f,0,0}}),Home(2.3f,{-.3,-1.,.2},8,0,0,{{0,-.2f,.1f,.2f,.2f}}),Home(3.3f)};
        G.Holds={{0,0,.55f,3.f,1440}};
        G.Length=3.7f; G.Lag=.35f; G.Stiff=2.1f;
        break;
    case 1:
        // 划掉一行: pins the proof, runs one quick red line, taps the end of it.
        O={{.45f,A::Table,{19.4,8.4,.4},6,-2,2,Flat,.5f,1.f},{2.3f,A::Table,{19.4,8.4,.4},6,-2,2,Flat,.5f},Home(2.9f)};
        M={{.45f,A::Die,{0,0,1.4},18,-14,44,Grip,.3f,.8f},{.62f,A::Die,{0,0,0},18,-18,44,Pinch,.3f},
           {1.05f,A::Pinch,{17.8,6.,1.4},24,-22,58,Writing,.3f,.8f},{1.2f,A::Pinch,{17.8,6.,.8},24,-24,58,Writing,.3f},
           {1.55f,A::Pinch,{17.9,.6,.8},10,-24,48,Writing,.3f},{1.72f,A::Pinch,{18.,.8,2.},12,-18,50,Writing,.3f},
           {1.86f,A::Pinch,{18.,.8,.8},12,-24,48,Writing,.3f},{2.05f,A::Pinch,{18.1,1.4,2.6},18,-12,52,Writing,.3f},
           {2.65f,A::Next,{0,0,0},18,-18,44,Pinch,.3f,1.f},Home(3.2f)};
        G.Holds={{0,0,.62f,2.65f}};
        G.Taps={1.86f};
        G.Length=3.3f; G.Lag=.35f; G.Stiff=2.2f;
        break;
    default:
        // 铅笔掉了: slips, both hands stop dead, then a snatch and a tidy replace.
        M={{.4f,A::Die,{0,0,1.4},18,-14,44,Grip,.3f,.8f},{.55f,A::Die,{0,0,0},18,-18,44,Pinch,.3f},
           {.98f,A::Pinch,{18.4,6.4,4.6},26,0,60,Writing,.3f,.8f},{1.12f,A::Pinch,{18.4,6.8,5.2},26,10,56,Open,.7f},
           {1.5f,A::Pinch,{18.4,6.8,5.3},26,11,56,Open,.7f},{1.72f,A::Next,{0,0,.9},18,-22,44,Open,.5f},
           {1.86f,A::Next,{0,0,0},18,-20,44,Fist,.3f},{2.3f,A::Pinch,{18.4,6.,3.2},24,-8,54,Fist,.3f},
           {2.8f,A::Die,{0,0,0},18,-18,44,Pinch,.3f},Home(3.35f)};
        O={Home(.9f),Home(1.12f,{-.2,0,2.2},0,12,0,{{-.2f,-.6f,-.6f,-.6f,-.6f}}),Home(1.6f,{-.2,0,2.2},0,12,0,{{-.2f,-.6f,-.6f,-.6f,-.6f}}),Home(2.2f)};
        G.Holds={{0,0,.55f,1.12f},{0,0,1.86f,2.8f}};
        G.Length=3.45f; G.Lag=.3f; G.Stiff=2.3f;
        break;
    }
    return G;
}
}

FHandKit Kit17()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_apron"); K.Arm=TEXT("SK_Arm_shirt"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast17_trim");
    K.Scale=.82f; K.Tempo=.8f; K.Girth=.93f;
    K.Snap=1.45f; K.Calm=.85f; K.GapLo=.05f; K.GapHi=.3f; K.Flick=2.4f; K.Restless=5;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0x74716e,44,50,TEXT("Weave"),.4f,.88f,0,.35f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x646160,.5f,1.5f);
    Cast(K,TEXT("Band"),TEXT("Cloth"),0x3a3836,1,3);
    Cast(K,TEXT("Stitch"),TEXT("Cloth"),0xaaa6a0,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("Red"),TEXT("Cloth"),0xb8463a,2,2,TEXT("Grain"),.2f,.85f,0,0);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0xc9c3b3,.36f,.36f,TEXT("Shirt"));
    Cast(K,TEXT("Garter"),TEXT("Cloth"),0x232124,.5f,3,TEXT("Weave"),1,.6f);
    Cast(K,TEXT("Shirt"),TEXT("Cloth"),0xc9c3b3,.36f,.36f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0xd6d0c0,.5f,.5f);
    Cast(K,TEXT("Placket"),TEXT("Cloth"),0xcdc7b7,.4f,.4f);
    Cast(K,TEXT("Vest"),TEXT("Cloth"),0x3a3a42,.42f,.42f,TEXT("Weave"),1,.85f);
    Cast(K,TEXT("Button"),TEXT("Hide"),0x16151a,.5f,.5f,TEXT("Grain"),.2f,.35f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("转铅笔"); K.Names[1]=TEXT("划掉一行"); K.Names[2]=TEXT("铅笔掉了");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,8); Often(EFidget::OwnB,6); Often(EFidget::OwnC,3);
    Often(EFidget::Drum,5); Often(EFidget::Count,2); Often(EFidget::Scratch,2); Often(EFidget::Trace,3); Often(EFidget::Rub,1);
    K.Rest[0]={{20.8,17,0},-4,8,6,{.18f,.26f,.18f,.12f,.06f},.45f};
    K.Rest[1]={{21.5,17.4,0},14,9,13,{.36f,.38f,.24f,.16f,-.08f},.35f};
    K.PropAt={19.,-2.4,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Proofreader::Things;
    K.Sign=Proofreader::Sign;
    auto& T=K.Token[0];
    T.Build=Proofreader::Pencil;
    T.At={15.7,6.4,-.66};
    T.Lie=FRotator(0,58,0);
    T.Held=FRotator(0,115,0);
    T.Grip={0,.6,0};
    T.Jitter=1.6f;
    return K;
}
}
