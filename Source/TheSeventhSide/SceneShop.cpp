#include "Scenery.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

static void ShopParcels(FSet& S,P Shelf,double Yaw)
{
    S.Pose=FTransform(FRotator(0,Yaw,0),Shelf);
    S.On(TEXT("SetBlankPaper")).Box(P(0,0,3.5),P(14,10,7),FRotator::ZeroRotator,.65);
    S.On(TEXT("SetRope"));
    for(int32 I=0;I<2;++I){
        const P Across=I?P(6.99,0,0):P(0,5,0);
        const P High(0,0,6.99);
        S.Tube(TArray<P>{-Across*.94,-Across+P(0,0,.4),High-Across-P(0,0,.4),
            High-Across*.94,High+Across*.94,High+Across-P(0,0,.4),Across+P(0,0,.4),Across*.94},.16,8,true);
    }
    for(double Side:{-1.,1.}) S.Tube(TArray<P>{{0,0,7.1},P(Side*1.8,-.9,7.4),P(Side*2.45,0,7.7),
        P(Side*1.7,.57,7.6),P(0,0,7.25),P(-Side*2.9,1.36,7.13)},.18,8);
    S.On(TEXT("SetRope")).Tube(TArray<P>{{0,0,7.2},{2,5,7.1},{2.1,5.24,4.9}},.09,6);
    S.On(TEXT("SetOchre")).Box(P(2,5.2,3.7),P(2.28,.12,3.64),FRotator(0,0,0));
    S.On(TEXT("SetBronze")).Disk(P(2,5.27,4.96),.24,.09,10,FRotator(0,0,90));
    S.Pose=FTransform::Identity;
}

static void ShopCounter(FSet& S)
{
    // The front of the runner stays clear for the projected prices.
    S.On(TEXT("SetOldOak")).Box(P(-17,-58,27.5),P(119,52,6));
    S.On(TEXT("SetEbony")).Box(P(-17,-58,-22),P(113,48,93));
    S.On(TEXT("SetBronze")).Box(P(-17,-31.97,29),P(118,.14,.48));
    S.On(TEXT("SetCounterBaize")).Box(P(-17,-51,30.71),P(54,37,.42));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetOchre")).Box(P(-17+Side*26,-51,30.94),P(.12,36,.06));
        S.On(TEXT("SetCounterBaize")).Sheet(P(-17+Side*26.62,-51,30.97),1.18,36,
            [](double U,double V){return .08*FMath::Sin(42*V)+.18*U*U;},FRotator::ZeroRotator,16);
    }
    const P2 Pad[]={{0,0},{4.54,0},{4.76,.17},{4.76,.31},{4.52,.48},{0,.48}};
    for(int32 I=0;I<3;++I){
        const P Base=S.Goods[I]-P(0,0,3.08);
        S.On(TEXT("SetBronze")).Lathe(Base,Pad,44);
        S.On(TEXT("SetBlackCloth")).Disk(Base+P(0,0,.48),4.53,.15,44);
    }
    const P Case=S.Goods[3]-P(0,0,3.08);
    S.On(TEXT("SetEbony")).Box(Case+P(0,0,.24),P(10.6,10.6,.48));
    S.On(TEXT("SetCrimson")).Box(Case+P(0,0,.49),P(9.7,9.7,.18));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetOldOak")).Box(Case+P(Side*5,0,.73),P(.6,10.6,1));
        S.Box(Case+P(0,Side*5,.73),P(9.4,.6,1));
        S.On(TEXT("SetBronze")).Box(Case+P(Side*5,5,.78),P(.77,.76,1.13));
    }
    S.On(TEXT("SetBronze")).Box(Case+P(0,5.34,.61),P(1.68,.21,.92));

    // Deep cubbies, bottles and bundles waiting to be collected.
    S.On(TEXT("SetEbony")).Box(P(-17,-95,50),P(178,5,153));
    for(int32 I=-4;I<=4;++I) S.On(TEXT("SetOldOak")).Box(P(-17+21*I,-85,53),P(1.7,18,108));
    for(int32 Row=0;Row<4;++Row){
        const double Z=31+Row*21;
        S.On(TEXT("SetOldOak")).Box(P(-17,-85,Z-1),P(172,20,2));
        for(int32 Col=0;Col<8;++Col){
            const double X=-90.5+Col*21;
            if((Col+Row)%3==1){
                ShopParcels(S,P(X,-83,Z),S.R.FRandRange(-9,9));
            }else if((Col+Row)%3==2){
                const P2 Bottle[]={{0,0},{1.94,0},{2.35,.6},{2.35,7.4},{2,8.4},{1.15,9.3},{1.11,12},{0,12}};
                for(int32 K=-1;K<=1;++K){
                    const P BottleAt(X+K*5.9,-84+K,Z);
                    S.On(K?TEXT("SetGreenGlass"):TEXT("SetDarkGlass")).Lathe(BottleAt,Bottle,16);
                    S.On(TEXT("SetBronze")).Disk(BottleAt+P(0,0,11),1.32,1.47,14);
                }
            }else{
                for(int32 K=0;K<2;++K){
                    const P Drawer(X,-83+S.R.FRandRange(0,2),Z+4.6+K*9.3);
                    S.On(TEXT("SetGreyWood")).Box(Drawer,P(19,16,9));
                    S.On(TEXT("SetBronze")).Box(Drawer+P(0,8,0),P(8,.48,3.6));
                    S.On(TEXT("SetEbony")).Box(Drawer+P(0,8.25,0),P(6.95,.12,2.54));
                    S.On(TEXT("SetBronze")).Ball(Drawer+P(0,8.64,-.34),P(1.05,.85,.85),FRotator::ZeroRotator,12);
                }
            }
        }
    }
    ShopParcels(S,P(-54,-56,30.5),12);
    ShopParcels(S,P(23,-57,30.5),-8);

    // Keep the shade and scale behind the falling cloth (Y >= -61).
    const P Foot(-44,-68,30.5);
    const P2 Stem[]={{0,0},{5,0},{5,.8},{3,1.4},{1,2.2},{.62,3},{.62,9},{1,10.5},{0,10.5}};
    S.On(TEXT("SetBronze")).Lathe(Foot,Stem,28);
    for(double Side:{-1.,1.}) S.Tube(TArray<P>{Foot+P(0,0,8),Foot+P(Side*4.5,0,9),
        Foot+P(Side*6.8,0,11),Foot+P(Side*6.8,0,13),Foot+P(Side*5,0,14)},.33);
    const P2 Shade[]={{0,5.4},{2,5},{5.6,.3},{6.1,0},{6.1,.7},{3,5.8},{1,6.7},{0,6.7}};
    S.On(TEXT("SetGreenGlass")).Lathe(Foot+P(0,0,12.5),Shade,44);
    S.On(TEXT("SetWarmGlow")).Ball(Foot+P(0,0,12.4),P(2.8,2.8,2.4));
    S.Swing(Foot+P(4,0,14),P(0,1,0),3.f,6.8f);
    S.On(TEXT("SetBronze")).Tube(TArray<P>{Foot+P(4,0,14),Foot+P(4,0,6)},.12,6);
    S.Ball(Foot+P(4,0,6),P(.42,.42,.88),FRotator::ZeroRotator,12);
    S.Still();

    const P Scale(11,-67,30.5);
    S.On(TEXT("SetIronWork")).Disk(Scale,5.8,1,28);
    S.On(TEXT("SetBronze")).Disk(Scale,.55,15,16);
    S.Box(Scale+P(0,0,14),P(17,.82,.7),FRotator(4,0,0));
    S.On(TEXT("SetIronWork")).Disk(Scale+P(0,0,14),1.32,1.14,18,FRotator(0,0,90));
    for(double Side:{-1.,1.}){
        const P Hook=Scale+P(7.7*Side,0,14+.54*Side);
        const P2 Dish[]={{0,0},{1.7,0},{3.82,1.4},{3.9,1.72},{3.6,1.72},{1.6,.38},{0,.38}};
        S.On(TEXT("SetBronze")).Lathe(Hook-P(0,0,9.3),Dish,28);
        for(int32 I=0;I<3;++I){
            const double A=I*2*PI/3;
            S.Tube(TArray<P>{Hook,Hook+P(3.6*FMath::Cos(A),3.6*FMath::Sin(A),-7.7)},.085,6);
        }
    }
}

void BuildShop(FSet& S,int32)
{
    S.Cloth=TEXT("ClothShop");
    S.Haze=FLinearColor(.11f,.086f,.059f); S.HazeDensity=.026f;
    S.Ambient=FLinearColor(.76f,.83f,.78f); S.Sky=.32f;
    S.Eye=P(-69,6,47); S.Look=P(-17,-53,34);
    const P Home(-17.4,0,57.68);
    S.Stops.Add(FSet::FStop{P(-17,-2,58),P(-17,-53,32)});
    S.Stops.Add(FSet::FStop{Home,Home+FRotator(-74,0,0).Vector()*60});
    for(int32 I=0;I<4;++I) S.Goods.Add(P(-35+12*I,-53,34));
    S.Bin=P(4,-24.7,.8);

    S.On(TEXT("SetGreyWood")).Box(P(0,0,-72),P(390,360,8));
    S.On(TEXT("SetSootStone")).Box(P(124,0,36),P(8,322,230));
    S.Box(P(0,-107,36),P(320,8,230));
    S.Box(P(-129,0,36),P(8,322,230));
    ShopCounter(S);

    // The drawer under the counter meets the lower counting desk.
    S.On(TEXT("SetOldOak")).Box(P(0,9.2,-3.5),P(75,61.6,5));
    S.Box(P(0,-29.9,-3.5),P(75,4.2,5));
    S.Box(P(-18.3,-24.7,-3.5),P(38.4,6.2,5));
    S.Box(P(22.3,-24.7,-3.5),P(30.4,6.2,5));
    S.On(TEXT("SetEbony")).Box(P(0,5,-37),P(69,52,63));
    S.Tray(TEXT("SetEbony"),TEXT("SetBronze"),TEXT("SetCopper"));
    for(int32 I=0;I<4;++I){
        const P Drawer(27-I*23,-33,11);
        S.On(TEXT("SetOldOak")).Box(Drawer,P(22,4,21));
        S.On(TEXT("SetBronze")).Tube(TArray<P>{Drawer+P(-4,2,2),Drawer+P(-4,4,1),
            Drawer+P(-2,4,-1),Drawer+P(2,4,-1),Drawer+P(4,4,1),Drawer+P(4,2,2)},.48);
    }
    S.Pose=FTransform(FRotator(0,-12,0),P(23,-16,-1));
    S.On(TEXT("Leather")).Box(P(0,0,.37),P(13,17,.74));
    S.On(TEXT("SetBlankPaper")).Box(P(0,0,1.36),P(12.4,16.6,1.32));
    for(int32 I=0;I<3;++I) S.On(TEXT("SetPaper")).Paper(P(0,0,2.04+.045*I),12.2,16.5,I*1.1,.24);
    S.On(TEXT("SetRedLacquer")).Box(P(0,-2,2.46),P(13.85,.63,.62),FRotator(0,-12,0));
    S.Pose=FTransform::Identity;
    for(int32 I=0;I<7;++I) S.On(TEXT("SetBronze")).Coin(P(16.5+I%2*3,-3,-1+.20*(I/2)),1.35);

    // A lined drop box through the desk. Positive rotation lifts the near edge.
    S.On(TEXT("SetBlackCloth")).Box(S.Bin-P(0,0,12),P(6.5,6.5,.24));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetBlackCloth")).Box(S.Bin+P(Side*3,0,-6),P(.28,6.3,11.9));
        S.Box(S.Bin+P(0,Side*3,-6),P(6,.28,11.9));
        S.On(TEXT("SetBronze")).Box(S.Bin+P(Side*3.4,0,-.9),P(1.2,7.96,1.8));
        S.Box(S.Bin+P(0,Side*3.4,-.9),P(5.6,1.2,1.8));
        S.On(TEXT("SetIronWork")).Box(S.Bin+P(3.36,Side*2.26,.14),P(.85,.83,.62));
    }
    const P Pin=S.Bin+P(3.36,0,.18);
    S.On(TEXT("SetSteel")).Tube(TArray<P>{Pin-P(0,2.9,0),Pin+P(0,2.9,0)},.16);
    S.Moving(FName(TEXT("Lid")),Pin,P::RightVector);
    S.On(TEXT("SetEbony")).Box(S.Bin+P(0,0,.21),P(6.24,6.26,.42));
    for(double Side:{-1.,1.}) S.On(TEXT("SetCopper")).Box(S.Bin+P(.12,Side*1.48,.44),P(6.72,.52,.21));
    S.On(TEXT("SetBronze")).Tube(TArray<P>{S.Bin+P(-1.8,-1,.46),S.Bin+P(-1.8,-.9,1),
        S.Bin+P(-1.8,.9,1),S.Bin+P(-1.8,1,.46)},.16);
    S.Still();

    S.Beam(P(22,18,68),P(0,-4,0),FLinearColor(1.f,.81f,.56f),2.15f,170,21,true,.35f);
    S.Beam(P(-6,-32,79),P(-18,-54,31),FLinearColor(1.f,.83f,.65f),1.52f,125,31,true,.26f);
    S.Lamp(P(-44,-67,41),FLinearColor(1.f,.56f,.23f),1.47f,95,4,false,.035f);
    S.Lamp(P(26,-49,58),FLinearColor(.41f,.65f,.73f),3.4f,133,13);
    S.Lamp(P(8,-12,25),FLinearColor(1.f,.69f,.39f),.32f,67,6);
}
}
