#include "SceneRivals.h"

namespace DiceTable
{
namespace SceneRivals
{
using P=FVector;
using P2=FVector2D;

void Hoop(FSet& S,P Center,double WidthRadius,double DepthRadius,double Wire,FRotator Turn,int32 Steps)
{
    const FQuat Q=Turn.Quaternion();
    TArray<P> Path;
    for(int32 I=0;I<Steps;++I){
        const double A=I*2*PI/Steps;
        Path.Add(Center+Q.RotateVector(P(WidthRadius*FMath::Cos(A),DepthRadius*FMath::Sin(A),0)));
    }
    S.Tube(Path,Wire,8,true);
}

void Lantern(FSet& S,P Foot,double Scale)
{
    const FTransform Prev=S.Pose;
    S.Pose=FTransform(FQuat::Identity,Foot,P(Scale));
    const P2 Tank[]={{0,0},{2.53,0},{2.62,.16},{2.54,.38},{2.29,.49},{2.18,1.1},{1.65,1.45},{0,1.45}};
    const P2 Glass[]={{0,1.4},{1.31,1.42},{1.72,2.1},{1.69,3.1},{1.27,5.52},{0,5.6}};
    const P2 Cap[]={{0,5.48},{2.08,5.48},{2.12,5.64},{1.6,6.08},{1.24,6.25},{1.23,7.1},{1.55,7.16},{1.56,7.34},{.65,7.62},{0,7.62}};
    S.On(TEXT("SetBronze")).Lathe(P::ZeroVector,Tank);
    S.On(TEXT("SetWarmGlow")).Lathe(P::ZeroVector,Glass);
    S.On(TEXT("SetIronWork")).Lathe(P::ZeroVector,Cap);
    for(double D:{-1.,1.}){
        S.Tube(TArray<P>{P(0,D*1.9,.8),P(0,D*2.43,1.6),P(0,D*2.59,4.75),P(0,D*2.32,5.7),P(0,D*1.14,6.51)},.29);
        S.On(TEXT("SetCopper"));
        S.Tube(TArray<P>{P(-.71,D*1.48,1.35),P(-1.54,D*.94,2.29),P(-1.56,0,3.8),P(-.82,-D*1.22,5.59)},.07,8);
        S.On(TEXT("SetIronWork"));
    }
    for(int32 I=0;I<14;++I){
        const double A=I*PI/7;
        S.On(TEXT("Black")).Box(P(1.23*FMath::Cos(A),1.23*FMath::Sin(A),6.69),P(.05,.23,.49),FRotator(0,I*180./7,0));
    }
    S.On(TEXT("SetBronze"));
    Hoop(S,P(0,0,3.61),1.62,1.62,.08);
    Hoop(S,P(0,0,7.74),.57,.48,.11,FRotator(90,0,0),20);
    TArray<P> Bail;
    for(int32 I=0;I<=24;++I){
        const double A=I*PI/24;
        Bail.Add(P(.96*FMath::Sin(A),2.78*FMath::Cos(A),5.1+4.94*FMath::Sin(A)));
    }
    S.Tube(Bail,.105);
    S.Pose=Prev;
}

void Key(FSet& S,P Bow,FRotator Turn,double Scale)
{
    const FTransform Prev=S.Pose;
    S.Pose=FTransform(Turn,Bow,P(Scale));
    Hoop(S,P::ZeroVector,1,.81,.17,FRotator::ZeroRotator,24);
    S.Disk(P(.89,0,0),.19,5.2,12,FRotator(-90,0,0));
    for(double X:{1.3,4.4}) S.Disk(P(X,0,0),.31,.27,12,FRotator(-90,0,0));
    for(int32 I=0;I<3;++I)
        S.Box(P(4.94+.39*I,.43,0),P(.32,I==1?.53:1.08,.29));
    S.Pose=Prev;
}

static void WatchKit(FSet& S)
{
    S.Cloth=TEXT("ClothWatch");
    Lantern(S,P(5.4,-26.1,-1),1.);
    S.Lamp(P(4.3,-24,2.7),FLinearColor(1.f,.48f,.15f),.12f,55,1.4f,false,.08f,.3f);
    S.On(TEXT("SetIronWork"));
    Hoop(S,P(-9.9,-26.2,-.53),2.13,2.13,.19);
    for(int32 I=0;I<3;++I){
        S.On(I==1?TEXT("SetLead"):TEXT("SetBronze"));
        Key(S,P(-8.2,-27.74+1.49*I,-.69+.18*I),FRotator(0,-17+I*24,0),1.-.09*I);
    }

    // Attendance book, split spine and a cloth bookmark.
    S.Pose=FTransform(FRotator(0,-12,0),P(-7.1,28.3,-1));
    S.On(TEXT("Leather"));
    for(double Z:{.12,1.19}) S.Box(P(0,0,Z),P(12.8,9.6,.24));
    S.Box(P(0,-4.57,.64),P(12.86,.65,1.32));
    S.On(TEXT("SetBlankPaper")).Box(P(0,0,.65),P(12.27,9.24,.86));
    S.On(TEXT("SetCrimson")).Box(P(-6.75,-1.3,.73),P(2.9,.53,.06),FRotator(0,6,0));
    S.On(TEXT("SetBronze"));
    for(double X:{-5.7,-4.8,4.8,5.7}) S.Box(P(X,-4.5,1.32),P(.25,.8,.06));
    S.Box(P(.1,4.1,1.36),P(1.65,1.48,.22));
    S.On(TEXT("SetIronWork")).Disk(P(.1,3.76,1.46),.23,.11,12);
    S.Pose=FTransform::Identity;

    const P2 Flask[]={{0,0},{3.38,0},{3.53,.34},{3.53,13.7},{3.4,14.47},{2.32,15.5},{2.32,16},{0,16}};
    S.On(TEXT("SetGreenGlass")).Lathe(P(19,-36,-1),Flask);
    S.On(TEXT("SetLead")).Disk(P(19,-36,14.55),2.74,3.5);
    for(double Z:{-.62,.02,12.58,14.86}) Hoop(S,P(19,-36,Z),Z>14?2.76:3.5,Z>14?2.76:3.5,.14);
    S.On(TEXT("SetBlackCloth")).Ball(P(20,31.5,2.21),P(8.4,9.5,3.32),FRotator(0,-17,6));
    S.On(TEXT("Leather")).Ball(P(14.4,29.5,-.58),P(6.6,8.15,.42),FRotator(0,19,0));
    Hoop(S,P(20,31.5,.83),7.68,8.68,.48);
    S.On(TEXT("SetBronze")).Disk(P(20,31.5,5.43),.57,.28);
}

static void DiverKit(FSet& S)
{
    S.Cloth=TEXT("ClothDiver");
    // Three ports, a bolted collar and a hose union.
    const P Helm(3.7,-26.5,3.82);
    S.On(TEXT("SetBronze")).Ball(Helm,P(4.08,4.08,4.51),FRotator::ZeroRotator,40);
    S.On(TEXT("SetCopper")).Disk(P(3.7,-26.5,-1),4.98,.57);
    S.On(TEXT("SetIronWork")).Disk(P(3.7,-26.5,-.45),3.42,1.38);
    for(int32 I=0;I<12;++I)
        S.On(TEXT("Brass")).Disk(P(3.7+4.51*FMath::Cos(I*PI/6),-26.5+4.51*FMath::Sin(I*PI/6),-.44),.23,.22,6);
    for(int32 I=-1;I<=1;++I){
        const FRotator Port(I==0?44:80,I*78,0);
        const P Normal=Port.Quaternion().GetAxisZ();
        const double Rad=I==0?2.46:1.49;
        S.On(TEXT("SetCopper")).Disk(Helm+Normal*3.23,Rad,1.23,32,Port);
        S.On(TEXT("SetDarkGlass")).Disk(Helm+Normal*4.44,Rad*.85,.17,32,Port);
        S.On(TEXT("Brass"));
        Hoop(S,Helm+Normal*4.61,Rad*.89,Rad*.89,.16,Port);
        for(int32 J=-1;J<=1;++J){
            const P Mid=Helm+Normal*4.71+Port.RotateVector(P(0,J*Rad*.44,0));
            const P Ext=Port.RotateVector(P(Rad*(J==0?.91:.79),0,0));
            S.Tube(TArray<P>{Mid-Ext,Mid+Ext},.071,8);
        }
    }
    S.On(TEXT("SetIronWork")).Disk(Helm+P(3.4,0,0),1.1,2.22,16,FRotator(-90,0,0));
    S.On(TEXT("SetBlackCloth"));
    TArray<P> Hose={P(9,-26.5,3.82),P(11,-26.5,3.82),P(13,-28,3.32),P(13.6,-31,2),P(12,-33,.7),P(8,-34,0),P(-4,-34,-.33)};
    for(int32 I=0;I<90;++I){
        const double A=I*.154,Rad=6.8-.029*I;
        Hose.Add(P(-8-Rad*FMath::Sin(A),-27.2-Rad*FMath::Cos(A),-.34+.012*I));
    }
    S.Tube(Hose,.66,12);
    S.On(TEXT("SetBronze")).Ball(Hose.Last(),P(.84,.86,.83));

    // The soles are heavier than the uppers.
    for(double Y:{-49.,-39.}){
        S.Pose=FTransform(FRotator(0,Y<-40?-8:5,0),P(-1,Y,-1));
        const P2 Sole[]={{-11,-2},{-9,-4.4},{-3,-4.7},{4,-3.5},{9,-3.47},{10,0},{9,3.6},{4,3.5},{-4,4.51},{-9,4.1},{-11,2}};
        S.On(TEXT("SetLead")).Slab(P::ZeroVector,Sole,2.6,FRotator::ZeroRotator,.35);
        S.On(TEXT("Leather")).Ball(P(-1,0,3.61),P(9.82,4.17,3.15));
        S.Disk(P(5.9,0,3),3.7,9);
        S.On(TEXT("SetBlackCloth")).Disk(P(5.9,0,11.95),3.17,.14);
        S.On(TEXT("SetLead"));
        Hoop(S,P(5.9,0,12),3.56,3.56,.3);
        for(double X:{-5.,-2.}) S.Box(P(X,0,6.26),P(1.18,6.5,.35));
        S.Pose=FTransform::Identity;
    }
    S.Pose=FTransform(FRotator(-90,-14,0),P(-11.35,26.87,1.43));
    const P Bottle=P::ZeroVector;
    const P2 Jar[]={{0,0},{2.08,0},{2.29,.33},{2.31,4.25},{2.12,4.9},{1.11,5.6},{1.13,6.55},{1.34,6.7},{1.3,7.12},{0,7.12}};
    S.On(TEXT("SetStars")).Lathe(Bottle,Jar);
    S.On(TEXT("SetDarkGlass"));
    for(double Z:{.28,4.42}) Hoop(S,Bottle+P(0,0,Z),2.29,2.29,.16);
    S.On(TEXT("SetOldOak")).Disk(Bottle+P(0,0,7.09),.98,.65);
    S.On(TEXT("SetRope"));
    for(int32 I=0;I<3;++I) Hoop(S,Bottle+P(0,0,5.74+.26*I),1.2,1.2,.15);
    S.On(TEXT("SetColdGlow"));
    for(int32 I=0;I<5;++I){
        const double A=I*2.3;
        S.Ball(P(-2.3*FMath::Cos(A),2.3*FMath::Sin(A),.86+I*.77),P(.085),FRotator::ZeroRotator,8);
    }
    S.Pose=FTransform::Identity;
    S.Lamp(P(-9,24,2.65),FLinearColor(.24f,.63f,1.f),.048f,26,1.2f);
}

static void CalendarKit(FSet& S)
{
    S.Cloth=TEXT("ClothCalendar");
    const P Dial(3.7,-26.94,-1);
    S.On(TEXT("SetBronze")).Gear(Dial,5.57,36,.48,.61);
    S.On(TEXT("SetEbony")).Disk(Dial+P(0,0,.6),5.3,.28);
    S.On(TEXT("SetCopper"));
    Hoop(S,Dial+P(0,0,.9),5,5,.11);
    Hoop(S,Dial+P(0,0,.9),3.1,3.1,.09);
    for(int32 I=0;I<12;++I){
        const double A=I*PI/6;
        const P Ray(FMath::Cos(A),FMath::Sin(A),0);
        S.On(TEXT("SetGilt")).Disk(Dial+Ray*4.04+P(0,0,.87),.71,.1,20);
        if(I!=6){
            const double Shade=.69*FMath::Sin(A*.5)*(I<6?1.:-1.);
            S.On(TEXT("SetEbony")).Disk(Dial+Ray*4.04+P(0,Shade,.96),.69,.04,20);
        }
    }
    S.On(TEXT("SetGilt")).Disk(Dial+P(0,0,.88),.52,.68,16);
    S.Taper(TArray<P>{Dial+P(-1.52,-.71,1.24),Dial+P(0,0,1.24),Dial+P(4.52,2.12,1.18)},.28,.025);
    S.On(TEXT("SetRope"));
    TArray<P> Cord={P(1,-32,-.61),P(-1,-32.8,-.63),P(-3.6,-31.7,-.68)};
    for(int32 I=0;I<81;++I){
        const double A=I*PI/13;
        Cord.Add(P(-4-I*.11+.64*FMath::Sin(A),-30+.87*FMath::Cos(A),-.48+.25*FMath::Sin(A*2)));
    }
    Cord.Add(P(-15,-27,-.7));
    S.Tube(Cord,.24,8);
    // Torn leaves with the punched edge still attached.
    S.On(TEXT("SetPaper"));
    for(int32 I=0;I<4;++I) S.Paper(P(-8.6,-25.42,-.89+.12*I),8,6.1,9-I*6,.19);
    S.On(TEXT("SetBlankPaper"));
    for(int32 I=0;I<7;++I) S.Box(P(-4.72+.12*I,-28.42+I*.82,-.4),P(.68+.16*(I%3),.48,.08),FRotator(0,-9,0));
    S.Pose=FTransform(FRotator(0,-18,0),P(-6.85,25.66,-.96));
    const P2 Blade[]={{-4,-.74},{2.81,-.68},{6.17,.48},{4.75,.66},{-4,.67}};
    S.On(TEXT("SetSteel")).Slab(P(2.6,0,.26),Blade,.22);
    S.On(TEXT("SetRedLacquer")).Box(P(-4.23,0,.39),P(6.87,1.61,.85),FRotator::ZeroRotator,.34);
    S.On(TEXT("SetBronze")).Box(P(-1.08,0,.43),P(.5,2.88,.93));
    for(double X:{-6.6,-2.31}) S.Disk(P(X,0,.79),.21,.09,12);
    S.Pose=FTransform::Identity;
}

void Seat(FSet& S,P Back,double Side,const TCHAR* Pad)
{
    S.Pose=FTransform(Back);
    const P2 Post[]={{0,-79},{2,-79},{2.51,-72},{1.65,-67},{2.4,-42},{2.4,-28},{1.74,-20},{1.83,34},{2.53,38},{2.46,40},{0,40}};
    for(double Y:{-22.,22.}){
        S.On(TEXT("SetEbony")).Lathe(P(0,Y,0),Post,12);
        S.Box(P(-36,Y,-52),P(4,4,54));
        S.Box(P(-18,Y,-8),P(44,5,4));
        S.Box(P(-34,Y,-19),P(3.6,3.6,22));
        S.On(TEXT("SetGilt")).Ball(P(0,Y,41),P(2.66,2.66,3.72),FRotator::ZeroRotator,12);
    }
    S.On(TEXT("SetOldOak")).Box(P(-18,0,-33),P(42,48,6));
    S.On(Pad).Box(P(-18,0,-28),P(41,42,6),FRotator::ZeroRotator,2.);
    S.On(TEXT("SetEbony")).Ball(P(0,0,15),P(3,22,34));
    S.On(Pad).Ball(P(-2.32,0,15),P(3.1,19.4,30));
    S.On(TEXT("SetBronze"));
    Hoop(S,P(-3.28,0,15),30.8,19.96,.84,FRotator(90,0,0));
    for(int32 I=-1;I<=1;++I) for(int32 J=-1;J<=1;++J){
        const double Z=12*J+Side*2*(I==0?1:0);
        S.Ball(P(-2.32-3.1*FMath::Sqrt(1.-FMath::Square(I*9./19.4)-FMath::Square(Z/30)),I*9,15+Z),P(.52,.76,.76),FRotator::ZeroRotator,10);
    }
    S.Pose=FTransform::Identity;
}

static void TwinsKit(FSet& S)
{
    S.Cloth=TEXT("ClothTwins");
    for(double D:{-1.,1.}){
        const TCHAR* Fabric=D<0?TEXT("SetCrimson"):TEXT("SetIndigo");
        Seat(S,P(142,D*25,0),D,Fabric);
        // Both gloves face the tray. One thumb has curled under.
        S.Pose=FTransform(FRotator(0,D*7,0),P(-6.5,D*26.12,-1));
        S.On(Fabric).Ball(P(0,0,.71),P(3.62,2.74,.84));
        S.Box(P(-3.24,0,.73),P(2.92,5.28,1.46),FRotator::ZeroRotator,.61);
        for(int32 I=0;I<4;++I){
            const double L=I==3?3.15:I==1?4.75:4.21;
            const double Y=D*(I-1.5)*1.22;
            S.Taper(TArray<P>{P(1.58,Y,.69),P(2.85,Y,.71),P(1.54+L,Y*1.18,.48)},.71,.46);
            S.Ball(P(1.54+L,Y*1.18,.48),P(.47,.46,.45),FRotator::ZeroRotator,12);
        }
        S.Ball(P(.74,-D*2.59,.68),P(2.33,.86,.69),FRotator(0,D<0?27:-14,0));
        S.On(TEXT("SetBronze")).Box(P(-3.47,0,1.45),P(.23,5.31,.14));
        S.Disk(P(-3.47,-D*1.79,1.5),.39,.18,12);
        S.Pose=FTransform::Identity;
        const P Foot(D<0?7.36:-10.6,D*(D<0?25.5:31.36),-1);
        S.Disk(Foot,2.61,.39);
        S.Candle(Foot+P(0,0,.39),1.21,D<0?4.37:2.63,D<0,.16f);

        // Standing vanity mirrors, turned slightly inwards.
        S.Pose=FTransform(FRotator(0,D*21,0),P(21,D*36,-1));
        S.On(TEXT("SetIronWork")).Disk(P::ZeroVector,5.56,.87);
        S.Disk(P(0,0,.8),.81,6.4);
        S.On(TEXT("SetBronze")).Ball(P(0,0,14),P(1.2,6.4,8.9));
        S.On(TEXT("SetMirror")).Ball(P(-.92,0,14),P(.58,5.97,8.31));
        S.On(TEXT("SetGilt"));
        Hoop(S,P(-1,0,14),8.36,6,.26,FRotator(90,0,0));
        S.Pose=FTransform::Identity;
    }
    S.On(TEXT("SetBronze"));
    for(double D:{-1.,1.})
        S.Tube(TArray<P>{P(142,47*D,39),P(142,42*D,48),P(142,26*D,54),P(142,11*D,51),P(142,0,42)},1.6);
    S.Tube(TArray<P>{P(142,0,42),P(142,0,30)},1.6);
    S.Ball(P(142,0,42),P(3,3,4));
}

static void Dress(FSet& S,int32 Layer,void (*Kit)(FSet&),void (*First)(FSet&),void (*Second)(FSet&),void (*Third)(FSet&))
{
    const FRandomStream RoomSeed=S.R;
    S.R.Initialize(419);
    Kit(S);
    S.R=RoomSeed;
    if(Layer==1) First(S);
    else if(Layer==2) Second(S);
    else Third(S);
}
}

void BuildWatch(FSet& S,int32 Layer)
{
    SceneRivals::Dress(S,Layer,SceneRivals::WatchKit,SceneRivals1::Gate,SceneRivals2::Lodge,SceneRivals3::Darkroom);
}

void BuildDiver(FSet& S,int32 Layer)
{
    SceneRivals::Dress(S,Layer,SceneRivals::DiverKit,SceneRivals1::Quay,SceneRivals2::Dispatch,SceneRivals3::StarWell);
}

void BuildCalendar(FSet& S,int32 Layer)
{
    SceneRivals::Dress(S,Layer,SceneRivals::CalendarKit,SceneRivals1::Sundial,SceneRivals2::Press,SceneRivals3::Orrery);
}

void BuildTwins(FSet& S,int32 Layer)
{
    SceneRivals::Dress(S,Layer,SceneRivals::TwinsKit,SceneRivals1::Gallery,SceneRivals2::Tribunal,SceneRivals3::Hall);
}
}
