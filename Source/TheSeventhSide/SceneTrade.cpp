#include "Scenery.h"

// Second layer. Taxes, copies and borrowed time.
namespace DiceTable
{
using P=FVector;
using P2=FVector2D;

// Eleven wires. The replacement buttons are sewn onto the sixth.
static void TaxFrame(FSet& S,const FTransform& Mount,double Unit)
{
    S.Pose=Mount;
    S.On(TEXT("SetOldOak"));
    for(double Side:{-1.,1.}){
        S.Box(P(8.6*Side,0,0)*Unit,P(.8,8.6,1.1)*Unit);
        S.Box(P(0,4*Side,0)*Unit,P(16.4,.6,1.1)*Unit);
    }
    S.Box(P(0,-1.25,0)*Unit,P(16.4,.34,1.1)*Unit);
    S.On(TEXT("SetBronze"));
    for(double End:{-8.6,8.6}) for(double Edge:{-3.8,3.8})
        S.Box(P(End,Edge,.55)*Unit,P(.82,1,.11)*Unit);
    const P2 Bead[]={{0,-.41},{.34,-.41},{.65,-.10},{.65,.10},{.34,.41},{0,.41}};
    TArray<P2> Profile;
    for(const P2& Section:Bead) Profile.Add(Section*Unit);
    for(int32 Wire=-5;Wire<=5;++Wire){
        const double X=Wire*1.48;
        S.On(TEXT("SetLead")).Disk(P(X,-3.75,0)*Unit,.075*Unit,7.5*Unit,8,FRotator(0,0,90));
        const int32 Count=(Wire*Wire+2*Wire+6)%5;
        for(int32 Slot=0;Slot<5;++Slot){
            const double Y=Slot==0?(Wire%3?-3.22:-1.88):-.57+(Slot-1)*.89+(Slot>Count?1.08:0.);
            const P At=P(X,Y,0)*Unit;
            const bool Button=Wire==0 && Slot==4;
            const bool Slide=Wire!=0 && Slot>Count && Slot>0;
            if(Unit>1 && (Button || Slide))
                S.Moving(Button?TEXT("Button"):TEXT("Beads"),Mount.TransformPosition(At),P(0,1,0));
            if(Wire==0){
                S.On(TEXT("SetBone")).Disk(At+P(0,0,.09)*Unit,.43*Unit,.18*Unit,16);
                for(double Stitch:{-.18,.18}){
                    S.On(TEXT("Black")).Disk(At+P(Stitch,0,.26)*Unit,.10*Unit,.025*Unit,8);
                    S.On(TEXT("SetRope")).Tube(TArray<P>{At+P(Stitch,-.34,0)*Unit,At+P(Stitch,0,.30)*Unit,
                        At+P(Stitch,.34,0)*Unit},.04*Unit,6);
                }
            }else{
                S.On((Wire+Slot)%7?TEXT("SetRedLacquer"):TEXT("SetEbony")).Lathe(At,Profile,12,FRotator(0,0,90));
            }
            if(Unit>1 && (Button || Slide)) S.Still();
        }
    }
    S.Pose=FTransform::Identity;
}

void BuildTax(FSet& S,int32)
{
    S.Cloth=TEXT("ClothTax");
    S.Eye=P(-78,-9,15); S.Look=P(145,0,31);
    S.Haze=FLinearColor(.056f,.084f,.066f); S.HazeDensity=.027f;
    S.Ambient=FLinearColor(.73f,.91f,.79f); S.Sky=.29f;
    S.Table(TEXT("SetEbony"),68,120,5);
    S.Tray(TEXT("SetOldOak"),TEXT("SetCopper"),TEXT("SetBronze"));
    TaxFrame(S,FTransform(FRotator(0,4,0),P(.8,-25.7,-.36)),1);
    for(int32 Stack=0;Stack<3;++Stack){
        const P Foot(-4.2-3.2*Stack,Stack==1?26.3:24.1,-1);
        S.On(Stack==1?TEXT("SetCopper"):TEXT("SetBronze"));
        for(int32 Penny=0;Penny<9-Stack*3;++Penny){
            const bool Top=Stack==0 && Penny==8;
            if(Top) S.Moving(TEXT("Penny"),Foot+P(.08*FMath::Sin(Penny*2.),.06*Penny,.19*Penny),P(0,1,0));
            S.Coin(Foot+P(.08*FMath::Sin(Penny*2.),.06*Penny,.19*Penny),1.28,13*Penny);
            if(Top) S.Still();
        }
    }
    // Turned stamp and a crimped seal on the loose end of the cord.
    const P2 Stamp[]={{0,0},{1.35,0},{1.35,.55},{.68,.85},{.48,1.35},{.59,2.8},{1.13,3.62},{1.16,4.3},{.89,4.8},{0,4.95}};
    S.On(TEXT("SetRedLacquer")).Lathe(P(12,-24.8,-.72),Stamp,28);
    S.On(TEXT("SetBronze")).Disk(P(12,-24.8,-1),1.52,.3);
    S.On(TEXT("SetRope")).Tube(TArray<P>{{-8.6,-22,-.87},{-11,-22.9,-.87},{-12,-25,-.86},
        {-10.8,-27.3,-.87},{-9.6,-27,-.87},{-10.2,-25.2,-.87},{-12,-25,-.81},{-14,-24,-.87}},.13);
    S.On(TEXT("SetLead")).Disk(P(-12,-25,-1),1.11,.49,14);
    S.On(TEXT("SetIronWork")).Gear(P(-12,-25,-.52),.52,8,.14,.05);

    // Strongroom drawers behind a barred wicket.
    S.On(TEXT("SetEbony")).Box(P(223,0,47),P(44,360,210));
    for(int32 Row=0;Row<8;++Row) for(int32 Col=-6;Col<=6;++Col){
        const P Front(199-((Row+Col*3)%11==0?5.:0.),Col*27,Row*16-10);
        S.On(TEXT("SetOldOak")).Box(Front,P(4,26.5,15.4));
        S.On(TEXT("SetBronze")).Box(Front+P(-2,0,1),P(.65,12,5.5));
        S.On(TEXT("SetLinen")).Box(Front+P(-2.37,0,1.4),P(.18,9.5,3));
        S.On(TEXT("SetLead")).Tube(TArray<P>{Front+P(-2,-4,-2),Front+P(-5,-4,-4),Front+P(-5,4,-4),Front+P(-2,4,-2)},.65,7);
    }
    S.On(TEXT("SetOldOak")).Box(P(138,0,-21),P(68,310,62));
    S.On(TEXT("SetEbony")).Box(P(134,0,12),P(82,320,4));
    S.On(TEXT("SetBronze")).Box(P(93,0,11),P(1,320,1.2));
    for(double Post:{-94.,25.,93.}){
        S.On(TEXT("SetOldOak")).Box(P(162,Post,60),P(10,7,100));
        S.On(TEXT("SetBronze")).Box(P(162,Post,22),P(11,8,16));
    }
    S.On(TEXT("SetOldOak")).Box(P(162,0,82),P(11,300,9));
    S.Box(P(158,59,23),P(23,65,4));
    for(int32 Bar=0;Bar<6;++Bar)
        S.On(TEXT("SetIronWork")).Disk(P(161,34+Bar*10,34),1.1,45,12);
    S.On(TEXT("SetBronze")).Box(P(161,59,35),P(4,64,3));
    TaxFrame(S,FTransform(FRotator(0,90,90),P(134,-23,41.95)),6.5);

    const P2 Purse[]={{0,0},{6,.9},{8,6},{7,13},{3,19},{2.8,21},{5.2,25},{0,24}};
    for(int32 Hook=0;Hook<3;++Hook){
        const P Peg(118,-81+Hook*11,78);
        S.On(TEXT("SetBronze")).Tube(TArray<P>{Peg+P(45,0,4),Peg,Peg+P(-2,0,-4),Peg+P(-6,0,-4),Peg+P(-7,0,0)},.94);
        if(Hook==1) continue;
        if(Hook==2) S.Swing(Peg,P(1,0,0),2.4f,6.7f);
        if(Hook==2) S.Parts.Last().Name=TEXT("Purse");
        const P Sack=Peg+P(-4,0,-36-Hook*4);
        S.On(TEXT("SetRope")).Tube(TArray<P>{Sack+P(0,-3,20),Peg+P(-4,0,-3),Sack+P(0,3,20)},.74);
        S.On(Hook?TEXT("SetOchre"):TEXT("SetCrimson")).Lathe(Sack,Purse,19);
        S.On(TEXT("SetRope")).Disk(Sack+P(0,0,19),3.7,2,14);
        S.Still();
    }

    // A green banker's lamp with a rolled lip and pull chain.
    const P Footing(104,42,14);
    const P2 Stem[]={{0,0},{11,0},{10,2},{6,3},{3,6},{1.4,8},{1.4,32},{2.4,34},{0,34}};
    S.On(TEXT("SetBronze")).Lathe(Footing,Stem);
    for(double Arm:{-17.,17.})
        S.Tube(TArray<P>{Footing+P(0,0,32),Footing+P(0,Arm,32),Footing+P(-3,Arm,40),Footing+P(-7,Arm*.9,40)},1);
    const P Shade=Footing+P(-7,0,40);
    S.On(TEXT("SetGreenGlass")).Ball(Shade,P(9,16,7));
    S.Box(Shade+P(0,0,-3),P(18,32,6),FRotator::ZeroRotator,2.8);
    S.On(TEXT("SetBronze")).Box(Shade+P(0,0,-6),P(18.6,32.6,.8));
    S.On(TEXT("SetWarmGlow")).Box(Shade+P(0,0,-6.6),P(16,29,.7));
    S.On(TEXT("SetGilt")).Disk(Shade+P(-4,13,-23),.24,17,8);
    S.Ball(Shade+P(-4,13,-23),P(.8,.8,1.4));
    S.Beam(P(36,-24,68),P(0,-2,0),FLinearColor(.90f,1.f,.77f),2.15f,165,19,true,.3f);
    S.Lamp(Shade+P(0,0,-11),FLinearColor(1.f,.71f,.38f),4.8f,155,5,true);
    S.Lamp(P(79,-52,74),FLinearColor(.63f,.94f,.72f),12,180,10);
    S.Lamp(P(176,15,67),FLinearColor(1.f,.62f,.33f),4,122,8);
}

// Desks climb in steps so each row shows above the last.
static void CopyDesk(FSet& S,P Stand,double Yaw)
{
    S.Pose=FTransform(FRotator(0,Yaw,0),Stand);
    S.On(TEXT("SetOldOak"));
    for(double Side:{-27.,27.}){
        S.Box(P(-15,Side,-42),P(4,5,72));
        S.Box(P(15,Side,-36),P(4,5,82));
        S.Box(P(0,Side,-15),P(35,4,5),FRotator(16,0,0));
    }
    S.Box(P(0,0,-2),P(44,64,4),FRotator(19,0,0));
    S.On(TEXT("SetBronze")).Box(P(-20,0,-5.7),P(2,64,3));
    S.On(TEXT("SetPaper")).Sheet(P(.3,-4,.55),33,36,[](double U,double V){
        return .42*FMath::Sin(U*9.)+1.9*V*V;
    },FRotator(19,0,0),10);
    S.On(TEXT("SetDarkGlass")).Disk(P(-9,22,-3),3.8,6,12);
    S.On(TEXT("SetLead")).Disk(P(-9,22,3),2.6,2,12);
    S.Pose=FTransform::Identity;
}

void BuildScribe(FSet& S,int32)
{
    S.Cloth=TEXT("ClothScribe");
    S.Eye=P(-76,12,19); S.Look=P(148,-5,28);
    S.Haze=FLinearColor(.065f,.078f,.13f); S.HazeDensity=.043f;
    S.Ambient=FLinearColor(.63f,.74f,1.f); S.Sky=.33f;
    S.Table(TEXT("SetOldOak"),66,115,5);
    S.Tray(TEXT("SetEbony"),TEXT("SetLead"),TEXT("SetCopper"));

    // The carbon has slipped. Impressions show on the back of the copy.
    S.On(TEXT("SetPaper")).Paper(P(-4,-25.8,-.94),14,9,5,.07);
    S.On(TEXT("SetCarbon")).Paper(P(-3.8,-25.1,-.81),13.7,8,-2,.05);
    S.On(TEXT("SetBlankPaper")).Paper(P(-4.2,-26.6,-.70),12,7,0,.05);
    S.On(TEXT("SetCarbon"));
    for(int32 Row=0;Row<10;++Row) for(int32 Dab=0;Dab<4;++Dab){
        if((Row+Dab)%5==1) continue;
        S.Ball(P(-9+Row*1.03,-28.8+Dab*1.39,-.65),P(.14,.24+.06*((Row+Dab)%6),.055),
            FRotator(0,Row%3*3,0),8);
    }
    S.On(TEXT("SetSlate")).Ball(P(-8.8,-27.3,-.12),P(1.6,2.46,.76),FRotator(0,-13,0));
    const P Inkpot(7.3,-25.3,-1);
    const P2 Bottle[]={{0,0},{2.5,0},{2.7,.4},{2.57,2.85},{1.5,3.52},{1.38,4.4},{1.63,4.64},
        {1.63,4.97},{1.10,5.05},{1,4.22},{0,4.22}};
    S.On(TEXT("SetDarkGlass")).Lathe(Inkpot,Bottle,10);
    S.On(TEXT("SetCopper")).Disk(Inkpot+P(0,0,3.7),1.46,.33,20);
    S.On(TEXT("Black")).Disk(Inkpot+P(0,0,4.23),1.06,.16,18);
    for(int32 Drop=0;Drop<6;++Drop)
        S.Ball(P(4.5-.52*Drop,-24+.64*FMath::Sin(Drop*3.7),-.96),P(.17,.22,.07),FRotator::ZeroRotator,8);

    // A split vane, with barbs drawn back along the shaft.
    S.Pose=FTransform(FRotator(2,-13,0),P(-10.8,-21.53,-.47));
    S.On(TEXT("SetBone")).Taper(TArray<P>{{0,0,0},{5,0,0},{10,.44,.3},{16,1.2,1.16}},.18,.025);
    S.On(TEXT("SetIronWork")).Taper(TArray<P>{{.9,0,0},{-.85,0,-.09}},.19,.012);
    for(int32 Barb=0;Barb<36;++Barb) for(double Sign:{-1.,1.}){
        if(Sign<0 && (Barb==13 || Barb==14 || Barb==24)) continue;
        const double T=Barb/36.,X=4.3+10.6*T,W=FMath::Sin(PI*(.06+.87*T));
        const P Root(X,T*T+.1*T,.89*T*T);
        S.On(Barb%4?TEXT("SetLinen"):TEXT("SetGreyWood"));
        S.Taper(TArray<P>{Root,Root+P(1.14,W*Sign,.17),Root+P(2.12,W*Sign*1.52,.35)},.22,.018,7);
    }
    S.Pose=FTransform::Identity;
    for(int32 Page=0;Page<12;++Page){
        S.On(Page==9?TEXT("SetCarbon"):TEXT("SetPaper"));
        S.Paper(P(-8,26.5,-.94+Page*.068),10.8,8.1,-7+Page%4,.048);
    }
    S.On(TEXT("SetRope")).Box(P(-8,26.5,-.06),P(.33,8.55,.16),FRotator(0,-7,0));

    S.On(TEXT("SetEbony")).Box(P(486,0,67),P(20,660,330));
    S.Box(P(219,0,-71),P(550,560,12));
    for(int32 Tier=0;Tier<5;++Tier){
        S.On(TEXT("SetGreyWood")).Box(P(109+Tier*76,0,-62+Tier*9),P(76,430,6));
        for(double Bank:{-1.,1.})
            CopyDesk(S,P(106+76*Tier,38*Bank+Tier*2,8+Tier*9),Bank*(-7+Tier));
    }

    // Slots hold worn bone tags, a few missing.
    S.On(TEXT("SetEbony")).Box(P(198,108,22),P(28,66,142));
    for(int32 Shelf=0;Shelf<6;++Shelf){
        const double Z=Shelf*15.;
        S.On(TEXT("SetOldOak")).Box(P(176,108,Z),P(20,66,2));
        for(int32 Tag=0;Tag<10;++Tag){
            if((Shelf*3+Tag)%7==0) continue;
            const P Label(173,80+6*Tag,Z+6);
            S.On(TEXT("SetBone")).Box(Label,P(2,4.4,11),FRotator(0,0,(Tag%3-1)*6),.65);
            S.On(TEXT("SetIronWork")).Disk(Label+P(-1,0,3),.71,.2,8,FRotator(90,0,0));
        }
    }

    // Pegged sheets pivot on two sagging lines.
    for(int32 Row=0;Row<2;++Row){
        const double X=144+Row*133,Top=80+Row*27;
        TArray<P> Cord;
        for(int32 Knot=-12;Knot<=12;++Knot) Cord.Add(P(X,Knot*15,Top-12+Knot*Knot*.09));
        S.On(TEXT("SetRope")).Tube(Cord,.51);
        for(int32 Index=-5;Index<=5;++Index){
            if(!Row && (Index==-1 || Index==3)) continue;
            const double Y=Index*30.+Row*11,Z=Top-12+.0004*Y*Y;
            const double DropLength=31+4*(Index%3);
            S.Swing(P(X,Y,Top-10),P(0,1,0),Row?3.2f:5.f,6.2f+float(Row),.35f*float(Row));
            S.Parts.Last().Name=!Row && !Index?TEXT("LoosePage"):TEXT("Sheet");
            S.On(Index%3?TEXT("SetPaper"):TEXT("SetBlankPaper"));
            S.Sheet(P(X,Y,Z-DropLength*.5),DropLength,24,[](double U,double V){
                return (.5-U)*(1.8*FMath::Sin(V*9.)+.95*FMath::Cos(U*7.));
            },FRotator(90,0,0),12);
            S.Still();
            for(double Peg:{-8.,8.}) S.On(TEXT("SetPine")).Box(P(X-.6,Y+Peg,Z),P(2,1.6,7),FRotator(-9,0,4));
        }
        S.Still();
    }

    const P Hood(103,-31,53);
    const P2 Shade[]={{0,10},{4,10},{7,6},{13,2},{15,0},{16,0},{16,1},{8,7},{5,12},{0,12}};
    S.On(TEXT("SetBronze")).Lathe(Hood,Shade);
    S.On(TEXT("SetRope")).Disk(Hood+P(0,0,11),.53,109,10);
    S.On(TEXT("SetWarmGlow")).Ball(Hood,P(4,4,5));
    S.Lamp(Hood+P(0,0,-7),FLinearColor(1.f,.63f,.32f),5.2f,145,6,true,.025f);
    S.Lamp(P(172,13,50),FLinearColor(1.f,.73f,.46f),2.7f,105,12,false,0,.6f);
    S.Lamp(P(258,-28,107),FLinearColor(.47f,.58f,.88f),8,280,18);
    S.Beam(P(37,-21,64),P(0,0,0),FLinearColor(1.f,.79f,.56f),1.95f,156,19,true,.4f);
}

// Leave the front open between the specular edges of the two bulbs.
static void BorrowedGlass(FSet& S,P Base,double Height,double Width,double Grain)
{
    S.Pose=FTransform(Base);
    const double Mid=Height*.5;
    if(Base.Y==0) S.Moving(TEXT("Glass"),Base+P(0,0,Mid),P(1,0,0));
    const P2 Rim[]={{0,0},{Width,0},{Width,2},{Width*.91,3},{Width*.88,5},{0,5}};
    for(double Level:{0.,Height}){
        const FRotator Flip(Level>0?180.:0.,0,0);
        S.On(TEXT("SetEbony")).Lathe(P(0,0,Level),Rim,36,Flip);
        S.On(TEXT("SetGilt")).Disk(P(0,0,Level),Width*1.01,.72,36,Flip);
    }
    for(int32 Rod=0;Rod<3;++Rod){
        const double A=Rod*2*PI/3;
        const P Offset=P(FMath::Cos(A),FMath::Sin(A),0)*Width*.84;
        S.On(TEXT("SetBronze")).Disk(Offset+P(0,0,3),1.15,Height-6,14);
        for(double Cuff:{4.,Height-9.}) S.On(TEXT("SetCopper")).Disk(Offset+P(0,0,Cuff),1.74,5,14);
    }
    for(double Sign:{-1.,1.}){
        const P2 Curve[]={{.075,0},{.10,.14},{.20,.31},{.47,.47},{.64,.61},{.69,.76},{.61,.91},{.38,1}};
        for(double Meridian:{-1.57,1.57,-2.24,2.52}){
            TArray<P> Glint;
            for(const P2& Knot:Curve)
                Glint.Add(P(FMath::Cos(Meridian)*Width*Knot.X,FMath::Sin(Meridian)*Width*Knot.X,Mid+Sign*(Mid-5)*Knot.Y));
            S.On(FMath::Abs(Meridian)<2?TEXT("SetMirror"):TEXT("SetSteel")).Taper(Glint,.16,.52,8);
        }
    }
    const double Fill=(Mid-5)*.68;
    const P2 Upper[]={{0,0},{Width*.06,0},{Width*.14,Fill*.40},{Width*.43,Fill*.72},{Width*.62,Fill},{0,Fill}};
    const P2 Lower[]={{0,5},{Width*.38,5},{Width*.59,Mid-Fill},{Width*.51,Mid-Fill*.80},{0,Mid-Fill*.52}};
    S.On(TEXT("SetSand")).Lathe(P(0,0,Mid),Upper,32);
    S.Lathe(P::ZeroVector,Lower,32);
    S.Taper(TArray<P>{{0,0,Mid},{0,0,Mid-Fill*.55}},Grain,.22,9);
    S.On(TEXT("SetGilt")).Disk(P(0,0,Mid-1),Width*.115,2,18);
    S.Pose=FTransform::Identity;
    S.Swing(Base+P(0,0,Mid),P(1,0,0),2.1f,4.2f,.13f);
    S.Parts.Last().Name=TEXT("Grain");
    S.On(TEXT("SetSand"));
    for(int32 Index=0;Index<12;++Index)
        S.Ball(Base+P(.57*FMath::Sin(Index*2.),.8*FMath::Cos(Index*4.),Mid-Fill*(Index+1)*.042),
            P(Grain,Grain,Grain)*.73,FRotator::ZeroRotator,7);
    S.Still();
}

void BuildHourglass(FSet& S,int32)
{
    S.Cloth=TEXT("ClothHourglass");
    S.Eye=P(-84,-6,16); S.Look=P(176,1,34);
    S.Haze=FLinearColor(.095f,.084f,.073f); S.HazeDensity=.024f;
    S.Ambient=FLinearColor(.91f,.81f,.73f); S.Sky=.32f;
    S.Table(TEXT("SetGreyWood"),72,114,5);
    S.Tray(TEXT("SetIronWork"),TEXT("SetGilt"),TEXT("SetLead"));

    // Three funnels, increasing bore and grain size.
    for(int32 Grade=0;Grade<3;++Grade){
        const double Bore=.18+.15*Grade;
        const P Funnel(-8+Grade*7.6,-26.5+Grade*.88,-1);
        const P2 Cone[]={{2.76,4.1},{Bore,1.32},{Bore,0},{Bore+.16,0},{Bore+.16,1.25},{2.92,4.02},{2.92,4.2},{2.76,4.2},{2.76,4.1}};
        S.On(Grade==1?TEXT("SetCopper"):TEXT("SetBronze")).Lathe(Funnel,Cone,32);
        S.On(TEXT("SetLead")).Tube(TArray<P>{Funnel+P(0,-2.7,3.8),Funnel+P(0,-3.55,4.1),
            Funnel+P(0,-3.9,3.5),Funnel+P(0,-3.4,2.8),Funnel+P(0,-2,2.9)},.13);
        S.On(TEXT("SetSand")).Disk(Funnel+P(0,0,2.35),1.26,.17,22);
        const P Drift=Funnel+P(2.34,2.12,0);
        const double Size=.047+Grade*.067;
        S.Ball(Drift,P(1.92,1.6,.78),FRotator::ZeroRotator,16);
        for(int32 Grain=0;Grain<76;++Grain){
            const double A=S.R.FRandRange(0,6.28f),R=S.R.FRandRange(.1f,1.45f);
            S.Ball(Drift+P(1.86*R*FMath::Cos(A),1.54*R*FMath::Sin(A),.76*FMath::Sqrt(FMath::Max(0.,1.-R*R))+.02),
                P(Size,Size,Size*1.23),FRotator::ZeroRotator,6);
        }
    }
    // Only the arbor and the minute marks survive.
    const P Watch(-7.4,25.6,-1);
    const P2 Case[]={{0,0},{3.32,0},{3.69,.42},{3.67,1.01},{3.44,1.27},{3.19,1.25},{3.1,.78},{0,.78}};
    S.On(TEXT("SetBronze")).Lathe(Watch,Case);
    S.On(TEXT("SetLead")).Disk(Watch+P(3.43,0,.63),.56,1.25,12,FRotator(-90,0,0));
    S.On(TEXT("SetBronze")).Tube(TArray<P>{Watch+P(4.3,-.42,.62),Watch+P(4.9,-1,.62),
        Watch+P(6,-.7,.62),Watch+P(6.2,0,.62),Watch+P(6,.7,.62),Watch+P(4.9,1,.62),Watch+P(4.3,.42,.62)},.14);
    S.On(TEXT("SetBone")).Disk(Watch+P(0,0,.79),3.14,.12);
    S.On(TEXT("SetIronWork")).Disk(Watch+P(0,0,.90),.16,.34,10);
    for(int32 Tick=0;Tick<60;++Tick){
        const double A=Tick*PI/30;
        S.Box(Watch+P(2.72*FMath::Cos(A),2.72*FMath::Sin(A),.94),P(Tick%5?.17:.50,.087,.05),FRotator(0,Tick*6,0),0);
    }

    // Narrow shafts between the shutters. The train has seized.
    S.On(TEXT("SetSlate")).Box(P(191,0,-8),P(315,380,14));
    S.On(TEXT("SetEbony")).Box(P(291,0,50),P(12,420,260));
    for(int32 Panel=-4;Panel<=4;++Panel){
        S.On(TEXT("SetIronWork")).Box(P(268,Panel*42,50),P(12,39,241));
        S.On(Panel%2?TEXT("SetColdGlow"):TEXT("SetWarmGlow")).Box(P(280,Panel*42+21,55),P(3,14,210));
    }
    for(int32 Wheel=0;Wheel<4;++Wheel){
        const P Hub(238-Wheel*7,-122+Wheel*79,Wheel%2?85:30);
        const FRotator Tilt(90,0,0);
        S.On(Wheel%2?TEXT("SetBronze"):TEXT("SetRust")).Gear(Hub,44,32,5,5,Tilt);
        S.On(TEXT("SetLead")).Disk(Hub+P(-5,0,0),15,4,28,Tilt);
        S.On(TEXT("SetIronWork")).Disk(Hub+P(-9,0,0),7,6,8,Tilt);
        for(int32 Hole=0;Hole<8;++Hole)
            S.On(TEXT("SetEbony")).Disk(Hub+P(-5,29*FMath::Sin(Hole*PI/4.),29*FMath::Cos(Hole*PI/4.)),9,.4,16,Tilt);
    }
    BorrowedGlass(S,P(148,-64,-1),64,25,.37);
    BorrowedGlass(S,P(179,0,-1),92,31,.70);
    BorrowedGlass(S,P(158,65,-1),76,27,1.12);
    S.On(TEXT("SetSand"));
    for(int32 Dune=0;Dune<27;++Dune)
        S.Ball(P(S.R.FRandRange(94,167),S.R.FRandRange(-108,105),-1.6),P(13,21,S.R.FRandRange(2,8)),
            FRotator(0,Dune*43,0),14);
    S.Beam(P(27,25,71),P(-1,-1,0),FLinearColor(1.f,.81f,.58f),2.28f,164,19,true,.35f);
    S.Lamp(P(125,-27,62),FLinearColor(1.f,.60f,.26f),11,190,7,true);
    S.Lamp(P(116,63,42),FLinearColor(.36f,.68f,1.f),7.4f,155,7);
    S.Lamp(P(210,-95,49),FLinearColor(.43f,.70f,1.f),8,179,5);
    S.Lamp(P(201,77,89),FLinearColor(1.f,.58f,.29f),8,155,5);
}
}
