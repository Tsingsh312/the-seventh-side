// 14 补网人. Thick knit, oilskin and a bib apron. Never stops netting: small,
// quick loops with a shuttle, knots jerked tight, and a sudden halt to think.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Netter
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A piece of net lying where the hands work, corks along one edge.
    S.On(TEXT("SetRope"));
    for(int32 I=0;I<=6;++I){
        const double X=16.6+I*.82;
        TArray<FVector> Line;
        for(int32 K=0;K<=12;++K) Line.Add({X+.16*FMath::Sin(K*1.9+I),-6.+K*.78,-.93+.05*FMath::Sin(K*2.3+I*1.4)});
        S.Tube(Line,.055,5);
    }
    for(int32 K=0;K<=12;K+=2){
        TArray<FVector> Line;
        for(int32 I=0;I<=6;++I) Line.Add({16.6+I*.82,-6.+K*.78+.2*FMath::Sin(I*2.1+K),-.91});
        S.Tube(Line,.055,5);
    }
    S.On(TEXT("SetPine"));
    for(int32 K=1;K<12;K+=3) S.Ball({21.7,-6.+K*.78,-.65},{.42,.6,.36},FRotator::ZeroRotator,10);
    // The ball the twine comes off.
    S.On(TEXT("SetRope")).Ball({20.8,11.6,.05},{1.2,1.2,1.05},FRotator::ZeroRotator,16);
    TArray<FVector> Wound;
    for(int32 I=0;I<=60;++I){
        const double A=I*.42, B=-1.1+I*.037;
        Wound.Add(FVector(20.8,11.6,.05)+FVector(1.22*FMath::Cos(A)*FMath::Cos(B),1.22*FMath::Sin(A)*FMath::Cos(B),1.07*FMath::Sin(B)));
    }
    S.Tube(Wound,.07,5);
}

void Shuttle(FSet& S,FSet&)
{
    const FVector2D Outline[]={{2.3,0},{1.4,.5},{-1.6,.6},{-2.1,.35},{-1.5,0},{-2.1,-.35},{-1.6,-.6},{1.4,-.5}};
    S.On(TEXT("SetOldOak")).Slab({0,0,-.12},Outline,.24);
    S.On(TEXT("SetRope"));
    for(int32 I=0;I<5;++I) S.Box({-.9+I*.34,0,0},{.16,1.02,.34});
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:{
        // 织网: the left holds the mesh, the right passes the shuttle round four times.
        G.Side=1;
        M={{.42f,A::Die,{0,0,1.8},24,-18,20,Grip,.4f,1.f},{.6f,A::Die,{0,0,0},24,-22,20,Pinch,.4f}};
        O={{.55f,A::Pinch,{19.2,2.4,0},14,-18,26,Pinch,.4f,1.2f}};
        for(int32 K=0;K<4;++K){
            const float T=.86f+K*.5f;
            M.Add({T,A::Pinch,{18.9,2.2,.7},18,-16,44,Pinch,.4f,.8f});
            M.Add({T+.17f,A::Pinch,{20.1,4.6,1.8},24,-6,14,Pinch,.4f});
            M.Add({T+.33f,A::Pinch,{18.6,7.6,4.2},32,6,-8,Pinch,.4f,.7f});
            O.Add({T+.17f,A::Pinch,{19.2,2.4,0},14,-18,26,Pinch,.4f});
            O.Add({T+.36f,A::Pinch,{19.1,2.8,.9},14,-16,20,Pinch,.4f});
        }
        M.Add({3.15f,A::Next,{0,0,0},24,-22,20,Pinch,.4f,.8f});
        M.Add({3.35f,A::Next,{0,.4,2},24,-14,20,Soft,.4f});
        M.Add(Home(3.95f));
        O.Add({3.05f,A::Pinch,{19.2,2.4,0},14,-18,26,Pinch,.4f});
        O.Add(Home(3.8f));
        G.Holds={{0,0,.6f,3.15f}};
        G.Length=4.f; G.Lag=.6f; G.Stiff=1.7f;
        break;
    }
    case 1:
        // 扯紧结: both pinch the thread and jerk it apart, twice.
        G.Side=0;
        for(int32 H=0;H<2;++H){
            const float L=H*.05f;
            G.Track[H]={{.45f+L,A::Pinch,{18.9,2.8,1.4},14,-14,30,Pinch,.4f,1.2f},
                {.72f+L,A::Pinch,{18.9,2.7,1.1},14,-16,30,Pinch,.4f},
                {.84f+L,A::Pinch,{18.9,6.2,3.4},26,-8,52,Fist,.4f,.5f},
                {1.08f+L,A::Pinch,{18.9,3.8,2.2},20,-12,42,Pinch,.4f},
                {1.2f+L,A::Pinch,{18.9,7.2,3.6},28,-6,56,Fist,.4f},
                {1.75f+L,A::Pinch,{18.9,7.,3.4},28,-6,54,Fist,.4f},
                {2.05f+L,A::Pinch,{19.,2.4,1.2},14,-14,28,Soft,.4f},Home(2.6f+L)};
        }
        G.Length=2.7f; G.Lag=.5f; G.Stiff=2.1f;
        break;
    default:
        // 梭子停住: the shuttle stops in the air while the other hand drums once.
        G.Side=1;
        M={{.42f,A::Die,{0,0,1.8},24,-18,20,Grip,.4f,1.f},{.6f,A::Die,{0,0,0},24,-22,20,Pinch,.4f},
           {1.f,A::Pinch,{18.4,6.4,5.2},30,0,30,Pinch,.4f,1.f},
           {2.45f,A::Pinch,{18.4,6.4,5.2},30,0,30,Pinch,.4f},
           {2.62f,A::Pinch,{18.4,6.,5.8},30,4,40,Pinch,.4f},
           {3.1f,A::Next,{0,0,0},24,-22,20,Pinch,.4f,.8f},Home(3.7f)};
        O={Home(1.2f),Home(1.38f,{0,0,0},0,0,0,{{0,.55f,0,0,0}}),Home(1.55f),
           Home(1.72f,{0,0,0},0,0,0,{{0,.55f,0,0,0}}),Home(1.9f),Home(2.1f,{0,0,0},0,0,0,{{0,0,.6f,0,0}}),Home(2.35f)};
        G.Holds={{0,0,.6f,3.1f}};
        G.Length=3.8f; G.Stiff=1.4f;
        break;
    }
    return G;
}
}

FHandKit Kit14()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_apron"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast14_trim");
    K.Scale=.9f; K.Tempo=.85f; K.Girth=1.1f;
    K.Snap=1.15f; K.Calm=.95f; K.GapLo=.1f; K.GapHi=.45f; K.Flick=1.8f; K.Restless=5;
    // Navy wool, a fisherman's oilskin, a tarred apron.
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0x5b7488,28.5f,34.6f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x70899a,.27f,1.5f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Twine"),TEXT("Cloth"),0xd9c39a,2,6,TEXT("Weave"),1,.9f);
    Cast(K,TEXT("Darn"),TEXT("Cloth"),0xa9713f,2.4f,2.4f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),0x6d6a38,.34f,.34f,TEXT("Sleeve"),.5f,.5f,0,.25f);
    Cast(K,TEXT("Shirt"),TEXT("Cloth"),0x4e6374,.35f,.35f,TEXT("Wool"));
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x5b7488,.5f,1.2f,TEXT("Wool"));
    Cast(K,TEXT("Apron"),TEXT("Hide"),0x8a7536,.2f,.2f,TEXT("Grain"),.6f,.46f);
    Cast(K,TEXT("Pocket"),TEXT("Hide"),0x7b682f,.2f,.2f,TEXT("Grain"),.6f,.5f);
    Cast(K,TEXT("Strap"),TEXT("Hide"),0x4d3a22,.25f,.25f,TEXT("Grain"),1,.6f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("织网"); K.Names[1]=TEXT("扯紧结"); K.Names[2]=TEXT("梭子停住");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,9); Often(EFidget::OwnB,5); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,2); Often(EFidget::Drum,3); Often(EFidget::Rub,2); Often(EFidget::Scratch,1);
    K.Rest[0]={{20.8,17.5,0},0,8,5,{.22f,.28f,.20f,.14f,.12f},.50f};
    K.Rest[1]={{21.5,14.5,0},13,9,12,{.38f,.38f,.26f,.18f,.02f},.45f};
    K.PropAt={19.,0,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Netter::Things;
    K.Sign=Netter::Sign;
    auto& T=K.Token[0];
    T.Build=Netter::Shuttle;
    T.At={15.9,9.,-.86};
    T.Lie=FRotator(0,58,0);
    T.Held=FRotator(0,82,0);
    T.Grip={0,.6,0};
    K.Cords={{5,1,FVector::ZeroVector,FVector::ZeroVector,.075f,.7f},
             {1,0,FVector::ZeroVector,FVector(19.9,-3.4,-.9),.075f,0}};
    return K;
}
}
