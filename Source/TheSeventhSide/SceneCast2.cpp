#include "SceneRivals.h"

namespace DiceTable
{
using P=FVector;
using P2=FVector2D;
using SceneRivals::Hoop;

namespace CastStudio
{
static void TypeRack(FSet& S,P Base,double Yaw)
{
    S.Pose=FTransform(FRotator(0,Yaw,0),Base);
    S.On(TEXT("SetEbony")).Box(P(10,0,99),P(21,87,198));
    for(double D:{-1.,1.}) S.On(TEXT("SetOldOak")).Box(P(-8,D*42,99),P(37,4,198));
    for(int32 Row=0;Row<9;++Row){
        const P Case(-11,0,12+Row*21);
        S.On(TEXT("SetOldOak")).Box(Case,P(26,82,3));
        S.On(TEXT("SetPine")).Box(Case+P(-12,0,3),P(3,81,7));
        for(int32 Col=-5;Col<=5;++Col){
            const P Cell=Case+P(-8,Col*7,2);
            S.On(TEXT("SetGreyWood")).Box(Cell+P(0,-3.5,5),P(8,1,12),FRotator(22,0,0),0);
            for(int32 K=-1;K<=1;++K){
                const int32 Wear=(Col+7)*13+K*3+Row*7;
                if(Wear%9==0) continue;
                S.On(Wear%4?TEXT("SetLead"):TEXT("SetSteel")).Box(Cell+P(0,K*1.9,5),P(5,1.74,8+Wear%5),FRotator(22,0,0),0);
            }
        }
    }
    S.Pose=FTransform::Identity;
}

static void Proof(FSet& S,P Clip,int32 Index)
{
    if(Index==0) S.Swing(Clip,P::RightVector,4,7.3f,.16f);
    const P Mid=Clip-P(0,0,28);
    auto Lift=[](double U,double V){return (.5-U)*(.98+4*V*V+1.21*FMath::Sin(7*U+3*V));};
    S.On(TEXT("SetBlankPaper")).Sheet(Mid,56,36,Lift,FRotator(90,0,0),18);
    for(int32 I=0;I<11;++I){
        const bool Struck=(Index==0 && (I==3 || I==4 || I==8)) || (Index==-1 && I==6);
        const double Z=19-I*3.8,Width=Struck?30.:27.-(I*7+Index+3)%9;
        const double Thick=Struck?3.46:I==0?1.86:.74;
        S.On(Struck?TEXT("SetCharcoal"):TEXT("SetLead"));
        S.Sheet(Mid+P(-.16,Width*.5-14,Z),Thick,Width,[&](double U,double V){
            return Lift((Z+U*Thick)/56,((V+.5)*Width-14)/36);
        },FRotator(90,0,0),6);
    }
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPine")).Box(Clip+P(-.8,D*12,1),P(2,2.6,9),FRotator(0,0,D*6));
        S.On(TEXT("SetSteel")).Box(Clip+P(-2,D*12,1),P(.64,2.8,1.63));
    }
    if(Index==0) S.Still();
}
}

// 校对员 · 晾绳下还有一行没收进字盘的铅字。
void BuildProofroom(FSet& S,int32)
{
    S.Eye=P(-74,15,20); S.Look=P(155,-3,40);
    S.Haze=FLinearColor(.073f,.067f,.102f); S.HazeDensity=.024f;
    S.Ambient=FLinearColor(.75f,.7f,.88f); S.Sky=.24f;
    S.Cloth=TEXT("ClothScribe");
    S.Table(TEXT("SetPine"),64,119,5);
    S.Tray(TEXT("SetEbony"),TEXT("SetLead"),TEXT("SetGilt"));
    S.On(TEXT("SetOldOak")).Box(P(118,0,-83),P(499,374,8));
    S.On(TEXT("SetPlaster")).Box(P(118,0,154),P(499,374,9));
    S.On(TEXT("SetBrick")).Box(P(319,0,38),P(10,374,234));
    for(int32 I=-1;I<=1;++I) CastStudio::TypeRack(S,P(288,89*I,-79),0);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetCarbon")).Box(P(102,D*165,38),P(430,8,235));
        for(int32 I=0;I<2;++I) CastStudio::TypeRack(S,P(126+I*88,143*D,-79),90*D);
    }
    TArray<P> Line;
    for(int32 I=-12;I<=12;++I) Line.Add(P(150,I*10,77+I*I*.1));
    S.On(TEXT("SetRope")).Tube(Line,.62,8);
    for(int32 I=-2;I<=1;++I) CastStudio::Proof(S,Line[12+4*I],I);
    const P Hood(118,62,66);
    const P2 Shade[]={{0,-4},{7,-4},{19,-17},{20,-17},{19,-14},{8,-3},{6,2},{0,2}};
    S.On(TEXT("SetBlackCloth")).Tube(TArray<P>{Hood,P(118,62,150)},.79);
    S.On(TEXT("SetRedLacquer")).Lathe(Hood,Shade);
    S.On(TEXT("SetBronze"));
    Hoop(S,Hood-P(0,0,17),19.8,19.8,.87);
    S.On(TEXT("SetWarmGlow")).Ball(Hood-P(0,0,16),P(5,5,7));
    S.On(TEXT("SetIronWork")).Box(P(-2,-25,-.7),P(17,5,.6));
    for(double D:{-1.,1.}) S.Box(P(-2,-25+2.4*D,.12),P(17,.33,1.87));
    for(int32 I=0;I<10;++I){
        if(I==6) continue;
        const P Letter(-9+I*1.54,-25,.46);
        S.On(TEXT("SetLead")).Box(Letter,P(1.46,3,1.7));
        S.On(TEXT("SetEbony")).Box(Letter+P(0,0,.9),P(.76,1.6,.18));
        S.On(TEXT("SetSteel")).Box(Letter+P(.21,.3,1.04),P(.23,1.14,.14));
    }
    S.On(TEXT("SetPaper")).Paper(P(-2,27,-.88),15,10,-6);
    for(int32 I=0;I<2;++I)
        S.On(TEXT("SetCharcoal")).Box(P(-2+I*1.5,27,-.58),P(.92,8,.05),FRotator(0,-6,0));
    S.On(TEXT("SetRedLacquer")).Tube(TArray<P>{P(-9,23,-.28),P(5,28,-.28)},.44,8);
    S.On(TEXT("SetPine")).Taper(TArray<P>{P(5,28,-.28),P(6.5,28.54,-.28)},.45,.05,8);
    S.Beam(P(31,-17,64),P(0,0,0),FLinearColor(1.f,.93f,.82f),1.96f,144,23,true,.34f);
    S.Lamp(Hood-P(0,0,26),FLinearColor(1.f,.63f,.34f),8,171,5,true);
    S.Lamp(P(85,-62,87),FLinearColor(.68f,.73f,1.f),13,205,14);
    S.Lamp(P(208,5,88),FLinearColor(.87f,.63f,.45f),10,199,8,true);
}

namespace CastStudio
{
// In door coordinates -X faces into the corridor. The strips ride over both jambs and the lintel.
static void PaperDoor(FSet& S,P Center,double Yaw,bool Peeling)
{
    const FRotator Front(90,0,0);
    S.Pose=FTransform(FRotator(0,Yaw,0),Center);
    S.On(TEXT("SetOldOak")).Box(P(1,0,0),P(3,120,204));
    for(double D:{-1.,1.}) S.Box(P(-2,D*45,0),P(4,6,190));
    S.Box(P(-2,0,91),P(4,96,6));
    auto Relief=[](double Y,double Z){
        const double Post=FMath::Clamp(1.-FMath::Abs(FMath::Abs(Y)-45)/8.,0.,1.);
        const double Cap=FMath::Clamp(1.-FMath::Abs(Z-91)/8.,0.,1.);
        return 1.3+4.8*FMath::Max(Post*FMath::Clamp((99-Z)/6.,0.,1.),Cap*FMath::Clamp((53-FMath::Abs(Y))/6.,0.,1.))
            +.28*FMath::Cos(Y*1.4+.08*Z);
    };
    auto Strip=[&](double Y,double Z,double H){
        S.On(TEXT("SetLinen")).Sheet(P(0,Y,Z),H,29.75,[&](double U,double V){
            return Relief(Y+29.75*V,Z+H*U);
        },Front,32);
        for(int32 J=-4;J<=4;++J){
            const double V=J*20.;
            if(FMath::Abs(V-Z)+6>H*.5) continue;
            const P Motif(-Relief(Y,V)-.32,Y,V);
            S.On(TEXT("SetOchre")).Tube(TArray<P>{Motif+P(0,0,5),Motif+P(0,2,0),Motif-P(0,0,5),Motif-P(0,2,0)},.33,5,true);
        }
    };
    for(int32 I=-2;I<=1;++I){
        const double Y=15+30*I;
        if(!Peeling || I!=0) Strip(Y,0,204);
        else{
            Strip(Y,64,76);
            Strip(Y,-57,90);
            S.On(TEXT("SetBronze")).Disk(P(-1,22,1),4,6,18,Front);
            S.On(TEXT("SetBone")).Ball(P(-9,22,1),P(4,5,5));
        }
    }
    if(Peeling){
        const P Fold(-1.5,15,26);
        S.Swing(S.Pose.TransformPosition(Fold),S.Pose.TransformVectorNoScale(P::RightVector),6,8.6f,.12f);
        S.On(TEXT("SetBlankPaper")).Sheet(Fold-P(0,0,19),38,29.75,[](double U,double V){
            return FMath::Square(.5-U)*(12+21*(V+.5))+5*(.5-U);
        },Front,20);
        S.Still();
    }
    S.Pose=FTransform::Identity;
}
}

// 糊墙匠 · 门把手顶开一幅还没干透的纸。
void BuildPaperer(FSet& S,int32)
{
    S.Eye=P(-148,-38,51); S.Look=P(227,17,9);
    S.Haze=FLinearColor(.128f,.143f,.08f); S.HazeDensity=.038f;
    S.Ambient=FLinearColor(.81f,.86f,.63f); S.Sky=.28f;
    S.Cloth=TEXT("ClothLounge");
    S.Table(TEXT("SetGreyWood"),75,118,5);
    S.Tray(TEXT("SetOldOak"),TEXT("SetLinen"),TEXT("SetBronze"));
    S.On(TEXT("SetPlaster")).Box(P(348,0,147),P(972,205,8));
    S.On(TEXT("SetOldOak")).Box(P(348,0,-83),P(972,205,8));
    S.On(TEXT("SetRainPane")).Box(P(823,0,30),P(5,200,226));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPlaster")).Box(P(348,100*D,32),P(962,10,222));
        for(int32 I=0;I<6;++I)
            CastStudio::PaperDoor(S,P(156+I*120,D*92,23),D*90,D>0 && I==0);
        for(double Z:{-74.,126.})
            S.On(TEXT("SetGreyWood")).Box(P(348,85*D,Z),P(962,9,10));
    }
    for(int32 I=0;I<4;++I){
        const double X=118+189*I;
        S.On(TEXT("SetLead")).Disk(P(X,0,135),16,8,24);
        S.On(I==1?TEXT("SetAsh"):TEXT("SetWarmGlow")).Ball(P(X,0,135),P(14,14,6));
        if(I!=1) S.Lamp(P(X,0,121),FLinearColor(.94f,1.f,.66f),18,312,12);
    }
    for(double D:{-1.,1.}){
        S.On(TEXT("SetPine")).Box(P(211+D*21,-59,13),P(6,7,195),FRotator(0,0,-16));
        for(int32 I=0;I<8;++I)
            S.On(TEXT("SetLead")).Disk(P(211+D*21,-34-6.34*I,-60+22*I),1.35,3,8,FRotator(0,0,90));
    }
    for(int32 I=0;I<8;++I)
        S.On(TEXT("SetOldOak")).Box(P(211,-38-6.34*I,-60+22*I),P(42,6,4));
    const P Bucket(168,-34,-79);
    const P2 Tin[]={{0,0},{13,0},{15,30},{16,30},{16,32},{14,32},{12,2},{0,2}};
    S.On(TEXT("SetLead")).Lathe(Bucket,Tin);
    Hoop(S,Bucket+P(0,0,30),16,16,.83);
    S.On(TEXT("SetWhite")).Disk(Bucket+P(0,0,21),13.6,1);
    S.On(TEXT("SetPine")).Tube(TArray<P>{Bucket+P(0,0,17),Bucket+P(-5,19,54)},2);
    S.On(TEXT("SetBlankPaper")).Sheet(P(1,-30,-.92),22,17,[](double U,double V){
        return .17*FMath::Sin(U*9)*FMath::Square(V+.5);
    },FRotator::ZeroRotator,12);
    S.On(TEXT("SetLinen")).Disk(P(-10,-30,1.6),2.6,22,32,FRotator(-90,0,0));
    S.On(TEXT("SetOldOak")).Box(P(-3,26,-.28),P(12,2,1.35));
    S.On(TEXT("SetLead")).Box(P(2,26,.05),P(3,7,1.9));
    S.On(TEXT("SetRope")).Box(P(6,26,-.18),P(5,6.8,1.48));
    for(int32 I=-3;I<=3;++I)
        S.On(TEXT("SetWhite")).Box(P(8,26+I*.94,-.27),P(2+.8*FMath::Cos(I*4.),.9,1.43));
    S.Beam(P(12,41,69),P(1,0,0),FLinearColor(1.f,.92f,.72f),2.12f,156,22);
    S.Beam(P(73,55,91),P(167,92,26),FLinearColor(1.f,.78f,.53f),10,193,37,true,.58f);
    S.Lamp(P(741,0,25),FLinearColor(.55f,.84f,1.f),26,302,18);
}

namespace CastDock
{
// Each strake follows the same rising stem and flared ribs, from keel to gunwale.
static P Hull(double T,double H,double Side)
{
    const double Beam=(12+36*H*(2-H))*(1.-T*T)*(.96+.08*T);
    return P(Side*Beam,T*(112+27*H),H*72+(8+17*H)*T*T);
}

static void Skiff(FSet& S,P Keel,double Yaw,const TCHAR* Paint,bool Flagship)
{
    S.Pose=FTransform(FRotator(0,Yaw,0),Keel);
    for(double D:{-1.,1.}){
        for(int32 I=0;I<=13;++I){
            TArray<P> Plank;
            for(int32 J=-16;J<=16;++J) Plank.Add(Hull(J/16.,I/13.,D));
            S.On(I==13?TEXT("SetPine"):I==10?Paint:I<4?TEXT("SetCharcoal"):TEXT("SetGreyWood"));
            S.Tube(Plank,I==13?4.9:4.65,8);
            if(I==10 || I==5){
                S.On(TEXT("SetLead"));
                for(int32 J=-6;J<=6;++J)
                    S.Ball(Plank[16+2*J]+P(D*4.55,0,0),P(.66,.96,.96),FRotator::ZeroRotator,8);
            }
        }
        for(int32 J=-4;J<=4;++J){
            TArray<P> Rib;
            for(int32 I=0;I<=8;++I) Rib.Add(Hull(J*.2,I/8.,D)-P(D*5,0,0));
            S.On(TEXT("SetOldOak")).Tube(Rib,2.4,8);
        }
        S.On(TEXT("SetOldOak")).Tube(TArray<P>{P(0,D*108,5),P(0,D*131,65),P(0,D*143,108)},5.6,9);
        S.On(TEXT("SetBronze")).Tube(TArray<P>{P(0,D*139,92),P(0,D*143,109)},6.1,10);
        const P Stem(0,D*141,96);
        const P Post(-82,D*171,0);
        S.On(TEXT("SetOldOak")).Disk(Post-P(0,0,16),11,119,14);
        S.On(TEXT("SetIronWork")).Disk(Post+P(0,0,96),12,8,16);
        S.On(TEXT("SetRope"));
        for(int32 I=0;I<4;++I){
            Hoop(S,Post+P(0,0,78+I*4),11.5,11.5,2.08,FRotator::ZeroRotator,18);
            Hoop(S,Stem+P(0,0,I*2.4),6,6,1.37,FRotator::ZeroRotator,16);
        }
        for(int32 I=0;I<2;++I)
            S.Tube(TArray<P>{Stem+P(0,0,I*5),Post+P(0,D*(I?10:-10),80+I*8)},1.98,9);
        S.Tube(TArray<P>{P(0,0,231),P(0,D*141,100)},1.1,7);
    }
    S.On(TEXT("SetOldOak")).Box(P(0,0,0),P(24,220,9));
    for(int32 I=-1;I<=1;++I){
        S.On(TEXT("SetPine")).Box(P(0,I*61,60),P(I?65:85,18,5));
        S.On(TEXT("SetGreyWood")).Box(P(0,I*61,-10),P(108,23,12));
    }
    S.On(TEXT("SetOldOak")).Taper(TArray<P>{P::ZeroVector,P(0,0,247)},5.8,2.85,14);
    S.Box(P(0,0,184),P(7,150,7));
    S.On(TEXT("SetRope"));
    for(double D:{-1.,1.}) S.Tube(TArray<P>{P(0,D*73,184),P(0,0,238)},1.2,7);
    if(Flagship){
        const P Pivot(-1,-58,183);
        S.Swing(S.Pose.TransformPosition(Pivot),S.Pose.TransformVectorNoScale(P::ForwardVector),5.4f,8.7f,.09f);
        S.Tube(TArray<P>{Pivot,Pivot-P(0,0,24)},1.36,8);
        const P Foot=S.Pose.TransformPosition(Pivot-P(4,0,66));
        SceneRivals::Lantern(S,Foot,4.2);
        S.Still();
    }else{
        S.On(TEXT("SetLinen")).Tube(TArray<P>{P(0,-72,178),P(0,-34,173),P(0,0,177),P(0,45,171),P(0,72,178)},8,9);
        for(int32 J=-3;J<=3;++J){
            S.On(TEXT("SetRope"));
            Hoop(S,P(0,J*20,175),10,10,1,FRotator(0,0,90),14);
        }
    }
    S.Pose=FTransform::Identity;
}

static void FreightMark(FSet& S,P Center,int32 Value,double Scale)
{
    const int32 Masks[]={63,6,91,79,102,109,125,7,127,111};
    const P Strokes[]={{0,0,2},{0,1,1},{0,1,-1},{0,0,-2},{0,-1,-1},{0,-1,1},{0,0,0}};
    S.On(TEXT("SetBlankPaper")).Box(Center,P(.44,10*Scale,6.6*Scale));
    for(int32 I=0;I<2;++I){
        const int32 Bits=Masks[I?Value%10:Value/10];
        for(int32 J=0;J<7;++J) if(Bits & (1<<J)){
            const bool Across=J%3==0;
            S.On(TEXT("SetCharcoal")).Box(Center-P(.25,0,0)+(Strokes[J]+P(0,4*I-2,0))*Scale,
                P(.16,(Across?2.4:.48)*Scale,(Across?.48:2.4)*Scale),FRotator::ZeroRotator,0);
        }
    }
}

static void Cargo(FSet& S,P Base,int32 Number)
{
    S.On(TEXT("SetOldOak")).Box(Base+P(0,0,22),P(49,50,44));
    for(int32 I=-2;I<=2;++I)
        S.On((Number+I)%4?TEXT("SetPine"):TEXT("SetGreyWood")).Box(Base+P(-25,I*9.7,22),P(2,9.5,41));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetIronWork")).Box(Base+P(0,D*18,22),P(54,3,46));
        S.On(TEXT("SetLead")).Box(Base+P(-27,0,22+D*19),P(2.5,51,4));
        for(double E:{-1.,1.})
            S.On(TEXT("SetSteel")).Disk(Base+P(-28,D*18,22+E*19),1.1,1,8,FRotator(90,0,0));
    }
    FreightMark(S,Base+P(-26.4,0,22),Number,2.74);
}
}

// 拴船人 · 干船坞
void BuildMooring(FSet& S,int32)
{
    S.Eye=P(-156,-35,97); S.Look=P(351,13,14);
    S.Haze=FLinearColor(.186f,.119f,.094f); S.HazeDensity=.022f;
    S.Ambient=FLinearColor(.9f,.76f,.74f); S.Sky=.35f; S.bOutdoor=true;
    S.Cloth=TEXT("ClothDiver");
    S.Table(TEXT("SetGreyWood"),78,145,7);
    S.Tray(TEXT("SetBronze"),TEXT("SetBone"),TEXT("SetOldOak"));
    S.On(TEXT("SetDusk")).Box(P(966,0,160),P(9,1820,790));
    S.On(TEXT("SetSand")).Box(P(378,0,-90),P(1130,1076,22));
    for(double D:{-1.,1.}){
        for(int32 I=0;I<5;++I){
            S.On(I<2?TEXT("SetMoss"):TEXT("SetSootStone")).Box(P(436,D*(342+I*31),-61+I*36),P(893,35,36));
            S.On(TEXT("SetLimestone")).Box(P(436,D*(342+I*31),-47+I*36),P(893,36,3));
        }
        S.On(TEXT("SetRust")).Box(P(665,D*209,117),P(27,29,392));
        S.Box(P(665,D*158,247),P(19,17,156),FRotator(0,0,-D*44));
    }
    S.On(TEXT("SetIronWork")).Box(P(665,0,311),P(35,605,38));
    for(int32 I=0;I<12;++I){
        const double X=117+I*44.;
        S.On(TEXT("SetSlate")).Box(P(X,0,-78),P(9,650,2));
        for(int32 J=-4;J<=4;++J)
            S.On(TEXT("SetAsh")).Box(P(X+19,71*J+I%3*9,-78.9),P(30,63,1),FRotator(0,I%4-2,0));
    }
    CastDock::Skiff(S,P(535,-174,-63),12,TEXT("SetIndigo"),false);
    CastDock::Skiff(S,P(514,172,-63),-9,TEXT("SetGreenGlass"),false);
    CastDock::Skiff(S,P(312,0,-63),-13,TEXT("SetRedLacquer"),true);
    S.On(TEXT("SetRope"));
    TArray<P> Tail;
    for(int32 I=0;I<174;++I){
        const double A=I*UE_DOUBLE_PI/15;
        Tail.Add(P(-7+I*.091,26+3.84*FMath::Cos(A),3.5+3.84*FMath::Sin(A)));
    }
    Tail.Add(P(12,27,.02)); Tail.Add(P(24,35,-.15));
    S.Tube(Tail,.69,9);
    S.On(TEXT("SetGreyWood")).Disk(P(-9,26,3.5),3.25,20,20,FRotator(-90,0,0));
    S.On(TEXT("SetBronze")).Box(P(-2,-26,-.54),P(9,4,.87));
    for(double D:{-1.,1.}) S.Disk(P(-2+D*2.6,-26,-.12),1,2.38,16);
    S.Tube(TArray<P>{P(-9,-26,3.2),P(-6,-26,2.3),P(2,-26,2.3),P(5,-26,3.2)},.94,10);
    S.Beam(P(-31,-27,78),P(1,0,0),FLinearColor(1.f,.78f,.57f),2.56f,181,20,true,.44f);
    S.Lamp(P(287,-56,69),FLinearColor(1.f,.48f,.16f),13,222,8,false,.05f);
    S.Lamp(P(165,94,68),FLinearColor(.46f,.71f,.92f),41,364,12,true);
    S.Beam(P(568,-211,224),P(266,27,-70),FLinearColor(1.f,.55f,.29f),151,617,43,true,1.4f);
    S.Lamp(P(445,153,98),FLinearColor(1.f,.61f,.39f),34,354,18);
}

// 押运队 · 箱号从 16 跳到 18，17 号签在桌上。
void BuildConvoy(FSet& S,int32)
{
    S.Eye=P(-107,-29,55); S.Look=P(265,13,26);
    S.Haze=FLinearColor(.042f,.064f,.136f); S.HazeDensity=.029f;
    S.Ambient=FLinearColor(.43f,.56f,.89f); S.Sky=.27f;
    S.Cloth=TEXT("ClothMirror");
    S.Table(TEXT("SetIronWork"),78,158,6);
    S.Tray(TEXT("SetSlate"),TEXT("SetCopper"),TEXT("SetSteel"));
    S.On(TEXT("SetStars")).Box(P(746,0,200),P(12,1380,820));
    S.On(TEXT("SetSlate")).Box(P(109,0,-102),P(480,943,46));
    S.On(TEXT("SetAsh")).Box(P(452,0,-156),P(331,943,13));
    for(int32 I=-9;I<=9;++I){
        S.On(TEXT("SetOldOak")).Box(P(483,48*I,-146),P(209,21,9));
        S.On(TEXT("SetOchre")).Box(P(328,48*I,-78.8),P(9,38,.5));
    }
    const FRotator Front(90,0,0);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetSteel")).Box(P(482+D*68,0,-136),P(9,941,14));
        for(double Y:{-242.,-157.,157.,242.}){
            const P Wheel(482+D*68,Y,-91);
            S.On(TEXT("SetIronWork")).Disk(Wheel,39,9,32,Front);
            S.On(TEXT("SetRust")).Disk(Wheel-P(8,0,0),18,9,20,Front);
            S.On(TEXT("SetSteel"));
            Hoop(S,Wheel-P(9,0,0),35,35,2.3,Front,32);
        }
    }
    S.On(TEXT("SetIronWork")).Box(P(484,0,-56),P(197,635,19));
    S.Box(P(484,0,178),P(215,654,16),FRotator::ZeroRotator,5);
    S.On(TEXT("SetOldOak")).Box(P(539,0,61),P(96,624,218));
    for(double D:{-1.,1.}){
        S.On(TEXT("SetRust")).Box(P(425,24+D*192,62),P(69,235,216));
        for(int32 I=0;I<10;++I)
            S.On(TEXT("SetIronWork")).Box(P(388,24+D*(78+25*I),62),P(9,6,218));
        for(int32 J=0;J<11;++J)
            S.On(TEXT("SetOldOak")).Box(P(382,24+D*56,160-J*19.8),P(7,95,19.4));
        for(double Y:{13.,100.})
            S.On(TEXT("SetLead")).Box(P(377,24+D*Y,62),P(6,6,217));
        for(double Z:{-39.,159.}){
            S.On(TEXT("SetIronWork")).Box(P(376,24+D*56,Z),P(7,97,10));
            for(int32 K=0;K<6;++K) S.On(TEXT("SetLead")).Disk(P(373,24+D*(16+K*16),Z),1.6,1.7,8,Front);
        }
        S.On(TEXT("SetIronWork")).Box(P(376,24+D*56,62),P(6,8,211),FRotator(0,0,22*D));
        S.On(TEXT("SetSteel")).Tube(TArray<P>{P(375,24+D*15,17),P(366,24+D*15,17),P(366,24+D*15,48),P(375,24+D*15,48)},1.9);
    }
    S.On(TEXT("SetWarmGlow")).Box(P(432,24,56),P(6,44,207));
    S.On(TEXT("SetLead")).Box(P(377,0,170),P(14,632,8));
    for(int32 I=0;I<4;++I){
        const double X=82+I*85.;
        S.On(TEXT("SetIronWork")).Box(P(X,0,157),P(14,732,15));
        for(double D:{-1.,1.}) S.Box(P(X,207*D,40),P(17,17,240));
        for(int32 J=-3;J<=3;++J){
            const double Y=J*78.;
            S.Box(P(X,Y,131),P(9,8,54));
            S.Box(P(X,Y+39,131),P(7,5,87),FRotator(0,0,J%2?58:-58));
        }
        S.Box(P(X,0,106),P(14,724,9));
    }
    S.On(TEXT("SetSlate")).Box(P(112,0,170),P(532,762,12));
    for(int32 I=0;I<12;++I){
        const int32 Number=I<7?10+I:11+I;
        CastDock::Cargo(S,P(242+2*(I/3),-137+55*(I%3),-78+46*(I/3)),Number);
    }
    for(int32 I=0;I<6;++I) CastDock::Cargo(S,P(310,141+56*(I%2),-78+46*(I/2)),23+I);

    const P Axle(184,83,13);
    S.On(TEXT("SetIronWork")).Box(Axle+P(25,0,-86),P(92,87,10));
    for(double X:{5.,51.}){
        S.On(TEXT("SetRust")).Box(Axle+P(X,0,-38),P(8,23,85));
        S.On(TEXT("SetLead")).Disk(Axle+P(X+5,0,0),13,11,20,Front);
    }
    S.On(TEXT("SetRope")).Tube(TArray<P>{Axle+P(25,-20,0),P(209,63,107)},2.15,10);
    S.Spin(Axle,P::ForwardVector,45);
    S.On(TEXT("SetIronWork")).Disk(Axle+P(60,0,0),7,69,24,Front);
    S.Disk(Axle+P(47,0,0),18,38,32,Front);
    for(double X:{11.,48.}) S.On(TEXT("SetRust")).Disk(Axle+P(X,0,0),25,3,32,Front);
    S.On(TEXT("SetRope"));
    TArray<P> Cable;
    for(int32 I=0;I<=240;++I){
        const double A=I*UE_DOUBLE_PI/15;
        Cable.Add(Axle+P(11+I*.142,20*FMath::Cos(A),20*FMath::Sin(A)));
    }
    S.Tube(Cable,2.2,9);
    S.On(TEXT("SetRust")).Gear(Axle,31,27,3.5,5,Front);
    S.On(TEXT("SetIronWork")).Disk(Axle-P(5,0,0),27,2,44,Front);
    S.On(TEXT("SetSteel"));
    Hoop(S,Axle-P(8,0,0),26,26,1.5,Front,44);
    for(int32 I=0;I<6;++I){
        const P Ray(0,FMath::Sin(I*UE_DOUBLE_PI/3),FMath::Cos(I*UE_DOUBLE_PI/3));
        S.Tube(TArray<P>{Axle-P(8,0,0),Axle-P(8,0,0)+Ray*26},1.6,8);
    }
    S.On(TEXT("SetOchre")).Disk(Axle+P(-8,0,22),3.5,14,14,Front);
    S.On(TEXT("SetBronze")).Disk(Axle-P(9,0,0),7,3,12,Front);
    S.Still();
    S.Pose=FTransform(FRotator(-90,13,0),P(-3,-26,-.76));
    CastDock::FreightMark(S,P::ZeroVector,17,.94);
    S.Pose=FTransform::Identity;
    S.On(TEXT("SetRope")).Tube(TArray<P>{P(-5,-29,-.39),P(-9,-30,-.64),P(-12,-27,-.71),P(-11,-23,-.7)},.22,7);
    S.On(TEXT("SetSteel"));
    for(int32 J=0;J<7;++J)
        Hoop(S,P(-11+J*3.2,26+2*FMath::Sin(J*.82),J%2?.1:-.55),2.36,1.1,.41,FRotator(0,22*FMath::Cos(J*.82),J%2?78:0),18);
    S.Beam(P(37,-31,79),P(-1,2,0),FLinearColor(.84f,.87f,1.f),2.83f,182,20,true,.3f);
    S.Beam(P(405,24,86),P(179,52,-75),FLinearColor(1.f,.53f,.21f),93,409,32,true,1.6f);
    S.Lamp(P(351,27,1),FLinearColor(1.f,.38f,.093f),22,232,13);
    S.Lamp(P(132,-123,78),FLinearColor(.34f,.57f,1.f),28,289,11,true);
    S.Lamp(P(105,102,52),FLinearColor(.46f,.72f,1.f),11,208,9);
}

namespace CastStudio
{
// The opening in each paper frame is empty. Both projectors see through to the same linen.
static void Screen(FSet& S,P Top,double Width,double Height)
{
    for(double D:{-1.,1.}){
        const double Y=D*(Width*.5-4);
        S.On(TEXT("SetRope")).Tube(TArray<P>{Top+P(0,Y,0),P(Top.X,Top.Y+Y,185)},.48,6);
        S.On(TEXT("SetBlackCloth")).Box(Top+P(0,Y,-Height*.5),P(.66,8,Height));
        S.On(TEXT("SetBronze")).Box(Top+P(0,Y,0),P(4,6,8));
    }
    for(double Z:{0.,-Height}){
        S.On(TEXT("SetEbony")).Box(Top+P(0,0,Z),P(3,Width+9,4));
        S.On(TEXT("SetBlackCloth")).Box(Top+P(0,0,Z+(Z==0?-5:5)),P(.84,Width,10));
    }
}

static void Tree(FSet& S,P Root)
{
    S.On(TEXT("SetCharcoal"));
    S.Taper(TArray<P>{Root,Root+P(0,7,29),Root+P(0,6,49),Root+P(0,16,73),Root+P(0,12,103),Root+P(0,18,121)},9,.81,8);
    const P2 Leaf[]={{-5,0},{-2,-1.9},{1,-2.3},{6,0},{2,1.6},{-1,2.3}};
    for(int32 I=0;I<6;++I){
        const double D=I%2?1.:-1.;
        const P Joint=Root+P(0,I<2?6:13,34+I*12);
        const P Fork=Joint+P(0,D*(32-I*2),17+I);
        S.Taper(TArray<P>{Joint,Joint+P(0,D*14,8),Fork,Fork+P(0,D*13,21)},4.5,.42,7);
        for(int32 J=0;J<3;++J){
            const P End=Fork+P(0,D*(15-J*9),7+J*8);
            S.Taper(TArray<P>{Fork,Fork+P(0,D*(10-J*6),4+J*3),End},1.73,.22,6);
            for(int32 K=0;K<4;++K){
                const double A=K*1.57+I*.87;
                S.Slab(End+P(0,4*FMath::Sin(A),4*FMath::Cos(A)),Leaf,.45,FRotator(90-FMath::RadiansToDegrees(A),90,90),0);
            }
        }
    }
}

static void Shears(FSet& S,P Screw)
{
    const P2 Blade[]={{-10,-1.2},{-2,-1.65},{4,-1.26},{11,.6},{3,.9},{-10,.85}};
    for(double D:{-1.,1.}){
        const P Joint=Screw+P(D*.43,0,0);
        const P Bow=Joint+P(0,D*4.4,12);
        S.On(TEXT("SetSteel")).Slab(Joint+P(0,-D*1.94,-7),Blade,.66,FRotator(90-D*15,90,90),.1);
        S.On(TEXT("SetBronze")).Tube(TArray<P>{Joint,Joint+P(0,D*2,6),Bow-P(0,0,4)},1.1,9);
        Hoop(S,Bow,5,3.3,.96,FRotator(90,0,0),22);
    }
    S.On(TEXT("SetGilt")).Disk(Screw+P(2,0,0),1.65,4,14,FRotator(90,0,0));
}
}

// 剪影师 · 三层镂空纸屏，一块接影的衬布。
void BuildCutout(FSet& S,int32)
{
    S.Eye=P(-97,9,23); S.Look=P(223,-2,42);
    S.Haze=FLinearColor(.126f,.077f,.118f); S.HazeDensity=.018f;
    S.Ambient=FLinearColor(.74f,.63f,.84f); S.Sky=.18f;
    S.Cloth=TEXT("ClothEmpty");
    S.Table(TEXT("SetEbony"),76,150,6);
    S.Tray(TEXT("SetCarbon"),TEXT("SetBone"),TEXT("SetMirror"));
    S.On(TEXT("SetBlackCloth")).Box(P(168,0,189),P(532,548,9));
    S.On(TEXT("SetGreyWood")).Box(P(168,0,-83),P(532,548,8));
    S.On(TEXT("SetLinen")).Sheet(P(381,0,52),275,537,[](double U,double V){
        return 3*FMath::Cos(V*48)+.85*FMath::Sin(7*U+V*51);
    },FRotator(90,0,0),48);
    for(double D:{-1.,1.}){
        S.On(TEXT("SetCrimson")).Sheet(P(161,D*218,53),267,489,[](double U,double V){
            return (9-U*6)*FMath::Sin(V*98);
        },FRotator(90,D*90,0),72);
        S.On(TEXT("SetIronWork")).Box(P(311,D*178,54),P(17,17,270));
    }

    // Rear panel, a sash with a fanlight.
    CastStudio::Screen(S,P(310,-16,142),272,193);
    const P Sill(310,-20,-43);
    const FRotator Face(90,0,0);
    S.On(TEXT("SetBlackCloth"));
    for(int32 I=-1;I<=1;++I)
        S.Box(Sill+P(0,I*62,54),P(1,I?7:4,110));
    for(double Z:{40.,79.,109.}) S.Box(Sill+P(0,0,Z),P(1,129,5));
    TArray<P> Arch;
    for(int32 I=0;I<=36;++I){
        const double A=I*UE_DOUBLE_PI/36;
        Arch.Add(Sill+P(0,62*FMath::Cos(A),109+62*FMath::Sin(A)));
        if(I%6==0 && I>0 && I<36) S.Tube(TArray<P>{Sill+P(0,0,109),Arch.Last()},1.7,6);
    }
    S.Tube(Arch,3.9,9);

    CastStudio::Screen(S,P(249,55,121),149,149);
    CastStudio::Tree(S,P(249,39,-21));
    const P Rail(186,-43,106);
    S.Swing(P(Rail.X,Rail.Y,185),P::RightVector,3.2f,11.8f,.14f);
    CastStudio::Screen(S,Rail,126,128);
    const P Seat(186,-42,19);
    S.On(TEXT("SetCharcoal")).Box(Seat,P(1,47,5));
    for(double D:{-1.,1.}){
        S.Taper(TArray<P>{Seat+P(0,D*22,-34),Seat+P(0,D*18,0),Seat+P(0,D*21,48)},1.83,2.66,8);
        S.Ball(Seat+P(0,D*21,49),P(.7,3.6,4.3),FRotator::ZeroRotator,12);
    }
    S.Box(Seat+P(0,0,-20),P(.94,40,3));
    S.Box(Seat+P(0,0,41),P(1,42,8));
    for(int32 I=-2;I<=2;++I) S.Box(Seat+P(0,I*6,21),P(.88,2.3,39));
    S.Still();

    // Small profile cut from one piece, hung separately by its oval rim.
    const P Cameo(222,93,56);
    S.On(TEXT("SetBlackCloth")).Tube(TArray<P>{Cameo+P(0,0,24),P(222,93,185)},.65,6);
    Hoop(S,Cameo,24,19,1.63,Face,52);
    const P2 Profile[]={{-15,-6},{-7,-6},{-2,-11},{5,-12},{11,-9},{15,-3},{14,5},{10,9},
        {4,10},{0,14},{-1,10},{-5,10},{-7,8},{-7,4},{-15,5}};
    S.Slab(Cameo,Profile,.69,Face,0);
    S.Slab(Cameo-P(0,0,16),TArray<P2>{{-7,-6},{-3,-12},{3,-7},{4,5},{-2,13},{-7,7}},.74,Face,0);

    S.On(TEXT("SetOldOak")).Box(P(147,-106,32),P(42,78,8));
    for(double Y:{-135.,-76.}) S.Box(P(145,Y,-25),P(10,10,107));
    S.On(TEXT("SetBronze")).Tube(TArray<P>{P(127,-78,33),P(118,-78,33),P(118,-78,36)},1);
    CastStudio::Shears(S,P(121,-82.4,17));
    S.On(TEXT("SetBlankPaper")).Paper(P(-2,-27,-.9),16,10,5);
    const P2 Offcut[]={{-4,-2},{2,-2.4},{5,.2},{2,.85},{1,2.36},{-2,1.7}};
    for(int32 I=0;I<5;++I){
        S.On(TEXT("SetBlackCloth")).Slab(P(-7+I*2.7,-27+I%2,-.63+I*.11),Offcut,.09,FRotator(0,I*38,0),0);
        S.On(TEXT("SetBlankPaper")).Slab(P(-9+I*4,26+I%2*2,-.94+I*.1),Offcut,.09,FRotator(0,I*21,0),0);
    }
    S.Beam(P(11,-27,76),P(0,0,0),FLinearColor(.92f,.84f,1.f),2.29f,162,21,true,.32f);
    S.Beam(P(62,-87,64),P(381,46,51),FLinearColor(1.f,.63f,.41f),86,456,28,true,.58f);
    S.Beam(P(78,113,98),P(381,-75,41),FLinearColor(.52f,.56f,1.f),76,483,29,true,.67f);
    S.Lamp(P(341,21,10),FLinearColor(1.f,.74f,.51f),5,217,18);
    S.Lamp(P(99,-71,53),FLinearColor(.83f,.51f,.37f),2,117,4);
}
}
