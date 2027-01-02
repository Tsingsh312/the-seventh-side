// 18 糊墙匠. Canvas gloves stiff with paste, a scrap of wallpaper stuck to one.
// Steady, a workman's beat: rubs the dried paste off his finger tips, smooths
// the table with the side of a hand, and spans the tray between two fingers.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Hanger
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A paste pot and a roll of the paper, its end run out.
    S.On(TEXT("SetIronWork")).Disk({21.6,-9.6,-1.01},2.,2.4,28);
    S.On(TEXT("SetPlaster")).Disk({21.6,-9.6,1.3},1.75,.14,28);
    S.On(TEXT("SetOldOak")).Box({21.2,-8.8,2.},{.4,.5,3.2},FRotator(0,20,22));
    S.On(TEXT("SetLinen")).Disk({21.2,6.2,-.1},.9,6.4,18,FRotator(0,0,90));
    S.On(TEXT("SetPaper")).Box({19.4,3.,-.97},{3.2,6.4,.06},FRotator(0,2,0),.01);
    S.On(TEXT("SetGreenGlass"));
    for(int32 I=0;I<5;++I) S.Box({19.4,.6+I*1.2,-.93},{3.,.22,.02},FRotator(0,2,0),0);
}

void Brush(FSet& S,FSet&)
{
    // Origin at the grip; the broad head is toward +X.
    S.On(TEXT("SetOldOak")).Box({.2,0,0},{3.4,.8,.4});
    S.Box({2.2,0,0},{.9,3.2,.6});
    S.On(TEXT("SetCharcoal"));
    for(int32 I=0;I<13;++I) S.Box({3.45,(I-6)*.23,0},{1.7,.18,.34},FRotator(0,(I-6)*1.2,0),.04);
    S.On(TEXT("SetPlaster")).Box({4.3,0,0},{.5,2.8,.36},FRotator::ZeroRotator,.12);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:{
        // 搓干浆糊: the two hands meet and each thumb works at its own finger tips.
        const FCurls A1={{.7f,.55f,.7f,.8f,.9f}}, A2={{.35f,.25f,.6f,.8f,.9f}};
        for(int32 H=0;H<2;++H){
            const float L=H*.13f;
            auto& T=G.Track[H];
            T.Add({.75f+L,A::Pinch,{19.,2.4,4.2},22,-6,48,A2,.3f,1.4f});
            for(int32 K=0;K<6;++K)
                T.Add({.98f+K*.24f+L,A::Pinch,{19.+(K%2?.5:-.3),2.4,4.2},22,-6,K%2?58.f:40.f,K%2?A2:A1,.3f});
            T.Add({2.75f+L,A::Pinch,{19.,3.8,3.},26,-2,30,Open,.6f});
            T.Add(Home(3.5f+L));
        }
        G.Side=0;
        G.Length=3.75f; G.Lag=.8f; G.Stiff=1.3f;
        break;
    }
    case 1:
        // 掌侧抹平: the edge of the hand runs out along the wood, twice.
        G.Side=1;
        M={{.55f,A::Table,{19.2,9.8,2.},28,-6,76,Flat,.1f,1.2f},{.75f,A::Table,{19.2,9.8,.2},28,-6,78,Flat,.1f},
           {1.4f,A::Table,{19.2,14.,.2},20,-4,80,Flat,.1f,0,{.2,-.25}},{1.85f,A::Table,{19.4,10.2,2.4},28,-4,70,Flat,.1f,1.f},
           {2.05f,A::Table,{19.4,10.,.2},28,-6,78,Flat,.1f},{2.75f,A::Table,{19.4,14.6,.2},20,-4,80,Flat,.1f,0,{.2,-.25}},
           {3.f,A::Table,{19.6,14.6,2.},16,2,50,Soft,.3f},Home(3.6f)};
        O={Home(1.f,{-.5,.8,0},8,0,0,{{0,-.1f,-.1f,-.1f,-.1f}}),Home(2.8f,{-.5,.8,0},8,0,0,{{0,-.1f,-.1f,-.1f,-.1f}}),Home(3.4f)};
        G.Length=3.75f; G.Lag=.6f; G.Stiff=1.4f;
        break;
    default:
        // 量盘宽: a fore finger at each rim, held, checked once more.
        for(int32 H=0;H<2;++H){
            const float L=H*.16f;
            G.Track[H]={{.9f+L,A::Tip,{17.2,14.6,4.2},26,-14,36,Finger,.3f,1.6f},
                {1.6f+L,A::Tip,{17.2,14.6,4.2},26,-14,36,Finger,.3f,0,{.6,0}},
                {2.05f+L,A::Tip,{17.4,12.6,5.4},22,-8,44,Finger,.3f,0,{.6,0}},
                {2.5f+L,A::Tip,{17.2,15.,4.},27,-14,34,Finger,.3f,0,{.6,0}},
                {3.2f+L,A::Tip,{17.2,15.,4.},27,-14,34,Finger,.3f},Home(4.1f+L)};
        }
        G.Side=0;
        G.Length=4.35f; G.Lag=.7f; G.Stiff=1.2f;
        break;
    }
    return G;
}
}

FHandKit Kit18()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_apron"); K.Arm=TEXT("SK_Arm_shirt"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast18_trim");
    K.Scale=.9f; K.Tempo=1.02f; K.Girth=1.1f;
    K.Snap=1.f; K.Calm=1.2f; K.GapLo=.3f; K.GapHi=1.f; K.Flick=1.f; K.Restless=3;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0xa1947a,24,28,TEXT("Weave"),1,.96f,0,.3f);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x8a7e66,.4f,1.2f);
    Cast(K,TEXT("Bind"),TEXT("Cloth"),0x5f7a6c,1,3);
    Cast(K,TEXT("Seam"),TEXT("Cloth"),0x665b46,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("Wall"),TEXT("Cloth"),0x6f9080,2,2,TEXT("Weave"),.3f,.8f,0,0);
    Cast(K,TEXT("Stripe"),TEXT("Cloth"),0xd8c898,2,2,TEXT("Weave"),.3f,.8f,0,0);
    Cast(K,TEXT("Paste"),TEXT("Hide"),0xd5cfbd,2,2,TEXT("Grain"),.5f,.35f);
    Cast(K,TEXT("Sleeve"),TEXT("Sleeve"),0x9a9484,.36f,.36f,TEXT("Shirt"));
    Cast(K,TEXT("Shirt"),TEXT("Cloth"),0x9a9484,.36f,.36f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x878172,.5f,.5f);
    Cast(K,TEXT("Apron"),TEXT("Cloth"),0xbcb49c,.24f,.24f,TEXT("Weave"),1,.96f);
    Cast(K,TEXT("Pocket"),TEXT("Cloth"),0xa8a088,.24f,.24f,TEXT("Weave"),1,.96f);
    Cast(K,TEXT("Strap"),TEXT("Cloth"),0x5f7a6c,.3f,.3f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("搓干浆糊"); K.Names[1]=TEXT("掌侧抹平"); K.Names[2]=TEXT("量盘宽");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,6); Often(EFidget::OwnB,7); Often(EFidget::OwnC,5);
    Often(EFidget::Settle,3); Often(EFidget::Turn,3); Often(EFidget::Lift,2); Often(EFidget::Drum,2); Often(EFidget::Lean,1);
    K.SmallOwn=2;
    K.Rest[0]={{21.9,16,0},12,6,22,{.38f,.38f,.24f,.12f,-.04f},.20f};
    K.Rest[1]={{21.2,17.6,0},4,3,2,{-.10f,.12f,.06f,0,-.10f},.55f};
    K.PropAt={21.6,-9.6,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Hanger::Things;
    K.Sign=Hanger::Sign;
    auto& T=K.Token[0];
    T.Build=Hanger::Brush;
    T.At={15.9,8.8,-.7};
    T.Lie=FRotator(0,64,0);
    T.Held=FRotator(0,100,0);
    T.Grip={0,.6,0};
    T.Jitter=.4f;
    return K;
}
}
