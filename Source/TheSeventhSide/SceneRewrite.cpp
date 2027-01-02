#include "Scenery.h"

// Third layer. The table itself is the weapon.
namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

static void EraserCurls(FSet& S,P Origin,int32 Count,double Spread,double Size)
{
    for(int32 Curl=0;Curl<Count;++Curl){
        const double A=Curl*2.4,R=Spread*FMath::Sqrt((Curl+.5)/Count);
        const double L=Size*S.R.FRandRange(.55f,1.35f);
        const P Start=Origin+P(R*FMath::Cos(A),.67*R*FMath::Sin(A),L*.21);
        TArray<P> Path;
        for(int32 Step=0;Step<6;++Step){
            const double T=Step*.73+A*4.;
            Path.Add(Start+P(FMath::Cos(T),FMath::Sin(T),.12*Step)*L*.68);
        }
        S.On(Curl%4?TEXT("SetAsh"):TEXT("SetLead")).Taper(Path,L*.35,L*.15,6);
    }
}

void BuildWordless(FSet& S,int32)
{
    S.Cloth=TEXT("ClothWordless");
    S.Eye=P(-88,-18,22); S.Look=P(175,5,26);
    S.Haze=FLinearColor(.13f,.148f,.175f); S.HazeDensity=.021f;
    S.Ambient=FLinearColor(.74f,.82f,.97f); S.Sky=.24f;
    S.Table(TEXT("SetEbony"),74,130,5);
    S.Tray(TEXT("SetLead"),TEXT("SetSteel"),TEXT("SetSlate"));

    // A worn bevel, a paper sleeve and graphite dragged through the crumbs.
    const P2 Rubber[]={{-2.9,-1.1},{-2.3,-1.48},{2.8,-1.48},{3.15,-1.22},{3.15,1.3},
        {2.86,1.45},{-2.16,1.45},{-3.09,.8},{-3.36,.12}};
    S.Pose=FTransform(FRotator(0,-17,0),P(3.7,-25.5,-.96));
    S.On(TEXT("SetBone")).Slab(P::ZeroVector,Rubber,1.48,FRotator::ZeroRotator,.37);
    S.On(TEXT("SetIndigo")).Box(P(1.1,0,.75),P(3.35,3,1.54),FRotator::ZeroRotator,.13);
    S.On(TEXT("SetLinen")).Box(P(.07,0,.76),P(.21,3.05,1.57));
    S.On(TEXT("SetCarbon")).Ball(P(-2.73,-.13,1.28),P(.34,.82,.16));
    S.Pose=FTransform::Identity;
    EraserCurls(S,P(-2.6,-24.3,-1),48,2.38,.34);
    EraserCurls(S,P(-4.8,-26.7,-1),15,2.8,.19);
    S.Pose=FTransform(FRotator(0,29,0),P(-8.5,-25.5,-.43));
    S.On(TEXT("SetOchre")).Disk(P(-3,0,0),.62,5.67,6,FRotator(-90,0,0));
    S.On(TEXT("SetPine")).Taper(TArray<P>{{2.64,0,0},{4.1,0,0}},.61,.16,6);
    S.On(TEXT("SetCarbon")).Taper(TArray<P>{{4.08,0,0},{4.64,0,0}},.16,.045,8);
    S.Disk(P(-3.04,0,0),.17,.05,8,FRotator(-90,0,0));
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetBlankPaper")).Paper(P(-9.2,27.55,-.94),12.3,10.7,10,.18);

    // Long, empty bays. White lacquer only beyond the table.
    S.On(TEXT("SetMarble")).Box(P(225,0,-48),P(520,510,8));
    S.On(TEXT("SetPlaster")).Box(P(423,0,60),P(12,540,252));
    S.Box(P(240,0,144),P(440,512,10));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetPlaster")).Box(P(255,Side*199,60),P(415,12,230));
        for(int32 Bay=0;Bay<5;++Bay){
            const double X=107+Bay*68;
            S.On(TEXT("SetWhite")).Box(P(X,Side*95,43),P(4,36,174));
            S.On(TEXT("SetPlaster")).Box(P(X,Side*114,43),P(66,3,174));
            for(int32 Shelf=0;Shelf<7;++Shelf)
                S.On(TEXT("SetWhite")).Box(P(X+34,Side*95,-37+27*Shelf),P(65,35,2.4));
        }
        S.On(TEXT("SetWhite")).Box(P(270,Side*56,137),P(300,12,4));
    }
    for(int32 Panel=-3;Panel<=3;++Panel){
        S.On(TEXT("SetWhite")).Box(P(395,Panel*64,51),P(11,60,192));
        S.On(TEXT("SetPlaster")).Box(P(389,Panel*64,51),P(3,51,178));
    }

    // The drawer has stopped halfway out of its runners.
    S.On(TEXT("SetWhite")).Box(P(216,0,-4),P(68,126,80));
    S.On(TEXT("SetMarble")).Box(P(215,0,38),P(74,132,5));
    S.On(TEXT("SetSlate")).Box(P(181,0,15),P(3,114,33));
    S.Moving(TEXT("Drawer"),P(106,0,13),P(1,0,0));
    S.On(TEXT("SetGreyWood")).Box(P(148,0,3),P(79,106,4));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetWhite")).Box(P(148,Side*52,13),P(79,3,20));
        S.On(TEXT("SetSteel")).Box(P(146,Side*54,11),P(76,1.5,5));
    }
    S.On(TEXT("SetWhite")).Box(P(106,0,13),P(6,113,25),FRotator::ZeroRotator,1.2);
    S.On(TEXT("SetLead")).Tube(TArray<P>{{103,-17,15},{98,-17,15},{96,-15,15},
        {96,15,15},{98,17,15},{103,17,15}},1.5);
    S.On(TEXT("SetAsh"));
    for(int32 Ridge=0;Ridge<17;++Ridge)
        S.Ball(P(S.R.FRandRange(128,168),S.R.FRandRange(-34,34),12),P(16,17,S.R.FRandRange(13,22)),
            FRotator(0,Ridge*49,0),14);
    for(int32 Clump=0;Clump<6;++Clump){
        const P Mound(131+Clump%2*18,-37+Clump*14,28);
        S.On(TEXT("SetAsh")).Ball(Mound-P(0,0,5),P(15,14,6),FRotator::ZeroRotator,16);
        EraserCurls(S,Mound,36,11,2.3);
    }
    S.Swing(P(131,8,83),P(0,1,0),4.5f,8.4f);
    S.Parts.Last().Name=TEXT("Curls");
    for(int32 Flake=0;Flake<16;++Flake)
        EraserCurls(S,P(132+9*FMath::Sin(Flake*3.),-21+Flake*2.8,34+Flake*2.5),1,.6,.86);
    S.Still();

    S.Beam(P(6,-6,79),P(0,0,0),FLinearColor(.78f,.87f,1.f),1.48f,149,20,true,.17f);
    S.Lamp(P(104,-22,81),FLinearColor(.74f,.86f,1.f),4.4f,158,19,true,0,.24f);
    S.Lamp(P(262,23,107),FLinearColor(.81f,.89f,1.f),6.7f,215,24,false,0,.3f);
    S.Lamp(P(354,-13,64),FLinearColor(.72f,.84f,1.f),2.6f,152,17,false,0,.18f);
}

// Feet on the boards, backs hanging into the stars.
static void InvertedChair(FSet& S,P Feet,double Yaw)
{
    S.Moving(TEXT("Furniture"),Feet,P(1,0,0));
    S.Pose=FTransform(FRotator(0,Yaw,180),Feet);
    S.On(TEXT("SetOldOak"));
    for(double Side:{-15.,15.}){
        S.Taper(TArray<P>{{-16,Side,0},{-14,Side,33}},1.24,2.1);
        S.Taper(TArray<P>{{17,Side,0},{14,Side,33},{19,Side,71}},1.42,2.1);
        S.Box(P(0,Side,13),P(32,2.1,2.6));
    }
    S.Box(P(0,0,34),P(36,36,4),FRotator::ZeroRotator,1.5);
    S.Box(P(18,0,67),P(4,35,8),FRotator(-7,0,0),1);
    S.On(TEXT("SetIronWork"));
    for(int32 Slat=-2;Slat<=2;++Slat)
        S.Tube(TArray<P>{P(14,Slat*5,35),P(17,Slat*5,46),P(18,Slat*5,65)},.94);
    S.Pose=FTransform::Identity;
    S.Still();
}

void BuildInverted(FSet& S,int32)
{
    S.Cloth=TEXT("ClothInverted");
    S.Eye=P(-86,8,16); S.Look=P(180,-7,30);
    S.Haze=FLinearColor(.042f,.060f,.13f); S.HazeDensity=.015f;
    S.Ambient=FLinearColor(.52f,.69f,.98f); S.Sky=.32f;
    S.Table(TEXT("SetGreyWood"),61,113,6);
    S.Tray(TEXT("SetBasalt"),TEXT("SetSteel"),TEXT("SetIronWork"));

    // A splintered board levers up at the hooked end of the bar.
    const P2 Board[]={{-9,-1.81},{7.7,-1.81},{9,-1.4},{7.7,-1.1},{9.4,-.78},
        {8.3,-.1},{9.7,.7},{7.2,1.14},{8.2,1.81},{-9,1.81}};
    S.On(TEXT("SetEbony")).Box(P(-1,-23.5,-.98),P(18.7,3.82,.16));
    S.On(TEXT("SetOldOak")).Slab(P(-1,-23.5,.43),Board,.61,FRotator(9,0,0));
    S.On(TEXT("SetRust")).Disk(P(-8.12,-23.5,-.12),.26,.12,12);
    S.On(TEXT("SetSteel")).Tube(TArray<P>{{-11,-27.6,-.45},{3,-27.1,-.45},{6,-26.8,-.4},
        {7.5,-26.3,.45},{7.8,-25.4,1.2},{7.3,-24.6,1.31},{6,-24.2,1.28}},.53,12);
    S.On(TEXT("SetIronWork")).Taper(TArray<P>{{-7.5,-27.47,-.45},{-11,-27.6,-.45},{-12.6,-27.8,-.54}},.63,.22);
    S.On(TEXT("SetRedLacquer")).Tube(TArray<P>{{-7.9,-27.49,-.45},{-2.5,-27.3,-.45}},.61);
    for(int32 Nail=0;Nail<5;++Nail){
        S.Pose=FTransform(FRotator(0,23+Nail*67,0),P(-4.6-1.68*Nail,23.5+Nail%2*2.7,-.74));
        S.On(Nail%2?TEXT("SetRust"):TEXT("SetLead")).Taper(TArray<P>{{-1.9,0,-.18},{.3,0,0},{1.9,.25,0}},.018,.13,8);
        S.Disk(P(1.83,.25,0),.33,.16,10,FRotator(-90,0,0));
    }
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetAsh"));
    for(int32 Speck=0;Speck<83;++Speck){
        const double Radius=S.R.FRandRange(.04f,.24f);
        S.Ball(P(S.R.FRandRange(-12,-3),S.R.FRandRange(22,28),-.98),P(Radius*1.6,Radius,Radius*.58),FRotator::ZeroRotator,7);
    }

    // The skirting and the parquet are overhead. No floor below the table.
    S.On(TEXT("SetStars")).Box(P(393,0,0),P(10,600,420));
    S.Box(P(162,0,-78),P(502,570,5));
    for(double Wall:{-1.,1.}) S.Box(P(161,Wall*231,0),P(468,8,317));
    for(int32 Plank=0;Plank<18;++Plank){
        const double X=89+Plank*17;
        const double Joint=Plank%3*34.-34.;
        for(double Side:{-1.,1.}){
            S.On(Plank%5?TEXT("SetOldOak"):TEXT("SetGreyWood"));
            if(Plank==6 && Side>0){
                S.Box(P(X,Joint+160,89),P(16.7,211.6,5));
                S.Box(P(X,Joint+27,81.8),P(16.7,54.8,5),FRotator(0,0,-15));
                S.On(TEXT("SetEbony")).Box(P(X,Joint+27,94),P(17,55,3));
                for(double Pin:{-5.,5.}){
                    S.On(TEXT("SetLead")).Taper(TArray<P>{P(X+Pin,Joint+4,74),P(X+Pin,Joint+5,69),
                        P(X+Pin+1,Joint+6,66)},.42,.18);
                    S.Disk(P(X+Pin+1,Joint+6,66),.92,.55,12);
                }
                continue;
            }
            S.Box(P(X,Side*133+Joint,89),P(16.7,265.6,5));
            for(double Pin:{-5.,5.}) for(double Run:{4.,94.}){
                S.On(TEXT("SetIronWork")).Disk(P(X+Pin,Joint+Side*Run,86.6),.66,.33,8,FRotator(180,0,0));
            }
        }
    }
    S.On(TEXT("SetEbony")).Box(P(343,0,82),P(13,445,12));
    S.On(TEXT("SetBronze")).Box(P(337,0,78),P(2,445,2));
    for(double End:{-1.,1.})
        InvertedChair(S,P(211+End*8,End*76,86.5),End*78);
    InvertedChair(S,P(285,-9,86.5),-12);

    S.Moving(TEXT("Furniture"),P(209,-5,86.5),P(1,0,0));
    S.Pose=FTransform(FRotator(0,9,180),P(209,-5,86.5));
    S.On(TEXT("SetOldOak")).Box(P(0,0,51),P(69,92,5),FRotator::ZeroRotator,1.6);
    S.On(TEXT("SetLead")).Box(P(0,0,48),P(65,89,1.3));
    const P2 Leg[]={{0,0},{3,0},{3,3},{2,5},{1.5,24},{3.7,33},{2.3,38},{3.6,41},{3.6,49},{0,49}};
    for(double X:{-27.,27.}) for(double Y:{-39.,39.}) S.On(TEXT("SetOldOak")).Lathe(P(X,Y,0),Leg,16);
    S.On(TEXT("SetIndigo")).Sheet(P(-4,0,54),76,35,[](double U,double V){
        return .7*FMath::Cos(13*V)+FMath::Max(0.,-U-.38)*107.;
    },FRotator(0,-6,0),20);
    S.On(TEXT("SetBone")).Disk(P(-1,12,54),7,1.4);
    S.On(TEXT("SetDarkGlass")).Lathe(P(-1,12,55),TArray<P2>{{0,0},{3.5,0},{4,7},{3.3,7},{2.95,1},{0,1}},24);
    S.Pose=FTransform::Identity;
    S.Still();

    // A freed die, the underside still caked in dust.
    const P Loose(137,-29,36);
    S.Swing(P(137,-29,86),P(1,0,0),3.4f,7.9f);
    S.Parts.Last().Name=TEXT("LooseDie");
    S.Pose=FTransform(FRotator(-16,24,11),Loose);
    S.On(TEXT("SetBone")).Box(P::ZeroVector,P(12,12,12),FRotator::ZeroRotator,1.45);
    for(double Y:{-2.8,2.8}) for(double Z:{-2.8,2.8})
        S.On(TEXT("SetCharcoal")).Disk(P(-5.96,Y,Z),1.02,.13,14,FRotator(90,0,0));
    S.Disk(P(0,5.96,0),1.32,.13,14,FRotator(0,0,90));
    S.On(TEXT("SetAsh"));
    for(int32 Chip=0;Chip<38;++Chip)
        S.Ball(P(S.R.FRandRange(-5,5),S.R.FRandRange(-5,5),-6),P(1.25,1,.66),FRotator::ZeroRotator,9);
    S.Pose=FTransform::Identity;
    S.Still();

    S.Beam(P(-21,-13,68),P(1,0,0),FLinearColor(.64f,.78f,1.f),2.1f,155,20,true,.29f);
    S.Lamp(P(152,-37,-16),FLinearColor(.35f,.61f,1.f),13,197,9,true);
    S.Lamp(P(239,91,9),FLinearColor(.45f,.81f,1.f),11,191,8,true);
    S.Lamp(P(271,-91,51),FLinearColor(.77f,.66f,.87f),7,191,12);
}

// Three places on each side. The shadows point back towards the slit.
static void ColdSeat(FSet& S,double X,double Side)
{
    S.Pose=FTransform(FRotator(0,90*Side,0),P(X,Side*56,-23));
    S.On(TEXT("SetSlate")).Box(P(0,0,0),P(39,40,5),FRotator::ZeroRotator,1.2);
    for(double Edge:{-18.,18.}){
        S.On(TEXT("SetEbony")).Box(P(-16,Edge,-24),P(3,3,47));
        S.Taper(TArray<P>{P(17,Edge,-47),P(17,Edge,0),P(21,Edge,62)},1.6,2.12);
        S.On(TEXT("SetLead")).Ball(P(21,Edge,62),P(2.6,2.6,3.6),FRotator::ZeroRotator,12);
    }
    S.On(TEXT("SetGreyWood")).Box(P(21,0,56),P(4,38,11),FRotator(-4,0,0),1);
    S.On(TEXT("SetIronWork")).Box(P(19,0,22),P(3,35,3));
    for(int32 Rail=-2;Rail<=2;++Rail)
        S.On(TEXT("SetLead")).Tube(TArray<P>{P(19,Rail*5,23),P(21,Rail*5,50)},.87);
    S.Pose=FTransform::Identity;
}

static void SeatShadow(FSet& S,double X,double Side)
{
    S.On(TEXT("SetBlackCloth"));
    for(double Rib:{-12.,0.,12.})
        S.Box(P(X+11+Rib,Side*21,-.92),P(42,1.62,.025),FRotator(0,-58*Side,0),0);
    S.Box(P(X+21,Side*5,-.88),P(30,4,.025),FRotator(0,4*Side,0),0);
}

void BuildEmpty(FSet& S,int32)
{
    S.Cloth=TEXT("ClothEmpty");
    S.Eye=P(-94,0,19); S.Look=P(252,0,41);
    S.Haze=FLinearColor(.051f,.064f,.088f); S.HazeDensity=.023f;
    S.Ambient=FLinearColor(.66f,.73f,.91f); S.Sky=.27f;
    S.Table(TEXT("SetEbony"),82,93,6);
    S.Tray(TEXT("SetBasalt"),TEXT("SetBronze"),TEXT("SetIronWork"));

    // The tea is cold. The stain straddles the rolled edge.
    const P Tea(-2.5,-25.52,-.63);
    const P2 Cup[]={{0,.59},{1.48,.59},{2.27,1.08},{2.92,2.5},{3.24,4.82},{3.39,5.16},
        {3.54,5.13},{3.61,4.98},{3.25,2.37},{2.55,.91},{1.95,.43},{1.94,0},{0,0}};
    TArray<P2> Porcelain;
    for(int32 Index=UE_ARRAY_COUNT(Cup)-1;Index>=0;--Index) Porcelain.Add(Cup[Index]);
    S.On(TEXT("SetLead")).Disk(P(-2.5,-25.52,-1),4.92,.37);
    S.On(TEXT("SetBone")).Lathe(Tea,Porcelain,44);
    S.Tube(TArray<P>{Tea+P(3.37,0,4.28),Tea+P(4.74,0,4.54),Tea+P(5.67,0,3.9),
        Tea+P(5.78,0,2.72),Tea+P(5.17,0,1.77),Tea+P(2.87,0,1.4)},.41);
    S.On(TEXT("SetDarkGlass")).Disk(Tea+P(0,0,2.29),2.97,.27);
    const P2 Trim[]={{3.55,4.52},{3.61,4.53},{3.62,4.65},{3.53,4.66}};
    S.On(TEXT("SetBronze")).Lathe(Tea,Trim,44);
    for(int32 Lip=-6;Lip<=6;++Lip){
        const double A=2.61+Lip*.061;
        S.On(TEXT("SetRedLacquer")).Ball(Tea+P(3.45*FMath::Cos(A),3.45*FMath::Sin(A),5.12),
            P(.19,.17,.10+.15*FMath::Abs(FMath::Sin(Lip*.49))),FRotator::ZeroRotator,8);
    }

    // Broken dice and the wax they were pressed into.
    const P2 Shard[]={{-1.07,-1.1},{1.11,-1.1},{1.06,-.39},{.24,.23},{-.27,1.02},{-1.13,1.08}};
    for(int32 Piece=0;Piece<3;++Piece){
        S.Pose=FTransform(FRotator(0,Piece*79,0),P(-10.88+Piece%2*2.05,-23.1-1.86*Piece,-1));
        S.On(Piece==1?TEXT("SetCharcoal"):TEXT("SetBone")).Slab(P::ZeroVector,Shard,1.62-Piece*.24,FRotator::ZeroRotator,.14);
        S.On(Piece==1?TEXT("SetLinen"):TEXT("SetCarbon"));
        for(double Spot:{-.56,.56}) S.Disk(P(Spot,-.55,1.61-Piece*.24),.205,.034,12);
        S.Disk(P(-.61,.49,1.61-Piece*.24),.205,.034,12);
    }
    S.Pose=FTransform::Identity;
    S.Candle(P(8.8,-25.4,-1),1.83,1.84,false);
    S.On(TEXT("Wax"));
    for(int32 Pool=0;Pool<13;++Pool){
        const double A=Pool*2.4;
        S.Ball(P(8.8+1.63*FMath::Cos(A),-25.4+2.2*FMath::Sin(A),-.96),
            P(1,.91,S.R.FRandRange(.14f,.48f)),FRotator::ZeroRotator,10);
    }

    // A collapsed velvet lining. The gold braid has come loose.
    TArray<P> Braid;
    for(int32 Fold=0;Fold<64;++Fold){
        const double A=Fold*PI/32,R=4.4+.42*FMath::Sin(7*A);
        const P Rim(-8.2+R*FMath::Cos(A),26.4+R*.83*FMath::Sin(A),.77+.67*FMath::Sin(3*A));
        Braid.Add(Rim);
        S.On(TEXT("SetCrimson")).Tube(TArray<P>{P(Rim.X,Rim.Y,-1),Rim},.48,8);
    }
    S.On(TEXT("SetBronze")).Tube(Braid,.18,8,true);
    S.Taper(TArray<P>{Braid[12],P(-5,30,.19),P(-3.4,28,-.81),P(-2.5,28.5,-.84)},.19,.08);

    S.On(TEXT("SetBasalt")).Box(P(199,0,-73),P(532,540,6));
    S.On(TEXT("SetEbony")).Box(P(147,0,-4),P(212,82,6));
    S.On(TEXT("SetSlate")).Box(P(147,0,-1.1),P(211,79,.24));
    for(double Leg:{77.,201.}) for(double Edge:{-34.,34.})
        S.On(TEXT("SetEbony")).Taper(TArray<P>{P(Leg,Edge,-70),P(Leg,Edge,-7)},2.8,4.6,8);
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetBronze")).Box(P(147,Side*40,-.98),P(211,.42,.12));
        S.On(TEXT("SetBasalt")).Box(P(388,Side*133,64),P(20,260,344));
        S.On(TEXT("SetSlate")).Box(P(215,Side*188,36),P(440,18,314));
        for(int32 Pier=0;Pier<5;++Pier)
            S.On(TEXT("SetBasalt")).Box(P(86+Pier*66,Side*165,43),P(24,38,261));
        for(int32 Seat=0;Seat<3;++Seat)
            ColdSeat(S,94+62*Seat+(Side>0?4:0),Side);
    }
    for(double Side:{-1.,1.}) for(int32 Seat=0;Seat<3;++Seat){
        const double X=94+62*Seat+(Side>0?4:0);
        S.Swing(P(X,Side*40,-.96),P(0,0,1),.95f,9.4f);
        S.Parts.Last().Name=TEXT("Shadow");
        SeatShadow(S,X,Side);
        S.Still();
    }
    S.On(TEXT("SetColdGlow")).Box(P(402,0,67),P(4,17,315));
    S.On(TEXT("SetSlate")).Box(P(302,0,-61),P(145,201,18));
    S.On(TEXT("SetBasalt")).Box(P(301,0,-46),P(125,159,13));

    // The narrow light passes through the split in the high back.
    S.On(TEXT("SetEbony")).Box(P(289,0,-18),P(65,74,43),FRotator::ZeroRotator,2);
    S.On(TEXT("SetCrimson")).Box(P(288,0,6),P(62,68,8),FRotator::ZeroRotator,3);
    const P2 Finial[]={{0,0},{5,0},{4,4},{2,8},{3.2,14},{0,24}};
    const P2 Wing[]={{-59,-14},{42,-14},{55,-11},{67,0},{48,6},{41,14},{-59,14}};
    for(double Side:{-1.,1.}){
        TArray<P2> Panel;
        for(const P2& Corner:Wing) Panel.Add(P2(Corner.X,Corner.Y*Side));
        S.On(TEXT("SetEbony")).Slab(P(318,Side*18,66),Panel,7,FRotator(90,0,0),1.2);
        const P Post(317,Side*34,0);
        S.On(TEXT("SetLead")).Disk(Post,4,108,12);
        S.On(TEXT("SetBronze")).Lathe(Post+P(0,0,106),Finial,18);
        S.Tube(TArray<P>{P(310,Side*4,12),P(310,Side*4,106),P(310,Side*7,121),P(310,Side*18,133),
            P(310,Side*24,114),P(310,Side*32,107),P(310,Side*32,12)},1.21);
        for(int32 Flute=0;Flute<4;++Flute){
            const double Y=Side*(9+6*Flute);
            S.On(TEXT("SetSlate")).Taper(TArray<P>{P(310,Y,8),P(310,Y,87),P(310,Y,108+Flute%2*7)},2.36,.71);
        }
        // A few nail heads are missing from the velvet edging.
        S.On(TEXT("SetCrimson")).Box(P(309,Side*29,56),P(3,4.6,93),FRotator::ZeroRotator,1.3);
        for(int32 Stud=0;Stud<18;++Stud){
            if((Stud==4 && Side<0) || Stud==14) continue;
            S.On(TEXT("SetGilt")).Ball(P(307.5,Side*29,13+Stud*5),P(.87,1.19,1.19),FRotator::ZeroRotator,12);
        }
        S.On(TEXT("SetBronze")).Gear(P(309,Side*18,103),6.1,12,1.8,1.7,FRotator(90,0,0));
        S.On(TEXT("SetIronWork")).Disk(P(307,Side*18,103),4.7,1.22,24,FRotator(90,0,0));
        S.On(TEXT("SetGilt")).Ball(P(305,Side*18,103),P(1.56,2.9,2.9));
        S.On(TEXT("SetEbony")).Box(P(285,Side*34,28),P(68,9,8),FRotator::ZeroRotator,2);
        S.On(TEXT("SetBronze")).Disk(P(261,Side*34,0),3.26,26,18);
        S.Ball(P(257,Side*34,33),P(5,5,5));
    }

    S.Beam(P(28,-22,73),P(-1,0,0),FLinearColor(.91f,.84f,.74f),2.28f,162,19,true,.22f);
    S.Beam(P(371,0,93),P(143,0,0),FLinearColor(.67f,.81f,1.f),61,409,21,true,1.1f);
    S.Lamp(P(238,-63,75),FLinearColor(.94f,.65f,.39f),10,198,10);
    S.Lamp(P(225,87,64),FLinearColor(.38f,.56f,.89f),9,186,12);
    S.Lamp(P(105,0,78),FLinearColor(.53f,.65f,.87f),5,148,12);
}
}
