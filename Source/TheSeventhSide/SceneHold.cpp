#include "Scenery.h"

// First layer. The ruins have barely cooled and the old duties still run.
namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

// The bell-ringer. A belfry open to the dusk. The clapper has been wrapped in
// strips of cloth, and the frayed ends hang off it.
// Strips wound over a knob, each lapping the one below, in two crossing layers.
static void Bandage(FSet& S,P Center,double Radius,double Length,int32 Turns,FRotator Axis)
{
    for(int32 Layer=0;Layer<2;++Layer){
        TArray<P2> Wound={{0,-Length*.5}};
        for(int32 I=0;I<Turns;++I) for(int32 Edge=0;Edge<2;++Edge){
            const double H=(I+(Edge?.97:.03))/Turns*2-1;
            Wound.Add({Radius*(FMath::Sqrt(FMath::Max(.10,1-H*H*.86))+(Edge?-.012:.050)-.022*Layer),H*Length*.5});
        }
        Wound.Add({0,Length*.5});
        const FQuat Lean=Axis.Quaternion()*FRotator(Layer?-13:9,0,Layer?8:-11).Quaternion();
        S.Lathe(Center,Wound,40,Lean.Rotator());
    }
}

void BuildBell(FSet& S,int32)
{
    S.Cloth=TEXT("ClothBell");
    S.bOutdoor=true;
    S.Haze=FLinearColor(.20f,.115f,.070f); S.HazeDensity=.020f;
    S.Ambient=FLinearColor(1.f,.80f,.62f); S.Sky=.34f;
    S.Eye=P(-88,-15,15); S.Look=P(120,5,39);

    // Table and rails: a sooty slab of the parapet, bound in bell metal.
    S.Table(TEXT("SetSootStone"),62,118,6);
    S.Tray(TEXT("SetOldOak"),TEXT("SetBronze"),TEXT("SetBronze"));
    S.On(TEXT("SetSootStone"));
    for(int32 I=0;I<9;++I) S.Box(P(S.R.FRandRange(-15,16),(I%2?1:-1)*S.R.FRandRange(29,34),-.75),
        P(S.R.FRandRange(.4,1.3),S.R.FRandRange(.5,1.6),S.R.FRandRange(.3,.9)),FRotator(0,S.R.FRandRange(0,180),0),.1);

    // The muffled clapper lies along the left of the tray, head toward us.
    const P2 Clapper[]={{0,0},{.75,.1},{.95,.8},{.55,1.6},{.52,12.5},{.85,14.2},{1.95,16.0},{2.50,18.2},{2.20,20.3},{1.10,21.7},{0,22.0}};
    S.On(TEXT("SetIronWork"));
    S.Lathe(P(9.5,-26.6,1.45),Clapper,36,FRotator(90,0,0));
    S.On(TEXT("SetLinen"));
    Bandage(S,P(-8.6,-26.6,1.75),2.72,7.0,7,FRotator(90,0,0));
    S.Sheet(P(-6.6,-22.9,-.80),6.8,1.3,[](double U,double V){return .20*FMath::Sin(U*11)+.10*V;},FRotator(0,12,0),16);
    S.Sheet(P(-13.6,-27.2,-.82),5.0,1.2,[](double U,double V){return .14*FMath::Sin(U*14+1);},FRotator(0,-58,0),16);

    // What was used to climb up and strike the hours.
    S.On(TEXT("SetRope"));
    TArray<P> Coil;
    for(int32 K=0;K<150;++K){
        const double A=K*.19;
        Coil.Add(P(-9.0+(4.6-.0135*K)*FMath::Cos(A),27.4+(4.2-.0125*K)*FMath::Sin(A),-.55+.0085*K));
    }
    S.Tube(Coil,.42,8);
    S.On(TEXT("SetBronze"));
    S.Disk(P(12.4,-26.2,-1),2.8,.40);
    S.Candle(P(12.4,-26.2,-.6),1.6,3.2,true,.24f);

    // Belfry. A plank floor, four piers, and the dusk between them.
    S.On(TEXT("SetGreyWood"));
    S.Box(P(90,0,-83),P(420,420,8));
    S.On(TEXT("SetLimestone"));
    for(double X:{150.,300.}){
        S.Pose=FTransform(P(X,0,-79));
        S.Arch(P(0,0,0),150,150,30,34,13);
        for(double Y:{-1.,1.}) S.Arch(P(0,Y*180,0),150,150,30,34,13);
    }
    S.Pose=FTransform::Identity;
    S.Box(P(225,0,196),P(200,470,26));
    for(double Y:{-1.,1.}) for(int32 I=0;I<3;++I) S.Box(P(40+90*I,Y*250,-40),P(86,30,78),FRotator(0,0,0),1.5);

    // Headstock and the great bell. It never quite comes to rest.
    S.On(TEXT("SetOldOak"));
    S.Box(P(205,0,166),P(22,330,20));
    for(double Y:{-1.,1.}){
        S.Box(P(205,Y*118,40),P(20,18,240));
        S.Box(P(205,Y*92,134),P(14,72,12),FRotator(0,0,Y*42));
    }
    S.Swing(P(205,0,152),P(0,1,0),3.2f,6.4f);
    S.Parts.Last().Name=TEXT("Bell");
    S.On(TEXT("SetBronze"));
    const P2 Bell[]={{0,152},{17,151},{20,146},{27,142},{36,134},{41,118},{44,96},{48,76},{56,58},{66,46},{68,42},{65,40},{58,43},{52,50},{44,74},{38,110},{0,132}};
    TArray<P2> Up;
    for(int32 I=UE_ARRAY_COUNT(Bell)-1;I>=0;--I) Up.Add(Bell[I]);
    S.Lathe(P(205,0,0),Up,64);
    for(double Z:{60.,64.,110.,128.}){
        TArray<P> Band;
        const double W=Z<70?55.5-(Z-60)*.55:Z<120?42.6:39.2;
        for(int32 K=0;K<48;++K) Band.Add(P(205+W*FMath::Cos(K*PI/24),W*FMath::Sin(K*PI/24),Z));
        S.Tube(Band,1.1,8,true);
    }
    S.On(TEXT("SetLinen"));
    Bandage(S,P(205,0,36),13,33,8,FRotator::ZeroRotator);
    S.Swing(P(205,0,152),P(0,1,0),3.2f,6.4f);
    S.Parts.Last().Name=TEXT("Linen");
    for(int32 K=0;K<3;++K) S.Sheet(P(195+4*K,-7+6.5*K,8-5*K),30+9*K,4.6,
        [K](double U,double V){return 2.2*FMath::Sin(U*5+K*2)+.9*FMath::Sin(V*4+U*3);},FRotator(90,14*K-12,0),20);
    S.Swing(P(205,0,152),P(0,1,0),3.2f,6.4f);
    S.Parts.Last().Name=TEXT("Bell");
    S.On(TEXT("SetRope"));
    S.Tube(TArray<P>{P(205,34,150),P(204,37,80),P(200,40,10),P(196,42,-60)},1.7,8);
    S.Still();

    // Low sun from the opponent's right, then a cool return from the left.
    S.Beam(P(34,24,70),P(-1,-3,0),FLinearColor(1.f,.62f,.34f),2.1f,170,17,true,.4f);
    S.Lamp(P(80,24,30),FLinearColor(1.f,.52f,.25f),13,420,16,false,0,1.2f);
    S.Lamp(P(95,-70,44),FLinearColor(.38f,.50f,.80f),6,360,16,false,0,.8f);
}
}
