#pragma once

#include "DiceGeometry.h"

// All ornament is local to the die. The original convex hull, mass, six face
// normals and physical pip layout stay independent of the visual relief.
namespace DiceTable::Jewelry
{
    enum class EForm : uint8
    {
        Plain, Cut, Measure, Chevron, Flute, Bell, Wave, Prism, Mirror, Gear,
        Iris, Beacon, Orbit, Crescent, Gate, Vault, Crown, Halo, Dawn,
        Tide, Trident, Current, Sextant, Eclipse, Stars
    };
    struct FLook
    {
        EForm Form;
        const TCHAR *Body, *Metal, *Stone;
        bool bIvory;
        int32 Sides;
        bool Glass() const {return FCString::Strcmp(Body,TEXT("CastGlass"))==0;}
        bool Dial() const {
            return Form==EForm::Iris || Form==EForm::Mirror || Form==EForm::Gear ||
                   Form==EForm::Eclipse || Form==EForm::Sextant || Form==EForm::Halo;
        }
    };

    // Indexed by the saved die ID. The material on the broad facets, the
    // metal cut into the shoulders, and the stone below the glass are separate.
    constexpr int32 First=27;
#define DREAM_JEWEL(Form,Body,Metal,Stone,Ivory,Sides) \
    {EForm::Form,TEXT(Body),TEXT(Metal),TEXT(Stone),Ivory,Sides}
    constexpr FLook Looks[]={
        // Common pool. Flint, chalk, magnetic sand, copper, salt, amethyst.
        DREAM_JEWEL(Plain,   "Night",     "Iron",     "CastInk",  true,  8),
        DREAM_JEWEL(Plain,   "Enamel",    "Pearl",    "CastInk",  false,24),
        DREAM_JEWEL(Plain,   "Cast26",    "CastInk",  "CastInk",  true,  6),
        DREAM_JEWEL(Plain,   "Clockwork", "Brass",    "CastInk",  true, 24),
        DREAM_JEWEL(Plain,   "DieMint",   "Iron",     "CastInk",  false, 8),
        DREAM_JEWEL(Plain,   "Moon",      "Iron",     "CastInk",  true, 24),
        // Scales, ruler, twins, carrier, post bell, echo.
        DREAM_JEWEL(Cut,     "Cast07",    "Brass",    "Pearl",    true,  8),
        DREAM_JEWEL(Measure, "Cast10",    "CastInk",  "Brass",    false,24),
        DREAM_JEWEL(Prism,   "Cast14",    "Iron",     "CastFoam", true,  6),
        DREAM_JEWEL(Chevron, "Pearl",     "Brass",    "Cast18",   false,24),
        DREAM_JEWEL(Bell,    "Cast12",    "CastInk",  "Cast21",   false,24),
        DREAM_JEWEL(Wave,    "Cast08",    "Iron",     "CastFoam", true, 24),
        // Moving stars, prismatic light, weight, etching.
        DREAM_JEWEL(Orbit,   "Cast14",    "Brass",    "CastFoam", true, 24),
        DREAM_JEWEL(Prism,   "CastGlass", "Iron",     "Cast08",   true,  6),
        DREAM_JEWEL(Gear,    "Cast26",    "Brass",    "CastInk",  true,  8),
        DREAM_JEWEL(Flute,   "Cast01",    "Brass",    "Night",    false,24),
        DREAM_JEWEL(Crescent,"Cast22",    "Iron",     "CastFoam", true, 24),
        DREAM_JEWEL(Gate,    "CastGlass", "Brass",    "Cast14",   true,  8),
        DREAM_JEWEL(Vault,   "Cast18",    "Brass",    "Pearl",    true, 24),

        // Keeper. Tinder, wax, vigil, ash.
        DREAM_JEWEL(Plain,   "Sun",       "CastInk",  "CastInk",  true, 24),
        DREAM_JEWEL(Plain,   "Wax",       "Brass",    "CastInk",  false,24),
        DREAM_JEWEL(Plain,   "Lacquer",   "Brass",    "CastInk",  true,  8),
        DREAM_JEWEL(Plain,   "Cast09",    "Iron",     "CastInk",  true, 24),
        // Flint striker, damper, fuel, warmth, watch change, torch.
        DREAM_JEWEL(Cut,     "Night",     "Iron",     "Cast21",   true,  6),
        DREAM_JEWEL(Flute,   "Cast22",    "Brass",    "Cast21",   true,  8),
        DREAM_JEWEL(Chevron, "Cast13",    "Brass",    "Cast06",   true,  8),
        DREAM_JEWEL(Bell,    "Cast21",    "Brass",    "Sun",      false,24),
        DREAM_JEWEL(Measure, "Clockwork", "Iron",     "Cast21",   true,  8),
        DREAM_JEWEL(Beacon,  "Cast17",    "Brass",    "Pearl",    true, 24),
        // Mirror shield, undying light, double candle, forge, oath.
        DREAM_JEWEL(Mirror,  "Iron",      "Brass",    "Cast25",   true, 24),
        DREAM_JEWEL(Beacon,  "CastGlass", "Brass",    "Cast21",   false,24),
        DREAM_JEWEL(Chevron, "Pearl",     "Cast12",   "Cast17",   false, 8),
        DREAM_JEWEL(Gear,    "Cast25",    "Brass",    "Cast21",   true,  8),
        DREAM_JEWEL(Orbit,   "Night",     "Brass",    "Cast21",   true, 24),
        DREAM_JEWEL(Crown,   "Cast17",    "Brass",    "Cast21",   true, 24),
        DREAM_JEWEL(Halo,    "Cast07",    "Cast12",   "Cast21",   true, 24),
        DREAM_JEWEL(Dawn,    "Pearl",     "Brass",    "Cast21",   false,24),

        // Wave. Spindrift, reef, hook, waterline.
        DREAM_JEWEL(Plain,   "Cast23",    "Iron",     "CastInk",  false,24),
        DREAM_JEWEL(Plain,   "Cast16",    "Iron",     "CastInk",  true,  8),
        DREAM_JEWEL(Plain,   "Cast12",    "Iron",     "CastInk",  false, 6),
        DREAM_JEWEL(Plain,   "Tide",      "CastFoam", "CastInk",  true, 24),
        // Helm, crosscurrent, anchor, wind, pilot, ferry.
        DREAM_JEWEL(Gear,    "Cast18",    "Brass",    "Pearl",    true,  8),
        DREAM_JEWEL(Wave,    "Cast24",    "Iron",     "CastFoam", true, 24),
        DREAM_JEWEL(Cut,     "Cast26",    "Iron",     "Cast04",   true,  8),
        DREAM_JEWEL(Chevron, "Cast23",    "Iron",     "Tide",     false,24),
        DREAM_JEWEL(Measure, "Cast19",    "Brass",    "CastFoam", true,  8),
        DREAM_JEWEL(Bell,    "Cast15",    "Brass",    "Cast24",   false,24),
        // Sea eye, sail, breaking wave, moon pull, undercurrent.
        DREAM_JEWEL(Iris,    "Cast05",    "Iron",     "CastFoam", true, 24),
        DREAM_JEWEL(Flute,   "Enamel",    "Cast18",   "Cast12",   false, 8),
        DREAM_JEWEL(Prism,   "Cast23",    "Iron",     "Cast05",   false, 6),
        DREAM_JEWEL(Crescent,"Cast24",    "Iron",     "Pearl",    true, 24),
        DREAM_JEWEL(Wave,    "CastGlass", "CastFoam", "Cast05",   true, 24),
        DREAM_JEWEL(Tide,    "CastGlass", "Iron",     "Cast24",   true, 24),
        DREAM_JEWEL(Trident, "Cast05",    "Brass",    "CastFoam", true,  6),
        DREAM_JEWEL(Current, "CastGlass", "CastFoam", "Tide",     true, 24),

        // Photographer. Negative, viewfinder, vignette, flash.
        DREAM_JEWEL(Plain,   "Cast25",    "CastInk",  "CastInk",  true,  8),
        DREAM_JEWEL(Plain,   "Cast18",    "Iron",     "CastInk",  true,  8),
        DREAM_JEWEL(Plain,   "Cast14",    "CastInk",  "CastInk",  true, 24),
        DREAM_JEWEL(Plain,   "Pearl",     "Cast26",   "CastInk",  false,24),
        // Focus, filter, transfer, development, freeze frame, spool.
        DREAM_JEWEL(Iris,    "Night",     "Iron",     "Cast17",   true, 24),
        DREAM_JEWEL(Prism,   "Moon",      "Iron",     "Pearl",    true,  6),
        DREAM_JEWEL(Chevron, "Cast02",    "Iron",     "Cast12",   true,  8),
        DREAM_JEWEL(Bell,    "Cast25",    "Iron",     "Cast17",   true, 24),
        DREAM_JEWEL(Cut,     "Cast16",    "CastFoam", "Cast26",   true,  8),
        DREAM_JEWEL(Measure, "Cast26",    "CastInk",  "Pearl",    true, 24),
        // Wide angle, double exposure, star chart, reflector, follow spot.
        DREAM_JEWEL(Mirror,  "Cast09",    "Iron",     "CastFoam", true, 24),
        DREAM_JEWEL(Wave,    "CastGlass", "Iron",     "Cast25",   true, 24),
        DREAM_JEWEL(Orbit,   "Moon",      "Brass",    "Pearl",    true,  8),
        DREAM_JEWEL(Flute,   "Cast26",    "Pearl",    "Cast14",   true, 24),
        DREAM_JEWEL(Beacon,  "Cast16",    "Iron",     "Cast21",   true,  8),
        DREAM_JEWEL(Sextant, "Cast14",    "Brass",    "CastFoam", true, 24),
        DREAM_JEWEL(Eclipse, "CastInk",   "Cast12",   "Cast21",   true, 24),
        DREAM_JEWEL(Stars,   "CastGlass", "Iron",     "Cast14",   true,  8)
    };
#undef DREAM_JEWEL

    // A cut cube has six octagonal tables, twelve chamfers and eight hexagonal
    // corners. The six permutations of (Half, A, B) are shared by all three.
    // The shoulder width and the amount removed from each corner vary separately.
    struct FCarving
    {
        const FLook& Look;
        const EForm Form;
        const int32 Tier;
        double A,B;
        Surface Body,Metal,Stone;

        FCarving(const FLook& InLook,int32 InTier)
            :Look(InLook),Form(InLook.Form),Tier(InTier)
        {
            if(Look.Dial()){A=.772;B=.360;}
            else if(Form==EForm::Prism || Form==EForm::Vault || Form==EForm::Stars){A=.742;B=.363;}
            else if(Form==EForm::Measure || Form==EForm::Cut){A=.787;B=.558;}
            else if(Form==EForm::Bell || Form==EForm::Beacon){A=.666;B=.564;}
            else if(Tier==3){A=.688;B=.415;}
            else {A=.708;B=.485;}
        }

        // Local UVs for the older stone finishes. Cast materials use the
        // continuous original coordinates stored in vertex colour instead.
        static void Patch(Surface& S,FVector P,FVector Q,FVector R,const FVector* Fourth=nullptr)
        {
            const FVector U=(Q-P).GetSafeNormal();
            FVector N=U.Cross((Fourth?*Fourth:R)-P).GetSafeNormal();
            const bool Flip=N.Dot(P)<0.;
            if(Flip) N=-N;
            const FVector V=N.Cross(U);
            const auto Vertex=[&](FVector X){
                return S.Add(X,N,U,{.5+.55*X.Dot(U),.5+.55*X.Dot(V)});
            };
            const int32 I=Vertex(P),J=Vertex(Q),K=Vertex(R);
            if(Flip) S.Tri(I,K,J); else S.Tri(I,J,K);
            if(Fourth){
                const int32 L=Vertex(*Fourth);
                if(Flip) S.Tri(I,L,K); else S.Tri(I,K,L);
            }
        }
        static void Quad(Surface& S,FVector P,FVector Q,FVector R,FVector T)
        {
            Patch(S,P,Q,R,&T);
        }

        void FacesAndDials()
        {
            for(const FVector N:Faces){
                const FVector U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
                const FVector V=N.Cross(U),C=N*Half;
                const FVector Corners[]={A*U+B*V,B*U+A*V,-B*U+A*V,-A*U+B*V,
                                        -A*U-B*V,-B*U-A*V,B*U-A*V,A*U-B*V};
                for(int32 I=0;I<8;I++){
                    const FVector X=Corners[I],Y=Corners[(I+1)%8];
                    const FVector Lip=C-.022*N;
                    Patch(Body,C,C+.955*X,C+.955*Y);
                    Quad(Body,C+.955*X,C+.955*Y,Lip+Y,Lip+X);
                    // Glass has a recessed enamel dial. It obscures rear pips
                    // but leaves the edges and stones visible through the shell.
                    if(Look.Glass()){
                        const FVector Base=C-.099*N;
                        Patch(Stone,Base,Base+.904*X,Base+.904*Y);
                        Quad(Metal,Base+.904*X,Base+.904*Y,Base+.956*Y-.036*N,Base+.956*X-.036*N);
                    }
                }
                if(!Look.Dial()) continue;
                // A clock, iris or sundial is engraved outside the maximum
                // diagonal pip envelope, including the modified six face.
                Metal.Band(C,U,V,.673,.696,.003,48);
                const int32 Divisions=Form==EForm::Sextant?24:Form==EForm::Gear?16:12;
                const auto At=[&](int32 Index,double Radius,double Angle){
                    const double T=(Index+Angle)*2.*PI/Divisions;
                    return C+.005*N+Radius*(U*FMath::Cos(T)+V*FMath::Sin(T));
                };
                for(int32 K=0;K<Divisions;K++){
                    const double Lead=Form==EForm::Iris?.40:.04;
                    const double Span=(Form==EForm::Sextant || Form==EForm::Gear)?.27:.64;
                    Quad(K%3==0?Stone:Metal,At(K,.708,0),At(K,.708,Span),
                         At(K,.735,Span+Lead),At(K,.735,Lead));
                }
            }
        }

        // Carve continuous flutes, sawteeth, currents or a central spine into
        // the edge. Displacement vanishes at all four joins of each shoulder.
        void Shoulder(FVector X,FVector Y)
        {
            const FVector Z=X.Cross(Y);
            const bool Flow=Form==EForm::Wave || Form==EForm::Tide || Form==EForm::Current;
            const bool Crown=Form==EForm::Crown || Form==EForm::Trident || Form==EForm::Chevron;
            const bool Gear=Form==EForm::Measure || Form==EForm::Gear || Form==EForm::Flute;
            const bool Crystal=Form==EForm::Cut || Form==EForm::Prism || Form==EForm::Dawn;
            const int32 Steps=Flow?16:Crown?8:Gear?12:Crystal?4:6;
            const double H=Half-.022;
            const auto At=[&](int32 Step,int32 Rail){
                const double T=double(Step)/Steps;
                const double Q=double(Rail)*.25;
                const double F=1.-FMath::Abs(2.*Q-1.);
                const double Envelope=Step==0 || Step==Steps ? 0. : F;
                const double Sine=FMath::Sin(T*PI*(Form==EForm::Current?4.:2.));
                const double Bend=Flow?.63*Sine:Crown?((Step&1)?.72:-.72):0.;
                const double R=Q+.5*Bend*Envelope;
                const double Lift=Gear?((Step&1)?.038:-.018):Crystal?((Step&1)?.045:-.043):
                    Form==EForm::Gate?-.06:Flow?.036+.014*Sine:.042;
                return X*(H*(1.-R)+A*R)+Y*(A*(1.-R)+H*R)+
                       Z*((2.*T-1.)*B)+(X+Y)*(Lift*Envelope);
            };
            for(int32 I=0;I<Steps;I++){
                for(int32 J=0;J<4;J++){
                    const bool Outer=J==0 || J==3;
                    Surface* S=Outer?&Body:&Metal;
                    if(Gear) S=Outer?&Metal:((I&1)?&Body:&Stone);
                    if(Crown) S=Outer?&Metal:(J==1?&Body:&Stone);
                    if(Crystal) S=Outer?&Body:((I+J)%2?&Metal:&Stone);
                    if(Form==EForm::Beacon || Form==EForm::Eclipse || Form==EForm::Gate)
                        S=Outer?&Metal:&Stone;
                    if(Flow && J==1) S=&Stone;
                    Quad(*S,At(I,J),At(I+1,J),At(I+1,J+1),At(I,J+1));
                }
            }
        }

        // A real hexagonal socket with sloping walls and a cut stone. The
        // silhouette is independent of pips, including on six and five faces.
        void Corner(FVector X,FVector Y,FVector Z)
        {
            const FVector N=(X+Y+Z).GetSafeNormal();
            const double H=Half-.022;
            const FVector C=(X+Y+Z)*((H+A+B)/3.);
            const FVector P[]={H*X+A*Y+B*Z,A*X+H*Y+B*Z,B*X+H*Y+A*Z,
                               B*X+A*Y+H*Z,A*X+B*Y+H*Z,H*X+B*Y+A*Z};
            const bool Rays=Form==EForm::Crown || Form==EForm::Trident || Form==EForm::Dawn ||
                            Form==EForm::Vault || Form==EForm::Stars || Form==EForm::Orbit;
            const double Height=Tier==1?.045:Tier==2?.080:.123;
            const auto Jewel=[&](int32 I,double Scale,double Depth){
                return C+(P[I%6]-C)*Scale+N*Depth;
            };
            for(int32 I=0;I<6;I++){
                const int32 J=I+1;
                const FVector M=Jewel(I,.77,.029),L=Jewel(J,.77,.029);
                Quad(Metal,P[I],P[J%6],L,M);
                const double Size=Rays?.82:.63;
                const FVector S=Jewel(I,Size,0.),T=Jewel(J,Size,0.);
                Quad(Body,M,L,T,S);
                if(Rays){
                    // Six pointed prongs surrounding a brilliant-cut crown.
                    const FVector Root=C+.27*((S-C)+(T-C))+.013*N;
                    Patch(Metal,S,T,Root);
                    Patch(Stone,S,Root,C+Height*N);
                    Patch(Stone,Root,T,C+Height*N);
                }else{
                    const FVector U=Jewel(I,.32,Height),V=Jewel(J,.32,Height);
                    Quad(Stone,S,T,V,U);
                    Patch(Form==EForm::Eclipse?Body:Stone,C+Height*N,U,V);
                }
            }
            if(Form==EForm::Crescent || Form==EForm::Tide || Form==EForm::Eclipse ||
               Form==EForm::Sextant || Form==EForm::Halo){
                // The eccentric moon, transit and armillary are miniature
                // sculpted mechanisms on the cut corners, never on pip faces.
                const FVector U=(P[0]-C).GetSafeNormal(),V=N.Cross(U);
                const FVector Top=C+N*Height;
                const bool Lunar=Form==EForm::Crescent || Form==EForm::Tide;
                Metal.Band(Top,U,V,.069,.101,.006,24);
                if(Lunar) Stone.Band(Top+.042*U,U,V,0.,.073,.009,24);
                else Metal.Band(Top,U,V,.038,.049,.009,20);
            }
        }

        void Sculpt()
        {
            FacesAndDials();
            for(int32 I=0;I<3;I++){
                const FVector X=Faces[I],Y=Faces[(I+1)%3];
                for(int32 S:{-1,1}) for(int32 T:{-1,1}) Shoulder(X*double(S),Y*double(T));
            }
            for(int32 I=0;I<8;I++)
                Corner((I&1)?Faces[0]:Faces[5],(I&2)?Faces[1]:Faces[4],(I&4)?Faces[2]:Faces[3]);
        }
    };
}
