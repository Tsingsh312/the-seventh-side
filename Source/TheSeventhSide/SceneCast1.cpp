#include "SceneRivals.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;
using SceneRivals::Hoop;

namespace CastHall
{
static void AshRow(FSet& S,P Start,double Scale,int32 Count)
{
    const P2 Heap[]={{0,0},{12,0},{10,.6},{6,2.8},{3,5.3},{1,5.7},{0,5.7}};
    for(int32 I=0;I<Count;++I){
        S.Pose=FTransform(FQuat::Identity,Start+P(0,I*26*Scale,0),P(Scale,Scale,Scale*(1+.13*FMath::Sin(I*4.))));
        S.On(TEXT("SetAsh")).Lathe(P::ZeroVector,Heap,13);
        for(int32 J=0;J<23;++J){
            const double A=J*2.4,Rad=4+J%11;
            S.On(J%5?TEXT("SetAsh"):TEXT("SetCharcoal")).Ball(
                P(Rad*FMath::Cos(A),Rad*FMath::Sin(A),FMath::Max(.04,5.-.51*Rad)),P(1.7,1.1,.91),FRotator(0,J*31,0),8);
        }
        S.On(TEXT("SetAsh"));
        for(int32 J=-2;J<=2;++J)
            S.Taper(TArray<P>{P(-7,J*2,.09),P(-14,J*2.4,.09),P(-20-I%3,J*3.1,.08)},.46,.04,5);
    }
    S.Pose=FTransform::Identity;
}

static void HalfBroom(FSet& S)
{
    S.On(TEXT("SetOldOak")).Tube(TArray<P>{P(159,67,0),P(198,91,110)},1.9);
    S.On(TEXT("SetPine")).Box(P(159,67,1),P(9,39,6),FRotator(0,-7,0));
    for(int32 I=-8;I<=8;++I){
        const P Root(159+I*.26,67+I*2.1,-2);
        S.On(TEXT("SetCharcoal")).Disk(Root-P(0,0,.3),.87,.56,8);
        for(int32 J=-2;J<=2;++J){
            const double Length=I<=0?27.+FMath::Sin(3.*I+J):1.5+((I+J+3)%4);
            S.On(J%2?TEXT("SetOchre"):TEXT("SetRope")).Taper(
                TArray<P>{Root,Root+P(J*.77,I*.22,-Length*.54),Root+P(2*J-3,I*.61,-Length)},.76,.33,5);
        }
    }
    S.On(TEXT("SetRust")).Tube(TArray<P>{P(159,67,2),P(163,69.46,11.3)},2.65);
}
}

// 扫灰人 · 半边屋架压在炉台外，风门的配重还吊着。
void BuildSweeper(FSet& S,int32)
{
    S.Eye=P(-117,22,51); S.Look=P(191,-6,30);
    S.Haze=FLinearColor(.164f,.082f,.049f); S.HazeDensity=.031f;
    S.Ambient=FLinearColor(.83f,.72f,.65f); S.Sky=.26f;
    S.Cloth=TEXT("ClothHourglass");
    S.Table(TEXT("SetSootStone"),72,127,7);
    S.Tray(TEXT("SetCharcoal"),TEXT("SetCopper"),TEXT("SetRust"));
    S.On(TEXT("SetBrick")).Box(P(160,0,-83),P(680,620,8));
    S.On(TEXT("SetSootStone")).Box(P(212,0,-55),P(213,350,50));
    S.On(TEXT("SetFogWall")).Box(P(542,0,80),P(8,1050,500));
    S.On(TEXT("SetBrick")).Box(P(230,91,71),P(49,314,202));
    S.On(TEXT("SetCharcoal")).Box(P(153,157,138),P(475,283,13));
    for(int32 I=0;I<6;++I){
        S.On(TEXT("SetGreyWood")).Box(P(30+I*37,46,125),P(12,184,16));
        S.On(TEXT("SetCharcoal")).Box(P(30+I*37,-65,120-I*2),P(10,54,12),FRotator(0,0,-14-4*I));
    }
    for(int32 J=0;J<42;++J){
        const double Y=-84-J%8*11.;
        S.On(J%3?TEXT("SetSootStone"):TEXT("SetBrick")).Box(P(150+J%5*16,Y,-27+(J/8)*7),
            P(26,17,13),FRotator(13*J,27*J,J*7),1.4);
    }
    S.On(TEXT("SetCharcoal")).Box(P(182,-104,33),P(17,141,16),FRotator(0,0,-52));
    S.On(TEXT("SetSootStone")).Arch(P(199,-6,-30),93,69,17,28,17);
    S.On(TEXT("SetCharcoal")).Box(P(204,-6,7),P(3,94,74));
    S.Disk(P(205,-6,39),46.5,3,48,FRotator(90,0,0));
    S.On(TEXT("SetIronWork")).Box(P(185,-6,-22),P(42,101,16));
    for(int32 I=0;I<43;++I){
        S.On(I%4?TEXT("SetEmber"):TEXT("SetCharcoal")).Ball(P(181+I%4*5,-46+I%13*6.6,-10+I%5*3),
            P(6,5,4),FRotator(I*9,15*I,0),10);
    }
    for(int32 I=-5;I<=5;++I)
        S.On(TEXT("SetIronWork")).Tube(TArray<P>{P(170,-6+I*8,-14),P(170,-6+I*8,9),P(174,-6+I*8,15)},1.15,8);
    S.On(TEXT("SetRust")).Box(P(169,-6,7),P(3,93,3));
    S.On(TEXT("SetIronWork")).Box(P(187,-6,39),P(6,89,32));
    S.Disk(P(191,-6,42),40,6,48,FRotator(90,0,0));
    for(int32 I=-3;I<=3;++I){
        S.On(TEXT("SetEmber")).Box(P(183.8,-6+I*9,41),P(.6,3,18));
        S.On(TEXT("SetRust")).Disk(P(184,-6+I*9,27),1.32,1,10,FRotator(90,0,0));
    }
    S.On(TEXT("SetBronze")).Tube(TArray<P>{P(184,30,57),P(159,30,57),P(159,30,61)},1.6);
    S.Swing(P(159,30,57),P::ForwardVector,5,7.6f,.12f);
    for(int32 I=0;I<6;++I) Hoop(S,P(159,30,54-I*4.6),3.3,1.8,.56,FRotator(90,I%2?74:0,0),14);
    S.On(TEXT("SetLead")).Disk(P(159,30,19),3.7,10,16);
    S.Still();
    CastHall::HalfBroom(S);
    CastHall::AshRow(S,P(130,-62,-30),.85,6);
    CastHall::AshRow(S,P(4,-30,-1),.14,3);
    S.On(TEXT("SetIronWork")).Box(P(-1,25,-.55),P(15,4,.8),FRotator(0,-9,0));
    for(int32 I=0;I<4;++I)
        S.On(I==1?TEXT("SetEmber"):TEXT("SetCharcoal")).Box(P(-6+I*3,25.7-I*.5,.22),P(2.6,1.8,1.1),FRotator(0,I*33,7));
    S.Beam(P(-24,32,72),P(1,0,0),FLinearColor(1.f,.76f,.52f),2.33f,163,21,true,.35f);
    S.Lamp(P(164,-10,3),FLinearColor(1.f,.24f,.047f),8,161,9,false,.07f);
    S.Beam(P(118,-100,144),P(153,44,-31),FLinearColor(.59f,.74f,1.f),49,353,33,true,1.3f);
}

namespace CastHall
{
// Staggered knots share their positions. The light repair thread stops halfway across the tear.
static P Knot(P Top,int32 Col,int32 Row)
{
    const double U=Col/6.,V=Row/18.;
    return Top+P(5*V*FMath::Sin(U*7+V*3),Col*(9.-V),-Row*6.7-(1-U*U)*(8+V*9));
}

static void Net(FSet& S,P Top,bool Repair)
{
    const TCHAR* Paint[]={TEXT("SetRedLacquer"),TEXT("SetWhite"),TEXT("SetIndigo"),TEXT("SetOchre"),TEXT("SetGreenGlass")};
    for(int32 Row=0;Row<=18;++Row){
        for(int32 Col=-6+Row%2;Col<=6;Col+=2){
            const P Start=Knot(Top,Col,Row);
            if(Row==0){
                S.On(TEXT("SetRope")).Tube(TArray<P>{Start,Top+P(0,Col*9,4)},.63,6);
                if(Col<6) S.Tube(TArray<P>{Start,Knot(Top,Col+2,0)},.94,7);
                if(Col>-6 && Col<6)
                    S.On(Paint[Col/2+2]).Ball(Start,P(4.3,6.2,4.3),FRotator(0,0,Col*2),14);
            }
            if(Row==18){
                if(Col<6) S.On(TEXT("SetRope")).Tube(TArray<P>{Start,Knot(Top,Col+2,18)},.74,7);
                S.On(TEXT("SetLead")).Ball(Start,P(1.8,1.8,3.4),FRotator::ZeroRotator,8);
                continue;
            }
            for(int32 Side:{-1,1}){
                if(FMath::Abs(Col+Side)>6) continue;
                const int32 Edge=Col*2+Side;
                const bool Torn=Repair && Row>=4 && Row<13 && FMath::Abs(Edge)<=7;
                if(Torn && (Row>=8 || Edge>3)) continue;
                S.On(Torn?TEXT("SetBlankPaper"):TEXT("SetRope")).Tube(
                    TArray<P>{Start,Knot(Top,Col+Side,Row+1)},Torn?.61:.4,5);
            }
        }
    }
    if(!Repair) return;
    const P Pin=Knot(Top,2,8);
    S.Swing(Pin,P::ForwardVector,7,6.8f,.07f);
    S.On(TEXT("SetLinen")).Tube(TArray<P>{Pin,Pin+P(-5,0,-21)},.38,6);
    const P Shuttle=Pin+P(-5,0,-35);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPine")).Tube(TArray<P>{Shuttle+P(0,0,15),Shuttle+P(0,D*3,9),
            Shuttle+P(0,D*3,-10),Shuttle+P(0,D*2,-14)},.84,8);
    }
    S.Box(Shuttle-P(0,0,8),P(1.4,6,3));
    S.On(TEXT("SetLinen"));
    for(int32 I=-6;I<=6;++I) Hoop(S,Shuttle+P(0,0,I*.86),1.7,3.7,.52,FRotator::ZeroRotator,14);
    S.Still();
}
}

// 补网人 · 晾网场
void BuildNetter(FSet& S,int32)
{
    S.Eye=P(-78,-23,18); S.Look=P(167,1,38);
    S.Haze=FLinearColor(.074f,.166f,.172f); S.HazeDensity=.026f;
    S.Ambient=FLinearColor(.63f,.87f,.93f); S.Sky=.39f;
    S.Cloth=TEXT("ClothHatch");
    S.Table(TEXT("SetGreyWood"),66,132,5);
    S.Tray(TEXT("SetOldOak"),TEXT("SetBone"),TEXT("SetCopper"));
    S.On(TEXT("SetSlate")).Box(P(167,0,-84),P(756,750,10));
    S.On(TEXT("SetRainPane")).Box(P(426,0,74),P(6,850,360),FRotator(0,13,0));
    for(int32 I=-4;I<=4;++I){
        S.On(TEXT("SetGreyWood")).Box(P(411-15*I,65*I,71),P(16,5,320));
        S.Box(P(216,I*65,161),P(462,9,14));
    }
    for(int32 I=-1;I<=1;++I){
        const P Top(155+FMath::Abs(I)*74,125*I,108+I*14);
        S.On(TEXT("SetOldOak")).Box(Top+P(0,0,6),P(11,137,10));
        for(double D:{-1.,1.}){
            S.Box(Top+P(0,62*D,-61),P(10,10,242));
            S.Box(Top+P(0,49*D,-7),P(7,7,39),FRotator(0,0,D*45));
        }
        CastHall::Net(S,Top,I==0);
    }
    S.On(TEXT("SetRope"));
    TArray<P> Coil;
    for(int32 I=0;I<=150;++I){
        const double A=I*UE_DOUBLE_PI/15,Rad=1.5+I*.023;
        Coil.Add(P(-5+Rad*FMath::Cos(A),-26+Rad*FMath::Sin(A),-.64));
    }
    Coil.Add(P(4,-29,-.64)); Coil.Add(P(14,-25,-.64));
    S.Tube(Coil,.34,8);
    S.Tube(TArray<P>{P(-14,24,-.61),P(-1,26,-.5),P(10,24,-.6)},.37,8);
    for(int32 I=-1;I<=1;++I){
        const P At(I*7,26-FMath::Abs(I)*1.35,1);
        S.On(I==0?TEXT("SetWhite"):I<0?TEXT("SetRedLacquer"):TEXT("SetOchre")).Ball(At,P(3.1,2,2));
        S.On(TEXT("SetRope"));
        Hoop(S,At,2,2,.23,FRotator(90,0,0),18);
    }
    S.Beam(P(7,-46,74),P(0,0,0),FLinearColor(.82f,.95f,1.f),2.51f,183,20,true,.45f);
    S.Lamp(P(288,-17,68),FLinearColor(.33f,.74f,.88f),41,357,21);
    S.Lamp(P(98,78,72),FLinearColor(1.f,.74f,.49f),14,237,10,true);
}

namespace CastHall
{
static void Drawer(FSet& S,P At,int32 Number)
{
    S.On(Number%5?TEXT("SetOldOak"):TEXT("SetPine")).Box(At,P(24,20,15));
    const P Label=At-P(12,0,-2);
    S.On(TEXT("SetBronze")).Box(Label,P(1,12,8));
    S.On(TEXT("SetBlankPaper")).Box(Label-P(.56,0,0),P(.14,10,6.4));
    const int32 Masks[]={63,6,91,79,102,109,125,7,127,111};
    const P Segments[]={{0,0,2},{0,1,1},{0,1,-1},{0,0,-2},{0,-1,-1},{0,-1,1},{0,0,0}};
    S.On(TEXT("SetCharcoal"));
    for(int32 I=0;I<2;++I){
        const int32 Bits=Masks[I?Number%10:Number/10];
        for(int32 J=0;J<7;++J) if(Bits & (1<<J)){
            const bool Bar=J%3==0;
            S.Box(Label+P(-.68,4*I-2,0)+Segments[J],P(.12,Bar?2.3:.5,Bar?.5:2.3),FRotator::ZeroRotator,0);
        }
    }
    S.On(TEXT("SetBronze")).Tube(TArray<P>{At+P(-12,-3,-4),At+P(-15,-3,-4),At+P(-15,3,-4),At+P(-12,3,-4)},.74,6);
}
}

// 当铺伙计 · 铁窗底下只留一个递物口。
void BuildPawnshop(FSet& S,int32)
{
    S.Eye=P(-71,-17,25); S.Look=P(177,4,53);
    S.Haze=FLinearColor(.112f,.083f,.043f); S.HazeDensity=.023f;
    S.Ambient=FLinearColor(.93f,.78f,.58f); S.Sky=.22f;
    S.Cloth=TEXT("ClothTax");
    S.Table(TEXT("SetOldOak"),70,114,6);
    S.Tray(TEXT("SetEbony"),TEXT("SetGilt"),TEXT("SetRedLacquer"));
    S.On(TEXT("SetEbony")).Box(P(236,0,40),P(14,351,244));
    S.Box(P(138,0,-83),P(380,340,8));
    S.Box(P(138,0,154),P(380,340,10));
    for(double D:{-1.,1.}) S.On(TEXT("SetPlaid")).Box(P(126,D*155,35),P(383,9,240));
    for(int32 I=0;I<=8;++I)
        S.On(TEXT("SetOldOak")).Box(P(213,0,9+I*17),P(34,247,1.7));
    for(int32 J=0;J<=11;++J)
        S.Box(P(213,-121+J*22,77),P(34,1.8,136));
    for(int32 Row=0;Row<8;++Row) for(int32 Col=0;Col<11;++Col){
        const int32 Number=1+Row*11+Col;
        if(Number==26 || Number==39 || Number==52 || Number==61 || Number==62) continue;
        CastHall::Drawer(S,P(Number%13?208:199,22*Col-110,136.5-Row*17),Number);
    }
    S.On(TEXT("SetOldOak")).Box(P(148,0,-29),P(57,313,100));
    S.On(TEXT("SetRedLacquer")).Box(P(145,0,24),P(72,313,8));
    S.On(TEXT("SetBronze")).Box(P(109,0,25),P(1,313,2));
    S.On(TEXT("SetCounterBaize")).Box(P(142,0,28.2),P(60,66,.4));
    S.On(TEXT("SetIronWork"));
    for(double Z:{60.,113.,143.}) S.Box(P(148,0,Z),P(5,305,4));
    for(int32 I=-10;I<=10;++I){
        const double Low=FMath::Abs(I)<=1?60:28;
        S.On(TEXT("SetIronWork")).Tube(TArray<P>{P(148,I*14,Low),P(148,I*14,150)},1.26,10);
        for(double Z:{60.,113.}) S.On(TEXT("SetBronze")).Disk(P(148,I*14,Z-3),2.39,6,10);
    }
    for(double D:{-1.,1.}){
        S.On(TEXT("SetBronze")).Tube(TArray<P>{P(148,D*28,113),P(141,D*28,113),P(140,D*28,117)},.91);
    }
    S.On(TEXT("SetRope")).Tube(TArray<P>{P(141,28,113),P(137,33,96),P(137,25,89)},.78);
    for(int32 I=0;I<3;++I){
        S.On(I==1?TEXT("SetLead"):TEXT("SetBronze"));
        SceneRivals::Key(S,P(137,25,88),FRotator(-69-19*I,90,0),4.4-I*.6);
    }
    const P Hook(141,-28,113);
    const FRotator Face(90,0,0);
    S.Swing(Hook,P::ForwardVector,6,5.8f,.1f);
    S.On(TEXT("SetGilt"));
    for(int32 I=0;I<10;++I) Hoop(S,Hook-P(0,0,I*2.36),1.66,1.1,.38,FRotator(90,I%2?65:0,0),12);
    const P Watch=Hook-P(0,0,34);
    Hoop(S,Watch+P(0,0,11),2.2,2,.61,Face);
    S.Disk(Watch,10,3,36,Face);
    S.On(TEXT("SetBone")).Disk(Watch-P(3,0,0),8.4,.32,36,Face);
    S.On(TEXT("SetEbony")).Tube(TArray<P>{Watch+P(-3.5,-4,2),Watch-P(3.5,0,0),Watch+P(-3.5,1,7)},.47,6);
    S.Still();
    S.On(TEXT("SetBlankPaper")).Paper(P(131,4,28.6),19,13,-13);
    for(int32 I=0;I<4;++I){
        S.On(TEXT("SetPaper")).Paper(P(-3+I*.61,-26,-.92+.12*I),11,7,11-I*5);
        S.On(TEXT("SetGilt")).Coin(P(-3,24,-1+I*.21));
    }
    S.On(TEXT("SetBronze"));
    SceneRivals::Key(S,P(1,-25,-.16),FRotator(0,158,0),1.36);
    S.On(TEXT("SetCrimson")).Disk(P(5,26,-1),2.83,.57,30);
    S.On(TEXT("SetGilt"));
    Hoop(S,P(5,26,-.03),1.62,1.62,.41);
    S.Beam(P(43,14,68),P(-1,0,0),FLinearColor(1.f,.82f,.58f),2.2f,165,22);
    S.Lamp(P(172,37,78),FLinearColor(1.f,.57f,.25f),8,163,9,true);
    S.Lamp(P(171,-62,118),FLinearColor(.48f,.81f,.67f),12,191,10);
    S.Lamp(P(92,-32,83),FLinearColor(1.f,.75f,.4f),9,155,5,true);
}

namespace CastHall
{
static void GateArms(FSet& S,P Foot,bool Active)
{
    S.On(TEXT("SetLead")).Box(Foot+P(0,0,52),P(78,23,104),FRotator::ZeroRotator,3);
    S.On(TEXT("SetSteel")).Box(Foot+P(0,0,104),P(81,25,6),FRotator::ZeroRotator,2);
    S.On(TEXT("SetDarkGlass")).Box(Foot+P(-40,0,86),P(3,19,20));
    S.On(Active?TEXT("SetColdGlow"):TEXT("SetRedLacquer")).Box(Foot+P(-42,0,86),P(1,13,2));
    S.On(TEXT("SetIronWork")).Box(Foot+P(-22,0,107),P(2,15,1));
    const P Hub=Foot+P(0,-17,85),Axis(0,-.707107,-.707107);
    S.Tube(TArray<P>{Hub-Axis*15,Hub},13,20);
    if(Active) S.Spin(Hub,Axis,28);
    S.On(TEXT("SetBronze")).Tube(TArray<P>{Hub,Hub+Axis*6},12,24);
    for(int32 I=0;I<3;++I){
        const double A=I*2*UE_DOUBLE_PI/3+.35;
        const P Ray=Axis+P(FMath::Cos(A),-.707107*FMath::Sin(A),.707107*FMath::Sin(A));
        S.On(TEXT("SetSteel")).Tube(TArray<P>{Hub+Ray*5,Hub+Ray*36},2.35,12);
        S.On(TEXT("SetEbony")).Tube(TArray<P>{Hub+Ray*29,Hub+Ray*36.3},2.57,12);
        S.On(TEXT("SetOchre")).Tube(TArray<P>{Hub+Ray*31,Hub+Ray*33},2.68,12);
    }
    if(Active) S.Still();
}
}

// 验票员 · 大钟停在十点零八分。
void BuildTurnstile(FSet& S,int32)
{
    S.Eye=P(-158,49,106); S.Look=P(291,-12,9);
    S.Haze=FLinearColor(.085f,.127f,.153f); S.HazeDensity=.035f;
    S.Ambient=FLinearColor(.65f,.8f,1.f); S.Sky=.31f;
    S.Cloth=TEXT("ClothShop");
    S.Table(TEXT("SetSlate"),72,139,6);
    S.Tray(TEXT("SetLead"),TEXT("SetWhite"),TEXT("SetSteel"));
    S.On(TEXT("SetSlate")).Box(P(290,0,-85),P(960,840,11));
    for(int32 I=0;I<10;++I) for(int32 J=-5;J<=5;++J)
        S.On((I+J)%2?TEXT("SetMarble"):TEXT("SetLimestone")).Box(P(55+I*70,J*70,-79.5),P(69.3,69.3,1));
    S.On(TEXT("SetFogWall")).Box(P(701,0,151),P(8,850,495));
    for(int32 I=0;I<4;++I){
        const double X=204+I*138.;
        S.On(TEXT("SetPlaster")).Arch(P(X,0,-79),409,178,25,48,23);
        S.On(TEXT("SetLead")).Box(P(X,0,159),P(11,415,9));
        for(double D:{-1.,1.}){
            S.On(TEXT("SetColdGlow")).Box(P(X,D*146,153),P(7,80,3));
            S.On(TEXT("SetRainPane")).Box(P(X,D*237,75),P(139,6,309));
        }
    }
    for(int32 I=-2;I<=2;++I) CastHall::GateArms(S,P(264,34+I*84,-79),I==0);
    const P Dial(342,-12,79);
    const FRotator Face(90,0,0);
    S.On(TEXT("SetIronWork"));
    for(double D:{-1.,1.}) S.Box(Dial+P(0,D*22,57),P(5,4,51));
    S.Disk(Dial+P(7,0,0),45,14,72,Face);
    S.On(TEXT("SetWhite")).Disk(Dial-P(7,0,0),41,1,72,Face);
    S.On(TEXT("SetBronze"));
    Hoop(S,Dial-P(8,0,0),42,42,1.8,Face,72);
    S.On(TEXT("SetEbony"));
    for(int32 J=0;J<60;++J){
        const double A=J*UE_DOUBLE_PI/30;
        const P Ray(0,FMath::Sin(A),FMath::Cos(A));
        S.Box(Dial-P(8.3,0,0)+Ray*(J%5?37:34),P(.7,J%5?.74:2.6,J%5?3:9),FRotator(0,0,J*6));
    }
    S.Taper(TArray<P>{Dial+P(-9,4,-3),Dial+P(-9,-20,14)},2.56,.92,8);
    S.Taper(TArray<P>{Dial+P(-10,-5,-5),Dial+P(-10,24,22)},1.82,.68,8);
    S.On(TEXT("SetRedLacquer")).Disk(Dial-P(10,0,0),3.5,2,24,Face);
    const P2 Corner[]={{-1,-1},{2,-1},{-1,2}};
    for(int32 I=0;I<60;++I){
        const double A=I*2.4;
        S.On(I%4?TEXT("SetBlankPaper"):TEXT("SetOchre")).Slab(
            P(236+I*1.44*FMath::Cos(A),I*2.8*FMath::Sin(A),-78.94),Corner,.08,FRotator(0,I*41,0),0);
        if(I<7) S.Slab(P(I*3-9,26+3*FMath::Sin(A),-.97),Corner,.09,FRotator(0,I*41,0),0);
    }
    const P2 Ticket[]={{-6,-3},{6,-3},{6,1},{4,3},{-6,3}};
    for(int32 I=0;I<3;++I)
        S.On(TEXT("SetPaper")).Slab(P(I-3,-26,-1+.11*I),Ticket,.1,FRotator(0,13-I*10,0));
    S.On(TEXT("SetRedLacquer")).Disk(P(1,-26,-.67),1.14,.04,16);
    S.Beam(P(-8,5,88),P(0,0,0),FLinearColor(.81f,.91f,1.f),2.62f,177,19);
    S.Lamp(P(242,-101,108),FLinearColor(.52f,.79f,1.f),48,367,16,true);
    S.Lamp(P(177,117,43),FLinearColor(.97f,.73f,.43f),23,286,12);
    S.Lamp(P(502,42,86),FLinearColor(.47f,.8f,1.f),59,426,19,true);
}
}
