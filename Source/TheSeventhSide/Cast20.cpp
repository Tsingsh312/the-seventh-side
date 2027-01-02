// 20 押运队. Hide gloves under riveted iron, one plate a later match, in a
// heavy uniform. Square and deliberate: tosses the lead seal and catches it,
// raps his knuckles round the wood, and holds a lid down that is not there.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Convoy
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // Wire and spare seals, and the waybill under an iron weight.
    S.On(TEXT("SetPaper")).Box({20.8,-4.,-.96},{3.8,5.4,.07},FRotator(0,-7,0),.01);
    S.On(TEXT("CastInk"));
    for(int32 I=0;I<4;++I) S.Box({19.8+.6*I,-4.,-.91},{.12,3.8-.5*I,.02},FRotator(0,-7,0),0);
    S.On(TEXT("SetIronWork")).Box({21.8,-4.4,-.35},{1.4,2.4,1.1},FRotator(0,-7,0));
    S.On(TEXT("SetLead"));
    for(int32 I=0;I<3;++I) S.Disk({19.4+.9*I,7.4+.7*FMath::Sin(I*2.),-1.01},.7,.4,14);
    TArray<FVector> Wire;
    for(int32 I=0;I<=40;++I){
        const double A=I*.31;
        Wire.Add({21.4+1.2*FMath::Cos(A),7.6+1.7*FMath::Sin(A),-.9+I*.004});
    }
    S.On(TEXT("SetSteel")).Tube(Wire,.07,5);
}

void Seal(FSet& S,FSet&)
{
    S.On(TEXT("SetLead")).Disk({0,0,-.35},1.05,.7,20);
    S.Disk({0,0,.35},.66,.14,18);
    S.On(TEXT("SetSteel")).Tube(TArray<FVector>{{-1.,.2,0},{-1.9,.5,0},{-2.4,0,0},{-1.9,-.5,0},{-1.,-.2,0}},.09,6);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 抛铅封: weighed, tossed, caught, tossed, caught, set down.
        G.Side=1;
        M={{.55f,A::Die,{0,0,2.},20,-14,56,Grip,.2f,1.f},{.75f,A::Die,{0,0,0},20,-20,56,Fist,.2f},
           {1.3f,A::Pinch,{18.6,6.4,3.4},24,-6,70,Fist,.2f,.6f},{1.48f,A::Pinch,{18.6,6.4,2.6},24,-12,72,Fist,.2f},
           {1.68f,A::Pinch,{18.6,6.4,4.4},24,4,72,Open,.4f},{2.15f,A::Pinch,{18.6,6.4,3.6},24,-2,74,Open,.4f},
           {2.3f,A::Pinch,{18.6,6.4,2.9},24,-8,72,Fist,.2f},{2.5f,A::Pinch,{18.6,6.4,4.4},24,4,72,Open,.4f},
           {2.97f,A::Pinch,{18.6,6.4,3.6},24,-2,74,Open,.4f},{3.12f,A::Pinch,{18.6,6.4,2.9},24,-8,72,Fist,.2f},
           {3.85f,A::Next,{0,0,0},20,-20,56,Fist,.2f,1.f},{4.05f,A::Next,{0,.4,2.},20,-14,56,Soft,.2f},Home(4.6f)};
        O={Home(1.f,{-.3,-1.,.2},6,0,0,{{.3f,.5f,.55f,.6f,.65f}}),Home(3.6f,{-.3,-1.,.2},6,0,0,{{.3f,.5f,.55f,.6f,.65f}}),Home(4.4f)};
        G.Holds={{0,0,.75f,1.6f},{0,0,1.6f,2.2f,0,3.4f},{0,0,2.2f,2.42f},{0,0,2.42f,3.02f,0,4.2f},{0,0,3.02f,3.85f}};
        G.Length=4.7f; G.Lag=.35f; G.Stiff=1.8f;
        break;
    case 1:{
        // 指节轮叩: a fist on the wood, rolled knuckle by knuckle, one hand then both.
        G.Side=0;
        for(int32 H=0;H<2;++H){
            const float L=H*.2f;
            auto& T=G.Track[H];
            T.Add({.45f+L,A::Table,{19.6,13.,3.4},14,-4,36,Fist,0,1.f});
            for(int32 K=0;K<4;++K){
                T.Add({.68f+K*.34f+L,A::Table,{19.6,13.-K*.4,1.2},14,-18,58.f-K*16,Fist,0});
                T.Add({.84f+K*.34f+L,A::Table,{19.6,13.-K*.4,2.8},14,-6,58.f-K*16,Fist,0});
            }
            T.Add(Home(2.7f+L));
        }
        G.Taps={.68f,1.02f,1.36f,1.7f};
        G.Length=2.95f; G.Lag=.35f; G.Stiff=2.2f;
        break;
    }
    case 2:
        // 按箱盖: both palms come down on the edge of the wood and stay, leaning.
        for(int32 H=0;H<2;++H){
            const float L=H*.09f;
            G.Track[H]={{.7f+L,A::Table,{21.,14.,5.},40,8,0,Flat,.3f,1.f},
                {1.05f+L,A::Table,{20.4,14.,.2},40,-6,0,Flat,.4f,0,{.9,-.5}},
                {2.6f+L,A::Table,{20.4,13.8,.2},40,-6,0,Flat,.4f,0,{1.,-.6}},
                {2.95f+L,A::Table,{20.8,14.,1.6},36,2,6,Soft,.4f},Home(3.6f+L)};
        }
        G.Side=0;
        G.Taps={1.05f};
        G.Length=3.75f; G.Lag=.5f; G.Stiff=1.5f;
        break;
    default:
        // 按住: the same, quicker and shorter, when the guard is carried over.
        for(int32 H=0;H<2;++H)
            G.Track[H]={{.35f,A::Table,{21.,14.4,4.4},56,8,0,Flat,.3f,.6f},{.6f,A::Table,{20.4,13.8,.2},56,-6,0,Flat,.4f,0,{.9,-.5}},
                {1.3f,A::Table,{20.4,14.4,.2},56,-6,0,Flat,.4f,0,{.9,-.5}},Home(1.95f)};
        G.Side=0;
        G.Taps={.58f};
        G.Length=2.05f; G.Stiff=2.f;
        break;
    }
    return G;
}
}

FHandKit Kit20()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_uniform"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast20_trim");
    K.Scale=.93f; K.Tempo=1.05f; K.Girth=1.16f;
    K.Snap=1.3f; K.Calm=1.6f; K.GapLo=.5f; K.GapHi=1.35f; K.Flick=.35f; K.Restless=3;
    Cast(K,TEXT("Hand"),TEXT("Hide"),0x3b444c,15,17,TEXT("Grain"),1,.65f);
    Cast(K,TEXT("Cuff"),TEXT("Hide"),0x2d343b,.25f,.8f,TEXT("Grain"),1,.6f);
    Cast(K,TEXT("Iron"),TEXT("Hide"),0x5c6066,.6f,.6f,TEXT("Grain"),.5f,.42f,1);
    Cast(K,TEXT("New"),TEXT("Hide"),0xa88448,.6f,.6f,TEXT("Grain"),.2f,.28f,1);
    Cast(K,TEXT("Rivet"),TEXT("Hide"),0x9a9da2,1,1,TEXT("Grain"),.1f,.3f,1);
    Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),0x4b5044,.34f,.34f,TEXT("Sleeve"),.5f,.95f,0,.3f);
    Cast(K,TEXT("Cloth"),TEXT("Cloth"),0x464b40,.3f,.3f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Facing"),TEXT("Cloth"),0x3a3f36,.4f,.4f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Flap"),TEXT("Cloth"),0x50554a,.4f,.4f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x3a3f36,.5f,.5f,TEXT("Wool"));
    Cast(K,TEXT("Button"),TEXT("Hide"),0x74777c,.6f,.6f,TEXT("Grain"),.3f,.4f,1);
    Cast(K,TEXT("Belt"),TEXT("Hide"),0x33241a,.3f,.3f,TEXT("Grain"),1,.55f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("抛铅封"); K.Names[1]=TEXT("指节轮叩"); K.Names[2]=TEXT("按箱盖"); K.Names[3]=TEXT("按住");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,6); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,3); Often(EFidget::Clasp,2); Often(EFidget::Lean,2); Often(EFidget::Sweep,1); Often(EFidget::Point,2);
    K.Rest[0]={{22.6,17.2,0},14,6,18,{.38f,.38f,.22f,.10f,-.20f},0};
    K.Rest[1]={{20.8,16.8,0},4,5,8,{.18f,.22f,.12f,.06f,0},.25f};
    K.PropAt={20.8,-4.,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Convoy::Things;
    K.Sign=Convoy::Sign;
    auto& T=K.Token[0];
    T.Build=Convoy::Seal;
    T.At={16.,7.2,-.66};
    T.bUpright=true;
    T.Grip={0,.6,0};
    T.Jitter=.6f;
    return K;
}
}
