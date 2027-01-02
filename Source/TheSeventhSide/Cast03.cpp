// 3 暮光双子. Two people share the far side, one hand each: warm plum on the
// left, cold blue on the right. Never still: they fight over the lit candle,
// shove each other's hand away and play rock, paper, scissors for it.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Twins
{
using namespace Curls;

void Stub(FSet& S,bool bLit)
{
    // Origin half way up: a brass saucer, the wax, and for one of them a flame.
    S.On(TEXT("Brass")).Disk({0,0,-1.6},1.45,.22,24);
    S.Disk({0,0,-1.4},.95,.2,20);
    S.Candle({0,0,-1.2},.7,2.5,false);
    if(!bLit) return;
    const FVector2D Flame[]={{0,0},{.18,.14},{.24,.38},{.19,.7},{.09,1.05},{0,1.32}};
    S.On(TEXT("Fire")).Lathe({0,0,1.45},Flame,14);
}
void Lit(FSet& S,FSet&){Stub(S,true);}
void Dark(FSet& S,FSet&){Stub(S,false);}

void Things(FSet& S,const FHandKit&)
{
    // Spent matches between the two of them.
    for(int32 I=0;I<4;++I){
        const FVector At(20.6+.5*FMath::Sin(I*2.2),-1.5+I*1.1,-.9);
        S.On(TEXT("SetPine")).Box(At,{2.,.16,.16},FRotator(0,20+I*47,0),.02);
        S.On(TEXT("SetCarbon")).Box(At+FRotator(0,20+I*47,0).RotateVector({1.05,0,0}),{.3,.22,.22},FRotator(0,20+I*47,0),.05);
    }
}

FGesture Sign(int32 Which,int32 Variant,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    // The left hand leads. The candle lies at world Y -3.4; the right hand's
    // outward axis is world Y, the left hand's its opposite.
    G.Side=0;
    switch(Which){
    case 0:
        // 抢蜡烛: taken, snatched across, snatched back, set down.
        M={{.5f,A::Die,{0,0,1.8},20,-14,50,Grip,.4f,1.2f},{.7f,A::Die,{0,0,0},20,-18,50,Fist,.4f},
           {1.05f,A::Pinch,{18.4,6.,2.6},26,-10,56,Fist,.4f,.6f},{1.4f,A::Pinch,{18.4,5.2,2.8},24,-10,54,Fist,.4f},
           {1.75f,A::Pinch,{18.4,1.4,3.},18,-8,46,Grip,.4f},{1.95f,A::Pinch,{18.4,1.4,3.},18,-8,46,Fist,.4f},
           {2.35f,A::Pinch,{18.4,6.4,3.},28,-8,60,Fist,.4f},{2.9f,A::Next,{0,0,0},20,-18,50,Fist,.4f,.8f},
           {3.15f,A::Next,{0,.4,1.8},20,-12,50,Soft,.4f},Home(3.7f)};
        O={{.8f,A::Table,{20.,11.,4.4},14,-8,40,Open,.4f,1.f},{1.15f,A::Pinch,{18.4,-3.9,5.2},16,-14,48,Grip,.4f,.6f},
           {1.4f,A::Pinch,{18.4,-4.,5.2},16,-14,48,Fist,.4f},{1.75f,A::Pinch,{18.4,.4,4.4},26,-10,56,Fist,.4f},
           {1.95f,A::Pinch,{18.4,.2,4.4},24,-10,54,Fist,.4f},{2.2f,A::Table,{20.,12.,5.},30,6,40,Open,.4f},
           {2.8f,A::Table,{20.,12.5,4.4},32,2,40,Soft,.4f},Home(3.5f)};
        G.Holds={{0,0,.7f,1.4f},{0,1,1.4f,1.95f},{0,0,1.95f,2.9f}};
        G.Length=3.8f; G.Lag=.4f; G.Stiff=1.7f;
        break;
    case 1:{
        // 推开对方的手: one reaches over, the other shoves it off, then both again.
        FGesture P;
        const FCurls Edge={{-.2f,-.6f,-.7f,-.7f,-.6f}};
        M={{.45f,A::Table,{19.6,11.,5.6},4,2,62,Edge,.2f,1.f},{.75f,A::Table,{19.6,7.9,5.6},0,2,70,Edge,.2f},
           {1.3f,A::Table,{19.6,12.6,5.2},8,2,40,Soft,.4f},{1.6f,A::Table,{19.4,8.4,6.2},10,6,30,Soft,.4f},
           {1.9f,A::Table,{19.4,11.8,6.0},18,4,20,Soft,.4f},Home(2.6f)};
        O={{.5f,A::Table,{19.2,8.4,7.0},8,8,14,Soft,.6f,.8f},{.75f,A::Table,{19.4,13.4,6.2},24,6,30,Open,.6f},
           {1.25f,A::Table,{19.6,10.4,5.8},2,2,66,Edge,.2f},{1.55f,A::Table,{19.6,9.,5.8},0,2,72,Edge,.2f},
           {1.9f,A::Table,{19.8,10.,5.4},6,2,40,Soft,.4f},Home(2.5f)};
        G.Side=Variant;
        G.Taps={.72f,1.52f};
        G.Length=2.7f; G.Lag=.35f; G.Stiff=2.f;
        break;
    }
    case 2:{
        // 猜拳: three pumps, both show; the loser draws its hand back.
        for(int32 H=0;H<2;++H){
            auto& T=G.Track[H];
            T.Add({.4f,A::Table,{19.2,10.4,5.4},14,0,66,Fist,.3f,.6f});
            for(int32 K=0;K<3;++K){
                T.Add({.56f+K*.36f,A::Table,{19.2,10.4,3.2},14,-14,66,Fist,.3f});
                if(K<2) T.Add({.74f+K*.36f,A::Table,{19.2,10.4,5.4},14,0,66,Fist,.3f});
            }
        }
        // Paper wraps the fist on one side, scissors cut the paper on the other.
        const bool Cuts=Variant!=0;
        M.Add({1.7f,A::Table,{19.2,9.6,3.6},14,-10,Cuts?64.f:14.f,Cuts?Two:Open,Cuts?3.f:.7f});
        M.Add({2.35f,A::Table,{19.2,9.,3.8},14,-8,Cuts?64.f:14.f,Cuts?Two:Open,Cuts?3.f:.7f});
        M.Add(Home(3.1f));
        O.Add({1.7f,A::Table,{19.2,9.8,3.4},14,-12,Cuts?16.f:66.f,Cuts?Open:Fist,.5f});
        O.Add({2.05f,A::Table,{19.4,10.2,3.2},14,-12,Cuts?16.f:66.f,Cuts?Open:Fist,.5f});
        O.Add({2.45f,A::Table,{21.,15.6,3.},22,6,30,Curls::Half,.4f,.8f});
        O.Add(Home(3.2f));
        G.Taps={.56f,.92f,1.28f};
        G.Length=3.3f; G.Lag=.35f; G.Stiff=2.f;
        break;
    }
    default:
        // 两手一缩: both draw back as one.
        for(int32 H=0;H<2;++H)
            G.Track[H]={Home(.3f,{-.2,-1.,2.6},0,14,0,{{0,-.25f,-.25f,-.25f,-.25f}}),
                Home(.55f,{1.2,3.,1.6},6,6,8,{{.2f,.5f,.55f,.6f,.65f}},.6f,{-.8,0}),
                Home(1.2f,{1.2,3.,1.4},6,5,8,{{.2f,.5f,.55f,.6f,.65f}},0,{-.8,0}),Home(1.7f)};
        G.Length=1.8f; G.Stiff=2.2f;
        break;
    }
    return G;
}
}

FHandKit Kit03()
{
    FHandKit K={};
    K.Form=EHandForm::TwoPeople;
    K.Body=TEXT("SK_Body_shawl"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast03_trim");
    K.Scale=.83f; K.Tempo=.82f; K.Girth=.97f;
    K.Snap=1.35f; K.Calm=.9f; K.GapLo=.05f; K.GapHi=.35f; K.Flick=1.5f; K.Restless=5;
    auto Dye=[&](uint32 Glove,uint32 Cuff,uint32 Band,uint32 Sleeve,uint32 Cape,uint32 Capelet,uint32 Edge){
        Cast(K,TEXT("Hand"),TEXT("Cloth"),Glove,32,38,TEXT("Weave"),.7f,.9f,0,.45f);
        Cast(K,TEXT("Cuff"),TEXT("Cloth"),Cuff,.4f,1.4f,TEXT("Wool"));
        Cast(K,TEXT("Band"),TEXT("Cloth"),Band,1,3);
        Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),Sleeve,.34f,.34f,TEXT("Sleeve"),.8f,.9f,0,.4f);
        Cast(K,TEXT("Cape"),TEXT("Cloth"),Cape,.3f,.3f,TEXT("Weave"),1,.9f,0,.5f);
        Cast(K,TEXT("Capelet"),TEXT("Cloth"),Capelet,.35f,.35f,TEXT("Weave"),1,.9f,0,.5f);
        Cast(K,TEXT("Edge"),TEXT("Cloth"),Edge,.5f,.5f);
        Cast(K,TEXT("Collar"),TEXT("Cloth"),Cape,.5f,.5f);
        Cast(K,TEXT("Clasp"),TEXT("Hide"),0xc9a05a,.6f,.6f,TEXT("Grain"),.2f,.3f,1);
    };
    Dye(0x8a5a78,0x6e3f60,0xd19a66,0x563250,0x482a42,0x5a3450,0xb98060);
    const TArray<FHandInk> Warm=K.Ink;
    K.Ink.Reset();
    Dye(0x566e92,0x3c5274,0xaec2d6,0x2c3e5c,0x243450,0x30445f,0x8aa2c0);
    K.Other=K.Ink;
    K.Ink=Warm;
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("抢蜡烛"); K.Names[1]=TEXT("推开对方的手"); K.Names[2]=TEXT("猜拳"); K.Names[3]=TEXT("两手一缩");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,8); Often(EFidget::OwnB,7); Often(EFidget::OwnC,7);
    Often(EFidget::Drum,3); Often(EFidget::Settle,1); Often(EFidget::Point,2); Often(EFidget::Scratch,1);
    K.Rest[0]={{20.8,17.8,0},-8,8,14,{.36f,.36f,.22f,.14f,.08f},.35f};
    K.Rest[1]={{21,18.2,0},8,3,8,{-.08f,.14f,.06f,-.02f,-.14f},.60f};
    K.PropAt={20.6,0,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Twins::Things;
    K.Sign=Twins::Sign;
    auto& T=K.Token[0];
    T.Build=Twins::Lit;
    T.At={18.4,-3.4,.6};
    T.bUpright=true;
    T.Grip={0,.7,0};
    T.Jitter=.5f;
    T.Glow=.16f;
    T.Flame={0,0,2.2};
    auto& P=K.Token[1];
    P.Build=Twins::Dark;
    P.At={18.8,3.6,.6};
    P.bUpright=true;
    P.Grip={0,.7,0};
    P.Jitter=.5f;
    return K;
}
}
