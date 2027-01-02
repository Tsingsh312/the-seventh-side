#include "ThrowPose.h"
#include "DiceGeometry.h"

namespace DiceTable
{
namespace
{
    // Centre to centre in the palm and layer to layer: wide enough that no two
    // cubes touch however each is tipped and nudged below.
    constexpr double Apart=2.4, Layer=2.35;
    // Each place has its own small tilt and nudge, so the handful does not look
    // glued. A fixed table: nothing is drawn from any random stream.
    struct FLie { FVector Axis; double Degrees; FVector Nudge; };
    const FLie Lies[ThrowMost]={
        {{-.49,-.01,-.10},9,{-.16,.02,.10}},{{.30,-.41,.41},14,{.09,-.06,-.03}},
        {{-.56,-.12,-.01},11,{0,.14,.01}},{{-.53,-.54,-.56},17,{.18,-.02,.13}},
        {{-.78,.25,-.31},8,{.05,-.05,-.16}},{{-.76,-.33,.44},19,{.02,.18,-.13}},
        {{.42,.87,-.16},12,{.01,.23,.04}},{{.66,.34,-.39},20,{.14,-.08,.05}},
        {{.01,.18,-.93},15,{.15,.01,.03}},{{-.51,.59,-.17},10,{.03,-.15,0}}};

    // Places for Count dice in a palm, the front and top ones first: they leave
    // first.
    void Cupped(int32 Count,FVector* Out,FQuat* Lie)
    {
        const double H=Apart/2;
        TArray<FVector,TInlineAllocator<ThrowMost>> At;
        switch(Count){
        case 1: At={{0,0,0}}; break;
        case 2: At={{0,-H,0},{0,H,0}}; break;
        case 3: At={{0,-H,0},{0,H,0},{0,0,Layer}}; break;
        case 4: At={{H,-H,0},{H,H,0},{-H,-H,0},{-H,H,0}}; break;
        case 5: At={{0,0,Layer},{H,-H,0},{H,H,0},{-H,-H,0},{-H,H,0}}; break;
        case 6: At={{0,-H,Layer},{0,H,Layer},{H,-H,0},{H,H,0},{-H,-H,0},{-H,H,0}}; break;
        default:
            // Six below in two rows of three, the rest resting in the hollows.
            for(int32 I=0;I<Count-6;++I) At.Add({I<2?H:-H,I%2?H:-H,Layer});
            for(double X:{Apart,0.,-Apart}) for(double Y:{-H,H}) At.Add({X,Y,0});
        }
        for(int32 I=0;I<ThrowMost;++I){
            Out[I]=At.IsValidIndex(I)?At[I]+Lies[I].Nudge:FVector::ZeroVector;
            Lie[I]=FQuat(Lies[I].Axis.GetSafeNormal(),FMath::DegreesToRadians(Lies[I].Degrees));
        }
    }
    // Places flat on the felt ahead of a paw: one layer, the front row first.
    // X is forward of the line its toes rest against.
    void Laid(int32 Count,FVector* Out,FQuat* Lie)
    {
        const int32 Across=FMath::Min(Count,5), Rows=Count>0?(Count+Across-1)/Across:0;
        int32 K=0;
        for(int32 Row=0;Row<Rows;++Row){
            const int32 Here=Row?Across:Count-(Rows-1)*Across;
            for(int32 I=0;I<Here && K<ThrowMost;++I,++K)
                Out[K]={1.15+(Rows-1-Row)*Apart,(I-.5*(Here-1))*Apart,0};
        }
        for(int32 I=0;I<ThrowMost;++I){
            if(I>=K) Out[I]=FVector::ZeroVector;
            // Lying flat, turned a little each its own way.
            Lie[I]=FQuat(FVector::UpVector,FMath::DegreesToRadians((I%2?-1.:1.)*(3+1.3*I)));
        }
    }
    // A die's rest height on the felt, above which a paw's dice are laid.
    constexpr double Felt=.906;
}

float ThrowOut(int32 Order,int32 Count,float Let)
{
    const float Gap=FMath::Min(ThrowTime::Stagger,ThrowTime::Window/FMath::Max(1,Count-1));
    return Let+ThrowTime::Push+Order*Gap;
}

FVector ThrowVelocity(bool Npc,float Power,float Aim)
{
    return FVector((Npc?-1:1)*(31+Power*66),Aim*49,12);
}

FVector ThrowGather(const FVector& Rest,const FVector& Seat,float At,EThrowStyle Style)
{
    // Over and in, or along the felt.
    const float Lift=FMath::SmoothStep(ThrowTime::Cover,ThrowTime::Scoop,At);
    FVector P=FMath::Lerp(Rest,Seat,double(Lift));
    if(Style==EThrowStyle::Cup) P.Z+=1.6*FMath::Sin(UE_PI*Lift);
    return P;
}

FVector TossWay(const FToss& Toss,float Age){
    // A drawn die is carried in; a flicked one lies still until the finger is
    // all but on it, unless it has to be brought back over the rail.
    const bool bOver=(Toss.From-Toss.To).Size2D()>.1;
    const float U=FMath::SmoothStep(Toss.bDraw?0.f:bOver?.02f:Toss.At-.015f,Toss.At,Age);
    return FMath::Lerp(Toss.From,Toss.To,double(U));
}

FQuat ThrowSquare(const FQuat& Palm,const FQuat& Held)
{
    const FQuat Local=Palm.Inverse()*Held;
    FQuat Best=FQuat::Identity;
    double Near=-1;
    for(const FVector& Face:Faces) for(int32 Turn=0;Turn<4;++Turn){
        const FQuat Q=FQuat(FVector::UpVector,Turn*UE_DOUBLE_HALF_PI)*FQuat::FindBetweenNormals(Face,FVector::UpVector);
        const double Match=FMath::Abs(Q|Local);
        if(Match>Near){Near=Match; Best=Q;}
    }
    return Best;
}

FThrowPose ThrowPose(bool Npc,int32 Count,float Charge,float Power,float Aim,float Let,
    EThrowStyle Style,FVector From,float Across)
{
    using namespace ThrowTime;
    const double Dir=Npc?-1:1;
    const bool Rake=Style==EThrowStyle::Rake;
    FThrowPose Out;
    if(Rake) Laid(Count,Out.Seat,Out.Lie);
    else Cupped(Count,Out.Seat,Out.Lie);

    const FVector Go=ThrowVelocity(Npc,Power,Aim), Flat(Go.X,Go.Y,0);
    const double Speed=Flat.Size();
    const FVector Along=Flat/Speed;
    // How far the dice have run along the hand when the first of them leaves. A
    // paw starts them from rest and stays with them; a palm rolls them out to
    // the roots of the fingers, as far as its speed lets them go.
    const double Reach=Rake?Speed*Push/2:FMath::Min(5.4,Speed*Push/(Npc?1.27:1.05));
    // The rival's hand is drawn back by as much, so that in the world its dice
    // still leave from where they did. The player's cannot go so far without
    // leaving the picture, so it draws back only a little, further the harder
    // the throw, and is kept low: the rails are shallow and a hard high die
    // sails over the far one. The rival never pulls that hard, and holds high
    // enough for the hand to clear the near one.
    const FVector Drawn=Along*Reach-Flat*.02;
    const double Floor=FMath::Max(Felt,From.Z);
    const FVector Hold=Rake?FVector(Dir*(-6.9+Power),Aim*2+Across,Floor)-Drawn
        :Npc?FVector(10.5+4.2*Power,Aim*2+Across,10.6+1.5*Power)-Drawn
        :FVector(-13.5-1.2*Power,Aim*2+Across,7.1+.5*Power);
    // A paw comes down where it will push from, and the dice are slid to it.
    const FVector Low=Rake?Hold+FVector(0,0,2.5):FVector(From.X-Dir*.6,From.Y,Npc?6.8:5.6);
    const float Up=FMath::SmoothStep(Scoop,Raise,Charge);
    // Drawing back takes longer than rising, having further to go.
    FVector At=FMath::Lerp(Low,Hold,double(FMath::SmoothStep(Cover,Raise,Charge)));
    At.Z=FMath::Lerp(Low.Z,Hold.Z,double(Up));
    const float Yaw=Npc?180.f:0.f;
    float Tilt=Rake?0:8*Up;
    Out.Close=FMath::SmoothStep(Cover,Scoop,Charge);
    // While it is held the palm rocks the dice a little.
    const double Shake=Rake?0:.24*FMath::Sin(Charge*19.f)*FMath::SmoothStep(Scoop,Raise+.1f,Charge);

    if(Let<0 || Charge<Let){
        At.Z+=Shake;
        Out.Palm=FTransform(FQuat(FRotator(Tilt,Yaw,0)),At);
        Out.Carry=Out.Palm;
        return Out;
    }
    const double Since=Charge-Let, Rising=FMath::Clamp(Since/Push,0.,1.);
    const double Last=ThrowOut(Count-1,Count,Let), After=FMath::Max(0.,Charge-Last);
    // The dice go from rest to the throw's own speed as the first leaves, and
    // any still in the hand carry on at it.
    const double Run=Since<Push?Reach*FMath::Pow(Rising,Speed*Push/Reach):Reach+Speed*(Since-Push);
    const double Still=Shake*(1-FMath::SmoothStep(0.,1.,Rising));
    // The player's palm tips nose down and the dice run down it, so that they
    // leave close to the felt while the wrist stays up clear of the rail.
    const float Nose=Npc || Rake?0:FMath::Lerp(8.f,-22.f,FMath::SmoothStep(0.f,.8f,float(Rising)));
    // Across the table they keep the throw's own speed.
    const FVector Slope=Along+FVector(0,0,FMath::Tan(FMath::DegreesToRadians(Nose)));
    Out.Carry=FTransform(FQuat(FRotator(Rake?0:Npc?8.f:Nose,Yaw,0)),
        Hold+(Npc || Rake?Along:Slope)*Run+FVector(0,0,Still+(Npc && !Rake?.24*Rising:0)));

    // The hand: a short push, a stop hard after the last die, and back again.
    // A paw stays against its dice until then, and stops within as little.
    // The player's is low, where a slow die would drop back through it, and so
    // gets out from under them much further and sooner.
    constexpr double Thrust=.6;
    const double Back=Npc?3.:12.;
    const double Pace=Rake?Speed:2*Thrust/Push, Stop=FMath::Min<double>(Brake,2.3/Pace);
    double Gone=Rake?FMath::Min(Run,Reach+Speed*(Last-Let-Push))
        :Since<Push?Thrust*Rising*Rising:Thrust+Pace*(FMath::Min<double>(Charge,Last)-Let-Push);
    Gone+=Pace*Stop*(1-FMath::Exp(-After/Stop));
    Gone-=Back*FMath::SmoothStep(double(Last)+(Npc?.02:0.),double(Last)+(Npc?.2:.14),double(Charge));
    // And up, over the near rail, on its way out.
    if(!Npc) At.Z+=3.5*FMath::SmoothStep(double(Last),double(Last)+.09,double(Charge));
    At+=Along*Gone;
    At.Z+=Still;
    if(Rake){
        // Lifted clear of the rim as it comes back.
        At.Z+=2.5*FMath::SmoothStep(double(Last)+.03,double(Last)+.18,double(Charge));
    }else{
        // Nose down and a little away from under them, so that they run off the
        // fingers; then up again before it reaches the felt. The player's palm
        // is held low and has little room for either.
        const double Dip=Npc?3.:0.;
        At.Z-=Dip*FMath::SmoothStep(double(Let)+.06,double(Let)+.18,double(Charge))
            -Dip*2/3*FMath::SmoothStep(Last+.08,Last+.22,double(Charge));
        Tilt=FMath::Lerp(Tilt,Npc?-24.f:-22.f,FMath::SmoothStep(0.f,.8f,float(Rising)));
        // The player's fingers bend back so that nothing catches the dice.
        if(!Npc) Out.Flat=-.65f*FMath::SmoothStep(0.f,.4f,float(Rising));
        if(Npc) Tilt+=14*FMath::SmoothStep(float(Last)+.05f,float(Last)+.2f,Charge);
        Out.Close*=1.f-FMath::SmoothStep(0.f,Npc?.4f:.2f,float(Rising));
        // Tumbling for as far as they outrun the hand.
        Out.Roll=float((Run-FMath::Min(Gone,Run))/1.8*UE_DOUBLE_HALF_PI);
        // Apart enough that they can turn any way without meeting.
        Out.Spread=.33f*FMath::SmoothStep(0.f,.25f,float(Rising));
    }
    Out.Palm=FTransform(FQuat(FRotator(Tilt,Yaw,0)),At);
    return Out;
}
}
