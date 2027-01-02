#include "Scenery.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

// A hollow, scorched rind. The split runs over the dome to its open edge.
static void SunRind(FSet& S)
{
    const FRotator Tilt(0,23,78);
    S.Pose=FTransform(Tilt,P(178,21,51));
    const P2 Inside[]={{31,2},{30,-5},{27,-13},{21,-21},{12,-27},{0,-30}};
    const P2 Crust[]={{0,-33},{12,-30.75},{21,-25.45},{27,-19},{31,-11.3},{33,-3},{33,2},{31,2}};
    S.On(TEXT("SetEmber")).Lathe(P::ZeroVector,Inside,48);
    S.On(TEXT("SetCharcoal")).Lathe(P::ZeroVector,Crust,48);
    auto Split=[&](TConstArrayView<P2> Cuts,double Width){
        TArray<P> Seam;
        for(int32 I=1;I<Cuts.Num();++I){
            for(int32 J=0;J<6;++J){
                const P2 UV=Cuts[I-1]+(Cuts[I]-Cuts[I-1])*(J/6.);
                const double Arc=UV.X;
                Seam.Add(P(32.9*FMath::Sin(Arc)*FMath::Cos(UV.Y),32.9*FMath::Sin(Arc)*FMath::Sin(UV.Y),-32.9*FMath::Cos(Arc)));
            }
        }
        S.On(TEXT("SetWarmGlow")).Taper(Seam,Width,Width*.38,8);
    };
    Split(TArray<P2>{{1.64,2.4},{1.36,2.37},{1.26,2.63},{.96,2.78},{1.05,3.09},{.61,3.52},{.59,4.13},{.2,4.64}},.95);
    Split(TArray<P2>{{1.64,4.18},{1.24,4.05},{1.08,4.26},{.88,3.95},{.61,3.52}},.76);
    Split(TArray<P2>{{1.64,3.57},{1.38,3.65},{1.32,3.47},{1.05,3.09}},.69);
    S.Pose=FTransform::Identity;
}

void BuildSunBeast(FSet& S,int32)
{
    S.Cloth=TEXT("ClothSunBeast");
    S.Haze=FLinearColor(.19f,.069f,.036f); S.HazeDensity=.022f;
    S.Ambient=FLinearColor(.95f,.71f,.59f); S.Sky=.26f;
    S.Eye=P(-85,-9,13); S.Look=P(160,0,43);
    S.Table(TEXT("SetBasalt"),66,120,7);
    S.Tray(TEXT("SetEbony"),TEXT("SetCopper"),TEXT("SetIronWork"));

    // Broken canine, char and a split bridle ring.
    S.On(TEXT("SetBone"));
    S.Taper(TArray<P>{{8,-27,1.2},{5,-26,1.2},{1,-25.3,.92},{-2,-25.7,.46},{-5,-27,-.25},{-6,-28,-.72}},2.21,.15,24);
    S.On(TEXT("SetSootStone")).Taper(TArray<P>{{8.02,-27,1.2},{8.18,-27.04,1.2}},1.44,1.28,14);
    const P2 Shard[]={{-1.8,-.4},{-.8,-1.4},{1.7,-.8},{1,1.1},{-.65,1.38}};
    for(int32 I=0;I<8;++I){
        const P Chip(I<4?-8-I*1.6:3+I*1.24,-24-(I%3)*2.6,-1);
        S.On(I==1 || I==5?TEXT("SetEmber"):TEXT("SetCharcoal"));
        S.Slab(Chip,Shard,.46+.19*(I%3),FRotator(0,73*I,0),.16);
    }
    TArray<P> Ring;
    for(int32 I=0;I<=44;++I){
        const double A=.3+I*.131;
        Ring.Add(P(-7+3.64*FMath::Cos(A),25.7+3.4*FMath::Sin(A),-.44+.29*I/44));
    }
    S.On(TEXT("SetCopper")).Tube(Ring,.58,14);
    S.On(TEXT("Leather")).Box(P(-12.9,25.7,-.65),P(7,2.9,.69),FRotator(0,5,0));
    S.On(TEXT("Leather")).Tube(TArray<P>{{-10,25.9,-.58},{-9.8,25.9,.34},{-10.9,25.8,.63},{-13.5,25.5,-.03}},.48);
    S.On(TEXT("SetBronze")).Disk(P(-13.4,25.5,.27),.38,.17,16);

    // A low eclipse beyond the broken lip of the pit.
    const FRotator Front(90,0,0);
    S.On(TEXT("SetDusk")).Box(P(530,0,90),P(8,940,550));
    S.On(TEXT("SetWarmGlow")).Disk(P(398,153,119),51,2,96,Front);
    S.On(TEXT("SetBasalt")).Disk(P(395,153,119),49,2,96,Front);
    S.On(TEXT("SetCharcoal")).Box(P(140,0,-64),P(440,580,15));
    for(int32 I=0;I<39;++I){
        const double A=I*2*PI/39;
        const double H=FMath::Cos(A)<-.5?S.R.FRandRange(32,53):S.R.FRandRange(42,93);
        S.On(I%4?TEXT("SetSootStone"):TEXT("SetBasalt"));
        S.Box(P(173+92*FMath::Cos(A),133*FMath::Sin(A),H*.5-57),P(32,28,H),
            FRotator(S.R.FRandRange(-14,14),I*360./39,S.R.FRandRange(-12,12)),2.8);
    }
    // The hinge is buried on the left. Two bows of fossil bone converge there.
    S.On(TEXT("SetLimestone"));
    S.Ball(P(191,-81,44),P(21,23,27),FRotator(0,0,-21),32);
    S.Taper(TArray<P>{{194,-83,38},{189,-94,66},{185,-94,88},{178,-86,106}},13,2,24);
    // The bronze cheek piece is still buckled around the joint.
    S.On(TEXT("Leather")).Tube(TArray<P>{{190,-94,69},{176,-92,64},{169,-83,53},{166,-79,42},{165,-71,31}},4.8,14);
    S.On(TEXT("SetBronze")).Disk(P(172,-81,45),13,6,40,Front);
    S.On(TEXT("SetIronWork")).Disk(P(166,-81,45),10,2,40,Front);
    for(int32 I=0;I<8;++I){
        const double A=I*PI/4;
        S.On(TEXT("SetCopper")).Disk(P(165,-81+8*FMath::Cos(A),45+8*FMath::Sin(A)),1.35,2,8,Front);
    }
    S.On(TEXT("SetBronze")).Disk(P(165,-81,45),4,7,24,Front);
    TArray<P> Bit;
    for(int32 I=0;I<48;++I){
        const double A=.58+I*.124;
        Bit.Add(P(159-3*FMath::Sin(A),-81+12*FMath::Sin(A),31+12*FMath::Cos(A)));
    }
    S.On(TEXT("SetCopper")).Tube(Bit,2.1,16);
    for(double Sign:{-1.,1.}){
        TArray<P> Jaw;
        for(int32 I=0;I<=12;++I){
            const double U=I/12.;
            Jaw.Add(P(191-39*FMath::Sin(U*2.35),-82+145*U,45+5*U+Sign*(6+36*FMath::Sin(U*1.91))));
        }
        S.On(TEXT("SetLimestone")).Taper(Jaw,16,8,32);
        for(int32 J=2;J<=12;++J){
            const P Root=Jaw[J];
            const double Reach=(J==11?37.:J==12?26.:S.R.FRandRange(12,22))*(Sign<0 && J==11?.76:1.);
            const double Bend=J>9?-1.:1.;
            S.On(TEXT("SetLimestone")).Ball(Root,P(13-J*.3,8,11),FRotator(0,0,-Sign*(12-J)*3),22);
            if(J==4 && Sign<0) continue;
            S.On(TEXT("SetSootStone")).Ball(Root-P(2,0,Sign*8),P(6.4,5.8,3),FRotator::ZeroRotator,14);
            S.On(TEXT("SetBone")).Taper(TArray<P>{Root-P(2,0,Sign*8),Root+P(-5,Bend,-Sign*(10+Reach*.25)),
                Root+P(-7,3*Bend,-Sign*(9+Reach*.69)),Root+P(-6,7*Bend,-Sign*(8+Reach))},J==11?7.:5.2,.35,18);
        }
    }
    S.Moving(TEXT("Rind"),P(178,21,51),P(0,1,0));
    SunRind(S);
    S.Still();
    S.On(TEXT("SetSootStone"));
    for(int32 I=0;I<21;++I){
        S.Box(P(174+S.R.FRandRange(-28,26),-104+I*10,-30),P(39,27,S.R.FRandRange(51,82)),
            FRotator(5,I*31,12),3);
    }
    // Ash lifted by the draught.
    S.Swing(P(166,-39,0),P(1,0,0),3.8f,8.2f);
    S.Parts.Last().Name=TEXT("Ash");
    for(int32 I=0;I<46;++I){
        const double Fleck=S.R.FRandRange(.16f,.62f);
        S.On(I%9?TEXT("SetAsh"):TEXT("SetWarmGlow")).Box(P(S.R.FRandRange(90,148),S.R.FRandRange(-96,65),S.R.FRandRange(12,88)),
            P(Fleck,Fleck*1.7,Fleck*.4),FRotator(I*43,0,I*61),0);
    }
    S.Still();
    S.Beam(P(31,-27,72),P(-1,1,0),FLinearColor(1.f,.73f,.51f),2.f,166,19,true,.35f);
    S.Lamp(P(137,-9,49),FLinearColor(1.f,.19f,.035f),12,142,8,false,.08f);
    S.Lamp(P(209,64,94),FLinearColor(1.f,.39f,.12f),27,260,12,true);
    S.Lamp(P(85,-90,92),FLinearColor(.56f,.60f,.85f),13,225,14);
}

// Both balances have the same seized pin. Only the tall one has a plumb bob.
static void TwinBalance(FSet& S,bool bTall)
{
    const double Foot=bTall?-92.:0.;
    const P2 Post[]={{0,Foot},{28,Foot},{28,Foot+5},{22,Foot+9},{17,Foot+10},
        {15,Foot+17},{10,Foot+23},{8,Foot+25},{6,87},{11,92},{11,96},{7,97},{7,118},{0,124}};
    S.On(TEXT("SetIronWork")).Lathe(P::ZeroVector,Post,32);
    S.On(TEXT("SetBronze")).Disk(P(0,0,Foot+5),25,2,32);
    S.Disk(P(0,0,90),11.6,3,32);
    const FRotator Lean(0,0,-10);
    if(bTall) S.Moving(TEXT("Arm"),S.Pose.TransformPosition(P(-7,0,110)),P(1,0,0));
    S.On(TEXT("SetBronze")).Box(P(-7,0,110),P(8,222,8),Lean,1.3);
    S.On(TEXT("SetRust")).Box(P(-11,0,110),P(1,219,3),Lean);
    if(bTall) S.Still();
    const FRotator Front(90,0,0);
    S.On(TEXT("SetRust")).Gear(P(-11,0,110),14,18,2.4,4,Front);
    S.On(TEXT("SetBronze")).Disk(P(-15,0,110),10,3,36,Front);
    S.On(TEXT("SetIronWork")).Disk(P(-18,0,110),5,3,6,Front);
    for(double Side:{-1.,1.}){
        const P Hook=P(-7,0,110)+Lean.RotateVector(P(0,Side*105,0));
        const P Bowl=Hook-P(0,0,79);
        if(bTall) S.Moving(TEXT("Pan"),S.Pose.TransformPosition(Hook),P(1,0,0));
        S.On(TEXT("SetRust")).Ball(Hook,P(6,6,6),FRotator::ZeroRotator,16);
        S.On(TEXT("SetBronze")).Tube(TArray<P>{Hook,Hook+P(0,2,-7),Hook+P(0,0,-12),Hook+P(0,-4,-9)},1.3);
        for(int32 I=0;I<3;++I){
            const double A=.64+I*2*PI/3;
            const P Rim=Bowl+P(33*FMath::Cos(A),33*FMath::Sin(A),11);
            S.On(TEXT("SetIronWork")).Tube(TArray<P>{Hook-P(0,0,10),Rim},1.12);
            S.On(TEXT("SetBronze")).Ball(Rim,P(2.2,2.2,2.2),FRotator::ZeroRotator,10);
        }
        const P2 Pan[]={{0,0},{12,0},{23,3},{34,9},{36,12},{35,14},{32,13},{31,11},{20,6},{12,4},{0,4}};
        S.On(TEXT("SetBronze")).Lathe(Bowl,Pan,40);
        for(int32 J=0;J<(bTall?19:6);++J){
            const double A=J*2.4;
            const double Rad=J<10?21.:J<17?13.:4.;
            const double Size=Side<0?S.R.FRandRange(7,12):S.R.FRandRange(6,10);
            const P Rock=Bowl+P(Rad*FMath::Cos(A),Rad*FMath::Sin(A),J<10?13.:J<17?23.:32.);
            S.On(J%3==0?TEXT("SetSlate"):TEXT("SetSootStone")).Ball(Rock,P(Size,Size*1.24,Size*.84),FRotator(19,J*61,J*33),9);
        }
        if(bTall) S.Still();
    }
}

void BuildScales(FSet& S,int32)
{
    S.Cloth=TEXT("ClothScales");
    S.Haze=FLinearColor(.12f,.12f,.13f); S.HazeDensity=.024f;
    S.Ambient=FLinearColor(.92f,.86f,.78f); S.Sky=.34f;
    S.Eye=P(-100,0,14); S.Look=P(200,0,54);
    S.Table(TEXT("SetGreyWood"),64,118,6);
    S.Tray(TEXT("SetOldOak"),TEXT("SetLead"),TEXT("SetBronze"));
    S.Pose=FTransform(FRotator(0,-90,0),P(0,-25.5,-1),P(.072));
    TwinBalance(S,false);
    S.Pose=FTransform::Identity;
    for(int32 I=0;I<42;++I){
        const double Dust=S.R.FRandRange(.05f,.24f);
        S.On(TEXT("SetRust")).Ball(P(S.R.FRandRange(-6,6),S.R.FRandRange(-29,-22),-.97),
            P(Dust,Dust*.72,Dust*.42),FRotator::ZeroRotator,6);
    }
    for(int32 I=0;I<25;++I){
        const bool Large=I<7;
        const double W=Large?S.R.FRandRange(.85f,1.64f):S.R.FRandRange(.34f,.77f);
        const double Rad=Large?2.1-I*.32:2.5-(I-7)*.12;
        const P Pebble((Large?-10:-4)+Rad*FMath::Cos(2.4*I),25+Rad*FMath::Sin(2.4*I),W*.65-1+(Large?I*.18:(I-7)*.045));
        S.On(Large?TEXT("SetSlate"):TEXT("SetSootStone")).Ball(Pebble,P(W,W*.81,W*.73),FRotator(9,I*64,19),11);
    }

    // Weigh house with two identical vacant seats on the upper landing.
    S.On(TEXT("SetDusk")).Box(P(482,0,105),P(4,770,480));
    S.On(TEXT("SetSlate")).Box(P(210,0,-97),P(430,560,10));
    S.On(TEXT("SetLimestone")).Box(P(135,0,-68),P(102,360,48));
    for(double Side:{-1.,1.}){
        S.On(TEXT("SetSootStone")).Arch(P(326,Side*105,-92),170,184,38,46,15);
        S.Pose=FTransform(FRotator(0,Side*12,0),P(140,Side*32,-44));
        S.On(TEXT("SetOldOak")).Box(P(0,0,42),P(39,40,5));
        for(double End:{-1.,1.}){
            S.Box(P(-15,End*16,20),P(5,5,41));
            S.Box(P(16,End*16,53),P(5,5,106));
            S.On(TEXT("SetBronze")).Ball(P(16,End*16,107),P(3.6,3.6,4.6),FRotator::ZeroRotator,16);
            S.On(TEXT("SetOldOak")).Box(P(0,End*16,16),P(32,3,4));
        }
        for(int32 K=-2;K<=2;++K) S.Box(P(16,K*5,70),P(3,2.6,54));
        S.Box(P(16,0,97),P(6,39,10));
        S.On(TEXT("SetBronze")).Disk(P(13,0,97),3.6,1,18,FRotator(90,0,0));
        S.Pose=FTransform::Identity;
    }
    S.Pose=FTransform(P(242,0,0));
    TwinBalance(S,true);
    S.Pose=FTransform::Identity;
    S.Swing(P(221,0,110),P(1,0,0),2.2f,6.8f);
    S.On(TEXT("SetRope")).Tube(TArray<P>{{221,0,110},{221,0,48}},.64);
    const P2 Bob[]={{0,0},{5,10},{4,14},{2,15},{2,17},{0,17}};
    S.On(TEXT("SetBronze")).Lathe(P(221,0,32),Bob,18);
    S.Still();
    S.Beam(P(28,-26,74),P(-1,2,0),FLinearColor(1.f,.81f,.64f),2.2f,182,19,true,.45f);
    S.Lamp(P(159,-116,84),FLinearColor(1.f,.46f,.19f),33,320,14,true);
    S.Lamp(P(175,128,102),FLinearColor(.32f,.58f,1.f),36,320,14,true);
    S.Lamp(P(41,47,26),FLinearColor(.42f,.63f,1.f),1.3f,118,7);
}
}
