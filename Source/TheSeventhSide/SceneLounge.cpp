#include "Scenery.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

static void LoungeChair(FSet& S)
{
    S.Pose=FTransform(FRotator(0,-24,0),P(14,-82,0));
    const P2 Leg[]={{0,0},{3,0},{3.4,1.6},{2.6,4},{2.1,14},{3.9,19},{3.4,22},{3.4,28},{0,28}};
    for(double End:{-1.,1.}) for(double Side:{-1.,1.}){
        S.On(TEXT("SetOldOak")).Lathe(P(End*20,Side*25,-67),Leg,20);
        S.On(TEXT("SetBronze")).Disk(P(End*20,Side*25,-66),3.54,2.1,18);
    }
    S.On(TEXT("SetOldOak")).Box(P(0,0,-37),P(53,61,10),FRotator::ZeroRotator,2);
    S.On(TEXT("SetUpholstery")).Box(P(-3,0,-29),P(50,49,8),FRotator::ZeroRotator,3.6);
    S.Box(P(-25,0,-24.5),P(6,46,9),FRotator::ZeroRotator,2.8);
    // The seam holds its height around the hollow in the seat.
    auto Sag=[](double U,double V){
        return -4.9*FMath::Exp(-19*FMath::Square(U-.07)-17*FMath::Square(V+.03))
            +.31*FMath::Sin(41*V+3*U)*FMath::Square(2*U);
    };
    S.On(TEXT("SetUpholstery")).Sheet(P(-3,0,-19.8),46,45,Sag,FRotator::ZeroRotator,36);
    S.Tube(TArray<P>{{-26,-21,-20},{-24,-22.5,-20},{19,-22.5,-20},{20,22.5,-20},
        {-24,22.5,-20},{-26,21,-20}},1.42,12,true);

    const FRotator Rake(81,0,0);
    S.On(TEXT("SetOldOak")).Box(P(27,0,3),P(77,63,9),Rake,3.9);
    S.On(TEXT("SetUpholstery")).Box(P(21,0,6),P(69,59,11),Rake,4.6);
    const P Back(14,0,7);
    auto Pleat=[](double U,double V){
        return 1.55-.84*FMath::Cos(6*UE_DOUBLE_PI*U)*FMath::Cos(6*UE_DOUBLE_PI*V)
            -.4*FMath::Cos(12*UE_DOUBLE_PI*V);
    };
    S.Sheet(Back,58,52,Pleat,Rake,40);
    for(int32 Row=-1;Row<=1;++Row) for(int32 Col=-1;Col<=1;++Col){
        const P Stud=Back+Rake.RotateVector(P(Row*58./3,Col*52./3,.55));
        S.On(TEXT("Leather")).Ball(Stud,P(1.34,1.34,.67),Rake,14);
    }
    S.On(TEXT("SetUpholstery")).Tube(TArray<P>{{17,-28,-24},{18,-28,24},{20,-27,35},
        {20,-20,38},{20,20,38},{20,27,35},{18,28,24},{17,28,-24}},4.3,18);
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetUpholstery")).Box(P(0,Side*28,-21),P(49,12,31),FRotator::ZeroRotator,4);
        S.On(TEXT("SetOldOak")).Tube(TArray<P>{P(-23,Side*28,-36),P(-24,Side*28,-16),
            P(-25,Side*28,-9),P(-22,Side*28,-4),P(16,Side*28,-4),P(22,Side*28,1)},3.66,16);
        S.On(TEXT("Leather")).Ball(P(-4,Side*28,-2.1),P(22,5.6,4.1),FRotator::ZeroRotator,30);
        S.On(TEXT("SetBronze")).Disk(P(-27,Side*28,-11),2.45,1.6,22,FRotator(90,0,0));
    }
    // Wool folded over one arm, with uneven tassels on the outside.
    auto Drape=[](double U,double V){
        return .57*FMath::Sin(24*U+3*V)+.27*FMath::Cos(45*U)-FMath::Square(V)*(35.+184*V*V-34*V);
    };
    S.On(TEXT("SetPlaid")).Sheet(P(-6,-28,3.1),30,27,Drape,FRotator::ZeroRotator,36);
    for(int32 I=0;I<24;++I){
        const double U=I/23.-.5;
        const P Hem(-6+30*U,-41.5,3.1+Drape(U,-.5));
        S.On(TEXT("SetOchre")).Taper(TArray<P>{Hem,Hem+P(.27,-.18,-2),Hem+P(.6*FMath::Sin(I*1.7),-.2,-5-I%3)},.32,.13,6);
    }
    S.Pose=FTransform::Identity;
}

static void LoungeDesk(FSet& S)
{
    S.Table(TEXT("SetOldOak"),53,72,4.5);
    S.Tray(TEXT("SetGreyWood"),TEXT("SetBronze"),TEXT("SetIronWork"));
    const P2 Leg[]={{0,0},{3,0},{3.4,2},{2.5,6},{2.2,31},{3,39},{4.5,42},{4.5,46},{3,48},{3,62},{0,62}};
    for(double End:{-1.,1.}) for(double Side:{-1.,1.})
        S.On(TEXT("SetOldOak")).Lathe(P(End*21,Side*31,-67),Leg,24);
    S.On(TEXT("SetOldOak")).Box(P(0,0,-11),P(44,64,12));
    S.On(TEXT("SetEbony")).Box(P(-22,0,-11),P(2,46,9));
    for(double Y:{-14.,14.}) S.On(TEXT("SetBronze")).Ball(P(-24,Y,-11),P(1.6,1.85,1.85));

    // Cross-cut teeth and a whetstone in its shallow wooden bed.
    S.Pose=FTransform(FRotator(0,-9,0),P(-11,-24,.15));
    const FRotator Along(-90,0,0);
    const P2 Grip[]={{0,0},{.9,.12},{1.2,.84},{1.15,3},{.84,6.7},{.78,7.4},{0,7.4}};
    S.On(TEXT("SetRedLacquer")).Lathe(P::ZeroVector,Grip,26,Along);
    S.On(TEXT("SetBronze")).Disk(P(6.6,0,0),.92,1.43,24,Along);
    S.On(TEXT("SetIronWork")).Box(P(14.42,0,-.4),P(13.4,1.64,.6),FRotator(-3.7,0,0));
    for(int32 I=0;I<38;++I){
        S.On(TEXT("SetSteel")).Box(P(8.4+I*.32,0,.305-I*.0207),P(.075,1.59,.048),FRotator(-3.7,29,0),.01);
    }
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetEbony")).Box(P(-6,25.6,-.57),P(12.2,5.6,.86),FRotator(0,6,0));
    S.On(TEXT("SetSlate")).Box(P(-6,25.6,.47),P(11.4,4.8,1.34),FRotator(0,6,0),.33);
    for(int32 I=0;I<89;++I){
        const double Grain=S.R.FRandRange(.03f,.154f);
        const double A=I*2.4;
        S.On(TEXT("SetBone")).Ball(P(6+.061*I*FMath::Cos(A),-23.3+.025*I*FMath::Sin(A),-.98),
            P(Grain,Grain*.76,Grain*.58),FRotator::ZeroRotator,7);
    }
}

static void LoungeWindow(FSet& S)
{
    // From the chair, the last light falls across a rain-streaked sash.
    S.On(TEXT("SetRainPane")).Box(P(-126,145,40),P(132,3,148));
    for(int32 I=-2;I<=2;++I) S.On(TEXT("SetGreyWood")).Box(P(-126+I*33,141,40),P(I%2?2.2:5.,7,153));
    for(double Z:{-34.,24.,79.,114.}) S.On(TEXT("SetGreyWood")).Box(P(-126,140,Z),P(136,7,4.5));
    S.On(TEXT("SetOldOak")).Box(P(-126,136,-36),P(149,22,6));
    for(double X:{-192.,-62.}){
        S.On(TEXT("SetIndigo")).Sheet(P(X,128,40),163,31,
            [](double U,double V){return 3.3*FMath::Sin(V*26+U*.91)+1.8*U;},FRotator(90,90,0),36);
    }
    S.On(TEXT("SetBronze")).Tube(TArray<P>{{-214,128,121},{-42,128,121}},1.6);
    S.Swing(P(-81,129,118),P(0,1,0),1.8f,8.1f);
    S.On(TEXT("SetRope")).Tube(TArray<P>{{-81,129,118},{-81,129,25}},.33,6);
    S.On(TEXT("SetBronze")).Ball(P(-81,129,24),P(1.2,1.2,2.7));
    S.Still();

    // Raise the firebox above the desk in the seated view.
    S.On(TEXT("SetBrick")).Box(P(-17,111,-50),P(71,60,34));
    S.Pose=FTransform(P(0,0,34));
    S.On(TEXT("SetSlate")).Box(P(-17,111,-64),P(76,63,6));
    for(int32 I=0;I<3;++I) S.On(TEXT("SetIronWork")).Disk(P(-17,113,-61+I*29),28,4,36);
    S.On(TEXT("SetGreenGlass")).Disk(P(-17,113,-58),26,56,36);
    S.On(TEXT("SetIronWork")).Disk(P(-17,113,-1),8,123,30);
    for(double Z:{8.,60.,110.}) S.Disk(P(-17,113,Z),9,3,28);
    S.On(TEXT("SetIronWork")).Box(P(-17,88,-30),P(37,13,39));
    S.On(TEXT("SetEmber")).Box(P(-17,81,-30),P(29,2,26));
    for(int32 I=-2;I<=2;++I) S.On(TEXT("SetIronWork")).Box(P(-17+I*5.6,79,-30),P(1.46,3.7,28));
    S.On(TEXT("SetBronze")).Ball(P(0,79,-30),P(2.1,3.2,2.1));
    const P2 Kettle[]={{0,0},{8,0},{10,3},{11,9},{9,14},{6,16},{0,16}};
    S.On(TEXT("SetIronWork")).Lathe(P(-17,97,1),Kettle,28);
    S.Tube(TArray<P>{{-26,97,12},{-27,97,23},{-22,97,28},{-12,97,28},{-7,97,23},{-8,97,12}},1.2);
    S.Taper(TArray<P>{{-25,97,7},{-31,97,9},{-34,97,16},{-38,97,18}},3.8,1.66,14);
    S.On(TEXT("SetBronze")).Disk(P(-17,97,17),5.9,1.44,24);
    S.Pose=FTransform::Identity;
}

void BuildLounge(FSet& S,int32)
{
    S.Cloth=TEXT("ClothLounge");
    S.Haze=FLinearColor(.108f,.114f,.123f); S.HazeDensity=.024f;
    S.Ambient=FLinearColor(.72f,.77f,.86f); S.Sky=.34f;
    S.Eye=P(-212,-40,70); S.Look=P(6,-40,-2);
    const P Home(-17.4,0,57.68);
    S.Stops.Add(FSet::FStop{S.Eye,S.Look});
    S.Stops.Add(FSet::FStop{Home,Home+FRotator(-74,0,0).Vector()*60});
    S.Stops.Add(FSet::FStop{P(6,-75,31),P(-98,141,18)});
    S.Goods.Add(P(10,-82,4));
    S.Goods.Add(P(0,0,14));

    S.On(TEXT("SetGreyWood")).Box(P(-60,0,-72),P(470,373,10));
    S.On(TEXT("SetPlaster")).Box(P(147,0,44),P(8,386,234));
    S.Box(P(-278,0,44),P(8,386,234));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetPlaster")).Box(P(-65,Side*153,44),P(430,9,234));
        S.On(TEXT("SetOldOak")).Box(P(-65,Side*147,-48),P(430,4,38));
    }
    S.On(TEXT("SetEbony")).Box(P(-65,0,159),P(440,330,8));
    S.On(TEXT("SetOldOak")).Box(P(139,0,-44),P(9,308,46));
    for(int32 I=-4;I<=4;++I) S.Box(P(134,I*36,-43),P(5,3,46));
    S.On(TEXT("SetCrimson")).Box(P(-26,-46,-66.6),P(189,183,.71));
    for(double Side:{-1.,1.}) S.On(TEXT("SetOchre")).Box(P(-26,-46+Side*86,-66.21),P(179,1.2,.1));
    LoungeChair(S);
    LoungeDesk(S);
    LoungeWindow(S);

    // A tapered pine wedge jams the sliding bolt against its keep.
    S.On(TEXT("SetOldOak")).Box(P(130,37,39),P(9,83,212));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetEbony")).Box(P(126,37+Side*42,39),P(8,6,212));
        S.On(TEXT("SetGreyWood")).Box(P(125,37,42+Side*51),P(4,63,80));
    }
    S.On(TEXT("SetIronWork")).Box(P(121,2,33),P(4,37,5));
    for(double Y:{-6.,9.}) S.On(TEXT("SetBronze")).Box(P(120,Y,33),P(7,5,11));
    S.On(TEXT("SetIronWork")).Tube(TArray<P>{{120,16,33},{113,16,33},{113,16,39}},1.55);
    S.On(TEXT("SetPine")).Taper(TArray<P>{{118,4,23},{118,3,34},{118,2,43}},.5,3.5,4);

    // Pleated reading shade above the gap between chair and desk.
    S.On(TEXT("SetBronze")).Disk(P(62,-52,-67),14,4);
    S.Disk(P(62,-52,-63),1.46,97,22);
    const P2 Shade[]={{7.5,22},{16,0},{17,0},{8.5,22},{7.5,22}};
    S.On(TEXT("SetLinen")).Lathe(P(62,-52,30),Shade,32);
    S.On(TEXT("SetWarmGlow")).Ball(P(62,-52,36),P(5.8,5.8,8.3));
    for(double Side:{-1.,1.}) S.On(TEXT("SetBronze")).Tube(TArray<P>{
        P(62,-52,29),P(62,-52+Side*9,31),P(62,-52+Side*8,51)},.5);
    for(int32 I=0;I<16;++I){
        const double A=I*PI/8;
        const P Ray(FMath::Cos(A),FMath::Sin(A),0);
        S.On(TEXT("SetOchre")).Tube(TArray<P>{P(62,-52,30)+Ray*17,P(62,-52,52)+Ray*8.5},.23,6);
    }
    S.Beam(P(18,-24,68),P(0,1,0),FLinearColor(1.f,.81f,.61f),2.04f,156,20,true,.36f);
    S.Lamp(P(60,-53,28),FLinearColor(1.f,.58f,.26f),9,220,10);
    S.Lamp(P(-44,-86,54),FLinearColor(1.f,.72f,.45f),10,205,22);
    S.Beam(P(-122,120,84),P(-34,-62,-25),FLinearColor(.44f,.66f,.91f),35,440,26,true,.7f);
    S.Lamp(P(-19,73,8),FLinearColor(1.f,.32f,.073f),4,140,9,false,.09f);
}
}
