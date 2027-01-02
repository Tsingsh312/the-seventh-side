#include "RivalHandKit.h"

// The shared gesture library, the mind that picks from it, and the fixed
// timetable around the rival's own turn.
namespace DiceTable
{
namespace
{
    using namespace Curls;

    // Crown of the bail, where a hand can take the lamp without going through it.
    const FVector BailTop(0,0,7.71);
    FGesture Build(EFidget Id,int32 Variant,const FHandKit& Kit)
    {
        using A=EAt;
        FGesture G;
        auto& M=G.Track[0];
        auto& O=G.Track[1];
        // Empty gloves only ever do what their own file says they do.
        if(Kit.Flat() && Id<EFidget::OwnA){G.Length=.8f; return G;}
        switch(Id){
        case EFidget::Settle:
            if(Variant){
                M={Home(.4f,{.2,-1.4,1.5},-11,6,10,{{-.2f,-.35f,-.3f,-.25f,-.2f}}),
                   Home(.75f,{.2,-1.9,0},-8,0,6,{{.1f,.15f,.1f,.05f,.05f}}),
                   Home(1.35f,{.1,-1.6,0},-6,0,4),Home(1.9f)};
                G.Length=2.f;
            }else{
                M={Home(.45f,{-.6,1.6,.8},10,4,-6,{{.15f,.25f,.25f,.2f,.15f}},.8f),
                   Home(.9f,{-.7,1.7,0},12,0,-4,{{0,.1f,.2f,.25f,.25f}}),
                   Home(1.45f,{-.2,.5,0},4,0,0),Home(1.8f)};
                G.Length=1.9f;
            }
            break;
        case EFidget::ChinRest:
            G.Side=1;
            M={{.7f,A::Table,{18.2,8.4,6.4},8,48,30,Half,.5f,1.2f},
               {1.05f,A::Table,{18.0,8.2,6.0},10,44,34,Half},
               // The head grows heavy and the whole forearm sinks with it.
               {2.75f,A::Table,{16.8,8.8,2.6},20,10,48,Soft,.4f,0,{-.5,-1.4}},
               {2.9f,A::Table,{18.4,8.0,7.6},-2,58,18,Open,.2f,0,{.5,.6}},
               {3.35f,A::Table,{18.1,8.3,5.8},8,40,32,Half},
               Home(4.25f)};
            O={Home(.9f),Home(2.75f,{0,0,0},0,0,0,{{.1f,.15f,.15f,.15f,.15f}},0,{-.5,-1.4}),
               Home(2.9f,{.4,.3,1.2},-6,6,0,{{-.4f,-.5f,-.5f,-.5f,-.5f}},0,{.5,.6}),Home(3.7f)};
            G.Length=4.4f;
            break;
        case EFidget::Rub:{
            G.Side=0;
            const auto Palm=[](float T,double X,double Out,double Z,float Lift,float Bank){
                // Fingers cross each other's; seen from the chair, not dangling at it.
                return FKey{T,EAt::Table,{X,Out,Z},Bank<40?20.f:30.f,Lift,Bank,{{-.2f,-.3f,-.2f,-.1f,0}},.5f,0,{-.6,-.3}};
            };
            for(int32 H=0;H<2;++H){
                auto& Track=G.Track[H];
                const float Lag=H*.13f;
                const double Way=H?-1.:1.;
                const double Z=H?2.2:4.6;
                const float Roll=H?52.f:14.f;
                Track.Add(Palm(.55f+Lag,18.8,9.4,Z,4,Roll));
                Track.Last().Arc=1.6f;
                for(int32 K=0;K<6;++K) Track.Add(Palm(.78f+Lag+K*.19f,18.8+Way*(K%2?1.2:-1.2),K%2?10.4:7.8,Z,4,Roll));
                // Cupped and lifted toward a mouth that stays out of frame.
                Track.Add(Palm(2.35f+Lag,19.1,9.0,Z+2.4,20,Roll));
                Track.Add(Palm(2.75f+Lag,19.1,8.9,Z+2.2,18,Roll+2));
                Track.Add(Home(3.45f+Lag));
            }
            G.Length=3.7f;
            G.Stiff=1.7f;
            break;
        }
        case EFidget::Work:
            // Take the bail, give the lamp a few small turns, watch the flame come up.
            G.Side=0;
            M={{.6f,A::Wick,{0,-1.2,2.2},156,-8,-6,Pinch,.8f,2.2f},
               {.9f,A::Wick,{0,0,0},160,-10,-6,Pinch,.8f},
               {1.2f,A::Wick,{0,0,0},154,-10,26,Pinch,.8f},
               {1.45f,A::Wick,{0,0,0},164,-10,-18,Pinch,.8f},
               {1.75f,A::Wick,{0,0,0},154,-10,22,Pinch,.8f},
               {2.35f,A::Wick,{.4,-1.8,2.8},116,2,4,Soft,.6f,0,{-.5,0}},
               Home(3.1f,{0,0,0},0,0,0,Easy,1.4f)};
            O={Home(.8f,{0,0,0},-4,0,0,{{.1f,.1f,.15f,.15f,.15f}}),Home(2.6f)};
            G.Length=3.2f;
            G.Wick={1.15,3.0};
            break;
        case EFidget::Drum:{
            M={Home(.35f,{-.3,.2,1.7},0,9,-5,{{0,-.35f,-.45f,-.55f,-.65f}},.8f)};
            const float Beats[]={.55f,.82f,1.09f,1.36f,1.63f};
            for(int32 K=0;K<5;++K) M.Add(Home(Beats[K],{-.3,.2,1.7},0,9,-5,
                K%2==0?FCurls{{.1f,.75f,.65f,.5f,.4f}}:FCurls{{0,-.45f,-.55f,-.65f,-.75f}}));
            M.Add(Home(2.2f));
            G.Length=2.35f;
            G.bDrum=true;
            G.Lag=1.8f;
            G.Stiff=1.6f;
            G.Taps={.68f,1.22f};
            break;
        }
        case EFidget::Count:
            M={{.5f,A::Table,{18.0,11.5,4.2},26,14,58,Open,.2f,1.2f},
               {.85f,A::Table,{18.0,11.5,4.4},26,14,60,{{.75f,.6f,-.7f,-.7f,-.7f}},.2f},
               {1.18f,A::Table,{18.0,11.5,4.3},26,14,60,{{.8f,-.5f,.65f,-.7f,-.7f}},.2f},
               {1.5f,A::Table,{18.0,11.5,4.4},26,14,60,{{.85f,-.5f,-.5f,.68f,-.7f}},.2f},
               {1.84f,A::Table,{18.0,11.5,4.2},26,14,58,{{.9f,-.5f,-.5f,-.5f,.72f}},.2f},
               {2.25f,A::Table,{17.8,11.8,3.0},24,6,40,Half},Home(2.9f)};
            G.Length=3.f;
            break;
        case EFidget::Trace:
            M={{.55f,A::Tip,{16.0,7.6,-.35},18,-22,0,Finger,.4f,1.6f},
               {.8f,A::Tip,{15.0,6.4,-.5},16,-24,0,Finger},
               {1.02f,A::Tip,{15.9,5.2,-.5},22,-22,4,Finger},
               {1.24f,A::Tip,{16.9,6.3,-.5},20,-20,0,Finger},
               {1.46f,A::Tip,{15.8,7.9,-.5},14,-22,-4,Finger},
               {1.9f,A::Tip,{15.2,5.4,-.4},22,-24,0,Finger},
               Home(2.6f,{0,0,0},0,0,0,Easy,1.2f)};
            G.Length=2.7f;
            break;
        case EFidget::Sweep:
            M={{.45f,A::Table,{17.4,9,1.8},24,0,68,Flat,.9f,1.4f},
               {.9f,A::Table,{17.0,14.8,1.5},16,0,72,Flat,.9f},
               {1.25f,A::Table,{17.6,10.5,3},24,4,56,Soft,.8f,1.f},
               {1.65f,A::Table,{16.9,14.2,1.5},16,0,72,Flat,.9f},
               Home(2.3f)};
            G.Length=2.4f;
            break;
        case EFidget::Scratch:
            M={{.6f,A::Table,{18.6,6.0,5.4},-8,52,38,Half,.5f,2.f},
               {.8f,A::Table,{18.1,5.0,6.0},-8,56,38,Soft},
               {1.0f,A::Table,{18.8,6.4,5.2},-8,50,38,Half},
               {1.2f,A::Table,{18.2,5.0,6.0},-8,56,38,Soft},
               {1.42f,A::Table,{18.7,6.2,5.2},-8,50,38,Half},
               Home(2.25f)};
            G.Length=2.4f;
            G.Stiff=1.2f;
            break;
        case EFidget::Clasp:{
            G.Side=0;
            M={{.65f,A::Table,{18.0,7.4,1.5},22,0,4,Half,.6f,1.4f},
               {1.3f,A::Table,{18.0,7.4,1.5},22,0,4,{{-.4f,.4f,.5f,.6f,.6f}},.6f},
               {1.9f,A::Table,{18.0,7.4,1.5},22,0,4,Half,.6f},
               {2.5f,A::Table,{18.0,7.4,1.5},22,0,4,Half,.6f},Home(3.2f)};
            O={{.85f,A::Table,{18.3,5.6,5.6},26,-4,14,Half,.6f,2.f},
               {1.35f,A::Table,{18.1,5.4,5.2},26,-6,14,{{.7f,.42f,.5f,.56f,.62f}},.6f},
               {1.7f,A::Table,{18.1,5.4,5.4},26,-6,14,{{-.4f,.4f,.48f,.55f,.62f}},.6f},
               {2.05f,A::Table,{18.1,5.4,5.2},26,-6,14,{{.7f,.42f,.5f,.56f,.62f}},.6f},
               {2.45f,A::Table,{18.3,5.8,5.6},26,-2,14,Half,.6f},Home(3.25f)};
            G.Length=3.4f;
            break;
        }
        case EFidget::Turn:
        case EFidget::Lift:{
            // Pick up the die of its own, look it over, set it down a little off.
            G.Side=1;
            const bool High=Id==EFidget::Lift;
            const double Up=High?5.2:3.2;
            M={{.45f,A::Die,{0,0,2.2},28,-26,22,{{0,-.3f,.2f,.5f,.6f}},.6f,1.5f},
               {.72f,A::Die,{0,0,0},28,-28,22,Pinch,.7f},
               {1.12f,A::Die,{.6,1.4,Up},26,High?6.f:-12.f,56,Pinch,.7f},
               {1.55f,A::Die,{.7,1.7,Up-.3},22,High?10.f:-12.f,2,Pinch,.7f},
               {1.95f,A::Die,{.5,1.3,Up},28,High?4.f:-14.f,52,Pinch,.7f},
               {2.45f,A::Next,{0,0,0},28,-28,22,Pinch,.7f},
               {2.72f,A::Next,{0,.3,2.4},26,-18,20,Open,.3f},
               Home(3.35f)};
            O={Home(1.1f,{0,0,0},6,0,0,{{.1f,.2f,.2f,.2f,.2f}}),Home(3.f)};
            G.Length=3.45f;
            G.Holds={{0,0,.74f,2.48f,540}};
            G.Taps={2.5f};
            break;
        }
        case EFidget::Mend:{
            // The other hand lies flat while a finger and thumb fuss the repair.
            G.Side=1-Kit.DarnHand;
            const FCurls Still={{-.3f,-.45f,-.2f,0,.15f}};
            O={{.6f,A::Table,{18.0,7.4,1.4},22,2,4,Still,.5f,1.5f},
               {2.6f,A::Table,{18.0,7.4,1.4},22,2,4,Still,.5f},Home(3.3f)};
            M={{.75f,A::Darn,{0,0,2},28,-26,22,Pinch,.7f,2.4f}};
            const FVector2D Stroke[]={{0,0},{.7,.1},{-.5,.5},{.5,-.4},{-.6,-.1},{.6,.4},{0,0}};
            for(int32 K=0;K<UE_ARRAY_COUNT(Stroke);++K)
                M.Add({.95f+K*.2f,A::Darn,{Stroke[K].X,Stroke[K].Y,0},28,-28,22,Pinch,.7f});
            M.Add({2.5f,A::Darn,{0,0,2.6},28,-20,20,Soft,.5f});
            M.Add(Home(3.15f,{0,0,0},0,0,0,Easy,1.2f));
            G.Length=3.4f;
            break;
        }
        case EFidget::Lean:
            G.Side=0;
            M={Home(.85f,{3,-.8,.5},-6,4,0,{{.1f,.2f,.2f,.2f,.2f}},.6f,{2.6,.5}),
               Home(1.8f,{3.2,-.6,.4},-6,2,0,{{.2f,.35f,.3f,.25f,.2f}},0,{2.8,.4}),Home(2.6f)};
            O={Home(1.0f,{2.6,.4,.4},5,2,-8,{{-.2f,-.3f,-.25f,-.2f,-.2f}},.6f,{2.6,.5}),
               Home(1.95f,{2.6,.4,.3},5,0,-8,Easy,0,{2.8,.4}),Home(2.7f)};
            G.Length=2.8f;
            G.Stiff=.75f;
            break;
        case EFidget::Point:
            // Count the player's dice through the air, one dip each.
            M={{.4f,A::Tip,{14.4,8.6,4.6},26,-12,8,Finger,.5f,1.5f},
               {.55f,A::Tip,{13.9,8.3,3.0},28,-20,8,Finger},
               {.76f,A::Tip,{14.4,5.4,4.6},26,-12,8,Finger},
               {.9f,A::Tip,{13.9,5.1,3.0},28,-20,8,Finger},
               {1.12f,A::Tip,{14.4,2.2,4.6},26,-12,8,Finger},
               {1.27f,A::Tip,{13.9,1.9,3.0},28,-20,8,Finger},
               {1.55f,A::Tip,{14.6,3,4},24,-12,8,Finger},Home(2.2f,{0,0,0},0,0,0,Easy,1.f)};
            if(Variant) M.RemoveAt(2,2);
            G.Length=2.3f;
            G.Stiff=1.3f;
            break;
        case EFidget::Peek:
            // Forward over the tray to see the throw.
            M={Home(.35f,{-.7,.7,.4},5,3,0,{{-.15f,-.25f,-.15f,-.1f,0}},0,{-2.8,-1.1}),
               Home(1.5f,{-.9,.9,0},7,0,0,{{-.15f,-.25f,-.15f,-.1f,0}},0,{-2.9,-1.2}),Home(2.2f)};
            O={Home(.5f,{-.5,-.4,0},-5,0,0,{{.15f,.2f,.15f,.1f,.1f}},0,{-2.8,-1.1}),
               Home(1.6f,{-.5,-.4,0},-5,0,0,{{.15f,.2f,.15f,.1f,.1f}},0,{-2.9,-1.2}),Home(2.3f)};
            G.Length=2.4f;
            break;
        case EFidget::Flinch:
            M={Home(.16f,{1.8,.7,1.4},-4,12,8,{{.25f,.4f,.4f,.4f,.4f}},0,{1.4,.4}),
               Home(1.05f,{1.7,.6,.8},-4,6,6,{{.25f,.35f,.35f,.35f,.35f}},0,{1.3,.3}),Home(1.9f)};
            O={Home(.28f,{1.3,.5,.4},-2,4,0,{{.2f,.3f,.3f,.3f,.3f}},0,{1.4,.4}),
               Home(1.2f,{1.2,.4,0},-2,0,0,{{.1f,.2f,.2f,.2f,.2f}},0,{1.3,.3}),Home(2.f)};
            G.Length=2.f;
            G.Stiff=1.5f;
            break;
        case EFidget::Knock:
            M={{.32f,A::Table,{18.0,10.4,5.4},34,-6,40,Fist,.5f,1.f},
               {.46f,A::Table,{17.6,10,1.2},34,-18,40,Fist},
               {.62f,A::Table,{17.9,10.3,4.4},34,-6,40,Fist},
               {.76f,A::Table,{17.6,10,1.2},34,-18,40,Fist},
               {1.0f,A::Table,{18.0,10.4,4},32,-6,34,Half},Home(1.6f)};
            G.Length=1.7f;
            G.Stiff=1.7f;
            G.Taps={.5f,.8f};
            break;
        case EFidget::Clench:
            M={Home(.5f,{-.2,-.6,1.6},4,6,14,{{.35f,.45f,.4f,.35f,.3f}}),
               Home(1.05f,{-.2,-.6,1.9},4,8,16,{{.4f,.55f,.45f,.38f,.3f}}),
               Home(1.5f,{-.2,-.6,.8},2,4,8,{{-.5f,-.9f,-1,-1.1f,-1.2f}}),Home(2.1f)};
            G.Length=2.2f;
            break;
        case EFidget::Shrug:
            for(int32 H=0;H<2;++H){
                const float Lag=H*.14f;
                G.Track[H]={Home(.45f+Lag,{0,-.6,3.2},-10,12,64,{{-.6f,-.8f,-.7f,-.6f,-.5f}},1.f),
                    Home(1.1f+Lag,{0,-.6,3},-10,10,66,{{-.4f,-.5f,-.4f,-.3f,-.2f}}),Home(1.85f+Lag)};
            }
            G.Length=2.1f;
            break;
        case EFidget::OwnA:
        case EFidget::OwnB:
        case EFidget::OwnC:
        case EFidget::Law:
            if(Kit.Sign) return Kit.Sign(int32(Id)-int32(EFidget::OwnA),Variant,Kit);
            G.Length=1;
            break;
        default: G.Length=1; break;
        }
        return G;
    }

    void Knock(FHandGoal& G,const FGesture& Gesture,float Age)
    {
        for(const FNudge& N:Gesture.Nudges){
            if(Age<N.From || Age>=N.To) continue;
            if(N.bRest){G.At[N.Token]=N.By; continue;}
            const float U=(Age-N.From)/(N.To-N.From);
            const float E=FMath::SmoothStep(0.f,.2f,U)*(1.f-FMath::SmoothStep(.8f,1.f,U));
            const FVector By=N.Turns?N.By.RotateAngleAxis(360.f*N.Turns*U,FVector::UpVector):N.By;
            G.Push[N.Token]+=By*double(E);
            G.Tip[N.Token]+=N.Tip*E;
        }
    }

    FHandShape Mix(const FHandShape& A,const FHandShape& B,float U)
    {
        FHandShape S;
        S.At=FMath::Lerp(A.At,B.At,double(U));
        S.Turn=FMath::Lerp(A.Turn,B.Turn,U);
        S.Lift=FMath::Lerp(A.Lift,B.Lift,U);
        S.Bank=FMath::Lerp(A.Bank,B.Bank,U);
        for(int32 I=0;I<5;++I) S.Curl[I]=FMath::Lerp(A.Curl[I],B.Curl[I],U);
        S.Spread=FMath::Lerp(A.Spread,B.Spread,U);
        return S;
    }

    // Table point on this hand's own side.
    FVector Mine(const FVector& World,int32 Side){return {World.X,Side?World.Y:-World.Y,World.Z};}

    // Put the wrist where the named point of the posed hand lands on Target.
    void Reach(FHandShape& S,const FVector& Target,int32 Side,const FHandKit& Kit,const FGloveRig& Rig,bool Index,
               const FVector& Offset=FVector::ZeroVector)
    {
        FHandShape Zero=S;
        Zero.At=FVector::ZeroVector;
        const FVector Local=Offset+(Rig.Ready()?(Index?Rig.Tip(S.Curl,S.Spread,1):Rig.Pinch(S.Curl,S.Spread)):FVector(3,10,-2));
        FTransform At=WristAt(Zero,Side);
        At.MultiplyScale3D(FVector(Kit.Scale));
        S.At=Target-Mine(At.TransformPosition(Local),Side);
    }

    struct FSpot { FVector Lies[2], Next[2]; FHandShape Darn; bool bRap=false; };

    FHandShape Shape(const FKey& Key,int32 Side,const FHandKit& Kit,const FGloveRig& Rig,const FSpot& Spot)
    {
        FHandShape S;
        S.At=Key.Off;
        S.Turn=Key.Turn; S.Lift=Key.Lift; S.Bank=Key.Bank; S.Spread=Key.Spread;
        for(int32 I=0;I<5;++I) S.Curl[I]=Key.Curl.C[I];
        auto Take=[&](const FVector& World,int32 Token){
            Reach(S,Mine(World,Side)+Key.Off,Side,Kit,Rig,false,Kit.Token[Token].Grip);
        };
        switch(Key.Anchor){
        case EAt::Home:{
            const FHandShape& R=Kit.Rest[Side];
            S.At+=R.At; S.Turn+=R.Turn; S.Lift+=R.Lift; S.Bank+=R.Bank; S.Spread+=R.Spread;
            for(int32 I=0;I<5;++I) S.Curl[I]+=R.Curl[I];
            break;
        }
        case EAt::Table: break;
        case EAt::Wick: Reach(S,Mine(Kit.PropAt+BailTop,Side)+Key.Off,Side,Kit,Rig,false); break;
        case EAt::Die: Take(Spot.Lies[0],0); break;
        case EAt::Next: Take(Spot.Next[0],0); break;
        case EAt::Two: Take(Spot.Lies[1],1); break;
        case EAt::TwoNext: Take(Spot.Next[1],1); break;
        case EAt::Darn:{
            FTransform Worn=WristAt(Spot.Darn,Kit.DarnHand);
            Worn.MultiplyScale3D(FVector(Kit.Scale));
            Reach(S,Mine(Worn.TransformPosition(Kit.Spot),Side)+Key.Off,Side,Kit,Rig,Spot.bRap);
            break;
        }
        case EAt::Tip: Reach(S,Key.Off,Side,Kit,Rig,true); break;
        case EAt::Prop: Reach(S,Mine(Kit.PropAt,Side)+Key.Off,Side,Kit,Rig,false); break;
        case EAt::PropTip: Reach(S,Mine(Kit.PropAt,Side)+Key.Off,Side,Kit,Rig,true); break;
        case EAt::Pinch: Reach(S,Key.Off,Side,Kit,Rig,false); break;
        }
        return S;
    }

    // Slow away, quick through, a breath of wind-up before a long move.
    float Ease(float U,bool Windup)
    {
        U=FMath::Clamp(U,0.f,1.f);
        float E=U*U*U*(U*(U*6-15)+10);
        if(Windup && U<.3f) E-=.07f*FMath::Sin(UE_PI*U/.3f);
        return E;
    }

    // Value of one track at a time. Before the first key the hand leaves From.
    FHandShape Sample(const TArray<FKey>& Track,float T,const FHandShape& From,int32 Side,
                      const FHandKit& Kit,const FGloveRig& Rig,const FSpot& Spot,FVector2D& Body)
    {
        int32 K=0;
        while(K<Track.Num() && Track[K].T<T) ++K;
        if(K==Track.Num()){
            Body=Track.Last().Body;
            return Shape(Track.Last(),Side,Kit,Rig,Spot);
        }
        const float Start=K?Track[K-1].T:0;
        const FHandShape A=K?Shape(Track[K-1],Side,Kit,Rig,Spot):From;
        const FHandShape B=Shape(Track[K],Side,Kit,Rig,Spot);
        const float U=(T-Start)/FMath::Max(.01f,Track[K].T-Start);
        const float E=Ease(U,FVector::Dist(A.At,B.At)>3);
        FHandShape S=Mix(A,B,E);
        S.At.Z+=Track[K].Arc*FMath::Sin(UE_PI*FMath::Clamp(U,0.f,1.f));
        Body=FMath::Lerp(K?Track[K-1].Body:FVector2D::ZeroVector,Track[K].Body,double(Ease(U,false)));
        return S;
    }

    bool Small(EFidget Id,const FHandKit& Kit)
    {
        if(Id>=EFidget::OwnA && Id<=EFidget::OwnC) return Kit.SmallOwn&(1<<(int32(Id)-int32(EFidget::OwnA)));
        return Id==EFidget::Settle || Id==EFidget::Drum || Id==EFidget::Count || Id==EFidget::Trace ||
            Id==EFidget::Sweep || Id==EFidget::Mend || Id==EFidget::Clasp;
    }
}

const TCHAR* FidgetName(EFidget Id,const FHandKit* Kit)
{
    static const TCHAR* Names[]={TEXT("呼吸"),TEXT("换重心"),TEXT("托腮打盹"),TEXT("挠头"),TEXT("叠手绕指"),TEXT("敲指数拍"),
        TEXT("搓手取暖"),TEXT("掐指数数"),TEXT("桌上划字"),TEXT("抹桌面"),TEXT("隔空点数"),TEXT("把玩骰子"),TEXT("拿骰细看"),
        TEXT("拨亮提灯"),TEXT("后靠"),TEXT("摩挲补线"),TEXT("探身看"),TEXT("缩手"),TEXT("轻叩桌面"),TEXT("握拳"),TEXT("摊手"),
        TEXT("招牌一"),TEXT("招牌二"),TEXT("招牌三"),TEXT("规则手势")};
    static_assert(UE_ARRAY_COUNT(Names)==int32(EFidget::Max));
    if(Kit && Id>=EFidget::OwnA && Id<=EFidget::Law){
        if(const TCHAR* Own=Kit->Names[int32(Id)-int32(EFidget::OwnA)]) return Own;
    }
    return Names[int32(Id)];
}

float FidgetLength(EFidget Id,const FHandKit& Kit){return Build(Id,0,Kit).Length;}

void FHandMind::Begin(int32 Seed,const FHandKit& Kit)
{
    *this=FHandMind();
    R.Initialize(Seed);
    for(int32 T=0;T<HandTokens;++T) Out.At[T]=Lies[T]=Next[T]=Kit.Token[T].At;
    Out.Hand[0]=Kit.Rest[0];
    Out.Hand[1]=Kit.Rest[1];
}

void FHandMind::Play(EFidget Id,const FHandKit& Kit,int32 Wanted)
{
    PutDown();
    Doing=Id;
    Age=0;
    Cut=-1;
    Variant=R.RandRange(0,1);
    const FGesture G=Build(Id,Variant,Kit);
    Side=G.Side!=INDEX_NONE?G.Side:Wanted!=INDEX_NONE?Wanted:R.RandRange(0,1);
    if(!Kit.Has(Side)) Side=0;
    From[0]=Out.Hand[0];
    From[1]=Out.Hand[1];
    auto PutBack=[&](int32 T){
        const float X=R.FRandRange(-.5f,1.f), Y=R.FRandRange(-1.3f,1.3f);
        Next[T]=Kit.Token[T].At+FVector(X,Y,0)*Kit.Token[T].Jitter;
    };
    PutBack(0); PutBack(1);
    Pace=R.FRandRange(.9f,1.12f)/Kit.Tempo*(Mood==EMood::Tense?1.22f:Mood==EMood::Smug?.84f:1.f);
    // Only a rival with a third thing draws for it, after the rest.
    Next[2]=Kit.Token[2].At;
    if(Kit.Token[2].Jitter>0 && Kit.Token[2].Build) PutBack(2);
    for(int32 I=2;I>0;--I) Last[I]=Last[I-1];
    Last[0]=Id;
    ++Count;
}

// Whatever is in the air comes down where it was headed.
void FHandMind::PutDown()
{
    for(int32 T=0;T<HandTokens;++T){
        if(Out.Holds[T]!=INDEX_NONE) Lies[T]=Next[T];
        Out.Holds[T]=INDEX_NONE;
        Out.At[T]=Lies[T];
        Out.Toss[T]=0;
    }
}

void FHandMind::Drop()
{
    PutDown();
    Doing=EFidget::None;
    Gap=FMath::Max(Gap,.25f);
    Out.Wick=0;
}

EFidget FHandMind::Pick(const FHandKit& Kit,const FTableView& View)
{
    float Total=0, Score[int32(EFidget::Max)]={};
    for(int32 I=1;I<int32(EFidget::Max);++I){
        const EFidget Id=EFidget(I);
        float W=Kit.Weight[I];
        if(Id==Last[0]) W=0;
        // With nothing but its own three to do, only the last one is barred.
        if(!Kit.Flat()) for(EFidget Own:Kit.Own) if(Id==Own){
            if(Id==Last[1] || Id==Last[2]) W=0;
        }
        if(Mood==EMood::Bored && Id==Kit.Bored) W*=4;
        if((View.bQuiet || View.bBusy) && !Small(Id,Kit)) W=0;
        if(Mood==EMood::Bored && (Id==EFidget::ChinRest || Id==EFidget::Drum || Id==EFidget::Turn)) W*=2;
        if(Mood==EMood::Tense){if(Id==EFidget::Rub || Id==EFidget::Drum) W*=2; if(Id==EFidget::ChinRest) W*=.2f;}
        if(Mood==EMood::Smug && (Id==EFidget::Lean || Id==EFidget::Lift)) W*=2.5f;
        Total+=Score[I]=W;
    }
    float At=R.FRand()*Total;
    for(int32 I=1;I<int32(EFidget::Max);++I) if((At-=Score[I])<0) return EFidget(I);
    return Last[0]==EFidget::Settle?EFidget::Drum:EFidget::Settle;
}

void FHandMind::Notice(const FTableEvent& Event,const FHandKit& Kit)
{
    Waited=0;
    switch(Event.Kind){
    case FTableEvent::Threw:
    case FTableEvent::Rerolled:
        Mood=EMood::Curious;
        Play(EFidget::Peek,Kit,0);
        break;
    case FTableEvent::Landed:
        if(Event.Value>=3){
            Mood=EMood::Tense;
            Play(R.FRand()<.7f?EFidget::Flinch:EFidget::Clench,Kit);
        }else if(Event.Value<=1){
            Mood=EMood::Smug;
            Play(R.FRand()<.6f?EFidget::Knock:EFidget::Drum,Kit,1);
        }else{
            Mood=EMood::Curious;
            Play(R.FRand()<.75f?EFidget::Point:EFidget::Count,Kit);
        }
        break;
    case FTableEvent::Kept:{
        const int32 H=R.RandRange(0,1);
        if(MicroAge[H]>1.5f){
            MicroAge[H]=0;
            MicroSize[H]=R.FRandRange(.35f,.6f);
            MicroFinger[H]=R.RandRange(0,3);
        }
        break;
    }
    }
}

void FHandMind::Tick(float Dt,const FHandKit& Kit,const FTableView& View,const FGloveRig& Rig)
{
    Clock+=Dt;
    Waited+=Dt;
    if(View.RivalHP<.3f) Mood=EMood::Tense;
    else if(View.PlayerHP<.3f) Mood=EMood::Smug;
    else if(Waited>12) Mood=EMood::Bored;
    Reach=FMath::FInterpTo(Reach,View.bBusy?.5f:1.f,Dt,6.f);

    Out.Hand[0]=Kit.Rest[0];
    Out.Hand[1]=Kit.Rest[1];
    Out.Body=FVector::ZeroVector;
    Out.Stiff=1;
    for(int32 T=0;T<HandTokens;++T){
        Out.Holds[T]=INDEX_NONE; Out.Toss[T]=0; Out.Open[T]=0;
        Out.Push[T]=FVector::ZeroVector; Out.Tip[T]=FRotator::ZeroRotator;
    }
    float Wick=0;
    bool Busy[2]={false,false};
    if(Doing!=EFidget::None){
        const FGesture G=Build(Doing,Variant,Kit);
        const float Before=Age;
        Age+=Dt*Pace*(bStirred?1.12f:1.f);
        FSpot Spot={{Lies[0],Lies[1]},{Next[0],Next[1]},Kit.Rest[Kit.DarnHand]};
        FVector2D Body[2]={FVector2D::ZeroVector,FVector2D::ZeroVector};
        // The darn is found on the hand as it lies in this same gesture.
        // Rapping on the other hand is done with the fingertip, the rest held back.
        Spot.bRap=G.bOnOther;
        if(G.Track[1].Num() && (Doing==EFidget::Mend || G.bOnOther))
            Spot.Darn=Shape(G.Track[1][0],Kit.DarnHand,Kit,Rig,Spot);
        for(int32 H=0;H<2;++H){
            const int32 S=H?1-Side:Side;
            const auto& Track=G.Track[H];
            if(Track.IsEmpty() || !Kit.Has(S)) continue;
            Busy[S]=true;
            // Fingers arrive after the wrist, each a little later than the last.
            Out.Hand[S]=Sample(Track,Age,From[S],S,Kit,Rig,Spot,Body[H]);
            for(int32 I=0;I<5;++I){
                const float Late=G.Lag*(.035f+.045f*(G.bDrum?4-I:FMath::Abs(I-1)));
                FVector2D Unused;
                Out.Hand[S].Curl[I]=Sample(Track,Age-Late,From[S],S,Kit,Rig,Spot,Unused).Curl[I];
            }
        }
        const FVector2D Lean=FMath::Abs(Body[0].X)+FMath::Abs(Body[0].Y)>FMath::Abs(Body[1].X)+FMath::Abs(Body[1].Y)?Body[0]:Body[1];
        Out.Body=FVector(Lean.X,0,Lean.Y)*Reach;
        Out.Stiff=G.Stiff;
        for(const FHold& H:G.Holds){
            if(Age>=H.From && Age<H.To){
                const float U=(Age-H.From)/(H.To-H.From);
                Out.Holds[H.Token]=H.Who?1-Side:Side;
                Out.Spin[H.Token]=U*H.Spin;
                Out.Toss[H.Token]=H.Toss*4*U*(1-U);
                if(H.Snips) Out.Open[H.Token]=FMath::Abs(FMath::Sin(UE_PI*H.Snips*U))*28;
            }
            if(Before<H.To && Age>=H.To) Lies[H.Token]=Next[H.Token];
        }
        // Where it lies now, before a gesture says it rests somewhere else.
        for(int32 T=0;T<HandTokens;++T) Out.At[T]=Lies[T];
        Knock(Out,G,Age);
        if(G.Wick.X>=0 && Age>=G.Wick.X && Age<G.Wick.Y) Wick=1;
        for(float At:G.Taps) if(Before<At && Age>=At) ++Taps;
        // About one time in six the hand thinks better of it half way.
        if(Cut<0 && Before<=0){
            // The three that are its own are always seen through.
            const bool Signature=Doing==Kit.Own[0] || Doing==Kit.Own[1] || Doing==Kit.Own[2];
            const bool Waver=!bSteady && !G.Track[0].IsEmpty() && !Signature &&
                Doing!=EFidget::Peek && Doing!=EFidget::Flinch && R.FRand()<1.f/6;
            Cut=Waver?G.Track[0][0].T*.8f:0;
        }
        if(Age>=G.Length || (Cut>0 && Age>=Cut)){
            Gap=Cut>0 && Age<G.Length?.22f:R.FRandRange(Kit.GapLo,Kit.GapHi)/(Mood==EMood::Tense?1.5f:1.f)/(bStirred?1.35f:1.f);
            Doing=EFidget::None;
        }
    }else{
        for(int32 T=0;T<HandTokens;++T) Out.At[T]=Lies[T];
        Gap-=Dt;
        if(Gap<=0) Play(Pick(Kit,View),Kit);
    }
    for(int32 S=0;S<2;++S){
        // Reading or dragging halves every reach.
        if(Reach<.999f) Out.Hand[S]=Mix(Kit.Rest[S],Out.Hand[S],Reach);
        // The idle hand never quite stops: one finger flicks now and then.
        MicroAge[S]+=Dt;
        NextMicro[S]-=Dt;
        if(NextMicro[S]<=0){
            NextMicro[S]=R.FRandRange(.9f,2.8f)/Kit.Flick/(bStirred?1.4f:1.f);
            if(!Busy[S] && !Kit.Flat()){
                MicroAge[S]=0;
                MicroSize[S]=R.FRandRange(.25f,.7f)*(R.FRand()<.5f?-1:1);
                MicroFinger[S]=R.RandRange(0,3);
            }
        }
        if(!Busy[S] && MicroAge[S]<.5f){
            const float Flick=FMath::Sin(UE_PI*MicroAge[S]/.5f)*MicroSize[S];
            Out.Hand[S].Curl[1+MicroFinger[S]]+=Flick;
            if(MicroFinger[S]<3) Out.Hand[S].Curl[2+MicroFinger[S]]+=Flick*.4f;
        }
    }
    Out.Wick=Wick;
    Out.Taps=Taps;
}

FHandGoal HandsAt(const FHandClock& C,const FHandKit& Kit,const FGloveRig& Rig)
{
    FHandGoal G;
    G.bTimed=true;
    G.Hand[0]=Kit.Rest[0];
    G.Hand[1]=Kit.Rest[1];
    const double HalfRack=FMath::Min(10.,1.8*(C.Count-1));
    // Longer hands than the watchman's stop that much further back.
    const double Long=FMath::Max(0.,double(Kit.Scale*Kit.Girth)-.87)*12.;
    // Behind the row, fingers reaching in, one hand a touch ahead of the other.
    // One hand throws (see ThrowHand) and the other stays where it was, unless
    // two people share the throw.
    const bool Lone=Kit.Form!=EHandForm::TwoPeople &&
        (C.Beat==EHandBeat::Ready || C.Beat==EHandBeat::Push || C.Beat==EHandBeat::Follow || C.Beat==EHandBeat::Tap);
    auto Behind=[&](double X,double Z,double Wide,float Turn,float Lift){
        for(int32 S=0;S<2;++S){
            if((C.Count<2 && S==0) || (Lone && S==1)) continue;
            auto& H=G.Hand[S];
            // Behind a short row there is no room for both to angle inward:
            // they come round to point straight at it, and stay a palm apart.
            // The further round they angle, the further apart they must be.
            const double Apart=FMath::Max(9.8,17.1-.125*Turn)+7.*FMath::Max(0.,double(Kit.Scale*Kit.Girth)-.86);
            const double Out=FMath::Max(HalfRack+6.2+Wide,FMath::Max(double(Kit.Clear),Apart));
            const float Close=FMath::Clamp(float(12.4-Out)/3.f,0.f,1.f);
            H.At={X+(S?-.5:.45)+Long+4.1*Close,Out+(S?0:.5),Z+(S?0:.3)};
            H.Turn=Turn+(S?3:-4)+14.f*Close; H.Lift=Lift; H.Bank=S?9:2; H.Spread=.9f-.6f*Close;
            const float Open5[5]={-.2f,-.35f,-.3f,-.2f,-.1f};
            for(int32 I=0;I<5;++I) H.Curl[I]=Open5[I]+(S?-.06f*I:0);
        }
    };
    auto Both=[&](auto&& Change){for(int32 S=0;S<2;++S) Change(G.Hand[S],S);};
    const auto Step=[](float A,float B,float X){return FMath::SmoothStep(A,B,X);};
    // Empty gloves only slide: back from a blow, away at the end.
    if(Kit.Flat() && C.Beat!=EHandBeat::Law){
        const float Slid=C.Beat==EHandBeat::Hit?Step(0,.1f,C.T)*(1-Step(.25f,.4f,C.T))*(C.bGuarded?.4f:.5f+.5f*C.Weight):
            C.Beat==EHandBeat::LetGo?2.5f*Step(0,.8f,C.T):0;
        Both([&](FHandShape& H,int32){H.At.X+=Slid;});
        G.Stiff=C.Beat==EHandBeat::Hit?1.9f:.6f;
        return G;
    }
    switch(C.Beat){
    case EHandBeat::Think: break;
    case EHandBeat::Ready:
        Behind(20.2,5.4,.2,42,-12);
        G.Body={-1.2,0,-.4};
        break;
    case EHandBeat::Push:{
        const float T=FMath::Clamp(C.T,0.f,1.f);
        Behind(FMath::Lerp(20.4,18.0,double(T)),5.6,-.2,52,-14);
        G.Body={-1.2-1.2*T,0,-.6};
        G.Stiff=2.4f;
        break;
    }
    case EHandBeat::Follow:
        if(C.T<.2f){Behind(16.9,4.6,-1.2,56,-16); G.Body={-2.6,0,-.9};}
        else{Behind(19.8,7.6,1.4,34,6); G.Body={-1.,0,-.2};}
        G.Stiff=1.6f;
        break;
    case EHandBeat::Tap:
        Behind(20.2,5.4,.2,50,-12);
        if(C.T<.26f){
            auto& H=G.Hand[1];
            H.Turn=70; H.Lift=-26; H.Bank=8; H.Spread=.4f;
            for(int32 I=0;I<5;++I) H.Curl[I]=Finger.C[I];
            Reach(H,FVector(13.6,9,C.T>.1f && C.T<.18f?2.2:4.4),1,Kit,Rig,true);
            // A hand that stayed home during the throw has further to come.
            if(Lone){
                const float In=Step(0,.14f,C.T);
                const FHandShape& Home_=Kit.Rest[1];
                H.At=FMath::Lerp(Home_.At,H.At,double(In));
                H.Turn=FMath::Lerp(Home_.Turn,H.Turn,In);
                H.Lift=FMath::Lerp(Home_.Lift,H.Lift,In);
                H.Bank=FMath::Lerp(Home_.Bank,H.Bank,In);
                for(int32 I=0;I<5;++I) H.Curl[I]=FMath::Lerp(Home_.Curl[I],H.Curl[I],In);
            }
            G.Taps=1;
        }
        G.Body={-1.4,0,-.5};
        G.Stiff=1.9f;
        break;
    case EHandBeat::Shown:
        Both([&](FHandShape& H,int32 S){
            // Drawn up off the wood, ready to reach over the rail.
            H.At+=FVector(.4,-.58,3.4);
            if(C.Luck<0){H.At.Z+=2.2; H.Bank+=58; H.Turn-=8; for(float& V:H.Curl) V=-.6f;}
        });
        if(C.Luck>0 && C.T>.1f){
            auto& H=G.Hand[1];
            const bool Down_=(C.T>.24f && C.T<.34f) || (C.T>.44f && C.T<.54f);
            H.At={19.4,10.2,Down_?1.4:4.6}; H.Turn=50; H.Lift=Down_?-16.f:-6.f; H.Bank=40;
            for(int32 I=0;I<5;++I) H.Curl[I]=Fist.C[I];
            G.Stiff=1.8f;
        }
        break;
    case EHandBeat::Collect:{
        const float Slide=FMath::Square(FMath::Clamp((C.T-.2f)/.8f,0.f,1.f));
        if(C.T<.86f){
            Behind(17.6+4.2*Slide,FMath::Lerp(4.6,6.,double(Slide)),.4+1.2*Slide,56,-16+14*Slide);
            Both([&](FHandShape& H,int32){for(float& V:H.Curl) V+=.5f*Slide;});
        }
        G.Body={-1.4*(1-Slide),0,-.4*(1-Slide)};
        G.Stiff=2.f;
        break;
    }
    case EHandBeat::Watch:
        Both([&](FHandShape& H,int32 S){
            H.At+=FVector(-.4,0,0);
            for(int32 I=1;I<5;++I) H.Curl[I]-=S?.25f:.12f;
        });
        G.Body={-1.1,0,-.5};
        break;
    case EHandBeat::Hit:{
        // The blow is felt by how hard it landed.
        const float Jerk=Step(0,.08f,C.T)*(1-Step(.2f,.34f,C.T));
        if(C.bGuarded){
            Both([&](FHandShape& H,int32 S){H.At.Z+=2.2*Jerk; H.Lift+=16*Jerk; for(float& V:H.Curl) V-=(S?.5f:.35f)*Jerk;});
        }else if(C.Weight<=1){
            Both([&](FHandShape& H,int32){H.Lift+=7*Jerk; for(int32 I=1;I<5;++I) H.Curl[I]-=.7f*Jerk;});
        }else if(C.Weight==2){
            Both([&](FHandShape& H,int32 S){H.At+=FVector(1.7,.4,.5)*Jerk; for(float& V:H.Curl) V+=(S?.25f:.4f)*Jerk;});
            G.Body={1.4*Jerk,0,.2*Jerk};
        }else{
            auto& Up=G.Hand[1];
            Up.At+=FVector(2.4,.8,6.5)*Jerk; Up.Lift+=26*Jerk; Up.Bank+=20*Jerk;
            for(float& V:Up.Curl) V=FMath::Lerp(V,-.6f,Jerk);
            auto& Holds=G.Hand[0];
            Holds.At+=FVector(1.2,.3,0)*Jerk;
            for(float& V:Holds.Curl) V=FMath::Lerp(V,.65f,Jerk);
            G.Body={2.8*Jerk,0,.5*Jerk};
        }
        G.Stiff=1.9f;
        break;
    }
    case EHandBeat::Answer:{
        // A knuckle on the edge, meeting the sound of the reply at .54 s.
        auto& H=G.Hand[1];
        const bool Land=C.T>=.5f && C.T<.62f;
        // Up off the wood first, then in: fingers swung toward the rail while
        // still low would have to be thrown over it.
        const float Come=Step(.06f,.34f,C.T);
        H.At={Land?19.6:20.2,FMath::Lerp(Kit.Rest[1].At.Y,10.,double(Come)),Land?2.4:6.4};
        H.Turn=FMath::Lerp(Kit.Rest[1].Turn,66.f,Come); H.Lift=Land?-22.f:-4.f; H.Bank=24;
        for(int32 I=0;I<5;++I) H.Curl[I]=Fist.C[I];
        G.Body={-.8,0,-.2};
        G.Stiff=2.f;
        break;
    }
    case EHandBeat::Law:{
        // The rival's own sign for its rule, played straight through from rest;
        // where the player has broken it, the same hands get it wrong.
        const FGesture Sign=Build(EFidget::Law,C.bAnswered?1:0,Kit);
        const int32 Acting=!Kit.Has(1)?0:Sign.Side!=INDEX_NONE?Sign.Side:1;
        const FSpot Spot={{Kit.Token[0].At,Kit.Token[1].At},{Kit.Token[0].At,Kit.Token[1].At},Kit.Rest[Kit.DarnHand]};
        for(int32 H=0;H<2;++H){
            const int32 S=H?1-Acting:Acting;
            if(Sign.Track[H].IsEmpty() || !Kit.Has(S)) continue;
            FVector2D Body=FVector2D::ZeroVector;
            G.Hand[S]=Sample(Sign.Track[H],C.T,Kit.Rest[S],S,Kit,Rig,Spot,Body);
            if(!H) G.Body={Body.X,0,Body.Y};
        }
        for(const FHold& Hold:Sign.Holds) if(C.T>=Hold.From && C.T<Hold.To){
            const float U=(C.T-Hold.From)/(Hold.To-Hold.From);
            G.Holds[Hold.Token]=Hold.Who?1-Acting:Acting;
            G.Spin[Hold.Token]=U*Hold.Spin;
            if(Hold.Snips) G.Open[Hold.Token]=FMath::Abs(FMath::Sin(UE_PI*Hold.Snips*U))*28;
        }
        Knock(G,Sign,C.T);
        for(float At:Sign.Taps) if(C.T>=At) ++G.Taps;
        G.Stiff=Sign.Stiff;
        break;
    }
    case EHandBeat::LetGo:
        Both([&](FHandShape& H,int32 S){
            H.At+=FVector(1.2,.6,1.4+S*.8)*Step(0,.6f,C.T);
            for(float& V:H.Curl) V=FMath::Lerp(V,-.9f,Step(.05f+S*.15f,.55f+S*.15f,C.T));
        });
        G.Stiff=.6f;
        break;
    }
    // One paw does what the busier of two hands would.
    if(!Kit.Has(1) && C.Beat!=EHandBeat::Think && C.Beat!=EHandBeat::Law) G.Hand[0]=G.Hand[1];
    return G;
}
}
