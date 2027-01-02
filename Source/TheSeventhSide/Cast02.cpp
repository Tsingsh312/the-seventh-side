// 2 司历官. Beige cotton, ochre over-sleeves and a brown coat, a calendar leaf
// caught in one cuff. Even and orderly: counts days off on the fingers, turns
// the date wheel one notch, tears a corner of paper and folds it.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Almanac
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // The wheel's footing, and the pad of leaves it came from.
    S.On(TEXT("SetOldOak")).Box({18.6,-1.,-.86},{6.4,6.4,.3});
    S.On(TEXT("Brass")).Box({15.55,-1.,-.6},{.3,.5,.24});
    S.On(TEXT("SetPaper"));
    for(int32 I=0;I<6;++I) S.Box({19.8+.03*I,10.6,-.95+.09*I},{3.4,3.,.08},FRotator(0,8+FMath::Sin(I*2.1)*3,0),.01);
    S.On(TEXT("SetCrimson")).Box({21.35,10.35,-.4},{.5,3.,.1},FRotator(0,8,0),.01);
}

void Wheel(FSet& S,FSet&)
{
    // A flat date wheel on a pin: a rim of twelve marks, one of them red.
    S.On(TEXT("SetPine")).Disk({0,0,-.35},2.9,.45,36);
    S.On(TEXT("SetPaper")).Disk({0,0,.1},2.6,.08,36);
    for(int32 I=0;I<12;++I){
        const double A=UE_DOUBLE_PI*I/6;
        S.On(I==0?TEXT("SetCrimson"):TEXT("CastInk")).Box({2.*FMath::Cos(A),2.*FMath::Sin(A),.21},
            {.75,I%3==0?.34:.16,.05},FRotator(0,FMath::RadiansToDegrees(A),0),0);
    }
    S.On(TEXT("Brass")).Disk({0,0,.18},.55,.6,18);
    S.Ball({0,0,.85},{.4,.4,.3},FRotator::ZeroRotator,12);
}

void Slip(FSet& S,FSet&)
{
    S.On(TEXT("SetPaper")).Box({0,0,0},{1.8,1.5,.07},FRotator::ZeroRotator,.01);
    S.On(TEXT("CastInk")).Box({-.2,0,.045},{.14,1.,.02},FRotator::ZeroRotator,0);
    S.Box({.3,0,.045},{.14,.7,.02},FRotator::ZeroRotator,0);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:{
        // 掐指算日子: palm half up, the thumb finds each finger, a second look at one.
        G.Side=1;
        const FVector Up(19,8.6,5.4);
        const FCurls Open5={{0,-.3f,-.3f,-.3f,-.3f}};
        M={{.65f,A::Table,Up,22,14,74,Open5,.5f,1.2f}};
        const int32 Order[]={1,2,3,4,3,3};
        float T=.65f;
        for(int32 K=0;K<6;++K){
            FCurls Touch=Open5;
            Touch.C[Order[K]]=.62f;
            Touch.C[0]=.35f+.13f*Order[K];
            T+=K==4?.5f:.34f;
            M.Add({T,A::Table,Up,22,14,74,Touch,.5f});
            M.Add({T+.14f,A::Table,Up+FVector(0,0,.15),22,14,74,Open5,.5f});
            T+=.14f;
        }
        M.Add({T+.5f,A::Table,Up,22,14,74,Open5,.5f});
        M.Add(Home(T+1.3f));
        G.Length=T+1.4f; G.Lag=.5f; G.Stiff=1.2f;
        break;
    }
    case 1:
        // 拨轮盘一格: two fingers on the pin, one notch, a tap to set it.
        G.Side=0;
        M={{.65f,A::Die,{0,0,2.6},18,-26,34,Pinch,.3f,1.2f},{.9f,A::Die,{0,0,.9},18,-30,34,Pinch,.3f},
           {1.15f,A::Die,{0,0,.8},6,-30,14,Pinch,.3f},{1.65f,A::Die,{0,0,.8},30,-30,58,Pinch,.3f},
           {1.9f,A::Die,{0,0,2.2},28,-24,52,Soft,.3f},{2.25f,A::Tip,{18.6,3.4,1.6},20,-24,30,Finger,.3f},
           {2.4f,A::Tip,{18.6,3.4,.2},20,-26,30,Finger,.3f},{2.6f,A::Tip,{18.6,3.4,1.6},20,-24,30,Finger,.3f},Home(3.4f)};
        O={Home(1.f,{-.6,-2.4,.4},10,0,0,{{0,.1f,.1f,.1f,.1f}},0,{.5,-.3}),Home(2.4f,{-.6,-2.4,.4},10,0,0,{{0,.1f,.1f,.1f,.1f}},0,{.5,-.3}),Home(3.2f)};
        G.Holds={{0,0,1.f,1.75f,30}};
        G.Taps={1.72f,2.4f};
        G.Length=3.5f; G.Lag=.5f; G.Stiff=1.4f;
        break;
    default:
        // 撕角折起来: the left holds the pad, the right tears a corner and creases it.
        G.Side=1;
        O={Home(.9f),{1.7f,A::Pinch,{19.,0.,5.},22,-10,30,Soft,.3f},
           {2.4f,A::Pinch,{19.,-1.2,3.8},26,-10,24,Pinch,.3f,1.f},{2.75f,A::Pinch,{19.,-2.4,4.2},20,-6,10,Pinch,.3f},
           {3.1f,A::Pinch,{19.,-1.2,3.6},28,-12,30,Pinch,.3f},{3.5f,A::Pinch,{19.,-2.2,3.8},22,-8,20,Pinch,.3f},Home(4.4f)};
        M={{.6f,A::Two,{0,0,2.},20,-18,40,Soft,.3f,1.4f},{.85f,A::Two,{0,0,0},20,-22,40,Pinch,.3f},
           {1.2f,A::Two,{0,0,.4},20,-20,42,Pinch,.3f},{1.34f,A::Pinch,{19.,8.8,3.4},30,-8,58,Pinch,.3f,.8f},
           {2.4f,A::Pinch,{19.,6.6,4.},26,-10,50,Pinch,.3f,1.f},{2.75f,A::Pinch,{19.,6.,3.4},18,-16,30,Pinch,.3f},
           {3.1f,A::Pinch,{19.,6.6,4.},28,-10,54,Pinch,.3f},{3.9f,A::TwoNext,{0,0,0},20,-22,40,Pinch,.3f,1.f},
           {4.15f,A::TwoNext,{0,.4,2.},20,-16,40,Soft,.3f},Home(4.8f)};
        G.Holds={{1,0,.85f,3.9f}};
        G.Length=4.9f; G.Lag=.6f; G.Stiff=1.2f;
        break;
    }
    return G;
}
}

FHandKit Kit02()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Watch_body"); K.Arm=TEXT("SK_Arm_shirt"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast02_trim");
    K.Scale=.84f; K.Tempo=1.05f; K.Girth=.97f;
    K.Snap=1.05f; K.Calm=1.35f; K.GapLo=.45f; K.GapHi=.95f; K.Flick=.8f; K.Restless=3;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0xa8997c,34,40,TEXT("Weave"),.6f,.92f,0,.4f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x97876a,.4f,1.2f,TEXT("Weave"),.8f);
    Cast(K,TEXT("Band"),TEXT("Cloth"),0x8a5a2c,1,3,TEXT("Weave"),.6f);
    Cast(K,TEXT("Paper"),TEXT("Cloth"),0xd9ceb2,1,1,TEXT("Weave"),.2f,.85f,0,0);
    Cast(K,TEXT("Red"),TEXT("Cloth"),0x9a3b2e,1,1,TEXT("Weave"),.2f,.85f,0,0);
    Cast(K,TEXT("Ink"),TEXT("Cloth"),0x3a322a,1,1,TEXT("Weave"),0,.8f,0,0);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0xbdb29a,.36f,.36f,TEXT("Shirt"));
    Cast(K,TEXT("Over"),TEXT("Cloth"),0x94602c,.4f,.4f,TEXT("Weave"),1,.85f,0,.4f);
    Cast(K,TEXT("Garter"),TEXT("Hide"),0x4e3218,.4f,.4f,TEXT("Grain"),.6f,.55f);
    Cast(K,TEXT("HandTweed"),TEXT("Cloth"),0x5c4430,.34f,.34f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("HandMelton"),TEXT("Cloth"),0x5c4430,.34f,.34f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("HandScarf"),TEXT("Cloth"),0x9b6d36,.4f,.4f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("HandButton"),TEXT("Hide"),0x3a2a1c,.5f,.5f,TEXT("Grain"),.4f,.45f);
    Cast(K,TEXT("HandHorn"),TEXT("Hide"),0x6a4e2e,.5f,.5f,TEXT("Grain"),.4f,.35f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("掐指算日子"); K.Names[1]=TEXT("拨轮盘一格"); K.Names[2]=TEXT("撕角折起来");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,6); Often(EFidget::OwnB,7); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,3); Often(EFidget::Drum,2); Often(EFidget::Trace,3); Often(EFidget::Clasp,2); Often(EFidget::Point,1);
    K.SmallOwn=1;
    K.Rest[0]={{20.8,17.4,0},-3,6,1,{0,.14f,.04f,.02f,.04f},.20f};
    K.Rest[1]={{20.8,17.4,0},3,6,4,{.06f,.20f,.12f,.06f,.04f},.20f};
    K.PropAt={18.6,-1.,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Almanac::Things;
    K.Sign=Almanac::Sign;
    auto& T=K.Token[0];
    T.Build=Almanac::Wheel;
    T.At={18.6,-1.,-.36};
    T.bUpright=true;
    T.bDial=true;
    T.Jitter=0;
    auto& P=K.Token[1];
    P.Build=Almanac::Slip;
    P.At={19.3,9.6,-.36};
    P.Lie=FRotator(0,8,0);
    P.Held=FRotator(0,90,0);
    P.Grip={0,.6,0};
    P.Jitter=.3f;
    return K;
}
}
