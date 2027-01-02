// 19 拴船人. Rough hide with rope twice round each wrist, a heavy cape. Slow
// and heavy-handed: ties a knot and picks it out again, tries the line with two
// hauls, and takes a turn of it round the other wrist.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Mooring
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // A flat coil and the iron ring it was made fast to.
    TArray<FVector> Line;
    for(int32 I=0;I<=150;++I){
        const double A=I*.25, R=1.1+I*.012;
        Line.Add({21.8+R*.62*FMath::Cos(A),9.+R*FMath::Sin(A),-.76});
    }
    S.On(TEXT("SetRope")).Tube(Line,.25,7);
    TArray<FVector> Ring;
    for(int32 I=0;I<18;++I){
        const double A=UE_DOUBLE_PI*2*I/18;
        Ring.Add({21.4+1.3*FMath::Cos(A),-9.6+1.3*FMath::Sin(A),-.7});
    }
    S.On(TEXT("SetRust")).Tube(Ring,.34,9,true);
}

void Knot(FSet& S,FSet&)
{
    // An overhand knot, drawn as the trefoil it makes.
    TArray<FVector> Path;
    for(int32 I=0;I<48;++I){
        const double A=UE_DOUBLE_PI*2*I/48;
        Path.Add({.46*(FMath::Sin(A)+2*FMath::Sin(2*A)),.46*(FMath::Cos(A)-2*FMath::Cos(2*A)),.46*-FMath::Sin(3*A)});
    }
    S.On(TEXT("SetRope")).Tube(Path,.34,8,true);
}

FGesture Sign(int32 Which,int32,const FHandKit&)
{
    using A=EAt;
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 打结解开: both on the knot, the right turns the end through and then picks it out.
        G.Side=1;
        M={{.6f,A::Die,{0,0,2.},22,-14,42,Grip,.3f,1.f},{.85f,A::Die,{0,0,0},22,-20,42,Pinch,.3f},
           {1.4f,A::Pinch,{18.6,2.4,3.6},30,-6,20,Pinch,.3f,.8f},{1.9f,A::Pinch,{19.2,1.,2.6},16,-14,70,Pinch,.3f,1.2f},
           {2.4f,A::Pinch,{18.4,3.8,3.4},34,-8,46,Fist,.3f},{3.f,A::Pinch,{18.6,2.6,3.},18,-14,30,Pinch,.3f,.8f},
           {3.6f,A::Pinch,{18.6,4.4,2.6},32,-10,52,Pinch,.3f},{4.2f,A::Next,{0,0,0},22,-20,42,Pinch,.3f,.8f},
           {4.45f,A::Next,{0,.4,2.},22,-14,42,Soft,.3f},Home(5.2f)};
        O={{.9f,A::Pinch,{18.9,2.9,2.},14,-16,30,Pinch,.3f,1.2f},{1.9f,A::Pinch,{19.,2.6,2.8},18,-12,40,Fist,.3f},
           {2.4f,A::Pinch,{18.8,4.,2.4},24,-14,34,Fist,.3f},{3.f,A::Pinch,{19.,3.6,2.8},16,-14,28,Pinch,.3f},
           {4.f,A::Pinch,{19.,4.4,2.},20,-14,34,Pinch,.3f},Home(5.f)};
        G.Holds={{0,0,.85f,4.2f,120}};
        G.Length=5.3f; G.Lag=.9f; G.Stiff=1.f;
        break;
    case 1:
        // 试松紧: both take the line and haul apart, ease, haul again.
        for(int32 H=0;H<2;++H){
            const float L=H*.07f;
            G.Track[H]={{.65f+L,A::Pinch,{19.,8.,1.4},12,-16,40,Fist,.2f,1.4f},
                {1.f+L,A::Pinch,{19.,8.,1.2},12,-18,40,Fist,.2f},
                {1.4f+L,A::Pinch,{19.4,12.6,2.6},24,-6,56,Fist,.2f,0,{-.7,0}},
                {1.75f+L,A::Pinch,{19.4,12.8,2.6},24,-6,56,Fist,.2f,0,{-.7,0}},
                {2.15f+L,A::Pinch,{19.,9.2,1.6},14,-16,44,Fist,.2f},
                {2.5f+L,A::Pinch,{19.4,13.6,2.8},26,-4,58,Fist,.2f,0,{-.9,0}},
                {2.9f+L,A::Pinch,{19.4,13.4,2.8},26,-4,58,Fist,.2f,0,{-.9,0}},Home(3.7f+L)};
        }
        G.Side=0;
        G.Taps={1.4f,2.5f};
        G.Length=3.85f; G.Lag=.5f; G.Stiff=1.5f;
        break;
    case 2:{
        // 绕回手腕: the right brings the knot round the left wrist, one full turn.
        G.Side=1;
        O={{.75f,A::Table,{20.4,10.4,3.2},76,4,30,Curls::Half,.2f,1.2f},{3.3f,A::Table,{20.4,10.4,3.2},76,4,30,Curls::Half,.2f},Home(4.4f)};
        M={{.6f,A::Die,{0,0,2.},22,-14,42,Grip,.3f,1.f},{.85f,A::Die,{0,0,0},22,-20,42,Fist,.3f}};
        // World spot of the other wrist, seen from this side: outward is negated.
        const FVector Ring[]={{25.6,-2.,11.6},{25.8,-6.6,16.4},{26.,-12.6,16.4},{26.,-15.4,11.6},{26.,-9.,18.},{25.6,-1.6,13.}};
        for(int32 K=0;K<6;++K) M.Add({1.35f+K*.33f,A::Pinch,Ring[K],30,-8,50,Fist,.3f,.4f});
        M.Add({3.4f,A::Pinch,{22.,2.,14.},26,-10,40,Fist,.3f});
        M.Add({3.75f,A::Next,{0,0,0},22,-20,42,Fist,.3f,1.f});
        M.Add({4.f,A::Next,{0,.4,2.},22,-14,42,Soft,.3f});
        M.Add(Home(4.7f));
        G.Holds={{0,0,.85f,3.65f}};
        G.Length=4.8f; G.Lag=.8f; G.Stiff=1.15f;
        break;
    }
    default:
        // 拽绳: one hard haul.
        for(int32 H=0;H<2;++H)
            G.Track[H]={{.3f,A::Pinch,{19.,9.,1.6},14,-16,44,Fist,.2f},{.45f,A::Pinch,{19.,8.6,1.4},12,-18,42,Fist,.2f},
                {.75f,A::Pinch,{19.6,14.,3.2},28,-4,60,Fist,.2f,0,{-1.,0}},
                {1.25f,A::Pinch,{19.6,13.8,3.1},28,-4,60,Fist,.2f,0,{-1.,0}},Home(1.9f)};
        G.Side=0;
        G.Taps={.75f};
        G.Length=2.f; G.Stiff=1.8f;
        break;
    }
    return G;
}
}

FHandKit Kit19()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_cape"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_stout"); K.Trim=TEXT("SK_Cast19_trim");
    K.Scale=.92f; K.Tempo=1.22f; K.Girth=1.14f;
    K.Snap=.78f; K.Calm=1.3f; K.GapLo=.55f; K.GapHi=1.5f; K.Flick=.5f; K.Restless=3;
    Cast(K,TEXT("Hand"),TEXT("Hide"),0x4d5030,13,15,TEXT("Grain"),1,.7f);
    Cast(K,TEXT("Cuff"),TEXT("Hide"),0x3b3e24,.25f,.8f,TEXT("Grain"),1,.7f);
    Cast(K,TEXT("Rope"),TEXT("Cloth"),0xb59c6c,.8f,7,TEXT("Weave"),1,1);
    Cast(K,TEXT("Seam"),TEXT("Cloth"),0xc6ad72,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),0x363d3c,.34f,.34f,TEXT("Sleeve"),.9f,.95f,0,.35f);
    Cast(K,TEXT("Cape"),TEXT("Cloth"),0x303738,.28f,.28f,TEXT("Wool"),1,.95f);
    Cast(K,TEXT("Capelet"),TEXT("Hide"),0x4a3b2a,.2f,.2f,TEXT("Grain"),1,.6f);
    Cast(K,TEXT("Edge"),TEXT("Hide"),0x5a442c,.3f,.3f,TEXT("Grain"),1,.6f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x3a4142,.5f,1.2f,TEXT("Wool"));
    Cast(K,TEXT("Clasp"),TEXT("Hide"),0x6c6e70,.6f,.6f,TEXT("Grain"),.3f,.45f,1);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("打结解开"); K.Names[1]=TEXT("试松紧"); K.Names[2]=TEXT("绕回手腕"); K.Names[3]=TEXT("拽绳");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,6); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,3); Often(EFidget::Rub,2); Often(EFidget::Lean,2); Often(EFidget::Clasp,1); Often(EFidget::Drum,1);
    K.Rest[0]={{21,17.8,0},0,7,7,{.22f,.28f,.18f,.12f,.08f},.20f};
    K.Rest[1]={{21,17.8,0},11,7,18,{.38f,.38f,.26f,.14f,-.08f},.20f};
    K.PropAt={21.8,9.,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Mooring::Things;
    K.Sign=Mooring::Sign;
    auto& T=K.Token[0];
    T.Build=Mooring::Knot;
    T.At={18.2,0,-.22};
    T.bUpright=true;
    T.Grip={0,.8,0};
    T.Jitter=.6f;
    K.Cords={{1,5,FVector::ZeroVector,FVector::ZeroVector,.24f,2.4f},{2,5,FVector::ZeroVector,FVector::ZeroVector,.24f,2.4f}};
    return K;
}
}
