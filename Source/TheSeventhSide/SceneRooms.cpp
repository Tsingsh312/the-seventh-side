#include "Scenery.h"

// Rooms where the whole bag is poured out on a table.
namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

static void HatchWheel(FSet& S,double Radius)
{
    const double Z=Radius*.78;
    S.On(TEXT("SetBronze")).Disk(P::ZeroVector,Radius*.24,Z,24);
    S.On(TEXT("SetIronWork")).Disk(P(0,0,Z),Radius*.19,Radius*.18,6);
    TArray<P> Loop;
    for(int32 I=0;I<48;++I){
        const double A=I*PI/24;
        const P Tip(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Z);
        Loop.Add(Tip);
        if(I%8==0) S.On(TEXT("SetRust")).Tube(TArray<P>{P(0,0,Z*.85),Tip},Radius*.076);
    }
    S.On(TEXT("SetRedLacquer")).Tube(Loop,Radius*.116,12,true);
}

void BuildHatch(FSet& S,int32)
{
    S.Cloth=TEXT("ClothHatch");
    S.Eye=P(-98,-7,16); S.Look=P(165,0,36);
    S.Haze=FLinearColor(.038f,.094f,.11f); S.HazeDensity=.036f;
    S.Ambient=FLinearColor(.52f,.78f,.86f); S.Sky=.29f;
    // Leave a through-hole under the flange.
    S.Bin=P(4,-24.7,.8);
    S.On(TEXT("SetIronWork")).Box(P(0,19.3,-3.5),P(67,82.4,5));
    S.Box(P(0,-44,-3.5),P(67,33,5));
    S.Box(P(-16.15,-24.7,-3.5),P(34.7,5.6,5));
    S.Box(P(20.15,-24.7,-3.5),P(26.7,5.6,5));
    S.Tray(TEXT("SetGreyWood"),TEXT("SetCopper"),TEXT("SetLead"));

    // The return pipe doubles back under the valve beside the tray.
    S.On(TEXT("SetCopper")).Tube(TArray<P>{{23,-39,-9},{23,-39,0},{20,-37,.16},
        {16,-32,.16},{13,-31,.16},{-1,-31,.16},{-4,-27,.16},{-11,-27,.16},{-15,-28,.16},{-20,-34,.16}},1.14,18);
    for(double X:{-11.,-5.,6.,7.2,12.}){
        S.On(TEXT("SetBronze")).Disk(P(X,X<0?-27:-31,.16),1.55,.63,20,FRotator(90,0,0));
    }
    S.On(TEXT("SetIronWork")).Disk(P(-7.5,-27,.16),1.96,1.52,28);
    S.Pose=FTransform(P(-7.5,-27,1.68));
    HatchWheel(S,4.1);
    S.Pose=FTransform::Identity;
    const P2 Well[]={{2.68,0},{2.48,-.32},{2.48,-12},{2.77,-12},{2.77,-1.8},
        {4.17,-1.8},{4.17,-.48},{4.04,-.25},{3.18,-.25},{3.07,0},{2.68,0}};
    S.On(TEXT("SetLead")).Lathe(S.Bin,Well,48);
    S.On(TEXT("SetBlackCloth")).Disk(S.Bin-P(0,0,12),2.55,.08,36);
    for(int32 J=0;J<12;++J){
        const double A=J*PI/6;
        S.On(TEXT("SetIronWork")).Disk(S.Bin+P(3.63*FMath::Cos(A),3.63*FMath::Sin(A),-.25),.23,.16,6);
    }
    const P Pin=S.Bin+P(3.18,0,.17);
    for(double Side:{-1.,1.}) S.On(TEXT("SetBronze")).Box(Pin+P(0,Side*1.13,-.14),P(.71,.58,.79));
    S.On(TEXT("SetSteel")).Tube(TArray<P>{Pin-P(0,1.6,0),Pin+P(0,1.6,0)},.17);
    S.Moving(FName(TEXT("Lid")),Pin,P::RightVector);
    S.On(TEXT("SetBronze")).Box(Pin-P(.5,0,0),P(1.38,1.58,.4));
    S.On(TEXT("SetIronWork")).Disk(S.Bin,2.99,.35,44);
    S.On(TEXT("SetCopper")).Disk(S.Bin+P(0,0,.35),2.59,.11,44);
    S.On(TEXT("SetBronze")).Tube(TArray<P>{S.Bin+P(-1,-1.45,.39),S.Bin+P(-1,-1.28,.92),
        S.Bin+P(-1,1.28,.92),S.Bin+P(-1,1.45,.39)},.19);
    S.Still();

    // Bulkhead. The outside water lies behind two courses of rivets.
    S.On(TEXT("SetGreyWood")).Box(P(64,0,-81),P(380,480,12));
    S.On(TEXT("SetIronWork")).Box(P(190,0,23),P(12,460,312));
    for(int32 I=-3;I<=3;++I){
        S.On(TEXT("SetLead")).Box(P(182,I*60,30),P(4,4,210));
        for(int32 K=0;K<16;++K) S.On(TEXT("SetRust")).Ball(P(179,I*60,K*13-72),P(1.5,1.6,1.6),FRotator::ZeroRotator,10);
    }
    const FRotator Front(90,0,0);
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetCopper")).Tube(TArray<P>{{162,Side*68,-76},{162,Side*68,59},{162,Side*69,72},
            {162,Side*75,82},{162,Side*86,85},{162,Side*198,85}},4.8,20);
        for(double Z:{-20.,9.,52.}) S.On(TEXT("SetBronze")).Disk(P(162,Side*68,Z),6.4,4,24);
    }
    for(int32 Port=0;Port<2;++Port){
        const double Rad=Port?25.:51.;
        S.Pose=FTransform(Front,Port?P(180,104,45):P(180,-9,34));
        S.On(TEXT("SetIronWork")).Disk(P::ZeroVector,Rad+3,7,64);
        S.On(TEXT("SetBronze")).Disk(P(0,0,7),Rad,3,64);
        S.On(Port?TEXT("SetDarkGlass"):TEXT("SetSlate")).Disk(P(0,0,10),Rad*.83,1,64);
        for(int32 K=0;K<24;++K){
            const double T=K*PI/12;
            S.On(K%5?TEXT("SetLead"):TEXT("SetRust")).Disk(P(Rad*.92*FMath::Cos(T),Rad*.92*FMath::Sin(T),10),Rad*.037,1.6,6);
        }
        if(!Port){
            for(double CatchAngle:{-.91,.21,1.07}){
                const P Dog(44*FMath::Sin(CatchAngle),44*FMath::Cos(CatchAngle),12);
                S.On(TEXT("SetIronWork")).Box(Dog,P(6,24,4),FRotator(0,-FMath::RadiansToDegrees(CatchAngle),0));
                S.On(TEXT("SetBronze")).Disk(Dog,3.6,4,22);
                S.On(TEXT("SetRust")).Disk(Dog+P(0,0,4),2.3,1.9,6);
            }
            for(double Dir:{-1.,1.}){
                S.On(TEXT("SetIronWork")).Box(P(Dir*21,-40,12),P(10,24,5),FRotator(0,Dir*19,0));
                S.On(TEXT("SetBronze")).Disk(P(Dir*21+7,-48,16),3.3,14,18,FRotator(90,0,0));
            }
            HatchWheel(S,22);
        }else{
            const P2 Water[]={{-16.5,0},{-13.3,-10},{-6,-17.6},{1,-19.9},{6,-20},{7,-9},
                {5,-2},{8,8},{6,20},{1,19.9},{-6,17.6},{-13.3,10}};
            S.On(TEXT("SetGreenGlass")).Slab(P(-4,0,11),Water,.26);
            S.On(TEXT("SetSteel")).Taper(TArray<P>{{2,-20,11.3},{3,-9,11.3},{1,-2,11.3},{4,8,11.3},{2,20,11.3}},.36,.09);
        }
        S.Pose=FTransform::Identity;
    }
    S.Swing(P(136,-90,134),P(1,0,0),3.f,6.1f);
    S.On(TEXT("SetIronWork")).Tube(TArray<P>{{136,-90,134},{136,-90,65}},.74);
    S.On(TEXT("SetWarmGlow")).Ball(P(136,-90,54),P(7,7,12));
    for(double Z:{41.,64.}) S.On(TEXT("SetBronze")).Disk(P(136,-90,Z),9.5,3,32);
    for(int32 K=0;K<6;++K){
        const double A=K*PI/3;
        S.On(TEXT("SetIronWork")).Disk(P(136+8*FMath::Cos(A),-90+8*FMath::Sin(A),44),.64,20,8);
    }
    S.Still();
    S.Beam(P(26,-35,67),P(-1,1,0),FLinearColor(1.f,.78f,.53f),2.25f,179,20,true,.47f);
    S.Lamp(P(129,-83,54),FLinearColor(1.f,.53f,.21f),13,230,9,false,.04f);
    S.Lamp(P(153,99,46),FLinearColor(.11f,.54f,.73f),6,190,12);
    S.Lamp(P(84,4,77),FLinearColor(.38f,.67f,.80f),8,184,14,true);
}

void BuildMirror(FSet& S,int32)
{
    S.Cloth=TEXT("ClothMirror");
    S.Eye=P(-90,7,15); S.Look=P(150,0,37);
    S.Haze=FLinearColor(.115f,.147f,.19f); S.HazeDensity=.026f;
    S.Ambient=FLinearColor(.68f,.79f,.97f); S.Sky=.48f;
    S.Table(TEXT("SetSlate"),64,104,4);
    S.Tray(TEXT("SetEbony"),TEXT("SetSteel"),TEXT("SetLead"));

    // A hand glass, its loose corner and the crescent left by a polishing rag.
    S.On(TEXT("SetEbony")).Disk(P(4,-26,-1),4.73,.76,48);
    S.On(TEXT("SetSteel")).Disk(P(4,-26,-.24),4.55,.22,48);
    S.On(TEXT("SetDarkGlass")).Disk(P(4,-26,-.02),4.32,.09,48);
    TArray<P2> HandGlass;
    for(int32 I=4;I<=39;++I) HandGlass.Add(P2(4.16*FMath::Cos(I*PI/20),4.16*FMath::Sin(I*PI/20)));
    HandGlass.Add(P2(2.1,.46));
    S.On(TEXT("SetMirror")).Slab(P(4,-26,.07),HandGlass,.12,FRotator::ZeroRotator,.04);
    const P2 Chip[]={{-1.3,-.48},{.93,-.87},{.66,.12},{.05,1.32}};
    S.Slab(P(11,-23.6,-1),Chip,.23,FRotator(0,-14,0));
    const P2 Grip[]={{0,0},{.85,0},{1.12,.54},{.76,1.5},{.52,5.2},{.95,7.7},{.9,9.3},{.58,9.8},{0,9.8}};
    S.On(TEXT("SetEbony")).Lathe(P(.06,-26,-.11),Grip,22,FRotator(90,8,0));
    for(double D:{1.,1.42,8.}) S.On(TEXT("SetSteel")).Disk(P(.06-D*.99,-26-D*.139,-.11),1.02,.19,24,FRotator(90,8,0));
    for(int32 I=0;I<95;++I){
        const double A=I*.027;
        const double Rho=S.R.FRandRange(3.8f,5.4f);
        const double Dust=S.R.FRandRange(.025f,.138f);
        S.On(I%3?TEXT("SetSteel"):TEXT("SetAsh")).Ball(P(-6+Rho*FMath::Cos(A),-27+Rho*FMath::Sin(A),-.97),
            P(Dust,Dust*1.18,Dust*.55),FRotator::ZeroRotator,6);
    }
    for(int32 Fold=0;Fold<3;++Fold){
        S.On(TEXT("SetOchre")).Sheet(P(-8+Fold*.63,26.2-Fold*.46,-.73+Fold*.25),10-Fold,7.6,
            [](double U,double V){return .16*FMath::Sin(16*V+4*U)+.44*FMath::Square(U+V);},
            FRotator(0,13-Fold*9,0),18);
    }

    // Freestanding mirrors in a ring. One corner exposes the black backing.
    S.On(TEXT("SetSlate")).Disk(P(0,0,-67),260,12,64);
    const P2 Glass[]={{-72,-32},{60,-32},{69,-26},{73,-14},{73,14},{69,26},{60,32},{-72,32}};
    const P2 Broken[]={{-72,-32},{60,-32},{69,-26},{73,-14},{73,2},{53,8},{43,19},{32,21},{24,32},{-72,32}};
    for(int32 I=0;I<12;++I){
        const double Yaw=I*30.;
        const FRotator Facing(0,Yaw,0);
        S.Pose=FTransform(Facing,Facing.RotateVector(P(158,0,21)));
        const FRotator Front(90,0,0);
        S.On(TEXT("SetFogWall")).Box(P(24,0,21),P(3,99,221));
        S.On(TEXT("SetEbony")).Box(P(1,0,0),P(4,73,150));
        S.On(TEXT("SetLead")).Box(P(0,0,-73),P(23,76,6));
        for(double Side:{-1.,1.}){
            S.On(TEXT("SetLead")).Box(P(-1,Side*34,0),P(6,5,148));
            S.On(TEXT("SetSteel")).Box(P(-4,Side*32,0),P(1.3,1.2,145));
            S.On(TEXT("SetLead")).Ball(P(-1,Side*34,75),P(3.7,3.7,5),FRotator::ZeroRotator,14);
            S.On(TEXT("SetSteel")).Disk(P(-4,Side*34,12),2.45,1.7,16,Front);
            S.On(TEXT("SetEbony")).Disk(P(-5.7,Side*34,12),1.27,.7,8,Front);
        }
        S.On(TEXT("SetSteel")).Tube(TArray<P>{{-3,-32,60},{-3,-26,69},{-3,-14,73},{-3,14,73},{-3,26,69},{-3,32,60}},1.6);
        S.On(TEXT("SetMirror"));
        if(I==0){
            S.Slab(P(-1,0,0),Broken,2.4,Front,.74);
            S.On(TEXT("SetSteel")).Taper(TArray<P>{{-3.52,8,53},{-3.52,-7,39},{-3.52,-9,28},{-3.52,-23,13}},.42,.03,6);
        }else S.Slab(P(-1,0,0),Glass,2.4,Front,.74);
    }
    S.Pose=FTransform::Identity;
    S.Swing(P(143,42,128),P(1,0,0),2.4f,7.6f);
    S.On(TEXT("SetLead")).Tube(TArray<P>{{143,42,128},{143,42,47}},.25,6);
    const P2 Drop[]={{0,0},{5,11},{2,19},{0,20}};
    S.On(TEXT("SetMirror")).Lathe(P(143,42,28),Drop,7);
    S.Still();
    S.Beam(P(-12,-15,78),P(0,1,0),FLinearColor(.78f,.89f,1.f),1.97f,165,21,true,.24f);
    S.Lamp(P(82,-89,78),FLinearColor(.55f,.76f,1.f),18,245,26);
    S.Lamp(P(105,87,26),FLinearColor(.74f,.77f,1.f),12,220,19);
    S.Lamp(P(50,4,114),FLinearColor(.75f,.89f,1.f),16,250,30);
}

void BuildBench(FSet& S,int32)
{
    S.Cloth=TEXT("ClothBench");
    S.Eye=P(-87,-9,15); S.Look=P(153,0,39);
    S.Haze=FLinearColor(.135f,.088f,.052f); S.HazeDensity=.025f;
    S.Ambient=FLinearColor(.92f,.81f,.68f); S.Sky=.31f;
    S.Table(TEXT("SetOldOak"),68,132,8);
    S.Tray(TEXT("SetGreyWood"),TEXT("SetBronze"),TEXT("SetIronWork"));

    // A jeweller's vice holds a sliver of pine between replaceable cheeks.
    S.On(TEXT("SetIronWork")).Disk(P(1,-26,-1),4.47,.94,40);
    S.On(TEXT("SetBronze")).Disk(P(1,-26,-.06),3.26,.34,40);
    S.On(TEXT("SetIronWork")).Box(P(.2,-26,.94),P(10,4.4,1.34));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetIronWork")).Box(P(1+Side*2.16,-26,2.43),P(2.6,5.2,3.58));
        S.Box(P(1+Side*1.99,-26,4.31),P(2.28,6.2,1.75));
        S.On(TEXT("SetSteel")).Box(P(1+Side*.66,-26,4.52),P(.38,6,1.26));
        S.On(TEXT("SetLead")).Disk(P(1,-26+Side*3.8,-.06),.34,.23,6);
    }
    S.On(TEXT("SetPine")).Box(P(1,-25.75,4.73),P(.95,7.8,2.82));
    for(int32 I=0;I<11;++I){
        S.On(TEXT("SetOldOak")).Box(P(1,-28+I*.36,6.14),P(.86,.05,.026),FRotator(0,16,0),0);
    }
    S.On(TEXT("SetSteel")).Disk(P(-2,-26,2.31),.61,6,18,FRotator(90,0,0));
    TArray<P> Thread;
    for(int32 I=0;I<=150;++I) Thread.Add(P(-2.5-I*.027,-26+.64*FMath::Cos(I*.37),2.31+.64*FMath::Sin(I*.37)));
    S.On(TEXT("SetLead")).Tube(Thread,.084,6);
    S.On(TEXT("SetBronze")).Disk(P(-6.7,-26,2.31),1.1,1.86,24,FRotator(90,0,0));
    S.On(TEXT("SetSteel")).Tube(TArray<P>{{-7.8,-29.3,3.26},{-7.8,-21.9,1.15}},.28);
    S.On(TEXT("SetEbony")).Ball(P(-7.8,-29.3,3.26),P(.63));
    S.Ball(P(-7.8,-21.9,1.15),P(.63));

    // Ribbons cut by the plane, still coiled around the grain.
    for(int32 I=0;I<12;++I){
        const double Rad=S.R.FRandRange(.56f,1.12f);
        const P Start(I<5?7+I*1.7:-12+(I-5)*1.46,I<5?-27+(I%3)*1.4:24+(I%3)*1.8,Rad-1);
        S.Pose=FTransform(FRotator(0,71*I,0),Start);
        S.On(I%4?TEXT("SetPine"):TEXT("SetOldOak"));
        for(int32 Strip=-2;Strip<=2;++Strip){
            TArray<P> Curl;
            for(int32 J=0;J<=46;++J){
                const double A=J*.22,Rho=Rad*(1-.014*J);
                Curl.Add(P(Rho*FMath::Sin(A),Strip*.106+J*.018,-Rho*FMath::Cos(A)));
            }
            S.Tube(Curl,.062,5);
        }
    }
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetGreyWood")).Box(P(84,0,-78),P(350,440,9));
    S.On(TEXT("SetBrick")).Box(P(176,0,39),P(15,430,260));
    S.On(TEXT("SetOldOak")).Box(P(164,0,41),P(9,236,136));
    for(double Z:{-6.,54.,99.}) S.On(TEXT("SetGreyWood")).Box(P(155,0,Z),P(11,232,5));
    for(int32 I=0;I<11;++I){
        const double Y=I*19-96;
        const double Length=I%3==0?53.:32.+I;
        S.On(TEXT("SetBronze")).Disk(P(150,Y,54),1.7,14,12,FRotator(90,0,0));
        if(I%3==0){
            S.On(TEXT("SetPine")).Taper(TArray<P>{P(144,Y,59),P(144,Y+1,29),P(144,Y-1,59-Length)},2.4,3.1,14);
            S.On(TEXT("SetIronWork")).Box(P(144,Y,60),P(8,19,8),FRotator(0,0,4),.85);
            S.On(TEXT("SetSteel")).Box(P(144,Y-9,60.6),P(8.3,2,8.3));
        }else{
            const P2 Tool[]={{0,0},{3.2,0},{3.6,3},{2.8,6},{2.7,16},{3.4,21},{2.7,23},{0,24}};
            S.On(I%2?TEXT("SetPine"):TEXT("SetRedLacquer")).Lathe(P(144,Y,52),Tool,16);
            S.On(TEXT("SetBronze")).Disk(P(144,Y,51),3.4,4,18);
            S.On(TEXT("SetSteel")).Box(P(144,Y,51-Length*.5),P(1.2,I%2?3.2:5.4,Length));
        }
    }
    // Glass shade and its weighted pull.
    S.On(TEXT("SetIronWork")).Tube(TArray<P>{{159,-61,99},{115,-61,99},{107,-61,94},{107,-61,81}},1.64);
    const P2 Shade[]={{4,14},{9,11},{16,0},{17,0},{17,1},{10,12},{5,16},{4,20},{0,20}};
    S.On(TEXT("SetGreenGlass")).Lathe(P(107,-61,63),Shade,40);
    S.On(TEXT("SetWarmGlow")).Ball(P(107,-61,64),P(6,6,8));
    S.Swing(P(107,-47,66),P(1,0,0),3.1f,5.6f);
    S.On(TEXT("SetBronze")).Tube(TArray<P>{{107,-47,66},{107,-47,37}},.28,6);
    S.On(TEXT("SetOldOak")).Ball(P(107,-47,36),P(1.55,1.55,3));
    S.Still();
    S.Beam(P(22,-28,65),P(0,0,0),FLinearColor(1.f,.75f,.49f),2.08f,162,21,true,.34f);
    S.Lamp(P(104,-60,55),FLinearColor(1.f,.58f,.28f),11,210,8,true);
    S.Lamp(P(85,79,72),FLinearColor(.48f,.63f,.81f),8,222,15);
}

void BuildArtisan(FSet& S,int32)
{
    S.Cloth=TEXT("ClothArtisan");
    S.Eye=P(-91,11,15); S.Look=P(168,0,40);
    S.Haze=FLinearColor(.125f,.092f,.082f); S.HazeDensity=.033f;
    S.Ambient=FLinearColor(.63f,.74f,.90f); S.Sky=.32f;
    S.Table(TEXT("SetSootStone"),64,115,7);
    S.Tray(TEXT("SetIronWork"),TEXT("SetCopper"),TEXT("SetBronze"));

    // File teeth, ferrule and two overlapping layers of hand binding.
    S.On(TEXT("SetCrimson")).Box(P(0,-26,-.67),P(26,9,.66),FRotator(0,-3,0),.29);
    S.Pose=FTransform(FRotator(0,-3,0),P(0,-26,-.34));
    for(double Side:{-1.,1.}) for(int32 I=0;I<32;++I){
        const double X=I*.77-12.2;
        S.On(TEXT("SetOchre")).Tube(TArray<P>{P(X,Side*4,-.03),P(X+.26,Side*4,.04),P(X+.53,Side*4,-.03)},.042,6);
    }
    S.Pose=FTransform(FRotator(0,7,0),P(-11,-27,.92));
    const FRotator Along(-90,0,0);
    const P2 Handle[]={{0,0},{.76,.05},{1.05,.6},{.94,2.5},{.82,6.8},{.69,8.2},{0,8.2}};
    S.On(TEXT("SetOldOak")).Lathe(P::ZeroVector,Handle,24,Along);
    for(int32 LayerIndex=0;LayerIndex<2;++LayerIndex){
        TArray<P> Binding;
        const int32 Count=LayerIndex?310:420;
        for(int32 I=0;I<=Count;++I){
            const double A=I*.247;
            const double X=LayerIndex?1.26+I*.016:.48+I*.016;
            const double Rho=1.07-X*.035+LayerIndex*.21;
            Binding.Add(P(X,Rho*FMath::Cos(A),Rho*FMath::Sin(A)));
        }
        S.On(LayerIndex?TEXT("SetLinen"):TEXT("SetOchre")).Tube(Binding,.241,8);
    }
    S.On(TEXT("SetLinen")).Sheet(P(2.5,1.86,-.89),1.25,2.8,
        [](double U,double V){return .12*FMath::Sin(U*12)+.76*FMath::Square(.5-V);},FRotator(0,-22,0),12);
    S.On(TEXT("SetCopper")).Disk(P(7.37,0,0),.87,1.1,28,Along);
    S.On(TEXT("SetLead")).Box(P(15.34,0,-.45),P(14,1.88,.64),FRotator(-4,0,0),.12);
    for(int32 I=0;I<47;++I){
        S.On(TEXT("SetSteel")).Box(P(9+I*.277,0,.336-I*.0194),P(.067,1.86,.061),FRotator(-4,24,0),.014);
    }
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetIronWork"));
    for(double Side:{-1.,1.}){
        S.Taper(TArray<P>{P(-14,26+Side*2,-.67),P(-10,26+Side*1.35,-.67),P(-6,26,-.53),
            P(-4,26-Side*1.38,-.64),P(-2.35,26-Side*.67,-.64),P(-1.8,26-Side*.3,-.64)},.4,.22);
    }
    S.On(TEXT("SetBronze")).Disk(P(-6,26,-.61),.56,.59,14);
    for(int32 I=0;I<26;++I) S.On(TEXT("SetLead")).Box(P(S.R.FRandRange(-11,-3),S.R.FRandRange(22,24),-.95),
        P(.26,.074,.096),FRotator(0,I*49,0),.02);

    // Hearth below the chimney hood. The coals sit behind a warped grate.
    S.On(TEXT("SetBasalt")).Box(P(110,0,-80),P(390,480,12));
    S.On(TEXT("SetBrick")).Box(P(229,0,46),P(12,490,260));
    S.On(TEXT("SetSootStone")).Box(P(190,-32,-31),P(66,126,86));
    S.Arch(P(190,-32,12),88,31,17,54,15);
    S.Box(P(192,-32,128),P(58,116,58));
    S.On(TEXT("SetCharcoal")).Box(P(218,-32,49),P(6,90,77));
    S.On(TEXT("SetEmber")).Box(P(188,-32,13),P(47,85,4));
    for(int32 I=0;I<64;++I){
        const double W=S.R.FRandRange(3,8);
        S.On(I%4?TEXT("SetEmber"):TEXT("SetCharcoal")).Ball(P(S.R.FRandRange(169,206),S.R.FRandRange(-70,5),15+I%9),
            P(W,W*.83,W*.68),FRotator(17,I*38,16),10);
    }
    S.On(TEXT("SetIronWork")).Tube(TArray<P>{{159,-79,25},{157,-36,23},{159,15,25}},1.35);
    for(int32 K=0;K<9;++K) S.Disk(P(158,-72+K*10,11),1.25,18,10);

    // Horn and heel forged over a waisted foot on an oak stump.
    S.On(TEXT("SetOldOak")).Disk(P(112,32,-74),23,75,18);
    for(double Z:{-36.,-7.}) S.On(TEXT("SetIronWork")).Disk(P(112,32,Z),23.6,4,18);
    const P2 Waist[]={{0,0},{20,0},{20,4},{15,6},{10,13},{10,19},{15,25},{15,27},{0,27}};
    S.On(TEXT("SetIronWork")).Lathe(P(112,32,1),Waist,8,FRotator(0,22.5,0));
    S.Box(P(112,34,30),P(23,49,11),FRotator::ZeroRotator,1.2);
    S.Taper(TArray<P>{{112,14,29},{112,2,29},{112,-10,31},{112,-22,34}},9,.7,22);
    S.On(TEXT("SetSteel")).Box(P(112,34,36),P(23,49,1.4));
    S.On(TEXT("SetCharcoal")).Box(P(112,52,36.7),P(4,4,.11));
    const P2 Pail[]={{16,36},{14,3},{0,3},{0,0},{15,0},{18,36},{17,37},{16,36}};
    S.On(TEXT("SetGreyWood")).Disk(P(156,82,-74),19,64,20);
    S.On(TEXT("SetOldOak")).Lathe(P(156,82,-10),Pail,22);
    for(double Z:{-6.,20.}){
        const double Rho=15.4+(Z+10)/12.;
        const P2 Hoop[]={{Rho,0},{Rho,3},{Rho-.8,3},{Rho-.8,0},{Rho,0}};
        S.On(TEXT("SetIronWork")).Lathe(P(156,82,Z),Hoop,28);
    }
    S.On(TEXT("SetDarkGlass")).Disk(P(156,82,20),16,.34,36);
    S.Swing(P(156,82,21),P(0,1,0),3.6f,7.5f);
    TArray<P> Bail;
    for(int32 J=0;J<=24;++J) Bail.Add(P(156,82+18*FMath::Cos(J*PI/24),21+22*FMath::Sin(J*PI/24)));
    S.On(TEXT("SetIronWork")).Tube(Bail,.78);
    S.Still();
    S.On(TEXT("SetColdGlow")).Box(P(103,59,143),P(74,52,3));
    for(int32 J=0;J<4;++J) S.On(TEXT("SetIronWork")).Box(P(103,33+17*J,139),P(76,3,6));
    S.Beam(P(-14,23,73),P(0,-2,0),FLinearColor(.75f,.85f,1.f),2.16f,170,20,true,.35f);
    S.Beam(P(103,59,134),P(112,32,22),FLinearColor(.57f,.76f,1.f),24,300,32,true,1.25f);
    S.Lamp(P(174,-34,33),FLinearColor(1.f,.24f,.047f),13,220,10,false,.13f);
    S.Lamp(P(24,-48,25),FLinearColor(1.f,.44f,.17f),1.38f,116,7,false,.06f);
}
}
