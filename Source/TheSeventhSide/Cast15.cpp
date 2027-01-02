// 15 当铺伙计. Grey leather, black over-sleeves, a waistcoat with a watch chain.
// Crisp and stop-start: sizes a die between two fingers, riffles pawn tickets,
// clicks the clip of his board.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Clerk
{
using namespace Curls;
constexpr FCurls Narrow={{.4f,.5f,.95f,1,1}}, Wide={{-.35f,-.25f,.95f,1,1}}, Mid={{.15f,.2f,.95f,1,1}};

void Things(FSet& S,const FHandKit&)
{
    // The board of tickets, its brass clip at the far end.
    S.On(TEXT("SetOldOak")).Box({17.9,1.5,-.74},{4.2,5.6,.5});
    S.On(TEXT("SetPaper"));
    for(int32 I=0;I<5;++I) S.Box({17.6+.05*I,1.5+.09*FMath::Sin(I*2.4),-.45+.07*I},{3.1,4.1,.06},FRotator(0,FMath::Sin(I*1.7)*4,0),.01);
    S.On(TEXT("Brass")).Box({19.55,1.5,-.1},{.7,2.6,.5});
    S.Disk({19.55,.5,.05},.22,.3,12);
    S.Disk({19.55,2.5,.05},.22,.3,12);
    S.Tube(TArray<FVector>{{19.4,.8,.2},{18.8,1.,.05},{18.8,2.,.05},{19.4,2.2,.2}},.09,8);
    // A stub of red ink and a stamp.
    S.On(TEXT("SetEbony")).Disk({20.9,-12.4,-1.01},.85,1.1,20);
    S.On(TEXT("Brass")).Disk({20.9,-12.4,.08},.5,.3,16);
    S.On(TEXT("SetEbony")).Ball({20.9,-12.4,.9},{.62,.62,.72},FRotator::ZeroRotator,14);
}

void Ticket(FSet& S,FSet&)
{
    S.On(TEXT("SetOchre")).Box({0,0,0},{2.,3.1,.09},FRotator::ZeroRotator,.01);
    S.On(TEXT("CastInk"));
    for(int32 I=0;I<3;++I) S.Box({-.5+I*.45,0,.055},{.1,2.2-.4*I,.03},FRotator::ZeroRotator,0);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    G.Side=1;
    switch(Which){
    case 0:
        // 比骰子大小: holds the gap up against the far dice, narrows it, widens it.
        M={{.45f,A::Pinch,{17.4,4.4,5.4},30,6,54,Wide,.3f,1.4f},{.7f,A::Pinch,{17.4,4.4,5.4},30,6,54,Wide,.3f},
           {.82f,A::Pinch,{16.4,3.4,6.4},30,8,58,Narrow,.3f},{1.15f,A::Pinch,{16.4,3.4,6.4},30,8,58,Narrow,.3f},
           {1.27f,A::Pinch,{16.4,3.2,6.6},30,8,58,Wide,.3f},{1.55f,A::Pinch,{16.4,3.2,6.6},30,8,58,Mid,.3f},
           {2.35f,A::Pinch,{16.2,2.6,6.6},30,8,62,Mid,.3f},{2.5f,A::Pinch,{17,4,5},28,2,44,Soft,.3f},Home(3.f)};
        O={Home(.7f,{0,0,0},0,0,0,Easy,0,{-1.2,-.4}),Home(2.4f,{0,0,0},0,0,0,Easy,0,{-1.2,-.4}),Home(2.9f)};
        G.Length=3.1f; G.Lag=.4f; G.Stiff=2.2f;
        break;
    case 1:{
        // 翻当票: the left holds the board, the right thumb riffles and draws one.
        M={{.42f,A::Pinch,{17.7,2.5,.9},16,-20,30,Wide,.3f,1.4f}};
        for(int32 K=0;K<6;++K)
            M.Add({.55f+K*.13f,A::Pinch,{17.7,2.5,K%2?1.3:.9},16,-20,30,K%2?FCurls{{-.5f,.55f,.8f,.9f,1}}:FCurls{{.75f,.55f,.8f,.9f,1}},.3f});
        M.Add({1.45f,A::Die,{0,0,0},18,-22,30,Pinch,.3f});
        M.Add({1.85f,A::Pinch,{17.2,4.6,4.8},26,-4,64,Pinch,.3f,.8f});
        M.Add({2.55f,A::Pinch,{17.2,4.8,4.9},26,-4,66,Pinch,.3f});
        M.Add({2.9f,A::Next,{0,0,0},18,-22,30,Pinch,.3f,.6f});
        M.Add(Home(3.45f));
        O={{.45f,A::Pinch,{17.9,3.,-.2},8,-22,12,Grip,.3f,1.2f},{3.f,A::Pinch,{17.9,3.,-.2},8,-22,12,Grip,.3f},Home(3.5f)};
        G.Holds={{0,0,1.45f,2.9f}};
        G.Taps={2.9f};
        G.Length=3.6f; G.Lag=.4f; G.Stiff=2.f;
        break;
    }
    default:
        // 按票夹: three sharp clicks.
        M={{.45f,A::Pinch,{19.4,1.2,2.6},20,-14,24,Grip,.25f,1.5f}};
        for(int32 K=0;K<3;++K){
            M.Add({.62f+K*.34f,A::Pinch,{19.5,1.2,.7},20,-26,24,Fist,.25f});
            M.Add({.8f+K*.34f,A::Pinch,{19.4,1.2,2.6},20,-14,24,Grip,.25f});
        }
        M.Add({1.95f,A::Pinch,{19.4,1.2,2.2},20,-16,24,Grip,.25f});
        M.Add(Home(2.5f));
        O={Home(.8f,{0,0,0},0,0,0,{{0,-.2f,-.2f,-.2f,-.2f}}),Home(2.f)};
        G.Taps={.64f,.98f,1.32f};
        G.Length=2.6f; G.Lag=.35f; G.Stiff=2.4f;
        break;
    }
    return G;
}
}

FHandKit Kit15()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_apron"); K.Arm=TEXT("SK_Arm_shirt"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast15_trim");
    K.Scale=.84f; K.Tempo=1.f; K.Girth=.97f;
    K.Snap=1.5f; K.Calm=1.4f; K.GapLo=.55f; K.GapHi=1.5f; K.Flick=.6f; K.Restless=4;
    Cast(K,TEXT("Hand"),TEXT("Hide"),0x67625e,20,20,TEXT("Grain"),.7f,.5f);
    Cast(K,TEXT("Cuff"),TEXT("Hide"),0x504b47,.3f,.3f,TEXT("Grain"),.7f,.55f);
    Cast(K,TEXT("Bind"),TEXT("Hide"),0x3a3532,.3f,.3f,TEXT("Grain"),.5f,.5f);
    Cast(K,TEXT("Stitch"),TEXT("Cloth"),0xe0d6c4,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("Stud"),TEXT("Hide"),0xb9924e,1,1,TEXT("Grain"),.2f,.32f,1);
    Cast(K,TEXT("Worn"),TEXT("Hide"),0x87807a,1.5f,1.5f,TEXT("Grain"),.5f,.28f);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0xcfc4ae,.36f,.36f,TEXT("Shirt"));
    Cast(K,TEXT("Over"),TEXT("Cloth"),0x29272b,.4f,.4f,TEXT("Weave"),1,.7f,0,.35f);
    Cast(K,TEXT("Shirt"),TEXT("Cloth"),0xcfc4ae,.36f,.36f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0xd8cfbb,.5f,.5f);
    Cast(K,TEXT("Placket"),TEXT("Cloth"),0xd2c8b2,.4f,.4f);
    Cast(K,TEXT("Vest"),TEXT("Cloth"),0x6b3f2c,.42f,.42f,TEXT("Weave"),1,.85f);
    Cast(K,TEXT("Button"),TEXT("Hide"),0xb9924e,.5f,.5f,TEXT("Grain"),.2f,.35f,1);
    Cast(K,TEXT("Chain"),TEXT("Hide"),0xd6ac58,.5f,.5f,TEXT("Grain"),.1f,.25f,1);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("比骰子大小"); K.Names[1]=TEXT("翻当票"); K.Names[2]=TEXT("按票夹");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,6); Often(EFidget::OwnB,6); Often(EFidget::OwnC,6);
    Often(EFidget::Settle,2); Often(EFidget::Count,3); Often(EFidget::Drum,2); Often(EFidget::Clasp,2); Often(EFidget::Point,2);
    K.Rest[0]={{20.8,14.5,0},-2,5,6,{0,.18f,.10f,.04f,-.02f},.25f};
    K.Rest[1]={{21.2,13.8,0},12,10,10,{.36f,.38f,.26f,.18f,.04f},.30f};
    K.PropAt={17.9,1.5,-1.01}; K.PropR=0; K.PropH=0;
    K.SmallOwn=4;
    K.Still=Clerk::Things;
    K.Sign=Clerk::Sign;
    auto& T=K.Token[0];
    T.Build=Clerk::Ticket;
    T.At={17.8,1.5,-.06};
    T.Jitter=.15f;
    return K;
}
}
