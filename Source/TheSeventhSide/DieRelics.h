#pragma once

#include "DiceGeometry.h"

// The hollow cases, inserts and reliefs in this file only supply visible
// triangles. Model() remains the sole owner of the 18 mm die's collision hull.
namespace DiceTable::Relics
{
    struct FRecipe
    {
        int32 Id;
        const TCHAR *Case, *Fitting, *Detail, *Seat;
        bool bLight;
        double Pitch;
        int32 Sides;
    };

    constexpr FRecipe Recipes[]={
#define RELIC_CASE(Id,Body,Metal,Detail,Seat,Light,Pitch,Sides) \
        {Id,TEXT(Body),TEXT(Metal),TEXT(Detail),TEXT(Seat),Light,Pitch,Sides}
        RELIC_CASE(  3,"RelicBlue", "Cast18",  "CastFoam",  "CastInk",  true, .443,24),
        RELIC_CASE( 14,"RelicStone","Brass",   "CastInk",   "CastIvory",false,.318,24),
        RELIC_CASE(100,"RelicBlack","Cast26",  "RelicSpark","Iron",     true, .413,24),
        RELIC_CASE(101,"CastGlass", "Brass",   "CastInk",   "CastIvory",false,.406,24),
        RELIC_CASE(102,"RelicBlack","Brass",   "Cast21",    "Brass",    true, .378, 8),
        RELIC_CASE(103,"Cast26",    "Iron",    "Cast17",    "CastInk",  true, .395,24),
        RELIC_CASE(104,"Cast17",    "Iron",    "Cast21",    "CastInk",  true, .372, 8),
        RELIC_CASE(105,"Cast25",    "Brass",   "Cast21",    "Brass",    true, .355,24),
        RELIC_CASE(106,"Cast04",    "CastIvory","Cast17",   "CastInk",  true, .391,24),
        RELIC_CASE(107,"Cast24",    "Iron",    "Cast15",    "CastInk",  true, .377,24),
        RELIC_CASE(108,"RelicStone","CastInk", "Cast12",    "CastIvory",false,.372, 8),
        RELIC_CASE(109,"Cast19",    "Brass",   "Cast17",    "CastInk",  true, .326,24),
        RELIC_CASE(110,"Night",     "Cast26",  "Cast14",    "Iron",     true, .366, 8),
        RELIC_CASE(111,"Cast25",    "Iron",    "Cast10",    "Iron",     true, .369, 8),
        RELIC_CASE(112,"Cast09",    "Iron",    "Cast12",    "CastInk",  true, .379,24),
        RELIC_CASE(113,"RelicFilm", "CastInk", "Cast21",    "Brass",    true, .355,24),
        // Starters. Attack is cast in warm colours, defense in cold ones.
        RELIC_CASE(114,"Kit114",    "Iron",    "CastInk",   "CastInk",  false,.372,24),
        RELIC_CASE(115,"Kit115",    "Brass",   "Cast21",    "CastInk",  true, .372,24),
        RELIC_CASE(116,"Kit116",    "Iron",    "Cast15",    "CastInk",  false,.366,24),
        RELIC_CASE(117,"Kit117",    "CastInk", "Iron",      "CastInk",  true, .377,24),
        RELIC_CASE(118,"Kit118",    "CastInk", "RelicSpark","CastInk",  false,.366, 8),
        RELIC_CASE(119,"Kit119",    "Brass",   "CastIvory", "CastInk",  true, .372,24),
        RELIC_CASE(120,"Cast13",    "Cast15",  "Brass",     "CastInk",  true, .362,24),
        RELIC_CASE(121,"Cast15",    "Iron",    "Brass",     "CastInk",  true, .372, 8),
        RELIC_CASE(122,"Cast25",    "Cast10",  "Cast21",    "CastInk",  true, .366,24),
        RELIC_CASE(123,"Cast17",    "Iron",    "CastInk",   "Brass",    true, .355,24),
        RELIC_CASE(124,"Cast12",    "Iron",    "Cast21",    "CastInk",  true, .355, 8),
        RELIC_CASE(125,"Cast18",    "Brass",   "Cast10",    "CastInk",  true, .334,24),
        RELIC_CASE(126,"RelicBlack","Cast26",  "CastFoam",  "Iron",     true, .358, 8),
        RELIC_CASE(127,"Cast26",    "Brass",   "Iron",      "CastInk",  true, .338,24),
        RELIC_CASE(128,"Cast10",    "Cast17",  "Cast13",    "Brass",    false,.366,24),
        RELIC_CASE(129,"Night",     "CastIvory","CastFoam", "Iron",     true, .358,24)
#undef RELIC_CASE
    };
    inline const FRecipe* Find(int32 Id)
    {
        return Id==3?&Recipes[0]:Id==14?&Recipes[1]:Id>=100 && Id<100+int32(UE_ARRAY_COUNT(Recipes))-2?&Recipes[2+Id-100]:nullptr;
    }

    // Local XY is the printing surface. Distances in this file are centimetres.
    struct FPrintPlane
    {
        FVector N,X,Y,C;
        explicit FPrintPlane(int32 Face)
            : N(Faces[Face]),X(FMath::Abs(N.Z)>.5?FVector::RightVector:FVector::UpVector.Cross(N)),
              Y(N.Cross(X)),C(N*Half) {}
        FVector At(double U,double V,double Lift=0.) const {return C+U*X+V*Y+Lift*N;}
        FVector Dir(double T) const {return FMath::Sin(T)*X+FMath::Cos(T)*Y;}
        FVector Dial(double Radius,double T,double Lift=0.) const {return C+Radius*Dir(T)+Lift*N;}
    };

    struct FModel
    {
        Surface Body,Hardware,Detail;

        // Give every hard cut its own normal. Using the explicitly supplied
        // outside direction also works for recessed and hollow geometry.
        static void Facet(Surface& Part,FVector A,FVector B,FVector C,FVector Outside,
                          const FVector* Fourth=nullptr)
        {
            const FVector X=(B-A).GetSafeNormal();
            FVector Z=X.Cross((Fourth?*Fourth:C)-A).GetSafeNormal();
            const bool Reverse=Z.Dot(Outside)<0;
            if(Reverse) Z=-Z;
            const FVector Y=Z.Cross(X);
            const auto Add=[&](FVector P){
                return Part.Add(P,Z,X,{.5+.55*X.Dot(P),.5+.55*Y.Dot(P)});
            };
            const int32 I=Add(A),J=Add(B),K=Add(C);
            if(Reverse) Part.Tri(I,K,J); else Part.Tri(I,J,K);
            if(Fourth){
                const int32 L=Add(*Fourth);
                if(Reverse) Part.Tri(I,L,K); else Part.Tri(I,K,L);
            }
        }
        static void Quad(Surface& S,FVector A,FVector B,FVector C,FVector D,FVector Outside)
        {
            Facet(S,A,B,C,Outside,&D);
        }

        static void Box(Surface& S,FVector C,FVector X,FVector Y,FVector Z)
        {
            const FVector Axis[]={X,Y,Z};
            for(int32 K=0;K<3;K++){
                const FVector U=Axis[(K+1)%3],V=Axis[(K+2)%3];
                for(double Sign:{-1.,1.}){
                    const FVector N=Axis[K]*Sign,M=C+N;
                    Quad(S,M-U-V,M+U-V,M+U+V,M-U+V,N);
                }
            }
        }

        static void Bar(Surface& S,FVector N,FVector A,FVector B,double Width,double Depth=.012)
        {
            const FVector X=(B-A)*.5,Y=N.Cross(X).GetSafeNormal()*(Width*.5);
            Box(S,(A+B)*.5-N*(Depth*.5),X,Y,N*(Depth*.5));
        }

        static void Line(Surface& S,const FPrintPlane& F,double X0,double Y0,double X1,double Y1,
                         double Width,double Lift=.006)
        {
            Bar(S,F.N,F.At(X0,Y0,Lift),F.At(X1,Y1,Lift),Width);
        }

        static void Arc(Surface& S,const FPrintPlane& F,double Inner,double Outer,double Lift,
                        double Start=0.,double End=2.*PI,int32 Steps=40)
        {
            for(int32 I=0;I<Steps;I++){
                const double A=Start+(End-Start)*I/Steps,B=Start+(End-Start)*(I+1)/Steps;
                const FVector P=F.Dial(Outer,A,Lift),Q=F.Dial(Outer,B,Lift);
                const FVector U=F.Dial(Inner,A,Lift),V=F.Dial(Inner,B,Lift);
                const FVector Radial=F.Dir((A+B)*.5);
                Quad(S,U,V,Q,P,F.N);
                Quad(S,P,Q,Q-.012*F.N,P-.012*F.N,Radial);
                Quad(S,U,V,V-.012*F.N,U-.012*F.N,-Radial);
            }
        }

        // Swept wire for the cable, return spring and clips. A real cylindrical
        // section is essential when the player turns the piece edge-on.
        static void Wire(Surface& S,const TArray<FVector>& Path,FVector N,double Radius,int32 Sides=8)
        {
            int32 Base=S.V.Num();
            const int32 Last=Path.Num()-1;
            for(int32 I=0;I<=Last;I++){
                const FVector T=(Path[FMath::Min(I+1,Last)]-Path[FMath::Max(I-1,0)]).GetSafeNormal();
                const FVector U=T.Cross(N).GetSafeNormal(),V=T.Cross(U);
                for(int32 J=0;J<Sides;J++){
                    const double A=2.*PI*J/Sides;
                    const FVector R=U*FMath::Cos(A)+V*FMath::Sin(A);
                    S.Add(Path[I]+R*Radius,R,T,{I*.06,double(J)/Sides});
                    if(!I) continue;
                    const int32 P=Base+(I-1)*Sides;
                    const int32 A0=P+J,B0=P+(J+1)%Sides;
                    S.Tri(A0,B0,B0+Sides);
                    S.Tri(A0,B0+Sides,A0+Sides);
                }
            }
        }

        static void Round(Surface& S,double Radius=Half)
        {
            check(S.V.IsEmpty());
            RoundedBody(S);
            if(Radius!=Half) for(FVector& P:S.V) P*=Radius/Half;
        }

        // An octagonal riveted plate over a lower, separately shaded core.
        static void Plate(Surface& S,const FPrintPlane& F,double Width,double Clip,double Recess)
        {
            const double End=Width-Clip;
            const FVector X=F.X,Y=F.Y;
            const FVector Rim[]={Width*X+End*Y,End*X+Width*Y,-End*X+Width*Y,-Width*X+End*Y,
                                 -Width*X-End*Y,-End*X-Width*Y,End*X-Width*Y,Width*X-End*Y};
            for(int32 I=0;I<8;I++){
                const FVector A=Rim[I],B=Rim[(I+1)%8],Outside=A+B;
                const FVector P=F.C+.95*A,Q=F.C+.95*B;
                const FVector U=F.C+A-.035*F.N,V=F.C+B-.035*F.N;
                Facet(S,F.C,P,Q,F.N);
                Quad(S,P,Q,V,U,Outside+F.N);
                Quad(S,U,V,F.C+B-Recess*F.N,F.C+A-Recess*F.N,Outside);
            }
        }
        void Plates(double Width,double Clip,double Recess=.16)
        {
            for(int32 I=0;I<6;I++) Plate(Body,FPrintPlane(I),Width,Clip,Recess);
        }

        template<class T> static void Edges(T Build)
        {
            for(int32 I=0;I<3;I++) for(double U:{-1.,1.}) for(double V:{-1.,1.}){
                const FVector A=Faces[I]*U,B=Faces[(I+1)%3]*V;
                Build(A+B,A-B,A.Cross(B));
            }
        }

        // 03. A dried tide mark wraps from the underside onto the blue moulding.
        void Dive()
        {
            Round(Body);
            const FPrintPlane Base(5);
            for(int32 I=0;I<56;I++){
                auto Stain=[&](int32 K,double Expansion,double Lift){
                    const double T=K*2.*PI/56;
                    const double R=.64+.031*FMath::Sin(7*T)+.021*FMath::Cos(5*T)+Expansion;
                    return Base.At(R*FMath::Cos(T),.93*R*FMath::Sin(T),Lift);
                };
                Quad(Hardware,Stain(I,0,.002),Stain(I+1,0,.002),
                     Stain(I+1,-.081,.002),Stain(I,-.081,.002),Base.N);
                if(I%13<9) Quad(Detail,Stain(I,0,.004),Stain(I+1,0,.004),
                               Stain(I+1,-.010,.004),Stain(I,-.010,.004),Base.N);
            }
            for(int32 I=1;I<=4;I++){
                const FPrintPlane F(I);
                auto Wet=[&](int32 J,double Y,double Z){
                    const double X=J/10.-.7;
                    return F.At(X,Y+.021*FMath::Sin(9*X+I)+.009*FMath::Cos(19*X),Z);
                };
                for(int32 J=0;J<14;J++){
                    Quad(Hardware,Wet(J,-.705,.002),Wet(J+1,-.705,.002),
                         Wet(J+1,-.640,.002),Wet(J,-.640,.002),F.N);
                    if((J+I)%7<4) Bar(Detail,F.N,Wet(J,-.64,.004),Wet(J+1,-.64,.004),.009);
                }
            }
        }

        // 14. The hour and minute hands sit under the central pip. The side
        // faces repeat the four cardinal numerals to keep the six face clear.
        void ClockCase()
        {
            Round(Hardware,.825);
            Plates(.806,.355);
            const TCHAR* const Roman[]={TEXT("XII"),TEXT("I"),TEXT("II"),TEXT("III"),
                TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII"),TEXT("VIII"),TEXT("IX"),TEXT("X"),TEXT("XI")};
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Arc(Hardware,F,.742,.760,.006);
                Arc(Detail,F,.596,.606,.003);
                for(int32 H=0;H<12;H++){
                    const double T=2.*PI*H/12.;
                    const FVector Up=F.Dir(T),Right=Up.Cross(F.N);
                    if(I!=0 && H%3){
                        Bar(Detail,F.N,F.Dial(.656,T,.005),F.Dial(.716,T,.005),.021);
                        continue;
                    }
                    const int32 L=FCString::Strlen(Roman[H]);
                    for(int32 J=0;J<L;J++){
                        const TCHAR Ch=Roman[H][J];
                        const FVector M=F.Dial(.674,T,.006)+Right*((J-(L-1)*.5)*.065);
                        const FVector Tip=.048*Up,W=.024*Right;
                        if(Ch=='I') Bar(Detail,F.N,M-Tip,M+Tip,.018);
                        else{
                            const FVector Foot=Ch=='V'?FVector::ZeroVector:W;
                            Bar(Detail,F.N,M-Tip-Foot,M+Tip+W,.016);
                            Bar(Detail,F.N,M-Tip+Foot,M+Tip-W,.016);
                        }
                    }
                }
                if(I==0){
                    for(double Angle:{-1.05,.95}){
                        const FVector Axis=F.Dir(Angle),Stem=Axis.Cross(F.N)*.037;
                        const FVector Pivot=F.At(0,0,.007),End=Pivot+Axis*(Angle<0?.41:.56);
                        Facet(Hardware,Pivot-Stem,Pivot+Stem,End,F.N);
                        Bar(Hardware,F.N,Pivot,End,.017);
                    }
                }
            }
        }

        // 100. Every face sits inside the four open corners of a system window.
        // One face carries the climbing mark. Faces past six print a number.
        void Lone()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double U:{-1.,1.}) for(double V:{-1.,1.}){
                    Line(Hardware,F,.676*U,.676*V,.462*U,.676*V,.034);
                    Line(Hardware,F,.676*U,.676*V,.676*U,.462*V,.034);
                }
            }
            const FPrintPlane F(0);
            for(double H:{.600,.678}) for(double Sign:{-1.,1.})
                Line(Detail,F,Sign*.128,H-.034,0,H+.034,.034,.007);
        }

        // 101. Leave the clear shell unlined so the moving free surface reads
        // through it. A screw plug underneath and a calibrated sight glass.
        void Tank()
        {
            Round(Body);
            for(int32 I=1;I<=4;I++){
                const FPrintPlane F(I);
                Line(Hardware,F,-.706,-.663,.706,-.663,.072);
                Line(Hardware,F,-.706,.663,.706,.663,.035);
                for(int32 J=-4;J<=4;J++){
                    Line(Detail,F,.725,J*.142,J%2?.659:.586,J*.142,.021,.007);
                }
            }
            const FPrintPlane Plug(5);
            Arc(Hardware,Plug,.628,.703,.007);
            for(int32 I=0;I<12;I++){
                const double T=I*PI/6.;
                Bar(Detail,Plug.N,Plug.Dial(.655,T,.011),Plug.Dial(.71,T,.011),.035);
            }
        }

        // 102. A small amber coal is visible through all twelve open seams.
        void Ember()
        {
            Round(Detail,.813);
            Plates(.681,.176,.183);
            Edges([&](FVector N,FVector W,FVector Z){
                Box(Hardware,.791*N,.035*W,.026*N,.781*Z);
                for(double S:{-.55,.55})
                    Box(Hardware,.791*N+S*Z,.109*W,.015*N,.044*Z);
            });
        }

        // 103. Two steel plates meet at a misaligned, hand-tinned joint.
        void Solder()
        {
            Round(Body);
            for(int32 I=1;I<=4;I++){
                const FPrintPlane F(I);
                Line(Detail,F,-.19,-.716,-.157,.716,.115,.003);
                TArray<FVector> Weld;
                for(int32 J=0;J<=24;J++)
                    Weld.Add(F.At(-.178+.013*FMath::Sin(2.2*J+I),-.72+.06*J,-.027+.003*FMath::Sin(4.*J)));
                Wire(Hardware,Weld,F.N,.044);
                for(int32 K=0;K<6;K++)
                    Line(Hardware,F,-.255,-.58+.22*K,-.102,-.56+.22*K,.023,.009);
            }
        }

        // 104. Fire is visible through a bank of tilted, backwards-facing fins.
        void Backdraft()
        {
            Round(Detail,.794);
            Plates(.671,.139,.182);
            Edges([&](FVector N,FVector W,FVector Z){
                for(int32 I=-3;I<=3;I++){
                    const FVector Pivot=.763*N+I*.189*Z;
                    Box(Hardware,Pivot,.092*W,.037*N+.075*Z,.009*N-.009*Z);
                }
            });
        }

        // 105. A broken tooth, split coronet and a hot fracture through the seat.
        void Throne()
        {
            Round(Detail,.806);
            Plates(.758,.338);
            Edges([&](FVector N,FVector W,FVector Z){
                Box(Hardware,.787*N,.055*W,.021*N,.745*Z);
                for(int32 I=-2;I<=2;I++){
                    if(I==1) continue;
                    const FVector Root=.792*N+.236*I*Z,Peak=Root+.068*N;
                    Facet(Hardware,Root-.098*Z+.056*W,Root+.098*Z+.056*W,Peak,N);
                    Facet(Hardware,Root-.098*Z-.056*W,Root+.098*Z-.056*W,Peak,N);
                    for(double S:{-.098,.098})
                        Facet(Hardware,Root+S*Z-.056*W,Root+S*Z+.056*W,Peak,N);
                }
            });
            const FPrintPlane F(0);
            const FVector Damage[]={F.At(-.44,-.628,.004),F.At(-.23,-.428,.004),
                F.At(-.327,-.293,.004),F.At(.24,.188,.004),F.At(.16,.39,.004),F.At(.41,.643,.004)};
            for(int32 I=1;I<6;I++) Bar(Detail,F.N,Damage[I-1],Damage[I],.02);
        }

        // 106. The red anti-fouling line and white draught marks wrap the hull.
        void Draught()
        {
            Round(Body);
            for(int32 I=1;I<=4;I++){
                const FPrintPlane F(I);
                Line(Detail,F,-.737,-.643,.737,-.643,.146,.004);
                Line(Hardware,F,-.737,-.55,.737,-.55,.019,.006);
                Line(Hardware,F,-.703,-.691,-.703,.674,.022);
                for(int32 Mark=0;Mark<13;Mark++){
                    const double H=-.652+Mark*.108;
                    Line(Hardware,F,-.705,H,Mark%3?-.635:-.557,H,.025,.007);
                }
            }
        }

        // 107. Twin laid ropes pass through opposite sides of a forged shackle.
        void Cable()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double S:{-1.,1.}){
                    for(double Twist:{-1.,1.}){
                        TArray<FVector> Strand;
                        for(int32 J=0;J<=42;J++){
                            const double T=J*PI/4.;
                            Strand.Add(F.At(S*.657+Twist*.025*FMath::Sin(T),
                                            -.712+J*1.424/42.,-.035+Twist*.024*FMath::Cos(T)));
                        }
                        Wire(Detail,Strand,F.N,.026,6);
                    }
                    Box(Hardware,F.At(S*.657,.05,-.006),F.X*.072,F.Y*.141,F.N*.023);
                }
                TArray<FVector> Hook;
                for(int32 J=0;J<=16;J++){
                    const double T=J*PI/16.;
                    Hook.Add(F.At(-.144*FMath::Cos(T),.512+.164*FMath::Sin(T),-.024));
                }
                Wire(Hardware,Hook,F.N,.042);
                Line(Hardware,F,-.201,.505,.20,.505,.064,.012);
            }
        }

        // 108. Squared stone ballast under two broad iron straps and bolt heads.
        void Ballast()
        {
            Round(Hardware,.843);
            Plates(.808,.102,.13);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double S:{-1.,1.}){
                    Box(Hardware,F.At(.649*S,0,-.016),F.X*.072,F.Y*.777,F.N*.022);
                    for(double V:{-.52,.52})
                        Box(Detail,F.At(.649*S,V,.009),F.X*.036,F.Y*.036,F.N*.007);
                }
            }
        }

        // 109. Compass rose, fixed red north and a clockwise sweep on its bezel.
        void Compass()
        {
            Round(Hardware,.811);
            Plates(.818,.358);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Arc(Hardware,F,.710,.747,.006);
                for(int32 K=0;K<32;K++){
                    const double T=K*PI/16.;
                    if(K%8==0){
                        Facet(K==0?Detail:Hardware,F.Dial(.574,T,.006),F.Dial(.687,T-.11,.006),
                              F.Dial(.687,T+.11,.006),F.N);
                    }else{
                        Bar(Hardware,F.N,F.Dial(K%2?.673:.623,T,.007),F.Dial(.704,T,.007),.018);
                    }
                }
                if(I==0){
                    for(double S:{-1.,1.}){
                        const FVector Tip=F.At(0,S*.553,.007);
                        Facet(S>0?Detail:Hardware,F.At(-.103,0,.007),F.At(.103,0,.007),Tip,F.N);
                    }
                }
            }
        }

        // 110. The double dark slide exposes a recessed strip of latent image.
        void ShadowBox()
        {
            Round(Detail,.807);
            Plates(.713,.092,.163);
            Edges([&](FVector N,FVector W,FVector Z){
                for(double Side:{-.053,.053})
                    Box(Hardware,.790*N+Side*W,.011*W,.036*N,.726*Z);
            });
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double U:{-1.,1.}) for(double V:{-1.,1.}){
                    Line(Hardware,F,.599*U,.599*V,.348*U,.599*V,.039);
                    Line(Hardware,F,.599*U,.599*V,.599*U,.348*V,.039);
                }
                if(I==0){
                    Arc(Hardware,F,.302,.339,.006);
                    Arc(Detail,F,.382,.420,.007,PI*.12,PI*1.76,24);
                }
            }
        }

        // 111. A sharpened guillotine edge divides a strip of discarded leader.
        void Cutter()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Line(Detail,F,-.692,.61,.046,.61,.111,.003);
                Line(Detail,F,.151,.576,.692,.542,.109,.003);
                const FVector Point=F.At(.174,-.68,.006);
                const FVector Spine=F.At(.153,.657,.014);
                Facet(Hardware,F.At(.126,.720,.004),Spine,Point,F.N);
                Facet(Hardware,F.At(.24,.720,.003),Spine,Point,F.N);
                Box(Hardware,F.At(.18,.597,.004),F.X*.094,F.Y*.056,F.N*.009);
                Line(Hardware,F,-.715,-.647,.715,-.647,.038,.004);
                for(int32 J=0;J<8;J++)
                    Line(Hardware,F,-.65+J*.18,-.672,-.65+J*.18,-.583,.022,.006);
            }
        }

        // 112. Two wire jaws and a small return spring grip each wet plate.
        void Clip()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double Side:{-1.,1.}){
                    TArray<FVector> Jaw;
                    Jaw.Add(F.At(.47*Side,-.688,-.018));
                    Jaw.Add(F.At(.643*Side,-.56,-.018));
                    Jaw.Add(F.At(.643*Side,.51,-.018));
                    Jaw.Add(F.At(.53*Side,.635,-.018));
                    Jaw.Add(F.At(0,.635,-.018));
                    Wire(Hardware,Jaw,F.N,.035);
                    Box(Detail,F.At(.64*Side,-.32,-.009),F.X*.066,F.Y*.105,F.N*.026);
                }
                TArray<FVector> Spring;
                for(int32 J=0;J<=48;J++){
                    const double T=2.*PI*J/8.;
                    Spring.Add(F.At(-.154+J*.308/48,.635+.053*FMath::Sin(T),-.038+.042*FMath::Cos(T)));
                }
                Wire(Detail,Spring,F.N,.014,6);
            }
        }

        // 113. A strip of seven film windows, with only the last exposure lit.
        void SeventhNegative()
        {
            Round(Hardware,.818);
            Plates(.794,.178);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double S:{-1.,1.}){
                    Line(Hardware,F,.602*S,-.612,.602*S,.612,.018,.004);
                    for(int32 J=0;J<7;J++){
                        const double V=-.543+.181*J;
                        Box(J==6?Detail:Hardware,F.At(S*.684,V,-.001),F.X*.042,F.Y*.053,F.N*.008);
                    }
                }
                for(double S:{-1.,1.}){
                    Line(Detail,F,.526*S,-.666,.263*S,-.666,.012);
                    Line(Hardware,F,.534*S,.666,.28*S,.666,.027);
                }
            }
        }

        // A run of wire given as points on one face.
        void Bent(Surface& S,const FPrintPlane& F,std::initializer_list<FVector2D> Points,double Radius,double Lift)
        {
            TArray<FVector> Path;
            for(const auto& P:Points) Path.Add(F.At(P.X,P.Y,Lift));
            Wire(S,Path,F.N,Radius);
        }

        // 114. Wick shears: one sprung bow of iron, two blades, soot at the tips.
        void Shears()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                TArray<FVector> Bow;
                Bow.Add(F.At(-.655,.30,-.012));
                for(int32 J=0;J<=24;J++){
                    const double T=J*PI/24.;
                    Bow.Add(F.At(-.655*FMath::Cos(T),-.05-.655*FMath::Sin(T),-.012));
                }
                Bow.Add(F.At(.655,.30,-.012));
                Wire(Hardware,Bow,F.N,.030);
                for(double S:{-1.,1.}){
                    const FVector Tip=F.At(.571*S,.752,.008),Spine=F.At(.640*S,.36,.016);
                    Facet(Hardware,F.At(.725*S,.27,.004),Spine,Tip,F.N);
                    Facet(Hardware,F.At(.560*S,.27,.004),Spine,Tip,F.N);
                    Line(Detail,F,.602*S,.60,.570*S,.755,.047,.013);
                    Line(Detail,F,.690*S,.64,.655*S,.76,.021,.004);
                }
            }
        }

        // 115. A wall niche on every side: arch, two posts, a sill and its flame.
        void LampNiche()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Arc(Hardware,F,.628,.690,.010,-.5*PI,.5*PI,28);
                for(double S:{-1.,1.}){
                    Box(Hardware,F.At(.659*S,-.30,0),F.X*.031,F.Y*.30,F.N*.010);
                    Box(Hardware,F.At(.659*S,-.60,.004),F.X*.052,F.Y*.030,F.N*.013);
                }
                Box(Hardware,F.At(0,-.684,.002),F.X*.734,F.Y*.036,F.N*.014);
                for(double S:{-1.,1.}){
                    Facet(Detail,F.At(0,-.532,.006),F.At(.030*S,-.592,.006),F.At(0,-.648,.006),F.N);
                    Facet(Detail,F.At(.705*S,.60,.006),F.At(.605*S,.70,.006),F.At(.700*S,.695,.006),F.N);
                }
            }
        }

        // 116. Two barbed irons lie nose to tail, each with a lashing of cord.
        void Harpoon()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double S:{-1.,1.}){
                    auto At=[&](double U,double V,double Lift){return F.At(S*(-.655+U),S*V,Lift);};
                    const FVector Ends[]={At(0,-.735,-.010),At(0,-.1,-.010),At(0,.56,-.010)};
                    Wire(Hardware,TArray<FVector>(Ends,3),F.N,.026);
                    Facet(Hardware,At(-.066,.52,.004),At(0,.50,.017),At(0,.765,.006),F.N);
                    Facet(Hardware,At(.066,.52,.004),At(0,.50,.017),At(0,.765,.006),F.N);
                    Facet(Hardware,At(0,.44,.004),At(0,.55,.014),At(.092,.36,.005),F.N);
                    for(int32 J=0;J<7;J++)
                        Bar(Detail,F.N,At(-.043,-.47+J*.052,.019),At(.043,-.445+J*.052,.019),.030,.040);
                }
            }
        }

        // 117. Four hull planks to a side. Pitch shows between them.
        void HullPlank()
        {
            Round(Hardware,.872);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 J=0;J<4;J++){
                    const double U=-.585+.39*J;
                    // One plank per side has been replaced and sits a little proud.
                    const double Lift=J==(I+1)%4?-.042:-.050;
                    Box(Body,F.At(U,0,Lift),F.X*.181,F.Y*(J%2?.772:.756),F.N*.050);
                    for(double V:{-.684,.684})
                        Box(Detail,F.At(U+(J%2?.07:-.07),V,.004),F.X*.024,F.Y*.024,F.N*.007);
                }
            }
        }

        // 118. A ribbon of magnesium folded over a black flash pan.
        void Magnesium()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 J=0;J<11;J++){
                    const double U=-.605+J*.11;
                    Line(Detail,F,U,J%2?.735:.590,U+.11,J%2?.590:.735,.032,.012);
                }
                Box(Hardware,F.At(0,-.655,.001),F.X*.62,F.Y*.062,F.N*.009);
                for(double S:{-1.,1.}){
                    Box(Hardware,F.At(.638*S,-.600,.003),F.X*.026,F.Y*.116,F.N*.014);
                    Line(Hardware,F,.690*S,-.40,.690*S,.735,.026);
                }
                Line(Detail,F,-.30-.03*I,-.655,.21,-.655,.026,.014);
            }
        }

        // 119. Darkroom cloth: a sewn hem, one turned corner and two brass grips.
        void DarkCloth()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 J=0;J<9;J++){
                    const double T=-.60+J*.15;
                    if(J<7) Line(Detail,F,T,-.665,T+.086,-.665,.023,.006);
                    Line(Detail,F,-.665,T-.043,-.665,T+.043,.023,.006);
                    if(J>1) Line(Detail,F,.665,T-.043,.665,T+.043,.023,.006);
                }
                Facet(Body,F.At(.435,-.745,.006),F.At(.745,-.435,.006),F.At(.560,-.560,.018),F.N);
                Facet(Hardware,F.At(.435,-.745,.004),F.At(.745,-.435,.004),F.At(.735,-.735,.002),F.N);
                for(double S:{-1.,1.}){
                    Box(Hardware,F.At(.36*S,.668,.004),F.X*.090,F.Y*.060,F.N*.014);
                    for(int32 J=-2;J<=2;J++)
                        Box(Hardware,F.At(.36*S+J*.036,.594,.001),F.X*.010,F.Y*.028,F.N*.013);
                }
            }
        }

        // 120. A wicker creel. The willow runs over and under its uprights.
        void Creel()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 Row=0;Row<4;Row++){
                    TArray<FVector> Cane;
                    const double V=Row<2?.580+.086*Row:-.580-.086*(Row-2);
                    for(int32 J=0;J<=36;J++){
                        const double U=-.72+J*.04;
                        Cane.Add(F.At(U,V,-.026+.013*FMath::Cos(U*PI/.16+Row*PI)));
                    }
                    Wire(Hardware,Cane,F.N,.031,6);
                }
                for(int32 J=0;J<10;J++) for(double S:{-1.,1.})
                    Line(Hardware,F,-.72+J*.16,S*.535,-.72+J*.16,S*.742,.036,.004);
                Box(Detail,F.At(.0,.622,.004),F.X*.058,F.Y*.090,F.N*.016);
            }
        }

        // 121. A drawer front with an iron edge, a card frame and a bail pull.
        void Drawer()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double S:{-1.,1.}){
                    Line(Hardware,F,S*.722,-.735,S*.722,.735,.046);
                    Line(Hardware,F,-.745,S*.722,.745,S*.722,.046);
                }
                Line(Detail,F,-.24,.665,.24,.665,.022);
                Line(Detail,F,-.24,.560,.24,.560,.022);
                for(double S:{-1.,1.}) Line(Detail,F,.24*S,.56,.24*S,.665,.022);
                Bent(Detail,F,{{-.150,-.545},{-.150,-.622},{-.110,-.664},{.110,-.664},{.150,-.622},{.150,-.545}},.024,-.008);
                for(double S:{-1.,1.}) Box(Detail,F.At(.150*S,-.545,.002),F.X*.040,F.Y*.032,F.N*.014);
            }
        }

        // 122. Slow match wound round three edges. The loose end is still burning.
        void Fuse()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                TArray<FVector2D> Way;
                for(int32 J=0;J<=16;J++) Way.Add({-.655+.012*FMath::Sin(J*1.9),-.72+J*.080});
                for(int32 J=1;J<=6;J++){const double T=J*PI/12.;Way.Add({-.575-.080*FMath::Cos(T),.560+.090*FMath::Sin(T)});}
                for(int32 J=1;J<=14;J++) Way.Add({-.575+J*.082,.650+.012*FMath::Sin(J*2.1)});
                for(int32 J=1;J<=6;J++){const double T=J*PI/12.;Way.Add({.573+.082*FMath::Sin(T),.560+.090*FMath::Cos(T)});}
                for(int32 J=1;J<=8+(I%3);J++) Way.Add({.655+.012*FMath::Sin(J*2.3),.560-J*.090});
                for(double Twist:{-1.,1.}){
                    TArray<FVector> Strand;
                    for(int32 J=0;J<Way.Num();J++){
                        const double T=J*1.05;
                        Strand.Add(F.At(Way[J].X+Twist*.017*FMath::Sin(T),Way[J].Y+Twist*.017*FMath::Sin(T),-.024+Twist*.014*FMath::Cos(T)));
                    }
                    Wire(Hardware,Strand,F.N,.027,6);
                }
                const FVector2D End=Way.Last();
                Box(Detail,F.At(End.X,End.Y-.035,-.004),F.X*.031,F.Y*.043,F.N*.020);
                for(double S:{-1.,0.,1.}) Line(Detail,F,End.X+.012*S,End.Y-.088,End.X+.045*S,End.Y-.138-.02*(S==0),.013,.008);
            }
        }

        // 123. A returns box: a hooded slot at the top and a riveted tin edge.
        void ReturnBox()
        {
            Round(Hardware,.835);
            Plates(.792,.118,.10);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Line(Detail,F,-.50,.612,.50,.612,.078,.003);
                Facet(Hardware,F.At(-.555,.735,.004),F.At(.555,.735,.004),F.At(.520,.655,.019),F.N);
                Facet(Hardware,F.At(-.555,.735,.004),F.At(-.520,.655,.019),F.At(.520,.655,.019),F.N);
                Line(Hardware,F,-.52,.655,.52,.655,.020,.018);
                for(int32 J=-3;J<=3;J++)
                    Box(Hardware,F.At(J*.2,-.680,.002),F.X*.021,F.Y*.021,F.N*.012);
            }
        }

        // 124. A tinder box: hinged lid, hasp, and the coal showing in the seam.
        void EmberBox()
        {
            Round(Detail,.812);
            Plates(.748,.085,.17);
            Edges([&](FVector N,FVector W,FVector Z){
                for(double S:{-.52,.52}){
                    Box(Hardware,.812*N+S*Z,.030*W,.030*N,.120*Z);
                    for(int32 J=-1;J<=1;J++) Box(Hardware,.832*N+(S+J*.078)*Z,.044*W,.018*N,.026*Z);
                }
            });
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                Box(Hardware,F.At(0,.632,.002),F.X*.082,F.Y*.090,F.N*.014);
                Line(Detail,F,0,.590,0,.668,.024,.019);
                for(double S:{-1.,1.}) Line(Hardware,F,.18*S,-.655,.60*S,-.655,.026);
            }
        }

        // 125. A coiled tow line held by four brass eyes.
        void TowRope()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(double Twist:{-1.,1.}){
                    TArray<FVector> Strand;
                    for(int32 J=0;J<=72;J++){
                        const double T=J*2.*PI/72,Lay=J*.92;
                        Strand.Add(F.Dial(.684+Twist*.021*FMath::Sin(Lay),T,-.022+Twist*.014*FMath::Cos(Lay)));
                    }
                    Wire(Detail,Strand,F.N,.027,6);
                }
                for(int32 J=0;J<4;J++){
                    const double T=J*PI/2.;
                    const FVector Out=F.Dir(T),Side=Out.Cross(F.N);
                    Box(Hardware,F.Dial(.684,T,.004),Out*.066,Side*.030,F.N*.016);
                }
            }
        }

        // 126. Burst frames slip a little further with each exposure.
        void BurstCamera()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 K=0;K<3;K++){
                    const double E=.560+.056*K,Slip=.018*K;
                    for(double S:{-1.,1.}){
                        Surface& Part=K==2?Detail:Hardware;
                        Line(Part,F,S*E+Slip,S*E,S*E+Slip,S*(E-.20-.05*K),.022,.004+.002*K);
                        Line(Part,F,S*E+Slip,S*E,S*(E-.20-.05*K)+Slip,S*E,.022,.004+.002*K);
                    }
                }
                for(int32 J=0;J<8;J++) for(double S:{-1.,1.})
                    Box(Hardware,F.At(-.595+J*.17,S*.728,.001),F.X*.036,F.Y*.022,F.N*.008);
            }
        }

        // 127. A door knocker. The plate under its ring is worn bright.
        void Knocker()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                TArray<FVector> Ring;
                for(int32 J=0;J<=48;J++){
                    const double T=J*2.*PI/48;
                    Ring.Add(F.At(.645*FMath::Sin(T),-.028+.645*FMath::Cos(T),-.022));
                }
                Wire(Hardware,Ring,F.N,.038);
                Box(Hardware,F.At(0,.640,.002),F.X*.150,F.Y*.075,F.N*.017);
                Box(Hardware,F.At(0,.700,.002),F.X*.085,F.Y*.045,F.N*.013);
                Box(Detail,F.At(0,-.690,.001),F.X*.130,F.Y*.045,F.N*.018);
                for(double S:{-1.,1.}) Box(Detail,F.At(.110*S,.640,.013),F.X*.017,F.Y*.017,F.N*.007);
            }
        }

        // 128. An empty bag: gathered cloth, a slack drawstring, a patched base.
        void EmptyBag()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                TArray<FVector> Cord;
                for(int32 J=0;J<=40;J++){
                    const double U=-.72+J*.036;
                    Cord.Add(F.At(U,.592+.018*FMath::Sin(J*.9+I),-.016+.012*FMath::Cos(J*.9)));
                }
                Wire(Hardware,Cord,F.N,.026,6);
                for(int32 J=0;J<13;J++){
                    const double U=-.66+J*.11;
                    Line(Detail,F,U*.94,.640,U,.752,.020,.005);
                }
                for(double S:{-1.,1.}){
                    Bent(Hardware,F,{{.62*S,.58},{.672*S,.45},{.648*S,.32},{.680*S,.20}},.018,-.006);
                    Box(Hardware,F.At(.680*S,.165,-.004),F.X*.032,F.Y*.038,F.N*.020);
                }
                for(int32 J=0;J<8;J++) Line(Detail,F,-.52+J*.14,-.700,-.47+J*.14,-.610,.018,.005);
                Line(Detail,F,-.60,-.655,.60,-.655,.014,.004);
            }
        }

        // 129. Carbon paper: three sheets slipped out of line under one clip.
        void CarbonPaper()
        {
            Round(Body);
            for(int32 I=0;I<6;I++){
                const FPrintPlane F(I);
                for(int32 K=0;K<3;K++){
                    const double E=.612+.048*K,Slip=.022*K,Lift=.003+.0025*K;
                    Surface& Part=K==1?Hardware:Detail;
                    Line(Part,F,-E+.10+Slip,-E,E,-E,.017,Lift);
                    Line(Part,F,E,-E,E,E-.16-Slip,.017,Lift);
                }
                Box(Hardware,F.At(-.18,.682,.002),F.X*.235,F.Y*.034,F.N*.016);
                for(double S:{-1.,1.}) Box(Detail,F.At(-.18+.155*S,.682,.015),F.X*.022,F.Y*.018,F.N*.006);
                Line(Hardware,F,-.716,-.505,-.505,-.716,.030,.007);
                for(int32 J=0;J<6;J++) Line(Detail,F,-.700,-.340+J*.125,-.632,-.340+J*.125,.012,.004);
            }
        }

        void Sculpt(int32 Kind)
        {
            switch(Kind){
                case   3: Dive();break;
                case  14: ClockCase();break;
                case 100: Lone();break;
                case 101: Tank();break;
                case 102: Ember();break;
                case 103: Solder();break;
                case 104: Backdraft();break;
                case 105: Throne();break;
                case 106: Draught();break;
                case 107: Cable();break;
                case 108: Ballast();break;
                case 109: Compass();break;
                case 110: ShadowBox();break;
                case 111: Cutter();break;
                case 112: Clip();break;
                case 113: SeventhNegative();break;
                case 114: Shears();break;
                case 115: LampNiche();break;
                case 116: Harpoon();break;
                case 117: HullPlank();break;
                case 118: Magnesium();break;
                case 119: DarkCloth();break;
                case 120: Creel();break;
                case 121: Drawer();break;
                case 122: Fuse();break;
                case 123: ReturnBox();break;
                case 124: EmberBox();break;
                case 125: TowRope();break;
                case 126: BurstCamera();break;
                case 127: Knocker();break;
                case 128: EmptyBag();break;
                case 129: CarbonPaper();break;
                default: checkNoEntry();break;
            }
        }
    };
}
