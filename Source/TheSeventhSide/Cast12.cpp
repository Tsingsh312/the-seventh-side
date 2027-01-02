// 12 空席之王. No hands: a pair of white gloves laid flat where a king would
// sit, and half a cup of tea. The gloves do nothing. The tea goes round once in
// a while; a blow slides the gloves back.
#include "RivalHandKit.h"

namespace DiceTable
{
namespace Vacant
{
using namespace Curls;

// The filled pair is kept ready should the empty ones not be liked.
constexpr bool Filled=false;

FGesture Sign(int32 Which,int32 Variant,const FHandKit&)
{
    FGesture G;
    auto& M=G.Track[0];
    auto& O=G.Track[1];
    switch(Which){
    case 0:
        // 茶面一晃: the cup walks a small circle by itself.
        G.Nudges={{0,.2f,2.2f,{.32,0,0},FRotator(0,0,2.4),2.f}};
        G.Length=2.6f;
        break;
    case 1:
        // 杯子转一点: the handle comes round and goes back.
        G.Nudges={{0,.3f,2.5f,FVector::ZeroVector,FRotator(0,38,0)}};
        G.Length=2.9f;
        break;
    case 2:
        // 手套缩一指: one glove draws back a finger's width and lies again.
        M={Home(.8f,{.8,0,0},-2),Home(1.7f,{.8,0,0},-2),Home(2.5f)};
        G.Nudges={{0,1.f,2.2f,{.15,0,0},FRotator(0,0,1.2),1.f}};
        G.Length=2.8f; G.Stiff=.5f;
        break;
    default:
        G.Side=0;
        if(!Variant){
            // 空席: the cup turns a quarter round on its own.
            G.Nudges={{0,.1f,1.4f,FVector::ZeroVector,FRotator(0,95,0)}};
            G.Length=1.6f; G.Stiff=1.4f;
        }else{
            // 茶杯一晃，手套后滑.
            M={Home(.3f,{2.6,.4,0},-7),Home(1.f,{2.7,.5,0},-8),Home(1.7f)};
            O={Home(.4f,{2.4,.3,0},6),Home(1.1f,{2.5,.4,0},7),Home(1.8f)};
            G.Nudges={{0,.16f,1.2f,{.7,0,0},FRotator(0,0,9),3.f}};
            G.Length=1.9f; G.Stiff=2.2f;
        }
        break;
    }
    return G;
}
}

FHandKit Kit12()
{
    FHandKit K={};
    K.Form=EHandForm::EmptyGloves;
    K.Body=nullptr; K.Arm=nullptr;
    K.Hand=TEXT("SK_Boss12_hand"); K.Reserve=TEXT("SK_Boss12_reserve"); K.bReserve=Vacant::Filled;
    K.Scale=.9f; K.Tempo=1.f; K.Girth=K.bReserve?1.f:.5f;
    K.Snap=.5f; K.Calm=1.6f; K.GapLo=.9f; K.GapHi=1.8f; K.Flick=.3f; K.Restless=1;
    K.Clear=6.5f;
    Cast(K,TEXT("RoyalWhite"),TEXT("Cloth"),0xd9d3c2,30,40,TEXT("Weave"),.9f,.92f,0,.5f);
    Cast(K,TEXT("RoyalWhiteWear"),TEXT("Cloth"),0xe2ddcf,30,40,TEXT("Weave"),.5f,.85f,0,.3f);
    Cast(K,TEXT("Fold"),TEXT("Cloth"),0xaaa395,1,1,TEXT("Wool"),1,.95f);
    Metal(K,TEXT("OldBrass"),0xbe914e,.38f);
    Hard(K,TEXT("Celadon"),0xb6c8bc,.2f);
    Hard(K,TEXT("Tea"),0x672e11,.08f);
    K.Own[0]=EFidget::OwnA; K.Own[1]=EFidget::OwnB; K.Own[2]=EFidget::OwnC;
    K.SmallOwn=7;
    K.Names[0]=TEXT("茶面一晃"); K.Names[1]=TEXT("杯子转一点"); K.Names[2]=TEXT("手套缩一指"); K.Names[3]=TEXT("空席");
    auto Often=[&](EFidget Id,uint8 N){K.Weight[int32(Id)]=N;};
    Often(EFidget::OwnA,7); Often(EFidget::OwnB,3); Often(EFidget::OwnC,2);
    // Flat cloth is placed, not dropped: its height is the mesh's own.
    K.Rest[0]={{20.8,21.,K.bReserve?0:-.2},-1,-3.3f,0,{0,0,0,0,0},.5f};
    K.Rest[1]={{21.1,21.4,K.bReserve?0:-.2},5,-3.15f,0,{0,0,0,0,0},.5f};
    Model(K,TEXT("SM_Boss12_tea"),{18.77,.55,-1.01});
    K.Sign=Vacant::Sign;
    return K;
}
}
