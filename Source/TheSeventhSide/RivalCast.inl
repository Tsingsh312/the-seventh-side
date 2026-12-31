    // Half the straw ends at the binding. One corner of the pan curls back.
    void Sweeper(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                Line(Hardware,F,-.707*D,.642*D,.136*D,.642*D,.069,.008);
                for(int32 J=-3;J<=3;++J){
                    const double U=J>0?.208+.038*J:(J%2?.689:.718);
                    Line(Hardware,F,.081*D,(.642+.014*J)*D,U*D,(.642+.031*J)*D,.026,.010);
                }
                for(double U:{.077,.137})
                    Line(Detail,F,U*D,.563*D,(U+.028)*D,.721*D,.038,.016);
                Point(Detail,F,.151*D,.686*D,.34*D,.732*D,.036);
            }
        }else{
            for(double D:{-1.,1.}){
                Line(Detail,F,.567*D,.569,.696*D,-.566,.047,.012);
                Line(Detail,F,.57*D,.569,.067*D,.638,.043,.013);
            }
            Line(Hardware,F,0,.542,0,.743,.164,.015);
            Line(Detail,F,0,.579,0,.738,.051,.019);
            Quad(Detail,F.At(-.698,-.548,.010),F.At(-.612,-.692,.010),
                 F.At(.485,-.692,.010),F.At(.696,-.548,.010),F.N);
            Facet(Hardware,F.At(.447,-.682,.011),F.At(.691,-.548,.011),F.At(.49,-.539,.020),F.N);
            Line(Detail,F,.492,-.546,.552,-.642,.034,.019);
        }
    }

    // A forked bone shuttle trails a broken thread. A heavier knot closes one mesh.
    void Netter(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                Point(Hardware,F,.317*D,.643*D,.73*D,.643*D,.184);
                for(double V:{.576,.71})
                    Line(Hardware,F,-.61*D,V*D,.326*D,V*D,.044,.009);
                Point(Hardware,F,-.341*D,.643*D,.227*D,.643*D,.076);
                for(int32 J=0;J<4;++J){
                    const double U=-.364+.12*J;
                    Line(Detail,F,U*D,.545*D,(U+.097)*D,.74*D,.041,.017);
                }
                Line(Detail,F,-.36*D,.552*D,-.556*D,.643*D,.032,.014);
                Point(Detail,F,-.622*D,.649*D,-.736*D,.594*D,.033);
            }
        }else{
            for(double D:{-1.,1.}) for(int32 J=0;J<4;++J){
                const double U=-.384+.256*J;
                const bool bMended=D>0 && J==2;
                for(double S:{-1.,1.}){
                    Line(Detail,F,U,.725*D,U+.128*S,.637*D,bMended?.051:.025,.011);
                    Line(Detail,F,U+.128*S,.637*D,U,.553*D,bMended?.051:.025,.012);
                }
            }
            Line(Hardware,F,.222,.611,.276,.661,.049,.017);
            Line(Detail,F,.256,.64,.341,.551,.021,.019);
        }
    }

    // A ticket under a spring clip. The grille latch has one empty rivet hole.
    void Pawnshop(const FPrintPlane& F)
    {
        if(!bGuard){
            Line(Detail,F,-.671,.642,.467,.642,.201,.006);
            LoopAt(Detail,F,.548,.642,.101,.055);
            Bent(Hardware,F,{{-.58,.735},{-.055,.735},{.014,.68},{.014,.608},
                             {-.047,.557},{-.45,.557},{-.504,.61},{-.445,.659},{-.14,.659}},.022,-.002);
            for(int32 J=0;J<5;++J){
                const double U=.071+.074*J;
                Line(Hardware,F,U,.56,U,.613+.058*(J%2),.022,.013);
            }
            Line(Detail,F,-.633,-.647,.617,-.647,.119,.007);
            for(int32 J=-3;J<=3;++J)
                Line(Hardware,F,J*.164,-.576,J*.164,-.731,.034,.012);
        }else{
            for(double D:{-1.,1.}){
                Line(Detail,F,-.563,.706*D,.563,.706*D,.052,.011);
                Line(Detail,F,-.587,.564*D,.587,.564*D,.047,.010);
                for(int32 J=-4;J<=4;++J)
                    Line(Detail,F,J*.136,.568*D,J*.136,.702*D,.05,.012);
                Line(Detail,F,.57*D,-.574,.57*D,.574,.044,.011);
            }
            Line(Detail,F,.634,-.277,.634,.277,.199,.012);
            Line(Hardware,F,.634,-.257,.634,.257,.175,.014);
            Line(Detail,F,.634,.111,.634,.204,.086,.018);
            FPrintPlane Socket=F;
            Socket.C=F.At(.634,-.155);
            Arc(Detail,Socket,.027,.049,.018,0,2.*PI,8);
        }
    }

    // The punch jaws close one tooth out of step. Three bars drive a counter.
    void Turnstile(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                for(double S:{-1.,1.}){
                    Line(Hardware,F,-.713*D,(.642+.082*S)*D,-.059*D,.642*D,.052,.008);
                    Line(Hardware,F,-.059*D,.642*D,.213*D,(.642+.085*S)*D,.047,.009);
                    Line(Hardware,F,.208*D,(.642+.085*S)*D,.708*D,(.642+.085*S)*D,.046,.010);
                    for(int32 J=0;J<4;++J){
                        const double U=.278+.112*J+.028*S;
                        Point(Detail,F,U*D,(.642+.077*S)*D,U*D,(.642+.006*S)*D,.099);
                    }
                }
                LoopAt(Detail,F,-.059*D,.642*D,.084,.045);
            }
        }else{
            Line(Detail,F,-.417,.538,-.417,.742,.129,.011);
            for(int32 J=-1;J<=1;++J){
                const double V=.641+.075*J;
                Line(Detail,F,-.398,V,.463-.069*J,V,.046,.012);
                Line(Hardware,F,-.439,V,-.32,V,.055,.017);
            }
            FPrintPlane Wheel=F;
            Wheel.C=F.At(.284,-.641);
            Arc(Detail,Wheel,.061,.099,.014,0,2.*PI,16);
            for(int32 J=0;J<8;++J){
                const double A=J*PI/4;
                Bar(Hardware,F.N,Wheel.Dial(.052,A,.018),Wheel.Dial(.102,A,.018),.022);
            }
            Line(Detail,F,-.472,-.641,.192,-.641,.045,.012);
            for(double U:{-.378,-.182,.014})
                Line(Detail,F,U,-.711,U,-.57,.097,.014);
        }
    }

    // A heavy deletion stroke and a caret. Loose sorts sit above the baseline.
    void Proofroom(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double V:{.593,.671})
                Line(Hardware,F,-.683,V,.576,V,.024,.007);
            Line(Detail,F,-.528,.552,.402,.729,.042,.014);
            Line(Detail,F,-.513,.579,.384,.739,.031,.016);
            Bent(Detail,F,{{.4,.726},{.537,.737},{.644,.686},{.635,.606},{.542,.56},{.471,.591},{.583,.711}},.021,-.002);
            for(double D:{-1.,1.}){
                Line(Hardware,F,.694*D,-.624,.247*D,-.624,.053,.007);
                Line(Detail,F,.23*D,-.723,0,-.554,.055,.014);
            }
        }else{
            for(double D:{-1.,1.}){
                Line(Detail,F,-.548,.55*D,.548,.55*D,.022,.011);
                for(int32 J=-3;J<3;++J){
                    const double U=.171*(J+.5)+.027*D,V=(J==1?.684:J==-2?.605:.638)*D;
                    Line(Detail,F,U,V-.062,U,V+.062,.13,.012);
                    Line(Hardware,F,U-.029,V-.043*D,U-.029,V+.039*D,.034,.016);
                    Line(Hardware,F,U-.043,V+.028*D,U+.04,V+.028*D,.023,.018);
                }
            }
        }
    }

    // Paste clings to the flat brush. Successive paper corners lift off the seam.
    void Paperer(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                Line(Hardware,F,.643*D,.715*D,.643*D,.313*D,.087,.008);
                Quad(Hardware,F.At(.599*D,.317*D,.009),F.At(.687*D,.317*D,.009),
                     F.At(.749*D,.127*D,.009),F.At(.537*D,.127*D,.009),F.N);
                for(int32 J=0;J<5;++J){
                    const double U=(.559+.042*J)*D;
                    Line(Hardware,F,U,.137*D,U,-.202*D,.037,.008);
                    Line(Detail,F,U,-(.073+.036*(J%3))*D,U,-.237*D,.042,.012);
                }
                Line(Detail,F,.535*D,.135*D,.751*D,.135*D,.079,.014);
                for(double U:{.581,.69}){
                    const double V=U<.6?-.637:-.42;
                    Line(Detail,F,U*D,-.229*D,U*D,V*D,.034,.011);
                    Point(Detail,F,U*D,V*D,U*D,(V+.105)*D,.075);
                }
            }else{
                Line(Detail,F,.578*D,-.464*D,.578*D,.479*D,.029,.011);
                for(int32 J=0;J<3;++J){
                    const double U=-.52+.342*J,H=.009+.003*J;
                    Quad(Detail,F.At(U*D,.552*D,H),F.At((U+.251)*D,.552*D,H),
                         F.At((U+.384)*D,.718*D,H),F.At(U*D,.718*D,H),F.N);
                    Facet(Hardware,F.At((U+.251)*D,.552*D,H),F.At((U+.384)*D,.718*D,H),
                          F.At((U+.138)*D,.684*D,.02),F.N);
                }
            }
        }
    }

    // The returning turn passes under the first. Wire takes the place of a chain link.
    void Mooring(const FPrintPlane& F)
    {
        for(double D:{-1.,1.}){
            if(!bGuard){
                for(double S:{-1.,1.}){
                    Line(Hardware,F,.382*S,.556*D,.382*S,.728*D,.148,.007);
                    Line(Hardware,F,.259*S,.706*D,.505*S,.706*D,.057,.009);
                    Line(Detail,F,.336*S,.68*D,.417*S,.68*D,.02,.013);
                }
                TArray<P> Hawser;
                for(int32 J=0;J<=20;++J){
                    const double A=J*PI/10;
                    Hawser.Add(F.At(.573*FMath::Sin(A),(.642+.086*FMath::Sin(2*A))*D,
                                    -.003+.004*FMath::Cos(A)));
                }
                Wire(Detail,Hawser,F.N,.019,6);
                Line(Detail,F,.561*D,.628*D,.723*D,.559*D,.036,.012);
                for(double U:{.641,.672})
                    Line(Hardware,F,U*D,.55*D,(U+.029)*D,.618*D,.021,.017);
            }else{
                for(double S:{-1.,1.}){
                    FPrintPlane Link=F;
                    Link.C=F.At(.642*D,.377*S);
                    Arc(Detail,Link,.042,.091,.012,-.5*PI*S,PI-.5*PI*S,5);
                    Link.C=F.At(.642*D,.173*S);
                    Arc(Detail,Link,.042,.091,.012,.5*PI*S,PI+.5*PI*S,5);
                    for(double U:{.5755,.7085})
                        Line(Detail,F,U*D,.173*S,U*D,.377*S,.049,.012);
                }
                if(D<0){
                    Line(Hardware,F,-.642,-.19,-.642,.19,.083,.016);
                    Line(Detail,F,-.642,-.14,-.642,.14,.03,.019);
                }else{
                    Bent(Detail,F,{{.602,-.048},{.677,.116},{.638,.175},{.603,.113},
                                   {.673,-.116},{.639,-.17},{.602,-.111},{.664,.047}},.016,.003);
                }
            }
        }
    }

    // Two suitcase catches above I, II, a bare slot and IV. Lead seals the strap crossing.
    void Convoy(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                const double U=.354*D;
                Line(Detail,F,U-.224,.642,U+.224,.642,.207,.006);
                for(double S:{-1.,1.}){
                    Line(Hardware,F,U+.176*S,.556,U+.176*S,.728,.058,.011);
                    Line(Hardware,F,U-.184,.642+.072*S,U+.184,.642+.072*S,.038,.012);
                }
                Line(Hardware,F,U,.553,U,.739,.138,.015);
                Line(Detail,F,U-.044,.607,U+.044,.607,.031,.019);
                Line(Detail,F,U-.043,.699,U+.043,.699,.016,.019);
            }
            Line(Hardware,F,-.681,-.639,.681,-.639,.198,.007);
            for(double U:{-.48,-.202,-.134,.355})
                Line(Detail,F,U,-.702,U,-.576,.032,.012);
            for(double D:{-1.,1.})
                Line(Detail,F,.51+.069*D,-.576,.51,-.702,.03,.013);
            for(double U:{.054,.242})
                Line(Detail,F,U,-.648,U,-.626,.022,.011);
        }else{
            for(double D:{-1.,1.}){
                Line(Detail,F,.606*D,-.653,.606*D,.653,.129,.011);
                Line(Hardware,F,.606*D,-.644,.606*D,.644,.052,.013);
                Line(Detail,F,-.655,.606*D,.655,.606*D,.13,.015);
                Line(Hardware,F,-.628,.606*D,.628,.606*D,.034,.017);
            }
            FPrintPlane Seal=F;
            Seal.C=F.At(.616,.616);
            Arc(Hardware,Seal,.071,.097,.018,0,2.*PI,12);
            for(int32 J=0;J<12;++J)
                Facet(Detail,Seal.At(0,0,.019),Seal.Dial(.072,J*PI/6,.018),
                      Seal.Dial(.072,(J+1)*PI/6,.018),F.N);
            for(double U:{-.026,.026})
                Line(Hardware,Seal,U-.021,-.038,U+.021,.038,.019,.020);
            for(int32 J=0;J<4;++J){
                const double U=-.518+.051*J;
                Line(Hardware,F,U,-.66,U+.037,-.552,.021,.019);
            }
        }
    }

    // The open blades leave two bright cutting edges. A profile survives on the waste paper.
    void Cutout(const FPrintPlane& F)
    {
        if(!bGuard){
            for(double D:{-1.,1.}){
                for(double S:{-1.,1.}){
                    const double U=S<0?-.613:-.471,V=.641+.053*S;
                    LoopAt(Hardware,F,U*D,V*D,.057,.025);
                    Line(Hardware,F,(U+.041)*D,V*D,-.176*D,.641*D,.046,.009);
                    const P Heel=F.At(-.176*D,.641*D,.009),Tip=F.At(.723*D,(.641-.104*S)*D,.01);
                    const P Spine=F.At(.072*D,(.641-.087*S)*D,.009);
                    const P Edge=F.At(.081*D,(.641-.012*S)*D,.009);
                    const P Ridge=F.At(.076*D,(.641-.039*S)*D,.019);
                    Facet(Hardware,Heel,Spine,Ridge,F.N);
                    Facet(Hardware,Spine,Tip,Ridge,F.N);
                    Facet(Detail,Heel,Ridge,Edge,F.N);
                    Facet(Detail,Ridge,Tip,Edge,F.N);
                }
                LoopAt(Detail,F,-.176*D,.641*D,.063,.032);
                Line(Hardware,F,-.203*D,.615*D,-.149*D,.667*D,.023,.017);
            }
        }else{
            for(double D:{-1.,1.}){
                Quad(Detail,F.At(-.728,.548*D,.011),F.At(.728,.548*D,.011),
                     F.At(.588,.726*D,.011),F.At(-.588,.726*D,.011),F.N);
                Line(Hardware,F,-.539,.668*D,-.315,.668*D,.023,.015);
                Point(Hardware,F,.498*D,.698*D,.247*D,.579*D,.041);
            }
            Line(Detail,F,.668,-.548,.668,.548,.12,.011);
            const FVector2D PaperEdge[]={{-.658,.548},{-.637,.391},{-.593,.267},{-.584,.136},
                {-.607,.085},{-.532,-.046},{-.591,-.066},{-.587,-.119},{-.567,-.142},
                {-.594,-.166},{-.577,-.193},{-.597,-.213},{-.585,-.302},{-.604,-.34},
                {-.678,-.376},{-.637,-.548}};
            for(int32 J=1;J<int32(UE_ARRAY_COUNT(PaperEdge));++J){
                const FVector2D A=PaperEdge[J-1],B=PaperEdge[J];
                Quad(Detail,F.At(-.728,A.Y,.012),F.At(A.X,A.Y,.012),
                     F.At(B.X,B.Y,.012),F.At(-.728,B.Y,.012),F.N);
            }
        }
    }
