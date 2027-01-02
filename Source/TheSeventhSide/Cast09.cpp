// 9 借时者. Thin ink-green calf with brass stitching, striped sleeves, three
// watches up the left wrist, a small hourglass. Looks at the time, turns the
// glass over, and taps a watch face when kept waiting.
#include "RivalHandKit.h"

namespace DiceTable
{
namespace Lender
{
using namespace Curls;

FGesture Sign(int32 Which,int32 Variant,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 抬腕看表: the watched wrist brought up and round, then tilted to read.
        G.Side=0;
        M={{.7f,A::Table,{21.6,11.,10.},56,10,8,Curls::Half,.3f,1.6f,{-.6,0}},{1.1f,A::Table,{21.4,9.4,10.8},66,16,-6,Curls::Half,.3f,0,{-1.,0}},
           {2.f,A::Table,{21.4,9.4,10.8},68,16,-2,Soft,.3f,0,{-1.,0}},{2.4f,A::Table,{21.4,9.8,10.2},62,12,22,Curls::Half,.3f},Home(3.3f)};
        O={Home(1.f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(2.6f)};
        G.Length=3.4f; G.Lag=.5f; G.Stiff=1.2f;
        break;
    case 1:
        // 倒沙漏: lifts it, turns it over, sets it running again.
        G.Side=0;
        M={{.7f,A::Die,{0,0,3.4},20,-20,34,Open,.5f,1.6f},{.98f,A::Die,{0,0,0},20,-20,48,Grip,.2f},
           {1.5f,A::Die,{.4,-1.4,6.},18,-12,60,Grip,.2f},{2.1f,A::Die,{.4,-1.4,6.2},18,-12,60,Grip,.2f},
           {2.7f,A::Die,{0,0,0},20,-20,48,Grip,.2f},{2.95f,A::Die,{0,0,3.6},20,-16,34,Soft,.4f},Home(3.9f)};
        O={Home(1.f,{-.3,-.3,0},3,0,0,{{.1f,.15f,.15f,.15f,.15f}}),Home(3.4f)};
        G.Holds={{0,0,.98f,2.7f,180}};
        G.Taps={2.7f};
        G.Length=4.f; G.Lag=.5f; G.Stiff=1.2f;
        break;
    case 2:
        // 敲敲表面: the left wrist offered, and one finger raps the middle watch.
        G.Side=1;
        G.bOnOther=true;
        O={{.7f,A::Table,{18.4,8.6,2.6},52,2,6,Curls::Half,.3f,1.4f},{2.5f,A::Table,{18.4,8.6,2.6},52,2,6,Curls::Half,.3f},Home(3.5f)};
        M={{.8f,A::Darn,{0,0,4.2},24,-14,20,Finger,.3f,1.6f}};
        for(int32 K=0;K<3;++K){
            M.Add({1.05f+K*.36f,A::Darn,{0,0,2.1},24,-17,20,Finger,.3f});
            M.Add({1.23f+K*.36f,A::Darn,{0,0,3.8},24,-11,20,Finger,.3f});
            G.Taps.Add(1.05f+K*.36f);
        }
        M.Add({2.5f,A::Table,{21.4,13.,8.},44,-6,46,Soft,.4f});
        M.Add(Home(3.4f));
        G.Length=3.6f; G.Lag=.5f; G.Stiff=1.5f;
        break;
    default:
        G.Side=0;
        if(!Variant){
            // 借时: the wrist snapped up to the face, as if taking a minute off it.
            M={{.34f,A::Table,{21.6,11.,9.6},64,14,-2,Fist,.3f,1.2f,{-.8,0}},{.86f,A::Table,{21.4,11.6,10.2},70,18,-8,Fist,.3f,0,{-.8,0}},Home(1.5f)};
            G.Nudges={{0,.2f,1.2f,{0,0,.5},FRotator(0,60,0)}};
            G.Taps={.34f};
            G.Length=1.6f; G.Stiff=2.4f;
        }else{
            // 沙漏倒回: the glass goes over and back of its own accord, and the
            // hand that reached for it is pulled away.
            M={{.3f,A::Die,{.6,-1.,2.4},20,-18,40,Grip,.4f},{.48f,A::Die,{2.2,-4.2,7.4},2,10,46,Open,1.f},
               {.9f,A::Die,{2.4,-4.4,7.6},0,12,48,Open,1.f},Home(1.6f)};
            O={Home(.4f,{0,0,0},-4,4,0,{{-.2f,-.3f,-.3f,-.3f,-.3f}}),Home(1.4f)};
            G.Nudges={{0,.22f,.98f,{0,0,1.4},FRotator(0,0,180)}};
            G.Length=1.7f; G.Stiff=2.4f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit09()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Boss09_body"); K.Arm=TEXT("SK_Boss09_arm");
    K.Hand=TEXT("SK_Boss09_hand"); K.Second=TEXT("SK_Boss09_left");
    K.Scale=.86f; K.Tempo=1.f; K.Girth=.96f;
    K.Snap=1.f; K.Calm=1.05f; K.GapLo=.35f; K.GapHi=1.25f; K.Flick=1.f; K.Restless=3;
    // Dyed a deep ink green and stitched in brass, unmistakably leather.
    Cast(K,TEXT("TimeCalf"),TEXT("Hide"),0x17403a,13,20,TEXT("Grain"),.9f,.46f);
    Cast(K,TEXT("TimeCalfWear"),TEXT("Hide"),0x27564c,13,20,TEXT("Grain"),.7f,.34f);
    Cast(K,TEXT("TimeStripe"),TEXT("Cloth"),0xb09a76,.4f,.4f);
    Cast(K,TEXT("TimeTwill"),TEXT("Cloth"),0x494443,.35f,.35f);
    Cast(K,TEXT("Flannel"),TEXT("Cloth"),0xd7ccb2,4,4,TEXT("Weave"),.3f);
    Metal(K,TEXT("Bronze"),0xd2b070,.34f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.38f);
    Metal(K,TEXT("Iron"),0x687078,.4f);
    Hard(K,TEXT("Ebony"),0x312529,.4f);
    Hard(K,TEXT("Ink"),0x202837,.5f);
    Hard(K,TEXT("SmokeGlass"),0x7f979c,.08f);
    Cast(K,TEXT("Sand"),TEXT("Cloth"),0xd4a96e,2,2,TEXT("Weave"),1,.9f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Bored=EFidget::OwnC;
    K.Names[0]=TEXT("抬腕看表"); K.Names[1]=TEXT("倒沙漏"); K.Names[2]=TEXT("敲表面"); K.Names[3]=TEXT("借时");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,3);
    Often(EFidget::Settle,3); Often(EFidget::Drum,3); Often(EFidget::Count,2); Often(EFidget::Clasp,1); Often(EFidget::Lean,1);
    K.Rest[0]={{20.8,19.4,0},8,4,22,{.38f,.32f,.16f,.04f,-.06f},.40f};
    K.Rest[1]={{20.8,22.4,0},2,6,20,{.38f,.36f,.24f,.10f,0},.40f};
    K.DarnHand=0;
    K.Spot={0,-1.9,4.6};
    Model(K,TEXT("SM_Boss09_hourglass"),{16.34,-24.4,-1.01},{0,0,3.36});
    K.Token[0].bFlip=true;
    K.Token[0].Detent=180;
    K.Sign=Lender::Sign;
    return K;
}
}
