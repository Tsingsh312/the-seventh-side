#include "RivalHands.h"
#include "RivalHandKit.h"
#include "Scenery.h"
#include "Engine/SkeletalMesh.h"
#include <utility>

namespace DiceTable
{
namespace
{
    constexpr double TableTop=-1.01, DieTop=1.8, FeltEdge=13.4;

    struct FKitRow { int32 Rival; FHandKit Kit; };

    TArray<FKitRow> Rows()
    {
        TArray<FKitRow> Out;
        // 值夜人. Grey wool, a green coat, a lantern by the left hand and a die
        // of its own by the right.
        FHandKit W={};
        W.Form=EHandForm::Pair;
        W.Body=TEXT("SK_Watch_body"); W.Arm=TEXT("SK_Watch_arm"); W.Hand=TEXT("SK_Watch_hand");
        const FHandKit::FFinish Finishes[]={
            {TEXT("HandKnit"),TEXT("WatchWool")},{TEXT("HandRib"),TEXT("WatchRib")},{TEXT("HandFuzz"),TEXT("WatchFuzz")},
            {TEXT("HandDarn"),TEXT("HandDarn")},{TEXT("HandTweed"),TEXT("HandTweed")},{TEXT("HandMelton"),TEXT("HandMelton")},
            {TEXT("HandScarf"),TEXT("HandScarf")},{TEXT("HandButton"),TEXT("HandButton")},{TEXT("HandHorn"),TEXT("HandHorn")}
        };
        for(int32 I=0;I<UE_ARRAY_COUNT(Finishes);++I) W.Finish[I]=Finishes[I];
        W.Scale=.86f; W.Tempo=1.f;
        W.bLamp=true; W.PropR=1.95f; W.PropH=7.8f;
        W.Still=[](FSet& Set,const FHandKit& Kit){Lantern(Set,Kit.PropAt);};
        W.Own[0]=EFidget::ChinRest; W.Own[1]=EFidget::Rub; W.Own[2]=EFidget::Work;
        W.Restless=2;
        auto Often=[&](EFidget Id,uint8 N){W.Weight[int32(Id)]=N;};
        Often(EFidget::Settle,3); Often(EFidget::ChinRest,3); Often(EFidget::Scratch,1); Often(EFidget::Clasp,1);
        Often(EFidget::Drum,4); Often(EFidget::Rub,3); Often(EFidget::Count,2); Often(EFidget::Trace,1);
        Often(EFidget::Sweep,1); Often(EFidget::Turn,3); Often(EFidget::Lift,2); Often(EFidget::Work,3);
        Often(EFidget::Lean,1); Often(EFidget::Mend,2);
        // Never a mirror pair. Both lie on the wood behind the rail, heel and
        // finger pads down: the left almost flat, the right gently arched.
        // At.Z 0 lets the grounding set the height.
        W.Rest[0]={{20.2,19.4,0},-5,2,6,{-.1f,.12f,.06f,-.04f,-.26f},.55f};
        W.Rest[1]={{21.2,15.4,0},11,8,16,{.1f,.4f,.24f,.15f,.07f},.65f};
        W.PropAt={11.,-22.4,TableTop};
        W.Token[0].Build=[](FSet& Set,FSet&){OwnDie(Set);};
        W.Token[0].At={16.2,6.2,TableTop+.86};
        W.Token[0].bUpright=true;
        W.Token[0].Lie=FRotator(0,17,0);
        W.DarnHand=0;
        Out.Add({0,W});
        for(auto [Rival,Kit]:{std::pair<int32,FHandKit(*)()>{1,Kit01},{2,Kit02},{3,Kit03},{4,Kit04},{5,Kit05},
            {6,Kit06},{7,Kit07},{8,Kit08},{9,Kit09},{10,Kit10},{11,Kit11},{12,Kit12},{13,Kit13},
            {14,Kit14},{15,Kit15},{16,Kit16},{17,Kit17},{18,Kit18},{19,Kit19},{20,Kit20},{21,Kit21}}) Out.Add({Rival,Kit()});
        return Out;
    }

    void Unpack(const FHandShape& S,float* C)
    {
        C[0]=S.At.X; C[1]=S.At.Y; C[2]=S.At.Z; C[3]=S.Turn; C[4]=S.Lift; C[5]=S.Bank;
        for(int32 I=0;I<5;++I) C[6+I]=S.Curl[I];
        C[11]=S.Spread;
    }

    FHandShape Pack(const float* C)
    {
        FHandShape S;
        S.At={C[0],C[1],C[2]}; S.Turn=C[3]; S.Lift=C[4]; S.Bank=C[5];
        for(int32 I=0;I<5;++I) S.Curl[I]=C[6+I];
        S.Spread=C[11];
        return S;
    }

    // Lowest a glove may go at a point: the table, or the brass of the tray.
    double Floor(const FVector& At)
    {
        const double Over=FMath::Clamp((17.-At.X)/2.8,0.,1.)*FMath::Clamp((21.8-FMath::Abs(At.Y))/1.4,0.,1.);
        return FMath::Lerp(TableTop,1.62,Over);
    }
}

FLinearColor Ink(uint32 Hex)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
}

void Cast(FHandKit& Kit,const TCHAR* Slot,const TCHAR* Master,uint32 Hex,float TileU,float TileV,
          const TCHAR* Map,float Relief,float Rough,float Metal,float Sheen)
{
    Kit.Ink.Add({Slot,Master,Ink(Hex),TileU,TileV,Map,Relief,Rough,Metal,Sheen});
}

const FHandKit* HandsOf(int32 Rival)
{
    static const TArray<FKitRow> All=Rows();
    for(const auto& Row:All) if(Row.Rival==Rival) return &Row.Kit;
    return nullptr;
}

FTransform WristAt(const FHandShape& S,int32 Side)
{
    const double M=Side?-1.:1.;
    return FTransform(FRotator(S.Bank,S.Turn*M,-S.Lift*M),FVector(S.At.X,Side?S.At.Y:-S.At.Y,S.At.Z),FVector(1,M,1));
}

// Blender's layout of the watchman's glove, in cm from the wrist. The meshes
// other rivals bring share the rig, so the same tips serve them.
bool FGloveRig::Init(USkeletalMesh* Mesh,float Girth)
{
    Parent.Reset();
    Fat=Girth;
    if(!Mesh) return false;
    const auto& Ref=Mesh->GetRefSkeleton();
    Rest=Ref.GetRefBonePose();
    Bind=Rest;
    for(int32 K=0;K<Bind.Num();++K){
        const int32 P=Ref.GetParentIndex(K);
        if(P>=0) Bind[K]*=Bind[P];
    }
    const TCHAR* Names[]={TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")};
    struct FDigit { FVector Base; double Length, Splay, Angle; };
    const FDigit Digits[]={
        {{3.00,9.45,.22},7.65,.054,7},{{.86,9.75,.45},8.40,.005,10},
        {{-1.24,9.36,.25},7.74,-.043,14},{{-3.17,8.59,-.20},6.05,-.116,19}
    };
    FVector Tips[5]={{6.21,10.53,-3.01}};
    for(int32 I=0;I<4;++I){
        const auto& D=Digits[I];
        FVector P=D.Base;
        const double Share[]={.46,.29,.25}, Arc[]={1,1.87,2.42};
        for(int32 J=0;J<3;++J){
            const double A=FMath::DegreesToRadians(D.Angle*Arc[J]);
            P+=D.Length*Share[J]*FVector(D.Splay,FMath::Cos(A),-FMath::Sin(A)).GetSafeNormal();
        }
        Tips[I+1]=P;
    }
    for(int32 I=0;I<5;++I){
        for(int32 J=0;J<3;++J){
            Bone[I][J]=Ref.FindBoneIndex(*FString::Printf(TEXT("%s_0%d_r"),Names[I],J+1));
            if(Bone[I][J]<1) return false;
        }
        End[I]=Bind[Bone[I][2]].InverseTransformPosition(FVector(Tips[I].X,-Tips[I].Y,Tips[I].Z));
    }
    Parent.SetNum(Rest.Num());
    for(int32 K=0;K<Rest.Num();++K) Parent[K]=Ref.GetParentIndex(K);
    return true;
}

// Curl about the palm's axis in bind space. The glove was sewn half relaxed:
// -1 takes that curve out, +1 closes the fist.
FQuat FGloveRig::Joint(int32 I,int32 J,float Curl,float Spread) const
{
    const double Sewn[]={8,7,10,14,19}, Share[]={1,.87,.55}, Fan[]={0,-3.05,-.29,2.46,6.62};
    const double Close[5][3]={{16,40,44},{66,82,58},{68,84,58},{68,82,56},{66,80,54}};
    const int32 K=Bone[I][J];
    const FQuat Q=Bind[Parent[K]].GetRotation();
    const float C=FMath::Clamp(Curl,-1.2f,1.1f);
    const double Degrees=C<0?Sewn[I]*Share[J]*C:Close[I][J]*C;
    FQuat Turn(Q.UnrotateVector(FVector::ForwardVector),FMath::DegreesToRadians(Degrees));
    if(J==0){
        // The thumb also folds in across the palm as it closes.
        const double Side=I==0?-26.*C:Fan[I]*Spread*(1.-.7*FMath::Max(0.f,C));
        Turn=FQuat(Q.UnrotateVector(FVector::UpVector),FMath::DegreesToRadians(Side))*Turn;
    }
    return (Turn*Rest[K].GetRotation()).GetNormalized();
}

void FGloveRig::Bend(const float Curl[5],float Spread,TArray<FTransform>& Local,TArray<FTransform>& Global) const
{
    Local=Rest;
    for(int32 I=0;I<5;++I) for(int32 J=0;J<3;++J) Local[Bone[I][J]].SetRotation(Joint(I,J,Curl[I],Spread));
    Global=Local;
    for(int32 K=0;K<Global.Num();++K) if(Parent[K]>=0) Global[K]*=Global[Parent[K]];
}

bool FGloveRig::Fit(const FHandPose& Pose,TArray<FTransform>& Local) const
{
    if(!Ready()) return false;
    TArray<FTransform> Global;
    Bend(Pose.Curl,Pose.Spread,Local,Global);
    return true;
}

static FVector Flip(const FVector& P){return {P.X,-P.Y,P.Z};}
static constexpr float Thick[]={1.15f,1.f,1.02f,.98f,.84f};

void FGloveRig::Digit(int32 I,float Curl,float Spread,FDot Out[4]) const
{
    FTransform At=Bind[Parent[Bone[I][0]]];
    for(int32 J=0;J<3;++J){
        FTransform Local=Rest[Bone[I][J]];
        Local.SetRotation(Joint(I,J,Curl,Spread));
        At=Local*At;
        Out[J].At=Flip(At.GetLocation());
    }
    Out[3].At=Flip(At.TransformPosition(End[I]));
    const float T=Thick[I]*Fat;
    Out[0].Radius=T*1.35f; Out[1].Radius=T*1.08f; Out[2].Radius=T; Out[3].Radius=T*.35f;
}

void FGloveRig::Dots(const float Curl[5],float Spread,TArray<FDot>& Out) const
{
    Out.Reset();
    if(!Ready()) return;
    // Palm pads and the ribbed cuff ride on the hand bone and never move.
    Out.Append({{{2.4,4.1,-1.15},1.85f},{{-2.1,4.75,-1.1},1.45f},{{0,.6,0},2.15f},{{.2,7.2,.1},1.9f},
                {{0,-3.8,0},2.5f},{{2.4,-3.8,0},2.2f},{{-2.4,-3.8,0},2.2f},{{2.6,0,0},2.2f},{{-2.6,0,0},2.2f}});
    for(auto& D:Out) D.Radius*=Fat;
    FDot Finger[4];
    for(int32 I=0;I<5;++I){
        Digit(I,Curl[I],Spread,Finger);
        Out.Append(Finger,4);
    }
}

FVector FGloveRig::Tip(const float Curl[5],float Spread,int32 Finger) const
{
    if(!Ready()) return FVector::ZeroVector;
    TArray<FTransform> Local,Global;
    Bend(Curl,Spread,Local,Global);
    return Flip(Global[Bone[Finger][2]].TransformPosition(End[Finger]));
}

FVector FGloveRig::Pinch(const float Curl[5],float Spread) const
{
    return (Tip(Curl,Spread,0)+Tip(Curl,Spread,1))*.5;
}

void FHandPuppet::Reset(const FHandKit& Kit)
{
    *this=FHandPuppet();
    for(int32 S=0;S<2;++S) Unpack(Kit.Rest[S],X[S]);
    for(int32 T=0;T<HandTokens;++T){
        Lies[T]=Kit.Token[T].At;
        Kept[T]=Kit.Token[T].Lie.Quaternion();
    }
}

const FHandFrame& FHandPuppet::Step(float Dt,const FHandGoal& Goal,const FHandKit& Kit,const FGloveRig& Rig)
{
    Dt=FMath::Clamp(Dt,0.f,.1f);
    const int32 Steps=FMath::CeilToInt(Dt*120.f);
    const float H=Steps?Dt/Steps:0;
    // Wrist, hand angles and fingers each answer at their own speed.
    static constexpr float Omega[Channels]={15,15,15,16,16,16,19,23,22,21,20,13};
    static constexpr float Zeta[Channels]={.68f,.68f,.68f,.68f,.68f,.68f,.6f,.62f,.6f,.58f,.56f,.8f};
    for(int32 S=0;S<2;++S){
        float Want[Channels];
        Unpack(Goal.Hand[S],Want);
        // The hands never start together: the right one answers a shade later.
        const float Pace=Goal.Stiff*(Goal.bTimed?1.f:Kit.Snap)*(S?.93f:1.06f);
        for(int32 N=0;N<Steps;++N) for(int32 C=0;C<Channels;++C){
            const float W=Omega[C]*Pace;
            V[S][C]+=(W*W*(Want[C]-X[S][C])-2*FMath::Min(1.f,Zeta[C]*(Goal.bTimed?1.f:Kit.Calm))*W*V[S][C])*H;
            if(C==2){
                // No arm moves faster than this, whichever way it goes.
                const float Fast=FMath::Sqrt(FMath::Square(V[S][0])+FMath::Square(V[S][1])+FMath::Square(V[S][2]));
                if(Fast>72.f) for(int32 A=0;A<3;++A) V[S][A]*=72.f/Fast;
                for(int32 A=0;A<3;++A) X[S][A]+=V[S][A]*H;
            }else if(C>2) X[S][C]+=V[S][C]*H;
        }
    }
    for(int32 N=0;N<Steps;++N){
        BodySpeed+=(81.*(Goal.Body-Body)-2*.8*9.*BodySpeed)*H;
        Body+=BodySpeed*H;
    }
    Clock+=Dt;
    Wick=FMath::FInterpTo(Wick,Goal.Wick,Dt,5.f);

    // Breathing: the chest, the shoulders and the weight on the forearms.
    const double Breath=FMath::Sin(UE_DOUBLE_PI*2*Clock/4.1);
    Out.Body=Body+FVector(.16*FMath::Sin(UE_DOUBLE_PI*2*Clock/4.1+.7)+.22*FMath::Sin(Clock*.53),
                          .34*FMath::Sin(Clock*.71+1.3),.3*Breath);
    TArray<FGloveRig::FDot> Dots;
    for(int32 S=0;S<2;++S){
        FHandShape Shape=Pack(X[S]);
        const double T=Clock+S*1.7;
        Shape.At+=FVector(.09*FMath::Sin(T*1.31)+.05*Breath,.08*FMath::Sin(T*.87+S),.1*FMath::Max(0.,FMath::Sin(T*1.53+S*2)));
        Shape.Turn+=1.1f*FMath::Sin(float(T)*.63f+S);
        Shape.Bank+=.9f*FMath::Sin(float(T)*.91f);
        // Small restless remainders, no two fingers in step.
        for(int32 I=0;I<5;++I)
            Shape.Curl[I]+=.055f*FMath::Sin(float(T)*(1.15f+.41f*I+.13f*S)+I*2.1f)+.032f*FMath::Sin(float(T)*(2.9f-.29f*I)+S+I);
        // Bare cloth does none of that. It lies as it was left.
        const bool Flat=Kit.Flat();
        if(Flat){
            Shape=Pack(X[S]);
            for(float& Curl:Shape.Curl) Curl=0;
        }
        FHandPose& Pose=Out.Hand[S];
        for(int32 I=0;I<5;++I) Pose.Curl[I]=Shape.Curl[I];
        Pose.Spread=Shape.Spread;
        auto Place=[&](){
            Pose.Wrist=WristAt(Shape,S);
            Pose.Wrist.MultiplyScale3D(FVector(Kit.Scale));
        };
        if(Flat){
            // The mesh is its own table contact; the rig's round fingers are not in it.
            Back[S]=Up[S]=0;
            Place();
            continue;
        }
        Rig.Dots(Pose.Curl,Pose.Spread,Dots);
        const double X0=Shape.At.X, Z0=Shape.At.Z;
        // Rest the lowest part of the glove on whatever is under it.
        auto Ground=[&](double Back_){
            Shape.At.X=X0+Back_; Shape.At.Z=Z0; Place();
            auto Under=[&](const FGloveRig::FDot& D){
                const FVector P=Pose.Wrist.TransformPosition(D.At);
                return Floor(P)+D.Radius*Kit.Scale*.94-P.Z;
            };
            // The heel and palm carry the hand.
            double Heel=0;
            for(int32 I=0;I<9 && I<Dots.Num();++I) Heel=FMath::Max(Heel,Under(Dots[I]));
            // A finger that would press into the wood gives way a little, as a
            // resting finger does. Only what it cannot give lifts the hand.
            double Sunk=Heel;
            for(int32 F=0;F<5 && Dots.Num()>=29;++F){
                FGloveRig::FDot Digit[4];
                auto Deep=[&](float Give){
                    Rig.Digit(F,Shape.Curl[F]-Give,Pose.Spread,Digit);
                    double D=-100;
                    for(const auto& At:Digit) D=FMath::Max(D,Under(At));
                    return D;
                };
                double Depth=Deep(0);
                float Give=0;
                if(Depth>Heel){
                    float Low=0, High=.35f;
                    if(Deep(High)<=Heel) for(int32 I=0;I<6;++I){
                        const float Mid=(Low+High)*.5f;
                        (Deep(Mid)>Heel?Low:High)=Mid;
                    }
                    // A finger pushed hard, as in a knock, keeps its shape.
                    Give=High*float(1.-FMath::SmoothStep(.9,1.8,Depth-Heel));
                    Depth=Deep(Give);
                }
                Pose.Curl[F]=Shape.Curl[F]-Give;
                for(int32 I=0;I<4;++I) Dots[9+F*4+I]=Digit[I];
                Sunk=FMath::Max(Sunk,Depth);
            }
            if(Sunk>0){Shape.At.Z+=Sunk;Place();}
            return Sunk;
        };
        // The curls as intended; Ground may ease a finger off the wood.
        // How much further off it must sit for no part to cross, as seen, a die
        // that may be lying against the far side of the tray.
        double Need=0;
        if(!Goal.Eye.IsZero()) for(int32 Try=0;Try<3;++Try){
            Ground(Need);
            double Short=0;
            for(const auto& D:Dots){
                const FVector P=Pose.Wrist.TransformPosition(D.At)-FVector(0,0,Kit.Sink);
                const double Past=(Goal.Eye.Z-DieTop)/FMath::Max(1.,Goal.Eye.Z-P.Z);
                const FVector Hit=Goal.Eye+(P-Goal.Eye)*Past;
                if(FMath::Abs(Hit.Y)<19.5) Short=FMath::Max(Short,(FeltEdge-(Hit.X-D.Radius*Kit.Scale*Past))/Past);
            }
            Need+=Short;
        }
        // Drawn back quickly, let out again slowly.
        Back[S]=FMath::FInterpTo(Back[S],float(Need),Dt,Need>Back[S]?22.f:4.f);
        // Lifted off whatever it meets no faster than an arm can, and let
        // down softly.
        const float Sunk=float(Ground(Back[S]));
        // Never more than a few millimetres behind, so nothing shows through.
        Up[S]=bSettled?(Sunk>Up[S]?FMath::Max(Sunk-.18f,FMath::Min(Sunk,Up[S]+48.f*Dt)):FMath::FInterpTo(Up[S],Sunk,Dt,12.f)):Sunk;
        Shape.At.Z+=Up[S]-Sunk;
        Place();
        // A paw's skin ends well above the round fingers it is grounded by.
        Pose.Wrist.AddToTranslation({0,0,-Kit.Sink});
    }

    bSettled|=Dt>0;
    for(int32 T=0;T<HandTokens;++T){
        const FHandToken& Token=Kit.Token[T];
        const int32 Held=Goal.Holds[T];
        if(!Goal.At[T].IsZero() && Held==INDEX_NONE) Lies[T]=FMath::VInterpTo(Lies[T],Goal.At[T],Dt,16.f);
        Push[T]=FMath::VInterpTo(Push[T],Goal.Push[T],Dt,14.f);
        Tip[T]=FMath::RInterpTo(Tip[T],Goal.Tip[T],Dt,14.f);
        FQuat Turn;
        if(Token.bDial){
            // A wheel on its pin: a hand turns it a notch and lets go.
            if(Held!=INDEX_NONE) Turned[T]=Dial[T]+Goal.Spin[T];
            else{
                Dial[T]=FMath::GridSnap(Turned[T],30.f);
                Turned[T]=FMath::FInterpTo(Turned[T],Dial[T],Dt,12.f);
            }
            Lies[T]=Token.At;
            Out.Token[T]=FTransform(FRotator(Token.Lie.Pitch,Token.Lie.Yaw+Turned[T],Token.Lie.Roll),Token.At);
            Out.Open[T]=0;
            continue;
        }
        float Walk=0;
        if(Held!=INDEX_NONE){
            const FHandPose& Pose=Out.Hand[Held];
            FVector In=Pose.Wrist.TransformPosition(Rig.Pinch(Pose.Curl,Pose.Spread)+Token.Grip);
            if(Token.bTip) In=Pose.Wrist.TransformPosition(Rig.Tip(Pose.Curl,Pose.Spread,1))+Token.Grip;
            if(Token.bKnuckle && Rig.Ready()){
                // Over the backs of the fingers and back again, a flip at each.
                Walk=3.f*(1.f-FMath::Abs(1.f-2.f*FMath::Frac(Goal.Spin[T]/360.f)));
                const int32 From=FMath::Min(2,int32(Walk));
                FGloveRig::FDot A[4], B[4];
                Rig.Digit(1+From,Pose.Curl[1+From],Pose.Spread,A);
                Rig.Digit(2+From,Pose.Curl[2+From],Pose.Spread,B);
                const FVector On=FMath::Lerp(A[1].At,B[1].At,double(Walk-From));
                In=Pose.Wrist.TransformPosition(On+FVector(0,0,A[1].Radius+.25))+Token.Grip;
            }
            Lies[T]=FMath::VInterpTo(Lies[T],In+FVector(0,0,Goal.Toss[T]),Dt,34.f);
            Turned[T]=Goal.Spin[T];
        }else Turned[T]=FMath::FInterpTo(Turned[T],FMath::GridSnap(Turned[T],
            Token.bFlip?Token.Detent:Token.bUpright?90.f:360.f),Dt,12.f);
        if(Token.bKnuckle) Turn=(Token.Lie+FRotator(Walk*180.f,0,0)).Quaternion();
        else if(Token.bFlip) Turn=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Turned[T]))*Token.Lie.Quaternion();
        else if(Token.bUpright){
            // It keeps its own heading, whatever the wrist does.
            const FRotator Base=Held!=INDEX_NONE?Token.Held:Token.Lie;
            const FQuat Want=FRotator(Base.Pitch+Turned[T]*.5f,Base.Yaw+Turned[T],Base.Roll).Quaternion();
            Turn=bSettled && Dt>0?FQuat::Slerp(Kept[T],Want,FMath::Min(1.f,Dt*18.f)):Want;
        }else{
            const FQuat Lying=Token.Lie.Quaternion();
            const FQuat InHand=Held!=INDEX_NONE?Out.Hand[Held].Wrist.GetRotation()*Token.Held.Quaternion():Lying;
            const FQuat Now=Kept[T];
            Turn=Dt>0?FQuat::Slerp(Now,InHand,FMath::Min(1.f,Dt*18.f)):InHand;
        }
        FTransform Place(Turn,Lies[T]);
        if(!Token.bUpright && !Token.bFlip && !Token.bKnuckle && Turned[T]!=0)
            Place.SetRotation(Turn*FQuat(FVector::RightVector,FMath::DegreesToRadians(Turned[T])));
        // The knock is added to what is shown, never to what is kept.
        Kept[T]=Place.GetRotation();
        Place.SetRotation(Tip[T].Quaternion()*Kept[T]);
        Place.AddToTranslation(Push[T]);
        Out.Token[T]=Place;
        Out.Open[T]=Goal.Open[T];
    }
    Out.Wick=Wick;
    return Out;
}

FTransform HandCamera(double Glance)
{
    return FTransform(FRotator(-60.+8.*Glance,0,0),FVector(-30.7-9.3*Glance,0,57.68));
}

FWatchView WatchView(EWatchView View,double Aspect)
{
    if(View==EWatchView::Seat){
        const FVector Seat(-46,-6,22);
        return {FTransform((FVector(40,0,7)-Seat).Rotation(),Seat),.226};
    }
    return {HandCamera(View==EWatchView::Look?1.:0.),FMath::Max(58./Aspect,34.)/120.};
}

FArmLine WatchArm(const FHandPose& Hand,int32 Side,FVector Body)
{
    const double S=Side?1.:-1.;
    const FVector Wrist=Hand.Wrist.GetLocation();
    FVector Shoulder=FVector(40,20*S,30)+Body;
    constexpr double Upper=33,Lower=23;
    // The sleeve is of a fixed length. Reaching past it, to a far corner, the
    // shoulder gives way: otherwise the open end of the cuff shows.
    if(FVector::Distance(Wrist,Shoulder)>Upper+Lower-.05) Shoulder=Wrist+(Shoulder-Wrist).GetSafeNormal()*(Upper+Lower-.05);
    const FVector Axis=(Wrist-Shoulder).GetSafeNormal();
    const double D=FMath::Min(FVector::Distance(Wrist,Shoulder),Upper+Lower-.05);
    const double Along=(D*D+Upper*Upper-Lower*Lower)/(2*D);
    const FVector Center=Shoulder+Axis*Along;
    // Elbows wide and low while the hands lie down, tucked under a raised one.
    const double Raised=FMath::SmoothStep(6.,15.,Wrist.Z);
    FVector Behind=Wrist-Hand.Wrist.TransformVector(FVector::RightVector).GetSafeNormal()*24;
    Behind.Z=FMath::Max(Behind.Z,6.);
    // The elbow mostly follows the hand round, so that no wrist folds back.
    const FVector Pole=FMath::Lerp(FMath::Lerp(FVector(33,38*S,4),FVector(21,19.5*S,3.5),Raised),Behind,.65);
    const FVector Out=FVector::VectorPlaneProject(Pole-Center,Axis).GetSafeNormal();
    return {Shoulder,Center+Out*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along)),Wrist};
}

// Preserve each cross-section through a circular elbow fillet. Transport
// the inner fold (-Y in the imported mesh) along the inside of the bend.
bool FitSleeve(USkeletalMesh* Mesh,const FArmLine& Arm,TArray<FTransform>& Local,float Rest)
{
    if(!Mesh) return false;
    const auto& Ref=Mesh->GetRefSkeleton();
    Local=Ref.GetRefBonePose();
    TArray<FTransform> Bind=Local, Posed=Local;
    const FVector A=(Arm.Elbow-Arm.Shoulder).GetSafeNormal(), B=(Arm.Wrist-Arm.Elbow).GetSafeNormal();
    const FVector Axis=A.Cross(B).GetSafeNormal(), In=Axis.Cross(A);
    const double Angle=FMath::Acos(FMath::Clamp(A.Dot(B),-1.,1.)), R=5.93, Cut=R*FMath::Tan(.5*Angle);
    const FQuat Start=FRotationMatrix::MakeFromZY(-A,-In).ToQuat();
    const double Raised=FMath::SmoothStep(6.,15.,Arm.Wrist.Z);
    for(int32 K=0;K<Bind.Num();++K){
        const int32 Parent=Ref.GetParentIndex(K);
        if(Parent>=0) Bind[K]*=Bind[Parent];
        if(!Ref.GetBoneName(K).ToString().StartsWith(TEXT("coat"))) continue;
        const double D=-Bind[K].GetLocation().Z;
        const double S=(D-36)*(D<36?33./36:23./22);
        const double T=Angle*FMath::Clamp((S+Cut)/(2*Cut),0.,1.);
        FVector P=Arm.Elbow+A*(FMath::Min(S,-Cut)+R*FMath::Sin(T))
            +In*(R*(1-FMath::Cos(T)))+B*FMath::Max(0.,S-Cut);
        // Compress the supporting fold, or let the tabletop lift the thick
        // forearm padding. Both ends remain fixed at shoulder and wrist.
        P.Z-=Raised*2.35*FMath::Exp(-FMath::Square(S/6.));
        const double Resting=FMath::SmoothStep(36.,40.,D)*(1-FMath::SmoothStep(26.,30.,P.X));
        P.Z+=(1-Raised)*Resting*FMath::Max(0.,Rest-P.Z)*FMath::Clamp((58-D)/5.,0.,1.);
        Posed[K]=FTransform(FQuat(Axis,T)*Start*Bind[K].GetRotation(),P);
        Local[K]=Parent<0?Posed[K]:Posed[K].GetRelativeTransform(Posed[Parent]);
    }
    return Ref.FindBoneIndex(TEXT("coat16"))!=INDEX_NONE;
}

void Lantern(FSet& Set,FVector B)
{
    const FVector2D Foot[]={{0,0},{1.85,0},{1.94,.16},{1.87,.37},{1.55,.45},{1.38,.98},{1.58,1.17},{0,1.17}};
    const FVector2D Hood[]={{0,0},{1.8,0},{1.88,.14},{1.64,.28},{1.04,.64},{.92,1.06},{.65,1.16},{0,1.16}};
    Set.On(TEXT("SetBronze")).Lathe(B,Foot,28);
    Set.Lathe(B+FVector(0,0,4.52),Hood,28);
    // The key that turns the wick.
    const FVector Key(.8,.6,0);
    const FRotator Along(-90,36.87,0);
    Set.On(TEXT("Brass")).Disk(B+Key*1.35+FVector(0,0,.95),.17,.62,12,Along);
    Set.Disk(B+Key*1.95+FVector(0,0,.95),.42,.3,16,Along);
    Set.Disk(B+FVector(0,0,.42),1.65,.12,28);
    Set.Disk(B+FVector(0,0,4.4),1.54,.15,28);
    Set.On(TEXT("SetWarmGlow")).Ball(B+FVector(0,0,2.76),{1.25,1.25,2.08},FRotator::ZeroRotator,18);
    Set.On(TEXT("SetBronze"));
    for(int32 J=0;J<6;++J){
        const FVector D=FRotator(0,30+J*60,0).Vector();
        Set.Disk(B+D*1.42+FVector(0,0,1.1),.085,3.5,10);
    }
    TArray<FVector> Bail;
    for(int32 J=0;J<=22;++J){
        const double A=UE_DOUBLE_PI*J/22.;
        Bail.Add(B+FVector(0,1.74*FMath::Cos(A),4.67+3.04*FMath::Sin(A)));
    }
    Set.Tube(Bail,.109,8);
}

// An old bone die, a touch smaller than the ones in the tray.
void OwnDie(FSet& Set)
{
    constexpr double Edge=.8;
    Set.On(TEXT("SetBone")).Box(FVector::ZeroVector,FVector(2*Edge),FRotator::ZeroRotator,.2);
    Set.On(TEXT("CastInk"));
    static const FVector2D Layout[6][6]={
        {{0,0}},{{-1,-1},{1,1}},{{-1,-1},{0,0},{1,1}},{{-1,-1},{-1,1},{1,-1},{1,1}},
        {{-1,-1},{-1,1},{0,0},{1,-1},{1,1}},{{-1,-1},{-1,0},{-1,1},{1,-1},{1,0},{1,1}}
    };
    const FVector Up[6]={{0,0,1},{1,0,0},{0,1,0},{0,-1,0},{-1,0,0},{0,0,-1}};
    const int32 Value[6]={3,5,6,1,2,4};
    for(int32 F=0;F<6;++F){
        const FVector N=Up[F];
        const FVector A=FMath::Abs(N.Z)>.5?FVector(1,0,0):FVector(0,0,1), B=N.Cross(A);
        for(int32 P=0;P<Value[F];++P){
            const FVector2D At=Layout[Value[F]-1][P]*.38;
            const FVector Radii=FVector(.13)-N.GetAbs()*.09;
            Set.Ball(N*Edge+A*At.X+B*At.Y,Radii,FRotator::ZeroRotator,6);
        }
    }
}
}
