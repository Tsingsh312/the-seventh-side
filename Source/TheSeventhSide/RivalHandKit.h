#pragma once
// What a rival's own file needs to write its row, its gestures and its things.
#include "RivalHands.h"

class UMaterialInterface;
class UObject;
namespace DiceTable {struct FHandInk;}
// A cast master in a hand's colour and weave.
UMaterialInterface* Dyed(UObject* Owner,const DiceTable::FHandInk& Ink);

namespace DiceTable
{
    // Finger poses, thumb to little finger.
    struct FCurls { float C[5]; };
    namespace Curls
    {
        inline constexpr FCurls Easy={{0,0,0,0,0}}, Soft={{.05f,.12f,.2f,.28f,.36f}}, Half={{.2f,.4f,.48f,.55f,.62f}},
            Fist={{.45f,.85f,.92f,.98f,1}}, Flat={{-.3f,-.8f,-.85f,-.85f,-.8f}}, Open={{-.8f,-1,-1,-1,-1}},
            Pinch={{.5f,.6f,.72f,.84f,.94f}}, Finger={{.55f,-.85f,.9f,1,1}}, Lifted={{-.1f,-.25f,-.25f,-.25f,-.25f}},
            Down={{.3f,.62f,.62f,.62f,.62f}}, Two={{.7f,-.8f,-.8f,.9f,.95f}}, Grip={{.3f,.55f,.65f,.75f,.85f}};
    }

    // Where a key's position is measured from. Home: this hand's rest pose,
    // with the angles and curls added to it. Table: the wrist at an absolute
    // spot, side space (x, outward, z). The rest put the pinch (or, for Tip and
    // PropTip, the fore finger) on something and work the wrist out from there;
    // their offset is in side space too.
    enum class EAt:uint8 { Home, Table, Wick, Die, Next, Darn, Tip, Two, TwoNext, Prop, PropTip, Pinch };
    struct FKey {
        float T;
        EAt Anchor;
        FVector Off;
        float Turn, Lift, Bank;
        FCurls Curl;
        float Spread=.5f, Arc=0;
        FVector2D Body=FVector2D::ZeroVector; // toward the opponent, up
    };
    // A token is held from From to To by the acting hand or the other one.
    struct FHold {
        int32 Token=0, Who=0;
        float From=0, To=0;
        float Spin=0;      // degrees turned while held
        float Toss=0;      // thrown this high and caught, over the span
        int32 Snips=0;     // times a hinge opens and shuts
    };
    // Something knocked without being picked up, or a held thing tipped: By and
    // Tip are reached a fifth of the way in and given back over the last fifth.
    struct FNudge {
        int32 Token=0;
        float From=0, To=0;
        FVector By=FVector::ZeroVector;    // world
        FRotator Tip=FRotator::ZeroRotator;
        float Turns=0;                     // By goes round this many times
        bool bRest=false;                  // By is where it lies meanwhile, not an offset
    };
    struct FGesture {
        TArray<FKey> Track[2]; // the acting hand, then the other
        float Length=0, Lag=1, Stiff=1;
        bool bDrum=false;                   // little finger leads
        bool bOnOther=false;                // Darn is on the other hand as this gesture holds it
        int32 Side=INDEX_NONE;              // which hand acts, if it matters
        TArray<FHold> Holds;
        TArray<FNudge> Nudges;
        FVector2D Wick={-1,-1};
        TArray<float> Taps;
    };

    // A key from the hand's rest pose.
    inline FKey Home(float T,FVector Off=FVector::ZeroVector,float Turn=0,float Lift=0,float Bank=0,
              FCurls Add=Curls::Easy,float Arc=0,FVector2D Body=FVector2D::ZeroVector)
    {
        return {T,EAt::Home,Off,Turn,Lift,Bank,Add,0,Arc,Body};
    }

    // Helpers for prop builders.
    void Cast(FHandKit& Kit,const TCHAR* Slot,const TCHAR* Master,uint32 Hex,float TileU=1,float TileV=1,
              const TCHAR* Map=TEXT("Weave"),float Relief=1,float Rough=.9f,float Metal=0,float Sheen=.6f);
    FLinearColor Ink(uint32 Hex);
    // Polished or dull metal, and anything smooth and hard, on the hide master.
    inline void Metal(FHandKit& Kit,const TCHAR* Slot,uint32 Hex,float Rough=.42f,float Shine=.85f)
    {
        Cast(Kit,Slot,TEXT("Hide"),Hex,1,1,TEXT("Grain"),.25f,Rough,Shine);
    }
    inline void Hard(FHandKit& Kit,const TCHAR* Slot,uint32 Hex,float Rough=.45f)
    {
        Cast(Kit,Slot,TEXT("Hide"),Hex,1,1,TEXT("Grain"),.3f,Rough);
    }
    // A modelled thing on the table that a hand may take hold of or knock.
    inline void Model(FHandKit& Kit,const TCHAR* Mesh,const FVector& At,const FVector& Middle=FVector::ZeroVector)
    {
        Kit.PropAt=At;
        auto& T=Kit.Token[0];
        T.Mesh=Mesh;
        T.Middle=Middle;
        T.At=At+Middle;
        T.bUpright=true;
        T.Jitter=0;
    }

    // One file per rival.
    FHandKit Kit01(); FHandKit Kit02(); FHandKit Kit03();
    FHandKit Kit04(); FHandKit Kit05(); FHandKit Kit06(); FHandKit Kit07(); FHandKit Kit08();
    FHandKit Kit09(); FHandKit Kit10(); FHandKit Kit11(); FHandKit Kit12();
    FHandKit Kit13(); FHandKit Kit14(); FHandKit Kit15(); FHandKit Kit16(); FHandKit Kit17();
    FHandKit Kit18(); FHandKit Kit19(); FHandKit Kit20(); FHandKit Kit21();
}
