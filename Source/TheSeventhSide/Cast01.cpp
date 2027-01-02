// 1 潜星者. Canvas diving gloves with a brass wrist ring, a blanket over the
// shoulders. Slow as a swell: shakes a bottle of starlight to see it, works the
// ring round, and lets both hands ride an old wave.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Diver
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // The cork off the bottle, a loose screw and a coil of air line.
    S.On(TEXT("SetOldOak")).Disk({20.6,-9.6,-1.01},.75,.6,18);
    S.On(TEXT("Brass")).Disk({18.2,-4.4,-1.01},.3,.22,10);
    S.Disk({18.2,-4.4,-.8},.14,.5,8);
    TArray<FVector> Line;
    for(int32 I=0;I<=90;++I){
        const double A=I*.21, R=2.6-I*.012;
        Line.Add({21.8+R*.55*FMath::Cos(A),-1.+R*FMath::Sin(A),-.82+I*.002});
    }
    S.On(TEXT("SetEbony")).Tube(Line,.2,7);
}

void Bottle(FSet& S,FSet&)
{
    // Origin at its middle. The light stands inside a glass waist.
    const FVector2D Foot[]={{0,0},{1.45,0},{1.55,.25},{1.5,.6},{0,.6}};
    const FVector2D Neck[]={{0,0},{1.45,0},{1.2,.5},{.55,.9},{.5,1.6},{.68,1.75},{0,1.75}};
    S.On(TEXT("SetGreenGlass")).Lathe({0,0,-2.2},Foot,24);
    S.Lathe({0,0,.9},Neck,24);
    for(int32 I=0;I<4;++I){
        const double A=UE_DOUBLE_PI*(I+.5)/2;
        S.Tube(TArray<FVector>{{1.42*FMath::Cos(A),1.42*FMath::Sin(A),-1.65},{1.5*FMath::Cos(A),1.5*FMath::Sin(A),-.3},
            {1.42*FMath::Cos(A),1.42*FMath::Sin(A),.95}},.08,6);
    }
    S.On(TEXT("SetColdGlow"));
    S.Ball({0,0,-.35},{.78,.78,.92},FRotator::ZeroRotator,16);
    S.Ball({.45,.3,.55},{.2,.2,.2},FRotator::ZeroRotator,8);
    S.Ball({-.4,-.45,-1.2},{.16,.16,.16},FRotator::ZeroRotator,8);
    S.On(TEXT("SetOldOak")).Disk({0,0,2.6},.52,.6,16);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 摇瓶看光: up off the wood, two slow shakes, held to look, put back.
        G.Side=1;
        M={{.7f,A::Die,{0,0,2.4},18,-10,50,Grip,.4f,1.2f},{.95f,A::Die,{0,0,0},18,-14,50,Fist,.4f},
           {1.75f,A::Pinch,{18.4,5.2,5.6},22,4,62,Grip,.4f,.8f},{2.1f,A::Pinch,{18.4,3.4,6.},16,2,40,Grip,.4f},
           {2.45f,A::Pinch,{18.4,6.4,5.6},28,6,72,Grip,.4f},{2.8f,A::Pinch,{18.4,3.8,6.},18,2,46,Grip,.4f},
           {3.35f,A::Pinch,{17.6,4.2,6.6},24,10,58,Grip,.4f},{4.35f,A::Pinch,{17.6,3.8,6.8},22,12,52,Grip,.4f,0,{-.4,-.4}},
           {5.2f,A::Next,{0,0,0},18,-14,50,Fist,.4f,1.f},{5.5f,A::Next,{0,.4,2.2},18,-8,48,Soft,.4f},Home(6.2f)};
        O={Home(1.6f,{0,0,0},0,0,0,Easy,0,{-.6,-.4}),Home(4.2f,{-.4,-.6,0},5,0,0,{{0,-.1f,-.1f,-.1f,-.1f}},0,{-.6,-.4}),Home(5.2f)};
        G.Holds={{0,0,.95f,5.2f}};
        G.Length=6.3f; G.Lag=1.3f; G.Stiff=.75f;
        break;
    case 1:{
        // 拧腕圈: the left offers its wrist, the right turns the ring back and forth.
        G.Side=0;
        M={{.75f,A::Table,{19.6,7.5,1.6},6,6,20,Soft,.4f,1.4f},{3.7f,A::Table,{19.6,7.6,1.7},6,6,24,Soft,.4f},Home(4.8f)};
        O={{.45f,A::Pinch,{21.,.6,13.},24,-30,36,Soft,.4f,1.f},{.95f,A::Pinch,{20.,-6.6,9.6},24,-34,40,Grip,.4f,1.6f}};
        for(int32 K=0;K<3;++K){
            O.Add({1.35f+K*.6f,A::Pinch,{19.3,-6.8,9.4},36,-30,70,Grip,.4f});
            O.Add({1.65f+K*.6f,A::Pinch,{20.6,-6.5,9.5},16,-36,14,Grip,.4f});
        }
        O.Add({3.75f,A::Pinch,{20.8,-1.,12.},18,-30,30,Soft,.4f});
        O.Add(Home(4.5f));
        G.Taps={2.05f,2.65f};
        G.Length=4.9f; G.Stiff=.85f;
        break;
    }
    default:
        // 随浪起伏: both lift and sink in turn, as if something moved under them.
        for(int32 H=0;H<2;++H){
            const float L=H*.55f;
            G.Track[H]={Home(.7f+L,{-.4,0,2.6},0,8,6,{{0,-.15f,-.15f,-.15f,-.15f}}),
                Home(1.5f+L,{.3,.5,.3},3,-2,-4,{{0,.12f,.14f,.16f,.18f}},0,{.3,-.2}),
                Home(2.3f+L,{-.4,-.2,2.2},-2,7,5,{{0,-.12f,-.12f,-.12f,-.12f}}),
                Home(3.1f+L,{.2,.3,.2},1,-1,-2,{{0,.08f,.1f,.12f,.14f}}),Home(3.9f+L)};
        }
        G.Side=0;
        G.Length=4.5f; G.Lag=1.6f; G.Stiff=.7f;
        break;
    }
    return G;
}
}

FHandKit Kit01()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_blanket"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast01_trim");
    K.Scale=.9f; K.Tempo=1.2f; K.Girth=1.1f;
    K.Snap=.7f; K.Calm=1.4f; K.GapLo=.7f; K.GapHi=1.9f; K.Flick=.4f; K.Restless=2;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0x8f8066,26,30,TEXT("Weave"),1,.96f,0,.3f);
    Cast(K,TEXT("Canvas"),TEXT("Cloth"),0x776a52,.4f,1.2f,TEXT("Weave"),1,.95f);
    Cast(K,TEXT("Brass"),TEXT("Hide"),0xb58d48,.5f,2,TEXT("Grain"),.15f,.34f,1);
    Cast(K,TEXT("Lip"),TEXT("Hide"),0x8f6b34,.5f,2,TEXT("Grain"),.15f,.4f,1);
    Cast(K,TEXT("Screw"),TEXT("Hide"),0xd4b068,1,1,TEXT("Grain"),.1f,.3f,1);
    Cast(K,TEXT("Hole"),TEXT("Hide"),0x1c140c,1,1,TEXT("Grain"),.2f,.8f);
    Cast(K,TEXT("Seam"),TEXT("Cloth"),0x554835,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),0x2b3a46,.34f,.34f,TEXT("Sleeve"),.8f,.9f,0,.4f);
    Cast(K,TEXT("Under"),TEXT("Cloth"),0x2d3a3e,.35f,.35f,TEXT("Wool"));
    Cast(K,TEXT("Blanket"),TEXT("Cloth"),0x76705e,.32f,.32f,TEXT("Wool"),1,.97f,0,.5f);
    Cast(K,TEXT("Stripe"),TEXT("Cloth"),0x8a4636,.4f,.4f,TEXT("Wool"),1,.97f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x35434a,.5f,1.2f,TEXT("Wool"));
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("摇瓶看光"); K.Names[1]=TEXT("拧腕圈"); K.Names[2]=TEXT("随浪起伏");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,6); Often(EFidget::OwnB,5); Often(EFidget::OwnC,6);
    Often(EFidget::Settle,4); Often(EFidget::ChinRest,2); Often(EFidget::Clasp,2); Often(EFidget::Lean,2); Often(EFidget::Trace,1);
    K.SmallOwn=4;
    K.Rest[0]={{20.8,18.2,0},2,5,12,{.24f,.26f,.14f,.06f,-.02f},.35f};
    K.Rest[1]={{21,17.4,0},9,7,14,{.36f,.34f,.22f,.12f,0},.40f};
    K.PropAt={20.6,-9.6,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Diver::Things;
    K.Sign=Diver::Sign;
    auto& T=K.Token[0];
    T.Build=Diver::Bottle;
    T.At={16.,8.6,1.19};
    T.Lie=FRotator(0,20,0);
    T.Held=FRotator(0,20,0);
    T.Grip={0,.9,0};
    T.bUpright=true;
    T.Jitter=.4f;
    T.Glow=.1f;
    T.Flame={0,0,-.2};
    T.Shine=FLinearColor(.55f,.75f,1);
    return K;
}
}
