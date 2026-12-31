#include "SceneRivals.h"

namespace DiceTable::SceneRivals2
{
using P=FVector;
using P2=FVector2D;
using SceneRivals::Hoop;
static const FRotator Front(90,0,0);

static void Interior(FSet& S,double Width)
{
    S.Haze=FLinearColor(.062f,.082f,.074f); S.HazeDensity=.026f;
    S.Ambient=FLinearColor(.71f,.82f,.77f); S.Sky=.24f;
    S.On(TEXT("SetEbony")).Box(P(160,0,-84),P(720,Width*2,10));
    S.Box(P(160,0,201),P(720,Width*2,9));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPlaster")).Box(P(180,D*Width,58),P(704,8,278));
        S.On(TEXT("SetOldOak")).Box(P(180,D*(Width-5),-30),P(704,6,100));
        S.Box(P(180,D*(Width-8),20),P(704,7,5));
    }
    S.On(TEXT("SetFogWall")).Box(P(520,0,72),P(8,Width*2,320));
}

static void Shade(FSet& S,P Top)
{
    const P2 Glass[]={{0,-4},{6,-5},{13,-12},{15,-18},{16,-18},{16,-15},{12,-7},{6,-2},{0,-2}};
    S.On(TEXT("SetGreenGlass")).Lathe(Top,Glass);
    S.On(TEXT("SetBronze")).Disk(Top-P(0,0,3),5,6);
    Hoop(S,Top-P(0,0,17),15.7,15.7,.74);
    S.On(TEXT("SetBlackCloth")).Tube(TArray<P>{Top,Top+P(0,0,156)},.64);
    S.On(TEXT("SetWarmGlow")).Ball(Top-P(0,0,16),P(4,4,5));
    S.Lamp(Top-P(0,0,24),FLinearColor(.82f,1.f,.62f),9,176,5,false,.027f,.64f);
}

// Punched grave tags and mismatched keys in the keeper's lodge.
void Lodge(FSet& S)
{
    Interior(S,125);
    S.Eye=P(-85,11,14); S.Look=P(154,-4,41);
    S.Table(TEXT("SetEbony"),65,119,4);
    S.Tray(TEXT("SetLead"),TEXT("SetBronze"),TEXT("SetGreenGlass"));
    S.On(TEXT("SetBrick")).Box(P(214,0,61),P(17,265,310));
    S.On(TEXT("SetOldOak")).Box(P(182,0,42),P(48,178,116),FRotator::ZeroRotator,2);
    S.On(TEXT("SetEbony")).Box(P(157,0,44),P(5,164,97));
    for(double Z:{-7.,95.}) S.Box(P(152,0,Z),P(13,184,8));
    for(int32 I=-4;I<=4;++I){
        const double Y=I*18.;
        S.On(TEXT("SetOldOak")).Box(P(153,Y-9,45),P(6,1.67,97));
        for(int32 J=0;J<3;++J){
            const double Z=84-J*33.;
            S.On(TEXT("SetBronze"));
            S.Tube(TArray<P>{P(156,Y,Z),P(148,Y,Z),P(146,Y,Z+3)},.81,8);
            if((I==2 && J==0) || (I==-1 && J==2)) continue;
            const bool Loose=I==0 && J==1;
            if(Loose) S.Swing(P(147,Y,Z),P(1,0,0),5.4f,6.2f);
            if((J+I+6)%3==0 || Loose){
                S.On(Loose?TEXT("SetGilt"):TEXT("SetLead"));
                SceneRivals::Key(S,P(148,Y,Z-2),FRotator(-90,0,0),Loose?3.93:3.31);
            }else{
                Hoop(S,P(149,Y,Z-3),4,3,.46,Front,16);
                S.On(J==1?TEXT("SetBone"):TEXT("SetBlankPaper"));
                S.Box(P(149,Y,Z-13),P(.75,8,15),FRotator(0,0,3*I));
                S.On(TEXT("SetIronWork")).Disk(P(148.7,Y,Z-7),1.15,.38,10,Front);
                for(int32 K=0;K<1+(I+J+6)%3;++K) S.Box(P(148.6,Y-2+2*K,Z-17),P(.24,.68,3));
            }
            if(Loose) S.Still();
        }
    }
    S.On(TEXT("SetOldOak")).Box(P(131,0,-8),P(56,255,12));
    for(int32 I=0;I<5;++I){
        S.On(I%2?TEXT("SetCrimson"):TEXT("Leather")).Box(P(133,-62+I,1+6*I),P(22,36,6),FRotator(0,I-5,0));
        S.On(TEXT("SetPaper")).Box(P(132,-62+I,1+6*I),P(22,34,4.8),FRotator(0,I-5,0));
    }
    Shade(S,P(117,33,72));
    S.Beam(P(17,-31,67),P(0,0,0),FLinearColor(.85f,1.f,.77f),1.94f,150,20,true,.32f);
    S.Lamp(P(109,-42,39),FLinearColor(1.f,.63f,.32f),8,169,4,true);
}

// The tower receives sealed bills through the pressure lines.
void Dispatch(FSet& S)
{
    Interior(S,109);
    S.Eye=P(-80,-13,13); S.Look=P(186,7,33);
    S.Table(TEXT("SetSlate"),71,128,5);
    S.Tray(TEXT("SetIronWork"),TEXT("SetCopper"),TEXT("SetLead"));
    S.On(TEXT("SetPlaster")).Box(P(252,0,57),P(17,224,281));
    for(int32 I=-3;I<=3;++I){
        const double Y=I*26.;
        S.On(I%2?TEXT("SetCopper"):TEXT("SetLead"));
        S.Tube(TArray<P>{P(206,Y,-77),P(206,Y,87),P(210,Y,98),P(222,Y,107),P(247,Y,108)},8.7,20);
        for(double Z:{-6.,22.,69.,84.}){
            S.On(TEXT("SetIronWork")).Disk(P(206,Y,Z),10.68,3.4,20);
            S.On(TEXT("SetBronze")).Disk(P(206,Y,Z+1.2),10.84,1,20);
        }
        if(FMath::Abs(I)>=2){
            S.On(TEXT("SetGreenGlass")).Disk(P(206,Y,25),9.21,43,24);
            S.On(TEXT("SetLead")).Disk(P(206,Y,24),9.83,I==2?21:8,24);
            S.On(TEXT("SetBlankPaper")).Box(P(196.6,Y,53),P(.74,10,9));
        }
    }
    const P Gauge(169,-4,43);
    S.On(TEXT("SetIronWork")).Disk(Gauge+P(37,0,0),35,40,56,Front);
    S.On(TEXT("SetBlankPaper")).Disk(Gauge-P(2,0,0),30,1.7,56,Front);
    S.On(TEXT("SetCopper"));
    Hoop(S,Gauge-P(4,0,0),31,31,2.5,Front,64);
    for(int32 I=-12;I<=12;++I){
        const double A=I*PI/16;
        const P Ray(0,FMath::Sin(A),FMath::Cos(A));
        S.On(I>8?TEXT("SetRedLacquer"):TEXT("SetIronWork"));
        S.Tube(TArray<P>{Gauge+Ray*27-P(4,0,0),Gauge+Ray*(I%4?24:20)-P(4,0,0)},I%4?.37:.82,6);
    }
    S.Swing(Gauge,P(1,0,0),2.8f,4.8f);
    S.On(TEXT("SetRedLacquer")).Taper(TArray<P>{Gauge+P(-5,-8,-4),Gauge+P(-5,0,0),Gauge+P(-5,23,11)},2.54,.18);
    S.On(TEXT("SetBronze")).Disk(Gauge-P(4,0,0),4,4,24,Front);
    S.Still();
    Shade(S,P(132,-53,77));
    S.Beam(P(38,23,72),P(-1,-1,0),FLinearColor(.76f,.91f,1.f),2.38f,174,18);
    S.Lamp(P(134,48,28),FLinearColor(.31f,.82f,.61f),10,188,7,true);
    S.Lamp(P(219,0,73),FLinearColor(1.f,.64f,.31f),18,218,9);
}

// Paper from the ticket press is still caught under the platen.
void Press(FSet& S)
{
    Interior(S,159);
    S.Eye=P(-78,13,11); S.Look=P(188,-4,34);
    S.Table(TEXT("Leather"),66,114,5);
    S.Tray(TEXT("SetEbony"),TEXT("SetLead"),TEXT("SetCopper"));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetOldOak")).Box(P(285,D*94,36),P(46,133,210));
        for(int32 I=0;I<6;++I){
            S.On(TEXT("SetEbony")).Box(P(247,D*94,I*24-9),P(48,133,3));
            for(int32 J=0;J<5;++J){
                const int32 Count=1+S.R.RandRange(0,2);
                for(int32 K=0;K<Count;++K){
                    const P At(243+S.R.FRandRange(-4.f,4.f),D*94+J*25-50,I*24+K*6-4);
                    S.On(J%2?TEXT("SetPaper"):TEXT("SetBlankPaper")).Box(At,P(32,21,5.8),FRotator(0,J-3,0));
                    S.On(TEXT("SetRope")).Box(At-P(16,0,0),P(2.31,1.54,6.1));
                }
            }
        }
        S.On(TEXT("SetIronWork")).Disk(P(178,D*44,-79),6,159);
        for(double Z:{2.,65.}) S.On(TEXT("SetCopper")).Disk(P(178,D*44,Z),8,11);
    }
    S.On(TEXT("SetOldOak")).Box(P(178,0,-9),P(91,128,20));
    S.On(TEXT("SetIronWork")).Box(P(178,0,67),P(22,108,12));
    S.Box(P(178,0,19),P(52,77,9));
    S.On(TEXT("SetBronze")).Disk(P(178,0,23),9,65,32);
    TArray<P> Screw;
    for(int32 I=0;I<=240;++I)
        Screw.Add(P(178+9*FMath::Cos(I*PI/12),9*FMath::Sin(I*PI/12),24+I*.156));
    S.On(TEXT("SetLead")).Tube(Screw,1.31,8);
    S.On(TEXT("SetOldOak")).Box(P(178,0,82),P(5,127,5),FRotator(0,-11,0));
    S.On(TEXT("SetPaper")).Box(P(173,0,7.74),P(57,68,13.5));
    for(int32 I=-1;I<=1;++I){
        const P Pivot(146,I*20,14);
        if(I==0) S.Swing(Pivot,P(0,1,0),3.2f,6.7f);
        S.On(I==0?TEXT("SetBlankPaper"):TEXT("SetPaper"));
        S.Sheet(Pivot-P(11,0,0),22,18,[](double U,double V){return .44*V+.59*FMath::Sin((.5-U)*PI);},FRotator::ZeroRotator,12);
        S.Sheet(Pivot-P(22,0,17.27),35,18,[](double U,double V){return (2.63+V*V)*FMath::Sin((.5-U)*5.);},FRotator(90,0,0),16);
        if(I==0) S.Still();
    }
    Shade(S,P(125,63,62));
    S.Beam(P(33,-32,62),P(-2,1,0),FLinearColor(1.f,.85f,.59f),2.01f,158,19);
    S.Lamp(P(130,-32,46),FLinearColor(1.f,.57f,.26f),8,163,4,true);
}

void Tribunal(FSet& S)
{
    Interior(S,225);
    S.Eye=P(-87,-6,13); S.Look=P(225,6,35);
    S.Table(TEXT("SetIronWork"),80,151,6);
    S.Tray(TEXT("SetEbony"),TEXT("SetGilt"),TEXT("SetLead"));
    S.On(TEXT("SetMarble")).Stairs(P(164,0,-79),371,8,14,10);
    S.Box(P(362,0,-39),P(116,371,80));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPlaster")).Arch(P(350,D*66,0),109,86,18,39);
        S.On(TEXT("SetEbony")).Box(P(368,D*66,59),P(9,113,135));
        for(int32 I=-1;I<=1;I+=2){
            S.On(TEXT("SetOldOak")).Box(P(362,D*66+I*26,58),P(6,48,119));
            S.On(TEXT("SetLead")).Box(P(358,D*66+I*26,57),P(3,39,102));
            S.On(TEXT("SetEbony")).Box(P(356,D*66+I*26,57),P(3,36,99));
        }
        S.On(TEXT("SetBronze")).Disk(P(354,D*66,71),13,4,32,Front);
        Hoop(S,P(347,D*66,61),10,9,1.64,Front);
        for(int32 I=0;I<4;++I){
            const double X=154+I*58.;
            S.On(TEXT("SetPlaster")).Box(P(X,D*104,49),P(19,23,239));
            S.On(TEXT("SetLead")).Box(P(X,D*104,73),P(24,28,8));
            S.On(TEXT("SetEbony")).Box(P(X,D*104,98),P(28,31,7));
        }
        Shade(S,P(181,D*69,81));
        S.Lamp(P(265,D*47,68),D<0?FLinearColor(.41f,.67f,1.f):FLinearColor(1.f,.62f,.31f),13,262,9);
    }
    S.Swing(P(208,0,197),P(1,0,0),1.7f,8.5f);
    S.On(TEXT("SetBronze")).Tube(TArray<P>{P(208,0,199),P(208,0,108)},1.1);
    SceneRivals::Key(S,P(208,0,101),FRotator(-90,0,0),6.2);
    S.Still();
    S.Beam(P(22,-41,76),P(0,2,0),FLinearColor(.88f,.94f,.77f),2.46f,171,19);
    S.Lamp(P(90,0,54),FLinearColor(.92f,.75f,.52f),10,206,6,true);
}
}
