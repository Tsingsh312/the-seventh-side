#include "SceneRivals.h"

namespace DiceTable::SceneRivals1
{
using P=FVector;
using P2=FVector2D;
using SceneRivals::Hoop;

static void Dusk(FSet& S)
{
    S.bOutdoor=true;
    S.Haze=FLinearColor(.19f,.105f,.063f); S.HazeDensity=.019f;
    S.Ambient=FLinearColor(1.f,.81f,.67f); S.Sky=.32f;
    S.On(TEXT("SetDusk")).Box(P(690,0,112),P(10,1400,630));
    S.On(TEXT("SetAsh"));
    for(int32 I=0;I<16;++I){
        const double W=S.R.FRandRange(.15f,.58f);
        S.Ball(P(S.R.FRandRange(-14.f,14.f),S.R.FRandRange(-34.f,-29.f),-.98),P(W,W*.61,W*.56),FRotator::ZeroRotator,8);
    }
}

static void Column(FSet& S,P Foot,double Scale)
{
    S.Pose=FTransform(FQuat::Identity,Foot,P(Scale));
    const P2 Drum[]={{0,0},{22,0},{22,8},{18,12},{20,15},{18,19},{15,21},{12.7,162},{16.5,165},{16,170},{22,179},{22,184},{0,184}};
    S.On(TEXT("SetSootStone")).Lathe(P::ZeroVector,Drum,16);
    S.On(TEXT("SetLimestone"));
    for(double Z:{14.,31.,154.,168.}){
        const double Rad=Z<20?20.:Z<40?15.:Z<160?13.:16.;
        Hoop(S,P(0,0,Z),Rad,Rad,1.7);
    }
    S.Box(P(0,0,186),P(49,49,9));
    S.Pose=FTransform::Identity;
}

static void TornStandard(FSet& S,P Top,double D,const TCHAR* Dye)
{
    S.Swing(Top,P(0,1,0),2.4f,8.5f,D>0?.3f:.06f);
    S.On(Dye);
    for(int32 I=0;I<7;++I){
        const double L=72+8*FMath::Sin(2.1*I)+I*4;
        S.Sheet(Top+P(0,(I-3)*5,-L*.5),L,5.06,[=](double U,double V){
            const double T=.5-U;
            return 3.4*FMath::Sin((I+V)*1.52)+T*T*(4+2*FMath::Cos(I+V));
        },FRotator(90,0,0),10);
    }
    S.Still();
}

// The last burning lamp below a sheared portcullis.
void Gate(FSet& S)
{
    Dusk(S);
    S.Eye=P(-76,-10,13); S.Look=P(184,4,32);
    S.Table(TEXT("SetOldOak"),68,124,6);
    S.Tray(TEXT("SetIronWork"),TEXT("SetCopper"),TEXT("SetBronze"));
    S.On(TEXT("SetSootStone")).Box(P(150,0,-83),P(620,530,8));
    for(double D:{-1.,1.}){
        Column(S,P(133,D*88,-79),1.09);
        S.On(TEXT("SetLimestone"));
        for(int32 I=0;I<9;++I)
            S.Box(P(232,D*(141+I%2*7),-68+23*I),P(57,129,22.4),FRotator(0,I%3-1,0),1.9);
        S.On(TEXT("SetCharcoal")).Box(P(179,D*58,46),P(14,15,250));
        S.Box(P(179,D*43,96),P(12,54,12),FRotator(0,0,D*43));
    }
    S.On(TEXT("SetOldOak")).Box(P(179,0,115),P(19,164,17));
    S.On(TEXT("SetIronWork"));
    for(int32 I=-5;I<=5;++I){
        const double Bottom=39+(5-FMath::Abs(I))*9+5*FMath::Sin(5.*I);
        S.Box(P(237,I*13,Bottom+56),P(5,4.8,112));
        S.Taper(TArray<P>{P(237,I*13,Bottom+4),P(237,I*13,Bottom),P(237,I*13,Bottom-13)},5,.12,4);
    }
    S.Box(P(233,0,97),P(6,164,7));
    S.Swing(P(179,3,109),P(1,0,0),3.1f,6.9f);
    for(int32 I=0;I<5;++I)
        Hoop(S,P(179,3,104-I*7.6),5.2,2.9,.82,FRotator(90,I%2?74:0,0),16);
    SceneRivals::Lantern(S,P(179,3,3),6.62);
    S.Still();
    S.Beam(P(29,-34,71),P(0,2,0),FLinearColor(1.f,.71f,.44f),2.35f,169,19,true,.32f);
    S.Lamp(P(155,-4,31),FLinearColor(1.f,.41f,.12f),14,250,8,false,.06f);
    S.Lamp(P(204,88,51),FLinearColor(1.f,.56f,.28f),27,390,12,true);
}

// A diving line still runs over the drum at low tide.
void Quay(FSet& S)
{
    Dusk(S);
    S.Eye=P(-73,14,14); S.Look=P(177,-8,30);
    S.Table(TEXT("SetGreyWood"),70,138,7);
    S.Tray(TEXT("SetOldOak"),TEXT("SetLead"),TEXT("SetRust"));
    S.On(TEXT("SetDarkGlass")).Box(P(335,0,-128),P(680,1100,8));
    S.On(TEXT("SetGreyWood"));
    for(int32 I=0;I<17;++I) S.Box(P(-44+I*17,0,-84),P(16.6,337-I%5*3,10),FRotator(0,.24*(I%3),0));
    for(int32 I=0;I<7;++I){
        const double Y=I*62.-184,Top=11+18*FMath::Sin(I*3.62);
        S.On(TEXT("SetOldOak")).Disk(P(306,Y,-132),10,132+Top,14);
        S.On(TEXT("SetRope"));
        for(int32 K=0;K<4;++K) Hoop(S,P(306,Y,Top-5-K*2.04),10.4,10.4,1.2);
        if(I<6) S.Tube(TArray<P>{P(306,Y,Top-8),P(302,Y+31,Top-36),P(306,Y+62,3+18*FMath::Sin((I+1)*3.62))},1.72);
    }
    const FRotator Axle(0,0,90);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetOldOak"));
        S.Box(P(180,D*55,10),P(22,19,180));
        S.Box(P(141,D*55,-23),P(14,17,138),FRotator(-34,0,0));
        S.On(TEXT("SetRust")).Disk(P(180,D*43-3,36),33,6,40,Axle);
        S.On(TEXT("SetBronze"));
        Hoop(S,P(180,D*46,36),30,30,1.4,Axle);
    }
    S.On(TEXT("SetIronWork")).Disk(P(180,-72,36),7,144,24,Axle);
    S.Disk(P(180,-41,36),19,82,36,Axle);
    S.On(TEXT("SetRope"));
    TArray<P> Cable;
    for(int32 I=0;I<=560;++I){
        const double A=I*PI/14;
        Cable.Add(P(180-21*FMath::Cos(A),-38+I*.135,36+21*FMath::Sin(A)));
    }
    Cable.Append({P(159,39,65),P(156,39,102),P(130,39,151)});
    S.Tube(Cable,2.03,8);
    S.On(TEXT("SetOldOak")).Box(P(173,0,101),P(23,197,12));
    S.Swing(P(168,-73,101),P(1,0,0),3.8f,7.7f);
    S.On(TEXT("SetRope")).Tube(TArray<P>{P(168,-73,101),P(168,-73,61)},2.1);
    S.On(TEXT("SetRust"));
    Hoop(S,P(168,-73,55),7,6,2,FRotator(90,0,0));
    S.Taper(TArray<P>{P(168,-73,50),P(168,-73,39),P(168,-81,28),P(168,-81,20),P(168,-76,15),P(168,-66,15),P(168,-61,22),P(168,-62,30)},4.7,.19);
    S.Still();
    S.Beam(P(14,39,76),P(0,-2,0),FLinearColor(1.f,.79f,.56f),2.44f,180,18);
    S.Lamp(P(124,-83,49),FLinearColor(.42f,.69f,.91f),15,302,11);
    S.Lamp(P(200,91,84),FLinearColor(1.f,.46f,.18f),36,400,12,true);
}

// The last wedge is missing from the wall dial.
void Sundial(FSet& S)
{
    Dusk(S);
    S.Eye=P(-79,-18,12); S.Look=P(196,1,35);
    S.Table(TEXT("SetSootStone"),72,122,6);
    S.Tray(TEXT("SetBronze"),TEXT("SetGilt"),TEXT("SetOldOak"));
    S.On(TEXT("SetBrick")).Box(P(90,0,-84),P(600,560,10));
    for(double D:{-1.,1.}){
        Column(S,P(206,D*89,-79),1.08);
        Column(S,P(375,D*115,-79),1.45);
    }
    S.On(TEXT("SetCharcoal")).Box(P(190,0,105),P(16,260,12));
    TornStandard(S,P(190,-73,103),-1,TEXT("SetOchre"));
    S.On(TEXT("SetSootStone")).Box(P(222,-3,1),P(23,131,178));
    const FRotator Front(90,0,0);
    const P Hub(211,0,41);
    S.On(TEXT("SetCharcoal")).Disk(Hub,59,3,64,Front);
    S.On(TEXT("SetBronze"));
    Hoop(S,Hub-P(3,0,0),58,58,2,Front,72);
    for(int32 I=0;I<24;++I){
        if(I==4 || I==5) continue;
        const double A=I*PI/12;
        const P Radial(0,FMath::Sin(A),FMath::Cos(A));
        S.On(I%2?TEXT("SetLimestone"):TEXT("SetSootStone"));
        const P2 Wedge[]={{-18,-2},{-18,2},{18,6.42},{18,-6.42}};
        S.Slab(Hub+Radial*35-P(2,0,0),Wedge,3.8,FRotator(90-I*15,90,90),.28);
        S.On(TEXT("SetGilt")).Tube(TArray<P>{Hub+Radial*43-P(6,0,0),Hub+Radial*51-P(6,0,0)},.65,6);
    }
    S.On(TEXT("SetBronze")).Disk(Hub,17,7,48,Front);
    S.On(TEXT("SetGilt")).Ball(Hub-P(8,0,0),P(6,10,10));
    const P2 Vane[]={{-31,-6},{14,-6},{14,22}};
    S.On(TEXT("SetCopper")).Slab(Hub+P(-21,0,-3),Vane,3.6,FRotator(0,-28,-90),.41);
    S.Beam(P(44,-18,68),P(-2,0,0),FLinearColor(1.f,.68f,.39f),2.33f,164,19);
    S.Lamp(P(121,93,30),FLinearColor(1.f,.52f,.21f),29,349,9,true);
    S.Lamp(P(126,-71,87),FLinearColor(.48f,.52f,.78f),13,300,16);
}

void Gallery(FSet& S)
{
    Dusk(S);
    S.Eye=P(-85,4,12); S.Look=P(199,-3,34);
    S.Table(TEXT("SetBasalt"),77,144,8);
    S.Tray(TEXT("SetRedLacquer"),TEXT("SetCopper"),TEXT("SetGilt"));
    S.On(TEXT("SetSootStone")).Box(P(141,0,-84),P(540,670,10));
    S.Stairs(P(167,0,-79),345,9,19,7);
    S.Box(P(391,0,-47),P(182,352,62));
    for(double D:{-1.,1.}){
        for(int32 I=0;I<3;++I) Column(S,P(176+I*107,D*(87+I*22),I==0?-79:-16),1.23);
        S.On(TEXT("SetCharcoal")).Box(P(217,D*104,115),P(19,157,19),FRotator(0,0,-D*9));
        TornStandard(S,P(217,D*71,108),D,D<0?TEXT("SetCrimson"):TEXT("SetIndigo"));
        S.On(TEXT("SetBronze"));
        const P2 Basin[]={{0,8},{16,8},{22,19},{24,19},{24,17},{15,4},{8,2},{8,0},{0,0}};
        TArray<P2> Bowl;
        for(int32 K=UE_ARRAY_COUNT(Basin)-1;K>=0;--K) Bowl.Add(Basin[K]);
        S.Lathe(P(304,D*68,-16),Bowl);
        for(int32 K=0;K<17;++K)
            S.On(K%3?TEXT("SetEmber"):TEXT("SetCharcoal")).Ball(P(304+13*FMath::Cos(K*2.),D*68+13*FMath::Sin(K*2.),1+K%4),P(6,5,4),FRotator::ZeroRotator,10);
        S.Lamp(P(266,D*86,12),FLinearColor(1.f,.31f,.08f),17,222,8,false,.09f);
    }
    // The canopy has fallen between the two rows of pillars.
    S.On(TEXT("SetRope"));
    for(int32 I=0;I<3;++I){
        TArray<P> Sag;
        for(int32 K=-18;K<=18;++K) Sag.Add(P(225+I*4,K*6,74+I*8+.104*K*K));
        S.Tube(Sag,1.26,8);
    }
    S.On(TEXT("SetBronze"));
    for(int32 I=-3;I<=3;++I)
        S.Taper(TArray<P>{P(225,I*12,75+.42*I*I),P(225,I*12,56+5*FMath::Abs(I))},3.38,.2,5);
    S.Beam(P(32,27,73),P(0,0,0),FLinearColor(.95f,.78f,.68f),2.18f,171,18);
    S.Lamp(P(84,-59,41),FLinearColor(1.f,.50f,.21f),12,235,7,true);
    S.Lamp(P(94,64,47),FLinearColor(.36f,.53f,1.f),13,248,8,true);
}
}
