#include "RivalDice.h"
#include "DieRelics.h"
#include "DiveWater.h"
#include "FloorDice.h"

namespace DiceTable::RivalCraft
{
using Relics::FPrintPlane;
using P=FVector;

struct FFinish
{
    const TCHAR *Shell,*Trim,*Accent;
    double Cut;
    bool bDarkPips=false;
    const TCHAR* Ink() const {return bDarkPips?TEXT("CastInk"):TEXT("CastIvory");}
    const TCHAR* Seat() const {return bDarkPips?TEXT("CastIvory"):TEXT("CastInk");}
};

// Each pair follows LookOf. Cut is the half-width of a hard face or the
// clipped length at a corner of the rolled guard rim.
static constexpr FFinish Finishes[]={
    {TEXT("Cast13"),TEXT("Brass"),TEXT("Cast17"),.762},
    {TEXT("Cast19"),TEXT("Iron"),TEXT("CastFoam"),.205},
    {TEXT("Cast17"),TEXT("Clockwork"),TEXT("CastInk"),.778},
    {TEXT("Cast09"),TEXT("Cast26"),TEXT("CastFoam"),.344},
    {TEXT("Cast07"),TEXT("Brass"),TEXT("Cast10"),.756},
    {TEXT("Kit119"),TEXT("Night"),TEXT("Pearl"),.315},
    {TEXT("Cast25"),TEXT("Cast17"),TEXT("Wax"),.786},
    {TEXT("Cast18"),TEXT("Iron"),TEXT("Cast23"),.228},
    {TEXT("Cast13"),TEXT("Clockwork"),TEXT("Cast10"),.770},
    {TEXT("Night"),TEXT("Kit117"),TEXT("Pearl"),.277},
    {TEXT("Cast25"),TEXT("Sun"),TEXT("Cast10"),.751},
    {TEXT("RelicBlue"),TEXT("Cast09"),TEXT("CastFoam"),.333},
    {TEXT("Cast17"),TEXT("Cast12"),TEXT("RelicBlack"),.781},
    {TEXT("Kit117"),TEXT("Cast26"),TEXT("RelicStone"),.188},
    {TEXT("Cast13"),TEXT("Cast12"),TEXT("CastIvory"),.791},
    {TEXT("Cast19"),TEXT("Iron"),TEXT("Night"),.163},
    {TEXT("Cast07"),TEXT("Cast15"),TEXT("Cast10"),.774},
    {TEXT("Cast23"),TEXT("Night"),TEXT("Pearl"),.142,true},
    {TEXT("Cast17"),TEXT("Clockwork"),TEXT("Cast21"),.760},
    {TEXT("Cast18"),TEXT("Cast26"),TEXT("CastFoam"),.298},
    {TEXT("Cast13"),TEXT("Cast17"),TEXT("Cast10"),.795},
    {TEXT("Cast23"),TEXT("Kit119"),TEXT("CastInk"),.120,true},
    {TEXT("Cast25"),TEXT("Cast15"),TEXT("Iron"),.769},
    {TEXT("Night"),TEXT("RelicBlue"),TEXT("Cast23"),.245},
    {TEXT("Cast07"),TEXT("Brass"),TEXT("Sun"),.747},
    {TEXT("Cast09"),TEXT("Kit119"),TEXT("Pearl"),.262},
    // Late cast, from the ash sweeper to the silhouette cutter.
#include "RivalCastFinishes.inl"
};
static_assert(UE_ARRAY_COUNT(Finishes)==2*FRivalDie::Rivals);
static_assert(FRivalDie::FirstLook>=FFloorDie::Count);

struct FShell : Relics::FModel
{
    bool bGuard=false;

    // Twelve planar bevels end in eight small, independently lit facets.
    void HardCase(double Span)
    {
        for(int32 I=0;I<6;++I){
            const FPrintPlane F(I);
            Quad(Body,F.At(-Span,-Span),F.At(Span,-Span),F.At(Span,Span),F.At(-Span,Span),F.N);
        }
        Edges([&](P N,P W,P Z){
            const P Mid=N*((Half+Span)*.5),Step=W*((Half-Span)*.5),End=Z*Span;
            Quad(Hardware,Mid-Step-End,Mid+Step-End,Mid+Step+End,Mid-Step+End,N);
        });
        for(double X:{-1.,1.}) for(double Y:{-1.,1.}) for(double Z:{-1.,1.})
            Facet(Hardware,P(X*Half,Y*Span,Z*Span),P(X*Span,Y*Half,Z*Span),P(X*Span,Y*Span,Z*Half),P(X,Y,Z));
    }

    // A recessed field inside a rolled lip, with a separate rounded core.
    void Shield(const FPrintPlane& F,double CornerCut)
    {
        const double End=.783-CornerCut;
        const P X=F.X,Y=F.Y;
        const P Loop[]={.783*X+End*Y,End*X+.783*Y,-End*X+.783*Y,-.783*X+End*Y,
                        -.783*X-End*Y,-End*X-.783*Y,End*X-.783*Y,.783*X-End*Y};
        for(int32 I=0;I<8;++I){
            const P A=Loop[I],B=Loop[(I+1)%8],Out=A+B;
            const auto Step=[&](double R,double H,double NextR,double NextH,P Normal){
                Quad(Hardware,F.C+A*R+F.N*H,F.C+B*R+F.N*H,
                     F.C+B*NextR+F.N*NextH,F.C+A*NextR+F.N*NextH,Normal);
            };
            Facet(Body,F.C,F.C+A*.804,F.C+B*.804,F.N);
            Step(.804,0,.838,.007,F.N-Out);
            Step(.838,.007,.963,.007,F.N);
            Step(.963,.007,1.,-.032,F.N+Out);
            Step(1.,-.032,1.,-.143,Out);
        }
    }

    // The sides sink through both the bare field and the lip.
    void Point(Surface& Part,const FPrintPlane& F,double U,double V,double TipU,double TipV,double Width)
    {
        const P Root=F.At(U,V,.009),Tip=F.At(TipU,TipV,.009);
        const P Side=F.N.Cross(Tip-Root).GetSafeNormal()*(Width*.5);
        const P Ridge=Root+.011*F.N,Drop=.014*F.N;
        for(double D:{-1.,1.}){
            const P Edge=Root+Side*D;
            Facet(Part,Edge,Ridge,Tip,F.N);
            Quad(Part,Edge,Tip,Tip-Drop,Edge-Drop,Side*D);
        }
        Facet(Part,Root-Side,Root+Side,Ridge,Root-Tip);
        Quad(Part,Root-Side,Root+Side,Root+Side-Drop,Root-Side-Drop,Root-Tip);
    }

    static void LoopAt(Surface& Part,FPrintPlane F,double U,double V,double Radius,double Width)
    {
        F.C=F.At(U,V);
        Arc(Part,F,Radius-Width,Radius,.011,0,2.*PI,12);
    }

    // Ward keys and the crossed guards of a lantern.
    void Watch(const FPrintPlane& F)
    {
        for(double S:{-1.,1.}){
            if(!bGuard){
                LoopAt(Hardware,F,-.57*S,.64*S,.103,.034);
                Line(Hardware,F,-.49*S,.64*S,.68*S,.64*S,.062,.010);
                for(int32 J=0;J<3;++J){
                    const double U=(.37+.112*J)*S;
                    Line(Hardware,F,U,.64*S,U,(J==1?.583:.535)*S,.068,.013);
                }
                Line(Detail,F,-.346*S,.58*S,-.346*S,.704*S,.073,.017);
            }else{
                Line(Detail,F,.56*S,-.43,.728*S,.43,.033,.014);
                Line(Detail,F,.728*S,-.43,.56*S,.43,.033,.018);
                for(double D:{-1.,1.})
                    Line(Detail,F,.54*S,.444*D,.74*S,.444*D,.056,.016);
                Quad(Hardware,F.At(-.39,.569*S,.010),F.At(.39,.569*S,.010),
                     F.At(.21,.724*S,.016),F.At(-.21,.724*S,.016),F.N);
                Line(Detail,F,-.15,.67*S,.15,.67*S,.031,.019);
            }
        }
    }

    // A pressure scale with a bent needle, or a dogged helmet port.
    void Diver(const FPrintPlane& F)
    {
        if(!bGuard){
            Arc(Hardware,F,.691,.734,.009,-2.51,2.51,32);
            for(int32 J=-8;J<=8;++J){
                const double A=J*.29;
                Bar(Detail,F.N,F.Dial(J%2?.699:.68,A,.016),F.Dial(.751,A,.016),.026);
            }
            Point(Hardware,F,-.17,-.714,.25,-.565,.113);
            Line(Detail,F,-.39,-.742,.39,-.742,.028,.013);
        }else{
            Arc(Detail,F,.685,.711,.013,0,2.*PI,32);
            for(int32 J=0;J<8;++J){
                const double A=J*PI/4;
                Bar(Hardware,F.N,F.Dial(.679,A,.018),F.Dial(.765,A,.018),.108);
                Bar(Detail,F.N,F.Dial(.704,A,.020),F.Dial(.745,A,.020),.025);
            }
            for(double D:{-1.,1.}) Line(Detail,F,.742*D,-.155,.742*D,.155,.044,.015);
        }
    }

    // Two paper knives. The guard's month registers disagree by half a tooth.
    void Calendar(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double S:{-1.,1.}){
                Point(Hardware,F,-.18*S,.648*S,.71*S,.575*S,.158);
                Line(Detail,F,-.70*S,.648*S,-.18*S,.648*S,.096,.012);
                Line(Hardware,F,-.22*S,.551*S,-.22*S,.733*S,.055,.018);
                for(int32 J=-3;J<=3;++J)
                    Line(Detail,F,.602*S,J*.139,.712*S,J*.139,.046,.008);
            }
        }else{
            for(int32 J=0;J<12;++J){
                const double A=J*PI/6;
                Arc(Detail,F,.688,.709,.012,A-.202,A+.202,3);
                Arc(Detail,F,.733,.755,.013,A+.04,A+.47,3);
                Bar(Hardware,F.N,F.Dial(.682,A,.017),F.Dial(.758,A,.017),.026);
            }
        }
    }

    // Wax runs down two opposing edges. Only one wick burns.
    void Twins(const FPrintPlane& F)
    {
        for(double S:{-1.,1.}){
            if(!bGuard){
                Line(Detail,F,.647*S,-.61*S,.647*S,.277*S,.126,.008);
                Line(Hardware,F,.647*S,.25*S,.622*S,.413*S,.035,.013);
                Line(Hardware,F,.543*S,-.629*S,.742*S,-.629*S,.073,.014);
                for(int32 J=0;J<3;++J){
                    const double U=(.60+.046*J)*S;
                    Line(Detail,F,U,.27*S,U,(.09-.17*(J%2))*S,.033,.017);
                }
            }else{
                FPrintPlane Mirror=F;
                Mirror.C=F.At(.646*S,0);
                TArray<P> WirePath;
                for(int32 J=0;J<=20;++J){
                    const double A=J*PI/10;
                    WirePath.Add(Mirror.At(.081*FMath::Cos(A),.49*FMath::Sin(A),-.004));
                }
                Wire(Detail,WirePath,F.N,.023,6);
                for(double D:{-1.,1.}){
                    Line(Detail,F,.516*S,.542*D,0,.701*D,.032,.014);
                    Point(Hardware,F,.09*S,.664*D,0,.55*D,.061);
                }
            }
        }
        if(!bGuard) Point(Detail,F,.626,.397,.679,.719,.125);
    }

    // The linen binding overlaps at the head of the clapper.
    void Bell(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                Line(Hardware,F,.646*D,-.735*D,.646*D,.56*D,.064,.009);
                Line(Hardware,F,.646*D,.249*D,.646*D,.664*D,.168,.010);
                for(int32 J=0;J<6;++J){
                    const double V=.265+.069*J;
                    Line(Detail,F,.545*D,V*D,.747*D,(V+(J==3?-.046:.057))*D,.046,.016);
                }
                Point(Detail,F,.566*D,.57*D,.311*D,.666*D,.06);
            }
        }else{
            Arc(Detail,F,.683,.718,.013,-.5*PI,.5*PI,24);
            for(double D:{-1.,1.}){
                Line(Detail,F,.698*D,0,.624*D,-.388,.043,.014);
                Point(Detail,F,.624*D,-.378,.71*D,-.546,.068);
            }
            Line(Detail,F,-.599,-.568,.599,-.568,.049,.013);
            Line(Detail,F,-.48,-.64,.48,-.64,.025,.014);
            Line(Hardware,F,0,-.548,0,-.737,.135,.019);
        }
    }

    // A tooth broken at the root and a bite out of the sun's rim.
    void Beast(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                Line(Hardware,F,-.708,.719*D,.708,.719*D,.054,.008);
                for(int32 J=-3;J<=3;++J){
                    const double U=J*.195;
                    if(J==2 && D<0) Point(Hardware,F,U,-.713,U-.024,-.641,.12);
                    else Point(Detail,F,U,.714*D,U+.042*D,(J%2?.539:.591)*D,.143);
                }
            }
        }else{
            Arc(Detail,F,.683,.726,.012,.49,2*PI-.16,34);
            for(int32 J=2;J<16;++J){
                const double A=J*PI/8;
                Bar(Detail,F.N,F.Dial(.713,A,.015),F.Dial(J%2?.749:.775,A,.015),.039);
            }
            for(int32 J=0;J<3;++J)
                Point(Hardware,F,-.084+.161*J,.711,-.063+.161*J,.569+.043*(J%2),.137);
        }
    }

    // A jammed beam over unequal chains, or two loaded pans.
    void Scales(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Line(Hardware,F,-.704,.555*D,.704,.721*D,.05,.011);
                Point(Detail,F,0,.741*D,0,.532*D,.214);
                for(int32 J=0;J<(D<0?4:6);++J)
                    LoopAt(Detail,F,.638*D,.499-J*.167,.092,.03);
                Line(Hardware,F,.54*D,-.496,.733*D,-.496,.06,.013);
            }else{
                for(double X:{-1.,1.})
                    Line(Detail,F,.31*X,.674*D,.523*X,.552*D,.038,.016);
                Line(Detail,F,-.32,.685*D,.32,.685*D,.059,.015);
                for(int32 J=-2;J<=2;++J){
                    const double U=J*.124;
                    Line(Hardware,F,U,.653*D,U,(.538+.027*((J+3)%3))*D,.103,.018);
                }
                Line(Detail,F,.657*D,-.47,.657*D,.47,.027,.014);
            }
        }
    }

    // A sewn button occupies a missing bead. The seal crimps the other pair.
    void Tax(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Line(Hardware,F,-.739,.637*D,.739,.637*D,.028,.007);
                for(int32 J=-3;J<=3;++J){
                    if(J==1 && D>0) continue;
                    const double U=J*.144+(J>0?.135:-.107);
                    Line(Hardware,F,U,.554*D,U,.721*D,.088,.014);
                    Line(Detail,F,U-.028,.64*D,U+.028,.64*D,.017,.018);
                }
            }else{
                TArray<P> Cord;
                for(int32 J=0;J<=24;++J)
                    Cord.Add(F.At(.639*D+.046*FMath::Sin(J*PI/6),-.54+.045*J,-.007));
                Wire(Detail,Cord,F.N,.026,6);
                Line(Detail,F,-.49,.628*D,.49,.628*D,.065,.012);
                Line(Hardware,F,-.133,.634*D,.133,.634*D,.175,.016);
                for(int32 J=-2;J<=2;++J)
                    Line(Detail,F,J*.047,.577*D,J*.047,.69*D,.015,.019);
            }
        }
        if(!bGuard){
            LoopAt(Detail,F,.279,.637,.099,.046);
            for(double D:{-1.,1.}) Line(Detail,F,.244,.637-.033*D,.314,.637+.033*D,.016,.018);
        }
    }

    // A split nib with stripped barbs. Carbon slips past a folded corner.
    void Scribe(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Line(Hardware,F,.643*D,-.54*D,.643*D,.708*D,.028,.008);
                for(int32 J=0;J<9;++J){
                    const double V=-.309+J*.098;
                    if(J!=5) Line(Detail,F,.643*D,V*D,.55*D,(V+.151)*D,.036,.015);
                    Line(Detail,F,.643*D,V*D,.737*D,(V+.182)*D,.03,.014);
                }
                for(double X:{-.04,.04}) Point(Hardware,F,(.643+X)*D,-.477*D,.643*D,-.738*D,.068);
            }else{
                for(int32 J=-2;J<=2;++J){
                    const double V=J*.193;
                    Line(Detail,F,.552*D,V,.677*D,V,.026,.014);
                    Line(Detail,F,.574*D,V-.044,.7*D,V-.044,.015,.015);
                }
                Line(Detail,F,-.491,.576*D,.382,.576*D,.018,.008);
                Line(Detail,F,-.45,.618*D,.431,.618*D,.022,.012);
                Facet(Detail,F.At(.397*D,.729*D,.011),F.At(.725*D,.4*D,.011),F.At(.665*D,.67*D,.019),F.N);
            }
        }
    }

    // The sand channels narrow at different rates. The wheel has lost teeth.
    void Hourglass(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                for(double X:{-1.,1.}) for(double Y:{-1.,1.})
                    Line(Hardware,F,.64*D+.013*X,0,.64*D+.098*X,.496*Y,.022,.012);
                Point(Detail,F,.64*D,.419*D,.64*D,.036*D,.114);
                Point(Detail,F,.64*D,-.454*D,.64*D,-.294*D,.137);
                for(int32 J=0;J<4;++J)
                    Line(Detail,F,.64*D,-.069*J*D,.64*D,-(.069*J+.03)*D,D<0?.018:.032,.016);
                for(double V:{-.514,.514}) Line(Hardware,F,.53*D,V,.75*D,V,.046,.011);
            }
        }else{
            Arc(Detail,F,.684,.709,.012,0,2.*PI,36);
            for(int32 J=0;J<18;++J){
                const double A=J*PI/9;
                if(J==4 || J==5) continue;
                Bar(Detail,F.N,F.Dial(.705,A,.014),F.Dial(.766,A,.014),.082);
            }
            Line(Hardware,F,.63,-.18,.63,.189,.11,.016);
            Line(Detail,F,.57,-.121,.696,-.121,.027,.019);
        }
    }

    // Graphite stops at the eraser sleeve. The blank drawer retains its pull.
    void Wordless(const FPrintPlane& F)
    {
        if(!bGuard){
            for(int32 J=0;J<5;++J){
                const double V=.555+.039*J;
                Line(Detail,F,-.72,V,.24+.11*(J%3),V,.023,.007);
                Line(Hardware,F,-.71,-V,-.18+.048*J,-V,.024,.009);
            }
            Quad(Hardware,F.At(.37,.534,.01),F.At(.57,.743,.01),F.At(.743,.743,.01),F.At(.743,.534,.01),F.N);
            for(int32 J=0;J<6;++J){
                const double U=.074+J*.121;
                Point(Detail,F,U,-.58-.066*(J%2),U+.056,-.708,.041);
            }
        }else{
            for(double D:{-1.,1.}){
                Line(Detail,F,-.493,.603*D,.493,.603*D,.029,.012);
                Line(Detail,F,.61*D,-.48,.61*D,.48,.018,.011);
                Line(Hardware,F,.239*D,-.544,.239*D,-.719,.091,.014);
            }
            Bent(Detail,F,{{-.246,-.578},{-.222,-.68},{-.146,-.714},{.167,-.714},{.213,-.687},{.243,-.578}},.022,-.003);
        }
    }

    // A lever lifts a floorboard. On the reverse gravity runs up the stairs.
    void Inverted(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Quad(Hardware,F.At(-.723,.543*D,.004),F.At(.64,.563*D,.018),
                     F.At(.68,.728*D,.018),F.At(-.723,.73*D,.004),F.N);
                Line(Detail,F,-.629,.621*D,-.574,.669*D,.039,.013);
                Line(Detail,F,.64*D,-.493*D,.64*D,.377*D,.059,.009);
                for(double X:{-.043,.043})
                    Line(Detail,F,.64*D,.353*D,(.64+X)*D,.579*D,.031,.019);
                Point(Hardware,F,-.702*D,.566*D,-.63*D,.269*D,.064);
            }else{
                for(int32 J=0;J<7;++J){
                    const double U=-.481+.14*J,V=.554+.026*J;
                    Line(Detail,F,U*D,V*D,(U+.14)*D,V*D,.035,.014);
                    Line(Detail,F,U*D,V*D,U*D,(V-.052)*D,.024,.015);
                }
                Point(Detail,F,.647*D,.015,.647*D,.24,.09);
                Point(Detail,F,.647*D,-.015,.647*D,-.23,.087);
                Line(Detail,F,.539*D,0,.752*D,0,.019,.017);
            }
        }
    }

    // A snapped coronet, or six seats flanking a slit in the high back.
    void Empty(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Line(Hardware,F,-.707,.554*D,.707,.554*D,.031,.012);
                for(int32 J=-3;J<=3;++J){
                    const double U=J*.203;
                    if(J==2 && D>0) Point(Detail,F,U,.573,U+.03,.622,.158);
                    else Point(Hardware,F,U,.574*D,U,(J%2?.696:.741)*D,.174);
                }
                Line(Detail,F,.675*D,-.454,.675*D,.454,.024,.005);
            }else{
                Line(Detail,F,.659*D,-.459,.659*D,.459,.02,.013);
                for(int32 J=-1;J<=1;++J){
                    const double V=J*.316;
                    Line(Hardware,F,.624*D,V-.116,.624*D,V+.116,.147,.015);
                    Line(Detail,F,.562*D,V-.088,.562*D,V+.088,.026,.019);
                    Line(Detail,F,.562*D,V-.088,.717*D,V-.088,.022,.018);
                }
                Point(Detail,F,.37*D,.548,.049*D,.741,.044);
                Line(Detail,F,.043*D,.554,.043*D,.746,.021,.017);
                Line(Detail,F,.047*D,-.704,.446*D,-.704,.026,.014);
            }
        }
    }

#include "RivalCast.inl"

    void Carve(int32 Look)
    {
        const int32 Offset=Look-FRivalDie::FirstLook;
        const double Cut=Finishes[Offset].Cut;
        bGuard=(Offset%2)!=0;
        if(bGuard) Round(Hardware,.852);
        else HardCase(Cut);
        for(int32 I=0;I<6;++I){
            const FPrintPlane F(I);
            if(bGuard) Shield(F,Cut);
            switch(Offset/2){
            case 0: Watch(F);break;
            case 1: Diver(F);break;
            case 2: Calendar(F);break;
            case 3: Twins(F);break;
            case 4: Bell(F);break;
            case 5: Beast(F);break;
            case 6: Scales(F);break;
            case 7: Tax(F);break;
            case 8: Scribe(F);break;
            case 9: Hourglass(F);break;
            case 10: Wordless(F);break;
            case 11: Inverted(F);break;
            case 12: Empty(F);break;
            case 13: Sweeper(F);break;
            case 14: Netter(F);break;
            case 15: Pawnshop(F);break;
            case 16: Turnstile(F);break;
            case 17: Proofroom(F);break;
            case 18: Paperer(F);break;
            case 19: Mooring(F);break;
            case 20: Convoy(F);break;
            case 21: Cutout(F);break;
            default: checkNoEntry();break;
            }
        }
    }
};

static constexpr int32 PipSides=16;

static void Print(Surface& Ink,Surface& Rim,const FString& Numbers)
{
    DieCraft::Engrave(Ink,&Rim,Numbers,.36,.132,PipSides);
}
}

namespace DiceTable
{
const TCHAR* RivalBody(int32 Look)
{
    return FRivalDie::Is(Look)?RivalCraft::Finishes[Look-FRivalDie::FirstLook].Shell:TEXT("");
}

bool DressRival(UProceduralMeshComponent* Mesh,const FString& Numbers,int32 Look,const FString& PreviousNumbers)
{
    if(!Mesh || !FRivalDie::Is(Look) || Numbers.Len()!=6) return false;
    for(TCHAR Mark:Numbers) if(Mark<'1' || Mark>'9') return false;
    const FName Finish(TEXT("DreamDieFinish"),1+Look*3);
    auto& Tags=Mesh->ComponentTags;
    const int32 Tag=Tags.IndexOfByPredicate([&](FName T){return Finish.IsEqual(T,ENameCase::IgnoreCase,false);});
    const bool Changed=Tag==INDEX_NONE || Tags[Tag]!=Finish;
    if(!Changed && PreviousNumbers==Numbers) return false;

    const auto& Skin=RivalCraft::Finishes[Look-FRivalDie::FirstLook];
    if(Changed){
        if(Tag==INDEX_NONE) Tags.Add(Finish);
        else Tags[Tag]=Finish;
        UDiveWater::SetVariant(Mesh,INDEX_NONE);
        RivalCraft::FShell Piece;
        Piece.Carve(Look);
        Piece.Body.Build(Mesh,0,Skin.Shell);
        Piece.Hardware.Build(Mesh,3,Skin.Trim,true);
        Piece.Detail.Build(Mesh,4,Skin.Accent,true);
    }
    Surface Ink,Rim;
    RivalCraft::Print(Ink,Rim,Numbers);
    Ink.Build(Mesh,1,Skin.Ink());
    if(!Rim.Triangles.IsEmpty()) Rim.Build(Mesh,2,Skin.Seat(),true);
    else if(Mesh->GetProcMeshSection(2)) Mesh->ClearMeshSection(2);
    return true;
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

namespace DiceTable::RivalCraft
{
static bool Valid(const Surface& Part)
{
    const int32 Count=Part.V.Num();
    if(Part.Triangles.IsEmpty() || Part.Triangles.Num()%3 || Part.N.Num()!=Count ||
       Part.UV.Num()!=Count || Part.Tangents.Num()!=Count) return false;
    for(int32 Index:Part.Triangles) if(!Part.V.IsValidIndex(Index)) return false;
    for(int32 I=0;I<Count;++I){
        if(Part.V[I].ContainsNaN() || Part.V[I].GetAbsMax()>Half+.021 ||
           Part.N[I].ContainsNaN() || !Part.N[I].IsNormalized()) return false;
    }
    return true;
}

static bool SameCut(const Surface& A,const Surface& B)
{
    return A.V==B.V && A.Triangles==B.Triangles;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFloorRivalModelsTest,"TheSeventhSide.Floor.RivalModels",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFloorRivalModelsTest::RunTest(const FString& Parameters)
{
    using namespace DiceTable;
    TArray<RivalCraft::FShell> Pieces;
    TSet<FString> Packages;
    for(int32 Rival=0;Rival<FRivalDie::Rivals;++Rival) for(bool Guard:{false,true}){
        const int32 Look=FRivalDie::LookOf(Rival,Guard);
        if(!TestTrue(TEXT("Rival look range"),FRivalDie::Is(Look))) return false;
        const auto& Skin=RivalCraft::Finishes[Look-FRivalDie::FirstLook];
        for(const TCHAR* Worn:{Skin.Shell,Skin.Trim,Skin.Accent,Skin.Seat()})
            Packages.Add(FString::Printf(TEXT("/Game/Dream/M_Worn%s"),Worn));
        Packages.Add(FString::Printf(TEXT("/Game/Dream/M_%s"),Skin.Ink()));

        RivalCraft::FShell Piece;
        Piece.Carve(Look);
        TestEqual(TEXT("Guard rim follows role"),Piece.bGuard,Guard);
        int32 Tris=0;
        for(const Surface* Part:{&Piece.Body,&Piece.Hardware,&Piece.Detail}){
            if(!TestTrue(*FString::Printf(TEXT("Valid rival surface %d"),Look),RivalCraft::Valid(*Part))) return false;
            Tris+=Part->Triangles.Num()/3;
        }
        TestTrue(*FString::Printf(TEXT("Rival shell budget %d"),Look),Tris<=6000);
        for(int32 I=0;I<Pieces.Num();++I){
            const auto& Other=Pieces[I];
            if(RivalCraft::SameCut(Piece.Body,Other.Body) && RivalCraft::SameCut(Piece.Hardware,Other.Hardware) &&
               RivalCraft::SameCut(Piece.Detail,Other.Detail)){
                AddError(FString::Printf(TEXT("Identical rival cuts %d and %d"),Look,FRivalDie::FirstLook+I));
                return false;
            }
        }
        Pieces.Add(MoveTemp(Piece));
    }
    TestEqual(TEXT("Every opponent has an attack and guard pair"),Pieces.Num(),2*FRivalDie::Rivals);
    for(const FString& Path:Packages) TestTrue(*Path,FPackageName::DoesPackageExist(Path));

    // All shells use the same engraving. Verify the printed side as well as the count.
    for(int32 Value=1;Value<=9;++Value){
        Surface Ink,Rim;
        RivalCraft::Print(Ink,Rim,FString::ChrN(6,TCHAR('0'+Value)));
        const int32 PerFace=Value<=6?Value*RivalCraft::PipSides:(Value==7?4:7)*12;
        if(!TestTrue(*FString::Printf(TEXT("Valid engraving %d"),Value),
            RivalCraft::Valid(Ink) && Ink.Triangles.Num()==6*PerFace*3)) return false;
        if(Value<=6){
            TestTrue(TEXT("Every dot has a collar"),RivalCraft::Valid(Rim) && Rim.Triangles.Num()==2*Ink.Triangles.Num());
        }else TestTrue(TEXT("Figures leave no collars"),Rim.Triangles.IsEmpty());
        for(int32 I=0;I<Ink.Triangles.Num();++I){
            const FVector& V=Ink.V[Ink.Triangles[I]];
            const FVector N=DiceTable::Faces[I/(PerFace*3)];
            if(V.Dot(N)<Half-.007 || (V-N*Half).GetAbsMax()>.51){
                AddError(FString::Printf(TEXT("Misplaced rival engraving %d"),Value));
                return false;
            }
        }
    }

    // Reuse one unregistered rack mesh, including a switch with identical numbers.
    auto* Mesh=NewObject<UProceduralMeshComponent>();
    const auto Draw=[&](int32 Kind,const FString& Numbers,const FString& Previous){
        return DressDie(Mesh,Numbers,Kind,EDieGlaze::Neutral,Previous);
    };
    const auto Present=[&](int32 Section){
        const auto* Data=Mesh->GetProcMeshSection(Section);
        return Data && !Data->ProcIndexBuffer.IsEmpty();
    };
    const int32 Attack=FRivalDie::LookOf(0,false),GuardLook=FRivalDie::LookOf(0,true);
    const FString Dots=TEXT("123456"),Figures=TEXT("789987");
    TestTrue(TEXT("Player relic"),Draw(100,Dots,FString()));
    TestTrue(TEXT("Rival replaces relic"),Draw(Attack,Dots,Dots));
    TestTrue(TEXT("Rival sections"),Present(0) && Present(1) && Present(2) && Present(3) && Present(4));
    TestFalse(TEXT("No rebuild for matching print"),Draw(Attack,Dots,Dots));
    TestTrue(TEXT("Role change replaces shell"),Draw(GuardLook,Dots,Dots));
    TestTrue(TEXT("Figures clear old collars"),Draw(GuardLook,Figures,Dots) && !Present(2));
    TestTrue(TEXT("Reprint restores collars"),Draw(GuardLook,Dots,Figures) && Present(2));
    TestTrue(TEXT("Plain die clears fittings"),Draw(0,Dots,Dots) && Present(0) && Present(1) &&
        !Present(2) && !Present(3) && !Present(4));
    TestEqual(TEXT("Single finish tag"),Mesh->ComponentTags.Num(),1);
    return true;
}
#endif
