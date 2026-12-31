#include "SceneRivals.h"

namespace DiceTable::SceneRivals3
{
using P=FVector;
using P2=FVector2D;
using SceneRivals::Hoop;
static const FRotator Front(90,0,0);

static void VoidRoom(FSet& S)
{
    S.Ambient=FLinearColor(.52f,.63f,.93f); S.Sky=.28f;
    S.Haze=FLinearColor(.052f,.073f,.142f); S.HazeDensity=.017f;
    S.On(TEXT("SetStars")).Box(P(437,0,80),P(8,970,580));
    S.Box(P(85,0,-177),P(800,940,9));
    for(double D:{-1.,1.}){
        S.Box(P(140,D*330,86),P(770,6,560));
        S.On(TEXT("SetBasalt")).Box(P(0,D*42,-42),P(67,6,77));
        S.On(TEXT("SetStars"));
    }
}

// A plate camera facing the empty chair. One plate is still wet.
void Darkroom(FSet& S)
{
    VoidRoom(S);
    S.Eye=P(-80,8,13); S.Look=P(178,-7,32);
    S.Table(TEXT("SetBasalt"),68,131,5);
    S.Tray(TEXT("SetSlate"),TEXT("SetSteel"),TEXT("SetMirror"));
    S.On(TEXT("SetCarbon")).Box(P(302,0,61),P(12,470,350));
    S.On(TEXT("SetEbony")).Box(P(160,0,-84),P(520,490,10));
    S.Box(P(203,-7,0),P(121,121,9));
    for(double Y:{-55.,41.}) S.Box(P(203,Y,-41),P(96,9,76));
    for(double X:{164.,237.}){
        S.On(TEXT("SetRedLacquer")).Box(P(X,-7,43),P(9,99,81));
        S.On(TEXT("SetLead"));
        for(double Y:{-52.,38.}) S.Box(P(X,Y,44),P(11,6,82));
    }
    S.On(TEXT("SetBlackCloth"));
    for(int32 I=0;I<13;++I)
        S.Box(P(170+I*5,-7,43),P(6,74+I*1.5,64+I*1.12),FRotator::ZeroRotator,2.91);
    const P Axis(161,-7,44);
    const P2 Lens[]={{0,24},{22,24},{22,34},{25,34},{25,31},{24,30},{24,22},{26,21},{26,17},{21,16},{21,5},{31,4},{31,0},{0,0}};
    TArray<P2> Barrel;
    for(int32 I=UE_ARRAY_COUNT(Lens)-1;I>=0;--I) Barrel.Add(Lens[I]);
    S.On(TEXT("SetIronWork")).Lathe(Axis,Barrel,64,Front);
    S.On(TEXT("SetDarkGlass")).Ball(Axis-P(25,0,0),P(6,21.7,21.7),FRotator::ZeroRotator,40);
    S.On(TEXT("SetSteel"));
    for(double X:{4.,19.,33.}){
        const double Rad=X<10?30.:X<24?26.:25.;
        Hoop(S,Axis-P(X,0,0),Rad,Rad,.88,Front,64);
    }
    S.On(TEXT("SetBronze"));
    for(int32 I=0;I<12;++I){
        const double A=I*PI/6;
        S.Disk(Axis+P(-4,28*FMath::Cos(A),28*FMath::Sin(A)),1.14,.71,8,Front);
    }
    S.On(TEXT("SetMirror"));
    Hoop(S,Axis-P(30.2,0,0),10.6,10.6,.24,Front,56);
    S.Ball(Axis+P(-30,-8,8),P(.64,2.7,1.06),FRotator(0,0,23));
    S.On(TEXT("SetColdGlow"));
    TArray<P> Glint;
    for(int32 I=0;I<=18;++I){
        const double A=I*.042+.39;
        Glint.Add(Axis+P(-29.16,-15.7*FMath::Cos(A),15.7*FMath::Sin(A)));
    }
    S.Taper(Glint,.44,.04,8);
    S.On(TEXT("SetRope")).Tube(TArray<P>{P(132,-142,97),P(134,0,85),P(132,142,97)},.58);
    for(double Y:{-83.,-63.,52.,78.}){
        const P Pin(133,Y,85+.086*FMath::Abs(Y));
        const bool Wet=Y==52;
        if(Wet) S.Swing(Pin,P(0,1,0),3.5f,7.2f);
        S.On(TEXT("SetRust")).Box(Pin,P(4,3.5,11),FRotator(0,0,Y*.08));
        S.On(TEXT("SetCarbon")).Box(Pin-P(0,0,30),P(.51,17,55));
        for(int32 I=0;I<3;++I){
            const P Frame=Pin-P(.3,0,13+I*17);
            S.On(I==1?TEXT("SetStars"):TEXT("SetMirror")).Box(Frame,P(.18,12,14));
            for(int32 J=-2;J<=2;++J) for(double D:{-1.,1.})
                S.On(TEXT("SetLead")).Box(Frame+P(0,D*7.1,J*3),P(.24,.86,1.41),FRotator::ZeroRotator,0);
        }
        if(Wet) S.Still();
    }
    S.Beam(P(22,25,69),P(-1,-1,0),FLinearColor(.71f,.82f,1.f),2.14f,156,20);
    S.Lamp(P(102,-68,34),FLinearColor(1.f,.17f,.061f),9,174,6,true);
    S.Lamp(P(98,53,61),FLinearColor(.37f,.74f,1.f),13,217,9);
}

// A ringed planet beyond the observation window.
void StarWell(FSet& S)
{
    VoidRoom(S);
    S.Eye=P(-75,-9,12); S.Look=P(194,6,33);
    S.Table(TEXT("SetEbony"),67,129,6);
    S.Tray(TEXT("SetBasalt"),TEXT("SetLead"),TEXT("SetSteel"));
    const P Port(204,4,43);
    const P2 Lip[]={{75,38},{75,5},{78,0},{94,0},{97,7},{97,17},{89,18},{85,33},{80,38},{75,38}};
    S.On(TEXT("SetBasalt")).Lathe(Port,Lip,80,Front);
    S.On(TEXT("SetSteel"));
    for(double R:{76.,84.,94.}) Hoop(S,Port-P(R==76?38:17,0,0),R,R,1.72,Front,80);
    for(int32 I=0;I<32;++I){
        const double A=I*PI/16;
        const P Ray(0,FMath::Cos(A),FMath::Sin(A));
        S.On(TEXT("SetLead")).Disk(Port+Ray*91-P(16,0,0),3,3.8,8,Front);
        if(I%4==0) S.On(TEXT("SetBasalt")).Tube(TArray<P>{Port+Ray*96,Port+Ray*243},10,8);
    }
    const P Globe(298,-2,52);
    S.On(TEXT("SetDarkGlass")).Ball(Globe,P(51),FRotator::ZeroRotator,64);
    S.On(TEXT("SetColdGlow"));
    Hoop(S,Globe+P(2,0,0),51.3,51.3,.68,Front,88);
    S.Swing(Globe,P(1,0,0),2.2f,13.f);
    for(int32 I=0;I<9;++I){
        const double R=69+3*I+(I>5?6:0);
        S.On(I==6?TEXT("SetColdGlow"):I%2?TEXT("SetMirror"):TEXT("SetLead"));
        Hoop(S,Globe,R,R,I==6?.56:1.19,FRotator(13,-19,22),100);
    }
    S.Still();
    S.On(TEXT("SetMirror"));
    for(int32 I=0;I<31;++I){
        const double A=I*2.38,Rad=1.22+I%4*.67;
        S.Ball(P(207+I*2,3+64*FMath::Cos(A),43+62*FMath::Sin(A)),P(Rad,Rad,Rad*1.15),FRotator::ZeroRotator,12);
    }
    S.Beam(P(37,-23,68),P(-1,1,0),FLinearColor(.6f,.89f,1.f),2.25f,173,19,true,.42f);
    S.Lamp(P(157,49,-12),FLinearColor(.31f,.83f,1.f),21,323,14,true);
    S.Lamp(P(244,-82,75),FLinearColor(.55f,.6f,1.f),20,286,11);
}

// The meridian is fixed. Only its broken drive chain moves.
void Orrery(FSet& S)
{
    VoidRoom(S);
    S.Eye=P(-96,17,12); S.Look=P(191,-2,40);
    S.Table(TEXT("SetSlate"),71,124,6);
    S.Tray(TEXT("SetSteel"),TEXT("SetDarkGlass"),TEXT("SetGilt"));
    const P Hub(203,-4,43);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetBasalt")).Box(P(227,D*99,32),P(32,45,227),FRotator(0,0,D*9),2);
        S.On(TEXT("SetWhite")).Box(P(208,D*99,32),P(5,4,229),FRotator(0,0,D*9));
        S.On(TEXT("SetLead")).Gear(P(221,D*72,14),28,23,4,9,Front);
        S.On(TEXT("SetDarkGlass")).Disk(P(212,D*72,14),23,1,40,Front);
        S.On(TEXT("SetSteel")).Disk(P(211,D*72,14),9,5,24,Front);
    }
    const P2 Foot[]={{0,-81},{39,-81},{40,-74},{31,-68},{29,-64},{15,-52},{12,-32},{18,-28},{18,-24},{0,-24}};
    S.On(TEXT("SetBasalt")).Lathe(P(203,-4,0),Foot);
    S.On(TEXT("SetSteel"));
    Hoop(S,Hub,68,68,4,Front,88);
    Hoop(S,Hub,61,61,1.4,Front,80);
    Hoop(S,Hub,58,58,2.3,FRotator(21,33,72),80);
    S.On(TEXT("SetGilt"));
    Hoop(S,Hub,54,54,2.7,FRotator(34,-29,-11),80);
    Hoop(S,Hub,49,49,1.31,FRotator(-11,53,41),80);
    for(int32 I=0;I<60;++I){
        const double A=I*PI/30;
        const P Ray(0,FMath::Cos(A),FMath::Sin(A));
        S.On(I%5?TEXT("SetLead"):TEXT("SetWhite"));
        S.Tube(TArray<P>{Hub+Ray*66,Hub+Ray*(I%5?62:56)},I%5?.78:1.21,6);
    }
    S.On(TEXT("SetMirror")).Tube(TArray<P>{Hub-P(0,28,61),Hub+P(0,28,61)},1.6);
    S.On(TEXT("SetMarble")).Ball(Hub,P(18),FRotator::ZeroRotator,40);
    S.On(TEXT("SetMirror")).Ball(Hub+P(0,13,29),P(5));
    const P Pin(211,75,16);
    S.Swing(Pin,P(1,0,0),3.4f,7.5f);
    S.On(TEXT("SetSteel"));
    for(int32 I=0;I<10;++I) Hoop(S,Pin-P(0,0,I*8),5.45,3.7,.95,FRotator(90,I%2?78:0,0),16);
    S.Still();
    S.Beam(P(31,31,68),P(0,-1,0),FLinearColor(.81f,.84f,1.f),2.31f,175,19);
    S.Lamp(P(146,-49,-6),FLinearColor(.42f,.64f,1.f),17,221,8,true);
    S.Lamp(P(180,65,83),FLinearColor(1.f,.77f,.52f),15,250,6);
}

void Hall(FSet& S)
{
    VoidRoom(S);
    S.Eye=P(-94,0,14); S.Look=P(228,0,39);
    S.Table(TEXT("SetEbony"),80,158,6);
    S.Tray(TEXT("SetLead"),TEXT("SetSteel"),TEXT("SetBasalt"));
    S.On(TEXT("SetBasalt")).Box(P(129,0,-85),P(460,446,12));
    // The four outer chairs recede in pairs. The near pair shares a crest.
    for(double D:{-1.,1.}){
        SceneRivals::Seat(S,P(209,D*89,0),D,TEXT("SetBlackCloth"));
        SceneRivals::Seat(S,P(303,D*155,0),D,TEXT("SetBlackCloth"));
        S.On(TEXT("SetMirror")).Box(P(363,D*72,42),P(14,133,304),FRotator(0,D*12,0));
        S.On(TEXT("SetColdGlow")).Box(P(347,D*6,56),P(3,1.4,218));
        for(int32 I=0;I<7;++I){
            const double Y=D*(189-I*20),Z=117+I*9;
            S.On(TEXT("SetWhite")).Box(P(214,Y,Z),P(166,19.7,7));
            S.On(TEXT("SetBasalt")).Box(P(214,Y,Z+6),P(164,18,7));
        }
        S.Lamp(P(175,D*94,46),FLinearColor(.44f,.63f,1.f),10,210,11);
    }
    const P Axis(218,0,84);
    S.On(TEXT("SetSteel"));
    Hoop(S,Axis,54,118,2.4,FRotator(4,0,0),88);
    S.Spin(Axis,P::UpVector,160);
    Hoop(S,Axis,51,51,1.3,FRotator::ZeroRotator,72);
    for(int32 I=0;I<18;++I){
        const double A=I*PI/9,Drop=12+8*FMath::Sin(A*3);
        const P At=Axis+P(51*FMath::Cos(A),51*FMath::Sin(A),0);
        S.On(TEXT("SetMirror")).Tube(TArray<P>{At,At-P(0,0,Drop)},.53,6);
        S.On(I%3?TEXT("SetMirror"):TEXT("SetColdGlow")).Taper(TArray<P>{At-P(0,0,Drop),At-P(0,0,Drop+4),At-P(0,0,Drop+12)},2.21,.1,6);
    }
    S.Still();
    S.Beam(P(8,-30,78),P(0,1,0),FLinearColor(.76f,.83f,1.f),2.22f,181,19);
    S.Lamp(P(98,-49,11),FLinearColor(.83f,.46f,.51f),8,192,7,true);
    S.Lamp(P(95,50,14),FLinearColor(.36f,.54f,1.f),9,209,7,true);
    S.Lamp(P(211,0,96),FLinearColor(.6f,.83f,1.f),17,239,10);
}
}
