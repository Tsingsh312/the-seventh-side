#include "RivalSeat.h"
#include "RivalHands.h"

namespace DiceTable
{
static_assert(SeatTokens==HandTokens);

namespace
{
    // Far enough back and up that the whole piece is past the top of the picture.
    const FVector FarBody(29,0,17), FarHand(30,0,20), FarThing(30,0,16), FarSlide(42,0,0);

    float Ease(float From,float To,float T)
    {
        const float U=FMath::Clamp((T-From)/(To-From),0.f,1.f);
        return U*U*U*(U*(U*6-15)+10);
    }
    float Along(const FVector2f& Span,float T) {return FMath::Clamp((T-Span.X)/(Span.Y-Span.X),0.f,1.f);}
    // What is still to come of a movement: quick while it is past the edge of
    // the picture, slower and slower as it arrives.
    float Left(float U,float Slow) {return FMath::Pow(1.f-FMath::Clamp(U,0.f,1.f),Slow);}
    // Forward first, then down: the last of the way is a setting down.
    FVector Come(const FVector& Far,float U)
    {
        const float Flat=Left(U/.82f,2.2f), Down=Left(U,2.2f);
        return {Far.X*Flat,Far.Y*Flat,Far.Z*Down};
    }
    // Along the wood: in over the far edge early, then a long time coming to rest.
    FVector Slide(float U) {return FarSlide*double(Left(U,4.f));}
    constexpr float FirstDown=.55f;  // seconds after setting out
}

FSeatPlan SeatPlan(int32 Rival,int32 Rank,const FHandKit& Kit)
{
    FSeatPlan P;
    P.Sit=Rank==2?2.f:Rank==1?1.5f:1.3f;
    // The same motions for all of them; who leads and how long each waits differ.
    const float Gap=.12f+.04f*(Rival%4), Land=.54f+.04f*(Rival%3);
    const int32 First=Rival%3==1?0:1;
    P.Body[0]=P.Body[1]={0,Land};
    // Every hand is down early enough for its last little lift to be over.
    // One hand is on its way at once, so that someone is there straight away.
    P.Hand[First]={0,FirstDown/P.Sit};
    P.Hand[1-First]={Gap,.62f+Gap};
    P.Things=P.Hand[1-First];
    if(Kit.Flat()){
        // Nobody sits down: the gloves slide in and the cup comes to rest after.
        P.bSlide=true;
        P.Hand[0]={0,.76f}; P.Hand[1]={.1f,.86f};
        P.Things={.34f,1};
    }else if(Kit.Form==EHandForm::Paw){
        // A paw over the edge first, then the weight behind it.
        P.Hand[0]=P.Hand[1]={0,FirstDown/P.Sit};
        P.Body[0]=P.Body[1]={.06f,.8f};
        P.Things={.54f,.94f};
    }else if(Kit.Form==EHandForm::TwoPeople){
        P.Body[0]={0,.46f}; P.Hand[0]={0,FirstDown/P.Sit};
        P.Body[1]={.28f,.72f}; P.Hand[1]={.46f,.86f};
        P.Things=P.Hand[1];
    }else if(Rival==0){
        // The watchman puts the lamp down before sitting to it.
        P.LampHand=0;
        P.Things={0,.4f};
        P.Hand[0]={0,.8f}; P.Body[0]=P.Body[1]={.12f,.64f};
        P.Hand[1]={.5f,.86f};
    }
    return P;
}

FSeatFrame SeatAt(const FSeatPlan& Plan,float T,const FHandKit& Kit)
{
    FSeatFrame Out;
    if(T<0) return Out;
    const float At=FMath::Max(0.f,T-FSeatPlan::Settle)/Plan.Sit;
    for(int32 S=0;S<2;++S){
        Out.Body[S]=Come(FarBody,Along(Plan.Body[S],At));
        // The chair takes the weight: a little low, a little back up.
        const float Sat=(At-Plan.Body[S].Y)*Plan.Sit/.36f;
        if(Sat>0 && Sat<1) Out.Body[S].Z-=.9f*FMath::Sin(2*UE_PI*Sat)*(1-Sat);

        const float U=Along(Plan.Hand[S],At);
        if(Plan.bSlide){
            Out.Hand[S]=Slide(U);
            continue;
        }
        if(S==Plan.LampHand){
            // Out with the lamp, set it down, and back over to its own place.
            // While it carries, the fingers turn from across the table to
            // point at the player, with the handle under them.
            const FVector Rest=WristAt(Kit.Rest[S],S).GetLocation()+FVector(0,0,1.2);
            const FVector Reach=Kit.PropAt+FVector(13,0,8)-Rest;
            const float Back=Along({Plan.Things.Y,Plan.Hand[S].Y},At), Still=1.f-Ease(0,1,Back);
            Out.Hand[S]=Reach*double(Still)+Come(FarThing,Along(Plan.Things,At));
            Out.Hand[S].Z+=3.5*FMath::Sin(UE_PI*Back);
            Out.Yaw[S]=(85.f-Kit.Rest[S].Turn)*(S?-1.f:1.f)*Still;
            // Closed round the handle until the lamp stands.
            for(float& V:Out.Curl[S]) V=.45f*(1.f-Ease(0,.35f,Back));
        }else{
            Out.Hand[S]=Come(FarHand,U);
            Out.Pitch[S]=18.f*(1.f-Ease(0,.8f,U));
            // Never all five together.
            for(int32 I=0;I<5;++I) Out.Curl[S][I]=-.4f*(1.f-Ease(.08f*I,.6f+.08f*I,U));
        }
        // One small lift and settle as the palm meets the wood.
        const float Met=(At-Plan.Hand[S].Y)*Plan.Sit/.16f;
        if(Met>0 && Met<1) Out.Hand[S].Z+=.35*FMath::Sin(UE_PI*Met);
    }
    auto Set=[&](float U){return Plan.bSlide?Slide(U):Come(FarThing,U);};
    Out.Things=Set(Along(Plan.Things,At));
    for(int32 I=0;I<SeatTokens;++I){
        // What lies on the table after the lamp is set out once the sitting is.
        const FVector2f Span=Plan.LampHand!=INDEX_NONE?Plan.Hand[1]:Plan.Things;
        const float Late=.03f*I;
        Out.Token[I]=Set(Along({FMath::Min(Span.X+Late,.6f),FMath::Min(Span.Y+Late,1.f)},At));
    }
    return Out;
}

float SeatFigures(const FSeatPlan& Plan,float T,const FHandKit& Kit)
{
    if(T<0) return 1;
    float Down=1;
    for(int32 S=0;S<2;++S) if(Kit.Has(S))
        Down=FMath::Min(Down,S==Plan.LampHand?Plan.Things.Y:Plan.Hand[S].Y);
    return FMath::SmoothStep(FSeatPlan::Settle+Down*Plan.Sit,Plan.Length(),T);
}

FHandPose SeatPose(const FHandPose& Pose,const FSeatFrame& Frame,int32 Side)
{
    FHandPose Out=Pose;
    Out.Wrist.AddToTranslation(Frame.Hand[Side]);
    if(Frame.Pitch[Side]!=0 || Frame.Yaw[Side]!=0)
        Out.Wrist.SetRotation(FQuat(FRotator(Frame.Pitch[Side],Frame.Yaw[Side],0))*Out.Wrist.GetRotation());
    for(int32 I=0;I<5;++I) Out.Curl[I]=FMath::Clamp(Out.Curl[I]+Frame.Curl[Side][I],-1.f,1.f);
    return Out;
}
}
