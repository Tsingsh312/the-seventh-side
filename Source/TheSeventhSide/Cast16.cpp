// 16 验票员. White gloves and a navy uniform with one button gone. Brisk and
// square: works the punch twice on nothing, pulls a cuff straight, and holds
// out a palm for you to get on with it.
#include "RivalHandKit.h"
#include "Scenery.h"

namespace DiceTable
{
namespace Inspector
{
using namespace Curls;

void Things(FSet& S,const FHandKit&)
{
    // Stubs torn and stacked, a few dots punched out of them.
    for(int32 I=0;I<4;++I){
        S.On(I%2?TEXT("SetOchre"):TEXT("SetPaper")).Box({19.4+.25*I,-3.+.35*FMath::Sin(I*2.),-.96+.09*I},
            {2.,3.6,.08},FRotator(0,-8+I*6,0),.01);
    }
    S.On(TEXT("CastInk")).Box({19.9,-2.7,-.58},{.12,2.4,.02},FRotator(0,10,0),0);
    S.On(TEXT("SetOchre"));
    for(int32 I=0;I<9;++I) S.Disk({17.6+.9*FMath::Sin(I*2.3),-5.4+1.3*FMath::Cos(I*1.7),-1.01},.22,.05,8);
}

void Punch(FSet& S,FSet& Hinge)
{
    // Pivot at the origin, jaws along +X, handles back along -X.
    auto Half=[](FSet& Part,double Way){
        Part.On(TEXT("SetSteel")).Box({1.,.24*Way,.1*Way},{2.2,.5,.34},FRotator(0,-5*Way,0));
        Part.Tube(TArray<FVector>{{0,0,.1*Way},{-1.2,-.4*Way,.1*Way},{-2.6,-1.*Way,.1*Way},{-4.,-1.05*Way,.1*Way}},.24,8);
        Part.On(TEXT("SetEbony")).Tube(TArray<FVector>{{-2.4,-.94*Way,.1*Way},{-4.2,-1.06*Way,.1*Way}},.36,10);
    };
    Half(S,1);
    Half(Hinge,-1);
    S.On(TEXT("SetSteel")).Disk({2.,.2,.1},.38,.4,14);
    S.On(TEXT("Brass")).Disk({0,0,-.3},.3,.6,14);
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
        // 空按两下: up in front of him, two clean clicks, back where it was.
        M={{.45f,A::Die,{0,0,1.8},18,-12,50,Grip,.25f,1.f},{.62f,A::Die,{0,0,0},18,-16,50,Grip,.25f},
           {1.15f,A::Pinch,{18.2,6.,4.6},30,0,34,Grip,.25f,.8f},
           {1.4f,A::Pinch,{18.2,6.,4.6},30,0,34,{{.6f,.85f,.9f,.95f,1}},.25f},{1.6f,A::Pinch,{18.2,6.,4.8},30,0,34,Grip,.25f},
           {1.85f,A::Pinch,{18.2,6.,4.6},30,0,34,{{.6f,.85f,.9f,.95f,1}},.25f},{2.05f,A::Pinch,{18.2,6.,4.8},30,0,34,Grip,.25f},
           {2.75f,A::Next,{0,0,0},18,-16,50,Grip,.25f,.8f},{2.95f,A::Next,{0,.4,1.6},18,-10,48,Soft,.25f},Home(3.4f)};
        O={Home(.8f,{-.2,-.8,0},4,0,0,{{0,-.2f,-.2f,-.2f,-.2f}}),Home(2.6f,{-.2,-.8,0},4,0,0,{{0,-.2f,-.2f,-.2f,-.2f}}),Home(3.2f)};
        G.Holds={{0,0,.62f,2.75f,0,0,2}};
        G.Taps={1.4f,1.85f};
        G.Length=3.5f; G.Lag=.35f; G.Stiff=2.2f;
        break;
    case 1:
        // 扯平袖口: takes the other cuff between finger and thumb and tugs it twice.
        M={{.55f,A::Table,{20.4,5.8,3.6},62,4,20,Flat,.1f,1.f},{2.3f,A::Table,{20.4,5.8,3.6},62,4,20,Flat,.1f},Home(3.f)};
        O={{.35f,A::Pinch,{22.,-2.4,10.6},14,-16,52,Pinch,.2f,1.f},{.65f,A::Pinch,{23.4,-6.4,8.2},14,-22,52,Pinch,.2f,1.f},{.85f,A::Pinch,{23.4,-6.4,7.8},14,-22,52,{{.75f,.8f,.9f,1,1}},.2f},
           {1.02f,A::Pinch,{25.,-7.4,8.4},18,-18,56,{{.75f,.8f,.9f,1,1}},.2f},{1.25f,A::Pinch,{23.4,-6.4,8.},14,-22,52,Pinch,.2f},
           {1.42f,A::Pinch,{25.,-7.4,7.4},18,-18,56,{{.75f,.8f,.9f,1,1}},.2f},{1.75f,A::Pinch,{24.,-7.6,10.4},18,-18,50,Soft,.2f},{2.15f,A::Pinch,{22.4,-3.,12.},18,-14,40,Soft,.2f},Home(2.9f)};
        G.Taps={1.02f,1.42f};
        G.Length=3.1f; G.Lag=.4f; G.Stiff=2.f;
        break;
    default:
        // 伸手催: palm up toward the player, the fingers beckon twice.
        M={{.6f,A::Table,{18.5,6.2,3.8},66,4,84,Flat,.1f,1.f,{.9,-.2}}};
        for(int32 K=0;K<2;++K){
            M.Add({.9f+K*.45f,A::Table,{18.5,6.2,3.9},66,10,84,Curls::Half,.1f,0,{.9,-.2}});
            M.Add({1.12f+K*.45f,A::Table,{18.5,6.2,3.8},66,3,84,Flat,.1f,0,{.9,-.2}});
        }
        M.Add({2.35f,A::Table,{18.5,6.2,3.8},66,4,84,Flat,.1f,0,{.9,-.2}});
        M.Add(Home(3.1f));
        O={Home(.7f,{.4,.6,.3},-4,0,0,Easy,0,{.9,-.2}),Home(2.3f,{.4,.6,.3},-4,0,0,Easy,0,{.9,-.2}),Home(2.9f)};
        G.Length=3.2f; G.Lag=.35f; G.Stiff=1.9f;
        break;
    }
    return G;
}
}

FHandKit Kit16()
{
    FHandKit K={};
    K.Form=EHandForm::Pair;
    K.Body=TEXT("SK_Body_uniform"); K.Arm=TEXT("SK_Watch_arm"); K.Hand=TEXT("SK_Hand_slim"); K.Trim=TEXT("SK_Cast16_trim");
    K.Scale=.84f; K.Tempo=.96f; K.Girth=.97f;
    K.Snap=1.5f; K.Calm=1.5f; K.GapLo=.6f; K.GapHi=1.2f; K.Flick=.3f; K.Restless=3;
    Cast(K,TEXT("Hand"),TEXT("Cloth"),0xb9b6ac,40,46,TEXT("Weave"),.45f,.9f,0,.35f);
    Cast(K,TEXT("Glove"),TEXT("Cloth"),0xaeaba1,.5f,1.4f,TEXT("Weave"),.6f);
    Cast(K,TEXT("Stitch"),TEXT("Cloth"),0x8b877c,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("Cuff"),TEXT("Cloth"),0x28324e,.4f,1.2f,TEXT("Wool"));
    Cast(K,TEXT("Braid"),TEXT("Cloth"),0xb29344,1,4,TEXT("Weave"),1,.55f,.6f);
    Cast(K,TEXT("Button"),TEXT("Hide"),0xc9a04c,.6f,.6f,TEXT("Grain"),.2f,.3f,1);
    Cast(K,TEXT("Thread"),TEXT("Cloth"),0xb8a878,1,1,TEXT("Weave"),0);
    Cast(K,TEXT("HandMelton"),TEXT("Sleeve"),0x27314c,.34f,.34f,TEXT("Sleeve"),.6f,.85f,0,.35f);
    Cast(K,TEXT("Cloth"),TEXT("Cloth"),0x27314c,.36f,.36f,TEXT("Wool"),.7f,.9f);
    Cast(K,TEXT("Facing"),TEXT("Cloth"),0x202940,.4f,.4f,TEXT("Wool"),.7f,.9f);
    Cast(K,TEXT("Flap"),TEXT("Cloth"),0x2b3654,.4f,.4f,TEXT("Wool"),.7f,.9f);
    Cast(K,TEXT("Collar"),TEXT("Cloth"),0x202940,.5f,.5f,TEXT("Wool"));
    Cast(K,TEXT("Belt"),TEXT("Hide"),0x2a1e14,.3f,.3f,TEXT("Grain"),1,.5f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.Names[0]=TEXT("空按打孔钳"); K.Names[1]=TEXT("扯平袖口"); K.Names[2]=TEXT("伸手催");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,5); Often(EFidget::OwnC,4);
    Often(EFidget::Settle,2); Often(EFidget::Drum,3); Often(EFidget::Clasp,3); Often(EFidget::Count,2); Often(EFidget::Point,2);
    K.Rest[0]={{20.8,16.8,0},-6,3,8,{.02f,.14f,0,-.04f,-.08f},.10f};
    K.Rest[1]={{20.8,17,0},5,3,12,{.14f,.18f,.08f,0,-.10f},.10f};
    K.PropAt={19.6,-3.,-1.01}; K.PropR=0; K.PropH=0;
    K.Still=Inspector::Things;
    K.Sign=Inspector::Sign;
    auto& T=K.Token[0];
    T.Build=Inspector::Punch;
    T.At={16.,5.4,-.66};
    T.Lie=FRotator(0,18,0);
    T.Held=FRotator(0,90,0);
    T.Grip={0,1.6,0};
    T.Jitter=.25f;
    return K;
}
}
